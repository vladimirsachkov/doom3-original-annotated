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

// [EN] Include guard macro __GAME_H__: prevents this header from being included more than once in one translation unit.
// [RU] Include guard macro __GAME_H__: макрос защиты от повторного включения заголовка в одной единице трансляции.
#ifndef __GAME_H__
#define __GAME_H__

/*
===============================================================================
[EN] File overview (Game.h): the contract between the engine core (session)
	 and the game module (game DLL / gameLocal). It declares:
	   - gameReturn_t: per-frame results returned from RunFrame();
	   - allowReply_t / escReply_t: replies for connection and ESC handling;
	   - TIME_GROUP1/2: ids of divergent timeline groups;
	   - idGame: pure-virtual game interface (init, maps, savegames, frames,
	     client/server network hooks, stats);
	   - refSound_t + TEST_PARTICLE_* - sound/renderer parameter structs;
	   - idGameEdit: editing API implemented by the game for Radiant/tools
	     and in-game editing (spawnarg parsers, animation, AF, map editing);
	   - GAME_API_VERSION, gameImport_t, gameExport_t and GetGameAPI_t: the C
	     DLL entry point handshake that passes engine service pointers in and
	     game pointers out.
	 Terms: session = engine layer that owns the game module and calls
	 RunFrame(); usercmd = per-frame player input; snapshot = compressed
	 network entity state; PVS = potentially visible set (visibility portal
	 flood); AAS = Area Awareness System navigation data; cvar = console
	 variable; decl = declarative resource (material/model/skin/...).

[RU] Обзор файла (Game.h): контракт между ядром движка (сессией) и модулем
	 игры (игровой DLL / gameLocal). Объявляет:
	   - gameReturn_t: результаты кадра из RunFrame();
	   - allowReply_t / escReply_t: ответы для подключения и обработки ESC;
	   - TIME_GROUP1/2: id групп расходящихся временных линий;
	   - idGame: чисто виртуальный интерфейс игры (инициализация, карты,
	     сохранения, кадры, сетевые хуки клиента/сервера, статистика);
	   - refSound_t + TEST_PARTICLE_* — структуры параметров звука/рендера;
	   - idGameEdit: API редактирования, реализуемый игрой для Radiant/тулов
	     и внутриигровой правки (парсеры spawnargs, анимация, AF, правка карт);
	   - GAME_API_VERSION, gameImport_t, gameExport_t и GetGameAPI_t: рукопожатие
	     C-точки входа DLL, передающее указатели сервисов движка внутрь и
	     указатели игры наружу.
	 Термины: сессия — слой движка, владеющий модулем игры и вызывающий
	 RunFrame(); usercmd — ввод игрока за кадр; снапшот — сжатое сетевое
	 состояние сущностей; PVS — множество потенциально видимых областей;
	 AAS — навигационные данные Area Awareness System; cvar — консольная
	 переменная; decl — декларативный ресурс (материал/модель/скин/...).
===============================================================================
*/
/*
===============================================================================

	Public game interface with methods to run the game.

===============================================================================
*/

// [EN] Translation of the original "// default scripts" comment: paths to the default script files and entry function loaded for every map.
// [RU] Перевод исходного комментария "// default scripts": пути к скриптам по умолчанию и функции входа, загружаемым для каждой карты.
// default scripts
// [EN] SCRIPT_DEFAULTDEFS: script file with global definitions (constants, enums, shared functions) loaded first; original path is "script/doom_defs.script".
// [RU] SCRIPT_DEFAULTDEFS: файл скрипта с глобальными определениями (константы, перечисления, общие функции), загружается первым; исходный путь "script/doom_defs.script".
#define SCRIPT_DEFAULTDEFS			"script/doom_defs.script"
// [EN] SCRIPT_DEFAULT: main game script file containing the map entry function; original path is "script/doom_main.script".
// [RU] SCRIPT_DEFAULT: основной игровой скрипт с функцией входа карты; исходный путь "script/doom_main.script".
#define SCRIPT_DEFAULT				"script/doom_main.script"
// [EN] SCRIPT_DEFAULTFUNC: name of the script function called when a map starts (script/doom_main.script::doom_main).
// [RU] SCRIPT_DEFAULTFUNC: имя функции скрипта, вызываемой при старте карты (script/doom_main.script::doom_main).
#define SCRIPT_DEFAULTFUNC			"doom_main"

/*
===============================================================================
[EN] gameReturn_t: values returned by idGame::RunFrame()/ClientPrediction()
	 to the session after each simulated game frame. Only sessionCommand and
	 consistencyHash are meaningful in multiplayer; player stats are filled in
	 single-player for the savegame/logging code.
[RU] gameReturn_t: значения, возвращаемые idGame::RunFrame()/ClientPrediction()
	 сессии после каждого смоделированного игрового кадра. В мультиплеере
	 осмысленны только sessionCommand и consistencyHash; статистика игрока
	 заполняется в одиночной игре для сохранений/логов.
===============================================================================
*/
typedef struct {
	// [EN] sessionCommand: command string for the session layer such as "map", "disconnect", "victory", "endOfDemo" (empty = nothing); original note: "map", "disconnect", "victory", etc.
	// [RU] sessionCommand: команда для слоя сессии: "map", "disconnect", "victory", "endOfDemo" и т.п. (пусто — ничего); исходный комментарий: "map", "disconnect", "victory", etc.
	char		sessionCommand[MAX_STRING_CHARS];	// "map", "disconnect", "victory", etc
	// [EN] consistencyHash: hash used to detect network game divergence between server and client (0 in stock single-player). Original note: used to check for network game divergence.
	// [RU] consistencyHash: хэш для обнаружения расхождения состояний сети сервер/клиент (0 в стоковой одиночной игре). Исходный комментарий: used to check for network game divergence.
	int			consistencyHash;					// used to check for network game divergence
	// [EN] health: player's health points (hit points) copied into the return value in single-player; 0 in multiplayer.
	// [RU] health: очки здоровья игрока, копируются в результат в одиночной игре; 0 в мультиплеере.
	int			health;
	// [EN] heartRate: player's current heart rate in beats per minute (HUD/health meter), single-player only.
	// [RU] heartRate: текущий пульс игрока в ударах в минуту (датчик здоровья HUD), только одиночная игра.
	int			heartRate;
	// [EN] stamina: player's stamina (0..100 scale, truncated to int), single-player only.
	// [RU] stamina: выносливость игрока (шкала 0..100, усечённая до int), только одиночная игра.
	int			stamina;
	// [EN] combat: 0..100 combat intensity computed from lastDmgTime and lastHitTime over 10 seconds (each up to 50), single-player only.
	// [RU] combat: интенсивность боя 0..100, вычисляется по lastDmgTime и lastHitTime за 10 секунд (каждая до 50), только одиночная игра.
	int			combat;
	// [EN] syncNextGameFrame: true while a cinematic is being skipped, telling the session to re-simulate the next frames to keep game time in sync with real time. Original note: used when cinematics are skipped to prevent session from simulating several game frames to keep the game time in sync with real time.
	// [RU] syncNextGameFrame: true, пока пропускается кат-сцена; сессия должна пересимулировать следующие кадры, чтобы игровое время совпадало с реальным. Исходный комментарий: used when cinematics are skipped to prevent session from simulating several game frames to keep the game time in sync with real time.
	bool		syncNextGameFrame;					// used when cinematics are skipped to prevent session from simulating several game frames to
													// keep the game time in sync with real time
} gameReturn_t;

/*
===============================================================================
[EN] allowReply_t: reply from idGame::ServerAllowClient() to the engine's
	 network handshake:
	   ALLOW_YES     = 0  - accept the client immediately;
	   ALLOW_BADPASS      - core will prompt for password and connect again;
	   ALLOW_NOTYET       - core keeps waiting while the reason/message is sent;
	   ALLOW_NO           - core aborts the connection with the reason message.
[RU] allowReply_t: ответ idGame::ServerAllowClient() на сетевой handshake
	 движка:
	   ALLOW_YES     = 0  - сразу принять клиента;
	   ALLOW_BADPASS      - ядро запросит пароль и подключится заново;
	   ALLOW_NOTYET       - ядро ждёт, пока ему передают сообщение-причину;
	   ALLOW_NO           - ядро прерывает подключение с сообщением-причиной.
===============================================================================
*/
typedef enum {
	ALLOW_YES = 0,
	ALLOW_BADPASS,	// core will prompt for password and connect again
	ALLOW_NOTYET,	// core will wait with transmitted message
	ALLOW_NO		// core will abort with transmitted message
} allowReply_t;

/*
===============================================================================
[EN] escReply_t: what the engine should do after idGame::HandleESC():
	   ESC_IGNORE = 0 - do nothing (the game handled ESC itself);
	   ESC_MAIN       - start the main menu GUI;
	   ESC_GUI        - set the explicit GUI returned through the gui argument.
[RU] escReply_t: что движку делать после idGame::HandleESC():
	   ESC_IGNORE = 0 - ничего не делать (игра сама обработала ESC);
	   ESC_MAIN       - открыть главное меню;
	   ESC_GUI        - выставить явный GUI, возвращённый через аргумент gui.
===============================================================================
*/
typedef enum {
	ESC_IGNORE = 0,	// do nothing
	ESC_MAIN,		// start main menu GUI
	ESC_GUI			// set an explicit GUI
} escReply_t;

// [EN] TIME_GROUP1: id (0) of the first entity time group; entities normally belong to this group.
// [RU] TIME_GROUP1: id (0) первой временной группы сущностей; обычно сущности принадлежат ей.
#define TIME_GROUP1		0
// [EN] TIME_GROUP2: id (1) of the second time group used for divergent timelines (e.g. objects held by the grabber in d3xp); APIs SelectTimeGroup/GetTimeGroupTime switch between groups.
// [RU] TIME_GROUP2: id (1) второй временной группы для расходящихся временных линий (например, объекты в «грабере» d3xp); API SelectTimeGroup/GetTimeGroupTime переключают группы.
#define TIME_GROUP2		1

/*
===============================================================================
[EN] idGame: abstract interface to the running game, implemented by the game
	 module (idGameLocal in neo/game/Game_local.*, plus dedicated-server and
	 client variants in d3xp). The engine session holds one instance through
	 the global `game` pointer and calls these pure-virtual methods for
	 initialization, map/savegame lifecycle, per-frame simulation, network
	 snapshot/reliable-message exchange and server-side client management.
[RU] idGame: абстрактный интерфейс запущенной игры, реализуемый модулем игры
	 (idGameLocal в neo/game/Game_local.*, а также вариантами выделенного
	 сервера и клиента в d3xp). Сессия движка держит один экземпляр через
	 глобальный указатель `game` и вызывает эти чисто виртуальные методы для
	 инициализации, жизненного цикла карты/сохранений, покадровой симуляции,
	 обмена сетевыми снапшотами/надёжными сообщениями и управления клиентами
	 на сервере.
===============================================================================
*/
class idGame {
public:
	/*
	====================
	[EN] ~idGame: virtual destructor; allows deleting the concrete game
	     implementation through an idGame pointer.
	[RU] ~idGame: виртуальный деструктор; позволяет удалить конкретную
	     реализацию игры через указатель idGame.
	====================
	*/
	virtual						~idGame() {}

