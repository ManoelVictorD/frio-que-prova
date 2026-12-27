import { describe, expect, it } from "vitest";
import { classify, sanitizeTemp } from "./coldchain.js";
import { FreioAlerta, JANELA_ALERTA_MS } from "./freioAlerta.js";

// ESP-14 (A183, ISTQB 4.2.1): partição de equivalência sobre a
// classificacao da temperatura da rede de frio. Modelo: oito
// particoes sem sobreposição sobre a leitura, incluindo as inválidas
// de sensor. Cobertura declarada: 8 de 8 particoes.
describe("partição de equivalência: temperatura da geladeira", () => {
  it("sem sensor: leitura nula", () => {
    expect(classify(null)).toBe("sem-sensor");
    expect(sanitizeTemp(null)).toBeNull();
  });
  it("excursão baixa: abaixo de 2 graus", () => {
    expect(classify(0.5)).toBe("excursao-baixa");
  });
  it("fronteira inferior: exatamente 2 graus e normal", () => {
    expect(classify(2)).toBe("normal");
  });
  it("dentro da faixa: 5 graus e normal", () => {
    expect(classify(5)).toBe("normal");
  });
  it("fronteira superior: exatamente 8 graus e normal", () => {
    expect(classify(8)).toBe("normal");
  });
  it("excursão alta: acima de 8 graus", () => {
    expect(classify(11.3)).toBe("excursao-alta");
  });
  it("inválida: NaN vira sem sensor, nunca normal", () => {
    expect(sanitizeTemp(Number.NaN)).toBeNull();
    expect(classify(sanitizeTemp(Number.NaN))).toBe("sem-sensor");
  });
  it("inválida: fora da faixa física do sensor vira sem sensor", () => {
    expect(sanitizeTemp(200)).toBeNull();
    expect(sanitizeTemp(-80)).toBeNull();
  });
});

// ESP-10 (A183): freio adaptativo do webhook de alerta.
describe("freio do alerta da geladeira", () => {
  it("receptor recusando gera recusa local; janela nova libera", () => {
    const freio = new FreioAlerta(0);
    for (let i = 0; i < 20; i += 1) freio.podeEnviar(i * 1000, 0.999);
    expect(freio.podeEnviar(21000, 0)).toBe(false);
    expect(freio.podeEnviar(JANELA_ALERTA_MS + 1, 0)).toBe(true);
    freio.registrarAceito(JANELA_ALERTA_MS + 2);
    expect(freio.probabilidadeRecusa(JANELA_ALERTA_MS + 3)).toBe(0);
  });
  it("receptor aceitando nunca gera recusa local", () => {
    const freio = new FreioAlerta(0);
    for (let i = 0; i < 6; i += 1) {
      expect(freio.podeEnviar(i * 1000, 0)).toBe(true);
      freio.registrarAceito(i * 1000);
    }
    expect(freio.probabilidadeRecusa(7000)).toBe(0);
  });
});
