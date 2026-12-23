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

	[EN] File overview: declares idListGUI, the abstract "model" interface used
	     by C++ game code to feed a listDef GUI item. A listDef is the selectable
	     list widget in Doom 3 GUI scripts; C++ code obtains an idListGUI from the
	     UI manager, configures it with the GUI and listDef name, then Adds/Pushes
	     items and reads the player's selection. The concrete implementation is
	     idListGUILocal (ListGUILocal.h) which writes the data into GUI state
	     variables.

	[RU] Обзор файла: объявляет idListGUI — абстрактный интерфейс «модели», через
	     который C++-код игры наполняет GUI-элемент listDef. listDef — виджет
	     списка с выбором в GUI-скриптах Doom 3; C++-код получает idListGUI у
	     менеджера UI, настраивает его именем GUI и listDef, затем добавляет
	     элементы (Add/Push) и читает выбор игрока. Конкретная реализация —
	     idListGUILocal (ListGUILocal.h), которая пишет данные в переменные
	     состояния GUI.

===============================================================================
*/
#ifndef __LISTGUI_H__
#define __LISTGUI_H__

// [EN] Existing description translation: this interface feeds data to a listDef;
//      each item has an integer id and a display string.
// [RU] Перевод существующего описания: интерфейс наполняет данными listDef;
//      у каждого элемента есть целочисленный id и отображаемая строка.
/*
===============================================================================

	feed data to a listDef
	each item has an id and a display string

===============================================================================
*/

