# Модуль `neo/framework` — каркас движка (RU)

> **EN (short):** `neo/framework` glues everything together: startup, common services (`idCommon`), console, cvars, commands, files/pk4, config/input, declarations (materials, models, sounds), sessions and menus, plus the async network layer in `async/`.

## Что это такое простыми словами

Представь, что `framework` — это **администратор здания** движка. Он не играет в игру и не рисует монстров, но без него никто не запустится:

- читает конфиги и создаёт окно;
- загружает `.pk4`-архивы и находит файлы;
- хранит все настройки (`cvar`) и консольные команды;
- обрабатывает нажатия клавиш и мыши;
- загружает описания ресурсов (`entityDef`, материалы, звуки, модели);
- управляет сессией: главное меню, запуск карты, сохранение/загрузка;
- крутит главный цикл событий.

## Ключевые файлы

| Файл | Что делает простыми словами |
|---|---|
| `Common.h/.cpp` | `idCommon` / `idCommonLocal`: общий объект движка, инициализация и выключение подсистем, вывод в консоль/лог. |
| `EventLoop.h/.cpp` | Главный цикл: получить события ОС → обновить игру → отрисовать кадр. |
| `Console.h/.cpp` | Консоль, которая выезжает по `~`: ввод команд, история, автодополнение. |
| `CmdSystem.h/.cpp` | Реестр консольных команд: `map`, `god`, `spawn`, `bind` и т. д. |
| `CVarSystem.h/.cpp` | Реестр `cvar` — настроек вроде `g_gravity`, `r_mode`, `in_mouse`. |
| `FileSystem.h/.cpp`, `File.h/.cpp`, `Unzip.cpp` | Виртуальная файловая система: ищет файлы в папках и `.pk4`, читает/пишет, распаковывает zip. |
| `KeyInput.h/.cpp` | Преобразование клавиш/мыши в действия движка (`_forward`, `_attack`, …). |
| `UsercmdGen.h/.cpp` | Превращает состояние клавиш в `usercmd_t` — «команду игрока» на один тик. |
| `DeclManager.h/.cpp`, `Decl*.cpp` | Менеджер объявлений (деклараций): материалы, модели, звуки, `entityDef`, таблицы, эффекты. |
| `Session.h/.cpp`, `Session_local.h`, `Session_menu.cpp` | Сессия: главное меню, старт новой игры, загрузка карты, переход между картами, сохранения. |
| `Common.cpp` | Запуск и остановка всего движка, обработка ошибок, системные вызовы. |
| `BuildDefines.h`, `BuildVersion.h` | Настройки сборки и номер версии. |
| `Compressor.h/.cpp` | Упаковка/распаковка данных (используется для сетевых пакетов и демок). |
| `DemoFile.h`, `DemoChecksum.h`, `EditField.h` | Запись/воспроизведение демок, контрольные суммы, поля редактирования. |
| `async/` | Сетевой код (клиент, сервер, каналы сообщений, поиск серверов). В одиночной игре почти не используется, но нужен для мультиплеера. |
| `Licensee.h` | Информация о лицензиате/издателе. |

## Как это работает на примере запуска

1. ОС вызывает `main()` в `neo/sys/win32/win_main.cpp`.
2. Создаётся `idCommonLocal`; он читает `DoomConfig.cfg` (через `CVarSystem`/`CmdSystem`).
3. `FileSystem` сканирует `base/*.pk4`.
4. `DeclManager` загружает описания ресурсов.
5. Запускается `EventLoop`: каждый кадр обрабатывает ввод, вызывает `Session::Frame()`.
6. `Session` решает: показать меню или запустить карту. При запуске карты вызывается `game` DLL.
7. `KeyInput` + `UsercmdGen` превращают нажатия в команды игрока, которые читает `Player.cpp` из `neo/game`.

## Где уже есть двуязычные комментарии

- `neo/framework/KeyInput.h` — события клавиатуры/мыши и преобразование кодов клавиш.
- `neo/framework/UsercmdGen.h` — структуры `usercmd_t`, константы импульсов, интерфейс генератора команд игрока.
- `neo/framework/CmdSystem.h` — интерфейс `idCmdSystem`: регистрация команд, буфер команд, автодополнение аргументов.
- `neo/framework/BuildDefines.h`
- `neo/framework/BuildVersion.h`
- `neo/framework/Console.h`
- `neo/framework/EventLoop.h`
- `neo/framework/Compressor.h`
- `neo/framework/Common.h`

Остальные файлы (`FileSystem.cpp`, `DeclManager.cpp`, `Session.cpp` и др.) — в следующих партиях.
