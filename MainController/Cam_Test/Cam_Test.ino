/*
 * Phase 8 stage A: ESP32-CAM upload + serial test.
 * No camera init. Proves FTDI flash + serial.
 * Flash: GPIO0 -> GND, press RST, upload, then remove GPIO0-GND, RST.
 */
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("=== ESP32-CAM SERIAL TEST ==="));
  Serial.print(F("Chip: "));
  Serial.println(ESP.getChipModel());
  Serial.print(F("Cores: "));
  Serial.println(ESP.getChipCores());
  Serial.print(F("PSRAM: "));
  Serial.println(psramFound() ? F("yes") : F("no"));
  Serial.println(F("=== END ==="));
  Serial.flush();
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 2000) {
    last = millis();
    Serial.print(F("[CAM] alive up="));
    Serial.print(millis() / 1000);
    Serial.println(F("s"));
    Serial.flush();
  }
}