/*
 * Phase 7 MAX98357A tone test — I2S0, stereo.
 * BCLK GPIO27, LRC GPIO32, DIN GPIO33.
 * SD pin MUST be HIGH (wire SD -> VIN).
 */
#include <Arduino.h>
#include <ESP_I2S.h>

#define AMP_BCLK 27
#define AMP_LRC  32
#define AMP_DIN  33
#define SAMPLE_RATE 16000

I2SClass amp;

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== AMP TEST v3 I2S0 ==="));
  Serial.flush();

  amp.setPort(I2S_NUM_0);
  amp.setPins(AMP_BCLK, AMP_LRC, AMP_DIN, -1);
  if (!amp.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT,
                 I2S_SLOT_MODE_STEREO)) {
    Serial.println(F("I2S begin FAIL"));
    Serial.flush();
    return;
  }
  Serial.println(F("I2S OK"));
  Serial.flush();
}

void loop() {
  const int16_t amplitude = 8000;
  const float step = 2.0f * PI * 440.0f / SAMPLE_RATE;
  for (int i = 0; i < SAMPLE_RATE * 2; i++) {
    int16_t s = (int16_t)(amplitude * sinf(i * step));
    amp.write((uint8_t *)&s, 2);
    amp.write((uint8_t *)&s, 2);
  }
  Serial.println(F("tone done"));
  Serial.flush();
  delay(1000);
}