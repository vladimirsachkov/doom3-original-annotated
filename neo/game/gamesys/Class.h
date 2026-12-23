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

Base class for all game objects.  Provides fast run-time type checking and run-time
instancing of objects.

*/
// [EN] Translation of the original note: the base class of all game objects; it provides fast run-time type checking and run-time instancing of objects.
// [RU] Перевод исходного комментария: базовый класс всех игровых объектов; обеспечивает быструю проверку типов во время работы и создание экземпляров объектов по имени класса.

// [EN] Include guard: this header is included only once per translation unit.
// [RU] Защита от повторного включения: заголовок подключается один раз на единицу трансляции.
#ifndef __SYS_CLASS_H__
#define __SYS_CLASS_H__

// [EN] Forward declaration: idClass is the base of everything below.
// [RU] Предварительное объявление: idClass — база всего, что ниже.
class idClass;
// [EN] Forward declaration of the run-time type descriptor.
// [RU] Предварительное объявление дескриптора типа времени выполнения.
class idTypeInfo;

// [EN] EV_Remove: event that removes the object at the end of the current frame.
// [RU] EV_Remove: событие, удаляющее объект в конце текущего кадра.
extern const idEventDef EV_Remove;
// [EN] EV_SafeRemove: like EV_Remove, but only when no event is being processed.
// [RU] EV_SafeRemove: как EV_Remove, но только когда не обрабатывается никакое событие.
extern const idEventDef EV_SafeRemove;

// [EN] eventCallback_t: pointer to a member function of idClass taking no arguments; all event handlers have this shape.
// [RU] eventCallback_t: указатель на метод idClass без аргументов; именно такую форму имеют все обработчики событий.
typedef void ( idClass::*eventCallback_t )( void );

// [EN] idEventFunc: binds one event to its handler.
// [RU] idEventFunc: связывает событие с его обработчиком.
template< class Type >
struct idEventFunc {
// [EN] event: the event descriptor.
// [RU] event: дескриптор события.
	const idEventDef	*event;
// [EN] function: the member function that handles it.
// [RU] function: метод, который его обрабатывает.
	eventCallback_t		function;
};

// added & so gcc could compile this
// [EN] EVENT: entry of an event table entry: takes the address of the event and casts the member function to the common callback type.
// [RU] EVENT: запись таблицы событий: берёт адрес события и приводит метод к общему типу колбэка.
#define EVENT( event, function )	{ &( event ), ( void ( idClass::* )( void ) )( &function ) },
// [EN] END_CLASS: closes an event table ({ NULL, NULL };).
// [RU] END_CLASS: закрывает таблицу событий ({ NULL, NULL };).
#define END_CLASS					{ NULL, NULL } };


// [EN] idEventArg: one type-tagged argument of an event (events can carry at most a few primitive values).
// [RU] idEventArg: один аргумент события с тегом типа (события могут нести лишь несколько простых значений).
class idEventArg {
public:
// @type
// [EN] type: D_EVENT_* tag describing what value holds.
// [RU] type: тег D_EVENT_*, описывающий, что хранит value.
	int			type;
// [EN] value: the argument itself; pointers are stored as integers, floats bit-cast.
// [RU] value: сам аргумент; указатели хранятся как целые, float — побитовым приведением.
	int			value;

// [EN] Default constructor: an integer argument with value 0.
// [RU] Конструктор по умолчанию: целочисленный аргумент со значением 0.
	idEventArg()								{ type = D_EVENT_INTEGER; value = 0; };
// [EN] Integer constructor.
// [RU] Конструктор целочисленного аргумента.
// @param data [EN] integer value / [RU] целое значение
	idEventArg( int data )						{ type = D_EVENT_INTEGER; value = data; };
// [EN] Float constructor: the float bits are stored in an int.
// [RU] Конструктор float: биты float сохраняются в int.
// @param data [EN] float value / [RU] значение float
	idEventArg( float data )					{ type = D_EVENT_FLOAT; value = *reinterpret_cast<int *>( &data ); };
// [EN] Vector constructor: stores a pointer to the vector.
// [RU] Конструктор вектора: сохраняет указатель на вектор.
// @param data [EN] 3D vector / [RU] трёхмерный вектор
	idEventArg( idVec3 &data )					{ type = D_EVENT_VECTOR; value = reinterpret_cast<int>( &data ); };
// [EN] String constructor: stores a pointer to the string's characters.
// [RU] Конструктор строки: сохраняет указатель на символы строки.
// @param data [EN] idStr value / [RU] значение idStr
	idEventArg( const idStr &data )				{ type = D_EVENT_STRING; value = reinterpret_cast<int>( data.c_str() ); };
// [EN] C-string constructor.
// [RU] Конструктор C-строки.
// @param data [EN] null-terminated string / [RU] строка, завершённая нулём
	idEventArg( const char *data )				{ type = D_EVENT_STRING; value = reinterpret_cast<int>( data ); };
// [EN] Entity constructor: stores the entity pointer.
// [RU] Конструктор сущности: сохраняет указатель на сущность.
// @param data [EN] entity / [RU] сущность
	idEventArg( const class idEntity *data )	{ type = D_EVENT_ENTITY; value = reinterpret_cast<int>( data ); };
// [EN] Trace constructor: stores a pointer to a trace result.
// [RU] Конструктор трассировки: сохраняет указатель на результат трассировки.
// @param data [EN] trace result / [RU] результат трассировки
	idEventArg( const struct trace_s *data )	{ type = D_EVENT_TRACE; value = reinterpret_cast<int>( data ); };
};

