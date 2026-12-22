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
#ifndef __HASHTABLE_H__
#define __HASHTABLE_H__

/*
===============================================================================

	General hash table. Slower than idHashIndex but it can also be used for
	linked lists and other data structures than just indexes or arrays.

	[RU] Обобщённая хеш-таблица. Медленнее, чем idHashIndex, но может также использоваться
	для связных списков и других структур данных, а не только для индексов или массивов.

	[EN] Implementation notes: separate chaining with a fixed-size bucket array `heads`
	(power-of-two `tablesize`, never resized after construction); keys are idStr compared
	case-sensitively with idStr::Cmp; nodes within each bucket are kept sorted by key.
	`Type` is stored by value in every node. The table does not own pointed-to objects
	unless DeleteContents() is called (which requires Type to be a pointer type).

	[RU] Особенности реализации: раздельное связывание с массивом корзин `heads` фиксированного
	размера (`tablesize` — степень двойки, размер никогда не меняется после создания); ключи —
	idStr, сравниваемые с учётом регистра через idStr::Cmp; узлы внутри корзины хранятся
	отсортированными по ключу. `Type` хранится по значению в каждом узле. Таблица не владеет
	объектами по указателям, если не вызван DeleteContents() (требует, чтобы Type был указателем).

===============================================================================
*/

/*
[EN] General-purpose chained hash table mapping string keys to values of type `Type`.
     The key is copied into an idStr in each node; the value is stored by value in the node.
     Keys are unique and compared case-sensitively (idStr::Cmp). Bucket array size is fixed
     at construction and must be a power of two, so chains grow as entries are added.
[RU] Обобщённая хеш-таблица со связыванием, отображающая строковые ключи в значения типа `Type`.
     Ключ копируется в idStr каждого узла; значение хранится в узле по значению.
     Ключи уникальны и сравниваются с учётом регистра (idStr::Cmp). Размер массива корзин
     фиксируется при создании и должен быть степенью двойки, поэтому при добавлении записей
     цепочки удлиняются.

[EN] @tparam Type Value type stored by value in each hash node. Must be copy-constructible
     and copy-assignable. For DeleteContents(), Type must be a pointer type because it calls
     `delete` on each stored value.
[RU] @tparam Type Тип значения, хранимого по значению в каждом узле таблицы. Должен
     поддерживать копирующий конструктор и копирующее присваивание. Для DeleteContents()
     Type должен быть указательным типом, так как функция вызывает `delete` для каждого значения.
*/
template< class Type >
class idHashTable {
public:
	// [EN] Constructs an empty hash table with `newtablesize` buckets (default 256).
	// [RU] Создаёт пустую хеш-таблицу с `newtablesize` корзинами (по умолчанию 256).
	// [EN] @param newtablesize Number of buckets; must be a positive power of two (asserted).
	// [RU] @param newtablesize Количество корзин; должно быть положительной степенью двойки (проверяется assert).
					idHashTable( int newtablesize = 256 );
	// [EN] Copy constructor: deep-copies all nodes, keys and values into a table of the same size.
	// [RU] Конструктор копирования: глубоко копирует все узлы, ключи и значения в таблицу того же размера.
	// [EN] @param map Source hash table to copy.
	// [RU] @param map Исходная хеш-таблица для копирования.
					idHashTable( const idHashTable<Type> &map );
	// [EN] Destructor: deletes all nodes (via Clear) and frees the bucket array; does not delete stored values.
	// [RU] Деструктор: удаляет все узлы (через Clear) и освобождает массив корзин; не удаляет хранимые значения.
	// [EN] Parameters: none. / [RU] Параметры: нет.
					~idHashTable( void );

					// returns total size of allocated memory
					// [RU] возвращает общий размер выделенной памяти (формула ниже считает размер указателей, а не самих узлов)
					// [EN] Parameters: none. / [RU] Параметры: нет.
					// [EN] @return sizeof(heads) * tablesize + sizeof(*heads) * numentries (see implementation note).
					// [RU] @return sizeof(heads) * tablesize + sizeof(*heads) * numentries (см. примечание в реализации).
	size_t			Allocated( void ) const;
					// returns total size of allocated memory including size of hash table type
					// [RU] возвращает общий размер выделенной памяти с учётом размера типа хеш-таблицы
					// [EN] Parameters: none. / [RU] Параметры: нет.
					// [EN] @return sizeof(idHashTable<Type>) + Allocated().
					// [RU] @return sizeof(idHashTable<Type>) + Allocated().
	size_t			Size( void ) const;

	// [EN] Inserts a new key/value pair or overwrites the value of an existing key.
	// [RU] Вставляет новую пару ключ/значение или перезаписывает значение существующего ключа.
	// [EN] @param key Null-terminated key string; copied into the node (matched case-sensitively).
	// [RU] @param key Строка-ключ, завершённая нулём; копируется в узел (сравнение с учётом регистра).
	// [EN] @param value Value to copy into the node (passed by non-const reference but not modified).
	// [RU] @param value Значение, копируемое в узел (передаётся по неконстантной ссылке, но не изменяется).
	// [EN] @return Nothing (void). / [RU] @return Ничего (void).
	void			Set( const char *key, Type &value );
	// [EN] Looks up a key and optionally returns a pointer to its stored value.
	// [RU] Ищет ключ и при желании возвращает указатель на хранимое значение.
	// [EN] @param key Null-terminated key string to find (matched case-sensitively).
	// [RU] @param key Искомая строка-ключ, завершённая нулём (сравнение с учётом регистра).
	// [EN] @param value Optional output pointer: on success receives address of the stored value, on failure receives NULL.
	// [RU] @param value Необязательный выходной указатель: при успехе получает адрес хранимого значения, при неудаче — NULL.
	// [EN] @return true if the key was found, false otherwise.
	// [RU] @return true, если ключ найден, иначе false.
	bool			Get( const char *key, Type **value = NULL ) const;
	// [EN] Removes the entry with the given key, if present, and deletes its node (not its value).
	// [RU] Удаляет запись с заданным ключом, если она есть, и уничтожает её узел (не значение).
	// [EN] @param key Null-terminated key string to remove.
	// [RU] @param key Строка-ключ, завершённая нулём, для удаления.
	// [EN] @return true if an entry was removed, false if the key was not found.
	// [RU] @return true, если запись удалена; false, если ключ не найден.
	bool			Remove( const char *key );

