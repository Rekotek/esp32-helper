// Lesson 8 experiment: breathe on the sensor and watch the Serial Plotter
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(8, 9);
  aht.begin();
  if (!bmp.begin(0x77)) {
    bmp.begin(0x76);
  }
}

void loop() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  // The plotter draws every "name:value" pair as its own line; names without spaces
  Serial.printf("Humidity:%.1f,T_AHT20:%.2f,T_BMP280:%.2f\n",
                humidity.relative_humidity, temp.temperature, bmp.readTemperature());
  delay(500);
}
