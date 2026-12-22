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
#ifndef __STACK_H__
#define __STACK_H__

/*
===============================================================================

	Stack template

===============================================================================
*/

/*
===============================================================================

	[EN] Intrusive LIFO (last-in, first-out) stack over caller-owned elements.
	     The stack does not allocate or free elements; it builds a singly-linked
	     list through a pointer field located at byte offset nextOffset inside
	     each element. Add and Get both run in O(1) time.

	[RU] Интрузивный LIFO-стек (последним пришёл — первым ушёл) над элементами,
	     принадлежащими вызывающему коду. Стек не выделяет и не освобождает
	     элементы; односвязный список строится через поле-указатель, расположенное
	     по байтовому смещению nextOffset внутри каждого элемента. Add и Get
	     выполняются за O(1).

===============================================================================
*/

/*
[EN] Convenience macro that names the idStackTemplate specialization for elements of class `type`
     whose link member is called `next`. The member's byte offset is encoded as
     (int)&(((type*)NULL)->next), the classic offsetof-style expression.
[RU] Удобный макрос, задающий специализацию idStackTemplate для элементов класса `type`,
     у которых поле-ссылка называется `next`. Байтовое смещение поля кодируется выражением
     (int)&(((type*)NULL)->next) — классический приём в стиле offsetof.
[EN] @param type Element type stored in the stack; must have a member named `next` of type type*.
[RU] @param type Тип элемента, хранимого в стеке; должен иметь член `next` типа type*.
[EN] @param next Name of the embedded pointer member used as the next-element link.
[RU] @param next Имя встроенного поля-указателя, используемого как ссылка на следующий элемент.
*/
#define idStack( type, next )		idStackTemplate<type, (int)&(((type*)NULL)->next)>

/*
[EN] Intrusive LIFO stack template.
[RU] Шаблон интрузивного LIFO-стека.

[EN] @tparam type Element type stored in the stack; must contain a pointer member of type type*.
[RU] @tparam type Тип элемента, хранимого в стеке; должен содержать поле-указатель типа type*.

[EN] @tparam nextOffset Byte offset of the link member inside `type`; the stack overwrites this member while the element is stored.
[RU] @tparam nextOffset Байтовое смещение поля-ссылки внутри `type`; стек перезаписывает это поле, пока элемент находится в стеке.
*/
template< class type, int nextOffset >
class idStackTemplate {
public:
	// [EN] Constructs an empty stack.
	// [RU] Создаёт пустой стек.
	// [EN] Parameters: none.
	// [RU] Параметры: нет.
							idStackTemplate( void );

	// [EN] Pushes `element` onto the top of the stack in O(1).
	// [RU] Помещает `element` на вершину стека за O(1).
	// [EN] @param element Pointer to a caller-owned element whose link field at nextOffset is overwritten.
	// [RU] @param element Указатель на элемент вызывающего кода; его поле-ссылка по смещению nextOffset перезаписывается.
	void					Add( type *element );

	// [EN] Pops and returns the top element of the stack in O(1), or returns NULL if the stack is empty. The popped element's link field is reset to NULL.
	// [RU] Снимает и возвращает верхний элемент стека за O(1) либо возвращает NULL, если стек пуст. Поле-ссылка снятого элемента сбрасывается в NULL.
	// [EN] Parameters: none.
	// [RU] Параметры: нет.
	// [EN] @return Pointer to the removed top element, or NULL when empty.
	// [RU] @return Указатель на снятый верхний элемент или NULL, если стек пуст.
	type *					Get( void );

private:
	// [EN] Top of the stack: most recently added element, or NULL when empty.
	// [RU] Вершина стека: последний добавленный элемент или NULL, если стек пуст.
	type *					top;

	// [EN] Bottom (oldest) element still in the stack, or NULL when empty; maintained so Get can reset it to NULL when the last remaining element is popped. There is no public accessor for it.
	// [RU] Нижний (самый старый) элемент, всё ещё находящийся в стеке, или NULL, если стек пуст; хранится для того, чтобы Get мог сбросить его в NULL при снятии последнего оставшегося элемента. Публичного доступа к нему нет.
	type *					bottom;
};

/*
[EN] Internal helper macro; requires the template parameter `type` to be in scope.
     Yields an lvalue of type type* for the link pointer stored in `element` at byte offset nextOffset.
[RU] Внутренний вспомогательный макрос; требует, чтобы параметр шаблона `type` был в области видимости.
     Возвращает lvalue типа type* для указателя-ссылки, хранящегося в `element` по байтовому смещению nextOffset.
[EN] @param element Pointer to the element whose embedded link field is accessed.
[RU] @param element Указатель на элемент, к встроенному полю-ссылке которого идёт обращение.
*/
#define STACK_NEXT_PTR( element )		(*(type**)(((byte*)element)+nextOffset))

