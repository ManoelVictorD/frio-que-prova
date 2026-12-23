// Calibracao assistida e schema NVS versionado (2026-12-23).
#include <unity.h>

#include "coldchain.h"

using frio::AvaliarSchemaNvs;
using frio::CalibrarLeitura;
using frio::Classificar;
using frio::Estado;
using frio::MigracaoNvs;

void setUp() {}
void tearDown() {}

static void test_calibracao_contra_referencia() {
  // Gelo fundente: sensor le 0,4 C, offset medido -0,4 C.
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, CalibrarLeitura(0.4f, -0.4f));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 7.9f, CalibrarLeitura(8.3f, -0.4f));
  TEST_ASSERT_EQUAL(Estado::kNormal, Classificar(CalibrarLeitura(8.3f, -0.4f)));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.0f, CalibrarLeitura(5.0f, 0.0f));
}

static void test_calibracao_absurda_reprova_fechado() {
  TEST_ASSERT_EQUAL(Estado::kSemSensor, Classificar(CalibrarLeitura(5.0f, 2.5f)));
  TEST_ASSERT_EQUAL(Estado::kSemSensor, Classificar(CalibrarLeitura(5.0f, -3.0f)));
  // Sensor desconectado continua desconectado, offset nao inventa leitura.
  TEST_ASSERT_EQUAL(Estado::kSemSensor,
                    Classificar(CalibrarLeitura(frio::kDisconnectedC, 0.5f)));
}

static void test_schema_nvs_versionado() {
  TEST_ASSERT_EQUAL(MigracaoNvs::kAtual, AvaliarSchemaNvs(1));
  TEST_ASSERT_EQUAL(MigracaoNvs::kLegadoMigrado, AvaliarSchemaNvs(0));
  TEST_ASSERT_EQUAL(MigracaoNvs::kFuturaRecusada, AvaliarSchemaNvs(2));
  TEST_ASSERT_EQUAL(MigracaoNvs::kFuturaRecusada, AvaliarSchemaNvs(999));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_calibracao_contra_referencia);
  RUN_TEST(test_calibracao_absurda_reprova_fechado);
  RUN_TEST(test_schema_nvs_versionado);
  return UNITY_END();
}
