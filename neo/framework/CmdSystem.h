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

#ifndef __CMDSYSTEM_H__
#define __CMDSYSTEM_H__

/*
===============================================================================

	[EN] Console command execution and command text buffering. Any number of
	     commands can be added during a frame from different sources (key
	     bindings, console input, exec'ed text files). Execution splits a
	     null-terminated string into tokens and dispatches the first token to
	     a registered command function.
	[RU] Выполнение консольных команд и буферизация текста команд. За кадр
	     команды могут добавляться из разных источников (привязки клавиш,
	     ввод в консоли, выполняемые текстовые файлы). При выполнении строка
	     разбивается на токены, и первый токен ищется среди зарегистрированных
	     команд.

===============================================================================
*/

// [EN] Command category flags: they restrict in which context a command may run.
// [RU] Флаги категорий команд: ограничивают, в каком контексте команда доступна.
typedef enum {
	CMD_FL_ALL				= -1,		// [EN] all flags set / [RU] все флаги установлены
	CMD_FL_CHEAT			= BIT(0),	// [EN] command is considered a cheat / [RU] команда считается читом
	CMD_FL_SYSTEM			= BIT(1),	// [EN] system command / [RU] системная команда
	CMD_FL_RENDERER			= BIT(2),	// [EN] renderer command / [RU] команда рендерера
	CMD_FL_SOUND			= BIT(3),	// [EN] sound command / [RU] команда звука
	CMD_FL_GAME				= BIT(4),	// [EN] game command / [RU] игровая команда
	CMD_FL_TOOL				= BIT(5)	// [EN] tool command / [RU] команда инструментов
} cmdFlags_t;

// [EN] Where to place buffered command text. / [RU] Куда поместить буферизованный текст команды.
typedef enum {
	CMD_EXEC_NOW,		// [EN] execute immediately, do not return until completed / [RU] выполнить сразу, не возвращаться до завершения
	CMD_EXEC_INSERT,	// [EN] insert at current buffer position, do not run yet / [RU] вставить в текущую позицию буфера, пока не выполнять
	CMD_EXEC_APPEND		// [EN] append to end of command buffer (normal case) / [RU] добавить в конец буфера команд (обычный случай)
} cmdExecution_t;

// [EN] Pointer to a command handler; receives tokenized arguments.
// [RU] Указатель на обработчик команды; получает разобранные на токены аргументы.
typedef void (*cmdFunction_t)( const idCmdArgs &args );

// [EN] Tab-completion provider: calls callback for every possible completion.
// [RU] Поставщик автодополнения: вызывает callback для каждого варианта.
typedef void (*argCompletion_t)( const idCmdArgs &args, void(*callback)( const char *s ) );


/*
 * [EN] Abstract interface of the command system singleton (`cmdSystem`).
 *      Real implementation lives in CmdSystem.cpp.
 * [RU] Абстрактный интерфейс синглтона командной системы (`cmdSystem`).
 *      Реализация находится в CmdSystem.cpp.
 */
class idCmdSystem {
public:
	virtual				~idCmdSystem( void ) {}

	/* [EN] Initialises the command system (and built-in commands). / [RU] Инициализирует систему команд (и встроенные команды). */
	virtual void		Init( void ) = 0;
	/* [EN] Shuts the command system down and frees commands/buffer. / [RU] Останавливает систему команд, освобождает команды/буфер. */
	virtual void		Shutdown( void ) = 0;

	/*
	 * [EN] Registers a console command.
	 * [RU] Регистрирует консольную команду.
	 * @param cmdName       [EN] command name typed in console / [RU] имя команды в консоли
	 * @param function      [EN] handler invoked with arguments / [RU] обработчик, вызываемый с аргументами
	 * @param flags         [EN] CMD_FL_* flags / [RU] флаги CMD_FL_*
	 * @param description   [EN] help text for completion / [RU] описание для подсказки/автодополнения
	 * @param argCompletion [EN] optional tab-completion callback / [RU] необязательный обработчик автодополнения
	 */
	virtual void		AddCommand( const char *cmdName, cmdFunction_t function, int flags, const char *description, argCompletion_t argCompletion = NULL ) = 0;
	/*
	 * [EN] Removes a command by name.
	 * [RU] Удаляет команду по имени.
	 * @param cmdName [EN] registered command name / [RU] имя зарегистрированной команды
	 */
	virtual void		RemoveCommand( const char *cmdName ) = 0;
	/*
	 * [EN] Removes all commands that have any of the given flags set.
	 * [RU] Удаляет все команды, у которых установлен любой из указанных флагов.
	 * @param flags [EN] bitmask of CMD_FL_* / [RU] битовая маска CMD_FL_*
	 */
	virtual void		RemoveFlaggedCommands( int flags ) = 0;

