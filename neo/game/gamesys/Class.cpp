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

Base class for all C++ objects.  Provides fast run-time type checking and run-time
instancing of objects.

*/

/*
=============================================================================
[EN] File overview (Class.cpp): implements the Doom 3 run-time type and event
     system: idTypeInfo descriptors (class name, superclass, factory, Spawn/
     Save/Restore pointers, event callback tables) and idClass base object
     methods. Every game object inherits idClass and is registered in the
     global class hierarchy so it can be type-checked quickly (IsType via
     contiguous type-number ranges), instantiated by class name, contacted via
     posted/immediate events, tracked by debug memory counters and saved.
[RU] Обзор файла (Class.cpp): реализация системы типов времени выполнения и
     событий Doom 3: дескрипторы idTypeInfo (имя класса, надкласс, фабрика,
     указатели Spawn/Save/Restore, таблицы обработчиков событий) и методы
     базового объекта idClass. Каждый игровой объект наследует idClass и
     регистрируется в глобальной иерархии классов, чтобы его можно было быстро
     проверять по типу (IsType по непрерывному диапазону номеров типов),
     создавать по имени класса, вызывать через отложенные/немедленные события,
     учитывать в отладочных счётчиках памяти и сохранять.

[EN] Translation of the original header note above: base class for all C++
     objects; provides fast run-time type checking and run-time instancing of
     objects.
[RU] Перевод исходного комментария выше: базовый класс всех C++-объектов;
     обеспечивает быструю проверку типов во время работы и создание
     экземпляров объектов по имени класса.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, memory helpers). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, помощники памяти).
#include "../../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: gameLocal, idEntity/idThread declarations, debug macros and event system glue. / [RU] Главный заголовок игры: gameLocal, объявления idEntity/idThread, отладочные макросы и связка системы событий.
#include "../Game_local.h"

// [EN] TypeInfo header: declaration of idTypeInfo (constructor signature etc.) used by macro-generated descriptors. / [RU] Заголовок TypeInfo: объявление idTypeInfo (сигнатура конструктора и т.д.) для дескрипторов из макросов.
#include "TypeInfo.h"


/***********************************************************************

  idTypeInfo

***********************************************************************/

// this is the head of a singly linked list of all the idTypes
// [EN] Existing header comment above: section "idTypeInfo"; typelist is the head of a singly linked alphabetical list of all idTypeInfo descriptors (used before the fast tables are initialized). / [RU] Существующий комментарий выше: секция «idTypeInfo»; typelist — голова односвязного алфавитного списка всех дескрипторов idTypeInfo (используется до инициализации быстрых таблиц).
static idTypeInfo				*typelist = NULL;
// [EN] File-static hierarchy tree of all registered types; Init() parents each type node under its superclass node (or root) and later walks it to assign contiguous type numbers. / [RU] Файловое дерево иерархии всех зарегистрированных типов; Init() привязывает узел каждого типа к узлу надкласса (или корню), а затем обходит его для назначения непрерывных номеров типов.
static idHierarchy<idTypeInfo>	classHierarchy;
// [EN] Total bytes allocated for per-class eventMap lookup arrays (debug statistic printed by idClass::Init). / [RU] Всего байт, выделенных под таблицы eventMap классов (отладочная статистика, печатаемая idClass::Init).
static int						eventCallbackMemory	= 0;

/*
================
idTypeInfo::idClassType()

Constructor for class.  Should only be called from CLASS_DECLARATION macro.
Handles linking class definition into class hierarchy.  This should only happen
at startup as idTypeInfos are statically defined.  Since static variables can be
initialized in any order, the constructor must handle the case that subclasses
are initialized before superclasses.
================
*/
/*
================
[EN] idTypeInfo::idTypeInfo: constructor for one class descriptor; only called
     from CLASS_DECLARATION/ABSTRACT_DECLARATION static Type definitions during
     static initialization. Stores the class/superclass names, event callback
     table, factory/Spawn/Save/Restore member pointers, resolves the direct
     superclass descriptor via idClass::GetClass(), marks eventMap as not yet
     allocated (freeEventMap=false) and zeroes typeNum/lastChild. Because
     static objects may initialize in any order, first scans typelist to fix
     up already-created subclasses whose superclass was NULL but whose saved
     superclass name matches this class (skipping idClass), setting their
     super pointer. Then inserts this descriptor into typelist sorted
     alphabetically by classname (asserting no duplicate class name in debug);
     appends at the end if larger than all existing names.
[RU] idTypeInfo::idTypeInfo: конструктор дескриптора класса; вызывается только
     статическими определениями Type из CLASS_DECLARATION/ABSTRACT_DECLARATION
     при статической инициализации. Сохраняет имена класса/надкласса, таблицу
     событий, указатели фабрики/Spawn/Save/Restore, находит дескриптор прямого
     надкласса через idClass::GetClass(), помечает eventMap как ещё не
     выделенную (freeEventMap=false) и обнуляет typeNum/lastChild. Поскольку
     статические объекты могут инициализироваться в любом порядке, сначала
     проходит typelist и исправляет уже созданные подклассы, у которых super
     NULL, но сохранённое имя надкласса совпадает с текущим классом (кроме
     idClass), выставляя им super. Затем вставляет дескриптор в typelist по
     алфавиту classname (с assert на отсутствие дубликата в отладке) или
     добавляет в конец, если имя больше всех существующих.
@param classname [EN] class name string (from macro stringification) / [RU] строка имени класса (из строкификации макроса)
@param superclass [EN] direct base class name string / [RU] строка имени непосредственного базового класса
@param eventCallbacks [EN] NULL-terminated event/handler table / [RU] таблица событий/обработчиков, завершённая NULL
@param CreateInstance [EN] factory function for this class / [RU] фабричная функция этого класса
@param Spawn [EN] pointer to Spawn member function / [RU] указатель на метод Spawn
@param Save [EN] pointer to const Save member function / [RU] указатель на const-метод Save
@param Restore [EN] pointer to Restore member function / [RU] указатель на метод Restore
================
*/
idTypeInfo::idTypeInfo( const char *classname, const char *superclass, idEventFunc<idClass> *eventCallbacks, idClass *( *CreateInstance )( void ),
	void ( idClass::*Spawn )( void ), void ( idClass::*Save )( idSaveGame *savefile ) const, void ( idClass::*Restore )( idRestoreGame *savefile ) ) {

	// [EN] Local pointer: iterates existing descriptors in typelist during subclass-before-superclass fixup. / [RU] Локальный указатель: перебирает существующие дескрипторы в typelist при исправлении порядка «подкласс раньше надкласса».
	idTypeInfo *type;
	// [EN] Local pointer-to-pointer: insertion position while scanning typelist alphabetically. / [RU] Локальный указатель на указатель: позиция вставки при алфавитном сканировании typelist.
	idTypeInfo **insert;

	// [EN] Store the class name pointer (static string from macro). / [RU] Сохранить указатель имени класса (статическая строка из макроса).
	this->classname			= classname;
	// [EN] Store the superclass name pointer (used for deferred resolution/lookup output). / [RU] Сохранить указатель имени надкласса (используется для отложенного поиска/вывода).
	this->superclass		= superclass;
	// [EN] Store pointer to this class's event table (NULL-terminated EVENT entries). / [RU] Сохранить указатель таблицы событий класса (записи EVENT, завершённые NULL).
	this->eventCallbacks	= eventCallbacks;
	// [EN] eventMap is not built yet; Init() will fill it (or share superclass's table). / [RU] eventMap ещё не построена; Init() заполнит её (или возьмёт общую таблицу надкласса).
	this->eventMap			= NULL;
	// [EN] Store member function pointer used to call Spawn for this class. / [RU] Сохранить указатель метода для вызова Spawn этого класса.
	this->Spawn				= Spawn;
	// [EN] Store member function pointer used to save this class's object state. / [RU] Сохранить указатель метода сохранения состояния объекта этого класса.
	this->Save				= Save;
	// [EN] Store member function pointer used to restore this class's object state. / [RU] Сохранить указатель метода восстановления состояния объекта этого класса.
	this->Restore			= Restore;
	// [EN] Store factory function pointer creating a bare instance of this class (or its macro-generated wrapper). / [RU] Сохранить указатель фабричной функции, создающей экземпляр этого класса (или обёртки из макроса).
	this->CreateInstance	= CreateInstance;
	// [EN] Resolve direct superclass descriptor now if already registered; may be NULL if it has not been constructed yet. / [RU] Сразу найти дескриптор прямого надкласса, если он уже зарегистрирован; может быть NULL, если ещё не создан.
	this->super				= idClass::GetClass( superclass );
	// [EN] eventMap pointer is not owned yet (false = do not delete it in Shutdown). / [RU] Указатель eventMap пока не принадлежит классу (false = не удалять в Shutdown).
	this->freeEventMap		= false;
	// [EN] Type number is assigned later by idClass::Init; zero until then. / [RU] Номер типа назначается позже в idClass::Init; до этого ноль.
	typeNum					= 0;
	// [EN] Last descendant type-number offset is calculated later during Init; zero initially. / [RU] Смещение последнего типа-потомка вычисляется позже в Init; изначально ноль.
	lastChild				= 0;

	// Check if any subclasses were initialized before their superclass
	// [EN] Existing comment above translated: check for subclasses that were statically initialized before their superclass, walking the linked list. / [RU] Перевод комментария выше: проверить подклассы, статически инициализированные раньше надкласса, проходя связный список.
	for( type = typelist; type != NULL; type = type->next ) {
		// [EN] If an existing type has no resolved super yet, its saved superclass name matches this class name, and it is not "idClass" itself, link it to this descriptor. / [RU] Если у существующего типа ещё нет super, сохранённое имя надкласса совпадает с именем этого класса и это не сам "idClass", связать его с этим дескриптором.
		if ( ( type->super == NULL ) && !idStr::Cmp( type->superclass, this->classname ) &&
			idStr::Cmp( type->classname, "idClass" ) ) {
			// [EN] Fix up the orphan subclass's super pointer now that its base exists. / [RU] Исправить указатель super у «осиротевшего» подкласса, теперь когда его база существует.
			type->super	= this;
		}
	}

	// Insert sorted
	// [EN] Existing comment "Insert sorted" above translated: walk insertion pointers while existing classname is alphabetically smaller. / [RU] Перевод комментария «Insert sorted» выше: идти по указателям вставки, пока существующее имя класса меньше по алфавиту.
	for ( insert = &typelist; *insert; insert = &(*insert)->next ) {
		// [EN] Debug assert that this class name is not already present in the list (no duplicate registration). / [RU] Отладочный assert, что имя класса ещё не встречается в списке (нет повторной регистрации).
		assert( idStr::Cmp( classname, (*insert)->classname ) );
		// [EN] If new classname sorts before current node, insert here. / [RU] Если новое имя класса идёт раньше текущего узла, вставить сюда.
		if ( idStr::Cmp( classname, (*insert)->classname ) < 0 ) {
			// [EN] New node's next points to the displaced current node. / [RU] next нового узла указывает на смещённый текущий узел.
			next = *insert;
			// [EN] Previous link (or typelist head) now points to this descriptor. / [RU] Предыдущая ссылка (или голова typelist) теперь указывает на этот дескриптор.
			*insert = this;
			// [EN] Stop inserting after placing the node. / [RU] Остановить вставку после размещения узла.
			break;
		}
	}
	// [EN] Reached end of list without finding a larger name? / [RU] Дошли до конца списка, не найдя большего имени?
	if ( !*insert ) {
		// [EN] Append this descriptor at the tail of the sorted list. / [RU] Добавить этот дескриптор в хвост отсортированного списка.
		*insert = this;
		// [EN] Tail node has no next element. / [RU] У хвостового узла нет следующего элемента.
		next = NULL;
	}
}

/*
================
idTypeInfo::~idTypeInfo
================
*/
/*
================
[EN] idTypeInfo::~idTypeInfo: destructor for a static type descriptor; calls
     Shutdown() to free its owned eventMap if allocated (shared superclass maps
     are not freed because freeEventMap is false in that case). Normally runs
     at program/DLL teardown; affects only type-system memory cleanup.
[RU] idTypeInfo::~idTypeInfo: деструктор статического дескриптора типа; вызывает
     Shutdown() для освобождения собственной eventMap (общие таблицы
     надкласса не освобождаются, т.к. freeEventMap в этом случае false).
     Обычно выполняется при завершении программы/DLL; влияет только на очистку
     памяти системы типов.
================
*/
idTypeInfo::~idTypeInfo() {
	// [EN] Release descriptor resources (owned eventMap, reset type numbers). / [RU] Освободить ресурсы дескриптора (собственную eventMap, сбросить номера типов).
	Shutdown();
}

