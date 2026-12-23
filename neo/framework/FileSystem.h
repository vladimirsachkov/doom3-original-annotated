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

#ifndef __FILESYSTEM_H__
#define __FILESYSTEM_H__

/*
===============================================================================

	[EN] File overview: the virtual file system of Doom 3 (interface; implementation
	     in FileSystem.cpp). Game code never opens files with stdio directly: it
	     calls fileSystem->ReadFile / OpenFileRead etc. with a path like
	     "def/player.def". The file system looks for that path in every mounted
	     source in priority order: the active mod folder (fs_game), the base game
	     folder (base/), and every .pk4 archive (a ZIP file, see Unzip.h); the
	     first match wins, so a file in a mod overrides the same path from base.
	[RU] Обзор файла: виртуальная файловая система Doom 3 (интерфейс; реализация в
	     FileSystem.cpp). Игровой код никогда не открывает файлы через stdio напрямую:
	     он вызывает fileSystem->ReadFile / OpenFileRead и т. п. с путём вроде
	     "def/player.def". Файловая система ищет этот путь во всех подключённых
	     источниках по приоритету: папка активного мода (fs_game), папка основной игры
	     (base/) и каждый архив .pk4 (ZIP-файл, см. Unzip.h); побеждает первое
	     совпадение, поэтому файл мода перекрывает тот же путь из base.

	[EN] Rules from the original comment:
	       - always use '/' as the separator; the file system converts it for the OS;
	       - all file and directory names are treated as case-insensitive;
	       - paths for the file system are relative to the game folder, without a
	         leading slash and usually without the base/ or mod prefix.
	[RU] Правила из оригинального комментария:
	       - всегда используйте '/' как разделитель; файловая система сама переведёт его
	         под ОС;
	       - все имена файлов и папок считаются нечувствительными к регистру;
	       - пути для файловой системы относительны папке игры, без ведущего слэша и
	         обычно без префикса base/ или папки мода.

	[EN] Path cvars (where the file system looks and writes):
	       fs_basepath - local installation folder (the purchased game), read-only;
	       fs_savepath - configs, save games, downloaded files, read & write;
	       fs_cdpath   - CD/DVD disc path, read-only;
	       fs_devpath  - files created during development, read & write.
	     fs_game selects the active mod folder (empty = base game); this is what
	     "+set fs_game mymod" changes, and it is the key to loading a mod.
	[RU] Cvar'ы путей (где файловая система ищет и пишет):
	       fs_basepath — папка локальной установки (купленная игра), только чтение;
	       fs_savepath — конфиги, сохранения, скачанные файлы, чтение и запись;
	       fs_cdpath   — путь к CD/DVD, только чтение;
	       fs_devpath  — файлы, созданные при разработке, чтение и запись.
	     fs_game выбирает папку активного мода (пусто = основная игра); именно её меняет
	     "+set fs_game mymod", и это ключ к загрузке мода.

===============================================================================
*/

/*
===============================================================================

	File System

	No stdio calls should be used by any part of the game, because of all sorts
	of directory and separator char issues. Throughout the game a forward slash
	should be used as a separator. The file system takes care of the conversion
	to an OS specific separator. The file system treats all file and directory
	names as case insensitive.

	The following cvars store paths used by the file system:

	"fs_basepath"		path to local install, read-only
	"fs_savepath"		path to config, save game, etc. files, read & write
	"fs_cdpath"			path to cd, read-only
	"fs_devpath"		path to files created during development, read & write

	The base path for file saving can be set to "fs_savepath" or "fs_devpath".

===============================================================================
*/

// [EN] FILE_NOT_FOUND_TIMESTAMP: timestamp value meaning "file does not exist"
//      (also reported for missing files in ReadFile).
// [RU] FILE_NOT_FOUND_TIMESTAMP: значение метки времени «файл не существует»
//      (ReadFile тоже возвращает его для отсутствующих файлов).
static const ID_TIME_T		FILE_NOT_FOUND_TIMESTAMP	= 0xFFFFFFFF;
// [EN] MAX_PURE_PAKS: capacity of checksum lists used by the "pure server" mode
//      (max number of pak files a pure server may reference).
// [RU] MAX_PURE_PAKS: ёмкость списков контрольных сумм режима «чистого сервера»
//      (максимум pak-файлов, на которые может ссылаться чистый сервер).
static const int		MAX_PURE_PAKS				= 128;
// [EN] MAX_OSPATH: size of buffers holding real OS paths.
// [RU] MAX_OSPATH: размер буферов для настоящих путей ОС.
static const int		MAX_OSPATH					= 256;

// modes for OpenFileByMode. used as bit mask internally
/*
====================
[EN] fsMode_t: file open modes. The values are bit numbers, not bits themselves:
     the implementation stores a mask as (1 << FS_READ), (1 << FS_WRITE),
     (1 << FS_APPEND) - that is why "mode & (1 << FS_READ)" appears in File.cpp.
[RU] fsMode_t: режимы открытия файла. Значения — это номера битов, а не сами биты:
     реализация хранит маску как (1 << FS_READ), (1 << FS_WRITE), (1 << FS_APPEND) —
     поэтому в File.cpp встречается "mode & (1 << FS_READ)".
====================
*/
typedef enum {
	FS_READ		= 0,
	FS_WRITE	= 1,
	FS_APPEND	= 2
} fsMode_t;

/*
====================
[EN] fsPureReply_t: answer of SetPureServerChecksums() when a pure server asks the
     client to use only certain pak files.
       PURE_OK      - configuration accepted, connection may continue as is;
       PURE_RESTART - the game has to restart (reloadEngine) to switch paks;
       PURE_MISSING - the client lacks some pak files (they can be downloaded);
       PURE_NODLL   - no matching game DLL could be extracted from the paks.
[RU] fsPureReply_t: ответ SetPureServerChecksums(), когда чистый сервер требует от
     клиента использовать только определённые pak-файлы.
       PURE_OK      — конфигурация принята, можно продолжать как есть;
       PURE_RESTART — игру нужно перезапустить (reloadEngine) для смены паков;
       PURE_MISSING — у клиента нет части pak-файлов (их можно скачать);
       PURE_NODLL   — подходящую игровую DLL не удалось извлечь из паков.
====================
*/
typedef enum {
	PURE_OK,		// we are good to connect as-is
	PURE_RESTART,	// restart required
	PURE_MISSING,	// pak files missing on the client
	PURE_NODLL		// no DLL could be extracted
} fsPureReply_t;

// [EN] dlType_t: what a background download refers to - a URL (http/ftp) or a local file.
// [RU] dlType_t: на что ссылается фоновая загрузка — URL (http/ftp) или локальный файл.
typedef enum {
	DLTYPE_URL,
	DLTYPE_FILE
} dlType_t;

