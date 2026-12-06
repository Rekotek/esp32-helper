// Lesson 4: night light, switched by touch, brighter in the dark
#define LDR 2
#define TOUCH 3
#define LED_YELLOW 6

uint32_t touchBase = 0;
bool lampOn = false;
bool wasTouched = false;

void setup() {
  Serial.begin(115200);
  ledcAttach(LED_YELLOW, 5000, 12);
  delay(200);
  touchBase = touchRead(TOUCH);  // do not touch the foil at start!
}

void loop() {
  bool touched = isTouched();
  if (touched && !wasTouched) {
    lampOn = !lampOn;  // every new touch toggles the lamp
  }
  wasTouched = touched;

  int light = analogRead(LDR);  // bigger = brighter
  if (lampOn) {
    int brightness = map(light, 0, 4095, 4095, 0);  // darker room = brighter lamp
    ledcWrite(LED_YELLOW, brightness);
  } else {
    ledcWrite(LED_YELLOW, 0);
  }
  Serial.printf("свет=%d тач=%lu\n", light, touchRead(TOUCH));
  delay(50);
}

// Touch = the value grew more than 1.5 times
bool isTouched() {
  uint32_t value = touchRead(TOUCH);
  return value > touchBase + touchBase / 2;
}
