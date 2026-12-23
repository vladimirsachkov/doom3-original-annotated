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
[EN] File overview (UserInterfaceLocal.h): the engine's local GUI interface
     and its manager. idUserInterfaceLocal owns one .gui screen (HUD, PDA,
     menus, arcade mini-games): its state variables, root desktop window, input
     handling, drawing and save/demo persistence. Everything here affects what
     the player sees and clicks in the interface, not the 3D world directly.
[RU] Обзор файла (UserInterfaceLocal.h): локальный интерфейс GUI движка и его
     менеджер. idUserInterfaceLocal владеет одним .gui-экраном (HUD, PDA, меню,
     аркадные мини-игры): его переменными состояния, корневым окном desktop,
     обработкой ввода, отрисовкой и сохранением в сейвы/демо. Всё здесь влияет
     на то, что игрок видит и нажимает в интерфейсе, а не на 3D-мир напрямую.
=============================================================================
*/
// [EN] Forward declaration: idWindow is the base UI window type stored in the desktop tree. / [RU] Предварительное объявление: idWindow — базовый тип окна, из которого строится дерево desktop.
class idWindow;

/*
====================
idUserInterfaceLocal
[EN] One live GUI screen instance. Owns the root idWindow (desktop) and state
     dictionary, exposes methods used by game code to show HUD/menus/PDA,
     process input, evaluate scripts, redraw and persist state in saves/demos.
[RU] Один живой экземпляр GUI-экрана. Владеет корневым окном idWindow (desktop)
     и словарём состояния, даёт игровому коду методы для HUD/меню/PDA, обработки
     ввода, вычисления скриптов, перерисовки и сохранения состояния в сейвы/демо.
====================
*/
class idUserInterfaceLocal : public idUserInterface {
	// [EN] Friend manager: idUserInterfaceManagerLocal manages lifetime/caching and may access private fields. / [RU] Дружественный менеджер: idUserInterfaceManagerLocal управляет временем жизни/кэшем и доступом к закрытым полям.
	friend class idUserInterfaceManagerLocal;
public:
	// [EN] Constructor: initializes an empty GUI (no desktop, inactive, not interactive, refcount 1) until InitFromFile loads a .gui file. / [RU] Конструктор: создаёт пустой GUI (нет desktop, неактивен, не интерактивен, счётчик ссылок 1) до загрузки .gui-файла в InitFromFile.
								idUserInterfaceLocal();
	// [EN] Destructor: frees the desktop window tree and all GUI resources when the instance is released. / [RU] Деструктор: освобождает дерево окон desktop и ресурсы GUI при удалении экземпляра.
	virtual						~idUserInterfaceLocal();