/*
================
idTypeInfo::Init

Initializes the event callback table for the class.  Creates a
table for fast lookups of event functions.  Should only be called once.
================
*/
/*
================
[EN] idTypeInfo::Init: initializes this type's event dispatch data (called once
     for every descriptor from idClass::Init, or earlier recursively to make
     sure superclass is ready). Original comment above says: initializes the
     event callback table for the class, creates a table for fast lookups of
     event functions, should only be called once. Sequence: if eventMap exists
     already return (initialized via subclass recursion); ensure superclass is
     initialized first; attach hierarchy node under superclass node or root;
     SetOwner(this); increment lastChild counter of every ancestor; if this
     class adds no event callbacks and has a superclass, share super->eventMap
     and return; otherwise allocate a zeroed eventMap sized
     idEventDef::NumEventCommands(), account its bytes in eventCallbackMemory,
     allocate temporary bool[] set flags, walk classes from this up through
     superclasses and for each NULL-terminated callback table register the
     first (most-derived) handler per event number into eventMap, then free
     the temporary set array. Affects all event handling for instances of this
     class and its subclasses.
[RU] idTypeInfo::Init: инициализирует данные диспетчеризации событий этого типа
     (вызывается один раз для каждого дескриптора из idClass::Init либо раньше
     рекурсивно, чтобы надкласс был готов). Оригинальный комментарий выше:
     инициализирует таблицу обработчиков событий класса, создаёт таблицу для
     быстрого поиска функций событий, должен вызываться только один раз.
     Порядок: если eventMap уже есть — выйти (инициализировано рекурсией из
     подкласса); сначала инициализировать надкласс; прикрепить узел иерархии к
     узлу надкласса или корню; SetOwner(this); увеличить счётчик lastChild у
     всех предков; если класс не добавляет обработчиков и есть надкласс —
     использовать общий super->eventMap и выйти; иначе выделить обнулённую
     eventMap размером idEventDef::NumEventCommands(), учесть её байты в
     eventCallbackMemory, выделить временный bool[] set, пройти классы от этого
     вверх по надклассам и для каждой таблицы, завершённой NULL,
     зарегистрировать первый (самый производный) обработчик каждого номера
     события в eventMap, затем освободить временный массив set. Влияет на
     обработку событий всех экземпляров этого класса и его подклассов.
================
*/
void idTypeInfo::Init( void ) {
	// [EN] Local pointer: iterates superclass chain (and this class) while merging callback tables. / [RU] Локальный указатель: перебирает цепочку надклассов (и этот класс) при слиянии таблиц обработчиков.
	idTypeInfo				*c;
	// [EN] Local pointer: current class's NULL-terminated event definition/function table. / [RU] Локальный указатель: таблица определений событий/функций текущего класса, завершённая NULL.
	idEventFunc<idClass>	*def;
	// [EN] Local variable: numeric event id for the current table entry. / [RU] Локальная переменная: числовой идентификатор события текущей записи таблицы.
	int						ev;
	// [EN] Local loop index i over callback entries (and error/setup use). / [RU] Локальный индекс цикла i по записям обработчиков (и служебное использование).
	int						i;
	// [EN] Local temporary flag array marking event ids already provided by a more-derived class. / [RU] Локальный временный массив флагов, отмечающий номера событий, уже заданные более производным классом.
	bool					*set;
	// [EN] Local variable: number of registered event commands (size of eventMap). / [RU] Локальная переменная: число зарегистрированных команд-событий (размер eventMap).
	int						num;

	// [EN] Was this descriptor already initialized (typically by a subclass calling super->Init recursively)? / [RU] Дескриптор уже инициализирован (обычно подклассом через рекурсивный вызов super->Init)?
	if ( eventMap ) {
		// we've already been initialized by a subclass
		// [EN] Existing comment above translated: already initialized by a subclass, no work needed. / [RU] Перевод комментария выше: уже инициализировано подклассом, работа не нужна.
		return;
	}

	// make sure our superclass is initialized first
	// [EN] Existing comment above translated: ensure the direct superclass is initialized first (recursively). / [RU] Перевод комментария выше: сначала убедиться, что прямой надкласс инициализирован (рекурсивно).
	if ( super && !super->eventMap ) {
		// [EN] Initialize superclass descriptor (will also resolve its own ancestors). / [RU] Инициализировать дескриптор надкласса (он также инициализирует своих предков).
		super->Init();
	}

	// add to our node hierarchy
	// [EN] Existing comment "add to our node hierarchy" above translated: attach this type's node under its superclass node or under the hierarchy root. / [RU] Перевод комментария «add to our node hierarchy» выше: прикрепить узел типа к узлу надкласса или к корню иерархии.
	if ( super ) {
		// [EN] Parent node is the superclass's hierarchy node (creates the class tree). / [RU] Родительский узел — узел надкласса в иерархии (строит дерево классов).
		node.ParentTo( super->node );
	// [EN] Root class (no superclass): parent node is the file-static classHierarchy sentinel. / [RU] Корневой класс (без надкласса): родитель — файловый служебный узел classHierarchy.
	} else {
		// [EN] Attach root type directly under the global hierarchy sentinel. / [RU] Прикрепить корневой тип прямо к глобальному служебному узлу иерархии.
		node.ParentTo( classHierarchy );
	}
	// [EN] Tell the node which descriptor it belongs to (needed by traversal to access type data). / [RU] Сообщить узлу, какому дескриптору он принадлежит (нужно обходу для доступа к данным типа).
	node.SetOwner( this );

	// keep track of the number of children below each class
	// [EN] Existing comment above translated: count how many descendant types are below each ancestor by incrementing lastChild along the super chain. / [RU] Перевод комментария выше: подсчитать число типов-потомков у каждого предка, увеличивая lastChild вдоль цепочки super.
	for( c = super; c != NULL; c = c->super ) {
		// [EN] Increment descendant counter of current ancestor (later converted to last type number in idClass::Init). / [RU] Увеличить счётчик потомков текущего предка (позже преобразуется в последний номер типа в idClass::Init).
		c->lastChild++;
	}

	// if we're not adding any new event callbacks, we can just use our superclass's table
	// [EN] Existing comment above translated: if this class has no own event callbacks (NULL or empty table) and has a superclass, reuse the superclass's eventMap without allocating. / [RU] Перевод комментария выше: если у класса нет собственных обработчиков (NULL или пустая таблица) и есть надкласс, использовать eventMap надкласса без выделения.
	if ( ( !eventCallbacks || !eventCallbacks->event ) && super ) {
		// [EN] Share the superclass's lookup table pointer; freeEventMap stays false so Shutdown will not free it. / [RU] Разделить указатель таблицы надкласса; freeEventMap остаётся false, чтобы Shutdown её не освободил.
		eventMap = super->eventMap;
		// [EN] Initialization complete for this class. / [RU] Инициализация этого класса завершена.
		return;
	}

	// set a flag so we know to delete the eventMap table
	// [EN] Existing comment above translated: mark eventMap as owned so Shutdown must delete[] it. / [RU] Перевод комментария выше: пометить eventMap как собственную, чтобы Shutdown освободил её через delete[].
	freeEventMap = true;

	// Allocate our new table.  It has to have as many entries as there
	// are events.  NOTE: could save some space by keeping track of the maximum
	// event that the class responds to and doing range checking.
	// [EN] Existing comment above translated: allocate one handler slot per registered event command; original notes memory could be saved by storing only the highest event responded to, but a full table is used for fast direct indexing. / [RU] Перевод комментария выше: выделить по слоту обработчика на каждое зарегистрированное событие; оригинал отмечает, что память можно было бы сэкономить, храня только максимальный обрабатываемый номер, но для быстрого прямого индекса используется полная таблица.
	num = idEventDef::NumEventCommands();
	// [EN] Allocate the raw eventMap array of eventCallback_t slots. / [RU] Выделить массив eventMap из слотов eventCallback_t.
	eventMap = new eventCallback_t[ num ];
	// [EN] Zero all slots (zero pointer means "event not handled"). / [RU] Обнулить все слоты (нулевой указатель означает «событие не обрабатывается»).
	memset( eventMap, 0, sizeof( eventCallback_t ) * num );
	// [EN] Account allocated lookup table bytes in the global debug statistic. / [RU] Учесть байты выделенной таблицы в глобальной отладочной статистике.
	eventCallbackMemory += sizeof( eventCallback_t ) * num;

	// allocate temporary memory for flags so that the subclass's event callbacks
	// override the superclass's event callback
	// [EN] Existing comment above translated: temporary flag array marks event numbers already set by a more-derived class so superclass callbacks do not override them. / [RU] Перевод комментария выше: временный массив флагов отмечает номера событий, уже заданные более производным классом, чтобы обработчики надкласса их не перезаписали.
	set = new bool[ num ];
	// [EN] Clear all temporary flags to false (no events registered yet). / [RU] Обнулить все временные флаги (события ещё не зарегистрированы).
	memset( set, 0, sizeof( bool ) * num );

	// go through the inheritence order and copies the event callback function into
	// a list indexed by the event number.  This allows fast lookups of
	// event functions.
	// [EN] Existing comment above translated: walk from this class up through superclasses, copying handlers into the event-number indexed map; most-derived class wins. / [RU] Перевод комментария выше: пройти от этого класса вверх по надклассам, копируя обработчики в таблицу по номеру события; побеждает самый производный класс.
	for( c = this; c != NULL; c = c->super ) {
		// [EN] Get current class's callback table pointer (may be NULL). / [RU] Получить указатель таблицы обработчиков текущего класса (может быть NULL).
		def = c->eventCallbacks;
		// [EN] Class without event entries: skip to its superclass. / [RU] Класс без записей событий: перейти к его надклассу.
		if ( !def ) {
			// [EN] Continue chain with superclass. / [RU] Продолжить цепочку с надклассом.
			continue;
		}

		// go through each entry until we hit the NULL terminator
		// [EN] Existing comment above translated: iterate entries until the NULL event terminator. / [RU] Перевод комментария выше: перебирать записи до терминатора event == NULL.
		for( i = 0; def[ i ].event != NULL; i++ )	{
			// [EN] Get numeric id of this event definition (index into eventMap). / [RU] Получить числовой id этого определения события (индекс в eventMap).
			ev = def[ i ].event->GetEventNum();

			// [EN] A derived class already registered a handler for this event number? / [RU] Более производный класс уже зарегистрировал обработчик этого номера события?
			if ( set[ ev ] ) {
				// [EN] Skip: keep the more-derived handler (do not override with base). / [RU] Пропустить: сохранить более производный обработчик (не перезаписывать базой).
				continue;
			}
			// [EN] Mark event number as provided (lower classes in chain will skip it). / [RU] Отметить номер события как заданный (нижние классы цепочки его пропустят).
			set[ ev ] = true;
			// [EN] Store the handler member-function pointer at this event number. / [RU] Сохранить указатель метода-обработчика по этому номеру события.
			eventMap[ ev ] = def[ i ].function;
		}
	}

	// [EN] Free the temporary flag array (eventMap is kept for runtime dispatch). / [RU] Освободить временный массив флагов (eventMap остаётся для диспетчеризации).
	delete[] set;
}

/*
================
idTypeInfo::Shutdown

Should only be called when DLL or EXE is being shutdown.
Although it cleans up any allocated memory, it doesn't bother to remove itself
from the class list since the program is shutting down.
================
*/
/*
================
[EN] idTypeInfo::Shutdown: releases runtime resources of this descriptor.
     Original comment above: should only be called when DLL or EXE is shutting
     down; although it cleans up allocated memory, it does not remove itself
     from the class list because the program is shutting down. If eventMap
     exists and is owned (freeEventMap true), deletes the table; then always
     clears eventMap pointer and resets typeNum/lastChild to 0. Shared
     superclass tables are only detached, never deleted here.
[RU] idTypeInfo::Shutdown: освобождает ресурсы дескриптора. Оригинальный
     комментарий выше: должен вызываться только при завершении DLL или EXE;
     хотя он освобождает выделенную память, он не удаляет себя из списка
     классов, т.к. программа завершается. Если eventMap есть и принадлежит
     классу (freeEventMap true), таблица удаляется; затем указатель eventMap
     всегда обнуляется, а typeNum/lastChild сбрасываются в 0. Общие таблицы
     надклассов только отвязываются, но здесь не удаляются.
================
*/
void idTypeInfo::Shutdown() {
	// free up the memory used for event lookups
	// [EN] Existing comment above translated: free the event lookup table if present. / [RU] Перевод комментария выше: освободить таблицу поиска событий, если она есть.
	if ( eventMap ) {
		// [EN] Only delete if this descriptor allocated its own table (not shared with superclass). / [RU] Удалять, только если дескриптор выделял собственную таблицу (не общую с надклассом).
		if ( freeEventMap ) {
			// [EN] Free owned callback array. / [RU] Освободить собственный массив обработчиков.
			delete[] eventMap;
		}
		// [EN] Clear pointer even when table was shared (base class still owns it). / [RU] Обнулить указатель даже для общей таблицы (ею всё ещё владеет базовый класс).
		eventMap = NULL;
	}
	// [EN] Reset assigned type number. / [RU] Сбросить назначенный номер типа.
	typeNum = 0;
	// [EN] Reset last descendant number. / [RU] Сбросить номер последнего потомка.
	lastChild = 0;
}


/***********************************************************************

  idClass

***********************************************************************/

// [EN] Existing section banner "idClass" above: root base class of the game object system. EV_Remove event definition: name "<immediateremove>" with no arguments, handler deletes the object immediately when the event runs. / [RU] Существующий баннер секции «idClass» выше: корневой базовый класс системы игровых объектов. Определение события EV_Remove: имя "<immediateremove>", без аргументов, обработчик немедленно удаляет объект при выполнении события.
const idEventDef EV_Remove( "<immediateremove>", NULL );
// [EN] EV_SafeRemove event definition: name "remove", no arguments; its handler schedules EV_Remove at delay 0 so deletion happens at a safe event-loop point. / [RU] Определение события EV_SafeRemove: имя "remove", без аргументов; обработчик планирует EV_Remove с задержкой 0, чтобы удаление произошло в безопасной точке цикла событий.
const idEventDef EV_SafeRemove( "remove", NULL );

// [EN] Register idClass in the reflection system as an abstract class (no superclass) with its own event table; abstract means CreateInstance() errors instead of constructing. / [RU] Зарегистрировать idClass в системе рефлексии как абстрактный класс (без надкласса) со своей таблицей событий; абстрактный означает, что CreateInstance() выдаёт ошибку вместо создания объекта.
ABSTRACT_DECLARATION( NULL, idClass )
	// [EN] Map event EV_Remove to idClass::Event_Remove (immediate delete this). / [RU] Связать событие EV_Remove с idClass::Event_Remove (немедленный delete this).
	EVENT( EV_Remove,				idClass::Event_Remove )
	// [EN] Map event EV_SafeRemove to idClass::Event_SafeRemove (deferred removal). / [RU] Связать событие EV_SafeRemove с idClass::Event_SafeRemove (отложенное удаление).
	EVENT( EV_SafeRemove,			idClass::Event_SafeRemove )
// [EN] Terminate idClass event callback table. / [RU] Завершить таблицу обработчиков событий idClass.
END_CLASS

// alphabetical order
// [EN] Existing comment "alphabetical order" above: static list of all registered type descriptors sorted alphabetically by classname (filled in idClass::Init; used for binary-search lookup in GetClass and listing in ListClasses_f). / [RU] Существующий комментарий «alphabetical order» выше: статический список всех дескрипторов типов, отсортированный по алфавиту classname (заполняется в idClass::Init; используется для бинарного поиска в GetClass и вывода в ListClasses_f).
idList<idTypeInfo *>	idClass::types;
// typenum order
// [EN] Existing comment "typenum order" above: static list indexed directly by assigned type number (typenums[typeNum] -> descriptor), built in idClass::Init for GetType(). / [RU] Существующий комментарий «typenum order» выше: статический список, индексируемый напрямую номером типа (typenums[typeNum] -> дескриптор), строится в idClass::Init для GetType().
idList<idTypeInfo *>	idClass::typenums;

// [EN] initialized: false until idClass::Init builds event maps/hierarchy numbers and lookup lists; enables fast lookup paths. / [RU] initialized: false до вызова idClass::Init, который строит eventMap/номера иерархии и списки поиска; включает быстрые пути поиска.
bool	idClass::initialized	= false;
// [EN] typeNumBits: number of bits needed to encode the highest assigned type number (used when sending class type ids over the network). / [RU] typeNumBits: число бит для кодирования максимального номера типа (используется при передаче id типов по сети).
int		idClass::typeNumBits	= 0;
// [EN] memused: total bytes allocated through idClass::operator new (including 4-byte size headers), shown by DisplayInfo_f. / [RU] memused: всего байт, выделенных через idClass::operator new (включая 4-байтовые заголовки размера), показывается в DisplayInfo_f.
int		idClass::memused		= 0;
// [EN] numobjects: number of live idClass-derived objects allocated via operator new; decremented in operator delete. / [RU] numobjects: число живых объектов-наследников idClass, выделенных через operator new; уменьшается в operator delete.
int		idClass::numobjects		= 0;

/*
================
idClass::CallSpawn
================
*/
/*
================
[EN] idClass::CallSpawn: runs the spawn chain for this object. Gets its runtime
     type descriptor via GetType() and calls CallSpawnFunc(type), which invokes
     superclass Spawn functions before the most-derived one. Used after an
     entity is created so level/entity spawn logic runs for all base layers;
     affects game objects' initialization (and therefore their behavior in the
     world), but this method itself only dispatches the class Spawn pointers.
[RU] idClass::CallSpawn: запускает цепочку Spawn для объекта. Получает дескриптор
     типа времени выполнения через GetType() и вызывает CallSpawnFunc(type),
     который сначала выполняет Spawn надклассов, затем самый производный.
     Используется после создания сущности, чтобы спавн-логика выполнилась для
     всех слоёв базовых классов; влияет на инициализацию игровых объектов (и их
     поведение в мире), но сам метод лишь диспетчеризует указатели Spawn.
================
*/
void idClass::CallSpawn( void ) {
	// [EN] Local pointer: runtime type descriptor of this object. / [RU] Локальный указатель: дескриптор типа времени выполнения этого объекта.
	idTypeInfo *type;

	// [EN] Look up this object's type descriptor (virtual GetType overridden by each class). / [RU] Получить дескриптор типа объекта (виртуальный GetType переопределён каждым классом).
	type = GetType();
	// [EN] Run the base-to-derived spawn function chain for that type. / [RU] Запустить цепочку функций Spawn от базы к производному типу.
	CallSpawnFunc( type );
}

