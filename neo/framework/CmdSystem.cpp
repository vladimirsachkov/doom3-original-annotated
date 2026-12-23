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

#include "../idlib/precompiled.h"
#pragma hdrstop


/*
===============================================================================

	[EN] File overview: implementation of the console command system. A command
	     is a small function (cmdFunction_t) registered under a name with flags,
	     a description and an optional argument-completion callback. Text typed
	     in the console, read from exec'ed .cfg files or produced by key bindings
	     is appended to a text buffer; once per frame the engine runs complete
	     lines from that buffer.
	[RU] Обзор файла: реализация системы консольных команд. Команда — небольшая
	     функция (cmdFunction_t), зарегистрированная под именем с флагами,
	     описанием и необязательным автодополнением аргументов. Текст из консоли,
	     из выполняемых .cfg-файлов или от привязок клавиш дописывается в буфер;
	     раз в кадр движок выполняет из буфера готовые строки.

	[EN] Glossary:
	       command buffer - byte array textBuf holding command text not yet executed;
	       token          - one word of a command line (arguments are tokenized by idCmdArgs);
	       move-to-front  - a command that was just used is moved to the list head,
	                        which speeds up linear search for frequently used commands;
	       exec           - run a text file as console commands (command "exec").
	[RU] Словарик:
	       буфер команд — массив байт textBuf с ещё не выполненным текстом команд;
	       токен — одно слово командной строки (аргументы разбирает idCmdArgs);
	       move-to-front — только что использованная команда переносится в начало
	                       списка, ускоряя линейный поиск частых команд;
	       exec — выполнить текстовый файл как консольные команды (команда "exec").

===============================================================================
*/
/*
===============================================================================

	idCmdSystemLocal

===============================================================================
*/

/*
====================
[EN] commandDef_t: one registered console command (a node of a singly linked list).
[RU] commandDef_t: одна зарегистрированная консольная команда (узел односвязного списка).
====================
*/
typedef struct commandDef_s {
	// [EN] next: pointer to the next command in the list (the head is idCmdSystemLocal::commands).
	// [RU] next: указатель на следующую команду списка (голова — idCmdSystemLocal::commands).
	struct commandDef_s *	next;
	// [EN] name: heap copy (Mem_CopyString) of the command name typed in the console.
	// [RU] name: куча-копия (Mem_CopyString) имени команды, которое вводят в консоли.
	char *					name;
	// [EN] function: handler called with the tokenized arguments (may be NULL).
	// [RU] function: обработчик, вызываемый с разобранными аргументами (может быть NULL).
	cmdFunction_t			function;
	// [EN] argCompletion: optional Tab-completion provider for the command arguments.
	// [RU] argCompletion: необязательный поставщик автодополнения аргументов по Tab.
	argCompletion_t			argCompletion;
	// [EN] flags: CMD_FL_* flags (cheat/system/renderer/sound/game/tool).
	// [RU] flags: флаги CMD_FL_* (cheat/system/renderer/sound/game/tool).
	int						flags;
	// [EN] description: heap copy of the help text printed by listCmds-style commands.
	// [RU] description: куча-копия описания для команд вида listCmds.
	char *					description;
} commandDef_t;


/*
====================
[EN] idCmdSystemLocal: the real command registry and command buffer. The single
     instance is cmdSystemLocal, exposed through the global pointer cmdSystem.
[RU] idCmdSystemLocal: настоящий реестр команд и буфер команд. Единственный
     экземпляр — cmdSystemLocal, доступный через глобальный указатель cmdSystem.
====================
*/
class idCmdSystemLocal : public idCmdSystem {
public:
	// [EN] Init: registers built-in system commands (list*, exec, vstr, echo, parse, wait).
	// [RU] Init: регистрирует встроенные системные команды (list*, exec, vstr, echo, parse, wait).
	virtual void			Init( void );
	// [EN] Shutdown: deletes all command records and clears the completion caches.
	// [RU] Shutdown: удаляет все записи команд и очищает кэши автодополнения.
	virtual void			Shutdown( void );

	// [EN] AddCommand: registers a command (ignores duplicates with the same name).
	// [RU] AddCommand: регистрирует команду (дубликаты с тем же именем игнорирует).
	virtual void			AddCommand( const char *cmdName, cmdFunction_t function, int flags, const char *description, argCompletion_t argCompletion = NULL );
	// [EN] RemoveCommand: removes one command by name.
	// [RU] RemoveCommand: удаляет одну команду по имени.
	virtual void			RemoveCommand( const char *cmdName );
	// [EN] RemoveFlaggedCommands: removes every command having any of the given flags (used on map/game unload).
	// [RU] RemoveFlaggedCommands: удаляет все команды с любым из указанных флагов (при выгрузке карты/игры).
	virtual void			RemoveFlaggedCommands( int flags );

	virtual void			CommandCompletion( void(*callback)( const char *s ) );
	virtual void			ArgCompletion( const char *cmdString, void(*callback)( const char *s ) );

	// [EN] BufferCommandText: puts command text into the buffer (now, insert at front, or append to end).
	// [RU] BufferCommandText: помещает текст команды в буфер (сразу, вставкой в начало или в конец).
	virtual void			BufferCommandText( cmdExecution_t exec, const char *text );
	// [EN] ExecuteCommandBuffer: executes complete lines from the buffer until it is empty or "wait" pauses it.
	// [RU] ExecuteCommandBuffer: выполняет готовые строки из буфера, пока он не опустеет или команда "wait" не приостановит его.
	virtual void			ExecuteCommandBuffer( void );

	virtual void			ArgCompletion_FolderExtension( const idCmdArgs &args, void(*callback)( const char *s ), const char *folder, bool stripFolder, ... );
	virtual void			ArgCompletion_DeclName( const idCmdArgs &args, void(*callback)( const char *s ), int type );

	// [EN] BufferCommandArgs: executes already-tokenized arguments now, or queues them via the _execTokenized pseudo-command.
	// [RU] BufferCommandArgs: выполняет уже разобранные аргументы сразу или ставит в очередь через псевдокоманду _execTokenized.
	virtual void			BufferCommandArgs( cmdExecution_t exec, const idCmdArgs &args );

	// [EN] SetupReloadEngine: queues "reloadEngine" and remembers args to run again after the reload.
	// [RU] SetupReloadEngine: ставит в очередь "reloadEngine" и запоминает args для повторного запуска после перезагрузки.
	virtual void			SetupReloadEngine( const idCmdArgs &args );
	// [EN] PostReloadEngine: called after reloadEngine; re-queues the saved command and returns true if there was one.
	// [RU] PostReloadEngine: вызывается после reloadEngine; заново ставит сохранённую команду в очередь и возвращает true, если она была.
	virtual bool			PostReloadEngine( void );

	// [EN] SetWait: makes ExecuteCommandBuffer pause for numFrames frames (used by the wait command).
	// [RU] SetWait: заставляет ExecuteCommandBuffer сделать паузу на numFrames кадров (используется командой wait).
	void					SetWait( int numFrames ) { wait = numFrames; }
	// [EN] GetCommands: returns the head of the command list (used by ListByFlags).
	// [RU] GetCommands: возвращает голову списка команд (используется в ListByFlags).
	commandDef_t *			GetCommands( void ) const { return commands; }

private:
	// [EN] MAX_CMD_BUFFER: capacity of the command text buffer in bytes (0x10000 = 65536).
	// [RU] MAX_CMD_BUFFER: ёмкость текстового буфера команд в байтах (0x10000 = 65536).
	static const int		MAX_CMD_BUFFER = 0x10000;

