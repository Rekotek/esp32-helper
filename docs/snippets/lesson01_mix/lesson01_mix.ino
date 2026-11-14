// Lesson 1: mixing colours
#define RGB_PIN 48
#define BRIGHT 20
#define STEP_MS 1500

void setup() {
  Serial.begin(115200);
  delay(1000);
}

void loop() {
  showColor("красный", BRIGHT, 0, 0);
  showColor("?", BRIGHT, BRIGHT, 0);
  showColor("?", 0, BRIGHT, BRIGHT);
  showColor("?", BRIGHT, 0, BRIGHT);
  showColor("?", BRIGHT, BRIGHT, BRIGHT);
  showColor("?", BRIGHT, BRIGHT / 3, 0);
  showColor("выключен", 0, 0, 0);
}

void showColor(const char* name, int r, int g, int b) {
  Serial.printf("R=%d G=%d B=%d -> %s\n", r, g, b, name);
  rgbLedWrite(RGB_PIN, r, g, b);
  delay(STEP_MS);
}
