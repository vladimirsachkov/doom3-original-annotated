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
[EN] File overview (Script_Interpreter.h): the virtual machine that executes
     Doom 3 scripts (map scripts, entity AI, weapon logic, cutscenes). It keeps
     the call stack, local variables/stack, current function/instruction pointer,
     event hooks and the idThread that owns it. Script commands control doors,
     monsters, triggers, player effects and level events in the 3D world.
[RU] Обзор файла (Script_Interpreter.h): виртуальная машина исполнения скриптов
     Doom 3 (скрипты карт, ИИ сущностей, оружие, катсцены). Хранит стек вызовов,
     локальные переменные/стек, текущую функцию/указатель инструкций, события и
     владеющий idThread. Команды скриптов управляют дверями, монстрами, триггерами,
     эффектами игрока и событиями уровня в 3D-мире.
=============================================================================
*/
#ifndef __SCRIPT_INTERPRETER_H__
#define __SCRIPT_INTERPRETER_H__

// [EN] Maximum script call stack depth (nested function/event calls); protects against infinite recursion. / [RU] Максимальная глубина стека вызовов скрипта (вложенные функции/события); защита от бесконечной рекурсии.
#define MAX_STACK_DEPTH 	64
// [EN] Size in bytes of the local variable/parameter stack for one interpreter. / [RU] Размер в байтах стека локальных переменных/параметров одного интерпретатора.
#define LOCALSTACK_SIZE 	6144

/* [EN] prstack_s / prstack_t: one call stack frame: saved instruction pointer, called function and local stack base. Lets Return restore caller state. [RU] prstack_s / prstack_t: один кадр стека вызовов: сохранённый указатель инструкций, вызываемая функция и база локального стека. Позволяет Return восстановить состояние вызывающего. */
typedef struct prstack_s {
	// [EN] Saved instruction pointer in the caller function to return to. / [RU] Сохранённый указатель инструкций вызывающей функции для возврата.
	int 				s;
	// [EN] Pointer to the function being called/module script function descriptor. / [RU] Указатель на вызываемую функцию/описание функции скрипта.
	const function_t	*f;
	// [EN] Saved local stack base for the caller; restored when the called function returns. / [RU] Сохранённая база локального стека вызывающего; восстанавливается при возврате.
	int 				stackbase;
} prstack_t;

/*
====================
idInterpreter
[EN] Bytecode interpreter for one script thread: executes compiled script
     instructions, manages call stack/local stack, reads/writes variables, calls
     functions/events and reports script errors. It is the runtime engine behind
     map/entity/weapon scripts that affect gameplay events, AI and doors.
[RU] Интерпретатор байт-кода одного потока скрипта: исполняет скомпилированные
     инструкции, управляет стеком вызовов/локальным стеком, читает/пишет
     переменные, вызывает функции/события и сообщает об ошибках скриптов. Это
     движок выполнения скриптов карт/сущностей/оружия, влияющий на игровые события,
     ИИ и двери.
====================
*/
class idInterpreter {
private:
	// [EN] Stack of active call frames (function, saved instruction pointer, stack base). / [RU] Стек активных кадров вызовов (функция, сохранённый указатель инструкций, база стека).
	prstack_t			callStack[ MAX_STACK_DEPTH ];
	// [EN] Current number of frames in callStack. / [RU] Текущее число кадров в callStack.
	int 				callStackDepth;
	// [EN] Maximum call depth reached (for debug/statistics). / [RU] Максимальная достигнутая глубина вызовов (для отладки/статистики).
	int 				maxStackDepth;

