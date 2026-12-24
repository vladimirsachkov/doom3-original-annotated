/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company.

This file is part of the Doom 3 GPL Source Code (?Doom 3 Source Code?).

Doom 3 Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/

/*
=============================================================================
[EN] File overview (ListWindow.cpp): implementation of idListWindow, the GUI
     list widget ("listDef"). UpdateList() reloads strings from GUI state
     variables "<listName>_item_0..N" (empty values are skipped, the scan stops
     at the first missing key, max MAX_LIST_ITEMS=1024), restores the primary
     selection "<listName>_sel_0" and configures the scrollbar range. Draw()
     renders visible rows from index top, fills selected rows with borderColor
     (plus a 1 px outline when WIN_FOCUS is set), uses hoverColor under the
     cursor and draws optional tab-separated columns (text or icon cells from
     tabInfo). HandleEvent() adds mouse selection, Ctrl multi-selection,
     double-click or Enter = ON_ENTER script, wheel/arrow/Page keys (Ctrl
     scrolls without moving selection) and incremental type-ahead search; after
     each handled event it writes "<listName>_sel_<n>" and "<listName>_numsel"
     back to GUI state. The child idSliderWindow acts as scrollbar and calls
     HandleBuddyUpdate() to change top. Activate() refreshes the list when the
     window becomes active. In the game this widget renders lists in menus
     (save/load slots, server/player lists, etc.) and only changes GUI state
     and queued GUI script commands; it does not touch the 3D world directly.

[RU] Обзор файла (ListWindow.cpp): реализация idListWindow — GUI-виджета списка
     ("listDef"). UpdateList() перечитывает строки из переменных состояния GUI
     "<listName>_item_0..N" (пустые значения пропускаются, скан останавливается
     на первом отсутствующем ключе, максимум MAX_LIST_ITEMS=1024), восстанавливает
     основной выбор "<listName>_sel_0" и настраивает диапазон полосы прокрутки.
     Draw() рисует видимые строки начиная с top, заливает выбранные строки цветом
     borderColor (и добавляет рамку 1 px при WIN_FOCUS), использует hoverColor под
     курсором и рисует необязательные колонки через '\t' (текст или иконки из
     tabInfo). HandleEvent() добавляет выбор мышью, мультивыбор с Ctrl, двойной
     клик или Enter = скрипт ON_ENTER, колесо/стрелки/Page (Ctrl прокручивает без
     смены выбора) и поиск по первым буквам; после каждого обработанного события
     записывает "<listName>_sel_<n>" и "<listName>_numsel" обратно в состояние GUI.
     Дочерний idSliderWindow служит полосой прокрутки и через HandleBuddyUpdate()
     меняет top. Activate() обновляет список при активации окна. В игре виджет
     показывает списки в меню (сохранения/загрузка, серверы/игроки и т.п.) и меняет
     только состояние GUI и очередь команд GUI-скриптов; 3D-мир напрямую не трогает.
=============================================================================
*/
// [EN] Include precompiled engine headers. / [RU] Подключение предкомпилированных заголовков движка.
#include "../idlib/precompiled.h"
// [EN] Stop precompiled header inclusion; remaining includes are parsed normally. / [RU] Остановка включения предкомпилированного заголовка; остальные include разбираются обычно.
#pragma hdrstop

// [EN] Include local session declarations (original include; no session symbols are used directly below). / [RU] Подключение объявлений локальной сессии (оригинальный include; символы сессии ниже напрямую не используются).
#include "../framework/Session_local.h"

// [EN] Include device context used for text/rect/material drawing and font metrics. / [RU] Подключение контекста устройства для рисования текста/прямоугольников/материалов и метрик шрифта.
#include "DeviceContext.h"
// [EN] Include base GUI window class idWindow (events, flags, layout, scripts). / [RU] Подключение базового класса GUI-окна idWindow (события, флаги, раскладка, скрипты).
#include "Window.h"
// [EN] Include local user interface (GUI time, cursor, state dictionary, scripts). / [RU] Подключение локального интерфейса (время GUI, курсор, словарь состояния, скрипты).
#include "UserInterfaceLocal.h"
// [EN] Include slider window implementation used as the child scrollbar. / [RU] Подключение реализации окна-ползунка, используемого как дочерняя полоса прокрутки.
#include "SliderWindow.h"
// [EN] Include this class declaration and idTabRect. / [RU] Подключение объявления этого класса и idTabRect.
#include "ListWindow.h"

// [EN] pixelOffset (existing comment translation): number of pixels above the text where the row rect starts.
//      Used as the click Y adjustment in HandleEvent when converting the click Y to a row index, selection fill Y offset and text rect extra height.
// [RU] pixelOffset (перевод существующего комментария): число пикселей выше текста, откуда начинается прямоугольник строки.
//      Используется как поправка Y при клике в HandleEvent (при преобразовании Y клика в индекс строки), смещение заливки выбора и добавка к высоте текста.
// Number of pixels above the text that the rect starts
static const int pixelOffset = 3;

// [EN] tabBorder (existing comment translation): number of pixels between tab columns, subtracted from each non-last column width.
// [RU] tabBorder (перевод существующего комментария): число пикселей между колонками-вкладками; вычитается из ширины каждой колонки кроме последней.
// number of pixels between columns
static const int tabBorder = 4;

// [EN] doubleClickSpeed (existing comment translation): time in milliseconds between clicks to register as a double-click.
//      HandleEvent treats a second click on the already selected row as double-click when gui->GetTime() < clickTime + 300.
// [RU] doubleClickSpeed (перевод существующего комментария): время в миллисекундах между кликами для регистрации двойного клика.
//      HandleEvent считает повторный клик по уже выбранной строке двойным, если gui->GetTime() < clickTime + 300.
// Time in milliseconds between clicks to register as a double-click
static const int doubleClickSpeed = 300;

/*
====================
idListWindow::CommonInit
[EN] CommonInit: resets the list widget to defaults. Clears type-ahead text
     and timers, empties the selection, scrolls to top=0, zeroes the scrollbar
     thickness (computed later by InitScroller), selects vertical orientation,
     allocates the child scrollbar widget (not yet attached; attached in
     PostParse via InitScroller) and disables multiple selection. Called by
     both constructors and needed before any properties are parsed. It only
     prepares UI data structures and does not affect gameplay directly.
[RU] CommonInit: сбрасывает виджет списка в значения по умолчанию. Очищает текст
     и таймеры поиска по буквам, опустошает выбор, ставит top=0, обнуляет толщину
     полосы прокрутки (вычисляется позже в InitScroller), выбирает вертикальную
     ориентацию, создаёт дочерний ползунок (ещё не присоединён; вставляется в
     PostParse через InitScroller) и отключает множественный выбор. Вызывается из
     обоих конструкторов и нужен до разбора свойств. Готовит только данные UI и
     напрямую на геймплей не влияет.
====================
*/
void idListWindow::CommonInit() {
	// [EN] Clear accumulated type-ahead prefix. / [RU] Очистить накопленный префикс поиска по буквам.
	typed = "";
	// [EN] Reset time of the last typed character. / [RU] Сбросить время последнего введённого символа.
	typedTime = 0;
	// [EN] Reset time of the last row click (double-click detection). / [RU] Сбросить время последнего клика по строке (определение двойного клика).
	clickTime = 0;
	// [EN] Empty the list of selected row indices. / [RU] Опустошить список индексов выбранных строк.
	currentSel.Clear();
	// [EN] First visible row index starts at 0. / [RU] Индекс первой видимой строки начинается с 0.
	top = 0;
	// [EN] Scrollbar thickness is unknown until InitScroller reads the bar image. / [RU] Толщина полосы прокрутки неизвестна до чтения изображения в InitScroller.
	sizeBias = 0;
	// [EN] Default orientation is vertical (a horizontal list is requested by property "horizontal"). / [RU] Ориентация по умолчанию вертикальная (горизонтальная задаётся свойством "horizontal").
	horizontal = false;
	// [EN] Allocate child slider used as scrollbar; it is configured and attached later in PostParse/InitScroller.
	//      In the GUI-only constructor base dc is NULL until SetDC reaches the children.
	// [RU] Создать дочерний ползунок для полосы прокрутки; настраивается и вставляется позже в PostParse/InitScroller.
	//      В конструкторе только с GUI базовый dc равен NULL, пока SetDC не обновит детей.
	scroller = new idSliderWindow(dc, gui);
	// [EN] Multiple selection is off by default (enabled by property "multipleSel"). / [RU] Множественный выбор по умолчанию выключен (включается свойством "multipleSel").
	multipleSel = false;
}

/*
====================
idListWindow::idListWindow
[EN] Constructor with device context: forwards dc and gui to the idWindow base,
     stores both pointers locally and runs CommonInit(). This is the variant
     used when the window is created programmatically with a known drawing
     context. It builds only widget state and has no direct gameplay effect.
@param d [EN] Device context for drawing and font metrics / [RU] Контекст устройства для рисования и метрик шрифта
@param g [EN] Owning local user interface / [RU] Владеющий локальный интерфейс
[RU] Конструктор с контекстом устройства: передаёт dc и gui в базовый idWindow,
     сохраняет оба указателя и вызывает CommonInit(). Этот вариант используется
     при программном создании окна с известным контекстом отрисовки. Создаёт
     только состояние виджета и напрямую на геймплей не влияет.
====================
*/
idListWindow::idListWindow(idDeviceContext *d, idUserInterfaceLocal *g) : idWindow(d, g) {
	// [EN] Store drawing device context (also passed to base). / [RU] Сохранить контекст устройства отрисовки (также передан в базу).
	dc = d;
	// [EN] Store owning user interface pointer (also passed to base). / [RU] Сохранить указатель на владеющий интерфейс (также передан в базу).
	gui = g;
	// [EN] Initialize list fields and allocate the scrollbar child. / [RU] Инициализировать поля списка и создать дочерний ползунок.
	CommonInit();
}

/*
====================
idListWindow::idListWindow
[EN] Constructor without a device context: forwards only gui to the idWindow
     base (base sets dc = NULL), stores gui and runs CommonInit(). The window
     loader uses it before the desktop context is assigned via SetDC, which
     later propagates to the children. It only prepares UI state.
@param g [EN] Owning local user interface / [RU] Владеющий локальный интерфейс
[RU] Конструктор без контекста устройства: передаёт в базовый idWindow только gui
     (база ставит dc = NULL), сохраняет gui и вызывает CommonInit(). Его использует
     загрузчик окон до назначения контекста через SetDC, которое позже распространяется
     на детей. Готовит только состояние UI.
====================
*/
idListWindow::idListWindow(idUserInterfaceLocal *g) : idWindow(g) {
	// [EN] Store owning user interface pointer (base sets dc to NULL). / [RU] Сохранить указатель на владеющий интерфейс (база ставит dc в NULL).
	gui = g;
	// [EN] Initialize list fields and allocate the scrollbar child. / [RU] Инициализировать поля списка и создать дочерний ползунок.
	CommonInit();
}

/*
====================
idListWindow::SetCurrentSel
[EN] SetCurrentSel: replaces the whole selection with a single index sel
     (clears currentSel, then appends sel). Used for normal clicks, keyboard
     navigation, type-ahead matches and restoring "<listName>_sel_0" in
     UpdateList. The value is not validated here; HandleEvent clamps it later.
     It changes only the widget's selection, which menus read via GUI state.
@param sel [EN] Zero-based row index to select / [RU] Индекс строки (с нуля) для выбора
[RU] SetCurrentSel: заменяет весь выбор одним индексом sel (очищает currentSel,
     затем добавляет sel). Используется для обычных кликов, навигации клавиатурой,
     поиска по буквам и восстановления "<listName>_sel_0" в UpdateList. Значение здесь
     не проверяется; HandleEvent ограничивает его позже. Меняет только выбор виджета,
     который меню читают через состояние GUI.
====================
*/
void idListWindow::SetCurrentSel( int sel ) {
	// [EN] Drop all previously selected indices. / [RU] Удалить все ранее выбранные индексы.
	currentSel.Clear();
	// [EN] Add the new single selection. / [RU] Добавить новый единственный выбранный индекс.
	currentSel.Append( sel );
}

/*
====================
idListWindow::ClearSelection
[EN] ClearSelection: removes row index sel from currentSel if it is selected.
     It is called on Ctrl+click over an already selected row to toggle the
     multi-selection off. idList::FindIndex returns -1 when absent; the first
     matching occurrence is removed with RemoveIndex (later entries shift).
     Only widget selection changes; no direct gameplay effect.
@param sel [EN] Zero-based row index to deselect / [RU] Индекс строки (с нуля) для снятия выбора
[RU] ClearSelection: удаляет индекс строки sel из currentSel, если он выбран.
     Вызывается при Ctrl+клике по уже выбранной строке, чтобы снять мультивыбор.
     idList::FindIndex возвращает -1 при отсутствии; первое совпадение удаляется
     через RemoveIndex (следующие элементы сдвигаются). Меняет только выбор виджета.
====================
*/
void idListWindow::ClearSelection( int sel ) {
	// [EN] Locate sel in currentSel (-1 if not selected). / [RU] Найти sel в currentSel (-1, если не выбран).
	int cur = currentSel.FindIndex( sel );
	// [EN] Only remove when the index was actually found. / [RU] Удалять только если индекс действительно найден.
	if ( cur >= 0 ) {
		// [EN] Erase the selection entry at the found position. / [RU] Удалить запись выбора по найденной позиции.
		currentSel.RemoveIndex( cur );
	}
}

