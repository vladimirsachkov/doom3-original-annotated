# The `neo/idlib` module — the Doom 3 "standard library"

## What this is in plain words

`idlib` is the foundation and a set of tools. There is no game, graphics or sound here. What lives here:

- its own strings (`idStr`), dynamic arrays (`idList`), dictionaries (`idDict`), red-black trees (`idTree`);
- math: vectors, matrices, angles, quaternions, curves, random numbers, SIMD optimizations;
- geometry: planes, bounding boxes/spheres, convex hulls, triangle models (`idTraceModel`) for collisions;
- hashes: CRC32, MD4, MD5;
- utility macros (`ID_INLINE`, `assert`, `SAFE_DELETE`, etc.).

Almost every `.cpp` in the project starts with `#include "../idlib/precompiled.h"`.

## Structure

| Folder/file | What it does in plain words |
|---|---|
| `Lib.h/.cpp`, `Str.h/.cpp`, `CmdArgs.h`, `Dict.h`, `LangDict.h` | Basic things: strings, command arguments, "key-value" dictionaries, localization. |
| `Heap.h/.cpp`, `Memory.h` | Memory allocation, the heap manager, debug counters. |
| `containers/` | Containers: `List.h` (dynamic array), `LinkList.h`, `Queue.h`, `Stack.h`, `HashTable.h`, `HashIndex.h`, `BTree.h`, `Hierarchy.h`, `StaticList.h`, `StrList.h`, `StrPool.h`, `PlaneSet.h`, `VectorSet.h`, `BinSearch.h`. |
| `math/` | `Vector.h`, `Matrix.h`, `Angles.h`, `Quat.h`, `Rotation.h`, `Plane.h`, `Bounds.h` (in `bv/`), `Curve.h`, `Interpolate.h`, `Polynomial.h`, `Lcp.h` (linear complementarity), `Ode.h` (solving ODEs), `Simd*.h/.cpp` (MMX/SSE/AltiVec), `Random.h`. |
| `bv/` | Bounding volumes: `Bounds` (AABB), `Box`, `Sphere`, `Frustum` — to quickly cull objects that are off-screen or out of contact. |
| `geometry/` | Geometry for rendering and physics: `DrawVert` (vertices), `Surface` (surfaces/meshes), `Winding` (polygons), `TraceModel` (a convex hull for tracing), `JointTransform` (skeletal joints). |
| `hashing/` | `CRC32`, `MD4`, `MD5`. |
| `precompiled.h`, `precompiled.cpp` | The common precompiled header — speeds up the build. |

## What a beginner should understand

- **`idList<T>`** (`containers/List.h`) — the main dynamic array of the project. It has `Append`, `RemoveIndex`, `Find`, `Sort`, `AssureSize`, etc. If you need a list, you most likely need this one.
- **`idStr`** — a string with handy methods (`Icmp`, `Replace`, `StripLeading`, `ToLower`, etc.). Many functions in the project take `const char *` and return `idStr`.
- **`idVec3`** — a vector of three `float`s (x, y, z). **`idMat3`** — a 3×3 matrix (axes/rotation). **`idAngles`** — pitch/yaw/roll angles.
- **`idBounds`** — two points: `[0]` (minimum) and `[1]` (maximum). In Doom 3, most entities have their origin "at the feet", so `bounds[0].z = 0`, and `bounds[1].z` is the height.
- **`idTraceModel`** — a simplified shape of an object for collisions: a box, a cylinder, a capsule or a convex hull. It is used by the `cm` module.

## Where bilingual comments already exist

- `neo/idlib/containers/Stack.h`
- `neo/idlib/containers/Queue.h`
- `neo/idlib/containers/BinSearch.h`
- `neo/idlib/containers/PlaneSet.h`
- `neo/idlib/containers/StrPool.h`
- `neo/idlib/containers/StrList.h`
- `neo/idlib/containers/HashTable.h`

The remaining files (`List.h`, math, geometry, etc.) are coming in the next batches.