/*
[EN] idStackTemplate<type, nextOffset>::idStackTemplate
     Constructs an empty stack by setting top and bottom to NULL.
[RU] idStackTemplate<type, nextOffset>::idStackTemplate
     Создаёт пустой стек, устанавливая top и bottom в NULL.
[EN] @tparam type Element type stored in the stack.
[RU] @tparam type Тип элемента, хранимого в стеке.
[EN] @tparam nextOffset Byte offset of the link field inside `type`.
[RU] @tparam nextOffset Байтовое смещение поля-ссылки внутри `type`.
[EN] Parameters: none.
[RU] Параметры: нет.
*/
template< class type, int nextOffset >
idStackTemplate<type,nextOffset>::idStackTemplate( void ) {
	// [EN] An empty stack has no top, bottom or elements.
	// [RU] У пустого стека нет ни вершины, ни нижнего элемента, ни элементов.
	top = bottom = NULL;
}

/*
[EN] idStackTemplate<type, nextOffset>::Add
     Pushes `element` onto the stack. The element's embedded link pointer is set to the
     current top, `element` becomes the new top, and `bottom` is initialized on the first push.
     Assumes `element` is not already in this stack (no cycle detection is performed).
[RU] idStackTemplate<type, nextOffset>::Add
     Помещает `element` в стек. Встроенный указатель-ссылка элемента указывает на текущую
     вершину, `element` становится новой вершиной, а `bottom` инициализируется при первом
     добавлении. Предполагается, что `element` ещё не находится в этом стеке (защиты от
     циклов нет).
[EN] @tparam type Element type stored in the stack.
[RU] @tparam type Тип элемента, хранимого в стеке.
[EN] @tparam nextOffset Byte offset of the link field inside `type`.
[RU] @tparam nextOffset Байтовое смещение поля-ссылки внутри `type`.
[EN] @param element Pointer to the caller-owned element to push; its link field is overwritten.
[RU] @param element Указатель на добавляемый элемент вызывающего кода; его поле-ссылка перезаписывается.
[EN] @return Nothing (void).
[RU] @return Ничего (void).
*/
template< class type, int nextOffset >
void idStackTemplate<type,nextOffset>::Add( type *element ) {
	// [EN] Link the new element to the previous top (LIFO order).
	// [RU] Связываем новый элемент с предыдущей вершиной (порядок LIFO).
	STACK_NEXT_PTR(element) = top;
	// [EN] The new element becomes the new top.
	// [RU] Новый элемент становится новой вершиной.
	top = element;
	// [EN] If the stack was empty, remember this first element as the bottom.
	// [RU] Если стек был пуст, запоминаем этот первый элемент как нижний.
	if ( !bottom ) {
		bottom = element;
	}
}

/*
[EN] idStackTemplate<type, nextOffset>::Get
     Pops the top element from the stack and returns it, or returns NULL if the stack is empty.
     The returned element's link pointer is cleared to NULL; bottom is cleared when the last
     remaining element is popped. Runs in O(1).
[RU] idStackTemplate<type, nextOffset>::Get
     Снимает верхний элемент со стека и возвращает его либо возвращает NULL, если стек пуст.
     Указатель-ссылка возвращаемого элемента сбрасывается в NULL; bottom сбрасывается, когда
     снимается последний оставшийся элемент. Выполняется за O(1).
[EN] @tparam type Element type stored in the stack.
[RU] @tparam type Тип элемента, хранимого в стеке.
[EN] @tparam nextOffset Byte offset of the link field inside `type`.
[RU] @tparam nextOffset Байтовое смещение поля-ссылки внутри `type`.
[EN] Parameters: none.
[RU] Параметры: нет.
[EN] @return Pointer to the popped element, or NULL if the stack was empty.
[RU] @return Указатель на снятый элемент или NULL, если стек был пуст.
*/
template< class type, int nextOffset >
type *idStackTemplate<type,nextOffset>::Get( void ) {
	// [EN] Local copy of the current top, returned at the end (NULL if empty).
	// [RU] Локальная копия текущей вершины, возвращаемая в конце (NULL, если стек пуст).
	type *element;

	// [EN] Read the current top.
	// [RU] Читаем текущую вершину.
	element = top;
	if ( element ) {
		// [EN] Move top to the next element in the stack.
		// [RU] Перемещаем вершину на следующий элемент стека.
		top = STACK_NEXT_PTR(top);
		// [EN] If this was the bottom (last remaining) element, clear bottom.
		// [RU] Если это был нижний (последний оставшийся) элемент, очищаем bottom.
		if ( bottom == element ) {
			bottom = NULL;
		}
		// [EN] Clear the removed element's link pointer before returning it.
		// [RU] Очищаем указатель-ссылку снятого элемента перед возвратом.
		STACK_NEXT_PTR(element) = NULL;
	}
	return element;
}

#endif /* !__STACK_H__ */
