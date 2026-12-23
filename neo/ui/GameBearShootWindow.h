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
[EN] File overview (GameBearShootWindow.h): arcade mini-game window embedded
     in the Doom 3 GUI. The player aims a turret, fires a bear and tries to hit
     a helicopter target while wind, gravity and a timer affect the shot; hits
     increase score/level. It affects only this GUI mini-game and its sounds,
     not the main 3D game world.
[RU] Обзор файла (GameBearShootWindow.h): окно аркадной мини-игры внутри GUI
     Doom 3. Игрок целится из турели, стреляет медведем и старается попасть в
     вертолёт-мишень, а ветер, гравитация и таймер влияют на выстрел; попадания
     увеличивают счёт и уровень. Влияет только на эту мини-игру GUI и её звуки,
     а не на основной 3D-мир игры.
=============================================================================
*/
#ifndef __GAME_BEARSHOOT_WINDOW_H__
#define __GAME_BEARSHOOT_WINDOW_H__

// [EN] Forward declaration needed because BSEntity stores a pointer to its owning mini-game window. / [RU] Предварительное объявление: BSEntity хранит указатель на окно мини-игры-владельца.
class idGameBearShootWindow;

/*
====================
BSEntity
[EN] One drawing/physics sprite of the BearShoot mini-game: a textured quad
     with position, velocity, rotation, color and fade animation. Sprites are
     the turret, bear, helicopter, target, wind arrow and muzzle flash shown on
     the arcade screen. Affects only the mini-game picture and motion.
[RU] Один спрайт (графика/физика) мини-игры BearShoot: прямоугольник с текстурой,
     позицией, скоростью, вращением, цветом и анимацией затухания. Спрайты — это
     турель, медведь, вертолёт, мишень, стрелка ветра и вспышка выстрела на экране
     автомата. Влияют только на картинку и движение мини-игры.
====================
*/
class BSEntity {
public:
	// [EN] Cached material used to draw this sprite (turret, bear, helicopter, etc.); owned by the material system, not by this object. / [RU] Кэшированный материал для отрисовки спрайта (турель, медведь, вертолёт и т.п.); принадлежит системе материалов, а не объекту.
	const idMaterial *		material;
	// [EN] Material name as text; saved to savegames and used by SetMaterial to re-resolve the pointer. / [RU] Имя материала строкой; сохраняется в сохранение и используется SetMaterial для повторного поиска материала.
	idStr					materialName;
	// [EN] Sprite width and height in GUI coordinates (screen-space). / [RU] Ширина и высота спрайта в координатах GUI (экранное пространство).
	float					width, height;
	// [EN] If false, the sprite is neither updated nor drawn (e.g. hidden bear before firing). / [RU] Если false, спрайт не обновляется и не рисуется (например, скрытый медведь до выстрела).
	bool					visible;

	// [EN] RGBA tint including alpha; alpha is driven by fadeIn/fadeOut for smooth appearing/disappearing sprites. / [RU] RGBA-цвет с альфой; альфа меняется через fadeIn/fadeOut для плавного появления/исчезновения.
	idVec4					entColor;
	// [EN] Screen-space position (x,y) of the sprite in GUI units; changed by velocity in Update. / [RU] Позиция спрайта (x,y) в единицах GUI; меняется скоростью в Update.
	idVec2					position;
	// [EN] Rotation angle in degrees; for the bear it follows velocity direction, for turret/wind it shows aim/force. / [RU] Угол поворота в градусах; у медведя зависит от скорости, у турели/ветра показывает прицел/силу.
	float					rotation;
	// [EN] Rotation speed in degrees per second added every Update (mostly 0 for this mini-game). / [RU] Скорость вращения в градусах в секунду, прибавляется в Update (в этой мини-игре обычно 0).
	float					rotationSpeed;
	// [EN] Velocity in GUI pixels per second; gravity, wind and launch force change it during the BearShoot simulation. / [RU] Скорость в пикселях GUI в секунду; гравитация, ветер и сила выстрела меняют её в симуляции BearShoot.
	idVec2					velocity;

