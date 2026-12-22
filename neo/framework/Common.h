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

// [EN] Include guard for the common engine services header. / [RU] Защита от повторного включения заголовка общих служб движка.
#ifndef __COMMON_H__
// [EN] Defines the include guard macro. / [RU] Определяет макрос защиты от повторного включения.
#define __COMMON_H__

/*
==============================================================

  Common

==============================================================
*/

/*
[EN] toolFlag_t: bit flags identifying editor/tool modes; active flags are combined in com_editors.
[RU] toolFlag_t: битовые флаги, обозначающие режимы редакторов/инструментов; активные флаги объединяются в com_editors.

[EN] Common engine services and shared globals (license header above preserved unchanged).
[RU] Общие службы движка и общие глобальные переменные (лицензионный заголовок выше сохранён без изменений).
*/
typedef enum {
	// [EN] EDITOR_NONE = 0: no editor/tool active (zero bitmask; the other flags start at BIT(1)). / [RU] EDITOR_NONE = 0: ни один редактор/инструмент не активен (нулевая маска; остальные флаги начинаются с BIT(1)).
	EDITOR_NONE					= 0,
	// [EN] EDITOR_RADIANT = BIT(1): Radiant level editor mode (startup argument 'editor'). / [RU] EDITOR_RADIANT = BIT(1): режим редактора уровней Radiant (стартовый аргумент 'editor').
	EDITOR_RADIANT				= BIT(1),
	// [EN] EDITOR_GUI = BIT(2): GUI editor mode (startup argument 'guieditor'). / [RU] EDITOR_GUI = BIT(2): режим редактора GUI (стартовый аргумент 'guieditor').
	EDITOR_GUI					= BIT(2),
	// [EN] EDITOR_DEBUGGER = BIT(3): game debugger editor mode (startup argument 'debugger'). / [RU] EDITOR_DEBUGGER = BIT(3): режим отладчика игры (стартовый аргумент 'debugger').
	EDITOR_DEBUGGER				= BIT(3),
	// [EN] EDITOR_SCRIPT = BIT(4): script editor tool. / [RU] EDITOR_SCRIPT = BIT(4): инструмент редактора скриптов.
	EDITOR_SCRIPT				= BIT(4),
	// [EN] EDITOR_LIGHT = BIT(5): light editor tool. / [RU] EDITOR_LIGHT = BIT(5): инструмент редактора источников света.
	EDITOR_LIGHT				= BIT(5),
	// [EN] EDITOR_SOUND = BIT(6): sound editor tool. / [RU] EDITOR_SOUND = BIT(6): инструмент редактора звуков.
	EDITOR_SOUND				= BIT(6),
	// [EN] EDITOR_DECL = BIT(7): declaration (decl) browser/editor tool. / [RU] EDITOR_DECL = BIT(7): инструмент браузера/редактора деклараций (decl).
	EDITOR_DECL					= BIT(7),
	// [EN] EDITOR_AF = BIT(8): articulated figure (AF) editor tool. / [RU] EDITOR_AF = BIT(8): инструмент редактора сочленённых фигур (AF).
	EDITOR_AF					= BIT(8),
	// [EN] EDITOR_PARTICLE = BIT(9): particle editor tool. / [RU] EDITOR_PARTICLE = BIT(9): инструмент редактора частиц.
	EDITOR_PARTICLE				= BIT(9),
	// [EN] EDITOR_PDA = BIT(10): PDA editor tool. / [RU] EDITOR_PDA = BIT(10): инструмент редактора PDA.
	EDITOR_PDA					= BIT(10),
	// [EN] EDITOR_AAS = BIT(11): AAS (Area Awareness System) navigation/editor mode. / [RU] EDITOR_AAS = BIT(11): режим навигации/редактора AAS (Area Awareness System).
	EDITOR_AAS					= BIT(11),
	// [EN] EDITOR_MATERIAL = BIT(12): material editor tool (Nerve addition). / [RU] EDITOR_MATERIAL = BIT(12): инструмент редактора материалов (добавление Nerve).
	EDITOR_MATERIAL				= BIT(12)
} toolFlag_t;

