// Lesson 11 experiment: which pulse turns the servo to which angle?
#include <ESP32Servo.h>

#define SERVO_PIN 13
#define POT 1

Servo probe;
int lastUs = 0;

void setup() {
  Serial.begin(115200);
  probe.setPeriodHertz(50);
  probe.attach(SERVO_PIN, 500, 2400);
}

void loop() {
  int us = map(analogRead(POT), 0, 4095, 500, 2400);
  if (abs(us - lastUs) >= 20) {  // ignore potentiometer noise, otherwise the servo hums
    lastUs = us;
    probe.writeMicroseconds(us);
    Serial.printf("Импульс %4d мкс  ->  примерно %3d°\n", us, (int)map(us, 500, 2400, 0, 180));
  }
  delay(20);
}
