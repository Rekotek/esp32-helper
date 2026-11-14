// Lesson 2: traffic light with a pedestrian button, using millis()
#define LED_RED 5
#define LED_YELLOW 6
#define LED_GREEN 7
#define BTN_A 43

bool waiting = false;
unsigned long pressTime = 0;

void setup() {
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BTN_A, INPUT_PULLUP);  // pressed = LOW
  showLights(LOW, LOW, HIGH);
}

void loop() {
  if (digitalRead(BTN_A) == LOW && !waiting) {
    waiting = true;
    pressTime = millis();
  }
  if (waiting) {
    runCycle();
  }
}

void runCycle() {
  unsigned long t = millis() - pressTime;
  if (t < 2000) {
    showLights(LOW, LOW, HIGH);
  } else if (t < 4000) {
    showLights(LOW, HIGH, LOW);
  } else if (t < 9000) {
    showLights(HIGH, LOW, LOW);
  } else {
    showLights(LOW, LOW, HIGH);
    waiting = false;
  }
}

void showLights(int r, int y, int g) {
  digitalWrite(LED_RED, r);
  digitalWrite(LED_YELLOW, y);
  digitalWrite(LED_GREEN, g);
}
