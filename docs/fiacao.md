# Fiação e materiais — frio-que-prova

> **Segurança primeiro:** o ESP32 é alimentado por USB 5 V e o sensor é
> de baixa tensão; nada aqui liga na rede elétrica. A sonda entra na
> geladeira pelo vão da borracha da porta, sem furar o gabinete.

## Lista de materiais

| Item | Especificação |
|---|---|
| ESP32 DevKit | placa `esp32dev`, USB 5 V (fonte ou power bank) |
| DS18B20 à prova d'água | sonda encapsulada, cabo de 1–3 m |
| Resistor | 4,7 kΩ (pull-up do OneWire), 2× 220 Ω (LEDs) |
| LEDs | verde e vermelho (5 mm) |
| Buzzer | ativo 3,3 V |
| Botão | push-button momentâneo (silencia 30 min) |
| Protoboard + jumpers | montagem sem solda |

## Ligações

| Sinal | Pino ESP32 | Ligação |
|---|---|---|
| DS18B20 (dados) | GPIO 4 | fio de dados; resistor 4,7 kΩ entre dados e 3,3 V |
| DS18B20 (alimentação) | 3,3 V / GND | vermelho no 3,3 V, preto no GND |
| LED verde | GPIO 25 | via resistor 220 Ω |
| LED vermelho | GPIO 14 | via resistor 220 Ω |
| Buzzer | GPIO 26 | positivo no GPIO, negativo no GND |
| Botão | GPIO 27 | para GND (pull-up interno) |

Coloque a sonda no meio da geladeira, longe da parede do fundo (ponto
mais frio) e da porta (ponto mais quente), idealmente dentro de um
frasco com água/glicerol para amortecer aberturas rápidas de porta.

## Calibracao assistida do DS18B20 (2026-12-23)

1. Mistura de gelo e agua em fusao, sensor imerso sem tocar o fundo:
   a referencia e 0 C. Aguardar estabilizar e anotar a leitura.
2. Offset e referencia menos leitura (exemplo: le 0,4 C, offset
   -0,4 C). Ajustar `kOffsetCalibracaoC` em firmware/src/main.cpp.
3. Offset alem de +-2 C e recusado pelo firmware (trata como sem
   sensor): sensor assim esta defeituoso, trocar em vez de mascarar.
4. Registrar data, referencia e offset no historico do equipamento.
A logica e provada em firmware/test/test_calibracao_nvs no CI.
