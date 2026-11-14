// Lesson 1: colour by a command from the serial monitor
#define RGB_PIN 48
#define BRIGHT 20

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Команды: r g b w 0");
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'r') {
      rgbLedWrite(RGB_PIN, BRIGHT, 0, 0);
      Serial.println("Красный");
    } else if (c == 'g') {
      rgbLedWrite(RGB_PIN, 0, BRIGHT, 0);
      Serial.println("Зелёный");
    }
    // TODO: commands b, w and 0
  }
}
