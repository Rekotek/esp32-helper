// Lesson 22: answer key - the page shows where the arm really is and sets its speed
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <GyverOLED.h>

#define AP_NAME "Arm-1"  // your own board number!
#define AP_PASS "12345678"
#define AP_CHANNEL 1     // boards 1..4 take channels 1, 6, 11, 1
#define BASE_PIN 12
#define SHOULDER_PIN 13
#define POT 1
#define BTN_A 43
#define BTN_B 44
#define JOINTS 2
#define MAX_POSES 10
#define PAUSE_MS 500
#define HOLD_MS 1000
#define PRESS_NONE 0
#define PRESS_CLICK 1
#define PRESS_HOLD 2

struct Joint {
  const char* name;
  int pin;
  int angle;
  int target;
  int minAngle;
  int maxAngle;
  int home;
  int stepMs;
  int normalMs;  // speed "x1"; stepMs = normalMs * speedPct / 100
  unsigned long lastStep;
};

struct Pose {
  int angle[JOINTS];
};

struct Button {
  int pin;
  bool down;
  unsigned long pressedAt;
  bool holdDone;
};

Joint joints[JOINTS] = {
  {"Основание", BASE_PIN, 90, 90, 20, 160, 90, 20, 20, 0},
  {"Плечо", SHOULDER_PIN, 90, 120, 40, 140, 120, 12, 12, 0}
};

Pose poses[MAX_POSES];
int poseCount = 0;
bool playing = false;
int current = 0;
unsigned long arrivedAt = 0;

Button btnA = {BTN_A, false, 0, false};
Button btnB = {BTN_B, false, 0, false};
Servo servos[JOINTS];
WebServer server(80);
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
int speedPct = 100;  // 200 = twice slower, 50 = twice faster
int selected = 0;
int potAngle = -1;
int phones = 0;
unsigned long lastPhones = 0;
bool screenDirty = true;
unsigned long lastScreen = 0;

// Declared up front only as a list of the page handlers: the IDE would add them itself
void handleRoot();
void handleSet();
void handleCmd();
void sendState();
void setTarget(int i, int a);
void moveJoint(int i);
bool armStopped();
void rememberPose();
void startPlaying();
void stopPlaying();
void clearPoses();
void goHome();
void startPose(int p);
void playPoses();
int readPotAngle();
int readButton(Button& b);
void showArm();