	// Initialize the game for the first time.
	/*
	====================
	[EN] Init: one-time initialisation of the game module (cvars, class
	     registration, persistent state); first call on the game object.
	[RU] Init: однократная инициализация модуля игры (cvar-ы, регистрация
	     классов, постоянное состояние); первый вызов у объекта игры.
	====================
	*/
	virtual void				Init( void ) = 0;

	// Shut down the entire game.
	/*
	====================
	[EN] Shutdown: shuts down the entire game module and releases its global
	     resources (called when the game module is unloaded/restarted).
	[RU] Shutdown: завершает работу всего модуля игры и освобождает его
	     глобальные ресурсы (вызывается при выгрузке/перезапуске игры).
	====================
	*/
	virtual void				Shutdown( void ) = 0;

	// Set the local client number. Distinguishes listen ( == 0 ) / dedicated ( == -1 )
	/*
	====================
	[EN] SetLocalClient: tells the game which local client this process
	     controls; clientNum == 0 is a listen server/local client, -1 means a
	     dedicated server (no local player).
	     @param clientNum [EN] local client index, or -1 for dedicated server. [RU] индекс локального клиента или -1 для выделенного сервера.
	[RU] SetLocalClient: сообщает игре, каким локальным клиентом управляет
	     процесс; clientNum == 0 — listen-сервер/локальный клиент, -1 —
	     выделенный сервер (без локального игрока).
	====================
	*/
	virtual void				SetLocalClient( int clientNum ) = 0;

	// Sets the user info for a client.
	// if canModify is true, the game can modify the user info in the returned dictionary pointer, server will forward the change back
	// canModify is never true on network client
	/*
	====================
	[EN] SetUserInfo: sets a client's userinfo dictionary (name, model,
	     rate, etc.); if canModify is true the game may change the dictionary
	     and the server forwards the change back to the client (never true on
	     a network client).
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	     @param userInfo [EN] incoming userinfo key/value dictionary. [RU] входящий словарь userinfo ключ/значение.
	     @param isClient [EN] true when called on a network client. [RU] true при вызове на сетевом клиенте.
	     @param canModify [EN] true if the game is allowed to modify and return the dict. [RU] true, если игре разрешено изменять и вернуть словарь.
	     @return [EN] pointer to the game's stored (possibly modified) userinfo dict. [RU] указатель на сохранённый (возможно изменённый) словарь userinfo.
	[RU] SetUserInfo: задаёт словарь userinfo клиента (имя, модель, rate и
	     т.д.); если canModify истинно, игра может изменить словарь, и сервер
	     отправит изменение обратно клиенту (на сетевом клиенте всегда false).
	====================
	*/
	virtual const idDict *		SetUserInfo( int clientNum, const idDict &userInfo, bool isClient, bool canModify ) = 0;

	// Retrieve the game's userInfo dict for a client.
	/*
	====================
	[EN] GetUserInfo: returns the stored userinfo dictionary of a client.
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	     @return [EN] pointer to the client's userinfo dict. [RU] указатель на словарь userinfo клиента.
	[RU] GetUserInfo: возвращает сохранённый словарь userinfo клиента.
	====================
	*/
	virtual const idDict *		GetUserInfo( int clientNum ) = 0;

	// The game gets a chance to alter userinfo before they are emitted to server.
	/*
	====================
	[EN] ThrottleUserInfo: gives the game a chance to limit/alter userinfo
	     changes before they are sent to the server (rate limiting of
	     userinfo updates).
	[RU] ThrottleUserInfo: даёт игре возможность ограничить/изменить
	     изменения userinfo перед отправкой на сервер (троттлинг обновлений).
	====================
	*/
	virtual void				ThrottleUserInfo( void ) = 0;

	// Sets the serverinfo at map loads and when it changes.
	/*
	====================
	[EN] SetServerInfo: passes the serverinfo dictionary to the game at map
	     loads and whenever server settings change.
	     @param serverInfo [EN] server settings dictionary (game type, map, cvars...). [RU] словарь настроек сервера (режим, карта, cvar-ы...).
	[RU] SetServerInfo: передаёт игре словарь serverinfo при загрузке карты и
	     при изменении настроек сервера.
	====================
	*/
	virtual void				SetServerInfo( const idDict &serverInfo ) = 0;

	// The session calls this before moving the single player game to a new level.
	/*
	====================
	[EN] GetPersistentPlayerInfo: called by the session before moving the
	     single-player game to a new level; updates and returns the player's
	     persistent inventory/status dictionary for that client.
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	     @return [EN] reference to the persistent player info dictionary. [RU] ссылка на словарь постоянной информации игрока.
	[RU] GetPersistentPlayerInfo: вызывается сессией перед переходом
	     одиночной игры на новый уровень; обновляет и возвращает словарь
	     постоянного инвентаря/статуса игрока этого клиента.
	====================
	*/
	virtual const idDict &		GetPersistentPlayerInfo( int clientNum ) = 0;

	// The session calls this right before a new level is loaded.
	/*
	====================
	[EN] SetPersistentPlayerInfo: called right before a new level loads to
	     restore the player's persistent info for the given client.
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	     @param playerInfo [EN] persistent player info dictionary to install. [RU] устанавливаемый словарь постоянной информации игрока.
	[RU] SetPersistentPlayerInfo: вызывается прямо перед загрузкой нового
	     уровня для восстановления постоянной информации игрока клиента.
	====================
	*/
	virtual void				SetPersistentPlayerInfo( int clientNum, const idDict &playerInfo ) = 0;

	// Loads a map and spawns all the entities.
	/*
	====================
	[EN] InitFromNewMap: loads a map and spawns all entities; initialises the
	     game as server/client according to the flags.
	     @param mapName [EN] map file path/name to load. [RU] путь/имя файла карты.
	     @param renderWorld [EN] render world the game must draw into. [RU] мир рендера, в который рисует игра.
	     @param soundWorld [EN] sound world for emitters/music. [RU] звуковой мир для эмиттеров/музыки.
	     @param isServer [EN] true if this instance runs authoritative server logic. [RU] true, если экземпляр ведёт авторитетную серверную логику.
	     @param isClient [EN] true if this instance runs client logic. [RU] true, если экземпляр ведёт клиентскую логику.
	     @param randseed [EN] deterministic random seed for the spawn sequence. [RU] детерминированное зерно ГСЧ для последовательности спавна.
	[RU] InitFromNewMap: загружает карту и создаёт все сущности; инициализирует
	     игру как сервер/клиент по флагам.
	====================
	*/
	virtual void				InitFromNewMap( const char *mapName, idRenderWorld *renderWorld, idSoundWorld *soundWorld, bool isServer, bool isClient, int randseed ) = 0;

	// Loads a map from a savegame file.
	/*
	====================
	[EN] InitFromSaveGame: loads the map referenced by mapName and restores
	     the game state from saveGameFile.
	     @param mapName [EN] map name stored with the savegame. [RU] имя карты, сохранённое в сохранении.
	     @param renderWorld [EN] newly created render world for the map. [RU] новый мир рендера для карты.
	     @param soundWorld [EN] newly created sound world for the map. [RU] новый звуковой мир для карты.
	     @param saveGameFile [EN] open savegame file positioned at game data. [RU] открытый файл сохранения на данных игры.
	     @return [EN] true if the savegame was restored successfully. [RU] true при успешном восстановлении сохранения.
	[RU] InitFromSaveGame: загружает карту mapName и восстанавливает состояние
	     игры из saveGameFile.
	====================
	*/
	virtual bool				InitFromSaveGame( const char *mapName, idRenderWorld *renderWorld, idSoundWorld *soundWorld, idFile *saveGameFile ) = 0;

	// Saves the current game state, the session may have written some data to the file already.
	/*
	====================
	[EN] SaveGame: saves the current game state into saveGameFile (the
	     session may already have written its own data to the file).
	     @param saveGameFile [EN] open savegame file to write. [RU] открытый файл сохранения для записи.
	[RU] SaveGame: сохраняет текущее состояние игры в saveGameFile (сессия
	     могла уже записать в файл свои данные).
	====================
	*/
	virtual void				SaveGame( idFile *saveGameFile ) = 0;

	// Shut down the current map.
	/*
	====================
	[EN] MapShutdown: unloads the current map, deleting all spawned entities
	     and level resources.
	[RU] MapShutdown: выгружает текущую карту, удаляя все созданные сущности и
	     ресурсы уровня.
	====================
	*/
	virtual void				MapShutdown( void ) = 0;

	// Caches media referenced from in key/value pairs in the given dictionary.
	/*
	====================
	[EN] CacheDictionaryMedia: precaches all media referenced by key/value
	     pairs in dict (models, sounds, materials...) so they are ready before
	     spawning.
	     @param dict [EN] spawnargs/entityDef dictionary to scan. [RU] словарь spawnargs/entityDef для просмотра.
	[RU] CacheDictionaryMedia: предзагружает все ресурсы, на которые ссылаются
	     пары ключ/значение в dict (модели, звуки, материалы...), чтобы они
	     были готовы до спавна.
	====================
	*/
	virtual void				CacheDictionaryMedia( const idDict *dict ) = 0;

	// Spawns the player entity to be used by the client.
	/*
	====================
	[EN] SpawnPlayer: spawns the player entity for the given client.
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	[RU] SpawnPlayer: создаёт сущность игрока для указанного клиента.
	====================
	*/
	virtual void				SpawnPlayer( int clientNum ) = 0;

	// Runs a game frame, may return a session command for level changing, etc
	/*
	====================
	[EN] RunFrame: runs one game frame (server/single-player simulation),
	     consuming the local client usercmds array. May fill a session command
	     for level changes etc.
	     @param clientCmds [EN] array of usercmd_t input commands per local client. [RU] массив usercmd_t команд ввода для локальных клиентов.
	     @return [EN] frame results (stats, session command, consistency hash). [RU] результаты кадра (статистика, команда сессии, хэш согласованности).
	[RU] RunFrame: выполняет один игровой кадр (симуляция сервера/одиночной
	     игры), потребляя массив usercmd локального клиента. Может заполнить
	     команду сессии для смены уровня и т.п.
	====================
	*/
	virtual gameReturn_t		RunFrame( const usercmd_t *clientCmds ) = 0;

	// Makes rendering and sound system calls to display for a given clientNum.
	/*
	====================
	[EN] Draw: makes renderer and sound-system calls to display the game for
	     the given local client.
	     @param clientNum [EN] client slot index to draw for. [RU] индекс слота клиента, для которого рисуем.
	     @return [EN] true if a frame was drawn. [RU] true, если кадр отрисован.
	[RU] Draw: вызывает рендер и звуковую систему для отображения игры
	     указанному локальному клиенту.
	====================
	*/
	virtual bool				Draw( int clientNum ) = 0;

