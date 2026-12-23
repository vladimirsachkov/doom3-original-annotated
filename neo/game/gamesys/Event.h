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
 * ===============================================================================
 * [EN] File overview (Event.h): declares Doom 3's event system, the late-bound, script-callable messaging layer
 *      used to decouple game objects. idEventDef describes one event command (name, argument format bytes, return
 *      type, packed argument offsets/size); idEvent is one queued/instantiated event with copied argument bytes,
 *      target object and scheduled time. Events are scheduled by ms/sec delay, processed from the queue in game
 *      frames, can be cancelled per object/definition, and are serialized in save games. Macros D_EVENT_* encode
 *      argument types (void/int/float/vector/string/entity/trace). A modder calls
 *      PostEventMS/PostEventSec/ProcessEvent (Class.h) with an idEventDef and args, and script maps "<event>" to
 *      methods.
 *
 * [RU] Обзор файла (Event.h): объявляет систему событий Doom 3 — слой отложенных сообщений, вызываемых в том
 *      числе из скриптов, который развязывает игровые объекты. idEventDef описывает одну команду события (имя, байты
 *      формата аргументов, тип возврата, упакованные смещения/размер аргументов); idEvent — один поставленный в
 *      очередь/созданный экземпляр события с копией байтов аргументов, целевым объектом и временем срабатывания.
 *      События планируются с задержкой в мс/сек, обрабатываются из очереди по кадрам, могут отменяться для
 *      объекта/определения и сериализуются в сохранениях. Макросы D_EVENT_* кодируют типы аргументов
 *      (void/int/float/vector/string/entity/trace). Моддер вызывает PostEventMS/PostEventSec/ProcessEvent (Class.h) с
 *      idEventDef и аргументами, а скрипты связывают "<event>" с методами.
 * ===============================================================================
 */
/*
sys_event.h

Event are used for scheduling tasks and for linking script commands.
*/
// [EN] Follow-up translation/explanation: an event definition is registered once per command name; posting an
//      event later runs the matching callback on the target class if that class responds to it.
// [RU] Дополнение к переводу/пояснение: определение события регистрируется один раз на имя команды; отправка
//      события позже запускает соответствующий обработчик у целевого класса, если класс на событие отвечает.
// [EN] Translation of the preserved file comment above: sys_event.h — Events are used both for scheduling tasks
//      and for linking script commands.
// [RU] Перевод сохранённого выше комментария файла: sys_event.h — события используются и для планирования задач,
//      и для связывания скриптовых команд.
// [EN] __SYS_EVENT_H__: include guard for the event-system header.
// [RU] __SYS_EVENT_H__: страж включения заголовка системы событий.
#ifndef __SYS_EVENT_H__
#define __SYS_EVENT_H__

/*
 * ====================
 * [EN] D_EVENT_MAXARGS: maximum number of arguments any event definition can carry (8). The per-definition
 *      argOffset table and fixed argument buffers are sized from it; the original inline comment warns that changing
 *      it requires enabling CREATE_EVENT_CODE in Event.cpp to regenerate the ProcessEventArgPtr dispatch switch, then
 *      copying events.txt into the switch.
 * [RU] D_EVENT_MAXARGS: максимальное число аргументов у любого определения события (8). От него зависят таблица
 *      argOffset и фиксированные буферы аргументов; оригинальный комментарий предупреждает: при изменении нужно
 *      включить CREATE_EVENT_CODE в Event.cpp, чтобы сгенерировать switch для ProcessEventArgPtr, затем скопировать
 *      events.txt в этот switch.
 * ====================
 */
#define D_EVENT_MAXARGS				8			// if changed, enable the CREATE_EVENT_CODE define in Event.cpp to generate switch statement for idClass::ProcessEventArgPtr.
												// running the game will then generate c:\doom\base\events.txt, the contents of which should be copied into the switch statement.

