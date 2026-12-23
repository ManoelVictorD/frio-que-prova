// frio-que-prova — lógica pura da cadeia do frio (teste nativo Unity).
// Faixa de conservação 2–8 °C; fora dela é excursão e o aparelho
// registra início, pico e duração — a prova, não só o apito.
//
// Semântica de falha de sensor (auditoria 17/12, achado 3.1): leitura
// inválida NUNCA fecha excursão nem prova um fim que não aconteceu.
// A excursão fica aberta com lacuna marcada; normal→sem-sensor é
// transição que alerta; quando o sensor volta, a mesma excursão
// continua (fora da faixa) ou fecha com a lacuna registrada (normal).
// O simulador TypeScript implementa exatamente a mesma semântica.
#pragma once

#include <cstdint>

namespace frio {

constexpr float kMinC = 2.0f;
constexpr float kMaxC = 8.0f;
// Histerese de fechamento: oscilação em torno de 8,0 °C não gera
// rajada de excursões/alertas/NVS (achado 3.2). Abre fora de 2–8;
// fecha só ao voltar para dentro de 2,3–7,7 °C.
constexpr float kHistereseC = 0.3f;
constexpr float kSensorMinC = -40.0f;
constexpr float kSensorMaxC = 85.0f;
// DS18B20 devolve -127 °C quando desconectado.
constexpr float kDisconnectedC = -127.0f;

enum class Estado { kNormal, kExcursaoAlta, kExcursaoBaixa, kSemSensor };

// Transições que merecem alerta/registro. kSemSensor dispara também
// a partir do normal (sensor morreu com a geladeira aparentemente
// bem: é justamente quando ninguém saberia). kSensorVoltou dispara
// quando a leitura volta sem abrir nem fechar excursão.
enum class Evento {
  kNenhum,
  kExcursaoInicio,
  kExcursaoFim,
  kSemSensor,
  kSensorVoltou,
};

inline bool LeituraValida(float temp_c) {
  return temp_c == temp_c && temp_c >= kSensorMinC && temp_c <= kSensorMaxC;
}
// Calibracao assistida do DS18B20 (2026-12-23): offset medido contra
// referencia (gelo fundente a 0 C, docs/fiacao.md) aplicado a leitura.
// Offset absurdo (alem de +-2 C) ou leitura invalida reprova fechado:
// devolve NAN e o aparelho trata como sem sensor, nunca como prova.
constexpr float kOffsetCalibracaoMaxC = 2.0f;
inline float CalibrarLeitura(float leitura_c, float offset_c) {
  if (!LeituraValida(leitura_c)) return leitura_c;
  if (!(offset_c >= -kOffsetCalibracaoMaxC &&
        offset_c <= kOffsetCalibracaoMaxC)) {
    return kDisconnectedC;
  }
  return leitura_c + offset_c;
}

// Schema da NVS versionado (2026-12-23): versao 0 e o legado sem
// marcador (mesmos campos, migra gravando a versao), versao atual
// segue, versao futura e recusada sem tocar no estado (fail-closed).
constexpr uint32_t kSchemaNvsAtual = 1;
enum class MigracaoNvs { kAtual, kLegadoMigrado, kFuturaRecusada };
inline MigracaoNvs AvaliarSchemaNvs(uint32_t versao) {
  if (versao == kSchemaNvsAtual) return MigracaoNvs::kAtual;
  if (versao == 0) return MigracaoNvs::kLegadoMigrado;
  return MigracaoNvs::kFuturaRecusada;
}

inline Estado Classificar(float temp_c) {
  if (!LeituraValida(temp_c)) return Estado::kSemSensor;
  if (temp_c > kMaxC) return Estado::kExcursaoAlta;
  if (temp_c < kMinC) return Estado::kExcursaoBaixa;
  return Estado::kNormal;
}

// Estado da excursão em andamento para persistir na NVS: sobrevive ao
// apagão (achado 3.2). Duração acumulada em vez de início absoluto,
// porque o relógio monotônico zera no boot; o intervalo desligado
// não é inventado — vira lacuna marcada na restauração.
struct SnapshotExcursao {
  bool em_excursao = false;
  uint64_t duracao_ms = 0;
  float pico_c = 0.0f;
  float vale_c = 0.0f;
  uint32_t leituras = 0;
  uint32_t total_excursoes = 0;
  uint64_t lacuna_ms = 0;
  bool com_lacuna = false;
  bool sem_sensor = false;
};

// Rastreador de excursão: alimenta com (tempo monotônico ms, temperatura)
// e mantém início/pico/duração da excursão corrente e da última fechada.
struct ExcursionTracker {
  bool em_excursao = false;
  uint64_t inicio_ms = 0;
  // Duração já acumulada antes de um reboot (restauração da NVS):
  // o relógio monotônico zera no boot, então a duração provada é
  // base + (agora - inicio), sem inventar o tempo desligado.
  uint64_t duracao_base_ms = 0;
  float pico_c = 0.0f;
  float vale_c = 0.0f;
  uint32_t leituras = 0;
  bool sem_sensor = false;
  uint64_t sem_sensor_desde_ms = 0;
  uint64_t lacuna_ms = 0;
  bool com_lacuna = false;
  // Última excursão fechada (para o dossiê/alerta).
  bool tem_fechada = false;
  uint64_t fechada_inicio_ms = 0;
  uint64_t fechada_duracao_ms = 0;
  float fechada_pico_c = 0.0f;
  float fechada_vale_c = 0.0f;
  uint64_t fechada_lacuna_ms = 0;
  bool fechada_com_lacuna = false;
  uint32_t total_excursoes = 0;