// [EN] STRTABLE_ID "#str_": prefix used for localized string table identifiers. / [RU] STRTABLE_ID "#str_": префикс идентификаторов таблицы локализованных строк.
#define STRTABLE_ID				"#str_"
// [EN] STRTABLE_ID_LENGTH 5: length of the "#str_" identifier prefix. / [RU] STRTABLE_ID_LENGTH 5: длина префикса идентификатора "#str_".
#define STRTABLE_ID_LENGTH		5

// [EN] com_version: engine version cvar (backed by the 'si_version' cvar, ROM/serverinfo). / [RU] com_version: cvar версии движка (связан с cvar 'si_version', ROM/serverinfo).
extern idCVar		com_version;
// [EN] com_skipRenderer: when enabled, skips the renderer completely. / [RU] com_skipRenderer: при включении полностью пропускает рендерер.
extern idCVar		com_skipRenderer;
// [EN] com_asyncInput: when enabled, samples input from the async thread. / [RU] com_asyncInput: при включении снимает ввод в асинхронном потоке.
extern idCVar		com_asyncInput;
// [EN] com_asyncSound: async sound mixing mode (0 = mix inline, 1 = memory-mapped async mix, 2 = callback mixing, 3 = write async mix; platform defaults differ). / [RU] com_asyncSound: режим асинхронного микширования звука (0 = микширование inline, 1 = асинхронное микширование через отображение памяти, 2 = микширование по колбэку, 3 = асинхронная запись микса; значения по умолчанию зависят от платформы).
extern idCVar		com_asyncSound;
// [EN] com_machineSpec: hardware quality classification: -1 = not detected, 0 = low, 1 = medium, 2 = high, 3 = ultra. / [RU] com_machineSpec: классификация качества железа: -1 = не определено, 0 = низкое, 1 = среднее, 2 = высокое, 3 = ультра.
extern idCVar		com_machineSpec;
// [EN] com_purgeAll: purges everything between level loads. / [RU] com_purgeAll: выгружает всё между загрузками уровней.
extern idCVar		com_purgeAll;
// [EN] com_developer: developer mode flag. / [RU] com_developer: флаг режима разработчика.
extern idCVar		com_developer;
// [EN] com_allowConsole: allows toggling the console with the tilde key. / [RU] com_allowConsole: разрешает открывать консоль клавишей тильды.
extern idCVar		com_allowConsole;
// [EN] com_speeds: show engine timings. / [RU] com_speeds: показ таймингов движка.
extern idCVar		com_speeds;
// [EN] com_showFPS: show frames rendered per second. / [RU] com_showFPS: показ количества отрисованных кадров в секунду.
extern idCVar		com_showFPS;
// [EN] com_showMemoryUsage: show total and per-frame memory usage. / [RU] com_showMemoryUsage: показ общего и покадрового использования памяти.
extern idCVar		com_showMemoryUsage;
// [EN] com_showAsyncStats: show async network stats. / [RU] com_showAsyncStats: показ статистики асинхронной сети.
extern idCVar		com_showAsyncStats;
// [EN] com_showSoundDecoders: show sound decoders. / [RU] com_showSoundDecoders: показ звуковых декодеров.
extern idCVar		com_showSoundDecoders;
// [EN] com_makingBuild: set to 1 when making a build. / [RU] com_makingBuild: устанавливается в 1 при сборке билда.
extern idCVar		com_makingBuild;
// [EN] com_updateLoadSize: updates the load size after loading a map. / [RU] com_updateLoadSize: обновляет размер загрузки после загрузки карты.
extern idCVar		com_updateLoadSize;
// [EN] com_videoRam: holds the last detected amount of video RAM. / [RU] com_videoRam: хранит последний определённый объём видеопамяти.
extern idCVar		com_videoRam;

