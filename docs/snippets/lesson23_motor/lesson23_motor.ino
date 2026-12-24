// Lesson 23: experiment - the DRV8833 table by hand
// A picks the motor, B picks the mode, the knob sets the speed
// Wheels in the air! USB unplugged, battery on
#include <GyverOLED.h>

#define LEFT_IN1 10
#define LEFT_IN2 11
#define RIGHT_IN3 12
#define RIGHT_IN4 13
#define POT 1
#define BTN_A 43
#define BTN_B 44
#define MOTORS 2
#define MODES 4
#define PWM_FREQ 1000
#define PWM_BITS 10
#define MAX_DUTY 1023
#define MODE_FORWARD 0
#define MODE_BACK 1
#define MODE_COAST 2
#define MODE_BRAKE 3

struct Motor {
  const char* name;
  int in1;
  int in2;
};

Motor motors[MOTORS] = {
  {"Левый", LEFT_IN1, LEFT_IN2},
  {"Правый", RIGHT_IN3, RIGHT_IN4}
};

const char* modeNames[MODES] = {"вперёд", "назад", "выбег", "тормоз"};

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
int selected = 0;
int mode = MODE_COAST;  // nothing spins until B is pressed
int percent = -1;       // the last accepted knob position
bool aDown = false;
bool bDown = false;
bool changed = true;
unsigned long lastScreen = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  for (int i = 0; i < MOTORS; i++) {
    ledcAttach(motors[i].in1, PWM_FREQ, PWM_BITS);
    ledcAttach(motors[i].in2, PWM_FREQ, PWM_BITS);
  }
  oled.init(8, 9);
  Wire.setClock(400000);
}

void loop() {
  if (clicked(BTN_A, aDown)) {
    writePins(selected, 0, 0);  // the old motor must not keep spinning
    selected = (selected + 1) % MOTORS;
    mode = MODE_COAST;
    changed = true;
  }
  if (clicked(BTN_B, bDown)) {
    mode = (mode + 1) % MODES;
    changed = true;
  }
  int p = readPotPercent();
  if (abs(p - percent) >= 2) {
    percent = p;
    changed = true;
  }

  if (changed && millis() - lastScreen > 100) {
    lastScreen = millis();
    changed = false;
    applyMode();
  }
}

// One row of the DRV8833 table: which input gets PWM and which one stays at 0
void applyMode() {
  int duty = percent * MAX_DUTY / 100;
  int in1 = 0;
  int in2 = 0;
  if (mode == MODE_FORWARD) {
    in1 = duty;
  } else if (mode == MODE_BACK) {
    in2 = duty;
  } else if (mode == MODE_BRAKE) {
    in1 = MAX_DUTY;
    in2 = MAX_DUTY;
  }
  writePins(selected, in1, in2);
  showMotor(in1, in2);
}

void writePins(int i, int in1, int in2) {
  ledcWrite(motors[i].in1, in1);
  ledcWrite(motors[i].in2, in2);
}

int readPotPercent() {
  long sum = 0;
  for (int k = 0; k < 16; k++) {
    sum += analogRead(POT);
  }
  return map(sum / 16, 0, 4095, 0, 100);
}

void showMotor(int in1, int in2) {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(motors[selected].name);
  oled.print(": ");
  oled.print(modeNames[mode]);
  oled.setCursorXY(0, 12);
  oled.print("Ручка: ");
  oled.print(percent);
  oled.print("%");
  oled.setCursorXY(0, 24);
  oled.print("IN: ");
  oled.print(in1);
  oled.print(" / ");
  oled.print(in2);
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