/*
================
idClass::CallSpawnFunc
================
*/
/*
================
[EN] idClass::CallSpawnFunc: recursive helper that invokes Spawn functions from
     the base class down to cls. If cls has a superclass, recursively processes
     it first. If the superclass's Spawn function pointer equals cls->Spawn
     (subclass does not override Spawn), returns that pointer early so the same
     routine is not run twice in a row. Otherwise calls (this->*cls->Spawn)()
     and returns the executed function pointer. This guarantees each class's
     Spawn implementation runs once in inheritance order when an object is
     spawned; affects entity/object spawn behavior only.
[RU] idClass::CallSpawnFunc: рекурсивный помощник, вызывающий функции Spawn от
     базового класса к cls. Если у cls есть надкласс, сначала рекурсивно
     обрабатывает его. Если указатель Spawn надкласса совпадает с cls->Spawn
     (подкласс не переопределил Spawn), возвращает этот указатель досрочно,
     чтобы одна и та же функция не выполнилась дважды подряд. Иначе вызывает
     (this->*cls->Spawn)() и возвращает указатель выполненной функции. Это
     гарантирует однократный запуск Spawn каждого класса в порядке наследования
     при создании объекта; влияет только на поведение Spawn сущностей/объектов.
@param cls [EN] type descriptor whose Spawn chain to execute / [RU] дескриптор типа, чью цепочку Spawn выполнить
@return [EN] member function pointer that was executed / [RU] указатель выполненного метода
================
*/
classSpawnFunc_t idClass::CallSpawnFunc( idTypeInfo *cls ) {
	// [EN] Local variable: spawn member-function pointer executed for the current class. / [RU] Локальная переменная: указатель метода Spawn, выполненного для текущего класса.
	classSpawnFunc_t func;

	// [EN] Does this class have a superclass? / [RU] Есть ли у этого класса надкласс?
	if ( cls->super ) {
		// [EN] Recursively run superclass Spawn chain first; func receives the function pointer executed by the superclass. / [RU] Сначала рекурсивно выполнить цепочку Spawn надкласса; func получает указатель функции, выполненной надклассом.
		func = CallSpawnFunc( cls->super );
		// [EN] If the superclass executed the same Spawn function pointer as this class points to, this class did not add a new Spawn. / [RU] Если надкласс выполнил тот же указатель Spawn, что и этот класс, значит этот класс не добавил новый Spawn.
		if ( func == cls->Spawn ) {
			// don't call the same function twice in a row.
			// this can happen when subclasses don't have their own spawn function.
			// [EN] Existing comments above translated: avoid calling the same Spawn function twice in a row (happens when subclasses do not define their own Spawn). / [RU] Перевод комментариев выше: не вызывать одну и ту же функцию Spawn дважды подряд (бывает, когда подклассы не определяют собственный Spawn).
			return func;
		}
	}

	// [EN] Invoke this class's Spawn member function through the stored pointer-to-member. / [RU] Вызвать метод Spawn этого класса через сохранённый указатель на метод.
	( this->*cls->Spawn )();

	// [EN] Return the executed function pointer so derived callers can detect duplicate/inherited Spawn. / [RU] Вернуть указатель выполненной функции, чтобы производные вызывающие могли определить дубликат/унаследованный Spawn.
	return cls->Spawn;
}

/*
================
idClass::FindUninitializedMemory
================
*/
/*
================
[EN] idClass::FindUninitializedMemory: debug helper compiled only when
     ID_DEBUG_UNINITIALIZED_MEMORY is defined (otherwise empty no-op called
     after construction by CLASS_DECLARATION). In debug mode reads the 4-byte
     allocation size stored just before the object by operator new, checks it
     is 4-byte aligned, converts to 32-bit word count, scans for the MSVC
     uninitialized pattern 0xcdcdcdcd and for each hit uses
     GetTypeVariableName(GetClassname(), offset) to print a warning naming the
     class, member variable and byte offset. Helps developers find fields not
     initialized in constructors; no gameplay behavior in normal builds.
[RU] idClass::FindUninitializedMemory: отладочный помощник, компилируемый только
     при определённом ID_DEBUG_UNINITIALIZED_MEMORY (иначе пустой no-op,
     вызываемый после конструктора из CLASS_DECLARATION). В отладочном режиме
     читает 4-байтовый размер выделения перед объектом, записанный operator new,
     проверяет выравнивание по 4 байтам, переводит в число 32-битных слов, ищет
     паттерн неинициализированной памяти MSVC 0xcdcdcdcd и для каждого
     попадания через GetTypeVariableName(GetClassname(), offset) печатает
     предупреждение с классом, переменной и смещением. Помогает разработчикам
     находить неинициализированные в конструкторах поля; на геймплей в обычных
     сборках не влияет.
================
*/
void idClass::FindUninitializedMemory( void ) {
// [EN] Preprocessor guard: debug memory-check code below is compiled only in builds defining ID_DEBUG_UNINITIALIZED_MEMORY. / [RU] Препроцессорная защита: отладочный код ниже компилируется только в сборках с ID_DEBUG_UNINITIALIZED_MEMORY.
#ifdef ID_DEBUG_UNINITIALIZED_MEMORY
	// [EN] Local pointer: points to the 4-byte allocation header located immediately before the object memory (this - sizeof(int)). / [RU] Локальный указатель: указывает на 4-байтовый заголовок размера прямо перед памятью объекта (this - sizeof(int)).
	unsigned long *ptr = ( ( unsigned long * )this ) - 1;
	// [EN] Local variable: allocation size in bytes read from the header word (includes header itself). / [RU] Локальная переменная: размер выделения в байтах из заголовка (включает сам заголовок).
	int size = *ptr;
	// [EN] Assert allocation size is a multiple of 4 bytes (32-bit words). / [RU] Проверить, что размер выделения кратен 4 байтам (32-битным словам).
	assert( ( size & 3 ) == 0 );
	// [EN] Convert byte size to number of 32-bit words for the scan. / [RU] Перевести размер в байтах в число 32-битных слов для сканирования.
	size >>= 2;
	// [EN] Loop over every 32-bit word of the allocation. / [RU] Пройти по каждому 32-битному слову выделенного блока.
	for ( int i = 0; i < size; i++ ) {
		// [EN] Did this word keep the MSVC debug uninitialized-memory fill pattern 0xcdcdcdcd? / [RU] Сохранилось ли в этом слове отладочное заполнение неинициализированной памяти MSVC 0xcdcdcdcd?
		if ( ptr[i] == 0xcdcdcdcd ) {
			// [EN] Local pointer: name of the class member variable at byte offset i<<2 from type debug info. / [RU] Локальный указатель: имя поля класса со смещением i<<2 из отладочной информации типа.
			const char *varName = GetTypeVariableName( GetClassname(), i << 2 );
			// [EN] Print a warning naming the class, uninitialized member variable and byte offset. / [RU] Вывести предупреждение с именем класса, неинициализированной переменной и смещением в байтах.
			gameLocal.Warning( "type '%s' has uninitialized variable %s (offset %d)", GetClassname(), varName, i << 2 );
		}
	}
// [EN] End of the debug-only uninitialized-memory scan; normal builds skip all code above. / [RU] Конец отладочного сканирования неинициализированной памяти; обычные сборки пропускают весь код выше.
#endif
}

/*
================
idClass::Spawn
================
*/
/*
================
[EN] idClass::Spawn: empty default spawn implementation for the root class.
     Concrete entity/object classes declare their own Spawn method which
     CLASS_DECLARATION stores in idTypeInfo::Spawn; CallSpawnFunc executes
     those per-class methods. This base version does nothing and affects
     nothing.
[RU] idClass::Spawn: пустая реализация Spawn по умолчанию для корневого класса.
     Конкретные классы сущностей/объектов объявляют свой метод Spawn, который
     CLASS_DECLARATION сохраняет в idTypeInfo::Spawn; CallSpawnFunc выполняет
     эти методы по классам. Эта базовая версия ничего не делает и ни на что не
     влияет.
================
*/
void idClass::Spawn( void ) {
}

/*
================
idClass::~idClass

Destructor for object.  Cancels any events that depend on this object.
================
*/
/*
================
[EN] idClass::~idClass: virtual destructor of the base game object. Original
     comment above says it cancels any events that depend on this object; it
     calls idEvent::CancelEvents(this), which removes all pending queued
     events targeting this object so they cannot later fire on freed memory.
     This is critical for safe object destruction (and therefore for removing
     entities during gameplay); it also runs automatically for subclasses.
[RU] idClass::~idClass: виртуальный деструктор базового игрового объекта.
     Оригинальный комментарий выше: отменяет все события, зависящие от этого
     объекта; вызывает idEvent::CancelEvents(this), удаляя все отложенные
     события в очереди, нацеленные на объект, чтобы они не сработали позже по
     освобождённой памяти. Критично для безопасного удаления объектов (и
     удаления сущностей во время игры); также автоматически выполняется для
     подклассов.
================
*/
idClass::~idClass() {
	// [EN] Remove all pending events whose target is this object. / [RU] Удалить все отложенные события, целью которых является этот объект.
	idEvent::CancelEvents( this );
}

/*
================
idClass::DisplayInfo_f
================
*/
/*
================
[EN] idClass::DisplayInfo_f: developer console command printing total class
     memory statistics: memused bytes allocated in numobjects live objects
     (counters maintained by idClass::operator new/delete). Affects only
     console output, not gameplay.
[RU] idClass::DisplayInfo_f: отладочная консольная команда, печатающая общую
     статистику памяти классов: memused байт в numobjects живых объектах
     (счётчики из idClass::operator new/delete). Влияет только на вывод в
     консоль, не на геймплей.
@param args [EN] Console arguments (unused) / [RU] Аргументы консоли (не используются)
================
*/
void idClass::DisplayInfo_f( const idCmdArgs &args ) {
	// [EN] Print allocated bytes and live object count to the console. / [RU] Вывести выделенные байты и число живых объектов в консоль.
	gameLocal.Printf( "Class memory status: %i bytes allocated in %i objects\n", memused, numobjects );
}

/*
================
idClass::ListClasses_f
================
*/
/*
================
[EN] idClass::ListClasses_f: developer console command that prints a table of
     all registered classes: Classname, Superclass, Type (typeNum) and
     Subclasses (lastChild - typeNum = number of descendant types), then total
     class count. Uses the alphabetical idClass::types list built in Init().
     Developer diagnostics only; no gameplay effect.
[RU] idClass::ListClasses_f: отладочная консольная команда, печатающая таблицу
     всех зарегистрированных классов: Classname, Superclass, Type (typeNum) и
     Subclasses (lastChild - typeNum = число типов-потомков), затем общее число
     классов. Использует алфавитный список idClass::types из Init(). Только
     диагностика для разработчика; на геймплей не влияет.
@param args [EN] Console arguments (unused) / [RU] Аргументы консоли (не используются)
================
*/
void idClass::ListClasses_f( const idCmdArgs &args ) {
	// [EN] Local loop index i over the types list. / [RU] Локальный индекс цикла i по списку types.
	int			i;
	// [EN] Local pointer to the current type descriptor during the listing loop. / [RU] Локальный указатель на текущий дескриптор типа при выводе.
	idTypeInfo *type;

	// [EN] Print table header columns (class name, base class, type number, subclass count). / [RU] Вывести заголовок таблицы (имя класса, базовый класс, номер типа, число подклассов).
	gameLocal.Printf( "%-24s %-24s %-6s %-6s\n", "Classname", "Superclass", "Type", "Subclasses" );
	// [EN] Print separator line of dashes under the table header. / [RU] Вывести разделительную линию из дефисов под заголовком таблицы.
	gameLocal.Printf( "----------------------------------------------------------------------\n" );

	// [EN] Loop over all registered classes in alphabetical order. / [RU] Пройти по всем зарегистрированным классам в алфавитном порядке.
	for( i = 0; i < types.Num(); i++ ) {
		// [EN] Get current type descriptor pointer from the alphabetical list. / [RU] Получить указатель текущего дескриптора типа из алфавитного списка.
		type = types[ i ];
		// [EN] Print class data: name, superclass name, assigned typeNum, and number of subclasses (lastChild - typeNum). / [RU] Вывести данные класса: имя, имя надкласса, назначенный typeNum и число подклассов (lastChild - typeNum).
		gameLocal.Printf( "%-24s %-24s %6d %6d\n", type->classname, type->superclass, type->typeNum, type->lastChild - type->typeNum );
	}

	// [EN] Print total count of registered classes (no trailing newline in original format). / [RU] Вывести общее число зарегистрированных классов (в оригинальном формате без завершающего перевода строки).
	gameLocal.Printf( "...%d classes", types.Num() );
}

/*
================
idClass::CreateInstance
================
*/
/*
================
[EN] idClass::CreateInstance: static factory that creates a bare object by class
     name. Looks up the class descriptor with GetClass(name); if unknown returns
     NULL. Otherwise calls the descriptor's CreateInstance factory pointer,
     which for concrete classes allocates via new, runs FindUninitializedMemory
     in debug and returns the object (NULL on idAllocError), and for abstract
     classes triggers gameLocal.Error. Used by spawning/instancing code; affects
     which real game objects can appear, but does not itself run Spawn.
[RU] idClass::CreateInstance: статическая фабрика, создающая «голый» объект по
     имени класса. Ищет дескриптор через GetClass(name); если класс неизвестен,
     возвращает NULL. Иначе вызывает указатель фабрики CreateInstance
     дескриптора: для конкретных классов она выделяет память через new, в
     отладке запускает FindUninitializedMemory и возвращает объект (NULL при
     idAllocError), а для абстрактных классов вызывает gameLocal.Error.
     Используется кодом спавна/создания сущностей; влияет на то, какие реальные
     игровые объекты могут появиться, но сам метод Spawn не выполняет.
@param name [EN] Class name string / [RU] Строка имени класса
@return [EN] Newly allocated object or NULL if class is unknown / [RU] Новый объект или NULL, если класс неизвестен
================
*/
idClass *idClass::CreateInstance( const char *name ) {
	// [EN] Local pointer: found type descriptor (const). / [RU] Локальный указатель: найденный дескриптор типа (const).
	const idTypeInfo	*type;
	// [EN] Local pointer: allocated object returned to the caller. / [RU] Локальный указатель: созданный объект, возвращаемый вызывающему.
	idClass				*obj;

	// [EN] Look up type descriptor by class name. / [RU] Найти дескриптор типа по имени класса.
	type = idClass::GetClass( name );
	// [EN] Unknown class name? / [RU] Неизвестное имя класса?
	if ( !type ) {
		// [EN] No such class: return NULL to caller. / [RU] Класса нет: вернуть NULL вызывающему.
		return NULL;
	}

	// [EN] Call the type's factory (abstract classes error; allocation failure returns NULL). / [RU] Вызвать фабрику типа (абстрактные классы выдают ошибку; сбой выделения возвращает NULL).
	obj = type->CreateInstance();
	// [EN] Return the constructed object pointer (may be NULL). / [RU] Вернуть указатель созданного объекта (может быть NULL).
	return obj;
}