// [EN] Per-frame timing values used by com_speeds (milliseconds).
// [RU] Значения времени за кадр, используемые com_speeds (миллисекунды).
// [EN] time_gameFrame: game logic time. / [RU] time_gameFrame: время игровой логики.
extern int			time_gameFrame;			// game logic time
// [EN] time_gameDraw: game draw/present time. / [RU] time_gameDraw: время отрисовки/презентации игры.
extern int			time_gameDraw;			// game present time
// [EN] time_frontend: renderer frontend time. / [RU] time_frontend: время фронтенда рендерера.
extern int			time_frontend;			// renderer frontend time
// [EN] time_backend: renderer backend time. / [RU] time_backend: время бэкенда рендерера.
extern int			time_backend;			// renderer backend time

// [EN] com_frameTime: time for the current frame in milliseconds. / [RU] com_frameTime: время текущего кадра в миллисекундах.
extern int			com_frameTime;			// time for the current frame in milliseconds
// [EN] com_ticNumber: 60 Hz tic counter incremented by the async function (volatile). / [RU] com_ticNumber: счётчик тиков 60 Гц, увеличиваемый асинхронной функцией (volatile).
extern volatile int	com_ticNumber;			// 60 hz tics, incremented by async function
// [EN] com_editors: bitmask (toolFlag_t) of currently active/opened editors. / [RU] com_editors: битовая маска (toolFlag_t) текущих активных/открытых редакторов.
extern int			com_editors;			// current active editor(s)
// [EN] com_editorActive: true if an editor currently has focus. / [RU] com_editorActive: true, если редактор сейчас имеет фокус.
extern bool			com_editorActive;		// true if an editor has focus

// [EN] Windows-specific declarations for editor output messaging. / [RU] Объявления обмена сообщениями с редактором, специфичные для Windows.
#ifdef _WIN32
// [EN] DMAP_MSGID: window message name used to forward console output to the external editor window. / [RU] DMAP_MSGID: имя оконного сообщения для пересылки вывода консоли во внешнее окно редактора.
const char			DMAP_MSGID[] = "DMAPOutput";
// [EN] DMAP_DONE: companion window message name for dmap completion (declared here; no references were found in the framework sources of this baseline). / [RU] DMAP_DONE: сопутствующее имя оконного сообщения о завершении dmap (объявлено здесь; в исходниках framework данной базы ссылок не найдено).
const char			DMAP_DONE[] = "DMAPDone";
// [EN] com_hwndMsg: window handle of the located external editor window, or NULL. / [RU] com_hwndMsg: дескриптор найденного внешнего окна редактора или NULL.
extern HWND			com_hwndMsg;
// [EN] com_outputMsg: when true, console output is forwarded to the editor window via DMAP_MSGID. / [RU] com_outputMsg: если true, вывод консоли пересылается в окно редактора через DMAP_MSGID.
extern bool			com_outputMsg;
#endif

/*
[EN] MemInfo_t: memory usage report structure filled by render/sound subsystems and printed by the memory info command.
[RU] MemInfo_t: структура отчёта об использовании памяти, заполняемая подсистемами рендера/звука и выводимая командой информации о памяти.
*/
struct MemInfo_t {
	// [EN] filebase: base name of the map/file being reported (current map name). / [RU] filebase: базовое имя карты/файла отчёта (текущее имя карты).
	idStr			filebase;

	// [EN] total: total memory figure field for reports. / [RU] total: поле общего объёма памяти для отчётов.
	int				total;
	// [EN] assetTotals: sum of image, model and sound asset memory totals. / [RU] assetTotals: суммарный объём памяти ассетов изображений, моделей и звуков.
	int				assetTotals;

	// [RU] Итоги менеджера памяти.
	// memory manager totals
	// [EN] memoryManagerTotal: total memory accounted by the memory manager. / [RU] memoryManagerTotal: общий объём памяти, учитываемый менеджером памяти.
	int				memoryManagerTotal;

	// [RU] Итоги подсистем.
	// subsystem totals
	// [EN] gameSubsystemTotal: total memory used by the game subsystem. / [RU] gameSubsystemTotal: общий объём памяти, используемый игровой подсистемой.
	int				gameSubsystemTotal;
	// [EN] renderSubsystemTotal: total memory used by the render subsystem. / [RU] renderSubsystemTotal: общий объём памяти, используемый подсистемой рендера.
	int				renderSubsystemTotal;

