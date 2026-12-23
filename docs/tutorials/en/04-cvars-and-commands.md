# Tutorial 4. CVars and console commands

**Goal:** learn to use the Doom 3 console, understand cvars and their flags, and add your own cvars and commands to the game (`neo/game`).
**What you need:** [tutorials 1](01-game-data-and-mods.md)–[3](03-map-scripts.md); for the second half you also need to build `neo/game` (see [tutorial 5](05-first-cpp-mod.md)).

## 1. The console and two kinds of "commands"

Doom 3 has **console commands** (actions: `map`, `god`, `spawn`, `reloadDecls`) and **cvars** (settings: `g_gravity`, `g_skill`, `sensitivity`). Both are typed into the same console (`~`), but they work differently:

- A command is a registered C++ function (`cmdFunction_t`). Commands live in one linked list (`commandDef_t` in `neo/framework/CmdSystem.cpp`).
- A cvar is a named value with flags. If the first token does not match any command, the command system passes it to `cvarSystem->Command( args )` (`CmdSystem.cpp`, `ExecuteTokenizedString`), and cvars handle it themselves.

Ways to use a cvar from the console (from the `neo/framework/CVarSystem.h` header):

```
g_gravity          // print the current value
g_gravity 800      // set the value if the cvar exists
set g_gravity 800  // same, but creates the cvar if it does not exist yet
```

Cvar and command names **must not collide** — the console would become ambiguous (stated directly in `CVarSystem.h`).

## 2. Built-in engine console commands

`idCmdSystemLocal::Init()` (`neo/framework/CmdSystem.cpp`) registers the basic commands:

| Command | Effect |
|---|---|
| `listCmds` | list all commands (`listSystemCmds`, `listRendererCmds`, `listSoundCmds`, `listGameCmds`, `listToolCmds` filter by category) |
| `exec <file>` | run a config file; `.cfg` is appended when no extension is given |
| `vstr <cvar>` | insert the current value of a cvar as command text |
| `echo <text>` | print text |
| `parse <string>` | show how the engine tokenizes a string |
| `wait [frames]` | delay the rest of the buffered commands by the given number of frames |

Remember command flags (`cmdFlags_t` in `neo/framework/CmdSystem.h`): `CMD_FL_CHEAT`, `CMD_FL_SYSTEM`, `CMD_FL_RENDERER`, `CMD_FL_SOUND`, `CMD_FL_GAME`, `CMD_FL_TOOL`. In `ExecuteTokenizedString`, a command with `CMD_FL_CHEAT` or `CMD_FL_TOOL` is refused in multiplayer unless `net_allowCheats` is on.

## 3. Useful game commands for modders

Registered in `idGameLocal::InitConsoleCommands()` (`neo/game/gamesys/SysCmds.cpp`):

| Command | Purpose |
|---|---|
| `listEntities` / `listActiveEntities` | list all / active entities (number, entityDef, class, name) |
| `listSpawnArgs <name>` | all spawnargs of an entity |
| `listMonsters` | list monsters |
| `listClasses`, `listTypeInfo`, `game_memory` | game classes and type tables |
| `spawn <classname> [key value ...]` | spawn an entity in front of the player |
| `remove <name>`, `damage <name> <amount>`, `teleport <name>`, `trigger <name>` | entity management |
| `give <something>`, `god`, `notarget`, `noclip`, `kill` | classic cheats |
| `where`, `getviewpos`, `setviewpos x y z [pitch yaw roll]` | camera position and angles |
| `reloadDecls`, `reloadScript`, `reloadanims` | reload declarations / scripts / animations |
| `listEntityDefs`, `printEntityDef <name>` | list and print `entityDef`s (registered in `DeclManager.cpp`) |
| `testModel`, `testFx`, `testLight`, `testAnim` | test models, effects, lights, animations |

Most "game" commands carry `CMD_FL_GAME`; many also carry `CMD_FL_CHEAT` (see `CheatsOk()` in `Game_local.cpp`: multiplayer requires `net_allowCheats`; in single player you just need to be alive or have `developer 1`).

