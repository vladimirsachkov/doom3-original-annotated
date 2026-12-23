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
[EN] File overview (Script_Compiler.h): compiler for Doom 3's scripting language
     (map/entity/weapon scripts). Translates script text into bytecode opcodes and
     variable/function tables. Compiled scripts later run in idInterpreter and
     control doors, monsters, triggers, cutscenes and other gameplay events.
[RU] Обзор файла (Script_Compiler.h): компилятор скриптового языка Doom 3
     (скрипты карт/сущностей/оружия). Переводит текст скрипта в байт-код и таблицы
     переменных/функций. Скомпилированные скрипты исполняет idInterpreter; они
     управляют дверями, монстрами, триггерами, катсценами и другими событиями игры.
=============================================================================
*/
#ifndef __SCRIPT_COMPILER_H__
#define __SCRIPT_COMPILER_H__

// [EN] Special variable name used by the compiler to hold a function's result/return value. / [RU] Специальное имя переменной, используемое компилятором для результата/возвращаемого значения функции.
const char * const RESULT_STRING = "<RESULT>";

/*
====================
opcode_s / opcode_t
[EN] Description of one script operator/opcode: source name, instruction name,
     precedence, associativity and operand type definitions (type_a/type_b/type_c).
     Drives parsing/type-checking and bytecode emission for script expressions.
[RU] Описание одного оператора/опкода скрипта: исходное имя, имя инструкции,
     приоритет, ассоциативность и типы операндов (type_a/type_b/type_c). Управляет
     разбором/проверкой типов и генерацией байт-кода выражений скрипта.
====================
*/
typedef struct opcode_s {
	// [EN] Operator token in script source (e.g. "+", "==", "<"); matched by parser. / [RU] Токен оператора в исходнике скрипта (например, "+", "==", "<"); сопоставляется парсером.
	char		*name;
	// [EN] Opcode/instruction name (e.g. "ADD_F") or internal operator label used in compiler output. / [RU] Имя опкода/инструкции (например, "ADD_F") или внутренняя метка оператора в выводе компилятора.
	char		*opname;
	// [EN] Operator precedence: higher priority binds tighter in expression parsing. / [RU] Приоритет оператора: больший приоритет связывает операнды сильнее при разборе выражений.
	int			priority;
	// [EN] True for right-to-left associative operators (e.g. assignment); controls parsing order. / [RU] true для правоассоциативных операторов (например, присваивание); задаёт порядок разбора.
	bool		rightAssociative;
	// [EN] Type definition of left operand (type_a) for type checking/result type. / [RU] Описание типа левого операнда (type_a) для проверки типов/типа результата.
	idVarDef	*type_a;
	// [EN] Type definition of right operand (type_b) for type checking/result type. / [RU] Описание типа правого операнда (type_b) для проверки типов/типа результата.
	idVarDef	*type_b;
	// [EN] Result type definition (type_c) produced by the operator. / [RU] Описание типа результата (type_c), получаемого оператором.
	idVarDef	*type_c;
} opcode_t;

// [EN] Legacy note: OP_PUSH_OBJ / OP_PUSH_OBJENT opcodes are no longer needed in this compiler. / [RU] Заметка: опкоды OP_PUSH_OBJ / OP_PUSH_OBJENT больше не нужны в этом компиляторе.
// These opcodes are no longer necessary:
// OP_PUSH_OBJ:
// OP_PUSH_OBJENT:

