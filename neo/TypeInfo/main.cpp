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

// [EN] Precompiled header: pulls in idlib, shared framework headers and global pointers (common, sys, ...).
// [RU] Предкомпилированный заголовок: подключает idlib, общие заголовки framework и глобальные указатели (common, sys, ...).
#include "../idlib/precompiled.h"
// [EN] Platform/system declarations needed by the Sys_* and idSysLocal stubs below.
// [RU] Платформенные/системные объявления, нужные заглушкам Sys_* и idSysLocal ниже.
#include "../sys/sys_local.h"
// [EN] Stops the precompiled header here (MSVC): the following includes are compiled normally.
// [RU] Останавливает предкомпилированный заголовок (MSVC): следующие включения компилируются обычным образом.
#pragma hdrstop

// [EN] Declarations of the Type Info Generator itself.
// [RU] Объявления самого генератора информации о типах.
#include "TypeInfoGen.h"

/*
[EN] main.cpp - standalone host program for the Type Info Generator.
[RU] main.cpp - автономная исполняющая программа для генератора информации о типах.

[EN] The generator is built as a small console tool. It links only a minimal part
     of the engine, so this file provides no-op stubs for idCommon, idSys and the
     Sys_* platform layer, initializes idLib/fileSystem, and runs idTypeInfoGen on
     the requested source directory.
[RU] Генератор собирается как небольшая консольная утилита. Он компонует только
     минимальную часть движка, поэтому этот файл предоставляет пустые заглушки для
     idCommon, idSys и платформенного слоя Sys_*, инициализирует idLib/fileSystem
     и запускает idTypeInfoGen для указанного каталога исходников.
*/

// [EN] Engine global pointers required at link time; left NULL because the generator uses no sessions, declarations or event loop.
// [RU] Глобальные указатели движка, необходимые при компоновке; остаются NULL, так как генератор не использует сессии, декларации и цикл событий.
idSession *			session = NULL;		// [EN] Unused session pointer (NULL). [RU] Неиспользуемый указатель сессии (NULL).
idDeclManager *		declManager = NULL;	// [EN] Unused declaration manager pointer (NULL). [RU] Неиспользуемый указатель менеджера деклараций (NULL).
idEventLoop *		eventLoop = NULL;	// [EN] Unused event loop pointer (NULL). [RU] Неиспользуемый указатель цикла событий (NULL).

/*
[EN] Stub implementation of idEventLoop::JournalLevel required by the linker;
     returns 0, i.e. journaling is disabled.
[RU] Заглушка idEventLoop::JournalLevel, необходимая компоновщику;
     возвращает 0, то есть журналирование отключено.

@return [EN] Always 0 (no journal level). [RU] Всегда 0 (уровень журналирования отсутствует).
*/
int idEventLoop::JournalLevel( void ) const { return 0; }

/*
==============================================================

	idCommon

[RU] Раздел idCommon: заглушка общей подсистемы движка для консольного генератора.
[EN] Section idCommon: stub of the engine common subsystem for the console generator.
==============================================================
*/

/*
[EN] STDIO_PRINT - printf-style helper macro used by the variadic idCommonLocal
     methods. It assumes the enclosing function has a parameter named `fmt`
     followed by `...`:
       pre  - text printed before the formatted message;
       post - text printed after the formatted message.
     Declares a local va_list `argptr`, prints pre, prints fmt with vprintf,
     then prints post.
[RU] STDIO_PRINT - вспомогательный макрос в стиле printf для вариативных методов
     idCommonLocal. Предполагает, что в охватывающей функции есть параметр `fmt`
     и следующие за ним `...`:
       pre  - текст, выводимый перед отформатированным сообщением;
       post - текст, выводимый после отформатированного сообщения.
     Объявляет локальную переменную va_list `argptr`, печатает pre, затем fmt
     через vprintf и после этого печатает post.

@param pre [EN] Literal text printed before the formatted message. [RU] Текст, выводимый перед отформатированным сообщением.
@param post [EN] Literal text printed after the formatted message. [RU] Текст, выводимый после отформатированного сообщения.
*/
#define STDIO_PRINT( pre, post )	\
	va_list argptr;					\
	va_start( argptr, fmt );		\
	printf( pre );					\
	vprintf( fmt, argptr );			\
	printf( post );					\
	va_end( argptr )


/*
[EN] idCommonLocal - minimal stub implementation of idCommon for the standalone
     Type Info Generator. Most methods are empty no-ops; Printf/Warning/Error
     write to stdout through STDIO_PRINT, and Error/FatalError terminate the
     process with exit(0). This is enough for idlib and the generator itself;
     no rendering, GUI, config or tool support exists.
[RU] idCommonLocal - минимальная заглушка реализации idCommon для автономного
     генератора информации о типах. Большинство методов пусты; Printf/Warning/Error
     пишут в stdout через STDIO_PRINT, а Error/FatalError завершают процесс через
     exit(0). Этого достаточно для idlib и самого генератора; поддержки рендеринга,
     GUI, конфигов и инструментов здесь нет.
*/
class idCommonLocal : public idCommon {
public:
	/*
	[EN] Constructor: nothing to initialize, all services are stubbed.
	[RU] Конструктор: инициализировать нечего, все службы являются заглушками.
	*/
							idCommonLocal( void ) {}

