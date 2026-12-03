// Lesson 21: answer key - RGB shows what the arm does, both joints reach every pose together
// A click: choose the joint      A hold 1 s: erase all poses
// B click: remember the pose     B hold 1 s: play / stop
#include <ESP32Servo.h>
#include <GyverOLED.h>

#define BASE_PIN 12
#define SHOULDER_PIN 13
#define POT 1
#define BTN_A 43
#define BTN_B 44
#define RGB_PIN 48
#define JOINTS 2
#define MAX_POSES 10
#define PAUSE_MS 500   // how long the arm stands in every pose
#define HOLD_MS 1000   // a press this long is a "hold", not a click

#define PRESS_NONE 0
#define PRESS_CLICK 1
#define PRESS_HOLD 2

#define GREEN 0   // standing
#define YELLOW 1  // moving
#define BLUE 2    // playing
#define WHITE 3   // a pose is remembered
#define RED 4     // memory is full or erased

struct Joint {
  const char* name;
  int pin;
  int angle;   // where the servo is now
  int target;  // where it is going
  int minAngle;
  int maxAngle;
  int home;    // the angle of the home pose
  int stepMs;    // milliseconds per 1 degree: more = slower
  int normalMs;  // stepMs for the potentiometer
  unsigned long lastStep;
};

struct Pose {
  int angle[JOINTS];  // base, shoulder
};

struct Button {
  int pin;
  bool down;
  unsigned long pressedAt;
  bool holdDone;  // the hold was already reported for this press
};

Joint joints[JOINTS] = {
  {"Основание", BASE_PIN, 90, 90, 20, 160, 90, 20, 20, 0},
  {"Плечо", SHOULDER_PIN, 90, 90, 40, 140, 120, 12, 12, 0}
};

Pose poses[MAX_POSES];
int poseCount = 0;
Button btnA = {BTN_A, false, 0, false};
Button btnB = {BTN_B, false, 0, false};

Servo servos[JOINTS];
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
int selected = 0;      // which joint the potentiometer moves
int potAngle = -1;     // the last accepted potentiometer angle
bool playing = false;
int current = 0;       // the pose being played
unsigned long arrivedAt = 0;  // 0 = still driving
unsigned long flashUntil = 0;  // a short flash after B or a full memory
int flashColor = WHITE;
int shownColor = -1;           // what the LED shows now
bool screenDirty = true;
unsigned long lastScreen = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  Wire.setClock(400000);
  for (int i = 0; i < JOINTS; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(joints[i].pin, 500, 2400);
    servos[i].write(joints[i].angle);
  }
}

void loop() {
  int a = readButton(btnA);
  int b = readButton(btnB);

  if (a == PRESS_CLICK && !playing) {
    selected = (selected + 1) % JOINTS;
    screenDirty = true;
  }
  if (a == PRESS_HOLD && !playing) {
    poseCount = 0;
    screenDirty = true;
    flash(RED, 500);
    Serial.println("Все позы стёрты");
  }
  if (b == PRESS_CLICK && !playing) {
    rememberPose();
  }
  if (b == PRESS_HOLD) {
    if (playing) {
      stopPlaying();
    } else {
      startPlaying();
    }
  }

  if (playing) {
    playStep();
  } else {
    followPot();
  }

  for (int i = 0; i < JOINTS; i++) {
    moveJoint(i);
  }
  showRgb();

  if (screenDirty && millis() - lastScreen > 150) {
    lastScreen = millis();
    screenDirty = false;
    showArm();
  }
}

// The pose is where the joints are going: the arm may still be on its way
void rememberPose() {
  if (poseCount == MAX_POSES) {
    Serial.println("Память полна");
    flash(RED, 500);
    return;
  }
  for (int i = 0; i < JOINTS; i++) {
    poses[poseCount].angle[i] = joints[i].target;
  }
  poseCount++;
  screenDirty = true;
  flash(WHITE, 150);
  Serial.printf("Поза %d: %d / %d\n", poseCount, joints[0].target, joints[1].target);
}

void startPlaying() {
  if (poseCount == 0) {
    Serial.println("Нет поз: сначала запомни хоть одну (B)");
    return;
  }
  playing = true;
  Serial.printf("Повтор: %d поз\n", poseCount);
  goToPose(0);
}

