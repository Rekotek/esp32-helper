# Шпаргалка API arduino-esp32 3.x

Короткие рабочие фрагменты для ядра 3.3.x. Номера выводов — для SuperMini/DevKitC; на CAM-плате сверяйтесь со [свободными GPIO](/board/pinout?board=cam).

## Миграция 2.x → 3.x

Если скетч из интернета не компилируется — чаще всего он написан под 2.x.

| Было (2.x)                                             | Стало (3.x)                               |
|--------------------------------------------------------|-------------------------------------------|
| `ledcSetup(ch, freq, bits)` + `ledcAttachPin(pin, ch)` | `ledcAttach(pin, freq, bits)`             |
| `ledcWrite(ch, duty)`                                  | `ledcWrite(pin, duty)` — по номеру вывода |
| `ledcDetachPin(pin)`                                   | `ledcDetach(pin)`                         |
| `timerBegin(num, divider, up)`                         | `timerBegin(frequencyHz)`                 |
| `timerAttachInterrupt(t, fn, edge)`                    | `timerAttachInterrupt(t, fn)`             |
| `timerAlarmWrite` + `timerAlarmEnable`                 | `timerAlarm(t, ticks, autoreload, count)` |
| `neopixelWrite(pin, r, g, b)`                          | `rgbLedWrite(pin, r, g, b)`               |
| Колбэк ESP-NOW `(const uint8_t *mac, …)`               | `(const esp_now_recv_info_t *info, …)`    |

## GPIO и прерывания

```cpp
const int LED = 2;
const int BTN = 4;
volatile bool pressed = false;

// Interrupt handler: keep it short and in IRAM
void IRAM_ATTR onButton() {
  pressed = true;
}

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(BTN, INPUT_PULLUP);  // button between the pin and GND
  attachInterrupt(digitalPinToInterrupt(BTN), onButton, FALLING);
}

void loop() {
  if (pressed) {
    pressed = false;
    digitalWrite(LED, !digitalRead(LED));
  }
}
```

Внутренние подтяжки около 45 кОм: `INPUT_PULLUP`, `INPUT_PULLDOWN`. Для длинных проводов лучше внешний резистор 10 кОм.

## Встроенный RGB-светодиод

```cpp
const int RGB = 48;  // SuperMini and CAM; DevKitC v1.1: 38

void setup() {
  rgbLedWrite(RGB, 0, 0, 0);  // off
}

void loop() {
  rgbLedWrite(RGB, 20, 0, 0); delay(300);  // red, 20 of 255 so it does not blind
  rgbLedWrite(RGB, 0, 20, 0); delay(300);  // green
  rgbLedWrite(RGB, 0, 0, 20); delay(300);  // blue
}
```

`digitalWrite(48, HIGH)` с WS2812 не работает. Если красный и зелёный перепутаны — у клона другой порядок цветов, поменяйте аргументы местами.

## ADC: аналоговый вход

```cpp
const int POT = 1;  // ADC1 works with Wi-Fi on

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);        // 0…4095
  analogSetAttenuation(ADC_11db);  // range up to about 2.9-3.1 V
}

void loop() {
  int raw = analogRead(POT);
  int mv  = analogReadMilliVolts(POT);  // calibrated millivolts
  Serial.printf("raw=%d  U=%d мВ\n", raw, mv);
  delay(200);
}
```

| Аттенюация  | Примерный диапазон           |
|-------------|------------------------------|
| `ADC_0db`   | до ~0,95 В                   |
| `ADC_2_5db` | до ~1,25 В                   |
| `ADC_6db`   | до ~1,75 В                   |
| `ADC_11db`  | до ~2,9–3,1 В (по умолчанию) |

Шкала нелинейна у краёв: около 0 и около максимума показания «залипают». Для точных измерений используйте `analogReadMilliVolts()` и держите сигнал в середине диапазона.

## PWM (LEDC) и analogWrite

```cpp
const int LED = 2;

void setup() {
  ledcAttach(LED, 5000, 8);  // pin, 5 kHz, 8-bit resolution (0..255)
}

void loop() {
  for (int d = 0; d <= 255; d++) { ledcWrite(LED, d); delay(4); }
  for (int d = 255; d >= 0; d--) { ledcWrite(LED, d); delay(4); }
}
```

Звук на пьезо: `ledcAttach(BUZ, 2000, 8); ledcWriteTone(BUZ, 440);`, тишина — `ledcWriteTone(BUZ, 0)`. `analogWrite(pin, 0…255)` тоже работает — внутри это LEDC.

