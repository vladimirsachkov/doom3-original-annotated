# Ход работы / Annotation progress

Обновлено после второй партии комментариев, разделения документации на RU/EN-версии и добавления туториалов для моддеров.
Updated after the second annotation batch, the split of the documentation into RU/EN editions, and the modding tutorials.

## Сделано в первой партии / Batch 1 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Статус |
|---|---|---|
| `neo/TypeInfo` | `TypeInfoGen.h`, `TypeInfoGen.cpp`, `main.cpp` | **весь модуль (3/3)** |
| `neo/cm` | `CollisionModel.h`, `CollisionModel_local.h`, `CollisionModel_contacts.cpp`, `CollisionModel_trace.cpp`, `CollisionModel_debug.cpp` | 5 из 10 файлов |
| `neo/framework` | `KeyInput.h`, `UsercmdGen.h`, `CmdSystem.h`, `BuildDefines.h`, `BuildVersion.h`, `Console.h`, `EventLoop.h`, `Compressor.h`, `Common.h` | 9 файлов |
| `neo/idlib/containers` | `Stack.h`, `Queue.h`, `BinSearch.h`, `PlaneSet.h`, `StrPool.h`, `StrList.h`, `HashTable.h` | 7 файлов |
| `neo/game/physics` | `Force.h`, `Force.cpp`, `Force_Constant.h/.cpp`, `Force_Drag.h/.cpp`, `Force_Spring.h/.cpp`, `Force_Field.h/.cpp`, `Physics.cpp` | 11 файлов |
| `neo/ui` | `GameWindow.h/.cpp`, `FieldWindow.h/.cpp`, `BindWindow.h/.cpp`, `MarkerWindow.h/.cpp` | 8 файлов |

Итого в первой партии: **43 файла исходников/заголовков**.

## Сделано во второй партии / Batch 2 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/game` | `WorldSpawn.h`, `WorldSpawn.cpp` | сущность «мир»: гравитация карты, `no_stamina`, запуск скрипта карты и функций из `call*` |
| `neo/framework` | `CVarSystem.h`, `CVarSystem.cpp` | система cvar: флаги, регистрация, команды `set`/`reset`/`listCvars`, запись в конфиг |
| `neo/framework` | `CmdSystem.cpp` | реализация консольных команд: связный список, буфер команд, разбор токенов, встроенные команды, автодополнение |
| `neo/framework` | `DeclEntityDef.h`, `DeclEntityDef.cpp` | разбор `entityDef`: пары ключ/значение, `classname`, наследование `inherit*` |
| `neo/framework` | `EventLoop.cpp` | реализация цикла событий ОС: очередь событий, `PushEvent`, журнал `com_journal` |
| `neo/framework` | `Session.h` | интерфейс сессии: меню, карты, окна сообщений, демки, CD-ключи |
| `neo/framework` | `DemoFile.h`, `DemoFile.cpp` | запись и чтение демок (сжатие, контроль целостности, проигрывание) |
| `neo/framework` | `Console.cpp` | реализация консоли: кольцевой буфер строк (символ + цвет), поле ввода с историей, отрисовка панели/подсказки, передача команд в `CmdSystem` |
| `neo/framework` | `KeyInput.cpp` | реализация слоя ввода: таблица имён клавиш, привязки, кэш действий `usercmd`, детектор читов, команды `bind`/`unbind` |
| `neo/framework` | `UsercmdGen.cpp` | генератор команд игрока: асинхронный опрос клавиатуры/мыши/джойстика, кольцевой буфер `usercmd_t`, движение/кнопки/импульсы |
| `neo/cm` | `CollisionModel_contents.cpp` | проверка содержимого: точка, рёбра, вершины, полигоны и модель трассировки против брашей/полигонов |
| `neo/cm` | `CollisionModel_files.cpp` | чтение/запись `.cm`-файлов моделей столкновений, кэширование и подсчёт памяти |

Итого во второй партии: **16 файлов**. Всего: **59 файлов исходников/заголовков** с двуязычными комментариями RU/EN.

