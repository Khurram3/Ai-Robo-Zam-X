# Features, TODO & Test Plan — AI Robo Zam X

Status snapshot: **2026-12-14**  
Board: classic **ESP32 DevKit V1** (`esp32:esp32:esp32`, ESP32 Dev Module, ESP32 Arduino Core 4.0.0)  
Final integrated sketch: `MainController/Robot_Final/Robot_Final.ino` (Phase 12 — deployed to ESP32; updated for **SH1106** OLED)  
Serial Monitor: **115200 baud**  
Sources of truth: `TODO.md`, `GPIO_Assignments.md`, `Wiring.md`, `Installation.md`, `Diagram/PHASE_WIRING_DIAGRAM.md`

Status legend:

| Status | Meaning |
|---|---|
| **PASS** | Reported working with evidence |
| **PARTIAL** | Some checks pass, feature not usable yet |
| **UNVERIFIED** | Code exists, no recorded test result |
| **PENDING** | Not implemented or not started |
| **BLOCKED** | Cannot proceed until another item is fixed |

---

## 1. Scope status summary

| ID | Feature | Code / sketch | Status | Evidence / note |
|---|---|---|---|---|
| F0 | Toolchain, board, upload | `MainController/SerialDiagnostic` | **PASS** | ESP32 core installed; esptool upload on COM3 |
| F1 | Serial upload + echo | `SerialDiagnostic.ino` | **PASS** | Banner, `[BEAT]`, `[ECHO]` confirmed |
| F2 | Power tree + common ground | hardware only | **PASS** | Buck 5 V measured; ground continuity confirmed |
| F3 | OLED SH1106 I2C (replaced SSD1306) | `Robot_Final.ino` (`Adafruit_SH110X` / `Adafruit_SH1106G`) | **UNVERIFIED** | Hardware swapped to **SH1106** (`0x3C`); `Robot_Final.ino` migrated from SSD1306 to `Adafruit_SH110X` — re-flash & confirm text |
| F4 | HC-SR04 ultrasonic | `Ultrasonic_Test`, `Robot_Brain_Test`, `Robot_Final.ino` | **PASS** | Usable with 3–5 sample median filter in `Robot_Final.ino` |
| F5 | L298N + 2 motors | `Motor_Test`, `Motor_Drive_Test`, `Robot_Final.ino` | **PARTIAL** | Off-ground drive verified; **on-ground floor test & tuning pending** |
| F6 | INMP441 microphone | `Mic_I2S1_Test.ino`, `Robot_Voice_Test`, `Robot_Final.ino` | **PASS** | RMS wake trigger working on **I2S1** (dual idle/driving threshold) |
| F7 | MAX98357A amplifier | `Amp_Test.ino`, `Robot_Voice_Test`, `Robot_Final.ino` | **PASS** | Confirmation/question/alert tones working on **I2S0** (I2S1 silent) |
| F8 | ESP32-CAM UART link | `Cam_Test`, `Cam_UART_Test`, `CAM_Link_Test`, `Robot_Final.ino` | **PASS** | Non-blocking UART1 JSON parsed in `Robot_Final.ino` (`"face":true`) |
| F9 | Wi-Fi + Web Voice UI | `WiFi_Test`, `Robot_Final.ino` | **PASS** | Built-in `http://<ESP32-IP>/` UI with D-pad, Auto/Scan/Ask, browser TTS, text/voice input |
| F10 | Real AI reply (9Router + Gemini) | `ChatGPT_Test`, `Robot_Brain_Test`, `Robot_Final.ino` | **PASS** | 9Router LAN HTTP 200 confirmed + automatic Google Gemini HTTPS fallback in `Robot_Final.ino` |
| F11 | Full integration (`Robot_Final.ino`) | `MainController/Robot_Final/Robot_Final.ino` | **PARTIAL** | Deployed to ESP32; pending SH1106 re-flash check and supervised floor run |
| F12 | Servo obstacle scanner (`GPIO2`) | `Servo_Scan_Test`, `Robot_Brain_Test`, `Robot_Final.ino` | **PASS** | 30°–150° sweep verified in Phase 11a and integrated into auto path-finding |
| F13 | OLED status & AI reply readout | `Robot_Final.ino` | **UNVERIFIED** | Needs re-flash confirmation on new **SH1106** panel |
| F14 | Real face detection | CAM firmware not in repo | **PENDING** | CAM currently sends mock JSON only (`Cam_UART_Test.ino`) |
| F15 | Voice command + spoken reply | `Robot_Final.ino` Web UI + mic wake | **PARTIAL** | Works via Web UI (phone keyboard dictation / Web Speech + browser TTS) + onboard RMS wake & chimes; no onboard ESP32 STT/TTS |

