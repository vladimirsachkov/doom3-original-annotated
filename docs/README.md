# Документация по исходникам Doom 3 / Doom 3 source documentation

Учебные материалы по исходникам Doom 3 выпускаются **в двух отдельных языковых версиях**:

| Русская версия | English edition |
|---|---|
| **[`ru/README.md`](ru/README.md)** — оглавление, обзор движка, «C++ и Doom 3 для новичков», учебники по модулям | **[`en/README.md`](en/README.md)** — index, engine overview, "C++ and Doom 3 for absolute beginners", module guides |

## Общие документы / Shared documents

- [`tutorials/README.md`](tutorials/README.md) — туториалы для моддеров: [русская версия](tutorials/ru/README.md) и [English edition](tutorials/en/README.md) / modding tutorials in two editions: Russian and English.
- [`PROGRESS.md`](PROGRESS.md) — что уже прокомментировано и что в следующих партиях / what is annotated and what comes next.
- [`COMMENTING_GUIDE.md`](COMMENTING_GUIDE.md) — правила двуязычного комментирования кода / rules for bilingual code annotation.
- [`tools/verify_comments.py`](tools/verify_comments.py) — проверка, что в изменённых файлах поменялись только комментарии/BOM/пробелы, а код остался прежним / checks that modified files changed only in comments/BOM/whitespace, not in code.

## Комментарии в исходниках / Comments in the source code

Комментарии в файлах `neo/` всегда двуязычные: каждая добавленная мысль помечена `[EN]` и `[RU]`, а у функций перечислены все параметры (`@param`) и возвращаемое значение (`@return`). Учебники же существуют отдельно на русском и английском, чтобы каждый читал их на своём языке без переключений.

Comments inside `neo/` are always bilingual: each added explanation is marked `[EN]` and `[RU]`, and every function documents all parameters (`@param`) and its return value (`@return`). The tutorials themselves exist separately in Russian and English so each reader can follow them in one language.

## Лицензия / License

Исходный код Doom 3 распространяется по GNU GPL v3 (или новее) с дополнительными условиями id Software; полный текст — в [`COPYING.txt`](../COPYING.txt). Игровые данные (карты, текстуры, звуки) в репозиторий не входят.
