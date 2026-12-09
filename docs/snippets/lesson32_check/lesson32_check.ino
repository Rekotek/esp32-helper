// Lesson 32: does the CAM board see its PSRAM and its camera?
// Board: ESP32S3 Dev Module, Flash 16MB, PSRAM: OPI PSRAM, Partition: 16M Flash (3MB APP/9.9MB FATFS)
#include "esp_camera.h"

// Camera wiring of the CAM N16R8 board (same as CAMERA_MODEL_ESP32S3_EYE)
#define CAM_PIN_XCLK 15
#define CAM_PIN_SIOD 4
#define CAM_PIN_SIOC 5
#define CAM_PIN_D7 16
#define CAM_PIN_D6 17
#define CAM_PIN_D5 18
#define CAM_PIN_D4 12
#define CAM_PIN_D3 10
#define CAM_PIN_D2 8
#define CAM_PIN_D1 9
#define CAM_PIN_D0 11
#define CAM_PIN_VSYNC 6
#define CAM_PIN_HREF 7
#define CAM_PIN_PCLK 13

#define SHOT_EVERY_MS 2000

bool cameraOk = false;
unsigned long lastShot = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Проверка CAM-платы");
  Serial.printf("Обычная память: %lu КБ\n", (unsigned long)(ESP.getHeapSize() / 1024));
  if (!psramFound()) {
    Serial.println("PSRAM не найдена! Tools -> PSRAM: OPI PSRAM");
    return;
  }
  Serial.printf("PSRAM: %lu КБ\n", (unsigned long)(ESP.getPsramSize() / 1024));
  cameraOk = initCamera();
  if (!cameraOk) {
    return;
  }
  sensor_t* s = esp_camera_sensor_get();
  Serial.printf("Камера: %s (код 0x%X)\n", sensorName(s->id.PID), s->id.PID);
  Serial.printf("PSRAM свободно: %lu КБ\n", (unsigned long)(ESP.getFreePsram() / 1024));
  Serial.println("Закрой объектив пальцем и посмотри на размер снимка");
}

void loop() {
  if (!cameraOk) {
    return;
  }
  if (millis() - lastShot >= SHOT_EVERY_MS) {
    lastShot = millis();
    takeShot();
  }
}

bool initCamera() {
  camera_config_t c = {};
  c.pin_pwdn = -1;
  c.pin_reset = -1;
  c.pin_xclk = CAM_PIN_XCLK;
  c.pin_sccb_sda = CAM_PIN_SIOD;
  c.pin_sccb_scl = CAM_PIN_SIOC;
  c.pin_d7 = CAM_PIN_D7;
  c.pin_d6 = CAM_PIN_D6;
  c.pin_d5 = CAM_PIN_D5;
  c.pin_d4 = CAM_PIN_D4;
  c.pin_d3 = CAM_PIN_D3;
  c.pin_d2 = CAM_PIN_D2;
  c.pin_d1 = CAM_PIN_D1;
  c.pin_d0 = CAM_PIN_D0;
  c.pin_vsync = CAM_PIN_VSYNC;
  c.pin_href = CAM_PIN_HREF;
  c.pin_pclk = CAM_PIN_PCLK;
  c.xclk_freq_hz = 20000000;  // 20 MHz clock for the sensor
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_VGA;  // 640 x 480
  c.jpeg_quality = 12;           // 0..63, smaller = better picture and bigger file
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) {
    Serial.printf("Камера не запустилась, ошибка 0x%X\n", err);
    Serial.println("Проверь шлейф и настройки платы");
    return false;
  }
  sensor_t* s = esp_camera_sensor_get();
  if (s->id.PID == OV3660_PID) {
    s->set_vflip(s, 1);  // OV3660 gives an upside-down picture on these boards
  }
  return true;
}

void takeShot() {
  unsigned long start = millis();
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Нет кадра");
    return;
  }
  unsigned long took = millis() - start;
  Serial.printf("Снимок %u x %u: %u байт (%u КБ), %lu мс\n", fb->width, fb->height, fb->len, fb->len / 1024, took);
  esp_camera_fb_return(fb);  // always give the buffer back, or the next shot never comes
}

const char* sensorName(uint16_t pid) {
  if (pid == OV3660_PID) {
    return "OV3660";
  }
  if (pid == OV2640_PID) {
    return "OV2640";
  }
  if (pid == OV5640_PID) {
    return "OV5640";
  }
  return "неизвестная";
}
