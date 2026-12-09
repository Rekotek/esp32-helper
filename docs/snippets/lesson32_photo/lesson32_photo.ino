// Lesson 32: photo from the camera on the phone
// Board: ESP32S3 Dev Module, Flash 16MB, PSRAM: OPI PSRAM, Partition: 16M Flash (3MB APP/9.9MB FATFS)
#include <WiFi.h>
#include <WebServer.h>
#include "esp_camera.h"

#define AP_NAME "Cam-1"  // your board number from the sticker!
#define AP_PASS "12345678"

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

WebServer server(80);

// Declared up front only as a list of the page handlers: the IDE would add them itself
bool initCamera();
void handleRoot();
void handleJpg();
void handleSize();

const char PAGE[] = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;text-align:center;font-size:20px;margin:8px}
img{width:100%;background:#ddd;min-height:150px}
button,select{font-size:22px;padding:8px 16px;margin:6px}</style></head><body>
<h1>Камера</h1>
<img id="photo">
<p><button onclick="shot()">Снимок</button>
<select id="res" onchange="setSize()">
<option value="qvga">320 × 240</option>
<option value="vga" selected>640 × 480</option>
<option value="svga">800 × 600</option>
<option value="hd">1280 × 720</option>
<option value="uxga">1600 × 1200</option>
<option value="qxga">2048 × 1536</option>
</select></p>
<p id="info">Нажми «Снимок»</p>
<script>
let url = null;
function shot() {
  const start = Date.now();
  info.textContent = 'Снимаю...';
  fetch('/jpg').then(r => r.blob()).then(b => {
    if (url) URL.revokeObjectURL(url);
    url = URL.createObjectURL(b);
    photo.src = url;
    info.textContent = Math.round(b.size / 1024) + ' КБ, ' + (Date.now() - start) + ' мс';
  }).catch(() => info.textContent = 'Нет связи с камерой');
}
function setSize() {
  info.textContent = 'Меняю размер...';
  fetch('/size?f=' + res.value).then(() => shot());
}
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(1000);
  if (!initCamera()) {
    return;
  }
  WiFi.softAP(AP_NAME, AP_PASS);
  server.on("/", handleRoot);
  server.on("/jpg", handleJpg);
  server.on("/size", handleSize);
  server.begin();
  Serial.print("Сеть " AP_NAME ", адрес ");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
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
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_QXGA;  // buffers are sized for the largest picture we will ask for
  c.jpeg_quality = 12;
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
    s->set_vflip(s, 1);
  }
  s->set_framesize(s, FRAMESIZE_VGA);
  return true;
}

void handleRoot() {
  server.send(200, "text/html", PAGE);
}

void handleJpg() {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "нет кадра");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "image/jpeg", (const char*)fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

// /size?f=vga
void handleSize() {
  String f = server.arg("f");
  framesize_t size = FRAMESIZE_VGA;
  if (f == "qvga") {
    size = FRAMESIZE_QVGA;
  } else if (f == "svga") {
    size = FRAMESIZE_SVGA;
  } else if (f == "hd") {
    size = FRAMESIZE_HD;
  } else if (f == "uxga") {
    size = FRAMESIZE_UXGA;
  } else if (f == "qxga") {
    size = FRAMESIZE_QXGA;
  }
  sensor_t* s = esp_camera_sensor_get();
  s->set_framesize(s, size);
  for (int i = 0; i < 2; i++) {  // both buffers may still hold frames of the old size
    camera_fb_t* old = esp_camera_fb_get();
    if (old) {
      esp_camera_fb_return(old);
    }
  }
  server.send(200, "text/plain", "ok");
}