	/*
	[EN] No-op stub: engine initialization is not used by the generator.
	[RU] Пустая заглушка: инициализация движка генератору не нужна.

	@param argc [EN] Number of command-line arguments (ignored). [RU] Количество аргументов командной строки (игнорируется).
	@param argv [EN] Array of command-line argument strings (ignored). [RU] Массив строк аргументов командной строки (игнорируется).
	@param cmdline [EN] Combined command-line string (ignored). [RU] Объединённая строка командной строки (игнорируется).
	*/
	virtual void			Init( int argc, const char **argv, const char *cmdline ) {}
	/*
	[EN] No-op stub: engine shutdown is not needed by the generator.
	[RU] Пустая заглушка: завершение движка генератору не нужно.
	*/
	virtual void			Shutdown( void ) {}
	/*
	[EN] No-op stub: does not terminate the process (unlike the real idCommon).
	[RU] Пустая заглушка: не завершает процесс (в отличие от настоящего idCommon).
	*/
	virtual void			Quit( void ) {}
	/*
	[EN] Reports the common subsystem as initialized so idlib checks pass.
	[RU] Сообщает, что общая подсистема инициализирована, чтобы проверки idlib проходили.

	@return [EN] Always true. [RU] Всегда true.
	*/
	virtual bool			IsInitialized( void ) const { return true; }
	/*
	[EN] No-op stub: the generator does not run engine frames.
	[RU] Пустая заглушка: генератор не выполняет кадры движка.
	*/
	virtual void			Frame( void ) {}
	/*
	[EN] No-op stub: no GUI or command execution in the generator.
	[RU] Пустая заглушка: в генераторе нет GUI и выполнения команд.

	@param execCmd [EN] Whether to execute pending commands (ignored). [RU] Выполнять ли отложенные команды (игнорируется).
	@param network [EN] Network frame flag (ignored). [RU] Флаг сетевого кадра (игнорируется).
	*/
	virtual void			GUIFrame( bool execCmd, bool network  ) {}
	/*
	[EN] No-op stub: background/asynchronous work is not used.
	[RU] Пустая заглушка: фоновая/асинхронная работа не используется.
	*/
	virtual void			Async( void ) {}
	/*
	[EN] No-op stub: startup cvar handling is not needed.
	[RU] Пустая заглушка: обработка стартовых cvar не нужна.

	@param match [EN] Cvar name or match pattern (ignored). [RU] Имя cvar или шаблон поиска (игнорируется).
	@param once [EN] Whether to apply the startup value only once (ignored). [RU] Применять ли стартовое значение только один раз (игнорируется).
	*/
	virtual void			StartupVariable( const char *match, bool once ) {}
	/*
	[EN] No-op stub: tools are not initialized by the generator.
	[RU] Пустая заглушка: инструменты в генераторе не инициализируются.

	@param tool [EN] Tool flags to initialize (ignored). [RU] Флаги инициализируемого инструмента (игнорируются).
	@param dict [EN] Tool configuration dictionary (ignored). [RU] Словарь настроек инструмента (игнорируется).
	*/
	virtual void			InitTool( const toolFlag_t tool, const idDict *dict ) {}
	/*
	[EN] No-op stub: tool activation is not supported.
	[RU] Пустая заглушка: активация инструментов не поддерживается.

	@param active [EN] True to activate the tool, false to deactivate (ignored). [RU] True для активации инструмента, false для деактивации (игнорируется).
	*/
	virtual void			ActivateTool( bool active ) {}
	/*
	[EN] No-op stub: configuration is never written to disk.
	[RU] Пустая заглушка: конфигурация никогда не записывается на диск.

	@param filename [EN] Output config file name (ignored). [RU] Имя выходного файла конфигурации (игнорируется).
	*/
	virtual void			WriteConfigToFile( const char *filename ) {}
	/*
	[EN] No-op stub: flagged cvars are never written to disk.
	[RU] Пустая заглушка: отмеченные cvar никогда не записываются на диск.

	@param filename [EN] Output file name (ignored). [RU] Имя выходного файла (игнорируется).
	@param flags [EN] Cvar flag mask selecting variables to write (ignored). [RU] Маска флагов cvar для отбора переменных (игнорируется).
	@param setCmd [EN] Command prefix emitted before each cvar line (ignored). [RU] Команда-префикс перед каждой строкой cvar (игнорируется).
	*/
	virtual void			WriteFlaggedCVarsToFile( const char *filename, int flags, const char *setCmd ) {}
	/*
	[EN] No-op stub: console output redirection is not supported.
	[RU] Пустая заглушка: перенаправление вывода консоли не поддерживается.

	@param buffer [EN] Destination buffer for captured console output (ignored). [RU] Буфер назначения для перехваченного вывода консоли (игнорируется).
	@param buffersize [EN] Size of buffer in bytes (ignored). [RU] Размер буфера в байтах (игнорируется).
	@param flush [EN] Callback receiving buffered text when flushed (ignored). [RU] Колбэк, получающий буфер при сбросе (игнорируется).
	*/
	virtual void			BeginRedirect( char *buffer, int buffersize, void (*flush)( const char * ) ) {}
	/*
	[EN] No-op stub: matches BeginRedirect, which does nothing.
	[RU] Пустая заглушка: парная к BeginRedirect, который ничего не делает.
	*/
	virtual void			EndRedirect( void ) {}
	/*
	[EN] No-op stub: refresh-on-print behavior is not implemented.
	[RU] Пустая заглушка: поведение обновления при печати не реализовано.

	@param set [EN] Requested refresh-on-print state (ignored). [RU] Запрошенное состояние обновления при печати (игнорируется).
	*/
	virtual void			SetRefreshOnPrint( bool set ) {}
	/*
	[EN] Prints a printf-formatted message to standard output (no prefix or suffix).
	[RU] Печатает сообщение в стандартный вывод (без префикса и суффикса).

	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Variadic arguments corresponding to fmt. [RU] Вариативные аргументы, соответствующие fmt.
	*/
	virtual void			Printf( const char *fmt, ... ) { STDIO_PRINT( "", "" ); }
	/*
	[EN] Prints a message from an existing va_list to standard output via vprintf.
	[RU] Печатает сообщение из готового va_list в стандартный вывод через vprintf.

	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param arg [EN] Already-started va_list with arguments for fmt. [RU] Уже инициализированный va_list с аргументами для fmt.
	*/
	virtual void			VPrintf( const char *fmt, va_list arg ) { vprintf( fmt, arg ); }
	/*
	[EN] Disabled debug print: the STDIO_PRINT call is commented out, so it does nothing.
	[RU] Отключённая отладочная печать: вызов STDIO_PRINT закомментирован, поэтому метод ничего не делает.

	@param fmt [EN] printf-style format string (ignored). [RU] Строка формата в стиле printf (игнорируется).
	@param ... [EN] Variadic arguments corresponding to fmt (ignored). [RU] Вариативные аргументы, соответствующие fmt (игнорируются).
	*/
	virtual void			DPrintf( const char *fmt, ... ) { /*STDIO_PRINT( "", "" );*/ }
	/*
	[EN] Prints "WARNING: " + formatted message + newline to standard output.
	[RU] Печатает "WARNING: " + отформатированное сообщение + перевод строки в стандартный вывод.

	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Variadic arguments corresponding to fmt. [RU] Вариативные аргументы, соответствующие fmt.
	*/
	virtual void			Warning( const char *fmt, ... ) { STDIO_PRINT( "WARNING: ", "\n" ); }
	/*
	[EN] Disabled debug warning: the STDIO_PRINT call is commented out, so it does nothing.
	[RU] Отключённое отладочное предупреждение: вызов STDIO_PRINT закомментирован, поэтому метод ничего не делает.

	@param fmt [EN] printf-style format string (ignored). [RU] Строка формата в стиле printf (игнорируется).
	@param ... [EN] Variadic arguments corresponding to fmt (ignored). [RU] Вариативные аргументы, соответствующие fmt (игнорируются).
	*/
	virtual void			DWarning( const char *fmt, ...) { /*STDIO_PRINT( "WARNING: ", "\n" );*/ }
	/*
	[EN] No-op stub: there is no warning buffer to print.
	[RU] Пустая заглушка: буфера предупреждений для вывода нет.
	*/
	virtual void			PrintWarnings( void ) {}
	/*
	[EN] No-op stub: there is no warning buffer to clear.
	[RU] Пустая заглушка: буфера предупреждений для очистки нет.

	@param reason [EN] Reason text for diagnostics (ignored). [RU] Текст причины для диагностики (игнорируется).
	*/
	virtual void			ClearWarnings( const char *reason ) {}
	/*
	[EN] Prints "ERROR: " + formatted message + newline to standard output,
	     then terminates the process with exit(0).
	[RU] Печатает "ERROR: " + отформатированное сообщение + перевод строки в стандартный вывод,
	     затем завершает процесс через exit(0).

	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Variadic arguments corresponding to fmt. [RU] Вариативные аргументы, соответствующие fmt.
	*/
	virtual void			Error( const char *fmt, ... ) { STDIO_PRINT( "ERROR: ", "\n" ); exit(0); }
	/*
	[EN] Prints "FATAL ERROR: " + formatted message + newline to standard output,
	     then terminates the process with exit(0).
	[RU] Печатает "FATAL ERROR: " + отформатированное сообщение + перевод строки в стандартный вывод,
	     затем завершает процесс через exit(0).

	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Variadic arguments corresponding to fmt. [RU] Вариативные аргументы, соответствующие fmt.
	*/
	virtual void			FatalError( const char *fmt, ... ) { STDIO_PRINT( "FATAL ERROR: ", "\n" ); exit(0); }
	/*
	[EN] Stub: no language dictionary is available in the generator.
	[RU] Заглушка: словарь языков в генераторе недоступен.

	@return [EN] Always NULL. [RU] Всегда NULL.
	*/
	virtual const idLangDict *GetLanguageDict() { return NULL; }
	/*
	[EN] Stub: key binding lookup is not implemented.
	[RU] Заглушка: поиск привязки клавиш не реализован.

	@param bind [EN] Binding command string (ignored). [RU] Строка команды привязки (игнорируется).
	@return [EN] Always NULL. [RU] Всегда NULL.
	*/
	virtual const char *	KeysFromBinding( const char *bind ) { return NULL; }
	/*
	[EN] Stub: reverse key binding lookup is not implemented.
	[RU] Заглушка: обратный поиск привязки клавиш не реализован.

	@param key [EN] Key name (ignored). [RU] Имя клавиши (игнорируется).
	@return [EN] Always NULL. [RU] Всегда NULL.
	*/
	virtual const char *	BindingFromKey( const char *key ) { return NULL; }
	/*
	[EN] Stub: input is not polled, so no button is ever pressed.
	[RU] Заглушка: ввод не опрашивается, поэтому ни одна кнопка не нажата.

	@param key [EN] Button index (ignored). [RU] Индекс кнопки (игнорируется).
	@return [EN] Always 0 (released). [RU] Всегда 0 (отпущена).
	*/
	virtual int				ButtonState( int key ) { return 0; }
	/*
	[EN] Stub: input is not polled, so no key is ever pressed.
	[RU] Заглушка: ввод не опрашивается, поэтому ни одна клавиша не нажата.

	@param key [EN] Key index (ignored). [RU] Индекс клавиши (игнорируется).
	@return [EN] Always 0 (released). [RU] Всегда 0 (отпущена).
	*/
	virtual int				KeyState( int key ) { return 0; }
};

