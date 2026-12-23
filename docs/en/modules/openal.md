# The `neo/openal` module — the OpenAL library (third-party code)

## What this is in plain words

OpenAL is a sound API (similar in idea to OpenGL, but for sound). The game tells it, "play a sound at such-and-such a point," and the OpenAL implementation takes care of mixing and outputting to the device.

## Structure

| Folder | What's inside |
|---|---|
| `include/` | Headers of the OpenAL API (`AL/al.h`, `AL/alc.h` and the EFX extensions). |
| `lib/` | Sources/libraries of the OpenAL implementation. |
| `osx/` | Files for building on macOS. |
| `docs/` | Documentation. |

## Important

- Like `curl`, this is third-party code; the license is inside the folder.
- Doom 3 can use the system OpenAL or the bundled implementation, depending on the build.
- Commenting comes last, after id Software's own code.

## Comment status

Not commented yet.