	// [EN] Name: returns the GUI's source/name string, used by the manager to match .gui files and by precache commands. / [RU] Name: возвращает строку имени/источника GUI; менеджер сопоставляет её с .gui-файлами, а команды precache используют для загрузки.
	virtual const char *		Name() const;
	// [EN] Comment: returns the GUI comment/description string from its state/definition, for debugging and tools. / [RU] Comment: возвращает строку комментария/описания GUI из состояния/определения для отладки и инструментов.
	virtual const char *		Comment() const;
	// [EN] IsInteractive: true if this GUI accepts player input (menus/PDA); false for HUD-only overlays. / [RU] IsInteractive: true, если GUI принимает ввод игрока (меню/PDA); false для HUD-оверлеев.
	virtual bool				IsInteractive() const;
	/*
	[EN] InitFromFile: loads and parses a .gui file into a desktop window tree and
	     prepares state variables; rebuild reloads an existing interface, cache allows
	     reusing cached GUI definitions. Broken files return false and leave no UI.
	[RU] InitFromFile: загружает и разбирает .gui-файл в дерево окон и готовит
	     переменные состояния; rebuild пересобирает существующий интерфейс, cache
	     разрешает кэширование. При ошибке возвращает false и не создаёт UI.
	@param qpath [EN] Virtual path to the .gui file / [RU] Виртуальный путь к .gui-файлу
	@param rebuild [EN] True to rebuild existing window tree / [RU] true — пересобрать дерево окон
	@param cache [EN] True to allow cached GUI data reuse / [RU] true — разрешить кэш GUI
	@return [EN] True on successful load/parse / [RU] true при успешной загрузке/разборе
	*/
	virtual bool				InitFromFile( const char *qpath, bool rebuild = true, bool cache = true );
	/*
	[EN] HandleEvent: forwards an input event to the desktop window tree, evaluates
	     scripts and returns a command string (if any) to the game. set updateVisuals
	     when the player sees a change. This is how mouse/keyboard drive menus/HUD.
	[RU] HandleEvent: передаёт событие ввода дереву окон, выполняет скрипты и
	     возвращает игровому коду строку команды (если есть). Ставит updateVisuals,
	     если картинка изменилась. Так мышь/клавиатура управляют меню/HUD.
	@param event [EN] Input event to process / [RU] Событие ввода
	@param time [EN] Current GUI time in ms / [RU] Текущее время GUI в мс
	@param updateVisuals [EN] Output: true if redraw is needed / [RU] Выход: true, если нужна перерисовка
	@return [EN] Command queued by the UI, or empty / [RU] Команда от UI или пустая строка
	*/
	virtual const char *		HandleEvent( const sysEvent_t *event, int time, bool *updateVisuals );
	/*
	[EN] HandleNamedEvent: dispatches a named GUI event (e.g. button action or
	     script event) to the desktop tree so windows run their named handlers.
	[RU] HandleNamedEvent: рассылает именованное событие GUI (например, действие
	     кнопки или скриптовое событие) дереву окон, чтобы они выполнили обработчики.
	@param namedEvent [EN] Event name defined in .gui / [RU] Имя события из .gui
	*/
	virtual void				HandleNamedEvent( const char* namedEvent );
	/*
	[EN] Redraw: updates the desktop tree at the given time (animations, scripts,
	     state evaluation) and draws the whole interface; affects only what is on
	     screen, including HUD and open menus.
	[RU] Redraw: обновляет дерево окон на указанное время (анимации, скрипты,
	     вычисление состояния) и рисует весь интерфейс; влияет только на экран,
	     включая HUD и открытые меню.
	@param time [EN] Current GUI time in ms / [RU] Текущее время GUI в мс
	*/
	virtual void				Redraw( int time );
	// [EN] DrawCursor: draws the current mouse cursor image at cursorX/cursorY on the interface; visual only. / [RU] DrawCursor: рисует изображение курсора мыши в cursorX/cursorY поверх интерфейса; только визуально.
	virtual void				DrawCursor();
	// [EN] State: returns the dictionary of GUI state variables (strings) that scripts/windows read and write; game code mirrors HUD/menu data through it. / [RU] State: возвращает словарь строковых переменных состояния GUI, которые читают и пишут скрипты/окна; игровой код передаёт через него данные HUD/меню.
	virtual const idDict &		State() const;
	/* [EN] DeleteStateVar: removes one GUI state variable by name so old values no longer drive scripts/HUD. [RU] DeleteStateVar: удаляет переменную состояния GUI по имени, чтобы старое значение не влияло на скрипты/HUD. @param varName [EN] State variable name / [RU] Имя переменной состояния */
	virtual void				DeleteStateVar( const char *varName );
	/* [EN] SetStateString: sets a GUI state variable to a string value; scripts/HUD read it on next redraw. [RU] SetStateString: задаёт строковое значение переменной состояния GUI; скрипты/HUD прочитают его при следующей перерисовке. @param varName [EN] Variable name / [RU] Имя переменной @param value [EN] New string value / [RU] Новое строковое значение */
	virtual void				SetStateString( const char *varName, const char *value );
	/* [EN] SetStateBool: sets a boolean GUI state variable (stored as string); controls HUD/menu conditions. [RU] SetStateBool: задаёт булеву переменную состояния GUI (хранится строкой); управляет условиями HUD/меню. @param varName [EN] Variable name / [RU] Имя переменной @param value [EN] New boolean value / [RU] Новое булево значение */
	virtual void				SetStateBool( const char *varName, const bool value );
	/* [EN] SetStateInt: sets an integer GUI state variable (e.g. health/ammo shown on HUD); scripts use it in expressions. [RU] SetStateInt: задаёт целочисленную переменную состояния GUI (например, здоровье/патроны на HUD); скрипты используют её в выражениях. @param varName [EN] Variable name / [RU] Имя переменной @param value [EN] New integer value / [RU] Новое целое значение */
	virtual void				SetStateInt( const char *varName, const int value );
	/* [EN] SetStateFloat: sets a floating-point GUI state variable; used for timers/bars/values with fractions. [RU] SetStateFloat: задаёт дробную переменную состояния GUI; используется для таймеров/полос/значений с дробной частью. @param varName [EN] Variable name / [RU] Имя переменной @param value [EN] New float value / [RU] Новое дробное значение */
	virtual void				SetStateFloat( const char *varName, const float value );

