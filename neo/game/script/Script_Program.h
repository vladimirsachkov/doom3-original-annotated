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
=============================================================================
[EN] File overview (Script_Program.h): runtime/compiler data structures of the
     Doom 3 scripting language (the .script system used by maps, monsters, GUI
     entities and game logic). Declares VM limits and value kinds (etype_t),
     functions and statements/opcodes, type definitions (idTypeDef), script
     objects and typed variable accessors (idScriptObject/idScriptVariable),
     variable definitions and name lists (idVarDef/idVarDefName), built-in
     types/defs, and idProgram — the compiler/executor wrapper that stores all
     functions/statements/globals, compiles text and files, saves/restores
     script state with checksum, and returns values to C++ callers. Scripts
     control map events, enemy AI behavior, GUI logic, doors, triggers and
     cutscenes, so these structures affect nearly everything in the game.
[RU] Обзор файла (Script_Program.h): структуры данных компилятора/рантайма
     скриптового языка Doom 3 (.script, используемого картами, монстрами, GUI-
     сущностями и игровой логикой). Объявляет лимиты ВМ и виды значений (etype_t),
     функции и операторы (statement_t), описания типов (idTypeDef), скриптовые
     объекты и типизированные аксессоры переменных (idScriptObject/idScriptVariable),
     определения переменных и списки имён (idVarDef/idVarDefName), встроенные
     типы/defs и idProgram — обёртку компилятора/исполнителя: хранит функции/
     операторы/глобалы, компилирует текст и файлы, сохраняет/восстанавливает
     состояние скрипта с контрольной суммой и возвращает значения в C++. Скрипты
     управляют событиями карт, поведением врагов, логикой GUI, дверями, триггерами
     и катсценами, поэтому структуры влияют почти на всё в игре.
=============================================================================
*/
// [EN] Include guard for the script program header. / [RU] Страж включения заголовка скриптовой программы.
#ifndef __SCRIPT_PROGRAM_H__
#define __SCRIPT_PROGRAM_H__

// [EN] Forward declaration: idScriptObject — in-game instance of a script class object. / [RU] Предварительное объявление: idScriptObject — экземпляр скриптового объекта.
class idScriptObject;
// [EN] Forward declaration: idEventDef — engine/script event definition descriptor. / [RU] Предварительное объявление: idEventDef — описание события движка/скрипта.
class idEventDef;
// [EN] Forward declaration: idVarDef — variable/function/object definition in script. / [RU] Предварительное объявление: idVarDef — определение переменной/функции/объекта скрипта.
class idVarDef;
// [EN] Forward declaration: idTypeDef — script type information. / [RU] Предварительное объявление: idTypeDef — информация о скриптовом типе.
class idTypeDef;
// [EN] Forward declaration: idEntity — map entity bound to scripts. / [RU] Предварительное объявление: idEntity — сущность карты, связанная со скриптами.
class idEntity;
// [EN] Forward declaration: idThread — script execution thread. / [RU] Предварительное объявление: idThread — поток исполнения скрипта.
class idThread;
// [EN] Forward declaration: idSaveGame — savegame writer. / [RU] Предварительное объявление: idSaveGame — запись сохранения.
class idSaveGame;
// [EN] Forward declaration: idRestoreGame — savegame reader. / [RU] Предварительное объявление: idRestoreGame — чтение сохранения.
class idRestoreGame;

// [EN] MAX_STRING_LEN: fixed size (128 bytes) of a script string buffer (return strings and string variables). / [RU] MAX_STRING_LEN: фиксированный размер (128 байт) буфера скриптовой строки.
#define MAX_STRING_LEN		128
// [EN] MAX_GLOBALS: size in bytes (196608) of the global variable memory block of a program. / [RU] MAX_GLOBALS: размер в байтах (196608) блока глобальных переменных программы.
#define MAX_GLOBALS			196608			// in bytes
// [EN] MAX_STRINGS: maximum number of script string literals/string slots (1024). / [RU] MAX_STRINGS: максимум строковых литералов/слотов строк скрипта (1024).
#define MAX_STRINGS			1024
// [EN] MAX_FUNCS: maximum number of compiled script functions per program (3072). / [RU] MAX_FUNCS: максимум скомпилированных скриптовых функций в программе (3072).
#define MAX_FUNCS			3072
// [EN] MAX_STATEMENTS: maximum number of bytecode statements/instructions (81920; statement_t is about 18 bytes). / [RU] MAX_STATEMENTS: максимум операторов/инструкций байткода (81920; statement_t ~18 байт).
#define MAX_STATEMENTS		81920			// statement_t - 18 bytes last I checked

/* [EN] etype_t: kinds of script values/types — ev_error (-1 invalid), ev_void, ev_scriptevent (event function), ev_namespace, ev_string, ev_float, ev_vector (idVec3), ev_entity (entity number), ev_field (object field offset), ev_function (script function), ev_virtualfunction (virtual method), ev_pointer, ev_object (script class instance), ev_jumpoffset (jump target, opcodes only), ev_argsize (call argument size, opcodes only), ev_boolean. Determines value size, operations and conversion in the VM/compiler. [RU] etype_t: виды скриптовых значений/типов — ev_error (-1), ev_void, ev_scriptevent (функция-событие), ev_namespace, ev_string, ev_float, ev_vector (idVec3), ev_entity (номер сущности), ev_field (смещение поля объекта), ev_function (функция), ev_virtualfunction (виртуальный метод), ev_pointer, ev_object (объект класса), ev_jumpoffset (цель перехода, только опкоды), ev_argsize (размер аргументов вызова, только опкоды), ev_boolean. Определяет размер, операции и преобразования значений в ВМ/компиляторе. */
typedef enum {
	ev_error = -1, ev_void, ev_scriptevent, ev_namespace, ev_string, ev_float, ev_vector, ev_entity, ev_field, ev_function, ev_virtualfunction, ev_pointer, ev_object, ev_jumpoffset, ev_argsize, ev_boolean
} etype_t;

/*
====================
function_t
[EN] Compiled script function descriptor: name, optional engine eventdef, own
     variable def, function type, bytecode range (firstStatement/numStatements),
     stack layout (parmTotal, locals count of ints for params+locals, per-parm
     sizes) and source file number. The VM executes statements in this range;
     scripted map logic, AI and GUI callbacks run through these records.
[RU] Описание скомпилированной скриптовой функции: имя, необязательный eventdef
     движка, собственный def, тип функции, диапазон байткода (firstStatement/
     numStatements), раскладка стека (parmTotal, locals — число int под параметры+
     локальные, размеры параметров) и номер файла. ВМ исполняет операторы этого
     диапазона; через эти записи работают скриптовая логика карт, AI и GUI.
====================
*/
class function_t {
public:
	// [EN] Constructor: clears the function descriptor to empty defaults. / [RU] Конструктор: обнуляет описание функции.
						function_t();

	// [EN] Allocated: estimates memory used by function name and parmSize list. / [RU] Allocated: оценка памяти имени функции и списка parmSize.
	size_t				Allocated( void ) const;
	/* [EN] SetName: stores the function's script name. [RU] SetName: сохраняет имя функции. @param name [EN] Function name / [RU] Имя функции */
	void				SetName( const char *name );
	// [EN] Name: returns function name string. / [RU] Name: возвращает имя функции. / @return [EN] Name / [RU] Имя
	const char			*Name( void ) const;
	// [EN] Clear: resets eventdef/def/type pointers, statement range, stack sizes, name and parmSize. / [RU] Clear: сбрасывает указатели eventdef/def/type, диапазон операторов, размеры стека, имя и parmSize.
	void				Clear( void );

private:
	// [EN] Function name string (private, accessed via SetName/Name). / [RU] Строка имени функции (private, доступ через SetName/Name).
	idStr 				name;
public:
	// [EN] Engine event definition if this function is a script event handler (else NULL). / [RU] Описание события движка, если функция — обработчик события (иначе NULL).
	const idEventDef	*eventdef;
	// [EN] Script variable definition corresponding to this function (used to reference/call it). / [RU] Скриптовый def функции (для ссылок/вызовов).
	idVarDef			*def;
	// [EN] Function type descriptor (return/parameter types). / [RU] Описание типа функции (возврат/параметры).
	const idTypeDef		*type;
	// [EN] Index of the first statement of this function in idProgram::statements. / [RU] Индекс первого оператора функции в idProgram::statements.
	int 				firstStatement;
	// [EN] Number of statements (instructions) belonging to this function. / [RU] Число операторов (инструкций) функции.
	int 				numStatements;
	// [EN] Total size of function parameters on the stack. / [RU] Суммарный размер параметров функции в стеке.
	int 				parmTotal;
	// [EN] Total number of int-sized slots for parameters plus locals (stack frame size); original comment kept. / [RU] Общее число int-слотов под параметры и локальные переменные (размер кадра); оригинальный комментарий сохранён.
	int 				locals; 			// total ints of parms + locals
	// [EN] Index of the source file in idProgram::fileList where this function is defined. / [RU] Индекс исходного файла в idProgram::fileList, где определена функция.
	int					filenum; 			// source file defined in
	// [EN] Per-parameter sizes list (in bytes/ints) used when pushing call arguments. / [RU] Список размеров параметров для передачи аргументов вызова.
	idList<int>			parmSize;
};

