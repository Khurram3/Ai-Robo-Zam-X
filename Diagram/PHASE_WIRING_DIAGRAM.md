# Phase-wise wiring diagram

Source of truth: `Documentation/GPIO_Assignments.md` + `Documentation/Wiring.md`.
GPIO numbers, not header positions. Power off before every wire change.

## Signal wiring — module → ESP32 pin

```mermaid
flowchart LR
    ESP32["ESP32 DevKit V1<br/>main controller"]

    subgraph P3["Phase 3"]
        OLED["SH1106 OLED<br/>I2C addr 0x3C"]
    end
    subgraph P4["Phase 4"]
        USS["HC-SR04 + Servo"]
    end
    subgraph P5["Phase 5"]
        L298N["L298N + 2 DC motors"]
    end
    subgraph P6["Phase 6"]
        MIC["INMP441"]
    end
    subgraph P7["Phase 7"]
        AMP["MAX98357A + speaker"]
    end
    subgraph P8["Phase 8"]
        CAM["ESP32-CAM"]
    end

    OLED -- "SDA → GPIO21 (I2C0)" --> ESP32
    OLED -- "SCL → GPIO22 (I2C0)" --> ESP32

    USS -- "TRIG → GPIO13 (direct)" --> ESP32
    USS -- "ECHO → 2.2k/3.3k divider → GPIO35" --> ESP32
    USS -- "Servo PWM → GPIO2 (50 Hz)" --> ESP32

    L298N -- "IN1 → GPIO16" --> ESP32
    L298N -- "IN2 → GPIO17" --> ESP32
    L298N -- "ENA → GPIO18 (PWM)" --> ESP32
    L298N -- "IN3 → GPIO19" --> ESP32
    L298N -- "IN4 → GPIO23" --> ESP32
    L298N -- "ENB → GPIO5 (PWM)" --> ESP32

    MIC -- "SCK → GPIO26" --> ESP32
    MIC -- "WS → GPIO25" --> ESP32
    MIC -- "SD → GPIO34 (input-only)" --> ESP32

    AMP -- "BCLK → GPIO27" --> ESP32
    AMP -- "LRC → GPIO32" --> ESP32
    AMP -- "DIN → GPIO33" --> ESP32

    ESP32 -- "GPIO4 (TX1) → CAM GPIO13 (U1RXD)" --> CAM
    CAM -- "GPIO14 (U1TXD) → ESP32 GPIO14 (RX1)" --> ESP32
```

## Power tree

```mermaid
flowchart TD
    PACK["Li-ion pack"] --> BMS["BMS + fuse + master switch"] --> VBAT["VBAT"]
    VBAT --> VS["L298N Vs<br/>motor supply"]
    VBAT --> BUCK["Buck 7.4/3.7 V → 5 V / 3 A"]
    BUCK --> RAIL["5V_RAIL"]
    RAIL --> VIN["ESP32 VIN"]
    RAIL --> CAM5["ESP32-CAM 5 V"]
    RAIL --> USS5["HC-SR04 VCC"]
    RAIL --> SRV5["Servo VCC (+ 470 µF)"]
    RAIL --> OLED5["SH1106 OLED VCC<br/>(3.3 V or 5 V per module)"]
    RAIL --> LDO["3.3 V regulator"]
    LDO --> MIC3["INMP441 VDD"]
    LDO --> AMP3["MAX98357A VDD"]
    GND["GND — star point at buck OUT−"]
    VS --- GND
    VIN --- GND
    CAM5 --- GND
    USS5 --- GND
    SRV5 --- GND
    OLED5 --- GND
    MIC3 --- GND
    AMP3 --- GND
```

## Phase → pin table

