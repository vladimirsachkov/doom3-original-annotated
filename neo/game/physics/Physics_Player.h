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

// [EN] Include guard: prevents this header from being included twice in one
//      translation unit; __PHYSICS_PLAYER_H__ is the guard macro name.
// [RU] Защита от повторного включения: не даёт подключить заголовок дважды в
//      одной единице компиляции; __PHYSICS_PLAYER_H__ — имя макроса-защиты.
#ifndef __PHYSICS_PLAYER_H__
#define __PHYSICS_PLAYER_H__

/*
===================================================================================

	Player physics

	Simulates the motion of a player through the environment. Input from the
	player is used to allow a certain degree of control over the motion.

===================================================================================
*/
/*
===============================================================================

	[EN] File overview: declares idPhysics_Player, the physics model that moves
	the player (and scripted actors that use player movement) through the world.
	Unlike a free rigid body, player motion is driven by "usercmd" input (the
	buttons and movement axes a client sends every frame: forwardmove/rightmove/
	upmove in the range -127..127 plus button bits), gravity, surface friction,
	water, ladders and stepping up stairs. The model is an "actor" physics
	(idPhysics_Actor): it owns one convex clip model (collision shape placed in
	the collision world), uses "traces" (shape sweeps that report the first hit:
	trace_t) and keeps a single ground-contact trace (groundTrace).

	This header only declares the class; the movement code is in
	Physics_Player.cpp. The game creates one instance inside idPlayer (or another
	entity) and calls SetPlayerInput()/Evaluate() every game frame. Modders tune
	it through cvars such as pm_walkspeed, pm_crouchspeed, pm_jumpheight, the
	pm_* height cvars and the public setters declared here. ("cvar" = console
	variable, a named setting changeable from the console or config files.)

	[RU] Обзор файла: объявляет idPhysics_Player — физическую модель, которая
	двигает игрока (и скриптовых актёров, использующих игровую физику) по миру.
	В отличие от свободного твёрдого тела, движение игрока задаётся вводом
	"usercmd" (кнопки и оси движения, которые клиент шлёт каждый кадр:
	forwardmove/rightmove/upmove в диапазоне -127..127 и биты кнопок),
	гравитацией, трением поверхностей, водой, лестницами и шагом по ступеням.
	Модель является "актёрской" физикой (idPhysics_Actor): владеет одной
	выпуклой clip model (формой столкновений в мире коллизий), использует
	"трассировки" (trace — протяжка формы, сообщающая о первом попадании:
	trace_t) и хранит одну трассировку контакта с землёй (groundTrace).

	Этот заголовок только объявляет класс; код движения — в Physics_Player.cpp.
	Игра создаёт один экземпляр внутри idPlayer (или другой сущности) и каждый
	игровой кадр вызывает SetPlayerInput()/Evaluate(). Моддеры настраивают его
	через cvar'ы вроде pm_walkspeed, pm_crouchspeed, pm_jumpheight, cvar'ы высот
	pm_* и публичные сеттеры из этого файла. ("cvar" — консольная переменная,
	именованная настройка, изменяемая из консоли или конфигов.)

===============================================================================
*/

// movementType
/*
====================
[EN] pmtype_t: high-level movement mode of a player physics object, stored in
     playerPState_t::movementType. It selects which Move* routine runs each
     frame (Walk/Air, Dead, Spectator, Noclip) or freezes the player entirely.
     Values:
     - PM_NORMAL: normal gameplay physics (walking, jumping, swimming, ladders).
     - PM_DEAD: no acceleration or turning input, the body still falls/slides.
     - PM_SPECTATOR: flying with friction and collision, no gravity.
     - PM_FREEZE: completely frozen, no movement or control.
     - PM_NOCLIP: flying without collision or gravity (debug/cheat mode).
[RU] pmtype_t: высокоуровневый режим движения физики игрока, хранится в
     playerPState_t::movementType. Выбирает, какая процедура Move* выполняется
     каждый кадр (Walk/Air, Dead, Spectator, Noclip), либо полностью замораживает
     игрока. Значения:
     - PM_NORMAL: обычная игровая физика (ходьба, прыжки, плавание, лестницы).
     - PM_DEAD: без ускорения и поворотов от ввода, тело всё ещё падает/скользит.
     - PM_SPECTATOR: полёт с трением и коллизиями, без гравитации.
     - PM_FREEZE: полная заморозка, движения и управления нет.
     - PM_NOCLIP: полёт без коллизий и гравитации (отладочный/читерский режим).
====================
*/
typedef enum {
	PM_NORMAL,				// normal physics
	PM_DEAD,				// no acceleration or turning, but free falling
	PM_SPECTATOR,			// flying without gravity but with collision detection
	PM_FREEZE,				// stuck in place without control
	PM_NOCLIP				// flying without collision detection nor gravity
} pmtype_t;

/*
====================
[EN] waterLevel_t: how deep the player is submerged, measured by SetWaterLevel()
     at three points of the clip model (feet, waist, head). Values are ordered
     by depth, so code can compare `waterLevel > WATERLEVEL_FEET` etc.
     - WATERLEVEL_NONE: not in water.
     - WATERLEVEL_FEET: only the feet/lower legs are in water.
     - WATERLEVEL_WAIST: water reaches the waist (swimming starts above FEET).
     - WATERLEVEL_HEAD: water reaches the head (fully submerged).
[RU] waterLevel_t: насколько глубоко игрок погружён в воду; определяется
     SetWaterLevel() по трём точкам clip model (ноги, пояс, голова). Значения
     упорядочены по глубине, поэтому код сравнивает `waterLevel > WATERLEVEL_FEET`.
     - WATERLEVEL_NONE: не в воде.
     - WATERLEVEL_FEET: в воде только ноги/голени.
     - WATERLEVEL_WAIST: вода до пояса (плавание начинается выше FEET).
     - WATERLEVEL_HEAD: вода до головы (полное погружение).
====================
*/
typedef enum {
	WATERLEVEL_NONE,
	WATERLEVEL_FEET,
	WATERLEVEL_WAIST,
	WATERLEVEL_HEAD
} waterLevel_t;

