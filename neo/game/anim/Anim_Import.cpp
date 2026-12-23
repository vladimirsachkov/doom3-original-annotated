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
[EN] File overview (Anim_Import.cpp): developer model/animation export pipeline.
     Loads the optional MayaImport DLL at runtime and converts Maya source files
     into Doom 3 MD5 assets (mesh/anim/camera) by invoking the exporter with a
     command line. Parses .def files' export sections (mesh/anim/camera entries
     with options, sourcedir/destdir/dest), skips unchanged MD5 files by
     comparing source/destination timestamps, format version and command line,
     creates output folders and reports conversion results. Used by developer
     console commands exportmodels/reexportmodels and model test commands; does
     not affect gameplay directly, only how art assets are produced/rebuilt
     (which models, animations, monsters and weapons appear in the game).
[RU] Обзор файла (Anim_Import.cpp): конвейер экспорта моделей/анимаций для
     разработчиков. Загружает во время работы необязательную DLL MayaImport и
     конвертирует исходники Maya в ассеты Doom 3 формата MD5 (mesh/anim/camera),
     вызывая экспортёр с командной строкой. Разбирает секции export в .def-файлах
     (записи mesh/anim/camera с опциями, sourcedir/destdir/dest), пропускает
     неизменённые MD5-файлы, сравнивая время исходника/результата, версию формата
     и командную строку, создаёт папки вывода и печатает результаты конвертации.
     Используется консольными командами разработчика exportmodels/reexportmodels
     и тестовыми командами моделей; напрямую на геймплей не влияет, определяя
     лишь то, как готовятся/пересобираются ассеты (модели, анимации монстров и оружия).
=============================================================================
*/
#include "../../idlib/precompiled.h"
// [EN] Stop precompiled-header inclusion (shared PCH is used by this translation unit). / [RU] Останавливает включение предкомпилированного заголовка (используется общий PCH).
#pragma hdrstop

// [EN] Include game-local declarations (gameLocal, cvars, anim classes, error/printf helpers). / [RU] Подключение объявлений игры (gameLocal, cvar-ы, классы анимаций, Error/Printf).
#include "../Game_local.h"
// [EN] Include the MayaImport DLL interface header (exporter function pointer types, MD5 version constants). / [RU] Подключение заголовка интерфейса DLL MayaImport (типы указателей функций экспортёра, константы версии MD5).
#include "../../MayaImport/maya_main.h"

/***********************************************************************

	Maya conversion functions

***********************************************************************/

// [EN] Static string holding the last Maya export error/status message ("Ok" on success). / [RU] Статическая строка последней ошибки/статуса экспорта Maya ("Ok" при успехе).
static idStr				Maya_Error;

// [EN] Resolved function pointer to the DLL's Maya_ConvertModel entry point; NULL when DLL is not loaded. / [RU] Указатель на функцию Maya_ConvertModel из DLL; NULL, если DLL не загружена.
static exporterInterface_t	Maya_ConvertModel = NULL;
// [EN] Resolved function pointer to the DLL's Maya_Shutdown cleanup entry point. / [RU] Указатель на функцию Maya_Shutdown из DLL для очистки.
static exporterShutdown_t	Maya_Shutdown = NULL;
// [EN] OS handle of the loaded MayaImport DLL (0 when not loaded). / [RU] OS-хэндл загруженной DLL MayaImport (0, если не загружена).
static int					importDLL = 0;

// [EN] Static flag: true after the first conversion attempt tried to check Maya/load the DLL (prevents retries in original code). / [RU] Статический флаг: true после первой попытки конвертации, когда проверялись Maya/загрузка DLL (в оригинале блокирует повторные попытки).
bool idModelExport::initialized = false;

/*
====================
idModelExport::idModelExport
====================
*/
/*
====================
idModelExport::idModelExport
[EN] Constructor: creates an exporter object with empty src/dest/commandLine and
     force=false by calling Reset(). A new exporter is created per console
     command/test export; does not load the DLL until a conversion is needed.
[RU] Конструктор: создаёт объект экспортёра с пустыми src/dest/commandLine и
     force=false через Reset(). Новый экспортёр создаётся на каждую консольную
     команду/тестовый экспорт; DLL не загружает до необходимости конвертации.
====================
*/
idModelExport::idModelExport() {
	// [EN] Initialize exporter fields (force, commandLine, src, dest) to empty defaults. / [RU] Инициализирует поля экспортёра (force, commandLine, src, dest) пустыми значениями.
	Reset();
}

/*
====================
idModelExport::Shutdown
====================
*/
/*
====================
idModelExport::Shutdown
[EN] Static shutdown: tells the MayaImport DLL to clean up, unloads the DLL,
     clears cached function pointers/error and resets initialized. Called from
     idGameLocal::Shutdown so the exported DLL is released on game shutdown.
[RU] Статическое завершение: просит DLL MayaImport выполнить очистку, выгружает
     DLL, сбрасывает указатели функций/ошибку и initialized. Вызывается из
     idGameLocal::Shutdown, чтобы освободить DLL при завершении игры.
====================
*/
void idModelExport::Shutdown( void ) {
	// [EN] Call the DLL's own shutdown routine if it was loaded. / [RU] Вызывает собственную очистку DLL, если она была загружена.
	if ( Maya_Shutdown ) {
		Maya_Shutdown();
	}

	// [EN] Unload the DLL from the process if a handle exists. / [RU] Выгружает DLL из процесса, если есть хэндл.
	if ( importDLL ) {
		sys->DLL_Unload( importDLL );
	}

	// [EN] Reset handle/function pointers/error string and mark exporter uninitialized. / [RU] Сбрасывает хэндл/указатели функций/строку ошибки и помечает экспортёр неинициализированным.
	importDLL = 0;
	Maya_Shutdown = NULL;
	Maya_ConvertModel = NULL;
	Maya_Error.Clear();
	initialized = false;
}

