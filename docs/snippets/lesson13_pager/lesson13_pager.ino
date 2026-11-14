// Lesson 13: "Pager" over ESP-NOW
#include <WiFi.h>
#include <esp_now.h>

#define MY_ID 1  // YOUR BOARD NUMBER: 1, 2, 3 or 4
#define BTN_A 43
#define RGB_PIN 48
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Colour of each board: [number][R, G, B], number 0 is not used
int colors[5][3] = {{0, 0, 0}, {30, 0, 0}, {0, 30, 0}, {0, 0, 30}, {30, 20, 0}};

struct Message {
  uint8_t from;
  uint8_t command;
};

volatile bool gotMessage = false;
Message incoming;
bool wasPressed = false;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  WiFi.mode(WIFI_STA);  // ESP-NOW runs on top of Wi-Fi, but we do not join a network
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
  rgbLedWrite(RGB_PIN, 0, 0, 0);
}

void loop() {
  bool pressed = digitalRead(BTN_A) == LOW;
  if (pressed && !wasPressed) {
    sendCommand(1);
    delay(50);  // simple debounce
  }
  wasPressed = pressed;

  if (gotMessage) {
    gotMessage = false;
    Serial.printf("Сигнал от платы %d\n", incoming.from);
    blinkFrom(incoming.from);
  }
}

void sendCommand(uint8_t command) {
  Message msg;
  msg.from = MY_ID;
  msg.command = command;
  esp_now_send(broadcastAddr, (uint8_t*)&msg, sizeof(msg));
}

// Called automatically when a message arrives. Only copy it and set the flag!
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
}

void setColor(int id) {
  if (id < 1 || id > 4) {
    return;
  }
  rgbLedWrite(RGB_PIN, colors[id][0], colors[id][1], colors[id][2]);
}
