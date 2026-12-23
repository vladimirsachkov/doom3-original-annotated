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
[EN] File overview (MultiplayerGame.h): rules, state machine, HUD/scoreboard,
     chat, voting, warmup/countdown/sudden-death, tournament/team scoring and
     network synchronization for DOOM multiplayer. It runs on clients/server
     and directly controls match flow, scores, respawns, votes and what players
     see on the multiplayer HUD.
[RU] Обзор файла (MultiplayerGame.h): правила, автомат состояний, HUD/таблица
     счёта, чат, голосования, разминка/отсчёт/внезапная смерть, турнирный/командный
     счёт и сетевая синхронизация мультиплеера DOOM. Работает на клиентах/сервере
     и управляет ходом матча, очками, респавнами, голосованиями и мультиплеерным HUD.
=============================================================================
*/
#ifndef __MULTIPLAYERGAME_H__
#define	__MULTIPLAYERGAME_H__

/*
===============================================================================

	Basic DOOM multiplayer

===============================================================================
*/

// [EN] Forward declaration: idPlayer is the player entity managed by multiplayer rules. / [RU] Предварительное объявление: idPlayer — сущность игрока, управляемая правилами мультиплеера.
class idPlayer;

/* [EN] gameType_t: supported multiplayer modes — GAME_SP (single player), GAME_DM (deathmatch), GAME_TOURNEY (1v1 tournament), GAME_TDM (team deathmatch), GAME_LASTMAN (last man standing). Determines scoring/rules/UI. [RU] gameType_t: режимы игры — GAME_SP (одиночная), GAME_DM (deathmatch), GAME_TOURNEY (турнир 1×1), GAME_TDM (командный deathmatch), GAME_LASTMAN (последний выживший). Определяет очки/правила/UI. */
typedef enum {
	GAME_SP,
	GAME_DM,
	GAME_TOURNEY,
	GAME_TDM,
	GAME_LASTMAN
} gameType_t;

/* [EN] playerVote_t: player's vote on active vote — NONE, NO, YES, WAIT (allowed to vote later). Used for vote counting/UI. [RU] playerVote_t: голос игрока — NONE, NO, YES, WAIT (можно голосовать позже). Для подсчёта голосов/UI. */
typedef enum {
		PLAYER_VOTE_NONE,
		PLAYER_VOTE_NO,
		PLAYER_VOTE_YES,
		PLAYER_VOTE_WAIT	// mark a player allowed to vote
} playerVote_t;

/* [EN] mpPlayerState_s / mpPlayerState_t: per-client multiplayer state: ping, personal/team frags, wins, current vote, scoreboard visibility and whether player is in game. [RU] mpPlayerState_s / mpPlayerState_t: состояние клиента в мультиплеере: пинг, личные/командные фраги, победы, текущий голос, видимость таблицы и признак участия в игре. */
typedef struct mpPlayerState_s {
	// [EN] Player's network latency in ms; shown on scoreboard. / [RU] Сетевой пинг игрока в мс; показывается в таблице счёта.
	int				ping;			// player ping
	// [EN] Personal frag/kill count in current match. / [RU] Личное число фрагов/убийств в текущем матче.
	int				fragCount;		// kills
	// [EN] Frag count for this player's team (TDM). / [RU] Число фрагов команды игрока (TDM).
	int				teamFragCount;	// team kills
	// [EN] Number of match wins recorded for this client. / [RU] Число побед клиента в матчах.
	int				wins;			// wins
	// [EN] This player's current vote (none/no/yes/wait). / [RU] Текущий голос игрока (none/no/yes/wait).
	playerVote_t	vote;			// player's vote
	// [EN] True while player holds scoreboard button/UI should show scoreboard. / [RU] true, пока игрок держит кнопку/интерфейс таблицы счёта должен её показывать.
	bool			scoreBoardUp;	// toggle based on player scoreboard button, used to activate de-activate the scoreboard gui
	// [EN] True if player is currently an active player in the match (not spectator/disconnected). / [RU] true если игрок сейчас активен в матче (не наблюдатель/отключён).
	bool			ingame;
} mpPlayerState_t;

// [EN] Number of short chat notification lines displayed/faded. / [RU] Число строк кратких уведомлений чата.
const int NUM_CHAT_NOTIFY	= 5;
// [EN] Chat line fade duration in ms (400). / [RU] Длительность затухания строки чата в мс (400).
const int CHAT_FADE_TIME	= 400;
// [EN] Delay ms after reaching frag limit before ending match (2000). / [RU] Задержка в мс после достижения лимита фрагов до конца матча (2000).
const int FRAGLIMIT_DELAY	= 2000;

// [EN] Minimum allowed frag count value displayed/stored (-100). / [RU] Минимально допустимое значение фрагов (-100).
const int MP_PLAYER_MINFRAGS = -100;
// [EN] Maximum allowed frag count value (100). / [RU] Максимально допустимое значение фрагов (100).
const int MP_PLAYER_MAXFRAGS = 100;
// [EN] Maximum allowed wins value (100). / [RU] Максимально допустимое число побед (100).
const int MP_PLAYER_MAXWINS	= 100;
// [EN] Maximum allowed ping clamp (999 ms). / [RU] Максимальное ограничение пинга (999 мс).
const int MP_PLAYER_MAXPING	= 999;

/* [EN] mpChatLine_s / mpChatLine_t: one fading chat/notification line (text + fade timer). [RU] mpChatLine_s / mpChatLine_t: одна затухающая строка чата/уведомления (текст + таймер затухания). */
typedef struct mpChatLine_s {
	// [EN] Text of the chat line. / [RU] Текст строки чата.
	idStr			line;
	// [EN] Fade counter: starts high, decreases to 0 when line is removed. / [RU] Счётчик затухания: стартует сверху, уменьшается до 0 при удалении.
	short			fade;			// starts high and decreases, line is removed once reached 0
} mpChatLine_t;

/* [EN] snd_evt_t: multiplayer global sound events — YOUWIN, YOULOSE, FIGHT, VOTE, VOTE_PASSED, VOTE_FAILED, THREE/TWO/ONE countdown, SUDDENDEATH; SND_COUNT is count. [RU] snd_evt_t: глобальные звуки мультиплеера — победа/поражение, бой, голосование/итоги, отсчёт 3/2/1, внезапная смерть; SND_COUNT — число. */
typedef enum {
	SND_YOUWIN = 0,
	SND_YOULOSE,
	SND_FIGHT,
	SND_VOTE,
	SND_VOTE_PASSED,
	SND_VOTE_FAILED,
	SND_THREE,
	SND_TWO,
	SND_ONE,
	SND_SUDDENDEATH,
	SND_COUNT
} snd_evt_t;

/*
====================
idMultiplayerGame
[EN] Multiplayer match controller: owns game state (inactive/warmup/countdown/
     gameon/sudden death/review), per-client states, vote system, chat, GUIs
     (scoreboard/main/msg mode), ranking, timers, respawns, team scores and
     snapshot sync. It defines multiplayer rules and what players see in matches.
[RU] Контроллер мультиплеерного матча: владеет состоянием игры (неактивна/разминка/
     отсчёт/игра/внезапная смерть/обзор), состояниями клиентов, голосованиями, чатом,
     GUI (таблица/меню/режим сообщений), рейтингом, таймерами, респавнами, командным
     счётом и синхронизацией снапшотов. Определяет правила мультиплеера и HUD игроков.
====================
*/
class idMultiplayerGame {
public:

