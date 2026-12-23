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
[EN] File overview (RegExp.cpp): implementation of GUI register expression
     objects. Converts widget variables (vec4/vec2/vec3/rectangle/float/int/bool)
     to/from the global float register array, adds/parses register declarations
     from .gui files, looks them up by name and saves/loads them in demos and
     savegames. Registers drive menu/HUD values (health, ammo, text, colors);
     they affect the interface, not the 3D world directly.
[RU] Обзор файла (RegExp.cpp): реализация объектов регистров выражений GUI.
     Преобразует переменные виджетов (vec4/vec2/vec3/прямоугольник/float/int/bool)
     в глобальный массив float-регистров и обратно, добавляет/разбирает объявления
     регистров из .gui-файлов, ищет их по имени и сохраняет/загружает в демо и
     сохранениях. Регистры управляют значениями меню/HUD (здоровье, патроны, текст,
     цвета); влияют на интерфейс, а не на 3D-мир напрямую.
=============================================================================
*/
// [EN] Include precompiled engine headers. / [RU] Подключение предкомпилированных заголовков движка.
#include "../idlib/precompiled.h"
#pragma hdrstop

// [EN] Include GUI register declarations (class/fields implemented here). / [RU] Подключение объявлений регистров GUI (класс/поля реализуются здесь).
#include "RegExp.h"
// [EN] Include device context helpers used by GUI variables/materials. / [RU] Подключение помощников контекста устройства для переменных/материалов GUI.
#include "DeviceContext.h"
// [EN] Include idWindow (ParseExpression/ExpressionConstant) used when adding registers. / [RU] Подключение idWindow (ParseExpression/ExpressionConstant) при добавлении регистров.
#include "Window.h"
// [EN] Include local user interface definitions used for GUI state/remapping. / [RU] Подключение локального интерфейса для состояния/GUI.
#include "UserInterfaceLocal.h"

// [EN] Number of float slots occupied by each REGTYPE value (VEC4=4, FLOAT/BOOL/INT=1, STRING=0, VEC2=2, VEC3=3, RECTANGLE=4); indexes selected registers. / [RU] Число float-слотов для каждого типа REGTYPE (VEC4=4, FLOAT/BOOL/INT=1, STRING=0, VEC2=2, VEC3=3, RECTANGLE=4); индексация регистров.
int idRegister::REGCOUNT[NUMTYPES] = {4, 1, 1, 1, 0, 2, 3, 4};

/*
====================
idRegister::SetToRegs
[EN] Copies the bound GUI widget variable into the global float register array
     slots (health, ammo, positions, colors, rectangles, bools/ints/floats),
     skipping disabled/dictionary/non-evaluated variables. This is what makes HUD
     and menu expressions see fresh values; 3D gameplay is not changed directly.
[RU] Копирует связанную переменную виджета GUI в слоты глобального массива
     float-регистров (здоровье, патроны, позиции, цвета, прямоугольники, bool/int/float),
     пропуская отключённые/словарные/невычисляемые переменные. Так выражения HUD/меню
     видят свежие значения; геймплей 3D напрямую не меняется.
@param registers [EN] Global float register array to fill / [RU] Глобальный массив float-регистров для заполнения
====================
*/
/*
====================
idRegister::SetToRegs
====================
*/
	// [EN] Function entry: file-scope static implementation of idRegister::SetToRegs (no return). / [RU] Вход в функцию: статическая реализация idRegister::SetToRegs (без возврата).
