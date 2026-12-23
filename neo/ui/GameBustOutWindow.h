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
[EN] File overview (GameBustOutWindow.h): arcade 'Hell Bust-Out' mini-game
     window in the GUI (Breakout/Arkanoid style). The player moves a paddle,
     bounces a ball, breaks rows of bricks and collects power-ups; score, lives
     and levels live only inside this GUI window. It affects the arcade screen
     and its sounds, not the main 3D game world.
[RU] Обзор файла (GameBustOutWindow.h): окно аркадной мини-игры «Hell Bust-Out»
     в GUI (в стиле Breakout/Arkanoid). Игрок двигает платформу, отбивает мяч,
     разбивает ряды кирпичей и собирает бонусы; счёт, жизни и уровни существуют
     только внутри этого окна GUI. Влияет на экран автомата и звуки, а не на
     основной 3D-мир игры.
=============================================================================
*/
#ifndef __GAME_BUSTOUT_WINDOW_H__
#define __GAME_BUSTOUT_WINDOW_H__

// [EN] Forward declaration needed because BOEntity stores a pointer to its owning mini-game window. / [RU] Предварительное объявление: BOEntity хранит указатель на окно мини-игры-владельца.
class idGameBustOutWindow;

/* [EN] Power-up types in BustOut: NONE (no bonus), BIGPADDLE (widens the paddle for a while), MULTIBALL (spawns extra balls). Changes only mini-game play. [RU] Типы бонусов BustOut: NONE (нет бонуса), BIGPADDLE (временно расширяет платформу), MULTIBALL (создаёт дополнительные мячи). Влияет только на мини-игру. */
typedef enum {
	POWERUP_NONE = 0,
	POWERUP_BIGPADDLE,
	POWERUP_MULTIBALL
} powerupType_t;

/*
====================
BOEntity
[EN] One graphical sprite of the BustOut mini-game: ball, power-up, paddle
     piece or brick visual. Holds material, size, color, position, velocity and
     fade flags; updated and drawn every GUI frame. Affects only the arcade
     screen visuals/motion.
[RU] Один графический спрайт мини-игры BustOut: мяч, бонус, часть платформы или
     кирпич. Хранит материал, размер, цвет, позицию, скорость и флаги затухания;
     обновляется и рисуется каждый кадр GUI. Влияет только на картинку/движение
     экрана автомата.
====================
*/
class BOEntity {
public:
	// [EN] If false, the sprite is not drawn/updated (e.g. hidden ball before serve). / [RU] Если false, спрайт не рисуется и не обновляется (например, скрытый мяч до подачи).
	bool					visible;

	// [EN] Material name as text; saved to savegames and used by SetMaterial to resolve the texture again. / [RU] Имя материала строкой; сохраняется в сохранение и используется SetMaterial для повторного поиска текстуры.
	idStr					materialName;
	// [EN] Cached material pointer for drawing; owned by the material system, not by BOEntity. / [RU] Кэшированный указатель материала для отрисовки; принадлежит системе материалов, а не BOEntity.
	const idMaterial *		material;
	// [EN] Sprite width and height in GUI units (screen-space size). / [RU] Ширина и высота спрайта в единицах GUI (размер на экране).
	float					width, height;
	// [EN] RGBA color/tint; alpha is used for fade-in/out effects. / [RU] RGBA-цвет/тон; альфа используется для появления/затухания.
	idVec4					color;
	// [EN] Position (x,y) in GUI coordinates; changed by velocity (and paddle directly). / [RU] Позиция (x,y) в координатах GUI; меняется скоростью (и платформой напрямую).
	idVec2					position;
	// [EN] Velocity in GUI units per second used by balls/power-ups; bricks/paddle keep it small/zero. / [RU] Скорость в единицах GUI в секунду для мячей/бонусов; у кирпичей/платформы обычно мала/ноль.
	idVec2					velocity;

	// [EN] Power-up kind carried by this sprite (NONE for balls/paddle, BIGPADDLE/MULTIBALL for falling bonuses). / [RU] Тип бонуса спрайта (NONE для мячей/платформы, BIGPADDLE/MULTIBALL для падающих бонусов).
	powerupType_t			powerup;

	// [EN] True when the sprite is marked for removal from game lists (e.g. broken brick, lost ball); lifecycle code skips/removes it. / [RU] true, когда спрайт помечен на удаление из игровых списков (например, разбитый кирпич, потерянный мяч); логика пропускает/удаляет его.
	bool					removed;
	// [EN] True while the sprite fades out (alpha decreases); used when bricks/balls/power-ups disappear. / [RU] true, пока спрайт затухает (альфа уменьшается); используется при исчезновении кирпичей/мячей/бонусов.
	bool					fadeOut;