	// [EN] Constructor: initializes multiplayer controller state before first Reset/use. / [RU] Конструктор: инициализирует состояние контроллера мультиплеера до Reset/использования.
					idMultiplayerGame();

	// [EN] Shutdown: frees multiplayer GUIs/lists and resets controller when leaving multiplayer. / [RU] Shutdown: освобождает GUI/списки мультиплеера и сбрасывает контроллер при выходе из сети.
	void			Shutdown( void );

	// resets everything and prepares for a match
	// [EN] Reset: resets all match state, scores, votes, timers, GUIs and prepares for a new match. / [RU] Reset: сбрасывает всё состояние матча, очки, голосования, таймеры, GUI и готовит новый матч.
	void			Reset( void );

	// setup local data for a new player
	/* [EN] SpawnPlayer: initializes local mpPlayerState for a client entering/spawning in game. [RU] SpawnPlayer: инициализирует локальное mpPlayerState клиента, входящего/спавнящегося в игру. @param clientNum [EN] Client slot / [RU] Слот клиента */
	void			SpawnPlayer( int clientNum );

	// checks rules and updates state of the mp game
	// [EN] Run: per-tick multiplayer rule update: game state transitions, warmup/countdown, vote checks, frag/time limits, respawns, chat fade; drives match flow. / [RU] Run: потиковое обновление правил мультиплеера: переходы состояний, разминка/отсчёт, голосования, лимиты фрагов/времени, респавны, затухание чата; ведёт ход матча.
	void			Run( void );

	// draws mp hud, scoredboard, etc..
	/* [EN] Draw: draws multiplayer HUD, scoreboard, chat, vote/main GUIs for clientNum; returns true if any UI is shown. Controls what the player sees on screen in multiplayer. [RU] Draw: рисует HUD мультиплеера, таблицу счёта, чат, меню голосования/главное для clientNum; true если что-то показано. Управляет экранным HUD мультиплеера. @param clientNum [EN] Local client slot / [RU] Слот локального клиента @return [EN] True if drawn / [RU] true если отрисовано */
	bool			Draw( int clientNum );

	// updates a player vote
	/* [EN] PlayerVote: records a player's vote (yes/no/none/wait) in the active vote and updates counts/state. [RU] PlayerVote: записывает голос игрока (yes/no/none/wait) в активное голосование и обновляет счётчики. @param clientNum [EN] Client slot / [RU] Слот клиента @param vote [EN] Vote value / [RU] Значение голоса */
	void			PlayerVote( int clientNum, playerVote_t vote );

	// updates frag counts and potentially ends the match in sudden death
	/* [EN] PlayerDeath: handles player death/kill: updates frag counts, kill messages, team scores, frag-limit/sudden-death checks and end-game conditions. [RU] PlayerDeath: обрабатывает смерть/убийство игрока: обновляет фраги, сообщения, командный счёт, проверяет лимит фрагов/внезапную смерть и конец матча. @param dead [EN] Killed player / [RU] Погибший игрок @param killer [EN] Killer player or NULL (suicide/world) / [RU] Убийца или NULL @param telefrag [EN] True if telefrag kill / [RU] true если телефраг */
	void			PlayerDeath( idPlayer *dead, idPlayer *killer, bool telefrag );

	/* [EN] AddChatLine: formats and adds a fading chat/notification line to the chat history display; shows messages to the player. [RU] AddChatLine: форматирует и добавляет затухающую строку чата/уведомления в историю; показывает сообщения игроку. @param fmt [EN] printf-style format / [RU] Формат printf */
	void			AddChatLine( const char *fmt, ... ) id_attribute((format(printf,2,3)));

	// [EN] UpdateMainGui: refreshes main multiplayer GUI (ready/nick/votes/team) from current controller state; updates what player sees in menu overlay. / [RU] UpdateMainGui: обновляет главное меню мультиплеера (готовность/ник/голоса/команда) по состоянию контроллера; обновляет экранное меню.
	void			UpdateMainGui( void );
	// [EN] StartMenu: returns the main multiplayer GUI to start/show in menu mode; player uses it to get ready/spectate/vote. / [RU] StartMenu: возвращает главное меню мультиплеера для показа; игрок через него голосует/готовится/наблюдает. / @return [EN] Main GUI pointer / [RU] Указатель главного GUI
	idUserInterface*StartMenu( void );
	/* [EN] HandleGuiCommands: processes menu commands from the multiplayer GUI (ready/team/vote/chat/message mode) and performs them; changes player/menu state. [RU] HandleGuiCommands: обрабатывает команды GUI мультиплеера (готовность/команда/голос/чат/режим сообщений) и выполняет их; меняет состояние игрока/меню. @param menuCommand [EN] Command string / [RU] Строка команды @return [EN] Next command/result or NULL / [RU] Следующая команда/результат или NULL */
	const char*		HandleGuiCommands( const char *menuCommand );
	// [EN] SetMenuSkin: applies menu skin/styles to multiplayer GUIs (scoreboard/main/chat/msgmode); changes UI appearance. / [RU] SetMenuSkin: применяет скин/стили к GUI мультиплеера (таблица/меню/чат/режим); меняет вид интерфейса.
	void			SetMenuSkin( void );

	/* [EN] WriteToSnapshot: writes multiplayer state (game state, votes, player states, timers) into network snapshot delta for server->client sync. [RU] WriteToSnapshot: записывает состояние мультиплеера (состояние игры, голоса, состояния игроков, таймеры) в дельту снапшота для синхронизации сервер->клиент. @param msg [EN] Snapshot message / [RU] Сообщение снапшота */
	void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/* [EN] ReadFromSnapshot: reads multiplayer state from snapshot delta on clients, updating game phase/votes/player scores. [RU] ReadFromSnapshot: читает состояние мультиплеера из дельты снапшота на клиентах, обновляя фазу/голоса/очки. @param msg [EN] Snapshot message / [RU] Сообщение снапшота */
	void			ReadFromSnapshot( const idBitMsgDelta &msg );

