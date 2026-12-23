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
[EN] File overview (GameSSDWindow.h): the SSD arcade mini-game shown on an in-game
     PDA screen. Defines the base pooled SSDEntity (position/size/radius, material,
     text, hit-testing, perspective world-to-screen projection, draw, save/load),
     and its specialized entities: movers, asteroids, astronauts, explosions,
     score popups, projectiles, powerups, plus the SSDCrossHair reticle and the
     idGameSSDWindow widget that parses level/weapon data, runs the game loop,
     spawns entities, fires weapons, tracks score/health/level progress, refreshes
     GUI state strings and saves/loads the whole mini-game. It is a self-contained
     in-game arcade game; it does not alter the main Doom 3 world, only the PDA
     GUI/player intermission experience.
[RU] Обзор файла (GameSSDWindow.h): аркадная мини-игра SSD на экране PDA. Описывает
     базовую сущность SSDEntity из пула (позиция/размер/радиус, материал, текст,
     проверка попаданий, перспективная проекция мира на экран, отрисовка,
     сохранение/загрузка) и специализированных сущностей: движущиеся, астероиды,
     астронавты, взрывы, всплывающие очки, снаряды, бонусы, прицел SSDCrossHair и
     виджет idGameSSDWindow, который разбирает данные уровней/оружия, крутит игровой
     цикл, спавнит сущностей, стреляет, ведёт счёт/здоровье/прогресс, обновляет
     строки состояния GUI и сохраняет/загружает мини-игру целиком. Это автономная
     аркада внутри игры: она не меняет основной мир Doom 3, а влияет только на GUI
     PDA и впечатления игрока между боями.
=============================================================================
*/
// [EN] Include guard for the SSD mini-game header. / [RU] Страж включения заголовка мини-игры SSD.
#ifndef __GAME_SSD_WINDOW_H__
#define __GAME_SSD_WINDOW_H__

// [EN] Forward declaration: the owning mini-game window class. / [RU] Предварительное объявление: класс окна мини-игры-владельца.
class idGameSSDWindow;

/*
====================
SSDCrossHair
[EN] Aiming reticle of the SSD mini-game: stores material pointers for the
     standard and super-blaster crosshairs, the active type, its width/height and
     serializes/draws it at the mouse cursor. Shows where the player aims on the
     PDA screen.
[RU] Прицел мини-игры SSD: хранит материалы обычного и усиленного (super blaster)
     прицелов, активный тип, ширину/высоту, сохраняется и рисуется у курсора мыши.
     Показывает, куда игрок целится на экране PDA.
====================
*/
class SSDCrossHair {

public:
	/* [EN] Crosshair type indices: CROSSHAIR_STANDARD (0) normal reticle, CROSSHAIR_SUPER (1) upgraded super-blaster reticle, CROSSHAIR_COUNT (2) total count used for arrays. [RU] Индексы типов прицела: CROSSHAIR_STANDARD (0) обычный, CROSSHAIR_SUPER (1) усиленный для super blaster, CROSSHAIR_COUNT (2) общее число для массивов. */
	enum {
		CROSSHAIR_STANDARD = 0,
		CROSSHAIR_SUPER,
		CROSSHAIR_COUNT
	};
	// [EN] Resolved material pointer for each crosshair type (indexed by CROSSHAIR_*). / [RU] Указатели материалов для каждого типа прицела (по индексу CROSSHAIR_*).
	const idMaterial*	crosshairMaterial[CROSSHAIR_COUNT];
	// [EN] Index of the crosshair currently shown (CROSSHAIR_STANDARD or CROSSHAIR_SUPER). / [RU] Индекс активного прицела (CROSSHAIR_STANDARD или CROSSHAIR_SUPER).
	int					currentCrosshair;
	// [EN] Width and height of the drawn crosshair in GUI units. / [RU] Ширина и высота рисуемого прицела в единицах GUI.
	float				crosshairWidth, crosshairHeight;

public:
	/* [EN] Constructor: initializes the crosshair state to defaults before InitCrosshairs loads materials. [RU] Конструктор: инициализирует состояние прицела до загрузки материалов в InitCrosshairs. */
				SSDCrossHair();
	// [EN] Destructor: releases crosshair state (materials are owned by the material manager). / [RU] Деструктор: освобождает состояние прицела (материалы принадлежат менеджеру материалов).
				~SSDCrossHair();

	/* [EN] WriteToSaveGame: serializes active crosshair type and dimensions into the savegame so a reload keeps the same reticle. [RU] WriteToSaveGame: сохраняет тип активного прицела и размеры в сохранение, чтобы после загрузки прицел остался тем же. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: restores active crosshair type and dimensions from the savegame. [RU] ReadFromSaveGame: восстанавливает тип и размеры прицела из сохранения. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	ReadFromSaveGame( idFile *savefile );

	// [EN] InitCrosshairs: loads standard and super crosshair materials and sets their draw size. / [RU] InitCrosshairs: загружает материалы обычного и усиленного прицелов и задаёт их размер.
	void		InitCrosshairs();
	/* [EN] Draw: draws the current crosshair material centered on the cursor position; visual aiming feedback for the mini-game. [RU] Draw: рисует текущий материал прицела в позиции курсора; визуальная обратная связь прицеливания. @param dc [EN] Device context / [RU] Контекст устройства @param cursor [EN] Cursor position / [RU] Позиция курсора */
	void		Draw(idDeviceContext *dc, const idVec2& cursor);
};

/* [EN] SSD_ENTITY_* enum: entity kind tags stored in SSDEntity::type and used to dispatch to the right pool on load: SSD_ENTITY_BASE=0 plain base, SSD_ENTITY_ASTEROID, SSD_ENTITY_ASTRONAUT, SSD_ENTITY_EXPLOSION, SSD_ENTITY_POINTS (score popups), SSD_ENTITY_PROJECTILE, SSD_ENTITY_POWERUP. [RU] Перечисление SSD_ENTITY_*: теги типа сущности в SSDEntity::type для выбора нужного пула при загрузке: SSD_ENTITY_BASE=0 базовая, SSD_ENTITY_ASTEROID, SSD_ENTITY_ASTRONAUT, SSD_ENTITY_EXPLOSION, SSD_ENTITY_POINTS (всплывающие очки), SSD_ENTITY_PROJECTILE, SSD_ENTITY_POWERUP. */
enum {
	SSD_ENTITY_BASE = 0,
	SSD_ENTITY_ASTEROID,
	SSD_ENTITY_ASTRONAUT,
	SSD_ENTITY_EXPLOSION,
	SSD_ENTITY_POINTS,
	SSD_ENTITY_PROJECTILE,
	SSD_ENTITY_POWERUP
};

/*
====================
SSDEntity
[EN] Base class for every object in the SSD mini-game. Holds pooled-slot state
     (inUse), kind/id, material and text presentation, a 3D position projected
     with a simple perspective camera, radius/hitRadius hit testing, timing from
     the game clock (ssdTime), virtual update/draw/hit callbacks and savegame
     serialization. Subclasses implement motion, destruction and score effects;
     defines how every asteroid, astronaut, explosion and powerup behaves.
[RU] Базовый класс всех объектов мини-игры SSD: состояние слота пула (inUse), тип/id,
     материал и текст, 3D-позицию с простой перспективной проекцией на экран,
     радиусы попадания, тайминг от игровых часов (ssdTime), виртуальные
     update/draw/onHit и сохранение. Наследники задают движение, уничтожение и
     очки; определяет поведение астероидов, астронавтов, взрывов и бонусов.
====================
*/
class SSDEntity  {

public:
	//SSDEntity Information
	// [EN] Entity kind tag from the SSD_ENTITY_* enum; selects the pool and behavior. / [RU] Тег типа из перечисления SSD_ENTITY_*; определяет пул и поведение.
	int					type;
	// [EN] Slot id inside its static pool; written to saves so entities are restored into the same slot. / [RU] Id слота в статическом пуле; пишется в сохранение для восстановления в тот же слот.
	int					id;
	// [EN] Material name string used to resolve/reload the visual material. / [RU] Строка имени материала для поиска/перезагрузки визуального материала.
	idStr				materialName;
	// [EN] Resolved material pointer drawn for this entity (SS_GUI sort). / [RU] Указатель материала, рисуемого для сущности (сортировка SS_GUI).
	const idMaterial*	material;
	// [EN] 3D world-space position projected to the screen with perspective. / [RU] 3D-позиция в мировых координатах, проецируемая на экран с перспективой.
	idVec3				position;
	// [EN] Base size (width, height) of the drawn quad in world units. / [RU] Базовый размер (ширина, высота) рисуемого квада в мировых единицах.
	idVec2				size;
	// [EN] Logical collision radius of the entity. / [RU] Логический радиус столкновения сущности.
	float				radius;
	// [EN] Effective hit-test radius (radius * hit factor, e.g. 0.3 for astronauts). / [RU] Эффективный радиус попадания (радиус * множитель, напр. 0.3 у астронавтов).
	float				hitRadius;
	// [EN] Rotation angle in degrees passed to rotated material drawing. / [RU] Угол поворота в градусах для отрисовки повёрнутого материала.
	float				rotation;

	// [EN] RGBA tint color of the material. / [RU] Цвет-тонировка RGBA материала.
	idVec4				matColor;

	// [EN] Optional floating text (e.g. score popup value) drawn over the entity. / [RU] Необязательный текст поверх сущности (например, число очков).
	idStr				text;
	// [EN] Text scale factor for the floating text. / [RU] Масштаб текста.
	float				textScale;
	// [EN] RGBA color of the floating text. / [RU] Цвет RGBA текста.
	idVec4				foreColor;

	// [EN] Owning idGameSSDWindow (game clock, device context, score callbacks). / [RU] Окно мини-игры-владелец (игровые часы, контекст устройства, счёт).
	idGameSSDWindow*	game;
	// [EN] Current game time (ms) when the entity was last updated. / [RU] Текущее игровое время (мс) последнего обновления сущности.
	int					currentTime;
	// [EN] Game time (ms) of the previous update; 0 means the first update initializes timing only. / [RU] Игровое время (мс) прошлого обновления; 0 — первое обновление только задаёт тайминг.
	int					lastUpdate;
	// [EN] Elapsed time (ms) since the previous update, used by motion/animation. / [RU] Прошедшее время (мс) с прошлого обновления, используется движением/анимацией.
	int					elapsed;

	// [EN] Set true when the entity is finished; it will be removed and its pool slot reused. / [RU] Ставится true по завершении сущности; она удаляется, а слот пула переиспользуется.
	bool				destroyed;
	// [EN] If true, HitTest and shots ignore this entity (non-targetable). / [RU] Если true, HitTest и выстрелы игнорируют сущность (не цель).
	bool				noHit;
	// [EN] If true, contact with the player does not damage/score (e.g. score popups, saved astronauts). / [RU] Если true, контакт с игроком не наносит урон/не меняет счёт (очки, спасённые астронавты).
	bool				noPlayerDamage;

	// [EN] Pool occupancy flag: true while this slot holds a live entity. / [RU] Флаг занятости пула: true, пока слот содержит активную сущность.
	bool				inUse;


public:
	/* [EN] Constructor: initializes the base entity fields (type, material, vectors, colors, flags) to safe defaults. [RU] Конструктор: инициализирует базовые поля сущности безопасными значениями. */
						SSDEntity();
	// [EN] Virtual destructor: allows subclass cleanup through SSDEntity pointers. / [RU] Виртуальный деструктор: корректное освобождение наследников через указатель SSDEntity.
	virtual				~SSDEntity();