/*
=====================
idModelExport::CheckMayaInstall

Determines if Maya is installed on the user's machine
=====================
*/
/*
====================
idModelExport::CheckMayaInstall
[EN] Checks whether Maya is installed so model conversion is possible: on
     non-Windows returns false; on Windows opens the registry key
     SOFTWARE\Alias|Wavefront\Maya (version-independent) and returns true if it
     exists. A legacy Maya 4.5 check branch is compiled out with #elif 0.
[RU] Проверяет наличие установленной Maya для конвертации моделей: не на Windows
     всегда false; в Windows открывает ключ реестра SOFTWARE\Alias|Wavefront\Maya
     (без версии) и возвращает true при успехе. Старая ветка для Maya 4.5
     исключена из компиляции через #elif 0.
====================
*/
bool idModelExport::CheckMayaInstall( void ) {
	// [EN] MayaImport DLL works only on Windows; other platforms report no Maya. / [RU] DLL MayaImport работает только в Windows; на других платформах — «нет Maya».
#ifndef _WIN32
	return false;
	// [EN] Dead legacy code (#elif 0): old Maya 4.5 registry lookup, never compiled. / [RU] Мёртвый старый код (#elif 0): поиск ключа Maya 4.5, не компилируется.
#elif 0
	HKEY	hKey;
	long	lres, lType;

	lres = RegOpenKey( HKEY_LOCAL_MACHINE, "SOFTWARE\\Alias|Wavefront\\Maya\\4.5\\Setup\\InstallPath", &hKey );

	if ( lres != ERROR_SUCCESS ) {
		return false;
	}

	lres = RegQueryValueEx( hKey, "MAYA_INSTALL_LOCATION", NULL, (unsigned long*)&lType, (unsigned char*)NULL, (unsigned long*)NULL );

	RegCloseKey( hKey );

	if ( lres != ERROR_SUCCESS ) {
		return false;
	}
	return true;
	// [EN] Active Windows check: only test that the version-independent Maya registry key exists. / [RU] Рабочая проверка Windows: проверяется только наличие ключа реестра Maya без версии.
#else
	// [EN] Registry key handle opened for the Maya key. / [RU] Хэндл ключа реестра Maya.
	HKEY	hKey;
	// [EN] Windows API result code from RegOpenKey (ERROR_SUCCESS on success). / [RU] Код результата RegOpenKey (ERROR_SUCCESS при успехе).
	long	lres;

	// [EN] Original comment kept below: only check the non-version specific key so the import DLL rarely needs updates. / [RU] Оригинальный комментарий ниже: проверяется ключ без версии, чтобы DLL импорта реже обновлять.
	// only check the non-version specific key so that we only have to update the maya dll when new versions are released
	// [EN] Open the Maya registry key; note original code calls RegCloseKey(hKey) before checking lres (quirk kept as-is). / [RU] Открывает ключ реестра Maya; в оригинале RegCloseKey(hKey) вызывается до проверки lres (особенность не исправлялась).
	lres = RegOpenKey( HKEY_LOCAL_MACHINE, "SOFTWARE\\Alias|Wavefront\\Maya", &hKey );
	RegCloseKey( hKey );

	// [EN] Missing key means Maya is not installed. / [RU] Нет ключа — Maya не установлена.
	if ( lres != ERROR_SUCCESS ) {
		return false;
	}
	// [EN] Registry key exists: treat Maya as installed. / [RU] Ключ реестра есть: считаем Maya установленной.
	return true;
#endif
}

/*
=====================
idModelExport::LoadMayaDll

Checks to see if we can load the Maya export dll
=====================
*/
/*
====================
idModelExport::LoadMayaDll
[EN] Finds and loads the MayaImport DLL via the file system, resolves its
     dllEntry, Maya_ConvertModel and Maya_Shutdown functions, validates the
     interface, and calls dllEntry(MD5_VERSION, common, sys) to initialize it.
     On any failure it cleans up handles and calls gameLocal.Error with a
     diagnostic message; an absent DLL simply leaves Maya_ConvertModel NULL.
[RU] Находит и загружает DLL MayaImport через файловую систему, получает функции
     dllEntry, Maya_ConvertModel и Maya_Shutdown, проверяет интерфейс и вызывает
     dllEntry(MD5_VERSION, common, sys) для инициализации. При любой ошибке
     освобождает хэндл и вызывает gameLocal.Error с диагностикой; если DLL не
     найдена, Maya_ConvertModel остаётся NULL.
====================
*/
void idModelExport::LoadMayaDll( void ) {
	// [EN] DLL initialization entry function pointer resolved from the DLL. / [RU] Указатель на входную функцию инициализации DLL.
	exporterDLLEntry_t	dllEntry;
	// [EN] Buffer for the DLL path returned by fileSystem->FindDLL. / [RU] Буфер пути DLL из fileSystem->FindDLL.
	char				dllPath[ MAX_OSPATH ];

	// [EN] Locate the MayaImport DLL in the game paths; if no path is found, leave it unloaded. / [RU] Ищет DLL MayaImport в путях игры; если путь пуст — оставляет незагруженной.
	fileSystem->FindDLL( "MayaImport", dllPath, false );
	if ( !dllPath[ 0 ] ) {
		return;
	}
	// [EN] Load the DLL into the process; stop silently if loading fails. / [RU] Загружает DLL в процесс; молча выходит при ошибке загрузки.
	importDLL = sys->DLL_Load( dllPath );
	if ( !importDLL ) {
		return;
	}

	// [EN] Original comment kept below: look up the DLL interface functions. / [RU] Оригинальный комментарий ниже: получение функций интерфейса DLL.
	// look up the dll interface functions
	// [EN] Resolve the DLL entry point and the two exported conversion/shutdown functions. / [RU] Получает входную точку DLL и две экспортируемые функции конвертации/очистки.
	dllEntry = ( exporterDLLEntry_t )sys->DLL_GetProcAddress( importDLL, "dllEntry" );
	Maya_ConvertModel = ( exporterInterface_t )sys->DLL_GetProcAddress( importDLL, "Maya_ConvertModel" );
	Maya_Shutdown = ( exporterShutdown_t )sys->DLL_GetProcAddress( importDLL, "Maya_Shutdown" );
	// [EN] Validate that all required exports exist; otherwise clean up and report a fatal interface error. / [RU] Проверяет наличие всех экспортов; иначе очистка и фатальная ошибка интерфейса.
	if ( !Maya_ConvertModel || !dllEntry || !Maya_Shutdown ) {
		Maya_ConvertModel = NULL;
		Maya_Shutdown = NULL;
		sys->DLL_Unload( importDLL );
		importDLL = 0;
	// [EN] Abort with an error dialog/console message because the DLL interface is invalid. / [RU] Прерывает работу с ошибкой, так как интерфейс DLL некорректен.
		gameLocal.Error( "Invalid interface on export DLL." );
		return;
	}

	// [EN] Original comment kept below: initialize the DLL with engine version and shared interfaces. / [RU] Оригинальный комментарий ниже: инициализация DLL с версией движка и общими интерфейсами.
	// initialize the DLL
	// [EN] Call dllEntry with MD5_VERSION, common and sys; non-zero result means success. / [RU] Вызывает dllEntry с MD5_VERSION, common и sys; ненулевой результат — успех.
	if ( !dllEntry( MD5_VERSION, common, sys ) ) {
	// [EN] DLL initialization failed: same cleanup and fatal error path. / [RU] Инициализация DLL не удалась: та же очистка и фатальная ошибка.
		// init failed
		Maya_ConvertModel = NULL;
		Maya_Shutdown = NULL;
		sys->DLL_Unload( importDLL );
		importDLL = 0;
		gameLocal.Error( "Export DLL init failed." );
		return;
	}
}

