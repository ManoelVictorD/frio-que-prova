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
#include <DallasTemperature.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <Preferences.h>
#include <WiFi.h>
#include <mbedtls/md.h>
#include <time.h>

#include "coldchain.h"
#include "local_url.h"
#include "monotonic.h"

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

OneWire one_wire(kPinSensor);
DallasTemperature sensor(&one_wire);
Preferences prefs;
frio::MonotonicClock relogio;
frio::ExcursionTracker tracker;
uint64_t ultima_leitura_ms = 0;
uint64_t silencio_ate_ms = 0;
float ultima_temp_c = NAN;

String HorarioIso() {
  time_t agora = time(nullptr);
  if (agora < 1700000000) return String("sem-horario-ntp");
  char buf[32];
  struct tm tmv;
  localtime_r(&agora, &tmv);
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", &tmv);
  return String(buf);
}

// Registro local: anel de excursões fechadas na NVS (sobrevive ao corte
// de energia — é justamente no apagão que a prova importa).
void RegistrarExcursao() {
  uint32_t idx = prefs.getUInt("exc_idx", 0);
  char chave[16];
  snprintf(chave, sizeof(chave), "exc_%u", idx % 32);
  char valor[160];
  snprintf(valor, sizeof(valor),
           "{\"fim\":\"%s\",\"duracao_min\":%llu,\"pico_c\":%.1f,\"vale_c\":%.1f}",
           HorarioIso().c_str(),
           static_cast<unsigned long long>(tracker.fechada_duracao_ms / 60000),
           tracker.fechada_pico_c, tracker.fechada_vale_c);
  prefs.putString(chave, valor);
  prefs.putUInt("exc_idx", idx + 1);
  prefs.putUInt("exc_total", tracker.total_excursoes);
}

String AssinarHmac(const String& corpo) {
  unsigned char mac[32];
  const char* segredo = ALERT_WEBHOOK_SECRET;
  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1);
  mbedtls_md_hmac_starts(&ctx, reinterpret_cast<const unsigned char*>(segredo),
                         strlen(segredo));
  mbedtls_md_hmac_update(&ctx,
                         reinterpret_cast<const unsigned char*>(corpo.c_str()),
                         corpo.length());
  mbedtls_md_hmac_finish(&ctx, mac);
  mbedtls_md_free(&ctx);
  char hex[65];
  for (int i = 0; i < 32; ++i) snprintf(hex + i * 2, 3, "%02x", mac[i]);
  return String("sha256=") + hex;
}

// Alerta só para a rede de casa, assinado e fail-closed: sem URL local
// válida ou sem segredo, nada sai (o buzzer e o registro continuam).
void EnviarAlerta(const char* evento, float temp_c) {
  if (strlen(ALERT_WEBHOOK_URL) == 0 || strlen(ALERT_WEBHOOK_SECRET) == 0) return;
  if (!frio::IsLocalUrl(ALERT_WEBHOOK_URL)) return;
  if (WiFi.status() != WL_CONNECTED) return;
  char corpo[320];
  snprintf(corpo, sizeof(corpo),
           "{\"evento\":\"%s\",\"equipamento\":\"%s\",\"temperatura_c\":%.1f,"
           "\"faixa_c\":[2,8],\"horario\":\"%s\",\"texto\":\"Frio que Prova: "
           "%s em %s (%.1f C, faixa 2-8 C). Confira porta e energia.\"}",
           evento, EQUIPAMENTO, temp_c, HorarioIso().c_str(), evento, EQUIPAMENTO,
           temp_c);
  HTTPClient http;
  http.setTimeout(5000);
  if (!http.begin(ALERT_WEBHOOK_URL)) return;
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Frio-Signature", AssinarHmac(String(corpo)));
  http.POST(reinterpret_cast<uint8_t*>(corpo), strlen(corpo));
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

void setup() {
  pinMode(kPinLedOk, OUTPUT);
  pinMode(kPinLedAlerta, OUTPUT);
  pinMode(kPinBuzzer, OUTPUT);
  pinMode(kPinBotao, INPUT_PULLUP);
  sensor.begin();
  prefs.begin("frio-que-prova", false);
  tracker.total_excursoes = prefs.getUInt("exc_total", 0);
  if (strlen(WIFI_SSID) > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    configTime(-3 * 3600, 0, "pool.ntp.br", "time.google.com");
  }
}

void loop() {
  const uint64_t agora_ms = relogio.Update(millis());
  if (digitalRead(kPinBotao) == LOW) silencio_ate_ms = agora_ms + kSilencioMs;
  if (agora_ms - ultima_leitura_ms < kIntervaloLeituraMs && ultima_leitura_ms != 0) {
    delay(50);
    return;
  }
  ultima_leitura_ms = agora_ms;
  sensor.requestTemperatures();
  ultima_temp_c = sensor.getTempCByIndex(0);
  const frio::Estado estado = frio::Classificar(ultima_temp_c);
  const bool transicao = tracker.Update(agora_ms, ultima_temp_c);
  if (transicao && tracker.em_excursao) {
    EnviarAlerta(estado == frio::Estado::kSemSensor ? "sem-sensor" : "excursao-inicio",
                 ultima_temp_c);
  } else if (transicao && tracker.tem_fechada) {
    RegistrarExcursao();
    EnviarAlerta("excursao-fim", ultima_temp_c);
  }
  AtualizarSaidas(estado, agora_ms);
}
