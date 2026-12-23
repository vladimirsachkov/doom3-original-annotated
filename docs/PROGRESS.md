# Ход работы / Annotation progress

Обновлено 23.12.2026, после оформления отдельного русского и английского изданий документации. / Updated 2026-12-23 after splitting the documentation into separate Russian and English editions.

## Структура документации / Documentation layout

- **Учебники для начинающих — две отдельные версии:**
  - русская: [`ru/README.md`](ru/README.md), учебники в `docs/ru/modules/*.md`;
  - английская: [`en/README.md`](en/README.md), учебники в `docs/en/modules/*.md`.
- **Комментарии в исходниках `neo/` — двуязычные:** каждая новая мысль помечена `[EN]` и `[RU]`, у функций описаны все `@param` и `@return`.
- **Общие документы** (двуязычные): [`PROGRESS.md`](PROGRESS.md), [`COMMENTING_GUIDE.md`](COMMENTING_GUIDE.md), [`tools/verify_comments.py`](tools/verify_comments.py).
- Недавний коммит `9d98e20` перенёс учебники в `docs/ru/modules/` и убрал из русских файлов англоязычные вставки, чтобы русская версия была самостоятельной; английские файлы — полный перевод, а не короткая выжимка.

## Сделано в первой партии / Batch 1 (done)

| Модуль / Module | Прокомментированные файлы / Annotated files | Статус / Status |
|---|---|---|
| `neo/TypeInfo` | `TypeInfoGen.h`, `TypeInfoGen.cpp`, `main.cpp` | **весь модуль (3/3)** / **whole module (3/3)** |
| `neo/cm` | `CollisionModel.h`, `CollisionModel_local.h`, `CollisionModel_contacts.cpp`, `CollisionModel_trace.cpp`, `CollisionModel_debug.cpp` | 5 из 10 файлов / 5 of 10 files |
| `neo/framework` | `KeyInput.h`, `UsercmdGen.h`, `CmdSystem.h`, `BuildDefines.h`, `BuildVersion.h`, `Console.h`, `EventLoop.h`, `Compressor.h`, `Common.h` | 9 файлов / 9 files |
| `neo/idlib/containers` | `Stack.h`, `Queue.h`, `BinSearch.h`, `PlaneSet.h`, `StrPool.h`, `StrList.h`, `HashTable.h` | 7 файлов / 7 files |
| `neo/game/physics` | `Force.h`, `Force.cpp`, `Force_Constant.h/.cpp`, `Force_Drag.h/.cpp`, `Force_Spring.h/.cpp`, `Force_Field.h/.cpp`, `Physics.cpp` | 11 файлов / 11 files |
| `neo/ui` | `GameWindow.h/.cpp`, `FieldWindow.h/.cpp`, `BindWindow.h/.cpp`, `MarkerWindow.h/.cpp` | 8 файлов / 8 files |

Итого: **43 файла исходников/заголовков** с двуязычными комментариями RU/EN. Документация: главный `README.md`, `docs/README.md`, `docs/PROGRESS.md`, `docs/COMMENTING_GUIDE.md`, русское издание (`docs/ru/README.md` + 16 учебников в `docs/ru/modules/`), английское издание (`docs/en/README.md` + 16 учебников в `docs/en/modules/`) и скрипт проверки `docs/tools/verify_comments.py`.

43 source/header files annotated with bilingual RU/EN comments. Documentation: root `README.md`, `docs/README.md`, `docs/PROGRESS.md`, `docs/COMMENTING_GUIDE.md`, a Russian edition (`docs/ru/README.md` + 16 guides in `docs/ru/modules/`), an English edition (`docs/en/README.md` + 16 guides in `docs/en/modules/`), and the verification script `docs/tools/verify_comments.py`.

## Как проверялось / Verification

- **Код не изменён**: поток кода без комментариев для каждого изменённого C++-файла совпадает с ревизией `HEAD` (и с исходным baseline `a9c49da`). Проверка: `python docs/tools/verify_comments.py` (токены кода; строки и символьные литералы не путаются с комментариями) и `git diff --check`.
- **Кодировка и переводы строк**: изменённые C++/H-файлы сохраняются в UTF-8 с BOM и CRLF, чтобы MSVC корректно читал кириллицу.
- **Сборка оригинального дерева 2011 года не выполнялась**: это исходники под Visual Studio 2010/SConstruct, не адаптированные под современный компилятор; проверка проведена структурным сравнением кода.

## Следующие партии / Next batches

1. `neo/game` — остальные файлы (Player, AI, Entity, Game_local, оружие, триггеры, скрипты, физика тел).
2. `neo/framework` — остальные файлы (FileSystem, DeclManager, CVarSystem, Session, KeyInput.cpp и т. д.).
3. `neo/idlib` — `List.h`, математика, геометрия, `bv`, хеширование.
4. `neo/cm` — оставшиеся 5 файлов (`load`, `contents`, `translate`, `rotate`, `files`).
5. `neo/ui` — остальные окна, `UserInterface`, `DeviceContext`.
6. `neo/renderer`, `neo/sound`, `neo/sys`.
7. `neo/d3xp` (аддон), `neo/tools`, `neo/MayaImport`.
8. Сторонние `neo/curl` и `neo/openal` — по отдельному согласованию.

После каждой партии обновляются оба языковых издания учебников и этот файл.
