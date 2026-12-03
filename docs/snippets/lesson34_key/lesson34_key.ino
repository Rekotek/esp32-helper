// Lesson 34 key: no double counting, a state message, the answer time
// The same sketch goes to both boards, only MY_ROLE differs.
// A = an event with an ACK; the potentiometer = a state without an ACK.
#include <WiFi.h>
#include <esp_now.h>
#include <GyverOLED.h>

#define PAIR_ID 1           // YOUR PAIR NUMBER: the same on both boards
#define MY_ROLE 1           // 1 on one board, 2 on the other
#define RADIO_CHANNEL 1
#define DROP_PERCENT 0      // experiment: pretend this % of letters is lost

#define BTN_A 43
#define POT_PIN 1
#define LED_RED 5
#define RGB_PIN 48

#define HELLO_MS 1000       // "I am alive" once a second
#define LOST_MS 3000        // nothing from the partner for 3 s = no link
#define RETRY_MS 300        // no ACK for 300 ms = send the event again
#define MAX_TRIES 5
#define DRAW_MS 200
#define BUTTON_MS 20        // read the button every 20 ms: longer than contact bounce
#define STATE_MS 200        // a state goes out not more often than this
#define STATE_REFRESH_MS 1000  // and again every second, even if nothing changed
#define STATE_STEP 3        // percent: smaller changes are noise

#define KIND_HELLO 0
#define KIND_EVENT 1
#define KIND_ACK 2
#define KIND_STATE 3
#define KINDS 4

// The contract: the same struct, the same fields, the same order on both boards
struct PairMsg {
  uint8_t pair;
  uint8_t from;    // MY_ROLE of the sender
  uint8_t kind;    // KIND_...
  uint8_t seq;     // event number; an ACK repeats the number of its event
  int16_t value;
  int16_t extra;
};

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// One mailbox per kind, so a HELLO does not overwrite an EVENT
volatile bool gotKind[KINDS];
PairMsg box[KINDS];

bool wasA = false;
unsigned long lastButtons = 0;
uint8_t mySeq = 0;
bool waitingAck = false;    // one event on the way at a time
PairMsg pending;
int tries = 0;
unsigned long lastTry = 0;
unsigned long firstTry = 0;
int answerMs = -1;

bool heardSeq = false;      // the number of the last event from the partner
uint8_t lastSeq = 0;
int repeats = 0;

int myPot = -100;           // percent sent last time
unsigned long lastState = 0;
int partnerPot = -1;

unsigned long lastHello = 0;
unsigned long lastHeard = 0;
bool partnerOk = false;
unsigned long lastDraw = 0;
bool needRedraw = true;
unsigned long flashUntil = 0;

int presses = 0;
int sent = 0;
int delivered = 0;
int retries = 0;
int failed = 0;
int received = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  oled.init(8, 9);
  Wire.setClock(400000);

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
  ledcAttach(LED_RED, 5000, 8);

  mySeq = random(1, 250);  // after a restart the numbers do not repeat the old ones
  Serial.printf("Пара %d, плата %d\n", PAIR_ID, MY_ROLE);
}

void loop() {
  unsigned long now = millis();

  if (now - lastButtons >= BUTTON_MS) {
    lastButtons = now;
    bool a = digitalRead(BTN_A) == LOW;
    if (a && !wasA) {
      onButtonA();
    }
    wasA = a;
  }

  for (int k = 0; k < KINDS; k++) {
    if (gotKind[k]) {
      gotKind[k] = false;
      handleMessage(box[k]);
    }
  }

  if (waitingAck && now - lastTry >= RETRY_MS) {
    if (tries >= MAX_TRIES) {
      waitingAck = false;
      failed++;
      Serial.printf("-> seq %d не дошло за %d попыток\n", pending.seq, MAX_TRIES);
      needRedraw = true;
    } else {
      retries++;
      sendTry();
    }
  }

  sendStateIfNeeded(now);

  if (now - lastHello >= HELLO_MS) {
    lastHello = now;
    sendMessage(KIND_HELLO, 0, 0, 0);
  }

  bool ok = lastHeard > 0 && now - lastHeard < LOST_MS;
  if (ok != partnerOk) {
    partnerOk = ok;
    Serial.println(ok ? "Друг на связи" : "Нет связи с другом");
    needRedraw = true;
  }
  showRgb(now);

  if (needRedraw && now - lastDraw >= DRAW_MS) {
    lastDraw = now;
    needRedraw = false;
    drawScreen();
  }
  delay(1);
}