/*
====================
idListWindow::AddCurrentSel
[EN] AddCurrentSel: appends row index sel to currentSel without removing
     existing entries (used by Ctrl+click in multipleSel mode). Duplicates are
     possible only if callers bypass IsSelected; HandleEvent checks first.
     Affects only the widget's selection list.
@param sel [EN] Zero-based row index to add / [RU] Индекс строки (с нуля) для добавления
[RU] AddCurrentSel: добавляет индекс строки sel в currentSel, не удаляя старые
     записи (используется при Ctrl+клике в режиме multipleSel). Дубликаты возможны
     только если вызывающий код не проверил IsSelected; HandleEvent проверяет.
     Влияет только на список выбора виджета.
====================
*/
void idListWindow::AddCurrentSel( int sel ) {
	// [EN] Append the row index to the multi-selection. / [RU] Добавить индекс строки в множественный выбор.
	currentSel.Append( sel );
}

/*
====================
idListWindow::GetCurrentSel
[EN] GetCurrentSel: returns the primary selected row index currentSel[0], or
     0 when the selection is empty. The result may be out of range if
     SetCurrentSel stored an invalid index; callers clamp it. Only reports UI
     selection state, no gameplay effect.
@return [EN] Primary selected row index or 0 / [RU] Индекс основной выбранной строки или 0
[RU] GetCurrentSel: возвращает индекс основной выбранной строки currentSel[0] или
     0, если выбор пуст. Результат может быть вне диапазона, если SetCurrentSel
     сохранил неверный индекс; вызывающие ограничивают его. Только состояние выбора UI.
====================
*/
int idListWindow::GetCurrentSel() {
	// [EN] Return currentSel[0] if non-empty, otherwise fallback 0. / [RU] Вернуть currentSel[0], если список не пуст, иначе 0.
	return ( currentSel.Num() ) ? currentSel[0] : 0;
}

/*
====================
idListWindow::IsSelected
[EN] IsSelected: checks whether row index is present in currentSel. Used by
     Draw() to highlight selected rows and by HandleEvent() for Ctrl toggling
     and double-click detection. Linear search, returns true only if found.
     It only queries UI selection state.
@param index [EN] Zero-based row index to test / [RU] Индекс строки (с нуля) для проверки
@return [EN] True if the row is selected / [RU] true, если строка выбрана
[RU] IsSelected: проверяет, присутствует ли индекс строки в currentSel. Используется
     в Draw() для подсветки выбранных строк и в HandleEvent() для Ctrl-переключения
     и определения двойного клика. Линейный поиск; возвращает true только при наличии.
     Только проверяет состояние выбора UI.
====================
*/
bool idListWindow::IsSelected( int index ) {
	// [EN] True when FindIndex finds the row (-1 means absent). / [RU] true, когда FindIndex находит строку (-1 означает отсутствие).
	return ( currentSel.FindIndex( index ) >= 0 );
}

