// Lesson 15: answer key - sleeping weather station with battery percent and touch wake-up
#include <GyverOLED.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

#define BATTERY_PIN 4               // 100k/100k divider, ADC1
#define TOUCH_PIN 3                 // foil pad from lesson 4
#define TOUCH_WAKE_THRESHOLD 5000   // rise of touchRead() that wakes the board: measure yours!
#define SLEEP_SECONDS 60            // 60 s in class, 600 or more in real use
#define SHOW_MS 5000
#define BATTERY_FULL_MV 4200
#define BATTERY_EMPTY_MV 3300       // the "0 %" measured on your board

RTC_DATA_ATTR int wakeCount = 0;    // this variable survives deep sleep

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

void setup() {
  wakeCount++;
  bool byTouch = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TOUCHPAD;

  oled.init(8, 9);
  aht.begin();
  if (!bmp.begin(0x77)) {
    bmp.begin(0x76);
  }
  // Forced mode: the sensor measures only on request and sleeps in between
  bmp.setSampling(Adafruit_BMP280::MODE_FORCED,
                  Adafruit_BMP280::SAMPLING_X2,
                  Adafruit_BMP280::SAMPLING_X16,
                  Adafruit_BMP280::FILTER_OFF,
                  Adafruit_BMP280::STANDBY_MS_1);

  showData(byTouch);
  delay(SHOW_MS);
  goToSleep();
}

void loop() {
  // never gets here: after sleep the board starts again from setup()
}

void showData(bool byTouch) {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  bmp.takeForcedMeasurement();
  float mmHg = bmp.readPressure() / 100.0 * 0.750062;
  int percent = readBatteryPercent();

  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 4);
  oled.print(temp.temperature, 1);
  oled.print("*C ");
  oled.print(humidity.relative_humidity, 0);
  oled.print("% ");
  oled.print(mmHg, 0);
  oled.print("мм");

  drawBattery(percent);
  oled.setCursorXY(18, 22);
  oled.print(percent);
  oled.print("% #");
  oled.print(wakeCount);
  oled.print(byTouch ? " касание" : " таймер");
  oled.update();
}

// Battery icon 14x9 at the bottom left, filled in proportion to the charge
void drawBattery(int percent) {
  oled.rect(0, 21, 13, 29, OLED_STROKE);
  oled.rect(14, 23, 15, 27, OLED_FILL);
  int fill = percent * 10 / 100;
  if (fill > 0) {
    oled.rect(2, 23, 1 + fill, 27, OLED_FILL);
  }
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

void goToSleep() {
  oled.setPower(false);  // otherwise the screen stays on and drains the battery
  esp_sleep_enable_timer_wakeup(SLEEP_SECONDS * 1000000ULL);  // in microseconds
  touchSleepWakeUpEnable(TOUCH_PIN, TOUCH_WAKE_THRESHOLD);  // on the S3 only one touch pad can wake
  esp_deep_sleep_start();
}
