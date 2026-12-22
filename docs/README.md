# Документация / Documentation

Этот каталог — «карта местности» по исходникам Doom 3 на простом языке.

This directory is a plain-language map of the Doom 3 source code.

## Как читать / How to read

0. Если C++ и Doom 3 для вас в новинку — сначала [`modules/for-beginners.md`](modules/for-beginners.md): словарик классов, указателей и типов `idlib`.
1. Начните с [`modules/overview.md`](modules/overview.md) — общая картина: что за папки, кто с кем разговаривает, с чего начать чтение.
2. Затем откройте файл нужного модуля из таблицы ниже.
3. Для каждого модуля есть отдельный файл: что он делает, какие файлы за что отвечают, с чего начать, какие функции главные и где уже есть двуязычные комментарии.

Start with [`modules/overview.md`](modules/overview.md), then open the module you need from the table below.

## Модули / Modules

| Модуль | Что это простыми словами / In plain words | Файл |
|---|---|---|
| `neo/game` | Правила игры: игрок, монстры, оружие, карты, физика, скрипты, сохранения | [`modules/game.md`](modules/game.md) |
| `neo/d3xp` | Код дополнения «Resurrection of Evil» (отдельная DLL, похожая на `game`) | [`modules/d3xp.md`](modules/d3xp.md) |
| `neo/framework` | Каркас движка: запуск, консоль, команды, файлы, ввод, сессии, меню | [`modules/framework.md`](modules/framework.md) |
| `neo/idlib` | «Стандартная библиотека» id Software: строки, массивы, математика, геометрия, хеши | [`modules/idlib.md`](modules/idlib.md) |
| `neo/cm` | Collision Model: геометрия столкновений — модель, загрузка, трассировка, контакты | [`modules/cm.md`](modules/cm.md) |
| `neo/renderer` | Графика: OpenGL, шейдеры, материалы, текстуры, модели, свет, тени | [`modules/renderer.md`](modules/renderer.md) |
| `neo/sound` | Звук: микширование, загрузка WAV/OGG, эффекты, речь | [`modules/sound.md`](modules/sound.md) |
| `neo/sys` | Платформа: окно, ввод ОС, таймеры, потоки, сеть ОС, файловая система ОС | [`modules/sys.md`](modules/sys.md) |
| `neo/ui` | Внутренний GUI движка: окна, кнопки, слайдеры, привязки клавиш, скрипты GUI | [`modules/ui.md`](modules/ui.md) |
| `neo/TypeInfo` | Генератор метаданных C++ (reflection) для сохранений и скриптов | [`modules/TypeInfo.md`](modules/TypeInfo.md) |
| `neo/MayaImport` | Плагин экспорта моделей из Maya в формат Doom 3 | [`modules/MayaImport.md`](modules/MayaImport.md) |
| `neo/tools` | Редакторы и утилиты: Radiant, Particle Editor, GUI Editor, компиляторы карт и т. д. | [`modules/tools.md`](modules/tools.md) |
| `neo/curl` | Сторонняя библиотека libcurl (HTTP/FTP и т. п.) | [`modules/curl.md`](modules/curl.md) |
| `neo/openal` | Сторонняя библиотека OpenAL (звуковой API) | [`modules/openal.md`](modules/openal.md) |

## Соглашения в комментариях / Comment conventions

- `[EN]` — объяснение на английском, `[RU]` — то же самое на русском.
- В блоках функций: `@param имя` — что означает каждый параметр; `@return` — что возвращает функция.
- Комментарии не меняют поведение кода: только объясняют его.
- Как мы работаем с комментариями и проверяем, что код не изменился: [`COMMENTING_GUIDE.md`](COMMENTING_GUIDE.md).
- Что уже прокомментировано и что дальше: [`PROGRESS.md`](PROGRESS.md).

## Лицензия / License

Исходный код Doom 3 распространяется по GNU GPL v3 (или новее) с дополнительными условиями id Software. Полный текст — в `COPYING.txt` в корне репозитория. Игровые данные (карты, текстуры, звуки) в репозиторий не входят.
