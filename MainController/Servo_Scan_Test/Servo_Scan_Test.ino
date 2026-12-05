/*
 * Servo scanner head test.
 * Wiring:
 *   Servo signal -> GPIO2
 *   Servo VCC    -> 5V rail (buck), NOT ESP32 3V3
 *   Servo GND    -> common GND
 *   HC-SR04 TRIG -> GPIO13
 *   HC-SR04 ECHO -> 2.2k -> GPIO35, GPIO35 -> 3.3k -> GND
 *
 * Add 470uF cap across servo VCC/GND to reduce brownout/glitches.
 */
#include <Arduino.h>

#define SERVO_PIN 2
#define TRIG_PIN  13
#define ECHO_PIN  35

static void setAngle(int deg) {
  deg = constrain(deg, 0, 180);
  // 50 Hz, 16-bit: 1 ms pulse = 3277, 2 ms = 6554
  uint32_t duty = (uint32_t)map(deg, 0, 180, 3277, 6554);
  ledcWrite(SERVO_PIN, duty);
}

static float getDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long us = pulseIn(ECHO_PIN, HIGH, 30000);
  if (us == 0) return -1.0f;
  return us * 0.0343f / 2.0f;
}

void setup() {
  Serial.begin(115200);
  delay(400);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  if (!ledcAttach(SERVO_PIN, 50, 16)) {
    Serial.println(F("servo attach FAIL"));
    Serial.flush();
    return;
  }

  setAngle(90);
  delay(600);
  Serial.println(F("ESP32 RADAR SCANNER STARTED"));
  Serial.println(F("Angle,Distance_cm"));
  Serial.flush();
}

static void scanRadar() {
  for (int angle = 0; angle <= 180; angle += 10) {
    setAngle(angle);
    delay(200);  // settle servo before reading

    float cm = getDistanceCm();
    Serial.print(angle);
    Serial.print(',');
    if (cm < 0) Serial.println(F("no_echo"));
    else Serial.println(cm, 1);
    Serial.flush();
  }

  for (int angle = 180; angle >= 0; angle -= 10) {
    setAngle(angle);
    delay(200);

    float cm = getDistanceCm();
    Serial.print(angle);
    Serial.print(',');
    if (cm < 0) Serial.println(F("no_echo"));
    else Serial.println(cm, 1);
    Serial.flush();
  }
}

void loop() {
  scanRadar();
}