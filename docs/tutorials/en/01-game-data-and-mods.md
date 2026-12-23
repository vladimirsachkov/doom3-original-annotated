# Tutorial 1. Game data, the mod folder and `.pk4`

**Goal:** understand where Doom 3 finds its files, create your own mod folder and quickly test changes in the game.
**What you need:** an installed copy of Doom 3 (data mods need neither the source code nor a compiler) and the ability to open the console with `~`.

## 1. Where the game and the source live

The source in this repository (`neo/`, `base/`) is **not game data**: it is engine code plus an empty `base/` stub. Maps, textures, sounds, `.def` files and scripts ship with the purchased game — usually in a `base` folder next to `DOOM3.exe` as archives `pak0.pk4`, `pak1.pk4`, and so on.

- `base/` — the **base game**. In this repository `base/` contains only `default.cfg`.
- `<game folder>/<mod name>/` — the **mod folder**. It sits next to `base/`, for example `Doom3/myfirstmod/`.
- `.pk4` — an ordinary ZIP archive with a changed extension so users do not unpack it by accident.

## 2. How the engine looks up files

The virtual file system in `neo/framework/FileSystem.cpp` does this (its file header comment explains the whole scheme). What matters for a modder:

1. **Directories are searched in this order:** the mod folder (`fs_game`) → the optional extra mod folder (`fs_game_base`) → the base game (`base`). A file with the same name in the mod folder **overrides** the file from `base`.
2. **`fs_game`** is a cvar holding the mod folder name. Set it at startup: `DOOM3.exe +set fs_game myfirstmod`. The in-game Mods menu sets `fs_game` too (see `neo/framework/Session_menu.cpp`). Its flags are `CVAR_SYSTEM | CVAR_INIT | CVAR_SERVERINFO`, so set it at launch, not at an arbitrary moment during play.
3. **`fs_game_base`** is a second mod folder searched after the main one but before `base`. Example from the `FileSystem.cpp` comment: `+set fs_game mymod +set fs_game_base d3xp` bases a mod on Doom 3 + Resurrection of Evil assets.
4. **`.pk4` archives** come as `pak0.pk4`, `pak1.pk4`, ... and are searched from the highest number down; they take precedence over loose files in the directory (comment in `FileSystem.cpp`). That is why a patch can ship as an archive with a higher number.
5. **Directory names** should be lowercase: on Linux/macOS the file system is case-sensitive, and the engine warns about badly cased directories (see the `fs_caseSensitiveOS` section in `FileSystem.cpp`).

Simplified lookup order for `def/mything.def`:

```
myfirstmod (fs_game)  ->  <fs_game_base, if set>  ->  base
```

## 3. Which folder holds what

Some declaration folders are registered by the engine in `neo/framework/DeclManager.cpp`, others by the game in `neo/game/Game_local.cpp`:

| Folder in a mod | Extension | Contents | Registered by |
|---|---|---|---|
| `def/` | `.def` | `entityDef`, `model` and other declarations | game (`RegisterDeclFolder( "def", ".def", DECL_ENTITYDEF )`) |
| `materials/` | `.mtr` | materials and shaders | engine (`DeclManager.cpp`) |
| `skins/` | `.skin` | model skins | engine (`DeclManager.cpp`) |
| `sound/` | `.sndshd` | sound shaders | engine (`DeclManager.cpp`) |
| `fx/` | `.fx` | effects | game (`Game_local.cpp`) |
| `particles/` | `.prt` | particle systems | game (`Game_local.cpp`) |
| `af/` | `.af` | Articulated Figure (ragdoll) models | game (`Game_local.cpp`) |
| `newpdas/` | `.pda` | PDA entries | game (`Game_local.cpp`) |
| `maps/` | `.map`, `.script` | maps and map scripts | read by name (`Game_local.cpp`, `WorldSpawn.cpp`) |
| `script/` | `.script` | game scripts (`doom_main.script`, `doom_defs.script`, ...) | read by name (`Game.h`, `Script_Compiler.cpp`) |

Files inside declaration folders may be placed in subfolders — the engine scans them recursively. Tutorial 2 covers `.def` files; tutorial 3 covers scripts.

## 4. Creating your first mod, step by step

1. Find the installed game folder. Next to `base`, create `myfirstmod`.
2. Inside `myfirstmod` create `def` and put `myfirstmod.def` there:

   ```
   entityDef my_first_def {
       "spawnclass"   "idStaticEntity"
       "model"        "models/myprops/my_crate.lwo"
   }
   ```

   This is just an example; tutorial 2 explains `entityDef` and `spawnclass` in detail.

3. Launch the game with the mod:

   ```
   DOOM3.exe +set fs_game myfirstmod
   ```

   Or enable it from the in-game Mods menu if it shows up there; the menu only sets the same `fs_game`.
4. Open the console (`~`) and load a map, for example `map game/d3dm1` (or `devmap game/d3dm1` for developer mode). For your own map at `myfirstmod/maps/myfirstmod/test.map` use `map myfirstmod/test`.
5. Useful commands while testing (registered in `neo/framework/Session.cpp`, `neo/framework/DeclManager.cpp`, `neo/game/gamesys/SysCmds.cpp`):
   - `listEntityDefs` — list `entityDef`s;
   - `printEntityDef <name>` — print an `entityDef` including inherited keys;
   - `reloadDecls` — re-read declarations without restarting the game;
   - `listSpawnArgs <entity name>` — print spawnargs of a live entity;
   - `listEntities`, `listActiveEntities` — what exists on the map;
   - `spawn <classname>` — spawn an entity in front of the player (a game command with `CMD_FL_CHEAT`).

> **Cheats note.** In multiplayer, commands flagged `CMD_FL_CHEAT` are blocked unless `net_allowCheats` is enabled (`CmdSystem.cpp`). In single player `CheatsOk()` in `Game_local.cpp` allows them when `developer` is on or the player is alive.

## 5. Development vs. release

- **During development**, keep mod files unpacked in `myfirstmod/`: edits are easy and `reloadDecls` picks up changed `.def`, material and sound files.
- **For release**, zip the contents of `myfirstmod` and rename the archive to `pak0.pk4` (or `pak1.pk4`). If the mod folder already contains `.pk4` files and you also drop loose files there, remember: `.pk4` wins over loose files.
- **Never edit** `pak*.pk4` in `base/` — override files from your own mod instead. The mod stays easy to remove and never damages the original game.

## 6. Common beginner mistakes

| Symptom | Cause | What to check |
|---|---|---|
| Mod is "not visible" | Game started without `fs_game` | Launch with `+set fs_game myfirstmod` or use Mods |
| A mod file is ignored | Typo in path/case | Path relative to the mod root, lowercase directories |
| Old data after editing `.def` | Declarations are already loaded | `reloadDecls` or restart the map/game |
| `.pk4` changes have no effect | Overridden by a higher-priority file | `.pk4` beats loose files, higher number beats lower |

## 7. Check yourself

1. In what order does the engine search mod folders and `base`? *(fs_game → fs_game_base → base.)*
2. How does a `.pk4` differ from a ZIP archive? *(Only by its extension.)*
3. Which cvar selects the mod folder and why is it set on the command line? *(`fs_game`; it is `CVAR_INIT`, so it is set at startup.)*

Next: [Tutorial 2. `entityDef`](02-entitydefs.md).