## 4. Cvar flags

Defined in `cvarFlags_t` (`neo/framework/CVarSystem.h`):

| Flag | Meaning |
|---|---|
| `CVAR_BOOL` / `CVAR_INTEGER` / `CVAR_FLOAT` | value type; without them the cvar is a string |
| `CVAR_SYSTEM` / `CVAR_RENDERER` / `CVAR_SOUND` / `CVAR_GUI` / `CVAR_GAME` / `CVAR_TOOL` | owning subsystem (used by lists and filters) |
| `CVAR_USERINFO` | belongs to the local player, sent to servers, shown in menus (`ui_name`, `ui_skin`) |
| `CVAR_SERVERINFO` | server value, sent to clients, shown in menus (`si_*`, `fs_game`) |
| `CVAR_NETWORKSYNC` | server synchronises the value to clients |
| `CVAR_STATIC` | declared in C++, not created by the user (set automatically in `idCVar::Init`) |
| `CVAR_CHEAT` / `CVAR_NOCHEAT` | explicit cheat / not-a-cheat marker |
| `CVAR_INIT` | can only be set on the command line at startup |
| `CVAR_ROM` | read-only for the user (the engine may still change it) |
| `CVAR_ARCHIVE` | saved to the player's config (`DoomConfig.cfg`) |
| `CVAR_MODIFIED` | the value changed since registration |

Rule from `CVarSystem.h`: a cvar is treated as a cheat **unless** it has at least one of `CVAR_NOCHEAT`, `CVAR_INIT`, `CVAR_ROM`, `CVAR_ARCHIVE`, `CVAR_USERINFO`, `CVAR_SERVERINFO`, `CVAR_NETWORKSYNC`.

Real game cvars (`neo/game/gamesys/SysCvar.cpp`):

| Cvar | Default | Flags | Meaning |
|---|---|---|---|
| `g_gravity` | `1066` (`DEFAULT_GRAVITY_STRING`) | `CVAR_GAME \| CVAR_FLOAT` | gravity (overridden by the worldspawn `gravity` key) |
| `g_skill` | `1` | `CVAR_GAME \| CVAR_INTEGER` | difficulty |
| `g_monsters` | `1` | `CVAR_GAME \| CVAR_BOOL` | whether monsters are enabled |
| `g_damageScale` | `1` | `CVAR_GAME \| CVAR_FLOAT \| CVAR_ARCHIVE` | damage scale applied to the player |
| `g_armorProtection` | `0.3` | `CVAR_GAME \| CVAR_FLOAT \| CVAR_ARCHIVE` | fraction of damage absorbed by armor |
| `g_knockback` | `1000` | `CVAR_GAME \| CVAR_INTEGER` | knockback strength |
| `g_muzzleFlash` | `1` | `CVAR_GAME \| CVAR_ARCHIVE \| CVAR_BOOL` | muzzle flashes |
| `g_nightmare` | `0` | `CVAR_GAME \| CVAR_ARCHIVE \| CVAR_BOOL` | whether Nightmare is allowed |

## 5. Adding your own cvar to the game

Example (**not applied** in this repository — this is your task in a code mod).

**Step 1.** In `neo/game/gamesys/SysCvar.cpp`, add a declaration next to the other `g_*` cvars:

```cpp
// [RU] Мой модификатор: множитель урона по монстрам (1.0 = как в оригинале).
// [EN] My tweak: damage multiplier against monsters (1.0 = original behavior).
idCVar g_myModMonsterDamage(
    "g_myModMonsterDamage", "1.0",
    CVAR_GAME | CVAR_FLOAT | CVAR_ARCHIVE,
    "my mod: damage multiplier against monsters", 0.1f, 10.0f );
```

**Step 2.** In `neo/game/gamesys/SysCvar.h`, add an extern declaration so other game files can see it:

```cpp
extern idCVar	g_myModMonsterDamage;
```

**Step 3.** Use it in code:

```cpp
float scale;
scale = g_myModMonsterDamage.GetFloat();
```