	// [EN] True while alpha is fading toward 1 (appearing); cleared when fully visible. / [RU] true, пока альфа растёт к 1 (появление); сбрасывается при полной видимости.
	bool					fadeIn;
	// [EN] True while alpha is fading toward 0 (disappearing); cleared when fully transparent. / [RU] true, пока альфа падает к 0 (исчезновение); сбрасывается при полной прозрачности.
	bool					fadeOut;

	// [EN] Owning mini-game window used for GUI/save helpers; not owned or deleted by BSEntity. / [RU] Окно мини-игры-владелец для доступа к GUI и сохранениям; BSEntity его не владеет и не удаляет.
	idGameBearShootWindow *	game;

public:
	// [EN] Constructor: sets the parent game and default sprite state (visible, white, 8x8, no motion/fades). / [RU] Конструктор: задаёт окно-владельца и начальное состояние спрайта (видим, белый, 8x8, без движения/затухания). / @param _game [EN] Owning BearShoot window / [RU] Окно BearShoot-владелец
						BSEntity(idGameBearShootWindow* _game);
	// [EN] Destructor: empty because the sprite owns no heap objects (material pointer is managed by declManager). / [RU] Деструктор: пустой, потому что спрайт не владеет объектами в куче (указатель материала управляется declManager).
	virtual				~BSEntity();

	/*
	[EN] Saves material name, size, visibility, color, position, rotation, velocity
	     and fade flags into a savegame so the arcade mini-game resumes in the same
	     state after loading.
	[RU] Сохраняет имя материала, размер, видимость, цвет, позицию, вращение,
	     скорость и флаги затухания в сохранение, чтобы мини-игра продолжилась в том
	     же состоянии после загрузки.
	@param savefile [EN] Save file being written / [RU] Файл сохранения для записи
	*/
	virtual void		WriteToSaveGame( idFile *savefile );
	/*
	[EN] Restores all saved sprite fields, re-resolves the material by name and
	     reconnects the sprite to its owning window; restores the arcade screen.
	[RU] Восстанавливает все сохранённые поля спрайта, заново находит материал по
	     имени и привязывает спрайт к окну-владельцу; возвращает экран автомата.
	@param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
	@param _game [EN] Owning BearShoot window / [RU] Окно BearShoot-владелец
	*/
	virtual void		ReadFromSaveGame( idFile *savefile, idGameBearShootWindow* _game );

	/*
	[EN] Sets the sprite texture by material name, caches the material pointer and
	     marks it as GUI-sorted so it draws over the interface; changes what the
	     player sees in the arcade screen.
	[RU] Задаёт текстуру спрайта по имени материала, кэширует указатель и помечает
	     материал как GUI-сортировку, чтобы он рисовался поверх интерфейса; меняет то,
	     что игрок видит на экране автомата.
	@param name [EN] Material name (e.g. game/bearshoot/bear) / [RU] Имя материала (например, game/bearshoot/bear)
	*/
	void				SetMaterial(const char* name);
	/*
	[EN] Sets drawn width and height of the sprite in GUI units; controls its
	     on-screen size and the hit area used by the bear/helicopter logic.
	[RU] Задаёт ширину и высоту спрайта в единицах GUI; управляет размером на экране
	     и областью попадания в логике медведя/вертолёта.
	@param _width [EN] Width in GUI units / [RU] Ширина в единицах GUI
	@param _height [EN] Height in GUI units / [RU] Высота в единицах GUI
	*/
	void				SetSize( float _width, float _height );
	/*
	[EN] Shows or hides the sprite; hidden sprites are skipped by Update/Draw, so
	     the bear disappears before launch or when it shrinks to zero.
	[RU] Показывает или скрывает спрайт; скрытые пропускаются в Update/Draw, поэтому
	     медведь не виден до выстрела или когда сжался до нуля.
	@param isVisible [EN] True to draw and simulate, false to hide / [RU] true — рисовать и обновлять, false — скрыть
	*/
	void				SetVisible( bool isVisible );