/*
====================
idListWindow::HandleEvent
[EN] HandleEvent: lets the base window route the event first (focus, capture,
     embedded scrollbar child, scripts), then implements list interaction.
     Variables: vert is the scaled font line height used as the row pitch;
     numVisibleLines is the integer number of full rows fitting in textRect.
     Key-down handling: clicks on the scrollbar area are left to the slider;
     Enter/KP_Enter runs ON_ENTER and returns cmd; wheel up/down is mapped to
     Up/Down; a left click inside the window converts cursor Y to row index
     top + (cursorY - actualY - pixelOffset) / vert. Ctrl+click toggles rows
     when multipleSel is on; otherwise a click on the already selected row
     within doubleClickSpeed (300 ms) is a double-click that runs ON_ENTER,
     else the row becomes the single selection and clickTime is stored. A
     click inside the window but outside valid rows selects Num()-1. Arrow
     keys move selection by 1 row; PageUp/PageDown move by half the visible
     rows; Ctrl+arrow/Page only scrolls top without changing selection.
     SE_CHAR handling: printable characters build a type-ahead prefix (reset
     after 1000 ms without typing) and select the first case-insensitive
     prefix match. After handling, selection is clamped (0..Num()-1; note an
     empty list can end as -1 because Num()-1 == -1), the scrollbar/top is
     adjusted to keep the selection visible (or zeroed when high == 0), a fake
     left-button press is sent through idWindow::HandleEvent for non-left-key
     interaction so base actions/parents see a click, and the selection is
     written to GUI state keys "<listName>_sel_<i>" or "<listName>_sel_0"=0,
     plus "<listName>_numsel". The returned string is the base event result
     (or cmd after ON_ENTER), i.e. a GUI script command to run. Game effect:
     player's list navigation/selection in menus and script actions triggered
     by Enter/double-click.
@param event [EN] Input event (key, character, mouse button/wheel) / [RU] Событие ввода (клавиша, символ, кнопка/колесо мыши)
@param updateVisuals [EN] Optional flag forwarded to base handling / [RU] Необязательный флаг, передаваемый в базовую обработку
@return [EN] Base result or queued script command string (cmd) / [RU] Результат базы или строка команды скрипта (cmd)
[RU] HandleEvent: сначала передаёт событие базовому окну (фокус, захват,
     дочерняя полоса прокрутки, скрипты), затем обрабатывает взаимодействие со
     списком. Переменные: vert — высота строки шрифта с масштабом (шаг строк);
     numVisibleLines — целое число полных строк, влезающих в textRect.
     Нажатие клавиш: клики по области полосы прокрутки остаются ползунку;
     Enter/KP_Enter запускает ON_ENTER и возвращает cmd; колесо вверх/вниз
     превращается в Up/Down; левый клик внутри окна переводит Y курсора в индекс
     строки top + (cursorY - actualY - pixelOffset) / vert. Ctrl+клик переключает
     строки при multipleSel; иначе клик по уже выбранной строке раньше чем через
     doubleClickSpeed (300 мс) считается двойным и запускает ON_ENTER, иначе строка
     становится единственным выбором и запоминается clickTime. Клик внутри окна
     вне допустимых строк выбирает Num()-1. Стрелки сдвигают выбор на 1 строку,
     PageUp/PageDown — на половину видимых строк; Ctrl+стрелка/Page только
     прокручивает top без смены выбора. SE_CHAR: печатные символы накапливают
     префикс поиска (сброс после 1000 мс без ввода) и выбирают первое совпадение
     без учёта регистра. После обработки выбор ограничивается (0..Num()-1;
     замечание: на пустом списке может получиться -1, т.к. Num()-1 == -1),
     полоса прокрутки/top подстраиваются, чтобы выбранная строка была видна (или
     обнуляются при high == 0), для не-левых событий в idWindow::HandleEvent
     отправляется фиктивное нажатие левой кнопки, чтобы базовые действия/родители
     увидели клик, а выбор записывается в состояние GUI "<listName>_sel_<i>" или
     "<listName>_sel_0"=0 и "<listName>_numsel". Возвращается результат базового
     обработчика (или cmd после ON_ENTER) — команда GUI-скрипта к выполнению.
     Влияние на игру: навигация и выбор в списках меню, запуск скриптов по
     Enter/двойному клику.
====================
*/
const char *idListWindow::HandleEvent(const sysEvent_t *event, bool *updateVisuals) {
	// [EN] Existing comment translation: base handling is required so embedded children (the scrollbar) receive focus/capture correctly.
	// [RU] Перевод существующего комментария: базовый вызов нужен, чтобы встроенные дети (полоса прокрутки) корректно получали фокус и захват.
	// need to call this to allow proper focus and capturing on embedded children
	// [EN] Let base window route event/scripts; keep its returned command string. / [RU] Позволить базовому окну обработать событие/скрипты; сохранить возвращённую строку команды.
	const char *ret = idWindow::HandleEvent(event, updateVisuals);

	// [EN] Scaled line height in pixels = row pitch used for clicks and drawing. / [RU] Высота строки в пикселях с учётом масштаба = шаг строк для кликов и рисования.
	float vert = GetMaxCharHeight();
	// [EN] Number of whole rows fitting in the text area (integer division). / [RU] Число целых строк, влезающих в текстовую область (целочисленное деление).
	int numVisibleLines = textRect.h / vert;

	// [EN] evValue holds key/button code for SE_KEY or character code for SE_CHAR. / [RU] evValue хранит код клавиши/кнопки для SE_KEY или код символа для SE_CHAR.
	int key = event->evValue;

	// [EN] Key/button event branch. / [RU] Ветка событий клавиш/кнопок.
	if ( event->evType == SE_KEY ) {
		// [EN] evValue2 == 0 means key release. / [RU] evValue2 == 0 означает отпускание клавиши.
		if ( !event->evValue2 ) {
			// [EN] Existing comment translation: only key-down events are handled; ignore key-up. / [RU] Перевод существующего комментария: обрабатываются только нажатия; отпускание игнорируется.
			// We only care about key down, not up
			// [EN] Return base result unchanged on key-up. / [RU] Вернуть результат базы без изменений при отпускании.
			return ret;
		}

		// [EN] Left or right mouse button press. / [RU] Нажатие левой или правой кнопки мыши.
		if ( key == K_MOUSE1 || key == K_MOUSE2 ) {
			// [EN] Existing comment translation: clicks inside the scrollbar belong to the slider, so the list ignores them. / [RU] Перевод существующего комментария: клики по полосе прокрутки принадлежат ползунку, поэтому список их игнорирует.
			// If the user clicked in the scroller, then ignore it
			// [EN] Pointer inside the child scrollbar rectangle. / [RU] Курсор внутри прямоугольника дочерней полосы прокрутки.
			if ( scroller->Contains(gui->CursorX(), gui->CursorY()) ) {
				// [EN] Leave slider clicks to the child/base handling. / [RU] Оставить клики по ползунку дочерней/базовой обработке.
				return ret;
			}
		}

		// [EN] Enter (main or keypad) activates the selected item. / [RU] Enter (основной или цифровой) активирует выбранный элемент.
		if ( ( key == K_ENTER || key == K_KP_ENTER ) ) {
			// [EN] Run the window's ON_ENTER GUI script (queues commands into cmd). / [RU] Запустить GUI-скрипт ON_ENTER окна (складывает команды в cmd).
			RunScript( ON_ENTER );
			// [EN] Return the command string produced by the ON_ENTER script. / [RU] Вернуть строку команд, сформированную скриптом ON_ENTER.
			return cmd;
		}

		// [EN] Mouse wheel up behaves like Up arrow. / [RU] Колесо мыши вверх работает как стрелка вверх.
		if ( key == K_MWHEELUP ) {
			// [EN] Remap wheel-up to K_UPARROW for the navigation branch below. / [RU] Заменить колесо вверх на K_UPARROW для ветки навигации ниже.
			key = K_UPARROW;
		// [EN] Mouse wheel down behaves like Down arrow. / [RU] Колесо мыши вниз работает как стрелка вниз.
		} else if ( key == K_MWHEELDOWN ) {
			// [EN] Remap wheel-down to K_DOWNARROW. / [RU] Заменить колесо вниз на K_DOWNARROW.
			key = K_DOWNARROW;
		}

		// [EN] Left click selects/toggles the row under the cursor. / [RU] Левый клик выбирает/переключает строку под курсором.
		if ( key == K_MOUSE1) {
			// [EN] Only clicks inside the list window itself are processed here. / [RU] Здесь обрабатываются только клики внутри самого окна списка.
			if (Contains(gui->CursorX(), gui->CursorY())) {
				// [EN] Row index: drop the pixelOffset top margin, divide by line height, add scroll offset top. / [RU] Индекс строки: убрать верхний отступ pixelOffset, делить на высоту строки, добавить прокрутку top.
				int cur = ( int )( ( gui->CursorY() - actualY - pixelOffset ) / vert ) + top;
				// [EN] Click lies on an existing list item. / [RU] Клик попал на существующий элемент списка.
				if ( cur >= 0 && cur < listItems.Num() ) {
					// [EN] Ctrl+click in multiple-selection mode toggles this row. / [RU] Ctrl+клик в режиме множественного выбора переключает эту строку.
					if ( multipleSel && idKeyInput::IsDown( K_CTRL ) ) {
						// [EN] Already selected row: Ctrl+click removes it. / [RU] Строка уже выбрана: Ctrl+клик убирает её.
						if ( IsSelected( cur ) ) {
							// [EN] Remove cur from the selection list. / [RU] Удалить cur из списка выбора.
							ClearSelection( cur );
						// [EN] Not selected yet: Ctrl+click adds it. / [RU] Строка ещё не выбрана: Ctrl+клик добавляет её.
						} else {
							// [EN] Append cur to the multi-selection. / [RU] Добавить cur в множественный выбор.
							AddCurrentSel( cur );
						}
					// [EN] Normal single-selection click (or multi-select without Ctrl). / [RU] Обычный клик для одиночного выбора (или мультивыбор без Ctrl).
					} else {
						// [EN] Second click on the already selected row within 300 ms is a double-click. / [RU] Повторный клик по уже выбранной строке в пределах 300 мс — двойной клик.
						if ( IsSelected( cur ) && ( gui->GetTime() < clickTime + doubleClickSpeed ) ) {
							// [EN] Existing comment translation: a double-click causes ON_ENTER to run (activates the item). / [RU] Перевод существующего комментария: двойной клик запускает ON_ENTER (активирует элемент).
							// Double-click causes ON_ENTER to get run
							// [EN] Run ON_ENTER script for item activation. / [RU] Запустить скрипт ON_ENTER для активации элемента.
							RunScript(ON_ENTER);
							// [EN] Return command string queued by ON_ENTER. / [RU] Вернуть строку команд, поставленных ON_ENTER.
							return cmd;
						}
						// [EN] Make cur the only selected row. / [RU] Сделать cur единственной выбранной строкой.
						SetCurrentSel( cur );

						// [EN] Remember click time for double-click detection. / [RU] Запомнить время клика для определения двойного клика.
						clickTime = gui->GetTime();
					}
				// [EN] Click inside window but outside item rows. / [RU] Клик внутри окна, но вне строк элементов.
				} else {
					// [EN] Original behavior: selects the last item (or -1 when list is empty; clamped below). / [RU] Поведение оригинала: выбирает последний элемент (или -1 на пустом списке; ограничивается ниже).
					SetCurrentSel( listItems.Num() - 1 );
				}
			}
		// [EN] Arrow/Page navigation keys. / [RU] Клавиши навигации стрелками/Page.
		} else if ( key == K_UPARROW || key == K_PGUP || key == K_DOWNARROW || key == K_PGDN ) {
			// [EN] Default step is one row (negative later for Up/PageUp). / [RU] Шаг по умолчанию — одна строка (позже отрицательный для Up/PageUp).
			int numLines = 1;

			// [EN] PageUp/PageDown step by half the visible rows. / [RU] PageUp/PageDown сдвигают на половину видимых строк.
			if ( key == K_PGUP || key == K_PGDN ) {
				// [EN] Integer half-page step (can be 0 with 0 or 1 visible lines). / [RU] Целочисленный полустраничный шаг (может быть 0 при 0 или 1 видимой строке).
				numLines = numVisibleLines / 2;
			}

			// [EN] Up/PageUp move toward smaller row indices. / [RU] Up/PageUp двигаются к меньшим индексам строк.
			if ( key == K_UPARROW || key == K_PGUP ) {
				// [EN] Negate the step for upward movement. / [RU] Сделать шаг отрицательным для движения вверх.
				numLines = -numLines;
			}

			// [EN] Ctrl held: scroll the view only, leaving the selected row unchanged. / [RU] Зажат Ctrl: прокручивать только вид, не меняя выбранную строку.
			if ( idKeyInput::IsDown( K_CTRL ) ) {
				// [EN] Shift top by numLines; clamped against list bounds below. / [RU] Сдвинуть top на numLines; ограничивается границами списка ниже.
				top += numLines;
			// [EN] Without Ctrl: move the selection relative to current primary selection. / [RU] Без Ctrl: сдвинуть выбор относительно текущей основной выбранной строки.
			} else {
				// [EN] Select GetCurrentSel()+numLines (validated after the branch). / [RU] Выбрать GetCurrentSel()+numLines (проверяется после ветки).
				SetCurrentSel( GetCurrentSel() + numLines );
			}
		// [EN] Other keys are not handled by list navigation. / [RU] Остальные клавиши не обрабатываются навигацией списка.
		} else {
			// [EN] Return base result for unhandled key. / [RU] Вернуть результат базы для необработанной клавиши.
			return ret;
		}
	// [EN] Character input branch: incremental type-ahead search. / [RU] Ветка символьного ввода: постепенный поиск по первым буквам.
	} else if ( event->evType == SE_CHAR ) {
		// [EN] Ignore non-printable character codes. / [RU] Игнорировать непечатаемые коды символов.
		if ( !idStr::CharIsPrintable(key) ) {
			// [EN] Return base result for non-printable characters. / [RU] Вернуть результат базы для непечатаемых символов.
			return ret;
		}

		// [EN] More than 1000 ms since the last character: start a new search prefix. / [RU] Прошло больше 1000 мс с последнего символа: начать новый префикс поиска.
		if ( gui->GetTime() > typedTime + 1000 ) {
			// [EN] Clear the old type-ahead prefix. / [RU] Очистить старый префикс поиска.
			typed = "";
		}
		// [EN] Record time of this typed character. / [RU] Запомнить время этого введённого символа.
		typedTime = gui->GetTime();
		// [EN] Append the typed character to the prefix buffer. / [RU] Добавить введённый символ в буфер префикса.
		typed.Append( key );

		// [EN] Scan rows from the beginning for the first prefix match. / [RU] Просмотреть строки с начала в поисках первого совпадения префикса.
		for ( int i=0; i<listItems.Num(); i++ ) {
			// [EN] Case-insensitive comparison of the first typed.Length() characters against the item. / [RU] Сравнение без учёта регистра первых typed.Length() символов с элементом.
			if ( idStr::Icmpn( typed, listItems[i], typed.Length() ) == 0 ) {
				// [EN] Jump selection to the matching row. / [RU] Перевести выбор на совпавшую строку.
				SetCurrentSel( i );
				// [EN] Stop at the first match. / [RU] Остановиться на первом совпадении.
				break;
			}
		}

	// [EN] Other event types (mouse move, joystick, etc.) are not list actions. / [RU] Другие типы событий (движение мыши, джойстик и т.п.) не являются действиями списка.
	} else {
		// [EN] Return base result unchanged. / [RU] Вернуть результат базы без изменений.
		return ret;
	}

	// [EN] Clamp negative selection to row 0. / [RU] Ограничить отрицательный выбор строкой 0.
	if ( GetCurrentSel() < 0 ) {
		// [EN] Select first row (on an empty list this still leaves currentSel = {0}). / [RU] Выбрать первую строку (на пустом списке это всё равно оставит currentSel = {0}).
		SetCurrentSel( 0 );
	}

	// [EN] Clamp selection past the end of the list. / [RU] Ограничить выбор, вышедший за конец списка.
	if ( GetCurrentSel() >= listItems.Num() ) {
		// [EN] Select the last row; note for an empty list Num()-1 == -1, so selection becomes -1. / [RU] Выбрать последнюю строку; замечание: на пустом списке Num()-1 == -1, поэтому выбор становится -1.
		SetCurrentSel( listItems.Num() - 1 );
	}

	// [EN] Scrollbar has a non-zero range: adjust the visible top row. / [RU] У полосы прокрутки ненулевой диапазон: скорректировать видимую верхнюю строку top.
	if ( scroller->GetHigh() > 0.0f ) {
		// [EN] Without Ctrl, auto-scroll to keep the selected row visible; with Ctrl the user scrolls independently. / [RU] Без Ctrl автоматически прокручивать, чтобы выбранная строка была видна; с Ctrl пользователь прокручивает независимо.
		if ( !idKeyInput::IsDown( K_CTRL ) ) {
			// [EN] Original upper bound: top must not exceed selected-1 (keeps one row before the selection). / [RU] Верхняя граница оригинала: top не больше selected-1 (оставляет одну строку перед выбором).
			if ( top > GetCurrentSel() - 1 ) {
				// [EN] Pull top up to selected-1 (may become negative; clamped later). / [RU] Подтянуть top к selected-1 (может стать отрицательным; ограничивается позже).
				top = GetCurrentSel() - 1;
			}
			// [EN] Original lower bound: top must be at least selected - numVisibleLines + 2. / [RU] Нижняя граница оригинала: top не меньше selected - numVisibleLines + 2.
			if ( top < GetCurrentSel() - numVisibleLines + 2 ) {
				// [EN] Push top down so the selected row stays inside the viewport (with original +2 margin). / [RU] Сдвинуть top вниз, чтобы выбранная строка оставалась в видимой области (с оригинальным запасом +2).
				top = GetCurrentSel() - numVisibleLines + 2;
			}
		}

		// [EN] Original cap: top at most Num()-2 (for N<2 can go negative, fixed just below). / [RU] Ограничение оригинала: top не больше Num()-2 (при N<2 может стать отрицательным, исправляется ниже).
		if ( top > listItems.Num() - 2 ) {
			// [EN] Clamp top to Num()-2. / [RU] Ограничить top значением Num()-2.
			top = listItems.Num() - 2;
		}
		// [EN] Never allow a negative top row. / [RU] Не допускать отрицательной верхней строки.
		if ( top < 0 ) {
			// [EN] Reset top to the first row. / [RU] Сбросить top на первую строку.
			top = 0;
		}
		// [EN] Synchronize slider thumb/value with top until HandleBuddyUpdate writes it back. / [RU] Синхронизировать значение/бегунок ползунка с top (HandleBuddyUpdate вернёт значение обратно).
		scroller->SetValue(top);
	// [EN] No scroll range: list fits and has no active scrollbar. / [RU] Диапазона прокрутки нет: список помещается и активная полоса не нужна.
	} else {
		// [EN] Force top to the first row. / [RU] Принудительно поставить top на первую строку.
		top = 0;
		// [EN] Reset slider value to 0. / [RU] Сбросить значение ползунка в 0.
		scroller->SetValue(0.0f);
	}

	// [EN] For every handled event except a left click, synthesize feedback to the base window. / [RU] Для каждого обработанного события кроме левого клика отправить обратную связь базовому окну.
	if ( key != K_MOUSE1 ) {
		// [EN] Existing comment translation: send a fake mouse click event so onAction gets run in our parents.
		// [RU] Перевод существующего комментария: отправить фиктивное событие клика мышью, чтобы в родителях сработал onAction.
		// Send a fake mouse click event so onAction gets run in our parents
		// [EN] Build a synthetic left-button press event via the system event generator. / [RU] Создать синтетическое событие нажатия левой кнопки через генератор системных событий.
		const sysEvent_t ev = sys->GenerateMouseButtonEvent( 1, true );
		// [EN] Pass synthetic press directly to base HandleEvent (triggers base click/action handling). / [RU] Передать синтетическое нажатие напрямую в базовый HandleEvent (запускает базовую обработку клика/действия).
		idWindow::HandleEvent(&ev, updateVisuals);
	}

	// [EN] Publish selection to GUI state: indexed keys when non-empty, otherwise _sel_0 = 0. / [RU] Опубликовать выбор в состоянии GUI: индексированные ключи, если не пусто, иначе _sel_0 = 0.
	if ( currentSel.Num() > 0 ) {
		// [EN] Write each selected row index to "<listName>_sel_<i>". / [RU] Записать каждый выбранный индекс в "<listName>_sel_<i>".
		for ( int i = 0; i < currentSel.Num(); i++ ) {
			// [EN] Set state int for selection slot i (older extra slots are not cleared when selection shrinks). / [RU] Задать целое состояния для слота выбора i (лишние старые слоты не очищаются при уменьшении выбора).
			gui->SetStateInt( va( "%s_sel_%i", listName.c_str(), i ), currentSel[i] );
		}
	// [EN] Empty selection: publish fallback primary index 0. / [RU] Пустой выбор: опубликовать запасной основной индекс 0.
	} else {
		// [EN] Store 0 in "<listName>_sel_0". / [RU] Записать 0 в "<listName>_sel_0".
		gui->SetStateInt( va( "%s_sel_0", listName.c_str() ), 0 );
	}
	// [EN] Publish number of selected rows in "<listName>_numsel". / [RU] Опубликовать число выбранных строк в "<listName>_numsel".
	gui->SetStateInt( va( "%s_numsel", listName.c_str() ), currentSel.Num() );

	// [EN] Return base/script result to the GUI event loop. / [RU] Вернуть результат базовой обработки/скрипта в цикл событий GUI.
	return ret;
}


