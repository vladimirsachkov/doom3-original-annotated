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

#ifndef __SESSION_H__
#define __SESSION_H__

/*
===============================================================================

	The session is the glue that holds games together between levels.

===============================================================================
*/
/*
===============================================================================

	[EN] File overview: idSession is the framework layer that sits between the
	     OS/event loop and the game DLL. It owns the "flow" of the application:
	     main menu, starting/loading a map, save/load screens, message boxes,
	     demo recording/playback, CD-key handling, and keeping the render world
	     and the sound world alive across levels. The real implementation is
	     idSessionLocal in Session_local.h / Session.cpp; everything outside the
	     framework talks to it through the abstract interface and the global
	     `session` pointer declared at the bottom of this file.
	     Note: modal message boxes and menus are executed by running a nested
	     session loop, so methods such as MessageBox() or Frame() may keep calling
	     Frame logic while waiting for the user.

	[RU] Обзор файла: idSession — слой каркаса движка между ОС/циклом событий и
	     игровой DLL. Он управляет «потоком» приложения: главное меню, запуск и
	     загрузка карты, экраны сохранения/загрузки, системные окна сообщений,
	     запись/воспроизведение демок, работа с CD-ключами, а также сохранение
	     render world и sound world между уровнями. Реальная реализация —
	     idSessionLocal в Session_local.h / Session.cpp; весь остальной каркас
	     обращается к ней через абстрактный интерфейс и глобальный указатель
	     `session` внизу файла.
	     Примечание: модальные окна и меню работают через вложенный цикл сессии,
	     поэтому такие методы, как MessageBox() или Frame(), могут продолжать
	     вызывать логику Frame(), пока ждут действия пользователя.

===============================================================================
*/

// needed by the gui system for the load game menu
/*
====================
[EN] logStats_t: compact per-moment snapshot of the player's stats used by the
     load-game menu to draw small history graphs. All fields are short (16-bit)
     to save space; units are game-specific health/combat points, heart rate and
     stamina values returned by the game.
[RU] logStats_t: компактный снимок характеристик игрока в один момент
     времени; меню загрузки рисует по ним маленькие графики истории. Все поля —
     short (16 бит) для экономии места; единицы: очки здоровья/боя, пульс и
     выносливость в том виде, в каком их вернула игра.
====================
*/
typedef struct {
	short		health;		// [EN] player health at the logged moment / [RU] здоровье игрока в записанный момент
	short		heartRate;	// [EN] heart rate value from the game / [RU] значение пульса из игры
	short		stamina;	// [EN] stamina value from the game / [RU] значение выносливости из игры
	short		combat;		// [EN] combat/action metric from the game / [RU] показатель боя/активности из игры
} logStats_t;

// [EN] Size of the logged stats ring buffer: 60 * 120 entries, filled once per half second. / [RU] Размер буфера записанной статистики: 60 * 120 записей, одна запись каждые полсекунды.
static const int	MAX_LOGGED_STATS = 60 * 120;		// log every half second 

/*
====================
[EN] msgBoxType_t: kind of modal message box shown by MessageBox(). Different
     kinds choose which buttons appear (OK, Yes/No, ...) and what text is
     expected back (prompt string or CD key).
[RU] msgBoxType_t: тип модального окна сообщения, показываемого MessageBox().
     От типа зависит набор кнопок (OK, Yes/No, ...) и то, какой текст
     ожидается в ответ (строка приглашения или CD-ключ).
====================
*/
typedef enum {
	MSG_OK,			// [EN] information box with a single OK button / [RU] информационное окно с одной кнопкой OK
	MSG_ABORT,		// [EN] error box with an Abort button / [RU] окно ошибки с кнопкой Abort (прервать)
	MSG_OKCANCEL,	// [EN] OK / Cancel choice / [RU] выбор OK / Cancel (ОК / Отмена)
	MSG_YESNO,		// [EN] Yes / No choice / [RU] выбор Yes / No (Да / Нет)
	MSG_PROMPT,		// [EN] asks for a text string (returned when wait = true) / [RU] запрашивает строку текста (возвращается при wait = true)
	MSG_CDKEY,		// [EN] asks for a CD key / [RU] запрашивает CD-ключ
	MSG_INFO,		// [EN] informational dialog without a choice / [RU] информационный диалог без выбора
	MSG_WAIT		// [EN] "please wait" dialog / [RU] диалог «подождите»
} msgBoxType_t;

