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
// [EN] Translation of the file banner: events are used for scheduling tasks and for linking script commands.
// [RU] Перевод баннера файла: события используются для планирования задач и связи со скриптовыми командами.
sys_event.cpp

Event are used for scheduling tasks and for linking script commands.

*/

// [EN] Precompiled header (must be first).
// [RU] Предкомпилированный заголовок (должен идти первым).
#include "../../idlib/precompiled.h"
// [EN] End of the precompiled part.
// [RU] Конец части с предкомпилированным заголовком.
#pragma hdrstop

// [EN] Game header: idEvent, idEventDef, idClass, gameLocal.
// [RU] Заголовок игры: idEvent, idEventDef, idClass, gameLocal.
#include "../Game_local.h"

// [EN] MAX_EVENTSPERFRAME: event system aborts if more than this many events run in one frame (protection against infinite script loops).
// [RU] MAX_EVENTSPERFRAME: система событий прерывается, если за кадр выполняется больше этого числа событий (защита от бесконечных циклов скриптов).
#define MAX_EVENTSPERFRAME			4096
// [EN] Original comment: CREATE_EVENT_CODE enables code generation for event callbacks (disabled by default).
// [RU] Комментарий оригинала: CREATE_EVENT_CODE включает генерацию кода обработчиков событий (по умолчанию выключено).
//#define CREATE_EVENT_CODE

// [EN] Section marker: idEventDef — describes one script event (name, argument format, return type).
// [RU] Маркер секции: idEventDef — описывает одно скриптовое событие (имя, формат аргументов, тип возврата).
/***********************************************************************

  idEventDef

***********************************************************************/

// [EN] eventDefList: all registered event definitions, indexed by event number.
// [RU] eventDefList: все зарегистрированные определения событий, индексированные номером события.
idEventDef *idEventDef::eventDefList[MAX_EVENTS];
// [EN] numEventDefs: count of registered event definitions.
// [RU] numEventDefs: число зарегистрированных определений событий.
int idEventDef::numEventDefs = 0;

// [EN] eventError: set when a definition is invalid; halts initialization.
// [RU] eventError: выставляется при неверном определении; останавливает инициализацию.
static bool eventError = false;
// [EN] eventErrorMsg: text of the definition error.
// [RU] eventErrorMsg: текст ошибки определения.
static char eventErrorMsg[ 128 ];

// [EN] idEventDef constructor banner.
// [RU] Баннер конструктора idEventDef.
/*
================
idEventDef::idEventDef
================
*/
// [EN] idEventDef::idEventDef: parses the format string, validates argument count/types and registers the event (duplicates with identical format/return type are merged).
// [RU] idEventDef::idEventDef: разбирает строку формата, проверяет число и типы аргументов и регистрирует событие (дубликаты с одинаковым форматом и типом возврата сливаются).
idEventDef::idEventDef( const char *command, const char *formatspec, char returnType ) {
// [EN] ev: local pointer used when merging duplicates.
// [RU] ev: локальный указатель при слиянии дубликатов.
	idEventDef		*ev;
// [EN] i: loop index.
// [RU] i: индекс цикла.
	int				i;
// [EN] bits: bit mask of which arguments are floats.
// [RU] bits: битовая маска, какие аргументы — float.
	unsigned int	bits;

	assert( command );
	assert( !idEvent::initialized );

// [EN] Original comment: allow NULL to indicate no args, but always store it as "" so we never check for it.
// [RU] Комментарий оригинала: разрешить NULL как отсутствие аргументов, но всегда сохранять как "", чтобы не проверять.
	// Allow NULL to indicate no args, but always store it as ""
	// so we don't have to check for it.
// [EN] NULL formatspec: treat as empty string.
// [RU] NULL-формат: считать пустой строкой.
	if ( !formatspec ) {
		formatspec = "";
	}
	
// [EN] name: event command name.
// [RU] name: имя команды события.
	this->name = command;
// [EN] formatspec: argument format string.
// [RU] formatspec: строка формата аргументов.
	this->formatspec = formatspec;
// [EN] returnType: return value type.
// [RU] returnType: тип возвращаемого значения.
	this->returnType = returnType;

// [EN] numargs: number of arguments, length of formatspec.
// [RU] numargs: число аргументов, длина строки формата.
	numargs = strlen( formatspec );
// [EN] D_EVENT_MAXARGS: maximum number of event arguments.
// [RU] D_EVENT_MAXARGS: максимальное число аргументов события.
	assert( numargs <= D_EVENT_MAXARGS );
// [EN] Too many args: set eventError and record message.
// [RU] Слишком много аргументов: выставить eventError и записать сообщение.
	if ( numargs > D_EVENT_MAXARGS ) {
		eventError = true;
		sprintf( eventErrorMsg, "idEventDef::idEventDef : Too many args for '%s' event.", name );
// [EN] eventErrorMsg: formatted overflow message.
// [RU] eventErrorMsg: отформатированное сообщение о переполнении.
		return;
// [EN] Early return: the event is not registered.
// [RU] Ранний возврат: событие не регистрируется.
	}

	// make sure the format for the args is valid, calculate the formatspecindex, and the offsets for each arg
// [EN] bits/argsize/argOffset: bookkeeping while parsing formatspec.
// [RU] bits/argsize/argOffset: учёт при разборе строки формата.
	bits = 0;
	argsize = 0;
	memset( argOffset, 0, sizeof( argOffset ) );
// [EN] Loop over every argument character in formatspec.
// [RU] Цикл по каждому символу аргумента в строке формата.
	for( i = 0; i < numargs; i++ ) {
// [EN] argOffset[i]: byte offset of argument i inside the packed argument data.
// [RU] argOffset[i]: смещение в байтах аргумента i внутри упакованных данных.
		argOffset[ i ] = argsize;
		switch( formatspec[ i ] ) {
// [EN] D_EVENT_FLOAT: float argument, 4 bytes, sets its bit.
// [RU] D_EVENT_FLOAT: аргумент float, 4 байта, выставляет бит.
		case D_EVENT_FLOAT :
			bits |= 1 << i;
			argsize += sizeof( float );
			break;

// [EN] D_EVENT_INTEGER: integer argument, 4 bytes.
// [RU] D_EVENT_INTEGER: аргумент int, 4 байта.
		case D_EVENT_INTEGER :
			argsize += sizeof( int );
			break;

// [EN] D_EVENT_VECTOR: 3D vector argument, 12 bytes.
// [RU] D_EVENT_VECTOR: аргумент 3D-вектора, 12 байт.
		case D_EVENT_VECTOR :
			argsize += sizeof( idVec3 );
			break;

// [EN] D_EVENT_STRING: fixed-size string argument.
// [RU] D_EVENT_STRING: аргумент фиксированной строки.
		case D_EVENT_STRING :
// [EN] MAX_STRING_LEN: size reserved for a string argument.
// [RU] MAX_STRING_LEN: место, зарезервированное под строковый аргумент.
			argsize += MAX_STRING_LEN;
			break;

// [EN] D_EVENT_ENTITY: entity pointer argument.
// [RU] D_EVENT_ENTITY: аргумент-указатель на сущность.
		case D_EVENT_ENTITY :
// [EN] idEntityPtr: safe entity reference.
// [RU] idEntityPtr: безопасная ссылка на сущность.
			argsize += sizeof( idEntityPtr<idEntity> );
			break;

// [EN] D_EVENT_ENTITY_NULL: entity argument that may be NULL.
// [RU] D_EVENT_ENTITY_NULL: аргумент-сущность, который может быть NULL.
		case D_EVENT_ENTITY_NULL :
			argsize += sizeof( idEntityPtr<idEntity> );
			break;

// [EN] D_EVENT_TRACE: trace result argument (trace_t plus material name plus flag).
// [RU] D_EVENT_TRACE: аргумент результата трассировки (trace_t плюс имя материала и флаг).
		case D_EVENT_TRACE :
// [EN] sizeof(trace_t)+MAX_STRING_LEN+sizeof(bool): full packed trace size.
// [RU] sizeof(trace_t)+MAX_STRING_LEN+sizeof(bool): полный упакованный размер трассировки.
			argsize += sizeof( trace_t ) + MAX_STRING_LEN + sizeof( bool );
			break;

// [EN] Invalid format char: set eventError and record message.
// [RU] Неверный символ формата: выставить eventError и записать сообщение.
		default :
			eventError = true;
// [EN] eventErrorMsg: formatted invalid-format message.
// [RU] eventErrorMsg: отформатированное сообщение о неверном формате.
			sprintf( eventErrorMsg, "idEventDef::idEventDef : Invalid arg format '%s' string for '%s' event.", formatspec, name );
			return;
			break;
		}
	}

	// calculate the formatspecindex
// [EN] formatspecIndex: packed lookup key combining argument count and float-bit mask.
// [RU] formatspecIndex: упакованный ключ поиска, объединяющий число аргументов и битовую маску float.
	formatspecIndex = ( 1 << ( numargs + D_EVENT_MAXARGS ) ) | bits;

	// go through the list of defined events and check for duplicates
	// and mismatched format strings
// [EN] eventnum: index assigned to this event.
// [RU] eventnum: индекс, присвоенный этому событию.
	eventnum = numEventDefs;
// [EN] Scan the registered list for duplicates.
// [RU] Поиск дубликатов в зарегистрированном списке.
	for( i = 0; i < eventnum; i++ ) {
		ev = eventDefList[ i ];
// [EN] strcmp: compare command names.
// [RU] strcmp: сравнить имена команд.
		if ( strcmp( command, ev->name ) == 0 ) {
// [EN] Same name but different format: error.
// [RU] Тот же но разный формат: ошибка.
			if ( strcmp( formatspec, ev->formatspec ) != 0 ) {
				eventError = true;
				sprintf( eventErrorMsg, "idEvent '%s' defined twice with same name but differing format strings ('%s'!='%s').",
					command, formatspec, ev->formatspec );
				return;
			}

// [EN] Same name but different return type: error.
// [RU] Тот же но другой тип возврата: ошибка.
			if ( ev->returnType != returnType ) {
				eventError = true;
				sprintf( eventErrorMsg, "idEvent '%s' defined twice with same name but differing return types ('%c'!='%c').",
					command, returnType, ev->returnType );
				return;
			}
			// Don't bother putting the duplicate event in list.
// [EN] Duplicate kept: reuse the first event number (this is the original oddity — a "duplicate" definition reuses the old index instead of adding a new one).
// [RU] Дубликат сохранён: переиспользовать старый номер события (это исходная странность — "дубликат" определения переиспользует старый индекс вместо добавления нового).
			eventnum = ev->eventnum;
			return;
		}
	}

// [EN] ev: this pointer used for registration.
// [RU] ev: указатель this, используемый для регистрации.
	ev = this;

// [EN] MAX_EVENTS: hard limit on registered events.
// [RU] MAX_EVENTS: жёсткий предел на число зарегистрированных событий.
	if ( numEventDefs >= MAX_EVENTS ) {
// [EN] Too many events: set eventError.
// [RU] Слишком много событий: выставить eventError.
		eventError = true;
		sprintf( eventErrorMsg, "numEventDefs >= MAX_EVENTS" );
		return;
	}
// [EN] Register this definition and increment the counter.
// [RU] Зарегистрировать это определение и увеличить счётчик.
	eventDefList[numEventDefs] = ev;
	numEventDefs++;
}