/* [EN] eval_t: union holding a runtime script value or constant: string pointer, float, 3-float vector (idVec3), function pointer, integer (bool/constant/index) or entity number. [RU] eval_t: union рантайм-значения/константы скрипта: указатель на строку, float, вектор из 3 float (idVec3), указатель на функцию, целое (bool/константа/индекс) или номер сущности. */
typedef union eval_s {
	// [EN] Pointer to string buffer for ev_string values. / [RU] Указатель на буфер строки для ev_string.
	const char			*stringPtr;
	// [EN] Float value for ev_float values. / [RU] Значение float для ev_float.
	float				_float;
	// [EN] Three-component vector value for ev_vector (idVec3). / [RU] Вектор из трёх компонент для ev_vector (idVec3).
	float				vector[ 3 ];
	// [EN] Function pointer for ev_function/ev_virtualfunction values. / [RU] Указатель на функцию для ev_function/ev_virtualfunction.
	function_t			*function;
	// [EN] Integer value (boolean/field/pointer/argsize etc.). / [RU] Целое значение (boolean/field/pointer/argsize и т.п.).
	int 				_int;
	// [EN] Entity number for ev_entity values (0 = NULL, entityNumber+1 otherwise). / [RU] Номер сущности для ev_entity (0 = NULL, иначе entityNumber+1).
	int 				entity;
} eval_t;

/***********************************************************************

idTypeDef

Contains type information for variables and functions.

***********************************************************************/

/*
====================
idTypeDef
[EN] Script type descriptor for variables, parameters, function signatures and
     object classes: kind (etype_t), name, byte size, auxiliary type (return
     type for functions, field type for fields, pointed type for pointers,
     superclass for objects), parameter types/names and virtual function list.
     Used by the compiler for type checking, inheritance, matching function
     signatures and virtual overrides; also defines memory layout of script
     objects and fields. Original comment kept above.
[RU] Описание скриптового типа для переменных, параметров, сигнатур функций и
     классов объектов: вид (etype_t), имя, размер в байтах, вспомогательный тип
     (возврат для функций, тип поля, тип указателя, суперкласс для объектов),
     типы/имена параметров и список виртуальных функций. Используется компилятором
     для проверки типов, наследования, сигнатур и переопределений; задаёт раскладку
     памяти скриптовых объектов и полей. Оригинальный комментарий выше сохранён.
====================
*/
class idTypeDef {
private:
	// [EN] Value kind of the type (ev_float, ev_object, ev_function, ...). / [RU] Вид значения типа (ev_float, ev_object, ev_function, ...).
	etype_t						type;
	// [EN] Type name string as written in scripts/types (e.g. 'float', 'vector', class name). / [RU] Имя типа в скриптах (например, 'float', 'vector', имя класса).
	idStr 						name;
	// [EN] Size of a value of this type in bytes (used for object layout/stack). / [RU] Размер значения типа в байтах (раскладка объектов/стек).
	int							size;

	// [EN] Original comment below: function types are more complex. / [RU] Оригинальный комментарий ниже: типы функций сложнее.
	// function types are more complex
	// [EN] Auxiliary type: return type (function), field type (field), superclass (object), pointed type (pointer). / [RU] Вспомогательный тип: возврат (функция), тип поля, суперкласс (объект), тип указателя.
	idTypeDef					*auxType;					// return type
	// [EN] List of parameter types (for function types) or field types (for object classes). / [RU] Список типов параметров (функции) или полей (классы объектов).
	idList<idTypeDef *>			parmTypes;
	// [EN] Names of parameters/fields matching parmTypes (used for field lookup by name and error messages). / [RU] Имена параметров/полей, параллельные parmTypes (поиск полей по имени, ошибки).
	idStrList					parmNames;
	// [EN] Virtual function table of the type: compiled functions bound to methods for virtual dispatch. / [RU] Таблица виртуальных функций типа: функции-методы для виртуальной диспетчеризации.
	idList<const function_t *>	functions;

public:
	// [EN] Original comment below: a def that points to this type (canonical type variable). / [RU] Оригинальный комментарий ниже: def, указывающий на этот тип.
	idVarDef					*def;						// a def that points to this type

	/* [EN] Copy constructor: creates a deep-ish copy of type info (kind/name/size/aux/params/functions). [RU] Копирующий конструктор: копирует информацию о типе (вид/имя/размер/aux/параметры/функции). @param other [EN] Source type / [RU] Исходный тип */
						idTypeDef( const idTypeDef &other );
	/* [EN] Constructor: initializes a type with kind, canonical def, name, size and auxiliary type. [RU] Конструктор: задаёт вид, def, имя, размер и вспомогательный тип. @param etype [EN] Value kind / [RU] Вид @param edef [EN] Canonical def / [RU] Def типа @param ename [EN] Name / [RU] Имя @param esize [EN] Byte size / [RU] Размер @param aux [EN] Auxiliary type / [RU] Aux-тип */
						idTypeDef( etype_t etype, idVarDef *edef, const char *ename, int esize, idTypeDef *aux );
	/* [EN] Assignment operator: copies type information from another idTypeDef. [RU] Оператор присваивания: копирует информацию из другого idTypeDef. @param other [EN] Source / [RU] Источник */
	void				operator=( const idTypeDef& other );
	// [EN] Allocated: estimates memory used by name/parmTypes/parmNames/functions lists. / [RU] Allocated: оценка памяти имени/списков параметров/функций.
	size_t				Allocated( void ) const;

	/* [EN] Inherits: returns true if this object type is basetype or inherits from it via superclass chain (only for ev_object). [RU] Inherits: true, если тип-объект совпадает с basetype или наследует его по цепочке суперклассов. @param basetype [EN] Base type / [RU] Базовый тип @return [EN] True if inherits / [RU] true если наследует */
	bool				Inherits( const idTypeDef *basetype ) const;
	/* [EN] MatchesType: returns true if two types have identical kind/aux type and matching parameters (signature compatibility). [RU] MatchesType: true, если у типов совпадают вид/aux и параметры (совместимость сигнатур). @param matchtype [EN] Type to compare / [RU] Сравниваемый тип @return [EN] True if match / [RU] true если совпадает */
	bool				MatchesType( const idTypeDef &matchtype ) const;
	/* [EN] MatchesVirtualFunction: checks whether this function type can override matchfunc (same return and parameter types). [RU] MatchesVirtualFunction: может ли этот тип функции переопределить matchfunc (совпадают возврат и параметры). @param matchfunc [EN] Base virtual function type / [RU] Базовый виртуальный метод @return [EN] True if overrides / [RU] true если переопределяет */
	bool				MatchesVirtualFunction( const idTypeDef &matchfunc ) const;
	/* [EN] AddFunctionParm: appends a parameter type and name to the type (function params or class fields). [RU] AddFunctionParm: добавляет тип и имя параметра (параметры функции или поля класса). @param parmtype [EN] Parameter type / [RU] Тип параметра @param name [EN] Parameter name / [RU] Имя */
	void				AddFunctionParm( idTypeDef *parmtype, const char *name );
	/* [EN] AddField: appends a field type and name to an object class type. [RU] AddField: добавляет тип и имя поля классу объекта. @param fieldtype [EN] Field type / [RU] Тип поля @param name [EN] Field name / [RU] Имя поля */
	void				AddField( idTypeDef *fieldtype, const char *name );

	/* [EN] SetName: changes the type name string. [RU] SetName: меняет имя типа. @param newname [EN] New name / [RU] Новое имя */
	void				SetName( const char *newname );
	// [EN] Name: returns type name string. / [RU] Name: возвращает имя типа. / @return [EN] Name / [RU] Имя
	const char			*Name( void ) const;

	// [EN] Type: returns value kind (etype_t) of the type. / [RU] Type: возвращает вид значения (etype_t). / @return [EN] Kind / [RU] Вид
	etype_t				Type( void ) const;
	// [EN] Size: returns byte size of values of this type. / [RU] Size: размер значения типа в байтах. / @return [EN] Size / [RU] Размер
	int					Size( void ) const;

	// [EN] SuperClass: returns superclass type for ev_object (throws compile error for non-object). / [RU] SuperClass: суперкласс для ev_object (ошибка компиляции для не-объекта). / @return [EN] Super type / [RU] Суперкласс
	idTypeDef			*SuperClass( void ) const;

	// [EN] ReturnType: returns function return type (auxType) for ev_function; compile error otherwise. / [RU] ReturnType: тип возврата функции (auxType) для ev_function. / @return [EN] Return type / [RU] Тип возврата
	idTypeDef			*ReturnType( void ) const;
	/* [EN] SetReturnType: sets return type of a function type. [RU] SetReturnType: задаёт тип возврата функции. @param type [EN] Return type / [RU] Тип возврата */
	void				SetReturnType( idTypeDef *type );

	// [EN] FieldType: returns pointed-to type of ev_field (object field offset type); compile error otherwise. / [RU] FieldType: тип поля для ev_field; иначе ошибка компиляции. / @return [EN] Field type / [RU] Тип поля
	idTypeDef			*FieldType( void ) const;
	/* [EN] SetFieldType: sets the field type of an ev_field type. [RU] SetFieldType: задаёт тип поля для ev_field. @param type [EN] Field type / [RU] Тип поля */
	void				SetFieldType( idTypeDef *type );

	// [EN] PointerType: returns pointed-to type of ev_pointer; compile error otherwise. / [RU] PointerType: тип, на который указывает ev_pointer; иначе ошибка. / @return [EN] Pointed type / [RU] Тип указателя
	idTypeDef			*PointerType( void ) const;
	/* [EN] SetPointerType: sets the pointed-to type of a pointer type. [RU] SetPointerType: задаёт тип указателя. @param type [EN] Pointed type / [RU] Тип */
	void				SetPointerType( idTypeDef *type );

	// [EN] NumParameters: returns number of parameters/fields of the type. / [RU] NumParameters: число параметров/полей типа. / @return [EN] Count / [RU] Число
	int					NumParameters( void ) const;
	/* [EN] GetParmType: returns type of parameter/field parmNumber (NULL if invalid). [RU] GetParmType: тип параметра/поля по номеру (NULL если нет). @param parmNumber [EN] Index / [RU] Индекс @return [EN] Type pointer / [RU] Указатель типа */
	idTypeDef			*GetParmType( int parmNumber ) const;
	/* [EN] GetParmName: returns name of parameter/field parmNumber. [RU] GetParmName: имя параметра/поля по номеру. @param parmNumber [EN] Index / [RU] Индекс @return [EN] Name / [RU] Имя */
	const char			*GetParmName( int parmNumber ) const;

