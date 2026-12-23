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

#ifndef __PHYSICS_RIGIDBODY_H__
#define __PHYSICS_RIGIDBODY_H__

/*
===============================================================================

	[EN] File overview: declares the data structures and the idPhysics_RigidBody
	class, an impulse-based rigid body simulation used for dynamic props such as
	crates, barrels and debris. A rigid body has a clip model (collision shape),
	mass, inertia tensor, linear/angular momentum and friction/bounciness
	settings. Each physics frame Evaluate() integrates motion and resolves
	collisions by applying impulses. The class implements the idPhysics interface
	and is usually owned by an idEntity (entity->GetPhysics()).

	[RU] Обзор файла: объявляет структуры данных и класс idPhysics_RigidBody —
	симуляцию твёрдого тела на импульсах для динамических объектов (ящики, бочки,
	обломки). У твёрдого тела есть клип-модель (форма столкновений), масса,
	тензор инерции, линейный/угловой импульс и настройки трения/упругости.
	Каждый физический кадр Evaluate() интегрирует движение и разрешает
	столкновения через импульсы. Класс реализует интерфейс idPhysics и обычно
	принадлежит сущности idEntity (entity->GetPhysics()).

===============================================================================
*/
/*
===================================================================================

	Rigid body physics

	Employs an impulse based dynamic simulation which is not very accurate but
	relatively fast and still reliable due to the continuous collision detection.

===================================================================================
*/

/*
====================
[EN] Original header comment: impulse-based dynamic simulation that is not very
     accurate but relatively fast and reliable due to continuous collision
     detection.
[RU] Перевод исходного комментария: импульсная динамическая симуляция; не
     очень точная, но относительно быстрая и надёжная благодаря непрерывному
     обнаружению столкновений.

[EN] Network snapshot quantization constants for rigid body velocities (used by
     WriteToSnapshot/ReadFromSnapshot). Declared extern here, defined in
     Physics_RigidBody.cpp:
     - RB_VELOCITY_MAX: maximum encoded velocity, 16000 game units/sec;
     - RB_VELOCITY_TOTAL_BITS: total bits per velocity component (16);
     - RB_VELOCITY_EXPONENT_BITS: bits reserved for exponent (computed);
     - RB_VELOCITY_MANTISSA_BITS: remaining bits for mantissa.
     (RB_MOMENTUM_* and RB_FORCE_* quantization constants exist only in the .cpp.)
[RU] Константы квантования сетевых снапшотов для скоростей твёрдого тела
     (используются в WriteToSnapshot/ReadFromSnapshot). Объявлены здесь, а
     определены в Physics_RigidBody.cpp:
     - RB_VELOCITY_MAX: максимальная кодируемая скорость, 16000 юнитов/с;
     - RB_VELOCITY_TOTAL_BITS: всего бит на компоненту скорости (16);
     - RB_VELOCITY_EXPONENT_BITS: биты экспоненты (вычисляется);
     - RB_VELOCITY_MANTISSA_BITS: оставшиеся биты мантиссы.
     (Константы RB_MOMENTUM_* и RB_FORCE_* есть только в .cpp.)
====================
*/
extern const float	RB_VELOCITY_MAX;
extern const int	RB_VELOCITY_TOTAL_BITS;
extern const int	RB_VELOCITY_EXPONENT_BITS;
extern const int	RB_VELOCITY_MANTISSA_BITS;

/*
====================
[EN] rigidBodyIState_t: the minimal state advanced by the ODE integrator (idODE).
     It contains only position, orientation and momenta; forces are recomputed
     from these values by RigidBodyDerivatives(). This is the "state used for
     integration" stored in rigidBodyPState_t::i.
     NOTE: the struct tag is misspelled "rididBodyIState_s" in the original.
[RU] rigidBodyIState_t: минимальное состояние, которое продвигает
     ODE-интегратор (idODE). Содержит только позицию, ориентацию и моменты;
     силы пересчитываются из этих величин в RigidBodyDerivatives(). Это
     «состояние для интегрирования» внутри rigidBodyPState_t::i.
     Примечание: тег структуры в оригинале с опечаткой — "rididBodyIState_s".
====================
*/
typedef struct rididBodyIState_s {
	// [EN] position: world-space position of the trace model origin, in game units.
	// [RU] position: позиция начала trace-модели (упрощённой формы столкновений) в мировых координатах, в игровых юнитах.
	idVec3					position;					// position of trace model
	// [EN] orientation: 3x3 rotation matrix of the trace model in world space.
	// [RU] orientation: матрица поворота 3x3 trace-модели в мировом пространстве.
	idMat3					orientation;				// orientation of trace model
	// [EN] linearMomentum: translational momentum (mass * velocity) relative to
	//      the center of mass, in mass * units/sec.
	// [RU] linearMomentum: поступательный импульс (масса * скорость) относительно
	//      центра масс, в единицах масса * юниты/с.
	idVec3					linearMomentum;				// translational momentum relative to center of mass
	// [EN] angularMomentum: rotational momentum (inertia tensor * angular velocity)
	//      relative to the center of mass.
	// [RU] angularMomentum: момент импульса (тензор инерции * угловая скорость)
	//      относительно центра масс.
	idVec3					angularMomentum;			// rotational momentum relative to center of mass
} rigidBodyIState_t;

