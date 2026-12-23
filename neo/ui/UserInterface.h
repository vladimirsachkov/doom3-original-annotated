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
[EN] File overview (UserInterface.h): abstract interfaces for GUI screens
     (idUserInterface) and their manager (idUserInterfaceManager), plus the
     global uiManager pointer. Game code talks to HUD/PDA/menus/mini-games
     through these methods: load .gui files, feed input, read/write state,
     redraw and save. They affect what the player sees and clicks in the UI,
     not the 3D game world directly.
[RU] Обзор файла (UserInterface.h): абстрактные интерфейсы экранов GUI
     (idUserInterface) и их менеджера (idUserInterfaceManager), а также глобальный
     указатель uiManager. Игровой код работает с HUD/PDA/меню/мини-играми через
     эти методы: загрузка .gui, ввод, чтение/запись состояния, перерисовка и
     сохранение. Влияют на то, что игрок видит и нажимает в UI, а не на 3D-мир.
=============================================================================
*/
#ifndef __USERINTERFACE_H__
#define __USERINTERFACE_H__

/*
===============================================================================

	Draws an interactive 2D surface.
	Used for all user interaction with the game.

===============================================================================
*/

// [EN] Forward declaration: idFile is used for savegame read/write parameters. / [RU] Предварительное объявление: idFile используется в параметрах сохранения/чтения сейвов.
class idFile;
// [EN] Forward declaration: idDemoFile is used for demo recording/playback parameters. / [RU] Предварительное объявление: idDemoFile используется в параметрах записи/проигрывания демо.
class idDemoFile;


/*
====================
idUserInterface
[EN] Abstract GUI screen interface used everywhere game code shows HUD, menus
     or PDA. Concrete implementation is idUserInterfaceLocal. It controls UI
     state variables, input handling, drawing, scripts, demo/save persistence
     and cursor; changes are limited to the interface layer.
[RU] Абстрактный интерфейс GUI-экрана, через который игровой код показывает HUD,
     меню или PDA. Конкретная реализация — idUserInterfaceLocal. Управляет
     переменными состояния, вводом, отрисовкой, скриптами, демо/сохранениями и
     курсором; изменения касаются только слоя интерфейса.
====================
*/
class idUserInterface {
public:
	// [EN] Virtual destructor: lets the manager delete concrete GUI screens through idUserInterface*. / [RU] Виртуальный деструктор: позволяет менеджеру удалять экраны GUI через idUserInterface*.
	virtual						~idUserInterface() {};

								// Returns the name of the gui.
	// [EN] Name: returns the GUI name (source file/path) used for identification/precache; overridden by local UI. / [RU] Name: возвращает имя GUI (путь исходного файла) для идентификации/прогрева; переопределяется локальным UI. / @return [EN] GUI name / [RU] Имя GUI
	virtual const char *		Name() const = 0;

								// Returns a comment on the gui.
	// [EN] Comment: returns the GUI description/comment string for tools/debugging. / [RU] Comment: возвращает строку комментария/описания GUI для инструментов/отладки. / @return [EN] Comment text / [RU] Текст комментария
	virtual const char *		Comment() const = 0;

								// Returns true if the gui is interactive.
	// [EN] IsInteractive: true if this GUI takes player input (menus/PDA), false for HUD overlays. / [RU] IsInteractive: true, если GUI принимает ввод игрока (меню/PDA), false для HUD-оверлеев. / @return [EN] True if interactive / [RU] true, если интерактивен
	virtual bool				IsInteractive() const = 0;

	// [EN] IsUniqued: true if the GUI is a unique non-shared instance (per-use menu state). / [RU] IsUniqued: true, если GUI — уникальный нескэшированный экземпляр (своё состояние меню). / @return [EN] True if unique / [RU] true, если уникален
	virtual bool				IsUniqued() const = 0;