// [EN] D_EVENT_VOID: format/return byte for 'no value' (0); marks an event with no return value or a void
//      argument slot. Not a type byte that consumes buffer space.
// [RU] D_EVENT_VOID: байт формата/возврата «нет значения» (0); обозначает событие без возвращаемого значения или
//      пустой слот аргумента. Не тип, занимающий место в буфере.
#define D_EVENT_VOID				( ( char )0 )
// [EN] D_EVENT_INTEGER: format byte for a 4-byte integer argument (also used for tagged idEventArg values). In
//      script, integers/entities enums pass as this type.
// [RU] D_EVENT_INTEGER: байт формата для 4-байтового целого аргумента (также тип для значений idEventArg). В
//      скриптах целые/перечисления передаются этим типом.
#define D_EVENT_INTEGER				'd'
// [EN] D_EVENT_FLOAT: format byte for a 4-byte float argument; stored by copying raw IEEE bits into the event
//      data buffer.
// [RU] D_EVENT_FLOAT: байт формата для 4-байтового float; хранится копированием сырых битов IEEE в буфер данных
//      события.
#define D_EVENT_FLOAT				'f'
// [EN] D_EVENT_VECTOR: format byte for an idVec3 argument (three floats, 12 bytes) copied into event data.
//      Calling code generally passes an idVec3 via its pointer.
// [RU] D_EVENT_VECTOR: байт формата для аргумента idVec3 (три float, 12 байт), копируемого в данные события.
//      Вызывающий код обычно передаёт idVec3 по указателю.
#define D_EVENT_VECTOR				'v'
// [EN] D_EVENT_STRING: format byte for a string argument; the event data reserves MAX_STRING_LEN bytes and
//      stores characters inline.
// [RU] D_EVENT_STRING: байт формата для строкового аргумента; данные события резервируют MAX_STRING_LEN байт и
//      хранят символы внутри.
#define D_EVENT_STRING				's'
// [EN] D_EVENT_ENTITY: format byte for a non-NULL idEntity pointer argument. The engine rejects/skips NULL for
//      this type; use D_EVENT_ENTITY_NULL if NULL must be valid.
// [RU] D_EVENT_ENTITY: байт формата для ненулевого указателя idEntity. Для этого типа NULL
//      недопустим/отклоняется; используйте D_EVENT_ENTITY_NULL, если NULL допустим.
#define D_EVENT_ENTITY				'e'
// [EN] D_EVENT_ENTITY_NULL: format byte for an idEntity pointer argument that may be NULL. Original inline
//      comment: event can handle NULL entity pointers.
// [RU] D_EVENT_ENTITY_NULL: байт формата для указателя idEntity, который может быть NULL. Оригинальный
//      комментарий: событие может обрабатывать NULL-указатели сущностей.
#define	D_EVENT_ENTITY_NULL			'E'			// event can handle NULL entity pointers
// [EN] D_EVENT_TRACE: format byte for a trace_t result argument. The event buffer stores a validity flag,
//      trace_t and the surface material name string (~MAX_STRING_LEN extra bytes); SaveTrace/RestoreTrace serialize
//      it specially because trace_t contains a material pointer.
// [RU] D_EVENT_TRACE: байт формата для аргумента результата trace_t. Буфер события хранит флаг валидности,
//      trace_t и строку имени материала поверхности (~MAX_STRING_LEN доп. байт); SaveTrace/RestoreTrace сериализуют
//      его особым образом, так как trace_t содержит указатель на материал.
#define D_EVENT_TRACE				't'

// [EN] MAX_EVENTS: fixed capacity of the global idEventDef registry (eventDefList[4096]) and thus the maximum
//      distinct event definitions. Event numbers index callback maps, so definitions cannot exceed this.
// [RU] MAX_EVENTS: фиксированная ёмкость глобального реестра idEventDef (eventDefList[4096]), т.е. максимум
//      различных определений событий. Номера событий индексируют карты обработчиков, поэтому превышать лимит нельзя.
#define MAX_EVENTS					4096

// [EN] Forward declarations idClass/idTypeInfo: event scheduling targets idClass objects and their idTypeInfo
//      callbacks without pulling Class.h into Event.h.
// [RU] Предварительные объявления idClass/idTypeInfo: планирование событий адресует объекты idClass и их
//      idTypeInfo-обработчики без включения Class.h в Event.h.
class idClass;
// [EN] idTypeInfo forward declaration: points to per-class event callback maps used when dispatching an event.
// [RU] Предварительное объявление idTypeInfo: указывает на карты обработчиков событий класса, используемые при
//      доставке.
class idTypeInfo;

/*
 * ====================
 * [EN] idEventDef: immutable descriptor of one event command. Usually declared globally as `const idEventDef
 *      EV_Name("Name", "args", returnType);` at startup; the constructor registers it in the global registry
 *      (deduplicating identical names), assigns an eventnum and computes argument offsets. It is not copied/freed by
 *      game code; it lives for the program lifetime and is referenced by pointer from idClass and script.
 * [RU] idEventDef: неизменяемое описание одной команды события. Обычно объявляется глобально как `const
 *      idEventDef EV_Name("Name", "args", returnType);` при старте; конструктор регистрирует его в глобальном реестре
 *      (объединяя одинаковые имена), выдаёт eventnum и вычисляет смещения аргументов. Копированием/освобождением в
 *      игре не управляют; объект живёт всё время работы программы, на него ссылаются по указателю idClass и скрипты.
 * ====================
 */
