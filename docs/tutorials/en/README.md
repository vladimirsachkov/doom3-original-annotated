# Modding tutorials (English edition)

Step-by-step lessons for beginners: how to modify Doom 3 with data (`.def`, scripts, console) and C++ code without breaking the original engine.

> **Русская версия:** [`../ru/README.md`](../ru/README.md). Комментарии в исходниках (`neo/`) двуязычные: `[EN]` + `[RU]`.

## Lessons

1. [Game data, the mod folder and `.pk4`](01-game-data-and-mods.md) — where the engine finds files, `fs_game`, search order, packing a mod.
2. [`entityDef`: describing entities in `.def` files](02-entitydefs.md) — format, `inherit` chains, `spawnclass` and `spawnfunc`, console debugging.
3. [Map scripts: `main`, `call*` and the `sys` object](03-map-scripts.md) — how scripts start, language syntax, built-in functions, reloading.
4. [CVars and console commands](04-cvars-and-commands.md) — flags, adding your own cvars and commands to `neo/game`.
5. [Your first C++ gameplay change](05-first-cpp-mod.md) — a step-by-step example, building, saves and `TypeInfo`, a checklist.

## How the lessons work

- Each lesson is self-contained, but going in order is easier: 1 → 2 → 3 → 4 → 5.
- Code and commands in the lessons are **examples**. The Doom 3 source in this repository is unmodified: it only carries comments and documentation.
- Every claim about engine behavior is checked against the source (file and function references are given in the lessons).
- The original 2011 tree is not guaranteed to build with a modern compiler (see the root `README.md`).

Shared index of both editions: [`../README.md`](../README.md).
