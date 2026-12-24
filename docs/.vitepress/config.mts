import { defineConfig } from 'vitepress'

export default defineConfig({
  lang: 'ru-RU',
  title: 'ESP32 под рукой',
  description: 'Справочник по ESP32-S3 SuperMini для учеников курса «ESP32-S3 на практике»',
  cleanUrls: true,
  lastUpdated: true,
  srcExclude: ['snippets/**'],
  head: [['link', { rel: 'icon', href: '/favicon.svg', type: 'image/svg+xml' }]],
  markdown: {
    lineNumbers: false,
    theme: { light: 'github-light', dark: 'github-dark' },
  },
  themeConfig: {
    logo: '/favicon.svg',
    nav: [
      { text: 'Начало', link: '/start/', activeMatch: '^/start/' },
      { text: 'Плата', link: '/board/boards', activeMatch: '^/board/' },
      { text: 'Arduino', link: '/arduino/setup', activeMatch: '^/arduino/' },
      { text: 'Модули', link: '/modules/', activeMatch: '^/modules/' },
      { text: 'Скетчи', link: '/sketches/', activeMatch: '^/sketches/' },
      { text: 'Ошибки', link: '/help/errors', activeMatch: '^/help/' },
    ],
    // Слева — только страницы текущего раздела
    sidebar: {
      '/start/': [
        {
          text: 'Начало',
          items: [
            { text: 'С чего начать', link: '/start/' },
            { text: 'Установка на macOS 27', link: '/start/macos' },
            { text: 'Карта курса', link: '/start/course-map' },
          ],
        },
      ],
      '/board/': [
        {
          text: 'Плата',
          items: [
            { text: 'Платы ESP32-S3', link: '/board/boards' },
            { text: 'Распиновка', link: '/board/pinout' },
            { text: 'Безопасность: 3,3 В', link: '/board/safety' },
            { text: 'Питание и аккумулятор', link: '/board/power' },
          ],
        },
      ],
      '/arduino/': [
        {
          text: 'Arduino и ядро 3.x',
          items: [
            { text: 'Настройка IDE и PlatformIO', link: '/arduino/setup' },
            { text: 'Шпаргалка API', link: '/arduino/api' },
            { text: 'Стиль кода', link: '/arduino/style' },
          ],
        },
      ],
      '/modules/': [
        {
          text: 'Модули',
          items: [
            { text: 'Подключение модулей', link: '/modules/' },
            { text: 'Камера (CAM N16R8)', link: '/modules/camera' },
          ],
        },
      ],
      '/sketches/': [
        {
          text: 'Скетчи курса',
          items: [
            { text: 'Обзор', link: '/sketches/' },
            { text: 'Модуль 1: знакомство', link: '/sketches/m1' },
            { text: 'Модуль 2: старые друзья', link: '/sketches/m2' },
            { text: 'Модуль 3: экраны', link: '/sketches/m3' },
            { text: 'Модуль 4: метеостанция', link: '/sketches/m4' },
            { text: 'Модуль 5: серво', link: '/sketches/m5' },
            { text: 'Модуль 6: ESP-NOW', link: '/sketches/m6' },
            { text: 'Модуль 7: автономность', link: '/sketches/m7' },
            { text: 'Модуль 8: бой в памяти', link: '/sketches/m8' },
            { text: 'Модуль 9: робот-рука', link: '/sketches/m9' },
            { text: 'Модуль 10: машинка', link: '/sketches/m10' },
            { text: 'Модуль 11: данные', link: '/sketches/m11' },
            { text: 'Модуль 12: Bluetooth LE', link: '/sketches/m12' },
            { text: 'Модуль 13: звук и свет', link: '/sketches/m13' },
            { text: 'Модуль 14: камера', link: '/sketches/m14' },
            { text: 'Модуль 15: итоговый проект 2', link: '/sketches/m15' },
            { text: 'Игры', link: '/sketches/games' },
          ],
        },
      ],
      '/help/': [
        {
          text: 'Когда что-то не так',
          items: [
            { text: 'Симптом → причина → решение', link: '/help/errors' },
          ],
        },
      ],
    },
    outline: { level: [2, 3], label: 'На странице' },
    docFooter: { prev: 'Назад', next: 'Дальше' },
    lastUpdated: { text: 'Обновлено' },
    darkModeSwitchLabel: 'Тема',
    sidebarMenuLabel: 'Меню',
    returnToTopLabel: 'Наверх',
    search: {
      provider: 'local',
      options: {
        translations: {
          button: { buttonText: 'Поиск', buttonAriaLabel: 'Поиск' },
          modal: {
            noResultsText: 'Ничего не найдено',
            resetButtonTitle: 'Сбросить',
            footer: { selectText: 'выбрать', navigateText: 'перейти', closeText: 'закрыть' },
          },
        },
      },
    },
    footer: {
      message: 'Курс «ESP32-S3 SuperMini на практике». Скетчи собираются в GitHub Actions на ядре arduino-esp32 3.3.12.',
    },
  },
})