class idEventDef {
// [EN] Private section: metadata set at construction; reflected/debug tools may inspect but gameplay accesses
//      through getters.
// [RU] Закрытая секция: метаданные, задаваемые в конструкторе; инструменты могут читать их для отладки, игровой
//      код использует геттеры.
private:
	// [EN] name: event command name (e.g. "activate", "remove"); non-owning string literal; matches script event
	//      names and FindEvent lookups.
	// [RU] name: имя команды события (например "activate", "remove"); строковый литерал без владения; сопоставляется
	//      с именами событий скрипта и поиском FindEvent.
	const char					*name;
	// [EN] formatspec: argument format string (optional; NULL means no arguments); each character is a D_EVENT_*
	//      type byte used for validation and copying va_list args.
	// [RU] formatspec: строка формата аргументов (необязательная; NULL — без аргументов); каждый символ — байт типа
	//      D_EVENT_* для проверки и копирования аргументов va_list.
	const char					*formatspec;
	// [EN] formatspecIndex: bitmask of the format bytes plus arg count: (1 << (numargs + D_EVENT_MAXARGS)) | bits,
	//      where bit i marks argument i as float. Used by ProcessEventArgPtr on ABIs with separated FP registers. (Only
	//      definition/accessor; no other consumers found in this tree.)
	// [RU] formatspecIndex: битовая маска байтов формата плюс число аргументов: (1 << (numargs + D_EVENT_MAXARGS)) |
	//      bits, где бит i отмечает float-аргумент i. Используется ProcessEventArgPtr на ABI с отдельными регистрами
	//      плавающей точки. (Есть определение/геттер; других потребителей в этом дереве не найдено.)
	unsigned int				formatspecIndex;
	// [EN] returnType: D_EVENT_* type byte of the event's return value, 0 for void. ProcessEvent/ProcessEventArgPtr
	//      return non-null values according to this type.
	// [RU] returnType: байт типа D_EVENT_* возвращаемого значения события, 0 для void.
	//      ProcessEvent/ProcessEventArgPtr возвращают значение согласно этому типу.
	int							returnType;
	// [EN] numargs: count of argument slots parsed from formatspec (0..D_EVENT_MAXARGS).
	// [RU] numargs: число слотов аргументов, разобранных из formatspec (0..D_EVENT_MAXARGS).
	int							numargs;
	// [EN] argsize: total byte size of the packed argument buffer for one event instance, aligned per argument type
	//      (including inline strings/traces).
	// [RU] argsize: полный размер в байтах упакованного буфера аргументов одного экземпляра события с выравниванием
	//      по типам (включая строки/trace внутри).
	size_t						argsize;
	// [EN] argOffset: byte offset of each argument inside the event data buffer (index 0..numargs-1); GetArgOffset
	//      reads it. Unused trailing entries never accessed.
	// [RU] argOffset: байтовое смещение каждого аргумента в буфере данных события (индексы 0..numargs-1); читается
	//      GetArgOffset. Неиспользуемые хвостовые элементы не читаются.
	int							argOffset[ D_EVENT_MAXARGS ];
	// [EN] eventnum: unique dense registration index (0..MAX_EVENTS-1) assigned on first registration; indexes type
	//      eventMap[] and script event tables.
	// [RU] eventnum: уникальный плотный индекс регистрации (0..MAX_EVENTS-1), выдаваемый при первом создании;
	//      индексирует eventMap[] классов и таблицы событий скриптов.
	int							eventnum;
	// [EN] next: reserved singly-linked-list/hash-chain pointer (never initialized or used in Event.cpp in this
	//      original tree).
	// [RU] next: резервный указатель односвязного списка/цепочки хеша (в оригинальном дереве Event.cpp не
	//      инициализируется и не используется).
	const idEventDef *			next;

	// [EN] eventDefList: static global registry of all registered idEventDef pointers indexed by eventnum; entries
	//      NULL until filled, capacity MAX_EVENTS. Shared by every translation unit.
	// [RU] eventDefList: статический глобальный реестр указателей всех зарегистрированных idEventDef по eventnum;
	//      элементы NULL до заполнения, ёмкость MAX_EVENTS. Общий для всех единиц трансляции.
	static idEventDef *			eventDefList[MAX_EVENTS];
	// [EN] numEventDefs: count of registered definitions / next free eventnum; must stay <= MAX_EVENTS.
	// [RU] numEventDefs: число зарегистрированных определений / следующий свободный eventnum; не должно превышать
	//      MAX_EVENTS.
	static int					numEventDefs;

public:
								/*
								 * ====================
								 * [EN] idEventDef: constructor. Parses/validates the format string, computes arg offsets, argsize and
								 *      formatspecIndex, and registers the definition globally under command. If another definition with the same
								 *      command exists, the original code reuses its eventnum when format and return match, otherwise sets a static
								 *      error flag. Not intended for per-frame creation; define event descriptors once statically.
								 * [RU] idEventDef: конструктор. Разбирает/проверяет строку формата, вычисляет смещения аргументов, argsize и
								 *      formatspecIndex и регистрирует определение глобально под именем command. Если определение с тем же именем уже
								 *      есть, оригинал переиспользует его eventnum при совпадении формата и возврата, иначе выставляет статический
								 *      флаг ошибки. Не предназначен для создания каждый кадр; описания событий заводят статически один раз.
								 * @param command [EN] unique event command name, e.g. "activate"; used by script and FindEvent. [RU]
								 *      уникальное имя команды события, например "activate"; используется скриптами и
								 *      FindEvent.
								 * @param formatspec [EN] optional argument type string made of D_EVENT_* bytes (NULL = no arguments);
								 *      validated against D_EVENT_MAXARGS. [RU] необязательная строка типов аргументов из
								 *      байтов D_EVENT_* (NULL — без аргументов); проверяется на D_EVENT_MAXARGS.
								 * @param returnType [EN] D_EVENT_* type byte of return value, or 0 (D_EVENT_VOID) for no return. [RU] байт
								 *      типа D_EVENT_* возвращаемого значения или 0 (D_EVENT_VOID) при его отсутствии.
								 * ====================
								 */
								idEventDef( const char *command, const char *formatspec = NULL, char returnType = 0 );
								
