// Lesson 31: answer key - the melody gets faster every round, the record survives power-off
// The potentiometer chooses a colour, A = press it, B = new game.
#include <Adafruit_NeoPixel.h>
#include <GyverOLED.h>
#include <Preferences.h>
#include <Wire.h>

#define BUZZER_PIN 13  // the servo is unplugged in module 13
#define STRIP_PIN 12   // DIN through 330 Ohm
#define POT_PIN 1
#define BTN_A 43
#define BTN_B 44
#define PIXELS 8
#define BRIGHTNESS 40
#define SECTORS 4
#define SECTOR_WIDTH (4096 / SECTORS)  // 1024 potentiometer units per colour
#define HYSTERESIS 80
#define MAX_LEN 32
#define READY_MS 1000     // pause before the board starts to play
#define ON_MS 400         // one step of the melody in round 1
#define SPEEDUP_MS 25     // each round the step is this much shorter
#define MIN_ON_MS 150
#define OFF_MS 150        // pause between steps
#define PRESS_MS 250      // sound and light of the player's press
#define GOOD_MS 800       // pause after a round is repeated
#define TIMEOUT_MS 5000   // no press for this long = game over
#define LOSE_HZ 150
#define LOSE_MS 700
#define WIN_HZ 1047
#define DRAW_MS 150       // redraw the OLED not more often

#define STATE_IDLE 0   // waiting for B
#define STATE_SHOW 1   // the board plays the sequence
#define STATE_INPUT 2  // the player repeats it
#define STATE_GOOD 3   // round done, short pause
#define STATE_OVER 4   // mistake, time out or victory

struct Sector {
  const char* name;
  uint8_t r, g, b;
  int freq;  // Hz
};

// Sector i is LEDs 2*i and 2*i+1; the notes are E4, G4, C5, E5
Sector sectors[SECTORS] = {
  {"красный", 255, 0, 0, 330},
  {"жёлтый", 255, 140, 0, 392},
  {"зелёный", 0, 255, 0, 523},
  {"синий", 0, 0, 255, 659},
};

Adafruit_NeoPixel strip(PIXELS, STRIP_PIN, NEO_GRB + NEO_KHZ800);
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
Preferences prefs;

int state = STATE_IDLE;
int sequence[MAX_LEN];
int length = 0;       // steps in the sequence now
int showIndex = 0;    // next step the board plays
int inputIndex = 0;   // next step the player must press
int selected = 0;     // colour under the potentiometer
int best = 0;
unsigned long onMs = ON_MS;
bool timedOut = false;
bool won = false;

unsigned long stepAt = 0;    // SHOW and GOOD: when the last step began
unsigned long stepWait = 0;  // ... and how long to wait after it
unsigned long lastPress = 0;
int flashSector = -1;        // sector lit at full brightness, -1 = none
unsigned long flashAt = 0;
unsigned long flashMs = 0;
bool soundOn = false;
unsigned long soundAt = 0;
unsigned long soundMs = 0;

uint32_t shownFrame[PIXELS];
bool needRedraw = true;
unsigned long lastDraw = 0;
bool wasA = false;
bool wasB = false;

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  ledcAttach(BUZZER_PIN, 2000, 10);
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.show();
  oled.init(8, 9);
  Wire.setClock(400000);  // after oled.init(), which sets 100 kHz
  selected = readSector(0);
  prefs.begin("simon", false);  // a small key-value store in flash (NVS)
  best = prefs.getInt("best", 0);
}

void loop() {
  unsigned long now = millis();
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  bool pressA = a && !wasA;
  bool pressB = b && !wasB;
  wasA = a;
  wasB = b;

  int sector = readSector(selected);
  if (sector != selected) {
    selected = sector;
    needRedraw = true;
  }

  if (pressB) {
    newGame();
  } else if (state == STATE_SHOW) {
    playSequence(now);
  } else if (state == STATE_INPUT) {
    if (pressA) {
      checkPress(now);
    } else if (now - lastPress >= TIMEOUT_MS) {
      timedOut = true;
      gameOver();
    }
  } else if (state == STATE_GOOD) {
    if (now - stepAt >= stepWait) {
      nextRound();
    }
  }

  if (soundOn && millis() - soundAt >= soundMs) {
    ledcWriteTone(BUZZER_PIN, 0);
    soundOn = false;
  }
  drawStrip();
  if (needRedraw && millis() - lastDraw >= DRAW_MS) {
    needRedraw = false;
    lastDraw = millis();
    drawScreen();
  }
  delay(5);
}

void newGame() {
  length = 0;
  won = false;
  timedOut = false;
  nextRound();
}

void nextRound() {
  if (length == MAX_LEN) {
    won = true;
    beep(WIN_HZ, LOSE_MS);
    finish();
    return;
  }
  sequence[length] = random(SECTORS);  // on ESP32 random() uses the hardware generator
  length++;
  onMs = max(MIN_ON_MS, ON_MS - (length - 1) * SPEEDUP_MS);
  showIndex = 0;
  state = STATE_SHOW;
  stepAt = millis();
  stepWait = READY_MS;
  needRedraw = true;
}