/*
====================
[EN] rigidBodyPState_t: full per-body physics state kept between frames
     (current/saved copies, plus a temporary "next" state during Evaluate).
     Alongside the integrator state it stores rest flags, parent/master
     attachment data and accumulated external force/torque for one step.
[RU] rigidBodyPState_t: полное физическое состояние тела, хранимое между
     кадрами (копии current/saved и временное состояние "next" в Evaluate).
     Кроме состояния интегратора хранит флаги покоя, привязку к master-сущности
     и накопленные внешние силу/момент на один шаг.
====================
*/
typedef struct rigidBodyPState_s {
	// [EN] atRest: -1 while the body is active/moving; otherwise game time in
	//      milliseconds when the body went to rest (simulation suspended).
	// [RU] atRest: -1 пока тело активно/движется; иначе игровое время в
	//      миллисекундах, когда тело успокоилось (симуляция приостановлена).
	int						atRest;						// set when simulation is suspended
	// [EN] lastTimeStep: duration of the last simulation step in seconds.
	// [RU] lastTimeStep: длительность последнего шага симуляции в секундах.
	float					lastTimeStep;				// length of last time step
	// [EN] localOrigin: body origin in the coordinate space of its master entity
	//      (or a copy of the world origin when there is no master).
	// [RU] localOrigin: начало тела в системе координат master-сущности (или копия
	//      мирового начала, когда master отсутствует).
	idVec3					localOrigin;				// origin relative to master
	// [EN] localAxis: body orientation relative to the master entity (or a copy
	//      of the world orientation when there is no master).
	// [RU] localAxis: ориентация тела относительно master-сущности (или копия
	//      мировой ориентации, когда master отсутствует).
	idMat3					localAxis;					// axis relative to master
	// [EN] pushVelocity: velocity imparted by a moving pusher/master (used by
	//      articulated figures); [0..2] linear, [3..5] angular.
	// [RU] pushVelocity: скорость, переданная движущимся толкателем/master
	//      (используется сочленёнными фигурами); [0..2] линейная, [3..5] угловая.
	idVec6					pushVelocity;				// push velocity
	// [EN] externalForce: sum of forces added with AddForce() for the current
	//      step, relative to the center of mass; cleared after each Evaluate().
	// [RU] externalForce: сумма сил, добавленных через AddForce() на текущий шаг,
	//      относительно центра масс; обнуляется после каждого Evaluate().
	idVec3					externalForce;				// external force relative to center of mass
	// [EN] externalTorque: sum of torques (r x F) generated by AddForce() for the
	//      current step; cleared after each Evaluate().
	// [RU] externalTorque: сумма моментов (r x F) от AddForce() на текущий шаг;
	//      обнуляется после каждого Evaluate().
	idVec3					externalTorque;				// external torque relative to center of mass
	// [EN] i: integration state (position, orientation, linear/angular momentum).
	// [RU] i: состояние интегрирования (позиция, ориентация, линейный/угловой импульс).
	rigidBodyIState_t		i;							// state used for integration
} rigidBodyPState_t;

/*
====================
[EN] idPhysics_RigidBody: concrete physics model for a single rigid body with
     one clip model. Inherits idPhysics_Base (contacts and pusher helpers).
     Lifecycle: created by an entity (or entity factory), SetClipModel() supplies
     the collision shape and mass properties; the game loop calls Evaluate()
     every frame; Save/Restore persist state; the entity owns and deletes it.
     Modders configure it through entity spawnargs/keyvalues such as "mass",
     "friction", "bouncyness" handled in game entities.
[RU] idPhysics_RigidBody: конкретная физическая модель одного твёрдого тела с
     одной клип-моделью. Наследует idPhysics_Base (контакты и помощники
     толкателя). Жизненный цикл: создаётся сущностью (или фабрикой сущностей),
     SetClipModel() задаёт форму столкновений и массовые свойства; игровой цикл
     вызывает Evaluate() каждый кадр; Save/Restore сохраняют состояние; сущность
     владеет объектом и удаляет его. Моддеры настраивают его через spawnargs
     (ключ-значение) сущностей вроде "mass", "friction", "bouncyness".
====================
*/
class idPhysics_RigidBody : public idPhysics_Base {

public:

	// [EN] Registers idPhysics_RigidBody with the Doom 3 class/reflection system
	//      (macro unchanged).
	// [RU] Регистрирует idPhysics_RigidBody в системе классов/рефлексии Doom 3
	//      (макрос не изменён).
	CLASS_PROTOTYPE( idPhysics_RigidBody );

	/*
	====================
	[EN] Constructor: sets safe defaults (solid clip mask, bouncyness 0.6,
	     friction 0.6/0.6/0, mass 1), zeroes state, creates an Euler ODE
	     integrator. The clip model must be supplied later via SetClipModel().
	[RU] Конструктор: задаёт безопасные значения по умолчанию (маска clipMask
	     MASK_SOLID, упругость 0.6, трение 0.6/0.6/0, масса 1), обнуляет
	     состояние, создаёт ODE-интегратор Эйлера. Клип-модель передаётся позже
	     через SetClipModel().
	====================
	*/
							idPhysics_RigidBody( void );
	/*
	====================
	[EN] Destructor: deletes the owned clip model and the ODE integrator.
	[RU] Деструктор: удаляет принадлежащую клип-модель и ODE-интегратор.
	====================
	*/
							~idPhysics_RigidBody( void );

