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

	[EN] File overview: implementation of the base GUI window variable (idWinVar)
	     and the multi-variable helper (idMultiWinVar), both declared in Winvar.h.
	     A "winvar" is a variable used by GUI scripts: it can be a plain local
	     value, or be bound to the GUI state dictionary (idDict) or to an engine
	     cvar. Names beginning with "gui::" refer to variables in the GUI state
	     dictionary; other names are plain window variables. This file shows how
	     such names are initialised, registered with the owning window for updates,
	     and how groups of variables are set/updated together.

	[RU] Обзор файла: реализация базовой переменной GUI-окна (idWinVar) и помощника
	     для группы переменных (idMultiWinVar), объявленных в Winvar.h.
	     «winvar» — переменная, используемая GUI-скриптами: либо обычное локальное
	     значение, либо переменная, привязанная к словарю состояния GUI (idDict) или
	     к cvar движка. Имена, начинающиеся с "gui::", ссылаются на переменные
	     словаря состояния GUI; остальные — обычные переменные окна. Здесь показано,
	     как такие имена инициализируются, регистрируются в окне-владельце для
	     обновления и как группы переменных задаются/обновляются вместе.

===============================================================================
*/
#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Window.h"
#include "Winvar.h"
#include "UserInterfaceLocal.h"

/*
====================
[EN] idWinVar: constructor of the base GUI variable. Starts as an unbound
     local variable: guiDict = NULL (not tied to a GUI state dictionary),
     name = NULL (allocated later by SetName/SetGuiInfo), eval = true
     (the variable is allowed to be evaluated by GUI expressions).
[RU] idWinVar: конструктор базовой GUI-переменной. Начинается как несвязанная
     локальная переменная: guiDict = NULL (не привязана к словарю состояния GUI),
     name = NULL (выделяется позже в SetName/SetGuiInfo), eval = true
     (переменной разрешено вычисляться в выражениях GUI).
====================
*/
idWinVar::idWinVar() { 
	guiDict = NULL; 
	name = NULL; 
	eval = true;
}

/*
====================
[EN] ~idWinVar: virtual destructor. Frees the allocated name string and clears
     the pointer. Note (original quirk): SetName allocates with new char[...] and
     frees with delete[], while this destructor uses scalar delete on name - a
     mismatched form of delete kept as in the original code.
[RU] ~idWinVar: виртуальный деструктор. Освобождает выделенную строку name и
     обнуляет указатель. Замечание (особенность оригинала): SetName выделяет память
     через new char[...] и освобождает через delete[], а этот деструктор использует
     скалярный delete для name — несовпадающая форма delete сохранена как в оригинале.
====================
*/
idWinVar::~idWinVar() { 
	delete name;
	name = NULL;
}

/*
====================
[EN] SetGuiInfo: binds this variable to a GUI state dictionary and sets its lookup
     name. After this, NeedsUpdate() returns true and Update()/Set() read/write the
     dictionary entry.
     @param gd [EN] pointer to the GUI state dictionary (idDict), may be NULL.
               [RU] указатель на словарь состояния GUI (idDict), может быть NULL.
     @param _name [EN] variable name inside the dictionary (without "gui::" prefix).
                   [RU] имя переменной внутри словаря (без префикса "gui::").
[RU] SetGuiInfo: привязывает переменную к словарю состояния GUI и задаёт имя для
     поиска. После этого NeedsUpdate() возвращает true, а Update()/Set() читают и
     пишут запись словаря.
====================
*/
void idWinVar::SetGuiInfo(idDict *gd, const char *_name) { 
	guiDict = gd; 
	SetName(_name); 
}