	// [EN] Owning BustOut window for GUI/save helpers; not owned or deleted by BOEntity. / [RU] Окно BustOut-владелец для доступа к GUI/сохранениям; BOEntity его не владеет и не удаляет.
	idGameBustOutWindow *	game;

public:
	// [EN] Constructor: sets parent game and default sprite state (visible, empty material, zero motion/color); actual look is assigned later. / [RU] Конструктор: задаёт окно-владельца и исходное состояние спрайта (видим, без материала, без движения/цвета); внешний вид задаётся позже. / @param _game [EN] Owning BustOut window / [RU] Окно BustOut-владелец
							BOEntity(idGameBustOutWindow* _game);
	// [EN] Destructor: empty; sprite owns no heap objects (material pointer belongs to the material system). / [RU] Деструктор: пустой; спрайт не владеет объектами кучи (указатель материала принадлежит системе материалов).
	virtual					~BOEntity();

	// [EN] WriteToSaveGame: saves material name, size, visibility, color, position, velocity, power-up type, removed/fade flags so the arcade mini-game state survives loading. / [RU] WriteToSaveGame: сохраняет имя материала, размер, видимость, цвет, позицию, скорость, тип бонуса, флаги удаления/затухания, чтобы состояние мини-игры пережило загрузку. / @param savefile [EN] Save file being written / [RU] Файл сохранения для записи
	virtual void			WriteToSaveGame( idFile *savefile );
	// [EN] ReadFromSaveGame: restores all saved sprite fields, re-resolves material by name and reconnects parent game pointer. / [RU] ReadFromSaveGame: восстанавливает поля спрайта, заново находит материал по имени и привязывает окно-владелец. / @param savefile [EN] Save file being read / [RU] Файл сохранения для чтения / @param _game [EN] Owning BustOut window / [RU] Окно BustOut-владелец
	virtual void			ReadFromSaveGame( idFile *savefile, idGameBustOutWindow* _game );

	/* [EN] SetMaterial: assigns texture by material name, caches material pointer and sets GUI sort; changes the sprite's visible picture. [RU] SetMaterial: задаёт текстуру по имени материала, кэширует указатель и ставит GUI-сортировку; меняет видимую картинку спрайта. @param name [EN] Material name (e.g. game/bustout/ball) / [RU] Имя материала (например, game/bustout/ball) */
	void					SetMaterial(const char* name);
	/* [EN] SetSize: sets width/height of the sprite in GUI units; affects drawn size and collision box for paddle/bricks. [RU] SetSize: задаёт ширину/высоту спрайта в единицах GUI; влияет на отрисовку и область столкновения платформы/кирпичей. @param _width [EN] Width in GUI units / [RU] Ширина в единицах GUI @param _height [EN] Height in GUI units / [RU] Высота в единицах GUI */
	void					SetSize( float _width, float _height );
	/* [EN] SetColor: sets RGBA tint/alpha of the sprite; bricks use pixel colors from the level image, fades use alpha. [RU] SetColor: задаёт RGBA-цвет/альфу спрайта; кирпичи берут цвет из картинки уровня, затухание использует альфу. @param r [EN] Red 0..1 / [RU] Красный 0..1 @param g [EN] Green 0..1 / [RU] Зелёный 0..1 @param b [EN] Blue 0..1 / [RU] Синий 0..1 @param a [EN] Alpha 0..1 / [RU] Альфа 0..1 */
	void					SetColor( float r, float g, float b, float a );
	/* [EN] SetVisible: shows or hides the sprite; hidden sprites are skipped by Draw/Update. [RU] SetVisible: показывает или скрывает спрайт; скрытые пропускаются в Draw/Update. @param isVisible [EN] True to show / [RU] true — показать */
	void					SetVisible( bool isVisible );

	/* [EN] Update: advances sprite by timeslice/guiTime: applies fade-out, moves by velocity and handles mini-game visual timing. Affects only BustOut arcade sprites. [RU] Update: продвигает спрайт на шаг времени/guiTime: затухание, движение по скорости и визуальный тайминг мини-игры. Влияет только на спрайты автомата BustOut. @param timeslice [EN] Time step in seconds / [RU] Шаг времени в секундах @param guiTime [EN] Current GUI time in ms / [RU] Текущее время GUI в мс */
	virtual void			Update( float timeslice, int guiTime );
	/* [EN] Draw: draws the sprite as a textured rectangle with its color/alpha using the device context; creates the visible ball/brick/paddle/power-up image. [RU] Draw: рисует спрайт как прямоугольник с текстурой, цветом и альфой через контекст устройства; создаёт видимую картинку мяча/кирпича/платформы/бонуса. @param dc [EN] Device context for 2D drawing / [RU] Контекст устройства для 2D-отрисовки */
	virtual void			Draw(idDeviceContext *dc);

private:
};

