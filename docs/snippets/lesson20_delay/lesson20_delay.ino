// Lesson 20: experiment - two servos with delay() move only one after another
#include <ESP32Servo.h>

#define BASE_PIN 12
#define SHOULDER_PIN 13
#define BTN_A 43
#define RGB_PIN 48

Servo base;
Servo shoulder;
bool lightOn = false;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  base.setPeriodHertz(50);
  base.attach(BASE_PIN, 500, 2400);
  shoulder.setPeriodHertz(50);
  shoulder.attach(SHOULDER_PIN, 500, 2400);
  base.write(90);
  shoulder.write(90);
  delay(1000);
}

void loop() {
  sweep(base, 90, 150);
  sweep(shoulder, 90, 120);
  sweep(base, 150, 90);
  sweep(shoulder, 120, 90);

  // The button is checked only here, once per whole movement
  if (digitalRead(BTN_A) == LOW) {
    lightOn = !lightOn;
    rgbLedWrite(RGB_PIN, 0, lightOn ? 30 : 0, 0);
    Serial.println("Кнопку A заметил!");
  }
}

// Moves one servo from one angle to another, 1 degree every 15 ms
void sweep(Servo& s, int from, int to) {
  int step = (from < to) ? 1 : -1;
  for (int a = from; a != to; a += step) {
    s.write(a);
    delay(15);
  }
  s.write(to);
}