	// game state
/* [EN] gameState_t: match phases — INACTIVE (not running), WARMUP (players joining/readying), COUNTDOWN (pre-game countdown), GAMEON, SUDDENDEATH (first frag wins), GAMEREVIEW (scoreboard/pause), NEXTGAME (transition to next map), STATE_COUNT marker. Controls match rules and HUD. [RU] gameState_t: фазы матча — INACTIVE (не идёт), WARMUP (разминка/подготовка), COUNTDOWN (отсчёт перед стартом), GAMEON, SUDDENDEATH (первый фраг побеждает), GAMEREVIEW (таблица/пауза), NEXTGAME (переход к следующей карте), STATE_COUNT — маркер. Управляет правилами и HUD. */
	typedef enum {
		INACTIVE = 0,						// not running
		WARMUP,								// warming up
		COUNTDOWN,							// post warmup pre-game
		GAMEON,								// game is on
		SUDDENDEATH,						// game is on but in sudden death, first frag wins
		GAMEREVIEW,							// game is over, scoreboard is up. we wait si_gameReviewPause seconds (which has a min value)
		NEXTGAME,
		STATE_COUNT
	} gameState_t;
	// [EN] Static array of human-readable names for gameState_t (shown in UI/debug). / [RU] Статический массив читаемых имён gameState_t (UI/отладка).
	static const char *GameStateStrings[ STATE_COUNT ];
	// [EN] GetGameState: returns current multiplayer game state (inline). / [RU] GetGameState: возвращает текущее состояние мультиплеера (inline). / @return [EN] Current game state / [RU] Текущее состояние
	idMultiplayerGame::gameState_t		GetGameState( void ) const;

	// [EN] Static array of sound shader names for snd_evt_t events (win/lose/fight/vote/countdown). / [RU] Статический массив имён звуковых шейдеров для событий snd_evt_t.
	static const char *GlobalSoundStrings[ SND_COUNT ];
	/* [EN] PlayGlobalSound: plays a multiplayer global sound event (win/lose/vote/countdown) to client 'to' or all clients. Affects audible match feedback. [RU] PlayGlobalSound: проигрывает глобальный звук мультиплеера (победа/поражение/голосование/отсчёт) клиенту to или всем. Влияет на звуковую обратную связь. @param to [EN] Client slot or broadcast / [RU] Слот клиента или broadcast @param evt [EN] Sound event / [RU] Событие звука @param shader [EN] Optional shader override / [RU] Необязательный шейдер */
	void			PlayGlobalSound( int to, snd_evt_t evt, const char *shader = NULL );

	// more compact than a chat line
/* [EN] msg_evt_t: compact multiplayer message events — SUICIDE, KILLED, KILLEDTEAM, DIED, VOTE, VOTEPASSED, VOTEFAILED, SUDDENDEATH, FORCEREADY, JOINEDSPEC, TIMELIMIT, FRAGLIMIT, TELEFRAGGED, JOINTEAM, HOLYSHIT; MSG_COUNT marker. Used for HUD event messages. [RU] msg_evt_t: краткие сообщения мультиплеера — самоубийство, убийство, убийство союзника, смерть, голосование/итоги, внезапная смерть, принудительная готовность, наблюдатель, лимиты времени/фрагов, телефраг, вход в команду, HOLYSHIT; MSG_COUNT — маркер. */
	typedef enum {
		MSG_SUICIDE = 0,
		MSG_KILLED,
		MSG_KILLEDTEAM,
		MSG_DIED,
		MSG_VOTE,
		MSG_VOTEPASSED,
		MSG_VOTEFAILED,
		MSG_SUDDENDEATH,
		MSG_FORCEREADY,
		MSG_JOINEDSPEC,
		MSG_TIMELIMIT,
		MSG_FRAGLIMIT,
		MSG_TELEFRAGGED,
		MSG_JOINTEAM,
		MSG_HOLYSHIT,
		MSG_COUNT
	} msg_evt_t;
	/* [EN] PrintMessageEvent: prints a formatted multiplayer event message (kill/vote/limit/etc.) to HUD/chat for client to; influences match notifications. [RU] PrintMessageEvent: печатает отформатированное событие мультиплеера (убийство/голос/лимит и т.д.) в HUD/чат клиенту to; влияет на уведомления матча. @param to [EN] Client slot / [RU] Слот клиента @param evt [EN] Message event / [RU] Событие сообщения @param parm1 [EN] Optional first param / [RU] Необязательный параметр 1 @param parm2 [EN] Optional second param / [RU] Необязательный параметр 2 */
	void			PrintMessageEvent( int to, msg_evt_t evt, int parm1 = -1, int parm2 = -1 );

	/* [EN] DisconnectClient: handles client disconnect: updates player states, team/ready/vote counts and may abort/end match. [RU] DisconnectClient: обрабатывает отключение клиента: обновляет состояния/команды/готовность/голоса и может завершить матч. @param clientNum [EN] Client slot / [RU] Слот клиента */
	void			DisconnectClient( int clientNum );
	/* [EN] ForceReady_f: console command handler forcing local player ready in warmup/current GUI. [RU] ForceReady_f: консольная команда принудительной готовности локального игрока. @param args [EN] Console arguments / [RU] Аргументы консоли */
	static void		ForceReady_f( const idCmdArgs &args );
	/* [EN] DropWeapon_f: console command handler dropping current weapon in multiplayer. [RU] DropWeapon_f: консольная команда выброса текущего оружия в мультиплеере. @param args [EN] Console arguments / [RU] Аргументы консоли */
	static void		DropWeapon_f( const idCmdArgs &args );
	/* [EN] MessageMode_f: console/command handler toggling message mode (chat/team/voice target selection). [RU] MessageMode_f: консольная команда переключения режима сообщений (чат/команда/голос). @param args [EN] Console arguments / [RU] Аргументы консоли */
	static void		MessageMode_f( const idCmdArgs &args );
	/* [EN] VoiceChat_f: console command handler toggling/using global voice chat. [RU] VoiceChat_f: консольная команда глобального голосового чата. @param args [EN] Console arguments / [RU] Аргументы консоли */
	static void		VoiceChat_f( const idCmdArgs &args );
	/* [EN] VoiceChatTeam_f: console command handler using team voice chat. [RU] VoiceChatTeam_f: консольная команда командного голосового чата. @param args [EN] Console arguments / [RU] Аргументы консоли */
	static void		VoiceChatTeam_f( const idCmdArgs &args );

/* [EN] vote_flags_t: votable actions — RESTART, TIMELIMIT, FRAGLIMIT, GAMETYPE, KICK, MAP, SPECTATORS, NEXTMAP; VOTE_COUNT marker, VOTE_NONE. Defines what players can vote on. [RU] vote_flags_t: действия для голосования — RESTART, TIMELIMIT, FRAGLIMIT, GAMETYPE, KICK, MAP, SPECTATORS, NEXTMAP; VOTE_COUNT — маркер, VOTE_NONE. Определяет доступные голосования. */
	typedef enum {
		VOTE_RESTART = 0,
		VOTE_TIMELIMIT,
		VOTE_FRAGLIMIT,
		VOTE_GAMETYPE,
		VOTE_KICK,
		VOTE_MAP,
		VOTE_SPECTATORS,
		VOTE_NEXTMAP,
		VOTE_COUNT,
		VOTE_NONE
	} vote_flags_t;

/* [EN] vote_result_t: vote UI/network results — VOTE_UPDATE (counts update), VOTE_FAILED, VOTE_PASSED (accepted, not executed yet), VOTE_ABORTED, VOTE_RESET. [RU] vote_result_t: результаты голосования для UI/сети — VOTE_UPDATE, VOTE_FAILED, VOTE_PASSED (принято, ещё не выполнено), VOTE_ABORTED, VOTE_RESET. */
	typedef enum {
		VOTE_UPDATE,
		VOTE_FAILED,
		VOTE_PASSED,	// passed, but no reset yet
		VOTE_ABORTED,
		VOTE_RESET		// tell clients to reset vote state
	} vote_result_t;