	/*
	[EN] Advances this sprite by one time slice: fades alpha in/out, moves by
	     velocity and rotates by rotationSpeed. Called every BearShoot frame; affects
	     only mini-game animation, not the 3D world.
	[RU] Продвигает спрайт на один шаг времени: меняет альфу при затухании, двигает
	     по скорости и вращает на rotationSpeed. Вызывается каждый кадр BearShoot;
	     влияет только на анимацию мини-игры, а не на 3D-мир.
	@param timeslice [EN] Elapsed time in seconds (0.016 for a 60 Hz step) / [RU] Прошедшее время в секундах (0.016 для шага 60 Гц)
	*/
	virtual void		Update( float timeslice );
	/*
	[EN] Draws the sprite as a rotated textured quad with its color/alpha if visible;
	     this is the actual picture of turret/bear/helicopter on the arcade screen.
	[RU] Рисует спрайт как повёрнутый прямоугольник с текстурой, цветом и альфой, если
	     он видим; это и есть картинка турели/медведя/вертолёта на экране автомата.
	@param dc [EN] Device context used for 2D drawing / [RU] Контекст устройства для 2D-отрисовки
	*/
	virtual void		Draw(idDeviceContext *dc);

private:
};


/*
====================
idGameBearShootWindow
[EN] Arcade mini-game window: handles aiming/firing, wind, countdown and score,
     draws its sprites and exposes gamerunning/onFire/onContinue/onNewGame to GUI
     scripts. It is a self-contained toy inside the interface and does not change
     the main 3D game state (only plays UI sounds and changes its own variables).
[RU] Окно аркадной мини-игры: отвечает за прицеливание/выстрел, ветер, таймер и
     счёт, рисует спрайты и отдаёт скриптам GUI переменные gamerunning/onFire/
     onContinue/onNewGame. Это самостоятельная игрушка внутри интерфейса, она не
     меняет состояние основного 3D-мира (только звуки UI и свои переменные).
====================
*/
class idGameBearShootWindow : public idWindow {
public:
	/*
	[EN] Constructor with only a GUI: creates the window, binds it to the GUI and
	     runs CommonInit to prepare sprites, sounds and game state.
	[RU] Конструктор только с GUI: создаёт окно, привязывает к нему и запускает
	     CommonInit для подготовки спрайтов, звуков и состояния игры.
	@param gui [EN] Owning local user interface / [RU] Локальный интерфейс-владелец
	*/
	idGameBearShootWindow(idUserInterfaceLocal *gui);
	/*
	[EN] Constructor with device context and GUI: same as above but also receives
	     the drawing context used to render the arcade screen.
	[RU] Конструктор с контекстом устройства и GUI: то же самое, но также получает
	     контекст отрисовки для экрана автомата.
	@param d [EN] Device context for drawing / [RU] Контекст устройства для отрисовки
	@param gui [EN] Owning local user interface / [RU] Локальный интерфейс-владелец
	*/
	idGameBearShootWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
	// [EN] Destructor: deletes all BSEntity sprites in entities so the arcade window frees its visuals/sounds state. / [RU] Деструктор: удаляет все спрайты BSEntity из entities, освобождая визуальное состояние окна.
	~idGameBearShootWindow();

	// [EN] Saves all mini-game flags, timer, level, score, bear/turret/wind state and every BSEntity sprite into a savegame so the arcade game resumes after loading. / [RU] Сохраняет флаги мини-игры, таймер, уровень, счёт, состояние медведя/турели/ветра и каждый спрайт BSEntity в сохранение, чтобы игра продолжилась после загрузки. / @param savefile [EN] Save file being written / [RU] Файл сохранения для записи
	virtual void		WriteToSaveGame( idFile *savefile );
	// [EN] Restores the mini-game state and sprites from a savegame; restores the arcade screen exactly where the player left it. / [RU] Восстанавливает состояние мини-игры и спрайты из сохранения; возвращает экран автомата туда, где игрок остановился. / @param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
	virtual void		ReadFromSaveGame( idFile *savefile );

