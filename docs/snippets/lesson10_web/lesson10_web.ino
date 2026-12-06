// Lesson 10: weather station web page
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

#define AP_NAME "Meteo-1"  // everyone uses their own board number!
#define AP_PASS "12345678"  // at least 8 characters

WebServer server(80);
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
  WiFi.softAP(AP_NAME, AP_PASS);
  Serial.print("Открой в браузере: http://");
  Serial.println(WiFi.softAPIP());
  server.on("/", handleRoot);
  server.begin();
}

void loop() {
  server.handleClient();
}

void handleRoot() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  float mmHg = bmp.readPressure() / 100.0 * 0.750062;

  String page = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  page += "<meta name='viewport' content='width=device-width'>";
  page += "<meta http-equiv='refresh' content='5'>";  // refreshes itself every 5 s
  page += "<style>body{font-family:sans-serif;font-size:28px;text-align:center}</style>";
  page += "</head><body><h1>Метеостанция</h1>";
  page += "<p>Температура: " + String(temp.temperature, 1) + " °C</p>";
  page += "<p>Влажность: " + String(humidity.relative_humidity, 0) + " %</p>";
  page += "<p>Давление: " + String(mmHg, 0) + " мм рт. ст.</p>";
  page += "</body></html>";
  server.send(200, "text/html", page);
}