void idRegister::SetToRegs( float *registers ) {
	// [EN] Loop index over this register's float slots (regCount entries). / [RU] Индекс цикла по float-слотам регистра (regCount записей).
	int i;
	// [EN] Temporary vec4 value holding converted widget data before writing to registers. / [RU] Временное vec4 со сконвертированными данными виджета до записи в регистры.
	idVec4 v;
	// [EN] Temporary vec2 value for VEC2 conversion. / [RU] Временное vec2 для преобразования VEC2.
	idVec2 v2;
	// [EN] Temporary vec3 value for VEC3 conversion. / [RU] Временное vec3 для преобразования VEC3.
	idVec3 v3;
	// [EN] Temporary rectangle value for RECTANGLE conversion to vec4 (x,y,w,h). / [RU] Временный прямоугольник для преобразования RECTANGLE в vec4 (x,y,w,h).
	idRectangle rect;

	// [EN] Skip if register disabled, unbound, uses a dictionary, or is not in eval mode (keeps old register values). / [RU] Пропустить, если регистр отключён, не привязан, использует словарь или не в eval-режиме (старые значения сохраняются).
	if ( !enabled || var == NULL || ( var && ( var->GetDict() || !var->GetEval() ) ) ) {
		return;
	}

	// [EN] Convert widget variable according to its REGTYPE into temporary vec4/members. / [RU] Преобразовать переменную виджета по REGTYPE во временные vec4/поля.
	switch( type ) {
		// [EN] VEC4: copy full 4-component vector directly into v. / [RU] VEC4: скопировать 4-компонентный вектор прямо в v.
		case VEC4: {
			v = *static_cast<idWinVec4*>(var);
			break;
		}
		// [EN] RECTANGLE: convert x,y,w,h rectangle Into vec4. / [RU] RECTANGLE: преобразовать прямоугольник x,y,w,h в vec4.
		case RECTANGLE: {
			rect = *static_cast<idWinRectangle*>(var);
			v = rect.ToVec4();
			break;
		}
		// [EN] VEC2: copy x,y into v[0],v[1] (remaining slots unused). / [RU] VEC2: скопировать x,y в v[0],v[1] (остальные слоты не используются).
		case VEC2: {
			v2 = *static_cast<idWinVec2*>(var);
			v[0] = v2[0];
			v[1] = v2[1];
			break;
		}
		// [EN] VEC3: copy x,y,z into v[0..2]. / [RU] VEC3: скопировать x,y,z в v[0..2].
		case VEC3: {
			v3 = *static_cast<idWinVec3*>(var);
			v[0] = v3[0];
			v[1] = v3[1];
			v[2] = v3[2];
			break;
		}
		// [EN] FLOAT: store single float in v[0]. / [RU] FLOAT: сохранить одно число в v[0].
		case FLOAT: {
			v[0] = *static_cast<idWinFloat*>(var);
			break;
		}
		// [EN] INT: convert integer widget value to float in v[0]. / [RU] INT: преобразовать целое значение виджета во float в v[0].
		case INT: {
			v[0] = *static_cast<idWinInt*>(var);
			break;
		}
		// [EN] BOOL: store boolean as 0/1 float in v[0]. / [RU] BOOL: сохранить булево как 0/1 во v[0].
		case BOOL: {
			v[0] = *static_cast<idWinBool*>(var);
			break;
		}
		// [EN] Unknown register type: fatal error (corrupted GUI definition). / [RU] Неизвестный тип регистра: фатальная ошибка (повреждённое описание GUI).
		default: {
			common->FatalError( "idRegister::SetToRegs: bad reg type" );
			break;
		}
	}
	// [EN] Write the first regCount components into the global register slots indexed by regs[]. / [RU] Записать первые regCount компонентов в глобальные слоты регистров по индексам regs[].
	for ( i = 0; i < regCount; i++ ) {
		registers[ regs[ i ] ] = v[i];
	}
}

/*
====================
idRegister::GetFromRegs
[EN] Reads float values from the global register array back into the bound GUI
     widget variable (vec4/vec2/vec3/rectangle/float/int/bool), converting bool as
     nonzero. This updates menus/HUD widgets after expression evaluation; it does
     not modify the 3D world.
[RU] Читает float-значения из глобального массива регистров обратно в связанную
     переменную GUI (vec4/vec2/vec3/rectangle/float/int/bool), преобразуя bool как
     «не ноль». Обновляет виджеты меню/HUD после вычисления выражений; 3D-мир не
     меняет.
@param registers [EN] Global float register array to read / [RU] Глобальный массив float-регистров для чтения
====================
*/
/*
=================
idRegister::GetFromRegs
=================
*/
	// [EN] Entry point: copies register slots back into widget variable. / [RU] Точка входа: копирует слоты регистров обратно в переменную виджета.