	/*
	[EN] Handles input events for the arcade window: forwards to idWindow for focus
	     and capture, recognizes mouse clicks (left click) for the game. Affects only
	     the mini-game controls.
	[RU] Обрабатывает события ввода окна автомата: передаёт в idWindow для фокуса и
	     захвата, распознаёт клики мыши (левую кнопку) для игры. Влияет только на
	     управление мини-игрой.
	@param event [EN] Input event (key/mouse) / [RU] Событие ввода (клавиша/мышь)
	@param updateVisuals [EN] Output flag: true if GUI redraw is needed / [RU] Выходной флаг: true, если нужно перерисовать GUI
	@return [EN] Command string returned by the base window handler / [RU] Строка команды от базового обработчика окна
	*/
	virtual const char*	HandleEvent(const sysEvent_t *event, bool *updateVisuals);
	// [EN] Finishes parsing after the .gui definition is loaded; currently only calls idWindow::PostParse and adds no extra setup. / [RU] Завершает разбор после загрузки .gui-описания; сейчас только вызывает idWindow::PostParse и не добавляет своей настройки.
	virtual void		PostParse();
	/*
	[EN] Draw callback: updates the entire mini-game logic (UpdateGame) and then
	     draws all sprites. This is what makes the arcade machine animate and play;
	     only the GUI window is affected.
	[RU] Обратный вызов отрисовки: обновляет всю логику мини-игры (UpdateGame), затем
	     рисует все спрайты. Именно это заставляет автомат двигаться и играть;
	     затрагивается только окно GUI.
	@param time [EN] Current GUI time in ms / [RU] Текущее время GUI в мс
	@param x [EN] Window X position / [RU] Позиция окна по X
	@param y [EN] Window Y position / [RU] Позиция окна по Y
	*/
	virtual void		Draw(int time, float x, float y);
	/*
	[EN] Activates/deactivates the window when shown or hidden in a menu; in this
	     original version it simply returns an empty string and changes no game state.
	[RU] Активирует/деактивирует окно при показе или скрытии в меню; в оригинале
	     просто возвращает пустую строку и не меняет состояние игры.
	@param activate [EN] True on open, false on close / [RU] true при открытии, false при закрытии
	@return [EN] Always an empty string / [RU] Всегда пустая строка
	*/
	virtual const char*	Activate(bool activate);
	/*
	[EN] Exposes mini-game control variables (gamerunning, onFire, onContinue,
	     onNewGame) to GUI scripts by name, falling back to idWindow lookup. This lets
	     .gui buttons start/fire/continue the arcade game.
	[RU] Отдаёт скриптам GUI по имени управляющие переменные мини-игры (gamerunning,
	     onFire, onContinue, onNewGame), иначе ищет в idWindow. Так кнопки .gui могут
	     запускать/стрелять/продолжать аркадную игру.
	@param _name [EN] Variable name requested by GUI script / [RU] Имя переменной, запрошенное скриптом GUI
	@param winLookup [EN] True to search window variables first / [RU] true — искать переменные окна
	@param owner [EN] Optional output owner window / [RU] Необязательный выходной указатель окна-владельца
	@return [EN] Matching GUI variable or base-class result / [RU] Найденная переменная GUI или результат базового класса
	*/
	virtual idWinVar *	GetWinVarByName	(const char *_name, bool winLookup = false, drawWin_t** owner = NULL);

private:
	// [EN] Common initialization: precaches arcade sounds/materials, resets game state and creates all BSEntity sprites (turret, turret base, bear, helicopter, goal, wind, gunblast) with their materials, sizes and positions. / [RU] Общая инициализация: предзагружает звуки/материалы автомата, сбрасывает состояние игры и создаёт все спрайты BSEntity (турель, основание, медведь, вертолёт, мишень, ветер, вспышка) с материалами, размерами и позициями.
	void				CommonInit();
	// [EN] Resets the arcade session: stops the game, clears input flags, sets 16 ms step, 60 s timer, level 1, zero score, default turret/wind/bear values. Starts fresh after New Game or construction. / [RU] Сбрасывает сессию автомата: останавливает игру, сбрасывает флаги ввода, задаёт шаг 16 мс, таймер 60 с, уровень 1, нулевой счёт и исходные значения турели/ветра/медведя. Нужно для новой игры или конструктора.
	void				ResetGameState();

