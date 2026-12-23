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

#ifndef __CVARSYSTEM_H__
#define __CVARSYSTEM_H__

/*
===============================================================================

	[EN] CVar system: "console variables" are named values that can be read
	     and changed from the console, saved to config files and queried from
	     C++ code. This header declares idCVar (one variable) and idCVarSystem
	     (the global registry). The implementation is in CVarSystem.cpp.
	[RU] Система CVar: «консольные переменные» — именованные значения, которые
	     можно читать и менять из консоли, сохранять в конфиг и запрашивать
	     из C++. Здесь объявлены idCVar (одна переменная) и idCVarSystem
	     (глобальный реестр). Реализация находится в CVarSystem.cpp.
	     Термины: cvar — одна такая переменная; static cvar — переменная,
	     объявленная в C++ (её регистрирует движок при старте).

===============================================================================
*/

/*
===============================================================================

	Console Variables (CVars) are used to hold scalar or string variables
	that can be changed or displayed at the console as well as accessed
	directly in code.

	CVars are mostly used to hold settings that can be changed from the
	console or saved to and loaded from configuration files. CVars are also
	occasionally used to communicate information between different modules
	of the program.

	CVars are restricted from having the same names as console commands to
	keep the console interface from being ambiguous.

	CVars can be accessed from the console in three ways:
	cvarName			prints the current value
	cvarName X			sets the value to X if the variable exists
	set cvarName X		as above, but creates the CVar if not present

	CVars may be declared in the global namespace, in classes and in functions.
	However declarations in classes and functions should always be static to
	save space and time. Making CVars static does not change their
	functionality due to their global nature.

	CVars should be contructed only through one of the constructors with name,
	value, flags and description. The name, value and description parameters
	to the constructor have to be static strings, do not use va() or the like
	functions returning a string.

	CVars may be declared multiple times using the same name string. However,
	they will all reference the same value and changing the value of one CVar
	changes the value of all CVars with the same name.

	CVars should always be declared with the correct type flag: CVAR_BOOL,
	CVAR_INTEGER or CVAR_FLOAT. If no such flag is specified the CVar
	defaults to type string. If the CVAR_BOOL flag is used there is no need
	to specify an argument auto-completion function because the CVar gets
	one assigned automatically.

	CVars are automatically range checked based on their type and any min/max
	or valid string set specified in the constructor.

	CVars are always considered cheats except when CVAR_NOCHEAT, CVAR_INIT,
	CVAR_ROM, CVAR_ARCHIVE, CVAR_USERINFO, CVAR_SERVERINFO, CVAR_NETWORKSYNC
	is set.

===============================================================================
*/

/*
====================
[EN] cvarFlags_t: bit flags that describe a cvar's type, owning subsystem and
     behavior. A cvar usually has one type flag (BOOL, INTEGER or FLOAT; with
     none of them it is a string), one subsystem flag (SYSTEM, RENDERER,
     SOUND, GUI, GAME or TOOL) and any number of behavior flags.
[RU] cvarFlags_t: битовые флаги, описывающие тип cvar, подсистему-владельца и
     поведение. Обычно у cvar один флаг типа (BOOL, INTEGER или FLOAT; если
     ни одного — это строка), один флаг подсистемы (SYSTEM, RENDERER, SOUND,
     GUI, GAME или TOOL) и сколько угодно флагов поведения.

[EN] Flag reference:
       CVAR_BOOL / INTEGER / FLOAT - value type and validation mode.
       CVAR_SYSTEM / RENDERER / SOUND / GUI / GAME / TOOL - owner subsystem;
         used by list/reset/filter commands.
       CVAR_USERINFO - value belongs to the local player and is sent to servers.
       CVAR_SERVERINFO - value is sent from a server and shown in menus.
       CVAR_NETWORKSYNC - server synchronises this value to clients.
       CVAR_STATIC - declared in C++ source (not created by the user).
       CVAR_CHEAT / CVAR_NOCHEAT - explicit cheat/not-cheat marking.
       CVAR_INIT - may only be set from the command line at startup.
       CVAR_ROM - read-only for the user (the engine may still force a value).
       CVAR_ARCHIVE - saved to the user's config file (e.g. DoomConfig.cfg).
       CVAR_MODIFIED - value has been changed since it was registered.
     Rule from UpdateCheat(): a cvar is treated as a cheat unless it has at
     least one of NOCHEAT, INIT, ROM, ARCHIVE, USERINFO, SERVERINFO or
     NETWORKSYNC.
[RU] Справка по флагам:
       CVAR_BOOL / INTEGER / FLOAT — тип значения и режим проверки.
       CVAR_SYSTEM / RENDERER / SOUND / GUI / GAME / TOOL — подсистема-владелец;
         используется командами списка/сброса/фильтрации.
       CVAR_USERINFO — значение принадлежит локальному игроку и уходит на сервер.
       CVAR_SERVERINFO — значение приходит с сервера и показывается в меню.
       CVAR_NETWORKSYNC — сервер синхронизирует значение с клиентами.
       CVAR_STATIC — переменная объявлена в C++ (а не создана пользователем).
       CVAR_CHEAT / CVAR_NOCHEAT — явная пометка «чит» / «не чит».
       CVAR_INIT — можно задать только из командной строки при запуске.
       CVAR_ROM — только для чтения пользователем (движок может задать силой).
       CVAR_ARCHIVE — сохраняется в конфиг пользователя (например, DoomConfig.cfg).
       CVAR_MODIFIED — значение изменялось после регистрации.
     Правило из UpdateCheat(): cvar считается читом, пока у него нет хотя бы
     одного из флагов NOCHEAT, INIT, ROM, ARCHIVE, USERINFO, SERVERINFO
     или NETWORKSYNC.
====================
*/
typedef enum {
	CVAR_ALL				= -1,		// all flags
	CVAR_BOOL				= BIT(0),	// variable is a boolean
	CVAR_INTEGER			= BIT(1),	// variable is an integer
	CVAR_FLOAT				= BIT(2),	// variable is a float
	CVAR_SYSTEM				= BIT(3),	// system variable
	CVAR_RENDERER			= BIT(4),	// renderer variable
	CVAR_SOUND				= BIT(5),	// sound variable
	CVAR_GUI				= BIT(6),	// gui variable
	CVAR_GAME				= BIT(7),	// game variable
	CVAR_TOOL				= BIT(8),	// tool variable
	CVAR_USERINFO			= BIT(9),	// sent to servers, available to menu
	CVAR_SERVERINFO			= BIT(10),	// sent from servers, available to menu
	CVAR_NETWORKSYNC		= BIT(11),	// cvar is synced from the server to clients
	CVAR_STATIC				= BIT(12),	// statically declared, not user created
	CVAR_CHEAT				= BIT(13),	// variable is considered a cheat
	CVAR_NOCHEAT			= BIT(14),	// variable is not considered a cheat
	CVAR_INIT				= BIT(15),	// can only be set from the command-line
	CVAR_ROM				= BIT(16),	// display only, cannot be set by user at all
	CVAR_ARCHIVE			= BIT(17),	// set to cause it to be saved to a config file
	CVAR_MODIFIED			= BIT(18)	// set when the variable is modified
} cvarFlags_t;