// [EN] idEventDef::NumEventCommands: returns the number of registered events.
// [RU] idEventDef::NumEventCommands: возвращает число зарегистрированных событий.
/*
================
idEventDef::NumEventCommands
================
*/
// [EN] NumEventCommands: return the global count.
// [RU] NumEventCommands: вернуть глобальный счётчик.
int	idEventDef::NumEventCommands( void ) {
	return numEventDefs;
// [EN] numEventDefs: count.
// [RU] numEventDefs: число.
}

// [EN] idEventDef::GetEventCommand: returns the definition for an event number.
// [RU] idEventDef::GetEventCommand: возвращает определение для номера события.
/*
================
idEventDef::GetEventCommand
================
*/
// [EN] GetEventCommand: index into eventDefList.
// [RU] GetEventCommand: индекс в eventDefList.
const idEventDef *idEventDef::GetEventCommand( int eventnum ) {
// [EN] eventDefList[eventnum]: the definition.
// [RU] eventDefList[eventnum]: определение.
	return eventDefList[ eventnum ];
}

// [EN] idEventDef::FindEvent: finds a definition by name.
// [RU] idEventDef::FindEvent: находит определение по имени.
/*
================
idEventDef::FindEvent
================
*/
// [EN] FindEvent: linear search over registered definitions by name.
// [RU] FindEvent: линейный поиск зарегистрированных определений по имени.
const idEventDef *idEventDef::FindEvent( const char *name ) {
	idEventDef	*ev;
	int			num;
	int			i;

// [EN] name: event name to find.
// [RU] name: имя события для поиска.
	assert( name );

// [EN] num: copy of the count.
// [RU] num: копия счёта.
	num = numEventDefs;
	for( i = 0; i < num; i++ ) {
		ev = eventDefList[ i ];
		if ( strcmp( name, ev->name ) == 0 ) {
			return ev;
		}
	}

	return NULL;
// [EN] Not found: return NULL.
// [RU] Не найдено: вернуть NULL.
}

// [EN] Section marker: idEvent — the runtime event object (payload + scheduling).
// [RU] Маркер секции: idEvent — объект события времени выполнения (полезная нагрузка + планирование).
/***********************************************************************

  idEvent

***********************************************************************/

// [EN] FreeEvents: list of unused event objects.
// [RU] FreeEvents: список неиспользуемых объектов событий.
static idLinkList<idEvent> FreeEvents;
// [EN] EventQueue: queue of events waiting to be processed, ordered by time.
// [RU] EventQueue: очередь событий, ожидающих обработки, упорядоченная по времени.
static idLinkList<idEvent> EventQueue;
// [EN] EventPool: preallocated array of all event objects.
// [RU] EventPool: предварительно выделенный массив всех объектов событий.
static idEvent EventPool[ MAX_EVENTS ];

// [EN] initialized: true after idEvent::Init.
// [RU] initialized: true после idEvent::Init.
bool idEvent::initialized = false;
// [EN] eventDataAllocator: block allocator for packed argument data.
// [RU] eventDataAllocator: блочный аллокатор для упакованных данных аргументов.

idDynamicBlockAlloc<byte, 16 * 1024, 256>	idEvent::eventDataAllocator;

// [EN] idEvent destructor banner.
// [RU] Баннер деструктора idEvent.
/*
================
idEvent::~idEvent()
================
*/
// [EN] idEvent::~idEvent: frees the argument data.
// [RU] idEvent::~idEvent: освобождает данные аргументов.
idEvent::~idEvent() {
// [EN] Free: return the event to the free pool.
// [RU] Free: вернуть событие в свободный пул.
	Free();
}

