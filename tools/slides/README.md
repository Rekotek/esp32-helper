# Генератор слайдов уроков

Не входит в сайт. Используется для слайдов уроков (артефакт типа Slides).

- `deck.css`: общий стиль всех колод курса.
- `slidegen.py`: функции `cover`, `head`, `code`, `codeslide`, `cards` и `build(root, title, footer, order, sections, S)`.
  `S[id] = (класс секции: '' | 'dark' | 'accent', html тела, заметки докладчика)`.
  `build` пишет `project/deck.json`, `project/deck.css`, `project/slides/*.html` и возвращает список файлов для publish_files
  (deck.json первым, затем deck.css, затем слайды).

Структура колоды урока: cover, idea (accent), 4 слайда занятия 1, recap (dark), 2 слайда занятия 2, diy, check.