/*
===============================================================================

	idCVar

===============================================================================
*/

/*
====================
[EN] idCVar: one console variable. A cvar is normally declared as a global or
     static object with a literal name, default value, flags and description.
     Several idCVar objects with the same name share one internal value: after
     registration every wrapper points (through internalVar) at the same
     idInternalCVar stored in idCVarSystem. Always use the Get... and Set... methods
     instead of touching fields directly.
[RU] idCVar: одна консольная переменная. Обычно cvar объявляют глобальным или
     статическим объектом с литеральным именем, значением по умолчанию,
     флагами и описанием. Несколько объектов idCVar с одинаковым именем
     используют одно внутреннее значение: после регистрации все обёртки
     указывают (через internalVar) на один idInternalCVar в idCVarSystem.
     Для доступа всегда используйте методы Get... and Set..., а не поля напрямую.
====================
*/
class idCVar {
public:
	// [EN] Default constructor is intentionally unusable for a plain idCVar:
	//      the assert fires if someone creates idCVar without arguments.
	// [RU] Конструктор по умолчанию намеренно нельзя использовать для простого
	//      idCVar: assert сработает, если создать idCVar без аргументов.
							// Never use the default constructor.
							idCVar( void ) { assert( typeid( this ) != typeid( idCVar ) ); }

							// Always use one of the following constructors.
	/*
	====================
	[EN] idCVar: creates a cvar without a numeric range or fixed string list.
	     @param name [EN] console name (must be a static/literal string) / [RU] имя в консоли (статическая строка)
	     @param value [EN] initial value as text / [RU] начальное значение текстом
	     @param flags [EN] CVAR_* flags (type, subsystem, behavior) / [RU] флаги CVAR_* (тип, подсистема, поведение)
	     @param description [EN] help text shown by listCvars -help / [RU] описание для listCvars -help
	     @param valueCompletion [EN] optional tab-completion callback; for CVAR_BOOL it defaults to Boolean completion / [RU] необязательное автодополнение; для CVAR_BOOL по умолчанию подставляется Boolean
	[RU] idCVar: создаёт cvar без числового диапазона и списка допустимых строк.
	====================
	*/
							idCVar( const char *name, const char *value, int flags, const char *description,
									argCompletion_t valueCompletion = NULL );
	/*
	====================
	[EN] idCVar: creates a numeric cvar with an allowed range [valueMin, valueMax].
	     The range is enforced by idInternalCVar::UpdateValue() when the value is parsed.
	     @param name [EN] console name / [RU] имя в консоли
	     @param value [EN] initial value as text / [RU] начальное значение текстом
	     @param flags [EN] CVAR_* flags, usually including CVAR_INTEGER or CVAR_FLOAT / [RU] флаги CVAR_*, обычно с CVAR_INTEGER или CVAR_FLOAT
	     @param description [EN] help text / [RU] описание
	     @param valueMin [EN] minimum allowed value / [RU] минимальное допустимое значение
	     @param valueMax [EN] maximum allowed value / [RU] максимальное допустимое значение
	     @param valueCompletion [EN] optional tab-completion callback / [RU] необязательное автодополнение
	[RU] idCVar: создаёт числовой cvar с допустимым диапазоном [valueMin, valueMax].
	     Диапазон проверяется в idInternalCVar::UpdateValue() при разборе значения.
	====================
	*/
							idCVar( const char *name, const char *value, int flags, const char *description,
									float valueMin, float valueMax, argCompletion_t valueCompletion = NULL );
	/*
	====================
	[EN] idCVar: creates a string cvar restricted to a NULL-terminated list of
	     allowed values. The stored string is replaced by the closest/allowed entry;
	     valueStrings must stay alive for the lifetime of the cvar.
	     @param name [EN] console name / [RU] имя в консоли
	     @param value [EN] initial value as text / [RU] начальное значение текстом
	     @param flags [EN] CVAR_* flags (normally a string cvar, no BOOL/INTEGER/FLOAT) / [RU] флаги CVAR_* (обычно строковый cvar без BOOL/INTEGER/FLOAT)
	     @param description [EN] help text / [RU] описание
	     @param valueStrings [EN] NULL-terminated array of allowed strings / [RU] массив допустимых строк, завершённый NULL
	     @param valueCompletion [EN] optional tab-completion callback / [RU] необязательное автодополнение
	[RU] idCVar: создаёт строковый cvar, ограниченный списком допустимых значений
	     (массив строк, завершённый NULL). valueStrings должен жить, пока жив cvar.
	====================
	*/
							idCVar( const char *name, const char *value, int flags, const char *description,
									const char **valueStrings, argCompletion_t valueCompletion = NULL );