/*
[EN] Global boolean cvar referenced by idlib code (e.g., developer diagnostics); required for linking.
[RU] Глобальная булева cvar, на которую ссылается код idlib (например, отладочная диагностика); нужна для компоновки.
*/
idCVar com_developer( "developer", "0", CVAR_BOOL|CVAR_SYSTEM, "developer mode" );

/*
[EN] commonLocal - the single stub idCommon instance; common - global idCommon pointer used by idlib.
[RU] commonLocal - единственный экземпляр заглушки idCommon; common - глобальный указатель idCommon, используемый idlib.
*/
idCommonLocal		commonLocal;	// [EN] Storage for the stub idCommon implementation. [RU] Хранилище экземпляра заглушки idCommon.
idCommon *			common = &commonLocal;	// [EN] Global common pointer required by idlib. [RU] Глобальный указатель common, необходимый idlib.

/*
==============================================================

	idSys

[RU] Раздел idSys: заглушки платформенного слоя (файлы, каталоги, потоки, события).
[EN] Section idSys: stubs of the platform layer (files, directories, threads, events).
==============================================================
*/

/*
[EN] No-op stub for creating a directory; the generator never creates directories itself.
[RU] Пустая заглушка создания каталога; генератор сам каталоги не создаёт.

@param path [EN] Directory path that would be created (ignored). [RU] Путь создаваемого каталога (игнорируется).
*/
void			Sys_Mkdir( const char *path ) {}
/*
[EN] Stub: reports no file time stamp.
[RU] Заглушка: сообщает нулевую метку времени файла.

@param fp [EN] Open file handle (ignored). [RU] Дескриптор открытого файла (игнорируется).
@return [EN] Always 0. [RU] Всегда 0.
*/
ID_TIME_T			Sys_FileTimeStamp( FILE *fp ) { return 0; }