// [EN] dlStatus_t: state machine of one background download.
//      DL_WAIT - queued; DL_INPROGRESS - running; DL_DONE - finished successfully;
//      DL_ABORTING - abort requested (next progress callback forces abort -> DL_FAILED);
//      DL_FAILED - failed/aborted.
// [RU] dlStatus_t: состояние одной фоновой загрузки.
//      DL_WAIT — в очереди; DL_INPROGRESS — выполняется; DL_DONE — успешно завершена;
//      DL_ABORTING — запрошена отмена (следующий вызов прогресса приведёт к DL_FAILED);
//      DL_FAILED — ошибка/отмена.
typedef enum {
	DL_WAIT,		// waiting in the list for beginning of the download
	DL_INPROGRESS,	// in progress
	DL_DONE,		// download completed, success
	DL_ABORTING,	// this one can be set during a download, it will force the next progress callback to abort - then will go to DL_FAILED
	DL_FAILED
} dlStatus_t;

// [EN] dlMime_t: how a downloaded file will be used: executed (FILE_EXEC) or opened
//      as data/package (FILE_OPEN).
// [RU] dlMime_t: как будет использован скачанный файл: выполнен (FILE_EXEC) или
//      открыт как данные/пакет (FILE_OPEN).
typedef enum {
	FILE_EXEC,
	FILE_OPEN
} dlMime_t;

// [EN] findFile_t: result of idFileSystem::FindFile().
//      FIND_NO - not found; FIND_YES - found in a loose folder, regular pak or an
//      addon pak already in the search list; FIND_ADDON - found in an addon pak that
//      is not in the search list yet, so a restart/reload is needed.
// [RU] findFile_t: результат idFileSystem::FindFile().
//      FIND_NO — не найден; FIND_YES — найден в папке, обычном паке или addon-паке,
//      уже входящем в список поиска; FIND_ADDON — найден в addon-паке, которого ещё нет
//      в списке поиска, поэтому нужен перезапуск/перезагрузка.
typedef enum {
	FIND_NO,
	FIND_YES,
	FIND_ADDON
} findFile_t;

/*
====================
[EN] urlDownload_t: progress and status of a URL download. `url` is the source
     address; `dlerror` holds the last error text; `dltotal`/`dlnow` are total and
     current byte counts; `dlstatus` is a legacy numeric status; `status` is the
     dlStatus_t state.
[RU] urlDownload_t: прогресс и состояние загрузки по URL. `url` — адрес источника;
     `dlerror` — текст последней ошибки; `dltotal`/`dlnow` — общий и текущий объём
     в байтах; `dlstatus` — устаревший числовой статус; `status` — состояние dlStatus_t.
====================
*/
typedef struct urlDownload_s {
	idStr				url;
	char				dlerror[ MAX_STRING_CHARS ];
	int					dltotal;
	int					dlnow;
	int					dlstatus;
	dlStatus_t			status;
} urlDownload_t;

/*
====================
[EN] fileDownload_t: parameters of a local file read used by the download system:
     current position, total length and memory buffer.
[RU] fileDownload_t: параметры чтения локального файла системой загрузки: текущая
     позиция, полная длина и буфер в памяти.
====================
*/
typedef struct fileDownload_s {
	int					position;
	int					length;
	void *				buffer;
} fileDownload_t;

/*
====================
[EN] backgroundDownload_t: one task in the background download queue. `next` links
     tasks (set by the file system); `opcode` chooses URL or local file; `f` is the
     local idFile (when reading a file); `file`/`url` hold the per-kind data;
     `completed` is set by the background thread and polled by the main thread.
[RU] backgroundDownload_t: одна задача в очереди фоновых загрузок. `next` связывает
     задачи (ставит файловая система); `opcode` выбирает URL или локальный файл; `f` —
     локальный idFile (при чтении файла); `file`/`url` хранят данные своего вида;
     `completed` выставляет фоновый поток, а читает основной.
@param next [EN] Next task in the queue (managed by the file system). [RU] Следующая задача очереди (управляет файловая система).
@param opcode [EN] DLTYPE_URL or DLTYPE_FILE. [RU] DLTYPE_URL или DLTYPE_FILE.
@param f [EN] Local file handle for DLTYPE_FILE (NULL otherwise). [RU] Локальный файл для DLTYPE_FILE (иначе NULL).
@param file [EN] Local file transfer state. [RU] Состояние передачи локального файла.
@param url [EN] URL transfer state. [RU] Состояние передачи по URL.
@param completed [EN] True when the background thread finished the task. [RU] true, когда фоновый поток завершил задачу.
====================
*/
typedef struct backgroundDownload_s {
	struct backgroundDownload_s	*next;	// set by the fileSystem
	dlType_t			opcode;
	idFile *			f;
	fileDownload_t		file;
	urlDownload_t		url;
	volatile bool		completed;
} backgroundDownload_t;

/*
====================
[EN] idFileList: result of ListFiles()/ListFilesTree() - the base path that was
     scanned and the list of found names/relative paths. Free it with
     fileSystem->FreeFileList().
[RU] idFileList: результат ListFiles()/ListFilesTree() — просканированный базовый путь
     и список найденных имён/относительных путей. Освобождать через
     fileSystem->FreeFileList().
====================
*/
// file list for directory listings
class idFileList {
	friend class idFileSystemLocal;
public:
/*
====================
[EN] GetBasePath: returns the relative base path that was passed to ListFiles().
[RU] GetBasePath: возвращает относительный базовый путь, переданный в ListFiles().
@return [EN] Base path string. [RU] Строка базового пути.
====================
*/
	const char *			GetBasePath( void ) const { return basePath; }
/*
====================
[EN] GetNumFiles: number of found entries in this list.
[RU] GetNumFiles: число найденных элементов в списке.
@return [EN] Entry count. [RU] Количество элементов.
====================
*/
	int						GetNumFiles( void ) const { return list.Num(); }
/*
====================
[EN] GetFile: name (or relative path, if fullRelativePath was requested) of entry `index`.
[RU] GetFile: имя (или относительный путь, если запрашивался fullRelativePath) элемента `index`.
@param index [EN] Entry index 0..GetNumFiles()-1. [RU] Индекс элемента 0..GetNumFiles()-1.
@return [EN] Entry string. [RU] Строка элемента.
====================
*/
	const char *			GetFile( int index ) const { return list[index]; }
/*
====================
[EN] GetList: returns the whole list as idStrList.
[RU] GetList: возвращает весь список как idStrList.
@return [EN] Reference to the internal list. [RU] Ссылка на внутренний список.
====================
*/
	const idStrList &		GetList( void ) const { return list; }

private:
	// [EN] basePath: relative path that was listed.
	// [RU] basePath: относительный путь, который перечисляли.
	idStr					basePath;
	// [EN] list: found file/folder names or relative paths, optionally sorted.
	// [RU] list: найденные имена файлов/папок или относительные пути, при необходимости отсортированные.
	idStrList				list;
};