	// [RU] Итоги по ассетам.
	// asset totals
	// [EN] imageAssetsTotal: memory used by image assets (textures). / [RU] imageAssetsTotal: память, используемая графическими ассетами (текстурами).
	int				imageAssetsTotal;
	// [EN] modelAssetsTotal: memory used by model assets. / [RU] modelAssetsTotal: память, используемая ассетами моделей.
	int				modelAssetsTotal;
	// [EN] soundAssetsTotal: memory used by sound assets. / [RU] soundAssetsTotal: память, используемая звуковыми ассетами.
	int				soundAssetsTotal;
};

/*
[EN] idCommon: central engine interface providing initialization, main loop hooks, console/log output, tool activation and access to shared services.
[RU] idCommon: центральный интерфейс движка, обеспечивающий инициализацию, хуки главного цикла, вывод в консоль/лог, активацию инструментов и доступ к общим службам.
*/
class idCommon {
public:
	/*
	===================
	[EN] idCommon::~idCommon: Virtual destructor (empty inline implementation).
	[RU] idCommon::~idCommon: Виртуальный деструктор (пустая встроенная реализация).
	===================
	*/
	virtual						~idCommon( void ) {}

								// Initialize everything.
								// if the OS allows, pass argc/argv directly (without executable name)
								// otherwise pass the command line in a single string (without executable name)
	/*
	===================
	[EN] idCommon::Init: Initializes everything in the engine. If the OS allows, argc/argv are passed directly without the executable name; otherwise the whole command line is passed in a single string without the executable name.
	[RU] idCommon::Init: Инициализирует всё в движке. Если ОС позволяет, argc/argv передаются напрямую без имени исполняемого файла; иначе вся командная строка передаётся одной строкой без имени исполняемого файла.
	@param argc [EN] Number of command-line arguments when argv is passed directly. [RU] Количество аргументов командной строки при прямой передаче argv.
	@param argv [EN] Argument vector without executable name, or NULL when only cmdline is used. [RU] Вектор аргументов без имени исполняемого файла или NULL, если используется только cmdline.
	@param cmdline [EN] Full command line as a single string without executable name, or NULL when argc/argv are used. [RU] Полная командная строка одной строкой без имени исполняемого файла или NULL, если используются argc/argv.
	===================
	*/
	virtual void				Init( int argc, const char **argv, const char *cmdline ) = 0;

								// Shuts down everything.
	/*
	===================
	[EN] idCommon::Shutdown: Shuts down the engine and all subsystems, stopping network, console, key, cvar and command systems and clearing warnings.
	[RU] idCommon::Shutdown: Завершает работу движка и всех подсистем: останавливает сеть, консоль, систему клавиш, систему cvar и команд, очищает предупреждения.
	===================
	*/
	virtual void				Shutdown( void ) = 0;

								// Shuts down everything.
	/*
	===================
	[EN] idCommon::Quit: Quits the application: with tools enabled and Radiant active it launches Radiant; otherwise calls Shutdown() when not already handling an error and then Sys_Quit().
	[RU] idCommon::Quit: Завершает приложение: при включённых инструментах и активном Radiant запускает Radiant; иначе вызывает Shutdown() (если ещё не идёт обработка ошибки), а затем Sys_Quit().
	===================
	*/
	virtual void				Quit( void ) = 0;

								// Returns true if common initialization is complete.
	/*
	===================
	[EN] idCommon::IsInitialized: Returns true once common initialization is complete.
	[RU] idCommon::IsInitialized: Возвращает true после завершения общей инициализации.
	@return [EN] True if initialization is complete. [RU] true, если инициализация завершена.
	===================
	*/
	virtual bool				IsInitialized( void ) const = 0;

								// Called repeatedly as the foreground thread for rendering and game logic.
	/*
	===================
	[EN] idCommon::Frame: Called repeatedly as the foreground thread for rendering and game logic: pumps events, runs the event loop and network, advances the session and updates the screen.
	[RU] idCommon::Frame: Вызывается многократно в основном потоке для рендеринга и игровой логики: обрабатывает события, запускает цикл событий и сеть, продвигает сессию и обновляет экран.
	===================
	*/
	virtual void				Frame( void ) = 0;

