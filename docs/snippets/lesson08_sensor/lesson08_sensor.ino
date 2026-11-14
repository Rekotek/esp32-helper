// Lesson 8, step 2: temperature, humidity, pressure
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(8, 9);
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
  float hpa = bmp.readPressure() / 100.0;  // Pa -> hPa
  float mmHg = hpa * 0.750062;             // hPa -> mmHg
  Serial.printf("%.1f °C  %.0f %%  %.0f мм рт. ст.\n",
                temp.temperature, humidity.relative_humidity, mmHg);
  delay(2000);
}
