# Features, TODO & Test Plan — AI Robo Zam X

Status snapshot: **2026-12-05**  
Board: classic **ESP32 DevKit V1** (`esp32:esp32:esp32`, ESP32 Dev Module)  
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
| F3 | OLED SSD1306 I2C | `OLED_Test`, `OLED_White_Test`, `OLED_Debug`, `OLED_Final`, `OLED_Persistent` | **PARTIAL** | I2C init at `0x3C`; pixels flash white/black; text invisible |
| F4 | HC-SR04 ultrasonic | `Ultrasonic_Raw`, `Ultrasonic_Test` | **PARTIAL** | One valid 643 µs pulse; readings noisy |
| F5 | L298N + 2 motors | `Motor_Test.ino` | **PASS** | Both wheels forward/reverse, wheels off ground |
| F6 | INMP441 microphone | `Mic_Test.ino` (I2S0), `Mic_I2S1_Test.ino` (I2S1) | **PASS** | RMS responds to sound; 24-bit scaling noisy but usable |
| F7 | MAX98357A amplifier | `Amp_Test.ino` | **PASS** | Tone works on I2S0; I2S1 silent |
| F8 | ESP32-CAM UART link | `Cam_Test`, `Cam_UART_Test`, `CAM_Link_Test` | **PASS** | CAM JSON received by main board |
| F9 | Wi-Fi + mocked voice reply | `WiFi_Test`, `VoiceMock_Test` | **PASS** | Mic I2S1 + amp I2S0 + mock reply + beeps |
| F10 | Real AI reply via 9Router | `ChatGPT_Test.ino` | **PENDING** | Active phase; HTTP LAN test not confirmed |
| F11 | Full integration + field test | none | **PENDING** | Not started |
| F12 | Servo radar scanner | `Servo_Scan_Test.ino` | **UNVERIFIED** | Sketch exists; no pass record |
| F13 | OLED serial name display | `OLED_Display_text.ino.ino` | **BLOCKED** | Blocked by F3 text problem |
| F14 | Real face detection | CAM firmware not in repo | **PENDING** | CAM currently sends mock JSON only |
| F15 | Speech-to-text + real TTS | none | **PENDING** | Current pipeline uses loudness trigger and beep only |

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

### P0 — Unblock partial features

- [ ] **OLED text**: confirm 128x32 vs 128x64, reset pin, contrast, `0x3C`/`0x3D`, orientation; try known-good SSD1306 library example.
- [ ] **Ultrasonic stability**: recheck ECHO divider values and ground; test at fixed 20/50/100 cm; replace sensor if pulses remain random.
- [ ] **Battery**: confirm pack is 1S or 2S; use 2S or boost for usable motor torque.

### P1 — Real AI and usable voice loop

- [ ] Confirm PC + ESP32 are on same LAN; 9Router running; firewall allows port `20128`.
- [ ] Run `ChatGPT_Test`; require HTTP 200 and non-empty `[REPLY]`.
- [ ] Add speech-to-text input (cloud STT or local command set).
- [ ] Add real TTS audio playback through MAX98357A.
- [ ] Replace fixed test prompt with recognized user text.
- [ ] Add timeout/retry and safe failure output.

### P1 — Sensors and motion

- [ ] Verify `Servo_Scan_Test` sweep 0–180° with stable distance CSV.
- [ ] Add obstacle-stop threshold using ultrasonic.
- [ ] Add manual drive test with wheels on ground; measure straight-line drift.
- [ ] Add emergency stop / master switch check.

### P2 — Camera and integration

- [ ] Replace CAM mock with real camera + face detection JSON.
- [ ] Define CAM command protocol (`STREAM_START`, `STREAM_STOP`, `PING`).
- [ ] Build one integrated sketch with all peripherals, no pin conflicts.
- [ ] Mirror all GPIOs into `GPIO_Assignments.md`.
- [ ] Run 5-minute supervised field test with serial log.

### P3 — Documentation cleanup

- [ ] Reconcile `TODO.md` body checkboxes with the master checklist (Phases 5–9 are marked done only in the summary).
- [ ] Record final pass/fail results in this file.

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
| T-04 | OLED I2C detect | PASS |
| T-05 | OLED text | PARTIAL / FAIL |
| T-06 | Ultrasonic raw pulse | PARTIAL |
| T-07 | Ultrasonic stable distance | PARTIAL / FAIL |
| T-08 | Servo radar | UNVERIFIED |
| T-09 | Mic RMS | PASS |
| T-10 | Amp tone | PASS |
| T-11 | Wi-Fi | PASS |
| T-12 | CAM upload | PASS |
| T-13 | CAM UART JSON | PASS (mock events) |
| T-14 | Mock voice pipeline | PASS |
| T-15 | Real AI reply | PENDING |
| T-16 | Voice → AI → speech | PENDING |
| T-17 | Full integration | PENDING |

---

## 7. Known blockers and risks

1. **OLED text invisible** while pixels work — display config/geometry/contrast issue, not I2C wiring. Blocks F3 and F13.
2. **Ultrasonic noisy** — blocks reliable obstacle avoidance and radar feature.
3. **3.7 V pack** — weak motor supply; verify battery configuration before ground testing.
4. **No real STT/TTS** — current “voice” flow only detects loudness and beeps; not a real conversation loop.
5. **CAM face detection is mocked** — UART transport works, perception does not.
6. **Real AI untested** — 9Router LAN endpoint, firewall, key, and model still need end-to-end confirmation.
7. **Doc drift** — `TODO.md` summary marks Phases 5–9 done while body checkboxes remain unchecked.

---

## 8. Definition of done for the completed scope

The currently completed features count as done only when the following remain true:

- [x] Upload works through esptool on COM3.
- [x] Serial banner, heartbeat, and echo work.
- [x] 5 V rail and common ground verified.
- [x] Both motors respond forward/reverse off-ground.
- [x] Mic RMS responds on I2S1.
- [x] Amp tone plays on I2S0.
- [x] Main receives newline JSON from CAM over UART1.
- [x] Wi-Fi connects and mock voice reply beeps.

Next gate: finish **T-05**, **T-07**, **T-15**, then build **T-16/T-17**.
