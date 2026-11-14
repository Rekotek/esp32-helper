// Lesson 3: LED brightness from a potentiometer
#define POT 1
#define LED_GREEN 7

void setup() {
  Serial.begin(115200);
  ledcAttach(LED_GREEN, 5000, 12);  // 5 kHz, 12 bits: brightness 0..4095
}

void loop() {
  int value = analogRead(POT);         // 0..4095
  int mv = analogReadMilliVolts(POT);
  ledcWrite(LED_GREEN, value);         // the ranges match, no map() needed
  printValues(value, mv);
  delay(100);
}

void printValues(int value, int mv) {
  Serial.print("adc:");
  Serial.print(value);
  Serial.print(" mV:");
  Serial.println(mv);
}
