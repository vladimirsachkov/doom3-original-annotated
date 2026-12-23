# The `neo/sys` module — the system layer and platforms

## What this is in plain words

`sys` is the "translator" between the engine and the operating system. Everything that depends on Windows/Linux/macOS is hidden here:

- creating a window and an OpenGL context;
- receiving keyboard/mouse events;
- loading DLLs/`.so` files;
- starting threads and mutexes;
- finding out the time and the path to the executable;
- reading/writing files and folders.

## Structure

| Folder/file | What it does in plain words |
|---|---|
| `win32/` | The implementation for Windows: `win_main.cpp` (the `WinMain` entry point), `win_wndproc.cpp` (window and messages), `win_input.cpp` (keyboard/mouse), `win_glimp.cpp` (OpenGL context), `win_syscon.cpp` (console), `win_cpu.cpp`, `win_shared.cpp`, `win_thread.cpp`, `win_net.cpp`, etc. |
| `posix/` | The common POSIX layer for Linux/macOS: main loop, input, threads, files, network. |
| `linux/` | Linux specifics: `glimp.cpp` (GLX), `sound.cpp` (ALSA/OSS), `dedicated.cpp`, `main.cpp`. |
| `osx/` | macOS specifics: window, controller, timers, sound, monitor selection. |
| `stub/` | Stubs for platforms/modes where some functions are not needed. |
| `gllog/` | A wrapper for logging OpenGL calls (debugging). |
| `scons/` | SCons build scripts/files. |

## How it works: an example

1. The user launches `DOOM3.exe`.
2. `win_main.cpp` calls `WinMain` → `main`.
3. `neo/framework/Common.cpp` creates `idCommonLocal`.
4. `sys/win32/win_glimp.cpp` creates the window and the OpenGL context, `win_input.cpp` — DirectInput/mouse/keyboard.
5. `win_syscon.cpp` displays the console and writes the log file.
6. `framework/KeyInput.cpp` takes events from the `sys` queue and turns them into engine actions.

## Comment status

Not commented yet. Planned first files: `win32/win_main.cpp`, `win32/win_shared.h`, `posix/posix_main.cpp`.
