// Lesson 27, key: buttons for temperature / humidity / pressure, min and max with their time
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <GyverOLED.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <time.h>
#include <sys/time.h>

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
void handleNow();
void handleSetTime();

const char PAGE[] = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;font-size:20px;margin:12px}
canvas{width:100%;border:1px solid #ccc}button{font-size:20px;padding:8px}</style>
</head><body>
<h2>Метеостанция</h2>
<p id="now">Спрашиваю плату...</p>
<canvas id="c" width="600" height="300"></canvas>
<p><button onclick="show(1)">°C</button> <button onclick="show(2)">%</button> <button onclick="show(3)">мм</button></p>
<p id="minmax"></p>
<p><button onclick="load()">Обновить</button> <button onclick="demo()">Пример за сутки</button></p>
<p id="info"></p>
<script>
const DAY = 24 * 3600 * 1000;  // a day in milliseconds
let data = [];   // rows: [time in ms, temp, hum, mmHg]
let col = 3;     // which column we draw: 1 = temp, 2 = hum, 3 = mmHg
let isDemo = false;
const NAMES = ['', 'Температура, °C', 'Влажность, %', 'Давление, мм рт. ст.'];

function show(n) {
  col = n;
  draw(isDemo ? 'Пример: ' + NAMES[col] : NAMES[col]);
}

function load() {
  isDemo = false;
  fetch('/now').then(r => r.text()).then(text => {
    let v = text.split(' ');  // "1 37 21.4 45 756.2": time ok, records, temp, hum, mmHg
    document.getElementById('now').textContent = v[2] + ' °C   ' + v[3] + ' %   ' + v[4] + ' мм';
    if (v[0] == '0') {
      fetch('/settime?t=' + Math.round(Date.now() / 1000));  // the board has no time: give it ours
    }
    return fetch('/log.csv');
  }).then(r => r.text()).then(text => {
    data = parse(text);
    draw(NAMES[col]);
  });
}

function parse(text) {
  let rows = [];
  for (let line of text.trim().split('\n').slice(1)) {  // without the header line
    let p = line.trim().split(',');
    let t = new Date(p[0].replace(' ', 'T')).getTime();
    rows.push([t, Number(p[1]), Number(p[2]), Number(p[3])]);
  }
  return rows;
}

function draw(title) {
  let c = document.getElementById('c');
  let g = c.getContext('2d');
  let W = c.width, H = c.height;
  let left = 84, right = 10, top = 44, bottom = 34;  // room for the labels
  g.clearRect(0, 0, W, H);
  g.font = '24px sans-serif';
  g.fillStyle = '#14213D';
  g.fillText(title, left, 28);
  if (data.length < 2) {
    document.getElementById('minmax').textContent = '';
    g.fillText('Пока мало записей', left, H / 2);
    return;
  }
  let end = data[data.length - 1][0];
  let rows = data.filter(r => r[0] > end - DAY);  // only the last 24 hours
  let start = rows[0][0];
  let values = rows.map(r => r[col]);
  let lo = Math.min(...values);
  let hi = Math.max(...values);
  if (hi - lo < 1) {  // almost flat: do not stretch the noise over the whole height
    lo -= 0.5;
    hi += 0.5;
  }
  // like map() on the board: time -> x, value -> y (y grows downwards!)
  function x(t) { return left + (t - start) / (end - start) * (W - left - right); }
  function y(v) { return H - bottom - (v - lo) / (hi - lo) * (H - bottom - top); }

  g.strokeStyle = '#999';
  g.lineWidth = 1;
  g.beginPath();
  g.moveTo(left, top);
  g.lineTo(left, H - bottom);
  g.lineTo(W - right, H - bottom);
  g.stroke();
  g.fillText(hi.toFixed(1), 4, y(hi) + 7);
  g.fillText(lo.toFixed(1), 4, y(lo) + 7);
  g.fillText(hhmm(start), left, H - 6);
  g.fillText(hhmm(end), W - right - 66, H - 6);

  g.strokeStyle = '#2F6FB0';
  g.lineWidth = 3;
  g.beginPath();
  for (let i = 0; i < rows.length; i++) {
    if (i == 0) g.moveTo(x(rows[i][0]), y(rows[i][col]));
    else g.lineTo(x(rows[i][0]), y(rows[i][col]));
  }
  g.stroke();

  let iMax = values.indexOf(Math.max(...values));
  let iMin = values.indexOf(Math.min(...values));
  g.fillStyle = '#D9772B';
  for (let i of [iMax, iMin]) {
    g.beginPath();
    g.arc(x(rows[i][0]), y(values[i]), 7, 0, 2 * Math.PI);
    g.fill();
  }
  document.getElementById('minmax').textContent =
    'Макс ' + values[iMax] + ' в ' + hhmm(rows[iMax][0]) + ' · Мин ' + values[iMin] + ' в ' + hhmm(rows[iMin][0]);
  document.getElementById('info').textContent = 'Точек на графике: ' + rows.length + ', всего записей: ' + data.length;
}

function hhmm(t) {
  return new Date(t).toTimeString().slice(0, 5);
}

// Made-up data for a whole day, to see the chart before the diary grows
function demo() {
  isDemo = true;
  data = [];
  let now = Date.now();
  for (let i = 0; i < 1440; i++) {
    let p = 752 + 3 * Math.sin(i / 230) - i / 400 + (Math.random() - 0.5) * 0.3;
    p = Math.round(p * 10) / 10;
    data.push([now - (1440 - i) * 60000, 20 + 2 * Math.sin(i / 230), 45, p]);
  }
  draw('Пример: ' + NAMES[col]);
}

load();
setInterval(() => { if (!isDemo) load(); }, 60000);  // a new record appears once a minute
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
  setenv("TZ", TZ_INFO, 1);  // the time zone is needed even without the internet
  tzset();
  LittleFS.begin(true);
  records = countRecords();
  WiFi.mode(WIFI_AP_STA);  // our own network for the phone + the classroom network for the time
  WiFi.softAP(AP_NAME, AP_PASS);
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  server.on("/", handleRoot);
  server.on("/log.csv", handleLog);
  server.on("/now", handleNow);
  server.on("/settime", handleSetTime);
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

// One line of numbers: time known (1/0), records, temp, hum, mmHg
void handleNow() {
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  float mmHg = bmp.readPressure() / 100.0 * 0.750062;
  char answer[48];
  snprintf(answer, sizeof(answer), "%d %d %.1f %.0f %.1f", timeReady() ? 1 : 0, records,
           temp.temperature, humidity.relative_humidity, mmHg);
  server.send(200, "text/plain", answer);
}

// Without the internet the page gives the board the phone's time: /settime?t=seconds since 1970
void handleSetTime() {
  if (!timeReady() && server.hasArg("t")) {
    struct timeval tv = {(time_t)server.arg("t").toInt(), 0};
    settimeofday(&tv, nullptr);
    Serial.println("Время взято с телефона");
  }
  server.send(200, "text/plain", "ok");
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
