# Master TODO – build the robot one phase at a time

Read this file top to bottom. Do **not** skip a phase. Each phase has:
**Goal → Parts → Wiring → Program → Test → Pass check**. Tick only after the
pass check succeeds. If a phase fails, stop and fix it before moving on.

Source of truth for pins: `GPIO_Assignments.md`. Power: `Wiring.md`.
Phase-wise wiring diagram: `Diagram/PHASE_WIRING_DIAGRAM.md`.
Upload/setup details: `Installation.md`. Phase 1 output: `Testing.md`.

## Rules (read once)

1. Power off before every wire change. Unplug USB and remove battery.
2. Motors stay disconnected until Phase 5. No exceptions.
3. One module at a time. Wire → test → then add the next.
4. 5 V ECHO never goes straight into ESP32. Use the divider in Phase 4.
5. Never use GPIO 0, 12, 15 for peripherals (boot pins).
6. Common ground: every module GND ties to ESP32 GND and buck GND.
7. API keys go in `secrets.h` (git-ignored), never in `.ino`.

## Master checklist (quick view)

- [x] **Phase 0** – Identify board + install tools *(done on this PC)*
- [x] **Phase 1** – USB upload + serial echo *(banner + BEAT + echo confirmed)*
- [x] **Phase 2** – Power tree + common ground, multimeter check
- [x] **Phase 3** – OLED Display (I2C) ← DONE (128x64 at 0x3C, SDA21/SCL22; **raw I2C driver verified** — GFXcanvas1 → page buffer, clear text; SH1106/SSD1306 library rejected)
- [x] **Phase 4** – HC-SR04 ultrasonic (divider on ECHO) ← DONE (distances usable; 5-sample median in integration)
- [x] **Phase 5** – L298N + motors, wheels off ground ← DONE (both wheels respond forward/reverse)
- [x] **Phase 6** – INMP441 microphone (I2S0) ← DONE (RMS responds to sound; integration uses **I2S1**)
- [x] **Phase 7** – MAX98357A amplifier (I2S1) ← DONE (works on I2S0; I2S1 silent. Integration: amp **I2S0**, mic **I2S1**)
- [x] **Phase 8** – ESP32-CAM UART link ← DONE (CAM JSON received on main: `[CAM] {"type":"face",...}`; real face detection still future work)
- [x] **Phase 9** – Wi-Fi + mocked ChatGPT reply (offline) ← DONE (mic I2S1 + amp I2S0 + mock reply + beeps)
- [x] **Phase 10** – Real AI API via `secrets.h` ← DONE (9Router LAN primary + Google Gemini HTTPS fallback)
- [x] **Phase 11** – Modular integration tests ← DONE (11a brain + 11b voice + 11c off-ground drive sketch ready)
  - [x] 11a Brain test (`Robot_Brain_Test.ino`): OLED + HC-SR04 + servo + Wi-Fi/9Router ← DONE
  - [x] 11b Voice loop (`Robot_Voice_Test.ino`): mic I2S1 → AI → amp I2S0 ← DONE
  - [x] 11c Drive (`Motor_Drive_Test.ino`): L298N motors, wheels off ground ← READY / SUPERSEDED BY `Robot_Final`