	// [EN] commands: head of the singly linked list of registered commands.
	// [RU] commands: голова односвязного списка зарегистрированных команд.
	commandDef_t *			commands;

	// [EN] wait: frames left to skip before the buffer continues executing (0 = no pause).
	// [RU] wait: сколько кадров осталось пропустить до продолжения выполнения буфера (0 = нет паузы).
	int						wait;
	// [EN] textLength: number of valid bytes currently stored in textBuf.
	// [RU] textLength: количество действительных байт, сейчас лежащих в textBuf.
	int						textLength;
	// [EN] textBuf: queued command text, executed line by line (delimiters: \n, \r or unquoted ';').
	// [RU] textBuf: очередь текста команд, выполняемого построчно (разделители: \n, \r или ';' вне кавычек).
	byte					textBuf[MAX_CMD_BUFFER];

	// [EN] completionString: key of the last completion request ("command arg") used as a cache tag.
	// [RU] completionString: ключ последнего запроса автодополнения ("команда аргумент"), тег кэша.
	idStr					completionString;
	// [EN] completionParms: cached completion candidates for completionString.
	// [RU] completionParms: кэшированные варианты автодополнения для completionString.
	idStrList				completionParms;

	// piggybacks on the text buffer, avoids tokenize again and screwing it up
	idList<idCmdArgs>		tokenizedCmds;

	// [EN] postReload: the command line that called reloadEngine, re-run once the engine is back.
	// [RU] postReload: строка команды, вызвавшей reloadEngine; запускается заново после возврата движка.
	// a command stored to be executed after a reloadEngine and all associated commands have been processed
	idCmdArgs				postReload;

private:	
	// [EN] ExecuteTokenizedString: runs a command (or cvar) from already-tokenized arguments.
	// [RU] ExecuteTokenizedString: выполняет команду (или cvar) по уже разобранным аргументам.
	void					ExecuteTokenizedString( const idCmdArgs &args );
	// [EN] ExecuteCommandText: tokenizes text into a temporary idCmdArgs and executes it immediately.
	// [RU] ExecuteCommandText: разбирает текст во временный idCmdArgs и выполняет сразу.
	void					ExecuteCommandText( const char *text );
	// [EN] InsertCommandText: inserts text plus a newline at the FRONT of the buffer (so it runs next).
	// [RU] InsertCommandText: вставляет текст с переводом строки в НАЧАЛО буфера (выполнится следующим).
	void					InsertCommandText( const char *text );
	// [EN] AppendCommandText: appends text to the END of the buffer without adding a newline.
	// [RU] AppendCommandText: дописывает текст в КОНЕЦ буфера, не добавляя перевод строки.
	void					AppendCommandText( const char *text );	// [EN] ListByFlags: shared implementation of listCmds-style commands.
	// [RU] ListByFlags: общая реализация команд вида listCmds.
	static void			ListByFlags( const idCmdArgs &args, cmdFlags_t flags );
	static void				List_f( const idCmdArgs &args );
	static void				SystemList_f( const idCmdArgs &args );
	static void				RendererList_f( const idCmdArgs &args );
	static void				SoundList_f( const idCmdArgs &args );
	static void				GameList_f( const idCmdArgs &args );
	static void				ToolList_f( const idCmdArgs &args );
	static void				Exec_f( const idCmdArgs &args );
	static void				Vstr_f( const idCmdArgs &args );
	static void				Echo_f( const idCmdArgs &args );
	static void				Parse_f( const idCmdArgs &args );
	static void				Wait_f( const idCmdArgs &args );
	static void				PrintMemInfo_f( const idCmdArgs &args );
};

idCmdSystemLocal			cmdSystemLocal;
idCmdSystem *				cmdSystem = &cmdSystemLocal;
// [EN] cmdSystemLocal: the single implementation object; cmdSystem: the global pointer
//      declared in CmdSystem.h through which the rest of the engine uses it.
// [RU] cmdSystemLocal: единственный объект реализации; cmdSystem: глобальный указатель
//      из CmdSystem.h, через который им пользуется остальной движок.


/*
============
idCmdSystemLocal::ListByFlags
============
*/
// NOTE: the const wonkyness is required to make msvc happy
/*
====================
[EN] idListSortCompare (specialization): comparator for idList::Sort() over pointers to
     commandDef_t. Orders commands alphabetically by name, case-insensitively, for the
     listCmds family of commands. The template<> syntax is needed because it specializes
     the sorting helper for a new pointer type.
[RU] idListSortCompare (специализация): компаратор для idList::Sort() по указателям на
     commandDef_t. Сортирует команды по имени без учёта регистра для команд семейства
     listCmds. Синтаксис template<> нужен, потому что это специализация помощника
     сортировки для нового типа указателя.
@param a [EN] First command pointer being compared. [RU] Первый сравниваемый указатель на команду.
@param b [EN] Second command pointer being compared. [RU] Второй сравниваемый указатель на команду.
@return [EN] Negative/zero/positive as in Icmp. [RU] Отрицательное/ноль/положительное, как у Icmp.
====================
*/
template<>
ID_INLINE int idListSortCompare( const commandDef_t * const *a, const commandDef_t * const *b ) {
	return idStr::Icmp( (*a)->name, (*b)->name );
}

/*
====================
[EN] ListByFlags: prints registered commands that have at least one bit of `flags` set.
     Optional text after the command name is used as a wildcard filter on the command
     name (spaces are removed first).
[RU] ListByFlags: печатает зарегистрированные команды, у которых есть хотя бы один бит
     из `flags`. Необязательный текст после имени команды используется как шаблон-фильтр
     для имени (пробелы предварительно удаляются).
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
@param flags [EN] Flag mask selecting commands (CMD_FL_ALL = all). [RU] Маска флагов для отбора команд (CMD_FL_ALL — все).
====================
*/
void idCmdSystemLocal::ListByFlags( const idCmdArgs &args, cmdFlags_t flags ) {
	// [EN] match - name filter; cmdList - collected pointers, sorted before printing.
	// [RU] match — фильтр имени; cmdList — собранные указатели, сортируются перед печатью.
	int i;
	idStr match;
	const commandDef_t *cmd;
	idList<const commandDef_t *> cmdList;

	// [EN] Join all words after the command name into one filter pattern without spaces.
	// [RU] Склеиваем все слова после имени команды в один шаблон без пробелов.
	if ( args.Argc() > 1 ) {
		match = args.Args( 1, -1 );
		match.Replace( " ", "" );
	} else {
		match = "";
	}

	// [EN] Walk the list: skip commands without the requested flag and names not matching the filter.
	// [RU] Идём по списку: пропускаем команды без нужного флага и с именами, не подходящими под фильтр.
	for ( cmd = cmdSystemLocal.GetCommands(); cmd; cmd = cmd->next ) {
		if ( !( cmd->flags & flags ) ) {
			continue;
		}
		if ( match.Length() && idStr( cmd->name ).Filter( match, false ) == 0 ) {
			continue;
		}

		cmdList.Append( cmd );
	}

	cmdList.Sort();

	// [EN] Print two columns: name padded to 21 characters, then the description.
	// [RU] Печатаем две колонки: имя, дополненное до 21 символа, затем описание.
	for ( i = 0; i < cmdList.Num(); i++ ) {
		cmd = cmdList[i];

		common->Printf( "  %-21s %s\n", cmd->name, cmd->description );
	}

	common->Printf( "%i commands\n", cmdList.Num() );
}