	// [EN] Deletes all nodes and empties all buckets, keeping the bucket array allocated and values untouched.
	// [RU] Удаляет все узлы и очищает все корзины, сохраняя выделенный массив корзин и не трогая значения.
	// [EN] Parameters: none. / [RU] Параметры: нет.
	// [EN] @return Nothing (void). / [RU] @return Ничего (void).
	void			Clear( void );
	// [EN] Deletes all stored values (`delete` on each Type) and all nodes, emptying the table.
	// [RU] Удаляет все хранимые значения (`delete` для каждого Type) и все узлы, очищая таблицу.
	// [EN] Parameters: none. / [RU] Параметры: нет.
	// [EN] @return Nothing (void). / [RU] @return Ничего (void).
	void			DeleteContents( void );

					// the entire contents can be itterated over, but note that the
					// exact index for a given element may change when new elements are added
					// [RU] по всем элементам можно итерироваться, но учтите, что
					// точный индекс данного элемента может измениться при добавлении новых элементов
	// [EN] Returns the number of key/value entries in the table.
	// [RU] Возвращает количество пар ключ/значение в таблице.
	// [EN] Parameters: none. / [RU] Параметры: нет.
	// [EN] @return Current value of numentries.
	// [RU] @return Текущее значение numentries.
	int				Num( void ) const;
	// [EN] Returns a pointer to the stored value at the given iteration index, or NULL if not found/invalid.
	// [RU] Возвращает указатель на хранимое значение по заданному индексу обхода или NULL, если не найдено/некорректно.
	// [EN] @param index Zero-based ordinal in bucket-order iteration; see implementation for bounds behavior.
	// [RU] @param index Порядковый номер (с нуля) при обходе по корзинам; см. реализацию о проверке границ.
	// [EN] @return Pointer to value, or NULL.
	// [RU] @return Указатель на значение или NULL.
	Type *			GetIndex( int index ) const;

	// [EN] Computes a heuristic hash spread score (100 = empty/balanced, lower = more skewed).
	// [RU] Вычисляет эвристическую оценку равномерности хеша (100 — пусто/равномерно, меньше — сильнее перекос).
	// [EN] Parameters: none. / [RU] Параметры: нет.
	// [EN] @return Integer spread score; see implementation for formula and conditional compilation.
	// [RU] @return Целочисленная оценка равномерности; формулу и условную компиляцию см. в реализации.
	int				GetSpread( void ) const;

private:
	/*
	[EN] Internal singly-linked hash node: owns a copied key string and a copied value, and
	     links to the next node in the same bucket chain (NULL at the end).
	[RU] Внутренний узел односвязной хеш-цепочки: хранит копию строки-ключа и копию значения
	     и ссылается на следующий узел в той же корзине (NULL в конце).
	*/
	struct hashnode_s {
		// [EN] Key string copied from Set/Get input (case-sensitive idStr).
		// [RU] Строка-ключ, скопированная из аргумента Set/Get (idStr с учётом регистра).
		idStr		key;
		// [EN] Value stored by value in this node.
		// [RU] Значение, хранимое в этом узле по значению.
		Type		value;
		// [EN] Next node in the same bucket chain, or NULL if this is the last node.
		// [RU] Следующий узел в той же цепочке корзины или NULL, если узел последний.
		hashnode_s *next;

		// [EN] Constructs a node from an idStr key, a copied value, and a next pointer.
		// [RU] Создаёт узел из ключа idStr, копии значения и указателя на следующий узел.
		// [EN] @param k Key string to copy into `key`.
		// [RU] @param k Строка-ключ для копирования в `key`.
		// [EN] @param v Value to copy into `value` (passed by value).
		// [RU] @param v Значение для копирования в `value` (передаётся по значению).
		// [EN] @param n Next node in the bucket chain (may be NULL).
		// [RU] @param n Следующий узел в цепочке корзины (может быть NULL).
		hashnode_s( const idStr &k, Type v, hashnode_s *n ) : key( k ), value( v ), next( n ) {};
		// [EN] Constructs a node from a C-string key, a copied value, and a next pointer.
		// [RU] Создаёт узел из ключа C-строки, копии значения и указателя на следующий узел.
		// [EN] @param k Null-terminated C-string key converted into `key` (idStr).
		// [RU] @param k Ключ в виде C-строки, завершённой нулём, преобразуемый в `key` (idStr).
		// [EN] @param v Value to copy into `value` (passed by value).
		// [RU] @param v Значение для копирования в `value` (передаётся по значению).
		// [EN] @param n Next node in the bucket chain (may be NULL).
		// [RU] @param n Следующий узел в цепочке корзины (может быть NULL).
		hashnode_s( const char *k, Type v, hashnode_s *n ) : key( k ), value( v ), next( n ) {};
	};

	// [EN] Array of `tablesize` bucket head pointers; each entry is the head of a chain or NULL.
	// [RU] Массив из `tablesize` указателей на головы корзин; каждый элемент — начало цепочки или NULL.
	hashnode_s **	heads;

