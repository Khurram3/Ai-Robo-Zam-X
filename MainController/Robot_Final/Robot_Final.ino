/*
 * ============================================================
 *  AI ROBOT - FINAL INTEGRATION  (Phase 12 - Auto Path + Voice)
 * ============================================================
 *  Modules (verified against Documentation/GPIO_Assignments.md):
 *    OLED                SDA21  SCL22  (0x3C, 128x64, raw I2C driver)
 *    HC-SR04           TRIG13 ECHO35 (via 2.2k/3.3k divider)
 *    Servo             GPIO2  (50 Hz PWM)
 *    L298N left        IN1 16, IN2 17, ENA 18
 *    L298N right       IN3 19, IN4 23, ENB 5
 *    INMP441 mic       SCK26, WS25, SD34   (I2S1)
 *    MAX98357A amp     BCLK27, LRC32, DIN33 (I2S0)
 *    ESP32-CAM UART    RX14 <- CAM GPIO14, TX4 -> CAM GPIO13
 *    AI + Web Voice    Wi-Fi + Built-in Web UI + 9Router (secrets.h)
 *
 *  How it works:
 *    1. Autonomous Path-Finding (Auto Mode):
 *       - Drives forward, slows down near obstacles (< 40 cm).
 *       - Stops before obstacles (< 22 cm), backs up slightly, scans
 *         LEFT and RIGHT with the servo + ultrasonic sensor, and turns
 *         toward the clearer open path automatically.
 *       - If BOTH sides are blocked (dead end), stops and ASKS you for
 *         a voice command ("Left or Right?"). If no answer arrives in
 *         8 seconds, it safely does a 180-degree U-turn on its own.
 *    2. Voice Commands + "Ask Me":
 *       - Clap/speak loudly near the robot's INMP441 mic (or tap Ask Me):
 *         robot stops, chimes, and asks "Which way? Left or Right?"
 *       - Open http://<ESP32-IP>/ on your phone or PC to hear the robot
 *         ask you and speak/send commands: left, right, forward, back,
 *         stop, auto, scan (or natural sentences handled by 9Router AI).
 *    3. Serial Monitor (115200 baud) accepts words OR single letters:
 *       a/auto, s/stop, l/left, r/right, f/forward, b/back, w/scan, v/ask
 *
 *  SAFETY: First run with wheels OFF ground to confirm motor & servo
 *  directions, then test on the floor with power switch within reach.
 * ============================================================
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <ESP_I2S.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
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

// Servo look angles (swap SERVO_LEFT and SERVO_RIGHT if your servo turns opposite)
#define SERVO_CENTER 90
#define SERVO_LEFT   150
#define SERVO_RIGHT  30

// Audio / mic tuning
#define RATE 16000
#define MIC_SAMPLES 256
#define RMS_TRIGGER 900000.0
#define RMS_TRIGGER_DRIVING 2000000.0  // higher while motors spin to ignore motor hum
#define VOICE_COOLDOWN_MS 5000
#define BEEP_MUTE_MS 600               // ignore mic briefly right after speaker beeps

// Drive & obstacle tuning
#define SPEED_FAST 150
#define SPEED_SLOW 100
#define SPEED_TURN 135
#define STOP_CM 22.0f
#define SLOW_CM 40.0f
#define CLEAR_CM 30.0f

#define TURN_MS 420
#define UTURN_MS 850
#define BACKUP_MS 320
#define STEP_FWD_MS 900
#define ASK_TIMEOUT_MS 8000

// ---------- hardware objects ----------
I2SClass mic;
I2SClass amp;
GFXcanvas1 canvas(SCREEN_W, SCREEN_H);
WebServer server(80);

// ---------- state ----------
bool autoMode = false;
bool oledOk = false;
bool micOk = false;
bool ampOk = false;
bool motorsRunning = false;

bool faceSeen = false;
bool awaitingCmd = false;
bool resumeAutoAfterAsk = false;

float lastCm = -1.0f;
int lastAngle = SERVO_CENTER;
String lastReply = "ready";
String lastPrompt = "";
String lastCam = "";
uint32_t promptSeq = 0;

uint32_t lastTrigger = 0;
uint32_t lastBeepMs = 0;
uint32_t lastOled = 0;
uint32_t lastDrive = 0;
uint32_t askStartMs = 0;

// Forward declarations
void updateOled();
void executeVoiceCommand(const String &rawText);

// ---------- JSON helper ----------
String jsonEscape(const String &s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"') out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n' || c == '\r') out += ' ';
    else out += c;
  }
  return out;
}

void setRobotMessage(const String &oledText, const String &spokenText) {
  lastReply = oledText;
  if (spokenText.length() > 0) {
    lastPrompt = spokenText;
    promptSeq++;
  }
}

// ---------- motor helpers ----------
void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  ledcWrite(ENA, 0);
  ledcWrite(ENB, 0);
  motorsRunning = false;
}

void setLeft(int dir, int speed) {
  if (speed <= 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    ledcWrite(ENA, 0);
    return;
  }
  digitalWrite(IN1, dir > 0 ? HIGH : LOW);
  digitalWrite(IN2, dir > 0 ? LOW : HIGH);
  ledcWrite(ENA, constrain(speed, 0, 255));
  motorsRunning = true;
}

void setRight(int dir, int speed) {
  if (speed <= 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    ledcWrite(ENB, 0);
    return;
  }
  digitalWrite(IN3, dir > 0 ? HIGH : LOW);
  digitalWrite(IN4, dir > 0 ? LOW : HIGH);
  ledcWrite(ENB, constrain(speed, 0, 255));
  motorsRunning = true;
}

void driveForward(int speed) {
  setLeft(1, speed);
  setRight(1, speed);
}

void driveReverse(int speed) {
  setLeft(-1, speed);
  setRight(-1, speed);
}

void turnLeft(int ms) {
  setLeft(-1, SPEED_TURN);
  setRight(1, SPEED_TURN);
  delay(ms);
  stopMotors();
}

void turnRight(int ms) {
  setLeft(1, SPEED_TURN);
  setRight(-1, SPEED_TURN);
  delay(ms);
  stopMotors();
}

void backUp(int ms) {
  driveReverse(SPEED_SLOW);
  delay(ms);
  stopMotors();
}

// ---------- audio ----------
void beep(float hz, int ms) {
  if (!ampOk) return;
  int total = RATE * ms / 1000;
  float step = 2.0f * PI * hz / RATE;
  for (int i = 0; i < total; i++) {
    int16_t s = (int16_t)(8000 * sinf(i * step));
    amp.write((uint8_t *)&s, 2);
    amp.write((uint8_t *)&s, 2);
  }
  lastBeepMs = millis();
}

void confirmTone() {
  beep(880, 75);
  beep(1175, 85);
}

void questionTone() {
  beep(523, 80);
  beep(659, 80);
  beep(880, 120);
}

void alertTone() {
  beep(400, 140);
  beep(350, 140);
}

double readRms() {
  if (!micOk) return 0;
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

// ---------- sensor helpers ----------
void setAngle(int deg) {
  deg = constrain(deg, 0, 180);
  // 50 Hz, 16-bit PWM: 1 ms pulse = 3277, 2 ms = 6554
  uint32_t duty = (uint32_t)map(deg, 0, 180, 3277, 6554);
  ledcWrite(SERVO_PIN, duty);
  lastAngle = deg;
}

float readOnceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 25000);
  if (us == 0) return -1.0f;
  return us * 0.0343f / 2.0f;
}

float readDistanceCm(int samples) {
  float v[5];
  int n = 0;
  if (samples > 5) samples = 5;
  if (samples < 1) samples = 1;
  for (int i = 0; i < samples; i++) {
    float cm = readOnceCm();
    if (cm > 2.0f && cm < 400.0f) v[n++] = cm;
    if (i + 1 < samples) delay(25);
  }
  if (n == 0) return -1.0f;
  for (int i = 1; i < n; i++) {
    float key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) {
      v[j + 1] = v[j];
      j--;
    }
    v[j + 1] = key;
  }
  return v[n / 2];
}

float scanAngleCm(int angle) {
  setAngle(angle);
  delay(280);
  return readDistanceCm(3);
}

void servoScan() {
  Serial.println(F("[SCAN] sweeping 30..150"));
  Serial.flush();

  float nearest = 9999.0f;
  float clearest = -1.0f;
  int clearestAngle = SERVO_CENTER;

  for (int a = 30; a <= 150; a += 30) {
    float cm = scanAngleCm(a);
    float eff = (cm < 0) ? 400.0f : cm;

    Serial.print(F("[SCAN] angle="));
    Serial.print(a);
    Serial.print(F(" cm="));
    if (cm < 0) Serial.println(F("open/no_echo"));
    else Serial.println(cm, 1);
    Serial.flush();

    if (cm > 2.0f && cm < nearest) nearest = cm;
    if (eff > clearest) {
      clearest = eff;
      clearestAngle = a;
    }
  }

  setAngle(SERVO_CENTER);
  delay(180);
  lastCm = (nearest < 9999.0f) ? nearest : -1.0f;

  String dirName = "FRONT";
  if (abs(clearestAngle - SERVO_CENTER) > 15) {
    dirName = (abs(clearestAngle - SERVO_LEFT) < abs(clearestAngle - SERVO_RIGHT)) ? "LEFT" : "RIGHT";
  }
  String msg = String("Open: ") + dirName;
  setRobotMessage(msg, String("Scan done. Clearest path is ") + dirName);
  Serial.print(F("[SCAN] clearest="));
  Serial.println(dirName);
  Serial.flush();
}

void moveForwardSafe(int durationMs) {
  uint32_t start = millis();
  while (millis() - start < (uint32_t)durationMs) {
    float cm = readDistanceCm(2);
    lastCm = cm;
    if (cm > 2.0f && cm < STOP_CM) {
      stopMotors();
      alertTone();
      setRobotMessage("Blocked! Stop", "Obstacle ahead! Stopping.");
      Serial.print(F("[SAFE] blocked at "));
      Serial.println(cm, 1);
      Serial.flush();
      updateOled();
      return;
    }
    driveForward(SPEED_SLOW);
    delay(80);
  }
  stopMotors();
}

// ---------- display: proven raw driver (see OLED_Raw_Text_Test) ----------
void oledCmd(uint8_t c) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x00);
  Wire.write(c);
  Wire.endTransmission();
}

void oledFlush() {
  uint8_t *buf = canvas.getBuffer();
  for (uint8_t p = 0; p < 8; p++) {
    oledCmd(0xB0 + p);
    oledCmd(0x00);
    oledCmd(0x10);
    Wire.beginTransmission(OLED_ADDR);
    Wire.write((uint8_t)0x40);
    for (int x = 0; x < SCREEN_W; x++) {
      uint8_t col = 0;
      for (uint8_t b = 0; b < 8; b++) {
        int y = p * 8 + b;
        if (buf[y * ((SCREEN_W + 7) / 8) + (x / 8)] & (0x80 >> (x & 7))) col |= (1 << b);
      }
      Wire.write(col);
    }
    Wire.endTransmission();
  }
}

void oledInit() {
  oledCmd(0xAE);
  oledCmd(0xD5); oledCmd(0x80);
  oledCmd(0xA8); oledCmd(0x3F);
  oledCmd(0xD3); oledCmd(0x00);
  oledCmd(0x40);
  oledCmd(0x8D); oledCmd(0x14);
  oledCmd(0x20); oledCmd(0x00);
  oledCmd(0xDA); oledCmd(0x12);
  oledCmd(0x81); oledCmd(0xFF);
  oledCmd(0xA4); oledCmd(0xA6);
  oledCmd(0xA1); oledCmd(0xC8);
  oledCmd(0xAF);
  canvas.fillScreen(0);
  oledFlush();
}

void showScreen(const String &l1, const String &l2, const String &l3, const String &l4) {
  if (!oledOk) return;
  canvas.fillScreen(0);
  canvas.setTextColor(1);
  canvas.setTextSize(1);
  canvas.setCursor(3, 3);   canvas.print(l1);
  canvas.setCursor(3, 19);  canvas.print(l2);
  canvas.setCursor(3, 35);  canvas.print(l3);
  canvas.setCursor(3, 51);  canvas.print(l4);
  oledFlush();
}

void updateOled() {
  String modeStr = awaitingCmd ? "ASK?" : (autoMode ? "AUTO" : "IDLE");
  String l1 = String("AI ROBOT  ") + modeStr;
  String l2 = String("IP ") + WiFi.localIP().toString();
  String l3 = String("Dist ");
  if (lastCm < 0) l3 += "open";
  else {
    l3 += String(lastCm, 1);
    l3 += "cm";
  }
  l3 += String(" Cam ") + (faceSeen ? "Y" : "-");
  String l4 = lastReply.substring(0, 21);
  showScreen(l1, l2, l3, l4);
}

// ---------- AI (9Router) ----------
// Split AI_BASE_URL into host/port so we can probe the port before POSTing.
void aiHostPort(String &host, uint16_t &port) {
  String u = String(AI_BASE_URL);
  u.replace("http://", "");
  u.replace("https://", "");
  int slash = u.indexOf('/');
  if (slash >= 0) u = u.substring(0, slash);
  port = 80;
  int colon = u.lastIndexOf(':');
  if (colon > 0) {
    port = (uint16_t)u.substring(colon + 1).toInt();
    u = u.substring(0, colon);
  }
  host = u;
}

void probeAI() {
  String host;
  uint16_t port;
  aiHostPort(host, port);
  WiFiClient c;
  bool ok = c.connect(host.c_str(), port, 4000);
  Serial.print(F("[NET] "));
  Serial.print(host);
  Serial.print(':');
  Serial.print(port);
  Serial.print(F(" TCP="));
  Serial.println(ok ? F("OPEN") : F("REFUSED (9Router not bound to LAN / firewall)"));
  Serial.flush();
  c.stop();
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

// One OpenAI-compatible POST. tls=true for Google (https).
// Returns reply text, or "" on failure.
String postChat(const char *label, const String &url, const String &key,
                const String &model, const String &prompt, bool tls) {
  String safe = prompt;
  safe.replace("\"", "'");
  safe.replace("\n", " ");

  String payload = String("{\"model\":\"") + model +
                   "\",\"messages\":[{\"role\":\"user\",\"content\":\"" + safe +
                   "\"}],\"max_tokens\":200}";

  for (int attempt = 1; attempt <= 2; attempt++) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println(F("[NET] WiFi lost, reconnecting..."));
      WiFi.reconnect();
      uint32_t t0 = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t0 < 5000) delay(200);
      if (WiFi.status() != WL_CONNECTED) continue;
    }

    HTTPClient http;
    WiFiClient plain;
    WiFiClientSecure secure;
    WiFiClient *client = &plain;
    if (tls) {
      secure.setInsecure();  // no cert pinning: robot only, no secrets in prompt
      client = &secure;
    }
    if (!http.begin(*client, url)) return "";

    http.setReuse(false);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", String("Bearer ") + key);
    http.setTimeout(tls ? 20000 : 12000);
    http.setConnectTimeout(tls ? 10000 : 5000);

    int code = http.POST(payload);
    String body = http.getString();
    http.end();
    plain.stop();
    if (tls) secure.stop();

    if (code == 200) {
      String reply = extractContent(body);
      if (reply.length() > 0) {
        Serial.print(F("[AI] via "));
        Serial.println(label);
        Serial.flush();
        return reply;
      }
    } else {
      Serial.print(F("[NET] "));
      Serial.print(label);
      Serial.print(F(" try "));
      Serial.print(attempt);
      Serial.print(F(" code="));
      Serial.print(code);
      Serial.print(F(" body="));
      Serial.println(body.substring(0, 120));
      Serial.flush();
    }
    delay(300);
  }
  return "";
}

String askAI(const String &prompt) {
  // 1. Primary: local 9Router gateway
  String reply = postChat("9Router", String(AI_BASE_URL) + "/chat/completions",
                          AI_API_KEY, AI_MODEL, prompt, false);
  if (reply.length() > 0) return reply;

#ifdef GOOGLE_API_KEY
  // 2. Fallback: Google Gemini direct (OpenAI-compatible endpoint)
  if (strlen(GOOGLE_API_KEY) > 0) {
    Serial.println(F("[AI] 9Router failed -> Google fallback"));
    Serial.flush();
    reply = postChat("Google", String(GOOGLE_BASE_URL) + "/chat/completions",
                     GOOGLE_API_KEY, GOOGLE_MODEL, prompt, true);
  }
#endif
  return reply;
}

// ---------- voice & ask-me flow ----------
void askUserForDirection(bool fromAuto, const String &reason) {
  stopMotors();
  awaitingCmd = true;
  resumeAutoAfterAsk = fromAuto;
  askStartMs = millis();

  String spoken = reason + " Should I go left, right, forward, back, or stop?";
  setRobotMessage("ASK: Left or Right?", spoken);

  Serial.print(F("[ASK] "));
  Serial.println(spoken);
  Serial.println(F("[ASK] Reply via Web Voice UI or Serial: left / right / forward / back / stop / auto"));
  Serial.flush();

  updateOled();
  questionTone();
}

void executeVoiceCommand(const String &rawText) {
  String cmd = rawText;
  cmd.trim();
  if (cmd.length() == 0) return;

  String low = cmd;
  low.toLowerCase();

  awaitingCmd = false;
  resumeAutoAfterAsk = false;

  Serial.print(F("[VOICE CMD] "));
  Serial.println(cmd);
  Serial.flush();

  // 1. Instant local voice commands (work even if 9Router is offline)
  if (low == "s" || low.indexOf("stop") >= 0 || low.indexOf("halt") >= 0 || low.indexOf("wait") >= 0) {
    autoMode = false;
    stopMotors();
    setRobotMessage("STOPPED", "Stopping now.");
    confirmTone();
    updateOled();
    return;
  }

  if (low == "a" || low == "auto" || low.indexOf("auto") >= 0 || low.indexOf("find") >= 0 ||
      low.indexOf("explore") >= 0 || low.indexOf("self") >= 0) {
    if (low.indexOf("off") >= 0 || low.indexOf("disable") >= 0) {
      autoMode = false;
    } else if (low == "a" || low == "auto") {
      autoMode = !autoMode;
    } else {
      autoMode = true;
    }
    stopMotors();
    if (autoMode) {
      setAngle(SERVO_CENTER);
      setRobotMessage("AUTO DRIVE ON", "Auto mode on. Finding my own way.");
    } else {
      setRobotMessage("AUTO DRIVE OFF", "Auto mode off.");
    }
    confirmTone();
    updateOled();
    return;
  }

  if (low == "l" || low.indexOf("left") >= 0) {
    autoMode = false;
    setRobotMessage("Turning LEFT", "Turning left.");
    updateOled();
    confirmTone();
    turnLeft(TURN_MS);
    setRobotMessage("Turned LEFT", "");
    updateOled();
    return;
  }

  if (low == "r" || low.indexOf("right") >= 0) {
    autoMode = false;
    setRobotMessage("Turning RIGHT", "Turning right.");
    updateOled();
    confirmTone();
    turnRight(TURN_MS);
    setRobotMessage("Turned RIGHT", "");
    updateOled();
    return;
  }

  if (low == "f" || low.indexOf("forward") >= 0 || low.indexOf("ahead") >= 0 ||
      low.indexOf("straight") >= 0 || low == "go") {
    autoMode = false;
    setAngle(SERVO_CENTER);
    setRobotMessage("Moving FORWARD", "Moving forward.");
    updateOled();
    confirmTone();
    moveForwardSafe(STEP_FWD_MS);
    updateOled();
    return;
  }

  if (low == "b" || low.indexOf("back") >= 0 || low.indexOf("reverse") >= 0) {
    autoMode = false;
    setRobotMessage("Moving BACK", "Moving back.");
    updateOled();
    confirmTone();
    backUp(600);
    setRobotMessage("Moved BACK", "");
    updateOled();
    return;
  }

  if (low == "w" || low.indexOf("scan") >= 0 || low.indexOf("radar") >= 0 || low.indexOf("look") >= 0) {
    autoMode = false;
    stopMotors();
    setRobotMessage("Scanning...", "");
    updateOled();
    servoScan();
    confirmTone();
    updateOled();
    return;
  }

  if (low == "m" || low.indexOf("mic") >= 0) {
    stopMotors();
    Serial.println(F("[MIC] sampling 2s (clap now)..."));
    Serial.flush();
    double peak = 0, sum = 0;
    int n = 0;
    uint32_t t0 = millis();
    while (millis() - t0 < 2000) {
      double r = readRms();
      if (r > peak) peak = r;
      sum += r;
      n++;
    }
    Serial.print(F("[MIC] avg="));
    Serial.print((long)(sum / (n ? n : 1)));
    Serial.print(F(" peak="));
    Serial.print((long)peak);
    Serial.print(F(" trigger="));
    Serial.println((long)RMS_TRIGGER);
    Serial.flush();
    setRobotMessage(String("Mic peak ") + String((long)peak), "");
    updateOled();
    return;
  }

  if (low == "v" || low == "ask" || low == "voice") {
    askUserForDirection(false, "I am listening.");
    return;
  }

  // 2. Natural-language AI fallback via 9Router
  stopMotors();
  showScreen("AI ROBOT  THINK", String("IP ") + WiFi.localIP().toString(), "asking AI...", cmd.substring(0, 21));

  String ctx = String("You are a friendly 2-wheel ESP32 robot car. Front distance: ");
  ctx += (lastCm < 0) ? "open" : (String(lastCm, 0) + " cm");
  ctx += ". User said: '";
  ctx += cmd;
  ctx += "'. Start your reply with ONE tag: [LEFT], [RIGHT], [FORWARD], [BACK], [STOP], [AUTO], or [NONE], "
         "then a short reply (max 10 words).";

  String reply = askAI(ctx);
  if (reply.length() == 0) {
    setRobotMessage("Say L/R/F/B/Stop", "I did not understand. Please say left, right, forward, back, stop, or auto.");
    questionTone();
    updateOled();
    return;
  }

  Serial.print(F("[AI] "));
  Serial.println(reply);
  Serial.flush();

  String clean = reply;
  if (reply.indexOf("[LEFT]") >= 0) {
    clean.replace("[LEFT]", "");
    clean.trim();
    autoMode = false;
    setRobotMessage(clean, clean);
    updateOled();
    confirmTone();
    turnLeft(TURN_MS);
  } else if (reply.indexOf("[RIGHT]") >= 0) {
    clean.replace("[RIGHT]", "");
    clean.trim();
    autoMode = false;
    setRobotMessage(clean, clean);
    updateOled();
    confirmTone();
    turnRight(TURN_MS);
  } else if (reply.indexOf("[FORWARD]") >= 0) {
    clean.replace("[FORWARD]", "");
    clean.trim();
    autoMode = false;
    setRobotMessage(clean, clean);
    updateOled();
    confirmTone();
    moveForwardSafe(STEP_FWD_MS);
  } else if (reply.indexOf("[BACK]") >= 0) {
    clean.replace("[BACK]", "");
    clean.trim();
    autoMode = false;
    setRobotMessage(clean, clean);
    updateOled();
    confirmTone();
    backUp(600);
  } else if (reply.indexOf("[AUTO]") >= 0) {
    clean.replace("[AUTO]", "");
    clean.trim();
    autoMode = true;
    setAngle(SERVO_CENTER);
    setRobotMessage(clean, clean);
    updateOled();
    confirmTone();
  } else if (reply.indexOf("[STOP]") >= 0) {
    clean.replace("[STOP]", "");
    clean.trim();
    autoMode = false;
    stopMotors();
    setRobotMessage(clean, clean);
    updateOled();
    confirmTone();
  } else {
    clean.replace("[NONE]", "");
    clean.trim();
    setRobotMessage(clean, clean);
    updateOled();
    confirmTone();
  }
}

// ---------- autonomous path-finding ----------
void findBestPathAndTurn() {
  stopMotors();
  alertTone();

  Serial.println(F("[AUTO] Obstacle! Backing up & scanning left/right..."));
  Serial.flush();
  setRobotMessage("Scanning path...", "");
  updateOled();

  backUp(BACKUP_MS);

  float leftCm = scanAngleCm(SERVO_LEFT);
  float rightCm = scanAngleCm(SERVO_RIGHT);
  setAngle(SERVO_CENTER);
  delay(150);

  // Since we just detected a close object, sensor is working; -1 during side scan means open (>4m)
  float leftEff = (leftCm < 0) ? 400.0f : leftCm;
  float rightEff = (rightCm < 0) ? 400.0f : rightCm;

  Serial.print(F("[PATH] Left="));
  if (leftCm < 0) Serial.print(F("open"));
  else Serial.print(leftCm, 1);
  Serial.print(F("  Right="));
  if (rightCm < 0) Serial.println(F("open"));
  else Serial.println(rightCm, 1);
  Serial.flush();

  if (leftEff < CLEAR_CM && rightEff < CLEAR_CM) {
    // Both sides blocked -> stop and ask the user for direction!
    askUserForDirection(true, "Blocked on both sides!");
    return;
  }

  if (leftEff >= rightEff) {
    Serial.println(F("[PATH] Clearer on LEFT -> turning left"));
    setRobotMessage("Path: LEFT", "Turning left to avoid obstacle.");
    updateOled();
    turnLeft(TURN_MS);
  } else {
    Serial.println(F("[PATH] Clearer on RIGHT -> turning right"));
    setRobotMessage("Path: RIGHT", "Turning right to avoid obstacle.");
    updateOled();
    turnRight(TURN_MS);
  }
}

void autoDriveStep() {
  if (!autoMode) return;

  // If robot asked the user when trapped, wait for voice answer up to ASK_TIMEOUT_MS
  if (awaitingCmd) {
    if (resumeAutoAfterAsk && millis() - askStartMs > ASK_TIMEOUT_MS) {
      Serial.println(F("[AUTO] No voice answer -> doing safe U-turn"));
      Serial.flush();
      awaitingCmd = false;
      resumeAutoAfterAsk = false;
      setRobotMessage("U-turn escape", "No reply, making a U-turn.");
      updateOled();
      backUp(BACKUP_MS);
      turnRight(UTURN_MS);
    }
    return;
  }

  float cm = readDistanceCm(3);
  lastCm = cm;

  if (cm > 2.0f && cm < STOP_CM) {
    Serial.print(F("[DRIVE] obstacle at "));
    Serial.print(cm, 1);
    Serial.println(F(" cm"));
    Serial.flush();
    findBestPathAndTurn();
  } else if (cm > 2.0f && cm < SLOW_CM) {
    driveForward(SPEED_SLOW);
  } else if (cm < 0) {
    // Open (>4m) OR glitch: cruise cautiously at slow speed for safety
    driveForward(SPEED_SLOW);
  } else {
    driveForward(SPEED_FAST);
  }
}

// ---------- CAM (non-blocking) ----------
void pollCam() {
  static String camBuf;
  while (Serial1.available()) {
    char c = (char)Serial1.read();
    if (c == '\n' || c == '\r') {
      camBuf.trim();
      if (camBuf.startsWith("{")) {
        lastCam = camBuf;
        faceSeen = camBuf.indexOf("\"face\":true") >= 0;
        Serial.print(F("[CAM] "));
        Serial.println(camBuf);
        Serial.flush();
      }
      camBuf = "";
    } else if (camBuf.length() < 160) {
      camBuf += c;
    }
  }
}

// ---------- Serial line reader (supports both 'a' and 'left') ----------
void pollSerial() {
  static String serBuf;
  static uint32_t lastCharMs = 0;

  while (Serial.available()) {
    char c = (char)Serial.read();
    lastCharMs = millis();
    if (c == '\n' || c == '\r') {
      if (serBuf.length() > 0) {
        executeVoiceCommand(serBuf);
        serBuf = "";
      }
    } else if (serBuf.length() < 96) {
      serBuf += c;
    }
  }

  // Also execute if Serial Monitor has "No line ending"
  if (serBuf.length() > 0 && millis() - lastCharMs > 70) {
    executeVoiceCommand(serBuf);
    serBuf = "";
  }
}

// ---------- Web Voice Controller UI ----------
const char WEB_UI[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>AI Robo Zam X - Voice & Auto Control</title>
<style>
  body{font-family:system-ui,sans-serif;background:#0f172a;color:#e2e8f0;margin:0;padding:16px;text-align:center}
  h2{margin:0 0 10px;color:#38bdf8}
  .card{background:#1e293b;border-radius:14px;padding:14px;margin:10px auto;max-width:420px;box-shadow:0 4px 12px rgba(0,0,0,.35)}
  .status{font-size:15px;line-height:1.6}
  .badge{display:inline-block;padding:3px 10px;border-radius:99px;font-weight:700;background:#334155}
  .ask{background:#f59e0b;color:#111}
  .auto{background:#10b981;color:#111}
  .grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-top:10px}
  button{padding:14px 10px;font-size:16px;font-weight:700;border:none;border-radius:12px;background:#3b82f6;color:#fff;cursor:pointer}
  button:active{transform:scale(.96)}
  .stop{background:#ef4444}
  .sec{background:#475569}
  .voice{background:#8b5cf6;width:100%;margin-top:8px}
  .row{display:flex;gap:8px;margin-top:10px}
  input{flex:1;padding:12px;border-radius:10px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:15px}
  .small{font-size:12px;color:#94a3b8;margin-top:6px}
</style>
</head>
<body>
  <h2>AI Robo Zam X</h2>

  <div class="card status">
    <div>Mode: <span id="mode" class="badge">...</span> &nbsp; Dist: <b id="dist">--</b></div>
    <div style="margin-top:6px">Robot: <b id="reply">ready</b></div>
    <label style="display:block;margin-top:8px;font-size:13px">
      <input type="checkbox" id="tts" checked style="width:auto"> Speak robot questions out loud
    </label>
  </div>

  <div class="card">
    <button class="voice" id="micBtn" onclick="startVoice()">Hold/Tap to Speak Command</button>
    <div class="row">
      <input id="cmdBox" placeholder="Tap mic on phone keyboard: left, right, auto..." onkeydown="if(event.key==='Enter')sendBox()">
      <button onclick="sendBox()">Send</button>
    </div>
    <div class="small">Say: <b>left</b>, <b>right</b>, <b>forward</b>, <b>back</b>, <b>stop</b>, <b>auto</b>, <b>scan</b></div>
  </div>

  <div class="card">
    <div class="grid">
      <div></div>
      <button onclick="send('forward')">Forward</button>
      <div></div>
      <button onclick="send('left')">Left</button>
      <button class="stop" onclick="send('stop')">STOP</button>
      <button onclick="send('right')">Right</button>
      <div></div>
      <button onclick="send('back')">Back</button>
      <div></div>
    </div>
    <div class="row">
      <button class="sec" style="flex:1" onclick="send('auto')">Auto Drive</button>
      <button class="sec" style="flex:1" onclick="send('scan')">Scan</button>
      <button class="sec" style="flex:1" onclick="send('ask')">Ask Me</button>
    </div>
  </div>

<script>
let lastSeq = 0;
function speak(txt){
  if(!document.getElementById('tts').checked || !txt || !('speechSynthesis' in window)) return;
  window.speechSynthesis.cancel();
  window.speechSynthesis.speak(new SpeechSynthesisUtterance(txt));
}
async function send(text){
  if(!text) return;
  try{
    const r = await fetch('/cmd?text=' + encodeURIComponent(text));
    applyStatus(await r.json());
  }catch(e){}
}
function sendBox(){
  const el = document.getElementById('cmdBox');
  send(el.value);
  el.value = '';
}
function startVoice(){
  const SR = window.SpeechRecognition || window.webkitSpeechRecognition;
  if(!SR){
    alert('Browser mic API requires HTTPS. Tap the input box below and use your phone keyboard mic instead!');
    document.getElementById('cmdBox').focus();
    return;
  }
  const rec = new SR();
  rec.lang = 'en-US';
  rec.onstart = () => document.getElementById('micBtn').textContent = 'Listening... say Left / Right / Auto';
  rec.onend = () => document.getElementById('micBtn').textContent = 'Hold/Tap to Speak Command';
  rec.onresult = (e) => {
    const t = e.results[0][0].transcript;
    document.getElementById('cmdBox').value = t;
    send(t);
  };
  rec.onerror = () => {
    alert('Mic blocked over HTTP. Tap the text box and use your phone keyboard mic!');
    document.getElementById('cmdBox').focus();
  };
  rec.start();
}
function applyStatus(s){
  const m = document.getElementById('mode');
  if(s.awaiting){ m.textContent = 'ASKING YOU'; m.className = 'badge ask'; }
  else if(s.auto){ m.textContent = 'AUTO DRIVE'; m.className = 'badge auto'; }
  else { m.textContent = 'IDLE'; m.className = 'badge'; }
  document.getElementById('dist').textContent = s.cm < 0 ? 'open' : (s.cm.toFixed(1) + ' cm');
  document.getElementById('reply').textContent = s.reply;
  if(s.seq && s.seq !== lastSeq){
    lastSeq = s.seq;
    speak(s.prompt);
  }
}
async function poll(){
  try{
    const r = await fetch('/status');
    applyStatus(await r.json());
  }catch(e){}
}
setInterval(poll, 1200);
poll();
</script>
</body>
</html>
)rawliteral";

String buildStatusJson() {
  String j = "{";
  j += "\"auto\":" + String(autoMode ? "true" : "false") + ",";
  j += "\"awaiting\":" + String(awaitingCmd ? "true" : "false") + ",";
  j += "\"cm\":" + String(lastCm, 1) + ",";
  j += "\"face\":" + String(faceSeen ? "true" : "false") + ",";
  j += "\"reply\":\"" + jsonEscape(lastReply) + "\",";
  j += "\"prompt\":\"" + jsonEscape(lastPrompt) + "\",";
  j += "\"seq\":" + String(promptSeq);
  j += "}";
  return j;
}

void setupWebServer() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", WEB_UI);
  });

  server.on("/status", HTTP_GET, []() {
    server.send(200, "application/json", buildStatusJson());
  });

  server.on("/cmd", HTTP_GET, []() {
    if (server.hasArg("text")) {
      executeVoiceCommand(server.arg("text"));
    }
    server.send(200, "application/json", buildStatusJson());
  });

  server.begin();
  Serial.println(F("[WEB] Voice controller started on port 80"));
  Serial.flush();
}

// ---------- setup ----------
void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== AI ROBOT FINAL (Phase 12: Auto Path + Voice) ==="));
  Serial.flush();

  // Motors first in safe stopped state
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  ledcAttach(ENA, 1000, 8);
  ledcAttach(ENB, 1000, 8);
  stopMotors();

  // Servo + Ultrasonic
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  ledcAttach(SERVO_PIN, 50, 16);
  setAngle(SERVO_CENTER);

  // OLED (128x64 raw I2C driver)
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.beginTransmission(OLED_ADDR);
  oledOk = (Wire.endTransmission() == 0);
  if (oledOk) {
    oledInit();
    showScreen("AI ROBOT", "booting...", "", "");
  } else {
    Serial.println(F("OLED NOT FOUND at 0x3C"));
  }

  // CAM UART (RX14, TX4)
  Serial1.begin(115200, SERIAL_8N1, 14, 4);

  // Mic I2S1
  mic.setPort(I2S_NUM_1);
  mic.setPins(MIC_SCK, MIC_WS, -1, MIC_SD);
  micOk = mic.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_32BIT,
                    I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT);

  // Amp I2S0
  amp.setPort(I2S_NUM_0);
  amp.setPins(AMP_BCLK, AMP_LRC, AMP_DIN, -1);
  ampOk = amp.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_16BIT,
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
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("WiFi OK -> Open Web Voice UI: http://"));
    Serial.println(WiFi.localIP());
    probeAI();
    setupWebServer();
  } else {
    Serial.println(F("WiFi FAILED (offline auto-drive & serial still work)"));
  }
  Serial.flush();

  // Baseline distance
  lastCm = readDistanceCm(5);

  setRobotMessage("Ready! Say cmd", "Robot ready. Tell me left, right, or auto drive.");
  confirmTone();
  updateOled();

  Serial.println(F("Commands: auto(a) stop(s) left(l) right(r) forward(f) back(b) scan(w) ask(v)"));
  Serial.println(F("Auto drive is OFF at boot for safety."));
  Serial.flush();
}

// ---------- loop ----------
void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    server.handleClient();
  }

  pollCam();
  pollSerial();

  // Onboard INMP441 mic wake trigger -> stop & ask user for left/right command
  if (micOk && millis() - lastBeepMs > BEEP_MUTE_MS &&
      millis() - lastTrigger > VOICE_COOLDOWN_MS && !awaitingCmd) {
    double rms = readRms();
    double thresh = motorsRunning ? RMS_TRIGGER_DRIVING : RMS_TRIGGER;
    if (rms > thresh) {
      lastTrigger = millis();
      Serial.print(F("[MIC] voice wake RMS="));
      Serial.println((long)rms);
      Serial.flush();
      askUserForDirection(false, "I heard you!");
    }
  }

  // Autonomous path-finding step (every 220 ms)
  if (millis() - lastDrive > 220) {
    lastDrive = millis();
    autoDriveStep();
  }

  // Periodic distance + OLED refresh
  if (millis() - lastOled > 1200) {
    lastOled = millis();
    if (!autoMode) {
      lastCm = readDistanceCm(2);
    }
    updateOled();
  }

  delay(10);
}