#ifdef _WIN32

// [EN] Windows CRT headers for _getcwd (io.h/direct.h) and _findfirst/_findnext (io.h).
// [RU] Заголовки CRT Windows для _getcwd (io.h/direct.h) и _findfirst/_findnext (io.h).
#include <io.h>
#include <direct.h>

/*
[EN] Returns the current working directory, truncated right after the first
     case-insensitive occurrence of CD_BASEDIR ("Doom" base-folder marker).
     The result points to a function-static buffer overwritten by later calls.
[RU] Возвращает текущий рабочий каталог, обрезанный сразу после первого
     регистронезависимого вхождения CD_BASEDIR (маркер базового каталога "Doom").
     Результат указывает на статический буфер функции, перезаписываемый при следующих вызовах.

@return [EN] Pointer to the static truncated current-directory string. [RU] Указатель на статическую строку текущего каталога (возможно, обрезанную).
*/
const char *Sys_Cwd( void ) {
	static char cwd[1024];	// [EN] Static buffer holding the current working directory (kept alive for the returned pointer). [RU] Статический буфер текущего рабочего каталога (живёт после возврата указателя).

	_getcwd( cwd, sizeof( cwd ) - 1 );	// [EN] Read the current directory, leaving room for a terminator. [RU] Читает текущий каталог с запасом места под нулевой терминатор.
	cwd[sizeof( cwd ) - 1] = 0;	// [EN] Force null termination in case the buffer was filled completely. [RU] Принудительно ставит нулевой терминатор, если буфер заполнен полностью.

	int i = idStr::FindText( cwd, CD_BASEDIR, false );	// [EN] Index of the CD_BASEDIR substring, case-insensitive search (-1 if absent). [RU] Индекс подстроки CD_BASEDIR, поиск без учёта регистра (-1, если не найдено).
	if ( i >= 0 ) {	// [EN] If the base-folder marker exists, cut the path right after it. [RU] Если маркер базового каталога найден, обрезает путь сразу после него.
		cwd[i + strlen( CD_BASEDIR )] = '\0';
	}

	return cwd;
}

/*
[EN] Stub: the generator has no CD path.
[RU] Заглушка: у генератора нет пути к компакт-диску.

@return [EN] Empty string "". [RU] Пустая строка "".
*/
const char *Sys_DefaultCDPath( void ) {
	return "";
}

/*
[EN] Default base path is the current working directory (see Sys_Cwd).
[RU] Базовый путь по умолчанию — текущий рабочий каталог (см. Sys_Cwd).

@return [EN] Pointer returned by Sys_Cwd(). [RU] Указатель, возвращённый Sys_Cwd().
*/
const char *Sys_DefaultBasePath( void ) {
	return Sys_Cwd();
}

/*
[EN] Default save path is taken from the "fs_basepath" cvar.
[RU] Путь сохранения по умолчанию берётся из cvar "fs_basepath".

@return [EN] Value of the "fs_basepath" cvar string. [RU] Значение строковой cvar "fs_basepath".
*/
const char *Sys_DefaultSavePath( void ) {
	return cvarSystem->GetCVarString( "fs_basepath" );
}

/*
[EN] Stub: the executable path is not needed by the generator.
[RU] Заглушка: путь к исполняемому файлу генератору не нужен.

@return [EN] Empty string "". [RU] Пустая строка "".
*/
const char *Sys_EXEPath( void ) {
	return "";
}

