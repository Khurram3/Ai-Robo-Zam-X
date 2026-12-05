/*
 * Phase 9a: Wi-Fi connection test.
 * Create WiFi_Test/secrets.h (copy secrets.example.h) with real SSID/pass.
 * Prints IP + RSSI once connected; retries forever.
 */
#include <Arduino.h>
#include <WiFi.h>
#include "secrets.h"

void connectWiFi() {
  Serial.print(F("Connecting to "));
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("WiFi OK IP="));
    Serial.println(WiFi.localIP());
    Serial.print(F("RSSI="));
    Serial.print(WiFi.RSSI());
    Serial.println(F(" dBm"));
  } else {
    Serial.println(F("WiFi FAILED, will retry"));
  }
  Serial.flush();
}

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println(F("=== WIFI TEST ==="));
  Serial.flush();
  connectWiFi();
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 5000) {
    last = millis();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print(F("[WIFI] up IP="));
      Serial.print(WiFi.localIP());
      Serial.print(F(" RSSI="));
      Serial.println(WiFi.RSSI());
    } else {
      Serial.println(F("[WIFI] lost, reconnecting"));
      connectWiFi();
    }
    Serial.flush();
  }
}