// [EN] MAXTOUCH: legacy Quake-era constant limiting how many entity contacts
//      are remembered (the inherited contact list is capped by it in old code).
// [RU] MAXTOUCH: старое ограничение из Quake на число запоминаемых контактов
//      с сущностями (им ограничивался унаследованный список контактов).
#define	MAXTOUCH					32

/*
====================
[EN] playerPState_t: snapshot of one player-physics state. Two copies live in
     idPhysics_Player: current (live state) and saved (state at the start of the
     physics frame, used by RestoreState() and SetPushed()).
     Fields:
     - origin: reference position in world space, world units (idVec3).
     - velocity: linear velocity in world space, world units per second.
     - localOrigin: position in the coordinate space of the master entity when
       the player is bound to a moving master (e.g. a mover); equals origin when
       not bound.
     - pushVelocity: extra velocity added by a pusher (moving platform/object
       displacing the player), world units per second.
     - stepUp: vertical displacement from stepping up (positive) or stepping
       down (negative) during the frame, world units.
     - movementType: one of pmtype_t (stored as int for scripts/savegames).
     - movementFlags: bit mask of PMF_* flags (ducked, jumped, stepped, timers).
     - movementTime: remaining time of the active timed state in milliseconds
       (landing delay, knockback, water jump); interpreted together with the
       PMF_TIME_* bits in movementFlags.
[RU] playerPState_t: снимок состояния физики игрока. В idPhysics_Player живут
     два экземпляра: current (текущее состояние) и saved (состояние на начало
     физического кадра; используется RestoreState() и SetPushed()).
     Поля:
     - origin: опорная позиция в мировом пространстве, мировые юниты (idVec3).
     - velocity: линейная скорость в мировом пространстве, юниты в секунду.
     - localOrigin: позиция в системе координат мастера, когда игрок привязан к
       движущемуся мастеру (например, к mover'у); без привязки равна origin.
     - pushVelocity: дополнительная скорость от толкающего объекта (движущейся
       платформы/объекта, сдвигающего игрока), юниты в секунду.
     - stepUp: вертикальное смещение от шага вверх (положительное) или вниз
       (отрицательное) за кадр, мировые юниты.
     - movementType: одно из значений pmtype_t (хранится как int для скриптов
       и сохранений).
     - movementFlags: битовая маска флагов PMF_* (присед, прыжок, шаг, таймеры).
     - movementTime: оставшееся время активного состояния в миллисекундах
       (задержка приземления, отбрасывание, водяной прыжок); трактуется вместе
       с битами movementFlags PMF_TIME_*.
====================
*/
typedef struct playerPState_s {
	idVec3					origin;
	idVec3					velocity;
	idVec3					localOrigin;
	idVec3					pushVelocity;
	float					stepUp;
	int						movementType;
	int						movementFlags;
	int						movementTime;
} playerPState_t;

/*
====================
[EN] idPhysics_Player: movement simulation of the player character. Created and
     owned by an entity (normally idPlayer); the entity feeds usercmd input and
     view angles each frame and then calls Evaluate(). Gravity, mass, contacts
     and clipping helpers are inherited from idPhysics_Actor. A modder changes
     movement feel with SetSpeed(), SetMaxStepHeight(), SetMaxJumpHeight(),
     SetMovementType(), pm_* cvars, or by editing the movement routines in
     Physics_Player.cpp. Registered with CLASS_PROTOTYPE so savegames and the
     script/class system know it.
[RU] idPhysics_Player: симуляция движения персонажа игрока. Создаётся и
     принадлежит сущности (обычно idPlayer); сущность каждый кадр передаёт ввод
     usercmd и углы обзора, затем вызывает Evaluate(). Гравитация, масса,
     контакты и помощники коллизий наследуются от idPhysics_Actor. Моддер
     меняет ощущение движения через SetSpeed(), SetMaxStepHeight(),
     SetMaxJumpHeight(), SetMovementType(), cvar'ы pm_* или правкой процедур
     движения в Physics_Player.cpp. Зарегистрирован через CLASS_PROTOTYPE, чтобы
     сохранения и система классов/скриптов его знали.
====================
*/
class idPhysics_Player : public idPhysics_Actor {

public:
	// [EN] Registers the class with the Doom 3 class/reflection system (macro untouched).
	// [RU] Регистрирует класс в системе классов/рефлексии Doom 3 (макрос не изменён).
	CLASS_PROTOTYPE( idPhysics_Player );

	/*
	====================
	[EN] idPhysics_Player: constructor. Zeroes all movement state, input and
	     properties; the base idPhysics_Actor constructor already creates no
	     clip model (clipModel = NULL, later set by idPlayer via SetClipModel)
	     and sets default mass/gravity/contact state.
	[RU] idPhysics_Player: конструктор. Обнуляет всё состояние движения, ввод и
	     свойства; базовый конструктор idPhysics_Actor уже не создаёт clip model
	     (clipModel = NULL, позже задаётся idPlayer через SetClipModel) и
	     устанавливает массу/гравитацию/контакты по умолчанию.
	====================
	*/
							idPhysics_Player( void );