// [EN] idAllocError: exception thrown when memory allocation fails.
// [RU] idAllocError: исключение, бросаемое при ошибке выделения памяти.
class idAllocError : public idException {
public:
// [EN] Constructor: forwards the message to idException.
// [RU] Конструктор: передаёт сообщение в idException.
// @param text [EN] error message / [RU] текст ошибки
	idAllocError( const char *text = "" ) : idException( text ) {}
};

// [EN] Section marker: idClass, the root of the game class hierarchy.
// [RU] Маркер секции: idClass, корень иерархии игровых классов.
/***********************************************************************

  idClass

***********************************************************************/

// [EN] Translation of the original macro documentation: CLASS_PROTOTYPE must appear in every concrete subclass of idClass; it declares the static type descriptor, the factory and the event table.
// [RU] Перевод исходной документации макроса: CLASS_PROTOTYPE должен быть в каждом конкретном подклассе idClass; он объявляет статический дескриптор типа, фабрику экземпляров и таблицу событий.
/*
================
CLASS_PROTOTYPE

This macro must be included in the definition of any subclass of idClass.
It prototypes variables used in class instanciation and type checking.
Use this on single inheritance concrete classes only.
================
*/
// [EN] CLASS_PROTOTYPE(nameofclass): declares Type, CreateInstance(), GetType() and eventCallbacks[] for a concrete class.
// [RU] CLASS_PROTOTYPE(nameofclass): объявляет Type, CreateInstance(), GetType() и eventCallbacks[] для конкретного класса.
// @param nameofclass [EN] the class being declared / [RU] объявляемый класс
#define CLASS_PROTOTYPE( nameofclass )									\
public:																	\
	static	idTypeInfo						Type;						\
	static	idClass							*CreateInstance( void );	\
	virtual	idTypeInfo						*GetType( void ) const;		\
	static	idEventFunc<nameofclass>		eventCallbacks[]

// [EN] Translation of the original macro documentation: CLASS_DECLARATION defines the type descriptor, the factory, GetType and the event table; the superclass must be correct or run-time type information breaks.
// [RU] Перевод исходной документации макроса: CLASS_DECLARATION определяет дескриптор типа, фабрику, GetType и таблицу событий; надкласс должен быть указан верно, иначе информация о типах времени выполнения будет неверной.
/*
================
CLASS_DECLARATION

This macro must be included in the code to properly initialize variables
used in type checking and run-time instanciation.  It also defines the list
of events that the class responds to.  Take special care to ensure that the 
proper superclass is indicated or the run-time type information will be
incorrect.  Use this on concrete classes only.
================
*/
// [EN] CLASS_DECLARATION(nameofsuperclass, nameofclass): implements the members declared by CLASS_PROTOTYPE. CreateInstance() allocates the object, catches idAllocError and calls FindUninitializedMemory() in debug builds.
// [RU] CLASS_DECLARATION(nameofsuperclass, nameofclass): реализует члены, объявленные CLASS_PROTOTYPE. CreateInstance() создаёт объект, перехватывает idAllocError и в отладочной сборке вызывает FindUninitializedMemory().
// @param nameofsuperclass [EN] direct base class / [RU] непосредственный базовый класс
// @param nameofclass [EN] the class being implemented / [RU] реализуемый класс
#define CLASS_DECLARATION( nameofsuperclass, nameofclass )											\
	idTypeInfo nameofclass::Type( #nameofclass, #nameofsuperclass,									\
		( idEventFunc<idClass> * )nameofclass::eventCallbacks,	nameofclass::CreateInstance, ( void ( idClass::* )( void ) )&nameofclass::Spawn,	\
		( void ( idClass::* )( idSaveGame * ) const )&nameofclass::Save, ( void ( idClass::* )( idRestoreGame * ) )&nameofclass::Restore );	\
	idClass *nameofclass::CreateInstance( void ) {													\
		try {																						\
			nameofclass *ptr = new nameofclass;														\
			ptr->FindUninitializedMemory();															\
			return ptr;																				\
		}																							\
		catch( idAllocError & ) {																	\
			return NULL;																			\
		}																							\
	}																								\
	idTypeInfo *nameofclass::GetType( void ) const {												\
		return &( nameofclass::Type );																\
	}																								\