	// [EN] Existing comment translation: section below reads GUI state variables with defaults. / [RU] Перевод существующего комментария: ниже чтение переменных состояния GUI со значениями по умолчанию.
	// Gets a gui state variable
	/* [EN] GetStateString: reads a state variable as a string, returning defaultString when absent; used by menus/game code to display text. [RU] GetStateString: читает переменную состояния как строку или возвращает defaultString, если её нет; используется меню/кодом для показа текста. @param varName [EN] Variable name / [RU] Имя переменной @param defaultString [EN] Fallback if missing / [RU] Значение по умолчанию @return [EN] String value / [RU] Строковое значение */
	virtual const char*			GetStateString( const char *varName, const char* defaultString = "" ) const;
	/* [EN] GetStateBool: reads a state variable as boolean (nonzero = true), with fallback defaultString; used for toggles/states in UI. [RU] GetStateBool: читает переменную как bool (не ноль = true) с запасным defaultString; используется для переключателей/состояний UI. @param varName [EN] Variable name / [RU] Имя переменной @param defaultString [EN] Fallback text / [RU] Запасной текст @return [EN] Parsed boolean / [RU] Разобранный bool */
	virtual bool				GetStateBool( const char *varName, const char* defaultString = "0" ) const;
	/* [EN] GetStateInt: reads a state variable as int, with fallback defaultString; used for counters, selections and HUD numbers. [RU] GetStateInt: читает переменную как int с запасным defaultString; используется для счётчиков, выбора и чисел HUD. @param varName [EN] Variable name / [RU] Имя переменной @param defaultString [EN] Fallback text / [RU] Запасной текст @return [EN] Parsed integer / [RU] Разобранное целое */
	virtual int					GetStateInt( const char *varName, const char* defaultString = "0" ) const;
	/* [EN] GetStateFloat: reads a state variable as float, with fallback defaultString; used for timers/bars and fraction values. [RU] GetStateFloat: читает переменную как float с запасным defaultString; используется для таймеров/полос и дробных значений. @param varName [EN] Variable name / [RU] Имя переменной @param defaultString [EN] Fallback text / [RU] Запасной текст @return [EN] Parsed float / [RU] Разобранное дробное число */
	virtual float				GetStateFloat( const char *varName, const char* defaultString = "0" ) const;

