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
===============================================================================

	[EN] File overview: declares the "monster physics" used by idAI (monsters
	and other scripted actors). Unlike rigid-body physics, this is a lightweight
	kinematic controller driven by animations: game code supplies a desired
	movement "delta" every frame (SetDelta) or a velocity, and Evaluate() slides
	the single clip model through the world, tries to climb small steps
	(StepMove) and applies gravity when airborne. Motion is confined to the
	gravity-aligned plane, so monsters never tip over.

	[RU] Обзор файла: объявляет «физику монстров», используемую idAI (монстры и
	другие управляемые скриптами актёры). В отличие от физики твёрдых тел, это
	лёгкий кинематический контроллер, управляемый анимациями: игровой код каждый
	кадр задаёт желаемое перемещение «delta» (SetDelta) или скорость, а
	Evaluate() скользит единственной clip model по миру, пытается взбираться на
	небольшие ступеньки (StepMove) и применяет гравитацию в воздухе. Движение
	ограничено плоскостью, выровненной по гравитации, поэтому монстры не
	опрокидываются.

===============================================================================
*/
#ifndef __PHYSICS_MONSTER_H__
#define __PHYSICS_MONSTER_H__

/*
===================================================================================

	Monster physics

	Simulates the motion of a monster through the environment. The monster motion
	is typically driven by animations.

===================================================================================
*/

/*
===================================================================================

	[EN] Translation/expansion of the original block above ("Monster physics —
	     simulates the motion of a monster through the environment; the monster
	     motion is typically driven by animations"): the class only handles
	     translation along the floor or through the air. Orientation lives in
	     the clip model (SetAxis/Rotate); there is no ragdoll, no angular
	     velocity and no physical rotation simulation.

	[RU] Перевод/дополнение оригинального блока выше («Физика монстра —
	     симулирует движение монстра по окружению; движение монстра обычно
	     задаётся анимациями»): класс обрабатывает только поступательное
	     движение по полу или в воздухе. Ориентация хранится в clip model
	     (SetAxis/Rotate); рэгдолла, угловой скорости и физического вращения
	     здесь нет.

	[EN] monsterMoveResult_t: result code of the last movement attempt, returned
	     by GetMoveResult() and stored in the moveResult field. AI code uses it
	     to react to blocked paths, sliding along walls, stepping and falling.
	[RU] monsterMoveResult_t: код результата последней попытки движения,
	     возвращается GetMoveResult() и хранится в поле moveResult. Код AI
	     использует его, чтобы реагировать на препятствия, скольжение вдоль
	     стен, шаги и падение.

===================================================================================
*/
typedef enum {
	// [EN] MM_OK: the move completed (walked or flew) without being blocked.
	// [RU] MM_OK: перемещение выполнено (шли или летели) без блокировки.
	MM_OK,
	// [EN] MM_SLIDING: the move hit something and slid along the surface; the
	//      actor still advanced part of the way.
	// [RU] MM_SLIDING: движение упёрлось в препятствие и скользило вдоль
	//      поверхности; актёр всё же продвинулся часть пути.
	MM_SLIDING,
	// [EN] MM_BLOCKED: the move could not proceed (blocked, e.g. stuck in a corner).
	// [RU] MM_BLOCKED: движение не смогло продолжиться (блокировка, например угол).
	MM_BLOCKED,
	// [EN] MM_STEPPED: the actor stepped up onto a step and/or stepped down
	//      onto lower ground (also used when walking down slopes/stairs).
	// [RU] MM_STEPPED: актёр поднялся на ступеньку и/или шагнул вниз на более
	//      низкую поверхность (также при спуске по склонам/лестницам).
	MM_STEPPED,
	// [EN] MM_FALLING: the actor is airborne and moving downward under gravity.
	// [RU] MM_FALLING: актёр в воздухе и движется вниз под действием гравитации.
	MM_FALLING
} monsterMoveResult_t;

// [EN] monsterPState_t: complete snapshot of the monster kinematic state.
//      Two copies are stored in idPhysics_Monster: current (live state) and
//      saved (last SaveState, used to compute push velocity and to restore).
// [RU] monsterPState_t: полный снимок кинематического состояния монстра.
//      В idPhysics_Monster хранятся две копии: current (текущее состояние) и
//      saved (последний SaveState, нужен для вычисления скорости толчка и
//      восстановления).
typedef struct monsterPState_s {
	// [EN] atRest: -1 while the monster is active/moving; otherwise the game
	//      time in milliseconds when it stopped (>= 0 means sleeping).
	// [RU] atRest: -1, пока монстр активен/движется; иначе игровое время в
	//      миллисекундах, когда он остановился (>= 0 означает «спит»).
	int						atRest;
	// [EN] onGround: true if the last ground check found a walkable floor
	//      underneath (normal flat enough, see minFloorCosine).
	// [RU] onGround: true, если последняя проверка нашла под ногами проходимый
	//      пол (нормаль достаточно пологая, см. minFloorCosine).
	bool					onGround;
	// [EN] origin: world-space position of the actor origin (bottom center of
	//      its clip model), in world units.
	// [RU] origin: позиция начала координат актёра в мире (центр нижней грани
	//      clip model), в мировых юнитах.
	idVec3					origin;
	// [EN] velocity: linear velocity in world units per second, in world space.
	// [RU] velocity: линейная скорость в мировых юнитах в секунду, в мировых осях.
	idVec3					velocity;
	// [EN] localOrigin: position relative to the master entity when bound
	//      (equals origin while unbound); stored to rebuild the world origin
	//      from the master transform every frame.
	// [RU] localOrigin: позиция относительно сущности-мастера при привязке
	//      (равна origin, когда привязки нет); хранится, чтобы каждый кадр
	//      пересчитывать мировую позицию из трансформа мастера.
	idVec3					localOrigin;
	// [EN] pushVelocity: velocity (units/sec) added by moving entities pushing
	//      the monster (e.g. a platform or another body). It is subtracted
	//      before the move and added back afterwards so the monster rides the
	//      pusher without fighting it.
	// [RU] pushVelocity: скорость (юниты/с), добавляемая движущимися сущностями,
	//      толкающими монстра (платформа, другое тело). Вычитается перед шагом
	//      и прибавляется обратно после, чтобы монстр «ехал» на толкателе, не
	//      сопротивляясь ему.
	idVec3					pushVelocity;
} monsterPState_t;

