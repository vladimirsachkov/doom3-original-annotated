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

// [EN] Include guard: prevents this header from being included more than once.
// [RU] Защита от повторного включения: не даёт подключить заголовок более одного раза.
#ifndef __BINSEARCH_H__
#define __BINSEARCH_H__

/*
===============================================================================

	Binary Search templates

	The array elements have to be ordered in increasing order.

	[RU] Шаблоны двоичного поиска.

	[RU] Элементы массива должны быть упорядочены по возрастанию.

	[EN] All functions below are header-only templates that perform binary search over a
	     contiguous array of `arraySize` elements sorted in ascending order under the same
	     comparison operator used by the function. They do not bounds-check `array` and run
	     in O(log arraySize) time. They return an integer index, not a pointer/iterator.
	     idBinSearch_Less / idBinSearch_LessEqual return an index clamped to 0 when no element
	     satisfies the predicate (including an empty array), whereas idBinSearch_Greater /
	     idBinSearch_GreaterEqual return arraySize when no element satisfies the predicate.

	[RU] Все функции ниже — шаблоны, определённые в заголовке и выполняющие двоичный поиск в
	     непрерывном массиве из `arraySize` элементов, отсортированном по возрастанию относительно
	     того же оператора сравнения, который использует функция. Функции не проверяют границы
	     массива `array` и работают за O(log arraySize). Возвращается целочисленный индекс, а не
	     указатель/итератор. idBinSearch_Less и idBinSearch_LessEqual возвращают индекс,
	     прижатый к 0, если ни один элемент не удовлетворяет условию (включая пустой массив),
	     тогда как idBinSearch_Greater и idBinSearch_GreaterEqual возвращают arraySize, если
	     ни один элемент не удовлетворяет условию.

===============================================================================
*/

/*
====================
idBinSearch_GreaterEqual

	Finds the last array element which is smaller than the given value.
====================
*/
/*
[EN] idBinSearch_Less (the original comment above is titled idBinSearch_GreaterEqual by mistake;
     the function defined here is idBinSearch_Less).
     Original description: finds the last array element which is smaller than the given value.
     Actual semantics: performs a binary search over an ascending-sorted array and returns the
     index of the last element strictly less than `value`; if no element is less than `value`
     (including for an empty array), it returns 0. Runs in O(log arraySize) time.
[RU] idBinSearch_Less (в оригинальном комментарии выше по ошибке указан заголовок
     idBinSearch_GreaterEqual; здесь определена именно idBinSearch_Less).
     Перевод оригинального описания: находит последний элемент массива, который меньше заданного
     значения. Фактическая семантика: двоичный поиск в массиве, отсортированном по возрастанию;
     возвращает индекс последнего элемента, строго меньшего `value`; если таких элементов нет
     (включая пустой массив), возвращает 0. Сложность — O(log arraySize).
[EN] @tparam type Element type; must support operator< with `value` and be ordered ascending in `array`.
[RU] @tparam type Тип элемента; должен поддерживать operator< с `value`, а массив `array` должен быть отсортирован по возрастанию.
[EN] @param array Pointer to the first element of the ascending-sorted array; must contain at least arraySize elements when arraySize > 0 (no bounds checking is done).
[RU] @param array Указатель на первый элемент массива, отсортированного по возрастанию; при arraySize > 0 должен содержать не менее arraySize элементов (границы не проверяются).
[EN] @param arraySize Number of elements in `array`; expected to be non-negative.
[RU] @param arraySize Количество элементов в `array`; предполагается неотрицательным.
[EN] @param value Value to compare array elements against.
[RU] @param value Значение, с которым сравниваются элементы массива.
[EN] @return Index in [0, arraySize - 1] of the last element < value, or 0 if no such element exists (also 0 for an empty array).
[RU] @return Индекс в диапазоне [0, arraySize - 1] последнего элемента < value либо 0, если такого элемента нет (а также 0 для пустого массива).
*/
template< class type >
ID_INLINE int idBinSearch_Less( const type *array, const int arraySize, const type &value ) {
	// [EN] Remaining length of the search window; starts as the whole array and shrinks each step.
	// [RU] Оставшаяся длина окна поиска; изначально равна размеру массива и уменьшается на каждом шаге.
	int len = arraySize;
	// [EN] Probe offset (half of len); also used as the loop condition (mid > 0).
	// [RU] Смещение пробы (половина len); одновременно используется как условие цикла (mid > 0).
	int mid = len;
	// [EN] Candidate result index: advanced by mid whenever the probed element is < value.
	// [RU] Индекс-кандидат результата: увеличивается на mid, когда проверяемый элемент < value.
	int offset = 0;
	while( mid > 0 ) {
		// [EN] Probe the middle of the remaining window.
		// [RU] Проверяем середину оставшегося окна.
		mid = len >> 1;
		if ( array[offset+mid] < value ) {
			// [EN] Element at offset+mid is < value, so advance the candidate index.
			// [RU] Элемент offset+mid меньше value, поэтому сдвигаем индекс-кандидат.
			offset += mid;
		}
		// [EN] Shrink the window by the probed half.
		// [RU] Уменьшаем окно на проверенную половину.
		len -= mid;
	}
	return offset;
}

