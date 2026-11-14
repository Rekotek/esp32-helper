// Lesson 5: voltmeter on a 128x32 OLED
#include <GyverOLED.h>

#define POT 1
// SSD1306 128x32 screen with a buffer: draw in memory, then update()
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;

void setup() {
  oled.init(8, 9);   // SDA, SCL
  oled.setScale(1);  // font size: 1..4
}

void loop() {
  int mv = analogReadMilliVolts(POT);
  drawScreen(mv);
  delay(50);
}

void drawScreen(int mv) {
  int barWidth = map(mv, 0, 3300, 0, 127);
  oled.clear();                                // draw in memory...
  oled.setCursorXY(0, 4);
  oled.print("Напряжение: ");
  oled.print(mv);
  oled.print(" мВ");
  oled.rect(0, 20, 127, 31, OLED_STROKE);
  oled.rect(0, 20, barWidth, 31, OLED_FILL);
  oled.update();                               // ...then send it to the screen in one go
}
