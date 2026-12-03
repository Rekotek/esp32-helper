// Lesson 30: a WS2812 strip of 8 LEDs - a running dot with a tail and a rainbow
// A = next effect, the potentiometer sets the speed.
#include <Adafruit_NeoPixel.h>

#define STRIP_PIN 12  // DIN through 330 Ohm; the matrix and the base servo are unplugged
#define PIXELS 8
#define BRIGHTNESS 40  // of 255: all 8 LEDs white stay under about 80 mA
#define POT_PIN 1
#define BTN_A 43
#define STEP_SLOW_MS 300
#define STEP_FAST_MS 30
#define EFFECTS 2

Adafruit_NeoPixel strip(PIXELS, STRIP_PIN, NEO_GRB + NEO_KHZ800);

int effect = 0;
int position = 0;
uint16_t hueShift = 0;
unsigned long lastStep = 0;
bool wasA = false;

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  strip.begin();  // no pinMode() on STRIP_PIN: the library sets it up
  strip.setBrightness(BRIGHTNESS);
  strip.clear();
  strip.show();
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  if (a && !wasA) {
    effect = (effect + 1) % EFFECTS;
    Serial.printf("effect %d\n", effect);
  }
  wasA = a;

  if (millis() - lastStep >= stepMs()) {
    lastStep = millis();
    if (effect == 0) {
      runningDot();
    } else {
      rainbow();
    }
    strip.show();
  }
  delay(5);
}

void runningDot() {
  strip.clear();
  for (int k = 0; k < 3; k++) {
    int i = (position - k + PIXELS) % PIXELS;
    strip.setPixelColor(i, strip.Color(255 >> (2 * k), 0, 0));  // tail: 255, 63, 15
  }
  position = (position + 1) % PIXELS;
}

void rainbow() {
  for (int i = 0; i < PIXELS; i++) {
    uint16_t hue = hueShift + i * (65536 / PIXELS);
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue)));
  }
  hueShift += 1024;
}

int stepMs() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(POT_PIN);
  }
  return map(sum / 16, 0, 4095, STEP_SLOW_MS, STEP_FAST_MS);
}
