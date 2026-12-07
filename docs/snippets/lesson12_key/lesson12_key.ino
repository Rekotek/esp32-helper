// Lesson 12: answer key - slider plus Open/Close buttons, smooth movement, angle on the OLED
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <GyverOLED.h>

#define AP_NAME "Servo-1"  // your own board number!
#define AP_PASS "12345678"
#define AP_CHANNEL 1       // boards 1..4 can take channels 1, 6, 11, 1
#define SERVO_PIN 13
#define CLOSED 0
#define OPEN 90

WebServer server(80);
Servo arm;
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;

int angle = CLOSED;
int target = CLOSED;
unsigned long lastStep = 0;

// Declared up front only as a list of the page handlers: the IDE would add them itself
void handleRoot();
void handleSet();
void handleOpen();
void handleClose();
void moveTo(int newTarget);
void drawScreen();

const char PAGE_TOP[] = R"rawliteral(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;text-align:center;font-size:24px}
input{width:90%;height:40px}
a{display:inline-block;margin:12px;padding:16px 32px;background:#2F6FB0;color:white;border-radius:12px;text-decoration:none}
</style></head><body>
)rawliteral";

const char PAGE_BOTTOM[] = R"rawliteral(
<p><a href="/open">Открыть</a><a href="/close">Закрыть</a></p>
<script>
function send(v) {
  document.getElementById('v').textContent = v;
  fetch('/set?a=' + v);
}
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(1000);
  oled.init(8, 9);
  arm.setPeriodHertz(50);
  arm.attach(SERVO_PIN, 500, 2400);
  arm.write(angle);
  WiFi.softAP(AP_NAME, AP_PASS, AP_CHANNEL);
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/open", handleOpen);
  server.on("/close", handleClose);
  server.begin();
  Serial.println(WiFi.softAPIP());
  drawScreen();
}

void loop() {
  server.handleClient();
  if (angle != target && millis() - lastStep > 15) {
    lastStep = millis();
    if (angle < target) {
      angle++;
    } else {
      angle--;
    }
    arm.write(angle);
    if (angle == target) {
      drawScreen();  // arrived
    }
  }
}

void handleRoot() {
  String page = PAGE_TOP;
  page += "<h1>" + String(AP_NAME) + "</h1>";  // shows which board answered
  page += "<p>Угол: <span id='v'>" + String(target) + "</span>°</p>";
  page += "<input type='range' min='0' max='180' value='" + String(target) + "' oninput='send(this.value)'>";
  page += PAGE_BOTTOM;
  server.send(200, "text/html", page);
}

void handleSet() {
  moveTo(constrain(server.arg("a").toInt(), 0, 180));
  server.send(200, "text/plain", "ok");
}

void handleOpen() {
  moveTo(OPEN);
  server.sendHeader("Location", "/");  // go back to the main page
  server.send(303);
}

void handleClose() {
  moveTo(CLOSED);
  server.sendHeader("Location", "/");
  server.send(303);
}

// Only sets the goal: loop() moves the servo there step by step
void moveTo(int newTarget) {
  if (newTarget != target) {
    target = newTarget;
    drawScreen();
  }
}

// 128x32: network name on top, "where it is -> where it goes" below
void drawScreen() {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 0);
  oled.print(AP_NAME);
  oled.setScale(2);
  oled.setCursorXY(0, 14);
  oled.print(angle);
  if (angle != target) {
    oled.print(" -> ");
    oled.print(target);
  }
  oled.update();
}