	/* [EN] Vote_f: console/server command handler showing/starting general vote. [RU] Vote_f: консольная/серверная команда показа/запуска общего голосования. @param args [EN] Console args / [RU] Аргументы консоли */
	static void		Vote_f( const idCmdArgs &args );
	/* [EN] CallVote_f: console command handler initiating a vote from local player. [RU] CallVote_f: консольная команда запуска голосования локальным игроком. @param args [EN] Console args / [RU] Аргументы консоли */
	static void		CallVote_f( const idCmdArgs &args );
	/* [EN] ClientCallVote: client sends vote request (index+value) to server. [RU] ClientCallVote: клиент отправляет серверу запрос голосования (индекс+значение). @param voteIndex [EN] Vote action type / [RU] Тип голосования @param voteValue [EN] Vote argument / [RU] Аргумент голосования */
	void			ClientCallVote( vote_flags_t voteIndex, const char *voteValue );
	/* [EN] ServerCallVote: server receives vote request from clientNum and starts/validates vote. [RU] ServerCallVote: сервер получает запрос голосования от clientNum и запускает/проверяет голосование. @param clientNum [EN] Requesting client / [RU] Клиент-запрос @param msg [EN] Network message / [RU] Сетевое сообщение */
	void			ServerCallVote( int clientNum, const idBitMsg &msg );
	/* [EN] ClientStartVote: client displays/starts a vote with clientNum and voteString from server. [RU] ClientStartVote: клиент отображает/запускает голосование с clientNum и voteString от сервера. @param clientNum [EN] Vote initiator / [RU] Инициатор @param voteString [EN] Vote text / [RU] Текст голосования */
	void			ClientStartVote( int clientNum, const char *voteString );
	/* [EN] ServerStartVote: server starts a vote by clientNum/voteIndex/voteValue and notifies clients. [RU] ServerStartVote: сервер запускает голосование по clientNum/voteIndex/voteValue и уведомляет клиентов. @param clientNum [EN] Initiator / [RU] Инициатор @param voteIndex [EN] Vote type / [RU] Тип @param voteValue [EN] Argument / [RU] Аргумент */
	void			ServerStartVote( int clientNum, vote_flags_t voteIndex, const char *voteValue );
	/* [EN] ClientUpdateVote: client updates vote UI with result and yes/no counts. [RU] ClientUpdateVote: клиент обновляет UI голосования результатом и числом голосов. @param result [EN] Vote result / [RU] Результат @param yesCount [EN] Yes votes / [RU] Голоса за @param noCount [EN] No votes / [RU] Голоса против */
	void			ClientUpdateVote( vote_result_t result, int yesCount, int noCount );
	/* [EN] CastVote: records clientNum's vote (true=yes,false=no) in active vote. [RU] CastVote: записывает голос clientNum (true=за, false=против) в активном голосовании. @param clientNum [EN] Voter client / [RU] Клиент-избиратель @param vote [EN] True for yes / [RU] true если за */
	void			CastVote( int clientNum, bool vote );
	// [EN] ExecuteVote: applies the passed vote (restart/map/kick/limits/team change); changes match/server state. / [RU] ExecuteVote: выполняет принятое голосование (рестарт/карта/кик/лимиты/команда); меняет состояние матча/сервера.
	void			ExecuteVote( void );

	/* [EN] WantKilled: handles client request/notification that player wants to die/respawn (suicide/kill command), updating stats/rules. [RU] WantKilled: обрабатывает запрос/уведомление о желании игрока умереть/возродиться (самоубийство/команда kill), обновляя статистику/правила. @param clientNum [EN] Client slot / [RU] Слот клиента */
	void			WantKilled( int clientNum );
	/* [EN] NumActualClients: counts connected clients, optionally including spectators, and optionally outputs per-team counts; used for match start/team balance. [RU] NumActualClients: считает подключённых клиентов (опционально с наблюдателями) и при необходимости число по командам; для старта матча/баланса. @param countSpectators [EN] Include spectators / [RU] Учитывать наблюдателей @param teamcount [EN] Optional output per-team counts / [RU] Необязательный выход по командам @return [EN] Client count / [RU] Число клиентов */
	int				NumActualClients( bool countSpectators, int *teamcount = NULL );
	/* [EN] DropWeapon: drops the weapon of clientNum into the world (multiplayer drop command); creates pickup and updates inventory. [RU] DropWeapon: выбрасывает оружие клиента clientNum в мир (команда в мультиплеере); создаёт предмет и обновляет инвентарь. @param clientNum [EN] Client slot / [RU] Слот клиента */
	void			DropWeapon( int clientNum );
	// [EN] MapRestart: restarts current map/match (reset scores and state) when vote/console requests; affects all players. / [RU] MapRestart: перезапускает текущую карту/матч (сброс очков/состояния) по голосованию/консоли; влияет на всех игроков.
	void			MapRestart( void );
	// called by idPlayer whenever it detects a team change (init or switch)
	/* [EN] SwitchToTeam: handles team change/init for clientNum from oldteam to newteam; updates team state/scoreboard and respawn. [RU] SwitchToTeam: обрабатывает смену/инициализацию команды clientNum с oldteam на newteam; обновляет команду/таблицу и респавн. @param clientNum [EN] Client slot / [RU] Слот клиента @param oldteam [EN] Previous team / [RU] Старая команда @param newteam [EN] New team / [RU] Новая команда */
	void			SwitchToTeam( int clientNum, int oldteam, int newteam );
	// [EN] IsPureReady: inline, returns whether server is running pure checksum/ready state for multiplayer; restricts joining if not ready. / [RU] IsPureReady: inline, true если сервер прошёл pure-проверку/готов; ограничивает вход при неготовности. / @return [EN] True if pure ready / [RU] true если pure готов
	bool			IsPureReady( void ) const;
	/* [EN] ProcessChatMessage: handles/relays a chat message from clientNum (team/global), formats and prints line, plays sound; visible communication in match. [RU] ProcessChatMessage: обрабатывает/пересылает сообщение чата от clientNum (команда/общий), форматирует/печатает строку и звук; видимая связь в матче. @param clientNum [EN] Sender client / [RU] Клиент-отправитель @param team [EN] Team chat flag / [RU] Флаг командного чата @param name [EN] Sender name / [RU] Имя отправителя @param text [EN] Message text / [RU] Текст @param sound [EN] Voice sound name / [RU] Имя звука голоса */
	void			ProcessChatMessage( int clientNum, bool team, const char *name, const char *text, const char *sound );
	/* [EN] ProcessVoiceChat: handles a voice chat command from clientNum (team/global index) and plays voice sound; audible communication. [RU] ProcessVoiceChat: обрабатывает голосовой чат от clientNum (командный/общий индекс) и проигрывает звук; слышимая связь. @param clientNum [EN] Sender client / [RU] Клиент @param team [EN] Team voice flag / [RU] Флаг команды @param index [EN] Voice message index / [RU] Индекс сообщения */
	void			ProcessVoiceChat( int clientNum, bool team, int index );