// [EN] Callback type used to handle GUI commands (menu button actions) for the active GUI. / [RU] Тип callback для обработки команд GUI (действий кнопок меню) активного интерфейса.
typedef const char * (*HandleGuiCommand_t)( const char * );

/*
===============================================================================

	[EN] idSession: abstract interface of the session manager. One global
	     instance is reachable through `session`.
	[RU] idSession: абстрактный интерфейс менеджера сессии. Единственный
	     глобальный экземпляр доступен через `session`.

===============================================================================
*/
class idSession {
public:
	// [EN] Virtual destructor (the session object is owned by the framework). / [RU] Виртуальный деструктор (объектом сессии владеет каркас движка).
	virtual			~idSession() {}

	// Called in an orderly fashion at system startup,
	// so commands, cvars, files, etc are all available.
	/*
	====================
	[EN] Init: called during engine startup after cvars, commands and the file
	     system exist; registers session console commands and prepares menus.
	[RU] Init: вызывается при старте движка, когда cvar, команды и файловая
	     система уже доступны; регистрирует консольные команды сессии и готовит меню.
	====================
	*/
	virtual	void	Init() = 0;

	// Shut down the session.
	/*
	====================
	[EN] Shutdown: frees session resources and closes the current game/map at
	     engine shutdown.
	[RU] Shutdown: освобождает ресурсы сессии и закрывает текущую игру/карту
	     при выключении движка.
	====================
	*/
	virtual	void	Shutdown() = 0;

	// Called on errors and game exits.
	/*
	====================
	[EN] Stop: stops the running game (on error, quit, disconnect) while keeping
	     the engine itself alive so the main menu or console still works.
	[RU] Stop: останавливает запущенную игру (ошибка, выход, отключение),
	     оставляя сам движок работать, чтобы главное меню и консоль оставались доступны.
	====================
	*/
	virtual void	Stop() = 0;

	// Redraws the screen, handling games, guis, console, etc
	// during normal once-a-frame updates, outOfSequence will be false,
	// but when the screen is updated in a modal manner, as with utility
	// output, the mouse cursor will be released if running windowed.
	/*
	====================
	[EN] UpdateScreen: draws one frame of whatever is on top: game map, GUI
	     menu, console or loading screen. Also runs the game's Draw() path.
	[RU] UpdateScreen: рисует один кадр того, что сейчас на экране: карту,
	     GUI-меню, консоль или экран загрузки. Также запускает отрисовку игры.
	@param outOfSequence [EN] true when drawing outside the normal frame loop (modal/utility update); in windowed mode the mouse is released in that case / [RU] true при отрисовке вне обычного цикла кадра (модальное/служебное обновление); в оконном режиме в этом случае освобождается курсор мыши
	====================
	*/
	virtual void	UpdateScreen( bool outOfSequence = true ) = 0;

	// Called when console prints happen, allowing the loading screen
	// to redraw if enough time has passed.
	/*
	====================
	[EN] PacifierUpdate: cheap periodic update for long loading operations;
	     redraws the loading screen/pacifier only when enough time has passed.
	     Called from console printing and other long loops so the window does
	     not look frozen.
	[RU] PacifierUpdate: дешёвое периодическое обновление для долгих загрузок;
	     перерисовывает экран загрузки, только если прошло достаточно времени.
	     Вызывается из вывода в консоль и других длинных циклов, чтобы окно не
	     выглядело «зависшим».
	====================
	*/
	virtual void	PacifierUpdate() = 0;

	// Called every frame, possibly spinning in place if we are
	// above maxFps, or we haven't advanced at least one demo frame.
	// Returns the number of milliseconds since the last frame.
	/*
	====================
	[EN] Frame: the main per-frame entry point of the session. Decides whether a
	     map is active, calls the game's RunFrame(), handles GUI/menu screens,
	     demo playback, FPS limiting and the "next map" transition. If no game
	     is running it advances the menu instead. (Original comment mentions a
	     return value, but the method is void in this version.)
	[RU] Frame: главная покадровая точка входа сессии. Решает, активна ли карта,
	     вызывает RunFrame() игры, обрабатывает GUI/меню, воспроизведение демок,
	     ограничение FPS и переход на следующую карту. Если игра не запущена —
	     обновляет меню. (В оригинальном комментарии упомянут возвращаемый
	     результат, но в этой версии метод void.)
	====================
	*/
	virtual void	Frame() = 0;

