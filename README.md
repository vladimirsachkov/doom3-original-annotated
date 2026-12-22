# Doom 3 Source — Bilingual Annotated Edition / Исходники Doom 3 с комментариями RU/EN

**Оригинальные исходники Doom 3 (GPL, релиз id Software от 22 ноября 2011) + понятная документация и двуязычные комментарии на русском и английском.**
**Original Doom 3 GPL source (id Software release, November 22, 2011) + beginner-friendly docs and bilingual Russian/English comments.**

[Русский](#русский) | [English](#english)

---

## Русский

### Что это за репозиторий

Здесь лежит **оригинальный, не изменённый по поведению** код Doom 3 из релиза id Software 2011 года. Мы не добавляем модов и не меняем логику игры — мы **объясняем** её:

- добавляем комментарии на русском и английском к переменным, функциям и параметрам;
- пишем простые текстовые «экскурсии» по каждому модулю в папке [`docs/modules/`](docs/modules/);
- делаем исходники понятными даже тем, кто впервые открыл C++-проект такого размера.

Работа идёт постепенно («сколько сможешь за раз»): сначала документируем модули и комментируем ключевые файлы, затем следующие. Код при этом остаётся рабочим оригиналом.

### С чего начать

1. **[`docs/README.md`](docs/README.md)** — оглавление документации.
2. **[`docs/modules/overview.md`](docs/modules/overview.md)** — общая картина «как устроен Doom 3 на пальцах».
3. Файл нужного модуля из таблицы ниже.
4. Если хотите сразу код — откройте, например, [`neo/TypeInfo/TypeInfoGen.h`](neo/TypeInfo/TypeInfoGen.h) или [`neo/game/physics/Force.h`](neo/game/physics/Force.h): там уже стоят комментарии `[EN]`/`[RU]`.
5. Что уже сделано и что в следующих партиях — [`docs/PROGRESS.md`](docs/PROGRESS.md).

### Модули: что где лежит

| Модуль | Простыми словами | Подробный файл | Статус комментариев |
|---|---|---|---|
| [`neo/idlib`](neo/idlib) | «Стандартная библиотека»: строки, массивы, математика, геометрия, хеши | [`idlib.md`](docs/modules/idlib.md) | 7 контейнеров (`Stack`, `Queue`, `BinSearch`, `PlaneSet`, `StrPool`, `StrList`, `HashTable`) |
| [`neo/framework`](neo/framework) | Каркас движка: запуск, консоль, команды, cvars, файлы, сессии, ввод | [`framework.md`](docs/modules/framework.md) | 9 файлов (`KeyInput.h`, `UsercmdGen.h`, `CmdSystem.h`, `BuildDefines.h`, `BuildVersion.h`, `Console.h`, `EventLoop.h`, `Compressor.h`, `Common.h`) |
| [`neo/cm`](neo/cm) | Модели столкновений: «врежется ли объект в стену и где» | [`cm.md`](docs/modules/cm.md) | 5 из 10 файлов (`CollisionModel.h`, `CollisionModel_local.h`, `contacts`, `trace`, `debug`) |
| [`neo/game`](neo/game) | Правила игры: игрок, монстры, оружие, двери, физика, скрипты, сохранения | [`game.md`](docs/modules/game.md) | 11 файлов физики (`Force*`, `Force_Field`, `Physics.cpp`) |
| [`neo/d3xp`](neo/d3xp) | Дополнение Resurrection of Evil (отдельная DLL) | [`d3xp.md`](docs/modules/d3xp.md) | запланировано |
| [`neo/renderer`](neo/renderer) | Графика: OpenGL, материалы, текстуры, модели, свет и тени | [`renderer.md`](docs/modules/renderer.md) | запланировано |
| [`neo/sound`](neo/sound) | Звук: микширование, WAV/OGG, 3D-звук | [`sound.md`](docs/modules/sound.md) | запланировано |
| [`neo/sys`](neo/sys) | Платформа: окно, ввод ОС, потоки, сеть, файлы ОС | [`sys.md`](docs/modules/sys.md) | запланировано |
| [`neo/ui`](neo/ui) | Внутренний GUI: окна, кнопки, списки, слайдеры | [`ui.md`](docs/modules/ui.md) | 8 файлов (`GameWindow`, `FieldWindow`, `BindWindow`, `MarkerWindow`) |
| [`neo/TypeInfo`](neo/TypeInfo) | Генератор таблиц типов C++ для сохранений и скриптов | [`TypeInfo.md`](docs/modules/TypeInfo.md) | **весь модуль (3 файла)** |
| [`neo/MayaImport`](neo/MayaImport) | Плагин экспорта моделей из Maya | [`MayaImport.md`](docs/modules/MayaImport.md) | запланировано |
| [`neo/tools`](neo/tools) | Редакторы и компиляторы (`dmap`, Radiant, Particle Editor и др.) | [`tools.md`](docs/modules/tools.md) | запланировано |
| [`neo/curl`](neo/curl) | Сторонняя библиотека libcurl | [`curl.md`](docs/modules/curl.md) | сторонний код, последняя очередь |
| [`neo/openal`](neo/openal) | Сторонняя библиотека OpenAL | [`openal.md`](docs/modules/openal.md) | сторонний код, последняя очередь |

### Как выглядят комментарии

```cpp
/*
====================
idForce_Drag::Evaluate
[EN] ...
[RU] ...
@param timeStep [EN] ... / [RU] ...
*/
```

- `[EN]` — английский текст, `[RU]` — русский перевод/объяснение.
- У функций перечисляются все параметры (`@param`), у переменных и полей — назначение и единицы измерения, где это важно.
- Комментарии не меняют логику: код остаётся оригинальным.

### Важно про сборку

Это дерево id Software 2011 года: проект собирается старыми Visual Studio 2010-проектами (`neo/doom.sln`) или через SCons; на современных компиляторах могут понадобиться исправления (их в оригинале нет). В этом репозитории **не добавлялись патчи сборки и модов** — только комментарии и документация. Игровые данные (`.pk4`, карты, звуки, текстуры) не входят в репозиторий.

### Лицензия

Исходный код Doom 3: Copyright (C) 1999–2011 id Software LLC / ZeniMax Media. Распространяется по GNU GPL v3 (или новее) с дополнительными условиями id Software. Полный текст — в [`COPYING.txt`](COPYING.txt). Сторонние библиотеки (`neo/curl`, `neo/openal`, `neo/renderer/jpeg-6`, `neo/sound/OggVorbis`) имеют собственные лицензии внутри своих папок.

### Публичный репозиторий

<https://github.com/vladimirsachkov/doom3-original-annotated>

---

## English

### What this repository is

This repository contains the **original Doom 3 source code released by id Software in 2011**, without gameplay modifications. We are **explaining** it:

- adding bilingual Russian/English comments to variables, functions and parameters;
- writing beginner-friendly plain-language guides for every module in [`docs/modules/`](docs/modules/);
- keeping the code behavior identical to the original release.

The work is incremental: modules and key files are documented and annotated batch by batch.

### Where to start

1. **[`docs/README.md`](docs/README.md)** — documentation index.
2. **[`docs/modules/overview.md`](docs/modules/overview.md)** — how the Doom 3 engine fits together, explained simply.
3. Pick a module from the table in the Russian section above; each row links to its module guide and source folder.
4. To see the comment style immediately, open [`neo/TypeInfo/TypeInfoGen.h`](neo/TypeInfo/TypeInfoGen.h) or [`neo/game/physics/Force.h`](neo/game/physics/Force.h).

### Module map (short)

- **`neo/idlib`** — id Software's foundation library: strings, containers, math, geometry, hashing.
- **`neo/framework`** — engine shell: startup, console, commands, cvars, filesystem, declarations, sessions, input.
- **`neo/cm`** — collision models: contents, traces, contacts, collision world queries.
- **`neo/game`** — original Doom 3 game DLL: entities, player, monsters/AI, weapons, doors, physics, scripting, saves.
- **`neo/d3xp`** — Resurrection of Evil expansion (separate game DLL).
- **`neo/renderer`** — OpenGL renderer: materials, images, models, dynamic lights, shadow volumes.
- **`neo/sound`** — audio system: channels, WAV/OGG decoding, 3D sound, effects.
- **`neo/sys`** — platform layer (Windows/Linux/macOS): window, input, timers, threads, network.
- **`neo/ui`** — built-in GUI engine for menus, HUD and PDA screens.
- **`neo/TypeInfo`** — reflection/TypeInfo table generator for save games and scripts.
- **`neo/MayaImport`** — Maya export plug-in.
- **`neo/tools`** — map compiler `dmap`, Radiant, particle/material/GUI editors, debuggers.
- **`neo/curl`**, **`neo/openal`** — bundled third-party networking (`libcurl`) and audio (OpenAL) libraries.

### Comment style

Each annotated function has a block with `[EN]` and `[RU]` descriptions and an `@param` entry for every parameter in both languages. Variables and fields carry a paired explanation. Comments are explanatory only; no logic was changed.

### Build notes

The source is the original 2011 GPL release. It ships Visual Studio 2010 projects (`neo/doom.sln`) and SCons files; building on modern compilers may require fixes that are intentionally **not** included here. Game assets (`.pk4` files) are not part of this repository.

### Repository

<https://github.com/vladimirsachkov/doom3-original-annotated>

### License

Doom 3 source code: Copyright (C) 1999–2011 id Software LLC / ZeniMax Media, GNU GPL v3 or later plus the additional id Software terms (see [`COPYING.txt`](COPYING.txt)). Bundled third-party components (`neo/curl`, `neo/openal`, `neo/renderer/jpeg-6`, `neo/sound/OggVorbis`) keep their own licenses.