/*
====================
[EN] idModList: list of installed mods returned by ListMods(): `mods` holds folder
     names suitable for the fs_game cvar, `descriptions` holds the text shown in
     the mod selection menu (from the mod's description file).
[RU] idModList: список установленных модов из ListMods(): `mods` хранит имена папок,
     подходящие для cvar fs_game, `descriptions` — текст для меню выбора мода (из файла
     описания мода).
====================
*/
// mod list
class idModList {
	friend class idFileSystemLocal;
public:
/*
====================
[EN] GetNumMods: number of installed mods found.
[RU] GetNumMods: сколько установленных модов найдено.
@return [EN] Mod count. [RU] Количество модов.
====================
*/
	int						GetNumMods( void ) const { return mods.Num(); }
/*
====================
[EN] GetMod: folder name of mod `index` (the value to put into fs_game).
[RU] GetMod: имя папки мода `index` (значение для fs_game).
@param index [EN] Mod index 0..GetNumMods()-1. [RU] Индекс мода 0..GetNumMods()-1.
@return [EN] Mod folder name. [RU] Имя папки мода.
====================
*/
	const char *			GetMod( int index ) const { return mods[index]; }
/*
====================
[EN] GetDescription: human-readable description of mod `index` for menus.
[RU] GetDescription: человекочитаемое описание мода `index` для меню.
@param index [EN] Mod index. [RU] Индекс мода.
@return [EN] Description string. [RU] Строка описания.
====================
*/
	const char *			GetDescription( int index ) const { return descriptions[index]; }

private:
	// [EN] mods: mod folder names (fs_game values).
	// [RU] mods: имена папок модов (значения fs_game).
	idStrList				mods;
	// [EN] descriptions: menu descriptions parallel to mods.
	// [RU] descriptions: описания для меню, параллельные mods.
	idStrList				descriptions;
};