	// [EN] Number of buckets in `heads`; positive power of two, fixed after construction.
	// [RU] Количество корзин в `heads`; положительная степень двойки, фиксируется при создании.
	int				tablesize;
	// [EN] Number of key/value entries (nodes) currently stored across all buckets.
	// [RU] Количество пар ключ/значение (узлов), хранящихся сейчас во всех корзинах.
	int				numentries;
	// [EN] Bitmask tablesize - 1 used to fold a hash into [0, tablesize - 1].
	// [RU] Битовая маска tablesize - 1 для приведения хеша к диапазону [0, tablesize - 1].
	int				tablesizemask;

	// [EN] Computes the bucket index for `key`: idStr::Hash(key) & tablesizemask.
	// [RU] Вычисляет индекс корзины для `key`: idStr::Hash(key) & tablesizemask.
	// [EN] @param key Null-terminated key string.
	// [RU] @param key Строка-ключ, завершённая нулём.
	// [EN] @return Bucket index in [0, tablesize - 1].
	// [RU] @return Индекс корзины в диапазоне [0, tablesize - 1].
	int				GetHash( const char *key ) const;
};

/*
================
idHashTable<Type>::idHashTable
================
*/
/*
[EN] idHashTable<Type>::idHashTable
     Constructs an empty hash table with `newtablesize` buckets. Asserts that newtablesize is a
     positive power of two, allocates the heads pointer array, zeroes it, sets numentries to 0
     and tablesizemask to tablesize - 1.
[RU] idHashTable<Type>::idHashTable
     Создаёт пустую хеш-таблицу с `newtablesize` корзинами. Проверяет assert'ом, что
     newtablesize — положительная степень двойки, выделяет массив указателей heads, обнуляет
     его, устанавливает numentries в 0 и tablesizemask в tablesize - 1.
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] @param newtablesize Number of buckets (default 256); must be a power of two greater than 0.
[RU] @param newtablesize Количество корзин (по умолчанию 256); должно быть степенью двойки больше 0.
[EN] @return Nothing (constructor).
[RU] @return Ничего (конструктор).
*/
template< class Type >
ID_INLINE idHashTable<Type>::idHashTable( int newtablesize ) {

	// [EN] Bucket count must be a power of two so tablesizemask works as a fast modulus mask.
	// [RU] Число корзин должно быть степенью двойки, чтобы tablesizemask работал как быстрая маска остатка.
	assert( idMath::IsPowerOfTwo( newtablesize ) );

	tablesize = newtablesize;
	// [EN] tablesize must be positive for the mask and array allocation.
	// [RU] tablesize должно быть положительным для маски и выделения массива.
	assert( tablesize > 0 );

	// [EN] Allocate bucket head pointer array and initialize all heads to NULL.
	// [RU] Выделяем массив указателей на головы корзин и инициализируем все головы NULL.
	heads = new hashnode_s *[ tablesize ];
	memset( heads, 0, sizeof( *heads ) * tablesize );

	// [EN] Table starts empty.
	// [RU] Таблица изначально пуста.
	numentries		= 0;

	// [EN] Mask for fast modulo by power-of-two tablesize.
	// [RU] Маска для быстрого взятия остатка по степени двойки tablesize.
	tablesizemask = tablesize - 1;
}

/*
================
idHashTable<Type>::idHashTable
================
*/
/*
[EN] idHashTable<Type>::idHashTable
     Copy constructor: creates a table with the same bucket count, entry count and mask as
     `map`, then deep-copies every bucket chain in the same order. Each new node copies the
     key idStr and value Type; the last copied node's next pointer remains NULL, and empty
     buckets become NULL.
[RU] idHashTable<Type>::idHashTable
     Конструктор копирования: создаёт таблицу с тем же числом корзин, числом записей и маской,
     что и `map`, затем глубоко копирует каждую цепочку корзины в том же порядке. Каждый новый
     узел копирует ключ idStr и значение Type; указатель next последнего скопированного узла
     остаётся NULL, пустые корзины становятся NULL.
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] @param map Source hash table to copy; must have tablesize > 0.
[RU] @param map Исходная хеш-таблица для копирования; должна иметь tablesize > 0.
[EN] @return Nothing (constructor).
[RU] @return Ничего (конструктор).
[EN] Complexity: O(tablesize + numentries).
[RU] Сложность: O(tablesize + numentries).
*/
template< class Type >
ID_INLINE idHashTable<Type>::idHashTable( const idHashTable<Type> &map ) {
	// [EN] i — bucket index; node — current source node in a chain;
	//      prev — address of the next-link slot where the copied node should be attached.
	// [RU] i — индекс корзины; node — текущий исходный узел в цепочке;
	//      prev — адрес слота ссылки next, куда нужно прикрепить скопированный узел.
	int			i;
	hashnode_s	*node;
	hashnode_s	**prev;

	// [EN] Source table must have a valid bucket count.
	// [RU] Исходная таблица должна иметь корректное число корзин.
	assert( map.tablesize > 0 );

	// [EN] Copy table geometry and allocate the bucket head array (filled below).
	// [RU] Копируем размеры таблицы и выделяем массив голов корзин (заполняется ниже).
	tablesize		= map.tablesize;
	heads			= new hashnode_s *[ tablesize ];
	numentries		= map.numentries;
	tablesizemask	= map.tablesizemask;

	for( i = 0; i < tablesize; i++ ) {
		// [EN] Empty source bucket stays NULL.
		// [RU] Пустая исходная корзина остаётся NULL.
		if ( !map.heads[ i ] ) {
			heads[ i ] = NULL;
			continue;
		}

		// [EN] Start building the copied chain at this bucket's head slot.
		// [RU] Начинаем строить копию цепочки со слота головы этой корзины.
		prev = &heads[ i ];
		for( node = map.heads[ i ]; node != NULL; node = node->next ) {
			// [EN] Copy node key/value with next = NULL; remember where its next link lives.
			// [RU] Копируем ключ/значение узла с next = NULL; запоминаем адрес его ссылки next.
			*prev = new hashnode_s( node->key, node->value, NULL );
			prev = &( *prev )->next;
		}
	}
}