/*
=====================
idModelExport::ConvertMayaToMD5

Checks if a Maya model should be converted to an MD5, and converts if if the time/date or
version number has changed.
=====================
*/
/*
====================
idModelExport::ConvertMayaToMD5
[EN] Core conversion routine: verifies the source Maya file exists, checks if
     the destination MD5 is already up to date (timestamp, MD5_VERSION and
     command line), lazily checks Maya/loads the DLL on first use, converts
     src/dest to OS paths, creates the destination directory, then runs
     Maya_ConvertModel with refresh-on-print enabled. Returns true if the asset
     is up to date or converted successfully, false on error (Maya_Error holds
     details).
[RU] Основная функция конвертации: проверяет наличие исходника Maya, проверяет
     актуальность MD5-результата (время, MD5_VERSION и командная строка), лениво
     проверяет Maya/загружает DLL при первом использовании, переводит src/dest в
     OS-пути, создаёт папку результата и запускает Maya_ConvertModel с включённым
     refresh-on-print. Возвращает true, если файл актуален или успешно
     конвертирован, false при ошибке (детали в Maya_Error).
====================
*/
bool idModelExport::ConvertMayaToMD5( void ) {
	// [EN] File timestamp of the Maya source (used to detect newer source). / [RU] Время изменения исходника Maya (для определения более нового исходника).
	ID_TIME_T
		sourceTime;
	// [EN] File timestamp of the destination MD5 file. / [RU] Время изменения целевого MD5-файла.
	ID_TIME_T		destTime;
	// [EN] Version number read from the destination MD5 header. / [RU] Номер версии из заголовка целевого MD5.
	int			version;
	// [EN] Command line token stored in the destination MD5 for rebuild detection. / [RU] Токен командной строки из целевого MD5 для определения необходимости пересборки.
	idToken		cmdLine;
	// [EN] Full OS path of the output folder containing dest. / [RU] Полный OS-путь папки результата.
	idStr		path;

	// [EN] Original comment kept below: check whether the DLL is loaded after initialization. / [RU] Оригинальный комментарий ниже: проверка загрузки DLL после инициализации.
	// check if our DLL got loaded
	// [EN] If a previous first attempt failed to load the DLL, fail fast with an error (no retry in original code). / [RU] Если прошлая первая попытка не загрузила DLL — быстрый отказ (в оригинале без повтора).
	if ( initialized && !Maya_ConvertModel ) {
		Maya_Error = "MayaImport dll not loaded.";
		return false;
	}

	// [EN] Original comment kept below: forceExport cvar/flag forces re-export every time. / [RU] Оригинальный комментарий ниже: флаг forceExport заставляет пересобирать всегда.
	// if idAnimManager::forceExport is set then we always reexport Maya models
	// [EN] Copy the global force-export flag (set by reexportmodels) into this exporter. / [RU] Переносит глобальный флаг принудительного экспорта (из reexportmodels) в экспортёр.
	if ( idAnimManager::forceExport ) {
		force = true;
	}

	// [EN] Original comment kept below: read the source file timestamp. / [RU] Оригинальный комментарий ниже: чтение времени исходного файла.
	// get the source file's time
	// [EN] If the Maya source does not exist, treat export as nothing-to-do and return true. / [RU] Если исходник Maya отсутствует — делать нечего, возвращает true.
	if ( fileSystem->ReadFile( src, NULL, &sourceTime ) < 0 ) {
		// source file doesn't exist
		return true;
	}

	// [EN] Original comment kept below: read the destination file timestamp. / [RU] Оригинальный комментарий ниже: чтение времени целевого файла.
	// get the destination file's time
	// [EN] If not forced and destination exists, parse its header to decide whether it is up to date. / [RU] Если не форсировано и результат существует, разбирает его заголовок для проверки актуальности.
	if ( !force && ( fileSystem->ReadFile( dest, NULL, &destTime ) >= 0 ) ) {
	// [EN] Parser for the destination MD5 header: allows path names, disables string escapes. / [RU] Парсер заголовка MD5: разрешает пути, отключает экранирование строк.
		idParser parser( LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGESCAPECHARS );

	// [EN] Load the destination file for header inspection. / [RU] Загружает целевой файл для чтения заголовка.
		parser.LoadFile( dest );

	// [EN] Original comment kept below: read the file format version token. / [RU] Оригинальный комментарий ниже: чтение токена версии формата.
		// read the file version
	// [EN] Expect an MD5 version header; parse its integer version number. / [RU] Ожидает заголовок версии MD5; читает целочисленную версию.
		if ( parser.CheckTokenString( MD5_VERSION_STRING ) ) {
			version = parser.ParseInt();

	// [EN] Original comment kept below: check the stored command line. / [RU] Оригинальный комментарий ниже: проверка сохранённой командной строки.
			// check the command line
	// [EN] Expect the "commandline" marker and read the saved command line token. / [RU] Ожидает маркер "commandline" и читает сохранённый токен командной строки.
			if ( parser.CheckTokenString( "commandline" ) ) {
				parser.ReadToken( &cmdLine );

	// [EN] Original comment kept below: check the file time, scale, and version. / [RU] Оригинальный комментарий ниже: проверка времени файла, масштаба и версии.
				// check the file time, scale, and version
	// [EN] Up to date if destination is not older than source, format version matches and command line is identical. / [RU] Актуален, если результат не старше исходника, версия совпадает и командная строка та же.
				if ( ( destTime >= sourceTime ) && ( version == MD5_VERSION ) && ( cmdLine == commandLine ) ) {
	// [EN] Original comment kept below: don't convert it. / [RU] Оригинальный комментарий ниже: не конвертировать.
					// don't convert it
	// [EN] Report success without running the DLL (existing MD5 is current). / [RU] Успех без запуска DLL (существующий MD5 актуален).
					return true;
				}
			}
		}
	}

	// [EN] Original comment kept below: on first run check Maya installation and load the DLL. / [RU] Оригинальный комментарий ниже: при первом запуске проверить Maya и загрузить DLL.
	// if this is the first time we've been run, check if Maya is installed and load our DLL
	// [EN] One-time lazy initialization of Maya availability and the import DLL. / [RU] Однократная ленивая инициализация проверки Maya и DLL импорта.
	if ( !initialized ) {
	// [EN] Mark initialized before attempting, so failed attempts are not retried (original behavior). / [RU] Помечает initialized до попытки, чтобы неудачные попытки не повторялись (поведение оригинала).
		initialized = true;

	// [EN] No Maya registry key: store error and fail. / [RU] Нет ключа Maya в реестре: сохраняет ошибку и возвращает false.
		if ( !CheckMayaInstall() ) {
			Maya_Error = "Maya not installed in registry.";
			return false;
		}

	// [EN] Try to find/load the import DLL and resolve its entry points. / [RU] Пытается найти/загрузить DLL импорта и получить её функции.
		LoadMayaDll();

	// [EN] Original comment kept below: check if our DLL got loaded. / [RU] Оригинальный комментарий ниже: проверка загрузки DLL.
		// check if our DLL got loaded
	// [EN] DLL unavailable: set error message and fail export. / [RU] DLL недоступна: задаёт сообщение об ошибке и возвращает false.
		if ( !Maya_ConvertModel ) {
			Maya_Error = "Could not load MayaImport dll.";
			return false;
		}
	}

	// [EN] Original comment kept below: make src/dest full OS paths. / [RU] Оригинальный комментарий ниже: превратить src/dest в полные OS-пути.
	// we need to make sure we have a full path, so convert the filename to an OS path
	// [EN] Convert the source path to an OS path (modifies the src member in place). / [RU] Переводит путь исходника в OS-путь (изменяет поле src на месте).
	src = fileSystem->RelativePathToOSPath( src );
	// [EN] Convert the destination path to an OS path. / [RU] Переводит путь результата в OS-путь.
	dest = fileSystem->RelativePathToOSPath( dest );

	// [EN] Extract the directory part of dest so it can be created. / [RU] Выделяет папку из dest, чтобы её можно было создать.
	dest.ExtractFilePath( path );
	// [EN] If the destination has a directory, ensure it exists on disk. / [RU] Если у результата есть папка — создаёт её на диске.
	if ( path.Length() ) {
		fileSystem->CreateOSPath( path );
	}

	// [EN] Original comment kept below: get the OS game path for the DLL. / [RU] Оригинальный комментарий ниже: получить OS-путь игры для DLL.
	// get the os path in case it needs to create one
	// [EN] Root OS path passed to the DLL as its base working location. / [RU] Корневой OS-путь, передаваемый DLL как базовое расположение.
	path = fileSystem->RelativePathToOSPath( "" );

	// [EN] Enable window refresh while the DLL prints progress so the editor/game UI does not freeze visually. / [RU] Включает обновление окна во время печати DLL, чтобы интерфейс не «зависал» визуально.
	common->SetRefreshOnPrint( true );
	// [EN] Run the actual Maya -> MD5 conversion with the constructed command line; returns status text. / [RU] Запускает саму конвертацию Maya -> MD5 с собранной командной строкой; возвращает текст статуса.
	Maya_Error = Maya_ConvertModel( path, commandLine );
	// [EN] Restore normal print refresh behavior after conversion. / [RU] Возвращает обычное поведение обновления при печати.
	common->SetRefreshOnPrint( false );
	// [EN] DLL reports success with the exact string "Ok"; anything else is an error. / [RU] DLL сообщает об успехе строкой "Ok"; всё остальное — ошибка.
	if ( Maya_Error != "Ok" ) {
		return false;
	}

	// [EN] Original comment kept below: conversion succeeded. / [RU] Оригинальный комментарий ниже: конвертация успешна.
	// conversion succeded
	// [EN] Return true after a successful conversion. / [RU] Возвращает true после успешной конвертации.
	return true;
}