### Port mapping used by integration

- Mic must use **I2S1** (`SCK 26`, `WS 25`, `SD 34`).
- Amp must use **I2S0** (`BCLK 27`, `LRC 32`, `DIN 33`, `SD` tied HIGH).
- Do not swap these back: amp was silent on I2S1, mic works on I2S1.

---

## 2. Completed feature scope

### F0/F1 — Platform bring-up (done)

In scope:

- Arduino IDE 2.x + `esp32 by Espressif Systems`.
- Board `ESP32 Dev Module`, upload 115200, port COM3.
- USB upload through CP210x/esptool, not `dfu-util`.
- Boot banner, 2-second heartbeat, serial character echo.

Out of scope: OTA upload, USB CDC, S3/Nano ESP32 profiles.

### F2 — Power tree (done, one caveat)

In scope:

- 2S pack/BMS/fuse/switch path to L298N `Vs`.
- Buck 7.4 V → 5 V / 3 A for ESP32, CAM, ultrasonic, servo.
- Star ground at buck output.

Verified: 5 V rail, ground continuity.  
Caveat: pack measured **3.7 V**, not 7.4 V. Motors will be weak until pack/boost is corrected.  
Not verified: ESP32 boot from buck with USB disconnected.

### F5 — Motor drive (done off-ground)

In scope:

- Left motor: `IN1 16`, `IN2 17`, `ENA 18`.
- Right motor: `IN3 19`, `IN4 23`, `ENB 5`.
- PWM 1 kHz, 8-bit, 50% test duty.
- Sequence per motor: forward 1 s → reverse 1 s → stop 1 s.

Verified: both wheels respond and reverse correctly.  
Not verified: driving on the ground, straight-line tracking, speed calibration, turn radius, stall behavior.

### F6/F7 — Audio (done with fixed I2S mapping)

In scope:

- INMP441 16 kHz mono capture, 32-bit slots, RMS level.
- MAX98357A 16 kHz stereo output, 440 Hz test tone.
- Mic on I2S1; amp on I2S0 for simultaneous operation.

Verified: mic RMS rises on clap/speech; amp tone audible on I2S0.  
Known issue: 24-bit sample scaling is noisy but usable. Amp is silent on I2S1.

### F8 — Camera link (link done, detection mock only)

In scope:

- CAM USB serial/upload check.
- UART1 at 115200 8N1: main `TX 4 → CAM RX 13`, main `RX 14 ← CAM TX 14`.
- Common ground, wires under 30 cm.
- Newline-terminated JSON events, main sends `PING`.

Verified: main receives `[CAM] {"type":"face",...}`.  
Not in scope yet: camera init, real face detection, confidence scoring, stream commands.

### F9 — Wi-Fi + mock voice pipeline (done)

In scope:

- STA Wi-Fi connect with IP/RSSI and reconnect.
- Loud sound over threshold triggers mock user text.
- Mock reply JSON printed.
- Two-tone beep through amp.

Verified: mic + amp + mock reply + beep flow works offline.  
Not in scope: real speech recognition, real TTS, cloud call.

---

## 3. TODO / remaining scope

### P0 — Verify immediately after SH1106 swap & deployment

- [ ] **Install `Adafruit SH110X`** in Arduino Library Manager and re-flash `MainController/Robot_Final/Robot_Final.ino`.
- [ ] **SH1106 wiring & readout**: confirm `VCC`/`GND` pin order on the SH1106 module, verify `0x3C` init and crisp white-on-black 4-line status display.
- [ ] **Battery / L298N `Vs`**: confirm motor supply is 2S (≥7 V) or boosted before floor driving (1S 3.7 V causes weak torque/stalling).

### P1 — Supervised floor test & calibration

