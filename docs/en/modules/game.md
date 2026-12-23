# The `neo/game` module — the rules of the game

## What this is in plain words

`neo/game` is the "brain" of the game itself. The engine knows how to draw, play sound and compute physics, but the **rules** — how much health an imp has, how a door opens, what the shotgun does, how a monster finds its way — live here.

After building, this module turns into `gamex86.dll`, which the engine (`DOOM3.exe`) loads when a map starts.

## What it consists of

| Folder/file | What it does in plain words |
|---|---|
| `Game_local.cpp/.h` | The game's control center (`idGameLocal`): create the world, load the map, update entities every frame, handle console commands, spawn/remove. |
| `Player.cpp/.h` | The player: movement, first-person view, the weapon in hand, health, armor, HUD, PDA, camera, saving state. |
| `Entity.cpp/.h` | The base class of all objects in the world (`idEntity`): position, model, physics, `Think`, events, spawning from map parameters. |
| `Actor.cpp/.h` | A "living" creature (`idActor`): health, animations, joints, hits, death. Its descendants are the player and monsters. |
| `Weapon.cpp`, `Projectile.cpp` | Player/monster weapons and flying projectiles (fireballs, hitscan bullets, rockets). |
| `WorldSpawn.cpp` | `worldspawn` — the invisible object that describes the map itself and its global parameters. |
| `Trigger.cpp`, `Door.cpp`, `Camera.cpp`, `Light.cpp`, etc. | World objects: triggers, doors, cutscene cameras, light sources, elevators, moving platforms. |
| `ai/` | Monster artificial intelligence: `AI.cpp/.h` (the base `idAI`), `AI_events.cpp`, `AI_pathing.cpp`, `AAS*.cpp` (path finding over the navigation mesh). |
| `anim/` | Animations: MD5 skeletal models, frame-by-frame animations, blending, import, test preview. |
| `physics/` | Object physics: `Physics.cpp` (the base), `Physics_Actor`, `Physics_Monster`, `Physics_Player`, `Physics_Static`, `Physics_AF` (ragdoll), forces (`Force*.cpp`), `Clip.cpp` (a wrapper around `cm`). |
| `gamesys/` | System stuff: classes and events (`Class.cpp`, `Event.cpp`), saving/loading (`SaveGame.cpp`), console commands (`SysCmds.cpp`), `TypeInfo.cpp` (the type table). |
| `script/` | The built-in scripting language (like a simplified C): compiler, interpreter, execution threads. Monster and map behaviour is written in it. |
| `gamesys/TypeInfo.cpp`, `gamesys/NoGameTypeInfo.h` | Generated metadata tables for save games (see the `TypeInfo` module). |

## How it works: an example

1. A `.map` map is loaded (already compiled into `.proc`/`.cm`/`.aas`).
2. `idGameLocal` reads the entities and calls `Spawn()` for each one.
3. The player appears from `info_player_start` (`Player.cpp`).
4. Every frame `idGameLocal::RunFrame()` calls `Think()` on those whose turn it is to think.
5. A monster (`idAI::Think`) decides: walk, shoot, attack, play an animation.
6. Collisions are computed by `physics/Clip.cpp`, which calls the `cm` module.
7. If a monster hits the player, `Damage()` is called in `Actor.cpp`/`Player.cpp`.
8. When saving, `SaveGame.cpp` walks through all objects and writes their fields using the `TypeInfo` tables.

## Where to start reading

1. `Game_local.h` — the general list of what exists in the game.
2. `Entity.h` → `Entity.cpp` — understand what an entity is.
3. `Player.h` → `Player.cpp` — understand the player (the file is large, read it function by function).
4. `ai/AI.h` → `ai/AI.cpp` — understand monsters.
5. `physics/Force.h` and `physics/Force*.cpp` — already commented in detail in Russian and English; a good example of the style.

## Where bilingual comments already exist

