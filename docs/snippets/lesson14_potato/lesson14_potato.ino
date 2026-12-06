// Lesson 14: "Hot potato" on four boards
#include <WiFi.h>
#include <esp_now.h>
#include <MD_MAX72xx.h>

#define MY_ID 1  // YOUR BOARD NUMBER: 1..4
#define PLAYERS 4
#define BTN_A 43
#define BTN_B 44
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define CMD_PASS 1
#define CMD_BOOM 2
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

byte potato[8] = {
  0b00011000, 0b00111100, 0b01111110, 0b11111111,
  0b11111111, 0b01111110, 0b00111100, 0b00011000
};
byte boom[8] = {
  0b10010001, 0b01010010, 0b00111100, 0b11111111,
  0b00111100, 0b01010010, 0b10010001, 0b00010000
};

struct Message {
  uint8_t from;
  uint8_t command;
  uint8_t to;
  uint32_t timeLeft;  // ms left until the explosion
};

volatile bool gotMessage = false;
Message incoming;
bool hasPotato = false;
unsigned long gotAt = 0;
uint32_t timeLeftAtGet = 0;  // how much time was left at that moment
bool wasA = false;
bool wasB = false;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  esp_now_add_peer(&peer);
}

void loop() {
  // The explosion is checked before the buttons: then timeLeft can never go negative
  if (hasPotato && millis() - gotAt >= timeLeftAtGet) {
    hasPotato = false;
    sendMessage(CMD_BOOM, 0, 0);
    drawPicture(boom);
  }

  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;

  if (b && !wasB && MY_ID == 1) {
    takePotato(random(10000, 25000));
  }
  if (a && !wasA && hasPotato) {
    passPotato();
  }
  wasA = a;
  wasB = b;

  if (gotMessage) {
    gotMessage = false;
    handleMessage();
  }
  delay(10);
}

void handleMessage() {
  if (incoming.command == CMD_PASS && incoming.to == MY_ID) {
    takePotato(incoming.timeLeft);
  }
  if (incoming.command == CMD_BOOM) {
    mx.clear();  // someone else exploded, we survived
  }
}

void takePotato(uint32_t timeLeft) {
  hasPotato = true;
  gotAt = millis();
  timeLeftAtGet = timeLeft;
  drawPicture(potato);
}

void passPotato() {
  uint32_t left = timeLeftAtGet - (millis() - gotAt);
  int next = MY_ID + 1;
  if (next > PLAYERS) {
    next = 1;  // after the last player comes the first again
  }
  hasPotato = false;
  mx.clear();
  sendMessage(CMD_PASS, next, left);
}

void sendMessage(uint8_t command, uint8_t to, uint32_t timeLeft) {
  Message msg;
  msg.from = MY_ID;
  msg.command = command;
  msg.to = to;
  msg.timeLeft = timeLeft;
  esp_now_send(broadcastAddr, (uint8_t*)&msg, sizeof(msg));
}

// Receive: only copy and set the flag
void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(Message)) {
    return;
  }
  memcpy(&incoming, data, sizeof(Message));
  gotMessage = true;
}

// Picture on the matrix (as in lesson 6)
void drawPicture(byte picture[8]) {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      mx.setPoint(row, col, bitRead(picture[row], col));
    }
  }
}