	/*
	 * ====================
	 * [EN] GetName: returns the command string pointer owned by the definition; valid for program lifetime.
	 * [RU] GetName: возвращает указатель на строку команды, принадлежащую определению; действителен всё время работы
	 *      программы.
	 * ====================
	 */
	const char					*GetName( void ) const;
	/*
	 * ====================
	 * [EN] GetArgFormat: returns the argument format string passed at construction (may be NULL for zero-argument
	 *      events).
	 * [RU] GetArgFormat: возвращает строку формата аргументов, переданную в конструктор (может быть NULL для событий
	 *      без аргументов).
	 * ====================
	 */
	const char					*GetArgFormat( void ) const;
	/*
	 * ====================
	 * [EN] GetFormatspecIndex: returns the packed arg-count/float-bit descriptor used by the ABI-specific event
	 *      dispatch path.
	 * [RU] GetFormatspecIndex: возвращает упакованный дескриптор числа аргументов/битов float для ABI-специфичного
	 *      пути доставки событий.
	 * ====================
	 */
	unsigned int				GetFormatspecIndex( void ) const;
	/*
	 * ====================
	 * [EN] GetReturnType: returns the D_EVENT_* return type byte of this event.
	 * [RU] GetReturnType: возвращает байт типа возврата D_EVENT_* этого события.
	 * ====================
	 */
	char						GetReturnType( void ) const;
	/*
	 * ====================
	 * [EN] GetEventNum: returns the registered numeric event id indexing callback maps.
	 * [RU] GetEventNum: возвращает зарегистрированный числовой id события для индексации карт обработчиков.
	 * ====================
	 */
	int							GetEventNum( void ) const;
	/*
	 * ====================
	 * [EN] GetNumArgs: returns how many arguments the event accepts (0..D_EVENT_MAXARGS).
	 * [RU] GetNumArgs: возвращает число аргументов события (0..D_EVENT_MAXARGS).
	 * ====================
	 */
	int							GetNumArgs( void ) const;
	/*
	 * ====================
	 * [EN] GetArgSize: returns the total packed argument-buffer size in bytes for one event instance.
	 * [RU] GetArgSize: возвращает полный размер упакованного буфера аргументов одного экземпляра события в байтах.
	 * ====================
	 */
	size_t						GetArgSize( void ) const;
	/*
	 * ====================
	 * [EN] GetArgOffset: returns the byte offset of argument index arg inside GetData(); asserts 0 <= arg <
	 *      D_EVENT_MAXARGS (original check is against D_EVENT_MAXARGS, not numargs).
	 * [RU] GetArgOffset: возвращает байтовое смещение аргумента arg внутри GetData(); проверяет 0 <= arg <
	 *      D_EVENT_MAXARGS (оригинал проверяет D_EVENT_MAXARGS, а не numargs).
	 * @param arg [EN] zero-based argument slot index; must be in [0, D_EVENT_MAXARGS) or the assert fires in
	 *      debug builds. [RU] индекс аргумента с нуля; должен быть в [0, D_EVENT_MAXARGS), иначе
	 *      сработает assert в отладочной сборке.
	 * ====================
	 */
	int							GetArgOffset( int arg ) const;

	/*
	 * ====================
	 * [EN] NumEventCommands: returns the global count of registered event definitions (numEventDefs).
	 * [RU] NumEventCommands: возвращает глобальное число зарегистрированных определений событий (numEventDefs).
	 * ====================
	 */
	static int					NumEventCommands( void );
	/*
	 * ====================
	 * [EN] GetEventCommand: returns the registered definition for a numeric event id, or NULL/assert behavior for
	 *      invalid ids (indexes eventDefList).
	 * [RU] GetEventCommand: возвращает зарегистрированное определение по числовому id события (индексирует
	 *      eventDefList; для неверного id — NULL/assert по оригиналу).
	 * @param eventnum [EN] registered event id in [0, numEventDefs). [RU] зарегистрированный id события в [0,
	 *      numEventDefs).
	 * ====================
	 */
	static const idEventDef		*GetEventCommand( int eventnum );
	/*
	 * ====================
	 * [EN] FindEvent: looks up an event definition by command name (case-sensitive original comparison likely
	 *      idStr::Cmp) across eventDefList; returns NULL when not found.
	 * [RU] FindEvent: ищет определение события по имени команды (в оригинале, вероятно, точное сравнение idStr::Cmp)
	 *      по eventDefList; возвращает NULL, если не найдено.
	 * @param name [EN] event command name to find (e.g. "remove"). [RU] имя команды события для поиска (например
	 *      "remove").
	 * ====================
	 */
	static const idEventDef		*FindEvent( const char *name );
};

