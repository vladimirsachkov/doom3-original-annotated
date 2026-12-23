# Туториал 5. Первое изменение кода на C++

**Цель:** пройти весь путь «нашёл место в коде → добавил cvar → изменил поведение → собрал → проверил» на маленьком примере.
**Что нужно:** [туториал 4](04-cvars-and-commands.md); среда для сборки оригинального дерева Doom 3 (в репозитории лежат `neo/doom.sln`, `neo/game.vcxproj`, `SConstruct`).

> **Честно про сборку.** Оригинальное дерево id Software 2011 года рассчитано на Visual Studio 2010 и старый SCons. На современном компиляторе оно, скорее всего, потребует исправлений, которых в этом репозитории намеренно нет — здесь только комментарии и документация. Шаги ниже показывают **что менять в коде**; сам факт успешной сборки проверьте в своей среде.

## 1. Где живёт игровая логика

- `neo/game` собирается в динамическую библиотеку (на Windows x86 — `gamex86.dll`, имя складывается из `"game" + CPUSTRING` в `neo/sys/sys_local.cpp`, `idSysLocal::DLL_GetFileName`). Её загружает движок `DOOM3.exe` при старте (`idCommonLocal::LoadGameDLL()` в `neo/framework/Common.cpp`).
- `idCommonLocal::LoadGameDLL()` ищет DLL так (`idFileSystemLocal::FindDLL()` в `neo/framework/FileSystem.cpp`): сначала **рядом с exe**, затем в `.pk4`, затем в каталогах игры. Для разработки удобнее всего класть свежую DLL рядом с `DOOM3.exe` или в папку мода.
- Вся игровая логика — классы сущностей (`idEntity`, `idPlayer`, `idAI`, ...), физика, скрипты, сохранения — находится в `neo/game`. Аддон `neo/d3xp` — отдельная DLL с похожей структурой.

## 2. Пример: cvar, который включает сообщение при старте карты

Мы добавим cvar `g_myModEnabled` и будем печатать в консоль информацию о карте, когда она загружается. За основу возьмём уже прокомментированный `idWorldspawn::Spawn()` (`neo/game/WorldSpawn.cpp`) — он вызывается ровно один раз при загрузке карты.

### Шаг 1. Объявляем cvar

`neo/game/gamesys/SysCvar.cpp` — добавьте рядом с другими `g_*` (например, после `g_cinematicMaxSkipTime` или в конце блока «change anytime vars»):

```cpp
// [RU] Включает отладочные сообщения моего мода при старте карты.
// [EN] Enables my mod's debug messages when a map starts.
idCVar g_myModEnabled(
    "g_myModEnabled", "0",
    CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
    "my mod: print map info on worldspawn" );
```

`neo/game/gamesys/SysCvar.h` — добавьте `extern`, чтобы cvar был виден в `WorldSpawn.cpp` (тот подключает `Game_local.h`, а тот — `SysCvar.h`):

```cpp
extern idCVar	g_myModEnabled;
```

### Шаг 2. Используем cvar в `idWorldspawn::Spawn()`

Откройте `neo/game/WorldSpawn.cpp` и найдите `void idWorldspawn::Spawn( void )`. Сразу после строки

```cpp
	gameLocal.world = this;
```

добавьте:

```cpp
	// [RU] Отладочный вывод мода: включён ли он и какая гравитация у карты.
	// [EN] Mod debug output: whether it is on and what gravity the map uses.
	if ( g_myModEnabled.GetBool() ) {
		gameLocal.Printf( "my mod active: map gravity = %.1f\n", g_gravity.GetFloat() );
	}
```

Почему это работает:

- `g_gravity` и `g_myModEnabled` — глобальные объекты `idCVar`; их конструкторы срабатывают до `main` и складывают их в цепочку `idCVar::staticVars` (см. `CVarSystem.h` и [туториал 4](04-cvars-and-commands.md)).
- `idGameLocal::Init()` вызывает `idCVar::RegisterStaticVars()`, после чего `.GetBool()` / `.GetFloat()` читают актуальные значения.
- `gameLocal.Printf()` пишет в консоль и в лог так же, как остальные сообщения игры.

### Шаг 3. Собираем и кладём DLL

1. Соберите проект `neo/game.vcxproj` (в составе `neo/doom.sln`) или цель `game` через SCons.
2. Получившийся `gamex86.dll` положите туда, откуда движок её загрузит: рядом с `DOOM3.exe` (удобно для разработки) или в папку мода (поиск идёт по каталогам игры).
3. Запустите игру с модом (`+set fs_game myfirstmod`), загрузите карту.
4. В консоли:
   ```
   g_myModEnabled          // 0 по умолчанию
   g_myModEnabled 1
   map game/d3dm1          // перезапустить карту
   ```
   В консоли должна появиться строка `my mod active: map gravity = 1066.0` (или другое значение, если у `worldspawn` карты задан ключ `gravity`).

