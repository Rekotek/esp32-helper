// Lesson 2: wiring check - running light on three LEDs and button state
#define LED_RED 5
#define LED_YELLOW 6
#define LED_GREEN 7
#define BTN_A 43

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BTN_A, INPUT_PULLUP);  // pressed = LOW
}

void loop() {
  blinkOne(LED_RED);
  blinkOne(LED_YELLOW);
  blinkOne(LED_GREEN);
  Serial.println(digitalRead(BTN_A) == LOW ? "Кнопка A: нажата" : "Кнопка A: отпущена");
}

void blinkOne(int pin) {
  digitalWrite(pin, HIGH);
  delay(300);
  digitalWrite(pin, LOW);
}