// [EN] idEvent::Alloc banner.
// [RU] Баннер idEvent::Alloc.
/*
================
idEvent::Alloc
================
*/
// [EN] idEvent::Alloc: takes an event from the free pool, fills its data from a va_list and validates argument types.
// [RU] idEvent::Alloc: берёт событие из свободного пула, заполняет его данные из va_list и проверяет типы аргументов.
idEvent *idEvent::Alloc( const idEventDef *evdef, int numargs, va_list args ) {
// [EN] ev: the allocated event.
// [RU] ev: выделенное событие.
	idEvent		*ev;
// [EN] size: size of packed argument data.
// [RU] size: размер упакованных данных аргументов.
	size_t		size;
// [EN] format: the event argument format string.
// [RU] format: строка формата аргументов события.
	const char	*format;
// [EN] arg: current argument from va_list.
// [RU] arg: текущий аргумент из va_list.
	idEventArg	*arg;
// [EN] dataPtr: write position inside ev->data.
// [RU] dataPtr: позиция записи внутри ev->data.
	byte		*dataPtr;
// [EN] i: argument index.
// [RU] i: индекс аргумента.
	int			i;
// [EN] materialName: name of a trace material (saved as string for save games).
// [RU] materialName: имя материала трассировки (сохраняется как строку для сохранений).
	const char	*materialName;

// [EN] Empty free pool: fatal error.
// [RU] Пустой свободный пул: фатальная ошибка.
	if ( FreeEvents.IsListEmpty() ) {
		gameLocal.Error( "idEvent::Alloc : No more free events" );
	}

// [EN] ev: take the next free event.
// [RU] ev: взять следующее свободное событие.
	ev = FreeEvents.Next();
// [EN] Remove it from the free list.
// [RU] Удалить его из свободного списка.
	ev->eventNode.Remove();

// [EN] Store the event definition.
// [RU] Сохранить определение события.
	ev->eventdef = evdef;

// [EN] Argument count must match the definition.
// [RU] Число аргументов должно совпадать с определением.
	if ( numargs != evdef->GetNumArgs() ) {
		gameLocal.Error( "idEvent::Alloc : Wrong number of args for '%s' event.", evdef->GetName() );
	}

// [EN] Allocate packed data if there are arguments.
// [RU] Выделить упакованные данные, если есть аргументы.
	size = evdef->GetArgSize();
	if ( size ) {
		ev->data = eventDataAllocator.Alloc( size );
		memset( ev->data, 0, size );
	} else {
// [EN] No arguments: data stays NULL.
// [RU] Нет аргументов: data остаётся NULL.
		ev->data = NULL;
	}

// [EN] Get the format string.
// [RU] Получить строку формата.
	format = evdef->GetArgFormat();
// [EN] Loop over arguments.
// [RU] Цикл по аргументам.
	for( i = 0; i < numargs; i++ ) {
// [EN] va_arg: fetch the next idEventArg.
// [RU] va_arg: получить следующий idEventArg.
		arg = va_arg( args, idEventArg * );
// [EN] Type check: report an error unless it is a NULL entity/trace passed as integer 0 (original quirk).
// [RU] Проверка типа: сообщить об ошибке, если только не NULL-сущность/трассировка, переданная как целое 0 (особенность оригинала).
		if ( format[ i ] != arg->type ) {
			// when NULL is passed in for an entity, it gets cast as an integer 0, so don't give an error when it happens
			if ( !( ( ( format[ i ] == D_EVENT_TRACE ) || ( format[ i ] == D_EVENT_ENTITY ) ) && ( arg->type == 'd' ) && ( arg->value == 0 ) ) ) {
				gameLocal.Error( "idEvent::Alloc : Wrong type passed in for arg # %d on '%s' event.", i, evdef->GetName() );
			}
		}

// [EN] Write position for this argument.
// [RU] Позиция записи для этого аргумента.
		dataPtr = &ev->data[ evdef->GetArgOffset( i ) ];

// [EN] Switch on argument format.
// [RU] Переключение по формату аргумента.
		switch( format[ i ] ) {
// [EN] Float/Integer: store the int value.
// [RU] Float/Integer: сохранить значение int.
		case D_EVENT_FLOAT :
		case D_EVENT_INTEGER :
// [EN] Store the raw int bits.
// [RU] Сохранить сырые биты int.
			*reinterpret_cast<int *>( dataPtr ) = arg->value;
			break;

// [EN] Vector: copy the idVec3 if present.
// [RU] Vector: скопировать idVec3, если присутствует.
		case D_EVENT_VECTOR :
// [EN] arg->value is a pointer to the vector.
// [RU] arg->value — указатель на вектор.
			if ( arg->value ) {
				*reinterpret_cast<idVec3 *>( dataPtr ) = *reinterpret_cast<const idVec3 *>( arg->value );
			}
			break;

// [EN] String: copy with length limit.
// [RU] String: скопировать с ограничением длины.
		case D_EVENT_STRING :
			if ( arg->value ) {
// [EN] Copynz: safe bounded copy.
// [RU] Copynz: безопасная ограниченная копия.
				idStr::Copynz( reinterpret_cast<char *>( dataPtr ), reinterpret_cast<const char *>( arg->value ), MAX_STRING_LEN );
			}
			break;

// [EN] Entity/EntityNull: store the pointer.
// [RU] Entity/EntityNull: сохранить указатель.
		case D_EVENT_ENTITY :
		case D_EVENT_ENTITY_NULL :
// [EN] Cast to idEntityPtr and store.
// [RU] Привести к idEntityPtr и сохранить.
			*reinterpret_cast< idEntityPtr<idEntity> * >( dataPtr ) = reinterpret_cast<idEntity *>( arg->value );
			break;

// [EN] Trace: copy flag, trace_t and material name.
// [RU] Trace: скопировать флаг, trace_t и имя материала.
		case D_EVENT_TRACE :
			if ( arg->value ) {
// [EN] flag = true means valid trace.
// [RU] flag = true означает валидную трассировку.
				*reinterpret_cast<bool *>( dataPtr ) = true;
// [EN] Copy the trace_t structure.
// [RU] Скопировать структуру trace_t.
				*reinterpret_cast<trace_t *>( dataPtr + sizeof( bool ) ) = *reinterpret_cast<const trace_t *>( arg->value );

// [EN] Original comment: save off the material as a string since the pointer won't be valid in save games.
// [RU] Комментарий оригинала: сохранить материал как строку, так как указатель недействителен в сохранениях.
				// save off the material as a string since the pointer won't be valid in save games.
				// since we save off the entire trace_t structure, if the material is NULL here,
				// it will be NULL when we process it, so we don't need to save off anything in that case.
// [EN] If the trace has a material, save its name.
// [RU] Если у трассировки есть материал, сохранить его имя.
				if ( reinterpret_cast<const trace_t *>( arg->value )->c.material ) {
					materialName = reinterpret_cast<const trace_t *>( arg->value )->c.material->GetName();
					idStr::Copynz( reinterpret_cast<char *>( dataPtr + sizeof( bool ) + sizeof( trace_t ) ), materialName, MAX_STRING_LEN );
				}
// [EN] flag = false means no trace.
// [RU] flag = false означает отсутствие трассировки.
			} else {
				*reinterpret_cast<bool *>( dataPtr ) = false;
			}
			break;

// [EN] Invalid format: error.
// [RU] Неверный формат: ошибка.
		default :
			gameLocal.Error( "idEvent::Alloc : Invalid arg format '%s' string for '%s' event.", format, evdef->GetName() );
			break;
		}
	}

// [EN] Return the allocated event.
// [RU] Вернуть выделенное событие.
	return ev;
}

