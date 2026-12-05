
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("==========================");
  Serial.println("AI ROBOT INITIALIZATION");
  Serial.println("ESP32 DevKit V1");
  Serial.println("System Status: ONLINE");
  Serial.println("==========================");
}

void loop() {
  Serial.println("ESP32 is running...");
  delay(2000);
}