	// [EN] Raw byte buffer for local variables and parameters (fixed size LOCALSTACK_SIZE). / [RU] Сырой буфер локальных переменных и параметров (размер LOCALSTACK_SIZE).
	byte				localstack[ LOCALSTACK_SIZE ];
	// [EN] Number of bytes currently used in localstack. / [RU] Число байт, сейчас занятых в localstack.
	int 				localstackUsed;
	// [EN] Start offset of the current function's locals inside localstack. / [RU] Начальное смещение локальных переменных текущей функции в localstack.
	int 				localstackBase;
	// [EN] Peak bytes used in localstack (leak/usage diagnostics). / [RU] Пиковое использование localstack в байтах (диагностика).
	int 				maxLocalstackUsed;

	// [EN] Function currently executing; used for error messages, line lookup and Return. / [RU] Текущая исполняемая функция; используется для ошибок, поиска строки и Return.
	const function_t	*currentFunction;
	// [EN] Index of the next bytecode instruction in currentFunction. / [RU] Индекс следующей инструкции байт-кода в currentFunction.
	int 				instructionPointer;

	// [EN] Number of function parameters to pop from local stack after a call returns. / [RU] Число параметров функции, которые нужно снять с локального стека после возврата.
	int					popParms;
	// [EN] Event that spans multiple frames/ticks (waits); used to pause script execution until the event completes. / [RU] Событие, занимающее несколько кадров/тиков (ожидание); приостанавливает скрипт до завершения события.
	const idEventDef	*multiFrameEvent;
	// [EN] Entity associated with the multi-frame event (owner of the wait condition). / [RU] Сущность, связанная с многофреймовым событием (владелец условия ожидания).
	idEntity			*eventEntity;

	// [EN] Script thread object that owns this interpreter and schedules its execution/save state. / [RU] Объект потока скрипта, владеющий интерпретатором и планирующий его выполнение/сохранение.
	idThread			*thread;