	// [EN] Virtual destructor: the registry owns idInternalCVar objects and deletes them through this base type.
	// [RU] Виртуальный деструктор: реестр владеет объектами idInternalCVar и удаляет их через базовый тип.
	virtual					~idCVar( void ) {}

	/*
	====================
	[EN] GetName: returns the cvar's console name (from the shared internal variable).
	[RU] GetName: возвращает имя cvar в консоли (из общей внутренней переменной).
	@return [EN] Null-terminated name. [RU] Имя, завершённое нулём.
	====================
	*/
	const char *			GetName( void ) const { return internalVar->name; }
	/*
	====================
	[EN] GetFlags: returns the current CVAR_* flags of the shared internal variable.
	[RU] GetFlags: возвращает текущие флаги CVAR_* общей внутренней переменной.
	@return [EN] Bitmask of CVAR_* flags. [RU] Битовая маска флагов CVAR_*.
	====================
	*/
	int						GetFlags( void ) const { return internalVar->flags; }
	/*
	====================
	[EN] GetDescription: returns the help text shown in cvar listings.
	[RU] GetDescription: возвращает описание для списка cvar.
	@return [EN] Description string. [RU] Строка описания.
	====================
	*/
	const char *			GetDescription( void ) const { return internalVar->description; }
	/*
	====================
	[EN] GetMinValue: returns the lower bound used for numeric range checks.
	[RU] GetMinValue: возвращает нижнюю границу для проверки числового диапазона.
	@return [EN] Minimum value (min >= max means 'no range'). [RU] Минимум (если min >= max — диапазона нет).
	====================
	*/
	float					GetMinValue( void ) const { return internalVar->valueMin; }
	/*
	====================
	[EN] GetMaxValue: returns the upper bound used for numeric range checks.
	[RU] GetMaxValue: возвращает верхнюю границу для проверки числового диапазона.
	@return [EN] Maximum value. [RU] Максимальное значение.
	====================
	*/
	float					GetMaxValue( void ) const { return internalVar->valueMax; }
	/*
	====================
	[EN] GetValueStrings: returns the NULL-terminated allowed-string list, or NULL.
	[RU] GetValueStrings: возвращает список допустимых строк (завершённый NULL) или NULL.
	@return [EN] Pointer to the string array or NULL. [RU] Указатель на массив строк или NULL.
	====================
	*/
	const char **			GetValueStrings( void ) const { return valueStrings; }
	/*
	====================
	[EN] GetValueCompletion: returns the tab-completion callback for this cvar's value.
	[RU] GetValueCompletion: возвращает функцию автодополнения значения cvar.
	@return [EN] Callback pointer or NULL. [RU] Указатель на callback или NULL.
	====================
	*/
	argCompletion_t			GetValueCompletion( void ) const { return valueCompletion; }

	/*
	====================
	[EN] IsModified: tells whether the cvar was changed since registration.
	[RU] IsModified: сообщает, менялся ли cvar после регистрации.
	@return [EN] True if CVAR_MODIFIED is set. [RU] true, если установлен CVAR_MODIFIED.
	====================
	*/
	bool					IsModified( void ) const { return ( internalVar->flags & CVAR_MODIFIED ) != 0; }
	/*
	====================
	[EN] SetModified: marks the shared cvar as modified (sets CVAR_MODIFIED).
	[RU] SetModified: помечает общий cvar как изменённый (ставит CVAR_MODIFIED).

	====================
	*/
	void					SetModified( void ) { internalVar->flags |= CVAR_MODIFIED; }
	/*
	====================
	[EN] ClearModified: clears the CVAR_MODIFIED flag.
	[RU] ClearModified: сбрасывает флаг CVAR_MODIFIED.

	====================
	*/
	void					ClearModified( void ) { internalVar->flags &= ~CVAR_MODIFIED; }

	/*
	====================
	[EN] GetString: returns the current value as a string (the stored text is always kept).
	[RU] GetString: возвращает текущее значение строкой (текст хранится всегда).
	@return [EN] Value text. [RU] Значение в виде текста.
	====================
	*/
	const char *			GetString( void ) const { return internalVar->value; }
	/*
	====================
	[EN] GetBool: interprets the cached integer value as a boolean (non-zero = true).
	[RU] GetBool: трактует кэшированное целое значение как логическое (не ноль = true).
	@return [EN] True when integerValue != 0. [RU] true, если integerValue != 0.
	====================
	*/
	bool					GetBool( void ) const { return ( internalVar->integerValue != 0 ); }
	/*
	====================
	[EN] GetInteger: returns the cached integer value parsed from the string.
	[RU] GetInteger: возвращает кэшированное целое, разобранное из строки.
	@return [EN] Integer value. [RU] Целое значение.
	====================
	*/
	int						GetInteger( void ) const { return internalVar->integerValue; }
	/*
	====================
	[EN] GetFloat: returns the cached floating-point value parsed from the string.
	[RU] GetFloat: возвращает кэшированное дробное значение, разобранное из строки.
	@return [EN] Float value. [RU] Дробное значение.
	====================
	*/
	float					GetFloat( void ) const { return internalVar->floatValue; }

