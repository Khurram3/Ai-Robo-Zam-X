/*
 * Phase 8 Stage B - CAM side.
 * Sends JSON events to main ESP32 over UART1.
 * UART1: RX=GPIO13 (from main TX GPIO4), TX=GPIO14 (to main RX GPIO14)
 * Also prints same JSON to USB serial for debug.
 */
#include <Arduino.h>

#define CAM_U1_RX 13
#define CAM_U1_TX 14

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial1.begin(115200, SERIAL_8N1, CAM_U1_RX, CAM_U1_TX);

  Serial.println(F("=== CAM UART TX READY ==="));
  Serial1.println("{\"type\":\"cam\",\"status\":\"ready\"}");
  Serial.flush();
}

void loop() {
  static uint32_t last = 0;
  static uint32_t n = 0;
  if (millis() - last >= 2000) {
    last = millis();
    n++;
    // mock event; replace with real face detection later
    String msg = String("{\"type\":\"face\",\"face\":false,\"count\":0,\"seq\":") + n + "}";
    Serial1.println(msg);
    Serial.println(msg);
    Serial.flush();
  }

  // echo any command from main
  while (Serial1.available()) {
    String cmd = Serial1.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.print(F("[CMD] "));
      Serial.println(cmd);
      Serial.flush();
    }
  }
}