Why no manual registration is needed: the global `idCVar` object is constructed before `main`, its constructor calls `idCVar::Init()`, and the object is pushed onto the `idCVar::staticVars` chain (`CVarSystem.h`). The game DLL defines its own copy of that chain (`idCVar * idCVar::staticVars = NULL;` in `Game_local.cpp`) and calls `idCVar::RegisterStaticVars()` during game init (`idGameLocal::Init()`), registering every static cvar with `cvarSystem`.

Things to remember:

- **Names and strings are literals.** The `idCVar` constructor stores only pointers, so `name`, `value`, `description` must be string literals or live forever (do not pass `va()` output).
- **The name must not collide** with a console command name.
- **Numeric bounds** (`0.1f`, `10.0f`) are enforced when values are parsed (`idInternalCVar::UpdateValue`), so the console cannot leave the range.
- **`CVAR_ARCHIVE`** means the value is saved to the player's config and survives restarts. Omit the flag if the value should reset to default on every launch.

## 6. Adding your own console command

A command is a function with signature `void MyCommand_f( const idCmdArgs &args )`, registered through `cmdSystem->AddCommand(...)`.

Example for the game DLL:

```cpp
// [RU] /my_hello [текст...] — печатает приветствие и все переданные слова.
// [EN] /my_hello [text...] — prints a greeting and every passed word.
static void Cmd_MyHello_f( const idCmdArgs &args ) {
    int i;

    gameLocal.Printf( "my_hello: argc = %d\n", args.Argc() );   // [RU] всего аргументов, включая имя команды
    for ( i = 1; i < args.Argc(); i++ ) {
        gameLocal.Printf( "  arg %d: '%s'\n", i, args.Argv( i ) );
    }
}
```

Registration goes into `idGameLocal::InitConsoleCommands()` (`neo/game/gamesys/SysCmds.cpp`), next to the other `cmdSystem->AddCommand` calls:

```cpp
cmdSystem->AddCommand( "my_hello", Cmd_MyHello_f, CMD_FL_GAME, "prints a greeting and its arguments" );
```

Details:

- `args.Argv( 0 )` is the command name, `args.Argv( 1 )` the first argument; `Argv()` never returns `NULL` (it returns `""` for a missing argument), and `args.Argc()` is the token count.
- `args.Args( 1, -1 )` returns everything from the first argument as one string.
- For **engine** commands (available without loading `gamex86.dll`, e.g. in the main menu), call `AddCommand` in `idCmdSystemLocal::Init()` (`CmdSystem.cpp`) or `idSessionLocal::Init()` (`Session.cpp`). Such commands require rebuilding the engine (`DOOM3.exe`), not just the game DLL.
- Mark a command with `CMD_FL_CHEAT` if it must be blocked in multiplayer unless cheats are allowed.
- For tab completion pass the last `AddCommand` parameter `argCompletion`, for example `idCmdSystem::ArgCompletion_MapName`.

## 7. Testing in game

1. Build the game, load a map (`map game/d3dm1`).
2. Open the console and check:
   ```
   listCmds                 // is my_hello there?
   my_hello hello world     // prints argc = 3 and the two arguments
   g_myModMonsterDamage     // prints 1.0 (or whatever is in your config)
   g_myModMonsterDamage 2   // set the value
   ```
3. Command not found? Make sure it is registered in `idGameLocal::InitConsoleCommands()` (not in a function nobody calls), and that the rebuilt DLL is in the place the game loads it from.
4. Cvar "unknown"? Check the spelling and that the object is declared globally (not inside a function).

## 8. Check yourself

1. How does a cvar differ from a console command? *(A cvar is a value with flags; a command is a handler function.)*
2. Where are the game's static cvars registered? *(`idCVar::RegisterStaticVars()` in `idGameLocal::Init()`.)*
3. Which flag makes a cvar value persist in the config? *(`CVAR_ARCHIVE`.)*
4. Where are game commands registered? *(`idGameLocal::InitConsoleCommands()` in `SysCmds.cpp`.)*

Next: [Tutorial 5. Your first C++ gameplay change](05-first-cpp-mod.md).
