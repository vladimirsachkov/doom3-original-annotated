# Doom 3 Source — Bilingual Annotated Edition / Исходники Doom 3 с комментариями RU/EN

**Оригинальные исходники Doom 3 (GPL, релиз id Software от 22 ноября 2011) + обучающая документация на русском и английском языках и двуязычные комментарии в коде.**
**Original Doom 3 GPL source (id Software release, November 22, 2011) + beginner-friendly documentation in separate Russian and English editions, and bilingual comments in the code.**

[Русский](#русский) | [English](#english)

---

## Русский

### Что это за репозиторий

Здесь лежит **оригинальный, не изменённый по поведению** код Doom 3 из релиза id Software 2011 года. Мы не добавляем модов и не меняем логику игры — мы **объясняем** её:

- добавляем двуязычные комментарии `[EN]` / `[RU]` к переменным, функциям и параметрам прямо в исходниках;
- пишем простые текстовые «экскурсии» по каждому модулю в **отдельной русской** ([`docs/ru/`](docs/ru/README.md)) и **отдельной английской** ([`docs/en/`](docs/en/README.md)) версиях;
- делаем исходники понятными даже тем, кто впервые открыл C++-проект такого размера.

Работа идёт постепенно, партиями: от партии к партии комментируются новые файлы, обновляются учебники и [`docs/PROGRESS.md`](docs/PROGRESS.md). Код при этом остаётся рабочим оригиналом. Комментарии добавлены с помощью AI-агента OpenCode.


### С чего начать

1. **[`docs/ru/README.md`](docs/ru/README.md)** — оглавление русской версии документации.
2. **[`docs/ru/modules/overview.md`](docs/ru/modules/overview.md)** — общая картина: как устроен Doom 3 на пальцах.
3. **[`docs/ru/modules/for-beginners.md`](docs/ru/modules/for-beginners.md)** — если C++ в новинку: классы, указатели, `idVec3`, `Think` и другие страшные слова.
4. Хотите сразу менять игру — пройдите **[туториалы для моддеров](docs/tutorials/ru/README.md)**: пять пошаговых уроков (данные и `.pk4`, `entityDef`, скрипты, cvar'ы и команды, первое изменение C++). Английская версия — [`docs/tutorials/en/README.md`](docs/tutorials/en/README.md).
5. Файл нужного модуля из таблицы ниже.
6. Если хотите сразу код — откройте, например, [`neo/TypeInfo/TypeInfoGen.h`](neo/TypeInfo/TypeInfoGen.h) или [`neo/game/physics/Force.h`](neo/game/physics/Force.h): там уже стоят комментарии `[EN]`/`[RU]`.
7. Что уже сделано и что в следующих партиях — [`docs/PROGRESS.md`](docs/PROGRESS.md).

Английская версия учебников начинается с [`docs/en/README.md`](docs/en/README.md); комментарии в исходниках при этом общие для обеих версий.

### Модули: что где лежит

| Модуль | Простыми словами | Учебник (RU) | Статус комментариев |
|---|---|---|---|
| [`neo/idlib`](neo/idlib) | «Стандартная библиотека»: строки, массивы, математика, геометрия, хеши | [`idlib.md`](docs/ru/modules/idlib.md) | 7 контейнеров (`Stack`, `Queue`, `BinSearch`, `PlaneSet`, `StrPool`, `StrList`, `HashTable`) |
| [`neo/framework`](neo/framework) | Каркас движка: запуск, консоль, команды, cvars, файлы, сессии, ввод | [`framework.md`](docs/ru/modules/framework.md) | 32 файла: 9 из партии 1 + 12 из партии 2 + 11 из партии 3 (`CVarSystem`, `CmdSystem.cpp`, `DeclEntityDef`, `DemoFile`, `EventLoop.cpp`, `Session.h`, `Console.cpp`, `KeyInput.cpp`, `UsercmdGen.cpp`, `File.h/.cpp`, `EditField.h/.cpp`, `DeclManager.h`, `Unzip.h`, `FileSystem.h`, `DeclTable.h/.cpp`, `DeclSkin.h/.cpp`) |
| [`neo/cm`](neo/cm) | Модели столкновений: «врежется ли объект в стену и где» | [`cm.md`](docs/ru/modules/cm.md) | 10 из 10 файлов: партии 1, 2, 7 (`load`, `translate`, `rotate`) |
| [`neo/game`](neo/game) | Правила игры: игрок, монстры, оружие, двери, физика, скрипты, сохранения | [`game.md`](docs/ru/modules/game.md) | 116 из 135 файлов: физика (34), `WorldSpawn.h/.cpp`, `Game_local.h`, `Game_network.cpp`, `Target.cpp`, `GameEdit.h/.cpp`, `Misc.h`, камеры, свет, звук, эффекты, PVS, `Moveable.h/.cpp`, `Item.h/.cpp`, `Trigger.h/.cpp`, цели, лифты, `gamesys` (классы: `Class.cpp`, события, cvars, `SaveGame.h/.cpp`, рефлексия, событийная система), IK и AF-контроллер, `AFEntity.h`, `Actor.h`, `Weapon.h`, `MultiplayerGame.h`, `anim/Anim.h`, `anim/Anim.cpp`, `anim/Anim_Testmodel.h`, `anim/Anim_Testmodel.cpp`, `anim/Anim_Import.cpp`, `BrittleFracture.h/.cpp`, `ai/AAS.h`, `ai/AAS_local.h`, `ai/AAS.cpp`, `ai/AAS_debug.cpp`, `ai/AAS_routing.cpp`, `ai/AAS_pathing.cpp`, `ai/AI.h`, `ai/AI_pathing.cpp`, `Player.h`, `Projectile.h`, `ai/AI_Vagary.cpp`, `script/Script_Program.h`, `script/Script_Interpreter.h`, `script/Script_Compiler.h`, `script/Script_Thread.h` |
| [`neo/d3xp`](neo/d3xp) | Дополнение Resurrection of Evil (отдельная DLL) | [`d3xp.md`](docs/ru/modules/d3xp.md) | запланировано |
| [`neo/renderer`](neo/renderer) | Графика: OpenGL, материалы, текстуры, модели, свет и тени | [`renderer.md`](docs/ru/modules/renderer.md) | запланировано |
| [`neo/sound`](neo/sound) | Звук: микширование, WAV/OGG, 3D-звук | [`sound.md`](docs/ru/modules/sound.md) | запланировано |
| [`neo/sys`](neo/sys) | Платформа: окно, ввод ОС, потоки, сеть, файлы ОС | [`sys.md`](docs/ru/modules/sys.md) | запланировано |
| [`neo/ui`](neo/ui) | Внутренний GUI: окна, кнопки, списки, слайдеры | [`ui.md`](docs/ru/modules/ui.md) | 42 из 44 файлов: `GameWindow`, `FieldWindow`, `BindWindow`, `MarkerWindow`, `ChoiceWindow.h`, `ChoiceWindow.cpp`, `EditWindow.h`, `EditWindow.cpp`, `ListGUI.h`, `ListGUI.cpp`, `ListGUILocal.h`, `ListWindow.h`, `ListWindow.cpp`, `RenderWindow.h`, `RenderWindow.cpp`, `SimpleWindow.h`, `SimpleWindow.cpp`, `SliderWindow.h`, `SliderWindow.cpp`, `Window.h`, `GameSSDWindow.h`, `Rectangle.h`, `Winvar.cpp`, `Winvar.h`, `RegExp.h`, `RegExp.cpp`, `RegExp_old.h`, `GuiScript.h`, `GuiScript.cpp`, `GameBearShootWindow.h`, `GameBearShootWindow.cpp`, `GameBustOutWindow.h/.cpp`, `UserInterfaceLocal.h`, `UserInterface.h`, `UserInterface.cpp`, `DeviceContext.h`, `DeviceContext.cpp` |
| [`neo/TypeInfo`](neo/TypeInfo) | Генератор таблиц типов C++ для сохранений и скриптов | [`TypeInfo.md`](docs/ru/modules/TypeInfo.md) | **весь модуль (3 файла)** |
| [`neo/MayaImport`](neo/MayaImport) | Плагин экспорта моделей из Maya | [`MayaImport.md`](docs/ru/modules/MayaImport.md) | запланировано |
| [`neo/tools`](neo/tools) | Редакторы и компиляторы (`dmap`, Radiant, Particle Editor и др.) | [`tools.md`](docs/ru/modules/tools.md) | запланировано |
| [`neo/curl`](neo/curl) | Сторонняя библиотека libcurl | [`curl.md`](docs/ru/modules/curl.md) | сторонний код, последняя очередь |
| [`neo/openal`](neo/openal) | Сторонняя библиотека OpenAL | [`openal.md`](docs/ru/modules/openal.md) | сторонний код, последняя очередь |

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
- У функций перечисляются все параметры (`@param`), у полей и переменных — назначение и единицы измерения, где это важно.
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

- adding bilingual `[EN]` / `[RU]` comments to variables, functions and parameters directly in the source;
- writing beginner-friendly plain-language guides for every module as **two separate editions**: a **[Russian edition](docs/ru/README.md)** and an **[English edition](docs/en/README.md)**;
- aiming to make the code understandable even to someone opening a C++ project of this size for the first time.

The work proceeds incrementally in batches: more files are annotated, the guides and [`docs/PROGRESS.md`](docs/PROGRESS.md) are updated, and the code itself stays the untouched original.

### Where to start

1. **[`docs/en/README.md`](docs/en/README.md)** — table of contents of the English documentation edition.
2. **[`docs/en/modules/overview.md`](docs/en/modules/overview.md)** — the big picture: how Doom 3 fits together.
3. **[`docs/en/modules/for-beginners.md`](docs/en/modules/for-beginners.md)** — new to C++? Classes, pointers, `idVec3`, `Think` and other scary words.
4. Want to start changing the game — work through the **[modding tutorials](docs/tutorials/en/README.md)**: five step-by-step lessons (data and `.pk4`, `entityDef`, scripts, cvars and commands, your first C++ change). Russian edition: [`docs/tutorials/ru/README.md`](docs/tutorials/ru/README.md).
5. Open the guide for the module you need from the table below.
6. To see the comment style right away, open [`neo/TypeInfo/TypeInfoGen.h`](neo/TypeInfo/TypeInfoGen.h) or [`neo/game/physics/Force.h`](neo/game/physics/Force.h) — they already carry `[EN]`/`[RU]` comments.
7. What is done and what comes in the next batches: [`docs/PROGRESS.md`](docs/PROGRESS.md).

The Russian edition starts at [`docs/ru/README.md`](docs/ru/README.md); the comments in the source code are shared by both editions.

### Modules

| Module | In plain words | Guide (EN) | Annotation status |
|---|---|---|---|
| [`neo/idlib`](neo/idlib) | id Software's foundation library: strings, arrays, math, geometry, hashing | [`idlib.md`](docs/en/modules/idlib.md) | 7 containers (`Stack`, `Queue`, `BinSearch`, `PlaneSet`, `StrPool`, `StrList`, `HashTable`) |
| [`neo/framework`](neo/framework) | Engine shell: startup, console, commands, cvars, files, sessions, input | [`framework.md`](docs/en/modules/framework.md) | 32 files: 9 from batch 1 + 12 from batch 2 + 11 from batch 3 (`CVarSystem`, `CmdSystem.cpp`, `DeclEntityDef`, `DemoFile`, `EventLoop.cpp`, `Session.h`, `Console.cpp`, `KeyInput.cpp`, `UsercmdGen.cpp`, `File.h/.cpp`, `EditField.h/.cpp`, `DeclManager.h`, `Unzip.h`, `FileSystem.h`, `DeclTable.h/.cpp`, `DeclSkin.h/.cpp`) |
| [`neo/cm`](neo/cm) | Collision models: "will the object hit a wall, and where?" | [`cm.md`](docs/en/modules/cm.md) | 10 of 10 files: batches 1, 2, 7 (`load`, `translate`, `rotate`) |
| [`neo/game`](neo/game) | Game rules: the player, monsters, weapons, doors, physics, scripting, saves | [`game.md`](docs/en/modules/game.md) | 116 of 135 files: physics (34), `WorldSpawn.h/.cpp`, `Game_local.h`, `Game_network.cpp`, `Target.cpp`, `GameEdit.h/.cpp`, `Misc.h`, cameras, lights, sound, effects, PVS, `Moveable.h/.cpp`, `Item.h/.cpp`, `Trigger.h/.cpp`, targets, movers, `gamesys` (classes: `Class.cpp`, events, cvars, `SaveGame.h/.cpp`, reflection, event system), IK and the AF controller, `AFEntity.h`, `Actor.h`, `Weapon.h`, `MultiplayerGame.h`, `anim/Anim.h`, `anim/Anim.cpp`, `anim/Anim_Testmodel.h`, `anim/Anim_Testmodel.cpp`, `anim/Anim_Import.cpp`, `BrittleFracture.h/.cpp`, `ai/AAS.h`, `ai/AAS_local.h`, `ai/AAS.cpp`, `ai/AAS_debug.cpp`, `ai/AAS_routing.cpp`, `ai/AAS_pathing.cpp`, `ai/AI.h`, `ai/AI_pathing.cpp`, `Player.h`, `Projectile.h`, `ai/AI_Vagary.cpp`, `script/Script_Program.h`, `script/Script_Interpreter.h`, `script/Script_Compiler.h`, `script/Script_Thread.h` |
| [`neo/d3xp`](neo/d3xp) | Resurrection of Evil expansion (separate game DLL) | [`d3xp.md`](docs/en/modules/d3xp.md) | planned |
| [`neo/renderer`](neo/renderer) | Graphics: OpenGL, materials, textures, models, lights and shadows | [`renderer.md`](docs/en/modules/renderer.md) | planned |
| [`neo/sound`](neo/sound) | Audio: mixing, WAV/OGG, 3D sound | [`sound.md`](docs/en/modules/sound.md) | planned |
| [`neo/sys`](neo/sys) | Platform layer: window, OS input, threads, networking, OS files | [`sys.md`](docs/en/modules/sys.md) | planned |
| [`neo/ui`](neo/ui) | Built-in GUI: windows, buttons, lists, sliders | [`ui.md`](docs/en/modules/ui.md) | 42 of 44 files: `GameWindow`, `FieldWindow`, `BindWindow`, `MarkerWindow`, `ChoiceWindow.h`, `ChoiceWindow.cpp`, `EditWindow.h`, `EditWindow.cpp`, `ListGUI.h`, `ListGUI.cpp`, `ListGUILocal.h`, `ListWindow.h`, `ListWindow.cpp`, `RenderWindow.h`, `RenderWindow.cpp`, `SimpleWindow.h`, `SimpleWindow.cpp`, `SliderWindow.h`, `SliderWindow.cpp`, `Window.h`, `GameSSDWindow.h`, `Rectangle.h`, `Winvar.cpp`, `Winvar.h`, `RegExp.h`, `RegExp.cpp`, `RegExp_old.h`, `GuiScript.h`, `GuiScript.cpp`, `GameBearShootWindow.h`, `GameBearShootWindow.cpp`, `GameBustOutWindow.h/.cpp`, `UserInterfaceLocal.h`, `UserInterface.h`, `UserInterface.cpp`, `DeviceContext.h`, `DeviceContext.cpp` |
| [`neo/TypeInfo`](neo/TypeInfo) | C++ type-table generator for save games and scripts | [`TypeInfo.md`](docs/en/modules/TypeInfo.md) | **whole module (3 files)** |
| [`neo/MayaImport`](neo/MayaImport) | Export plug-in for Maya models | [`MayaImport.md`](docs/en/modules/MayaImport.md) | planned |
| [`neo/tools`](neo/tools) | Editors and compilers (`dmap`, Radiant, Particle Editor, etc.) | [`tools.md`](docs/en/modules/tools.md) | planned |
| [`neo/curl`](neo/curl) | Bundled third-party libcurl library | [`curl.md`](docs/en/modules/curl.md) | third-party code, last in line |
| [`neo/openal`](neo/openal) | Bundled third-party OpenAL library | [`openal.md`](docs/en/modules/openal.md) | third-party code, last in line |

### Comment style

```cpp
/*
====================
idForce_Drag::Evaluate
[EN] ...
[RU] ...
@param timeStep [EN] ... / [RU] ...
*/
```

- `[EN]` is the English text, `[RU]` is the Russian translation/explanation.
- Every function documents all parameters (`@param`); fields and variables state their purpose and units where relevant.
- Comments do not change behaviour: the code remains the original release.

### Build notes

This is the original 2011 id Software tree: it builds with old Visual Studio 2010 projects (`neo/doom.sln`) or SCons; modern compilers may require fixes (intentionally not included in the original release). No build patches or gameplay mods were added in this repository — only comments and documentation. Game data (`.pk4`, maps, sounds, textures) is not part of the repository.

### License

Doom 3 source code: Copyright (C) 1999–2011 id Software LLC / ZeniMax Media. Distributed under GNU GPL v3 (or later) with additional terms from id Software. The full text is in [`COPYING.txt`](COPYING.txt). Bundled third-party libraries (`neo/curl`, `neo/openal`, `neo/renderer/jpeg-6`, `neo/sound/OggVorbis`) carry their own licenses inside their folders.

### Repository

<https://github.com/vladimirsachkov/doom3-original-annotated>