void idRegister::GetFromRegs( float *registers ) {
	// [EN] Temporary vec4 holding values read from the global register slots. / [RU] Временный vec4 со значениями из глобальных слотов регистров.
	idVec4 v;
	// [EN] Temporary rectangle for RECTANGLE reconstruction from vec4. / [RU] Временный прямоугольник для восстановления RECTANGLE из vec4.
	idRectangle rect;

	// [EN] Skip disabled/unbound/dictionary/non-eval registers; their widget variables stay unchanged. / [RU] Пропустить отключённые/непривязанные/словарные/не-eval регистры; переменные виджетов не меняются.
	if (!enabled || var == NULL || (var && (var->GetDict() || !var->GetEval()))) {
		return;
	}

	// [EN] Read slot loop: copy first regCount floats from global registers into v. / [RU] Цикл чтения: скопировать первые regCount float из глобальных регистров в v.
	for ( int i = 0; i < regCount; i++ ) {
		v[i] = registers[regs[i]];
	}

	// [EN] Store back into widget variable according to REGTYPE. / [RU] Записать обратно в переменную виджета по REGTYPE.
	switch( type ) {
		// [EN] VEC4: assign vec4 directly to idWinVec4 variable. / [RU] VEC4: присвоить vec4 переменной idWinVec4.
		case VEC4: {
			*dynamic_cast<idWinVec4*>(var) = v;
			break;
		}
		// [EN] RECTANGLE: rebuild x,y,w,h from vec4 components and assign. / [RU] RECTANGLE: восстановить x,y,w,h из vec4 и присвоить.
		case RECTANGLE: {
			rect.x = v.x;
			rect.y = v.y;
			rect.w = v.z;
			rect.h = v.w;
			*static_cast<idWinRectangle*>(var) = rect;
			break;
		}
		// [EN] VEC2: convert vec4 to vec2 and assign. / [RU] VEC2: преобразовать vec4 в vec2 и присвоить.
		case VEC2: {
			*static_cast<idWinVec2*>(var) = v.ToVec2();
			break;
		}
		// [EN] VEC3: convert vec4 to vec3 and assign. / [RU] VEC3: преобразовать vec4 в vec3 и присвоить.
		case VEC3: {
			*static_cast<idWinVec3*>(var) = v.ToVec3();
			break;
		}
		// [EN] FLOAT: assign v[0] to float widget variable. / [RU] FLOAT: присвоить v[0] переменной float.
		case FLOAT: {
			*static_cast<idWinFloat*>(var) = v[0];
			break;
		}
		// [EN] INT: assign v[0] (implicitly converted to int) to int widget variable. / [RU] INT: присвоить v[0] (с преобразованием в int) переменной int.
		case INT: {
			*static_cast<idWinInt*>(var) = v[0];
			break;
		}
		// [EN] BOOL: any nonzero value becomes true, zero becomes false. / [RU] BOOL: любое ненулевое значение — true, ноль — false.
		case BOOL: {
			*static_cast<idWinBool*>(var) = ( v[0] != 0.0f );
			break;
		}
		// [EN] Unknown register type: fatal error. / [RU] Неизвестный тип регистра: фатальная ошибка.
		default: {
			common->FatalError( "idRegister::GetFromRegs: bad reg type" );
			break;
		}
	}
}

/*
====================
idRegister::ReadFromDemoFile
[EN] Restores register metadata (enabled/type/regCount/slot indices/name) from a
     demo recording so demo playback creates identical GUI registers and menus/HUD
     look the same as during recording.
[RU] Восстанавливает метаданные регистра (enabled/type/regCount/индексы слотов/имя)
     из записи демо, чтобы при воспроизведении создавались те же регистры GUI и
     меню/HUD выглядели как при записи.
@param f [EN] Demo file being read / [RU] Файл демо для чтения
====================
*/
/*
=================
idRegister::ReadFromDemoFile
=================
*/
	// [EN] Read enabled flag, type, slot count, four slot indices and hashed name. / [RU] Читать флаг enabled, тип, число слотов, четыре индекса и хэшированное имя.