/*
================
idClass::Init

Should be called after all idTypeInfos are initialized, so must be called
manually upon game code initialization.  Tells all the idTypeInfos to initialize
their event callback table for the associated class.  This should only be called
once during the execution of the program or DLL.
================
*/
/*
================
[EN] idClass::Init: initializes the class hierarchy after all static idTypeInfo
     descriptors have been constructed (must be called manually once at game
     initialization). Original comment above: tells all idTypeInfos to
     initialize their event callback table, should only be called once during
     program/DLL execution. Prints banner; if already initialized prints
     "...already initialized" and returns. Otherwise: calls Init() on every
     descriptor in typelist (builds eventMap and hierarchy nodes); walks
     classHierarchy tree to assign contiguous typeNum values and converts
     lastChild counts into last descendant type numbers; computes typeNumBits
     from the number of types; fills alphabetical types[] and typeNum-ordered
     typenums[] lookup lists; marks initialized=true; prints class count and
     bytes spent on event maps. Affects all runtime type checks, instancing and
     event dispatch in the game.
[RU] idClass::Init: инициализирует иерархию классов после создания всех
     статических дескрипторов idTypeInfo (должен вызываться вручную один раз
     при инициализации игры). Оригинальный комментарий выше: приказывает всем
     idTypeInfo инициализировать таблицу обработчиков событий, должен
     вызываться только один раз за время работы программы/DLL. Печатает
     баннер; если уже инициализировано — "...already initialized" и выход.
     Иначе: вызывает Init() у каждого дескриптора из typelist (строит eventMap
     и узлы иерархии); обходит дерево classHierarchy, назначая непрерывные
     typeNum и преобразуя счётчики lastChild в последние номера типов потомков;
     вычисляет typeNumBits по числу типов; заполняет алфавитный список types[]
     и упорядоченный по typeNum список typenums[]; ставит initialized=true;
     печатает число классов и байты таблиц событий. Влияет на все проверки
     типов, создание объектов и диспетчеризацию событий в игре.
================
*/
void idClass::Init( void ) {
	// [EN] Local pointer: iterates typelist and the hierarchy during initialization. / [RU] Локальный указатель: перебирает typelist и иерархию при инициализации.
	idTypeInfo	*c;
	// [EN] Local variable: type numbering counter / number of classes. / [RU] Локальная переменная: счётчик нумерации типов / число классов.
	int			num;

	// [EN] Print initialization banner to console. / [RU] Вывести баннер инициализации в консоль.
	gameLocal.Printf( "Initializing class hierarchy\n" );

	// [EN] Already initialized previously? / [RU] Уже инициализировано ранее?
	if ( initialized ) {
		// [EN] Print that initialization is skipped. / [RU] Сообщить, что инициализация пропущена.
		gameLocal.Printf( "...already initialized\n" );
		// [EN] Leave without rebuilding tables. / [RU] Выйти без перестроения таблиц.
		return;
	}

	// init the event callback tables for all the classes
	// [EN] Existing comment above translated: initialize event callback tables and hierarchy nodes for every registered class. / [RU] Перевод комментария выше: инициализировать таблицы обработчиков событий и узлы иерархии для каждого зарегистрированного класса.
	for( c = typelist; c != NULL; c = c->next ) {
		// [EN] Initialize this class's event map and hierarchy node (idTypeInfo::Init). / [RU] Инициализировать карту событий и узел иерархии этого класса (idTypeInfo::Init).
		c->Init();
	}

	// number the types according to the class hierarchy so we can quickly determine if a class
	// is a subclass of another
	// [EN] Existing comments above translated: number types according to class hierarchy so type/subclass checks are contiguous range comparisons. Reset counter to 0. / [RU] Перевод комментариев выше: пронумеровать типы по иерархии классов, чтобы проверка «тип/подкласс» была сравнением непрерывного диапазона. Сбросить счётчик в 0.
	num = 0;
	// [EN] Walk hierarchy tree in preorder, assigning increasing numbers; num increments per node. / [RU] Обойти дерево иерархии в прямом порядке, назначая возрастающие номера; num увеличивается на каждом узле.
	for( c = classHierarchy.GetNext(); c != NULL; c = c->node.GetNext(), num++ ) {
		// [EN] Assign this type its preorder number (used by IsType and network type ids). / [RU] Назначить типу его номер в обходе (используется IsType и сетевыми id типов).
        c->typeNum = num;
		// [EN] Convert accumulated child count into last descendant type number: preorder start (num) + count of descendants gives the end of the contiguous subtree range. / [RU] Преобразовать накопленное число потомков в последний номер типа-потомка: начало обхода (num) + число потомков даёт конец непрерывного диапазона поддерева.
		c->lastChild += num;
	}

	// number of bits needed to send types over network
	// [EN] Existing comment above translated: compute how many bits are needed to represent the type count (type ids for network serialization). / [RU] Перевод комментария выше: вычислить, сколько бит нужно для представления числа типов (id типов для сети).
	typeNumBits = idMath::BitsForInteger( num );

	// create a list of the types so we can do quick lookups
	// one list in alphabetical order, one in typenum order
	// [EN] Existing comments above translated: prepare two lookup lists (alphabetical types[] and typeNum-ordered typenums[]) sized to num classes; granularity 1 minimizes unused capacity. / [RU] Перевод комментариев выше: подготовить два списка поиска (алфавитный types[] и упорядоченный по typeNum typenums[]) размером num классов; granularity 1 минимизирует лишнюю ёмкость.
	types.SetGranularity( 1 );
	// [EN] Allocate num entries in alphabetical types list. / [RU] Выделить num записей в алфавитном списке types.
	types.SetNum( num );
	// [EN] Set granularity 1 for typenums list. / [RU] Задать granularity 1 для списка typenums.
	typenums.SetGranularity( 1 );
	// [EN] Allocate num entries in typeNum-ordered typenums list. / [RU] Выделить num записей в списке typenums по порядку typeNum.
	typenums.SetNum( num );
	// [EN] Reset counter for alphabetical list index. / [RU] Сбросить счётчик для индекса алфавитного списка.
	num = 0;
	// [EN] Walk alphabetically sorted typelist, filling both lookup arrays. / [RU] Пройти алфавитно отсортированный typelist, заполняя оба массива поиска.
	for( c = typelist; c != NULL; c = c->next, num++ ) {
		// [EN] types[i] = descriptor in alphabetical order (for binary search by name). / [RU] types[i] = дескриптор в алфавитном порядке (для бинарного поиска по имени).
		types[ num ] = c;
		// [EN] typenums[typeNum] = descriptor (direct O(1) lookup by type number). / [RU] typenums[typeNum] = дескриптор (прямой O(1) поиск по номеру типа).
		typenums[ c->typeNum ] = c;
	}

	// [EN] Mark class system initialized so fast lookup paths are used. / [RU] Пометить систему классов инициализированной, чтобы использовались быстрые пути поиска.
	initialized = true;

	// [EN] Print final class count and event callback table memory usage. / [RU] Вывести итоговое число классов и объём памяти таблиц обработчиков событий.
	gameLocal.Printf( "...%i classes, %i bytes for event callbacks\n", types.Num(), eventCallbackMemory );
}

/*
================
idClass::Shutdown
================
*/
/*
================
[EN] idClass::Shutdown: tears down class-system runtime resources. Calls
     Shutdown() on every descriptor in typelist (frees owned eventMap arrays),
     clears the types and typenums lookup lists, and marks initialized=false.
     The static descriptors themselves and typelist/classHierarchy structure are
     not removed (matching the original design for DLL/EXE shutdown). Affects
     only class-system cleanup at shutdown; not called during gameplay saves.
[RU] idClass::Shutdown: освобождает ресурсы системы классов. Вызывает Shutdown()
     у каждого дескриптора из typelist (освобождает собственные массивы
     eventMap), очищает списки types и typenums и ставит initialized=false.
     Сами статические дескрипторы и структура typelist/classHierarchy не
     удаляются (по оригинальному замыслу для завершения DLL/EXE). Влияет только
     на очистку системы классов при завершении; не вызывается при сохранении.
================
*/
void idClass::Shutdown( void ) {
	// [EN] Local pointer: iterates all registered type descriptors. / [RU] Локальный указатель: перебирает все зарегистрированные дескрипторы типов.
	idTypeInfo	*c;

	// [EN] Shut down each descriptor (free owned event tables, reset numbers). / [RU] Выключить каждый дескриптор (освободить собственные таблицы событий, сбросить номера).
	for( c = typelist; c != NULL; c = c->next ) {
		// [EN] Shut down this class's descriptor (free owned event table, reset type numbers). / [RU] Выключить дескриптор этого класса (освободить собственную таблицу событий, сбросить номера типов).
		c->Shutdown();
	}
	// [EN] Clear alphabetical descriptor lookup list. / [RU] Очистить алфавитный список дескрипторов.
	types.Clear();
	// [EN] Clear typeNum-ordered descriptor lookup list. / [RU] Очистить список дескрипторов по порядку typeNum.
	typenums.Clear();

	// [EN] Mark class system uninitialized; future GetClass/GetType use slow linked-list scan. / [RU] Пометить систему классов неинициализированной; будущие GetClass/GetType используют медленный проход по списку.
	initialized = false;
}

/*
================
idClass::new
================
*/
// [EN] Preprocessor guard ID_DEBUG_MEMORY: temporarily undefine the `new` debug macro (ID_DEBUG_NEW) so the real operator new definitions below can be compiled. / [RU] Защита ID_DEBUG_MEMORY: временно снять макрос отладки `new` (ID_DEBUG_NEW), чтобы ниже могли компилироваться настоящие определения operator new.
#ifdef ID_DEBUG_MEMORY
// [EN] Remove macro redirection of `new` while declaring idClass allocation operators. / [RU] Убрать макрос-перенаправление `new` на время объявления операторов выделения idClass.
#undef new
// [EN] End of temporary `new` macro undef block. / [RU] Конец временного блока снятия макроса `new`.
#endif

/*
================
[EN] idClass::operator new: custom allocation for all idClass-derived game
     objects (only active when ID_REDIRECT_NEWDELETE redirects new/delete to
     these operators). Reserves an extra sizeof(int) header before the returned
     memory: adds header size to s, allocates via Mem_Alloc, stores total size
     in the header, updates global memused/numobjects statistics, and under
     ID_DEBUG_UNINITIALIZED_MEMORY fills the user area (starting at ptr[1],
     word count size>>3 in original) with 0xcdcdcdcd so FindUninitializedMemory
     can later detect fields the constructor left untouched. Returns p+1 (past
     the header). Affects memory accounting/debug detection only, not gameplay
     logic; objects still construct normally.
[RU] idClass::operator new: собственное выделение памяти для всех игровых
     объектов-наследников idClass (активно только если ID_REDIRECT_NEWDELETE
     перенаправляет new/delete на эти операторы). Резервирует дополнительный
     заголовок sizeof(int) перед возвращаемой памятью: увеличивает s на размер
     заголовка, выделяет через Mem_Alloc, пишет полный размер в заголовок,
     обновляет глобальные счётчики memused/numobjects, а при
     ID_DEBUG_UNINITIALIZED_MEMORY заполняет область объекта (начиная с ptr[1],
     число слов size>>3 в оригинале) значением 0xcdcdcdcd, чтобы
     FindUninitializedMemory потом нашёл незаполненные конструктором поля.
     Возвращает p+1 (за заголовком). Влияет только на учёт памяти/отладку, не
     на игровую логику; конструкторы объектов работают как обычно.
@param s [EN] requested object size in bytes / [RU] запрошенный размер объекта в байтах
@return [EN] pointer to object storage (after 4-byte size header) / [RU] указатель на память объекта (после 4-байтового заголовка размера)
================
*/
void * idClass::operator new( size_t s ) {
	// [EN] Local pointer: points at the start of the raw allocation including the size header. / [RU] Локальный указатель: начало сырого выделения вместе с заголовком размера.
	int *p;

	// [EN] Add room for the 4-byte size header stored before the object. / [RU] Добавить место под 4-байтовый заголовок размера перед объектом.
	s += sizeof( int );
	// [EN] Allocate raw memory from the engine heap (Mem_Alloc). / [RU] Выделить сырую память из кучи движка (Mem_Alloc).
	p = (int *)Mem_Alloc( s );
	// [EN] Store total allocation size in the header word (used by operator delete for memused accounting). / [RU] Сохранить полный размер выделения в заголовке (используется operator delete для учёта memused).
	*p = s;
	// [EN] Add allocated bytes (including header) to the global class memory statistic. / [RU] Прибавить выделенные байты (с заголовком) к глобальной статистике памяти классов.
	memused += s;
	// [EN] Increment live object count. / [RU] Увеличить счётчик живых объектов.
	numobjects++;

// [EN] Preprocessor guard ID_DEBUG_UNINITIALIZED_MEMORY: enable debug fill pattern below only in special memory-checking builds. / [RU] Защита ID_DEBUG_UNINITIALIZED_MEMORY: включить отладочное заполнение ниже только в специальных сборках проверки памяти.
#ifdef ID_DEBUG_UNINITIALIZED_MEMORY
	// [EN] Local pointer: raw allocation viewed as 4-byte words for debug fill. / [RU] Локальный указатель: сырое выделение как 4-байтовые слова для отладочного заполнения.
	unsigned long *ptr = (unsigned long *)p;
	// [EN] Local variable: allocation size in bytes. / [RU] Локальная переменная: размер выделения в байтах.
	int size = s;
	// [EN] Assert total size is 4-byte aligned. / [RU] Проверить, что полный размер кратен 4 байтам.
	assert( ( size & 3 ) == 0 );
	// [EN] Convert byte size to word count (original uses shift by 3 for this debug fill). / [RU] Перевести размер в байтах в число слов (в оригинале для этого отладочного заполнения используется сдвиг на 3).
	size >>= 3;
	// [EN] Fill all words after the header (start at index 1) with the uninitialized marker. / [RU] Заполнить все слова после заголовка (начиная с индекса 1) маркером неинициализированной памяти.
	for ( int i = 1; i < size; i++ ) {
		// [EN] Write MSVC-style uninitialized memory pattern to this word. / [RU] Записать в это слово паттерн неинициализированной памяти в стиле MSVC.
		ptr[i] = 0xcdcdcdcd;
	}
// [EN] End of debug fill guard. / [RU] Конец защиты отладочного заполнения.
#endif

	// [EN] Return pointer past the header to the actual object memory. / [RU] Вернуть указатель за заголовком на память объекта.
	return p + 1;
}

/*
================
[EN] idClass::operator new(size_t, int, int, char*, int): placement-new
     overload required because ID_DEBUG_NEW expands to
     new(0, 0, __FILE__, __LINE__) when memory debugging macros are active.
     The extra type/file/line placement arguments are ignored in this class
     operator; allocation behaves exactly like the single-argument version:
     add 4-byte size header, Mem_Alloc, remember size, update
     memused/numobjects, optionally fill user memory with 0xcdcdcdcd in
     uninitialized-memory debug builds, return pointer after header. Affects
     only allocation/debug accounting, not gameplay logic.
[RU] idClass::operator new(size_t, int, int, char*, int): перегрузка
     placement-new, нужная потому что ID_DEBUG_NEW разворачивается в
     new(0, 0, __FILE__, __LINE__) при активных макросах отладки памяти.
     Дополнительные аргументы размещения (тип/файл/строка) в этом операторе
     класса игнорируются; выделение полностью совпадает с версией с одним
     аргументом: добавить 4-байтовый заголовок, Mem_Alloc, запомнить размер,
     обновить memused/numobjects, при отладке неинициализированной памяти
     заполнить память объекта 0xcdcdcdcd, вернуть указатель за заголовком.
     Влияет только на выделение/учёт памяти, не на игровую логику.
@param s [EN] requested object size in bytes / [RU] запрошенный размер объекта в байтах
@return [EN] pointer to object storage (after 4-byte size header) / [RU] указатель на память объекта (после 4-байтового заголовка размера)
================
*/
void * idClass::operator new( size_t s, int, int, char *, int ) {
	// [EN] Local pointer: raw allocation including size header. / [RU] Локальный указатель: сырое выделение вместе с заголовком размера.
	int *p;

	// [EN] Reserve 4-byte size header before object. / [RU] Зарезервировать 4-байтовый заголовок размера перед объектом.
	s += sizeof( int );
	// [EN] Allocate raw memory through Mem_Alloc. / [RU] Выделить сырую память через Mem_Alloc.
	p = (int *)Mem_Alloc( s );
	// [EN] Store total allocation size in header word. / [RU] Сохранить полный размер выделения в заголовке.
	*p = s;
	// [EN] Update allocated bytes statistic. / [RU] Обновить статистику выделенных байт.
	memused += s;
	// [EN] Increment live object counter. / [RU] Увеличить счётчик живых объектов.
	numobjects++;

// [EN] Preprocessor guard for debug fill pattern. / [RU] Защита для отладочного заполнения памяти.
#ifdef ID_DEBUG_UNINITIALIZED_MEMORY
	// [EN] Local pointer: raw allocation as unsigned long words. / [RU] Локальный указатель: сырое выделение как слова unsigned long.
	unsigned long *ptr = (unsigned long *)p;
	// [EN] Local variable: allocation size in bytes. / [RU] Локальная переменная: размер выделения в байтах.
	int size = s;
	// [EN] Assert 4-byte alignment of allocation size. / [RU] Проверить кратность размера 4 байтам.
	assert( ( size & 3 ) == 0 );
	// [EN] Convert size to word count (shift by 3 in original debug fill). / [RU] Перевести размер в число слов (сдвиг на 3 в оригинальном отладочном заполнении).
	size >>= 3;
	// [EN] Fill words after header. / [RU] Заполнить слова после заголовка.
	for ( int i = 1; i < size; i++ ) {
		// [EN] Write 0xcdcdcdcd uninitialized-memory marker into word i. / [RU] Записать маркер неинициализированной памяти 0xcdcdcdcd в слово i.
		ptr[i] = 0xcdcdcdcd;
	}
// [EN] End debug fill guard. / [RU] Конец защиты отладочного заполнения.
#endif

	// [EN] Return pointer to object memory after the header. / [RU] Вернуть указатель на память объекта после заголовка.
	return p + 1;
}

// [EN] Preprocessor guard ID_DEBUG_MEMORY: restore the `new` macro redirection after operator definitions. / [RU] Защита ID_DEBUG_MEMORY: восстановить макрос-перенаправление `new` после определений операторов.
#ifdef ID_DEBUG_MEMORY
// [EN] Re-enable ID_DEBUG_NEW macro for normal code below. / [RU] Снова включить макрос ID_DEBUG_NEW для обычного кода ниже.
#define new ID_DEBUG_NEW
// [EN] End of `new` macro restore guard. / [RU] Конец защиты восстановления макроса `new`.
#endif