	// Let the game do it's own UI when ESCAPE is used
	/*
	====================
	[EN] HandleESC: lets the game handle the ESCAPE key in its own UI; may
	     return ESC_GUI and set *gui to an explicit GUI, ESC_MAIN for the main
	     menu, or ESC_IGNORE.
	     @param gui [EN] in/out pointer to the current GUI; may be replaced by the game. [RU] указатель на текущий GUI (вход/выход); игра может его заменить.
	     @return [EN] what the engine should do (escReply_t). [RU] что делать движку (escReply_t).
	[RU] HandleESC: позволяет игре обработать ESCAPE в собственном UI; может
	     вернуть ESC_GUI и записать *gui, ESC_MAIN для главного меню или
	     ESC_IGNORE.
	====================
	*/
	virtual escReply_t			HandleESC( idUserInterface **gui ) = 0;

	// get the games menu if appropriate ( multiplayer )
	/*
	====================
	[EN] StartMenu: returns the game's menu GUI if appropriate (multiplayer
	     menu), or NULL.
	     @return [EN] menu GUI pointer or NULL. [RU] указатель на GUI меню или NULL.
	[RU] StartMenu: возвращает GUI меню игры, если нужно (меню мультиплеера),
	     или NULL.
	====================
	*/
	virtual idUserInterface *	StartMenu() = 0;

	// When the game is running it's own UI fullscreen, GUI commands are passed through here
	// return NULL once the fullscreen UI mode should stop, or "main" to go to main menu
	/*
	====================
	[EN] HandleGuiCommands: entry for GUI commands while the game runs its own
	     fullscreen UI. Return NULL when fullscreen UI mode should end, or
	     "main" to go to the main menu.
	     @param menuCommand [EN] GUI command string emitted by the interface. [RU] строка команды GUI, отправленная интерфейсом.
	     @return [EN] NULL to leave fullscreen UI, "main" for main menu, or another command/string. [RU] NULL — выйти из полноэкранного UI, "main" — в главное меню, либо другая строка.
	[RU] HandleGuiCommands: точка входа команд GUI, пока игра показывает
	     собственный полноэкранный UI. Вернуть NULL — закончить режим UI,
	     или "main" — перейти в главное меню.
	====================
	*/
	virtual const char *		HandleGuiCommands( const char *menuCommand ) = 0;

	// main menu commands not caught in the engine are passed here
	/*
	====================
	[EN] HandleMainMenuCommands: receives main-menu commands that the engine
	     itself did not consume.
	     @param menuCommand [EN] command string from the main menu. [RU] строка команды главного меню.
	     @param gui [EN] GUI instance that generated the command. [RU] экземпляр GUI, отправивший команду.
	[RU] HandleMainMenuCommands: получает команды главного меню, которые движок
	     сам не обработал.
	====================
	*/
	virtual void				HandleMainMenuCommands( const char *menuCommand, idUserInterface *gui ) = 0;

	// Early check to deny connect.
	/*
	====================
	[EN] ServerAllowClient: early check used by the server handshake to accept,
	     reject or defer a connecting client.
	     @param numClients [EN] number of clients already connected. [RU] число уже подключённых клиентов.
	     @param IP [EN] client's IP address string. [RU] строка IP-адреса клиента.
	     @param guid [EN] client's unique GUID string (CD key / user id). [RU] строка уникального GUID клиента.
	     @param password [EN] password supplied by the client (may be empty). [RU] пароль клиента (может быть пустым).
	     @param reason [EN] output buffer receiving the rejection/wait reason text. [RU] выходной буфер для текста причины отказа/ожидания.
	     @return [EN] allowReply_t decision (ALLOW_YES/BADPASS/NOTYET/NO). [RU] решение allowReply_t (ALLOW_YES/BADPASS/NOTYET/NO).
	[RU] ServerAllowClient: ранняя проверка серверного handshake — принять,
	     отклонить или отложить подключающегося клиента.
	====================
	*/
	virtual allowReply_t		ServerAllowClient( int numClients, const char *IP, const char *guid, const char *password, char reason[MAX_STRING_CHARS] ) = 0;

	// Connects a client.
	/*
	====================
	[EN] ServerClientConnect: registers a client that passed the allow check
	     and reserves its client slot / guid.
	     @param clientNum [EN] assigned client slot index. [RU] назначенный индекс слота клиента.
	     @param guid [EN] client GUID string. [RU] строка GUID клиента.
	[RU] ServerClientConnect: регистрирует клиента, прошедшего проверку, и
	     резервирует его слот/guid.
	====================
	*/
	virtual void				ServerClientConnect( int clientNum, const char *guid ) = 0;

	// Spawns the player entity to be used by the client.
	/*
	====================
	[EN] ServerClientBegin: a connected client is ready to enter the game;
	     spawns/places its player entity.
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	[RU] ServerClientBegin: подключённый клиент готов войти в игру;
	     создаёт/размещает его сущность игрока.
	====================
	*/
	virtual void				ServerClientBegin( int clientNum ) = 0;

	// Disconnects a client and removes the player entity from the game.
	/*
	====================
	[EN] ServerClientDisconnect: disconnects a client and removes its player
	     entity from the game.
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	[RU] ServerClientDisconnect: отключает клиента и удаляет его сущность
	     игрока из игры.
	====================
	*/
	virtual void				ServerClientDisconnect( int clientNum ) = 0;

	// Writes initial reliable messages a client needs to recieve when first joining the game.
	/*
	====================
	[EN] ServerWriteInitialReliableMessages: writes reliable messages a client
	     needs to receive when first joining (initial entity/state info).
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	[RU] ServerWriteInitialReliableMessages: пишет надёжные сообщения, которые
	     клиент должен получить при первом входе (начальная информация).
	====================
	*/
	virtual void				ServerWriteInitialReliableMessages( int clientNum ) = 0;

	// Writes a snapshot of the server game state for the given client.
	/*
	====================
	[EN] ServerWriteSnapshot: writes a snapshot of server game state for the
	     given client into msg; the PVS arrays let the game cull entities not
	     visible to that client.
	     @param clientNum [EN] receiving client slot index. [RU] индекс клиента-получателя.
	     @param sequence [EN] snapshot sequence number. [RU] номер последовательности снапшота.
	     @param msg [EN] output bit message buffer. [RU] выходной буфер битового сообщения.
	     @param clientInPVS [EN] per-client PVS visibility bytes (clientInPVS[client] != 0 if visible). [RU] байты PVS-видимости по клиентам (clientInPVS[client] != 0, если видим).
	     @param numPVSClients [EN] number of clients covered by the PVS data. [RU] число клиентов, покрытых данными PVS.
	[RU] ServerWriteSnapshot: пишет снапшот состояния сервера для указанного
	     клиента в msg; массивы PVS позволяют отсечь сущности, невидимые клиенту.
	====================
	*/
	virtual void				ServerWriteSnapshot( int clientNum, int sequence, idBitMsg &msg, byte *clientInPVS, int numPVSClients ) = 0;

	// Patches the network entity states at the server with a snapshot for the given client.
	/*
	====================
	[EN] ServerApplySnapshot: patches server network entity states with a
	     snapshot sent by the given client (client-side prediction rollback).
	     @param clientNum [EN] client slot index the snapshot came from. [RU] индекс клиента, от которого пришёл снапшот.
	     @param sequence [EN] snapshot sequence number. [RU] номер последовательности снапшота.
	     @return [EN] true if the snapshot was applied. [RU] true, если снапшот применён.
	[RU] ServerApplySnapshot: патчит сетевые состояния сущностей на сервере
	     снапшотом от указанного клиента (откат предсказания).
	====================
	*/
	virtual bool				ServerApplySnapshot( int clientNum, int sequence ) = 0;

	// Processes a reliable message from a client.
	/*
	====================
	[EN] ServerProcessReliableMessage: processes a reliable message received
	     from a client on the server.
	     @param clientNum [EN] client slot index that sent the message. [RU] индекс клиента, отправившего сообщение.
	     @param msg [EN] reliable message payload. [RU] полезная нагрузка надёжного сообщения.
	[RU] ServerProcessReliableMessage: обрабатывает надёжное сообщение,
	     полученное от клиента на сервере.
	====================
	*/
	virtual void				ServerProcessReliableMessage( int clientNum, const idBitMsg &msg ) = 0;

	// Reads a snapshot and updates the client game state.
	/*
	====================
	[EN] ClientReadSnapshot: reads a server snapshot on the client and updates
	     client game state; timing parameters drive prediction reconciliation.
	     @param clientNum [EN] local client slot index. [RU] индекс локального клиента.
	     @param sequence [EN] snapshot sequence number. [RU] номер последовательности снапшота.
	     @param gameFrame [EN] server game frame number. [RU] номер игрового кадра сервера.
	     @param gameTime [EN] server game time in milliseconds. [RU] игровое время сервера в миллисекундах.
	     @param dupeUsercmds [EN] number of duplicated usercmds detected. [RU] число обнаруженных дублированных usercmd.
	     @param aheadOfServer [EN] how many frames the client prediction ran ahead. [RU] на сколько кадров предсказание клиента ушло вперёд.
	     @param msg [EN] snapshot payload. [RU] данные снапшота.
	[RU] ClientReadSnapshot: читает снапшот сервера на клиенте и обновляет
	     состояние клиентской игры; параметры времени нужны для сверки
	     предсказания.
	====================
	*/
	virtual void				ClientReadSnapshot( int clientNum, int sequence, const int gameFrame, const int gameTime, const int dupeUsercmds, const int aheadOfServer, const idBitMsg &msg ) = 0;

	// Patches the network entity states at the client with a snapshot.
	/*
	====================
	[EN] ClientApplySnapshot: patches client network entity states with a
	     snapshot received from the server.
	     @param clientNum [EN] local client slot index. [RU] индекс локального клиента.
	     @param sequence [EN] snapshot sequence number. [RU] номер последовательности снапшота.
	     @return [EN] true if applied. [RU] true, если применён.
	[RU] ClientApplySnapshot: патчит сетевые состояния сущностей на клиенте
	     снапшотом от сервера.
	====================
	*/
	virtual bool				ClientApplySnapshot( int clientNum, int sequence ) = 0;

	// Processes a reliable message from the server.
	/*
	====================
	[EN] ClientProcessReliableMessage: processes a reliable message received
	     from the server on a client.
	     @param clientNum [EN] local client slot index. [RU] индекс локального клиента.
	     @param msg [EN] reliable message payload. [RU] полезная нагрузка надёжного сообщения.
	[RU] ClientProcessReliableMessage: обрабатывает надёжное сообщение от
	     сервера на клиенте.
	====================
	*/
	virtual void				ClientProcessReliableMessage( int clientNum, const idBitMsg &msg ) = 0;

