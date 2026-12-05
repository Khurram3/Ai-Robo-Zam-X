/*
 * OLED full-screen name display.
 * Shows "Khurram" by default, stays on screen.
 * Type a new name in Serial Monitor + Enter -> replaces it.
 * Wiring: SDA GPIO21, SCL GPIO22, VCC 5V, GND GND.
 */
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

String name = "Khurram";
String inputText = "";

void drawName(const String &text) {
  display.clearDisplay();

  // White background, black text (works if screen is physically inverted)
  display.fillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_BLACK);

  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(4, 4);
  display.print(F("NAME"));

  // Pick largest text size that fits width/height.
  int size = 4;
  int16_t x1 = 0, y1 = 0;
  uint16_t w = 0, h = 0;
  while (size > 1) {
    display.setTextSize(size);
    display.getTextBounds(text.c_str(), 0, 0, &x1, &y1, &w, &h);
    if (w <= 126 && h <= 40) break;
    size--;
  }

  int16_t cx = (SCREEN_WIDTH - (int16_t)w) / 2 - x1;
  int16_t cy = (SCREEN_HEIGHT - (int16_t)h) / 2 - y1;
  display.setCursor(cx, cy);
  display.print(text);

  display.setTextSize(3);
  display.setCursor(4, 54);
  display.print(F("OK"));
  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("OLED init FAILED"));
    Serial.flush();
    // keep trying, do not hang silently
  } else {
    Serial.println(F("OLED init OK"));
    drawName(name);
  }

  Serial.println();
  Serial.println(F("=== OLED NAME DISPLAY ==="));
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

  // Keep the image refreshed; SSD1306 does not fade, but this guards noise.
  static uint32_t last = 0;
  if (millis() - last >= 2000) {
    last = millis();
    display.display();
  }
}