/*
[EN] Lists files or directories of `directory` whose names match "*extension".
     A single "/" as extension lists subdirectories; any other extension lists
     non-directory entries (files) matching that suffix. Returned names are
     appended to `list`; "." and ".." are not filtered out by this function.
[RU] Перечисляет файлы или каталоги `directory`, имена которых соответствуют "*extension".
     Расширение "/" (один символ) перечисляет подкаталоги; любое другое расширение
     перечисляет не-каталоги (файлы) с таким суффиксом. Найденные имена добавляются
     в `list`; "." и ".." эта функция не отфильтровывает.

@param directory [EN] Directory to scan. [RU] Каталог для сканирования.
@param extension [EN] Extension filter such as ".cpp", "/" for directories, or NULL for all non-directory entries. [RU] Фильтр расширения, например ".cpp", "/" для каталогов или NULL для всех не-каталогов.
@param list [EN] Output list; cleared first and filled with matching entry names. [RU] Выходной список; сначала очищается, затем заполняется подходящими именами.
@return [EN] Number of entries appended, or -1 if the search could not start. [RU] Количество добавленных записей или -1, если поиск не удалось начать.
*/
int Sys_ListFiles( const char *directory, const char *extension, idStrList &list ) {
	idStr		search;		// [EN] Wildcard pattern "directory\*extension" passed to _findfirst. [RU] Шаблон "directory\*extension", передаваемый в _findfirst.
	struct _finddata_t findinfo;	// [EN] Entry information filled by _findfirst/_findnext. [RU] Информация о записи, заполняемая _findfirst/_findnext.
	int			findhandle;	// [EN] Search handle returned by _findfirst (-1 on failure). [RU] Дескриптор поиска из _findfirst (-1 при ошибке).
	int			flag;		// [EN] Filter mask: 0 collects directories, _A_SUBDIR collects non-directories. [RU] Маска фильтра: 0 собирает каталоги, _A_SUBDIR собирает не-каталоги.

	if ( !extension) {	// [EN] NULL extension means "any extension". [RU] NULL вместо расширения означает "любое расширение".
		extension = "";
	}

	// passing a slash as extension will find directories
	// [RU] передача косой черты в качестве расширения позволяет находить каталоги
	if ( extension[0] == '/' && extension[1] == 0 ) {	// [EN] Exactly "/" selects directories. [RU] Ровно "/" выбирает каталоги.
		extension = "";
		flag = 0;
	} else {
		flag = _A_SUBDIR;
	}

	// [EN] Build the Win32 wildcard pattern "<directory>\*<extension>". [RU] Формирует шаблон Win32 "<directory>\*<extension>".
	sprintf( search, "%s\\*%s", directory, extension );

	// search
	// [RU] поиск
	list.Clear();

	findhandle = _findfirst( search, &findinfo );
	if ( findhandle == -1 ) {	// [EN] No match or the directory could not be opened. [RU] Совпадений нет или каталог не удалось открыть.
		return -1;
	}

	do {
		// [EN] XOR filter: flag 0 keeps directories, flag _A_SUBDIR keeps non-directories. [RU] Фильтр XOR: flag 0 оставляет каталоги, flag _A_SUBDIR оставляет не-каталоги.
		if ( flag ^ ( findinfo.attrib & _A_SUBDIR ) ) {
			list.Append( findinfo.name );
		}
	} while ( _findnext( findhandle, &findinfo ) != -1 );

	_findclose( findhandle );

	return list.Num();
}

#else

// [EN] Non-Windows fallback stubs: no directory scanning, empty paths.
// [RU] Заглушки для платформ, отличных от Windows: сканирование каталогов не выполняется, пути пустые.
const char *	Sys_DefaultCDPath( void ) { return ""; }
const char *	Sys_DefaultBasePath( void ) { return ""; }
const char *	Sys_DefaultSavePath( void ) { return ""; }
int				Sys_ListFiles( const char *directory, const char *extension, idStrList &list ) { return 0; }

#endif

/*
[EN] Thread-management globals referenced by sys/idlib code; unused by the single-threaded generator.
[RU] Глобальные переменные управления потоками, на которые ссылается код sys/idlib; не используются однопоточным генератором.
*/
xthreadInfo *	g_threads[MAX_THREADS];	// [EN] Array of thread info pointers (engine global). [RU] Массив указателей на информацию о потоках (глобальная переменная движка).
int				g_thread_count;	// [EN] Number of created threads (engine global). [RU] Количество созданных потоков (глобальная переменная движка).

/*
[EN] No-op stub: the generator does not create threads.
[RU] Пустая заглушка: генератор не создаёт потоки.

@param function [EN] Thread entry function (ignored). [RU] Входная функция потока (игнорируется).
@param parms [EN] Argument passed to the thread function (ignored). [RU] Аргумент, передаваемый функции потока (игнорируется).
@param priority [EN] Requested thread priority (ignored). [RU] Запрашиваемый приоритет потока (игнорируется).
@param info [EN] Thread info structure to initialize (ignored). [RU] Структура информации о потоке для инициализации (игнорируется).
@param name [EN] Thread name (ignored). [RU] Имя потока (игнорируется).
@param threads [EN] Array of thread info pointers to register the thread in (ignored). [RU] Массив указателей на информацию о потоках для регистрации (игнорируется).
@param thread_count [EN] Pointer to the thread counter to increment (ignored). [RU] Указатель на счётчик потоков для увеличения (игнорируется).
*/
void			Sys_CreateThread( xthread_t function, void *parms, xthreadPriority priority, xthreadInfo &info, const char *name, xthreadInfo *threads[MAX_THREADS], int *thread_count ) {}
/*
[EN] No-op stub: there are no threads to destroy.
[RU] Пустая заглушка: потоков для уничтожения нет.

@param info [EN] Thread info structure (ignored). [RU] Структура информации о потоке (игнорируется).
*/
void			Sys_DestroyThread( xthreadInfo& info ) {}

/*
[EN] No-op stub: critical sections are never actually entered.
[RU] Пустая заглушка: критическая секция фактически не захватывается.

@param index [EN] Critical section index (ignored). [RU] Индекс критической секции (игнорируется).
*/
void			Sys_EnterCriticalSection( int index ) {}
/*
[EN] No-op stub: critical sections are never actually left.
[RU] Пустая заглушка: критическая секция фактически не освобождается.

@param index [EN] Critical section index (ignored). [RU] Индекс критической секции (игнорируется).
*/
void			Sys_LeaveCriticalSection( int index ) {}

/*
[EN] No-op stub: the generator never waits for events.
[RU] Пустая заглушка: генератор никогда не ожидает событий.

@param index [EN] Event index (ignored). [RU] Индекс события (игнорируется).
*/
void			Sys_WaitForEvent( int index ) {}
/*
[EN] No-op stub: the generator never triggers events.
[RU] Пустая заглушка: генератор никогда не инициирует события.

@param index [EN] Event index (ignored). [RU] Индекс события (игнорируется).
*/
void			Sys_TriggerEvent( int index ) {}

/*
==============
idSysLocal stub
==============
*/
// [RU] Заглушки методов idSysLocal: минимальные реализации системных служб, нужные только для компоновки генератора.
// [EN] Stubs of idSysLocal methods: minimal system-service implementations needed only to link the generator.