/*
====================
idModelExport::Reset
====================
*/
/*
====================
idModelExport::Reset
[EN] Clears per-export state (force=false, empty command line, src and dest)
     so the same exporter object can be reused for the next .def entry or
     export operation.
[RU] Очищает состояние одного экспорта (force=false, пустые командная строка,
     src и dest), чтобы объект экспортёра можно было переиспользовать для
     следующей записи .def или операции экспорта.
====================
*/
void idModelExport::Reset( void ) {
	// [EN] Reset force flag, command line and source/destination paths. / [RU] Сбрасывает флаг force, командную строку и пути src/dest.
	force		= false;
	commandLine = "";
	src			= "";
	dest		= "";
}

/*
====================
idModelExport::ExportModel
====================
*/
/*
====================
idModelExport::ExportModel
[EN] Exports one Maya mesh/model file to MD5: determines fs_game (or
     BASE_GAMEDIR), sets up "mesh <src> -dest <dest>.md5mesh -game <game>" and
     runs ConvertMayaToMD5. Prints a failure message on error. Used by testmodel
     export commands to regenerate a model; affects which mesh assets exist.
[RU] Экспортирует один файл модели Maya в MD5: определяет fs_game (или
     BASE_GAMEDIR), собирает "mesh <src> -dest <dest>.md5mesh -game <game>" и
     запускает ConvertMayaToMD5. При ошибке печатает сообщение. Используется
     тестовыми командами экспорта модели; влияет на наличие mesh-ассетов.
====================
*/
bool idModelExport::ExportModel( const char *model ) {
	// [EN] Mod folder name from fs_game cvar (used by the DLL to resolve paths). / [RU] Имя мода из cvar fs_game (DLL использует его для путей).
	const char *game = cvarSystem->GetCVarString( "fs_game" );
	// [EN] If fs_game is empty, fall back to the base game directory. / [RU] Если fs_game пуст — используется базовая папка игры.
	if ( strlen(game) == 0 ) {
		game = BASE_GAMEDIR;
	}

	// [EN] Clear previous exporter state, then set source path and destination .md5mesh path. / [RU] Очищает прошлое состояние, задаёт исходник и результат с расширением .md5mesh.
	Reset();
	src  = model;
	dest = model;
	dest.SetFileExtension( MD5_MESH_EXT );

	// [EN] Build the full MayaImport command line for mesh conversion. / [RU] Собирает полную командную строку MayaImport для конвертации меша.
	sprintf( commandLine, "mesh %s -dest %s -game %s", src.c_str(), dest.c_str(), game );
	// [EN] Run conversion; on failure print the error and return false. / [RU] Запускает конвертацию; при ошибке печатает её и возвращает false.
	if ( !ConvertMayaToMD5() ) {
		gameLocal.Printf( "Failed to export '%s' : %s", src.c_str(), Maya_Error.c_str() );
		return false;
	}

	// [EN] Mesh export completed successfully. / [RU] Экспорт меша успешно завершён.
	return true;
}

