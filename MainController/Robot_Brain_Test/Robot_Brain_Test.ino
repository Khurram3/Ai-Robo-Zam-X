/*
 * Phase 11a - Robot brain test (no motors, no voice).
 * Modules: OLED (I2C 21/22), HC-SR04 (TRIG13/ECHO35), servo (GPIO2),
 * Wi-Fi + 9Router AI.
 *
 * Every cycle: servo sweeps 30..150, picks nearest valid distance,
 * shows status on OLED, asks 9Router for one short sentence.
 *
 * Servo VCC -> 5V rail, GND common. Add 470uF across servo VCC/GND.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "secrets.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

#define SERVO_PIN 2
#define TRIG_PIN  13
#define ECHO_PIN  35

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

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
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 30000);
  if (us == 0) return -1;
  return us * 0.0343f / 2.0f;
}

float readMedianCm() {
  float v[5];
  int n = 0;
  for (int i = 0; i < 5; i++) {
    float cm = readOnceCm();
    if (cm > 2.0f && cm < 400.0f) v[n++] = cm;
    delay(40);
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

void showScreen(const String &l1, const String &l2, const String &l3, const String &l4) {
  display.clearDisplay();
  display.fillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(3, 3);   display.print(l1);
  display.setCursor(3, 19);  display.print(l2);
  display.setCursor(3, 35);  display.print(l3);
  display.setCursor(3, 51);  display.print(l4);
  display.display();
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
  HTTPClient http;
  WiFiClient client;
  if (!http.begin(client, url)) return "http.begin FAIL";

  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + AI_API_KEY);
  http.setTimeout(30000);

  String safe = prompt;
  safe.replace("\"", "'");
  String payload = String("{\"model\":\"") + AI_MODEL +
                   "\",\"messages\":[{\"role\":\"user\",\"content\":\"" + safe +
                   "\"}],\"max_tokens\":600}";

  int code = http.POST(payload);
  String body = http.getString();
  http.end();

  if (code != 200) {
    return String("HTTP ") + code;
  }
  String reply = extractContent(body);
  if (reply.length() == 0) return "AI empty";
  return reply;
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== ROBOT BRAIN TEST ==="));
  Serial.flush();

  Wire.begin(21, 22);
  bool oled = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (oled) showScreen("ROBOT BRAIN", "OLED OK", "WiFi...", "");
  else Serial.println(F("OLED init FAILED"));

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  ledcAttach(SERVO_PIN, 50, 16);
  setAngle(90);
  delay(500);

  connectWiFi();
  Serial.print(F("WiFi IP="));
  Serial.println(WiFi.localIP());
  Serial.flush();
}

void loop() {
  int bestAngle = 90;
  float bestCm = 9999;

  for (int a = 30; a <= 150; a += 15) {
    setAngle(a);
    delay(250);
    float cm = readMedianCm();
    Serial.print(F("angle="));
    Serial.print(a);
    Serial.print(F(" cm="));
    if (cm < 0) Serial.println(F("no_echo"));
    else Serial.println(cm, 1);
    Serial.flush();

    if (cm > 2 && cm < 400 && cm < bestCm) {
      bestCm = cm;
      bestAngle = a;
    }
  }
  setAngle(bestAngle);
  delay(300);

  String distLine;
  String prompt;
  if (bestCm < 9999) {
    distLine = String("Dist ") + String(bestCm, 1) + "cm @" + bestAngle;
    prompt = String("Robot sensor sees nearest object at ") + String(bestCm, 1) +
             " cm, angle " + bestAngle + " degrees. Reply with one short status sentence.";
  } else {
    distLine = "No object";
    prompt = "Robot sensor sees no object. Reply with one short status sentence.";
  }

  showScreen("ROBOT BRAIN", String("IP ") + WiFi.localIP().toString(), distLine, "AI thinking...");
  Serial.println(prompt);
  Serial.flush();

  String reply = askAI(prompt);
  Serial.print(F("[AI] "));
  Serial.println(reply);
  Serial.flush();

  showScreen("ROBOT BRAIN", String("IP ") + WiFi.localIP().toString(), distLine, reply.substring(0, 21));
  delay(1000);
}