/*
================
idHashTable<Type>::~idHashTable<Type>
================
*/
/*
[EN] idHashTable<Type>::~idHashTable<Type>
     Destroys the table: Clear() deletes all hashnode_s nodes (leaving stored values alone),
     then delete[] frees the bucket head array.
[RU] idHashTable<Type>::~idHashTable<Type>
     Уничтожает таблицу: Clear() удаляет все узлы hashnode_s (не трогая хранимые значения),
     затем delete[] освобождает массив указателей на головы корзин.
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Nothing (destructor). / [RU] @return Ничего (деструктор).
*/
template< class Type >
ID_INLINE idHashTable<Type>::~idHashTable( void ) {
	// [EN] Delete all nodes first, then release the bucket array.
	// [RU] Сначала удаляем все узлы, затем освобождаем массив корзин.
	Clear();
	delete[] heads;
}

/*
================
idHashTable<Type>::Allocated
================
*/
/*
[EN] idHashTable<Type>::Allocated
     Returns the memory size formula used by this class:
     sizeof(heads) * tablesize + sizeof(*heads) * numentries.
     Implementation note: heads is hashnode_s**, so sizeof(heads) and sizeof(*heads) are both
     pointer sizes; the bucket-array part matches the allocation, but the second term uses
     pointer size per node instead of sizeof(hashnode_s), so the result is a legacy estimate
     that undercounts actual node memory (nodes, key strings and Type storage are not fully counted).
[RU] idHashTable<Type>::Allocated
     Возвращает используемую классом формулу размера памяти:
     sizeof(heads) * tablesize + sizeof(*heads) * numentries.
     Примечание к реализации: heads имеет тип hashnode_s**, поэтому sizeof(heads) и
     sizeof(*heads) равны размеру указателя; часть для массива корзин совпадает с выделением,
     но второе слагаемое берёт размер указателя на узел вместо sizeof(hashnode_s), поэтому
     результат — унаследованная оценка, занижающая реальную память узлов (сами узлы, строки
     ключей и хранилище Type полностью не учитываются).
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Approximate allocated bytes according to the formula above.
[RU] @return Приблизительный объём выделенных байт по формуле выше.
*/
template< class Type >
ID_INLINE size_t idHashTable<Type>::Allocated( void ) const {
	// [EN] Legacy formula: pointer-size * bucket count + pointer-size * entry count.
	// [RU] Унаследованная формула: размер указателя * число корзин + размер указателя * число записей.
	return sizeof( heads ) * tablesize + sizeof( *heads ) * numentries;
}

/*
================
idHashTable<Type>::Size
================
*/
/*
[EN] idHashTable<Type>::Size
     Returns sizeof(idHashTable<Type>) plus the same approximate allocated-size formula
     used by Allocated(): sizeof(heads) * tablesize + sizeof(*heads) * numentries.
     See Allocated() for the caveat about node-size undercounting.
[RU] idHashTable<Type>::Size
     Возвращает sizeof(idHashTable<Type>) плюс ту же приблизительную формулу размера, что и
     Allocated(): sizeof(heads) * tablesize + sizeof(*heads) * numentries.
     О занижении размера узлов см. примечание в Allocated().
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return sizeof(idHashTable<Type>) + Allocated() as computed by this formula.
[RU] @return sizeof(idHashTable<Type>) + Allocated() по этой формуле.
*/
template< class Type >
ID_INLINE size_t idHashTable<Type>::Size( void ) const {
	// [EN] Object size plus the legacy allocated-size formula.
	// [RU] Размер объекта плюс унаследованная формула выделенного размера.
	return sizeof( idHashTable<Type> ) + sizeof( heads ) * tablesize + sizeof( *heads ) * numentries;
}

/*
================
idHashTable<Type>::GetHash
================
*/
/*
[EN] idHashTable<Type>::GetHash
     Computes the bucket index for `key`: hashes with idStr::Hash (case-sensitive) and masks
     with tablesizemask. Private helper used by Set/Get/Remove.
[RU] idHashTable<Type>::GetHash
     Вычисляет индекс корзины для `key`: хеширует через idStr::Hash (с учётом регистра) и
     применяет маску tablesizemask. Приватный помощник, используемый Set/Get/Remove.
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] @param key Null-terminated key string; must not be NULL.
[RU] @param key Строка-ключ, завершённая нулём; не должна быть NULL.
[EN] @return Bucket index in [0, tablesize - 1].
[RU] @return Индекс корзины в диапазоне [0, tablesize - 1].
*/
template< class Type >
ID_INLINE int idHashTable<Type>::GetHash( const char *key ) const {
	// [EN] Fold the full hash into the fixed bucket array using the power-of-two mask.
	// [RU] Приводим полный хеш к фиксированному массиву корзин с помощью маски степени двойки.
	return ( idStr::Hash( key ) & tablesizemask );
}

