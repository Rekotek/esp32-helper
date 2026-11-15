// Lesson 6 experiment: one dot walks over the matrix, row by row
#include <MD_MAX72xx.h>

#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12

MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

void setup() {
  Serial.begin(115200);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
}

void loop() {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      mx.clear();
      mx.setPoint(row, col, true);
      Serial.printf("row=%d col=%d\n", row, col);
      delay(300);
    }
  }
}
