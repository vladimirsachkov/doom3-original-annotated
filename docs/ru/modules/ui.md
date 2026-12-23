# Модуль `neo/ui` — внутренний GUI движка

## Что это такое простыми словами

`ui` — это конструктор для меню, HUD и экранов PDA. Меню Doom 3 описываются текстовыми `.gui`-файлами, а `neo/ui` — движок, который их читает, создаёт окна и обрабатывает клики/клавиши.

Здесь нет файлов конкретных меню (`mainmenu.gui` лежит в игровых данных). Здесь лежат **типы элементов** и логика отрисовки.

## Ключевые файлы

| Файл | Что делает простыми словами |
|---|---|
| `UserInterface.h/.cpp`, `UserInterfaceLocal.h` | `idUserInterface`: один GUI-объект, его переменные (`gui::...`), обработка действий и отрисовка. |
| `DeviceContext.h/.cpp` | Контекст вывода GUI: сдвиг/масштаб, обрезка, цвет, время, отрисовка текста и картинок, состояние «нажато/наведено». |
| `Window.h/.cpp` | Базовое окно (`idWindow`): прямоугольник, видимость, события (`onTime`, `onMouseEnter`, `onAction`), дочерние окна. |
| `SimpleWindow.h/.cpp` | Простое окно: текст, картинка, полоса, рамка. |
| `FieldWindow.h/.cpp` | Флажок/переключатель (`choice`), привязанный к переменной. |
| `ChoiceWindow.h/.cpp` | Выбор из списка значений. |
| `ListWindow.h/.cpp`, `ListGUI.h/.cpp`, `ListGUILocal.h` | Прокручиваемые списки (сохранения, карты, серверы). |
| `SliderWindow.h/.cpp` | Ползунок (громкость, чувствительность). |
| `RenderWindow.h/.cpp` | Окно, рисующее 3D-модель/сцену (например, модель оружия в меню). |
| `MarkerWindow.h/.cpp` | Служебное окно-маркер для позиционирования. |
| `BindWindow.h/.cpp` | Окно настройки привязок клавиш. |
| `EditWindow.h/.cpp` | Поле ввода текста. |
| `GuiScript.h/.cpp`, `RegExp.h/.cpp` | Разбор условий/скриптовых выражений в `.gui` и регулярные выражения. |
| `Winvar.h/.cpp` | Переменные GUI (`idWinVar`) и их привязка к окнам. |
| `GameWindow.h/.cpp`, `GameBearShoot.h/.cpp`, `GameBustOut.h/.cpp`, `GameSSD.h/.cpp` | Мини-игры/пасхалки на экранах PDA. |
| `Rectangle.h` | Вспомогательный прямоугольник. |

## Как это работает на примере

1. Меню загружается из `guis/mainmenu.gui`: `UserInterface` читает описания окон и скрипты.
2. `Window`-ы образуют дерево; у каждого есть прямоугольник и видимость.
3. При движении мыши `UserInterface::HandleMouseEvent` находит окно под курсором и шлёт ему `onMouseEnter`/`onMouseExit`.
4. Клик запускает `onAction`: например, `set "cmd" "startgame game/mars_city1"`.
5. Команда уходит в `CmdSystem`/`Session`, и игра запускает карту.
6. При отрисовке `DeviceContext` рисует окна в текущем `renderView`.

## Почему `gui` из игровых данных и `neo/ui` — не одно и то же

- `neo/ui` — «движок окон» (C++).
- `base/*.pk4/guis/*.gui` — сами меню (текстовые описания).
- `neo/game` тоже использует `neo/ui` для HUD и PDA.

## Где уже есть двуязычные комментарии

- `neo/ui/GameWindow.h` / `.cpp` — заглушка `idGameWindowProxy`.
- `neo/ui/FieldWindow.h` / `.cpp` — текстовое поле ввода.
- `neo/ui/BindWindow.h` / `.cpp` — окно настройки привязки клавиш.
- `neo/ui/MarkerWindow.h` / `.cpp` — окно меток/графика статистики демки.
- `neo/ui/ChoiceWindow.h`, `EditWindow.h`, `ListGUI.h`, `ListGUILocal.h`, `ListWindow.h`, `RenderWindow.h`, `SliderWindow.h`, `Rectangle.h`, `Winvar.cpp` — окна выбора, редактирования, списков и ползунков, рендер-окно, геометрия прямоугольника и переменные GUI (партия 8).

Остальные файлы (базовый `idWindow`, `UserInterface`, `DeviceContext`, остальные окна и игровые GUI) — в следующих партиях.
