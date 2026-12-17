// Cenários determinísticos do simulador (sem hardware, sem aleatoriedade
// de verdade: mesma entrada, mesma curva — testável e reproduzível).
import { sanitizeTemp, type Reading } from "./coldchain.js";

export type ScenarioId = "normal" | "apagao" | "porta-aberta" | "congelando" | "sensor-falho";
export const SCENARIOS: { id: ScenarioId; nome: string; descricao: string }[] = [
  { id: "normal", nome: "Dia normal", descricao: "Geladeira estável entre 3 °C e 6 °C, com o ciclo do compressor." },
  { id: "apagao", nome: "Apagão em onda de calor", descricao: "Corte de energia com ambiente a 38 °C: a temperatura sobe e sai da faixa." },
  { id: "porta-aberta", nome: "Porta mal fechada", descricao: "A porta fica entreaberta e a temperatura escapa aos poucos." },
  { id: "congelando", nome: "Termostato no máximo", descricao: "Frio demais: abaixo de 2 °C também é excursão (congelamento)." },
  { id: "sensor-falho", nome: "Sensor falhando", descricao: "Leituras somem no meio da excursão: o registro mostra o buraco." },
];

function curva(id: ScenarioId, minuto: number, ambienteC: number): number | null {
  const ciclo = Math.sin(minuto / 18) * 0.8;
  switch (id) {
    case "normal": return 4.6 + ciclo;
    case "apagao": {
      if (minuto < 60) return 4.6 + ciclo;
      const subida = Math.min(1, (minuto - 60) / 240);
      return 4.6 + subida * (Math.min(ambienteC, 38) - 4.6) * 0.72;
    }
    case "porta-aberta": {
      if (minuto < 90) return 4.8 + ciclo;
      return 4.8 + Math.min(9.5, (minuto - 90) / 14);
    }
    case "congelando": return Math.max(-3.5, 4.4 - minuto / 45) + ciclo * 0.4;
    case "sensor-falho": {
      if (minuto >= 150 && minuto < 210) return null;
      if (minuto < 60) return 4.6 + ciclo;
      return 4.6 + Math.min(10, (minuto - 60) / 16);
    }
  }
}

/** Gera `minutos` leituras de 1 em 1 minuto a partir de `inicio` (epoch ms). */
export function generateScenario(id: ScenarioId, inicio: number, minutos = 360, ambienteC = 32): Reading[] {
  const n = Math.max(0, Math.min(10080, Math.floor(minutos)));
  const amb = Number.isFinite(ambienteC) ? Math.max(-10, Math.min(50, ambienteC)) : 32;
  return Array.from({ length: n }, (_, i) => ({
    t: inicio + i * 60000,
    tempC: sanitizeTemp(curva(id, i, amb)),
  }));
}