	/*
	====================
	[EN] Save: serializes the whole rigid body state and properties into a
	     savegame.
	[RU] Save: записывает всё состояние и свойства твёрдого тела в сохранение.
	@param savefile [EN] Savegame writer provided by the engine. [RU] Объект записи сохранения.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads back the data written by Save() from a savegame.
	[RU] Restore: читает данные, записанные Save(), из сохранения.
	@param savefile [EN] Savegame reader provided by the engine. [RU] Объект чтения сохранения.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	// [EN] Original comment: "initialisation" (configuration helpers below).
	// [RU] Перевод исходного комментария: «инициализация» (настройки ниже).
							// initialisation
	/*
	====================
	[EN] SetFriction: sets translational, rotational and contact friction
	     coefficients. Each value must be in [0, 1]; if any is out of range the
	     call is silently ignored.
	[RU] SetFriction: задаёт коэффициенты поступательного, вращательного и
	     контактного трения. Каждое значение должно быть в [0, 1]; если хоть одно
	     вне диапазона, вызов молча игнорируется.
	@param linear [EN] Linear (air/velocity) damping coefficient 0..1. [RU] Коэффициент линейного демпфирования 0..1.
	@param angular [EN] Angular (rotational) damping coefficient 0..1. [RU] Коэффициент углового демпфирования 0..1.
	@param contact [EN] Friction coefficient against touching surfaces 0..1. [RU] Коэффициент трения о поверхности 0..1.
	====================
	*/
	void					SetFriction( const float linear, const float angular, const float contact );
	/*
	====================
	[EN] SetBouncyness: sets restitution (0 = no bounce, 1 = perfectly elastic).
	     Out-of-range values are ignored (original uses the spelling "bouncyness").
	[RU] SetBouncyness: задаёт упругость (0 — без отскока, 1 — абсолютно упругий).
	     Значения вне диапазона игнорируются (в оригинале написание "bouncyness").
	@param b [EN] Bounciness in [0, 1]. [RU] Упругость в диапазоне [0, 1].
	====================
	*/
	void					SetBouncyness( const float b );
	// [EN] Original comment: "same as above but drop to the floor first".
	// [RU] Перевод исходного комментария: «то же самое, но сначала уронить на пол».
							// same as above but drop to the floor first
	/*
	====================
	[EN] DropToFloor: requests that on the next Evaluate() the body is moved
	     straight down onto the floor and put to rest (used during map spawn).
	[RU] DropToFloor: просит в следующем Evaluate() опустить тело строго вниз на
	     пол и успокоить (используется при спавне на карте).
	====================
	*/
	void					DropToFloor( void );
	// [EN] Original comment: "no contact determination and contact friction".
	// [RU] Перевод исходного комментария: «без определения контактов и контактного трения».
							// no contact determination and contact friction
	/*
	====================
	[EN] NoContact: disables contact detection and contact friction permanently
	     for this body (sets noContact = true).
	[RU] NoContact: навсегда отключает определение контактов и контактное трение
	     для этого тела (устанавливает noContact = true).
	====================
	*/
	void					NoContact( void );
	// [EN] Original comment: "enable/disable activation by impact".
	// [RU] Перевод исходного комментария: «включить/выключить активацию от удара».
							// enable/disable activation by impact
	/*
	====================
	[EN] EnableImpact: allows impulses/forces to affect and wake up the body
	     (noImpact = false, the default).
	[RU] EnableImpact: разрешает импульсам/силам влиять на тело и будить его
	     (noImpact = false, значение по умолчанию).
	====================
	*/
	void					EnableImpact( void );
	/*
	====================
	[EN] DisableImpact: makes the body ignore ApplyImpulse() and AddForce()
	     (noImpact = true); collisions still move it through impulses.
	[RU] DisableImpact: тело игнорирует ApplyImpulse() и AddForce()
	     (noImpact = true); столкновения всё ещё двигают его через импульсы.
	====================
	*/
	void					DisableImpact( void );

	// [EN] Original comment: common physics interface (methods overriding idPhysics).
	// [RU] Перевод исходного комментария: общий интерфейс физики (переопределения idPhysics).
public:	// common physics interface
	/*
	====================
	[EN] SetClipModel: assigns the collision shape (must be a trace model),
	     computes mass, center of mass and inertia tensor from its volume and
	     density, validates them, links the model into the clip world and
	     zeroes momentum. A rigid body supports only one clip model.
	[RU] SetClipModel: назначает форму столкновений (обязательно trace-модель),
	     вычисляет массу, центр масс и тензор инерции по объёму и плотности,
	     проверяет их, привязывает модель к клип-миру и обнуляет импульс.
	     Твёрдое тело поддерживает только одну клип-модель.
	@param model [EN] Clip model to use; ownership passes to this object (if freeOld). [RU] Клип-модель; владение переходит объекту (при freeOld).
	@param density [EN] Density used to derive mass properties (> 0). [RU] Плотность для расчёта массы (> 0).
	@param id [EN] Clip model index (ignored, always 0). [RU] Индекс клип-модели (игнорируется, всегда 0).
	@param freeOld [EN] If true, delete the previously owned clip model. [RU] Если true, удалить прежнюю клип-модель.
	====================
	*/
	void					SetClipModel( idClipModel *model, float density, int id = 0, bool freeOld = true );
	/*
	====================
	[EN] GetClipModel: returns the body's clip model (or NULL if not set yet).
	[RU] GetClipModel: возвращает клип-модель тела (или NULL, если ещё не задана).
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Pointer to the clip model. [RU] Указатель на клип-модель.
	====================
	*/
	idClipModel *			GetClipModel( int id = 0 ) const;
	/*
	====================
	[EN] GetNumClipModels: always returns 1 (a rigid body has exactly one clip model).
	[RU] GetNumClipModels: всегда возвращает 1 (у твёрдого тела ровно одна клип-модель).
	@return [EN] Always 1. [RU] Всегда 1.
	====================
	*/
	int						GetNumClipModels( void ) const;

	/*
	====================
	[EN] SetMass: changes the body mass and proportionally rescales the inertia
	     tensor so the mass distribution shape stays the same.
	[RU] SetMass: меняет массу тела и пропорционально масштабирует тензор
	     инерции, сохраняя форму распределения массы.
	@param mass [EN] New mass (> 0). [RU] Новая масса (> 0).
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	====================
	*/
	void					SetMass( float mass, int id = -1 );
	/*
	====================
	[EN] GetMass: returns the current body mass.
	[RU] GetMass: возвращает текущую массу тела.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Mass. [RU] Масса.
	====================
	*/
	float					GetMass( int id = -1 ) const;

