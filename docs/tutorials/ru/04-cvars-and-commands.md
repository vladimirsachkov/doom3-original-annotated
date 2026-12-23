# Туториал 4. CVar'ы и консольные команды

**Цель:** научиться пользоваться консолью Doom 3, понимать cvar'ы и их флаги, добавлять свои cvar'ы и команды в игру (`neo/game`).
**Что нужно:** [туториалы 1](01-game-data-and-mods.md)–[3](03-map-scripts.md); для второй половины урока — умение собирать `neo/game` (см. [туториал 5](05-first-cpp-mod.md)).

## 1. Консоль и два вида «команд»

В Doom 3 есть **консольные команды** (действия: `map`, `god`, `spawn`, `reloadDecls`) и **cvar'ы** (переменные-настройки: `g_gravity`, `g_skill`, `sensitivity`). И те и другие вводятся в одной консоли (`~`), но устроены по-разному:

- Команда — это зарегистрированная функция C++ (`cmdFunction_t`). Команды складываются в один связный список (`commandDef_t` в `neo/framework/CmdSystem.cpp`).
- Cvar — это именованное значение с флагами. Если первый токен строки не совпал ни с одной командой, командная система передаёт его в `cvarSystem->Command( args )` (`CmdSystem.cpp`, `ExecuteTokenizedString`), и cvar'ы обрабатывают его сами.

Способы работы с cvar из консоли (из шапки `neo/framework/CVarSystem.h`):

```
g_gravity          // напечатать текущее значение
g_gravity 800      // установить значение, если cvar существует
set g_gravity 800  // то же самое, но cvar будет создан, если его ещё нет
```

Имена cvar и команд **не должны совпадать** — иначе консоль стала бы неоднозначной (это прямо сказано в `CVarSystem.h`).

## 2. Встроенные консольные команды движка

В `idCmdSystemLocal::Init()` (`neo/framework/CmdSystem.cpp`) регистрируются базовые команды:

| Команда | Что делает |
|---|---|
| `listCmds` | список всех команд (`listSystemCmds`, `listRendererCmds`, `listSoundCmds`, `listGameCmds`, `listToolCmds` — по категориям) |
| `exec <файл>` | выполнить конфиг-файл; если расширение не указано, добавляется `.cfg` |
| `vstr <cvar>` | вставить текущее значение cvar'а как текст команды |
| `echo <текст>` | напечатать текст |
| `parse <строка>` | показать, как строка разбивается на аргументы |
| `wait [кадры]` | отложить остаток буферизованных команд на указанное число кадров |

Полезно помнить про флаги команд (`cmdFlags_t` в `neo/framework/CmdSystem.h`): `CMD_FL_CHEAT`, `CMD_FL_SYSTEM`, `CMD_FL_RENDERER`, `CMD_FL_SOUND`, `CMD_FL_GAME`, `CMD_FL_TOOL`. В `ExecuteTokenizedString` команда с флагом `CMD_FL_CHEAT` или `CMD_FL_TOOL` в мультиплеере не выполняется, если не включён `net_allowCheats`.

## 3. Полезные игровые команды для моддера

Зарегистрированы в `idGameLocal::InitConsoleCommands()` (`neo/game/gamesys/SysCmds.cpp`):

| Команда | Назначение |
|---|---|
| `listEntities` / `listActiveEntities` | список всех / активных сущностей (номер, entityDef, класс, имя) |
| `listSpawnArgs <имя>` | все spawnargs сущности |
| `listMonsters` | список монстров |
| `listClasses`, `listTypeInfo`, `game_memory` | классы игры и таблицы типов |
| `spawn <classname> [ключ значение ...]` | создать сущность перед игроком |
| `remove <имя>`, `damage <имя> <урон>`, `teleport <имя>`, `trigger <имя>` | управление сущностями |
| `give <что-нибудь>`, `god`, `notarget`, `noclip`, `kill` | классические читы |
| `where`, `getviewpos`, `setviewpos x y z [pitch yaw roll]` | позиция и поворот камеры |
| `reloadDecls`, `reloadScript`, `reloadanims` | перезагрузка деклараций / скриптов / анимаций |
| `listEntityDefs`, `printEntityDef <имя>` | список и печать `entityDef` (регистрируются в `DeclManager.cpp`) |
| `testModel`, `testFx`, `testLight`, `testAnim` | тестирование моделей, эффектов, света, анимаций |

Почти все «игровые» команды имеют флаг `CMD_FL_GAME`. Часть — ещё и `CMD_FL_CHEAT` (см. `CheatsOk()` в `Game_local.cpp`: в мультиплеере нужен `net_allowCheats`, в одиночной игре достаточно быть живым или иметь `developer 1`).

