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
#ifndef __STRLIST_H__
#define __STRLIST_H__

/*
===============================================================================

	idStrList

===============================================================================
*/

/*
===============================================================================

	[EN] Typedefs and specialized helpers for lists of idStr strings and string pointers.
	     idStrList owns idStr objects by value; idStrPtrList stores raw idStr* pointers and
	     does not manage the lifetime of the pointed-to strings.

	[RU] Псевдонимы типов и специализированные помощники для списков строк idStr и
	     указателей на строки. idStrList хранит объекты idStr по значению; idStrPtrList
	     хранит сырые указатели idStr* и не управляет временем жизни строк по этим указателям.

===============================================================================
*/

// [EN] Dynamic list of idStr objects stored by value (copying the list copies strings).
// [RU] Динамический список объектов idStr, хранимых по значению (копирование списка копирует строки).
typedef idList<idStr> idStrList;
// [EN] Dynamic list of idStr pointers; ownership of the pointed-to strings is external.
// [RU] Динамический список указателей idStr; владение строками по указателям остаётся внешним.
typedef idList<idStr*> idStrPtrList;
// [EN] Convenience alias for a pointer to idStr.
// [RU] Удобный псевдоним для указателя на idStr.
typedef idStr *idStrPtr;

/*
================
idListSortCompare<idStrPtr>

Compares two pointers to strings. Used to sort a list of string pointers alphabetically in idList<idStr>::Sort.
================
*/
/*
[EN] idListSortCompare<idStrPtr>
     Translation of the original comment: compares two pointers to strings; used to sort a
     list of string pointers alphabetically via idList<idStrPtr>::Sort (the original comment
     names idList<idStr>::Sort). Calls idStr::Icmp on the pointed-to strings, so ordering is
     case-insensitive lexicographical.
[RU] idListSortCompare<idStrPtr>
     Перевод оригинального комментария: сравнивает два указателя на строки; используется для
     алфавитной сортировки списка указателей на строки через idList<idStrPtr>::Sort (в
     оригинальном комментарии указан idList<idStr>::Sort). Вызывает idStr::Icmp для строк по
     указателям, поэтому порядок — регистронезависимый лексикографический.
[EN] @tparam (specialization) No template parameters; operates on idStrPtr elements.
[RU] @tparam (специализация) Параметров шаблона нет; работает с элементами idStrPtr.
[EN] @param a Pointer to the left element being compared (element type is idStrPtr = idStr*).
[RU] @param a Указатель на левый сравниваемый элемент (тип элемента — idStrPtr = idStr*).
[EN] @param b Pointer to the right element being compared (element type is idStrPtr = idStr*).
[RU] @param b Указатель на правый сравниваемый элемент (тип элемента — idStrPtr = idStr*).
[EN] @return Negative, zero, or positive integer from (*a)->Icmp(**b).
[RU] @return Отрицательное, нулевое или положительное целое из (*a)->Icmp(**b).
*/
template<>
ID_INLINE int idListSortCompare<idStrPtr>( const idStrPtr *a, const idStrPtr *b ) {
	// [EN] Compare the pointed-to strings case-insensitively; pointers themselves are not modified.
	// [RU] Сравниваем строки по указателям без учёта регистра; сами указатели не изменяются.
	return ( *a )->Icmp( **b );
}

