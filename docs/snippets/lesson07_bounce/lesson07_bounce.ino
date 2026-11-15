// Lesson 7 experiment: count presses of button A with and without a pause
#include <GyverOLED.h>

#define BTN_A 43
#define PAUSE_MS 0  // try 0, then 50

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;

int presses = 0;
bool wasPressed = false;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  oled.init(8, 9);
  showCount();
}

void loop() {
  bool pressed = digitalRead(BTN_A) == LOW;
  if (pressed != wasPressed) {
    if (pressed) {
      presses++;
      showCount();
    }
    wasPressed = pressed;
    delay(PAUSE_MS);  // ignore bounce for a while after every change
  }
}

void showCount() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print("Нажатий:");
  oled.setScale(2);
  oled.setCursorXY(0, 14);
  oled.print(presses);
  oled.update();
}
