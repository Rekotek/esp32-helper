// Lesson 21: the arm plays poses from an array of structures, one after another
// A pose is played in two steps: drive until both joints arrive, then pause
#include <ESP32Servo.h>
#include <GyverOLED.h>

#define BASE_PIN 12
#define SHOULDER_PIN 13
#define BTN_A 43
#define JOINTS 2
#define POSES 5
#define PAUSE_MS 500  // how long the arm stands in every pose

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

struct Pose {
  const char* name;
  int angle[JOINTS];  // base, shoulder
};

Joint joints[JOINTS] = {
  {"Основание", BASE_PIN, 90, 90, 20, 160, 90, 20, 0},
  {"Плечо", SHOULDER_PIN, 90, 90, 40, 140, 120, 12, 0}
};

// Put the poses from your homework here
Pose poses[POSES] = {
  {"Домой", {90, 120}},
  {"Взять", {45, 55}},
  {"Поднять", {45, 120}},
  {"Перенести", {135, 120}},
  {"Положить", {135, 55}}
};

Servo servos[JOINTS];
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
int current = 0;            // the pose the arm is going to
bool playing = true;        // A stops and starts the playback
unsigned long poseStart = 0;
unsigned long arrivedAt = 0;  // 0 = still driving
bool aDown = false;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  oled.init(8, 9);
  Wire.setClock(400000);
  for (int i = 0; i < JOINTS; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(joints[i].pin, 500, 2400);
    servos[i].write(joints[i].angle);
  }
  startPose(0);
}

void loop() {
  if (clicked(BTN_A, aDown)) {
    playing = !playing;
    Serial.println(playing ? "Дальше" : "Пауза");
    showPose();
  }

  for (int i = 0; i < JOINTS; i++) {
    moveJoint(i);
  }

  if (arrivedAt == 0 && armStopped()) {
    arrivedAt = millis();
    Serial.printf("%s: доехала за %.1f с\n", poses[current].name, (arrivedAt - poseStart) / 1000.0);
  }
  if (playing && arrivedAt != 0 && millis() - arrivedAt >= PAUSE_MS) {
    startPose((current + 1) % POSES);
  }
}

void startPose(int p) {
  current = p;
  for (int i = 0; i < JOINTS; i++) {
    joints[i].target = constrain(poses[p].angle[i], joints[i].minAngle, joints[i].maxAngle);
  }
  poseStart = millis();
  arrivedAt = 0;
  showPose();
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
}

// The screen changes only when a new pose starts: it does not slow the joints
void showPose() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 4);
  oled.print(current + 1);
  oled.print("/");
  oled.print(POSES);
  oled.print(" ");
  oled.print(poses[current].name);
  oled.setCursorXY(0, 20);
  oled.print(poses[current].angle[0]);
  oled.print(" / ");
  oled.print(poses[current].angle[1]);
  if (!playing) {
    oled.print("  пауза");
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
