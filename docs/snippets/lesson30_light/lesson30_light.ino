// Lesson 30: light music - every note lights its own LED of the WS2812 strip
// C4 is LED 0, C5 is LED 7, the colour goes round the rainbow. A = play / stop, the potentiometer sets the tempo.
#include <Adafruit_NeoPixel.h>

#define BUZZER_PIN 13  // the servo is unplugged in module 13
#define STRIP_PIN 12
#define PIXELS 8
#define BRIGHTNESS 40
#define POT_PIN 1
#define BTN_A 43
#define GAP_MS 30  // short silence at the end of every note, so two equal notes do not merge
#define EIGHTH_SLOW_MS 360
#define EIGHTH_FAST_MS 120

#define REST 0
#define NOTE_C4 262
#define NOTE_D4 294
#define NOTE_E4 330
#define NOTE_F4 349
#define NOTE_G4 392
#define NOTE_A4 440
#define NOTE_B4 494
#define NOTE_C5 523

struct Note {
  int freq;  // Hz, REST = silence
  int len;   // in eighths: 1 eighth, 2 quarter, 3 dotted quarter, 4 half, 8 whole
};

// Jingle Bells, chorus (J. Pierpont, 1857)
Note melody[] = {
  {NOTE_E4, 2}, {NOTE_E4, 2}, {NOTE_E4, 4}, {NOTE_E4, 2}, {NOTE_E4, 2}, {NOTE_E4, 4},
  {NOTE_E4, 2}, {NOTE_G4, 2}, {NOTE_C4, 3}, {NOTE_D4, 1}, {NOTE_E4, 8},
  {NOTE_F4, 2}, {NOTE_F4, 2}, {NOTE_F4, 3}, {NOTE_F4, 1}, {NOTE_F4, 2}, {NOTE_E4, 2}, {NOTE_E4, 2}, {NOTE_E4, 1}, {NOTE_E4, 1},
  {NOTE_E4, 2}, {NOTE_D4, 2}, {NOTE_D4, 2}, {NOTE_E4, 2}, {NOTE_D4, 4}, {NOTE_G4, 4},
  {NOTE_E4, 2}, {NOTE_E4, 2}, {NOTE_E4, 4}, {NOTE_E4, 2}, {NOTE_E4, 2}, {NOTE_E4, 4},
  {NOTE_E4, 2}, {NOTE_G4, 2}, {NOTE_C4, 3}, {NOTE_D4, 1}, {NOTE_E4, 8},
  {NOTE_F4, 2}, {NOTE_F4, 2}, {NOTE_F4, 3}, {NOTE_F4, 1}, {NOTE_F4, 2}, {NOTE_E4, 2}, {NOTE_E4, 2}, {NOTE_E4, 1}, {NOTE_E4, 1},
  {NOTE_G4, 2}, {NOTE_G4, 2}, {NOTE_F4, 2}, {NOTE_D4, 2}, {NOTE_C4, 8},
};
const int MELODY_LEN = sizeof(melody) / sizeof(melody[0]);
int scale[PIXELS] = {NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_A4, NOTE_B4, NOTE_C5};

Adafruit_NeoPixel strip(PIXELS, STRIP_PIN, NEO_GRB + NEO_KHZ800);

bool playing = false;
bool silent = true;
int current = 0;
unsigned long noteStart = 0;
unsigned long noteMs = 0;
bool wasA = false;

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  ledcAttach(BUZZER_PIN, 2000, 10);
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.clear();
  strip.show();
  Serial.printf("Notes in the melody: %d. A = play / stop\n", MELODY_LEN);
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  if (a && !wasA) {
    if (playing) {
      stopMelody();
    } else {
      startMelody();
    }
  }
  wasA = a;

  if (playing) {
    unsigned long passed = millis() - noteStart;
    if (passed >= noteMs) {
      nextNote();
    } else if (!silent && passed >= noteMs - GAP_MS) {
      ledcWriteTone(BUZZER_PIN, 0);
      silent = true;
      showNote(REST);
    }
  }
  delay(2);
}

void startMelody() {
  playing = true;
  current = 0;
  noteStart = millis();
  startNote();
}

void stopMelody() {
  playing = false;
  ledcWriteTone(BUZZER_PIN, 0);
  silent = true;
  showNote(REST);
  Serial.println("stop");
}

void nextNote() {
  noteStart += noteMs;  // add, not millis(): the tempo does not drift
  current++;
  if (current >= MELODY_LEN) {
    stopMelody();
    return;
  }
  startNote();
}

void startNote() {
  noteMs = melody[current].len * eighthMs();
  ledcWriteTone(BUZZER_PIN, melody[current].freq);
  silent = melody[current].freq == REST;
  showNote(melody[current].freq);
  Serial.printf("%d/%d  %d Hz  %lu ms\n", current + 1, MELODY_LEN, melody[current].freq, noteMs);
}

// Reads the tempo once per note: turn the knob while the melody plays
int eighthMs() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(POT_PIN);
  }
  return map(sum / 16, 0, 4095, EIGHTH_SLOW_MS, EIGHTH_FAST_MS);
}

// Lights the LED of this note, REST or an unknown frequency = all dark
void showNote(int freq) {
  strip.clear();
  int i = noteIndex(freq);
  if (i >= 0) {
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(i * (65536 / PIXELS))));
  }
  strip.show();
}

int noteIndex(int freq) {
  for (int i = 0; i < PIXELS; i++) {
    if (scale[i] == freq) {
      return i;
    }
  }
  return -1;
}