/* [EN] Ball collision result relative to a brick/paddle: COLLIDE_NONE (no hit), DOWN (hit bottom side), UP (hit top side), LEFT, RIGHT; tells the game which direction to bounce the ball. [RU] Результат столкновения мяча с кирпичом/платформой: COLLIDE_NONE (нет удара), DOWN (низ), UP (верх), LEFT, RIGHT; задаёт направление отскока мяча. */
typedef enum {
	COLLIDE_NONE = 0,
	COLLIDE_DOWN,
	COLLIDE_UP,
	COLLIDE_LEFT,
	COLLIDE_RIGHT
} collideDir_t;

/*
====================
BOBrick
[EN] One rectangular brick or the player's paddle in BustOut: position/size in
     GUI units, optional power-up it drops, broken flag and link to its BOEntity
     sprite. checkCollision decides whether/where a ball hits it, which controls
     bouncing, scoring and brick destruction in the arcade mini-game.
[RU] Один прямоугольный кирпич или платформа игрока в BustOut: позиция/размер в
     единицах GUI, необязательный бонус, флаг разрушения и ссылка на спрайт
     BOEntity. checkCollision определяет, попал ли мяч и с какой стороны, что
     управляет отскоком, счётом и разрушением кирпичей в мини-игре.
====================
*/
class BOBrick {
public:
	// [EN] Left X coordinate of the brick/paddle in GUI units. / [RU] Координата X левого края кирпича/платформы в единицах GUI.
	float			x;
	// [EN] Top Y coordinate of the brick/paddle in GUI units. / [RU] Координата Y верхнего края кирпича/платформы в единицах GUI.
	float			y;
	// [EN] Width of the rectangle in GUI units; paddle width changes with big-paddle power-up. / [RU] Ширина прямоугольника в единицах GUI; ширина платформы меняется бонусом BIGPADDLE.
	float			width;
	// [EN] Height of the rectangle in GUI units. / [RU] Высота прямоугольника в единицах GUI.
	float			height;
	// [EN] Power-up dropped when this brick breaks (NONE for ordinary bricks/paddle); controls bonus type. / [RU] Бонус, выпадающий при разрушении кирпича (NONE для обычных/платформы); задаёт тип бонуса.
	powerupType_t	powerup;

	// [EN] True after the brick is broken; broken bricks do not collide, score again or draw. / [RU] true после разрушения кирпича; разрушенные не сталкиваются, не дают счёт повторно и не рисуются.
	bool			isBroken;

	// [EN] Pointer to the BOEntity sprite that draws this brick/paddle; the sprite is owned by the window's entities list. / [RU] Указатель на спрайт BOEntity, рисующий кирпич/платформу; спрайтом владеет список entities окна.
	BOEntity		*ent;

public:
	// [EN] Default constructor: leaves geometry/links uninitialized; used when fields are filled later (e.g. inside board arrays). / [RU] Конструктор по умолчанию: не инициализирует геометрию/ссылки; используется, когда поля заполняются позже (например, в массивах доски).
					BOBrick();
	/* [EN] Full constructor: binds a sprite and sets position/size for a new brick or paddle; powerup is NONE and isBroken false initially. [RU] Полный конструктор: привязывает спрайт и задаёт позицию/размер нового кирпича или платформы; powerup = NONE, isBroken = false. @param _ent [EN] Sprite that draws this brick / [RU] Спрайт, рисующий кирпич @param _x [EN] Left X / [RU] Левый X @param _y [EN] Top Y / [RU] Верхний Y @param _width [EN] Width / [RU] Ширина @param _height [EN] Height / [RU] Высота */
					BOBrick( BOEntity *_ent, float _x, float _y, float _width, float _height );
	// [EN] Destructor: does not delete ent (owned by entities list); board cleanup deletes bricks separately. / [RU] Деструктор: не удаляет ent (им владеет entities); очистка доски удаляет кирпичи отдельно.
					~BOBrick();

