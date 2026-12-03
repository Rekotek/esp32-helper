// Lesson 29: BLE remote for the barrier - the phone writes an angle, the board reports where the servo is
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLE2901.h>
#include <ESP32Servo.h>
#include <GyverOLED.h>

#define BLE_NAME "BLE-1"  // your own board number!
#define SERVICE_UUID "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a00"
#define ANGLE_UUID   "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a04"
#define STATE_UUID   "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a05"
#define LIMITS_UUID  "6c75e5a0-2b8f-4c1e-9d3a-5f0e3c2b1a07"
#define SERVO_PIN 13
#define BTN_A 43
#define MIN_ANGLE 0        // barrier closed; for the arm shoulder 40
#define MAX_ANGLE 90       // barrier open; for the arm shoulder 140
#define STEP_MS 15         // one degree every 15 ms, as in lesson 11
#define NOTIFY_MS 100      // at most 10 notifications per second
#define SCREEN_MS 150

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Servo gate;
BLEServer *server;
BLECharacteristic *angleChr;
BLECharacteristic *stateChr;

// Changed by the Bluetooth task
volatile bool connected = false;
volatile int phoneTarget = 0;
volatile bool phoneNew = false;

bool wasConnected = false;
int angle = MIN_ANGLE;
int target = MIN_ANGLE;
bool fromPhone = false;    // who moved the barrier last
unsigned long lastStep = 0;
unsigned long lastNotify = 0;
unsigned long lastScreen = 0;
unsigned long lastPress = 0;
bool wasPressed = false;
String sentState = "";
bool needRedraw = true;

class ConnectionCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *s) {
    connected = true;
  }
  void onDisconnect(BLEServer *s) {
    connected = false;
  }
};

// The phone writes the angle as text, for example "45"
class AngleCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) {
    String text = c->getValue();
    if (text.length() > 0 && isDigit(text[0])) {
      phoneTarget = text.toInt();
      phoneNew = true;
    }
  }
};

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  gate.setPeriodHertz(50);
  gate.attach(SERVO_PIN, 500, 2400);
  gate.write(angle);
  oled.init(8, 9);
  Wire.setClock(400000);

  BLEDevice::init(BLE_NAME);
  server = BLEDevice::createServer();
  server->setCallbacks(new ConnectionCallbacks());
  BLEService *service = server->createService(SERVICE_UUID);

  angleChr = service->createCharacteristic(ANGLE_UUID,
               BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  angleChr->setCallbacks(new AngleCallbacks());
  addName(angleChr, "Angle: write 0..180");

  stateChr = service->createCharacteristic(STATE_UUID,
               BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  addName(stateChr, "angle target");
  updateState();

  // The limits never change, so the phone reads them once instead of getting notifications
  BLECharacteristic *limitsChr = service->createCharacteristic(LIMITS_UUID, BLECharacteristic::PROPERTY_READ);
  limitsChr->setValue(String(MIN_ANGLE) + " " + String(MAX_ANGLE));
  addName(limitsChr, "min max");

  service->start();
  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("Пульт: " BLE_NAME);
}

void loop() {
  if (connected != wasConnected) {
    wasConnected = connected;
    if (!connected) {
      BLEDevice::startAdvertising();
    }
    needRedraw = true;
  }

  if (phoneNew) {
    phoneNew = false;
    target = constrain(phoneTarget, MIN_ANGLE, MAX_ANGLE);
    fromPhone = true;
    needRedraw = true;
  }

  // Button A: open or close, whoever acts last is in charge
  bool pressed = digitalRead(BTN_A) == LOW;
  if (pressed && !wasPressed && millis() - lastPress > 200) {
    lastPress = millis();
    target = target == MIN_ANGLE ? MAX_ANGLE : MIN_ANGLE;
    fromPhone = false;
    needRedraw = true;
  }
  wasPressed = pressed;

  if (angle != target && millis() - lastStep >= STEP_MS) {
    lastStep = millis();
    angle += angle < target ? 1 : -1;
    gate.write(angle);
  }

  if (millis() - lastNotify >= NOTIFY_MS) {
    lastNotify = millis();
    if (updateState()) {
      needRedraw = true;
      if (connected) {
        stateChr->notify();
      }
    }
  }

  if (needRedraw && millis() - lastScreen >= SCREEN_MS) {
    lastScreen = millis();
    needRedraw = false;
    drawScreen();
  }
}

// Puts "angle target" into the state characteristic; true if the text has changed
bool updateState() {
  String state = String(angle) + " " + String(target);
  if (state == sentState) {
    return false;
  }
  sentState = state;
  stateChr->setValue(state);
  return true;
}

void addName(BLECharacteristic *c, const char *name) {
  BLE2901 *description = new BLE2901();
  description->setDescription(name);
  c->addDescriptor(description);
}

void drawScreen() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(BLE_NAME);
  oled.print("  связь: ");
  oled.print(connected ? "да" : "нет");
  oled.setCursorXY(0, 12);
  oled.print("Угол: ");
  oled.print(angle);
  if (angle != target) {
    oled.print(" -> ");
    oled.print(target);
  }
  oled.setCursorXY(0, 24);
  oled.print("от: ");
  oled.print(fromPhone ? "телефона" : "кнопки");
  oled.update();
}