	// Runs prediction on entities at the client.
	/*
	====================
	[EN] ClientPrediction: runs client-side prediction for entities for one
	     frame using the local usercmds.
	     @param clientNum [EN] local client slot index. [RU] индекс локального клиента.
	     @param clientCmds [EN] local usercmd_t input array. [RU] массив ввода usercmd_t.
	     @param lastPredictFrame [EN] true on the last prediction repeat of the frame. [RU] true на последнем повторе предсказания кадра.
	     @return [EN] gameReturn_t results for the session. [RU] результаты gameReturn_t для сессии.
	[RU] ClientPrediction: выполняет клиентское предсказание сущностей на один
	     кадр по локальным usercmd.
	====================
	*/
	virtual gameReturn_t		ClientPrediction( int clientNum, const usercmd_t *clientCmds, bool lastPredictFrame ) = 0;

	// Used to manage divergent time-lines
	/*
	====================
	[EN] SelectTimeGroup: selects which divergent timeline group subsequent
	     time queries refer to (TIME_GROUP1 / TIME_GROUP2).
	     @param timeGroup [EN] time group id to activate. [RU] id временной группы для активации.
	[RU] SelectTimeGroup: выбирает группу расходящихся временных линий, к
	     которой относятся последующие запросы времени (TIME_GROUP1/2).
	====================
	*/
	virtual void				SelectTimeGroup( int timeGroup ) = 0;
	/*
	====================
	[EN] GetTimeGroupTime: returns the current game time of a time group.
	     @param timeGroup [EN] time group id (TIME_GROUP1/TIME_GROUP2). [RU] id временной группы (TIME_GROUP1/TIME_GROUP2).
	     @return [EN] game time for that group in milliseconds. [RU] игровое время группы в миллисекундах.
	[RU] GetTimeGroupTime: возвращает текущее игровое время временной группы.
	====================
	*/
	virtual int					GetTimeGroupTime( int timeGroup ) = 0;

	/*
	====================
	[EN] GetBestGameType: chooses the most appropriate game type for a map
	     and fills buf with it. Stock idGameLocal simply copies `gametype`
	     (truncated to MAX_STRING_CHARS).
	     @param map [EN] map name being started. [RU] имя запускаемой карты.
	     @param gametype [EN] requested game type string. [RU] запрошенный тип игры.
	     @param buf [EN] output buffer for the chosen game type (MAX_STRING_CHARS). [RU] выходной буфер выбранного типа игры (MAX_STRING_CHARS).
	[RU] GetBestGameType: выбирает наиболее подходящий тип игры для карты и
	     заполняет buf. В стоковом idGameLocal просто копирует `gametype`
	     (с обрезкой до MAX_STRING_CHARS).
	====================
	*/
	virtual void				GetBestGameType( const char* map, const char* gametype, char buf[ MAX_STRING_CHARS ] ) = 0;

	// Returns a summary of stats for a given client
	/*
	====================
	[EN] GetClientStats: fills data with a text stats summary for a client
	     (multiplayer scoreboard/status output).
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	     @param data [EN] output character buffer. [RU] выходной буфер символов.
	     @param len [EN] size of the data buffer in bytes. [RU] размер буфера data в байтах.
	[RU] GetClientStats: заполняет data текстовой сводкой статистики клиента
	     (таблица счёта/статус мультиплеера).
	====================
	*/
	virtual void				GetClientStats( int clientNum, char *data, const int len ) = 0;

	// Switch a player to a particular team
	/*
	====================
	[EN] SwitchTeam: moves a player to another team (-1 puts the player into
	     spectator mode in stock code).
	     @param clientNum [EN] client slot index. [RU] индекс слота клиента.
	     @param team [EN] target team id, or -1 for spectator. [RU] id целевой команды или -1 для наблюдателя.
	[RU] SwitchTeam: переводит игрока в другую команду (-1 в стоковом коде
	     переводит в режим наблюдателя).
	====================
	*/
	virtual void				SwitchTeam( int clientNum, int team ) = 0;

	/*
	====================
	[EN] DownloadRequest: checks whether a connecting client may download
	     missing pak files and fills urls with the download locations (empty
	     in stock idGameLocal implementation).
	     @param IP [EN] client IP address. [RU] IP-адрес клиента.
	     @param guid [EN] client GUID. [RU] GUID клиента.
	     @param paks [EN] requested pak list/checksums. [RU] запрошенный список/контрольные суммы pak-файлов.
	     @param urls [EN] output buffer receiving download URLs (MAX_STRING_CHARS). [RU] выходной буфер URL для скачивания (MAX_STRING_CHARS).
	     @return [EN] true if download is allowed. [RU] true, если скачивание разрешено.
	[RU] DownloadRequest: проверяет, можно ли клиенту скачать недостающие pak-
	     файлы, и заполняет urls адресами (в стоковом idGameLocal пусто).
	====================
	*/
	virtual bool				DownloadRequest( const char *IP, const char *guid, const char *paks, char urls[ MAX_STRING_CHARS ] ) = 0;

	/*
	====================
	[EN] GetMapLoadingGUI: returns the GUI name shown while a map loads
	     (empty in stock idGameLocal).
	     @param gui [EN] output buffer for the GUI name (MAX_STRING_CHARS). [RU] выходной буфер имени GUI (MAX_STRING_CHARS).
	[RU] GetMapLoadingGUI: возвращает имя GUI, показываемого при загрузке
	     карты (в стоковом idGameLocal пусто).
	====================
	*/
	virtual void				GetMapLoadingGUI( char gui[ MAX_STRING_CHARS ] ) = 0;
};

// [EN] game: global pointer to the active game implementation (idGameLocal), set by the game module and used throughout the engine/game code.
// [RU] game: глобальный указатель на активную реализацию игры (idGameLocal), выставляется модулем игры и используется по всему коду движка/игры.
extern idGame *					game;


/*
===============================================================================
[EN] Public game editing interface (original banner: "Public game interface
	 with methods for in-game editing.") - idGameEdit, refSound_t and particle
	 test enum are declared below.
[RU] Публичный интерфейс редактирования игры (исходный баннер: "Public game
	 interface with methods for in-game editing.") — ниже объявлены idGameEdit,
	 refSound_t и перечисление тестов частиц.
===============================================================================
*/
/*
===============================================================================

	Public game interface with methods for in-game editing.

===============================================================================
*/

/*
===============================================================================
[EN] refSound_t: sound parameters attached to an entity/render entity that
	 describe the sound emitter and shader to start (parse via
	 ParseSpawnArgsToRefSound). Filled from spawnargs, then used by idEntity to
	 allocate/update the real emitter in the sound world.
[RU] refSound_t: звуковые параметры сущности/render entity, описывающие
	 эмиттер и шейдер для запуска (заполняются ParseSpawnArgsToRefSound). Из
	 spawnargs они попадают в idEntity, который создаёт/обновляет реальный
	 эмиттер в звуковом мире.
===============================================================================
*/
typedef struct {
	// [EN] referenceSound: interface to the sound system emitter, allocated on demand with idSoundWorld::AllocSoundEmitter(). Original note: this is the interface to the sound system, created with idSoundWorld::AllocSoundEmitter() when needed.
	// [RU] referenceSound: интерфейс эмиттера звуковой системы, создаётся по необходимости через idSoundWorld::AllocSoundEmitter(). Исходный комментарий: this is the interface to the sound system, created with idSoundWorld::AllocSoundEmitter() when needed.
	idSoundEmitter *			referenceSound;	// this is the interface to the sound system, created
												// with idSoundWorld::AllocSoundEmitter() when needed
	// [EN] origin: world-space position (game units) of the sound source.
	// [RU] origin: мировое положение (игровые юниты) источника звука.
	idVec3						origin;
	// [EN] listenerId: listener id this sound is private to; SSF_PRIVATE_SOUND only plays when it equals the id passed to PlaceListener(), and spatialization is skipped for that listener. Original note: SSF_PRIVATE_SOUND only plays if == listenerId from PlaceListener, no spatialization will be performed if == listenerID.
	// [RU] listenerId: id слушателя, для которого звук приватный; SSF_PRIVATE_SOUND играет только если совпадает с id из PlaceListener(), и для этого слушателя звук не пространствуется. Исходный комментарий: SSF_PRIVATE_SOUND only plays if == listenerId from PlaceListener, no spatialization will be performed if == listenerID.
	int							listenerId;		// SSF_PRIVATE_SOUND only plays if == listenerId from PlaceListener
												// no spatialization will be performed if == listenerID
	// [EN] shader: sound shader (sound definition) selected by the entity spawnargs. Original note: this really shouldn't be here, it is a holdover from single channel behavior.
	// [RU] shader: звуковой шейдер (определение звука), выбранный по spawnargs сущности. Исходный комментарий: this really shouldn't be here, it is a holdover from single channel behavior.
	const idSoundShader *		shader;			// this really shouldn't be here, it is a holdover from single channel behavior
	// [EN] diversity: 0.0..1.0 value selecting which sample of a multi-sample sound shader is played (variation between entities). Original note: 0.0 to 1.0 value used to select which samples in a multi-sample list from the shader are used.
	// [RU] diversity: значение 0.0..1.0, выбирающее сэмпл из мультисэмплового звукового шейдера (вариативность между сущностями). Исходный комментарий: 0.0 to 1.0 value used to select which samples in a multi-sample list from the shader are used.
	float						diversity;		// 0.0 to 1.0 value used to select which
												// samples in a multi-sample list from the shader are used
	// [EN] waitfortrigger: if true the sound does not start at spawn time but waits for an explicit trigger/start. Original note: don't start it at spawn time.
	// [RU] waitfortrigger: если true, звук не стартует при спавне, а ждёт явного запуска/триггера. Исходный комментарий: don't start it at spawn time.
	bool						waitfortrigger;	// don't start it at spawn time
	// [EN] parms: per-emitter overrides for the sound shader (volume, sound flags, etc.). Original note: override volume, flags, etc.
	// [RU] parms: переопределения параметров звукового шейдера для эмиттера (громкость, флаги звука и т.п.). Исходный комментарий: override volume, flags, etc.
	soundShaderParms_t			parms;			// override volume, flags, etc
} refSound_t;

/*
===============================================================================
[EN] Particle test modes stored in cvar g_testParticle and consumed by the
	 particle editor / Projectile debug code:
	   TEST_PARTICLE_MODEL    = 0 - test particle as a standalone model;
	   TEST_PARTICLE_IMPACT       - impact particle test (checked in Projectile.cpp);
	   TEST_PARTICLE_MUZZLE       - muzzle particle test (particle editor);
	   TEST_PARTICLE_FLIGHT       - flying particle test (particle editor);
	   TEST_PARTICLE_SELECTED     - test particle on the selected model (editor
	                                sets g_testParticle to FLIGHT for it).
[RU] Режимы тестирования частиц, хранящиеся в cvar g_testParticle и
	 используемые редактором частиц / отладочным кодом Projectile:
	   TEST_PARTICLE_MODEL    = 0 - тест частиц как отдельной модели;
	   TEST_PARTICLE_IMPACT       - тест частиц попадания (проверяется в Projectile.cpp);
	   TEST_PARTICLE_MUZZLE       - тест частиц дульной вспышки (редактор частиц);
	   TEST_PARTICLE_FLIGHT       - тест летящих частиц (редактор частиц);
	   TEST_PARTICLE_SELECTED     - тест частиц на выбранной модели (редактор
	                                ставит g_testParticle в FLIGHT).
===============================================================================
*/
enum {
	TEST_PARTICLE_MODEL = 0,
	TEST_PARTICLE_IMPACT,
	TEST_PARTICLE_MUZZLE,
	TEST_PARTICLE_FLIGHT,
	TEST_PARTICLE_SELECTED
};