- `neo/game/physics/Force.h`
- `neo/game/physics/Force.cpp`
- `neo/game/physics/Force_Constant.h` / `.cpp`
- `neo/game/physics/Force_Drag.h` / `.cpp`
- `neo/game/physics/Force_Spring.h` / `.cpp`
- `neo/game/physics/Force_Field.h` / `.cpp`
- `neo/game/physics/Physics.cpp`
- `neo/game/physics/Physics.h`, `Physics_Base.h/.cpp` — the base `idPhysics` interface and `idPhysics_Base`: gravity, contacts, clip mask/contents, saving and restoring state, debug velocity drawing (batch 4)
- `neo/game/physics/Physics_Actor.h/.cpp` — actor physics: clip model, ground/floor, sliding movement, stair stepping, friction and slope checks (batch 4)
- `neo/game/physics/Physics_Monster.h/.cpp` — monster physics: `MM_*` states, walking and falling, floor and too-steep-slope checks (batch 4)
- `neo/game/physics/Physics_Static.h/.cpp`, `Physics_StaticMulti.h/.cpp` — static clip models (single and multiple): contents/mask, contacts, save/restore (batch 4)
- `neo/game/physics/Push.h` — the `idPush` interface: `PUSHFL_*` flags, pushing entities while moving, saving and restoring their positions (batch 4)
- `neo/game/physics/Physics_Parametric.h/.cpp` — parametric physics: extrapolation, interpolation and spline for origin/angles, master attachment, pushing, snapshots (batch 5)
- `neo/game/physics/Physics_RigidBody.h/.cpp` — rigid body: mass, inertia tensor, forces and impulses, contacts, ODE-like simulation, saving and snapshots (batch 5)
- `neo/game/physics/Clip.h/.cpp` — wrapper around `cm`: `idClip`/`idClipModel`, tracing, contacts, contents/masks, trace- and render-model cache (batch 5)
- `neo/game/physics/Push.cpp` — `idPush` implementation: classic pushing and the experimental `NEW_PUSH` branch (batch 5)
- `neo/game/physics/Physics_Player.h/.cpp` — player physics: `PM_*` modes, sliding, stairs, ducking, jumps, water, ladders, noclip (batch 5)
- `neo/game/physics/Physics_AF.h/.cpp` — articulated figure (AF/ragdoll) physics: `idPhysics_AF`, `idAFBody` bodies, joint constraints, `idAFTree`, LCP solver, friction, rest, saving and snapshots (batch 6)
- `neo/game/WorldSpawn.h`, `neo/game/WorldSpawn.cpp` — the "world" entity: map gravity, `no_stamina`, starting the map script and `call*` functions (batch 2)
- `neo/game/Camera.h/.cpp`, `PlayerView.h/.cpp`, `EndLevel.h/.cpp`, `PlayerIcon.h/.cpp` — cameras and their animation, the player view and its shake, level end, player icons on screen (batch 8)
- `neo/game/Light.h/.cpp`, `Pvs.h/.cpp`, `Fx.h/.cpp`, `SmokeParticles.h/.cpp`, `SecurityCamera.h/.cpp`, `Sound.h/.cpp` — lights (brightness levels, breaking, networking), PVS area visibility, effects and smoke, security cameras, sound emitters (batch 8)
- `neo/game/Game.h`, `GameEdit.h`, `Moveable.h`, `Item.h`, `Mover.h`, `Trigger.h`, `Target.h` — the main game object, the editor interface, moveables and exploding barrels, items, elevators/platforms/rotators, triggers and targets (batch 8)
- `neo/game/gamesys/SysCvar.h/.cpp`, `SaveGame.h`, `Class.h`, `TypeInfo.h/.cpp`, `Event.h`, `DebugGraph.h/.cpp`, `NoGameTypeInfo.h`, `SysCmds.h` — all game cvars, save serialization, the class system and type reflection, events, the debug graph, console commands (batch 8)
- `neo/game/IK.h/.cpp` — inverse kinematics: two-bone solver, walking with feet fitted to the floor, reaching a target with an arm (batch 9)
- `neo/game/AF.h/.cpp` — the `idAF` articulated figure controller: loading `.af`, linking bodies to the skeleton, starting/stopping the ragdoll, save/restore, binding to other entities (batch 9)

The rest of the module's files (`Game_local`, `Player`, `Entity`, `Actor`, `AI`, weapons, `anim`, `script` and part of `gamesys`) are planned for the following batches.