## 4. Флаги cvar'ов

Определены в `cvarFlags_t` (`neo/framework/CVarSystem.h`):

| Флаг | Значение |
|---|---|
| `CVAR_BOOL` / `CVAR_INTEGER` / `CVAR_FLOAT` | тип значения; без них cvar считается строковым |
| `CVAR_SYSTEM` / `CVAR_RENDERER` / `CVAR_SOUND` / `CVAR_GUI` / `CVAR_GAME` / `CVAR_TOOL` | подсистема-владелец (по ней работают списки и фильтры) |
| `CVAR_USERINFO` | значение локального игрока, передаётся на серверы и доступно меню (`ui_name`, `ui_skin`) |
| `CVAR_SERVERINFO` | значение сервера, передаётся клиентам и доступно меню (`si_*`, `fs_game`) |
| `CVAR_NETWORKSYNC` | сервер синхронизирует значение клиентам |
| `CVAR_STATIC` | cvar объявлен в C++, а не создан пользователем (выставляется автоматически в `idCVar::Init`) |
| `CVAR_CHEAT` / `CVAR_NOCHEAT` | явная пометка «чит» / «не чит» |
| `CVAR_INIT` | можно задать только при запуске из командной строки |
| `CVAR_ROM` | только чтение для пользователя (движок может менять) |
| `CVAR_ARCHIVE` | сохраняется в конфиг игрока (`DoomConfig.cfg`) |
| `CVAR_MODIFIED` | значение менялось после регистрации |

Правило из `CVarSystem.h`: cvar считается читом, **если** у него не стоит ни один из флагов `CVAR_NOCHEAT`, `CVAR_INIT`, `CVAR_ROM`, `CVAR_ARCHIVE`, `CVAR_USERINFO`, `CVAR_SERVERINFO`, `CVAR_NETWORKSYNC`.

Примеры реальных игровых cvar'ов (`neo/game/gamesys/SysCvar.cpp`):

| Cvar | По умолчанию | Флаги | Смысл |
|---|---|---|---|
| `g_gravity` | `1066` (`DEFAULT_GRAVITY_STRING`) | `CVAR_GAME \| CVAR_FLOAT` | гравитация (переопределяется ключом `gravity` у `worldspawn`) |
| `g_skill` | `1` | `CVAR_GAME \| CVAR_INTEGER` | сложность |
| `g_monsters` | `1` | `CVAR_GAME \| CVAR_BOOL` | включены ли монстры |
| `g_damageScale` | `1` | `CVAR_GAME \| CVAR_FLOAT \| CVAR_ARCHIVE` | множитель урона по игроку |
| `g_armorProtection` | `0.3` | `CVAR_GAME \| CVAR_FLOAT \| CVAR_ARCHIVE` | доля урона, которую принимает броня |
| `g_knockback` | `1000` | `CVAR_GAME \| CVAR_INTEGER` | сила отбрасывания |
| `g_muzzleFlash` | `1` | `CVAR_GAME \| CVAR_ARCHIVE \| CVAR_BOOL` | вспышка выстрела |
| `g_nightmare` | `0` | `CVAR_GAME \| CVAR_ARCHIVE \| CVAR_BOOL` | разрешён ли Nightmare |

## 5. Добавляем свой cvar в игру

Пример (в репозитории **не применён** — это задание для вашего мода с изменением C++).

**Шаг 1.** В `neo/game/gamesys/SysCvar.cpp` добавьте объявление рядом с остальными `g_*`:

```cpp
// [RU] Мой модификатор: множитель урона по монстрам (1.0 = как в оригинале).
// [EN] My tweak: damage multiplier against monsters (1.0 = original behavior).
idCVar g_myModMonsterDamage(
    "g_myModMonsterDamage", "1.0",
    CVAR_GAME | CVAR_FLOAT | CVAR_ARCHIVE,
    "my mod: damage multiplier against monsters", 0.1f, 10.0f );
```

**Шаг 2.** В `neo/game/gamesys/SysCvar.h` добавьте extern-объявление (чтобы cvar был виден из других файлов игры):

```cpp
extern idCVar	g_myModMonsterDamage;
```

**Шаг 3.** Используйте cvar в коде:

```cpp
float scale;
scale = g_myModMonsterDamage.GetFloat();
```