	/*
	 * [EN] Enumerates matching command names via callback (for completion UI).
	 * [RU] Перечисляет подходящие имена команд через callback (для автодополнения).
	 * @param callback [EN] called for each completion candidate / [RU] вызывается для каждого варианта
	 */
	virtual void		CommandCompletion( void(*callback)( const char *s ) ) = 0;
	/*
	 * [EN] Enumerates argument completions for the given command text.
	 * [RU] Перечисляет варианты аргументов для указанного текста команды.
	 * @param cmdString [EN] current command line / [RU] текущая строка команды
	 * @param callback  [EN] called for each candidate argument / [RU] вызывается для каждого варианта аргумента
	 */
	virtual void		ArgCompletion( const char *cmdString, void(*callback)( const char *s ) ) = 0;

	/*
	 * [EN] Adds command text to the command buffer (without appending '\n').
	 * [RU] Добавляет текст команды в буфер команд (без добавления '\n').
	 * @param exec [EN] CMD_EXEC_NOW/INSERT/APPEND placement policy / [RU] политика размещения CMD_EXEC_NOW/INSERT/APPEND
	 * @param text [EN] command text (may contain several lines) / [RU] текст команд (может содержать несколько строк)
	 */
	virtual void		BufferCommandText( cmdExecution_t exec, const char *text ) = 0;
	/*
	 * [EN] Executes complete lines (\n, \r or ; terminated) from the command
	 *      buffer until the buffer is empty. Usually called once per frame.
	 * [RU] Выполняет завершённые строки (с \n, \r или ;) из буфера команд,
	 *      пока буфер не опустеет. Обычно вызывается раз в кадр.
	 */
	virtual void		ExecuteCommandBuffer( void ) = 0;

	/*
	 * [EN] Generic completion of files with given extensions inside a folder.
	 * [RU] Общее автодополнение файлов с заданными расширениями в папке.
	 * @param args        [EN] current command arguments / [RU] текущие аргументы команды
	 * @param callback    [EN] called for every found file / [RU] вызывается для каждого найденного файла
	 * @param folder      [EN] folder prefix to scan / [RU] префикс папки для поиска
	 * @param stripFolder [EN] remove folder prefix from result / [RU] убрать префикс папки из результата
	 * @param ...         [EN] NULL-terminated list of extensions / [RU] список расширений, завершённый NULL
	 */
	virtual void		ArgCompletion_FolderExtension( const idCmdArgs &args, void(*callback)( const char *s ), const char *folder, bool stripFolder, ... ) = 0;
	/*
	 * [EN] Completion of declaration names of one declaration type.
	 * [RU] Автодополнение имён деклараций заданного типа.
	 * @param args     [EN] current arguments / [RU] текущие аргументы
	 * @param callback [EN] called for each declaration name / [RU] вызывается для каждого имени декларации
	 * @param type     [EN] declType_t value / [RU] значение declType_t
	 */
	virtual void		ArgCompletion_DeclName( const idCmdArgs &args, void(*callback)( const char *s ), int type ) = 0;

	/*
	 * [EN] Adds already-tokenized arguments as a command (CMD_EXEC_NOW or APPEND only).
	 * [RU] Добавляет уже разобранные аргументы как команду (только CMD_EXEC_NOW или APPEND).
	 * @param exec [EN] execution placement / [RU] способ размещения
	 * @param args [EN] tokenized command and arguments / [RU] разобранные команда и аргументы
	 */
	virtual void		BufferCommandArgs( cmdExecution_t exec, const idCmdArgs &args ) = 0;

	/*
	 * [EN] Requests engine reload on the next command run and stores a command
	 *      to execute after the reload.
	 * [RU] Запрашивает перезагрузку движка при следующем выполнении команд и
	 *      запоминает команду для выполнения после перезагрузки.
	 * @param args [EN] command arguments / [RU] аргументы команды
	 */
	virtual void		SetupReloadEngine( const idCmdArgs &args ) = 0;
	/* [EN] Returns true if a reload was requested and applies it. / [RU] Возвращает true, если перезагрузка запрошена, и применяет её. */
	virtual bool		PostReloadEngine( void ) = 0;