## Сделано в третьей партии / Batch 3 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/framework` | `File.h`, `File.cpp` | файловые потоки `idFile`: чтение/запись в память, сетевые сообщения, настоящие файлы ОС и записи из `.pk4`, переносимые типизированные `Read*`/`Write*` (little-endian) |
| `neo/framework` | `EditField.h`, `EditField.cpp` | поле ввода одной строки: буфер, курсор, прокрутка, вставка из буфера обмена, автодополнение команд и cvar по Tab, отрисовка мигающего курсора |
| `neo/framework` | `DeclManager.h` | интерфейс менеджера деклараций: типы `declType_t`, регистрация типов и папок, поиск/перезагрузка деклараций, `list*`/`print*`, гарантии стабильности указателей |
| `neo/framework` | `Unzip.h` | API распаковки ZIP-архивов (`.pk4`): структуры архива и записи, `unzOpen`/`unzGoToNextFile`/`unzOpenCurrentFile`/`unzReadCurrentFile`, коды ошибок `UNZ_*` |
| `neo/framework` | `FileSystem.h` | интерфейс виртуальной файловой системы: пути `fs_*`, поиск в папках и `.pk4`, моды (`fs_game`), чтение/запись/удаление, режим `pure`, список карт |
| `neo/framework` | `DeclTable.h`, `DeclTable.cpp` | декларация `table`: кривая из чисел, `snap`/`clamp`, линейная интерполяция с зацикливанием или ограничением |
| `neo/framework` | `DeclSkin.h`, `DeclSkin.cpp` | декларация `skin`: список замен материалов, шаблон `*`, `RemapShaderBySkin`, связи с моделями для редактора |

Итого в третьей партии: **11 файлов**. Всего: **70 файлов исходников/заголовков** с двуязычными комментариями RU/EN.

## Сделано в четвёртой партии / Batch 4 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/game/physics` | `Physics.h`, `Physics_Base.h`, `Physics_Base.cpp` | базовый интерфейс `idPhysics` и `idPhysics_Base`: гравитация, контакты, маска/содержимое, сохранение и восстановление, отладочная отрисовка скорости |
| `neo/game/physics` | `Physics_Actor.h`, `Physics_Actor.cpp` | физика актёров: клип-модель, опора/пол, движение скольжением, подъём по ступеням, трение и уклон |
| `neo/game/physics` | `Physics_Monster.h`, `Physics_Monster.cpp` | физика монстров: состояния `MM_*`, ходьба и падение, проверка пола и слишком крутого уклона |
| `neo/game/physics` | `Physics_Static.h`, `Physics_Static.cpp` | статичная физика: одна неподвижная клип-модель, содержимое/маска, сохранение/восстановление |
| `neo/game/physics` | `Physics_StaticMulti.h`, `Physics_StaticMulti.cpp` | несколько статичных клип-моделей у одной сущности: трассировка и контакты по всем моделям |
| `neo/game/physics` | `Push.h` | интерфейс `idPush`: флаги `PUSHFL_*`, расталкивание сущностей движущимся объектом, сохранение и откат позиций |

Итого в четвёртой партии: **12 файлов**. Всего: **82 файла исходников/заголовков** с двуязычными комментариями RU/EN.

## Сделано в пятой партии / Batch 5 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/game/physics` | `Physics_Parametric.h`, `Physics_Parametric.cpp` | параметрическая физика: положение по экстраполяции/интерполяции/сплайну, привязка к мастеру, толкание, снапшоты (платформы и движущиеся объекты) |
| `neo/game/physics` | `Physics_RigidBody.h`, `Physics_RigidBody.cpp` | твёрдое тело: масса, тензор инерции, скорости, силы/импульсы, контакты, ODE-подобная симуляция и квантование снапшотов |
| `neo/game/physics` | `Clip.h`, `Clip.cpp` | обёртка над `cm`: `idClip` и `idClipModel`, трассировка `Translation`/`Rotation`, контакты, содержимое и маски, кэш моделей |
| `neo/game/physics` | `Push.cpp` | реализация `idPush`: классическое расталкивание сущностей и отключённая экспериментальная ветка `NEW_PUSH` |
| `neo/game/physics` | `Physics_Player.h`, `Physics_Player.cpp` | физика игрока: режимы `PM_*` (ходьба, бег, присед, прыжок, полёт, вода, лестница, noclip), скольжение по стенам, ступени, гравитация |