idEventFunc<nameofclass> nameofclass::eventCallbacks[] = {

// [EN] Translation of the original macro documentation: ABSTRACT_PROTOTYPE is the abstract-class version of CLASS_PROTOTYPE.
// [RU] Перевод исходной документации макроса: ABSTRACT_PROTOTYPE — версия CLASS_PROTOTYPE для абстрактного класса.
/*
================
ABSTRACT_PROTOTYPE

This macro must be included in the definition of any abstract subclass of idClass.
It prototypes variables used in class instanciation and type checking.
Use this on single inheritance abstract classes only.
================
*/
// [EN] ABSTRACT_PROTOTYPE(nameofclass): same declarations as CLASS_PROTOTYPE, for abstract classes.
// [RU] ABSTRACT_PROTOTYPE(nameofclass): те же объявления, что у CLASS_PROTOTYPE, но для абстрактных классов.
// @param nameofclass [EN] the abstract class / [RU] абстрактный класс
#define ABSTRACT_PROTOTYPE( nameofclass )								\
public:																	\
	static	idTypeInfo						Type;						\
	static	idClass							*CreateInstance( void );	\
	virtual	idTypeInfo						*GetType( void ) const;		\
	static	idEventFunc<nameofclass>		eventCallbacks[]

// [EN] Translation of the original macro documentation: ABSTRACT_DECLARATION defines the type descriptor and event table of an abstract class; instantiating it is an error.
// [RU] Перевод исходной документации макроса: ABSTRACT_DECLARATION определяет дескриптор типа и таблицу событий абстрактного класса; создавать его экземпляр нельзя.
/*
================
ABSTRACT_DECLARATION

This macro must be included in the code to properly initialize variables
used in type checking.  It also defines the list of events that the class
responds to.  Take special care to ensure that the proper superclass is
indicated or the run-time tyep information will be incorrect.  Use this
on abstract classes only.
================
*/
// [EN] ABSTRACT_DECLARATION(nameofsuperclass, nameofclass): like CLASS_DECLARATION, but CreateInstance() calls gameLocal.Error() instead of allocating.
// [RU] ABSTRACT_DECLARATION(nameofsuperclass, nameofclass): как CLASS_DECLARATION, но CreateInstance() вызывает gameLocal.Error() вместо создания объекта.
// @param nameofsuperclass [EN] direct base class / [RU] непосредственный базовый класс
// @param nameofclass [EN] the abstract class / [RU] абстрактный класс
#define ABSTRACT_DECLARATION( nameofsuperclass, nameofclass )										\
	idTypeInfo nameofclass::Type( #nameofclass, #nameofsuperclass,									\
		( idEventFunc<idClass> * )nameofclass::eventCallbacks, nameofclass::CreateInstance, ( void ( idClass::* )( void ) )&nameofclass::Spawn,	\
		( void ( idClass::* )( idSaveGame * ) const )&nameofclass::Save, ( void ( idClass::* )( idRestoreGame * ) )&nameofclass::Restore );	\
	idClass *nameofclass::CreateInstance( void ) {													\
		gameLocal.Error( "Cannot instanciate abstract class %s.", #nameofclass );					\
		return NULL;																				\
	}																								\
	idTypeInfo *nameofclass::GetType( void ) const {												\
		return &( nameofclass::Type );																\
	}																								\
	idEventFunc<nameofclass> nameofclass::eventCallbacks[] = {

// [EN] classSpawnFunc_t: pointer to a member function used to run Spawn().
// [RU] classSpawnFunc_t: указатель на метод, используемый для вызова Spawn().
typedef void ( idClass::*classSpawnFunc_t )( void );

// [EN] Forward declaration of the save writer.
// [RU] Предварительное объявление класса записи сохранений.
class idSaveGame;
// [EN] Forward declaration of the save reader.
// [RU] Предварительное объявление класса чтения сохранений.
class idRestoreGame;

// [EN] idClass: base class of every object in the game; it gives each object a run-time type, events and the ability to be saved.
// [RU] idClass: базовый класс каждого объекта игры; даёт объекту тип времени выполнения, события и возможность сохранения.
class idClass {
public:
// [EN] Registers idClass itself as an abstract type (it cannot be instantiated directly).
// [RU] Регистрирует сам idClass как абстрактный тип (его нельзя создать напрямую).
	ABSTRACT_PROTOTYPE( idClass );

#ifdef ID_REDIRECT_NEWDELETE
#undef new
#endif
// [EN] operator new: custom allocation so that objects are tracked (memory statistics in debug builds).
// [RU] operator new: собственное выделение памяти, чтобы объекты учитывались (статистика памяти в отладочных сборках).
	void *						operator new( size_t );
// [EN] Placement new used by the memory-debugging macros: it records file and line.
// [RU] Placement new для макросов отладки памяти: запоминает файл и строку.
	void *						operator new( size_t s, int, int, char *, int );
// [EN] operator delete: matching deallocation.
// [RU] operator delete: парное освобождение памяти.
	void						operator delete( void * );
// [EN] Placement delete: matching the placement new above.
// [RU] Placement delete: парный к placement new выше.
	void						operator delete( void *, int, int, char *, int );
#ifdef ID_REDIRECT_NEWDELETE
#define new ID_DEBUG_NEW
#endif

// [EN] Virtual destructor, so subclasses are destroyed correctly through an idClass pointer.
// [RU] Виртуальный деструктор, чтобы подклассы корректно разрушались через указатель idClass.
	virtual						~idClass();

// [EN] Spawn: runs the Spawn event on the object (it must be registered in the event table).
// [RU] Spawn: запускает событие Spawn у объекта (оно должно быть в таблице событий).
	void						Spawn( void );
// [EN] CallSpawn: calls the spawn function of the class, determined by its type.
// [RU] CallSpawn: вызывает функцию spawn класса, определённую его типом.
	void						CallSpawn( void );
// [EN] IsType: true if the object is of the given type or a subclass of it.
// [RU] IsType: true, если объект имеет заданный тип или является его подклассом.
// @param c [EN] type to test against / [RU] тип для проверки
// @return [EN] true if this object is a `c` / [RU] true, если объект является `c`
	bool						IsType( const idTypeInfo &c ) const;
// [EN] GetClassname: name of the object's class.
// [RU] GetClassname: имя класса объекта.
// @return [EN] class name / [RU] имя класса
	const char *				GetClassname( void ) const;
// [EN] GetSuperclass: name of the direct base class.
// [RU] GetSuperclass: имя непосредственного базового класса.
// @return [EN] superclass name / [RU] имя надкласса
	const char *				GetSuperclass( void ) const;
// [EN] FindUninitializedMemory: debug helper that detects member variables that have not been initialized by the constructor (HeapCheck).
// [RU] FindUninitializedMemory: отладочный помощник, находящий поля, не инициализированные конструктором (HeapCheck).
	void						FindUninitializedMemory( void );

// [EN] Save: writes the object state; intentionally empty here, subclasses override it.
// [RU] Save: записывает состояние объекта; здесь намеренно пусто, подклассы переопределяют.
// @param savefile [EN] save writer / [RU] писатель сохранения
	void						Save( idSaveGame *savefile ) const {};
// [EN] Restore: reads the object state; intentionally empty here, subclasses override it.
// [RU] Restore: читает состояние объекта; здесь намеренно пусто, подклассы переопределяют.
// @param savefile [EN] save reader / [RU] читатель сохранения
	void						Restore( idRestoreGame *savefile ) {};

// [EN] RespondsTo: true if the object handles the given event.
// [RU] RespondsTo: true, если объект обрабатывает заданное событие.
// @param ev [EN] event to test / [RU] проверяемое событие
// @return [EN] true if the event is handled / [RU] true, если событие обрабатывается
	bool						RespondsTo( const idEventDef &ev ) const;

// [EN] PostEventMS: schedules an event in `time` milliseconds; the overloads take 0..8 typed arguments. Returns false if the event cannot be posted.
// [RU] PostEventMS: планирует событие через `time` миллисекунд; перегрузки принимают 0..8 типизированных аргументов. Возвращает false, если событие не удалось поставить.
// @param ev [EN] event to post / [RU] событие для постановки
// @param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
// @param arg1 [EN] first event argument / [RU] первый аргумент события
// @param arg2 [EN] second event argument / [RU] второй аргумент события
// @param arg3 [EN] third event argument / [RU] третий аргумент события
// @param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
// @param arg5 [EN] fifth event argument / [RU] пятый аргумент события
// @param arg6 [EN] sixth event argument / [RU] шестой аргумент события
// @param arg7 [EN] seventh event argument / [RU] седьмой аргумент события
// @param arg8 [EN] eighth event argument / [RU] восьмой аргумент события
// @return [EN] true if the event was posted / [RU] true, если событие поставлено
	bool						PostEventMS( const idEventDef *ev, int time );
	bool						PostEventMS( const idEventDef *ev, int time, idEventArg arg1 );
	bool						PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2 );
	bool						PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3 );
	bool						PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4 );
	bool						PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5 );
	bool						PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6 );
	bool						PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7 );
	bool						PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7, idEventArg arg8 );