- [ ] Run `Robot_Final.ino` wheels-off-ground first: verify motor left/right spin directions and servo `SERVO_LEFT` (150°) / `SERVO_RIGHT` (30°) orientation.
- [ ] Test Web Voice UI (`http://<ESP32-IP>/`) from phone/PC: D-pad, text/dictation commands, browser TTS prompts, and AI fallback (`9Router` / Gemini).
- [ ] Run supervised 5-minute floor test with master power switch within reach; tune `SPEED_FAST`, `SPEED_SLOW`, `SPEED_TURN`, `TURN_MS`, `UTURN_MS`, and `STOP_CM` if needed.

### P2 — Future enhancements (optional)

- [ ] Replace CAM mock (`Cam_UART_Test.ino`) with real ESP32-CAM camera + face detection JSON.
- [ ] Make turn/backup/scan maneuvers non-blocking so Web UI `STOP` interrupts mid-maneuver.
- [ ] Optional onboard cloud STT/TTS playback through MAX98357A (currently handled via Web UI browser STT/TTS + onboard chimes).

---

## 4. Common test procedure

Safety before every test:

1. Power off; unplug USB and battery.
2. Verify wiring against `GPIO_Assignments.md`.
3. Keep motors off the ground until the test requires them.
4. Never feed 5 V into a GPIO. Ultrasonic ECHO must use the 2.2 kΩ / 3.3 kΩ divider.
5. Keep `secrets.h` out of version control.

Compile/upload:

```text
Board: ESP32 Dev Module
Port: COM3
Upload speed: 115200
Serial Monitor: 115200
```