	/* [EN] WriteToSaveGame: virtual serialization of all base entity fields (type, material, transform, colors, text, timing, flags) for savegames. [RU] WriteToSaveGame: виртуальная сериализация базовых полей сущности (тип, материал, трансформация, цвета, текст, тайминг, флаги). @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void		WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: virtual restoration of base entity fields; re-resolves the material and re-links the owning game window. [RU] ReadFromSaveGame: виртуальное восстановление базовых полей; заново ищет материал и привязывает окно игры. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно SSD-владелец */
	virtual void		ReadFromSaveGame( idFile *savefile,  idGameSSDWindow* _game );

	// [EN] EntityInit: resets the entity to neutral defaults (inUse=false, zero position/size, white colors, empty text) before reuse. / [RU] EntityInit: сбрасывает сущность к значениям по умолчанию (inUse=false, нулевые позиция/размер, белые цвета, пустой текст) перед переиспользованием.
	void				EntityInit();

	/* [EN] SetGame: stores the owning mini-game window pointer used for time, drawing and score events. [RU] SetGame: сохраняет указатель окна мини-игры для времени, отрисовки и счёта. @param _game [EN] Owning SSD window / [RU] Окно SSD-владелец */
	void				SetGame(idGameSSDWindow* _game);
	/* [EN] SetMaterial: resolves a material by name through the declaration manager and sets GUI sort mode for drawing. [RU] SetMaterial: находит материал по имени через менеджер и ставит GUI-сортировку для отрисовки. @param _name [EN] Material name / [RU] Имя материала */
	void				SetMaterial(const char* _name);
	/* [EN] SetPosition: assigns the entity's 3D world position. [RU] SetPosition: задаёт 3D-позицию сущности. @param _position [EN] New position / [RU] Новая позиция */
	void				SetPosition(const idVec3& _position);
	/* [EN] SetSize: assigns the entity's quad width/height. [RU] SetSize: задаёт ширину/высоту квада сущности. @param _size [EN] New size / [RU] Новый размер */
	void				SetSize(const idVec2& _size);
	/* [EN] SetRadius: sets collision radius and computes hitRadius = radius * hitFactor (tunable target size). [RU] SetRadius: задаёт радиус и вычисляет hitRadius = радиус * hitFactor (настраиваемый размер цели). @param _radius [EN] Collision radius / [RU] Радиус @param _hitFactor [EN] Hit radius factor / [RU] Множитель радиуса попадания */
	void				SetRadius(float _radius, float _hitFactor = 1.0f);
	/* [EN] SetRotation: assigns the rotation angle (degrees) used when drawing the material. [RU] SetRotation: задаёт угол поворота (градусы) для отрисовки материала. @param _rotation [EN] Angle / [RU] Угол */
	void				SetRotation(float _rotation);

	// [EN] Update: advances entity time from game->ssdTime, skips the first update to initialize lastUpdate, then computes elapsed ms and calls virtual EntityUpdate. / [RU] Update: обновляет время сущности из game->ssdTime, первое обновление только инициализирует lastUpdate, затем считает elapsed и вызывает EntityUpdate.
	void				Update();
	/* [EN] HitTest: returns true if screen point pt hits this entity; respects noHit and scales hitRadius with perspective depth for fair aiming. [RU] HitTest: true, если экранная точка pt попадает в сущность; учитывает noHit и масштабирует радиус по глубине для честного прицеливания. @param pt [EN] Screen point / [RU] Экранная точка @return [EN] True on hit / [RU] true при попадании */
	bool				HitTest(const idVec2& pt);


	// [EN] EntityUpdate: virtual per-entity motion/animation callback, overridden by subclasses (empty for base). / [RU] EntityUpdate: виртуальный callback движения/анимации сущности, переопределяется наследниками (для базы пуст).
	virtual void		EntityUpdate() {};
	/* [EN] Draw: projects position/size to screen, draws the rotated material and optional floating text using the device context. [RU] Draw: проецирует позицию/размер на экран, рисует повёрнутый материал и необязательный текст. @param dc [EN] Device context / [RU] Контекст устройства */
	virtual void		Draw(idDeviceContext *dc);
	// [EN] DestroyEntity: virtual cleanup that normally marks the pooled slot free (inUse=false). / [RU] DestroyEntity: виртуальная очистка, обычно освобождает слот пула (inUse=false).
	virtual void		DestroyEntity();

	/* [EN] OnHit: virtual callback when the entity is shot/hit with a mouse key; subclasses apply damage, open powerups, etc. (default no-op). [RU] OnHit: виртуальный callback при попадании выстрелом (клавишей мыши); наследники наносят урон, открывают бонусы и т.п. (по умолчанию пусто). @param key [EN] Mouse key / [RU] Кнопка мыши */
	virtual void		OnHit(int key) {};
	// [EN] OnStrikePlayer: virtual callback when the entity reaches/strikes the player; subclasses apply damage, save astronauts or activate powerups (default no-op). / [RU] OnStrikePlayer: виртуальный callback при достижении игрока; наследники наносят урон, спасают астронавтов или активируют бонусы (по умолчанию пусто).
	virtual void		OnStrikePlayer() {};

	/* [EN] WorldToScreen (bounds): projects both corners of a 3D bounds and returns the screen-space bounds; used to compute the drawn quad size. [RU] WorldToScreen (bounds): проецирует оба угла 3D-бокса и возвращает экранные границы; для размера рисуемого квада. @param worldBounds [EN] 3D bounds / [RU] 3D-границы @return [EN] Screen bounds / [RU] Экранные границы */
	idBounds			WorldToScreen(const idBounds worldBounds);
	/* [EN] WorldToScreen (point): perspective projection of a 3D world point to 2D GUI coordinates (returns z depth); camera at distance d = 0.5*V_WIDTH*tan(45°). [RU] WorldToScreen (точка): перспективная проекция 3D-точки в 2D-координаты GUI (z — глубина); камера на расстоянии d = 0.5*V_WIDTH*tan(45°). @param worldPos [EN] World point / [RU] Мировая точка @return [EN] Screen position with depth / [RU] Экранная позиция с глубиной */
	idVec3				WorldToScreen(const idVec3& worldPos);

	/* [EN] ScreenToWorld: converts screen coordinates back to the flat game-world plane (x/y relative to screen center, z preserved); used for spawning popups/aiming. [RU] ScreenToWorld: переводит экранные координаты обратно на плоскость игрового мира (x/y от центра экрана, z сохраняется); для спавна очков/прицеливания. @param screenPos [EN] Screen point / [RU] Экранная точка @return [EN] World point / [RU] Мировая точка */
	idVec3				ScreenToWorld(const idVec3& screenPos);

};

/* [EN] SSDMover section: SSDEntity subclass with constant linear speed and rotation speed; base for freely floating objects (asteroids, astronauts, powerups) that drift across the screen and spin. [RU] Раздел SSDMover: наследник SSDEntity с постоянной линейной и угловой скоростью; база для свободно летящих объектов (астероидов, астронавтов, бонусов), дрейфующих по экрану и вращающихся. */
/*
*****************************************************************************
* SSDMover
****************************************************************************
*/

/*
====================
SSDMover
[EN] Moving SSD entity: adds velocity (speed x/y/z) and rotationSpeed; MoverInit
     sets them, EntityUpdate integrates position/rotation over elapsed time and
     destroys the object when it leaves the screen. Moves asteroids, astronauts
     and powerups toward/away from the player.
[RU] Движущаяся сущность SSD: добавляет скорость (speed x/y/z) и скорость вращения
     rotationSpeed; MoverInit задаёт их, EntityUpdate двигает позицию/поворот за
     elapsed и уничтожает объект за экраном. Двигает астероиды, астронавтов и бонусы.
====================
*/
class SSDMover : public SSDEntity {

public:
	// [EN] Linear velocity vector (x, y, z-depth) in world units per second. / [RU] Вектор линейной скорости (x, y, z-глубина) в мировых единицах в секунду.
	idVec3				speed;
	// [EN] Rotation speed in degrees/radians per update used to spin the visual. / [RU] Скорость вращения для визуального поворота.
	float				rotationSpeed;

public:
	// [EN] Constructor: initializes mover fields before Init/MoverInit. / [RU] Конструктор: инициализирует поля движущейся сущности.
						SSDMover();
	// [EN] Virtual destructor. / [RU] Виртуальный деструктор.
	virtual				~SSDMover();

	/* [EN] WriteToSaveGame: serializes base entity fields plus speed and rotationSpeed. [RU] WriteToSaveGame: сохраняет базовые поля, а также speed и rotationSpeed. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: restores base fields plus speed and rotationSpeed after loading a save. [RU] ReadFromSaveGame: восстанавливает базовые поля, speed и rotationSpeed при загрузке. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	virtual void	ReadFromSaveGame( idFile *savefile,  idGameSSDWindow* _game  );

	/* [EN] MoverInit: applies linear speed vector and rotation speed to the mover. [RU] MoverInit: задаёт вектор скорости и скорость вращения. @param _speed [EN] Velocity / [RU] Скорость @param _rotationSpeed [EN] Rotation speed / [RU] Скорость вращения */
	void				MoverInit(const idVec3& _speed, float _rotationSpeed);

	// [EN] EntityUpdate: virtual motion update; base mover advances position by speed*elapsed and rotation, subclasses refine/override. / [RU] EntityUpdate: виртуальное обновление движения; база двигает позицию на speed*elapsed и поворот, наследники уточняют.
	virtual void		EntityUpdate();


};

/* [EN] SSDAsteroid section: fast drifting space rock that damages the player on contact and can be shot for points; uses a fixed pool of MAX_ASTEROIDS reusable instances and static load/save helpers. [RU] Раздел SSDAsteroid: космический камень, дрейфующий по экрану, ранит игрока при столкновении и сбивается выстрелом за очки; использует пул из MAX_ASTEROIDS переиспользуемых экземпляров и статические save/load помощники. */
/*
*****************************************************************************
* SSDAsteroid
****************************************************************************
*/

// [EN] MAX_ASTEROIDS: size of the static asteroid pool (64) limiting simultaneous asteroids. / [RU] MAX_ASTEROIDS: размер статического пула астероидов (64), ограничивает их число одновременно.
#define MAX_ASTEROIDS 64

/*
====================
SSDAsteroid
[EN] Asteroid game object: HP, speed/rotation, score value and damage handled by
     idGameSSDWindow. Gets a free slot from asteroidPool, drifts, can be hit by
     shots (HitAsteroid) or strike the player (AsteroidStruckPlayer), spawns
     explosion/points and is serialized through static Write/ReadAsteroids.
[RU] Игровой астероид: здоровье, скорость/вращение, очки и урон обрабатываются
     idGameSSDWindow. Берёт свободный слот из asteroidPool, летит, сбивается
     выстрелами или бьёт игрока, создаёт взрыв/очки; сохраняется через
     WriteAsteroids/ReadAsteroids.
====================
*/
class SSDAsteroid : public SSDMover {

public:

	// [EN] Asteroid health points; each shot reduces it until destroyed. / [RU] Здоровье астероида; каждый выстрел уменьшает его до разрушения.
	int					health;

public:
	// [EN] Constructor: registers the entity type and defaults before Init. / [RU] Конструктор: задаёт тип сущности и значения до Init.
						SSDAsteroid();
	// [EN] Destructor: releases asteroid instance state. / [RU] Деструктор: освобождает состояние экземпляра астероида.
						~SSDAsteroid();

