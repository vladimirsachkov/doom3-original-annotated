# Tutorial 5. Your first C++ gameplay change

**Goal:** walk the whole path "find a place in code → add a cvar → change behavior → build → test" on a small example.
**What you need:** [tutorial 4](04-cvars-and-commands.md) and a build environment for the original Doom 3 tree (the repo ships `neo/doom.sln`, `neo/game.vcxproj`, `SConstruct`).

> **Honest note about building.** The original id Software 2011 tree targets Visual Studio 2010 and an old SCons. A modern compiler will most likely need fixes that are intentionally not included here — this repository only adds comments and docs. The steps below show **what to change in code**; verify the build itself in your environment.

## 1. Where gameplay logic lives

- `neo/game` builds into a dynamic library (on Windows x86 it is `gamex86.dll`; the name is `"game" + CPUSTRING` in `neo/sys/sys_local.cpp`, `idSysLocal::DLL_GetFileName`). The `DOOM3.exe` engine loads it at startup (`idCommonLocal::LoadGameDLL()` in `neo/framework/Common.cpp`).
- `idCommonLocal::LoadGameDLL()` finds the DLL through `idFileSystemLocal::FindDLL()` (`neo/framework/FileSystem.cpp`): first **next to the exe**, then inside `.pk4` archives, then in the game directories. During development, drop the fresh DLL next to `DOOM3.exe` or into the mod folder.
- All gameplay logic — entity classes (`idEntity`, `idPlayer`, `idAI`, ...), physics, scripts, save games — lives in `neo/game`. The `neo/d3xp` add-on is a separate DLL with a similar layout.

## 2. Example: a cvar that prints a message when a map starts

We will add the cvar `g_myModEnabled` and print map information to the console when the map loads. The hook is the already annotated `idWorldspawn::Spawn()` (`neo/game/WorldSpawn.cpp`) — it runs exactly once per map load.

### Step 1. Declare the cvar

In `neo/game/gamesys/SysCvar.cpp`, add it next to the other `g_*` cvars (for example, after `g_cinematicMaxSkipTime` or at the end of the "change anytime vars" block):

```cpp
// [RU] Включает отладочные сообщения моего мода при старте карты.
// [EN] Enables my mod's debug messages when a map starts.
idCVar g_myModEnabled(
    "g_myModEnabled", "0",
    CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
    "my mod: print map info on worldspawn" );
```

In `neo/game/gamesys/SysCvar.h`, add an `extern` so `WorldSpawn.cpp` can see it (that file includes `Game_local.h`, which includes `SysCvar.h`):

```cpp
extern idCVar	g_myModEnabled;
```

### Step 2. Use the cvar in `idWorldspawn::Spawn()`

Open `neo/game/WorldSpawn.cpp` and find `void idWorldspawn::Spawn( void )`. Right after the line

```cpp
	gameLocal.world = this;
```

add:

```cpp
	// [RU] Отладочный вывод мода: включён ли он и какая гравитация у карты.
	// [EN] Mod debug output: whether it is on and what gravity the map uses.
	if ( g_myModEnabled.GetBool() ) {
		gameLocal.Printf( "my mod active: map gravity = %.1f\n", g_gravity.GetFloat() );
	}
```

Why it works:

- `g_gravity` and `g_myModEnabled` are global `idCVar` objects; their constructors run before `main` and link them into the `idCVar::staticVars` chain (see `CVarSystem.h` and [tutorial 4](04-cvars-and-commands.md)).
- `idGameLocal::Init()` calls `idCVar::RegisterStaticVars()`, after which `.GetBool()` / `.GetFloat()` read current values.
- `gameLocal.Printf()` writes to the console and log just like other game messages.

### Step 3. Build and deploy the DLL