Предел: частота × 2^(бит) ≤ 80 МГц. Например, 20 кГц → максимум 12 бит.

## Серво (ESP32Servo)

Библиотека **ESP32Servo** версии 3.x (для ядра 3.x). Питание серво — отдельное, земля общая.

```cpp
#include <ESP32Servo.h>

Servo arm;
const int SERVO_PIN = 13;

void setup() {
  arm.setPeriodHertz(50);             // standard 50 Hz
  arm.attach(SERVO_PIN, 500, 2400);   // min/max pulse in us (SG90/MG90S)
}

void loop() {
  arm.write(0);   delay(800);
  arm.write(90);  delay(800);
  arm.write(180); delay(800);
}
```

Если серво упирается и гудит на краях — сузьте диапазон, например `attach(pin, 600, 2300)`. Для 8+ серво удобнее драйвер PCA9685 по I2C.

## I2C

```cpp
#include <Wire.h>

const int SDA_PIN = 8, SCL_PIN = 9;  // CAM board: other free pins, e.g. 41/42

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);  // 400 kHz; use 100000 with long wires

  // Bus scanner
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) Serial.printf("Найдено устройство: 0x%02X\n", a);
  }
}

void loop() {}
```

Второй контроллер: `Wire1.begin(sda, scl)`. На CAM-плате `Wire1` может конфликтовать с шиной SCCB камеры — используйте `Wire`.

| Устройство                   | Адрес                |
|------------------------------|----------------------|
| OLED SSD1306 128×32 / 128×64 | `0x3C` (иногда 0x3D) |
| BMP280 / BME280              | `0x76` или `0x77`    |
| AHT20 / AHT10                | `0x38`               |
| PCA9685                      | `0x40`               |
| MPU6050                      | `0x68`               |
| BH1750                       | `0x23`               |

## SPI

```cpp
#include <SPI.h>

// SCK, MISO, MOSI, SS: any free pins
SPI.begin(12, 13, 11, 10);
SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
digitalWrite(10, LOW);
uint8_t r = SPI.transfer(0x9F);
digitalWrite(10, HIGH);
SPI.endTransaction();
```

## UART

```cpp
// Serial: USB (with USB CDC On Boot = Enabled) or UART0 (43/44)
// Serial1: any pins
Serial1.begin(9600, SERIAL_8N1, 18, 17);  // RX = 18, TX = 17
Serial1.println("привет");
if (Serial1.available()) Serial.write(Serial1.read());
```

При USB CDC On Boot = Enabled сообщения `Serial` идут в USB, а UART0 (43/44) остаётся для `Serial0`.

## Touch

```cpp
const int TOUCH = 4;  // GPIO1–14

void setup() { Serial.begin(115200); }

void loop() {
  uint32_t v = touchRead(TOUCH);  // on the S3 the value RISES when touched
  Serial.println(v);
  delay(100);
}
```

Порог подбирайте по факту: запишите значение без касания и с касанием, возьмите середину.

## Таймер с прерыванием

```cpp
hw_timer_t *timer = nullptr;
volatile uint32_t ticks = 0;

void IRAM_ATTR onTimer() { ticks++; }

void setup() {
  Serial.begin(115200);
  timer = timerBegin(1000000);              // 1 MHz tick rate (1 tick = 1 us)
  timerAttachInterrupt(timer, &onTimer);
  timerAlarm(timer, 500000, true, 0);       // every 0.5 s, forever
}

void loop() {
  Serial.println(ticks);
  delay(1000);
}
```

Для большинства задач в курсе хватает `millis()`; аппаратный таймер нужен для точных интервалов.

## Deep sleep

```cpp
#include "driver/rtc_io.h"

RTC_DATA_ATTR int bootCount = 0;  // survives deep sleep, but not a power cycle
const gpio_num_t WAKE_BTN = GPIO_NUM_4;  // RTC GPIO 0-21 only

void setup() {
  Serial.begin(115200);
  delay(1000);
  bootCount++;
  Serial.printf("Пробуждение №%d, причина: %d\n", bootCount, esp_sleep_get_wakeup_cause());

  // ... measure, send ...

  esp_sleep_enable_timer_wakeup(60ULL * 1000000);  // in 60 s
  esp_sleep_enable_ext0_wakeup(WAKE_BTN, 0);       // or on a press (LOW)
  rtc_gpio_pullup_en(WAKE_BTN);                    // pull-up that works during sleep
  rtc_gpio_pulldown_dis(WAKE_BTN);
  esp_deep_sleep_start();
}

void loop() {}
```