	/*
	====================
	[EN] Save: writes the complete player-physics state (current and saved
	     pstate, tunables, input, runtime vectors, ground/ladder/water state)
	     into the savegame so a saved game restores movement exactly.
	     @param savefile [EN] Savegame writer supplied by the game. [RU] Объект записи сохранения, переданный игрой.
	[RU] Save: записывает полное состояние физики игрока (current и saved
	     pstate, настройки, ввод, рабочие векторы, состояние земли/лестницы/воды)
	     в сохранение, чтобы загрузка точно восстановила движение.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads everything written by Save() back into this object.
	     @param savefile [EN] Savegame reader supplied by the game. [RU] Объект чтения сохранения, переданный игрой.
	[RU] Restore: читает обратно всё, что записал Save().
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	// [EN] Initialisation: setters called by the owner (idPlayer / script) to configure movement.
	// [RU] Инициализация: сеттеры, вызываемые владельцем (idPlayer / скрипт) для настройки движения.
							// initialisation
	/*
	====================
	[EN] SetSpeed: sets walking and crouching speeds.
	     @param newWalkSpeed [EN] Normal walk speed, world units/sec. [RU] Обычная скорость ходьбы, юниты/с.
	     @param newCrouchSpeed [EN] Crouched walk speed, world units/sec. [RU] Скорость ходьбы в приседе, юниты/с.
	[RU] SetSpeed: задаёт скорость ходьбы и скорость в приседе.
	====================
	*/
	void					SetSpeed( const float newWalkSpeed, const float newCrouchSpeed );
	/*
	====================
	[EN] SetMaxStepHeight: maximum height of a ledge the player can step up onto.
	     @param newMaxStepHeight [EN] Step height in world units. [RU] Высота ступени в мировых юнитах.
	[RU] SetMaxStepHeight: максимальная высота уступа, на который игрок может шагнуть.
	====================
	*/
	void					SetMaxStepHeight( const float newMaxStepHeight );
	/*
	====================
	[EN] GetMaxStepHeight: returns current step-up height limit.
	     @return [EN] Step height in world units. [RU] Высота ступени в мировых юнитах.
	[RU] GetMaxStepHeight: возвращает текущий лимит высоты шага.
	====================
	*/
	float					GetMaxStepHeight( void ) const;
	/*
	====================
	[EN] SetMaxJumpHeight: sets the height the player can jump up to; CheckJump()
	     converts it into initial jump velocity.
	     @param newMaxJumpHeight [EN] Jump height in world units. [RU] Высота прыжка в мировых юнитах.
	[RU] SetMaxJumpHeight: задаёт высоту прыжка; CheckJump() переводит её в
	     начальную скорость прыжка.
	====================
	*/
	void					SetMaxJumpHeight( const float newMaxJumpHeight );
	/*
	====================
	[EN] SetMovementType: switches the movement mode (normal, dead, spectator, freeze, noclip).
	     @param type [EN] New pmtype_t mode. [RU] Новый режим pmtype_t.
	[RU] SetMovementType: переключает режим движения (обычный, мёртвый, наблюдатель, заморозка, noclip).
	====================
	*/
	void					SetMovementType( const pmtype_t type );
	/*
	====================
	[EN] SetPlayerInput: stores one frame of client input for the next Evaluate().
	     @param cmd [EN] usercmd_t: moves (-127..127) and buttons for this frame. [RU] usercmd_t: оси движения (-127..127) и кнопки на этот кадр.
	     @param newViewAngles [EN] Player view angles (pitch/yaw/roll, degrees) from the server. [RU] Углы обзора игрока (pitch/yaw/roll, градусы) с сервера.
	[RU] SetPlayerInput: сохраняет ввод клиента на один кадр для следующего Evaluate().
	====================
	*/
	void					SetPlayerInput( const usercmd_t &cmd, const idAngles &newViewAngles );
	/*
	====================
	[EN] SetKnockBack: starts a temporary knockback state in which the player has
	     reduced ground control (air-like acceleration) and no ground friction.
	     @param knockBackTime [EN] Duration in milliseconds. [RU] Длительность в миллисекундах.
	[RU] SetKnockBack: запускает временное состояние отбрасывания, в котором у
	     игрока ослабленный контроль на земле (ускорение как в воздухе) и нет
	     наземного трения.
	====================
	*/
	void					SetKnockBack( const int knockBackTime );
	/*
	====================
	[EN] SetDebugLevel: enables/disables diagnostic printf output (kickoff, steep, allsolid).
	     @param set [EN] True to enable debug prints. [RU] True — включить отладочный вывод.
	[RU] SetDebugLevel: включает/выключает диагностический вывод printf (kickoff, steep, allsolid).
	====================
	*/
	void					SetDebugLevel( bool set );
	// [EN] Feedback from the last physics frame: results of the most recent Evaluate()/MovePlayer().
	// [RU] Обратная связь от последнего физического кадра: результаты последнего Evaluate()/MovePlayer().
							// feed back from last physics frame
	/*
	====================
	[EN] GetWaterLevel: how deep the player was in water during the last update.
	     @return [EN] waterLevel_t depth level. [RU] Уровень погружения waterLevel_t.
	[RU] GetWaterLevel: насколько глубоко игрок был в воде при последнем обновлении.
	====================
	*/
	waterLevel_t			GetWaterLevel( void ) const;
	/*
	====================
	[EN] GetWaterType: liquid contents flags found by SetWaterLevel (bit mask such
	     as CONTENTS_WATER/LAVA, not an enum).
	     @return [EN] Contents bit mask of the water at the feet. [RU] Битовая маска содержимого воды у ног.
	[RU] GetWaterType: флаги содержимого жидкости, найденные SetWaterLevel (битовая
	     маска вроде CONTENTS_WATER/LAVA, не enum).
	====================
	*/
	int						GetWaterType( void ) const;
	/*
	====================
	[EN] HasJumped: whether the player jumped during the last frame.
	     @return [EN] True if PMF_JUMPED is set. [RU] True, если установлен PMF_JUMPED.
	[RU] HasJumped: прыгнул ли игрок за последний кадр.
	====================
	*/
	bool					HasJumped( void ) const;
	/*
	====================
	[EN] HasSteppedUp: whether the player stepped up OR down during the last frame
	     (both PMF_STEPPED_UP and PMF_STEPPED_DOWN are checked, despite the name).
	     @return [EN] True if either step flag is set. [RU] True, если установлен любой из флагов шага.
	[RU] HasSteppedUp: шагнул ли игрок вверх ИЛИ вниз за последний кадр (несмотря
	     на имя, проверяются оба флага PMF_STEPPED_UP и PMF_STEPPED_DOWN).
	====================
	*/
	bool					HasSteppedUp( void ) const;
	/*
	====================
	[EN] GetStepUp: signed vertical displacement from stepping in the last frame.
	     @return [EN] Step amount in world units (positive up, negative down). [RU] Величина шага в юнитах (вверх +, вниз -).
	[RU] GetStepUp: знаковое вертикальное смещение от шага за последний кадр.
	====================
	*/
	float					GetStepUp( void ) const;
	/*
	====================
	[EN] IsCrouching: whether the player is currently ducked/crouched.
	     @return [EN] True if PMF_DUCKED is set. [RU] True, если установлен PMF_DUCKED.
	[RU] IsCrouching: присел ли игрок в данный момент.
	====================
	*/
	bool					IsCrouching( void ) const;
	/*
	====================
	[EN] OnLadder: whether the player was touching a ladder surface in the last frame.
	     @return [EN] True if ladder flag is set. [RU] True, если установлен флаг ladder.
	[RU] OnLadder: касался ли игрок поверхности лестницы в последнем кадре.
	====================
	*/
	bool					OnLadder( void ) const;
	/*
	====================
	[EN] PlayerGetOrigin: returns the player physics origin. Named PlayerGetOrigin
	     to avoid hiding the inherited idPhysics::GetOrigin(); the trailing comment
	     "!= GetOrigin" reminds that this is the player state copy, not the base call.
	     @return [EN] Const reference to current.origin (world units). [RU] Const-ссылка на current.origin (мировые юниты).
	[RU] PlayerGetOrigin: возвращает origin физики игрока. Назван PlayerGetOrigin,
	     чтобы не скрывать унаследованный idPhysics::GetOrigin(); комментарий
	     "!= GetOrigin" напоминает, что это копия из состояния игрока, а не базовый вызов.
	====================
	*/
	const idVec3 &			PlayerGetOrigin( void ) const;	// != GetOrigin

