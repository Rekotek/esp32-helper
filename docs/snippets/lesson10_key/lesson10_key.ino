// Lesson 10: answer key - web page with light level and a "Blink" button
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>

#define AP_NAME "Meteo-1"  // your own board number!
#define AP_PASS "12345678"
#define AP_CHANNEL 1       // boards 1..4 can take channels 1, 6, 11, 1
#define LDR 2              // ADC1, so it works together with Wi-Fi
#define RGB_PIN 48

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
  WiFi.softAP(AP_NAME, AP_PASS, AP_CHANNEL);
  Serial.print("Сеть ");
  Serial.print(AP_NAME);
  Serial.print(", открой http://");
  Serial.println(WiFi.softAPIP());
  server.on("/", handleRoot);
  server.on("/blink", handleBlink);
  server.begin();
}

void loop() {
  server.handleClient();
}

void handleRoot() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  float mmHg = bmp.readPressure() / 100.0 * 0.750062;
  int light = map(analogRead(LDR), 0, 4095, 0, 100);

  String page = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  page += "<meta name='viewport' content='width=device-width'>";
  page += "<meta http-equiv='refresh' content='5'>";
  page += "<style>body{font-family:sans-serif;font-size:28px;text-align:center}";
  page += "a{display:inline-block;padding:16px 32px;background:#2F6FB0;color:white;border-radius:12px;text-decoration:none}</style>";
  page += "</head><body><h1>" + String(AP_NAME) + "</h1>";  // shows which board answered
  page += "<p>Температура: " + String(temp.temperature, 1) + " °C</p>";
  page += "<p>Влажность: " + String(humidity.relative_humidity, 0) + " %</p>";
  page += "<p>Давление: " + String(mmHg, 0) + " мм рт. ст.</p>";
  page += "<p>Освещённость: " + String(light) + " %</p>";
  page += "<p><a href='/blink'>Помигать</a></p>";
  page += "</body></html>";
  server.send(200, "text/html", page);
}

void handleBlink() {
  for (int i = 0; i < 3; i++) {
    rgbLedWrite(RGB_PIN, 0, 0, 40);
    delay(200);
    rgbLedWrite(RGB_PIN, 0, 0, 0);
    delay(200);
  }
  server.sendHeader("Location", "/");  // go back to the main page
  server.send(303);
}