// [EN] Forward declaration of idEntity so idGameEdit can take/return entity pointers without including Entity.h.
// [RU] Предварительное объявление idEntity, чтобы idGameEdit мог принимать/возвращать указатели на сущности без включения Entity.h.
class idEntity;
// [EN] Forward declaration of idMD5Anim (MD5 skeletal animation data) used by the ANIM_* editing queries.
// [RU] Предварительное объявление idMD5Anim (данные скелетной анимации MD5) для запросов ANIM_* интерфейса редактирования.
class idMD5Anim;

// [EN] Translation of the original FIXME comment: the author notes this interface needs rework, but for now it cleanly separates the game/tools code.
// [RU] Перевод исходного комментария FIXME: автор отмечает, что интерфейс нужно переработать, но пока он удачно разделяет код игры и инструментов.
// FIXME: this interface needs to be reworked but it properly separates code for the time being
/*
===============================================================================
[EN] idGameEdit: editing API implemented by the game module and exposed to
	 tools (Radiant editor, particle/AF editors) and in-game editing through
	 the global `gameEdit` pointer. Methods are virtual but not pure; they
	 cover spawnarg-to-render-struct parsing, animation queries, articulated
	 figure (AF) editing, entity selection, entity spawning/introspection,
	 local player queries and direct .map file editing. Pointers/arrays are
	 borrowed unless stated otherwise.

[RU] idGameEdit: API редактирования, реализуемое модулем игры и доступное
	 инструментам (редактор Radiant, редакторы частиц/AF) и внутриигровой
	 правке через глобальный указатель `gameEdit`. Методы виртуальные, но не
	 чисто виртуальные; покрывают парсинг spawnargs в структуры рендера,
	 запросы анимации, редактирование артикулированных фигур (AF), выбор
	 сущностей, спавн/интроспекцию сущностей, данные локального игрока и
	 прямую правку файла .map. Указатели/массивы заимствуются, если не сказано иное.
===============================================================================
*/
class idGameEdit {
public:
	/*
	====================
	[EN] ~idGameEdit: virtual destructor (empty; the object is owned by the
	     game module, not by callers).
	[RU] ~idGameEdit: виртуальный деструктор (пустой; объектом владеет модуль
	     игры, а не вызывающий код).
	====================
	*/
	virtual						~idGameEdit( void ) {}

	// [EN] Translation of the original comment: the next three methods are the canonical idDict -> parameter parsers shared by the game and tools.
	// [RU] Перевод исходного комментария: следующие три метода — канонические парсеры idDict -> параметры, общие для игры и инструментов.
	// These are the canonical idDict to parameter parsing routines used by both the game and tools.
	/*
	====================
	[EN] ParseSpawnArgsToRenderLight: parses light spawnargs ("light_radius",
	     "texture", "_color", "shaderParms"...) from args into a renderLight_t.
	     @param args [EN] entity spawnargs/entityDef dictionary. [RU] словарь spawnargs/entityDef.
	     @param renderLight [EN] output light description filled from args. [RU] выходное описание света, заполняемое по args.
	[RU] ParseSpawnArgsToRenderLight: разбирает spawnargs света ("light_radius",
	     "texture", "_color", "shaderParms"...) из args в renderLight_t.
	====================
	*/
	virtual void				ParseSpawnArgsToRenderLight( const idDict *args, renderLight_t *renderLight );
	/*
	====================
	[EN] ParseSpawnArgsToRenderEntity: parses visual spawnargs ("model",
	     "_color", "skin", "shaderParm*", "gui"...) into a renderEntity_t.
	     @param args [EN] entity spawnargs/entityDef dictionary. [RU] словарь spawnargs/entityDef.
	     @param renderEntity [EN] output render entity description. [RU] выходное описание сущности рендера.
	[RU] ParseSpawnArgsToRenderEntity: разбирает визуальные spawnargs ("model",
	     "_color", "skin", "shaderParm*", "gui"...) в renderEntity_t.
	====================
	*/
	virtual void				ParseSpawnArgsToRenderEntity( const idDict *args, renderEntity_t *renderEntity );
	/*
	====================
	[EN] ParseSpawnArgsToRefSound: parses sound spawnargs ("s_shader",
	     "s_volume", "s_looping", "s_waitfortrigger"...) into a refSound_t.
	     @param args [EN] entity spawnargs/entityDef dictionary. [RU] словарь spawnargs/entityDef.
	     @param refSound [EN] output sound description. [RU] выходное описание звука.
	[RU] ParseSpawnArgsToRefSound: разбирает звуковые spawnargs ("s_shader",
	     "s_volume", "s_looping", "s_waitfortrigger"...) в refSound_t.
	====================
	*/
	virtual void				ParseSpawnArgsToRefSound( const idDict *args, refSound_t *refSound );

	// [EN] Translation of the original comment: the following ANIM_* methods query MD5 models/animations and build animation frames for tools that render skeleton models without a running game entity.
	// [RU] Перевод исходного комментария: следующие методы ANIM_* запрашивают модели/анимации MD5 и строят кадры анимации для инструментов, рисующих скелетные модели без игровой сущности.
	// Animation system calls for non-game based skeletal rendering.
	/*
	====================
	[EN] ANIM_GetModelFromEntityDef: loads and returns the render model named
	     by the "model" spawnarg of an entityDef classname.
	     @param classname [EN] entityDef class name (e.g. "monster_imp"). [RU] имя класса entityDef (например, "monster_imp").
	     @return [EN] render model pointer (cached/owned by renderModelManager) or NULL. [RU] указатель на модель рендера (во владении renderModelManager) или NULL.
	[RU] ANIM_GetModelFromEntityDef: загружает и возвращает модель рендера из
	     spawnarg "model" класса entityDef classname.
	====================
	*/
	virtual idRenderModel *		ANIM_GetModelFromEntityDef( const char *classname );
	/*
	====================
	[EN] ANIM_GetModelOffsetFromEntityDef: returns the "modelOffset" vector of
	     an entityDef classname.
	     @param classname [EN] entityDef class name. [RU] имя класса entityDef.
	     @return [EN] reference to the model offset vector (game units). [RU] ссылка на вектор смещения модели (игровые юниты).
	[RU] ANIM_GetModelOffsetFromEntityDef: возвращает вектор "modelOffset"
	     класса entityDef classname.
	====================
	*/
	virtual const idVec3 		&ANIM_GetModelOffsetFromEntityDef( const char *classname );
	/*
	====================
	[EN] ANIM_GetModelFromEntityDef: same as above but takes an already parsed
	     spawnarg dictionary args and returns its render model.
	     @param args [EN] entity spawnarg dictionary. [RU] словарь spawnargs сущности.
	     @return [EN] render model pointer or NULL. [RU] указатель на модель рендера или NULL.
	[RU] ANIM_GetModelFromEntityDef: то же, но принимает уже разобранный словарь
	     spawnargs args и возвращает его модель рендера.
	====================
	*/
	virtual idRenderModel *		ANIM_GetModelFromEntityDef( const idDict *args );
	/*
	====================
	[EN] ANIM_GetModelFromName: looks up/precaches a render model by resource
	     name.
	     @param modelName [EN] model file/decl name. [RU] имя файла/декларации модели.
	     @return [EN] render model pointer or NULL. [RU] указатель на модель рендера или NULL.
	[RU] ANIM_GetModelFromName: ищет/предзагружает модель рендера по имени.
	====================
	*/
	virtual idRenderModel *		ANIM_GetModelFromName( const char *modelName );
	/*
	====================
	[EN] ANIM_GetAnimFromEntityDef: loads the MD5 animation animname declared
	     in the "anim ..." spawnarg of entityDef classname.
	     @param classname [EN] entityDef class name. [RU] имя класса entityDef.
	     @param animname [EN] animation name inside that entityDef. [RU] имя анимации внутри entityDef.
	     @return [EN] animation declaration or NULL if not found. [RU] декларация анимации или NULL.
	[RU] ANIM_GetAnimFromEntityDef: загружает MD5-анимацию animname,
	     объявленную в spawnarg "anim ..." класса entityDef classname.
	====================
	*/
	virtual const idMD5Anim *	ANIM_GetAnimFromEntityDef( const char *classname, const char *animname );
	/*
	====================
	[EN] ANIM_GetNumAnimsFromEntityDef: counts "anim ..." entries in args.
	     @param args [EN] entity spawnarg dictionary. [RU] словарь spawnargs сущности.
	     @return [EN] number of animations declared on the entity. [RU] число объявленных анимаций.
	[RU] ANIM_GetNumAnimsFromEntityDef: считает записи "anim ..." в args.
	====================
	*/
	virtual int					ANIM_GetNumAnimsFromEntityDef( const idDict *args );
	/*
	====================
	[EN] ANIM_GetAnimNameFromEntityDef: returns the name of the animNum-th
	     animation declared in args.
	     @param args [EN] entity spawnarg dictionary. [RU] словарь spawnargs сущности.
	     @param animNum [EN] zero-based animation index. [RU] индекс анимации с нуля.
	     @return [EN] animation name string, or NULL/empty if out of range. [RU] имя анимации или NULL/пусто при выходе за пределы.
	[RU] ANIM_GetAnimNameFromEntityDef: возвращает имя анимации с номером
	     animNum из args.
	====================
	*/
	virtual const char *		ANIM_GetAnimNameFromEntityDef( const idDict *args, int animNum );
	/*
	====================
	[EN] ANIM_GetAnim: loads an MD5 animation directly by file/decl name.
	     @param fileName [EN] animation file/decl name. [RU] имя файла/декларации анимации.
	     @return [EN] animation declaration or NULL. [RU] декларация анимации или NULL.
	[RU] ANIM_GetAnim: загружает MD5-анимацию напрямую по имени файла/декларации.
	====================
	*/
	virtual const idMD5Anim *	ANIM_GetAnim( const char *fileName );
	/*
	====================
	[EN] ANIM_GetLength: returns the animation length reported by
	     idMD5Anim::Length() (animation frame units) for tool timeline setup.
	     @param anim [EN] animation declaration (may be NULL). [RU] декларация анимации (может быть NULL).
	     @return [EN] animation length, or 0 if anim is NULL. [RU] длина анимации или 0, если anim == NULL.
	[RU] ANIM_GetLength: возвращает длину анимации из idMD5Anim::Length()
	     (в кадрах анимации) для настройки таймлайна инструментов.
	====================
	*/
	virtual int					ANIM_GetLength( const idMD5Anim *anim );
	/*
	====================
	[EN] ANIM_GetNumFrames: returns the number of frames in anim.
	     @param anim [EN] animation declaration (may be NULL). [RU] декларация анимации (может быть NULL).
	     @return [EN] frame count, or 0 if anim is NULL. [RU] число кадров или 0, если anim == NULL.
	[RU] ANIM_GetNumFrames: возвращает число кадров в anim.
	====================
	*/
	virtual int					ANIM_GetNumFrames( const idMD5Anim *anim );
	/*
	====================
	[EN] ANIM_CreateAnimFrame: evaluates anim at time into an array of
	     numJoints joint matrices (frame) for model, optionally shifting by
	     offset and removing the origin offset (tools preview rendering).
	     @param model [EN] render model whose skeleton is animated. [RU] модель рендера, чей скелет анимируется.
	     @param anim [EN] MD5 animation to evaluate. [RU] оцениваемая MD5-анимация.
	     @param numJoints [EN] number of joints to write into frame. [RU] число суставов для записи в frame.
	     @param frame [EN] output array of numJoints joint matrices. [RU] выходной массив из numJoints матриц суставов.
	     @param time [EN] animation time in milliseconds. [RU] время анимации в миллисекундах.
	     @param offset [EN] extra translation added to the root (game units). [RU] дополнительный сдвиг корня (игровые юниты).
	     @param remove_origin_offset [EN] true to subtract the model's origin offset. [RU] true — вычесть смещение origin модели.
	[RU] ANIM_CreateAnimFrame: вычисляет anim на момент time в массив из
	     numJoints матриц суставов frame для model, при необходимости со
	     сдвигом offset и удалением смещения origin.
	====================
	*/
	virtual void				ANIM_CreateAnimFrame( const idRenderModel *model, const idMD5Anim *anim, int numJoints, idJointMat *frame, int time, const idVec3 &offset, bool remove_origin_offset );
	/*
	====================
	[EN] ANIM_CreateMeshForAnim: builds a temporary mesh (render model) of
	     model posed with animation animname (from classname entityDef) at
	     frame; remove_origin_offset strips the model origin for previews.
	     @param model [EN] base render model to pose. [RU] базовая модель рендера для позирования.
	     @param classname [EN] entityDef whose animation list is used. [RU] entityDef, из которого берётся список анимаций.
	     @param animname [EN] animation name to apply. [RU] имя применяемой анимации.
	     @param frame [EN] animation frame index. [RU] индекс кадра анимации.
	     @param remove_origin_offset [EN] true to remove the model origin offset. [RU] true — убрать смещение origin модели.
	     @return [EN] newly created posed render model (caller owns/frees it). [RU] новая поза-модель рендера (владелец/освобождение — вызывающий).
	[RU] ANIM_CreateMeshForAnim: строит временную меш-модель model в позе
	     анимации animname (из classname entityDef) на кадре frame;
	     remove_origin_offset убирает смещение origin для превью.
	====================
	*/
	virtual idRenderModel *		ANIM_CreateMeshForAnim( idRenderModel *model, const char *classname, const char *animname, int frame, bool remove_origin_offset );

