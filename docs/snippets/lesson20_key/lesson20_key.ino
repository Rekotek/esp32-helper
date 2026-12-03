// Lesson 20: answer key - arm with its own limits, B = home pose, RGB shows movement
#include <ESP32Servo.h>
#include <GyverOLED.h>

#define BASE_PIN 12
#define SHOULDER_PIN 13
#define POT 1
#define BTN_A 43
#define BTN_B 44
#define RGB_PIN 48
#define JOINTS 2

struct Joint {
  const char* name;
  int pin;
  int angle;   // where the servo is now
  int target;  // where it is going
  int minAngle;
  int maxAngle;
  int home;    // the angle of the home pose
  int stepMs;  // milliseconds per 1 degree: more = slower
  unsigned long lastStep;
};

Joint joints[JOINTS] = {
  // Limits of OUR arm: found with the potentiometer and the Serial monitor
  {"Основание", BASE_PIN, 90, 90, 20, 160, 90, 20, 0},
  {"Плечо", SHOULDER_PIN, 90, 90, 40, 140, 120, 12, 0}
};

Servo servos[JOINTS];
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
int selected = 0;      // which joint the potentiometer moves
int potAngle = -1;     // the last accepted potentiometer angle
bool aDown = false;
bool bDown = false;
bool wasMoving = true;
bool screenDirty = true;
unsigned long lastScreen = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  Wire.setClock(400000);  // 400 kHz: the screen is drawn in ~14 ms instead of ~55 ms
  for (int i = 0; i < JOINTS; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(joints[i].pin, 500, 2400);
    servos[i].write(joints[i].angle);
  }
}

void loop() {
  if (clicked(BTN_A, aDown)) {
    selected = (selected + 1) % JOINTS;
    screenDirty = true;
    Serial.printf("Ручка двигает: %s\n", joints[selected].name);
  }

  if (clicked(BTN_B, bDown)) {
    goHome();
  }

  int a = readPotAngle();
  if (abs(a - potAngle) >= 3) {  // the potentiometer was really turned, not just noise
    potAngle = a;
    setTarget(selected, a);
  }

  for (int i = 0; i < JOINTS; i++) {
    moveJoint(i);
  }

  showMoving();

  if (screenDirty && millis() - lastScreen > 150) {
    lastScreen = millis();
    screenDirty = false;
    showJoints();
  }
}

// Both joints go to the home pose; the potentiometer takes over when it is turned again
void goHome() {
  for (int i = 0; i < JOINTS; i++) {
    setTarget(i, joints[i].home);
  }
  Serial.println("Домой");
}

// Yellow while any joint is moving, green when the arm stands still
void showMoving() {
  bool moving = false;
  for (int i = 0; i < JOINTS; i++) {
    if (joints[i].angle != joints[i].target) {
      moving = true;
    }
  }
  if (moving != wasMoving) {  // write to the LED only when the state changes
    wasMoving = moving;
    if (moving) {
      rgbLedWrite(RGB_PIN, 30, 20, 0);
    } else {
      rgbLedWrite(RGB_PIN, 0, 30, 0);
    }
  }
}

void setTarget(int i, int a) {
  joints[i].target = constrain(a, joints[i].minAngle, joints[i].maxAngle);
  screenDirty = true;
}

// One degree towards the target, but not more often than once per stepMs
void moveJoint(int i) {
  Joint& j = joints[i];
  if (j.angle == j.target || millis() - j.lastStep < j.stepMs) {
    return;
  }
  j.lastStep = millis();
  if (j.angle < j.target) {
    j.angle++;
  } else {
    j.angle--;
  }
  servos[i].write(j.angle);
  screenDirty = true;
  if (j.angle == j.target) {
    Serial.printf("%s: %d\n", j.name, j.angle);
  }
}

// Average of 16 readings: a single analogRead jumps by a few units
int readPotAngle() {
  long sum = 0;
  for (int k = 0; k < 16; k++) {
    sum += analogRead(POT);
  }
  return map(sum / 16, 0, 4095, 0, 180);
}

void showJoints() {
  oled.clear();
  oled.setScale(1);
  for (int i = 0; i < JOINTS; i++) {
    int y = 4 + i * 16;
    oled.setCursorXY(0, y);
    oled.print(i == selected ? "> " : "  ");
    oled.print(joints[i].name);
    oled.setCursorXY(80, y);
    oled.print(joints[i].angle);
    if (joints[i].angle != joints[i].target) {
      oled.print(">");
      oled.print(joints[i].target);
    }
  }
  oled.update();
}

bool clicked(int pin, bool& wasDown) {
  bool down = digitalRead(pin) == LOW;
  bool click = down && !wasDown;
  wasDown = down;
  if (click) {
    delay(30);  // bounce
  }
  return click;
}
