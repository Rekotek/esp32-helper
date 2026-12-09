// Lesson 35 example project: "Smart parking 2.0", the gate board (SuperMini)
// The camera at the entrance runs lesson33_key (or lesson33_alarm) with the same CAM_ID.
// Motion at the entrance = a car: the gate opens if there is a free place.
// A = open by hand (no counting), B = a car has left.
#include <WiFi.h>
#include <esp_now.h>
#include <GyverOLED.h>
#include <ESP32Servo.h>
#include <Adafruit_NeoPixel.h>
#include <Preferences.h>

#define CAM_ID 1            // the number of OUR camera
#define RADIO_CHANNEL 1
#define PLACES 8            // one LED of the strip per place

#define BTN_A 43
#define BTN_B 44
#define SERVO_PIN 13
#define STRIP_PIN 12
#define BUZZER_PIN 10
#define BUZZER_CHANNEL 6    // own LEDC channel: on the S3 ESP32Servo uses MCPWM, LEDC from channel 0 only as a fallback
#define RGB_PIN 48

#define ANGLE_CLOSED 0
#define ANGLE_OPEN 90
#define STEP_MS 15          // one degree per 15 ms: 90 degrees in 1.4 s
#define OPEN_MS 4000        // stays open 4 s after the last car signal
#define LOST_MS 5000
#define NOTICE_MS 3000
#define BLINK_MS 200
#define DRAW_MS 200
#define BUTTON_MS 20        // read buttons every 20 ms: longer than contact bounce

// The contract from lesson 33: the same fields in the same order
struct CamMsg {
  uint8_t cam;
  uint8_t motion;
  uint8_t zone;
  uint16_t blocks;
  uint16_t alarms;
};

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Servo gate;
Adafruit_NeoPixel strip(PLACES, STRIP_PIN, NEO_GRB + NEO_KHZ800);
Preferences prefs;

// Two mailboxes: a "quiet" letter must not overwrite an alarm
volatile bool gotAlarm = false;
volatile bool gotQuiet = false;
CamMsg alarmBox;

int cars = 0;
int angle = ANGLE_CLOSED;
int target = ANGLE_CLOSED;
unsigned long lastStep = 0;
unsigned long openUntil = 0;
unsigned long lastHeard = 0;
bool camOk = false;
unsigned long blinkUntil = 0;
unsigned long blinkFrame = 0;
unsigned long toneUntil = 0;
const char* notice = "";
unsigned long noticeUntil = 0;
bool wasA = false;
bool wasB = false;
unsigned long lastButtons = 0;
bool needRedraw = true;
bool needStrip = true;
unsigned long lastDraw = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);

  prefs.begin("parking", false);
  cars = constrain(prefs.getInt("cars", 0), 0, PLACES);

  gate.setPeriodHertz(50);
  gate.attach(SERVO_PIN, 500, 2400);
  gate.write(angle);
  ledcAttachChannel(BUZZER_PIN, 2000, 10, BUZZER_CHANNEL);
  strip.begin();
  strip.setBrightness(40);
  oled.init(8, 9);
  Wire.setClock(400000);

  WiFi.mode(WIFI_STA);
  WiFi.setChannel(RADIO_CHANNEL);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Ошибка ESP-NOW");
  }
  esp_now_register_recv_cb(onReceive);
  rgbLedWrite(RGB_PIN, 20, 0, 0);
  Serial.printf("Парковка: камера %d, занято %d из %d\n", CAM_ID, cars, PLACES);
}