	// [EN] SetUniqued: marks whether the manager must keep this GUI unique (not shared between callers). / [RU] SetUniqued: задаёт, должен ли менеджер держать GUI уникальным (не общим для вызывающих). / @param b [EN] True for unique / [RU] true — уникальный
	virtual void				SetUniqued( bool b ) = 0;
								// returns false if it failed to load
	/* [EN] InitFromFile: loads and parses a .gui file into widgets/state; rebuild/cache control reload and caching. Returns false if loading failed. Changes what interface screen is available. [RU] InitFromFile: загружает и разбирает .gui-файл в виджеты/состояние; rebuild/cache управляют перезагрузкой и кэшем. Возвращает false при ошибке. Определяет, какой экран интерфейса доступен. @param qpath [EN] Virtual path to .gui / [RU] Виртуальный путь .gui @param rebuild [EN] Rebuild existing windows / [RU] Пересобрать окна @param cache [EN] Allow cached definitions / [RU] Разрешить кэш @return [EN] True on success / [RU] true при успехе */
	virtual bool				InitFromFile( const char *qpath, bool rebuild = true, bool cache = true ) = 0;

								// handles an event, can return an action string, the caller interprets
								// any return and acts accordingly
	/* [EN] HandleEvent: sends input event to the desktop tree, evaluates scripts and returns an action command string (or NULL/empty); updateVisuals tells caller to redraw. Drives player interaction with menus/HUD. [RU] HandleEvent: передаёт событие ввода дереву окон, выполняет скрипты и возвращает строку команды (или NULL/пусто); updateVisuals сообщает о перерисовке. Управляет взаимодействием игрока с меню/HUD. @param event [EN] Input event / [RU] Событие ввода @param time [EN] GUI time in ms / [RU] Время GUI в мс @param updateVisuals [EN] Optional output redraw flag / [RU] Необязательный выходной флаг перерисовки @return [EN] Action/command string or NULL / [RU] Строка действия/команды или NULL */
	virtual const char *		HandleEvent( const sysEvent_t *event, int time, bool *updateVisuals = NULL ) = 0;

								// handles a named event
	/* [EN] HandleNamedEvent: dispatches a named event to the GUI tree so windows/scripts run handlers (e.g. button or mini-game event). [RU] HandleNamedEvent: рассылает именованное событие дереву GUI, чтобы окна/скрипты выполнили обработчики (например, событие кнопки или мини-игры). @param eventName [EN] Event name / [RU] Имя события */
	virtual void				HandleNamedEvent( const char *eventName ) = 0;

								// repaints the ui
	/* [EN] Redraw: updates animations/scripts/state at GUI time and draws the whole interface; affects visible HUD/menus/PDA. [RU] Redraw: обновляет анимации/скрипты/состояние на время GUI и рисует весь интерфейс; влияет на видимые HUD/меню/PDA. @param time [EN] GUI time in ms / [RU] Время GUI в мс */
	virtual void				Redraw( int time ) = 0;

								// repaints the cursor
	// [EN] DrawCursor: draws the mouse cursor at current cursor position over the GUI; visual only. / [RU] DrawCursor: рисует курсор мыши в текущей позиции поверх GUI; только визуально.
	virtual void				DrawCursor() = 0;

								// Provides read access to the idDict that holds this gui's state.
	// [EN] State: returns read-only dictionary of GUI state variables (string key/values) that scripts drive; game inserts HUD values here. / [RU] State: возвращает словарь переменных состояния GUI только для чтения (строковые ключ/значения), которыми управляют скрипты; игра кладёт сюда значения HUD. / @return [EN] GUI state dictionary / [RU] Словарь состояния GUI
	virtual const idDict &		State() const = 0;

								// Removes a gui state variable
	/* [EN] DeleteStateVar: removes one GUI state variable by name; old value no longer drives UI scripts. [RU] DeleteStateVar: удаляет переменную состояния GUI по имени; старое значение больше не влияет на скрипты UI. @param varName [EN] Variable name / [RU] Имя переменной */
	virtual void				DeleteStateVar( const char *varName ) = 0;

