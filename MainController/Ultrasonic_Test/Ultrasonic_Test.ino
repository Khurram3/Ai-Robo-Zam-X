/*
 * Phase 4 HC-SR04 robust: retry until valid echo, keep last good distance.
 */
#define TRIG_PIN 13
#define ECHO_PIN 35

uint32_t readUs() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(20);
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(100);          // let ECHO settle after TRIG edge
  return pulseIn(ECHO_PIN, HIGH, 40000);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  Serial.println(F("=== ULTRA ROBUST ==="));
  Serial.flush();
}

void loop() {
  uint32_t good = 0;
  for (int i = 0; i < 10; i++) {
    uint32_t us = readUs();
    if (us > 100) { good = us; break; }
    delay(100);
  }
  if (good) {
    Serial.print(F("cm="));
    Serial.println(good * 0.0343f / 2.0f, 1);
  } else {
    Serial.println(F("no echo"));
  }
  Serial.flush();
  delay(500);
}