// [EN] PostEventSec: same as PostEventMS, but the delay is in seconds (float); overloads take 0..8 arguments.
// [RU] PostEventSec: то же, что PostEventMS, но задержка в секундах (float); перегрузки принимают 0..8 аргументов.
// @param ev [EN] event to post / [RU] событие для постановки
// @param time [EN] delay in seconds / [RU] задержка в секундах
// @param arg1 [EN] first event argument / [RU] первый аргумент события
// @param arg2 [EN] second event argument / [RU] второй аргумент события
// @param arg3 [EN] third event argument / [RU] третий аргумент события
// @param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
// @param arg5 [EN] fifth event argument / [RU] пятый аргумент события
// @param arg6 [EN] sixth event argument / [RU] шестой аргумент события
// @param arg7 [EN] seventh event argument / [RU] седьмой аргумент события
// @param arg8 [EN] eighth event argument / [RU] восьмой аргумент события
// @return [EN] true if the event was posted / [RU] true, если событие поставлено
	bool						PostEventSec( const idEventDef *ev, float time );
	bool						PostEventSec( const idEventDef *ev, float time, idEventArg arg1 );
	bool						PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2 );
	bool						PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3 );
	bool						PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4 );
	bool						PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5 );
	bool						PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6 );
	bool						PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7 );
	bool						PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7, idEventArg arg8 );