/*
================
idEvent::CopyArgs
================
// [EN] idEvent::CopyArgs banner.
// [RU] Баннер idEvent::CopyArgs.
*/
// [EN] idEvent::CopyArgs: copies argument values into an int array (used to call ProcessEventArgPtr).
// [RU] idEvent::CopyArgs: копирует значения аргументов в массив int (для вызова ProcessEventArgPtr).
void idEvent::CopyArgs( const idEventDef *evdef, int numargs, va_list args, int data[ D_EVENT_MAXARGS ] ) {
	int			i;
	const char	*format;
	idEventArg	*arg;

// [EN] format: argument format.
// [RU] format: формат аргументов.
	format = evdef->GetArgFormat();
// [EN] Argument count check.
// [RU] Проверка числа аргументов.
	if ( numargs != evdef->GetNumArgs() ) {
		gameLocal.Error( "idEvent::CopyArgs : Wrong number of args for '%s' event.", evdef->GetName() );
	}

// [EN] Loop and copy each arg->value into data[i].
// [RU] Цикл и копирование каждого arg->value в data[i].
	for( i = 0; i < numargs; i++ ) {
		arg = va_arg( args, idEventArg * );
		if ( format[ i ] != arg->type ) {
			// when NULL is passed in for an entity, it gets cast as an integer 0, so don't give an error when it happens
			if ( !( ( ( format[ i ] == D_EVENT_TRACE ) || ( format[ i ] == D_EVENT_ENTITY ) ) && ( arg->type == 'd' ) && ( arg->value == 0 ) ) ) {
				gameLocal.Error( "idEvent::CopyArgs : Wrong type passed in for arg # %d on '%s' event.", i, evdef->GetName() );
			}
		}

// [EN] Store the raw value.
// [RU] Сохранить сырое значение.
		data[ i ] = arg->value;
	}
}

/*
================
idEvent::Free
================
// [EN] idEvent::Free banner.
// [RU] Баннер idEvent::Free.
*/
// [EN] idEvent::Free: release the packed data and return the event to the free list.
// [RU] idEvent::Free: освободить упакованные данные и вернуть событие в свободный список.
void idEvent::Free( void ) {
// [EN] Free packed data if present.
// [RU] Освободить упакованные данные, если есть.
	if ( data ) {
		eventDataAllocator.Free( data );
		data = NULL;
	}

// [EN] Clear event definition.
// [RU] Очистить определение события.
	eventdef	= NULL;
// [EN] time = 0.
// [RU] time = 0.
	time		= 0;
// [EN] object = NULL.
// [RU] object = NULL.
	object		= NULL;
// [EN] typeinfo = NULL.
// [RU] typeinfo = NULL.
	typeinfo	= NULL;

// [EN] Add to the end of the free list.
// [RU] Добавить в конец свободного списка.
	eventNode.SetOwner( this );
	eventNode.AddToEnd( FreeEvents );
}

// [EN] idEvent::Schedule banner.
// [RU] Баннер idEvent::Schedule.
/*
================
idEvent::Schedule
================
*/
// [EN] idEvent::Schedule: insert this event into the time-ordered queue for a given object.
// [RU] idEvent::Schedule: вставить это событие в упорядоченную по времени очередь для заданного объекта.
void idEvent::Schedule( idClass *obj, const idTypeInfo *type, int time ) {
// [EN] event: walker for the queue.
// [RU] event: ходок по очереди.
	idEvent *event;

// [EN] initialized check (debug guard).
// [RU] Проверка initialized (отладочный страж).
	assert( initialized );
	if ( !initialized ) {
		return;
	}

// [EN] Store the target object.
// [RU] Сохранить целевой объект.
	object = obj;
// [EN] Store the type info.
// [RU] Сохранить информацию о типе.
	typeinfo = type;

// [EN] Original comment: wraps after 24 days...like I care. ;)
// [RU] Комментарий оригинала: зацикливается через 24 дня... мне всё равно. ;)
	// wraps after 24 days...like I care. ;)
// [EN] Fire time = game time + delay.
// [RU] Время срабатывания = игровое время + задержка.
	this->time = gameLocal.time + time;

// [EN] Remove from any current list.
// [RU] Удалить из любого текущего списка.
	eventNode.Remove();

// [EN] Walk the queue to find the insertion point.
// [RU] Пройти по очереди, чтобы найти точку вставки.
	event = EventQueue.Next();
// [EN] Stop at the first event with a later time.
// [RU] Остановиться на первом событии с более поздним временем.
	while( ( event != NULL ) && ( this->time >= event->time ) ) {
		event = event->eventNode.Next();
	}

// [EN] Insert before the found event.
// [RU] Вставить перед найденным событием.
	if ( event ) {
		eventNode.InsertBefore( event->eventNode );
	} else {
// [EN] Otherwise append to the end.
// [RU] Иначе добавить в конец.
		eventNode.AddToEnd( EventQueue );
	}
}

/*
================
idEvent::CancelEvents
================
// [EN] idEvent::CancelEvents banner.
// [RU] Баннер idEvent::CancelEvents.
*/
// [EN] idEvent::CancelEvents: removes queued events for a given object, optionally filtered by event definition.
// [RU] idEvent::CancelEvents: удаляет из очереди события для данного объекта, опционально отфильтрованные по определению события.
void idEvent::CancelEvents( const idClass *obj, const idEventDef *evdef ) {
// [EN] event: walker.
// [RU] event: ходок.
	idEvent *event;
// [EN] next: next event (needed because current may be freed).
// [RU] next: следующее событие (нужно, так как текущее может быть освобождено).
	idEvent *next;

// [EN] Not initialized: nothing to do.
// [RU] Не инициализировано: делать нечего.
	if ( !initialized ) {
		return;
	}

// [EN] Loop over the queue.
// [RU] Цикл по очереди.
	for( event = EventQueue.Next(); event != NULL; event = next ) {
// [EN] Save next before possibly freeing current.
// [RU] Сохранить следующее, прежде чем возможно освободить текущее.
		next = event->eventNode.Next();
// [EN] Match object, and match event definition if one was given.
// [RU] Совпадение по объекту, и совпадение по определению события, если оно задано.
		if ( event->object == obj ) {
			if ( !evdef || ( evdef == event->eventdef ) ) {
// [EN] Free the matching event.
// [RU] Освободить подходящее событие.
				event->Free();
			}
		}
	}
}

/*
================
idEvent::ClearEventList
================
// [EN] idEvent::ClearEventList banner.
// [RU] Баннер idEvent::ClearEventList.
*/
// [EN] idEvent::ClearEventList: clear both lists and return every pooled event to the free list.
// [RU] idEvent::ClearEventList: очистить оба списка и вернуть каждый объект из пула в свободный список.
void idEvent::ClearEventList( void ) {
// [EN] i: pool index.
// [RU] i: индекс пула.
	int i;

	//
	// initialize lists
	//
// [EN] Clear both lists.
// [RU] Очистить оба списка.
	FreeEvents.Clear();
	EventQueue.Clear();
   
	// 
	// add the events to the free list
	//
// [EN] Return every pooled event to the free list.
// [RU] Вернуть каждый объект из пула в свободный список.
	for( i = 0; i < MAX_EVENTS; i++ ) {
		EventPool[ i ].Free();
	}
}