	// [EN] Translation of the original comment: the next four AF_* methods are articulated-figure helpers used by the AF editor and Radiant.
	// [RU] Перевод исходного комментария: следующие четыре метода AF_* — помощники артикулированных фигур для редактора AF и Radiant.
	// Articulated Figure calls for AF editor and Radiant.
	/*
	====================
	[EN] AF_SpawnEntity: spawns a test articulated-figure entity described by
	     the AF declaration file fileName in the editing world (AF editor).
	     @param fileName [EN] AF declaration / entity file name. [RU] имя файла декларации AF / сущности.
	     @return [EN] true if the entity was spawned. [RU] true, если сущность создана.
	[RU] AF_SpawnEntity: создаёт тестовую сущность артикулированной фигуры по
	     файлу декларации AF fileName в мире редактирования (редактор AF).
	====================
	*/
	virtual bool				AF_SpawnEntity( const char *fileName );
	/*
	====================
	[EN] AF_UpdateEntities: tells the AF editor that the AF file fileName
	     changed so live entities using it reload/update their poses.
	     @param fileName [EN] changed AF file name. [RU] имя изменённого файла AF.
	[RU] AF_UpdateEntities: сообщает редактору AF, что файл AF fileName
	     изменился, чтобы живые сущности перечитали его и обновили позы.
	====================
	*/
	virtual void				AF_UpdateEntities( const char *fileName );
	/*
	====================
	[EN] AF_UndoChanges: discards uncommitted AF editor changes on the live
	     test entities (reloads original AF data).
	[RU] AF_UndoChanges: отменяет несохранённые изменения редактора AF на
	     живых тестовых сущностях (перечитывает исходные данные AF).
	====================
	*/
	virtual void				AF_UndoChanges( void );
	/*
	====================
	[EN] AF_CreateMesh: builds a render model (mesh) for the articulated
	     figure described by args, returning its origin/axis and whether a
	     saved pose was applied; used by Radiant to preview AF entities.
	     @param args [EN] AF entity spawnargs/entityDef. [RU] spawnargs/entityDef сущности AF.
	     @param meshOrigin [EN] output world origin of the created mesh. [RU] выходной мировой origin созданной меш-модели.
	     @param meshAxis [EN] output orientation matrix of the mesh. [RU] выходная матрица ориентации меш-модели.
	     @param poseIsSet [EN] output flag true if a stored pose was applied. [RU] выходной флаг: true, если применена сохранённая поза.
	     @return [EN] newly created render model (caller owns it) or NULL. [RU] новая модель рендера (во владении вызывающего) или NULL.
	[RU] AF_CreateMesh: строит модель рендера для артикулированной фигуры из
	     args, возвращая её origin/axis и признак применения сохранённой позы;
	     используется Radiant для превью AF-сущностей.
	====================
	*/
	virtual idRenderModel *		AF_CreateMesh( const idDict &args, idVec3 &meshOrigin, idMat3 &meshAxis, bool &poseIsSet );


	// [EN] Translation of the original comment "Entity selection.": the next three methods manage the currently selected (fl.selected) entities in the running game.
	// [RU] Перевод исходного комментария "Entity selection.": следующие три метода управляют выбранными (fl.selected) сущностями в запущенной игре.
	// Entity selection.
	/*
	====================
	[EN] ClearEntitySelection: clears fl.selected on all spawned entities.
	[RU] ClearEntitySelection: сбрасывает fl.selected у всех созданных сущностей.
	====================
	*/
	virtual void				ClearEntitySelection( void );
	/*
	====================
	[EN] GetSelectedEntities: fills list with up to max selected entity
	     pointers.
	     @param list [EN] output array receiving selected entity pointers. [RU] выходной массив указателей на выбранные сущности.
	     @param max [EN] maximum number of entries in list. [RU] максимальное число элементов в list.
	     @return [EN] number of selected entities written. [RU] число записанных выбранных сущностей.
	[RU] GetSelectedEntities: заполняет list указателями на выбранные сущности
	     (не более max).
	====================
	*/
	virtual int					GetSelectedEntities( idEntity *list[], int max );
	/*
	====================
	[EN] AddSelectedEntity: marks ent as selected (fl.selected = true).
	     @param ent [EN] entity to select. [RU] выбираемая сущность.
	[RU] AddSelectedEntity: помечает ent как выбранную (fl.selected = true).
	====================
	*/
	virtual void				AddSelectedEntity( idEntity *ent );

	// [EN] Translation of the original comment "Selection methods": the next method triggers all currently selected entities.
	// [RU] Перевод исходного комментария "Selection methods": следующий метод активирует все выбранные сущности.
	// Selection methods
	/*
	====================
	[EN] TriggerSelected: sends EV_Activate with the local player to every
	     entity whose fl.selected is set (editor "trigger selected" action).
	[RU] TriggerSelected: отправляет EV_Activate с локальным игроком каждой
	     сущности с fl.selected (действие редактора «активировать выбранные»).
	====================
	*/
	virtual void				TriggerSelected();

	// [EN] Translation of the original comment "Entity defs and spawning.": the next four methods resolve entityDefs, spawn entities and generate unique names.
	// [RU] Перевод исходного комментария "Entity defs and spawning.": следующие четыре метода ищут entityDef, создают сущности и генерируют уникальные имена.
	// Entity defs and spawning.
	/*
	====================
	[EN] FindEntityDefDict: looks up an entityDef dictionary by class name;
	     when makeDefault is true it may synthesize a default dictionary if
	     none exists.
	     @param name [EN] entityDef name. [RU] имя entityDef.
	     @param makeDefault [EN] true to fall back to a minimal default dict. [RU] true — вернуть минимальный словарь по умолчанию.
	     @return [EN] pointer to the entityDef dict, or NULL. [RU] указатель на словарь entityDef или NULL.
	[RU] FindEntityDefDict: ищет словарь entityDef по имени класса; при
	     makeDefault = true может синтезировать словарь по умолчанию.
	====================
	*/
	virtual const idDict *		FindEntityDefDict( const char *name, bool makeDefault = true ) const;
	/*
	====================
	[EN] SpawnEntityDef: spawns an entity from args (which must contain
	     "classname") and writes its pointer to *ent.
	     @param args [EN] spawnarg dictionary including classname. [RU] словарь spawnargs, включая classname.
	     @param ent [EN] output pointer receiving the spawned entity (may be NULL). [RU] выходной указатель на созданную сущность (может быть NULL).
	[RU] SpawnEntityDef: создаёт сущность по args (должен быть "classname") и
	     записывает её указатель в *ent.
	====================
	*/
	virtual void				SpawnEntityDef( const idDict &args, idEntity **ent );
	/*
	====================
	[EN] FindEntity: finds a spawned entity by its map name.
	     @param name [EN] entity name string. [RU] имя сущности.
	     @return [EN] entity pointer or NULL if not found. [RU] указатель на сущность или NULL.
	[RU] FindEntity: находит созданную сущность по имени на карте.
	====================
	*/
	virtual idEntity *			FindEntity( const char *name ) const;
	/*
	====================
	[EN] GetUniqueEntityName: generates a unique name "<classname>_<id>" not
	     used by any spawned entity (uses a static buffer, so copy the result
	     before the next call).
	     @param classname [EN] class name prefix. [RU] префикс имени класса.
	     @return [EN] pointer to a static buffer with the unique name. [RU] указатель на статический буфер с уникальным именем.
	[RU] GetUniqueEntityName: генерирует уникальное имя "<classname>_<id>", не
	     занятое созданными сущностями (статический буфер — скопируйте результат
	     до следующего вызова).
	====================
	*/
	virtual const char *		GetUniqueEntityName( const char *classname ) const;