								// Sets a gui state variable.
	/* [EN] SetStateString: stores a string GUI state variable (text, names, values); menus/HUD read it on redraw. [RU] SetStateString: задаёт строковую переменную состояния GUI (текст, имена, значения); меню/HUD читают её при перерисовке. @param varName [EN] Variable name / [RU] Имя переменной @param value [EN] New string / [RU] Новая строка */
	virtual void				SetStateString( const char *varName, const char *value ) = 0;
	/* [EN] SetStateBool: sets a boolean GUI state variable (stored as text); used for flags/toggles in menus/HUD. [RU] SetStateBool: задаёт булеву переменную состояния GUI (хранится текстом); флаги/переключатели в меню/HUD. @param varName [EN] Variable name / [RU] Имя переменной @param value [EN] New bool / [RU] Новое значение */
	virtual void				SetStateBool( const char *varName, const bool value ) = 0;
	/* [EN] SetStateInt: sets an integer GUI state variable (score, health, ammo, selection); scripts display or test it. [RU] SetStateInt: задаёт целочисленную переменную состояния GUI (счёт, здоровье, патроны, выбор); скрипты показывают или проверяют её. @param varName [EN] Variable name / [RU] Имя переменной @param value [EN] New int / [RU] Новое целое */
	virtual void				SetStateInt( const char *varName, const int value ) = 0;
	/* [EN] SetStateFloat: sets a floating-point GUI state variable (timers, progress bars, angles); used in HUD/menus. [RU] SetStateFloat: задаёт дробную переменную состояния GUI (таймеры, полосы, углы); используется в HUD/меню. @param varName [EN] Variable name / [RU] Имя переменной @param value [EN] New float / [RU] Новое дробное число */
	virtual void				SetStateFloat( const char *varName, const float value ) = 0;

								// Gets a gui state variable
	/* [EN] GetStateString: reads a string GUI state variable or defaultString when missing; used by game menus to show stored text/settings. [RU] GetStateString: читает строковую переменную состояния GUI или defaultString, если её нет; меню игры показывают сохранённый текст/настройки. @param varName [EN] Variable name / [RU] Имя переменной @param defaultString [EN] Fallback / [RU] Значение по умолчанию @return [EN] String value / [RU] Строковое значение */
	virtual const char*			GetStateString( const char *varName, const char* defaultString = "" ) const = 0;
	/* [EN] GetStateBool: reads a GUI state variable as boolean with fallback defaultString; used for toggles/checks in game code. [RU] GetStateBool: читает переменную состояния GUI как bool с запасным defaultString; переключатели/проверки в игровом коде. @param varName [EN] Variable name / [RU] Имя переменной @param defaultString [EN] Fallback text / [RU] Запасной текст @return [EN] Bool value / [RU] Булево значение */
	virtual bool				GetStateBool( const char *varName, const char* defaultString = "0" ) const  = 0;
	/* [EN] GetStateInt: reads a GUI state variable as int with fallback defaultString; used for list selections/counters/settings. [RU] GetStateInt: читает переменную состояния GUI как int с запасным defaultString; выбор в списках/счётчики/настройки. @param varName [EN] Variable name / [RU] Имя переменной @param defaultString [EN] Fallback text / [RU] Запасной текст @return [EN] Int value / [RU] Целое значение */
	virtual int					GetStateInt( const char *varName, const char* defaultString = "0" ) const = 0;
	/* [EN] GetStateFloat: reads a GUI state variable as float with fallback defaultString; used for sliders/timers/fractions. [RU] GetStateFloat: читает переменную состояния GUI как float с запасным defaultString; слайдеры/таймеры/дроби. @param varName [EN] Variable name / [RU] Имя переменной @param defaultString [EN] Fallback text / [RU] Запасной текст @return [EN] Float value / [RU] Дробное значение */
	virtual float				GetStateFloat( const char *varName, const char* defaultString = "0" ) const = 0;

								// The state has changed and the gui needs to update from the state idDict.
	/* [EN] StateChanged: tells the GUI that state variables changed at time; redraw forces visual update. Menus/HUD re-evaluate expressions and redraw. [RU] StateChanged: сообщает GUI об изменении переменных состояния на время; redraw заставляет обновить картинку. Меню/HUD пересчитывают выражения и перерисовываются. @param time [EN] GUI time in ms / [RU] Время GUI в мс @param redraw [EN] True to force redraw / [RU] true — принудительная перерисовка */
	virtual void				StateChanged( int time, bool redraw = false ) = 0;

