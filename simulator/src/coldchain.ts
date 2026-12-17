// frio-que-prova — motor da cadeia do frio (lógica pura, sem hardware).
// Faixa de conservação de vacinas e insulinas: 2 °C a 8 °C (rede de frio).
// Fora da faixa = excursão: o que importa é provar início, pico e duração.
export const MIN_C = 2;
export const MAX_C = 8;
// Histerese de fechamento (mesma do firmware): abre fora de 2–8 °C,
// fecha só ao voltar para dentro de 2,3–7,7 °C — oscilação no limite
// não vira rajada de excursões.
export const HISTERESE_C = 0.3;
export const SENSOR_MIN_C = -40;
export const SENSOR_MAX_C = 85;

export interface Reading { t: number; tempC: number | null }
export type Estado = "normal" | "excursao-alta" | "excursao-baixa" | "sem-sensor";
export interface Excursion {
  inicio: number; fim: number | null; duracaoMin: number;
  picoC: number; valeC: number; tipo: "alta" | "baixa";
  grauMinutos: number; leituras: number;
  /** Buraco sem sensor dentro da excursão: ela NÃO fecha na falha
   * (auditoria 17/12, achado 3.1 — mesma semântica do firmware). */
  comLacuna: boolean; lacunaMin: number;
}

/** Temperatura plausível do sensor; NaN/fora da faixa física vira null. */
export function sanitizeTemp(v: unknown): number | null {
  if (typeof v !== "number" || !Number.isFinite(v)) return null;
  if (v < SENSOR_MIN_C || v > SENSOR_MAX_C) return null;
  return Math.round(v * 10) / 10;
}
export function classify(tempC: number | null): Estado {
  if (tempC === null) return "sem-sensor";
  if (tempC > MAX_C) return "excursao-alta";
  if (tempC < MIN_C) return "excursao-baixa";
  return "normal";
}
export function estadoLabel(e: Estado): string {
  return { normal: "Dentro da faixa (2–8 °C)", "excursao-alta": "EXCURSÃO — acima de 8 °C",
    "excursao-baixa": "EXCURSÃO — abaixo de 2 °C (risco de congelamento)",
    "sem-sensor": "Sem leitura do sensor" }[e];
}

/** Agrupa leituras fora da faixa em excursões contíguas (ordenadas por t).
 * Leitura sem sensor não fecha excursão: marca lacuna e a mesma
 * excursão continua quando o sensor volta (ou fecha com lacuna ao
 * voltar normal). Fechamento exige sair da margem de histerese. */
export function detectExcursions(readings: Reading[]): Excursion[] {
  const rs = [...readings].sort((a, b) => a.t - b.t);
  const out: Excursion[] = [];
  let cur: Excursion | null = null;
  let prevT = 0;
  let lacunaDesde: number | null = null;
  const fechaLacuna = (t: number) => {
    if (cur && lacunaDesde !== null) {
      cur.lacunaMin = Math.round((cur.lacunaMin + Math.max(0, (t - lacunaDesde) / 60000)) * 10) / 10;
    }
    lacunaDesde = null;
  };
  for (const r of rs) {
    const e = classify(r.tempC);
    if (e === "sem-sensor") {
      if (cur && lacunaDesde === null) { cur.comLacuna = true; lacunaDesde = r.t; }
      continue;
    }
    fechaLacuna(r.t);
    const fora = e === "excursao-alta" || e === "excursao-baixa";
    const naMargem = cur !== null && e === "normal" && r.tempC !== null &&
      (r.tempC > MAX_C - HISTERESE_C || r.tempC < MIN_C + HISTERESE_C);
    if ((fora || naMargem) && r.tempC !== null) {
      const desvio = Math.max(0, r.tempC > MAX_C ? r.tempC - MAX_C : MIN_C - r.tempC);
      if (!cur) {
        cur = { inicio: r.t, fim: null, duracaoMin: 0, picoC: r.tempC, valeC: r.tempC,
          tipo: r.tempC > MAX_C ? "alta" : "baixa", grauMinutos: 0, leituras: 0,
          comLacuna: false, lacunaMin: 0 };
      }
      const dtMin = cur.leituras === 0 ? 0 : Math.max(0, (r.t - prevT) / 60000);
      cur.grauMinutos = Math.round((cur.grauMinutos + desvio * dtMin) * 10) / 10;
      cur.picoC = Math.max(cur.picoC, r.tempC);
      cur.valeC = Math.min(cur.valeC, r.tempC);
      cur.leituras += 1;
      cur.duracaoMin = Math.round(((r.t - cur.inicio) / 60000) * 10) / 10;
      prevT = r.t;
    } else if (cur) {
      cur.fim = r.t;
      cur.duracaoMin = Math.round(((r.t - cur.inicio) / 60000) * 10) / 10;
      out.push(cur); cur = null;
    }
  }
  if (cur) out.push(cur);
  return out;
}

