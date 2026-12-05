/*
 * Phase 3 I2C scanner.
 * Wiring: SDA -> GPIO21, SCL -> GPIO22.
 * Prints every responding I2C address. Heartbeat in loop proves sketch is live.
 */
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println(F("=== I2C SCANNER ==="));
  Serial.flush();

  Wire.begin(21, 22);
  Wire.setTimeOut(100);
  delay(100);

  byte count = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("Found device at 0x"));
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
      count++;
    }
  }
  if (count == 0) {
    Serial.println(F("No I2C devices found."));
  } else {
    Serial.print(F("Total: "));
    Serial.println(count);
  }
  Serial.println(F("=== END ==="));
  Serial.flush();
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 1000) {
    last = millis();
    Serial.println(F("[SCAN] alive"));
    Serial.flush();
  }
}