	// [EN] Built-in argument completers. / [RU] Встроенные функции автодополнения аргументов.
	/*
	 * [EN] Suggests "0" and "1" for a boolean cvar/command argument.
	 * [RU] Предлагает "0" и "1" для булева аргумента.
	 * @param args     [EN] current arguments (Argv(0) is command) / [RU] аргументы (Argv(0) — команда)
	 * @param callback [EN] completion sink / [RU] приёмник вариантов
	 */
	static void			ArgCompletion_Boolean( const idCmdArgs &args, void(*callback)( const char *s ) );
	/*
	 * [EN] Suggests every integer in [min, max].
	 * [RU] Предлагает каждое целое в диапазоне [min, max].
	 * @tparam min [EN] lowest value / [RU] нижняя граница
	 * @tparam max [EN] highest value / [RU] верхняя граница
	 * @param args     [EN] current arguments / [RU] текущие аргументы
	 * @param callback [EN] completion sink / [RU] приёмник вариантов
	 */
	template<int min,int max>
	static void			ArgCompletion_Integer( const idCmdArgs &args, void(*callback)( const char *s ) );
	/*
	 * [EN] Suggests strings from a static NULL-terminated string array.
	 * [RU] Предлагает строки из статического массива строк с NULL в конце.
	 * @tparam strings [EN] pointer to array of C strings / [RU] указатель на массив C-строк
	 * @param args     [EN] current arguments / [RU] текущие аргументы
	 * @param callback [EN] completion sink / [RU] приёмник вариантов
	 */
	template<const char **strings>
	static void			ArgCompletion_String( const idCmdArgs &args, void(*callback)( const char *s ) );
	/*
	 * [EN] Suggests declaration names of a fixed declaration type.
	 * [RU] Предлагает имена деклараций заданного типа.
	 * @tparam type [EN] declType_t value / [RU] значение declType_t
	 * @param args     [EN] current arguments / [RU] текущие аргументы
	 * @param callback [EN] completion sink / [RU] приёмник вариантов
	 */
	template<int type>
	static void			ArgCompletion_Decl( const idCmdArgs &args, void(*callback)( const char *s ) );
	/* [EN] Suggests file names in the mod/game folders. / [RU] Предлагает имена файлов в папках игры. */
	static void			ArgCompletion_FileName( const idCmdArgs &args, void(*callback)( const char *s ) );
	/* [EN] Suggests .map files in maps/. / [RU] Предлагает .map-файлы в maps/. */
	static void			ArgCompletion_MapName( const idCmdArgs &args, void(*callback)( const char *s ) );
	/* [EN] Suggests model files (.lwo/.ase/.md5mesh/.ma) in models/. / [RU] Предлагает файлы моделей (.lwo/.ase/.md5mesh/.ma) в models/. */
	static void			ArgCompletion_ModelName( const idCmdArgs &args, void(*callback)( const char *s ) );
	/* [EN] Suggests sound files (.wav/.ogg) in sound/. / [RU] Предлагает звуковые файлы (.wav/.ogg) в sound/. */
	static void			ArgCompletion_SoundName( const idCmdArgs &args, void(*callback)( const char *s ) );
	/* [EN] Suggests image files (.tga/.dds/.jpg/.pcx). / [RU] Предлагает файлы изображений (.tga/.dds/.jpg/.pcx). */
	static void			ArgCompletion_ImageName( const idCmdArgs &args, void(*callback)( const char *s ) );
	/* [EN] Suggests video files (.roq) in video/. / [RU] Предлагает видео (.roq) в video/. */
	static void			ArgCompletion_VideoName( const idCmdArgs &args, void(*callback)( const char *s ) );
	/* [EN] Suggests config files (.cfg). / [RU] Предлагает конфиги (.cfg). */
	static void			ArgCompletion_ConfigName( const idCmdArgs &args, void(*callback)( const char *s ) );
	/* [EN] Suggests save games (.save). / [RU] Предлагает сохранения (.save). */
	static void			ArgCompletion_SaveGame( const idCmdArgs &args, void(*callback)( const char *s ) );
	/* [EN] Suggests demo files (.demo) in demos/. / [RU] Предлагает демки (.demo) в demos/. */
	static void			ArgCompletion_DemoName( const idCmdArgs &args, void(*callback)( const char *s ) );
};

// [EN] Global command system pointer, created during engine init. / [RU] Глобальный указатель командной системы, создаётся при инициализации движка.
extern idCmdSystem *	cmdSystem;


/*
 * [EN] Suggests "0" and "1" for the command's first argument.
 * [RU] Предлагает "0" и "1" для первого аргумента команды.
 * @param args     [EN] command arguments; Argv(0) is command name / [RU] аргументы; Argv(0) — имя команды
 * @param callback [EN] receives each completion string / [RU] получает каждую строку-вариант
 */