/*
================
idStrList::Sort

Sorts the list of strings alphabetically. Creates a list of pointers to the actual strings and sorts the
pointer list. Then copies the strings into another list using the ordered list of pointers.
================
*/
/*
[EN] idStrList::Sort
     Translation of the original comment: sorts the list of strings alphabetically, creates a
     list of pointers to the actual strings and sorts the pointer list, then copies the strings
     into another list using the ordered list of pointers.
     Implementation notes: the `compare` parameter is ignored by this specialization; sorting
     uses pointerList.Sort() with the idListSortCompare<idStrPtr> specialization (case-insensitive
     idStr::Icmp order). The sorted strings are deep-copied into `other` (idStr assignment copies
     string buffers), `other` gets this list's granularity, and Swap exchanges the buffers.
[RU] idStrList::Sort
     Перевод оригинального комментария: сортирует список строк по алфавиту, создаёт список
     указателей на реальные строки и сортирует этот список указателей, затем копирует строки
     в другой список в порядке отсортированных указателей.
     Особенности реализации: параметр `compare` в этой специализации игнорируется; сортировка
     идёт через pointerList.Sort() с использованием специализации idListSortCompare<idStrPtr>
     (регистронезависимый порядок idStr::Icmp). Отсортированные строки глубоко копируются в
     `other` (присваивание idStr копирует буферы строк), `other` получает granularity этого
     списка, а Swap меняет буферы местами.
[EN] @param compare Unused comparator parameter (kept for signature compatibility with idList::Sort); sorting always uses the default pointer comparator.
[RU] @param compare Неиспользуемый параметр-компаратор (сохранён для совместимости сигнатуры с idList::Sort); сортировка всегда использует компаратор указателей по умолчанию.
[EN] @return Nothing (void). / [RU] @return Ничего (void).
*/
template<>
ID_INLINE void idStrList::Sort( cmp_t *compare ) {
	// [EN] Loop index for copying elements between lists.
	// [RU] Индекс цикла для копирования элементов между списками.
	int i;

	// [EN] Nothing to sort for an empty list.
	// [RU] Для пустого списка сортировать нечего.
	if ( !num ) {
		return;
	}

	// [EN] Temporary list that will receive the sorted deep copies of the strings.
	// [RU] Временный список, который получит отсортированные глубокие копии строк.
	idList<idStr>		other;
	// [EN] Temporary list of non-owning pointers to this list's elements, sorted by Icmp.
	// [RU] Временный список невладеющих указателей на элементы этого списка, сортируемый по Icmp.
	idList<idStrPtr>	pointerList;

	// [EN] Allocate space for one pointer per string.
	// [RU] Выделяем место для одного указателя на каждую строку.
	pointerList.SetNum( num );
	for( i = 0; i < num; i++ ) {
		// [EN] Store pointer to element i (element type is idStr*).
		// [RU] Сохраняем указатель на элемент i (тип элемента — idStr*).
		pointerList[ i ] = &( *this )[ i ];
	}

	// [EN] Sort pointers using the default comparator (idListSortCompare<idStrPtr>).
	// [RU] Сортируем указатели компаратором по умолчанию (idListSortCompare<idStrPtr>).
	pointerList.Sort();

	// [EN] Prepare the destination list with the same element count and growth granularity.
	// [RU] Подготавливаем список-приёмник с тем же числом элементов и шагом роста.
	other.SetNum( num );
	other.SetGranularity( granularity );
	for( i = 0; i < other.Num(); i++ ) {
		// [EN] Deep-copy the string from the sorted pointer order into the destination list.
		// [RU] Глубоко копируем строку в порядке отсортированных указателей в список-приёмник.
		other[ i ] = *pointerList[ i ];
	}

	// [EN] Swap buffers so *this holds the sorted list; `other` destroys the old contents.
	// [RU] Меняем буферы местами: *this получает отсортированный список, `other` уничтожает старые данные.
	this->Swap( other );
}

/*
================
idStrList::SortSubSection

Sorts a subsection of the list of strings alphabetically.
================
*/
/*
[EN] idStrList::SortSubSection
     Translation of the original comment: sorts a subsection of the list of strings
     alphabetically. The inclusive index range [startIndex, endIndex] is clamped to valid
     bounds; if the list is empty or the range has fewer than two elements, nothing happens.
     Implementation notes: `compare` is ignored; the subsection is copied into temporary
     list `other`, pointers into `other` are sorted with the default idListSortCompare<idStrPtr>
     comparator (case-insensitive idStr::Icmp), and the strings are copied back into their
     sorted positions in *this. Elements outside the subsection are untouched.
[RU] idStrList::SortSubSection
     Перевод оригинального комментария: сортирует подраздел списка строк по алфавиту.
     Включающий диапазон индексов [startIndex, endIndex] приводится к допустимым границам;
     если список пуст или в диапазоне меньше двух элементов, ничего не происходит.
     Особенности реализации: `compare` игнорируется; подраздел копируется во временный список
     `other`, указатели на элементы `other` сортируются компаратором по умолчанию
     idListSortCompare<idStrPtr> (регистронезависимый idStr::Icmp), после чего строки
     копируются обратно в отсортированные позиции *this. Элементы вне подраздела не меняются.
[EN] @param startIndex Inclusive start index of the subsection; negative values are clamped to 0.
[RU] @param startIndex Включающий начальный индекс подраздела; отрицательные значения заменяются на 0.
[EN] @param endIndex Inclusive end index of the subsection; values >= num are clamped to num - 1.
[RU] @param endIndex Включающий конечный индекс подраздела; значения >= num заменяются на num - 1.
[EN] @param compare Unused comparator parameter (retained for signature compatibility); sorting uses the default pointer comparator.
[RU] @param compare Неиспользуемый параметр-компаратор (сохранён для совместимости сигнатуры); сортировка использует компаратор указателей по умолчанию.
[EN] @return Nothing (void). / [RU] @return Ничего (void).
*/
template<>
ID_INLINE void idStrList::SortSubSection( int startIndex, int endIndex, cmp_t *compare ) {
	// [EN] i — loop index; s — number of elements in the clamped subsection.
	// [RU] i — индекс цикла; s — количество элементов в приведённом к границам подразделе.
	int i, s;

	// [EN] Nothing to sort for an empty list.
	// [RU] Для пустого списка сортировать нечего.
	if ( !num ) {
		return;
	}
	// [EN] Clamp the start index to the first valid element.
	// [RU] Приводим начальный индекс к первому допустимому элементу.
	if ( startIndex < 0 ) {
		startIndex = 0;
	}
	// [EN] Clamp the end index to the last valid element.
	// [RU] Приводим конечный индекс к последнему допустимому элементу.
	if ( endIndex >= num ) {
		endIndex = num - 1;
	}
	// [EN] Empty or single-element range needs no sorting.
	// [RU] Пустой диапазон или диапазон из одного элемента сортировать не нужно.
	if ( startIndex >= endIndex ) {
		return;
	}

	// [EN] Temporary list holding copies of the subsection strings.
	// [RU] Временный список с копиями строк подраздела.
	idList<idStr>		other;
	// [EN] Temporary list of pointers into `other`, sorted by case-insensitive Icmp.
	// [RU] Временный список указателей на элементы `other`, сортируемый регистронезависимым Icmp.
	idList<idStrPtr>	pointerList;

	// [EN] Number of elements in the inclusive subsection.
	// [RU] Количество элементов во включающем подразделе.
	s = endIndex - startIndex + 1;
	// [EN] Allocate both temporary lists for s elements.
	// [RU] Выделяем место в обоих временных списках под s элементов.
	other.SetNum( s );
	pointerList.SetNum( s );
	for( i = 0; i < s; i++ ) {
		// [EN] Copy string i of the subsection into `other` and remember its address.
		// [RU] Копируем строку i подраздела в `other` и запоминаем её адрес.
		other[ i ] = ( *this )[ startIndex + i ];
		pointerList[ i ] = &other[ i ];
	}

	// [EN] Sort pointers into `other` (default pointer comparator).
	// [RU] Сортируем указатели на элементы `other` (компаратор указателей по умолчанию).
	pointerList.Sort();

	for( i = 0; i < s; i++ ) {
		// [EN] Write sorted strings back into this list's subsection.
		// [RU] Записываем отсортированные строки обратно в подраздел этого списка.
		(*this)[ startIndex + i ] = *pointerList[ i ];
	}
}

