// "Who is faster" game on four boards (ESP-NOW)
// Board 1 starts a round with button B. After a random time every matrix lights up.
// Everyone presses A as fast as possible. Each board measures its own time, so it is fair.
#include <WiFi.h>
#include <esp_now.h>
#include <GyverOLED.h>
#include <MD_MAX72xx.h>

#define MY_ID 1  // YOUR BOARD NUMBER: 1..4
#define PLAYERS 4
#define BTN_A 43
#define BTN_B 44
#define RGB_PIN 48
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define CMD_START 1  // start a round, value = ms until the signal
#define CMD_RESULT 2  // my result, value = time in ms
#define NO_RESULT 9999  // false start or no press
#define PRESS_TIME 3000  // how long we wait for a press after the signal
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

#define STATE_IDLE 0  // waiting for a round to start
#define STATE_WAITING 1  // round started, no signal yet
#define STATE_SIGNAL 2  // signal is on, press now
#define STATE_RESULTS 3  // I have pressed, collecting the others' results

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

int colors[5][3] = {{0, 0, 0}, {30, 0, 0}, {0, 30, 0}, {0, 0, 30}, {30, 20, 0}};

struct Message {
  uint8_t from;
  uint8_t command;
  uint32_t value;
};

volatile bool gotMessage = false;
Message incoming;
int state = STATE_IDLE;
unsigned long signalAt = 0;
unsigned long roundEndAt = 0;
uint32_t results[PLAYERS + 1];  // players' results, [0] is not used
bool wasA = false;
bool wasB = false;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  esp_now_add_peer(&peer);
  showIdle();
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  bool pressedA = a && !wasA;
  bool pressedB = b && !wasB;
  wasA = a;
  wasB = b;

  if (gotMessage) {
    gotMessage = false;
    handleMessage();
  }

  if (state == STATE_IDLE && pressedB && MY_ID == 1) {
    uint32_t wait = random(2000, 5000);
    sendMessage(CMD_START, wait);
    startRound(wait);
  } else if (state == STATE_WAITING) {
    if (pressedA) {
      finishMyTurn(NO_RESULT);
      showText("Фальстарт!", "Ждём остальных...");
    } else if (millis() >= signalAt) {
      state = STATE_SIGNAL;
      mx.control(MD_MAX72XX::TEST, MD_MAX72XX::ON);  // light up the whole matrix
    }
  } else if (state == STATE_SIGNAL) {
    if (pressedA) {
      uint32_t reaction = millis() - signalAt;
      finishMyTurn(reaction);
      showNumber("Твоё время:", reaction);
    } else if (millis() - signalAt > PRESS_TIME) {
      finishMyTurn(NO_RESULT);
      showText("Не успел!", "Ждём остальных...");
    }
  } else if (state == STATE_RESULTS && millis() >= roundEndAt) {
    showWinner();
    state = STATE_IDLE;
  }
  delay(1);
}

// Round start: clear the results and wait for the signal
void startRound(uint32_t wait) {
  for (int i = 0; i <= PLAYERS; i++) {
    results[i] = NO_RESULT;
  }
  signalAt = millis() + wait;
  roundEndAt = signalAt + PRESS_TIME + 500;  // extra time for the other results to arrive
  state = STATE_WAITING;
  mx.clear();
  rgbLedWrite(RGB_PIN, 0, 0, 0);
  showText("Приготовься...", "Жми A по сигналу");
}

// My turn is over: save the result and send it to everyone
void finishMyTurn(uint32_t value) {
  mx.control(MD_MAX72XX::TEST, MD_MAX72XX::OFF);
  mx.clear();
  results[MY_ID] = value;
  sendMessage(CMD_RESULT, value);
  state = STATE_RESULTS;
}

void handleMessage() {
  if (incoming.from < 1 || incoming.from > PLAYERS) {
    return;
  }
  if (incoming.command == CMD_START && state == STATE_IDLE) {
    startRound(incoming.value);
  }
  if (incoming.command == CMD_RESULT) {
    results[incoming.from] = incoming.value;
  }
}

// Finds the smallest time and shows the winner
void showWinner() {
  int winner = 0;
  uint32_t best = NO_RESULT;
  for (int i = 1; i <= PLAYERS; i++) {
    if (results[i] < best) {
      best = results[i];
      winner = i;
    }
  }
  if (winner == 0) {
    showText("Никто не успел", "B = новый раунд");
    return;
  }
  rgbLedWrite(RGB_PIN, colors[winner][0], colors[winner][1], colors[winner][2]);
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  if (winner == MY_ID) {
    oled.print("ТЫ ПОБЕДИЛ!");
  } else {
    oled.print("Победил игрок ");
    oled.print(winner);
  }
  oled.setCursorXY(0, 12);
  oled.print("Время: ");
  oled.print(best);
  oled.print(" мс");
  oled.setCursorXY(0, 24);
  oled.print("Моё: ");
  printResult(results[MY_ID]);
  oled.update();
}

void printResult(uint32_t value) {
  if (value == NO_RESULT) {
    oled.print("нет");
  } else {
    oled.print(value);
    oled.print(" мс");
  }
}

void showIdle() {
  if (MY_ID == 1) {
    showText("Кто быстрее?", "B = начать раунд");
  } else {
    showText("Кто быстрее?", "Ждём плату 1...");
  }
}

void showText(const char* line1, const char* line2) {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 4);
  oled.print(line1);
  oled.setCursorXY(0, 20);
  oled.print(line2);
  oled.update();
}

void showNumber(const char* label, uint32_t value) {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(label);
  oled.setScale(2);
  oled.setCursorXY(0, 14);
  oled.print(value);
  oled.print(" мс");
  oled.update();
}

void sendMessage(uint8_t command, uint32_t value) {
  Message msg;
  msg.from = MY_ID;
  msg.command = command;
  msg.value = value;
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
