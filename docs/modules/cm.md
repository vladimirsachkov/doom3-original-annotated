# Модуль `neo/cm` — Collision Model (столкновения) (RU)

> **EN (short):** `neo/cm` is Doom 3's collision model library: it converts map brushes and trace models into polygon/edge/node trees and answers contents, trace, contact and debug-visualization queries. It is used by both the game physics (`neo/game/physics/Clip.cpp`) and the renderer/editors.

## Что это такое простыми словами

`cm` — это «служба измерения и столкновений». Когда игрок бежит к стене, пуля летит в монстра или дверь пытается открыться, движок спрашивает:

- «Что находится в этой точке? Воздух, стена, вода, тело?» → **Contents**;
- «Если я двинусь отсюда туда, во что врежусь и где?» → **Trace** / **Translation**;
- «Какие объекты касаются этого?» → **Contacts**.

`cm` не знает, что такое игрок или монстр. Он работает с геометрией: полигоны, рёбра, узлы дерева, ссылки на модели.

## Файлы

| Файл | Что делает простыми словами |
|---|---|
| `CollisionModel.h` | Публичный интерфейс: `idCollisionModel`, `idCollisionModelManager` — какие запросы можно задавать. |
| `CollisionModel_local.h` | Внутреннее устройство: полигоны, рёбра, узлы деревьев, ссылки, временные данные трассировки. |
| `CollisionModel_load.cpp` | Загрузка моделей столкновений: из `.cm` файлов (скомпилированных `dmap`), из `idTraceModel` (коробки/капсулы/оболочки), построение дерева. |
| `CollisionModel_contents.cpp` | Быстрая проверка содержимого точки/области (воздух/твердь/вода и т. п.). |
| `CollisionModel_trace.cpp` | Трассировка луча/объёма: находит первое препятствие и параметры касания. |
| `CollisionModel_translate.cpp` | Перемещение модели (translation) с обнаружением столкновений. |
| `CollisionModel_rotate.cpp` | Вращение модели и проверка столкновений при повороте. |
| `CollisionModel_contacts.cpp` | Сбор контактов между объектами (для физики). |
| `CollisionModel_files.cpp` | Чтение/запись `.cm` файлов и кеширование. |
| `CollisionModel_debug.cpp` | Отладочная отрисовка коллизионных моделей и трасс (`cm_debug*`). |

## Как это работает на примере

1. Карта компилируется утилитой `dmap` (`neo/tools/compilers/dmap`), которая создаёт `.proc`, `.cm`, `.aas`.
2. При загрузке карты `idCollisionModelManager::LoadMap()` читает `.cm`.
3. У каждого движущегося объекта есть `idClipModel` (`neo/game/physics/Clip.cpp`) — ссылка на модель столкновений + позиция + ориентация.
4. `idClip::Translation()` вызывает `cm` и получает `trace_t`: долю пройденного пути (`fraction`), точку (`endpos`), нормаль (`c.normal`) и сущность, в которую врезались.
5. `idPhysics_*` использует результат, чтобы остановить объект или скользить вдоль стены.

## Где уже есть двуязычные комментарии

- `neo/cm/CollisionModel.h`
- `neo/cm/CollisionModel_local.h`
- `neo/cm/CollisionModel_contacts.cpp`
- `neo/cm/CollisionModel_trace.cpp`
- `neo/cm/CollisionModel_debug.cpp`

Остальные пять файлов (`load`, `contents`, `translate`, `rotate`, `files`) — в следующих партиях.
