# GPIO assignment – classic ESP32 DevKit V1 (30-pin, 38-pin compatible)

Target: `esp32:esp32:esp32`, "ESP32 Dev Module". Pin numbers are **GPIO numbers**, not
Arduino board header positions. No GPIO6–GPIO11 (SPI flash), no input-only pins used
as outputs.

| Function | Signal | ESP32 GPIO | Direction | Notes |
|---|---|---:|---|---|
| L298N left | IN1 | 16 | OUT | direction |
| L298N left | IN2 | 17 | OUT | direction |
| L298N left | ENA | 18 | OUT/PWM | speed |
| L298N right | IN3 | 19 | OUT | direction |
| L298N right | IN4 | 23 | OUT | direction |
| L298N right | ENB | 5 | OUT/PWM | speed; not strapping |
| OLED SH1106 | SDA | 21 | I/O | hardware I2C0 default (`0x3C`, 128×64, `Adafruit_SH110X`) |
| OLED SH1106 | SCL | 22 | OUT | hardware I2C0 default (verify module VCC/GND pin order) |
| HC-SR04 | TRIG | 13 | OUT | 3.3 V pulse |
| HC-SR04 | ECHO | 35 | IN | input-only; 5 V via 2.2k/3.3k divider |
| INMP441 (I2S1) | BCLK/SCK | 26 | OUT | bit clock (integration uses I2S1) |
| INMP441 (I2S1) | LRC/WS | 25 | OUT | word select |
| INMP441 (I2S1) | SD/DOUT | 34 | IN | input-only; mic data |
| MAX98357A (I2S0) | BCLK | 27 | OUT | separate I2S peripheral (works on I2S0; I2S1 silent) |
| MAX98357A (I2S0) | LRC | 32 | OUT | separate I2S peripheral |
| MAX98357A (I2S0) | DIN | 33 | OUT | amp data |
| ESP32-CAM link | TX→CAM RX | 4 | OUT | UART1, 115200, 3.3 V TTL |
| ESP32-CAM link | RX←CAM TX | 14 | IN | UART1, 115200, 3.3 V TTL |
| Servo scanner | Signal | 2 | OUT/PWM | 50 Hz PWM for HC-SR04 pan; boot-strapping pin (replaces optional LED) |

Unused / deliberately avoided: 0, 12, 15 (boot-strapping), 36, 39 (input only,
reserved), 6–11 (flash).

## Why original assignments were rejected

- GPIO14 mic clock + motor conflict: two peripherals cannot own one pin.
- GPIO22 I2C SCL + speaker DIN: I2C bus and I2S data would corrupt each other.
- GPIO26/25 motor + audio BCLK/LRC: PWM toggling destroys I2S clock.
- GPIO15 motor: boot-strapping pin; a motor driver can hold it high/low at reset.
- GPIO12 Echo: boot-strapping (MTDI); 5 V Echo also requires level shifting.
- HC-SR04 Echo 5 V directly into GPIO: over-voltage. Divider mandatory.

## Camera controller (separate MCU)

ESP32-CAM runs its own firmware. Camera parallel pins are board-fixed and not wired
to the main controller. Link is one UART only.

| Main ESP32 | ESP32-CAM | Signal |
|---|---|---|
| GPIO4 (TX1) | GPIO13 (U1RXD) | JSON commands from main |
| GPIO14 (RX1) | GPIO14 (U1TXD) | JSON events from CAM |
| GND | GND | common ground mandatory |

CAM-side recommendation: `U1TXD = GPIO14`, `U1RXD = GPIO13`. Both are free after
camera init; avoid GPIO0/12/15 on CAM too. Confirm on your exact AI-Thinker module
silkscreen before wiring. UART is 3.3 V TTL on both sides; no level shifter needed,
but use short wires (<30 cm) and common ground.

Messages: newline-terminated JSON, 115200 8N1.
Example CAM → main: `{"face":true,"count":1,"confidence":0.82}\n`
Example main → CAM: `{"cmd":"STREAM_START"}\n`