	// [EN] NumFunctions: returns number of virtual functions registered on this type. / [RU] NumFunctions: число виртуальных функций типа. / @return [EN] Count / [RU] Число
	int					NumFunctions( void ) const;
	/* [EN] GetFunctionNumber: returns index of a function in this type's function list or -1. [RU] GetFunctionNumber: индекс функции в списке типа или -1. @param func [EN] Function / [RU] Функция @return [EN] Index / [RU] Индекс */
	int					GetFunctionNumber( const function_t *func ) const;
	/* [EN] GetFunction: returns function pointer by its index in this type (or NULL). [RU] GetFunction: функция по индексу в типе (или NULL). @param funcNumber [EN] Index / [RU] Индекс @return [EN] Function pointer / [RU] Указатель функции */
	const function_t	*GetFunction( int funcNumber ) const;
	/* [EN] AddFunction: registers a virtual function implementation on this type. [RU] AddFunction: регистрирует реализацию виртуальной функции в типе. @param func [EN] Function / [RU] Функция */
	void				AddFunction( const function_t *func );
};

/***********************************************************************

idScriptObject

In-game representation of objects in scripts.  Use the idScriptVariable template
(below) to access variables.

***********************************************************************/

/*
====================
idScriptObject
[EN] In-game instance of a script class object: points to its idTypeDef and
     owns a byte buffer with the object's field values laid out per class type.
     Supports save/restore, allocation/free, type change, clearing, constructor/
     destructor lookup, method lookup and typed variable address lookup (fields
     in classes and their superclasses). Backs script objects attached to
     entities/GUI/weapons; original doc comment kept above.
[RU] Экземпляр скриптового объекта в игре: хранит idTypeDef и байтовый буфер со
     значениями полей объекта по раскладке класса. Поддерживает сохранение/загрузку,
     выделение/освобождение, смену типа, очистку, поиск конструктора/деструктора/
     методов и адрес поля по имени (в классе и его суперклассах). Основа скриптовых
     объектов у сущностей/GUI/оружия; оригинальный комментарий выше сохранён.
====================
*/
class idScriptObject {
private:
	// [EN] Type descriptor of this object (type_object when empty/no object). / [RU] Описание типа объекта (type_object, когда пуст/нет объекта).
	idTypeDef					*type;

public:
	// [EN] Raw memory block holding the object's script fields (public for template access). / [RU] Блок памяти со скриптовыми полями объекта (public для шаблонов).
	byte						*data;

	// [EN] Constructor: initializes an empty untyped script object (type=type_object, data=NULL). / [RU] Конструктор: пустой объект без типа (type=type_object, data=NULL).
								idScriptObject();
	// [EN] Destructor: frees object data memory. / [RU] Деструктор: освобождает память объекта.
								~idScriptObject();

	// [EN] Save: archives object type name and field data into savegame (original comment: archives object for save game file). / [RU] Save: сохраняет имя типа и данные полей в сохранение.
	void						Save( idSaveGame *savefile ) const;			// archives object for save game file
	// [EN] Restore: restores object type/data from savegame (original comment: unarchives object from save game file). / [RU] Restore: восстанавливает тип/данные объекта из сохранения.
	void						Restore( idRestoreGame *savefile );			// unarchives object from save game file

	// [EN] Free: frees the object data buffer and resets type to type_object. / [RU] Free: освобождает буфер данных и сбрасывает тип в type_object.
	void						Free( void );
	/* [EN] SetType: changes object class (reallocates memory only if type changed), validates it inherits type_object, clears its fields; false on unknown/non-object type. [RU] SetType: меняет класс объекта (память перевыделяется при смене типа), проверяет наследование от type_object и очищает поля; false при ошибке. @param typeName [EN] Script class name / [RU] Имя класса @return [EN] True on success / [RU] true при успехе */
	bool						SetType( const char *typeName );
	// [EN] ClearObject: zeroes the object's field memory without changing its type (skipped for base type_object). / [RU] ClearObject: обнуляет память полей объекта без смены типа (для type_object не делает).
	void						ClearObject( void );
	// [EN] HasObject: returns true if the object has a real script class (type != type_object). / [RU] HasObject: true, если у объекта есть реальный скриптовый класс (type != type_object).
	bool						HasObject( void ) const;
	// [EN] GetTypeDef: returns the object's type descriptor pointer. / [RU] GetTypeDef: возвращает описание типа объекта. / @return [EN] Type pointer / [RU] Указатель типа
	idTypeDef					*GetTypeDef( void ) const;
	// [EN] GetTypeName: returns type name string. / [RU] GetTypeName: возвращает имя типа. / @return [EN] Type name / [RU] Имя типа
	const char					*GetTypeName( void ) const;
	// [EN] GetConstructor: finds and returns the script constructor function (method named like class/constructor) or NULL. / [RU] GetConstructor: находит и возвращает скриптовый конструктор класса или NULL.
	const function_t			*GetConstructor( void ) const;
	// [EN] GetDestructor: finds and returns the script destructor function (method named 'destructor') or NULL. / [RU] GetDestructor: находит и возвращает скриптовый деструктор (метод 'destructor') или NULL.
	const function_t			*GetDestructor( void ) const;
	/* [EN] GetFunction: looks up a method by name on this object's type hierarchy; returns function pointer or NULL. [RU] GetFunction: ищет метод по имени в иерархии типа объекта; указатель функции или NULL. @param name [EN] Method name / [RU] Имя метода @return [EN] Function pointer or NULL / [RU] Указатель или NULL */
	const function_t			*GetFunction( const char *name ) const;

	/* [EN] GetVariable: returns address of a field by name with expected etype_t, walking class and superclasses; NULL if missing or wrong type. [RU] GetVariable: адрес поля по имени с ожидаемым etype_t, с обходом класса и суперклассов; NULL если нет/не тот тип. @param name [EN] Field name / [RU] Имя поля @param etype [EN] Expected type / [RU] Ожидаемый тип @return [EN] Field pointer or NULL / [RU] Указатель или NULL */
	byte						*GetVariable( const char *name, etype_t etype ) const;
};

/***********************************************************************

idScriptVariable

Helper template that handles looking up script variables stored in objects.
If the specified variable doesn't exist, or is the wrong data type, idScriptVariable
will cause an error.

***********************************************************************/

/*
====================
idScriptVariable
[EN] Typed accessor template for fields stored in an idScriptObject: keeps a
     typed pointer into the object's data after LinkTo and exposes it as a
     normal C++ variable (assignment/conversion). Missing or wrong-typed fields
     raise gameError in LinkTo; unlinked access asserts and returns 0 safely.
     Lets C++ classes (entities, AI, weapons, GUI) read/write script variables
     directly each frame without manual lookups. Original doc above is kept.
[RU] Типизированный аксессор полей idScriptObject: после LinkTo хранит указатель
     на данные объекта и ведёт себя как обычная C++-переменная (присваивание/
     чтение). Отсутствующее/неверного типа поле даёт gameError в LinkTo; без
     привязки — assert и безопасный 0. Позволяет C++-классам (сущности, AI,
     оружие, GUI) напрямую читать/писать скриптовые переменные каждый кадр.
     Оригинальный doc-комментарий выше сохранён.
====================
*/
template<class type, etype_t etype, class returnType>
class idScriptVariable {
private:
	// [EN] Pointer to the field's memory inside the linked idScriptObject (NULL when unlinked). / [RU] Указатель на память поля внутри связанного idScriptObject (NULL если не связан).
	type				*data;

public:
	// [EN] Constructor: creates an unlinked accessor (data = NULL). / [RU] Конструктор: создаёт несвязанный аксессор (data = NULL).
						idScriptVariable();
	// [EN] IsLinked: returns true if the accessor points to object data. / [RU] IsLinked: true, если аксессор связан с данными объекта. / @return [EN] True if linked / [RU] true если связан
	bool				IsLinked( void ) const;
	// [EN] Unlink: detaches the accessor from its object field. / [RU] Unlink: отвязывает аксессор от поля объекта.
	void				Unlink( void );
	/* [EN] LinkTo: resolves field name with expected etype in obj and stores its pointer; fatal gameError if missing/wrong type. [RU] LinkTo: находит поле name с типом etype в obj и сохраняет указатель; gameError если нет/другой тип. @param obj [EN] Script object / [RU] Скриптовый объект @param name [EN] Field name / [RU] Имя поля */
	void				LinkTo( idScriptObject &obj, const char *name );
	/* [EN] operator=: writes returnType value converted to type into the linked field (asserts and skips if unlinked). [RU] operator=: записывает значение returnType (с приведением к type) в поле (assert/пропуск если не связан). @param value [EN] Value to write / [RU] Записываемое значение @return [EN] Reference to this / [RU] Ссылка на себя */
	idScriptVariable	&operator=( const returnType &value );
	// [EN] Conversion operator: reads the field value as returnType (asserts and returns 0 if unlinked). / [RU] Оператор преобразования: читает значение поля как returnType (assert и 0 если не связан).
						operator returnType() const;
};

template<class type, etype_t etype, class returnType>
// [EN] Inline template constructor: sets linked data pointer to NULL. / [RU] Inline-конструктор шаблона: указатель данных = NULL.
ID_INLINE idScriptVariable<type, etype, returnType>::idScriptVariable() {
	data = NULL;
}

template<class type, etype_t etype, class returnType>
// [EN] Inline IsLinked: true when data pointer is set. / [RU] Inline IsLinked: true, если указатель данных установлен.
ID_INLINE bool idScriptVariable<type, etype, returnType>::IsLinked( void ) const {
	return ( data != NULL );
}