export interface Resumo {
  total: number; validas: number; semSensor: number; dentroFaixaPct: number;
  minC: number | null; maxC: number | null; mediaC: number | null;
  excursoes: Excursion[]; minutosFora: number;
}
export function summarize(readings: Reading[]): Resumo {
  const vals = readings.map((r) => r.tempC).filter((v): v is number => v !== null);
  const dentro = vals.filter((v) => v >= MIN_C && v <= MAX_C).length;
  const excursoes = detectExcursions(readings);
  return {
    total: readings.length, validas: vals.length,
    semSensor: readings.length - vals.length,
    dentroFaixaPct: vals.length ? Math.round((dentro / vals.length) * 1000) / 10 : 0,
    minC: vals.length ? Math.min(...vals) : null,
    maxC: vals.length ? Math.max(...vals) : null,
    mediaC: vals.length ? Math.round((vals.reduce((a, b) => a + b, 0) / vals.length) * 10) / 10 : null,
    excursoes,
    minutosFora: Math.round(excursoes.reduce((a, e) => a + e.duracaoMin, 0) * 10) / 10,
  };
}

export function formatTemp(v: number | null): string {
  return v === null ? "—" : `${v.toFixed(1).replace(".", ",")} °C`;
}
export function formatDuracao(min: number): string {
  if (min < 60) return `${Math.round(min)} min`;
  const h = Math.floor(min / 60); const m = Math.round(min % 60);
  return m === 0 ? `${h} h` : `${h} h ${m} min`;
}
export function formatDataHora(t: number): string {
  return new Intl.DateTimeFormat("pt-BR", { day: "2-digit", month: "2-digit",
    hour: "2-digit", minute: "2-digit" }).format(new Date(t));
}

/** Dossiê de excursão em texto — o documento que prova o que aconteceu. */
export function dossierText(readings: Reading[], equipamento: string): string {
  const s = summarize(readings);
  const linhas = [
    `DOSSIÊ DE EXCURSÃO — frio-que-prova`,
    `Equipamento: ${equipamento || "geladeira monitorada"}`,
    `Faixa de conservação: ${MIN_C}–${MAX_C} °C · Leituras: ${s.total} (${s.semSensor} sem sensor)`,
    `Dentro da faixa: ${String(s.dentroFaixaPct).replace(".", ",")}% · Mínima: ${formatTemp(s.minC)} · Máxima: ${formatTemp(s.maxC)} · Média: ${formatTemp(s.mediaC)}`,
    ``,
  ];
  if (s.excursoes.length === 0) linhas.push("Nenhuma excursão registrada no período.");
  s.excursoes.forEach((e, i) => {
    linhas.push(`Excursão ${i + 1} (${e.tipo === "alta" ? "acima de 8 °C" : "abaixo de 2 °C"}):`);
    linhas.push(`  Início: ${formatDataHora(e.inicio)} · Fim: ${e.fim === null ? "em andamento" : formatDataHora(e.fim)} · Duração: ${formatDuracao(e.duracaoMin)}`);
    linhas.push(`  Pico: ${formatTemp(e.picoC)} · Vale: ${formatTemp(e.valeC)} · Exposição: ${String(e.grauMinutos).replace(".", ",")} °C·min fora da faixa`);
    if (e.comLacuna) linhas.push(`  Lacuna sem sensor dentro da excursão: ${formatDuracao(e.lacunaMin)} sem leitura — o fim não é provado nesse intervalo.`);
  });
  linhas.push("", "Registro indicativo gerado por sensor de baixo custo; não substitui monitoramento regulado nem a decisão do responsável técnico sobre o uso do produto.");
  return linhas.join("\n");
}
export function dossierCsv(readings: Reading[]): string {
  const rows = ["data_hora_iso;temperatura_c;estado"];
  for (const r of [...readings].sort((a, b) => a.t - b.t)) {
    rows.push(`${new Date(r.t).toISOString()};${r.tempC === null ? "" : r.tempC.toFixed(1)};${classify(r.tempC)}`);
  }
  return rows.join("\n");
}
export function dossierJson(readings: Reading[], equipamento: string): string {
  return JSON.stringify({ equipamento, faixaC: [MIN_C, MAX_C],
    geradoEm: new Date().toISOString(), resumo: summarize(readings),
    leituras: readings }, null, 2);
}
/** Modelo de alerta (WhatsApp/webhook) — sem credencial, só o texto. */
export function alertMessage(tempC: number | null, equipamento: string, t: number): string {
  const e = classify(tempC);
  if (e === "normal") return "";
  return `⚠ FRIO QUE PROVA — ${equipamento || "geladeira"}: ${estadoLabel(e)}. ` +
    `Temperatura: ${formatTemp(tempC)} às ${formatDataHora(t)}. ` +
    `Confira a porta e a energia; o registro completo fica no dossiê de excursão.`;
}
