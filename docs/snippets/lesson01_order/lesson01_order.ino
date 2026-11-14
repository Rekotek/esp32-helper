// Lesson 1: fix for boards whose RGB LED has RGB colour order instead of GRB
#define RGB_PIN 48

void setup() {
}

void loop() {
  setColor(20, 0, 0);
  delay(500);
  setColor(0, 20, 0);
  delay(500);
  setColor(0, 0, 20);
  delay(500);
}

void setColor(int r, int g, int b) {
  rgbLedWriteOrdered(RGB_PIN, LED_COLOR_ORDER_RGB, r, g, b);
}
