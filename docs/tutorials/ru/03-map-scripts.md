# Туториал 3. Скрипты карты: `main`, `call*` и объект `sys`

**Цель:** понять, когда и как Doom 3 запускает скрипты карты, выучить минимальный синтаксис языка Doom 3 Script и научиться вызывать свои функции из `worldspawn`.
**Что нужно:** [туториалы 1](01-game-data-and-mods.md) и [2](02-entitydefs.md).

## 1. Два уровня скриптов

В Doom 3 есть один скриптовый язык и одна «скриптовая программа» (`idProgram`), которая живёт в игровой DLL. В неё попадают:

1. **Общие скрипты игры** — `script/doom_main.script` (константа `SCRIPT_DEFAULT` в `neo/game/Game.h`). Он компилируется один раз при инициализации игры: `program.Startup( SCRIPT_DEFAULT )` в `idGameLocal::Init()`. После загрузки карты запускается его функция `doom_main` (`SCRIPT_DEFAULTFUNC`, см. `idGameLocal::InitScriptForMap()`).
2. **Скрипты конкретной карты.** `idWorldspawn::Spawn()` (`neo/game/WorldSpawn.cpp`) берёт имя карты (`maps/game/d3dm1`), меняет расширение на `.script` и, если файл `maps/game/d3dm1.script` существует, компилирует его. Затем он запускает функцию `main` (если она есть) и все функции из ключей `call*` у `worldspawn`.

Полезная деталь: компилятор скриптов **сам добавляет** в начало каждого компилируемого файла строку `#include "script/doom_defs.script"` (`neo/game/script/Script_Compiler.cpp`). Поэтому константы и перечисления из этого файла (каналы звука, флаги, `SIG_*` и т. п.) доступны в любом скрипте без ручного `#include`.

## 2. Минимальный скрипт карты

Положите рядом с картой файл с тем же именем и расширением `.script`, например карта `maps/myfirstmod/test.map` → скрипт `maps/myfirstmod/test.script`:

```c
// Моя первая карта: приветствие и демонстрация sys-функций
void main() {
    sys.println( "myfirstmod: map script started" );
    thread welcome();
}

// Эта функция выполняется в отдельном потоке и может "спать"
void welcome() {
    sys.wait( 2.0 );                     // 2 секунды
    sys.println( "2 seconds passed" );
    sys.setcvar( "g_skill", "1" );       // меняем cvar как строку
    string s;
    s = sys.getcvar( "g_skill" );        // читаем cvar обратно (тоже строкой)
    sys.println( "g_skill = " + s );
    float r;
    r = sys.random( 10.0 );              // случайное число от 0 до 10
    sys.println( "random = " + r );
}
```

Что здесь важно:

- `main` вызывается `idWorldspawn` в новом потоке (`idThread`), поэтому `sys.wait` в нём тоже допустим.
- `thread welcome();` запускает функцию **асинхронно**, в отдельном потоке (`Script_Compiler.cpp`, префикс `thread`). Без `thread` вызов `welcome()` выполнился бы сразу и `sys.wait` задержал бы уже `main`.
- `sys.println` печатает строку в игровую консоль с переводом строки.
- Все числа в языке — `float` (дробные). Для целых используется `int(x)`.

## 3. Язык Doom 3 Script в двух словах

Компилятор (`neo/game/script/Script_Compiler.cpp`, `idCompiler::CheckType`) знает типы: `float`, `vector`, `entity`, `string`, `boolean`, `void`, `object`, `namespace`, `scriptEvent`.

- Функции объявляются как `void my_func( float arg ) { ... }`; возвращаемое значение — через `return`.
- Есть `if / else`, `while`, `for`, `do ... while`, `break`, `continue`.
- Строки складываются через `+` (`"текст" + "ещё"`, строка + число тоже поддерживается операторами `ADD_SF` / `ADD_FS`).
- Глобальные переменные видны из всех скриптов программы; локальные объявляются внутри функций.
- Векторы: `vector v; v = '1 2 3';` — тройка чисел в одинарных кавычках (так векторы записываются в скриптовом языке).

Скриптовая программа не заменяет C++: она должна знать функции, к которым обращается. Встроенные функции — это **события** `idThread`, зарегистрированные в `CLASS_DECLARATION( idClass, idThread )` (`neo/game/script/Script_Thread.cpp`). Компилятор проверяет через `idThread::Type.RespondsTo(...)`, что вызываемая функция действительно является событием потока (`ParseSysObjectCall`), поэтому вызывать через `sys` можно только их.

## 4. Объект `sys`: шпаргалка по функциям

Имена ниже — это реальные имена событий `idEventDef` из `Script_Thread.cpp`; строка формата задаёт типы аргументов (`f` = float, `s` = string, `e` = entity, третий аргумент конструктора — тип возврата).

