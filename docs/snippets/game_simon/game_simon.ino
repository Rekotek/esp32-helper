// "Simon" memory game: repeat the growing sequence of lights
// Button A = red, button B = yellow, touch pad = green
#include <GyverOLED.h>

#define LED_RED 5
#define LED_YELLOW 6
#define LED_GREEN 7
#define BTN_A 43
#define BTN_B 44
#define TOUCH 3
#define MAX_LEN 32
#define SHOW_MS 400

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;

int leds[3] = {LED_RED, LED_YELLOW, LED_GREEN};
int sequence[MAX_LEN];
int length = 0;
int best = 0;
uint32_t touchBase = 0;

void setup() {
  for (int i = 0; i < 3; i++) {
    pinMode(leds[i], OUTPUT);
  }
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  delay(200);
  touchBase = touchRead(TOUCH);  // do not touch the pad at start!
  showText("Саймон", "Нажми любую кнопку");
  waitForInput();
}

void loop() {
  sequence[length] = random(0, 3);
  length++;
  showLevel();
  delay(700);
  playSequence();
  for (int i = 0; i < length; i++) {
    int key = waitForInput();
    flash(key, 200);
    if (key != sequence[i]) {
      gameOver();
      return;
    }
  }
  if (length == MAX_LEN) {
    showText("Ты победил!", "Память как у робота");
    delay(3000);
    length = 0;
  }
  delay(500);
}

void playSequence() {
  for (int i = 0; i < length; i++) {
    flash(sequence[i], SHOW_MS);
    delay(SHOW_MS / 2);
  }
}

void flash(int index, int ms) {
  digitalWrite(leds[index], HIGH);
  delay(ms);
  digitalWrite(leds[index], LOW);
}

// Waits until one of the three keys is pressed and released, returns 0, 1 or 2
int waitForInput() {
  int key = -1;
  while (key < 0) {
    key = readKey();
    delay(5);
  }
  while (readKey() >= 0) {
    delay(5);
  }
  delay(50);
  return key;
}

// -1 = nothing is pressed
int readKey() {
  if (digitalRead(BTN_A) == LOW) {
    return 0;
  }
  if (digitalRead(BTN_B) == LOW) {
    return 1;
  }
  if (touchRead(TOUCH) > touchBase + touchBase / 2) {
    return 2;
  }
  return -1;
}

void gameOver() {
  int score = length - 1;
  if (score > best) {
    best = score;
  }
  for (int n = 0; n < 3; n++) {
    for (int i = 0; i < 3; i++) {
      digitalWrite(leds[i], HIGH);
    }
    delay(150);
    for (int i = 0; i < 3; i++) {
      digitalWrite(leds[i], LOW);
    }
    delay(150);
  }
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print("Ошибка! Счёт: ");
  oled.print(score);
  oled.setCursorXY(0, 20);
  oled.print("Рекорд: ");
  oled.print(best);
  oled.update();
  length = 0;
  waitForInput();
}

void showLevel() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print("Смотри и запоминай");
  oled.setScale(2);
  oled.setCursorXY(0, 14);
  oled.print("Ход ");
  oled.print(length);
  oled.setScale(1);
  oled.update();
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