- [ ] **Phase 12** – Final integrated firmware (`MainController/Robot_Final/Robot_Final.ino`) ← DEPLOYED / FIELD VERIFICATION ACTIVE
  - [x] Integrated sketch deployed to ESP32 (Auto path-finding + Web Voice UI + 9Router/Gemini AI + CAM UART)
  - [x] OLED `Robot_Final.ino` switched to raw I2C driver (0x3C, orientation `A1/C8`, MSB-first bit conversion) — compile OK, re-flash pending
  - [x] AI primary 9Router `192.168.1.238:20128/v1` model `free-combo` → HTTP 200 verified; ESP32 boot prints `TCP=OPEN`
  - [x] Google Gemini HTTPS fallback implemented in `askAI()` (`GOOGLE_BASE_URL` `/v1beta/openai`, model `gemini-flash-latest`) — **key has 402 depleted credits**, add credits/free-tier key to activate
  - [x] HC-SR04 verified: TRIG13 / ECHO35 divider 2.2k+3.3k, 5-sample median, zones STOP<22 / SLOW<40 / CLEAR; 150 cm and 19 cm readings stable valid=5/5 (USB 5V power; 3.3V/unstable boost gave no echo)
  - [x] Web Voice UI (port 80) + serial/`/cmd` local words: `auto/stop/left/right/forward/back/scan/ask/mic` work
  - [x] CAM `{"face":true}` → `faceSeen` → OLED `Cam Y` only (not used in driving decisions)
  - [ ] Mic hears loudness only (wake trigger); no word recognition on ESP32 — use phone keyboard mic or add STT later
  - [ ] MAX98357A plays tones only; replies spoken by browser `speechSynthesis`, not robot speaker (needs server TTS → PCM)
  - [ ] Battery-only power: 1S 3.7 V → boost 5 V → `5V/VIN`; `POWERON_RESET` seen, boost/cap not verified yet
  - [ ] Confirm battery voltage on L298N `Vs` (2S / ≥7 V for usable floor torque)
  - [ ] Wheels-on-ground supervised 5-minute run + tune `SPEED_*`, `TURN_MS`, `STOP_CM`

---

## Phase 0 – Tools and parts (done)

**Goal:** correct board, correct driver, correct core.

- [x] Board = classic **ESP32 DevKit V1** (not Nano ESP32, not S3)
- [x] USB cable is data-capable; port **COM3**, CP210x driver OK
- [x] Arduino IDE 2.x installed
- [x] Board package **esp32 by Espressif Systems 4.0.0** installed (`ledcAttach` + `ESP_I2S.h` used in `Robot_Final.ino`)
- [x] Tools → Board → **ESP32 Dev Module**, Upload Speed 115200, Port COM3
- [ ] Write down your GPIO map on paper from `GPIO_Assignments.md`

**Photo conflict resolved:** do not wire HC-SR04 ECHO to GPIO34 (mic owns it) and
do not wire amp DIN to GPIO22 (OLED owns it). Use the documented map.

---

## Phase 1 – USB upload + serial (electronics disconnected)

**Goal:** prove PC ↔ board text works before attaching anything.

**Wiring:** USB cable only. Nothing else connected to ESP32.

**Program:**
1. Open `MainController/SerialDiagnostic/SerialDiagnostic.ino`.
2. Sketch → Upload. Output must show `esptool` / `Writing at 0x00010000...`,
   never `dfu-util`.
3. If "Connecting..." hangs, hold **BOOT** button until it starts.

**Test:**
4. Serial Monitor → **115200 baud**. Expect banner + `[BEAT]` every 2 s.
5. Type `ABC` + Enter → expect `[ECHO] A`, `[ECHO] B`, `[ECHO] C`.

**Pass check:**
- [ ] Banner seen (paste output into chat so we can confirm)
- [ ] `[BEAT]` lines repeat
- [ ] Echo returns characters

Do not connect any module until all three tick.

---

## Phase 2 – Power tree and common ground (no motors yet) — DONE 2026-11-22

**Goal:** safe 5 V / 3.3 V rails, one shared ground.

**Parts:** 2S 18650 pack + BMS, 10 A fuse, master switch, DC-DC buck (7.4 V →
5 V / 3 A), multimeter.

**Wiring (power off):**
1. Pack + → BMS → fuse → master switch → one node called `VBAT`.
2. `VBAT` → L298N `Vs` (motor supply) — leave L298N outputs unconnected.
3. `VBAT` → buck IN+; pack − → buck IN−.
4. Buck OUT+ = `5V_RAIL`; buck OUT− = `GND`.
5. `5V_RAIL` → ESP32 **VIN**; `5V_RAIL` → ESP32-CAM 5 V; `5V_RAIL` → HC-SR04 VCC.
6. Tie all module GND pins to `GND` (star point at buck output).
7. Measure with multimeter **before** powering ESP32: `5V_RAIL` = 4.9–5.1 V,
   no shorts between `5V_RAIL` and `GND`.

**Program:** none. Multimeter only.

**Pass check:**
- [x] Buck reads 5 V ±0.1 V ✅ user measured 5 V
- [x] Continuity between all GND points ✅ user confirmed
- [x] No 5 V on any ESP32 GPIO ✅ no ESP32 connected
- [ ] ESP32 boots from USB with buck on (optional sanity)

