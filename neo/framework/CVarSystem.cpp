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

#include "../idlib/precompiled.h"
#pragma hdrstop


/*
===============================================================================

	[EN] File overview: implementation of the cvar registry. A cvar declared in
	     C++ (static cvar) is an idCVar wrapper object; the real storage is an
	     idInternalCVar owned by idCVarSystemLocal. The registry is reachable
	     through the global pointer `cvarSystem`.
	[RU] Обзор файла: реализация реестра cvar. Cvar, объявленный в C++
	     (статический cvar), — это объект-обёртка idCVar; настоящее хранилище —
	     idInternalCVar, которым владеет idCVarSystemLocal. Реестр доступен
	     через глобальный указатель `cvarSystem`.

	[EN] How a cvar value flows:
	       console "set name value" / C++ SetCVar*() -> idInternalCVar::Set()
	       -> valueString (text) -> UpdateValue() recalculates integerValue and
	       floatValue -> modified flags are raised so configs can be saved.
	[RU] Как проходит значение cvar:
	       консольная команда "set имя значение" / C++ SetCVar*() -> idInternalCVar::Set()
	       -> valueString (текст) -> UpdateValue() пересчитывает integerValue и
	       floatValue -> поднимаются флаги изменений, чтобы конфиг можно было сохранить.

===============================================================================
*/
idCVar * idCVar::staticVars = NULL;
// [EN] staticVars: head of the linked list of statically declared cvars of this module
//      (the game DLL keeps its own copy, see Game_local.cpp). NULL = nothing collected yet.
// [RU] staticVars: голова списка статических cvar этого модуля (у игровой DLL своя
//      копия, см. Game_local.cpp). NULL = список ещё пуст.

/*
===============================================================================

	idInternalCVar

===============================================================================
*/

class idInternalCVar : public idCVar {
	friend class idCVarSystemLocal;
public:
	// [EN] idInternalCVar( void ): empty default constructor (the object is filled in later).
	// [RU] idInternalCVar( void ): пустой конструктор по умолчанию (поля заполняются позже).
							idInternalCVar( void );
	/*
	====================
	[EN] idInternalCVar: creates a user (non-static) cvar that does not exist in C++ code.
	     @param newName [EN] cvar name / [RU] имя cvar
	     @param newValue [EN] initial value text; also used as the reset value / [RU] начальное значение текстом; оно же значение для сброса
	     @param newFlags [EN] CVAR_* flags; CVAR_STATIC is stripped, CVAR_MODIFIED is added / [RU] флаги CVAR_*; CVAR_STATIC убирается, CVAR_MODIFIED добавляется
	[RU] idInternalCVar: создаёт пользовательский (не static) cvar, которого нет в C++ коде.
	====================
	*/
							idInternalCVar( const char *newName, const char *newValue, int newFlags );
	/*
	====================
	[EN] idInternalCVar: creates the shared storage from a statically declared wrapper.
	     Copies name, value, description, flags, numeric range and the allowed string list
	     (deep copy), then recalculates values and cheat status.
	[RU] idInternalCVar: создаёт общее хранилище по статически объявленной обёртке.
	     Копирует имя, значение, описание, флаги, числовой диапазон и список допустимых
	     строк (глубокой копией), затем пересчитывает значения и статус чита.
	@param cvar [EN] Static wrapper being registered. [RU] Регистрируемая статическая обёртка.
	====================
	*/
							idInternalCVar( const idCVar *cvar );
	// [EN] ~idInternalCVar: frees the copied allowed-string list (valueStrings).
	// [RU] ~idInternalCVar: освобождает скопированный список допустимых строк (valueStrings).
	virtual					~idInternalCVar( void );

	/*
	====================
	[EN] CopyValueStrings: deep-copies a NULL-terminated array of strings into one memory
	     block (pointer table first, then the string characters). The result is freed with
	     Mem_Free in the destructor. Returns NULL when strings is NULL.
	[RU] CopyValueStrings: глубоко копирует массив строк, завершённый NULL, в один блок
	     памяти (сначала таблица указателей, затем символы строк). Освобождается через
	     Mem_Free в деструкторе. Возвращает NULL, если strings == NULL.
	@param strings [EN] Source NULL-terminated string array. [RU] Исходный массив строк, завершённый NULL.
	@return [EN] Newly allocated copy or NULL. [RU] Новая выделенная копия или NULL.
	====================
	*/
	const char **			CopyValueStrings( const char **strings );
	/*
	====================
	[EN] Update: merges a static declaration into an existing internal cvar with the same
	     name. For static declarations it warns about mismatches (initial value, type flags,
	     range), takes the new description/range/strings/reset value and marks flags modified.
	     Finally it ORs the declaration flags in, refreshes cheat status and warns if two
	     different non-empty initial values were given.
	[RU] Update: вливает статическое объявление в уже существующий внутренний cvar с тем же
	     именем. Для статических объявлений предупреждает о расхождениях (начальное значение,
	     флаги типа, диапазон), забирает новое описание/диапазон/строки/значение сброса и
	     помечает флаги изменёнными. В конце добавляет флаги объявления, обновляет статус
	     чита и предупреждает, если заданы два разных непустых начальных значения.
	@param cvar [EN] Newly registered static wrapper. [RU] Вновь регистрируемая статическая обёртка.
	====================
	*/
	void					Update( const idCVar *cvar );
	/*
	====================
	[EN] UpdateValue: recalculates the cached integerValue/floatValue from the text value
	     according to the type flags (BOOL, INTEGER, FLOAT, otherwise string). Enforces
	     [valueMin, valueMax] when valueMin < valueMax and normalizes the text (for example
	     "yes" becomes "1" for a bool, out-of-range numbers are clamped). For a string cvar
	     with valueStrings the text is replaced by the matching (or first) allowed string.
	[RU] UpdateValue: пересчитывает кэшированные integerValue/floatValue из текстового
	     значения по флагам типа (BOOL, INTEGER, FLOAT, иначе строка). Применяет диапазон
	     [valueMin, valueMax], когда valueMin < valueMax, и нормализует текст (например,
	     "yes" становится "1" для bool, числа вне диапазона обрезаются). Для строкового cvar
	     со valueStrings текст заменяется подходящей (или первой) допустимой строкой.
	====================
	*/
	void					UpdateValue( void );
	/*
	====================
	[EN] UpdateCheat: sets or clears CVAR_CHEAT. A cvar is NOT a cheat only if it has at
	     least one of CVAR_NOCHEAT, CVAR_INIT, CVAR_ROM, CVAR_ARCHIVE, CVAR_USERINFO,
	     CVAR_SERVERINFO or CVAR_NETWORKSYNC; everything else becomes a cheat.
	[RU] UpdateCheat: ставит или снимает CVAR_CHEAT. Cvar НЕ считается читом, только если у
	     него есть хотя бы один из флагов CVAR_NOCHEAT, CVAR_INIT, CVAR_ROM, CVAR_ARCHIVE,
	     CVAR_USERINFO, CVAR_SERVERINFO или CVAR_NETWORKSYNC; все остальные становятся читами.
	====================
	*/
	void					UpdateCheat( void );
	/*
	====================
	[EN] Set: changes the cvar value. Blocks network-synced and cheat cvars on a multiplayer
	     client when the change is not from the server (unless compiled with ID_ALLOW_CHEATS).
	     NULL means "reset to default". Without force, ROM and INIT cvars reject changes.
	     Unchanged text is ignored. On success the text and cached numbers are updated and
	     modified flags are raised.
	[RU] Set: меняет значение cvar. Блокирует сетевые и чит-cvar на мультиплеерном клиенте,
	     если изменение не пришло с сервера (если только не собрано с ID_ALLOW_CHEATS).
	     NULL означает «сбросить к значению по умолчанию». Без force cvar с ROM и INIT
	     отклоняют изменения. Совпадающий текст игнорируется. При успехе обновляются текст,
	     кэш чисел и поднимаются флаги изменений.
	@param newValue [EN] New value text, or NULL to reset. [RU] Новое значение текстом или NULL для сброса.
	@param force [EN] True to bypass ROM and INIT restrictions. [RU] true, чтобы обойти ограничения ROM и INIT.
	@param fromServer [EN] True when the value came from the server over the network. [RU] true, если значение пришло с сервера по сети.
	====================
	*/
	void					Set( const char *newValue, bool force, bool fromServer );
	/*
	====================
	[EN] Reset: restores the value from resetString (the default declared in code or the
	     initial value of a user-created cvar) and recalculates cached numbers.
	[RU] Reset: возвращает значение из resetString (умолчание из кода или начальное значение
	     пользовательского cvar) и пересчитывает кэш чисел.
	====================
	*/
	void					Reset( void );

private:
	// [EN] nameString: owned copy of the cvar name; name points into it. / [RU] nameString: собственная копия имени cvar; name указывает внутрь неё.
	idStr					nameString;				// name
	// [EN] resetString: value restored by Reset() and by "reset" / cvar_restart. / [RU] resetString: значение, возвращаемое Reset() и командами reset / cvar_restart.
	idStr					resetString;			// resetting will change to this value
	// [EN] valueString: current value text; value points into it. / [RU] valueString: текущий текст значения; value указывает внутрь неё.
	idStr					valueString;			// value
	// [EN] descriptionString: owned copy of the help text. / [RU] descriptionString: собственная копия описания.
	idStr					descriptionString;		// description

/*
====================
[EN] InternalSetString: forced set from a string (used by idCVar::SetString).
[RU] InternalSetString: принудительная установка из строки (вызывается из idCVar::SetString).
@param newValue [EN] New value. [RU] Новое значение.
====================
*/
	virtual void			InternalSetString( const char *newValue );
/*
====================
[EN] InternalServerSetString: forced set that is marked as coming from the server (bypasses multiplayer client restrictions).
[RU] InternalServerSetString: принудительная установка с пометкой «с сервера» (обходит ограничения мультиплеерного клиента).
@param newValue [EN] New value. [RU] Новое значение.
====================
*/
	virtual void			InternalServerSetString( const char *newValue );
/*
====================
[EN] InternalSetBool: forced set from a bool (converted to "1"/"0").
[RU] InternalSetBool: принудительная установка из bool (переводится в "1"/"0").
@param newValue [EN] New value. [RU] Новое значение.
====================
*/
	virtual void			InternalSetBool( const bool newValue );
/*
====================
[EN] InternalSetInteger: forced set from an integer.
[RU] InternalSetInteger: принудительная установка из целого.
@param newValue [EN] New value. [RU] Новое значение.
====================
*/
	virtual void			InternalSetInteger( const int newValue );
/*
====================
[EN] InternalSetFloat: forced set from a float.
[RU] InternalSetFloat: принудительная установка из дробного.
@param newValue [EN] New value. [RU] Новое значение.
====================
*/
	virtual void			InternalSetFloat( const float newValue );
};

/*
============
idInternalCVar::idInternalCVar
============
*/
/*
====================
[EN] idInternalCVar (default): does nothing; leaves all fields uninitialized until filled manually.
[RU] idInternalCVar (по умолчанию): ничего не делает; поля не инициализированы, пока их не заполнят вручную.
====================
*/
idInternalCVar::idInternalCVar( void ) {
}

/*
============
idInternalCVar::idInternalCVar
============
*/
/*
====================
[EN] idInternalCVar: builds a user-created cvar from scratch. The name, value and reset
     text are copied into idStr members and the raw pointers point into those copies.
     Flags lose CVAR_STATIC and gain CVAR_MODIFIED; the numeric range is disabled
     (valueMin=1, valueMax=-1), there is no string list and no completion callback.
[RU] idInternalCVar: создаёт пользовательский cvar с нуля. Имя, значение и текст сброса
     копируются в члены idStr, а сырые указатели указывают внутрь этих копий.
     Флаги теряют CVAR_STATIC и получают CVAR_MODIFIED; числовой диапазон выключен
     (valueMin=1, valueMax=-1), списка строк и автодополнения нет.
@param newName [EN] cvar name / [RU] имя cvar
@param newValue [EN] initial value text / [RU] начальное значение текстом
@param newFlags [EN] CVAR_* flags requested by the caller / [RU] запрошенные вызывающим флаги CVAR_*
====================
*/
idInternalCVar::idInternalCVar( const char *newName, const char *newValue, int newFlags ) {
	nameString = newName;
	name = nameString.c_str();
	valueString = newValue;
	value = valueString.c_str();
	resetString = newValue;
	descriptionString = "";
	description = descriptionString.c_str();
	flags = ( newFlags & ~CVAR_STATIC ) | CVAR_MODIFIED;
	valueMin = 1;
	valueMax = -1;
	valueStrings = NULL;
	valueCompletion = 0;
	UpdateValue();
	UpdateCheat();
	internalVar = this;
}