								// Activated the gui.
	/* [EN] Activate: marks GUI active/inactive and runs its activate scripts; returns a command string from the GUI (if any). Called when opening/closing menus/PDA screens. [RU] Activate: помечает GUI активным/неактивным и запускает activate-скрипты; возвращает строку команды от GUI (если есть). Вызывается при открытии/закрытии меню/PDA. @param activate [EN] True to activate / [RU] true — активировать @param time [EN] GUI time in ms / [RU] Время GUI в мс @return [EN] Command string or empty / [RU] Строка команды или пустая */
	virtual const char *		Activate( bool activate, int time ) = 0;

								// Triggers the gui and runs the onTrigger scripts.
	/* [EN] Trigger: runs onTrigger scripts/logic of the GUI at the given time; used to start queued UI actions (e.g. demos/menus). [RU] Trigger: запускает onTrigger-скрипты/логику GUI на указанное время; запускает отложенные действия UI (демо/меню). @param time [EN] GUI time in ms / [RU] Время GUI в мс */
	virtual void				Trigger( int time ) = 0;

	/* [EN] ReadFromDemoFile: restores GUI state and widgets from a demo recording so menus/HUD look like during recording. [RU] ReadFromDemoFile: восстанавливает состояние и виджеты GUI из записи демо, чтобы меню/HUD выглядели как при записи. @param f [EN] Demo file / [RU] Файл демо */
	virtual	void				ReadFromDemoFile( class idDemoFile *f ) = 0;
	/* [EN] WriteToDemoFile: saves GUI state/widgets/cursor into a demo recording for playback. [RU] WriteToDemoFile: сохраняет состояние/виджеты/курсор GUI в запись демо для проигрывания. @param f [EN] Demo file / [RU] Файл демо */
	virtual	void				WriteToDemoFile( class idDemoFile *f ) = 0;

	/* [EN] WriteToSaveGame: serializes GUI state dictionary and widgets into a savegame; returns false on failure. Loading restores HUD/PDA/menu state. [RU] WriteToSaveGame: записывает словарь состояния и виджеты GUI в сохранение; false при ошибке. Загрузка возвращает состояние HUD/PDA/меню. @param savefile [EN] Save file / [RU] Файл сохранения @return [EN] True on success / [RU] true при успехе */
	virtual bool				WriteToSaveGame( idFile *savefile ) const = 0;
	/* [EN] ReadFromSaveGame: restores GUI state/widgets from a savegame; returns false on failure. Brings back saved HUD/PDA/menu state. [RU] ReadFromSaveGame: восстанавливает состояние/виджеты GUI из сохранения; false при ошибке. Возвращает сохранённое состояние HUD/PDA/меню. @param savefile [EN] Save file / [RU] Файл сохранения @return [EN] True on success / [RU] true при успехе */
	virtual bool				ReadFromSaveGame( idFile *savefile ) = 0;
	// [EN] SetKeyBindingNames: refreshes labels displaying current key bindings across the GUI tree; affects controls shown in settings/help. / [RU] SetKeyBindingNames: обновляет подписи текущих привязок клавиш по дереву GUI; влияет на показ управления в настройках/помощи.
	virtual void				SetKeyBindingNames( void ) = 0;

	/* [EN] SetCursor: sets mouse cursor position in GUI coordinates; controls hover/highlight and click targets in menus/HUD. [RU] SetCursor: задаёт позицию курсора мыши в координатах GUI; управляет наведением/подсветкой и целями клика в меню/HUD. @param x [EN] Cursor X / [RU] X курсора @param y [EN] Cursor Y / [RU] Y курсора */
	virtual void				SetCursor( float x, float y ) = 0;
	// [EN] CursorX: returns current cursor X in GUI coordinates; used by widgets and mini-games. / [RU] CursorX: возвращает текущий X курсора в координатах GUI; используется виджетами и мини-играми. / @return [EN] Cursor X / [RU] X курсора
	virtual float				CursorX() = 0;
	// [EN] CursorY: returns current cursor Y in GUI coordinates; used by widgets and mini-games. / [RU] CursorY: возвращает текущий Y курсора в координатах GUI; используется виджетами и мини-играми. / @return [EN] Cursor Y / [RU] Y курсора
	virtual float				CursorY() = 0;
};


