---
layout: home
hero:
  name: ESP32 под рукой
  text: Справочник по ESP32-S3 SuperMini
  tagline: Выводы платы, настройки Arduino IDE, шпаргалка ядра 3.x, модули курса, скетчи и разбор ошибок. Для учеников курса «ESP32-S3 на практике».
  actions:
    - theme: brand
      text: С чего начать
      link: /start/
    - theme: alt
      text: Распиновка
      link: /board/pinout
    - theme: alt
      text: Скетчи
      link: /sketches/
    - theme: alt
      text: Ошибки
      link: /help/errors
features:
  - title: Начало
    details: Установка Arduino IDE и ядра ESP32 на macOS 27, первая прошивка, карта курса.
    link: /start/
  - title: Плата
    details: SuperMini и платы N16R8, интерактивная распиновка, правило 3,3 В, питание от аккумулятора и калькуляторы.
    link: /board/boards
  - title: Arduino и ядро 3.x
    details: Настройки IDE и PlatformIO, шпаргалка API (ШИМ, ADC, I2C, Wi-Fi, ESP-NOW, сон), стиль кода курса.
    link: /arduino/api
  - title: Модули
    details: OLED, датчик AHT20 + BMP280, матрица 8×8, серво, ультразвук, пищалка, WS2812, камера.
    link: /modules/
  - title: Скетчи курса
    details: Код всех занятий и игр. Каждый скетч собирается в GitHub Actions на ядре 3.3.12.
    link: /sketches/
  - title: Ошибки
    details: Симптом → причина → решение. Прошивка, монитор порта, компиляция, Wi-Fi, периферия.
    link: /help/errors
---

## Четыре правила, которые надо помнить всегда

1. **Выводы на 3,3 В.** На GPIO 5 В не подаём никогда. Вывод 5V — только питание матрицы.
2. **Серво и моторы — только от повышающего модуля 5 В** (VOUT), не от выводов платы. Земля общая.
3. **Аналоговые датчики при Wi-Fi — на GPIO1–10** (ADC1). ADC2 при включённом Wi-Fi не работает.
4. **PSRAM: QSPI**, не OPI. С OPI SuperMini бесконечно перезагружается.

::: tip Поиск
Нажмите <kbd>⌘</kbd> <kbd>K</kbd> (или <kbd>Ctrl</kbd> <kbd>K</kbd>) и начните печатать: «ledcAttach», «GPIO48», «ESP-NOW».
:::