/*
============
idInternalCVar::idInternalCVar
============
*/
/*
====================
[EN] idInternalCVar: builds the shared storage of a static cvar. Copies all strings into
     owned idStr fields, copies flags with CVAR_MODIFIED added, copies the numeric range,
     deep-copies valueStrings and remembers the completion callback.
[RU] idInternalCVar: создаёт общее хранилище статического cvar. Копирует все строки в
     собственные поля idStr, копирует флаги с добавленным CVAR_MODIFIED, копирует диапазон,
     глубоко копирует valueStrings и запоминает callback автодополнения.
@param cvar [EN] Static wrapper declared in code. [RU] Статическая обёртка, объявленная в коде.
====================
*/
idInternalCVar::idInternalCVar( const idCVar *cvar ) {
	nameString = cvar->GetName();
	name = nameString.c_str();
	valueString = cvar->GetString();
	value = valueString.c_str();
	resetString = cvar->GetString();
	descriptionString = cvar->GetDescription();
	description = descriptionString.c_str();
	flags = cvar->GetFlags() | CVAR_MODIFIED;
	valueMin = cvar->GetMinValue();
	valueMax = cvar->GetMaxValue();
	valueStrings = CopyValueStrings( cvar->GetValueStrings() );
	valueCompletion = cvar->GetValueCompletion();
	UpdateValue();
	UpdateCheat();
	internalVar = this;
}

/*
============
idInternalCVar::~idInternalCVar
============
*/
/*
====================
[EN] ~idInternalCVar: releases the deep-copied allowed-string list.
[RU] ~idInternalCVar: освобождает глубоко скопированный список допустимых строк.
====================
*/
idInternalCVar::~idInternalCVar( void ) {
	Mem_Free( valueStrings );
	valueStrings = NULL;
}


/*
============
idInternalCVar::CopyValueStrings
============
*/
/*
====================
[EN] CopyValueStrings: deep-copies a NULL-terminated string array. The allocation holds
     the pointer table (count+1 entries) immediately followed by all characters.
[RU] CopyValueStrings: глубоко копирует массив строк, завершённый NULL. Выделенный блок
     содержит таблицу указателей (count+1 записей), сразу за которой идут все символы.
@param strings [EN] Source array or NULL. [RU] Исходный массив или NULL.
@return [EN] Pointer to the new table, or NULL if strings is NULL. [RU] Указатель на новую таблицу или NULL, если strings == NULL.
====================
*/
const char **idInternalCVar::CopyValueStrings( const char **strings ) {
	int i, totalLength;
	const char **ptr;
	char *str;

	if ( !strings ) {
		return NULL;
	}

	// [EN] First pass: measure how many bytes all strings need (including each terminating NUL).
	// [RU] Первый проход: считаем, сколько байт нужно всем строкам (включая завершающий NUL каждой).
	totalLength = 0;
	for ( i = 0; strings[i] != NULL; i++ ) {
		totalLength += idStr::Length( strings[i] ) + 1;
	}

	ptr = (const char **) Mem_Alloc( ( i + 1 ) * sizeof( char * ) + totalLength );
	str = (char *) (((byte *)ptr) + ( i + 1 ) * sizeof( char * ) );

	// [EN] Second pass: point ptr[i] into the character area and copy the strings one after another.
	// [RU] Второй проход: направляем ptr[i] в область символов и копируем строки подряд.
	for ( i = 0; strings[i] != NULL; i++ ) {
		ptr[i] = str;
		strcpy( str, strings[i] );
		str += idStr::Length( strings[i] ) + 1;
	}
	// [EN] Terminate the pointer table with NULL, as callers expect.
	// [RU] Завершаем таблицу указателей NULL, как ожидают вызывающие.
	ptr[i] = NULL;

	return ptr;
}

/*
============
idInternalCVar::Update
============
*/
/*
====================
[EN] Update: merges another (static) declaration of the same cvar. If both declarations are
     static, warns about different default values, type flags or ranges. Then stores the new
     default value, description, range, allowed strings and completion callback. Adds the
     declaration's flags and re-evaluates cheat status; the current value is kept but
     re-validated against the new range/string list.
[RU] Update: вливает ещё одно (статическое) объявление того же cvar. Если оба объявления
     статические, предупреждает о разных значениях по умолчанию, флагах типа или диапазоне.
     Затем сохраняет новое значение по умолчанию, описание, диапазон, допустимые строки и
     автодополнение. Добавляет флаги объявления и пересчитывает статус чита; текущее значение
     сохраняется, но перепроверяется по новому диапазону/списку строк.
@param cvar [EN] Static wrapper being merged. [RU] Статическая обёртка, которая вливается.
====================
*/
void idInternalCVar::Update( const idCVar *cvar ) {

	// if this is a statically declared variable
	if ( cvar->GetFlags() & CVAR_STATIC ) {

		if ( flags & CVAR_STATIC ) {

			// the code has more than one static declaration of the same variable, make sure they have the same properties
			if ( resetString.Icmp( cvar->GetString() ) != 0 ) {
				common->Warning( "CVar '%s' declared multiple times with different initial value", nameString.c_str() );
			}
			if ( ( flags & (CVAR_BOOL|CVAR_INTEGER|CVAR_FLOAT) ) != ( cvar->GetFlags() & (CVAR_BOOL|CVAR_INTEGER|CVAR_FLOAT) ) ) {
				common->Warning( "CVar '%s' declared multiple times with different type", nameString.c_str() );
			}
			if ( valueMin != cvar->GetMinValue() || valueMax != cvar->GetMaxValue() ) {
				common->Warning( "CVar '%s' declared multiple times with different minimum/maximum", nameString.c_str() );
			}

		}

		// [EN] Note for beginners: the user may already have changed this cvar, so the default
	//      from the new declaration becomes the value that "reset" will restore.
	// [RU] Замечание для новичков: пользователь мог уже менять этот cvar, поэтому значение
	//      по умолчанию из нового объявления становится тем, что вернёт "reset".
	// the code is now specifying a variable that the user already set a value for, take the new value as the reset value
		resetString = cvar->GetString();
		descriptionString = cvar->GetDescription();
		description = descriptionString.c_str();
		valueMin = cvar->GetMinValue();
		valueMax = cvar->GetMaxValue();
		Mem_Free( valueStrings );
		valueStrings = CopyValueStrings( cvar->GetValueStrings() );
		valueCompletion = cvar->GetValueCompletion();
		UpdateValue();
		cvarSystem->SetModifiedFlags( cvar->GetFlags() );
	}

	flags |= cvar->GetFlags();

	UpdateCheat();

	// [EN] Two different non-empty defaults for the same cvar are a bug in the code -> warn.
	// [RU] Два разных непустых значения по умолчанию для одного cvar — ошибка в коде -> предупреждаем.
	// only allow one non-empty reset string without a warning
	if ( resetString.Length() == 0 ) {
		resetString = cvar->GetString();
	} else if ( cvar->GetString()[0] && resetString.Cmp( cvar->GetString() ) != 0 ) {
		common->Warning( "cvar \"%s\" given initial values: \"%s\" and \"%s\"\n", nameString.c_str(), resetString.c_str(), cvar->GetString() );
	}
}

/*
============
idInternalCVar::UpdateValue
============
*/
/*
====================
[EN] UpdateValue: converts the text value into cached numbers according to the type flag.
     BOOL: non-zero integer is true, text is normalized to "0"/"1". INTEGER: parsed, clamped
     to [valueMin, valueMax], text rewritten if it was not a clean integer. FLOAT: parsed,
     clamped, text rewritten if needed. String: with valueStrings the text is coerced to an
     allowed string and integerValue becomes its index; otherwise short strings (<32 chars)
     get a numeric cache and long strings cache as zero.
[RU] UpdateValue: переводит текстовое значение в кэшированные числа по флагу типа.
     BOOL: ненулевое целое = true, текст нормализуется к "0"/"1". INTEGER: разбор, обрезка
     по [valueMin, valueMax], текст перезаписывается, если это было не чистое целое. FLOAT:
     разбор, обрезка, при необходимости перезапись текста. Строка: с valueStrings текст
     приводится к допустимой строке, а integerValue становится её индексом; иначе короткие
     строки (<32 символов) получают числовой кэш, а длинные — ноль.
====================
*/
void idInternalCVar::UpdateValue( void ) {
	// [EN] clamped: becomes true when the number was outside [valueMin, valueMax] and had to be cut.
	// [RU] clamped: становится true, если число вышло за [valueMin, valueMax] и его пришлось обрезать.
	bool clamped = false;

	// [EN] BOOL: any non-zero text is true; only exact "0"/"1" text is kept as is.
	// [RU] BOOL: любой ненулевой текст — true; как есть остаётся только точный текст "0"/"1".
	if ( flags & CVAR_BOOL ) {
		integerValue = ( atoi( value ) != 0 );
		floatValue = integerValue;
		if ( idStr::Icmp( value, "0" ) != 0 && idStr::Icmp( value, "1" ) != 0 ) {
			valueString = idStr( (bool)( integerValue != 0 ) );
			value = valueString.c_str();
		}
	// [EN] INTEGER: truncating conversion, optional range clamp, text normalization.
	// [RU] INTEGER: усекающее преобразование, обрезка по диапазону, нормализация текста.
	} else if ( flags & CVAR_INTEGER ) {
		integerValue = (int)atoi( value );
		if ( valueMin < valueMax ) {
			if ( integerValue < valueMin ) {
				integerValue = (int)valueMin;
				clamped = true;
			} else if ( integerValue > valueMax ) {
				integerValue = (int)valueMax;
				clamped = true;
			}
		}
		if ( clamped || !idStr::IsNumeric( value ) || idStr::FindChar( value, '.' ) ) {
			valueString = idStr( integerValue );
			value = valueString.c_str();
		}
		floatValue = (float)integerValue;
	// [EN] FLOAT: same idea as INTEGER but keeps the fractional part.
	// [RU] FLOAT: то же, что INTEGER, но с дробной частью.
	} else if ( flags & CVAR_FLOAT ) {
		floatValue = (float)atof( value );
		if ( valueMin < valueMax ) {
			if ( floatValue < valueMin ) {
				floatValue = valueMin;
				clamped = true;
			} else if ( floatValue > valueMax ) {
				floatValue = valueMax;
				clamped = true;
			}
		}
		if ( clamped || !idStr::IsNumeric( value ) ) {
			valueString = idStr( floatValue );
			value = valueString.c_str();
		}
		integerValue = (int)floatValue;
	// [EN] STRING (no type flag): either a fixed list of allowed strings or free text.
	// [RU] STRING (без флага типа): либо фиксированный список допустимых строк, либо свободный текст.
	} else {
		if ( valueStrings && valueStrings[0] ) {
			integerValue = 0;
			for ( int i = 0; valueStrings[i]; i++ ) {
				if ( valueString.Icmp( valueStrings[i] ) == 0 ) {
					integerValue = i;
					break;
				}
			}
			// [EN] No match leaves integerValue = 0, so the text falls back to the first allowed string.
			// [RU] Если совпадения нет, integerValue остаётся 0, и текст заменяется первой допустимой строкой.
			valueString = valueStrings[integerValue];
			value = valueString.c_str();
			floatValue = (float)integerValue;
		} else if ( valueString.Length() < 32 ) {
			floatValue = (float)atof( value );
			integerValue = (int)floatValue;
		} else {
			floatValue = 0.0f;
			integerValue = 0;
		}
	}
}

/*
============
idInternalCVar::UpdateCheat
============
*/
/*
====================
[EN] UpdateCheat: recomputes CVAR_CHEAT from the other flags. Only cvars marked NOCHEAT or
     carrying one of the safe flags (INIT, ROM, ARCHIVE, USERINFO, SERVERINFO, NETWORKSYNC)
     are allowed to change in a cheat-protected multiplayer game.
[RU] UpdateCheat: пересчитывает CVAR_CHEAT по остальным флагам. Менять значение в
     мультиплеере с защитой от читов можно только cvar с NOCHEAT или с одним из безопасных
     флагов (INIT, ROM, ARCHIVE, USERINFO, SERVERINFO, NETWORKSYNC).
====================
*/
void idInternalCVar::UpdateCheat( void ) {
	// all variables are considered cheats except for a few types
	if ( flags & ( CVAR_NOCHEAT | CVAR_INIT | CVAR_ROM | CVAR_ARCHIVE | CVAR_USERINFO | CVAR_SERVERINFO | CVAR_NETWORKSYNC ) ) {
		flags &= ~CVAR_CHEAT;
	} else {
		flags |= CVAR_CHEAT;
	}
}

