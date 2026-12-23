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
[EN] File overview (ListGUI.cpp): implementation of idListGUILocal methods.
     The list stores item texts and parallel numeric ids, then mirrors them
     into the GUI state dictionary as variables <name>_item_<i>, <name>_sel_<i>
     and <name>_selid_0. Menus, PDA and save/load screens use it to show lists
     and read the player's selection; it changes the interface, not the 3D world.
[RU] Обзор файла (ListGUI.cpp): реализация методов idListGUILocal.
     Список хранит тексты элементов и параллельные числовые id, а затем
     зеркалирует их в словарь состояния GUI как переменные <name>_item_<i>,
     <name>_sel_<i> и <name>_selid_0. Меню, PDA и экраны сохранений используют
     его для показа списков и чтения выбора игрока; меняется интерфейс, а не
     3D-мир.
=============================================================================
*/
#include "../idlib/precompiled.h"
#pragma hdrstop

// [EN] Include the GUI list interface whose methods are implemented below. / [RU] Подключение интерфейса списка GUI, методы которого реализованы ниже.
#include "ListGUILocal.h"

/*
====================
idListGUILocal::StateChanged
[EN] Pushes the current item texts to the GUI state variables <name>_item_<i>,
     clears any leftover slots from the previous longer list and asks the GUI
     window to refresh. This is what makes a list in a menu/PDA reflect added,
     removed or renamed items; the 3D world is not affected.
[RU] Переносит текущие тексты элементов в переменные состояния GUI
     <name>_item_<i>, очищает оставшиеся слоты от прежнего более длинного
     списка и просит окно GUI обновиться. Именно так список в меню/PDA отражает
     добавленные, удалённые или переименованные элементы; 3D-мир не затрагивается.
====================
*/
/*
====================
idListGUILocal::StateChanged
====================
*/
void idListGUILocal::StateChanged() {
	// [EN] Loop index for list items and old GUI item slots. / [RU] Индекс для обхода элементов списка и старых слотов GUI.
	int i;

	if ( !m_stateUpdates ) {
		return;
	}

	for( i = 0; i < Num(); i++ ) {
		m_pGUI->SetStateString( va( "%s_item_%i", m_name.c_str(), i ), (*this)[i].c_str() );
	}
	for( i = Num() ; i < m_water ; i++ ) {
		m_pGUI->SetStateString( va( "%s_item_%i", m_name.c_str(), i ), "" );
	}
	m_water = Num();
	m_pGUI->StateChanged( com_frameTime );
}

/*
====================
idListGUILocal::GetNumSelections
[EN] Reads how many selection entries the list currently has from the GUI state
     variable <name>_numsel. Menus/PDA use it to know how many selected rows to
     process; no direct effect on gameplay.
[RU] Читает, сколько записей выбора сейчас у списка, из переменной состояния
     GUI <name>_numsel. Меню/PDA используют это число, чтобы понять, сколько
     выбранных строк обрабатывать; на геймплей напрямую не влияет.
@return [EN] Number of selections stored in GUI state / [RU] Число выбранных записей в состоянии GUI
====================
*/
/*
====================
idListGUILocal::GetNumSelections
====================
*/
int idListGUILocal::GetNumSelections() {
	return m_pGUI->State().GetInt( va( "%s_numsel", m_name.c_str() ) );
}