void idRegister::ReadFromDemoFile(idDemoFile *f) {
	f->ReadBool( enabled );
	// [EN] Loop index over the four stored regs[] slots. / [RU] Индекс по четырём слотам regs[].
	f->ReadShort( type );
	f->ReadInt( regCount );
	for ( int i = 0; i < 4; i++ )
		f->ReadUnsignedShort( regs[i] );
	// [EN] Read name as hash string from demo to avoid storing full text repeatedly. / [RU] Прочитать имя как hash-строку из демо (экономия текста).
	name = f->ReadHashString();
}

/*
====================
idRegister::WriteToDemoFile
[EN] Writes register metadata (enabled/type/regCount/slot indices/name) into a
     demo recording so later playback recreates the same GUI register state.
[RU] Записывает метаданные регистра (enabled/type/regCount/индексы слотов/имя) в
     запись демо, чтобы проигрывание восстановило то же состояние регистра GUI.
@param f [EN] Demo file being written / [RU] Файл демо для записи
====================
*/
/*
=================
idRegister::WriteToDemoFile
=================
*/
	// [EN] Write enabled, type, regCount, four slot indices and hashed name into demo file. / [RU] Записать enabled, тип, regCount, четыре индекса и hash-имя в демо-файл.
void idRegister::WriteToDemoFile( idDemoFile *f ) {
	f->WriteBool( enabled );
	f->WriteShort( type );
	f->WriteInt( regCount );
	// [EN] Loop index over the four slot indices. / [RU] Индекс по четырём индексам слотов.
	for (int i = 0; i < 4; i++)
		f->WriteUnsignedShort( regs[i] );
	f->WriteHashString( name );
}

/*
====================
idRegister::WriteToSaveGame
[EN] Saves this register (enabled/type/regCount/slot list/name and bound widget
     variable state) into a savegame so loading restores the same menu/HUD values.
[RU] Сохраняет регистр (enabled/type/regCount/слоты/имя и состояние связанной
     переменной виджета) в сохранение, чтобы загрузка вернула те же значения меню/HUD.
@param savefile [EN] Save file being written / [RU] Файл сохранения для записи
====================
*/
/*
=================
idRegister::WriteToSaveGame
=================
*/
	// [EN] Entry: write register metadata and widget variable state. / [RU] Вход: запись метаданных регистра и состояния переменной виджета.
void idRegister::WriteToSaveGame( idFile *savefile ) {
	// [EN] Length of register name string in bytes for serialization. / [RU] Длина строки имени регистра в байтах для сериализации.
	int len;

	savefile->Write( &enabled, sizeof( enabled ) );
	savefile->Write( &type, sizeof( type ) );
	savefile->Write( &regCount, sizeof( regCount ) );
	savefile->Write( &regs[0], sizeof( regs ) );

	// [EN] Compute and write name length then name bytes. / [RU] Вычислить и записать длину имени, затем байты имени.
	len = name.Length();
	savefile->Write( &len, sizeof( len ) );
	savefile->Write( name.c_str(), len );

	// [EN] Save bound widget variable's own state (value/expression) after register metadata. / [RU] Сохранить состояние связанной переменной виджета после метаданных регистра.
	var->WriteToSaveGame( savefile );
}

/*
====================
idRegister::ReadFromSaveGame
[EN] Restores register metadata/name from a savegame and then restores its bound
     widget variable state, bringing back saved menu/HUD values after loading.
[RU] Восстанавливает метаданные/имя регистра из сохранения, а затем состояние
     связанной переменной виджета, возвращая сохранённые значения меню/HUD.
@param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
====================
*/
/*
================
idRegister::ReadFromSaveGame
================
*/
	// [EN] Entry: read register metadata and widget variable state. / [RU] Вход: чтение метаданных регистра и переменной виджета.