template<class type, etype_t etype, class returnType>
// [EN] Inline Unlink: clears data pointer. / [RU] Inline Unlink: сбрасывает указатель данных.
ID_INLINE void idScriptVariable<type, etype, returnType>::Unlink( void ) {
	data = NULL;
}

template<class type, etype_t etype, class returnType>
// [EN] Inline LinkTo: fetches field pointer from script object; reports gameError if the field is missing or has wrong type. / [RU] Inline LinkTo: берёт указатель поля из скриптового объекта; gameError если поле отсутствует или неверного типа.
ID_INLINE void idScriptVariable<type, etype, returnType>::LinkTo( idScriptObject &obj, const char *name ) {
	data = ( type * )obj.GetVariable( name, etype );
	if ( !data ) {
	// [EN] Fatal error message telling script/entity name of the missing field. / [RU] Фатальная ошибка с именем отсутствующего поля и типом объекта.
		gameError( "Missing '%s' field in script object '%s'", name, obj.GetTypeName() );
	}
}

template<class type, etype_t etype, class returnType>
// [EN] Inline assignment: asserts linked, then writes the converted value if data exists. / [RU] Inline-присваивание: assert на связь, затем запись значения при наличии указателя.
ID_INLINE idScriptVariable<type, etype, returnType> &idScriptVariable<type, etype, returnType>::operator=( const returnType &value ) {
	// check if we attempt to access the object before it's been linked
	// [EN] Debug assertion that LinkTo was called before assigning. / [RU] Отладочный assert, что LinkTo вызван до присваивания.
	assert( data );

	// make sure we don't crash if we don't have a pointer
	// [EN] Guard against NULL pointer (release safety): write only if linked. / [RU] Защита от NULL (безопасность в release): запись только при связи.
	if ( data ) {
		*data = ( type )value;
	}
	return *this;
}

template<class type, etype_t etype, class returnType>
// [EN] Inline read conversion: asserts linked and returns stored value or safe 0 if unlinked. / [RU] Inline-чтение: assert на связь и возврат значения или безопасного 0.
ID_INLINE idScriptVariable<type, etype, returnType>::operator returnType() const {
	// check if we attempt to access the object before it's been linked
	// [EN] Debug assertion that LinkTo was called before reading. / [RU] Отладочный assert, что LinkTo вызван до чтения.
	assert( data );

	// make sure we don't crash if we don't have a pointer
	// [EN] Return stored value when linked. / [RU] Возврат значения при связи.
	if ( data ) {
		return ( const returnType )*data;
	// [EN] Fallback path when unlinked: return a safe zero value. / [RU] Запасной путь без связи: вернуть безопасный ноль.
	} else {
		// reasonably safe value
		return ( const returnType )0;
	}
}

/***********************************************************************

Script object variable access template instantiations

These objects will automatically handle looking up of the current value
of a variable in a script object.  They can be stored as part of a class
for up-to-date values of the variable, or can be used in functions to
sample the data for non-dynamic values.

***********************************************************************/

// [EN] idScriptBool: accessor for script boolean fields stored as int (ev_boolean). / [RU] idScriptBool: аксессор булевых полей скрипта (int, ev_boolean).
typedef idScriptVariable<int, ev_boolean, int>				idScriptBool;
// [EN] idScriptFloat: accessor for script float fields (ev_float). / [RU] idScriptFloat: аксессор float-полей скрипта (ev_float).
typedef idScriptVariable<float, ev_float, float>			idScriptFloat;
// [EN] idScriptInt: accessor for script float fields read/written as int (ev_float storage, int interface). / [RU] idScriptInt: аксессор float-полей скрипта с интерфейсом int.
typedef idScriptVariable<float, ev_float, int>				idScriptInt;
// [EN] idScriptVector: accessor for script vector fields stored as idVec3 (ev_vector). / [RU] idScriptVector: аксессор векторных полей скрипта (idVec3, ev_vector).
typedef idScriptVariable<idVec3, ev_vector, idVec3>			idScriptVector;
// [EN] idScriptString: accessor for script string fields (fixed idStr buffer, ev_string) exposed as const char*. / [RU] idScriptString: аксессор строковых полей скрипта (буфер idStr, ev_string) как const char*.
typedef idScriptVariable<idStr, ev_string, const char *>	idScriptString;

/***********************************************************************

idCompileError

Causes the compiler to exit out of compiling the current function and
display an error message with line and file info.

***********************************************************************/

/* [EN] idCompileError: exception thrown by the script compiler/type system with a message; aborts compilation of the current function and prints file/line info. [RU] idCompileError: исключение компилятора/типов скрипта с сообщением; прерывает компиляцию текущей функции и печатает файл/строку. */
class idCompileError : public idException {
public:
	/* [EN] Constructor: forwards the error message to idException. [RU] Конструктор: передаёт текст ошибки в idException. @param text [EN] Error text / [RU] Текст ошибки */
	idCompileError( const char *text ) : idException( text ) {}
};

/***********************************************************************

idVarDef

Define the name, type, and location of variables, functions, and objects
defined in script.

***********************************************************************/

/* [EN] varEval_t: union describing where/how an idVarDef value is stored or evaluated: pointers for object/string/float/vector/function/int/byte/entity, or immediate fields virtualFunction (method index), jumpOffset, stackOffset (local variable stack offset), argSize (call args size), evalPtr (chained eval), ptrOffset (field offset). Compiler/VM interpretation depends on the variable's type. [RU] varEval_t: union, описывающий хранение/вычисление значения idVarDef: указатели на объект/строку/float/вектор/функцию/int/byte/сущность или непосредственные поля virtualFunction (индекс метода), jumpOffset, stackOffset (смещение локальной переменной), argSize (размер аргументов), evalPtr, ptrOffset (смещение поля). Интерпретация зависит от типа переменной. */
typedef union varEval_s {
	// [EN] Pointer to an idScriptObject* slot (object variable reference). / [RU] Указатель на слот idScriptObject* (ссылка на объект).
	idScriptObject			**objectPtrPtr;
	// [EN] Pointer to a string buffer for string variables/returns. / [RU] Указатель на буфер строки для строковых переменных/возвратов.
	char					*stringPtr;
	// [EN] Pointer to float storage for float variables. / [RU] Указатель на float для числовых переменных.
	float					*floatPtr;
	// [EN] Pointer to idVec3 storage for vector variables. / [RU] Указатель на idVec3 для векторных переменных.
	idVec3					*vectorPtr;
	// [EN] Pointer to function_t for function references. / [RU] Указатель на function_t для ссылок на функции.
	function_t				*functionPtr;
	// [EN] Pointer to int storage (bool/field offset/pointer/constant). / [RU] Указатель на int (bool/смещение поля/указатель/константа).
	int 					*intPtr;
	// [EN] Pointer to byte storage (entity numbers / raw bytes). / [RU] Указатель на байтовые данные (номера сущностей/сырые байты).
	byte					*bytePtr;
	// [EN] Pointer to the entity number storage (0-based +1 encoding). / [RU] Указатель на хранение номера сущности (кодирование entityNumber+1).
	int 					*entityNumberPtr;
	// [EN] Immediate virtual function index/offset (used by virtual call opcodes). / [RU] Непосредственный индекс/смещение виртуальной функции (опкоды виртуальных вызовов).
	int						virtualFunction;
	// [EN] Immediate jump offset relative to current instruction. / [RU] Непосредственное смещение перехода относительно инструкции.
	int						jumpOffset;
	// [EN] Stack offset (slots) where a local variable lives in the thread stack. / [RU] Смещение в стеке (слоты) для локальной переменной потока.
	int						stackOffset;		// offset in stack for local variables
	// [EN] Size of arguments passed to a function/event call. / [RU] Размер аргументов вызова функции/события.
	int						argSize;
	// [EN] Pointer to another varEval_t (chained/indirect evaluation). / [RU] Указатель на другой varEval_t (косвенное вычисление).
	varEval_s				*evalPtr;
	// [EN] Field offset inside an object/entity structure. / [RU] Смещение поля внутри объекта/сущности.
	int						ptrOffset;
} varEval_t;

class idVarDefName;

/*
====================
idVarDef
[EN] Definition of a script variable, constant, function or object: unique
     index (num), typed value/storage (varEval_t), owning scope (namespace,
     function or object), user count for constants, initialization kind and
     type/name links. Also contains methods to set function/object/value/string
     values, computes namespace depth and prints debug info. Every identifier
     in a compiled script resolves to an idVarDef; the VM reads/writes these
     definitions and constants to run game scripts.
[RU] Определение скриптовой переменной, константы, функции или объекта: индекс
     (num), типизированное значение/хранилище (varEval_t), область видимости
     (namespace, функция, объект), число использований для констант, вид
     инициализации и связи типа/имени. Методы задают функцию/объект/значение/строку,
     вычисляют глубину пространства имён и печатают отладочную информацию. Каждый
     идентификатор скрипта разрешается в idVarDef; ВМ читает/пишет эти определения
     и константы для исполнения логики игры.
====================
*/
class idVarDef {
	// [EN] idVarDefName is a friend: it maintains the per-name linked list of defs. / [RU] idVarDefName — дружественный класс: ведёт связный список def по имени.
	friend class idVarDefName;

public:
	// [EN] Unique index of this def in idProgram::varDefs (used by statements/code). / [RU] Уникальный индекс def в idProgram::varDefs (используется операторами/кодом).
	int						num;
	// [EN] Value or storage location of the def (interpretation depends on its type). / [RU] Значение или место хранения def (зависит от типа).
	varEval_t				value;
	// [EN] Original comment below: function, namespace, or object the var was defined in. / [RU] Оригинальный комментарий ниже: функция, namespace или объект, где определена переменная.
	idVarDef *				scope; 			// function, namespace, or object the var was defined in
	// [EN] Number of users if this def is a constant (for reference counting/freeing). / [RU] Число пользователей, если def — константа (для подсчёта/освобождения).
	int						numUsers;		// number of users if this is a constant

