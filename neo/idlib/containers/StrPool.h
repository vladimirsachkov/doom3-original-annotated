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
#ifndef __STRPOOL_H__
#define __STRPOOL_H__

/*
===============================================================================

	idStrPool

===============================================================================
*/

/*
===============================================================================

	[EN] String pool (interning) with reference counting.
	     idPoolStr derives from idStr and adds an owning pool pointer and a usage counter.
	     idStrPool stores each unique string once (case-sensitively by default) in a list
	     and a hash index; AllocString/CopyString return pointers to pooled strings and
	     increment the usage count, while FreeString decrements it and destroys the entry
	     when it reaches zero. Callers own references, not memory: balance every
	     AllocString/CopyString call with a FreeString call. The pool has no thread
	     synchronization.

	[RU] Пул строк (интернирование) со счётчиком ссылок.
	     idPoolStr наследует idStr и добавляет указатель на владеющий пул и счётчик
	     использования. idStrPool хранит каждую уникальную строку один раз (по умолчанию
	     с учётом регистра) в списке и хеш-индексе; AllocString/CopyString возвращают
	     указатели на строки пула и увеличивают счётчик использования, а FreeString
	     уменьшает его и уничтожает запись при достижении нуля.
	     Вызывающий код владеет ссылками, а не памятью: каждому вызову AllocString/CopyString
	     должен соответствовать вызов FreeString. Пул не синхронизирован для потоков.

===============================================================================
*/

class idStrPool;

/*
[EN] A reference-counted string stored inside an idStrPool.
     It extends idStr with the owning pool pointer and a mutable user count; the count is
     mutable so pooled strings can be tracked through `const idPoolStr *` handles.
[RU] Строка со счётчиком ссылок, хранящаяся в idStrPool.
     Расширяет idStr указателем на владеющий пул и изменяемым счётчиком использований;
     счётчик изменяемый (mutable), чтобы работу со строками можно было вести через
     указатели `const idPoolStr *`.
*/
class idPoolStr : public idStr {
	// [EN] idStrPool is a friend so it can read/modify `pool` and `numUsers` directly.
	// [RU] idStrPool — друг класса, чтобы напрямую читать и изменять `pool` и `numUsers`.
	friend class idStrPool;

public:
	// [EN] Constructs a pooled string with a zero usage count; `pool` is left uninitialized
	//      and is set later by idStrPool::AllocString when the string is actually pooled.
	// [RU] Создаёт строку пула со счётчиком использований 0; поле `pool` остаётся
	//      неинициализированным и устанавливается позже в idStrPool::AllocString при
	//      фактическом помещении строки в пул.
	// [EN] Parameters: none. / [RU] Параметры: нет.
						idPoolStr() { numUsers = 0; }
	// [EN] Destroys the string; asserts that no references remain (numUsers == 0).
	// [RU] Уничтожает строку; проверяет assert, что ссылок не осталось (numUsers == 0).
	// [EN] Parameters: none. / [RU] Параметры: нет.
						~idPoolStr() { assert( numUsers == 0 ); }

						// returns total size of allocated memory
						// [RU] возвращает общий размер выделенной памяти (делегирует в idStr::Allocated())
						// [EN] @return Bytes allocated by the base idStr string buffer; no parameters.
						// [RU] @return Байты, выделенные под буфер строки базового idStr; параметров нет.
	size_t				Allocated( void ) const { return idStr::Allocated(); }
						// returns total size of allocated memory including size of string pool type
						// [RU] возвращает общий размер выделенной памяти с учётом размера типа строки пула
						// [EN] @return sizeof(idPoolStr) + Allocated(); no parameters.
						// [RU] @return sizeof(idPoolStr) + Allocated(); параметров нет.
	size_t				Size( void ) const { return sizeof( *this ) + Allocated(); }
						// returns a pointer to the pool this string was allocated from
						// [RU] возвращает указатель на пул, из которого была выделена эта строка
						// [EN] @return Owning pool pointer (`pool`), set by idStrPool::AllocString; no parameters.
						// [RU] @return Указатель на владеющий пул (`pool`), установленный в idStrPool::AllocString; параметров нет.
	const idStrPool *	GetPool( void ) const { return pool; }

private:
	// [EN] Pointer to the idStrPool that owns and allocated this string; not initialized by the default constructor.
	// [RU] Указатель на idStrPool, владеющий этой строкой и выделивший её; не инициализируется конструктором по умолчанию.
	idStrPool *			pool;
	// [EN] Number of live references (users) to this pooled string; mutable so it can be updated through const handles.
	// [RU] Количество живых ссылок (пользователей) на эту строку пула; mutable, чтобы менять счётчик через const-указатели.
	mutable int			numUsers;
};

