// Lesson 14 experiment: how many letters get lost on the air?
#include <WiFi.h>
#include <esp_now.h>

#define MY_ID 1             // YOUR BOARD NUMBER: 1, 2, 3 or 4
#define RADIO_CHANNEL 1     // must be the same on all boards
#define PLAYERS 4
#define SEND_EVERY 100      // ms: 10 letters per second
#define REPORT_EVERY 5000   // ms: so every board should get about 50
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

struct Ping {
  uint8_t from;
  uint32_t number;  // every new letter gets the next number
};

// One mailbox per board, so letters from different boards do not overwrite each other
volatile bool gotFrom[PLAYERS + 1];
Ping box[PLAYERS + 1];
int rssiFrom[PLAYERS + 1];

bool heard[PLAYERS + 1];  // has this board ever been heard?
uint32_t lastNumber[PLAYERS + 1];
uint32_t received[PLAYERS + 1];
uint32_t lost[PLAYERS + 1];
uint32_t sentNumber = 0;
unsigned long lastSend = 0;
unsigned long lastReport = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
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
  Serial.printf("Плата %d считает письма соседей\n", MY_ID);
}

void loop() {
  if (millis() - lastSend >= SEND_EVERY) {
    lastSend = millis();
    sentNumber++;
    Ping msg;
    msg.from = MY_ID;
    msg.number = sentNumber;
    esp_now_send(broadcastAddr, (uint8_t*)&msg, sizeof(msg));
  }

  for (int id = 1; id <= PLAYERS; id++) {
    if (gotFrom[id]) {
      gotFrom[id] = false;
      countLetter(id, box[id].number);
    }
  }

  if (millis() - lastReport >= REPORT_EVERY) {
    lastReport = millis();
    printReport();
  }
  delay(1);
}

// A gap in the numbers means letters were lost on the way
void countLetter(int id, uint32_t n) {
  if (heard[id] && n > lastNumber[id] + 1) {
    lost[id] += n - lastNumber[id] - 1;
  }
  heard[id] = true;
  received[id]++;
  lastNumber[id] = n;  // if the sender restarted, n starts from 1 again
}

void printReport() {
  Serial.println("--- за 5 секунд ---");
  for (int id = 1; id <= PLAYERS; id++) {
    if (id == MY_ID) {
      continue;
    }
    if (received[id] == 0) {
      Serial.printf("Плата %d: тишина\n", id);
    } else {
      Serial.printf("Плата %d: получено %lu, потеряно %lu, сигнал %d дБм\n",
                    id, (unsigned long)received[id], (unsigned long)lost[id], rssiFrom[id]);
    }
    received[id] = 0;
    lost[id] = 0;
  }
}

// Runs in the Wi-Fi task: only copy the letter into its mailbox and set the flag
void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(Ping)) {
    return;
  }
  Ping p;
  memcpy(&p, data, sizeof(Ping));
  if (p.from < 1 || p.from > PLAYERS) {
    return;
  }
  box[p.from] = p;
  rssiFrom[p.from] = info->rx_ctrl->rssi;
  gotFrom[p.from] = true;
}