// [EN] Forward declarations idSaveGame/idRestoreGame: event serialization APIs take these archive objects so
//      Event.h does not depend on SaveGame.h.
// [RU] Предварительные объявления idSaveGame/idRestoreGame: API сериализации событий принимают эти архивы, чтобы
//      Event.h не зависел от SaveGame.h.
class idSaveGame;
class idRestoreGame;

/*
 * ====================
 * [EN] idEvent: one live event instance. Allocated from a block allocator when posted, holds a copy of the
 *      arguments, target object/type, due time and intrusive list node. Events are scheduled in the sorted event
 *      queue and normally freed automatically after ServiceEvents dispatches them or when cancelled; save games
 *      serialize the queue.
 * [RU] idEvent: один живой экземпляр события. Выделяется блочным аллокатором при отправке, хранит копию
 *      аргументов, целевой объект/тип, время срабатывания и узел списка. События ставятся в отсортированную очередь и
 *      обычно освобождаются автоматически после доставки в ServiceEvents или при отмене; сохранения сериализуют
 *      очередь.
 * ====================
 */
class idEvent {
private:
	// [EN] eventdef: descriptor of this event (argument layout and callback identity); non-owning pointer.
	// [RU] eventdef: описание этого события (раскладка аргументов и идентичность обработчика); указатель без
	//      владения.
	const idEventDef			*eventdef;
	// [EN] data: allocated argument byte buffer (GetData), size eventdef->GetArgSize(); owned by this idEvent until
	//      Free().
	// [RU] data: выделенный буфер байтов аргументов (GetData), размер eventdef->GetArgSize(); принадлежит idEvent до
	//      Free().
	byte						*data;
	// [EN] time: absolute due time on gameLocal.time scale in milliseconds (schedule time + delay); ServiceEvents
	//      runs it when gameLocal.time >= time.
	// [RU] time: абсолютное время срабатывания в шкале gameLocal.time в миллисекундах (время постановки + задержка);
	//      ServiceEvents запускает при gameLocal.time >= time.
	int							time;
	// [EN] object: target game object that receives the event; NULL possible only internally/cancelled; must remain
	//      alive while queued.
	// [RU] object: целевой игровой объект-получатель; NULL возможен только внутренне/у отменённого; должен
	//      оставаться жив, пока событие в очереди.
	idClass						*object;
	// [EN] typeinfo: cached class metadata of object at schedule time; used to interpret/restore or dispatch without
	//      virtual calls.
	// [RU] typeinfo: кэшированные метаданные класса object на момент постановки; используются для
	//      интерпретации/восстановления или доставки без виртуальных вызовов.
	const idTypeInfo			*typeinfo;

	// [EN] eventNode: intrusive doubly-linked-list node linking this event into the global sorted pending-event
	//      queue; cleared when removed/freed.
	// [RU] eventNode: узел интрузивного двусвязного списка, связывающий событие с глобальной отсортированной
	//      очередью; очищается при удалении/освобождении.
	idLinkList<idEvent>			eventNode;

	// [EN] eventDataAllocator: block allocator (16 KB blocks, 256-byte alignment) for event argument byte buffers;
	//      avoids per-event heap fragmentation, released/shut down with the event system.
	// [RU] eventDataAllocator: блочный аллокатор (блоки 16 КБ, выравнивание 256 байт) для буферов аргументов
	//      событий; снижает фрагментацию кучи, освобождается при завершении системы событий.
	static idDynamicBlockAlloc<byte, 16 * 1024, 256> eventDataAllocator;


public:
	// [EN] initialized: true between idEvent::Init() and Shutdown(); callers assert it before scheduling/processing;
	//      global public flag.
	// [RU] initialized: true между idEvent::Init() и Shutdown(); вызывающий код проверяет его перед
	//      планированием/обработкой; глобальный публичный флаг.
	static bool					initialized;

								/*
								 * ====================
								 * [EN] ~idEvent: destructor; releases any owned event data buffer/allocator memory and unlinks queue node if
								 *      still present (lifecycle cleanup; normally Free handles queue removal).
								 * [RU] ~idEvent: деструктор; освобождает буфер данных события/память аллокатора и отцепляет узел очереди, если
								 *      он ещё там (очистка жизненного цикла; обычно удаление из очереди делает Free).
								 * ====================
								 */
								~idEvent();