/*
====================
idModelExport::ExportAnim
====================
*/
/*
====================
idModelExport::ExportAnim
[EN] Exports one Maya animation file to MD5: determines fs_game (or
     BASE_GAMEDIR), sets up "anim <src> -dest <dest>.md5anim -game <game>" and
     runs ConvertMayaToMD5. Prints failure details on error. Used by testmodel
     export commands; controls which animation assets exist for characters.
[RU] Экспортирует один файл анимации Maya в MD5: определяет fs_game (или
     BASE_GAMEDIR), собирает "anim <src> -dest <dest>.md5anim -game <game>" и
     запускает ConvertMayaToMD5. При ошибке печатает детали. Используется
     командами экспорта testmodel; определяет набор анимаций персонажей.
====================
*/
bool idModelExport::ExportAnim( const char *anim ) {
	// [EN] Mod folder name from fs_game cvar, falling back to BASE_GAMEDIR when empty. / [RU] Имя мода из cvar fs_game с откатом на BASE_GAMEDIR при пустом значении.
	const char *game = cvarSystem->GetCVarString( "fs_game" );
	if ( strlen(game) == 0 ) {
		game = BASE_GAMEDIR;
	}

	// [EN] Reset exporter fields, set source and destination .md5anim paths. / [RU] Сбрасывает поля, задаёт исходник и результат с расширением .md5anim.
	Reset();
	src  = anim;
	dest = anim;
	dest.SetFileExtension( MD5_ANIM_EXT );

	// [EN] Build the MayaImport command line for animation conversion. / [RU] Собирает командную строку MayaImport для конвертации анимации.
	sprintf( commandLine, "anim %s -dest %s -game %s", src.c_str(), dest.c_str(), game );
	// [EN] Run conversion; on failure print and return false. / [RU] Запускает конвертацию; при ошибке печатает и возвращает false.
	if ( !ConvertMayaToMD5() ) {
		gameLocal.Printf( "Failed to export '%s' : %s", src.c_str(), Maya_Error.c_str() );
		return false;
	}

	// [EN] Animation export completed successfully. / [RU] Экспорт анимации успешно завершён.
	return true;
}

/*
====================
idModelExport::ParseOptions
====================
*/
/*
====================
idModelExport::ParseOptions
[EN] Parses one export entry's arguments from a memory lexer: the first token
     is the source/destination filename; options beginning with '-' are handled:
     -sourcedir/-destdir/-dest consume a path argument, all other -options are
     forwarded to the MayaImport command line; plain tokens are also appended.
     Finally sourcedir/destdir are prepended to src/dest (keeping only the file
     name from the original path). Returns false on missing tokens.
[RU] Разбирает аргументы одной записи экспорта из lexer в памяти: первый токен —
     имя исходника/результата; опции с '-' обрабатываются: -sourcedir/-destdir/
     -dest берут аргумент-путь, прочие -опции передаются в командную строку
     MayaImport; обычные токены тоже добавляются. Затем sourcedir/destdir
     подставляются перед src/dest (от исходного пути остаётся имя файла).
     Возвращает false при нехватке токенов.
====================
*/
bool idModelExport::ParseOptions( idLexer &lex ) {
	// [EN] Current token read from the lexer (filename, option name or argument). / [RU] Текущий токен из lexer (имя файла, опция или аргумент).
	idToken	token;
	// [EN] Optional output directory prefix for dest from -destdir. / [RU] Необязательный выходной каталог для dest из -destdir.
	idStr	destdir;
	// [EN] Optional source directory prefix for src from -sourcedir. / [RU] Необязательный исходный каталог для src из -sourcedir.
	idStr	sourcedir;

	// [EN] The entry must start with a filename token; otherwise report an error. / [RU] Запись должна начинаться с имени файла; иначе ошибка.
	if ( !lex.ReadToken( &token ) ) {
		lex.Error( "Expected filename" );
		return false;
	}

	// [EN] First token becomes both the source and default destination path. / [RU] Первый токен становится исходником и путём результата по умолчанию.
	src = token;
	dest = token;

	// [EN] Read remaining tokens/options until the end of the entry memory string. / [RU] Читает оставшиеся токены/опции до конца строки памяти.
	while( lex.ReadToken( &token ) ) {
	// [EN] A '-' token introduces a named option; read its name next. / [RU] Токен '-' вводит именованную опцию; следующим читается её имя.
		if ( token == "-" ) {
	// [EN] Missing option name after '-' is a syntax error. / [RU] Отсутствие имени опции после '-' — синтаксическая ошибка.
			if ( !lex.ReadToken( &token ) ) {
				lex.Error( "Expecting option" );
				return false;
			}
	// [EN] -sourcedir <path>: prepend the directory to the source path later. / [RU] -sourcedir <путь>: каталог будет подставлен перед путём исходника.
			if ( token == "sourcedir" ) {
				if ( !lex.ReadToken( &token ) ) {
					lex.Error( "Missing pathname after -sourcedir" );
					return false;
				}
				sourcedir = token;
	// [EN] -destdir <path>: prepend the directory to the destination path later. / [RU] -destdir <путь>: каталог будет подставлен перед путём результата.
			} else if ( token == "destdir" ) {
				if ( !lex.ReadToken( &token ) ) {
					lex.Error( "Missing pathname after -destdir" );
					return false;
				}
				destdir = token;
	// [EN] -dest <file>: explicitly override the destination filename. / [RU] -dest <файл>: явно переопределяет имя файла результата.
			} else if ( token == "dest" ) {
				if ( !lex.ReadToken( &token ) ) {
					lex.Error( "Missing filename after -dest" );
					return false;
				}
				dest = token;
	// [EN] Any other -option is passed through to the MayaImport DLL command line. / [RU] Любая другая -опция передаётся в командную строку DLL MayaImport.
			} else {
				commandLine += va( " -%s", token.c_str() );
			}
	// [EN] Non-option tokens are forwarded as positional arguments to MayaImport. / [RU] Токены без '-' передаются позиционными аргументами в MayaImport.
		} else {
			commandLine += va( " %s", token.c_str() );
		}
	}

	// [EN] If sourcedir was given, keep only the filename of src, normalize slashes and prepend the dir. / [RU] Если задан sourcedir — оставляет от src имя файла, нормализует слеши и подставляет каталог.
	if ( sourcedir.Length() ) {
		src.StripPath();
		sourcedir.BackSlashesToSlashes();
		sprintf( src, "%s/%s", sourcedir.c_str(), src.c_str() );
	}

	// [EN] If destdir was given, keep only the filename of dest, normalize slashes and prepend the dir. / [RU] Если задан destdir — оставляет от dest имя файла, нормализует слеши и подставляет каталог.
	if ( destdir.Length() ) {
		dest.StripPath();
		destdir.BackSlashesToSlashes();
		sprintf( dest, "%s/%s", destdir.c_str(), dest.c_str() );
	}

	// [EN] Options parsed successfully. / [RU] Опции успешно разобраны.
	return true;
}