								// Called repeatedly by blocking function calls with GUI interactivity.
	/*
	===================
	[EN] idCommon::GUIFrame: Called repeatedly by blocking function calls that need GUI interactivity: generates events, runs the event loop, optionally runs a network frame, then runs the session frame and screen update.
	[RU] idCommon::GUIFrame: Вызывается многократно из блокирующих вызовов, которым нужна интерактивность GUI: генерирует события, запускает цикл событий, при необходимости кадр сети, затем кадр сессии и обновление экрана.
	@param execCmd [EN] When true, the event loop executes buffered console commands. [RU] Если true, цикл событий выполняет буферизованные консольные команды.
	@param network [EN] When true, also runs an async network frame. [RU] Если true, также выполняет кадр асинхронной сети.
	===================
	*/
	virtual void				GUIFrame( bool execCmd, bool network ) = 0;

								// Called 60 times a second from a background thread for sound mixing,
								// and input generation. Not called until idCommon::Init() has completed.
	/*
	===================
	[EN] idCommon::Async: Called 60 times per second from a background thread for sound mixing and input generation; not called until idCommon::Init() has completed. Handles tic timing according to com_preciseTic and com_timescale.
	[RU] idCommon::Async: Вызывается 60 раз в секунду из фонового потока для микширования звука и генерации ввода; не вызывается до завершения idCommon::Init(). Обрабатывает тайминг тиков с учётом com_preciseTic и com_timescale.
	===================
	*/
	virtual void				Async( void ) = 0;

								// Checks for and removes command line "+set var arg" constructs.
								// If match is NULL, all set commands will be executed, otherwise
								// only a set with the exact name.  Only used during startup.
								// set once to clear the cvar from +set for early init code
	/*
	===================
	[EN] idCommon::StartupVariable: Checks for and applies command-line '+set var arg' constructs. If match is NULL, all set commands are executed; otherwise only a set with the exact cvar name is applied. Only used during startup; once=true clears the cvar from +set for early init code.
	[RU] idCommon::StartupVariable: Находит и применяет конструкции командной строки '+set var arg'. Если match == NULL, выполняются все команды set; иначе применяется только set с точным именем cvar. Используется только при запуске; once=true удаляет строку cvar из +set для раннего кода инициализации.
	@param match [EN] If non-NULL, only the set command for this cvar name is applied; if NULL, all set commands are applied. [RU] Если не NULL, применяется только команда set для cvar с этим именем; если NULL, применяются все команды set.
	@param once [EN] If true, remove the matched +set line from the startup command list after applying it. [RU] Если true, удалить обработанную строку +set из списка стартовых команд после применения.
	===================
	*/
	virtual void				StartupVariable( const char *match, bool once ) = 0;

								// Initializes a tool with the given dictionary.
	/*
	===================
	[EN] idCommon::InitTool: Initializes a tool selected by the given tool flag with the given dictionary; only sound, light, particle and AF tools are handled when ID_ALLOW_TOOLS is enabled.
	[RU] idCommon::InitTool: Инициализирует инструмент, выбранный флагом tool, с переданным словарём; при включённом ID_ALLOW_TOOLS обрабатываются только инструменты звука, света, частиц и AF.
	@param tool [EN] Tool flag identifying which editor/tool to initialize. [RU] Флаг инструмента, определяющий инициализируемый редактор/инструмент.
	@param dict [EN] Entity/editor dictionary supplying parameters, or NULL. [RU] Словарь сущности/редактора с параметрами или NULL.
	===================
	*/
	virtual void				InitTool( const toolFlag_t tool, const idDict *dict ) = 0;

								// Activates or deactivates a tool.
	/*
	===================
	[EN] idCommon::ActivateTool: Activates or deactivates a tool: sets com_editorActive and releases (active) or grabs (inactive) the mouse cursor.
	[RU] idCommon::ActivateTool: Активирует или деактивирует инструмент: устанавливает com_editorActive и освобождает (активен) или захватывает (неактивен) курсор мыши.
	@param active [EN] True to mark the tool active and release the mouse cursor; false to deactivate and grab the cursor. [RU] true — пометить инструмент активным и освободить курсор мыши; false — деактивировать и захватить курсор.
	===================
	*/
	virtual void				ActivateTool( bool active ) = 0;

