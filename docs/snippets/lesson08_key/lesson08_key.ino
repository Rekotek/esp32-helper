// Lesson 8: answer key - two thermometers and a mini station on the OLED
#include <GyverOLED.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

void setup() {
  Serial.begin(115200);
  oled.init(8, 9);  // also starts the I2C bus on pins 8 and 9
  if (!aht.begin()) {
    Serial.println("AHT20 не найден");
  }
  if (!bmp.begin(0x77)) {
    if (!bmp.begin(0x76)) {
      Serial.println("BMP280 не найден");
    }
  }
}

void loop() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  float tempAht = temp.temperature;
  float tempBmp = bmp.readTemperature();
  float diff = tempBmp - tempAht;
  float mmHg = bmp.readPressure() / 100.0 * 0.750062;

  Serial.printf("AHT20: %.1f °C  BMP280: %.1f °C  разница: %+.1f\n", tempAht, tempBmp, diff);

  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print("AHT ");
  oled.print(tempAht, 1);
  oled.print("*C  ");  // the font has no degree sign
  oled.print(humidity.relative_humidity, 0);
  oled.print("%");
  oled.setCursorXY(0, 12);
  oled.print("BMP ");
  oled.print(tempBmp, 1);
  oled.print("*C  ");
  if (diff > 0) {
    oled.print("+");
  }
  oled.print(diff, 1);
  oled.setCursorXY(0, 24);
  oled.print(mmHg, 0);
  oled.print(" мм рт. ст.");
  oled.update();
  delay(2000);
}