/*
====================
[EN] idListGUI: abstract interface between C++ and a listDef GUI widget.
     Lifecycle: allocated by the UI manager (AllocListGUI), owned by the caller
     until Shutdown()/FreeListGUI, configured with Config(), filled with
     Add()/Push()/Del()/Clear(), and queried with GetSelection()/
     GetNumSelections(). All methods except the empty virtual destructor are pure
     virtual, so the concrete storage is hidden (idListGUILocal).
[RU] idListGUI: абстрактный интерфейс между C++ и GUI-виджетом listDef.
     Жизненный цикл: выделяется менеджером UI (AllocListGUI), принадлежит
     вызывающему коду до Shutdown()/FreeListGUI, настраивается через Config(),
     наполняется Add()/Push()/Del()/Clear() и опрашивается через
     GetSelection()/GetNumSelections(). Все методы, кроме пустого виртуального
     деструктора, чисто виртуальные, поэтому хранилище скрыто (idListGUILocal).
====================
*/
class idListGUI {
public:
// [EN] Virtual destructor: empty; derived classes / owner release the list explicitly via Shutdown().
// [RU] Виртуальный деструктор: пустой; производные классы/владелец освобождают список явно через Shutdown().
	virtual				~idListGUI() { }

/*
====================
[EN] Config: binds this list model to a GUI and the name of its listDef.
     Must be called before adding items. After Config() the model is "configured"
     and every modification pushes data into the GUI state variables.
     @param pGUI [EN] user interface instance that owns the listDef window.
                 [RU] экземпляр пользовательского интерфейса, которому принадлежит окно listDef.
     @param name [EN] listDef name (used as prefix of state variables, e.g. name_item_0).
                 [RU] имя listDef (используется как префикс переменных состояния, например name_item_0).
[RU] Config: привязывает модель списка к GUI и имени его listDef. Должна быть
     вызвана до добавления элементов. После Config() модель «настроена», и
     каждое изменение выталкивает данные в переменные состояния GUI.
====================
*/
	virtual void		Config( idUserInterface *pGUI, const char *name ) = 0;
/*
====================
[EN] Add: adds an item with an explicit integer id and display string, or updates
     the string if an item with this id already exists (ids are matched by value).
     @param id [EN] caller-defined item identifier returned later by GetSelection().
               [RU] идентификатор элемента, заданный вызывающим кодом; возвращается позже GetSelection().
     @param s [EN] display text shown in the list.
              [RU] отображаемый текст строки списка.
[RU] Add: добавляет элемент с явным целым id и отображаемой строкой либо
     обновляет строку, если элемент с таким id уже есть (id сравниваются по значению).
====================
*/
	virtual void		Add( int id, const idStr& s ) = 0;
// [EN] Existing comment translation: Push uses the current element count as the id of the new item.
// [RU] Перевод существующего комментария: Push использует текущее число элементов как id нового пункта.
						// use the element count as index for the ids
/*
====================
[EN] Push: appends an item whose id equals the number of elements before appending
     (0, 1, 2, ...), i.e. the id is the list index at insertion time.
     @param s [EN] display text of the new item.
              [RU] отображаемый текст нового элемента.
[RU] Push: добавляет элемент, id которого равен числу элементов до добавления
     (0, 1, 2, ...), т.е. id совпадает с индексом на момент вставки.
====================
*/
	virtual void		Push( const idStr& s ) = 0;
/*
====================
[EN] Del: removes the item with the given id and shifts later items up.
     @param id [EN] id of the item to delete (not the list index).
               [RU] id удаляемого элемента (не индекс в списке).
     @return [EN] true if the item was found and removed, false otherwise.
             [RU] true, если элемент найден и удалён, иначе false.
[RU] Del: удаляет элемент с указанным id и сдвигает следующие элементы вверх.
====================
*/
	virtual bool		Del( int id ) = 0;
// [EN] Clear: removes all items and clears their GUI state strings.
// [RU] Clear: удаляет все элементы и очищает их строки в состоянии GUI.
	virtual void		Clear( void ) = 0;
// [EN] Num: returns the current number of items in the list.
// [RU] Num: возвращает текущее число элементов в списке.
	virtual int			Num( void ) = 0;
/*
====================
[EN] GetSelection: reads the selected item (id and optionally its text).
     @param s [EN] output buffer that receives the selected item's display text (may be NULL to skip).
              [RU] выходной буфер для текста выбранного элемента (может быть NULL, если текст не нужен).
     @param size [EN] size of buffer s in bytes.
                 [RU] размер буфера s в байтах.
     @param sel [EN] which selection slot to query (0 = primary selection; multiple selection uses 0,1,...).
                [RU] какой слот выбора запрашивать (0 — основной; при множественном выборе 0,1,...).
     @return [EN] the item's id (not list index), or -1 if nothing is selected / index invalid.
             [RU] id элемента (не индекс в списке) либо -1, если ничего не выбрано / индекс неверен.
[RU] GetSelection: читает выбранный элемент (id и, если нужно, его текст).
     Существующий комментарий: возвращает id, а не индекс в списке (или -1).
====================
*/
	virtual int			GetSelection( char *s, int size, int sel = 0 ) const = 0; // returns the id, not the list index (or -1)
/*
====================
[EN] SetSelection: selects the item at list index sel (sets selection slot 0).
     @param sel [EN] zero-based list index to select.
                [RU] индекс элемента в списке (с нуля), который нужно выбрать.
[RU] SetSelection: выбирает элемент с индексом sel в списке (слот выбора 0).
====================
*/
	virtual void		SetSelection( int sel ) = 0;
// [EN] GetNumSelections: returns how many items are currently selected (0 if none, >1 for multi-select).
// [RU] GetNumSelections: возвращает число выбранных сейчас элементов (0 — ничего, >1 — множественный выбор).
	virtual int			GetNumSelections() = 0;
// [EN] IsConfigured: true after Config() has bound the list to a GUI and listDef name.
// [RU] IsConfigured: true после того, как Config() привязал список к GUI и имени listDef.
	virtual bool		IsConfigured( void ) const = 0;
// [EN] Existing comment translation: by default any modification of the list triggers
//      a full GUI refresh immediately (SetStateChanges(false) is used for batch updates).
// [RU] Перевод существующего комментария: по умолчанию любое изменение списка сразу
//      вызывает полное обновление GUI (SetStateChanges(false) используют для пакетных обновлений).
						// by default, any modification to the list will trigger a full GUI refresh immediately
/*
====================
[EN] SetStateChanges: enables or disables immediate GUI state updates on list changes
     (and triggers a sync when called).
     @param enable [EN] true = propagate every change to GUI immediately; false = batch mode.
                   [RU] true — передавать каждое изменение в GUI сразу; false — пакетный режим.
[RU] SetStateChanges: включает или отключает немедленное обновление состояния GUI при
     изменениях списка (при вызове также запускает синхронизацию).
====================
*/
	virtual void		SetStateChanges( bool enable ) = 0;
// [EN] Shutdown: detaches the list from its GUI and clears stored data (call before releasing the GUI).
// [RU] Shutdown: отвязывает список от GUI и очищает данные (вызывать до освобождения GUI).
	virtual void		Shutdown( void ) = 0;
};

#endif /* !__LISTGUI_H__ */
