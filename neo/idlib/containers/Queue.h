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
#ifndef __QUEUE_H__
#define __QUEUE_H__

/*
===============================================================================

	Queue template

===============================================================================
*/

/*
===============================================================================

	[EN] Intrusive FIFO (first-in, first-out) queue over caller-owned elements.
	     The queue does not allocate or free elements; it builds a singly-linked
	     list through a pointer field located at byte offset nextOffset inside
	     each element. Add (push at tail) and Get (pop from head) run in O(1).

	[RU] Интрузивная FIFO-очередь (первым пришёл — первым ушёл) над элементами,
	     принадлежащими вызывающему коду. Очередь не выделяет и не освобождает
	     элементы; односвязный список строится через поле-указатель, расположенное
	     по байтовому смещению nextOffset внутри каждого элемента. Add (добавление в
	     хвост) и Get (извлечение из головы) выполняются за O(1).

===============================================================================
*/

/*
[EN] Convenience macro that names the idQueueTemplate specialization for elements of class `type`
     whose link member is called `next`. The member's byte offset is encoded as
     (int)&(((type*)NULL)->next), the classic offsetof-style expression.
[RU] Удобный макрос, задающий специализацию idQueueTemplate для элементов класса `type`,
     у которых поле-ссылка называется `next`. Байтовое смещение поля кодируется выражением
     (int)&(((type*)NULL)->next) — классический приём в стиле offsetof.
[EN] @param type Element type stored in the queue; must have a member named `next` of type type*.
[RU] @param type Тип элемента, хранимого в очереди; должен иметь член `next` типа type*.
[EN] @param next Name of the embedded pointer member used as the next-element link.
[RU] @param next Имя встроенного поля-указателя, используемого как ссылка на следующий элемент.
*/
#define idQueue( type, next )		idQueueTemplate<type, (int)&(((type*)NULL)->next)>

/*
[EN] Intrusive FIFO queue template.
[RU] Шаблон интрузивной FIFO-очереди.

[EN] @tparam type Element type stored in the queue; must contain a pointer member of type type*.
[RU] @tparam type Тип элемента, хранимого в очереди; должен содержать поле-указатель типа type*.

[EN] @tparam nextOffset Byte offset of the link member inside `type`; the queue overwrites this member while the element is stored.
[RU] @tparam nextOffset Байтовое смещение поля-ссылки внутри `type`; очередь перезаписывает это поле, пока элемент находится в очереди.
*/
template< class type, int nextOffset >
class idQueueTemplate {
public:
	// [EN] Constructs an empty queue.
	// [RU] Создаёт пустую очередь.
	// [EN] Parameters: none.
	// [RU] Параметры: нет.
							idQueueTemplate( void );

	// [EN] Appends `element` to the tail of the queue in O(1).
	// [RU] Добавляет `element` в хвост очереди за O(1).
	// [EN] @param element Pointer to a caller-owned element whose link field at nextOffset is overwritten.
	// [RU] @param element Указатель на элемент вызывающего кода; его поле-ссылка по смещению nextOffset перезаписывается.
	void					Add( type *element );

	// [EN] Removes and returns the element at the head of the queue in O(1), or returns NULL if the queue is empty. The removed element's link field is reset to NULL.
	// [RU] Извлекает и возвращает элемент из головы очереди за O(1) либо возвращает NULL, если очередь пуста. Поле-ссылка извлечённого элемента сбрасывается в NULL.
	// [EN] Parameters: none.
	// [RU] Параметры: нет.
	// [EN] @return Pointer to the removed head element, or NULL when empty.
	// [RU] @return Указатель на извлечённый головной элемент или NULL, если очередь пуста.
	type *					Get( void );

private:
	// [EN] First (oldest) element in the queue: the next element to be returned by Get, or NULL when empty.
	// [RU] Первый (самый старый) элемент очереди: следующий элемент, который вернёт Get, или NULL, если очередь пуста.
	type *					first;

	// [EN] Last (most recently added) element in the queue, or NULL when empty; used to append in O(1).
	// [RU] Последний (самый недавно добавленный) элемент очереди или NULL, если очередь пуста; используется для добавления за O(1).
	type *					last;
};

/*
[EN] Internal helper macro; requires the template parameter `type` to be in scope.
     Yields an lvalue of type type* for the link pointer stored in `element` at byte offset nextOffset.
[RU] Внутренний вспомогательный макрос; требует, чтобы параметр шаблона `type` был в области видимости.
     Возвращает lvalue типа type* для указателя-ссылки, хранящегося в `element` по байтовому смещению nextOffset.
[EN] @param element Pointer to the element whose embedded link field is accessed.
[RU] @param element Указатель на элемент, к встроенному полю-ссылке которого идёт обращение.
*/
#define QUEUE_NEXT_PTR( element )		(*((type**)(((byte*)element)+nextOffset)))

