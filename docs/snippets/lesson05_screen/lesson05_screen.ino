// Lesson 5 experiment: where is (0, 0) and how big are the font sizes
#include <GyverOLED.h>

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
int scale = 1;

void setup() {
  oled.init(8, 9);  // SDA, SCL
}

void loop() {
  oled.clear();
  oled.rect(0, 0, 127, 31, OLED_STROKE);  // frame around the whole screen
  oled.dot(0, 0);
  oled.setScale(scale);
  oled.setCursorXY(4, 4);
  oled.print("Ш");
  oled.print(scale);
  oled.update();

  scale++;
  if (scale > 4) {
    scale = 1;
  }
  delay(2000);
}
