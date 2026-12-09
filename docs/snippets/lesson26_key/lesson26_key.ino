// Lesson 26, key: a record every 5 minutes on the clock, day of week on the screen
// A click - print the diary to the Serial monitor, B click - record now, B hold 1 s - erase the diary
#include <WiFi.h>
#include <LittleFS.h>
#include <GyverOLED.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <time.h>

#define WIFI_NAME "Class-WiFi"
#define WIFI_PASS "12345678"
#define TZ_INFO "EET-2EEST,M3.5.0/3,M10.5.0/4"
#define NTP_SERVER "pool.ntp.org"

#define BTN_A 43
#define BTN_B 44
#define HOLD_MS 1000
#define PRESS_NONE 0
#define PRESS_CLICK 1
#define PRESS_HOLD 2

#define LOG_FILE "/log.csv"
#define LOG_EVERY_MIN 5  // records at :00, :05, :10 ...

struct Button {
  int pin;
  bool down;
  unsigned long pressedAt;
  bool holdDone;
};

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;
Button btnA = {BTN_A, false, 0, false};
Button btnB = {BTN_B, false, 0, false};

bool ntpStarted = false;
int lastMin = -1;       // the minute of the last automatic record
int records = 0;        // lines in the diary
char lastLine[40] = "";
const char* DAYS[] = {"Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"};  // tm_wday: 0 = Sunday
unsigned long lastDraw = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  aht.begin();
  if (!bmp.begin(0x77)) {
    bmp.begin(0x76);
  }
  oled.clear();
  oled.print("Готовлю память...");
  oled.update();
  if (!LittleFS.begin(true)) {  // true: format the memory if it is empty
    Serial.println("LittleFS не запустился");
  }
  records = countRecords();
  Serial.printf("В дневнике записей: %d\n", records);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASS);
}

void loop() {
  if (!ntpStarted && WiFi.status() == WL_CONNECTED) {
    configTzTime(TZ_INFO, NTP_SERVER);
    ntpStarted = true;
  }

  int a = readButton(btnA);
  int b = readButton(btnB);
  if (a == PRESS_CLICK) printLog();
  if (b == PRESS_CLICK) saveRecord();
  if (b == PRESS_HOLD) clearLog();

  if (timeReady()) {
    struct tm t = nowTm();
    if (t.tm_min != lastMin && t.tm_min % LOG_EVERY_MIN == 0) {
      lastMin = t.tm_min;
      saveRecord();
    }
  }

  if (millis() - lastDraw >= 1000) {
    lastDraw = millis();
    drawScreen();
  }
}

// Before the first answer of the time server the board thinks it is 1970
bool timeReady() {
  return time(nullptr) > 1700000000;
}

struct tm nowTm() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  return t;
}

// One line of the diary: 2026-12-10 14:05,21.4,45,756.2
void saveRecord() {
  if (!timeReady()) {
    Serial.println("Время неизвестно, запись не сделана");
    return;
  }
  struct tm t = nowTm();
  char stamp[17];
  strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M", &t);
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  float mmHg = bmp.readPressure() / 100.0 * 0.750062;
  snprintf(lastLine, sizeof(lastLine), "%s,%.1f,%.0f,%.1f",
           stamp, temp.temperature, humidity.relative_humidity, mmHg);

  File f = LittleFS.open(LOG_FILE, FILE_APPEND);  // append to the end, create if missing
  if (!f) {
    Serial.println("Файл не открылся");
    return;
  }
  if (f.size() == 0) {
    f.println("time,temp,hum,mmHg");  // the first line names the columns
  }
  f.println(lastLine);
  f.close();
  records++;
  Serial.println(lastLine);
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
  return lines > 0 ? lines - 1 : 0;  // without the header line
}

void printLog() {
  File f = LittleFS.open(LOG_FILE, FILE_READ);
  if (!f) {
    Serial.println("Дневник пуст");
    return;
  }
  Serial.println("----- " LOG_FILE " -----");
  int bytes = f.size();
  uint8_t buf[256];
  while (f.available()) {
    int n = f.read(buf, sizeof(buf));
    Serial.write(buf, n);
  }
  f.close();
  Serial.printf("----- записей: %d, байт: %d -----\n", records, bytes);
}

void clearLog() {
  LittleFS.remove(LOG_FILE);
  records = 0;
  lastLine[0] = 0;
  Serial.println("Дневник стёрт");
}

void drawScreen() {
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  if (timeReady()) {
    struct tm t = nowTm();
    char clock[15];
    strftime(clock, sizeof(clock), "%d.%m %H:%M:%S", &t);
    oled.print(DAYS[t.tm_wday]);
    oled.print(" ");
    oled.print(clock);
  } else {
    oled.print(WiFi.status() == WL_CONNECTED ? "Жду время..." : "Нет Wi-Fi");
  }
  oled.setCursor(0, 1);
  oled.print(lastLine[0] ? lastLine + 11 : "Записей ещё нет");  // the line without the date
  oled.setCursor(0, 2);
  oled.print("Записей: ");
  oled.print(records);
  oled.setCursor(0, 3);
  oled.print("Занято ");
  oled.print((int)(LittleFS.usedBytes() / 1024));
  oled.print(" из ");
  oled.print((int)(LittleFS.totalBytes() / 1024));
  oled.print(" КБ");
  oled.update();
}

// Click is counted when the button is released, hold - once after HOLD_MS (as in lesson 21)
int readButton(Button &b) {
  bool pressed = digitalRead(b.pin) == LOW;
  if (pressed && !b.down) {
    b.down = true;
    b.pressedAt = millis();
    b.holdDone = false;
  } else if (pressed && !b.holdDone && millis() - b.pressedAt >= HOLD_MS) {
    b.holdDone = true;
    return PRESS_HOLD;
  } else if (!pressed && b.down) {
    b.down = false;
    if (!b.holdDone && millis() - b.pressedAt > 30) return PRESS_CLICK;
  }
  return PRESS_NONE;
}
