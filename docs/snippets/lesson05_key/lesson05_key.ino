// Lesson 5: answer key - pages switched by button A: voltmeter, light, oscilloscope
#include <GyverOLED.h>

#define POT 1
#define LDR 2
#define BTN_A 43
#define PAGES 3

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;

int page = 0;
bool wasPressed = false;
int samples[128];  // the last 128 measurements, [127] = the newest

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  oled.init(8, 9);
  oled.setScale(1);
}

void loop() {
  bool pressed = digitalRead(BTN_A) == LOW;
  if (pressed && !wasPressed) {
    page++;
    if (page >= PAGES) {
      page = 0;
    }
  }
  wasPressed = pressed;

  int mv = analogReadMilliVolts(POT);
  addSample(mv);

  oled.clear();
  if (page == 0) {
    drawBar("Напряжение: ", mv, " мВ", 3300);
  } else if (page == 1) {
    drawBar("Свет: ", analogRead(LDR), "", 4095);
  } else {
    drawScope();
  }
  oled.update();
  delay(30);
}

// Text in the top line and a bar under it
void drawBar(const char* label, int value, const char* unit, int maxValue) {
  int barWidth = map(value, 0, maxValue, 0, 127);
  oled.setCursorXY(0, 4);
  oled.print(label);
  oled.print(value);
  oled.print(unit);
  oled.rect(0, 20, 127, 31, OLED_STROKE);
  oled.rect(0, 20, barWidth, 31, OLED_FILL);
}

// Shift the array left and put the new value at the end
void addSample(int mv) {
  for (int i = 0; i < 127; i++) {
    samples[i] = samples[i + 1];
  }
  samples[127] = mv;
}

void drawScope() {
  for (int x = 0; x < 128; x++) {
    int y = map(samples[x], 0, 3300, 31, 0);  // 0 V at the bottom
    oled.dot(x, y);
  }
}