/*
====================
idListGUILocal::GetSelection
[EN] Reads selection slot _sel from GUI state (<name>_sel_<sel>), copies the
     display text of the chosen item into buffer s, writes the chosen item's
     numeric id to <name>_selid_0 and returns that id. Invalid selection returns
     -1. This is how save/load menus and other lists learn what the player picked.
[RU] Читает слот выбора _sel из состояния GUI (<name>_sel_<sel>), копирует
     отображаемый текст выбранного элемента в буфер s, записывает числовой id
     выбранного элемента в <name>_selid_0 и возвращает этот id. Некорректный
     выбор возвращает -1. Так меню сохранений и другие списки узнают, что выбрал
     игрок.
@param s [EN] Output buffer for item text (may be NULL) / [RU] Буфер для текста элемента (может быть NULL)
@param size [EN] Size of s in bytes / [RU] Размер буфера s в байтах
@param _sel [EN] Selection slot index (0 = main selection) / [RU] Индекс слота выбора (0 = основной)
@return [EN] Numeric item id, or -1 when nothing valid is selected / [RU] Числовой id элемента или -1, если выбор недействителен
====================
*/
/*
====================
idListGUILocal::GetSelection
====================
*/
int idListGUILocal::GetSelection( char *s, int size, int _sel ) const {
	if ( s ) {
		s[ 0 ] = '\0';
	}
	// [EN] Selected index from GUI state; -1 means no selection, out-of-range values are rejected/clamped below. / [RU] Индекс выбора из состояния GUI; -1 — ничего не выбрано, выход за диапазон отклоняется/обнуляется ниже.
	int sel = m_pGUI->State().GetInt( va( "%s_sel_%i", m_name.c_str(), _sel ), "-1" );
	if ( sel == -1 || sel >= m_ids.Num() ) {
		return -1;
	}
	if ( s ) {
		idStr::snPrintf( s, size, m_pGUI->State().GetString( va( "%s_item_%i", m_name.c_str(), sel ), "" ) );
	}
	// don't let overflow
	if ( sel >= m_ids.Num() ) {
		sel = 0;
	}
	m_pGUI->SetStateInt( va( "%s_selid_0", m_name.c_str() ), m_ids[ sel ] );
	return m_ids[ sel ];
}

/*
====================
idListGUILocal::SetSelection
[EN] Stores selection index sel into GUI state variable <name>_sel_0 and calls
     StateChanged so the list widget highlights that row. Affects only which
     item is highlighted in menus/PDA.
[RU] Записывает индекс выбора sel в переменную состояния GUI <name>_sel_0 и
     вызывает StateChanged, чтобы виджет списка подсветил эту строку. Влияет
     только на подсвеченный элемент в меню/PDA.
@param sel [EN] Zero-based selection index to show / [RU] Индекс выбора с нуля для отображения
====================
*/
/*
====================
idListGUILocal::SetSelection
====================
*/
void idListGUILocal::SetSelection( int sel ) {
	m_pGUI->SetStateInt( va( "%s_sel_0", m_name.c_str() ), sel );
	StateChanged();
}

/*
====================
idListGUILocal::Add
[EN] Adds a new item (id + display text) or updates the text of an existing item
     with the same id, then calls StateChanged to refresh the GUI list. Game menus
     and PDA use it to add saves, objectives, inventory entries, etc.
[RU] Добавляет новый элемент (id + отображаемый текст) или обновляет текст
     существующего элемента с тем же id, затем вызывает StateChanged для
     обновления списка GUI. Меню и PDA используют это для сохранений, целей,
     инвентаря и т.п.
@param id [EN] Numeric identifier of the item / [RU] Числовой идентификатор элемента
@param s [EN] Display text shown to the player / [RU] Отображаемый текст для игрока
====================
*/
/*
====================
idListGUILocal::Add
====================
*/
void idListGUILocal::Add( int id, const idStr &s ) {
	// [EN] Index of an existing item with this id, or -1 if the item is new. / [RU] Индекс существующего элемента с этим id или -1, если элемент новый.
	int i = m_ids.FindIndex( id );
	if ( i == -1 ) {
		Append( s );
		m_ids.Append( id );
	} else {
		(*this)[ i ] = s;
	}
	StateChanged();
}

/*
====================
idListGUILocal::Push
[EN] Appends an item with automatic id equal to the current item count, then
     refreshes the GUI list. Convenient for simple lists where ids are not used
     by game code; affects only menu/PDA presentation.
[RU] Добавляет элемент с автоматическим id, равным текущему числу элементов,
     и обновляет список GUI. Удобно для простых списков, где id не используются
     игровым кодом; влияет только на отображение в меню/PDA.
@param s [EN] Display text of the new item / [RU] Отображаемый текст нового элемента
====================
*/
/*
====================
idListGUILocal::Push
====================
*/
void idListGUILocal::Push( const idStr& s ) {
	Append( s );
	m_ids.Append( m_ids.Num() );
	StateChanged();
}