	// [EN] Translation of the original comment "Entity methods.": the next thirteen methods get/set entity transforms, spawnargs, visuals, model, sound and delete entities.
	// [RU] Перевод исходного комментария "Entity methods.": следующие тринадцать методов читают/меняют трансформации сущностей, spawnargs, визуал, модель, звук и удаляют сущности.
	// Entity methods.
	/*
	====================
	[EN] EntityGetOrigin: outputs the entity's current world-space origin.
	     @param ent [EN] entity to query. [RU] опрашиваемая сущность.
	     @param org [EN] output origin vector in game units. [RU] выходной вектор origin в игровых юнитах.
	[RU] EntityGetOrigin: выдаёт текущий мировой origin сущности.
	====================
	*/
	virtual void				EntityGetOrigin( idEntity *ent, idVec3 &org ) const;
	/*
	====================
	[EN] EntityGetAxis: outputs the entity's current orientation matrix.
	     @param ent [EN] entity to query. [RU] опрашиваемая сущность.
	     @param axis [EN] output orientation matrix. [RU] выходная матрица ориентации.
	[RU] EntityGetAxis: выдаёт текущую матрицу ориентации сущности.
	====================
	*/
	virtual void				EntityGetAxis( idEntity *ent, idMat3 &axis ) const;
	/*
	====================
	[EN] EntitySetOrigin: moves the entity's physics origin to org.
	     @param ent [EN] entity to move. [RU] перемещаемая сущность.
	     @param org [EN] new world-space origin in game units. [RU] новый мировой origin в игровых юнитах.
	[RU] EntitySetOrigin: переносит физический origin сущности в org.
	====================
	*/
	virtual void				EntitySetOrigin( idEntity *ent, const idVec3 &org );
	/*
	====================
	[EN] EntitySetAxis: sets the entity's physics axis (rotation).
	     @param ent [EN] entity to rotate. [RU] поворачиваемая сущность.
	     @param axis [EN] new orientation matrix. [RU] новая матрица ориентации.
	[RU] EntitySetAxis: задаёт физическую ось (поворот) сущности.
	====================
	*/
	virtual void				EntitySetAxis( idEntity *ent, const idMat3 &axis );
	/*
	====================
	[EN] EntityTranslate: translates the entity by the delta vector org.
	     @param ent [EN] entity to move. [RU] перемещаемая сущность.
	     @param org [EN] translation delta in game units. [RU] вектор сдвига в игровых юнитах.
	[RU] EntityTranslate: сдвигает сущность на вектор org.
	====================
	*/
	virtual void				EntityTranslate( idEntity *ent, const idVec3 &org );
	/*
	====================
	[EN] EntityGetSpawnArgs: returns the entity's live spawnarg dictionary.
	     @param ent [EN] entity to query. [RU] опрашиваемая сущность.
	     @return [EN] pointer to ent->spawnArgs (internal storage; do not delete). [RU] указатель на ent->spawnArgs (внутренние данные; не удалять).
	[RU] EntityGetSpawnArgs: возвращает живой словарь spawnargs сущности.
	====================
	*/
	virtual const idDict *		EntityGetSpawnArgs( idEntity *ent ) const;
	/*
	====================
	[EN] EntityUpdateChangeableSpawnArgs: asks the entity to refresh fields
	     that may change at runtime from dict (e.g. light color/model).
	     @param ent [EN] entity to update. [RU] обновляемая сущность.
	     @param dict [EN] dictionary with new values. [RU] словарь с новыми значениями.
	[RU] EntityUpdateChangeableSpawnArgs: просит сущность обновить поля,
	     которые могут меняться во время игры, по dict (например, цвет/модель).
	====================
	*/
	virtual void				EntityUpdateChangeableSpawnArgs( idEntity *ent, const idDict *dict );
	/*
	====================
	[EN] EntityChangeSpawnArgs: copies key/values from newArgs into the
	     entity's spawnArgs (empty values delete the key).
	     @param ent [EN] entity whose spawnargs change. [RU] сущность, чьи spawnargs меняются.
	     @param newArgs [EN] dictionary with keys to set or clear. [RU] словарь ключей для установки или очистки.
	[RU] EntityChangeSpawnArgs: копирует пары ключ/значение из newArgs в
	     spawnArgs сущности (пустое значение удаляет ключ).
	====================
	*/
	virtual void				EntityChangeSpawnArgs( idEntity *ent, const idDict *newArgs );
	/*
	====================
	[EN] EntityUpdateVisuals: makes the entity recompute its render entity
	     (bounds, model, shader parms) after edits.
	     @param ent [EN] entity to refresh. [RU] обновляемая сущность.
	[RU] EntityUpdateVisuals: заставляет сущность пересчитать render entity
	     (границы, модель, параметры шейдера) после правок.
	====================
	*/
	virtual void				EntityUpdateVisuals( idEntity *ent );
	/*
	====================
	[EN] EntitySetModel: changes the entity's visual model to val.
	     @param ent [EN] entity to edit. [RU] редактируемая сущность.
	     @param val [EN] new model name. [RU] имя новой модели.
	[RU] EntitySetModel: меняет визуальную модель сущности на val.
	====================
	*/
	virtual void				EntitySetModel( idEntity *ent, const char *val );
	/*
	====================
	[EN] EntityStopSound: stops the entity's currently playing sound.
	     @param ent [EN] entity whose sound is stopped. [RU] сущность, чей звук остановить.
	[RU] EntityStopSound: останавливает текущий звук сущности.
	====================
	*/
	virtual void				EntityStopSound( idEntity *ent );
	/*
	====================
	[EN] EntityDelete: removes/deletes the given entity from the game.
	     @param ent [EN] entity to delete. [RU] удаляемая сущность.
	[RU] EntityDelete: удаляет указанную сущность из игры.
	====================
	*/
	virtual void				EntityDelete( idEntity *ent );
	/*
	====================
	[EN] EntitySetColor: sets the entity's RGB color tint (_color).
	     @param ent [EN] entity to recolor. [RU] перекрашиваемая сущность.
	     @param color [EN] RGB color components (0..1). [RU] компоненты цвета RGB (0..1).
	[RU] EntitySetColor: задаёт цветовой оттенок RGB сущности (_color).
	====================
	*/
	virtual void				EntitySetColor( idEntity *ent, const idVec3 color );

	// [EN] Translation of the original comment "Player methods.": the next five methods query the local player entity (validity, transform, view angles, eye position).
	// [RU] Перевод исходного комментария "Player methods.": следующие пять методов опрашивают сущность локального игрока (наличие, трансформацию, углы обзора, позицию глаз).
	// Player methods.
	/*
	====================
	[EN] PlayerIsValid: checks whether a local player entity currently exists.
	     @return [EN] true if local player is available. [RU] true, если локальный игрок есть.
	[RU] PlayerIsValid: проверяет, существует ли сейчас сущность локального игрока.
	====================
	*/
	virtual bool				PlayerIsValid() const;
	/*
	====================
	[EN] PlayerGetOrigin: outputs the local player's world origin.
	     @param org [EN] output position in game units. [RU] выходная позиция в игровых юнитах.
	[RU] PlayerGetOrigin: выдаёт мировой origin локального игрока.
	====================
	*/
	virtual void				PlayerGetOrigin( idVec3 &org ) const;
	/*
	====================
	[EN] PlayerGetAxis: outputs the local player's orientation matrix.
	     @param axis [EN] output orientation matrix. [RU] выходная матрица ориентации.
	[RU] PlayerGetAxis: выдаёт матрицу ориентации локального игрока.
	====================
	*/
	virtual void				PlayerGetAxis( idMat3 &axis ) const;
	/*
	====================
	[EN] PlayerGetViewAngles: outputs the local player's view angles
	     (pitch, yaw, roll in degrees).
	     @param angles [EN] output view angles (degrees). [RU] выходные углы обзора (градусы).
	[RU] PlayerGetViewAngles: выдаёт углы обзора локального игрока
	     (pitch, yaw, roll в градусах).
	====================
	*/
	virtual void				PlayerGetViewAngles( idAngles &angles ) const;
	/*
	====================
	[EN] PlayerGetEyePosition: outputs the world-space eye position of the
	     local player.
	     @param org [EN] output eye position in game units. [RU] выходная позиция глаз в игровых юнитах.
	[RU] PlayerGetEyePosition: выдаёт мировую позицию глаз локального игрока.
	====================
	*/
	virtual void				PlayerGetEyePosition( idVec3 &org ) const;