void onButtonA() {
  presses++;
  if (waitingAck) {
    Serial.println("Жду ответ на прошлое событие");
    return;
  }
  mySeq++;
  pending.pair = PAIR_ID;
  pending.from = MY_ROLE;
  pending.kind = KIND_EVENT;
  pending.seq = mySeq;
  pending.value = presses;
  pending.extra = 0;
  waitingAck = true;
  tries = 0;
  firstTry = millis();
  sent++;
  sendTry();
  needRedraw = true;
}

void sendTry() {
  tries++;
  lastTry = millis();
  esp_now_send(broadcastAddr, (uint8_t*)&pending, sizeof(pending));
  Serial.printf("-> событие seq %d, попытка %d\n", pending.seq, tries);
}

// A state is not confirmed: if a letter is lost, the next one brings the same news
void sendStateIfNeeded(unsigned long now) {
  if (now - lastState < STATE_MS) {
    return;
  }
  int pot = readPotPercent();
  if (abs(pot - myPot) < STATE_STEP && now - lastState < STATE_REFRESH_MS) {
    return;
  }
  myPot = pot;
  lastState = now;
  sendMessage(KIND_STATE, 0, pot, 0);
}

int readPotPercent() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(POT_PIN);
  }
  return sum / 16 * 100 / 4095;
}

void sendMessage(uint8_t kind, uint8_t seq, int16_t value, int16_t extra) {
  PairMsg m;
  m.pair = PAIR_ID;
  m.from = MY_ROLE;
  m.kind = kind;
  m.seq = seq;
  m.value = value;
  m.extra = extra;
  esp_now_send(broadcastAddr, (uint8_t*)&m, sizeof(m));
}

void handleMessage(PairMsg m) {
  if (m.pair != PAIR_ID || m.from == MY_ROLE) {
    return;  // another pair, or our own letter
  }
  if (random(100) < DROP_PERCENT) {
    return;  // the experiment: this letter got "lost"
  }
  lastHeard = millis();

  if (m.kind == KIND_EVENT) {
    sendMessage(KIND_ACK, m.seq, 0, 0);  // always answer, even a repeat
    if (heardSeq && m.seq == lastSeq) {
      repeats++;
      Serial.printf("<- повтор seq %d: наш ACK потерялся, второй раз не считаю\n", m.seq);
      return;
    }
    heardSeq = true;
    lastSeq = m.seq;
    received++;
    flashUntil = millis() + 200;
    Serial.printf("<- событие seq %d, значение %d\n", m.seq, m.value);
    needRedraw = true;
  } else if (m.kind == KIND_ACK) {
    if (waitingAck && m.seq == pending.seq) {
      waitingAck = false;
      delivered++;
      answerMs = millis() - firstTry;
      Serial.printf("<- ACK seq %d с попытки %d за %d мс\n", m.seq, tries, answerMs);
      needRedraw = true;
    }
  } else if (m.kind == KIND_STATE) {
    if (m.value != partnerPot) {
      partnerPot = m.value;
      ledcWrite(LED_RED, partnerPot * 255 / 100);
      needRedraw = true;
    }
  }
}

void showRgb(unsigned long now) {
  static int shown = -1;
  int want = now < flashUntil ? 2 : (partnerOk ? 1 : 0);
  if (want == shown) {
    return;
  }
  shown = want;
  if (want == 2) {
    rgbLedWrite(RGB_PIN, 0, 0, 40);
  } else if (want == 1) {
    rgbLedWrite(RGB_PIN, 0, 8, 0);
  } else {
    rgbLedWrite(RGB_PIN, 20, 0, 0);
  }
}

void drawScreen() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.printf("Пара %d плата %d ", PAIR_ID, MY_ROLE);
  oled.print(partnerOk ? "ок" : "нет");
  oled.setCursorXY(0, 8);
  oled.printf("Отпр %d дошло %d", sent, delivered);
  oled.setCursorXY(0, 16);
  oled.printf("Повт %d ", retries);
  if (answerMs >= 0) {
    oled.printf("ответ %d мс", answerMs);
  }
  oled.setCursorXY(0, 24);
  oled.printf("Принято %d ", received);
  if (partnerPot >= 0) {
    oled.printf("пот %d%%", partnerPot);
  }
  oled.update();
}

// Runs in the Wi-Fi task: only copy the letter and set the flag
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
