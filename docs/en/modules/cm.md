# The `neo/cm` module — Collision Model (collisions)

## What this is in plain words

`cm` is the "measurement and collision service". When the player runs into a wall, a bullet flies at a monster or a door tries to open, the engine asks:

- "What is at this point? Air, a wall, water, a body?" → **Contents**;
- "If I move from here to there, what will I hit and where?" → **Trace** / **Translation**;
- "Which objects are touching this?" → **Contacts**.

`cm` does not know what a player or a monster is. It works with geometry: polygons, edges, tree nodes, references to models.

## Files

| File | What it does in plain words |
|---|---|
| `CollisionModel.h` | The public interface: `idCollisionModel`, `idCollisionModelManager` — which queries you can make. |
| `CollisionModel_local.h` | The internals: polygons, edges, tree nodes, references, temporary trace data. |
| `CollisionModel_load.cpp` | Loading collision models: from `.cm` files (compiled by `dmap`), from `idTraceModel` (boxes/capsules/hulls), and building the tree. |
| `CollisionModel_contents.cpp` | A quick check of the contents of a point/area (air/solid/water, etc.). |
| `CollisionModel_trace.cpp` | Tracing a ray/volume: finds the first obstacle and the contact parameters. |
| `CollisionModel_translate.cpp` | Moving a model (translation) with collision detection. |
| `CollisionModel_rotate.cpp` | Rotating a model and checking for collisions while rotating. |
| `CollisionModel_contacts.cpp` | Collecting contacts between objects (for physics). |
| `CollisionModel_files.cpp` | Reading/writing `.cm` files and caching. |
| `CollisionModel_debug.cpp` | Debug drawing of collision models and traces (`cm_debug*`). |

## How it works: an example

1. The map is compiled by the `dmap` utility (`neo/tools/compilers/dmap`), which creates `.proc`, `.cm`, `.aas`.
2. When the map is loaded, `idCollisionModelManager::LoadMap()` reads the `.cm`.
3. Every moving object has an `idClipModel` (`neo/game/physics/Clip.cpp`) — a reference to a collision model + position + orientation.
4. `idClip::Translation()` calls `cm` and receives a `trace_t`: the fraction of the path traveled (`fraction`), the point (`endpos`), the normal (`c.normal`) and the entity that was hit.
5. `idPhysics_*` uses the result to stop the object or slide along the wall.

## Where bilingual comments already exist

- `neo/cm/CollisionModel.h`
- `neo/cm/CollisionModel_local.h`
- `neo/cm/CollisionModel_contacts.cpp`
- `neo/cm/CollisionModel_trace.cpp`
- `neo/cm/CollisionModel_debug.cpp`
- `neo/cm/CollisionModel_contents.cpp` — contents tests (air/solid/water): point, edges, vertices, polygons and the trace model against brushes and polygons (batch 2)
- `neo/cm/CollisionModel_files.cpp` — reading and writing `.cm` collision-model files, caching and memory accounting (batch 2)
- `neo/cm/CollisionModel_load.cpp` — loading collision models: `.cm` files, building from `idTraceModel` (box, capsule, hull), brushes/polygons/edges, array optimization and tree construction (batch 7)
- `neo/cm/CollisionModel_translate.cpp` — translating a model: tracing vertices and edges through polygons, collecting contacts, returning the fraction of the path traveled (batch 7)
- `neo/cm/CollisionModel_rotate.cpp` — rotating a model: tracing during rotation, finding the first touch on edges and planes, `Rotation180` and the common `Rotation` (batch 7)

The `neo/cm` module is fully annotated (10 of 10 files).