/*
============
idCmdSystemLocal::List_f
============
*/
/*
====================
[EN] List_f: console command handler that calls ListByFlags(args, CMD_FL_ALL) - lists all commands.
[RU] List_f: обработчик консольной команды, вызывает ListByFlags(args, CMD_FL_ALL) — перечисляет все команды.
@param args [EN] Tokenized command line (optional name filter). [RU] Разобранная строка команды (необязательный фильтр имени).
====================
*/
void idCmdSystemLocal::List_f( const idCmdArgs &args ) {
	idCmdSystemLocal::ListByFlags( args, CMD_FL_ALL );
}

/*
============
idCmdSystemLocal::SystemList_f
============
*/
/*
====================
[EN] SystemList_f: console command handler that calls ListByFlags(args, CMD_FL_SYSTEM) - lists only CMD_FL_SYSTEM commands.
[RU] SystemList_f: обработчик консольной команды, вызывает ListByFlags(args, CMD_FL_SYSTEM) — перечисляет только команды CMD_FL_SYSTEM.
@param args [EN] Tokenized command line (optional name filter). [RU] Разобранная строка команды (необязательный фильтр имени).
====================
*/
void idCmdSystemLocal::SystemList_f( const idCmdArgs &args ) {
	idCmdSystemLocal::ListByFlags( args, CMD_FL_SYSTEM );
}

/*
============
idCmdSystemLocal::RendererList_f
============
*/
/*
====================
[EN] RendererList_f: console command handler that calls ListByFlags(args, CMD_FL_RENDERER) - lists only CMD_FL_RENDERER commands.
[RU] RendererList_f: обработчик консольной команды, вызывает ListByFlags(args, CMD_FL_RENDERER) — перечисляет только команды CMD_FL_RENDERER.
@param args [EN] Tokenized command line (optional name filter). [RU] Разобранная строка команды (необязательный фильтр имени).
====================
*/
void idCmdSystemLocal::RendererList_f( const idCmdArgs &args ) {
	idCmdSystemLocal::ListByFlags( args, CMD_FL_RENDERER );
}

/*
============
idCmdSystemLocal::SoundList_f
============
*/
/*
====================
[EN] SoundList_f: console command handler that calls ListByFlags(args, CMD_FL_SOUND) - lists only CMD_FL_SOUND commands.
[RU] SoundList_f: обработчик консольной команды, вызывает ListByFlags(args, CMD_FL_SOUND) — перечисляет только команды CMD_FL_SOUND.
@param args [EN] Tokenized command line (optional name filter). [RU] Разобранная строка команды (необязательный фильтр имени).
====================
*/
void idCmdSystemLocal::SoundList_f( const idCmdArgs &args ) {
	idCmdSystemLocal::ListByFlags( args, CMD_FL_SOUND );
}

/*
============
idCmdSystemLocal::GameList_f
============
*/
/*
====================
[EN] GameList_f: console command handler that calls ListByFlags(args, CMD_FL_GAME) - lists only CMD_FL_GAME commands.
[RU] GameList_f: обработчик консольной команды, вызывает ListByFlags(args, CMD_FL_GAME) — перечисляет только команды CMD_FL_GAME.
@param args [EN] Tokenized command line (optional name filter). [RU] Разобранная строка команды (необязательный фильтр имени).
====================
*/
void idCmdSystemLocal::GameList_f( const idCmdArgs &args ) {
	idCmdSystemLocal::ListByFlags( args, CMD_FL_GAME );
}

/*
============
idCmdSystemLocal::ToolList_f
============
*/
/*
====================
[EN] ToolList_f: console command handler that calls ListByFlags(args, CMD_FL_TOOL) - lists only CMD_FL_TOOL commands.
[RU] ToolList_f: обработчик консольной команды, вызывает ListByFlags(args, CMD_FL_TOOL) — перечисляет только команды CMD_FL_TOOL.
@param args [EN] Tokenized command line (optional name filter). [RU] Разобранная строка команды (необязательный фильтр имени).
====================
*/
void idCmdSystemLocal::ToolList_f( const idCmdArgs &args ) {
	idCmdSystemLocal::ListByFlags( args, CMD_FL_TOOL );
}

/*
===============
idCmdSystemLocal::Exec_f
===============
*/
/*
====================
[EN] Exec_f: console command "exec <filename>" - runs a text config file as commands.
     The file name gets the default extension ".cfg" if it has none; fileSystem->ReadFile
     loads the whole file into memory. The text is INSERTED at the front of the command
     buffer, so the file's commands run before whatever was already queued. The buffer is
     freed with FreeFile().
[RU] Exec_f: консольная команда "exec <имя_файла>" — выполняет текстовый конфиг как команды.
     Если у имени нет расширения, подставляется ".cfg"; fileSystem->ReadFile читает весь
     файл в память. Текст ВСТАВЛЯЕТСЯ в начало буфера команд, поэтому команды файла
     выполняются раньше уже стоявших в очереди. Буфер освобождается через FreeFile().
@param args [EN] Tokenized command line: exactly args[0]="exec", args[1]=file name. [RU] Разобранная строка: ровно args[0]="exec", args[1]=имя файла.
====================
*/
void idCmdSystemLocal::Exec_f( const idCmdArgs &args ) {
	char *	f;
	int		len;
	idStr	filename;

	if ( args.Argc () != 2 ) {
		common->Printf( "exec <filename> : execute a script file\n" );
		return;
	}

	// [EN] DefaultFileExtension adds ".cfg" only when the name has no extension at all.
	// [RU] DefaultFileExtension добавляет ".cfg", только если расширения у имени нет.
	filename = args.Argv(1);
	filename.DefaultFileExtension( ".cfg" );
	// [EN] ReadFile: returns the file size and stores a newly allocated buffer in f; on failure f is NULL.
	// [RU] ReadFile: возвращает размер файла и кладёт новый буфер в f; при ошибке f == NULL.
	len = fileSystem->ReadFile( filename, reinterpret_cast<void **>(&f), NULL );
	if ( !f ) {
		common->Printf( "couldn't exec %s\n", args.Argv(1) );
		return;
	}
	common->Printf( "execing %s\n", args.Argv(1) );
	
	// [EN] CMD_EXEC_INSERT: the file's text goes to the front of the buffer and gets a trailing newline.
	// [RU] CMD_EXEC_INSERT: текст файла встаёт в начало буфера и получает перевод строки в конец.
	cmdSystemLocal.BufferCommandText( CMD_EXEC_INSERT, f );

	fileSystem->FreeFile( f );
}

