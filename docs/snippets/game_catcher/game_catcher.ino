// "Catcher" game: move the paddle with the potentiometer and catch falling dots
// Every catch makes the dots fall faster. Three misses and the game is over.
#include <GyverOLED.h>
#include <MD_MAX72xx.h>

#define POT 1
#define BTN_A 43
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define LIVES 3
#define START_MS 400
#define MIN_MS 80

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

int paddle = 3;  // right column of the 2-pixel paddle on the bottom row (column 0 is on the right)
int dropCol = 0;
int dropRow = 0;
int score = 0;
int lives = 0;
int fallMs = START_MS;
unsigned long lastFall = 0;
bool playing = false;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  oled.init(8, 9);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);  // draw the whole frame, then show it with update()
  showText("Ловец", "A = старт");
}

void loop() {
  if (!playing) {
    if (digitalRead(BTN_A) == LOW) {
      startGame();
    }
    return;
  }
  paddle = 6 - map(analogRead(POT), 0, 4096, 0, 7);  // column 0 is on the right
  if (millis() - lastFall > fallMs) {
    lastFall = millis();
    dropRow++;
    if (dropRow == 7) {
      checkCatch();
    }
  }
  if (playing) {
    drawField();
  }
  delay(10);
}

void startGame() {
  score = 0;
  lives = LIVES;
  fallMs = START_MS;
  playing = true;
  newDrop();
  showScore();
}

void newDrop() {
  dropCol = random(0, 8);
  dropRow = 0;
}

void checkCatch() {
  if (dropCol == paddle || dropCol == paddle + 1) {
    score++;
    fallMs = max(MIN_MS, fallMs - 15);
  } else {
    lives--;
  }
  showScore();
  if (lives == 0) {
    gameOver();
    return;
  }
  newDrop();
}

void drawField() {
  mx.clear();
  mx.setPoint(dropRow, dropCol, true);
  mx.setPoint(7, paddle, true);
  mx.setPoint(7, paddle + 1, true);
  mx.update();
}

void gameOver() {
  playing = false;
  mx.clear();
  mx.update();
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print("Игра окончена: ");
  oled.print(score);
  oled.setCursorXY(0, 20);
  oled.print("A = ещё раз");
  oled.update();
  delay(1000);  // so that a held button does not restart at once
}

void showScore() {
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print("Поймано: ");
  oled.print(score);
  oled.setCursorXY(0, 20);
  oled.print("Жизни: ");
  oled.print(lives);
  oled.update();
}

void showText(const char* line1, const char* line2) {
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print(line1);
  oled.setCursorXY(0, 20);
  oled.print(line2);
  oled.update();
}