	/* [EN] WriteToSaveGame: serializes asteroid base/mover fields and health. [RU] WriteToSaveGame: сохраняет поля базы/движения и здоровье астероида. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: restores asteroid state and health from a savegame. [RU] ReadFromSaveGame: восстанавливает состояние и здоровье астероида. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	virtual void	ReadFromSaveGame( idFile *savefile,  idGameSSDWindow* _game  );

	/* [EN] Init: configures an asteroid slot with game pointer, start position, size, speed, rotation and health. [RU] Init: настраивает слот астероида: окно игры, стартовая позиция, размер, скорость, вращение и здоровье. @param _game [EN] Owning SSD window / [RU] Окно @param startPosition [EN] Start position / [RU] Старт @param _size [EN] Size / [RU] Размер @param _speed [EN] Speed / [RU] Скорость @param rotate [EN] Rotation / [RU] Вращение @param _health [EN] Hit points / [RU] Здоровье */
	void				Init(idGameSSDWindow* _game, const idVec3& startPosition, const idVec2& _size, float _speed, float rotate, int _health);

	// [EN] EntityUpdate: moves/spins the asteroid, removes it when it leaves the playfield and triggers player damage if it reaches the player. / [RU] EntityUpdate: двигает/вращает астероид, удаляет за пределами поля и наносит урон игроку при достижении.
	virtual void		EntityUpdate();
	/* [EN] GetNewAsteroid: finds the first free slot in asteroidPool, initializes it, marks inUse and assigns its pool id; returns NULL if the pool is full. [RU] GetNewAsteroid: находит первый свободный слот asteroidPool, инициализирует, ставит inUse и id слота; NULL при заполненном пуле. @return [EN] Asteroid pointer or NULL / [RU] Указатель или NULL */
	static SSDAsteroid*	GetNewAsteroid(idGameSSDWindow* _game, const idVec3& startPosition, const idVec2& _size, float _speed, float rotate, int _health);
	/* [EN] GetSpecificAsteroid: returns the asteroid pool slot with the given id (used when loading a save); no bounds check in original code. [RU] GetSpecificAsteroid: возвращает слот пула с данным id (при загрузке сохранения); в оригинале без проверки границ. @param id [EN] Pool slot id / [RU] Id слота @return [EN] Asteroid pointer / [RU] Указатель астероида */
	static SSDAsteroid*	GetSpecificAsteroid(int id);
	/* [EN] WriteAsteroids: static save helper writing the count and fields of all inUse asteroids (id + WriteToSaveGame). [RU] WriteAsteroids: статический помощник, пишет число и поля всех занятых астероидов (id + WriteToSaveGame). @param savefile [EN] Save file / [RU] Файл сохранения */
	static void			WriteAsteroids(idFile* savefile);
	/* [EN] ReadAsteroids: static load helper reading saved asteroids and restoring them into their pool slots by id. [RU] ReadAsteroids: статический помощник, читает сохранённых астероидов и восстанавливает их в слоты по id. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	static void			ReadAsteroids(idFile* savefile, idGameSSDWindow* _game);



protected:
	// [EN] asteroidPool: fixed array of MAX_ASTEROIDS asteroid instances reused during play (avoids allocations). / [RU] asteroidPool: фиксированный массив из MAX_ASTEROIDS астероидов, переиспользуемых в игре (без аллокаций).
	static SSDAsteroid	asteroidPool[MAX_ASTEROIDS];

};

/* [EN] SSDAstronaut section: friendly astronaut drifting across the screen; the player must shoot asteroids before they hit him. If the astronaut reaches the player he is saved (points, level progress); if hit/destroyed he is lost (penalty). Uses a pool of MAX_ASTRONAUT slots. [RU] Раздел SSDAstronaut: дружественный астронавт, дрейфующий по экрану; игрок должен сбивать астероиды до столкновения. Если астронавт дошёл до игрока — спасён (очки, прогресс уровня); если сбит/уничтожен — потерян (штраф). Пул из MAX_ASTRONAUT слотов. */
/*
*****************************************************************************
* SSDAstronaut
****************************************************************************
*/
// [EN] MAX_ASTRONAUT: size of the static astronaut pool (8) limiting simultaneous astronauts. / [RU] MAX_ASTRONAUT: размер статического пула астронавтов (8), ограничивает их число одновременно.
#define MAX_ASTRONAUT 8

/*
====================
SSDAstronaut
[EN] Friendly astronaut target: flies slowly, spins, has health; hitting him
     with a shot kills/loses him (penalty), while reaching the player saves him
     (score + savedAstronauts progress). Stored in a reusable pool and saved via
     static WriteAstronauts/ReadAstronauts.
[RU] Дружественный астронавт: медленно летит, вращается, имеет здоровье; попадание
     выстрелом убивает/теряет его (штраф), а достижение игрока спасает (очки и
     прогресс savedAstronauts). Хранится в пуле и сохраняется через
     WriteAstronauts/ReadAstronauts.
====================
*/
class SSDAstronaut : public SSDMover {

public:

	// [EN] Astronaut health points; precision shots can kill him accidentally (negative score). / [RU] Здоровье астронавта; точные выстрелы могут случайно его убить (штраф).
	int					health;

public:
	// [EN] Constructor: registers the entity type and defaults before Init. / [RU] Конструктор: задаёт тип сущности и значения до Init.
							SSDAstronaut();
	// [EN] Destructor: releases astronaut instance state. / [RU] Деструктор: освобождает состояние экземпляра астронавта.
							~SSDAstronaut();

	/* [EN] WriteToSaveGame: serializes astronaut base/mover fields and health. [RU] WriteToSaveGame: сохраняет поля базы/движения и здоровье астронавта. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: restores astronaut state and health from savegame. [RU] ReadFromSaveGame: восстанавливает состояние и здоровье астронавта. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	virtual void	ReadFromSaveGame( idFile *savefile,  idGameSSDWindow* _game  );

	/* [EN] Init: configures an astronaut slot with game pointer, start position, speed, rotation and health. [RU] Init: настраивает слот астронавта: окно, стартовая позиция, скорость, вращение и здоровье. @param _game [EN] Owning SSD window / [RU] Окно @param startPosition [EN] Start position / [RU] Старт @param _speed [EN] Speed / [RU] Скорость @param rotate [EN] Rotation / [RU] Вращение @param _health [EN] Health / [RU] Здоровье */
	void					Init(idGameSSDWindow* _game, const idVec3& startPosition, float _speed, float rotate, int _health);

	/* [EN] GetNewAstronaut: finds the first free astronautPool slot, initializes it, marks inUse and stores its id; returns NULL when full. [RU] GetNewAstronaut: находит свободный слот astronautPool, инициализирует, ставит inUse и id; NULL при заполненном пуле. @return [EN] Astronaut pointer or NULL / [RU] Указатель или NULL */
	static SSDAstronaut*	GetNewAstronaut(idGameSSDWindow* _game, const idVec3& startPosition, float _speed, float rotate, int _health);
	/* [EN] GetSpecificAstronaut: returns the astronaut pool slot with the given id (for save loading); original code has no bounds check. [RU] GetSpecificAstronaut: возвращает слот пула по id (при загрузке); в оригинале без проверки границ. @param id [EN] Slot id / [RU] Id слота @return [EN] Astronaut pointer / [RU] Указатель астронавта */
	static SSDAstronaut*	GetSpecificAstronaut(int id);
	/* [EN] WriteAstronauts: static helper saving the count and data (id + fields) of all inUse astronauts. [RU] WriteAstronauts: статический помощник, сохраняет число и данные (id + поля) всех занятых астронавтов. @param savefile [EN] Save file / [RU] Файл сохранения */
	static void				WriteAstronauts(idFile* savefile);
	/* [EN] ReadAstronauts: static helper restoring saved astronauts into their pool slots by id. [RU] ReadAstronauts: статический помощник, восстанавливает астронавтов в слоты по id. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	static void				ReadAstronauts(idFile* savefile, idGameSSDWindow* _game);

protected:
	// [EN] astronautPool: fixed array of MAX_ASTRONAUT astronaut instances reused during play. / [RU] astronautPool: фиксированный массив из MAX_ASTRONAUT астронавтов, переиспользуемых в игре.
	static SSDAstronaut	astronautPool[MAX_ASTRONAUT];

};

/* [EN] SSDExplosion section: short-lived animated effect (fireball or teleport flash) that grows to finalSize, optionally tracks and kills its 'buddy' entity; pooled in MAX_EXPLOSIONS slots. [RU] Раздел SSDExplosion: короткий анимационный эффект (огненный шар или телепорт-вспышка), вырастающий до finalSize, возможно следящий за сущностью-'buddy' и убивающий её; пул из MAX_EXPLOSIONS слотов. */
/*
*****************************************************************************
* SSDExplosion
****************************************************************************
*/
// [EN] MAX_EXPLOSIONS: size of the static explosion effect pool (64). / [RU] MAX_EXPLOSIONS: размер статического пула взрывов (64).
#define MAX_EXPLOSIONS 64

/*
====================
SSDExplosion
[EN] Explosion visual effect entity: animates from initial to finalSize over
     'length' ms between beginTime/endTime, uses EXPLOSION_NORMAL or
     EXPLOSION_TELEPORT material, can be bound to a buddy entity (kill it and/or
     follow its position). Makes hits, asteroid destruction and astronaut
     teleports visually readable.
[RU] Сущность-эффект взрыва: растёт до finalSize за length мс между beginTime/endTime,
     использует материал EXPLOSION_NORMAL или EXPLOSION_TELEPORT, может быть
     привязана к buddy (убить и/или следовать за ним). Визуально показывает
     попадания, уничтожение астероидов и телепорт спасённых астронавтов.
====================
*/
class SSDExplosion : public SSDEntity {

public:
	// [EN] Final quad size (width, height) reached at the end of the explosion animation. / [RU] Конечный размер квада (ширина, высота) в конце анимации взрыва.
	idVec2	finalSize;
	// [EN] Explosion duration in milliseconds. / [RU] Длительность взрыва в миллисекундах.
	int		length;
	// [EN] Game time (ms) when the explosion started. / [RU] Игровое время (мс) начала взрыва.
	int		beginTime;
	// [EN] Game time (ms) when the explosion ends (beginTime + length). / [RU] Игровое время (мс) конца взрыва (beginTime + length).
	int		endTime;
	// [EN] Explosion visual type: EXPLOSION_NORMAL (0) or EXPLOSION_TELEPORT (1). / [RU] Визуальный тип взрыва: EXPLOSION_NORMAL (0) или EXPLOSION_TELEPORT (1).
	int		explosionType;

	// [EN] Buddy entity being exploded (original comment below: 'The entity that is exploding'); used for kill/follow behavior. / [RU] Сущность-'buddy', которая взрывается (оригинальный комментарий ниже); используется для убийства/следования.
	//The entity that is exploding
	// [EN] Pointer to the entity associated with this explosion (source of the effect); may be NULL. / [RU] Указатель на связанную сущность (источник эффекта); может быть NULL.
	SSDEntity*			buddy;
	// [EN] If true, the buddy entity is destroyed when the explosion finishes. / [RU] Если true, сущность-buddy уничтожается по окончании взрыва.
	bool				killBuddy;
	// [EN] If true, the explosion follows the buddy's current position while alive. / [RU] Если true, взрыв следует за позицией buddy, пока жив.
	bool				followBuddy;