/*
====================
idUserInterfaceManager
[EN] Abstract manager of GUI screens: initializes 2D/font resources, loads
     and caches GUIs, finds/allocates/frees interface and list objects, reloads
     changed .gui files and purges unused HUD/menu instances between levels.
     Manages interface memory/lifetime, not 3D gameplay.
[RU] Абстрактный менеджер GUI-экранов: инициализирует 2D/шрифты, загружает и
     кэширует GUI, находит/выделяет/освобождает интерфейсы и списки, перезагружает
     изменённые .gui и удаляет неиспользуемые HUD/меню между уровнями. Управляет
     памятью/временем жизни интерфейса, а не 3D-геймплеем.
====================
*/
class idUserInterfaceManager {
public:
	// [EN] Virtual destructor: releases manager resources when the global UI manager is destroyed. / [RU] Виртуальный деструктор: освобождает ресурсы менеджера при уничтожении глобального UI-менеджера.
	virtual						~idUserInterfaceManager( void ) {};

	// [EN] Init: initializes virtual screen size and the 2D device context/fonts; called at engine startup. / [RU] Init: инициализирует виртуальный размер экрана и 2D-контекст/шрифты; вызывается при старте движка.
	virtual void				Init() = 0;
	// [EN] Shutdown: frees all loaded/demo GUIs and device context resources; called at engine shutdown. / [RU] Shutdown: освобождает все загруженные/демо GUI и ресурсы контекста; вызывается при завершении движка.
	virtual void				Shutdown() = 0;
	/* [EN] Touch: loads a GUI file once to warm the cache so later use does not hitch; called by precache commands. [RU] Touch: один раз загружает .gui-файл для прогрева кэша, чтобы позднее не было рывка; вызывается командами precache. @param name [EN] Virtual path to .gui / [RU] Виртуальный путь .gui */
	virtual void				Touch( const char *name ) = 0;
	/* [EN] WritePrecacheCommands: writes 'touchGui' console commands for loaded GUIs into a file for preloading; affects startup/loading smoothness, not gameplay. [RU] WritePrecacheCommands: записывает консольные команды 'touchGui' для загруженных GUI в файл для предзагрузки; влияет на плавность загрузки, не на геймплей. @param f [EN] Output file / [RU] Выходной файл */
	virtual void				WritePrecacheCommands( idFile *f ) = 0;

								// Sets the size for 640x480 adjustment.
	/* [EN] SetSize: sets virtual GUI screen size used for 640x480 scaling; changes layout/scale of all HUD/menus on resolution change. [RU] SetSize: задаёт виртуальный размер экрана GUI для масштабирования 640x480; меняет раскладку/масштаб всех HUD/меню при смене разрешения. @param width [EN] Virtual width / [RU] Виртуальная ширина @param height [EN] Virtual height / [RU] Виртуальная высота */
	virtual void				SetSize( float width, float height ) = 0;

	// [EN] BeginLevelLoad: marks non-menu GUIs for potential purging (clears their refs) before a level loads; keeps menus cached. / [RU] BeginLevelLoad: помечает неменюшные GUI на удаление (сбрасывает ссылки) перед загрузкой уровня; меню остаются в кэше.
	virtual void				BeginLevelLoad() = 0;
	// [EN] EndLevelLoad: frees unreferenced GUIs after level load unless a material still uses them; controls UI memory after map start. / [RU] EndLevelLoad: удаляет неиспользуемые GUI после загрузки уровня, если материал их не держит; управляет памятью UI после старта карты.
	virtual void				EndLevelLoad() = 0;

								// Reloads changed guis, or all guis.
	/* [EN] Reload: reloads .gui files from disk; all=true reloads every GUI, all=false only changed timestamps. Developer hot reload; affects open HUD/menus on next redraw. [RU] Reload: перечитывает .gui-файлы с диска; all=true перезагружает все, all=false только изменённые. Горячая перезагрузка; влияет на HUD/меню при следующей перерисовке. @param all [EN] True to reload all GUIs / [RU] true — перезагрузить все GUI */
	virtual void				Reload( bool all ) = 0;

								// lists all guis
	// [EN] ListGuis: prints loaded GUIs (memory, refs, unique/copy, source, transitions) to console; diagnostic only. / [RU] ListGuis: печатает загруженные GUI (память, ссылки, уникальные/копии, источник, переходы) в консоль; только диагностика.
	virtual void				ListGuis() const = 0;