ID_INLINE void idCmdSystem::ArgCompletion_Boolean( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	callback( va( "%s 0", args.Argv( 0 ) ) );
	callback( va( "%s 1", args.Argv( 0 ) ) );
}

/*
 * [EN] Suggests integers min..max appended to the command name.
 * [RU] Предлагает целые min..max, дописанные к имени команды.
 * @tparam min [EN] starting integer / [RU] начальное целое
 * @tparam max [EN] ending integer / [RU] конечное целое
 * @param args     [EN] command arguments / [RU] аргументы команды
 * @param callback [EN] completion sink / [RU] приёмник вариантов
 */
template<int min,int max> ID_STATIC_TEMPLATE ID_INLINE void idCmdSystem::ArgCompletion_Integer( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	for ( int i = min; i <= max; i++ ) {
		callback( va( "%s %d", args.Argv( 0 ), i ) );
	}
}

/*
 * [EN] Suggests each string from a static array until a NULL entry.
 * [RU] Предлагает каждую строку из статического массива до элемента NULL.
 * @tparam strings [EN] array pointer (const char*[]) / [RU] указатель на массив строк
 * @param args     [EN] command arguments / [RU] аргументы команды
 * @param callback [EN] completion sink / [RU] приёмник вариантов
 */
template<const char **strings> ID_STATIC_TEMPLATE ID_INLINE void idCmdSystem::ArgCompletion_String( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	for ( int i = 0; strings[i]; i++ ) {
		callback( va( "%s %s", args.Argv( 0 ), strings[i] ) );
	}
}

/*
 * [EN] Delegates declaration-name completion to the live command system.
 * [RU] Делегирует автодополнение имён деклараций живой командной системе.
 * @tparam type [EN] declaration type / [RU] тип декларации
 * @param args     [EN] command arguments / [RU] аргументы команды
 * @param callback [EN] completion sink / [RU] приёмник вариантов
 */
template<int type> ID_STATIC_TEMPLATE ID_INLINE void idCmdSystem::ArgCompletion_Decl( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_DeclName( args, callback, type );
}

/*
 * [EN] File-name completer over all files ("/" folder, folder prefix stripped).
 * [RU] Автодополнение имён файлов по всем файлам (папка "/", префикс папки убирается).
 * @param args     [EN] command arguments / [RU] аргументы команды
 * @param callback [EN] completion sink / [RU] приёмник вариантов
 */
ID_INLINE void idCmdSystem::ArgCompletion_FileName( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "/", true, "", NULL );
}

/* [EN] Suggests map files. / [RU] Предлагает файлы карт (.map в maps/, префикс убирается). */
ID_INLINE void idCmdSystem::ArgCompletion_MapName( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "maps/", true, ".map", NULL );
}

/* [EN] Suggests model files in models/. / [RU] Предлагает файлы моделей в models/ (префикс остаётся). */
ID_INLINE void idCmdSystem::ArgCompletion_ModelName( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "models/", false, ".lwo", ".ase", ".md5mesh", ".ma", NULL );
}

/* [EN] Suggests sound files in sound/. / [RU] Предлагает звуковые файлы в sound/. */
ID_INLINE void idCmdSystem::ArgCompletion_SoundName( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "sound/", false, ".wav", ".ogg", NULL );
}

/* [EN] Suggests image files. / [RU] Предлагает файлы изображений (.tga/.dds/.jpg/.pcx). */
ID_INLINE void idCmdSystem::ArgCompletion_ImageName( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "/", false, ".tga", ".dds", ".jpg", ".pcx", NULL );
}

/* [EN] Suggests video files in video/. / [RU] Предлагает видео (.roq) в video/. */
ID_INLINE void idCmdSystem::ArgCompletion_VideoName( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "video/", false, ".roq", NULL );
}

/* [EN] Suggests config files (.cfg, folder prefix stripped). / [RU] Предлагает конфиги (.cfg, префикс папки убирается). */
ID_INLINE void idCmdSystem::ArgCompletion_ConfigName( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "/", true, ".cfg", NULL );
}

/* [EN] Suggests save games in SaveGames/. / [RU] Предлагает сохранения в SaveGames/. */
ID_INLINE void idCmdSystem::ArgCompletion_SaveGame( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "SaveGames/", true, ".save", NULL );
}

/* [EN] Suggests demo files in demos/. / [RU] Предлагает демки в demos/. */
ID_INLINE void idCmdSystem::ArgCompletion_DemoName( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "demos/", true, ".demo", NULL );
}

#endif /* !__CMDSYSTEM_H__ */
