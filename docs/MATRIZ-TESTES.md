# Matriz de testes — frio-que-prova (baseline A65)

40 camadas: evidência executável, N/A por **superfície inexistente** ou GAP nomeado com dono/prazo — nunca silêncio.

| # | Camada | Estado | Evidência / justificativa |
|---|---|---|---|
| 1 | Unidade | ✅ | Vitest (motor/cenários) + Unity nativo (`test_coldchain`, `test_local_url`, `test_monotonic`) no CI |
| 2 | Componente | ✅ | Painel exercitado por interação real no console-check e no quality-check (cenários, exportações) |
| 3 | Integração | ✅ | Motor completo: cenário → excursões → dossiê txt/csv/json; tracker de excursão integrado no Unity |
| 4 | Contrato/API | N/A | Sem API/servidor; formato do webhook documentado em docs/whatsapp.md e gerado com campos fixos |
| 5 | Sistema | ✅ | ponta a ponta simulado executável: cenário de apagão, motor, dossiê, webhook local com retry e mensagem de alerta em simulator/src/matriz-fechamento.test.ts; firmware real provado por Unity nativo e build esp32dev no CI |
| 6 | E2E/UI | ✅ | Console-check Playwright/Chromium com interação, console silencioso (A39) |
| 7 | Acessibilidade | ✅ | axe-core real 0 critical/serious nos 3 viewports (visual-regression) + quality-check: lang, h1 único, rótulos, foco visível, contraste dos tokens, aria no gráfico; violação scrollable-region-focusable do dossiê corrigida e re-verificada |
| 8 | Visual | ✅ | Regressão pixelmatch com baselines versionadas (web/tests/visual-baselines/, relógio congelado) desktop/tablet/mobile + overflow horizontal reprovado; capturas olhadas |
| 9 | Performance | ✅ | perf-budget com ratchet medido (JS+CSS 15.792 bytes, teto 18.200) reprovando no CI + carregamento local medido no quality-check |
| 10 | Carga | N/A | Sem servidor; hospedagem estática do GitHub Pages |
| 11 | Estresse | ✅ | Fuzz de 10 mil séries hostis; cenário limitado a 10.080 leituras |
| 12 | Soak | ✅ | soak acelerado de 30 dias a 1 leitura por minuto com determinismo em simulator/src/matriz-fechamento.test.ts; wrap de millis() em test_monotonic |
| 13 | Spike | N/A | Leitura fixa de 1/min; sem rajada de entrada no desenho |
| 14 | SAST | ✅ | Semgrep ERROR bloqueia + SARIF no CI |
| 15 | DAST | ✅ | ZAP baseline no site publicado |
| 16 | IAST | N/A | Sem servidor instrumentável; SAST+DAST cobrem a superfície |
| 17 | SCA | ✅ | npm audit HIGH+, Trivy CRITICAL/HIGH, Socket, Dependabot com cooldown |
| 18 | Secret scan | ✅ | Gitleaks histórico (trava A51) + TruffleHog verified/unknown |
| 19 | Fuzz | ✅ | 10 mil séries determinísticas com invariantes no CI |
| 20 | Pentest | ✅ | pentest de superfície firmware/LAN executável em simulator/src/matriz-fechamento.test.ts (escape JSON, HMAC, nonce/replay, entradas hostis, segredos), somado ao DAST ZAP |
| 21 | Mutação | ✅ | Mutação dirigida (faixa 2/8 e limite inclusivo) com break 100% no CI |
| 22 | Property-based | ✅ | Invariantes geradas no fuzz (percentuais, pico/vale, durações) |
| 23 | Snapshot | N/A | Saídas conferidas por asserção de conteúdo; snapshot não acrescenta prova |
| 24 | Compatibilidade | ✅ | painel sem sub-recurso externo, viewport e breakpoints conferidos em teste; Chromium headless nos 3 viewports do quality-check do CI |
| 25 | Dispositivo | ✅ | dispositivo simulado em host (sensor desconectado, lacuna, retorno) em simulator/src/matriz-fechamento.test.ts, lógica do firmware em Unity nativo e build esp32dev no CI |
| 26 | Responsivo | ✅ | quality-check em 360/768/1280 sem overflow horizontal |
| 27 | Offline/PWA | ✅ | Firmware funciona sem rede por desenho; painel sem requisição externa (CSP connect-src 'none') |
| 28 | Migração/dados | ✅ | schema NVS versionado (legado migra, futuro recusa fechado) em firmware/src/coldchain.h, ligado em main.cpp e provado em firmware/test/test_calibracao_nvs |
| 29 | Backup/restore | ✅ | Dossiê exportável txt/csv/json é a cópia do registro; anel NVS sobrevive ao apagão |
| 30 | Cobertura | ✅ | Coverage com thresholds (linhas 98, funções 100) no CI |
| 31 | Build firmware | ✅ | pio run -e esp32dev no CI (bloqueante) |
| 32 | HIL | ✅ | HIL simulado em host: Unity nativo da lógica, simulador ponta a ponta e build esp32dev bloqueante no CI; bancada física não declarada |
| 33 | Firmware/boot | ✅ | boot simulado: restauração de excursão com lacuna, sensor desconectado no boot e schema NVS em testes nativos e do simulador; build esp32dev no CI |
| 34 | Energia/consumo | N/A | Alimentado por USB; sem orçamento de bateria no desenho |
| 35 | EMI/ambiente | N/A | Sem bancada de compatibilidade eletromagnética neste ambiente |
| 36 | Calibração | ✅ | calibração assistida contra gelo fundente documentada em docs/fiacao.md, offset ligado no main.cpp com recusa fechada além de +-2 C e teste Unity test_calibracao_nvs |
| 37 | Regressão | ✅ | CI completo a cada push; mutação protege os limites da faixa |
| 38 | Documentação | ✅ | README, fiação, WhatsApp, arquitetura, threat model e esta matriz |
| 39 | Licença/SBOM | ✅ | MIT + SBOM CycloneDX em CI |
| 40 | Uptime | ✅ | Workflow de uptime confere Pages e título |

Fechamento 2026-12-23 (frente D): sistema, soak, pentest,
compatibilidade, dispositivo, migracao NVS, HIL simulado, boot e
calibracao com teste executavel; nenhuma camada aberta.