	/*
	====================
	[EN] SetString: forces the value to new text through the internal cvar (range checks happen there).
	[RU] SetString: принудительно задаёт новое текстовое значение через внутренний cvar (там же проверяется диапазон).
	@param value [EN] New value text. [RU] Новое значение текстом.
	====================
	*/
	void					SetString( const char *value ) { internalVar->InternalSetString( value ); }
	/*
	====================
	[EN] SetBool: forces a boolean value (stored as "0" or "1").
	[RU] SetBool: принудительно задаёт логическое значение (хранится как "0" или "1").
	@param value [EN] New boolean value. [RU] Новое логическое значение.
	====================
	*/
	void					SetBool( const bool value ) { internalVar->InternalSetBool( value ); }
	/*
	====================
	[EN] SetInteger: forces an integer value (converted to text and validated).
	[RU] SetInteger: принудительно задаёт целое значение (переводится в текст и проверяется).
	@param value [EN] New integer value. [RU] Новое целое значение.
	====================
	*/
	void					SetInteger( const int value ) { internalVar->InternalSetInteger( value ); }
	/*
	====================
	[EN] SetFloat: forces a float value (converted to text and validated).
	[RU] SetFloat: принудительно задаёт дробное значение (переводится в текст и проверяется).
	@param value [EN] New float value. [RU] Новое дробное значение.
	====================
	*/
	void					SetFloat( const float value ) { internalVar->InternalSetFloat( value ); }

	/*
	====================
	[EN] SetInternalVar: points this wrapper at the shared internal variable.
	     Called by idCVarSystemLocal::Register() after the registry creates or
	     finds the idInternalCVar for this name.
	[RU] SetInternalVar: направляет эту обёртку на общую внутреннюю переменную.
	     Вызывается из idCVarSystemLocal::Register() после того, как реестр
	     создал или нашёл idInternalCVar для этого имени.
	@param cvar [EN] Internal cvar object to read/write through. [RU] Внутренний cvar, через который идут чтение/запись.
	====================
	*/
	void					SetInternalVar( idCVar *cvar ) { internalVar = cvar; }

	/*
	====================
	[EN] RegisterStaticVars: registers every statically declared cvar linked in
	     staticVars with cvarSystem, then marks the list as processed by storing
	     the sentinel value (idCVar *)0xFFFFFFFF. Each DLL that uses idCVar must
	     define its own idCVar::staticVars and call this once during startup.
	[RU] RegisterStaticVars: регистрирует в cvarSystem все статически объявленные
	     cvar из списка staticVars, затем помечает список обработанным
	     значением-стражем (idCVar *)0xFFFFFFFF. Каждая DLL, использующая idCVar,
	     должна определить свой idCVar::staticVars и вызвать этот метод при старте.
	====================
	*/
	static void				RegisterStaticVars( void );

protected:
	// [EN] name: cvar name; must be a literal/static string because only the pointer is stored.
	// [RU] name: имя cvar; строка должна быть литералом/статической, потому что хранится только указатель.
	const char *			name;					// name
	// [EN] value: current value as text; for a registered cvar this points into the shared internal variable.
	// [RU] value: текущее значение текстом; у зарегистрированного cvar указывает на общую внутреннюю переменную.
	const char *			value;					// value
	// [EN] description: help text for listCvars -help.
	// [RU] description: описание для listCvars -help.
	const char *			description;			// description
	// [EN] flags: CVAR_* bitmask (type, subsystem, behavior).
	// [RU] flags: битовая маска CVAR_* (тип, подсистема, поведение).
	int						flags;					// CVAR_? flags
	// [EN] valueMin: lower bound for numeric cvars; valueMin >= valueMax disables range clamping.
	// [RU] valueMin: нижняя граница для числовых cvar; если valueMin >= valueMax, ограничение выключено.
	float					valueMin;				// minimum value
	// [EN] valueMax: upper bound for numeric cvars.
	// [RU] valueMax: верхняя граница для числовых cvar.
	float					valueMax;				// maximum value
	// [EN] valueStrings: optional NULL-terminated list of allowed strings.
	// [RU] valueStrings: необязательный список допустимых строк, завершённый NULL.
	const char **			valueStrings;			// valid value strings
	// [EN] valueCompletion: optional callback that suggests values for Tab completion.
	// [RU] valueCompletion: необязательный callback, предлагающий значения по Tab.
	argCompletion_t			valueCompletion;		// value auto-completion function
	// [EN] integerValue: cached integer/bool/enum-index value, updated by UpdateValue().
	// [RU] integerValue: кэш целого/логического/индекса строки, обновляется в UpdateValue().
	int						integerValue;			// atoi( string )
	// [EN] floatValue: cached floating-point value, updated by UpdateValue().
	// [RU] floatValue: кэш дробного значения, обновляется в UpdateValue().
	float					floatValue;				// atof( value )
	// [EN] internalVar: shared storage; points to this object before registration and to the idInternalCVar in cvarSystem afterwards.
	// [RU] internalVar: общее хранилище; до регистрации указывает на этот объект, после — на idInternalCVar в cvarSystem.
	idCVar *				internalVar;			// internal cvar
	// [EN] next: intrusive linked-list pointer used only while collecting static cvars before registration.
	// [RU] next: указатель односвязного списка, используется только при сборе статических cvar до регистрации.
	idCVar *				next;					// next statically declared cvar

private:
	/*
	====================
	[EN] Init: common constructor helper. Copies the metadata, forces CVAR_STATIC
	     into flags, starts numeric caches at zero, and links the object into the
	     staticVars list. If RegisterStaticVars() already ran, it registers the
	     cvar immediately instead.
	[RU] Init: общий помощник конструкторов. Копирует метаданные, добавляет
	     CVAR_STATIC к флагам, обнуляет числовые кэши и добавляет объект в список
	     staticVars. Если RegisterStaticVars() уже выполнялся — регистрирует
	     cvar сразу.
	@param name [EN] console name / [RU] имя в консоли
	@param value [EN] initial value text / [RU] начальное значение текстом
	@param flags [EN] CVAR_* flags / [RU] флаги CVAR_*
	@param description [EN] help text / [RU] описание
	@param valueMin [EN] minimum numeric value / [RU] минимальное числовое значение
	@param valueMax [EN] maximum numeric value / [RU] максимальное числовое значение
	@param valueStrings [EN] allowed strings or NULL / [RU] допустимые строки или NULL
	@param valueCompletion [EN] completion callback or NULL / [RU] callback автодополнения или NULL
	====================
	*/
	void					Init( const char *name, const char *value, int flags, const char *description,
									float valueMin, float valueMax, const char **valueStrings, argCompletion_t valueCompletion );

