// Lesson 23: answer key - the car drives straight (trim) and draws a square, RGB shows the state
#include <GyverOLED.h>

#define LEFT_IN1 10
#define LEFT_IN2 11
#define RIGHT_IN3 12
#define RIGHT_IN4 13
#define BTN_A 43
#define BTN_B 44
#define RGB_PIN 48
#define MOTORS 2
#define PWM_FREQ 1000
#define PWM_BITS 10
#define MAX_DUTY 1023
// Replace 30 with YOUR number from the experiment: below it the wheel only hums
#define START_PCT 30
// Soft start: 5 % every 20 ms, 0 -> 100 % takes 0.4 s, easier for the boost module
#define RAMP_STEP 5
#define RAMP_MS 20
#define COUNTDOWN_MS 2000
#define SPEED 60
#define SIDE_MS 1200         // one side of the square
#define TURN_MS 400          // 90 degrees: find YOUR number on the floor
#define SIDES 4

#define STATE_IDLE 0
#define STATE_COUNTDOWN 1
#define STATE_DRIVE 2

struct Motor {
  int in1;
  int in2;
  int speed;   // now: -100..100 %, minus = backwards
  int target;  // where the ramp is going
  int trim;    // 100 = as is, 92 = this wheel is too fast, give it 92 %
  unsigned long lastStep;
};

struct Step {
  const char* name;
  int left;
  int right;
  int ms;
};

Motor motors[MOTORS] = {
  {LEFT_IN1, LEFT_IN2, 0, 0, 100, 0},
  {RIGHT_IN3, RIGHT_IN4, 0, 0, 92, 0}
};

// One side of the square and one turn; the pause lets the car stop before the turn
Step route[] = {
  {"Вперёд", SPEED, SPEED, SIDE_MS},
  {"Стоп", 0, 0, 400},
  {"Налево", -SPEED, SPEED, TURN_MS},
  {"Стоп", 0, 0, 400}
};
#define STEPS (sizeof(route) / sizeof(route[0]))

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
int state = STATE_IDLE;
int current = 0;
int side = 0;  // 0..3: which side of the square
unsigned long stateStarted = 0;  // when the countdown or the current step began
bool lowPower = false;           // the last reset was a brownout
bool aDown = false;
bool bDown = false;
bool screenDirty = true;
unsigned long lastScreen = 0;

void setup() {
  Serial.begin(115200);
  lowPower = esp_reset_reason() == ESP_RST_BROWNOUT;
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  for (int i = 0; i < MOTORS; i++) {
    ledcAttach(motors[i].in1, PWM_FREQ, PWM_BITS);
    ledcAttach(motors[i].in2, PWM_FREQ, PWM_BITS);
  }
  oled.init(8, 9);
  Wire.setClock(400000);
  showRgb();
}

void loop() {
  bool a = clicked(BTN_A, aDown);
  bool b = clicked(BTN_B, bDown);
  if (state != STATE_IDLE && (a || b)) {
    stopCar();
  } else if (a) {
    lowPower = false;
    side = 0;
    setState(STATE_COUNTDOWN);
  }

  if (state == STATE_COUNTDOWN && millis() - stateStarted >= COUNTDOWN_MS) {
    startStep(0);
  } else if (state == STATE_DRIVE && millis() - stateStarted >= route[current].ms) {
    if (current + 1 < STEPS) {
      startStep(current + 1);
    } else if (side + 1 < SIDES) {
      side++;
      startStep(0);
    } else {
      stopCar();
    }
  }

  for (int i = 0; i < MOTORS; i++) {
    updateMotor(i);
  }

  if (screenDirty && millis() - lastScreen > 150) {
    lastScreen = millis();
    screenDirty = false;
    showCar();
  }
}

void setState(int s) {
  state = s;
  stateStarted = millis();
  screenDirty = true;
  showRgb();
}

// Red: stands, yellow: countdown, green: drives
void showRgb() {
  if (state == STATE_IDLE) {
    rgbLedWrite(RGB_PIN, 30, 0, 0);
  } else if (state == STATE_COUNTDOWN) {
    rgbLedWrite(RGB_PIN, 30, 20, 0);
  } else {
    rgbLedWrite(RGB_PIN, 0, 30, 0);
  }
}

void startStep(int n) {
  current = n;
  setState(STATE_DRIVE);
  drive(route[n].left, route[n].right);
}

// Only sets the targets, updateMotor() does the driving
void drive(int left, int right) {
  motors[0].target = constrain(left, -100, 100) * motors[0].trim / 100;
  motors[1].target = constrain(right, -100, 100) * motors[1].trim / 100;
}

// Emergency stop: no ramp
void stopCar() {
  for (int i = 0; i < MOTORS; i++) {
    motors[i].target = 0;
    motors[i].speed = 0;
    writeMotor(i);
  }
  setState(STATE_IDLE);
}

// One small step towards the target, like moveJoint() in lesson 20
void updateMotor(int i) {
  Motor& m = motors[i];
  if (m.speed == m.target || millis() - m.lastStep < RAMP_MS) {
    return;
  }
  m.lastStep = millis();
  if (m.speed < m.target) {
    m.speed = min(m.speed + RAMP_STEP, m.target);
  } else {
    m.speed = max(m.speed - RAMP_STEP, m.target);
  }
  writeMotor(i);
}

// 1..100 % becomes START_PCT..100 % of duty: 1 % already moves the wheel
void writeMotor(int i) {
  Motor& m = motors[i];
  int duty = 0;
  if (m.speed != 0) {
    duty = map(abs(m.speed), 1, 100, START_PCT * MAX_DUTY / 100, MAX_DUTY);
  }
  if (m.speed >= 0) {
    ledcWrite(m.in2, 0);
    ledcWrite(m.in1, duty);
  } else {
    ledcWrite(m.in1, 0);
    ledcWrite(m.in2, duty);
  }
}

void showCar() {
  oled.clear();
  oled.setScale(2);
  oled.setCursorXY(0, 0);
  if (state == STATE_IDLE) {
    oled.print("A - старт");
  } else if (state == STATE_COUNTDOWN) {
    oled.print("Готовься");
  } else {
    oled.print(route[current].name);
  }
  oled.setScale(1);
  oled.setCursorXY(0, 24);
  if (lowPower) {
    oled.print("Просадка питания!");
  } else if (state == STATE_DRIVE) {
    oled.print("Л ");
    oled.print(motors[0].target);
    oled.print("  П ");
    oled.print(motors[1].target);
    oled.print("  бок ");
    oled.print(side + 1);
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
