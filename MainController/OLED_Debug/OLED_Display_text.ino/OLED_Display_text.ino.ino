/*
 * SH1106 OLED full-screen name display (128x64).
 * Shows "Khurram" by default, stays on screen.
 * Type a new name in Serial Monitor + Enter -> replaces it.
 * Wiring: SDA GPIO21, SCL GPIO22, VCC 3.3V/5V (check silkscreen order!), GND GND.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool oledOk = false;

String name = "Khurram";
String inputText = "";

void drawName(const String &text) {
  if (!oledOk) return;

  display.clearDisplay();
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SH110X_WHITE);
  display.setTextColor(SH110X_WHITE);

  display.setTextSize(1);
  display.setCursor(4, 4);
  display.print(F("NAME"));

  // Pick largest text size that fits width/height.
  int size = 3;
  int16_t x1 = 0, y1 = 0;
  uint16_t w = 0, h = 0;
  while (size > 1) {
    display.setTextSize(size);
    display.getTextBounds(text.c_str(), 0, 0, &x1, &y1, &w, &h);
    if (w <= 120 && h <= 36) break;
    size--;
  }

  int16_t cx = (SCREEN_WIDTH - (int16_t)w) / 2 - x1;
  int16_t cy = (SCREEN_HEIGHT - (int16_t)h) / 2 - y1;
  display.setCursor(cx, cy);
  display.print(text);

  display.setTextSize(1);
  display.setCursor(4, 52);
  display.print(F("SH1106 OK"));
  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  Wire.begin(21, 22);
  oledOk = display.begin(OLED_ADDR, true);
  if (!oledOk) {
    Serial.println(F("SH1106 OLED init FAILED"));
  } else {
    display.setContrast(255);
    Serial.println(F("SH1106 OLED init OK"));
    drawName(name);
  }

  Serial.println();
  Serial.println(F("=== SH1106 OLED NAME DISPLAY ==="));
  Serial.print(F("Currently displaying: "));
  Serial.println(name);
  Serial.println(F("Type a name + Enter to change."));
  Serial.flush();
}

void loop() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      inputText.trim();
      if (inputText.length() > 0) {
        name = inputText;
        drawName(name);
        Serial.print(F("Displayed: "));
        Serial.println(name);
        Serial.flush();
      }
      inputText = "";
    } else {
      inputText += c;
    }
  }

  static uint32_t last = 0;
  if (millis() - last >= 2000) {
    last = millis();
    if (oledOk) display.display();
  }
}
