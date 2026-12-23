# Туториалы для моддеров / Modding tutorials

Пошаговые уроки для начинающих: как менять Doom 3 данными (`.def`, скрипты, консоль) и кодом C++, не ломая оригинальный движок.
Step-by-step lessons for beginners: how to modify Doom 3 with data (`.def`, scripts, console) and C++ code without breaking the original engine.

## Две версии / Two versions

| Тема / Topic | Русская версия | English version |
|---|---|---|
| 1. Данные игры, папка мода и `.pk4` / Game data, mod folder and `.pk4` | [`ru/01-game-data-and-mods.md`](ru/01-game-data-and-mods.md) | [`en/01-game-data-and-mods.md`](en/01-game-data-and-mods.md) |
| 2. `entityDef`: описание сущностей в `.def` / Describing entities in `.def` | [`ru/02-entitydefs.md`](ru/02-entitydefs.md) | [`en/02-entitydefs.md`](en/02-entitydefs.md) |
| 3. Скрипты карты: `main`, `call*` и объект `sys` / Map scripts: `main`, `call*` and the `sys` object | [`ru/03-map-scripts.md`](ru/03-map-scripts.md) | [`en/03-map-scripts.md`](en/03-map-scripts.md) |
| 4. CVar'ы и консольные команды / CVars and console commands | [`ru/04-cvars-and-commands.md`](ru/04-cvars-and-commands.md) | [`en/04-cvars-and-commands.md`](en/04-cvars-and-commands.md) |
| 5. Первое изменение кода на C++ / Your first C++ gameplay change | [`ru/05-first-cpp-mod.md`](ru/05-first-cpp-mod.md) | [`en/05-first-cpp-mod.md`](en/05-first-cpp-mod.md) |

## Как устроены уроки / How the lessons work

- Каждый урок самодостаточен, но идти по порядку проще: 1 → 2 → 3 → 4 → 5.
- Код и команды в уроках — **примеры**. В этом репозитории исходники Doom 3 не изменялись: здесь только комментарии и документация.
- Все утверждения об поведении движка сверены с исходниками (ссылки на файлы и функции даны в тексте уроков).
- Сборка оригинального дерева 2011 года на современном компиляторе не гарантируется (см. корневой `README.md`).

Each lesson is self-contained, but going in order is easier: 1 → 2 → 3 → 4 → 5.
Code and commands in the lessons are **examples**. The Doom 3 source in this repository is unmodified: it only carries comments and documentation.
The original 2011 tree is not guaranteed to build with a modern compiler (see the root `README.md`).
