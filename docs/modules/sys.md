# Модуль `neo/sys` — системный слой и платформы (RU)

> **EN (short):** `neo/sys` is the platform abstraction: entry point, window/OpenGL context creation, OS input, timers, threads, filesystem calls, dynamic libraries, console/log output for Windows, Linux, macOS and stub builds.

## Что это такое простыми словами

`sys` — это «переводчик» между движком и операционной системой. Всё, что зависит от Windows/Linux/macOS, спрятано здесь:

- создать окно и OpenGL-контекст;
- получать события клавиатуры/мыши;
- загружать DLL/`.so`;
- запускать потоки и мьютексы;
- узнавать время и путь к исполняемому файлу;
- читать/писать файлы и папки.

## Структура

| Папка/файл | Что делает простыми словами |
|---|---|
| `win32/` | Реализация для Windows: `win_main.cpp` (точка входа `WinMain`), `win_wndproc.cpp` (окно и сообщения), `win_input.cpp` (клавиатура/мышь), `win_glimp.cpp` (OpenGL-контекст), `win_syscon.cpp` (консоль), `win_cpu.cpp`, `win_shared.cpp`, `win_thread.cpp`, `win_net.cpp` и т. д. |
| `posix/` | Общий POSIX-слой для Linux/macOS: главный цикл, ввод, потоки, файлы, сеть. |
| `linux/` | Linux-специфика: `glimp.cpp` (GLX), `sound.cpp` (ALSA/OSS), `dedicated.cpp`, `main.cpp`. |
| `osx/` | macOS-специфика: окно, контроллер, таймеры, звук, выбор монитора. |
| `stub/` | Заглушки для платформ/режимов, где часть функций не нужна. |
| `gllog/` | Обёртка для логирования вызовов OpenGL (отладка). |
| `scons/` | Скрипты/файлы сборки SCons. |

## Как это работает на примере

1. Пользователь запускает `DOOM3.exe`.
2. `win_main.cpp` вызывает `WinMain` → `main`.
3. `neo/framework/Common.cpp` создаёт `idCommonLocal`.
4. `sys/win32/win_glimp.cpp` создаёт окно и OpenGL-контекст, `win_input.cpp` — DirectInput/мышь/клавиатуру.
5. `win_syscon.cpp` выводит консоль и пишет лог-файл.
6. `framework/KeyInput.cpp` забирает события из очереди `sys` и превращает их в действия движка.

## Статус комментариев

Пока не комментировался. Планируемые первые файлы: `win32/win_main.cpp`, `win32/win_shared.h`, `posix/posix_main.cpp`.