1. Build `neo/game.vcxproj` (part of `neo/doom.sln`) or the `game` target via SCons.
2. Put the resulting `gamex86.dll` where the engine can load it: next to `DOOM3.exe` (handy for development) or into the mod folder (the engine searches game directories).
3. Launch the game with the mod (`+set fs_game myfirstmod`), load a map.
4. In the console:
   ```
   g_myModEnabled          // 0 by default
   g_myModEnabled 1
   map game/d3dm1          // reload the map
   ```
   The console should now show `my mod active: map gravity = 1066.0` (or another value if the map's `worldspawn` sets `gravity`).

## 3. Applying a cvar to real behavior

The easiest way to find a good spot is to search for a similar existing cvar. Verified examples in the source:

- `neo/game/Player.cpp` — in the player damage code: `float scale = g_damageScale.GetFloat();`.
- `neo/game/Weapon.cpp`, `idWeapon::MuzzleFlashLight()` — muzzle flash check: `if ( !lightOn && ( !g_muzzleFlash.GetBool() || !muzzleFlash.lightRadius[0] ) )`.
- `neo/game/ai/AI.cpp` — check `if ( !g_muzzleFlash.GetBool() )`.
- `neo/game/Game_local.cpp` — `InhibitEntitySpawn()` checks `g_skill.GetInteger()` and keys `not_easy` / `not_medium` / `not_hard` / `not_multiplayer`.

For example, to scale damage against monsters, find where the final damage is computed in `Player.cpp` (the same place that uses `g_damageScale`) and multiply the damage by `g_myModMonsterDamage.GetFloat()` from [tutorial 4](04-cvars-and-commands.md). Simple rule: **first find an existing cvar check or a `spawnArgs` parameter, then add your minimal change next to it**.

## 4. Save games and type tables

- **Adding a cvar or console command** does not change the save format: saves store class fields, not global variables.
- **If you add a new field to an entity class** (say `int myModCounter;` in `idEntity` or `idPlayer`), that field must be present in the `TypeInfo` tables that `SaveGame.cpp` uses to save and restore objects. The utility in `neo/TypeInfo` generates `neo/game/gamesys/TypeInfo.cpp` (see `docs/modules/TypeInfo.md`). Without regenerating the tables, saving/loading the new field will not work, and old saves may become incompatible.
- **A new entity class** is declared with `CLASS_DECLARATION` / `CLASS_PROTOTYPE`, like `idWorldspawn` in `WorldSpawn.cpp`. After that its name can be used as `spawnclass` (see [tutorial 2](02-entitydefs.md)).

## 5. How to read unfamiliar Doom 3 code

1. Start with the `.h`: it shows the class layout and method list. Then open the needed method in the `.cpp`.
2. Search by keywords: cvar name, a `spawnArgs` string (`"health"`, `"model"`), a class name. Searching all of `neo/` quickly shows where it is used.
3. Use the already annotated files as examples:
   - `neo/game/WorldSpawn.h` / `.cpp` — a simple "world" entity;
   - `neo/framework/CVarSystem.h` / `.cpp` — how cvars work;
   - `neo/framework/DeclEntityDef.h` / `.cpp` — how `.def` files are parsed;
   - `neo/framework/EventLoop.h` / `.cpp` — the event loop;
   - `neo/framework/Session.h` — the session and map transitions;
   - `neo/game/physics/Force_Field.h` / `.cpp` — an example physics force.
4. Before changing behavior in code, check whether an entityDef key or a script can do the same: data mods are simpler and more compatible.

## 6. Checklist before sharing your mod

- [ ] C++ changes are minimal and do not touch unrelated code.
- [ ] Every new cvar has a clear name, description and sensible range.
- [ ] `git diff` (if you keep the mod in git) or a diff against the original shows only the intended changes.
- [ ] The mod was tested on a clean game: map load, save/load (if you added fields), exit to menu.
- [ ] If the mod ships a DLL, it is built for the same platform/architecture as the game (Windows x86 in the original).
- [ ] The mod `README` says which files go where and which cvars/commands were added.

## 7. Check yourself

1. Where does the engine look for `gamex86.dll` first? *(Next to the `DOOM3.exe` executable.)*
2. Do you need to register manually a cvar declared globally in `SysCvar.cpp`? *(No: its constructor adds it to `staticVars`, and `RegisterStaticVars()` is called in `idGameLocal::Init()`.)*
3. Why does a new class field need `TypeInfo` attention? *(Because `SaveGame.cpp` saves and loads class fields using the `TypeInfo` tables.)*

Back to the index: [`docs/tutorials/README.md`](../README.md).
