/*
 * Phase 11b - Voice loop test.
 * Mic I2S1: SCK26 WS25 SD34. Amp I2S0: BCLK27 LRC32 DIN33, SD->VIN.
 * OLED: SDA21 SCL22. Wi-Fi + 9Router AI.
 *
 * Sound above threshold -> [USER] detected -> ask AI -> print [AI] reply
 * -> short chirp on amp -> reply on OLED.
 *
 * No speech recognition here: speech-to-text is a later upgrade.
 * Motors disconnected for this test.
 */
#include <Arduino.h>
#include <ESP_I2S.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "secrets.h"

#define MIC_WS 25
#define MIC_SCK 26
#define MIC_SD 34
#define AMP_BCLK 27
#define AMP_LRC 32
#define AMP_DIN 33
#define RATE 16000
#define SAMPLES 256

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

#define RMS_TRIGGER 900000.0
#define COOLDOWN_MS 4000

I2SClass mic;
I2SClass amp;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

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

void chirp() {
  beep(880, 80);
  beep(1175, 80);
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

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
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
  Serial.println(F("=== ROBOT VOICE TEST build 11b-2 ==="));
  Serial.flush();

  Wire.begin(21, 22);
  bool oled = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (oled) showScreen("ROBOT VOICE", "OLED OK", "starting...", "");
  else Serial.println(F("OLED init FAILED"));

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
  Serial.flush();

  connectWiFi();
  Serial.print(F("WiFi IP="));
  Serial.println(WiFi.localIP());
  Serial.println(F("speak / clap to trigger"));
  Serial.flush();

  showScreen("ROBOT VOICE", String("IP ") + WiFi.localIP().toString(), "listening...", "");
}

void loop() {
  double rms = readRms();

  if (rms > RMS_TRIGGER && millis() - lastTrigger > COOLDOWN_MS) {
    lastTrigger = millis();
    Serial.print(F("RMS="));
    Serial.println((long)rms);
    Serial.println(F("[USER] voice detected"));
    Serial.flush();

    showScreen("ROBOT VOICE", String("IP ") + WiFi.localIP().toString(), "heard you", "AI thinking...");
    chirp();

    String reply = askAI(
        "You are a small friendly Arduino robot. The user just spoke to you "
        "but you cannot understand words yet. Reply with ONE short friendly "
        "sentence, max 12 words.");

    Serial.print(F("[AI] "));
    Serial.println(reply);
    Serial.flush();

    showScreen("ROBOT VOICE", String("IP ") + WiFi.localIP().toString(), reply.substring(0, 21), reply.substring(21, 42));

    beep(660, 100);
    beep(990, 120);
  } else {
    Serial.print(F("RMS="));
    Serial.println((long)rms);
    Serial.flush();
  }
  delay(300);
}
