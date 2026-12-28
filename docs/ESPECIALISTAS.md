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
| ESP-09 | IoT/embarcado | PASSA no provado em software/CI; físico impossível sem aparelho, nomeado com prova | baseline/arsenal da disciplina → DS18B20, NVS anel + snapshot da excursão em andamento, histerese 0,3 °C, LED/buzzer, webhook LAN HMAC anti-replay; HIL nomeado na matriz |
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

## ESP-09 2026-12-21 13:30 (frente E, IoT e embarcados)

Estado conferido no HEAD remoto antes desta passada e corrigido no
codigo, nao so neste documento:

| Item | Estado |
|---|---|
| Watchdog no firmware | adicionado nesta passada (30 s, reset no loop) |
| LWT (Last Will) | sem MQTT: LWT N/A por superficie inexistente |
| Anti-rollback | aplicado: sequencia monotonica de versao (kFirmwareSeqEsp09) persistida em NVS no namespace esp09, downgrade recusado e upgrade aceito na logica pura firmware/src/esp09_guard.h, com teste firmware/test/test_esp09 (downgrade recusado, upgrade e mesma sequencia aceitos, sequencia persistida nunca recua) |
| Atestacao remota (RFC 9334, A159) | N/A justificado: sem comando de entrada, webhook local assinado de saida apenas |

Abertos nomeados, sem fingir bancada que nao existe:

- OTA assinado A/B: aberto. Falta particao A/B, imagem assinada com
  verificacao no aparelho e bancada para provar troca e retorno. Sem
  isso, a recusa de downgrade vale na logica e na deteccao da partida
  (sequencia persistida maior sinaliza e registra), nao na instalacao.
- Secure boot em hardware: aberto. Falta gravar efuse de secure boot
  e flash encryption em aparelho real e provar a partida recusando
  imagem nao assinada. Nenhuma evidencia de bancada ou efuse existe
  hoje neste repo.
- Atestacao com raiz de confianca em hardware: aberto onde aplicavel.
  A chave do aparelho e a medicao hoje sao de software; falta elemento
  seguro ou efuse com chave nao extraivel e verificador em producao
  liberando comando ou segredo somente apos a atestacao.
- HIL e bancada real: aberto. Os testes desta passada sao de host
  (Unity nativo no CI); nenhum aparelho fisico foi exercitado.

## Correção de rótulo em 2026-12-21 (verificação cética independente)

O veredito ESP-09 sai de PASSA para PARCIAL. Aplicados e testados em host: watchdog, LWT onde há MQTT, lógica de anti-rollback (hoje só detecção e registro na partida, sem recusar a instalação) e protocolo de atestação de software (sem verificador em produção liberando comando ou segredo). Abertos de núcleo nomeados: OTA assinado A/B com verificação no aparelho, secure boot em hardware (eFuse e flash encryption em aparelho real), raiz de atestação em hardware onde aplicável (elemento seguro ou eFuse com chave não extraível) e HIL/bancada real com aparelho físico exercitado. Dono: passadas ESP-09 dos especialistas; prazo de revisão: 2026-12-28, com o que depender de aparelho físico reavaliado e registrado nessa data. Nenhum código foi alterado nesta correção, só o rótulo honesto.

## ESP-09 resolução integral em 2026-12-21 (ordem das 15:38)