Почему регистрация вручную не нужна: глобальный объект `idCVar` создаётся до входа в `main`, его конструктор вызывает `idCVar::Init()`, и объект попадает в цепочку `idCVar::staticVars` (`CVarSystem.h`). Игровая DLL определяет собственную копию этой цепочки (`idCVar * idCVar::staticVars = NULL;` в `Game_local.cpp`) и при инициализации игры вызывает `idCVar::RegisterStaticVars()` (`idGameLocal::Init()`), после чего все статические cvar'ы регистрируются в `cvarSystem`.

Что важно помнить:

- **Имя и строки — литералы.** Конструктор `idCVar` хранит только указатели на строки, поэтому `name`, `value`, `description` должны быть строковыми литералами или жить вечно (не передавайте результат `va()`).
- **Имя не должно совпадать** с именем консольной команды.
- **Числовые границы** (`0.1f`, `10.0f`) проверяются при разборе значения движком (`idInternalCVar::UpdateValue`), поэтому выйти за диапазон из консоли не получится.
- **`CVAR_ARCHIVE`** означает, что значение сохранится в конфиг игрока и переживёт перезапуск. Если хотите сбрасывать значение к дефолту при каждом старте — флаг не ставьте.

## 6. Добавляем свою консольную команду

Команда — это функция с сигнатурой `void MyCommand_f( const idCmdArgs &args )`, зарегистрированная через `cmdSystem->AddCommand(...)`.

Пример для игровой DLL:

```cpp
// [RU] /my_hello [текст...] — печатает приветствие и все переданные слова.
// [EN] /my_hello [text...] — prints a greeting and every passed word.
static void Cmd_MyHello_f( const idCmdArgs &args ) {
    int i;

    gameLocal.Printf( "my_hello: argc = %d\n", args.Argc() );   // [RU] всего аргументов, включая имя команды
    for ( i = 1; i < args.Argc(); i++ ) {
        gameLocal.Printf( "  arg %d: '%s'\n", i, args.Argv( i ) );
    }
}
```

Регистрация — в `idGameLocal::InitConsoleCommands()` (`neo/game/gamesys/SysCmds.cpp`), рядом с остальными `cmdSystem->AddCommand`:

```cpp
cmdSystem->AddCommand( "my_hello", Cmd_MyHello_f, CMD_FL_GAME, "prints a greeting and its arguments" );
```

Детали:

- `args.Argv( 0 )` — имя команды, `args.Argv( 1 )` — первый аргумент; `Argv()` никогда не возвращает `NULL` (для несуществующего аргумента вернёт `""`), `args.Argc()` — количество токенов.
- `args.Args( 1, -1 )` возвращает одной строкой всё начиная с первого аргумента.
- Для команд **движка** (доступных без загрузки `gamex86.dll`, например в главном меню) `AddCommand` вызывается в `idCmdSystemLocal::Init()` (`CmdSystem.cpp`) или в `idSessionLocal::Init()` (`Session.cpp`). Такие команды требуют пересборки движка (`DOOM3.exe`), а не только игровой DLL.
- Если команда должна быть недоступна в мультиплеере без разрешения — добавьте флаг `CMD_FL_CHEAT`.
- Для автодополнения аргументов в `AddCommand` можно передать последний параметр `argCompletion`, например `idCmdSystem::ArgCompletion_MapName`.

## 7. Проверяем в игре

1. Соберите игру, запустите карту (`map game/d3dm1`).
2. Откройте консоль и проверьте:
   ```
   listCmds                 // есть ли my_hello?
   my_hello привет мир      // вывод: argc = 3 и два аргумента
   g_myModMonsterDamage     // должно напечататься 1.0 (или значение из вашего конфига)
   g_myModMonsterDamage 2   // установить значение
   ```
3. Если команда не найдена — проверьте, что она добавлена именно в `idGameLocal::InitConsoleCommands()` (а не в функцию, которая не вызывается), и что DLL действительно пересобрана и лежит там, откуда её грузит игра.
4. Если cvar «неизвестен» — проверьте имя (регистр в консоли обычно не важен, но буквы должны совпадать) и что объект объявлен глобально (не внутри функции).

## 8. Закрепление

1. Чем cvar отличается от консольной команды? *(cvar — значение с флагами, команда — функция-обработчик.)*
2. Где регистрируются статические cvar'ы игры? *(`idCVar::RegisterStaticVars()` в `idGameLocal::Init()`.)*
3. Какой флаг нужен, чтобы значение cvar'а сохранялось в конфиг? *(`CVAR_ARCHIVE`.)*
4. Где регистрируются команды игры? *(`idGameLocal::InitConsoleCommands()` в `SysCmds.cpp`.)*

Дальше: [Туториал 5. Первое изменение кода на C++](05-first-cpp-mod.md).
