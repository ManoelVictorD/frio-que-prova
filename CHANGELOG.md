# Changelog — frio-que-prova

## [Não publicado]

### Corrigido
- Marcador do console-check atualizado para o texto atual da faixa segura e timeout da espera passado na posição correta, sem afrouxar o gate de console silencioso (auditoria quíntupla de 2026-12-25).
- Baselines visuais dos três viewports atualizadas com as capturas revisadas do CI, com teto de diff intacto.

## Fechamento da quíntupla — 2026-12-17

- Pins PlatformIO atualizados (espressif32 9.0.0, DallasTemperature 4.1.0) e vigia semanal de frescor do firmware (Dependabot não cobre PlatformIO).
- `docs/ESPECIALISTAS.md` ESP-01–21 e `docs/ARSENAL-2026-12-17.md`.

## 1.0.2 — 2026-12-17

- Correções da auditoria quíntupla (passadas 3/4): falha de sensor não
  fecha excursão nem emite fim falso e normal→sem-sensor alerta
  (firmware e simulador com a mesma semântica, lacuna marcada);
  excursão em andamento persiste na NVS e sobrevive ao apagão;
  histerese de 0,3 °C contra rajada; JSON do webhook com escape,
  temperatura inválida como `null`, truncamento recusado e HMAC
  anti-replay (timestamp + nonce persistido). Regressões nomeadas
  no Unity e no Vitest.

## 1.0.1 — 2026-12-17

- Canário A49 plantado (README + THREAT-MODEL, URL nunca acessada); axe-core real (violação do dossiê corrigida), regressão visual pixelmatch com baselines, performance budget com ratchet medido, estado carregando; matriz A65 ligada no README e auditoria AUD-01–09 em `docs/AUDITORIA-ESPECIALIZADA.md`.

## 1.0.0 — 2026-12-17

- Lançamento: guardião da cadeia do frio (faixa 2–8 °C) para geladeira
  de vacina/insulina, nascido do calor extremo e dos cortes de energia
  de dezembro de 2026.
- Simulador sem hardware (Pages): cinco cenários (dia normal, apagão em
  onda de calor, porta mal fechada, congelamento, sensor falhando),
  gráfico contínuo com faixa sombreada, dossiê de excursão lateral e
  exportação `.txt`/`.csv`/`.json`.
- Firmware ESP32 (PlatformIO): DS18B20 a cada minuto, LED + buzzer,
  botão de silêncio, anel de excursões na NVS, webhook local assinado
  (HMAC) para repasse ao WhatsApp pela automação da casa.
- Testes: Vitest com cobertura e mutação dirigida, fuzz de 10 mil
  séries, Unity nativo da lógica; CI completo de segurança; Pages.
- Canário A49 pendente de plantio com trava ativa (exceção declarada).