/*
====================
idModelExport::ParseExportSection
====================
*/
/*
====================
idModelExport::ParseExportSection
[EN] Parses one 'export' section of a .def file: honors g_exportMask (when set,
     only a matching named sub-section is processed, others are skipped), reads
     'options'/'addoptions' into defaultCommands, and handles 'mesh', 'anim' and
     'camera' entries by combining default+entry options, parsing options,
     choosing the MD5 extension, composing the command line and running
     ConvertMayaToMD5. Counts successes, warns on failures, reports unknown
     tokens/EOF. Returns the number of converted assets.
[RU] Разбирает одну секцию 'export' файла .def: учитывает g_exportMask (если задан,
     обрабатывается только совпавшая именованная подсекция, остальные
     пропускаются), читает 'options'/'addoptions' в defaultCommands и обрабатывает
     записи 'mesh', 'anim', 'camera': объединяет общие и локальные опции, разбирает
     их, выбирает расширение MD5, собирает командную строку и вызывает
     ConvertMayaToMD5. Считает успехи, предупреждает об ошибках, сообщает о
     неизвестных токенах/конце файла. Возвращает число сконвертированных ассетов.
====================
*/
int idModelExport::ParseExportSection( idParser &parser ) {
	// [EN] Command token of the current line inside the export section (options/addoptions/mesh/anim/camera). / [RU] Токен команды текущей строки секции экспорта (options/addoptions/mesh/anim/camera).
	idToken	command;
	// [EN] Temporary token for section name, filenames and option names. / [RU] Временный токен для имени секции, файлов и опций.
	idToken	token;
	// [EN] Default command-line options accumulated from 'options'/'addoptions'. / [RU] Общие опции командной строки из 'options'/'addoptions'.
	idStr	defaultCommands;
	// [EN] Memory lexer used to parse each mesh/anim/camera entry's combined option string. / [RU] Lexer в памяти для разбора объединённой строки опций каждой записи.
	idLexer lex;
	// [EN] Scratch string holding the entry filename plus options. / [RU] Рабочая строка: имя файла записи плюс опции.
	idStr	temp;
	// [EN] Rest-of-line parameters of the current mesh/anim/camera entry. / [RU] Параметры до конца строки текущей записи mesh/anim/camera.
	idStr	parms;
	// [EN] Number of successfully converted assets in this export section. / [RU] Число успешно сконвертированных ассетов в секции экспорта.
	int		count;

	// [EN] Original comment kept below: only export sections matching the export mask. / [RU] Оригинальный комментарий ниже: экспортируются только секции, совпавшие с маской.
	// only export sections that match our export mask
	// [EN] When a mask is set: skip anonymous or mismatched named sub-sections, process the matching one. / [RU] Если задана маска: пропускает анонимные/несовпавшие именованные подсекции, обрабатывает совпавшую.
	if ( g_exportMask.GetString()[ 0 ] ) {
	// [EN] Immediately followed by '{' means unnamed export section: skip its braced body and ignore. / [RU] Сразу '{' означает безымянную секцию экспорта: пропустить тело в скобках и игнорировать.
		if ( parser.CheckTokenString( "{" ) ) {
			parser.SkipBracedSection( false );
			return 0;
		}

	// [EN] Read the section name and compare case-insensitively with the mask. / [RU] Читает имя секции и сравнивает без учёта регистра с маской.
        parser.ReadToken( &token );
	// [EN] Non-matching section name: skip its braced body and return no conversions. / [RU] Имя не совпало: пропустить тело в скобках и вернуть 0.
		if ( token.Icmp( g_exportMask.GetString() ) ) {
			parser.SkipBracedSection();
			return 0;
		}
	// [EN] Matching section: expect the opening brace of its body. / [RU] Совпавшая секция: ожидается открывающая фигурная скобка тела.
		parser.ExpectTokenString( "{" );
	// [EN] No mask: if the next token isn't '{', consume the section name token before its body. / [RU] Без маски: если следующий токен не '{', поглотить имя секции перед телом.
	} else if ( !parser.CheckTokenString( "{" ) ) {
		// skip the export mask
	// [EN] Read (and ignore) the optional section name token. / [RU] Читает (и игнорирует) необязательный токен имени секции.
		parser.ReadToken( &token );
	// [EN] Expect the opening brace of the export section body. / [RU] Ожидает открывающую скобку тела секции экспорта.
		parser.ExpectTokenString( "{" );
	}

	count = 0;

	// [EN] Configure lexer flags for entry option strings (paths, multi-char literals, backslash concat). / [RU] Настраивает флаги lexer для строк опций (пути, многосимвольные литералы, concat через backslash).
	lex.SetFlags( LEXFL_NOSTRINGCONCAT | LEXFL_ALLOWPATHNAMES | LEXFL_ALLOWMULTICHARLITERALS | LEXFL_ALLOWBACKSLASHSTRINGCONCAT );

	// [EN] Loop over commands inside the export section until the closing '}'. / [RU] Цикл по командам внутри секции экспорта до закрывающей '}'.
	while( 1 ) {

	// [EN] Reading the command token; EOF before '}' is reported as an error (original message typo kept). / [RU] Чтение токена команды; EOF до '}' — ошибка (опечатка в оригинальном сообщении сохранена).
		if ( !parser.ReadToken( &command ) ) {
			parser.Error( "Unexpoected end-of-file" );
			break;
		}

	// [EN] Closing brace ends the export section. / [RU] Закрывающая скобка завершает секцию экспорта.
		if ( command == "}" ) {
			break;
		}

	// [EN] 'options' replaces defaultCommands with the rest of the line. / [RU] 'options' заменяет defaultCommands остатком строки.
		if ( command == "options" ) {
			parser.ParseRestOfLine( defaultCommands );
	// [EN] 'addoptions' appends the rest of the line to defaultCommands with a separating space. / [RU] 'addoptions' добавляет остаток строки к defaultCommands через пробел.
		} else if ( command == "addoptions" ) {
			parser.ParseRestOfLine( temp );
			defaultCommands += " ";
			defaultCommands += temp;
	// [EN] mesh/anim/camera entry: read filename, remaining parameters and run conversion. / [RU] Запись mesh/anim/camera: чтение имени файла, остальных параметров и запуск конвертации.
		} else if ( ( command == "mesh" ) || ( command == "anim" ) || ( command == "camera" ) ) {
	// [EN] Entry must contain a filename; missing token triggers a parser error. / [RU] Запись должна содержать имя файла; иначе ошибка парсера.
			if ( !parser.ReadToken( &token ) ) {
				parser.Error( "Expected filename" );
			}

	// [EN] Start the combined option string with the filename, then read rest-of-line parms. / [RU] Строка опций начинается с имени файла, затем читаются параметры до конца строки.
			temp = token;
			parser.ParseRestOfLine( parms );

	// [EN] Append global defaultCommands to the entry's option string if any. / [RU] Добавляет общие defaultCommands к строке опций записи, если они есть.
			if ( defaultCommands.Length() ) {
				sprintf( temp, "%s %s", temp.c_str(), defaultCommands.c_str() );
			}

	// [EN] Append the entry's own parms to the option string if any. / [RU] Добавляет собственные параметры записи, если они есть.
			if ( parms.Length() ) {
				sprintf( temp, "%s %s", temp.c_str(), parms.c_str() );
			}

	// [EN] Load the combined string into the memory lexer for ParseOptions. / [RU] Загружает объединённую строку в lexer в памяти для ParseOptions.
			lex.LoadMemory( temp, temp.Length(), parser.GetFileName() );

	// [EN] Reset exporter state before parsing this entry's options. / [RU] Сбрасывает состояние экспортёра перед разбором опций записи.
			Reset();
	// [EN] Parse options; on success build the command, choose extension and convert. / [RU] Разбирает опции; при успехе собирает команду, выбирает расширение и конвертирует.
			if ( ParseOptions( lex ) ) {
	// [EN] Read fs_game (or fallback to BASE_GAMEDIR) for the -game argument. / [RU] Читает fs_game (или BASE_GAMEDIR) для аргумента -game.
				const char *game = cvarSystem->GetCVarString( "fs_game" );
				if ( strlen(game) == 0 ) {
					game = BASE_GAMEDIR;
				}

	// [EN] Choose destination extension by entry type: .md5mesh, .md5anim, .md5camera, or command as extension. / [RU] Выбирает расширение результата по типу: .md5mesh, .md5anim, .md5camera или команда как расширение.
				if ( command == "mesh" ) {
					dest.SetFileExtension( MD5_MESH_EXT );
				} else if ( command == "anim" ) {
					dest.SetFileExtension( MD5_ANIM_EXT );
				} else if ( command == "camera" ) {
					dest.SetFileExtension( MD5_CAMERA_EXT );
				} else {
					dest.SetFileExtension( command );
				}
	// [EN] Local copy of parsed options (original code creates 'back' but uses commandLine directly below). / [RU] Локальная копия разобранных опций (в оригинале создаётся 'back', но ниже используется commandLine).
				idStr back = commandLine;
	// [EN] Compose final command line: '<command> <src> -dest <dest> -game <game><parsed options>'. / [RU] Собирает итоговую командную строку: '<command> <src> -dest <dest> -game <game><разобранные опции>'.
				sprintf( commandLine, "%s %s -dest %s -game %s%s", command.c_str(), src.c_str(), dest.c_str(), game, commandLine.c_str() );
	// [EN] Run conversion; increment success counter or emit a parser warning on failure. / [RU] Запускает конвертацию; увеличивает счётчик успехов или печатает предупреждение.
				if ( ConvertMayaToMD5() ) {
					count++;
				} else {
					parser.Warning( "Failed to export '%s' : %s", src.c_str(), Maya_Error.c_str() );
				}
			}
	// [EN] Release the memory lexer source after finishing the entry. / [RU] Освобождает источник памяти lexer после обработки записи.
			lex.FreeSource();
	// [EN] Any token other than options/mesh/anim/camera/'}' is an error; skip its body and stop parsing this section. / [RU] Любой токен кроме options/mesh/anim/camera/'}' — ошибка; пропустить тело и остановить разбор секции.
		} else {
			parser.Error( "Unknown token: %s", command.c_str() );
			parser.SkipBracedSection( false );
			break;
		}
	}

	// [EN] Return the number of successfully converted assets in this section. / [RU] Возвращает число успешно сконвертированных ассетов в секции.
	return count;
}

