/*
 * OLED raw-driver + GFX text test (128x64).
 * Uses proven raw init from GEO test, draws text into a GFXcanvas1 buffer,
 * then streams the buffer to the OLED page-by-page. No SSD1306 library.
 * Wiring: VCC 3.3/5V, GND, SDA=21, SCL=22.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>

#define OLED_ADDR 0x3C
#define W 128
#define H 64

GFXcanvas1 canvas(W, H);
String currentText = "OLED RAW OK";
String serBuf;
uint32_t lastCharMs = 0;
uint8_t orient = 0;  // 0:A1,C8  1:A0,C8  2:A1,C0  3:A0,C0

void setOrientation(uint8_t o) {
  cmd((o & 1) ? 0xA0 : 0xA1);  // segment remap
  cmd((o & 2) ? 0xC0 : 0xC8);  // COM scan direction
}

void cmd(uint8_t c) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x00);
  Wire.write(c);
  Wire.endTransmission();
}

void flushCanvas() {
  uint8_t *buf = canvas.getBuffer();
  // GFXcanvas1 is stored row-major, 8 horizontal pixels per byte:
  // byte index = y * ((W + 7) / 8) + x / 8, bit = x & 7.
  // OLED RAM is page-major (each byte = 8 vertical rows). Convert here.
  for (uint8_t p = 0; p < 8; p++) {
    cmd(0xB0 + p);
    cmd(0x00);
    cmd(0x10);
    Wire.beginTransmission(OLED_ADDR);
    Wire.write((uint8_t)0x40);
    for (int x = 0; x < W; x++) {
      uint8_t col = 0;
      for (uint8_t b = 0; b < 8; b++) {
        int y = p * 8 + b;
        if (buf[y * ((W + 7) / 8) + (x / 8)] & (0x80 >> (x & 7))) col |= (1 << b);
      }
      Wire.write(col);
    }
    Wire.endTransmission();
  }
}

void drawScreen(uint32_t secs) {
  if (currentText == "o") {
    orient = (orient + 1) % 4;
    setOrientation(orient);
    currentText = String("orient ") + String(orient);
    Serial.print(F("[RAW] orient="));
    Serial.println(orient);
  }
  if (currentText == "f") {
    canvas.fillScreen(1);
    flushCanvas();
    return;
  }
  if (currentText == "c") {
    canvas.fillScreen(0);
    flushCanvas();
    currentText = "cleared";
    return;
  }

  canvas.fillScreen(0);
  canvas.drawRect(0, 0, W, H, 1);
  canvas.setTextColor(1);

  // Short text: big centered. Long text: wrap into lines, no clipping.
  if (currentText.length() <= 10) {
    canvas.setTextSize(2);
    int16_t x1, y1;
    uint16_t tw, th;
    canvas.getTextBounds(currentText.c_str(), 0, 0, &x1, &y1, &tw, &th);
    int cx = (W - (int)tw) / 2 - x1;
    if (cx < 4) cx = 4;
    canvas.setCursor(cx, 22);
    canvas.print(currentText);
  } else {
    int perLine = 10;
    canvas.setTextSize(2);
    if (currentText.length() > 30) { perLine = 20; canvas.setTextSize(1); }
    int y = currentText.length() > 30 ? 6 : 4;
    for (int i = 0; i < (int)currentText.length() && y < 56; i += perLine) {
      canvas.setCursor(4, y);
      canvas.print(currentText.substring(i, min(i + perLine, (int)currentText.length())));
      y += (currentText.length() > 30) ? 12 : 18;
    }
  }

  canvas.setTextSize(1);
  if (currentText.length() <= 10) {
    canvas.setCursor(8, 38);
    canvas.print(F("Raw driver 0x"));
    canvas.print(OLED_ADDR, HEX);
    canvas.setCursor(8, 51);
    canvas.print(F("Up "));
    canvas.print(secs);
    canvas.print(F("s"));
  }
  flushCanvas();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Wire.begin(21, 22);

  // Proven raw init (same as GEO test)
  cmd(0xAE);
  cmd(0xD5); cmd(0x80);
  cmd(0xA8); cmd(0x3F);
  cmd(0xD3); cmd(0x00);
  cmd(0x40);
  cmd(0x8D); cmd(0x14);
  cmd(0x20); cmd(0x00);
  cmd(0xDA); cmd(0x12);
  cmd(0x81); cmd(0xFF);
  cmd(0xA4); cmd(0xA6);
  setOrientation(0);
  cmd(0xAF);

  canvas.fillScreen(0);
  flushCanvas();
  drawScreen(0);
  Serial.println(F("=== OLED RAW TEXT TEST ==="));
  Serial.println(F("Type text / f=white / c=clear / o=orientation"));
}

void loop() {
  while (Serial.available()) {
    char ch = (char)Serial.read();
    lastCharMs = millis();
    if (ch == '\n' || ch == '\r') {
      if (serBuf.length()) {
        currentText = serBuf;
        serBuf = "";
        drawScreen(millis() / 1000);
        Serial.print(F("[RAW] text="));
        Serial.println(currentText);
      }
    } else if (serBuf.length() < 32) {
      serBuf += ch;
    }
  }
  if (serBuf.length() && millis() - lastCharMs > 120) {
    currentText = serBuf;
    serBuf = "";
    drawScreen(millis() / 1000);
  }

  static uint32_t last = 0;
  if (millis() - last >= 2000) {
    last = millis();
    if (currentText != "f" && currentText != "c") drawScreen(millis() / 1000);
  }
}