**Notes:**
- Pack reads **3.7 V** on user multimeter, not 7.4 V. Likely 1S pack. Buck still delivers 5 V, so logic rail OK. L298N `Vs` = 3.7 V — motors will be weak. Check if another cell/BMS is in parallel for 7.4 V, or plan a boost if you need more motor torque.
- Phase 2 electronics are done: power off, modules disconnected, safe to start Phase 3.

---

## Phase 3 – OLED SSD1306 (I2C)

**Goal:** text on screen.

**Parts:** SSD1306 0.96" I2C module.

**Wiring (power off):**
1. OLED `VCC` → `5V_RAIL` (or 3.3 V if module requires it).
2. OLED `GND` → `GND`.
3. OLED `SDA` → ESP32 **GPIO21**.
4. OLED `SCL` → ESP32 **GPIO22**.

**Program:**
1. Library: install **Adafruit SSD1306** + **Adafruit GFX** via Library Manager.
2. Create sketch `MainController/OLED_Test/OLED_Test.ino`.
3. `Wire.begin(21, 22);` then `display.begin(SSD1306_SWITCHCAPVCC, 0x3C);`.
4. Print `"OLED OK"` and call `display.display();`.

**Test:** upload, open Serial Monitor, look at screen.

**Pass check:**
- [ ] Screen shows `OLED OK`
- [ ] No I2C error in serial

---

## Phase 4 – HC-SR04 ultrasonic (with divider)

**Goal:** distance in cm on serial monitor.

**Parts:** HC-SR04, 2.2 kΩ resistor, 3.3 kΩ resistor.

**Wiring (power off):**
1. VCC → `5V_RAIL`, GND → `GND`.
2. TRIG → ESP32 **GPIO13** (direct, 3.3 V OK).
3. ECHO → divider: ECHO → 2.2 kΩ → GPIO35 **and** GPIO35 → 3.3 kΩ → GND.
   GPIO35 reads ~3.3 V max, never 5 V.

**Program:**
1. New sketch `MainController/Ultrasonic_Test/Ultrasonic_Test.ino`.
2. `pinMode(13, OUTPUT); pinMode(35, INPUT);`
3. 10 µs TRIG pulse; `pulseIn(35, HIGH, 30000);` → `cm = duration * 0.0343 / 2;`
4. Print cm every 500 ms.

**Test:** point at a wall 20–100 cm away, watch values.

**Pass check:**
- [ ] Stable reading within ±2 cm of tape measure
- [ ] GPIO35 never sees 5 V (divider verified)

---

## Phase 5 – L298N + motors (wheels OFF ground)

**Goal:** each wheel spins correct direction at chosen speed.

**Parts:** L298N, 2 DC motors, separate motor supply already on `VBAT`.

**Wiring (power off):**
1. L298N `Vs` → `VBAT`; L298N `GND` → `GND`; L298N `5V` → leave jumper
   **removed** (ESP32 powered by buck, do not back-feed).
2. IN1 → GPIO16, IN2 → GPIO17, ENA → GPIO18 (PWM).
3. IN3 → GPIO19, IN4 → GPIO23, ENB → GPIO5 (PWM).
4. Motor A wires → L298N OUT1/OUT2; Motor B → OUT3/OUT4.
5. **Lift car on a box so wheels spin freely.**

**Program:**
1. New sketch `MainController/Motor_Test/Motor_Test.ino`.
2. `ledcSetup` channels 0/1 at 1 kHz, 8-bit on GPIO18/5.
3. Sequence: forward 1 s → reverse 1 s → stop 1 s, each motor separately.

**Test:** run sequence; observe wheel direction.

**Pass check:**
- [ ] Left wheel responds to IN1/IN2/ENA only
- [ ] Right wheel responds to IN3/IN4/ENB only
- [ ] Direction flips correctly
- [ ] If spin direction reversed, swap that motor's two wires

Only after this passes put wheels on ground.

---

## Phase 6 – INMP441 microphone (I2S0)

**Goal:** read mic samples, print RMS level.

**Wiring (power off):**
1. INMP441 `VDD` → 3.3 V; `GND` → `GND`; `L/R` → GND (left channel).
2. `SCK` → GPIO26, `WS` → GPIO25, `SD` → GPIO34.

