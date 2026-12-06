// Lesson 9 experiment: a "conveyor" in an array, fed by the potentiometer
#define POT 1
#define HISTORY_SIZE 6
#define SAVE_EVERY 2000  // 2 s instead of a minute, so the shift is easy to see

int history[HISTORY_SIZE];  // [0] = the oldest
unsigned long lastSave = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  int now = readKnob();
  for (int i = 0; i < HISTORY_SIZE; i++) {
    history[i] = now;
  }
}

void loop() {
  if (millis() - lastSave >= SAVE_EVERY) {
    lastSave = millis();
    saveToHistory(readKnob());
    printHistory();
  }
}

// Knob position 0..99
int readKnob() {
  int mv = analogReadMilliVolts(POT);  // read once: constrain() is a macro
  mv = constrain(mv, 0, 3000);
  return map(mv, 0, 3000, 0, 99);
}

void saveToHistory(int value) {
  for (int i = 0; i < HISTORY_SIZE - 1; i++) {
    history[i] = history[i + 1];
  }
  history[HISTORY_SIZE - 1] = value;
}

void printHistory() {
  Serial.print("[ ");
  for (int i = 0; i < HISTORY_SIZE; i++) {
    Serial.printf("%2d ", history[i]);
  }
  int change = history[HISTORY_SIZE - 1] - history[0];
  Serial.printf("]  изменение: %+d  ", change);
  if (change > 5) {
    Serial.println("растёт");
  } else if (change < -5) {
    Serial.println("падает");
  } else {
    Serial.println("ровно");
  }
}