/*
================
idHashTable<Type>::Set
================
*/
/*
[EN] idHashTable<Type>::Set
     Inserts or updates a key/value entry in the bucket selected by GetHash(key). The bucket
     chain is kept sorted in ascending idStr::Cmp(key) order. Walks the chain until an equal
     key is found (Cmp == 0: overwrites node->value and returns without changing numentries),
     until a greater key is found (Cmp > 0: inserts before that node), or until the end.
     Otherwise increments numentries and inserts a new node (copying key and value) at the
     position tracked by nextPtr. Note: the new node is first constructed with heads[hash] as
     its next argument, then its next pointer is overwritten with `node` (the sorted insertion point).
[RU] idHashTable<Type>::Set
     Вставляет или обновляет пару ключ/значение в корзине, выбранной GetHash(key). Цепочка
     корзины поддерживается отсортированной по возрастанию idStr::Cmp(key). Обход идёт до
     найденного равного ключа (Cmp == 0: перезаписывает node->value и возвращается, не меняя
     numentries), до большего ключа (Cmp > 0: вставка перед этим узлом) или до конца цепочки.
     Иначе numentries увеличивается и новый узел (с копиями ключа и значения) вставляется в
     позицию, отслеживаемую nextPtr. Примечание: новый узел сначала создаётся с next =
     heads[hash], а затем его next перезаписывается на `node` (место сортированной вставки).
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] @param key Null-terminated key string; copied into a new node. Compared case-sensitively via idStr::Cmp.
[RU] @param key Строка-ключ, завершённая нулём; копируется в новый узел. Сравнивается с учётом регистра через idStr::Cmp.
[EN] @param value Value to copy into the node; passed by non-const reference for the legacy signature but not modified.
[RU] @param value Значение для копирования в узел; передаётся по неконстантной ссылке из-за старой сигнатуры, но не изменяется.
[EN] @return Nothing (void). / [RU] @return Ничего (void).
[EN] Complexity: O(chain length); chain length can grow up to numentries because the table does not resize.
[RU] Сложность: O(длина цепочки); длина цепочки может вырасти до numentries, так как таблица не меняет размер.
*/
template< class Type >
ID_INLINE void idHashTable<Type>::Set( const char *key, Type &value ) {
	// [EN] node — current node in the bucket chain; nextPtr — address of the pointer that
	//      points to `node` (either &heads[hash] or &prev->next), used for insertion.
	// [RU] node — текущий узел в цепочке корзины; nextPtr — адрес указателя, который
	//      указывает на `node` (либо &heads[hash], либо &prev->next), используется для вставки.
	hashnode_s *node, **nextPtr;
	// [EN] hash — bucket index for key; s — result of node->key.Cmp(key).
	// [RU] hash — индекс корзины для key; s — результат node->key.Cmp(key).
	int hash, s;

	// [EN] Find the bucket and walk the sorted chain.
	// [RU] Находим корзину и идём по отсортированной цепочке.
	hash = GetHash( key );
	for( nextPtr = &(heads[hash]), node = *nextPtr; node != NULL; nextPtr = &(node->next), node = *nextPtr ) {
		s = node->key.Cmp( key );
		if ( s == 0 ) {
			// [EN] Existing key: overwrite its value, entry count unchanged.
			// [RU] Существующий ключ: перезаписываем значение, число записей не меняется.
			node->value = value;
			return;
		}
		if ( s > 0 ) {
			// [EN] Current node's key is greater: insert the new node before it to keep order.
			// [RU] Ключ текущего узла больше: вставляем новый узел перед ним, сохраняя порядок.
			break;
		}
	}

	// [EN] A new entry is being added.
	// [RU] Добавляется новая запись.
	numentries++;

	// [EN] Create a node copying key/value, then link it at nextPtr before `node` (or at the tail if node == NULL).
	// [RU] Создаём узел с копиями ключа/значения и привязываем его в nextPtr перед `node` (или в конец, если node == NULL).
	*nextPtr = new hashnode_s( key, value, heads[ hash ] );
	(*nextPtr)->next = node;
}

/*
================
idHashTable<Type>::Get
================
*/
/*
[EN] idHashTable<Type>::Get
     Searches for `key` in its bucket chain (sorted ascending by idStr::Cmp). If found, stores
     &node->value into *value when `value` is non-NULL and returns true. Because the chain is
     sorted, it stops early when node->key.Cmp(key) > 0. If not found, sets *value to NULL
     when `value` is non-NULL and returns false. The returned value pointer points inside the
     node and remains valid only until that node is removed/cleared or the table is destroyed
     (and it is non-const even though the method is const, allowing value mutation).
[RU] idHashTable<Type>::Get
     Ищет `key` в цепочке его корзины (отсортированной по возрастанию idStr::Cmp). Если ключ
     найден, записывает &node->value в *value (если `value` не NULL) и возвращает true. Так
     как цепочка отсортирована, поиск прекращается досрочно при node->key.Cmp(key) > 0. Если
     ключ не найден, записывает NULL в *value (если `value` не NULL) и возвращает false.
     Возвращённый указатель на значение указывает внутрь узла и действителен только до
     удаления/очистки этого узла или уничтожения таблицы (он не const, хотя метод const,
     что позволяет изменять значение).
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] @param key Null-terminated key string to search for; compared case-sensitively.
[RU] @param key Искомая строка-ключ, завершённая нулём; сравнение с учётом регистра.
[EN] @param value Optional output pointer (default NULL). On success receives &node->value; on failure receives NULL.
[RU] @param value Необязательный выходной указатель (по умолчанию NULL). При успехе получает &node->value; при неудаче — NULL.
[EN] @return true if the key exists, false otherwise.
[RU] @return true, если ключ существует, иначе false.
*/
template< class Type >
ID_INLINE bool idHashTable<Type>::Get( const char *key, Type **value ) const {
	// [EN] node — current node in the bucket chain.
	// [RU] node — текущий узел в цепочке корзины.
	hashnode_s *node;
	// [EN] hash — bucket index for key; s — result of node->key.Cmp(key).
	// [RU] hash — индекс корзины для key; s — результат node->key.Cmp(key).
	int hash, s;

	// [EN] Find the bucket and scan the chain in sorted order.
	// [RU] Находим корзину и просматриваем цепочку в отсортированном порядке.
	hash = GetHash( key );
	for( node = heads[ hash ]; node != NULL; node = node->next ) {
		s = node->key.Cmp( key );
		if ( s == 0 ) {
			// [EN] Found: optionally report the address of the stored value.
			// [RU] Найдено: при необходимости сообщаем адрес хранимого значения.
			if ( value ) {
				*value = &node->value;
			}
			return true;
		}
		if ( s > 0 ) {
			// [EN] Passed the position where key would be: not present.
			// [RU] Прошли позицию, где мог бы находиться key: ключа нет.
			break;
		}
	}

	// [EN] Not found: clear the caller's output pointer if provided.
	// [RU] Не найдено: очищаем выходной указатель вызывающего, если он передан.
	if ( value ) {
		*value = NULL;
	}

	return false;
}