/*
============
idInternalCVar::Set
============
*/
/*
====================
[EN] Set: the single place where an internal cvar value changes. Checks multiplayer
     restrictions first, treats NULL as "reset to default", rejects ROM/INIT values unless
     forced, skips identical values, then updates text, cached numbers and modified flags.
[RU] Set: единственное место, где меняется значение внутреннего cvar. Сначала проверяет
     ограничения мультиплеера, NULL трактует как «сброс к умолчанию», отклоняет запись в
     ROM/INIT без force, пропускает совпадающие значения, затем обновляет текст, кэш чисел
     и флаги изменений.
@param newValue [EN] New value text or NULL for the reset value. [RU] Новый текст значения или NULL для значения сброса.
@param force [EN] Bypass ROM/INIT protection. [RU] Обойти защиту ROM/INIT.
@param fromServer [EN] Value arrived from the server (skips client-side multiplayer checks). [RU] Значение пришло с сервера (пропускает клиентские проверки мультиплеера).
====================
*/
void idInternalCVar::Set( const char *newValue, bool force, bool fromServer ) {
	// [EN] Multiplayer client protection: synced cvars and cheat cvars cannot be changed locally.
	//      ID_ALLOW_CHEATS is an optional build override; in the original build it is not enabled.
	// [RU] Защита мультиплеерного клиента: синхронизируемые и чит-cvar нельзя менять локально.
	//      ID_ALLOW_CHEATS — необязательное переопределение при сборке; в оригинале не включено.
	if ( session && session->IsMultiplayer() && !fromServer ) {
#ifndef ID_TYPEINFO
		if ( ( flags & CVAR_NETWORKSYNC ) && idAsyncNetwork::client.IsActive() ) {
			common->Printf( "%s is a synced over the network and cannot be changed on a multiplayer client.\n", nameString.c_str() );
#if ID_ALLOW_CHEATS
			common->Printf( "ID_ALLOW_CHEATS override!\n" );
#else				
			return;
#endif
		}
#endif
		if ( ( flags & CVAR_CHEAT ) && !cvarSystem->GetCVarBool( "net_allowCheats" ) ) {
			common->Printf( "%s cannot be changed in multiplayer.\n", nameString.c_str() );
#if ID_ALLOW_CHEATS
			common->Printf( "ID_ALLOW_CHEATS override!\n" );
#else				
			return;
#endif
		}	
	}

	// [EN] NULL means "go back to the default/reset value".
	// [RU] NULL означает «вернуться к значению по умолчанию/сброса».
	if ( !newValue ) {
		newValue = resetString.c_str();
	}

	if ( !force ) {
		if ( flags & CVAR_ROM ) {
			common->Printf( "%s is read only.\n", nameString.c_str() );
			return;
		}

		if ( flags & CVAR_INIT ) {
			common->Printf( "%s is write protected.\n", nameString.c_str() );
			return;
		}
	}

	// [EN] Text is compared case-insensitively: same text = no work and no modified flag.
	// [RU] Текст сравнивается без учёта регистра: тот же текст = ничего не делаем и флаг изменений не ставим.
	if ( valueString.Icmp( newValue ) == 0 ) {
		return;
	}

	valueString = newValue;
	value = valueString.c_str();
	UpdateValue();

	SetModified();
	cvarSystem->SetModifiedFlags( flags );
}

/*
============
idInternalCVar::Reset
============
*/
/*
====================
[EN] Reset: copies resetString back into valueString and refreshes cached numbers.
[RU] Reset: копирует resetString обратно в valueString и обновляет кэш чисел.
====================
*/
void idInternalCVar::Reset( void ) {
	valueString = resetString;
	value = valueString.c_str();
	UpdateValue();
}

/*
============
idInternalCVar::InternalSetString
============
*/
/*
====================
[EN] InternalSetString: forced (force=true) local change from a string. Called through the
     virtual hook idCVar::SetString.
[RU] InternalSetString: принудительное (force=true) локальное изменение из строки. Вызывается
     через виртуальный хук idCVar::SetString.
@param newValue [EN] New value text. [RU] Новый текст значения.
====================
*/
void idInternalCVar::InternalSetString( const char *newValue ) {
	Set( newValue, true, false );
}

/*
===============
idInternalCVar::InternalServerSetString
===============
*/
/*
====================
[EN] InternalServerSetString: forced change that is flagged as coming from the server, so
     the multiplayer client restrictions in Set() are skipped.
[RU] InternalServerSetString: принудительное изменение с пометкой «с сервера», поэтому
     ограничения мультиплеерного клиента в Set() пропускаются.
@param newValue [EN] New value text received from the server. [RU] Новый текст значения, полученный с сервера.
====================
*/
void idInternalCVar::InternalServerSetString( const char *newValue ) {
	Set( newValue, true, true );
}

/*
============
idInternalCVar::InternalSetBool
============
*/
/*
====================
[EN] InternalSetBool: converts the bool to "1"/"0" text and stores it forcibly.
[RU] InternalSetBool: переводит bool в текст "1"/"0" и сохраняет принудительно.
@param newValue [EN] New boolean value. [RU] Новое логическое значение.
====================
*/
void idInternalCVar::InternalSetBool( const bool newValue ) {
	Set( idStr( newValue ), true, false );
}

/*
============
idInternalCVar::InternalSetInteger
============
*/
/*
====================
[EN] InternalSetInteger: converts the integer to text and stores it forcibly.
[RU] InternalSetInteger: переводит целое в текст и сохраняет принудительно.
@param newValue [EN] New integer value. [RU] Новое целое значение.
====================
*/
void idInternalCVar::InternalSetInteger( const int newValue ) {
	Set( idStr( newValue ), true, false );
}

/*
============
idInternalCVar::InternalSetFloat
============
*/
/*
====================
[EN] InternalSetFloat: converts the float to text and stores it forcibly.
[RU] InternalSetFloat: переводит дробное в текст и сохраняет принудительно.
@param newValue [EN] New float value. [RU] Новое дробное значение.
====================
*/
void idInternalCVar::InternalSetFloat( const float newValue ) {
	Set( idStr( newValue ), true, false );
}


/*
===============================================================================

	idCVarSystemLocal

===============================================================================
*/

/*
====================
[EN] idCVarSystemLocal: the real cvar registry. It keeps a list of idInternalCVar
     objects (one per unique name) plus a hash index for fast name lookup, tracks
     the "modified flags" mask and implements the console commands set/toggle/
     reset/listCvars/cvar_restart.
[RU] idCVarSystemLocal: настоящий реестр cvar. Хранит список объектов
     idInternalCVar (по одному на уникальное имя) и хеш-индекс для быстрого поиска
     по имени, ведёт маску «изменённых флагов» и реализует консольные команды
     set/toggle/reset/listCvars/cvar_restart.
====================
*/
class idCVarSystemLocal : public idCVarSystem {
public:
	// [EN] idCVarSystemLocal: constructor; marks the registry as not initialized and clears modified flags.
	// [RU] idCVarSystemLocal: конструктор; помечает реестр как неинициализированный и сбрасывает флаги изменений.
							idCVarSystemLocal( void );

	virtual					~idCVarSystemLocal( void ) {}

	/*
	====================
	[EN] Init: clears the modified mask and registers the built-in cvar console commands:
	     toggle, set, sets (server info + archive), setu (user info + archive),
	     sett (tool), seta (archive), reset, listCvars and cvar_restart.
	[RU] Init: сбрасывает маску изменений и регистрирует встроенные консольные команды:
	     toggle, set, sets (server info + archive), setu (user info + archive),
	     sett (tool), seta (archive), reset, listCvars и cvar_restart.
	====================
	*/
	virtual void			Init( void );
	/*
	====================
	[EN] Shutdown: deletes every internal cvar and clears the lookup structures.
	[RU] Shutdown: удаляет все внутренние cvar и очищает структуры поиска.
	====================
	*/
	virtual void			Shutdown( void );
	// [EN] IsInitialized: returns the initialized flag.
	// [RU] IsInitialized: возвращает флаг инициализации.
	virtual bool			IsInitialized( void ) const;

	/*
	====================
	[EN] Register: registers a static idCVar. Creates a new internal cvar or merges into an
	     existing one with the same name, then redirects the wrapper to the shared object.
	[RU] Register: регистрирует статический idCVar. Создаёт новый внутренний cvar или вливает
	     в существующий с тем же именем, затем перенаправляет обёртку на общий объект.
	====================
	*/
	virtual void			Register( idCVar *cvar );

	// [EN] Find: looks up a cvar by name and returns it as idCVar, or NULL.
	// [RU] Find: ищет cvar по имени и возвращает его как idCVar или NULL.
	virtual idCVar *		Find( const char *name );

/*
====================
[EN] SetCVarString: sets (or creates) a cvar from text via SetInternal().
[RU] SetCVarString: задаёт (или создаёт) cvar из текста через SetInternal().
@param name [EN] Cvar name. [RU] Имя cvar.
@param value [EN] New value. [RU] Новое значение.
@param flags [EN] Extra CVAR_* flags used when the cvar is created. [RU] Дополнительные флаги CVAR_* при создании cvar.
====================
*/
	virtual void			SetCVarString( const char *name, const char *value, int flags = 0 );
/*
====================
[EN] SetCVarBool: sets (or creates) a cvar from a bool, converted to "1"/"0" text.
[RU] SetCVarBool: задаёт (или создаёт) cvar из bool, переведённого в текст "1"/"0".
@param name [EN] Cvar name. [RU] Имя cvar.
@param value [EN] New value. [RU] Новое значение.
@param flags [EN] Extra CVAR_* flags used when the cvar is created. [RU] Дополнительные флаги CVAR_* при создании cvar.
====================
*/
	virtual void			SetCVarBool( const char *name, const bool value, int flags = 0 );
/*
====================
[EN] SetCVarInteger: sets (or creates) a cvar from an integer, converted to text.
[RU] SetCVarInteger: задаёт (или создаёт) cvar из целого, переведённого в текст.
@param name [EN] Cvar name. [RU] Имя cvar.
@param value [EN] New value. [RU] Новое значение.
@param flags [EN] Extra CVAR_* flags used when the cvar is created. [RU] Дополнительные флаги CVAR_* при создании cvar.
====================
*/
	virtual void			SetCVarInteger( const char *name, const int value, int flags = 0 );
/*
====================
[EN] SetCVarFloat: sets (or creates) a cvar from a float, converted to text.
[RU] SetCVarFloat: задаёт (или создаёт) cvar из дробного, переведённого в текст.
@param name [EN] Cvar name. [RU] Имя cvar.
@param value [EN] New value. [RU] Новое значение.
@param flags [EN] Extra CVAR_* flags used when the cvar is created. [RU] Дополнительные флаги CVAR_* при создании cvar.
====================
*/
	virtual void			SetCVarFloat( const char *name, const float value, int flags = 0 );

/*
====================
[EN] GetCVarString: returns the text value, or "" if the cvar does not exist.
[RU] GetCVarString: возвращает значение текстом или "", если cvar не найден.
@param name [EN] Cvar name. [RU] Имя cvar.
====================
*/
	virtual const char *	GetCVarString( const char *name ) const;
/*
====================
[EN] GetCVarBool: returns the boolean value, or false if the cvar does not exist.
[RU] GetCVarBool: возвращает логическое значение или false, если cvar не найден.
@param name [EN] Cvar name. [RU] Имя cvar.
====================
*/
	virtual bool			GetCVarBool( const char *name ) const;
/*
====================
[EN] GetCVarInteger: returns the integer value, or 0 if the cvar does not exist.
[RU] GetCVarInteger: возвращает целое значение или 0, если cvar не найден.
@param name [EN] Cvar name. [RU] Имя cvar.
====================
*/
	virtual int				GetCVarInteger( const char *name ) const;
/*
====================
[EN] GetCVarFloat: returns the float value, or 0.0f if the cvar does not exist.
[RU] GetCVarFloat: возвращает дробное значение или 0.0f, если cvar не найден.
@param name [EN] Cvar name. [RU] Имя cvar.
====================
*/
	virtual float			GetCVarFloat( const char *name ) const;