	/*
	 * ====================
	 * [EN] Alloc: allocates an idEvent plus argument buffer from the pool and copies numargs variadic values
	 *      according to evdef's argument types (CopyArgs). Returns the unscheduled event; caller must Schedule it or Free
	 *      it. Used by PostEventArgs.
	 * [RU] Alloc: выделяет idEvent и буфер аргументов из пула и копирует numargs значений из va_list согласно типам
	 *      аргументов evdef (CopyArgs). Возвращает ещё не запланированное событие; вызывающий должен выполнить Schedule
	 *      или Free. Используется PostEventArgs.
	 * @param evdef [EN] event definition describing argument count/types and buffer size. [RU] определение
	 *      события, задающее число/типы аргументов и размер буфера.
	 * @param numargs [EN] number of arguments supplied in args; must match evdef->GetNumArgs() for safe copy.
	 *      [RU] число аргументов в args; для безопасного копирования должно совпадать с
	 *      evdef->GetNumArgs().
	 * @param args [EN] variadic argument list (va_list) positioned at the first argument; values are copied, not
	 *      retained. [RU] список вариативных аргументов (va_list) с первого аргумента; значения
	 *      копируются, а не удерживаются.
	 * @return [EN] newly allocated idEvent ready for Schedule(), or NULL on failure/limit. [RU] новый выделенный
	 *      idEvent, готовый к Schedule(), или NULL при сбое/лимите.
	 * ====================
	 */
	static idEvent				*Alloc( const idEventDef *evdef, int numargs, va_list args );
	/*
	 * ====================
	 * [EN] CopyArgs: helper that marshals variadic arguments into the fixed data buffer according to each format
	 *      character (int/float/vector/string/entity/trace), validating counts and NULL entities. Internal static used by
	 *      Alloc; data holds packed argument bytes/slots.
	 * [RU] CopyArgs: помощник, упаковывающий вариативные аргументы в фиксированный буфер data по символам формата
	 *      (int/float/vector/string/entity/trace) с проверкой количества и NULL-сущностей. Внутренний статический метод,
	 *      используется Alloc; data хранит упакованные байты/слоты аргументов.
	 * @param evdef [EN] event definition whose format drives conversion/copying. [RU] определение события, чей
	 *      формат задаёт преобразование/копирование.
	 * @param numargs [EN] count of variadic values supplied by caller. [RU] число вариативных значений,
	 *      переданных вызывающим.
	 * @param args [EN] variadic list to consume. [RU] список va_list для чтения.
	 * @param data [EN] scratch array of D_EVENT_MAXARGS int slots receiving raw argument data/pointers. [RU]
	 *      рабочий массив из D_EVENT_MAXARGS int-слотов, принимающий сырые данные/указатели
	 *      аргументов.
	 * ====================
	 */
	static void					CopyArgs( const idEventDef *evdef, int numargs, va_list args, int data[ D_EVENT_MAXARGS ]  );
	
	/*
	 * ====================
	 * [EN] Free: unlinks this event from the pending queue if needed, frees its argument data and returns the
	 *      idEvent memory to the pool. Must not be used after free.
	 * [RU] Free: отцепляет событие от очереди при необходимости, освобождает данные аргументов и возвращает память
	 *      idEvent в пул. После освобождения использовать нельзя.
	 * ====================
	 */
	void						Free( void );
	/*
	 * ====================
	 * [EN] Schedule: attaches this event to the target object/class at absolute due time now_ms + time and inserts
	 *      it into the global event queue sorted by due time. Takes ownership of the event's lifetime; does not check
	 *      target liveness (cancellation/removal handles that).
	 * [RU] Schedule: привязывает событие к объекту/классу и абсолютному времени now_ms + time, вставляет в
	 *      глобальную очередь, отсортированную по времени. Берёт на себя владение временем жизни события; не проверяет
	 *      живость цели (этим занимаются отмена/удаление).
	 * @param object [EN] target idClass object that will receive the callback; must stay valid while queued. [RU]
	 *      целевой объект idClass, получающий обработчик; должен оставаться валидным в очереди.
	 * @param cls [EN] class metadata pointer for object used at dispatch. [RU] указатель метаданных класса
	 *      object, используемый при доставке.
	 * @param time [EN] delay in milliseconds from now before ServiceEvents may dispatch it (0 = next service
	 *      pass). [RU] задержка в миллисекундах до возможной доставки ServiceEvents (0 — в ближайшем
	 *      проходе).
	 * ====================
	 */
	void						Schedule( idClass *object, const idTypeInfo *cls, int time );
	/*
	 * ====================
	 * [EN] GetData: returns the mutable argument byte buffer of this event; callers cast to the argument
	 *      struct/array described by eventdef. Owned by the event.
	 * [RU] GetData: возвращает изменяемый буфер байтов аргументов события; вызывающие приводят его к
	 *      структуре/массиву аргументов из eventdef. Память принадлежит событию.
	 * ====================
	 */
	byte						*GetData( void );

