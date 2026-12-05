/*
 * Phase 9c: mock voice pipeline (offline).
 * Mic I2S1: SCK26 WS25 SD34. Amp I2S0: BCLK27 LRC32 DIN33, SD->VIN.
 * Loud sound -> mock "user" text -> mock reply -> beep through amp.
 * No cloud call. Wi-Fi not required here.
 */
#include <Arduino.h>
#include <ESP_I2S.h>

#define MIC_WS 25
#define MIC_SCK 26
#define MIC_SD 34
#define AMP_BCLK 27
#define AMP_LRC 32
#define AMP_DIN 33
#define RATE 16000
#define SAMPLES 256

I2SClass mic;
I2SClass amp;

uint32_t lastTrigger = 0;

void beep(float hz, int ms) {
  int total = RATE * ms / 1000;
  float step = 2.0f * PI * hz / RATE;
  for (int i = 0; i < total; i++) {
    int16_t s = (int16_t)(8000 * sinf(i * step));
    amp.write((uint8_t *)&s, 2);
    amp.write((uint8_t *)&s, 2);
  }
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== VOICE MOCK ==="));
  Serial.flush();

  mic.setPort(I2S_NUM_1);
  mic.setPins(MIC_SCK, MIC_WS, -1, MIC_SD);
  bool mok = mic.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_32BIT,
                       I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT);

  amp.setPort(I2S_NUM_0);
  amp.setPins(AMP_BCLK, AMP_LRC, AMP_DIN, -1);
  bool aok = amp.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_16BIT,
                       I2S_SLOT_MODE_STEREO);

  Serial.print(F("mic="));
  Serial.print(mok ? F("OK") : F("FAIL"));
  Serial.print(F(" amp="));
  Serial.println(aok ? F("OK") : F("FAIL"));
  Serial.println(F("clap to trigger"));
  Serial.flush();
}

double readRms() {
  int32_t buf[SAMPLES];
  size_t got = mic.readBytes((char *)buf, sizeof(buf));
  if (got < sizeof(int32_t)) return 0;
  size_t n = got / sizeof(int32_t);
  double sum = 0;
  for (size_t i = 0; i < n; i++) {
    int32_t v = buf[i] >> 8;
    sum += (double)v * v;
  }
  return sqrt(sum / n);
}

void loop() {
  double rms = readRms();

  if (rms > 900000.0 && millis() - lastTrigger > 3000) {
    lastTrigger = millis();
    Serial.print(F("RMS="));
    Serial.println((long)rms);
    Serial.println(F("[USER] \"hello robot\""));
    Serial.flush();

    Serial.println(F("[MOCK-REPLY] {\"reply\":\"Hello, I am your robot\"}"));
    Serial.flush();

    beep(880, 150);
    beep(1320, 150);
    Serial.println(F("[AMP] reply beep done"));
    Serial.flush();
  } else {
    Serial.print(F("RMS="));
    Serial.println((long)rms);
    Serial.flush();
  }
  delay(300);
}