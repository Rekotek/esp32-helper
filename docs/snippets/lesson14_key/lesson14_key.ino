// Lesson 14: answer key - hot potato that blinks faster, RGB turns red, score on the OLED
#include <WiFi.h>
#include <esp_now.h>
#include <MD_MAX72xx.h>
#include <GyverOLED.h>

#define MY_ID 1          // YOUR BOARD NUMBER: 1..4
#define RADIO_CHANNEL 1  // must be the same on all boards
#define PLAYERS 4
#define BTN_A 43
#define BTN_B 44
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define RGB_PIN 48
#define CMD_PASS 1
#define CMD_BOOM 2
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;

byte potato[8] = {
  0b00011000, 0b00111100, 0b01111110, 0b11111111,
  0b11111111, 0b01111110, 0b00111100, 0b00011000
};
byte boom[8] = {
  0b10010001, 0b01010010, 0b00111100, 0b11111111,
  0b00111100, 0b01010010, 0b10010001, 0b00010000
};

// Must be exactly the same on all four boards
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
uint32_t timeLeftAtGet = 0;
bool wasA = false;
bool wasB = false;
int booms[PLAYERS + 1];  // how many times each board exploded, [0] is not used
bool potatoShown = false;
unsigned long lastBlink = 0;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  mx.clear();
  oled.init(8, 9);
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(RADIO_CHANNEL);
  esp_now_init();
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  esp_now_add_peer(&peer);
  rgbLedWrite(RGB_PIN, 0, 0, 0);
  drawScore(0);
}

void loop() {
  // The explosion is checked before the buttons: then timeLeft below can never go negative
  if (hasPotato && millis() - gotAt >= timeLeftAtGet) {
    hasPotato = false;
    sendMessage(CMD_BOOM, 0, 0);
    drawPicture(boom);
    rgbLedWrite(RGB_PIN, 0, 0, 0);
    booms[MY_ID]++;
    drawScore(MY_ID);
  }

  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  if (b && !wasB && MY_ID == 1 && !hasPotato) {
    takePotato(random(10000, 25000));
  }
  if (a && !wasA && hasPotato) {
    passPotato();
  }
  wasA = a;
  wasB = b;

  if (hasPotato) {
    showTimeLeft();
  }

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
  if (incoming.command == CMD_BOOM && incoming.from >= 1 && incoming.from <= PLAYERS) {
    mx.clear();  // someone else exploded, we survived
    booms[incoming.from]++;
    drawScore(incoming.from);
  }
}

// The less time is left, the faster the potato blinks and the redder the RGB
void showTimeLeft() {
  uint32_t left = timeLeftAtGet - (millis() - gotAt);
  uint32_t period = constrain(left / 20, 60, 500);
  if (millis() - lastBlink < period) {
    return;
  }
  lastBlink = millis();
  potatoShown = !potatoShown;
  if (potatoShown) {
    drawPicture(potato);
  } else {
    mx.clear();
  }
  uint32_t soon = left < 10000 ? left : 10000;
  int red = map(soon, 10000, 0, 0, 40);  // green to red over the last 10 s
  rgbLedWrite(RGB_PIN, red, 40 - red, 0);
}

void takePotato(uint32_t timeLeft) {
  hasPotato = true;
  gotAt = millis();
  timeLeftAtGet = timeLeft;
  potatoShown = true;
  lastBlink = millis();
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
  rgbLedWrite(RGB_PIN, 0, 0, 0);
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

// Runs in the Wi-Fi task: only copy the message and set the flag
void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(Message)) {
    return;
  }
  memcpy(&incoming, data, sizeof(Message));
  gotMessage = true;
}

// 128x32: who exploded on top, the score of all four below. 0 = game not played yet
void drawScore(int loser) {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  if (loser == 0) {
    oled.print("Плата ");
    oled.print(MY_ID);
    oled.print(", счет:");
  } else if (loser == MY_ID) {
    oled.print("БАХ! Это я");
  } else {
    oled.print("Взорвалась плата ");
    oled.print(loser);
  }
  oled.setCursorXY(0, 16);
  for (int id = 1; id <= PLAYERS; id++) {
    oled.print(id);
    oled.print(":");
    oled.print(booms[id]);
    oled.print(" ");
  }
  oled.update();
}

// Picture on the matrix (as in lesson 6)
void drawPicture(byte picture[8]) {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      mx.setPoint(row, col, bitRead(picture[row], col));
    }
  }
}
