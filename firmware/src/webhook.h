// frio-que-prova — payload do webhook de alerta (lógica pura).
//
// Auditoria 17/12, achado 3.3: JSON montado por snprintf sem escape
// quebrava/injetava com aspas no nome do equipamento, truncamento
// produzia JSON inválido assinado e NaN virava `nan` inválido.
// Aqui: escape JSON real, temperatura inválida vira null e buffer
// pequeno RECUSA (false) em vez de enviar JSON cortado. O payload
// carrega timestamp + nonce; a assinatura HMAC cobre
// "<timestamp>.<nonce>.<corpo>" e o receptor rejeita replay
// (janela de 5 min + nonce nunca repetido — docs/whatsapp.md).
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace frio {

// Escapa texto para dentro de string JSON. Devolve false se não cabe.
inline bool EscaparJson(const char* entrada, char* saida, std::size_t cap) {
  if (entrada == nullptr || saida == nullptr || cap == 0) return false;
  std::size_t o = 0;
  for (const unsigned char* p =
           reinterpret_cast<const unsigned char*>(entrada);
       *p != 0; ++p) {
    char buf[8];
    const char* trecho = buf;
    std::size_t n;
    switch (*p) {
      case '"': trecho = "\\\""; n = 2; break;
      case '\\': trecho = "\\\\"; n = 2; break;
      case '\b': trecho = "\\b"; n = 2; break;
      case '\f': trecho = "\\f"; n = 2; break;
      case '\n': trecho = "\\n"; n = 2; break;
      case '\r': trecho = "\\r"; n = 2; break;
      case '\t': trecho = "\\t"; n = 2; break;
      default:
        if (*p < 0x20) {
          n = static_cast<std::size_t>(
              std::snprintf(buf, sizeof(buf), "\\u%04x", *p));
        } else {
          buf[0] = static_cast<char>(*p);  // UTF-8 passa como está
          n = 1;
        }
        break;
    }
    if (o + n + 1 > cap) return false;
    std::memcpy(saida + o, trecho, n);
    o += n;
  }
  saida[o] = '\0';
  return true;
}

// Monta o corpo JSON do alerta. timestamp_epoch = 0 quando não há
// NTP (o nonce persistido continua impedindo replay no receptor).
// Devolve false — e nada deve ser enviado — se algo não couber.
inline bool MontarPayloadAlerta(char* buf, std::size_t cap,
                                const char* evento,
                                const char* equipamento, bool temp_valida,
                                float temp_c, const char* horario,
                                int64_t timestamp_epoch, uint64_t nonce,
                                bool com_lacuna) {
  char evento_esc[64];
  char equip_esc[192];
  char horario_esc[64];
  char texto[320];
  char texto_esc[640];
  if (!EscaparJson(evento, evento_esc, sizeof(evento_esc)) ||
      !EscaparJson(equipamento, equip_esc, sizeof(equip_esc)) ||
      !EscaparJson(horario, horario_esc, sizeof(horario_esc))) {
    return false;
  }
  int tn;
  if (temp_valida) {
    tn = std::snprintf(texto, sizeof(texto),
                       "Frio que Prova: %s em %s (%.1f C, faixa 2-8 C). "
                       "Confira porta e energia.",
                       evento, equipamento, static_cast<double>(temp_c));
  } else {
    tn = std::snprintf(texto, sizeof(texto),
                       "Frio que Prova: %s em %s (sem leitura do sensor, "
                       "faixa 2-8 C). Confira sensor, porta e energia.",
                       evento, equipamento);
  }
  if (tn < 0 || static_cast<std::size_t>(tn) >= sizeof(texto)) return false;
  if (!EscaparJson(texto, texto_esc, sizeof(texto_esc))) return false;
  char temp_buf[24];
  if (temp_valida) {
    std::snprintf(temp_buf, sizeof(temp_buf), "%.1f",
                  static_cast<double>(temp_c));
  } else {
    std::snprintf(temp_buf, sizeof(temp_buf), "null");
  }
  const int n = std::snprintf(
      buf, cap,
      "{\"evento\":\"%s\",\"equipamento\":\"%s\",\"temperatura_c\":%s,"
      "\"faixa_c\":[2,8],\"horario\":\"%s\",\"timestamp_epoch\":%lld,"
      "\"nonce\":\"%llu\",\"com_lacuna\":%s,\"texto\":\"%s\"}",
      evento_esc, equip_esc, temp_buf, horario_esc,
      static_cast<long long>(timestamp_epoch),
      static_cast<unsigned long long>(nonce),
      com_lacuna ? "true" : "false", texto_esc);
  return n >= 0 && static_cast<std::size_t>(n) < cap;
}

// Base da assinatura anti-replay: "<timestamp>.<nonce>.<corpo>".
// Assinar só o corpo permitiria reenviar um alerta capturado na LAN.
inline bool MontarBaseAssinatura(char* buf, std::size_t cap,
                                 int64_t timestamp_epoch, uint64_t nonce,
                                 const char* corpo) {
  const int n = std::snprintf(buf, cap, "%lld.%llu.%s",
                              static_cast<long long>(timestamp_epoch),
                              static_cast<unsigned long long>(nonce), corpo);
  return n >= 0 && static_cast<std::size_t>(n) < cap;
}

}  // namespace frio