/*
===================================================================================

	[EN] idPhysics_Monster: physics controller for monsters/AI. Owned as an
	embedded member "physicsObj" of idAI (set via idEntity::SetPhysics) and
	destroyed together with the AI entity. It does not use forces or inertia:
	move intent comes from animation/script code through SetDelta() (or
	SetLinearVelocity() + UseVelocityMove()), then Evaluate() performs one
	SlideMove/StepMove step and reports the outcome in GetMoveResult().
	Special modes: ForceDeltaMove (use the delta even while airborne),
	UseFlyMove (no gravity, free flight), UseVelocityMove (use velocity
	instead of delta) and noImpact (ignore impulses). Snapshot methods
	serialize the state for network delta messages; Save/Restore for savegames.

	[RU] idPhysics_Monster: физический контроллер монстров/AI. Принадлежит как
	встроенное поле physicsObj классу idAI (передаётся через
	idEntity::SetPhysics) и уничтожается вместе с сущностью AI. Не использует
	силы и инерцию: намерение движения приходит из анимации/скрипта через
	SetDelta() (или SetLinearVelocity() + UseVelocityMove()), затем Evaluate()
	выполняет один шаг SlideMove/StepMove и сообщает результат в
	GetMoveResult(). Особые режимы: ForceDeltaMove (идти по delta даже в
	воздухе), UseFlyMove (без гравитации, свободный полёт), UseVelocityMove
	(использовать скорость вместо delta) и noImpact (игнорировать импульсы).
	Методы Snapshot сериализуют состояние для сетевых дельта-сообщений;
	Save/Restore — для сохранений игры.

===================================================================================
*/
class idPhysics_Monster : public idPhysics_Actor {

public:
	// [EN] Registers the class with the Doom 3 class/reflection system (macro body unchanged).
	// [RU] Регистрирует класс в системе классов/рефлексии Doom 3 (тело макроса не изменено).
	CLASS_PROTOTYPE( idPhysics_Monster );

	/*
	====================
	[EN] idPhysics_Monster: constructor. Zeroes both state snapshots (atRest =
	     -1 means active), sets delta to zero and defaults: maxStepHeight = 18
	     world units, minFloorCosine = 0.7, all mode flags false, no blocking
	     entity and moveResult = MM_OK. There is no explicit destructor: the
	     base idPhysics_Actor destructor frees the clip model.
	[RU] idPhysics_Monster: конструктор. Обнуляет оба снимка состояния
	     (atRest = -1 означает «активен»), задаёт нулевую delta и значения по
	     умолчанию: maxStepHeight = 18 мировых юнитов, minFloorCosine = 0.7, все
	     флаги режимов false, нет блокирующей сущности, moveResult = MM_OK.
	     Явного деструктора нет: база idPhysics_Actor освобождает clip model.
	====================
	*/
							idPhysics_Monster( void );