	// [EN] Common physics interface: overrides of idPhysics virtual methods called by the engine/entity.
	// [RU] Общий интерфейс физики: переопределения виртуальных методов idPhysics, вызываемых движком/сущностью.
public:	// common physics interface
	/*
	====================
	[EN] Evaluate: advances player physics by one frame (called by the physics
	     owner every game frame). Unlinks the clip model, moves the player via
	     MovePlayer() (or follows the master entity), relinks the clip model and
	     returns true.
	     @param timeStepMSec [EN] Frame duration in milliseconds. [RU] Длительность кадра в миллисекундах.
	     @param endTimeMSec [EN] Current game time in milliseconds (unused by this implementation). [RU] Текущее игровое время в мс (не используется этой реализацией).
	     @return [EN] Always true in this implementation. [RU] Всегда true в этой реализации.
	[RU] Evaluate: продвигает физику игрока на один кадр (вызывается владельцем
	     каждый игровой кадр). Отвязывает clip model, двигает игрока через
	     MovePlayer() (или следует за мастером), привязывает clip model обратно
	     и возвращает true.
	====================
	*/
	bool					Evaluate( int timeStepMSec, int endTimeMSec );
	/*
	====================
	[EN] UpdateTime: empty override; player physics keeps no internal clock.
	     @param endTimeMSec [EN] Game time in milliseconds (ignored). [RU] Игровое время в мс (игнорируется).
	[RU] UpdateTime: пустое переопределение; физика игрока не хранит собственных часов.
	====================
	*/
	void					UpdateTime( int endTimeMSec );
	/*
	====================
	[EN] GetTime: returns the global game time.
	     @return [EN] gameLocal.time in milliseconds. [RU] gameLocal.time в миллисекундах.
	[RU] GetTime: возвращает глобальное игровое время.
	====================
	*/
	int						GetTime( void ) const;

