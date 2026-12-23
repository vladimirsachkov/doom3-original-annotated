# The `neo/sound` module — sound

## What this is in plain words

`sound` is the game's sound director. It receives commands like "play the sound of a gunshot from this point" or "turn on the background music", decides which channel to use and at what volume/panorama, decodes the files and hands the finished samples to the sound driver (`neo/sys`).

## Key files

| File/folder | What it does in plain words |
|---|---|
| `Sound.h/.cpp`, `sound.h` | The public sound interface: `idSoundSystem`, `idSoundWorld`, `idSoundEmitter`. |
| `snd_local.h`, `snd_system.cpp` | Internals: the global sound manager, initialisation, the list of sound worlds. |
| `snd_world.cpp` | The sound world: emitters, channels, per-frame processing, pause, time speed. |
| `snd_emitter.cpp` | One sound source: position, velocity, volume, looping, falloff, playback. |
| `snd_shader.cpp/.h` | `idSoundShader` — a sound description from a `.sndshd`: files, volume, distance, switches. |
| `snd_cache.cpp/.h` | The sound file cache: loading WAV/OGG, decoding, storing PCM samples. |
| `snd_decoder.cpp`, `snd_wavefile.cpp` | Decoders: WAV and Ogg Vorbis. |
| `snd_efx.cpp/.h` | Sound effects (reverb, etc. via OpenAL EFX, if available). |
| `OggVorbis/` | The built-in Ogg Vorbis library (third-party code). |

## How it works: an example

1. The game calls `soundSystem->StartSound(...)` on the sound world with a position and a shader name.
2. `idSoundWorldLocal` creates/finds an `idSoundEmitter`, which references an `idSoundShader`.
3. `idSoundCache` loads the file (for example, `.ogg`) and decodes it to PCM.
4. Every frame, `idSoundWorldLocal::Update()` recalculates volume/panorama taking into account the listener's position (the camera) and hands the voices to the driver.
5. The driver (OpenAL or the system one) mixes the sound and outputs it to the speakers/headphones.

## Comment status

Not commented yet. Planned starting batch: `Sound.h`, `snd_local.h`, `snd_system.cpp`.
