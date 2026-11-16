// Lesson 9: answer key - weather station with a pressure graph (button A) and a comfort light
#include <GyverOLED.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

#define BTN_A 43
#define RGB_PIN 48
#define HISTORY_SIZE 6
#define SAVE_EVERY 60000  // once a minute

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

float history[HISTORY_SIZE];  // pressure, [0] = the oldest
unsigned long lastSave = 0;
unsigned long lastDraw = 0;
bool showGraph = false;
bool wasPressed = false;
float tempC = 0;
float humidityPct = 0;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  oled.init(8, 9);
  aht.begin();
  if (!bmp.begin(0x77)) {
    bmp.begin(0x76);
  }
  float now = readMmHg();
  for (int i = 0; i < HISTORY_SIZE; i++) {
    history[i] = now;
  }
  readAht();
  drawScreen();
}

void loop() {
  bool pressed = digitalRead(BTN_A) == LOW;
  if (pressed && !wasPressed) {
    showGraph = !showGraph;
    drawScreen();
  }
  wasPressed = pressed;

  if (millis() - lastSave > SAVE_EVERY) {
    lastSave = millis();
    saveToHistory(readMmHg());
  }
  if (millis() - lastDraw > 2000) {
    lastDraw = millis();
    readAht();
    showComfort();
    drawScreen();
  }
  delay(20);  // also hides button bounce
}

float readMmHg() {
  return bmp.readPressure() / 100.0 * 0.750062;
}

void readAht() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  tempC = temp.temperature;
  humidityPct = humidity.relative_humidity;
}

void saveToHistory(float value) {
  for (int i = 0; i < HISTORY_SIZE - 1; i++) {
    history[i] = history[i + 1];
  }
  history[HISTORY_SIZE - 1] = value;
}

// Green: humidity 40..60 %, otherwise yellow
void showComfort() {
  if (humidityPct >= 40 && humidityPct <= 60) {
    rgbLedWrite(RGB_PIN, 0, 30, 0);
  } else {
    rgbLedWrite(RGB_PIN, 30, 20, 0);
  }
}

void drawScreen() {
  oled.clear();
  if (showGraph) {
    drawGraph();
  } else {
    drawWeather();
  }
  oled.update();
}

void drawWeather() {
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(tempC, 1);
  oled.print("*C  ");
  oled.print(humidityPct, 0);
  oled.print("%");
  oled.setScale(2);
  oled.setCursorXY(0, 14);
  oled.print(readMmHg(), 0);
  oled.print(" мм");
  drawTrend(history[HISTORY_SIZE - 1] - history[0]);
}

void drawTrend(float change) {
  if (change > 0.5) {
    oled.line(110, 30, 126, 30);
    oled.line(110, 30, 118, 16);
    oled.line(126, 30, 118, 16);
  } else if (change < -0.5) {
    oled.line(110, 16, 126, 16);
    oled.line(110, 16, 118, 30);
    oled.line(126, 16, 118, 30);
  } else {
    oled.rect(110, 22, 126, 24, OLED_FILL);
  }
}

// Six bars, from the oldest (left) to the newest (right)
void drawGraph() {
  float lo = history[0];
  float hi = history[0];
  for (int i = 1; i < HISTORY_SIZE; i++) {
    lo = min(lo, history[i]);
    hi = max(hi, history[i]);
  }
  if (hi - lo < 1.0) {  // almost flat: show at least 1 mm of range
    hi = lo + 1.0;
  }
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(lo, 1);
  oled.print(" .. ");
  oled.print(hi, 1);
  oled.print(" мм");
  for (int i = 0; i < HISTORY_SIZE; i++) {
    int h = 2 + (history[i] - lo) / (hi - lo) * 20;  // 2..22 px
    int x = i * 21;
    oled.rect(x, 31 - h, x + 18, 31, OLED_FILL);
  }
}
