// Lesson 13: answer key - pager plus a smiley for everyone or for one chosen board
#include <WiFi.h>
#include <esp_now.h>
#include <MD_MAX72xx.h>

#define MY_ID 1          // YOUR BOARD NUMBER: 1, 2, 3 or 4
#define RADIO_CHANNEL 1  // must be the same on all boards
#define BTN_A 43
#define BTN_B 44
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define POT_PIN 1
#define RGB_PIN 48
#define CMD_BLINK 1
#define CMD_SMILE 2
#define TO_ALL 0
#define SMILE_MS 2000
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

// Colour of each board: [number][R, G, B], number 0 (everyone) is dim white
int colors[5][3] = {{8, 8, 8}, {30, 0, 0}, {0, 30, 0}, {0, 0, 30}, {30, 20, 0}};

byte smile[8] = {
  0b00111100, 0b01000010, 0b10100101, 0b10000001,
  0b10100101, 0b10011001, 0b01000010, 0b00111100
};

struct Message {
  uint8_t from;
  uint8_t command;
  uint8_t to;  // 0 = everyone, 1..4 = one board
};

volatile bool gotMessage = false;
Message incoming;
bool wasA = false;
bool wasB = false;
int chosen = TO_ALL;
bool smileOn = false;
unsigned long smileStart = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  mx.clear();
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
  setColor(MY_ID);
  delay(500);
  chosen = readChoice();
  setColor(chosen);
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  if (a && !wasA) {
    sendMessage(CMD_BLINK, TO_ALL);
  }
  if (b && !wasB) {
    sendMessage(CMD_SMILE, chosen);
    if (chosen == TO_ALL) {
      Serial.println("Смайлик отправлен всем");
    } else {
      Serial.printf("Смайлик отправлен плате %d\n", chosen);
    }
  }
  wasA = a;
  wasB = b;

  int newChoice = readChoice();
  if (newChoice != chosen) {
    chosen = newChoice;
    setColor(chosen);  // the RGB shows whom button B will write to
  }

  if (gotMessage) {
    gotMessage = false;
    handleMessage();
  }

  if (smileOn && millis() - smileStart >= SMILE_MS) {
    smileOn = false;
    mx.clear();
  }
  delay(20);  // simple debounce
}

// Potentiometer split into five equal parts: 0 = everyone, 1..4 = one board
int readChoice() {
  return analogRead(POT_PIN) / 820;
}

void handleMessage() {
  if (incoming.to != TO_ALL && incoming.to != MY_ID) {
    return;  // a letter for someone else
  }
  if (incoming.command == CMD_BLINK) {
    Serial.printf("Сигнал от платы %d\n", incoming.from);
    blinkFrom(incoming.from);
  }
  if (incoming.command == CMD_SMILE) {
    Serial.printf("Смайлик от платы %d%s\n", incoming.from, incoming.to == MY_ID ? ", лично мне" : "");
    drawPicture(smile);
    smileOn = true;
    smileStart = millis();
  }
}

void sendMessage(uint8_t command, uint8_t to) {
  Message msg;
  msg.from = MY_ID;
  msg.command = command;
  msg.to = to;
  esp_now_send(broadcastAddr, (uint8_t*)&msg, sizeof(msg));
}

// Runs in the Wi-Fi task: only copy the message and set the flag
void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(Message)) {
    return;
  }
  memcpy(&incoming, data, sizeof(Message));
  gotMessage = true;
}

void blinkFrom(int id) {
  for (int i = 0; i < 3; i++) {
    setColor(id);
    delay(150);
    rgbLedWrite(RGB_PIN, 0, 0, 0);
    delay(150);
  }
  setColor(chosen);
}

void setColor(int id) {
  if (id < 0 || id > 4) {
    return;
  }
  rgbLedWrite(RGB_PIN, colors[id][0], colors[id][1], colors[id][2]);
}

// Picture on the matrix (as in lesson 6)
void drawPicture(byte picture[8]) {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      mx.setPoint(row, col, bitRead(picture[row], col));
    }
  }
}
