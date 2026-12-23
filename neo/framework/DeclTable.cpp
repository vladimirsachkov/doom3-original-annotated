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

	[EN] File overview: implementation of the "table" declaration (idDeclTable) - a
	     small keyframe curve: a list of floats, linear interpolation (or snap),
	     optional wrap (default) or clamp behavior. See DeclTable.h for the syntax.
	[RU] Обзор файла: реализация декларации "table" (idDeclTable) — небольшая
	     кривая по опорным точкам: список чисел, линейная интерполяция (или snap),
	     зацикливание (по умолчанию) либо ограничение (clamp). Синтаксис — в DeclTable.h.

	[EN] Data layout: Parse() appends a copy of values[0] after the last value, so
	     with N real points values has N+1 elements and domain = N intervals. That
	     extra element makes the wrap-around interpolation values[i]..values[i+1]
	     valid even for the last interval (i = N-1).
	[RU] Раскладка данных: Parse() дописывает копию values[0] после последнего
	     значения, поэтому при N реальных точках в values N+1 элементов, а domain = N
	     интервалов. Этот лишний элемент делает интерполяцию values[i]..values[i+1]
	     корректной даже на последнем интервале (i = N-1).

===============================================================================
*/

/*
=================
idDeclTable::TableLookup
=================
*/
/*
====================
[EN] idDeclTable::TableLookup: evaluates the curve at `index`.
     domain = values.Num() - 1 (number of intervals).
     If domain <= 1 (a default/empty table) the original returns 1.0f regardless of
     the index - a special case of the original code.
     Clamp mode (clamp == true): index is scaled by (domain - 1); values outside
     0..domain-1 return the first/last real value; otherwise iIndex = integer part,
     iFrac = fractional part.
     Wrap mode (clamp == false): index is scaled by domain; negative values are
     shifted up by whole periods (domain * ceil(-index / domain)); iIndex is the
     floor, iFrac is the fractional part, and iIndex is taken modulo domain so it
     always points into the value list.
     Finally, without snap the result is linear interpolation
     values[iIndex] * (1 - iFrac) + values[iIndex + 1] * iFrac; with snap it is
     simply values[iIndex].
[RU] idDeclTable::TableLookup: вычисляет кривую в точке `index`.
     domain = values.Num() - 1 (число интервалов).
     Если domain <= 1 (таблица по умолчанию/пустая), оригинал возвращает 1.0f при
     любом индексе — особый случай исходного кода.
     Режим clamp (clamp == true): индекс масштабируется на (domain - 1); значения вне
     0..domain-1 дают первое/последнее реальное значение; иначе iIndex — целая часть,
     iFrac — дробная.
     Режим зацикливания (clamp == false): индекс масштабируется на domain; отрицательные
     значения сдвигаются вверх на целые периоды (domain * ceil(-index / domain)); iIndex —
     нижняя граница (floor), iFrac — дробная часть, iIndex берётся по модулю domain, чтобы
     всегда указывать в список значений.
     В конце без snap результат — линейная интерполяция
     values[iIndex] * (1 - iFrac) + values[iIndex + 1] * iFrac; со snap — просто
     values[iIndex].
@param index [EN] Input coordinate (0..1 for clamp, arbitrary for wrap). [RU] Входная координата (0..1 для clamp, любая для зацикливания).
@return [EN] Output value of the curve. [RU] Выходное значение кривой.
====================
*/
float idDeclTable::TableLookup( float index ) const {
	int iIndex;
	float iFrac;
	
	// [EN] domain: number of intervals between real points (values has one extra duplicated element at the end).
	// [RU] domain: число интервалов между реальными точками (в values в конце есть один лишний дублированный элемент).
	int domain = values.Num() - 1;

	// [EN] Original quirk: tables with fewer than two intervals (including default "{ { 0 } }") always return 1.0f.
	// [RU] Особенность оригинала: таблицы менее чем с двумя интервалами (включая "{ { 0 } }") всегда возвращают 1.0f.
	if ( domain <= 1 ) {
		return 1.0f;
	}

	// [EN] Clamp mode: the whole input range 0..1 spans values[0]..values[domain-1]; values outside are cut to the ends.
	// [RU] Режим clamp: весь вход 0..1 покрывает values[0]..values[domain-1]; выход за границы обрезается к краям.
	if ( clamp ) {
		index *= (domain-1);
		if ( index >= domain - 1 ) {
			return values[domain - 1];
		} else if ( index <= 0 ) {
			return values[0];
		}
		iIndex = idMath::Ftoi( index );
		iFrac = index - iIndex;
	// [EN] Wrap mode: input repeats every 1.0; negative input is shifted up by whole periods so floor() works.
	// [RU] Режим зацикливания: вход повторяется каждые 1.0; отрицательный вход сдвигается вверх на целые периоды, чтобы работал floor().
	} else {
		index *= domain;

		if ( index < 0 ) {
			index += domain * idMath::Ceil( -index / domain );
		}

		iIndex = idMath::FtoiFast( idMath::Floor( index ) );
		iFrac = index - iIndex;
		iIndex = iIndex % domain;
	}

	// [EN] Interpolation needs values[iIndex + 1]; the duplicated first value makes it valid even on the last interval.
	// [RU] Для интерполяции нужен values[iIndex + 1]; дублированное первое значение делает его корректным даже на последнем интервале.
	if ( !snap ) {
		// we duplicated the 0 index at the end at creation time, so we
		// don't need to worry about wrapping the filter
		return values[iIndex] * ( 1.0f - iFrac ) + values[iIndex + 1] * iFrac;
	}
	
	return values[iIndex];
}