	/*
	====================
	[EN] SetContents: sets the contents bitmask of the clip model (what kind of
	     material/volume the body represents for collision filtering).
	[RU] SetContents: задаёт битовую маску contents клип-модели (тип
	     материала/объёма тела для фильтрации столкновений).
	@param contents [EN] Contents bitmask (CONTENTS_* flags). [RU] Битовая маска contents (флаги CONTENTS_*).
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	====================
	*/
	void					SetContents( int contents, int id = -1 );
	/*
	====================
	[EN] GetContents: returns the contents bitmask of the clip model.
	[RU] GetContents: возвращает битовую маску contents клип-модели.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Contents bitmask. [RU] Битовая маска contents.
	====================
	*/
	int						GetContents( int id = -1 ) const;

	/*
	====================
	[EN] GetBounds: returns local-space bounds of the clip model.
	[RU] GetBounds: возвращает локальные границы клип-модели.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Local bounds. [RU] Локальные границы.
	====================
	*/
	const idBounds &		GetBounds( int id = -1 ) const;
	/*
	====================
	[EN] GetAbsBounds: returns world-space (absolute) bounds of the clip model.
	[RU] GetAbsBounds: возвращает мировые (абсолютные) границы клип-модели.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] World-space bounds. [RU] Мировые границы.
	====================
	*/
	const idBounds &		GetAbsBounds( int id = -1 ) const;

	/*
	====================
	[EN] Evaluate: advances the rigid body by one physics frame: integrates
	     motion, checks continuous collisions, applies impulses and contact
	     friction, updates rest state. Returns true if the body was evaluated.
	[RU] Evaluate: продвигает твёрдое тело на один физический кадр: интегрирует
	     движение, проверяет непрерывные столкновения, применяет импульсы и
	     контактное трение, обновляет состояние покоя. Возвращает true, если
	     тело обрабатывалось.
	@param timeStepMSec [EN] Frame duration in milliseconds. [RU] Длительность кадра в миллисекундах.
	@param endTimeMSec [EN] Current game time in milliseconds. [RU] Текущее игровое время в миллисекундах.
	@return [EN] True if simulation work was done. [RU] True, если симуляция выполнялась.
	====================
	*/
	bool					Evaluate( int timeStepMSec, int endTimeMSec );
	/*
	====================
	[EN] UpdateTime: no-op for the rigid body (it reads gameLocal.time directly).
	[RU] UpdateTime: пустая операция для твёрдого тела (оно читает gameLocal.time напрямую).
	@param endTimeMSec [EN] Current game time in milliseconds (unused). [RU] Текущее игровое время в мс (не используется).
	====================
	*/
	void					UpdateTime( int endTimeMSec );
	/*
	====================
	[EN] GetTime: returns the current game time in milliseconds.
	[RU] GetTime: возвращает текущее игровое время в миллисекундах.
	@return [EN] gameLocal.time in ms. [RU] gameLocal.time в мс.
	====================
	*/
	int						GetTime( void ) const;