	/* [EN] PopParms: removes numParms function parameters from localstack after return; reports underflow on corruption. [RU] PopParms: снимает numParms параметров функции с localstack после возврата; сообщает об underflow при повреждении. @param numParms [EN] Parameter bytes/words to pop / [RU] Сколько параметров снять */
	void				PopParms( int numParms );
	/* [EN] PushString: copies a string (MAX_STRING_LEN bytes) onto localstack; error on overflow. Used for string params/locals in scripts. [RU] PushString: копирует строку (MAX_STRING_LEN байт) в localstack; ошибка при переполнении. Для строковых параметров/локальных переменных. @param string [EN] String to push / [RU] Строка для размещения */
	void				PushString( const char *string );
	/* [EN] Push: pushes one 32-bit integer/value onto localstack; error on overflow. Core of operand stack for script expressions. [RU] Push: помещает одно 32-битное значение в localstack; ошибка при переполнении. Основа стека операндов выражений скрипта. @param value [EN] Value to push / [RU] Значение для размещения */
	void				Push( int value );
	/* [EN] FloatToString: converts a float to a temporary static string (integer form when exact, otherwise %f); used when script converts numbers to text. [RU] FloatToString: превращает float во временную статическую строку (целый вид при точном значении, иначе %f); используется при преобразовании числа в текст в скрипте. @param value [EN] Float value / [RU] Дробное значение @return [EN] Temporary string / [RU] Временная строка */
	const char			*FloatToString( float value );
	/* [EN] AppendString: appends text to a local or global script string variable; affects strings shown/used by scripts (messages, names). [RU] AppendString: дописывает текст в локальную или глобальную строковую переменную скрипта; меняет строки, используемые скриптами (сообщения, имена). @param def [EN] String variable definition / [RU] Описание строковой переменной @param from [EN] Text to append / [RU] Дописываемый текст */
	void				AppendString( idVarDef *def, const char *from );
	/* [EN] SetString: copies text into a local or global script string variable, replacing old value; changes script-visible text. [RU] SetString: копирует текст в локальную или глобальную строковую переменную, заменяя старое значение; меняет текст, видимый скрипту. @param def [EN] String variable definition / [RU] Описание строковой переменной @param from [EN] New text / [RU] Новый текст */
	void				SetString( idVarDef *def, const char *from );
	/* [EN] GetString: returns pointer to local/global script string variable text; used for string ops and event arguments. [RU] GetString: возвращает указатель на текст строковой переменной скрипта; для строковых операций и аргументов событий. @param def [EN] String variable definition / [RU] Описание строковой переменной @return [EN] String pointer / [RU] Указатель на строку */
	const char			*GetString( idVarDef *def );
	/* [EN] GetVariable: returns varEval_t pointing to the storage of a local/global script variable (int/float/vector/string/entity/object); core data access. [RU] GetVariable: возвращает varEval_t на память локальной/глобальной переменной скрипта (int/float/vector/string/entity/object); базовый доступ к данным. @param def [EN] Variable definition / [RU] Описание переменной @return [EN] Value union with pointer / [RU] Объединение значения с указателем */
	varEval_t			GetVariable( idVarDef *def );
	/* [EN] GetEntity: maps script entity number (1..MAX_GENTITIES) to gameLocal entity pointer; returns NULL for invalid/empty slots. Every script target entity comes through this lookup. [RU] GetEntity: переводит номер сущности скрипта (1..MAX_GENTITIES) в указатель сущности gameLocal; NULL для неверных/пустых слотов. Через это идут все сущности-цели скриптов. @param entnum [EN] Entity number (1-based) / [RU] Номер сущности (с 1) @return [EN] Entity pointer or NULL / [RU] Указатель сущности или NULL */
	idEntity			*GetEntity( int entnum ) const;
	/* [EN] GetScriptObject: returns script object attached to entity entnum (if any); lets scripts call methods/read fields on that entity. [RU] GetScriptObject: возвращает скриптовый объект сущности entnum (если есть); позволяет скриптам вызывать методы/читать поля сущности. @param entnum [EN] Entity number / [RU] Номер сущности @return [EN] Script object pointer or NULL / [RU] Указатель скриптового объекта или NULL */
	idScriptObject		*GetScriptObject( int entnum ) const;
	/* [EN] NextInstruction: sets instructionPointer to position-1 so the next execute step increments to position; used by jumps/branches. [RU] NextInstruction: ставит instructionPointer в position-1, чтобы следующий шаг выполнения перешёл к position; используется переходами/ветвлениями. @param position [EN] Target bytecode index / [RU] Целевой индекс байт-кода */
	void				NextInstruction( int position );

	/* [EN] LeaveFunction: restores caller frame (function, instruction pointer, local stack base) after function return; continues script execution at caller. [RU] LeaveFunction: восстанавливает кадр вызывающего (функцию, указатель инструкций, базу локального стека) после возврата; продолжает скрипт у вызывающего. @param returnDef [EN] Return value definition/expression / [RU] Описание/выражение возвращаемого значения */
	void				LeaveFunction( idVarDef *returnDef );
	/* [EN] CallEvent: executes a script event function for an entity (threaded event call); can trigger gameplay actions like door/trigger/script events. [RU] CallEvent: выполняет функцию события для сущности (вызов события потока); может запускать игровые действия — события дверей/триггеров/скриптов. @param func [EN] Event function / [RU] Функция события @param argsize [EN] Byte size of arguments on stack / [RU] Размер аргументов на стеке в байтах */
	void				CallEvent( const function_t *func, int argsize );
	/* [EN] CallSysEvent: executes a system script function (sys.* helpers like println, spawn, etc.); used for engine utility calls from scripts. [RU] CallSysEvent: выполняет системную функцию скрипта (помощники sys.*); используется для служебных вызовов движка из скриптов. @param func [EN] System function / [RU] Системная функция @param argsize [EN] Argument bytes on stack / [RU] Размер аргументов на стеке */
	void				CallSysEvent( const function_t *func, int argsize );

public:
	// [EN] True when the interpreter has finished its current processing pass (used by idThread scheduling). / [RU] true, когда интерпретатор завершил текущий проход обработки (используется планировщиком idThread).
	bool				doneProcessing;
	// [EN] True when the owning thread is being destroyed and interpreter should stop. / [RU] true, когда владеющий поток уничтожается и интерпретатор должен остановиться.
	bool				threadDying;
	// [EN] True if the thread should terminate when the current function exits (e.g. one-shot script). / [RU] true, если поток должен завершиться при выходе из текущей функции (например, одноразовый скрипт).
	bool				terminateOnExit;
	// [EN] Debug flag: enables verbose interpreter tracing/errors; developer diagnostics only. / [RU] Флаг отладки: включает подробную трассировку/ошибки интерпретатора; только диагностика разработчика.
	bool				debug;