Итого в пятой партии: **9 файлов**. Всего: **91 файл исходников/заголовков** с двуязычными комментариями RU/EN.

## Сделано в шестой партии / Batch 6 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/game/physics` | `Physics_AF.h`, `Physics_AF.cpp` | физика сочленённых фигур (`idPhysics_AF`, AF = Articulated Figure, ragdoll): тела `idAFBody`, ограничения-суставы (шарнир, шар в гнезде, универсальный, скользящий, пружина, контакт, конус/пирамида, подвеска), деревья тел `idAFTree`, решатель LCP/ODE, трение, покой, сохранение и снапшоты |

Итого в шестой партии: **2 файла**. Всего: **93 файла исходников/заголовков** с двуязычными комментариями RU/EN.

## Сделано в седьмой партии / Batch 7 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/cm` | `CollisionModel_load.cpp`, `CollisionModel_translate.cpp`, `CollisionModel_rotate.cpp` | загрузка коллизионных моделей (`.cm` из `dmap`, `idTraceModel`, построение деревьев) и два главных геометрических запроса: поступательное перемещение (`Translation`) и вращение (`Rotation`) с поиском первого контакта по полигонам и рёбрам |

Итого в седьмой партии: **3 файла**. Всего: **96 файлов исходников/заголовков** с двуязычными комментариями RU/EN. Модуль `neo/cm` прокомментирован полностью (10 из 10 файлов).

## Сделано в восьмой партии / Batch 8 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/game` (заголовки) | `Camera.h`, `Light.h`, `PlayerView.h`, `Pvs.h`, `Fx.h`, `SmokeParticles.h`, `SecurityCamera.h`, `Sound.h`, `EndLevel.h`, `PlayerIcon.h`, `GameEdit.h`, `Moveable.h`, `Item.h`, `Game.h`, `Mover.h`, `Trigger.h`, `Target.h` | интерфейсы камер, света, вида игрока, PVS, эффектов, дыма, камер наблюдения, звука, концовки уровня, иконок игрока, редактора игры, движимых объектов, предметов, главного игрового объекта, лифтов/платформ, триггеров и целей |
| `neo/game` (реализации) | `Camera.cpp`, `Fx.cpp`, `PlayerView.cpp`, `SmokeParticles.cpp`, `SecurityCamera.cpp`, `Sound.cpp`, `Light.cpp`, `Pvs.cpp`, `EndLevel.cpp`, `PlayerIcon.cpp`, `gamesys/SysCvar.h/.cpp`, `gamesys/SaveGame.h`, `gamesys/Class.h`, `gamesys/TypeInfo.cpp` | камера и её анимация, эффекты и дым, вид и тряска игрока, камеры наблюдения, звук, свет (мерцание/поломка/сеть), PVS (видимость областей), концовка уровня, иконки игрока, все cvars игры, сериализация сохранений, система классов и рефлексия типов |
| `neo/game/gamesys` | `DebugGraph.h/.cpp`, `Event.h`, `NoGameTypeInfo.h`, `SysCmds.h`, `TypeInfo.h` | отладочный граф, события, заглушка таблицы типов, объявления консольных команд и дескриптор типа |
| `neo/ui` | `ChoiceWindow.h`, `EditWindow.h`, `ListGUI.h`, `ListGUILocal.h`, `ListWindow.h`, `RenderWindow.h`, `SliderWindow.h`, `Winvar.cpp`, `Rectangle.h` | окна выбора, редактирования, списков и ползунков, рендер-окно, переменные GUI и геометрия прямоугольника |

Итого в восьмой партии: **47 файлов**. Всего: **143 файла исходников/заголовков** с двуязычными комментариями RU/EN. Модуль `neo/game` прокомментирован на 74 из 135 файлов, `neo/ui` — на 17 из 44.

