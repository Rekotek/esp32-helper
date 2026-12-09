// Lesson 35: pair project template - link, states, buttons, timer, screen
// The demo inside is a doorbell: A rings the partner's buzzer,
// the potentiometer shows up on the partner's screen.
// Replace the bodies of the on...() functions and drawScreen() with your project.
#include <WiFi.h>
#include <esp_now.h>
#include <GyverOLED.h>

#define VERSION "v1"        // raise it with every saved step: v2, v3...
#define PAIR_ID 1           // YOUR PAIR NUMBER: the same on both boards
#define MY_ROLE 1           // 1 on one board, 2 on the other
#define RADIO_CHANNEL 1

#define BTN_A 43
#define BTN_B 44
#define POT_PIN 1
#define BATTERY_PIN 4
#define BUZZER_PIN 10
#define BUZZER_CHANNEL 6    // own LEDC channel: on the S3 ESP32Servo uses MCPWM, LEDC from channel 0 only as a fallback
#define RGB_PIN 48
#define BATTERY_FULL_MV 4200
#define BATTERY_EMPTY_MV 3300  // replace with the "0 %" measured before lesson 15

#define TICK_MS 200
#define HELLO_MS 1000
#define LOST_MS 3000
#define RETRY_MS 300
#define MAX_TRIES 5
#define STATE_MS 200
#define STATE_REFRESH_MS 1000
#define STATE_STEP 3
#define DRAW_MS 200
#define BUTTON_MS 20        // read buttons every 20 ms: longer than contact bounce

#define KIND_HELLO 0
#define KIND_EVENT 1
#define KIND_ACK 2
#define KIND_STATE 3
#define KINDS 4

// Events of YOUR contract: the value of a KIND_EVENT letter
#define EV_BELL 1

#define STATE_IDLE 0
#define STATE_RINGING 1

struct PairMsg {
  uint8_t pair;
  uint8_t from;
  uint8_t kind;
  uint8_t seq;
  int16_t value;
  int16_t extra;
};

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

volatile bool gotKind[KINDS];
PairMsg box[KINDS];

int state = STATE_IDLE;
bool wasA = false;
bool wasB = false;
unsigned long lastButtons = 0;
bool needRedraw = true;
unsigned long lastTick = 0;
unsigned long lastDraw = 0;

uint8_t mySeq = 0;
bool waitingAck = false;
PairMsg pending;
int tries = 0;
unsigned long lastTry = 0;
bool heardSeq = false;
uint8_t lastSeq = 0;
unsigned long lastHello = 0;
unsigned long lastHeard = 0;
bool partnerOk = false;
int myState = -100;
unsigned long lastState = 0;
unsigned long toneUntil = 0;

// Project data
int rings = 0;
int partnerPot = -1;
unsigned long ringingSince = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  ledcAttachChannel(BUZZER_PIN, 2000, 10, BUZZER_CHANNEL);
  oled.init(8, 9);
  Wire.setClock(400000);
  startRadio();
  Serial.printf("Проект пары %d, плата %d, версия %s\n", PAIR_ID, MY_ROLE, VERSION);
}

void loop() {
  unsigned long now = millis();
  if (now - lastButtons >= BUTTON_MS) {
    lastButtons = now;
    readButtons();
  }
  serviceRadio(now);

  if (toneUntil > 0 && now >= toneUntil) {
    toneUntil = 0;
    ledcWriteTone(BUZZER_PIN, 0);
  }
  if (now - lastTick >= TICK_MS) {
    lastTick = now;
    onTick();
  }
  if (needRedraw && now - lastDraw >= DRAW_MS) {
    lastDraw = now;
    needRedraw = false;
    drawScreen();
  }
  delay(1);
}

// ===== Your project: what happens on buttons, letters and the timer =====

void onButtonA() {
  if (sendEvent(EV_BELL, 0)) {
    Serial.println("Звоню другу");
  }
}

void onButtonB() {
  state = STATE_IDLE;
  needRedraw = true;
}

void onEvent(int16_t value, int16_t extra) {
  if (value == EV_BELL) {
    rings++;
    state = STATE_RINGING;
    ringingSince = millis();
    beep(1047, 300);
    needRedraw = true;
  }
}

// What I tell the partner all the time (here: my potentiometer, %)
int16_t myStateValue() {
  return readPotPercent();
}

// Comes about once a second even if nothing changed
void onPartnerState(int16_t value) {
  if (value != partnerPot) {
    partnerPot = value;
    needRedraw = true;
  }
}

void onLinkChanged(bool ok) {
  Serial.println(ok ? "Друг на связи" : "Нет связи с другом");
  rgbLedWrite(RGB_PIN, ok ? 0 : 20, ok ? 8 : 0, 0);
  needRedraw = true;
}

void onSendFailed() {
  Serial.println("Событие не дошло");
  beep(150, 300);
}