/*
====================
[EN] Init: initialises the variable from the name written in the GUI script. If
     the name starts with "gui:" (and is longer than 5 characters), the name is
     treated as a reference to the GUI state dictionary: guiDict is set, the
     prefix is stripped and the variable is registered with the window's update
     list (so the window re-reads it each frame). Otherwise it is a plain local
     variable and Set(name) is called.
     Original quirks: the test checks key[0..3] == "gui:" and len > 5, while the
     stripped prefix length is VAR_GUIPREFIX_LEN = strlen("gui::") = 5; so "gui::x"
     works, "gui:x" (len 5) is treated as local, and a malformed "gui:ab" (len 6)
     would be accepted and strip 5 characters, leaving "b".
     @param _name [EN] name text from the GUI script.
                   [RU] текст имени из GUI-скрипта.
     @param win [EN] owning window used to reach the GUI state dict and register for updates.
                [RU] окно-владелец, через которое берётся словарь состояния GUI и регистрируется обновление.
[RU] Init: инициализирует переменную по имени, записанному в GUI-скрипте. Если имя
     начинается с "gui:" (и длиннее 5 символов), оно считается ссылкой на словарь
     состояния GUI: задаётся guiDict, префикс отрезается, а переменная добавляется в
     список обновления окна (окно перечитывает её каждый кадр). Иначе это обычная
     локальная переменная, вызывается Set(name).
     Особенности оригинала: проверка смотрит key[0..3] == "gui:" и len > 5, а длина
     отрезаемого префикса VAR_GUIPREFIX_LEN = strlen("gui::") = 5; поэтому "gui::x"
     работает, "gui:x" (длина 5) считается локальным, а некорректное "gui:ab"
     (длина 6) было бы принято и отрезало 5 символов, оставив "b".
====================
*/
void idWinVar::Init(const char *_name, idWindow *win) {
// [EN] key: working copy of the name; the "gui::" prefix is stripped from it.
// [RU] key: рабочая копия имени; из неё отрезается префикс "gui::".
	idStr key = _name;
	guiDict = NULL;
// [EN] len: length of the name in characters, used for prefix checks and stripping.
// [RU] len: длина имени в символах; нужна для проверки префикса и его отрезания.
	int len = key.Length();
// [EN] Branch explanation: "gui::name" (state dictionary variable) vs plain window variable.
// [RU] Пояснение ветвления: "gui::name" (переменная словаря состояния) или обычная переменная окна.
	if (len > 5 && key[0] == 'g' && key[1] == 'u' && key[2] == 'i' && key[3] == ':') {
		key = key.Right(len - VAR_GUIPREFIX_LEN);
		SetGuiInfo( win->GetGui()->GetStateDict(), key );
		win->AddUpdateVar(this);
	} else {
		Set(_name);
	}
}

/*
====================
[EN] idMultiWinVar::Set: assigns the same text value to every variable in the list
     (idMultiWinVar is an idList<idWinVar*>).
     @param val [EN] text value to assign.
                [RU] текстовое значение для присваивания.
[RU] idMultiWinVar::Set: присваивает одно и то же текстовое значение каждой
     переменной списка (idMultiWinVar — это idList<idWinVar*>).
====================
*/
void idMultiWinVar::Set( const char *val ) {
// [EN] i: loop index over the attached variables (0 .. Num()-1).
// [RU] i: индекс цикла по привязанным переменным (0 .. Num()-1).
	for ( int i = 0; i < Num(); i++ ) {
		(*this)[i]->Set( val );
	}
}

// [EN] idMultiWinVar::Update: re-reads every attached variable from its source
//      (GUI state dictionary) by calling Update() on each; i is the loop index.
// [RU] idMultiWinVar::Update: перечитывает каждую привязанную переменную из источника
//      (словаря состояния GUI), вызывая Update() у каждой; i — индекс цикла.
void idMultiWinVar::Update( void ) {
// [EN] i: loop index over the attached variables (0 .. Num()-1).
// [RU] i: индекс цикла по привязанным переменным (0 .. Num()-1).
	for ( int i = 0; i < Num(); i++ ) {
		(*this)[i]->Update();
	}
}

/*
====================
[EN] idMultiWinVar::SetGuiInfo: binds all attached variables to the given GUI state
     dictionary, using each variable's current text value (c_str()) as its lookup
     name (so the list's strings are the dictionary keys). Loop index i runs over
     the list.
     @param dict [EN] GUI state dictionary that all variables will read/write.
                 [RU] словарь состояния GUI, с которым будут работать все переменные.
[RU] idMultiWinVar::SetGuiInfo: привязывает все переменные списка к данному словарю
     состояния GUI, используя текущее текстовое значение каждой переменной (c_str())
     как имя для поиска (т.е. строки списка являются ключами словаря). Индекс цикла i
     пробегает по списку.
====================
*/
void idMultiWinVar::SetGuiInfo( idDict *dict ) {
// [EN] i: loop index over the attached variables (0 .. Num()-1).
// [RU] i: индекс цикла по привязанным переменным (0 .. Num()-1).
	for ( int i = 0; i < Num(); i++ ) {
		(*this)[i]->SetGuiInfo( dict, (*this)[i]->c_str() );
	}
}