	// Returns true if a multiplayer game is running.
	// CVars and commands are checked differently in multiplayer mode.
	/*
	====================
	[EN] IsMultiplayer: true when the current session is a multiplayer game.
	     Used to restrict cheat/tool cvars and commands and to pick *_mp entityDefs.
	[RU] IsMultiplayer: true, если текущая сессия — многопользовательская игра.
	     Используется для ограничения читерских/инструментальных cvar и команд и
	     для выбора entityDef с суффиксом *_mp.
	@return [EN] true in multiplayer / [RU] true в мультиплеере
	====================
	*/
	virtual bool	IsMultiplayer() = 0;

	// Processes the given event.
	/*
	====================
	[EN] ProcessEvent: gives the session an OS event (key, mouse, window, quit)
	     from the event loop and returns true if it was consumed by the GUI or
	     game.
	[RU] ProcessEvent: передаёт сессии событие ОС (клавиша, мышь, окно, выход)
	     из цикла событий и возвращает true, если оно было обработано GUI или игрой.
	@param event [EN] event received from the operating system / [RU] событие, полученное от операционной системы
	@return [EN] true if handled / [RU] true, если событие обработано
	====================
	*/
	virtual	bool	ProcessEvent( const sysEvent_t *event ) = 0;

	// Activates the main menu
	/*
	====================
	[EN] StartMenu: switches the session to the main menu (optionally playing the
	     intro movie first).
	[RU] StartMenu: переключает сессию на главное меню (при желании сначала
	     проигрывает вступление).
	@param playIntro [EN] true to play the intro cinematic before the menu / [RU] true, чтобы проиграть вступление перед меню
	====================
	*/
	virtual void	StartMenu( bool playIntro = false ) = 0;

	/*
	====================
	[EN] SetGUI: makes the given user interface the active full-screen GUI and
	     installs the callback that turns its button commands into actions.
	[RU] SetGUI: делает указанный интерфейс активным полноэкранным GUI и
	     устанавливает callback, превращающий команды его кнопок в действия.
	@param gui [EN] interface to show / [RU] показываемый интерфейс
	@param handle [EN] callback for GUI commands / [RU] callback обработки команд GUI
	====================
	*/
	virtual void	SetGUI( idUserInterface *gui, HandleGuiCommand_t handle ) = 0;

	// Updates gui and dispatched events to it
	/*
	====================
	[EN] GuiFrameEvents: per-frame GUI update: runs the active GUI's logic,
	     forwards input events, triggers onTime/onNamedEvent handlers and, for
	     in-game GUIs, the entity script "gui" events.
	[RU] GuiFrameEvents: покадровое обновление GUI: выполняет логику активного
	     интерфейса, передаёт ему события ввода, вызывает обработчики onTime и
	     onNamedEvent, а для внутриигровых GUI — скриптовые события сущности.
	====================
	*/
	virtual void	GuiFrameEvents() = 0;

	// fires up the optional GUI event, also returns them if you set wait to true
	// if MSG_PROMPT and wait, returns the prompt string or NULL if aborted
	// if MSG_CDKEY and want, returns the cd key or NULL if aborted
	// network tells wether one should still run the network loop in a wait dialog
	/*
	====================
	[EN] MessageBox: shows a modal dialog (see msgBoxType_t). With wait = true the
	     function does not return until the user responds.
	[RU] MessageBox: показывает модальный диалог (см. msgBoxType_t). При
	     wait = true функция не возвращается, пока пользователь не ответит.
	@param type [EN] kind of dialog / [RU] тип диалога
	@param message [EN] main message text / [RU] основной текст сообщения
	@param title [EN] optional window title / [RU] необязательный заголовок окна
	@param wait [EN] true to wait for the answer / [RU] true, чтобы ждать ответа
	@param fire_yes [EN] optional named event fired on "Yes"/"OK" / [RU] необязательное named-событие при "Yes"/"OK"
	@param fire_no [EN] optional named event fired on "No"/"Cancel" / [RU] необязательное named-событие при "No"/"Cancel"
	@param network [EN] keep the network loop running while the dialog is open / [RU] продолжать сетевой цикл, пока открыт диалог
	@return [EN] prompt/CD-key text, or NULL if the dialog was aborted or nothing was requested / [RU] текст приглашения/CD-ключа или NULL, если диалог прерван или текст не запрашивался
	====================
	*/
	virtual const char *MessageBox( msgBoxType_t type, const char *message, const char *title = NULL, bool wait = false, const char *fire_yes = NULL, const char *fire_no = NULL, bool network = false ) = 0;

