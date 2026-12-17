// Testes nativos (Unity) da lógica da cadeia do frio.
#include <unity.h>

#include "coldchain.h"

using frio::Classificar;
using frio::Estado;
using frio::Evento;
using frio::ExcursionTracker;
using frio::SnapshotExcursao;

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
// Regressão 3.1 (auditoria 17/12): falha de sensor NÃO fecha excursão
// nem emite fim falso; a excursão fica aberta com lacuna marcada.
void test_regressao_sem_sensor_nao_fecha_excursao(void) {
  ExcursionTracker t;
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kExcursaoInicio), static_cast<int>(t.UpdateEvento(0, -1.0f)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kNenhum), static_cast<int>(t.UpdateEvento(60000, -3.0f)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kSemSensor), static_cast<int>(t.UpdateEvento(120000, -127.0f)));
  TEST_ASSERT_TRUE(t.em_excursao);
  TEST_ASSERT_TRUE(t.com_lacuna);
  TEST_ASSERT_FALSE(t.tem_fechada);
  // Repetido não realerta; volta ainda fora continua a MESMA excursão.
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kNenhum), static_cast<int>(t.UpdateEvento(180000, -127.0f)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kSensorVoltou), static_cast<int>(t.UpdateEvento(240000, -2.0f)));
  TEST_ASSERT_TRUE(t.em_excursao);
  TEST_ASSERT_EQUAL_UINT32(1, t.total_excursoes);
  TEST_ASSERT_EQUAL_UINT64(120000, t.lacuna_ms);
  // Volta normal (fora da margem) fecha com a lacuna registrada.
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kExcursaoFim), static_cast<int>(t.UpdateEvento(300000, 4.0f)));
  TEST_ASSERT_TRUE(t.fechada_com_lacuna);
  TEST_ASSERT_EQUAL_UINT64(120000, t.fechada_lacuna_ms);
  TEST_ASSERT_EQUAL_FLOAT(-3.0f, t.fechada_vale_c);
}
// Regressão 3.1: normal→sem-sensor é transição que alerta.
void test_regressao_normal_para_sem_sensor_alerta(void) {
  ExcursionTracker t;
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kNenhum), static_cast<int>(t.UpdateEvento(0, 4.0f)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kSemSensor), static_cast<int>(t.UpdateEvento(60000, -127.0f)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kNenhum), static_cast<int>(t.UpdateEvento(120000, -127.0f)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kSensorVoltou), static_cast<int>(t.UpdateEvento(180000, 4.0f)));
  TEST_ASSERT_FALSE(t.em_excursao);
  TEST_ASSERT_EQUAL_UINT32(0, t.total_excursoes);
}
// Regressão 3.2: excursão em andamento sobrevive ao apagão (snapshot).
void test_regressao_snapshot_restaura_apos_apagao(void) {
  ExcursionTracker t;
  t.UpdateEvento(0, 9.0f);
  t.UpdateEvento(600000, 12.0f);
  const SnapshotExcursao snap = t.TirarSnapshot(600000);
  ExcursionTracker restaurado;  // relógio monotônico zerou no boot
  TEST_ASSERT_TRUE(restaurado.Restaurar(snap, 5000));
  TEST_ASSERT_TRUE(restaurado.em_excursao);
  TEST_ASSERT_TRUE(restaurado.com_lacuna);  // tempo desligado é lacuna
  TEST_ASSERT_EQUAL_FLOAT(12.0f, restaurado.pico_c);
  TEST_ASSERT_EQUAL_UINT32(1, restaurado.total_excursoes);
  TEST_ASSERT_EQUAL_UINT64(600000, restaurado.DuracaoAtualMs(5000));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kExcursaoFim), static_cast<int>(restaurado.UpdateEvento(65000, 4.0f)));
  TEST_ASSERT_TRUE(restaurado.fechada_com_lacuna);
  // Snapshot implausível não vira prova inventada.
  SnapshotExcursao ruim = snap;
  ruim.pico_c = -127.0f;
  ExcursionTracker outro;
  TEST_ASSERT_FALSE(outro.Restaurar(ruim, 0));
  TEST_ASSERT_FALSE(outro.em_excursao);
}
// Regressão 3.2: histerese contra rajada na oscilação do limite.
void test_regressao_histerese_sem_rajada(void) {
  ExcursionTracker t;
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kExcursaoInicio), static_cast<int>(t.UpdateEvento(0, 8.1f)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kNenhum), static_cast<int>(t.UpdateEvento(60000, 7.9f)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kNenhum), static_cast<int>(t.UpdateEvento(120000, 8.1f)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kNenhum), static_cast<int>(t.UpdateEvento(180000, 7.9f)));
  TEST_ASSERT_EQUAL_UINT32(1, t.total_excursoes);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(Evento::kExcursaoFim), static_cast<int>(t.UpdateEvento(240000, 7.0f)));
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
  RUN_TEST(test_regressao_sem_sensor_nao_fecha_excursao);
  RUN_TEST(test_regressao_normal_para_sem_sensor_alerta);
  RUN_TEST(test_regressao_snapshot_restaura_apos_apagao);
  RUN_TEST(test_regressao_histerese_sem_rajada);
  RUN_TEST(test_duas_excursoes);
  return UNITY_END();
}