const char PAGE[] = R"rawliteral(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;text-align:center;font-size:22px;margin:12px}
input{width:90%;height:40px}
button{font-size:22px;margin:6px;padding:14px 18px;border:0;border-radius:12px;background:#2F6FB0;color:white}
#st{color:#D9772B;font-weight:bold}</style></head><body>
<h2>%NAME%</h2>
<p>Основание: <b id="bv">?</b>° <small>сейчас <span id="ba">?</span>°</small></p>
<input id="b" type="range" min="%BMIN%" max="%BMAX%" oninput="move()">
<p>Плечо: <b id="sv">?</b>° <small>сейчас <span id="sa">?</span>°</small></p>
<input id="s" type="range" min="%SMIN%" max="%SMAX%" oninput="move()">
<p id="st">...</p>
<p><button onclick="cmd('save')">Запомнить</button><button onclick="cmd('play')">Повтор</button><button onclick="cmd('stop')">Стоп</button></p>
<p><button onclick="cmd('home')">Домой</button><button onclick="cmd('clear')">Стереть</button></p>
<p><button onclick="cmd('speed&v=200')">Медленно</button><button onclick="cmd('speed&v=100')">Обычно</button><button onclick="cmd('speed&v=50')">Быстро</button></p>
<script>
let b = document.getElementById('b'), s = document.getElementById('s');
let bv = document.getElementById('bv'), sv = document.getElementById('sv'), st = document.getElementById('st');
let ba = document.getElementById('ba'), sa = document.getElementById('sa');
let busy = false;   // one request on the way, never more
let want = null;    // the newest slider position waiting to be sent
let cmds = [];      // button presses are never thrown away
let touched = 0;

function move() {
  touched = Date.now();
  bv.textContent = b.value;
  sv.textContent = s.value;
  want = '/set?b=' + b.value + '&s=' + s.value;
  next();
}

function cmd(c) {
  cmds.push('/cmd?c=' + c);
  next();
}

function next() {
  if (busy) return;
  let url;
  if (cmds.length > 0) {
    url = cmds.shift();
  } else {
    url = want;
    want = null;
  }
  if (url == null) return;
  busy = true;
  fetch(url).then(r => r.text()).then(show).catch(() => {}).finally(() => { busy = false; next(); });
}

// The board answers "base shoulder playing poses current baseNow shoulderNow"
function show(text) {
  let v = text.split(' ');
  if (Date.now() - touched > 1500) {  // do not pull the slider from under the finger
    b.value = v[0]; s.value = v[1];
    bv.textContent = v[0]; sv.textContent = v[1];
  }
  ba.textContent = v[5];
  sa.textContent = v[6];
  st.textContent = v[2] == '1' ? 'Повтор ' + (Number(v[4]) + 1) + '/' + v[3] : 'Поз: ' + v[3] + ' из 10';
}

// Every 0.5 s ask where the arm is: the knob or the replay may have moved it
setInterval(() => { if (!busy && want == null) { want = '/state'; next(); } }, 500);
want = '/state';
next();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  Wire.setClock(400000);
  for (int i = 0; i < JOINTS; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(joints[i].pin, 500, 2400);
    servos[i].write(joints[i].angle);
  }
  potAngle = readPotAngle();  // the knob takes over only after it is turned
  WiFi.softAP(AP_NAME, AP_PASS, AP_CHANNEL);
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/cmd", handleCmd);
  server.on("/state", sendState);
  server.begin();
  Serial.print("Сеть ");
  Serial.print(AP_NAME);
  Serial.print(", открой http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();

  int a = readButton(btnA);
  if (a == PRESS_CLICK) {
    selected = (selected + 1) % JOINTS;
    screenDirty = true;
  } else if (a == PRESS_HOLD) {
    clearPoses();
  }
  int b = readButton(btnB);
  if (b == PRESS_CLICK) {
    rememberPose();
  } else if (b == PRESS_HOLD) {
    playing ? stopPlaying() : startPlaying();
  }

  int k = readPotAngle();
  if (abs(k - potAngle) >= 3) {
    potAngle = k;
    if (!playing) {
      setTarget(selected, k);
    }
  }

  if (playing) {
    playPoses();
  }
  for (int i = 0; i < JOINTS; i++) {
    moveJoint(i);
  }

  if (millis() - lastPhones > 1000) {
    lastPhones = millis();
    int n = WiFi.softAPgetStationNum();
    if (n != phones) {
      phones = n;
      screenDirty = true;
    }
  }
  if (screenDirty && millis() - lastScreen > 150) {
    lastScreen = millis();
    screenDirty = false;
    showArm();
  }
}

void handleRoot() {
  String page = PAGE;
  page.replace("%NAME%", AP_NAME);
  page.replace("%BMIN%", String(joints[0].minAngle));
  page.replace("%BMAX%", String(joints[0].maxAngle));
  page.replace("%SMIN%", String(joints[1].minAngle));
  page.replace("%SMAX%", String(joints[1].maxAngle));
  server.send(200, "text/html", page);
}

// /set?b=45&s=55 - the whole pose at once; ignored while the arm is replaying
void handleSet() {
  if (!playing) {
    if (server.hasArg("b")) {
      setTarget(0, server.arg("b").toInt());
    }
    if (server.hasArg("s")) {
      setTarget(1, server.arg("s").toInt());
    }
  }
  sendState();
}

void handleCmd() {
  String c = server.arg("c");
  if (c == "save") {
    rememberPose();
  } else if (c == "play") {
    startPlaying();
  } else if (c == "stop") {
    stopPlaying();
  } else if (c == "clear") {
    clearPoses();
  } else if (c == "speed") {
    speedPct = constrain(server.arg("v").toInt(), 25, 400);
    for (int i = 0; i < JOINTS; i++) {
      joints[i].stepMs = joints[i].normalMs * speedPct / 100;
    }
    Serial.printf("Скорость: %d%%\n", speedPct);
  } else if (c == "home") {
    stopPlaying();
    goHome();
  }
  sendState();
}

// "base shoulder playing poses current" plus where the joints are right now
void sendState() {
  String s = String(joints[0].target) + " " + String(joints[1].target) + " " + String(playing ? 1 : 0) + " " + String(poseCount) + " " + String(current);
  s += " " + String(joints[0].angle) + " " + String(joints[1].angle);
  server.send(200, "text/plain", s);
}

void setTarget(int i, int a) {
  int t = constrain(a, joints[i].minAngle, joints[i].maxAngle);
  if (t != joints[i].target) {
    joints[i].target = t;
    screenDirty = true;
  }
}

void moveJoint(int i) {
  Joint& j = joints[i];
  if (j.angle == j.target || millis() - j.lastStep < j.stepMs) {
    return;
  }
  j.lastStep = millis();
  j.angle += (j.angle < j.target) ? 1 : -1;
  servos[i].write(j.angle);
  if (!playing) {
    screenDirty = true;  // while replaying the screen changes only with the pose
  }
}

bool armStopped() {
  for (int i = 0; i < JOINTS; i++) {
    if (joints[i].angle != joints[i].target) {
      return false;
    }
  }
  return true;
}

void rememberPose() {
  if (playing) {
    return;
  }
  if (poseCount >= MAX_POSES) {
    Serial.println("Память полна");
    return;
  }
  for (int i = 0; i < JOINTS; i++) {
    poses[poseCount].angle[i] = joints[i].target;
  }
  poseCount++;
  Serial.printf("Поза %d: %d / %d\n", poseCount, joints[0].target, joints[1].target);
  screenDirty = true;
}

void startPlaying() {
  if (poseCount == 0) {
    Serial.println("Нет поз");
    return;
  }
  if (!playing) {
    playing = true;
    startPose(0);
  }
}

void stopPlaying() {
  playing = false;
  screenDirty = true;
}

void clearPoses() {
  stopPlaying();
  poseCount = 0;
  current = 0;
  Serial.println("Все позы стёрты");
}

void goHome() {
  for (int i = 0; i < JOINTS; i++) {
    setTarget(i, joints[i].home);
  }
}

void startPose(int p) {
  current = p;
  for (int i = 0; i < JOINTS; i++) {
    setTarget(i, poses[p].angle[i]);
  }
  arrivedAt = 0;
  screenDirty = true;
}

// Arrived -> wait PAUSE_MS -> next pose, all without delay()
void playPoses() {
  if (!armStopped()) {
    return;
  }
  if (arrivedAt == 0) {
    arrivedAt = millis();
  } else if (millis() - arrivedAt >= PAUSE_MS) {
    startPose((current + 1) % poseCount);
  }
}

int readPotAngle() {
  long sum = 0;
  for (int k = 0; k < 16; k++) {
    sum += analogRead(POT);
  }
  return map(sum / 16, 0, 4095, 0, 180);
}

// CLICK when released before HOLD_MS, HOLD once after HOLD_MS
int readButton(Button& b) {
  bool now = digitalRead(b.pin) == LOW;
  int result = PRESS_NONE;
  if (now && !b.down) {
    b.pressedAt = millis();
    b.holdDone = false;
  } else if (now && !b.holdDone && millis() - b.pressedAt >= HOLD_MS) {
    b.holdDone = true;
    result = PRESS_HOLD;
  } else if (!now && b.down && !b.holdDone && millis() - b.pressedAt > 30) {
    result = PRESS_CLICK;
  }
  b.down = now;
  return result;
}

// Line 1: network and phones; lines 2-3: joints; line 4: poses
void showArm() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(AP_NAME);
  oled.print("  тел: ");
  oled.print(phones);
  for (int i = 0; i < JOINTS; i++) {
    oled.setCursorXY(0, 8 + i * 8);
    oled.print(i == selected ? "> " : "  ");
    oled.print(joints[i].name);
    oled.setCursorXY(90, 8 + i * 8);
    oled.print(playing ? joints[i].target : joints[i].angle);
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
    oled.print(" из 10");
  }
  oled.update();
}
