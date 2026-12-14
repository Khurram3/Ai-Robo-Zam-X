# Module Pin Connections — AI Robo Zam X

Quick reference for every module: pins, sketch, diagram location, short description.  
Board: **ESP32 DevKit V1** (`esp32:esp32:esp32`). GPIO numbers, not header positions.  
Power off before every wire change. Common ground everywhere.

Status legend: **PASS** = tested, **PARTIAL** = partly tested, **UNVERIFIED** = not tested, **PENDING** = not built.

---

## 1. Master table

| Module | Main pins | Sketch / script | Diagram / source | Short description | Status |
|---|---|---|---|---|---|
| Main ESP32 | USB → PC COM3 | `SerialDiagnostic.ino` | `Installation.md`, `PHASE_WIRING_DIAGRAM.md` | Upload, boot banner, heartbeat, serial echo | PASS |
| Power tree | Battery → BMS → fuse → switch → buck → 5 V rail | none | `PHASE_WIRING_DIAGRAM.md` → **Power tree**; `Wiring.md` | 5 V logic rail + motor `VBAT`; star ground | PASS |
| L298N + motors | `IN1 16`, `IN2 17`, `ENA 18`, `IN3 19`, `IN4 23`, `ENB 5` | `Motor_Test.ino` | `PHASE_WIRING_DIAGRAM.md` → Phase 5 rows | Left/right direction + PWM speed | PASS off-ground |
| SH1106 OLED | `SDA 21`, `SCL 22`, `VCC 3.3/5 V`, `GND` | `Robot_Final.ino` (`Adafruit_SH110X`) | `PHASE_WIRING_DIAGRAM.md` → Phase 3 rows | 128×64 I2C display at `0x3C` (replaces SSD1306; verify VCC/GND order) | UPDATED (re-flash & verify) |
| HC-SR04 | `TRIG 13`, `ECHO → divider → 35`, `VCC 5 V`, `GND` | `Ultrasonic_Test.ino`, `Robot_Final.ino` | `PHASE_WIRING_DIAGRAM.md` → Phase 4 rows | Distance in cm (median filtered); ECHO divided 5 V → ~3.0 V | PASS |
| Servo scanner | Signal `GPIO2`, `VCC 5 V`, `GND` | `Servo_Scan_Test.ino`, `Robot_Brain_Test.ino`, `Robot_Final.ino` | `PHASE_WIRING_DIAGRAM.md` → Phase 4b rows | 30°–150° obstacle pan scanner combined with HC-SR04 | PASS (bench) |
| INMP441 mic | `SCK 26`, `WS 25`, `SD 34`, `VDD 3.3 V`, `L/R GND` | `Mic_I2S1_Test.ino`, `Robot_Final.ino` (I2S1) | `PHASE_WIRING_DIAGRAM.md` → Phase 6 rows | I2S1 microphone; RMS wake trigger | PASS |
| MAX98357A amp | `BCLK 27`, `LRC 32`, `DIN 33`, `SD → VIN`, `VDD 3.3 V` | `Amp_Test.ino`, `Robot_Final.ino` (I2S0) | `PHASE_WIRING_DIAGRAM.md` → Phase 7 rows | Tone/chime output to 4 Ω speaker on I2S0 | PASS |
| Speaker | `OUT+`, `OUT−` → speaker | same as amp | Phase 7 rows | 4 Ω, 3 W load | PASS |
| ESP32-CAM | `5 V`, `GND`, CAM `GPIO13` ← main `GPIO4`, CAM `GPIO14` → main `GPIO14` | `Cam_Test.ino`, `Cam_UART_Test.ino`, `CAM_Link_Test.ino`, `Robot_Final.ino` | `PHASE_WIRING_DIAGRAM.md` → Phase 8 rows | UART1 JSON link at 115200 8N1 | PASS (mock face) |
| Wi-Fi / AI / Web UI | no wires; ESP32 ↔ LAN ↔ PC / Gemini | `WiFi_Test.ino`, `ChatGPT_Test.ino`, `Robot_Final.ino` | `TODO.md` Phase 9–12 | Built-in Web Voice UI + 9Router primary + Google Gemini HTTPS fallback | PASS |
| Optional status LED | `GPIO2` + resistor → LED | none | `GPIO_Assignments.md` | Replaced by servo scanner on `GPIO2` | NOT USED |