/*
====================
Script bytecode opcodes
[EN] All instructions emitted by the script compiler and executed by idInterpreter.
     Naming convention: OP_*_F (float), _V (vector), _S (string), _ENT (entity),
     _OBJ (script object), _BOOL (boolean); sufs FTO S/FTOS, BTOS, VTOS convert types;
     U* are unary/unsigned operators; STORE* assign to variables, STOREP* assign through
     pointers; CALL/THREAD/OBJTHREAD call functions/threads; IF/IFNOT/GOTO/BREAK/CONTINUE
     control flow; NOT/NEG negate; PUSH* push values; AND/OR/BITAND/BITOR combine booleans/ints;
     OP_RETURN ends a function; NUM_OPCODES is the instruction count marker (not executed).
[RU] Все инструкции, генерируемые компилятором и исполняемые idInterpreter. Соглашение
     об именах: OP_*_F (float), _V (вектор), _S (строка), _ENT (сущность), _OBJ (скриптовый
     объект), _BOOL (логический); суффиксы FTOS/BTOS/VTOS конвертируют типы; U* —
     унарные операции; STORE* пишут в переменные, STOREP* — через указатели; CALL/THREAD/
     OBJTHREAD вызывают функции/потоки; IF/IFNOT/GOTO/BREAK/CONTINUE управляют потоком;
     NOT/NEG отрицают; PUSH* кладут значения в стек; AND/OR/BITAND/BITOR комбинируют
     логику/биты; OP_RETURN завершает функцию; NUM_OPCODES — счётчик (не исполняется).
     Арифметика: INC/DEC/MUL/DIV/MOD/ADD/SUB; сравнения: EQ/NE/LE/GE/LT/GT; приведение
     типов: INT_F, INDIRECT*; доступ к событиям/объектам: EVENTCALL/OBJECTCALL/SYSCALL.
====================
*/
enum {
	OP_RETURN,

	OP_UINC_F,
	OP_UINCP_F,
	OP_UDEC_F,
	OP_UDECP_F,
	OP_COMP_F,

	OP_MUL_F,
	OP_MUL_V,
	OP_MUL_FV,
	OP_MUL_VF,
	OP_DIV_F,
	OP_MOD_F,
	OP_ADD_F,
	OP_ADD_V,
	OP_ADD_S,
	OP_ADD_FS,
	OP_ADD_SF,
	OP_ADD_VS,
	OP_ADD_SV,
	OP_SUB_F,
	OP_SUB_V,

	OP_EQ_F,
	OP_EQ_V,
	OP_EQ_S,
	OP_EQ_E,
	OP_EQ_EO,
	OP_EQ_OE,
	OP_EQ_OO,

	OP_NE_F,
	OP_NE_V,
	OP_NE_S,
	OP_NE_E,
	OP_NE_EO,
	OP_NE_OE,
	OP_NE_OO,

	OP_LE,
	OP_GE,
	OP_LT,
	OP_GT,

	OP_INDIRECT_F,
	OP_INDIRECT_V,
	OP_INDIRECT_S,
	OP_INDIRECT_ENT,
	OP_INDIRECT_BOOL,
	OP_INDIRECT_OBJ,

	OP_ADDRESS,

	OP_EVENTCALL,
	OP_OBJECTCALL,
	OP_SYSCALL,

	OP_STORE_F,
	OP_STORE_V,
	OP_STORE_S,
	OP_STORE_ENT,
	OP_STORE_BOOL,
	OP_STORE_OBJENT,
	OP_STORE_OBJ,
	OP_STORE_ENTOBJ,

	OP_STORE_FTOS,
	OP_STORE_BTOS,
	OP_STORE_VTOS,
	OP_STORE_FTOBOOL,
	OP_STORE_BOOLTOF,

	OP_STOREP_F,
	OP_STOREP_V,
	OP_STOREP_S,
	OP_STOREP_ENT,
	OP_STOREP_FLD,
	OP_STOREP_BOOL,
	OP_STOREP_OBJ,
	OP_STOREP_OBJENT,

	OP_STOREP_FTOS,
	OP_STOREP_BTOS,
	OP_STOREP_VTOS,
	OP_STOREP_FTOBOOL,
	OP_STOREP_BOOLTOF,

	OP_UMUL_F,
	OP_UMUL_V,
	OP_UDIV_F,
	OP_UDIV_V,
	OP_UMOD_F,
	OP_UADD_F,
	OP_UADD_V,
	OP_USUB_F,
	OP_USUB_V,
	OP_UAND_F,
	OP_UOR_F,

	OP_NOT_BOOL,
	OP_NOT_F,
	OP_NOT_V,
	OP_NOT_S,
	OP_NOT_ENT,

	OP_NEG_F,
	OP_NEG_V,

	OP_INT_F,
	OP_IF,
	OP_IFNOT,

	OP_CALL,
	OP_THREAD,
	OP_OBJTHREAD,

	OP_PUSH_F,
	OP_PUSH_V,
	OP_PUSH_S,
	OP_PUSH_ENT,
	OP_PUSH_OBJ,
	OP_PUSH_OBJENT,
	OP_PUSH_FTOS,
	OP_PUSH_BTOF,
	OP_PUSH_FTOB,
	OP_PUSH_VTOS,
	OP_PUSH_BTOS,