	/* [EN] initialized_t: def initialization kind — uninitialized (not set yet), initializedVariable (mutable global/local), initializedConstant (constant value), stackVariable (local variable stored on thread stack). [RU] initialized_t: вид инициализации def — uninitialized, initializedVariable (изменяемая переменная), initializedConstant (константа), stackVariable (локальная переменная в стеке потока). */
	typedef enum {
		uninitialized, initializedVariable, initializedConstant, stackVariable
	} initialized_t;

	// [EN] Initialization state of the def (see initialized_t). / [RU] Состояние инициализации def (см. initialized_t).
	initialized_t			initialized;

public:
	/* [EN] Constructor: creates a def with optional type pointer (default NULL), adds it to program varDefs and name list. [RU] Конструктор: создаёт def с необязательным типом (по умолчанию NULL), добавляет в varDefs и список имён. @param typeptr [EN] Variable type / [RU] Тип переменной */
							idVarDef( idTypeDef *typeptr = NULL );
	// [EN] Destructor: unlinks/removes the def from name lists and frees resources. / [RU] Деструктор: отвязывает/удаляет def из списков имён и освобождает ресурсы.
							~idVarDef();

	// [EN] Name: returns short identifier name of this def. / [RU] Name: возвращает имя идентификатора def. / @return [EN] Name / [RU] Имя
	const char *			Name( void ) const;
	// [EN] GlobalName: returns fully qualified name (with namespace/object scope). / [RU] GlobalName: возвращает полное имя (с пространством имён/объектом). / @return [EN] Qualified name / [RU] Полное имя
	const char *			GlobalName( void ) const;

	/* [EN] SetTypeDef: assigns the def's type descriptor (inline). [RU] SetTypeDef: задаёт описание типа def (inline). @param _type [EN] Type / [RU] Тип */
	void					SetTypeDef( idTypeDef *_type ) { typeDef = _type; }
	// [EN] TypeDef: returns the def's type descriptor pointer (inline). / [RU] TypeDef: возвращает описание типа def (inline). / @return [EN] Type pointer / [RU] Указатель типа
	idTypeDef *				TypeDef( void ) const { return typeDef; }
	// [EN] Type: returns value kind of the def's type or ev_void if none (inline). / [RU] Type: возвращает вид значения типа или ev_void (inline). / @return [EN] Kind / [RU] Вид
	etype_t					Type( void ) const { return ( typeDef != NULL ) ? typeDef->Type() : ev_void; }

	/* [EN] DepthOfScope: returns how many namespace levels this def is inside otherScope (0 if unrelated); used for name resolution priority. [RU] DepthOfScope: сколько уровней namespace от otherScope до этого def (0 если не связан); приоритет разрешения имён. @param otherScope [EN] Lookup scope / [RU] Область поиска @return [EN] Depth / [RU] Глубина */
	int						DepthOfScope( const idVarDef *otherScope ) const;

	/* [EN] SetFunction: marks def as function constant and stores function_t pointer. [RU] SetFunction: помечает def как константу-функцию и хранит function_t*. @param func [EN] Function / [RU] Функция */
	void					SetFunction( function_t *func );
	/* [EN] SetObject: stores script object pointer into the def's object slot (asserts object type). [RU] SetObject: записывает указатель скриптового объекта в слот def. @param object [EN] Script object / [RU] Скриптовый объект */
	void					SetObject( idScriptObject *object );
	/* [EN] SetValue: stores an eval_t value according to the def type, marking it constant or mutable variable. [RU] SetValue: сохраняет значение eval_t по типу def, помечая его константой или переменной. @param value [EN] Value / [RU] Значение @param constant [EN] Is constant / [RU] Константа */
	void					SetValue( const eval_t &value, bool constant );
	/* [EN] SetString: stores string into a string def's buffer, marking constant/mutable. [RU] SetString: записывает строку в буфер строкового def, помечая константу/переменную. @param string [EN] Text / [RU] Строка @param constant [EN] Is constant / [RU] Константа */
	void					SetString( const char *string, bool constant );

	// [EN] Original comment below: next var def with same name (linked list in idVarDefName). / [RU] Оригинальный комментарий ниже: следующий def с тем же именем (список в idVarDefName).
	idVarDef *				Next( void ) const { return next; }		// next var def with same name

	/* [EN] PrintInfo: prints human-readable debug info about this def (name, type, value, usage) for a given instruction pointer to file. [RU] PrintInfo: печатает отладочную информацию о def (имя, тип, значение, использование) для указанной инструкции в файл. @param file [EN] Output file / [RU] Файл @param instructionPointer [EN] Current IP / [RU] Текущий IP */
	void					PrintInfo( idFile *file, int instructionPointer ) const;

private:
	// [EN] Type descriptor pointer (private; accessed via SetTypeDef/TypeDef/Type). / [RU] Указатель на описание типа (private).
	idTypeDef *				typeDef;
	// [EN] Name entry containing this def and its name string. / [RU] Запись имени, содержащая этот def и строку имени.
	idVarDefName *			name;		// name of this var
	// [EN] Next def with the same name in the name chain (linked list). / [RU] Следующий def с тем же именем в цепочке имён.
	idVarDef *				next;		// next var with the same name
};

/***********************************************************************

  idVarDefName

***********************************************************************/

/* [EN] idVarDefName: name table entry for a script identifier; owns the name string and the head pointer of the linked list of defs with this name. Used by idProgram for fast idVarDef lookup during compilation. [RU] idVarDefName: запись таблицы имён скриптового идентификатора; хранит строку имени и начало связного списка def с этим именем. Используется idProgram для быстрого поиска idVarDef при компиляции. */
class idVarDefName {
public:
	// [EN] Constructor: initializes an empty name entry (defs = NULL). / [RU] Конструктор: пустая запись имени (defs = NULL).
							idVarDefName( void ) { defs = NULL; }
	/* [EN] Constructor(name): initializes entry with a name and empty def list. [RU] Конструктор(name): запись с указанным именем и пустым списком def. @param n [EN] Name / [RU] Имя */
							idVarDefName( const char *n ) { name = n; defs = NULL; }

	// [EN] Name: returns this entry's name string (inline). / [RU] Name: возвращает строку имени (inline). / @return [EN] Name / [RU] Имя
	const char *			Name( void ) const { return name; }
	// [EN] GetDefs: returns head of the linked list of defs with this name (inline). / [RU] GetDefs: возвращает начало списка def с этим именем (inline). / @return [EN] Head def / [RU] Первый def
	idVarDef *				GetDefs( void ) const { return defs; }

	/* [EN] AddDef: prepends a def to this name's linked list (updates def's name pointer). [RU] AddDef: добавляет def в начало списка имени. @param def [EN] Def to add / [RU] Добавляемый def */
	void					AddDef( idVarDef *def );
	/* [EN] RemoveDef: unlinks a def from this name's chain. [RU] RemoveDef: удаляет def из цепочки имени. @param def [EN] Def to remove / [RU] Удаляемый def */
	void					RemoveDef( idVarDef *def );

private:
	// [EN] Name string owned by this entry. / [RU] Строка имени этой записи.
	idStr					name;
	// [EN] Head pointer of the linked list of defs sharing this name. / [RU] Указатель на начало списка def с этим именем.
	idVarDef *				defs;
};

/***********************************************************************

  Variable and type defintions

***********************************************************************/

// [EN] Built-in script type descriptors (canonical idTypeDef objects) — void kind. / [RU] Встроенные описания типов скрипта — void.
extern	idTypeDef	type_void;
// [EN] Built-in type: script event function (ev_scriptevent). / [RU] Встроенный тип: функция-событие скрипта (ev_scriptevent).
extern	idTypeDef	type_scriptevent;
// [EN] Built-in type: namespace (ev_namespace). / [RU] Встроенный тип: пространство имён (ev_namespace).
extern	idTypeDef	type_namespace;
// [EN] Built-in type: string (ev_string, fixed buffer). / [RU] Встроенный тип: строка (ev_string, фиксированный буфер).
extern	idTypeDef	type_string;
// [EN] Built-in type: 32-bit float (ev_float). / [RU] Встроенный тип: 32-битный float (ev_float).
extern	idTypeDef	type_float;
// [EN] Built-in type: 3D vector idVec3 (ev_vector). / [RU] Встроенный тип: 3D-вектор idVec3 (ev_vector).
extern	idTypeDef	type_vector;
// [EN] Built-in type: entity number (ev_entity). / [RU] Встроенный тип: номер сущности (ev_entity).
extern	idTypeDef	type_entity;
// [EN] Built-in type: object field offset (ev_field). / [RU] Встроенный тип: смещение поля объекта (ev_field).
extern  idTypeDef	type_field;
// [EN] Built-in type: script function reference (ev_function). / [RU] Встроенный тип: ссылка на функцию (ev_function).
extern	idTypeDef	type_function;
// [EN] Built-in type: virtual function/method (ev_virtualfunction). / [RU] Встроенный тип: виртуальная функция/метод (ev_virtualfunction).
extern	idTypeDef	type_virtualfunction;
// [EN] Built-in type: pointer (ev_pointer). / [RU] Встроенный тип: указатель (ev_pointer).
extern  idTypeDef	type_pointer;
// [EN] Built-in type: script object/class instance (ev_object). / [RU] Встроенный тип: скриптовый объект/экземпляр класса (ev_object).
extern	idTypeDef	type_object;
// [EN] Built-in type: jump offset, used only for jump opcodes (original comment kept). / [RU] Встроенный тип: смещение перехода, только для опкодов переходов.
extern	idTypeDef	type_jumpoffset;	// only used for jump opcodes
// [EN] Built-in type: argument size, used only for function call/thread opcodes (original comment kept). / [RU] Встроенный тип: размер аргументов, только для вызовов/потоков.
extern	idTypeDef	type_argsize;		// only used for function call and thread opcodes
// [EN] Built-in type: boolean stored as int (ev_boolean). / [RU] Встроенный тип: булево значение как int (ev_boolean).
extern	idTypeDef	type_boolean;

