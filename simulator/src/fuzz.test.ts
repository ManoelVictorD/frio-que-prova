import { describe, expect, it } from "vitest";
import { classify, detectExcursions, sanitizeTemp, summarize, type Reading } from "./coldchain.js";

// Fuzz determinístico (LCG com semente fixa): invariantes do motor.
function lcg(seed: number) {
  let s = seed >>> 0;
  return () => { s = (s * 1664525 + 1013904223) >>> 0; return s / 4294967296; };
}
describe("fuzz do motor", () => {
  it("10 mil séries hostis não quebram nem violam invariantes", { timeout: 180_000 }, () => {
    const rnd = lcg(20261217);
    for (let k = 0; k < 10000; k++) {
      const n = Math.floor(rnd() * 60);
      const rs: Reading[] = Array.from({ length: n }, (_, i) => ({
        t: i * 60000,
        tempC: sanitizeTemp(rnd() < 0.15 ? Number.NaN : rnd() * 140 - 60),
      }));
      const s = summarize(rs);
      expect(s.total).toBe(n);
      expect(s.validas + s.semSensor).toBe(n);
      expect(s.dentroFaixaPct).toBeGreaterThanOrEqual(0);
      expect(s.dentroFaixaPct).toBeLessThanOrEqual(100);
      for (const e of detectExcursions(rs)) {
        expect(e.duracaoMin).toBeGreaterThanOrEqual(0);
        expect(e.leituras).toBeGreaterThan(0);
        if (e.tipo === "alta") expect(e.picoC).toBeGreaterThan(8);
        else expect(e.valeC).toBeLessThan(2);
      }
      for (const r of rs) {
        if (r.tempC !== null) expect(["normal", "excursao-alta", "excursao-baixa"]).toContain(classify(r.tempC));
      }
    }
  });
});