	/*
	====================
	[EN] GetImpactInfo: fills impactInfo_t describing this body at a world point:
	     inverse mass, inverse world inertia tensor, vector from center of mass
	     and velocity of the body at that point.
	[RU] GetImpactInfo: заполняет impactInfo_t для этой точки мира: обратная
	     масса, обратный мировой тензор инерции, вектор от центра масс и скорость
	     тела в этой точке.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@param point [EN] World-space point of the potential impact. [RU] Мировая точка возможного удара.
	@param info [EN] Output structure filled with impact data. [RU] Выходная структура с данными удара.
	====================
	*/
	void					GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const;
	/*
	====================
	[EN] ApplyImpulse: adds a linear impulse at a world point, producing both
	     linear and angular momentum changes, and wakes the body. Ignored when
	     noImpact is set.
	[RU] ApplyImpulse: добавляет линейный импульс в мировой точке, изменяя
	     линейный и угловой момент, и будит тело. Игнорируется при noImpact.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@param point [EN] World-space point where the impulse is applied. [RU] Мировая точка приложения импульса.
	@param impulse [EN] Impulse vector (mass * units/sec). [RU] Вектор импульса (масса * юниты/с).
	====================
	*/
	void					ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse );
	/*
	====================
	[EN] AddForce: accumulates an external force applied at a world point for
	     the next Evaluate() step (also adds the resulting torque) and wakes
	     the body. Ignored when noImpact is set.
	[RU] AddForce: накапливает внешнюю силу в мировой точке на следующий шаг
	     Evaluate() (вместе с моментом силы) и будит тело. Игнорируется при noImpact.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@param point [EN] World-space point of application. [RU] Мировая точка приложения.
	@param force [EN] Force vector for one physics step. [RU] Вектор силы на один физический шаг.
	====================
	*/
	void					AddForce( const int id, const idVec3 &point, const idVec3 &force );
	/*
	====================
	[EN] Activate: wakes the body (atRest = -1) and tells the entity that the
	     physics thought channel is active again.
	[RU] Activate: будит тело (atRest = -1) и сообщает сущности, что канал
	     размышлений физики снова активен.
	====================
	*/
	void					Activate( void );
	/*
	====================
	[EN] PutToRest: immediately stops the body and marks it at rest until
	     something collides with or wakes it.
	[RU] PutToRest: немедленно останавливает тело и помечает его спящим, пока
	     что-нибудь не столкнётся с ним или не разбудит его.
	====================
	*/
	void					PutToRest( void );
	/*
	====================
	[EN] IsAtRest: true if the body is currently suspended (atRest >= 0).
	[RU] IsAtRest: true, если тело сейчас в покое (atRest >= 0).
	@return [EN] True when at rest. [RU] True, когда тело в покое.
	====================
	*/
	bool					IsAtRest( void ) const;
	/*
	====================
	[EN] GetRestStartTime: game time in milliseconds when the body came to rest,
	     or -1 if it is active.
	[RU] GetRestStartTime: игровое время в миллисекундах, когда тело успокоилось,
	     или -1, если оно активно.
	@return [EN] Rest start time in ms or -1. [RU] Время начала покоя в мс или -1.
	====================
	*/
	int						GetRestStartTime( void ) const;
	/*
	====================
	[EN] IsPushable: true when the body can be pushed by other objects
	     (!noImpact && !hasMaster).
	[RU] IsPushable: true, если тело можно толкать (!noImpact && !hasMaster).
	@return [EN] True if pushable. [RU] True, если тело можно толкать.
	====================
	*/
	bool					IsPushable( void ) const;

	/*
	====================
	[EN] SaveState: copies current state into saved (used before a physics frame
	     so SetPushed() can measure movement, and for state rollback).
	[RU] SaveState: копирует текущее состояние в saved (используется перед
	     физическим кадром, чтобы SetPushed() измерил перемещение, и для отката).
	====================
	*/
	void					SaveState( void );
	/*
	====================
	[EN] RestoreState: restores current from saved, relinks the clip model and
	     re-evaluates contacts.
	[RU] RestoreState: восстанавливает current из saved, перепривязывает
	     клип-модель и заново вычисляет контакты.
	====================
	*/
	void					RestoreState( void );

	/*
	====================
	[EN] SetOrigin: teleports the body to a new origin (world space, or master
	     space when attached to a master), relinks the clip model and activates it.
	[RU] SetOrigin: перемещает тело в новое начало (мировое, либо в системе
	     master при привязке), перепривязывает клип-модель и активирует тело.
	@param newOrigin [EN] New origin in world units. [RU] Новое начало в игровых юнитах.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	====================
	*/
	void					SetOrigin( const idVec3 &newOrigin, int id = -1 );
	/*
	====================
	[EN] SetAxis: sets the body orientation (world space, or relative to the
	     master when hasMaster && isOrientated), relinks the clip model and
	     activates the body.
	[RU] SetAxis: задаёт ориентацию тела (мировую или относительно master при
	     hasMaster && isOrientated), перепривязывает клип-модель и активирует тело.
	@param newAxis [EN] New 3x3 rotation matrix. [RU] Новая матрица поворота 3x3.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	====================
	*/
	void					SetAxis( const idMat3 &newAxis, int id = -1 );

	/*
	====================
	[EN] Translate: shifts the body by a world-space translation (applied to
	     both local and world origins), relinks the clip model and activates it.
	[RU] Translate: сдвигает тело на перевод в мировых координатах (добавляется
	     и к локальному, и к мировому началу), перепривязывает клип-модель и
	     активирует тело.
	@param translation [EN] Translation vector in world units. [RU] Вектор сдвига в игровых юнитах.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	====================
	*/
	void					Translate( const idVec3 &translation, int id = -1 );
	/*
	====================
	[EN] Rotate: rotates the body around an arbitrary axis/point, updates local
	     coordinates (converting through the master if present), relinks the
	     clip model and activates the body.
	[RU] Rotate: вращает тело вокруг произвольной оси/точки, обновляет локальные
	     координаты (через master, если он есть), перепривязывает клип-модель и
	     активирует тело.
	@param rotation [EN] Rotation (axis, angle, origin). [RU] Вращение (ось, угол, начало).
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	====================
	*/
	void					Rotate( const idRotation &rotation, int id = -1 );

	/*
	====================
	[EN] GetOrigin: returns the current world-space origin of the body.
	[RU] GetOrigin: возвращает текущее мировое начало тела.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Reference to the origin vector. [RU] Ссылка на вектор начала.
	====================
	*/
	const idVec3 &			GetOrigin( int id = 0 ) const;
	/*
	====================
	[EN] GetAxis: returns the current world-space orientation matrix of the body.
	[RU] GetAxis: возвращает текущую мировую матрицу ориентации тела.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Reference to the orientation matrix. [RU] Ссылка на матрицу ориентации.
	====================
	*/
	const idMat3 &			GetAxis( int id = 0 ) const;

	/*
	====================
	[EN] SetLinearVelocity: sets the linear velocity (converted to momentum:
	     velocity * mass) and activates the body.
	[RU] SetLinearVelocity: задаёт линейную скорость (переводится в импульс:
	     скорость * масса) и активирует тело.
	@param newLinearVelocity [EN] Velocity in units/sec. [RU] Скорость в юнитах/с.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	====================
	*/
	void					SetLinearVelocity( const idVec3 &newLinearVelocity, int id = 0 );
	/*
	====================
	[EN] SetAngularVelocity: sets the angular velocity (converted to angular
	     momentum via inertiaTensor) and activates the body.
	[RU] SetAngularVelocity: задаёт угловую скорость (переводится в момент
	     импульса через inertiaTensor) и активирует тело.
	@param newAngularVelocity [EN] Angular velocity in radians/sec. [RU] Угловая скорость в радианах/с.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	====================
	*/
	void					SetAngularVelocity( const idVec3 &newAngularVelocity, int id = 0 );

	/*
	====================
	[EN] GetLinearVelocity: returns linear velocity derived from momentum.
	[RU] GetLinearVelocity: возвращает линейную скорость из импульса.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Reference to a function-local static vector (overwritten by the next call). [RU] Ссылка на статический вектор функции (перезаписывается следующим вызовом).
	====================
	*/
	const idVec3 &			GetLinearVelocity( int id = 0 ) const;
	/*
	====================
	[EN] GetAngularVelocity: returns world-space angular velocity computed from
	     angular momentum and the world inverse inertia tensor.
	[RU] GetAngularVelocity: возвращает мировую угловую скорость из момента
	     импульса и мирового обратного тензора инерции.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Reference to a function-local static vector (overwritten by the next call). [RU] Ссылка на статический вектор функции (перезаписывается следующим вызовом).
	====================
	*/
	const idVec3 &			GetAngularVelocity( int id = 0 ) const;

	/*
	====================
	[EN] ClipTranslation: traces a translation of the clip model against the
	     world (or against another clip model) and fills results. Does not move
	     the body.
	[RU] ClipTranslation: трассирует перемещение клип-модели по миру (или
	     относительно другой клип-модели) и заполняет results. Тело не двигается.
	@param results [EN] Output trace result (fraction, endpos, normal, entity). [RU] Результат трассировки (fraction, endpos, normal, сущность).
	@param translation [EN] Desired translation vector. [RU] Желаемый вектор перемещения.
	@param model [EN] Optional other clip model; NULL means world clip world. [RU] Необязательная другая клип-модель; NULL — обычный клип-мир.
	====================
	*/
	void					ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const;
	/*
	====================
	[EN] ClipRotation: traces a rotation of the clip model against the world
	     (or another clip model) and fills results. Does not rotate the body.
	[RU] ClipRotation: трассирует вращение клип-модели по миру (или относительно
	     другой клип-модели) и заполняет results. Тело не вращается.
	@param results [EN] Output trace result. [RU] Результат трассировки.
	@param rotation [EN] Desired rotation. [RU] Желаемое вращение.
	@param model [EN] Optional other clip model; NULL means world clip world. [RU] Необязательная другая клип-модель; NULL — обычный клип-мир.
	====================
	*/
	void					ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const;
	/*
	====================
	[EN] ClipContents: returns contents at the clip model position against the
	     world or against another clip model.
	[RU] ClipContents: возвращает содержимое в позиции клип-модели по миру или
	     относительно другой клип-модели.
	@param model [EN] Optional other clip model; NULL checks world contents. [RU] Необязательная другая клип-модель; NULL — проверка по миру.
	@return [EN] Contents bitmask found at the model position. [RU] Найденная маска contents в позиции модели.
	====================
	*/
	int						ClipContents( const idClipModel *model ) const;

	/*
	====================
	[EN] DisableClip: disables the clip model so it is ignored by collision
	     detection (it stays linked but inactive).
	[RU] DisableClip: отключает клип-модель, чтобы она игнорировалась при
	     обнаружении столкновений (остаётся привязанной, но неактивной).
	====================
	*/
	void					DisableClip( void );
	/*
	====================
	[EN] EnableClip: re-enables a previously disabled clip model.
	[RU] EnableClip: снова включает ранее отключённую клип-модель.
	====================
	*/
	void					EnableClip( void );

	/*
	====================
	[EN] UnlinkClip: removes the clip model from the clip world (used while the
	     body is being teleported or simulated without collisions).
	[RU] UnlinkClip: убирает клип-модель из клип-мира (используется при
	     телепортации или симуляции без столкновений).
	====================
	*/
	void					UnlinkClip( void );
	/*
	====================
	[EN] LinkClip: (re)links the clip model into the clip world at the current
	     body origin and orientation.
	[RU] LinkClip: (пере)привязывает клип-модель к клип-миру в текущих начале
	     и ориентации тела.
	====================
	*/
	void					LinkClip( void );

	/*
	====================
	[EN] EvaluateContacts: gathers up to 10 contact points of the body against
	     the world using the current momentum/gravity direction, stores them in
	     the contacts list and notifies contacted entities.
	[RU] EvaluateContacts: собирает до 10 точек контакта тела с миром по
	     направлению импульса/гравитации, сохраняет их в списке contacts и
	     уведомляет затронутые сущности.
	@return [EN] True if at least one contact was found. [RU] True, если найден хотя бы один контакт.
	====================
	*/
	bool					EvaluateContacts( void );

	/*
	====================
	[EN] SetPushed: called by a pusher/articulated figure to record how fast the
	     body was moved between saved and current states (fills pushVelocity).
	[RU] SetPushed: вызывается толкателем/сочленённой фигурой, чтобы записать,
	     насколько быстро тело сдвинулось между saved и current (заполняет
	     pushVelocity).
	@param deltaTime [EN] Time over which the movement happened, in milliseconds. [RU] Время перемещения в миллисекундах.
	====================
	*/
	void					SetPushed( int deltaTime );
	/*
	====================
	[EN] GetPushedLinearVelocity: returns linear velocity imparted by a pusher.
	[RU] GetPushedLinearVelocity: возвращает линейную скорость, переданную толкателем.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Reference to linear push velocity. [RU] Ссылка на линейную скорость толчка.
	====================
	*/
	const idVec3 &			GetPushedLinearVelocity( const int id = 0 ) const;
	/*
	====================
	[EN] GetPushedAngularVelocity: returns angular velocity imparted by a pusher.
	[RU] GetPushedAngularVelocity: возвращает угловую скорость, переданную толкателем.
	@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
	@return [EN] Reference to angular push velocity. [RU] Ссылка на угловую скорость толчка.
	====================
	*/
	const idVec3 &			GetPushedAngularVelocity( const int id = 0 ) const;

	/*
	====================
	[EN] SetMaster: attaches the body to a master entity (its position follows
	     the master each frame) or detaches it when master is NULL. When
	     orientated is true the body also follows the master's rotation.
	[RU] SetMaster: прикрепляет тело к master-сущности (позиция следует за
	     master каждый кадр) или отсоединяет при master == NULL. При orientated
	     тело также следует повороту master.
	@param master [EN] Master entity, or NULL to detach. [RU] Master-сущность или NULL для отсоединения.
	@param orientated [EN] Whether to inherit orientation from the master. [RU] Наследовать ли ориентацию master.
	====================
	*/
	void					SetMaster( idEntity *master, const bool orientated );

	/*
	====================
	[EN] WriteToSnapshot: writes the dynamic state (rest time, position,
	     orientation quaternion, momenta, local origin/axis, push velocity,
	     forces) into a network delta snapshot message for client prediction.
	[RU] WriteToSnapshot: пишет динамическое состояние (время покоя, позицию,
	     кватернион ориентации, моменты, локальные начало/ось, скорость толчка,
	     силы) в сетевое дельта-сообщение снапшота для клиентского предсказания.
	@param msg [EN] Output bit message delta. [RU] Выходное битовое дельта-сообщение.
	====================
	*/
	void					WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads the state written by WriteToSnapshot and
	     relinks the clip model at the reconstructed position/orientation.
	[RU] ReadFromSnapshot: читает состояние, записанное WriteToSnapshot, и
	     перепривязывает клип-модель в восстановленных позиции/ориентации.
	@param msg [EN] Input bit message delta. [RU] Входное битовое дельта-сообщение.
	====================
	*/
	void					ReadFromSnapshot( const idBitMsgDelta &msg );