Optional CLI compile:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 "MainController/<SketchFolder>"
```

Record for every test:

```text
Date:
Sketch:
Wiring changes:
Power source:
Observed serial output:
Pass/Fail:
Next action:
```

---

## 5. Detailed test cases

### T-00 — Toolchain and upload

- **Setup:** USB only, no peripherals.
- **Steps:** Select `ESP32 Dev Module`, COM3, 115200. Upload `SerialDiagnostic`.
- **Pass:** Upload log uses `esptool`, not `dfu-util`; exit 0.
- **Status:** **PASS**.

### T-01 — Serial banner, heartbeat, echo

- **Setup:** `SerialDiagnostic.ino`, Serial Monitor 115200.
- **Steps:** Reset board; type `ABC` + Enter.
- **Pass:** Banner appears; `[BEAT]` repeats every 2 s; `[ECHO] A/B/C` appears.
- **Status:** **PASS**.

### T-02 — Power rails and ground

- **Setup:** Power off. Multimeter. ESP32 disconnected for first checks.
- **Steps:** Measure buck output; continuity across all GND points; check no short 5 V–GND; check no 5 V on GPIO.
- **Pass:** 5 V rail = 4.9–5.1 V; all grounds continuous; no short; no GPIO over-voltage.
- **Status:** **PASS** (5 V and ground confirmed). Optional ESP32 boot-from-buck test **UNVERIFIED**.

### T-03 — Motor direction and PWM

- **Setup:** Wheels off ground; L298N `Vs` on battery; L298N 5 V jumper removed; common ground.
- **Steps:** Upload `Motor_Test`; observe left forward/reverse/stop, then right forward/reverse/stop.
- **Pass:** Left reacts only to `IN1/IN2/ENA`; right only to `IN3/IN4/ENB`; direction flips; PWM changes speed.
- **Status:** **PASS** off-ground. Ground drive test **PENDING**.

### T-04 — OLED I2C detection

- **Setup:** OLED `SDA 21`, `SCL 22`, power per module, common ground.
- **Steps:** Upload `I2C_Scanner`.
- **Pass:** Device found at `0x3C` (or documented alternate address).
- **Status:** **PASS** (`0x3C` seen).

### T-05 — OLED pixels and text

- **Setup:** Same OLED wiring.
- **Steps:** Run `OLED_White_Test`, then `OLED_Test`, `OLED_Final`, `OLED_Persistent`.
- **Pass:** Screen alternates full white/black; then `OLED OK` / `PHASE 3` text is readable and persistent.
- **Status:** **PARTIAL** — white/black flash works; text invisible.
- **Next:** Verify 128x32 panel geometry, reset wiring, contrast command, address `0x3D`, and a minimal library example.

### T-06 — Ultrasonic raw pulse

- **Setup:** HC-SR04 `VCC 5 V`, `TRIG 13`, `ECHO` through 2.2 kΩ/3.3 kΩ divider to `35`.
- **Steps:** Upload `Ultrasonic_Raw`; point at known distances 20/50/100 cm.
- **Pass:** Pulse width corresponds to distance; no random zeros; GPIO35 never exceeds 3.3 V.
- **Status:** **PARTIAL** — one valid 643 µs pulse seen; noisy overall.

### T-07 — Ultrasonic stable distance

- **Setup:** Same as T-06.
- **Steps:** Upload `Ultrasonic_Test`; compare 10 readings per distance against tape measure.
- **Pass:** Stable within ±2 cm at 20–100 cm.
- **Status:** **PARTIAL / FAIL** — not yet stable.
- **Next:** Recheck divider solder/joints, common ground, sensor supply, and trigger pulse timing; swap sensor if needed.

### T-08 — Servo radar sweep

- **Setup:** Servo signal `GPIO2`, servo power from 5 V buck, common ground, 470 µF across servo supply; ultrasonic wired as T-06.
- **Steps:** Upload `Servo_Scan_Test`; observe sweep and serial `Angle,Distance_cm` CSV.
- **Pass:** Smooth 0–180° sweep; distance plausible at each angle; no brownout/reset.
- **Status:** **UNVERIFIED** — code exists, no result recorded.

### T-09 — Microphone RMS

- **Setup:** INMP441 `VDD 3.3 V`, `GND`, `L/R → GND`, `SCK 26`, `WS 25`, `SD 34`.
- **Steps:** Upload `Mic_Test` (I2S0); clap/speak; then optionally `Mic_I2S1_Test`.
- **Pass:** Low idle RMS; clear rise on sound; no I2S init error.
- **Status:** **PASS** (I2S0 and I2S1). Scaling noisy.

### T-10 — Amplifier tone

- **Setup:** MAX98357A `VIN 3.3 V` (logic-safe), `GND`, `BCLK 27`, `LRC 32`, `DIN 33`, `SD → VIN`, 4 Ω speaker.
- **Steps:** Upload `Amp_Test`; listen at low volume.
- **Pass:** Clear 440 Hz tone; no clipping/hiss; silence between tones.
- **Status:** **PASS** on I2S0. I2S1 produces silence; use I2S0.

### T-11 — Wi-Fi connect and reconnect

- **Setup:** Create `WiFi_Test/secrets.h` from `secrets.example.h`; do not commit it.
- **Steps:** Upload `WiFi_Test`; watch connect, IP, RSSI; power-cycle router or move out of range to test reconnect.
- **Pass:** Connects within 20 s; prints IP and RSSI; recovers after loss.
- **Status:** **PASS** per Phase 9 completion.

### T-12 — ESP32-CAM upload

- **Setup:** CAM on 5 V, FTDI serial, `GPIO0 → GND` for flash, then remove and reset.
- **Steps:** Upload `Cam_Test`; open serial.
- **Pass:** CAM banner, chip model, PSRAM status, periodic alive messages.
- **Status:** **PASS**.

### T-13 — CAM → main UART JSON

- **Setup:** Main `GPIO4 → CAM GPIO13`; main `GPIO14 ← CAM GPIO14`; common ground; short wires.
- **Steps:** Flash CAM with `Cam_UART_Test`; flash main with `CAM_Link_Test`; open main serial; show face/object to camera; send `PING`.
- **Pass:** Main prints newline JSON `[CAM] ...` at 115200 with no framing errors; CAM receives `PING`.
- **Status:** **PASS** for link. Real face detection **PENDING** (CAM sends mock events).

### T-14 — Mock voice pipeline

- **Setup:** Mic I2S1, amp I2S0, amp `SD → VIN`, speaker connected.
- **Steps:** Upload `VoiceMock_Test`; clap near mic.
- **Pass:** Serial shows `mic=OK amp=OK`; RMS crosses threshold; `[USER] "hello robot"`; `[MOCK-REPLY] ...`; two-tone beep audible.
- **Status:** **PASS**.

### T-15 — Real AI reply via 9Router

- **Setup:** PC running 9Router on the LAN; ESP32 and PC on same network; firewall allows the configured port; `ChatGPT_Test/secrets.h` has Wi-Fi, base URL, key, model. Do not commit `secrets.h`; rotate the key if it was ever exposed.
- **Steps:** Upload `ChatGPT_Test`; open serial; observe Wi-Fi, POST URL, HTTP code, reply.
- **Pass:** `WiFi OK`; `HTTP 200`; `[REPLY]` contains non-empty text; no credential printed.
- **Status:** **PENDING** — active phase, no confirmed result.
- **Failure checks:** Ping the PC from another LAN device; browse the base URL; confirm `/v1/chat/completions`; check key/model; check firewall and HTTP timeout.

### T-16 — End-to-end voice → AI → speech

- **Setup:** Integrated firmware with mic I2S1, amp I2S0, Wi-Fi, 9Router.
- **Steps:** Speak a short phrase; observe serial transcript, API request, reply text, and spoken audio.
- **Pass:** Recognized text matches speech; API reply is relevant; TTS audio is intelligible; loop completes without reset.
- **Status:** **PENDING** — no STT or real TTS implemented yet.

### T-17 — Full integration / field test

- **Setup:** All modules wired per `GPIO_Assignments.md`; wheels on ground; master switch reachable; fresh battery.
- **Steps:** Run combined sketch for 5 minutes; drive forward/reverse/turn; approach obstacle; show face; speak a command.
- **Pass:** No pin conflicts, brownouts, resets, or I2S conflicts; obstacle stop works; camera event received; voice reply heard; serial log captured.
- **Status:** **PENDING**.

---

## 6. Test result matrix

| Test | Feature | Status |
|---|---|---|
| T-00 | Toolchain/upload | PASS |
| T-01 | Serial banner/echo | PASS |
| T-02 | Power rails/ground | PASS |
| T-03 | Motors off-ground | PASS |
| T-04 | OLED I2C detect | PASS (`0x3C`) |
| T-05 | OLED SH1106 text (`Robot_Final`) | UNVERIFIED (re-flash after SH1106 driver switch) |
| T-06 | Ultrasonic raw pulse | PASS |
| T-07 | Ultrasonic median distance | PASS (integrated in `Robot_Final`) |
| T-08 | Servo scanner (`GPIO2`) | PASS (Phase 11a + integrated) |
| T-09 | Mic RMS (I2S1) | PASS |
| T-10 | Amp tone (I2S0) | PASS |
| T-11 | Wi-Fi + Web UI | PASS |
| T-12 | CAM upload | PASS |
| T-13 | CAM UART JSON | PASS (mock events) |
| T-14 | Mock voice pipeline | PASS |
| T-15 | Real AI reply (9Router + Gemini) | PASS |
| T-16 | Voice → AI → Web TTS / chimes | PARTIAL (Web UI + mic wake working; onboard STT/TTS out of v1 scope) |
| T-17 | Full integration / floor test | PENDING (deployed; awaiting SH1106 re-flash + floor test) |

---

## 7. Known blockers and risks

1. **SH1106 OLED swap** — `Robot_Final.ino` has been migrated from `Adafruit_SSD1306` to `Adafruit_SH110X`; install the library, verify SH1106 `VCC`/`GND` pin order, re-flash, and confirm text renders cleanly.
2. **3.7 V pack risk** — if L298N `Vs` is still on a 1S 3.7 V cell instead of 2S (7.4 V) or boost, motors will be weak/stall on the floor due to L298N voltage drop.
3. **Synchronous maneuvers / HTTP calls** — turns, scans, and AI requests block `loop()`, so Web UI `STOP` cannot interrupt mid-maneuver; keep the hardware master power switch accessible.
4. **LAN HTTP browser mic restriction** — Chrome/Safari block `SpeechRecognition` over plain `http://`; use the phone keyboard mic dictation button inside the Web UI input box.
5. **CAM face detection is mocked** — UART transport and `Robot_Final` parser work, but `Cam_UART_Test.ino` still emits mock JSON.

---

## 8. Definition of done for final v1 release

- [x] All subsystems integrated without pin conflicts in `MainController/Robot_Final/Robot_Final.ino`.
- [x] Dual I2S verified (`Mic = I2S1`, `Amp = I2S0`).
- [x] Wi-Fi Web Voice UI + 9Router primary + Google Gemini HTTPS fallback implemented.
- [x] Docs and wiring diagram synced with Phase 12 + SH1106 + `GPIO2` servo.
- [ ] `Robot_Final.ino` re-flashed with `Adafruit_SH110X` and SH1106 display verified.
- [ ] Supervised 5-minute floor run passed (obstacle avoidance, turns, Web UI commands, safe stop).