	// [EN] Updates the flying bear each frame: gravity, wind, collision with the helicopter (hit -> pop balloons, score), ground bounce, rotation by velocity and shrinking/fade-out after hit or miss. Changes only the arcade mini-game. / [RU] Обновляет летящего медведя каждый кадр: гравитация, ветер, столкновение с вертолётом (попадание -> лопаются шарики, счёт), отскок от земли, вращение по скорости и уменьшение/исчезновение после попадания или промаха. Меняет только мини-игру.
	void				UpdateBear();
	// [EN] Moves the helicopter target up/down: harder levels move faster; after a hit it drops with popped balloons, fades out and the dead-goal texture appears. Only affects the arcade screen. / [RU] Двигает вертолёт-мишень вверх/вниз: на высоких уровнях быстрее; после попадания он падает с лопнувшими шариками, исчезает и показывается текстура мёртвой мишени. Влияет только на экран автомата.
	void				UpdateHelicopter();
	// [EN] Updates the turret aim from the mouse cursor position, clamping the angle to 0..90 degrees; the turret sprite and next shot direction follow this angle. Only the mini-game is affected. / [RU] Обновляет угол турели по позиции курсора мыши, ограничивая его 0..90 градусами; от этого угла зависят спрайт турели и направление выстрела. Затрагивается только мини-игра.
	void				UpdateTurret();
	// [EN] Process the Fire button flag: hides the button via named event, plays shot sound, places the bear at the turret muzzle, sets its launch velocity and shows the muzzle flash; clears onFire for one shot. Only affects the mini-game. / [RU] Обрабатывает флаг кнопки Fire: скрывает кнопку именованным событием, проигрывает звук выстрела, ставит медведя к дулу турели, задаёт скорость и показывает вспышку выстрела; сбрасывает onFire на один выстрел. Только мини-игра.
	void				UpdateButtons();
	// [EN] Main per-frame mini-game update: handles New Game/Continue flags, runs buttons, bear, helicopter and wind updates, rotates the turret, updates all sprites, decreases the countdown and triggers Game Over/score updates. Affects only the arcade mini-game and its GUI state variables. / [RU] Главное обновление мини-игры за кадр: обрабатывает флаги новой игры/продолжения, запускает обновление кнопки, медведя, вертолёта и ветра, поворачивает турель, обновляет спрайты, уменьшает таймер и запускает Game Over/подсчёт счёта. Влияет только на мини-игру и её переменные GUI.
	void				UpdateGame();
	// [EN] Reports score to GUI: on Game Over fires the GameOver named event and returns; otherwise increments goalsHit, writes player_score, and every 5 hits raises currentLevel, writes current_level, plays level-complete sound and adds 30 seconds. Only affects the mini-game. / [RU] Сообщает счёт в GUI: при Game Over вызывает именованное событие GameOver и выходит; иначе увеличивает goalsHit, пишет player_score, а каждые 5 попаданий повышает currentLevel, пишет current_level, играет звук завершения уровня и добавляет 30 секунд. Влияет только на мини-игру.
	void				UpdateScore();

