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
===============================================================================

	[EN] File overview: GUI list window (the "listDef" widget). It displays a
	     scrollable list of strings taken from GUI state variables
	     "<listName>_item_0", "<listName>_item_1", ... (up to MAX_LIST_ITEMS),
	     supports single and multiple selection, optional tabbed columns with text
	     or icon cells, keyboard/mouse navigation and incremental type-ahead search.
	     Typical user: C++ fills the state via idListGUI/idListGUILocal, and the
	     GUI window displays it and writes the selection back to state variables
	     "<listName>_sel_<n>" and "<listName>_numsel".

	[RU] Обзор файла: GUI-окно списка (виджет "listDef"). Показывает прокручиваемый
	     список строк из переменных состояния GUI "<listName>_item_0",
	     "<listName>_item_1", ... (до MAX_LIST_ITEMS), поддерживает одиночный и
	     множественный выбор, необязательные колонки-вкладки с текстом или
	     иконками, навигацию клавиатурой/мышью и поиск по первым буквам.
	     Обычно C++ наполняет состояние через idListGUI/idListGUILocal, окно
	     показывает список и записывает выбор обратно в переменные состояния
	     "<listName>_sel_<n>" и "<listName>_numsel".

===============================================================================
*/
#ifndef __LISTWINDOW_H
#define __LISTWINDOW_H

// [EN] Forward declaration of the slider window used as the list's scrollbar child.
// [RU] Предварительное объявление окна-ползунка, используемого как полоса прокрутки списка.
class idSliderWindow;

/*
====================
[EN] Anonymous enum of column/tab cell types (global namespace, values used in idTabRect::type).
[RU] Анонимный enum типов ячеек колонок/вкладок (глобальное пространство имён, значения в idTabRect::type).
====================
*/
enum {
// [EN] TAB_TYPE_TEXT (0): the tab cell is drawn as text.
// [RU] TAB_TYPE_TEXT (0): ячейка вкладки рисуется как текст.
	TAB_TYPE_TEXT = 0,
// [EN] TAB_TYPE_ICON (1): the tab cell contains a material/icon name looked up in iconMaterials.
// [RU] TAB_TYPE_ICON (1): ячейка вкладки содержит имя материала/иконки, искомое в iconMaterials.
	TAB_TYPE_ICON = 1
};

/*
====================
[EN] idTabRect: layout description of one tab-separated column of the list.
     Built in PostParse() from the comma-separated GUI properties tabStops,
     tabAligns, tabVAligns, tabTypes, tabIconSizes, tabIconVOffset; each list
     item string is split by '\t' and cell i is drawn using tabInfo[i].
[RU] idTabRect: описание разметки одной колонки списка, разделённой табуляцией.
     Строится в PostParse() из свойств GUI через запятую: tabStops, tabAligns,
     tabVAligns, tabTypes, tabIconSizes, tabIconVOffset; строка элемента делится
     по '\t', и ячейка i рисуется по tabInfo[i].
====================
*/
struct idTabRect {
// [EN] x: column start offset in pixels relative to textRect.x.
// [RU] x: смещение начала колонки в пикселях относительно textRect.x.
	int x;
// [EN] w: column width in pixels; -1 means "from x to the end of the visible text area"
//      (set for the last tab stop).
// [RU] w: ширина колонки в пикселях; -1 означает «от x до конца видимой текстовой области»
//      (ставится последней позиции tabStops).
	int w;
// [EN] align: horizontal alignment of the cell content (idDeviceContext::ALIGN_LEFT=0,
//      ALIGN_CENTER=1, ALIGN_RIGHT=2); default 0 if tabAligns count mismatches.
// [RU] align: горизонтальное выравнивание содержимого ячейки (idDeviceContext::ALIGN_LEFT=0,
//      ALIGN_CENTER=1, ALIGN_RIGHT=2); по умолчанию 0, если число tabAligns не совпадает.
	int align;
// [EN] valign: vertical alignment for icon cells: 0 = top, 1 = center, 2 = bottom.
// [RU] valign: вертикальное выравнивание для иконок: 0 — верх, 1 — центр, 2 — низ.
	int valign;
// [EN] type: cell type: TAB_TYPE_TEXT (0) or TAB_TYPE_ICON (1).
// [RU] type: тип ячейки: TAB_TYPE_TEXT (0) или TAB_TYPE_ICON (1).
	int	type;
// [EN] iconSize: icon width/height in pixels (x = width, y = height) for icon cells.
// [RU] iconSize: ширина/высота иконки в пикселях (x — ширина, y — высота) для ячеек-иконок.
	idVec2 iconSize;
// [EN] iconVOffset: additional vertical offset in pixels applied to icons.
// [RU] iconVOffset: дополнительное вертикальное смещение иконки в пикселях.
	float iconVOffset;
};

