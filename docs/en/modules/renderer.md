# The `neo/renderer` module — graphics

## What this is in plain words

`renderer` is the artist of Doom 3. The game tells it, "here is the camera, here is the world, here are the light sources, here are the models," and the renderer turns all of that into a picture on the screen through OpenGL.

The main feature of Doom 3 is **dynamic lighting**: almost all light is computed in real time, and shadows are built as volumes (shadow volumes). That is why the renderer works closely with materials and "light × surface" interactions.

## Key files

| File/folder | What it does in plain words |
|---|---|
| `Renderer.cpp/.h`, `tr_local.h`, `tr_*.cpp` | The core of rendering: `idRenderer`, `idRenderSystemLocal`, loading/unloading, the frame, shader passes. |
| `draw_*.cpp` | Concrete OpenGL rendering backends: `draw_arb`, `draw_arb2`, `draw_nv10`, `draw_nv20`, `draw_r200`, `draw_exp`, `draw_common`. They are chosen according to the graphics card's capabilities. |
| `Model_*.cpp` | Models: static meshes of the map, MD5 models of monsters/weapons, particles, decals, procedural surfaces. |
| `Image*.cpp/.h` | Images/textures: loading TGA/JPG, compression, processing, uploading to OpenGL, filtering. |
| `Material.cpp/.h`, `MaterialSystem.cpp/.h` | Materials: how a surface should look and react to light; shader programs and their variants. |
| `Interaction.cpp/.h` | The "light + surface" interaction: which passes to draw for each light source. |
| `ShadowVolume.cpp/.h` | Building shadow volumes for dynamic light. |
| `Light.cpp/.h` | How light sources are represented for rendering. |
| `Cinematic.cpp/.h`, `RenderWorld.cpp/.h` | Playing video clips (`roq`), storing the scene for drawing. |
| `GuiModel.cpp/.h` | Drawing GUI models (weapons/items in menus). |
| `jpeg-6/` | Built-in JPEG decoder (third-party code). |

## How it works: an example

1. The game fills in `renderView_t` (camera, FOV, time) and `renderWorld` (entities, lights, surfaces).
2. `idRenderSystem::Render()` → `idRenderer::RenderFrame()`.
3. For each view, a list of visible surfaces is built (via `cm`/BVH).
4. For each light source, `drawSurf_t` (interactions) and shadow volumes are built.
5. The OpenGL backend (`draw_*`) and the material's shader program (`Material`) are chosen.
6. The GPU draws the frame; `Image` keeps the textures in video memory.

## Comment status

Not commented yet. This is a large module; we will start with `Renderer.h`, `tr_local.h`, `Material.h` and `Image.h` in one of the next batches.