/*
================
idClass::delete
================
*/
/*
================
[EN] idClass::operator delete: matching deallocation for the custom operator
     new above. Original banner above is "idClass::delete". If ptr is non-NULL,
     recovers the header word immediately before the object (p = ptr - 1 int),
     subtracts the stored total allocation size from memused, decrements
     numobjects and frees the raw block with Mem_Free(p). Affects memory
     accounting and frees game objects; called by delete on idClass-derived
     objects when new/delete redirection is enabled.
[RU] idClass::operator delete: парное освобождение для operator new выше.
     Оригинальный баннер выше — «idClass::delete». Если ptr не NULL, находит
     слово заголовка непосредственно перед объектом (p = ptr - 1 int), вычитает
     сохранённый полный размер из memused, уменьшает numobjects и освобождает
     сырой блок через Mem_Free(p). Влияет на учёт памяти и освобождение игровых
     объектов; вызывается при delete объектов-наследников idClass, когда
     включено перенаправление new/delete.
@param ptr [EN] pointer previously returned by idClass::operator new (may be NULL) / [RU] указатель из idClass::operator new (может быть NULL)
================
*/
void idClass::operator delete( void *ptr ) {
	// [EN] Local pointer: address of the 4-byte size header before ptr. / [RU] Локальный указатель: адрес 4-байтового заголовка размера перед ptr.
	int *p;

	// [EN] Deleting NULL is a no-op. / [RU] Удаление NULL ничего не делает.
	if ( ptr ) {
		// [EN] Move back one int from the object pointer to reach the stored size header. / [RU] Сместиться на один int назад от указателя объекта к заголовку размера.
		p = ( ( int * )ptr ) - 1;
		// [EN] Subtract this allocation's bytes from the live memory statistic. / [RU] Вычесть байты этого выделения из статистики живой памяти.
		memused -= *p;
		// [EN] Decrement live object count. / [RU] Уменьшить счётчик живых объектов.
		numobjects--;
		// [EN] Free the raw block starting at header pointer p via engine heap. / [RU] Освободить сырой блок с адреса заголовка p через кучу движка.
        Mem_Free( p );
	}
}

/*
================
[EN] idClass::operator delete(void*, int, int, char*, int): placement-delete
     overload matching the placement operator new; extra debug placement
     arguments are ignored. Behaves exactly like the single-argument delete:
     recovers the 4-byte header, updates memused and numobjects, and frees the
     raw block with Mem_Free. Only compiled/used with debug new/delete
     redirection; affects memory accounting/cleanup only.
[RU] idClass::operator delete(void*, int, int, char*, int): перегрузка
     placement-delete, парная к placement operator new; дополнительные
     отладочные аргументы размещения игнорируются. Работает как delete с одним
     аргументом: находит 4-байтовый заголовок, обновляет memused и numobjects,
     освобождает сырой блок через Mem_Free. Используется только с отладочным
     перенаправлением new/delete; влияет только на учёт памяти/очистку.
@param ptr [EN] pointer previously returned by the placement operator new (may be NULL) / [RU] указатель из placement operator new (может быть NULL)
================
*/
void idClass::operator delete( void *ptr, int, int, char *, int ) {
	// [EN] Local pointer: header address before ptr. / [RU] Локальный указатель: адрес заголовка перед ptr.
	int *p;

	// [EN] NULL pointer delete is ignored. / [RU] Удаление NULL игнорируется.
	if ( ptr ) {
		// [EN] Recover header pointer one int before object. / [RU] Найти заголовок на один int раньше объекта.
		p = ( ( int * )ptr ) - 1;
		// [EN] Subtract stored allocation size from memused. / [RU] Вычесть сохранённый размер выделения из memused.
		memused -= *p;
		// [EN] Decrement live object count. / [RU] Уменьшить счётчик живых объектов.
		numobjects--;
		// [EN] Free raw allocation via Mem_Free. / [RU] Освободить сырое выделение через Mem_Free.
        Mem_Free( p );
	}
}

/*
================
idClass::GetClass

Returns the idTypeInfo for the name of the class passed in.  This is a static function
so it must be called as idClass::GetClass( classname )
================
*/
/*
================
[EN] idClass::GetClass: finds the idTypeInfo descriptor for a class name.
     Original comment above says it returns the idTypeInfo for the passed class
     name and is a static function called as idClass::GetClass(classname).
     Before idClass::Init (initialized == false), does a slow linear scan of
     the alphabetical linked list typelist comparing names with idStr::Cmp.
     After Init, does a binary search on idClass::types (also alphabetical):
     compares descriptor classname with requested name; on match returns it,
     if descriptor name > requested moves max left, otherwise moves min right.
     Returns NULL when no class matches. Used by type lookups, instancing,
     spawning and console commands; a wrong/missing name simply yields NULL.
[RU] idClass::GetClass: находит дескриптор idTypeInfo по имени класса.
     Оригинальный комментарий выше: возвращает idTypeInfo для переданного имени
     класса и является статической функцией, вызываемой как
     idClass::GetClass(classname). До idClass::Init (initialized == false)
     выполняется медленный линейный проход по алфавитному связному списку
     typelist со сравнением имён через idStr::Cmp. После Init — бинарный поиск
     по idClass::types (тоже алфавитному): сравнивает classname дескриптора с
     искомым именем; при совпадении возвращает его, если имя дескриптора
     больше искомого — сдвигает max влево, иначе min вправо. Если класса нет,
     возвращает NULL. Используется для поиска типов, создания экземпляров,
     спавна и консольных команд; неверное/отсутствующее имя просто даёт NULL.
@param name [EN] class name to look up (case-sensitive) / [RU] искомое имя класса (с учётом регистра)
@return [EN] matching type descriptor or NULL / [RU] найденный дескриптор типа или NULL
================
*/
idTypeInfo *idClass::GetClass( const char *name ) {
	// [EN] Local pointer: current descriptor during linear or binary search. / [RU] Локальный указатель: текущий дескриптор при линейном или бинарном поиске.
	idTypeInfo	*c;
	// [EN] Local variable: result of idStr::Cmp comparison (negative/zero/positive order). / [RU] Локальная переменная: результат idStr::Cmp (отрицательный/ноль/положительный порядок).
	int			order;
	// [EN] Local variable: middle index of the binary search range. / [RU] Локальная переменная: средний индекс диапазона бинарного поиска.
	int			mid;
	// [EN] Local variable: lowest index of the active search range. / [RU] Локальная переменная: нижний индекс активного диапазона поиска.
	int			min;
	// [EN] Local variable: highest index of the active search range. / [RU] Локальная переменная: верхний индекс активного диапазона поиска.
	int			max;

	// [EN] Class system not initialized yet? / [RU] Система классов ещё не инициализирована?
	if ( !initialized ) {
		// idClass::Init hasn't been called yet, so do a slow lookup
		// [EN] Existing comment above translated: idClass::Init has not run, so fall back to slow linear search through typelist. / [RU] Перевод комментария выше: idClass::Init ещё не выполнялся, поэтому медленный линейный поиск по typelist.
		for( c = typelist; c != NULL; c = c->next ) {
			// [EN] Compare current descriptor class name with requested name; 0 means equal. / [RU] Сравнить имя класса дескриптора с искомым именем; 0 означает равенство.
			if ( !idStr::Cmp( c->classname, name ) ) {
				// [EN] Found matching descriptor: return it immediately. / [RU] Найден подходящий дескриптор: сразу вернуть его.
				return c;
			}
		}
	// [EN] Class system initialized: use fast binary search on alphabetical table. / [RU] Система классов инициализирована: использовать быстрый бинарный поиск по алфавитной таблице.
	} else {
		// do a binary search through the list of types
		// [EN] Existing comment above translated: binary search through idClass::types; initialize range to full array. / [RU] Перевод комментария выше: бинарный поиск по idClass::types; начальный диапазон — весь массив.
		min = 0;
		// [EN] Highest valid index in types list. / [RU] Верхний допустимый индекс в списке types.
		max = types.Num() - 1;
		// [EN] Continue while search range is non-empty. / [RU] Продолжать, пока диапазон поиска не пуст.
		while( min <= max ) {
			// [EN] Compute middle index of current range. / [RU] Вычислить средний индекс текущего диапазона.
			mid = ( min + max ) / 2;
			// [EN] Get descriptor at middle index. / [RU] Получить дескриптор по среднему индексу.
			c = types[ mid ];
			// [EN] Compare middle class name with requested name. / [RU] Сравнить имя класса в середине с искомым именем.
			order = idStr::Cmp( c->classname, name );
			// [EN] Exact match (order == 0): return descriptor. / [RU] Точное совпадение (order == 0): вернуть дескриптор.
			if ( !order ) {
				// [EN] Return matched descriptor. / [RU] Вернуть найденный дескриптор.
				return c;
			// [EN] If middle descriptor name sorts after requested name, search left half. / [RU] Если имя в середине больше искомого, искать в левой половине.
			} else if ( order > 0 ) {
				// [EN] Shrink range upper bound below middle. / [RU] Уменьшить верхнюю границу диапазона ниже середины.
				max = mid - 1;
			// [EN] Middle name sorts before requested name: search right half. / [RU] Имя в середине меньше искомого: искать в правой половине.
			} else {
				// [EN] Raise range lower bound above middle. / [RU] Поднять нижнюю границу диапазона выше середины.
				min = mid + 1;
			}
		}
	}

	// [EN] No descriptor found with this class name; return NULL. / [RU] Дескриптор с таким именем класса не найден; вернуть NULL.
	return NULL;
}

/*
================
idClass::GetType
================
*/
/*
================
[EN] idClass::GetType(int typeNum): returns the type descriptor registered with
     a given numeric type id. Before initialization (or if not initialized),
     scans typelist for a descriptor whose typeNum matches (all are 0 before
     Init). After initialization, validates 0 <= typeNum < types.Num() and
     returns typenums[typeNum] (direct O(1) lookup), otherwise NULL. Used by
     network type ids, save/restore or diagnostics that work with numeric type
     numbers rather than names; affects type identification only.
[RU] idClass::GetType(int typeNum): возвращает дескриптор типа,
     зарегистрированный под данным числовым id типа. До инициализации (или
     если система не инициализирована) перебирает typelist в поисках
     дескриптора с совпадающим typeNum (до Init все равны 0). После
     инициализации проверяет 0 <= typeNum < types.Num() и возвращает
     typenums[typeNum] (прямой O(1) доступ), иначе NULL. Используется сетевыми
     id типов, сохранением/восстановлением или диагностикой, где работают с
     номерами типов, а не именами; влияет только на идентификацию типов.
@param typeNum [EN] numeric type id to look up / [RU] числовой id типа для поиска
@return [EN] type descriptor or NULL / [RU] дескриптор типа или NULL
================
*/
idTypeInfo *idClass::GetType( const int typeNum ) {
	// [EN] Local pointer: candidate descriptor during the scan. / [RU] Локальный указатель: проверяемый дескриптор при переборе.
	idTypeInfo *c;

	// [EN] Before class system initialization use the slow linked-list scan. / [RU] До инициализации системы классов использовать медленный перебор связного списка.
	if ( !initialized ) {
		// [EN] Walk typelist looking for matching typeNum. / [RU] Пройти typelist в поисках совпадающего typeNum.
		for( c = typelist; c != NULL; c = c->next ) {
			// [EN] Does this descriptor have the requested type number? / [RU] У этого дескриптора искомый номер типа?
			if ( c->typeNum == typeNum ) {
				// [EN] Found: return descriptor. / [RU] Найдено: вернуть дескриптор.
				return c;
			}
		}
	// [EN] Initialized: validate typeNum range before direct index into typenums. / [RU] Инициализировано: проверить диапазон typeNum перед прямым доступом к typenums.
	} else if ( ( typeNum >= 0 ) && ( typeNum < types.Num() ) ) {
		// [EN] Return descriptor stored at index typeNum. / [RU] Вернуть дескриптор, хранящийся по индексу typeNum.
		return typenums[ typeNum ];
	}

	// [EN] Invalid number or not found: return NULL. / [RU] Неверный номер или не найден: вернуть NULL.
	return NULL;
}

/*
================
idClass::GetClassname

Returns the text classname of the object.
================
*/
/*
================
[EN] idClass::GetClassname: returns the runtime class name of this object.
     Original comment above says it returns the text classname of the object.
     Gets the object's type descriptor via GetType() and returns its
     classname string (owned by static descriptor). Assumes GetType() is never
     NULL for constructed idClass subclasses. Used in logging, debug tools and
     class-name comparisons; does not alter gameplay by itself.
[RU] idClass::GetClassname: возвращает имя класса времени выполнения этого
     объекта. Оригинальный комментарий выше: возвращает текстовое имя класса
     объекта. Получает дескриптор типа через GetType() и возвращает строку
     classname (принадлежит статическому дескриптору). Предполагает, что
     GetType() не NULL для созданных подклассов idClass. Используется в
     логах, отладочных инструментах и сравнениях имён классов; сам по себе
     геймплей не меняет.
@return [EN] textual class name / [RU] текстовое имя класса
================
*/
const char *idClass::GetClassname( void ) const {
	// [EN] Local pointer: runtime type descriptor of this object. / [RU] Локальный указатель: дескриптор типа времени выполнения этого объекта.
	idTypeInfo *type;

	// [EN] Fetch runtime type descriptor of this object. / [RU] Получить дескриптор типа времени выполнения объекта.
	type = GetType();
	// [EN] Return the class name string stored in descriptor. / [RU] Вернуть строку имени класса из дескриптора.
	return type->classname;
}

/*
================
idClass::GetSuperclass

Returns the text classname of the superclass.
================
*/
/*
================
[EN] idClass::GetSuperclass: returns the textual name of this object's direct
     base class. Original comment above: returns the text classname of the
     superclass. Gets the runtime type descriptor via GetType() and returns the
     static superclass name string stored there. Used in diagnostics and
     class-hierarchy display; no gameplay effect by itself.
[RU] idClass::GetSuperclass: возвращает текст имени непосредственного базового
     класса объекта. Оригинальный комментарий выше: возвращает имя класса
     надкласса. Получает дескриптор типа через GetType() и возвращает
     статическую строку имени superclass из него. Используется в диагностике и
     отображении иерархии классов; сам по себе на геймплей не влияет.
@return [EN] textual superclass name / [RU] текстовое имя надкласса
================
*/
const char *idClass::GetSuperclass( void ) const {
	// [EN] Local pointer: runtime type descriptor of this object. / [RU] Локальный указатель: дескриптор типа времени выполнения.
	idTypeInfo *cls;

	// [EN] Get the type descriptor of this object. / [RU] Получить дескриптор типа объекта.
	cls = GetType();
	// [EN] Return stored superclass name string. / [RU] Вернуть сохранённую строку имени надкласса.
	return cls->superclass;
}

/*
================
idClass::CancelEvents
================
*/
/*
================
[EN] idClass::CancelEvents: removes queued events targeting this object that
     match the given event definition. Delegates to static
     idEvent::CancelEvents(this, ev); per Event.cpp, when ev is NULL it cancels
     all pending events for this object, otherwise only events of that type.
     Used when objects reset/disable subsystems so stale callbacks do not fire
     later; affects gameplay behavior indirectly (prevents delayed events) but
     this method only forwards the request.
[RU] idClass::CancelEvents: удаляет из очереди события, нацеленные на этот
     объект и совпадающие с заданным определением события. Делегирует в
     статический idEvent::CancelEvents(this, ev); по Event.cpp при ev == NULL
     отменяются все отложенные события объекта, иначе только события этого типа.
     Используется при сбросе/отключении подсистем, чтобы устаревшие вызовы не
     сработали позже; косвенно влияет на геймплей (предотвращает отложенные
     события), но сам метод лишь передаёт запрос.
@param ev [EN] event definition to cancel, or NULL for all events of this object / [RU] определение отменяемого события или NULL для всех событий объекта
================
*/
void idClass::CancelEvents( const idEventDef *ev ) {
	// [EN] Ask the event queue to cancel matching pending events for this object. / [RU] Попросить очередь событий отменить подходящие отложенные события этого объекта.
	idEvent::CancelEvents( this, ev );
}

