// Lesson 22, teacher demo: 8 servos through a PCA9685 board, the same Joint and Pose as in our arm
// PCA9685: VCC - 3V3, GND - GND, SDA - 8, SCL - 9, V+ - servo power 5 V (not from the board!)
// Poses are a safe guess: change them to fit your robot, one servo at a time
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

#define JOINTS 8
#define POSES 3
#define PAUSE_MS 500

struct Joint {
  int channel;  // PCA9685 output 0..15 instead of a GPIO pin
  int angle;
  int target;
  int minAngle;
  int maxAngle;
  int stepMs;
  unsigned long lastStep;
};

struct Pose {
  const char* name;
  int angle[JOINTS];
};

Joint joints[JOINTS] = {
  {0, 90, 90, 45, 135, 15, 0}, {1, 90, 90, 45, 135, 15, 0},
  {2, 90, 90, 45, 135, 15, 0}, {3, 90, 90, 45, 135, 15, 0},
  {4, 90, 90, 45, 135, 15, 0}, {5, 90, 90, 45, 135, 15, 0},
  {6, 90, 90, 45, 135, 15, 0}, {7, 90, 90, 45, 135, 15, 0}
};

Pose poses[POSES] = {
  {"Ровно", {90, 90, 90, 90, 90, 90, 90, 90}},
  {"Волна", {60, 120, 60, 120, 60, 120, 60, 120}},
  {"Наоборот", {120, 60, 120, 60, 120, 60, 120, 60}}
};

Adafruit_PWMServoDriver pca(0x40);  // the OLED at 0x3C can stay on the same wires
int current = 0;
unsigned long arrivedAt = 0;

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 9);
  pca.begin();
  pca.setOscillatorFrequency(27000000);  // as in the library example; real chips are 23..27 MHz
  pca.setPWMFreq(50);
  for (int i = 0; i < JOINTS; i++) {
    writeAngle(i);
    delay(300);  // one servo at a time: 8 starting together can reset the power supply
  }
  startPose(0);
}

void loop() {
  for (int i = 0; i < JOINTS; i++) {
    moveJoint(i);
  }
  if (armStopped()) {
    if (arrivedAt == 0) {
      arrivedAt = millis();
    } else if (millis() - arrivedAt >= PAUSE_MS) {
      startPose((current + 1) % POSES);
    }
  }
}

void startPose(int p) {
  current = p;
  for (int i = 0; i < JOINTS; i++) {
    joints[i].target = constrain(poses[p].angle[i], joints[i].minAngle, joints[i].maxAngle);
  }
  arrivedAt = 0;
  Serial.println(poses[p].name);
}

void moveJoint(int i) {
  Joint& j = joints[i];
  if (j.angle == j.target || millis() - j.lastStep < j.stepMs) {
    return;
  }
  j.lastStep = millis();
  j.angle += (j.angle < j.target) ? 1 : -1;
  writeAngle(i);
}

bool armStopped() {
  for (int i = 0; i < JOINTS; i++) {
    if (joints[i].angle != joints[i].target) {
      return false;
    }
  }
  return true;
}

// The same pulse range as servos[i].attach(pin, 500, 2400)
void writeAngle(int i) {
  pca.writeMicroseconds(joints[i].channel, map(joints[i].angle, 0, 180, 500, 2400));
}