/*
===============
idCmdSystemLocal::Vstr_f

Inserts the current value of a cvar as command text
===============
*/
/*
====================
[EN] Vstr_f: console command "vstr <cvar>" - takes the text value of a cvar and appends
     it to the command buffer as if it were typed as a command (the classic Quake way to
     build aliases: a cvar holds a command string, "vstr name" runs it). va("%s\n", v)
     formats the value with a newline using a shared temporary buffer.
[RU] Vstr_f: консольная команда "vstr <cvar>" — берёт текстовое значение cvar и дописывает
     его в буфер команд так, будто это введённая команда (классический способ Quake строить
     псевдонимы: cvar хранит строку команд, "vstr имя" её выполняет). va("%s\n", v)
     форматирует значение с переводом строки в общем временном буфере.
@param args [EN] Tokenized command line: exactly args[0]="vstr", args[1]=cvar name. [RU] Разобранная строка: ровно args[0]="vstr", args[1]=имя cvar.
====================
*/
void idCmdSystemLocal::Vstr_f( const idCmdArgs &args ) {
	const char *v;

	if ( args.Argc () != 2 ) {
		common->Printf( "vstr <variablename> : execute a variable command\n" );
		return;
	}

	v = cvarSystem->GetCVarString( args.Argv( 1 ) );

	cmdSystemLocal.BufferCommandText( CMD_EXEC_APPEND, va( "%s\n", v ) );
}

/*
===============
idCmdSystemLocal::Echo_f

Just prints the rest of the line to the console
===============
*/
/*
====================
[EN] Echo_f: console command "echo <words...>" - prints all arguments starting from
     index 1 separated by spaces, then a newline.
[RU] Echo_f: консольная команда "echo <слова...>" — печатает все аргументы начиная с
     индекса 1 через пробел, затем перевод строки.
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
====================
*/
void idCmdSystemLocal::Echo_f( const idCmdArgs &args ) {
	int		i;
	
	for ( i = 1; i < args.Argc(); i++ ) {
		common->Printf( "%s ", args.Argv( i ) );
	}
	common->Printf( "\n" );
}

/*
============
idCmdSystemLocal::Wait_f

Causes execution of the remainder of the command buffer to be delayed until next frame.
============
*/
/*
====================
[EN] Wait_f: console command "wait [frames]" - pauses execution of the rest of the
     command buffer for the given number of frames (default 1). The text stays in the
     buffer and ExecuteCommandBuffer skips out on subsequent frames until wait reaches 0.
[RU] Wait_f: консольная команда "wait [кадры]" — приостанавливает выполнение остатка
     буфера команд на указанное число кадров (по умолчанию 1). Текст остаётся в буфере, а
     ExecuteCommandBuffer выходит на следующих кадрах, пока wait не станет 0.
@param args [EN] Tokenized command line: optional args[1] = number of frames. [RU] Разобранная строка: необязательный args[1] = число кадров.
====================
*/
void idCmdSystemLocal::Wait_f( const idCmdArgs &args ) {
	if ( args.Argc() == 2 ) {
		cmdSystemLocal.SetWait( atoi( args.Argv( 1 ) ) );
	} else {
		cmdSystemLocal.SetWait( 1 );
	}
}

/*
============
idCmdSystemLocal::Parse_f

This just prints out how the rest of the line was parsed, as a debugging tool.
============
*/
/*
====================
[EN] Parse_f: debugging command "parse <text...>" - tokenizes the line and prints
     every token with its index, so you can see how the command parser split the input.
[RU] Parse_f: отладочная команда "parse <текст...>" — разбирает строку и печатает каждый
     токен с его индексом, чтобы видеть, как парсер команд разделил ввод.
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
====================
*/
void idCmdSystemLocal::Parse_f( const idCmdArgs &args ) {
	int		i;

	for ( i = 0; i < args.Argc(); i++ ) {
		common->Printf( "%i: %s\n", i, args.Argv(i) );
	}
}

/*
============
idCmdSystemLocal::Init
============
*/
/*
====================
[EN] Init: registers the built-in system commands: listCmds, listSystemCmds,
     listRendererCmds, listSoundCmds, listGameCmds, listToolCmds, exec, vstr, echo,
     parse and wait. Also resets the completion cache tag to "*" and clears the buffer
     length (the buffer contents are not erased, only textLength = 0).
[RU] Init: регистрирует встроенные системные команды: listCmds, listSystemCmds,
     listRendererCmds, listSoundCmds, listGameCmds, listToolCmds, exec, vstr, echo,
     parse и wait. Также сбрасывает тег кэша автодополнения в "*" и обнуляет длину
     буфера (содержимое буфера не стирается, только textLength = 0).
====================
*/
void idCmdSystemLocal::Init( void ) {

	// [EN] Each AddCommand: name, handler, flags, help text (and optional completion for exec).
	// [RU] Каждый AddCommand: имя, обработчик, флаги, описание (и автодополнение для exec).
	AddCommand( "listCmds", List_f, CMD_FL_SYSTEM, "lists commands" );
	AddCommand( "listSystemCmds", SystemList_f, CMD_FL_SYSTEM, "lists system commands" );
	AddCommand( "listRendererCmds", RendererList_f, CMD_FL_SYSTEM, "lists renderer commands" );
	AddCommand( "listSoundCmds", SoundList_f, CMD_FL_SYSTEM, "lists sound commands" );
	AddCommand( "listGameCmds", GameList_f, CMD_FL_SYSTEM, "lists game commands" );
	AddCommand( "listToolCmds", ToolList_f, CMD_FL_SYSTEM, "lists tool commands" );
	AddCommand( "exec", Exec_f, CMD_FL_SYSTEM, "executes a config file", ArgCompletion_ConfigName );
	AddCommand( "vstr", Vstr_f, CMD_FL_SYSTEM, "inserts the current value of a cvar as command text" );
	AddCommand( "echo", Echo_f, CMD_FL_SYSTEM, "prints text" );
	AddCommand( "parse", Parse_f, CMD_FL_SYSTEM, "prints tokenized string" );
	AddCommand( "wait", Wait_f, CMD_FL_SYSTEM, "delays remaining buffered commands one or more frames" );

	completionString = "*";

	textLength = 0;
}

/*
============
idCmdSystemLocal::Shutdown
============
*/
/*
====================
[EN] Shutdown: frees the command list. The loop always deletes the head node: it first
     advances `commands` to the next node, then frees the saved node's name, description
     and the node itself. Completion caches and queued tokenized commands are cleared.
[RU] Shutdown: освобождает список команд. Цикл всегда удаляет головной узел: сначала
     сдвигает `commands` на следующий узел, затем освобождает name, description и сам узел.
     Кэши автодополнения и очередь разобранных команд очищаются.
====================
*/
void idCmdSystemLocal::Shutdown( void ) {
	commandDef_t *cmd;

	for ( cmd = commands; cmd; cmd = commands ) {
		commands = commands->next;
		Mem_Free( cmd->name );
		Mem_Free( cmd->description );
		delete cmd;
	}

	completionString.Clear();
	completionParms.Clear();
	tokenizedCmds.Clear();
	postReload.Clear();
}

