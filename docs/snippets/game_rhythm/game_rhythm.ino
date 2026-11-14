// "Guess the rhythm": the buzzer plays a rhythm, repeat it with button A
// A gap between presses counts if it differs from the original by 30% or less.
// All gaps right = next level with one more beat. Three mistakes = game over.
#include <GyverOLED.h>

#define BUZZER 13  // shares the pin with the servo, so unplug the servo
#define BTN_A 43
#define RGB_PIN 48
#define BEEP_HZ 880
#define CLICK_HZ 1320
#define BEEP_MS 70
#define START_BEATS 4
#define MAX_BEATS 12
#define LIVES 3
#define TIMEOUT_MS 2000  // no press for this long ends the attempt
#define TOLERANCE 30  // percent

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;

// Gaps the rhythm is built from: eighth, quarter and dotted quarter at 100 beats per minute
int steps[3] = {300, 600, 900};
int gaps[MAX_BEATS];  // gaps[i] = time from the start of beat i to beat i + 1
unsigned long taps[MAX_BEATS];
int beats = START_BEATS;
int lives = LIVES;
int level = 1;
bool needNewRhythm = true;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  oled.init(8, 9);
  showText("Угадай ритм", "A = старт");
  waitPress();
  waitRelease();
}

void loop() {
  if (needNewRhythm) {
    makeRhythm();
    needNewRhythm = false;
  }
  showText("Уровень " + String(level), "Слушай...");
  delay(1000);
  playRhythm();
  showText("Повтори кнопкой A", "Жизни: " + String(lives));
  int tapped = recordTaps();
  int good = countGood(tapped);
  printDetails(tapped);

  if (tapped == beats && good == beats - 1) {
    levelUp();
  } else {
    mistake(good);
  }
  delay(2500);
}

void makeRhythm() {
  for (int i = 0; i < beats - 1; i++) {
    gaps[i] = steps[random(0, 3)];
  }
}

void playRhythm() {
  for (int i = 0; i < beats; i++) {
    tone(BUZZER, BEEP_HZ, BEEP_MS);
    rgbLedWrite(RGB_PIN, 0, 0, 20);
    delay(BEEP_MS);
    rgbLedWrite(RGB_PIN, 0, 0, 0);
    if (i < beats - 1) {
      delay(gaps[i] - BEEP_MS);
    }
  }
}

// Saves the moment of each press, returns how many presses there were
int recordTaps() {
  int count = 0;
  unsigned long lastTap = 0;
  while (count < beats) {
    if (digitalRead(BTN_A) == LOW) {
      taps[count] = millis();
      lastTap = taps[count];
      count++;
      tone(BUZZER, CLICK_HZ, 30);  // so the player hears their own rhythm
      waitRelease();
    }
    if (count > 0 && millis() - lastTap > TIMEOUT_MS) {
      break;
    }
  }
  return count;
}

int countGood(int tapped) {
  int good = 0;
  for (int i = 0; i < tapped - 1; i++) {
    long need = gaps[i];
    long got = taps[i + 1] - taps[i];
    if (abs(got - need) * 100 <= need * TOLERANCE) {
      good++;
    }
  }
  return good;
}

// For the teacher: how far off each gap was
void printDetails(int tapped) {
  Serial.printf("Уровень %d, нажатий %d из %d\n", level, tapped, beats);
  for (int i = 0; i < tapped - 1; i++) {
    long got = taps[i + 1] - taps[i];
    Serial.printf("  пауза %d: нужно %d мс, было %ld мс\n", i + 1, gaps[i], got);
  }
}

void levelUp() {
  level++;
  if (beats < MAX_BEATS) {
    beats++;
  }
  needNewRhythm = true;
  rgbLedWrite(RGB_PIN, 0, 30, 0);
  showText("Точно!", "Следующий уровень");
  int melody[3] = {1047, 1319, 1568};
  for (int i = 0; i < 3; i++) {
    tone(BUZZER, melody[i], 120);
    delay(150);
  }
  rgbLedWrite(RGB_PIN, 0, 0, 0);
}

void mistake(int good) {
  lives--;
  rgbLedWrite(RGB_PIN, 30, 0, 0);
  tone(BUZZER, 200, 400);
  showText("Верно " + String(good) + " из " + String(beats - 1), "Жизни: " + String(lives));
  delay(600);
  rgbLedWrite(RGB_PIN, 0, 0, 0);
  if (lives > 0) {
    return;  // the same rhythm will be played again
  }
  delay(1500);
  showText("Игра окончена", "Уровень " + String(level) + ". A = снова");
  waitPress();
  waitRelease();
  beats = START_BEATS;
  lives = LIVES;
  level = 1;
  needNewRhythm = true;
}

void waitPress() {
  while (digitalRead(BTN_A) == HIGH) {
    delay(1);
  }
}

void waitRelease() {
  while (digitalRead(BTN_A) == LOW) {
    delay(1);
  }
  delay(30);  // bounce
}

void showText(String line1, String line2) {
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print(line1);
  oled.setCursorXY(0, 20);
  oled.print(line2);
  oled.update();
}