	/*
	====================
	[EN] GetImpactInfo: reports mass and velocity data for a collision/impulse
	     query at a point. Only invMass and current velocity are filled.
	     @param id [EN] Clip model/contact id (ignored). [RU] Id clip model/контакта (игнорируется).
	     @param point [EN] World point of impact (ignored). [RU] Мировая точка удара (игнорируется).
	     @param info [EN] Output impact info structure. [RU] Выходная структура impactInfo_t.
	[RU] GetImpactInfo: сообщает массу и скорость для запроса столкновения/импульса
	     в точке. Заполняются только invMass и текущая скорость.
	====================
	*/
	void					GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const;
	/*
	====================
	[EN] ApplyImpulse: adds an impulse (momentum change) to the player velocity
	     as velocity += impulse * invMass; ignored in PM_NOCLIP mode.
	     @param id [EN] Clip model/contact id (ignored). [RU] Id clip model/контакта (игнорируется).
	     @param point [EN] Application point (ignored; no rotation). [RU] Точка приложения (игнорируется; без вращения).
	     @param impulse [EN] Impulse vector (mass * units/sec). [RU] Вектор импульса (масса * юниты/с).
	[RU] ApplyImpulse: добавляет импульс (изменение импульса) к скорости игрока
	     как velocity += impulse * invMass; в режиме PM_NOCLIP игнорируется.
	====================
	*/
	void					ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse );
	/*
	====================
	[EN] IsAtRest: player physics never sleeps.
	     @return [EN] Always false. [RU] Всегда false.
	[RU] IsAtRest: физика игрока никогда не «спит».
	====================
	*/
	bool					IsAtRest( void ) const;
	/*
	====================
	[EN] GetRestStartTime: time when the object started resting.
	     @return [EN] Always -1 (not resting). [RU] Всегда -1 (не в покое).
	[RU] GetRestStartTime: время начала покоя объекта.
	====================
	*/
	int						GetRestStartTime( void ) const;

	/*
	====================
	[EN] SaveState: copies current state into saved (called before an operation
	     that may need to be rolled back, e.g. movement blocked by a mover).
	[RU] SaveState: копирует текущее состояние в saved (вызывается перед
	     операцией, которую может понадобиться откатить).
	====================
	*/
	void					SaveState( void );
	/*
	====================
	[EN] RestoreState: restores current from saved, relinks the clip model at the
	     restored origin and re-evaluates ground contacts.
	[RU] RestoreState: восстанавливает current из saved, перепривязывает clip
	     model в восстановленной позиции и заново вычисляет контакты с землёй.
	====================
	*/
	void					RestoreState( void );

	/*
	====================
	[EN] SetOrigin: teleports the player to a new origin, updating localOrigin
	     relative to the master if bound; relinks the clip model.
	     @param newOrigin [EN] New position in world units. [RU] Новая позиция в мировых юнитах.
	     @param id [EN] Clip model id (ignored; single clip model). [RU] Id clip model (игнорируется; модель одна).
	[RU] SetOrigin: телепортирует игрока в новую позицию, при привязке к мастеру
	     пересчитывая localOrigin; перепривязывает clip model.
	====================
	*/
	void					SetOrigin( const idVec3 &newOrigin, int id = -1 );
	/*
	====================
	[EN] SetAxis: changes only the clip model orientation (the player has no
	     persistent axis member; view angles are stored separately).
	     @param newAxis [EN] New 3x3 orientation matrix. [RU] Новая матрица ориентации 3x3.
	     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
	[RU] SetAxis: меняет только ориентацию clip model (у игрока нет постоянного
	     поля оси; углы обзора хранятся отдельно).
	====================
	*/
	void					SetAxis( const idMat3 &newAxis, int id = -1 );

	/*
	====================
	[EN] Translate: shifts the player by a displacement vector and relinks the
	     clip model.
	     @param translation [EN] Offset in world units. [RU] Смещение в мировых юнитах.
	     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
	[RU] Translate: сдвигает игрока на вектор смещения и перепривязывает clip model.
	====================
	*/
	void					Translate( const idVec3 &translation, int id = -1 );
	/*
	====================
	[EN] Rotate: rotates the origin around the given rotation and rotates the clip
	     model axis; recomputes localOrigin if bound to a master.
	     @param rotation [EN] Rotation (axis, angle in degrees, origin). [RU] Вращение (ось, угол в градусах, центр).
	     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
	[RU] Rotate: поворачивает origin заданным вращением и поворачивает ось clip
	     model; пересчитывает localOrigin при привязке к мастеру.
	====================
	*/
	void					Rotate( const idRotation &rotation, int id = -1 );

	/*
	====================
	[EN] SetLinearVelocity: directly sets the player velocity.
	     @param newLinearVelocity [EN] Velocity in world units/sec. [RU] Скорость в мировых юнитах/с.
	     @param id [EN] Clip model id (ignored; defaults to 0). [RU] Id clip model (игнорируется; по умолчанию 0).
	[RU] SetLinearVelocity: напрямую задаёт скорость игрока.
	====================
	*/
	void					SetLinearVelocity( const idVec3 &newLinearVelocity, int id = 0 );

	/*
	====================
	[EN] GetLinearVelocity: returns the player velocity.
	     @param id [EN] Clip model id (ignored; defaults to 0). [RU] Id clip model (игнорируется; по умолчанию 0).
	     @return [EN] Const reference to current velocity, world units/sec. [RU] Const-ссылка на текущую скорость, юниты/с.
	[RU] GetLinearVelocity: возвращает скорость игрока.
	====================
	*/
	const idVec3 &			GetLinearVelocity( int id = 0 ) const;

	/*
	====================
	[EN] SetPushed: called by the pusher system after the player was displaced;
	     converts the origin change since saved into an extra pushVelocity.
	     @param deltaTime [EN] Time of the push in milliseconds. [RU] Время толчка в миллисекундах.
	[RU] SetPushed: вызывается системой толкания после смещения игрока; переводит
	     изменение origin относительно saved в дополнительную pushVelocity.
	====================
	*/
	void					SetPushed( int deltaTime );
	/*
	====================
	[EN] GetPushedLinearVelocity: velocity contributed by pushers.
	     @param id [EN] Clip model id (ignored; defaults to 0). [RU] Id clip model (игнорируется; по умолчанию 0).
	     @return [EN] Const reference to pushVelocity, world units/sec. [RU] Const-ссылка на pushVelocity, юниты/с.
	[RU] GetPushedLinearVelocity: скорость, добавленная толкателями.
	====================
	*/
	const idVec3 &			GetPushedLinearVelocity( const int id = 0 ) const;
	/*
	====================
	[EN] ClearPushedVelocity: resets the accumulated pushVelocity to zero.
	[RU] ClearPushedVelocity: сбрасывает накопленную pushVelocity в ноль.
	====================
	*/
	void					ClearPushedVelocity( void );

	/*
	====================
	[EN] SetMaster: binds the player physics to a master entity (mover) so origin
	     is stored relative to it, or unbinds when master is NULL. The orientated
	     flag is ignored: player binding is never orientated (see .cpp).
	     @param master [EN] Master entity, or NULL to unbind. [RU] Сущность-мастер или NULL для отвязки.
	     @param orientated [EN] Ignored; binding is never rotated. [RU] Игнорируется; привязка не вращается.
	[RU] SetMaster: привязывает физику игрока к сущности-мастеру (mover), так что
	     origin хранится относительно неё, либо отвязывает при master == NULL. Флаг
	     orientated игнорируется: привязка игрока никогда не вращается (см. .cpp).
	====================
	*/
	void					SetMaster( idEntity *master, const bool orientated = true );

	/*
	====================
	[EN] WriteToSnapshot: serializes the movement state into a network delta
	     snapshot so clients can predict/replicate the player.
	     @param msg [EN] Bit message delta writer. [RU] Объект записи битового дельта-сообщения.
	[RU] WriteToSnapshot: сериализует состояние движения в сетевой дельта-снимок,
	     чтобы клиенты могли предсказывать/реплицировать игрока.
	====================
	*/
	void					WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads the player state written by WriteToSnapshot and
	     relinks the clip model at the received origin.
	     @param msg [EN] Bit message delta reader. [RU] Объект чтения битового дельта-сообщения.
	[RU] ReadFromSnapshot: читает состояние игрока, записанное WriteToSnapshot, и
	     перепривязывает clip model в полученной позиции.
	====================
	*/
	void					ReadFromSnapshot( const idBitMsgDelta &msg );

	/*
	====================
	[EN] Private state. current: live state for this frame (updated by
	     MovePlayer() and the Move* helpers). saved: copy made by SaveState() and
	     SetPushed() to measure how far the player moved during a push/rollback.
	[RU] Приватное состояние. current: текущее состояние кадра (обновляется
	     MovePlayer() и помощниками Move*). saved: копия, сделанная SaveState()
	     и SetPushed() для измерения смещения игрока при толчке/откате.
	====================
	*/