/*
====================
[EN] idFileSystem: abstract interface of the virtual file system. The single
     instance is `fileSystem` (declared at the bottom of this header), implemented
     by idFileSystemLocal in FileSystem.cpp. All paths are relative virtual paths
     with '/' separators and case-insensitive names unless stated otherwise.
[RU] idFileSystem: абстрактный интерфейс виртуальной файловой системы. Единственный
     экземпляр — `fileSystem` (объявлен внизу этого заголовка), реализация —
     idFileSystemLocal в FileSystem.cpp. Все пути — относительные виртуальные пути
     с разделителем '/' и именами без учёта регистра, если не сказано иное.
====================
*/
class idFileSystem {
public:
	virtual					~idFileSystem() {}
							// Initializes the file system.
/*
====================
[EN] Init: initializes the file system at engine startup: reads the fs_* path cvars, builds the search path list (mod folder, base folder, pak files), loads pak headers and registers startup files.
[RU] Init: инициализирует файловую систему при запуске движка: читает cvar'ы путей fs_*, строит список поиска (папка мода, base, pak-файлы), загружает заголовки паков и регистрирует стартовые файлы.
====================
*/
	virtual void			Init( void ) = 0;
							// Restarts the file system.
/*
====================
[EN] Restart: re-initializes the file system with the current cvars (for example after fs_game or fs_basepath changed and the engine is being reloaded).
[RU] Restart: переинициализирует файловую систему с текущими cvar (например, после смены fs_game или fs_basepath при перезагрузке движка).
====================
*/
	virtual void			Restart( void ) = 0;
							// Shutdown the file system.
/*
====================
[EN] Shutdown: shuts the file system down and frees search paths, pak tables and caches. reloading == true means the shutdown is part of an engine reload (reloadEngine), false means the program is exiting.
[RU] Shutdown: выключает файловую систему и освобождает пути поиска, таблицы паков и кэши. reloading == true означает, что выключение — часть перезагрузки движка (reloadEngine), false — завершение программы.
@param reloading [EN] True when called during engine reload rather than final exit. [RU] true при перезагрузке движка, а не при окончательном выходе.
====================
*/
	virtual void			Shutdown( bool reloading ) = 0;
							// Returns true if the file system is initialized.
/*
====================
[EN] IsInitialized: true once Init() has succeeded and until Shutdown().
[RU] IsInitialized: true, если Init() уже выполнен и Shutdown() ещё не было.
@return True if the file system is ready.
====================
*/
	virtual bool			IsInitialized( void ) const = 0;
							// Returns true if we are doing an fs_copyfiles.
/*
====================
[EN] PerformingCopyFiles: true when the developer cvar fs_copyfiles is enabled (loose files read from paks are copied out into folders so they can be edited).
[RU] PerformingCopyFiles: true, когда включён отладочный cvar fs_copyfiles (файлы, прочитанные из паков, копируются в папки, чтобы их можно было редактировать).
====================
*/
	virtual bool			PerformingCopyFiles( void ) const = 0;
							// Returns a list of mods found along with descriptions
							// 'mods' contains the directory names to be passed to fs_game
							// 'descriptions' contains a free form string to be used in the UI
/*
====================
[EN] ListMods: scans the installation for mod folders (fs_basepath / fs_savepath) and returns their names and descriptions for the mod selection menu. The result must be freed with FreeModList().
[RU] ListMods: ищет папки модов в установке (fs_basepath / fs_savepath) и возвращает их имена и описания для меню выбора мода. Результат нужно освободить через FreeModList().
@return New idModList (never NULL; may be empty).
====================
*/
	virtual idModList *		ListMods( void ) = 0;
							// Frees the given mod list
/*
====================
[EN] FreeModList: frees a list returned by ListMods().
[RU] FreeModList: освобождает список, возвращённый ListMods().
@param modList [EN] List to free. [RU] Освобождаемый список.
====================
*/
	virtual void			FreeModList( idModList *modList ) = 0;
							// Lists files with the given extension in the given directory.
							// Directory should not have either a leading or trailing '/'
							// The returned files will not include any directories or '/' unless fullRelativePath is set.
							// The extension must include a leading dot and may not contain wildcards.
							// If extension is "/", only subdirectories will be returned.
/*
====================
[EN] ListFiles: lists files with the given extension in one virtual directory (loose files and files inside paks). relativePath has no leading or trailing '/'. extension includes the dot and has no wildcards; extension "/" returns only sub-folders. With fullRelativePath the results include the relative path (sub-folders get a trailing '/'); sort orders them alphabetically; gamedir optionally overrides the game folder. Free with FreeFileList().
[RU] ListFiles: перечисляет файлы с указанным расширением в одной виртуальной папке (обычные файлы и файлы внутри паков). relativePath без ведущего и замыкающего '/'. extension включает точку и не содержит шаблонов; extension "/" возвращает только подпапки. При fullRelativePath результаты включают относительный путь (у подпапок в конце '/'); sort сортирует по алфавиту; gamedir необязательно переопределяет папку игры. Освобождать через FreeFileList().
@param relativePath [EN] Virtual directory to list (e.g. "def"). [RU] Виртуальная папка для просмотра (например, "def").
@param extension [EN] Extension with dot (e.g. ".def") or "/" for folders only. [RU] Расширение с точкой (например, ".def") или "/" только для папок.
@param sort [EN] True to sort names alphabetically. [RU] true — отсортировать имена по алфавиту.
@param fullRelativePath [EN] True to return paths relative to the game folder. [RU] true — вернуть пути относительно папки игры.
@param gamedir [EN] Optional game folder override (NULL = current). [RU] Необязательная папка игры (NULL — текущая).
@return [EN] New idFileList to be freed with FreeFileList(). [RU] Новый idFileList, освобождаемый через FreeFileList().
====================
*/
	virtual idFileList *	ListFiles( const char *relativePath, const char *extension, bool sort = false, bool fullRelativePath = false, const char* gamedir = NULL ) = 0;
							// Lists files in the given directory and all subdirectories with the given extension.
							// Directory should not have either a leading or trailing '/'
							// The returned files include a full relative path.
							// The extension must include a leading dot and may not contain wildcards.
/*
====================
[EN] ListFilesTree: recursive version of ListFiles(): scans the directory and all its sub-directories; returned names always include the full relative path.
[RU] ListFilesTree: рекурсивная версия ListFiles(): сканирует папку и все её подпапки; возвращаемые имена всегда содержат полный относительный путь.
@param relativePath [EN] Virtual root directory. [RU] Корневая виртуальная папка.
@param extension [EN] Extension with dot (or "/"). [RU] Расширение с точкой (или "/").
@param sort [EN] True to sort results. [RU] true — отсортировать результаты.
@param gamedir [EN] Optional game folder override. [RU] Необязательная папка игры.
@return [EN] New idFileList. [RU] Новый idFileList.
====================
*/
	virtual idFileList *	ListFilesTree( const char *relativePath, const char *extension, bool sort = false, const char* gamedir = NULL ) = 0;
							// Frees the given file list.
/*
====================
[EN] FreeFileList: frees a list returned by ListFiles()/ListFilesTree().
[RU] FreeFileList: освобождает список из ListFiles()/ListFilesTree().
@param fileList [EN] List to free. [RU] Освобождаемый список.
====================
*/
	virtual void			FreeFileList( idFileList *fileList ) = 0;
							// Converts a relative path to a full OS path.
/*
====================
[EN] OSPathToRelativePath: converts a real OS path (e.g. "C:/Games/Doom3/base/maps/e1m1.map") into a virtual relative path ("maps/e1m1.map"). Original quirk: the comment in the header says the opposite, but the implementation (FileSystem.cpp) converts OS path -> relative path. Returns a pointer to a static buffer.
[RU] OSPathToRelativePath: преобразует настоящий путь ОС (например, "C:/Games/Doom3/base/maps/e1m1.map") в виртуальный относительный путь ("maps/e1m1.map"). Особенность оригинала: комментарий в заголовке говорит обратное, но реализация (FileSystem.cpp) переводит путь ОС -> относительный. Возвращает указатель на статический буфер.
@param OSPath [EN] Full OS path. [RU] Полный путь ОС.
@return [EN] Pointer to a static relative path. [RU] Указатель на статический относительный путь.
====================
*/
	virtual const char *	OSPathToRelativePath( const char *OSPath ) = 0;
							// Converts a full OS path to a relative path.
/*
====================
[EN] RelativePathToOSPath: converts a virtual relative path into a full OS path under the folder named by the cvar `basePath` (if that cvar is empty, fs_savepath is used) plus the current game folder. Original quirk: the header comment is swapped with OSPathToRelativePath. Returns a pointer to a static buffer.
[RU] RelativePathToOSPath: преобразует виртуальный относительный путь в полный путь ОС внутри папки из cvar `basePath` (если cvar пуст, берётся fs_savepath) плюс текущая папка игры. Особенность оригинала: комментарий в заголовке перепутан с OSPathToRelativePath. Возвращает указатель на статический буфер.
@param relativePath [EN] Virtual relative path (e.g. "def/player.def"). [RU] Виртуальный относительный путь (например, "def/player.def").
@param basePath [EN] Name of the path cvar to use (fs_devpath, fs_savepath, fs_basepath). [RU] Имя cvar пути (fs_devpath, fs_savepath, fs_basepath).
@return [EN] Pointer to a static OS path. [RU] Указатель на статический путь ОС.
====================
*/
	virtual const char *	RelativePathToOSPath( const char *relativePath, const char *basePath = "fs_devpath" ) = 0;
							// Builds a full OS path from the given components.
/*
====================
[EN] BuildOSPath: joins base path + game folder + relative path into one OS path (with OS separators and case correction on case-sensitive systems). Returns a pointer to a static buffer.
[RU] BuildOSPath: склеивает базовый путь + папку игры + относительный путь в один путь ОС (с разделителями ОС и исправлением регистра на регистрозависимых системах). Возвращает указатель на статический буфер.
@param base [EN] Base folder (e.g. fs_basepath value). [RU] Базовый путь (например, значение fs_basepath).
@param game [EN] Game folder (e.g. "base" or mod folder). [RU] Папка игры (например, "base" или папка мода).
@param relativePath [EN] Path inside the game folder. [RU] Путь внутри папки игры.
@return [EN] Pointer to a static OS path. [RU] Указатель на статический путь ОС.
====================
*/
	virtual const char *	BuildOSPath( const char *base, const char *game, const char *relativePath ) = 0;
							// Creates the given OS path for as far as it doesn't exist already.
/*
====================
[EN] CreateOSPath: creates all directories of the given OS path (recursively) so a file can be written there.
[RU] CreateOSPath: создаёт все папки указанного пути ОС (рекурсивно), чтобы туда можно было записать файл.
@param OSPath [EN] OS path (directory or file path; the file name part is ignored). [RU] Путь ОС (папка или путь к файлу; имя файла не учитывается).
====================
*/
	virtual void			CreateOSPath( const char *OSPath ) = 0;
							// Returns true if a file is in a pak file.
/*
====================
[EN] FileIsInPAK: true if the file is found inside a .pk4 archive (a pak entry) rather than as a loose file on disk.
[RU] FileIsInPAK: true, если файл найден внутри архива .pk4 (запись пака), а не обычным файлом на диске.
@param relativePath [EN] Virtual path of the file. [RU] Виртуальный путь файла.
@return [EN] True if the file lives in a pak. [RU] true, если файл лежит в паке.
====================
*/
	virtual bool			FileIsInPAK( const char *relativePath ) = 0;
							// Returns a space separated string containing the checksums of all referenced pak files.
							// will call SetPureServerChecksums internally to restrict itself
/*
====================
[EN] UpdatePureServerChecksums: recalculates the checksums of all pak files currently referenced by the search paths and locks the file system to them (calls SetPureServerChecksums internally). Used when pure mode is switched on.
[RU] UpdatePureServerChecksums: пересчитывает контрольные суммы всех pak-файлов, на которые ссылаются пути поиска, и ограничивает файловую систему ими (внутри вызывает SetPureServerChecksums). Используется при включении чистого режима.
====================
*/
	virtual void			UpdatePureServerChecksums( void ) = 0;
							// setup the mapping of OS -> game pak checksum
/*
====================
[EN] UpdateGamePakChecksums: scans loaded paks for the binary configuration file, marks binary paks and fills the per-OS table of game pak checksums (mapping an OS to the pak holding its game DLL). Returns true if binary paks were found.
[RU] UpdateGamePakChecksums: просматривает загруженные паки в поисках файла двоичной конфигурации, помечает бинарные паки и заполняет таблицу контрольных сумм игрового пака по ОС (какая ОС — такой пак с игровой DLL). Возвращает true, если бинарные паки найдены.
====================
*/
	virtual bool			UpdateGamePakChecksums( void ) = 0;
							// 0-terminated list of pak checksums
							// if pureChecksums[ 0 ] == 0, all data sources will be allowed
							// otherwise, only pak files that match one of the checksums will be checked for files
							// with the sole exception of .cfg files.
							// the function tries to configure pure mode from the paks already referenced and this new list
							// it returns wether the switch was successfull, and sets the missing checksums
							// the process is verbosive when fs_debug 1
/*
====================
[EN] SetPureServerChecksums: configures pure mode from a server-supplied list. pureChecksums is a 0-terminated array of required pak checksums (if pureChecksums[0] == 0, all data sources are allowed). In pure mode only pak files matching the list are searched for files, except .cfg files. The function tries to configure the search order from the already referenced paks plus this list and returns whether a switch is possible; missing checksums are written to missingChecksums (0-terminated) and missingGamePakChecksum. Verbose output when fs_debug is 1.
[RU] SetPureServerChecksums: настраивает чистый режим по списку от сервера. pureChecksums — массив требуемых контрольных сумм паков, завершённый нулём (если pureChecksums[0] == 0, разрешены все источники данных). В чистом режиме файлы ищутся только в паках, совпадающих со списком, кроме файлов .cfg. Функция пытается выстроить порядок поиска из уже задействованных паков и нового списка и возвращает, возможен ли переход; отсутствующие суммы записываются в missingChecksums (завершённый нулём) и missingGamePakChecksum. При fs_debug 1 выводится подробный лог.
@param pureChecksums [EN] 0-terminated list of required pak checksums. [RU] Список требуемых контрольных сумм паков, завершённый нулём.
@param gamePakChecksum [EN] Checksum of the required game (binary) pak, 0 if any. [RU] Контрольная сумма требуемого игрового (бинарного) пака, 0 — любой.
@param missingChecksums [EN] Output: 0-terminated list of checksums the client lacks. [RU] Выход: список недостающих у клиента сумм, завершённый нулём.
@param missingGamePakChecksum [EN] Output: missing game pak checksum or 0. [RU] Выход: недостающая сумма игрового пака или 0.
@return [EN] fsPureReply_t: PURE_OK, PURE_RESTART, PURE_MISSING or PURE_NODLL. [RU] fsPureReply_t: PURE_OK, PURE_RESTART, PURE_MISSING или PURE_NODLL.
====================
*/
	virtual fsPureReply_t	SetPureServerChecksums( const int pureChecksums[ MAX_PURE_PAKS ], int gamePakChecksum, int missingChecksums[ MAX_PURE_PAKS ], int *missingGamePakChecksum ) = 0;
							// fills a 0-terminated list of pak checksums for a client
							// if OS is -1, give the current game pak checksum. if >= 0, lookup the game pak table (server only)
/*
====================
[EN] GetPureServerChecksums: fills a 0-terminated list of pak checksums describing the current pure configuration (for sending to a client). If OS == -1 the current game pak checksum is returned; if OS >= 0 the per-OS game pak table is looked up (server side only).
[RU] GetPureServerChecksums: заполняет список контрольных сумм паков, завершённый нулём, описывающий текущую чистую конфигурацию (для отправки клиенту). При OS == -1 возвращается текущая сумма игрового пака; при OS >= 0 ищется таблица игровых паков по ОС (только на сервере).
@param checksums [EN] Output array of MAX_PURE_PAKS ints (0-terminated). [RU] Выходной массив из MAX_PURE_PAKS int (завершённый нулём).
@param OS [EN] OS index or -1 for the current game pak checksum. [RU] Индекс ОС или -1 для текущей суммы игрового пака.
@param gamePakChecksum [EN] Output: game pak checksum (may be NULL). [RU] Выход: сумма игрового пака (может быть NULL).
====================
*/
	virtual void			GetPureServerChecksums( int checksums[ MAX_PURE_PAKS ], int OS, int *gamePakChecksum ) = 0;
							// before doing a restart, force the pure list and the search order
							// if the given checksum list can't be completely processed and set, will error out
/*
====================
[EN] SetRestartChecksums: stores the pure-mode checksum list and game pak checksum to be applied on the next engine restart (reloadEngine). FatalError if some checksum cannot be resolved to a known pak.
[RU] SetRestartChecksums: запоминает список контрольных сумм чистого режима и сумму игрового пака, которые нужно применить при следующем перезапуске движка (reloadEngine). FatalError, если какую-то сумму не удалось сопоставить известному паку.
@param pureChecksums [EN] 0-terminated list of required pak checksums. [RU] Список требуемых контрольных сумм паков, завершённый нулём.
@param gamePakChecksum [EN] Required game pak checksum or 0. [RU] Требуемая сумма игрового пака или 0.
====================
*/
	virtual void			SetRestartChecksums( const int pureChecksums[ MAX_PURE_PAKS ], int gamePakChecksum ) = 0;
							// equivalent to calling SetPureServerChecksums with an empty list
/*
====================
[EN] ClearPureChecksums: turns pure mode off (same as SetPureServerChecksums with an empty list); all data sources are allowed again.
[RU] ClearPureChecksums: выключает чистый режим (то же, что SetPureServerChecksums с пустым списком); снова разрешены все источники данных.
====================
*/
	virtual	void			ClearPureChecksums( void ) = 0;
							// get a mask of supported OSes. if not pure, returns -1
/*
====================
[EN] GetOSMask: returns a bitmask of operating systems for which a game (binary) pak is present; -1 when no game pak table is active (not pure / none found).
[RU] GetOSMask: возвращает битовую маску ОС, для которых есть игровой (бинарный) пак; -1, когда таблица игровых паков не активна (не чистый режим / ничего не найдено).
@return [EN] OS bitmask or -1. [RU] Битовая маска ОС или -1.
====================
*/
	virtual int				GetOSMask( void ) = 0;
							// Reads a complete file.
							// Returns the length of the file, or -1 on failure.
							// A null buffer will just return the file length without loading.
							// A null timestamp will be ignored.
							// As a quick check for existance. -1 length == not present.
							// A 0 byte will always be appended at the end, so string ops are safe.
							// The buffer should be considered read-only, because it may be cached for other uses.
/*
====================
[EN] ReadFile: reads a whole file into a newly allocated buffer. Returns the file length, or -1 when the file is not found/fails. If buffer is NULL only the length is returned (existence/size check). timestamp (optional) receives the file time or FILE_NOT_FOUND_TIMESTAMP. One extra 0 byte is appended, so the buffer is safe for string functions. Treat the buffer as read-only: it may be a cached copy. Free it with FreeFile().
[RU] ReadFile: читает файл целиком в новый выделенный буфер. Возвращает длину файла или -1, если файл не найден/ошибка. Если buffer == NULL, возвращается только длина (проверка наличия/размера). timestamp (необязательно) получает время файла или FILE_NOT_FOUND_TIMESTAMP. В конец добавляется лишний байт 0, поэтому буфер безопасен для строковых функций. Считайте буфер только для чтения: это может быть кэшированная копия. Освобождать через FreeFile().
@param relativePath [EN] Virtual path of the file. [RU] Виртуальный путь файла.
@param buffer [EN] Output pointer for the data, or NULL to query length only. [RU] Выходной указатель на данные или NULL, чтобы узнать только длину.
@param timestamp [EN] Optional output file timestamp. [RU] Необязательное выходное время изменения файла.
@return [EN] File length in bytes, or -1 on failure. [RU] Длина файла в байтах или -1 при ошибке.
====================
*/
	virtual int				ReadFile( const char *relativePath, void **buffer, ID_TIME_T *timestamp = NULL ) = 0;
							// Frees the memory allocated by ReadFile.
/*
====================
[EN] FreeFile: frees a buffer returned by ReadFile().
[RU] FreeFile: освобождает буфер, возвращённый ReadFile().
@param buffer [EN] Buffer to free (NULL is allowed). [RU] Освобождаемый буфер (NULL допустим).
====================
*/
	virtual void			FreeFile( void *buffer ) = 0;
							// Writes a complete file, will create any needed subdirectories.
							// Returns the length of the file, or -1 on failure.
/*
====================
[EN] WriteFile: writes the whole buffer to a loose file under the path cvar `basePath` (fs_savepath by default), creating any needed sub-directories. Returns the number of bytes written, or -1 on failure.
[RU] WriteFile: записывает весь буфер в обычный файл внутри папки из cvar `basePath` (по умолчанию fs_savepath), создавая нужные подпапки. Возвращает число записанных байт или -1 при ошибке.
@param relativePath [EN] Virtual path of the file. [RU] Виртуальный путь файла.
@param buffer [EN] Data to write. [RU] Записываемые данные.
@param size [EN] Number of bytes. [RU] Число байт.
@param basePath [EN] Path cvar selecting the root folder (fs_savepath / fs_devpath). [RU] Cvar пути, задающий корневую папку (fs_savepath / fs_devpath).
@return [EN] Bytes written or -1. [RU] Записанные байты или -1.
====================
*/
	virtual int				WriteFile( const char *relativePath, const void *buffer, int size, const char *basePath = "fs_savepath" ) = 0;
							// Removes the given file.
/*
====================
[EN] RemoveFile: deletes a loose file from the save/dev folder and clears the directory cache.
[RU] RemoveFile: удаляет обычный файл из папки сохранения/разработки и сбрасывает кэш каталогов.
@param relativePath [EN] Virtual path of the file. [RU] Виртуальный путь файла.
====================
*/
	virtual void			RemoveFile( const char *relativePath ) = 0;
							// Opens a file for reading.
/*
====================
[EN] OpenFileRead: opens a file for reading from anywhere in the virtual file system (mod/base folders first, then pak archives). Files inside paks are returned as idFile_InZip objects. Returns NULL if the file is not found. allowCopyFiles permits fs_copyfiles copying; gamedir optionally overrides the game folder. Close the result with CloseFile().
[RU] OpenFileRead: открывает файл для чтения из любого места виртуальной файловой системы (сначала папки мода/base, затем pak-архивы). Файлы внутри паков возвращаются как объекты idFile_InZip. Если файл не найден — NULL. allowCopyFiles разрешает копирование при fs_copyfiles; gamedir необязательно переопределяет папку игры. Закрывать через CloseFile().
@param relativePath [EN] Virtual path of the file. [RU] Виртуальный путь файла.
@param allowCopyFiles [EN] Allow copying when fs_copyfiles is on. [RU] Разрешить копирование при включённом fs_copyfiles.
@param gamedir [EN] Optional game folder override. [RU] Необязательное переопределение папки игры.
@return [EN] idFile pointer or NULL. [RU] Указатель на idFile или NULL.
====================
*/
	virtual idFile *		OpenFileRead( const char *relativePath, bool allowCopyFiles = true, const char* gamedir = NULL ) = 0;
							// Opens a file for writing, will create any needed subdirectories.
/*
====================
[EN] OpenFileWrite: opens a loose disk file for writing (truncates an existing file) in the folder named by the `basePath` cvar plus the current game folder, creating sub-directories as needed and clearing the directory cache. Returns NULL on failure. Close with CloseFile().
[RU] OpenFileWrite: открывает обычный файл на диске для записи (существующий файл усекается) в папке из cvar `basePath` плюс текущая папка игры, создавая подпапки и сбрасывая кэш каталогов. При ошибке NULL. Закрывать через CloseFile().
@param relativePath [EN] Virtual path of the file. [RU] Виртуальный путь файла.
@param basePath [EN] Path cvar for the root folder (default fs_savepath). [RU] Cvar пути для корневой папки (по умолчанию fs_savepath).
@return [EN] idFile pointer or NULL. [RU] Указатель на idFile или NULL.
====================
*/
	virtual idFile *		OpenFileWrite( const char *relativePath, const char *basePath = "fs_savepath" ) = 0;
							// Opens a file for writing at the end.
/*
====================
[EN] OpenFileAppend: opens a disk file for appending (stdio mode "ab"); creates the file and sub-directories if missing. sync == true sets handleSync, so every write is flushed immediately. The root folder comes from the `basePath` cvar (default fs_basepath). Close with CloseFile().
[RU] OpenFileAppend: открывает файл на диске для дозаписи (режим stdio "ab"); при отсутствии создаёт файл и подпапки. sync == true включает handleSync, поэтому каждая запись сразу сбрасывается на диск. Корневая папка берётся из cvar `basePath` (по умолчанию fs_basepath). Закрывать через CloseFile().
@param filename [EN] Virtual path of the file. [RU] Виртуальный путь файла.
@param sync [EN] True to flush after every write. [RU] true — сбрасывать буфер после каждой записи.
@param basePath [EN] Path cvar for the root folder (default fs_basepath). [RU] Cvar пути для корневой папки (по умолчанию fs_basepath).
@return [EN] idFile pointer or NULL. [RU] Указатель на idFile или NULL.
====================
*/
	virtual idFile *		OpenFileAppend( const char *filename, bool sync = false, const char *basePath = "fs_basepath" ) = 0;
							// Opens a file for reading, writing, or appending depending on the value of mode.
/*
====================
[EN] OpenFileByMode: convenience dispatcher by fsMode_t: FS_READ -> OpenFileRead, FS_WRITE -> OpenFileWrite, FS_APPEND -> OpenFileAppend(path, true). Any other mode is a FatalError.
[RU] OpenFileByMode: удобный диспетчер по fsMode_t: FS_READ -> OpenFileRead, FS_WRITE -> OpenFileWrite, FS_APPEND -> OpenFileAppend(path, true). Любой другой режим — FatalError.
@param relativePath [EN] Virtual path of the file. [RU] Виртуальный путь файла.
@param mode [EN] FS_READ, FS_WRITE or FS_APPEND. [RU] FS_READ, FS_WRITE или FS_APPEND.
@return [EN] idFile pointer or NULL. [RU] Указатель на idFile или NULL.
====================
*/
	virtual idFile *		OpenFileByMode( const char *relativePath, fsMode_t mode ) = 0;
							// Opens a file for reading from a full OS path.
/*
====================
[EN] OpenExplicitFileRead: opens a real file by its full OS path for reading, bypassing the virtual search paths. Returns NULL if it cannot be opened.
[RU] OpenExplicitFileRead: открывает настоящий файл по полному пути ОС для чтения, минуя виртуальный поиск. При неудаче NULL.
@param OSPath [EN] Full OS path. [RU] Полный путь ОС.
@return [EN] idFile pointer or NULL. [RU] Указатель на idFile или NULL.
====================
*/
	virtual idFile *		OpenExplicitFileRead( const char *OSPath ) = 0;
							// Opens a file for writing to a full OS path.
/*
====================
[EN] OpenExplicitFileWrite: creates/opens a real file by its full OS path for writing, creating directories as needed; bypasses the virtual search paths.
[RU] OpenExplicitFileWrite: создаёт/открывает настоящий файл по полному пути ОС для записи, создавая папки при необходимости; минует виртуальный поиск.
@param OSPath [EN] Full OS path. [RU] Полный путь ОС.
@return [EN] idFile pointer or NULL. [RU] Указатель на idFile или NULL.
====================
*/
	virtual idFile *		OpenExplicitFileWrite( const char *OSPath ) = 0;
							// Closes a file.
/*
====================
[EN] CloseFile: closes and deletes an idFile opened by any of the Open* functions (the destructor closes the underlying handle/zip entry).
[RU] CloseFile: закрывает и удаляет idFile, открытый любой из функций Open* (деструктор закрывает нижележащий handle/запись zip).
@param f [EN] File to close. [RU] Закрываемый файл.
====================
*/
	virtual void			CloseFile( idFile *f ) = 0;
							// Returns immediately, performing the read from a background thread.
/*
====================
[EN] BackgroundDownload: queues a download task (URL or local file) for the background thread and returns immediately; progress/completion is observed through the fields of bgl (status, dlnow, completed).
[RU] BackgroundDownload: ставит задачу загрузки (URL или локальный файл) в очередь фонового потока и сразу возвращает управление; прогресс/завершение отслеживаются по полям bgl (status, dlnow, completed).
@param bgl [EN] Download task description. [RU] Описание задачи загрузки.
====================
*/
	virtual void			BackgroundDownload( backgroundDownload_t *bgl ) = 0;
							// resets the bytes read counter
/*
====================
[EN] ResetReadCount: resets the counter of bytes read through the file system to 0 (used for loading statistics and progress).
[RU] ResetReadCount: сбрасывает счётчик прочитанных файловой системой байт в 0 (для статистики и прогресса загрузки).
====================
*/
	virtual void			ResetReadCount( void ) = 0;
							// retrieves the current read count
/*
====================
[EN] GetReadCount: returns how many bytes were read through the file system since the last ResetReadCount().
[RU] GetReadCount: возвращает, сколько байт прочитано через файловую систему с последнего ResetReadCount().
@return [EN] Byte counter. [RU] Счётчик байт.
====================
*/
	virtual int				GetReadCount( void ) = 0;
							// adds to the read count
/*
====================
[EN] AddToReadCount: adds c bytes to the read counter; called by idFile implementations (idFile_Permanent, idFile_InZip) after reads.
[RU] AddToReadCount: добавляет c байт к счётчику чтения; вызывается реализациями idFile (idFile_Permanent, idFile_InZip) после чтения.
@param c [EN] Number of bytes read. [RU] Число прочитанных байт.
====================
*/
	virtual void			AddToReadCount( int c ) = 0;
							// look for a dynamic module
/*
====================
[EN] FindDLL: locates a dynamic library (game.dll / gamex86.dll, addon DLL) by base name. In normal mode it looks next to the executable first (developer convenience); in pure mode it locates the DLL inside a matching pak and extracts it to disk. The resulting OS path is written into dllPath; updateChecksum, when true, updates the pak checksum associated with that DLL.
[RU] FindDLL: ищет динамическую библиотеку (game.dll / gamex86.dll, DLL аддона) по базовому имени. В обычном режиме сначала смотрит рядом с исполняемым файлом (удобство разработки); в чистом режиме находит DLL внутри подходящего пака и извлекает её на диск. Итоговый путь ОС пишется в dllPath; updateChecksum при true обновляет контрольную сумму пака, связанного с этой DLL.
@param basename [EN] Library base name (e.g. "game"). [RU] Базовое имя библиотеки (например, "game").
@param dllPath [EN] Output buffer of MAX_OSPATH chars receiving the OS path. [RU] Выходной буфер размера MAX_OSPATH для пути ОС.
@param updateChecksum [EN] True to update the DLL pak checksum information. [RU] true — обновить информацию о контрольной сумме пака DLL.
====================
*/
	virtual void			FindDLL( const char *basename, char dllPath[ MAX_OSPATH ], bool updateChecksum ) = 0;
							// case sensitive filesystems use an internal directory cache
							// the cache is cleared when calling OpenFileWrite and RemoveFile
							// in some cases you may need to use this directly
/*
====================
[EN] ClearDirCache: clears the internal cache of directory listings. Needed on case-sensitive file systems after files change outside the file system; OpenFileWrite and RemoveFile call it automatically.
[RU] ClearDirCache: сбрасывает внутренний кэш листингов каталогов. Нужен на регистрозависимых ФС после изменения файлов в обход файловой системы; OpenFileWrite и RemoveFile вызывают его автоматически.
====================
*/
	virtual void			ClearDirCache( void ) = 0;

