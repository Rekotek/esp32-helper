// Lesson 15 experiment: how much charge is left? Battery voltage through a 100k/100k divider
#include <GyverOLED.h>

#define BATTERY_PIN 4          // divider from B+ (after the switch), ADC1
#define SAMPLES 16
#define BATTERY_FULL_MV 4200
#define BATTERY_EMPTY_MV 3300  // replace with the "0 %" measured before lesson 15
#define PRINT_EVERY 1000

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
unsigned long lastPrint = 0;

void setup() {
  Serial.begin(115200);
  oled.init(8, 9);
}

void loop() {
  if (millis() - lastPrint >= PRINT_EVERY) {
    lastPrint = millis();
    measure();
  }
  delay(1);
}

void measure() {
  long sum = 0;
  int lowest = 5000;
  int highest = 0;
  for (int i = 0; i < SAMPLES; i++) {
    int mv = analogReadMilliVolts(BATTERY_PIN);
    sum += mv;
    if (mv < lowest) {
      lowest = mv;
    }
    if (mv > highest) {
      highest = mv;
    }
  }
  int pinMv = sum / SAMPLES;
  int batteryMv = pinMv * 2;            // the divider halves the voltage
  int spreadMv = (highest - lowest) * 2;
  int percent = map(batteryMv, BATTERY_EMPTY_MV, BATTERY_FULL_MV, 0, 100);
  percent = constrain(percent, 0, 100);

  Serial.printf("GPIO4 %d мВ | АКБ %d мВ | разброс %d мВ | около %d%%\n",
                pinMv, batteryMv, spreadMv, percent);

  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 4);
  oled.print("АКБ ");
  oled.print(batteryMv);
  oled.print(" мВ ~");
  oled.print(percent);
  oled.print("%");
  oled.setCursorXY(0, 20);
  oled.print("разброс ");
  oled.print(spreadMv);
  oled.print(" мВ");
  oled.update();
}
