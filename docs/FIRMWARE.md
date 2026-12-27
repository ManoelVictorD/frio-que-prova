# Firmware — molde ESP-09

Watchdog ligado, LWT/ultima vontade no broker, OTA assinado com
rollback A/B, TLS fail-closed (sem texto puro com credencial/comando),
heartbeat periodico e HIL/bancada documentados antes de campo.
Item que o hardware atual nao suporta fica registrado aqui com o
motivo fisico, nunca como excecao silenciosa.

## Telemetria examinada em busca de anomalia (ETSI EN 303 645, 5.10-1), 2026-12-27

Inventário do que sai do aparelho: evento de excursão, temperatura, marca de lacuna sem sensor, horário, timestamp, nonce e assinatura HMAC no webhook local; no dossiê, leituras e excursões exportadas por ação expressa. Não há dado de paciente, credencial em claro nem leitura para nuvem. Desvios examinados: sensor devolvendo menos 127 graus ou fora de menos 40 a 85 vira sem sensor e nunca fecha excursão; excursão aberta com lacuna longa indica sensor solto ou porta aberta; alerta repetido sem volta à faixa indica geladeira sem recuperação; nonce repetido ou timestamp vencido é recusado pelo receptor. Mitigações: assinatura fail-closed, webhook só local com freio adaptativo de 10 minutos, histerese contra rajada e registro que não inventa fim de excursão. Campo novo no payload exige exame novo nesta seção antes de subir.
