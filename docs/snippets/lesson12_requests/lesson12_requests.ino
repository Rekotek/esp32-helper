// Lesson 12 experiment: what does the board receive from the browser?
#include <WiFi.h>
#include <WebServer.h>

#define AP_NAME "Servo-1"  // your own board number!
#define AP_PASS "12345678"

WebServer server(80);
int requestCount = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  WiFi.softAP(AP_NAME, AP_PASS);
  server.onNotFound(handleAny);  // no server.on(): every address comes here
  server.begin();
  Serial.print("Сеть ");
  Serial.print(AP_NAME);
  Serial.print(", открой http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
}

// Prints the address and every argument after "?", and sends the same text back
void handleAny() {
  requestCount++;
  String report = "Запрос " + String(requestCount) + ": " + server.uri() + "\n";
  for (int i = 0; i < server.args(); i++) {
    report += "  " + server.argName(i) + " = " + server.arg(i) + "\n";
  }
  Serial.print(report);
  server.send(200, "text/plain; charset=utf-8", report);
}
