// Lesson 25: answer key - the page shows the distance, the car slows down before the wall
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
#define TRIG_PIN 5
#define ECHO_PIN 6       // HC-SR04P on 3V3 only: a 5 V echo burns the pin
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
#define MAX_SPEED 60     // joystick at the edge = 60 %, easier for the boost module
#define LOST_MS 500      // the page repeats the command every 150 ms, so three in a row are lost
#define PING_MS 60       // the sensor needs a pause or it hears its old echo
#define ECHO_WAIT_US 12000  // about 2 m there and back, we do not look further
#define FAR_CM 200
#define STOP_CM 25
#define SLOW_CM 80       // from here the car goes slower and slower
#define CREEP_PCT 40     // this part of the speed is left right before the wall
#define GO_CM 30

struct Motor {
  int in1;
  int in2;
  int speed;   // now: -100..100 %, minus = backwards
  int target;  // where the ramp is going
  int trim;    // your numbers from lesson 23, 100 = as is
  unsigned long lastStep;
};

Motor motors[MOTORS] = {
  {LEFT_IN1, LEFT_IN2, 0, 0, 100, 0},
  {RIGHT_IN3, RIGHT_IN4, 0, 0, 100, 0}
};

WebServer server(80);
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
unsigned long lastCommand = 0;  // when the last /drive came
bool lost = false;              // the car stopped itself: no commands
bool blocked = false;           // stopped by a button, waits until the finger leaves the joystick
int pings[3] = {FAR_CM, FAR_CM, FAR_CM};  // the last three measurements
int distance = FAR_CM;          // the middle one of them, cm
unsigned long lastPing = 0;
bool wall = false;              // too close: no way forward
int way = 0;                    // left + right of the last command: above 0 = forward
bool lowPower = false;          // the last reset was a brownout
bool aDown = false;
bool bDown = false;
bool screenDirty = true;
unsigned long lastScreen = 0;

// Declared up front only as a list of the page handlers: the IDE would add them itself
void handleRoot();
void handleDrive();
void sendState();

const char PAGE[] = R"rawliteral(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;text-align:center;font-size:22px;margin:12px;
user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
#pad{position:relative;width:280px;height:280px;margin:16px auto;border-radius:24px;
background:#E2DED2;touch-action:none}
#knob{position:absolute;left:95px;top:95px;width:90px;height:90px;border-radius:50%;
background:#2F6FB0;pointer-events:none}
#st{color:#D9772B;font-weight:bold}</style></head><body>
<h2>%NAME%</h2>
<div id="pad"><div id="knob"></div></div>
<p id="st">...</p>
<script>
let pad = document.getElementById('pad'), knob = document.getElementById('knob');
let st = document.getElementById('st');
let x = 0, y = 0;   // joystick, -100..100: right and up are plus
let held = false;   // the finger is on the joystick
let busy = false;   // one request on the way, never more
let want = null;    // the newest command waiting to be sent

function limit(v) {
  return Math.round(Math.max(-100, Math.min(100, v)));
}

// Forward gives both wheels the same, turning adds to one wheel and takes from the other
function command() {
  return '/drive?l=' + limit(y + x) + '&r=' + limit(y - x);
}

function move(e) {
  let p = pad.getBoundingClientRect();
  x = limit((e.clientX - p.left - p.width / 2) / (p.width / 2) * 100);
  y = limit((p.top + p.height / 2 - e.clientY) / (p.height / 2) * 100);
  if (Math.abs(x) < 12) x = 0;  // a finger is never exactly in the middle
  if (Math.abs(y) < 12) y = 0;
  send();
}

function release() {
  held = false;
  x = 0;
  y = 0;
  send();
}

function send() {
  knob.style.left = 95 + x * 0.95 + 'px';
  knob.style.top = 95 - y * 0.95 + 'px';
  want = command();
  next();
}

function next() {
  if (busy || want == null) return;
  let url = want;
  want = null;
  busy = true;
  let stop = new AbortController();
  let timer = setTimeout(() => stop.abort(), 1000);  // no answer in 1 s: do not wait any longer
  fetch(url, {signal: stop.signal, cache: 'no-store'}).then(r => r.text()).then(show)
    .catch(() => { st.textContent = 'Нет связи'; })
    .finally(() => { clearTimeout(timer); busy = false; next(); });
}

// The board answers "left right blocked wall distance"
function show(text) {
  let v = text.split(' ');
  if (v[2] == '1') {
    st.textContent = 'Стоп с кнопки: отпусти джойстик';
  } else if (v[3] == '1') {
    st.textContent = 'Стена! ' + v[4] + ' см: только назад или поворот';
  } else {
    st.textContent = v[4] + ' см. Левое ' + v[0] + ', правое ' + v[1];
  }
}

pad.onpointerdown = e => { held = true; pad.setPointerCapture(e.pointerId); move(e); };
pad.onpointermove = e => { if (held) move(e); };
pad.onpointerup = release;
pad.onpointercancel = release;

