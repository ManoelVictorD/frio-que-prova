import { describe, expect, it } from "vitest";
import {
  MAX_C, MIN_C, alertMessage, classify, detectExcursions, dossierCsv,
  dossierJson, dossierText, estadoLabel, formatDataHora, formatDuracao,
  formatTemp, sanitizeTemp, summarize, type Reading,
} from "./coldchain.js";

const T0 = Date.UTC(2026, 11, 17, 12, 0);
const serie = (temps: (number | null)[]): Reading[] =>
  temps.map((tempC, i) => ({ t: T0 + i * 60000, tempC }));

describe("faixa 2–8 °C", () => {
  it("limites exatos estão dentro da faixa", () => {
    expect(MIN_C).toBe(2); expect(MAX_C).toBe(8);
    expect(classify(2)).toBe("normal"); expect(classify(8)).toBe("normal");
    expect(classify(8.1)).toBe("excursao-alta");
    expect(classify(1.9)).toBe("excursao-baixa");
    expect(classify(null)).toBe("sem-sensor");
  });
  it("sanitize rejeita NaN, infinito e fora da faixa física", () => {
    expect(sanitizeTemp(Number.NaN)).toBeNull();
    expect(sanitizeTemp(Number.POSITIVE_INFINITY)).toBeNull();
    expect(sanitizeTemp(200)).toBeNull(); expect(sanitizeTemp(-41)).toBeNull();
    expect(sanitizeTemp("5")).toBeNull(); expect(sanitizeTemp(4.66)).toBe(4.7);
  });
  it("rótulos em pt-BR", () => {
    expect(estadoLabel("normal")).toContain("2–8");
    expect(estadoLabel("excursao-baixa")).toContain("congelamento");
    expect(estadoLabel("sem-sensor")).toContain("Sem leitura");
  });
});

describe("excursões", () => {
  it("detecta início, pico, fim e duração", () => {
    const ex = detectExcursions(serie([4, 5, 9, 12, 10, 7, 4]));
    expect(ex).toHaveLength(1);
    expect(ex[0]).toMatchObject({ tipo: "alta", picoC: 12, duracaoMin: 3, leituras: 3 });
    expect(ex[0]?.inicio).toBe(T0 + 2 * 60000);
    expect(ex[0]?.fim).toBe(T0 + 5 * 60000);
    expect(ex[0]?.grauMinutos).toBeGreaterThan(0);
  });
  it("excursão em andamento tem fim null; baixa é detectada", () => {
    const ex = detectExcursions(serie([4, 1, -2]));
    expect(ex).toHaveLength(1);
    expect(ex[0]).toMatchObject({ tipo: "baixa", valeC: -2, fim: null });
  });
  it("regressão 3.1: sem sensor NÃO fecha excursão — mesma excursão com lacuna", () => {
    const ex = detectExcursions(serie([9, null, 9]));
    expect(ex).toHaveLength(1);
    expect(ex[0]).toMatchObject({ comLacuna: true, lacunaMin: 1, fim: null });
    expect(detectExcursions([])).toEqual([]);
    expect(detectExcursions(serie([4, 5, 6]))).toEqual([]);
    expect(detectExcursions(serie([4, null, 4]))).toEqual([]);
  });
  it("regressão 3.1: sensor volta normal fecha com lacuna registrada", () => {
    const ex = detectExcursions(serie([9, null, null, 4]));
    expect(ex).toHaveLength(1);
    expect(ex[0]).toMatchObject({ comLacuna: true, lacunaMin: 2, duracaoMin: 3 });
    expect(ex[0]?.fim).toBe(T0 + 3 * 60000);
    expect(dossierText(serie([9, null, 4]), "G1")).toContain("Lacuna sem sensor");
  });
  it("regressão 3.2: histerese — oscilação em 8 °C não vira rajada de excursões", () => {
    const ex = detectExcursions(serie([8.1, 7.9, 8.1, 7.9, 4]));
    expect(ex).toHaveLength(1);
    expect(ex[0]?.fim).toBe(T0 + 4 * 60000);
    expect(detectExcursions(serie([1.9, 2.1, 1.9, 4]))).toHaveLength(1);
  });
  it("ordena leituras fora de ordem", () => {
    const rs = serie([4, 9, 4]).reverse();
    expect(detectExcursions(rs)[0]?.picoC).toBe(9);
  });
});

describe("resumo e dossiê", () => {
  it("resume percentual, extremos e minutos fora", () => {
    const s = summarize(serie([4, 8, 12, null]));
    expect(s).toMatchObject({ total: 4, validas: 3, semSensor: 1, minC: 4, maxC: 12 });
    expect(s.dentroFaixaPct).toBeCloseTo(66.7);
    // Sem sensor no fim não inventa fim de excursão: duração provada = 0.
    expect(s.minutosFora).toBe(0);
    expect(s.excursoes[0]).toMatchObject({ comLacuna: true, fim: null });
  });
  it("série vazia não quebra", () => {
    const s = summarize([]);
    expect(s).toMatchObject({ total: 0, minC: null, maxC: null, mediaC: null, dentroFaixaPct: 0 });
    expect(dossierText([], "")).toContain("Nenhuma excursão");
  });
  it("dossiê em texto, CSV e JSON provam a excursão", () => {
    const rs = serie([4, 11, 13, 5]);
    const txt = dossierText(rs, "Geladeira de vacinas");
    expect(txt).toContain("Geladeira de vacinas");
    expect(txt).toContain("Pico: 13,0 °C");
    expect(txt).toContain("não substitui monitoramento regulado");
    expect(dossierCsv(rs).split("\n")).toHaveLength(5);
    expect(dossierCsv(rs)).toContain("excursao-alta");
    const json = JSON.parse(dossierJson(rs, "G1")) as { faixaC: number[] };
    expect(json.faixaC).toEqual([2, 8]);
  });
  it("alerta só fora da faixa, com modelo pronto", () => {
    expect(alertMessage(5, "G1", T0)).toBe("");
    expect(alertMessage(11, "G1", T0)).toContain("EXCURSÃO");
    expect(alertMessage(null, "", T0)).toContain("Sem leitura");
  });
  it("formatos pt-BR", () => {
    expect(formatTemp(4.5)).toBe("4,5 °C"); expect(formatTemp(null)).toBe("—");
    expect(formatDuracao(45)).toBe("45 min"); expect(formatDuracao(120)).toBe("2 h");
    expect(formatDuracao(95)).toBe("1 h 35 min");
    expect(formatDataHora(T0)).toMatch(/\d{2}\/\d{2}/);
  });
});