								// Returns true if gui exists.
	/* [EN] CheckGui: returns true if the .gui file at qpath exists/can be opened; used to validate UI paths. [RU] CheckGui: возвращает true, если .gui-файл по qpath существует/открывается; проверка путей UI. @param qpath [EN] Virtual path to .gui / [RU] Виртуальный путь .gui @return [EN] True if file exists / [RU] true, если файл есть */
	virtual bool				CheckGui( const char *qpath ) const = 0;

								// Allocates a new gui.
	// [EN] Alloc: allocates a new empty GUI interface object; caller owns and later frees it. / [RU] Alloc: выделяет новый пустой объект интерфейса GUI; вызывающий владеет и освобождает его. / @return [EN] New GUI object / [RU] Новый объект GUI
	virtual idUserInterface *	Alloc( void ) const = 0;

								// De-allocates a gui.. ONLY USE FOR PRECACHING
	/* [EN] DeAlloc: frees a GUI interface object (use primarily for precached one-off GUIs). [RU] DeAlloc: освобождает объект интерфейса GUI (в основном для разовых предзагруженных GUI). @param gui [EN] GUI to free / [RU] Освобождаемый GUI */
	virtual void				DeAlloc( idUserInterface *gui ) = 0;

								// Returns NULL if gui by that name does not exist.
	/* [EN] FindGui: finds a loaded GUI by source path, optionally loads it and creates a unique copy if requested; returns NULL if not found. Game code uses it to open menus/HUD/PDA. [RU] FindGui: находит загруженный GUI по пути источника, при необходимости загружает и создаёт уникальную копию; NULL, если не найден. Игровой код открывает так меню/HUD/PDA. @param qpath [EN] Virtual path to .gui / [RU] Виртуальный путь .gui @param autoLoad [EN] Load if absent / [RU] Загрузить, если нет @param needUnique [EN] Need unique interactive copy / [RU] Нужна уникальная копия @param forceUnique [EN] Force separate copy / [RU] Принудительно отдельная копия @return [EN] GUI or NULL / [RU] GUI или NULL */
	virtual idUserInterface *	FindGui( const char *qpath, bool autoLoad = false, bool needUnique = false, bool forceUnique = false ) = 0;

								// Returns NULL if gui by that name does not exist.
	/* [EN] FindDemoGui: finds a GUI registered during demo playback by source path so demo reader can reuse it; returns NULL if absent. [RU] FindDemoGui: находит GUI, зарегистрированный при проигрывании демо, по пути источника для переиспользования; NULL, если нет. @param qpath [EN] Virtual path to .gui / [RU] Виртуальный путь .gui @return [EN] Demo GUI or NULL / [RU] Демо-GUI или NULL */
	virtual idUserInterface *	FindDemoGui( const char *qpath ) = 0;

								// Allocates a new GUI list handler
	// [EN] AllocListGUI: allocates a GUI list model for populating lists in menus/PDA; caller frees via FreeListGUI. / [RU] AllocListGUI: выделяет модель списка GUI для наполнения списков в меню/PDA; вызывающий освобождает через FreeListGUI. / @return [EN] New list model / [RU] Новая модель списка
	virtual	idListGUI *			AllocListGUI( void ) const = 0;

								// De-allocates a list gui
	/* [EN] FreeListGUI: frees a list model created by AllocListGUI, releasing item texts/ids. [RU] FreeListGUI: освобождает модель списка из AllocListGUI, освобождая тексты/id элементов. @param listgui [EN] List model to free / [RU] Освобождаемая модель списка */
	virtual void				FreeListGUI( idListGUI *listgui ) = 0;
};

// [EN] Global pointer to the active user-interface manager; game code accesses UI allocation and GUI lookup through uiManager. / [RU] Глобальный указатель на активный менеджер интерфейса; игровой код через uiManager работает с GUI и выделением ресурсов UI.
extern idUserInterfaceManager *	uiManager;

// [EN] End of user interface header include guard. / [RU] Конец стража включения заголовка интерфейса пользователя.
#endif /* !__USERINTERFACE_H__ */