// [EN] Built-in global def for type_void (void literals/dummy values). / [RU] Встроенный глобальный def для type_void.
extern	idVarDef	def_void;
// [EN] Built-in global def for type_scriptevent. / [RU] Встроенный глобальный def для type_scriptevent.
extern	idVarDef	def_scriptevent;
// [EN] Built-in global def for type_namespace (global scope root). / [RU] Встроенный глобальный def для type_namespace (корень области имён).
extern	idVarDef	def_namespace;
// [EN] Built-in global def for type_string. / [RU] Встроенный глобальный def для type_string.
extern	idVarDef	def_string;
// [EN] Built-in global def for type_float. / [RU] Встроенный глобальный def для type_float.
extern	idVarDef	def_float;
// [EN] Built-in global def for type_vector. / [RU] Встроенный глобальный def для type_vector.
extern	idVarDef	def_vector;
// [EN] Built-in global def for type_entity. / [RU] Встроенный глобальный def для type_entity.
extern	idVarDef	def_entity;
// [EN] Built-in global def for type_field. / [RU] Встроенный глобальный def для type_field.
extern	idVarDef	def_field;
// [EN] Built-in global def for type_function. / [RU] Встроенный глобальный def для type_function.
extern	idVarDef	def_function;
// [EN] Built-in global def for type_virtualfunction. / [RU] Встроенный глобальный def для type_virtualfunction.
extern	idVarDef	def_virtualfunction;
// [EN] Built-in global def for type_pointer. / [RU] Встроенный глобальный def для type_pointer.
extern	idVarDef	def_pointer;
// [EN] Built-in global def for type_object. / [RU] Встроенный глобальный def для type_object.
extern	idVarDef	def_object;
// [EN] Built-in global def for type_jumpoffset (jump opcodes only). / [RU] Встроенный глобальный def для type_jumpoffset (только переходы).
extern	idVarDef	def_jumpoffset;		// only used for jump opcodes
// [EN] Built-in global def for type_argsize (call/thread opcodes only). / [RU] Встроенный глобальный def для type_argsize (вызовы/потоки).
extern	idVarDef	def_argsize;		// only used for function call and thread opcodes
// [EN] Built-in global def for type_boolean. / [RU] Встроенный глобальный def для type_boolean.
extern	idVarDef	def_boolean;

/* [EN] statement_t: one compiled script instruction/bytecode: 16-bit opcode op, up to three idVarDef operands a/b/c (constants/variables/results, NULL allowed), source line number and source file index (ushort) for error messages. Executed sequentially by script threads; original comment says about 18 bytes. [RU] statement_t: одна скомпилированная инструкция скрипта: 16-битный опкод op, до трёх операндов idVarDef a/b/c, номер строки и индекс файла (ushort) для ошибок. Исполняется потоками скриптов последовательно; в оригинале ~18 байт. */
typedef struct statement_s {
	// [EN] 16-bit instruction opcode (operation to perform). / [RU] 16-битный опкод инструкции.
	unsigned short	op;
	// [EN] First operand def (or NULL). / [RU] Первый операнд-операнд def (или NULL).
	idVarDef		*a;
	// [EN] Second operand def (or NULL). / [RU] Второй операнд (или NULL).
	idVarDef		*b;
	// [EN] Third operand/result def (or NULL). / [RU] Третий операнд/результат (или NULL).
	idVarDef		*c;
	// [EN] Source line number for runtime error/stack dump reporting. / [RU] Номер строки исходника для ошибок/дампов.
	unsigned short	linenumber;
	// [EN] Source file index into idProgram::fileList. / [RU] Индекс исходного файла в idProgram::fileList.
	unsigned short	file;
} statement_t;

/***********************************************************************

idProgram

Handles compiling and storage of script data.  Multiple idProgram objects
would represent seperate programs with no knowledge of each other.  Scripts
meant to access shared data and functions should all be compiled by a
single idProgram.

***********************************************************************/

/*
====================
idProgram
[EN] The script program: owns all compiled data — source file names, global
     variable memory and defaults, functions, statements (bytecode), types,
     name/def tables and hash, system namespace def and return defs. Compiles
     text/files/functions, allocates types/defs/functions/statements, resolves
     names, finds functions/entities, disassembles bytecode, checks memory/
     compile stats, saves/restores program state, computes MD4 checksum to
     detect changed script code in old savegames, restarts variables/threads
     and returns values from scripts to C++. This is the heart of all .script
     behavior: doors, scripted sequences, monster AI, GUI, objectives, etc.
[RU] Скриптовая программа: владеет всеми скомпилированными данными — именами
     исходных файлов, памятью глобальных переменных и значениями по умолчанию,
     функциями, операторами (байткодом), типами, таблицами имён/def и хэшем,
     системным namespace и def возврата. Компилирует текст/файлы/функции, выделяет
     типы/def/функции/операторы, разрешает имена, ищет функции/сущности,
     дизассемблирует байткод, считает статистику, сохраняет/восстанавливает
     программу, вычисляет MD4-контрольную сумму для обнаружения изменений кода
     в старых сохранениях, перезапускает переменные/потоки и возвращает значения
     из скриптов в C++. Сердце всего поведения .script: двери, скриптовые сцены,
     AI монстров, GUI, цели и т.п.
====================
*/
class idProgram {
private:
	// [EN] list of source filenames included/compiled in this program. / [RU] Список имён исходных файлов программы.
	idStrList									fileList;
	// [EN] Name of the file currently being compiled (for error messages). / [RU] Имя текущего компилируемого файла (для ошибок).
	idStr 										filename;
	// [EN] Index of the current file in fileList. / [RU] Индекс текущего файла в fileList.
	int											filenum;

	// [EN] Number of bytes currently allocated in variables[] for global variables. / [RU] Текущее число занятых байт в variables[] под глобальные переменные.
	int											numVariables;
	// [EN] Static global variable memory block (MAX_GLOBALS bytes) storing all global values. / [RU] Статический блок памяти глобальных переменных (MAX_GLOBALS байт).
	byte										variables[ MAX_GLOBALS ];
	// [EN] Initial values of global variables used by Restart to reset script state. / [RU] Начальные значения глобальных переменных для сброса в Restart.
	idStaticList<byte,MAX_GLOBALS>				variableDefaults;
	// [EN] Static list of compiled function_t records (max MAX_FUNCS). / [RU] Статический список функций function_t (до MAX_FUNCS).
	idStaticList<function_t,MAX_FUNCS>			functions;
	// [EN] Static bytecode buffer: statement_t instructions (max MAX_STATEMENTS). / [RU] Статический буфер байткода: инструкции statement_t (до MAX_STATEMENTS).
	idStaticList<statement_t,MAX_STATEMENTS>	statements;
	// [EN] Dynamic list of owned idTypeDef type descriptors. / [RU] Динамический список описаний типов idTypeDef.
	idList<idTypeDef *>							types;
	// [EN] List of name entries (idVarDefName) for all script identifiers. / [RU] Список записей имён (idVarDefName) всех идентификаторов.
	idList<idVarDefName *>						varDefNames;
	// [EN] Hash index over varDefNames for fast lookup by name. / [RU] Хэш-индекс по varDefNames для быстрого поиска по имени.
	idHashIndex									varDefNameHash;
	// [EN] List of all idVarDef definitions; index equals def->num. / [RU] Список всех определений idVarDef; индекс равен def->num.
	idList<idVarDef *>							varDefs;

	// [EN] System namespace def (root scope where built-ins and globals live). / [RU] Def системного namespace (корень, где лежат встроенные элементы и глобалы).
	idVarDef									*sysDef;

	// [EN] Saved count of functions after initial startup (used by Restart to trim dynamic additions). / [RU] Сохранённое число функций после старта (Restart обрезает добавленные позже).
	int											top_functions;
	// [EN] Saved count of statements after initial startup (trim point for Restart). / [RU] Сохранённое число операторов после старта (точка обрезки в Restart).
	int											top_statements;
	// [EN] Saved count of types after initial startup (trim point for Restart). / [RU] Сохранённое число типов после старта (точка обрезки в Restart).
	int											top_types;
	// [EN] Saved count of varDefs after initial startup (trim point for Restart). / [RU] Сохранённое число def после старта (точка обрезки в Restart).
	int											top_defs;
	// [EN] Saved count of files after initial startup (trim point for Restart). / [RU] Сохранённое число файлов после старта (точка обрезки в Restart).
	int											top_files;

	// [EN] CompileStats: prints compile memory/limits statistics (functions/statements/variables usage) for developers. / [RU] CompileStats: печатает статистику памяти/лимитов компиляции (функции/операторы/переменные).
	void										CompileStats( void );

public:
	// [EN] Return def for integer/float/vector/entity return values from script to C++. / [RU] Def возврата целых/float/векторных/сущностных значений из скрипта в C++.
	idVarDef									*returnDef;
	// [EN] Return def for string return values (fixed MAX_STRING_LEN buffer). / [RU] Def возврата строковых значений (буфер MAX_STRING_LEN).
	idVarDef									*returnStringDef;

	// [EN] Constructor: initializes program tables and built-in types/defs. / [RU] Конструктор: инициализирует таблицы программы и встроенные типы/def.
												idProgram();
	// [EN] Destructor: frees all compiled data (types, defs, functions, statements, files). / [RU] Деструктор: освобождает все данные программы (типы, def, функции, операторы, файлы).
												~idProgram();