/*
====================
idListWindow::ParseInternalVar
[EN] ParseInternalVar: reads list-specific properties from the .gui definition
     (case-insensitive names): "horizontal" (bool, layout orientation),
     "listname" (state prefix string), "tabstops" (string of column x offsets),
     "tabaligns" (string of column alignments), "multipleSel" (bool, enables
     Ctrl+click multi-selection), "tabVAligns", "tabTypes", "tabIconSizes",
     "tabIconVOffset" (strings parsed later in PostParse), and any property
     whose name starts with "mtr_" (a material name value registers an icon
     material in iconMaterials, marks it for GUI/resource tracking, sorts it
     as SS_GUI unless it is the defaulted fallback). Returns true when the
     property is consumed; otherwise delegates to idWindow::ParseInternalVar.
     Controls how the list looks and behaves; no direct gameplay effect.
@param _name [EN] Property name from the GUI file / [RU] Имя свойства из GUI-файла
@param src [EN] Parser positioned at the property value / [RU] Парсер на значении свойства
@return [EN] True if this class handled the property / [RU] true, если свойство обработано этим классом
[RU] ParseInternalVar: читает свойства списка из .gui-описания (имена без учёта
     регистра): "horizontal" (bool, ориентация), "listname" (префикс состояния),
     "tabstops" (строка x-смещений колонок), "tabaligns" (строка выравниваний),
     "multipleSel" (bool, включает Ctrl-мультивыбор), "tabVAligns", "tabTypes",
     "tabIconSizes", "tabIconVOffset" (строки, разбираемые позже в PostParse), а
     также любое свойство с именем, начинающимся на "mtr_" (значение — имя
     материала; регистрирует материал иконки в iconMaterials, помечает его для
     учёта ресурсов GUI и сортирует как SS_GUI, если это не запасной материал).
     Возвращает true, если свойство поглощено; иначе передаёт в
     idWindow::ParseInternalVar. Управляет видом и поведением списка; на геймплей
     напрямую не влияет.
====================
*/
bool idListWindow::ParseInternalVar(const char *_name, idParser *src) {
	// [EN] "horizontal": true selects horizontal list/scrollbar orientation. / [RU] "horizontal": true выбирает горизонтальную ориентацию списка/полосы прокрутки.
	if (idStr::Icmp(_name, "horizontal") == 0) {
		// [EN] Parse boolean orientation flag. / [RU] Разобрать булев флаг ориентации.
		horizontal = src->ParseBool();
		// [EN] Property consumed. / [RU] Свойство обработано.
		return true;
	}
	// [EN] "listname": prefix for all state keys of this list. / [RU] "listname": префикс всех ключей состояния этого списка.
	if (idStr::Icmp(_name, "listname") == 0) {
		// [EN] Parse the list name string. / [RU] Разобрать строку имени списка.
		ParseString(src, listName);
		// [EN] Property consumed. / [RU] Свойство обработано.
		return true;
	}
	// [EN] "tabstops": comma-separated x positions of tab columns. / [RU] "tabstops": x-позиции колонок через запятую.
	if (idStr::Icmp(_name, "tabstops") == 0) {
		// [EN] Store raw string for PostParse to tokenize. / [RU] Сохранить исходную строку для разбора в PostParse.
		ParseString(src, tabStopStr);
		// [EN] Property consumed. / [RU] Свойство обработано.
		return true;
	}
	// [EN] "tabaligns": comma-separated horizontal alignments of columns. / [RU] "tabaligns": горизонтальные выравнивания колонок через запятую.
	if (idStr::Icmp(_name, "tabaligns") == 0) {
		// [EN] Store raw alignment string. / [RU] Сохранить исходную строку выравниваний.
		ParseString(src, tabAlignStr);
		// [EN] Property consumed. / [RU] Свойство обработано.
		return true;
	}
	// [EN] "multipleSel": true enables Ctrl+click multi-selection toggling. / [RU] "multipleSel": true включает переключение мультивыбора по Ctrl+клику.
	if (idStr::Icmp(_name, "multipleSel") == 0) {
		// [EN] Parse boolean multi-selection flag. / [RU] Разобрать булев флаг множественного выбора.
		multipleSel = src->ParseBool();
		// [EN] Property consumed. / [RU] Свойство обработано.
		return true;
	}
	// [EN] "tabvaligns": comma-separated vertical alignments for icon cells (0 top, 1 center, 2 bottom). / [RU] "tabvaligns": вертикальные выравнивания иконок через запятую (0 верх, 1 центр, 2 низ).
	if(idStr::Icmp(_name, "tabvaligns") == 0) {
		// [EN] Store raw vertical-alignment string. / [RU] Сохранить исходную строку вертикальных выравниваний.
		ParseString(src, tabVAlignStr);
		// [EN] Property consumed. / [RU] Свойство обработано.
		return true;
	}
	// [EN] "tabTypes": comma-separated cell types (0 text, 1 icon); comparison ignores case. / [RU] "tabTypes": типы ячеек через запятую (0 текст, 1 иконка); сравнение без учёта регистра.
	if(idStr::Icmp(_name, "tabTypes") == 0) {
		// [EN] Store raw type string. / [RU] Сохранить исходную строку типов.
		ParseString(src, tabTypeStr);
		// [EN] Property consumed. / [RU] Свойство обработано.
		return true;
	}
	// [EN] "tabIconSizes": comma-separated icon width/height pairs for icon cells. / [RU] "tabIconSizes": пары ширина/высота иконок через запятую для ячеек-иконок.
	if(idStr::Icmp(_name, "tabIconSizes") == 0) {
		// [EN] Store raw icon-size string. / [RU] Сохранить исходную строку размеров иконок.
		ParseString(src, tabIconSizeStr);
		// [EN] Property consumed. / [RU] Свойство обработано.
		return true;
	}
	// [EN] "tabIconVOffset": comma-separated vertical icon offsets in pixels. / [RU] "tabIconVOffset": вертикальные смещения иконок в пикселях через запятую.
	if(idStr::Icmp(_name, "tabIconVOffset") == 0) {
		// [EN] Store raw offset string. / [RU] Сохранить исходную строку смещений.
		ParseString(src, tabIconVOffsetStr);
		// [EN] Property consumed. / [RU] Свойство обработано.
		return true;
	}

	// [EN] Local copy of the property name used for prefix detection. / [RU] Локальная копия имени свойства для проверки префикса.
	idStr strName = _name;
	// [EN] Dynamic icon material property: names beginning with "mtr_". / [RU] Динамическое свойство материала иконки: имена, начинающиеся с "mtr_".
	if(idStr::Icmp(strName.Left(4), "mtr_") == 0) {
		// [EN] Material asset name parsed from the property value. / [RU] Имя материала, разбираемое из значения свойства.
		idStr matName;
		// [EN] Resolved material pointer to store in the icon table. / [RU] Указатель на найденный материал для таблицы иконок.
		const idMaterial* mat;

		// [EN] Read the material name string from the GUI file. / [RU] Прочитать строку имени материала из GUI-файла.
		ParseString(src, matName);
		// [EN] Resolve the material through the declaration manager (expected non-NULL fallback in engine). / [RU] Найти материал через менеджер деклараций (в движке ожидается ненулевой запасной материал).
		mat = declManager->FindMaterial(matName);
		// [EN] Existing comment translation: mark image classification 1 just for resource tracking.
		//      Note: this dereferences mat before the null check on the next line (original order).
		// [RU] Перевод существующего комментария: пометить классификацию изображения 1 только для учёта ресурсов.
		//      Замечание: здесь mat разыменовывается до проверки на NULL в следующей строке (порядок оригинала).
		mat->SetImageClassifications( 1 );	// just for resource tracking
		// [EN] If the material exists and is not the defaulted fallback, give it GUI sort order. / [RU] Если материал существует и не является запасным по умолчанию, задать ему GUI-порядок сортировки.
		if ( mat && !mat->TestMaterialFlag( MF_DEFAULTED ) ) {
			// [EN] Draw the icon above world/other UI layers via GUI sort. / [RU] Рисовать иконку поверх мира/других слоёв UI через GUI-сортировку.
			mat->SetSort(SS_GUI );
		}
		// [EN] Store material in iconMaterials under the full property name _name (e.g. "mtr_..."). / [RU] Сохранить материал в iconMaterials под полным именем свойства _name (например "mtr_...").
		iconMaterials.Set(_name, mat);
		// [EN] Dynamic material property consumed. / [RU] Динамическое свойство материала обработано.
		return true;
	}

	// [EN] Unknown property: delegate to the base idWindow parser. / [RU] Неизвестное свойство: передать базовому парсеру idWindow.
	return idWindow::ParseInternalVar(_name, src);
}

/*
====================
idListWindow::GetWinVarByName
[EN] GetWinVarByName: idListWindow exposes no extra named GUI variables of its
     own, so lookup is forwarded unchanged to idWindow::GetWinVarByName with
     all arguments (name, fixup flag, optional owner output). This hook exists
     for GUI expression/register binding; list data lives in GUI state keys
     handled by UpdateList/HandleEvent instead. It only resolves variables and
     has no direct gameplay effect.
@param _name [EN] Variable name to resolve / [RU] Имя разрешаемой переменной
@param fixup [EN] Passed through to base lookup / [RU] Передаётся в базовый поиск
@param owner [EN] Optional output owner window / [RU] Необязательный выход: окно-владелец
@return [EN] Pointer to variable or NULL / [RU] Указатель на переменную или NULL
[RU] GetWinVarByName: idListWindow не добавляет собственных именованных
     GUI-переменных, поэтому поиск без изменений передаётся в
     idWindow::GetWinVarByName со всеми аргументами (имя, флаг fixup, необязательный
     выход owner). Хук нужен для привязки выражений/регистров GUI; данные списка
     живут в ключах состояния GUI, которыми занимаются UpdateList/HandleEvent. Только
     разрешает переменные и на геймплей напрямую не влияет.
====================
*/
idWinVar *idListWindow::GetWinVarByName(const char *_name, bool fixup, drawWin_t** owner) {
	// [EN] Forward lookup to base window implementation. / [RU] Передать поиск базовой реализации окна.
	return idWindow::GetWinVarByName(_name, fixup, owner);
}