	/* [EN] Explosion visual types: EXPLOSION_NORMAL=0 (fireball material) and EXPLOSION_TELEPORT=1 (teleport flash material used when astronauts are saved). [RU] Типы взрыва: EXPLOSION_NORMAL=0 (огненный шар) и EXPLOSION_TELEPORT=1 (вспышка телепорта при спасении астронавтов). */
	enum {
		EXPLOSION_NORMAL = 0,
		EXPLOSION_TELEPORT = 1
	};

public:
	// [EN] Constructor: registers the entity type and defaults before Init. / [RU] Конструктор: задаёт тип сущности и значения до Init.
	SSDExplosion();
	// [EN] Destructor: releases explosion instance state. / [RU] Деструктор: освобождает состояние экземпляра взрыва.
	~SSDExplosion();

	/* [EN] WriteToSaveGame: serializes explosion base fields, finalSize, timing, type and buddy flags. [RU] WriteToSaveGame: сохраняет базовые поля взрыва, finalSize, тайминг, тип и флаги buddy. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: restores explosion state from savegame. [RU] ReadFromSaveGame: восстанавливает состояние взрыва из сохранения. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	virtual void	ReadFromSaveGame( idFile *savefile,  idGameSSDWindow* _game  );

	/* [EN] Init: sets up an explosion at _position growing to _size for _length ms, with _type and an optional buddy entity plus kill/follow flags. [RU] Init: настраивает взрыв в _position, вырастающий до _size за _length мс, с типом _type и необязательным buddy с флагами kill/follow. @param _game [EN] Game / [RU] Игра @param _position [EN] Position / [RU] Позиция @param _size [EN] Final size / [RU] Конечный размер @param _length [EN] Duration ms / [RU] Длительность мс @param _type [EN] Explosion type / [RU] Тип взрыва @param _buddy [EN] Buddy entity / [RU] Сущность-buddy @param _killBuddy [EN] Kill buddy at end / [RU] Убить buddy @param _followBuddy [EN] Follow buddy / [RU] Следовать за buddy */
	void				Init(idGameSSDWindow* _game, const idVec3& _position, const idVec2& _size, int _length, int _type, SSDEntity* _buddy, bool _killBuddy = true, bool _followBuddy = true);

	// [EN] EntityUpdate: interpolates size and follows buddy, destroys/kills buddy at end, then marks explosion finished. / [RU] EntityUpdate: интерполирует размер и следует за buddy, в конце убивает buddy и помечает взрыв завершённым.
	virtual void		EntityUpdate();
	/* [EN] GetNewExplosion: allocates the first free slot from explosionPool, initializes it and marks it inUse; returns NULL if full. [RU] GetNewExplosion: берёт первый свободный слот explosionPool, инициализирует и помечает inUse; NULL при заполнении. @return [EN] Explosion pointer or NULL / [RU] Указатель или NULL */
	static SSDExplosion*	GetNewExplosion(idGameSSDWindow* _game, const idVec3& _position, const idVec2& _size, int _length, int _type, SSDEntity* _buddy, bool _killBuddy = true, bool _followBuddy = true);
	/* [EN] GetSpecificExplosion: returns explosionPool slot by id when restoring a save. [RU] GetSpecificExplosion: возвращает слот explosionPool по id при загрузке сохранения. @param id [EN] Slot id / [RU] Id слота @return [EN] Explosion pointer / [RU] Указатель взрыва */
	static SSDExplosion*	GetSpecificExplosion(int id);
	/* [EN] WriteExplosions: static save helper writing count and inUse explosions data into the savegame. [RU] WriteExplosions: статический помощник, пишет число и данные занятых взрывов в сохранение. @param savefile [EN] Save file / [RU] Файл сохранения */
	static void				WriteExplosions(idFile* savefile);
	/* [EN] ReadExplosions: static load helper reading saved explosions and restoring their pool state. [RU] ReadExplosions: статический помощник, читает сохранённые взрывы и восстанавливает их пул. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	static void				ReadExplosions(idFile* savefile, idGameSSDWindow* _game);

protected:
	// [EN] explosionPool: fixed array of MAX_EXPLOSIONS explosion instances reused during play. / [RU] explosionPool: фиксированный массив из MAX_EXPLOSIONS взрывов, переиспользуемых в игре.
	static SSDExplosion	explosionPool[MAX_EXPLOSIONS];
};

// [EN] MAX_POINTS: size of the static score-popup pool (16). / [RU] MAX_POINTS: размер статического пула всплывающих очков (16).
#define MAX_POINTS 16

/*
====================
SSDPoints
[EN] Floating score popup entity: shows a number (e.g. '+100') that rises by
     'distance' over 'length' ms while fading from beginColor to transparent
     endColor; non-targetable and harmless. Gives the player immediate visual
     feedback for points earned.
[RU] Всплывающая надпись очков: показывает число (например, '+100'), которое
     поднимается на distance за length мс и затухает от beginColor к прозрачному
     endColor; недоступна для попаданий и безвредна. Даёт игроку наглядную
     обратную связь о начисленных очках.
====================
*/
class SSDPoints : public SSDEntity {

	// [EN] Popup lifetime in milliseconds. / [RU] Время жизни надписи в миллисекундах.
	int		length;
	// [EN] Vertical rise distance (pixels/world units) during the popup lifetime. / [RU] Дистанция подъёма по вертикали за время жизни.
	int		distance;
	// [EN] Game time (ms) when the popup started. / [RU] Игровое время (мс) начала показа.
	int		beginTime;
	// [EN] Game time (ms) when the popup disappears (beginTime + length). / [RU] Игровое время (мс) исчезновения (beginTime + length).
	int		endTime;

	// [EN] Starting 3D position of the moving text. / [RU] Начальная 3D-позиция текста.
	idVec3	beginPosition;
	// [EN] Ending 3D position (beginPosition.y + distance). / [RU] Конечная 3D-позиция (beginPosition.y + distance).
	idVec3	endPosition;

	// [EN] Start RGBA color of the text (opaque). / [RU] Начальный цвет RGBA текста (непрозрачный).
	idVec4	beginColor;
	// [EN] End RGBA color of the text (alpha 0, fully faded). / [RU] Конечный цвет RGBA текста (альфа 0, полностью прозрачный).
	idVec4	endColor;


public:
	// [EN] Constructor: registers the entity type and defaults before Init. / [RU] Конструктор: задаёт тип сущности и значения до Init.
	SSDPoints();
	// [EN] Destructor: releases popup instance state. / [RU] Деструктор: освобождает состояние экземпляра надписи.
	~SSDPoints();

	/* [EN] WriteToSaveGame: serializes popup fields (lifetime, distance, timing, positions, colors). [RU] WriteToSaveGame: сохраняет поля надписи (время жизни, дистанция, тайминг, позиции, цвета). @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: restores popup fields from savegame. [RU] ReadFromSaveGame: восстанавливает поля надписи из сохранения. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	virtual void	ReadFromSaveGame( idFile *savefile,  idGameSSDWindow* _game  );

	/* [EN] Init: creates a popup showing _points above entity _ent, rising by _distance over _length ms in the given color; marked noHit/noPlayerDamage. [RU] Init: создаёт надпись с _points над сущностью _ent, поднимающуюся на _distance за _length мс заданного цвета; noHit/noPlayerDamage. @param _game [EN] Game / [RU] Игра @param _ent [EN] Source entity / [RU] Сущность-источник @param _points [EN] Points value / [RU] Значение очков @param _length [EN] Duration ms / [RU] Длительность мс @param _distance [EN] Rise distance / [RU] Подъём @param color [EN] Start color / [RU] Начальный цвет */
	void				Init(idGameSSDWindow* _game, SSDEntity* _ent, int _points, int _length, int _distance, const idVec4& color);
	// [EN] EntityUpdate: tallies elapsed time, lerps position upward and color toward transparent, marks destroyed after endTime. / [RU] EntityUpdate: считает время, двигает позицию вверх и цвет к прозрачному, после endTime помечает destroyed.
	virtual void		EntityUpdate();

	/* [EN] GetNewPoints: allocates the first free slot from pointsPool, initializes it and marks inUse; NULL if full. [RU] GetNewPoints: берёт первый свободный слот pointsPool, инициализирует и помечает inUse; NULL при заполнении. @return [EN] Points popup pointer or NULL / [RU] Указатель или NULL */
	static SSDPoints*	GetNewPoints(idGameSSDWindow* _game, SSDEntity* _ent, int _points, int _length, int _distance, const idVec4& color);
	/* [EN] GetSpecificPoints: returns pointsPool slot by id when restoring a save. [RU] GetSpecificPoints: возвращает слот pointsPool по id при загрузке сохранения. @param id [EN] Slot id / [RU] Id слота @return [EN] Popup pointer / [RU] Указатель надписи */
	static SSDPoints*	GetSpecificPoints(int id);
	/* [EN] WritePoints: static save helper writing all active score popups into the savegame. [RU] WritePoints: статический помощник, сохраняет все активные надписи очков в сохранение. @param savefile [EN] Save file / [RU] Файл сохранения */
	static void			WritePoints(idFile* savefile);
	/* [EN] ReadPoints: static load helper restoring saved score popups into the pool. [RU] ReadPoints: статический помощник, восстанавливает сохранённые надписи в пул. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	static void			ReadPoints(idFile* savefile, idGameSSDWindow* _game);

protected:
	// [EN] pointsPool: fixed array of MAX_POINTS popup instances reused during play. / [RU] pointsPool: фиксированный массив из MAX_POINTS надписей, переиспользуемых в игре.
	static SSDPoints	pointsPool[MAX_POINTS];
};

// [EN] MAX_PROJECTILES: size of the static projectile pool (64). / [RU] MAX_PROJECTILES: размер статического пула снарядов (64).
#define MAX_PROJECTILES 64

/*
====================
SSDProjectile
[EN] Blaster shot entity: non-colliding visual projectile that flies from the
     gun position toward the target's endPosition at weapon speed and destroys
     itself when it passes the target. Shows the player's shots on the PDA
     screen; actual hit detection is done separately by the game window.
[RU] Снаряд бластера: визуальная сущность без коллизий, летящая от пушки к
     endPosition цели со скоростью оружия и исчезающая за целью. Показывает
     выстрелы игрока на экране PDA; реальные попадания считает окно игры.
====================
*/
class SSDProjectile : public SSDEntity {

	// [EN] Normalized direction vector from start position toward the target endPosition. / [RU] Нормализованный вектор направления от старта к цели.
	idVec3	dir;
	// [EN] Velocity vector; original Init sets all components to the weapon speed (uses speed.z in motion). / [RU] Вектор скорости; оригинальный Init задаёт все компоненты равными скорости оружия (в движении используется speed.z).
	idVec3	speed;
	// [EN] Game time (ms) when the shot started. / [RU] Игровое время (мс) начала выстрела.
	int		beginTime;
	// [EN] Game time (ms) when the shot ends. / [RU] Игровое время (мс) конца выстрела.
	int		endTime;

	// [EN] Destination 3D position of the target; the projectile is destroyed once it passes it in depth. / [RU] Конечная 3D-позиция цели; снаряд уничтожается, когда проходит её по глубине.
	idVec3	endPosition;

public:
	// [EN] Constructor: registers the entity type and defaults before Init. / [RU] Конструктор: задаёт тип сущности и значения до Init.
	SSDProjectile();
	// [EN] Destructor: releases projectile instance state. / [RU] Деструктор: освобождает состояние экземпляра снаряда.
	~SSDProjectile();

