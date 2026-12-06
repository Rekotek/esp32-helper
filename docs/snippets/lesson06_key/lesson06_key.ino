// Lesson 6: answer key - 4-frame animation, and a dot moved by the knob and buttons
// A and B pressed together switch between the two modes
#include <MD_MAX72xx.h>

#define POT 1
#define BTN_A 43
#define BTN_B 44
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define FRAME_MS 200

MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

// A square that grows from the middle, then starts again
byte frames[4][8] = {
  {0b00000000, 0b00000000, 0b00000000, 0b00011000, 0b00011000, 0b00000000, 0b00000000, 0b00000000},
  {0b00000000, 0b00000000, 0b00111100, 0b00100100, 0b00100100, 0b00111100, 0b00000000, 0b00000000},
  {0b00000000, 0b01111110, 0b01000010, 0b01000010, 0b01000010, 0b01000010, 0b01111110, 0b00000000},
  {0b11111111, 0b10000001, 0b10000001, 0b10000001, 0b10000001, 0b10000001, 0b10000001, 0b11111111}
};

bool dotMode = false;
int frameNo = 0;
unsigned long lastFrame = 0;
int dotRow = 3;
bool wasA = false;
bool wasB = false;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;

  if (a && b) {
    dotMode = !dotMode;
    mx.clear();
    while (digitalRead(BTN_A) == LOW || digitalRead(BTN_B) == LOW) {
      delay(1);  // wait until both buttons are released
    }
    delay(50);
    wasA = false;
    wasB = false;
    return;
  }

  if (dotMode) {
    if (a && !wasA && dotRow > 0) {
      dotRow--;
    }
    if (b && !wasB && dotRow < 7) {
      dotRow++;
    }
    // 0..7, every column gets an equal part of the knob; column 0 is on the right
    int dotCol = 7 - map(analogRead(POT), 0, 4096, 0, 8);
    mx.clear();
    mx.setPoint(dotRow, dotCol, true);
  } else if (millis() - lastFrame > FRAME_MS) {
    lastFrame = millis();
    drawPicture(frames[frameNo]);
    frameNo++;
    if (frameNo >= 4) {
      frameNo = 0;
    }
  }
  wasA = a;
  wasB = b;
  delay(20);
}

void drawPicture(byte picture[8]) {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      mx.setPoint(row, col, bitRead(picture[row], col));
    }
  }
}