void loop() {
  unsigned long now = millis();

  if (now - lastButtons >= BUTTON_MS) {
    lastButtons = now;
    bool a = digitalRead(BTN_A) == LOW;
    bool b = digitalRead(BTN_B) == LOW;
    if (a && !wasA) {
      openGate("Открыто вручную");
    }
    if (b && !wasB) {
      carLeft();
    }
    wasA = a;
    wasB = b;
  }

  if (gotQuiet) {
    gotQuiet = false;
    lastHeard = now;
  }
  if (gotAlarm) {
    gotAlarm = false;
    lastHeard = now;
    Serial.printf("Камера: движение, блоков %d\n", alarmBox.blocks);
    carArrived();
  }

  bool ok = lastHeard > 0 && now - lastHeard < LOST_MS;
  if (ok != camOk) {
    camOk = ok;
    rgbLedWrite(RGB_PIN, ok ? 0 : 20, ok ? 8 : 0, 0);
    Serial.println(ok ? "Камера на связи" : "Нет связи с камерой");
    needRedraw = true;
  }

  if (target == ANGLE_OPEN && now >= openUntil) {
    target = ANGLE_CLOSED;
    needRedraw = true;
  }
  moveGate(now);

  if (toneUntil > 0 && now >= toneUntil) {
    toneUntil = 0;
    ledcWriteTone(BUZZER_PIN, 0);
  }
  if (noticeUntil > 0 && now >= noticeUntil) {
    noticeUntil = 0;
    needRedraw = true;
  }
  if (blinkUntil > 0) {
    if (now >= blinkUntil) {
      blinkUntil = 0;
      needStrip = true;
    } else if (now / BLINK_MS != blinkFrame) {
      blinkFrame = now / BLINK_MS;  // the blinking frame changes by itself
      needStrip = true;
    }
  }
  if (needStrip) {
    needStrip = false;
    drawStrip(now);
  }
  if (needRedraw && now - lastDraw >= DRAW_MS) {
    lastDraw = now;
    needRedraw = false;
    drawScreen();
  }
  delay(1);
}

void carArrived() {
  if (target == ANGLE_OPEN) {
    openUntil = millis() + OPEN_MS;  // the same car is still passing
    return;
  }
  if (cars >= PLACES) {
    showNotice("Мест нет!");
    beep(150, 700);
    blinkUntil = millis() + 6 * BLINK_MS;
    return;
  }
  cars++;
  saveCars();
  beep(1047, 150);
  openGate("Добро пожаловать!");
}

void carLeft() {
  if (cars == 0) {
    return;
  }
  cars--;
  saveCars();
  beep(523, 100);
  showNotice("Машина уехала");
}

void openGate(const char* text) {
  target = ANGLE_OPEN;
  openUntil = millis() + OPEN_MS;
  showNotice(text);
}

// Smooth movement: one degree per STEP_MS, without delay()
void moveGate(unsigned long now) {
  if (angle == target || now - lastStep < STEP_MS) {
    return;
  }
  lastStep = now;
  angle += angle < target ? 1 : -1;
  gate.write(angle);
  if (angle == target) {
    needRedraw = true;
  }
}

void saveCars() {
  prefs.putInt("cars", cars);
  needStrip = true;
  needRedraw = true;
}

void showNotice(const char* text) {
  notice = text;
  noticeUntil = millis() + NOTICE_MS;
  Serial.println(text);
  needRedraw = true;
}

void beep(int freq, int ms) {
  ledcWriteTone(BUZZER_PIN, freq);
  toneUntil = millis() + ms;
}

// One LED per place: red = taken, green = free; "no places" = red blinking
void drawStrip(unsigned long now) {
  bool blinkOff = blinkUntil > 0 && (now / BLINK_MS) % 2 == 1;
  for (int i = 0; i < PLACES; i++) {
    if (blinkOff) {
      strip.setPixelColor(i, 0);
    } else if (i < cars) {
      strip.setPixelColor(i, strip.Color(255, 0, 0));
    } else {
      strip.setPixelColor(i, strip.Color(0, 255, 0));
    }
  }
  strip.show();
}

void drawScreen() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.printf("Парковка 2.0 кам %d", CAM_ID);
  oled.setCursorXY(0, 8);
  oled.printf("Свободно: %d из %d", PLACES - cars, PLACES);
  oled.setCursorXY(0, 16);
  oled.print("Шлагбаум: ");
  if (angle != target) {
    oled.print("едет");
  } else {
    oled.print(angle == ANGLE_OPEN ? "открыт" : "закрыт");
  }
  oled.setCursorXY(0, 24);
  if (noticeUntil > 0) {
    oled.print(notice);
  } else {
    oled.print(camOk ? "Камера на связи" : "Нет связи с камерой");
  }
  oled.update();
}

// Runs in the Wi-Fi task: only copy the letter and set the flag
void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(CamMsg)) {
    return;
  }
  CamMsg m;
  memcpy(&m, data, sizeof(CamMsg));
  if (m.cam != CAM_ID) {
    return;  // another camera
  }
  if (m.motion == 1) {
    alarmBox = m;
    gotAlarm = true;
  } else {
    gotQuiet = true;
  }
}
