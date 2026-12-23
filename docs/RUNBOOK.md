# Runbook de operação: Frio que Prova

Procedimento derivado do README, dos workflows em `.github/workflows/`,
de `docs/SLO.md` e de `docs/ROLLBACK.md` deste repositório. O que não
existe aqui não entra neste roteiro.

## Escopo

Guardião da cadeia do frio em três partes: firmware ESP32 com sensor
DS18B20 dentro da geladeira, motor de classificação e dossiê em
`simulator/` e painel com simulador sem hardware em `web/`, publicado
no GitHub Pages em `https://manoelvictord.github.io/frio-que-prova/`.
O aparelho registra localmente com horário, apita na excursão fora da
faixa de 2 a 8 graus e manda alerta só para a rede de casa, por
webhook local assinado; nenhuma credencial de WhatsApp mora no ESP32.
Registro indicativo de sensor de baixo custo: não substitui
monitoramento regulado, calibração nem a decisão do responsável
técnico após uma excursão.

## Subida local

Conforme o README:

```bash
cd simulator && npm ci && npm test
cd web && npm ci && npm run dev
cd firmware && pio test -e native
cd firmware && pio run -e esp32dev
```

O primeiro comando roda o motor e a cobertura, o segundo abre o
simulador no navegador, o terceiro roda a lógica do firmware em host
e o quarto compila o firmware. Materiais e ligações estão em
`docs/fiacao.md` e o modelo do alerta em `docs/whatsapp.md`. Segredo
do aparelho fica em `secrets.h`, fora do Git, nunca embutido.

## Publicação

O simulador publica sozinho: o workflow `Deploy GitHub Pages` roda a
cada push na branch `main` e também aceita disparo manual. Release
sai pelo workflow de release, disparado por tag `v*.*.*`. O workflow
`Frescor firmware (PlatformIO)` roda na rotina semanal dele e confere
o firmware sem hardware. Gravar firmware novo no aparelho é ato de
quem opera a geladeira, com o build da release; não há atualização
remota automática neste roteiro.

Antes do push ou da tag, as suítes precisam estar verdes: testes do
`simulator/`, build do `web/` e `pio test -e native` do firmware.

## Saúde e verificação

- O workflow `Monitoramento (uptime)` roda de hora em hora sobre o
  simulador publicado. Alvo de `docs/SLO.md`: orçamento de erro
  mensal de 1% das verificações de uptime; falha só fecha com
  recuperação verificada, nunca por silêncio.
- Depois de publicar, abra o simulador como visitante e passe pelos
  cenários de apagão em onda de calor, porta mal fechada, congelamento
  e sensor falhando: gráfico com a faixa de 2 a 8 graus sombreada,
  estado nomeado e dossiê ao lado exportável em `.txt`, `.csv` e
  `.json`, com console limpo e zero requisição externa.
- No aparelho: leitura a cada minuto, LED verde dentro da faixa e
  vermelho fora, buzzer na excursão com botão que silencia por 30
  minutos e registro que sobrevive ao apagão. Sem Wi-Fi ele apita e
  registra igual; com Wi-Fi o webhook local assinado avisa a automação
  da casa, de forma fail-closed.

## Incidente

- Excursão real na geladeira: não silencie e esqueça. Guarde o dossiê
  exportado com início, pico, vale, duração e exposição fora da faixa
  e leve ao responsável técnico; a decisão de manter ou descartar
  vacina ou insulina é dele, nunca deste roteiro.
- Sensor falhando ou leitura ausente é estado próprio no simulador e
  no registro: trate como falta de prova do período, não como faixa
  normal.
- Simulador fora do ar: veja o último run do `Deploy GitHub Pages` e
  o monitoramento de uptime. Deploy falho mantém a versão anterior;
  conteúdo errado publicado pede o rollback abaixo.
- Webhook recusando ou alerta não chegando: confira a automação local
  e a assinatura HMAC antes de mexer no firmware; credencial de
  WhatsApp nunca entra no aparelho como atalho.
- Registre o observado, a versão publicada ou gravada e o horário
  antes de corrigir. Correção entra pelo fluxo normal, com CI verde,
  nunca por edição direta no artefato publicado.
- Vulnerabilidade ou segredo exposto nunca vai para issue pública:
  siga o canal privado de `SECURITY.md` e `docs/INCIDENT-RESPONSE.md`.

## Rollback

Conforme `docs/ROLLBACK.md`:

1. Identifique a última release ou tag boa em GitHub Releases.
2. Restaure o artefato dela: no simulador, redeploy do commit da tag
   no Pages; no aparelho, regrave o firmware da release anterior. Sem
   tocar o registro local de excursões já gravado.
3. Verifique depois da restauração: simulador abrindo com os cenários
   e o dossiê, console limpo e suíte verde no commit restaurado; no
   aparelho, leitura voltando a cada minuto e LED coerente com a
   temperatura.
4. Registre causa e correção no `CHANGELOG.md` antes de nova release.
5. Exercite este roteiro a cada release maior.

## Contatos e papéis

- Mantenedor: conta `ManoelVictorD` no GitHub, dona deste repositório.
- Dúvida de uso e bug: templates de issue do repositório, sem dado
  pessoal nem segredo, conforme `SUPPORT.md`.
- Segurança: somente o relato privado descrito em `SECURITY.md`.
- Não há plantão, telefone nem e-mail de suporte publicados neste
  repositório; não prometa prazo que não esteja em `SUPPORT.md` ou em
  `docs/SLO.md`.