---

## 2. Module-by-module details

### 2.1 Power tree

| From | To | Note |
|---|---|---|
| Battery + | BMS + fuse + master switch | master switch reachable |
| Switched `VBAT` | L298N `Vs` | motor supply |
| Switched `VBAT` | Buck `IN+` | buck 7.4/3.7 V → 5 V |
| Buck `OUT+` | `5V_RAIL` | ESP32 VIN, CAM 5 V, HC-SR04 VCC, servo VCC |
| Buck `OUT−` | `GND` star point | all module grounds return here |
| `5V_RAIL` | ESP32 `VIN` | onboard LDO makes 3.3 V |
| `5V_RAIL` | ESP32-CAM `5 V` | ~500 mA peak |
| `5V_RAIL` | HC-SR04 `VCC` | 5 V sensor |
| `5V_RAIL` | Servo `VCC` | do not power servo from ESP32 3V3 |

**Script:** none. **Diagram:** `Diagram/PHASE_WIRING_DIAGRAM.md` → **Power tree**; also `Documentation/Wiring.md`.  
**Description:** one 5 V logic rail and one motor rail, common star ground. Current pack measures 3.7 V, so motor torque is weak.

### 2.2 Main ESP32 / upload

| ESP32 pin | Connects to | Note |
|---|---|---|
| USB | PC COM3 | CP210x, esptool, 115200 |
| `VIN` | `5V_RAIL` | external 5 V |
| `GND` | common GND | mandatory |

**Script:** `MainController/SerialDiagnostic/SerialDiagnostic.ino`  
**Diagram:** `Documentation/Installation.md`; board photo in `Diagram/Ai_Robo_Zam_X_Wiring_Diagram.jpg`.  
**Description:** proves upload and serial before adding peripherals.

### 2.3 L298N motor driver + 2 DC motors

| L298N pin | ESP32 pin | Function |
|---|---|---|
| `IN1` | `GPIO16` | left direction |
| `IN2` | `GPIO17` | left direction |
| `ENA` | `GPIO18` | left PWM speed |
| `IN3` | `GPIO19` | right direction |
| `IN4` | `GPIO23` | right direction |
| `ENB` | `GPIO5` | right PWM speed |
| `Vs` | `VBAT` | motor supply |
| `GND` | common GND | mandatory |
| `5V` jumper | removed | do not back-feed ESP32 |
| `OUT1/OUT2` | left motor | swap wires if reversed |
| `OUT3/OUT4` | right motor | swap wires if reversed |

**Script:** `MainController/Motor_Test/Motor_Test.ino`  
**Diagram:** `Diagram/PHASE_WIRING_DIAGRAM.md` → **Phase → pin table**, Phase 5 rows.  
**Description:** forward/reverse/stop for each wheel at 1 kHz PWM. Wheels off ground for testing.

### 2.4 SH1106 OLED (replaced SSD1306)

| OLED pin | ESP32 / rail | Note |
|---|---|---|
| `VCC` | `3.3V` or `5V_RAIL` | verify silkscreen: many SH1106 boards swap `VCC` and `GND` |
| `GND` | common GND | — |
| `SDA` | `GPIO21` | hardware I2C0 |
| `SCL` | `GPIO22` | hardware I2C0 |

**Scripts:** `Robot_Final.ino` (`Adafruit_SH110X` / `Adafruit_SH1106G`). Legacy SSD1306 tests (`OLED_Test.ino`, `OLED_White_Test.ino`, `OLED_Debug.ino`, `OLED_Final.ino`, `OLED_Persistent.ino`) remain for reference only.  
**Diagram:** `Diagram/PHASE_WIRING_DIAGRAM.md` → **Signal wiring — module → ESP32 pin**, Phase 3; **Phase → pin table**, Phase 3 rows.  
**Description:** 128×64 I2C SH1106 display at `0x3C` showing mode, Wi-Fi IP, ultrasonic distance, CAM face flag, and latest robot reply.

### 2.5 HC-SR04 ultrasonic

| HC-SR04 pin | ESP32 / rail | Note |
|---|---|---|
| `VCC` | `5V_RAIL` | 5 V |
| `GND` | common GND | — |
| `TRIG` | `GPIO13` | direct 3.3 V pulse |
| `ECHO` | `2.2 kΩ` → `GPIO35`, then `GPIO35` → `3.3 kΩ` → GND | divider mandatory; GPIO35 max ~3.0 V |

