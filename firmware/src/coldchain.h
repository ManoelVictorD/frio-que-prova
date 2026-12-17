// frio-que-prova — lógica pura da cadeia do frio (teste nativo Unity).
// Faixa de conservação 2–8 °C; fora dela é excursão e o aparelho
// registra início, pico e duração — a prova, não só o apito.
#pragma once

#include <cstdint>

namespace frio {

constexpr float kMinC = 2.0f;
constexpr float kMaxC = 8.0f;
constexpr float kSensorMinC = -40.0f;
constexpr float kSensorMaxC = 85.0f;
// DS18B20 devolve -127 °C quando desconectado.
constexpr float kDisconnectedC = -127.0f;

enum class Estado { kNormal, kExcursaoAlta, kExcursaoBaixa, kSemSensor };

inline bool LeituraValida(float temp_c) {
  return temp_c == temp_c && temp_c >= kSensorMinC && temp_c <= kSensorMaxC;
}
inline Estado Classificar(float temp_c) {
  if (!LeituraValida(temp_c)) return Estado::kSemSensor;
  if (temp_c > kMaxC) return Estado::kExcursaoAlta;
  if (temp_c < kMinC) return Estado::kExcursaoBaixa;
  return Estado::kNormal;
}

// Rastreador de excursão: alimenta com (tempo monotônico ms, temperatura)
// e mantém início/pico/duração da excursão corrente e da última fechada.
struct ExcursionTracker {
  bool em_excursao = false;
  uint64_t inicio_ms = 0;
  float pico_c = 0.0f;
  float vale_c = 0.0f;
  uint32_t leituras = 0;
  // Última excursão fechada (para o dossiê/alerta).
  bool tem_fechada = false;
  uint64_t fechada_inicio_ms = 0;
  uint64_t fechada_duracao_ms = 0;
  float fechada_pico_c = 0.0f;
  float fechada_vale_c = 0.0f;
  uint32_t total_excursoes = 0;

  // Devolve true na transição (entrou ou saiu de excursão).
  bool Update(uint64_t now_ms, float temp_c) {
    const Estado e = Classificar(temp_c);
    const bool fora = e == Estado::kExcursaoAlta || e == Estado::kExcursaoBaixa;
    if (fora) {
      if (!em_excursao) {
        em_excursao = true;
        inicio_ms = now_ms;
        pico_c = temp_c;
        vale_c = temp_c;
        leituras = 0;
        ++total_excursoes;
        ++leituras;
        return true;
      }
      if (temp_c > pico_c) pico_c = temp_c;
      if (temp_c < vale_c) vale_c = temp_c;
      ++leituras;
      return false;
    }
    if (em_excursao) {
      em_excursao = false;
      tem_fechada = true;
      fechada_inicio_ms = inicio_ms;
      fechada_duracao_ms = now_ms >= inicio_ms ? now_ms - inicio_ms : 0;
      fechada_pico_c = pico_c;
      fechada_vale_c = vale_c;
      return true;
    }
    return false;
  }
  uint64_t DuracaoAtualMs(uint64_t now_ms) const {
    return em_excursao && now_ms >= inicio_ms ? now_ms - inicio_ms : 0;
  }
};

}  // namespace frio
