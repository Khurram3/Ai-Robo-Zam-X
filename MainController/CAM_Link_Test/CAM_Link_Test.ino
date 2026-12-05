/*
 * Phase 8 Stage B - Main ESP32 side.
 * Reads JSON events from ESP32-CAM over UART1.
 * UART1: RX=GPIO14 (from CAM TX GPIO14), TX=GPIO4 (to CAM RX GPIO13)
 *
 * Wiring:
 *   Main GPIO4  -> CAM GPIO13
 *   Main GPIO14 <- CAM GPIO14
 *   GND common
 */
#include <Arduino.h>

#define MAIN_U1_RX 14
#define MAIN_U1_TX 4

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial1.begin(115200, SERIAL_8N1, MAIN_U1_RX, MAIN_U1_TX);

  Serial.println(F("=== MAIN UART RX READY ==="));
  Serial.println(F("waiting for CAM JSON..."));
  Serial.flush();
}

void loop() {
  while (Serial1.available()) {
    String line = Serial1.readStringUntil('\n');
    line.trim();
    if (line.length() > 0) {
      Serial.print(F("[CAM] "));
      Serial.println(line);
      Serial.flush();
    }
  }

  static uint32_t last = 0;
  if (millis() - last >= 5000) {
    last = millis();
    Serial1.println("{\"cmd\":\"PING\"}");
    Serial.println(F("[MAIN] PING sent"));
    Serial.flush();
  }
}