void idRegister::ReadFromSaveGame( idFile *savefile ) {
	// [EN] Length of register name read from savegame. / [RU] Длина имени регистра из сохранения.
	int len;

	savefile->Read( &enabled, sizeof( enabled ) );
	savefile->Read( &type, sizeof( type ) );
	savefile->Read( &regCount, sizeof( regCount ) );
	savefile->Read( &regs[0], sizeof( regs ) );

	// [EN] Resize/fill name buffer to len and read stored name characters. / [RU] Подготовить буфер name длиной len и прочитать символы имени.
	savefile->Read( &len, sizeof( len ) );
	name.Fill( ' ', len );
	savefile->Read( &name[0], len );

	// [EN] Restore bound widget variable's saved state/value. / [RU] Восстановить сохранённое состояние/значение переменной виджета.
	var->ReadFromSaveGame( savefile );
}

/*
====================
idRegisterList::AddReg
[EN] Adds a register with explicit initial float values (code-created GUI
     variables): creates idRegister, binds widget variable and allocates expression
     constant slots in the window; indexes it by name for lookups. No-op if name exists.
[RU] Добавляет регистр с явными начальными значениями (переменные GUI из кода):
     создаёт idRegister, привязывает переменную и выделяет слоты констант в окне;
     индексирует по имени. Ничего не делает, если имя уже есть.
@param name [EN] Register name / [RU] Имя регистра
@param type [EN] REGTYPE type / [RU] Тип REGTYPE
@param data [EN] Initial vec4 components / [RU] Начальные компоненты vec4
@param win [EN] Owning window for expression constants / [RU] Окно для констант выражений
@param var [EN] Bound GUI widget variable / [RU] Привязанная переменная виджета
====================
*/
/*
====================
idRegisterList::AddReg
====================
*/
	// [EN] Entry: create register only if no register with this name exists. / [RU] Вход: создать регистр, только если имени ещё нет.
void idRegisterList::AddReg( const char *name, int type, idVec4 data, idWindow *win, idWinVar *var ) {
	if ( FindReg( name ) == NULL ) {
	// [EN] Ensure type is a valid REGTYPE value in debug builds. / [RU] Проверить валидность типа REGTYPE в debug-сборке.
		assert( type >= 0 && type < idRegister::NUMTYPES );
	// [EN] Number of components/slots for this type (REGCOUNT[type]). / [RU] Число компонентов/слотов для типа (REGCOUNT[type]).
		int numRegs = idRegister::REGCOUNT[type];
	// [EN] Allocate new register object with name/type. / [RU] Выделить объект регистра с именем/типом.
		idRegister *reg = new idRegister( name, type );
	// [EN] Bind the GUI variable whose value will be copied to/from slots. / [RU] Привязать переменную GUI, значение которой копируется в слоты и обратно.
		reg->var = var;
	// [EN] For each component i of the type, create a window expression constant slot from data[i]. / [RU] Для каждого компонента i создать константу выражения окна из data[i].
		for ( int i = 0; i < numRegs; i++ ) {
			reg->regs[i] = win->ExpressionConstant(data[i]);
		}
	// [EN] Compute hash key for name and add register to list/index. / [RU] Вычислить hash-ключ имени и добавить регистр в список/индекс.
		int hash = regHash.GenerateKey( name, false );
		regHash.Add( hash, regs.Append( reg ) );
	}
}

/*
====================
idRegisterList::AddReg
[EN] Adds or updates a register parsed from a .gui declaration: for a new name
     creates register and parses string token or comma-separated expressions; for an
     existing name rebinds variable/expressions. Controls which menu/HUD values
     .gui scripts can reference.
[RU] Добавляет/обновляет регистр из объявления .gui: для нового имени создаёт
     регистр и разбирает строковый токен или выражения через запятую; для
     существующего перепривязывает переменную/выражения. Определяет, какие значения
     меню/HUD доступны скриптам .gui.
@param name [EN] Register name / [RU] Имя регистра
@param type [EN] REGTYPE value / [RU] Тип REGTYPE
@param src [EN] Parser at initial value/expression / [RU] Парсер на значении/выражении
@param win [EN] Owning window / [RU] Окно-владелец
@param var [EN] Bound widget variable / [RU] Переменная виджета
====================
*/
/*
====================
idRegisterList::AddReg
====================
*/
	// [EN] Entry point of parser-based AddReg. / [RU] Входная точка AddReg с парсером.