	/*
	====================
	[EN] Command: handles a console line whose first token is a cvar name. One argument
	     prints the value, default and description; more arguments set the value.
	[RU] Command: обрабатывает строку консоли, первый токен которой — имя cvar. Один аргумент
	     печатает значение, умолчание и описание; несколько аргументов задают значение.
	@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
	@return [EN] True if the first token matched a cvar, false otherwise. [RU] true, если первый токен совпал с cvar, иначе false.
	====================
	*/
	virtual bool			Command( const idCmdArgs &args );

	/*
	====================
	[EN] CommandCompletion: reports every cvar name to callback (for Tab completion).
	[RU] CommandCompletion: передаёт callback каждое имя cvar (для автодополнения по Tab).
	====================
	*/
	virtual void			CommandCompletion( void(*callback)( const char *s ) );
	/*
	====================
	[EN] ArgCompletion: finds a cvar whose name equals the first token and calls its
	     valueCompletion callback to complete the argument.
	[RU] ArgCompletion: находит cvar, имя которого совпадает с первым токеном, и вызывает его
	     valueCompletion для дополнения аргумента.
	====================
	*/
	virtual void			ArgCompletion( const char *cmdString, void(*callback)( const char *s ) );

	// [EN] SetModifiedFlags: adds flags to the global modified mask (bitwise OR).
	// [RU] SetModifiedFlags: добавляет флаги в глобальную маску изменений (побитовое ИЛИ).
	virtual void			SetModifiedFlags( int flags );
	// [EN] GetModifiedFlags: returns the current modified mask.
	// [RU] GetModifiedFlags: возвращает текущую маску изменений.
	virtual int				GetModifiedFlags( void ) const;
	// [EN] ClearModifiedFlags: removes flags from the modified mask.
	// [RU] ClearModifiedFlags: убирает флаги из маски изменений.
	virtual void			ClearModifiedFlags( int flags );

	// [EN] ResetFlaggedVariables: resets all cvars carrying any of the flags to their default.
	// [RU] ResetFlaggedVariables: сбрасывает все cvar с любым из флагов к значению по умолчанию.
	virtual void			ResetFlaggedVariables( int flags );
	// [EN] RemoveFlaggedAutoCompletion: clears valueCompletion on all flagged cvars.
	// [RU] RemoveFlaggedAutoCompletion: очищает valueCompletion у всех cvar с указанными флагами.
	virtual void			RemoveFlaggedAutoCompletion( int flags );
	// [EN] WriteFlaggedVariables: writes "setCmd name \"value\"" lines for all flagged cvars into f.
	// [RU] WriteFlaggedVariables: пишет строки "setCmd имя \"значение\"" для всех cvar с флагами в f.
	virtual void			WriteFlaggedVariables( int flags, const char *setCmd, idFile *f ) const;

	// [EN] MoveCVarsToDict: fills the static moveCVarsToDict with flagged cvars and returns it.
	// [RU] MoveCVarsToDict: заполняет статический moveCVarsToDict cvar с указанными флагами и возвращает его.
	virtual const idDict *	MoveCVarsToDict( int flags ) const;
	// [EN] SetCVarsFromDict: applies dictionary values to existing cvars as server-sent values.
	// [RU] SetCVarsFromDict: применяет значения словаря к существующим cvar как пришедшие с сервера.
	virtual void			SetCVarsFromDict( const idDict &dict );

	/*
	====================
	[EN] RegisterInternal: declared helper for registering a cvar; in this file it has no
	     separate definition (Register() does the work).
	[RU] RegisterInternal: объявленный помощник регистрации cvar; в этом файле отдельного
	     определения нет (всю работу делает Register()).
	====================
	*/
	void					RegisterInternal( idCVar *cvar );
	/*
	====================
	[EN] FindInternal: hash lookup of an internal cvar by name (case-insensitive).
	[RU] FindInternal: поиск внутреннего cvar по имени через хеш-индекс (без учёта регистра).
	@param name [EN] Cvar name. [RU] Имя cvar.
	@return [EN] Pointer to the internal cvar or NULL. [RU] Указатель на внутренний cvar или NULL.
	====================
	*/
	idInternalCVar *		FindInternal( const char *name ) const;
	/*
	====================
	[EN] SetInternal: finds a cvar by name and sets its value, or creates a new user cvar
	     with the given value and flags. For an existing cvar the extra flags are ORed in
	     (without CVAR_STATIC) and the cheat status is refreshed.
	[RU] SetInternal: находит cvar по имени и задаёт значение либо создаёт новый пользовательский
	     cvar со значением и флагами. У существующего cvar флаги добавляются (без CVAR_STATIC),
	     после чего пересчитывается статус чита.
	@param name [EN] Cvar name. [RU] Имя cvar.
	@param value [EN] New value text. [RU] Новое значение текстом.
	@param flags [EN] Extra flags for a new cvar / flags ORed into an existing one. [RU] Доп. флаги для нового cvar / добавляемые существующему.
	====================
	*/
	void					SetInternal( const char *name, const char *value, int flags );

private:
	// [EN] initialized: true after Init() and until Shutdown(). / [RU] initialized: true после Init() и до Shutdown().
	bool					initialized;
	// [EN] cvars: list of all internal cvars; the index in this list is the value stored in cvarHash.
	// [RU] cvars: список всех внутренних cvar; индекс в этом списке хранится в cvarHash.
	idList<idInternalCVar*>	cvars;
	// [EN] cvarHash: hash index that maps a name hash to indices in cvars for O(1)-style lookup.
	// [RU] cvarHash: хеш-индекс, сопоставляющий хеш имени с индексами в cvars для быстрого поиска.
	idHashIndex				cvarHash;
	// [EN] modifiedFlags: OR-ed flags of cvars changed since the last ClearModifiedFlags().
	// [RU] modifiedFlags: объединённые флаги cvar, изменённых с последнего ClearModifiedFlags().
	int						modifiedFlags;
							// use a static dictionary to MoveCVarsToDict can be used from game
	// [EN] moveCVarsToDict: shared result buffer for MoveCVarsToDict(); static so the game DLL can call it too.
	// [RU] moveCVarsToDict: общий буфер результата MoveCVarsToDict(); статический, чтобы его могла вызывать и игровая DLL.
	static idDict			moveCVarsToDict;


private:
	// [EN] Toggle_f: console command "toggle" - switches a cvar between values.
	// [RU] Toggle_f: консольная команда "toggle" — переключает cvar между значениями.
	static void				Toggle_f( const idCmdArgs &args );
	// [EN] Set_f: console command "set" - sets a cvar value.
	// [RU] Set_f: консольная команда "set" — задаёт значение cvar.
	static void				Set_f( const idCmdArgs &args );
	// [EN] SetS_f: command "sets" - set + mark the cvar as server info and archive.
	// [RU] SetS_f: команда "sets" — set + пометить cvar как server info и archive.
	static void				SetS_f( const idCmdArgs &args );
	// [EN] SetU_f: command "setu" - set + mark the cvar as user info and archive.
	// [RU] SetU_f: команда "setu" — set + пометить cvar как user info и archive.
	static void				SetU_f( const idCmdArgs &args );
	// [EN] SetT_f: command "sett" - set + mark the cvar as a tool variable.
	// [RU] SetT_f: команда "sett" — set + пометить cvar как инструментальную переменную.
	static void				SetT_f( const idCmdArgs &args );
	// [EN] SetA_f: command "seta" - sets a value; archiving is commented out in this source.
	// [RU] SetA_f: команда "seta" — задаёт значение; архивирование в этих исходниках закомментировано.
	static void				SetA_f( const idCmdArgs &args );
	// [EN] Reset_f: console command "reset" - restores a cvar's default value.
	// [RU] Reset_f: консольная команда "reset" — возвращает значение cvar по умолчанию.
	static void				Reset_f( const idCmdArgs &args );
	// [EN] ListByFlags: prints cvars selected by flags in value/description/type/flags mode.
	// [RU] ListByFlags: печатает cvar, отобранные по флагам, в режиме значение/описание/тип/флаги.
	static void				ListByFlags( const idCmdArgs &args, cvarFlags_t flags );
	// [EN] List_f: console command "listCvars" - lists all cvars (flags = CVAR_ALL).
	// [RU] List_f: консольная команда "listCvars" — перечисляет все cvar (flags = CVAR_ALL).
	static void				List_f( const idCmdArgs &args );
	// [EN] Restart_f: console command "cvar_restart" - drops user cvars and resets the rest.
	// [RU] Restart_f: консольная команда "cvar_restart" — удаляет пользовательские cvar и сбрасывает остальные.
	static void				Restart_f( const idCmdArgs &args );
};

idCVarSystemLocal			localCVarSystem;
idCVarSystem *				cvarSystem = &localCVarSystem;
// [EN] localCVarSystem: the single real registry object. cvarSystem is the global pointer
//      everyone else uses (declared in CVarSystem.h) and points at localCVarSystem.
// [RU] localCVarSystem: единственный настоящий объект реестра. cvarSystem — глобальный
//      указатель, которым пользуется весь остальной код (объявлен в CVarSystem.h).

// [EN] Definition of the static dictionary reused by MoveCVarsToDict().
// [RU] Определение статического словаря, который переиспользует MoveCVarsToDict().
idDict						idCVarSystemLocal::moveCVarsToDict;

// [EN] Layout constants for "listCvars" output:
//      NUM_COLUMNS           - total width of a listing line (77 characters),
//      NUM_NAME_CHARS        - width of the cvar name column (33), also the indent size
//                              for wrapped description lines,
//      NUM_DESCRIPTION_CHARS - width left for the description (77 - 33 = 44),
//      FORMAT_STRING         - printf format for the left-aligned name column ("%-32s ").
// [RU] Константы разметки вывода "listCvars":
//      NUM_COLUMNS           - полная ширина строки списка (77 символов),
//      NUM_NAME_CHARS        - ширина колонки имени cvar (33), она же размер отступа
//                              для перенесённых строк описания,
//      NUM_DESCRIPTION_CHARS - сколько символов остаётся описанию (77 - 33 = 44),
//      FORMAT_STRING         - формат printf для колонки имени по левому краю ("%-32s ").
#define NUM_COLUMNS				77		// 78 - 1
#define NUM_NAME_CHARS			33
#define NUM_DESCRIPTION_CHARS	( NUM_COLUMNS - NUM_NAME_CHARS )
#define FORMAT_STRING			"%-32s "

/*
====================
[EN] CreateColumn: wraps text into lines no longer than columnWidth. When a line is full,
     the break is moved backwards to the nearest space/comma/slash so words are not split,
     then the indent string is inserted between lines. The result is stored in `string`
     (which is cleared first) and its C string is returned.
[RU] CreateColumn: переносит текст на строки длиной не больше columnWidth. Когда строка
     заполнена, точка переноса сдвигается назад к ближайшему пробелу/запятой/слэшу, чтобы не
     разрывать слова, затем между строками вставляется отступ indent. Результат складывается
     в `string` (предварительно очищается) и возвращается как C-строка.
@param text [EN] Text to wrap (description). [RU] Текст для переноса (описание).
@param columnWidth [EN] Maximum line width in characters. [RU] Максимальная ширина строки в символах.
@param indent [EN] String inserted after every line break (here: spaces + newline). [RU] Строка, вставляемая после каждого переноса (здесь: пробелы + перевод строки).
@param string [EN] Reusable buffer receiving the wrapped text. [RU] Переиспользуемый буфер для результата.
@return [EN] Pointer to string's buffer. [RU] Указатель на буфер string.
====================
*/
const char *CreateColumn( const char *text, int columnWidth, const char *indent, idStr &string ) {
	int i, lastLine;

	string.Clear();
	// [EN] lastLine: start index of the current output line; i: scan position.
	// [RU] lastLine: индекс начала текущей выходной строки; i: позиция сканирования.
	// [EN] If the line is full or text has a newline, move i back to a word boundary and emit the line.
	// [RU] Если строка заполнена или встретился перевод строки, отодвигаем i к границе слова и выводим строку.
	for ( lastLine = i = 0; text[i] != '\0'; i++ ) {
		if ( i - lastLine >= columnWidth || text[i] == '\n' ) {
			while( i > 0 && text[i] > ' ' && text[i] != '/' && text[i] != ',' && text[i] != '\\' ) {
				i--;
			}
			while( lastLine < i ) {
				string.Append( text[lastLine++] );
			}
			string.Append( indent );
			lastLine++;
		}
	}
	// [EN] Copy the remaining tail after the last line break.
	// [RU] Копируем оставшийся хвост после последнего переноса.
	while( lastLine < i ) {
		string.Append( text[lastLine++] );
	}
	return string.c_str();
}