	// [EN] InternalSet* hooks: overridden by idInternalCVar to validate/convert a new value.
	//      On the base idCVar they do nothing (an unregistered cvar cannot be changed yet).
	// [RU] Хуки InternalSet*: переопределяются в idInternalCVar для проверки/преобразования значения.
	//      В базовом idCVar они ничего не делают (незарегистрированный cvar ещё нельзя менять).
	virtual void			InternalSetString( const char *newValue ) {}
	virtual void			InternalSetBool( const bool newValue ) {}
	virtual void			InternalSetInteger( const int newValue ) {}
	virtual void			InternalSetFloat( const float newValue ) {}

	// [EN] staticVars: head of the per-module list of statically constructed cvars;
	//      set to (idCVar *)0xFFFFFFFF after RegisterStaticVars() has processed it.
	// [RU] staticVars: голова списка статических cvar модуля; после обработки
	//      в RegisterStaticVars() устанавливается в (idCVar *)0xFFFFFFFF.
	static idCVar *			staticVars;
};

/*
====================
[EN] idCVar (inline constructor): delegates to Init with no range (min=1,
     max=-1) and no string list. If the cvar is CVAR_BOOL and no completion was
     supplied, tab completion automatically suggests true/false values.
[RU] idCVar (inline-конструктор): вызывает Init без диапазона (min=1, max=-1)
     и без списка строк. Если cvar имеет CVAR_BOOL и автодополнение не задано,
     по Tab автоматически подставляются логические значения.
@param name [EN] console name / [RU] имя в консоли
@param value [EN] initial value text / [RU] начальное значение текстом
@param flags [EN] CVAR_* flags / [RU] флаги CVAR_*
@param description [EN] help text / [RU] описание
@param valueCompletion [EN] optional completion callback / [RU] необязательный callback автодополнения
====================
*/
ID_INLINE idCVar::idCVar( const char *name, const char *value, int flags, const char *description,
							argCompletion_t valueCompletion ) {
	if ( !valueCompletion && ( flags & CVAR_BOOL ) ) {
		valueCompletion = idCmdSystem::ArgCompletion_Boolean;
	}
	Init( name, value, flags, description, 1, -1, NULL, valueCompletion );
}

/*
====================
[EN] idCVar (inline constructor): numeric-range overload; passes valueMin and
     valueMax to Init and leaves valueStrings as NULL.
[RU] idCVar (inline-конструктор): перегрузка с числовым диапазоном; передаёт
     valueMin и valueMax в Init, список строк остаётся NULL.
@param name [EN] console name / [RU] имя в консоли
@param value [EN] initial value text / [RU] начальное значение текстом
@param flags [EN] CVAR_* flags / [RU] флаги CVAR_*
@param description [EN] help text / [RU] описание
@param valueMin [EN] minimum allowed value / [RU] минимальное допустимое значение
@param valueMax [EN] maximum allowed value / [RU] максимальное допустимое значение
@param valueCompletion [EN] optional completion callback / [RU] необязательный callback автодополнения
====================
*/
ID_INLINE idCVar::idCVar( const char *name, const char *value, int flags, const char *description,
							float valueMin, float valueMax, argCompletion_t valueCompletion ) {
	Init( name, value, flags, description, valueMin, valueMax, NULL, valueCompletion );
}

/*
====================
[EN] idCVar (inline constructor): fixed-string-list overload; passes
     valueStrings to Init and disables numeric range checking (min=1, max=-1).
[RU] idCVar (inline-конструктор): перегрузка со списком допустимых строк;
     передаёт valueStrings в Init и отключает числовой диапазон (min=1, max=-1).
@param name [EN] console name / [RU] имя в консоли
@param value [EN] initial value text / [RU] начальное значение текстом
@param flags [EN] CVAR_* flags / [RU] флаги CVAR_*
@param description [EN] help text / [RU] описание
@param valueStrings [EN] NULL-terminated list of allowed strings / [RU] список допустимых строк, завершённый NULL
@param valueCompletion [EN] optional completion callback / [RU] необязательный callback автодополнения
====================
*/
ID_INLINE idCVar::idCVar( const char *name, const char *value, int flags, const char *description,
							const char **valueStrings, argCompletion_t valueCompletion ) {
	Init( name, value, flags, description, 1, -1, valueStrings, valueCompletion );
}


/*
===============================================================================

	idCVarSystem

===============================================================================
*/