	/*
	[EN] Parses custom boolean variables of this window from a .gui definition:
	     gamerunning, onFire, onContinue and onNewGame; otherwise falls back to
	     idWindow::ParseInternalVar. Lets a GUI file preconfigure the mini-game.
	[RU] Разбирает собственные булевы переменные окна из .gui-описания:
	     gamerunning, onFire, onContinue и onNewGame; иначе передаёт в
	     idWindow::ParseInternalVar. Позволяет .gui-файлу заранее настроить мини-игру.
	@param name [EN] Variable name being parsed / [RU] Имя разбираемой переменной
	@param src [EN] Parser positioned at the value / [RU] Парсер на значении
	@return [EN] True if the variable belonged to this class / [RU] true, если переменная принадлежит этому классу
	*/
	virtual bool		ParseInternalVar(const char *name, idParser *src);

private:

	// [EN] GUI script flag: true while the BearShoot game loop is running; UpdateGame only simulates the game when true (set by onNewGame). / [RU] Флаг для скриптов GUI: true, пока идёт игровой цикл BearShoot; UpdateGame моделирует игру только при true (ставится через onNewGame).
	idWinBool			gamerunning;
	// [EN] GUI script flag: set by the Fire button; UpdateButtons consumes it to launch one bear shot and clears it back to false. / [RU] Флаг для скриптов GUI: ставится кнопкой Fire; UpdateButtons использует его для одного выстрела медведем и сбрасывает в false.
	idWinBool			onFire;
	// [EN] GUI script flag: set by Continue after Game Over; UpdateGame clears gameOver and restores the 60 s timer when it is true. / [RU] Флаг для скриптов GUI: ставится кнопкой Continue после Game Over; UpdateGame сбрасывает gameOver и возвращает таймер 60 с, когда он true.
	idWinBool			onContinue;
	// [EN] GUI script flag: set by New Game; UpdateGame then resets all mini-game state and starts running immediately. / [RU] Флаг для скриптов GUI: ставится кнопкой New Game; UpdateGame сбрасывает состояние мини-игры и сразу запускает её.
	idWinBool			onNewGame;

	// [EN] Fixed simulation step in seconds (0.016 = 16 ms) used for bear motion/fades each rendered frame; makes mini-game speed independent of frame rate. / [RU] Фиксированный шаг симуляции в секундах (0.016 = 16 мс) для движения/затухания медведя каждый кадр; задаёт скорость мини-игры.
	float				timeSlice;
	// [EN] Countdown time left in seconds; shown in GUI as time_remaining. When it reaches 0 the mini-game ends with Game Over. / [RU] Оставшееся время в секундах; показывается в GUI как time_remaining. При нуле мини-игра заканчивается Game Over.
	float				timeRemaining;
	// [EN] True after the countdown reaches zero; blocks further shots/scoring and makes UpdateScore fire the GameOver event. / [RU] true после обнуления таймера; блокирует дальнейшие выстрелы/счёт и заставляет UpdateScore вызвать событие GameOver.
	bool				gameOver;

	// [EN] Current difficulty level (starts at 1, +1 every 5 hits); controls helicopter vertical speed and target height. / [RU] Текущий уровень сложности (стартует с 1, +1 каждые 5 попаданий); задаёт скорость вертолёта и высоту мишени.
	int					currentLevel;
	// [EN] Number of successful hits in this game; shown as player_score and checked every 5 hits to level up. / [RU] Число успешных попаданий в этой игре; показывается как player_score и проверяется каждые 5 попаданий для нового уровня.
	int					goalsHit;
	// [EN] Pending score-update flag: set after a hit or timeout, consumed by UpdateScore so score/level are processed once. / [RU] Флаг отложенного обновления счёта: ставится после попадания или таймаута и обрабатывается в UpdateScore один раз.
	bool				updateScore;
	// [EN] True after the bear has hit the helicopter; prevents double scoring and drives the falling/balloon-pop animation. / [RU] true после попадания медведя в вертолёт; предотвращает двойное начисление и запускает анимацию падения/лопания шариков.
	bool				bearHitTarget;