/*
=================
idDeclTable::Size
=================
*/
/*
====================
[EN] idDeclTable::Size: returns the memory footprint of this declaration: the object
     itself plus the allocated capacity of the value list (values.Allocated()).
[RU] idDeclTable::Size: возвращает объём памяти декларации: сам объект плюс выделенная
     ёмкость списка значений (values.Allocated()).
@return [EN] Size in bytes. [RU] Размер в байтах.
====================
*/
size_t idDeclTable::Size( void ) const {
	return sizeof( idDeclTable ) + values.Allocated();
}

/*
=================
idDeclTable::FreeData
=================
*/
/*
====================
[EN] idDeclTable::FreeData: resets the parsed data to an empty state: snap and clamp
     become false and the value list is cleared.
[RU] idDeclTable::FreeData: сбрасывает разобранные данные в пустое состояние: snap и
     clamp становятся false, список значений очищается.
====================
*/
void idDeclTable::FreeData( void ) {
	snap = false;
	clamp = false;
	values.Clear();
}

/*
=================
idDeclTable::DefaultDefinition
=================
*/
/*
====================
[EN] idDeclTable::DefaultDefinition: minimal valid table text used by MakeDefault()
     (one zero value inside two pairs of braces). Lookups on such a default table
     return 1.0f because domain <= 1.
[RU] idDeclTable::DefaultDefinition: минимальный корректный текст таблицы для
     MakeDefault() (одно значение 0 внутри двух пар скобок). Поиск по такой таблице
     возвращает 1.0f, так как domain <= 1.
@return [EN] Constant string "{ { 0 } }" (inner braces = value list, outer = decl body). [RU] Константная строка "{ { 0 } }" (внутренние скобки — список значений, внешние — тело декларации).
====================
*/
const char *idDeclTable::DefaultDefinition( void ) const {
	return "{ { 0 } }";
}