	/*
	 * ====================
	 * [EN] CancelEvents: removes/frees all pending events targeting obj, optionally only those whose definition
	 *      equals evdef (NULL = all events for obj). Used when an entity is removed or a system aborts waiting work; safe
	 *      no-op if none match.
	 * [RU] CancelEvents: удаляет/освобождает все ожидающие события объекта obj, при evdef != NULL — только с этим
	 *      определением (NULL — все события объекта). Применяется при удалении сущности или отмене ожидающей работы;
	 *      безопасно, если совпадений нет.
	 * @param obj [EN] target object whose queued events are cancelled; const only for lookup, not retained. [RU]
	 *      целевой объект, чьи события отменяются; const только для поиска, не удерживается.
	 * @param evdef [EN] optional event definition filter; default NULL cancels every event for obj. [RU]
	 *      необязательный фильтр по определению события; по умолчанию NULL отменяет все события obj.
	 * ====================
	 */
	static void					CancelEvents( const idClass *obj, const idEventDef *evdef = NULL );
	/*
	 * ====================
	 * [EN] ClearEventList: frees every event currently in the pending queue (map unload/shutdown cleanup); queue
	 *      becomes empty.
	 * [RU] ClearEventList: освобождает все события очереди (очистка при выгрузке карты/завершении); очередь
	 *      становится пустой.
	 * ====================
	 */
	static void					ClearEventList( void );
	/*
	 * ====================
	 * [EN] ServiceEvents: called once per game frame; walks queued events due at gameLocal.time (sorted by due
	 *      time), dispatches each via ProcessEventArgPtr, and frees it. Processes at most 4096 events per call to avoid
	 *      infinite loops; events posted with delay 0 may wait until next frame/service pass.
	 * [RU] ServiceEvents: вызывается раз за игровой кадр; обходит очередь событий со сроком <= gameLocal.time
	 *      (отсортирована), доставляет каждое через ProcessEventArgPtr и освобождает. Обрабатывает не более 4096 событий
	 *      за вызов против зацикливания; события с нулевой задержкой могут ждать следующего прохода.
	 * ====================
	 */
	static void					ServiceEvents( void );
	/*
	 * ====================
	 * [EN] Init: initializes the event subsystem once (allocator/queue state, initialized=true), called during game
	 *      init before entities post events.
	 * [RU] Init: однократно инициализирует подсистему событий (состояние аллокатора/очереди, initialized=true),
	 *      вызывается при старте игры до отправки событий сущностями.
	 * ====================
	 */
	static void					Init( void );
	/*
	 * ====================
	 * [EN] Shutdown: clears pending events, shuts down eventDataAllocator and resets initialized; called on game
	 *      shutdown.
	 * [RU] Shutdown: очищает ожидающие события, выключает eventDataAllocator и сбрасывает initialized; вызывается
	 *      при завершении игры.
	 * ====================
	 */
	static void					Shutdown( void );

	// save games
	/*
	 * ====================
	 * [EN] Save: original comment: archives object for save game file. Serializes pending event queue count and each
	 *      event's due time, definition name, class name, object reference, argsize and raw argument bytes. Queued events
	 *      survive save/load with remaining relative timing handled by Load.
	 * [RU] Save: оригинальный комментарий: сохраняет объект в файл сохранения. Сериализует число событий очереди и
	 *      для каждого — время срабатывания, имя определения, имя класса, ссылку на объект, argsize и сырые аргументы.
	 *      Очередь сохраняется/загружается; относительное оставшееся время обрабатывается при загрузке.
	 * @param savefile [EN] active save archive writing to the savegame file; non-NULL. [RU] активный архив
	 *      сохранения, пишущий в файл; не NULL.
	 * ====================
	 */
	static void					Save( idSaveGame *savefile );					// archives object for save game file
	/*
	 * ====================
	 * [EN] Restore: original comment: unarchives object from save game file. Reads the saved queue entries,
	 *      recreates event definitions/types and schedules them relative to current time; reports unknown events via
	 *      idRestoreGame::Error.
	 * [RU] Restore: оригинальный комментарий: загружает объект из файла сохранения. Читает сохранённые записи
	 *      очереди, восстанавливает определения/типы событий и планирует их относительно текущего времени; о неизвестных
	 *      событиях сообщает через idRestoreGame::Error.
	 * @param savefile [EN] active restore archive reading the savegame file; non-NULL. [RU] активный архив
	 *      восстановления, читающий файл; не NULL.
	 * ====================
	 */
	static void					Restore( idRestoreGame *savefile );				// unarchives object from save game file
	/*
	 * ====================
	 * [EN] SaveTrace: saves a trace_t event argument in a savegame-friendly layout: writes validity and scalar trace
	 *      fields plus the material name after the trace data (material is a pointer in memory, stored by name and
	 *      resolved on restore).
	 * [RU] SaveTrace: сохраняет аргумент trace_t в пригодном для сохранения виде: пишет валидность, скалярные поля
	 *      трассы и имя материала после данных трассы (в памяти материал — указатель, хранится по имени и находится при
	 *      восстановлении).
	 * @param savefile [EN] save archive receiving the trace fields. [RU] архив сохранения, принимающий поля
	 *      трассы.
	 * @param trace [EN] trace result to serialize; material name is written instead of the pointer. [RU]
	 *      результат трассировки для сериализации; вместо указателя пишется имя материала.
	 * ====================
	 */
	static void					SaveTrace( idSaveGame *savefile, const trace_t &trace );
	/*
	 * ====================
	 * [EN] RestoreTrace: inverse of SaveTrace; reads scalar trace data and the material name, resolves the
	 *      idMaterial back into trace.material. Assumes the same layout written by SaveTrace.
	 * [RU] RestoreTrace: обратная SaveTrace; читает скалярные данные трассы и имя материала, восстанавливает
	 *      idMaterial в trace.material. Рассчитывает на ту же раскладку, что пишет SaveTrace.
	 * @param savefile [EN] restore archive positioned at the trace data. [RU] архив восстановления, установленный
	 *      на данные трассы.
	 * @param trace [EN] trace result structure filled in place; its material pointer is replaced with the
	 *      resolved declaration. [RU] структура результата трассы, заполняемая на месте; указатель
	 *      материала заменяется найденным объявлением.
	 * ====================
	 */
	static void					RestoreTrace( idRestoreGame *savefile, trace_t &trace );
	
};

