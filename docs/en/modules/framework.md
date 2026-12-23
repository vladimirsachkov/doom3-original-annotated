# The `neo/framework` module — the engine's skeleton

## What this is in plain words

Imagine that `framework` is the **building manager** of the engine. It doesn't play the game and doesn't draw monsters, but without it nothing would start up:

- it reads configs and creates the window;
- it loads `.pk4` archives and finds files;
- it keeps all settings (`cvar`) and console commands;
- it handles key and mouse presses;
- it loads resource descriptions (`entityDef`, materials, sounds, models);
- it manages the session: main menu, starting a map, saving/loading;
- it runs the main event loop.

## Key files

| File | What it does in plain words |
|---|---|
| `Common.h/.cpp` | `idCommon` / `idCommonLocal`: the common engine object, initialization and shutdown of subsystems, output to the console/log. |
| `EventLoop.h/.cpp` | The main loop: get OS events → update the game → draw a frame. |
| `Console.h/.cpp` | The console that slides down on `~`: entering commands, history, autocompletion. |
| `CmdSystem.h/.cpp` | The registry of console commands: `map`, `god`, `spawn`, `bind`, etc. |
| `CVarSystem.h/.cpp` | The registry of `cvar`s — settings like `g_gravity`, `r_mode`, `in_mouse`. |
| `FileSystem.h/.cpp`, `DeclManager.h/.cpp`, `File.h/.cpp`, `Unzip.h/.cpp` | The virtual file system: looks for files in folders and `.pk4` archives, reads/writes, unpacks zip. `File.h/.cpp` contains the `idFile` streams themselves (memory, OS files, `.pk4` entries, network messages), `Unzip.h` is the ZIP unpacking API, `FileSystem.h` is the lookup/mod interface. |
| `KeyInput.h/.cpp` | Converting keys/mouse into engine actions (`_forward`, `_attack`, …). |
| `UsercmdGen.h/.cpp` | Turns the state of the keys into a `usercmd_t` — the "player command" for one tick. |
| `DeclManager.h/.cpp`, `Decl*.cpp` | The declaration manager: materials, models, sounds, `entityDef`, tables, effects. |
| `Session.h/.cpp`, `Session_local.h`, `Session_menu.cpp` | The session: main menu, starting a new game, loading a map, moving between maps, save games. |
| `Common.cpp` | Starting and stopping the whole engine, error handling, system calls. |
| `BuildDefines.h`, `BuildVersion.h` | Build settings and the version number. |
| `Compressor.h/.cpp` | Packing/unpacking data (used for network packets and demos). |
| `DemoFile.h/.cpp`, `DemoChecksum.h`, `EditField.h/.cpp` | Recording/playback of demos, checksums, the one-line edit field (cursor, clipboard, `Tab` autocompletion). |
| `async/` | Network code (client, server, message channels, server discovery). Hardly used in single-player, but needed for multiplayer. |
| `Licensee.h` | Licensee/publisher information. |

## How it works: starting up

1. The OS calls `main()` in `neo/sys/win32/win_main.cpp`.
2. `idCommonLocal` is created; it reads `DoomConfig.cfg` (through `CVarSystem`/`CmdSystem`).
3. `FileSystem` scans `base/*.pk4`.
4. `DeclManager` loads resource descriptions.
5. `EventLoop` starts: every frame it processes input and calls `Session::Frame()`.
6. `Session` decides: show the menu or start a map. When a map starts, the `game` DLL is called.
7. `KeyInput` + `UsercmdGen` turn key presses into player commands, which `Player.cpp` from `neo/game` reads.

## Where bilingual comments already exist

- `neo/framework/KeyInput.h` — keyboard/mouse events and key code translation.
- `neo/framework/UsercmdGen.h` — `usercmd_t` structures, impulse constants, the player command generator interface.
- `neo/framework/CmdSystem.h` — the `idCmdSystem` interface: command registration, command buffer, argument autocompletion.
- `neo/framework/BuildDefines.h`
- `neo/framework/BuildVersion.h`
- `neo/framework/Console.h`
- `neo/framework/EventLoop.h`, `neo/framework/EventLoop.cpp` — the event loop: OS event queue, `PushEvent`, the `com_journal` event journal (batch 2).
- `neo/framework/Compressor.h`
- `neo/framework/Common.h`
- `neo/framework/CVarSystem.h`, `neo/framework/CVarSystem.cpp` — the cvar system: flags, static cvar registration, built-in `set`/`reset`/`listCvars` commands, writing configs (batch 2).
- `neo/framework/DeclEntityDef.h`, `neo/framework/DeclEntityDef.cpp` — the `entityDef` declaration: key/value parsing, automatic `classname`, `inherit*` chains, media precaching (batch 2).
- `neo/framework/Session.h` — the session interface: menus, map loading, message boxes, demos, CD keys (batch 2).
- `neo/framework/DemoFile.h`, `neo/framework/DemoFile.cpp` — demo recording and playback (batch 2).
- `neo/framework/CmdSystem.cpp` — the console command system implementation: command list, command buffer, tokenizing, built-in commands, tab completion (batch 2).
- `neo/framework/Console.cpp` — console implementation: ring buffer of text lines (character + color), input edit field with history, drawing as a panel/notification overlay, forwarding commands to `CmdSystem` (batch 2).
- `neo/framework/KeyInput.cpp` — key input layer implementation: key-name table, bindings, cached `usercmd` actions, cheat detection, `bind`/`unbind` commands (batch 2).
- `neo/framework/UsercmdGen.cpp` — player command generator: asynchronous keyboard/mouse/joystick sampling, `usercmd_t` ring buffer, movement/buttons/impulses (batch 2).
- `neo/framework/File.h`, `neo/framework/File.cpp` — file streams: the abstract `idFile`, memory buffers (`idFile_Memory`), network messages (`idFile_BitMsg`), OS files (`idFile_Permanent`) and `.pk4` entries (`idFile_InZip`), plus portable typed `Read*`/`Write*` helpers (batch 3).
- `neo/framework/EditField.h`, `neo/framework/EditField.cpp` — one-line edit field: cursor, scrolling, clipboard paste, `Tab` completion of commands and cvars, blinking cursor drawing (batch 3).
- `neo/framework/DeclManager.h` — declaration manager interface: `declType_t` kinds, registering types and folders, finding/reloading declarations, `list*`/`print*` commands (batch 3).
- `neo/framework/Unzip.h` — ZIP (`.pk4`) unpacking API: archive and entry structures, `unzOpen`, directory walking, decompressing reads and CRC checking (batch 3).
- `neo/framework/FileSystem.h` — the `idFileSystem` virtual file system interface: `fs_*` paths, lookup in folders and `.pk4`, mods (`fs_game`), file read/write/remove, pure mode, map list (batch 3).
- `neo/framework/DeclTable.h`, `neo/framework/DeclTable.cpp` — the `table` declaration: a numeric curve, `snap`/`clamp`, linear interpolation with wrap or clamp, `TableLookup` evaluation (batch 3).
- `neo/framework/DeclSkin.h`, `neo/framework/DeclSkin.cpp` — the `skin` declaration: material replacement list, `*` wildcard, `RemapShaderBySkin`, editor-only model associations (batch 3).

The remaining files (`FileSystem.cpp`, `DeclManager.cpp`, `Session.cpp`, `Session_menu.cpp`, etc.) are planned for the next batches.