/*
====================
[EN] idCVarSystem: abstract interface of the global cvar registry (the single
     instance is reachable through the global pointer cvarSystem). It stores
     one idInternalCVar per unique name, resolves duplicate declarations,
     handles console commands like "set"/"toggle"/"reset", writes archived cvars
     to config files and copies info cvars to/from dictionaries.
[RU] idCVarSystem: абстрактный интерфейс глобального реестра cvar (единственный
     экземпляр доступен через глобальный указатель cvarSystem). Хранит один
     idInternalCVar на уникальное имя, разруливает повторные объявления,
     обслуживает команды set/toggle/reset, записывает архивные cvar в конфиг
     и копирует info-cvar в словари и обратно.
====================
*/
class idCVarSystem {
public:
	virtual					~idCVarSystem( void ) {}

	// [EN] Init: resets modified flags and registers the built-in cvar commands
	//      (toggle, set, sets, setu, sett, seta, reset, listCvars, cvar_restart).
	// [RU] Init: сбрасывает флаги изменений и регистрирует встроенные команды
	//      (toggle, set, sets, setu, sett, seta, reset, listCvars, cvar_restart).
	virtual void			Init( void ) = 0;
	// [EN] Shutdown: deletes all internal cvars and clears the lookup index.
	// [RU] Shutdown: удаляет все внутренние cvar и очищает индекс поиска.
	virtual void			Shutdown( void ) = 0;
	// [EN] IsInitialized: returns true between Init() and Shutdown().
	// [RU] IsInitialized: возвращает true между Init() и Shutdown().
	virtual bool			IsInitialized( void ) const = 0;

							// Registers a CVar.
	/*
	====================
	[EN] Register: registers a statically declared idCVar. If a cvar with the
	     same name already exists, the existing internal cvar is updated (and
	     warnings are printed for conflicting declarations); otherwise a new
	     idInternalCVar is created. The wrapper's internalVar is redirected to
	     the shared object.
	[RU] Register: регистрирует статически объявленный idCVar. Если cvar с таким
	     именем уже есть, обновляется существующий внутренний cvar (при
	     конфликтующих объявлениях выводятся предупреждения); иначе создаётся
	     новый idInternalCVar. internalVar обёртки перенаправляется на общий объект.
	@param cvar [EN] Static cvar wrapper to register. [RU] Статическая обёртка cvar для регистрации.
	====================
	*/
	virtual void			Register( idCVar *cvar ) = 0;

							// Finds the CVar with the given name.
							// Returns NULL if there is no CVar with the given name.
	/*
	====================
	[EN] Find: looks up a cvar by name (case-insensitive).
	[RU] Find: ищет cvar по имени (без учёта регистра).
	@param name [EN] Cvar name. [RU] Имя cvar.
	@return [EN] Pointer to the internal cvar, or NULL if not found. [RU] Указатель на внутренний cvar или NULL.
	====================
	*/
	virtual idCVar *		Find( const char *name ) = 0;

							// Sets the value of a CVar by name.
	/*
	====================
	[EN] SetCVarString: sets a cvar by name, creating a user (non-static) cvar if it does not exist yet.
	[RU] SetCVarString: задаёт cvar по имени; если его ещё нет, создаёт пользовательский (не static) cvar.
	@param name [EN] cvar name / [RU] имя cvar
	@param value [EN] new value text / [RU] новое значение текстом
	@param flags [EN] optional extra CVAR_* flags for a newly created cvar / [RU] необязательные дополнительные флаги CVAR_* для нового cvar
	====================
	*/
	virtual void			SetCVarString( const char *name, const char *value, int flags = 0 ) = 0;
	/*
	====================
	[EN] SetCVarBool: sets a cvar from a boolean (converted to "0"/"1").
	[RU] SetCVarBool: задаёт cvar логическим значением (переводится в "0"/"1").
	@param name [EN] cvar name / [RU] имя cvar
	@param value [EN] new boolean value / [RU] новое логическое значение
	@param flags [EN] optional extra CVAR_* flags for a newly created cvar / [RU] необязательные дополнительные флаги CVAR_* для нового cvar
	====================
	*/
	virtual void			SetCVarBool( const char *name, const bool value, int flags = 0 ) = 0;
	/*
	====================
	[EN] SetCVarInteger: sets a cvar from an integer.
	[RU] SetCVarInteger: задаёт cvar целым значением.
	@param name [EN] cvar name / [RU] имя cvar
	@param value [EN] new integer value / [RU] новое целое значение
	@param flags [EN] optional extra CVAR_* flags for a newly created cvar / [RU] необязательные дополнительные флаги CVAR_* для нового cvar
	====================
	*/
	virtual void			SetCVarInteger( const char *name, const int value, int flags = 0 ) = 0;
	/*
	====================
	[EN] SetCVarFloat: sets a cvar from a float.
	[RU] SetCVarFloat: задаёт cvar дробным значением.
	@param name [EN] cvar name / [RU] имя cvar
	@param value [EN] new float value / [RU] новое дробное значение
	@param flags [EN] optional extra CVAR_* flags for a newly created cvar / [RU] необязательные дополнительные флаги CVAR_* для нового cvar
	====================
	*/
	virtual void			SetCVarFloat( const char *name, const float value, int flags = 0 ) = 0;