/*
====================
idListWindow::PostParse
[EN] PostParse: finalizes the list after GUI properties are parsed. Calls
     idWindow::PostParse() first (computes base rectangles/state), then
     InitScroller(horizontal) to configure and attach the scrollbar child.
     Parses six comma-separated property strings (tabStopStr, tabAlignStr,
     tabVAlignStr, tabTypeStr, tabIconSizeStr, tabIconVOffsetStr) into local
     lists. Each uses a temporary idParser with LEXFL_NOFATALERRORS,
     LEXFL_NOSTRINGCONCAT and LEXFL_NOSTRINGESCAPECHARS, skips "," tokens and
     converts numbers with atoi/atof. Tab sizes read x, skip one token
     (intended comma) and read y as next token (return values not checked).
     Then for each tab stop i (c = tabStops.Num()) builds an idTabRect r:
     x = stop, w = nextStop - x - tabBorder (or -1 for the last column =
     extend to available width), align from tabAligns only when its count
     matches tabStops (otherwise 0), valign/type/iconSize/iconVOffset from the
     corresponding lists when non-empty else defaults (0 / TAB_TYPE_TEXT /
     zero vec2 / 0). Original quirk: each non-empty per-column list is indexed
     by i without checking its length, so a shorter list can index out of
     bounds; tabInfo is appended to without clearing first (repeated PostParse
     would duplicate columns). Finally sets WIN_CANFOCUS so the list can take
     keyboard focus. Affects layout/display of list columns and scrolling;
     no direct gameplay changes.
[RU] PostParse: завершает настройку списка после разбора свойств GUI. Сначала
     вызывает idWindow::PostParse() (базовые прямоугольники/состояние), затем
     InitScroller(horizontal) для настройки и присоединения полосы прокрутки.
     Разбирает шесть строк свойств через запятую (tabStopStr, tabAlignStr,
     tabVAlignStr, tabTypeStr, tabIconSizeStr, tabIconVOffsetStr) во временные
     списки. Каждая использует временный idParser с LEXFL_NOFATALERRORS,
     LEXFL_NOSTRINGCONCAT и LEXFL_NOSTRINGESCAPECHARS, пропускает токены "," и
     переводит числа через atoi/atof. Для размеров иконок читает x, пропускает
     один токен (задуманную запятую) и читает y следующим токеном (результаты
     чтения не проверяются). Затем для каждой позиции i (c = tabStops.Num())
     создаёт idTabRect r: x = stop, w = следующийStop - x - tabBorder (или -1 для
     последней колонки = до конца доступной ширины), align из tabAligns только при
     совпадении числа элементов с tabStops (иначе 0), valign/type/iconSize/
     iconVOffset из соответствующих списков при их непустоте, иначе значения по
     умолчанию (0 / TAB_TYPE_TEXT / нулевой vec2 / 0). Особенность оригинала:
     каждый непустой список колонок индексируется по i без проверки длины, поэтому
     короткий список может выйти за границы; tabInfo дополняется без очистки, и
     повторный PostParse продублирует колонки. В конце ставится WIN_CANFOCUS,
     чтобы список мог получать фокус клавиатуры. Влияет на раскладку/вид колонок и
     прокрутку; на геймплей напрямую не влияет.
====================
*/
void idListWindow::PostParse() {
	// [EN] Run base post-parse first (resolves base layout/rects needed for the scrollbar geometry). / [RU] Сначала выполнить базовый PostParse (вычисляет прямоугольники, нужные для геометрии полосы прокрутки).
	idWindow::PostParse();

	// [EN] Configure and insert the child slider using the parsed orientation. / [RU] Настроить и вставить дочерний ползунок с учётом разобранной ориентации.
	InitScroller(horizontal);

	// [EN] tabStops: parsed x offsets of each tab column. / [RU] tabStops: разобранные x-смещения каждой колонки.
	idList<int> tabStops;
	// [EN] tabAligns: parsed horizontal alignments per column. / [RU] tabAligns: разобранные горизонтальные выравнивания колонок.
	idList<int> tabAligns;
	// [EN] Parse "tabstops" only when the property string was provided. / [RU] Разбирать "tabstops", только если строка свойства задана.
	if (tabStopStr.Length()) {
		// [EN] Tokenizer over tabStopStr: commas stay separate tokens, errors are non-fatal, no string escapes/concat. / [RU] Токенизатор tabStopStr: запятые отдельные токены, ошибки не фатальны, без склеивания/экранирования строк.
		idParser src(tabStopStr, tabStopStr.Length(), "tabstops", LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS);
		// [EN] Temporary token read in the loop. / [RU] Временный токен, читаемый в цикле.
		idToken tok;
		// [EN] Read tokens until the string is exhausted. / [RU] Читать токены до исчерпания строки.
		while (src.ReadToken(&tok)) {
			// [EN] Skip comma separators. / [RU] Пропускать запятые-разделители.
			if (tok == ",") {
				// [EN] Continue with the next token. / [RU] Перейти к следующему токену.
				continue;
			}
			// [EN] Convert the numeric token to an integer tab stop and append. / [RU] Преобразовать числовой токен в целую позицию табуляции и добавить.
			tabStops.Append(atoi(tok));
		}
	}
	// [EN] Parse "tabaligns" string when present. / [RU] Разобрать строку "tabaligns", если она задана.
	if (tabAlignStr.Length()) {
		// [EN] Tokenizer for horizontal alignments (same flags as above). / [RU] Токенизатор горизонтальных выравниваний (те же флаги).
		idParser src(tabAlignStr, tabAlignStr.Length(), "tabaligns", LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS);
		// [EN] Temporary token for alignment list. / [RU] Временный токен для списка выравниваний.
		idToken tok;
		// [EN] Read all alignment tokens. / [RU] Прочитать все токены выравниваний.
		while (src.ReadToken(&tok)) {
			// [EN] Skip commas. / [RU] Пропускать запятые.
			if (tok == ",") {
				// [EN] Next token. / [RU] Следующий токен.
				continue;
			}
			// [EN] Append integer alignment (ALIGN_LEFT=0, CENTER=1, RIGHT=2). / [RU] Добавить целое выравнивание (ALIGN_LEFT=0, CENTER=1, RIGHT=2).
			tabAligns.Append(atoi(tok));
		}
	}
	// [EN] tabVAligns: parsed vertical alignments for icon cells. / [RU] tabVAligns: разобранные вертикальные выравнивания ячеек-иконок.
	idList<int> tabVAligns;
	// [EN] Parse "tabvaligns" string when present. / [RU] Разобрать строку "tabvaligns", если она задана.
	if (tabVAlignStr.Length()) {
		// [EN] Tokenizer for vertical alignments. / [RU] Токенизатор вертикальных выравниваний.
		idParser src(tabVAlignStr, tabVAlignStr.Length(), "tabvaligns", LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS);
		// [EN] Temporary token for vertical alignments. / [RU] Временный токен вертикальных выравниваний.
		idToken tok;
		// [EN] Read all vertical alignment tokens. / [RU] Прочитать все токены вертикальных выравниваний.
		while (src.ReadToken(&tok)) {
			// [EN] Skip commas. / [RU] Пропускать запятые.
			if (tok == ",") {
				// [EN] Next token. / [RU] Следующий токен.
				continue;
			}
			// [EN] Append integer vertical alignment (0 top, 1 center, 2 bottom). / [RU] Добавить целое вертикальное выравнивание (0 верх, 1 центр, 2 низ).
			tabVAligns.Append(atoi(tok));
		}
	}

	// [EN] tabTypes: parsed cell types per column (TAB_TYPE_TEXT=0, TAB_TYPE_ICON=1). / [RU] tabTypes: разобранные типы ячеек колонок (TAB_TYPE_TEXT=0, TAB_TYPE_ICON=1).
	idList<int> tabTypes;
	// [EN] Parse "tabTypes" string when present. / [RU] Разобрать строку "tabTypes", если она задана.
	if (tabTypeStr.Length()) {
		// [EN] Tokenizer for cell types. / [RU] Токенизатор типов ячеек.
		idParser src(tabTypeStr, tabTypeStr.Length(), "tabtypes", LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS);
		// [EN] Temporary token for cell types. / [RU] Временный токен типов ячеек.
		idToken tok;
		// [EN] Read all type tokens. / [RU] Прочитать все токены типов.
		while (src.ReadToken(&tok)) {
			// [EN] Skip commas. / [RU] Пропускать запятые.
			if (tok == ",") {
				// [EN] Next token. / [RU] Следующий токен.
				continue;
			}
			// [EN] Append integer cell type. / [RU] Добавить целый тип ячейки.
			tabTypes.Append(atoi(tok));
		}
	}
	// [EN] tabSizes: parsed icon size pairs (width, height) per column. / [RU] tabSizes: разобранные пары размеров иконок (ширина, высота) по колонкам.
	idList<idVec2> tabSizes;
	// [EN] Parse "tabIconSizes" string when present. / [RU] Разобрать строку "tabIconSizes", если она задана.
	if (tabIconSizeStr.Length()) {
		// [EN] Tokenizer for icon sizes; pairs are read as x, skipped separator, y. / [RU] Токенизатор размеров иконок; пары читаются как x, пропущенный разделитель, y.
		idParser src(tabIconSizeStr, tabIconSizeStr.Length(), "tabiconsizes", LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS);
		// [EN] Temporary token for sizes. / [RU] Временный токен размеров.
		idToken tok;
		// [EN] Iterate size tokens. / [RU] Перебирать токены размеров.
		while (src.ReadToken(&tok)) {
			// [EN] Skip commas. / [RU] Пропускать запятые.
			if (tok == ",") {
				// [EN] Next token. / [RU] Следующий токен.
				continue;
			}
			// [EN] One icon size vector (x = width, y = height in pixels). / [RU] Вектор размера одной иконки (x — ширина, y — высота в пикселях).
			idVec2 size;
			// [EN] First token is icon width. / [RU] Первый токен — ширина иконки.
			size.x = atoi(tok);

			// [EN] Existing comment translation: intended comma separator token; its read result is ignored. / [RU] Перевод существующего комментария: предполагаемая запятая-разделитель; результат чтения не проверяется.
			src.ReadToken(&tok);	//","
			// [EN] Next token is expected to be the icon height (read result unchecked). / [RU] Следующий токен должен быть высотой иконки (результат чтения не проверяется).
			src.ReadToken(&tok);

			// [EN] Convert second value to icon height. / [RU] Преобразовать второе значение в высоту иконки.
			size.y = atoi(tok);
			// [EN] Store the parsed size pair. / [RU] Сохранить разобранную пару размеров.
			tabSizes.Append(size);
		}
	}

	// [EN] tabIconVOffsets: parsed extra vertical icon offsets in pixels. / [RU] tabIconVOffsets: разобранные доп. вертикальные смещения иконок в пикселях.
	idList<float> tabIconVOffsets;
	// [EN] Parse "tabIconVOffset" string when present. / [RU] Разобрать строку "tabIconVOffset", если она задана.
	if (tabIconVOffsetStr.Length()) {
		// [EN] Tokenizer for icon vertical offsets. / [RU] Токенизатор вертикальных смещений иконок.
		idParser src(tabIconVOffsetStr, tabIconVOffsetStr.Length(), "tabiconvoffsets", LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS);
		// [EN] Temporary token for offsets. / [RU] Временный токен смещений.
		idToken tok;
		// [EN] Read all offset tokens. / [RU] Прочитать все токены смещений.
		while (src.ReadToken(&tok)) {
			// [EN] Skip commas. / [RU] Пропускать запятые.
			if (tok == ",") {
				// [EN] Next token. / [RU] Следующий токен.
				continue;
			}
			// [EN] Append floating-point vertical offset. / [RU] Добавить дробное вертикальное смещение.
			tabIconVOffsets.Append(atof(tok));
		}
	}

	// [EN] Number of tab columns equals number of stops. / [RU] Число колонок равно числу позиций табуляции.
	int c = tabStops.Num();
	// [EN] Use horizontal alignments only if tabAligns has exactly the same count as tabStops. / [RU] Использовать горизонтальные выравнивания, только если tabAligns совпадает по числу с tabStops.
	bool doAligns = (tabAligns.Num() == tabStops.Num());
	// [EN] Build one idTabRect descriptor per tab stop. / [RU] Построить одно описание idTabRect на каждую позицию табуляции.
	for (int i = 0; i < c; i++) {
		// [EN] Descriptor for column i (default-initialized rectangle/fields). / [RU] Описание колонки i (поля инициализируются конструктором по умолчанию).
		idTabRect r;
		// [EN] Column start x relative to textRect.x. / [RU] Начало колонки по x относительно textRect.x.
		r.x = tabStops[i];
		// [EN] Width: gap to next stop minus tabBorder; last column uses -1 = extend to available width. / [RU] Ширина: расстояние до следующей позиции минус tabBorder; последняя колонка -1 = до доступной ширины.
		r.w = (i < c - 1) ? tabStops[i+1] - r.x - tabBorder : -1;
		// [EN] Horizontal alignment if counts matched, otherwise left/default 0. / [RU] Горизонтальное выравнивание при совпадении числа, иначе 0 по умолчанию.
		r.align = (doAligns) ? tabAligns[i] : 0;
		// [EN] Vertical alignment for icon cells when tabVAligns non-empty. / [RU] Вертикальное выравнивание иконок, если tabVAligns не пуст.
		if(tabVAligns.Num() > 0) {
			// [EN] Use tabVAligns[i] (original code checks only non-empty, not that i < Num()). / [RU] Взять tabVAligns[i] (оригинал проверяет только непустоту, а не i < Num()).
			r.valign = tabVAligns[i];
		// [EN] No vertical alignment list: default top (0). / [RU] Нет списка вертикальных выравниваний: по умолчанию верх (0).
		} else {
			// [EN] Default vertical alignment 0 (top). / [RU] Вертикальное выравнивание по умолчанию 0 (верх).
			r.valign = 0;
		}
		// [EN] Cell type per column when tabTypes non-empty. / [RU] Тип ячейки колонки, если tabTypes не пуст.
		if(tabTypes.Num() > 0) {
			// [EN] Use tabTypes[i] (length not checked against c; original behavior). / [RU] Взять tabTypes[i] (длина не проверяется против c; так в оригинале).
			r.type = tabTypes[i];
		// [EN] No tabTypes list: default to text cells. / [RU] Нет списка tabTypes: по умолчанию текстовые ячейки.
		} else {
			// [EN] Default cell type is text. / [RU] Тип ячейки по умолчанию — текст.
			r.type = TAB_TYPE_TEXT;
		}
		// [EN] Icon size per column when tabSizes non-empty. / [RU] Размер иконки колонки, если tabSizes не пуст.
		if(tabSizes.Num() > 0) {
			// [EN] Use tabSizes[i] (length not checked against c; original behavior). / [RU] Взять tabSizes[i] (длина не проверяется против c; так в оригинале).
			r.iconSize = tabSizes[i];
		// [EN] No icon sizes: default zero size. / [RU] Нет размеров иконок: нулевой размер по умолчанию.
		} else {
			// [EN] Set icon size to (0,0). / [RU] Задать размер иконки (0,0).
			r.iconSize.Zero();
		}
		// [EN] Extra vertical icon offset when tabIconVOffsets non-empty. / [RU] Доп. вертикальное смещение иконки, если tabIconVOffsets не пуст.
		if(tabIconVOffsets.Num() > 0 ) {
			// [EN] Use tabIconVOffsets[i] (length not checked against c; original behavior). / [RU] Взять tabIconVOffsets[i] (длина не проверяется против c; так в оригинале).
			r.iconVOffset = tabIconVOffsets[i];
		// [EN] No offsets list: default zero offset. / [RU] Нет списка смещений: нулевое смещение по умолчанию.
		} else {
			// [EN] Default offset 0 pixels. / [RU] Смещение по умолчанию 0 пикселей.
			r.iconVOffset = 0;
		}
		// [EN] Append descriptor to tabInfo (not cleared first; repeated PostParse duplicates). / [RU] Добавить описание в tabInfo (без предварительной очистки; повторный PostParse дублирует).
		tabInfo.Append(r);
	}
	// [EN] Allow the list window to receive keyboard focus. / [RU] Разрешить окну списка получать фокус клавиатуры.
	flags |= WIN_CANFOCUS;
}

