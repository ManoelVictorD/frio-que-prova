// frio-que-prova — firmware ESP32 (framework Arduino, PlatformIO).
//
// Guardião da cadeia do frio: sensor DS18B20 dentro da geladeira de
// vacina/insulina, leitura a cada minuto, registro local com horário
// (NVS, anel das últimas excursões), LED + buzzer na excursão fora da
// faixa 2–8 °C e alerta por webhook LOCAL assinado (a automação da
// casa repassa ao WhatsApp — ver docs/whatsapp.md). Sem rede, tudo
// funciona igual: apita e registra.
//
// Aviso honesto: registro indicativo de sensor de baixo custo; não
// substitui monitoramento regulado nem calibração.
#include <Arduino.h>
#include <esp_task_wdt.h>
#include "esp09_guard.h"
#include "esp09_ota.h"
#include <DallasTemperature.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <Preferences.h>
#include <WiFi.h>
#include <psa/crypto.h>
#include <time.h>

#include "coldchain.h"
#include "local_url.h"
#include "monotonic.h"
#include "webhook.h"
#include "esp10_freio.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define EQUIPAMENTO "Geladeira monitorada"
#define ALERT_WEBHOOK_URL ""
#define ALERT_WEBHOOK_SECRET ""
#endif

namespace {
constexpr int kPinSensor = 4;    // DS18B20 (OneWire, pull-up 4,7 kΩ)
constexpr int kPinLedOk = 25;    // verde: dentro da faixa
constexpr int kPinLedAlerta = 14;  // vermelho: excursão
constexpr int kPinBuzzer = 26;
constexpr int kPinBotao = 27;    // silencia o buzzer por 30 min
constexpr uint64_t kIntervaloLeituraMs = 60000;
constexpr uint64_t kSilencioMs = 30ULL * 60 * 1000;
// Offset de calibracao assistida contra referencia (docs/fiacao.md);
// 0 ate o operador medir o sensor dele. Fora de +-2 C reprova fechado.
constexpr float kOffsetCalibracaoC = 0.0f;

OneWire one_wire(kPinSensor);
DallasTemperature sensor(&one_wire);
Preferences prefs;
frio::MonotonicClock relogio;
frio::ExcursionTracker tracker;
uint64_t ultima_leitura_ms = 0;
uint64_t silencio_ate_ms = 0;
float ultima_temp_c = NAN;
uint64_t ultimo_checkpoint_ms = 0;
float pico_persistido = NAN;
float vale_persistido = NAN;
constexpr uint64_t kCheckpointMs = 10ULL * 60 * 1000;  // NVS: ver Persistir

String HorarioIso() {
  time_t agora = time(nullptr);
  if (agora < 1700000000) return String("sem-horario-ntp");
  char buf[32];
  struct tm tmv;
  localtime_r(&agora, &tmv);
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S-03:00", &tmv);  // fuso fixo -3 (configTime)
  return String(buf);
}

// Registro local: anel de excursões fechadas na NVS (sobrevive ao corte
// de energia — é justamente no apagão que a prova importa).
void RegistrarExcursao() {
  uint32_t idx = prefs.getUInt("exc_idx", 0);
  char chave[16];
  snprintf(chave, sizeof(chave), "exc_%u", idx % 32);
  char valor[224];
  snprintf(valor, sizeof(valor),
           "{\"fim\":\"%s\",\"duracao_min\":%llu,\"pico_c\":%.1f,"
           "\"vale_c\":%.1f,\"com_lacuna\":%s,\"lacuna_min\":%llu}",
           HorarioIso().c_str(),
           static_cast<unsigned long long>(tracker.fechada_duracao_ms / 60000),
           tracker.fechada_pico_c, tracker.fechada_vale_c,
           tracker.fechada_com_lacuna ? "true" : "false",
           static_cast<unsigned long long>(tracker.fechada_lacuna_ms / 60000));
  prefs.putString(chave, valor);
  prefs.putUInt("exc_idx", idx + 1);
  prefs.putUInt("exc_total", tracker.total_excursoes);
}

// Excursão EM ANDAMENTO também vai à NVS (achado 3.2): apagão no
// meio da excursão — o cenário central — não apaga início/pico/total.
// Checkpoint em transição, mudança de pico/vale ou a cada 10 min
// (desgaste de flash: escrever a cada leitura de 1 min encurtaria a
// vida da NVS; o intervalo sem checkpoint vira lacuna marcada).
void PersistirExcursaoEmAndamento(uint64_t agora_ms) {
  prefs.putUInt("schema_versao", frio::kSchemaNvsAtual);
  const frio::SnapshotExcursao snap = tracker.TirarSnapshot(agora_ms);
  prefs.putBool("ativa", snap.em_excursao);
  if (!snap.em_excursao) return;
  prefs.putULong64("ativa_dur_ms", snap.duracao_ms);
  prefs.putFloat("ativa_pico", snap.pico_c);
  prefs.putFloat("ativa_vale", snap.vale_c);
  prefs.putUInt("ativa_leituras", snap.leituras);
  prefs.putULong64("ativa_lacuna_ms", snap.lacuna_ms);
  prefs.putBool("ativa_sem_sensor", snap.sem_sensor);
  prefs.putUInt("exc_total", snap.total_excursoes);
  ultimo_checkpoint_ms = agora_ms;
  pico_persistido = snap.pico_c;
  vale_persistido = snap.vale_c;
}

void RestaurarExcursaoEmAndamento(uint64_t agora_ms) {
  // Schema futuro: recusar sem tocar no estado (fail-closed). Legado
  // sem marcador migra gravando a versao atual.
  const frio::MigracaoNvs migracao =
      frio::AvaliarSchemaNvs(prefs.getUInt("schema_versao", 0));
  if (migracao == frio::MigracaoNvs::kFuturaRecusada) return;
  if (migracao == frio::MigracaoNvs::kLegadoMigrado) {
    prefs.putUInt("schema_versao", frio::kSchemaNvsAtual);
  }
  if (!prefs.getBool("ativa", false)) return;
  frio::SnapshotExcursao snap;
  snap.em_excursao = true;
  snap.duracao_ms = prefs.getULong64("ativa_dur_ms", 0);
  snap.pico_c = prefs.getFloat("ativa_pico", NAN);
  snap.vale_c = prefs.getFloat("ativa_vale", NAN);
  snap.leituras = prefs.getUInt("ativa_leituras", 0);
  snap.total_excursoes = prefs.getUInt("exc_total", 0);
  snap.lacuna_ms = prefs.getULong64("ativa_lacuna_ms", 0);
  snap.sem_sensor = prefs.getBool("ativa_sem_sensor", false);
  // Snapshot implausível é descartado, nunca vira prova inventada.
  if (!tracker.Restaurar(snap, agora_ms)) prefs.putBool("ativa", false);
}

String AssinarHmac(const String& corpo) {
  // PSA Crypto: a API mbedtls_md_hmac_* saiu no mbedTLS 4 (plataforma
  // espressif32 9.x); HMAC-SHA256 via psa_mac_compute, fail-closed.
  unsigned char mac[32];
  size_t mac_len = 0;
  const char* segredo = ALERT_WEBHOOK_SECRET;
  if (psa_crypto_init() != PSA_SUCCESS) return String();
  psa_key_attributes_t attrs = PSA_KEY_ATTRIBUTES_INIT;
  psa_set_key_usage_flags(&attrs, PSA_KEY_USAGE_SIGN_MESSAGE);
  psa_set_key_algorithm(&attrs, PSA_ALG_HMAC(PSA_ALG_SHA_256));
  psa_set_key_type(&attrs, PSA_KEY_TYPE_HMAC);
  psa_key_id_t chave = 0;
  psa_status_t st = psa_import_key(
      &attrs, reinterpret_cast<const uint8_t*>(segredo), strlen(segredo), &chave);
  psa_reset_key_attributes(&attrs);
  if (st != PSA_SUCCESS) return String();
  st = psa_mac_compute(chave, PSA_ALG_HMAC(PSA_ALG_SHA_256),
                       reinterpret_cast<const uint8_t*>(corpo.c_str()),
                       corpo.length(), mac, sizeof(mac), &mac_len);
  psa_destroy_key(chave);
  if (st != PSA_SUCCESS || mac_len != sizeof(mac)) return String();
  char hex[65];
  for (int i = 0; i < 32; ++i) snprintf(hex + i * 2, 3, "%02x", mac[i]);
  return String("sha256=") + hex;
}

// Alerta só para a rede de casa, assinado e fail-closed: sem URL local
// válida ou sem segredo, nada sai (o buzzer e o registro continuam).
void EnviarAlerta(const char* evento, float temp_c, bool com_lacuna) {
  if (strlen(ALERT_WEBHOOK_URL) == 0 || strlen(ALERT_WEBHOOK_SECRET) == 0) return;
  if (!frio::IsLocalUrl(ALERT_WEBHOOK_URL)) return;
  if (WiFi.status() != WL_CONNECTED) return;
  // ESP-10 (A183): freio adaptativo antes de consumir o nonce; sob
  // recusa do receptor, o alerta é recusado aqui, sem rede. Buzzer,
  // LED e registro da excursão nunca passam por este freio.
  static frio::FreioAlerta freio;
  const float sorteio = static_cast<float>(millis() % 1000) / 1000.0f;
  if (!freio.PodeEnviar(millis(), sorteio)) return;
  // Anti-replay: nonce monotônico persistido (gravado ANTES de enviar,
  // nunca reutilizado nem após crash) + timestamp; a assinatura cobre
  // "<timestamp>.<nonce>.<corpo>" e o receptor rejeita janela vencida
  // e nonce repetido (docs/whatsapp.md).
  const uint64_t nonce = prefs.getULong64("alerta_nonce", 0) + 1;
  prefs.putULong64("alerta_nonce", nonce);
  const time_t agora = time(nullptr);
  const int64_t timestamp = agora >= 1700000000 ? static_cast<int64_t>(agora) : 0;
  char corpo[640];
  if (!frio::MontarPayloadAlerta(corpo, sizeof(corpo), evento, EQUIPAMENTO,
                                 frio::LeituraValida(temp_c), temp_c,
                                 HorarioIso().c_str(), timestamp, nonce,
                                 com_lacuna)) {
    return;  // payload não coube: nada sai cortado/inválido
  }
  char base[768];
  if (!frio::MontarBaseAssinatura(base, sizeof(base), timestamp, nonce, corpo)) return;
  const String assinatura = AssinarHmac(String(base));
  if (assinatura.isEmpty()) return;  // sem assinatura, nada sai
  HTTPClient http;
  http.setTimeout(5000);
  if (!http.begin(ALERT_WEBHOOK_URL)) return;
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Frio-Timestamp", String(static_cast<long long>(timestamp)));
  http.addHeader("X-Frio-Nonce", String(static_cast<unsigned long long>(nonce)));
  http.addHeader("X-Frio-Signature", assinatura);
  const int codigo = http.POST(reinterpret_cast<uint8_t*>(corpo), strlen(corpo));
  if (codigo >= 200 && codigo < 300) freio.RegistrarAceito(millis());
  http.end();
}

void AtualizarSaidas(frio::Estado estado, uint64_t agora_ms) {
  const bool ok = estado == frio::Estado::kNormal;
  digitalWrite(kPinLedOk, ok ? HIGH : LOW);
  digitalWrite(kPinLedAlerta, ok ? LOW : HIGH);
  const bool apitar = !ok && agora_ms >= silencio_ate_ms;
  digitalWrite(kPinBuzzer, apitar ? HIGH : LOW);
}
}  // namespace