/*
================
idEvent::ServiceEvents
================
*/
// [EN] idEvent::ServiceEvents: process all due events from the queue (the main event dispatch loop).
// [RU] idEvent::ServiceEvents: обработать все наступившие события из очереди (главный цикл диспетчеризации событий).
void idEvent::ServiceEvents( void ) {
// [EN] event: current event.
// [RU] event: текущее событие.
	idEvent		*event;
// [EN] num: events processed this frame (for overflow detection).
// [RU] num: число обработанных событий в этом кадре (для обнаружения переполнения).
	int			num;
// [EN] args: unpacked argument values.
// [RU] args: распакованные значения аргументов.
	int			args[ D_EVENT_MAXARGS ];
// [EN] offset: byte offset inside ev->data.
// [RU] offset: смещение в байтах внутри ev->data.
	int			offset;
// [EN] i: argument index.
// [RU] i: индекс аргумента.
	int			i;
// [EN] numargs: number of arguments.
// [RU] numargs: число аргументов.
	int			numargs;
// [EN] formatspec: format string.
// [RU] formatspec: строка формата.
	const char	*formatspec;
// [EN] ev: event definition.
// [RU] ev: определение события.
	trace_t		**tracePtr;
// [EN] data: packed data pointer.
// [RU] data: указатель на упакованные данные.
	const idEventDef *ev;
// [EN] materialName: material name for trace args.
// [RU] materialName: имя материала для аргументов трассировки.
	byte		*data;
	const char  *materialName;

// [EN] Counter.
// [RU] Счётчик.
	num = 0;
// [EN] Loop while the queue is non-empty.
// [RU] Цикл пока очередь не пуста.
	while( !EventQueue.IsListEmpty() ) {
// [EN] Take the next event.
// [RU] Взять следующее событие.
		event = EventQueue.Next();
// [EN] Assert it exists.
// [RU] Проверить, что оно существует.
		assert( event );

// [EN] If the fire time is in the future, stop (queue is time-ordered).
// [RU] Если время срабатывания в будущем, остановиться (очередь упорядочена по времени).
		if ( event->time > gameLocal.time ) {
			break;
		}

		// copy the data into the local args array and set up pointers
// [EN] Get the event definition.
// [RU] Получить определение события.
		ev = event->eventdef;
// [EN] Get the format string.
// [RU] Получить строку формата.
		formatspec = ev->GetArgFormat();
// [EN] Get the number of arguments.
// [RU] Получить число аргументов.
		numargs = ev->GetNumArgs();
// [EN] Loop over arguments to unpack them.
// [RU] Цикл по аргументам, чтобы распаковать их.
		for( i = 0; i < numargs; i++ ) {
// [EN] offset: argument offset.
// [RU] offset: смещение аргумента.
			offset = ev->GetArgOffset( i );
// [EN] data: start of packed data.
// [RU] data: начало упакованных данных.
			data = event->data;
// [EN] Switch on format.
// [RU] Переключение по формату.
			switch( formatspec[ i ] ) {
// [EN] Float/Integer: read int from data.
// [RU] Float/Integer: прочитать int из данных.
			case D_EVENT_FLOAT :
			case D_EVENT_INTEGER :
				args[ i ] = *reinterpret_cast<int *>( &data[ offset ] );
				break;

			case D_EVENT_VECTOR :
// [EN] Vector: store a pointer into the data.
// [RU] Vector: сохранить указатель на данные.
				*reinterpret_cast<idVec3 **>( &args[ i ] ) = reinterpret_cast<idVec3 *>( &data[ offset ] );
				break;

// [EN] String: store a pointer into the data.
// [RU] String: сохранить указатель на данные.
			case D_EVENT_STRING :
				*reinterpret_cast<const char **>( &args[ i ] ) = reinterpret_cast<const char *>( &data[ offset ] );
				break;

// [EN] Entity/EntityNull: resolve the entity pointer.
// [RU] Entity/EntityNull: разрешить указатель на сущность.
			case D_EVENT_ENTITY :
			case D_EVENT_ENTITY_NULL :
				*reinterpret_cast<idEntity **>( &args[ i ] ) = reinterpret_cast< idEntityPtr<idEntity> * >( &data[ offset ] )->GetEntity();
				break;

// [EN] Trace: read flag and trace pointer.
// [RU] Trace: прочитать флаг и указатель на трассировку.
			case D_EVENT_TRACE :
				tracePtr = reinterpret_cast<trace_t **>( &args[ i ] );
// [EN] If valid trace...
// [RU] Если валидная трассировка...
				if ( *reinterpret_cast<bool *>( &data[ offset ] ) ) {
// [EN] Set tracePtr into the data.
// [RU] Установить tracePtr в данные.
					*tracePtr = reinterpret_cast<trace_t *>( &data[ offset + sizeof( bool ) ] );

// [EN] If the material pointer is stored...
// [RU] Если указатель на материал сохранён...
					if ( ( *tracePtr )->c.material != NULL ) {
						// look up the material name to get the material pointer
// [EN] Read the material name and look up the material.
// [RU] Прочитать имя материала и найти материал.
						materialName = reinterpret_cast<const char *>( &data[ offset + sizeof( bool ) + sizeof( trace_t ) ] );
// [EN] FindMaterial: look up or load the material.
// [RU] FindMaterial: найти или загрузить материал.
						( *tracePtr )->c.material = declManager->FindMaterial( materialName, true );
					}
// [EN] Otherwise tracePtr is NULL.
// [RU] Иначе tracePtr — NULL.
				} else {
					*tracePtr = NULL;
				}
				break;

// [EN] Invalid format: error.
// [RU] Неверный формат: ошибка.
			default:
				gameLocal.Error( "idEvent::ServiceEvents : Invalid arg format '%s' string for '%s' event.", formatspec, ev->GetName() );
			}
		}

// [EN] Original comment: the event is removed from its list so that if then object is deleted, the event won't be freed twice.
// [RU] Комментарий оригинала: событие удаляется из своего списка, чтобы если объект удалится, событие не было освобождено дважды.
		// the event is removed from its list so that if then object
		// is deleted, the event won't be freed twice
// [EN] Remove from the queue.
// [RU] Удалить из очереди.
		event->eventNode.Remove();
// [EN] Assert there is an object.
// [RU] Проверить, что есть объект.
		assert( event->object );
// [EN] Dispatch: call ProcessEventArgPtr on the object.
// [RU] Диспетчеризация: вызвать ProcessEventArgPtr у объекта.
		event->object->ProcessEventArgPtr( ev, args );

// [EN] Disabled block: FPU stack check (original debug code, kept as is).
// [RU] Отключённый блок: проверка стека FPU (отладочный код оригинала, оставлен как есть).
#if 0
		// event functions may never leave return values on the FPU stack
		// enable this code to check if any event call left values on the FPU stack
		if ( !sys->FPU_StackIsEmpty() ) {
			gameLocal.Error( "idEvent::ServiceEvents %d: %s left a value on the FPU stack\n", num, ev->GetName() );
		}
#endif

// [EN] Return the event to the free list.
// [RU] Вернуть событие в свободный список.
		// return the event to the free list
		event->Free();

// [EN] Original comment: don't stay too long — many events means a possible infinite script loop.
// [RU] Комментарий оригинала: не задерживаться надолго — много событий означает возможный бесконечный цикл скрипта.
		// Don't allow ourselves to stay in here too long.  An abnormally high number
		// of events being processed is evidence of an infinite loop of events.
// [EN] Increment the per-frame counter.
// [RU] Увеличить счётчик за кадр.
		num++;
// [EN] More than MAX_EVENTSPERFRAME: fatal "Event overflow" error.
// [RU] Больше MAX_EVENTSPERFRAME: фатальная ошибка "Event overflow".
		if ( num > MAX_EVENTSPERFRAME ) {
			gameLocal.Error( "Event overflow.  Possible infinite loop in script." );
		}
	}
}