	// [EN] Precache: precaches multiplayer GUIs, sounds, and assets so first match/HUD use does not hitch. / [RU] Precache: предзагружает GUI/звуки/ресурсы мультиплеера, чтобы первый матч/HUD не давал рывка.
	void			Precache( void );

	// throttle UI switch rates
	// [EN] ThrottleUserInfo: rate-limits sending user info/name/team changes to server; prevents spam and updates throttle timers. / [RU] ThrottleUserInfo: ограничивает частоту отправки user info/имени/команды на сервер; предотвращает спам и обновляет таймеры.
	void			ThrottleUserInfo( void );
	// [EN] ToggleSpectate: toggles local player between spectator and active play (respecting rules); changes player participation. / [RU] ToggleSpectate: переключает локального игрока между наблюдателем и игрой (по правилам); меняет участие игрока.
	void			ToggleSpectate( void );
	// [EN] ToggleReady: toggles local player's ready state for warmup/match start; affects when match can begin. / [RU] ToggleReady: переключает готовность локального игрока для разминки/старта; влияет на старт матча.
	void			ToggleReady( void );
	// [EN] ToggleTeam: switches/changes local player's team (if allowed) and updates team state. / [RU] ToggleTeam: переключает/меняет команду локального игрока (если разрешено) и обновляет состояние команды.
	void			ToggleTeam( void );

	/* [EN] ClearFrags: inline, resets personal frag count of clientNum to 0 (on new match/restart). [RU] ClearFrags: inline, сбрасывает личные фраги clientNum в 0 (новый матч/рестарт). @param clientNum [EN] Client slot / [RU] Слот клиента */
	void			ClearFrags( int clientNum );

	/* [EN] EnterGame: puts clientNum into active game from menu/spectator, initializing player state/respawn. [RU] EnterGame: переводит clientNum в активную игру из меню/наблюдателя, инициализируя состояние/респавн. @param clientNum [EN] Client slot / [RU] Слот клиента */
	void			EnterGame( int clientNum );
	/* [EN] CanPlay: returns whether player p is allowed to play now (warmup/state/team/ready rules); controls joining/respawning. [RU] CanPlay: сообщает, можно ли игроку p сейчас играть (правила разминки/состояния/команды); определяет вход/респавн. @param p [EN] Player entity / [RU] Сущность игрока @return [EN] True if can play / [RU] true если можно играть */
	bool			CanPlay( idPlayer *p );
	/* [EN] IsInGame: inline, returns whether clientNum is an active player in match (not spectator/out). [RU] IsInGame: inline, true если clientNum активный игрок матча (не наблюдатель). @param clientNum [EN] Client slot / [RU] Слот клиента @return [EN] True if in game / [RU] true если в игре */
	bool			IsInGame( int clientNum );
	/* [EN] WantRespawn: returns true if player p wants/needs to respawn according to rules (death/respawn cycles); affects spawn timing. [RU] WantRespawn: true если игрок p хочет/должен возродиться по правилам; влияет на время респавна. @param p [EN] Player entity / [RU] Сущность игрока @return [EN] True if respawn desired / [RU] true если нужен респавн */
	bool			WantRespawn( idPlayer *p );

	/* [EN] ServerWriteInitialReliableMessages: sends initial reliable multiplayer state (game type, limits, vote/team data) to newly connected clientNum. [RU] ServerWriteInitialReliableMessages: отправляет начальное надёжное состояние мультиплеера (тип игры, лимиты, голоса/команды) новому clientNum. @param clientNum [EN] Connecting client / [RU] Подключающийся клиент */
	void			ServerWriteInitialReliableMessages( int clientNum );
	/* [EN] ClientReadStartState: client reads initial match state (game type, limits, teams) from server message; initializes multiplayer client state. [RU] ClientReadStartState: клиент читает начальное состояние матча (тип игры, лимиты, команды) из сообщения сервера; инициализирует клиент мультиплеера. @param msg [EN] Network message / [RU] Сетевое сообщение */
	void			ClientReadStartState( const idBitMsg &msg );
	/* [EN] ClientReadWarmupTime: client reads remaining warmup time from server message; updates warmup countdown UI. [RU] ClientReadWarmupTime: клиент читает оставшееся время разминки из сообщения сервера; обновляет отсчёт разминки. @param msg [EN] Network message / [RU] Сетевое сообщение */
	void			ClientReadWarmupTime( const idBitMsg &msg );

	/* [EN] ServerClientConnect: server handles a newly connected client (initial state, chat/team/ready setup, welcome messages). [RU] ServerClientConnect: сервер обрабатывает подключившегося клиента (начальное состояние, чат/команда/готовность, приветствие). @param clientNum [EN] New client slot / [RU] Слот нового клиента */
	void			ServerClientConnect( int clientNum );

	/* [EN] PlayerStats: writes a text summary of multiplayer stats for clientNum into data buffer (up to len) for display/scoreboard. [RU] PlayerStats: записывает текстовую сводку статистики clientNum в буфер data (до len) для показа/таблицы. @param clientNum [EN] Client slot / [RU] Слот клиента @param data [EN] Output buffer / [RU] Выходной буфер @param len [EN] Buffer length / [RU] Длина буфера */
	void			PlayerStats( int clientNum, char *data, const int len );

private:
	// [EN] Static array of multiplayer GUI paths (scoreboard/main/chat/msgmode) used for precache/start. / [RU] Статический массив путей GUI мультиплеера (таблица/меню/чат/режим сообщений).
	static const char	*MPGuis[];
	// [EN] Static array of user-info cvars throttled when sending to server (name/team/etc.). / [RU] Статический массив cvars user info, отправляемых на сервер с ограничением частоты.
	static const char	*ThrottleVars[];
	// [EN] Static array of English equivalents of throttled cvars for localization/display. / [RU] Статический массив английских эквивалентов throttled-cvars для локализации/показа.
	static const char	*ThrottleVarsInEnglish[];
	// [EN] Static array of per-variable throttle delays in ms for user info updates. / [RU] Статический массив задержек throttling в мс для каждой переменной user info.
	static const int	ThrottleDelay[];

	// state vars
	// [EN] Current match phase (inactive/warmup/countdown/gameon/sudden death/review/next game). / [RU] Текущая фаза матча (неактивна/разминка/отсчёт/игра/внезапная смерть/обзор/следующая игра).
	gameState_t		gameState;				// what state the current game is in
	// [EN] Next game state to switch to when nextStateSwitch time is reached. / [RU] Следующее состояние игры для перехода по времени nextStateSwitch.
	gameState_t		nextState;				// state to switch to when nextStateSwitch is hit
	// [EN] Game time (ms) when pings should be updated from clients. / [RU] Время игры (мс) обновления пингов клиентов.
	int				pingUpdateTime;			// time to update ping

	// [EN] Per-client multiplayer states indexed by client slot: ping, frags, votes, scoreboard/in-game flags. / [RU] Состояния клиентов по слотам: пинг, фраги, голоса, таблица/в игре.
	mpPlayerState_t	playerState[ MAX_CLIENTS ];

											// keep track of clients which are willingly in spectator mode