// ESP-09 (2026-12-21): sequencia monotonica de versao persistida em
// NVS (anti-rollback). Downgrade detectado na partida fica registrado
// e sinalizado; a recusa na instalacao exige OTA assinado A/B e
// secure boot em hardware, aberto nomeado em docs/ESPECIALISTAS.md.
// O alerta local nunca e desligado por isto: aparelho de seguranca
// mudo e pior que aparelho em versao antiga sinalizada.
static constexpr uint32_t kFirmwareSeqEsp09 = 2;
static bool g_downgrade_detectado_esp09 = false;
static void VerificarAntiRollbackEsp09() {
  Preferences prefs_esp09;
  prefs_esp09.begin("esp09", false);
  const uint32_t persistida = prefs_esp09.getUInt("fw_seq", 0);
  if (frio::DecidirVersao(kFirmwareSeqEsp09, persistida) ==
      frio::DecisaoVersao::kDowngradeRecusado) {
    g_downgrade_detectado_esp09 = true;
    Serial.println("ESP-09: downgrade recusado, sequencia persistida maior");
  }
  // A sequencia persistida so avanca na confirmacao de saude da
  // imagem (Esp09OtaSaudeTick no loop): imagem nova que nao
  // confirma retorna a anterior sem virar downgrade.
  prefs_esp09.end();
  Serial.printf("ESP-09: sequencia %u, downgrade detectado: %s\n",
                static_cast<unsigned>(kFirmwareSeqEsp09),
                g_downgrade_detectado_esp09 ? "sim" : "nao");
}

