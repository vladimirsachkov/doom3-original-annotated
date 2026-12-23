# The `neo/tools` module — editors, compilers and utilities

## What this is in plain words

`tools` is the developer's workshop. Here live the programs that **prepare data** for the game (maps, navigation, particles, GUI), not the game itself.

## Subfolders

| Folder | What it does in plain words |
|---|---|
| `compilers/` | Data compilers: `dmap` (`.map` map → `.proc`/`.cm`), `aas` (navigation mesh for AI), the material/shader compiler, etc. The main utility for creating maps is `dmap`. |
| `radiant/` | The map editor (Doom 3 Radiant / DarkRadiant-like): placing brushes, entities, materials. |
| `particle/` | Particle system editor (fire, smoke, sparks) — saves `.prt`. |
| `guied/` | GUI menu editor (`.gui` files) with a preview. |
| `materialeditor/` | Material/shader editor. |
| `af/` | Articulated Figure (AF) editor — "skeletal" physics models (ragdoll). |
| `sound/` | Sound utilities (checking/processing sound files). |
| `script/` | Debugger/utilities for the built-in scripting language. |
| `debugger/` | Script debugger. |
| `decl/` | Utilities for working with declarations (resource descriptions). |
| `comafx/`, `common/` | Shared MFC classes and helper Windows dialogs/controls for the editors. |
| `pda/` | Utilities for PDA content. |
| `Help/` | Help/documentation for the editors. |

## How it works: creating a map

1. A map is drawn in `radiant` and saved as `.map` (a text file with brushes and entities).
2. `dmap mapname` is run: it computes geometry, visibility, collision (`cm`) and navigation (`aas`).
3. The result is placed in `base/maps/...` and packed into a `.pk4`.
4. The game loads the map and uses the compiled files.

## Comment status

Not commented yet — this is a large volume (382 files, ~125 thousand lines). Planned after the main engine modules.
