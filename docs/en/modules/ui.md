# The `neo/ui` module — the engine's built-in GUI

## What this is in plain words

`ui` is a construction kit for menus, the HUD and PDA screens. Doom 3 menus are described by text `.gui` files, and `neo/ui` is the engine that reads them, creates windows and handles clicks/keys.

There are no files for specific menus here (`mainmenu.gui` lives in the game data). What lives here are the **element types** and the drawing logic.

## Key files

| File | What it does in plain words |
|---|---|
| `UserInterface.h/.cpp`, `UserInterfaceLocal.h` | `idUserInterface`: a single GUI object, its variables (`gui::...`), handling actions and drawing. |
| `DeviceContext.h/.cpp` | The GUI output context: offset/scale, clipping, color, time, drawing text and images, the "pressed/hovered" state. |
| `Window.h/.cpp` | The base window (`idWindow`): rectangle, visibility, events (`onTime`, `onMouseEnter`, `onAction`), child windows. |
| `SimpleWindow.h/.cpp` | A simple window: text, image, bar, border. |
| `FieldWindow.h/.cpp` | A checkbox/toggle (`choice`) bound to a variable. |
| `ChoiceWindow.h/.cpp` | Choosing from a list of values. |
| `ListWindow.h/.cpp`, `ListGUI.h/.cpp`, `ListGUILocal.h` | Scrollable lists (save games, maps, servers). |
| `SliderWindow.h/.cpp` | Slider (volume, sensitivity). |
| `RenderWindow.h/.cpp` | A window that draws a 3D model/scene (for example, the weapon model in the menu). |
| `MarkerWindow.h/.cpp` | A utility marker window for positioning. |
| `BindWindow.h/.cpp` | The key binding setup window. |
| `EditWindow.h/.cpp` | A text input field. |
| `GuiScript.h/.cpp`, `RegExp.h/.cpp` | Parsing conditions/script expressions in `.gui` and regular expressions. |
| `Winvar.h/.cpp` | GUI variables (`idWinVar`) and their binding to windows. |
| `GameWindow.h/.cpp`, `GameBearShoot.h/.cpp`, `GameBustOut.h/.cpp`, `GameSSD.h/.cpp` | Mini-games/easter eggs on PDA screens. |
| `Rectangle.h` | A helper rectangle. |

## How it works: an example

1. A menu is loaded from `guis/mainmenu.gui`: `UserInterface` reads the window descriptions and scripts.
2. `Window`s form a tree; each has a rectangle and visibility.
3. When the mouse moves, `UserInterface::HandleMouseEvent` finds the window under the cursor and sends it `onMouseEnter`/`onMouseExit`.
4. A click triggers `onAction`: for example, `set "cmd" "startgame game/mars_city1"`.
5. The command goes to `CmdSystem`/`Session`, and the game starts the map.
6. When drawing, `DeviceContext` draws the windows in the current `renderView`.

## Why `gui` from the game data and `neo/ui` are not the same thing

- `neo/ui` is the "window engine" (C++).
- `base/*.pk4/guis/*.gui` are the menus themselves (text descriptions).
- `neo/game` also uses `neo/ui` for the HUD and PDA.

## Where bilingual comments already exist

- `neo/ui/GameWindow.h` / `.cpp` — the `idGameWindowProxy` stub.
- `neo/ui/FieldWindow.h` / `.cpp` — a text input field.
- `neo/ui/BindWindow.h` / `.cpp` — the key binding setup window.
- `neo/ui/MarkerWindow.h` / `.cpp` — the marker window / demo stats graph.
- `neo/ui/ChoiceWindow.h`, `EditWindow.h`, `ListGUI.h`, `ListGUILocal.h`, `ListWindow.h`, `RenderWindow.h`, `SliderWindow.h`, `Rectangle.h`, `Winvar.cpp` — choice, edit, list and slider windows, the render window, rectangle geometry and GUI variables (batch 8).

The remaining files (the base `idWindow`, `UserInterface`, `DeviceContext`, the other windows and the in-game GUIs) are planned for the next batches.
