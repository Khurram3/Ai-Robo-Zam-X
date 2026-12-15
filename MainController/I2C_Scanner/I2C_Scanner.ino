/*
 * I2C Bus Diagnostic & Scanner for SH1106 / OLED
 * Wiring: SDA -> GPIO21, SCK/SCL -> GPIO22, VCC -> 3.3V (recommended) or 5V, GND -> GND.
 *
 * Checks:
 *   1. Idle HIGH/LOW state of GPIO21 and GPIO22 (detects stuck-LOW bus or unpowered OLED)
 *   2. Full I2C scan (0x01..0x7E) on SDA=21, SCL=22 at 100 kHz
 *   3. Automatic check with swapped pins (SDA=22, SCL=21) in case SDA/SCK are reversed
 *   4. Prints exact Wire.endTransmission() error code for 0x3C and 0x3D
 *      (0=OK, 2=NACK/no device, 5=timeout/bus hung)
 */
#include <Arduino.h>
#include <Wire.h>

void scanBus(const char *label, int sda, int scl) {
  Wire.end();
  delay(20);
  Wire.begin(sda, scl);
  Wire.setClock(100000);
  Wire.setTimeOut(50);
  delay(30);

  Serial.print(F("Scanning "));
  Serial.print(label);
  Serial.print(F(" (SDA="));
  Serial.print(sda);
  Serial.print(F(", SCL="));
  Serial.print(scl);
  Serial.println(F("):"));

  byte count = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte err = Wire.endTransmission();
    if (err == 0) {
      Serial.print(F("  FOUND device at 0x"));
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
      count++;
    }
  }

  if (count == 0) {
    Wire.beginTransmission(0x3C);
    byte e3c = Wire.endTransmission();
    Wire.beginTransmission(0x3D);
    byte e3d = Wire.endTransmission();
    Serial.print(F("  None found. (0x3C err="));
    Serial.print(e3c);
    Serial.print(F(", 0x3D err="));
    Serial.print(e3d);
    Serial.println(F(")"));
  }
}

void runDiagnostic() {
  Wire.end();
  pinMode(21, INPUT);
  pinMode(22, INPUT);
  delay(10);
  int idle21 = digitalRead(21);
  int idle22 = digitalRead(22);

  Serial.println(F("----------------------------------------"));
  Serial.print(F("Idle pins (expect 1/1 if powered & pulled up): GPIO21="));
  Serial.print(idle21);
  Serial.print(F("  GPIO22="));
  Serial.println(idle22);
  if (idle21 == 0 || idle22 == 0) {
    Serial.println(F("WARNING: A line is LOW! Check OLED power (try ESP32 3V3), GND, or shorts."));
  }

  scanBus("NORMAL", 21, 22);
  scanBus("SWAPPED", 22, 21);
  Serial.flush();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println(F("=== I2C BUS DIAGNOSTIC & SCANNER ==="));
  Serial.flush();
}

void loop() {
  runDiagnostic();
  delay(3000);
}
