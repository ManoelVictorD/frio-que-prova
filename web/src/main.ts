// frio-que-prova — painel + simulador sem hardware.
// Gráfico contínuo de temperatura com a faixa 2–8 °C sombreada e o
// dossiê de excursão ao lado: a prova de início, pico e duração.
// Mesmo motor do firmware (simulator/src). Zero requisições externas,
// zero innerHTML com dado do usuário (textContent/createElementNS).
if (window.top !== null && window.top !== window.self) {
  window.top.location.href = window.self.location.href;
}
import {
  MAX_C, MIN_C, SCENARIOS, alertMessage, classify, dossierCsv, dossierJson,
  dossierText, estadoLabel, formatDuracao, formatTemp, generateScenario,
  summarize, type Reading, type ScenarioId,
} from "../../simulator/src/index.js";

const appEl = document.getElementById("app");
if (!appEl) throw new Error("elemento #app ausente");
const app: HTMLElement = appEl;

let cenario: ScenarioId = "apagao";
let ambiente = 38;
let equipamento = "Geladeira de vacinas, UBS";
const INICIO = Date.now() - 360 * 60000;

function el<K extends keyof HTMLElementTagNameMap>(tag: K, classe?: string, texto?: string) {
  const n = document.createElement(tag);
  if (classe) n.className = classe;
  if (texto !== undefined) n.textContent = texto;
  return n;
}
function baixar(nome: string, conteudo: string, tipo: string) {
  const url = URL.createObjectURL(new Blob([conteudo], { type: tipo }));
  const a = el("a"); a.href = url; a.download = nome;
  document.body.append(a); a.click(); a.remove();
  URL.revokeObjectURL(url);
}

/** Gráfico contínuo: faixa 2–8 °C sombreada, curva e excursões em vermelho. */
function grafico(readings: Reading[]): SVGSVGElement {
  const W = 720, H = 300, P = 34;
  const vals = readings.map((r) => r.tempC).filter((v): v is number => v !== null);
  const lo = Math.min(MIN_C - 2, ...vals), hi = Math.max(MAX_C + 2, ...vals);
  const x = (i: number) => P + (i / Math.max(1, readings.length - 1)) * (W - 2 * P);
  const y = (v: number) => H - P - ((v - lo) / (hi - lo)) * (H - 2 * P);
  const svg = document.createElementNS("http://www.w3.org/2000/svg", "svg");
  svg.setAttribute("viewBox", `0 0 ${W} ${H}`);
  svg.setAttribute("class", "grafico");
  svg.setAttribute("role", "img");
  svg.setAttribute("aria-label",
    `Gráfico de temperatura: faixa segura de ${MIN_C} a ${MAX_C} graus sombreada; ` +
    `mínima ${formatTemp(Math.min(...vals))}, máxima ${formatTemp(Math.max(...vals))}.`);
  const ns = (tag: string, attrs: Record<string, string>) => {
    const n = document.createElementNS("http://www.w3.org/2000/svg", tag);
    for (const [k, v] of Object.entries(attrs)) n.setAttribute(k, v);
    svg.append(n); return n;
  };
  // Faixa segura sombreada (gelo) + limites rotulados.
  ns("rect", { x: String(P), y: String(y(MAX_C)), width: String(W - 2 * P),
    height: String(y(MIN_C) - y(MAX_C)), fill: "#bfe6f7", opacity: "0.65" });
  for (const v of [MIN_C, MAX_C]) {
    ns("line", { x1: String(P), x2: String(W - P), y1: String(y(v)), y2: String(y(v)),
      stroke: "#1d6fa5", "stroke-dasharray": "5 4", "stroke-width": "1.5" });
    const t = ns("text", { x: String(4), y: String(y(v) + 4), "font-size": "13", fill: "#12303f" });
    t.textContent = `${v}°`;
  }
  // Curva: segmentos dentro (azul-gelo escuro) e fora (vermelho), buraco = quebra.
  let dDentro = "", dFora = "";
  readings.forEach((r, i) => {
    if (r.tempC === null) return;
    const fora = classify(r.tempC) !== "normal";
    const anterior = readings[i - 1];
    const continua = anterior?.tempC != null &&
      (classify(anterior.tempC) !== "normal") === fora;
    const cmd = `${continua ? "L" : "M"}${x(i).toFixed(1)},${y(r.tempC).toFixed(1)}`;
    if (fora) dFora += cmd; else dDentro += cmd;
    // Ponte para o próximo ponto mantém a linha contínua na transição.
    const prox = readings[i + 1];
    if (prox && prox.tempC !== null && (classify(prox.tempC) !== "normal") !== fora) {
      const ponte = `L${x(i + 1).toFixed(1)},${y(prox.tempC).toFixed(1)}`;
      if (fora) dFora += ponte; else dDentro += ponte;
    }
  });
  ns("path", { d: dDentro, fill: "none", stroke: "#1d6fa5", "stroke-width": "2.5" });
  if (dFora) ns("path", { d: dFora, fill: "none", stroke: "#c81e1e", "stroke-width": "3.5" });
  const eixo = ns("text", { x: String(P), y: String(H - 8), "font-size": "12", fill: "#3d5a6b" });
  eixo.textContent = "últimas 6 horas · 1 leitura por minuto · vermelho = fora da faixa 2 a 8 °C";
  return svg;
}