void idRegisterList::AddReg( const char *name, int type, idParser *src, idWindow *win, idWinVar *var ) {
	// [EN] Pointer to existing or newly created register. / [RU] Указатель на существующий или новый регистр.
	idRegister* reg;

	// [EN] Look up existing register by name (case-insensitive). / [RU] Найти существующий регистр по имени (без учёта регистра).
	reg = FindReg( name );

	// [EN] New register branch: validate type, allocate register and bind variable. / [RU] Ветка нового регистра: проверить тип, выделить регистр и привязать переменную.
	if ( reg == NULL ) {
		assert(type >= 0 && type < idRegister::NUMTYPES);
	// [EN] Number of float/string values expected for this type. / [RU] Число ожидаемых значений типа.
		int numRegs = idRegister::REGCOUNT[type];
	// [EN] Create register and bind to widget variable. / [RU] Создать регистр и привязать переменную.
		reg = new idRegister( name, type );
		reg->var = var;
	// [EN] STRING type: read one string token, localize it and initialize widget string variable. / [RU] STRING: прочитать строковый токен, локализовать и инициализировать переменную.
		if ( type == idRegister::STRING ) {
		// [EN] Temporary token holding the parsed string literal/identifier. / [RU] Временный токен со строковым литералом/идентификатором.
			idToken tok;
			if ( src->ReadToken( &tok ) ) {
		// [EN] Translate/interpret token via language dictionary before assigning to string widget. / [RU] Локализовать токен через словарь языка перед присвоением строке.
				tok = common->GetLanguageDict()->GetString( tok );
				var->Init( tok, win );
		// [EN] Initialize bound string variable with parsed text in current window. / [RU] Инициализировать строковую переменную текстом в текущем окне.
			}
		// [EN] Non-string types: parse one expression per slot separated by commas. / [RU] Нестроковые типы: разобрать по выражению на слот через запятую.
		} else {
			for ( int i = 0; i < numRegs; i++ ) {
			// [EN] Parse expression for slot i and store expression constant index. / [RU] Разобрать выражение для слота i и сохранить индекс константы.
				reg->regs[i] = win->ParseExpression(src, NULL);
				if ( i < numRegs-1 ) {
			// [EN] Require comma between components except after the last one. / [RU] Требовать запятую между компонентами, кроме последнего.
					src->ExpectTokenString(",");
				}
			}
		}
		// [EN] Hash and append newly created register to list/index. / [RU] Добавить новый регистр в список/индекс.
		int hash = regHash.GenerateKey( name, false );
		regHash.Add( hash, regs.Append( reg ) );
		// [EN] Existing register branch: rebind variable and re-parse values/string. / [RU] Ветка существующего регистра: перепривязать переменную и переразобрать значения.
	} else {
		int numRegs = idRegister::REGCOUNT[type];
		reg->var = var;
		// [EN] STRING: read token and initialize string variable. / [RU] STRING: прочитать токен и инициализировать строковую переменную.
		if ( type == idRegister::STRING ) {
			// [EN] Read string token for existing STRING register. / [RU] Прочитать строковый токен для существующего STRING-регистра.
			idToken tok;
			if ( src->ReadToken( &tok ) ) {
				var->Init( tok, win );
			}
		} else {
			// [EN] Parse expressions for existing numeric/vector register slots. / [RU] Разобрать выражения для слотов существующего числового/векторного регистра.
			for ( int i = 0; i < numRegs; i++ ) {
				// [EN] Parse expression for slot i and store it. / [RU] Разобрать выражение слота i и сохранить.
				reg->regs[i] = win->ParseExpression( src, NULL );
				if ( i < numRegs-1 ) {
				// [EN] Require comma between components. / [RU] Требовать запятую между компонентами.
					src->ExpectTokenString(",");
				}
			}
		}
	}
}

