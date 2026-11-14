// Lesson 2: answer key - pedestrian light on the RGB LED and night mode on button B
#define LED_RED 5
#define LED_YELLOW 6
#define LED_GREEN 7
#define BTN_A 43
#define BTN_B 44
#define RGB_PIN 48

bool waiting = false;
bool night = false;
bool wasB = false;
unsigned long pressTime = 0;

void setup() {
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  showLights(LOW, LOW, HIGH);
}

void loop() {
  bool b = digitalRead(BTN_B) == LOW;
  if (b && !wasB) {
    night = !night;
    waiting = false;
    walker(false);
    delay(50);  // simple debounce
  }
  wasB = b;

  if (night) {
    nightMode();
    return;
  }
  if (digitalRead(BTN_A) == LOW && !waiting) {
    waiting = true;
    pressTime = millis();
  }
  if (waiting) {
    runCycle();
  } else {
    showLights(LOW, LOW, HIGH);
  }
}

void runCycle() {
  unsigned long t = millis() - pressTime;
  if (t < 2000) {
    showLights(LOW, LOW, HIGH);
    walker(false);
  } else if (t < 4000) {
    showLights(LOW, HIGH, LOW);
    walker(false);
  } else if (t < 9000) {
    showLights(HIGH, LOW, LOW);
    walker(t < 8000 || (t / 250) % 2 == 0);  // blinks during the last second
  } else {
    showLights(LOW, LOW, HIGH);
    walker(false);
    waiting = false;
  }
}

void nightMode() {
  showLights(LOW, (millis() / 500) % 2 == 0 ? HIGH : LOW, LOW);
}

void walker(bool on) {
  rgbLedWrite(RGB_PIN, 0, on ? 20 : 0, 0);
}

void showLights(int r, int y, int g) {
  digitalWrite(LED_RED, r);
  digitalWrite(LED_YELLOW, y);
  digitalWrite(LED_GREEN, g);
}
