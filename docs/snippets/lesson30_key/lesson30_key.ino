// Lesson 30: answer key - a piano of 8 notes
// The potentiometer chooses a note (its LED glows dim), hold A to hear it at full brightness.
#include <Adafruit_NeoPixel.h>

#define BUZZER_PIN 13
#define STRIP_PIN 12
#define PIXELS 8
#define BRIGHTNESS 40
#define POT_PIN 1
#define BTN_A 43
#define KEY_WIDTH (4096 / PIXELS)  // 512 potentiometer units per note
#define HYSTERESIS 40  // the choice changes only 40 units past a border: no flicker

int scale[PIXELS] = {262, 294, 330, 349, 392, 440, 494, 523};  // C4 ... C5, Hz
const char* names[PIXELS] = {"C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5"};

Adafruit_NeoPixel strip(PIXELS, STRIP_PIN, NEO_GRB + NEO_KHZ800);

int key = 0;
bool sounding = false;
int shownKey = -1;
bool shownSounding = false;

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  ledcAttach(BUZZER_PIN, 2000, 10);
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
}

void loop() {
  key = readKey(key);
  bool a = digitalRead(BTN_A) == LOW;
  if (a && (!sounding || key != shownKey)) {
    ledcWriteTone(BUZZER_PIN, scale[key]);  // new note also when the knob turns while A is held
    Serial.printf("%s %d Hz\n", names[key], scale[key]);
  }
  if (!a && sounding) {
    ledcWriteTone(BUZZER_PIN, 0);
  }
  sounding = a;

  if (key != shownKey || sounding != shownSounding) {
    shownKey = key;
    shownSounding = sounding;
    uint32_t color = strip.ColorHSV(key * (65536 / PIXELS), 255, sounding ? 255 : 60);
    strip.clear();
    strip.setPixelColor(key, color);  // no gamma32() here: it would make the dim glow black
    strip.show();
  }
  delay(5);
}

// Keeps the current key until the knob is clearly in another one
int readKey(int current) {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(POT_PIN);
  }
  int value = sum / 16;
  int center = current * KEY_WIDTH + KEY_WIDTH / 2;
  if (abs(value - center) <= KEY_WIDTH / 2 + HYSTERESIS) {
    return current;
  }
  return constrain(value / KEY_WIDTH, 0, PIXELS - 1);
}