							// Gets the value of a CVar by name.
	/*
	====================
	[EN] GetCVarString: reads a cvar as text.
	[RU] GetCVarString: читает cvar как текст.
	@param name [EN] Cvar name. [RU] Имя cvar.
	@return [EN] Value text, or "" if the cvar does not exist. [RU] Значение текстом или "", если cvar не найден.
	====================
	*/
	virtual const char *	GetCVarString( const char *name ) const = 0;
	/*
	====================
	[EN] GetCVarBool: reads a cvar as a boolean.
	[RU] GetCVarBool: читает cvar как логическое значение.
	@param name [EN] Cvar name. [RU] Имя cvar.
	@return [EN] True if non-zero, false if zero or missing. [RU] true при ненулевом значении, false при нуле или отсутствии.
	====================
	*/
	virtual bool			GetCVarBool( const char *name ) const = 0;
	/*
	====================
	[EN] GetCVarInteger: reads a cvar as an integer.
	[RU] GetCVarInteger: читает cvar как целое.
	@param name [EN] Cvar name. [RU] Имя cvar.
	@return [EN] Integer value, or 0 if missing. [RU] Целое значение или 0, если cvar не найден.
	====================
	*/
	virtual int				GetCVarInteger( const char *name ) const = 0;
	/*
	====================
	[EN] GetCVarFloat: reads a cvar as a float.
	[RU] GetCVarFloat: читает cvar как дробное.
	@param name [EN] Cvar name. [RU] Имя cvar.
	@return [EN] Float value, or 0.0f if missing. [RU] Дробное значение или 0.0f, если cvar не найден.
	====================
	*/
	virtual float			GetCVarFloat( const char *name ) const = 0;

							// Called by the command system when argv(0) doesn't match a known command.
							// Returns true if argv(0) is a variable reference and prints or changes the CVar.
	/*
	====================
	[EN] Command: called by idCmdSystem when the first token is not a registered
	     command. If the token names an existing cvar: with one argument it
	     prints value/default/description, with more arguments it sets the value.
	[RU] Command: вызывается из idCmdSystem, когда первый токен не совпал с
	     зарегистрированной командой. Если токен — имя существующего cvar: с
	     одним аргументом печатает значение/умолчание/описание, с несколькими —
	     меняет значение.
	@param args [EN] Tokenized command line; args[0] is the cvar name. [RU] Разобранная строка команды; args[0] — имя cvar.
	@return [EN] True if args[0] was a cvar (handled), false otherwise. [RU] true, если args[0] — cvar (обработано), иначе false.
	====================
	*/
	virtual bool			Command( const idCmdArgs &args ) = 0;

							// Command and argument completion using callback for each valid string.
	/*
	====================
	[EN] CommandCompletion: calls callback with every registered cvar name.
	[RU] CommandCompletion: вызывает callback для имени каждого зарегистрированного cvar.
	@param callback [EN] Receives one candidate name per call. [RU] Получает одно имя-кандидат за вызов.
	====================
	*/
	virtual void			CommandCompletion( void(*callback)( const char *s ) ) = 0;
	/*
	====================
	[EN] ArgCompletion: finds the cvar named by the first token and invokes its
	     valueCompletion callback to suggest argument values.
	[RU] ArgCompletion: находит cvar по первому токену и вызывает его
	     valueCompletion для подсказки значений аргумента.
	@param cmdString [EN] Current command line being completed. [RU] Текущая строка команды для автодополнения.
	@param callback [EN] Receives each suggested completion string. [RU] Получает каждый вариант автодополнения.
	====================
	*/
	virtual void			ArgCompletion( const char *cmdString, void(*callback)( const char *s ) ) = 0;

							// Sets/gets/clears modified flags that tell what kind of CVars have changed.
	// [EN] SetModifiedFlags: ORs flags into the global "what changed" mask
	//      (for example CVAR_ARCHIVE so config files get rewritten).
	// [RU] SetModifiedFlags: добавляет флаги в глобальную маску «что изменилось»
	//      (например, CVAR_ARCHIVE, чтобы конфиг был перезаписан).
	virtual void			SetModifiedFlags( int flags ) = 0;
	// [EN] GetModifiedFlags: returns the accumulated modified-flags mask.
	// [RU] GetModifiedFlags: возвращает накопленную маску изменённых флагов.
	virtual int				GetModifiedFlags( void ) const = 0;
	// [EN] ClearModifiedFlags: removes flags from the accumulated mask after
	//      the changed data has been saved.
	// [RU] ClearModifiedFlags: убирает флаги из накопленной маски после
	//      сохранения изменённых данных.
	virtual void			ClearModifiedFlags( int flags ) = 0;

							// Resets variables with one of the given flags set.
	// [EN] ResetFlaggedVariables: resets every cvar that has any of the given
	//      flags back to its default (reset) value, bypassing ROM/INIT checks.
	// [RU] ResetFlaggedVariables: сбрасывает каждый cvar с любым из указанных
	//      флагов к значению по умолчанию (reset), игнорируя ROM/INIT.
	virtual void			ResetFlaggedVariables( int flags ) = 0;

							// Removes auto-completion from the flagged variables.
	// [EN] RemoveFlaggedAutoCompletion: disables value completion on all cvars
	//      carrying any of the given flags.
	// [RU] RemoveFlaggedAutoCompletion: отключает автодополнение значений у всех
	//      cvar с любым из указанных флагов.
	virtual void			RemoveFlaggedAutoCompletion( int flags ) = 0;

							// Writes variables with one of the given flags set to the given file.
	/*
	====================
	[EN] WriteFlaggedVariables: writes "setCmd name \"value\"" lines for every
	     cvar that has any of the given flags (used to save configs).
	[RU] WriteFlaggedVariables: пишет строки "setCmd имя \"значение\"" для каждого
	     cvar с любым из указанных флагов (используется для сохранения конфигов).
	@param flags [EN] Flag mask selecting cvars (e.g. CVAR_ARCHIVE). [RU] Маска флагов для отбора cvar (например, CVAR_ARCHIVE).
	@param setCmd [EN] Command word to write: "set", "seta", "sets" or "setu". [RU] Команда для записи: "set", "seta", "sets" или "setu".
	@param f [EN] Open text file receiving the lines. [RU] Открытый текстовый файл для записи.
	====================
	*/
	virtual void			WriteFlaggedVariables( int flags, const char *setCmd, idFile *f ) const = 0;

