// Lesson 28: the board becomes a BLE device - a name, a service and one characteristic to read
#include <BLEDevice.h>
#include <BLEServer.h>

#define BLE_NAME "BLE-1"  // your own board number!
#define RGB_PIN 48
#define SERVICE_UUID "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a00"
#define HELLO_UUID   "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a01"

BLEServer *server;
BLECharacteristic *hello;
unsigned long lastUpdate = 0;
int lastPhones = -1;

void setup() {
  Serial.begin(115200);
  delay(1000);

  BLEDevice::init(BLE_NAME);
  server = BLEDevice::createServer();
  BLEService *service = server->createService(SERVICE_UUID);
  hello = service->createCharacteristic(HELLO_UUID, BLECharacteristic::PROPERTY_READ);
  hello->setValue("Hello!");
  service->start();

  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("Ищи в nRF Connect: " BLE_NAME);
}

void loop() {
  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();
    // Short ASCII text: a notification or a simple read fits only 20 bytes
    hello->setValue(String(BLE_NAME) + ": " + String(millis() / 1000) + " s");

    int phones = server->getConnectedCount();
    if (phones != lastPhones) {
      if (phones == 0 && lastPhones > 0) {
        BLEDevice::startAdvertising();  // after a disconnect the board must shout its name again
      }
      lastPhones = phones;
      Serial.print("Подключено телефонов: ");
      Serial.println(phones);
      rgbLedWrite(RGB_PIN, 0, 0, phones > 0 ? 40 : 0);  // blue = a phone is connected
    }
  }
}