/*
[EN] idQueueTemplate<type, nextOffset>::idQueueTemplate
     Constructs an empty queue by setting first and last to NULL.
[RU] idQueueTemplate<type, nextOffset>::idQueueTemplate
     Создаёт пустую очередь, устанавливая first и last в NULL.
[EN] @tparam type Element type stored in the queue.
[RU] @tparam type Тип элемента, хранимого в очереди.
[EN] @tparam nextOffset Byte offset of the link field inside `type`.
[RU] @tparam nextOffset Байтовое смещение поля-ссылки внутри `type`.
[EN] Parameters: none.
[RU] Параметры: нет.
*/
template< class type, int nextOffset >
idQueueTemplate<type,nextOffset>::idQueueTemplate( void ) {
	// [EN] An empty queue has no first or last element.
	// [RU] У пустой очереди нет ни первого, ни последнего элемента.
	first = last = NULL;
}

/*
[EN] idQueueTemplate<type, nextOffset>::Add
     Appends `element` to the tail of the queue. The element's link pointer is set to NULL,
     the previous last element (if any) is linked to the new element, otherwise the new element
     becomes the first one; finally `last` is updated to the new element.
     Assumes `element` is not already in this queue (no cycle detection is performed).
[RU] idQueueTemplate<type, nextOffset>::Add
     Добавляет `element` в хвост очереди. Указатель-ссылка элемента сбрасывается в NULL,
     предыдущий последний элемент (если есть) связывается с новым элементом, иначе новый
     элемент становится первым; в конце `last` переводится на новый элемент.
     Предполагается, что `element` ещё не находится в этой очереди (защиты от циклов нет).
[EN] @tparam type Element type stored in the queue.
[RU] @tparam type Тип элемента, хранимого в очереди.
[EN] @tparam nextOffset Byte offset of the link field inside `type`.
[RU] @tparam nextOffset Байтовое смещение поля-ссылки внутри `type`.
[EN] @param element Pointer to the caller-owned element to append; its link field is overwritten.
[RU] @param element Указатель на добавляемый элемент вызывающего кода; его поле-ссылка перезаписывается.
[EN] @return Nothing (void).
[RU] @return Ничего (void).
*/
template< class type, int nextOffset >
void idQueueTemplate<type,nextOffset>::Add( type *element ) {
	// [EN] New tail has no next element.
	// [RU] У нового хвоста нет следующего элемента.
	QUEUE_NEXT_PTR(element) = NULL;
	if ( last ) {
		// [EN] Link the old tail to the new element.
		// [RU] Связываем старый хвост с новым элементом.
		QUEUE_NEXT_PTR(last) = element;
	} else {
		// [EN] Queue was empty: the new element is also the first element.
		// [RU] Очередь была пуста: новый элемент одновременно становится первым.
		first = element;
	}
	// [EN] The new element is always the new tail.
	// [RU] Новый элемент всегда становится новым хвостом.
	last = element;
}

/*
[EN] idQueueTemplate<type, nextOffset>::Get
     Removes the head element from the queue and returns it, or returns NULL if the queue is empty.
     The removed element's link pointer is cleared to NULL; last is cleared when the only
     remaining element is removed. Runs in O(1).
[RU] idQueueTemplate<type, nextOffset>::Get
     Извлекает головной элемент из очереди и возвращает его либо возвращает NULL, если очередь
     пуста. Указатель-ссылка извлечённого элемента сбрасывается в NULL; last сбрасывается,
     когда извлекается единственный оставшийся элемент. Выполняется за O(1).
[EN] @tparam type Element type stored in the queue.
[RU] @tparam type Тип элемента, хранимого в очереди.
[EN] @tparam nextOffset Byte offset of the link field inside `type`.
[RU] @tparam nextOffset Байтовое смещение поля-ссылки внутри `type`.
[EN] Parameters: none.
[RU] Параметры: нет.
[EN] @return Pointer to the removed head element, or NULL if the queue was empty.
[RU] @return Указатель на извлечённый головной элемент или NULL, если очередь была пуста.
*/
template< class type, int nextOffset >
type *idQueueTemplate<type,nextOffset>::Get( void ) {
	// [EN] Local copy of the current head, returned at the end (NULL if empty).
	// [RU] Локальная копия текущей головы, возвращаемая в конце (NULL, если очередь пуста).
	type *element;

	// [EN] Read the current head.
	// [RU] Читаем текущую голову.
	element = first;
	if ( element ) {
		// [EN] Move first to the next element in the queue.
		// [RU] Перемещаем first на следующий элемент очереди.
		first = QUEUE_NEXT_PTR(first);
		// [EN] If this was the last (only remaining) element, clear last.
		// [RU] Если это был последний (единственный оставшийся) элемент, очищаем last.
		if ( last == element ) {
			last = NULL;
		}
		// [EN] Clear the removed element's link pointer before returning it.
		// [RU] Очищаем указатель-ссылку извлечённого элемента перед возвратом.
		QUEUE_NEXT_PTR(element) = NULL;
	}
	return element;
}

#endif /* !__QUEUE_H__ */
