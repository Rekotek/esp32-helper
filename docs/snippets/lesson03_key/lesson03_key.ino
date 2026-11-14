// Lesson 3: answer key - breathing LED, speed from the knob, and colour on the RGB LED
#define POT 1
#define LED_GREEN 7
#define RGB_PIN 48
#define MAX_DUTY 4095

void setup() {
  ledcAttach(LED_GREEN, 5000, 12);
}

void loop() {
  int value = analogRead(POT);
  int periodMs = map(value, 0, 4095, 500, 5000);  // one breath: 0.5..5 s
  int phase = millis() % periodMs;
  int half = periodMs / 2;
  int level = phase < half ? phase * MAX_DUTY / half : (periodMs - phase) * MAX_DUTY / half;
  ledcWrite(LED_GREEN, level * level / MAX_DUTY);  // squared: looks smoother to the eye

  int red = map(value, 0, 4095, 0, 30);
  rgbLedWrite(RGB_PIN, red, 0, 30 - red);  // blue at one end, red at the other
  delay(5);
}