	// [EN] Constructor: resets stack pointers, current function/instruction pointer, thread/event fields to start an empty interpreter. / [RU] Конструктор: сбрасывает указатели стеков, текущую функцию/указатель инструкций, поток/события для пустого интерпретатора.
						idInterpreter();

	// save games
	// [EN] Save: serializes interpreter runtime state (call stack, local stack, current function/instruction, wait event, thread) into a savegame so scripts resume after loading. / [RU] Save: записывает состояние интерпретатора (стек вызовов, локальный стек, функцию/инструкцию, ожидание, поток) в сохранение, чтобы скрипты продолжились после загрузки. / @param savefile [EN] Save file / [RU] Файл сохранения
	void				Save( idSaveGame *savefile ) const;				// archives object for save game file
	// [EN] Restore: restores interpreter runtime state from a savegame, resuming paused scripts exactly where saved. / [RU] Restore: восстанавливает состояние интерпретатора из сохранения, продолжая скрипты с сохранённого места. / @param savefile [EN] Save file / [RU] Файл сохранения
	void				Restore( idRestoreGame *savefile );				// unarchives object from save game file

	/* [EN] SetThread: binds this interpreter to its owning idThread (scheduling, events, death handling). [RU] SetThread: привязывает интерпретатор к владеющему idThread (планирование, события, завершение). @param pThread [EN] Owning thread / [RU] Владеющий поток */
	void				SetThread( idThread *pThread );

	// [EN] StackTrace: prints current script call stack (functions/lines/files) to console for debugging script errors; no gameplay effect. / [RU] StackTrace: печатает текущий стек вызовов скрипта (функции/строки/файлы) в консоль для отладки ошибок; на геймплей не влияет.
	void				StackTrace( void ) const;

	// [EN] CurrentLine: returns source line number of the current instruction for error/debug messages. / [RU] CurrentLine: возвращает номер строки исходника текущей инструкции для сообщений об ошибках/отладке. / @return [EN] Line number / [RU] Номер строки
	int					CurrentLine( void ) const;
	// [EN] CurrentFile: returns source filename of the current script function for diagnostics. / [RU] CurrentFile: возвращает имя файла исходника текущей функции скрипта для диагностики. / @return [EN] File name / [RU] Имя файла
	const char			*CurrentFile( void ) const;

	/* [EN] Error: reports a script runtime error (with formatting) using current file/line and halts/fails the script; affects debugging, not normal gameplay. [RU] Error: сообщает ошибку выполнения скрипта (с форматированием) с текущим файлом/строкой и останавливает скрипт; влияет на отладку, не на обычный геймплей. @param fmt [EN] printf-style format / [RU] Формат printf */
	void				Error( char *fmt, ... ) const id_attribute((format(printf,2,3)));
	/* [EN] Warning: prints a non-fatal script warning with current location; developer diagnostics only. [RU] Warning: печатает некритичное предупреждение скрипта с текущим местом; только диагностика. @param fmt [EN] printf-style format / [RU] Формат printf */
	void				Warning( char *fmt, ... ) const id_attribute((format(printf,2,3)));
	// [EN] DisplayInfo: prints interpreter state (function/line/stack) for debugging; no gameplay effect. / [RU] DisplayInfo: печатает состояние интерпретатора (функция/строка/стек) для отладки; на геймплей не влияет.
	void				DisplayInfo( void ) const;

