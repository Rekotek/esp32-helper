// "Rock, paper, scissors" over ESP-NOW, boards play in pairs: 1 with 2, 3 with 4
// A changes your choice, B confirms it. The result appears when both have confirmed.
#include <WiFi.h>
#include <esp_now.h>
#include <GyverOLED.h>
#include <MD_MAX72xx.h>

#define MY_ID 1  // YOUR BOARD NUMBER: 1..4
#define BTN_A 43
#define BTN_B 44
#define RGB_PIN 48
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define NONE -1
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

// Order matters for the result formula: each item beats the one before it
const char* names[3] = {"Камень", "Бумага", "Ножницы"};
byte pictures[3][8] = {
  {0b00000000, 0b00111100, 0b01111110, 0b01111110, 0b01111110, 0b01111110, 0b00111100, 0b00000000},
  {0b11111111, 0b10000001, 0b10111101, 0b10000001, 0b10111101, 0b10000001, 0b10111101, 0b11111111},
  {0b11000011, 0b11100111, 0b01111110, 0b00011000, 0b00011000, 0b01100110, 0b10100101, 0b01000010}
};

struct Message {
  uint8_t from;
  uint8_t choice;
};

volatile bool gotMessage = false;
Message incoming;
int partner = 0;
int cursor = 0;
int myChoice = NONE;
int otherChoice = NONE;
int wins = 0;
int losses = 0;
bool wasA = false;
bool wasB = false;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  partner = (MY_ID % 2 == 1) ? MY_ID + 1 : MY_ID - 1;
  oled.init(8, 9);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  esp_now_add_peer(&peer);
  drawPicture(pictures[cursor]);
  showStatus("A-выбор  B-готово");
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  if (myChoice == NONE) {
    if (a && !wasA) {
      cursor = (cursor + 1) % 3;
      drawPicture(pictures[cursor]);
      showStatus(otherChoice == NONE ? "A-выбор  B-готово" : "Соперник готов!");
    }
    if (b && !wasB) {
      confirmChoice();
    }
  }
  wasA = a;
  wasB = b;

  if (gotMessage) {
    gotMessage = false;
    if (incoming.from == partner && incoming.choice < 3) {
      otherChoice = incoming.choice;
      if (myChoice == NONE) {
        showStatus("Соперник готов!");
      }
    }
  }
  if (myChoice != NONE && otherChoice != NONE) {
    showResult();
  }
  delay(10);
}

void confirmChoice() {
  myChoice = cursor;
  Message msg;
  msg.from = MY_ID;
  msg.choice = myChoice;
  esp_now_send(broadcastAddr, (uint8_t*)&msg, sizeof(msg));
  mx.clear();  // hide the choice until the result
  showStatus("Ждём соперника...");
}

void showResult() {
  int mine = myChoice;
  int other = otherChoice;
  // Clear before the pause, so a message from the next round is not lost
  myChoice = NONE;
  otherChoice = NONE;
  int result = (mine - other + 3) % 3;  // 0 draw, 1 win, 2 loss

  oled.clear();
  oled.setCursorXY(0, 0);
  oled.print(names[mine]);
  oled.print(" - ");
  oled.print(names[other]);
  oled.setScale(2);
  oled.setCursorXY(0, 14);
  if (result == 0) {
    oled.print("Ничья");
    rgbLedWrite(RGB_PIN, 20, 20, 0);
  } else if (result == 1) {
    oled.print("Победа!");
    rgbLedWrite(RGB_PIN, 0, 30, 0);
    wins++;
  } else {
    oled.print("Проигрыш");
    rgbLedWrite(RGB_PIN, 30, 0, 0);
    losses++;
  }
  oled.setScale(1);
  oled.update();
  drawPicture(pictures[other]);
  delay(3000);
  rgbLedWrite(RGB_PIN, 0, 0, 0);
  drawPicture(pictures[cursor]);
  showStatus("A-выбор  B-готово");
}

void showStatus(const char* hint) {
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print("Счёт ");
  oled.print(wins);
  oled.print(":");
  oled.print(losses);
  oled.print("  ");
  oled.print(names[cursor]);
  oled.setCursorXY(0, 20);
  oled.print(hint);
  oled.update();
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