	// [EN] WriteToSaveGame: saves geometry, power-up type, broken flag and index of the sprite in entities (so it can be relinked); preserves bricks/paddle across save/load. / [RU] WriteToSaveGame: сохраняет геометрию, тип бонуса, флаг разрушения и индекс спрайта в entities (для повторной привязки); сохраняет кирпичи/платформу в сейв. / @param savefile [EN] Save file being written / [RU] Файл сохранения для записи
	virtual void	WriteToSaveGame( idFile *savefile );
	// [EN] ReadFromSaveGame: restores geometry/power-up/broken state and relinks ent from game->entities by saved index. / [RU] ReadFromSaveGame: восстанавливает геометрию/бонус/разрушение и заново привязывает ent из game->entities по сохранённому индексу. / @param savefile [EN] Save file being read / [RU] Файл сохранения для чтения / @param game [EN] Owning BustOut window / [RU] Окно BustOut-владелец
	virtual void	ReadFromSaveGame( idFile *savefile, idGameBustOutWindow *game );

	/* [EN] SetColor: forwards a color to the sprite so the brick/paddle is drawn with per-brick color from the level image. [RU] SetColor: передаёт цвет спрайту, чтобы кирпич/платформа рисовались цветом из картинки уровня. @param bcolor [EN] RGBA color / [RU] RGBA-цвет */
	void			SetColor( idVec4 bcolor );
	/*
	[EN] checkCollision: checks a ball at pos moving with vel against this brick's
	     four sides using the ball radius; returns the hit side (or NONE). Drives
	     bouncing/paddle control and whether a brick gets broken.
	[RU] checkCollision: проверяет мяч в pos со скоростью vel относительно четырёх
	     сторон кирпича с учётом радиуса мяча; возвращает сторону удара (или NONE).
	     Определяет отскок/управление платформой и разрушение кирпича.
	@param pos [EN] Ball center in GUI coordinates / [RU] Центр мяча в координатах GUI
	@param vel [EN] Ball velocity vector / [RU] Вектор скорости мяча
	@return [EN] Collision side or COLLIDE_NONE / [RU] Сторона столкновения или COLLIDE_NONE
	*/
	collideDir_t	checkCollision( idVec2 pos, idVec2 vel );

private:
};

// [EN] Number of brick rows in the BustOut board (12 rows); board[j] stores bricks of row j while level images define 9 columns. / [RU] Число рядов кирпичей на доске BustOut (12 рядов); board[j] хранит кирпичи ряда j, а изображения уровней задают 9 колонок.
#define BOARD_ROWS 12

/*
====================
idGameBustOutWindow
[EN] Arcade Breakout-style mini-game window: controls paddle, balls, bricks,
     power-ups, score/lives/levels and draws them in GUI. It reacts to mouse
     clicks/keys to serve/move, plays arcade sounds and exposes run/fire/continue/
     new-game/new-level flags to .gui scripts. Self-contained toy in the interface;
     it does not change the main 3D world except through commands it explicitly sends.
[RU] Окно аркадной мини-игры в стиле Breakout: управляет платформой, мячами,
     кирпичами, бонусами, счётом/жизнями/уровнями и рисует их в GUI. Реагирует на
     клики/клавиши для подачи/движения, играет звуки автомата и отдаёт скриптам
     .gui флаги запуска/выстрела/продолжения/новой игры/нового уровня. Самостоятельная
     игрушка интерфейса; основной 3D-мир не меняет, кроме явно отправленных команд.
====================
*/
class idGameBustOutWindow : public idWindow {
public:
	/* [EN] Constructor with GUI only: creates the window bound to the local GUI and runs CommonInit to prepare sprites/state. [RU] Конструктор только с GUI: создаёт окно для локального GUI и запускает CommonInit для подготовки спрайтов/состояния. @param gui [EN] Owning local user interface / [RU] Локальный интерфейс-владелец */
	idGameBustOutWindow(idUserInterfaceLocal *gui);
	/* [EN] Constructor with device context and GUI: same setup plus the drawing context used to render the arcade screen. [RU] Конструктор с контекстом устройства и GUI: та же настройка плюс контекст отрисовки экрана автомата. @param d [EN] Device context for drawing / [RU] Контекст устройства для отрисовки @param gui [EN] Owning local user interface / [RU] Локальный интерфейс-владелец */
	idGameBustOutWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
	// [EN] Destructor: deletes all sprites in entities, bricks in board rows, power-ups/balls lists and frees levelBoardData memory. / [RU] Деструктор: удаляет спрайты entities, кирпичи в рядах board, списки бонусов/мячей и освобождает память levelBoardData.
	~idGameBustOutWindow();

