// Lesson 4: answer key - long touch switches the lamp to the RGB LED, fridge alarm on the red LED
#define LDR 2
#define TOUCH 3
#define LED_RED 5
#define LED_YELLOW 6
#define RGB_PIN 48
#define LONG_TOUCH_MS 1000
#define BRIGHT_LEVEL 3000  // light value that counts as "door open"
#define ALARM_MS 5000

uint32_t touchBase = 0;
bool lampOn = false;
bool useRgb = false;
bool wasTouched = false;
bool longDone = false;
unsigned long touchBeganAt = 0;
unsigned long brightSince = 0;

void setup() {
  pinMode(LED_RED, OUTPUT);
  ledcAttach(LED_YELLOW, 5000, 12);
  delay(200);
  touchBase = touchRead(TOUCH);  // do not touch the foil at start!
}

void loop() {
  handleTouch();
  int light = analogRead(LDR);
  int brightness = map(light, 0, 4095, 4095, 0);
  showLamp(brightness);
  checkFridge(light);
  delay(20);
}

void handleTouch() {
  bool touched = isTouched();
  if (touched && !wasTouched) {
    touchBeganAt = millis();
    longDone = false;
  }
  if (touched && !longDone && millis() - touchBeganAt > LONG_TOUCH_MS) {
    useRgb = !useRgb;  // long touch: change the lamp
    longDone = true;
  }
  if (!touched && wasTouched && !longDone) {
    lampOn = !lampOn;  // short touch: on/off
  }
  wasTouched = touched;
}

void showLamp(int brightness) {
  if (!lampOn) {
    ledcWrite(LED_YELLOW, 0);
    rgbLedWrite(RGB_PIN, 0, 0, 0);
  } else if (useRgb) {
    ledcWrite(LED_YELLOW, 0);
    int v = brightness * 40 / 4095;
    rgbLedWrite(RGB_PIN, v, v * 2 / 3, 0);  // warm yellow
  } else {
    rgbLedWrite(RGB_PIN, 0, 0, 0);
    ledcWrite(LED_YELLOW, brightness);
  }
}

void checkFridge(int light) {
  if (light < BRIGHT_LEVEL) {
    brightSince = millis();
  }
  bool alarm = millis() - brightSince > ALARM_MS;
  digitalWrite(LED_RED, alarm && (millis() / 250) % 2 == 0 ? HIGH : LOW);
}

bool isTouched() {
  uint32_t value = touchRead(TOUCH);
  return value > touchBase + touchBase / 2;
}
