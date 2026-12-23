# The big picture: how Doom 3 is put together

## 1. What is in the project root

- `neo/` — all the source code of the engine and the game.
- `base/` — placeholders for game data (almost empty in the original repository; the real `.pk4` files live in the purchased game).
- `COPYING.txt` — the GPL license.
- `README.txt`, `FORK.txt` — the original notes from id Software.

Inside `neo/` there are three big groups:

1. **Game (the rules of the world):** `neo/game` and `neo/d3xp` (the add-on).
2. **Engine (how everything works):** `neo/framework`, `neo/idlib`, `neo/cm`, `neo/renderer`, `neo/sound`, `neo/sys`, `neo/ui`.
3. **Tools and third-party code:** `neo/tools`, `neo/TypeInfo`, `neo/MayaImport`, `neo/curl`, `neo/openal`.

## 2. How it works in plain words

Imagine that Doom 3 is a theater:

- **`sys`** — the stage and the backstage: creates the window, reads the keyboard/mouse, provides timers, threads and access to OS files.
- **`framework`** — the theater director: starts the engine, loads configs, processes commands and the console, manages the session (menus, map loading), and keeps game declarations (materials, models, sounds).
- **`idlib`** — the toolbox: strings, lists, dictionaries, math, geometry, hashes. Almost every file in the project uses `idlib`.
- **`cm`** — the ruler and collision scanner: answers the questions "will the object hit a wall?", "where did the touch happen?", "does the box fit through the opening?".
- **`renderer`** — the painter and lighting artist: draws the frame via OpenGL, loads textures and models, applies materials and shaders.
- **`sound`** — the sound engineer: mixes sounds, music and voice.
- **`ui`** — the menu props: buttons, lists, sliders, input fields, key bindings.
- **`game`** — the actors and the script: the player, monsters, weapons, doors, triggers, physics, scripts, save games.
- **`d3xp`** — a separate sequel production (Resurrection of Evil) with its own DLL.
- **`TypeInfo`** — the passport office: generates C++ type tables so that the game can save objects and call script methods.
- **`tools`** — the scenery workshop: map/particle/GUI editors and compilers.

## 3. The path of one frame (simplified)

1. `sys/win32/win_main.cpp` → `main()` → `WinMain`.
2. `framework/Common.cpp` (`idCommonLocal`) initializes the subsystems and reads the configs.
3. `framework/EventLoop.cpp` runs the loop: processing OS events → `Frame()`.
4. Inside the frame, `framework/Session.cpp` decides what is active: the menu or the map.
5. If a map is running, `game/Game_local.cpp` (`idGameLocal::RunFrame`) updates the entities: the player (`Player.cpp`), monsters (`ai/AI.cpp`), doors/triggers, physics (`physics/`), scripts (`script/`).
6. `renderer` builds and draws the frame, `sound` updates the sound, `ui` draws the HUD/menus.

## 4. What an "entity" is

Almost everything in the world of Doom 3 is an entity (`idEntity`, file `neo/game/Entity.cpp`): the player, a monster, a weapon, a door, a trigger, a light, a camera. An entity has:

- a name (`name`) and a class (`classname`, for example `monster_demon_imp`);
- a set of parameters from the map (`spawnArgs`);
- a physical body (`idPhysics*`: box/capsule, velocity, gravity);
- a model/render entity for drawing;
- a `Think()` method, which is called every frame or on a timer.

Game entities are described in `.def` and `.script` files inside the game `.pk4` archives, not in C++.

## 5. Where the "brains" of the game live

- **Player:** `neo/game/Player.cpp`, `neo/game/Player.h`.
- **Monsters and their AI:** `neo/game/ai/AI.cpp`, `neo/game/ai/AI_*.cpp`, `AAS*.cpp`.
- **Weapons and projectiles:** `neo/game/Weapon.cpp`, `Projectile.cpp`.
- **The world and entities:** `neo/game/Game_local.cpp`, `Entity.cpp`, `WorldSpawn.cpp`.
- **Triggers, doors, cameras:** `Trigger.cpp`, `Door.cpp`, `Camera.cpp`.
- **Physics:** `neo/game/physics/`.
- **Saving/loading:** `neo/game/gamesys/SaveGame.cpp`.
- **The scripting language:** `neo/game/script/`.

## 6. Where to start reading

If you are a complete beginner:

0. `docs/en/modules/for-beginners.md` — if C++ is new to you: what a class, a pointer, `idVec3`, `Think` and other scary words are.
0.5. `docs/tutorials/en/README.md` — if you want to start changing the game right away: five step-by-step modding lessons (data and `.pk4`, `entityDef`, scripts, cvars and commands, your first C++ change).
1. `docs/en/modules/idlib.md` — what ready-made tools already exist (so you don't write your own).
2. `docs/en/modules/framework.md` — how the engine starts up and runs a frame.
3. `docs/en/modules/game.md` — how the game itself is put together.
4. `docs/en/modules/cm.md` — how object collision works.
5. Then — whichever module your task needs.

## 7. Important note about building

The original 2011 id Software repository contains old `.vcproj/.vcxproj` files for Visual Studio 2010 and an `SConstruct` for building. On modern compilers it may need fixes. In this repository **the code has not been changed** — only comments and documentation are being added, so the behavior of the game remains the original one.
