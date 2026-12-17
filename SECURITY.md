# Segurança — frio-que-prova

## Reportar uma vulnerabilidade

Use o **Private Vulnerability Reporting** do GitHub neste repositório
(aba Security → Report a vulnerability) ou escreva para
victorduarterabelo@gmail.com. Não abra issue pública com detalhe
explorável antes da correção. Resposta inicial em até 7 dias.

## Escopo e desenho

- Painel web estático (GitHub Pages), zero dependências de runtime, zero
  requisições a terceiros, CSP via meta + frame-buster, console silencioso.
- Firmware ESP32 local: alerta só na rede de casa (webhook restrito a
  endereço local, assinado com HMAC, fail-closed). Nenhum dado pessoal é
  coletado, armazenado ou transmitido.
- Segredos (Wi-Fi/webhook) vivem em `firmware/src/secrets.h`, fora do git
  (`.gitignore` + Gitleaks + TruffleHog + secret scanning com push protection).

## Controles em CI

Testes (simulador com cobertura e mutação + Unity nativo), lint,
typecheck, build web e firmware ESP32, `npm audit` (HIGH/CRITICAL
bloqueiam), Gitleaks com `[extend] useDefault` (trava A51), TruffleHog
com verificação de validade, Trivy (SARIF), Semgrep (SARIF), ZAP baseline
contra o site publicado, OSSF Scorecard, Socket Firewall, SBOM
CycloneDX, dependency review em PR, zizmor nos workflows e actions
fixadas por SHA com `actions.lock` verificado. Dependabot com cooldown
de 7 dias.

## Segurança física (não é só software)

Sensor de baixa tensão alimentado por USB; sonda pelo vão da borracha da
porta, sem furar o gabinete da geladeira. Registro indicativo — não
substitui monitoramento regulado.