	// [EN] WriteToSaveGame: saves mini-game flags, timer/gameOver, levels/bricks/score/lives/paddle/ball state, ballHitCeiling and every BOEntity so BustOut resumes after loading. / [RU] WriteToSaveGame: сохраняет флаги мини-игры, таймер/gameOver, уровни/кирпичи/счёт/жизни/платформу/мячи, ballHitCeiling и все BOEntity, чтобы BustOut продолжился после загрузки. / @param savefile [EN] Save file being written / [RU] Файл сохранения для записи
	virtual void		WriteToSaveGame( idFile *savefile );
	// [EN] ReadFromSaveGame: restores the whole BustOut state, sprites, board bricks and lists from a savegame. / [RU] ReadFromSaveGame: восстанавливает всё состояние BustOut, спрайты, кирпичи доски и списки из сохранения. / @param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
	virtual void		ReadFromSaveGame( idFile *savefile );

	/* [EN] HandleEvent: forwards input to idWindow and handles left mouse click: when no ball is in play, serves a new ball from the paddle with upward velocity. Affects only mini-game controls. [RU] HandleEvent: передаёт ввод в idWindow и обрабатывает левый клик мыши: если мячей в игре нет, подаёт новый мяч от платформы вверх. Влияет только на управление мини-игрой. @param event [EN] Input event / [RU] Событие ввода @param updateVisuals [EN] Output redraw flag / [RU] Выходной флаг перерисовки @return [EN] Command from base handler / [RU] Команда базового обработчика */
	virtual const char*	HandleEvent(const sysEvent_t *event, bool *updateVisuals);
	// [EN] PostParse: finishes parsing the window after .gui load; delegates to idWindow::PostParse and adds no custom setup here. / [RU] PostParse: завершает разбор окна после загрузки .gui; делегирует idWindow::PostParse и не добавляет своей настройки.
	virtual void		PostParse();
	/* [EN] Draw(time,x,y): runs UpdateGame every frame and draws all BOEntity sprites (paddle, bricks, balls, power-ups); this is what the player sees on the arcade screen. [RU] Draw(time,x,y): запускает UpdateGame каждый кадр и рисует все спрайты BOEntity (платформу, кирпичи, мячи, бонусы); это картинка на экране автомата. @param time [EN] Current GUI time in ms / [RU] Текущее время GUI в мс @param x [EN] Window X / [RU] X окна @param y [EN] Window Y / [RU] Y окна */
	virtual void		Draw(int time, float x, float y);
	/* [EN] Activate(activate): called when the window opens/closes; in this original implementation returns an empty string and changes no state. [RU] Activate(activate): вызывается при открытии/закрытии окна; в оригинале возвращает пустую строку и не меняет состояние. @param activate [EN] True on open / [RU] true при открытии @return [EN] Empty command string / [RU] Пустая строка команды */
	virtual const char*	Activate(bool activate);
	/* [EN] GetWinVarByName: exposes gamerunning, onFire, onContinue, onNewGame, onNewLevel to GUI scripts, else delegates to idWindow; lets .gui buttons control the mini-game. [RU] GetWinVarByName: отдаёт скриптам GUI переменные gamerunning, onFire, onContinue, onNewGame, onNewLevel, иначе делегирует в idWindow; так кнопки .gui управляют мини-игрой. @param _name [EN] Requested variable name / [RU] Имя запрошенной переменной @param winLookup [EN] Lookup mode flag / [RU] Флаг режима поиска @param owner [EN] Optional output owner window / [RU] Необязательный выходной указатель окна-владельца @return [EN] GUI variable or base result / [RU] Переменная GUI или результат базового класса */
	virtual idWinVar *	GetWinVarByName	(const char *_name, bool winLookup = false, drawWin_t** owner = NULL);

	// [EN] Owned list of all BOEntity sprites in the mini-game (including paddle/bricks/balls/power-ups); drawn each frame and deleted in destructor. / [RU] Список всех принадлежащих окну спрайтов BOEntity (платформа/кирпичи/мячи/бонусы); рисуются каждый кадр и удаляются в деструкторе.
	idList<BOEntity*>	entities;

private:
	// [EN] CommonInit: precaches arcade materials/sounds, resets game state, initializes level data and creates the paddle brick/sprite. / [RU] CommonInit: предзагружает материалы/звуки автомата, сбрасывает состояние, инициализирует данные уровней и создаёт платформу-кирпич/спрайт.
	void				CommonInit();
	// [EN] ResetGameState: resets flags, timer step, gameOver, score, paddle/ball timers/speeds and lives to start values; called for a new game/construction. / [RU] ResetGameState: сбрасывает флаги, шаг времени, gameOver, счёт, таймеры/скорости платформы/мяча и жизни к стартовым значениям; вызывается для новой игры/конструктора.
	void				ResetGameState();