/*
[EN] Pool of unique reference-counted strings (string interning).
[RU] Пул уникальных строк со счётчиком ссылок (интернирование строк).

[EN] Invariants: `pool` owns every idPoolStr* it contains; `poolHash` maps string hashes to
     indices in `pool`. Strings are matched case-sensitively or case-insensitively according
     to `caseSensitive`, which must be configured before strings are added because existing
     hash keys are not recomputed when it changes.
[RU] Инварианты: `pool` владеет каждым содержащимся в нём указателем idPoolStr*; `poolHash`
     сопоставляет хеши строк индексам в `pool`. Строки сравниваются с учётом или без учёта
     регистра в зависимости от `caseSensitive`; этот режим нужно задать до добавления строк,
     так как при его изменении существующие хеш-ключи не пересчитываются.
*/
class idStrPool {
public:
	// [EN] Constructs an empty string pool with case-sensitive matching enabled by default.
	// [RU] Создаёт пустой пул строк с включённым по умолчанию сравнением с учётом регистра.
	// [EN] Parameters: none. / [RU] Параметры: нет.
						idStrPool() { caseSensitive = true; }

	// [EN] Sets whether strings are matched/hashed case-sensitively (`true`) or case-insensitively (`false`).
	//      Should be called before adding strings; existing entries are not rehashed.
	// [RU] Задаёт режим сравнения/хеширования строк: с учётом регистра (`true`) или без (`false`).
	//      Следует вызывать до добавления строк; существующие записи не перехешируются.
	// [EN] @param caseSensitive New case-sensitivity mode.
	// [RU] @param caseSensitive Новый режим учёта регистра.
	// [EN] @return Nothing (void). / [RU] @return Ничего (void).
	void				SetCaseSensitive( bool caseSensitive );

	// [EN] Returns the number of unique strings currently stored in the pool.
	// [RU] Возвращает количество уникальных строк, хранящихся в пуле.
	// [EN] Parameters: none. / [RU] Параметры: нет.
	// [EN] @return Current number of pooled strings (pool.Num()).
	// [RU] @return Текущее количество строк в пуле (pool.Num()).
	int					Num( void ) const { return pool.Num(); }
	// [EN] Returns total allocated memory of the pool's dynamic storage.
	// [RU] Возвращает общий размер выделенной динамической памяти пула.
	// [EN] Parameters: none. / [RU] Параметры: нет.
	// [EN] @return Sum of Allocated() of pool list, hash index and each pooled string.
	// [RU] @return Сумма Allocated() списка pool, хеш-индекса и каждой строки пула.
	size_t				Allocated( void ) const;
	// [EN] Returns total memory size including sizes of pool structure objects.
	// [RU] Возвращает общий размер памяти с учётом размеров объектов структур пула.
	// [EN] Parameters: none. / [RU] Параметры: нет.
	// [EN] @return Sum of Size() of pool list, hash index and each pooled string.
	// [RU] @return Сумма Size() списка pool, хеш-индекса и каждой строки пула.
	size_t				Size( void ) const;

	// [EN] Returns the pooled string at the given list index.
	// [RU] Возвращает строку пула по заданному индексу в списке.
	// [EN] @param index Zero-based index in `pool`; caller must ensure 0 <= index < Num().
	// [RU] @param index Индекс в `pool` (с нуля); вызывающий должен гарантировать 0 <= index < Num().
	// [EN] @return Const pointer to the pooled string (borrowed access; do not call FreeString for mere access).
	// [RU] @return Const-указатель на строку пула (доступ без владения; не нужно вызывать FreeString только для чтения).
	const idPoolStr *	operator[]( int index ) const { return pool[index]; }

