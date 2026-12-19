# Frio que Prova

**A geladeira de vacina e insulina que prova o que aconteceu.**

Onda de calor de 41 °C, tempestade e corte de energia: a geladeira sai da
faixa de conservação de **2–8 °C** e ninguém sabe por quanto tempo nem até
que temperatura chegou. Sem registro, a decisão de manter ou descartar
vacina/insulina vira chute — caro ou perigoso.

O **frio-que-prova** é um guardião de baixo custo: **ESP32 + sensor DS18B20**
dentro da geladeira, leitura a cada minuto, **registro local com horário**
(sobrevive ao apagão), **buzzer** na excursão, **alerta por WhatsApp** via
automação local e **dossiê de excursão exportável** (início, pico, vale,
duração e exposição em °C·min fora da faixa).

▶ **Simulador sem hardware:** https://manoelvictord.github.io/frio-que-prova/
— cenários de apagão em onda de calor, porta mal fechada, congelamento e
sensor falhando, com gráfico contínuo, faixa 2–8 °C sombreada e dossiê ao
lado, exportável em `.txt`, `.csv` e `.json`.

> **Aviso honesto:** registro indicativo de sensor de baixo custo. **Não
> substitui monitoramento regulado**, calibração nem a decisão do
> responsável técnico sobre o uso do produto após uma excursão.

## Captura de tela

![Captura de tela da interface do projeto](web/tests/visual-baselines/desktop.png)

## Como funciona

| Parte | O que faz |
|---|---|
| `firmware/` | ESP32 (PlatformIO): DS18B20 a cada minuto, LED verde/vermelho, buzzer (botão silencia 30 min), anel de excursões na NVS, webhook local assinado (HMAC) |
| `simulator/` | Motor da cadeia do frio em TypeScript (classificação, excursões, dossiê) com testes e fuzz |
| `web/` | Painel/simulador no navegador (Vite + TypeScript, zero dependências de runtime, zero requisições externas) |
| `docs/fiacao.md` | Materiais e ligações |
| `docs/whatsapp.md` | Modelo do alerta e integração WhatsApp sem credencial no aparelho |

Sem Wi-Fi, o aparelho apita e registra igual. Com Wi-Fi, o alerta sai só
para a **rede de casa** (webhook local assinado, fail-closed), e a sua
automação repassa ao WhatsApp — nenhuma credencial de WhatsApp mora no
ESP32.

## Rodar localmente

```bash
cd simulator && npm ci && npm test          # motor + cobertura
cd web && npm ci && npm run dev             # simulador no navegador
cd firmware && pio test -e native           # lógica em host (Unity)
cd firmware && pio run -e esp32dev          # build do firmware
```

## Faixa e fontes (frescor)

- **2–8 °C**: faixa de conservação de vacinas e insulinas na rede de frio
  (referência consolidada Ministério da Saúde/OMS), conferida em
  **dezembro de 2026**. Abaixo de 2 °C também é excursão (congelamento).
- **Contexto**: calor extremo (41 °C, INMET) com tempestades e cortes de
  energia no Brasil em **dezembro de 2026** — o cenário do simulador.

## Segurança

Sem conta, sem rastreamento, sem requisição externa na página (CSP
restritiva). Firmware sem segredo embutido (`secrets.h` fora do Git),
webhook só local com HMAC e fail-closed. Detalhes em
[THREAT-MODEL.md](THREAT-MODEL.md) e [SECURITY.md](SECURITY.md).
Matriz de testes por camada (A65): [docs/MATRIZ-TESTES.md](docs/MATRIZ-TESTES.md) ·
Auditoria especializada AUD-01–09: [docs/AUDITORIA-ESPECIALIZADA.md](docs/AUDITORIA-ESPECIALIZADA.md).

- **Canary token (A49) plantado em 17/12/2026:** https://mg7xe4al0uxus15nbh6j0xhm5.canarytokens.com/ —
  tripwire de detecção (web bug, memo conforme o repositório); se
  alguém acessar, o alerta chega ao e-mail do mantenedor. Nunca
  acessada por nós; a trava `canary-trava` confere a presença aqui e
  no THREAT-MODEL sem acessar a URL.

## Licença

MIT — ver [LICENSE](LICENSE).

## Como usar

Abra o `index.html` da demonstração (link no topo) ou sirva a pasta com qualquer servidor estático local.

Testes: rode a suíte do repositório antes de qualquer mudança (comando no `package.json`/CI). Contribuição: veja `CONTRIBUTING.md`.