function render() {
  const readings = generateScenario(cenario, INICIO, 360, ambiente);
  app.setAttribute("aria-busy", "false");
  if (readings.length === 0) {
    const vazio = el("main");
    const caixa = el("div", "estado-vazio", "Nenhuma leitura para mostrar. Escolha um cenário acima para gerar a série simulada.");
    caixa.dataset.estado = "vazio";
    vazio.append(caixa);
    app.replaceChildren(vazio);
    return;
  }
  const s = summarize(readings);
  const ultima = readings[readings.length - 1];
  const estado = classify(ultima?.tempC ?? null);
  app.replaceChildren();
  const main = el("main");

  const topo = el("header", "topo");
  const tituloBloco = el("div");
  const h1 = el("h1"); h1.append("Frio que ", Object.assign(el("span", "prova"), { textContent: "Prova" }));
  tituloBloco.append(h1, el("p", "sub",
    "Calor de 41 °C, tempestade e corte de energia: a geladeira de vacina e insulina " +
    "sai da faixa de 2 a 8 °C sem deixar registro. Este guardião de baixo custo (ESP32 + " +
    "sensor DS18B20) registra com horário, apita, avisa no WhatsApp e entrega o dossiê " +
    "da excursão, início, pico e duração, para a decisão ser com prova, não com chute."));
  topo.append(tituloBloco, el("span", "faixa-selo", "Faixa segura: 2 a 8 °C"));
  main.append(topo);

  const grade = el("div", "grade");
  const painel = el("section", "cartao");
  painel.setAttribute("aria-label", "Simulador sem hardware");
  painel.append(el("h2", undefined, "Simulador sem hardware, escolha o cenário"));
  const botoes = el("div", "cenarios");
  for (const c of SCENARIOS) {
    const b = el("button", undefined, c.nome);
    b.id = `cenario-${c.id}`;
    b.setAttribute("aria-pressed", String(c.id === cenario));
    b.addEventListener("click", () => { cenario = c.id; render(); });
    botoes.append(b);
  }
  painel.append(botoes);
  painel.append(el("p", "legenda", SCENARIOS.find((c) => c.id === cenario)?.descricao ?? ""));
  const estadoEl = el("p", `estado ${estado === "normal" ? "ok" : "ruim"}`, estadoLabel(estado));
  estadoEl.id = "estado";
  const atual = el("p", "atual");
  atual.append(formatTemp(ultima?.tempC ?? null), el("small", undefined, " agora (simulado)"));
  painel.append(estadoEl, atual, grafico(readings));

  const numeros = el("div", "numeros");
  const numero = (valor: string, rotulo: string) => {
    const d = el("div", "numero"); d.append(el("b", undefined, valor), el("span", undefined, rotulo));
    return d;
  };
  numeros.append(
    numero(`${String(s.dentroFaixaPct).replace(".", ",")}%`, "do tempo dentro da faixa"),
    numero(formatTemp(s.maxC), "pico no período"),
    numero(formatTemp(s.minC), "mínima no período"),
    numero(String(s.excursoes.length), "excursões registradas"),
    numero(formatDuracao(s.minutosFora), "fora da faixa (total)"),
    numero(String(s.semSensor), "leituras sem sensor"),
  );
  painel.append(numeros);

  const controles = el("div", "controles");
  const rotAmb = el("label", undefined, `Temperatura ambiente: ${ambiente} °C`);
  const faixa = el("input"); faixa.type = "range"; faixa.min = "20"; faixa.max = "45";
  faixa.value = String(ambiente); faixa.id = "ambiente";
  faixa.setAttribute("aria-label", "Temperatura ambiente em graus Celsius");
  faixa.addEventListener("input", () => { ambiente = Number(faixa.value); render(); });
  rotAmb.append(faixa);
  const rotEq = el("label", undefined, "Nome do equipamento (vai no dossiê)");
  const eq = el("input"); eq.type = "text"; eq.value = equipamento; eq.id = "equipamento";
  eq.maxLength = 80;
  eq.addEventListener("change", () => { equipamento = eq.value; render(); });
  rotEq.append(eq);
  controles.append(rotAmb, rotEq);
  painel.append(controles);
  grade.append(painel);

  const lateral = el("aside", "cartao");
  lateral.setAttribute("aria-label", "Dossiê de excursão");
  lateral.append(el("h2", undefined, "Dossiê de excursão"));
  const dossie = el("pre", `dossie${s.excursoes.length ? " alerta" : ""}`,
    dossierText(readings, equipamento));
  dossie.id = "dossie";
  dossie.tabIndex = 0; // região rolável focável (axe scrollable-region-focusable)
  dossie.setAttribute("aria-label", "Dossiê de excursão (texto rolável)");
  lateral.append(dossie);
  const alerta = alertMessage(ultima?.tempC ?? null, equipamento, ultima?.t ?? INICIO);
  lateral.append(el("p", "legenda", alerta
    ? `Modelo do alerta que o aparelho envia: “${alerta}”`
    : "Sem alerta no momento: dentro da faixa, o aparelho fica quieto e só registra."));
  const acoes = el("div", "acoes");
  const mk = (id: string, rotulo: string, fn: () => void) => {
    const b = el("button", undefined, rotulo); b.id = id;
    b.addEventListener("click", fn); return b;
  };
  acoes.append(
    mk("exportar-txt", "Exportar dossiê (.txt)", () =>
      baixar("dossie-excursao.txt", dossierText(readings, equipamento), "text/plain")),
    mk("exportar-csv", "Exportar leituras (.csv)", () =>
      baixar("leituras.csv", dossierCsv(readings), "text/csv")),
    mk("exportar-json", "Exportar tudo (.json)", () =>
      baixar("dossie-excursao.json", dossierJson(readings, equipamento), "application/json")),
  );
  lateral.append(acoes);
  lateral.append(el("p", "legenda",
    "No aparelho real: ESP32 + DS18B20 dentro da geladeira, registro local com horário " +
    "(NVS), buzzer na excursão e alerta por WhatsApp via automação local (modelo e " +
    "integração documentados no repositório, sem credencial embutida)."));
  grade.append(lateral);
  main.append(grade);

  main.append(el("p", "aviso",
    "Aviso honesto: registro indicativo de sensor de baixo custo. Não substitui " +
    "monitoramento regulado, calibração nem a decisão do responsável técnico sobre " +
    "manter ou descartar vacina/insulina após uma excursão."));
  const rodape = el("footer", undefined,
    "Faixa 2 a 8 °C: conservação de vacinas e insulinas na rede de frio (referência " +
    "consolidada do Ministério da Saúde/OMS, conferida em dezembro de 2026). " +
    "Contexto: onda de calor e cortes de energia no Brasil em dezembro de 2026. " +
    "Projeto aberto (MIT), gratuito, sem conta e sem rastreamento: esta página não " +
    "faz nenhuma requisição externa.");
  main.append(rodape);
  app.append(main);
}
render();