/*
=================
idDeclTable::Parse
=================
*/
/*
====================
[EN] idDeclTable::Parse: parses the declaration body with idLexer.
     Steps:
       1. Load the text into the lexer and skip to the opening '{' of the body;
       2. Reset snap, clamp and values;
       3. Read tokens until the closing '}':
            "snap"  -> snap = true;
            "clamp" -> clamp = true;
            "{"     -> value list: read floats separated by commas until '}';
                        a non-numeric token or a missing comma triggers a warning,
                        MakeDefault() and return false;
            anything else -> warning "unknown token", MakeDefault(), return false;
       4. Duplicate the first value at the end of the list for wrap-around
          interpolation (see TableLookup).
     Original assumption: the value list is non-empty; malformed text like "{ }" makes
     values[0] access an empty list (the original does not check it).
[RU] idDeclTable::Parse: разбирает тело декларации лексером idLexer.
     Шаги:
       1. Загрузить текст в лексер и пропустить до открывающей '{' тела;
       2. Сбросить snap, clamp и values;
       3. Читать токены до закрывающей '}':
            "snap"  -> snap = true;
            "clamp" -> clamp = true;
            "{"     -> список значений: читать дробные через запятую до '}';
                        нечисловой токен или отсутствие запятой вызывают предупреждение,
                        MakeDefault() и возврат false;
            иное     -> предупреждение "unknown token", MakeDefault(), возврат false;
       4. Продублировать первое значение в конце списка для интерполяции с зацикливанием
          (см. TableLookup).
     Оригинал предполагает, что список значений непуст; текст вида "{ }" приводит к
     обращению к values[0] у пустого списка (оригинал это не проверяет).
@param text [EN] Declaration body text (after "table <name>"). [RU] Текст тела декларации (после "table <имя>").
@param textLength [EN] Length of the text in characters. [RU] Длина текста в символах.
@return [EN] True on success; false when the decl was defaulted by MakeDefault(). [RU] true при успехе; false, когда декларация заменена умолчанием через MakeDefault().
====================
*/
bool idDeclTable::Parse( const char *text, const int textLength ) {
	idLexer src;
	idToken token;
	float v;

	// [EN] The lexer reports the source file and line from the decl's bookkeeping so warnings point to the right place.
	// [RU] Лексер получает файл и строку из учётных данных декларации, чтобы предупреждения указывали на нужное место.
	src.LoadMemory( text, textLength, GetFileName(), GetLineNum() );
	src.SetFlags( DECL_LEXER_FLAGS );
	// [EN] Skip the header part up to the opening brace of the decl body.
	// [RU] Пропускаем заголовок до открывающей скобки тела декларации.
	src.SkipUntilString( "{" );

	snap = false;
	clamp = false;
	values.Clear();

	while ( 1 ) {
		if ( !src.ReadToken( &token ) ) {
			break;
		}

		if ( token == "}" ) {
			break;
		}

		// [EN] Optional keywords before the value list (case-insensitive comparison).
		// [RU] Необязательные ключевые слова перед списком значений (сравнение без учёта регистра).
		if ( token.Icmp( "snap" ) == 0 ) {
			snap = true;
		} else if ( token.Icmp( "clamp" ) == 0 ) {
			clamp = true;
		// [EN] Value list: floats separated by commas, closed by '}'.
		// [RU] Список значений: дробные через запятую, закрывается '}'.
		} else if ( token.Icmp( "{" ) == 0 ) {

			while ( 1 ) {
				bool errorFlag;

				v = src.ParseFloat( &errorFlag );
				if ( errorFlag ) {
					// we got something non-numeric
					MakeDefault();
					return false;
				}

				values.Append( v );

				src.ReadToken( &token );
				if ( token == "}" ) {
					break;
				}
				if ( token == "," ) {
					continue;
				}
				src.Warning( "expected comma or brace" );
				MakeDefault();
				return false;
			}

		} else {
			src.Warning( "unknown token '%s'", token.c_str() );
			MakeDefault();
			return false;
		}
	}

	// [EN] Duplicate the first value at the end: values[N] == values[0], so interval N-1 wraps smoothly to 0.
	// [RU] Дублируем первое значение в конце: values[N] == values[0], поэтому интервал N-1 плавно переходит в 0.
	// copy the 0 element to the end, so lerping doesn't
	// need to worry about the wrap case
	float val = values[0];		// template bug requires this to not be in the Append()?
	values.Append( val );

	return true;
}
