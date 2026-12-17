# Alerta no WhatsApp — modelo e integração (sem credencial)

O ESP32 **não** guarda credencial de WhatsApp. Ele envia um webhook
**local e assinado** (HMAC-SHA256, cabeçalho `X-Frio-Signature`) para a
automação da casa/UBS (ex.: Home Assistant, Node-RED), que repassa a
mensagem ao WhatsApp pelo canal que o responsável já usa.

## Modelo da mensagem

> ⚠ FRIO QUE PROVA — Geladeira de vacinas: EXCURSÃO — acima de 8 °C.
> Temperatura: 11,4 °C às 17/12 14:32. Confira a porta e a energia; o
> registro completo fica no dossiê de excursão.

O texto vai pronto no campo `texto` do JSON do webhook, junto de
`evento` (`excursao-inicio`, `excursao-fim`, `sem-sensor`,
`sensor-voltou`), `equipamento`, `temperatura_c` (ou `null` sem
leitura), `faixa_c: [2, 8]`, `horario`, `timestamp_epoch`, `nonce`
e `com_lacuna` (houve buraco sem sensor/apagão dentro da excursão:
o fim não é provado nesse intervalo). Falha de sensor nunca emite
`excursao-fim`: emite `sem-sensor` e a excursão continua aberta.

## Configuração

1. Copie `firmware/src/secrets.h.example` para `secrets.h` (fora do Git).
2. `ALERT_WEBHOOK_URL`: endereço **local** da automação
   (ex.: `http://192.168.0.10:8123/api/webhook/frio`). Endereço público é
   recusado pelo firmware (parsing real em `local_url.h`).
3. `ALERT_WEBHOOK_SECRET`: segredo compartilhado; configure o receptor
   para conferir o HMAC antes de repassar. Sem segredo, nada sai
   (fail-closed) — buzzer e registro local continuam funcionando.

## Verificação no receptor (obrigatória contra replay)

Cabeçalhos: `X-Frio-Timestamp`, `X-Frio-Nonce` e `X-Frio-Signature`
(`sha256=<hex>`). A assinatura é HMAC-SHA256 do segredo sobre a
string `<timestamp>.<nonce>.<corpo bruto>`. O receptor deve:
(1) recalcular e comparar em tempo constante; (2) rejeitar
`timestamp` fora de ±5 minutos do relógio dele (quando
`timestamp_epoch` é 0, o aparelho estava sem NTP — aceite só pelo
nonce e trate o horário como não provado); (3) rejeitar `nonce`
já visto (guardar o maior nonce aceito; ele é monotônico e
persistido no aparelho, nunca reutilizado). Sem essas três
conferências, um alerta capturado na rede local pode ser reenviado.
