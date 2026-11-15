// Lesson 7: answer key - "Reaction" with two modes
// A on the start screen = one player, average of 5 rounds; B = duel of two players
#include <GyverOLED.h>
#include <MD_MAX72xx.h>

#define BTN_A 43
#define BTN_B 44
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define ROUNDS 5
#define FALSE_START 0  // playRound() result when pressed too early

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
byte arrowLeft[8] = {
  0b00010000, 0b00110000, 0b01111111, 0b11111111,
  0b11111111, 0b01111111, 0b00110000, 0b00010000
};
byte arrowRight[8] = {
  0b00001000, 0b00001100, 0b11111110, 0b11111111,
  0b11111111, 0b11111110, 0b00001100, 0b00001000
};

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
}

void loop() {
  mx.clear();
  showText("A - один игрок", "B - дуэль");
  while (true) {
    if (isPressed(BTN_A)) {
      waitForRelease();
      playSolo();
      return;
    }
    if (isPressed(BTN_B)) {
      waitForRelease();
      playDuel();
      return;
    }
    delay(1);
  }
}

// One player: 5 rounds, false starts do not count, then the average
void playSolo() {
  unsigned long total = 0;
  int done = 0;
  while (done < ROUNDS) {
    unsigned long reaction = playRound();
    if (reaction != FALSE_START) {
      total = total + reaction;
      done++;
      showNumber("Раунд ", done, reaction);
      delay(1500);
    }
  }
  mx.clear();
  showNumber("Среднее за ", ROUNDS, total / ROUNDS);
  waitForPress();
  waitForRelease();
}

// Returns the reaction time in ms or FALSE_START
unsigned long playRound() {
  mx.clear();
  showText("Жди сигнала...", "");
  unsigned long signalAt = millis() + random(2000, 5000);
  while (millis() < signalAt) {
    if (isPressed(BTN_A)) {
      drawPicture(cross);
      showText("Фальстарт!", "Раунд заново");
      waitForRelease();
      delay(1000);
      return FALSE_START;
    }
    delay(1);
  }
  drawPicture(fullSquare);
  unsigned long begin = millis();
  while (!isPressed(BTN_A)) {
    delay(1);
  }
  unsigned long reaction = millis() - begin;
  mx.clear();
  waitForRelease();
  return reaction;
}

// Two players: whoever presses first after the signal wins
void playDuel() {
  mx.clear();
  showText("Дуэль! Жди...", "A слева, B справа");
  unsigned long signalAt = millis() + random(2000, 5000);
  while (millis() < signalAt) {
    if (isPressed(BTN_A)) {
      showWinner(BTN_B, "A: фальстарт!");
      return;
    }
    if (isPressed(BTN_B)) {
      showWinner(BTN_A, "B: фальстарт!");
      return;
    }
    delay(1);
  }
  drawPicture(fullSquare);
  while (true) {
    if (isPressed(BTN_A)) {
      showWinner(BTN_A, "Быстрее A!");
      return;
    }
    if (isPressed(BTN_B)) {
      showWinner(BTN_B, "Быстрее B!");
      return;
    }
    delay(1);
  }
}

// The arrow points at the winner
void showWinner(int winnerPin, const char* text) {
  if (winnerPin == BTN_A) {
    drawPicture(arrowLeft);
    showText(text, "Победил A");
  } else {
    drawPicture(arrowRight);
    showText(text, "Победил B");
  }
  delay(500);
  waitForRelease();
  waitForPress();
  waitForRelease();
}

bool isPressed(int pin) {
  return digitalRead(pin) == LOW;
}

bool anyPressed() {
  return isPressed(BTN_A) || isPressed(BTN_B);
}

void waitForPress() {
  while (!anyPressed()) {
    delay(1);
  }
}

// Waits until both buttons are released and ignores bounce
void waitForRelease() {
  while (anyPressed()) {
    delay(1);
  }
  delay(50);
}

void showText(const char* line1, const char* line2) {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 4);
  oled.print(line1);
  oled.setCursorXY(0, 20);
  oled.print(line2);
  oled.update();
}

void showNumber(const char* label, int n, unsigned long ms) {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 4);
  oled.print(label);
  oled.print(n);
  oled.setCursorXY(0, 20);
  oled.print(ms);
  oled.print(" мс");
  oled.update();
}

void drawPicture(byte picture[8]) {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      mx.setPoint(row, col, bitRead(picture[row], 7 - col));
    }
  }
}
