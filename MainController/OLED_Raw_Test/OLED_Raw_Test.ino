/*
 * Raw SSD1306/SH1106 test - no graphics library.
 * Full-screen WHITE / BLACK toggle every 2 s. Onboard LED (GPIO2) blinks.
 * Wiring: VCC 3.3V or 5V, GND, SDA=21, SCL=22.
 */
#include <Arduino.h>
#include <Wire.h>

#define OLED_ADDR 0x3C
#define LED_PIN 2

void cmd(uint8_t c) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x00);  // command stream
  Wire.write(c);
  Wire.endTransmission();
}

void fill(uint8_t pattern) {
  for (uint8_t page = 0; page < 8; page++) {
    cmd(0xB0 + page);   // set page
    cmd(0x00);          // low column
    cmd(0x10);          // high column
    Wire.beginTransmission(OLED_ADDR);
    Wire.write((uint8_t)0x40);  // data stream
    for (int i = 0; i < 128; i++) Wire.write(pattern);
    Wire.endTransmission();
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(LED_PIN, OUTPUT);
  Wire.begin(21, 22);
  Serial.println(F("=== RAW OLED TEST ==="));
  Serial.println(F("Wiring: VCC 3.3/5V, GND, SDA21, SCL22"));

  cmd(0xAE);          // display off
  cmd(0xD5); cmd(0x80);
  cmd(0xA8); cmd(0x3F);  // 64 rows
  cmd(0xD3); cmd(0x00);
  cmd(0x40);
  cmd(0x8D); cmd(0x14);  // charge pump ON
  cmd(0x20); cmd(0x00);  // horizontal addressing
  cmd(0xA1); cmd(0xC8);
  cmd(0xDA); cmd(0x12);
  cmd(0x81); cmd(0xFF);  // max contrast
  cmd(0xA4); cmd(0xA6);
  cmd(0xAF);          // display on
  Serial.println(F("init sent"));
}

void loop() {
  static bool white = false;
  white = !white;
  fill(white ? 0xFF : 0x00);
  digitalWrite(LED_PIN, white ? HIGH : LOW);
  Serial.print(F("[RAW] screen="));
  Serial.println(white ? F("WHITE") : F("BLACK"));
  delay(2000);
}
