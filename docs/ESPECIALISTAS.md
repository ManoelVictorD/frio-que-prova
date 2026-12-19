# Especialistas por disciplina — frio-que-prova (A110/F93)

Camada adicional aos 9 auditores AUD-01–09 e à auditoria mecânica/quíntupla:
nenhum substitui o outro, ambos crescem, nada diminui (Manoel, 17/12/2026 09:22).
Achado de especialista que vira critério geral entra também no auditor/detector
correspondente na mesma passada.

**Amarração:** vereditos conferidos sobre o HEAD base `29f776bd00bbd69ee3ee0f23fb6899d46eef92be` mais as correções
do commit de fechamento da quíntupla de 17/12/2026 que introduz este arquivo.
**Evidência local desta passada:** simulador 22 testes verdes e typecheck; bloqueante sem-sensor confirmado fechado (firmware + simulador); frescor PlatformIO verde
Referência (arsenal/skill da disciplina + baseline A1–A110) → decisão → evidência
em cada linha; departamento sem superfície é N/A justificado, nunca pulado.

| ID | Departamento | Veredito | Referência → decisão → evidência |
|---|---|---|---|
| ESP-01 | Produto/requisitos | PASSA | baseline/arsenal da disciplina → prova de cadeia do frio (vacina/insulina): excursão fora de 2–8 °C registrada sem inventar fim |
| ESP-02 | Arquitetura de software | PASSA | baseline/arsenal da disciplina → firmware ESP32 (tracker puro em header) + simulador TS com a mesma semântica + web Vite |
| ESP-03 | UX/UI/design system | PASSA | baseline/arsenal da disciplina → dossiê web próprio com estados e lacuna de sensor explícita |
| ESP-04 | Front-end | PASSA | baseline/arsenal da disciplina → TS, textContent-only, CSP connect-src none, console zero |
| ESP-05 | Back-end/API | N/A | sem servidor/API/banco: superfície inexistente; o aplicável (validação local, contratos internos) está em ESP-02/11/14 |
| ESP-06 | Dados/BI | PASSA | baseline/arsenal da disciplina → cenários sintéticos declarados; faixa 2–8 °C referenciada; frescor versionado |
| ESP-07 | Mobile | N/A | sem app mobile/loja: superfície inexistente; responsivo web conferido em ESP-03/16 |
| ESP-08 | Desktop | N/A | sem app desktop empacotado: superfície inexistente |
| ESP-09 | IoT/embarcado | PASSA | baseline/arsenal da disciplina → DS18B20, NVS anel + snapshot da excursão em andamento, histerese 0,3 °C, LED/buzzer, webhook LAN HMAC anti-replay; HIL nomeado na matriz |
| ESP-10 | Cloud/DevOps/SRE | PASSA | baseline/arsenal da disciplina → CI com build PlatformIO+Unity e Pages; custo zero |
| ESP-11 | Segurança ofensiva | PASSA | baseline/arsenal da disciplina → sensor que some no meio da excursão, apagão, JSON hostil no webhook e replay atacados em teste |
| ESP-12 | Segurança defensiva/AppSec | PASSA | baseline/arsenal da disciplina → parsing anti-SSRF de URL local, secrets.h fora do git, escape JSON real, canário A49 |
| ESP-13 | Privacidade/LGPD/governança IA | PASSA | baseline/arsenal da disciplina → temperatura de equipamento, sem dado pessoal; webhook só LAN assinado |
| ESP-14 | QA/testes todas camadas | PASSA | baseline/arsenal da disciplina → Unity + Vitest com regressões sem-sensor/apagão, fuzz de séries, harness g++ -Werror |
| ESP-15 | Performance | PASSA | baseline/arsenal da disciplina → checkpoint NVS de 10 min contra desgaste; budget web no CI |
| ESP-16 | Acessibilidade | PASSA | baseline/arsenal da disciplina → axe e gate visual 3 viewports da web |
| ESP-17 | Código limpo/higiene | PASSA | baseline/arsenal da disciplina → typecheck TS + compilação C++ com warnings como erro no harness/CI |
| ESP-18 | Documentação/DX | PASSA | baseline/arsenal da disciplina → arquitetura, fiação, WhatsApp/webhook, matriz e auditoria especializada |
| ESP-19 | Release/supply chain | PASSA | baseline/arsenal da disciplina → libs PlatformIO pinadas por versão + Dependabot, lock web com integrity, SBOM |
| ESP-20 | Observabilidade/incidente | PASSA | baseline/arsenal da disciplina → alertas sem-sensor/excursão com timestamp+nonce; residual HTTP LAN declarado no threat model |
| ESP-21 | Dados/ML/IA | N/A | sem modelo/ML/IA própria: superfície inexistente; governança de IA não se aplica a este produto |

Canário A49: presente em README.md e THREAT-MODEL.md, conferido por leitura
de arquivo; URL nunca acessada.

## Fechamento classes novas — 2026-12-19 (ONDA G3)

HEAD base (sincronizado e relido antes da edicao): `d283a17c6624c28231b48b04c295240803de7091`.

Classes `wf-codeql-linguagens` e `gh-workflows-ativos`: nenhum workflow desativado na API (conferido ao vivo).
CodeQL em matriz com toda linguagem com codigo no repo (`c-cpp`, `javascript-typescript`, `python`),
`languages: ${{ matrix.language }}`, `category: "/language:${{ matrix.language }}"`,
suite `security-extended` , `c-cpp` com `build-mode: none` (sem autobuild de cross-compile) , job `codeql` criado com pins ja presentes no repo/actions.lock.
Race preventivo: `scripts/format-check.mjs` reescrito(s) sem TOCTOU (Dirent + leitura por fd, symlink nao seguido), executado(s) localmente verde(s) antes do push. Regra permanente: linguagem nova com
codigo entra na matriz CodeQL com categoria propria e workflow
desativado e falha a corrigir na mesma passada, nunca estado aceito.

| Auditor | Veredito | Evidencia 2026-12-19 |
|---|---|---|
| AUD-01 Design/personalidade | PASSA | Interface inalterada nesta passada; identidade e evidencia anteriores preservadas |
| AUD-02 Layout visual | PASSA | Nenhum arquivo de interface alterado; baselines preservados |
| AUD-03 UX/responsivo | PASSA | Fluxo do usuario inalterado |
| AUD-04 Acessibilidade/performance | PASSA | Budgets e gates existentes intactos |
| AUD-05 Front-end/console | PASSA | Front-end inalterado; console-zero mantido |
| AUD-06 Back-end/dados/seguranca | PASSA | CodeQL cobre todas as linguagens, workflows ativos, sem supressao |
| AUD-07 Full stack | PASSA | CI completo no HEAD resultante desta passada |
| AUD-08 Arsenal aplicado | PASSA | Cobertura total de linguagem e CI sempre ativo incorporados |
| AUD-09 Cetico | PASSA | Diff conferido contra as classes; nada enfraquecido nem suprimido |