	/* [EN] WriteToSaveGame: serializes projectile fields (dir, speed, timing, endPosition). [RU] WriteToSaveGame: сохраняет поля снаряда (dir, speed, тайминг, endPosition). @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: restores projectile fields from savegame. [RU] ReadFromSaveGame: восстанавливает поля снаряда из сохранения. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	virtual void	ReadFromSaveGame( idFile *savefile,  idGameSSDWindow* _game  );

	/* [EN] Init: sets start/end positions, computes normalized direction, speed and size; marked noHit. [RU] Init: задаёт старт/конец, вычисляет направление, скорость и размер; noHit=true. @param _game [EN] Game / [RU] Игра @param _beginPosition [EN] Start position / [RU] Старт @param _endPosition [EN] Target position / [RU] Цель @param _speed [EN] Speed / [RU] Скорость @param _size [EN] Shot size / [RU] Размер */
	void				Init(idGameSSDWindow* _game, const idVec3& _beginPosition, const idVec3& _endPosition, float _speed, float _size);
	// [EN] EntityUpdate: moves the projectile along dir by speed*elapsed and marks it destroyed after passing endPosition.z. / [RU] EntityUpdate: двигает снаряд по dir на speed*elapsed и помечает destroyed после endPosition.z.
	virtual void		EntityUpdate();

	/* [EN] GetNewProjectile: finds a free projectilePool slot, initializes it and marks inUse; returns NULL when full. [RU] GetNewProjectile: находит свободный слот projectilePool, инициализирует и помечает inUse; NULL при заполнении. @return [EN] Projectile pointer or NULL / [RU] Указатель или NULL */
	static SSDProjectile* GetNewProjectile(idGameSSDWindow* _game, const idVec3& _beginPosition, const idVec3& _endPosition, float _speed, float _size);
	/* [EN] GetSpecificProjectile: returns projectilePool slot by id when loading a save. [RU] GetSpecificProjectile: возвращает слот projectilePool по id при загрузке сохранения. @param id [EN] Slot id / [RU] Id слота @return [EN] Projectile pointer / [RU] Указатель снаряда */
	static SSDProjectile* GetSpecificProjectile(int id);
	/* [EN] WriteProjectiles: static save helper writing active projectiles into the savegame. [RU] WriteProjectiles: статический помощник, сохраняет активные снаряды в сохранение. @param savefile [EN] Save file / [RU] Файл сохранения */
	static void				WriteProjectiles(idFile* savefile);
	/* [EN] ReadProjectiles: static load helper restoring projectiles into their pool. [RU] ReadProjectiles: статический помощник, восстанавливает снаряды в пул. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	static void				ReadProjectiles(idFile* savefile, idGameSSDWindow* _game);

protected:
	// [EN] projectilePool: fixed array of MAX_PROJECTILES projectile instances reused during play. / [RU] projectilePool: фиксированный массив из MAX_PROJECTILES снарядов, переиспользуемых в игре.
	static SSDProjectile	projectilePool[MAX_PROJECTILES];
};


// [EN] MAX_POWERUPS: size of the static powerup pool (64). / [RU] MAX_POWERUPS: размер статического пула бонусов (64).
#define MAX_POWERUPS 64

/*
[EN] Original documentation of SSDPowerup mechanics (kept below): the powerup
     starts as a closed container thrown at the player; shooting it opens it;
     once opened, touching the player grants the bonus. Types: Health (restores
     health), Super Blaster (stronger blaster for a limited time), Asteroid Nuke
     (destroys all asteroids on screen), Rescue Powerup (saves all astronauts at
     once), Bonus Points (extra score). NOTE: original text numbers the open
     phase '3.)' (typo for 2), and the actual enum also contains
     POWERUP_TYPE_DAMAGE (6) which is not listed in the original comment.
[RU] Оригинальное описание механики бонусов (ниже): бонус стартует как закрытый
     контейнер, летящий к игроку; выстрел открывает его; открытый бонус при
     касании игрока выдаёт награду. Типы: Health (здоровье), Super Blaster
     (усиленный бластер на время), Asteroid Nuke (уничтожает все астероиды на
     экране), Rescue Powerup (спасает всех астронавтов сразу), Bonus Points
     (доп. очки). Примечание: в оригинальном тексте фаза открытия пронумерована
     '3.)' (опечатка вместо 2), а реальный enum также содержит POWERUP_TYPE_DAMAGE
     (6), не указанный в исходном комментарии.
*/
/**
* Powerups work in two phases:
*	1.) Closed container hurls at you
*		If you shoot the container it open
*	3.) If an opened powerup hits the player he aquires the powerup
* Powerup Types:
*	Health - Give a specific amount of health
*	Super Blaster - Increases the power of the blaster (lasts a specific amount of time)
*	Asteroid Nuke - Destroys all asteroids on screen as soon as it is aquired
*	Rescue Powerup - Rescues all astronauts as soon as it is acquited
*	Bonus Points - Gives some bonus points when acquired
*/
/*
====================
SSDPowerup
[EN] Powerup entity: moving container with two states (closed, open) and six
     effects (health, super blaster, asteroid nuke, rescue all, bonus points,
     damage). Shot while closed opens it (OnHit); touching the player while open
     activates it (OnStrikePlayer) via idGameSSDWindow callbacks. Adds arcade
     risk/reward variety to the mini-game.
[RU] Бонус: движущийся контейнер с двумя состояниями (закрыт, открыт) и шестью
     эффектами (здоровье, super blaster, ядерный удар по астероидам, спасение
     всех, бонусные очки, урон). Выстрел по закрытому открывает его (OnHit);
     касание игрока открытым активирует (OnStrikePlayer) через окно игры.
     Добавляет аркадное разнообразие и риск в мини-игру.
====================
*/
class SSDPowerup : public SSDMover {

	/* [EN] Powerup container states: POWERUP_STATE_CLOSED=0 (thrown container, needs a shot) and POWERUP_STATE_OPEN=1 (ready to be collected on contact). [RU] Состояния контейнера: POWERUP_STATE_CLOSED=0 (летит закрытым, нужен выстрел) и POWERUP_STATE_OPEN=1 (можно подобрать касанием). */
	enum {
		POWERUP_STATE_CLOSED = 0,
		POWERUP_STATE_OPEN
	};

	/* [EN] Powerup effect types: POWERUP_TYPE_HEALTH=0 (restore health), POWERUP_TYPE_SUPER_BLASTER=1 (upgraded weapon for 10 s), POWERUP_TYPE_ASTEROID_NUKE=2 (destroy all asteroids), POWERUP_TYPE_RESCUE_ALL=3 (save all astronauts), POWERUP_TYPE_BONUS_POINTS=4 (score bonus), POWERUP_TYPE_DAMAGE=5 (damage effect, not listed in the doc comment), POWERUP_TYPE_MAX=6 (count). [RU] Типы бонусов: HEALTH=0 (здоровье), SUPER_BLASTER=1 (усиленное оружие на 10 с), ASTEROID_NUKE=2 (уничтожить все астероиды), RESCUE_ALL=3 (спасти всех астронавтов), BONUS_POINTS=4 (очки), DAMAGE=5 (урон, не указан в doc-комментарии), MAX=6 (число). */
	enum {
		POWERUP_TYPE_HEALTH = 0,
		POWERUP_TYPE_SUPER_BLASTER,
		POWERUP_TYPE_ASTEROID_NUKE,
		POWERUP_TYPE_RESCUE_ALL,
		POWERUP_TYPE_BONUS_POINTS,
		POWERUP_TYPE_DAMAGE,
		POWERUP_TYPE_MAX
	};

	// [EN] Current container state (POWERUP_STATE_CLOSED or _OPEN). / [RU] Текущее состояние контейнера (POWERUP_STATE_CLOSED или _OPEN).
	int powerupState;
	// [EN] Powerup effect type from the POWERUP_TYPE_* enum. / [RU] Тип эффекта из перечисления POWERUP_TYPE_*.
	int powerupType;


public:


public:
	// [EN] Constructor: registers the entity type and defaults before Init. / [RU] Конструктор: задаёт тип сущности и значения до Init.
	SSDPowerup();
	// [EN] Virtual destructor: releases powerup instance state. / [RU] Виртуальный деструктор: освобождает состояние бонуса.
	virtual ~SSDPowerup();

	/* [EN] WriteToSaveGame: serializes mover/base state plus powerupState and powerupType. [RU] WriteToSaveGame: сохраняет состояние движения/базы, powerupState и powerupType. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: restores powerup mover/base state and state/type fields. [RU] ReadFromSaveGame: восстанавливает состояние движения/базы и поля state/type. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	virtual void	ReadFromSaveGame( idFile *savefile,  idGameSSDWindow* _game  );

	/* [EN] OnHit: shot callback; when the powerup is closed, opens it (OnOpenPowerup) so the player can collect it. [RU] OnHit: callback попадания; закрытый бонус открывается (OnOpenPowerup), чтобы игрок мог его подобрать. @param key [EN] Mouse key / [RU] Кнопка мыши */
	virtual void		OnHit(int key);
	// [EN] OnStrikePlayer: contact callback; activates the bonus if it is open (OnActivatePowerup) or destroys it if still closed. / [RU] OnStrikePlayer: callback касания; активирует открытый бонус (OnActivatePowerup) или уничтожает закрытый.
	virtual void		OnStrikePlayer();

	// [EN] OnOpenPowerup: switches a closed powerup to the open state and plays its opening/visual feedback. / [RU] OnOpenPowerup: переводит закрытый бонус в открытое состояние с визуальной/звуковой реакцией.
	void	OnOpenPowerup();
	// [EN] OnActivatePowerup: applies the bonus effect through the owning game (health, super blaster, nuke, rescue, points, damage). / [RU] OnActivatePowerup: применяет эффект бонуса через окно игры (здоровье, super blaster, ядерный удар, спасение, очки, урон).
	void	OnActivatePowerup();



	/* [EN] Init: configures a powerup slot with game pointer, drift speed, rotation and its state/type. [RU] Init: настраивает слот бонуса: окно игры, скорость, вращение и состояние/тип. @param _game [EN] Game / [RU] Игра @param _speed [EN] Speed / [RU] Скорость @param _rotation [EN] Rotation / [RU] Вращение */
	void	Init(idGameSSDWindow* _game, float _speed, float _rotation);

