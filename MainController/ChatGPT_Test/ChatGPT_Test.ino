/*
 * Phase 10: real AI reply via 9Router (OpenAI-compatible, LAN HTTP).
 * Edit secrets.h: WIFI_SSID, WIFI_PASS, AI_BASE_URL, AI_API_KEY, AI_MODEL.
 * Example AI_BASE_URL: http://192.168.1.239:20128/v1
 * PC must run 9router and firewall must allow port 20128.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "secrets.h"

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
      if (n == 'n') out += '\n';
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

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== 9ROUTER AI TEST ==="));
  Serial.flush();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println(F("WiFi FAILED"));
    Serial.flush();
    return;
  }
  Serial.print(F("WiFi OK IP="));
  Serial.println(WiFi.localIP());
  Serial.flush();

  String url = String(AI_BASE_URL) + "/chat/completions";
  HTTPClient http;
  WiFiClient client;
  if (!http.begin(client, url)) {
    Serial.println(F("http.begin FAIL"));
    Serial.flush();
    return;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + AI_API_KEY);
  http.setTimeout(30000);

  String payload = String("{\"model\":\"") + AI_MODEL +
                   "\",\"messages\":[{\"role\":\"user\",\"content\":\"Say hello in one short sentence.\"}],\"max_tokens\":200}";

  Serial.print(F("POSTing "));
  Serial.println(url);
  Serial.flush();
  int code = http.POST(payload);
  String body = http.getString();
  http.end();

  Serial.print(F("HTTP "));
  Serial.println(code);
  Serial.flush();

  if (code == 200) {
    String reply = extractContent(body);
    if (reply.length() == 0) {
      Serial.println(F("[EMPTY]"));
      Serial.println(body);
    } else {
      Serial.print(F("[REPLY] "));
      Serial.println(reply);
    }
  } else {
    Serial.println(F("[BODY]"));
    Serial.println(body);
  }
  Serial.flush();
}

void loop() {
  delay(5000);
}