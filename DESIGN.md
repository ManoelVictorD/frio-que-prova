# Design — frio-que-prova

Identidade própria (nunca a paleta de outros projetos do autor):
**gelo azul-claro + branco neve + vermelho de excursão**.

| Token | Valor | Uso |
|---|---|---|
| `--gelo` | `#7cc4ea` | bordas, selo da faixa |
| `--gelo-fundo` | `#eaf6ff` | fundo, faixa sombreada suave |
| `--gelo-profundo` | `#1d6fa5` | curva dentro da faixa, ações, foco |
| `--neve` | `#ffffff` | cartões |
| `--tinta` | `#12303f` | texto principal |
| `--tinta-suave` | `#3d5a6b` | texto secundário |
| `--excursao` | `#c81e1e` | curva fora da faixa, alerta, aviso |
| `--ok` | `#177245` | estado dentro da faixa |

Layout-assinatura: **gráfico de temperatura contínuo** com a faixa
2–8 °C sombreada em gelo e limites tracejados rotulados, excursões em
vermelho grosso, e **dossiê lateral** em fonte monoespaçada (documento
de prova). Tipografia do sistema (zero fontes externas). Estados: carregando (skeleton do gráfico com aria-busy, sem salto
de layout), vazio (nenhuma excursão/sem leitura, com próxima ação),
normal (verde), excursão alta/baixa (vermelho), sem sensor (buraco na
curva + contagem). Contraste texto/fundo ≥ 4,5:1 nos pares usados;
foco visível de 3 px; alvos ≥ 40 px.
