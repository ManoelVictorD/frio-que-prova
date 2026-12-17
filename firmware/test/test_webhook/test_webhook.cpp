// Regressões 3.3 (auditoria 17/12): JSON do webhook com escape,
// temperatura inválida como null, truncamento recusado e base de
// assinatura anti-replay (timestamp.nonce.corpo).
#include <unity.h>

#include <cstring>
#include <string>

#include "webhook.h"

void test_escape_aspas_barra_e_controle(void) {
  char saida[128];
  TEST_ASSERT_TRUE(frio::EscaparJson("Gela\"deira\\x\n\x01", saida, sizeof(saida)));
  TEST_ASSERT_EQUAL_STRING("Gela\\\"deira\\\\x\\n\\u0001", saida);
  char pequena[4];
  TEST_ASSERT_FALSE(frio::EscaparJson("abcdef", pequena, sizeof(pequena)));
}

void test_payload_equipamento_hostil_nao_injeta(void) {
  char corpo[640];
  TEST_ASSERT_TRUE(frio::MontarPayloadAlerta(
      corpo, sizeof(corpo), "excursao-inicio",
      "G1\",\"evento\":\"falso", true, 11.0f, "2026-12-17T10:00:00-03:00",
      1797500000, 42, false));
  const std::string json(corpo);
  // As aspas do equipamento vão escapadas: um único campo evento real.
  TEST_ASSERT_TRUE(json.find("\\\"evento\\\":\\\"falso") != std::string::npos);
  TEST_ASSERT_TRUE(json.find("\"nonce\":\"42\"") != std::string::npos);
  TEST_ASSERT_TRUE(json.find("\"timestamp_epoch\":1797500000") != std::string::npos);
  TEST_ASSERT_TRUE(json.find("\"temperatura_c\":11.0") != std::string::npos);
}

void test_payload_sem_sensor_temperatura_null_nunca_nan(void) {
  char corpo[640];
  TEST_ASSERT_TRUE(frio::MontarPayloadAlerta(
      corpo, sizeof(corpo), "sem-sensor", "G1", false, -127.0f,
      "sem-horario-ntp", 0, 7, true));
  const std::string json(corpo);
  TEST_ASSERT_TRUE(json.find("\"temperatura_c\":null") != std::string::npos);
  TEST_ASSERT_TRUE(json.find("nan") == std::string::npos);
  TEST_ASSERT_TRUE(json.find("\"com_lacuna\":true") != std::string::npos);
}

void test_payload_que_nao_cabe_e_recusado_nao_cortado(void) {
  char pequeno[64];
  TEST_ASSERT_FALSE(frio::MontarPayloadAlerta(
      pequeno, sizeof(pequeno), "excursao-inicio", "Geladeira", true, 11.0f,
      "2026-12-17T10:00:00-03:00", 1797500000, 1, false));
}

void test_base_assinatura_anti_replay(void) {
  char base[256];
  TEST_ASSERT_TRUE(frio::MontarBaseAssinatura(base, sizeof(base), 1797500000, 42, "{\"a\":1}"));
  TEST_ASSERT_EQUAL_STRING("1797500000.42.{\"a\":1}", base);
  char pequena[8];
  TEST_ASSERT_FALSE(frio::MontarBaseAssinatura(pequena, sizeof(pequena), 1797500000, 42, "{\"a\":1}"));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_escape_aspas_barra_e_controle);
  RUN_TEST(test_payload_equipamento_hostil_nao_injeta);
  RUN_TEST(test_payload_sem_sensor_temperatura_null_nunca_nan);
  RUN_TEST(test_payload_que_nao_cabe_e_recusado_nao_cortado);
  RUN_TEST(test_base_assinatura_anti_replay);
  return UNITY_END();
}