	// vote vars
	// [EN] Currently active vote type (vote_flags_t) or VOTE_NONE. / [RU] Тип активного голосования (vote_flags_t) или VOTE_NONE.
	vote_flags_t	vote;					// active vote or VOTE_NONE
	// [EN] Game time (ms) when current vote expires/times out. / [RU] Время игры (мс) истечения/таймаута текущего голосования.
	int				voteTimeOut;			// when the current vote expires
	// [EN] Delay (ms) between vote passed message and vote execution. / [RU] Задержка (мс) между сообщением о принятии голосования и его выполнением.
	int				voteExecTime;			// delay between vote passed msg and execute
	// [EN] Weighted/counted yes votes for active vote. / [RU] Счётчик голосов «за» в активном голосовании.
	float			yesVotes;				// counter for yes votes
	// [EN] Weighted/counted no votes for active vote. / [RU] Счётчик голосов «против» в активном голосовании.
	float			noVotes;				// and for no votes
	// [EN] Vote argument/data on server (e.g. map name, limit value). / [RU] Аргумент/данные голосования на сервере (карта, значение лимита).
	idStr			voteValue;				// the data voted upon ( server )
	// [EN] Vote text shown to clients; describes active vote. / [RU] Текст голосования для клиентов; описывает активное голосование.
	idStr			voteString;				// the vote string ( client )
	// [EN] True when local client already voted; hides vote box. / [RU] true если локальный клиент уже проголосовал; скрывает окно голосования.
	bool			voted;					// hide vote box ( client )
	// [EN] Per-client kick vote map/counter (which clients voted to kick/kick count). / [RU] Карта/счётчик голосов на кик по клиентам.
	int				kickVoteMap[ MAX_CLIENTS ];

	// time related
	// [EN] Game time (ms) when next game state transition happens. / [RU] Время игры (мс) следующего перехода состояния.
	int				nextStateSwitch;		// time next state switch
	// [EN] Time (ms) when warmup ends; controls start countdown. / [RU] Время (мс) окончания разминки; запускает отсчёт старта.
	int				warmupEndTime;			// warmup till..
	// [EN] Game time (ms) when current match started; used for timers. / [RU] Время игры (мс) старта текущего матча; для таймеров.
	int				matchStartedTime;		// time current match started

	// tourney
	// [EN] Two current player slots in tourney (1v1) match; -1/empty if not assigned. / [RU] Два текущих слота игроков турнирного матча (1×1); -1/пусто если не назначены.
	int				currentTourneyPlayer[2];// our current set of players
	// [EN] Client slot/number of last tourney winner; plays again next round. / [RU] Слот/номер последнего победителя турнира; играет снова в следующем раунде.
	int				lastWinner;				// plays again

	// warmup
	// [EN] Text shown in warmup area of screen (waiting/ready messages). / [RU] Текст в области разминки экрана (ожидание/готовность).
	idStr			warmupText;				// text shown in warmup area of screen
	// [EN] One-shot countdown speech flags for 3, 2, 1 to avoid repeating voice lines; toggled as warmup counts down. / [RU] Флаги озвучки отсчёта 3, 2, 1, чтобы не повторять реплики; меняются при отсчёте.
	bool			one, two, three;		// keeps count down voice from repeating

	// guis
	// [EN] Scoreboard GUI interface (shows ping/frags/teams); shown while scoreboard key held/game review. / [RU] GUI таблицы счёта (пинг/фраги/команды); показывается по кнопке/в обзоре матча.
	idUserInterface *scoreBoard;			// scoreboard
	// [EN] Spectate info GUI (shown when player is spectator: camera/controls hints). / [RU] GUI информации наблюдателя (подсказки управления/камеры).
	idUserInterface *spectateGui;			// spectate info
	// [EN] Chat GUI showing fading chat lines/messages on HUD. / [RU] GUI чата с затухающими строками сообщений на HUD.
	idUserInterface *guiChat;				// chat text
	// [EN] Main multiplayer GUI (ready/nick/team/vote buttons/status). / [RU] Главное меню мультиплеера (готовность/ник/команда/голосования).
	idUserInterface *mainGui;				// ready / nick / votes etc.
	// [EN] List model for map selection in voting/menu; filled with available maps. / [RU] Модель списка карт для голосования/меню; заполняется доступными картами.
	idListGUI		*mapList;
	// [EN] Message mode GUI (choose chat/team/voice destination/mode). / [RU] GUI режима сообщений (выбор чат/команда/голос).
	idUserInterface *msgmodeGui;			// message mode
	// [EN] Current menu shown (0 none, 1 mainGui, 2 msgmodeGui). / [RU] Текущее показанное меню (0 нет, 1 mainGui, 2 msgmodeGui).
	int				currentMenu;			// 0 - none, 1 - mainGui, 2 - msgmodeGui
	// [EN] Next menu to show after current transition (0 means mainGui). / [RU] Следующее меню после перехода (0 — mainGui).
	int				nextMenu;				// if 0, will do mainGui
	// [EN] True while menu state updates must be sent to server (menu sync). / [RU] true пока обновления состояния меню отправляются серверу.
	bool			bCurrentMenuMsg;		// send menu state updates to server

	// chat data
	// [EN] Ring buffer of last fading chat notification lines (NUM_CHAT_NOTIFY entries). / [RU] Кольцевой буфер последних затухающих строк чата (NUM_CHAT_NOTIFY).
	mpChatLine_t	chatHistory[ NUM_CHAT_NOTIFY ];
	// [EN] Index of next write slot in chatHistory ring buffer. / [RU] Индекс следующей записи в кольцевом буфере chatHistory.
	int				chatHistoryIndex;
	// [EN] Current number of valid chat lines (0..NUM_CHAT_NOTIFY-1). / [RU] Текущее число валидных строк чата (0..NUM_CHAT_NOTIFY-1).
	int				chatHistorySize;		// 0 <= x < NUM_CHAT_NOTIFY
	// [EN] True when chat history changed and chat GUI should be redrawn/updated. / [RU] true когда история чата изменилась и GUI чата нужно обновить.
	bool			chatDataUpdated;
	// [EN] Game time (ms) of last added chat line; used for fade timing/cooldowns. / [RU] Время игры (мс) последней добавленной строки чата; для затухания/задержек.
	int				lastChatLineTime;

	// rankings are used by UpdateScoreboard and UpdateHud
	// [EN] Number of players currently ranked in scoreboard (active players, not spectators/empty). / [RU] Число игроков в рейтинге таблицы (активные, не наблюдатели).
	int				numRankedPlayers;		// ranked players, others may be empty slots or spectators
	// [EN] Array of ranked player pointers sorted for scoreboard/HUD; used to draw ranks. / [RU] Массив указателей рейтинга игроков для таблицы/HUD; используется для отрисовки мест.
	idPlayer *		rankedPlayers[MAX_CLIENTS];

	// [EN] True once server game is running with pure checksums (allows pure clients to join). / [RU] true когда сервер работает с pure-контрольными суммами (разрешает вход чистым клиентам).
	bool			pureReady;				// defaults to false, set to true once server game is running with pure checksums
	// [EN] Game time (ms) when frag-limit reached and match will end (delay countdown). / [RU] Время игры (мс) достижения лимита фрагов и окончания матча (таймер задержки).
	int				fragLimitTimeout;