/*
================
idStrList::Size
================
*/
/*
[EN] idStrList::Size
     Returns the total memory size of this list: sizeof(idStrList) plus Size() of every
     contained idStr (each idStr::Size includes its object size and allocated buffer).
     Note: the list's own element-buffer allocation is not added by this formula.
[RU] idStrList::Size
     Возвращает общий размер памяти этого списка: sizeof(idStrList) плюс Size() каждой
     содержащейся строки idStr (idStr::Size включает размер объекта и выделенного буфера).
     Примечание: собственный буфер массива элементов списка эта формула не учитывает.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Total size in bytes.
[RU] @return Общий размер в байтах.
*/
template<>
ID_INLINE size_t idStrList::Size( void ) const {
	// [EN] Accumulated byte size, starting with the list object itself.
	// [RU] Накопленный размер в байтах, начиная с самого объекта списка.
	size_t s;
	// [EN] Loop index over the strings.
	// [RU] Индекс цикла по строкам.
	int i;

	s = sizeof( *this );
	for( i = 0; i < Num(); i++ ) {
		// [EN] Add the size of each string (object + allocated string memory).
		// [RU] Добавляем размер каждой строки (объект + выделенная память строки).
		s += ( *this )[ i ].Size();
	}

	return s;
}

/*
===============================================================================

	idStrList path sorting

	[RU] Сортировка путей idStrList

===============================================================================
*/