	// save games
	/* [EN] Save: serializes script program state (globals, objects, defs/functions/statements, file list) into the savegame. [RU] Save: сохраняет состояние скриптовой программы (глобалы, объекты, def/функции/операторы, файлы) в сохранение. @param savefile [EN] Save file / [RU] Файл сохранения */
	void										Save( idSaveGame *savefile ) const;
	/* [EN] Restore: restores program state from savegame; returns false if checksum/program mismatch or data invalid. [RU] Restore: восстанавливает состояние программы из сохранения; false при несовпадении контрольной суммы/ошибке. @param savefile [EN] Save file / [RU] Файл сохранения @return [EN] True on success / [RU] true при успехе */
	bool										Restore( idRestoreGame *savefile );
	// [EN] CalculateChecksum: computes MD4 checksum over compiled statements (using var nums) to detect script changes between savegames. / [RU] CalculateChecksum: вычисляет MD4-контрольную сумму по скомпилированным операторам (по номерам переменных) для обнаружения изменений скрипта между сохранениями.
	int											CalculateChecksum( void ) const;		// Used to insure program code has not
	// [EN] (Original comment continued): used to ensure program code has not changed between savegames. / [RU] (Продолжение оригинального комментария): код программы не менялся между сохранениями.
																						//    changed between savegames

	/* [EN] Startup: compiles the default script file and records top_* counts used by Restart. [RU] Startup: компилирует стартовый скрипт и запоминает top_* для Restart. @param defaultScript [EN] Default script file / [RU] Стартовый скрипт */
	void										Startup( const char *defaultScript );
	// [EN] Restart: restarts script threads, frees types/defs added after startup and resets globals to defaults. / [RU] Restart: перезапускает потоки скриптов, удаляет добавленные после старта типы/def и сбрасывает глобалы.
	void										Restart( void );
	/* [EN] CompileText: compiles script text from a named source (console flag controls error reporting); false on failure. [RU] CompileText: компилирует текст скрипта как файл-источник; false при ошибке. @param source [EN] Source name / [RU] Имя источника @param text [EN] Script text / [RU] Текст @param console [EN] Console compilation / [RU] Из консоли @return [EN] True on success / [RU] true при успехе */
	bool										CompileText( const char *source, const char *text, bool console );
	/* [EN] CompileFunction: compiles a single function body text under functionName; returns function pointer or NULL. [RU] CompileFunction: компилирует одну функцию из текста под именем functionName; указатель функции или NULL. @param functionName [EN] Function name / [RU] Имя функции @param text [EN] Body text / [RU] Текст @return [EN] Function pointer or NULL / [RU] Указатель или NULL */
	const function_t							*CompileFunction( const char *functionName, const char *text );
	/* [EN] CompileFile: loads and compiles one script file into the program (errors abort with exception). [RU] CompileFile: загружает и компилирует скриптовый файл в программу. @param filename [EN] Script file / [RU] Файл скрипта */
	void										CompileFile( const char *filename );
	// [EN] BeginCompilation: resets compiler state before compiling a source unit (file/def tables/statements). / [RU] BeginCompilation: подготавливает состояние компилятора перед компиляцией исходника.
	void										BeginCompilation( void );
	// [EN] FinishCompilation: finalizes compilation, checks/wraps up symbol/type data and optional stats. / [RU] FinishCompilation: завершает компиляцию, проверяет/фиксирует символы/типы.
	void										FinishCompilation( void );
	/* [EN] DisassembleStatement: writes human-readable disassembly of one instruction at instructionPointer to file. [RU] DisassembleStatement: пишет читаемый дизассемблер одной инструкции по instructionPointer в файл. @param file [EN] Output file / [RU] Файл @param instructionPointer [EN] Statement index / [RU] Индекс инструкции */
	void										DisassembleStatement( idFile *file, int instructionPointer ) const;
	// [EN] Disassemble: dumps disassembly of all compiled functions/statements (developer debugging). / [RU] Disassemble: выводит дизассемблер всех функций/операторов (отладка).
	void										Disassemble( void ) const;
	// [EN] FreeData: frees all compiled data and resets program to empty state. / [RU] FreeData: освобождает все данные программы и сбрасывает её.
	void										FreeData( void );

	/* [EN] GetFilename: returns source filename string by file index (inline). [RU] GetFilename: возвращает имя файла-источника по индексу (inline). @param num [EN] File index / [RU] Индекс @return [EN] Filename / [RU] Имя */
	const char									*GetFilename( int num );
	/* [EN] GetFilenum: returns/adds file index for a source name in fileList. [RU] GetFilenum: возвращает/добавляет индекс файла по имени в fileList. @param name [EN] Filename / [RU] Имя файла @return [EN] Index / [RU] Индекс */
	int											GetFilenum( const char *name );
	/* [EN] GetLineNumberForStatement: returns source line number of a statement index (inline). [RU] GetLineNumberForStatement: номер строки исходника для индекса оператора (inline). @param index [EN] Statement index / [RU] Индекс @return [EN] Line / [RU] Строка */
	int											GetLineNumberForStatement( int index );
	/* [EN] GetFilenameForStatement: returns source filename of a statement index (inline). [RU] GetFilenameForStatement: имя исходного файла для индекса оператора (inline). @param index [EN] Statement index / [RU] Индекс @return [EN] Filename / [RU] Имя файла */
	const char									*GetFilenameForStatement( int index );

	/* [EN] AllocType(copy): allocates a copy of an existing idTypeDef in the types list and returns pointer. [RU] AllocType(copy): выделяет копию idTypeDef в списке типов и возвращает указатель. @param type [EN] Type to copy / [RU] Копируемый тип @return [EN] Allocated type / [RU] Новый тип */
	idTypeDef									*AllocType( idTypeDef &type );
	/* [EN] AllocType(params): constructs and allocates a new type from kind/def/name/size/aux. [RU] AllocType(params): создаёт и выделяет новый тип по виду/def/имени/размеру/aux. @param etype [EN] Kind / [RU] Вид @param edef [EN] Def / [RU] Def @param ename [EN] Name / [RU] Имя @param esize [EN] Size / [RU] Размер @param aux [EN] Aux type / [RU] Aux @return [EN] New type pointer / [RU] Указатель типа */
	idTypeDef									*AllocType( etype_t etype, idVarDef *edef, const char *ename, int esize, idTypeDef *aux );
	/* [EN] GetType: returns existing matching type from types list or allocates it if allocate=true. [RU] GetType: возвращает существующий тип из списка или выделяет при allocate=true. @param type [EN] Type template / [RU] Шаблон типа @param allocate [EN] Allocate if missing / [RU] Выделить при отсутствии @return [EN] Type pointer / [RU] Указатель типа */
	idTypeDef									*GetType( idTypeDef &type, bool allocate );
	/* [EN] FindType: finds type by name in types list (or NULL). [RU] FindType: ищет тип по имени в списке (или NULL). @param name [EN] Type name / [RU] Имя типа @return [EN] Type pointer or NULL / [RU] Указатель или NULL */
	idTypeDef									*FindType( const char *name );

	/* [EN] AllocDef: creates a new idVarDef with type/name/scope in varDefs and name tables, optional constant; returns pointer. [RU] AllocDef: создаёт новый idVarDef (тип/имя/область) в varDefs и таблицах имён, при необходимости константу. @param type [EN] Type / [RU] Тип @param name [EN] Name / [RU] Имя @param scope [EN] Scope / [RU] Область @param constant [EN] Constant flag / [RU] Константа @return [EN] Def pointer / [RU] Указатель def */
	idVarDef									*AllocDef( idTypeDef *type, const char *name, idVarDef *scope, bool constant );
	/* [EN] GetDef: resolves a name of a given type within scope (namespaces/functions/objects) by minimal namespace depth; throws idCompileError on type mismatch. [RU] GetDef: находит def по имени/типу в области vis (namespace/функция/объект) с минимальной глубиной; ошибка при несовпадении типа. @param type [EN] Expected type / [RU] Ожидаемый тип @param name [EN] Name / [RU] Имя @param scope [EN] Scope / [RU] Область @return [EN] Def pointer or NULL / [RU] Def или NULL */
	idVarDef									*GetDef( const idTypeDef *type, const char *name, const idVarDef *scope ) const;
	/* [EN] FreeDef: removes a def (and its vector components _x/_y/_z) from tables and deletes it, renumbering remaining defs. [RU] FreeDef: удаляет def (и компоненты вектора _x/_y/_z) из таблиц, пересчитывает номера. @param d [EN] Def to free / [RU] Def @param scope [EN] Scope / [RU] Область */
	void										FreeDef( idVarDef *d, const idVarDef *scope );
	/* [EN] FindFreeResultDef: reuses an existing temporary result def of the same type/scope with extra users, or allocates a new one. [RU] FindFreeResultDef: переиспользует временный def результата того же типа/области или выделяет новый. @param type [EN] Result type / [RU] Тип @param name [EN] Name / [RU] Имя @param scope [EN] Scope / [RU] Область @param a [EN] Operand A to skip / [RU] Операнд A @param b [EN] Operand B to skip / [RU] Операнд B @return [EN] Def pointer / [RU] Def */
	idVarDef									*FindFreeResultDef( idTypeDef *type, const char *name, idVarDef *scope, const idVarDef *a, const idVarDef *b );
	/* [EN] GetDefList: returns head of the linked list of defs with the given name (NULL if none). [RU] GetDefList: возвращает начало списка def с данным именем (NULL если нет). @param name [EN] Name / [RU] Имя @return [EN] Head def or NULL / [RU] Def или NULL */
	idVarDef									*GetDefList( const char *name ) const;
	/* [EN] AddDefToNameList: registers a def under name in varDefNames (creating entry if needed) and hash index. [RU] AddDefToNameList: регистрирует def под именем name в varDefNames и хэше. @param def [EN] Def / [RU] Def @param name [EN] Name / [RU] Имя */
	void										AddDefToNameList( idVarDef *def, const char *name );