	/* [EN] BeginMultiFrameEvent: marks start of an event that spans multiple frames (wait/thread pause) for entity; interpreter pauses until EndMultiFrameEvent. Used by scripted waits/sleeps. [RU] BeginMultiFrameEvent: отмечает начало события на несколько кадров (ожидание/пауза потока) для сущности; интерпретатор ждёт EndMultiFrameEvent. Используется ожиданиями скриптов. @param ent [EN] Event entity / [RU] Сущность события @param event [EN] Event definition / [RU] Описание события @return [EN] True if started / [RU] true, если запущено */
	bool				BeginMultiFrameEvent( idEntity *ent, const idEventDef *event );
	/* [EN] EndMultiFrameEvent: ends the multi-frame wait for entity/event, allowing the interpreter to continue script execution. [RU] EndMultiFrameEvent: завершает многофреймовое ожидание для сущности/события, позволяя интерпретатору продолжить скрипт. @param ent [EN] Event entity / [RU] Сущность @param event [EN] Event definition / [RU] Описание события */
	void				EndMultiFrameEvent( idEntity *ent, const idEventDef *event );
	// [EN] MultiFrameEventInProgress: returns true while the interpreter is paused waiting for a multi-frame event to finish. / [RU] MultiFrameEventInProgress: возвращает true, пока интерпретатор ждёт завершения многофреймового события. / @return [EN] True if waiting / [RU] true, если ожидает
	bool				MultiFrameEventInProgress( void ) const;

	/* [EN] ThreadCall: transfers the current script call into another function (new thread/frame) with args; starts executing another script function. [RU] ThreadCall: переносит вызов скрипта в другую функцию (новый поток/кадр) с аргументами; запускает другую функцию скрипта. @param source [EN] Calling interpreter / [RU] Вызывающий интерпретатор @param func [EN] Target function / [RU] Целевая функция @param args [EN] Argument bytes/words / [RU] Аргументы */
	void				ThreadCall( idInterpreter *source, const function_t *func, int args );
	/* [EN] EnterFunction: sets up a new call frame for func (optionally clearing stack) and jumps to its start; begins executing a script function. [RU] EnterFunction: создаёт кадр вызова для func (при необходимости очищая стек) и переходит к её началу; запускает функцию скрипта. @param func [EN] Function to call / [RU] Вызываемая функция @param clearStack [EN] Clear locals before call / [RU] Очистить локальные до вызова */
	void				EnterFunction( const function_t *func, bool clearStack );
	/* [EN] EnterObjectFunction: like EnterFunction but binds self to an entity's script object (method call); lets scripts run entity methods that affect that entity/AI. [RU] EnterObjectFunction: как EnterFunction, но привязывает self к скриптовому объекту сущности (вызов метода); позволяет выполнять методы сущности, влияющие на неё/ИИ. @param self [EN] Target entity / [RU] Целевая сущность @param func [EN] Method function / [RU] Функция-метод @param clearStack [EN] Clear locals / [RU] Очистить локальные */
	void				EnterObjectFunction( idEntity *self, const function_t *func, bool clearStack );

	// [EN] Execute: runs bytecode instructions for one time slice/loop until yield/return/end; returns true while thread still has work. Main interpreter loop that makes scripts run during play. / [RU] Execute: выполняет инструкции байт-кода за один срез/цикл до yield/return/конца; true пока у потока есть работа. Главный цикл, благодаря которому скрипты работают в игре. / @return [EN] True if execution should continue / [RU] true, если выполнение продолжается
	bool				Execute( void );
	// [EN] Reset: clears interpreter state (call stack, local stack, function/IP, events) for reuse; called when a thread is reset/reused. / [RU] Reset: сбрасывает состояние интерпретатора (стек вызовов, локальный стек, функцию/IP, события) для переиспользования; при сбросе потока.
	void				Reset( void );

