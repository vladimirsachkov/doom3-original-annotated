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
===============================================================================

	Preprocessor settings for compiling different versions.

===============================================================================
*/

/*
[EN] Build configuration defines.
[RU] Конфигурационные макросы сборки.

[EN] Preprocessor settings for compiling different versions of the engine.
[RU] Настройки препроцессора для компиляции различных версий движка.

[EN] License header above is preserved unchanged.
[RU] Лицензионный заголовок выше сохранён без изменений.
*/
// memory debugging
// [EN] Disabled option (commented out): redirect global operator new/delete to the memory manager. / [RU] Отключённая опция (закомментирована): перенаправление глобальных operator new/delete в менеджер памяти.
//#define ID_REDIRECT_NEWDELETE
// [EN] Disabled option (commented out): enable the debug memory manager. / [RU] Отключённая опция (закомментирована): включить отладочный менеджер памяти.
//#define ID_DEBUG_MEMORY
// [EN] Disabled option (commented out): detect use of uninitialized memory in debug builds. / [RU] Отключённая опция (закомментирована): обнаружение использования неинициализированной памяти в отладочных сборках.
//#define ID_DEBUG_UNINITIALIZED_MEMORY

// if enabled, the console won't toggle upon ~, unless you start the binary with +set com_allowConsole 1
// Ctrl+Alt+~ will always toggle the console no matter what
// [RU] Если включено, консоль не переключается клавишей ~ без запуска с +set com_allowConsole 1; сочетание Ctrl+Alt+~ всегда переключает консоль.
// [EN] ID_CONSOLE_LOCK default: 0 (off) for debug Windows/Mac builds and for other platforms; 1 (on) for release Windows/Mac builds.
// [RU] Значение ID_CONSOLE_LOCK по умолчанию: 0 (выкл.) для отладочных сборок Windows/Mac и для других платформ; 1 (вкл.) для release-сборок Windows/Mac.
#ifndef ID_CONSOLE_LOCK
	// [EN] Windows and Mac: lock value depends on build configuration. / [RU] Windows и Mac: значение блокировки зависит от конфигурации сборки.
	#if defined(_WIN32) || defined(MACOS_X)
		// [EN] Debug build. / [RU] Отладочная сборка.
		#ifdef _DEBUG
			// [EN] Debug build: 0 (the console key can open the console). / [RU] Отладочная сборка: 0 (клавиша консоли может открыть консоль).
			#define ID_CONSOLE_LOCK 0
		// [EN] Non-debug (release) build. / [RU] Не-отладочная (release) сборка.
		#else
			// [EN] Release build: 1 (console key requires com_allowConsole). / [RU] Release-сборка: 1 (для клавиши консоли требуется com_allowConsole).
			#define ID_CONSOLE_LOCK 1
		#endif
	// [EN] Other platforms. / [RU] Другие платформы.
	#else
		// [EN] Other platforms: 0 (no console lock). / [RU] Другие платформы: 0 (блокировка консоли отключена).
		#define ID_CONSOLE_LOCK 0
	#endif
#endif

// useful for network debugging, turns off 'LAN' checks, all IPs are classified 'internet'
// [RU] Полезно для отладки сети: отключает проверки LAN, все IP-адреса классифицируются как интернет-адреса.
// [EN] ID_NOLANADDRESS: when non-zero, LAN address checks are disabled; default 0.
// [RU] ID_NOLANADDRESS: при ненулевом значении проверки LAN-адресов отключаются; по умолчанию 0.
#ifndef ID_NOLANADDRESS
	// [EN] Default value 0. / [RU] Значение по умолчанию 0.
	#define ID_NOLANADDRESS 0
#endif

// let .dds be loaded from FS without altering pure state. only for developement.
// [RU] Разрешает загрузку .dds из файловой системы без изменения состояния pure; только для разработки.
// [EN] ID_PURE_ALLOWDDS: 1 allows loading .dds files in pure mode; intended for development; default 0.
// [RU] ID_PURE_ALLOWDDS: 1 разрешает загрузку .dds в режиме pure; только для разработки; по умолчанию 0.
#ifndef ID_PURE_ALLOWDDS
	// [EN] Default value 0. / [RU] Значение по умолчанию 0.
	#define ID_PURE_ALLOWDDS 0