// [EN] ProcessEvent: runs an event immediately; overloads take 0..8 typed arguments. Returns false if the object does not respond to the event.
// [RU] ProcessEvent: выполняет событие немедленно; перегрузки принимают 0..8 типизированных аргументов. Возвращает false, если объект не обрабатывает событие.
// @param ev [EN] event to run / [RU] выполняемое событие
// @param arg1 [EN] first event argument / [RU] первый аргумент события
// @param arg2 [EN] second event argument / [RU] второй аргумент события
// @param arg3 [EN] third event argument / [RU] третий аргумент события
// @param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
// @param arg5 [EN] fifth event argument / [RU] пятый аргумент события
// @param arg6 [EN] sixth event argument / [RU] шестой аргумент события
// @param arg7 [EN] seventh event argument / [RU] седьмой аргумент события
// @param arg8 [EN] eighth event argument / [RU] восьмой аргумент события
// @return [EN] true if the event was handled / [RU] true, если событие обработано
	bool						ProcessEvent( const idEventDef *ev );
	bool						ProcessEvent( const idEventDef *ev, idEventArg arg1 );
	bool						ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2 );
	bool						ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3 );
	bool						ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4 );
	bool						ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5 );
	bool						ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6 );
	bool						ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7 );
	bool						ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7, idEventArg arg8 );

// [EN] ProcessEventArgPtr: runs an event with arguments passed through a raw pointer block (used by the script interpreter).
// [RU] ProcessEventArgPtr: выполняет событие с аргументами через сырой блок памяти (используется интерпретатором скриптов).
// @param ev [EN] event to run / [RU] выполняемое событие
// @param data [EN] pointer to the packed arguments / [RU] указатель на упакованные аргументы
// @return [EN] true if the event was handled / [RU] true, если событие обработано
	bool						ProcessEventArgPtr( const idEventDef *ev, int *data );
// [EN] CancelEvents: removes all pending events of the given type from the event queue.
// [RU] CancelEvents: удаляет из очереди все отложенные события заданного типа.
// @param ev [EN] event type to cancel / [RU] тип отменяемых событий
	void						CancelEvents( const idEventDef *ev );

// [EN] Event_Remove: handler of EV_Remove.
// [RU] Event_Remove: обработчик EV_Remove.
	void						Event_Remove( void );

	// Static functions