	// [EN] Returns a pooled copy of `string`, allocating a new entry if it does not exist.
	//      Increments the usage count of an existing entry or creates a new one with count 1.
	// [RU] Возвращает строку из пула, равную `string`; при отсутствии выделяет новую запись.
	//      Увеличивает счётчик существующей записи или создаёт новую со счётчиком 1.
	// [EN] @param string Null-terminated source string to intern; must not be NULL.
	// [RU] @param string Исходная строка, завершённая нулём, для интернирования; не должна быть NULL.
	// [EN] @return Pointer to the pooled string; caller must later call FreeString once for this reference.
	// [RU] @return Указатель на строку пула; вызывающий должен позже один раз вызвать FreeString для этой ссылки.
	const idPoolStr *	AllocString( const char *string );
	// [EN] Releases one reference to a pooled string and deletes it from the pool when its usage count reaches zero.
	// [RU] Освобождает одну ссылку на строку пула и удаляет её из пула, когда счётчик использований достигает нуля.
	// [EN] @param poolStr Pooled string previously obtained from AllocString/CopyString of this pool.
	// [RU] @param poolStr Строка пула, ранее полученная через AllocString/CopyString этого пула.
	// [EN] @return Nothing (void). / [RU] @return Ничего (void).
	void				FreeString( const idPoolStr *poolStr );
	// [EN] Adds a new reference to `poolStr`: if it belongs to this pool, increments its usage count and returns it;
	//      otherwise interns its contents in this pool via AllocString.
	// [RU] Добавляет новую ссылку на `poolStr`: если строка из этого пула, увеличивает её счётчик и возвращает её;
	//      иначе интернирует её содержимое в этом пуле через AllocString.
	// [EN] @param poolStr Existing pooled string (from this or another pool), with at least one live reference.
	// [RU] @param poolStr Существующая строка пула (из этого или другого пула), имеющая хотя бы одну живую ссылку.
	// [EN] @return Pointer to the pooled string in this pool; caller must later call FreeString once.
	// [RU] @return Указатель на строку в этом пуле; вызывающий должен позже один раз вызвать FreeString.
	const idPoolStr *	CopyString( const idPoolStr *poolStr );
	// [EN] Deletes all pooled strings and clears the hash index, ignoring outstanding references.
	//      Any pointers previously returned by this pool become dangling and must not be used afterward.
	// [RU] Удаляет все строки пула и очищает хеш-индекс, игнорируя оставшиеся ссылки.
	//      Все ранее возвращённые этим пулом указатели становятся висячими, использовать их нельзя.
	// [EN] Parameters: none. / [RU] Параметры: нет.
	// [EN] @return Nothing (void). / [RU] @return Ничего (void).
	void				Clear( void );

private:
	// [EN] True: compare/hash with case sensitivity (Cmp/Hash); false: case-insensitive (Icmp/IHash). Default true.
	// [RU] true: сравнение/хеширование с учётом регистра (Cmp/Hash); false: без учёта (Icmp/IHash). По умолчанию true.
	bool				caseSensitive;
	// [EN] Dynamic list owning all pooled strings; list indices are the values stored in poolHash.
	// [RU] Динамический список, владеющий всеми строками пула; индексы списка — значения, хранимые в poolHash.
	idList<idPoolStr *>	pool;
	// [EN] Hash index mapping string hash keys to indices in `pool`, kept in sync by AllocString/FreeString/Clear.
	// [RU] Хеш-индекс, сопоставляющий хеш-ключи строк индексам в `pool`; синхронизируется в AllocString/FreeString/Clear.
	idHashIndex			poolHash;
};