	/* [EN] StateChanged: notifies the desktop tree that state variables changed at given time; redraw forces visuals update. Makes HUD/menus recalculate expressions and redraw. [RU] StateChanged: уведомляет дерево окон об изменении переменных состояния в указанное время; redraw заставляет обновить картинку. Заставляет HUD/меню пересчитать выражения и перерисоваться. @param time [EN] GUI time in ms / [RU] Время GUI в мс @param redraw [EN] True to request visual redraw / [RU] true — запросить перерисовку */
	virtual void				StateChanged( int time, bool redraw );
	/* [EN] Activate(activate,time): marks this GUI active/inactive and lets the desktop run its activate script; returns a command string produced by the UI (if any). Opening a menu often triggers sounds/commands this way. [RU] Activate(activate,time): помечает GUI активным/неактивным и запускает activate-скрипт desktop; возвращает команду от UI (если есть). При открытии меню часто запускаются звуки/команды. @param activate [EN] True when opening/activating / [RU] true при открытии/активации @param time [EN] GUI time in ms / [RU] Время GUI в мс @return [EN] Command string from activation / [RU] Строка команды от активации */
	virtual const char *		Activate( bool activate, int time );
	/* [EN] Trigger(time): runs the desktop window's trigger logic/scripts at the given time (e.g. animated/auto-triggered GUI actions); affects what the interface does next. [RU] Trigger(time): запускает trigger-логику/скрипты корневого окна на указанное время (например, авто-срабатывания GUI); влияет на следующие действия интерфейса. @param time [EN] GUI time in ms / [RU] Время GUI в мс */
	virtual void				Trigger( int time );
	/* [EN] ReadFromDemoFile: restores GUI state dictionary, desktop window tree and cursor from a demo recording so menus/HUD match playback; no effect on level geometry. [RU] ReadFromDemoFile: восстанавливает словарь состояния, дерево окон и курсор из записи демо, чтобы меню/HUD совпадали с воспроизведением; геометрия уровня не затрагивается. @param f [EN] Demo file / [RU] Файл демо */
	virtual void				ReadFromDemoFile( class idDemoFile *f );
	/* [EN] WriteToDemoFile: saves GUI state, desktop tree and cursor into a demo recording so playback reproduces interface changes. [RU] WriteToDemoFile: сохраняет состояние GUI, дерево окон и курсор в запись демо, чтобы воспроизведение повторило изменения интерфейса. @param f [EN] Demo file / [RU] Файл демо */
	virtual void				WriteToDemoFile( class idDemoFile *f );
	/* [EN] WriteToSaveGame: saves the GUI state dictionary and desktop window state into a savegame so loading restores HUD/PDA/menus; returns false on write failure. [RU] WriteToSaveGame: сохраняет словарь состояния и состояние окон в сохранение, чтобы загрузка вернула HUD/PDA/меню; возвращает false при ошибке записи. @param savefile [EN] Save file / [RU] Файл сохранения @return [EN] True on success / [RU] true при успехе */
	virtual bool				WriteToSaveGame( idFile *savefile ) const;
	/* [EN] ReadFromSaveGame: restores GUI state and desktop windows from a savegame, bringing back the saved HUD/menu state; returns false on read failure. [RU] ReadFromSaveGame: восстанавливает состояние GUI и окна из сохранения, возвращая сохранённое состояние HUD/меню; возвращает false при ошибке чтения. @param savefile [EN] Save file / [RU] Файл сохранения @return [EN] True on success / [RU] true при успехе */
	virtual bool				ReadFromSaveGame( idFile *savefile );
	// [EN] SetKeyBindingNames: refreshes labels showing current key bindings by walking the desktop tree; affects what keys are displayed in settings/help menus. / [RU] SetKeyBindingNames: обновляет подписи клавиш, обходя дерево окон; влияет на отображение клавиш в меню настроек/помощи.
	virtual void				SetKeyBindingNames( void );
	// [EN] IsUniqued: true if this GUI must stay a unique instance (not shared/cached) because it holds per-use state like an interactive menu. / [RU] IsUniqued: true, если GUI должен оставаться уникальным экземпляром (не общим/кэшируемым), т.к. хранит состояние конкретного использования вроде интерактивного меню.
	virtual bool				IsUniqued() const { return uniqued; };
	/* [EN] SetUniqued: marks whether the manager should treat this GUI as unique (not shared between callers); controls instance lifetime/caching. [RU] SetUniqued: задаёт, считать ли GUI уникальным (не делиться между вызывающими); управляет временем жизни/кэшированием экземпляра. @param b [EN] True for unique / [RU] true — уникальный */
	virtual void				SetUniqued( bool b ) { uniqued = b; };
	/* [EN] SetCursor: moves the GUI cursor to (x,y) in virtual screen coordinates; affects hover/highlight and click target in menus/HUD. [RU] SetCursor: перемещает курсор GUI в (x,y) виртуальных координат; влияет на наведение/подсветку и цель клика в меню/HUD. @param x [EN] Cursor X / [RU] Координата X @param y [EN] Cursor Y / [RU] Координата Y */
	virtual void				SetCursor( float x, float y );

	// [EN] CursorX: returns cursor X in GUI coordinates; used by widgets and mini-games for aiming/clicking. / [RU] CursorX: возвращает X курсора в координатах GUI; используется виджетами и мини-играми для прицеливания/кликов.
	virtual float				CursorX() { return cursorX; }
	// [EN] CursorY: returns cursor Y in GUI coordinates; used by widgets and mini-games for aiming/clicking. / [RU] CursorY: возвращает Y курсора в координатах GUI; используется виджетами и мини-играми для прицеливания/кликов.
	virtual float				CursorY() { return cursorY; }

	// [EN] Size: estimates memory used by this GUI in bytes; used by ListGuis/debug memory accounting, not gameplay. / [RU] Size: оценивает память GUI в байтах; используется в ListGuis/учёте памяти, не влияет на геймплей.
	size_t						Size();

	// [EN] GetStateDict: returns a mutable pointer to the state variable dictionary for game code to read/write HUD/menu values directly. / [RU] GetStateDict: возвращает изменяемый указатель на словарь состояния для прямого чтения/записи значений HUD/меню игровым кодом.
	idDict *					GetStateDict() { return &state; }