/*
============
idCVarSystemLocal::FindInternal
============
*/
/*
====================
[EN] FindInternal: looks up an internal cvar by name. It computes the hash of the name with
     IdHashIndex::GenerateKey and walks only the entries stored under that hash; names are
     compared case-insensitively with idStr::Icmp.
[RU] FindInternal: ищет внутренний cvar по имени. Вычисляет хеш имени через
     IdHashIndex::GenerateKey и проходит только записи под этим хешем; имена сравниваются
     без учёта регистра через idStr::Icmp.
@param name [EN] Cvar name to find. [RU] Имя cvar для поиска.
@return [EN] Pointer to the internal cvar or NULL if not found. [RU] Указатель на внутренний cvar или NULL, если не найден.
====================
*/
idInternalCVar *idCVarSystemLocal::FindInternal( const char *name ) const {
	// [EN] GenerateKey(name, false): false = case-insensitive hash. First(hash)/Next(i) iterate indices in cvars.
	// [RU] GenerateKey(name, false): false = хеш без учёта регистра. First(hash)/Next(i) перебирают индексы в cvars.
	int hash = cvarHash.GenerateKey( name, false );
	for ( int i = cvarHash.First( hash ); i != -1; i = cvarHash.Next( i ) ) {
		if ( cvars[i]->nameString.Icmp( name ) == 0 ) {
			return cvars[i];
		}
	}
	return NULL;
}

/*
============
idCVarSystemLocal::SetInternal
============
*/
/*
====================
[EN] SetInternal: sets a cvar by name. If the name exists, its value is changed through
     InternalSetString (forced) and the extra flags are added, then cheat status is updated.
     If the name is unknown, a new user idInternalCVar is created, appended to cvars and
     registered in the hash index.
[RU] SetInternal: задаёт cvar по имени. Если имя есть, значение меняется через
     InternalSetString (принудительно), дополнительные флаги добавляются, затем обновляется
     статус чита. Если имя неизвестно, создаётся новый пользовательский idInternalCVar,
     он добавляется в cvars и регистрируется в хеш-индексе.
@param name [EN] Cvar name. [RU] Имя cvar.
@param value [EN] New value text. [RU] Новое значение текстом.
@param flags [EN] Extra CVAR_* flags. [RU] Дополнительные флаги CVAR_*.
====================
*/
void idCVarSystemLocal::SetInternal( const char *name, const char *value, int flags ) {
	int hash;
	idInternalCVar *internal;

	internal = FindInternal( name );

	// [EN] Existing cvar: set value, merge flags (CVAR_STATIC is never added this way), recompute cheat status.
	// [RU] Существующий cvar: задаём значение, добавляем флаги (CVAR_STATIC так не добавляется), пересчитываем статус чита.
	if ( internal ) {
		internal->InternalSetString( value );
		internal->flags |= flags & ~CVAR_STATIC;
		internal->UpdateCheat();
	// [EN] Unknown name: create a user cvar; cvars.Append returns its index, which is stored in the hash.
	// [RU] Неизвестное имя: создаём пользовательский cvar; cvars.Append возвращает индекс, который и кладём в хеш.
	} else {
		internal = new idInternalCVar( name, value, flags );
		hash = cvarHash.GenerateKey( internal->nameString.c_str(), false );
		cvarHash.Add( hash, cvars.Append( internal ) );
	}
}

/*
============
idCVarSystemLocal::idCVarSystemLocal
============
*/
/*
====================
[EN] idCVarSystemLocal: constructor. Marks the registry uninitialized and clears the modified mask.
[RU] idCVarSystemLocal: конструктор. Помечает реестр неинициализированным и обнуляет маску изменений.
====================
*/
idCVarSystemLocal::idCVarSystemLocal( void ) {
	initialized = false;
	modifiedFlags = 0;
}

/*
============
idCVarSystemLocal::Init
============
*/
/*
====================
[EN] Init: registers the console commands that manage cvars:
       toggle      - switch between 0/1, 0/value or a list of strings,
       set/sets/setu/sett/seta - set a value (with different info/archive flags),
       reset       - restore the default value,
       listCvars   - print cvars (see ListByFlags),
       cvar_restart- remove user cvars and reset the static ones.
[RU] Init: регистрирует консольные команды управления cvar:
       toggle      - переключение 0/1, 0/значение или по списку строк,
       set/sets/setu/sett/seta - задать значение (с разными флагами info/archive),
       reset       - вернуть значение по умолчанию,
       listCvars   - печать cvar (см. ListByFlags),
       cvar_restart- удалить пользовательские cvar и сбросить статические.
====================
*/
void idCVarSystemLocal::Init( void ) {

	modifiedFlags = 0;

	cmdSystem->AddCommand( "toggle", Toggle_f, CMD_FL_SYSTEM, "toggles a cvar" );
	cmdSystem->AddCommand( "set", Set_f, CMD_FL_SYSTEM, "sets a cvar" );
	cmdSystem->AddCommand( "sets", SetS_f, CMD_FL_SYSTEM, "sets a cvar and flags it as server info" );
	cmdSystem->AddCommand( "setu", SetU_f, CMD_FL_SYSTEM, "sets a cvar and flags it as user info" );
	cmdSystem->AddCommand( "sett", SetT_f, CMD_FL_SYSTEM, "sets a cvar and flags it as tool" );
	cmdSystem->AddCommand( "seta", SetA_f, CMD_FL_SYSTEM, "sets a cvar and flags it as archive" );
	cmdSystem->AddCommand( "reset", Reset_f, CMD_FL_SYSTEM, "resets a cvar" );
	cmdSystem->AddCommand( "listCvars", List_f, CMD_FL_SYSTEM, "lists cvars" );
	cmdSystem->AddCommand( "cvar_restart", Restart_f, CMD_FL_SYSTEM, "restart the cvar system" );

	initialized = true;
}

/*
============
idCVarSystemLocal::Shutdown
============
*/
/*
====================
[EN] Shutdown: deletes all internal cvar objects (DeleteContents(true) also deletes the
     pointed-to objects), frees the hash index, clears the shared dictionary buffer and
     marks the registry as uninitialized.
[RU] Shutdown: удаляет все внутренние cvar (DeleteContents(true) удаляет и объекты по
     указателям), освобождает хеш-индекс, очищает общий буфер словаря и помечает реестр
     как неинициализированный.
====================
*/
void idCVarSystemLocal::Shutdown( void ) {
	cvars.DeleteContents( true );
	cvarHash.Free();
	moveCVarsToDict.Clear();
	initialized = false;
}

/*
============
idCVarSystemLocal::IsInitialized
============
*/
/*
====================
[EN] IsInitialized: reports whether Init() has run without a following Shutdown().
[RU] IsInitialized: сообщает, выполнялся ли Init() без последующего Shutdown().
@return [EN] Value of the initialized flag. [RU] Значение флага initialized.
====================
*/
bool idCVarSystemLocal::IsInitialized( void ) const {
	return initialized;
}

/*
============
idCVarSystemLocal::Register
============
*/
/*
====================
[EN] Register: attaches a static idCVar wrapper to the registry. First the wrapper is
     pointed at itself (as in the original code), then the registry looks for an internal
     cvar with the same name. Found: Update() merges the declaration. Not found: a new
     idInternalCVar is created and indexed. Finally the wrapper's internalVar is pointed at
     the shared internal cvar, so all wrappers with the same name see the same value.
[RU] Register: подключает статическую обёртку idCVar к реестру. Сначала обёртка
     направляется на саму себя (так в оригинале), затем реестр ищет внутренний cvar с тем же
     именем. Найден: Update() вливает объявление. Не найден: создаётся новый idInternalCVar
     и добавляется в индекс. В конце internalVar обёртки направляется на общий внутренний
     cvar, поэтому все обёртки с одним именем видят одно значение.
@param cvar [EN] Static cvar wrapper being registered. [RU] Регистрируемая статическая обёртка.
====================
*/
void idCVarSystemLocal::Register( idCVar *cvar ) {
	int hash;
	idInternalCVar *internal;

	// [EN] Original quirk: temporarily point the wrapper to itself before the shared object is known.
	// [RU] Особенность оригинала: временно направляем обёртку на себя, пока общий объект не найден.
	cvar->SetInternalVar( cvar );

	internal = FindInternal( cvar->GetName() );

	if ( internal ) {
		internal->Update( cvar );
	} else {
		internal = new idInternalCVar( cvar );
		hash = cvarHash.GenerateKey( internal->nameString.c_str(), false );
		cvarHash.Add( hash, cvars.Append( internal ) );
	}

	cvar->SetInternalVar( internal );
}

/*
============
idCVarSystemLocal::Find
============
*/
/*
====================
[EN] Find: public lookup returning the internal cvar as idCVar.
[RU] Find: публичный поиск, возвращает внутренний cvar как idCVar.
@param name [EN] Cvar name. [RU] Имя cvar.
@return [EN] Cvar pointer or NULL. [RU] Указатель на cvar или NULL.
====================
*/
idCVar *idCVarSystemLocal::Find( const char *name ) {
	return FindInternal( name );
}

/*
============
idCVarSystemLocal::SetCVarString
============
*/
/*
====================
[EN] SetCVarString: sets a cvar from text. Unknown names become new user cvars.
[RU] SetCVarString: задаёт cvar из текста. Неизвестные имена становятся новыми пользовательскими cvar.
@param name [EN] Cvar name. [RU] Имя cvar.
@param value [EN] New value text. [RU] Новое значение текстом.
@param flags [EN] Extra CVAR_* flags if the cvar is created. [RU] Дополнительные флаги CVAR_*, если cvar создаётся.
====================
*/
void idCVarSystemLocal::SetCVarString( const char *name, const char *value, int flags ) {
	SetInternal( name, value, flags );
}

/*
============
idCVarSystemLocal::SetCVarBool
============
*/
/*
====================
[EN] SetCVarBool: converts the bool to "1"/"0" text and delegates to SetInternal().
[RU] SetCVarBool: переводит bool в текст "1"/"0" и передаёт в SetInternal().
@param name [EN] Cvar name. [RU] Имя cvar.
@param value [EN] New boolean value. [RU] Новое логическое значение.
@param flags [EN] Extra CVAR_* flags if the cvar is created. [RU] Дополнительные флаги CVAR_*, если cvar создаётся.
====================
*/
void idCVarSystemLocal::SetCVarBool( const char *name, const bool value, int flags ) {
	SetInternal( name, idStr( value ), flags );
}

/*
============
idCVarSystemLocal::SetCVarInteger
============
*/
/*
====================
[EN] SetCVarInteger: converts the int to text and delegates to SetInternal().
[RU] SetCVarInteger: переводит целое в текст и передаёт в SetInternal().
@param name [EN] Cvar name. [RU] Имя cvar.
@param value [EN] New integer value. [RU] Новое целое значение.
@param flags [EN] Extra CVAR_* flags if the cvar is created. [RU] Дополнительные флаги CVAR_*, если cvar создаётся.
====================
*/
void idCVarSystemLocal::SetCVarInteger( const char *name, const int value, int flags ) {
	SetInternal( name, idStr( value ), flags );
}

/*
============
idCVarSystemLocal::SetCVarFloat
============
*/
/*
====================
[EN] SetCVarFloat: converts the float to text and delegates to SetInternal().
[RU] SetCVarFloat: переводит дробное в текст и передаёт в SetInternal().
@param name [EN] Cvar name. [RU] Имя cvar.
@param value [EN] New float value. [RU] Новое дробное значение.
@param flags [EN] Extra CVAR_* flags if the cvar is created. [RU] Дополнительные флаги CVAR_*, если cvar создаётся.
====================
*/
void idCVarSystemLocal::SetCVarFloat( const char *name, const float value, int flags ) {
	SetInternal( name, idStr( value ), flags );
}

/*
============
idCVarSystemLocal::GetCVarString
============
*/
/*
====================
[EN] GetCVarString: returns the text of a cvar.
[RU] GetCVarString: возвращает текст значения cvar.
@param name [EN] Cvar name. [RU] Имя cvar.
@return [EN] Value text, or "" if the cvar does not exist. [RU] Текст значения или "", если cvar не найден.
====================
*/
const char *idCVarSystemLocal::GetCVarString( const char *name ) const {
	idInternalCVar *internal = FindInternal( name );
	if ( internal ) {
		return internal->GetString();
	}
	return "";
}