	/* [EN] GetRegisterValue: looks up a local/global register by name at scopeDepth and returns its text value; used by debug console/script inspection. [RU] GetRegisterValue: ищет локальный/глобальный регистр по имени на глубине scopeDepth и возвращает его текстовое значение; для отладки/инспекции скрипта. @param name [EN] Variable name / [RU] Имя переменной @param out [EN] Output string / [RU] Выходная строка @param scopeDepth [EN] Call stack depth / [RU] Глубина стека @return [EN] True if found / [RU] true, если найдено */
	bool				GetRegisterValue( const char *name, idStr &out, int scopeDepth );
	// [EN] GetCallstackDepth: returns current call stack depth; used for debugging/register lookup. / [RU] GetCallstackDepth: возвращает текущую глубину стека вызовов; для отладки/поиска регистров. / @return [EN] Depth / [RU] Глубина
	int					GetCallstackDepth( void ) const;
	// [EN] GetCallstack: returns pointer to call stack frames; debugging/register inspection. / [RU] GetCallstack: возвращает указатель на кадры стека вызовов; отладка/инспекция регистров. / @return [EN] Pointer to callStack / [RU] Указатель на callStack
	const prstack_t		*GetCallstack( void ) const;
	// [EN] GetCurrentFunction: returns currently executing script function; used by diagnostics/scheduler. / [RU] GetCurrentFunction: возвращает текущую исполняемую функцию скрипта; для диагностики/планировщика. / @return [EN] Function pointer / [RU] Указатель на функцию
	const function_t	*GetCurrentFunction( void ) const;
	// [EN] GetThread: returns owning script thread of this interpreter; scheduler uses it for callbacks/removal. / [RU] GetThread: возвращает владеющий поток скрипта; планировщик использует для колбэков/удаления. / @return [EN] Thread pointer / [RU] Указатель на поток
	idThread			*GetThread( void ) const;

};

/*
====================
idInterpreter::PopParms
====================
*/
/*
====================
idInterpreter::PopParms
[EN] Removes numParms parameter slots from the local stack after a function returns;
     errors if the stack underflows (corrupted call/return). Internal script runtime.
[RU] Снимает numParms параметров с локального стека после возврата функции;
     ошибка при underflow стека (повреждён вызов/возврат). Внутренний рантайм скриптов.
@param numParms [EN] Number of parameter bytes to pop / [RU] Сколько байт параметров снять
====================
*/
ID_INLINE void idInterpreter::PopParms( int numParms ) {
	// pop our parms off the stack
	if ( localstackUsed < numParms ) {
		Error( "locals stack underflow\n" );
	}

	localstackUsed -= numParms;
}

/*
====================
idInterpreter::Push
====================
*/
/*
====================
idInterpreter::Push
[EN] Pushes one 4-byte value onto the local stack for script expression evaluation;
     reports stack overflow if LOCALSTACK_SIZE is exceeded.
[RU] Помещает одно 4-байтовое значение в локальный стек для вычисления выражений;
     сообщает о переполнении при превышении LOCALSTACK_SIZE.
@param value [EN] Value to push / [RU] Значение для размещения
====================
*/
ID_INLINE void idInterpreter::Push( int value ) {
	if ( localstackUsed + sizeof( int ) > LOCALSTACK_SIZE ) {
		Error( "Push: locals stack overflow\n" );
	}
	*( int * )&localstack[ localstackUsed ]	= value;
	localstackUsed += sizeof( int );
}

