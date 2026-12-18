/*
 * SSD1306 OLED I2C test + Serial Monitor text display (128x64).
 *
 * Wiring:
 *   VCC -> 3.3V or 5V (CHECK SSD1306 silkscreen: VCC/GND order is often swapped vs SSD1306!)
 *   GND -> GND
 *   SDA -> GPIO21
 *   SCL -> GPIO22
 *
 * Features:
 *   - Auto-detects I2C address 0x3C or 0x3D
 *   - Type ANY text in Serial Monitor (115200 baud) -> shows it on SSD1306 & echoes on Serial
 *   - Heartbeat prints OLED status (OK/NOT FOUND), I2C address, and current displayed text
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_SDA 21
#define OLED_SCL 22
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
uint8_t detectedAddr = 0;
bool oledOk = false;

String currentText = "SSD1306 OK";
String serialBuf = "";
uint32_t lastCharMs = 0;

uint8_t findOledAddress() {
  const uint8_t candidates[2] = {0x3C, 0x3D};
  for (uint8_t i = 0; i < 2; i++) {
    Wire.beginTransmission(candidates[i]);
    if (Wire.endTransmission() == 0) {
      return candidates[i];
    }
  }
  return 0;
}

void drawTestScreen(uint32_t secs) {
  if (!oledOk) return;

  if (currentText == "c") {  // force clear
    display.clearDisplay();
    display.display();
    currentText = "cleared";
  }
  if (currentText == "f") {  // full-white test: every pixel ON
    display.fillScreen(SSD1306_WHITE);
    display.display();
    return;
  }
  if (currentText == "i") {  // invert whole screen
    static bool inv = false;
    inv = !inv;
    display.invertDisplay(inv);
    currentText = inv ? "inverted" : "normal";
  }

  display.clearDisplay();
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
  display.setTextColor(SSD1306_WHITE);

  // Pick largest text size (2 or 1) that fits the width
  int16_t x1 = 0, y1 = 0;
  uint16_t w = 0, h = 0;
  int sz = 2;
  display.setTextSize(sz);
  display.getTextBounds(currentText.c_str(), 0, 0, &x1, &y1, &w, &h);
  if (w > SCREEN_WIDTH - 10) {
    sz = 1;
    display.setTextSize(sz);
    display.getTextBounds(currentText.c_str(), 0, 0, &x1, &y1, &w, &h);
  }

  int16_t cx = (SCREEN_WIDTH - (int16_t)w) / 2 - x1;
  if (cx < 4) cx = 4;
  display.setCursor(cx, (sz == 2) ? 10 : 14);
  display.print(currentText);

  // Bottom status lines
  display.setTextSize(1);
  display.setCursor(4, 42);
  display.print(F("Addr:0x"));
  display.print(detectedAddr, HEX);

  display.setCursor(4, 54);
  display.print(F("Up:"));
  display.print(secs);
  display.print(F("s"));

  display.display();
}

void applyText(String txt) {
  txt.trim();
  if (txt.length() == 0) return;
  currentText = txt;
  drawTestScreen(millis() / 1000);
  Serial.print(F("[SSD1306] Displayed text: \""));
  Serial.print(currentText);
  Serial.print(F("\"  (oled="));
  Serial.print(oledOk ? F("OK") : F("FAIL/NOT_FOUND"));
  Serial.println(')');
  Serial.flush();
}

void setup() {
  Serial.begin(115200);
  delay(1200);
  Serial.println();
  Serial.println(F("=== SSD1306 OLED TEST ==="));
  Serial.println(F("Type any text in Serial Monitor to display it on the OLED."));
  Serial.flush();

  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setTimeOut(100);
  delay(100);

  detectedAddr = findOledAddress();
  if (detectedAddr == 0) {
    Serial.println(F("OLED NOT FOUND at 0x3C or 0x3D! Check SDA=21, SCL=22, VCC/GND order."));
    Serial.flush();
    return;
  }

  Serial.print(F("I2C OLED detected at 0x"));
  Serial.println(detectedAddr, HEX);

  oledOk = display.begin(SSD1306_SWITCHCAPVCC, detectedAddr);
  if (!oledOk) {
    Serial.println(F("SSD1306 init FAILED"));
    Serial.flush();
    return;
  }

  display.clearDisplay();  // kill power-on garbage
  display.display();
  delay(100);
  drawTestScreen(0);
  Serial.print(F("SSD1306 init OK -> showing: \""));
  Serial.print(currentText);
  Serial.println('"');
  Serial.flush();
}

void loop() {
  // Read text typed in Serial Monitor (works with Enter OR "No line ending")
  while (Serial.available()) {
    char c = (char)Serial.read();
    lastCharMs = millis();
    if (c == '\n' || c == '\r') {
      if (serialBuf.length() > 0) {
        applyText(serialBuf);
        serialBuf = "";
      }
    } else if (serialBuf.length() < 40) {
      serialBuf += c;
    }
  }
  if (serialBuf.length() > 0 && millis() - lastCharMs > 120) {
    applyText(serialBuf);
    serialBuf = "";
  }

  // Heartbeat every 2 s with full status + current displayed text
  static uint32_t last = 0;
  if (millis() - last >= 2000) {
    last = millis();
    uint32_t secs = millis() / 1000;
    if (oledOk) {
      drawTestScreen(secs);
      Serial.print(F("[SSD1306] oled=OK addr=0x"));
      Serial.print(detectedAddr, HEX);
      Serial.print(F(" text=\""));
      Serial.print(currentText);
      Serial.print(F("\" t="));
      Serial.print(secs);
      Serial.println('s');
    } else {
      Serial.print(F("[SSD1306] oled=NOT_FOUND (check SDA=21 SCL=22 VCC/GND) t="));
      Serial.print(secs);
      Serial.println('s');
    }
    Serial.flush();
  }
}
