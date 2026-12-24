// Lesson 25: experiment - how far is the wall, raw and filtered
// USB in, battery off: the motors are not needed. Open the plotter, 115200
#include <GyverOLED.h>

#define TRIG_PIN 5
#define ECHO_PIN 6       // HC-SR04P on 3V3 only: a 5 V echo burns the pin
#define PING_MS 60       // the sensor needs a pause or it hears its old echo
#define ECHO_WAIT_US 12000  // about 2 m there and back, we do not look further
#define FAR_CM 200

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
unsigned long echoUs = 0;
int pings[3] = {FAR_CM, FAR_CM, FAR_CM};  // the last three measurements
unsigned long lastPing = 0;
unsigned long lastScreen = 0;

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  oled.init(8, 9);
  Wire.setClock(400000);
}

void loop() {
  if (millis() - lastPing < PING_MS) {
    return;
  }
  lastPing = millis();
  pings[0] = pings[1];
  pings[1] = pings[2];
  pings[2] = readCm();
  int cm = middle(pings[0], pings[1], pings[2]);
  Serial.printf("Сырое:%d,Медиана:%d\n", pings[2], cm);

  if (millis() - lastScreen > 200) {
    lastScreen = millis();
    showDistance(cm);
  }
}

// Centimetres to the wall; no echo within ECHO_WAIT_US means "far"
int readCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  echoUs = pulseIn(ECHO_PIN, HIGH, ECHO_WAIT_US);
  if (echoUs == 0) {
    return FAR_CM;
  }
  return echoUs / 58;
}

// The middle one of three numbers
int middle(int a, int b, int c) {
  return max(min(a, b), min(max(a, b), c));
}

void showDistance(int cm) {
  oled.clear();
  oled.setScale(2);
  oled.setCursorXY(0, 0);
  if (cm >= FAR_CM) {
    oled.print("Далеко");
  } else {
    oled.print(cm);
    oled.print(" см");
  }
  oled.setScale(1);
  oled.setCursorXY(0, 24);
  oled.print("Эхо: ");
  oled.print(echoUs);
  oled.print(" мкс");
  oled.update();
}