	/*
	====================
	[EN] Save: writes the monster physics state (both state snapshots, tuning
	     values, mode flags, last move result and blocking entity) to a
	     savegame.
	[RU] Save: записывает состояние физики монстра (оба снимка состояния,
	     параметры настройки, флаги режимов, результат последнего движения и
	     блокирующую сущность) в сохранение.
	@param savefile [EN] Savegame writer owned by the engine.
	                [RU] Объект записи сохранения, принадлежит движку.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads the monster physics state written by Save() back from a
	     savegame.
	[RU] Restore: читает состояние физики монстра, записанное Save(), из
	     сохранения.
	@param savefile [EN] Savegame reader owned by the engine.
	                [RU] Объект чтения сохранения, принадлежит движку.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] SetMaxStepHeight (original comment above: "maximum step up the monster
	     can take, default 18 units"): sets the highest ledge (in world units)
	     the monster may climb during StepMove. The same value is also the
	     downward probe distance used to stay glued to stairs and slopes.
	[RU] SetMaxStepHeight (оригинальный комментарий выше: «максимальная
	     ступенька, на которую может подняться монстр, по умолчанию 18
	     юнитов»): задаёт максимальную высоту уступа (в мировых юнитах),
	     который монстр может одолеть в StepMove. Это же значение используется
	     как глубина пробы вниз, чтобы не отрываться от лестниц и склонов.
	@param newMaxStepHeight [EN] New step height in world units.
	                        [RU] Новая высота ступеньки в мировых юнитах.
	====================
	*/
							// maximum step up the monster can take, default 18 units
	void					SetMaxStepHeight( const float newMaxStepHeight );
	/*
	====================
	[EN] GetMaxStepHeight: returns the maximum step height in world units.
	[RU] GetMaxStepHeight: возвращает максимальную высоту ступеньки в мировых
	     юнитах.
	@return [EN] Step height in world units. [RU] Высота ступеньки в мировых юнитах.
	====================
	*/
	float					GetMaxStepHeight( void ) const;
	/*
	====================
	[EN] SetMinFloorCosine (original comment above: "minimum cosine of floor
	     angle to be able to stand on the floor"): sets how steep a floor may
	     be and still count as ground. The value is a cosine compared with the
	     dot product of the surface normal and "up" (-gravityNormal):
	     1.0 = only perfectly flat floors, 0.0 = even a vertical wall counts,
	     default 0.7 (about 45 degrees).
	[RU] SetMinFloorCosine (оригинальный комментарий выше: «минимальный косинус
	     угла пола, чтобы можно было стоять на полу»): задаёт, насколько крутым
	     может быть пол, чтобы считаться землёй. Значение — косинус, который
	     сравнивается со скалярным произведением нормали поверхности и «верха»
	     (-gravityNormal): 1.0 — только идеально плоский пол, 0.0 — сойдёт даже
	     вертикальная стена, по умолчанию 0.7 (около 45 градусов).
	@param newMinFloorCosine [EN] New threshold cosine, typically 0..1.
	                         [RU] Новый порог-косинус, обычно 0..1.
	====================
	*/
							// minimum cosine of floor angle to be able to stand on the floor
	void					SetMinFloorCosine( const float newMinFloorCosine );
	/*
	====================
	[EN] SetDelta (original comment above: "set delta for next move"): supplies
	     the desired movement for the next Evaluate() call, in world units (a
	     displacement, not per second). A non-zero delta wakes the monster via
	     Activate(). Animation/game code sets this every frame while walking;
	     Evaluate zeroes it after consuming it.
	[RU] SetDelta (оригинальный комментарий выше: «задать delta для следующего
	     перемещения»): задаёт желаемое перемещение для следующего вызова
	     Evaluate() в мировых юнитах (смещение, а не скорость в секунду).
	     Ненулевая delta будит монстра через Activate(). Анимационный/игровой
	     код задаёт её каждый кадр при ходьбе; Evaluate обнуляет её после
	     использования.
	@param d [EN] Desired displacement vector for the next physics step.
	         [RU] Желаемый вектор смещения на следующий физический шаг.
	====================
	*/
							// set delta for next move
	void					SetDelta( const idVec3 &d );
	/*
	====================
	[EN] OnGround (original comment above: "returns true if monster is standing
	     on the ground"): returns current.onGround from the last
	     Evaluate/CheckGround.
	[RU] OnGround (оригинальный комментарий выше: «возвращает true, если монстр
	     стоит на земле»): возвращает current.onGround после последнего
	     Evaluate/CheckGround.
	@return [EN] True when standing on the ground. [RU] True, когда монстр стоит на земле.
	====================
	*/
							// returns true if monster is standing on the ground
	bool					OnGround( void ) const;
	/*
	====================
	[EN] GetMoveResult (original comment above: "returns the movement result"):
	     returns moveResult — how the last Evaluate move ended (MM_OK,
	     MM_SLIDING, MM_BLOCKED, MM_STEPPED or MM_FALLING).
	[RU] GetMoveResult (оригинальный комментарий выше: «возвращает результат
	     перемещения»): возвращает moveResult — чем закончилось последнее
	     перемещение в Evaluate (MM_OK, MM_SLIDING, MM_BLOCKED, MM_STEPPED или
	     MM_FALLING).
	@return [EN] Last movement result code. [RU] Код результата последнего перемещения.
	====================
	*/
							// returns the movement result
	monsterMoveResult_t		GetMoveResult( void ) const;
	/*
	====================
	[EN] ForceDeltaMove (original comment above: "overrides any velocity for
	     pure delta movement"): when true, Evaluate uses the walking/StepMove
	     branch even if the monster is airborne or moving upward, so the
	     animation delta is applied regardless of ground contact. false returns
	     to normal ground-only delta movement.
	[RU] ForceDeltaMove (оригинальный комментарий выше: «перекрывает любую
	     скорость для чистого движения по delta»): когда true, Evaluate
	     использует ветку ходьбы/StepMove даже если монстр в воздухе или
	     движется вверх, так что анимационная delta применяется независимо от
	     контакта с землёй. false возвращает обычное движение по delta только
	     по земле.
	@param force [EN] True to force delta movement. [RU] True — включить принудительное движение по delta.
	====================
	*/
							// overrides any velocity for pure delta movement
	void					ForceDeltaMove( bool force );
	/*
	====================
	[EN] UseFlyMove (original comment above: "whether velocity should be
	     affected by gravity"): switches gravity off for this body (flying
	     monsters). In fly mode Evaluate never applies gravityVector and never
	     steps; delta is built from velocity and applied with SlideMove.
	[RU] UseFlyMove (оригинальный комментарий выше: «должна ли скорость зависеть
	     от гравитации»): отключает гравитацию для этого тела (летающие
	     монстры). В режиме полёта Evaluate не применяет gravityVector и не
	     делает шагов; delta строится из скорости и применяется через SlideMove.
	@param force [EN] True = fly (ignore gravity). [RU] True = полёт (игнорировать гравитацию).
	====================
	*/
							// whether velocity should be affected by gravity
	void					UseFlyMove( bool force );
	/*
	====================
	[EN] UseVelocityMove (original comment above: "do not use delta movement"):
	     when true, walking uses current.velocity to build movement for the step
	     (velocity * timeStep) instead of interpreting delta as the desired
	     displacement (in the normal mode delta sets velocity = delta /
	     timeStep). Useful when code drives the monster by velocity.
	[RU] UseVelocityMove (оригинальный комментарий выше: «не использовать
	     движение по delta»): когда true, при ходьбе перемещение строится из
	     current.velocity (velocity * timeStep), а не из delta как желаемого
	     смещения (в обычном режиме delta задаёт velocity = delta / timeStep).
	     Полезно, когда код управляет монстром через скорость.
	@param force [EN] True to move by velocity. [RU] True — двигаться по скорости.
	====================
	*/
							// don't use delta movement
	void					UseVelocityMove( bool force );
	/*
	====================
	[EN] GetSlideMoveEntity (original comment above: "get entity blocking the
	     move"): returns the last entity hit while sliding/stepping during the
	     last move, or NULL if nothing blocked the monster. Filled by SlideMove;
	     AI uses it to react to whatever is in the way.
	[RU] GetSlideMoveEntity (оригинальный комментарий выше: «получить сущность,
	     блокирующую движение»): возвращает последнюю сущность, задетую при
	     скольжении/шаге во время последнего движения, или NULL, если никто не
	     мешал. Заполняется SlideMove; AI использует её, чтобы реагировать на
	     препятствие.
	@return [EN] Blocking entity pointer or NULL. [RU] Указатель на блокирующую сущность или NULL.
	====================
	*/
							// get entity blocking the move
	idEntity *				GetSlideMoveEntity( void ) const;
	/*
	====================
	[EN] EnableImpact / DisableImpact (original comment above: "enable/disable
	     activation by impact"): toggle the noImpact flag, which controls
	     whether ApplyImpulse() from other objects may change the monster
	     velocity. EnableImpact clears noImpact (default); DisableImpact sets
	     it so impulses are ignored while the monster is animation-driven.
	[RU] EnableImpact / DisableImpact (оригинальный комментарий выше:
	     «включить/отключить активацию от удара»): переключают флаг noImpact,
	     который определяет, может ли ApplyImpulse() от других объектов менять
	     скорость монстра. EnableImpact сбрасывает noImpact (по умолчанию);
	     DisableImpact включает его, чтобы импульсы игнорировались, пока монстр
	     управляется анимацией.
	====================
	*/
							// enable/disable activation by impact
	/*
	====================
	[EN] EnableImpact: sets noImpact = false (impulses affect the monster again).
	[RU] EnableImpact: ставит noImpact = false (импульсы снова действуют на монстра).
	====================
	*/
	void					EnableImpact( void );
	/*
	====================
	[EN] DisableImpact: sets noImpact = true (ApplyImpulse calls are ignored).
	[RU] DisableImpact: ставит noImpact = true (вызовы ApplyImpulse игнорируются).
	====================
	*/
	void					DisableImpact( void );

