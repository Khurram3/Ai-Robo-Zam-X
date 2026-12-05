/*
 * Phase 4 HC-SR04 debug: raw pulse width.
 * TRIG GPIO13, ECHO GPIO35 via 2.2k/3.3k divider.
 * Prints raw microseconds + distance.
 */
#define TRIG_PIN 13
#define ECHO_PIN 35

void setup() {
  Serial.begin(115200);
  delay(400);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  Serial.println(F("=== ULTRA RAW ==="));
  Serial.flush();
}

void loop() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  uint32_t us = pulseIn(ECHO_PIN, HIGH, 40000);
  Serial.print(F("us="));
  Serial.print(us);
  Serial.print(F(" cm="));
  Serial.println(us * 0.0343f / 2.0f, 1);
  Serial.flush();
  delay(700);
}