/*
====================
idRegisterList::GetFromRegs
[EN] Copies values from the global float register array back into every GUI
     widget variable in this list (updating visible menu/HUD values after evaluation).
[RU] Копирует значения из глобального массива float-регистров обратно во все
     переменные виджетов этого списка (обновляет видимые значения меню/HUD).
@param registers [EN] Global register array / [RU] Глобальный массив регистров
====================
*/
/*
====================
idRegisterList::GetFromRegs
====================
*/
	// [EN] Entry: iterate all registers and copy global slots into their variables. / [RU] Вход: обойти все регистры и скопировать глобальные слоты в переменные.
void idRegisterList::GetFromRegs(float *registers) {
	// [EN] Loop index over owned register pointers. / [RU] Индекс по указателям регистров.
	for ( int i = 0; i < regs.Num(); i++ ) {
		regs[i]->GetFromRegs( registers );
	}
}

/*
====================
idRegisterList::SetToRegs
[EN] Copies every GUI widget variable in this list into the global float register
     array before expression/script evaluation so menus/HUD read fresh values.
[RU] Копирует переменные виджетов списка в глобальный массив float-регистров перед
     вычислением выражений/скриптов, чтобы меню/HUD читали свежие значения.
@param registers [EN] Global register array / [RU] Глобальный массив регистров
====================
*/
/*
====================
idRegisterList::SetToRegs
====================
*/

	// [EN] Entry: iterate all registers and copy their variable values to global array. / [RU] Вход: обойти регистры и скопировать значения переменных в глобальный массив.
void idRegisterList::SetToRegs( float *registers ) {
	// [EN] Loop index over registers. / [RU] Индекс по регистрам.
	int i;
	for ( i = 0; i < regs.Num(); i++ ) {
		regs[i]->SetToRegs( registers );
	}
}

/*
====================
idRegisterList::FindReg
[EN] Looks up a register by name using the hash index and case-insensitive compare;
     returns NULL if not present (GUI script references unknown variable).
[RU] Ищет регистр по имени через hash-индекс и регистронезависимое сравнение;
     возвращает NULL если отсутствует (скрипт ссылается на неизвестную переменную).
@param name [EN] Register name / [RU] Имя регистра
@return [EN] Register pointer or NULL / [RU] Указатель на регистр или NULL
====================
*/
/*
====================
idRegisterList::FindReg
====================
*/
	// [EN] Entry: compute hash and scan matching hash bucket list. / [RU] Вход: вычислить hash и просмотреть корзину совпадающих записей.
idRegister *idRegisterList::FindReg( const char *name ) {
	// [EN] Hash key of requested register name. / [RU] Hash-ключ искомого имени регистра.
	int hash = regHash.GenerateKey( name, false );
	// [EN] Iterate hash chain entries (i is index into regs list). / [RU] Обход цепочки hash (i — индекс в списке regs).
	for ( int i = regHash.First( hash ); i != -1; i = regHash.Next( i ) ) {
		if ( regs[i]->name.Icmp( name ) == 0 ) {
			return regs[i];
		}
	}
	return NULL;
}

/*
====================
idRegisterList::Reset
[EN] Deletes all owned register objects and clears hash index; called when a GUI
     is reloaded/destroyed, releasing menu/HUD register bindings.
[RU] Удаляет все объекты регистров и очищает hash-индекс; вызывается при перезагрузке/
     уничтожении GUI, освобождая привязки регистров меню/HUD.
====================
*/
/*
====================
idRegisterList::Reset
====================
*/
	// [EN] Entry: free all registers and clear lookup data. / [RU] Вход: освободить все регистры и очистить данные поиска.
void idRegisterList::Reset() {
	regs.DeleteContents( true );
	regHash.Clear();
}

/*
====================
idRegisterList::ReadFromDemoFile
[EN] Replaces the register list from a demo recording: reads count, deletes old
     registers and recreates each via idRegister::ReadFromDemoFile; playback restores
     the same GUI register set/state.
[RU] Заменяет список регистров по записи демо: читает количество, удаляет старые
     регистры и пересоздаёт каждый через idRegister::ReadFromDemoFile; проигрывание
     восстанавливает тот же набор/состояние регистров GUI.
@param f [EN] Demo file / [RU] Файл демо
====================
*/
/*
====================
idRegisterList::ReadFromSaveGame
====================
*/
	// [EN] Entry: read register count from demo, clear list and recreate registers. / [RU] Вход: прочитать число регистров, очистить список и пересоздать.
