// Lesson 13 experiment: who is on the air? Every board says hello, everyone listens
#include <WiFi.h>
#include <esp_now.h>

#define MY_ID 1          // YOUR BOARD NUMBER: 1, 2, 3 or 4
#define RADIO_CHANNEL 1  // must be the same on all boards
#define SEND_EVERY 2000  // ms
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

struct Hello {
  uint8_t from;
  uint32_t number;
};

volatile bool gotMessage = false;
Hello incoming;
uint8_t senderMac[6];
int senderRssi = 0;
uint32_t sentNumber = 0;
unsigned long lastSend = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  WiFi.mode(WIFI_STA);  // ESP-NOW runs on top of Wi-Fi, but we do not join a network
  WiFi.setChannel(RADIO_CHANNEL);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Ошибка ESP-NOW");
  }
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  peer.channel = 0;  // 0 = the channel the board is on now
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  Serial.printf("Я плата %d, канал %d, мой MAC ", MY_ID, (int)WiFi.channel());
  Serial.println(WiFi.macAddress());
  Serial.printf("Размер письма: %d байт\n", (int)sizeof(Hello));
}

void loop() {
  if (millis() - lastSend >= SEND_EVERY) {
    lastSend = millis();
    sentNumber++;
    Hello msg;
    msg.from = MY_ID;
    msg.number = sentNumber;
    esp_now_send(broadcastAddr, (uint8_t*)&msg, sizeof(msg));
  }

  if (gotMessage) {
    gotMessage = false;
    Serial.printf("Плата %d, письмо %lu, MAC %02X:%02X:%02X:%02X:%02X:%02X, сигнал %d дБм\n",
                  incoming.from, (unsigned long)incoming.number,
                  senderMac[0], senderMac[1], senderMac[2], senderMac[3], senderMac[4], senderMac[5],
                  senderRssi);
  }
}

// Runs in the Wi-Fi task: only copy the data and set the flag
void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(Hello)) {
    return;  // a letter of a different shape: not ours
  }
  memcpy(&incoming, data, sizeof(Hello));
  memcpy(senderMac, info->src_addr, 6);
  senderRssi = info->rx_ctrl->rssi;  // signal strength in dBm: -30 is close, -80 is far
  gotMessage = true;
}