| Вызов | Аргументы | Возвращает | Что делает |
|---|---|---|---|
| `sys.println( s )` | строка | — | печатает строку с новой строкой в консоль (`Event_PrintLn`) |
| `sys.print( s )` | строка | — | печатает строку без новой строки (`Event_Print`) |
| `sys.wait( seconds )` | секунды (`float`) | — | усыпляет текущий поток на указанное время (`WaitSec`) |
| `sys.waitFrame()` | — | — | ждёт один кадр |
| `sys.waitFor( ent )` | сущность | — | ждёт, пока сущность не «отпустит» поток (например, монстр в анимации) |
| `sys.getcvar( name )` | имя | строку | читает cvar как строку (`Event_GetCvar`) |
| `sys.setcvar( name, value )` | имя, значение | — | записывает cvar как строку (`Event_SetCvar`) |
| `sys.random( range )` | число | число `0..range` | случайное дробное число (`Event_Random`) |
| `sys.getTime()` | — | секунды | реальное время клиента в секундах (`Event_GetTime`) |
| `sys.spawn( classname )` | имя entityDef | сущность | создаёт сущность через `SpawnEntityDef` (`Event_Spawn`) |
| `sys.setSpawnArg( key, value )` | ключ, значение | — | добавляет spawnarg для следующего `sys.spawn` |
| `sys.copySpawnArgs( ent )` | сущность | — | копирует spawnargs сущности в буфер потока |
| `sys.getEntity( name )` | имя сущности | сущность | находит сущность на карте по имени (`Event_GetEntity`) |
| `sys.trigger( ent )` | сущность | — | активирует сущность (как триггер) |
| `sys.error( text )` / `sys.warning( text )` | строка | — | ошибка (останавливает игру) / предупреждение |
| `sys.say( text )` | строка | — | текст в чат |
| `sys.killthread( name )` | имя потока | — | останавливает поток с указанным именем |

> Полный список событий потока — в верхней части `Script_Thread.cpp` (строки с `idEventDef EV_Thread_...`). Если события нет в этом списке, через `sys.` его вызвать нельзя.

### Пример: создать сущность из скрипта

```c
void spawn_medkit() {
    sys.setSpawnArg( "origin", "128 0 32" );   // spawnargs передаются строками
    entity e;
    e = sys.spawn( "item_medkit" );            // создаёт сущность перед игроком
    sys.println( "medkit entity spawned" );
}
```

- Буфер `spawnArgs` у потока общий: `sys.copySpawnArgs( e )` копирует туда параметры сущности, `sys.setSpawnArg(...)` добавляет/меняет ключ, `sys.spawn(...)` использует накопленное и **очищает** буфер (`Event_Spawn` вызывает `spawnArgs.Clear()`).
- Кроме `sys.spawn`, сущность можно найти по имени: `e = sys.getEntity( "имя_сущности" );` (`Event_GetEntity`); строка, начинающаяся с `*`, трактуется как номер сущности (`*12`).
- `spawn` — просто обёртка над `idGameLocal::SpawnEntityDef`, так что всё из [туториала 2](02-entitydefs.md) работает и здесь.

## 5. Ключи `worldspawn`: `gravity`, `no_stamina`, `call*`

`idWorldspawn::Spawn()` читает из `spawnArgs` мира:

| Ключ | Тип | Что делает |
|---|---|---|
| `gravity` | float | записывает `g_gravity` (по умолчанию `DEFAULT_GRAVITY = 1066`) |
| `no_stamina` | bool (`1`/`0`) | при `1` ставит `pm_stamina` в `0` (адские уровни) |
| `call`, `call1`, `call2`, ... | имя функции | каждая функция запускается отдельным потоком; поиск идёт по **префиксу** `call` (`MatchPrefix( "call" )`) |
| любые другие | — | читаются классами C++ (см. туториал 2) |

Пример ключей `worldspawn` в `.map`:

```
{
"classname" "worldspawn"
"gravity" "600"
"no_stamina" "1"
"call" "my_setup"
}
```

- Функция `main` в скрипте карты запускается **автоматически**, если объявлена.
- Если функция из `call*` не найдена, `idWorldspawn` вызывает `gameLocal.Error( "Function '%s' not found in script for '%s' key on worldspawn" )` — карта не запустится. Проверяйте имена.
- И `main`, и функции из `call*` запускаются через `DelayedStart( 0 )`: они начнут выполняться при ближайшем обновлении потоков, уже после завершения `Spawn()`.

## 6. Перезагрузка скриптов при разработке

Консольная команда `reloadScript` (`neo/game/gamesys/SysCmds.cpp`, `Cmd_ReloadScript_f`) работает так:

1. `gameLocal.MapShutdown()` — выгружает текущую карту (сущности могут ссылаться на старые скриптовые объекты).
2. `gameLocal.program.Startup( SCRIPT_DEFAULT )` — заново компилирует скрипты.
3. `gameLocal.Error( "Exiting map to reload scripts" )` — завершает карту с сообщением, чтобы вы запустили её заново.

То есть это не «горячая» перезагрузка: после `reloadScript` карту нужно открыть снова (`map ...`). Предварительно сохранитесь, если есть что терять.

## 7. Частые ошибки

| Симптом | Причина |
|---|---|
| `Function '...' not found in script for 'call' key on worldspawn` | Опечатка в имени функции или скрипт не там, где ожидает `worldspawn` (`maps/<путь карты>.script`) |
| Ошибка компиляции `Exiting map to reload scripts` после `reloadScript` | В скрипте синтаксическая ошибка; смотрите текст выше в консоли |
| `"..." is not callable as a 'sys' function` | Через `sys.` вызвали обычную скриптовую функцию, а не встроенное событие потока |
| Скрипт ничего не делает | Нет функции `main` и нет ключа `call*`, либо карта не перезапущена после правки |

## 8. Закрепление

1. Откуда `worldspawn` знает, какой скрипт компилировать? *(Из имени карты: `maps/<путь>.script`.)*
2. Чем `welcome();` отличается от `thread welcome();`? *(Первый вызов выполняется сразу в текущем потоке, второй — параллельно в новом.)*
3. Что напечатает `sys.println( "x = " + sys.getcvar( "g_skill" ) );`, если `g_skill` равен 2? *(`x = 2`.)*

Дальше: [Туториал 4. CVar'ы и консольные команды](04-cvars-and-commands.md).
