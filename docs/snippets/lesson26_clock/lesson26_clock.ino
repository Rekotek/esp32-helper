// Lesson 26: clock from the internet (NTP)
#include <WiFi.h>
#include <GyverOLED.h>
#include <time.h>

#define WIFI_NAME "Class-WiFi"  // classroom network or the teacher's phone hotspot, 2.4 GHz
#define WIFI_PASS "12345678"
#define TZ_INFO "EET-2EEST,M3.5.0/3,M10.5.0/4"  // Latvia: UTC+2, summer UTC+3
#define NTP_SERVER "pool.ntp.org"

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
bool ntpStarted = false;
unsigned long lastDraw = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  oled.init(8, 9);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  Serial.println("Подключаюсь к " WIFI_NAME);
}

void loop() {
  if (!ntpStarted && WiFi.status() == WL_CONNECTED) {
    configTzTime(TZ_INFO, NTP_SERVER);  // from now on the board asks the time server itself
    ntpStarted = true;
    Serial.print("Wi-Fi есть, IP: ");
    Serial.println(WiFi.localIP());
  }
  if (millis() - lastDraw >= 1000) {
    lastDraw = millis();
    drawClock();
  }
}

void drawClock() {
  time_t now = time(nullptr);  // seconds since 1 January 1970
  struct tm t;
  localtime_r(&now, &t);       // seconds -> year, month, day, hours...
  char clock[9];
  strftime(clock, sizeof(clock), "%H:%M:%S", &t);
  char date[11];
  strftime(date, sizeof(date), "%d.%m.%Y", &t);

  oled.clear();
  oled.setScale(2);
  oled.setCursorXY(0, 0);
  oled.print(clock);
  oled.setScale(1);
  oled.setCursorXY(0, 24);
  oled.print(date);
  oled.print(WiFi.status() == WL_CONNECTED ? "  Wi-Fi" : "  нет сети");
  oled.update();

  Serial.printf("%s %s   с 1970 года: %ld с   millis: %lu\n", date, clock, (long)now, millis());
}