/*
================
idStrPool::SetCaseSensitive
================
*/
/*
[EN] idStrPool::SetCaseSensitive
     Sets the mode used by AllocString/FreeString to hash (Hash vs IHash) and compare
     (Cmp vs Icmp) strings. Existing entries are not rehashed, so changes should be made
     before any strings are allocated (otherwise lookups/removals may fail).
[RU] idStrPool::SetCaseSensitive
     Задаёт режим, используемый AllocString/FreeString для хеширования (Hash или IHash) и
     сравнения (Cmp или Icmp) строк. Существующие записи не перехешируются, поэтому режим
     следует менять до добавления строк (иначе поиск/удаление могут не найти записи).
[EN] @param caseSensitive true — case-sensitive matching and hashing; false — case-insensitive.
[RU] @param caseSensitive true — сравнение и хеширование с учётом регистра; false — без учёта регистра.
[EN] @return Nothing (void). / [RU] @return Ничего (void).
*/
ID_INLINE void idStrPool::SetCaseSensitive( bool caseSensitive ) {
	// [EN] Store the new mode flag (no rehashing of existing strings). `this->` is needed because the parameter has the same name.
	// [RU] Сохраняем новый флаг режима (без перехеширования существующих строк). `this->` нужен, так как параметр называется так же.
	this->caseSensitive = caseSensitive;
}

/*
================
idStrPool::AllocString
================
*/
/*
[EN] idStrPool::AllocString
     Returns a pointer to the pooled string equal to `string`, or creates a new idPoolStr
     entry if none exists. Equality check and hash depend on `caseSensitive`:
       - case-sensitive: poolHash.GenerateKey(string, true), compared with idStr::Cmp;
       - case-insensitive: poolHash.GenerateKey(string, false), compared with idStr::Icmp.
     If an existing string is found, its numUsers count is incremented and it is returned.
     Otherwise a new idPoolStr is allocated, its base idStr part is assigned `string`,
     `pool` points back to this pool, numUsers is set to 1, and the string is appended to
     `pool` and registered in `poolHash`.
[RU] idStrPool::AllocString
     Возвращает указатель на строку пула, равную `string`, или создаёт новую запись
     idPoolStr, если такой строки ещё нет. Сравнение и хеширование зависят от `caseSensitive`:
       - с учётом регистра: poolHash.GenerateKey(string, true), сравнение через idStr::Cmp;
       - без учёта регистра: poolHash.GenerateKey(string, false), сравнение через idStr::Icmp.
     Если существующая строка найдена, её счётчик numUsers увеличивается, и она возвращается.
     Иначе выделяется новый idPoolStr, его базовая часть idStr присваивается из `string`,
     `pool` указывает обратно на этот пул, numUsers устанавливается в 1, строка добавляется
     в `pool` и регистрируется в `poolHash`.
[EN] @param string Null-terminated C string to intern; must not be NULL.
[RU] @param string C-строка, завершённая нулём, для интернирования; не должна быть NULL.
[EN] @return Const pointer to the pooled string; each call (new or existing) adds one reference
     and must eventually be paired with a FreeString call.
[RU] @return Const-указатель на строку пула; каждый вызов (новый или существующий) добавляет
     одну ссылку и в итоге должен сопровождаться вызовом FreeString.
[EN] Complexity: average O(1 + bucket chain length); O(string length) for hashing/copying.
[RU] Сложность: в среднем O(1 + длина цепочки корзины); O(длина строки) на хеширование/копирование.
*/
ID_INLINE const idPoolStr *idStrPool::AllocString( const char *string ) {
	// [EN] i — index in `pool` while walking the hash bucket; hash — bucket key computed from `string`.
	// [RU] i — индекс в `pool` при обходе корзины хеша; hash — ключ корзины, вычисленный по `string`.
	int i, hash;
	// [EN] Pointer to the newly allocated pooled string when no matching entry is found.
	// [RU] Указатель на новый элемент пула, когда подходящая запись не найдена.
	idPoolStr *poolStr;

	// [EN] Compute hash key using the current case-sensitivity mode.
	// [RU] Вычисляем хеш-ключ с учётом текущего режима регистра.
	hash = poolHash.GenerateKey( string, caseSensitive );
	if ( caseSensitive ) {
		// [EN] Case-sensitive search through the bucket chain.
		// [RU] Поиск с учётом регистра по цепочке корзины.
		for ( i = poolHash.First( hash ); i != -1; i = poolHash.Next( i ) ) {
			if ( pool[i]->Cmp( string ) == 0 ) {
				// [EN] Existing equal string found: add a reference and return it.
				// [RU] Найдена равная строка: добавляем ссылку и возвращаем её.
				pool[i]->numUsers++;
				return pool[i];
			}
		}
	} else {
		// [EN] Case-insensitive search through the bucket chain.
		// [RU] Поиск без учёта регистра по цепочке корзины.
		for ( i = poolHash.First( hash ); i != -1; i = poolHash.Next( i ) ) {
			if ( pool[i]->Icmp( string ) == 0 ) {
				// [EN] Existing case-insensitively equal string found: add a reference and return it.
				// [RU] Найдена равная без учёта регистра строка: добавляем ссылку и возвращаем её.
				pool[i]->numUsers++;
				return pool[i];
			}
		}
	}

	// [EN] Not found: allocate a new pooled string object.
	// [RU] Не найдено: выделяем новый объект строки пула.
	poolStr = new idPoolStr;
	// [EN] Copy the characters into the base idStr subobject.
	// [RU] Копируем символы в базовый подобъект idStr.
	*static_cast<idStr *>(poolStr) = string;
	// [EN] Record the owning pool and initial reference count (this call owns one reference).
	// [RU] Запоминаем владеющий пул и начальный счётчик ссылок (этот вызов владеет одной ссылкой).
	poolStr->pool = this;
	poolStr->numUsers = 1;
	// [EN] Append to the pool list and register the new list index in the hash.
	// [RU] Добавляем в список пула и регистрируем индекс новой записи в хеше.
	poolHash.Add( hash, pool.Append( poolStr ) );
	return poolStr;
}

