// Lesson 28, key: LED brightness 0..255 from the phone and a characteristic for buttons A and B
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2901.h>
#include <GyverOLED.h>

#define BLE_NAME "BLE-1"  // your own board number!
#define SERVICE_UUID "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a00"
#define LED_UUID     "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a02"
#define POT_UUID     "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a03"
#define BUTTONS_UUID "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a06"
#define POT_PIN 1
#define LED_RED 5
#define BTN_A 43
#define BTN_B 44
#define POT_EVERY_MS 100
#define POT_STEP 2         // notify only when the value has changed by 2 % or more
#define SCREEN_MS 150

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
BLEServer *server;
BLECharacteristic *ledChr;
BLECharacteristic *potChr;
BLECharacteristic *buttonsChr;

// These variables are changed by the Bluetooth task, so they are volatile
volatile bool connected = false;
volatile int ledLevel = 0;
volatile bool ledChanged = false;

bool wasConnected = false;
bool wasA = false;
bool wasB = false;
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

// Called when the phone writes to the LED characteristic: brightness "0".."255"
class LedCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) {
    ledLevel = constrain(c->getValue().toInt(), 0, 255);
    ledChanged = true;
  }
};

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  ledcAttach(LED_RED, 5000, 8);  // 8 bits: brightness 0..255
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
  addName(ledChr, "LED: 0..255");

  potChr = service->createCharacteristic(POT_UUID,
             BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  addName(potChr, "Potentiometer, %");

  buttonsChr = service->createCharacteristic(BUTTONS_UUID,
                 BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  buttonsChr->setValue("-");
  addName(buttonsChr, "Button: A or B");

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
    ledcWrite(LED_RED, ledLevel);
    ledChr->setValue(String(ledLevel));
    Serial.print("LED: ");
    Serial.println(ledLevel);
    needRedraw = true;
  }

  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  if (a && !wasA) {
    sendButton("A");
  }
  if (b && !wasB) {
    sendButton("B");
  }
  wasA = a;
  wasB = b;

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
  delay(10);  // also a simple debounce for the buttons
}

void sendButton(const char *name) {
  buttonsChr->setValue(name);
  if (connected) {
    buttonsChr->notify();
  }
  Serial.print("Кнопка ");
  Serial.println(name);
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
  oled.print(ledLevel);
  oled.setCursorXY(0, 24);
  oled.print("Пот: ");
  oled.print(potPercent);
  oled.print(" %");
  oled.update();
}
