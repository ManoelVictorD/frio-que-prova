// Testes nativos (Unity) da lógica da cadeia do frio.
#include <unity.h>

#include "coldchain.h"

using frio::Classificar;
using frio::Estado;
using frio::ExcursionTracker;

void test_limites_da_faixa(void) {
  TEST_ASSERT_EQUAL(Estado::kNormal, Classificar(2.0f));
  TEST_ASSERT_EQUAL(Estado::kNormal, Classificar(8.0f));
  TEST_ASSERT_EQUAL(Estado::kExcursaoAlta, Classificar(8.1f));
  TEST_ASSERT_EQUAL(Estado::kExcursaoBaixa, Classificar(1.9f));
}
void test_sensor_desconectado_e_nan(void) {
  TEST_ASSERT_EQUAL(Estado::kSemSensor, Classificar(-127.0f));
  TEST_ASSERT_EQUAL(Estado::kSemSensor, Classificar(0.0f / 0.0f));
  TEST_ASSERT_EQUAL(Estado::kSemSensor, Classificar(200.0f));
}
void test_excursao_inicio_pico_duracao(void) {
  ExcursionTracker t;
  TEST_ASSERT_FALSE(t.Update(0, 4.0f));
  TEST_ASSERT_TRUE(t.Update(60000, 9.0f));       // entrou
  TEST_ASSERT_FALSE(t.Update(120000, 12.5f));    // pico
  TEST_ASSERT_FALSE(t.Update(180000, 10.0f));
  TEST_ASSERT_EQUAL_UINT64(120000, t.DuracaoAtualMs(180000));
  TEST_ASSERT_TRUE(t.Update(240000, 7.0f));      // saiu
  TEST_ASSERT_TRUE(t.tem_fechada);
  TEST_ASSERT_EQUAL_UINT64(60000, t.fechada_inicio_ms);
  TEST_ASSERT_EQUAL_UINT64(180000, t.fechada_duracao_ms);
  TEST_ASSERT_EQUAL_FLOAT(12.5f, t.fechada_pico_c);
  TEST_ASSERT_EQUAL_UINT32(1, t.total_excursoes);
}
void test_excursao_baixa_e_sem_sensor_fecha(void) {
  ExcursionTracker t;
  TEST_ASSERT_TRUE(t.Update(0, -1.0f));
  TEST_ASSERT_FALSE(t.Update(60000, -3.0f));
  TEST_ASSERT_TRUE(t.Update(120000, -127.0f));  // sem sensor fecha e registra
  TEST_ASSERT_EQUAL_FLOAT(-3.0f, t.fechada_vale_c);
  TEST_ASSERT_FALSE(t.em_excursao);
}
void test_duas_excursoes(void) {
  ExcursionTracker t;
  t.Update(0, 9.0f); t.Update(60000, 4.0f);
  t.Update(120000, 1.0f); t.Update(180000, 4.0f);
  TEST_ASSERT_EQUAL_UINT32(2, t.total_excursoes);
}
int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_limites_da_faixa);
  RUN_TEST(test_sensor_desconectado_e_nan);
  RUN_TEST(test_excursao_inicio_pico_duracao);
  RUN_TEST(test_excursao_baixa_e_sem_sensor_fecha);
  RUN_TEST(test_duas_excursoes);
  return UNITY_END();
}
