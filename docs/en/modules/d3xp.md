# The `neo/d3xp` module — the Resurrection of Evil expansion

## What this is in plain words

This is the code of the **Resurrection of Evil** (RoE) expansion. It is built as a separate game/library (`game-d3xp.vcxproj` → its own DLL), not as part of the original `game`.

Inside is almost a copy of `neo/game` (the same `ai`, `anim`, `gamesys`, `physics`, `script` folders), but with changes for the add-on:

- new weapons and artifacts (for example, the Grabber);
- new monsters and bosses;
- additional forces and physics (`Force_Grab.cpp/.h` — pulling and holding objects);
- its own maps, scripts and rules.

## Structure

| Folder/file | What it does in plain words |
|---|---|
| `ai/` | Monster AI of the add-on (broadly similar to `neo/game/ai`). |
| `anim/` | Model animations. |
| `gamesys/` | Classes, events, save games, console commands, type tables. |
| `physics/` | RoE physics: includes `Force_Grab` for grabbing objects with a beam. |
| `script/` | The scripting engine. |
| root files | `Player.cpp`, `Weapon.cpp`, `Entity.cpp`, `Game_local.cpp`, etc. — copies/versions of the files from `neo/game` for the add-on. |

## Important: don't mix them up

- `neo/game` — **the original Doom 3**.
- `neo/d3xp` — **Doom 3: Resurrection of Evil**.
- These are two different game modules with a similar structure. If you are editing the original game, change `neo/game`; if you are editing the add-on, change `neo/d3xp`. Identical file names in them are not directly related to each other.

## Where to start reading

1. First get to know `neo/game` (see [`game.md`](game.md)) — everything here is arranged the same way.
2. Then open `neo/d3xp/Game_local.h` and `neo/d3xp/Player.cpp` to see the differences.
3. Look for new things by the words `Grab`, `Artifact`, `Helltime`, `Berserk`, `Invulnerability`.

## Comment status

Not commented yet: first we comment the original `neo/game`, then `d3xp` (batch 4).
