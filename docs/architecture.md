# Arquitetura — frio-que-prova

```
DS18B20 ──OneWire── ESP32 ──LED/buzzer (excursão na hora)
                      ├── NVS: anel das últimas 32 excursões (início/duração/pico)
                      └── webhook local assinado ── automação da casa ── WhatsApp
simulator/ (TypeScript) ── mesmo motor ── web/ (Pages, sem hardware)
firmware/src/coldchain.h ── lógica pura ── testes Unity em host
```

Decisões: (1) registro local primeiro — o apagão é justamente quando a
prova importa, então nada depende de nuvem; (2) nenhuma credencial de
terceiro no aparelho; (3) motor único testado em host e no simulador;
(4) página estática sem requisição externa (CSP `connect-src 'none'`).