// [EN] Init: initializes the class system (called once at game start).
// [RU] Init: инициализирует систему классов (вызывается один раз при старте игры).
	static void					Init( void );
// [EN] Shutdown: frees the class system.
// [RU] Shutdown: освобождает систему классов.
	static void					Shutdown( void );
// [EN] GetClass: finds a type descriptor by class name.
// [RU] GetClass: находит дескриптор типа по имени класса.
// @param name [EN] class name / [RU] имя класса
// @return [EN] type descriptor or NULL / [RU] дескриптор типа или NULL
	static idTypeInfo *			GetClass( const char *name );
// [EN] DisplayInfo_f: console command that prints info about a class.
// [RU] DisplayInfo_f: консольная команда, печатающая сведения о классе.
// @param args [EN] command arguments (class name) / [RU] аргументы команды (имя класса)
	static void					DisplayInfo_f( const idCmdArgs &args );
// [EN] ListClasses_f: console command that lists all known classes.
// [RU] ListClasses_f: консольная команда, перечисляющая все известные классы.
// @param args [EN] command arguments / [RU] аргументы команды
	static void					ListClasses_f( const idCmdArgs &args );
// [EN] CreateInstance: creates an object by class name.
// [RU] CreateInstance: создаёт объект по имени класса.
// @param name [EN] class name / [RU] имя класса
// @return [EN] new object or NULL / [RU] новый объект или NULL
	static idClass *			CreateInstance( const char *name );
// [EN] GetNumTypes: number of registered types.
// [RU] GetNumTypes: число зарегистрированных типов.
// @return [EN] number of types / [RU] число типов
	static int					GetNumTypes( void ) { return types.Num(); }
// [EN] GetTypeNumBits: number of bits needed to store a type number.
// [RU] GetTypeNumBits: число бит, нужное для хранения номера типа.
// @return [EN] bit count / [RU] число бит
	static int					GetTypeNumBits( void ) { return typeNumBits; }
// [EN] GetType: type descriptor by number.
// [RU] GetType: дескриптор типа по номеру.
// @param num [EN] type number / [RU] номер типа
// @return [EN] type descriptor / [RU] дескриптор типа
	static idTypeInfo *			GetType( int num );

private:
// [EN] CallSpawnFunc: returns the spawn function pointer of a type.
// [RU] CallSpawnFunc: возвращает указатель на функцию spawn типа.
// @param cls [EN] type descriptor / [RU] дескриптор типа
// @return [EN] spawn function / [RU] функция spawn
	classSpawnFunc_t			CallSpawnFunc( idTypeInfo *cls );

// [EN] PostEventArgs: common implementation of the PostEventMS/Sec overloads (variadic arguments).
// [RU] PostEventArgs: общая реализация перегрузок PostEventMS/Sec (аргументы переменной длины).
// @param ev [EN] event to post / [RU] событие для постановки
// @param time [EN] delay / [RU] задержка
// @param numargs [EN] number of arguments / [RU] число аргументов
// @param ... [EN] the arguments / [RU] сами аргументы
// @return [EN] true if posted / [RU] true, если поставлено
	bool						PostEventArgs( const idEventDef *ev, int time, int numargs, ... );
// [EN] ProcessEventArgs: common implementation of the ProcessEvent overloads.
// [RU] ProcessEventArgs: общая реализация перегрузок ProcessEvent.
// @param ev [EN] event to run / [RU] выполняемое событие
// @param numargs [EN] number of arguments / [RU] число аргументов
// @param ... [EN] the arguments / [RU] сами аргументы
// @return [EN] true if handled / [RU] true, если обработано
	bool						ProcessEventArgs( const idEventDef *ev, int numargs, ... );

// [EN] Event_SafeRemove: handler of EV_SafeRemove.
// [RU] Event_SafeRemove: обработчик EV_SafeRemove.
	void						Event_SafeRemove( void );

// [EN] initialized: true once Init() has run.
// [RU] initialized: true после вызова Init().
	static bool					initialized;
// [EN] types: all registered type descriptors, indexed by type number.
// [RU] types: все зарегистрированные дескрипторы типов, индексированные номером типа.
	static idList<idTypeInfo *>	types;
// [EN] typenums: type descriptors sorted for fast lookup.
// [RU] typenums: дескрипторы типов, упорядоченные для быстрого поиска.
	static idList<idTypeInfo *>	typenums;
// [EN] typeNumBits: bits needed for a type number.
// [RU] typeNumBits: число бит для номера типа.
	static int					typeNumBits;
