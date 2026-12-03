# Камера: CAM-плата N16R8

OV2640 или OV3660 на шлейфе 24 pin, microSD в режиме SD_MMC 1-bit. Библиотека esp32-camera уже входит в ядро.

В курсе камера — модуль 14, уроки 32–33: [скетчи и настройки платы](/sketches/m14).

Распиновка ниже — схема `CAMERA_MODEL_ESP32S3_EYE`, которую используют Freenove-совместимые CAM-платы на WROOM-1-N16R8. Если камера не инициализируется, сверьте с документацией продавца.

## Выводы камеры и SD

| Сигнал     | GPIO   | Сигнал     | GPIO           |
|------------|--------|------------|----------------|
| XCLK       | 15     | Y9 (D7)    | 16             |
| SIOD (SDA) | 4      | Y8 (D6)    | 17             |
| SIOC (SCL) | 5      | Y7 (D5)    | 18             |
| VSYNC      | 6      | Y6 (D4)    | 12             |
| HREF       | 7      | Y5 (D3)    | 10             |
| PCLK       | 13     | Y4 (D2)    | 8              |
| PWDN       | — (−1) | Y3 (D1)    | 9              |
| RESET      | — (−1) | Y2 (D0)    | 11             |
| **SD CMD** | 38     | **SD CLK** | 39             |
| **SD D0**  | 40     | RGB LED    | 48 (проверьте) |

Свободно для своей периферии: **1, 2, 14, 21, 41, 42, 47** (+ 38–40, если SD не нужна). Подробно — на [карте выводов](/board/pinout?board=cam).

## Настройки Arduino IDE

- Board: ESP32S3 Dev Module, Flash 16MB, **PSRAM: OPI PSRAM** — без PSRAM камера работает только в крошечном разрешении или не работает вовсе.
- Partition Scheme: «16M Flash (3MB APP/9.9MB FATFS)» или «Huge APP» — пример CameraWebServer не влезает в разделы по умолчанию для 4 МБ.

## Быстрый старт: CameraWebServer

1.  File → Examples → ESP32 → Camera → **CameraWebServer**.
2.  В файле `board_config.h` (в старых версиях — в основном .ino) оставьте только `#define CAMERA_MODEL_ESP32S3_EYE`.
3.  Впишите SSID и пароль Wi-Fi 2,4 ГГц, прошейте, откройте IP из Serial Monitor.

## Минимальная инициализация

```cpp
#include "esp_camera.h"

bool initCamera() {
  camera_config_t c = {};
  c.pin_pwdn     = -1;
  c.pin_reset    = -1;
  c.pin_xclk     = 15;
  c.pin_sccb_sda = 4;
  c.pin_sccb_scl = 5;
  c.pin_d7 = 16; c.pin_d6 = 17; c.pin_d5 = 18; c.pin_d4 = 12;
  c.pin_d3 = 10; c.pin_d2 = 8;  c.pin_d1 = 9;  c.pin_d0 = 11;
  c.pin_vsync = 6;
  c.pin_href  = 7;
  c.pin_pclk  = 13;

  c.xclk_freq_hz = 20000000;           // 20 MHz
  c.ledc_timer   = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size   = FRAMESIZE_VGA;      // 640×480
  c.jpeg_quality = 12;                 // 0-63, lower = better and bigger
  c.fb_count     = 2;                  // two buffers = smoother stream
  c.fb_location  = CAMERA_FB_IN_PSRAM;
  c.grab_mode    = CAMERA_GRAB_LATEST; // always the latest frame

  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) {
    Serial.printf("Ошибка камеры 0x%x\n", err);
    return false;
  }
  sensor_t *s = esp_camera_sensor_get();
  if (s->id.PID == OV3660_PID) {       // OV3660 image is often upside down
    s->set_vflip(s, 1);
  }
  return true;
}
```

## Снимок по HTTP

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include "esp_camera.h"

WebServer server(80);
// ... initCamera() from the example above ...

void handleJpg() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) { server.send(500, "text/plain", "нет кадра"); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "image/jpeg", (const char *)fb->buf, fb->len);
  esp_camera_fb_return(fb);  // always return the buffer
}

void setup() {
  Serial.begin(115200);
  initCamera();
  WiFi.begin("MyWiFi", "password");
  while (WiFi.status() != WL_CONNECTED) delay(300);
  Serial.printf("Снимок: http://%s/jpg\n", WiFi.localIP().toString().c_str());
  server.on("/jpg", handleJpg);
  server.begin();
}

void loop() { server.handleClient(); }
```

## Сохранение на microSD

```cpp
#include "SD_MMC.h"

bool initSD() {
  SD_MMC.setPins(39, 38, 40);                 // CLK, CMD, D0
  if (!SD_MMC.begin("/sdcard", true)) {       // true = 1-bit mode
    Serial.println("SD не найдена");
    return false;
  }
  Serial.printf("SD: %llu МБ\n", SD_MMC.cardSize() / (1024 * 1024));
  return true;
}

void savePhoto(int n) {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return;
  File f = SD_MMC.open("/photo" + String(n) + ".jpg", FILE_WRITE);
  if (f) { f.write(fb->buf, fb->len); f.close(); }
  esp_camera_fb_return(fb);
}
```

Карта — FAT32, до 32 ГБ надёжнее всего.

## Разрешения

| frame_size        | Размер    | Комментарий                      |
|-------------------|-----------|----------------------------------|
| `FRAMESIZE_QQVGA` | 160×120   | для распознавания цвета/движения |
| `FRAMESIZE_QVGA`  | 320×240   | быстрый поток, жесты             |
| `FRAMESIZE_VGA`   | 640×480   | баланс по умолчанию              |
| `FRAMESIZE_SVGA`  | 800×600   |                                  |
| `FRAMESIZE_HD`    | 1280×720  |                                  |
| `FRAMESIZE_UXGA`  | 1600×1200 | максимум OV2640                  |
| `FRAMESIZE_QXGA`  | 2048×1536 | максимум OV3660                  |

Частота кадров по Wi-Fi зависит от разрешения, качества JPEG и сигнала: для плавного потока начинайте с QVGA/VGA.

## Подсказки

- **Шлейф**: вставлен ровно и до упора, защёлка закрыта. Перекос шлейфа или неверная модель пинов — частые причины ошибки `0x105` (камера не найдена).
- **Нагрев**: камера и модуль греются при долгом потоке — это нормально в пределах «тёплый на ощупь».
- **LEDC**: камера использует `LEDC_TIMER_0 / LEDC_CHANNEL_0` для XCLK. Если одновременно нужен PWM (серво, светодиоды), инициализируйте камеру первой.
- **Пины 8/9** заняты камерой, поэтому I2C для датчиков — на других выводах (например, 41/42), через `Wire`.
- **Питание**: камера + Wi-Fi — используйте нормальный USB-порт или 5 В от 1 А.

Библиотека: [espressif/esp32-camera](https://github.com/espressif/esp32-camera) (входит в arduino-esp32 3.x).