/*
============
idCmdSystemLocal::AddCommand
============
*/
/*
====================
[EN] AddCommand: registers a new command. If a command with the same name exists
     (case-sensitive idStr::Cmp), nothing is added; a message is printed only when the new
     handler differs from the registered one. Otherwise a commandDef_t is allocated, the
     strings are copied with Mem_CopyString and the record is pushed to the front of the
     commands list.
[RU] AddCommand: регистрирует новую команду. Если команда с таким именем уже есть
     (idStr::Cmp с учётом регистра), ничего не добавляется; сообщение печатается только
     когда новый обработчик отличается от зарегистрированного. Иначе выделяется
     commandDef_t, строки копируются через Mem_CopyString, запись вставляется в начало списка.
@param cmdName [EN] Name typed in the console. [RU] Имя, вводимое в консоли.
@param function [EN] Handler function receiving tokenized arguments. [RU] Функция-обработчик, получающая разобранные аргументы.
@param flags [EN] CMD_FL_* category flags. [RU] Флаги категории CMD_FL_*.
@param description [EN] Help text for command listings. [RU] Описание для списков команд.
@param argCompletion [EN] Optional Tab-completion callback for arguments. [RU] Необязательный callback автодополнения аргументов.
====================
*/
void idCmdSystemLocal::AddCommand( const char *cmdName, cmdFunction_t function, int flags, const char *description, argCompletion_t argCompletion ) {
	commandDef_t *cmd;
	
	// fail if the command already exists
	for ( cmd = commands; cmd; cmd = cmd->next ) {
		if ( idStr::Cmp( cmdName, cmd->name ) == 0 ) {
			if ( function != cmd->function ) {
				common->Printf( "idCmdSystemLocal::AddCommand: %s already defined\n", cmdName );
			}
			return;
		}
	}

	// [EN] Allocate the record and copy both strings: the caller's pointers may be temporary.
	// [RU] Выделяем запись и копируем обе строки: указатели вызывающего могут быть временными.
	cmd = new commandDef_t;
	cmd->name = Mem_CopyString( cmdName );
	cmd->function = function;
	cmd->argCompletion = argCompletion;
	cmd->flags = flags;
	cmd->description = Mem_CopyString( description );
	// [EN] Push to the front of the list: the newest command becomes the head.
	// [RU] Вставляем в начало списка: самая новая команда становится головой.
	cmd->next = commands;
	commands = cmd;
}

/*
============
idCmdSystemLocal::RemoveCommand
============
*/
/*
====================
[EN] RemoveCommand: unlinks the first command with the given name and frees it.
     `last` is a pointer to the link that points at the current node (either &commands or
     &previous->next), which lets the code update the predecessor without a separate
     "previous" variable. Names are compared with idStr::Cmp (case-sensitive).
[RU] RemoveCommand: отцепляет первую команду с указанным именем и освобождает её.
     `last` — указатель на ссылку, ведущую к текущему узлу (&commands или &previous->next),
     что позволяет обновить предшественника без отдельной переменной "previous". Имена
     сравниваются через idStr::Cmp (с учётом регистра).
@param cmdName [EN] Command name to remove. [RU] Имя удаляемой команды.
====================
*/
void idCmdSystemLocal::RemoveCommand( const char *cmdName ) {
	commandDef_t *cmd, **last;

	for ( last = &commands, cmd = *last; cmd; cmd = *last ) {
		if ( idStr::Cmp( cmdName, cmd->name ) == 0 ) {
			*last = cmd->next;
			Mem_Free( cmd->name );
			Mem_Free( cmd->description );
			delete cmd;
			return;
		}
		last = &cmd->next;
	}
}

/*
============
idCmdSystemLocal::RemoveFlaggedCommands
============
*/
/*
====================
[EN] RemoveFlaggedCommands: removes every command that has any bit of `flags` set.
     Same pointer-to-link technique as RemoveCommand; when a node is removed `last` is
     left unchanged (it already points to the next node), otherwise it advances.
[RU] RemoveFlaggedCommands: удаляет каждую команду, у которой есть хотя бы один бит из `flags`.
     Та же техника «указателя на ссылку», что и в RemoveCommand; после удаления узла `last`
     не меняется (уже указывает на следующий узел), иначе сдвигается вперёд.
@param flags [EN] CMD_FL_* mask; matching commands are deleted. [RU] Маска CMD_FL_*; подходящие команды удаляются.
====================
*/
void idCmdSystemLocal::RemoveFlaggedCommands( int flags ) {
	commandDef_t *cmd, **last;

	for ( last = &commands, cmd = *last; cmd; cmd = *last ) {
		if ( cmd->flags & flags ) {
			*last = cmd->next;
			Mem_Free( cmd->name );
			Mem_Free( cmd->description );
			delete cmd;
			continue;
		}
		last = &cmd->next;
	}
}

/*
============
idCmdSystemLocal::CommandCompletion
============
*/
/*
====================
[EN] CommandCompletion: calls callback with the name of every registered command (the
     console uses this to complete the first word of a line).
[RU] CommandCompletion: вызывает callback с именем каждой зарегистрированной команды
     (консоль использует это для дополнения первого слова строки).
@param callback [EN] Function receiving one candidate name per call. [RU] Функция, получающая одно имя-кандидат за вызов.
====================
*/
void idCmdSystemLocal::CommandCompletion( void(*callback)( const char *s ) ) {
	commandDef_t *cmd;
	
	for ( cmd = commands; cmd; cmd = cmd->next ) {
		callback( cmd->name );
	}
}

/*
============
idCmdSystemLocal::ArgCompletion
============
*/
/*
====================
[EN] ArgCompletion: tokenizes the line and finds a command whose name matches the first
     token (case-insensitive) and that has an argCompletion handler; calls that handler
     to produce argument suggestions. Commands without a handler are skipped.
[RU] ArgCompletion: разбирает строку и находит команду, имя которой совпадает с первым
     токеном (без учёта регистра) и у которой есть обработчик argCompletion; вызывает его
     для подсказок аргументов. Команды без обработчика пропускаются.
@param cmdString [EN] Command line being completed. [RU] Строка команды, для которой нужно дополнение.
@param callback [EN] Receives every suggested argument string. [RU] Получает каждую строку-подсказку аргумента.
====================
*/
void idCmdSystemLocal::ArgCompletion( const char *cmdString, void(*callback)( const char *s ) ) {
	commandDef_t *cmd;
	idCmdArgs args;

	args.TokenizeString( cmdString, false );

	for ( cmd = commands; cmd; cmd = cmd->next ) {
		if ( !cmd->argCompletion ) {
			continue;
		}
		if ( idStr::Icmp( args.Argv( 0 ), cmd->name ) == 0 ) {
			cmd->argCompletion( args, callback );
			break;
		}
	}
}

