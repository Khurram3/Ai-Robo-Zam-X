/*
 * Phase 3 OLED persistent text test.
 * Screen: continuous "OLED OK" / "PHASE 3" at 128x64, size 2.
 * Serial: heartbeat every 2 s.
 */
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== OLED PERSISTENT ==="));
  Serial.flush();

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("OLED init FAILED"));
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
  Serial.println(F("OLED init OK"));
  Serial.flush();
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 2000) {
    last = millis();
    display.display();
    Serial.println(F("[OLED] alive"));
    Serial.flush();
  }
}