| Phase | Module | Module pin | ESP32 / rail | Direction | Note |
|---|---|---|---|---|---|
| 0 | tools only | – | USB / COM3 | – | no wiring |
| 1 | USB serial | USB | USB | I/O | 115200 baud, nothing else attached |
| 2 | power tree | rails | VIN | IN | 5V_RAIL, common GND, multimeter check |
| 3 | SH1106 OLED | VCC | 3V3 or 5V_RAIL | IN | verify VCC/GND pin order on SH1106 board |
| 3 | SH1106 OLED | GND | GND | – | common |
| 3 | SH1106 OLED | SDA | GPIO21 | I/O | hardware I2C0 (`0x3C`, `Adafruit_SH110X`) |
| 3 | SH1106 OLED | SCL | GPIO22 | OUT | hardware I2C0 |
| 4 | HC-SR04 | VCC | 5V_RAIL | IN | 5 V |
| 4 | HC-SR04 | TRIG | GPIO13 | OUT | direct 3.3 V |
| 4 | HC-SR04 | ECHO | GPIO35 | IN | divider mandatory: 5 V → 3.0 V |
| 4 | HC-SR04 | GND | GND | – | common |
| 4b | Servo scanner | Signal | GPIO2 | PWM | 50 Hz PWM; replaces optional status LED |
| 4b | Servo scanner | VCC / GND | 5V_RAIL / GND | IN | add 470 µF across servo VCC/GND |
| 5 | L298N | IN1 | GPIO16 | OUT | left direction |
| 5 | L298N | IN2 | GPIO17 | OUT | left direction |
| 5 | L298N | ENA | GPIO18 | PWM | left speed |
| 5 | L298N | IN3 | GPIO19 | OUT | right direction |
| 5 | L298N | IN4 | GPIO23 | OUT | right direction |
| 5 | L298N | ENB | GPIO5 | PWM | right speed |
| 5 | L298N | Vs | VBAT | IN | 5V jumper removed |
| 5 | L298N | OUT1/OUT2 | left motor | OUT | swap wires if direction reversed |
| 5 | L298N | OUT3/OUT4 | right motor | OUT | wheels off ground until pass |
| 6 | INMP441 | VDD | 3V3 | IN | 3.3 V only |
| 6 | INMP441 | SCK | GPIO26 | OUT | I2S clock |
| 6 | INMP441 | WS | GPIO25 | OUT | I2S word select |
| 6 | INMP441 | SD | GPIO34 | IN | input-only pin |
| 6 | INMP441 | L/R | GND | – | left channel |
| 7 | MAX98357A | VDD | 3V3 | IN | see note below |
| 7 | MAX98357A | BCLK | GPIO27 | OUT | – |
| 7 | MAX98357A | LRC | GPIO32 | OUT | – |
| 7 | MAX98357A | DIN | GPIO33 | OUT | – |
| 7 | MAX98357A | SD | VIN (3V3) | IN | tie HIGH per `Amp_Test.ino` |
| 7 | speaker | +/- | OUT+/OUT- | OUT | 4 Ω, 3 W |
| 8 | ESP32-CAM | 5 V | 5V_RAIL | IN | ~500 mA peak |
| 8 | ESP32-CAM | GPIO13 (U1RXD) | GPIO4 (TX1) | IN | JSON commands, 115200 8N1 |
| 8 | ESP32-CAM | GPIO14 (U1TXD) | GPIO14 (RX1) | OUT | JSON events |
| 8 | ESP32-CAM | GND | GND | – | common, wires < 30 cm |
| 9 | Wi-Fi + mock | – | – | – | software only |
| 10 | ChatGPT API | – | – | – | software only |
| 11/12 | Robot_Final integration | – | – | – | `Robot_Final.ino`: auto path + Web Voice UI + 9Router/Gemini + SH1106 |

## Resolved integration notes (Phase 12 / `Robot_Final.ino`)

1. **I2S port mapping (resolved):** `Robot_Final.ino` assigns **INMP441 mic → I2S1** (`26/25/34`) and
   **MAX98357A amp → I2S0** (`27/32/33`), because MAX98357A is silent on I2S1. Physical wiring is unchanged.
2. **OLED model (updated):** Display switched from SSD1306 to **SH1106** (128×64 I2C at `0x3C`, using
   `Adafruit_SH110X`). Always double-check `VCC`/`GND` pin order on SH1106 modules.
3. **Amp supply:** Power MAX98357A from **3.3 V** so its I2S inputs match ESP32 3.3 V logic levels.
4. **Forbidden pins:** never 0, 12, 15 (boot), 6–11 (flash). GPIO34/35 are input-only —
   never drive them as outputs. GPIO2 drives the servo PWM; if flashing ever hangs, disconnect the servo signal wire or hold BOOT.
