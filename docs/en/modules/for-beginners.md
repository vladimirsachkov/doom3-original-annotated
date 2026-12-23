# C++ and Doom 3 for absolute beginners

## 1. How to read C++ in a nutshell

- **Class (`class idPlayer`)** — a description of an object: what data it has (fields) and what it can do (methods/functions). For example, `idPlayer` is the player, `idAI` is a monster.
- **Object** — a concrete instance of a class created while the game is running.
- **Field (class variable)** — a characteristic of an object: `health`, `origin`, `viewAngles`.
- **Method** — an action of an object: `Think()`, `Damage()`, `Save()`.
- **Parameter** — a value that is passed into a function: `Damage( idEntity *inflictor, ... )`.
- **Pointer (`*`)** — the "address of an object in memory"; `NULL` means "nothing there". If a pointer is NULL, you must not access it (the game will crash).
- **Reference (`&`)** — a second name for an already existing variable; it is often used so that a function changes the value passed to it.
- **`const`** — a promise "not to change this". `const idVec3 &org` = "we pass the vector by reference, but must not change it inside the function".
- **`static`** — a function/variable belongs not to an object, but to the whole class/file.
- **`virtual`** — the method can be overridden in a descendant (a monster has its own `Think`, the player has its own).
- **`#include`** — insert the contents of another file.
- **`#define` / `#ifdef`** — macros and conditional compilation ("compile this code only for Windows").

In the Doom 3 code, the id Software style is used almost everywhere: the opening brace is on its own line or at the end of the condition line, indentation is made with tabs; class names start with `id` (`idVec3`, `idEntity`, `idAI`, `idGameLocal`).

## 2. The most essential `idlib` types

| Type | What it is in plain words | Example |
|---|---|---|
| `int`, `float`, `bool`, `char` | Ordinary C++ numbers/flags/characters | `int health;` |
| `idStr` | A string with handy functions | `idStr name; name.ToLower();` |
| `idList<T>` | A dynamic array (grows by itself) | `idList<idEntity*> ents; ents.Append( e );` |
| `idDict` | A "key → string" dictionary | `spawnArgs.GetString("model")` |
| `idVec3` | A point/vector (x, y, z) | `idVec3 origin; origin.z` |
| `idAngles` | Rotation angles (pitch, yaw, roll) | `viewAngles.yaw` |
| `idMat3` | A 3×3 matrix (three axes) | `viewAxis[0]` — "forward" |
| `idBounds` | A box: `[0]` is the minimum, `[1]` is the maximum | `bounds[1].z` — the height |
| `idEntityPtr<T>` | A "safe pointer" to an entity (it becomes NULL by itself if the entity has been deleted) | `possessed.GetEntity()` |
| `idStr::Icmp(a, b)` | Case-insensitive string comparison | `Icmp(def, "monster_imp") == 0` |

## 3. Doom 3 terms that sound scary

- **Entity** — any object on the map: the player, a monster, a weapon, a door, a light, a trigger. The base class is `idEntity` (`neo/game/Entity.cpp`).
- **Spawn** — creating an entity in the world. The parameters come from the map and from `.def` files (`spawnArgs`).
- **`Think()`** — "to think": the engine calls this method so that an object updates its state (usually every frame or on a timer).
- **`RunPhysics()`** — ask the physics system to move an object while taking collisions into account.
- **AAS** — a navigation mesh for the AI: monsters use it to understand where they can walk.
- **AF (Articulated Figure)** — a "skeletal" physical model for ragdoll bodies.
- **Declaration (decl)** — a description of a resource from the game files: a material, a model, a sound, an `entityDef`. Managed by `idDeclManager`.
- **Cvar** — an engine setting (`g_gravity`, `r_mode`, `sensitivity`). Managed by `idCVarSystem`.
- **Usercmd** — the player's command for one tick: where they are going, where they are looking, whether they pressed attack/jump.
- **GUI vs `neo/ui`** — `.gui` files describe specific menus; `neo/ui` is the code that displays those menus.
- **`pk4`** — a ZIP archive with game data (maps, textures, sounds, scripts). It is not in the source code; it is in the purchased game.

## 4. How to read comments in this repository

In the source files, every explanation is written twice — in English (`[EN]`) and in Russian (`[RU]`). Here is the English part of a typical function comment:

```cpp
/*
====================
idForce_Drag::Evaluate

[EN] Advances the drag force for one time step.

@param timeStep
  [EN] elapsed time in milliseconds
@param endTimeMSec
  [EN] current game time in milliseconds
====================
*/
```

- `[EN]` / `[RU]` — the same thought in two languages.
- `@param name` — a description of a parameter; `@return` — what the function returns.
- Next to variables we write what they store (and in which units: units, milliseconds, degrees).

## 5. Useful reading habits

1. Do not try to read a whole file at once the first time — start with the `.h` (the composition of the class is there), then look for the method you need in the `.cpp`.
2. If you see `idSomething *x = ...`, look for where `x` is created and where it is deleted.
3. If it is unclear who calls a function, search for its name across all of `neo/` (in VS Code / GitHub, search the repository).
4. Read the module documentation in `docs/en/modules/` before the code — it explains why the module is needed.