/*
================
idClass::PostEventArgs
================
*/
/*
================
[EN] idClass::PostEventArgs: common implementation for all PostEventMS/PostEventSec
     overloads. Queues an event of definition ev for this object with delay
     `time` milliseconds and `numargs` arguments passed as varargs (each
     argument is an idEventArg* pointer). Asserts ev exists; if the global
     event system is not initialized returns false. Looks up this object's type
     descriptor c; if c->eventMap has no handler for ev->GetEventNum() (neither
     this class nor any superclass responds), returns false. On network clients
     outside GAMESTATE_STARTUP, non-idThread objects return true without
     allocating/scheduling the event (original comment: service events on
     client to avoid bad code filling the event pool; usually not processed
     unless map is (re)loading, threads allowed). Otherwise starts va_list,
     allocates an idEvent with idEvent::Alloc(ev, numargs, args) (validates
     argument count/types; may fatal-error on bad format), ends va_list,
     schedules it on this object/type with delay time and returns true.
     Affects all delayed game actions (timers, sounds, removals, AI, etc.);
     false means event type is not handled or events unavailable.
[RU] idClass::PostEventArgs: общая реализация всех перегрузок PostEventMS/
     PostEventSec. Ставит в очередь событие ev для этого объекта с задержкой
     `time` миллисекунд и `numargs` аргументами через varargs (каждый аргумент —
     указатель idEventArg*). Проверяет наличие ev; если глобальная система
     событий не инициализирована — false. Берёт дескриптор типа c; если в
     c->eventMap нет обработчика ev->GetEventNum() (ни этот класс, ни
     надклассы не реагируют) — false. На сетевых клиентах вне
     GAMESTATE_STARTUP объекты, кроме idThread, получают true без выделения и
     постановки события (оригинальный комментарий: обслуживать события на
     клиенте, чтобы плохой код не забил пул событий; обычно они не
     обрабатываются, кроме загрузки карты; потоки разрешены). Иначе
     открывается va_list, через idEvent::Alloc(ev, numargs, args) выделяется
     idEvent (проверяет число/типы аргументов; может фатально ошибиться при
     неверном формате), va_list закрывается, событие планируется объекту/типу с
     задержкой time и возвращается true. Влияет на все отложенные действия игры
     (таймеры, звуки, удаления, AI и т.д.); false означает, что тип события не
     обрабатывается или события недоступны.
@param ev [EN] event definition to post / [RU] определение события для постановки
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@param numargs [EN] number of idEventArg* arguments following / [RU] число следующих аргументов idEventArg*
@return [EN] true if the event was accepted/scheduled (or dropped intentionally on client), false otherwise / [RU] true, если событие принято/запланировано (или намеренно отброшено на клиенте), иначе false
================
*/
bool idClass::PostEventArgs( const idEventDef *ev, int time, int numargs, ... ) {
	// [EN] Local pointer: type descriptor used to find the event handler map and schedule class. / [RU] Локальный указатель: дескриптор типа для поиска карты обработчиков и класса планирования.
	idTypeInfo	*c;
	// [EN] Local pointer: allocated event record from the event pool. / [RU] Локальный указатель: выделенная запись события из пула событий.
	idEvent		*event;
	// [EN] Local va_list: captures variadic idEventArg* arguments for idEvent::Alloc. / [RU] Локальный va_list: захватывает variadic-аргументы idEventArg* для idEvent::Alloc.
	va_list		args;

	// [EN] Debug assert that event definition pointer is not NULL. / [RU] Отладочный assert, что указатель определения события не NULL.
	assert( ev );

	// [EN] If the global event system is not initialized, cannot post events. / [RU] Если глобальная система событий не инициализирована, события ставить нельзя.
	if ( !idEvent::initialized ) {
		// [EN] Report failure to caller. / [RU] Сообщить вызывающему о неудаче.
		return false;
	}

	// [EN] Get this object's runtime type descriptor (contains eventMap). / [RU] Получить дескриптор типа объекта (содержит eventMap).
	c = GetType();
	// [EN] Does this class (or an ancestor merged into eventMap) have a handler for this event number? / [RU] Есть ли у класса (или предка, слитого в eventMap) обработчик этого номера события?
	if ( !c->eventMap[ ev->GetEventNum() ] ) {
		// we don't respond to this event, so ignore it
		// [EN] Existing comment above translated: we do not respond to this event, so ignore it and return false. / [RU] Перевод комментария выше: объект не обрабатывает это событие, игнорировать и вернуть false.
		return false;
	}

	// we service events on the client to avoid any bad code filling up the event pool
	// we don't want them processed usually, unless when the map is (re)loading.
	// we allow threads to run fine, though.
	// [EN] Existing comments above translated: on a network client outside map startup, non-thread objects intentionally drop scheduled events (return true without queueing) so buggy client code cannot fill the event pool; threads still run, and startup/loading still allows events. / [RU] Перевод комментариев выше: на сетевом клиенте вне старта карты объекты, кроме потоков, намеренно отбрасывают события (возвращают true без постановки), чтобы ошибочный клиентский код не забил пул событий; потоки работают, а на старте/загрузке события разрешены.
	if ( gameLocal.isClient && ( gameLocal.GameState() != GAMESTATE_STARTUP ) && !IsType( idThread::Type ) ) {
		// [EN] Pretend success without allocating/scheduling on client; affected delayed actions simply do not happen locally. / [RU] Сделать вид, что успешно, без выделения/планирования на клиенте; отложенные действия просто не происходят локально.
		return true;
	}

	// [EN] Start reading variadic arguments after numargs. / [RU] Начать чтение variadic-аргументов после numargs.
	va_start( args, numargs );
	// [EN] Allocate and validate a new event from the pool with these arguments (may fatal on malformed args or exhausted pool). / [RU] Выделить и проверить новое событие из пула с этими аргументами (может фатально завершиться при неверных аргументах или исчерпанном пуле).
	event = idEvent::Alloc( ev, numargs, args );
	// [EN] Finish variadic argument traversal. / [RU] Завершить обход variadic-аргументов.
	va_end( args );

	// [EN] Schedule the event for this object and its type descriptor with relative delay time. / [RU] Запланировать событие для этого объекта и его дескриптора типа с относительной задержкой time.
	event->Schedule( this, c, time );

	// [EN] Event accepted and scheduled. / [RU] Событие принято и запланировано.
	return true;
}

/*
================
idClass::PostEventMS
================
*/
/*
================
[EN] idClass::PostEventMS(ev, time): queues an event with no arguments after
     time milliseconds. Forwards to PostEventArgs(ev, time, 0). Returns false
     if the event system is unavailable or this object has no handler for ev.
[RU] idClass::PostEventMS(ev, time): ставит событие без аргументов через
     time миллисекунд. Передаёт в PostEventArgs(ev, time, 0). Возвращает false,
     если система событий недоступна или у объекта нет обработчика ev.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventMS( const idEventDef *ev, int time ) {
	// [EN] Delegate with zero event arguments. / [RU] Передать в общую реализацию с нулём аргументов.
	return PostEventArgs( ev, time, 0 );
}

/*
================
idClass::PostEventMS
================
*/
/*
================
[EN] idClass::PostEventMS(ev, time, arg1): queues an event with one typed
     event argument after time milliseconds; passes &arg1 to PostEventArgs.
[RU] idClass::PostEventMS(ev, time, arg1): ставит событие с одним типизированным
     аргументом через time миллисекунд; передаёт &arg1 в PostEventArgs.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventMS( const idEventDef *ev, int time, idEventArg arg1 ) {
	// [EN] Delegate with one argument pointer. / [RU] Передать с указателем на один аргумент.
	return PostEventArgs( ev, time, 1, &arg1 );
}

/*
================
idClass::PostEventMS
================
*/
/*
================
[EN] idClass::PostEventMS(ev, time, arg1, arg2): queues an event with two typed
     event arguments after time milliseconds.
[RU] idClass::PostEventMS(ev, time, arg1, arg2): ставит событие с двумя
     типизированными аргументами через time миллисекунд.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2 ) {
	// [EN] Delegate with two argument pointers. / [RU] Передать с указателями на два аргумента.
	return PostEventArgs( ev, time, 2, &arg1, &arg2 );
}

/*
================
idClass::PostEventMS
================
*/
/*
================
[EN] idClass::PostEventMS(ev, time, arg1..arg3): queues an event with three
     typed event arguments after time milliseconds.
[RU] idClass::PostEventMS(ev, time, arg1..arg3): ставит событие с тремя
     типизированными аргументами через time миллисекунд.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3 ) {
	// [EN] Delegate with three argument pointers. / [RU] Передать с указателями на три аргумента.
	return PostEventArgs( ev, time, 3, &arg1, &arg2, &arg3 );
}

/*
================
idClass::PostEventMS
================
*/
/*
================
[EN] idClass::PostEventMS(ev, time, arg1..arg4): queues an event with four
     typed event arguments after time milliseconds.
[RU] idClass::PostEventMS(ev, time, arg1..arg4): ставит событие с четырьмя
     типизированными аргументами через time миллисекунд.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4 ) {
	// [EN] Delegate with four argument pointers. / [RU] Передать с указателями на четыре аргумента.
	return PostEventArgs( ev, time, 4, &arg1, &arg2, &arg3, &arg4 );
}

/*
================
idClass::PostEventMS
================
*/
/*
================
[EN] idClass::PostEventMS(ev, time, arg1..arg5): queues an event with five
     typed event arguments after time milliseconds.
[RU] idClass::PostEventMS(ev, time, arg1..arg5): ставит событие с пятью
     типизированными аргументами через time миллисекунд.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5 ) {
	// [EN] Delegate with five argument pointers. / [RU] Передать с указателями на пять аргументов.
	return PostEventArgs( ev, time, 5, &arg1, &arg2, &arg3, &arg4, &arg5 );
}

/*
================
idClass::PostEventMS
================
*/
/*
================
[EN] idClass::PostEventMS(ev, time, arg1..arg6): queues an event with six
     typed event arguments after time milliseconds.
[RU] idClass::PostEventMS(ev, time, arg1..arg6): ставит событие с шестью
     типизированными аргументами через time миллисекунд.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@param arg6 [EN] sixth event argument / [RU] шестой аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6 ) {
	// [EN] Delegate with six argument pointers. / [RU] Передать с указателями на шесть аргументов.
	return PostEventArgs( ev, time, 6, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6 );
}

/*
================
idClass::PostEventMS
================
*/
/*
================
[EN] idClass::PostEventMS(ev, time, arg1..arg7): queues an event with seven
     typed event arguments after time milliseconds.
[RU] idClass::PostEventMS(ev, time, arg1..arg7): ставит событие с семью
     типизированными аргументами через time миллисекунд.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@param arg6 [EN] sixth event argument / [RU] шестой аргумент события
@param arg7 [EN] seventh event argument / [RU] седьмой аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7 ) {
	// [EN] Delegate with seven argument pointers. / [RU] Передать с указателями на семь аргументов.
	return PostEventArgs( ev, time, 7, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6, &arg7 );
}

/*
================
idClass::PostEventMS
================
*/
/*
================
[EN] idClass::PostEventMS(ev, time, arg1..arg8): queues an event with the
     maximum D_EVENT_MAXARGS = 8 typed event arguments after time milliseconds.
[RU] idClass::PostEventMS(ev, time, arg1..arg8): ставит событие с максимальным
     числом D_EVENT_MAXARGS = 8 типизированных аргументов через time мс.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in milliseconds / [RU] задержка в миллисекундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@param arg6 [EN] sixth event argument / [RU] шестой аргумент события
@param arg7 [EN] seventh event argument / [RU] седьмой аргумент события
@param arg8 [EN] eighth event argument / [RU] восьмой аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventMS( const idEventDef *ev, int time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7, idEventArg arg8 ) {
	// [EN] Delegate with eight argument pointers (event system maximum). / [RU] Передать с указателями на восемь аргументов (максимум системы событий).
	return PostEventArgs( ev, time, 8, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6, &arg7, &arg8 );
}

/*
================
idClass::PostEventSec
================
*/
/*
================
[EN] idClass::PostEventSec(ev, time): queues an event with no arguments after
     `time` seconds (float); converts seconds to milliseconds with SEC2MS and
     forwards to PostEventArgs(ev, SEC2MS(time), 0). Returns false when not
     handled/unavailable.
[RU] idClass::PostEventSec(ev, time): ставит событие без аргументов через
     `time` секунд (float); переводит секунды в миллисекунды через SEC2MS и
     передаёт в PostEventArgs(ev, SEC2MS(time), 0). Возвращает false, если
     событие не обрабатывается/недоступно.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in seconds / [RU] задержка в секундах
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventSec( const idEventDef *ev, float time ) {
	// [EN] Convert delay seconds to milliseconds and delegate with zero arguments. / [RU] Перевести задержку из секунд в миллисекунды и вызвать с нулём аргументов.
	return PostEventArgs( ev, SEC2MS( time ), 0 );
}

/*
================
idClass::PostEventSec
================
*/
/*
================
[EN] idClass::PostEventSec(ev, time, arg1): queues an event with one typed
     argument after time seconds (SEC2MS conversion), passing &arg1.
[RU] idClass::PostEventSec(ev, time, arg1): ставит событие с одним
     типизированным аргументом через time секунд (перевод SEC2MS), передавая
     &arg1.
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in seconds / [RU] задержка в секундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventSec( const idEventDef *ev, float time, idEventArg arg1 ) {
	// [EN] Convert seconds to ms and delegate with one argument pointer. / [RU] Перевести секунды в мс и вызвать с одним указателем аргумента.
	return PostEventArgs( ev, SEC2MS( time ), 1, &arg1 );
}

/*
================
idClass::PostEventSec
================
*/
/*
================
[EN] idClass::PostEventSec(ev, time, arg1, arg2): queues an event with two
     typed arguments after time seconds (SEC2MS conversion).
[RU] idClass::PostEventSec(ev, time, arg1, arg2): ставит событие с двумя
     типизированными аргументами через time секунд (перевод SEC2MS).
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in seconds / [RU] задержка в секундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2 ) {
	// [EN] Convert seconds to ms and delegate with two argument pointers. / [RU] Перевести секунды в мс и вызвать с двумя указателями аргументов.
	return PostEventArgs( ev, SEC2MS( time ), 2, &arg1, &arg2 );
}

/*
================
idClass::PostEventSec
================
*/
/*
================
[EN] idClass::PostEventSec(ev, time, arg1..arg3): queues an event with three
     typed arguments after time seconds (SEC2MS conversion).
[RU] idClass::PostEventSec(ev, time, arg1..arg3): ставит событие с тремя
     типизированными аргументами через time секунд (перевод SEC2MS).
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in seconds / [RU] задержка в секундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3 ) {
	// [EN] Convert seconds to ms and delegate with three argument pointers. / [RU] Перевести секунды в мс и вызвать с тремя указателями аргументов.
	return PostEventArgs( ev, SEC2MS( time ), 3, &arg1, &arg2, &arg3 );
}

/*
================
idClass::PostEventSec
================
*/
/*
================
[EN] idClass::PostEventSec(ev, time, arg1..arg4): queues an event with four
     typed arguments after time seconds (SEC2MS conversion).
[RU] idClass::PostEventSec(ev, time, arg1..arg4): ставит событие с четырьмя
     типизированными аргументами через time секунд (перевод SEC2MS).
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in seconds / [RU] задержка в секундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4 ) {
	// [EN] Convert seconds to ms and delegate with four argument pointers. / [RU] Перевести секунды в мс и вызвать с четырьмя указателями аргументов.
	return PostEventArgs( ev, SEC2MS( time ), 4, &arg1, &arg2, &arg3, &arg4 );
}

/*
================
idClass::PostEventSec
================
*/
/*
================
[EN] idClass::PostEventSec(ev, time, arg1..arg5): queues an event with five
     typed arguments after time seconds (SEC2MS conversion).
[RU] idClass::PostEventSec(ev, time, arg1..arg5): ставит событие с пятью
     типизированными аргументами через time секунд (перевод SEC2MS).
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in seconds / [RU] задержка в секундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5 ) {
	// [EN] Convert seconds to ms and delegate with five argument pointers. / [RU] Перевести секунды в мс и вызвать с пятью указателями аргументов.
	return PostEventArgs( ev, SEC2MS( time ), 5, &arg1, &arg2, &arg3, &arg4, &arg5 );
}

/*
================
idClass::PostEventSec
================
*/
/*
================
[EN] idClass::PostEventSec(ev, time, arg1..arg6): queues an event with six
     typed arguments after time seconds (SEC2MS conversion).
[RU] idClass::PostEventSec(ev, time, arg1..arg6): ставит событие с шестью
     типизированными аргументами через time секунд (перевод SEC2MS).
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in seconds / [RU] задержка в секундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@param arg6 [EN] sixth event argument / [RU] шестой аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6 ) {
	// [EN] Convert seconds to ms and delegate with six argument pointers. / [RU] Перевести секунды в мс и вызвать с шестью указателями аргументов.
	return PostEventArgs( ev, SEC2MS( time ), 6, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6 );
}

/*
================
idClass::PostEventSec
================
*/
/*
================
[EN] idClass::PostEventSec(ev, time, arg1..arg7): queues an event with seven
     typed arguments after time seconds (SEC2MS conversion).
[RU] idClass::PostEventSec(ev, time, arg1..arg7): ставит событие с семью
     типизированными аргументами через time секунд (перевод SEC2MS).
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in seconds / [RU] задержка в секундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@param arg6 [EN] sixth event argument / [RU] шестой аргумент события
@param arg7 [EN] seventh event argument / [RU] седьмой аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7 ) {
	// [EN] Convert seconds to ms and delegate with seven argument pointers. / [RU] Перевести секунды в мс и вызвать с семью указателями аргументов.
	return PostEventArgs( ev, SEC2MS( time ), 7, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6, &arg7 );
}

/*
================
idClass::PostEventSec
================
*/
/*
================
[EN] idClass::PostEventSec(ev, time, arg1..arg8): queues an event with the
     maximum eight typed arguments after time seconds (SEC2MS conversion).
[RU] idClass::PostEventSec(ev, time, arg1..arg8): ставит событие с максимальным
     числом из восьми типизированных аргументов через time секунд (SEC2MS).
@param ev [EN] event definition / [RU] определение события
@param time [EN] delay in seconds / [RU] задержка в секундах
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@param arg6 [EN] sixth event argument / [RU] шестой аргумент события
@param arg7 [EN] seventh event argument / [RU] седьмой аргумент события
@param arg8 [EN] eighth event argument / [RU] восьмой аргумент события
@return [EN] true if queued/accepted / [RU] true, если поставлено/принято
================
*/
bool idClass::PostEventSec( const idEventDef *ev, float time, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7, idEventArg arg8 ) {
	// [EN] Convert seconds to ms and delegate with eight argument pointers. / [RU] Перевести секунды в мс и вызвать с восемью указателями аргументов.
	return PostEventArgs( ev, SEC2MS( time ), 8, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6, &arg7, &arg8 );
}

