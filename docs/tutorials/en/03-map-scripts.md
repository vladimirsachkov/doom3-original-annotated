# Tutorial 3. Map scripts: `main`, `call*` and the `sys` object

**Goal:** understand when and how Doom 3 runs map scripts, learn the minimal Doom 3 Script syntax, and call your own functions from `worldspawn`.
**What you need:** [tutorials 1](01-game-data-and-mods.md) and [2](02-entitydefs.md).

## 1. Two levels of scripts

Doom 3 has one scripting language and one "script program" (`idProgram`) living in the game DLL. It is fed by:

1. **Shared game scripts** — `script/doom_main.script` (constant `SCRIPT_DEFAULT` in `neo/game/Game.h`). It is compiled once during game init: `program.Startup( SCRIPT_DEFAULT )` in `idGameLocal::Init()`. After a map loads, its `doom_main` function is started (`SCRIPT_DEFAULTFUNC`, see `idGameLocal::InitScriptForMap()`).
2. **Per-map scripts.** `idWorldspawn::Spawn()` (`neo/game/WorldSpawn.cpp`) takes the map name (`maps/game/d3dm1`), changes the extension to `.script`, and if `maps/game/d3dm1.script` exists, compiles it. It then starts the `main` function (if present) and every function named by `worldspawn` `call*` keys.

A useful detail: the script compiler **automatically prepends** `#include "script/doom_defs.script"` to every file it compiles (`neo/game/script/Script_Compiler.cpp`). Constants and enums from that file (sound channels, flags, `SIG_*`, etc.) are therefore available in any script without a manual `#include`.

## 2. A minimal map script

Put a `.script` file next to the map with the same base name, e.g. map `maps/myfirstmod/test.map` → script `maps/myfirstmod/test.script`:

```c
// My first map: greeting and a demo of sys functions
void main() {
    sys.println( "myfirstmod: map script started" );
    thread welcome();
}

// This function runs in its own thread and can "sleep"
void welcome() {
    sys.wait( 2.0 );                     // 2 seconds
    sys.println( "2 seconds passed" );
    sys.setcvar( "g_skill", "1" );       // set a cvar as text
    string s;
    s = sys.getcvar( "g_skill" );        // read it back (also as text)
    sys.println( "g_skill = " + s );
    float r;
    r = sys.random( 10.0 );              // random number from 0 to 10
    sys.println( "random = " + r );
}
```

Why this works:

- `main` is started by `idWorldspawn` in a new thread (`idThread`), so `sys.wait` is allowed there too.
- `thread welcome();` starts the function **asynchronously** in a separate thread (`Script_Compiler.cpp`, the `thread` prefix). Without `thread`, `welcome()` would run immediately and `sys.wait` would delay `main`.
- `sys.println` prints a line to the game console with a newline.
- All numbers in the language are `float` (fractional). Use `int(x)` for integer conversion.

## 3. Doom 3 Script in a nutshell

The compiler (`neo/game/script/Script_Compiler.cpp`, `idCompiler::CheckType`) knows these types: `float`, `vector`, `entity`, `string`, `boolean`, `void`, `object`, `namespace`, `scriptEvent`.

- Functions are declared as `void my_func( float arg ) { ... }`; `return` returns a value.
- There is `if / else`, `while`, `for`, `do ... while`, `break`, `continue`.
- Strings concatenate with `+` (`"text" + "more"`, and string + number is supported by `ADD_SF` / `ADD_FS`).
- Global variables are visible from every script in the program; locals are declared inside functions.
- Vectors: `vector v; v = '1 2 3';` — three numbers in single quotes (that is how vectors are written in the script language).

The script program does not replace C++: it must know every function it calls. Built-in functions are **events** of `idThread`, registered in `CLASS_DECLARATION( idClass, idThread )` (`neo/game/script/Script_Thread.cpp`). The compiler verifies through `idThread::Type.RespondsTo(...)` that the target really is a thread event (`ParseSysObjectCall`), so only those can be called through `sys`.

## 4. The `sys` object: a cheat sheet

The names below are the actual `idEventDef` event names from `Script_Thread.cpp`; the format string defines argument types (`f` = float, `s` = string, `e` = entity, the third constructor argument is the return type).