	// [EN] The methods below override the generic idPhysics interface. The
	//      monster is kinematic: it has no forces, no angular velocity and no
	//      rigid-body inertia; most calls manipulate the "current" state.
	// [RU] Методы ниже переопределяют общий интерфейс idPhysics. Монстр
	//      кинематический: у него нет сил, угловой скорости и инерции твёрдого
	//      тела; большинство вызовов работают с состоянием current.
public:	// common physics interface
	/*
	====================
	[EN] Evaluate: advances the physics by timeStepMSec milliseconds, up to
	     game time endTimeMSec. Handles master binding, free flight/falling,
	     ground walking via StepMove or velocity move, gravity, clip relinking,
	     contact refresh, outside-world check and rest detection.
	[RU] Evaluate: продвигает физику на timeStepMSec миллисекунд, до игрового
	     времени endTimeMSec. Обрабатывает привязку к мастеру, полёт/падение,
	     ходьбу по земле через StepMove или движение по скорости, гравитацию,
	     перепривязку clip model, обновление контактов, проверку выхода за мир и
	     определение остановки.
	@param timeStepMSec [EN] Frame duration in milliseconds. [RU] Длительность кадра в миллисекундах.
	@param endTimeMSec [EN] Current game time at the end of the step, ms. [RU] Текущее игровое время на конец шага, мс.
	@return [EN] True if the origin changed (or the monster is bound to a
	             master), false otherwise. [RU] True, если позиция изменилась
	             (или монстр привязан к мастеру), иначе false.
	====================
	*/
	bool					Evaluate( int timeStepMSec, int endTimeMSec );
	/*
	====================
	[EN] UpdateTime: empty override in the original code — the monster keeps
	     no internal clock and simply uses gameLocal.time via GetTime().
	[RU] UpdateTime: пустой переопределённый метод в оригинале — у монстра нет
	     собственных часов, GetTime() просто возвращает gameLocal.time.
	@param endTimeMSec [EN] New game time, unused. [RU] Новое игровое время, не используется.
	====================
	*/
	void					UpdateTime( int endTimeMSec );
	/*
	====================
	[EN] GetTime: returns the current game time in milliseconds (gameLocal.time).
	[RU] GetTime: возвращает текущее игровое время в миллисекундах (gameLocal.time).
	@return [EN] Game time in ms. [RU] Игровое время в мс.
	====================
	*/
	int						GetTime( void ) const;