/*
================
idHashTable<Type>::GetIndex

the entire contents can be itterated over, but note that the
exact index for a given element may change when new elements are added
================
*/
/*
[EN] idHashTable<Type>::GetIndex
     Returns a pointer to the value of the entry at ordinal `index` in iteration order:
     buckets 0..tablesize-1, and within each bucket the linked chain from head to tail.
     Iteration order (and therefore an element's index) can change when entries are added or
     removed. Bounds check: if index < 0 or index > numentries, asserts 0 and returns NULL;
     index == numentries passes the check and returns NULL after scanning all buckets.
[RU] idHashTable<Type>::GetIndex
     Возвращает указатель на значение записи с порядковым номером `index` в порядке обхода:
     корзины 0..tablesize-1, внутри каждой корзины — цепочка от головы к хвосту.
     Порядок обхода (и, следовательно, индекс элемента) может измениться при добавлении или
     удалении записей. Проверка границ: при index < 0 или index > numentries срабатывает
     assert(0) и возвращается NULL; index == numentries проходит проверку и даёт NULL после
     прохода по всем корзинам.
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] @param index Zero-based ordinal index in bucket-order iteration (0 <= index < numentries for a valid entry).
[RU] @param index Порядковый индекс (с нуля) при обходе по корзинам (0 <= index < numentries для существующей записи).
[EN] @return Pointer to the stored value, or NULL if not found/out of range.
[RU] @return Указатель на хранимое значение или NULL, если запись не найдена/индекс вне диапазона.
[EN] Complexity: O(tablesize + numentries) worst case (scans buckets and chain nodes until the requested ordinal).
[RU] Сложность: O(tablesize + numentries) в худшем случае (перебор корзин и узлов до нужного номера).
*/
template< class Type >
ID_INLINE Type *idHashTable<Type>::GetIndex( int index ) const {
	// [EN] node — current node while traversing bucket chains.
	// [RU] node — текущий узел при обходе цепочек корзин.
	hashnode_s	*node;
	// [EN] count — running ordinal of visited nodes across all buckets.
	// [RU] count — текущий порядковый номер посещённых узлов по всем корзинам.
	int			count;
	// [EN] i — bucket index.
	// [RU] i — индекс корзины.
	int			i;

	// [EN] Validate the requested ordinal (note: index == numentries is allowed here and yields NULL below).
	// [RU] Проверяем запрошенный номер (примечание: index == numentries здесь допускается и даёт NULL ниже).
	if ( ( index < 0 ) || ( index > numentries ) ) {
		assert( 0 );
		return NULL;
	}

	// [EN] Count entries in bucket order until reaching the requested ordinal.
	// [RU] Считаем записи в порядке корзин до достижения нужного номера.
	count = 0;
	for( i = 0; i < tablesize; i++ ) {
		for( node = heads[ i ]; node != NULL; node = node->next ) {
			if ( count == index ) {
				// [EN] Ordinal matches: return the address of the stored value.
				// [RU] Номер совпал: возвращаем адрес хранимого значения.
				return &node->value;
			}
			count++;
		}
	}

	return NULL;
}

/*
================
idHashTable<Type>::Remove
================
*/
/*
[EN] idHashTable<Type>::Remove
     Removes the entry whose key exactly equals `key` (idStr operator==, case-sensitive)
     from the bucket selected by GetHash(key). Walks the chain with `prev`/`node`, unlinks
     the matching node (updates bucket head if it is first, otherwise prev->next), deletes
     the node (not the stored value), decrements numentries, and returns true. Returns false
     if no matching key is found. Unlike Get, it checks all nodes in the bucket with ==
     rather than breaking early on Cmp > 0.
[RU] idHashTable<Type>::Remove
     Удаляет запись, ключ которой точно равен `key` (operator== у idStr, с учётом регистра),
     из корзины, выбранной GetHash(key). Идёт по цепочке с `prev`/`node`, отцепляет найденный
     узел (обновляет голову корзины, если это первый узел, иначе prev->next), удаляет узел
     (не хранимое значение), уменьшает numentries и возвращает true. Возвращает false, если
     ключ не найден. В отличие от Get, проверяет все узлы корзины через == и не прерывается
     досрочно по Cmp > 0.
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] @param key Null-terminated key string to remove.
[RU] @param key Строка-ключ, завершённая нулём, для удаления.
[EN] @return true if an entry was found and removed, false otherwise.
[RU] @return true, если запись найдена и удалена, иначе false.
*/
template< class Type >
ID_INLINE bool idHashTable<Type>::Remove( const char *key ) {
	// [EN] head — pointer to this bucket's head pointer; node — current node; prev — previous node.
	// [RU] head — указатель на голову этой корзины; node — текущий узел; prev — предыдущий узел.
	hashnode_s	**head;
	hashnode_s	*node;
	hashnode_s	*prev;
	// [EN] hash — bucket index for key.
	// [RU] hash — индекс корзины для key.
	int			hash;

	// [EN] Locate the bucket and unlink the first node whose key equals key.
	// [RU] Находим корзину и отцепляем первый узел, ключ которого равен key.
	hash = GetHash( key );
	head = &heads[ hash ];
	if ( *head ) {
		for( prev = NULL, node = *head; node != NULL; prev = node, node = node->next ) {
			if ( node->key == key ) {
				if ( prev ) {
					// [EN] Middle/tail node: bypass it via the previous node.
					// [RU] Узел в середине/хвосте: обходим его через предыдущий узел.
					prev->next = node->next;
				} else {
					// [EN] Head node: move the bucket head to the next node.
					// [RU] Головной узел: переводим голову корзины на следующий узел.
					*head = node->next;
				}

				// [EN] Delete the node (value is not deleted), update the count, report success.
				// [RU] Удаляем узел (значение не удаляется), обновляем счётчик, сообщаем об успехе.
				delete node;
				numentries--;
				return true;
			}
		}
	}

	return false;
}

