# Модуль `neo/d3xp` — дополнение Resurrection of Evil (RU)

> **EN (short):** `neo/d3xp` is the game code of the Doom 3 expansion *Resurrection of Evil* (RoE). It is a separate game DLL built from a copy of `neo/game`, with its own weapons, monsters, artifacts and physics additions.

## Что это такое простыми словами

Это код дополнения **Resurrection of Evil** (RoE). Он собран как отдельная игра/библиотека (`game-d3xp.vcxproj` → своя DLL), а не как часть оригинальной `game`.

Внутри лежит почти копия `neo/game` (те же папки `ai`, `anim`, `gamesys`, `physics`, `script`), но с изменениями под аддон:

- новые виды оружия и артефакты (например, Grabber / «хваталка»);
- новые монстры и боссы;
- дополнительные силы и физика (`Force_Grab.cpp/.h` — притягивание и удержание предметов);
- свои карты, скрипты и правила.

## Структура

| Папка/файл | Что делает простыми словами |
|---|---|
| `ai/` | ИИ монстров аддона (в целом похож на `neo/game/ai`). |
| `anim/` | Анимации моделей. |
| `gamesys/` | Классы, события, сохранения, консольные команды, таблицы типов. |
| `physics/` | Физика RoE: includes `Force_Grab` для захвата объектов лучом. |
| `script/` | Скриптовый движок. |
| корневые файлы | `Player.cpp`, `Weapon.cpp`, `Entity.cpp`, `Game_local.cpp` и т. д. — копии/версии файлов из `neo/game` для аддона. |

## Важно не перепутать

- `neo/game` — **оригинальная Doom 3**.
- `neo/d3xp` — **Doom 3: Resurrection of Evil**.
- Это два разных игровых модуля с похожей структурой. Если вы правите оригинальную игру, меняйте `neo/game`; если аддон — `neo/d3xp`. Одинаковые имена файлов в них не связаны друг с другом напрямую.

## С чего начать чтение

1. Сначала разберитесь с `neo/game` (см. [`game.md`](game.md)) — здесь всё устроено так же.
2. Затем откройте `neo/d3xp/Game_local.h` и `neo/d3xp/Player.cpp`, чтобы увидеть отличия.
3. Ищите новые вещи по словам `Grab`, `Artifact`, `Helltime`, `Berserk`, `Invulnerability`.

## Статус комментариев

Пока не комментировался: сначала комментируем оригинальный `neo/game`, затем `d3xp` (партия 4).
