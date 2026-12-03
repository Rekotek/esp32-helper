// Lesson 29, key: BLE remote for the two-joint arm of module 9
// The phone writes "shoulder" or "shoulder base", for example "120 45"; state and limits = 2 numbers per joint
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
#define BTN_A 43
#define JOINTS 2
#define NOTIFY_MS 100
#define SCREEN_MS 150

struct Joint {
  const char *name;
  int pin;
  int angle;
  int target;
  int minAngle;
  int maxAngle;
  int home;
  int stepMs;
  unsigned long lastStep;
};

// Joint 0 is on GPIO13, like the barrier of the main sketch, so the same page works for both
Joint joints[JOINTS] = {
  {"Плечо", 13, 120, 120, 40, 140, 120, 12, 0},
  {"Основание", 12, 90, 90, 20, 160, 90, 20, 0},
};
Servo servos[JOINTS];

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
BLEServer *server;
BLECharacteristic *stateChr;

volatile bool connected = false;
volatile int phoneTarget[JOINTS];
volatile int phoneCount = 0;   // how many angles came in the last write, 0 = nothing new

bool wasConnected = false;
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

// "120" moves joint 0, "120 45" moves joints 0 and 1
class AngleCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) {
    String text = c->getValue();
    int count = 0;
    int from = 0;
    while (count < JOINTS && from < (int)text.length() && isDigit(text[from])) {
      phoneTarget[count] = text.substring(from).toInt();
      count++;
      int space = text.indexOf(' ', from);
      if (space < 0) {
        break;
      }
      from = space + 1;
    }
    phoneCount = count;
  }
};

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  for (int i = 0; i < JOINTS; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(joints[i].pin, 500, 2400);
    servos[i].write(joints[i].angle);
  }
  oled.init(8, 9);
  Wire.setClock(400000);

  BLEDevice::init(BLE_NAME);
  server = BLEDevice::createServer();
  server->setCallbacks(new ConnectionCallbacks());
  BLEService *service = server->createService(SERVICE_UUID);

  BLECharacteristic *angleChr = service->createCharacteristic(ANGLE_UUID,
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  angleChr->setCallbacks(new AngleCallbacks());
  addName(angleChr, "Angles: shoulder base");

  stateChr = service->createCharacteristic(STATE_UUID,
               BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  addName(stateChr, "angle target, per joint");
  updateState();

  String limits = "";
  for (int i = 0; i < JOINTS; i++) {
    limits += (i > 0 ? " " : "") + String(joints[i].minAngle) + " " + String(joints[i].maxAngle);
  }
  BLECharacteristic *limitsChr = service->createCharacteristic(LIMITS_UUID, BLECharacteristic::PROPERTY_READ);
  limitsChr->setValue(limits);
  addName(limitsChr, "min max, per joint");

  service->start();
  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("Рука: " BLE_NAME);
}

void loop() {
  if (connected != wasConnected) {
    wasConnected = connected;
    if (!connected) {
      BLEDevice::startAdvertising();
    }
    needRedraw = true;
  }

  if (phoneCount > 0) {
    for (int i = 0; i < phoneCount; i++) {
      joints[i].target = constrain(phoneTarget[i], joints[i].minAngle, joints[i].maxAngle);
    }
    phoneCount = 0;
  }

  // Button A: both joints go home
  bool pressed = digitalRead(BTN_A) == LOW;
  if (pressed && !wasPressed && millis() - lastPress > 200) {
    lastPress = millis();
    for (int i = 0; i < JOINTS; i++) {
      joints[i].target = joints[i].home;
    }
  }
  wasPressed = pressed;

  for (int i = 0; i < JOINTS; i++) {
    moveJoint(i);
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

void moveJoint(int i) {
  Joint &j = joints[i];
  if (j.angle != j.target && millis() - j.lastStep >= (unsigned long)j.stepMs) {
    j.lastStep = millis();
    j.angle += j.angle < j.target ? 1 : -1;
    servos[i].write(j.angle);
  }
}

// "angle target" for every joint: "120 120 90 45" fits into the 20 bytes of one notification
bool updateState() {
  String state = "";
  for (int i = 0; i < JOINTS; i++) {
    if (i > 0) {
      state += " ";
    }
    state += String(joints[i].angle) + " " + String(joints[i].target);
  }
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
  for (int i = 0; i < JOINTS; i++) {
    oled.setCursorXY(0, 12 + i * 12);
    oled.print(joints[i].name);
    oled.print(": ");
    oled.print(joints[i].angle);
    if (joints[i].angle != joints[i].target) {
      oled.print(" -> ");
      oled.print(joints[i].target);
    }
  }
  oled.update();
}