	/*
	====================
	[EN] GetImpactInfo: describes the monster as a point mass for collision
	     response: inverse mass = invMass, zero inverse inertia tensor, zero
	     center-of-mass offset, velocity = current.velocity. "info" must be
	     non-NULL. "id" and "point" are ignored in the original code.
	[RU] GetImpactInfo: описывает монстра как точечную массу для отклика на
	     столкновение: обратная масса = invMass, нулевой тензор обратной
	     инерции, нулевое смещение центра масс, скорость = current.velocity.
	     "info" должен быть не NULL. Параметры id и point в оригинале
	     игнорируются.
	@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
	@param point [EN] Contact point in world space, ignored. [RU] Точка контакта в мире, игнорируется.
	@param info [EN] Output impact parameters. [RU] Выходные параметры удара.
	====================
	*/
	void					GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const;
	/*
	====================
	[EN] ApplyImpulse: adds impulse / mass to the velocity (ignored when
	     noImpact is set) and wakes the monster. No torque/rotation is applied;
	     id and point are ignored.
	[RU] ApplyImpulse: добавляет impulse / mass к скорости (игнорируется, если
	     включён noImpact) и будит монстра. Момент/вращение не применяются;
	     id и point игнорируются.
	@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
	@param point [EN] Application point, ignored. [RU] Точка приложения, игнорируется.
	@param impulse [EN] Impulse vector (mass * velocity change). [RU] Вектор импульса (масса * изменение скорости).
	====================
	*/
	void					ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse );
	/*
	====================
	[EN] Activate: marks the monster as moving (atRest = -1) and schedules the
	     entity physics thinking thread (TH_PHYSICS) so it keeps being
	     evaluated.
	[RU] Activate: помечает монстра как движущегося (atRest = -1) и запускает
	     поток физики сущности (TH_PHYSICS), чтобы её продолжали пересчитывать.
	====================
	*/
	void					Activate( void );
	/*
	====================
	[EN] PutToRest: immediately stops the monster via Rest() (sets atRest to
	     the current game time, zeroes velocity, deactivates physics thinking).
	[RU] PutToRest: немедленно останавливает монстра через Rest() (ставит
	     atRest в текущее игровое время, обнуляет скорость, отключает физический
	     поток сущности).
	====================
	*/
	void					PutToRest( void );
	/*
	====================
	[EN] IsAtRest: true when atRest >= 0, i.e. the monster has been put to rest.
	[RU] IsAtRest: true, когда atRest >= 0, т.е. монстр остановлен.
	@return [EN] True if resting. [RU] True, если монстр в покое.
	====================
	*/
	bool					IsAtRest( void ) const;
	/*
	====================
	[EN] GetRestStartTime: returns atRest — either -1 (not resting) or the game
	     time in milliseconds when the monster stopped.
	[RU] GetRestStartTime: возвращает atRest — либо -1 (не в покое), либо
	     игровое время в миллисекундах, когда монстр остановился.
	@return [EN] Rest start time in ms, or -1. [RU] Время начала покоя в мс или -1.
	====================
	*/
	int						GetRestStartTime( void ) const;

	/*
	====================
	[EN] SaveState: copies current into saved. The engine calls this before a
	     tentative evaluation; saved is used by SetPushed() to measure how far
	     the monster was displaced and by RestoreState() to roll back.
	[RU] SaveState: копирует current в saved. Движок вызывает это перед
	     пробным пересчётом; saved используется SetPushed() для измерения
	     смещения монстра и RestoreState() для отката.
	====================
	*/
	void					SaveState( void );
	/*
	====================
	[EN] RestoreState: copies saved back into current, relinks the clip model
	     at the restored origin and refreshes ground contacts.
	[RU] RestoreState: копирует saved обратно в current, перепривязывает clip
	     model в восстановленной позиции и обновляет контакты с землёй.
	====================
	*/
	void					RestoreState( void );

	/*
	====================
	[EN] SetOrigin: teleports the monster. The new position is stored as
	     localOrigin; if bound to a master it is transformed into world space
	     for current.origin, otherwise current.origin = newOrigin. Relinks the
	     clip model and activates the monster. Original quirk: the clip model is
	     linked at newOrigin (local), not at the computed current.origin.
	[RU] SetOrigin: телепортирует монстра. Новая позиция сохраняется в
	     localOrigin; при привязке к мастеру она преобразуется в мировые
	     координаты для current.origin, иначе current.origin = newOrigin.
	     Перепривязывает clip model и активирует монстра. Особенность оригинала:
	     clip model привязывается в newOrigin (локальной позиции), а не в
	     вычисленном current.origin.
	@param newOrigin [EN] New origin in world units (local to master if bound).
	                 [RU] Новая позиция в мировых юнитах (локальная к мастеру при привязке).
	@param id [EN] Clip model id, ignored (only one model exists). [RU] Номер clip model, игнорируется (модель одна).
	====================
	*/
	void					SetOrigin( const idVec3 &newOrigin, int id = -1 );
	/*
	====================
	[EN] SetAxis: sets the orientation of the clip model by relinking it with
	     newAxis at its current origin, then activates the monster. The monster
	     state stores no axis of its own — orientation lives in clipModel.
	[RU] SetAxis: задаёт ориентацию clip model, перепривязывая её с newAxis в
	     текущей позиции, и активирует монстра. В состоянии монстра своей оси
	     нет — ориентация хранится в clipModel.
	@param newAxis [EN] New 3x3 orientation matrix. [RU] Новая матрица ориентации 3x3.
	@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
	====================
	*/
	void					SetAxis( const idMat3 &newAxis, int id = -1 );

	/*
	====================
	[EN] Translate: shifts the monster by a world-space vector: adds it to both
	     localOrigin and origin, relinks the clip model and activates. Original
	     behavior: adding a world-space vector to localOrigin is not transformed
	     through the master axis when the monster is bound.
	[RU] Translate: сдвигает монстра на вектор в мировых координатах: прибавляет
	     его и к localOrigin, и к origin, перепривязывает clip model и
	     активирует. Так в оригинале: при привязке к мастеру мировой вектор
	     прибавляется к localOrigin без преобразования осью мастера.
	@param translation [EN] Displacement in world units. [RU] Смещение в мировых юнитах.
	@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
	====================
	*/
	void					Translate( const idVec3 &translation, int id = -1 );
	/*
	====================
	[EN] Rotate: rotates the monster origin by the given rotation; if bound to
	     a master, recomputes localOrigin relative to the master, otherwise
	     localOrigin = origin. Relinks the clip model with its axis multiplied
	     by the rotation matrix and activates the monster.
	[RU] Rotate: поворачивает позицию монстра заданным вращением; при привязке к
	     мастеру пересчитывает localOrigin относительно мастера, иначе
	     localOrigin = origin. Перепривязывает clip model с осью, умноженной на
	     матрицу поворота, и активирует монстра.
	@param rotation [EN] Rotation to apply (axis, angle, origin). [RU] Применяемый поворот (ось, угол, центр).
	@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
	====================
	*/
	void					Rotate( const idRotation &rotation, int id = -1 );

	/*
	====================
	[EN] SetLinearVelocity: directly sets current.velocity (world units/sec)
	     and activates the monster. Does not change delta.
	[RU] SetLinearVelocity: напрямую задаёт current.velocity (мировые юниты/с)
	     и активирует монстра. Delta не изменяет.
	@param newLinearVelocity [EN] New velocity vector, units/sec. [RU] Новый вектор скорости, юниты/с.
	@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
	====================
	*/
	void					SetLinearVelocity( const idVec3 &newLinearVelocity, int id = 0 );

	/*
	====================
	[EN] GetLinearVelocity: returns current.velocity in world units per second.
	[RU] GetLinearVelocity: возвращает current.velocity в мировых юнитах в секунду.
	@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
	@return [EN] Const reference to current velocity. [RU] Const-ссылка на текущую скорость.
	====================
	*/
	const idVec3 &			GetLinearVelocity( int id = 0 ) const;

	/*
	====================
	[EN] SetPushed: called by the engine when another object pushes this
	     physics object. Adds the average displacement since SaveState(),
	     converted to units/sec using deltaTime, to current.pushVelocity.
	[RU] SetPushed: вызывается движком, когда другой объект толкает этот
	     физический объект. Добавляет среднее смещение со времени SaveState(),
	     переведённое в юниты/с через deltaTime, в current.pushVelocity.
	@param deltaTime [EN] Elapsed time in milliseconds since the saved state.
	                 [RU] Прошедшее время в миллисекундах с момента сохранённого состояния.
	====================
	*/
	void					SetPushed( int deltaTime );
	/*
	====================
	[EN] GetPushedLinearVelocity: returns current.pushVelocity (units/sec), the
	     velocity contributed by pushers during the last step.
	[RU] GetPushedLinearVelocity: возвращает current.pushVelocity (юниты/с) —
	     скорость, добавленную толкателями за последний шаг.
	@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
	@return [EN] Const reference to push velocity. [RU] Const-ссылка на скорость толчка.
	====================
	*/
	const idVec3 &			GetPushedLinearVelocity( const int id = 0 ) const;

	/*
	====================
	[EN] SetMaster: binds/unbinds the monster to a master entity.
	     - master != NULL and not yet bound: converts current.origin into the
	       master local space (localOrigin), remembers masterYaw, clears
	       contacts. If already bound, only clears contacts again.
	     - master == NULL and bound: unbinds and activates.
	     The orientated parameter is ignored: the original comment states "the
	     binding is never orientated", i.e. the monster is not rotated by the
	     master rotation, only moved by its position.
	[RU] SetMaster: привязывает/отвязывает монстра к сущности-мастеру.
	     - master != NULL и ещё не привязан: переводит current.origin в
	       локальное пространство мастера (localOrigin), запоминает masterYaw,
	       очищает контакты. Если уже привязан — только снова очищает контакты.
	     - master == NULL и привязан: отвязывает и активирует.
	     Параметр orientated игнорируется: оригинальный комментарий гласит
	     «привязка никогда не ориентируется», т.е. монстр не поворачивается
	     вместе с мастером, а только переносится по его позиции.
	@param master [EN] Master entity to follow, or NULL to unbind. [RU] Сущность-мастер, за которой следовать, или NULL для отвязки.
	@param orientated [EN] Ignored in the original implementation. [RU] Игнорируется в оригинальной реализации.
	====================
	*/
	void					SetMaster( idEntity *master, const bool orientated = true );

	/*
	====================
	[EN] WriteToSnapshot: writes the kinematic state into a network delta
	     message (idBitMsgDelta) for clients. Origin is sent as three absolute
	     floats, velocity as compressed floats (16 bits: 1 sign + 5 exponent +
	     10 mantissa), localOrigin as delta from origin, pushVelocity as delta
	     from zero, atRest as a 32-bit long and onGround as 1 bit.
	[RU] WriteToSnapshot: записывает кинематическое состояние в сетевое
	     дельта-сообщение (idBitMsgDelta) для клиентов. Origin передаётся тремя
	     абсолютными float, скорость — сжатыми float (16 бит: 1 знак + 5
	     экспоненты + 10 мантиссы), localOrigin — дельтой от origin,
	     pushVelocity — дельтой от нуля, atRest — 32-битным long, onGround —
	     1 битом.
	@param msg [EN] Output network message delta. [RU] Выходное сетевое дельта-сообщение.
	====================
	*/
	void					WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads the state written by WriteToSnapshot from a
	     network delta message (mirror of the write order and bit widths).
	[RU] ReadFromSnapshot: читает состояние, записанное WriteToSnapshot, из
	     сетевого дельта-сообщения (зеркально порядку записи и разрядности).
	@param msg [EN] Input network message delta. [RU] Входное сетевое дельта-сообщение.
	====================
	*/
	void					ReadFromSnapshot( const idBitMsgDelta &msg );