	/*
	====================
	[EN] StopBox: closes the message box opened by MessageBox() (if any).
	[RU] StopBox: закрывает окно сообщения, открытое MessageBox() (если оно есть).
	====================
	*/
	virtual void	StopBox( void ) = 0;

	// monitor this download in a progress box to either abort or completion
	/*
	====================
	[EN] DownloadProgressBox: shows a progress dialog for a background download
	     and returns when it finishes or the user aborts it.
	[RU] DownloadProgressBox: показывает окно прогресса для фоновой загрузки и
	     возвращается по её завершении или отмене пользователем.
	@param bgl [EN] background download object being monitored / [RU] объект фоновой загрузки, за которым наблюдают
	@param title [EN] dialog title / [RU] заголовок окна
	@param progress_start [EN] initial progress percentage / [RU] начальный процент прогресса
	@param progress_end [EN] final progress percentage / [RU] конечный процент прогресса
	====================
	*/
	virtual void	DownloadProgressBox( backgroundDownload_t *bgl, const char *title, int progress_start = 0, int progress_end = 100 ) = 0;

	/*
	====================
	[EN] SetPlayingSoundWorld: tells the sound system which sound world is
	     currently audible (session level vs. game world).
	[RU] SetPlayingSoundWorld: сообщает звуковой системе, какой звуковой мир
	     сейчас слышен (уровень сессии или мир игры).
	====================
	*/
	virtual void	SetPlayingSoundWorld() = 0;

	// this is used by the sound system when an OnDemand sound is loaded, so the game action
	// doesn't advance and get things out of sync
	/*
	====================
	[EN] TimeHitch: pauses game time for the given number of milliseconds while
	     an on-demand sound is loaded, keeping game time in sync with real time.
	[RU] TimeHitch: приостанавливает игровое время на указанное число
	     миллисекунд, пока загружается звук по требованию, чтобы игровое время не
	     расходилось с реальным.
	@param msec [EN] time to hold the game clock, in milliseconds / [RU] сколько удерживать игровые часы, в миллисекундах
	====================
	*/
	virtual void	TimeHitch( int msec ) = 0;

	// read and write the cd key data to files
	// doesn't perform any validity checks
	/*
	====================
	[EN] ReadCDKey: loads stored CD-key data from disk into memory (no validation).
	[RU] ReadCDKey: читает сохранённые данные CD-ключа с диска в память (без проверки).
	====================
	*/
	virtual void	ReadCDKey( void ) = 0;
	/*
	====================
	[EN] WriteCDKey: saves the current CD-key data to disk (no validation).
	[RU] WriteCDKey: сохраняет текущие данные CD-ключа на диск (без проверки).
	====================
	*/
	virtual void	WriteCDKey( void ) = 0;

	// returns NULL for if xp is true and xp key is not valid or not present
	/*
	====================
	[EN] GetCDKey: returns the stored CD key string.
	[RU] GetCDKey: возвращает сохранённую строку CD-ключа.
	@param xp [EN] false = base Doom 3 key, true = Resurrection of Evil key / [RU] false = ключ базовой Doom 3, true = ключ Resurrection of Evil
	@return [EN] key text, or NULL when the xp key is missing/invalid / [RU] текст ключа или NULL, если xp-ключ отсутствует/неверен
	====================
	*/
	virtual const char *GetCDKey( bool xp ) = 0;

	// check keys for validity when typed in by the user ( with checksum verification )
	// store the new set of keys if they are found valid
	/*
	====================
	[EN] CheckKey: validates a CD key typed by the user, including its checksum,
	     and stores the accepted keys.
	[RU] CheckKey: проверяет CD-ключ, введённый пользователем, включая
	     контрольную сумму, и сохраняет принятые ключи.
	@param key [EN] key string to validate / [RU] проверяемая строка ключа
	@param netConnect [EN] true when the check happens during a network connect / [RU] true, если проверка идёт при сетевом подключении
	@param offline_valid [EN] per-key result flags for the two keys (base and xp) / [RU] флаги результата для двух ключей (базовый и xp)
	@return [EN] true if the entered key is valid / [RU] true, если введённый ключ корректен
	====================
	*/
	virtual bool	CheckKey( const char *key, bool netConnect, bool offline_valid[ 2 ] ) = 0;