**Scripts:** `Ultrasonic_Raw.ino`, `Ultrasonic_Test.ino`  
**Diagram:** `Diagram/PHASE_WIRING_DIAGRAM.md` → Phase 4.  
**Description:** distance = pulse width × 0.0343 / 2. One valid pulse seen; readings still noisy.

### 2.6 Servo radar scanner

| Servo pin | ESP32 / rail | Note |
|---|---|---|
| Signal | `GPIO2` | 50 Hz PWM |
| `VCC` | `5V_RAIL` | external 5 V, not ESP32 3V3 |
| `GND` | common GND | add 470 µF across VCC/GND |

Uses same HC-SR04 wiring as section 2.5: `TRIG 13`, `ECHO → divider → 35`.

**Script:** `Servo_Scan_Test.ino`, `Robot_Brain_Test.ino`, `Robot_Final.ino`  
**Diagram:** `Diagram/PHASE_WIRING_DIAGRAM.md` → Phase 4b rows.  
**Description:** sweeps 30°–150° to pick the clearest open path around obstacles.  
**Note:** `GPIO2` is a boot-strapping pin (replaces the optional status LED) — if flashing ever hangs, disconnect the servo signal wire or hold BOOT.

### 2.7 INMP441 microphone

| INMP441 pin | ESP32 / rail | Note |
|---|---|---|
| `VDD` | `3.3V` | 3.3 V only |
| `GND` | common GND | — |
| `L/R` | `GND` | left channel |
| `SCK` | `GPIO26` | I2S bit clock |
| `WS` | `GPIO25` | I2S word select |
| `SD` | `GPIO34` | input-only pin |

**Scripts:** `Mic_Test.ino` (I2S0), `Mic_I2S1_Test.ino` (I2S1)  
**Diagram:** `Diagram/PHASE_WIRING_DIAGRAM.md` → Phase 6 rows.  
**Description:** 16 kHz mono capture, RMS loudness. Integration uses **I2S1** so amp can own I2S0.

### 2.8 MAX98357A amplifier + speaker

| MAX98357A pin | ESP32 / rail | Note |
|---|---|---|
| `VDD` | `3.3V` | 3.3 V matches ESP32 logic |
| `GND` | common GND | — |
| `BCLK` | `GPIO27` | I2S bit clock |
| `LRC` | `GPIO32` | I2S word select |
| `DIN` | `GPIO33` | I2S data |
| `SD` | `VIN` / `3.3V` | tie HIGH or amp stays off |
| `OUT+` / `OUT−` | speaker `+` / `−` | 4 Ω, 3 W |

**Script:** `Amp_Test.ino`  
**Diagram:** `Diagram/PHASE_WIRING_DIAGRAM.md` → Phase 7 rows.  
**Description:** 440 Hz test tone and generated beeps. Works on **I2S0**; I2S1 was silent.

### 2.9 ESP32-CAM UART link

| Main ESP32 | ESP32-CAM | Signal |
|---|---|---|
| `GPIO4` (TX1) | `GPIO13` (U1RXD) | main → CAM commands |
| `GPIO14` (RX1) | `GPIO14` (U1TXD) | CAM → main JSON events |
| `5V_RAIL` | `5 V` | ~500 mA peak |
| `GND` | `GND` | common, wires < 30 cm |

**Scripts:** CAM side `Cam_Test.ino` (upload), `Cam_UART_Test.ino` (JSON sender); main side `CAM_Link_Test.ino` (JSON receiver).  
**Diagram:** `Diagram/PHASE_WIRING_DIAGRAM.md` → Phase 8 rows; `GPIO_Assignments.md` → **Camera controller**.  
**Description:** 115200 8N1 newline JSON link. CAM currently sends mock `{"type":"face",...}`; real face detection pending.

### 2.10 Wi-Fi / 9Router AI

| Link | Detail |
|---|---|
| ESP32 Wi-Fi | STA mode, SSID/password in `secrets.h` |
| PC 9Router | LAN HTTP endpoint, example `http://192.168.1.239:20128/v1` |
| Endpoint | `POST /v1/chat/completions` |
| Auth | `Authorization: Bearer <key>` |