/*
====================
idListWindow::InitScroller
[EN] InitScroller: configures the child idSliderWindow as the list scrollbar.
     Existing comment notes it is the same approach as in idEditWindow. Local
     names: thumbImage is always "guis/assets/scrollbar_thumb.tga"; barImage
     defaults to vertical "guis/assets/scrollbarv.tga"; scrollerName defaults
     to "_scrollerWinV". When horizontal is true it switches to
     "guis/assets/scrollbarh.tga" and "_scrollerWinH". Finds the bar material
     (expected non-NULL), sorts it as SS_GUI and sets sizeBias: first from the
     bar image width (vertical thickness), then for horizontal from the bar
     image height. Builds scrollRect: horizontal bar along the bottom of
     clientRect (x=0, y=clientRect.h-sizeBias, w=clientRect.w, h=sizeBias);
     vertical bar on the right (x=clientRect.w-sizeBias, y=0, w=sizeBias,
     h=clientRect.h). Calls scroller->InitWithDefaults(name, rect, foreColor,
     matColor, background material name, thumbImage, vertical=!horizontal,
     scrollbar=true) to set its look/behavior, inserts it as a child (NULL
     before = appended) and sets this list as its buddy so slider changes call
     HandleBuddyUpdate(). Original comment translation: "This is the same as
     in idEditWindow". Affects only UI scrolling of the list.
@param horizontal [EN] True = horizontal scrollbar at bottom, false = vertical at right / [RU] true — горизонтальная полоса снизу, false — вертикальная справа
[RU] InitScroller: настраивает дочерний idSliderWindow как полосу прокрутки
     списка. Существующий комментарий отмечает, что подход тот же, что в
     idEditWindow. Локальные имена: thumbImage всегда
     "guis/assets/scrollbar_thumb.tga"; barImage по умолчанию вертикальный
     "guis/assets/scrollbarv.tga"; scrollerName по умолчанию "_scrollerWinV".
     При horizontal == true берутся "guis/assets/scrollbarh.tga" и
     "_scrollerWinH". Находит материал полосы (ожидается ненулевым), сортирует
     как SS_GUI и задаёт sizeBias: сначала по ширине изображения полосы (толщина
     вертикальной), затем для горизонтальной — по высоте изображения. Строит
     scrollRect: горизонтальная полоса вдоль низа clientRect (x=0,
     y=clientRect.h-sizeBias, w=clientRect.w, h=sizeBias); вертикальная справа
     (x=clientRect.w-sizeBias, y=0, w=sizeBias, h=clientRect.h). Вызывает
     scroller->InitWithDefaults(имя, прямоугольник, foreColor, matColor, имя
     материала фона, thumbImage, vertical=!horizontal, scrollbar=true), затем
     вставляет ползунок как дочернее окно (NULL before = в конец) и назначает
     этот список его buddy, чтобы изменения ползунка вызывали
     HandleBuddyUpdate(). Перевод исходного комментария: «то же самое, что в
     idEditWindow». Влияет только на UI-прокрутку списка.
====================
*/
/*
================
idListWindow::InitScroller

This is the same as in idEditWindow
================
*/
void idListWindow::InitScroller( bool horizontal )
{
	// [EN] Thumb image asset for the draggable scrollbar handle. / [RU] Изображение бегунка полосы прокрутки.
	const char *thumbImage = "guis/assets/scrollbar_thumb.tga";
	// [EN] Default bar background material (vertical scrollbar). / [RU] Материал фона полосы по умолчанию (вертикальная прокрутка).
	const char *barImage = "guis/assets/scrollbarv.tga";
	// [EN] Default child window name for the vertical scrollbar. / [RU] Имя дочернего окна по умолчанию для вертикальной полосы.
	const char *scrollerName = "_scrollerWinV";

	// [EN] Horizontal orientation overrides background and child name. / [RU] Горизонтальная ориентация меняет фон и имя дочернего окна.
	if (horizontal) {
		// [EN] Horizontal bar image. / [RU] Изображение горизонтальной полосы.
		barImage = "guis/assets/scrollbarh.tga";
		// [EN] Name of the horizontal scrollbar child. / [RU] Имя дочернего окна горизонтальной полосы.
		scrollerName = "_scrollerWinH";
	}

	// [EN] Resolve the scrollbar background material (expected valid engine material). / [RU] Найти материал фона полосы прокрутки (ожидается валидный материал движка).
	const idMaterial *mat = declManager->FindMaterial( barImage );
	// [EN] Sort the bar material as GUI so it draws above world layers. / [RU] Сортировать материал полосы как GUI, чтобы он рисовался поверх мира.
	mat->SetSort( SS_GUI );
	// [EN] Initial thickness = bar image width (used for the vertical bar; overwritten for horizontal). / [RU] Начальная толщина = ширина изображения полосы (для вертикальной; для горизонтальной перезаписывается).
	sizeBias = mat->GetImageWidth();

	// [EN] Destination rectangle of the scrollbar child inside clientRect. / [RU] Прямоугольник полосы прокрутки внутри clientRect.
	idRectangle scrollRect;
	// [EN] Horizontal layout places the bar along the bottom edge. / [RU] Горизонтальная раскладка ставит полосу вдоль нижнего края.
	if (horizontal) {
		// [EN] Horizontal bar thickness is the image height. / [RU] Толщина горизонтальной полосы — высота изображения.
		sizeBias = mat->GetImageHeight();
		// [EN] Bar starts at the left edge. / [RU] Полоса начинается у левого края.
		scrollRect.x = 0;
		// [EN] Bar sits at the bottom of the client area. / [RU] Полоса расположена у низа клиентской области.
		scrollRect.y = (clientRect.h - sizeBias);
		// [EN] Bar spans the full client width. / [RU] Полоса занимает всю ширину клиентской области.
		scrollRect.w = clientRect.w;
		// [EN] Bar height equals its thickness. / [RU] Высота полосы равна её толщине.
		scrollRect.h = sizeBias;
	// [EN] Vertical layout places the bar on the right edge. / [RU] Вертикальная раскладка ставит полосу у правого края.
	} else {
		// [EN] Bar starts at the right edge (clientRect.w - thickness). / [RU] Полоса начинается у правого края (clientRect.w - толщина).
		scrollRect.x = (clientRect.w - sizeBias);
		// [EN] Bar starts at the top edge. / [RU] Полоса начинается у верхнего края.
		scrollRect.y = 0;
		// [EN] Bar width equals its thickness. / [RU] Ширина полосы равна её толщине.
		scrollRect.w = sizeBias;
		// [EN] Bar spans the full client height. / [RU] Полоса занимает всю высоту клиентской области.
		scrollRect.h = clientRect.h;
	}

	// [EN] Initialize child slider: name, rect, colors, bar background name, thumb image, vertical=!horizontal, scrollbar mode=true. / [RU] Инициализировать дочерний ползунок: имя, прямоугольник, цвета, имя фона, изображение бегунка, vertical=!horizontal, режим scrollbar=true.
	scroller->InitWithDefaults(scrollerName, scrollRect, foreColor, matColor, mat->GetName(), thumbImage, !horizontal, true);
	// [EN] Insert slider as a child (NULL before = append); parent now owns and deletes it. / [RU] Вставить ползунок как дочернее окно (NULL before = в конец); теперь родитель владеет им и удаляет его.
	InsertChild(scroller, NULL);
	// [EN] Register this list as the slider's buddy so slider changes update top. / [RU] Назначить этот список buddy-окном ползунка, чтобы изменения ползунка обновляли top.
	scroller->SetBuddy(this);
}