	// [EN] Translation of the original comment "In game map editing support.": the next methods read/modify the idMapFile of the current level directly from in-game editing or Radiant.
	// [RU] Перевод исходного комментария "In game map editing support.": следующие методы читают/изменяют idMapFile текущего уровня напрямую из внутриигровой правки или Radiant.
	// In game map editing support.
	/*
	====================
	[EN] MapGetEntityDict: returns the map-file epairs dictionary of the
	     entity with map name `name`.
	     @param name [EN] map entity name (key "name"). [RU] имя сущности карты (ключ "name").
	     @return [EN] pointer to map entity dict or NULL. [RU] указатель на словарь сущности карты или NULL.
	[RU] MapGetEntityDict: возвращает словарь epairs сущности карты с именем `name`.
	====================
	*/
	virtual const idDict *		MapGetEntityDict( const char *name ) const;
	/*
	====================
	[EN] MapSave: saves the current map .map file; when path is NULL the
	     original map path is used.
	     @param path [EN] optional output file path, or NULL for the level's own map file. [RU] необязательный путь файла или NULL для файла карты уровня.
	[RU] MapSave: сохраняет текущий файл карты .map; при path == NULL
	     используется исходный путь карты.
	====================
	*/
	virtual void				MapSave( const char *path = NULL ) const;
	/*
	====================
	[EN] MapSetEntityKeyVal: sets key=val in the map-file dictionary of the
	     entity named `name`.
	     @param name [EN] map entity name. [RU] имя сущности карты.
	     @param key [EN] spawnarg key to set. [RU] ключ spawnarg.
	     @param val [EN] new value. [RU] новое значение.
	[RU] MapSetEntityKeyVal: ставит key=val в словарь сущности карты `name`.
	====================
	*/
	virtual void				MapSetEntityKeyVal( const char *name, const char *key, const char *val ) const ;
	/*
	====================
	[EN] MapCopyDictToEntity: copies all key/values from dict into the
	     map-file entity named `name`.
	     @param name [EN] map entity name. [RU] имя сущности карты.
	     @param dict [EN] dictionary to copy from. [RU] копируемый словарь.
	[RU] MapCopyDictToEntity: копирует все пары ключ/значение из dict в
	     сущность карты `name`.
	====================
	*/
	virtual void				MapCopyDictToEntity( const char *name, const idDict *dict ) const;
	/*
	====================
	[EN] MapGetUniqueMatchingKeyVals: collects non-empty values of spawnarg
	     `key` from map entities into list (in stock code duplicates are not
	     actually filtered despite the name).
	     @param key [EN] spawnarg key to read from each map entity. [RU] ключ spawnarg, читаемый у каждой сущности карты.
	     @param list [EN] output array receiving value string pointers (borrowed from map data). [RU] выходной массив строковых указателей (заимствованы из данных карты).
	     @param max [EN] capacity of list. [RU] вместимость list.
	     @return [EN] number of values written. [RU] число записанных значений.
	[RU] MapGetUniqueMatchingKeyVals: собирает непустые значения spawnarg `key`
	     из сущностей карты в list (в стоковом коде дубликаты не фильтруются,
	     несмотря на имя).
	====================
	*/
	virtual int					MapGetUniqueMatchingKeyVals( const char *key, const char *list[], const int max ) const;
	/*
	====================
	[EN] MapAddEntity: appends a new entity with the given spawnarg dict to
	     the in-memory map file.
	     @param dict [EN] spawnargs of the new map entity. [RU] spawnargs новой сущности карты.
	[RU] MapAddEntity: добавляет новую сущность с указанным словарём spawnargs
	     в файл карты в памяти.
	====================
	*/
	virtual void				MapAddEntity( const idDict *dict ) const;
	/*
	====================
	[EN] MapGetEntitiesMatchingClassWithString: gathers names of map entities
	     whose "classname" equals classname; when match is non-empty, the stock
	     code additionally requires the entity's "soundgroup" key to equal
	     match (hardcoded original behavior).
	     @param classname [EN] classname to match. [RU] искомый classname.
	     @param match [EN] optional required "soundgroup" value (NULL/empty = ignore). [RU] необязательное значение "soundgroup" (NULL/пусто — не проверять).
	     @param list [EN] output array receiving entity name pointers. [RU] выходной массив указателей на имена сущностей.
	     @param max [EN] capacity of list. [RU] вместимость list.
	     @return [EN] number of names written. [RU] число записанных имён.
	[RU] MapGetEntitiesMatchingClassWithString: собирает имена сущностей карты
	     с "classname" == classname; при непустом match стоковый код дополнительно
	     требует совпадения ключа "soundgroup" с match (оригинальная особенность).
	====================
	*/
	virtual int					MapGetEntitiesMatchingClassWithString( const char *classname, const char *match, const char *list[], const int max ) const;
	/*
	====================
	[EN] MapRemoveEntity: removes the map entity named `name` from the
	     in-memory map file.
	     @param name [EN] name of the map entity to delete. [RU] имя удаляемой сущности карты.
	[RU] MapRemoveEntity: удаляет сущность карты `name` из файла карты в памяти.
	====================
	*/
	virtual void				MapRemoveEntity( const char *name ) const;
	/*
	====================
	[EN] MapEntityTranslate: adds vector v to the "origin" key of the map
	     entity named `name`.
	     @param name [EN] map entity name. [RU] имя сущности карты.
	     @param v [EN] translation delta in game units. [RU] сдвиг в игровых юнитах.
	[RU] MapEntityTranslate: прибавляет вектор v к ключу "origin" сущности
	     карты `name`.
	====================
	*/
	virtual void				MapEntityTranslate( const char *name, const idVec3 &v ) const;

};

// [EN] gameEdit: global pointer to the game's idGameEdit implementation, used by Radiant/tools and in-game editing; set up by the game module.
// [RU] gameEdit: глобальный указатель на реализацию idGameEdit от игры, используется Radiant/инструментами и внутриигровой правкой; выставляется модулем игры.
extern idGameEdit *				gameEdit;


/*
===============================================================================
[EN] Game API handshake (original banner "Game API."): version constant and
	 the import/export tables exchanged by the engine and the game module's
	 exported C function GetGameAPI().
[RU] Рукопожатие Game API (исходный баннер "Game API."): константа версии и
	 таблицы импорта/экспорта, которыми обмениваются движок и экспортируемая
	 C-функция GetGameAPI() модуля игры.
===============================================================================
*/
/*
===============================================================================

	Game API.

===============================================================================
*/

// [EN] GAME_API_VERSION: version of the game<->engine ABI/data layout (8); the engine rejects a game module whose import/export version does not match.
// [RU] GAME_API_VERSION: версия ABI/раскладки данных игра<->движок (8); движок отвергает модуль игры с несовпадающей версией.
const int GAME_API_VERSION		= 8;

/*
===============================================================================
[EN] gameImport_t: table of engine service pointers passed INTO the game
	 module by the engine when GetGameAPI(import) is called. The module stores
	 these pointers (sys, common, cvarSystem, ...) and uses them instead of
	 linking to the engine directly.
[RU] gameImport_t: таблица указателей на сервисы движка, передаваемая В модуль
	 игры движком при вызове GetGameAPI(import). Модуль сохраняет эти указатели
	 (sys, common, cvarSystem, ...) и использует их вместо прямой линковки.
===============================================================================
*/
typedef struct {

	// [EN] version: API version expected by the engine (must equal GAME_API_VERSION). Original note: API version.
	// [RU] version: версия API, ожидаемая движком (должна равняться GAME_API_VERSION). Исходный комментарий: API version.
	int							version;				// API version
	// [EN] sys: non-portable system services (timers, clipboard, OS dialogs). Original note: non-portable system services.
	// [RU] sys: непортируемые системные сервисы (таймеры, буфер обмена, диалоги ОС). Исходный комментарий: non-portable system services.
	idSys *						sys;					// non-portable system services
	// [EN] common: core engine services (error/warning printing, frame loop flags, quit). Original note: common.
	// [RU] common: основные сервисы движка (вывод ошибок/предупреждений, флаги цикла кадров, выход). Исходный комментарий: common.
	idCommon *					common;					// common
	// [EN] cmdSystem: console command registration/execution system. Original note: console command system.
	// [RU] cmdSystem: система регистрации/выполнения консольных команд. Исходный комментарий: console command system.
	idCmdSystem *				cmdSystem;				// console command system
	// [EN] cvarSystem: console variable (cvar) registry and lookup. Original note: console variable system.
	// [RU] cvarSystem: реестр и поиск консольных переменных (cvar). Исходный комментарий: console variable system.
	idCVarSystem *				cvarSystem;				// console variable system
	// [EN] fileSystem: virtual filesystem reading from pak archives and loose files. Original note: file system.
	// [RU] fileSystem: виртуальная файловая система (pak-архивы и отдельные файлы). Исходный комментарий: file system.
	idFileSystem *				fileSystem;				// file system
	// [EN] networkSystem: low-level network transport used by multiplayer code. Original note: network system.
	// [RU] networkSystem: низкоуровневый транспорт сети для мультиплеера. Исходный комментарий: network system.
	idNetworkSystem *			networkSystem;			// network system
	// [EN] renderSystem: backend renderer/window management (render world, device). Original note: render system.
	// [RU] renderSystem: серверный рендерер/управление окном (render world, устройство). Исходный комментарий: render system.
	idRenderSystem *			renderSystem;			// render system
	// [EN] soundSystem: audio output system (mixing, hardware voice allocation). Original note: sound system.
	// [RU] soundSystem: система звукового вывода (микширование, голоса). Исходный комментарий: sound system.
	idSoundSystem *				soundSystem;			// sound system
	// [EN] renderModelManager: cache/loader of render models (MD5, ASE, particles...). Original note: render model manager.
	// [RU] renderModelManager: кэш/загрузчик моделей рендера (MD5, ASE, частицы...). Исходный комментарий: render model manager.
	idRenderModelManager *		renderModelManager;		// render model manager
	// [EN] uiManager: GUI (idUserInterface) creation and caching. Original note: user interface manager.
	// [RU] uiManager: создание и кэширование GUI (idUserInterface). Исходный комментарий: user interface manager.
	idUserInterfaceManager *	uiManager;				// user interface manager
	// [EN] declManager: declaration manager for materials, models, skins, particles, etc. Original note: declaration manager.
	// [RU] declManager: менеджер деклараций материалов, моделей, скинов, частиц и т.п. Исходный комментарий: declaration manager.
	idDeclManager *				declManager;			// declaration manager
	// [EN] AASFileManager: loader/cache of AAS navigation files used by AI pathfinding. Original note: AAS file manager.
	// [RU] AASFileManager: загрузчик/кэш навигационных AAS-файлов для поиска пути ИИ. Исходный комментарий: AAS file manager.
	idAASFileManager *			AASFileManager;			// AAS file manager
	// [EN] collisionModelManager: collision model (.cm) loading and trace/clip queries. Original note: collision model manager.
	// [RU] collisionModelManager: загрузка коллизионных моделей (.cm) и запросы трассировки/клиппинга. Исходный комментарий: collision model manager.
	idCollisionModelManager *	collisionModelManager;	// collision model manager

} gameImport_t;

/*
===============================================================================
[EN] gameExport_t: table returned by the game module from GetGameAPI(): the
	 API version plus pointers to the idGame and idGameEdit implementations.
[RU] gameExport_t: таблица, возвращаемая модулем игры из GetGameAPI(): версия
	 API и указатели на реализации idGame и idGameEdit.
===============================================================================
*/
typedef struct {

	// [EN] version: API version filled in by the game module (must match GAME_API_VERSION). Original note: API version.
	// [RU] version: версия API, заполняемая модулем игры (должна совпадать с GAME_API_VERSION). Исходный комментарий: API version.
	int							version;				// API version
	// [EN] game: pointer to the game module's idGame implementation used by the session. Original note: interface to run the game.
	// [RU] game: указатель на реализацию idGame модуля игры, используемую сессией. Исходный комментарий: interface to run the game.
	idGame *					game;					// interface to run the game
	// [EN] gameEdit: pointer to the game module's idGameEdit editing interface. Original note: interface for in-game editing.
	// [RU] gameEdit: указатель на интерфейс редактирования idGameEdit модуля игры. Исходный комментарий: interface for in-game editing.
	idGameEdit *				gameEdit;				// interface for in-game editing

} gameExport_t;

/*
===============================================================================
[EN] extern "C" block: undecorated C names for dynamic loading of the game
	 module (GetGameAPI must be findable by name via the OS loader).
[RU] Блок extern "C": неискажённые C-имена для динамической загрузки модуля
	 игры (GetGameAPI должен находиться загрузчиком ОС по имени).
===============================================================================
*/
extern "C" {
/*
===============================================================================
[EN] GetGameAPI_t: function-pointer type of the game module's exported
	 DLL entry point. The engine calls GetGameAPI(&importTable) and receives a
	 pointer to gameExport_t (or NULL on failure/version mismatch).
	 @param import [EN] pointer to the engine service table passed into the game module. [RU] указатель на таблицу сервисов движка, передаваемую в модуль игры.
	 @return [EN] pointer to the game module's export table. [RU] указатель на таблицу экспорта модуля игры.
[RU] GetGameAPI_t: тип указателя на экспортируемую точку входа DLL модуля
	 игры. Движок вызывает GetGameAPI(&importTable) и получает указатель на
	 gameExport_t (или NULL при ошибке/несовпадении версии).
===============================================================================
*/
typedef gameExport_t * (*GetGameAPI_t)( gameImport_t *import );
}

#endif /* !__GAME_H__ */