								// Writes the user's configuration to a file
	/*
	===================
	[EN] idCommon::WriteConfigToFile: Writes the user's configuration (archived cvars and key bindings) to the given file.
	[RU] idCommon::WriteConfigToFile: Записывает конфигурацию пользователя (архивные cvar и привязки клавиш) в указанный файл.
	@param filename [EN] Destination configuration file path. [RU] Путь к выходному файлу конфигурации.
	===================
	*/
	virtual void				WriteConfigToFile( const char *filename ) = 0;

								// Writes cvars with the given flags to a file.
	/*
	===================
	[EN] idCommon::WriteFlaggedCVarsToFile: Writes all cvars carrying any of the given flags to filename, prefixing each line with setCmd.
	[RU] idCommon::WriteFlaggedCVarsToFile: Записывает все cvar с любым из заданных флагов в filename, добавляя префикс setCmd к каждой строке.
	@param filename [EN] Destination file path. [RU] Путь к выходному файлу.
	@param flags [EN] CVar flag mask used to select variables. [RU] Маска флагов cvar для отбора переменных.
	@param setCmd [EN] Command prefix written before each cvar (for example 'set' or 'seta'). [RU] Префикс команды перед каждым cvar (например, 'set' или 'seta').
	===================
	*/
	virtual void				WriteFlaggedCVarsToFile( const char *filename, int flags, const char *setCmd ) = 0;

								// Begins redirection of console output to the given buffer.
	/*
	===================
	[EN] idCommon::BeginRedirect: Begins redirecting console output into the given buffer; flush is called with the buffered NUL-terminated text when the buffer fills or on EndRedirect.
	[RU] idCommon::BeginRedirect: Начинает перенаправление вывода консоли в указанный буфер; flush вызывается с буферизованным NUL-терминированным текстом при заполнении буфера или в EndRedirect.
	@param buffer [EN] Destination character buffer. [RU] Буфер назначения для символов.
	@param buffersize [EN] Size of buffer in bytes. [RU] Размер буфера в байтах.
	@param flush [EN] Callback invoked with the buffered text (its const char * argument points to the NUL-terminated buffer contents). [RU] Колбэк, вызываемый с буферизованным текстом (его аргумент const char * указывает на NUL-терминированное содержимое буфера).
	===================
	*/
	virtual void				BeginRedirect( char *buffer, int buffersize, void (*flush)( const char * ) ) = 0;

								// Stops redirection of console output.
	/*
	===================
	[EN] idCommon::EndRedirect: Flushes any remaining redirected console text via the flush callback and stops output redirection.
	[RU] idCommon::EndRedirect: Сбрасывает оставшийся перенаправленный текст консоли через колбэк flush и прекращает перенаправление вывода.
	===================
	*/
	virtual void				EndRedirect( void ) = 0;

								// Update the screen with every message printed.
	/*
	===================
	[EN] idCommon::SetRefreshOnPrint: Enables or disables updating the screen with every printed message.
	[RU] idCommon::SetRefreshOnPrint: Включает или отключает обновление экрана при каждом напечатанном сообщении.
	@param set [EN] True to refresh the screen on each print, false to disable. [RU] true — обновлять экран при каждом выводе, false — отключить.
	===================
	*/
	virtual void				SetRefreshOnPrint( bool set ) = 0;

								// Prints message to the console, which may cause a screen update if com_refreshOnPrint is set.
	/*
	===================
	[EN] idCommon::Printf: Prints a formatted message to the console (and log), which may cause a screen update if refresh-on-print is set; both client and server can use it. A raw string must never be passed as fmt because of %f-type crashes.
	[RU] idCommon::Printf: Выводит форматированное сообщение в консоль (и лог), что может вызвать обновление экрана при включённом refresh-on-print; может использоваться и клиентом, и сервером. Никогда не передавайте неформатированную строку как fmt из-за падений на спецификаторах типа %f.
	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Additional arguments matching the format specifiers. [RU] Дополнительные аргументы, соответствующие спецификаторам формата.
	===================
	*/
	virtual void				Printf( const char *fmt, ... )id_attribute((format(printf,2,3))) = 0;