/*
================
idHashTable<Type>::Clear
================
*/
/*
[EN] idHashTable<Type>::Clear
     Deletes every hashnode_s in every bucket (without deleting stored values), sets all
     bucket heads to NULL, and resets numentries to 0. The bucket pointer array itself stays
     allocated, so the table can be reused immediately.
[RU] idHashTable<Type>::Clear
     Удаляет каждый hashnode_s во всех корзинах (не удаляя хранимые значения), обнуляет все
     головы корзин и сбрасывает numentries в 0. Сам массив указателей корзин остаётся
     выделенным, поэтому таблицу можно сразу использовать снова.
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Nothing (void). / [RU] @return Ничего (void).
*/
template< class Type >
ID_INLINE void idHashTable<Type>::Clear( void ) {
	// [EN] i — bucket index; node — node being deleted; next — saved pointer to the next node.
	// [RU] i — индекс корзины; node — удаляемый узел; next — сохранённый указатель на следующий узел.
	int			i;
	hashnode_s	*node;
	hashnode_s	*next;

	for( i = 0; i < tablesize; i++ ) {
		// [EN] Walk the bucket chain, saving next before deleting each node.
		// [RU] Идём по цепочке корзины, сохраняя next перед удалением каждого узла.
		next = heads[ i ];
		while( next != NULL ) {
			node = next;
			next = next->next;
			delete node;
		}

		// [EN] Mark the bucket as empty.
		// [RU] Помечаем корзину как пустую.
		heads[ i ] = NULL;
	}

	// [EN] Table is now empty.
	// [RU] Таблица теперь пуста.
	numentries = 0;
}

/*
================
idHashTable<Type>::DeleteContents
================
*/
/*
[EN] idHashTable<Type>::DeleteContents
     Deletes every stored value with `delete node->value` and then deletes the node itself,
     clears all bucket heads, and resets numentries to 0 (the bucket pointer array stays
     allocated). Requires Type to be a pointer type; if Type is not a pointer, the
     `delete node->value` expression fails to compile. The caller must ensure stored pointers
     are valid and not shared elsewhere (storing the same pointer twice would cause double deletion).
[RU] idHashTable<Type>::DeleteContents
     Удаляет каждое хранимое значение выражением `delete node->value`, затем удаляет сам узел,
     очищает все головы корзин и сбрасывает numentries в 0 (массив указателей корзин остаётся
     выделенным). Требует, чтобы Type был указательным типом; иначе выражение
     `delete node->value` не скомпилируется. Вызывающий должен гарантировать валидность
     указателей и отсутствие их совместного использования (повторное сохранение одного
     указателя приведёт к двойному удалению).
[EN] @tparam Type Value type stored in each node; must be a pointer type for this method.
[RU] @tparam Type Тип значения, хранимого в каждом узле; для этого метода должен быть указателем.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Nothing (void). / [RU] @return Ничего (void).
*/
template< class Type >
ID_INLINE void idHashTable<Type>::DeleteContents( void ) {
	// [EN] i — bucket index; node — node being deleted; next — saved pointer to the next node.
	// [RU] i — индекс корзины; node — удаляемый узел; next — сохранённый указатель на следующий узел.
	int			i;
	hashnode_s	*node;
	hashnode_s	*next;

	for( i = 0; i < tablesize; i++ ) {
		// [EN] Walk the bucket chain, deleting each stored value and its node.
		// [RU] Идём по цепочке корзины, удаляя каждое хранимое значение и его узел.
		next = heads[ i ];
		while( next != NULL ) {
			node = next;
			next = next->next;
			// [EN] Delete pointed-to value first (requires Type to be a pointer), then the node.
			// [RU] Сначала удаляем значение по указателю (Type должен быть указателем), затем узел.
			delete node->value;
			delete node;
		}

		// [EN] Mark the bucket as empty.
		// [RU] Помечаем корзину как пустую.
		heads[ i ] = NULL;
	}

	// [EN] Table is now empty.
	// [RU] Таблица теперь пуста.
	numentries = 0;
}