// [EN] memused: memory used by game objects (debug statistics).
// [RU] memused: память, занятая игровыми объектами (отладочная статистика).
	static int					memused;
// [EN] numobjects: number of live game objects (debug statistics).
// [RU] numobjects: число живых игровых объектов (отладочная статистика).
	static int					numobjects;
};

// [EN] Section marker: idTypeInfo, the run-time descriptor of a class.
// [RU] Маркер секции: idTypeInfo, дескриптор класса времени выполнения.
/***********************************************************************

  idTypeInfo

***********************************************************************/

// [EN] idTypeInfo: describes one class at run time: its name, its base class, how to create it, its events and its place in the type hierarchy.
// [RU] idTypeInfo: описывает класс во время работы: имя, базовый класс, способ создания, события и место в иерархии типов.
class idTypeInfo {
public:
// [EN] classname: name of the class.
// [RU] classname: имя класса.
	const char *				classname;
// [EN] superclass: name of the direct base class.
// [RU] superclass: имя непосредственного базового класса.
	const char *				superclass;
// [EN] CreateInstance: factory function for this class.
// [RU] CreateInstance: фабричная функция этого класса.
	idClass *					( *CreateInstance )( void );
// [EN] Spawn: pointer to the member function that spawns the object.
// [RU] Spawn: указатель на метод, который «спавнит» объект.
	void						( idClass::*Spawn )( void );
// [EN] Save: pointer to the member function that writes the object (const).
// [RU] Save: указатель на метод записи объекта (const).
	void						( idClass::*Save )( idSaveGame *savefile ) const;
// [EN] Restore: pointer to the member function that reads the object.
// [RU] Restore: указатель на метод чтения объекта.
	void						( idClass::*Restore )( idRestoreGame *savefile );

// [EN] eventCallbacks: null-terminated table of event/handler pairs of this class.
// [RU] eventCallbacks: таблица пар «событие/обработчик» этого класса, завершённая NULL.
	idEventFunc<idClass> *		eventCallbacks;
// [EN] eventMap: event number to handler lookup, built from eventCallbacks and the base classes.
// [RU] eventMap: таблица «номер события → обработчик», построенная из eventCallbacks и базовых классов.
	eventCallback_t *			eventMap;
// [EN] super: descriptor of the direct base class.
// [RU] super: дескриптор непосредственного базового класса.
	idTypeInfo *				super;
// [EN] next: next type in the registration list.
// [RU] next: следующий тип в списке регистрации.
	idTypeInfo *				next;
// [EN] freeEventMap: true if eventMap was allocated and must be freed.
// [RU] freeEventMap: true, если eventMap выделен и его нужно освободить.
	bool						freeEventMap;
// [EN] typeNum: number assigned to this type (used by IsType).
// [RU] typeNum: номер, присвоенный этому типу (используется IsType).
	int							typeNum;
// [EN] lastChild: highest type number among all subclasses (the type occupies the range typeNum..lastChild).
// [RU] lastChild: максимальный номер среди всех подклассов (тип занимает диапазон typeNum..lastChild).
	int							lastChild;

// [EN] node: position of this type in the type hierarchy tree.
// [RU] node: положение типа в дереве иерархии типов.
	idHierarchy<idTypeInfo>		node;

// [EN] Constructor: fills the descriptor from the CLASS_DECLARATION macro data.
// [RU] Конструктор: заполняет дескриптор данными из макроса CLASS_DECLARATION.
// @param classname [EN] class name / [RU] имя класса
// @param superclass [EN] base class name / [RU] имя базового класса
// @param eventCallbacks [EN] event table / [RU] таблица событий
// @param CreateInstance [EN] factory function / [RU] фабричная функция
// @param Spawn [EN] spawn method / [RU] метод spawn
// @param Save [EN] save method / [RU] метод сохранения
// @param Restore [EN] restore method / [RU] метод восстановления
								idTypeInfo( const char *classname, const char *superclass, 
												idEventFunc<idClass> *eventCallbacks, idClass *( *CreateInstance )( void ), void ( idClass::*Spawn )( void ),
												void ( idClass::*Save )( idSaveGame *savefile ) const, void	( idClass::*Restore )( idRestoreGame *savefile ) );
// [EN] Destructor: frees the event map if it was allocated.
// [RU] Деструктор: освобождает таблицу событий, если она была выделена.
								~idTypeInfo();

// [EN] Init: resolves the base class and builds the event map.
// [RU] Init: находит базовый класс и строит таблицу событий.
	void						Init( void );
// [EN] Shutdown: releases resources of this descriptor.
// [RU] Shutdown: освобождает ресурсы дескриптора.
	void						Shutdown( void );

// [EN] IsType: true if this type is the given type or a subclass of it.
// [RU] IsType: true, если этот тип совпадает с заданным или является его подклассом.
// @param superclass [EN] type to test against / [RU] тип для проверки
// @return [EN] true if this type is inside `superclass` / [RU] true, если тип входит в `superclass`
	bool						IsType( const idTypeInfo &superclass ) const;
// [EN] RespondsTo: true if this type handles the given event.
// [RU] RespondsTo: true, если этот тип обрабатывает заданное событие.
// @param ev [EN] event to test / [RU] проверяемое событие
// @return [EN] true if handled / [RU] true, если обрабатывается
	bool						RespondsTo( const idEventDef &ev ) const;
};