								// Same as Printf, with a more usable API - Printf pipes to this.
	/*
	===================
	[EN] idCommon::VPrintf: Same as Printf but accepts a va_list instead of variadic arguments; Printf forwards to this routine.
	[RU] idCommon::VPrintf: То же, что Printf, но принимает va_list вместо вариативных аргументов; Printf вызывает эту функцию.
	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param arg [EN] va_list of arguments matching the format string. [RU] va_list аргументов, соответствующих строке формата.
	===================
	*/
	virtual void				VPrintf( const char *fmt, va_list arg ) = 0;

								// Prints message that only shows up if the "developer" cvar is set,
								// and NEVER forces a screen update, which could cause reentrancy problems.
	/*
	===================
	[EN] idCommon::DPrintf: Prints a message that only shows up when the 'developer' cvar is set, and never forces a screen update (avoiding reentrancy problems).
	[RU] idCommon::DPrintf: Выводит сообщение, которое появляется только при установленном cvar 'developer', и никогда не вызывает принудительное обновление экрана (избегая проблем реентерабельности).
	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Additional arguments matching the format specifiers. [RU] Дополнительные аргументы, соответствующие спецификаторам формата.
	===================
	*/
	virtual void				DPrintf( const char *fmt, ... ) id_attribute((format(printf,2,3))) = 0;

								// Prints WARNING %s message and adds the warning message to a queue for printing later on.
	/*
	===================
	[EN] idCommon::Warning: Prints a WARNING message and adds the warning message to a queue for later printing via PrintWarnings.
	[RU] idCommon::Warning: Выводит сообщение WARNING и добавляет предупреждение в очередь для последующего вывода через PrintWarnings.
	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Additional arguments matching the format specifiers. [RU] Дополнительные аргументы, соответствующие спецификаторам формата.
	===================
	*/
	virtual void				Warning( const char *fmt, ... ) id_attribute((format(printf,2,3))) = 0;

								// Prints WARNING %s message in yellow that only shows up if the "developer" cvar is set.
	/*
	===================
	[EN] idCommon::DWarning: Prints a WARNING message in yellow that only shows up when the 'developer' cvar is set.
	[RU] idCommon::DWarning: Выводит сообщение WARNING жёлтым цветом, которое появляется только при установленном cvar 'developer'.
	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Additional arguments matching the format specifiers. [RU] Дополнительные аргументы, соответствующие спецификаторам формата.
	===================
	*/
	virtual void				DWarning( const char *fmt, ...) id_attribute((format(printf,2,3))) = 0;

								// Prints all queued warnings.
	/*
	===================
	[EN] idCommon::PrintWarnings: Prints all queued warnings.
	[RU] idCommon::PrintWarnings: Выводит все накопленные в очереди предупреждения.
	===================
	*/
	virtual void				PrintWarnings( void ) = 0;

								// Removes all queued warnings.
	/*
	===================
	[EN] idCommon::ClearWarnings: Removes all queued warnings; reason describes why they were cleared.
	[RU] idCommon::ClearWarnings: Удаляет все предупреждения из очереди; reason описывает причину очистки.
	@param reason [EN] Text describing why the warnings are cleared. [RU] Текст, описывающий причину очистки предупреждений.
	===================
	*/
	virtual void				ClearWarnings( const char *reason ) = 0;

								// Issues a C++ throw. Normal errors just abort to the game loop,
								// which is appropriate for media or dynamic logic errors.
	/*
	===================
	[EN] idCommon::Error: Reports an error: issues a C++ throw/abort to the game loop, which is appropriate for media or dynamic logic errors.
	[RU] idCommon::Error: Сообщает об ошибке: выполняет C++ throw/аварийный возврат в игровой цикл, что подходит для ошибок медиаданных или динамической логики.
	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Additional arguments matching the format specifiers. [RU] Дополнительные аргументы, соответствующие спецификаторам формата.
	===================
	*/
	virtual void				Error( const char *fmt, ... ) id_attribute((format(printf,2,3))) = 0;

