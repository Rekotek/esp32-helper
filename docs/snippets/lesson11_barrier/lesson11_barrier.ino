// Lesson 11: servo barrier with smooth movement
#include <ESP32Servo.h>

#define SERVO_PIN 13
#define BTN_A 43
#define LED_RED 5
#define LED_GREEN 7
#define CLOSED 0  // "closed" angle
#define OPEN 90  // "open" angle

Servo gate;
int angle = CLOSED;     // where the barrier is now
int target = CLOSED;    // where it is going
unsigned long lastStep = 0;
unsigned long lastPress = 0;
bool wasPressed = false;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  gate.setPeriodHertz(50);              // standard 50 Hz for servos
  gate.attach(SERVO_PIN, 500, 2400);    // pulse 500..2400 us = 0..180 degrees
  gate.write(angle);
  updateLights();
}

void loop() {
  bool pressed = digitalRead(BTN_A) == LOW;
  if (pressed && !wasPressed && millis() - lastPress > 200) {
    lastPress = millis();
    if (target == CLOSED) {
      target = OPEN;
    } else {
      target = CLOSED;
    }
  }
  wasPressed = pressed;

  if (angle != target && millis() - lastStep > 15) {
    lastStep = millis();
    moveOneStep();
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

// Green only when the barrier is fully open
void updateLights() {
  if (angle == OPEN) {
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_RED, LOW);
  } else {
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_RED, HIGH);
  }
}
