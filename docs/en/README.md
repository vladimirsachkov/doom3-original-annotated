# Doom 3 Source Documentation — English Edition

This directory is a plain-language map of the Doom 3 source tree. Here you will find beginner-friendly guides to the engine's C++ code and to the game rules, so newcomers can find their way around and modders can locate the right files quickly.

> **Русская версия:** [`../ru/README.md`](../ru/README.md). Comments in the source code itself (`neo/`) remain bilingual: `[EN]` + `[RU]`.

## How to read

0. New to C++ or to Doom 3? Start with [`modules/for-beginners.md`](modules/for-beginners.md): a short glossary of classes, pointers, `idlib` types and game terms.
1. Want to change the game right away? Work through the [modding tutorials](../tutorials/en/README.md): five step-by-step lessons (game data and `.pk4`, `entityDef`, map scripts, cvars and commands, your first C++ change). The Russian edition is in [`../tutorials/ru/`](../tutorials/ru/README.md).
2. Then read [`modules/overview.md`](modules/overview.md) — the big picture: which modules exist, who talks to whom, and where reading makes sense to begin.
3. Next, open the guide for the module you need from the table below.
4. Every module has its own guide: what it does in plain words, which file is responsible for what, where to start reading, the main functions, and where bilingual comments already exist.
5. What is already annotated and what comes next: [`../PROGRESS.md`](../PROGRESS.md).

## Modules

| Module | In plain words | Guide |
|---|---|---|
| `neo/game` | Game rules: the player, monsters, weapons, maps, physics, scripts, saves | [`modules/game.md`](modules/game.md) |
| `neo/d3xp` | Code of the *Resurrection of Evil* expansion (a separate DLL modelled on `game`) | [`modules/d3xp.md`](modules/d3xp.md) |
| `neo/framework` | Engine shell: startup, console, commands, files, input, sessions, menus | [`modules/framework.md`](modules/framework.md) |
| `neo/idlib` | id Software's "standard library": strings, arrays, math, geometry, hashing | [`modules/idlib.md`](modules/idlib.md) |
| `neo/cm` | Collision Model: collision geometry — model, loading, tracing, contacts | [`modules/cm.md`](modules/cm.md) |
| `neo/renderer` | Graphics: OpenGL, shaders, materials, textures, models, lights, shadows | [`modules/renderer.md`](modules/renderer.md) |
| `neo/sound` | Audio: mixing, WAV/OGG loading, effects, voice | [`modules/sound.md`](modules/sound.md) |
| `neo/sys` | Platform layer: window, OS input, timers, threads, OS networking, OS file system | [`modules/sys.md`](modules/sys.md) |
| `neo/ui` | The engine's built-in GUI: windows, buttons, sliders, key bindings, GUI scripts | [`modules/ui.md`](modules/ui.md) |
| `neo/TypeInfo` | C++ metadata (reflection) generator for save games and scripts | [`modules/TypeInfo.md`](modules/TypeInfo.md) |
| `neo/MayaImport` | Export plug-in that converts Maya models into Doom 3 formats | [`modules/MayaImport.md`](modules/MayaImport.md) |
| `neo/tools` | Editors and utilities: Radiant, Particle Editor, GUI Editor, map compilers, etc. | [`modules/tools.md`](modules/tools.md) |
| `neo/curl` | Third-party libcurl library (HTTP/FTP and so on) | [`modules/curl.md`](modules/curl.md) |
| `neo/openal` | Third-party OpenAL library (audio API) | [`modules/openal.md`](modules/openal.md) |

## Code comment conventions

- `[EN]` is the English explanation, `[RU]` is the same explanation in Russian.
- In function blocks: `@param name` explains each parameter; `@return` explains what the function returns.
- Variables and fields state what they store and, where it matters, in which units (world units, milliseconds, degrees).
- Comments never change code behaviour — they only explain it.
- How we annotate and verify that the code itself is untouched: [`../COMMENTING_GUIDE.md`](../COMMENTING_GUIDE.md).

## License

The Doom 3 source code is distributed under the GNU GPL v3 (or later) with additional terms from id Software. The full text is in [`../../COPYING.txt`](../../COPYING.txt). Game data (maps, textures, sounds) is not part of this repository.
