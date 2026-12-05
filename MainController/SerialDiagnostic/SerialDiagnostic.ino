/*
 * Minimal ESP32 upload + serial diagnostic sketch.
 * No libraries. No pin activity. No Wi-Fi. No peripherals.
 * Goal: prove firmware upload and stable serial text.
 */
#include <Arduino.h>

static const uint32_t BAUD = 115200;

void setup()
{
  Serial.begin(BAUD);
  delay(100);

  Serial.println();
  Serial.println(F("=== ESP32 SERIAL DIAGNOSTIC v1 ==="));
  Serial.print(F("Sketch build: " __DATE__ " " __TIME__));
  Serial.println();
  Serial.print(F("Serial baud: "));
  Serial.println(BAUD);
  Serial.print(F("Free heap: "));
  Serial.print(ESP.getFreeHeap());
  Serial.println(F(" bytes"));
  Serial.print(F("Chip model: "));
  Serial.println(ESP.getChipModel());
  Serial.print(F("Chip cores: "));
  Serial.println(ESP.getChipCores());
  Serial.print(F("Flash size: "));
  Serial.print(ESP.getFlashChipSize() / (1024U * 1024U));
  Serial.println(F(" MB"));
  Serial.println(F("If you can read this, upload and serial RX are OK."));
  Serial.println(F("Type text + Enter; it will echo back."));
  Serial.println(F("=== END OF BOOT BANNER ==="));
}

void loop()
{
  static uint32_t lastBeat = 0;
  uint32_t now = millis();

  if (now - lastBeat >= 2000U) {
    lastBeat = now;
    Serial.print(F("[BEAT] up="));
    Serial.print(now / 1000U);
    Serial.print(F("s freeHeap="));
    Serial.print(ESP.getFreeHeap());
    Serial.println(F("B"));
  }

  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    Serial.print(F("[ECHO] "));
    Serial.println(c);
  }
}