/*
================
// [EN] idEvent::Init banner.
// [RU] Баннер idEvent::Init.
idEvent::Init
================
*/
// [EN] idEvent::Init: initialize the event system (print error if any definition was invalid, clear lists, allocate data, mark initialized).
// [RU] idEvent::Init: инициализировать систему событий (напечатать ошибку, если какое-либо определение неверно, очистить списки, выделить данные, пометить инициализированным).
void idEvent::Init( void ) {
// [EN] Print startup message.
// [RU] Напечатать сообщение о запуске.
	gameLocal.Printf( "Initializing event system\n" );

// [EN] If eventError: fatal error with the stored message.
// [RU] Если eventError: фатальная ошибка с сохранённым сообщением.
	if ( eventError ) {
		gameLocal.Error( "%s", eventErrorMsg );
	}

// [EN] Disabled block: CREATE_EVENT_CODE generates callback handler and aborts.
// [RU] Отключённый блок: CREATE_EVENT_CODE генерирует обработчик обратных вызовов и прерывается.
#ifdef CREATE_EVENT_CODE
	void CreateEventCallbackHandler();
	CreateEventCallbackHandler();
	gameLocal.Error( "Wrote event callback handler" );
#endif

// [EN] Already initialized: clear lists and return.
// [RU] Уже инициализировано: очистить списки и вернуться.
	if ( initialized ) {
		gameLocal.Printf( "...already initialized\n" );
		ClearEventList();
		return;
	}

// [EN] Clear both lists.
// [RU] Очистить оба списка.
	ClearEventList();

// [EN] Initialize the block allocator.
// [RU] Инициализировать блочный аллокатор.
	eventDataAllocator.Init();

// [EN] Print the number of event definitions.
// [RU] Напечатать число определений событий.
	gameLocal.Printf( "...%i event definitions\n", idEventDef::NumEventCommands() );

	// the event system has started
// [EN] Mark the system initialized.
// [RU] Пометить систему инициализированной.
	initialized = true;
}

/*
================
idEvent::Shutdown
================
*/
// [EN] idEvent::Shutdown: shut down the event system (clear lists, shutdown allocator, mark uninitialized).
// [RU] idEvent::Shutdown: завершить работу системы событий (очистить списки, завершить аллокатор, пометить как неинициализированный).
void idEvent::Shutdown( void ) {
// [EN] Print shutdown message.
// [RU] Напечатать сообщение о завершении.
	gameLocal.Printf( "Shutdown event system\n" );

// [EN] Not initialized: nothing to do.
// [RU] Не инициализировано: делать нечего.
	if ( !initialized ) {
		gameLocal.Printf( "...not started\n" );
		return;
	}

// [EN] Clear both lists.
// [RU] Очистить оба списка.
	ClearEventList();
	
// [EN] Shutdown the allocator.
// [RU] Завершить аллокатор.
	eventDataAllocator.Shutdown();

	// say it is now shutdown
// [EN] Mark uninitialized.
// [RU] Пометить как неинициализированный.
	initialized = false;
}

/*
================
idEvent::Save
================
*/
// [EN] idEvent::Save: write all queued events to a save file (time, name, class, object, arguments).
// [RU] idEvent::Save: записать все события из очереди в файл сохранения (время, имя, класс, объект, аргументы).
void idEvent::Save( idSaveGame *savefile ) {
// [EN] str: scratch string.
// [RU] str: временная строка.
	char *str;
// [EN] i/size: loop and byte counters.
// [RU] i/size: счётчики цикла и байт.
	int i, size;
// [EN] event: walker.
// [RU] event: ходок.
	idEvent	*event;
// [EN] dataPtr: current argument data.
// [RU] dataPtr: текущие данные аргумента.
	byte *dataPtr;
// [EN] validTrace: whether a trace argument is valid.
// [RU] validTrace: валиден ли аргумент трассировки.
	bool validTrace;
// [EN] format: format string.
// [RU] format: строка формата.
	const char	*format;

// [EN] Write the number of queued events.
// [RU] Записать число событий в очереди.
	savefile->WriteInt( EventQueue.Num() );

// [EN] Walk the queue.
// [RU] Пройти по очереди.
	event = EventQueue.Next();
	while( event != NULL ) {
// [EN] Write event time.
// [RU] Записать время события.
		savefile->WriteInt( event->time );
// [EN] Write event name.
// [RU] Записать имя события.
		savefile->WriteString( event->eventdef->GetName() );
// [EN] Write object class name.
// [RU] Записать имя класса объекта.
		savefile->WriteString( event->typeinfo->classname );
// [EN] Write the object reference.
// [RU] Записать ссылку на объект.
		savefile->WriteObject( event->object );
// [EN] Write the argument size.
// [RU] Записать размер аргументов.
		savefile->WriteInt( event->eventdef->GetArgSize() );
// [EN] Get the format string.
// [RU] Получить строку формата.
		format = event->eventdef->GetArgFormat();
// [EN] Loop over arguments.
// [RU] Цикл по аргументам.
		for ( i = 0, size = 0; i < event->eventdef->GetNumArgs(); ++i) {
// [EN] dataPtr: current argument data.
// [RU] dataPtr: текущие данные аргумента.
			dataPtr = &event->data[ event->eventdef->GetArgOffset( i ) ];
// [EN] Switch on format.
// [RU] Переключение по формату.
			switch( format[ i ] ) {
// [EN] Float: write the float.
// [RU] Float: записать float.
				case D_EVENT_FLOAT :
					savefile->WriteFloat( *reinterpret_cast<float *>( dataPtr ) );
					size += sizeof( float );
					break;
// [EN] Integer/Entity/EntityNull: write the int.
// [RU] Integer/Entity/EntityNull: записать int.
				case D_EVENT_INTEGER :
				case D_EVENT_ENTITY :
				case D_EVENT_ENTITY_NULL :
					savefile->WriteInt( *reinterpret_cast<int *>( dataPtr ) );
					size += sizeof( int );
					break;
// [EN] Vector: write the vec3.
// [RU] Vector: записать vec3.
				case D_EVENT_VECTOR :
					savefile->WriteVec3( *reinterpret_cast<idVec3 *>( dataPtr ) );
					size += sizeof( idVec3 );
					break;
// [EN] Trace: write flag, trace, and material name.
// [RU] Trace: записать флаг, trace и имя материала.
				case D_EVENT_TRACE :
// [EN] validTrace flag.
// [RU] Флаг validTrace.
					validTrace = *reinterpret_cast<bool *>( dataPtr );
// [EN] Write the flag.
// [RU] Записать флаг.
					savefile->WriteBool( validTrace );
					size += sizeof( bool );
					if ( validTrace ) {
// [EN] Size of trace_t.
// [RU] Размер trace_t.
						size += sizeof( trace_t );
// [EN] Reference the trace.
// [RU] Ссылка на трассировку.
						const trace_t &t = *reinterpret_cast<trace_t *>( dataPtr + sizeof( bool ) );
						SaveTrace( savefile, t );
// [EN] If there is a material...
// [RU] Если есть материал...
						if ( t.c.material ) {
// [EN] Reserve MAX_STRING_LEN.
// [RU] Зарезервировать MAX_STRING_LEN.
							size += MAX_STRING_LEN;
// [EN] Pointer to the stored material name.
// [RU] Указатель на сохранённое имя материала.
							str = reinterpret_cast<char *>( dataPtr + sizeof( bool ) + sizeof( trace_t ) );
// [EN] Write the material name.
// [RU] Записать имя материала.
							savefile->Write( str, MAX_STRING_LEN );
						}
					}
					break;
				default:
					break;
			}
		}
// [EN] Assert the size matches the definition.
// [RU] Проверить, что размер совпадает с определением.
		assert( size == event->eventdef->GetArgSize() );
		event = event->eventNode.Next();
	}
}
// [EN] idEvent::Restore banner.
// [RU] Баннер idEvent::Restore.