/*
================
idListSortComparePaths

Compares two pointers to strings. Used to sort a list of string pointers alphabetically in idList<idStr>::Sort.
================
*/
/*
[EN] idListSortComparePaths
     Translation of the original comment: compares two pointers to strings; used to sort a
     list of string pointers alphabetically (the original comment mentions idList<idStr>::Sort).
     Calls idStr::IcmpPath, which compares paths case-insensitively, treats '\\' and '/' as
     equivalent separators, and orders directories before files when one path has a folder
     separator where the other ends. The template parameter is named idStrPtr (shadowing the
     global typedef) and represents the pointer-like element type; in practice idStr*.
[RU] idListSortComparePaths
     Перевод оригинального комментария: сравнивает два указателя на строки; используется для
     алфавитной сортировки списка указателей на строки (в оригинале упомянут idList<idStr>::Sort).
     Вызывает idStr::IcmpPath, который сравнивает пути без учёта регистра, считает '\\' и '/'
     эквивалентными разделителями и ставит каталоги перед файлами, когда в одном пути есть
     разделитель каталога там, где другой путь заканчивается. Параметр шаблона назван idStrPtr
     (затеняет глобальный typedef) и обозначает тип элемента-указателя; на практике это idStr*.
[EN] @tparam idStrPtr Pointer-like element type (normally idStr*); must support operator-> to a type with IcmpPath(const char*).
[RU] @tparam idStrPtr Тип элемента-указателя (обычно idStr*); должен поддерживать operator-> к типу с IcmpPath(const char*).
[EN] @param a Pointer to the left element being compared (the element itself is a string pointer).
[RU] @param a Указатель на левый сравниваемый элемент (сам элемент — указатель на строку).
[EN] @param b Pointer to the right element being compared (the element itself is a string pointer).
[RU] @param b Указатель на правый сравниваемый элемент (сам элемент — указатель на строку).
[EN] @return Negative, zero, or positive integer from (*a)->IcmpPath(**b).
[RU] @return Отрицательное, нулевое или положительное целое из (*a)->IcmpPath(**b).
*/
template<class idStrPtr>
ID_INLINE int idListSortComparePaths( const idStrPtr *a, const idStrPtr *b ) {
	// [EN] Compare the pointed-to path strings with path rules (case-insensitive, folders first).
	// [RU] Сравниваем строки путей по правилам путей (без учёта регистра, каталоги раньше файлов).
	return ( *a )->IcmpPath( **b );
}

/*
================
idStrListSortPaths

Sorts the list of path strings alphabetically and makes sure folders come first.
================
*/
/*
[EN] idStrListSortPaths
     Translation of the original comment: sorts the list of path strings alphabetically and
     makes sure folders come first. Implementation: builds a temporary list of pointers to
     `list` elements, sorts it with idListSortComparePaths<idStrPtr> (idStr::IcmpPath rules),
     deep-copies the strings in sorted order into `other` with the same granularity as `list`,
     then swaps `other` into `list`. Does nothing for an empty list.
[RU] idStrListSortPaths
     Перевод оригинального комментария: сортирует список строк-путей по алфавиту и гарантирует,
     что каталоги идут первыми. Реализация: создаёт временный список указателей на элементы
     `list`, сортирует его через idListSortComparePaths<idStrPtr> (правила idStr::IcmpPath),
     глубоко копирует строки в отсортированном порядке в `other` с той же granularity, что у
     `list`, затем меняет `other` и `list` местами. Для пустого списка ничего не делает.
[EN] @param list Reference to the idStrList of path strings to sort in place.
[RU] @param list Ссылка на idStrList строк-путей для сортировки на месте.
[EN] @return Nothing (void). / [RU] @return Ничего (void).
*/
ID_INLINE void idStrListSortPaths( idStrList &list ) {
	// [EN] Loop index for filling the pointer list and copying sorted strings.
	// [RU] Индекс цикла для заполнения списка указателей и копирования отсортированных строк.
	int i;

	// [EN] Nothing to sort for an empty list.
	// [RU] Для пустого списка сортировать нечего.
	if ( !list.Num() ) {
		return;
	}

	// [EN] Temporary list that will receive the sorted deep copies of the path strings.
	// [RU] Временный список, который получит отсортированные глубокие копии строк-путей.
	idList<idStr>		other;
	// [EN] Temporary list of non-owning pointers to elements of `list`.
	// [RU] Временный список невладеющих указателей на элементы `list`.
	idList<idStrPtr>	pointerList;

	// [EN] Allocate one pointer per element of `list`.
	// [RU] Выделяем по одному указателю на каждый элемент `list`.
	pointerList.SetNum( list.Num() );
	for( i = 0; i < list.Num(); i++ ) {
		// [EN] Point at element i of the input list.
		// [RU] Указываем на элемент i входного списка.
		pointerList[ i ] = &list[ i ];
	}

	// [EN] Sort pointers using the path comparator (folders first, case-insensitive).
	// [RU] Сортируем указатели компаратором путей (каталоги первыми, без учёта регистра).
	pointerList.Sort( idListSortComparePaths<idStrPtr> );

	// [EN] Prepare the destination list and preserve source granularity.
	// [RU] Подготавливаем список-приёмник и сохраняем granularity исходного списка.
	other.SetNum( list.Num() );
	other.SetGranularity( list.GetGranularity() );
	for( i = 0; i < other.Num(); i++ ) {
		// [EN] Deep-copy each path string in sorted pointer order.
		// [RU] Глубоко копируем каждую строку-путь в порядке отсортированных указателей.
		other[ i ] = *pointerList[ i ];
	}

	// [EN] Swap buffers so `list` holds the sorted result.
	// [RU] Меняем буферы местами, чтобы `list` получил отсортированный результат.
	list.Swap( other );
}

#endif /* !__STRLIST_H__ */
