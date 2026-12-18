/*
 * OLED geometry test: lights ONE 8-row band white at a time.
 * Serial prints which band is being drawn. Watch the display and note
 * which bands actually light up (and whether full width or partial).
 * VCC 3.3/5V, GND, SDA=21, SCL=22.
 */
#include <Arduino.h>
#include <Wire.h>

#define OLED_ADDR 0x3C

void cmd(uint8_t c) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x00);
  Wire.write(c);
  Wire.endTransmission();
}

void fillPage(uint8_t page, uint8_t pattern) {
  cmd(0xB0 + page);
  cmd(0x00);
  cmd(0x10);
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x40);
  for (int i = 0; i < 128; i++) Wire.write(pattern);
  Wire.endTransmission();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Wire.begin(21, 22);

  cmd(0xAE);
  cmd(0xD5); cmd(0x80);
  cmd(0xA8); cmd(0x3F);   // multiplex 64
  cmd(0xD3); cmd(0x00);
  cmd(0x40);
  cmd(0x8D); cmd(0x14);   // charge pump
  cmd(0x20); cmd(0x00);   // horizontal addressing
  cmd(0xA1); cmd(0xC8);
  cmd(0xDA); cmd(0x12);
  cmd(0x81); cmd(0xFF);
  cmd(0xA4); cmd(0xA6);
  cmd(0xAF);

  for (uint8_t p = 0; p < 8; p++) fillPage(p, 0x00);
  Serial.println(F("=== GEO TEST: 8 bands, 2s each ==="));
  Serial.println(F("Note which band lights: rows 0-7, 8-15, ... 56-63"));
}

void loop() {
  for (uint8_t p = 0; p < 8; p++) {
    for (uint8_t q = 0; q < 8; q++) fillPage(q, 0x00);
    fillPage(p, 0xFF);
    Serial.print(F("[GEO] band "));
    Serial.print(p);
    Serial.print(F(" = rows "));
    Serial.print(p * 8);
    Serial.print(F(".."));
    Serial.println(p * 8 + 7);
    Serial.flush();
    delay(2000);
  }
}
