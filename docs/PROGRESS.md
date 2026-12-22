# Ход работы / Annotation progress

Обновлено после первой партии комментариев. / Updated after the first annotation batch.

## Сделано в первой партии / Batch 1 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Статус |
|---|---|---|
| `neo/TypeInfo` | `TypeInfoGen.h`, `TypeInfoGen.cpp`, `main.cpp` | **весь модуль (3/3)** |
| `neo/cm` | `CollisionModel.h`, `CollisionModel_local.h`, `CollisionModel_contacts.cpp`, `CollisionModel_trace.cpp`, `CollisionModel_debug.cpp` | 5 из 10 файлов |
| `neo/framework` | `KeyInput.h`, `UsercmdGen.h`, `CmdSystem.h`, `BuildDefines.h`, `BuildVersion.h`, `Console.h`, `EventLoop.h`, `Compressor.h`, `Common.h` | 9 файлов |
| `neo/idlib/containers` | `Stack.h`, `Queue.h`, `BinSearch.h`, `PlaneSet.h`, `StrPool.h`, `StrList.h`, `HashTable.h` | 7 файлов |
| `neo/game/physics` | `Force.h`, `Force.cpp`, `Force_Constant.h/.cpp`, `Force_Drag.h/.cpp`, `Force_Spring.h/.cpp`, `Force_Field.h/.cpp`, `Physics.cpp` | 11 файлов |
| `neo/ui` | `GameWindow.h/.cpp`, `FieldWindow.h/.cpp`, `BindWindow.h/.cpp`, `MarkerWindow.h/.cpp` | 8 файлов |

Итого: **43 файла исходников/заголовков** с двуязычными комментариями RU/EN + 20 файлов документации (`README.md` в корне и 19 `.md` в `docs/`).

## Как проверялось / Verification

- Поток кода без комментариев для каждого изменённого C++-файла совпадает с `HEAD` (сравнение токенов/непробельных символов после удаления комментариев). То есть **логика не изменена** — только добавлены комментарии и документация.
- `git diff --check` — без ошибок.
- Сборка оригинального дерева 2011 года не выполнялась: это исходники под Visual Studio 2010/SConstruct, не адаптированные под текущий компилятор; проверка проведена структурным сравнением кода.

## Следующие партии / Next batches

1. `neo/game` — остальные файлы (Player, AI, Entity, Game_local, оружие, триггеры, скрипты, физика тел).
2. `neo/framework` — остальные файлы (FileSystem, DeclManager, CVarSystem, Session, KeyInput.cpp и т. д.).
3. `neo/idlib` — `List.h`, математика, геометрия, `bv`, хеширование.
4. `neo/cm` — оставшиеся 5 файлов (`load`, `contents`, `translate`, `rotate`, `files`).
5. `neo/ui` — остальные окна, `UserInterface`, `DeviceContext`.
6. `neo/renderer`, `neo/sound`, `neo/sys`.
7. `neo/d3xp` (аддон), `neo/tools`, `neo/MayaImport`.
8. Сторонние `neo/curl` и `neo/openal` — по отдельному согласованию.
