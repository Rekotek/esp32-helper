// Lesson 9: weather station on the OLED with a trend arrow
#include <GyverOLED.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

#define HISTORY_SIZE 6
float history[HISTORY_SIZE];             // pressure, [0] = the oldest
#define SAVE_EVERY 60000  // once a minute
unsigned long lastSave = 0;
unsigned long lastDraw = 0;

void setup() {
  oled.init(8, 9);  // also starts the I2C bus on pins 8 and 9
  aht.begin();
  if (!bmp.begin(0x77)) {
    bmp.begin(0x76);
  }
  float now = readMmHg();
  for (int i = 0; i < HISTORY_SIZE; i++) {
    history[i] = now;  // at the start the history is flat
  }
}

void loop() {
  if (millis() - lastSave > SAVE_EVERY) {
    lastSave = millis();
    saveToHistory(readMmHg());
  }
  if (millis() - lastDraw > 2000) {
    lastDraw = millis();
    drawScreen();
  }
}

float readMmHg() {
  return bmp.readPressure() / 100.0 * 0.750062;
}

void saveToHistory(float value) {
  for (int i = 0; i < HISTORY_SIZE - 1; i++) {
    history[i] = history[i + 1];
  }
  history[HISTORY_SIZE - 1] = value;
}

void drawScreen() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  float mmHg = readMmHg();
  float change = history[HISTORY_SIZE - 1] - history[0];

  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(temp.temperature, 1);
  oled.print("*C  ");          // the font has no degree sign, so we print a star
  oled.print(humidity.relative_humidity, 0);
  oled.print("%");
  oled.setScale(2);
  oled.setCursorXY(0, 14);
  oled.print(mmHg, 0);
  oled.print(" мм");
  drawTrend(change);
  oled.update();
}

// Arrow up, arrow down or a dash in the bottom right corner
void drawTrend(float change) {
  if (change > 0.5) {               // pressure is rising
    oled.line(110, 30, 126, 30);
    oled.line(110, 30, 118, 16);
    oled.line(126, 30, 118, 16);
  } else if (change < -0.5) {       // falling: bad weather coming?
    oled.line(110, 16, 126, 16);
    oled.line(110, 16, 118, 30);
    oled.line(126, 16, 118, 30);
  } else {
    oled.rect(110, 22, 126, 24, OLED_FILL);
  }
}
