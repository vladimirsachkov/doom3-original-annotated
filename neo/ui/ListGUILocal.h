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

	[EN] File overview: declares idListGUILocal, the concrete implementation of
	     idListGUI used by Doom 3's local user interface. It stores item texts in
	     an idList<idStr> (inherited protected), parallel ids in m_ids, and mirrors
	     the list into the GUI state dictionary as variables named
	     "<m_name>_item_<i>" plus selection variables managed by idListWindow.
	     The implementation lives in ListGUI.cpp.

	[RU] Обзор файла: объявляет idListGUILocal — конкретную реализацию idListGUI,
	     используемую локальным интерфейсом Doom 3. Тексты элементов хранятся в
	     idList<idStr> (закрытое наследование), параллельные id — в m_ids; список
	     зеркалируется в словарь состояния GUI как переменные вида
	     "<m_name>_item_<i>" плюс переменные выбора, которыми управляет idListWindow.
	     Реализация находится в ListGUI.cpp.

===============================================================================
*/
#ifndef __LISTGUILOCAL_H__
#define __LISTGUILOCAL_H__

// [EN] Existing description translation: feeds data to a listDef; each item has an
//      id and a display string.
// [RU] Перевод существующего описания: наполняет данными listDef; у каждого элемента
//      есть id и отображаемая строка.
/*
===============================================================================

	feed data to a listDef
	each item has an id and a display string

===============================================================================
*/