/*
====================
idInterpreter::PushString
====================
*/
/*
====================
idInterpreter::PushString
[EN] Copies a fixed-length string onto the local stack (MAX_STRING_LEN bytes);
     used for string arguments/locals; errors if stack overflows.
[RU] Копирует строку фиксированной длины в локальный стек (MAX_STRING_LEN байт);
     для строковых аргументов/локальных переменных; ошибка при переполнении.
@param string [EN] String to copy / [RU] Копируемая строка
====================
*/
ID_INLINE void idInterpreter::PushString( const char *string ) {
	if ( localstackUsed + MAX_STRING_LEN > LOCALSTACK_SIZE ) {
		Error( "PushString: locals stack overflow\n" );
	}
	idStr::Copynz( ( char * )&localstack[ localstackUsed ], string, MAX_STRING_LEN );
	localstackUsed += MAX_STRING_LEN;
}

/*
====================
idInterpreter::FloatToString
====================
*/
/*
====================
idInterpreter::FloatToString
[EN] Converts a float to a static temporary string: integer format when the
     value is whole, otherwise decimal %f; used for script-to-text conversions.
[RU] Преобразует float во временную статическую строку: целый формат для
     целого значения, иначе %f; для преобразования числа в текст в скрипте.
@param value [EN] Float value / [RU] Дробное значение
@return [EN] Pointer to temporary static buffer / [RU] Указатель на временный буфер
====================
*/
ID_INLINE const char *idInterpreter::FloatToString( float value ) {
	static char	text[ 32 ];

	if ( value == ( float )( int )value ) {
		sprintf( text, "%d", ( int )value );
	} else {
		sprintf( text, "%f", value );
	}
	return text;
}

/*
====================
idInterpreter::AppendString
====================
*/
/*
====================
idInterpreter::AppendString
[EN] Appends text to a script string variable stored either on the local stack
     or in global string storage def->value.stringPtr; changes script-visible text.
[RU] Дописывает текст в строковую переменную скрипта: в локальном стеке или в
     глобальном хранилище def->value.stringPtr; меняет текст, видимый скрипту.
@param def [EN] String variable definition / [RU] Описание строковой переменной
@param from [EN] Text to append / [RU] Дописываемый текст
====================
*/
ID_INLINE void idInterpreter::AppendString( idVarDef *def, const char *from ) {
	if ( def->initialized == idVarDef::stackVariable ) {
		idStr::Append( ( char * )&localstack[ localstackBase + def->value.stackOffset ], MAX_STRING_LEN, from );
	} else {
		idStr::Append( def->value.stringPtr, MAX_STRING_LEN, from );
	}
}

/*
====================
idInterpreter::SetString
====================
*/
/*
====================
idInterpreter::SetString
[EN] Copies text into a script string variable (local stack or global storage),
     replacing old content; affects names/messages used by scripts.
[RU] Копирует текст в строковую переменную скрипта (локальный стек или глобальное
     хранилище), заменяя старое содержимое; меняет имена/сообщения в скриптах.
@param def [EN] String variable definition / [RU] Описание строковой переменной
@param from [EN] New text / [RU] Новый текст
====================
*/
ID_INLINE void idInterpreter::SetString( idVarDef *def, const char *from ) {
	if ( def->initialized == idVarDef::stackVariable ) {
		idStr::Copynz( ( char * )&localstack[ localstackBase + def->value.stackOffset ], from, MAX_STRING_LEN );
	} else {
		idStr::Copynz( def->value.stringPtr, from, MAX_STRING_LEN );
	}
}

/*
====================
idInterpreter::GetString
====================
*/
/*
====================
idInterpreter::GetString
[EN] Returns pointer to the text of a script string variable (local or global);
     used by string operations and event arguments.
[RU] Возвращает указатель на текст строковой переменной скрипта (локальной или
     глобальной); используется строковыми операциями и аргументами событий.
@param def [EN] String variable definition / [RU] Описание строковой переменной
@return [EN] String pointer / [RU] Указатель на строку
====================
*/
ID_INLINE const char *idInterpreter::GetString( idVarDef *def ) {
	if ( def->initialized == idVarDef::stackVariable ) {
		return ( char * )&localstack[ localstackBase + def->value.stackOffset ];
	} else {
		return def->value.stringPtr;
	}
}