/*
================
idModelExport::ExportDefFile
================
*/
/*
====================
idModelExport::ExportDefFile
[EN] Opens one .def file and scans it for top-level 'export' sections,
     delegating each to ParseExportSection; other top-level blocks (model, anim,
     entity definitions, etc.) are skipped via SkipBracedSection. Returns total
     number of converted assets (0 if the file cannot be loaded). Used by
     exportmodels [name] console commands to rebuild assets described in defs.
[RU] Открывает один .def-файл и ищет в нём секции верхнего уровня 'export',
     передавая каждую в ParseExportSection; остальные блоки (model, anim,
     описания сущностей и т.д.) пропускаются через SkipBracedSection. Возвращает
     общее число сконвертированных ассетов (0, если файл не загрузился).
     Используется консольными командами exportmodels [name].
====================
*/
int idModelExport::ExportDefFile( const char *filename ) {
	// [EN] Parser for the .def file with path names, multi-char literals and backslash concatenation allowed. / [RU] Парсер .def-файла с разрешёнными путями, многосимвольными литералами и backslash-concat.
	idParser	parser( LEXFL_NOSTRINGCONCAT | LEXFL_ALLOWPATHNAMES | LEXFL_ALLOWMULTICHARLITERALS | LEXFL_ALLOWBACKSLASHSTRINGCONCAT );
	// [EN] Current top-level token of the def file. / [RU] Текущий токен верхнего уровня .def-файла.
	idToken		token;
	// [EN] Total count of converted assets in this file. / [RU] Общее число сконвертированных ассетов в файле.
	int			count;

	// [EN] Start with zero exports. / [RU] Начинает с нуля экспортов.
	count = 0;

	// [EN] Load the def file; on failure print a message and return 0. / [RU] Загружает def-файл; при ошибке печатает сообщение и возвращает 0.
	if ( !parser.LoadFile( filename ) ) {
		gameLocal.Printf( "Could not load '%s'\n", filename );
		return 0;
	}

	// [EN] Iterate top-level tokens of the .def file. / [RU] Обход токенов верхнего уровня .def-файла.
	while( parser.ReadToken( &token ) ) {
	// [EN] 'export' sections are parsed; every other block is skipped. / [RU] Секции 'export' разбираются; остальные блоки пропускаются.
		if ( token == "export" ) {
			count += ParseExportSection( parser );
		} else {
	// [EN] Read the block name token and skip its braced body unchanged. / [RU] Читает имя блока и пропускает его тело в скобках без обработки.
			parser.ReadToken( &token );
			parser.SkipBracedSection();
		}
	}

	// [EN] Return total number of assets converted in this file. / [RU] Возвращает общее число сконвертированных в файле ассетов.
	return count;
}