							// is D3XP installed? even if not running it atm
/*
====================
[EN] HasD3XP: true when the Resurrection of Evil add-on content is installed (even if the game is not currently running it).
[RU] HasD3XP: true, если установлено дополнение Resurrection of Evil (даже если игра сейчас в него не играет).
@return [EN] True if D3XP is installed. [RU] true, если D3XP установлен.
====================
*/
	virtual bool			HasD3XP( void ) = 0;
							// are we using D3XP content ( through a real d3xp run or through a double mod )
/*
====================
[EN] RunningD3XP: true when the current game uses D3XP content (fs_game or fs_game_base equals "d3xp", including double-mod setups).
[RU] RunningD3XP: true, когда текущая игра использует контент D3XP (fs_game или fs_game_base равно "d3xp", включая связку с двойным модом).
@return [EN] True if D3XP content is active. [RU] true, если контент D3XP активен.
====================
*/
	virtual bool			RunningD3XP( void ) = 0;

							// don't use for large copies - allocates a single memory block for the copy
/*
====================
[EN] CopyFile: copies one OS file to another OS path (creates target directories). The whole file is loaded into one memory block, so it is not meant for large copies.
[RU] CopyFile: копирует один файл ОС в другой путь ОС (создаёт папки назначения). Файл целиком загружается в один блок памяти, поэтому не предназначен для больших копий.
@param fromOSPath [EN] Source OS path. [RU] Исходный путь ОС.
@param toOSPath [EN] Destination OS path. [RU] Путь назначения ОС.
====================
*/
	virtual void			CopyFile( const char *fromOSPath, const char *toOSPath ) = 0;

