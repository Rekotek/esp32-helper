// Lesson 4: touch and light values for the serial plotter
#define LDR 2
#define TOUCH 3

void setup() {
  Serial.begin(115200);
  delay(1000);
}

void loop() {
  Serial.print("touch:");
  Serial.print(touchRead(TOUCH));
  Serial.print(" light:");
  Serial.println(analogRead(LDR));
  delay(100);
}
