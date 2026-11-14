// Lesson 0: the board reports its chip and memory
void setup() {
  Serial.begin(115200);
  delay(1000);  // give the Mac time to see the USB port
}

void loop() {
  Serial.println("Привет! Я ESP32-S3 SuperMini");
  Serial.printf("Чип: %s, ядер: %d, частота: %lu МГц\n",
                ESP.getChipModel(), ESP.getChipCores(), (unsigned long)ESP.getCpuFreqMHz());
  Serial.printf("Flash: %lu МБ\n", (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)));
  Serial.printf("PSRAM: %lu КБ\n", (unsigned long)(ESP.getPsramSize() / 1024));
  Serial.println();
  delay(3000);
}