/*
================
idModelExport::ExportModels
================
*/
/*
====================
idModelExport::ExportModels
[EN] Batch entry point: if Maya is installed, lists all files in pathname with
     the given extension (e.g. 'def', '.def'), runs ExportDefFile on each and
     reports totals. Used by exportmodels/reexportmodels when no specific def
     name is given. Returns total converted asset count.
[RU] Пакетная точка входа: если Maya установлена, перечисляет файлы в pathname с
     заданным расширением (например, 'def', '.def'), запускает ExportDefFile для
     каждого и печатает итоги. Используется exportmodels/reexportmodels без
     конкретного имени def. Возвращает общее число сконвертированных ассетов.
====================
*/
int idModelExport::ExportModels( const char *pathname, const char *extension ) {
	// [EN] Accumulated number of exported assets across all def files. / [RU] Накопленное число экспортированных ассетов по всем def-файлам.
	int	count;

	count = 0;

	// [EN] File list returned by the file system for the given path/extension. / [RU] Список файлов из файловой системы для пути/расширения.
	idFileList *files;
	// [EN] Index of the current file in the file list. / [RU] Индекс текущего файла в списке.
	int			i;

	// [EN] If Maya is not installed, skip scanning/exporting entirely and return 0. / [RU] Если Maya не установлена — не сканировать/экспортировать и вернуть 0.
	if ( !CheckMayaInstall() ) {
		// if Maya isn't installed, don't bother checking if we have anims to export
		return 0;
	}

	// [EN] Print export banner to the console. / [RU] Печатает заголовок экспорта в консоль.
	gameLocal.Printf( "--------- Exporting models --------\n" );
	// [EN] Original condition is inverted: prints the 'Export mask' line only when the mask is EMPTY (quirk kept as-is). / [RU] Оригинальное условие инвертировано: строка 'Export mask' печатается только при ПУСТОЙ маске (особенность сохранена).
	if ( !g_exportMask.GetString()[ 0 ] ) {
		gameLocal.Printf( "  Export mask: '%s'\n", g_exportMask.GetString() );
	}

	// [EN] Reset the counter before processing files. / [RU] Сбрасывает счётчик перед обработкой файлов.
	count = 0;

	// [EN] List all files with the requested extension in pathname. / [RU] Перечисляет все файлы с расширением в pathname.
	files = fileSystem->ListFiles( pathname, extension );
	// [EN] Export every found def file and sum converted asset counts. / [RU] Экспортирует каждый найденный def-файл и суммирует сконвертированные ассеты.
	for( i = 0; i < files->GetNumFiles(); i++ ) {
		count += ExportDefFile( va( "%s/%s", pathname, files->GetFile( i ) ) );
	}
	// [EN] Free the file list allocated by the file system. / [RU] Освобождает список файлов, выделенный файловой системой.
	fileSystem->FreeFileList( files );

	// [EN] Report total exported model/anim/camera count and closing separator. / [RU] Печатает итоговое число экспортированных моделей/анимаций/камер и разделитель.
	gameLocal.Printf( "...%d models exported.\n", count );
	gameLocal.Printf( "-----------------------------------\n" );

	// [EN] Return total converted asset count. / [RU] Возвращает общее число сконвертированных ассетов.
	return count;
}