/*
====================
idBinSearch_GreaterEqual

	Finds the last array element which is smaller than or equal to the given value.
====================
*/
/*
[EN] idBinSearch_LessEqual (the original comment above is titled idBinSearch_GreaterEqual by mistake;
     the function defined here is idBinSearch_LessEqual).
     Original description: finds the last array element which is smaller than or equal to the
     given value. Actual semantics: returns the index of the last element <= `value` in an
     ascending-sorted array; if no element is <= `value` (including an empty array), returns 0.
     Runs in O(log arraySize) time.
[RU] idBinSearch_LessEqual (в оригинальном комментарии выше по ошибке указан заголовок
     idBinSearch_GreaterEqual; здесь определена именно idBinSearch_LessEqual).
     Перевод оригинального описания: находит последний элемент массива, который меньше или равен
     заданному значению. Фактическая семантика: возвращает индекс последнего элемента <= `value`
     в массиве, отсортированном по возрастанию; если таких элементов нет (включая пустой массив),
     возвращает 0. Сложность — O(log arraySize).
[EN] @tparam type Element type; must support operator<= with `value` and be ordered ascending in `array`.
[RU] @tparam type Тип элемента; должен поддерживать operator<= с `value`, а массив `array` должен быть отсортирован по возрастанию.
[EN] @param array Pointer to the first element of the ascending-sorted array; must contain at least arraySize elements when arraySize > 0 (no bounds checking is done).
[RU] @param array Указатель на первый элемент массива, отсортированного по возрастанию; при arraySize > 0 должен содержать не менее arraySize элементов (границы не проверяются).
[EN] @param arraySize Number of elements in `array`; expected to be non-negative.
[RU] @param arraySize Количество элементов в `array`; предполагается неотрицательным.
[EN] @param value Value to compare array elements against.
[RU] @param value Значение, с которым сравниваются элементы массива.
[EN] @return Index in [0, arraySize - 1] of the last element <= value, or 0 if no such element exists (also 0 for an empty array).
[RU] @return Индекс в диапазоне [0, arraySize - 1] последнего элемента <= value либо 0, если такого элемента нет (а также 0 для пустого массива).
*/
template< class type >
ID_INLINE int idBinSearch_LessEqual( const type *array, const int arraySize, const type &value ) {
	// [EN] Remaining length of the search window; starts as the whole array and shrinks each step.
	// [RU] Оставшаяся длина окна поиска; изначально равна размеру массива и уменьшается на каждом шаге.
	int len = arraySize;
	// [EN] Probe offset (half of len); also used as the loop condition (mid > 0).
	// [RU] Смещение пробы (половина len); одновременно используется как условие цикла (mid > 0).
	int mid = len;
	// [EN] Candidate result index: advanced by mid whenever the probed element is <= value.
	// [RU] Индекс-кандидат результата: увеличивается на mid, когда проверяемый элемент <= value.
	int offset = 0;
	while( mid > 0 ) {
		// [EN] Probe the middle of the remaining window.
		// [RU] Проверяем середину оставшегося окна.
		mid = len >> 1;
		if ( array[offset+mid] <= value ) {
			// [EN] Element at offset+mid is <= value, so advance the candidate index.
			// [RU] Элемент offset+mid меньше или равен value, поэтому сдвигаем индекс-кандидат.
			offset += mid;
		}
		// [EN] Shrink the window by the probed half.
		// [RU] Уменьшаем окно на проверенную половину.
		len -= mid;
	}
	return offset;
}