/*
====================
idListWindow::Draw
[EN] Draw: renders the visible rows of listItems starting at index top up to
     count, stopping once the next row's y passes bottom. Locals: color is the
     current row's text color; work is a buffer for a tab cell substring;
     count = listItems.Num(); rect starts as textRect (x/y/w/h of the row);
     scale = textScale; lineHeight = scaled max character height (row pitch);
     bottom = textRect.Bottom(); width = textRect.w. If scroller->GetHigh()>0
     (scrollbar active), horizontal reserves sizeBias at the bottom (bottom -=
     sizeBias), otherwise vertical reserves it on the right (width -= sizeBias;
     rect.w = width). If events are disabled or the cursor is outside the
     window, hover is cleared. For each row: if selected, fills a
     lineHeight-tall rectangle at rect.y+pixelOffset in borderColor, and when
     WIN_FOCUS is set also outlines it 1 px with borderColor at alpha 1.
     Hover test uses rect.y+1, height lineHeight-1 and (hover && !noEvents &&
     Contains(rect,cursor)) to pick hoverColor, otherwise foreColor. Then
     rect.h = lineHeight+pixelOffset and rect.y restored for drawing. With
     tabInfo: splits the item by '\t' into cells, one per tabInfo column; if
     there are more cells than columns logs common->Warning and breaks. Each
     cell sets rect.x = textRect.x + tab.x, rect.w = tab.w (or width - tab.x
     when tab.w == -1), pushes a clip rect, draws text (DrawText with align,
     no wrap, cursor -1) or icon (material looked up in iconMaterials by cell
     text, fallback "_default"; empty text draws nothing; iconRect size from
     tab.iconSize, aligned horizontally LEFT/CENTER/RIGHT and vertically
     top/center/bottom plus iconVOffset; drawn with hardcoded opaque white
     tint) then pops the clip. Original quirk: if an item has no '\t', Find
     returns -1 and Mid clears work first; the next iteration then uses
     stop=Length() and may draw the whole text in the next column (or log the
     column-exceeded warning if only one column exists). After the row's tabs,
     rect.x/w are restored to textRect.x/width. Without tabInfo: draws the
     whole item left-aligned (align 0), no wrap, cursor -1. Finally advances
     rect.y by lineHeight and breaks when rect.y > bottom (the row starting
     beyond bottom is skipped; rows starting at/before bottom are drawn).
     Rendering only: affects what the player sees in menus/lists.
@param time [EN] Current GUI time in ms (unused) / [RU] Текущее время GUI в мс (не используется)
@param x [EN] Parent-relative x offset (unused; textRect is used) / [RU] Смещение x относительно родителя (не используется; берётся textRect)
@param y [EN] Parent-relative y offset (unused) / [RU] Смещение y относительно родителя (не используется)
[RU] Draw: рисует видимые строки listItems начиная с индекса top до count,
     останавливаясь, когда y следующей строки превысит bottom. Локальные:
     color — цвет текста текущей строки; work — буфер подстроки ячейки; count =
     listItems.Num(); rect изначально textRect (x/y/w/h строки); scale =
     textScale; lineHeight = высота символа с масштабом (шаг строк); bottom =
     textRect.Bottom(); width = textRect.w. Если scroller->GetHigh()>0 (полоса
     активна), при horizontal резервируется sizeBias снизу (bottom -= sizeBias),
     иначе справа (width -= sizeBias; rect.w = width). Если события отключены
     или курсор вне окна, hover сбрасывается. Для каждой строки: если выбрана —
     заливка высотой lineHeight в borderColor на y+pixelOffset, а при WIN_FOCUS
     ещё рамка 1 px цветом borderColor с альфой 1. Проверка наведения использует
     rect.y+1, высоту lineHeight-1 и (hover && !noEvents && Contains(rect,cursor))
     для выбора hoverColor, иначе foreColor. Затем rect.h = lineHeight+pixelOffset
     и rect.y восстанавливается для рисования. При tabInfo: строка делится по '\t'
     на ячейки по колонкам tabInfo; если ячеек больше колонок — предупреждение
     common->Warning и break. Для ячейки rect.x = textRect.x + tab.x, rect.w =
     tab.w (или width - tab.x при tab.w == -1), добавляется clip rect, рисуется
     текст (DrawText с align, без переноса, cursor -1) или иконка (материал из
     iconMaterials по тексту ячейки, запасной "_default"; пустой текст ничего не
     рисует; размер iconRect из tab.iconSize, выравнивание по горизонтали
     LEFT/CENTER/RIGHT и вертикали верх/центр/низ + iconVOffset; рисуется
     фиксированным непрозрачным белым цветом), затем clip снимается. Особенность
     оригинала: если в элементе нет '\t', Find вернёт -1 и Mid сначала очистит
     work; на следующей итерации stop=Length() и всё слово может нарисоваться в
     следующей колонке (или будет предупреждение о превышении числа колонок,
     если колонка одна). После колонок rect.x/w восстанавливаются в textRect.x/width.
     Без tabInfo строка рисуется целиком с выравниванием влево (0), без переноса,
     cursor -1. В конце rect.y += lineHeight и break при rect.y > bottom (строка,
     начинающаяся за bottom, пропускается; начинающиеся на/до bottom рисуются).
     Только отрисовка: влияет на то, что игрок видит в меню/списках.
====================
*/
void idListWindow::Draw(int time, float x, float y) {
	// [EN] Text color for the current row (hoverColor or foreColor). / [RU] Цвет текста текущей строки (hoverColor или foreColor).
	idVec4 color;
	// [EN] Substring buffer for one tab-separated cell. / [RU] Буфер подстроки одной ячейки, разделённой табуляцией.
	idStr work;
	// [EN] Snapshot of total list item count. / [RU] Снимок общего числа элементов списка.
	int count = listItems.Num();
	// [EN] Working row rectangle initialized from textRect. / [RU] Рабочий прямоугольник строки, инициализированный из textRect.
	idRectangle rect = textRect;
	// [EN] Text scale factor from the window. / [RU] Масштаб текста окна.
	float scale = textScale;
	// [EN] Row pitch in pixels (scaled max glyph height). / [RU] Шаг строки в пикселях (высота символа с учётом масштаба).
	float lineHeight = GetMaxCharHeight();

	// [EN] Bottom drawing boundary (list ends here). / [RU] Нижняя граница рисования (здесь заканчивается список).
	float bottom = textRect.Bottom();
	// [EN] Available drawing width (shrinks if a vertical scrollbar is active). / [RU] Доступная ширина рисования (уменьшается при активной вертикальной полосе).
	float width = textRect.w;

	// [EN] Reserve room for the scrollbar only when its range is non-zero. / [RU] Резервировать место под полосу прокрутки только при ненулевом её диапазоне.
	if ( scroller->GetHigh() > 0.0f ) {
		// [EN] Horizontal scrollbar takes a strip at the bottom. / [RU] Горизонтальная полоса занимает полосу снизу.
		if ( horizontal ) {
			// [EN] Move bottom boundary up by scrollbar thickness. / [RU] Поднять нижнюю границу на толщину полосы прокрутки.
			bottom -= sizeBias;
		// [EN] Vertical scrollbar takes a strip at the right. / [RU] Вертикальная полоса занимает полосу справа.
		} else {
			// [EN] Reduce available width by scrollbar thickness. / [RU] Уменьшить доступную ширину на толщину полосы прокрутки.
			width -= sizeBias;
			// [EN] Apply reduced width to the working row rectangle. / [RU] Применить уменьшенную ширину к рабочему прямоугольнику строки.
			rect.w = width;
		}
	}

	// [EN] Clear hover if events are off or cursor left the window (otherwise hover was set by mouse routing). / [RU] Сбросить hover, если события отключены или курсор вне окна (иначе hover выставлен маршрутизацией мыши).
	if ( noEvents || !Contains(gui->CursorX(), gui->CursorY()) ) {
		// [EN] Window is not hovered. / [RU] Окно не находится под курсором.
		hover = false;
	}

	// [EN] Draw rows from top until count or below-bottom break. / [RU] Рисовать строки с top до count или до выхода за bottom.
	for (int i = top; i < count; i++) {
		// [EN] Selected row gets a background fill (and focus outline). / [RU] Выбранная строка получает заливку фона (и рамку при фокусе).
		if ( IsSelected( i ) ) {
			// [EN] Selection fill height = one line. / [RU] Высота заливки выбора = одна строка.
			rect.h = lineHeight;
			// [EN] Fill selected row with borderColor, offset down by pixelOffset. / [RU] Залить выбранную строку цветом borderColor со смещением вниз на pixelOffset.
			dc->DrawFilledRect(rect.x, rect.y + pixelOffset, rect.w, rect.h, borderColor);
			// [EN] Focused window also draws an outline around the selected row. / [RU] Окно в фокусе дополнительно рисует рамку вокруг выбранной строки.
			if ( flags & WIN_FOCUS ) {
				// [EN] Inner color variable shadows outer color: outline color from borderColor. / [RU] Внутренняя переменная цвета затеняет внешнюю: цвет рамки из borderColor.
				idVec4 color = borderColor;
				// [EN] Focus outline uses full alpha 1.0. / [RU] Рамка фокуса использует полную альфу 1.0.
				color.w = 1.0f;
				// [EN] Draw 1-pixel focus border around the selected row. / [RU] Нарисовать рамку фокуса толщиной 1 пиксель вокруг выбранной строки.
				dc->DrawRect(rect.x, rect.y + pixelOffset, rect.w, rect.h, 1.0f, color );
			}
		}
		// [EN] Shift the row rect down 1 px for the hover hit-test below. / [RU] Сдвинуть прямоугольник строки вниз на 1 px для проверки наведения ниже.
		rect.y ++;
		// [EN] Hover hit-test height is one line minus 1 px (avoids touching the next row). / [RU] Высота проверки наведения — строка минус 1 px (чтобы не задевать следующую строку).
		rect.h = lineHeight - 1;
		// [EN] Hovered when window is hovered, events enabled and cursor is inside this row rect. / [RU] Наведение: окно под курсором, события включены и курсор внутри прямоугольника этой строки.
		if ( hover && !noEvents && Contains(rect, gui->CursorX(), gui->CursorY()) ) {
			// [EN] Use hover color for the hovered row's text. / [RU] Использовать hoverColor для текста строки под курсором.
			color = hoverColor;
		// [EN] Not hovered: use normal foreground color. / [RU] Без наведения: обычный цвет текста.
		} else {
			// [EN] Normal text color. / [RU] Обычный цвет текста.
			color = foreColor;
		}
		// [EN] Expand drawing rect height by pixelOffset for text/cell layout. / [RU] Увеличить высоту прямоугольника рисования на pixelOffset для текста/ячеек.
		rect.h = lineHeight + pixelOffset;
		// [EN] Restore row top y (undo the hover-test +1). / [RU] Восстановить верхнюю y строки (отменить +1 для проверки наведения).
		rect.y --;

		// [EN] Tabbed mode: draw item as tab-separated cells according to tabInfo. / [RU] Режим колонок: рисовать элемент как ячейки через '\t' по tabInfo.
		if ( tabInfo.Num() > 0 ) {
			// [EN] Start index of current cell substring in the item string. / [RU] Начальный индекс подстроки текущей ячейки в строке элемента.
			int start = 0;
			// [EN] Current tab/column index into tabInfo. / [RU] Текущий индекс колонки/вкладки в tabInfo.
			int tab = 0;
			// [EN] Index of the first '\t' (or -1 if none). / [RU] Индекс первого '\t' (или -1, если его нет).
			int stop = listItems[i].Find('\t', 0);
			// [EN] Loop over cells while start is before the item end. / [RU] Перебирать ячейки, пока start не дошёл до конца строки.
			while ( start < listItems[i].Length() ) {
				// [EN] More cells than configured columns: warn and stop. / [RU] Ячеек больше, чем настроенных колонок: предупредить и остановиться.
				if ( tab >= tabInfo.Num() ) {
					// [EN] Log warning with GUI source file and window name; original message text kept. / [RU] Вывести предупреждение с файлом GUI и именем окна; исходный текст сообщения сохранён.
					common->Warning( "idListWindow::Draw: gui '%s' window '%s' tabInfo.Num() exceeded", gui->GetSourceFile(), name.c_str() );
					// [EN] Stop drawing remaining cells for this row. / [RU] Прекратить рисование остальных ячеек этой строки.
					break;
				}
				// [EN] Extract cell text from start for stop-start chars into work (cleared first by Mid). / [RU] Извлечь текст ячейки от start длиной stop-start в work (Mid сначала очищает буфер).
				listItems[i].Mid(start, stop - start, work);

				// [EN] Cell x = textRect left + configured tab offset. / [RU] X ячейки = левый край textRect + смещение колонки.
				rect.x = textRect.x + tabInfo[tab].x;
				// [EN] Cell width: tab.w, or remaining width for the last column (w == -1). / [RU] Ширина ячейки: tab.w или оставшаяся ширина для последней колонки (w == -1).
				rect.w = (tabInfo[tab].w == -1) ? width - tabInfo[tab].x : tabInfo[tab].w;
				// [EN] Clip drawing to the cell rectangle so text/icons cannot spill into neighbors. / [RU] Обрезать рисование по прямоугольнику ячейки, чтобы текст/иконки не залезали в соседние.
				dc->PushClipRect( rect );

				// [EN] Text cell: draw cell text with column alignment, no wrap and no cursor. / [RU] Текстовая ячейка: нарисовать текст с выравниванием колонки, без переноса и курсора.
				if ( tabInfo[tab].type == TAB_TYPE_TEXT ) {
					// [EN] DrawText(work, scale, align, color, rect, wrap=false, cursor=-1). / [RU] DrawText(work, scale, align, color, rect, wrap=false, cursor=-1).
					dc->DrawText(work, scale, tabInfo[tab].align, color, rect, false, -1);
				// [EN] Icon cell: draw icon material for non-empty cell text. / [RU] Ячейка-иконка: нарисовать материал иконки для непустого текста ячейки.
				} else if (tabInfo[tab].type == TAB_TYPE_ICON) {

					// [EN] Output pointer from iconMaterials.Get (points to stored material pointer). / [RU] Выходной указатель iconMaterials.Get (указывает на сохранённый указатель материала).
					const idMaterial	**hashMat;
					// [EN] Final material chosen for drawing (table entry or fallback). / [RU] Итоговый материал для рисования (запись таблицы или запасной).
					const idMaterial	*iconMat;

					// [EN] Existing comment translation: leaving the icon name empty doesn't draw anything.
					// [RU] Перевод существующего комментария: пустое имя иконки ничего не рисует.
					// leaving the icon name empty doesn't draw anything
					// [EN] Draw only when cell text (icon key) is non-empty. / [RU] Рисовать только если текст ячейки (ключ иконки) не пуст.
					if ( work[0] != '\0' ) {

						// [EN] Look up cell text in iconMaterials; missing key falls back to default material. / [RU] Искать текст ячейки в iconMaterials; при отсутствии ключа — запасной материал по умолчанию.
						if ( iconMaterials.Get(work, &hashMat) == false ) {
							// [EN] Fallback icon material "_default". / [RU] Запасной материал иконки "_default".
							iconMat = declManager->FindMaterial("_default");
						// [EN] Key found in the material table. / [RU] Ключ найден в таблице материалов.
						} else {
							// [EN] Dereference stored pointer to get the idMaterial. / [RU] Разыменовать сохранённый указатель, получив idMaterial.
							iconMat = *hashMat;
						}

						// [EN] Destination rectangle of the icon; default ctor zeroes fields. / [RU] Прямоугольник назначения иконки; конструктор по умолчанию обнуляет поля.
						idRectangle iconRect;
						// [EN] Icon width from tabInfo iconSize.x. / [RU] Ширина иконки из tabInfo.iconSize.x.
						iconRect.w = tabInfo[tab].iconSize.x;
						// [EN] Icon height from tabInfo iconSize.y. / [RU] Высота иконки из tabInfo.iconSize.y.
						iconRect.h = tabInfo[tab].iconSize.y;

						// [EN] Horizontal alignment LEFT: icon at cell left. / [RU] Горизонтальное выравнивание LEFT: иконка у левого края ячейки.
						if(tabInfo[tab].align == idDeviceContext::ALIGN_LEFT) {
							// [EN] Align icon x to cell rect.x. / [RU] Выровнять x иконки по rect.x ячейки.
							iconRect.x = rect.x;
						// [EN] Horizontal alignment CENTER: icon centered in cell width. / [RU] Горизонтальное выравнивание CENTER: иконка по центру ширины ячейки.
						} else if (tabInfo[tab].align == idDeviceContext::ALIGN_CENTER) {
							// [EN] Center icon horizontally within rect. / [RU] Отцентрировать иконку по горизонтали в rect.
							iconRect.x = rect.x + rect.w/2.0f - iconRect.w/2.0f;
						// [EN] Horizontal alignment RIGHT: icon flush with cell right edge. / [RU] Горизонтальное выравнивание RIGHT: иконка у правого края ячейки.
						} else if (tabInfo[tab].align == idDeviceContext::ALIGN_RIGHT) {
							// [EN] Right-align icon: cell right minus icon width. / [RU] Выровнять иконку вправо: правый край ячейки минус ширина иконки.
							iconRect.x  = rect.x + rect.w - iconRect.w;
						}

						// [EN] Vertical alignment 0 (existing "//Top"): icon y at row top plus iconVOffset.
						// [RU] Вертикальное выравнивание 0 (исходный комментарий "//Top"): y иконки у верха строки плюс iconVOffset.
						if(tabInfo[tab].valign == 0) { //Top
							// [EN] Place icon at top + configured vertical offset. / [RU] Поставить иконку у верха + заданное вертикальное смещение.
							iconRect.y = rect.y + tabInfo[tab].iconVOffset;
						// [EN] Vertical alignment 1 (existing "//Center"): icon centered vertically in the row plus iconVOffset.
						// [RU] Вертикальное выравнивание 1 (исходный комментарий "//Center"): иконка по центру строки плюс iconVOffset.
						} else if(tabInfo[tab].valign == 1) { //Center
							// [EN] Center icon vertically within rect + vertical offset. / [RU] Отцентрировать иконку по вертикали в rect + вертикальное смещение.
							iconRect.y = rect.y + rect.h/2.0f - iconRect.h/2.0f + tabInfo[tab].iconVOffset;
						// [EN] Vertical alignment 2 (existing "//Bottom"): icon at row bottom minus icon height plus iconVOffset.
						// [RU] Вертикальное выравнивание 2 (исходный комментарий "//Bottom"): иконка у низа строки минус высота иконки плюс iconVOffset.
						} else if(tabInfo[tab].valign == 2) { //Bottom
							// [EN] Place icon at bottom - icon height + vertical offset. / [RU] Поставить иконку у низа минус высота иконки + вертикальное смещение.
							iconRect.y = rect.y + rect.h - iconRect.h + tabInfo[tab].iconVOffset;
						}

						// [EN] Draw icon material with full white tint (1,1,1,1) and UV scale 1,1; unknown align/valign leaves x/y at default 0. / [RU] Нарисовать материал иконки с белым оттенком (1,1,1,1) и UV-масштабом 1,1; при неизвестном align/valign x/y остаются по умолчанию 0.
						dc->DrawMaterial(iconRect.x, iconRect.y, iconRect.w, iconRect.h, iconMat, idVec4(1.0f,1.0f,1.0f,1.0f), 1.0f, 1.0f);

					// [EN] End non-empty icon key branch. / [RU] Конец ветки непустого ключа иконки.
					}
				// [EN] End icon cell branch. / [RU] Конец ветки ячейки-иконки.
				}

				// [EN] Remove the cell clip rectangle pushed above. / [RU] Снять прямоугольник обрезки ячейки, добавленный выше.
				dc->PopClipRect();

				// [EN] Advance start past the '\t' separator (or past stop+1). / [RU] Перейти start за разделитель '\t' (или к stop+1).
				start = stop + 1;
				// [EN] Find next tab separator in the item string. / [RU] Найти следующий разделитель '\t' в строке элемента.
				stop = listItems[i].Find('\t', start);
				// [EN] No more tabs found (-1). / [RU] Больше табуляций не найдено (-1).
				if ( stop < 0 ) {
					// [EN] Treat end of string as final stop so the last cell contains the remainder. / [RU] Считать концом строку, чтобы последняя ячейка содержала остаток.
					stop = listItems[i].Length();
				}
				// [EN] Move to the next tab column descriptor. / [RU] Перейти к описанию следующей колонки.
				tab++;
			}
			// [EN] Restore row x to the text area left after tabbed drawing. / [RU] Восстановить x строки на левый край текстовой области после колонок.
			rect.x = textRect.x;
			// [EN] Restore row width to available width. / [RU] Восстановить ширину строки до доступной ширины.
			rect.w = width;
		// [EN] Plain untabbed list mode. / [RU] Обычный режим списка без колонок.
		} else {
			// [EN] Draw whole item left-aligned (align 0), no wrap, no cursor. / [RU] Нарисовать элемент целиком с выравниванием влево (0), без переноса и курсора.
			dc->DrawText(listItems[i], scale, 0, color, rect, false, -1);
		}
		// [EN] Advance to the next row's top y by one line height. / [RU] Перейти к y следующей строки на одну высоту строки.
		rect.y += lineHeight;
		// [EN] Stop once the next row starts below the bottom drawing boundary. / [RU] Остановиться, когда следующая строка начинается ниже нижней границы рисования.
		if ( rect.y > bottom ) {
			// [EN] Leave the row loop; note the row at/before bottom was already drawn. / [RU] Выйти из цикла строк; строка на/до bottom уже нарисована.
			break;
		}
	}
}

