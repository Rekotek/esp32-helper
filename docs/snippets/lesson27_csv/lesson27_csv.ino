// Lesson 27: the diary file in the browser
// The board keeps the diary as in lesson 26 and gives the file to the phone: /log.csv
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <GyverOLED.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <time.h>

#define AP_NAME "Meteo-1"  // your own board number!
#define AP_PASS "12345678"
#define WIFI_NAME "Class-WiFi"  // network with internet, only for the time
#define WIFI_PASS "12345678"
#define TZ_INFO "EET-2EEST,M3.5.0/3,M10.5.0/4"
#define NTP_SERVER "pool.ntp.org"
#define LOG_FILE "/log.csv"
#define WIFI_WAIT_MS 20000  // give up the classroom network after 20 s

WebServer server(80);
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;

bool ntpStarted = false;
bool wifiGaveUp = false;
int lastMin = -1;
int records = 0;
unsigned long lastDraw = 0;

// Declared up front only as a list of the page handlers: the IDE would add them itself
void handleRoot();
void handleLog();

const char PAGE[] = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;font-size:20px;margin:12px}
table{border-collapse:collapse;width:100%}td,th{border-bottom:1px solid #ccc;padding:4px;text-align:right}</style>
</head><body>
<h2>Дневник погоды</h2>
<p id="info">Загружаю...</p>
<table id="t"></table>
<p><a href="/log.csv">Открыть файл log.csv</a></p>
<script>
let started = Date.now();
fetch('/log.csv').then(r => r.text()).then(text => {
  let lines = text.trim().split('\n');
  document.getElementById('info').textContent = 'Строк: ' + lines.length +
    ', байт: ' + text.length + ', загружено за ' + (Date.now() - started) + ' мс';
  let html = '<tr><th>Время</th><th>°C</th><th>%</th><th>мм</th></tr>';
  let last = lines.slice(1).slice(-10).reverse();  // the 10 newest lines, newest first
  for (let line of last) {
    let p = line.trim().split(',');
    html += '<tr><td>' + p[0].slice(11) + '</td><td>' + p[1] + '</td><td>' + p[2] + '</td><td>' + p[3] + '</td></tr>';
  }
  document.getElementById('t').innerHTML = html;
});
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(1000);
  oled.init(8, 9);
  aht.begin();
  if (!bmp.begin(0x77)) {
    bmp.begin(0x76);
  }
  LittleFS.begin(true);
  records = countRecords();
  WiFi.mode(WIFI_AP_STA);  // our own network for the phone + the classroom network for the time
  WiFi.softAP(AP_NAME, AP_PASS);
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  server.on("/", handleRoot);
  server.on("/log.csv", handleLog);
  server.begin();
  Serial.println("Сеть " AP_NAME ", открой http://192.168.4.1");
}

void loop() {
  server.handleClient();
  checkWifi();
  if (timeReady()) {
    struct tm t = nowTm();
    if (t.tm_min != lastMin) {
      lastMin = t.tm_min;
      saveRecord(t);
    }
  }
  if (millis() - lastDraw >= 1000) {
    lastDraw = millis();
    drawScreen();
  }
}

void handleRoot() {
  server.send(200, "text/html", PAGE);
}

// The board does not draw anything: it sends the file as it is
void handleLog() {
  File f = LittleFS.open(LOG_FILE, FILE_READ);
  if (!f) {
    server.send(200, "text/plain", "time,temp,hum,mmHg\n");
    return;
  }
  server.streamFile(f, "text/plain");
  f.close();
}

void checkWifi() {
  if (!ntpStarted && WiFi.status() == WL_CONNECTED) {
    configTzTime(TZ_INFO, NTP_SERVER);
    ntpStarted = true;
    Serial.println("Классная сеть есть, беру время");
  }
  // While the board searches for a network it jumps between channels and the phones fall off
  if (!ntpStarted && !wifiGaveUp && millis() > WIFI_WAIT_MS) {
    WiFi.disconnect();
    wifiGaveUp = true;
    Serial.println("Классной сети нет, работаю без интернета");
  }
}

bool timeReady() {
  return time(nullptr) > 1700000000;
}

struct tm nowTm() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  return t;
}

void saveRecord(struct tm &t) {
  char stamp[17];
  strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M", &t);
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  float mmHg = bmp.readPressure() / 100.0 * 0.750062;
  char line[40];
  snprintf(line, sizeof(line), "%s,%.1f,%.0f,%.1f", stamp, temp.temperature, humidity.relative_humidity, mmHg);
  File f = LittleFS.open(LOG_FILE, FILE_APPEND);
  if (!f) return;
  if (f.size() == 0) {
    f.println("time,temp,hum,mmHg");
  }
  f.println(line);
  f.close();
  records++;
}

int countRecords() {
  File f = LittleFS.open(LOG_FILE, FILE_READ);
  if (!f) return 0;
  int lines = 0;
  uint8_t buf[256];
  while (f.available()) {
    int n = f.read(buf, sizeof(buf));
    for (int i = 0; i < n; i++) {
      if (buf[i] == '\n') lines++;
    }
  }
  f.close();
  return lines > 0 ? lines - 1 : 0;
}

void drawScreen() {
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print(AP_NAME "  ");
  if (timeReady()) {
    struct tm t = nowTm();
    char clock[6];
    strftime(clock, sizeof(clock), "%H:%M", &t);
    oled.print(clock);
  } else {
    oled.print("--:--");
  }
  oled.setCursor(0, 1);
  oled.print("192.168.4.1");
  oled.setCursor(0, 2);
  oled.print("Записей: ");
  oled.print(records);
  oled.setCursor(0, 3);
  oled.print("тел: ");
  oled.print(WiFi.softAPgetStationNum());
  oled.print("  инет: ");
  oled.print(ntpStarted ? "да" : "нет");
  oled.update();
}