С нативным USB порт исчезает на время сна — прошивать удобнее через BOOT+RESET. Чип во сне берёт ~7–8 мкА, но у платы есть стабилизатор и светодиоды: реальное потребление SuperMini во сне измеряйте мультиметром.

## Wi-Fi: подключение к роутеру

```cpp
#include <WiFi.h>

const char *SSID = "MyWiFi";
const char *PASS = "password";

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASS);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // helps SuperMini boards with a weak antenna
  Serial.print("Подключение");
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
    delay(300); Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("\nIP: %s, RSSI: %d дБм\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
  else
    Serial.println("\nНе удалось. Сеть 2,4 ГГц? Пароль верный?");
}

void loop() {}
```

## Wi-Fi: своя точка доступа + веб-страница

```cpp
#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);
const int RGB = 48;

void handleRoot() {
  server.send(200, "text/html; charset=utf-8",
    "<meta name=viewport content='width=device-width'>"
    "<h2>ESP32-S3</h2>"
    "<a href='/on'>Вкл</a> | <a href='/off'>Выкл</a>");
}

void setup() {
  WiFi.softAP("S3-robot-1", "12345678", 6);  // name, password (8+ chars), channel 1/6/11
  server.on("/", handleRoot);
  server.on("/on",  [] { rgbLedWrite(RGB, 0, 30, 0); handleRoot(); });
  server.on("/off", [] { rgbLedWrite(RGB, 0, 0, 0);  handleRoot(); });
  server.begin();
}

void loop() { server.handleClient(); }
```

Подключитесь к сети «S3-robot-1» и откройте `http://192.168.4.1`. В классе — разные имена сетей и разные каналы (1, 6, 11).

## ESP-NOW: плата ↔ плата без роутера

Удобно для пультов и игр: задержка единицы миллисекунд, роутер не нужен.

```cpp
#include <WiFi.h>
#include <esp_now.h>

uint8_t BROADCAST[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};  // broadcast to everyone on the channel

// Receive callback: core 3.x signature
void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  Serial.printf("От %02X:%02X:%02X:%02X:%02X:%02X: %.*s\n",
    info->src_addr[0], info->src_addr[1], info->src_addr[2],
    info->src_addr[3], info->src_addr[4], info->src_addr[5], len, (const char *)data);
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onRecv);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST, 6);
  peer.channel = 0;     // current channel
  peer.encrypt = false;
  esp_now_add_peer(&peer);
}

void loop() {
  const char msg[] = "ping";
  esp_now_send(BROADCAST, (const uint8_t *)msg, sizeof(msg) - 1);
  delay(1000);
}
```

## Preferences: сохранить настройки во flash

```cpp
#include <Preferences.h>

Preferences prefs;

void setup() {
  Serial.begin(115200);
  prefs.begin("app", false);              // namespace, false = read-write
  int boots = prefs.getInt("boots", 0);   // 0 is the default value
  prefs.putInt("boots", boots + 1);
  prefs.end();
  Serial.printf("Включений: %d\n", boots + 1);
}

void loop() {}
```

## Два ядра: задача FreeRTOS

```cpp
// Blink on core 0 while loop() runs on core 1
void blinkTask(void *) {
  pinMode(2, OUTPUT);
  for (;;) {
    digitalWrite(2, !digitalRead(2));
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

void setup() {
  xTaskCreatePinnedToCore(blinkTask, "blink", 2048, nullptr, 1, nullptr, 0);
}

void loop() { /* основная логика */ }
```

## Bluetooth LE

- Только BLE 5, классического Bluetooth (SPP, A2DP) нет — «BluetoothSerial» на S3 не работает.
- Встроенная библиотека `BLEDevice.h` (Bluedroid) — тяжёлая. Легче и быстрее — **NimBLE-Arduino** 2.x.
- iOS видит BLE-устройства без сопряжения: проверка через nRF Connect или LightBlue.
- Из браузера (Chrome/Edge) — Web Bluetooth; Safari его не поддерживает.

## PSRAM

```cpp
// Large buffer goes to PSRAM, not the main heap
uint8_t *buf = (uint8_t *)ps_malloc(1024 * 1024);  // 1 MB
if (!buf) Serial.println("PSRAM недоступна — проверьте настройку PSRAM");
Serial.printf("PSRAM свободно: %u КБ\n", ESP.getFreePsram() / 1024);
```

Ядро arduino-esp32 3.3.x. Полный справочник API — [docs.espressif.com](https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries.html).