| Call | Arguments | Returns | What it does |
|---|---|---|---|
| `sys.println( s )` | string | — | prints a line to the console (`Event_PrintLn`) |
| `sys.print( s )` | string | — | prints without a newline (`Event_Print`) |
| `sys.wait( seconds )` | seconds (`float`) | — | sleeps the current thread (`WaitSec`) |
| `sys.waitFrame()` | — | — | waits one frame |
| `sys.waitFor( ent )` | entity | — | waits until the entity releases the thread (e.g. a monster in an animation) |
| `sys.getcvar( name )` | name | string | reads a cvar as text (`Event_GetCvar`) |
| `sys.setcvar( name, value )` | name, value | — | writes a cvar as text (`Event_SetCvar`) |
| `sys.random( range )` | number | number `0..range` | random float (`Event_Random`) |
| `sys.getTime()` | — | seconds | real client time in seconds (`Event_GetTime`) |
| `sys.spawn( classname )` | entityDef name | entity | spawns via `SpawnEntityDef` (`Event_Spawn`) |
| `sys.setSpawnArg( key, value )` | key, value | — | adds a spawnarg for the next `sys.spawn` |
| `sys.copySpawnArgs( ent )` | entity | — | copies an entity's spawnargs into the thread buffer |
| `sys.getEntity( name )` | entity name | entity | finds a map entity by name (`Event_GetEntity`) |
| `sys.trigger( ent )` | entity | — | triggers an entity |
| `sys.error( text )` / `sys.warning( text )` | string | — | fatal error / warning |
| `sys.say( text )` | string | — | chat text |
| `sys.killthread( name )` | thread name | — | stops a named thread |

> The full thread event list is at the top of `Script_Thread.cpp` (lines with `idEventDef EV_Thread_...`). If an event is not there, it cannot be called through `sys.`

### Example: spawning an entity from script

```c
void spawn_medkit() {
    sys.setSpawnArg( "origin", "128 0 32" );   // spawnargs are passed as strings
    entity e;
    e = sys.spawn( "item_medkit" );            // spawns the entity in front of the player
    sys.println( "medkit entity spawned" );
}
```

- The thread's `spawnArgs` buffer is shared: `sys.copySpawnArgs( e )` copies an entity's parameters into it, `sys.setSpawnArg(...)` adds/overrides a key, `sys.spawn(...)` consumes the buffer and **clears** it (`Event_Spawn` calls `spawnArgs.Clear()`).
- Besides `sys.spawn`, an entity can be looked up by name: `e = sys.getEntity( "entity_name" );` (`Event_GetEntity`); a string starting with `*` is treated as an entity number (`*12`).
- `spawn` is just a wrapper around `idGameLocal::SpawnEntityDef`, so everything from [tutorial 2](02-entitydefs.md) applies here.

## 5. `worldspawn` keys: `gravity`, `no_stamina`, `call*`

`idWorldspawn::Spawn()` reads these keys from the world's `spawnArgs`:

| Key | Type | Effect |
|---|---|---|
| `gravity` | float | sets `g_gravity` (default `DEFAULT_GRAVITY = 1066`) |
| `no_stamina` | bool (`1`/`0`) | when `1`, sets `pm_stamina` to `0` (hell levels) |
| `call`, `call1`, `call2`, ... | function name | each function is started in its own thread; lookup is by **prefix** `call` (`MatchPrefix( "call" )`) |
| anything else | — | read by C++ classes (see tutorial 2) |

Example of `worldspawn` keys in a `.map`:

```
{
"classname" "worldspawn"
"gravity" "600"
"no_stamina" "1"
"call" "my_setup"
}
```

- `main` in the map script starts **automatically** if declared.
- If a `call*` function is missing, `idWorldspawn` calls `gameLocal.Error( "Function '%s' not found in script for '%s' key on worldspawn" )` and the map fails to load. Double-check names.
- Both `main` and `call*` functions are started with `DelayedStart( 0 )`: they begin running on the next thread update, after `Spawn()` has finished.

## 6. Reloading scripts during development

The console command `reloadScript` (`neo/game/gamesys/SysCmds.cpp`, `Cmd_ReloadScript_f`) does this:

1. `gameLocal.MapShutdown()` — unloads the current map (entities may point at old script objects).
2. `gameLocal.program.Startup( SCRIPT_DEFAULT )` — recompiles the scripts.
3. `gameLocal.Error( "Exiting map to reload scripts" )` — aborts the map with a message so you can start it again.

So it is not a "hot" reload: after `reloadScript` you have to load the map again (`map ...`). Save first if you have progress to keep.

## 7. Common mistakes

| Symptom | Cause |
|---|---|
| `Function '...' not found in script for 'call' key on worldspawn` | Typo in the function name, or the script is not where `worldspawn` looks for it (`maps/<map path>.script`) |
| Compile error / `Exiting map to reload scripts` after `reloadScript` | Syntax error in the script; read the messages above in the console |
| `"..." is not callable as a 'sys' function` | You called a regular script function through `sys.` instead of a built-in thread event |
| The script does nothing | No `main` function and no `call*` key, or the map was not restarted after editing |

## 8. Check yourself

1. How does `worldspawn` know which script to compile? *(From the map name: `maps/<path>.script`.)*
2. How does `welcome();` differ from `thread welcome();`? *(The first runs immediately in the current thread, the second runs in parallel in a new one.)*
3. What does `sys.println( "x = " + sys.getcvar( "g_skill" ) );` print when `g_skill` is 2? *(`x = 2`.)*

Next: [Tutorial 4. CVars and console commands](04-cvars-and-commands.md).
