// Lesson 7: "Reaction" game
#include <GyverOLED.h>
#include <MD_MAX72xx.h>

#define BTN_A 43
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

byte fullSquare[8] = {
  0b11111111, 0b11111111, 0b11111111, 0b11111111,
  0b11111111, 0b11111111, 0b11111111, 0b11111111
};
byte cross[8] = {
  0b10000001, 0b01000010, 0b00100100, 0b00011000,
  0b00011000, 0b00100100, 0b01000010, 0b10000001
};

unsigned long best = 0;  // 0 = no record yet

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  oled.init(8, 9);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  showText("Реакция!", "Нажми A для старта");
}

void loop() {
  waitForPress();
  waitForRelease();
  playRound();
}

void playRound() {
  mx.clear();
  showText("Жди сигнала...", "");
  unsigned long signalAt = millis() + random(2000, 5000);  // random() on ESP32 uses the hardware random generator
  while (millis() < signalAt) {
    if (isPressed()) {
      drawPicture(cross);
      showText("Фальстарт!", "A = ещё раз");
      waitForRelease();
      return;
    }
  }
  drawPicture(fullSquare);
  unsigned long start = millis();
  waitForPress();
  unsigned long reaction = millis() - start;
  mx.clear();
  if (best == 0 || reaction < best) {
    best = reaction;
  }
  showResult(reaction);
  waitForRelease();
}

bool isPressed() {
  return digitalRead(BTN_A) == LOW;
}

void waitForPress() {
  while (!isPressed()) {
    delay(1);
  }
}

// Waits for the button to be released and ignores bounce
void waitForRelease() {
  while (isPressed()) {
    delay(1);
  }
  delay(50);
}

void showText(const char* line1, const char* line2) {
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print(line1);
  oled.setCursorXY(0, 20);
  oled.print(line2);
  oled.update();
}

void showResult(unsigned long reaction) {
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print("Время: ");
  oled.print(reaction);
  oled.print(" мс");
  oled.setCursorXY(0, 20);
  oled.print("Рекорд: ");
  oled.print(best);
  oled.print(" мс");
  oled.update();
}

// Picture on the matrix (as in lesson 6)
void drawPicture(byte picture[8]) {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      mx.setPoint(row, col, bitRead(picture[row], 7 - col));
    }
  }
}