private:
	// player physics state
	// [EN] Section: live (current) and saved player physics state snapshots.
	// [RU] Раздел: снимки текущего (current) и сохранённого (saved) состояния физики игрока.
	playerPState_t			current;
	playerPState_t			saved;

	/*
	====================
	[EN] Tunable movement properties (set by the owner):
	     - walkSpeed: normal walking speed, world units/sec.
	     - crouchSpeed: walking speed while ducked, world units/sec.
	     - maxStepHeight: maximum ledge height that can be stepped up, world units.
	     - maxJumpHeight: desired jump height, world units (converted to velocity).
	     - debugLevel: non-zero prints movement diagnostics (kickoff/steep/allsolid).
	[RU] Настраиваемые свойства движения (задаются владельцем):
	     - walkSpeed: обычная скорость ходьбы, мировые юниты/с.
	     - crouchSpeed: скорость ходьбы в приседе, юниты/с.
	     - maxStepHeight: максимальная высота уступа для шага вверх, юниты.
	     - maxJumpHeight: желаемая высота прыжка, юниты (переводится в скорость).
	     - debugLevel: ненулевое значение печатает диагностику (kickoff/steep/allsolid).
	====================
	*/
	// properties
	// [EN] Section: tunable movement properties (speeds, heights, debug flag).
	// [RU] Раздел: настраиваемые свойства движения (скорости, высоты, флаг отладки).
	float					walkSpeed;
	float					crouchSpeed;
	float					maxStepHeight;
	float					maxJumpHeight;
	// [EN] debugLevel: if set (non-zero), diagnostic output is printed (see block above).
	// [RU] debugLevel: если установлен (не ноль), печатается диагностическая информация (см. блок выше).
	int						debugLevel;				// if set, diagnostic output will be printed

	/*
	====================
	[EN] Player input for the current frame:
	     - command: usercmd_t from the client (forwardmove/rightmove/upmove in
	       -127..127 and button bits; copied by SetPlayerInput()).
	     - viewAngles: server-authoritative view angles (pitch/yaw/roll, degrees)
	       used to build viewForward/viewRight in MovePlayer().
	[RU] Ввод игрока на текущий кадр:
	     - command: usercmd_t от клиента (forwardmove/rightmove/upmove в -127..127
	       и биты кнопок; копируется SetPlayerInput()).
	     - viewAngles: авторитетные углы обзора сервера (pitch/yaw/roll, градусы),
	       из них строятся viewForward/viewRight в MovePlayer().
	====================
	*/
	// player input
	// [EN] Section: input received for the current physics frame.
	// [RU] Раздел: ввод, полученный на текущий физический кадр.
	usercmd_t				command;
	idAngles				viewAngles;

	/*
	====================
	[EN] Run-time values recomputed every MovePlayer() call:
	     - framemsec: current frame duration, milliseconds.
	     - frametime: same duration in seconds (framemsec * 0.001).
	     - playerSpeed: active speed limit, units/sec (walkSpeed, crouchSpeed or
	       a reduced swim/wade speed computed per frame).
	     - viewForward: unit forward direction in world space (view pitch applied,
	       rotated by clipModelAxis).
	     - viewRight: unit right direction orthogonal to viewForward and gravity,
	       computed as gravityNormal.Cross(viewForward).
	[RU] Рабочие значения, пересчитываемые при каждом вызове MovePlayer():
	     - framemsec: длительность текущего кадра, миллисекунды.
	     - frametime: та же длительность в секундах (framemsec * 0.001).
	     - playerSpeed: действующий лимит скорости, юниты/с (walkSpeed, crouchSpeed
	       или уменьшенная скорость плавания/брода, вычисляемая за кадр).
	     - viewForward: единичное направление взгляда вперёд в мире (с учётом
	       pitch, повёрнутое на clipModelAxis).
	     - viewRight: единичное направление вправо, ортогональное viewForward и
	       гравитации; вычисляется как gravityNormal.Cross(viewForward).
	====================
	*/
	// run-time variables
	// [EN] Section: temporary per-frame values recomputed by MovePlayer().
	// [RU] Раздел: временные покадровые значения, пересчитываемые MovePlayer().
	int						framemsec;
	float					frametime;
	float					playerSpeed;
	idVec3					viewForward;
	idVec3					viewRight;

	/*
	====================
	[EN] Walk/ground state from the last CheckGround()/CheckLadder()/CheckWater():
	     - walking: true when standing on a walkable (not too steep) ground surface.
	     - groundPlane: true when touching any ground-like contact, including
	       steep slopes the player slides on but cannot walk up.
	     - groundTrace: synthesized contact trace over all ground contacts (endpos,
	       averaged normal in .c.normal, material, entityNum).
	     - groundMaterial: material of the ground surface (may be NULL); used for
	       SURF_SLICK checks (ice/slippery floors).
	     - ladder: true when facing a ladder surface (SURF_LADDER material).
	     - ladderNormal: unit normal pointing out of the ladder surface.
	[RU] Состояние ходьбы/земли после CheckGround()/CheckLadder()/CheckWater():
	     - walking: true, когда игрок стоит на проходимой (не слишком крутой) земле.
	     - groundPlane: true при любом контакте с «землёй», включая крутые склоны,
	       по которым игрок скользит, но подняться не может.
	     - groundTrace: синтезированная трассировка по всем контактам земли (endpos,
	       усреднённая нормаль в .c.normal, материал, entityNum).
	     - groundMaterial: материал поверхности под ногами (может быть NULL);
	       используется для проверки SURF_SLICK (лёд/скользкие полы).
	     - ladder: true, когда перед игроком поверхность лестницы (SURF_LADDER).
	     - ladderNormal: единичная нормаль, направленная из поверхности лестницы.
	====================
	*/
	// walk movement
	// [EN] Section: ground-walking state (walking flag, ground plane/trace/material).
	// [RU] Раздел: состояние ходьбы по земле (флаг walking, плоскость/трассировка/материал земли).
	bool					walking;
	bool					groundPlane;
	trace_t					groundTrace;
	const idMaterial *		groundMaterial;

	// ladder movement
	// [EN] Section: ladder state (whether the player is on a ladder and its surface normal).
	// [RU] Раздел: состояние лестницы (на лестнице ли игрок и её нормаль поверхности).
	bool					ladder;
	idVec3					ladderNormal;

	/*
	====================
	[EN] Results of the last Evaluate/CheckWater:
	     - waterLevel: waterLevel_t depth (NONE/FEET/WAIST/HEAD).
	     - waterType: contents bit mask of the liquid (e.g. CONTENTS_WATER/LAVA),
	       zero when not in water.
	[RU] Результаты последнего Evaluate/CheckWater:
	     - waterLevel: глубина waterLevel_t (NONE/FEET/WAIST/HEAD).
	     - waterType: битовая маска содержимого жидкости (например,
	       CONTENTS_WATER/LAVA), ноль вне воды.
	====================
	*/
	// results of last evaluate
	waterLevel_t			waterLevel;
	int						waterType;

	// [EN] Private movement helpers: the actual Quake-style player movement implementation.
	// [RU] Приватные помощники движения: собственно реализация движения игрока в стиле Quake.
