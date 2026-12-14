/*
 * HC-SR04 Ultrasonic + SH1106 OLED Combined Test
 *
 * Wiring:
 *   HC-SR04 VCC  -> 5V rail
 *   HC-SR04 GND  -> common GND
 *   HC-SR04 TRIG -> GPIO13 (direct)
 *   HC-SR04 ECHO -> 2.2k -> GPIO35, and GPIO35 -> 3.3k -> GND (mandatory divider!)
 *
 *   SH1106 VCC   -> 3.3V or 5V (CHECK silkscreen: VCC/GND often swapped vs SSD1306)
 *   SH1106 GND   -> common GND
 *   SH1106 SDA   -> GPIO21
 *   SH1106 SCL   -> GPIO22
 *
 * Works with or without the SH1106 OLED attached:
 *   - Serial Monitor (115200): prints median cm, raw us, and Robot_Final zone (STOP/SLOW/CLEAR)
 *   - SH1106 OLED (128x64): shows large live distance, zone status, raw us, and 0..100 cm bar
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define TRIG_PIN 13
#define ECHO_PIN 35

#define OLED_SDA 21
#define OLED_SCL 22
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

// Same obstacle thresholds used by Robot_Final.ino
#define STOP_CM 22.0f
#define SLOW_CM 40.0f

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool oledOk = false;
uint8_t oledAddr = 0;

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

uint32_t readOnceUs() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  return pulseIn(ECHO_PIN, HIGH, 25000);  // 25 ms ~= 428 cm max
}

// 5-sample median filter (matches Robot_Final.ino)
float readMedianCm(uint32_t &medianUsOut, int &validSamplesOut) {
  uint32_t vals[5];
  int n = 0;

  for (int i = 0; i < 5; i++) {
    uint32_t us = readOnceUs();
    float cm = us * 0.0343f / 2.0f;
    if (us > 0 && cm > 2.0f && cm < 400.0f) {
      vals[n++] = us;
    }
    if (i < 4) delay(25);
  }

  validSamplesOut = n;
  if (n == 0) {
    medianUsOut = 0;
    return -1.0f;
  }

  // Insertion sort
  for (int i = 1; i < n; i++) {
    uint32_t key = vals[i];
    int j = i - 1;
    while (j >= 0 && vals[j] > key) {
      vals[j + 1] = vals[j];
      j--;
    }
    vals[j + 1] = key;
  }

  medianUsOut = vals[n / 2];
  return medianUsOut * 0.0343f / 2.0f;
}

const char *zoneLabel(float cm) {
  if (cm < 0) return "OPEN / NO ECHO";
  if (cm < STOP_CM) return "STOP (<22cm)";
  if (cm < SLOW_CM) return "SLOW (<40cm)";
  return "CLEAR";
}

void drawDisplay(float cm, uint32_t us, int validN) {
  if (!oledOk) return;

  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  // Header
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("HC-SR04 + SH1106"));
  display.drawFastHLine(0, 10, SCREEN_WIDTH, SH110X_WHITE);

  // Big distance readout
  display.setTextSize(2);
  display.setCursor(0, 15);
  if (cm < 0) {
    display.print(F("OPEN / ---"));
  } else {
    display.print(cm, 1);
    display.print(F(" cm"));
  }

  // Zone + raw pulse info
  display.setTextSize(1);
  display.setCursor(0, 35);
  display.print(zoneLabel(cm));

  display.setCursor(0, 45);
  display.print(F("us:"));
  display.print(us);
  display.print(F("  ok:"));
  display.print(validN);
  display.print(F("/5"));

  // Distance bar (0..100 cm)
  display.drawRect(0, 55, SCREEN_WIDTH, 9, SH110X_WHITE);
  if (cm > 0) {
    int clamped = constrain((int)cm, 0, 100);
    int barW = map(clamped, 0, 100, 0, SCREEN_WIDTH - 4);
    if (barW > 0) {
      display.fillRect(2, 57, barW, 5, SH110X_WHITE);
    }
  }

  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println(F("=== ULTRASONIC + SH1106 TEST ==="));
  Serial.println(F("Pins: TRIG=13 ECHO=35(divider) SDA=21 SCL=22"));

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setTimeOut(100);
  delay(100);

  oledAddr = findOledAddress();
  if (oledAddr != 0) {
    oledOk = display.begin(oledAddr, true);
    if (oledOk) {
      display.setContrast(255);
      Serial.print(F("SH1106 OLED OK at 0x"));
      Serial.println(oledAddr, HEX);
    } else {
      Serial.println(F("SH1106 init FAILED (continuing Serial-only)"));
    }
  } else {
    Serial.println(F("No OLED found at 0x3C/0x3D (continuing Serial-only)"));
  }
  Serial.flush();
}

void loop() {
  uint32_t us = 0;
  int validN = 0;
  float cm = readMedianCm(us, validN);

  if (cm < 0) {
    Serial.println(F("dist=OPEN/no_echo  us=0  valid=0/5"));
  } else {
    Serial.print(F("dist="));
    Serial.print(cm, 1);
    Serial.print(F(" cm  us="));
    Serial.print(us);
    Serial.print(F("  valid="));
    Serial.print(validN);
    Serial.print(F("/5  zone="));
    Serial.println(zoneLabel(cm));
  }
  Serial.flush();

  drawDisplay(cm, us, validN);
  delay(250);
}