/*
[EN] No-op stub for debug console output.
[RU] Пустая заглушка отладочного вывода в консоль.

@param fmt [EN] printf-style format string (ignored). [RU] Строка формата в стиле printf (игнорируется).
@param ... [EN] Variadic arguments corresponding to fmt (ignored). [RU] Вариативные аргументы, соответствующие fmt (игнорируются).
*/
void			idSysLocal::DebugPrintf( const char *fmt, ... ) {}
/*
[EN] No-op stub for debug console output from a va_list.
[RU] Пустая заглушка отладочного вывода в консоль из va_list.

@param fmt [EN] printf-style format string (ignored). [RU] Строка формата в стиле printf (игнорируется).
@param arg [EN] Variadic argument list (ignored). [RU] Список вариативных аргументов (игнорируется).
*/
void			idSysLocal::DebugVPrintf( const char *fmt, va_list arg ) {}

/*
[EN] Stub: returns 0 clock ticks.
[RU] Заглушка: возвращает 0 тиков часов.

@return [EN] Always 0.0. [RU] Всегда 0.0.
*/
double			idSysLocal::GetClockTicks( void ) { return 0.0; }
/*
[EN] Stub: reports 1.0 tick per second (avoids division by zero).
[RU] Заглушка: сообщает 1.0 тик в секунду (чтобы избежать деления на ноль).

@return [EN] Always 1.0. [RU] Всегда 1.0.
*/
double			idSysLocal::ClockTicksPerSecond( void ) { return 1.0; }
/*
[EN] Stub: returns a zero processor identifier.
[RU] Заглушка: возвращает нулевой идентификатор процессора.

@return [EN] Always (cpuid_t)0. [RU] Всегда (cpuid_t)0.
*/
cpuid_t			idSysLocal::GetProcessorId( void ) { return (cpuid_t)0; }
/*
[EN] Stub: returns an empty processor description.
[RU] Заглушка: возвращает пустое описание процессора.

@return [EN] Empty string "". [RU] Пустая строка "".
*/
const char *	idSysLocal::GetProcessorString( void ) { return ""; }
/*
[EN] Stub: returns an empty FPU state description.
[RU] Заглушка: возвращает пустое описание состояния FPU.

@return [EN] Empty string "". [RU] Пустая строка "".
*/
const char *	idSysLocal::FPU_GetState( void ) { return ""; }
/*
[EN] Stub: pretends the x87 FPU stack is empty.
[RU] Заглушка: считает, что стек x87 FPU пуст.

@return [EN] Always true. [RU] Всегда true.
*/
bool			idSysLocal::FPU_StackIsEmpty( void ) { return true; }
/*
[EN] No-op stub: does not change the flush-to-zero mode.
[RU] Пустая заглушка: не изменяет режим flush-to-zero.

@param enable [EN] Requested FTZ state (ignored). [RU] Запрошенное состояние FTZ (игнорируется).
*/
void			idSysLocal::FPU_SetFTZ( bool enable ) {}
/*
[EN] No-op stub: does not change the denormals-are-zero mode.
[RU] Пустая заглушка: не изменяет режим denormals-are-zero.

@param enable [EN] Requested DAZ state (ignored). [RU] Запрошенное состояние DAZ (игнорируется).
*/
void			idSysLocal::FPU_SetDAZ( bool enable ) {}

/*
[EN] Stub: reports that locking memory failed (memory is not locked).
[RU] Заглушка: сообщает, что блокировка памяти не удалась (память не блокируется).

@param ptr [EN] Pointer to the memory range (ignored). [RU] Указатель на диапазон памяти (игнорируется).
@param bytes [EN] Number of bytes to lock (ignored). [RU] Количество блокируемых байт (игнорируется).
@return [EN] Always false. [RU] Всегда false.
*/
bool			idSysLocal::LockMemory( void *ptr, int bytes ) { return false; }
/*
[EN] Stub: reports that unlocking memory failed.
[RU] Заглушка: сообщает, что разблокировка памяти не удалась.

@param ptr [EN] Pointer to the memory range (ignored). [RU] Указатель на диапазон памяти (игнорируется).
@param bytes [EN] Number of bytes to unlock (ignored). [RU] Количество разблокируемых байт (игнорируется).
@return [EN] Always false. [RU] Всегда false.
*/
bool			idSysLocal::UnlockMemory( void *ptr, int bytes ) { return false; }

/*
[EN] Stub: fills the call stack array with zero addresses instead of collecting a real stack trace.
[RU] Заглушка: заполняет массив стека вызовов нулевыми адресами вместо сбора реальной трассировки.

@param callStack [EN] Output array of addresses to zero. [RU] Выходной массив адресов, заполняемый нулями.
@param callStackSize [EN] Number of entries in callStack. [RU] Количество элементов в callStack.
*/
void			idSysLocal::GetCallStack( address_t *callStack, const int callStackSize ) { memset( callStack, 0, callStackSize * sizeof( callStack[0] ) ); }
/*
[EN] Stub: returns an empty formatted call stack string.
[RU] Заглушка: возвращает пустую отформатированную строку стека вызовов.

@param callStack [EN] Array of addresses (ignored). [RU] Массив адресов (игнорируется).
@param callStackSize [EN] Number of entries in callStack (ignored). [RU] Количество элементов в callStack (игнорируется).
@return [EN] Empty string "". [RU] Пустая строка "".
*/
const char *	idSysLocal::GetCallStackStr( const address_t *callStack, const int callStackSize ) { return ""; }
/*
[EN] Stub: returns an empty call stack string for the given depth.
[RU] Заглушка: возвращает пустую строку стека вызовов для заданной глубины.

@param depth [EN] Stack depth in frames (ignored). [RU] Глубина стека в кадрах (игнорируется).
@return [EN] Empty string "". [RU] Пустая строка "".
*/
const char *	idSysLocal::GetCallStackCurStr( int depth ) { return ""; }
/*
[EN] No-op stub: no symbol table is initialized by the generator.
[RU] Пустая заглушка: генератор не инициализирует таблицу символов.
*/
void			idSysLocal::ShutdownSymbols( void ) {}