/*
============
idCmdSystemLocal::ExecuteTokenizedString
============
*/
/*
====================
[EN] ExecuteTokenizedString: runs one command line. Order of lookup:
       1. If there are no tokens, do nothing.
       2. Linear scan of the command list (case-insensitive name compare). On a match the
          command is moved to the front (move-to-front) and a cheat/tool command is
          rejected on a multiplayer client unless net_allowCheats is set. Then the handler
          is called (if it is NULL the loop breaks and lookup continues with cvars).
       3. If no command matched, cvarSystem->Command(args) tries the name as a cvar
          (prints or changes it).
       4. Otherwise "Unknown command" is printed.
[RU] ExecuteTokenizedString: выполняет одну строку команды. Порядок поиска:
       1. Если токенов нет — ничего не делаем.
       2. Линейный перебор списка команд (сравнение имён без учёта регистра). При совпадении
          команда переносится в начало (move-to-front), а команда-чит/инструмент отклоняется
          на мультиплеерном клиенте, если не установлен net_allowCheats. Затем вызывается
          обработчик (если он NULL, цикл прерывается и поиск идёт дальше по cvar).
       3. Если команда не найдена, cvarSystem->Command(args) пробует имя как cvar
          (печатает или меняет его).
       4. Иначе печатается "Unknown command".
@param args [EN] Already tokenized command line; args.Argv(0) is the command name. [RU] Уже разобранная строка; args.Argv(0) — имя команды.
====================
*/
void idCmdSystemLocal::ExecuteTokenizedString( const idCmdArgs &args ) {	
	commandDef_t *cmd, **prev;
	
	// execute the command line
	if ( !args.Argc() ) {
		return;		// no tokens
	}

	// check registered command functions	
	for ( prev = &commands; *prev; prev = &cmd->next ) {
		cmd = *prev;
		if ( idStr::Icmp( args.Argv( 0 ), cmd->name ) == 0 ) {	// [EN] Move-to-front: unlink cmd from its place (*prev = cmd->next) and put it at the head.
	// [RU] Move-to-front: отцепляем cmd с текущего места (*prev = cmd->next) и ставим в голову.
	// rearrange the links so that the command will be
	// near the head of the list next time it is used
			*prev = cmd->next;
			cmd->next = commands;
			commands = cmd;

			// [EN] Multiplayer protection: cheat and tool commands are only allowed when the server allows cheats.
			// [RU] Защита мультиплеера: команды-читы и инструменты разрешены, только если сервер разрешил читы.
			if ( ( cmd->flags & (CMD_FL_CHEAT|CMD_FL_TOOL) ) && session && session->IsMultiplayer() && !cvarSystem->GetCVarBool( "net_allowCheats" ) ) {
				common->Printf( "Command '%s' not valid in multiplayer mode.\n", cmd->name );
				return;
			}
			// perform the action
			if ( !cmd->function ) {
				break;
			} else {
				cmd->function( args );
			}
			return;
		}
	}
	
	// [EN] Not a command: maybe the first token is a cvar name (prints/sets it) or a command the game registered later.
	// [RU] Не команда: возможно, первый токен — имя cvar (напечатать/задать) или команда, зарегистрированная игрой позже.
	// check cvars
	if ( cvarSystem->Command( args ) ) {
		return;
	}

	common->Printf( "Unknown command '%s'\n", args.Argv( 0 ) );
}

/*
============
idCmdSystemLocal::ExecuteCommandText

Tokenizes, then executes.
============
*/
/*
====================
[EN] ExecuteCommandText: tokenizes text into a temporary idCmdArgs (keepAsStrings=false,
     so quotes group words) and executes it immediately. The temporary object lives until
     the end of the full expression, which is long enough for ExecuteTokenizedString.
[RU] ExecuteCommandText: разбирает текст во временный idCmdArgs (keepAsStrings=false,
     поэтому кавычки объединяют слова) и выполняет сразу. Временный объект живёт до конца
     полного выражения — этого достаточно для ExecuteTokenizedString.
@param text [EN] One command line. [RU] Одна строка команды.
====================
*/
void idCmdSystemLocal::ExecuteCommandText( const char *text ) {	
	ExecuteTokenizedString( idCmdArgs( text, false ) );
}

/*
============
idCmdSystemLocal::InsertCommandText

Adds command text immediately after the current command
Adds a \n to the text
============
*/
/*
====================
[EN] InsertCommandText: puts text (plus one '\n') at the beginning of the command buffer.
     len = strlen(text) + 1 accounts for the newline. The existing bytes are shifted up by
     len (copying backwards so overlapping regions are safe), the new text is copied to
     textBuf[0], a '\n' is written right after it and textLength grows by len. If the
     buffer would overflow, a message is printed and nothing changes.
[RU] InsertCommandText: кладёт текст (плюс один '\n') в начало буфера команд.
     len = strlen(text) + 1 учитывает перевод строки. Существующие байты сдвигаются вверх на
     len (копирование идёт с конца, чтобы перекрытие не портило данные), новый текст
     копируется в textBuf[0], сразу после него пишется '\n', а textLength растёт на len.
     При переполнении буфера печатается сообщение, и ничего не меняется.
@param text [EN] Command text to insert (must not contain a trailing newline requirement; one is added). [RU] Текст для вставки (перевод строки добавляется автоматически).
====================
*/
void idCmdSystemLocal::InsertCommandText( const char *text ) {
	int		len;
	int		i;

	len = strlen( text ) + 1;
	if ( len + textLength > (int)sizeof( textBuf ) ) {
		common->Printf( "idCmdSystemLocal::InsertText: buffer overflow\n" );
		return;
	}

	// [EN] Shift existing text towards higher indices, starting from the last byte to avoid overwriting.
	// [RU] Сдвигаем существующий текст к большим индексам, начиная с последнего байта, чтобы не затереть данные.
	// move the existing command text
	for ( i = textLength - 1; i >= 0; i-- ) {
		textBuf[ i + len ] = textBuf[ i ];
	}

	// copy the new text in
	memcpy( textBuf, text, len - 1 );

	// add a \n
	textBuf[ len - 1 ] = '\n';

	textLength += len;
}

/*
============
idCmdSystemLocal::AppendCommandText

Adds command text at the end of the buffer, does NOT add a final \n
============
*/
/*
====================
[EN] AppendCommandText: copies text to the end of the buffer. Unlike InsertCommandText it
     does NOT add a newline: the caller is responsible for line breaks. The check is strict
     (textLength + l >= sizeof(textBuf)), so one byte always stays free.
[RU] AppendCommandText: копирует текст в конец буфера. В отличие от InsertCommandText,
     перевод строки НЕ добавляется: за переносы отвечает вызывающий. Проверка строгая
     (textLength + l >= sizeof(textBuf)), поэтому один байт всегда остаётся свободным.
@param text [EN] Text to append (may contain newlines). [RU] Дописываемый текст (может содержать переводы строк).
====================
*/
void idCmdSystemLocal::AppendCommandText( const char *text ) {
	int l;
	
	l = strlen( text );

	if ( textLength + l >= (int)sizeof( textBuf ) ) {
		common->Printf( "idCmdSystemLocal::AppendText: buffer overflow\n" );
		return;
	}
	memcpy( textBuf + textLength, text, l );
	textLength += l;
}

/*
============
idCmdSystemLocal::BufferCommandText
============
*/
/*
====================
[EN] BufferCommandText: the main entry point for adding command text.
       CMD_EXEC_NOW    - execute the text immediately (does not use the buffer);
       CMD_EXEC_INSERT - insert at the front of the buffer with a newline, run later;
       CMD_EXEC_APPEND - append to the end of the buffer as is, run later.
     Any other value is a programming error and calls common->FatalError().
[RU] BufferCommandText: основная точка входа для добавления текста команд.
       CMD_EXEC_NOW    - выполнить текст сразу (буфер не используется);
       CMD_EXEC_INSERT - вставить в начало буфера с переводом строки, выполнить позже;
       CMD_EXEC_APPEND - дописать в конец буфера как есть, выполнить позже.
     Любое другое значение — ошибка программиста, вызывается common->FatalError().
@param exec [EN] Placement/execution policy (cmdExecution_t). [RU] Политика размещения/выполнения (cmdExecution_t).
@param text [EN] Command text (may contain several lines). [RU] Текст команд (может содержать несколько строк).
====================
*/
void idCmdSystemLocal::BufferCommandText( cmdExecution_t exec, const char *text ) {
	switch( exec ) {
		case CMD_EXEC_NOW: {
			ExecuteCommandText( text );
			break;
		}
		case CMD_EXEC_INSERT: {
			InsertCommandText( text );
			break;
		}
		case CMD_EXEC_APPEND: {
			AppendCommandText( text );
			break;
		}
		default: {
			common->FatalError( "idCmdSystemLocal::BufferCommandText: bad exec type" );
		}
	}
}

