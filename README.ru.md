# ESP32 под рукой

[English version](README.md)

Справочник по ESP32-S3 SuperMini для учеников курса «ESP32-S3 SuperMini на практике». Сайт на [VitePress](https://vitepress.dev), публикуется на Vercel. Устроен так же, как [fpga-helper](https://github.com/Rekotek/fpga-helper).

## Структура

```
docs/
  index.md         главная
  start/           с чего начать: установка на macOS 27, карта курса
  board/           платы, интерактивная распиновка, правило 3,3 В, питание и калькуляторы
  arduino/         настройка IDE и PlatformIO, шпаргалка API ядра 3.x, стиль кода
  modules/         подключение модулей курса, камера N16R8
  sketches/        скетчи занятий и игр (код подключается из docs/snippets)
  help/            симптом → причина → решение
  snippets/        скетчи .ino; страницы вставляют их через <<< @/snippets/...
  public/          favicon
test/compile.sh    собирает все скетчи arduino-cli
.github/workflows  GitHub Actions: сборка скетчей на каждый push в docs/snippets
```

Код на страницах скетчей не копируется руками: он вставляется из `docs/snippets/<имя>/<имя>.ino`. Поменяли скетч — поменялся сайт, а GitHub Actions проверил, что он собирается.

## Локально

```sh
npm install
npm run docs:dev        # http://localhost:5173
npm run docs:build      # собрать в docs/.vitepress/dist
npm run test:sketches   # собрать все скетчи: нужен arduino-cli с ядром esp32 3.3.12 и библиотеками курса
```

## Публикация на Vercel

1. На vercel.com: **Add New → Project → Import** этот репозиторий.
2. Настройки подхватятся из `vercel.json` (Build: `npm run docs:build`, Output: `docs/.vitepress/dist`). Нажать **Deploy**.

Дальше каждый `git push` в основную ветку пересобирает сайт сам.

## Как добавлять материал

- Новый скетч: папка `docs/snippets/<имя>/` с файлом `<имя>.ino` (имя папки и файла совпадают — так требует arduino-cli), вставка на страницу через `<<< @/snippets/<имя>/<имя>.ino{cpp}`.
- Новая ошибка: строка в `docs/help/errors.md`.
- Новая страница: файл `.md` в папке раздела и пункт в `sidebar` этого раздела в `docs/.vitepress/config.mts`.
- Данные распиновки: `docs/.vitepress/theme/boards.js`.

## Лицензия

MIT — файл `LICENSE`.