	OP_GOTO,

	OP_AND,
	OP_AND_BOOLF,
	OP_AND_FBOOL,
	OP_AND_BOOLBOOL,
	OP_OR,
	OP_OR_BOOLF,
	OP_OR_FBOOL,
	OP_OR_BOOLBOOL,

	OP_BITAND,
	OP_BITOR,

	OP_BREAK,			// placeholder op.  not used in final code
	OP_CONTINUE,		// placeholder op.  not used in final code

	NUM_OPCODES
};

/*
====================
idCompiler
[EN] Recursive-descent compiler for Doom 3 scripts: tokenizes source, builds
     symbols/objects/functions/variables/events, type-checks expressions, emits
     bytecode opcodes and patches jumps. Successful compilation produces data run
     by idInterpreter to drive map/entity gameplay scripts.
[RU] Компилятор скриптов Doom 3 на рекурсивном спуске: разбирает токены, строит
     символы/объекты/функции/переменные/события, проверяет типы выражений, генерирует
     байт-код и патчит переходы. Успешная компиляция даёт данные для idInterpreter,
     исполняющего скрипты карт и сущностей.
====================
*/
class idCompiler {
private:
	// [EN] Lookup table marking which ASCII chars are valid punctuation tokens for the parser. / [RU] Таблица допустимых ASCII-символов пунктуации для парсера.
	static bool		punctuationValid[ 256 ];
	// [EN] Array of punctuation strings recognized by the script tokenizer (operators/separators). / [RU] Массив строк пунктуации, распознаваемых токенизатором скрипта (операторы/разделители).
	static char		*punctuation[];

	// [EN] Parser that reads tokens from the script source text. / [RU] Парсер, читающий токены из текста скрипта.
	idParser		parser;
	// [EN] Pointer to the active parser (owned parser or external parser for console compiles). / [RU] Указатель на активный парсер (собственный или внешний для консольной компиляции).
	idParser		*parserPtr;
	// [EN] Current token being examined by the compiler. / [RU] Текущий токен, который разбирает компилятор.
	idToken			token;

	// [EN] Variable definition type of the current immediate constant expression. / [RU] Описание типа текущего немедленного константного выражения.
	idTypeDef		*immediateType;
	// [EN] Value of the current immediate constant (float/int/vector/string/entity). / [RU] Значение текущей немедленной константы (float/int/vector/string/entity).
	eval_t			immediate;

	// [EN] True when end-of-file/end-of-source was reached while parsing. / [RU] true при достижении конца файла/исходника при разборе.
	bool			eof;
	// [EN] True when compiling console/script loaded from console (different diagnostics/rules). / [RU] true при компиляции консольного скрипта (другие диагностика/правила).
	bool			console;
	// [EN] True when currently generating a thread call (thread/objthread) rather than normal call. / [RU] true при генерации вызова потока (thread/objthread), а не обычного вызова.
	bool			callthread;
	// [EN] Current nesting depth of curly braces; tracks block scope and validates syntax. / [RU] Текущая глубина вложенности фигурных скобок; отслеживает область блока и синтаксис.
	int				braceDepth;
	// [EN] Current loop nesting depth (for break/continue validation). / [RU] Текущая глубина вложенности циклов (для проверки break/continue).
	int				loopDepth;
	// [EN] Current source line number for errors/warnings and debug info. / [RU] Текущий номер строки исходника для ошибок/предупреждений и отладочной информации.
	int				currentLineNumber;
	// [EN] Current source file number (index in script file list) for diagnostics. / [RU] Текущий номер файла исходника (индекс в списке файлов скриптов) для диагностики.
	int				currentFileNumber;
	// [EN] Number of compilation errors so far; compilation fails if nonzero. / [RU] Число ошибок компиляции; при ненулевом компиляция неуспешна.
	int				errorCount;

	// [EN] Current scope/function variable definition being parsed, or NULL at global scope. / [RU] Текущая область/описание функции при разборе или NULL в глобальной области.
	idVarDef		*scope;				// the function being parsed, or NULL
	// [EN] Base type definition used to access fields/members (for object/class member parsing). / [RU] Базовое описание типа для доступа к полям/членам (при разборе членов объектов).
	const idVarDef	*basetype;			// for accessing fields

