# Phase 1 – Upload failure diagnosis and Arduino IDE setup

## Findings (from this PC, 2026-11-22)

| Check | Result |
|---|---|
| USB device present | `Silicon Labs CP210x USB to UART Bridge (COM3)` |
| USB VID/PID | `VID_10C4 PID_EA60` |
| CP210x driver | Installed, `oem68.inf`, v11.6.0.420, status OK |
| Other serial ports | COM5/COM6 = Bluetooth, not ESP32 |
| Upload tool in error | `dfu-util` |
| Boards actually installed | Only `arduino:avr` 1.8.8 |
| ESP32 core | **not installed** (empty package folders) |
| ESP32 boards list | Empty |
| Sketch source on disk | `Ardino Code/sketch_ardino_esp32_car_code/*.ino` (17 lines, no libraries). Compiles locally to 288429 bytes with `esp32:esp32:esp32` – matches user's 286393-byte build. |

## Local verification (2026-11-22)

Installed `esp32:esp32@2.0.17` via arduino-cli, then compiled on this machine:

```
$ arduino-cli compile --fqbn esp32:esp32:esp32 MainController/SerialDiagnostic
Sketch uses 289885 bytes (22%) of program storage space. Maximum is 1310720 bytes.

$ arduino-cli compile --fqbn esp32:esp32:esp32 "Ardino Code/sketch_ardino_esp32_car_code"
Sketch uses 288429 bytes (22%) of program storage space. Maximum is 1310720 bytes.
```

Correct board entry → maximum **1310720** bytes, not **3145728**. Combined with
`dfu-util`, this proves the original upload used a Nano ESP32 / S3 DFU board profile.
Current selection `ESP32 Dev Module` + COM3 is correct; user reports diagnostic
sketch now uploads.

`dfu-util 0.11-arduino4` + maximum size `3145728 bytes` + `320 KB` RAM is the
signature of **Arduino Nano ESP32** (`arduino:esp32:nano_nora`) if that board
were installed. Its `boards.txt` entry has `nano_nora.upload.tool=dfu-util`,
`maximum_size=3145728`, `maximum_data_size=327680`, and USB VID/PID `2341:0070`.
CP210x on COM3 is `10C4:EA60`. The selected board does **not** match the USB
hardware. Classic ESP32 DevKit V1 uses `esptool_py` over the CP210x COM port,
never `dfu-util`.

Secondary fault: ESP32 core not installed on this machine. Copying a build log
from another machine/point in time does not prove a usable local toolchain.

## Exact corrective steps

1. Disconnect all robot electronics. USB from PC to **main** ESP32 DevKit V1 only.
2. Device Manager → Ports (COM & LPT): confirm `CP210x ... (COM3)`. If absent,
   install Silicon Labs CP210x driver (already OK on this PC). Do not use COM5/COM6.
3. Arduino IDE → Tools → Board → Boards Manager…
   - Search `esp32`.
   - Install **"esp32 by Espressif Systems"** version **2.0.17** (or 3.x; both
     supported by this project). Do **not** install "Arduino ESP32 Boards".
4. Tools → Board → esp32 → **ESP32 Dev Module**.
5. Tools → Upload Speed → `115200`.
6. Tools → USB Mode → `Hardware CDC and JTAG` only for S3. On classic ESP32 this
   menu does not exist; ignore it.
7. Tools → Port → **COM3**. Do not select `dfu`, `COM5`, `COM6`.
8. Tools → Get Board Info: if AVR or Nano info appears, wrong board still selected.
9. Open `MainController/SerialDiagnostic/SerialDiagnostic.ino`.
10. Sketch → Upload. Press and hold the board's `BOOT` (GPIO0) button only if
    autoreset fails; release after "Connecting..." appears.
11. Serial Monitor 115200 baud: expect boot banner and 2-second `[BEAT]` lines.

Expected compile size for this sketch on `esp32:esp32:esp32` is far below the
286 KB in the user log. That is fine; no full firmware needed for this test.

## If upload still fails

- Arduino IDE → File → Preferences → show verbose output during: upload.
  Paste full log; identify the `esptool` command line and `--port`.
- Windows Device Manager: watch COM3 disappear/reappear during reset. If no
  disappearance, BOOT button sequence required or bad USB cable (data-capable
  cable, not charge-only).
- If error says `Failed to connect to ESP32: Timed out waiting for packet header`,
  hold BOOT through reset, try 115200, then 921600 only after success.

## Phase 1 checklist (complete)

- [x] Upload error root cause identified from local toolchain evidence
- [x] Minimal diagnostic sketch created
- [x] User confirms board = classic ESP32 DevKit V1
- [x] Espressif ESP32 core installed (`esp32:esp32@2.0.17`)
- [x] Diagnostic sketch uploads via COM3 with `esptool`, not `dfu-util` (user report)
- [x] Serial Monitor shows expected banner (user confirmed phase 1 working)
- [x] Wiring diagram photo reviewed (photo has ECHO/DIN conflicts; documented map wins)
