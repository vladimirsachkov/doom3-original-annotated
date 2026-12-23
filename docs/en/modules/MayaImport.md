# The `neo/MayaImport` module — the Maya export plug-in

## What this is in plain words

Models and animations for Doom 3 were created in Autodesk Maya. `MayaImport` is a plug-in for Maya that lets an artist click "export" and get files the Doom 3 engine understands.

## Files

| File | What it does in plain words |
|---|---|
| `maya_main.cpp` | The plug-in entry point: registering export commands in Maya, handling a call from Maya. |
| `maya_main.h` | Declarations of the plug-in's functions/classes. |
| `exporter.h` | The description of the exporter: collecting data from the Maya scene (meshes, joints, animation) and writing it in the Doom 3 format. |

## Important

- Building it requires an installed Maya SDK, so this module does not take part in a normal Doom 3 build.
- The code depends closely on the Maya version and its API.
- If you do not work with models and Maya, you can skip this module.

## Comment status

Not commented yet. Planned together with the tools (the `tools` batch).