	// verify the current set of keys for validity
	// strict -> keys in state CDKEY_CHECKING state are not ok
	/*
	====================
	[EN] CDKeysAreValid: checks whether the keys currently stored are valid.
	[RU] CDKeysAreValid: проверяет, действительны ли текущие сохранённые ключи.
	@param strict [EN] if true, keys still being checked online count as invalid / [RU] если true, ключи, ещё проверяемые онлайн, считаются недействительными
	@return [EN] true if the keys are usable / [RU] true, если ключами можно пользоваться
	====================
	*/
	virtual bool	CDKeysAreValid( bool strict ) = 0;

	// wipe the key on file if the network check finds it invalid
	/*
	====================
	[EN] ClearCDKey: clears the keys that failed validation (per-key flags in valid).
	[RU] ClearCDKey: стирает ключи, не прошедшие проверку (флаги по каждому ключу в valid).
	@param valid [EN] two flags (base, xp): which keys are valid and should be kept / [RU] два флага (базовый, xp): какие ключи верны и должны остаться
	====================
	*/
	virtual void	ClearCDKey( bool valid[ 2 ] ) = 0;

	// configure gui variables for mainmenu.gui and cd key state
	/*
	====================
	[EN] SetCDKeyGuiVars: pushes CD-key state (valid/invalid/missing) into the
	     GUI variables used by mainmenu.gui.
	[RU] SetCDKeyGuiVars: записывает состояние CD-ключей (верен/неверен/нет)
	     в GUI-переменные, которые использует mainmenu.gui.
	====================
	*/
	virtual void	SetCDKeyGuiVars( void ) = 0;

	/*
	====================
	[EN] WaitingForGameAuth: true while the session is waiting for the master
	     server to answer about key validity.
	[RU] WaitingForGameAuth: true, пока сессия ждёт ответа мастер-сервера о
	     действительности ключей.
	@return [EN] true while auth is pending / [RU] true, пока проверка не завершена
	====================
	*/
	virtual bool	WaitingForGameAuth( void ) = 0;

	// got reply from master about the keys. if !valid, auth_msg given
	/*
	====================
	[EN] CDKeysAuthReply: called with the master server's verdict for the keys.
	[RU] CDKeysAuthReply: вызывается с ответом мастер-сервера о ключах.
	@param valid [EN] true if the keys were accepted / [RU] true, если ключи приняты
	@param auth_msg [EN] message shown to the player when invalid / [RU] сообщение игроку при отказе
	====================
	*/
	virtual void	CDKeysAuthReply( bool valid, const char *auth_msg ) = 0;

	/*
	====================
	[EN] GetCurrentMapName: returns the map currently loaded (or being loaded)
	     by the session, or an empty string if none.
	[RU] GetCurrentMapName: возвращает карту, загруженную (или загружаемую)
	     сессией, или пустую строку, если карты нет.
	@return [EN] map name text / [RU] имя карты текстом
	====================
	*/
	virtual const char *GetCurrentMapName( void ) = 0;

	/*
	====================
	[EN] GetSaveGameVersion: returns the save-game format version constant of
	     this build (used to recognise compatible/incompatible saves).
	[RU] GetSaveGameVersion: возвращает константу версии формата сохранений
	     этой сборки (по ней распознаются совместимые и несовместимые сохранения).
	@return [EN] save-game version number / [RU] номер версии сохранений
	====================
	*/
	virtual int		GetSaveGameVersion( void ) = 0;

	// The render world and sound world used for this session.
	idRenderWorld *	rw;			// [EN] render world of the current map/session / [RU] render world текущей карты/сессии
	idSoundWorld *	sw;			// [EN] sound world of the current map/session / [RU] sound world текущей карты/сессии

	// The renderer and sound system will write changes to writeDemo.
	// Demos can be recorded and played at the same time when splicing.
	idDemoFile *	readDemo;		// [EN] demo file being played back, or NULL / [RU] воспроизводимый файл демки или NULL
	idDemoFile *	writeDemo;		// [EN] demo file being recorded, or NULL / [RU] записываемый файл демки или NULL
	int				renderdemoVersion;	// [EN] render-demo format version being read/written / [RU] версия формата render-демки при чтении/записи
};

extern	idSession *	session;

#endif /* !__SESSION_H__ */