// [EN] Translation of the original comment: checks whether the object's class is a subclass of the given type. Because type numbers of a class and all its subclasses form one contiguous range, the check is just typeNum >= type.typeNum && typeNum <= type.lastChild.
// [RU] Перевод исходного комментария: проверяет, является ли класс объекта подклассом заданного типа. Так как номера класса и всех его подклассов идут подряд, проверка сводится к typeNum >= type.typeNum && typeNum <= type.lastChild.
/*
================
idTypeInfo::IsType

Checks if the object's class is a subclass of the class defined by the 
passed in idTypeInfo.
================
*/
// [EN] IsType: inline range test on type numbers (see the comment above).
// [RU] IsType: встроенная проверка диапазона номеров типов (см. комментарий выше).
// @param type [EN] type to test against / [RU] тип для проверки
// @return [EN] true if this type is `type` or a subclass / [RU] true, если этот тип — `type` или его подкласс
ID_INLINE bool idTypeInfo::IsType( const idTypeInfo &type ) const {
	return ( ( typeNum >= type.typeNum ) && ( typeNum <= type.lastChild ) );
}

// [EN] Translation of the original banner: idTypeInfo::RespondsTo.
// [RU] Перевод исходного баннера: idTypeInfo::RespondsTo.
/*
================
idTypeInfo::RespondsTo
================
*/
// [EN] RespondsTo: looks up the event number in eventMap; an empty entry means the event is not handled.
// [RU] RespondsTo: ищет номер события в eventMap; пустая запись означает, что событие не обрабатывается.
// @param ev [EN] event to test / [RU] проверяемое событие
// @return [EN] true if eventMap has a handler for it / [RU] true, если в eventMap есть обработчик
ID_INLINE bool idTypeInfo::RespondsTo( const idEventDef &ev ) const {
	assert( idEvent::initialized );
	if ( !eventMap[ ev.GetEventNum() ] ) {
		// we don't respond to this event
		return false;
	}

	return true;
}

// [EN] Translation of the original comment: idClass::IsType checks whether the object's class is a subclass of the given type.
// [RU] Перевод исходного комментария: idClass::IsType проверяет, является ли класс объекта подклассом заданного типа.
/*
================
idClass::IsType

Checks if the object's class is a subclass of the class defined by the 
passed in idTypeInfo.
================
*/
// [EN] IsType: gets the object's type descriptor and delegates to idTypeInfo::IsType.
// [RU] IsType: получает дескриптор типа объекта и передаёт проверку в idTypeInfo::IsType.
// @param superclass [EN] type to test against / [RU] тип для проверки
// @return [EN] true if the object is of that type or a subclass / [RU] true, если объект этого типа или его подкласс
ID_INLINE bool idClass::IsType( const idTypeInfo &superclass ) const {
	idTypeInfo *subclass;

	subclass = GetType();
	return subclass->IsType( superclass );
}

// [EN] Translation of the original banner: idClass::RespondsTo.
// [RU] Перевод исходного баннера: idClass::RespondsTo.
/*
================
idClass::RespondsTo
================
*/
// [EN] RespondsTo: delegates to the object's type descriptor.
// [RU] RespondsTo: передаёт проверку дескриптору типа объекта.
// @param ev [EN] event to test / [RU] проверяемое событие
// @return [EN] true if the object handles it / [RU] true, если объект его обрабатывает
ID_INLINE bool idClass::RespondsTo( const idEventDef &ev ) const {
	const idTypeInfo *c;

	assert( idEvent::initialized );
	c = GetType();
	return c->RespondsTo( ev );
}

// [EN] End of the include guard.
// [RU] Конец защиты от повторного включения.
#endif /* !__SYS_CLASS_H__ */
