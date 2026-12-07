// Lesson 16: project template - states, buttons, a timer and a status screen
// The demo inside is a stopwatch: A = start / stop / again, B = back to the start.
// Replace the bodies of onButtonA(), onButtonB(), onTick() and drawScreen() with your project.
#include <GyverOLED.h>

#define BTN_A 43
#define BTN_B 44
#define BATTERY_PIN 4
#define BATTERY_FULL_MV 4200
#define BATTERY_EMPTY_MV 3300  // replace with the "0 %" measured before lesson 15
#define TICK_MS 200           // how often onTick() runs

#define STATE_IDLE 0
#define STATE_RUN 1
#define STATE_DONE 2

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;

int state = STATE_IDLE;
bool wasA = false;
bool wasB = false;
bool needRedraw = true;       // redraw the OLED only when something has changed
unsigned long lastTick = 0;
unsigned long startedAt = 0;
unsigned long result = 0;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  if (a && !wasA) {
    onButtonA();
  }
  if (b && !wasB) {
    onButtonB();
  }
  wasA = a;
  wasB = b;

  if (millis() - lastTick >= TICK_MS) {
    lastTick = millis();
    onTick();
  }

  if (needRedraw) {
    needRedraw = false;
    drawScreen();  // takes about 50 ms
  }
  delay(10);
}

void onButtonA() {
  if (state == STATE_IDLE) {
    state = STATE_RUN;
    startedAt = millis();
  } else if (state == STATE_RUN) {
    state = STATE_DONE;
    result = millis() - startedAt;
  } else {
    state = STATE_IDLE;
  }
  needRedraw = true;
}

void onButtonB() {
  state = STATE_IDLE;
  needRedraw = true;
}

// Runs every TICK_MS: animations, sensors, timeouts
void onTick() {
  if (state == STATE_RUN) {
    needRedraw = true;
  }
}

void drawScreen() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  if (state == STATE_IDLE) {
    oled.print("Готов. A - старт");
  } else if (state == STATE_RUN) {
    oled.print("Идет... A - стоп");
  } else {
    oled.print("Готово! A - еще");
  }
  oled.setCursorXY(104, 0);
  oled.print(readBatteryPercent());
  oled.print("%");

  oled.setScale(2);
  oled.setCursorXY(0, 16);
  unsigned long shown = state == STATE_RUN ? millis() - startedAt : result;
  if (state == STATE_IDLE) {
    shown = 0;
  }
  oled.print(shown / 1000.0, 1);
  oled.print(" с");
  oled.update();
}

int readBatteryPercent() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogReadMilliVolts(BATTERY_PIN);
  }
  int batteryMv = sum / 16 * 2;  // the divider halves the voltage
  int percent = map(batteryMv, BATTERY_EMPTY_MV, BATTERY_FULL_MV, 0, 100);
  return constrain(percent, 0, 100);
}
