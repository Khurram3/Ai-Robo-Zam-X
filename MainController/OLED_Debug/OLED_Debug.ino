/*
 * Phase 3 OLED debug: inverted + size 1 + markers.
 * Screen: 4 solid bars top-to-bottom then text inverted.
 */
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== OLED DEBUG ==="));
  Serial.flush();
  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("init FAILED"));
    Serial.flush();
    return;
  }
  display.clearDisplay();
  display.fillRect(0, 0, 128, 8, SSD1306_WHITE);
  display.fillRect(0, 16, 128, 8, SSD1306_WHITE);
  display.fillRect(0, 32, 128, 8, SSD1306_WHITE);
  display.fillRect(0, 48, 128, 8, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
  display.setCursor(0, 8);
  display.println(F("OLED OK"));
  display.display();
  Serial.println(F("init OK"));
  Serial.flush();
}

void loop() {
  delay(1000);
}