	/* [EN] Divide: performs script division with safe handling (returns 0/error for zero divisor); affects numeric expressions. [RU] Divide: выполняет деление в скрипте с безопасной обработкой (0/ошибка при нулевом делителе); влияет на числовые выражения. @param numerator [EN] Dividend / [RU] Делимое @param denominator [EN] Divisor / [RU] Делитель @return [EN] Quotient / [RU] Частное */
	float			Divide( float numerator, float denominator );
	/* [EN] Error: reports a compile error at current line/file with printf formatting and increments errorCount; stops broken scripts from compiling. [RU] Error: сообщает ошибку компиляции с текущей строкой/файлом и printf-форматом, увеличивает errorCount; не даёт скомпилировать битый скрипт. @param error [EN] Format string / [RU] Строка формата */
	void			Error( const char *error, ... ) const id_attribute((format(printf,2,3)));
	/* [EN] Warning: prints a non-fatal compile warning with current location; diagnostics only. [RU] Warning: печатает некритичное предупреждение компиляции с текущим местом; только диагностика. @param message [EN] Format string / [RU] Строка формата */
	void			Warning( const char *message, ... ) const id_attribute((format(printf,2,3)));
	/* [EN] OptimizeOpcode: folds/collapses constant expressions or simplifies an operator during bytecode generation; changes emitted code but not script behavior. [RU] OptimizeOpcode: сворачивает/упрощает константные выражения или оператор при генерации байт-кода; меняет код, но не поведение скрипта. @param op [EN] Operator description / [RU] Описание оператора @param var_a [EN] Left operand / [RU] Левый операнд @param var_b [EN] Right operand / [RU] Правый операнд @return [EN] Resulting variable/constant / [RU] Итоговая переменная/константа */
	idVarDef		*OptimizeOpcode( const opcode_t *op, idVarDef *var_a, idVarDef *var_b );
	/* [EN] EmitOpcode(op,...): emits bytecode for opcode_t operator with operands a/b after type checks; core code generator. [RU] EmitOpcode(op,...): генерирует байт-код для оператора opcode_t с операндами a/b после проверки типов; ядро генерации кода. @param op [EN] Operator description / [RU] Описание оператора @param var_a [EN] Left operand / [RU] Левый операнд @param var_b [EN] Right operand / [RU] Правый операнд @return [EN] Result definition or NULL on error / [RU] Описание результата или NULL при ошибке */
	idVarDef		*EmitOpcode( const opcode_t *op, idVarDef *var_a, idVarDef *var_b );
	/* [EN] EmitOpcode(op,...): emits a specific opcode enum with two operands; used by above/parser for direct instructions. [RU] EmitOpcode(op,...): генерирует конкретный enum-опкод с двумя операндами; используется для прямых инструкций. @param op [EN] Opcode enum / [RU] Enum-опкод @param var_a [EN] Left operand / [RU] Левый операнд @param var_b [EN] Right operand / [RU] Правый операнд @return [EN] Result definition / [RU] Описание результата */
	idVarDef		*EmitOpcode( int op, idVarDef *var_a, idVarDef *var_b );
	/* [EN] EmitPush: emits a PUSH instruction for an expression value matching the expected function argument type; returns false on type mismatch. [RU] EmitPush: генерирует инструкцию PUSH для значения выражения под ожидаемый тип аргумента; false при несовпадении типов. @param expression [EN] Value to push / [RU] Значение @param funcArg [EN] Expected argument type / [RU] Ожидаемый тип @return [EN] True if push emitted / [RU] true, если инструкция создана */
	bool			EmitPush( idVarDef *expression, const idTypeDef *funcArg );
	// [EN] NextToken: advances the parser to the next token and updates token state; fundamental step of parsing. / [RU] NextToken: переводит парсер к следующему токену и обновляет состояние; базовый шаг разбора.
	void			NextToken( void );
	/* [EN] ExpectToken: consumes the next token if it matches string, otherwise reports an error; used to validate syntax. [RU] ExpectToken: потребляет следующий токен, если он совпадает со строкой, иначе ошибка; проверка синтаксиса. @param string [EN] Expected token / [RU] Ожидаемый токен */
	void			ExpectToken( const char *string );
	/* [EN] CheckToken: consumes and returns true if next token matches string, else leaves token; used for optional keywords/operators. [RU] CheckToken: потребляет и возвращает true, если следующий токен совпадает, иначе оставляет его; проверка опциональных слов/операторов. @param string [EN] Token to match / [RU] Сравниваемый токен @return [EN] True if matched/consumed / [RU] true при совпадении */
	bool			CheckToken( const char *string );
	/* [EN] ParseName: parses an identifier name into name string; used for variables/functions/objects. [RU] ParseName: разбирает имя идентификатора в строку name; для переменных/функций/объектов. @param name [EN] Output identifier / [RU] Выходной идентификатор */
	void			ParseName( idStr &name );
	// [EN] SkipOutOfFunction: skips tokens until leaving the current function/block after an error; error recovery. / [RU] SkipOutOfFunction: пропускает токены до выхода из текущей функции/блока после ошибки; восстановление после ошибки.
	void			SkipOutOfFunction( void );
	// [EN] SkipToSemicolon: skips tokens until the next ';' (after an error or unsupported statement); error recovery. / [RU] SkipToSemicolon: пропускает токены до следующей ';' (после ошибки/неподдерживаемого оператора); восстановление.
	void			SkipToSemicolon( void );
	/* [EN] CheckType: returns the current token's type definition if it names a known type, else NULL; used for declarations/casts. [RU] CheckType: возвращает описание типа токена, если это известный тип, иначе NULL; для объявлений/приведений. @return [EN] Type definition or NULL / [RU] Описание типа или NULL */
	idTypeDef		*CheckType( void );
	/* [EN] ParseType: parses a type name and returns its idTypeDef; reports error for unknown types. [RU] ParseType: разбирает имя типа и возвращает idTypeDef; ошибка для неизвестного типа. @return [EN] Parsed type / [RU] Разобранный тип */
	idTypeDef		*ParseType( void );
	/* [EN] FindImmediate: finds an existing constant definition of type/eval/string without creating a new one; used for constant folding. [RU] FindImmediate: ищет существующую константу типа/eval/строки без создания новой; для свёртки констант. @param type [EN] Constant type / [RU] Тип константы @param eval [EN] Constant value / [RU] Значение @param string [EN] Optional text / [RU] Необязательный текст @return [EN] Found definition or NULL / [RU] Найденное описание или NULL */
	idVarDef		*FindImmediate( const idTypeDef *type, const eval_t *eval, const char *string ) const;
	/* [EN] GetImmediate: returns or creates a constant definition for a value; emits constant data used by script expressions. [RU] GetImmediate: возвращает/создаёт описание константы для значения; данные констант для выражений скрипта. @param type [EN] Constant type / [RU] Тип @param eval [EN] Value / [RU] Значение @param string [EN] Optional text / [RU] Необязательный текст @return [EN] Constant definition / [RU] Описание константы */
	idVarDef		*GetImmediate( idTypeDef *type, const eval_t *eval, const char *string );
	/* [EN] VirtualFunctionConstant: creates a constant reference to a virtual function for dynamic dispatch/call tables. [RU] VirtualFunctionConstant: создаёт константную ссылку на виртуальную функцию для динамической диспетчеризации/таблиц вызовов. @param func [EN] Function definition / [RU] Описание функции @return [EN] Constant definition / [RU] Описание константы */
	idVarDef		*VirtualFunctionConstant( idVarDef *func );
	/* [EN] SizeConstant: creates/returns an integer constant used to advance stack/args by size; bytecode bookkeeping. [RU] SizeConstant: создаёт/возвращает целочисленную константу размера для сдвига стека/аргументов; служебные данные байт-кода. @param size [EN] Size value / [RU] Значение размера @return [EN] Constant definition / [RU] Описание константы */
	idVarDef		*SizeConstant( int size );
	/* [EN] JumpConstant: creates/returns an integer constant used as a bytecode jump target. [RU] JumpConstant: создаёт/возвращает целочисленную константу цели перехода байт-кода. @param value [EN] Target instruction index / [RU] Индекс целевой инструкции @return [EN] Constant definition / [RU] Описание константы */
	idVarDef		*JumpConstant( int value );
	/* [EN] JumpDef: creates a definition linking a jump-from site to a jump-to target; used by loops/branches. [RU] JumpDef: создаёт описание связи «откуда переход» с «куда»; используется циклами/ветвлениями. @param jumpfrom [EN] Source instruction / [RU] Исходная инструкция @param jumpto [EN] Target instruction / [RU] Целевая инструкция @return [EN] Jump definition / [RU] Описание перехода */
	idVarDef		*JumpDef( int jumpfrom, int jumpto );
	/* [EN] JumpTo: creates/reuses a jump target definition at bytecode position jumpto; branches patch to it. [RU] JumpTo: создаёт/переиспользует описание цели перехода в позиции байт-кода jumpto; ветвления патчатся на него. @param jumpto [EN] Target position / [RU] Целевая позиция @return [EN] Target definition / [RU] Описание цели */
	idVarDef		*JumpTo( int jumpto );
	/* [EN] JumpFrom: creates a definition for a jump originating at jumpfrom; paired with JumpTo for patching. [RU] JumpFrom: создаёт описание перехода из позиции jumpfrom; пара к JumpTo для патчинга. @param jumpfrom [EN] Source position / [RU] Исходная позиция @return [EN] Source definition / [RU] Описание источника */
	idVarDef		*JumpFrom( int jumpfrom );
	/* [EN] ParseImmediate: parses a literal constant (number/string/vector/entity) into an immediate definition; used inside expressions. [RU] ParseImmediate: разбирает литеральную константу (число/строку/вектор/сущность) в описание константы; внутри выражений. @return [EN] Constant definition or NULL / [RU] Описание константы или NULL */
	idVarDef		*ParseImmediate( void );
	/* [EN] EmitFunctionParms: emits push/call code for function arguments from startarg/startsize to current, binding object self if needed; builds function/event call bytecode. [RU] EmitFunctionParms: генерирует код аргументов функции/вызова (PUSH), привязывая object self; строит байт-код вызова функции/события. @param op [EN] Call opcode / [RU] Опкод вызова @param func [EN] Target function / [RU] Функция @param startarg [EN] First argument index / [RU] Первый аргумент @param startsize [EN] Initial stack size / [RU] Начальный размер стека @param object [EN] Optional self object / [RU] Необязательный объект self @return [EN] Result definition / [RU] Описание результата */
	idVarDef		*EmitFunctionParms( int op, idVarDef *func, int startarg, int startsize, idVarDef *object );
	/* [EN] ParseFunctionCall: parses a normal function call expression, checks arguments and emits call code; returns result definition. [RU] ParseFunctionCall: разбирает вызов обычной функции, проверяет аргументы и генерирует вызов; возвращает описание результата. @param func [EN] Function definition / [RU] Описание функции @return [EN] Result definition / [RU] Описание результата */
	idVarDef		*ParseFunctionCall( idVarDef *func );
	/* [EN] ParseObjectCall: parses method call on a script object (object.method(...)), emits object call bytecode. [RU] ParseObjectCall: разбирает вызов метода объекта (object.method(...)), генерирует байт-код объектного вызова. @param object [EN] Object definition / [RU] Описание объекта @param func [EN] Method definition / [RU] Описание метода @return [EN] Result definition / [RU] Описание результата */
	idVarDef		*ParseObjectCall( idVarDef *object, idVarDef *func );
	/* [EN] ParseEventCall: parses an event call on an entity/object (event name args), emits event-call bytecode; scripts trigger gameplay events this way. [RU] ParseEventCall: разбирает вызов события сущности/объекта, генерирует байт-код события; так скрипты запускают игровые события. @param object [EN] Target entity/object / [RU] Целевая сущность/объект @param func [EN] Event function / [RU] Функция события @return [EN] Result definition / [RU] Описание результата */
	idVarDef		*ParseEventCall( idVarDef *object, idVarDef *func );
	/* [EN] ParseSysObjectCall: parses a system-object call (sys.<method>(...)) and emits syscall bytecode; used for engine helper functions in scripts. [RU] ParseSysObjectCall: разбирает вызов системного объекта (sys.<method>(...)) и генерирует syscall; служебные функции движка в скриптах. @param func [EN] System method definition / [RU] Описание системного метода @return [EN] Result definition / [RU] Описание результата */
	idVarDef		*ParseSysObjectCall( idVarDef *func );
	/* [EN] LookupDef: searches for a symbol definition by name in base object/current scopes; resolves variables/functions/fields used in scripts. [RU] LookupDef: ищет описание символа по имени в базовом объекте/текущих областях; разрешает переменные/функции/поля скрипта. @param name [EN] Symbol name / [RU] Имя символа @param baseobj [EN] Optional base object scope / [RU] Необязательная базовая область @return [EN] Definition or NULL / [RU] Описание или NULL */
	idVarDef		*LookupDef( const char *name, const idVarDef *baseobj );
	/* [EN] ParseValue: parses a primary expression value (literal, variable, call, parenthesized subexpression); returns definition. [RU] ParseValue: разбирает первичное значение выражения (литерал, переменную, вызов, скобки); возвращает описание. @return [EN] Value definition / [RU] Описание значения */
	idVarDef		*ParseValue( void );
	/* [EN] GetTerm: parses unary term/operator (negation, not, increment, cast) around a value; part of expression parser. [RU] GetTerm: разбирает унарный терм/оператор (отрицание, not, инкремент, приведение) вокруг значения; часть парсера выражений. @return [EN] Term definition / [RU] Описание терма */
	idVarDef		*GetTerm( void );
	/* [EN] TypeMatches: returns true if two script types are compatible (same or coercible); used to validate operands/arguments. [RU] TypeMatches: true, если два типа скрипта совместимы; проверка операндов/аргументов. @param type1 [EN] First type / [RU] Первый тип @param type2 [EN] Second type / [RU] Второй тип @return [EN] True if compatible / [RU] true, если совместимы */
	bool			TypeMatches( etype_t type1, etype_t type2 ) const;
	/* [EN] GetExpression: parses an expression with given minimum operator priority using precedence climbing; emits operator bytecode and returns result. [RU] GetExpression: разбирает выражение с минимальным приоритетом оператора; генерирует байт-код операторов и возвращает результат. @param priority [EN] Minimum precedence / [RU] Минимальный приоритет @return [EN] Expression result definition / [RU] Описание результата */
	idVarDef		*GetExpression( int priority );
	/* [EN] GetTypeForEventArg: maps an event argument code character (v/f/e/etc.) to its idTypeDef; used when parsing event declarations/calls. [RU] GetTypeForEventArg: переводит символ кода аргумента события в idTypeDef; используется при разборе событий. @param argType [EN] Argument type character / [RU] Символ типа аргумента @return [EN] Type definition / [RU] Описание типа */
	idTypeDef		*GetTypeForEventArg( char argType );
	/* [EN] PatchLoop: patches break/continue jumps in a loop after parsing its body; ensures loops terminate/jump correctly at runtime. [RU] PatchLoop: патчит переходы break/continue в цикле после разбора тела; корректные переходы цикла во время выполнения. @param start [EN] Loop start instruction / [RU] Начало цикла @param continuePos [EN] Continue target / [RU] Цель continue */
	void			PatchLoop( int start, int continuePos );
	// [EN] ParseReturnStatement: parses return [expr]; emits return/leave-function code and return value; exits a script function. / [RU] ParseReturnStatement: разбирает return [expr]; генерирует код возврата/выхода из функции и значение; завершает функцию скрипта.
	void			ParseReturnStatement( void );
	// [EN] ParseWhileStatement: parses while(cond){...} loop, emits condition/jumps and patches loop targets. / [RU] ParseWhileStatement: разбирает цикл while(условие){...}, генерирует условие/переходы и патчит цели.
	void			ParseWhileStatement( void );
	// [EN] ParseForStatement: parses for(init;cond;next){...} loop, emits init/condition/body/next with jumps. / [RU] ParseForStatement: разбирает цикл for(init;cond;next){...}, генерирует init/условие/тело/шаг с переходами.
	void			ParseForStatement( void );
	// [EN] ParseDoWhileStatement: parses do{...}while(cond) loop, emits body then condition/jump back. / [RU] ParseDoWhileStatement: разбирает цикл do{...}while(cond), генерирует тело, затем условие/переход назад.
	void			ParseDoWhileStatement( void );
	// [EN] ParseIfStatement: parses if/else conditional, emits condition and branch jumps; controls scripted gameplay branches. / [RU] ParseIfStatement: разбирает if/else, генерирует условие и переходы; управляет ветвлениями игровых скриптов.
	void			ParseIfStatement( void );
	// [EN] ParseStatement: dispatches to the parser for one script statement (declaration, expression, control flow, block); builds function code. / [RU] ParseStatement: выбирает разбор одного оператора скрипта (объявление, выражение, управление, блок); строит код функции.
	void			ParseStatement( void );
	/* [EN] ParseObjectDef: parses a script object/class definition (fields/methods/events) and registers its type; defines per-entity data/logic. [RU] ParseObjectDef: разбирает описание скриптового объекта/класса (поля/методы/события) и регистрирует тип; данные/логика сущностей. @param objname [EN] Object name / [RU] Имя объекта */
	void			ParseObjectDef( const char *objname );
	/* [EN] ParseFunction: parses a function signature and body into a function definition; returns its type/definition or NULL. [RU] ParseFunction: разбирает сигнатуру и тело функции в описание функции; возвращает тип/описание или NULL. @param returnType [EN] Function return type / [RU] Тип возврата @param name [EN] Function name / [RU] Имя функции @return [EN] Function type definition / [RU] Описание типа функции */
	idTypeDef		*ParseFunction( idTypeDef *returnType, const char *name );
	/* [EN] ParseFunctionDef: parses full function definition (return type + name + body) and registers it in symbol table. [RU] ParseFunctionDef: разбирает полное определение функции (тип возврата + имя + тело) и регистрирует в таблице символов. @param returnType [EN] Return type / [RU] Тип возврата @param name [EN] Function name / [RU] Имя функции */
	void			ParseFunctionDef( idTypeDef *returnType, const char *name );
	/* [EN] ParseVariableDef: parses a variable declaration (type name [= value]) and registers variable/initializer opcodes. [RU] ParseVariableDef: разбирает объявление переменной (тип имя [= значение]) и регистрирует переменную/инициализацию. @param type [EN] Variable type / [RU] Тип переменной @param name [EN] Variable name / [RU] Имя переменной */
	void			ParseVariableDef( idTypeDef *type, const char *name );
	/* [EN] ParseEventDef: parses an event definition (name, argument format, return type) used by script event calls; defines triggerable gameplay events. [RU] ParseEventDef: разбирает описание события (имя, формат аргументов, тип возврата) для вызовов событий; задаёт игровые события. @param type [EN] Return type / [RU] Тип возврата @param name [EN] Event name / [RU] Имя события */
	void			ParseEventDef( idTypeDef *type, const char *name );
	// [EN] ParseDefs: top-level parse loop for declarations/functions/objects in a script source; entry point for compiling a file. / [RU] ParseDefs: верхнеуровневый цикл разбора объявлений/функций/объектов скрипта; точка входа компиляции файла.
	void			ParseDefs( void );
	/* [EN] ParseNamespace: parses a namespace block so declarations inside use newScope; organizes script symbols and avoids name conflicts. [RU] ParseNamespace: разбирает блок namespace, чтобы объявления внутри использовали newScope; организует символы и избегает конфликтов имён. @param newScope [EN] Namespace scope definition / [RU] Описание области namespace */
	void			ParseNamespace( idVarDef *newScope );

public :
	// [EN] Static table mapping script operator tokens to opcode_t descriptions (names, priority, associativity, types). / [RU] Статическая таблица соответствия токенов операторов описаниям opcode_t (имена, приоритет, ассоциативность, типы).
	static opcode_t	opcodes[];

	// [EN] Constructor: initializes compiler state (parser pointer, scope, error counter) for compiling script text. / [RU] Конструктор: инициализирует состояние компилятора (указатель парсера, область, счётчик ошибок) для компиляции текста скрипта.
					idCompiler();
	/* [EN] CompileFile: compiles script source text from filename (or console flag) into bytecode/definitions; parse errors prevent use. This turns map/entity scripts into runtime behavior. [RU] CompileFile: компилирует текст скрипта из filename (или консоли) в байт-код/описания; ошибки разбора не дают его использовать. Превращает скрипты карт/сущностей в исполняемое поведение. @param text [EN] Script source text / [RU] Текст исходника @param filename [EN] Source name for diagnostics / [RU] Имя исходника для диагностики @param console [EN] True for console compile / [RU] true для консоли */
	void			CompileFile( const char *text, const char *filename, bool console );
};

// [EN] End of script compiler header include guard. / [RU] Конец стража включения заголовка компилятора скриптов.
#endif /* !__SCRIPT_COMPILER_H__ */
