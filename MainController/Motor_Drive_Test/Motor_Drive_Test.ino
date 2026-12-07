/*
 * Phase 11c - Drive test (WHEELS OFF GROUND).
 * L298N left: IN1 16, IN2 17, ENA 18 (PWM)
 * L298N right: IN3 19, IN4 23, ENB 5 (PWM)
 *
 * On boot runs one safe sequence: forward, stop, reverse, stop,
 * turn left, stop, turn right, stop. Then holds STOP.
 * Serial: 'g' = run sequence again, 's' = stop immediately.
 */
#include <Arduino.h>

#define IN1 16
#define IN2 17
#define ENA 18
#define IN3 19
#define IN4 23
#define ENB 5

#define PWM_FREQ 1000
#define PWM_BITS 8
#define SPEED 140

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  ledcWrite(ENA, 0);
  ledcWrite(ENB, 0);
}

void setLeft(int dir, int speed) {
  digitalWrite(IN1, dir > 0 ? HIGH : LOW);
  digitalWrite(IN2, dir > 0 ? LOW : HIGH);
  ledcWrite(ENA, speed);
}

void setRight(int dir, int speed) {
  digitalWrite(IN3, dir > 0 ? HIGH : LOW);
  digitalWrite(IN4, dir > 0 ? LOW : HIGH);
  ledcWrite(ENB, speed);
}

void step(const char *name, int leftDir, int rightDir, int ms) {
  Serial.print(F("[DRIVE] "));
  Serial.print(name);
  Serial.print(F(" L="));
  Serial.print(leftDir);
  Serial.print(F(" R="));
  Serial.println(rightDir);
  Serial.flush();

  setLeft(leftDir, SPEED);
  setRight(rightDir, SPEED);
  delay(ms);
  stopMotors();
  delay(600);
}

void runSequence() {
  Serial.println(F("[DRIVE] sequence start"));
  Serial.flush();
  step("forward", 1, 1, 1200);
  step("reverse", -1, -1, 1200);
  step("turn-left", -1, 1, 900);
  step("turn-right", 1, -1, 900);
  Serial.println(F("[DRIVE] sequence done, STOP"));
  Serial.flush();
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== DRIVE TEST 11c (wheels OFF ground) ==="));
  Serial.flush();

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  ledcAttach(ENA, PWM_FREQ, PWM_BITS);
  ledcAttach(ENB, PWM_FREQ, PWM_BITS);
  stopMotors();

  Serial.println(F("commands: g=run sequence, s=stop"));
  Serial.flush();
  delay(800);
  runSequence();
}

void loop() {
  if (Serial.available()) {
    char c = (char)Serial.read();
    if (c == 'g' || c == 'G') {
      runSequence();
    } else if (c == 's' || c == 'S') {
      stopMotors();
      Serial.println(F("[DRIVE] STOP"));
      Serial.flush();
    }
  }
  delay(20);
}
