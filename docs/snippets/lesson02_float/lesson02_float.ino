// Lesson 2: experiment - a button input without a pull-up floats
#define BTN_A 43
#define USE_PULLUP 0  // 0 = INPUT (floating), 1 = INPUT_PULLUP

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(BTN_A, USE_PULLUP ? INPUT_PULLUP : INPUT);
}

void loop() {
  Serial.println(digitalRead(BTN_A));
  delay(200);
}