	// [EN] Current bear scale multiplier (1 = full BEAR_SIZE); decreases during shrink/fade-out and 0 means the bear is gone. / [RU] Текущий множитель размера медведя (1 = полный BEAR_SIZE); уменьшается при сжатии/исчезновении, 0 значит медведя нет.
	float				bearScale;
	// [EN] True while the bear is shrinking after a hit, miss at ground or leaving to the right side of the screen. / [RU] true, пока медведь сжимается после попадания, удара о землю или ухода за правый край экрана.
	bool				bearIsShrinking;
	// [EN] GUI time in ms when the current shrink animation started; used to compute bearScale progress. / [RU] Время GUI в мс начала текущей анимации сжатия; по нему вычисляется прогресс bearScale.
	int					bearShrinkStartTime;

	// [EN] Current turret aiming angle in degrees (0..90); set from the cursor position or bearTurretAngle GUI variable and used for shot direction and turret sprite rotation. / [RU] Текущий угол прицеливания турели в градусах (0..90); берётся из позиции курсора или переменной GUI bearTurretAngle и задаёт направление выстрела и поворот спрайта.
	float				turretAngle;
	// [EN] Launch force applied to a fired bear (GUI value bearTurretForce, default 200); larger values fling the bear faster. / [RU] Сила запуска медведя (значение GUI bearTurretForce, по умолчанию 200); больше значение — быстрее летит медведь.
	float				turretForce;

	// [EN] Current horizontal wind force in GUI acceleration units; randomly changes every 7-12 seconds and pushes the flying bear left/right. / [RU] Текущая горизонтальная сила ветра в единицах ускорения GUI; случайно меняется каждые 7–12 секунд и толкает летящего медведя влево/вправо.
	float				windForce;
	// [EN] GUI time in ms when windForce should next be randomized; until then current wind stays active. / [RU] Время GUI в мс, когда windForce в следующий раз нужно изменить случайно; до этого действует текущий ветер.
	int					windUpdateTime;

	// [EN] Owned list of all BSEntity sprites in draw order; deleted in the window destructor. / [RU] Список всех принадлежащих окну спрайтов BSEntity в порядке отрисовки; удаляются в деструкторе окна.
	idList<BSEntity*>	entities;

	// [EN] Non-owning pointer to the turret sprite in entities (also used to rotate the aim); ownership stays in entities. / [RU] Указатель без владения на спрайт турели в entities (используется и для поворота прицела); владеет им entities.
	BSEntity			*turret;
	// [EN] Non-owning pointer to the bear projectile sprite; moved by gravity/wind and shrunk after hit or miss. / [RU] Указатель без владения на спрайт медведя-снаряда; движется гравитацией/ветром и сжимается после попадания или промаха.
	BSEntity			*bear;
	// [EN] Non-owning pointer to the helicopter target sprite; it drops when hit and moves vertically on higher levels. / [RU] Указатель без владения на спрайт вертолёта-мишени; падает при попадании и двигается вверх-вниз на высоких уровнях.
	BSEntity			*helicopter;
	// [EN] Non-owning pointer to the goal sprite (target marker/balloons) under the helicopter; changes texture when dead and falls with it. / [RU] Указатель без владения на спрайт мишени/шариков под вертолётом; при поражении меняет текстуру и падает вместе с ним.
	BSEntity			*goal;
	// [EN] Non-owning pointer to the wind indicator sprite; its width/direction show the current windForce to the player. / [RU] Указатель без владения на спрайт индикатора ветра; его ширина/направление показывают игроку текущую windForce.
	BSEntity			*wind;
	// [EN] Non-owning pointer to the gun-blast sprite; shown briefly at the turret muzzle when onFire launches the bear. / [RU] Указатель без владения на спрайт вспышки выстрела; ненадолго показывается у дула турели, когда onFire запускает медведя.
	BSEntity			*gunblast;
};

// [EN] End of the BearShoot mini-game header include guard. / [RU] Конец стража включения заголовка мини-игры BearShoot.
#endif //__GAME_BEARSHOOT_WINDOW_H__