	/* [EN] FindFunction(name): finds compiled function by name (full namespace if not global); returns NULL if not found. [RU] FindFunction(name): ищет функцию по имени (полное имя если не глобальная); NULL если нет. @param name [EN] Function name / [RU] Имя @return [EN] Function pointer or NULL / [RU] Указатель или NULL */
	function_t									*FindFunction( const char *name ) const;						// returns NULL if function not found
	/* [EN] FindFunction(name, type): finds function matching name and function type/signature (superclass/virtual resolution). [RU] FindFunction(name, type): ищет функцию по имени и типу/сигнатуре. @param name [EN] Name / [RU] Имя @param type [EN] Function type / [RU] Тип функции @return [EN] Function pointer or NULL / [RU] Указатель или NULL */
	function_t									*FindFunction( const char *name, const idTypeDef *type ) const;	// returns NULL if function not found
	/* [EN] AllocFunction: allocates an idProgram function_t entry associated with def and returns reference. [RU] AllocFunction: выделяет запись function_t, связанную с def, и возвращает ссылку. @param def [EN] Function def / [RU] Def функции @return [EN] Function reference / [RU] Ссылка на функцию */
	function_t									&AllocFunction( idVarDef *def );
	/* [EN] GetFunction: returns function_t pointer by its index (inline). [RU] GetFunction: указатель function_t по индексу (inline). @param index [EN] Function index / [RU] Индекс @return [EN] Function pointer / [RU] Указатель */
	function_t									*GetFunction( int index );
	/* [EN] GetFunctionIndex: returns index of a function pointer within functions[] (inline pointer arithmetic). [RU] GetFunctionIndex: индекс указателя функции в functions[] (inline). @param func [EN] Function pointer / [RU] Указатель @return [EN] Index / [RU] Индекс */
	int											GetFunctionIndex( const function_t *func );

	/* [EN] SetEntity: binds a script entity variable '$name' to idEntity* or NULL (stores entityNumber+1 in def value). [RU] SetEntity: привязывает скриптовую переменную сущности '$name' к idEntity* или NULL. @param name [EN] Entity name / [RU] Имя сущности @param ent [EN] Entity or NULL / [RU] Сущность или NULL */
	void										SetEntity( const char *name, idEntity *ent );

	/* [EN] AllocStatement: returns pointer to a new zeroed statement slot; throws compile error when MAX_STATEMENTS exceeded. [RU] AllocStatement: новый слот инструкции; исключение при превышении MAX_STATEMENTS. @return [EN] New statement / [RU] Новая инструкция */
	statement_t									*AllocStatement( void );
	/* [EN] GetStatement: returns reference to statement by index (inline). [RU] GetStatement: ссылка на инструкцию по индексу (inline). @param index [EN] Index / [RU] Индекс @return [EN] Statement reference / [RU] Ссылка */
	statement_t									&GetStatement( int index );
	// [EN] NumStatements: returns current number of compiled statements (inline). / [RU] NumStatements: текущее число скомпилированных инструкций (inline). / @return [EN] Count / [RU] Число
	int											NumStatements( void ) { return statements.Num(); }

	/* [EN] GetReturnedInteger: reads integer value returned by the last script/event call from returnDef (inline). [RU] GetReturnedInteger: читает целочисленный результат последнего скриптового вызова из returnDef (inline). @return [EN] Returned int / [RU] Результат */
	int 										GetReturnedInteger( void );

	/* [EN] ReturnFloat: stores float return value into returnDef for script callers (inline). [RU] ReturnFloat: записывает float-результат в returnDef для скрипта (inline). @param value [EN] Value / [RU] Значение */
	void										ReturnFloat( float value );
	/* [EN] ReturnInteger: stores int return value into returnDef for script callers (inline). [RU] ReturnInteger: записывает int-результат в returnDef (inline). @param value [EN] Value / [RU] Значение */
	void										ReturnInteger( int value );
	/* [EN] ReturnVector: stores idVec3 return value into returnDef for script callers (inline). [RU] ReturnVector: записывает векторный результат в returnDef (inline). @param vec [EN] Vector / [RU] Вектор */
	void										ReturnVector( idVec3 const &vec );
	/* [EN] ReturnString: copies return string into returnStringDef buffer (MAX_STRING_LEN) for script callers (inline). [RU] ReturnString: копирует строковый результат в буфер returnStringDef (MAX_STRING_LEN) (inline). @param string [EN] Text / [RU] Строка */
	void										ReturnString( const char *string );
	/* [EN] ReturnEntity: stores entity return value as entityNumber+1 (0 for NULL) into returnDef for script callers. [RU] ReturnEntity: записывает сущность как entityNumber+1 (0 для NULL) в returnDef. @param ent [EN] Entity or NULL / [RU] Сущность или NULL */
	void										ReturnEntity( idEntity *ent );

	// [EN] NumFilenames: returns number of source files registered in fileList (inline). / [RU] NumFilenames: число зарегистрированных исходных файлов (inline). / @return [EN] Count / [RU] Число
	int											NumFilenames( void ) { return fileList.Num( ); }
};

/*
================
idProgram::GetStatement
================
*/
// [EN] Inline GetStatement: returns statements[index] reference; no bounds check. / [RU] Inline GetStatement: возвращает ссылку statements[index] без проверки границ.
ID_INLINE statement_t &idProgram::GetStatement( int index ) {
	// [EN] Direct reference to the statement_t instruction. / [RU] Прямая ссылка на инструкцию statement_t.
	return statements[ index ];
}

/*
================
idProgram::GetFunction
================
*/
// [EN] Inline GetFunction: returns &functions[index] pointer; no bounds check. / [RU] Inline GetFunction: возвращает &functions[index] без проверки границ.
ID_INLINE function_t *idProgram::GetFunction( int index ) {
	// [EN] Address of the function_t entry in the static functions list. / [RU] Адрес записи function_t в статическом списке.
	return &functions[ index ];
}

/*
================
idProgram::GetFunctionIndex
================
*/
// [EN] Inline GetFunctionIndex: converts function pointer to index by pointer subtraction from functions[0]. / [RU] Inline GetFunctionIndex: вычисляет индекс функции вычитанием указателя из functions[0].
ID_INLINE int idProgram::GetFunctionIndex( const function_t *func ) {
	// [EN] Index of the function within the contiguous functions list. / [RU] Индекс функции в непрерывном списке functions.
	return func - &functions[0];
}

/*
================
idProgram::GetReturnedInteger
================
*/
// [EN] Inline GetReturnedInteger: reads the int stored through returnDef pointer (result of last script event). / [RU] Inline GetReturnedInteger: читает int через указатель returnDef (результат последнего события).
ID_INLINE int idProgram::GetReturnedInteger( void ) {
	// [EN] Dereference the return def's int pointer. / [RU] Разыменование int-указателя returnDef.
	return *returnDef->value.intPtr;
}

/*
================
idProgram::ReturnFloat
================
*/
// [EN] Inline ReturnFloat: writes float return value for script caller. / [RU] Inline ReturnFloat: записывает float-результат для скрипта.
ID_INLINE void idProgram::ReturnFloat( float value ) {
	// [EN] Store the value in returnDef's float slot. / [RU] Запись значения в float-слот returnDef.
	*returnDef->value.floatPtr = value;
}

/*
================
idProgram::ReturnInteger
================
*/
// [EN] Inline ReturnInteger: writes integer return value for script caller. / [RU] Inline ReturnInteger: записывает целый результат.
ID_INLINE void idProgram::ReturnInteger( int value ) {
	// [EN] Store the value in returnDef's int slot. / [RU] Запись значения в int-слот returnDef.
	*returnDef->value.intPtr = value;
}

/*
================
idProgram::ReturnVector
================
*/
// [EN] Inline ReturnVector: writes idVec3 return value for script caller. / [RU] Inline ReturnVector: записывает векторный результат.
ID_INLINE void idProgram::ReturnVector( idVec3 const &vec ) {
	// [EN] Copy the vector into returnDef's vector slot. / [RU] Копирование вектора в vector-слот returnDef.
	*returnDef->value.vectorPtr = vec;
}

/*
================
idProgram::ReturnString
================
*/
// [EN] Inline ReturnString: copies a bounded string (MAX_STRING_LEN) into returnStringDef buffer. / [RU] Inline ReturnString: копирует строку (до MAX_STRING_LEN) в буфер returnStringDef.
ID_INLINE void idProgram::ReturnString( const char *string ) {
	// [EN] Copy with length limit to avoid buffer overflow. / [RU] Копирование с ограничением длины во избежание переполнения.
	idStr::Copynz( returnStringDef->value.stringPtr, string, MAX_STRING_LEN );
}

/*
================
idProgram::GetFilename
================
*/
// [EN] Inline GetFilename: returns fileList[num] filename string. / [RU] Inline GetFilename: возвращает имя файла fileList[num].
ID_INLINE const char *idProgram::GetFilename( int num ) {
	// [EN] Index into the source file list. / [RU] Индекс в списке исходных файлов.
	return fileList[ num ];
}

/*
================
idProgram::GetLineNumberForStatement
================
*/
// [EN] Inline GetLineNumberForStatement: returns source line stored in statements[index]. / [RU] Inline GetLineNumberForStatement: возвращает номер строки из statements[index].
ID_INLINE int idProgram::GetLineNumberForStatement( int index ) {
	// [EN] Line number field of the statement. / [RU] Поле номера строки инструкции.
	return statements[ index ].linenumber;
}

/*
================
idProgram::GetFilenameForStatement
================
*/
// [EN] Inline GetFilenameForStatement: returns filename of the statement's source file. / [RU] Inline GetFilenameForStatement: возвращает имя файла инструкции.
ID_INLINE const char *idProgram::GetFilenameForStatement( int index ) {
	// [EN] Resolve file index field through GetFilename. / [RU] Разрешение индекса файла через GetFilename.
	return GetFilename( statements[ index ].file );
}

// [EN] End of the script program header include guard. / [RU] Конец стража включения заголовка скриптовой программы.
#endif /* !__SCRIPT_PROGRAM_H__ */
