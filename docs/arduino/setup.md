# Настройка Arduino IDE и PlatformIO

::: tip Ученикам
Пошаговая установка с нуля для Mac — на странице [Установка на macOS 27](/start/macos). Здесь — справка по всем трём платам.
:::

Главное отличие плат — режим PSRAM и объём flash. Всё остальное почти одинаково.

## Arduino IDE: установка ядра

1.  **Settings → Additional boards manager URLs**:

        https://espressif.github.io/arduino-esp32/package_esp32_index.json

2.  **Boards Manager** → «esp32 by Espressif Systems» → версия **3.3.x**. Ветка 2.x несовместима со многими примерами этого сайта.

3.  Плата для всех трёх: **ESP32S3 Dev Module**.

4.  На Mac с Apple Silicon при ошибке `bad CPU type in executable` поставьте Rosetta 2: `softwareupdate --install-rosetta`.

## Меню Tools по платам

| Пункт | SuperMini | DevKitC-1 N16R8 | CAM N16R8 |
| --- | --- | --- | --- |
| Board | ESP32S3 Dev Module | ESP32S3 Dev Module | ESP32S3 Dev Module |
| USB CDC On Boot | **Enabled** | Enabled — кабель в порт «USB»; Disabled — в порт «UART» | как DevKitC |
| Flash Size | **4MB (32Mb)** | 16MB (128Mb) | 16MB (128Mb) |
| Flash Mode | QIO 80MHz | QIO 80MHz | QIO 80MHz |
| Partition Scheme | Default 4MB with spiffs | 16M Flash (3MB APP/9.9MB FATFS) | 16M Flash (3MB APP/9.9MB FATFS) или Huge APP |
| PSRAM | **QSPI PSRAM** | OPI PSRAM | OPI PSRAM (без неё камера не работает) |
| USB Mode | Hardware CDC and JTAG | Hardware CDC and JTAG | Hardware CDC and JTAG |
| Upload Mode | UART0 / Hardware CDC | UART0 / Hardware CDC | UART0 / Hardware CDC |
| CPU Frequency | 240MHz (WiFi) | 240MHz (WiFi) | 240MHz (WiFi) |

**SuperMini + OPI PSRAM = бесконечная перезагрузка.** Если после прошивки в мониторе циклический reset или плата «пропала» — смените PSRAM на QSPI или Disabled и прошейте снова (при необходимости через режим BOOT).

**N16R8 + QSPI PSRAM**: плата загрузится, но `psramFound()` вернёт false, а камера не инициализируется.

### Какой порт DevKitC выбрать

- **«UART»** (через мост CP2102/CH343): Serial всегда виден, порт не исчезает при перезагрузке. USB CDC On Boot: **Disabled**.
- **«USB»** (нативный): можно отлаживать через JTAG, эмулировать клавиатуру/мышь (USB HID). USB CDC On Boot: **Enabled**. Порт пропадает на время перезагрузки — это нормально.

Если в Serial Monitor пусто — почти всегда выбран не тот порт или не та настройка USB CDC On Boot.

## PlatformIO (pioarduino)

Официальная платформа PlatformIO застряла на ядре 2.x. Для ядра 3.x используйте форк **pioarduino**. Один `platformio.ini` с тремя окружениями:

```ini
; platformio.ini — три платы в одном проекте
[env]
platform = https://github.com/pioarduino/platform-espressif32/releases/download/stable/platform-espressif32.zip
framework = arduino
board = esp32-s3-devkitc-1
monitor_speed = 115200
monitor_filters = esp32_exception_decoder
board_build.flash_mode = qio

; ESP32-S3 SuperMini: 4 МБ flash, 2 МБ Quad PSRAM
[env:supermini]
board_build.arduino.memory_type = qio_qspi
board_upload.flash_size = 4MB
board_build.partitions = default.csv
build_flags =
  -DBOARD_HAS_PSRAM
  -DARDUINO_USB_CDC_ON_BOOT=1
  -DARDUINO_USB_MODE=1

; DevKitC-1 N16R8: 16 МБ flash, 8 МБ Octal PSRAM
[env:devkitc_n16r8]
board_build.arduino.memory_type = qio_opi
board_upload.flash_size = 16MB
board_build.partitions = default_16MB.csv
; USB_CDC_ON_BOOT: 0 — кабель в порт «UART», 1 — в порт «USB»
build_flags =
  -DBOARD_HAS_PSRAM
  -DARDUINO_USB_CDC_ON_BOOT=0

; CAM N16R8: как DevKitC, плюс камера
[env:cam_n16r8]
board_build.arduino.memory_type = qio_opi
board_upload.flash_size = 16MB
board_build.partitions = default_16MB.csv
build_flags =
  -DBOARD_HAS_PSRAM
  -DARDUINO_USB_CDC_ON_BOOT=0
```

Сборка и прошивка конкретной платы: `pio run -e supermini -t upload`, монитор: `pio device monitor -e supermini`.

`pio device monitor` блокирует терминал. Для автоматической проверки (например, из Claude Code) удобнее короткий Python-скрипт на pyserial, который читает порт N секунд и выходит.

## Прошивка и режим BOOT

| Ситуация                        | Что делать                                                                                                                               |
|---------------------------------|------------------------------------------------------------------------------------------------------------------------------------------|
| Порт не появляется              | Проверьте кабель (не только зарядный). Затем: зажать **BOOT** → нажать и отпустить **RESET** → отпустить BOOT. Появится порт загрузчика. |
| «Failed to connect to ESP32-S3» | То же: вход в режим загрузчика кнопками, затем Upload.                                                                                   |
| Прошилось, но скетч не стартует | После прошивки через BOOT нажмите RESET. С нативным USB плата иногда остаётся в загрузчике.                                              |
| Порт меняет имя после прошивки  | Нормально для нативного USB: загрузчик и скетч — разные USB-устройства. Выберите порт заново.                                            |

### Стереть flash полностью

Помогает при «странном» поведении после смены схемы разделов или NVS:

```sh
esptool --chip esp32s3 --port /dev/cu.usbmodem1101 erase_flash
```

В Arduino IDE то же самое: Tools → Erase All Flash Before Sketch Upload → Enabled (один раз).

## Драйверы

- **Нативный USB** (SuperMini, порт «USB» DevKitC): драйвер не нужен ни на macOS, ни на Windows 10/11, ни на Linux.
- **Мост USB-UART** (порт «UART»/«COM»): CP210x или CH34x. На свежих macOS и Windows обычно подхватывается сам. Если порта нет — драйвер с сайта Silicon Labs или WCH.
- **Linux**: добавьте пользователя в группу `dialout` (или `uucp` на Arch) и перелогиньтесь.

## Где смотреть имя порта

| ОС      | Нативный USB                         | Мост USB-UART                                  |
|---------|--------------------------------------|------------------------------------------------|
| macOS   | `/dev/cu.usbmodem…`                  | `/dev/cu.usbserial-…`, `/dev/cu.wchusbserial…` |
| Linux   | `/dev/ttyACM0`                       | `/dev/ttyUSB0`                                 |
| Windows | `COMn` — Диспетчер устройств → Порты |                                                |

```sh
ls /dev/cu.*          # macOS
ls /dev/ttyACM* /dev/ttyUSB*   # Linux
pio device list       # PlatformIO, любая ОС
```

Проверено для arduino-esp32 3.3.x. Названия схем разделов в меню могут немного отличаться между версиями ядра.
