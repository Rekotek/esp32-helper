// Данные о платах и выводах. Статусы: free — свободен, caution — с осторожностью,
// busy — занят на плате, na — не выведен / недоступен.

  // Свойства самого чипа ESP32-S3 (одинаковы для всех плат)
  function chip(g) {
    const f = [];
    if (g >= 1 && g <= 10) f.push("ADC1_CH" + (g - 1));
    if (g >= 11 && g <= 20) f.push("ADC2_CH" + (g - 11));
    if (g >= 1 && g <= 14) f.push("TOUCH" + g);
    if (g <= 21) f.push("RTC");
    const sp = {
      0: "strapping (BOOT)", 3: "strapping (источник JTAG)", 15: "XTAL_32K_P", 16: "XTAL_32K_N",
      19: "USB D−", 20: "USB D+", 39: "MTCK (JTAG)", 40: "MTDO (JTAG)", 41: "MTDI (JTAG)", 42: "MTMS (JTAG)",
      43: "U0TXD", 44: "U0RXD", 45: "strapping (VDD_SPI)", 46: "strapping (ROM-лог)",
      33: "SPIIO4", 34: "SPIIO5", 35: "SPIIO6", 36: "SPIIO7", 37: "SPIDQS",
      26: "SPICS1 (PSRAM)", 27: "SPIHD", 28: "SPIWP", 29: "SPICS0", 30: "SPICLK", 31: "SPIQ", 32: "SPID",
      47: "SPICLK_P", 48: "SPICLK_N",
    };
    if (sp[g]) f.push(sp[g]);
    return f;
  }
  const GPIOS = [...Array(22).keys(), ...Array.from({ length: 23 }, (_, i) => i + 26)]; // 0–21, 26–48

  // Общие правила для всех плат
  function common(g) {
    if (g >= 26 && g <= 32) return ["na", "Внутренняя flash/PSRAM. Не трогать."];
    if (g === 0) return ["caution", "Кнопка BOOT. LOW при старте → режим прошивки."];
    if (g === 3) return ["caution", "Strapping. Обычно можно как вход/выход, но не тянуть принудительно при старте."];
    if (g === 45) return ["caution", "Strapping: при старте должен быть LOW (иначе flash не стартует). Не подключать подтяжку к 3,3 В."];
    if (g === 46) return ["caution", "Strapping: при старте должен быть LOW или висеть в воздухе (внутренняя подтяжка вниз)."];
    if (g >= 39 && g <= 42) return ["caution", "JTAG. Можно как GPIO, если внешний JTAG-отладчик не нужен."];
    if (g === 43 || g === 44) return ["caution", "UART0 — консоль загрузчика. Можно занять, но при старте здесь идёт лог."];
    return null;
  }

  const boards = {
    supermini: {
      name: "ESP32-S3 SuperMini",
      short: "SuperMini",
      chip: "ESP32-S3FH4R2",
      mem: "4 МБ flash (QIO) + 2 МБ PSRAM Quad (QSPI)",
      psram: "QSPI PSRAM",
      usb: "1 × USB-C, нативный USB (Serial/JTAG)",
      led: "WS2812 RGB на GPIO48",
      size: "≈ 22,5 × 18 мм",
      exposed: "Бок: 5V, GND, 3V3, 43, 44, 1–13. Снизу площадки: 14–18, 21, 33–42, 45–48, B+, B−",
      pin(g) {
        const c = common(g);
        if (g === 0) return ["na", "Кнопка BOOT, на разъём не выведен."];
        if (g === 19 || g === 20) return ["na", "Заняты USB-C, на разъём не выведены."];
        if (c) return c;
        if (g === 48) return ["caution", "Встроенный RGB WS2812. Управление: rgbLedWrite(48, r, g, b)."];
        if (g === 17 || g === 18) return ["free", "Свободен. Ток по умолчанию 10 мА (у остальных 20 мА). UART1 по умолчанию (TX 17, RX 18). ADC2."];
        if (g >= 11 && g <= 18) return ["free", "Свободен. Аналоговый вход ADC2 не работает при включённом Wi-Fi."];
        if (g >= 33 && g <= 38) return ["free", "Свободен (PSRAM в корпусе чипа Quad, линии 33–37 не заняты). Площадка снизу."];
        if (g === 14 || g === 21 || g === 47) return ["free", "Свободен. Площадка на обратной стороне."];
        return ["free", "Свободен."];
      },
      extra: { 8: "I2C SDA по умолчанию", 9: "I2C SCL по умолчанию", 10: "SPI SS", 11: "SPI MOSI", 12: "SPI SCK", 13: "SPI MISO" },
    },
    devkitc: {
      name: "ESP32-S3-DevKitC-1 N16R8",
      short: "DevKitC N16R8",
      chip: "Модуль ESP32-S3-WROOM-1-N16R8",
      mem: "16 МБ flash (QIO) + 8 МБ PSRAM Octal (OPI)",
      psram: "OPI PSRAM",
      usb: "2 × USB: «UART» (мост USB-UART) и «USB» (нативный)",
      led: "WS2812 RGB: GPIO38 (v1.1) или GPIO48 (v1.0)",
      size: "≈ 69 × 26 мм, 2 × 22 вывода",
      exposed: "J1: 3V3, RST, 4–7, 15–18, 8, 3, 46, 9–14, 5V, G. J3: G, TX(43), RX(44), 1, 2, 42–35, 0, 45, 48, 47, 21, 20, 19, G",
      pin(g) {
        if (g >= 33 && g <= 37) return ["busy", g <= 34
          ? "Октальная PSRAM. На гребёнку не выведен."
          : "Октальная PSRAM модуля N16R8. На гребёнке есть, но использовать НЕЛЬЗЯ."];
        if (g === 19 || g === 20) return ["caution", "Порт «USB» (нативный). Как GPIO — только если этот порт не используется."];
        if (g === 43 || g === 44) return ["caution", "Подключены к мосту USB-UART (порт «UART»). Лучше не занимать."];
        if (g === 0) return ["caution", "Кнопка BOOT, выведен на J3. LOW при старте → режим прошивки."];
        const c = common(g);
        if (c) return c;
        if (g === 38) return ["caution", "RGB LED на ревизии v1.1. На v1.0 свободен."];
        if (g === 48) return ["caution", "RGB LED на ревизии v1.0. На v1.1 свободен."];
        if (g >= 11 && g <= 18) return ["free", "Свободен. ADC2 не работает при Wi-Fi."];
        return ["free", "Свободен."];
      },
      extra: { 8: "I2C SDA по умолчанию", 9: "I2C SCL по умолчанию", 10: "SPI SS", 11: "SPI MOSI", 12: "SPI SCK", 13: "SPI MISO" },
    },
    cam: {
      name: "ESP32-S3 N16R8 CAM",
      short: "CAM N16R8",
      chip: "Модуль ESP32-S3-WROOM-1-N16R8 + камера OV2640/OV3660",
      mem: "16 МБ flash (QIO) + 8 МБ PSRAM Octal (OPI)",
      psram: "OPI PSRAM",
      usb: "Обычно 2 × USB-C: через мост USB-UART и нативный",
      led: "Чаще WS2812 на GPIO48 (проверьте на своей плате)",
      size: "Зависит от производителя",
      exposed: "Зависит от производителя: сверяйте с надписями на плате",
      cam: { 4: "SIOD (SDA камеры)", 5: "SIOC (SCL камеры)", 6: "VSYNC", 7: "HREF", 8: "Y4 (D2)", 9: "Y3 (D1)", 10: "Y5 (D3)", 11: "Y2 (D0)", 12: "Y6 (D4)", 13: "PCLK", 15: "XCLK", 16: "Y9 (D7)", 17: "Y8 (D6)", 18: "Y7 (D5)" },
      sd: { 38: "SD CMD", 39: "SD CLK", 40: "SD D0" },
      pin(g) {
        if (this.cam[g]) return ["busy", "Камера: " + this.cam[g] + ". Не использовать, пока камера установлена."];
        if (this.sd[g]) return ["caution", "Слот microSD (SD_MMC 1-bit): " + this.sd[g] + ". Свободен, если карта не используется."];
        if (g >= 33 && g <= 37) return ["busy", "Октальная PSRAM модуля N16R8. Использовать нельзя."];
        if (g === 19 || g === 20) return ["caution", "Нативный USB-порт. Как GPIO — только если он не используется."];
        if (g === 43 || g === 44) return ["caution", "UART0, подключены к мосту USB-UART. Лучше не занимать."];
        const c = common(g);
        if (c) return c;
        if (g === 48) return ["caution", "Встроенный RGB LED (на большинстве CAM-плат). Проверьте, выведен ли на гребёнку."];
        if (g === 14) return ["free", "Свободен. ADC2 не работает при Wi-Fi. Проверьте, выведен ли на гребёнку."];
        return ["free", "Свободен. Проверьте, выведен ли на гребёнку."];
      },
      extra: {},
    },
  };

  export const BOARDS = boards;
  export { GPIOS };
  export const chipFuncs = chip;
  export function pinInfo(boardKey, g) {
    const b = boards[boardKey];
    const [status, note] = b.pin(g);
    const funcs = chip(g).concat(b.extra[g] ? [b.extra[g]] : []);
    return { status, note, funcs };
  };
  export const STATUS_LABEL = { free: "свободен", caution: "осторожно", busy: "занят", na: "нет" };