void playSequence(unsigned long now) {
  if (now - stepAt < stepWait) {
    return;
  }
  if (showIndex < length) {
    flash(sequence[showIndex], onMs);
    showIndex++;
    stepAt = now;
    stepWait = onMs + OFF_MS;
  } else {
    state = STATE_INPUT;
    inputIndex = 0;
    lastPress = now;
    needRedraw = true;
  }
}

void checkPress(unsigned long now) {
  lastPress = now;
  if (selected != sequence[inputIndex]) {
    gameOver();
    return;
  }
  flash(selected, PRESS_MS);
  inputIndex++;
  needRedraw = true;
  if (inputIndex == length) {
    state = STATE_GOOD;
    stepAt = now;
    stepWait = GOOD_MS;
  }
}

void gameOver() {
  beep(LOSE_HZ, LOSE_MS);
  finish();
}

void finish() {
  int score = won ? MAX_LEN : length - 1;  // rounds repeated without a mistake
  if (score > best) {
    best = score;
    prefs.putInt("best", best);  // writes flash only when there is a new record
  }
  Serial.printf("game over: score %d, best %d\n", score, best);
  state = STATE_OVER;
  needRedraw = true;
}

void flash(int sector, unsigned long ms) {
  flashSector = sector;
  flashAt = millis();
  flashMs = ms;
  beep(sectors[sector].freq, ms);
}

void beep(int freq, unsigned long ms) {
  ledcWriteTone(BUZZER_PIN, freq);
  soundOn = true;
  soundAt = millis();
  soundMs = ms;
}

// Builds the picture of the strip and sends it only when something changed
void drawStrip() {
  uint32_t frame[PIXELS];
  for (int i = 0; i < PIXELS; i++) {
    frame[i] = 0;
  }
  if (flashSector >= 0 && millis() - flashAt < flashMs) {
    paintSector(frame, flashSector, 1);
  } else if (state == STATE_IDLE || state == STATE_INPUT) {
    paintSector(frame, selected, 8);  // the choice glows at 1/8
  } else if (state == STATE_OVER && !won && (millis() / 400) % 2 == 0) {
    paintSector(frame, sequence[inputIndex], 4);  // blinks the colour that was right
  }
  bool same = true;
  for (int i = 0; i < PIXELS; i++) {
    if (frame[i] != shownFrame[i]) {
      same = false;
    }
  }
  if (same) {
    return;
  }
  for (int i = 0; i < PIXELS; i++) {
    shownFrame[i] = frame[i];
    strip.setPixelColor(i, frame[i]);
  }
  strip.show();
}

void paintSector(uint32_t* frame, int sector, int divider) {
  uint32_t color = strip.Color(sectors[sector].r / divider, sectors[sector].g / divider, sectors[sector].b / divider);
  frame[2 * sector] = color;
  frame[2 * sector + 1] = color;
}

// Keeps the current colour until the knob is clearly in another sector
int readSector(int current) {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(POT_PIN);
  }
  int value = sum / 16;
  int center = current * SECTOR_WIDTH + SECTOR_WIDTH / 2;
  if (abs(value - center) <= SECTOR_WIDTH / 2 + HYSTERESIS) {
    return current;
  }
  return constrain(value / SECTOR_WIDTH, 0, SECTORS - 1);
}

void drawScreen() {
  oled.clear();
  oled.setScale(1);
  if (state == STATE_IDLE) {
    printLine(0, "Повтори мелодию");
    printLine(8, "Крути: цвет, A: жми");
    printLine(16, "B: начать");
    printLine(24, "Рекорд: " + String(best));
  } else if (state == STATE_SHOW) {
    printLine(0, "Слушай и смотри");
    oled.setScale(2);
    oled.setCursorXY(0, 14);
    oled.print("Раунд ");
    oled.print(length);
    oled.setScale(1);
  } else if (state == STATE_INPUT) {
    printLine(0, "Повтори: " + String(inputIndex) + " из " + String(length));
    printLine(8, String("Цвет: ") + sectors[selected].name);
    printLine(24, "Рекорд: " + String(best));
  } else if (state == STATE_GOOD) {
    printLine(0, "Верно!");
    printLine(8, "Раунд " + String(length) + " пройден");
  } else {
    if (won) {
      printLine(0, "Победа! Счёт: " + String(MAX_LEN));
    } else {
      printLine(0, String(timedOut ? "Время вышло! " : "Ошибка! ") + "Счёт: " + String(length - 1));
      printLine(8, String("Надо было: ") + sectors[sequence[inputIndex]].name);
    }
    printLine(16, "Рекорд: " + String(best));
    printLine(24, "B: заново");
  }
  oled.update();
}

void printLine(int y, String text) {
  oled.setCursorXY(0, y);
  oled.print(text);
}