/*
====================
[EN] idListGUILocal: concrete list model backed by two parallel arrays
     (texts via protected idList<idStr> base, ids via m_ids). Created and owned
     by UserInterfaceLocal (AllocListGUI) and returned to game code as idListGUI*.
     Multiple inheritance: idList<idStr> is protected (text storage is an
     implementation detail), idListGUI is public (the exported interface).
[RU] idListGUILocal: конкретная модель списка на двух параллельных массивах
     (тексты через закрытый базовый idList<idStr>, id через m_ids). Создаётся и
     принадлежит UserInterfaceLocal (AllocListGUI), а игре возвращается как idListGUI*.
     Множественное наследование: idList<idStr> закрытый (хранение текстов —
     деталь реализации), idListGUI публичный (экспортируемый интерфейс).
====================
*/
class idListGUILocal : protected idList<idStr>, public idListGUI {
public:
// [EN] Constructor: unbound (m_pGUI=NULL), no GUI items written yet (m_water=0),
//      immediate state updates enabled (m_stateUpdates=true).
// [RU] Конструктор: список не привязан (m_pGUI=NULL), в GUI ещё ничего не записано
//      (m_water=0), немедленные обновления состояния включены (m_stateUpdates=true).
						idListGUILocal() { m_pGUI = NULL; m_water = 0; m_stateUpdates = true; }

// [EN] Existing section comment: implementation of the idListGUI interface below.
// [RU] Перевод существующего комментария-разделителя: ниже реализация интерфейса idListGUI.
	// idListGUI interface
/*
====================
[EN] Config: binds the list to a GUI instance and listDef name (does not push data yet;
     call StateChanged() indirectly via any modification or SetStateChanges).
     @param pGUI [EN] GUI instance whose state dictionary receives the items.
                 [RU] экземпляр GUI, в словарь состояния которого пишутся элементы.
     @param name [EN] listDef name used as prefix of state variable names.
                 [RU] имя listDef — префикс имён переменных состояния.
[RU] Config: привязывает список к экземпляру GUI и имени listDef (данные пока не
     выталкиваются; синхронизация произойдёт при любом изменении или SetStateChanges).
====================
*/
	void				Config( idUserInterface *pGUI, const char *name ) { m_pGUI = pGUI; m_name = name; }
/*
====================
[EN] Add: adds an item with the given id, or replaces the text of the existing item
     with that id; then calls StateChanged() to refresh GUI state variables.
     @param id [EN] item identifier (searched in m_ids).
               [RU] идентификатор элемента (ищется в m_ids).
     @param s [EN] display text.
              [RU] отображаемый текст.
[RU] Add: добавляет элемент с данным id либо заменяет текст существующего элемента
     с таким id; затем вызывает StateChanged() для обновления переменных состояния GUI.
====================
*/
	void				Add( int id, const idStr& s );
// [EN] Existing comment translation: Push uses the current element count as the id of the new item.
// [RU] Перевод существующего комментария: Push использует текущее число элементов как id нового пункта.
						// use the element count as index for the ids
/*
====================
[EN] Push: appends a text item and gives it id = m_ids.Num() (the current count),
     then refreshes GUI state.
     @param s [EN] display text of the new item.
              [RU] отображаемый текст нового элемента.
[RU] Push: добавляет текст и назначает ему id = m_ids.Num() (текущее число элементов),
     затем обновляет состояние GUI.
====================
*/
	void				Push( const idStr& s );
/*
====================
[EN] Del: removes the item with the given id from both parallel arrays and refreshes
     GUI state; when an item is removed, later Push() ids may collide with existing
     ids, because Push uses the current element count (original behavior).
     @param id [EN] id of the item to remove.
               [RU] id удаляемого элемента.
     @return [EN] true if found and removed, false otherwise.
             [RU] true, если найден и удалён, иначе false.
[RU] Del: удаляет элемент с данным id из обоих параллельных массивов и обновляет
     состояние GUI; после удаления новые Push()-id могут совпасть с существующими,
     т.к. Push берёт текущее число элементов (так в оригинале).
====================
*/
	bool				Del( int id );
// [EN] Clear: empties texts and ids; if bound to a GUI, also calls StateChanged() to clear state strings.
// [RU] Clear: очищает тексты и id; если список привязан к GUI, вызывает StateChanged() для очистки строк состояния.
	void				Clear( void );
// [EN] Num: number of items currently stored (delegates to the text array size).
// [RU] Num: текущее число хранимых элементов (размер массива текстов).
	int					Num( void ) { return idList<idStr>::Num(); }
/*
====================
[EN] GetSelection: reads the selection index for slot sel from GUI state
     ("<name>_sel_<sel>", default -1), copies the item text into s, writes the
     selected item's id into state "<name>_selid_0" and returns the id.
     @param s [EN] optional output buffer for the item text (may be NULL).
              [RU] необязательный выходной буфер для текста элемента (может быть NULL).
     @param size [EN] size of s in bytes.
                 [RU] размер s в байтах.
     @param sel [EN] selection slot number (0 = primary).
                [RU] номер слота выбора (0 — основной).
     @return [EN] item id, or -1 if the slot is empty or out of range.
             [RU] id элемента либо -1, если слот пуст или индекс вне диапазона.
[RU] GetSelection: читает индекс выбора для слота sel из состояния GUI
     ("<name>_sel_<sel>", по умолчанию -1), копирует текст элемента в s, записывает
     id выбранного элемента в состояние "<name>_selid_0" и возвращает id.
     Существующий комментарий: возвращает id, а не индекс в списке (или -1).
====================
*/
	int					GetSelection( char *s, int size, int sel = 0 ) const; // returns the id, not the list index (or -1)
/*
====================
[EN] SetSelection: stores list index sel into GUI state "<name>_sel_0" and calls
     StateChanged(); the index is not validated here (idListWindow clamps it later).
     @param sel [EN] zero-based list index to select.
                [RU] индекс элемента в списке (с нуля) для выбора.
[RU] SetSelection: записывает индекс sel в состояние GUI "<name>_sel_0" и вызывает
     StateChanged(); индекс здесь не проверяется (idListWindow ограничит его позже).
====================
*/
	void				SetSelection( int sel );
// [EN] GetNumSelections: returns the integer state "<name>_numsel" written by idListWindow.
// [RU] GetNumSelections: возвращает целое состояние "<name>_numsel", записанное idListWindow.
	int					GetNumSelections();
// [EN] IsConfigured: true when Config() has been called (m_pGUI != NULL).
// [RU] IsConfigured: true, если Config() была вызвана (m_pGUI != NULL).
	bool				IsConfigured( void ) const;
/*
====================
[EN] SetStateChanges: sets the m_stateUpdates flag and calls StateChanged() once
     (so enabling pushes pending data; disabling only stops future automatic pushes).
     @param enable [EN] true = automatic GUI state updates on, false = off.
                   [RU] true — автоматические обновления состояния GUI включены, false — выключены.
[RU] SetStateChanges: задаёт флаг m_stateUpdates и один раз вызывает StateChanged()
     (включение выталкивает накопленные данные; выключение лишь запрещает будущие автообновления).
====================
*/
	void				SetStateChanges( bool enable );
// [EN] Shutdown: detaches from the GUI (m_pGUI=NULL), clears the name and then Clear();
//      note: because m_pGUI is already NULL, Clear() skips StateChanged(), so GUI strings
//      are not wiped here (original behavior).
// [RU] Shutdown: отвязывает от GUI (m_pGUI=NULL), очищает имя и вызывает Clear();
//      замечание: т.к. m_pGUI уже NULL, Clear() пропускает StateChanged(), поэтому строки
//      в GUI здесь не очищаются (так в оригинале).
	void				Shutdown( void );

private:
// [EN] m_pGUI: bound GUI instance (borrowed pointer); NULL until Config() or after Shutdown().
// [RU] m_pGUI: привязанный экземпляр GUI (заимствованный указатель); NULL до Config() или после Shutdown().
	idUserInterface *	m_pGUI;
// [EN] m_name: listDef name used as prefix for state variables: <m_name>_item_<i>,
//      <m_name>_sel_<n>, <m_name>_numsel.
// [RU] m_name: имя listDef — префикс переменных состояния: <m_name>_item_<i>,
//      <m_name>_sel_<n>, <m_name>_numsel.
	idStr				m_name;
// [EN] m_water: high-water mark = number of "_item_N" state strings written last time;
//      lets StateChanged() blank out stale trailing items when the list shrinks.
// [RU] m_water: «отметка максимума» — сколько строк "_item_N" было записано в прошлый раз;
//      позволяет StateChanged() стирать устаревшие хвостовые элементы при уменьшении списка.
	int					m_water;
// [EN] m_ids: parallel array of caller-defined integer ids (m_ids[i] belongs to text item i).
// [RU] m_ids: параллельный массив целых id, заданных вызывающим кодом (m_ids[i] относится к тексту i).
	idList<int>			m_ids;
// [EN] m_stateUpdates: if true (default), every list change immediately writes GUI state strings.
// [RU] m_stateUpdates: если true (по умолчанию), каждое изменение списка сразу пишет строки состояния GUI.
	bool				m_stateUpdates;

// [EN] StateChanged (private helper): pushes all items into GUI state, clears leftover
//      old items up to m_water, updates m_water and notifies the GUI with com_frameTime;
//      returns immediately if m_stateUpdates is false (and assumes m_pGUI is valid otherwise).
// [RU] StateChanged (закрытый помощник): выталкивает все элементы в состояние GUI, очищает
//      старые хвостовые элементы до m_water, обновляет m_water и уведомляет GUI временем
//      com_frameTime; сразу возвращается, если m_stateUpdates == false (иначе считает m_pGUI валидным).
	void				StateChanged();
};

#endif /* !__LISTGUILOCAL_H__ */