	// [EN] ClearBoard: removes/deletes all bricks from board rows, clears board flags and marks bricks count zero; used when a level ends or a new board is loaded. / [RU] ClearBoard: удаляет кирпичи из рядов board, сбрасывает флаги доски и обнуляет число кирпичей; используется при завершении уровня или загрузке новой доски.
	void				ClearBoard();
	// [EN] ClearPowerups: marks/removes active falling power-up sprites from the powerUps list so old bonuses disappear. / [RU] ClearPowerups: помечает/удаляет активные падающие бонусы из powerUps, чтобы старые бонусы исчезли.
	void				ClearPowerups();
	// [EN] ClearBalls: removes active ball sprites from balls, marks them removed and resets ballsInPlay to 0; used on level end or game reset. / [RU] ClearBalls: удаляет активные мячи из balls, помечает их removed и сбрасывает ballsInPlay в 0; используется в конце уровня или сбросе игры.
	void				ClearBalls();

	// [EN] LoadBoardFiles: allocates levelBoardData and reads numLevels 9x12 RGBA TGA images (guis/assets/bustout/levelN.tga) once, caching brick colors/power-ups for all levels. / [RU] LoadBoardFiles: выделяет levelBoardData и один раз читает numLevels RGBA-картинок 9x12 TGA (guis/assets/bustout/levelN.tga), кэшируя цвета кирпичей/бонусы для всех уровней.
	void				LoadBoardFiles();
	// [EN] SetCurrentBoard: reads the current level image from cache, creates BOEntity/BOBrick for each opaque pixel (9 columns x 12 rows), applies color and power-up type, fills board rows and increments numBricks. This builds what the player sees and breaks. / [RU] SetCurrentBoard: берёт изображение текущего уровня из кэша, создаёт BOEntity/BOBrick для каждого непрозрачного пикселя (9 колонок x 12 рядов), применяет цвет и тип бонуса, заполняет ряды board и увеличивает numBricks. Формирует то, что игрок видит и разбивает.
	void				SetCurrentBoard();
	// [EN] UpdateGame: handles New Game/Continue flags, updates paddle/balls/power-ups, checks collisions, bricks/score/lives/levels, and ends in Game Over; main per-frame loop of the mini-game only. / [RU] UpdateGame: обрабатывает флаги новой игры/продолжения, обновляет платформу/мячи/бонусы, проверяет столкновения, кирпичи/счёт/жизни/уровни и завершает Game Over; главный покадровый цикл мини-игры.
	void				UpdateGame();
	// [EN] UpdatePowerups: moves falling bonuses down, removes ones below screen, checks collision with paddle and applies BIGPADDLE/MULTIBALL effects with arcade sound. Only affects the mini-game. / [RU] UpdatePowerups: двигает падающие бонусы вниз, удаляет ушедшие за экран, проверяет столкновение с платформой и применяет BIGPADDLE/MULTIBALL со звуком автомата. Влияет только на мини-игру.
	void				UpdatePowerups();
	// [EN] UpdatePaddle: moves the paddle horizontally following mouse/input, clamps it to screen, adjusts width during big-paddle time and updates its brick/sprite position. Affects player control in the arcade game. / [RU] UpdatePaddle: двигает платформу по горизонтали за мышью/вводом, ограничивает экраном, меняет ширину на время big-paddle и обновляет позицию кирпича/спрайта. Влияет на управление в мини-игре.
	void				UpdatePaddle();
	// [EN] UpdateBall: moves every active ball, bounces it from walls/paddle/bricks using checkCollision, breaks bricks and drops power-ups, removes lost balls and handles scoring. Main physics/play of the arcade mini-game. / [RU] UpdateBall: двигает активные мячи, отражает от стен/платформы/кирпичей через checkCollision, ломает кирпичи и роняет бонусы, удаляет потерянные мячи и считает очки. Основная физика/игра мини-игры.
	void				UpdateBall();
	// [EN] UpdateScore: on Game Over sends the GameOver named event; otherwise updates score/next-ball threshold, checks level complete (numBricks==0) and advances/restarts board; controls score/lives/level progression in the mini-game. / [RU] UpdateScore: при Game Over шлёт именованное событие GameOver; иначе обновляет счёт/порог доп. мяча, проверяет завершение уровня (numBricks==0) и переходит/перезапускает доску; управляет счётом/жизнями/уровнями в мини-игре.
	void				UpdateScore();