/*
[EN] Stub: dynamic library loading is not supported, returns invalid handle 0.
[RU] Заглушка: загрузка динамических библиотек не поддерживается, возвращает неверный дескриптор 0.

@param dllName [EN] Library file name (ignored). [RU] Имя файла библиотеки (игнорируется).
@return [EN] Always 0. [RU] Всегда 0.
*/
int				idSysLocal::DLL_Load( const char *dllName ) { return 0; }
/*
[EN] Stub: library symbol lookup is not supported.
[RU] Заглушка: поиск символа в библиотеке не поддерживается.

@param dllHandle [EN] Library handle from DLL_Load (ignored). [RU] Дескриптор библиотеки из DLL_Load (игнорируется).
@param procName [EN] Exported symbol name (ignored). [RU] Имя экспортируемого символа (игнорируется).
@return [EN] Always NULL. [RU] Всегда NULL.
*/
void *			idSysLocal::DLL_GetProcAddress( int dllHandle, const char *procName ) { return NULL; }
/*
[EN] No-op stub: nothing to unload.
[RU] Пустая заглушка: выгружать нечего.

@param dllHandle [EN] Library handle (ignored). [RU] Дескриптор библиотеки (игнорируется).
*/
void			idSysLocal::DLL_Unload( int dllHandle ) { }
/*
[EN] No-op stub: does not build a library file name (dllName is left untouched).
[RU] Пустая заглушка: не формирует имя файла библиотеки (dllName не изменяется).

@param baseName [EN] Base library name (ignored). [RU] Базовое имя библиотеки (игнорируется).
@param dllName [EN] Output buffer for the file name (ignored). [RU] Выходной буфер для имени файла (игнорируется).
@param maxLength [EN] Size of dllName in characters (ignored). [RU] Размер dllName в символах (игнорируется).
*/
void			idSysLocal::DLL_GetFileName( const char *baseName, char *dllName, int maxLength ) { }

/*
[EN] Stub: returns a zero-initialized mouse-button event instead of generating a real input event.
     Local variable `ev` (sysEvent_t) is zero-filled with memset and returned.
[RU] Заглушка: возвращает обнулённое событие кнопки мыши вместо формирования реального события ввода.
     Локальная переменная `ev` (sysEvent_t) обнуляется через memset и возвращается.

@param button [EN] Mouse button number (ignored). [RU] Номер кнопки мыши (игнорируется).
@param down [EN] True for press, false for release (ignored). [RU] True для нажатия, false для отпускания (игнорируется).
@return [EN] Zero-filled sysEvent_t. [RU] Заполненная нулями структура sysEvent_t.
*/
sysEvent_t		idSysLocal::GenerateMouseButtonEvent( int button, bool down ) { sysEvent_t ev; memset( &ev, 0, sizeof( ev ) ); return ev; }
/*
[EN] Stub: returns a zero-initialized mouse-move event instead of generating a real input event.
     Local variable `ev` (sysEvent_t) is zero-filled with memset and returned.
[RU] Заглушка: возвращает обнулённое событие движения мыши вместо формирования реального события ввода.
     Локальная переменная `ev` (sysEvent_t) обнуляется через memset и возвращается.

@param deltax [EN] Horizontal mouse delta (ignored). [RU] Горизонтальная дельта мыши (игнорируется).
@param deltay [EN] Vertical mouse delta (ignored). [RU] Вертикальная дельта мыши (игнорируется).
@return [EN] Zero-filled sysEvent_t. [RU] Заполненная нулями структура sysEvent_t.
*/
sysEvent_t		idSysLocal::GenerateMouseMoveEvent( int deltax, int deltay ) { sysEvent_t ev; memset( &ev, 0, sizeof( ev ) ); return ev; }

/*
[EN] No-op stub: does not open a web browser.
[RU] Пустая заглушка: не открывает веб-браузер.

@param url [EN] URL to open (ignored). [RU] URL для открытия (игнорируется).
@param quit [EN] Whether to quit the application afterwards (ignored). [RU] Завершать ли приложение после этого (игнорируется).
*/
void			idSysLocal::OpenURL( const char *url, bool quit ) { }
/*
[EN] No-op stub: does not launch external processes.
[RU] Пустая заглушка: не запускает внешние процессы.

@param exeName [EN] Executable name/path (ignored). [RU] Имя/путь исполняемого файла (игнорируется).
@param quit [EN] Whether to quit the application afterwards (ignored). [RU] Завершать ли приложение после этого (игнорируется).
*/
void			idSysLocal::StartProcess( const char *exeName, bool quit ) { }

/*
[EN] No-op stub: does not change FPU exception masks.
[RU] Пустая заглушка: не изменяет маски исключений FPU.

@param exceptions [EN] Exception mask flags (ignored). [RU] Флаги маски исключений (игнорируются).
*/
void			idSysLocal::FPU_EnableExceptions( int exceptions ) { }

/*
[EN] sysLocal - the single stub idSys instance; sys - global idSys pointer used by idlib.
[RU] sysLocal - единственный экземпляр заглушки idSys; sys - глобальный указатель idSys, используемый idlib.
*/
idSysLocal		sysLocal;	// [EN] Storage for the stub idSys implementation. [RU] Хранилище экземпляра заглушки idSys.
idSys *			sys = &sysLocal;	// [EN] Global sys pointer required by idlib. [RU] Глобальный указатель sys, необходимый idlib.


/*
==============================================================

	main

==============================================================
*/

// [RU] Раздел main: точка входа консольного генератора.
// [EN] Section main: entry point of the console generator.

