/*
 * SH1106 OLED I2C standalone test (128x64).
 * Wiring:
 *   VCC -> 3.3V or 5V (CHECK SH1106 silkscreen: VCC/GND order is often swapped vs SSD1306!)
 *   GND -> GND
 *   SDA -> GPIO21
 *   SCL -> GPIO22
 *
 * Expected:
 *   - 1 px border around all 4 edges (confirms no 2-px SH1106 column shift)
 *   - "SH1106 OK", detected I2C address (0x3C or 0x3D), and live uptime counter
 *   - Serial Monitor (115200 baud) prints I2C address and 1 s heartbeat
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define OLED_SDA 21
#define OLED_SCL 22
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
uint8_t detectedAddr = 0;
bool oledOk = false;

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
  display.clearDisplay();
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SH110X_WHITE);

  display.setTextColor(SH110X_WHITE);
  display.setTextSize(2);
  display.setCursor(10, 8);
  display.print(F("SH1106 OK"));

  display.setTextSize(1);
  display.setCursor(10, 32);
  display.print(F("I2C Addr: 0x"));
  display.print(detectedAddr, HEX);

  display.setCursor(10, 46);
  display.print(F("Uptime: "));
  display.print(secs);
  display.print(F(" s"));

  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println(F("=== SH1106 OLED TEST ==="));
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

  oledOk = display.begin(detectedAddr, true);
  if (!oledOk) {
    Serial.println(F("SH1106 init FAILED"));
    Serial.flush();
    return;
  }

  display.setContrast(255);
  drawTestScreen(0);
  Serial.println(F("SH1106 init OK — border + text should be visible."));
  Serial.flush();
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 1000) {
    last = millis();
    uint32_t secs = millis() / 1000;
    if (oledOk) {
      drawTestScreen(secs);
    }
    Serial.print(F("[SH1106] alive t="));
    Serial.print(secs);
    Serial.println(F("s"));
    Serial.flush();
  }
}