	// [EN] Per-menu switch throttle timestamps (3 entries) to limit menu toggle rate. / [RU] Таймеры throttling переключения меню (3 записи) для ограничения частоты.
	int				switchThrottle[ 3 ];
	// [EN] Timestamp/last time voice chat was used for throttling voice commands. / [RU] Время последнего использования голосового чата для throttling.
	int				voiceChatThrottle;

	// [EN] Last game type used for restarts/remembering mode between matches. / [RU] Последний тип игры для рестартов/запоминания режима между матчами.
	gameType_t		lastGameType;			// for restarts
	// [EN] Starting frag limit synchronized to clients and set on entering GAMEON; defines match goal. / [RU] Стартовый лимит фрагов, синхронизируемый клиентам при GAMEON; цель матча.
	int				startFragLimit;			// synchronize to clients in initial state, set on -> GAMEON

private:
	// [EN] UpdatePlayerRanks: sorts active players by score/frags into rankedPlayers and updates numRankedPlayers; determines scoreboard order. / [RU] UpdatePlayerRanks: сортирует активных игроков по счёту/фрагам в rankedPlayers и обновляет numRankedPlayers; определяет порядок таблицы.
	void			UpdatePlayerRanks();

	// updates the passed gui with current score information
	/* [EN] UpdateRankColor: sets rank highlight color mask on GUI element i based on player rank/vec; visual scoreboard coloring. [RU] UpdateRankColor: задаёт цвет подсветки ранга в GUI-элементе i по рангу/vec; визуальная раскраска таблицы. @param gui [EN] GUI to update / [RU] GUI @param mask [EN] Element mask/name / [RU] Маска/имя @param i [EN] Element index/player slot / [RU] Индекс/слот @param vec [EN] Color vector / [RU] Вектор цвета */
	void			UpdateRankColor( idUserInterface *gui, const char *mask, int i, const idVec3 &vec );
	/* [EN] UpdateScoreboard: fills scoreboard GUI with current player names/pings/frags/teams; what players see when holding scoreboard. [RU] UpdateScoreboard: заполняет GUI таблицы именами/пингами/фрагами/командами; что видят игроки в таблице. @param scoreBoard [EN] Scoreboard GUI / [RU] GUI таблицы @param player [EN] Local player / [RU] Локальный игрок */
	void			UpdateScoreboard( idUserInterface *scoreBoard, idPlayer *player );

