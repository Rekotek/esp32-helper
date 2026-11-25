// Lesson 11: answer key - barrier with a manual mode (button B) and an automatic mode (light sensor)
#include <ESP32Servo.h>

#define SERVO_PIN 13
#define BTN_A 43
#define BTN_B 44
#define POT 1
#define LDR 2
#define LED_RED 5
#define LED_YELLOW 6
#define LED_GREEN 7
#define CLOSED 0
#define OPEN 90
#define HOLD_OPEN_MS 3000

Servo gate;
int angle = CLOSED;
int target = CLOSED;
bool manualMode = false;
bool wasA = false;
bool wasB = false;
unsigned long lastStep = 0;
unsigned long carSeenAt = 0;  // 0 = no car
int darkLevel = 0;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  gate.setPeriodHertz(50);
  gate.attach(SERVO_PIN, 500, 2400);
  gate.write(angle);
  delay(200);
  darkLevel = analogRead(LDR) / 2;  // a hand over the sensor makes it at least 2 times darker
  updateLights();
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;

  if (b && !wasB) {
    manualMode = !manualMode;
    digitalWrite(LED_YELLOW, manualMode);
  }

  if (manualMode) {
    int wanted = map(analogRead(POT), 0, 4095, CLOSED, OPEN);
    if (abs(wanted - target) >= 2) {  // ignore potentiometer noise
      target = wanted;
    }
  } else {
    if (a && !wasA) {
      if (target == CLOSED) {
        target = OPEN;
      } else {
        target = CLOSED;
      }
    }
    checkCar();
  }
  wasA = a;
  wasB = b;

  if (angle != target && millis() - lastStep > 15) {
    lastStep = millis();
    moveOneStep();
  }
  delay(10);  // also hides button bounce
}

// A car (a hand) covers the light sensor: open, close 3 s after it has gone
void checkCar() {
  if (analogRead(LDR) < darkLevel) {
    target = OPEN;
    carSeenAt = millis();
  } else if (carSeenAt > 0 && millis() - carSeenAt > HOLD_OPEN_MS) {
    target = CLOSED;
    carSeenAt = 0;
  }
}

void moveOneStep() {
  if (angle < target) {
    angle++;
  } else {
    angle--;
  }
  gate.write(angle);
  updateLights();
}

void updateLights() {
  digitalWrite(LED_GREEN, angle == OPEN);
  digitalWrite(LED_RED, angle != OPEN);
}
