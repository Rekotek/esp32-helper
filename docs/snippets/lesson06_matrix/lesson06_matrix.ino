// Lesson 6: pictures and animation on the MAX7219 matrix
#include <MD_MAX72xx.h>

#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
// GENERIC_HW = the usual single 8x8 module. If the picture is rotated or mirrored,
// the LEDs on this module are wired differently: try FC16_HW, PAROLA_HW or ICSTATION_HW
MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

byte smileOpen[8] = {
  0b00111100,
  0b01000010,
  0b10100101,
  0b10000001,
  0b10100101,
  0b10011001,
  0b01000010,
  0b00111100
};

byte smileWink[8] = {
  0b00111100,
  0b01000010,
  0b10000101,
  0b10000001,
  0b10100101,
  0b10011001,
  0b01000010,
  0b00111100
};

unsigned long lastFrame = 0;
bool firstFrame = true;

void setup() {
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);  // brightness 0..15; lower = less current
  drawPicture(smileOpen);
}

void loop() {
  if (millis() - lastFrame > 700) {
    lastFrame = millis();
    firstFrame = !firstFrame;
    if (firstFrame) {
      drawPicture(smileOpen);
    } else {
      drawPicture(smileWink);
    }
  }
}

// Copies an array of 8 bytes to the matrix. MD_MAX72XX counts columns from the right, like bits in a byte
void drawPicture(byte picture[8]) {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      bool on = bitRead(picture[row], col);
      mx.setPoint(row, col, on);
    }
  }
}