/*
[EN] Program entry point. Initializes the minimal idlib environment, creates
     idTypeInfoGen, converts command-line arguments into paths and defines,
     parses the source tree and writes the generated type-info header.
     Usage: TypeInfoGen [sourceDir] [outputHeader] [define...]
       sourceDir    - directory relative to "../<SOURCE_CODE_BASE_FOLDER>/"
                      (default: "../<SOURCE_CODE_BASE_FOLDER>/game");
       outputHeader - output header relative to the same prefix
                      (default: "../<SOURCE_CODE_BASE_FOLDER>/game/gamesys/GameTypeInfo.h");
       define...    - optional preprocessor defines; when omitted, defaults are
                      __cplusplus, GAME_DLL and ID_TYPEINFO.
     SOURCE_CODE_BASE_FOLDER expands to "neo" (framework/Licensee.h).
[RU] Точка входа программы. Инициализирует минимальное окружение idlib, создаёт
     idTypeInfoGen, преобразует аргументы командной строки в пути и определения,
     разбирает дерево исходников и записывает сгенерированный заголовок типов.
     Использование: TypeInfoGen [sourceDir] [outputHeader] [define...]
       sourceDir    - каталог относительно "../<SOURCE_CODE_BASE_FOLDER>/"
                      (по умолчанию: "../<SOURCE_CODE_BASE_FOLDER>/game");
       outputHeader - выходной заголовок относительно того же префикса
                      (по умолчанию: "../<SOURCE_CODE_BASE_FOLDER>/game/gamesys/GameTypeInfo.h");
       define...    - необязательные макроопределения препроцессора; если не заданы,
                      используются __cplusplus, GAME_DLL и ID_TYPEINFO.
     SOURCE_CODE_BASE_FOLDER раскрывается в "neo" (framework/Licensee.h).

@param argc [EN] Number of command-line arguments including the program name. [RU] Количество аргументов командной строки, включая имя программы.
@param argv [EN] Argument strings: argv[1] source dir, argv[2] output header, argv[3..] defines. [RU] Строки аргументов: argv[1] каталог исходников, argv[2] выходной заголовок, argv[3..] макроопределения.
@return [EN] Always 0 (fatal parser errors terminate the process earlier via exit(0)). [RU] Всегда 0 (фатальные ошибки разбора завершают процесс раньше через exit(0)).
*/
int main( int argc, char** argv ) {
	idStr fileName, sourcePath;	// [EN] fileName: output header path; sourcePath: source directory to scan. [RU] fileName: путь выходного заголовка; sourcePath: каталог исходников для сканирования.
	idTypeInfoGen *generator;	// [EN] Heap-allocated generator instance (deleted before shutdown). [RU] Экземпляр генератора в куче (удаляется перед завершением).

	// [EN] Publish the stub common/sys pointers and engine subsystems to idLib's global pointers. [RU] Публикует указатели заглушек common/sys и подсистем движка в глобальных указателях idLib.
	idLib::common = common;
	idLib::cvarSystem = cvarSystem;
	idLib::fileSystem = fileSystem;
	idLib::sys = sys;

	// [EN] Initialize idlib, commands, cvars, static idCVar objects and the virtual file system. [RU] Инициализирует idlib, команды, cvar, статические объекты idCVar и виртуальную файловую систему.
	idLib::Init();
	cmdSystem->Init();
	cvarSystem->Init();
	idCVar::RegisterStaticVars();
	fileSystem->Init();

	generator = new idTypeInfoGen;

	// [EN] Source directory: argv[1] under "../<SOURCE_CODE_BASE_FOLDER>/" or default "../<SOURCE_CODE_BASE_FOLDER>/game". [RU] Каталог исходников: argv[1] внутри "../<SOURCE_CODE_BASE_FOLDER>/" или по умолчанию "../<SOURCE_CODE_BASE_FOLDER>/game".
	if ( argc > 1 ) {
		sourcePath = idStr( "../"SOURCE_CODE_BASE_FOLDER"/" ) + argv[1];
	} else {
		sourcePath = "../"SOURCE_CODE_BASE_FOLDER"/game";
	}

	// [EN] Output header: argv[2] under the same prefix or default "../<SOURCE_CODE_BASE_FOLDER>/game/gamesys/GameTypeInfo.h". [RU] Выходной заголовок: argv[2] с тем же префиксом или по умолчанию "../<SOURCE_CODE_BASE_FOLDER>/game/gamesys/GameTypeInfo.h".
	if ( argc > 2 ) {
		fileName = idStr( "../"SOURCE_CODE_BASE_FOLDER"/" ) + argv[2];
	} else {
		fileName = "../"SOURCE_CODE_BASE_FOLDER"/game/gamesys/GameTypeInfo.h";
	}

	// [EN] Preprocessor defines: all arguments from argv[3] on, or the default set when none are supplied (a custom define replaces the defaults completely). [RU] Макроопределения препроцессора: все аргументы начиная с argv[3] либо набор по умолчанию, если они не заданы (своё определение полностью заменяет набор по умолчанию).
	if ( argc > 3 ) {
		for ( int i = 3; i < argc; i++ ) {	// [EN] i: index of the current define argument. [RU] i: индекс текущего аргумента-определения.
			generator->AddDefine( argv[i] );
		}
	} else {
		generator->AddDefine( "__cplusplus" );
		generator->AddDefine( "GAME_DLL" );
		generator->AddDefine( "ID_TYPEINFO" );
	}

	// [EN] Parse the source tree into metadata lists, then emit the generated header. [RU] Разбирает дерево исходников в списки метаданных, затем записывает сгенерированный заголовок.
	generator->CreateTypeInfo( sourcePath );
	generator->WriteTypeInfo( fileName );

	delete generator;

	// [EN] Release the path strings before shutting down the file system. [RU] Освобождает строки путей перед завершением файловой системы.
	fileName.Clear();
	sourcePath.Clear();

	// [EN] Shut down subsystems in reverse order; false = do not reload the file system. [RU] Завершает подсистемы в обратном порядке; false = не перезагружать файловую систему.
	fileSystem->Shutdown( false );
	cvarSystem->Shutdown();
	cmdSystem->Shutdown();
	idLib::ShutDown();

	return 0;
}