/*
============
idCVarSystemLocal::GetCVarBool
============
*/
/*
====================
[EN] GetCVarBool: returns a cvar as a boolean.
[RU] GetCVarBool: возвращает cvar как логическое значение.
@param name [EN] Cvar name. [RU] Имя cvar.
@return [EN] Cached boolean, or false if the cvar does not exist. [RU] Кэшированное логическое значение или false, если cvar не найден.
====================
*/
bool idCVarSystemLocal::GetCVarBool( const char *name ) const {
	idInternalCVar *internal = FindInternal( name );
	if ( internal ) {
		return internal->GetBool();
	}
	return false;
}

/*
============
idCVarSystemLocal::GetCVarInteger
============
*/
/*
====================
[EN] GetCVarInteger: returns a cvar as an integer.
[RU] GetCVarInteger: возвращает cvar как целое.
@param name [EN] Cvar name. [RU] Имя cvar.
@return [EN] Cached integer, or 0 if the cvar does not exist. [RU] Кэшированное целое или 0, если cvar не найден.
====================
*/
int idCVarSystemLocal::GetCVarInteger( const char *name ) const {
	idInternalCVar *internal = FindInternal( name );
	if ( internal ) {
		return internal->GetInteger();
	}
	return 0;
}

/*
============
idCVarSystemLocal::GetCVarFloat
============
*/
/*
====================
[EN] GetCVarFloat: returns a cvar as a float.
[RU] GetCVarFloat: возвращает cvar как дробное.
@param name [EN] Cvar name. [RU] Имя cvar.
@return [EN] Cached float, or 0.0f if the cvar does not exist. [RU] Кэшированное дробное или 0.0f, если cvar не найден.
====================
*/
float idCVarSystemLocal::GetCVarFloat( const char *name ) const {
	idInternalCVar *internal = FindInternal( name );
	if ( internal ) {
		return internal->GetFloat();
	}
	return 0.0f;
}

/*
============
idCVarSystemLocal::Command
============
*/
/*
====================
[EN] Command: implements the console form "cvarName [value]". If args[0] is not a known
     cvar it returns false so the caller can report an unknown command. With one argument it
     prints the current value, the default and (if present) the description; otherwise the
     whole rest of the line (args.Args()) becomes the new value (non-forced, local).
[RU] Command: реализует консольную форму "имяCvar [значение]". Если args[0] — не известный
     cvar, возвращает false, чтобы вызывающий сообщил о неизвестной команде. С одним
     аргументом печатает текущее значение, умолчание и (если есть) описание; иначе всё
     остальное содержимое строки (args.Args()) становится новым значением (без force, локально).
@param args [EN] Tokenized console command. [RU] Разобранная консольная команда.
@return [EN] True if args[0] named a cvar. [RU] true, если args[0] — имя cvar.
====================
*/
bool idCVarSystemLocal::Command( const idCmdArgs &args ) {
	idInternalCVar *internal;

	internal = FindInternal( args.Argv( 0 ) );

	if ( internal == NULL ) {
		return false;
	}

	// [EN] Only the name was typed: show value, default and optional description.
	// [RU] Введено только имя: показываем значение, умолчание и описание, если оно есть.
	if ( args.Argc() == 1 ) {
		// print the variable
		common->Printf( "\"%s\" is:\"%s\"" S_COLOR_WHITE " default:\"%s\"\n",
					internal->nameString.c_str(), internal->valueString.c_str(), internal->resetString.c_str() );
		if ( idStr::Length( internal->GetDescription() ) > 0 ) {
			common->Printf( S_COLOR_WHITE "%s\n", internal->GetDescription() );
		}
	// [EN] Name + text: args.Args() joins all remaining tokens with spaces into the new value.
	// [RU] Имя + текст: args.Args() склеивает все оставшиеся токены через пробел в новое значение.
	} else {
		// set the value
		internal->Set( args.Args(), false, false );
	}
	return true;
}

/*
============
idCVarSystemLocal::CommandCompletion
============
*/
/*
====================
[EN] CommandCompletion: passes every registered cvar name to callback.
[RU] CommandCompletion: передаёт каждое зарегистрированное имя cvar в callback.
@param callback [EN] Called once per cvar name. [RU] Вызывается по одному разу на имя cvar.
====================
*/
void idCVarSystemLocal::CommandCompletion( void(*callback)( const char *s ) ) {
	for( int i = 0; i < cvars.Num(); i++ ) {
		callback( cvars[i]->GetName() );
	}
}

/*
============
idCVarSystemLocal::ArgCompletion
============
*/
/*
====================
[EN] ArgCompletion: tokenizes the command line and finds a cvar whose name matches the
     first token and has a valueCompletion callback; then calls that callback to produce
     argument suggestions.
[RU] ArgCompletion: разбирает строку команды и ищет cvar, имя которого совпадает с первым
     токеном и у которого есть valueCompletion; затем вызывает его для подсказок аргументов.
@param cmdString [EN] Command line being completed. [RU] Строка команды, для которой нужно автодополнение.
@param callback [EN] Receives every suggested argument string. [RU] Получает каждую строку-подсказку аргумента.
====================
*/
void idCVarSystemLocal::ArgCompletion( const char *cmdString, void(*callback)( const char *s ) ) {
	idCmdArgs args;

	args.TokenizeString( cmdString, false );

	for( int i = 0; i < cvars.Num(); i++ ) {
		if ( !cvars[i]->valueCompletion ) {
			continue;
		}
		if ( idStr::Icmp( args.Argv( 0 ), cvars[i]->nameString.c_str() ) == 0 ) {
			cvars[i]->valueCompletion( args, callback );
			break;
		}
	}
}

/*
============
idCVarSystemLocal::SetModifiedFlags
============
*/
/*
====================
[EN] SetModifiedFlags: adds flags to modifiedFlags with OR.
[RU] SetModifiedFlags: добавляет флаги в modifiedFlags через ИЛИ.
@param flags [EN] Mask of CVAR_* flags. [RU] Маска флагов CVAR_*.
====================
*/
void idCVarSystemLocal::SetModifiedFlags( int flags ) {
	modifiedFlags |= flags;
}

/*
============
idCVarSystemLocal::GetModifiedFlags
============
*/
/*
====================
[EN] GetModifiedFlags: returns the mask of changed flag categories accumulated since the
     last ClearModifiedFlags().
[RU] GetModifiedFlags: возвращает накопленную маску категорий изменённых cvar с последнего
     ClearModifiedFlags().
@return [EN] Bitmask of CVAR_* flags. [RU] Битовая маска флагов CVAR_*.
====================
*/
int idCVarSystemLocal::GetModifiedFlags( void ) const {
	return modifiedFlags;
}

/*
============
idCVarSystemLocal::ClearModifiedFlags
============
*/
/*
====================
[EN] ClearModifiedFlags: removes flags from modifiedFlags.
[RU] ClearModifiedFlags: убирает флаги из modifiedFlags.
@param flags [EN] Mask of CVAR_* flags. [RU] Маска флагов CVAR_*.
====================
*/
void idCVarSystemLocal::ClearModifiedFlags( int flags ) {
	modifiedFlags &= ~flags;
}

/*
============
idCVarSystemLocal::ResetFlaggedVariables
============
*/
/*
====================
[EN] ResetFlaggedVariables: for every cvar that has any bit of flags set, calls
     Set(NULL, true, true) - forced reset to resetString, marked as server-sent.
[RU] ResetFlaggedVariables: для каждого cvar с любым битом из flags вызывает
     Set(NULL, true, true) — принудительный сброс к resetString с пометкой «с сервера».
@param flags [EN] Flag mask selecting cvars to reset. [RU] Маска флагов для отбора сбрасываемых cvar.
====================
*/
void idCVarSystemLocal::ResetFlaggedVariables( int flags ) {
	for( int i = 0; i < cvars.Num(); i++ ) {
		idInternalCVar *cvar = cvars[i];
		if ( cvar->GetFlags() & flags ) {
			cvar->Set( NULL, true, true );
		}
	}
}

/*
============
idCVarSystemLocal::RemoveFlaggedAutoCompletion
============
*/
/*
====================
[EN] RemoveFlaggedAutoCompletion: clears the valueCompletion callback of every flagged cvar.
[RU] RemoveFlaggedAutoCompletion: очищает callback valueCompletion у каждого cvar с указанными флагами.
@param flags [EN] Flag mask selecting cvars. [RU] Маска флагов для отбора cvar.
====================
*/
void idCVarSystemLocal::RemoveFlaggedAutoCompletion( int flags ) {
	for( int i = 0; i < cvars.Num(); i++ ) {
		idInternalCVar *cvar = cvars[i];
		if ( cvar->GetFlags() & flags ) {
			cvar->valueCompletion = NULL;
		}
	}
}

/*
============
idCVarSystemLocal::WriteFlaggedVariables

Appends lines containing "set variable value" for all variables
with the "flags" flag set to true.
============
*/
/*
====================
[EN] WriteFlaggedVariables: writes one config line per flagged cvar:
     setCmd name "value". Used when DoomConfig.cfg (or a similar file) is saved.
[RU] WriteFlaggedVariables: пишет по одной строке конфига на каждый cvar с флагами:
     setCmd имя "значение". Используется при сохранении DoomConfig.cfg (или похожего файла).
@param flags [EN] Flag mask selecting cvars (usually CVAR_ARCHIVE). [RU] Маска флагов для отбора cvar (обычно CVAR_ARCHIVE).
@param setCmd [EN] Command written before the name (set, seta, sets, setu). [RU] Команда перед именем (set, seta, sets, setu).
@param f [EN] Output text file. [RU] Выходной текстовый файл.
====================
*/
void idCVarSystemLocal::WriteFlaggedVariables( int flags, const char *setCmd, idFile *f ) const {
	for( int i = 0; i < cvars.Num(); i++ ) {
		idInternalCVar *cvar = cvars[i];
		if ( cvar->GetFlags() & flags ) {
			f->Printf( "%s %s \"%s\"\n", setCmd, cvar->GetName(), cvar->GetString() );
		}
	}
}

/*
============
idCVarSystemLocal::MoveCVarsToDict
============
*/
/*
====================
[EN] MoveCVarsToDict: fills the static moveCVarsToDict dictionary with name -> value
     pairs for all flagged cvars and returns a pointer to it. The same dictionary is reused
     on each call, so the previous contents are gone.
[RU] MoveCVarsToDict: заполняет статический словарь moveCVarsToDict парами имя -> значение
     для всех cvar с флагами и возвращает указатель на него. Словарь переиспользуется, поэтому
     предыдущее содержимое пропадает.
@param flags [EN] Flag mask selecting cvars. [RU] Маска флагов для отбора cvar.
@return [EN] Pointer to the shared dictionary. [RU] Указатель на общий словарь.
====================
*/
const idDict* idCVarSystemLocal::MoveCVarsToDict( int flags ) const {
	moveCVarsToDict.Clear();
	for( int i = 0; i < cvars.Num(); i++ ) {
		idCVar *cvar = cvars[i];
		if ( cvar->GetFlags() & flags ) {
			moveCVarsToDict.Set( cvar->GetName(), cvar->GetString() );
		}
	}
	return &moveCVarsToDict;
}

/*
============
idCVarSystemLocal::SetCVarsFromDict
============
*/
/*
====================
[EN] SetCVarsFromDict: for each key/value pair in the dictionary, if a cvar with that name
     exists, its value is set as if it came from the server (InternalServerSetString).
     Unknown names are ignored (cvars are not created here).
[RU] SetCVarsFromDict: для каждой пары ключ/значение словаря, если cvar с таким именем
     существует, его значение задаётся как пришедшее с сервера (InternalServerSetString).
     Неизвестные имена игнорируются (cvar здесь не создаются).
@param dict [EN] Dictionary with cvar names as keys. [RU] Словарь, где ключи — имена cvar.
====================
*/
void idCVarSystemLocal::SetCVarsFromDict( const idDict &dict ) {
	idInternalCVar *internal;

	for( int i = 0; i < dict.GetNumKeyVals(); i++ ) {
		const idKeyValue *kv = dict.GetKeyVal( i );
		internal = FindInternal( kv->GetKey() );
		if ( internal ) {
			internal->InternalServerSetString( kv->GetValue() );
		}
	}
}