private:
	/*
	====================
	[EN] CmdScale: returns a scale factor converting usercmd axes (-127..127) to
	     speed, avoiding the sqrt(2) speed boost on diagonals.
	     @param cmd [EN] Client usercmd. [RU] Клиентский usercmd.
	     @return [EN] Scale factor (playerSpeed*max/(127*length)); 0 if no input. [RU] Множитель (playerSpeed*max/(127*длина)); 0 без ввода.
	[RU] CmdScale: возвращает множитель перевода осей usercmd (-127..127) в скорость
	     без sqrt(2)-ускорения по диагонали.
	====================
	*/
	float					CmdScale( const usercmd_t &cmd ) const;
	/*
	====================
	[EN] Accelerate: adds acceleration along wishdir towards wishspeed, limited
	     by accel * frametime.
	     @param wishdir [EN] Unit desired movement direction. [RU] Единичное желаемое направление.
	     @param wishspeed [EN] Desired speed, units/sec. [RU] Желаемая скорость, юниты/с.
	     @param accel [EN] Acceleration factor. [RU] Коэффициент ускорения.
	[RU] Accelerate: добавляет ускорение вдоль wishdir к wishspeed с ограничением
	     accel * frametime.
	====================
	*/
	void					Accelerate( const idVec3 &wishdir, const float wishspeed, const float accel );
	/*
	====================
	[EN] SlideMove: generic collision-and-slide movement for the current velocity,
	     with optional gravity, stair stepping and pushing of moveable objects.
	     @param gravity [EN] Apply gravity during the move. [RU] Применять гравитацию при движении.
	     @param stepUp [EN] Allow stepping up ledges. [RU] Разрешить шаг вверх на уступы.
	     @param stepDown [EN] Allow stepping down to stay on the ground. [RU] Разрешить шаг вниз, чтобы остаться на земле.
	     @param push [EN] Allow pushing moveable entities. [RU] Разрешить толкать подвижные сущности.
	     @return [EN] Original returns (bumpcount == 0); see .cpp for the quirk. [RU] Оригинал возвращает (bumpcount == 0); см. .cpp об особенность.
	[RU] SlideMove: универсальное движение со скольжением по стенам для текущей
	     скорости, с опциональной гравитацией, ступенями и толканием объектов.
	====================
	*/
	bool					SlideMove( bool gravity, bool stepUp, bool stepDown, bool push );
	/*
	====================
	[EN] Friction: applies ground, water, air or fly friction to current.velocity.
	[RU] Friction: применяет к current.velocity трение земли, воды, воздуха или полёта.
	====================
	*/
	void					Friction( void );
	/*
	====================
	[EN] WaterJumpMove: trajectory when jumping out of water (no control, gravity applies).
	[RU] WaterJumpMove: траектория прыжка из воды (без управления, действует гравитация).
	====================
	*/
	void					WaterJumpMove( void );
	/*
	====================
	[EN] WaterMove: swimming movement (buoyancy/sinking, 3D wish direction, slowed speed).
	[RU] WaterMove: плавание (погружение/всплытие, 3D-направление, сниженная скорость).
	====================
	*/
	void					WaterMove( void );
	/*
	====================
	[EN] FlyMove: flying movement in PM_SPECTATOR-like mode with collision but no gravity.
	[RU] FlyMove: полёт (режим вроде PM_SPECTATOR) с коллизиями, но без гравитации.
	====================
	*/
	void					FlyMove( void );
	/*
	====================
	[EN] AirMove: mid-air movement (air acceleration, reduced control, gravity via SlideMove).
	[RU] AirMove: движение в воздухе (воздушное ускорение, ослабленный контроль, гравитация через SlideMove).
	====================
	*/
	void					AirMove( void );
	/*
	====================
	[EN] WalkMove: on-ground walking (friction, ground-plane projection, jumping,
	     wading slowdown, slick/knockback handling).
	[RU] WalkMove: ходьба по земле (трение, проекция на плоскость земли, прыжок,
	     замедление в воде, скользкие поверхности/отбрасывание).
	====================
	*/
	void					WalkMove( void );
	/*
	====================
	[EN] DeadMove: dead-body movement (only extra friction when on the ground).
	[RU] DeadMove: движение мёртвого тела (только дополнительное трение на земле).
	====================
	*/
	void					DeadMove( void );
	/*
	====================
	[EN] NoclipMove: free flight through everything (no collision, no gravity, strong friction).
	[RU] NoclipMove: свободный полёт сквозь всё (без коллизий и гравитации, сильное трение).
	====================
	*/
	void					NoclipMove( void );
	/*
	====================
	[EN] SpectatorMove: spectator flight with collision and friction.
	[RU] SpectatorMove: полёт наблюдателя с коллизиями и трением.
	====================
	*/
	void					SpectatorMove( void );
	/*
	====================
	[EN] LadderMove: climbing movement; sticks the player to the ladder and
	     accelerates along it.
	[RU] LadderMove: движение по лестнице; прижимает игрока к лестнице и
	     разгоняет вдоль неё.
	====================
	*/
	void					LadderMove( void );
	/*
	====================
	[EN] CorrectAllSolid: if the trace did not hit anything yet the player is
	     embedded in solid geometry, fabricate a contact under the player.
	     @param trace [EN] Ground trace to correct in place. [RU] Трассировка земли для исправления на месте.
	     @param contents [EN] Solid contents mask at the origin. [RU] Маска твёрдого содержимого в origin.
	[RU] CorrectAllSolid: если трассировка ничего не задела, а игрок застрял в
	     монолитной геометрии, создаёт фиктивный контакт под игроком.
	====================
	*/
	void					CorrectAllSolid( trace_t &trace, int contents );
	/*
	====================
	[EN] CheckGround: rebuilds groundTrace from contact points, decides walking/
	     groundPlane, handles steep slopes, landing timers and pushes ground entities.
	[RU] CheckGround: перестраивает groundTrace по точкам контакта, определяет
	     walking/groundPlane, обрабатывает крутые склоны, таймер приземления и
	     толкает сущности под ногами.
	====================
	*/
	void					CheckGround( void );
	/*
	====================
	[EN] CheckDuck: handles crouching (PMF_DUCKED), tries to stand up if there is
	     room, adjusts crop model height and playerSpeed.
	[RU] CheckDuck: обрабатывает приседание (PMF_DUCKED), пытается встать при
	     наличии места, меняет высоту clip model и playerSpeed.
	====================
	*/
	void					CheckDuck( void );
	/*
	====================
	[EN] CheckLadder: probes ahead (and a step higher) for a SURF_LADDER surface
	     and sets ladder/ladderNormal.
	[RU] CheckLadder: проверяет впереди (и на ступень выше) поверхность
	     SURF_LADDER и устанавливает ladder/ladderNormal.
	====================
	*/
	void					CheckLadder( void );
	/*
	====================
	[EN] CheckJump: if jump is pressed (and was released before), not crouched,
	     applies upward velocity for maxJumpHeight.
	     @return [EN] True if the jump was started. [RU] True, если прыжок начался.
	[RU] CheckJump: если прыжок нажат (и был отпущен ранее) и игрок не в приседе,
	     задаёт вертикальную скорость для maxJumpHeight.
	====================
	*/
	bool					CheckJump( void );
	/*
	====================
	[EN] CheckWaterJump: checks whether the player can climb out of waist-deep
	     water onto a ledge and starts a water jump.
	     @return [EN] True if the water jump started. [RU] True, если водяной прыжок начат.
	[RU] CheckWaterJump: проверяет возможность выпрыгнуть из воды по пояс на
	     уступ и запускает водяной прыжок.
	====================
	*/
	bool					CheckWaterJump( void );
	/*
	====================
	[EN] SetWaterLevel: samples liquid contents at feet, waist and head points to
	     fill waterLevel and waterType.
	[RU] SetWaterLevel: проверяет содержимое жидкости в точках ног, пояса и головы,
	     заполняя waterLevel и waterType.
	====================
	*/
	void					SetWaterLevel( void );
	/*
	====================
	[EN] DropTimers: counts down movementTime by the frame time and clears the
	     PMF_TIME_* flags when it expires.
	[RU] DropTimers: уменьшает movementTime на длительность кадра и сбрасывает
	     флаги PMF_TIME_* по истечении.
	====================
	*/
	void					DropTimers( void );
	/*
	====================
	[EN] MovePlayer: the core per-frame movement update: input vectors, timers,
	     water/ground/ladder checks and dispatch to the appropriate Move* routine.
	     @param msec [EN] Frame duration in milliseconds. [RU] Длительность кадра в миллисекундах.
	[RU] MovePlayer: основное обновление движения за кадр: векторы ввода, таймеры,
	     проверки воды/земли/лестницы и выбор нужной процедуры Move*.
	====================
	*/
	void					MovePlayer( int msec );
};

#endif /* !__PHYSICS_PLAYER_H__ */