/*
====================
idBinSearch_Greater

	Finds the first array element which is greater than the given value.
====================
*/
/*
[EN] idBinSearch_Greater
     Original description: finds the first array element which is greater than the given value.
     Actual semantics: binary-searches an ascending-sorted array and returns the index of the
     first element strictly greater than `value`, or arraySize if no such element exists
     (also 0 for an empty array, since arraySize is 0). Runs in O(log arraySize) time.
[RU] idBinSearch_Greater
     Перевод оригинального описания: находит первый элемент массива, который больше заданного
     значения. Фактическая семантика: двоичный поиск в массиве, отсортированном по возрастанию;
     возвращает индекс первого элемента, строго большего `value`, либо arraySize, если такого
     элемента нет (для пустого массива также 0, так как arraySize равно 0). Сложность — O(log arraySize).
[EN] @tparam type Element type; must support operator> with `value` and be ordered ascending in `array`.
[RU] @tparam type Тип элемента; должен поддерживать operator> с `value`, а массив `array` должен быть отсортирован по возрастанию.
[EN] @param array Pointer to the first element of the ascending-sorted array; must contain at least arraySize elements when arraySize > 0 (no bounds checking is done).
[RU] @param array Указатель на первый элемент массива, отсортированного по возрастанию; при arraySize > 0 должен содержать не менее arraySize элементов (границы не проверяются).
[EN] @param arraySize Number of elements in `array`; expected to be non-negative.
[RU] @param arraySize Количество элементов в `array`; предполагается неотрицательным.
[EN] @param value Value to compare array elements against.
[RU] @param value Значение, с которым сравниваются элементы массива.
[EN] @return Index in [0, arraySize] of the first element > value, or arraySize if none exists.
[RU] @return Индекс в диапазоне [0, arraySize] первого элемента > value либо arraySize, если такого элемента нет.
*/
template< class type >
ID_INLINE int idBinSearch_Greater( const type *array, const int arraySize, const type &value ) {
	// [EN] Remaining length of the search window; starts as the whole array and shrinks each step.
	// [RU] Оставшаяся длина окна поиска; изначально равна размеру массива и уменьшается на каждом шаге.
	int len = arraySize;
	// [EN] Probe offset (half of len); also used as the loop condition (mid > 0).
	// [RU] Смещение пробы (половина len); одновременно используется как условие цикла (mid > 0).
	int mid = len;
	// [EN] Candidate index: advanced by mid whenever the probed element is <= value.
	// [RU] Индекс-кандидат: увеличивается на mid, когда проверяемый элемент <= value.
	int offset = 0;
	// [EN] 0/1 correction bit added to offset at return: 0 if the probed element is > value, 1 otherwise.
	// [RU] Поправочный бит 0/1, прибавляемый к offset при возврате: 0, если проверяемый элемент > value, иначе 1.
	int res = 0;
	while( mid > 0 ) {
		// [EN] Probe the middle of the remaining window.
		// [RU] Проверяем середину оставшегося окна.
		mid = len >> 1;
		if ( array[offset+mid] > value ) {
			// [EN] First element > value is at or before offset+mid; keep offset and clear correction bit.
			// [RU] Первый элемент > value находится в позиции offset+mid или раньше; оставляем offset и сбрасываем бит коррекции.
			res = 0;
		} else {
			// [EN] Element at offset+mid is <= value, so the answer is after offset; advance and set correction bit.
			// [RU] Элемент offset+mid <= value, поэтому ответ правее offset; сдвигаемся и ставим бит коррекции.
			offset += mid;
			res = 1;
		}
		// [EN] Shrink the window by the probed half.
		// [RU] Уменьшаем окно на проверенную половину.
		len -= mid;
	}
	// [EN] offset + res is the first index whose element is > value (or arraySize if none).
	// [RU] offset + res — первый индекс, элемент которого > value (или arraySize, если такого нет).
	return offset+res;
}