/*
================
idStrPool::FreeString
================
*/
/*
[EN] idStrPool::FreeString
     Releases one reference to `poolStr`. Asserts that the string has at least one user and
     belongs to this pool, then decrements numUsers. If the count reaches zero, locates the
     string in its hash bucket (using Cmp or Icmp according to `caseSensitive`), asserts that
     the exact entry is found, deletes the idPoolStr, removes it from `pool`, and removes its
     index from `poolHash` (which shifts higher indices consistently). If references remain,
     the string stays in the pool.
[RU] idStrPool::FreeString
     Освобождает одну ссылку на `poolStr`. Проверяет assert'ом, что у строки есть хотя бы один
     пользователь и она принадлежит этому пулу, затем уменьшает numUsers. Если счётчик стал
     равен нулю, строка ищется в её корзине хеша (через Cmp или Icmp в зависимости от
     `caseSensitive`), проверяется assert'ом, что найдена именно эта запись, idPoolStr удаляется,
     запись убирается из `pool`, а её индекс удаляется из `poolHash` (согласованно сдвигая
     старшие индексы). Если ссылки ещё остались, строка остаётся в пуле.
[EN] @param poolStr Const pointer to a string owned by this pool with an outstanding reference.
[RU] @param poolStr Const-указатель на строку, принадлежащую этому пулу, с активной ссылкой.
[EN] @return Nothing (void). / [RU] @return Ничего (void).
[EN] Complexity: average O(1 + bucket chain length); O(pool size) worst case for index removal.
[RU] Сложность: в среднем O(1 + длина цепочки корзины); O(размер пула) в худшем случае при удалении индекса.
*/
ID_INLINE void idStrPool::FreeString( const idPoolStr *poolStr ) {
	// [EN] i — index in `pool` of the entry found in the hash bucket (or -1 if missing);
	//      hash — bucket key computed from the string using the current case-sensitivity mode.
	// [RU] i — индекс в `pool` найденной записи в корзине хеша (или -1, если не найдена);
	//      hash — ключ корзины, вычисленный по строке с текущим режимом учёта регистра.
	int i, hash;

	// [EN] The string must have a live reference and belong to this pool.
	// [RU] У строки должна быть живая ссылка, и она должна принадлежать этому пулу.
	assert( poolStr->numUsers >= 1 );
	assert( poolStr->pool == this );

	// [EN] Release one reference.
	// [RU] Освобождаем одну ссылку.
	poolStr->numUsers--;
	if ( poolStr->numUsers <= 0 ) {
		// [EN] Last reference gone: locate the entry in the hash bucket.
		// [RU] Последняя ссылка ушла: ищем запись в корзине хеша.
		hash = poolHash.GenerateKey( poolStr->c_str(), caseSensitive );
		if ( caseSensitive ) { 
			// [EN] Case-sensitive bucket scan.
			// [RU] Просмотр корзины с учётом регистра.
			for ( i = poolHash.First( hash ); i != -1; i = poolHash.Next( i ) ) {
				if ( pool[i]->Cmp( poolStr->c_str() ) == 0 ) {
					break;
				}
			}
		} else {
			// [EN] Case-insensitive bucket scan.
			// [RU] Просмотр корзины без учёта регистра.
			for ( i = poolHash.First( hash ); i != -1; i = poolHash.Next( i ) ) {
				if ( pool[i]->Icmp( poolStr->c_str() ) == 0 ) {
					break;
				}
			}
		}
		// [EN] The entry must exist and be exactly the string being freed.
		// [RU] Запись должна существовать и быть именно освобождаемой строкой.
		assert( i != -1 );
		assert( pool[i] == poolStr );
		// [EN] Delete the string object (numUsers is 0, satisfying the destructor assert).
		// [RU] Удаляем объект строки (numUsers равен 0, что удовлетворяет assert в деструкторе).
		delete pool[i];
		// [EN] Remove the now-empty list slot and its hash entry at the same index.
		// [RU] Удаляем ставший пустым слот списка и его запись в хеше с тем же индексом.
		pool.RemoveIndex( i );
		poolHash.RemoveIndex( hash, i );
	}
}