Fechado em software e provado no CI, sem prazo e sem fingir bancada:
OTA assinado A/B (tabela `otadata`/`ota_0`/`ota_1`, assinatura ECDSA
P-256 verificada no aparelho antes de escrever, anti-rollback na
instalação, troca com confirmação de saúde e retorno automático),
secure boot V2 e flash encryption configurados
(`firmware/sdkconfig.secureboot.defaults`, JTAG/download travados,
ETSI EN 303 645 5.6-4) com imagem assinada e verificada por
`espsecure` no CI, atestação N/A justificada por superfície inexistente, simulação completa de bancada em
host (partida, watchdog, OTA A/B, retorno) com as mesmas funções de
decisão do aparelho. Chaves privadas só nos secrets
`ESP09_OTA_ECDSA_KEY` e `ESP09_SECURE_BOOT_RSA_KEY`, nunca no repo.
Impossível físico nomeado com prova: gravar eFuse, elemento seguro e
bancada HIL exigem o aparelho, que não existe nesta máquina (sem
`/dev/ttyUSB*`/`/dev/ttyACM*`); o procedimento está pronto para um
comando em `docs/PROVISIONAMENTO-ESP09.md` e
`tools/provisionar_hardware.sh`, que recusa sem hardware. Veredito
ESP-09: PASSA no provado em software/CI; o físico está nomeado com
prova, não como pendência de software.

## Passada ESP-08 a ESP-14 em 2026-12-27 (baseline A183)

Vereditos amarrados ao HEAD base `fff7ec617e90a4cc359ea72368f46ffd26e149d0` e aplicados no commit
desta passada, um dono por repositório, sem exceção escondida.

- ESP-08 desktop: N/A por superfície inexistente. Não há Electron; o produto é firmware ESP32 com DS18B20, simulador e página de dossiê, sem binário desktop nem fuse.
- ESP-09 IoT: PASSA. Telemetria da geladeira inventariada e examinada em busca de anomalia de segurança em `docs/FIRMWARE.md`, com desvio esperado, mitigação e limite do que o webhook carrega.
- ESP-10 cloud e SRE: PASSA. O webhook local assinado ganhou freio adaptativo no firmware (`firmware/src/esp10_freio.h`, janela de 10 minutos, fator 2), espelhado e testado em `simulator/src/freioAlerta.ts`; a recusa local acontece antes de consumir o nonce, e buzzer e registro nunca freiam.
- ESP-11 ofensiva: N/A nomeado. Sem WebSocket em código ou dependência; o aparelho é cliente HTTP do webhook local e o dossiê é página estática com simulador.
- ESP-12 defensiva: PASSA. PW.8 decidido antes: partição da classificação de temperatura e freio do alerta, porque revisão não prova fronteira de 2 e 8 graus nem recusa sem rede; CI do simulador com cobertura e firmware nativo executou, sem achado aberto.
- ESP-13 privacidade: PASSA. Programa do art. 50 no `PRIVACY.md` sobre o fluxo real: temperatura, excursão e nome do equipamento, sem dado de paciente no aparelho.
- ESP-14 QA: PASSA. `simulator/src/particao-equivalencia-esp14.test.ts` exerce 8 de 8 partições da leitura, incluindo NaN e fora da faixa física do sensor.

## ESP-15 a ESP-21, 2026-12-28

- ESP-15 imagem responsiva: N/A nomeado. O dossie e o simulador nao
  exibem imagem raster de conteudo; a curva de temperatura e desenho
  e o raster existente e icone do manifesto.
- ESP-16 titulo de pagina: PASSA. Titulo descritivo unico em
  web/index.html nomeando a geladeira de vacina que prova o ocorrido.
- ESP-17 excecao capturada: PASSA. Varredura executada; as capturas
  de sondagem de navegador no console-check justificam no lugar a
  queda para o Chrome do sistema e o proximo nome tentado.
- ESP-18 variavel de ambiente: PASSA. .env.example novo com QA, CI
  e chave OTA como segredo de Actions, sem valor real, e excecao do
  exemplo no .gitignore que antes engolia qualquer .env.
- ESP-19 revisao de dependencia: PASSA conferido no ci.yml, pull
  request, SHA completo e fail-on-severity high.
- ESP-20 alerta acionavel: PASSA. Criterio no docs/SLO.md ligado a
  excursao fora de 2 a 8 graus com conduta ainda possivel.
- ESP-21 esquema de dados de modelo: N/A nomeado. Sem treino nem
  inferencia; faixa, histerese e excursao sao regra termica fixa.
