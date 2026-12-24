# Produto: Frio que Prova



## Persona
Quem sente a dor que este projeto resolve, no contexto de uso real
descrito no README. Sem persona inventada além do uso documentado.

## Métrica de sucesso
A tarefa principal conclui sem erro e sem vazamento: suíte verde,
console limpo, demonstração abrindo e fluxo principal executável de
ponta a ponta por um usuário novo seguindo o "Como usar".

## Critérios de aceite
- Fluxo principal funciona como documentado, com estados de erro claros.
- Nenhum dado sai do dispositivo/serviço sem necessidade declarada
  (ver PRIVACY.md quando aplicável).
- Acessível por teclado, com foco visível e movimento reduzido.
- Regressão coberta por teste automatizado no CI.

## ESP-01 Produto: árvore de oportunidade e solução (OST)

North Star (definição registrada, sem telemetria afirmada): excursões de temperatura com dossiê completo gerado por mês de uso (início, pico, vale, duração e exposição em graus-minuto fora da faixa de 2 a 8 graus Celsius), definição registrada sem telemetria coletada hoje.

Oportunidades a partir da dor real:
- a pessoa descobre a excursão só depois do apagão e decide manter ou descartar insulina no chute
- o alarme local não alcança quem está fora de casa durante a onda de calor
- o registro some quando a energia cai, justo no evento que importa provar
- congelamento abaixo de 2 graus passa despercebido porque o medo comum é só calor

Soluções comparadas:

| Solução | Decisão | Motivo |
|---|---|---|
| ESP32 com DS18B20, registro local com horário e dossiê exportável | adotada | prova o evento com custo baixo e sobrevive ao apagão sem depender de nuvem |
| datalogger comercial certificado com nuvem | descartada para o público doméstico | custo e assinatura incompatíveis com o uso em casa, embora seja a rota certa em ambiente regulado |
| termômetro de máxima e mínima lido manualmente | adiada como complemento | não registra duração nem exposição acumulada, que é o que decide o descarte |
| câmera apontada para termômetro com leitura por imagem | descartada | frágil no escuro da geladeira e consome energia sem ganhar precisão |

Hipótese: quem guarda insulina em casa entende o dossiê sem explicação técnica. Teste de suposição: mostrar dossiê de cenário de apagão a 5 pessoas do perfil e pedir a decisão manter ou descartar com justificativa; limiar de aprovação hipotético de 4 em 5 citando duração e pico corretamente. Sem amostra coletada até aqui.

## ESP-01 Produto: Kano (hipótese, sem amostra)

Classificação hipotética de produto, sem questionário aplicado e sem coeficiente inventado. Regra: funcionalidade Obrigatória incompleta reprova o lançamento; Indiferente e Reversa só permanecem com a justificativa registrada na tabela.

| Funcionalidade | Classe Kano | Justificativa |
|---|---|---|
| registro local com horário sobrevivendo ao apagão | Obrigatória | sem prova do evento o produto perde a razão de existir |
| buzzer na excursão com silêncio temporário de 30 minutos | Obrigatória | alerta imediato em casa é o mínimo esperado de um guardião |
| dossiê exportável em txt, csv e json | Unidimensional | quanto mais completo e portátil o dossiê, maior o valor percebido |
| alerta por WhatsApp via automação local sem credencial no aparelho | Atrativa | alcança quem está fora sem expor credencial, surpreende positivamente |
| simulador web sem hardware com cenários de apagão e porta mal fechada | Atrativa | permite entender o valor antes de montar qualquer circuito |
| exposição acumulada em graus-minuto fora da faixa | Unidimensional | quantifica a gravidade melhor que o pico isolado |
| LED verde e vermelho de estado | Indiferente | ajuda no diagnóstico, mas ninguém escolhe o produto pelo LED; mantido por custo quase zero |
| webhook local assinado com HMAC | Indiferente | invisível para o usuário final; justificado pela segurança da integração, não pela satisfação |
| alerta sonoro impossível de silenciar | Reversa | acordaria a casa a noite toda e levaria a desligar o aparelho; por isso existe silêncio temporário |
| envio contínuo de temperatura para nuvem de terceiros | Reversa | cria exposição de rotina doméstica sem ganho proporcional; recusado por desenho |

## ESP-01 Produto: CD3 (custo de atraso dividido pela duração)

Custo de atraso por semana em ordem de grandeza declarada como estimativa de produto (unidade relativa de 1 a 10), sem dado financeiro medido. Duração até resultado utilizável em semanas. Fila ordenada da maior para a menor razão.

| Item candidato | Custo de atraso por semana (estimativa) | Duração até utilizável (semanas) | CD3 |
|---|---:|---:|---:|
| guia de calibração comparativa do DS18B20 contra termômetro de referência | 8 | 1 | 8,00 |
| cenário de simulador para geladeira de vacina em sala de imunização | 6 | 2 | 3,00 |
| alerta de porta aberta prolongada antes da excursão | 9 | 3 | 3,00 |
| exportação do dossiê em PDF assinado para farmácia ou UBS | 5 | 2 | 2,50 |
| histórico de 90 dias com gráfico comparativo entre meses | 3 | 2 | 1,50 |

## ESP-01 Produto: pré-mortem

Premissa: daqui a um ano o produto fracassou de forma espetacular e pública. Causas plausíveis específicas e a resposta de cada uma:

- Causa: sensor mal posicionado mede o ar da porta e gera falso alarme repetido até o usuário desligar tudo. Resposta: mitigação: guia de posicionamento com foto e cenário de porta mal fechada no simulador; sinal precoce: excursões curtas demais repetidas no dossiê; dono: mantenedor.
- Causa: usuário trata o registro indicativo como monitoramento regulado e mantém vacina comprometida. Resposta: mitigação: aviso honesto no README, no painel e no dossiê exportado; dono: mantenedor.
- Causa: relógio do aparelho perde a referência após apagão longo e o dossiê sai com horário errado. Resposta: sinal precoce: marca de horário incerto no registro; decisão: nunca inventar horário, registrar a incerteza; dono: mantenedor.
- Causa: buzzer silenciado e esquecido durante excursão real. Resposta: mitigação: silêncio limitado a 30 minutos com retorno automático; dono: mantenedor.
- Causa: webhook local mal configurado vaza alerta para fora da rede de casa. Resposta: mitigação: fail-closed e assinatura HMAC documentados; sinal precoce: falha de entrega registrada; dono: mantenedor.
