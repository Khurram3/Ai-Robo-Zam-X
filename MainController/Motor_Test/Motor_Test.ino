/*
 * Phase 5 L298N motor test — wheels OFF ground.
 * Left:  IN1 GPIO16, IN2 GPIO17, ENA GPIO18 (PWM)
 * Right: IN3 GPIO19, IN4 GPIO23, ENB GPIO5  (PWM)
 * L298N Vs -> switch OUT (VBAT). GND common. 5V + ENA/ENB jumpers removed.
 *
 * Sequence per motor: forward 1 s -> reverse 1 s -> stop 1 s.
 * Serial heartbeat proves sketch live.
 */
#define IN1 16
#define IN2 17
#define ENA 18
#define IN3 19
#define IN4 23
#define ENB 5

#define PWM_FREQ 1000
#define PWM_RES 8
#define PWM_DUTY 128   // 50%

void stopLeft() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  ledcWrite(ENA, 0);
}
void stopRight() {
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  ledcWrite(ENB, 0);
}
void leftForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  ledcWrite(ENA, PWM_DUTY);
}
void leftReverse() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  ledcWrite(ENA, PWM_DUTY);
}
void rightForward() {
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  ledcWrite(ENB, PWM_DUTY);
}
void rightReverse() {
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  ledcWrite(ENB, PWM_DUTY);
}

void setup() {
  Serial.begin(115200);
  delay(400);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  if (!ledcAttach(ENA, PWM_FREQ, PWM_RES)) Serial.println(F("ENA attach FAIL"));
  if (!ledcAttach(ENB, PWM_FREQ, PWM_RES)) Serial.println(F("ENB attach FAIL"));

  stopLeft();
  stopRight();
  Serial.println(F("=== MOTOR TEST ==="));
  Serial.println(F("LEFT: fwd 1s / rev 1s / stop 1s"));
  Serial.flush();
}

void loop() {
  Serial.println(F("LEFT forward"));
  Serial.flush();
  leftForward(); delay(1000);

  Serial.println(F("LEFT reverse"));
  Serial.flush();
  leftReverse(); delay(1000);

  Serial.println(F("STOP"));
  Serial.flush();
  stopLeft(); delay(1000);

  Serial.println(F("RIGHT forward"));
  Serial.flush();
  rightForward(); delay(1000);

  Serial.println(F("RIGHT reverse"));
  Serial.flush();
  rightReverse(); delay(1000);

  Serial.println(F("STOP"));
  Serial.flush();
  stopRight(); delay(1000);
}