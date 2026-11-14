// Lesson 1: answer key for practice 3 and the rainbow task
#define RGB_PIN 48
#define BRIGHT 20

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Команды: r g b w 0 p");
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
    } else if (c == 'b') {
      rgbLedWrite(RGB_PIN, 0, 0, BRIGHT);
      Serial.println("Синий");
    } else if (c == 'w') {
      rgbLedWrite(RGB_PIN, BRIGHT, BRIGHT, BRIGHT);
      Serial.println("Белый");
    } else if (c == '0') {
      rgbLedWrite(RGB_PIN, 0, 0, 0);
      Serial.println("Выключен");
    } else if (c == 'p') {
      for (int i = 0; i <= BRIGHT; i++) {
        rgbLedWrite(RGB_PIN, BRIGHT - i, 0, i);
        delay(50);  // 21 steps x 50 ms = about 1 s
      }
      Serial.println("Радуга");
    }
  }
}
