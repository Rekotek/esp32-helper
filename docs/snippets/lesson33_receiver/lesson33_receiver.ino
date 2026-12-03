// Lesson 33: alarm receiver on the SuperMini. Shows messages from YOUR camera
// A - reset the alarm counter
#include <WiFi.h>
#include <esp_now.h>
#include <GyverOLED.h>

#define CAM_ID 1  // number of YOUR camera: the receiver ignores the others
#define LED_RED 5
#define BTN_A 43
#define RGB_PIN 48

#define ALARM_SHOW_MS 3000  // how long the LED blinks after an alarm
#define BLINK_MS 200
#define LOST_MS 5000        // no message this long = no link with the camera
#define DRAW_MS 500

#define ZONE_NONE 3

// Must be the same on the camera and on the receiver
struct CamMsg {
  uint8_t cam;
  uint8_t motion;   // 1 = alarm, 0 = all quiet
  uint8_t zone;     // 0 left, 1 centre, 2 right, 3 unknown
  uint16_t blocks;  // changed blocks in this frame
  uint16_t alarms;  // alarms since start
};

const char* ZONE_NAMES[] = {"слева", "в центре", "справа", ""};
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;

volatile bool gotMessage = false;
CamMsg incoming;
int alarmCount = 0;
uint8_t lastZone = ZONE_NONE;
bool everHeard = false;
unsigned long lastHeard = 0;
unsigned long lastAlarm = 0;
unsigned long lastDraw = 0;
bool aDown = false;

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(LED_RED, OUTPUT);
  pinMode(BTN_A, INPUT_PULLUP);
  oled.init(8, 9);
  Wire.setClock(400000);
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(1);  // the camera sends on channel 1
  if (esp_now_init() != ESP_OK) {
    Serial.println("Ошибка ESP-NOW");
  }
  esp_now_register_recv_cb(onReceive);
  Serial.printf("Жду камеру %d\n", CAM_ID);
}

void loop() {
  unsigned long now = millis();
  if (gotMessage) {
    gotMessage = false;
    handleMessage(now);
  }
  bool down = digitalRead(BTN_A) == LOW;
  if (down && !aDown) {
    alarmCount = 0;
    lastDraw = 0;
  }
  aDown = down;

  bool alarmOn = alarmCount > 0 && now - lastAlarm < ALARM_SHOW_MS;
  bool blinkOn = alarmOn && (now - lastAlarm) / BLINK_MS % 2 == 0;
  digitalWrite(LED_RED, blinkOn ? HIGH : LOW);
  bool linkOk = everHeard && now - lastHeard < LOST_MS;
  if (alarmOn) {
    rgbLedWrite(RGB_PIN, blinkOn ? 40 : 0, 0, 0);
  } else {
    rgbLedWrite(RGB_PIN, 0, linkOk ? 10 : 0, 0);
  }

  if (now - lastDraw >= DRAW_MS) {
    lastDraw = now;
    draw(now, alarmOn, linkOk);
  }
}

void handleMessage(unsigned long now) {
  if (incoming.cam != CAM_ID) {
    return;
  }
  everHeard = true;
  lastHeard = now;
  if (incoming.motion) {
    alarmCount++;
    lastAlarm = now;
    lastZone = incoming.zone;
    lastDraw = 0;
    Serial.printf("Тревога от камеры %d: блоков %d %s\n", incoming.cam, incoming.blocks, ZONE_NAMES[min((int)incoming.zone, ZONE_NONE)]);
  }
}

void draw(unsigned long now, bool alarmOn, bool linkOk) {
  char line[48];
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  snprintf(line, sizeof(line), "Камера %d", CAM_ID);
  oled.print(line);
  oled.setCursorXY(0, 8);
  if (!linkOk) {
    oled.print("Нет связи с камерой");
  } else if (alarmOn) {
    oled.print("ДВИЖЕНИЕ!");
  } else {
    oled.print("Тихо");
  }
  oled.setCursorXY(0, 16);
  snprintf(line, sizeof(line), "Тревог: %d", alarmCount);
  oled.print(line);
  oled.setCursorXY(0, 24);
  if (alarmCount > 0) {
    snprintf(line, sizeof(line), "%lu с назад %s", (now - lastAlarm) / 1000, ZONE_NAMES[min((int)lastZone, ZONE_NONE)]);
    oled.print(line);
  }
  oled.update();
}

// Called automatically when a message arrives. Only copy it and set the flag!
void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(CamMsg)) {
    return;
  }
  memcpy(&incoming, data, sizeof(CamMsg));
  gotMessage = true;
}
