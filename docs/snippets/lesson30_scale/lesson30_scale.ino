// Lesson 30: the C major scale on a passive buzzer, then silence
// A passive buzzer needs a frequency: ledcWriteTone() makes a square wave with 50% duty.
#define BUZZER_PIN 13  // the servo is unplugged in module 13
#define NOTE_MS 300

int scale[8] = {262, 294, 330, 349, 392, 440, 494, 523};  // C4 D4 E4 F4 G4 A4 B4 C5, Hz

void setup() {
  Serial.begin(115200);
  delay(1000);
  ledcAttach(BUZZER_PIN, 2000, 10);  // pin, any start frequency, 10-bit resolution
  for (int i = 0; i < 8; i++) {
    Serial.println(scale[i]);
    ledcWriteTone(BUZZER_PIN, scale[i]);
    delay(NOTE_MS);
  }
  ledcWriteTone(BUZZER_PIN, 0);  // 0 Hz = silence
}

void loop() {
}
