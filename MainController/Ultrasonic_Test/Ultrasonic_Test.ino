/*
 * HC-SR04 ultrasonic test + optional OLED (verified raw I2C driver).
 * Wiring:
 *   HC-SR04 VCC -> 5V, GND -> common GND
 *   TRIG -> GPIO13 (direct), ECHO -> 2.2k -> GPIO35, GPIO35 -> 3.3k -> GND
 *   OLED (optional): SDA21 SCL22, 0x3C, 128x64
 * Serial 115200: dist, raw us, valid samples, Robot_Final zone.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>

#define TRIG_PIN 13
#define ECHO_PIN 35
#define OLED_SDA 21
#define OLED_SCL 22
#define OLED_ADDR 0x3C
#define SCREEN_W 128
#define SCREEN_H 64

#define STOP_CM 22.0f
#define SLOW_CM 40.0f

GFXcanvas1 canvas(SCREEN_W, SCREEN_H);
bool oledOk = false;

void oledCmd(uint8_t c) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x00);
  Wire.write(c);
  Wire.endTransmission();
}

void oledFlush() {
  uint8_t *buf = canvas.getBuffer();
  for (uint8_t p = 0; p < 8; p++) {
    oledCmd(0xB0 + p);
    oledCmd(0x00);
    oledCmd(0x10);
    Wire.beginTransmission(OLED_ADDR);
    Wire.write((uint8_t)0x40);
    for (int x = 0; x < SCREEN_W; x++) {
      uint8_t col = 0;
      for (uint8_t b = 0; b < 8; b++) {
        int y = p * 8 + b;
        if (buf[y * ((SCREEN_W + 7) / 8) + (x / 8)] & (0x80 >> (x & 7))) col |= (1 << b);
      }
      Wire.write(col);
    }
    Wire.endTransmission();
  }
}

void oledInit() {
  oledCmd(0xAE);
  oledCmd(0xD5); oledCmd(0x80);
  oledCmd(0xA8); oledCmd(0x3F);
  oledCmd(0xD3); oledCmd(0x00);
  oledCmd(0x40);
  oledCmd(0x8D); oledCmd(0x14);
  oledCmd(0x20); oledCmd(0x00);
  oledCmd(0xDA); oledCmd(0x12);
  oledCmd(0x81); oledCmd(0xFF);
  oledCmd(0xA4); oledCmd(0xA6);
  oledCmd(0xA1); oledCmd(0xC8);
  oledCmd(0xAF);
  canvas.fillScreen(0);
  oledFlush();
}

uint32_t readOnceUs() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  return pulseIn(ECHO_PIN, HIGH, 25000);
}

float readMedianCm(uint32_t &medianUs, int &validN) {
  uint32_t v[5];
  int n = 0;
  for (int i = 0; i < 5; i++) {
    uint32_t us = readOnceUs();
    float cm = us * 0.0343f / 2.0f;
    if (us > 0 && cm > 2.0f && cm < 400.0f) v[n++] = us;
    if (i < 4) delay(25);
  }
  validN = n;
  if (n == 0) { medianUs = 0; return -1.0f; }
  for (int i = 1; i < n; i++) {
    uint32_t key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  medianUs = v[n / 2];
  return medianUs * 0.0343f / 2.0f;
}

const char *zoneLabel(float cm) {
  if (cm < 0) return "OPEN / NO ECHO";
  if (cm < STOP_CM) return "STOP (<22cm)";
  if (cm < SLOW_CM) return "SLOW (<40cm)";
  return "CLEAR";
}

void drawDisplay(float cm, uint32_t us, int validN) {
  if (!oledOk) return;
  canvas.fillScreen(0);
  canvas.setTextColor(1);
  canvas.setTextSize(1);
  canvas.setCursor(0, 0);
  canvas.print(F("HC-SR04 TEST"));
  canvas.drawFastHLine(0, 10, SCREEN_W, 1);

  canvas.setTextSize(2);
  canvas.setCursor(0, 15);
  if (cm < 0) canvas.print(F("OPEN"));
  else { canvas.print(cm, 1); canvas.print(F(" cm")); }

  canvas.setTextSize(1);
  canvas.setCursor(0, 36);
  canvas.print(zoneLabel(cm));
  canvas.setCursor(0, 46);
  canvas.print(F("us:"));
  canvas.print(us);
  canvas.print(F(" ok:"));
  canvas.print(validN);
  canvas.print(F("/5"));

  canvas.drawRect(0, 56, SCREEN_W, 8, 1);
  if (cm > 0) {
    int barW = map(constrain((int)cm, 0, 100), 0, 100, 0, SCREEN_W - 4);
    if (barW > 0) canvas.fillRect(2, 58, barW, 4, 1);
  }
  oledFlush();
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== HC-SR04 TEST (TRIG13 ECHO35) ==="));
  Serial.println(F("ECHO divider 2.2k/3.3k mandatory"));

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.beginTransmission(OLED_ADDR);
  oledOk = (Wire.endTransmission() == 0);
  if (oledOk) { oledInit(); Serial.println(F("OLED OK at 0x3C")); }
  else Serial.println(F("No OLED (serial only)"));
  Serial.flush();
}

void loop() {
  uint32_t oneUs = readOnceUs();
  int echoLevel = digitalRead(ECHO_PIN);
  Serial.print(F("one="));
  Serial.print(oneUs);
  Serial.print(F(" echo_lvl="));
  Serial.println(echoLevel);
  Serial.flush();

  uint32_t us = 0;
  int validN = 0;
  float cm = readMedianCm(us, validN);

  Serial.print(F("dist="));
  if (cm < 0) Serial.print(F("OPEN/no_echo"));
  else Serial.print(cm, 1);
  Serial.print(F("  us="));
  Serial.print(us);
  Serial.print(F("  valid="));
  Serial.print(validN);
  Serial.print(F("/5  zone="));
  Serial.println(zoneLabel(cm));
  Serial.flush();

  drawDisplay(cm, us, validN);
  delay(250);
}
