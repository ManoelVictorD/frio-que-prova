# SLO e recuperação — Frio que Prova

- **Objetivo:** demonstração/serviço disponível e íntegro; orçamento
  de erro mensal de 1% das verificações de uptime (quando há uptime).
- **Detecção:** workflow de uptime/console do CI; falha abre alerta e
  só fecha com recuperação verificada, nunca por silêncio.
- **Recuperação:** rollback pela release anterior (docs/ROLLBACK.md);
  dado local do usuário não é tocado pela recuperação.
- **Revisão:** SLO e orçamento revistos a cada rotação de especialistas.

## Limitação adaptativa no cliente (ESP-10, A183), 2026-12-27

Cliente com recusa possível: o ESP32 postando o alerta assinado no webhook local. Janela de 10 minutos, fator 2, contadores no aparelho: receptor recusando faz os alertas seguintes serem recusados localmente, sem rede e sem consumir nonce, até a janela virar. Números próprios: faixa de 2 a 8 graus, histerese de 0,3 grau e buzzer imediato seguem fora do freio; só o aviso remoto desacelera. Firmware em `firmware/src/esp10_freio.h`, espelho testado em `simulator/src/freioAlerta.ts`.

## Alerta que chama uma pessoa (ESP-20), 2026-12-28

A equipe da sala de vacina so e chamada quando a geladeira saiu da
faixa de 2 a 8 graus por tempo que ameaca o lote e ainda existe
conduta: transferir as doses, registrar a excursao e decidir o
descarte com o responsavel tecnico. Oscilacao curta dentro da
histerese e webhook recusado pelo freio ficam no registro assinado,
sem acordar ninguem. O chamado informa temperatura extrema, duracao
fora da faixa e equipamento, porque a prova do que aconteceu e o que
sustenta a decisao sobre cada frasco.