							// lookup a relative path, return the size or 0 if not found
/*
====================
[EN] ValidateDownloadPakForChecksum: checks whether a pak with the given checksum can be offered for download: it must be known, must not be a reserved pak*.pk4, and its binary flag must match isGamePak. On success writes the pak's path relative to its base folder into `path` and returns the pak length; returns 0 otherwise.
[RU] ValidateDownloadPakForChecksum: проверяет, можно ли предложить для скачивания пак с указанной контрольной суммой: он должен быть известен, не быть зарезервированным pak*.pk4, а его бинарный флаг должен совпадать с isGamePak. При успехе записывает путь пака относительно его базовой папки в `path` и возвращает длину пака; иначе 0.
@param checksum [EN] Pak checksum to look for. [RU] Искомая контрольная сумма пака.
@param path [EN] Output buffer of MAX_STRING_CHARS for the relative path. [RU] Выходной буфер размера MAX_STRING_CHARS для относительного пути.
@param isGamePak [EN] Expected binary flag (true for game DLL paks). [RU] Ожидаемый бинарный флаг (true для паков с игровой DLL).
@return [EN] Pak length (> 0) if valid, 0 otherwise. [RU] Длина пака (> 0), если подходит, иначе 0.
====================
*/
	virtual int				ValidateDownloadPakForChecksum( int checksum, char path[ MAX_STRING_CHARS ], bool isGamePak ) = 0;

/*
====================
[EN] MakeTemporaryFile: creates an anonymous temporary file (stdio tmpfile(), read+write) wrapped as idFile; its name is "<tempfile>". Close it with CloseFile() to delete it.
[RU] MakeTemporaryFile: создаёт анонимный временный файл (stdio tmpfile(), чтение+запись), обёрнутый как idFile; имя — "<tempfile>". Закройте через CloseFile(), чтобы удалить его.
@return [EN] idFile pointer or NULL on failure. [RU] Указатель на idFile или NULL при ошибке.
====================
*/
	virtual idFile *		MakeTemporaryFile( void ) = 0;

