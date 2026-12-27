// Limitação adaptativa do alerta da geladeira (ESP-10, A183): o ESP32
// e cliente do webhook local assinado. Janela de 10 minutos, fator 2:
// sob recusa do receptor, o aparelho recusa localmente a fração
// excedente sem abrir conexão. Buzzer e registro local nunca freiam.
export const JANELA_ALERTA_MS = 10 * 60 * 1000;
const FATOR_ALERTA = 2;

export class FreioAlerta {
  private início: number;
  private tentados = 0;
  private aceitos = 0;
  constructor(inicioMs: number) { this.início = inicioMs; }
  private rolar(agoraMs: number): void {
    if (agoraMs - this.início >= JANELA_ALERTA_MS) {
      this.início = agoraMs; this.tentados = 0; this.aceitos = 0;
    }
  }
  probabilidadeRecusa(agoraMs: number): number {
    this.rolar(agoraMs);
    const excedente = this.tentados - FATOR_ALERTA * this.aceitos;
    return excedente <= 0 ? 0 : Math.min(1, excedente / (this.tentados + 1));
  }
  podeEnviar(agoraMs: number, sorteio: number = Math.random()): boolean {
    const p = this.probabilidadeRecusa(agoraMs);
    if (p > 0 && sorteio < p) return false;
    this.tentados += 1;
    return true;
  }
  registrarAceito(agoraMs: number): void { this.rolar(agoraMs); this.aceitos += 1; }
}
