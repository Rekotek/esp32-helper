// Lesson 33, key: the alarm ignores light changes and tells where the motion was
// Board: ESP32S3 Dev Module, Flash 16MB, PSRAM: OPI PSRAM, Partition: 16M Flash (3MB APP/9.9MB FATFS)
#include <WiFi.h>
#include <esp_now.h>
#include "esp_camera.h"

#define CAM_ID 1  // your camera number from the sticker: 1..5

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
#define RGB_PIN 48

#define FRAME_W 160  // QQVGA, one byte of brightness per pixel
#define FRAME_H 120
#define BLOCK 8      // a block is 8 x 8 pixels
#define COLS 20      // FRAME_W / BLOCK
#define ROWS 15      // FRAME_H / BLOCK
#define BLOCKS 300   // COLS * ROWS

#define DIFF_LEVEL 20  // a block changed if its brightness moved by more than this (0..255)
#define MIN_BLOCKS 4   // this many changed blocks = motion
#define LIGHT_BLOCKS 150  // half of the frame changed at once = the light, not a thief
#define FRAME_MS 200   // compare 5 frames per second
#define WARMUP_MS 3000 // the camera adjusts its exposure after start
#define HOLD_MS 3000   // a new alarm not earlier than 3 s after the previous one
#define STATUS_MS 2000 // "all quiet" message, so the receiver knows the camera is alive

#define ZONE_LEFT 0
#define ZONE_CENTER 1
#define ZONE_RIGHT 2
#define ZONE_NONE 3

// Must be the same on the camera and on the receiver
struct CamMsg {
  uint8_t cam;
  uint8_t motion;   // 1 = alarm, 0 = all quiet
  uint8_t zone;     // ZONE_...
  uint16_t blocks;  // changed blocks in this frame
  uint16_t alarms;  // alarms since start
};

const char* ZONE_NAMES[] = {"слева", "в центре", "справа", "неизвестно где"};
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

uint8_t current[BLOCKS];
uint8_t previous[BLOCKS];
bool changed[BLOCKS];
bool havePrevious = false;
bool moving = false;
unsigned long lastFrame = 0;
unsigned long lastAlarm = 0;
unsigned long lastSent = 0;
uint16_t alarms = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  if (!initCamera()) {
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(1);  // the camera and the receiver must be on the same channel
  if (esp_now_init() != ESP_OK) {
    Serial.println("Ошибка ESP-NOW");
  }
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
  Serial.printf("Камера %d охраняет. Не двигайся 3 секунды...\n", CAM_ID);
}

void loop() {
  unsigned long now = millis();
  if (now - lastFrame < FRAME_MS) {
    return;
  }
  lastFrame = now;
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    return;
  }
  if (fb->len == FRAME_W * FRAME_H) {
    shrink(fb->buf);
  }
  esp_camera_fb_return(fb);

  int count = compareBlocks();
  if (!havePrevious || now < WARMUP_MS) {
    havePrevious = true;
    return;
  }
  if (count > LIGHT_BLOCKS) {
    Serial.printf("Изменился свет (%d блоков), это не тревога\n", count);
    return;
  }
  if (count >= MIN_BLOCKS) {
    moving = true;
    rgbLedWrite(RGB_PIN, 40, 0, 0);
    if (alarms == 0 || now - lastAlarm >= HOLD_MS) {
      alarms++;
      lastAlarm = now;
      sendMessage(1, findZone(count), count);
      printMap();
      Serial.printf("Тревога %d: изменилось блоков %d из %d, %s\n", alarms, count, BLOCKS, ZONE_NAMES[findZone(count)]);
    }
  } else {
    if (moving) {
      moving = false;
      rgbLedWrite(RGB_PIN, 0, 0, 0);
      Serial.println("Тихо");
    }
    if (now - lastSent >= STATUS_MS) {
      sendMessage(0, ZONE_NONE, count);
    }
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
  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_GRAYSCALE;  // brightness only, no JPEG: we need the pixels themselves
  c.frame_size = FRAMESIZE_QQVGA;        // 160 x 120 = 19 200 bytes per frame
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) {
    Serial.printf("Камера не запустилась, ошибка 0x%X\n", err);
    return false;
  }
  sensor_t* s = esp_camera_sensor_get();
  if (s->id.PID == OV3660_PID) {
    s->set_vflip(s, 1);  // so that the map in the Serial Monitor is not upside down
  }
  return true;
}

// Average brightness of every 8 x 8 block: 19 200 pixels become 300 numbers
void shrink(const uint8_t* pixels) {
  for (int row = 0; row < ROWS; row++) {
    for (int col = 0; col < COLS; col++) {
      int sum = 0;
      for (int y = 0; y < BLOCK; y++) {
        const uint8_t* line = pixels + (row * BLOCK + y) * FRAME_W + col * BLOCK;
        for (int x = 0; x < BLOCK; x++) {
          sum += line[x];
        }
      }
      current[row * COLS + col] = sum / (BLOCK * BLOCK);
    }
  }
}

// Marks blocks that changed since the previous frame and remembers this frame
int compareBlocks() {
  int count = 0;
  for (int i = 0; i < BLOCKS; i++) {
    changed[i] = abs(current[i] - previous[i]) > DIFF_LEVEL;
    if (changed[i]) {
      count++;
    }
    previous[i] = current[i];
  }
  return count;
}

void printMap() {
  for (int row = 0; row < ROWS; row++) {
    char line[COLS + 1];
    for (int col = 0; col < COLS; col++) {
      line[col] = changed[row * COLS + col] ? '#' : '.';
    }
    line[COLS] = 0;
    Serial.println(line);
  }
}

void sendMessage(uint8_t motion, uint8_t zone, int count) {
  CamMsg msg;
  msg.cam = CAM_ID;
  msg.motion = motion;
  msg.zone = zone;
  msg.blocks = count;
  msg.alarms = alarms;
  esp_now_send(broadcastAddr, (uint8_t*)&msg, sizeof(msg));
  lastSent = millis();
}

// Which third of the frame holds the middle of the changed blocks
uint8_t findZone(int count) {
  if (count == 0) {
    return ZONE_NONE;
  }
  int sumCol = 0;
  for (int i = 0; i < BLOCKS; i++) {
    if (changed[i]) {
      sumCol += i % COLS;
    }
  }
  // average column = sumCol / count; compare without fractions
  if (sumCol * 3 < count * COLS) {
    return ZONE_LEFT;
  }
  if (sumCol * 3 < count * COLS * 2) {
    return ZONE_CENTER;
  }
  return ZONE_RIGHT;
}