/*
================
idStrPool::CopyString
================
*/
/*
[EN] idStrPool::CopyString
     Ensures `poolStr` has a representation in this pool and returns it with one added reference.
     Asserts that the source string has at least one live user.
       - If `poolStr` already belongs to this pool, increments numUsers and returns it.
       - Otherwise interns its C-string contents in this pool via AllocString.
[RU] idStrPool::CopyString
     Обеспечивает наличие строки `poolStr` в этом пуле и возвращает её с добавленной ссылкой.
     Проверяет assert'ом, что у исходной строки есть хотя бы один живой пользователь.
       - Если `poolStr` уже принадлежит этому пулу, увеличивает numUsers и возвращает её.
       - Иначе интернирует содержимое её C-строки в этом пуле через AllocString.
[EN] @param poolStr Existing pooled string from this pool or another pool; must have numUsers >= 1.
[RU] @param poolStr Существующая строка пула из этого или другого пула; должна иметь numUsers >= 1.
[EN] @return Const pointer to the string in this pool; caller must later call FreeString once.
[RU] @return Const-указатель на строку в этом пуле; вызывающий должен позже один раз вызвать FreeString.
*/
ID_INLINE const idPoolStr *idStrPool::CopyString( const idPoolStr *poolStr ) {

	// [EN] Source string must have at least one live reference.
	// [RU] У исходной строки должна быть хотя бы одна живая ссылка.
	assert( poolStr->numUsers >= 1 );

	if ( poolStr->pool == this ) {
		// the string is from this pool so just increase the user count
		// [RU] строка из этого пула, поэтому просто увеличиваем счётчик пользователей
		poolStr->numUsers++;
		return poolStr;
	} else {
		// the string is from another pool so it needs to be re-allocated from this pool.
		// [RU] строка из другого пула, поэтому её нужно заново выделить в этом пуле.
		return AllocString( poolStr->c_str() );
	}
}