							// Moves CVars to and from dictionaries.
	/*
	====================
	[EN] MoveCVarsToDict: copies all cvars selected by flags into a static
	     dictionary (name -> value) and returns it. The dictionary is reused on
	     every call, so copy what you need before calling again.
	[RU] MoveCVarsToDict: копирует все выбранные флагами cvar в статический
	     словарь (имя -> значение) и возвращает его. Словарь переиспользуется,
	     поэтому копируйте нужное до следующего вызова.
	@param flags [EN] Flag mask, e.g. CVAR_USERINFO or CVAR_SERVERINFO. [RU] Маска флагов, например CVAR_USERINFO или CVAR_SERVERINFO.
	@return [EN] Pointer to the shared dictionary. [RU] Указатель на общий словарь.
	====================
	*/
	virtual const idDict *	MoveCVarsToDict( int flags ) const = 0;
	/*
	====================
	[EN] SetCVarsFromDict: applies "name -> value" entries from a dictionary to
	     existing cvars as if they came from the server (bypasses normal
	     multiplayer client restrictions).
	[RU] SetCVarsFromDict: применяет пары "имя -> значение" из словаря к
	     существующим cvar как значения, пришедшие с сервера (обходя обычные
	     ограничения мультиплеерного клиента).
	@param dict [EN] Dictionary of cvar names and values. [RU] Словарь имён и значений cvar.
	====================
	*/
	virtual void			SetCVarsFromDict( const idDict &dict ) = 0;
};

// [EN] Global pointer to the single cvar registry; points at localCVarSystem in CVarSystem.cpp.
// [RU] Глобальный указатель на единственный реестр cvar; указывает на localCVarSystem из CVarSystem.cpp.
extern idCVarSystem *		cvarSystem;


/*
===============================================================================

	CVar Registration

	Each DLL using CVars has to declare a private copy of the static variable
	idCVar::staticVars like this: idCVar * idCVar::staticVars = NULL;
	Furthermore idCVar::RegisterStaticVars() has to be called after the
	cvarSystem pointer is set when the DLL is first initialized.

===============================================================================
*/

/*
====================
[EN] idCVar::Init: common initialization for all idCVar constructors. Stores
     the metadata, adds CVAR_STATIC, zeroes cached numbers, points internalVar
     at itself and prepends the object to staticVars. If staticVars already
     holds the 0xFFFFFFFF sentinel (RegisterStaticVars ran earlier), the cvar is
     registered with cvarSystem immediately.
[RU] idCVar::Init: общая инициализация всех конструкторов idCVar. Сохраняет
     метаданные, добавляет CVAR_STATIC, обнуляет числовые кэши, направляет
     internalVar на себя и добавляет объект в начало staticVars. Если в
     staticVars уже стоит страж 0xFFFFFFFF (RegisterStaticVars вызывался
     раньше), cvar сразу регистрируется в cvarSystem.
@param name [EN] console name (static string) / [RU] имя в консоли (статическая строка)
@param value [EN] initial value text (static string) / [RU] начальное значение текстом (статическая строка)
@param flags [EN] CVAR_* flags / [RU] флаги CVAR_*
@param description [EN] help text (static string) / [RU] описание (статическая строка)
@param valueMin [EN] lower numeric bound / [RU] нижняя граница диапазона
@param valueMax [EN] upper numeric bound / [RU] верхняя граница диапазона
@param valueStrings [EN] allowed string list or NULL / [RU] список допустимых строк или NULL
@param valueCompletion [EN] completion callback or NULL / [RU] callback автодополнения или NULL
====================
*/
ID_INLINE void idCVar::Init( const char *name, const char *value, int flags, const char *description,
							float valueMin, float valueMax, const char **valueStrings, argCompletion_t valueCompletion ) {
	this->name = name;
	this->value = value;
	this->flags = flags;
	this->description = description;
	this->flags = flags | CVAR_STATIC;
	this->valueMin = valueMin;
	this->valueMax = valueMax;
	this->valueStrings = valueStrings;
	this->valueCompletion = valueCompletion;
	this->integerValue = 0;
	this->floatValue = 0.0f;
	this->internalVar = this;
	if ( staticVars != (idCVar *)0xFFFFFFFF ) {
		this->next = staticVars;
		staticVars = this;
	} else {
		cvarSystem->Register( this );
	}
}

/*
====================
[EN] idCVar::RegisterStaticVars: walks the staticVars list and registers every
     cvar with cvarSystem, then replaces the list head with the sentinel
     (idCVar *)0xFFFFFFFF so later-constructed cvars self-register immediately
     and repeated calls do nothing.
[RU] idCVar::RegisterStaticVars: обходит список staticVars и регистрирует
     каждый cvar в cvarSystem, затем заменяет голову списка стражем
     (idCVar *)0xFFFFFFFF, чтобы созданные позже cvar регистрировались сразу,
     а повторные вызовы ничего не делали.
====================
*/
ID_INLINE void idCVar::RegisterStaticVars( void ) {
	if ( staticVars != (idCVar *)0xFFFFFFFF ) {
		for ( idCVar *cvar = staticVars; cvar; cvar = cvar->next ) {
			cvarSystem->Register( cvar );
		}
		staticVars = (idCVar *)0xFFFFFFFF;
	}
}

#endif /* !__CVARSYSTEM_H__ */
