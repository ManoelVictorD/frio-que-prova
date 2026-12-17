# Resposta a incidente — frio-que-prova

Projeto sem back-end e sem dado pessoal: o incidente típico é segredo
vazado, dependência comprometida, site fora do ar ou leitura errada do
aparelho induzindo decisão errada sobre vacina/insulina.

## 1. Segredo vazado (Wi-Fi/webhook em commit, log ou issue)

1. Rotacionar a credencial na origem (roteador/automação) — não basta apagar.
2. Remover do histórico se entrou em commit; Gitleaks/TruffleHog confirmam.
3. Registrar o ocorrido e a rotação; verificar `secrets.h` fora do git.

## 2. Dependência comprometida

1. Congelar: não atualizar nada até identificar a versão afetada.
2. Conferir lockfiles contra a versão maliciosa; Dependabot/Socket alertam.
3. Atualizar para versão limpa (cooldown salvo correção de segurança),
   CI verde completo, republicar Pages.

## 3. Site fora do ar / conteúdo adulterado

1. Workflow de uptime abre issue; conferir run do Pages e último commit.
2. Se adulterado: reverter para o último commit íntegro conhecido,
   republicar, revisar permissões e tokens da conta.
3. Canário A49 (quando plantado) alerta sondagem no repositório.

## 4. Aparelho marcando errado

1. Conferir posição da sonda (meio da geladeira, frasco com água) e o
   resistor de pull-up de 4,7 kΩ.
2. Comparar com termômetro de referência por 1 hora; divergência
   persistente = trocar a sonda.
3. Enquanto houver dúvida, tratar o registro como indicativo e seguir o
   protocolo do responsável técnico — nunca decidir só pelo aparelho.
