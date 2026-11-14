// Lesson 1: built-in RGB LED
#define RGB_PIN 48

void setup() {
  Serial.begin(115200);
  delay(1000);  // wait until the computer sees the USB port
  Serial.println("Привет! Я ESP32-S3");
}

void loop() {
  setColor(20, 0, 0);  // red; 20 of 255 so it is not too bright
  delay(500);
  setColor(0, 20, 0);
  delay(500);
  setColor(0, 0, 20);
  delay(500);
}

void setColor(int r, int g, int b) {
  rgbLedWrite(RGB_PIN, r, g, b);
}