	// [EN] CreateNewBall: allocates a hidden BOEntity ball with ball material/size, adds it to balls/entities and increments ballsInPlay; returns it for serving. / [RU] CreateNewBall: создаёт скрытый спрайт мяча BOEntity с материалом/размером мяча, добавляет в balls/entities и увеличивает ballsInPlay; возвращает для подачи. / @return [EN] New ball sprite / [RU] Новый спрайт мяча
	BOEntity *			CreateNewBall();
	// [EN] CreatePowerup: creates a falling BOEntity power-up at the broken brick position with material matching brick->powerup type and appends to powerUps/entities; drops bonuses into play. / [RU] CreatePowerup: создаёт падающий бонус BOEntity у разрушенного кирпича с материалом по brick->powerup и добавляет в powerUps/entities; выбрасывает бонусы в игру. / @param brick [EN] Broken brick that spawned the power-up / [RU] Разрушенный кирпич-источник бонуса / @return [EN] New power-up sprite / [RU] Новый спрайт бонуса
	BOEntity *			CreatePowerup( BOBrick *brick );

	/* [EN] ParseInternalVar: reads custom .gui variables gamerunning, onFire, onContinue, onNewGame, onNewLevel and numLevels (which triggers LoadBoardFiles); otherwise delegates to idWindow. Lets a .gui file preconfigure the mini-game. [RU] ParseInternalVar: читает собственные переменные .gui gamerunning, onFire, onContinue, onNewGame, onNewLevel и numLevels (запускает LoadBoardFiles); иначе делегирует idWindow. Позволяет .gui-файлу заранее настроить мини-игру. @param name [EN] Variable name / [RU] Имя переменной @param src [EN] Parser at value / [RU] Парсер на значении @return [EN] True if handled / [RU] true, если обработано */
	virtual bool		ParseInternalVar(const char *name, idParser *src);

private:

	// [EN] GUI script flag: true while the BustOut game loop is running; UpdateGame simulates only when true. / [RU] Флаг для скриптов GUI: true, пока идёт игровой цикл BustOut; UpdateGame моделирует игру только при true.
	idWinBool			gamerunning;
	// [EN] GUI script flag: set by Fire/start button; causes a new ball to be served when processed. / [RU] Флаг для скриптов GUI: ставится кнопкой Fire/старт; при обработке запускает подачу нового мяча.
	idWinBool			onFire;
	// [EN] GUI script flag: set by Continue after Game Over; resets gameOver/lives to continue playing. / [RU] Флаг для скриптов GUI: ставится кнопкой Continue после Game Over; сбрасывает gameOver/жизни для продолжения.
	idWinBool			onContinue;
	// [EN] GUI script flag: set by New Game; triggers full ResetGameState and board reload. / [RU] Флаг для скриптов GUI: ставится кнопкой New Game; запускает полный ResetGameState и перезагрузку доски.
	idWinBool			onNewGame;
	// [EN] GUI script flag: set by New Level; advances/loads the next board level when processed. / [RU] Флаг для скриптов GUI: ставится кнопкой New Level; при обработке переводит/загружает следующий уровень доски.
	idWinBool			onNewLevel;

	// [EN] Fixed simulation step in seconds used for ball/paddle/power-up motion each frame; keeps mini-game physics stable. / [RU] Фиксированный шаг симуляции в секундах для движения мячей/платформы/бонусов каждый кадр; стабилизирует физику мини-игры.
	float				timeSlice;
	// [EN] True after lives run out; blocks play and makes UpdateScore fire the GameOver event. / [RU] true после потери всех жизней; блокирует игру и заставляет UpdateScore вызвать событие GameOver.
	bool				gameOver;

	// [EN] Number of level board images configured by .gui (numLevels); SetCurrentBoard cycles currentLevel modulo this count. / [RU] Число изображений уровней из .gui (numLevels); SetCurrentBoard циклит currentLevel по этому числу.
	int					numLevels;
	// [EN] Heap buffer with all level RGBA images (9x12 pixels * 4 bytes * numLevels) used to build bricks/power-ups; allocated in LoadBoardFiles and freed in destructor. / [RU] Буфер в куче со всеми RGBA-картинками уровней (9x12 пикселей * 4 байта * numLevels) для построения кирпичей/бонусов; выделяется в LoadBoardFiles и освобождается в деструкторе.
	byte *				levelBoardData;
	// [EN] True once levelBoardData images have been loaded, so LoadBoardFiles does not read files twice. / [RU] true после загрузки картинок levelBoardData, чтобы LoadBoardFiles не читал файлы повторно.
	bool				boardDataLoaded;