	// [EN] GetSourceFile: returns virtual path of the .gui file this interface was loaded from; used for matching/reloading and diagnostics. / [RU] GetSourceFile: возвращает виртуальный путь .gui-файла, из которого загружен интерфейс; для сопоставления/перезагрузки и диагностики.
	const char *				GetSourceFile( void ) const { return source; }
	// [EN] GetTimeStamp: returns file modification timestamp when the GUI was loaded; used by Reload to detect changed .gui files. / [RU] GetTimeStamp: возвращает метку времени файла при загрузке GUI; Reload использует её для поиска изменённых .gui-файлов.
	ID_TIME_T						GetTimeStamp( void ) const { return timeStamp; }

	// [EN] GetDesktop: returns the root idWindow that contains all widgets of this GUI; used to add windows/find children/send events. / [RU] GetDesktop: возвращает корневое окно idWindow со всеми виджетами GUI; используется для добавления окон/поиска детей/событий.
	idWindow *					GetDesktop() const { return desktop; }
	/* [EN] SetBindHandler: sets the window that handles key binding capture/display for this GUI; affects rebinding controls in settings. [RU] SetBindHandler: задаёт окно, обрабатывающее назначение/показ клавиш для этого GUI; влияет на переназначение управления в настройках. @param win [EN] Window to act as bind handler / [RU] Окно-обработчик привязок */
	void						SetBindHandler( idWindow *win ) { bindHandler = win; }
	// [EN] Active: true when this GUI is currently activated/visible to the player (set by Activate); game code uses it to know if menu/HUD is open. / [RU] Active: true, когда GUI активирован/видим игроку (ставится Activate); игровой код проверяет, открыто ли меню/HUD.
	bool						Active() const { return active; }
	// [EN] GetTime: returns current GUI time in milliseconds; used by animations, timers and mini-games. / [RU] GetTime: возвращает текущее время GUI в миллисекундах; используется анимациями, таймерами и мини-играми.
	int							GetTime() const { return time; }
	/* [EN] SetTime: sets GUI time in milliseconds (called when interface runs); drives animations/timers with the supplied time. [RU] SetTime: задаёт время GUI в миллисекундах (вызывается при работе интерфейса); двигает анимации/таймеры на переданное время. @param _time [EN] New time in ms / [RU] Новое время в мс */
	void						SetTime( int _time ) { time = _time; }

	// [EN] ClearRefs: resets reference count to 0; called by the manager at level load to mark unreferenced GUIs for purging. / [RU] ClearRefs: сбрасывает счётчик ссылок в 0; менеджер вызывает при загрузке уровня, помечая неиспользуемые GUI на удаление.
	void						ClearRefs() { refs = 0; }
	// [EN] AddRef: increments reference count when another caller shares this GUI instance. / [RU] AddRef: увеличивает счётчик ссылок, когда ещё один вызывающий использует этот экземпляр GUI.
	void						AddRef() { refs++; }
	// [EN] GetRefs: returns reference count; manager keeps shared GUIs alive while refs > 0 and purges unreferenced ones. / [RU] GetRefs: возвращает счётчик ссылок; менеджер держит общие GUI при refs > 0 и удаляет неиспользуемые.
	int							GetRefs() { return refs; }

	/* [EN] RecurseSetKeyBindingNames: recursively updates key-binding labels in a window subtree; makes settings/help screens show current control keys. [RU] RecurseSetKeyBindingNames: рекурсивно обновляет подписи привязок клавиш в поддереве окон; меню настроек/помощи показывает актуальные клавиши. @param window [EN] Subtree root / [RU] Корень поддерева */
	void						RecurseSetKeyBindingNames( idWindow *window );
	// [EN] GetPendingCmd: returns reference to command string queued by GUI scripts to be executed by the game; game consumes it after interface updates. / [RU] GetPendingCmd: возвращает ссылку на строку команды от скриптов GUI, которую должно выполнить игра; игра забирает её после обновления интерфейса.
	idStr						&GetPendingCmd() { return pendingCmd; };
	// [EN] GetReturnCmd: returns reference to command string produced by the last handled UI event and returned to the caller; used by game code to react to buttons. / [RU] GetReturnCmd: возвращает ссылку на строку команды от последнего события UI, переданную вызывающему; игровой код реагирует на кнопки.
	idStr						&GetReturnCmd() { return returnCmd; };

private:
	// [EN] True while this GUI is activated/displayed; toggled by Activate and checked via Active(). / [RU] true, пока GUI активирован/показан; меняется в Activate и проверяется через Active().
	bool						active;
	// [EN] True while InitFromFile/loading is in progress; prevents re-entrant side effects during parsing. / [RU] true, пока идёт InitFromFile/загрузка; предотвращает побочные эффекты при разборе.
	bool						loading;
	// [EN] True if this GUI accepts player input (menu/PDA); false for non-interactive HUD overlays. / [RU] true, если GUI принимает ввод игрока (меню/PDA); false для неинтерактивных HUD-оверлеев.
	bool						interactive;
	// [EN] True if this GUI instance must not be shared/cached (unique instance); used by FindGui/SetUniqued. / [RU] true, если экземпляр GUI нельзя делать общим/кэшируемым (уникальный); используется в FindGui/SetUniqued.
	bool						uniqued;