void idRegisterList::ReadFromDemoFile(idDemoFile *f) {
	// [EN] Number of registers stored in demo. / [RU] Число регистров в демо.
	int c;

	f->ReadInt( c );
	regs.DeleteContents( true );
	// [EN] Loop index over demo register count. / [RU] Индекс по числу регистров демо.
	for ( int i = 0; i < c; i++ ) {
	// [EN] Allocate a fresh register object to read from demo. / [RU] Выделить новый регистр для чтения из демо.
		idRegister *reg = new idRegister;
		reg->ReadFromDemoFile( f );
		regs.Append( reg );
	}
}

/*
====================
idRegisterList::WriteToDemoFile
[EN] Writes all registers (count then each register metadata) into a demo recording
     for later playback restoration.
[RU] Записывает все регистры (количество и метаданные каждого) в запись демо для
     последующего восстановления при проигрывании.
@param f [EN] Demo file / [RU] Файл демо
====================
*/
/*
====================
idRegisterList::ReadFromSaveGame
====================
*/
	// [EN] Entry: write register count and then each register to demo. / [RU] Вход: записать число регистров и каждый регистр в демо.
void idRegisterList::WriteToDemoFile(idDemoFile *f) {
	// [EN] Number of registers to serialize. / [RU] Число сериализуемых регистров.
	int c = regs.Num();

	f->WriteInt( c );
	// [EN] Loop index over registers. / [RU] Индекс по регистрам.
	for ( int i = 0 ; i < c; i++ ) {
		regs[i]->WriteToDemoFile(f);
	}
}

/*
====================
idRegisterList::WriteToSaveGame
[EN] Writes register count and every register's metadata/widget state into a
     savegame so loading restores all menu/HUD registers.
[RU] Записывает число регистров и состояние каждого регистра/переменной в
     сохранение, чтобы загрузка восстановила все регистры меню/HUD.
@param savefile [EN] Save file / [RU] Файл сохранения
====================
*/
/*
=====================
idRegisterList::WriteToSaveGame
=====================
*/
	// [EN] Entry: write number of registers then call WriteToSaveGame for each. / [RU] Вход: записать число регистров и вызвать WriteToSaveGame для каждого.
void idRegisterList::WriteToSaveGame( idFile *savefile ) {
	// [EN] Loop index and register count temporaries. / [RU] Временные индекс и число регистров.
	int i, num;

	// [EN] Read register count and write it to savegame. / [RU] Получить число регистров и записать его в сохранение.
	num = regs.Num();
	savefile->Write( &num, sizeof( num ) );

	// [EN] Loop over registers and save each register's state. / [RU] Обойти регистры и сохранить состояние каждого.
	for ( i = 0; i < num; i++ ) {
		regs[i]->WriteToSaveGame( savefile );
	}
}

/*
====================
idRegisterList::ReadFromSaveGame
[EN] Reads the saved register count and restores each register's metadata and
     widget state from a savegame; returns menu/HUD registers to saved values.
[RU] Читает сохранённое число регистров и восстанавливает метаданные/состояние
     каждого регистра из сохранения; возвращает регистрам меню/HUD сохранённые значения.
@param savefile [EN] Save file / [RU] Файл сохранения
====================
*/
/*
====================
idRegisterList::ReadFromSaveGame
====================
*/
	// [EN] Entry: read register count and restore each register from savegame. / [RU] Вход: прочитать число регистров и восстановить каждый из сохранения.
void idRegisterList::ReadFromSaveGame( idFile *savefile ) {
	// [EN] Loop index and register count temporaries. / [RU] Временные индекс и число регистров.
	int i, num;

	// [EN] Read register count from savegame into num. / [RU] Прочитать число регистров из сохранения в num.
	savefile->Read( &num, sizeof( num ) );
	// [EN] Loop over restored registers and read each register's state. / [RU] Пройти по восстановленным регистрам и прочитать состояние каждого.
	for ( i = 0; i < num; i++ ) {
		regs[i]->ReadFromSaveGame( savefile );
	}
}