#endif

// build an exe with no CVAR_CHEAT controls
// [RU] Сборка исполняемого файла без элементов управления CVAR_CHEAT.
// [EN] ID_ALLOW_CHEATS: 1 allows cheat cvars; 0 compiles out cheat controls; default 0.
// [RU] ID_ALLOW_CHEATS: 1 разрешает читерские cvar; 0 исключает читерские возможности; по умолчанию 0.
#ifndef ID_ALLOW_CHEATS
	// [EN] Default value 0 (cheats not allowed). / [RU] Значение по умолчанию 0 (читы запрещены).
	#define ID_ALLOW_CHEATS 0
#endif

// [EN] ID_ENABLE_CURL: 1 enables cURL support where available; default 1. / [RU] ID_ENABLE_CURL: 1 включает поддержку cURL при наличии; по умолчанию 1.
#ifndef ID_ENABLE_CURL
	// [EN] Default value 1 (enabled). / [RU] Значение по умолчанию 1 (включено).
	#define ID_ENABLE_CURL 1
#endif

// fake a pure client. useful to connect an all-debug client to a server
// [RU] Имитация pure-клиента; полезно для подключения полностью отладочного клиента к серверу.
// [EN] ID_FAKE_PURE: 1 fakes pure-client behavior; default 0.
// [RU] ID_FAKE_PURE: 1 имитирует поведение pure-клиента; по умолчанию 0.
#ifndef ID_FAKE_PURE
	// [EN] Default value 0 (disabled). / [RU] Значение по умолчанию 0 (отключено).
	#define ID_FAKE_PURE 0
#endif

// verify checksums in clientinfo traffic
// NOTE: this makes the network protocol incompatible
// [RU] Проверять контрольные суммы в трафике clientinfo.
// [RU] Примечание: это делает сетевой протокол несовместимым.
// [EN] ID_CLIENTINFO_TAGS: 1 adds checksum tags to clientinfo traffic and breaks protocol compatibility; default 0.
// [RU] ID_CLIENTINFO_TAGS: 1 добавляет теги контрольных сумм в трафик clientinfo и нарушает совместимость протокола; по умолчанию 0.
#ifndef ID_CLIENTINFO_TAGS
	// [EN] Default value 0 (disabled). / [RU] Значение по умолчанию 0 (отключено).
	#define ID_CLIENTINFO_TAGS 0
#endif

// for win32 this is defined in preprocessor settings so that MFC can be
// compiled out.
// [RU] Для win32 этот макрос определяется в настройках препроцессора, чтобы можно было исключить компиляцию MFC.
// [EN] Disabled here: ID_DEDICATED marks a dedicated-server build (client code compiled out).
// [RU] Здесь отключено: ID_DEDICATED обозначает сборку выделенного сервера (клиентский код исключён).
//#define ID_DEDICATED

// if this is defined, the executable positively won't work with any paks other
// than the demo pak, even if productid is present.
// [RU] Если этот макрос определён, исполняемый файл принципиально не будет работать ни с какими pak-файлами, кроме демонстрационного pak, даже при наличии productid.
// [EN] Disabled here: ID_DEMO_BUILD builds a demo-only executable tied to the demo pak.
// [RU] Здесь отключено: ID_DEMO_BUILD создаёт демонстрационный исполняемый файл, привязанный к демо-pak.
//#define ID_DEMO_BUILD

// don't define ID_ALLOW_TOOLS when we don't want tool code in the executable.
// [RU] Не определяйте ID_ALLOW_TOOLS, если код инструментов не нужен в исполняемом файле.
// [EN] ID_ALLOW_TOOLS is enabled only on Windows builds that are neither dedicated nor demo; it compiles in editor/tool code.
// [RU] ID_ALLOW_TOOLS включается только в сборках Windows, не являющихся dedicated или demo; он включает компиляцию кода редакторов/инструментов.
#if defined( _WIN32 ) && !defined( ID_DEDICATED ) && !defined( ID_DEMO_BUILD )
	// [EN] Enables tool/editor code for this build. / [RU] Включает код инструментов/редакторов для этой сборки.
	#define	ID_ALLOW_TOOLS