	/* [EN] GetNewPowerup: allocates the first free powerupPool slot, initializes it and marks inUse; NULL if full. Original code does not assign slot id explicitly (quirk kept as-is). [RU] GetNewPowerup: берёт первый свободный слот powerupPool, инициализирует и помечает inUse; NULL при заполнении. В оригинале id слота явно не присваивается (особенность сохранена). @return [EN] Powerup pointer or NULL / [RU] Указатель или NULL */
	static SSDPowerup* GetNewPowerup(idGameSSDWindow* _game, float _speed, float _rotation);
	/* [EN] GetSpecificPowerup: returns powerupPool slot by id when loading a save. [RU] GetSpecificPowerup: возвращает слот powerupPool по id при загрузке сохранения. @param id [EN] Slot id / [RU] Id слота @return [EN] Powerup pointer / [RU] Указатель бонуса */
	static SSDPowerup* GetSpecificPowerup(int id);
	/* [EN] WritePowerups: static save helper writing active powerups (id + fields) into the savegame. [RU] WritePowerups: статический помощник, сохраняет активные бонусы (id + поля) в сохранение. @param savefile [EN] Save file / [RU] Файл сохранения */
	static void			WritePowerups(idFile* savefile);
	/* [EN] ReadPowerups: static load helper restoring saved powerups into their pool slots. [RU] ReadPowerups: статический помощник, восстанавливает сохранённые бонусы в слоты пула. @param savefile [EN] Save file / [RU] Файл сохранения @param _game [EN] Owning SSD window / [RU] Окно-владелец */
	static void			ReadPowerups(idFile* savefile, idGameSSDWindow* _game);

protected:
	// [EN] powerupPool: fixed array of MAX_POWERUPS powerup instances reused during play. / [RU] powerupPool: фиксированный массив из MAX_POWERUPS бонусов, переиспользуемых в игре.
	static SSDPowerup	powerupPool[MAX_POWERUPS];

};


// [EN] SSDLevelData_t: per-level rules — spawnBuffer (extra spawn margin outside the screen, multiplied by 2) and needToWin (number of saved astronauts/objects required to finish the level). / [RU] SSDLevelData_t: правила уровня — spawnBuffer (запас спавна за экраном, умножается на 2) и needToWin (сколько астронавтов/объектов нужно спасти для завершения уровня).
typedef struct {
	// [EN] Extra spawn border around the screen (world units) so entities appear off-screen. / [RU] Дополнительный запас спавна вокруг экрана, чтобы сущности появлялись за кадром.
	float	spawnBuffer;
	// [EN] Target progress needed to complete the level (saved astronauts; check is in the level logic). / [RU] Целевой прогресс для прохождения уровня (спасённые астронавты; проверка в логике уровня).
	int		needToWin;
} SSDLevelData_t;

// [EN] SSDAsteroidData_t: per-level asteroid spawn parameters — speed/size/rotation ranges, spawn interval range, health, score for destruction and damage to the player. / [RU] SSDAsteroidData_t: параметры спавна астероидов на уровне — диапазоны скорости/размера/вращения, интервал спавна, здоровье, очки за уничтожение и урон игроку.
typedef struct {
	// [EN] Minimum and maximum asteroid speed. / [RU] Минимальная и максимальная скорость астероида.
	float	speedMin, speedMax;
	// [EN] Minimum and maximum asteroid visual size. / [RU] Минимальный и максимальный размер астероида.
	float	sizeMin, sizeMax;
	// [EN] Minimum and maximum rotation speed (rotations per second). / [RU] Минимальная и максимальная скорость вращения (обороты в секунду).
	float	rotateMin, rotateMax;
	// [EN] Minimum and maximum interval (ms) between asteroid spawns. / [RU] Минимальный и максимальный интервал (мс) между спавнами астероидов.
	int		spawnMin, spawnMax;
	// [EN] Asteroid hit points (from asteroidData; used when spawning). / [RU] Здоровье астероида (из asteroidData; используется при спавне).
	int		asteroidHealth;
	// [EN] Score awarded for destroying an asteroid. / [RU] Очки за уничтожение астероида.
	int		asteroidPoints;
	// [EN] Damage dealt to the player when an asteroid strikes him. / [RU] Урон игроку при столкновении с астероидом.
	int		asteroidDamage;
} SSDAsteroidData_t;

// [EN] SSDAstronautData_t: per-level astronaut spawn parameters — speed/rotation ranges, spawn interval range, health, rescue points and penalty. Note: original ParseAstronautData comments on health/points/penalty are mislabeled (copied from asteroid code); fields are used as health, score for saving, penalty otherwise. / [RU] SSDAstronautData_t: параметры спавна астронавтов — диапазоны скорости/вращения, интервал спавна, здоровье, очки за спасение и штраф. Примечание: оригинальные комментарии в ParseAstronautData к health/points/penalty скопированы от астероидов; поля используются как здоровье, очки за спасение и штраф.
typedef struct {
	// [EN] Minimum and maximum astronaut speed. / [RU] Минимальная и максимальная скорость астронавта.
	float	speedMin, speedMax;
	// [EN] Minimum and maximum rotation speed (rotations per second). / [RU] Минимальная и максимальная скорость вращения (обороты в секунду).
	float	rotateMin, rotateMax;
	// [EN] Minimum and maximum interval (ms) between astronaut spawns. / [RU] Минимальный и максимальный интервал (мс) между спавнами астронавтов.
	int		spawnMin, spawnMax;
	// [EN] Astronaut hit points. / [RU] Здоровье астронавта.
	int		health;
	// [EN] Score awarded when the astronaut is saved (reaches the player). / [RU] Очки при спасении астронавта (дошёл до игрока).
	int		points;
	// [EN] Score penalty applied when the astronaut is lost/killed. / [RU] Штраф к очкам при потере/убийстве астронавта.
	int		penalty;
} SSDAstronautData_t;

// [EN] SSDPowerupData_t: per-level powerup spawn parameters — speed/rotation ranges and spawn interval range. / [RU] SSDPowerupData_t: параметры спавна бонусов на уровне — диапазоны скорости/вращения и интервал спавна.
typedef struct {
	// [EN] Minimum and maximum powerup speed. / [RU] Минимальная и максимальная скорость бонуса.
	float	speedMin, speedMax;
	// [EN] Minimum and maximum rotation speed (rotations per second). / [RU] Минимальная и максимальная скорость вращения (обороты в секунду).
	float	rotateMin, rotateMax;
	// [EN] Minimum and maximum interval (ms) between powerup spawns. / [RU] Минимальный и максимальный интервал (мс) между спавнами бонусов.
	int		spawnMin, spawnMax;
} SSDPowerupData_t;

// [EN] SSDWeaponData_t: per-weapon settings parsed from GUI — projectile speed, damage and projectile size. / [RU] SSDWeaponData_t: настройки оружия из GUI — скорость снаряда, урон и размер снаряда.
typedef struct {
	// [EN] Projectile travel speed in world units per second. / [RU] Скорость снаряда в мировых единицах в секунду.
	float	speed;
	// [EN] Damage dealt by a hit with this weapon. / [RU] Урон попадания этим оружием.
	int		damage;
	// [EN] Visual size of the fired projectile. / [RU] Визуальный размер снаряда.
	int		size;
} SSDWeaponData_t;

/*
[EN] Original doc comment below: SSDLevelStats_t holds data used for each level
     and is reset on every new level. It tracks shots/hits, destroyed asteroids,
     killed/saved astronauts, next spawn times for asteroids/astronauts/powerups
     and the currently targeted entity (for HUD target info).
[RU] Оригинальный doc-комментарий ниже: SSDLevelStats_t хранит данные текущего
     уровня и сбрасывается на каждом новом уровне. Считает выстрелы/попадания,
     уничтоженные астероиды, убитых/спасённых астронавтов, время следующего
     спавна астероидов/астронавтов/бонусов и текущую цель под курсором.
*/
/**
* SSDLevelStats_t
*	Data that is used for each level. This data is reset
*	each new level.
*/
/*
====================
SSDLevelStats_t
[EN] Per-level statistics and spawn timers: shotCount/hitCount for accuracy
     bonus, destroyedAsteroids, next spawn times, killed/saved astronauts and
     targetEnt under the cursor. Reset by ResetLevelStats on each level start.
[RU] Статистика и таймеры спавна уровня: shotCount/hitCount для бонуса точности,
     destroyedAsteroids, времена следующего спавна, убитые/спасённые астронавты
     и targetEnt под курсором. Сбрасывается ResetLevelStats при старте уровня.
====================
*/
typedef struct {
	// [EN] Number of shots fired this level (accuracy denominator). / [RU] Число выстрелов за уровень (знаменатель точности).
	int					shotCount;
	// [EN] Number of shots that hit a target (accuracy numerator). / [RU] Число попаданий (числитель точности).
	int					hitCount;
	// [EN] Number of asteroids destroyed this level (used by level progress logic). / [RU] Число уничтоженных астероидов за уровень.
	int					destroyedAsteroids;
	// [EN] Game time (ms) when the next asteroid may spawn. / [RU] Игровое время (мс) следующего спавна астероида.
	int					nextAsteroidSpawnTime;

	// [EN] Number of astronauts lost/killed this level (penalty/accuracy). / [RU] Число потерянных/убитых астронавтов за уровень.
	int					killedAstronauts;
	// [EN] Number of astronauts saved this level (progress toward needToWin). / [RU] Число спасённых астронавтов за уровень (прогресс к needToWin).
	int					savedAstronauts;

	//Astronaut Level Data
	// [EN] Game time (ms) when the next astronaut may spawn. / [RU] Игровое время (мс) следующего спавна астронавта.
	int					nextAstronautSpawnTime;

	//Powerup Level Data
	// [EN] Game time (ms) when the next powerup may spawn. / [RU] Игровое время (мс) следующего спавна бонуса.
	int					nextPowerupSpawnTime;

	// [EN] Entity currently under the cursor/targeted (for target distance HUD); reset to NULL when loading a save. / [RU] Сущность под курсором/цель (для дистанции в HUD); сбрасывается в NULL при загрузке.
	SSDEntity*			targetEnt;
} SSDLevelStats_t;

/*
[EN] Original doc comment below: SSDGameStats_t stores data of the currently
     running game; memset it to fully reset the game. Holds whether the game is
     running, score/bonus score base, health, current/next weapon and level, and
     per-level statistics (levelStats).
[RU] Оригинальный doc-комментарий ниже: SSDGameStats_t хранит данные текущей игры;
     обнуление структуры полностью сбрасывает игру. Хранит флаг запущенной игры,
     счёт и базовый счёт до бонусов, здоровье, текущее/следующее оружие и уровень,
     а также статистику уровня (levelStats).
*/
/**
* SSDGameStats_t
*	Data that is used for the game that is currently running. Memset this
*	to completely reset the game
*/
/*
====================
SSDGameStats_t
[EN] Whole mini-game session state saved in savegames: running flag, score and
     pre-bonus score, player health, selected weapon, current/next level and
     SSDLevelStats_t. Reset by ResetGameStats when starting a new game.
[RU] Состояние всей игровой сессии SSD, сохраняемое в сейвах: флаг игры, счёт и
     счёт до бонусов, здоровье игрока, оружие, текущий/следующий уровень и
     SSDLevelStats_t. Сбрасывается ResetGameStats при новой игре.
====================
*/
typedef struct {
	// [EN] True while the mini-game loop is actively running (playfield updates/draws). / [RU] true, пока игровой цикл мини-игры активен.
	bool				gameRunning;

	// [EN] Current player score. / [RU] Текущий счёт игрока.
	int					score;
	// [EN] Score before end-of-level accuracy bonuses (shown in GUI). / [RU] Счёт до бонусов за точность в конце уровня (показывается в GUI).
	int					prebonusscore;

	// [EN] Player health in the mini-game; 0 triggers game over; restored to 100 on continue. / [RU] Здоровье игрока в мини-игре; 0 — game over; при продолжении становится 100.
	int					health;

	// [EN] Index of the currently selected weapon (0 = normal blaster, 1 = super blaster). / [RU] Индекс текущего оружия (0 — обычный бластер, 1 — super blaster).
	int					currentWeapon;
	// [EN] Index of the level currently being played. / [RU] Индекс текущего уровня.
	int					currentLevel;
	// [EN] Index of the next level to start/advance to. / [RU] Индекс следующего уровня для старта/перехода.
	int					nextLevel;

	// [EN] Per-level statistics and spawn timers (reset each level). / [RU] Статистика и таймеры уровня (сбрасываются каждый уровень).
	SSDLevelStats_t		levelStats;
} SSDGameStats_t;


/*
====================
idGameSSDWindow
[EN] GUI widget that runs the whole SSD mini-game inside a PDA/menu screen.
     Exposes reaction WinVars (beginLevel/resetGame/continueGame/refreshGuiData),
     parses level/asteroid/astronaut/powerup/weapon data from GUI properties,
     handles mouse clicks to fire, updates the game every Draw call (fixed 16 ms
     ticks), spawns/handles pooled entities, tracks score/health/level progress,
     pushes state strings to the GUI, plays arcade sounds and saves/loads all
     game state. Affects the player's PDA entertainment/score, not the main FPS
     world.
[RU] Виджет GUI, запускающий всю мини-игру SSD внутри экрана PDA/меню. Имеет
     WinVars-триггеры (beginLevel/resetGame/continueGame/refreshGuiData), разбирает
     данные уровней/астероидов/астронавтов/бонусов/оружия из свойств GUI, ловит
     клики мыши для стрельбы, обновляет игру в Draw (фиксированные тики 16 мс),
     спавнит/обрабатывает сущности из пулов, ведёт счёт/здоровье/прогресс,
     выводит строки состояния в GUI, проигрывает аркадные звуки и сохраняет/
     загружает всё состояние. Влияет на развлечение/счёт на PDA, а не на основной мир.
====================
*/
class idGameSSDWindow : public idWindow {
public:
	/* [EN] Constructor with only GUI pointer: stores the local UI and calls CommonInit. [RU] Конструктор только с GUI: сохраняет интерфейс и вызывает CommonInit. @param gui [EN] Owning local UI / [RU] Локальный интерфейс-владелец */
	idGameSSDWindow(idUserInterfaceLocal *gui);
	/* [EN] Constructor with device context and GUI: stores both and calls CommonInit. [RU] Конструктор с контекстом устройства и GUI: сохраняет оба и вызывает CommonInit. @param d [EN] Device context / [RU] Контекст устройства @param gui [EN] Owning local UI / [RU] Локальный интерфейс */
	idGameSSDWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
	// [EN] Destructor: resets game statistics/cleans mini-game state. / [RU] Деструктор: сбрасывает статистику и очищает состояние мини-игры.
	~idGameSSDWindow();