/*
====================
idListWindow::Activate
[EN] Activate: forwards activation/deactivation to idWindow::Activate(), which
     updates window variables, runs ON_ACTIVATE/ON_DEACTIVATE scripts, activates
     children and appends a command separator to act when needed. On activation
     only (activate == true) calls UpdateList() to reload strings and primary
     selection from current GUI state and recompute scrollbar range; on
     deactivation it does nothing extra. The act string accumulates script
     commands for the caller. Needed so a menu list shows fresh data each time
     it opens; only UI state is affected.
@param activate [EN] True when window becomes active, false when deactivated / [RU] true при активации окна, false при деактивации
@param act [EN] Command/action string passed through to base and extended there / [RU] Строка команд/действий, передаётся в базу и дополняется там
[RU] Activate: передаёт активацию/деактивацию в idWindow::Activate(), который
     обновляет переменные окна, запускает скрипты ON_ACTIVATE/ON_DEACTIVATE,
     активирует детей и при необходимости добавляет разделитель команд к act.
     Только при активации (activate == true) вызывает UpdateList() для
     перечитывания строк и основного выбора из текущего состояния GUI и
     пересчёта диапазона полосы прокрутки; при деактивации ничего дополнительно
     не делает. Строка act накапливает команды скриптов для вызывающего. Нужно,
     чтобы список меню показывал свежие данные при каждом открытии; меняется
     только состояние UI.
====================
*/
void idListWindow::Activate(bool activate, idStr &act) {
	// [EN] Base activation: vars, ON_ACTIVATE/ON_DEACTIVATE scripts, children, act separator. / [RU] Базовая активация: переменные, скрипты ON_ACTIVATE/ON_DEACTIVATE, дети, разделитель act.
	idWindow::Activate(activate, act);

	// [EN] Refresh list data only when becoming active. / [RU] Обновлять данные списка только при активации.
	if ( activate ) {
		// [EN] Reload listItems, selection and scrollbar range from GUI state. / [RU] Перечитать listItems, выбор и диапазон полосы прокрутки из состояния GUI.
		UpdateList();
	}
}

/*
====================
idListWindow::HandleBuddyUpdate
[EN] HandleBuddyUpdate: callback invoked by the buddy scrollbar (idSliderWindow)
     when the slider value changes (slider drag/keys call buddyWin->
     HandleBuddyUpdate(this)). Copies the slider value (a float measured in rows)
     into top with implicit float-to-int truncation, which changes the first
     visible row. No clamping or GUI state write happens here (clamping is done
     by HandleEvent/UpdateList). Affects only which rows of the list are shown.
@param buddy [EN] The buddy window that changed (the slider; not used) / [RU] Окно-напарник, изменившее значение (ползунок; не используется)
[RU] HandleBuddyUpdate: обратный вызов от buddy-полосы прокрутки (idSliderWindow)
     при изменении значения ползунка (перетаскивание/клавиши вызывают
     buddyWin->HandleBuddyUpdate(this)). Копирует значение ползунка (float в
     строках) в top с неявным отбрасыванием дробной части, меняя первую видимую
     строку. Здесь нет ограничения диапазона и записи в состояние GUI (этим
     занимаются HandleEvent/UpdateList). Влияет только на то, какие строки списка
     видны.
====================
*/
void idListWindow::HandleBuddyUpdate(idWindow *buddy) {
	// [EN] Scroll offset in rows = slider value truncated to int. / [RU] Смещение прокрутки в строках = значение ползунка, усечённое до int.
	top = scroller->GetValue();
}

/*
====================
idListWindow::UpdateList
[EN] UpdateList: refreshes the widget from GUI state. Locals: str receives a
     state string; strName is declared but never used (original leftover).
     Clears listItems, then loops i = 0..MAX_LIST_ITEMS-1 (1024) reading state
     key "<listName>_item_<i>" via gui->State().GetString(..., "", str). If the
     key is absent the loop stops immediately (break). If it exists and is
     non-empty, str is appended; an existing but empty value is skipped while
     scanning continues (original behavior; header wording "first missing or
     empty" is slightly imprecise). So row indices map to the contiguous state
     prefix only until the first missing key, with empty slots omitted.
     Computes vert = GetMaxCharHeight() (scaled line height) and fit =
     textRect.h / vert (integer number of full visible rows). If item count <
     fit, sets scroller range 0..0 step 1 (inactive); otherwise 0..(Num()-fit)+1
     step 1 (the +1 gives one extra scroll position, original formula).
     Restores primary selection from "<listName>_sel_0" via
     gui->State().GetInt(...) and SetCurrentSel (index not validated here;
     multi-selection _sel_1.. is not restored). Reads current slider value,
     clamps it to at most Num()-1 (empty list -> -1, then next clamp sets 0)
     and at least 0, writes it back to the scroller and stores truncated value
     in top. Resets typedTime, clickTime and typed so type-ahead/double-click
     state doesn't leak across reloads. Controls which menu list contents are
     displayed and scrolled; no direct 3D gameplay effect.
[RU] UpdateList: обновляет виджет из состояния GUI. Локальные: str принимает
     строку состояния; strName объявлен, но не используется (остаток оригинала).
     Очищает listItems, затем в цикле i = 0..MAX_LIST_ITEMS-1 (1024) читает ключ
     состояния "<listName>_item_<i>" через gui->State().GetString(..., "", str).
     Если ключа нет, цикл сразу останавливается (break). Если ключ есть и значение
     непустое, str добавляется; существующее пустое значение пропускается, а скан
     продолжается (так в оригинале; формулировка в заголовке «первый отсутствующий
     или пустой» немного неточна). Таким образом, индексы строк соответствуют
     непрерывному префиксу состояния до первого отсутствующего ключа, а пустые
     слоты опускаются. Вычисляет vert = GetMaxCharHeight() (высота строки с
     масштабом) и fit = textRect.h / vert (целое число полных видимых строк). Если
     элементов меньше fit, диапазон ползунка 0..0 шаг 1 (неактивен); иначе
     0..(Num()-fit)+1 шаг 1 (добавка +1 даёт лишнюю позицию прокрутки, формула
     оригинала). Восстанавливает основной выбор из "<listName>_sel_0" через
     gui->State().GetInt(...) и SetCurrentSel (индекс здесь не проверяется;
     мультивыбор _sel_1.. не восстанавливается). Читает текущее значение
     ползунка, ограничивает сверху Num()-1 (пустой список -> -1, затем следующее
     ограничение даёт 0) и снизу 0, записывает обратно в ползунок, а усечённое
     значение кладёт в top. Сбрасывает typedTime, clickTime и typed, чтобы
     состояние поиска/двойного клика не переходило между перезагрузками.
     Управляет содержимым и прокруткой списков меню; на 3D-геймплей напрямую не
     влияет.
====================
*/
void idListWindow::UpdateList() {
	// [EN] str = temporary state string; strName declared by original but never used. / [RU] str — временная строка состояния; strName объявлен в оригинале, но не используется.
	idStr str, strName;
	// [EN] Drop all previously loaded rows. / [RU] Удалить все ранее загруженные строки.
	listItems.Clear();
	// [EN] Scan state slots item_0..item_MAX_LIST_ITEMS-1. / [RU] Просмотреть слоты состояния item_0..item_MAX_LIST_ITEMS-1.
	for (int i = 0; i < MAX_LIST_ITEMS; i++) {
		// [EN] Read "<listName>_item_<i>" as string; returns false when key is absent. / [RU] Прочитать "<listName>_item_<i>" как строку; возвращает false, если ключа нет.
		if (gui->State().GetString( va("%s_item_%i", listName.c_str(), i), "", str) ) {
			// [EN] Append only non-empty values; empty existing slots are skipped without stopping. / [RU] Добавлять только непустые значения; существующие пустые слоты пропускаются без остановки.
			if ( str.Length() ) {
				// [EN] Add the state string as the next visible row. / [RU] Добавить строку состояния как следующую видимую строку.
				listItems.Append(str);
			}
		// [EN] Key absent: stop scanning further slots. / [RU] Ключ отсутствует: прекратить просмотр следующих слотов.
		} else {
			// [EN] Break on first missing item key. / [RU] Выйти на первом отсутствующем ключе элемента.
			break;
		}
	}
	// [EN] Scaled line height for computing how many rows fit. / [RU] Высота строки с масштабом для вычисления числа влезающих строк.
	float vert = GetMaxCharHeight();
	// [EN] Number of whole rows visible in textRect (integer division). / [RU] Число целых видимых строк в textRect (целочисленное деление).
	int fit = textRect.h / vert;
	// [EN] Fewer items than fit: no scrolling needed. / [RU] Элементов меньше, чем влезает: прокрутка не нужна.
	if ( listItems.Num() < fit ) {
		// [EN] Slider range 0..0, step 1 (GetHigh() == 0 -> inactive). / [RU] Диапазон ползунка 0..0, шаг 1 (GetHigh() == 0 -> неактивен).
		scroller->SetRange(0.0f, 0.0f, 1.0f);
	// [EN] Items fill or exceed the visible area: enable scrolling. / [RU] Элементы заполняют или превышают видимую область: включить прокрутку.
	} else {
		// [EN] Range 0..(Num()-fit)+1 step 1; note +1 gives an extra slot and equal fit also gets high=1 (original). / [RU] Диапазон 0..(Num()-fit)+1 шаг 1; замечание: +1 даёт лишний слот, и при равенстве fit high=1 (так в оригинале).
		scroller->SetRange(0.0f, (listItems.Num() - fit) + 1.0f, 1.0f);
	}

	// [EN] Restore primary selection from "<listName>_sel_0" (default 0, not range-checked here). / [RU] Восстановить основной выбор из "<listName>_sel_0" (по умолчанию 0, без проверки диапазона).
	SetCurrentSel( gui->State().GetInt( va( "%s_sel_0", listName.c_str() ) ) );

	// [EN] Read current scrollbar position (float rows). / [RU] Прочитать текущую позицию полосы прокрутки (дробные строки).
	float value = scroller->GetValue();
	// [EN] Clamp scrollbar position to the last item index. / [RU] Ограничить позицию полосы прокрутки индексом последнего элемента.
	if ( value > listItems.Num() - 1 ) {
		// [EN] Cap at Num()-1 (empty list gives -1, corrected by the next check). / [RU] Ограничить значением Num()-1 (пустой список даёт -1, исправляется следующей проверкой).
		value = listItems.Num() - 1;
	}
	// [EN] Negative scrollbar position is invalid. / [RU] Отрицательная позиция полосы прокрутки недопустима.
	if ( value < 0.0f ) {
		// [EN] Reset to first row. / [RU] Сбросить на первую строку.
		value = 0.0f;
	}
	// [EN] Write clamped scrollbar value back to the slider. / [RU] Записать ограниченное значение обратно в ползунок.
	scroller->SetValue(value);
	// [EN] Store visible top row from slider value (implicit float-to-int truncation). / [RU] Запомнить верхнюю видимую строку из значения ползунка (неявное усечение float до int).
	top = value;

	// [EN] Reset type-ahead timer. / [RU] Сбросить таймер поиска по буквам.
	typedTime = 0;
	// [EN] Reset double-click timer. / [RU] Сбросить таймер двойного клика.
	clickTime = 0;
	// [EN] Clear accumulated type-ahead prefix. / [RU] Очистить накопленный префикс поиска.
	typed = "";
}

/*
====================
idListWindow::StateChanged
[EN] StateChanged: override of the GUI state-change notification. Ignores the
     redraw flag and always calls UpdateList() to reload items, primary
     selection and scrollbar range from GUI state. Called when GUI state may
     have changed (e.g. via Trigger/state updates), keeping the displayed list
     synchronized with C++/script data. No direct 3D gameplay effect.
@param redraw [EN] Requested redraw flag (unused) / [RU] Запрошенный флаг перерисовки (не используется)
[RU] StateChanged: переопределение уведомления об изменении состояния GUI.
     Игнорирует флаг redraw и всегда вызывает UpdateList() для перечитывания
     элементов, основного выбора и диапазона полосы прокрутки из состояния GUI.
     Вызывается при возможном изменении состояния (например, через Trigger/
     обновление состояния), поддерживая синхронизацию списка с данными C++/
     скриптов. На 3D-геймплей напрямую не влияет.
====================
*/
void idListWindow::StateChanged( bool redraw ) {
	// [EN] Reload the whole list from current GUI state; redraw parameter is ignored. / [RU] Перечитать весь список из текущего состояния GUI; параметр redraw игнорируется.
	UpdateList();
}

