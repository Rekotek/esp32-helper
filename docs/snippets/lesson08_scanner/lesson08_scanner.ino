// Lesson 8, step 1: I2C scanner
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(8, 9);  // SDA, SCL
}

void loop() {
  Serial.println("Ищу устройства I2C...");
  for (int addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Нашёл: 0x%02X\n", addr);
    }
  }
  delay(3000);
}
