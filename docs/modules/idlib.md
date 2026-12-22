# Модуль `neo/idlib` — «стандартная библиотека» Doom 3 (RU)

> **EN (short):** `neo/idlib` is id Software's own foundation library used by every other module: strings, containers, math, geometry, bounding volumes, hashing, precompiled header plumbing.

## Что это такое простыми словами

`idlib` — это фундамент и набор инструментов. Здесь нет игры, графики или звука. Здесь лежат:

- свои строки (`idStr`), динамические массивы (`idList`), словари (`idDict`), красно-чёрные деревья (`idTree`);
- математика: векторы, матрицы, углы, кватернионы, кривые, случайные числа, SIMD-оптимизации;
- геометрия: плоскости, ограничивающие коробки/сферы, выпуклые оболочки, треугольные модели (`idTraceModel`) для столкновений;
- хеши: CRC32, MD4, MD5;
- служебные макросы (`ID_INLINE`, `assert`, `SAFE_DELETE` и т. п.).

Почти каждый `.cpp` в проекте начинается с `#include "../idlib/precompiled.h"`.

## Структура

| Папка/файл | Что делает простыми словами |
|---|---|
| `Lib.h/.cpp`, `Str.h/.cpp`, `CmdArgs.h`, `Dict.h`, `LangDict.h` | Базовые вещи: строки, аргументы команд, словари «ключ-значение», локализация. |
| `Heap.h/.cpp`, `Memory.h` | Выделение памяти, менеджер кучи, отладочные счётчики. |
| `containers/` | Контейнеры: `List.h` (динамический массив), `LinkList.h`, `Queue.h`, `Stack.h`, `HashTable.h`, `HashIndex.h`, `BTree.h`, `Hierarchy.h`, `StaticList.h`, `StrList.h`, `StrPool.h`, `PlaneSet.h`, `VectorSet.h`, `BinSearch.h`. |
| `math/` | `Vector.h`, `Matrix.h`, `Angles.h`, `Quat.h`, `Rotation.h`, `Plane.h`, `Bounds.h` (в `bv/`), `Curve.h`, `Interpolate.h`, `Polynomial.h`, `Lcp.h` (линейная дополнительность), `Ode.h` (решение ODE), `Simd*.h/.cpp` (MMX/SSE/AltiVec), `Random.h`. |
| `bv/` | Bounding volumes: `Bounds` (AABB), `Box`, `Sphere`, `Frustum` — быстро отсекать объекты вне экрана/контакта. |
| `geometry/` | Геометрия для рендера и физики: `DrawVert` (вершины), `Surface` (поверхности/меши), `Winding` (многоугольники), `TraceModel` (выпуклая оболочка для трассировки), `JointTransform` (скелетные суставы). |
| `hashing/` | `CRC32`, `MD4`, `MD5`. |
| `precompiled.h`, `precompiled.cpp` | Общий прекомпилированный заголовок — ускоряет сборку. |

## Что важно понять новичку

- **`idList<T>`** (`containers/List.h`) — главный динамический массив проекта. У него есть `Append`, `RemoveIndex`, `Find`, `Sort`, `AssureSize` и т. д. Если вам нужен список — скорее всего нужен он.
- **`idStr`** — строка с удобными методами (`Icmp`, `Replace`, `StripLeading`, `ToLower` и др.). Многие функции проекта принимают `const char *`, а возвращают `idStr`.
- **`idVec3`** — вектор из трёх `float` (x, y, z). **`idMat3`** — матрица 3×3 (оси/поворот). **`idAngles`** — углы pitch/yaw/roll.
- **`idBounds`** — две точки `[0]` (минимум) и `[1]` (максимум). В Doom 3 у большинства сущностей origin находится «в ногах», поэтому `bounds[0].z = 0`, а `bounds[1].z` — рост.
- **`idTraceModel`** — упрощённая форма объекта для столкновений: коробка, цилиндр, капсула или выпуклая оболочка. Используется модулем `cm`.

## Где уже есть двуязычные комментарии

- `neo/idlib/containers/Stack.h`
- `neo/idlib/containers/Queue.h`
- `neo/idlib/containers/BinSearch.h`
- `neo/idlib/containers/PlaneSet.h`
- `neo/idlib/containers/StrPool.h`
- `neo/idlib/containers/StrList.h`
- `neo/idlib/containers/HashTable.h`

Остальные файлы (`List.h`, математика, геометрия и т. д.) — в следующих партиях.