/*
================
idClass::ProcessEventArgs
================
*/
/*
================
[EN] idClass::ProcessEventArgs: common immediate-dispatch implementation for all
     ProcessEvent overloads. Asserts ev and that event system is initialized;
     gets this object's type descriptor c and event number num; if
     c->eventMap[num] is empty (no handler in class or ancestors) returns false.
     Starts va_list over the variadic arguments (passed as idEventArg* pointers),
     copies them into fixed int data[D_EVENT_MAXARGS] via idEvent::CopyArgs
     (validates count/types, may fatal-error), ends va_list, calls
     ProcessEventArgPtr(ev, data) to invoke the handler immediately with this
     object and returns true. Unlike PostEvent* nothing is queued; affects
     immediate game actions/triggers invoked through the event system.
[RU] idClass::ProcessEventArgs: общая реализация немедленной диспетчеризации для
     всех перегрузок ProcessEvent. Проверяет ev и инициализацию системы
     событий; получает дескриптор типа c и номер события num; если
     c->eventMap[num] пуст (нет обработчика в классе или предках) — false.
     Открывает va_list по variadic-аргументам (передаются как указатели
     idEventArg*), копирует их в фиксированный int data[D_EVENT_MAXARGS] через
     idEvent::CopyArgs (проверяет число/типы, может фатально ошибиться),
     закрывает va_list, вызывает ProcessEventArgPtr(ev, data) для немедленного
     вызова обработчика у этого объекта и возвращает true. В отличие от
     PostEvent* ничего не ставится в очередь; влияет на немедленные игровые
     действия/триггеры, вызываемые через систему событий.
@param ev [EN] event definition to execute / [RU] определение выполняемого события
@param numargs [EN] number of idEventArg* arguments following / [RU] число следующих аргументов idEventArg*
@return [EN] true if handled, false if no handler / [RU] true, если обработано; false, если обработчика нет
================
*/
bool idClass::ProcessEventArgs( const idEventDef *ev, int numargs, ... ) {
	// [EN] Local pointer: runtime type descriptor containing the eventMap. / [RU] Локальный указатель: дескриптор типа с таблицей eventMap.
	idTypeInfo	*c;
	// [EN] Local variable: numeric event id used as index into eventMap. / [RU] Локальная переменная: числовой id события для индексации eventMap.
	int			num;
	// [EN] Local fixed array: packed event arguments copied from varargs (up to D_EVENT_MAXARGS ints/pointers). / [RU] Локальный фиксированный массив: упакованные аргументы события из varargs (до D_EVENT_MAXARGS int/указателей).
	int			data[ D_EVENT_MAXARGS ];
	// [EN] Local va_list: captures variadic arguments for idEvent::CopyArgs. / [RU] Локальный va_list: захватывает variadic-аргументы для idEvent::CopyArgs.
	va_list		args;

	// [EN] Debug assert event definition is non-NULL. / [RU] Отладочный assert, что определение события не NULL.
	assert( ev );
	// [EN] Debug assert the global event system has been initialized. / [RU] Отладочный assert, что глобальная система событий инициализирована.
	assert( idEvent::initialized );

	// [EN] Get this object's runtime type descriptor. / [RU] Получить дескриптор типа времени выполнения объекта.
	c = GetType();
	// [EN] Get numeric id of the event definition for map indexing. / [RU] Получить числовой id определения события для индексации карты.
	num = ev->GetEventNum();
	// [EN] Is there no handler registered for this event on the class? / [RU] Нет ли зарегистрированного обработчика этого события у класса?
	if ( !c->eventMap[ num ] ) {
		// we don't respond to this event, so ignore it
		// [EN] Existing comment above translated: object does not respond to this event; ignore and return false. / [RU] Перевод комментария выше: объект не обрабатывает это событие; игнорировать и вернуть false.
		return false;
	}

	// [EN] Begin reading variadic arguments after numargs. / [RU] Начать чтение variadic-аргументов после numargs.
	va_start( args, numargs );
	// [EN] Validate and pack varargs into data[] according to event format specification (may fatal-error on mismatch). / [RU] Проверить и упаковать varargs в data[] по формату события (может фатально ошибиться при несоответствии).
	idEvent::CopyArgs( ev, numargs, args, data );
	// [EN] End variadic argument reading. / [RU] Завершить чтение variadic-аргументов.
	va_end( args );

	// [EN] Dispatch the event immediately to the resolved callback with packed data. / [RU] Немедленно передать событие найденному обработчику с упакованными data.
	ProcessEventArgPtr( ev, data );

	// [EN] Event was handled. / [RU] Событие обработано.
	return true;
}