**Scripts:** `WiFi_Test.ino`, `ChatGPT_Test.ino`  
**Diagram:** no wiring; `TODO.md` Phase 9/10.  
**Description:** Wi-Fi connect and real AI text reply. Wi-Fi passes; 9Router reply still pending.

### 2.11 Optional status LED

| LED | ESP32 | Note |
|---|---|---|
| Anode via resistor | `GPIO2` | onboard LED or external |
| Cathode | `GND` | — |

**Script:** none. **Diagram:** `GPIO_Assignments.md` only.  
**Description:** optional heartbeat/status indicator. Conflicts with servo signal on `GPIO2`; leave disconnected while servo is used.

---

## 3. Sketch → module map

| Sketch | Module | Purpose |
|---|---|---|
| `SerialDiagnostic.ino` | main ESP32 | upload + serial prove-out |
| `I2C_Scanner.ino` | OLED bus | find I2C address |
| `OLED_Test.ino` | SSD1306 | text test |
| `OLED_White_Test.ino` | SSD1306 | pixel white/black test |
| `OLED_Debug.ino` | SSD1306 | bars + inverted text |
| `OLED_Final.ino` | SSD1306 | 128x32 / 128x64 geometry test |
| `OLED_Persistent.ino` | SSD1306 | persistent text + refresh |
| `OLED_Display_text.ino.ino` | SSD1306 | serial name input display |
| `Ultrasonic_Raw.ino` | HC-SR04 | raw pulse/distance |
| `Ultrasonic_Test.ino` | HC-SR04 | retry/robust distance |
| `Servo_Scan_Test.ino` | servo + HC-SR04 | 0–180° radar sweep |
| `Motor_Test.ino` | L298N | left/right forward/reverse/stop |
| `Mic_Test.ino` | INMP441 | RMS on I2S0 |
| `Mic_I2S1_Test.ino` | INMP441 | RMS on I2S1 (integration port) |
| `Amp_Test.ino` | MAX98357A | 440 Hz tone on I2S0 |
| `WiFi_Test.ino` | Wi-Fi | connect, IP, RSSI, reconnect |
| `VoiceMock_Test.ino` | mic + amp | mock voice reply + beeps |
| `Cam_Test.ino` | ESP32-CAM | CAM upload/serial check |
| `Cam_UART_Test.ino` | ESP32-CAM | send mock JSON over UART1 |
| `CAM_Link_Test.ino` | main ESP32 | receive CAM JSON, send PING |
| `ChatGPT_Test.ino` | Wi-Fi + 9Router | real AI text reply |
| `Motor_Drive_Test.ino` | L298N | Phase 11c drive sequence (off-ground) |
| `Robot_Brain_Test.ino` | OLED + HC-SR04 + servo + AI | Phase 11a sensor + AI brain test |
| `Robot_Voice_Test.ino` | mic + amp + OLED + AI | Phase 11b voice loop test |
| `Robot_Final.ino` | all modules (SH1106 OLED) | Phase 12 final integration: auto path-finding, Web Voice UI, 9Router/Gemini AI, CAM UART |

---

## 4. Reserved / forbidden pins

| Pins | Reason |
|---|---|
| `GPIO0`, `12`, `15` | boot-strapping; do not use for peripherals |
| `GPIO6`–`GPIO11` | SPI flash; never use |
| `GPIO34`, `35`, `36`, `39` | input-only; never drive as output |
| `GPIO2` | boot-strapping; optional LED vs servo conflict |
| `GPIO5` | strapping pin; used for `ENB`, keep free at boot |

---

## 5. Diagram names

| Diagram | File | Contains |
|---|---|---|
| Phase wiring diagram | `Diagram/PHASE_WIRING_DIAGRAM.md` | signal mermaid, power tree, phase → pin table |
| Full wiring photo/diagram | `Diagram/Ai_Robo_Zam_X_Wiring_Diagram.jpg` | physical module layout reference |
| Car reference photos | `Diagram/Car.jpg`, `Diagram/Car-Picsart-AiImageEnhancer.jpg` | chassis/motor placement reference |
| GPIO map | `Documentation/GPIO_Assignments.md` | final pin ownership table |
| Power/wiring notes | `Documentation/Wiring.md` | power tree + per-module wiring |

All active modules (including SH1106 OLED and GPIO2 servo scanner) are reflected in `Diagram/PHASE_WIRING_DIAGRAM.md`.