void stopPlaying() {
  playing = false;
  for (int i = 0; i < JOINTS; i++) {
    joints[i].stepMs = joints[i].normalMs;
  }
  potAngle = readPotAngle();  // the pot takes the arm back only after it is turned
  screenDirty = true;
  Serial.println("Стоп");
}

// Drive to the pose, wait PAUSE_MS there, then take the next one
void playStep() {
  if (arrivedAt == 0 && armStopped()) {
    arrivedAt = millis();
  }
  if (arrivedAt != 0 && millis() - arrivedAt >= PAUSE_MS) {
    goToPose((current + 1) % poseCount);
  }
}

// The slowest joint sets the time, the other one slows down to arrive together
void goToPose(int p) {
  current = p;
  screenDirty = true;
  int moveMs = 0;
  for (int i = 0; i < JOINTS; i++) {
    setTarget(i, poses[p].angle[i]);
    int distance = abs(joints[i].target - joints[i].angle);
    moveMs = max(moveMs, distance * joints[i].normalMs);
  }
  for (int i = 0; i < JOINTS; i++) {
    int distance = abs(joints[i].target - joints[i].angle);
    if (distance > 0) {
      joints[i].stepMs = moveMs / distance;
      joints[i].lastStep = millis();  // the first step also waits stepMs
    }
  }
  arrivedAt = 0;
}

void followPot() {
  int a = readPotAngle();
  if (abs(a - potAngle) >= 3) {  // the potentiometer was really turned, not just noise
    potAngle = a;
    setTarget(selected, a);
  }
}

void setTarget(int i, int a) {
  joints[i].target = constrain(a, joints[i].minAngle, joints[i].maxAngle);
  joints[i].stepMs = joints[i].normalMs;
  screenDirty = true;
}

bool armStopped() {
  for (int i = 0; i < JOINTS; i++) {
    if (joints[i].angle != joints[i].target) {
      return false;
    }
  }
  return true;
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
  if (!playing) {
    screenDirty = true;  // while playing, the screen changes only with the pose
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

void flash(int color, int ms) {
  flashColor = color;
  flashUntil = millis() + ms;
}

// A flash is more important than playing, playing than moving
void showRgb() {
  int color = GREEN;
  if (millis() < flashUntil) {
    color = flashColor;
  } else if (playing) {
    color = BLUE;
  } else if (!armStopped()) {
    color = YELLOW;
  }
  if (color == shownColor) {
    return;  // write to the LED only when the color changes
  }
  shownColor = color;
  if (color == GREEN) {
    rgbLedWrite(RGB_PIN, 0, 30, 0);
  } else if (color == YELLOW) {
    rgbLedWrite(RGB_PIN, 30, 20, 0);
  } else if (color == BLUE) {
    rgbLedWrite(RGB_PIN, 0, 0, 30);
  } else if (color == WHITE) {
    rgbLedWrite(RGB_PIN, 30, 30, 30);
  } else {
    rgbLedWrite(RGB_PIN, 30, 0, 0);
  }
}

// PRESS_CLICK when a short press is released, PRESS_HOLD once when the button is held HOLD_MS
int readButton(Button& btn) {
  bool down = digitalRead(btn.pin) == LOW;
  int result = PRESS_NONE;
  if (down && !btn.down) {
    btn.pressedAt = millis();
    btn.holdDone = false;
    delay(30);  // bounce
  }
  if (down && !btn.holdDone && millis() - btn.pressedAt >= HOLD_MS) {
    btn.holdDone = true;
    result = PRESS_HOLD;
  }
  if (!down && btn.down) {
    if (!btn.holdDone) {
      result = PRESS_CLICK;
    }
    delay(30);  // bounce
  }
  btn.down = down;
  return result;
}

void showArm() {
  oled.clear();
  oled.setScale(1);
  for (int i = 0; i < JOINTS; i++) {
    oled.setCursorXY(0, i * 11);
    oled.print(i == selected && !playing ? "> " : "  ");
    oled.print(joints[i].name);
    oled.setCursorXY(80, i * 11);
    oled.print(joints[i].angle);
  }
  oled.setCursorXY(0, 24);
  if (playing) {
    oled.print("Повтор ");
    oled.print(current + 1);
    oled.print("/");
    oled.print(poseCount);
  } else {
    oled.print("Поз: ");
    oled.print(poseCount);
    oled.print(" из ");
    oled.print(MAX_POSES);
  }
  oled.update();
}