#endif

/*
[RU] Не делать backtrace в release-сборках.
[RU] Сейчас нет полезного способа восстановить стек, поэтому оставляем выключенным.
*/
// don't do backtraces in release builds.
// atm, we have no useful way to reconstruct the trace, so let's leave it off
// [EN] ID_BT_STUB is defined unconditionally here; therefore the #ifndef block below is never entered.
// [RU] ID_BT_STUB определяется здесь безусловно; поэтому блок #ifndef ниже никогда не выполняется.
#define ID_BT_STUB
// [EN] This condition is always false because ID_BT_STUB is already defined above. / [RU] Это условие всегда ложно, так как ID_BT_STUB уже определён выше.
#ifndef ID_BT_STUB
	// [EN] Linux branch (inactive because of the unconditional define above). / [RU] Ветка Linux (неактивна из-за безусловного определения выше).
	#if defined( __linux__ )
		// [EN] Debug Linux branch (inactive). / [RU] Ветка отладочного Linux (неактивна).
		#if defined( _DEBUG )
			// [EN] Would define ID_BT_STUB for debug Linux (inactive). / [RU] Определил бы ID_BT_STUB для отладочного Linux (неактивно).
			#define ID_BT_STUB
		#endif
	// [EN] Non-Linux branch (inactive). / [RU] Ветка не-Linux (неактивна).
	#else
		// [EN] Would define ID_BT_STUB for non-Linux builds (inactive). / [RU] Определил бы ID_BT_STUB для не-Linux сборок (неактивно).
		#define ID_BT_STUB
	#endif
#endif

// [EN] ID_ENFORCE_KEY: 1 enforces CD-key checks in regular client builds; 0 in dedicated/demo builds.
// [RU] ID_ENFORCE_KEY: 1 включает проверку CD-ключей в обычных клиентских сборках; 0 в dedicated/demo сборках.
#ifndef ID_ENFORCE_KEY
// [EN] Regular build condition: neither dedicated nor demo. / [RU] Условие обычной сборки: не dedicated и не demo.
#	if !defined( ID_DEDICATED ) && !defined( ID_DEMO_BUILD )
// [EN] Enforce CD keys (1). / [RU] Проверять CD-ключи (1).
#		define ID_ENFORCE_KEY 1
// [EN] Dedicated or demo build. / [RU] Сборка dedicated или demo.
#	else
// [EN] Do not enforce CD keys (0). / [RU] Не проверять CD-ключи (0).
#		define ID_ENFORCE_KEY 0
#	endif
#endif

// [EN] ID_OPENAL: 1 enables OpenAL on Windows/Mac non-dedicated builds; 0 on other platforms or dedicated builds.
// [RU] ID_OPENAL: 1 включает OpenAL в не-dedicated сборках для Windows/Mac; 0 на других платформах или в dedicated-сборках.
#ifndef ID_OPENAL
// [EN] Condition: Windows or Mac, and not dedicated. / [RU] Условие: Windows или Mac, и не dedicated.
#	if ( defined(_WIN32) || defined(MACOS_X) ) && !defined( ID_DEDICATED )
// [EN] Enabled (1). / [RU] Включено (1).
#		define ID_OPENAL 1
// [EN] Other platforms or dedicated builds. / [RU] Другие платформы или dedicated-сборки.
#	else
// [EN] Disabled (0). / [RU] Отключено (0).
#		define ID_OPENAL 0
#	endif
#endif

// [EN] ID_ALLOW_D3XP: 1 allows detecting/using d3xp game data; disabled (0) on macOS.
// [RU] ID_ALLOW_D3XP: 1 разрешает обнаружение и использование игровых данных d3xp; отключено (0) на macOS.
#ifndef ID_ALLOW_D3XP
// [EN] macOS branch. / [RU] Ветка macOS.
#	if defined( MACOS_X )
// [EN] Disabled (0) on macOS. / [RU] Отключено (0) на macOS.
#		define ID_ALLOW_D3XP 0
// [EN] All other platforms. / [RU] Все остальные платформы.
#	else
// [EN] Enabled (1). / [RU] Включено (1).
#		define ID_ALLOW_D3XP 1
#	endif
#endif

