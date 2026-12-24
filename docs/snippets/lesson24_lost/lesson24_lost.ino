// Lesson 24: experiment - what the car does when the phone disappears
// Wheels in the air! Press "Вперёд" on the page, then switch Wi-Fi off on the phone
#include <WiFi.h>
#include <WebServer.h>
#include <GyverOLED.h>

#define AP_NAME "Car-1"  // your own board number!
#define AP_PASS "12345678"
#define AP_CHANNEL 1     // boards 1..4 take channels 1, 6, 11, 1
#define LEFT_IN1 10
#define LEFT_IN2 11
#define RIGHT_IN3 12
#define RIGHT_IN4 13
#define BTN_A 43
#define BTN_B 44
#define MOTORS 2
#define PWM_FREQ 1000
#define PWM_BITS 10
#define MAX_DUTY 1023
// Replace 30 with YOUR number from lesson 23
#define START_PCT 30
#define RAMP_STEP 5
#define RAMP_MS 20
#define TEST_SPEED 40

struct Motor {
  int in1;
  int in2;
  int speed;
  int target;
  int trim;
  unsigned long lastStep;
};

Motor motors[MOTORS] = {
  {LEFT_IN1, LEFT_IN2, 0, 0, 100, 0},
  {RIGHT_IN3, RIGHT_IN4, 0, 0, 100, 0}
};

WebServer server(80);
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
unsigned long lastCommand = 0;  // when the phone was heard last
unsigned long lastScreen = 0;
bool aDown = false;
bool bDown = false;

void handleRoot();
void handleGo();

const char PAGE[] = R"rawliteral(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;text-align:center;font-size:22px;margin:12px}
button{font-size:28px;margin:10px;padding:26px 30px;border:0;border-radius:12px;
background:#2F6FB0;color:white}
</style></head><body>
<h2>%NAME%</h2>
<button onclick="fetch('/go?v=1')">Вперёд</button>
<button onclick="fetch('/go?v=0')">Стоп</button>
</body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  for (int i = 0; i < MOTORS; i++) {
    ledcAttach(motors[i].in1, PWM_FREQ, PWM_BITS);
    ledcAttach(motors[i].in2, PWM_FREQ, PWM_BITS);
  }
  oled.init(8, 9);
  Wire.setClock(400000);
  WiFi.softAP(AP_NAME, AP_PASS, AP_CHANNEL);
  server.on("/", handleRoot);
  server.on("/go", handleGo);
  server.begin();
}

void loop() {
  server.handleClient();

  bool a = clicked(BTN_A, aDown);
  bool b = clicked(BTN_B, bDown);
  if (a || b) {
    stopCar();
  }

  for (int i = 0; i < MOTORS; i++) {
    updateMotor(i);
  }

  if (millis() - lastScreen > 200) {
    lastScreen = millis();
    showCar();
  }
}

void handleRoot() {
  String page = PAGE;
  page.replace("%NAME%", AP_NAME);
  server.send(200, "text/html", page);
}

void handleGo() {
  lastCommand = millis();
  if (server.arg("v") == "1") {
    drive(TEST_SPEED, TEST_SPEED);
  } else {
    drive(0, 0);
  }
  server.send(200, "text/plain", "ok");
}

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
}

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
  oled.print(motors[0].target != 0 ? "Едет" : "Стоит");
  oled.setScale(1);
  oled.setCursorXY(0, 24);
  if (lastCommand == 0) {
    oled.print(AP_NAME);
    oled.print(": жду телефон");
  } else {
    oled.print("Команда: ");
    oled.print((millis() - lastCommand) / 1000);
    oled.print(" с назад");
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
