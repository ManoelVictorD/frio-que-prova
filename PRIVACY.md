# Privacidade — Frio que Prova

- **Telemetria de terceiros: nenhuma.** Sem analytics, pixel ou fonte
  externa rastreável na demonstração.
- **Dado local fica local.** O que a interface guarda no navegador
  (localStorage/IndexedDB, quando usa) serve só ao funcionamento no
  próprio dispositivo, com expiração e caminho de apagar/exportar na
  própria interface quando há dado do usuário.
- **Minimização:** só o campo necessário à tarefa; nada de CPF, senha
  ou dado sensível em log, URL ou armazenamento em claro.
- **Base legal e finalidade:** execução da tarefa pedida pelo usuário;
  nenhum compartilhamento com terceiros além do serviço que o próprio
  usuário configurar explicitamente.
- **Direitos:** apagar os dados locais do navegador encerra o
  tratamento local; dúvidas pelo canal do SECURITY.md.

## Registro de tratamento (LGPD, ESP-13)
- Finalidade: executar a tarefa pedida pelo usuário neste produto.
- Base legal: execução de contrato/legítimo interesse conforme o uso;
  dado sensível só com base legal específica declarada na interface.
- Retenção: dado local expira/apaga pelo próprio usuário; sem cópia
  em servidor além do que o serviço configurado por ele exigir.
- Direitos: acesso, correção, exportação e eliminação pelo canal do
  SECURITY.md; encarregado/DPO responde por esse canal.
- IA Aplicada: quando houver modelo/IA, a interface declara uso,
  limites e revisão humana para decisão sobre pessoa.

## Programa de governança em privacidade (LGPD, art. 50), 2026-12-27

O aparelho registra temperatura, excursões com início, pico e duração, lacuna sem sensor e o nome do equipamento; o dossiê exportado prova a cadeia do frio de vacinas e insulinas sem identificar paciente. Boas práticas: nenhum nome de pessoa é pedido, webhook só para endereço local assinado com HMAC e nonce, e a página do simulador não envia leitura a servidor. Risco avaliado: o histórico revela rotina e falha de conservação de uma unidade de saúde; salvaguardas são rede local, assinatura que recusa repetição, retenção no aparelho e exportação por ação expressa. Incidente: se um dossiê vazar, conter a cópia, trocar o segredo do webhook, avaliar comunicação pelo art. 48 quando houver dado pessoal no contexto e registrar no `SECURITY.md`. Efetividade: testes de excursão, lacuna e webhook no CI e revisão programada do programa.
