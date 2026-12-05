/*
 * Phase 6 INMP441 microphone test (core 4.0.0 / ESP_I2S).
 * Wiring:
 *   VDD -> ESP32 3V3
 *   GND -> GND, L/R -> GND
 *   SCK -> GPIO26, WS -> GPIO25, SD -> GPIO34
 * Prints RMS every 500 ms. Clap -> RMS jumps.
 */
#include <Arduino.h>
#include <ESP_I2S.h>

#define I2S_WS  25
#define I2S_SCK 26
#define I2S_SD  34

#define SAMPLE_RATE 16000
#define SAMPLES 256

I2SClass mic;

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== MIC TEST ==="));
  Serial.flush();

  if (!mic.setPort(I2S_NUM_0)) {
    Serial.println(F("setPort FAIL"));
    Serial.flush();
    return;
  }
  mic.setPins(I2S_SCK, I2S_WS, -1, I2S_SD);
  if (!mic.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_32BIT,
                 I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    Serial.println(F("I2S begin FAIL"));
    Serial.flush();
    return;
  }
  Serial.println(F("I2S OK — clap near mic"));
  Serial.flush();
}

void loop() {
  int32_t buf[SAMPLES];
  size_t got = mic.readBytes((char *)buf, sizeof(buf));
  if (got >= sizeof(int32_t)) {
    size_t n = got / sizeof(int32_t);
    double sum = 0;
    for (size_t i = 0; i < n; i++) {
      int32_t v = buf[i] >> 8;   // 24-bit sample in 32-bit slot
      sum += (double)v * v;
    }
    Serial.print(F("RMS="));
    Serial.println((long)sqrt(sum / n));
  } else {
    Serial.println(F("no data"));
  }
  Serial.flush();
  delay(500);
}