## Сделано в девятой партии / Batch 9 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/game` | `IK.h`, `IK.cpp`, `AF.h`, `AF.cpp` | инверсная кинематика (двухкостный решатель, ходьба с подгонкой ступней под пол, дотягивание рукой) и контроллер сочленённой фигуры `idAF`: загрузка `.af`, связывание тел со скелетом, старт/остановка ragdoll, сохранение и восстановление, привязка к другим сущностям |

Итого в девятой партии: **4 файла**. Всего: **147 файлов исходников/заголовков** с двуязычными комментариями RU/EN. Модуль `neo/game` прокомментирован на 78 из 135 файлов.
## Десятая партия / Batch 10 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/game/gamesys` | `Event.cpp` | система событий: `idEvent`, `idEventDef`, распакованные аргументы, очередь, сохранение/восстановление |

Итого в десятой партии: **1 файл**. Всего: **148 файлов исходников/заголовков** с двуязычными комментариями RU/EN. Модуль `neo/game` прокомментирован на 79 из 135 файлов.
## Одиннадцатая партия / Batch 11 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Что это простыми словами |
|---|---|---|
| `neo/game` | `Entity.h` | базовый класс игровой сущности `idEntity` и анимируемой сущности `idAnimatedEntity`: флаги,PVS, привязка, спавн,Damage, физика, события,GUI и сохранение |

Итого в одиннадцатии партии: **1 файл**. Всего: **149 файлов исходников/заголовков** с двуязычными комментариями RU/EN. Модуль `neo/game` прокомментирован на 80 из 135 файлов.






- Документация разделена на две самостоятельные языковые версии: **русскую** (`docs/ru/`, оглавление `docs/ru/README.md`, учебники по модулям в `docs/ru/modules/`) и **английскую** (`docs/en/`, оглавление `docs/en/README.md`, учебники в `docs/en/modules/`). Общие документы (`README.md` в корне, `docs/README.md`, `docs/PROGRESS.md`, `docs/COMMENTING_GUIDE.md`) двуязычные; комментарии в коде `neo/` — двуязычные `[EN]`/`[RU]`.
- Добавлены **туториалы для моддеров в двух версиях** с одинаковым набором тем:
  - `docs/tutorials/README.md` — общее оглавление;
  - `docs/tutorials/ru/README.md` + `01–05` — русская версия;
  - `docs/tutorials/en/README.md` + `01–05` — английская версия.
- Темы уроков: данные игры и папка мода (`.pk4`, `fs_game`); `entityDef` и спавн сущностей; скрипты карты (`main`, `call*`, объект `sys`); cvar'ы и консольные команды (добавление своих); первое изменение кода на C++.

## Как проверялось / Verification

- Скрипт [`docs/tools/verify_comments.py`](tools/verify_comments.py) удаляет комментарии (не затрагивая строки и символьные литералы) и пробелы из файла в рабочей копии и из того же файла в `HEAD`, затем сравнивает поток токенов. Запуск: `python docs/tools/verify_comments.py` (все изменённые `.h/.cpp`) или с перечнем файлов.
- Для каждого изменённого C++-файла поток кода совпадает с `HEAD`: добавлены только комментарии, UTF-8 BOM и переводы строк; логика не изменена.
- `git diff --check` — без ошибок.
- Сборка оригинального дерева 2011 года не выполнялась (Visual Studio 2010 / SCons, не адаптировано под современный компилятор); проверка проведена структурным сравнением кода. Туториалы не проверялись запуском в игре: игровых данных (`.pk4`) в репозитории нет, все утверждения о движке сверены с исходниками.

## Следующие партии / Next batches

1. `neo/game` — остальные файлы (Player, AI, Entity, Game_local, оружие, триггеры, скрипты).
2. `neo/framework` — остальные файлы (FileSystem.cpp, DeclManager.cpp, Session.cpp, Session_menu.cpp и т. д.).
3. `neo/idlib` — `List.h`, математика, геометрия, `bv`, хеширование.
4. `neo/ui` — остальные окна, `UserInterface`, `DeviceContext`.
5. `neo/renderer`, `neo/sound`, `neo/sys`.
6. `neo/d3xp` (аддон), `neo/tools`, `neo/MayaImport`.
7. Сторонние `neo/curl` и `neo/openal` — по отдельному согласованию.