								// Fatal errors quit all the way to a system dialog box, which is appropriate for
								// static internal errors or cases where the system may be corrupted.
	/*
	===================
	[EN] idCommon::FatalError: Reports a fatal error: quits all the way to a system dialog box, which is appropriate for static internal errors or cases where the system may be corrupted.
	[RU] idCommon::FatalError: Сообщает о фатальной ошибке: завершает работу вплоть до системного диалогового окна, что подходит для статических внутренних ошибок или ситуаций возможного повреждения системы.
	@param fmt [EN] printf-style format string. [RU] Строка формата в стиле printf.
	@param ... [EN] Additional arguments matching the format specifiers. [RU] Дополнительные аргументы, соответствующие спецификаторам формата.
	===================
	*/
	virtual void				FatalError( const char *fmt, ... ) id_attribute((format(printf,2,3))) = 0;

								// Returns a pointer to the dictionary with language specific strings.
	/*
	===================
	[EN] idCommon::GetLanguageDict: Returns a pointer to the dictionary with language-specific strings.
	[RU] idCommon::GetLanguageDict: Возвращает указатель на словарь строк, зависящих от языка.
	@return [EN] Pointer to the language string dictionary. [RU] Указатель на словарь локализованных строк.
	===================
	*/
	virtual const idLangDict *	GetLanguageDict( void ) = 0;

								// Returns key bound to the command
	/*
	===================
	[EN] idCommon::KeysFromBinding: Returns the key(s) bound to the given command as a localized string.
	[RU] idCommon::KeysFromBinding: Возвращает клавишу(и), привязанные к заданной команде, в виде локализованной строки.
	@param bind [EN] Command binding string. [RU] Строка команды привязки.
	@return [EN] Localized key name string. [RU] Строка локализованных имён клавиш.
	===================
	*/
	virtual const char *		KeysFromBinding( const char *bind ) = 0;

								// Returns the binding bound to the key
	/*
	===================
	[EN] idCommon::BindingFromKey: Returns the command binding associated with the given key name.
	[RU] idCommon::BindingFromKey: Возвращает команду, привязанную к заданному имени клавиши.
	@param key [EN] Key name string. [RU] Строка имени клавиши.
	@return [EN] Binding string, or NULL if the key is invalid. [RU] Строка привязки или NULL, если клавиша недопустима.
	===================
	*/
	virtual const char *		BindingFromKey( const char *key ) = 0; 

								// Directly sample a button.
	/*
	===================
	[EN] idCommon::ButtonState: Directly samples a button state through the user command generator.
	[RU] idCommon::ButtonState: Напрямую опрашивает состояние кнопки через генератор пользовательских команд.
	@param key [EN] Button index to sample. [RU] Индекс опрашиваемой кнопки.
	@return [EN] Button state value (1 down, 0 up, -1 invalid). [RU] Значение состояния кнопки (1 нажата, 0 отпущена, -1 недопустимый индекс).
	===================
	*/
	virtual int					ButtonState( int key ) = 0;

								// Directly sample a keystate.
	/*
	===================
	[EN] idCommon::KeyState: Directly samples a key state through the user command generator.
	[RU] idCommon::KeyState: Напрямую опрашивает состояние клавиши через генератор пользовательских команд.
	@param key [EN] Key number to sample. [RU] Номер опрашиваемой клавиши.
	@return [EN] Key state value (1 down, 0 up, -1 invalid). [RU] Значение состояния клавиши (1 нажата, 0 отпущена, -1 недопустимый номер).
	===================
	*/
	virtual int					KeyState( int key ) = 0;
};

// [EN] Global common services instance pointer (statically initialized to the local implementation).
// [RU] Глобальный указатель на экземпляр общих служб (статически инициализирован локальной реализацией).
extern idCommon *		common;

// [EN] End of the common services header include guard. / [RU] Конец защиты от повторного включения заголовка общих служб.
#endif /* !__COMMON_H__ */