							// make downloaded pak files known so pure negociation works next time
/*
====================
[EN] AddZipFile: loads a .pk4/.zip file located at fs_savepath/path, marks it as new and appends it to the END of the search path list (lowest priority, temporary until the next restart). Returns the pak checksum, or 0 if loading failed.
[RU] AddZipFile: загружает файл .pk4/.zip из fs_savepath/path, помечает его как новый и добавляет в КОНЕЦ списка поиска (самый низкий приоритет, временно до перезапуска). Возвращает контрольную сумму пака или 0 при ошибке загрузки.
@param path [EN] Path relative to fs_savepath. [RU] Путь относительно fs_savepath.
@return [EN] Pak checksum or 0. [RU] Контрольная сумма пака или 0.
====================
*/
	virtual int				AddZipFile( const char *path ) = 0;

							// look for a file in the loaded paks or the addon paks
							// if the file is found in addons, FS's internal structures are ready for a reloadEngine
/*
====================
[EN] FindFile: looks for a file in loose folders, regular paks and addon paks (addon paks may not be in the search list yet). Returns FIND_NO, FIND_YES, or FIND_ADDON when the file exists only in an addon pak that needs a restart/reload. With scheduleAddons true the addon pak checksum is queued so the next reload includes it.
[RU] FindFile: ищет файл в обычных папках, обычных паках и addon-паках (addon-паки могут ещё не входить в список поиска). Возвращает FIND_NO, FIND_YES или FIND_ADDON, если файл есть только в addon-паке, требующем перезапуска/перезагрузки. При scheduleAddons true сумма addon-пака ставится в очередь, чтобы следующий reload его подключил.
@param path [EN] Virtual path of the file. [RU] Виртуальный путь файла.
@param scheduleAddons [EN] True to schedule addon paks for the next reload. [RU] true — запланировать addon-паки для следующей перезагрузки.
@return [EN] FIND_NO, FIND_YES or FIND_ADDON. [RU] FIND_NO, FIND_YES или FIND_ADDON.
====================
*/
	virtual findFile_t		FindFile( const char *path, bool scheduleAddons = false ) = 0;