/*
====================
[EN] idListWindow: scrollable selectable list window. Lifecycle: created by the GUI
     loader/editor, owned by its parent idWindow; ParseInternalVar() reads its
     properties, PostParse() builds tabInfo and inserts the scrollbar child,
     UpdateList() reloads strings from GUI state, Draw() renders visible rows,
     HandleEvent() handles navigation and updates state, Activate() refreshes the
     list. Allocated()/GetWinVarByName()/StateChanged() complete the window interface.
[RU] idListWindow: прокручиваемое окно списка с выбором. Жизненный цикл: создаётся
     загрузчиком/редактором GUI, принадлежит родителю idWindow; ParseInternalVar()
     читает свойства, PostParse() строит tabInfo и добавляет дочернюю полосу
     прокрутки, UpdateList() перечитывает строки из состояния GUI, Draw() рисует
     видимые строки, HandleEvent() обрабатывает навигацию и обновляет состояние,
     Activate() обновляет список. Allocated()/GetWinVarByName()/StateChanged()
     дополняют интерфейс окна.
====================
*/
class idListWindow : public idWindow {
public:
/*
====================
[EN] Constructor (GUI-only form): stores the GUI pointer and calls CommonInit().
     @param gui [EN] owning local user interface.
                [RU] владеющий локальный интерфейс.
[RU] Конструктор (без контекста устройства): запоминает указатель GUI и вызывает CommonInit().
====================
*/
	idListWindow(idUserInterfaceLocal *gui);
/*
====================
[EN] Constructor with device context: stores dc and gui, then calls CommonInit().
     @param d [EN] device context used for drawing.
              [RU] контекст устройства для рисования.
     @param gui [EN] owning local user interface.
                [RU] владеющий локальный интерфейс.
[RU] Конструктор с контекстом устройства: запоминает dc и gui, затем вызывает CommonInit().
====================
*/
	idListWindow(idDeviceContext *d, idUserInterfaceLocal *gui);

/*
====================
[EN] HandleEvent: processes mouse clicks (select, Ctrl multi-select, double click
     = ON_ENTER), mouse wheel, arrows/PageUp/PageDown (Ctrl scrolls without moving
     selection), Enter = ON_ENTER and printable characters for type-ahead search
     (buffer resets after 1000 ms without typing). Also updates scroller/top and
     writes selection variables into GUI state.
     @param event [EN] input event (sysEvent_t).
                  [RU] событие ввода (sysEvent_t).
     @param updateVisuals [EN] optional flag passed to base handling.
                          [RU] необязательный флаг, передаётся в базовую обработку.
     @return [EN] script command string (cmd) or base return value.
             [RU] строка команды скрипта (cmd) либо результат базовой обработки.
[RU] HandleEvent: обрабатывает клики мыши (выбор, Ctrl — мультивыбор, двойной клик
     = ON_ENTER), колесо мыши, стрелки/PageUp/PageDown (Ctrl прокручивает без смены
     выбора), Enter = ON_ENTER и печатные символы для поиска по первым буквам
     (буфер сбрасывается через 1000 мс без ввода). Также обновляет scroller/top и
     записывает переменные выбора в состояние GUI.
====================
*/
	virtual const char*	HandleEvent(const sysEvent_t *event, bool *updateVisuals);
/*
====================
[EN] PostParse: builds the child scrollbar, parses all tab* strings into tabInfo
     (tab stops, aligns, valigns, types, icon sizes/offsets), registers mtr_*
     icon materials and sets WIN_CANFOCUS. Note (original behavior): tabInfo is
     appended to without being cleared first.
[RU] PostParse: создаёт дочернюю полосу прокрутки, разбирает все строки tab* в
     tabInfo (позиции, выравнивания, типы, размеры/смещения иконок), регистрирует
     материалы иконок mtr_* и ставит WIN_CANFOCUS. Замечание (так в оригинале):
     tabInfo дополняется без предварительной очистки.
====================
*/
	virtual void		PostParse();
/*
====================
[EN] Draw: renders list rows starting at index top: selected rows get a filled
     background and focus outline, hovered row gets hoverColor; if tabInfo is set,
     splits the item by '\t' and draws each cell as clipped text or an icon material.
     @param time [EN] current GUI time in milliseconds (unused).
                  [RU] текущее время GUI в миллисекундах (не используется).
     @param x [EN] parent-relative x offset (unused; textRect is used).
              [RU] смещение по x относительно родителя (не используется; берётся textRect).
     @param y [EN] parent-relative y offset (unused).
              [RU] смещение по y относительно родителя (не используется).
[RU] Draw: рисует строки списка начиная с индекса top: выбранные строки получают
     заливку фона и рамку при фокусе, строка под курсором — hoverColor; если задан
     tabInfo, строка делится по '\t' и каждая ячейка рисуется как обрезанный текст
     или материал-иконка.
====================
*/
	virtual void		Draw(int time, float x, float y);
/*
====================
[EN] Activate: on activation calls UpdateList() to reload strings and selection
     from GUI state; on deactivation only forwards to idWindow.
     @param activate [EN] true = window becomes active, false = inactive.
                     [RU] true — окно активируется, false — деактивируется.
     @param act [EN] action string passed through to idWindow::Activate.
                [RU] строка действия, передаётся в idWindow::Activate.
[RU] Activate: при активации вызывает UpdateList() для перечитывания строк и выбора
     из состояния GUI; при деактивации только передаёт вызов в idWindow.
====================
*/
	virtual void		Activate(bool activate, idStr &act);
/*
====================
[EN] HandleBuddyUpdate: called by the scrollbar (buddy) when its value changes;
     copies the scroller value (in rows) into top.
     @param buddy [EN] the buddy window that changed (the scrollbar).
                  [RU] окно-«напарник», изменившее значение (полоса прокрутки).
[RU] HandleBuddyUpdate: вызывается полосой прокрутки (buddy) при изменении значения;
     копирует значение ползунка (в строках) в top.
====================
*/
	virtual void		HandleBuddyUpdate(idWindow *buddy);
/*
====================
[EN] StateChanged: override of the GUI state notification; ignores redraw and
     simply reloads the list from state via UpdateList().
     @param redraw [EN] requested redraw flag (unused).
                   [RU] запрошенный флаг перерисовки (не используется).
[RU] StateChanged: переопределение уведомления об изменении состояния GUI;
     игнорирует redraw и просто перечитывает список состояний через UpdateList().
====================
*/
	virtual void		StateChanged( bool redraw = false );
// [EN] Allocated: memory usage query; original returns only the base idWindow size
//      and ignores the extra members of idListWindow (under-reporting, original behavior).
// [RU] Allocated: запрос занятой памяти; в оригинале возвращается только размер базового
//      idWindow без дополнительных полей idListWindow (заниженная оценка, так в оригинале).
	virtual size_t		Allocated(){return idWindow::Allocated();};
/*
====================
[EN] GetWinVarByName: this window adds no own variables; always delegates to idWindow.
     @param _name [EN] variable name to look up.
                  [RU] имя искомой переменной.
     @param winLookup [EN] passed to base lookup.
                      [RU] передаётся в базовый поиск.
     @param owner [EN] optional output: owning window.
                  [RU] необязательный выход: окно-владелец.
     @return [EN] pointer to variable or NULL.
             [RU] указатель на переменную или NULL.
[RU] GetWinVarByName: окно не добавляет своих переменных; всегда передаёт вызов в idWindow.
====================
*/
	virtual idWinVar*	GetWinVarByName(const char *_name, bool winLookup = false, drawWin_t** owner = NULL);

/*
====================
[EN] UpdateList: reloads listItems from state variables "<listName>_item_0..N"
     (stops at the first missing or empty entry, max MAX_LIST_ITEMS), sets the
     scroller range depending on how many rows fit, restores currentSel from
     "<listName>_sel_0", clamps scroller value/top and resets type-ahead state.
[RU] UpdateList: перечитывает listItems из переменных состояния "<listName>_item_0..N"
     (останавливается на первом отсутствующем или пустом элементе, максимум
     MAX_LIST_ITEMS), задаёт диапазон полосы прокрутки по числу влезающих строк,
     восстанавливает currentSel из "<listName>_sel_0", ограничивает значение
     ползунка/top и сбрасывает состояние поиска по буквам.
====================
*/
	void				UpdateList();
	
private:
/*
====================
[EN] ParseInternalVar: parses list properties: horizontal, listName, tabStops,
     tabAligns, tabVAligns, tabTypes, tabIconSizes, tabIconVOffset, multipleSel,
     and "mtr_<icon>" properties that map an icon name to a material.
     @param name [EN] property name.
                [RU] имя свойства.
     @param src [EN] parser at the property value.
               [RU] парсер на значении свойства.
     @return [EN] true if recognised, false if delegated to idWindow.
             [RU] true, если распознано; false, если передано в idWindow.
[RU] ParseInternalVar: разбирает свойства списка: horizontal, listName, tabStops,
     tabAligns, tabVAligns, tabTypes, tabIconSizes, tabIconVOffset, multipleSel
     и свойства "mtr_<icon>", сопоставляющие имя иконки материалу.
====================
*/
	virtual bool		ParseInternalVar(const char *name, idParser *src);
// [EN] CommonInit: initialises list fields (typed="", typedTime=0, clickTime=0, empty
//      currentSel, top=0, sizeBias=0, horizontal=false, scroller=new idSliderWindow,
//      multipleSel=false).
// [RU] CommonInit: инициализирует поля списка (typed="", typedTime=0, clickTime=0,
//      пустой currentSel, top=0, sizeBias=0, horizontal=false, scroller=new idSliderWindow,
//      multipleSel=false).
	void				CommonInit();
/*
====================
[EN] InitScroller: configures the child slider as vertical (right side) or
     horizontal (bottom) scrollbar using standard materials, inserts it as a child
     and sets this window as its buddy.
     @param horizontal [EN] true = horizontal scrollbar; false = vertical scrollbar.
                        [RU] true — горизонтальная полоса прокрутки; false — вертикальная.
[RU] InitScroller: настраивает дочерний ползунок как вертикальную (справа) или
     горизонтальную (снизу) полосу прокрутки со стандартными материалами, добавляет
     её как дочернее окно и назначает это окно её «напарником».
====================
*/
	void				InitScroller( bool horizontal );
/*
====================
[EN] SetCurrentSel: replaces the selection list with the single index sel.
     @param sel [EN] zero-based list row index to select.
                [RU] индекс строки списка (с нуля) для выбора.
[RU] SetCurrentSel: заменяет список выбранных индексов одним значением sel.
====================
*/
	void				SetCurrentSel( int sel );
/*
====================
[EN] AddCurrentSel: appends index sel to the multi-selection list (used with Ctrl+click).
     @param sel [EN] zero-based list row index to add.
                [RU] индекс строки списка (с нуля) для добавления.
[RU] AddCurrentSel: добавляет индекс sel в список множественного выбора (Ctrl+клик).
====================
*/
	void				AddCurrentSel( int sel );
/*
====================
[EN] GetCurrentSel: returns the primary selected row index (currentSel[0]), or 0 if empty.
     @return [EN] selected row index or 0.
             [RU] индекс выбранной строки или 0.
[RU] GetCurrentSel: возвращает индекс основной выбранной строки (currentSel[0]) или 0, если пусто.
====================
*/
	int					GetCurrentSel();
/*
====================
[EN] IsSelected: checks whether row index is present in currentSel.
     @param index [EN] zero-based list row index.
                  [RU] индекс строки списка (с нуля).
     @return [EN] true if the row is selected.
             [RU] true, если строка выбрана.
[RU] IsSelected: проверяет, есть ли индекс строки в currentSel.
====================
*/
	bool				IsSelected( int index );
/*
====================
[EN] ClearSelection: removes all occurrences of row index sel from currentSel.
     @param sel [EN] zero-based list row index to deselect.
                [RU] индекс строки списка (с нуля) для снятия выбора.
[RU] ClearSelection: удаляет все вхождения индекса sel из currentSel.
====================
*/
	void				ClearSelection( int sel );

// [EN] tabInfo: parsed column descriptors (one per tab stop); empty = plain single-column list.
// [RU] tabInfo: разобранные описания колонок (по одному на позицию табуляции); пусто — обычный одноколоночный список.
	idList<idTabRect>	tabInfo;
// [EN] top: index of the first list row currently visible at the top (vertical scroll position in rows).
// [RU] top: индекс первой видимой сверху строки списка (вертикальная прокрутка в строках).
	int					top;
// [EN] sizeBias: scrollbar thickness in pixels (width for vertical, height for horizontal bar);
//      subtracted from the drawable area when the scroller is active.
// [RU] sizeBias: толщина полосы прокрутки в пикселях (ширина для вертикальной, высота для горизонтальной);
//      вычитается из области рисования, когда прокрутка активна.
	float				sizeBias;
// [EN] horizontal: if true the list/scrollbar is oriented horizontally (the drawing code
//      still lays rows out vertically; horizontal mainly changes the scrollbar placement).
// [RU] horizontal: если true, список/полоса ориентированы горизонтально (код отрисовки
//      всё равно раскладывает строки вертикально; horizontal в основном меняет положение полосы).
	bool				horizontal;
// [EN] tabStopStr: raw comma-separated tab stop x offsets parsed in PostParse().
// [RU] tabStopStr: исходная строка смещений табуляции через запятую, разбирается в PostParse().
	idStr				tabStopStr;
// [EN] tabAlignStr: raw comma-separated horizontal alignments for tab columns.
// [RU] tabAlignStr: исходные горизонтальные выравнивания колонок через запятую.
	idStr				tabAlignStr;
// [EN] tabVAlignStr: raw comma-separated vertical alignments for icon cells (0 top, 1 center, 2 bottom).
// [RU] tabVAlignStr: исходные вертикальные выравнивания иконок через запятую (0 верх, 1 центр, 2 низ).
	idStr				tabVAlignStr;
// [EN] tabTypeStr: raw comma-separated cell types (TAB_TYPE_TEXT / TAB_TYPE_ICON).
// [RU] tabTypeStr: исходные типы ячеек через запятую (TAB_TYPE_TEXT / TAB_TYPE_ICON).
	idStr				tabTypeStr;
// [EN] tabIconSizeStr: raw comma-separated icon sizes "w h" pairs (or "w,h") for icon columns.
// [RU] tabIconSizeStr: исходные размеры иконок через запятую, пары "w h" (или "w,h") для колонок-иконок.
	idStr				tabIconSizeStr;
// [EN] tabIconVOffsetStr: raw comma-separated extra vertical offsets in pixels for icons.
// [RU] tabIconVOffsetStr: исходные дополнительные вертикальные смещения иконок в пикселях через запятую.
	idStr				tabIconVOffsetStr;
// [EN] iconMaterials: hash table mapping icon names (from "mtr_<name>" properties) to materials;
//      unknown icon names fall back to the "_default" material when drawn.
// [RU] iconMaterials: хэш-таблица имён иконок (из свойств "mtr_<name>") в материалы;
//      неизвестные имена иконок при отрисовке заменяются материалом "_default".
	idHashTable<const idMaterial*> iconMaterials;						
// [EN] multipleSel: if true, Ctrl+click toggles rows in currentSel instead of replacing the selection.
// [RU] multipleSel: если true, Ctrl+клик добавляет/убирает строки в currentSel вместо замены выбора.
	bool				multipleSel;

// [EN] listItems: current row strings loaded from GUI state in UpdateList().
// [RU] listItems: текущие строки списка, загруженные из состояния GUI в UpdateList().
	idStrList			listItems;
// [EN] scroller: child slider window used as scrollbar (created in CommonInit(), inserted
//      as a child in InitScroller()); owned by the window child list after insertion.
// [RU] scroller: дочернее окно-ползунок для полосы прокрутки (создаётся в CommonInit(),
//      добавляется как дочернее в InitScroller()); после вставки принадлежит списку детей окна.
	idSliderWindow*		scroller;
// [EN] currentSel: selected row indices; currentSel[0] is the primary selection.
// [RU] currentSel: индексы выбранных строк; currentSel[0] — основной выбор.
	idList<int>			currentSel;
// [EN] listName: prefix of GUI state variables ("<listName>_item_N", "<listName>_sel_N", "<listName>_numsel").
// [RU] listName: префикс переменных состояния GUI ("<listName>_item_N", "<listName>_sel_N", "<listName>_numsel").
	idStr				listName;

// [EN] clickTime: GUI time in milliseconds of the last mouse click on a row; used to detect
//      double-clicks (within 300 ms in ListWindow.cpp).
// [RU] clickTime: время GUI в миллисекундах последнего клика по строке; для определения
//      двойного клика (в пределах 300 мс в ListWindow.cpp).
	int					clickTime;

// [EN] typedTime: GUI time in milliseconds of the last typed character; the type-ahead
//      buffer resets if more than 1000 ms passes without typing.
// [RU] typedTime: время GUI в миллисекундах последнего введённого символа; буфер поиска
//      сбрасывается, если прошло больше 1000 мс без ввода.
	int					typedTime;
// [EN] typed: accumulated prefix typed by the user for incremental search by item text.
// [RU] typed: накопленный префикс, введённый пользователем для поиска по тексту элементов.
	idStr				typed;
};

#endif // __LISTWINDOW_H