	// [EN] ClearGuis: clears/hides all multiplayer GUIs/lists and resets current/next menu flags; frees UI state on reset/shutdown. / [RU] ClearGuis: очищает/скрывает все GUI/списки мультиплеера и сбрасывает флаги меню; очистка UI при сбросе/выключении.
	void			ClearGuis( void );
	/* [EN] DrawScoreBoard: draws the scoreboard for local player (if held/review); player-visible match stats. [RU] DrawScoreBoard: рисует таблицу счёта для игрока (если открыта/обзор); видимая статистика матча. @param player [EN] Local player / [RU] Локальный игрок */
	void			DrawScoreBoard( idPlayer *player );
	/* [EN] UpdateHud: updates multiplayer HUD GUI (scores/ready/warmup/vote/chat) from controller state; affects on-screen HUD values. [RU] UpdateHud: обновляет HUD мультиплеера (счёт/готовность/разминка/голос/чат) по состоянию контроллера; влияет на значения HUD. @param player [EN] Local player / [RU] Локальный игрок @param hud [EN] HUD GUI / [RU] GUI HUD */
	void			UpdateHud( idPlayer *player, idUserInterface *hud );
	// [EN] Warmup: runs warmup phase logic (ready counts, timers, warmup text/countdown) and returns whether warmup continues; controls match start. / [RU] Warmup: выполняет логику разминки (готовность, таймеры, текст/отсчёт) и возвращает, продолжается ли разминка; управляет стартом матча. / @return [EN] True while warmup continues / [RU] true пока разминка идёт
	bool			Warmup( void );
	// [EN] CheckVote: checks active vote timeouts and yes/no counts, resolves passed/failed/expired vote; affects server rules change. / [RU] CheckVote: проверяет таймаут и голоса активного голосования, решает принято/отклонено/истекло; влияет на изменение правил сервера.
	void			CheckVote( void );
	// [EN] AllPlayersReady: returns true if all active clients are ready for match start/warmup end. / [RU] AllPlayersReady: true если все активные клиенты готовы к старту/концу разминки. / @return [EN] True if all ready / [RU] true если все готовы
	bool			AllPlayersReady( void );
	// [EN] FragLimitHit: returns player who reached frag limit (winner) or NULL if no limit hit; ends match. / [RU] FragLimitHit: возвращает игрока, достигшего лимита фрагов (победителя), или NULL; завершает матч. / @return [EN] Winner player or NULL / [RU] Победитель или NULL
	idPlayer *		FragLimitHit( void );
	// [EN] FragLeader: returns current player with most frags/wins (leader) for tie/display logic. / [RU] FragLeader: возвращает игрока с максимумом фрагов/побед (лидер) для отображения/ничьих. / @return [EN] Leading player / [RU] Лидирующий игрок
	idPlayer *		FragLeader( void );
	// [EN] TimeLimitHit: returns true if match time limit expired; triggers end-game review. / [RU] TimeLimitHit: true если лимит времени матча истёк; запускает обзор конца матча. / @return [EN] True if time expired / [RU] true если время истекло
	bool			TimeLimitHit( void );
	/* [EN] NewState: transitions multiplayer controller to news state, runs enter/exit logic, announces state and may pass winner player; drives match flow. [RU] NewState: переводит контроллер в состояние news, выполняет вход/выход, объявляет состояние и может передать победителя; ведёт ход матча. @param news [EN] New game state / [RU] Новое состояние @param player [EN] Optional winner/player context / [RU] Необязательный победитель/игрок */
	void			NewState( gameState_t news, idPlayer *player = NULL );
	/* [EN] UpdateWinsLosses: increments wins/losses for winner/players at match end; updates persistent multiplayer records. [RU] UpdateWinsLosses: увеличивает победы/поражения игроков/победителя в конце матча; обновляет рекорды мультиплеера. @param winner [EN] Winning player or NULL / [RU] Победитель или NULL */
	void			UpdateWinsLosses( idPlayer *winner );
	// fill any empty tourney slots based on the current tourney ranks
	// [EN] FillTourneySlots: fills empty tourney player slots from current tourney rankings (next players in line); sets up next 1v1. / [RU] FillTourneySlots: заполняет пустые турнирные слоты из текущего рейтинга/очереди; готовит следующий 1×1.
	void			FillTourneySlots( void );
	// [EN] CycleTourneyPlayers: advances/rotates current tourney players (winner stays, next challenger enters); controls tournament progression. / [RU] CycleTourneyPlayers: продвигает/меняет текущих турнирных игроков (победитель остаётся, входит следующий); управляет ходом турнира.
	void			CycleTourneyPlayers( void );
	// walk through the tourneyRank to build a wait list for the clients
	// [EN] UpdateTourneyLine: rebuilds tourney waiting line from tourneyRank/scores; affects who plays next. / [RU] UpdateTourneyLine: перестраивает турнирную очередь ожидания по рейтингу; определяет, кто играет следующим.
	void			UpdateTourneyLine( void );
	// [EN] GameTime: returns formatted remaining/elapsed match time string for HUD; player sees time left. / [RU] GameTime: возвращает отформатированную строку оставшегося/прошедшего времени матча для HUD. / @return [EN] Time string / [RU] Строка времени
	const char *	GameTime( void );
	// [EN] Clear: resets controller arrays/states (scores/votes/chat) to initial values; cleanup helper. / [RU] Clear: сбрасывает массивы/состояния контроллера (очки/голоса/чат) к начальным; помощник очистки.
	void			Clear( void );
	// [EN] EnoughClientsToPlay: returns true when enough non-spectator clients exist to start/continue match; controls match start. / [RU] EnoughClientsToPlay: true если достаточно активных клиентов для старта/продолжения матча; управляет стартом. / @return [EN] True if enough players / [RU] true если хватает игроков
	bool			EnoughClientsToPlay( void );
	// [EN] ClearChatData: clears chat history/indices/timestamps; removes old multiplayer chat lines. / [RU] ClearChatData: очищает историю/индексы/таймеры чата; убирает старые сообщения.
	void			ClearChatData( void );
	// [EN] DrawChat: draws active chat lines with fade on HUD; visible multiplayer chat. / [RU] DrawChat: рисует активные строки чата с затуханием на HUD; видимый чат мультиплеера.
	void			DrawChat( void );
	// go through the clients, and see if they want to be respawned, and if the game allows it
	// called during normal gameplay for death -> respawn cycles
	// and for a spectator who want back in the game (see param)
	/* [EN] CheckRespawns: iterates clients wanting respawn and respawns them if rules allow (or spectator param joins); controls death->respawn cycle in matches. [RU] CheckRespawns: обходит клиентов, желающих респавна, и возрождает их по правилам (или впускает spectator); управляет циклом смерть->респавн. @param spectator [EN] Optional spectator requesting to join / [RU] Необязательный наблюдатель для входа */
	void			CheckRespawns( idPlayer *spectator = NULL );
	// [EN] ForceReady: forces all clients ready (server command/timeout) to begin match; affects warmup end. / [RU] ForceReady: принудительно делает всех клиентов готовыми (команда/таймаут) для старта матча; влияет на конец разминки.
	void			ForceReady();
	// when clients disconnect or join spectate during game, check if we need to end the game
	// [EN] CheckAbortGame: checks if disconnect/spectate changes leave too few players and aborts/ends match accordingly. / [RU] CheckAbortGame: проверяет, не осталось ли мало игроков из-за отключений/наблюдателей, и прерывает/завершает матч.
	void			CheckAbortGame( void );
	/* [EN] MessageMode: handles message mode command/selection (chat/team/voice target) from GUI or console; affects where player messages go. [RU] MessageMode: обрабатывает режим сообщений (чат/команда/голос) из GUI/консоли; определяет адресата сообщений. @param args [EN] Command arguments / [RU] Аргументы команды */
	void			MessageMode( const idCmdArgs &args );
	// [EN] DisableMenu: closes current multiplayer menu and clears menu flags; hides menu overlay. / [RU] DisableMenu: закрывает текущее меню мультиплеера и сбрасывает флаги меню; скрывает оверлей.
	void			DisableMenu( void );
	// [EN] SetMapShot: captures/sets map preview screenshot for map list/vote UI; changes map selection preview visuals. / [RU] SetMapShot: делает/задаёт превью-скриншот карты для списка/голосования; меняет визуал выбора карты.
	void			SetMapShot( void );
	// scores in TDM
	/* [EN] TeamScore: adjusts team score by delta for entityNumber/team; updates TDM scoreboard/win conditions. [RU] TeamScore: изменяет командный счёт на delta для entityNumber/team; обновляет таблицу/условия победы TDM. @param entityNumber [EN] Entity/player number / [RU] Номер сущности/игрока @param team [EN] Team id / [RU] Id команды @param delta [EN] Score delta / [RU] Изменение счёта */
	void			TeamScore( int entityNumber, int team, int delta );
	/* [EN] VoiceChat: handles voice chat command in given team mode, validates/throttles and plays voice; audible team/global communication. [RU] VoiceChat: обрабатывает голосовой чат в указанном режиме команды, проверяет/throttle и проигрывает голос; слышимая связь. @param args [EN] Console args / [RU] Аргументы консоли @param team [EN] True for team voice / [RU] true для командного голоса */
	void			VoiceChat( const idCmdArgs &args, bool team );
	// [EN] DumpTourneyLine: developer/console debug output of tourney waiting line/ranks; no gameplay effect. / [RU] DumpTourneyLine: отладочный вывод турнирной очереди/рангов; на геймплей не влияет.
	void			DumpTourneyLine( void );
	// [EN] SuddenRespawn: handles respawning during sudden death mode/first frag wins; affects sudden-death timing. / [RU] SuddenRespawn: обрабатывает респавн в режиме внезапной смерти; влияет на тайминг режима.
	void			SuddenRespawn( void );
};

/* [EN] GetGameState inline: returns current gameState_t phase of multiplayer match. [RU] GetGameState inline: возвращает текущую фазу gameState_t мультиплеерного матча. @return [EN] Current state / [RU] Текущее состояние */
ID_INLINE idMultiplayerGame::gameState_t idMultiplayerGame::GetGameState( void ) const {
	return gameState;
}

/* [EN] IsPureReady inline: returns pureReady flag (server pure checksum state); controls whether pure clients may join. [RU] IsPureReady inline: возвращает флаг pureReady (pure-контрольные суммы сервера); определяет, могут ли подключаться чистые клиенты. @return [EN] True if pure ready / [RU] true если pure готов */
ID_INLINE bool idMultiplayerGame::IsPureReady( void ) const {
	return pureReady;
}

/* [EN] ClearFrags inline: resets personal frag count for clientNum to zero (match restart/new game). [RU] ClearFrags inline: сбрасывает личные фраги clientNum в ноль (рестарт/новая игра). @param clientNum [EN] Client slot / [RU] Слот клиента */
ID_INLINE void idMultiplayerGame::ClearFrags( int clientNum ) {
	playerState[ clientNum ].fragCount = 0;
}

/* [EN] IsInGame inline: returns whether clientNum is an active in-game player (not spectator/empty). [RU] IsInGame inline: возвращает, является ли clientNum активным игроком матча (не наблюдатель). @param clientNum [EN] Client slot / [RU] Слот клиента @return [EN] True if in game / [RU] true если в игре */
ID_INLINE bool idMultiplayerGame::IsInGame( int clientNum ) {
	return playerState[ clientNum ].ingame;
}

// [EN] End of multiplayer game header include guard. / [RU] Конец стража включения заголовка мультиплеерной игры.
#endif	/* !__MULTIPLAYERGAME_H__ */