/*
====================
idInterpreter::GetVariable
====================
*/
/*
====================
idInterpreter::GetVariable
[EN] Returns varEval_t for a script variable: pointer to local stack storage or
     the global value union; lets instructions read/write int/float/vector/string/entity.
[RU] Возвращает varEval_t для переменной скрипта: указатель на локальный стек или
     глобальное объединение значения; инструкции читают/пишут int/float/vector/string/entity.
@param def [EN] Variable definition / [RU] Описание переменной
@return [EN] Value union / pointer / [RU] Объединение значения / указатель
====================
*/
ID_INLINE varEval_t idInterpreter::GetVariable( idVarDef *def ) {
	if ( def->initialized == idVarDef::stackVariable ) {
		varEval_t val;
		val.intPtr = ( int * )&localstack[ localstackBase + def->value.stackOffset ];
		return val;
	} else {
		return def->value;
	}
}

/*
================
idInterpreter::GetEntity
================
*/
/*
====================
idInterpreter::GetEntity
[EN] Maps a 1-based script entity number to the actual gameLocal entity; returns
     NULL when the slot is empty/invalid. Scripts target entities through this.
[RU] Переводит номер сущности скрипта (с 1) в реальную сущность gameLocal; NULL
     для пустого/неверного слота. Скрипты работают с сущностями через этот метод.
@param entnum [EN] Entity number (1..MAX_GENTITIES) / [RU] Номер сущности (1..MAX_GENTITIES)
@return [EN] Entity pointer or NULL / [RU] Указатель сущности или NULL
====================
*/
ID_INLINE idEntity *idInterpreter::GetEntity( int entnum ) const{
	assert( entnum <= MAX_GENTITIES );
	if ( ( entnum > 0 ) && ( entnum <= MAX_GENTITIES ) ) {
		return gameLocal.entities[ entnum - 1 ];
	}
	return NULL;
}

/*
================
idInterpreter::GetScriptObject
================
*/
/*
====================
idInterpreter::GetScriptObject
[EN] Returns script object data (fields/methods) attached to entity entnum, or
     NULL if the entity has none; lets scripts manipulate entity variables/AI state.
[RU] Возвращает скриптовый объект (поля/методы) сущности entnum или NULL, если
     его нет; позволяет скриптам менять переменные/AI-состояние сущности.
@param entnum [EN] Entity number / [RU] Номер сущности
@return [EN] Script object pointer or NULL / [RU] Указатель скриптового объекта или NULL
====================
*/
ID_INLINE idScriptObject *idInterpreter::GetScriptObject( int entnum ) const {
	idEntity *ent;

	assert( entnum <= MAX_GENTITIES );
	if ( ( entnum > 0 ) && ( entnum <= MAX_GENTITIES ) ) {
		ent = gameLocal.entities[ entnum - 1 ];
		if ( ent && ent->scriptObject.data ) {
			return &ent->scriptObject;
		}
	}
	return NULL;
}

/*
====================
idInterpreter::NextInstruction
====================
*/
/*
====================
idInterpreter::NextInstruction
[EN] Sets instructionPointer to position-1 so the interpreter loop advances to
     position on its next step; used to implement jumps and branches in script bytecode.
[RU] Ставит instructionPointer в position-1, чтобы цикл интерпретатора на следующем
     шаге перешёл к position; используется для переходов и ветвлений байт-кода.
@param position [EN] Target instruction index / [RU] Целевой индекс инструкции
====================
*/
ID_INLINE void idInterpreter::NextInstruction( int position ) {
	// Before we execute an instruction, we increment instructionPointer,
	// therefore we need to compensate for that here.
	instructionPointer = position - 1;
}

// [EN] End of script interpreter header include guard. / [RU] Конец стража включения заголовка интерпретатора скриптов.
#endif /* !__SCRIPT_INTERPRETER_H__ */
