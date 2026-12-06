// "Casino" game (also called "Pig") for two players on one board
// Button A rolls the dice, button B puts the turn points into the bank.
// Roll a 1 and you lose the turn points, the other player goes. First to 50 wins.
#include <GyverOLED.h>
#include <MD_MAX72xx.h>

#define BTN_A 43
#define BTN_B 44
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define RGB_PIN 48
#define GOAL 50

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

// Dice faces 1..6, [0] is not used
byte faces[7][8] = {
  {0, 0, 0, 0, 0, 0, 0, 0},
  {0b00000000, 0b00000000, 0b00000000, 0b00011000, 0b00011000, 0b00000000, 0b00000000, 0b00000000},
  {0b11000000, 0b11000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000011, 0b00000011},
  {0b11000000, 0b11000000, 0b00000000, 0b00011000, 0b00011000, 0b00000000, 0b00000011, 0b00000011},
  {0b11000011, 0b11000011, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b11000011, 0b11000011},
  {0b11000011, 0b11000011, 0b00000000, 0b00011000, 0b00011000, 0b00000000, 0b11000011, 0b11000011},
  {0b11000011, 0b11000011, 0b00000000, 0b11000011, 0b11000011, 0b00000000, 0b11000011, 0b11000011}
};

int bank[3] = {0, 0, 0};  // bank of players 1 and 2, [0] is not used
int turnPoints = 0;
int player = 1;
bool wasA = false;
bool wasB = false;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  showPlayerColor();
  showScore("A-бросок  B-в банк");
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  if (a && !wasA) {
    rollDice();
  }
  if (b && !wasB) {
    saveToBank();
  }
  wasA = a;
  wasB = b;
  delay(20);
}

void rollDice() {
  int value = 1;
  for (int i = 0; i < 10; i++) {
    value = random(1, 7);
    drawPicture(faces[value]);
    delay(40 + i * 15);            // each frame a bit longer, so the dice slows down
  }
  if (value == 1) {
    turnPoints = 0;
    showScore("Единица! Ход сгорел");
    delay(1500);
    nextPlayer();
  } else {
    turnPoints = turnPoints + value;
    showScore("A-ещё  B-в банк");
  }
}

void saveToBank() {
  if (turnPoints == 0) {
    return;
  }
  bank[player] = bank[player] + turnPoints;
  turnPoints = 0;
  if (bank[player] >= GOAL) {
    showWinner();
    return;
  }
  nextPlayer();
}

void nextPlayer() {
  if (player == 1) {
    player = 2;
  } else {
    player = 1;
  }
  mx.clear();
  showPlayerColor();
  showScore("A-бросок  B-в банк");
}

// RGB colour shows whose turn it is: 1 = red, 2 = blue
void showPlayerColor() {
  if (player == 1) {
    rgbLedWrite(RGB_PIN, 30, 0, 0);
  } else {
    rgbLedWrite(RGB_PIN, 0, 0, 30);
  }
}

void showScore(const char* hint) {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print("Ход игрока ");
  oled.print(player);
  oled.print(": +");
  oled.print(turnPoints);
  oled.setCursorXY(0, 12);
  oled.print("Банк 1: ");
  oled.print(bank[1]);
  oled.print("  2: ");
  oled.print(bank[2]);
  oled.setCursorXY(0, 24);
  oled.print(hint);
  oled.update();
}

void showWinner() {
  oled.clear();
  oled.setScale(2);
  oled.setCursorXY(0, 0);
  oled.print("Игрок ");
  oled.print(player);
  oled.setCursorXY(0, 16);
  oled.print("ПОБЕДИЛ!");
  oled.update();
  for (int i = 0; i < 6; i++) {
    mx.control(MD_MAX72XX::TEST, MD_MAX72XX::ON);
    delay(200);
    mx.control(MD_MAX72XX::TEST, MD_MAX72XX::OFF);
    delay(200);
  }
  bank[1] = 0;
  bank[2] = 0;
  player = 1;
  mx.clear();
  showPlayerColor();
  showScore("Новая игра! A-бросок");
}

// Picture on the matrix (as in lesson 6)
void drawPicture(byte picture[8]) {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      mx.setPoint(row, col, bitRead(picture[row], col));
    }
  }
}
