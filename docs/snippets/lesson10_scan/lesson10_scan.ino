// Lesson 10 experiment: which Wi-Fi networks can the board hear?
#include <WiFi.h>

void setup() {
  Serial.begin(115200);
  delay(1000);
  WiFi.mode(WIFI_STA);
}

void loop() {
  Serial.println("Ищу сети...");
  int count = WiFi.scanNetworks();
  for (int i = 0; i < count; i++) {
    int rssi = WiFi.RSSI(i);  // dBm: closer to 0 = stronger
    Serial.printf("%2d. %-24s канал %2d  %4d дБм  ", i + 1, WiFi.SSID(i).c_str(), (int)WiFi.channel(i), rssi);
    if (rssi > -50) {
      Serial.print("отлично");
    } else if (rssi > -70) {
      Serial.print("хорошо");
    } else {
      Serial.print("слабо");
    }
    if (WiFi.SSID(i).startsWith("Meteo")) {
      Serial.print("  <- метеостанция");
    }
    Serial.println();
  }
  if (count == 0) {
    Serial.println("Сетей не видно");
  }
  WiFi.scanDelete();
  Serial.println();
  delay(5000);
}
