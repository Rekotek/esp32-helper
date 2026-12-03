// Lesson 28: one service, two characteristics - the phone switches the LED and watches the potentiometer
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2901.h>
#include <GyverOLED.h>

#define BLE_NAME "BLE-1"  // your own board number!
#define SERVICE_UUID "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a00"
#define LED_UUID     "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a02"
#define POT_UUID     "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a03"
#define POT_PIN 1
#define LED_RED 5
#define POT_EVERY_MS 100
#define POT_STEP 2         // notify only when the value has changed by 2 % or more
#define SCREEN_MS 150

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
BLEServer *server;
BLECharacteristic *ledChr;
BLECharacteristic *potChr;

// These variables are changed by the Bluetooth task, so they are volatile
volatile bool connected = false;
volatile bool ledOn = false;
volatile bool ledChanged = false;

bool wasConnected = false;
int potPercent = -100;
unsigned long lastPot = 0;
unsigned long lastScreen = 0;
bool needRedraw = true;

// Called by the BLE library when a phone connects or disconnects
class ConnectionCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *s) {
    connected = true;
  }
  void onDisconnect(BLEServer *s) {
    connected = false;
  }
};

// Called when the phone writes to the LED characteristic: "1" = on, "0" = off
class LedCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) {
    ledOn = c->getValue().toInt() != 0;
    ledChanged = true;
  }
};

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(LED_RED, OUTPUT);
  oled.init(8, 9);
  Wire.setClock(400000);

  BLEDevice::init(BLE_NAME);
  server = BLEDevice::createServer();
  server->setCallbacks(new ConnectionCallbacks());
  BLEService *service = server->createService(SERVICE_UUID);

  ledChr = service->createCharacteristic(LED_UUID,
             BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  ledChr->setCallbacks(new LedCallbacks());
  ledChr->setValue("0");
  addName(ledChr, "LED: 1 on, 0 off");

  potChr = service->createCharacteristic(POT_UUID,
             BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  addName(potChr, "Potentiometer, %");

  service->start();
  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("Ищи в nRF Connect: " BLE_NAME);
}

void loop() {
  if (connected != wasConnected) {
    wasConnected = connected;
    if (!connected) {
      BLEDevice::startAdvertising();  // shout the name again for the next phone
    }
    Serial.println(connected ? "Телефон подключился" : "Телефон отключился");
    needRedraw = true;
  }

  if (ledChanged) {
    ledChanged = false;
    digitalWrite(LED_RED, ledOn ? HIGH : LOW);
    ledChr->setValue(ledOn ? "1" : "0");
    Serial.println(ledOn ? "LED: вкл" : "LED: выкл");
    needRedraw = true;
  }

  if (millis() - lastPot >= POT_EVERY_MS) {
    lastPot = millis();
    int percent = readPotPercent();
    if (abs(percent - potPercent) >= POT_STEP) {
      potPercent = percent;
      potChr->setValue(String(potPercent));
      if (connected) {
        potChr->notify();
      }
      needRedraw = true;
    }
  }

  if (needRedraw && millis() - lastScreen >= SCREEN_MS) {
    lastScreen = millis();
    needRedraw = false;
    drawScreen();
  }
}

// Adds the 0x2901 descriptor: a human-readable name that scanner apps show
void addName(BLECharacteristic *c, const char *name) {
  BLE2901 *description = new BLE2901();
  description->setDescription(name);
  c->addDescriptor(description);
}

int readPotPercent() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(POT_PIN);
  }
  return map(sum / 16, 0, 4095, 0, 100);
}

void drawScreen() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(BLE_NAME);
  oled.print("  связь: ");
  oled.print(connected ? "да" : "нет");
  oled.setCursorXY(0, 12);
  oled.print("LED: ");
  oled.print(ledOn ? "вкл" : "выкл");
  oled.setCursorXY(0, 24);
  oled.print("Пот: ");
  oled.print(potPercent);
  oled.print(" %");
  oled.update();
}