/*
================
idEvent::GetData
================
*/
/*
 * ====================
 * [EN] idEvent::GetData (inline): returns the argument buffer pointer data; no side effects.
 * [RU] idEvent::GetData (inline): возвращает указатель буфера аргументов data; без побочных эффектов.
 * ====================
 */
ID_INLINE byte *idEvent::GetData( void ) {
	return data;
}

/*
================
idEventDef::GetName
================
*/
/*
 * ====================
 * [EN] idEventDef::GetName (inline): returns the command name pointer.
 * [RU] idEventDef::GetName (inline): возвращает указатель на строку имени команды.
 * ====================
 */
ID_INLINE const char *idEventDef::GetName( void ) const {
	return name;
}

/*
================
idEventDef::GetArgFormat
================
*/
/*
 * ====================
 * [EN] idEventDef::GetArgFormat (inline): returns the format string (may be NULL for no args).
 * [RU] idEventDef::GetArgFormat (inline): возвращает строку формата (может быть NULL без аргументов).
 * ====================
 */
ID_INLINE const char *idEventDef::GetArgFormat( void ) const {
	return formatspec;
}

/*
================
idEventDef::GetFormatspecIndex
================
*/
/*
 * ====================
 * [EN] idEventDef::GetFormatspecIndex (inline): returns the packed formatspec index bitmask.
 * [RU] idEventDef::GetFormatspecIndex (inline): возвращает упакованную битовую маску formatspecIndex.
 * ====================
 */
ID_INLINE unsigned int idEventDef::GetFormatspecIndex( void ) const {
	return formatspecIndex;
}

/*
================
idEventDef::GetReturnType
================
*/
/*
 * ====================
 * [EN] idEventDef::GetReturnType (inline): returns D_EVENT_* return type byte.
 * [RU] idEventDef::GetReturnType (inline): возвращает байт типа возврата D_EVENT_*.
 * ====================
 */
ID_INLINE char idEventDef::GetReturnType( void ) const {
	return returnType;
}

/*
================
idEventDef::GetNumArgs
================
*/
/*
 * ====================
 * [EN] idEventDef::GetNumArgs (inline): returns the argument count.
 * [RU] idEventDef::GetNumArgs (inline): возвращает число аргументов.
 * ====================
 */
ID_INLINE int idEventDef::GetNumArgs( void ) const {
	return numargs;
}

/*
================
idEventDef::GetArgSize
================
*/
/*
 * ====================
 * [EN] idEventDef::GetArgSize (inline): returns packed argument buffer size in bytes.
 * [RU] idEventDef::GetArgSize (inline): возвращает размер упакованного буфера аргументов в байтах.
 * ====================
 */
ID_INLINE size_t idEventDef::GetArgSize( void ) const {
	return argsize;
}

/*
================
idEventDef::GetArgOffset
================
*/
/*
 * ====================
 * [EN] idEventDef::GetArgOffset (inline): returns argOffset[arg] after asserting arg is in [0, D_EVENT_MAXARGS).
 * [RU] idEventDef::GetArgOffset (inline): возвращает argOffset[arg] после проверки arg в [0, D_EVENT_MAXARGS).
 * @param arg [EN] zero-based argument index to locate. [RU] индекс аргумента с нуля.
 * ====================
 */
ID_INLINE int idEventDef::GetArgOffset( int arg ) const {
	assert( ( arg >= 0 ) && ( arg < D_EVENT_MAXARGS ) );
	return argOffset[ arg ];
}

/*
================
idEventDef::GetEventNum
================
*/
/*
 * ====================
 * [EN] idEventDef::GetEventNum (inline): returns registered numeric event id.
 * [RU] idEventDef::GetEventNum (inline): возвращает зарегистрированный числовой id события.
 * ====================
 */
ID_INLINE int idEventDef::GetEventNum( void ) const {
	return eventnum;
}

#endif /* !__SYS_EVENT_H__ */