private:
	// [EN] Original comment: state of the rigid body.
	// [RU] Перевод исходного комментария: состояние твёрдого тела.
	// state of the rigid body
	// [EN] current: live simulation state used every frame.
	// [RU] current: текущее состояние симуляции, используемое каждый кадр.
	rigidBodyPState_t		current;
	// [EN] saved: copy of the state at SaveState() (for rollback and push velocity).
	// [RU] saved: копия состояния на момент SaveState() (для отката и скорости толчка).
	rigidBodyPState_t		saved;

	// [EN] Original comment: rigid body properties.
	// [RU] Перевод исходного комментария: свойства твёрдого тела.
	// rigid body properties
	// [EN] linearFriction: damping coefficient applied to linear momentum each step (0..1).
	// [RU] linearFriction: коэффициент демпфирования линейного импульса за шаг (0..1).
	float					linearFriction;				// translational friction
	// [EN] angularFriction: damping coefficient applied to angular momentum each step (0..1).
	// [RU] angularFriction: коэффициент демпфирования углового импульса за шаг (0..1).
	float					angularFriction;			// rotational friction
	// [EN] contactFriction: friction strength applied at contact points (0..1).
	// [RU] contactFriction: сила трения в точках контакта (0..1).
	float					contactFriction;			// friction with contact surfaces
	// [EN] bouncyness: restitution coefficient used in collision impulses (0..1).
	// [RU] bouncyness: коэффициент восстановления при столкновениях (0..1).
	float					bouncyness;					// bouncyness
	// [EN] clipModel: owned collision shape (trace model) used for all traces.
	// [RU] clipModel: принадлежащая телу форма столкновений (trace-модель) для всех трассировок.
	idClipModel *			clipModel;					// clip model used for collision detection

	// [EN] Original comment: derived properties (computed from clip model and density).
	// [RU] Перевод исходного комментария: производные свойства (вычисляются из клип-модели и плотности).
	// derived properties
	// [EN] mass: body mass in arbitrary mass units (from volume * density).
	// [RU] mass: масса тела в условных единицах массы (объём * плотность).
	float					mass;						// mass of body
	// [EN] inverseMass: 1 / mass, used to convert momentum to velocity.
	// [RU] inverseMass: 1 / mass, используется для перевода импульса в скорость.
	float					inverseMass;				// 1 / mass
	// [EN] centerOfMass: center of mass in the local space of the trace model.
	// [RU] centerOfMass: центр масс в локальном пространстве trace-модели.
	idVec3					centerOfMass;				// center of mass of trace model
	// [EN] inertiaTensor: local inertia tensor describing how mass is distributed.
	// [RU] inertiaTensor: локальный тензор инерции, описывающий распределение массы.
	idMat3					inertiaTensor;				// mass distribution
	// [EN] inverseInertiaTensor: inverse inertia tensor (scaled by 1/6 in original).
	// [RU] inverseInertiaTensor: обратный тензор инерции (в оригинале умножен на 1/6).
	idMat3					inverseInertiaTensor;		// inverse inertia tensor

	// [EN] integrator: ODE solver (Euler by default) used to integrate the state.
	// [RU] integrator: решатель ОДУ (по умолчанию Эйлера) для интегрирования состояния.
	idODE *					integrator;					// integrator
	// [EN] dropToFloor: pending request to drop to floor and rest on next Evaluate().
	// [RU] dropToFloor: отложенный запрос уронить на пол и успокоить в следующем Evaluate().
	bool					dropToFloor;				// true if dropping to the floor and putting to rest
	// [EN] testSolid: one-shot flag to check whether the body starts inside solid.
	// [RU] testSolid: одноразовый флаг проверки, не стартует ли тело внутри solid-геометрии.
	bool					testSolid;					// true if testing for solid when dropping to the floor
	// [EN] noImpact: if true, ApplyImpulse()/AddForce() are ignored.
	// [RU] noImpact: если true, ApplyImpulse()/AddForce() игнорируются.
	bool					noImpact;					// if true do not activate when another object collides
	// [EN] noContact: if true, contacts and contact friction are skipped.
	// [RU] noContact: если true, контакты и контактное трение пропускаются.
	bool					noContact;					// if true do not determine contacts and no contact friction

	// [EN] Original comment: master (attachment to another entity).
	// [RU] Перевод исходного комментария: master (привязка к другой сущности).
	// master
	// [EN] hasMaster: true when the body follows a master entity.
	// [RU] hasMaster: true, когда тело следует за master-сущностью.
	bool					hasMaster;
	// [EN] isOrientated: true when the body also inherits the master's rotation.
	// [RU] isOrientated: true, когда тело наследует и поворот master.
	bool					isOrientated;

	// [EN] Private implementation helpers below (see Physics_RigidBody.cpp).
	// [RU] Ниже приватные вспомогательные методы (см. Physics_RigidBody.cpp).