// While the finger is down the command is repeated even if the finger does not move
setInterval(() => { if (held) send(); }, 150);
// Otherwise only ask how the car is doing: /state does not count as a command
setInterval(() => { if (!held && want == null) { want = '/state'; next(); } }, 500);
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(1000);
  lowPower = esp_reset_reason() == ESP_RST_BROWNOUT;
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  for (int i = 0; i < MOTORS; i++) {
    ledcAttach(motors[i].in1, PWM_FREQ, PWM_BITS);
    ledcAttach(motors[i].in2, PWM_FREQ, PWM_BITS);
  }
  oled.init(8, 9);
  Wire.setClock(400000);
  WiFi.softAP(AP_NAME, AP_PASS, AP_CHANNEL);
  server.on("/", handleRoot);
  server.on("/drive", handleDrive);
  server.on("/state", sendState);
  server.begin();
  Serial.print("Сеть ");
  Serial.print(AP_NAME);
  Serial.print(", открой http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
  checkLink();
  checkWall();

  bool a = clicked(BTN_A, aDown);
  bool b = clicked(BTN_B, bDown);
  if ((a || b) && carDrives()) {
    blocked = true;
    stopCar();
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

void handleRoot() {
  String page = PAGE;
  page.replace("%NAME%", AP_NAME);
  server.send(200, "text/html", page);
}

// /drive?l=80&r=30 - joystick percents; 0 and 0 means the finger is off
void handleDrive() {
  lastCommand = millis();
  lost = false;
  lowPower = false;
  int left = constrain(server.arg("l").toInt(), -100, 100);
  int right = constrain(server.arg("r").toInt(), -100, 100);
  if (left == 0 && right == 0) {
    blocked = false;
  }
  if (!blocked) {
    drive(left * MAX_SPEED / 100, right * MAX_SPEED / 100);
  }
  sendState();
}

void sendState() {
  String s = String(motors[0].speed) + " " + String(motors[1].speed);
  s += " " + String(blocked ? 1 : 0);
  s += " " + String(wall ? 1 : 0) + " " + String(distance);
  server.send(200, "text/plain", s);
}

// The car drives but the phone has been silent for LOST_MS: stop without waiting for anybody
void checkLink() {
  if (carDrives() && millis() - lastCommand > LOST_MS) {
    lost = true;
    stopCar();
  }
}

// Two of the last three measurements must agree: one wrong echo changes nothing
void checkWall() {
  if (millis() - lastPing < PING_MS) {
    return;
  }
  lastPing = millis();
  pings[0] = pings[1];
  pings[1] = pings[2];
  pings[2] = readCm();
  int cm = middle(pings[0], pings[1], pings[2]);
  if (cm != distance) {
    distance = cm;
    screenDirty = true;
  }

  // Two borders instead of one: at 25 cm sharp the car would twitch
  if (distance < STOP_CM) {
    wall = true;
  } else if (distance > GO_CM) {
    wall = false;
  }
  if (wall && way > 0) {
    stopCar();
  }
}

// Centimetres to the wall; no echo within ECHO_WAIT_US means "far"
int readCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, ECHO_WAIT_US);
  if (us == 0) {
    return FAR_CM;
  }
  return us / 58;
}

// The middle one of three numbers
int middle(int a, int b, int c) {
  return max(min(a, b), min(max(a, b), c));
}

bool carDrives() {
  return motors[0].target != 0 || motors[1].target != 0;
}

// 100 % far away, CREEP_PCT right before STOP_CM
int slowPart() {
  int cm = constrain(distance, STOP_CM, SLOW_CM);
  return map(cm, STOP_CM, SLOW_CM, CREEP_PCT, 100);
}

// Only sets the targets, updateMotor() does the driving
void drive(int left, int right) {
  if (wall && left + right > 0) {  // back and turning on the spot are allowed
    left = 0;
    right = 0;
  }
  if (left + right > 0) {
    int part = slowPart();
    left = left * part / 100;
    right = right * part / 100;
  }
  way = left + right;
  motors[0].target = constrain(left, -100, 100) * motors[0].trim / 100;
  motors[1].target = constrain(right, -100, 100) * motors[1].trim / 100;
  screenDirty = true;
}

// Emergency stop: the brake row of the DRV8833 table, both inputs at 1
void stopCar() {
  way = 0;
  for (int i = 0; i < MOTORS; i++) {
    motors[i].target = 0;
    motors[i].speed = 0;
    ledcWrite(motors[i].in1, MAX_DUTY);
    ledcWrite(motors[i].in2, MAX_DUTY);
  }
  screenDirty = true;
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
  if (lost) {
    oled.print("Нет связи");
  } else if (blocked) {
    oled.print("Стоп");
  } else if (wall) {
    oled.print("Стена");
  } else if (carDrives()) {
    oled.print("Едет");
  } else {
    oled.print(AP_NAME);
  }
  oled.setScale(1);
  oled.setCursorXY(0, 24);
  if (lowPower) {
    oled.print("Просадка питания!");
  } else {
    oled.print(distance);
    oled.print(" см  Л ");
    oled.print(motors[0].target);
    oled.print("  П ");
    oled.print(motors[1].target);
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