  Evento UpdateEvento(uint64_t now_ms, float temp_c) {
    const Estado e = Classificar(temp_c);
    if (e == Estado::kSemSensor) {
      if (sem_sensor) return Evento::kNenhum;  // já alertado, não repete
      sem_sensor = true;
      sem_sensor_desde_ms = now_ms;
      if (em_excursao) com_lacuna = true;  // aberta, com buraco marcado
      return Evento::kSemSensor;
    }
    const bool estava_sem_sensor = sem_sensor;
    if (estava_sem_sensor) {
      sem_sensor = false;
      if (em_excursao && now_ms >= sem_sensor_desde_ms) {
        lacuna_ms += now_ms - sem_sensor_desde_ms;
      }
    }
    const bool fora =
        e == Estado::kExcursaoAlta || e == Estado::kExcursaoBaixa;
    if (fora) {
      if (!em_excursao) {
        em_excursao = true;
        inicio_ms = now_ms;
        duracao_base_ms = 0;
        pico_c = temp_c;
        vale_c = temp_c;
        leituras = 1;
        lacuna_ms = 0;
        com_lacuna = false;
        ++total_excursoes;
        return Evento::kExcursaoInicio;
      }
      if (temp_c > pico_c) pico_c = temp_c;
      if (temp_c < vale_c) vale_c = temp_c;
      ++leituras;
      // Sensor voltou ainda fora da faixa: mesma excursão continua,
      // sem novo início e sem contar outra excursão.
      return estava_sem_sensor ? Evento::kSensorVoltou : Evento::kNenhum;
    }
    // Leitura normal.
    if (em_excursao) {
      const bool na_margem = temp_c > kMaxC - kHistereseC ||
                             temp_c < kMinC + kHistereseC;
      if (na_margem) {
        ++leituras;
        return estava_sem_sensor ? Evento::kSensorVoltou : Evento::kNenhum;
      }
      fechada_duracao_ms = DuracaoAtualMs(now_ms);
      em_excursao = false;
      tem_fechada = true;
      fechada_inicio_ms = inicio_ms;
      fechada_pico_c = pico_c;
      fechada_vale_c = vale_c;
      fechada_lacuna_ms = lacuna_ms;
      fechada_com_lacuna = com_lacuna;
      return Evento::kExcursaoFim;
    }
    return estava_sem_sensor ? Evento::kSensorVoltou : Evento::kNenhum;
  }

  // Compatibilidade: true quando houve transição alertável.
  bool Update(uint64_t now_ms, float temp_c) {
    return UpdateEvento(now_ms, temp_c) != Evento::kNenhum;
  }
  uint64_t DuracaoAtualMs(uint64_t now_ms) const {
    if (!em_excursao) return 0;
    return duracao_base_ms + (now_ms >= inicio_ms ? now_ms - inicio_ms : 0);
  }

  SnapshotExcursao TirarSnapshot(uint64_t now_ms) const {
    SnapshotExcursao s;
    s.em_excursao = em_excursao;
    s.duracao_ms = DuracaoAtualMs(now_ms);
    s.pico_c = pico_c;
    s.vale_c = vale_c;
    s.leituras = leituras;
    s.total_excursoes = total_excursoes;
    s.lacuna_ms = lacuna_ms;
    s.com_lacuna = com_lacuna;
    s.sem_sensor = sem_sensor;
    return s;
  }

  // Restaura após apagão/reboot. Devolve false (sem tocar no estado)
  // se o snapshot não é plausível. A excursão restaurada nasce com
  // lacuna marcada: o tempo desligado é desconhecido, não inventado.
  bool Restaurar(const SnapshotExcursao& s, uint64_t now_ms) {
    if (!s.em_excursao) {
      total_excursoes = s.total_excursoes;
      return true;
    }
    if (!LeituraValida(s.pico_c) || !LeituraValida(s.vale_c) ||
        s.vale_c > s.pico_c) {
      return false;
    }
    em_excursao = true;
    inicio_ms = now_ms;
    duracao_base_ms = s.duracao_ms;
    pico_c = s.pico_c;
    vale_c = s.vale_c;
    leituras = s.leituras;
    total_excursoes = s.total_excursoes;
    lacuna_ms = s.lacuna_ms;
    com_lacuna = true;
    sem_sensor = s.sem_sensor;
    sem_sensor_desde_ms = now_ms;
    return true;
  }
};

}  // namespace frio