**Program:**
1. New sketch `MainController/Mic_Test/Mic_Test.ino`.
2. Configure I2S0: `I2S_MODE_MASTER | I2S_MODE_RX`, sample 16000 Hz, 16 bit.
3. Read 512 samples, compute RMS, print every 500 ms.

**Test:** clap near mic; RMS should jump above idle.

**Pass check:**
- [ ] RMS baseline low, rises on speech/clap
- [ ] No I2S install error

---

## Phase 7 – MAX98357A amplifier (I2S1)

**Goal:** play a test tone through speaker.

**Wiring (power off):**
1. MAX98357A `VIN` → 5 V rail, `GND` → GND.
2. `BCLK` → GPIO27, `LRC` → GPIO32, `DIN` → GPIO33.
3. Speaker wires → `OUT+`/`OUT−`. Start at low volume.

**Program:**
1. New sketch `MainController/Amp_Test/Amp_Test.ino`.
2. Configure I2S1 as TX, 16000 Hz, 16 bit.
3. Generate 440 Hz sine for 2 s, then silence 1 s.

**Test:** hear tone; no distortion at low volume.

**Pass check:**
- [ ] Clear 440 Hz tone
- [ ] No clipping/hiss

---

## Phase 8 – ESP32-CAM UART link

**Goal:** main board receives face-detection JSON from CAM.

**Wiring (power off):**
1. CAM 5 V → `5V_RAIL`, GND → `GND`.
2. Main GPIO4 (TX1) → CAM GPIO13 (U1RXD).
3. Main GPIO14 (RX1) ← CAM GPIO14 (U1TXD).
4. Keep wires < 30 cm. Common ground mandatory.

**Program:**
1. CAM runs its own sketch (AI-Thinker board package).
2. Main sketch `MainController/CAM_Link_Test/CAM_Link_Test.ino`:
   `Serial1.begin(115200, SERIAL_8N1, 14, 4);` print incoming lines.
3. CAM sends `{"face":true,"count":1,"confidence":0.82}\n`.

**Test:** show face to camera; JSON appears on main serial.

**Pass check:**
- [ ] Newline-terminated JSON received
- [ ] No framing errors at 115200

---

## Phase 9 – Wi-Fi + mocked ChatGPT (offline)

**Goal:** full voice-to-reply flow with fake cloud answer.

**Program:**
1. Connect Wi-Fi (SSID/password in `secrets.h`).
2. Pipeline: mic → mock text `"hello robot"` → mock reply JSON → amp TTS.
3. No real API call yet.

**Test:** speak, hear canned reply. All offline except Wi-Fi association.

**Pass check:**
- [ ] Wi-Fi connects
- [ ] Mock reply triggers amp

---

## Phase 10 – Real ChatGPT API

**Goal:** real cloud reply, credentials safe.

**Program:**
1. `secrets.h` (git-ignored): `WIFI_SSID`, `WIFI_PASS`, `OPENAI_API_KEY`.
2. HTTPS POST to Chat Completions; print reply; feed to amp.
3. Add `secrets.h` to `.gitignore` before any commit.

**Pass check:**
- [ ] Real reply received and spoken
- [ ] `git status` shows no `secrets.h`

---

## Phase 11 / 12 – Integration (`Robot_Final.ino`) + field test

- [x] Combine all modules in one sketch without pin conflicts (`MainController/Robot_Final/Robot_Final.ino`)
- [x] Record final pin map in `GPIO_Assignments.md` (updated for SH1106 OLED, `GPIO2` servo, Mic I2S1 / Amp I2S0)
- [ ] Re-flash `Robot_Final.ino` after SH1106 driver switch (`Adafruit_SH110X`) and verify crisp OLED readout
- [ ] Confirm motor supply (`Vs` ≥ 7 V / 2S pack) before floor test
- [ ] Wheels on ground, supervised run (verify auto path-finding, turn duration, and Web Voice UI)
- [ ] E-stop / master power switch reachable (turns/scans/AI calls are synchronous)
- [ ] Log serial output during 5-minute run

---

## How to report progress

After each phase, paste: phase number, pass check results, serial output,
and any error text. I will give the next sketch or fix only that phase.