/*
============
idCmdSystemLocal::BufferCommandArgs
============
*/
/*
====================
[EN] BufferCommandArgs: like BufferCommandText, but for arguments that are already
     tokenized (for example the command saved by SetupReloadEngine). CMD_EXEC_NOW runs them
     immediately. CMD_EXEC_APPEND appends the pseudo-command line "_execTokenized\n" to
     the buffer and stores a copy of args in tokenizedCmds; when the buffer reaches that
     line, ExecuteCommandBuffer pops the saved arguments instead of tokenizing again, so
     quoting and spacing survive. Other values of exec call FatalError().
[RU] BufferCommandArgs: то же, что BufferCommandText, но для уже разобранных аргументов
     (например, команды, сохранённой SetupReloadEngine). CMD_EXEC_NOW выполняет их сразу.
     CMD_EXEC_APPEND дописывает в буфер псевдокоманду "_execTokenized\n" и кладёт копию
     args в tokenizedCmds; когда буфер доходит до этой строки, ExecuteCommandBuffer берёт
     сохранённые аргументы и не разбирает строку заново, поэтому кавычки и пробелы сохраняются.
     Другие значения exec вызывают FatalError().
@param exec [EN] CMD_EXEC_NOW or CMD_EXEC_APPEND. [RU] CMD_EXEC_NOW или CMD_EXEC_APPEND.
@param args [EN] Pre-tokenized command arguments. [RU] Заранее разобранные аргументы команды.
====================
*/
void idCmdSystemLocal::BufferCommandArgs( cmdExecution_t exec, const idCmdArgs &args ) {
	switch ( exec ) {
		case CMD_EXEC_NOW: {
			ExecuteTokenizedString( args );
			break;
		}
		case CMD_EXEC_APPEND: {
			AppendCommandText( "_execTokenized\n" );
			tokenizedCmds.Append( args );
			break;
		}
		default: {
			common->FatalError( "idCmdSystemLocal::BufferCommandArgs: bad exec type" );
		}
	}
}

/*
============
idCmdSystemLocal::ExecuteCommandBuffer
============
*/
/*
====================
[EN] ExecuteCommandBuffer: runs complete command lines from textBuf until the buffer is
     empty or a "wait" pauses execution. A line ends at an unquoted ';', '\n' or '\r'
     (quotes are counted so ';' inside "..." does not split the line). The delimiter is
     replaced by a NUL byte, then the consumed bytes are removed from the front of the
     buffer with memmove. Removal happens BEFORE execution because commands like exec can
     insert new text at the front. The special line "_execTokenized" takes its arguments
     from tokenizedCmds instead of re-tokenizing.
[RU] ExecuteCommandBuffer: выполняет готовые строки из textBuf, пока буфер не опустеет или
     "wait" не приостановит работу. Строка заканчивается на ';' вне кавычек, '\n' или '\r'
     (кавычки считаются, поэтому ';' внутри "..." строку не рвёт). Разделитель заменяется
     на NUL, затем использованные байты удаляются из начала буфера через memmove. Удаление
     идёт ДО выполнения, потому что команды вроде exec могут вставить новый текст в начало.
     Особая строка "_execTokenized" берёт аргументы из tokenizedCmds без повторного разбора.
====================
*/
void idCmdSystemLocal::ExecuteCommandBuffer( void ) {
	int			i;
	char *		text;
	int			quotes;
	idCmdArgs	args;

	while( textLength ) {

		// [EN] The "wait" command pauses the buffer: count down and leave the text for the next frame.
		// [RU] Команда "wait" приостанавливает буфер: уменьшаем счётчик и оставляем текст на следующий кадр.
		if ( wait )	{
			// skip out while text still remains in buffer, leaving it for next frame
			wait--;
			break;
		}

		// [EN] Find the end of the next command: unquoted ';', '\n' or '\r'. `quotes & 1` is true inside quotes.
		// [RU] Ищем конец следующей команды: ';' вне кавычек, '\n' или '\r'. `quotes & 1` истинно внутри кавычек.
		// find a \n or ; line break
		text = (char *)textBuf;

		quotes = 0;
		for ( i = 0; i < textLength; i++ ) {
			if ( text[i] == '"' ) {
				quotes++;
			}
			if ( !( quotes & 1 ) &&  text[i] == ';' ) {
				break;	// don't break if inside a quoted string
			}
			if ( text[i] == '\n' || text[i] == '\r' ) {
				break;
			}
		}
			
		text[i] = 0;

		// [EN] Pseudo-command from BufferCommandArgs: take arguments already tokenized earlier.
		// [RU] Псевдокоманда из BufferCommandArgs: берём аргументы, разобранные ранее.
		if ( !idStr::Cmp( text, "_execTokenized" ) ) {
			args = tokenizedCmds[ 0 ];
			tokenizedCmds.RemoveIndex( 0 );
		} else {
			args.TokenizeString( text, false );
		}

		// [EN] Drop the consumed part of the buffer before running the command: exec may insert new text at the front.
		// [RU] Удаляем использованную часть буфера до выполнения команды: exec может вставить новый текст в начало.
		// delete the text from the command buffer and move remaining commands down
		// this is necessary because commands (exec) can insert data at the
		// beginning of the text buffer

		if ( i == textLength ) {
			textLength = 0;
		} else {
			i++;
			textLength -= i;
			memmove( text, text+i, textLength );
		}

		// execute the command line that we have already tokenized
		ExecuteTokenizedString( args );
	}
}