/*
================
idHashTable<Type>::Num
================
*/
/*
[EN] idHashTable<Type>::Num
     Returns the number of key/value entries currently stored in the table.
[RU] idHashTable<Type>::Num
     Возвращает количество пар ключ/значение, хранящихся в таблице в данный момент.
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Entry count (numentries).
[RU] @return Количество записей (numentries).
*/
template< class Type >
ID_INLINE int idHashTable<Type>::Num( void ) const {
	// [EN] Return the maintained entry counter.
	// [RU] Возвращаем поддерживаемый счётчик записей.
	return numentries;
}

/*
[EN] Conditional compilation guard around GetSpread:
     - If ID_TYPEINFO is defined, __GNUC__ is temporarily defined as 99 before the guard, and
       #undef __GNUC__ is executed after the guard.
     - GetSpread is only compiled when ID_TYPEINFO is not defined AND (__GNUC__ is not defined
       OR __GNUC__ < 4). Thus it is excluded on GCC 4+ and whenever ID_TYPEINFO is defined.
[RU] Условная компиляция вокруг GetSpread:
     - Если определён ID_TYPEINFO, перед проверкой __GNUC__ временно определяется как 99, а
       после проверки выполняется #undef __GNUC__.
     - GetSpread компилируется только если ID_TYPEINFO не определён И (__GNUC__ не определён
       ИЛИ __GNUC__ < 4). Таким образом, функция исключается на GCC 4+ и при определённом
       ID_TYPEINFO.
*/
#if defined(ID_TYPEINFO)
#define __GNUC__ 99
#endif

#if !defined(__GNUC__) || __GNUC__ < 4
/*
================
idHashTable<Type>::GetSpread
================
*/
/*
[EN] idHashTable<Type>::GetSpread
     Computes a heuristic measure of how evenly entries are distributed across buckets.
     If the table is empty (numentries == 0), returns 100. Otherwise:
       average = numentries / tablesize (integer division);
       for each bucket, counts its nodes (incrementing numItems), computes
       e = abs(numItems - average), and if e > 1 adds (e - 1) to `error`;
       returns 100 - (error * 100 / numentries) using integer arithmetic.
     A result of 100 means the table is empty or no bucket deviates from the average by more
     than 1; lower values indicate worse distribution, and severe skew can produce negative
     results (e.g. many empty buckets while another bucket is overloaded).
     Note on this baseline: `numItems` is used without being declared in this function; the
     code is kept unchanged as required (it would not compile if this branch were enabled and
     no outer declaration exists).
[RU] idHashTable<Type>::GetSpread
     Вычисляет эвристическую оценку равномерности распределения записей по корзинам.
     Если таблица пуста (numentries == 0), возвращает 100. Иначе:
       average = numentries / tablesize (целочисленное деление);
       для каждой корзины считается число её узлов (инкремент numItems), вычисляется
       e = abs(numItems - average), и если e > 1, к `error` прибавляется (e - 1);
       возвращается 100 - (error * 100 / numentries) в целочисленной арифметике.
     Результат 100 означает, что таблица пуста или ни одна корзина не отклоняется от среднего
     более чем на 1; меньшие значения говорят о худшем распределении, а сильный перекос может
     дать отрицательный результат (например, много пустых корзин при перегруженной другой).
     Примечание к этому исходному коду: `numItems` используется без объявления в функции;
     код оставлен без изменений по условию задачи (он не скомпилируется, если эта ветка
     включена и нет внешнего объявления).
[EN] @tparam Type Value type stored in each node.
[RU] @tparam Type Тип значения, хранимого в каждом узле.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Integer spread score computed by the formula above.
[RU] @return Целочисленная оценка равномерности по формуле выше.
*/
template< class Type >
int idHashTable<Type>::GetSpread( void ) const {
	// [EN] i — bucket index; average — integer average nodes per bucket;
	//      error — accumulated excess imbalance; e — deviation of current bucket from average.
	// [RU] i — индекс корзины; average — целое среднее число узлов на корзину;
	//      error — накопленный избыточный дисбаланс; e — отклонение текущей корзины от среднего.
	int i, average, error, e;
	// [EN] node — traverses the nodes of the current bucket to count them.
	// [RU] node — перебирает узлы текущей корзины для их подсчёта.
	hashnode_s	*node;

	// if no items in hash
	// [RU] если в хеш-таблице нет элементов
	if ( !numentries ) {
		return 100;
	}
	// [EN] Integer average number of entries per bucket.
	// [RU] Целое среднее число записей на корзину.
	average = numentries / tablesize;
	// [EN] Accumulated imbalance penalty starts at zero.
	// [RU] Накопленный штраф за дисбаланс начинается с нуля.
	error = 0;
	for ( i = 0; i < tablesize; i++ ) {
		// [EN] `numItems` counts nodes in bucket i (note: in this baseline it has no local declaration; see header note).
		// [RU] `numItems` считает узлы в корзине i (примечание: в этом исходном коде нет локального объявления; см. примечание выше).
		numItems = 0;
		for( node = heads[ i ]; node != NULL; node = node->next ) {
			numItems++;
		}
		// [EN] Absolute deviation of this bucket's node count from the average.
		// [RU] Абсолютное отклонение числа узлов этой корзины от среднего.
		e = abs( numItems - average );
		// [EN] Allow a deviation of 1 for free; penalize the excess.
		// [RU] Отклонение на 1 допускается бесплатно; штрафуется только избыток.
		if ( e > 1 ) {
			error += e - 1;
		}
	}
	// [EN] Score: 100 minus error scaled to entry count (integer result, can be negative for extreme skew).
	// [RU] Оценка: 100 минус ошибка, отмасштабированная на число записей (целый результат, может быть отрицательным при сильном перекосе).
	return 100 - (error * 100 / numentries);
}
#endif

#if defined(ID_TYPEINFO)
#undef __GNUC__
#endif

#endif /* !__HASHTABLE_H__ */