							// get map/addon decls and take into account addon paks that are not on the search list
							// the decl 'name' is in the "path" entry of the dict
/*
====================
[EN] GetNumMaps: total number of map declarations (DECL_MAPDEF) known, including maps declared by addon paks that are not in the active search list.
[RU] GetNumMaps: общее число известных деклараций карт (DECL_MAPDEF), включая карты из addon-паков, которых нет в активном списке поиска.
@return [EN] Number of map declarations. [RU] Число деклараций карт.
====================
*/
	virtual int				GetNumMaps() = 0;
/*
====================
[EN] GetMapDecl: returns the dictionary of map declaration number i (regular maps first, then addon maps). A "path" key with the decl name is added; the returned dictionary is a shared static buffer, copy values before the next call.
[RU] GetMapDecl: возвращает словарь декларации карты номер i (сначала обычные карты, затем addon-карты). Добавляется ключ "path" с именем декларации; возвращаемый словарь — общий статический буфер, копируйте значения до следующего вызова.
@param i [EN] Map decl index 0..GetNumMaps()-1. [RU] Индекс декларации карты 0..GetNumMaps()-1.
@return [EN] Pointer to the shared dictionary. [RU] Указатель на общий словарь.
====================
*/
	virtual const idDict *	GetMapDecl( int i ) = 0;
/*
====================
[EN] FindMapScreenshot: computes the screenshot path for a map: "guis/assets/splash/<mapname>.tga". If it does not exist and the map comes from an addon pak, the screenshot is extracted into "guis/assets/splash/addon/<mapname>.tga"; otherwise a placeholder name ("guis/assets/splash/pdtempa") is returned. The result is written into buf (max len chars).
[RU] FindMapScreenshot: вычисляет путь картинки-превью карты: "guis/assets/splash/<имяКарты>.tga". Если её нет, а карта из addon-пака, картинка извлекается в "guis/assets/splash/addon/<имяКарты>.tga"; иначе возвращается имя заглушки ("guis/assets/splash/pdtempa"). Результат пишется в buf (не более len символов).
@param path [EN] Map path/name (e.g. "maps/game/d3dm1"). [RU] Путь/имя карты (например, "maps/game/d3dm1").
@param buf [EN] Output buffer for the resulting path. [RU] Выходной буфер для получившегося пути.
@param len [EN] Size of buf in bytes. [RU] Размер buf в байтах.
====================
*/
	virtual void			FindMapScreenshot( const char *path, char *buf, int len ) = 0;

							// ignore case and seperator char distinctions
/*
====================
[EN] FilenameCompare: compares two file names ignoring letter case and treating '\' and ':' as '/'. Original quirk: like strcmp, it returns TRUE when the names are NOT equal and FALSE when they are equal (used as "if (FilenameCompare(a,b)) // different").
[RU] FilenameCompare: сравнивает два имени файла без учёта регистра, считая '\' и ':' эквивалентными '/'. Особенность оригинала: как strcmp, возвращает TRUE, когда имена НЕ равны, и FALSE, когда равны (используется как "if (FilenameCompare(a,b)) // разные").
@param s1 [EN] First name/path. [RU] Первое имя/путь.
@param s2 [EN] Second name/path. [RU] Второе имя/путь.
@return [EN] True if the names differ, false if they are equal. [RU] true, если имена различаются, false — если равны.
====================
*/
	virtual bool			FilenameCompare( const char *s1, const char *s2 ) const = 0;
};

// [EN] fileSystem: global pointer to the single file system object (points at
//      fileSystemLocal in FileSystem.cpp). Use it instead of stdio for game files.
// [RU] fileSystem: глобальный указатель на единственный объект файловой системы
//      (указывает на fileSystemLocal в FileSystem.cpp). Используйте его вместо stdio
//      для игровых файлов.
extern idFileSystem *		fileSystem;

#endif /* !__FILESYSTEM_H__ */
