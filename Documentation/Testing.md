# Phase 1 test procedure (upload + serial only)

Electronics disconnected. USB only to main board.

## Steps

1. Arduino IDE 2.x: Tools → Board → Boards Manager → install **esp32 by Espressif Systems**.
2. Tools → Board → esp32 → **ESP32 Dev Module**.
3. Tools → Upload Speed = 115200, Port = **COM3**.
4. Open `MainController/SerialDiagnostic/SerialDiagnostic.ino`.
5. Sketch → Upload. Watch output: must show `esptool` / `Writing at 0x00010000...`,
   never `dfu-util`.
6. Serial Monitor: 115200 baud, "Both NL & CR" optional.

## Expected output

```
=== ESP32 SERIAL DIAGNOSTIC v1 ===
Sketch build: Nov 22 2026 19:10:00
Serial baud: 115200
Free heap: 34xxxx bytes
Chip model: ESP32
Chip cores: 2
Flash size: 4 MB
If you can read this, upload and serial RX are OK.
Type text + Enter; it will echo back.
=== END OF BOOT BANNER ===
[BEAT] up=2s freeHeap=34xxxxB
```

Typing `ABC` then Enter prints `[ECHO] A`, `[ECHO] B`, `[ECHO] C`.

## Checklist

- [ ] Board silkscreen read: ESP32 DevKit V1 / ESP32-D0WD / S3?
- [ ] CP210x present on COM3 (done on this PC)
- [ ] Espressif core installed
- [ ] Upload uses esptool, exit 0
- [ ] Banner + BEAT received
- [ ] Echo works → serial TX/RX both directions OK

Do not connect motors until this passes.
