import { describe, expect, it } from "vitest";
import { summarize } from "./coldchain.js";
import { SCENARIOS, generateScenario } from "./scenarios.js";

const T0 = Date.UTC(2026, 11, 17, 0, 0);
describe("cenários", () => {
  it("cinco cenários nomeados em pt-BR", () => {
    expect(SCENARIOS).toHaveLength(5);
    for (const s of SCENARIOS) expect(s.nome.length).toBeGreaterThan(3);
  });
  it("dia normal fica dentro da faixa", () => {
    const s = summarize(generateScenario("normal", T0));
    expect(s.excursoes).toHaveLength(0);
    expect(s.dentroFaixaPct).toBe(100);
  });
  it("apagão sai da faixa e o pico cresce com o ambiente", () => {
    const quente = summarize(generateScenario("apagao", T0, 360, 41));
    const ameno = summarize(generateScenario("apagao", T0, 360, 25));
    expect(quente.excursoes.length).toBeGreaterThan(0);
    expect(quente.maxC ?? 0).toBeGreaterThan(ameno.maxC ?? 0);
  });
  it("porta aberta e congelando geram excursão dos dois lados", () => {
    expect(summarize(generateScenario("porta-aberta", T0)).excursoes[0]?.tipo).toBe("alta");
    expect(summarize(generateScenario("congelando", T0)).excursoes[0]?.tipo).toBe("baixa");
  });
  it("sensor falho registra o buraco sem inventar leitura", () => {
    const s = summarize(generateScenario("sensor-falho", T0));
    expect(s.semSensor).toBe(60);
    expect(s.excursoes.length).toBeGreaterThanOrEqual(1);
  });
  it("limites de entrada são saneados", () => {
    expect(generateScenario("normal", T0, -5)).toEqual([]);
    expect(generateScenario("normal", T0, 999999)).toHaveLength(10080);
    expect(generateScenario("apagao", T0, 10, Number.NaN)).toHaveLength(10);
  });
  it("determinístico: mesma entrada, mesma curva", () => {
    expect(generateScenario("apagao", T0)).toEqual(generateScenario("apagao", T0));
  });
});