/*
================
idEvent::Restore
================
*/
// [EN] idEvent::Restore: read queued events from a save file and requeue them.
// [RU] idEvent::Restore: прочитать события из файла сохранения и заново поставить их в очередь.
void idEvent::Restore( idRestoreGame *savefile ) {
// [EN] str: scratch string.
// [RU] str: временная строка.
	char    *str;
// [EN] num/argsize/i/j/size: counters.
// [RU] num/argsize/i/j/size: счётчики.
	int		num, argsize, i, j, size;
// [EN] name: scratch idStr.
// [RU] name: временная idStr.
	idStr	name;
// [EN] dataPtr: current argument data.
// [RU] dataPtr: текущие данные аргумента.
	byte *dataPtr;
// [EN] event: walker.
// [RU] event: ходок.
	idEvent	*event;
// [EN] format: format string.
// [RU] format: строка формата.
	const char	*format;

// [EN] Read the number of events.
// [RU] Прочитать число событий.
	savefile->ReadInt( num );

// [EN] Loop over events.
// [RU] Цикл по событиям.
	for ( i = 0; i < num; i++ ) {
// [EN] Empty free pool: fatal error.
// [RU] Пустой свободный пул: фатальная ошибка.
		if ( FreeEvents.IsListEmpty() ) {
			gameLocal.Error( "idEvent::Restore : No more free events" );
		}

// [EN] Take a free event.
// [RU] Взять свободное событие.
		event = FreeEvents.Next();
// [EN] Remove from free list.
// [RU] Удалить из свободного списка.
		event->eventNode.Remove();
// [EN] Add to the event queue.
// [RU] Добавить в очередь событий.
		event->eventNode.AddToEnd( EventQueue );

// [EN] Read event time.
// [RU] Прочитать время события.
		savefile->ReadInt( event->time );

		// read the event name
// [EN] Read the event name.
// [RU] Прочитать имя события.
		savefile->ReadString( name );
// [EN] Find the definition.
// [RU] Найти определение.
		event->eventdef = idEventDef::FindEvent( name );
// [EN] Unknown event: save error.
// [RU] Неизвестное событие: ошибка сохранения.
		if ( !event->eventdef ) {
			savefile->Error( "idEvent::Restore: unknown event '%s'", name.c_str() );
		}

		// read the classtype
// [EN] Read the class name.
// [RU] Прочитать имя класса.
		savefile->ReadString( name );
// [EN] Find the class.
// [RU] Найти класс.
		event->typeinfo = idClass::GetClass( name );
// [EN] Unknown class: save error.
// [RU] Неизвестный класс: ошибка сохранения.
		if ( !event->typeinfo ) {
			savefile->Error( "idEvent::Restore: unknown class '%s' on event '%s'", name.c_str(), event->eventdef->GetName() );
		}

// [EN] Read the object reference.
// [RU] Прочитать ссылку на объект.
		savefile->ReadObject( event->object );

		// read the args
// [EN] Read the argument size.
// [RU] Прочитать размер аргументов.
		savefile->ReadInt( argsize );
// [EN] Size mismatch: save error.
// [RU] Несовпадение размера: ошибка сохранения.
		if ( argsize != event->eventdef->GetArgSize() ) {
			savefile->Error( "idEvent::Restore: arg size (%d) doesn't match saved arg size(%d) on event '%s'", event->eventdef->GetArgSize(), argsize, event->eventdef->GetName() );
		}
// [EN] Allocate data if there are arguments.
// [RU] Выделить данные, если есть аргументы.
		if ( argsize ) {
			event->data = eventDataAllocator.Alloc( argsize );
// [EN] Get the format string.
// [RU] Получить строку формата.
			format = event->eventdef->GetArgFormat();
// [EN] Assert format exists.
// [RU] Проверить, что формат существует.
			assert( format );
// [EN] Loop over arguments.
// [RU] Цикл по аргументам.
			for ( j = 0, size = 0; j < event->eventdef->GetNumArgs(); ++j) {
// [EN] dataPtr: current argument data.
// [RU] dataPtr: текущие данные аргумента.
				dataPtr = &event->data[ event->eventdef->GetArgOffset( j ) ];
// [EN] Switch on format.
// [RU] Переключение по формату.
				switch( format[ j ] ) {
// [EN] Float: read the float.
// [RU] Float: прочитать float.
					case D_EVENT_FLOAT :
						savefile->ReadFloat( *reinterpret_cast<float *>( dataPtr ) );
						size += sizeof( float );
						break;
// [EN] Integer/Entity/EntityNull: read the int.
// [RU] Integer/Entity/EntityNull: прочитать int.
					case D_EVENT_INTEGER :
					case D_EVENT_ENTITY :
					case D_EVENT_ENTITY_NULL :
						savefile->ReadInt( *reinterpret_cast<int *>( dataPtr ) );
						size += sizeof( int );
						break;
// [EN] Vector: read the vec3.
// [RU] Vector: прочитать vec3.
					case D_EVENT_VECTOR :
						savefile->ReadVec3( *reinterpret_cast<idVec3 *>( dataPtr ) );
						size += sizeof( idVec3 );
						break;
// [EN] Trace: read flag and trace.
// [RU] Trace: прочитать флаг и трассировку.
					case D_EVENT_TRACE :
						savefile->ReadBool( *reinterpret_cast<bool *>( dataPtr ) );
						size += sizeof( bool );
// [EN] Read the flag.
// [RU] Прочитать флаг.
						if ( *reinterpret_cast<bool *>( dataPtr ) ) {
							size += sizeof( trace_t );
// [EN] Reference the trace.
// [RU] Ссылка на трассировку.
							trace_t &t = *reinterpret_cast<trace_t *>( dataPtr + sizeof( bool ) );
// [EN] RestoreTrace: read the trace fields.
// [RU] RestoreTrace: прочитать поля трассировки.
							RestoreTrace( savefile,  t) ;
// [EN] If there is a material...
// [RU] Если есть материал...
							if ( t.c.material ) {
								size += MAX_STRING_LEN;
// [EN] Pointer to stored material name.
// [RU] Указатель на сохранённое имя материала.
								str = reinterpret_cast<char *>( dataPtr + sizeof( bool ) + sizeof( trace_t ) );
// [EN] Read the material name.
// [RU] Прочитать имя материала.
								savefile->Read( str, MAX_STRING_LEN );
							}
						}
						break;
					default:
						break;
				}
			}
// [EN] Assert the size matches.
// [RU] Проверить, что размер совпадает.
			assert( size == event->eventdef->GetArgSize() );
		} else {
// [EN] No arguments: data stays NULL.
// [RU] Нет аргументов: data остаётся NULL.
			event->data = NULL;
		}
	}
}

/*
 ================
 idEvent::ReadTrace
 
 idRestoreGame has a ReadTrace procedure, but unfortunately idEvent wants the material
 string name at the of the data structure rather than in the middle
 ================
 */