/*
====================
idBinSearch_GreaterEqual

	Finds the first array element which is greater than or equal to the given value.
====================
*/
/*
[EN] idBinSearch_GreaterEqual
     Original description: finds the first array element which is greater than or equal to the
     given value. Binary-searches an ascending-sorted array and returns the index of the first
     element >= `value`, or arraySize if no such element exists (also 0 for an empty array,
     since arraySize is 0). Runs in O(log arraySize) time.
[RU] idBinSearch_GreaterEqual
     Перевод оригинального описания: находит первый элемент массива, который больше или равен
     заданному значению. Выполняет двоичный поиск в массиве, отсортированном по возрастанию,
     и возвращает индекс первого элемента >= `value`, либо arraySize, если такого элемента нет
     (для пустого массива также 0, так как arraySize равно 0). Сложность — O(log arraySize).
[EN] @tparam type Element type; must support operator>= with `value` and be ordered ascending in `array`.
[RU] @tparam type Тип элемента; должен поддерживать operator>= с `value`, а массив `array` должен быть отсортирован по возрастанию.
[EN] @param array Pointer to the first element of the ascending-sorted array; must contain at least arraySize elements when arraySize > 0 (no bounds checking is done).
[RU] @param array Указатель на первый элемент массива, отсортированного по возрастанию; при arraySize > 0 должен содержать не менее arraySize элементов (границы не проверяются).
[EN] @param arraySize Number of elements in `array`; expected to be non-negative.
[RU] @param arraySize Количество элементов в `array`; предполагается неотрицательным.
[EN] @param value Value to compare array elements against.
[RU] @param value Значение, с которым сравниваются элементы массива.
[EN] @return Index in [0, arraySize] of the first element >= value, or arraySize if none exists.
[RU] @return Индекс в диапазоне [0, arraySize] первого элемента >= value либо arraySize, если такого элемента нет.
*/
template< class type >
ID_INLINE int idBinSearch_GreaterEqual( const type *array, const int arraySize, const type &value ) {
	// [EN] Remaining length of the search window; starts as the whole array and shrinks each step.
	// [RU] Оставшаяся длина окна поиска; изначально равна размеру массива и уменьшается на каждом шаге.
	int len = arraySize;
	// [EN] Probe offset (half of len); also used as the loop condition (mid > 0).
	// [RU] Смещение пробы (половина len); одновременно используется как условие цикла (mid > 0).
	int mid = len;
	// [EN] Candidate index: advanced by mid whenever the probed element is < value.
	// [RU] Индекс-кандидат: увеличивается на mid, когда проверяемый элемент < value.
	int offset = 0;
	// [EN] 0/1 correction bit added to offset at return: 0 if the probed element is >= value, 1 otherwise.
	// [RU] Поправочный бит 0/1, прибавляемый к offset при возврате: 0, если проверяемый элемент >= value, иначе 1.
	int res = 0;
	while( mid > 0 ) {
		// [EN] Probe the middle of the remaining window.
		// [RU] Проверяем середину оставшегося окна.
		mid = len >> 1;
		if ( array[offset+mid] >= value ) {
			// [EN] First element >= value is at or before offset+mid; keep offset and clear correction bit.
			// [RU] Первый элемент >= value находится в позиции offset+mid или раньше; оставляем offset и сбрасываем бит коррекции.
			res = 0;
		} else {
			// [EN] Element at offset+mid is < value, so the answer is after offset; advance and set correction bit.
			// [RU] Элемент offset+mid < value, поэтому ответ правее offset; сдвигаемся и ставим бит коррекции.
			offset += mid;
			res = 1;
		}
		// [EN] Shrink the window by the probed half.
		// [RU] Уменьшаем окно на проверенную половину.
		len -= mid;
	}
	// [EN] offset + res is the first index whose element is >= value (or arraySize if none).
	// [RU] offset + res — первый индекс, элемент которого >= value (или arraySize, если такого нет).
	return offset+res;
}

#endif /* !__BINSEARCH_H__ */
