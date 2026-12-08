// Lesson 22 experiment: two sliders on the phone move the arm
// The page counts requests that are still on the way; the board counts requests per second
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <GyverOLED.h>

#define AP_NAME "Arm-1"  // your own board number!
#define AP_PASS "12345678"
#define AP_CHANNEL 1     // boards 1..4 take channels 1, 6, 11, 1
#define BASE_PIN 12
#define SHOULDER_PIN 13
#define JOINTS 2

struct Joint {
  const char* name;
  int pin;
  int angle;
  int target;
  int minAngle;
  int maxAngle;
  int home;
  int stepMs;
  unsigned long lastStep;
};

Joint joints[JOINTS] = {
  {"Основание", BASE_PIN, 90, 90, 20, 160, 90, 20, 0},
  {"Плечо", SHOULDER_PIN, 90, 120, 40, 140, 120, 12, 0}
};

Servo servos[JOINTS];
WebServer server(80);
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
int requests = 0;  // requests during the current second
unsigned long secondStart = 0;
bool screenDirty = true;
unsigned long lastScreen = 0;

// Declared up front only as a list of the page handlers: the IDE would add them itself
void handleRoot();
void handleSet();
void setTarget(int i, int a);
void moveJoint(int i);
void showArm();

const char PAGE[] = R"rawliteral(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;text-align:center;font-size:22px;margin:12px}
input{width:90%;height:40px}
#q{color:#D9772B;font-weight:bold}</style></head><body>
<h2>Рука</h2>
<p>Основание: <b id="bv">90</b>°</p>
<input id="b" type="range" min="20" max="160" value="90" oninput="move()">
<p>Плечо: <b id="sv">120</b>°</p>
<input id="s" type="range" min="40" max="140" value="120" oninput="move()">
<p>Отправлено: <b id="n">0</b>, в пути: <span id="q">0</span></p>
<script>
let b = document.getElementById('b'), s = document.getElementById('s');
let sent = 0;     // how many requests the page has sent
let onWay = 0;    // sent, but the answer has not come back yet

function move() {
  document.getElementById('bv').textContent = b.value;
  document.getElementById('sv').textContent = s.value;
  sent++;
  onWay++;
  show();
  fetch('/set?b=' + b.value + '&s=' + s.value).finally(() => { onWay--; show(); });
}

function show() {
  document.getElementById('n').textContent = sent;
  document.getElementById('q').textContent = onWay;
}
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(1000);
  oled.init(8, 9);
  Wire.setClock(400000);
  for (int i = 0; i < JOINTS; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(joints[i].pin, 500, 2400);
    servos[i].write(joints[i].angle);
  }
  WiFi.softAP(AP_NAME, AP_PASS, AP_CHANNEL);
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.begin();
  Serial.print("Сеть ");
  Serial.print(AP_NAME);
  Serial.print(", открой http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
  for (int i = 0; i < JOINTS; i++) {
    moveJoint(i);
  }
  if (millis() - secondStart >= 1000) {
    secondStart = millis();
    if (requests > 0) {
      Serial.printf("Запросов за секунду: %d\n", requests);
    }
    requests = 0;
  }
  if (screenDirty && millis() - lastScreen > 150) {
    lastScreen = millis();
    screenDirty = false;
    showArm();
  }
}

void handleRoot() {
  server.send(200, "text/html", PAGE);
}

// /set?b=45&s=55 - both angles in one request
void handleSet() {
  requests++;
  setTarget(0, server.arg("b").toInt());
  setTarget(1, server.arg("s").toInt());
  server.send(200, "text/plain", "ok");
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
  screenDirty = true;
}

void showArm() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(AP_NAME);
  oled.print(" ");
  oled.print(WiFi.softAPIP());
  for (int i = 0; i < JOINTS; i++) {
    oled.setCursorXY(0, 12 + i * 10);
    oled.print(joints[i].name);
    oled.setCursorXY(80, 12 + i * 10);
    oled.print(joints[i].angle);
    if (joints[i].angle != joints[i].target) {
      oled.print(">");
      oled.print(joints[i].target);
    }
  }
  oled.update();
}