	// [EN] Dictionary of GUI state variables (string key/value) read by widgets/scripts and saved in savegames/demos. / [RU] Словарь переменных состояния GUI (строковые ключ/значение), читаемый виджетами/скриптами и сохраняемый в сейвы/демо.
	idDict						state;
	// [EN] Root window of this GUI (owns all child widgets); NULL until InitFromFile builds it. Draw/input/scripts start here. / [RU] Корневое окно GUI (владеет всеми дочерними виджетами); NULL до сборки в InitFromFile. Отрисовка/ввод/скрипты начинаются здесь.
	idWindow *					desktop;
	// [EN] Optional window handling key binding capture/display; NULL when no key-rebinding UI is active. / [RU] Необязательное окно, обрабатывающее назначение/показ клавиш; NULL, если переназначение клавиш не активно.
	idWindow *					bindHandler;

	// [EN] Virtual path of the .gui source file; manager matches it to find/cache/reload this GUI. / [RU] Виртуальный путь исходного .gui-файла; менеджер сопоставляет его для поиска/кэша/перезагрузки GUI.
	idStr						source;
	// [EN] Command/string produced when the GUI is activated/deactivated; returned by Activate. / [RU] Команда/строка, полученная при активации/деактивации GUI; возвращается из Activate.
	idStr						activateStr;
	// [EN] Command queued by UI scripts for the game to execute after interface processing (e.g. start game, open menu). / [RU] Команда, поставленная скриптами UI для выполнения игрой после обработки интерфейса (например, старт игры, открытие меню).
	idStr						pendingCmd;
	// [EN] Command string returned by the last UI event/action to the caller; read via GetReturnCmd. / [RU] Строка команды от последнего события/действия UI для вызывающего; читается через GetReturnCmd.
	idStr						returnCmd;
	// [EN] File modification time of source .gui; Reload compares it to detect changed files. / [RU] Время изменения исходного .gui; Reload сравнивает его для поиска изменённых файлов.
	ID_TIME_T						timeStamp;

	// [EN] Cursor X in virtual GUI coordinates; set by SetCursor/mouse input and used by widgets/mini-games. / [RU] Координата X курсора в виртуальных координатах GUI; задаётся SetCursor/вводом мыши и используется виджетами/мини-играми.
	float						cursorX;
	// [EN] Cursor Y in virtual GUI coordinates; set by SetCursor/mouse input and used by widgets/mini-games. / [RU] Координата Y курсора в виртуальных координатах GUI; задаётся SetCursor/вводом мыши и используется виджетами/мини-играми.
	float						cursorY;

	// [EN] Current GUI time in milliseconds; drives animations/scripts/timers and is set by the engine each frame. / [RU] Текущее время GUI в миллисекундах; двигает анимации/скрипты/таймеры и задаётся движком каждый кадр.
	int							time;

	// [EN] Reference count for shared GUI instances; increased by AddRef, checked by the manager for purging. / [RU] Счётчик ссылок для общих экземпляров GUI; увеличивается AddRef и проверяется менеджером при очистке.
	int							refs;
};