// [EN] idEvent::RestoreTrace: reads trace fields from a save file in the order idEvent expects (material name at the end).
// [RU] idEvent::RestoreTrace: читает поля трассировки из файла сохранения в порядке, ожидаемом idEvent (имя материала в конце).
void idEvent::RestoreTrace( idRestoreGame *savefile, trace_t &trace ) {
// [EN] Read fraction.
// [RU] Прочитать fraction.
	savefile->ReadFloat( trace.fraction );
// [EN] Read endpos.
// [RU] Прочитать endpos.
	savefile->ReadVec3( trace.endpos );
// [EN] Read endAxis.
// [RU] Прочитать endAxis.
	savefile->ReadMat3( trace.endAxis );
// [EN] Read contact type.
// [RU] Прочитать тип контакта.
	savefile->ReadInt( (int&)trace.c.type );
// [EN] Read contact point.
// [RU] Прочитать точку контакта.
	savefile->ReadVec3( trace.c.point );
// [EN] Read contact normal.
// [RU] Прочитать нормаль контакта.
	savefile->ReadVec3( trace.c.normal );
// [EN] Read contact distance.
// [RU] Прочитать дистанцию контакта.
	savefile->ReadFloat( trace.c.dist );
// [EN] Read contents.
// [RU] Прочитать contents.
	savefile->ReadInt( trace.c.contents );
// [EN] Read material (as int).
// [RU] Прочитать материал (как int).
	savefile->ReadInt( (int&)trace.c.material );
// [EN] Read contents again (original quirk — written twice in SaveTrace too).
// [RU] Прочитать contents ещё раз (особенность оригинала — записано дважды и в SaveTrace).
	savefile->ReadInt( trace.c.contents );
// [EN] Read model feature.
// [RU] Прочитать modelFeature.
	savefile->ReadInt( trace.c.modelFeature );
// [EN] Read trm feature.
// [RU] Прочитать trmFeature.
	savefile->ReadInt( trace.c.trmFeature );
// [EN] Read id.
// [RU] Прочитать id.
	savefile->ReadInt( trace.c.id );
}

/*
 ================
 idEvent::WriteTrace

 idSaveGame has a WriteTrace procedure, but unfortunately idEvent wants the material
 string name at the of the data structure rather than in the middle
================
 */
// [EN] idEvent::SaveTrace: writes trace fields to a save file in the order idEvent expects (material name at the end).
// [RU] idEvent::SaveTrace: записывает поля трассировки в файл сохранения в порядке, ожидаемом idEvent (имя материала в конце).
void idEvent::SaveTrace( idSaveGame *savefile, const trace_t &trace ) {
// [EN] Write fraction.
// [RU] Записать fraction.
	savefile->WriteFloat( trace.fraction );
// [EN] Write endpos.
// [RU] Записать endpos.
	savefile->WriteVec3( trace.endpos );
// [EN] Write endAxis.
// [RU] Записать endAxis.
	savefile->WriteMat3( trace.endAxis );
// [EN] Write contact type.
// [RU] Записать тип контакта.
	savefile->WriteInt( trace.c.type );
// [EN] Write contact point.
// [RU] Записать точку контакта.
	savefile->WriteVec3( trace.c.point );
// [EN] Write contact normal.
// [RU] Записать нормаль контакта.
	savefile->WriteVec3( trace.c.normal );
// [EN] Write contact distance.
// [RU] Записать дистанцию контакта.
	savefile->WriteFloat( trace.c.dist );
// [EN] Write contents.
// [RU] Записать contents.
	savefile->WriteInt( trace.c.contents );
// [EN] Write material (as int).
// [RU] Записать материал (как int).
	savefile->WriteInt( (int&)trace.c.material );
// [EN] Write contents again (original quirk).
// [RU] Записать contents снова (особенность оригинала).
	savefile->WriteInt( trace.c.contents );
// [EN] Write model feature.
// [RU] Записать modelFeature.
	savefile->WriteInt( trace.c.modelFeature );
// [EN] Write trm feature.
// [RU] Записать trmFeature.
	savefile->WriteInt( trace.c.trmFeature );
// [EN] Write id.
// [RU] Записать id.
	savefile->WriteInt( trace.c.id );
}



// [EN] CREATE_EVENT_CODE section banner.
// [RU] Баннер секции CREATE_EVENT_CODE.
#ifdef CREATE_EVENT_CODE
/*
================
CreateEventCallbackHandler
================
*/
// [EN] CreateEventCallbackHandler: generates Callbacks.cpp with a switch for every argument combination (debug tool, disabled).
// [RU] CreateEventCallbackHandler: генерирует Callbacks.cpp с switch для каждой комбинации аргументов (отладочный инструмент, выключен).
void CreateEventCallbackHandler( void ) {
// [EN] num/count/i/j/k: loop counters.
// [RU] num/count/i/j/k: счётчики циклов.
	int num;
	int count;
	int i, j, k;
// [EN] argString: built argument type string.
// [RU] argString: собранная строка типов аргументов.
	char argString[ D_EVENT_MAXARGS + 1 ];
// [EN] string1/string2: built function signature strings.
// [RU] string1/string2: собранные строки сигнатур функций.
	idStr string1;
	idStr string2;
// [EN] file: output file.
// [RU] file: выходной файл.
	idFile *file;

// [EN] Open Callbacks.cpp for writing.
// [RU] Открыть Callbacks.cpp на запись.
	file = fileSystem->OpenFileWrite( "Callbacks.cpp" );

// [EN] Print the header comment.
// [RU] Напечатать комментарий заголовка.
	file->Printf( "// generated file - see CREATE_EVENT_CODE\n\n" );

// [EN] Loop over argument counts 1..MAX.
// [RU] Цикл по числам аргументов 1..MAX.
	for( i = 1; i <= D_EVENT_MAXARGS; i++ ) {

// [EN] Print a section header for this count.
// [RU] Напечатать заголовок секции для этого числа.
		file->Printf( "\t/*******************************************************\n\n\t\t%d args\n\n\t*******************************************************/\n\n", i );

// [EN] Loop over all 2^i format combinations.
// [RU] Цикл по всем 2^i комбинациям форматов.
		for ( j = 0; j < ( 1 << i ); j++ ) {
// [EN] Loop over each argument position.
// [RU] Цикл по каждой позиции аргумента.
			for ( k = 0; k < i; k++ ) {
// [EN] Set f or i depending on the bit.
// [RU] Установить f или i в зависимости от бита.
				argString[ k ] = j & ( 1 << k ) ? 'f' : 'i';
			}
// [EN] Null-terminate.
// [RU] Завершить нулём.
			argString[ i ] = '\0';
			
// [EN] Clear the signature strings.
// [RU] Очистить строки сигнатур.
			string1.Empty();
			string2.Empty();

// [EN] Loop again to build the signature.
// [RU] Цикл снова для построения сигнатуры.
			for( k = 0; k < i; k++ ) {
// [EN] Float branch.
// [RU] Ветка float.
				if ( j & ( 1 << k ) ) {
// [EN] Append "const float".
// [RU] Добавить "const float".
					string1 += "const float";
// [EN] Append the float read expression.
// [RU] Добавить выражение чтения float.
					string2 += va( "*( float * )&data[ %d ]", k );
				} else {
// [EN] Integer branch.
// [RU] Ветка int.
					string1 += "const int";
// [EN] Append "const int".
// [RU] Добавить "const int".
					string2 += va( "data[ %d ]", k );
// [EN] Append the int read expression.
// [RU] Добавить выражение чтения int.
				}

// [EN] Add separators between arguments.
// [RU] Добавить разделители между аргументами.
				if ( k < i - 1 ) {
					string1 += ", ";
					string2 += ", ";
				}
			}

// [EN] Print the switch case and typedef.
// [RU] Напечатать case switch и typedef.
			file->Printf( "\tcase %d :\n\t\ttypedef void ( idClass::*eventCallback_%s_t )( %s );\n", ( 1 << ( i + D_EVENT_MAXARGS ) ) + j, argString, string1.c_str() );
// [EN] Print the call and break.
// [RU] Напечатать вызов и break.
			file->Printf( "\t\t( this->*( eventCallback_%s_t )callback )( %s );\n\t\tbreak;\n\n", argString, string2.c_str() );

		}
	}

// [EN] Close the file.
// [RU] Закрыть файл.
	fileSystem->CloseFile( file );
}

// [EN] End of CREATE_EVENT_CODE section.
// [RU] Конец секции CREATE_EVENT_CODE.
#endif
