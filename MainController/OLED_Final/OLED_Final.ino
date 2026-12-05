/*
 * Phase 3 OLED final test.
 * Tries 128x32 then 128x64 geometry; draws text large.
 * Screen should show "OLED OK" / "PHASE 3".
 */
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define OLED_RESET -1
#define OLED_ADDR 0x3C

void show(uint8_t h) {
  Adafruit_SSD1306 display(128, h, &Wire, OLED_RESET);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("init FAILED"));
    Serial.flush();
    return;
  }
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("OLED OK"));
  display.setCursor(0, 24);
  display.println(F("PHASE 3"));
  display.display();
  Serial.print(F("init OK height="));
  Serial.println(h);
  Serial.flush();
  delay(4000);
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== OLED FINAL TEST ==="));
  Serial.flush();
  Wire.begin(21, 22);
  show(32);
  show(64);
}

void loop() {
}