private:
	// monster physics state
	// [EN] current: live kinematic state (position, velocity, ground/rest
	//      flags) updated every Evaluate and restored from saved on rollback.
	// [RU] current: текущее кинематическое состояние (позиция, скорость, флаги
	//      земли/покоя), обновляется каждый Evaluate и восстанавливается из
	//      saved при откате.
	monsterPState_t			current;
	// [EN] saved: copy of current made by SaveState(); baseline for push
	//      velocity calculation and for RestoreState().
	// [RU] saved: копия current, сделанная SaveState(); база для расчёта
	//      скорости толчка и для RestoreState().
	monsterPState_t			saved;

	// properties
	// [EN] maxStepHeight: maximum step-up height in world units (default 18).
	//      Original comment: "maximum step height".
	// [RU] maxStepHeight: максимальная высота ступеньки в мировых юнитах (по
	//      умолчанию 18). Оригинальный комментарий: «максимальная высота
	//      ступеньки».
	float					maxStepHeight;		// maximum step height
	// [EN] minFloorCosine: minimal cosine between floor normal and up that is
	//      still walkable (default 0.7, about 45 degrees); smaller means steeper
	//      surfaces are rejected as ground. Original comment: "minimum cosine of
	//      floor angle".
	// [RU] minFloorCosine: минимальный косинус между нормалью пола и верхом, при
	//      котором пол ещё проходим (по умолчанию 0.7, около 45 градусов);
	//      меньше — крутые поверхности не считаются землёй. Оригинальный
	//      комментарий: «минимальный косинус угла пола».
	float					minFloorCosine;		// minimum cosine of floor angle
	// [EN] delta: desired displacement for the next Evaluate, in world units;
	//      set by SetDelta(), consumed and zeroed in Evaluate. Original
	//      comment: "delta for next move".
	// [RU] delta: желаемое смещение на следующий Evaluate в мировых юнитах;
	//      задаётся SetDelta(), используется и обнуляется в Evaluate.
	//      Оригинальный комментарий: «delta для следующего перемещения».
	idVec3					delta;				// delta for next move

	// [EN] forceDeltaMove: if true, apply the animation delta even while
	//      airborne/not on ground (see ForceDeltaMove).
	// [RU] forceDeltaMove: если true, применять анимационную delta даже в
	//      воздухе/вне земли (см. ForceDeltaMove).
	bool					forceDeltaMove;
	// [EN] fly: if true, the monster flies: gravity is not applied and
	//      StepMove is skipped (see UseFlyMove).
	// [RU] fly: если true, монстр летает: гравитация не применяется, StepMove
	//      пропускается (см. UseFlyMove).
	bool					fly;
	// [EN] useVelocityMove: if true, walking derives movement from velocity
	//      instead of using delta as displacement (see UseVelocityMove).
	// [RU] useVelocityMove: если true, при ходьбе движение берётся из скорости,
	//      а не из delta как смещения (см. UseVelocityMove).
	bool					useVelocityMove;
	// [EN] noImpact: if true, ApplyImpulse() ignores all impulses. Original
	//      comment: "if true do not activate when another object collides".
	// [RU] noImpact: если true, ApplyImpulse() игнорирует все импульсы.
	//      Оригинальный комментарий: «если true — не активироваться при
	//      столкновении с другим объектом».
	bool					noImpact;			// if true do not activate when another object collides

	// results of last evaluate
	// [EN] moveResult: outcome of the last Evaluate move (see
	//      monsterMoveResult_t); reset to MM_OK at the start of each Evaluate.
	// [RU] moveResult: результат последнего перемещения в Evaluate (см.
	//      monsterMoveResult_t); сбрасывается в MM_OK в начале каждого Evaluate.
	monsterMoveResult_t		moveResult;
	// [EN] blockingEntity: the last entity that blocked/slowed the last move,
	//      or NULL (returned by GetSlideMoveEntity). Raw pointer, not an
	//      idEntityPtr; cleared at the start of each Evaluate.
	// [RU] blockingEntity: последняя сущность, помешавшая/замедлившая последнее
	//      движение, или NULL (возвращается GetSlideMoveEntity). «Сырой»
	//      указатель, не idEntityPtr; очищается в начале каждого Evaluate.
	idEntity *				blockingEntity;