/*
================
idStrPool::Clear
================
*/
/*
[EN] idStrPool::Clear
     Deletes every pooled string and empties the pool and its hash index. First sets each
     entry's numUsers to 0 so the destructor assert passes, then calls pool.DeleteContents(true)
     to delete the idPoolStr objects and free the list buffer, and poolHash.Free() to release
     the hash index storage. Outstanding references held by callers become invalid.
[RU] idStrPool::Clear
     Удаляет все строки пула и очищает сам пул и его хеш-индекс. Сначала обнуляет numUsers
     каждой записи, чтобы прошёл assert в деструкторе, затем вызывает pool.DeleteContents(true)
     для удаления объектов idPoolStr и освобождения буфера списка, а также poolHash.Free()
     для освобождения памяти хеш-индекса. Оставшиеся у вызывающего кода ссылки становятся
     недействительными.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Nothing (void). / [RU] @return Ничего (void).
*/
ID_INLINE void idStrPool::Clear( void ) {
	// [EN] Loop index over the pool list.
	// [RU] Индекс цикла по списку пула.
	int i;

	for ( i = 0; i < pool.Num(); i++ ) {
		// [EN] Zero the count so deletion does not trigger the destructor assertion.
		// [RU] Обнуляем счётчик, чтобы удаление не вызвало assert в деструкторе.
		pool[i]->numUsers = 0;
	}
	// [EN] Delete all idPoolStr objects and free the list storage.
	// [RU] Удаляем все объекты idPoolStr и освобождаем память списка.
	pool.DeleteContents( true );
	// [EN] Free the hash index arrays.
	// [RU] Освобождаем массивы хеш-индекса.
	poolHash.Free();
}

/*
================
idStrPool::Allocated
================
*/
/*
[EN] idStrPool::Allocated
     Computes total memory in bytes allocated by the pool's dynamic storage: the pool pointer
     list buffer, the hash index arrays, and each pooled string's Allocated() buffer. Does not
     include sizeof(idStrPool) or the sizeof(idPoolStr) object headers (see Size()).
[RU] idStrPool::Allocated
     Вычисляет общий объём памяти в байтах, выделенной под динамические структуры пула:
     буфер списка указателей пула, массивы хеш-индекса и буфер Allocated() каждой строки пула.
     Не включает sizeof(idStrPool) и заголовки объектов sizeof(idPoolStr) (см. Size()).
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Total bytes of dynamic allocations tracked by the pool.
[RU] @return Общее число байт динамических выделений, отслеживаемых пулом.
*/
ID_INLINE size_t idStrPool::Allocated( void ) const {
	// [EN] Loop index over the pool list.
	// [RU] Индекс цикла по списку пула.
	int i;
	// [EN] Accumulated byte count.
	// [RU] Накопленный счётчик байт.
	size_t size;

	// [EN] Start with the list and hash index allocated memory.
	// [RU] Начинаем с памяти, выделенной списком и хеш-индексом.
	size = pool.Allocated() + poolHash.Allocated();
	for ( i = 0; i < pool.Num(); i++ ) {
		// [EN] Add each pooled string's own allocated buffer size.
		// [RU] Добавляем размер собственного выделенного буфера каждой строки пула.
		size += pool[i]->Allocated();
	}
	return size;
}

/*
================
idStrPool::Size
================
*/
/*
[EN] idStrPool::Size
     Computes total memory in bytes accounted for by the pool: pool.Size() (list object plus
     its allocation), poolHash.Size() (hash index object plus its arrays), and each pooled
     string's Size() (idPoolStr object plus its string buffer). Note: sizeof(idStrPool) itself
     is not added separately.
[RU] idStrPool::Size
     Вычисляет общий учитываемый объём памяти пула в байтах: pool.Size() (объект списка плюс
     его выделение), poolHash.Size() (объект хеш-индекса плюс его массивы) и Size() каждой
     строки пула (объект idPoolStr плюс буфер строки). Примечание: sizeof(idStrPool) отдельно
     не прибавляется.
[EN] Parameters: none. / [RU] Параметры: нет.
[EN] @return Total accounted memory size in bytes.
[RU] @return Общий учитываемый размер памяти в байтах.
*/
ID_INLINE size_t idStrPool::Size( void ) const {
	// [EN] Loop index over the pool list.
	// [RU] Индекс цикла по списку пула.
	int i;
	// [EN] Accumulated byte count.
	// [RU] Накопленный счётчик байт.
	size_t size;

	// [EN] Start with complete sizes of the list and hash index objects.
	// [RU] Начинаем с полных размеров объектов списка и хеш-индекса.
	size = pool.Size() + poolHash.Size();
	for ( i = 0; i < pool.Num(); i++ ) {
		// [EN] Add complete size (object header + buffer) of each pooled string.
		// [RU] Добавляем полный размер (заголовок объекта + буфер) каждой строки пула.
		size += pool[i]->Size();
	}
	return size;
}

#endif /* !__STRPOOL_H__ */