/*
====================
idListGUILocal::Del
[EN] Removes the item with the given id from both parallel arrays and refreshes
     the GUI list. Returns false when the id is absent. Used when a save is
     deleted or an entry disappears from a player-facing list.
[RU] Удаляет элемент с указанным id из обоих параллельных массивов и обновляет
     список GUI. Возвращает false, если id не найден. Используется при удалении
     сохранения или исчезновении записи из списка игрока.
@param id [EN] Numeric identifier of the item to delete / [RU] Числовой идентификатор удаляемого элемента
@return [EN] True if the item existed and was removed / [RU] true, если элемент существовал и удалён
====================
*/
/*
====================
idListGUILocal::Del
====================
*/
bool idListGUILocal::Del(int id) {
	// [EN] Index of the item with this id, or -1 if it is not in the list. / [RU] Индекс элемента с этим id или -1, если его нет в списке.
	int i = m_ids.FindIndex(id);
	if ( i == -1 ) {
		return false;
	}
	m_ids.RemoveIndex( i );
	this->RemoveIndex( i );
	StateChanged();
	return true;
}

/*
====================
idListGUILocal::Clear
[EN] Removes all items and ids; if the list is bound to a GUI, calls StateChanged
     so the visible list and GUI item variables are also emptied. Used when a
     list window is reset or closed.
[RU] Удаляет все элементы и id; если список привязан к GUI, вызывает StateChanged,
     чтобы очистить и видимый список, и переменные элементов GUI. Используется
     при сбросе или закрытии окна списка.
====================
*/
/*
====================
idListGUILocal::Clear
====================
*/
void idListGUILocal::Clear() {
	m_ids.Clear();
	idList<idStr>::Clear();
	if ( m_pGUI ) {
		// will clear all the GUI variables and will set m_water back to 0
		StateChanged();
	}
}

/*
====================
idListGUILocal::IsConfigured
[EN] Returns true when the list is bound to a GUI instance (m_pGUI != NULL);
     callers use it to avoid using an unconfigured list. Interface safety check
     only, no gameplay effect.
[RU] Возвращает true, если список привязан к экземпляру GUI (m_pGUI != NULL);
     вызывающие используют это, чтобы не обращаться к ненастроенному списку.
     Только проверка безопасности интерфейса, на геймплей не влияет.
@return [EN] True if GUI binding exists / [RU] true, если привязка к GUI есть
====================
*/
/*
====================
idListGUILocal::IsConfigured
====================
*/
bool idListGUILocal::IsConfigured( void ) const {
	return m_pGUI != NULL;
}

/*
====================
idListGUILocal::SetStateChanges
[EN] Enables or disables pushing item updates into the GUI state dictionary and
     immediately synchronizes once. Disabling is useful while filling a list in a
     loop to avoid many intermediate GUI refreshes; the list still shows items
     after re-enabling.
[RU] Включает или отключает выталкивание обновлений элементов в словарь
     состояния GUI и сразу синхронизирует его. Отключение удобно при заполнении
     списка в цикле, чтобы избежать множества промежуточных обновлений GUI; после
     включения список всё равно покажет элементы.
@param enable [EN] True to push updates immediately, false to postpone / [RU] true — обновлять сразу, false — отложить
====================
*/
/*
====================
idListGUILocal::SetStateChanges
====================
*/
void idListGUILocal::SetStateChanges( bool enable ) {
	m_stateUpdates = enable;
	StateChanged();
}

/*
====================
idListGUILocal::Shutdown
[EN] Detaches the list from its GUI (m_pGUI = NULL), clears the list name and
     removes all items. Called when the user interface shuts down so the list
     cannot later write into a destroyed GUI; the visible list is cleared.
[RU] Отвязывает список от GUI (m_pGUI = NULL), очищает имя списка и удаляет все
     элементы. Вызывается при завершении работы интерфейса, чтобы список не писал
     позже в уничтоженный GUI; видимый список очищается.
====================
*/
/*
====================
idListGUILocal::Shutdown
====================
*/
void idListGUILocal::Shutdown( void ) {
	m_pGUI = NULL;
	m_name.Clear();
	Clear();
}