private:
	/*
	====================
	[EN] CheckGround: sweeps the clip model slightly down along gravity to find
	     the floor; sets state.onGround, groundEntityPtr, calls self->Collide
	     and pushes movable floor entities.
	[RU] CheckGround: слегка протягивает clip model вниз по гравитации, чтобы
	     найти пол; ставит state.onGround, groundEntityPtr, вызывает
	     self->Collide и толкает подвижные сущности-полы.
	@param state [EN] State to update (current in Evaluate).
	             [RU] Состояние для обновления (current в Evaluate).
	====================
	*/
	void					CheckGround( monsterPState_t &state );
	/*
	====================
	[EN] SlideMove: moves start along delta, sliding along up to 3 collision
	     planes; clips velocity too; sets blockingEntity.
	[RU] SlideMove: двигает start вдоль delta, скользя максимум по 3
	     плоскостям столкновений; подрезает и скорость; заполняет
	     blockingEntity.
	@param start [EN] In/out position, updated to the final position.
	             [RU] Входная/выходная позиция, обновляется до конечной.
	@param velocity [EN] In/out velocity, clipped by collisions.
	                [RU] Входная/выходная скорость, подрезаемая столкновениями.
	@param delta [EN] Desired displacement, world units.
	             [RU] Желаемое смещение, мировые юниты.
	@return [EN] MM_OK, MM_SLIDING or MM_BLOCKED.
	        [RU] MM_OK, MM_SLIDING или MM_BLOCKED.
	====================
	*/
	monsterMoveResult_t		SlideMove( idVec3 &start, idVec3 &velocity, const idVec3 &delta );
	/*
	====================
	[EN] StepMove: SlideMove plus stair stepping: tries moving without a step,
	     then up/sideways/down up to maxStepHeight, and picks the longer valid
	     path. Reports MM_STEPPED when a step was taken.
	[RU] StepMove: SlideMove со ступеньками: пробует движение без шага, затем
	     вверх/вбок/вниз в пределах maxStepHeight и выбирает более длинный
	     допустимый путь. Возвращает MM_STEPPED, если шаг был сделан.
	@param start [EN] In/out position, world units.
	             [RU] Входная/выходная позиция, мировые юниты.
	@param velocity [EN] In/out velocity, units/sec.
	                [RU] Входная/выходная скорость, юниты/с.
	@param delta [EN] Desired displacement, world units.
	             [RU] Желаемое смещение, мировые юниты.
	@return [EN] MM_OK, MM_SLIDING, MM_BLOCKED or MM_STEPPED.
	        [RU] MM_OK, MM_SLIDING, MM_BLOCKED или MM_STEPPED.
	====================
	*/
	monsterMoveResult_t		StepMove( idVec3 &start, idVec3 &velocity, const idVec3 &delta );
	/*
	====================
	[EN] Rest: puts the monster to sleep: atRest = gameLocal.time, zero
	     velocity, BecomeInactive(TH_PHYSICS).
	[RU] Rest: усыпляет монстра: atRest = gameLocal.time, обнуляет скорость,
	     BecomeInactive(TH_PHYSICS).
	====================
	*/
	void					Rest( void );
};

#endif /* !__PHYSICS_MONSTER_H__ */