/*
============
idCVarSystemLocal::Toggle_f
============
*/
/*
====================
[EN] Toggle_f: console command "toggle <cvar> [args...]".
     Usage forms:
       toggle <variable>              - switch between 0 and 1,
       toggle <variable> <value>      - switch between 0 and value,
       toggle <variable> <a> <b> ...  - cycle through the listed strings.
     With more than one value after the name the current text is searched among the
     arguments; the next one is selected (wrapping to the first). With one or zero values
     the cvar is treated as a number and switches between 0 and value (default 1.0).
[RU] Toggle_f: консольная команда "toggle <cvar> [аргументы...]".
     Формы:
       toggle <переменная>              — переключение между 0 и 1,
       toggle <переменная> <значение>   — переключение между 0 и значением,
       toggle <переменная> <a> <b> ...  — перебор перечисленных строк.
     Если после имени больше одного значения, текущий текст ищется среди аргументов и
     выбирается следующий (с переходом к первому). Если значений нет или одно, cvar
     считается числом и переключается между 0 и значением (по умолчанию 1.0).
@param args [EN] Tokenized command line: args[0]="toggle", args[1]=cvar name. [RU] Разобранная строка: args[0]="toggle", args[1]=имя cvar.
====================
*/
void idCVarSystemLocal::Toggle_f( const idCmdArgs &args ) {
	int argc, i;
	float current, set;
	const char *text;

	argc = args.Argc();
	if ( argc < 2 ) {
		common->Printf ("usage:\n"
			"   toggle <variable>  - toggles between 0 and 1\n"
			"   toggle <variable> <value> - toggles between 0 and <value>\n"
			"   toggle <variable> [string 1] [string 2]...[string n] - cycles through all strings\n");
		return;
	}

	idInternalCVar *cvar = localCVarSystem.FindInternal( args.Argv( 1 ) );

	if ( cvar == NULL ) {
		common->Warning( "Toggle_f: cvar \"%s\" not found", args.Argv( 1 ) );
		return;
	}

	// [EN] Three or more arguments: cycle through the user-supplied string list.
	// [RU] Три и более аргументов: перебираем список строк, заданный пользователем.
	if ( argc > 3 ) {
		// cycle through multiple values
		// [EN] Find the index of the current value; if missing, the loop ends with i == argc
		//      and the code below falls back to the first choice (index 2).
		// [RU] Ищем индекс текущего значения; если его нет, цикл закончится с i == argc,
		//      и код ниже вернётся к первому варианту (индекс 2).
		text = cvar->GetString();
		for( i = 2; i < argc; i++ ) {
			if ( !idStr::Icmp( text, args.Argv( i ) ) ) {
				// point to next value
				i++;
				break;
			}
		}
		if ( i >= argc ) {
			i = 2;
		}

		common->Printf( "set %s = %s\n", args.Argv(1), args.Argv( i ) );
		cvar->Set( va("%s", args.Argv( i ) ), false, false );
	// [EN] Otherwise numeric toggle: current value is read with GetFloat, so it only makes sense for numeric cvars.
	// [RU] Иначе числовое переключение: значение читается через GetFloat, поэтому подходит только числовым cvar.
	} else {
		// toggle between 0 and 1
		current = cvar->GetFloat();
		if ( argc == 3 ) {
			set = atof( args.Argv( 2 ) );
		} else {
			set = 1.0f;
		}
		if ( current == 0.0f ) {
			current = set;
		} else {
			current = 0.0f;
		}
		common->Printf( "set %s = %f\n", args.Argv(1), current );
		cvar->Set( idStr( current ), false, false );
	}
}

/*
============
idCVarSystemLocal::Set_f
============
*/
/*
====================
[EN] Set_f: console command "set <cvar> <value...>".
     The new value is everything from argument 2 to the end joined with spaces. args.Args()
     clamps the range, so a missing value becomes an empty string; the original performs no
     argument-count check. If the name is not registered, SetCVarString() creates a user cvar.
[RU] Set_f: консольная команда "set <cvar> <значение...>".
     Новое значение — всё от аргумента 2 до конца, склеенное через пробел. args.Args()
     обрезает диапазон, поэтому отсутствующее значение превращается в пустую строку;
     проверки числа аргументов в оригинале нет. Если имя не зарегистрировано,
     SetCVarString() создаёт пользовательский cvar.
@param args [EN] Tokenized command line: args[0]="set", args[1]=name, args[2..]=value. [RU] Разобранная строка: args[0]="set", args[1]=имя, args[2..]=значение.
====================
*/
void idCVarSystemLocal::Set_f( const idCmdArgs &args ) {
	const char *str;

	// [EN] str points to a static buffer inside idCmdArgs; copy happens inside SetCVarString.
	// [RU] str указывает на статический буфер внутри idCmdArgs; копирование происходит внутри SetCVarString.
	str = args.Args( 2, args.Argc() - 1 );
	localCVarSystem.SetCVarString( args.Argv(1), str );
}

/*
============
idCVarSystemLocal::SetS_f
============
*/
/*
====================
[EN] SetS_f: console command "sets <cvar> <value...>" - same as "set", then adds
     CVAR_SERVERINFO and CVAR_ARCHIVE to the cvar's flags.
[RU] SetS_f: консольная команда "sets <cvar> <значение...>" — то же, что "set", затем
     добавляет к флагам cvar CVAR_SERVERINFO и CVAR_ARCHIVE.
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
====================
*/
void idCVarSystemLocal::SetS_f( const idCmdArgs &args ) {
	idInternalCVar *cvar;

	Set_f( args );
	cvar = localCVarSystem.FindInternal( args.Argv( 1 ) );
	if ( !cvar ) {
		return;
	}
	cvar->flags |= CVAR_SERVERINFO | CVAR_ARCHIVE;
}

/*
============
idCVarSystemLocal::SetU_f
============
*/
/*
====================
[EN] SetU_f: console command "setu <cvar> <value...>" - same as "set", then adds
     CVAR_USERINFO and CVAR_ARCHIVE to the cvar's flags.
[RU] SetU_f: консольная команда "setu <cvar> <значение...>" — то же, что "set", затем
     добавляет к флагам cvar CVAR_USERINFO и CVAR_ARCHIVE.
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
====================
*/
void idCVarSystemLocal::SetU_f( const idCmdArgs &args ) {
	idInternalCVar *cvar;

	Set_f( args );
	cvar = localCVarSystem.FindInternal( args.Argv( 1 ) );
	if ( !cvar ) {
		return;
	}
	cvar->flags |= CVAR_USERINFO | CVAR_ARCHIVE;
}

/*
============
idCVarSystemLocal::SetT_f
============
*/
/*
====================
[EN] SetT_f: console command "sett <cvar> <value...>" - same as "set", then adds
     CVAR_TOOL to the cvar's flags.
[RU] SetT_f: консольная команда "sett <cvar> <значение...>" — то же, что "set", затем
     добавляет к флагам cvar CVAR_TOOL.
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
====================
*/
void idCVarSystemLocal::SetT_f( const idCmdArgs &args ) {
	idInternalCVar *cvar;

	Set_f( args );
	cvar = localCVarSystem.FindInternal( args.Argv( 1 ) );
	if ( !cvar ) {
		return;
	}
	cvar->flags |= CVAR_TOOL;
}

/*
============
idCVarSystemLocal::SetA_f
============
*/
/*
====================
[EN] SetA_f: console command "seta <cvar> <value...>" - same as "set". The addition
     of CVAR_ARCHIVE is commented out in the original source (FIXME: the developers did not
     want obsolete cvars to keep being saved during development), so today "seta" behaves
     like "set" and does not change the cvar's flags.
[RU] SetA_f: консольная команда "seta <cvar> <значение...>" — то же, что "set".
     Добавление CVAR_ARCHIVE в оригинале закомментировано (FIXME: разработчики не хотели,
     чтобы устаревшие cvar продолжали сохраняться во время разработки), поэтому сейчас
     "seta" ведёт себя как "set" и флаги cvar не меняет.
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
====================
*/
void idCVarSystemLocal::SetA_f( const idCmdArgs &args ) {
	idInternalCVar *cvar;

	Set_f( args );
	cvar = localCVarSystem.FindInternal( args.Argv( 1 ) );
	if ( !cvar ) {
		return;
	}

	// [EN] Commented out in the original: enabling this would set CVAR_ARCHIVE.
	// [RU] В оригинале закомментировано: при включении здесь ставился бы CVAR_ARCHIVE.
	// FIXME: enable this for ship, so mods can store extra data
	// but during development we don't want obsolete cvars to continue
	// to be saved
//	cvar->flags |= CVAR_ARCHIVE;
}

/*
============
idCVarSystemLocal::Reset_f
============
*/
/*
====================
[EN] Reset_f: console command "reset <cvar>" - restores one cvar to its default
     (reset) value. Exactly two arguments are required; unknown names are silently ignored.
[RU] Reset_f: консольная команда "reset <cvar>" — возвращает один cvar к значению по
     умолчанию (reset). Нужно ровно два аргумента; неизвестные имена молча игнорируются.
@param args [EN] Tokenized command line: args[0]="reset", args[1]=cvar name. [RU] Разобранная строка: args[0]="reset", args[1]=имя cvar.
====================
*/
void idCVarSystemLocal::Reset_f( const idCmdArgs &args ) {
	idInternalCVar *cvar;

	if ( args.Argc() != 2 ) {
		common->Printf ("usage: reset <variable>\n");
		return;
	}
	cvar = localCVarSystem.FindInternal( args.Argv( 1 ) );
	if ( !cvar ) {
		return;
	}

	cvar->Reset();
}

/*
============
idCVarSystemLocal::ListByFlags
============
*/
// NOTE: the const wonkyness is required to make msvc happy
/*
====================
[EN] idListSortCompare (specialization): comparator used when idList::Sort() sorts an
     array of idInternalCVar pointers. Compares cvar names case-insensitively so that
     listCvars output is alphabetically ordered.
[RU] idListSortCompare (специализация): компаратор для idList::Sort() над массивом
     указателей idInternalCVar. Сравнивает имена cvar без учёта регистра, чтобы вывод
     listCvars был упорядочен по алфавиту.
@param a [EN] Pointer to the first cvar pointer being compared. [RU] Указатель на первый сравниваемый указатель cvar.
@param b [EN] Pointer to the second cvar pointer being compared. [RU] Указатель на второй сравниваемый указатель cvar.
@return [EN] Negative, zero or positive like strcmp/Icmp. [RU] Отрицательное, ноль или положительное, как у strcmp/Icmp.
====================
*/
template<>
ID_INLINE int idListSortCompare( const idInternalCVar * const *a, const idInternalCVar * const *b ) {
	return idStr::Icmp( (*a)->GetName(), (*b)->GetName() );
}

