# Modelo de ameaças — frio-que-prova

Superfícies: painel web estático (Pages), simulador TypeScript, firmware
ESP32 local (DS18B20, LED/buzzer/botão, Wi-Fi e webhook local opcionais) e
a cadeia de suprimentos (npm, PlatformIO, GitHub Actions). Sem back-end,
sem contas, sem dado pessoal. Registro indicativo: decisão sobre
vacina/insulina nunca deve depender só deste aparelho.

## Ameaças e controles

| # | Ameaça | Controle |
|---|---|---|
| T1 | Segredo (Wi-Fi/webhook) commitado | `secrets.h` no `.gitignore`, Gitleaks `[extend]` (A51), TruffleHog verify, secret scanning + push protection, pre-commit |
| T2 | Dependência comprometida (npm/PlatformIO/Actions) | lockfiles, `npm audit`, Socket Firewall, Dependabot cooldown 7d, actions por SHA + `actions.lock`, dependency review |
| T3 | XSS / injeção no painel | zero `innerHTML` (só `textContent`/`createElementNS`), CSP `default-src 'self'; connect-src 'none'`, sem dependência externa |
| T4 | Clickjacking do painel | frame-buster em `main.ts` (Pages não permite `frame-ancestors` por header) |
| T5 | Alerta vazando da casa / forjado ou repetido (replay) na LAN | webhook só aceita endereço local por parsing real de URL/host (`local_url.h`), HMAC-SHA256 sobre `<timestamp>.<nonce>.<corpo>` (`X-Frio-Signature`/`X-Frio-Timestamp`/`X-Frio-Nonce`, nonce monotônico persistido na NVS), JSON com escape real e recusa de truncamento (`webhook.h`), fail-closed sem segredo; payload sem dado pessoal. Residual declarado: HTTP puro na LAN e mDNS `.local` podem ser observados/forjados por quem já está na rede — a assinatura prova origem, não confidencialidade; receptor deve rejeitar timestamp fora de ±5 min e nonce repetido |
| T6 | Leitura absurda do sensor (desconectado = −127 °C, NaN) | saneamento com faixa física −40…85 °C, estado "sem sensor" explícito com alerta na transição (inclusive a partir do normal), falha de sensor nunca fecha excursão nem emite fim falso — excursão fica aberta com lacuna marcada, mesma semântica firmware×simulador com regressão nomeada, fuzz em CI |
| T7 | Apagão apaga a prova | excursões fechadas em NVS (anel de 32) e excursão EM ANDAMENTO persistida (checkpoint em transição/pico/vale ou 10 min) e restaurada no boot com lacuna marcada — tempo desligado nunca é inventado; registro local não depende de nuvem |
| T8 | Confiança excessiva no registro | aviso honesto no painel, README e firmware: não substitui monitoramento regulado nem calibração |
| T9 | Workflow comprometido (token, script injection) | permissões mínimas por job, `persist-credentials: false`, zizmor, timeout em todo job, sem `pull_request_target` |
| T10 | Alerta repetido ou perdido | alerta só nas transições (entrou/saiu/sem sensor/sensor voltou), histerese de 0,3 °C contra rajada no limite; buzzer com silêncio temporário por botão físico; LED permanente mostra o estado |
| T11 | Relógio errado invalida o horário da prova | NTP quando há Wi-Fi (sem autenticação — residual: horário forjável na LAN, duração monotônica não depende dele); sem horário válido o registro marca `sem-horario-ntp` em vez de inventar; ISO com offset `-03:00`; duração por relógio monotônico de 64 bits |
| T12 | Instalação insegura | sensor de baixa tensão, sonda pelo vão da porta sem furar gabinete, guia de fiação com aviso |

## Cobertura por catálogo (A57–A64)

- **A57 — catálogo autoritativo:** ameaças mapeadas contra OWASP Top
  10:2025 (web), OWASP IoT Top 10 e catálogo interno de ameaças.
  Cobertura absoluta não é declarada; gaps nomeados abaixo.
- **A58 — ASVS por risco:** painel estático sem autenticação — ASVS L1 nos
  itens aplicáveis (validação de entrada, CSP, sem dado sensível). Sem
  sessão, upload ou API: autenticação/autorização são N/A por superfície
  inexistente.
- **A59 — LLM/agente/MCP:** N/A por superfície inexistente — não há IA,
  agente nem MCP neste projeto; nenhum texto externo é executado.
- **A60 — KEV ∩ inventário:** dependências de runtime zero no painel;
  devDependencies e bibliotecas do firmware conferidas contra alertas do
  Dependabot e KEV na auditoria recorrente do programa.
- **A61 — SLSA/proveniência:** SBOM CycloneDX em CI, actions por SHA com
  lockfile verificado, build a partir dos lockfiles. Release assinada de
  firmware é gap nomeado (distribuição é via código-fonte).
- **A62 — superfície IoT:** trilha própria — sensor local, sem porta
  aberta no ESP32, sem OTA, sem nuvem, webhook local assinado
  fail-closed. Secure boot, flash encryption, debug fechado e OTA
  assinado são GAP nomeado abaixo — não silenciados.
- **A63 — humano/físico:** botão físico silencia o buzzer (acesso físico
  ao local é o perímetro); sonda mal posicionada é o maior erro prático —
  guia de posicionamento em `docs/fiacao.md`.
- **A64 — resposta a incidente:** plano em `docs/INCIDENT-RESPONSE.md`,
  exercitado na auditoria recorrente do programa.

## Canário (A49)

- **Canary token (A49) plantado em 17/12/2026:** https://mg7xe4al0uxus15nbh6j0xhm5.canarytokens.com/ —
  tripwire de detecção (web bug, memo conforme o repositório); se
  alguém acessar, o alerta chega ao e-mail do mantenedor. Nunca
  acessada por nós; a trava `canary-trava` confere a presença aqui e
  no README sem acessar a URL.

## Gaps nomeados (dono: Pôti, prazo: 2026-12-24)

- Secure boot / flash encryption / OTA assinado no ESP32.
- Calibração assistida do DS18B20 contra termômetro de referência.
