// Lesson 16 experiment: self-test of every module of the course before building the project
#include <Wire.h>
#include <GyverOLED.h>
#include <MD_MAX72xx.h>
#include <ESP32Servo.h>

#define POT_PIN 1
#define LIGHT_PIN 2
#define TOUCH_PIN 3
#define BATTERY_PIN 4
#define LED_RED 5
#define LED_YELLOW 6
#define LED_GREEN 7
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define SERVO_PIN 13
#define BTN_A 43
#define BTN_B 44
#define RGB_PIN 48
#define TEST_SERVO 1        // 0 if a buzzer is on GPIO13 instead of the servo
#define REPORT_EVERY 1000

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);
Servo servo;

int ledPins[3] = {LED_RED, LED_YELLOW, LED_GREEN};
int testStep = 0;
unsigned long lastReport = 0;
bool hasOled = false;
bool hasAht = false;
int bmpAddress = 0;  // 0 = not found

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) {
    pinMode(ledPins[i], OUTPUT);
  }
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);

  oled.init(8, 9);  // also starts I2C on GPIO8/9
  hasOled = found(0x3C);
  hasAht = found(0x38);
  if (found(0x77)) {
    bmpAddress = 0x77;
  } else if (found(0x76)) {
    bmpAddress = 0x76;
  }

  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 1);
  if (TEST_SERVO) {
    servo.setPeriodHertz(50);
    servo.attach(SERVO_PIN, 500, 2400);  // pulse 500..2400 us = 0..180 degrees
  }
}

void loop() {
  if (millis() - lastReport >= REPORT_EVERY) {
    lastReport = millis();
    testStep++;
    blinkOutputs();
    report();
  }
  delay(1);
}

// Every second: next LED, next RGB colour, inverted chessboard, servo to the other side
void blinkOutputs() {
  int k = testStep % 3;
  for (int i = 0; i < 3; i++) {
    digitalWrite(ledPins[i], i == k ? HIGH : LOW);
  }
  rgbLedWrite(RGB_PIN, k == 0 ? 30 : 0, k == 1 ? 30 : 0, k == 2 ? 30 : 0);
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      mx.setPoint(row, col, (row + col + testStep) % 2 == 0);
    }
  }
  if (TEST_SERVO) {
    servo.write(testStep % 2 == 0 ? 60 : 120);
  }
}

void report() {
  int potMv = analogReadMilliVolts(POT_PIN);
  int lightMv = analogReadMilliVolts(LIGHT_PIN);
  uint32_t touchValue = touchRead(TOUCH_PIN);
  int batteryMv = analogReadMilliVolts(BATTERY_PIN) * 2;
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;

  Serial.printf("OLED %s | AHT20 %s | BMP280 %s\n",
                hasOled ? "есть" : "НЕТ", hasAht ? "есть" : "НЕТ",
                bmpAddress == 0x77 ? "0x77" : (bmpAddress == 0x76 ? "0x76" : "НЕТ"));
  Serial.printf("пот %d мВ | свет %d мВ | тач %lu | АКБ %d мВ | A %d | B %d\n",
                potMv, lightMv, (unsigned long)touchValue, batteryMv, a, b);

  if (!hasOled) {
    return;
  }
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print("OLED+ ");
  oled.print(hasAht ? "AHT+ " : "AHT- ");
  oled.print(bmpAddress != 0 ? "BMP+" : "BMP-");
  oled.setCursorXY(0, 8);
  oled.print("Пот ");
  oled.print(potMv);
  oled.print(" Свет ");
  oled.print(lightMv);
  oled.setCursorXY(0, 16);
  oled.print("Тач ");
  oled.print(touchValue);
  oled.print(" АКБ ");
  oled.print(batteryMv);
  oled.setCursorXY(0, 24);
  oled.print("Кнопки A:");
  oled.print(a ? 1 : 0);
  oled.print(" B:");
  oled.print(b ? 1 : 0);
  oled.update();
}

// An I2C device answers its address with an ACK: endTransmission() returns 0
bool found(int address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}
