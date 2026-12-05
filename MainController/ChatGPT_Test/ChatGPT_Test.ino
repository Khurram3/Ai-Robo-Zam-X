/*
 * Phase 10: real ChatGPT reply over HTTPS.
 * Add real key in WiFi_Test/secrets.h: OPENAI_API_KEY.
 * Sends fixed prompt, prints model reply. No mic/TTS yet.
 * Security: setInsecure() skips cert check — test only.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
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
  Serial.println(F("=== CHATGPT TEST ==="));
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

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient https;
  if (!https.begin(client, "https://api.openai.com/v1/chat/completions")) {
    Serial.println(F("https.begin FAIL"));
    Serial.flush();
    return;
  }

  https.addHeader("Content-Type", "application/json");
  https.addHeader("Authorization", String("Bearer ") + OPENAI_API_KEY);
  https.setTimeout(20000);

  String payload = F("{\"model\":\"gpt-4o-mini\",\"messages\":[{\"role\":\"user\",\"content\":\"Say hello in one short sentence.\"}],\"max_tokens\":60}");

  Serial.println(F("POSTing..."));
  Serial.flush();
  int code = https.POST(payload);
  String body = https.getString();
  https.end();

  Serial.print(F("HTTP "));
  Serial.println(code);
  Serial.flush();

  if (code == 200) {
    String reply = extractContent(body);
    Serial.print(F("[REPLY] "));
    Serial.println(reply);
  } else {
    Serial.println(F("[BODY]"));
    Serial.println(body);
  }
  Serial.flush();
}

void loop() {
  delay(5000);
}