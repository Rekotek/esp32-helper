// Lesson 3: experiment - PWM so slow that the blinking is visible
#define LED_GREEN 7
#define FREQ_HZ 10     // try 10, 30, 100, 5000
#define BITS 14        // 14 bits: duty 0..16383, needed for very low frequencies

void setup() {
  Serial.begin(115200);
  delay(1000);
  bool ok = ledcAttach(LED_GREEN, FREQ_HZ, BITS);
  Serial.println(ok ? "ШИМ запущен" : "Ошибка: такую частоту не получить");
}

void loop() {
  showDuty(25);
  showDuty(50);
  showDuty(75);
}

// duty in percent: share of each period the LED is on
void showDuty(int percent) {
  int maxDuty = (1 << BITS) - 1;
  ledcWrite(LED_GREEN, maxDuty * percent / 100);
  Serial.printf("Заполнение %d%%\n", percent);
  delay(3000);
}