private:
	/*
	====================
	[EN] RigidBodyDerivatives: friend callback used by the ODE integrator to
	     compute state derivatives (velocities, force, torque) for a given state.
	[RU] RigidBodyDerivatives: дружественный callback для ODE-интегратора,
	     вычисляет производные состояния (скорости, силу, момент).
	@param t [EN] Integration time (unused). [RU] Время интегрирования (не используется).
	@param clientData [EN] Pointer to the owning idPhysics_RigidBody. [RU] Указатель на владеющий idPhysics_RigidBody.
	@param state [EN] Input state array laid out as rigidBodyIState_t. [RU] Входной массив состояния в раскладке rigidBodyIState_t.
	@param derivatives [EN] Output derivative array. [RU] Выходной массив производных.
	====================
	*/
	friend void				RigidBodyDerivatives( const float t, const void *clientData, const float *state, float *derivatives );
	/*
	====================
	[EN] Integrate: computes next state from current using the ODE integrator,
	     applying gravity and converting between trace-model origin and center
	     of mass frames.
	[RU] Integrate: вычисляет следующее состояние из текущего через
	     ODE-интегратор, применяет гравитацию и пересчитывает между началом
	     trace-модели и центром масс.
	@param deltaTime [EN] Step duration in seconds. [RU] Длительность шага в секундах.
	@param next [EN] Output state filled with the integrated result. [RU] Выходное состояние с результатом интегрирования.
	====================
	*/
	void					Integrate( const float deltaTime, rigidBodyPState_t &next );
	/*
	====================
	[EN] CheckForCollisions: performs a continuous motion trace from current to
	     next state; on hit, rewinds next to the impact moment and returns true.
	[RU] CheckForCollisions: трассирует непрерывное движение из current в next;
	     при попадании откатывает next к моменту удара и возвращает true.
	@param deltaTime [EN] Step duration in seconds (unused). [RU] Длительность шага в секундах (не используется).
	@param next [EN] Predicted next state; modified on collision. [RU] Предсказанное следующее состояние; меняется при столкновении.
	@param collision [EN] Output trace result at impact. [RU] Выходной результат трассировки в момент удара.
	@return [EN] True if a collision occurred. [RU] True, если произошло столкновение.
	====================
	*/
	bool					CheckForCollisions( const float deltaTime, rigidBodyPState_t &next, trace_t &collision );
	/*
	====================
	[EN] CollisionImpulse: computes and applies the collision impulse at the
	     impact point (including bounciness and the other entity's mass), then
	     calls self->Collide() for game-side reaction.
	[RU] CollisionImpulse: вычисляет и применяет импульс столкновения в точке
	     удара (с учётом упругости и массы другой сущности), затем вызывает
	     self->Collide() для игровой реакции.
	@param collision [EN] Trace result of the collision. [RU] Результат трассировки столкновения.
	@param impulse [EN] Output impulse vector applied to this body. [RU] Выходной вектор импульса, применённый к телу.
	@return [EN] Result of self->Collide() (true if the entity wants to come to rest). [RU] Результат self->Collide() (true, если сущность хочет остановиться).
	====================
	*/
	bool					CollisionImpulse( const trace_t &collision, idVec3 &impulse );
	/*
	====================
	[EN] ContactFriction: applies approximate friction (and inward normal)
	     impulses at each contact point. Handles contacts independently.
	[RU] ContactFriction: применяет приблизительное трение (и нормальный импульс)
	     в каждой точке контакта. Контакты обрабатываются независимо.
	@param deltaTime [EN] Step duration in seconds (unused in body). [RU] Длительность шага в секундах (в теле не используется).
	====================
	*/
	void					ContactFriction( float deltaTime );
	/*
	====================
	[EN] DropToFloorAndRest: moves the body down onto the floor, verifies it is
	     at rest and suspends it; warns on invalid setups.
	[RU] DropToFloorAndRest: опускает тело на пол, проверяет, что оно в покое,
	     и усыпляет его; предупреждает при некорректной настройке.
	====================
	*/
	void					DropToFloorAndRest( void );
	/*
	====================
	[EN] TestIfAtRest: heuristic test whether the body can be put to sleep
	     (needs >= 3 contacts, stable support polygon, low linear/angular speed).
	[RU] TestIfAtRest: эвристическая проверка, можно ли усыпить тело
	     (нужно >= 3 контакта, устойчивый многоугольник опоры, малые скорости).
	@return [EN] True if considered at rest. [RU] True, если тело считается в покое.
	====================
	*/
	bool					TestIfAtRest( void ) const;
	/*
	====================
	[EN] Rest: puts the body to rest at gameLocal.time, zeroes momenta and marks
	     the entity's physics thought channel inactive.
	[RU] Rest: усыпляет тело на gameLocal.time, обнуляет моменты и помечает
	     канал размышлений физики сущности неактивным.
	====================
	*/
	void					Rest( void );
	/*
	====================
	[EN] DebugDraw: draws debug visualization controlled by rb_show* cvars
	     (collision model, mass, inertia tensor, velocity vectors).
	[RU] DebugDraw: рисует отладочную визуализацию по cvar-флагам rb_show*
	     (модель столкновений, масса, тензор инерции, векторы скорости).
	====================
	*/
	void					DebugDraw( void );
};

#endif /* !__PHYSICS_RIGIDBODY_H__ */
