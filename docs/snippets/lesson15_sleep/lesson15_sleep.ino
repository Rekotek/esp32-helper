// Lesson 15: battery weather station with deep sleep
#include <GyverOLED.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

#define BATTERY_PIN 4  // 100k/100k divider, ADC1
#define SLEEP_SECONDS 60  // 60 s in class, 600 or more in real use
#define SHOW_MS 5000

RTC_DATA_ATTR int wakeCount = 0;    // this variable survives deep sleep

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

void setup() {
  wakeCount++;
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

  showData();
  delay(SHOW_MS);
  goToSleep();
}

void loop() {
  // never gets here: after sleep the board starts again from setup()
}

void showData() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  bmp.takeForcedMeasurement();
  float mmHg = bmp.readPressure() / 100.0 * 0.750062;
  int batteryMv = readBatteryMv();

  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print(temp.temperature, 1);
  oled.print("*C ");
  oled.print(humidity.relative_humidity, 0);
  oled.print("% ");
  oled.print(mmHg, 0);
  oled.print("мм");
  oled.setCursorXY(0, 20);
  oled.print("АКБ ");
  oled.print(batteryMv);
  oled.print(" мВ  #");
  oled.print(wakeCount);
  oled.update();
}

// Battery voltage: average of 16 readings, times 2 (voltage divider)
int readBatteryMv() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogReadMilliVolts(BATTERY_PIN);
  }
  return sum / 16 * 2;
}

void goToSleep() {
  oled.setPower(false);  // otherwise the screen stays on and drains the battery all night
  esp_sleep_enable_timer_wakeup(SLEEP_SECONDS * 1000000ULL);  // in microseconds
  esp_deep_sleep_start();
}