	// [EN] Number of unbroken bricks remaining on the current board; reaching 0 completes the level and loads the next board. / [RU] Число целых кирпичей на текущей доске; достижение 0 завершает уровень и загружает следующую доску.
	int					numBricks;
	// [EN] Current level number (1-based); chooses the board image via (currentLevel-1) % numLevels. / [RU] Номер текущего уровня (с 1); выбирает картинку доски через (currentLevel-1) % numLevels.
	int					currentLevel;

	// [EN] Pending score/update flag: set when a brick/level ends or timeout occurs, consumed by UpdateScore once. / [RU] Флаг отложенного обновления счёта: ставится при разрушении кирпича/конце уровня или таймауте, обрабатывается UpdateScore один раз.
	bool				updateScore;
	// [EN] Current player score in the BustOut mini-game; shown in GUI and checked for extra-ball threshold. / [RU] Текущий счёт игрока в мини-игре BustOut; показывается в GUI и проверяется для порога дополнительного мяча.
	int					gameScore;
	// [EN] Score value at which the next extra ball is awarded (incremented by 10000 each time); affects lives/survival. / [RU] Значение счёта для следующего дополнительного мяча (увеличивается на 10000 каждый раз); влияет на жизни/выживание.
	int					nextBallScore;

	// [EN] GUI time in ms until which the BIGPADDLE power-up is active; 0 means normal paddle width. / [RU] Время GUI в мс, до которого действует бонус BIGPADDLE; 0 — обычная ширина платформы.
	int					bigPaddleTime;
	// [EN] Current paddle horizontal velocity in GUI units/s, used to move it smoothly from input; affects player control feel. / [RU] Текущая горизонтальная скорость платформы в единицах GUI/с для плавного движения от ввода; влияет на ощущение управления.
	float				paddleVelocity;

	// [EN] Base ball speed in GUI units/s; sets bounce speed and may change during play. / [RU] Базовая скорость мяча в единицах GUI/с; задаёт скорость отскока и может меняться в игре.
	float				ballSpeed;
	// [EN] Number of spare balls/lives remaining; when it reaches 0 the mini-game ends with Game Over. / [RU] Число запасных мячей/жизней; при 0 мини-игра заканчивается Game Over.
	int					ballsRemaining;
	// [EN] Number of balls currently active in play (tracked when balls are created/removed). / [RU] Число мячей, активных в игре (отслеживается при создании/удалении мячей).
	int					ballsInPlay;
	// [EN] Flag set when a ball hits the top of the playfield; used by mini-game logic for that event/sound. / [RU] Флаг удара мяча о верхнюю границу поля; используется логикой мини-игры для события/звука.
	bool				ballHitCeiling;

	// [EN] Non-owning list of pointers to active ball BOEntity sprites (owned by entities); used for ball updates/removal. / [RU] Список указателей без владения на активные спрайты мячей BOEntity (владелец — entities); используется для обновления/удаления мячей.
	idList<BOEntity*>	balls;
	// [EN] Non-owning list of pointers to active falling power-up sprites (owned by entities); used for power-up updates. / [RU] Список указателей без владения на активные падающие бонусы (владелец — entities); используется для обновления бонусов.
	idList<BOEntity*>	powerUps;

	// [EN] Owned paddle brick (rectangle + sprite) controlled by the player; created in CommonInit and moves at the bottom of the board. / [RU] Кирпич-платформа (прямоугольник + спрайт), управляемый игроком; создаётся в CommonInit и двигается внизу доски.
	BOBrick				*paddle;
	// [EN] Array of board rows (BOARD_ROWS=12); each row owns a list of BOBrick* bricks built from the level image, deleted by ClearBoard/destructor. / [RU] Массив рядов доски (BOARD_ROWS=12); каждый ряд владеет списком кирпичей BOBrick* из картинки уровня, удаляются в ClearBoard/деструкторе.
	idList<BOBrick*>	board[BOARD_ROWS];
};

// [EN] End of the BustOut mini-game header include guard. / [RU] Конец стража включения заголовка мини-игры BustOut.
#endif //__GAME_BUSTOUT_WINDOW_H__