	/* [EN] WriteToSaveGame: serializes base window state, timers, WinVars, crosshair, screen bounds, level/weapon tables, gameStats, all entity pools and the active entity draw list. [RU] WriteToSaveGame: сохраняет базовое окно, таймеры, WinVars, прицел, границы экрана, таблицы уровней/оружия, gameStats, все пулы сущностей и список активных сущностей. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadFromSaveGame: restores base window and full mini-game state; re-links targetEnt=NULL and rebuilds entities in draw order from saved type/id pairs. [RU] ReadFromSaveGame: восстанавливает окно и всё состояние мини-игры; сбрасывает targetEnt в NULL и пересобирает список сущностей по сохранённым парам type/id. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	ReadFromSaveGame( idFile *savefile );

	/* [EN] HandleEvent: forwards input to idWindow first; when the game is running, a pressed left/right mouse button calls FireWeapon(key) to shoot at the cursor. [RU] HandleEvent: сначала передаёт ввод в idWindow; если игра идёт, нажатие ЛКМ/ПКМ вызывает FireWeapon(key) для выстрела по курсору. @param event [EN] Input event / [RU] Событие ввода @param updateVisuals [EN] Redraw flag / [RU] Флаг перерисовки @return [EN] Command string or NULL / [RU] Строка команды или NULL */
	virtual const char*	HandleEvent(const sysEvent_t *event, bool *updateVisuals);
	/* [EN] GetWinVarByName: exposes beginLevel/resetGame/continueGame/refreshGuiData to GUI scripts; other names fall back to idWindow. [RU] GetWinVarByName: отдаёт GUI-скриптам beginLevel/resetGame/continueGame/refreshGuiData; остальные имена — в idWindow. @param _name [EN] Variable name / [RU] Имя переменной @param winLookup [EN] Lookup mode / [RU] Режим поиска @param owner [EN] Optional owner / [RU] Владелец @return [EN] idWinVar pointer or NULL / [RU] Указатель или NULL */
	virtual idWinVar*	GetWinVarByName	(const char *_name, bool winLookup = false, drawWin_t** owner = NULL);


	/* [EN] Draw: runs UpdateGame and RefreshGuiData, then if running sorts entities by depth, draws them back-to-front and renders the crosshair at the GUI cursor. [RU] Draw: вызывает UpdateGame и RefreshGuiData, затем при игре сортирует сущности по глубине, рисует их сзади вперёд и прицел у курсора. @param time [EN] GUI time / [RU] Время GUI @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y */
	virtual void		Draw(int time, float x, float y);

	/* [EN] AddHealth: changes the mini-game player's health by delta (clamped/checked by caller); affects survival. [RU] AddHealth: меняет здоровье игрока мини-игры на delta; влияет на выживание. @param health [EN] Health delta / [RU] Изменение здоровья */
	void				AddHealth(int health);
	/* [EN] AddScore: adds points for an entity to the score and spawns a floating score popup (SSDPoints) over it. [RU] AddScore: добавляет очки за сущность к счёту и создаёт всплывающую надпись (SSDPoints) над ней. @param ent [EN] Source entity / [RU] Сущность @param points [EN] Points to add / [RU] Очки */
	void				AddScore(SSDEntity* ent, int points);
	/* [EN] AddDamage: subtracts damage from player health; when health drops to zero triggers GameOver. [RU] AddDamage: вычитает урон из здоровья; при нуле запускает GameOver. @param damage [EN] Damage amount / [RU] Урон */
	void				AddDamage(int damage);

	// [EN] OnNuke: asteroid-nuke powerup effect — destroys all asteroids on screen (spawning explosions and awarding points). / [RU] OnNuke: эффект ядерного бонуса — уничтожает все астероиды на экране (взрывы и очки).
	void				OnNuke();
	// [EN] OnRescueAll: rescue powerup effect — saves all astronauts currently on screen. / [RU] OnRescueAll: эффект спасения — спасает всех астронавтов на экране.
	void				OnRescueAll();
	// [EN] OnSuperBlaster: powerup effect — starts the super blaster (switches weapon, plays event/sound, sets 10 s timeout). / [RU] OnSuperBlaster: эффект бонуса — включает super blaster (смена оружия, событие/звук, таймаут 10 с).
	void				OnSuperBlaster();

	/* [EN] GetSpecificEntity: maps an SSD_ENTITY_* type and pool id to the matching static pool slot (used when loading saves); NULL for base/unknown. [RU] GetSpecificEntity: по типу SSD_ENTITY_* и id возвращает слот нужного пула (при загрузке сохранений); NULL для базы/неизвестных. @param type [EN] Entity type / [RU] Тип @param id [EN] Slot id / [RU] Id слота @return [EN] Entity pointer or NULL / [RU] Указатель или NULL */
	SSDEntity*			GetSpecificEntity(int type, int id);

	/* [EN] PlaySound: plays an arcade sound shader directly on the next round-robin sound channel (currentSound 0..7), avoiding overlap cut-offs. [RU] PlaySound: проигрывает аркадный звук напрямую в следующий канал по кругу (currentSound 0..7), чтобы звуки не обрезали друг друга. @param sound [EN] Sound shader name / [RU] Имя звукового шейдера */
	void				PlaySound(const char* sound);




	// [EN] Static shared random generator used for spawn positions, speeds, sizes, rotations and intervals. / [RU] Статический общий генератор случайных чисел для позиций, скоростей, размеров, поворотов и интервалов.
	static idRandom		random;
	// [EN] Mini-game clock in milliseconds; incremented by 16 ms per running frame tick, used by all entity timings. / [RU] Игровые часы мини-игры в миллисекундах; +16 мс за тик, используются всеми таймингами сущностей.
	int					ssdTime;

private:

	//Initialization
	/* [EN] ParseInternalVar: parses SSD-specific GUI properties (beginLevel/resetGame/continueGame/refreshGuiData booleans, levelcount, weaponCount, leveldata/asteroiddata/astronautdata/powerupdata/weapondata strings) and allocates data tables. [RU] ParseInternalVar: разбирает свойства GUI SSD (флаги beginLevel/resetGame/continueGame/refreshGuiData, levelcount, weaponCount, строки leveldata/asteroiddata/astronautdata/powerupdata/weapondata) и выделяет таблицы. @param name [EN] Property name / [RU] Имя свойства @param src [EN] Parser / [RU] Парсер @return [EN] True if handled / [RU] true если обработано */
	virtual bool		ParseInternalVar(const char *name, idParser *src);
	/* [EN] ParseLevelData: parses one level string into spawnBuffer (float) and needToWin (int). [RU] ParseLevelData: разбирает строку уровня в spawnBuffer (float) и needToWin (int). @param level [EN] Level index / [RU] Индекс уровня @param levelDataString [EN] Data string / [RU] Строка данных */
	void				ParseLevelData(int level, const idStr& levelDataString);
	/* [EN] ParseAsteroidData: parses asteroid spawn config string (speed/size/rotation/spawn ranges, health, damage, points) for a level. [RU] ParseAsteroidData: разбирает строку параметров астероидов (диапазоны скорости/размера/вращения/спавна, здоровье, урон, очки) для уровня. @param level [EN] Level index / [RU] Индекс уровня @param asteroidDataString [EN] Data string / [RU] Строка данных */
	void				ParseAsteroidData(int level, const idStr& asteroidDataString);
	/* [EN] ParseWeaponData: parses one weapon string into speed, damage and size. [RU] ParseWeaponData: разбирает строку оружия в speed, damage и size. @param weapon [EN] Weapon index / [RU] Индекс оружия @param weaponDataString [EN] Data string / [RU] Строка данных */
	void				ParseWeaponData(int weapon, const idStr& weaponDataString);
	/* [EN] ParseAstronautData: parses astronaut spawn config string (speed/rotation/spawn ranges, health, points, penalty) for a level. [RU] ParseAstronautData: разбирает строку параметров астронавтов (диапазоны скорости/вращения/спавна, здоровье, очки, штраф) для уровня. @param level [EN] Level index / [RU] Индекс уровня @param astronautDataString [EN] Data string / [RU] Строка данных */
	void				ParseAstronautData(int level, const idStr& astronautDataString);
	/* [EN] ParsePowerupData: parses powerup spawn config string (speed/rotation/spawn ranges) for a level. [RU] ParsePowerupData: разбирает строку параметров бонусов (диапазоны скорости/вращения/спавна) для уровня. @param level [EN] Level index / [RU] Индекс уровня @param powerupDataString [EN] Data string / [RU] Строка данных */
	void				ParsePowerupData(int level, const idStr& powerupDataString);

	// [EN] CommonInit: initializes mini-game defaults (ssdTime=0, superBlasterTimeout=0, currentSound=0, stats reset) for both constructors. / [RU] CommonInit: задаёт начальные значения мини-игры (ssdTime=0, superBlasterTimeout=0, currentSound=0, сброс статистики) для обоих конструкторов.
	void				CommonInit();
	// [EN] ResetGameStats: zeroes SSDGameStats_t and per-level stats for a fresh new game. / [RU] ResetGameStats: обнуляет SSDGameStats_t и статистику уровня для новой игры.
	void				ResetGameStats();
	// [EN] ResetLevelStats: clears per-level statistics/timers (shots, hits, killed/saved astronauts, spawn times, target). / [RU] ResetLevelStats: очищает статистику/таймеры уровня (выстрелы, попадания, астронавты, времена спавна, цель).
	void				ResetLevelStats();
	// [EN] ResetEntities: calls DestroyEntity for every active entity and clears the draw list, returning all pool slots to the free state. / [RU] ResetEntities: вызывает DestroyEntity для всех активных сущностей и очищает список отрисовки, освобождая слоты пулов.
	void				ResetEntities();

