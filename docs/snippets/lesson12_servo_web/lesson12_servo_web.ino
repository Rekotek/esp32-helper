// Lesson 12: servo controlled by a slider in the browser
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

#define AP_NAME "Servo-1"  // your own board number!
#define AP_PASS "12345678"
#define SERVO_PIN 13

WebServer server(80);
Servo arm;

// Declared up front only as a list of the page handlers: the IDE would add them itself
void handleRoot();
void handleSet();

const char PAGE[] = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<style>body{font-family:sans-serif;text-align:center;font-size:24px}
input{width:90%;height:40px}</style></head><body>
<h1>Серво</h1>
<p>Угол: <span id="v">90</span>°</p>
<input type="range" min="0" max="180" value="90" oninput="send(this.value)">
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
  arm.setPeriodHertz(50);
  arm.attach(SERVO_PIN, 500, 2400);
  arm.write(90);
  WiFi.softAP(AP_NAME, AP_PASS);
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.begin();
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
}

void handleRoot() {
  server.send(200, "text/html", PAGE);
}

// Reads the angle from the address /set?a=...
void handleSet() {
  int a = server.arg("a").toInt();
  a = constrain(a, 0, 180);  // protection against wrong numbers
  arm.write(a);
  server.send(200, "text/plain", "ok");
}
