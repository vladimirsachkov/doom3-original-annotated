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

#ifndef __DECLTABLE_H__
#define __DECLTABLE_H__

/*
===============================================================================

	tables are used to map a floating point input value to a floating point
	output value, with optional wrap / clamp and interpolation

===============================================================================
*/

/*
====================
[EN] idDeclTable: a "table" declaration - a 1D curve that maps an input number to an
     output number by linear interpolation between listed values. Declared in text
     files with the keyword "table" (registered by DeclManager::Init; console commands
     listTables / printTable). Example syntax:
         table myCurve {
             snap          // optional: no interpolation, take the nearest lower value
             clamp         // optional: limit input to 0..1 instead of wrapping around
             { 0, 10, 4, 0 }   // values; the first value is duplicated automatically at the end
         }
     Without "clamp" the input wraps around modulo 1 (periodic curve); with "clamp" the
     input 0..1 is stretched over the values and clamped outside. Used for effects such
     as fade curves, particle parameters, damage falloff.
[RU] idDeclTable: декларация "table" — одномерная кривая, переводящая входное число в
     выходное линейной интерполяцией между перечисленными значениями. Объявляется в
     текстовых файлах ключевым словом "table" (регистрируется в DeclManager::Init;
     консольные команды listTables / printTable). Пример синтаксиса:
         table myCurve {
             snap          // необязательно: без интерполяции, брать ближайшее нижнее значение
             clamp         // необязательно: ограничить вход 0..1 вместо зацикливания
             { 0, 10, 4, 0 }   // значения; первое значение автоматически дублируется в конце
         }
     Без "clamp" вход зацикливается по модулю 1 (периодическая кривая); с "clamp" вход
     0..1 растягивается на все значения и обрезается за пределами. Используется для
     кривых затухания, параметров частиц, спада урона и т. п.
====================
*/
class idDeclTable : public idDecl {
public:
/*
====================
[EN] Size: memory used by the table in bytes (object plus allocated value array).
[RU] Size: память, занятая таблицей в байтах (объект плюс выделенный массив значений).
@return [EN] Size in bytes. [RU] Размер в байтах.
====================
*/
	virtual size_t			Size( void ) const;
/*
====================
[EN] DefaultDefinition: text used when the table is missing or failed to parse - "{ { 0 } }" (a single zero value; lookups on it return 1.0f).
[RU] DefaultDefinition: текст по умолчанию для отсутствующей или не разобранной таблицы — "{ { 0 } }" (одно значение 0; поиск по ней возвращает 1.0f).
@return [EN] Pointer to the constant default text. [RU] Указатель на константный текст по умолчанию.
====================
*/
	virtual const char *	DefaultDefinition( void ) const;
/*
====================
[EN] Parse: parses the table body: optional keywords snap/clamp and a brace-enclosed comma-separated list of floats. On any syntax error it calls MakeDefault() and returns false. After a successful parse the first value is appended once more at the end so interpolation across the end of the curve is seamless.
[RU] Parse: разбирает тело таблицы: необязательные слова snap/clamp и список дробных чисел в фигурных скобках через запятую. При любой синтаксической ошибке вызывает MakeDefault() и возвращает false. После успешного разбора первое значение ещё раз дописывается в конец, чтобы интерполяция через конец кривой была бесшовной.
@param text [EN] Declaration body text. [RU] Текст тела декларации.
@param textLength [EN] Length of text in characters. [RU] Длина текста в символах.
@return [EN] True on success, false if the decl was defaulted. [RU] true при успехе, false если декларация заменена умолчанием.
====================
*/
	virtual bool			Parse( const char *text, const int textLength );
/*
====================
[EN] FreeData: resets snap and clamp to false and clears the value list.
[RU] FreeData: сбрасывает snap и clamp в false и очищает список значений.
====================
*/
	virtual void			FreeData( void );

/*
====================
[EN] TableLookup: maps the input index to the curve value. With clamp: index is scaled to the number of values, clamped at the first/last value and linearly interpolated (or snapped). Without clamp: index is scaled, negative values wrap around, the index is taken modulo the number of values and the result is interpolated between values[i] and values[i+1] (or snapped).
[RU] TableLookup: переводит входной индекс в значение кривой. С clamp: индекс масштабируется на число значений, обрезается по первому/последнему значению и линейно интерполируется (или берётся snap). Без clamp: индекс масштабируется, отрицательные значения зацикливаются, индекс берётся по модулю числа значений, результат интерполируется между values[i] и values[i+1] (или берётся snap).
@param index [EN] Input coordinate: 0..1 in clamp mode, arbitrary (wraps) otherwise. [RU] Входная координата: 0..1 в режиме clamp, иначе любая (зацикливается).
@return [EN] Interpolated output value. [RU] Интерполированное выходное значение.
====================
*/
	float					TableLookup( float index ) const;

private:
	// [EN] clamp: true = limit input to 0..1 (no wrap); false = wrap input around modulo 1.
	// [RU] clamp: true — ограничивать вход 0..1 (без зацикливания); false — зацикливать вход по модулю 1.
	bool					clamp;
	// [EN] snap: true = nearest lower value without interpolation; false = linear interpolation.
	// [RU] snap: true — ближайшее нижнее значение без интерполяции; false — линейная интерполяция.
	bool					snap;
	// [EN] values: curve points; the last element is a copy of values[0] for seamless wrap.
	// [RU] values: точки кривой; последний элемент — копия values[0] для бесшовного перехода.
	idList<float>			values;
};

#endif /* !__DECLTABLE_H__ */