/*
============
idCmdSystemLocal::ArgCompletion_FolderExtension
============
*/
/*
====================
[EN] ArgCompletion_FolderExtension: completes file and folder names for a command.
     The variable part is the second token (args[1]); everything before the last slash is
     extracted as the directory path. `folder` is prepended when stripFolder is true or the
     user has not typed a path yet. Sub-folders are listed first (added with a trailing '/'),
     then files matching each extension from the variadic list (a NULL-terminated list of
     extension strings, e.g. ".cfg", ".map", NULL).
     Results are cached in completionParms keyed by "command + space + arg"; the cache is
     rebuilt only when the typed line changes, then every cached string is passed to callback.
[RU] ArgCompletion_FolderExtension: дополняет имена файлов и папок для команды.
     Переменная часть — второй токен (args[1]); всё до последнего слэша извлекается как путь.
     `folder` подставляется спереди, когда stripFolder истинно или пользователь ещё не ввёл
     путь. Сначала выводятся подпапки (с добавленным '/' в конце), затем файлы с каждым
     расширением из списка переменных аргументов (список строк, завершённый NULL,
     например ".cfg", ".map", NULL).
     Результаты кэшируются в completionParms с ключом "команда + пробел + аргумент"; кэш
     перестраивается, только когда введённая строка изменилась, затем каждая строка кэша
     передаётся в callback.
@param args [EN] Current command arguments (args[0]=command, args[1]=partial path). [RU] Текущие аргументы команды (args[0]=команда, args[1]=частичный путь).
@param callback [EN] Receives each complete suggestion. [RU] Получает каждый готовый вариант.
@param folder [EN] Base folder prefix (for example "def/" or "maps/"). [RU] Базовый префикс папки (например, "def/" или "maps/").
@param stripFolder [EN] True to remove the folder prefix from suggestions. [RU] true, чтобы убрать префикс папки из вариантов.
@param ... [EN] NULL-terminated list of extensions to list. [RU] Список расширений для показа, завершённый NULL.
====================
*/
void idCmdSystemLocal::ArgCompletion_FolderExtension( const idCmdArgs &args, void(*callback)( const char *s ), const char *folder, bool stripFolder, ... ) {
	int i;
	idStr string;
	const char *extension;
	va_list argPtr;

	// [EN] Cache key: "command arg" as currently typed.
	// [RU] Ключ кэша: "команда аргумент" в текущем виде.
	string = args.Argv( 0 );
	string += " ";
	string += args.Argv( 1 );

	// [EN] Rebuild the candidate list only when the typed line changed.
	// [RU] Перестраиваем список вариантов, только если введённая строка изменилась.
	if ( string.Icmp( completionString ) != 0 ) {
		idStr parm, path;
		idFileList *names;

		completionString = string;
		completionParms.Clear();

		// [EN] ExtractFilePath: `path` gets everything up to and including the last '/', `parm` keeps the rest.
		// [RU] ExtractFilePath: в `path` уходит всё до последнего '/' включительно, в `parm` остаётся остаток.
		parm = args.Argv( 1 );
		parm.ExtractFilePath( path );
		if ( stripFolder || path.Length() == 0 ) {
			path = folder + path;
		}
		// [EN] StripTrailing: remove the trailing '/' so ListFiles gets a plain folder name ("" means the root).
		// [RU] StripTrailing: убираем '/' в конце, чтобы ListFiles получил обычное имя папки ("" — корень).
		path.StripTrailing( '/' );

		// [EN] ListFiles(path, "/", true, true): the extension "/" selects sub-folders, the flags mean
		//      "include files/folders" and "sort" (see FileSystem::ListFiles).
		// [RU] ListFiles(path, "/", true, true): расширение "/" выбирает подпапки, флаги означают
		//      «включать файлы/папки» и «сортировать» (см. FileSystem::ListFiles).
		// list folders
		names = fileSystem->ListFiles( path, "/", true, true );
		for ( i = 0; i < names->GetNumFiles(); i++ ) {
			idStr name = names->GetFile( i );				// [EN] Strip removes the prefix/suffix repeatedly; folders get a trailing '/', files do not.
				// [RU] Strip убирает префикс/суффикс повторно; папки получают '/' в конце, файлы — нет.
				if ( stripFolder ) {
					name.Strip( folder );
				} else {
					name.Strip( "/" );
				}
				name = args.Argv( 0 ) + ( " " + name ) + "/";
			completionParms.Append( name );
		}
		fileSystem->FreeFileList( names );

		// [EN] Walk the variable-argument list of extensions until the terminating NULL.
		// [RU] Перебираем список расширений из переменных аргументов до завершающего NULL.
		// list files
		va_start( argPtr, stripFolder );
		for ( extension = va_arg( argPtr, const char * ); extension; extension = va_arg( argPtr, const char * ) ) {
			names = fileSystem->ListFiles( path, extension, true, true );
			for ( i = 0; i < names->GetNumFiles(); i++ ) {
				idStr name = names->GetFile( i );
				if ( stripFolder ) {
					name.Strip( folder );
				} else {
					name.Strip( "/" );
				}
				name = args.Argv( 0 ) + ( " " + name );
				completionParms.Append( name );
			}
			fileSystem->FreeFileList( names );
		}
		va_end( argPtr );
	}
	// [EN] Report all cached candidates (both freshly built and reused).
	// [RU] Передаём все варианты из кэша (и только что построенные, и переиспользованные).
	for ( i = 0; i < completionParms.Num(); i++ ) {
		callback( completionParms[i] );
	}
}

/*
============
idCmdSystemLocal::ArgCompletion_DeclName
============
*/
/*
====================
[EN] ArgCompletion_DeclName: suggests declaration names of one type (for example
     entityDef names for "spawn <Tab>"). If declManager is not created yet (early startup)
     it simply returns. For every declaration of the given type it builds
     "command name" and passes it to callback.
[RU] ArgCompletion_DeclName: подсказывает имена деклараций заданного типа (например,
     имена entityDef для "spawn <Tab>"). Если declManager ещё не создан (ранний старт),
     функция просто выходит. Для каждой декларации указанного типа собирает
     "команда имя" и передаёт в callback.
@param args [EN] Current command arguments; args[0] is the command name. [RU] Текущие аргументы; args[0] — имя команды.
@param callback [EN] Receives each "command declname" suggestion. [RU] Получает каждую подсказку "команда имя_декларации".
@param type [EN] Declaration type as declType_t (cast from int). [RU] Тип декларации как declType_t (приведён из int).
====================
*/
void idCmdSystemLocal::ArgCompletion_DeclName( const idCmdArgs &args, void(*callback)( const char *s ), int type ) {
	int i, num;

	if ( declManager == NULL ) {
		return;
	}
	num = declManager->GetNumDecls( (declType_t)type );
	for ( i = 0; i < num; i++ ) {
		callback( idStr( args.Argv( 0 ) ) + " " + declManager->DeclByIndex( (declType_t)type, i , false )->GetName() );
	}
}

/*
============
idCmdSystemLocal::SetupReloadEngine
============
*/
/*
====================
[EN] SetupReloadEngine: used by "reloadEngine"-style commands. It appends "reloadEngine\n"
     to the command buffer and remembers the original arguments in postReload. After the
     engine reloads, PostReloadEngine() queues the saved command again so that a command
     like "reloadEngine + map foo" can finish its work.
[RU] SetupReloadEngine: используется командами вида "reloadEngine". Дописывает "reloadEngine\n"
     в буфер команд и запоминает исходные аргументы в postReload. После перезагрузки движка
     PostReloadEngine() снова ставит сохранённую команду в очередь, чтобы команда вроде
     "reloadEngine + map foo" довела работу до конца.
@param args [EN] Arguments to replay after the reload. [RU] Аргументы для повторного выполнения после перезагрузки.
====================
*/
void idCmdSystemLocal::SetupReloadEngine( const idCmdArgs &args ) {
	BufferCommandText( CMD_EXEC_APPEND, "reloadEngine\n" );
	postReload = args;
}

/*
============
idCmdSystemLocal::PostReloadEngine
============
*/
/*
====================
[EN] PostReloadEngine: called after the engine has been reloaded. If a command was
     saved by SetupReloadEngine(), it is queued again through BufferCommandArgs (keeping
     the original tokenization), postReload is cleared and the function returns true.
[RU] PostReloadEngine: вызывается после перезагрузки движка. Если команда была сохранена
     SetupReloadEngine(), она снова ставится в очередь через BufferCommandArgs (с сохранением
     исходной разбивки на аргументы), postReload очищается, функция возвращает true.
@return [EN] True if a saved command was re-queued, false if there was nothing to do. [RU] true, если сохранённая команда поставлена в очередь, false — если делать нечего.
====================
*/
bool idCmdSystemLocal::PostReloadEngine( void ) {
	// [EN] No saved command: nothing to replay.
	// [RU] Сохранённой команды нет: повторять нечего.
	if ( !postReload.Argc() ) {
		return false;
	}
	BufferCommandArgs( CMD_EXEC_APPEND, postReload );
	postReload.Clear();
	return true;
}