void onTick() {
  if (state == STATE_RINGING && millis() - ringingSince >= 3000) {
    state = STATE_IDLE;
    needRedraw = true;
  }
}

void drawScreen() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.printf("Пара %d.%d %s ", PAIR_ID, MY_ROLE, VERSION);
  oled.print(partnerOk ? "ок" : "--");
  oled.setCursorXY(104, 0);
  oled.print(readBatteryPercent());
  oled.print("%");
  oled.setCursorXY(0, 8);
  oled.print(state == STATE_RINGING ? "Звонит друг!" : "A - позвонить");
  oled.setCursorXY(0, 16);
  oled.printf("Звонков: %d", rings);
  oled.setCursorXY(0, 24);
  if (partnerPot >= 0) {
    oled.printf("Пот друга: %d%%", partnerPot);
  }
  oled.update();
}

// ===== Helpers: usually no need to change =====

void readButtons() {
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  if (a && !wasA) {
    onButtonA();
  }
  if (b && !wasB) {
    onButtonB();
  }
  wasA = a;
  wasB = b;
}

void beep(int freq, int ms) {
  ledcWriteTone(BUZZER_PIN, freq);
  toneUntil = millis() + ms;
}

int readPotPercent() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(POT_PIN);
  }
  return sum / 16 * 100 / 4095;
}

int readBatteryPercent() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogReadMilliVolts(BATTERY_PIN);
  }
  int batteryMv = sum / 16 * 2;  // the divider halves the voltage
  int percent = map(batteryMv, BATTERY_EMPTY_MV, BATTERY_FULL_MV, 0, 100);
  return constrain(percent, 0, 100);
}

void startRadio() {
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(RADIO_CHANNEL);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Ошибка ESP-NOW");
  }
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
  mySeq = random(1, 250);
  rgbLedWrite(RGB_PIN, 20, 0, 0);
}

// Returns false if the previous event is still on the way
bool sendEvent(int16_t value, int16_t extra) {
  if (waitingAck) {
    return false;
  }
  mySeq++;
  pending.pair = PAIR_ID;
  pending.from = MY_ROLE;
  pending.kind = KIND_EVENT;
  pending.seq = mySeq;
  pending.value = value;
  pending.extra = extra;
  waitingAck = true;
  tries = 0;
  sendTry();
  return true;
}

void sendTry() {
  tries++;
  lastTry = millis();
  esp_now_send(broadcastAddr, (uint8_t*)&pending, sizeof(pending));
}

void sendMessage(uint8_t kind, uint8_t seq, int16_t value) {
  PairMsg m;
  m.pair = PAIR_ID;
  m.from = MY_ROLE;
  m.kind = kind;
  m.seq = seq;
  m.value = value;
  m.extra = 0;
  esp_now_send(broadcastAddr, (uint8_t*)&m, sizeof(m));
}

void serviceRadio(unsigned long now) {
  for (int k = 0; k < KINDS; k++) {
    if (gotKind[k]) {
      gotKind[k] = false;
      handleMessage(box[k]);
    }
  }
  if (waitingAck && now - lastTry >= RETRY_MS) {
    if (tries >= MAX_TRIES) {
      waitingAck = false;
      onSendFailed();
    } else {
      sendTry();
    }
  }
  if (now - lastState >= STATE_MS) {
    int16_t v = myStateValue();
    if (abs(v - myState) >= STATE_STEP || now - lastState >= STATE_REFRESH_MS) {
      myState = v;
      lastState = now;
      sendMessage(KIND_STATE, 0, v);
    }
  }
  if (now - lastHello >= HELLO_MS) {
    lastHello = now;
    sendMessage(KIND_HELLO, 0, 0);
  }
  bool ok = lastHeard > 0 && now - lastHeard < LOST_MS;
  if (ok != partnerOk) {
    partnerOk = ok;
    onLinkChanged(ok);
  }
}

void handleMessage(PairMsg m) {
  if (m.pair != PAIR_ID || m.from == MY_ROLE) {
    return;
  }
  lastHeard = millis();
  if (m.kind == KIND_EVENT) {
    sendMessage(KIND_ACK, m.seq, 0);
    if (heardSeq && m.seq == lastSeq) {
      return;  // a repeat: our ACK was lost, the event is already done
    }
    heardSeq = true;
    lastSeq = m.seq;
    Serial.printf("<- событие %d (%d)\n", m.value, m.extra);
    onEvent(m.value, m.extra);
  } else if (m.kind == KIND_ACK) {
    if (waitingAck && m.seq == pending.seq) {
      waitingAck = false;
    }
  } else if (m.kind == KIND_STATE) {
    onPartnerState(m.value);
  }
}

void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(PairMsg)) {
    return;
  }
  PairMsg m;
  memcpy(&m, data, sizeof(PairMsg));
  if (m.kind >= KINDS) {
    return;
  }
  box[m.kind] = m;
  gotKind[m.kind] = true;
}
