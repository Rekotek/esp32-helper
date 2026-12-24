// Lesson 24: answer key - speed buttons on the page, RGB shows who is in charge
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
#define RGB_PIN 48
#define MOTORS 2
#define PWM_FREQ 1000
#define PWM_BITS 10
#define MAX_DUTY 1023
// Replace 30 with YOUR number from lesson 23
#define START_PCT 30
#define RAMP_STEP 5
#define RAMP_MS 20
#define LOST_MS 500      // the page repeats the command every 150 ms, so three in a row are lost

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
int maxSpeed = 60;              // joystick at the edge = this many percent
bool lost = false;              // the car stopped itself: no commands
bool blocked = false;           // stopped by a button, waits until the finger leaves the joystick
bool lowPower = false;          // the last reset was a brownout
bool aDown = false;
bool bDown = false;
int shownColor = -1;            // RGB is written only when the colour changes
bool screenDirty = true;
unsigned long lastScreen = 0;

// Declared up front only as a list of the page handlers: the IDE would add them itself
void handleRoot();
void handleDrive();
void handleLimit();
void sendState();

const char PAGE[] = R"rawliteral(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;text-align:center;font-size:22px;margin:12px;
user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
#pad{position:relative;width:280px;height:280px;margin:16px auto;border-radius:24px;
background:#E2DED2;touch-action:none}
#knob{position:absolute;left:95px;top:95px;width:90px;height:90px;border-radius:50%;
background:#2F6FB0;pointer-events:none}
button{font-size:22px;margin:4px;padding:14px 16px;border:0;border-radius:12px;
background:#14213D;color:white}
#st{color:#D9772B;font-weight:bold}</style></head><body>
<h2>%NAME%</h2>
<div id="pad"><div id="knob"></div></div>
<p id="st">...</p>
<p><button onclick="speed(40)">Тихо</button><button onclick="speed(60)">Обычно</button>
<button onclick="speed(80)">Быстро</button></p>
<script>
let pad = document.getElementById('pad'), knob = document.getElementById('knob');
let st = document.getElementById('st');
let x = 0, y = 0;   // joystick, -100..100: right and up are plus
let held = false;   // the finger is on the joystick
let busy = false;   // one request on the way, never more
let want = null;    // the newest command waiting to be sent
let cmds = [];      // button presses are never thrown away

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

function speed(v) {
  cmds.push('/limit?v=' + v);
  next();
}

function next() {
  if (busy) return;
  let url;
  if (want != null && want != '/state') {
    url = want;  // the joystick goes first: it may be a stop
    want = null;
  } else if (cmds.length > 0) {
    url = cmds.shift();
  } else {
    url = want;
    want = null;
  }
  if (url == null) return;
  busy = true;
  let stop = new AbortController();
  let timer = setTimeout(() => stop.abort(), 1000);  // no answer in 1 s: do not wait any longer
  fetch(url, {signal: stop.signal, cache: 'no-store'}).then(r => r.text()).then(show)
    .catch(() => { st.textContent = 'Нет связи'; })
    .finally(() => { clearTimeout(timer); busy = false; next(); });
}

// The board answers "left right blocked maxSpeed"
function show(text) {
  let v = text.split(' ');
  if (v[2] == '1') {
    st.textContent = 'Стоп с кнопки: отпусти джойстик';
  } else {
    st.textContent = 'Левое ' + v[0] + ', правое ' + v[1] + ', до ' + v[3] + ' %';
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
  for (int i = 0; i < MOTORS; i++) {
    ledcAttach(motors[i].in1, PWM_FREQ, PWM_BITS);
    ledcAttach(motors[i].in2, PWM_FREQ, PWM_BITS);
  }
  oled.init(8, 9);
  Wire.setClock(400000);
  WiFi.softAP(AP_NAME, AP_PASS, AP_CHANNEL);
  server.on("/", handleRoot);
  server.on("/drive", handleDrive);
  server.on("/limit", handleLimit);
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

  bool a = clicked(BTN_A, aDown);
  bool b = clicked(BTN_B, bDown);
  if ((a || b) && carDrives()) {
    blocked = true;
    stopCar();
  }

  for (int i = 0; i < MOTORS; i++) {
    updateMotor(i);
  }
  showRgb();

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
    drive(left * maxSpeed / 100, right * maxSpeed / 100);
  }
  sendState();
}

// /limit?v=40; the joystick picks the new limit up with its next command
void handleLimit() {
  maxSpeed = constrain(server.arg("v").toInt(), 20, 80);
  sendState();
}

void sendState() {
  String s = String(motors[0].speed) + " " + String(motors[1].speed);
  s += " " + String(blocked ? 1 : 0);
  s += " " + String(maxSpeed);
  server.send(200, "text/plain", s);
}

// The car drives but the phone has been silent for LOST_MS: stop without waiting for anybody
void checkLink() {
  if (carDrives() && millis() - lastCommand > LOST_MS) {
    lost = true;
    stopCar();
  }
}

// Red: the phone is lost, yellow: stopped by a button, green: drives, blue: waits
void showRgb() {
  int color = 0;
  if (lost) {
    color = 1;
  } else if (blocked) {
    color = 2;
  } else if (carDrives()) {
    color = 3;
  }
  if (color == shownColor) {
    return;
  }
  shownColor = color;
  if (color == 1) {
    rgbLedWrite(RGB_PIN, 30, 0, 0);
  } else if (color == 2) {
    rgbLedWrite(RGB_PIN, 30, 20, 0);
  } else if (color == 3) {
    rgbLedWrite(RGB_PIN, 0, 30, 0);
  } else {
    rgbLedWrite(RGB_PIN, 0, 0, 30);
  }
}

bool carDrives() {
  return motors[0].target != 0 || motors[1].target != 0;
}

// Only sets the targets, updateMotor() does the driving
void drive(int left, int right) {
  motors[0].target = constrain(left, -100, 100) * motors[0].trim / 100;
  motors[1].target = constrain(right, -100, 100) * motors[1].trim / 100;
  screenDirty = true;
}

// Emergency stop: no ramp
void stopCar() {
  for (int i = 0; i < MOTORS; i++) {
    motors[i].target = 0;
    motors[i].speed = 0;
    writeMotor(i);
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
    oled.print("Л ");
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