/*
================
idClass::ProcessEvent
================
*/
/*
================
[EN] idClass::ProcessEvent(ev): executes an event immediately on this object
     with zero arguments; delegates to ProcessEventArgs(ev, 0). No event is
     queued. Returns false if the object does not respond to this event.
[RU] idClass::ProcessEvent(ev): немедленно выполняет событие у этого объекта без
     аргументов; передаёт в ProcessEventArgs(ev, 0). Событие не ставится в
     очередь. Возвращает false, если объект не обрабатывает это событие.
@param ev [EN] event definition / [RU] определение события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idClass::ProcessEvent( const idEventDef *ev ) {
	// [EN] Dispatch immediately with zero arguments. / [RU] Немедленная диспетчеризация с нулём аргументов.
	return ProcessEventArgs( ev, 0 );
}

/*
================
idClass::ProcessEvent
================
*/
/*
================
[EN] idClass::ProcessEvent(ev, arg1): executes an event immediately with one
     typed argument; passes &arg1 to ProcessEventArgs.
[RU] idClass::ProcessEvent(ev, arg1): немедленно выполняет событие с одним
     типизированным аргументом; передаёт &arg1 в ProcessEventArgs.
@param ev [EN] event definition / [RU] определение события
@param arg1 [EN] first event argument / [RU] первый аргумент события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idClass::ProcessEvent( const idEventDef *ev, idEventArg arg1 ) {
	// [EN] Dispatch immediately with one argument pointer. / [RU] Немедленная диспетчеризация с одним указателем аргумента.
	return ProcessEventArgs( ev, 1, &arg1 );
}

/*
================
idClass::ProcessEvent
================
*/
/*
================
[EN] idClass::ProcessEvent(ev, arg1, arg2): executes an event immediately with
     two typed arguments.
[RU] idClass::ProcessEvent(ev, arg1, arg2): немедленно выполняет событие с
     двумя типизированными аргументами.
@param ev [EN] event definition / [RU] определение события
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idClass::ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2 ) {
	// [EN] Dispatch immediately with two argument pointers. / [RU] Немедленная диспетчеризация с двумя указателями аргументов.
	return ProcessEventArgs( ev, 2, &arg1, &arg2 );
}

/*
================
idClass::ProcessEvent
================
*/
/*
================
[EN] idClass::ProcessEvent(ev, arg1..arg3): executes an event immediately with
     three typed arguments.
[RU] idClass::ProcessEvent(ev, arg1..arg3): немедленно выполняет событие с
     тремя типизированными аргументами.
@param ev [EN] event definition / [RU] определение события
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idClass::ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3 ) {
	// [EN] Dispatch immediately with three argument pointers. / [RU] Немедленная диспетчеризация с тремя указателями аргументов.
	return ProcessEventArgs( ev, 3, &arg1, &arg2, &arg3 );
}

/*
================
idClass::ProcessEvent
================
*/
/*
================
[EN] idClass::ProcessEvent(ev, arg1..arg4): executes an event immediately with
     four typed arguments.
[RU] idClass::ProcessEvent(ev, arg1..arg4): немедленно выполняет событие с
     четырьмя типизированными аргументами.
@param ev [EN] event definition / [RU] определение события
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idClass::ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4 ) {
	// [EN] Dispatch immediately with four argument pointers. / [RU] Немедленная диспетчеризация с четырьмя указателями аргументов.
	return ProcessEventArgs( ev, 4, &arg1, &arg2, &arg3, &arg4 );
}

/*
================
idClass::ProcessEvent
================
*/
/*
================
[EN] idClass::ProcessEvent(ev, arg1..arg5): executes an event immediately with
     five typed arguments.
[RU] idClass::ProcessEvent(ev, arg1..arg5): немедленно выполняет событие с
     пятью типизированными аргументами.
@param ev [EN] event definition / [RU] определение события
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idClass::ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5 ) {
	// [EN] Dispatch immediately with five argument pointers. / [RU] Немедленная диспетчеризация с пятью указателями аргументов.
	return ProcessEventArgs( ev, 5, &arg1, &arg2, &arg3, &arg4, &arg5 );
}

/*
================
idClass::ProcessEvent
================
*/
/*
================
[EN] idClass::ProcessEvent(ev, arg1..arg6): executes an event immediately with
     six typed arguments.
[RU] idClass::ProcessEvent(ev, arg1..arg6): немедленно выполняет событие с
     шестью типизированными аргументами.
@param ev [EN] event definition / [RU] определение события
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@param arg6 [EN] sixth event argument / [RU] шестой аргумент события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idClass::ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6 ) {
	// [EN] Dispatch immediately with six argument pointers. / [RU] Немедленная диспетчеризация с шестью указателями аргументов.
	return ProcessEventArgs( ev, 6, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6 );
}

/*
================
idClass::ProcessEvent
================
*/
/*
================
[EN] idClass::ProcessEvent(ev, arg1..arg7): executes an event immediately with
     seven typed arguments.
[RU] idClass::ProcessEvent(ev, arg1..arg7): немедленно выполняет событие с
     семью типизированными аргументами.
@param ev [EN] event definition / [RU] определение события
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@param arg6 [EN] sixth event argument / [RU] шестой аргумент события
@param arg7 [EN] seventh event argument / [RU] седьмой аргумент события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idClass::ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7 ) {
	// [EN] Dispatch immediately with seven argument pointers. / [RU] Немедленная диспетчеризация с семью указателями аргументов.
	return ProcessEventArgs( ev, 7, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6, &arg7 );
}

/*
================
idClass::ProcessEvent
================
*/
/*
================
[EN] idClass::ProcessEvent(ev, arg1..arg8): executes an event immediately with
     the maximum eight typed arguments.
[RU] idClass::ProcessEvent(ev, arg1..arg8): немедленно выполняет событие с
     максимальным числом из восьми типизированных аргументов.
@param ev [EN] event definition / [RU] определение события
@param arg1 [EN] first event argument / [RU] первый аргумент события
@param arg2 [EN] second event argument / [RU] второй аргумент события
@param arg3 [EN] third event argument / [RU] третий аргумент события
@param arg4 [EN] fourth event argument / [RU] четвёртый аргумент события
@param arg5 [EN] fifth event argument / [RU] пятый аргумент события
@param arg6 [EN] sixth event argument / [RU] шестой аргумент события
@param arg7 [EN] seventh event argument / [RU] седьмой аргумент события
@param arg8 [EN] eighth event argument / [RU] восьмой аргумент события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idClass::ProcessEvent( const idEventDef *ev, idEventArg arg1, idEventArg arg2, idEventArg arg3, idEventArg arg4, idEventArg arg5, idEventArg arg6, idEventArg arg7, idEventArg arg8 ) {
	// [EN] Dispatch immediately with eight argument pointers. / [RU] Немедленная диспетчеризация с восемью указателями аргументов.
	return ProcessEventArgs( ev, 8, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6, &arg7, &arg8 );
}

/*
================
idClass::ProcessEventArgPtr
================
*/
/*
================
[EN] idClass::ProcessEventArgPtr: low-level immediate event dispatcher used by
     ProcessEventArgs and event execution code. Asserts ev and initialized event
     system. First performs optional debug logging: if cvar g_debugTriggers is
     true, the event is EV_Activate and this object is an idEntity, takes the
     first packed argument as idEntity* (data reinterpreted as idEntity**),
     and prints frame number, activated entity name (this) and activator name
     (or "NULL") to console. Then gets this object's type descriptor c and
     event number num; if c->eventMap[num] is empty returns false (no handler);
     otherwise stores the handler member-function pointer in callback.
     Dispatch depends on ABI: when !CPU_EASYARGS (e.g. PowerPC with separate
     float argument registers) switches on ev->GetFormatspecIndex(); case
     1<<D_EVENT_MAXARGS is the zero-argument format and calls callback directly,
     other format/float combinations come from generated Callbacks.cpp included
     in the switch; default warns "Invalid formatspec". When CPU_EASYARGS
     (uniform integer argument slots) asserts D_EVENT_MAXARGS==8 and switches
     on ev->GetNumArgs(): for 0 calls callback directly; for 1..8 casts the
     generic callback to a member-function-pointer type taking that many
     const int arguments and calls it with data[0..N-1] (pointers/ints/float
     bits all travel in int slots); default warns invalid formatspec. Returns
     true after calling the handler (or warning), false if no handler.
     Executes every game event handler, so directly affects gameplay events;
     the debug trigger print affects only console output.
[RU] idClass::ProcessEventArgPtr: низкоуровневый немедленный диспетчер событий,
     используемый ProcessEventArgs и кодом выполнения событий. Проверяет ev и
     инициализацию системы событий. Сначала опциональный отладочный вывод: если
     cvar g_debugTriggers истинна, событие — EV_Activate и объект — idEntity,
     первый упакованный аргумент трактуется как idEntity* (data
     переинтерпретируется как idEntity**), и в консоль печатаются номер кадра,
     имя активированной сущности (this) и имя активатора (или "NULL"). Затем
     берётся дескриптор типа c и номер события num; если c->eventMap[num] пуст,
     возвращается false (нет обработчика); иначе указатель метода-обработчика
     сохраняется в callback. Диспетчеризация зависит от ABI: при
     !CPU_EASYARGS (например PowerPC с отдельными регистрами float-аргументов)
     switch по ev->GetFormatspecIndex(); case 1<<D_EVENT_MAXARGS — формат без
     аргументов, вызывает callback напрямую; остальные комбинации
     формата/float — из сгенерированного Callbacks.cpp, включённого в switch;
     default предупреждает "Invalid formatspec". При CPU_EASYARGS (единые
     целочисленные слоты аргументов) проверяется D_EVENT_MAXARGS==8 и switch по
     ev->GetNumArgs(): для 0 callback вызывается напрямую; для 1..8 общий
     callback приводится к типу указателя метода с N аргументами const int и
     вызывается с data[0..N-1] (указатели/int/биты float передаются в
     int-слотах); default предупреждает о неверном formatspec. Возвращает true
     после вызова обработчика (или предупреждения), false если обработчика нет.
     Выполняет все игровые обработчики событий, поэтому напрямую влияет на
     игровые события; отладочный вывод срабатываний влияет только на консоль.
@param ev [EN] event definition being executed / [RU] выполняемое определение события
@param data [EN] array of packed event arguments (up to D_EVENT_MAXARGS ints/pointers) / [RU] массив упакованных аргументов события (до D_EVENT_MAXARGS int/указателей)
@return [EN] true if a callback was invoked, false if no handler exists / [RU] true, если обработчик вызван; false, если обработчика нет
================
*/
bool idClass::ProcessEventArgPtr( const idEventDef *ev, int *data ) {
	// [EN] Local pointer: runtime type descriptor containing eventMap. / [RU] Локальный указатель: дескриптор типа с eventMap.
	idTypeInfo	*c;
	// [EN] Local variable: numeric event id indexing eventMap. / [RU] Локальная переменная: числовой id события для индексации eventMap.
	int			num;
	// [EN] Local variable: generic pointer-to-member callback retrieved from eventMap. / [RU] Локальная переменная: общий указатель на метод-обработчик из eventMap.
	eventCallback_t	callback;

	// [EN] Debug assert event definition is non-NULL. / [RU] Отладочный assert, что определение события не NULL.
	assert( ev );
	// [EN] Debug assert that the event system was initialized. / [RU] Отладочный assert, что система событий инициализирована.
	assert( idEvent::initialized );

	// [EN] Debug trigger logging enabled and this event is EV_Activate on an entity? / [RU] Включён отладочный лог триггеров, и это событие EV_Activate на сущности?
	if ( g_debugTriggers.GetBool() && ( ev == &EV_Activate ) && IsType( idEntity::Type ) ) {
		// [EN] Local pointer: first packed argument reinterpreted as activator idEntity* (data[0] holds pointer bits). / [RU] Локальный указатель: первый упакованный аргумент как idEntity*-активатор (в data[0] лежат биты указателя).
		const idEntity *ent = *reinterpret_cast<idEntity **>( data );
		// [EN] Print frame, this target entity name and activator entity name (or "NULL") to console. / [RU] Вывести в консоль кадр, имя целевой сущности (this) и имя сущности-активатора (или "NULL").
		gameLocal.Printf( "%d: '%s' activated by '%s'\n", gameLocal.framenum, static_cast<idEntity *>( this )->GetName(), ent ? ent->GetName() : "NULL" );
	}

	// [EN] Get runtime type descriptor of this object. / [RU] Получить дескриптор типа времени выполнения объекта.
	c = GetType();
	// [EN] Get numeric id of event definition. / [RU] Получить числовой id определения события.
	num = ev->GetEventNum();
	// [EN] No handler for this event on this class or its ancestors? / [RU] Нет обработчика этого события у класса или его предков?
	if ( !c->eventMap[ num ] ) {
		// we don't respond to this event, so ignore it
		// [EN] Existing comment above translated: object does not respond to this event; ignore and return false. / [RU] Перевод комментария выше: объект не обрабатывает это событие; игнорировать и вернуть false.
		return false;
	}

	// [EN] Load the event handler member-function pointer for this event number. / [RU] Загрузить указатель метода-обработчика для этого номера события.
	callback = c->eventMap[ num ];

// [EN] Compile-time ABI switch: !CPU_EASYARGS targets architectures where float arguments use a separate register class (e.g. PowerPC) and need exact formatspec signature matching. / [RU] Переключатель ABI на этапе компиляции: !CPU_EASYARGS для архитектур, где float-аргументы идут в отдельных регистрах (например PowerPC) и требуется точное совпадение сигнатуры по formatspec.
#if !CPU_EASYARGS

/*
on ppc architecture, floats are passed in a seperate set of registers
the function prototypes must have matching float declaration

http://developer.apple.com/documentation/DeveloperTools/Conceptual/MachORuntime/2rt_powerpc_abi/chapter_9_section_5.html
*/

	// [EN] Existing comment above about PowerPC ABI translated: floats are passed in separate registers, so callback prototypes must match the event's float format exactly (see original Apple ABI link in comment); switch on packed formatspec index. / [RU] Перевод комментария выше об ABI PowerPC: float передаются в отдельных регистрах, поэтому прототипы обработчиков должны точно совпадать с float-форматом события (ссылка на Apple ABI в оригинальном комментарии); switch по упакованному индексу formatspec.
	switch( ev->GetFormatspecIndex() ) {
	// [EN] Zero-argument event formatspec index: formatspecIndex bit (1 << (0 + D_EVENT_MAXARGS)) with no format bits. / [RU] Индекс formatspec для события без аргументов: бит (1 << (0 + D_EVENT_MAXARGS)) без битов формата.
	case 1 << D_EVENT_MAXARGS :
		// [EN] Call the generic callback with no arguments for zero-arg events. / [RU] Вызвать общий callback без аргументов для события без параметров.
		( this->*callback )();
		// [EN] End zero-argument case. / [RU] Конец случая без аргументов.
		break;

// generated file - see CREATE_EVENT_CODE
// [EN] Generated file Callbacks.cpp included textually inside the switch; produced by CREATE_EVENT_CODE tooling and contains all other formatspec/float callback cases for the non-easyargs ABI. / [RU] Сгенерированный файл Callbacks.cpp, включённый текстом внутрь switch; создаётся утилитой CREATE_EVENT_CODE и содержит остальные случаи callback по formatspec/float для ABI без простых аргументов.
#include "Callbacks.cpp"

	// [EN] Any formatspec index not covered by generated cases is invalid. / [RU] Любой индекс formatspec, не покрытый сгенерированными случаями, недопустим.
	default:
		// [EN] Warn about invalid formatspec for this event (wrong event definition/ABI mismatch). / [RU] Предупредить о недопустимом formatspec для события (ошибка определения события/несовпадение ABI).
		gameLocal.Warning( "Invalid formatspec on event '%s'", ev->GetName() );
		// [EN] Stop switch after warning. / [RU] Выйти из switch после предупреждения.
		break;
	}

// [EN] CPU_EASYARGS branch: x86-style calling convention where all event arguments fit in uniform int-sized argument slots, so count-based dispatch is enough. / [RU] Ветка CPU_EASYARGS: соглашение вызова в стиле x86, где все аргументы события помещаются в одинаковые int-слоты, поэтому достаточно диспетчеризации по числу аргументов.
#else

	// [EN] Debug assertion ensuring the switch below covers the configured maximum argument count (8). / [RU] Отладочный assert, что switch ниже покрывает настроенное максимальное число аргументов (8).
	assert( D_EVENT_MAXARGS == 8 );

	// [EN] Switch on the number of arguments of the event definition. / [RU] Switch по числу аргументов определения события.
	switch( ev->GetNumArgs() ) {
	// [EN] Zero-argument event: call generic callback directly. / [RU] Событие без аргументов: вызвать общий callback напрямую.
	case 0 :
		// [EN] Invoke callback with no arguments. / [RU] Вызвать callback без аргументов.
		( this->*callback )();
		// [EN] End case 0. / [RU] Конец case 0.
		break;

	// [EN] One-argument event branch. / [RU] Ветка события с одним аргументом.
	case 1 :
		// [EN] Define local member-function-pointer type with one const int argument, matching the uniform int-slot ABI. / [RU] Объявить локальный тип указателя метода с одним аргументом const int под единый int-ABI.
		typedef void ( idClass::*eventCallback_1_t )( const int );
		// [EN] Cast generic callback to the one-arg type and call with data[0] (raw int/pointer/float bits). / [RU] Привести общий callback к типу с одним аргументом и вызвать с data[0] (сырые биты int/указателя/float).
		( this->*( eventCallback_1_t )callback )( data[ 0 ] );
		// [EN] End case 1. / [RU] Конец case 1.
		break;

	// [EN] Two-argument event branch. / [RU] Ветка события с двумя аргументами.
	case 2 :
		// [EN] Define local member-function-pointer type with two const int arguments. / [RU] Объявить локальный тип указателя метода с двумя аргументами const int.
		typedef void ( idClass::*eventCallback_2_t )( const int, const int );
		// [EN] Cast callback to two-arg type and call with data[0], data[1]. / [RU] Привести callback к типу с двумя аргументами и вызвать с data[0], data[1].
		( this->*( eventCallback_2_t )callback )( data[ 0 ], data[ 1 ] );
		// [EN] End case 2. / [RU] Конец case 2.
		break;

	// [EN] Three-argument event branch. / [RU] Ветка события с тремя аргументами.
	case 3 :
		// [EN] Define local member-function-pointer type with three const int arguments. / [RU] Объявить локальный тип указателя метода с тремя аргументами const int.
		typedef void ( idClass::*eventCallback_3_t )( const int, const int, const int );
		// [EN] Cast callback to three-arg type and call with data[0..2]. / [RU] Привести callback к типу с тремя аргументами и вызвать с data[0..2].
		( this->*( eventCallback_3_t )callback )( data[ 0 ], data[ 1 ], data[ 2 ] );
		// [EN] End case 3. / [RU] Конец case 3.
		break;

	// [EN] Four-argument event branch. / [RU] Ветка события с четырьмя аргументами.
	case 4 :
		// [EN] Define local member-function-pointer type with four const int arguments. / [RU] Объявить локальный тип указателя метода с четырьмя аргументами const int.
		typedef void ( idClass::*eventCallback_4_t )( const int, const int, const int, const int );
		// [EN] Cast callback to four-arg type and call with data[0..3]. / [RU] Привести callback к типу с четырьмя аргументами и вызвать с data[0..3].
		( this->*( eventCallback_4_t )callback )( data[ 0 ], data[ 1 ], data[ 2 ], data[ 3 ] );
		// [EN] End case 4. / [RU] Конец case 4.
		break;

	// [EN] Five-argument event branch. / [RU] Ветка события с пятью аргументами.
	case 5 :
		// [EN] Define local member-function-pointer type with five const int arguments. / [RU] Объявить локальный тип указателя метода с пятью аргументами const int.
		typedef void ( idClass::*eventCallback_5_t )( const int, const int, const int, const int, const int );
		// [EN] Cast callback to five-arg type and call with data[0..4]. / [RU] Привести callback к типу с пятью аргументами и вызвать с data[0..4].
		( this->*( eventCallback_5_t )callback )( data[ 0 ], data[ 1 ], data[ 2 ], data[ 3 ], data[ 4 ] );
		// [EN] End case 5. / [RU] Конец case 5.
		break;

	// [EN] Six-argument event branch. / [RU] Ветка события с шестью аргументами.
	case 6 :
		// [EN] Define local member-function-pointer type with six const int arguments. / [RU] Объявить локальный тип указателя метода с шестью аргументами const int.
		typedef void ( idClass::*eventCallback_6_t )( const int, const int, const int, const int, const int, const int );
		// [EN] Cast callback to six-arg type and call with data[0..5]. / [RU] Привести callback к типу с шестью аргументами и вызвать с data[0..5].
		( this->*( eventCallback_6_t )callback )( data[ 0 ], data[ 1 ], data[ 2 ], data[ 3 ], data[ 4 ], data[ 5 ] );
		// [EN] End case 6. / [RU] Конец case 6.
		break;

	// [EN] Seven-argument event branch. / [RU] Ветка события с семью аргументами.
	case 7 :
		// [EN] Define local member-function-pointer type with seven const int arguments. / [RU] Объявить локальный тип указателя метода с семью аргументами const int.
		typedef void ( idClass::*eventCallback_7_t )( const int, const int, const int, const int, const int, const int, const int );
		// [EN] Cast callback to seven-arg type and call with data[0..6]. / [RU] Привести callback к типу с семью аргументами и вызвать с data[0..6].
		( this->*( eventCallback_7_t )callback )( data[ 0 ], data[ 1 ], data[ 2 ], data[ 3 ], data[ 4 ], data[ 5 ], data[ 6 ] );
		// [EN] End case 7. / [RU] Конец case 7.
		break;

	// [EN] Eight-argument event branch (maximum D_EVENT_MAXARGS). / [RU] Ветка события с восемью аргументами (максимум D_EVENT_MAXARGS).
	case 8 :
		// [EN] Define local member-function-pointer type with eight const int arguments. / [RU] Объявить локальный тип указателя метода с восемью аргументами const int.
		typedef void ( idClass::*eventCallback_8_t )( const int, const int, const int, const int, const int, const int, const int, const int );
		// [EN] Cast callback to eight-arg type and call with data[0..7]. / [RU] Привести callback к типу с восемью аргументами и вызвать с data[0..7].
		( this->*( eventCallback_8_t )callback )( data[ 0 ], data[ 1 ], data[ 2 ], data[ 3 ], data[ 4 ], data[ 5 ], data[ 6 ], data[ 7 ] );
		// [EN] End case 8. / [RU] Конец case 8.
		break;

	// [EN] Unsupported argument count (event definition violates D_EVENT_MAXARGS or is malformed). / [RU] Неподдерживаемое число аргументов (определение события нарушает D_EVENT_MAXARGS или повреждено).
	default:
		// [EN] Warn about invalid formatspec on the event. / [RU] Предупредить о недопустимом formatspec события.
		gameLocal.Warning( "Invalid formatspec on event '%s'", ev->GetName() );
		// [EN] Stop switch after warning. / [RU] Выйти из switch после предупреждения.
		break;
	}

// [EN] End CPU_EASYARGS conditional dispatch branch. / [RU] Конец условной ветки диспетчеризации CPU_EASYARGS.
#endif

	// [EN] Event handler was found and invoked (or invalid formatspec warned); report handled. / [RU] Обработчик найден и вызван (или предупреждение о неверном formatspec); сообщить, что событие обработано.
	return true;
}

/*
================
idClass::Event_Remove
================
*/
/*
================
[EN] idClass::Event_Remove: handler of EV_Remove ("<immediateremove>" event).
     Directly executes `delete this`, destroying the object immediately while
     the event system is processing its events. Used for immediate removal
     requests (e.g. PostEventMS(&EV_Remove, 0) still defers to the next event
     processing moment, where deletion is safe); the destructor cancels any
     remaining events for this object. Affects which entities/objects disappear
     from the game and when.
[RU] idClass::Event_Remove: обработчик EV_Remove (событие
     "<immediateremove>"). Напрямую выполняет `delete this`, немедленно
     уничтожая объект во время обработки событий системой событий.
     Используется для немедленного удаления (например,
     PostEventMS(&EV_Remove, 0) всё равно откладывает до следующего момента
     обработки событий, где удаление безопасно); деструктор отменяет оставшиеся
     события этого объекта. Влияет на то, какие сущности/объекты и когда
     исчезают из игры.
================
*/
void idClass::Event_Remove( void ) {
	// [EN] Delete this object now (event system must not use it after this callback returns). / [RU] Удалить объект сейчас (система событий не должна обращаться к нему после возврата из обработчика).
	delete this;
}

/*
================
idClass::Event_SafeRemove
================
*/
/*
================
[EN] idClass::Event_SafeRemove: handler of EV_SafeRemove ("remove" event).
     Original comment above says it "Forces the remove to be done at a safe
     time": instead of deleting immediately inside the current event processing
     context, posts EV_Remove with 0 ms delay, so actual deletion happens on the
     next event-queue processing pass, avoiding use-after-free/reentrancy issues
     for objects that schedule their own removal. Affects when entities/objects
     disappear from the game, not just console output.
[RU] idClass::Event_SafeRemove: обработчик EV_SafeRemove (событие "remove").
     Оригинальный комментарий выше: «Заставляет удаление выполниться в
     безопасный момент»: вместо немедленного удаления в текущем контексте
     обработки событий планирует EV_Remove с задержкой 0 мс, поэтому реальное
     удаление происходит на следующем проходе очереди событий, избегая
     use-after-free/повторного входа для объектов, планирующих собственное
     удаление. Влияет на момент исчезновения сущностей/объектов из игры, а не
     только на вывод в консоль.
================
*/
void idClass::Event_SafeRemove( void ) {
	// Forces the remove to be done at a safe time
	// [EN] Existing comment "Forces the remove to be done at a safe time" above translated: defer deletion by posting EV_Remove with 0 ms delay to the event queue. / [RU] Перевод существующего комментария «Forces the remove to be done at a safe time» выше: отложить удаление, поставив EV_Remove с задержкой 0 мс в очередь событий.
	PostEventMS( &EV_Remove, 0 );
}
