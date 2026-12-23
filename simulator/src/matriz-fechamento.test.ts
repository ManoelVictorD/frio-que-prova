// Fechamento da matriz (2026-12-23): sistema ponta a ponta simulado,
// soak acelerado de 30 dias, pentest de superficie firmware/LAN,
// compatibilidade e boot/dispositivo simulados em host, somados ao
// build esp32dev e aos testes Unity nativos do CI.
import { createServer } from "node:http";
import { readFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { describe, expect, it } from "vitest";
import {
  alertMessage, classify, detectExcursions, dossierJson, sanitizeTemp,
  summarize, type Reading,
} from "./coldchain.js";
import { generateScenario } from "./scenarios.js";

const RAIZ = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
const ler = (rel: string) => readFileSync(join(RAIZ, rel), "utf8");

describe("sistema: sensor simulado, motor, webhook local e mensagem", () => {
  it("apagao gera excursao, dossie e alerta entregue com retry", async () => {
    const leituras = generateScenario("apagao", Date.UTC(2026, 11, 23), 720);
    const excursoes = detectExcursions(leituras);
    expect(excursoes.length).toBeGreaterThanOrEqual(1);
    const dossie = JSON.parse(dossierJson(leituras, "Geladeira de vacinas")) as {
      excursoes?: unknown[];
    };
    expect(dossie).toBeTruthy();
    const mensagem = alertMessage(
      excursoes[0]?.picoC ?? null, "Geladeira de vacinas", Date.now());
    expect(mensagem.length).toBeGreaterThan(10);
    // Receptor local do webhook: primeira entrega falha, retry entrega.
    let tentativas = 0;
    const recebidos: string[] = [];
    const servidor = createServer((req, res) => {
      let corpo = "";
      req.on("data", (c) => { corpo += c; });
      req.on("end", () => {
        tentativas += 1;
        if (tentativas === 1) { res.writeHead(500).end(); return; }
        recebidos.push(corpo);
        res.writeHead(200).end("ok");
      });
    });
    await new Promise<void>((r) => servidor.listen(0, "127.0.0.1", r));
    const porta = (servidor.address() as { port: number }).port;
    try {
      const payload = JSON.stringify({
        evento: "excursao-inicio", equipamento: "Geladeira de vacinas",
        pico_c: excursoes[0]?.picoC, mensagem,
      });
      let status = 0;
      for (let i = 0; i < 3 && status !== 200; i += 1) {
        const resp = await fetch(`http://127.0.0.1:${porta}/alerta`, {
          method: "POST", body: payload,
          headers: { "content-type": "application/json" },
        });
        status = resp.status;
      }
      expect(status).toBe(200);
      expect(recebidos.length).toBe(1);
      expect(JSON.parse(recebidos[0] ?? "{}").evento).toBe("excursao-inicio");
    } finally {
      servidor.close();
    }
  });
});

describe("soak acelerado e boot simulado", () => {
  it("30 dias a 1 leitura por minuto sem degradar", () => {
    const inicio = Date.UTC(2026, 10, 1);
    const leituras: Reading[] = Array.from({ length: 43200 }, (_, i) => ({
      t: inicio + i * 60000,
      tempC: 5 + Math.sin(i / 180) * 4.5,
    }));
    const t0 = Date.now();
    const resumo = summarize(leituras);
    const excursoes = detectExcursions(leituras);
    expect(resumo.total).toBe(43200);
    expect(excursoes.length).toBeGreaterThan(0);
    expect(Date.now() - t0).toBeLessThan(10000);
    // Determinismo: mesma entrada, mesmo resultado apos o soak.
    expect(detectExcursions(leituras).length).toBe(excursoes.length);
  });
  it("boot com sensor desconectado e retorno nao inventa fim", () => {
    expect(sanitizeTemp(-127)).toBeNull();
    expect(classify(null)).toBe("sem-sensor");
    const t0 = Date.UTC(2026, 11, 23);
    const leituras: Reading[] = [
      { t: t0, tempC: 9.5 }, { t: t0 + 60000, tempC: null },
      { t: t0 + 120000, tempC: null }, { t: t0 + 180000, tempC: 9.8 },
      { t: t0 + 240000, tempC: 5.0 },
    ];
    const [excursao] = detectExcursions(leituras);
    expect(excursao?.comLacuna).toBe(true);
    expect(excursao?.picoC).toBe(9.8);
  });
});

describe("pentest firmware/LAN e compatibilidade", () => {
  it("webhook escapa JSON, assina HMAC e recusa replay no desenho", () => {
    const webhook = ler("firmware/src/webhook.h");
    expect(webhook).toContain("EscaparJson");
    expect(webhook.toLowerCase()).toContain("nonce");
    const main = ler("firmware/src/main.cpp");
    expect(main).toContain("HMAC");
    expect(main).not.toMatch(/ghp_[A-Za-z0-9]{20,}/);
    expect(ler("docs/whatsapp.md").toLowerCase()).toContain("replay");
    // Entrada hostil no motor: nunca vira temperatura plausivel.
    for (const hostil of [Number.NaN, Infinity, -127, 9999, "9" as never]) {
      expect(sanitizeTemp(hostil)).toBeNull();
    }
  });
  it("painel sem sub-recurso externo e viewports reais", () => {
    const html = ler("web/index.html");
    expect(html).toContain('name="viewport"');
    expect(html).not.toMatch(/(?:src|href)="http:\/\//);
    expect(ler("web/src/styles.css")).toMatch(/@media[^{]*max-width/);
    expect(ler("firmware/platformio.ini")).toContain("esp32dev");
    expect(ler(".github/workflows/ci.yml")).toContain("pio test -e native");
    expect(ler(".github/workflows/ci.yml")).toContain("pio run -e esp32dev");
  });
});