## 3. Как применить cvar к реальному поведению

Найти подходящее место проще по имени похожего cvar'а. Проверенные примеры из исходников:

- `neo/game/Player.cpp` — в коде урона по игроку: `float scale = g_damageScale.GetFloat();`.
- `neo/game/Weapon.cpp`, `idWeapon::MuzzleFlashLight()` — проверка вспышки выстрела: `if ( !lightOn && ( !g_muzzleFlash.GetBool() || !muzzleFlash.lightRadius[0] ) )`.
- `neo/game/ai/AI.cpp` — проверка `if ( !g_muzzleFlash.GetBool() )`.
- `neo/game/Game_local.cpp` — `InhibitEntitySpawn()` проверяет `g_skill.GetInteger()` и ключи `not_easy` / `not_medium` / `not_hard` / `not_multiplayer`.

Например, чтобы усилить урон по монстрам своим множителем, найдите в `Player.cpp` место, где считается итоговый урон (там же, где используется `g_damageScale`), и умножьте урон на `g_myModMonsterDamage.GetFloat()` из [туториала 4](04-cvars-and-commands.md). Правило простое: **сначала найдите существующую проверку cvar'а или параметр в `spawnArgs`, потом добавляйте своё минимальное изменение рядом**.

## 4. Сохранения и таблицы типов

- **Добавление cvar или консольной команды** не меняет формат сохранений: сохраняются поля классов, а не глобальные переменные.
- **Если вы добавили новое поле в класс сущности** (например, `int myModCounter;` в `idEntity` или `idPlayer`), это поле должно попасть в таблицы `TypeInfo`, по которым `SaveGame.cpp` сохраняет и восстанавливает объекты. Таблицы генерирует утилита из `neo/TypeInfo` в `neo/game/gamesys/TypeInfo.cpp` (подробности — в `docs/modules/TypeInfo.md`). Без перегенерации таблиц сохранение/загрузка нового поля работать не будет, а старые сохранения могут стать несовместимыми.
- **Новый класс сущности** объявляется через `CLASS_DECLARATION` / `CLASS_PROTOTYPE`, как `idWorldspawn` в `WorldSpawn.cpp`. После этого его имя можно указывать в `spawnclass` (см. [туториал 2](02-entitydefs.md)).

## 5. Как читать незнакомый код Doom 3

1. Начните с `.h`: там состав класса и список методов. Затем откройте нужный метод в `.cpp`.
2. Ищите по ключевым словам: имя cvar'а, строку из `spawnArgs` (`"health"`, `"model"`), имя класса. Поиск по всему `neo/` быстро показывает, где это используется.
3. Смотрите на уже прокомментированные файлы как на образец:
   - `neo/game/WorldSpawn.h` / `.cpp` — простая сущность «мир»;
   - `neo/framework/CVarSystem.h` / `.cpp` — как устроены cvar'ы;
   - `neo/framework/DeclEntityDef.h` / `.cpp` — как разбираются `.def`;
   - `neo/framework/EventLoop.h` / `.cpp` — цикл событий;
   - `neo/framework/Session.h` — сессия и переходы между картами;
   - `neo/game/physics/Force_Field.h` / `.cpp` — пример физической силы.
4. Прежде чем менять поведение «в лоб», проверьте, нельзя ли сделать то же самое через `.def`-ключ или скрипт: так мод проще и совместимее.

## 6. Чек-лист перед тем, как делиться модом

- [ ] Изменения в C++ минимальны и не трогают несвязанный код.
- [ ] Все новые cvar'ы имеют понятные имена, описание и разумные границы.
- [ ] Проверено: `git diff` (если ведёте мод в git) или diff с оригиналом — изменилось только задуманное.
- [ ] Мод протестирован на чистой игре: загрузка карты, сохранение/загрузка (если добавляли поля), выход в меню.
- [ ] Если в моде есть DLL — она собрана под ту же платформу/архитектуру, что и игра (Windows x86 в оригинале).
- [ ] В `README` мода написано, какие файлы куда класть и какие cvar'ы/команды появились.

## 7. Закрепление

1. Куда движок ищет `gamex86.dll` в первую очередь? *(Рядом с исполняемым файлом `DOOM3.exe`.)*
2. Нужно ли вручную регистрировать cvar, объявленный глобально в `SysCvar.cpp`? *(Нет: конструктор добавляет его в `staticVars`, а `RegisterStaticVars()` вызывается в `idGameLocal::Init()`.)*
3. Почему новое поле класса требует внимания к `TypeInfo`? *(По таблицам `TypeInfo` `SaveGame.cpp` сохраняет и загружает поля класса.)*

Вернуться к оглавлению: [`docs/tutorials/README.md`](../README.md).