void setup() {
  // Watchdog de tarefa (ESP-09): loop travado por mais de 30 s
  // reinicia o aparelho em vez de congelar o alerta local.
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t wdt_cfg_esp09 = {.timeout_ms = 30000,
                                         .idle_core_mask = 0,
                                         .trigger_panic = true};
  esp_task_wdt_init(&wdt_cfg_esp09);
#else
  esp_task_wdt_init(30, true);
#endif
  esp_task_wdt_add(nullptr);
  VerificarAntiRollbackEsp09();
  pinMode(kPinLedOk, OUTPUT);
  pinMode(kPinLedAlerta, OUTPUT);
  pinMode(kPinBuzzer, OUTPUT);
  pinMode(kPinBotao, INPUT_PULLUP);
  sensor.begin();
  prefs.begin("frio-que-prova", false);
  tracker.total_excursoes = prefs.getUInt("exc_total", 0);
  RestaurarExcursaoEmAndamento(relogio.Update(millis()));
  if (strlen(WIFI_SSID) > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    configTime(-3 * 3600, 0, "pool.ntp.br", "time.google.com");
  }
}

void loop() {
  frio::ota_aparelho::Esp09OtaSaudeTick(kFirmwareSeqEsp09);
  esp_task_wdt_reset();
  const uint64_t agora_ms = relogio.Update(millis());
  if (digitalRead(kPinBotao) == LOW) silencio_ate_ms = agora_ms + kSilencioMs;
  if (agora_ms - ultima_leitura_ms < kIntervaloLeituraMs && ultima_leitura_ms != 0) {
    delay(50);
    return;
  }
  ultima_leitura_ms = agora_ms;
  sensor.requestTemperatures();
  ultima_temp_c = frio::CalibrarLeitura(sensor.getTempCByIndex(0),
                                        kOffsetCalibracaoC);
  const frio::Estado estado = frio::Classificar(ultima_temp_c);
  // Falha de sensor não fecha excursão nem emite fim falso; normal→
  // sem-sensor alerta; sensor que volta continua a mesma excursão
  // (auditoria 17/12, achado 3.1 — mesma semântica do simulador).
  switch (tracker.UpdateEvento(agora_ms, ultima_temp_c)) {
    case frio::Evento::kExcursaoInicio:
      PersistirExcursaoEmAndamento(agora_ms);
      EnviarAlerta("excursao-inicio", ultima_temp_c, false);
      break;
    case frio::Evento::kExcursaoFim:
      RegistrarExcursao();
      PersistirExcursaoEmAndamento(agora_ms);  // limpa a "ativa" da NVS
      EnviarAlerta("excursao-fim", ultima_temp_c, tracker.fechada_com_lacuna);
      break;
    case frio::Evento::kSemSensor:
      if (tracker.em_excursao) PersistirExcursaoEmAndamento(agora_ms);
      EnviarAlerta("sem-sensor", ultima_temp_c, tracker.em_excursao);
      break;
    case frio::Evento::kSensorVoltou:
      if (tracker.em_excursao) PersistirExcursaoEmAndamento(agora_ms);
      EnviarAlerta("sensor-voltou", ultima_temp_c, tracker.com_lacuna);
      break;
    case frio::Evento::kNenhum:
      if (tracker.em_excursao &&
          (tracker.pico_c != pico_persistido ||
           tracker.vale_c != vale_persistido ||
           agora_ms - ultimo_checkpoint_ms >= kCheckpointMs)) {
        PersistirExcursaoEmAndamento(agora_ms);
      }
      break;
  }
  AtualizarSaidas(estado, agora_ms);
}
