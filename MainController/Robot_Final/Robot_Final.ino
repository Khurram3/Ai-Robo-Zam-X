/*
 * ============================================================
 *  AI ROBOT - FINAL INTEGRATION  (Phase 11d)
 * ============================================================
 *  Modules:
 *    OLED SSD1306      SDA21  SCL22
 *    HC-SR04           TRIG13 ECHO35 (via 2.2k/3.3k divider)
 *    Servo             GPIO2
 *    L298N left        IN1 16, IN2 17, ENA 18
 *    L298N right       IN3 19, IN4 23, ENB 5
 *    INMP441 mic       SCK26, WS25, SD34   (I2S1)
 *    MAX98357A amp     BCLK27, LRC32, DIN33 (I2S0)
 *    ESP32-CAM UART    RX14 <- CAM GPIO14, TX4 -> CAM GPIO13
 *    AI                9Router over Wi-Fi (secrets.h)
 *
 *  Serial commands (115200):
 *    a = auto drive ON/OFF
 *    s = stop now
 *    w = servo scan (nearest object)
 *    v = simulate voice trigger (AI test)
 *
 *  Behaviour:
 *    - Listens to mic. Loud voice -> stop -> ask AI with sensor context
 *      -> reply on serial + OLED + chirp on speaker.
 *    - Auto mode: drives forward, slows near objects, backs off + turns
 *      when closer than 22 cm.
 *
 *  WARNING: first runs must be supervised, wheels on ground,
 *  power switch within reach.
 * ============================================================
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP_I2S.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "secrets.h"

// ---------- pins ----------
#define OLED_SDA 21
#define OLED_SCL 22

#define TRIG_PIN 13
#define ECHO_PIN 35
#define SERVO_PIN 2

#define IN1 16
#define IN2 17
#define ENA 18
#define IN3 19
#define IN4 23
#define ENB 5

#define MIC_WS 25
#define MIC_SCK 26
#define MIC_SD 34
#define AMP_BCLK 27
#define AMP_LRC 32
#define AMP_DIN 33

// ---------- tuning ----------
#define SCREEN_W 128
#define SCREEN_H 64
#define OLED_ADDR 0x3C

#define RATE 16000
#define MIC_SAMPLES 256
#define RMS_TRIGGER 900000.0
#define VOICE_COOLDOWN_MS 5000

#define SPEED_FAST 150
#define SPEED_SLOW 95
#define STOP_CM 22.0
#define SLOW_CM 40.0

// ---------- globals ----------
I2SClass mic;
I2SClass amp;
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

bool autoMode = false;
bool faceSeen = false;
float lastCm = -1;
int lastAngle = 90;
String lastReply = "ready";
String lastCam = "";
uint32_t lastTrigger = 0;
uint32_t lastOled = 0;
uint32_t lastCamPoll = 0;

// ---------- motor helpers ----------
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

// ---------- sensor helpers ----------
void setAngle(int deg) {
  deg = constrain(deg, 0, 180);
  uint32_t duty = (uint32_t)map(deg, 0, 180, 3277, 6554);
  ledcWrite(SERVO_PIN, duty);
}

float readOnceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 25000);
  if (us == 0) return -1;
  return us * 0.0343f / 2.0f;
}

float readDistanceCm(int samples) {
  float v[5];
  int n = 0;
  if (samples > 5) samples = 5;
  for (int i = 0; i < samples; i++) {
    float cm = readOnceCm();
    if (cm > 2.0f && cm < 400.0f) v[n++] = cm;
    delay(30);
  }
  if (n == 0) return -1;
  for (int i = 1; i < n; i++) {
    float key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  return v[n / 2];
}

void servoScan() {
  Serial.println(F("[SCAN] sweeping"));
  Serial.flush();
  float best = 9999;
  int bestAngle = 90;
  for (int a = 60; a <= 120; a += 15) {
    setAngle(a);
    delay(220);
    float cm = readDistanceCm(3);
    Serial.print(F("[SCAN] angle=");
    Serial.print(a);
    Serial.print(F(" cm="));
    if (cm < 0) Serial.println(F("no_echo"));
    else Serial.println(cm, 1);
    Serial.flush();
    if (cm > 2 && cm < 400 && cm < best) { best = cm; bestAngle = a; }
  }
  setAngle(90);
  lastAngle = bestAngle;
  lastCm = best;
}

// ---------- display ----------
void showScreen(const String &l1, const String &l2, const String &l3, const String &l4) {
  display.clearDisplay();
  display.fillRect(0, 0, SCREEN_W, SCREEN_H, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(3, 3);   display.print(l1);
  display.setCursor(3, 19);  display.print(l2);
  display.setCursor(3, 35);  display.print(l3);
  display.setCursor(3, 51);  display.print(l4);
  display.display();
}

void updateOled() {
  String l1 = String("AI ROBOT  ") + (autoMode ? "AUTO" : "IDLE");
  String l2 = String("IP ") + WiFi.localIP().toString();
  String l3 = String("Dist ");
  if (lastCm < 0) l3 += "none";
  else { l3 += String(lastCm, 1); l3 += "cm"; }
  l3 += String("  Cam ") + (faceSeen ? "face" : "-");
  String l4 = lastReply.substring(0, 21);
  showScreen(l1, l2, l3, l4);
}

// ---------- audio ----------
void beep(float hz, int ms) {
  int total = RATE * ms / 1000;
  float step = 2.0f * PI * hz / RATE;
  for (int i = 0; i < total; i++) {
    int16_t s = (int16_t)(8000 * sinf(i * step));
    amp.write((uint8_t *)&s, 2);
    amp.write((uint8_t *)&s, 2);
  }
}

void chirp() {
  beep(880, 80);
  beep(1175, 80);
}

void alertTone() {
  beep(400, 150);
  beep(400, 150);
}

double readRms() {
  int32_t buf[MIC_SAMPLES];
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

String extractContent(const String &body) {
  int k = body.indexOf("\"content\"");
  if (k < 0) return "";
  int colon = body.indexOf(':', k);
  int q = body.indexOf('"', colon);
  if (q < 0) return "";
  String out;
  for (int i = q + 1; i < (int)body.length(); i++) {
    char c = body[i];
    if (c == '\\' && i + 1 < (int)body.length()) {
      char n = body[++i];
      if (n == 'n') out += ' ';
      else if (n == '"') out += '"';
      else if (n == '\\') out += '\\';
      else out += n;
    } else if (c == '"') {
      break;
    } else {
      out += c;
    }
  }
  return out;
}

String askAI(const String &prompt) {
  String url = String(AI_BASE_URL) + "/chat/completions";
  String safe = prompt;
  safe.replace("\"", "'");

  String payload = String("{\"model\":\"") + AI_MODEL +
                   "\",\"messages\":[{\"role\":\"user\",\"content\":\"" + safe +
                   "\"}],\"max_tokens\":1200}";

  for (int attempt = 1; attempt <= 3; attempt++) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println(F("[NET] WiFi lost, reconnecting..."));
      WiFi.reconnect();
      uint32_t t0 = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t0 < 8000) delay(200);
      if (WiFi.status() != WL_CONNECTED) continue;
    }

    HTTPClient http;
    WiFiClient client;
    if (!http.begin(client, url)) return "http.begin FAIL";

    http.setReuse(false);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", String("Bearer ") + AI_API_KEY);
    http.setTimeout(20000);
    http.setConnectTimeout(8000);

    int code = http.POST(payload);
    String body = http.getString();
    http.end();
    client.stop();

    if (code == 200) {
      String reply = extractContent(body);
      if (reply.length() > 0) return reply;
      Serial.print(F("[NET] try "));
      Serial.print(attempt);
      Serial.println(F(" empty content, retry"));
      Serial.flush();
      delay(400);
      continue;
    }

    Serial.print(F("[NET] try "));
    Serial.print(attempt);
    Serial.print(F(" code="));
    Serial.print(code);
    Serial.print(' ');
    Serial.println(http.errorToString(code));
    Serial.flush();
    delay(400);
  }
  return "AI offline";
}

void handleVoice() {
  lastTrigger = millis();
  stopMotors();
  Serial.println(F("[USER] voice detected"));
  Serial.flush();

  String ctx = String("Robot state: nearest object ");
  if (lastCm < 0) ctx += "not detected";
  else ctx += String(lastCm, 0) + " cm";
  ctx += ", camera sees ";
  ctx += faceSeen ? "a face" : "no face";
  ctx += ". You are a small friendly Arduino robot. The user just spoke, "
         "but you cannot understand words yet. Reply with ONE short "
         "friendly sentence, max 12 words.";

  showScreen("AI ROBOT  LISTEN", String("IP ") + WiFi.localIP().toString(), "thinking...", lastReply.substring(0, 21));
  String reply = askAI(ctx);
  lastReply = reply;

  Serial.print(F("[AI] "));
  Serial.println(reply);
  Serial.flush();

  updateOled();
  chirp();
}

// ---------- CAM ----------
void pollCam() {
  while (Serial1.available()) {
    String line = Serial1.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;
    if (line.startsWith("{")) {
      lastCam = line;
      faceSeen = line.indexOf("\"face\":true") >= 0;
      Serial.print(F("[CAM] "));
      Serial.println(line);
      Serial.flush();
    }
  }
}

// ---------- auto drive step ----------
void autoDriveStep() {
  if (!autoMode) return;

  float cm = readDistanceCm(3);
  lastCm = cm;

  if (cm > 2 && cm < STOP_CM) {
    Serial.print(F("[DRIVE] obstacle "));
    Serial.println(cm, 1);
    Serial.flush();
    stopMotors();
    alertTone();
    setLeft(-1, SPEED_SLOW);
    setRight(-1, SPEED_SLOW);
    delay(450);
    stopMotors();
    setLeft(-1, SPEED_SLOW);
    setRight(1, SPEED_SLOW);
    delay(400);
    stopMotors();
  } else if (cm > 2 && cm < SLOW_CM) {
    setLeft(1, SPEED_SLOW);
    setRight(1, SPEED_SLOW);
  } else {
    setLeft(1, SPEED_FAST);
    setRight(1, SPEED_FAST);
  }
}

// ---------- setup ----------
void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== AI ROBOT FINAL 11d ==="));
  Serial.flush();

  // motors first, safe state
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  ledcAttach(ENA, 1000, 8);
  ledcAttach(ENB, 1000, 8);
  stopMotors();

  // servo + ultrasonic
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  ledcAttach(SERVO_PIN, 50, 16);
  setAngle(90);

  // OLED
  Wire.begin(OLED_SDA, OLED_SCL);
  bool oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (oledOk) showScreen("AI ROBOT", "booting...", "", "");
  else Serial.println(F("OLED init FAILED"));

  // CAM UART (RX14, TX4)
  Serial1.begin(115200, SERIAL_8N1, 14, 4);

  // mic I2S1
  mic.setPort(I2S_NUM_1);
  mic.setPins(MIC_SCK, MIC_WS, -1, MIC_SD);
  bool micOk = mic.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_32BIT,
                         I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT);

  // amp I2S0
  amp.setPort(I2S_NUM_0);
  amp.setPins(AMP_BCLK, AMP_LRC, AMP_DIN, -1);
  bool ampOk = amp.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_16BIT,
                         I2S_SLOT_MODE_STEREO);

  Serial.print(F("mic="));
  Serial.print(micOk ? F("OK") : F("FAIL"));
  Serial.print(F(" amp="));
  Serial.println(ampOk ? F("OK") : F("FAIL"));
  Serial.flush();

  // Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
  Serial.print(F("WiFi IP="));
  Serial.println(WiFi.localIP());
  Serial.flush();

  // baseline distance
  lastCm = readDistanceCm(5);

  chirp();
  updateOled();

  Serial.println(F("commands: a=auto  s=stop  w=scan  v=voice-test"));
  Serial.println(F("auto drive OFF by default"));
  Serial.flush();
}

// ---------- loop ----------
void loop() {
  pollCam();

  // serial commands
  if (Serial.available()) {
    char c = (char)Serial.read();
    if (c == 'a' || c == 'A') {
      autoMode = !autoMode;
      stopMotors();
      Serial.print(F("[MODE] auto "));
      Serial.println(autoMode ? F("ON") : F("OFF"));
      Serial.flush();
      updateOled();
    } else if (c == 's' || c == 'S') {
      autoMode = false;
      stopMotors();
      Serial.println(F("[MODE] STOP"));
      Serial.flush();
      updateOled();
    } else if (c == 'w' || c == 'W') {
      servoScan();
      updateOled();
    } else if (c == 'v' || c == 'V') {
      Serial.println(F("[TEST] simulated voice"));
      handleVoice();
    }
  }

  // voice trigger
  double rms = readRms();
  if (rms > RMS_TRIGGER && millis() - lastTrigger > VOICE_COOLDOWN_MS) {
    Serial.print(F("RMS="));
    Serial.println((long)rms);
    handleVoice();
  }

  // auto drive step (every 300 ms)
  static uint32_t lastDrive = 0;
  if (millis() - lastDrive > 300) {
    lastDrive = millis();
    autoDriveStep();
  }

  // periodic distance + OLED
  if (millis() - lastOled > 1500) {
    lastOled = millis();
    if (!autoMode) {
      float cm = readDistanceCm(3);
      lastCm = cm;
    }
    updateOled();
  }

  delay(10);
}