	//Game Running Methods
	// [EN] StartGame: sets gameRunning=true so updates/drawing/shooting become active. / [RU] StartGame: ставит gameRunning=true — обновления, отрисовка и стрельба активны.
	void				StartGame();
	// [EN] StopGame: sets gameRunning=false, freezing the mini-game loop. / [RU] StopGame: ставит gameRunning=false, замораживая игровой цикл.
	void				StopGame();
	// [EN] GameOver: stops the game and fires the GUI named event 'gameOver' (shows game-over screen). / [RU] GameOver: останавливает игру и шлёт именованное событие GUI 'gameOver' (экран поражения).
	void				GameOver();

	//Starting the Game
	/* [EN] BeginLevel: resets level stats, sets currentLevel and starts the game loop. [RU] BeginLevel: сбрасывает статистику уровня, задаёт currentLevel и запускает игру. @param level [EN] Level index / [RU] Индекс уровня */
	void				BeginLevel(int level);
	// [EN] ContinueGame: restores player health to 100 and resumes the game (continue after level/game over). / [RU] ContinueGame: восстанавливает здоровье до 100 и возобновляет игру.
	void				ContinueGame();

	//Stopping the Game
	// [EN] LevelComplete: computes accuracy/save-accuracy bonuses, updates score and GUI bonus strings, stops super blaster, advances nextLevel; fires 'levelComplete' or finishes the game. / [RU] LevelComplete: считает бонусы точности/спасения, обновляет счёт и строки GUI, выключает super blaster, двигает nextLevel; шлёт 'levelComplete' или завершает игру.
	void				LevelComplete();
	// [EN] GameComplete: stops the game and fires the 'gameComplete' named GUI event (victory screen). / [RU] GameComplete: останавливает игру и шлёт именованное событие 'gameComplete' (экран победы).
	void				GameComplete();



	// [EN] UpdateGame: handles GUI trigger WinVars, advances ssdTime by 16 ms while running, expires super blaster, updates target under cursor, updates all entities, checks hits and refreshes GUI data. / [RU] UpdateGame: обрабатывает GUI-триггеры, двигает ssdTime на 16 мс, снимает истёкший super blaster, ищет цель под курсором, обновляет сущностей, проверяет попадания и обновляет GUI.
	void				UpdateGame();
	// [EN] CheckForHits: checks entity collisions/interactions (asteroids hitting player, astronauts reaching player, projectiles hitting targets) and applies consequences. / [RU] CheckForHits: проверяет столкновения (астероид-игрок, астронавт-игрок, попадания снарядов) и применяет последствия.
	void				CheckForHits();
	// [EN] ZOrderEntities: sorts the active entities list by z depth so drawing goes back-to-front (depth illusion). / [RU] ZOrderEntities: сортирует активные сущности по глубине z для отрисовки сзади вперёд.
	void				ZOrderEntities();

	// [EN] SpawnAsteroid: if the spawn timer elapsed, spawns a random asteroid from level asteroidData (speed, size, rotation, health) and schedules the next spawn. / [RU] SpawnAsteroid: по таймеру спавнит случайный астероид из asteroidData уровня (скорость, размер, вращение, здоровье) и планирует следующий спавн.
	void				SpawnAsteroid();

	/* [EN] FireWeapon: fires the current weapon at the cursor-target entity: counts shot, spawns a projectile (if target) and schedules hit handling; affects shooting/damage/ammo-less arcade play. [RU] FireWeapon: стреляет текущим оружием по цели под курсором: считает выстрел, создаёт снаряд (если есть цель) и запускает обработку попадания. @param key [EN] Mouse key pressed / [RU] Нажатая кнопка мыши */
	void				FireWeapon(int key);
	/* [EN] EntityHitTest: finds the topmost (closest/highest z-order) entity under screen point pt; NULL if none. [RU] EntityHitTest: находит верхнюю сущность под экранной точкой pt; NULL если нет. @param pt [EN] Screen point / [RU] Экранная точка @return [EN] Entity or NULL / [RU] Сущность или NULL */
	SSDEntity*			EntityHitTest(const idVec2& pt);

	/* [EN] HitAsteroid: applies shot damage to an asteroid; on destruction adds score/points popup, spawns explosion and removes the asteroid; on hit-only spawns small explosion. [RU] HitAsteroid: наносит урон астероиду; при уничтожении добавляет очки/надпись, создаёт взрыв и убирает астероид; при простом попадании — малый взрыв. @param asteroid [EN] Target asteroid / [RU] Астероид @param key [EN] Mouse key / [RU] Кнопка мыши */
	void				HitAsteroid(SSDAsteroid* asteroid, int key);
	/* [EN] AsteroidStruckPlayer: handles an asteroid reaching the player: damages player health, spawns explosion/effect and removes the asteroid. [RU] AsteroidStruckPlayer: обработка достижения астероидом игрока: урон здоровью, взрыв/эффект и удаление астероида. @param asteroid [EN] Asteroid / [RU] Астероид */
	void				AsteroidStruckPlayer(SSDAsteroid* asteroid);





	// [EN] RefreshGuiData: pushes game values (level, score, health, accuracy, save accuracy, target info, super blaster time, etc.) into GUI state strings for the PDA HUD. / [RU] RefreshGuiData: передаёт значения (уровень, счёт, здоровье, точность, спасение, цель, время super blaster и т.д.) в строки состояния GUI для HUD PDA.
	void				RefreshGuiData();

	// [EN] GetCursorWorld: converts the current GUI cursor position into flat world coordinates for aiming/spawning. / [RU] GetCursorWorld: переводит текущую позицию курсора GUI в плоские мировые координаты для прицеливания/спавна.
	idVec2				GetCursorWorld();

	//Astronaut Methods
	// [EN] SpawnAstronaut: spawns a friendly astronaut by the level astronautData timer/parameters and schedules the next one. / [RU] SpawnAstronaut: спавнит дружественного астронавта по таймеру/параметрам astronautData и планирует следующего.
	void				SpawnAstronaut();
	/* [EN] HitAstronaut: handles a shot hitting an astronaut: either makes him non-targetable (after losing health) or destroys him with a penalty and explosion. [RU] HitAstronaut: обработка выстрела по астронавту: либо делает его нецелью (после потери здоровья), либо уничтожает со штрафом и взрывом. @param astronaut [EN] Hit astronaut / [RU] Астронавт @param key [EN] Mouse key / [RU] Кнопка мыши */
	void				HitAstronaut(SSDAstronaut* astronaut, int key);
	/* [EN] AstronautStruckPlayer: the astronaut reached the player — increments savedAstronauts, gives points, plays capture sound, spawns teleport explosion and completes level when needToWin reached. [RU] AstronautStruckPlayer: астронавт дошёл до игрока — savedAstronauts++, очки, звук захвата, телепорт-взрыв и завершение уровня при needToWin. @param astronaut [EN] Saved astronaut / [RU] Спасённый астронавт */
	void				AstronautStruckPlayer(SSDAstronaut* astronaut);

	//Powerup Methods
	// [EN] SpawnPowerup: spawns a powerup when the level powerup timer elapses and schedules the next one. / [RU] SpawnPowerup: спавнит бонус по таймеру level powerupData и планирует следующий.
	void				SpawnPowerup();


	// [EN] StartSuperBlaster: fires 'startSuperBlaster' GUI event, switches currentWeapon to 1 and sets expiry ssdTime+10000 ms. / [RU] StartSuperBlaster: шлёт GUI-событие 'startSuperBlaster', ставит currentWeapon=1 и срок ssdTime+10000 мс.
	void				StartSuperBlaster();
	// [EN] StopSuperBlaster: fires 'stopSuperBlaster' GUI event, switches currentWeapon back to 0 and clears the timeout. / [RU] StopSuperBlaster: шлёт 'stopSuperBlaster', возвращает currentWeapon=0 и сбрасывает таймаут.
	void				StopSuperBlaster();

	// [EN] Commented-out legacy declaration (not compiled): formerly a FreeSoundEmitter helper for the mini-game. / [RU] Закомментированное устаревшее объявление (не компилируется): бывший помощник FreeSoundEmitter для мини-игры.
	//void				FreeSoundEmitter( bool immediate );




public:

	//WinVars used to call functions from the guis
	// [EN] GUI WinVar trigger beginLevel: set by .gui to request starting a level on the next update tick. / [RU] GUI-триггер beginLevel: выставляется .gui для старта уровня на следующем тике.
	idWinBool					beginLevel;
	// [EN] GUI WinVar trigger resetGame: requests full reset of mini-game stats/entities. / [RU] Триггер resetGame: запрос полного сброса статистики/сущностей.
	idWinBool					resetGame;
	// [EN] GUI WinVar trigger continueGame: requests restoring health/resuming the game. / [RU] Триггер continueGame: запрос восстановления здоровья/продолжения.
	idWinBool					continueGame;
	// [EN] GUI WinVar trigger refreshGuiData: requests immediate refresh of GUI state strings. / [RU] Триггер refreshGuiData: запрос немедленного обновления строк GUI.
	idWinBool					refreshGuiData;

	// [EN] Current crosshair object (materials, selected type, size) drawn over the playfield. / [RU] Объект текущего прицела (материалы, тип, размер), рисуемый поверх поля.
	SSDCrossHair				crosshair;
	// [EN] Screen-space bounds of the playfield in GUI coordinates (used for projection/spawn). / [RU] Экранные границы игрового поля в координатах GUI (проекция/спавн).
	idBounds					screenBounds;

	//Level Data
	// [EN] Number of configured levels (size of per-level data lists). / [RU] Число настроенных уровней (размер списков данных уровня).
	int							levelCount;
	// [EN] Per-level rules list (spawnBuffer, needToWin). / [RU] Список правил уровней (spawnBuffer, needToWin).
	idList<SSDLevelData_t>		levelData;
	// [EN] Per-level asteroid spawn configs. / [RU] Список параметров спавна астероидов по уровням.
	idList<SSDAsteroidData_t>	asteroidData;
	// [EN] Per-level astronaut spawn configs. / [RU] Список параметров спавна астронавтов по уровням.
	idList<SSDAstronautData_t>	astronautData;
	// [EN] Per-level powerup spawn configs. / [RU] Список параметров спавна бонусов по уровням.
	idList<SSDPowerupData_t>	powerupData;


	//Weapon Data
	// [EN] Number of configured weapons (size of weaponData). / [RU] Число настроенных оружий (размер weaponData).
	int							weaponCount;
	// [EN] Per-weapon settings list (speed, damage, projectile size). / [RU] Список настроек оружия (скорость, урон, размер снаряда).
	idList<SSDWeaponData_t>		weaponData;

	// [EN] Absolute game time (ssdTime ms) when the super blaster expires; 0 means inactive. / [RU] Абсолютное игровое время (ssdTime мс) окончания super blaster; 0 — неактивен.
	int							superBlasterTimeout;

	//All current game data is stored in this structure (except the entity list)
	// [EN] All current session data (running/score/health/weapon/level/levelStats) saved to saves. / [RU] Все данные текущей сессии (игра/счёт/здоровье/оружие/уровень/статистика) для сохранений.
	SSDGameStats_t				gameStats;
	// [EN] Ordered list of active entity pointers used for drawing, hit-testing and save ordering. / [RU] Упорядоченный список активных сущностей для отрисовки, попаданий и порядка сохранения.
	idList<SSDEntity*>			entities;

	// [EN] Next round-robin sound channel index (0..MAX_SOUND_CHANNEL-1) used by PlaySound. / [RU] Индекс следующего канала звука по кругу (0..MAX_SOUND_CHANNEL-1) для PlaySound.
	int							currentSound;

};

// [EN] End of the SSD mini-game header include guard. / [RU] Конец стража включения заголовка мини-игры SSD.
#endif //__GAME_SSD_WINDOW_H__