/*
====================
[EN] ListByFlags: implements "listCvars" (and is reused with different filters).
     Argument forms:
       listCvars [text]            - names and values,
       listCvars -help [text]      - names and wrapped descriptions,
       listCvars -type [text]      - names and types (with numeric ranges / allowed strings),
       listCvars -flags [text]     - names and flag abbreviations.
     "-" and "/" are both accepted as the option prefix. Only cvars having at least one bit
     of `flags` are shown; the optional text filters names with wildcard matching
     (idStr::Filter, case-insensitive). The result is sorted by name before printing.
[RU] ListByFlags: реализует "listCvars" (и переиспользуется с другими фильтрами).
     Формы:
       listCvars [текст]            — имена и значения,
       listCvars -help [текст]      — имена и описания с переносом строк,
       listCvars -type [текст]      — имена и типы (с диапазонами / допустимыми строками),
       listCvars -flags [текст]     — имена и сокращения флагов.
     Префиксом опции считается и "-", и "/". Показываются только cvar, у которых есть
     хотя бы один бит из `flags`; необязательный текст фильтрует имена по шаблону
     (idStr::Filter, без учёта регистра). Перед печатью список сортируется по имени.
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
@param flags [EN] Flag mask selecting cvars (CVAR_ALL for every cvar). [RU] Маска флагов для отбора cvar (CVAR_ALL — все).
====================
*/
void idCVarSystemLocal::ListByFlags( const idCmdArgs &args, cvarFlags_t flags ) {
	int i, argNum;
	idStr match, indent, string;
	const idInternalCVar *cvar;
	idList<const idInternalCVar *>cvarList;

	// [EN] show: what to print next to each cvar name.
	// [RU] show: что печатать рядом с именем каждого cvar.
	enum {
		SHOW_VALUE,
		SHOW_DESCRIPTION,
		SHOW_TYPE,
		SHOW_FLAGS
	} show;

	// [EN] argNum: index of the first argument after options; options themselves start at args[1].
	// [RU] argNum: индекс первого аргумента после опций; сами опции начинаются с args[1].
	argNum = 1;
	show = SHOW_VALUE;

	// [EN] Check for an option word: "-help/-"/-type/-range/-flags" (or with "/").
	// [RU] Проверяем слово-опцию: "-help/-"/-type/-range/-flags" (или через "/").
	if ( idStr::Icmp( args.Argv( argNum ), "-" ) == 0 || idStr::Icmp( args.Argv( argNum ), "/" ) == 0 ) {
		if ( idStr::Icmp( args.Argv( argNum + 1 ), "help" ) == 0 || idStr::Icmp( args.Argv( argNum + 1 ), "?" ) == 0 ) {
			argNum = 3;
			show = SHOW_DESCRIPTION;
		} else if ( idStr::Icmp( args.Argv( argNum + 1 ), "type" ) == 0 || idStr::Icmp( args.Argv( argNum + 1 ), "range" ) == 0 ) {
			argNum = 3;
			show = SHOW_TYPE;
		} else if ( idStr::Icmp( args.Argv( argNum + 1 ), "flags" ) == 0 ) {
			argNum = 3;
			show = SHOW_FLAGS;
		}
	}

	// [EN] The remaining arguments form the search mask; spaces are removed so the whole
	//      text acts as one wildcard pattern.
	// [RU] Оставшиеся аргументы образуют маску поиска; пробелы убираются, чтобы весь
	//      текст работал как один шаблон.
	if ( args.Argc() > argNum ) {
		match = args.Args( argNum, -1 );
		match.Replace( " ", "" );
	} else {
		match = "";
	}

	// [EN] Collect cvars that match both the flag mask and the name filter.
	// [RU] Собираем cvar, подходящие и по маске флагов, и по фильтру имени.
	for ( i = 0; i < localCVarSystem.cvars.Num(); i++ ) {
		cvar = localCVarSystem.cvars[i];

		if ( !( cvar->GetFlags() & flags ) ) {
			continue;
		}

		if ( match.Length() && !cvar->nameString.Filter( match, false ) ) {
			continue;
		}

		cvarList.Append( cvar );
	}

	// [EN] Alphabetical order (uses the idListSortCompare specialization above).
	// [RU] Алфавитный порядок (используется специализация idListSortCompare выше).
	cvarList.Sort();

	switch( show ) {
		case SHOW_VALUE: {
			for ( i = 0; i < cvarList.Num(); i++ ) {
				cvar = cvarList[i];
				common->Printf( FORMAT_STRING S_COLOR_WHITE "\"%s\"\n", cvar->nameString.c_str(), cvar->valueString.c_str() );
			}
			break;
		}
			// [EN] The indent is a newline followed by 33 spaces: wrapped description lines start
			//      right under the description column, not under the cvar name.
			// [RU] Отступ — перевод строки и 33 пробела: перенесённые строки описания начинаются
			//      ровно под колонкой описания, а не под именем cvar.
		case SHOW_DESCRIPTION: {
			indent.Fill( ' ', NUM_NAME_CHARS );
			indent.Insert( "\n", 0 );

			for ( i = 0; i < cvarList.Num(); i++ ) {
				cvar = cvarList[i];
				common->Printf( FORMAT_STRING S_COLOR_WHITE "%s\n", cvar->nameString.c_str(), CreateColumn( cvar->GetDescription(), NUM_DESCRIPTION_CHARS, indent, string ) );
			}
			break;
		}
			// [EN] Type column: bool / int [min, max] / float [min, max] / string [allowed values] / string.
			//      The range is printed only when valueMin < valueMax (otherwise the range is disabled).
			// [RU] Колонка типа: bool / int [min, max] / float [min, max] / string [допустимые значения] / string.
			//      Диапазон печатается только при valueMin < valueMax (иначе диапазон выключен).
		case SHOW_TYPE: {
			for ( i = 0; i < cvarList.Num(); i++ ) {
				cvar = cvarList[i];
				if ( cvar->GetFlags() & CVAR_BOOL ) {
					common->Printf( FORMAT_STRING S_COLOR_CYAN "bool\n", cvar->GetName() );
				} else if ( cvar->GetFlags() & CVAR_INTEGER ) {
					if ( cvar->GetMinValue() < cvar->GetMaxValue() ) {
						common->Printf( FORMAT_STRING S_COLOR_GREEN "int " S_COLOR_WHITE "[%d, %d]\n", cvar->GetName(), (int) cvar->GetMinValue(), (int) cvar->GetMaxValue() );
					} else {
						common->Printf( FORMAT_STRING S_COLOR_GREEN "int\n", cvar->GetName() );
					}
				} else if ( cvar->GetFlags() & CVAR_FLOAT ) {
					if ( cvar->GetMinValue() < cvar->GetMaxValue() ) {
						common->Printf( FORMAT_STRING S_COLOR_RED "float " S_COLOR_WHITE "[%s, %s]\n", cvar->GetName(), idStr( cvar->GetMinValue() ).c_str(), idStr( cvar->GetMaxValue() ).c_str() );
					} else {
						common->Printf( FORMAT_STRING S_COLOR_RED "float\n", cvar->GetName() );
					}
				} else if ( cvar->GetValueStrings() ) {
					common->Printf( FORMAT_STRING S_COLOR_WHITE "string " S_COLOR_WHITE "[", cvar->GetName() );
					for ( int j = 0; cvar->GetValueStrings()[j] != NULL; j++ ) {
						if ( j ) {
							common->Printf( S_COLOR_WHITE ", %s", cvar->GetValueStrings()[j] );
						} else {
							common->Printf( S_COLOR_WHITE "%s", cvar->GetValueStrings()[j] );
						}
					}
					common->Printf( S_COLOR_WHITE "]\n" );
				} else {
					common->Printf( FORMAT_STRING S_COLOR_WHITE "string\n", cvar->GetName() );
				}
			}
			break;
		}
			// [EN] Flag letters: type (B/I/F/S), subsystem (SYS/RNDR/SND/GUI/GAME/TOOL),
			//      then UI, SI, ST, CH, IN, RO, AR, MO for USERINFO, SERVERINFO, STATIC, CHEAT,
			//      INIT, ROM, ARCHIVE and MODIFIED. Missing flags are printed as spaces.
			// [RU] Буквы флагов: тип (B/I/F/S), подсистема (SYS/RNDR/SND/GUI/GAME/TOOL),
			//      затем UI, SI, ST, CH, IN, RO, AR, MO для USERINFO, SERVERINFO, STATIC, CHEAT,
			//      INIT, ROM, ARCHIVE и MODIFIED. Отсутствующие флаги печатаются пробелами.
		case SHOW_FLAGS: {
			for ( i = 0; i < cvarList.Num(); i++ ) {
				cvar = cvarList[i];
				common->Printf( FORMAT_STRING, cvar->GetName() );
				string = "";
				if ( cvar->GetFlags() & CVAR_BOOL ) {
					string += S_COLOR_CYAN "B ";
				} else if ( cvar->GetFlags() & CVAR_INTEGER ) {
					string += S_COLOR_GREEN "I ";
				} else if ( cvar->GetFlags() & CVAR_FLOAT ) {
					string += S_COLOR_RED "F ";
				} else {
					string += S_COLOR_WHITE "S ";
				}
				if ( cvar->GetFlags() & CVAR_SYSTEM ) {
					string += S_COLOR_WHITE "SYS  ";
				} else if ( cvar->GetFlags() & CVAR_RENDERER ) {
					string += S_COLOR_WHITE "RNDR ";
				} else if ( cvar->GetFlags() & CVAR_SOUND ) {
					string += S_COLOR_WHITE "SND  ";
				} else if ( cvar->GetFlags() & CVAR_GUI ) {
					string += S_COLOR_WHITE "GUI  ";
				} else if ( cvar->GetFlags() & CVAR_GAME ) {
					string += S_COLOR_WHITE "GAME ";
				} else if ( cvar->GetFlags() & CVAR_TOOL ) {
					string += S_COLOR_WHITE "TOOL ";
				} else {
					string += S_COLOR_WHITE "     ";
				}
				string += ( cvar->GetFlags() & CVAR_USERINFO ) ?	"UI "	: "   ";
				string += ( cvar->GetFlags() & CVAR_SERVERINFO ) ?	"SI "	: "   ";
				string += ( cvar->GetFlags() & CVAR_STATIC ) ?		"ST "	: "   ";
				string += ( cvar->GetFlags() & CVAR_CHEAT ) ?		"CH "	: "   ";
				string += ( cvar->GetFlags() & CVAR_INIT ) ?		"IN "	: "   ";
				string += ( cvar->GetFlags() & CVAR_ROM ) ?			"RO "	: "   ";
				string += ( cvar->GetFlags() & CVAR_ARCHIVE ) ?		"AR "	: "   ";
				string += ( cvar->GetFlags() & CVAR_MODIFIED ) ?	"MO "	: "   ";
				// [EN] Original code passes the idStr directly as the printf format (idStr converts to const char*).
				// [RU] В оригинале idStr передаётся прямо как формат printf (idStr неявно преобразуется в const char*).
				string += "\n";
				common->Printf( string );
			}
			break;
		}
	}

	// [EN] Footer: how many cvars matched and a short reminder of the option forms.
	// [RU] Подвал: сколько cvar найдено и краткая подсказка по формам команды.
	common->Printf( "\n%i cvars listed\n\n", cvarList.Num() );
	common->Printf(	"listCvar [search string]          = list cvar values\n"
				"listCvar -help [search string]    = list cvar descriptions\n"
				"listCvar -type [search string]    = list cvar types\n"
				"listCvar -flags [search string]   = list cvar flags\n" );
}

/*
============
idCVarSystemLocal::List_f
============
*/
/*
====================
[EN] List_f: console command "listCvars" - calls ListByFlags with CVAR_ALL, so every
     registered cvar is shown.
[RU] List_f: консольная команда "listCvars" — вызывает ListByFlags с CVAR_ALL, поэтому
     показываются все зарегистрированные cvar.
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
====================
*/
void idCVarSystemLocal::List_f( const idCmdArgs &args ) {
	ListByFlags( args, CVAR_ALL );
}

/*
============
idCVarSystemLocal::Restart_f
============
*/
/*
====================
[EN] Restart_f: console command "cvar_restart". Walks all cvars:
       - ROM and INIT cvars are skipped (they cannot be changed anyway);
       - user-created cvars (without CVAR_STATIC) are deleted and removed from the list
         and the hash index (the index is decremented so the shifted next element is visited);
       - static cvars are reset to their default value.
[RU] Restart_f: консольная команда "cvar_restart". Обходит все cvar:
       - ROM- и INIT-cvar пропускаются (их всё равно нельзя менять);
       - пользовательские cvar (без CVAR_STATIC) удаляются и убираются из списка и
         хеш-индекса (индекс уменьшается, чтобы не пропустить сдвинувшийся элемент);
       - статические cvar сбрасываются к значению по умолчанию.
@param args [EN] Tokenized command line (unused). [RU] Разобранная строка команды (не используется).
====================
*/
void idCVarSystemLocal::Restart_f( const idCmdArgs &args ) {
	int i, hash;
	idInternalCVar *cvar;

	for ( i = 0; i < localCVarSystem.cvars.Num(); i++ ) {
		cvar = localCVarSystem.cvars[i];

		// [EN] ROM/INIT cvars are read-only/protected: leave them untouched.
		// [RU] ROM/INIT cvar только для чтения/защищены: не трогаем их.
		// don't mess with rom values
		if ( cvar->flags & ( CVAR_ROM | CVAR_INIT ) ) {
			continue;
		}

		// [EN] User cvars came from configs/commands; delete them, remove from list and hash, then re-check this index.
		// [RU] Пользовательские cvar пришли из конфигов/команд; удаляем их, убираем из списка и хеша, затем проверяем этот же индекс.
		// throw out any variables the user created
		if ( !( cvar->flags & CVAR_STATIC ) ) {
			hash = localCVarSystem.cvarHash.GenerateKey( cvar->nameString, false );
			delete cvar;
			localCVarSystem.cvars.RemoveIndex( i );
			localCVarSystem.cvarHash.RemoveIndex( hash, i );
			i--;
			continue;
		}

		cvar->Reset();
	}
}
