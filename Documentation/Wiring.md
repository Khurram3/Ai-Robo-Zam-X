# Wiring and power distribution

Validate with a multimeter before connecting anything to the ESP32. Motors must stay
disconnected during Phase 1 and 2 electronics testing.

## Power tree (recommended: 2S 18650 pack, 7.4 V nominal)

```
 2S 18650 + 2S BMS + 10 A fuse + master switch
            |
            +----> L298N Vs (motor supply, 7-12 V)  [separate high-current path]
            |
            +----> DC-DC buck 7.4 V -> 5 V / 3 A
                      |
                      +----> Main ESP32 DevKit VIN (onboard 3V3 LDO -> 3.3 V logic)
                      +----> ESP32-CAM 5 V input (onboard LDO -> 3.3 V)
                      +----> HC-SR04 VCC (5 V)
                      +----> Servo VCC (5 V, with 470 uF cap across VCC/GND)
                      +----> SH1106 OLED VCC (3.3 V or 5 V per module; check VCC/GND order)
                      |
                      +----> LDO/regulator 5 V -> 3.3 V (if needed for amp)
```

Star-ground at the buck output. Motor current never returns through ESP32 GND traces.

If pack is 1S (3.7 V) use a boost to 5 V for logic **and** a separate boost to 7-12 V
for L298N, or a 2S/3S pack. Confirm your pack wiring before ordering parts.

## Peripherals

| Device | Device pin | Connect to | Level |
|---|---|---|---|
| L298N | IN1 / IN2 / ENA | GPIO16 / GPIO17 / GPIO18 | 3.3 V logic |
| L298N | IN3 / IN4 / ENB | GPIO19 / GPIO23 / GPIO5 | 3.3 V logic |
| L298N | OUT1 / OUT2 | left motor | motor voltage |
| L298N | OUT3 / OUT4 | right motor | motor voltage |
| L298N | GND | buck GND + ESP32 GND | common |
| L298N | 5V jumper | REMOVE if using external 5 V logic feed | – |
| HC-SR04 | VCC | 5 V rail | 5 V |
| HC-SR04 | TRIG | GPIO13 directly | 3.3 V out |
| HC-SR04 | ECHO | 2.2k/3.3k divider → GPIO35 | 5 V → 3.0 V |
| HC-SR04 | GND | common | – |
| Servo scanner | Signal | GPIO2 | 50 Hz 3.3 V PWM |
| Servo scanner | VCC / GND | 5 V rail / common GND | 5 V (470 µF decoupling cap) |
| SH1106 OLED | VCC | 3.3 V (or 5 V per module; verify VCC/GND silkscreen order) | – |
| SH1106 OLED | SDA/SCL | GPIO21/GPIO22 | I2C0 (`0x3C`) |
| SH1106 OLED | GND | common | – |
| INMP441 | VDD | 3.3 V only | 3.3 V |
| INMP441 | SCK/WS/SD | GPIO26/GPIO25/GPIO34 | I2S1 (integration port) |
| INMP441 | GND/L/R | GND / GND / GND or VDD per channel select | – |
| MAX98357A | VDD | 3.3 V (logic-level match) | 3.3 V |
| MAX98357A | BCLK/LRC/DIN | GPIO27/GPIO32/GPIO33 | I2S0 (integration port) |
| MAX98357A | GAIN | 100k to GND or leave per module | – |
| Speaker | +/- | MAX98357A OUT +/- | 4 Ω, 3 W |
| ESP32-CAM | 5 V | buck 5 V (separate wire, ~500 mA peak) | – |
| ESP32-CAM | U1RXD/U1TXD | GPIO4 / GPIO14 on main | 3.3 V UART |
| ESP32-CAM | GND | common | – |

Echo divider: ECHO → 2.2 kΩ → GPIO35, GPIO35 → 3.3 kΩ → GND. Measured at GPIO35:
5 V × 3.3/(2.2+3.3) = 3.0 V. Safe.

MAX98357A at 5 V would require 3.5 V logic high; ESP32 gives 3.3 V. Power from 3.3 V
unless a level shifter is added.

## Additional parts required

1. 2S BMS / protection board matched to pack.
2. Buck converter 7.4 V → 5 V, ≥3 A.
3. 3.3 V regulator if MAX98357A not fed from ESP32 3V3 rail.
4. HC-SR04 divider resistors: 2.2 kΩ and 3.3 kΩ.
5. Inline fuse (5-10 A) and master switch.
6. Reverse-polarity connector (XT60/DC barrel) and assorted dupont/jumper wires.
7. Optional: logic-level shifter if OLED must run at 5 V; 100 µF electrolytic near
   L298N Vs; 0.1 µF decoupling near each sensor.