/*
====================
idUserInterfaceManagerLocal
[EN] Global GUI manager: initializes the device context, keeps lists of loaded
     GUIs/demo GUIs, allocates/frees interface and list objects, finds or reloads
     .gui screens, and purges unreferenced ones between levels. Controls memory and
     lifetime of all HUD/menu/PDA interfaces, not 3D gameplay.
[RU] Глобальный менеджер GUI: инициализирует контекст устройства, хранит списки
     загруженных GUI/демо-GUI, выделяет/освобождает интерфейсы и списки, ищет или
     перезагружает .gui-экраны и удаляет неиспользуемые между уровнями. Управляет
     памятью и временем жизни всех HUD/меню/PDA, а не 3D-геймплеем.
====================
*/
class idUserInterfaceManagerLocal : public idUserInterfaceManager {
	// [EN] Friend GUI class: idUserInterfaceLocal may access manager internals (lists of GUIs, callbacks). / [RU] Дружественный класс GUI: idUserInterfaceLocal может обращаться к внутренностям менеджера (спискам GUI, колбэкам).
	friend class idUserInterfaceLocal;

public:
	// [EN] Init: sets default 640x480 virtual screen rect and initializes the 2D device context/fonts; called once at engine UI startup. / [RU] Init: задаёт экранный прямоугольник 640x480 и инициализирует 2D-контекст/шрифты; вызывается один раз при старте UI.
	virtual void				Init();
	// [EN] Shutdown: deletes all loaded GUI and demo GUI objects and shuts down the device context; frees UI resources on engine exit. / [RU] Shutdown: удаляет все загруженные GUI и демо-GUI и закрывает контекст устройства; освобождает ресурсы UI при выходе.
	virtual void				Shutdown();
	/* [EN] Touch: loads a GUI file once (cache warm-up) so later use does not hitch; the allocated instance is intentionally not deleted in this version. [RU] Touch: загружает .gui-файл для прогрева кэша, чтобы позднее не было рывка; созданный экземпляр в этой версии намеренно не удаляется. @param name [EN] Virtual path of .gui file / [RU] Виртуальный путь .gui-файла */
	virtual void				Touch( const char *name );
	/* [EN] WritePrecacheCommands: writes 'touchGui <name>' commands for every loaded GUI into a file so another run/level preloads them; used by precache system, no direct gameplay effect. [RU] WritePrecacheCommands: записывает команды 'touchGui <name>' для каждого загруженного GUI в файл, чтобы другой запуск/уровень прогрел их заранее; часть precache, на геймплей напрямую не влияет. @param f [EN] File receiving commands / [RU] Файл для команд */
	virtual void				WritePrecacheCommands( idFile *f );
	/* [EN] SetSize: forwards virtual screen width/height to the device context; changes scaling/layout of all menus/HUD on resolution change. [RU] SetSize: передаёт виртуальные ширину/высоту экрана в контекст устройства; меняет масштаб/раскладку всех меню/HUD при смене разрешения. @param width [EN] Virtual width / [RU] Виртуальная ширина @param height [EN] Virtual height / [RU] Виртуальная высота */
	virtual void				SetSize( float width, float height );
	// [EN] BeginLevelLoad: marks non-menu GUIs for potential purge by clearing their refs before a level loads; menu GUIs stay cached. Frees memory without losing main menus. / [RU] BeginLevelLoad: помечает неменюшные GUI на удаление, сбрасывая их ссылки перед загрузкой уровня; меню остаются в кэше. Освобождает память, не теряя главных меню.
	virtual void				BeginLevelLoad();
	// [EN] EndLevelLoad: deletes GUIs still unreferenced after level load unless a material still uses them as GlobalGui; controls HUD/menu memory after level start. / [RU] EndLevelLoad: удаляет GUI с нулевыми ссылками после загрузки уровня, если материал ещё не использует их как GlobalGui; управляет памятью HUD/меню после старта уровня.
	virtual void				EndLevelLoad();
	/* [EN] Reload: reparses loaded .gui files from disk; all=true reloads every GUI, all=false only changed timestamps. Developer hot-reload for UI files; affects open menus/HUD next redraw. [RU] Reload: перечитывает загруженные .gui-файлы с диска; all=true перезагружает все, all=false только изменённые по времени. Горячая перезагрузка UI для разработчика; влияет на открытые меню/HUD при следующей перерисовке. @param all [EN] True to reload all GUIs / [RU] true — перезагрузить все GUI */
	virtual void				Reload( bool all );
	// [EN] ListGuis: prints loaded GUIs (size, refs, unique/copy, source, transitions) to console; developer diagnostic only. / [RU] ListGuis: печатает загруженные GUI (размер, ссылки, уникальные/копии, источник, переходы) в консоль; только отладочная диагностика.
	virtual void				ListGuis() const;
	/* [EN] CheckGui: returns true if the .gui file at qpath exists and can be opened; used to validate paths/availability before loading. [RU] CheckGui: возвращает true, если .gui-файл по qpath существует и открывается; проверка пути/доступности перед загрузкой. @param qpath [EN] Virtual path to .gui / [RU] Виртуальный путь .gui @return [EN] True if file exists / [RU] true, если файл есть */
	virtual bool				CheckGui( const char *qpath ) const;
	// [EN] Alloc: creates a new empty idUserInterfaceLocal instance for the manager to initialize; caller (manager) owns it. / [RU] Alloc: создаёт новый пустой idUserInterfaceLocal для инициализации менеджером; владелец — менеджер/вызывающий.
	virtual idUserInterface *	Alloc( void ) const;
	/* [EN] DeAlloc: finds the GUI in the manager list and deletes it; removes it from cache so it no longer consumes memory. [RU] DeAlloc: находит GUI в списке менеджера и удаляет его; убирает из кэша, освобождая память. @param gui [EN] Interface to free / [RU] Освобождаемый интерфейс */
	virtual void				DeAlloc( idUserInterface *gui );
	/*
	[EN] FindGui: returns cached GUI matching qpath, optionally loads it, creates a
	     unique instance when needed (interactive/forceUnique), and increments refs.
	     Game code uses this to open menus/HUD/PDA screens.
	[RU] FindGui: возвращает кэшированный GUI по qpath, при необходимости загружает
	     его, создаёт уникальный экземпляр (интерактивный/forceUnique) и увеличивает
	     счётчик ссылок. Игровой код открывает так меню/HUD/PDA.
	@param qpath [EN] Virtual path to .gui / [RU] Виртуальный путь .gui
	@param autoLoad [EN] Load file if not cached / [RU] Загрузить файл, если нет в кэше
	@param needInteractive [EN] Request an interactive/unique instance / [RU] Запросить интерактивный/уникальный экземпляр
	@param forceUnique [EN] Force a separate copy / [RU] Принудительно создать отдельную копию
	@return [EN] GUI interface or NULL / [RU] Интерфейс GUI или NULL
	*/
	virtual idUserInterface *	FindGui( const char *qpath, bool autoLoad = false, bool needInteractive = false, bool forceUnique = false );
	/* [EN] FindDemoGui: finds a GUI previously registered during demo playback by source path; used by demo reader to reuse created GUI screens. [RU] FindDemoGui: находит GUI, зарегистрированный при проигрывании демо, по пути источника; используется для переиспользования экранов в демо. @param qpath [EN] Virtual path of .gui / [RU] Виртуальный путь .gui @return [EN] Demo GUI or NULL / [RU] Демо-GUI или NULL */
	virtual idUserInterface *	FindDemoGui( const char *qpath );
	// [EN] AllocListGUI: creates a new local list model (idListGUILocal) for game code to populate lists in menus/PDA; caller frees with FreeListGUI. / [RU] AllocListGUI: создаёт новую локальную модель списка (idListGUILocal) для наполнения списков меню/PDA; вызывающий освобождает через FreeListGUI.
	virtual	idListGUI *			AllocListGUI( void ) const;
	/* [EN] FreeListGUI: deletes a list model previously returned by AllocListGUI, freeing its item texts and ids. [RU] FreeListGUI: удаляет модель списка, созданную AllocListGUI, освобождая тексты и id элементов. @param listgui [EN] List model to free / [RU] Освобождаемая модель списка */
	virtual void				FreeListGUI( idListGUI *listgui );

private:
	// [EN] Virtual screen rectangle (default 0,0,640,480) used for coordinate conversion; changes layout of interface. / [RU] Прямоугольник виртуального экрана (по умолчанию 0,0,640,480) для преобразования координат; задаёт раскладку интерфейса.
	idRectangle					screenRect;
	// [EN] Shared 2D device context/font renderer used by all local GUIs to draw text, rectangles and materials; owned by the manager. / [RU] Общий 2D-контекст устройства/шрифтов, которым все локальные GUI рисуют текст, прямоугольники и материалы; принадлежит менеджеру.
	idDeviceContext				dc;

	// [EN] List of all allocated/loaded GUI instances; manager searches it in FindGui and frees contents in Shutdown. / [RU] Список всех выделенных/загруженных GUI; менеджер ищет в нём в FindGui и освобождает содержимое в Shutdown.
	idList<idUserInterfaceLocal*> guis;
	// [EN] List of GUIs created during demo playback; used by FindDemoGui to reuse them instead of reloading .gui files. / [RU] Список GUI, созданных при проигрывании демо; FindDemoGui переиспользует их вместо перезагрузки .gui-файлов.
	idList<idUserInterfaceLocal*> demoGuis;

};
