/*
 * Phase 3 OLED pixel test.
 * Serial: "OLED init OK" expected.
 * Screen: alternates FULL WHITE / FULL BLACK every 2 s.
 * If flashes -> pixels work; text drawing config was the problem.
 * If stays dark -> power/pin issue or wrong I2C address.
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
  Serial.println(F("=== OLED WHITE TEST ==="));
  Serial.flush();

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("OLED init FAILED"));
    Serial.flush();
    return;
  }
  Serial.println(F("OLED init OK"));
  Serial.flush();
}

void loop() {
  display.fillScreen(SSD1306_WHITE);
  display.display();
  Serial.println(F("WHITE"));
  Serial.flush();
  delay(2000);

  display.fillScreen(SSD1306_BLACK);
  display.display();
  Serial.println(F("BLACK"));
  Serial.flush();
  delay(2000);
}