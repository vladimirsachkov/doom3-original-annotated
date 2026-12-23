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

	[EN] File overview: implementation of idPhysics_RigidBody, the impulse-based
	rigid body simulator. A physics frame works like this: (1) Integrate() moves
	the body using an ODE integrator (Euler by default) and gravity, (2)
	CheckForCollisions() traces the motion for continuous collision detection,
	(3) CollisionImpulse() applies an impulse at the impact point, (4)
	EvaluateContacts() finds touching surfaces and ContactFriction() adds
	friction/normal impulses, (5) TestIfAtRest() decides when to suspend the
	body. Terminology: clip model — collision shape (here a trace model built
	from planes); trace — swept collision query through the clip world; cvar —
	console variable (rb_showBodies etc.); savegame — serialized game state;
	snapshot — compact network state for client prediction; master — entity
	the body is attached to; ODE — ordinary differential equation (here the
	state integration of position/orientation/momentum).

	[RU] Обзор файла: реализация idPhysics_RigidBody — импульсного симулятора
	твёрдого тела. Физический кадр устроен так: (1) Integrate() двигает тело
	через ODE-интегратор (по умолчанию Эйлера) и гравитацию, (2)
	CheckForCollisions() трассирует движение для непрерывного обнаружения
	столкновений, (3) CollisionImpulse() применяет импульс в точке удара, (4)
	EvaluateContacts() ищет соприкасающиеся поверхности, а ContactFriction()
	добавляет трение/нормальные импульсы, (5) TestIfAtRest() решает, когда
	усыпить тело. Термины: клип-модель — форма столкновений (здесь trace-модель
	из плоскостей); трассировка (trace) — заметающий запрос столкновений по
	клип-миру; cvar — консольная переменная (rb_showBodies и т.п.); savegame —
	сохранённое состояние игры; снапшот — компактное сетевое состояние для
	клиентского предсказания; master — сущность, к которой привязано тело; ODE —
	обыкновенное дифференциальное уравнение (интегрирование состояния
	позиции/ориентации/момента).

===============================================================================
*/
#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

// [EN] Registers idPhysics_RigidBody as a subclass of idPhysics_Base in the Doom 3
//      class system (macros unchanged).
// [RU] Регистрирует idPhysics_RigidBody как наследника idPhysics_Base в системе
//      классов Doom 3 (макросы не изменены).
CLASS_DECLARATION( idPhysics_Base, idPhysics_RigidBody )
END_CLASS

/*
====================
[EN] STOP_SPEED: speed threshold (10 units/sec, also used in momentum/impulse
     math and angular velocity checks) below which the body may be considered
     stopped and a minimum collision impulse is generated.
[RU] STOP_SPEED: порог скорости (10 юнитов/с; также используется в импульсах и
     проверках угловой скорости), ниже которого тело может считаться
     остановившимся и создаётся минимальный импульс столкновения.
====================
*/
const float STOP_SPEED		= 10.0f;


/*
====================
[EN] RB_TIMINGS: debug timing switch. It is force-disabled (#undef) here in the
     original, so all #ifdef RB_TIMINGS blocks below are dead code unless the
     #undef is removed.
[RU] RB_TIMINGS: отладочный переключатель замеров времени. В оригинале он
     принудительно отключён (#undef), поэтому все блоки #ifdef RB_TIMINGS ниже —
     мёртвый код, пока не убрать #undef.
====================
*/
#undef RB_TIMINGS

// [EN] RB_TIMINGS block: debug counters/timers for profiling rigid bodies.
// [RU] Блок RB_TIMINGS: отладочные счётчики/таймеры для профилирования твёрдых тел.
#ifdef RB_TIMINGS
// [EN] lastTimerReset: game time (ms) when timers/counters were last reset;
//      numRigidBodies: number of rigid bodies evaluated in the current interval;
//      timer_total: per-body total Evaluate time; timer_collision: collision time.
// [RU] lastTimerReset: игровое время (мс) последнего сброса таймеров/счётчиков;
//      numRigidBodies: число обработанных твёрдых тел за интервал;
//      timer_total: общее время Evaluate тела; timer_collision: время коллизий.
static int lastTimerReset = 0;
static int numRigidBodies = 0;
static idTimer timer_total, timer_collision;
#endif


/*
================
RigidBodyDerivatives
================
*/
/*
====================
[EN] RigidBodyDerivatives: callback invoked by idODE to compute the time
     derivatives of the integration state (rigidBodyIState_t) for the Euler
     integrator. It rotates the inverse inertia tensor into world space, derives
     angular and linear velocities from momenta, and computes force/torque
     including friction damping and external force/torque. Note: it casts away
     const on clientData/state and relies on rigidBodyDerivatives_s matching the
     layout of rigidBodyIState_t.
[RU] RigidBodyDerivatives: callback, вызываемый idODE для вычисления
     производных состояния интегрирования (rigidBodyIState_t) по времени для
     интегратора Эйлера. Переводит обратный тензор инерции в мировые
     координаты, получает угловую и линейную скорости из моментов и вычисляет
     силу/момент с учётом трения и внешних силы/момента. Примечание: снимает
     const с clientData/state и полагается на то, что раскладка
     rigidBodyDerivatives_s совпадает с rigidBodyIState_t.
@param t [EN] Current integration time passed by the ODE solver (unused). [RU] Текущее время интегрирования от ODE-решателя (не используется).
@param clientData [EN] Pointer to the owning idPhysics_RigidBody (passed as "this"). [RU] Указатель на владеющий idPhysics_RigidBody (передан как "this").
@param state [EN] Input state array interpreted as rigidBodyIState_t. [RU] Входной массив состояния, трактуемый как rigidBodyIState_t.
@param derivatives [EN] Output array receiving derivatives (linearVelocity, angularMatrix, force, torque). [RU] Выходной массив производных (linearVelocity, angularMatrix, force, torque).
====================
*/
void RigidBodyDerivatives( const float t, const void *clientData, const float *state, float *derivatives ) {
	// [EN] p: the rigid body that owns this integration (clientData cast back).
	// [RU] p: твёрдое тело-владелец интегрирования (clientData, приведённый обратно).
	const idPhysics_RigidBody *p = (idPhysics_RigidBody *) clientData;
	// [EN] s: input state (position, orientation, linear/angular momentum).
	// [RU] s: входное состояние (позиция, ориентация, линейный/угловой импульс).
	rigidBodyIState_t *s = (rigidBodyIState_t *) state;
	// [EN] Original note: this local struct must keep the same binary layout as
	//      rigidBodyIState_t (4 vectors / matrix fields, all floats).
	// [RU] Перевод исходного примечания: локальная структура должна иметь ту же
	//      бинарную раскладку, что и rigidBodyIState_t (все поля — float).
	// NOTE: this struct should be build conform rigidBodyIState_t
	// [EN] rigidBodyDerivatives_s: view of the output float array as derivative
	//      fields; d aliases "derivatives".
	// [RU] rigidBodyDerivatives_s: представление выходного массива float как
	//      полей производных; d — псевдоним "derivatives".
	//      Fields / Поля: linearVelocity (d(position)/dt = v), angularMatrix
	//      (d(orientation)/dt = skew(w) * orientation), force (d(linearMomentum)/dt),
	//      torque (d(angularMomentum)/dt).
	struct rigidBodyDerivatives_s {
		// [EN] linearVelocity: derivative of position = linear velocity.
		// [RU] linearVelocity: производная позиции = линейная скорость.
		idVec3				linearVelocity;
		// [EN] angularMatrix: derivative of orientation matrix.
		// [RU] angularMatrix: производная матрицы ориентации.
		idMat3				angularMatrix;
		// [EN] force: derivative of linear momentum = net force.
		// [RU] force: производная линейного импульса = результирующая сила.
		idVec3				force;
		// [EN] torque: derivative of angular momentum = net torque.
		// [RU] torque: производная углового импульса = результирующий момент.
		idVec3				torque;
	} *d = (struct rigidBodyDerivatives_s *) derivatives;
	// [EN] angularVelocity: world-space angular velocity (rad/sec).
	// [RU] angularVelocity: угловая скорость в мировых координатах (рад/с).
	idVec3 angularVelocity;
	// [EN] inverseWorldInertiaTensor: inverse inertia tensor rotated into world space.
	// [RU] inverseWorldInertiaTensor: обратный тензор инерции, повёрнутый в мировой кадр.
	idMat3 inverseWorldInertiaTensor;

	inverseWorldInertiaTensor = s->orientation * p->inverseInertiaTensor * s->orientation.Transpose();
	angularVelocity = inverseWorldInertiaTensor * s->angularMomentum;
	// [EN] Original comment: "derivatives". Compute state derivatives:
	//      world inverse inertia = R * I^-1 * R^T; angular velocity w = I_world^-1 * L;
	//      linear velocity = L / m; orientation derivative = skew(w) * R;
	//      force = -linearFriction * L + externalForce;
	//      torque = -angularFriction * L_ang + externalTorque.
	// [RU] Перевод исходного комментария: «производные». Формулы:
	//      обратный тензор в мире = R * I^-1 * R^T; угловая скорость w = I_world^-1 * L;
	//      линейная скорость = L / m; производная ориентации = skew(w) * R;
	//      сила = -linearFriction * L + externalForce;
	//      момент = -angularFriction * L_ang + externalTorque.
	// derivatives
	d->linearVelocity = p->inverseMass * s->linearMomentum;
	d->angularMatrix = SkewSymmetric( angularVelocity ) * s->orientation;
	d->force = - p->linearFriction * s->linearMomentum + p->current.externalForce;
	d->torque = - p->angularFriction * s->angularMomentum + p->current.externalTorque;
}

/*
================
idPhysics_RigidBody::Integrate

  Calculate next state from the current state using an integrator.
================
*/
/*
====================
[EN] Integrate: advances the simulation state by one time step using the ODE
     integrator, then adds gravity impulse and carries the atRest flag.
     Trick: the integrator works around the center of mass, so the origin is
     temporarily shifted to the COM and the orientation is transposed to local
     axes before Evaluate(), then converted back afterwards.
[RU] Integrate: продвигает состояние симуляции на один шаг через
     ODE-интегратор, затем добавляет импульс гравитации и переносит флаг atRest.
     Приём: интегратор работает вокруг центра масс, поэтому начало временно
     сдвигается в ЦМ, а ориентация транспонируется в локальные оси перед
     Evaluate(), а затем переводится обратно.
[RU] Перевод исходного комментария: «Вычислить следующее состояние из
     текущего с помощью интегратора».
@param deltaTime [EN] Time step in seconds. [RU] Шаг времени в секундах.
@param next [EN] Output state; on entry its i.state contains the integrator's
            initial guess (usually a copy of current), and it is overwritten
            with the integrated result.
            [RU] Выходное состояние; на входе next.i содержит начальное
            приближение (обычно копия current) и перезаписывается результатом.
====================
*/
void idPhysics_RigidBody::Integrate( float deltaTime, rigidBodyPState_t &next ) {
	// [EN] position: temporary storage for the trace model origin (world space)
	//      while current.i.position is shifted to the center of mass.
	// [RU] position: временное хранение начала trace-модели (мир), пока
	//      current.i.position сдвинуто к центру масс.
	idVec3 position;

	// [EN] Save the real origin, then move the state origin to the center of mass:
	//      position += centerOfMass rotated into world space.
	// [RU] Запоминаем реальное начало и переносим начало состояния в центр масс:
	//      position += centerOfMass, повёрнутый в мировые координаты.
	position = current.i.position;
	current.i.position += centerOfMass * current.i.orientation;

	// [EN] Transpose orientation to get local->world vs world->local convention
	//      expected by the integrator; this converts world vectors to body axes.
	// [RU] Транспонируем ориентацию, чтобы получить соглашение локальные<->мировые
	//      оси, ожидаемое интегратором; это переводит мировые векторы в оси тела.
	current.i.orientation.TransposeSelf();

	integrator->Evaluate( (float *) &current.i, (float *) &next.i, 0, deltaTime );
	next.i.orientation.OrthoNormalizeSelf();

	// [EN] Original comment: "apply gravity". Add gravity impulse:
	//      linearMomentum += dt * gravityVector * mass (gravityVector points down).
	// [RU] Перевод исходного комментария: «применить гравитацию». Добавляем импульс
	//      гравитации: linearMomentum += dt * gravityVector * mass (gravityVector
	//      направлен вниз).
	// apply gravity
	next.i.linearMomentum += deltaTime * gravityVector * mass;

	// [EN] Convert both states' orientations back from local to world axes and
	//      convert the next origin back from the center of mass to the trace model.
	// [RU] Переводим ориентации обоих состояний обратно из локальных осей в мировые
	//      и возвращаем начало next из центра масс к началу trace-модели.
	current.i.orientation.TransposeSelf();
	next.i.orientation.TransposeSelf();

	current.i.position = position;
	next.i.position -= centerOfMass * next.i.orientation;

	next.atRest = current.atRest;
}

/*
================
idPhysics_RigidBody::CollisionImpulse

  Calculates the collision impulse using the velocity relative to the collision object.
  The current state should be set to the moment of impact.
================
*/
/*
====================
[EN] CollisionImpulse: resolves one collision by computing a normal impulse at
     the impact point. Uses the relative velocity of the two bodies, restitution
     (bouncyness), the effective mass (inverse mass + rotational terms of both
     bodies), adds the impulse to this body's linear/angular momentum and returns
     the result of self->Collide() so the entity can react (sound, damage, rest).
     The current state must already be set to the moment of impact.
[RU] CollisionImpulse: разрешает одно столкновение, вычисляя нормальный импульс
     в точке удара. Использует относительную скорость тел, упругость
     (bouncyness), эффективную массу (обратные массы + вращательные члены обоих
     тел), добавляет импульс в линейный/угловой момент этого тела и возвращает
     результат self->Collide(), чтобы сущность отреагировала (звук, урон, покой).
     Текущее состояние уже должно соответствовать моменту удара.
[RU] Перевод исходного комментария: «Вычисляет импульс столкновения по скорости
     относительно сталкивающегося объекта. Текущее состояние должно быть
     установлено на момент удара».
@param collision [EN] Trace result: contact point, normal, fraction and hit entity. [RU] Результат трассировки: точка, нормаль, доля пути и задетая сущность.
@param impulse [EN] Output impulse applied to this rigid body. [RU] Выходной импульс, применённый к этому телу.
@return [EN] True if self->Collide() asked to put the body to rest. [RU] True, если self->Collide() попросил усыпить тело.
====================
*/
bool idPhysics_RigidBody::CollisionImpulse( const trace_t &collision, idVec3 &impulse ) {
	// [EN] r: contact point relative to the center of mass; linearVelocity:
	//      velocity of the center of mass; angularVelocity: angular velocity;
	//      velocity: combined velocity of the contact point.
	// [RU] r: точка контакта относительно центра масс; linearVelocity: скорость
	//      центра масс; angularVelocity: угловая скорость; velocity: суммарная
	//      скорость точки контакта.
	idVec3 r, linearVelocity, angularVelocity, velocity;
	// [EN] inverseWorldInertiaTensor: inverse inertia tensor in world space.
	// [RU] inverseWorldInertiaTensor: обратный тензор инерции в мировых координатах.
	idMat3 inverseWorldInertiaTensor;
	// [EN] impulseNumerator: target normal velocity change (restitution);
	//      impulseDenominator: effective inverse mass along the normal;
	//      vel: relative velocity along the collision normal.
	// [RU] impulseNumerator: желаемое изменение нормальной скорости (упругость);
	//      impulseDenominator: эффективная обратная масса вдоль нормали;
	//      vel: относительная скорость вдоль нормали столкновения.
	float impulseNumerator, impulseDenominator, vel;
	// [EN] info: impact data (mass, inertia, velocity) of the other entity.
	// [RU] info: данные удара (масса, инерция, скорость) другой сущности.
	impactInfo_t info;
	// [EN] ent: the other entity hit by the collision.
	// [RU] ent: другая сущность, с которой произошло столкновение.
	idEntity *ent;

	// [EN] Original comment: "get info from other entity involved". Ask the hit
	//      entity for its mass/inertia/velocity at the contact point.
	// [RU] Перевод исходного комментария: «получить данные другой задействованной
	//      сущности». Запрашиваем у сущности массу/инерцию/скорость в точке контакта.
	// get info from other entity involved
	ent = gameLocal.entities[collision.c.entityNum];
	ent->GetImpactInfo( self, collision.c.id, collision.c.point, &info );

	// [EN] Original comment: "collision point relative to the body center of mass".
	//      r = hit point - world center of mass (position + rotated COM offset).
	// [RU] Перевод исходного комментария: «точка столкновения относительно центра
	//      масс тела». r = точка удара - мировой центр масс (позиция + повёрнутый
	//      центр масс).
	// collision point relative to the body center of mass
	r = collision.c.point - ( current.i.position + centerOfMass * current.i.orientation );
	// [EN] Original comment: "the velocity at the collision point". Velocity of
	//      this body at the contact point: v = v_lin + (w x r), where
	//      v_lin = momentum / mass and w = I_world^-1 * angularMomentum.
	// [RU] Перевод исходного комментария: «скорость в точке столкновения».
	//      Скорость этого тела в точке контакта: v = v_lin + (w x r), где
	//      v_lin = импульс / масса и w = I_world^-1 * angularMomentum.
	// the velocity at the collision point
	linearVelocity = inverseMass * current.i.linearMomentum;
	inverseWorldInertiaTensor = current.i.orientation.Transpose() * inverseInertiaTensor * current.i.orientation;
	angularVelocity = inverseWorldInertiaTensor * current.i.angularMomentum;
	velocity = linearVelocity + angularVelocity.Cross(r);
	// [EN] Original comment: "subtract velocity of other entity". Relative velocity.
	// [RU] Перевод исходного комментария: «вычесть скорость другой сущности».
	//      Получаем относительную скорость.
	// subtract velocity of other entity
	velocity -= info.velocity;

	// [EN] Original comment: "velocity in normal direction" (dot product with normal).
	// [RU] Перевод исходного комментария: «скорость в направлении нормали»
	//      (скалярное произведение с нормалью).
	// velocity in normal direction
	vel = velocity * collision.c.normal;

	// [EN] If approaching slower than STOP_SPEED, use STOP_SPEED as the numerator
	//      so even resting contacts get a minimum correcting impulse; otherwise use
	//      the restitution formula -(1 + bouncyness) * vel (vel is negative here).
	// [RU] Если сближение медленнее STOP_SPEED, берём STOP_SPEED как числитель,
	//      чтобы даже лежачие контакты получили минимальный корректирующий импульс;
	//      иначе используется формула упругости -(1 + bouncyness) * vel (vel < 0).
	if ( vel > -STOP_SPEED ) {
		impulseNumerator = STOP_SPEED;
	}
	else {
		impulseNumerator = -( 1.0f + bouncyness ) * vel;
	}
	// [EN] Effective inverse mass along the normal for this body:
	//      1/m + ((I_world^-1 * (r x n)) x r) . n.
	// [RU] Эффективная обратная масса вдоль нормали для этого тела:
	//      1/m + ((I_world^-1 * (r x n)) x r) . n.
	impulseDenominator = inverseMass + ( ( inverseWorldInertiaTensor * r.Cross( collision.c.normal ) ).Cross( r ) * collision.c.normal );
	// [EN] If the other entity is dynamic (non-zero inverse mass), add its
	//      effective inverse mass along the normal as well.
	// [RU] Если другая сущность динамическая (обратная масса != 0), добавляем и её
	//      эффективную обратную массу вдоль нормали.
	if ( info.invMass ) {
		impulseDenominator += info.invMass + ( ( info.invInertiaTensor * info.position.Cross( collision.c.normal ) ).Cross( info.position ) * collision.c.normal );
	}
	// [EN] Impulse = (desired normal velocity change / effective mass) * normal.
	// [RU] Импульс = (нужное изменение нормальной скорости / эффективная масса) * нормаль.
	impulse = (impulseNumerator / impulseDenominator) * collision.c.normal;

	// [EN] Original comment: "update linear and angular momentum with impulse".
	//      Linear: L += J; angular: L_ang += r x J.
	// [RU] Перевод исходного комментария: «обновить линейный и угловой момент
	//      импульсом». Линейный: L += J; угловой: L_ang += r x J.
	// update linear and angular momentum with impulse
	current.i.linearMomentum += impulse;
	current.i.angularMomentum += r.Cross(impulse);

	// [EN] Original comment: "if no movement at all don't blow up". When the
	//      collision is at fraction ~0 (already touching), damp momenta by 0.5 to
	//      avoid numerical explosion.
	// [RU] Перевод исходного комментария: «если движения нет, не взорваться».
	//      Когда столкновение при fraction ~0 (уже соприкасаемся), моменты
	//      умножаются на 0.5, чтобы избежать численного взрыва.
	// if no movement at all don't blow up
	if ( collision.fraction < 0.0001f ) {
		current.i.linearMomentum *= 0.5f;
		current.i.angularMomentum *= 0.5f;
	}

	// [EN] Original comment: "callback to self to let the entity know about the
	//      collision". Returns whatever idEntity::Collide() returns.
	// [RU] Перевод исходного комментария: «callback к self, чтобы сущность узнала
	//      о столкновении». Возвращает результат idEntity::Collide().
	// callback to self to let the entity know about the collision
	return self->Collide( collision, velocity );
}

/*
================
idPhysics_RigidBody::CheckForCollisions

  Check for collisions between the current and next state.
  If there is a collision the next state is set to the state at the moment of impact.
================
*/
/*
====================
[EN] CheckForCollisions: continuous collision detection between current and next
     states. Builds the relative rotation (next relative to current) and performs
     a combined translation+rotation motion trace of the clip model through the
     clip world. If it hits, next is rewound to the impact pose while momenta are
     kept from current, and true is returned. deltaTime is unused here (the trace
     is parameterized by fraction of the full motion).
[RU] CheckForCollisions: непрерывное обнаружение столкновений между current и
     next. Строит относительный поворот (next относительно current) и выполняет
     совместную трассировку перемещения+вращения клип-модели по клип-миру. При
     попадании next откатывается к позе удара, импульсы берутся из current, и
     возвращается true. deltaTime здесь не используется (трассировка идёт по доле
     всего движения).
[RU] Перевод исходного комментария: «Проверить столкновения между текущим и
     следующим состоянием. При столкновении следующее состояние становится
     состоянием на момент удара».
@param deltaTime [EN] Step duration in seconds (unused). [RU] Длительность шага в секундах (не используется).
@param next [EN] Predicted next state; overwritten with impact pose on hit. [RU] Предсказанное следующее состояние; при ударе перезаписывается позой удара.
@param collision [EN] Output trace result (impact point, normal, entity). [RU] Выходной результат трассировки (точка, нормаль, сущность).
@return [EN] True if a collision occurred. [RU] True, если столкновение произошло.
====================
*/
bool idPhysics_RigidBody::CheckForCollisions( const float deltaTime, rigidBodyPState_t &next, trace_t &collision ) {
// [EN] Disabled debug define (original): uncommenting it enables the extra
//      #ifdef TEST_COLLISION_DETECTION blocks that check for starting solid and
//      leave a debugger breakpoint variable ("bah") on unexpected solids.
// [RU] Отключённый отладочный define (оригинал): если раскомментировать,
//      включатся блоки #ifdef TEST_COLLISION_DETECTION, проверяющие старт в
//      solid-геометрии и оставляющие отладочную переменную "bah".
//#define TEST_COLLISION_DETECTION
	// [EN] axis: rotation matrix from current orientation to next orientation.
	// [RU] axis: матрица поворота от текущей ориентации к следующей.
	idMat3 axis;
	// [EN] rotation: relative rotation converted to axis/angle form.
	// [RU] rotation: относительный поворот в форме ось/угол.
	idRotation rotation;
	// [EN] collided: result flag returned by the function.
	// [RU] collided: результирующий флаг, возвращаемый функцией.
	bool collided = false;

#ifdef TEST_COLLISION_DETECTION
	// [EN] startsolid: debug flag, true if the body already starts inside solid.
	// [RU] startsolid: отладочный флаг — тело уже стартует внутри solid-геометрии.
	bool startsolid;
	if ( gameLocal.clip.Contents( current.i.position, clipModel, current.i.orientation, clipMask, self ) ) {
		startsolid = true;
	}
#endif

	// [EN] Relative rotation axis = current^T * next; convert to idRotation and
	//      rotate around the current body origin.
	// [RU] Относительный поворот axis = current^T * next; переводим в idRotation и
	//      вращаем вокруг текущего начала тела.
	TransposeMultiply( current.i.orientation, next.i.orientation, axis );
	rotation = axis.ToRotation();
	rotation.SetOrigin( current.i.position );

	// [EN] Original comment: "if there was a collision". Motion() traces a
	//      combined translation and rotation of the clip model using clipMask.
	// [RU] Перевод исходного комментария: «если было столкновение». Motion()
	//      трассирует совместное перемещение и вращение клип-модели с clipMask.
	// if there was a collision
	if ( gameLocal.clip.Motion( collision, current.i.position, next.i.position, rotation, clipModel, current.i.orientation, clipMask, self ) ) {
	// [EN] Original comment: "set the next state to the state at the moment of
	//      impact". Copy endpos/endAxis into next and reset its momenta to current
	//      values so the impulse is computed at the impact pose.
	// [RU] Перевод исходного комментария: «установить следующее состояние на
	//      момент удара». Копируем endpos/endAxis в next и сбрасываем моменты к
	//      текущим, чтобы импульс считался в позе удара.
		// set the next state to the state at the moment of impact
		next.i.position = collision.endpos;
		next.i.orientation = collision.endAxis;
		next.i.linearMomentum = current.i.linearMomentum;
		next.i.angularMomentum = current.i.angularMomentum;
		collided = true;
	}

// [EN] Debug-only block (disabled): verifies next state did not end in solid;
//      "int bah = 1;" is an original debugger breakpoint placeholder.
// [RU] Только отладочный блок (отключён): проверяет, что next не оказался в
//      solid; "int bah = 1;" — оригинальная заглушка для точки останова.
#ifdef TEST_COLLISION_DETECTION
	if ( gameLocal.clip.Contents( next.i.position, clipModel, next.i.orientation, clipMask, self ) ) {
		if ( !startsolid ) {
			// [EN] bah: unused debug variable (place a breakpoint here in a debugger).
			// [RU] bah: неиспользуемая отладочная переменная (точка останова здесь).
			int bah = 1;
		}
	}
#endif
	return collided;
}

/*
================
idPhysics_RigidBody::ContactFriction

  Does not solve friction for multiple simultaneous contacts but applies contact friction in isolation.
  Uses absolute velocity at the contact points instead of the velocity relative to the contact object.
================
*/
/*
====================
[EN] ContactFriction: applies an approximate friction impulse at every stored
     contact point, treating each contact in isolation (no coupled solver). Uses
     absolute velocity of the contact point (not relative to the surface) and
     also applies an inward normal impulse when the contact point moves into the
     surface. deltaTime is accepted but not used.
[RU] ContactFriction: применяет приблизительный импульс трения в каждой
     сохранённой точке контакта независимо (без совместного решателя). Использует
     абсолютную скорость точки контакта (не относительно поверхности) и добавляет
     нормальный импульс внутрь, когда точка контакта движется в поверхность.
     deltaTime принимается, но не используется.
[RU] Перевод исходного комментария: «Не решает трение для нескольких
     одновременных контактов, а применяет контактное трение изолированно.
     Использует абсолютную скорость в точках контакта вместо скорости
     относительно объекта контакта».
@param deltaTime [EN] Step duration in seconds (unused). [RU] Длительность шага в секундах (не используется).
====================
*/
void idPhysics_RigidBody::ContactFriction( float deltaTime ) {
	// [EN] i: loop index over contacts.
	// [RU] i: индекс цикла по контактам.
	int i;
	// [EN] magnitude: length of tangential velocity (sliding speed);
	//      impulseNumerator/impulseDenominator: terms of the impulse fraction.
	// [RU] magnitude: длина касательной скорости (скорость скольжения);
	//      impulseNumerator/impulseDenominator: числитель и знаменатель импульса.
	float magnitude, impulseNumerator, impulseDenominator;
	// [EN] inverseWorldInertiaTensor: inverse inertia tensor in world space.
	// [RU] inverseWorldInertiaTensor: обратный тензор инерции в мировых координатах.
	idMat3 inverseWorldInertiaTensor;
	// [EN] linearVelocity: velocity of center of mass; angularVelocity: angular velocity.
	// [RU] linearVelocity: скорость центра масс; angularVelocity: угловая скорость.
	idVec3 linearVelocity, angularVelocity;
	// [EN] massCenter: world center of mass; r: contact point relative to it;
	//      velocity: contact point velocity; normal: impulse direction (tangent
	//      then normal); impulse: computed impulse; normalVelocity: velocity
	//      along the contact normal.
	// [RU] massCenter: мировой центр масс; r: точка контакта относительно него;
	//      velocity: скорость точки контакта; normal: направление импульса
	//      (касательная, затем нормаль); impulse: вычисленный импульс;
	//      normalVelocity: скорость вдоль нормали контакта.
	idVec3 massCenter, r, velocity, normal, impulse, normalVelocity;

	// [EN] World inverse inertia = R^T * I^-1 * R; massCenter = origin + R * COM.
	// [RU] Мировой обратный тензор инерции = R^T * I^-1 * R; massCenter = начало + R * ЦМ.
	inverseWorldInertiaTensor = current.i.orientation.Transpose() * inverseInertiaTensor * current.i.orientation;

	massCenter = current.i.position + centerOfMass * current.i.orientation;

	for ( i = 0; i < contacts.Num(); i++ ) {

		r = contacts[i].point - massCenter;

		// [EN] Original comment: "calculate velocity at contact point":
		//      v = v_lin + w x r.
		// [RU] Перевод исходного комментария: «вычислить скорость в точке контакта»:
		//      v = v_lin + w x r.
		// calculate velocity at contact point
		linearVelocity = inverseMass * current.i.linearMomentum;
		angularVelocity = inverseWorldInertiaTensor * current.i.angularMomentum;
		velocity = linearVelocity + angularVelocity.Cross(r);

		// [EN] Original comment: "velocity along normal vector" (projection onto normal).
		// [RU] Перевод исходного комментария: «скорость вдоль вектора нормали»
		//      (проекция на нормаль).
		// velocity along normal vector
		normalVelocity = ( velocity * contacts[i].normal ) * contacts[i].normal;

		// [EN] Original comment: "calculate friction impulse". Tangent direction is
		//      -(velocity - normalVelocity); impulse magnitude = contactFriction * |v_t|,
		//      with the same effective mass denominator as a collision impulse.
		// [RU] Перевод исходного комментария: «вычислить импульс трения». Касательное
		//      направление = -(velocity - normalVelocity); величина = contactFriction *
		//      |v_t|, с тем же знаменателем эффективной массы, что и при ударе.
		// calculate friction impulse
		normal = -( velocity - normalVelocity );
		magnitude = normal.Normalize();
		impulseNumerator = contactFriction * magnitude;
		impulseDenominator = inverseMass + ( ( inverseWorldInertiaTensor * r.Cross( normal ) ).Cross( r ) * normal );
		impulse = (impulseNumerator / impulseDenominator) * normal;

		// [EN] Original comment: "apply friction impulse" (linear and angular momentum).
		// [RU] Перевод исходного комментария: «применить импульс трения» (к линейному
		//      и угловому моменту).
		// apply friction impulse
		current.i.linearMomentum += impulse;
		current.i.angularMomentum += r.Cross(impulse);

		// [EN] Original comment: "if moving towards the surface at the contact point".
		// [RU] Перевод исходного комментария: «если точка контакта движется к
		//      поверхности».
		// if moving towards the surface at the contact point
		if ( normalVelocity * contacts[i].normal < 0.0f ) {
			// [EN] Original comment: "calculate impulse". Normal impulse cancels the
			//      inward normal velocity (no restitution, other body ignored). Note:
			//      impulseNumerator is set from normal.Normalize(), i.e. the speed.
			// [RU] Перевод исходного комментария: «вычислить импульс». Нормальный
			//      импульс гасит входящую нормальную скорость (без упругости, другое
			//      тело не учитывается). Примечание: impulseNumerator = normal.Normalize(),
			//      то есть величина скорости.
			// calculate impulse
			normal = -normalVelocity;
			impulseNumerator = normal.Normalize();
			impulseDenominator = inverseMass + ( ( inverseWorldInertiaTensor * r.Cross( normal ) ).Cross( r ) * normal );
			impulse = (impulseNumerator / impulseDenominator) * normal;

			// [EN] Original comment: "apply impulse" (to linear and angular momentum).
			// [RU] Перевод исходного комментария: «применить импульс» (к линейному и
			//      угловому моменту).
			// apply impulse
			current.i.linearMomentum += impulse;
			current.i.angularMomentum += r.Cross( impulse );
		}
	}
}

/*
================
idPhysics_RigidBody::TestIfAtRest

  Returns true if the body is considered at rest.
  Does not catch all cases where the body is at rest but is generally good enough.
================
*/
/*
====================
[EN] TestIfAtRest: heuristic sleep test. The body is at rest when it already is
     asleep, or when it has at least 3 contacts whose convex hull (projected onto
     the plane orthogonal to gravity) surrounds the center of mass, the support
     plane is not too steep (average normal . gravityNormal <= -0.7), linear
     speed is below STOP_SPEED, vertical speed within +-2*STOP_SPEED and angular
     speed squared is compared with STOP_SPEED. Does not catch every resting
     case, but is good enough in practice.
[RU] TestIfAtRest: эвристический тест сна. Тело считается в покое, если оно уже
     спит, либо есть минимум 3 контакта, чей выпуклый многоугольник (в проекции на
     плоскость, ортогональную гравитации) охватывает центр масс, опорная
     плоскость не слишком крутая (средняя нормаль . gravityNormal <= -0.7),
     линейная скорость ниже STOP_SPEED, вертикальная в пределах +-2*STOP_SPEED,
     а квадрат угловой скорости сравнивается со STOP_SPEED. Ловит не все случаи
     покоя, но на практике достаточно.
[RU] Перевод исходного комментария: «Возвращает true, если тело считается
     покоящимся. Не ловит все случаи покоя, но в целом достаточно хорошо».
@return [EN] True if the body may be put to sleep. [RU] True, если тело можно усыпить.
====================
*/
bool idPhysics_RigidBody::TestIfAtRest( void ) const {
	// [EN] i: loop index over contacts.
	// [RU] i: индекс цикла по контактам.
	int i;
	// [EN] gv: linear velocity component along gravityNormal.
	// [RU] gv: составляющая линейной скорости вдоль gravityNormal.
	float gv;
	// [EN] v: linear velocity (then tangential part); av: angular velocity;
	//      normal: average contact normal; point: temporary projected point.
	// [RU] v: линейная скорость (затем касательная часть); av: угловая скорость;
	//      normal: средняя нормаль контактов; point: временная проекция точки.
	idVec3 v, av, normal, point;
	// [EN] inverseWorldInertiaTensor: world-space inverse inertia tensor.
	// [RU] inverseWorldInertiaTensor: мировой обратный тензор инерции.
	idMat3 inverseWorldInertiaTensor;
	// [EN] contactWinding: convex polygon (fixed-size winding) of projected
	//      contact points, used to test whether the COM is supported.
	// [RU] contactWinding: выпуклый многоугольник (winding фиксированного размера)
	//      из спроецированных точек контакта для проверки опоры центра масс.
	idFixedWinding contactWinding;

	// [EN] Already asleep: treat as at rest.
	// [RU] Уже спит: считаем покоящимся.
	if ( current.atRest >= 0 ) {
		return true;
	}

	// [EN] Original comment: "need at least 3 contact points to come to rest".
	// [RU] Перевод исходного комментария: «нужно минимум 3 точки контакта, чтобы
	//      прийти в покой».
	// need at least 3 contact points to come to rest
	if ( contacts.Num() < 3 ) {
		return false;
	}

	// [EN] Original comment: "get average contact plane normal".
	// [RU] Перевод исходного комментария: «получить среднюю нормаль плоскости контакта».
	// get average contact plane normal
	normal.Zero();
	for ( i = 0; i < contacts.Num(); i++ ) {
		normal += contacts[i].normal;
	}
	normal /= (float) contacts.Num();
	normal.Normalize();

	// [EN] Original comment: "if on a too steep surface". gravityNormal points
	//      down, so dot > -0.7 means the surface normal is too tilted from up
	//      (steeper than ~45 degrees) and the body would slide.
	// [RU] Перевод исходного комментария: «если на слишком крутой поверхности».
	//      gravityNormal направлен вниз, поэтому dot > -0.7 означает слишком
	//      сильный наклон нормали от вертикали (круче ~45 градусов) — тело скользит.
	// if on a too steep surface
	if ( (normal * gravityNormal) > -0.7f ) {
		return false;
	}

	// [EN] Original comment: "create bounds for contact points".
	// [RU] Перевод исходного комментария: «построить границы для точек контакта».
	// create bounds for contact points
	contactWinding.Clear();
	for ( i = 0; i < contacts.Num(); i++ ) {
		// [EN] Original comment: "project point onto plane through origin orthogonal
		//      to the gravity". AddToConvexHull builds the support polygon.
		// [RU] Перевод исходного комментария: «спроецировать точку на плоскость через
		//      начало, ортогональную гравитации». AddToConvexHull строит опорный
		//      многоугольник.
		// project point onto plane through origin orthogonal to the gravity
		point = contacts[i].point - (contacts[i].point * gravityNormal) * gravityNormal;
		contactWinding.AddToConvexHull( point, gravityNormal );
	}

	// [EN] Original comment: "need at least 3 contact points to come to rest"
	//      (checked again on the convex hull point count).
	// [RU] Перевод исходного комментария: «нужно минимум 3 точки контакта, чтобы
	//      прийти в покой» (повторная проверка по числу точек выпуклой оболочки).
	// need at least 3 contact points to come to rest
	if ( contactWinding.GetNumPoints() < 3 ) {
		return false;
	}

	// [EN] Original comment: "center of mass in world space" (projected onto the
	//      same plane as the contacts).
	// [RU] Перевод исходного комментария: «центр масс в мировых координатах»
	//      (спроецирован на ту же плоскость, что и контакты).
	// center of mass in world space
	point = current.i.position + centerOfMass * current.i.orientation;
	point -= (point * gravityNormal) * gravityNormal;

	// [EN] Original comment: "if the point is not inside the winding": COM is not
	//      supported by the contact polygon, so the body would tip over.
	// [RU] Перевод исходного комментария: «если точка не внутри многоугольника»:
	//      центр масс не опирается на многоугольник контактов — тело опрокинется.
	// if the point is not inside the winding
	if ( !contactWinding.PointInside( gravityNormal, point, 0 ) ) {
		return false;
	}

	// [EN] Original comment: "linear velocity of body".
	// [RU] Перевод исходного комментария: «линейная скорость тела».
	// linear velocity of body
	v = inverseMass * current.i.linearMomentum;
	// [EN] Original comment: "linear velocity in gravity direction".
	// [RU] Перевод исходного комментария: «линейная скорость в направлении гравитации».
	// linear velocity in gravity direction
	gv = v * gravityNormal;
	// [EN] Original comment: "linear velocity orthogonal to gravity direction".
	// [RU] Перевод исходного комментария: «линейная скорость, ортогональная направлению гравитации».
	// linear velocity orthogonal to gravity direction
	v -= gv * gravityNormal;

	// [EN] Original comment: "if too much velocity orthogonal to gravity direction".
	// [RU] Перевод исходного комментария: «если слишком большая скорость, ортогональная гравитации».
	// if too much velocity orthogonal to gravity direction
	if ( v.Length() > STOP_SPEED ) {
		return false;
	}
	// [EN] Original comment: "if too much velocity in gravity direction".
	// [RU] Перевод исходного комментария: «если слишком большая скорость в направлении гравитации».
	// if too much velocity in gravity direction
	if ( gv > 2.0f * STOP_SPEED || gv < -2.0f * STOP_SPEED ) {
		return false;
	}

	// [EN] Original comment: "calculate rotational velocity".
	// [RU] Перевод исходного комментария: «вычислить угловую скорость».
	// calculate rotational velocity
	inverseWorldInertiaTensor = current.i.orientation * inverseInertiaTensor * current.i.orientation.Transpose();
	av = inverseWorldInertiaTensor * current.i.angularMomentum;

	// [EN] Original comment: "if too much rotational velocity". Original quirk:
	//      compares av.LengthSqr() (squared angular speed) with STOP_SPEED (a
	//      linear speed threshold, 10.0), so the units do not match; behavior kept.
	// [RU] Перевод исходного комментария: «если слишком большая угловая скорость».
	//      Оригинальная особенность: av.LengthSqr() (квадрат угловой скорости)
	//      сравнивается со STOP_SPEED (линейный порог 10.0) — единицы не совпадают;
	//      поведение сохранено как в оригинале.
	// if too much rotational velocity
	if ( av.LengthSqr() > STOP_SPEED ) {
		return false;
	}

	return true;
}

/*
================
idPhysics_RigidBody::DropToFloorAndRest

  Drops the object straight down to the floor and verifies if the object is at rest on the floor.
================
*/
/*
====================
[EN] DropToFloorAndRest: drops the body straight down (up to 128 units along
     gravityNormal) to find the floor, relinks the clip model, and when it is
     already on the floor (trace fraction 0) verifies with contacts that it is at
     rest and puts it to sleep. On the first call testSolid is checked and a
     warning is printed if the body starts inside solid geometry (then it rests
     where it is). If the drop did not reach the floor in one try and the body
     is still inside the world, dropToFloor stays true so the next Evaluate()
     repeats the drop; this is original behavior.
[RU] DropToFloorAndRest: роняет тело строго вниз (до 128 юнитов вдоль
     gravityNormal), чтобы найти пол, перепривязывает клип-модель и, когда тело
     уже на полу (fraction == 0), проверяет контактами, что оно в покое, и
     усыпляет его. При первом вызове проверяется testSolid и выводится
     предупреждение, если тело стартует внутри solid-геометрии (тогда оно
     остаётся спать на месте). Если за одну попытку пол не достигнут и тело ещё в
     пределах мира, dropToFloor остаётся true, и следующий Evaluate() повторит
     сброс; это оригинальное поведение.
[RU] Перевод исходного комментария: «Роняет объект строго вниз на пол и
     проверяет, находится ли объект в покое на полу».
====================
*/
void idPhysics_RigidBody::DropToFloorAndRest( void ) {
	// [EN] down: target point 128 units below the current position along gravity.
	// [RU] down: целевая точка на 128 юнитов ниже текущей позиции вдоль гравитации.
	idVec3 down;
	// [EN] tr: trace result of the downward movement.
	// [RU] tr: результат трассировки движения вниз.
	trace_t tr;

	// [EN] One-shot solid check (only on first frame after DropToFloor()).
	// [RU] Одноразовая проверка на solid (только в первом кадре после DropToFloor()).
	if ( testSolid ) {

		testSolid = false;

		if ( gameLocal.clip.Contents( current.i.position, clipModel, current.i.orientation, clipMask, self ) ) {
			gameLocal.DWarning( "rigid body in solid for entity '%s' type '%s' at (%s)",
								self->name.c_str(), self->GetType()->classname, current.i.position.ToString(0) );
			Rest();
			dropToFloor = false;
			return;
		}
	}

	// [EN] Original comment: "put the body on the floor". Trace down along
	//      gravityNormal (which points down, so +128 moves downward), move the
	//      body to tr.endpos and relink the clip model.
	// [RU] Перевод исходного комментария: «положить тело на пол». Трассируем вниз
	//      вдоль gravityNormal (он направлен вниз, поэтому +128 — движение вниз),
	//      переносим тело в tr.endpos и перепривязываем клип-модель.
	// put the body on the floor
	down = current.i.position + gravityNormal * 128.0f;
	gameLocal.clip.Translation( tr, current.i.position, down, clipModel, current.i.orientation, clipMask, self );
	current.i.position = tr.endpos;
	clipModel->Link( gameLocal.clip, self, clipModel->GetId(), tr.endpos, current.i.orientation );

	// [EN] Original comment: "if on the floor already".
	// [RU] Перевод исходного комментария: «если уже на полу».
	// if on the floor already
	if ( tr.fraction == 0.0f ) {
		// [EN] Original comment: "test if we are really at rest". Evaluate contacts
		//      and warn if the heuristic says the body is not resting; Rest() is
		//      called regardless.
		// [RU] Перевод исходного комментария: «проверить, действительно ли мы в
		//      покое». Вычисляем контакты и предупреждаем, если эвристика говорит
		//      обратное; Rest() вызывается в любом случае.
		// test if we are really at rest
		EvaluateContacts();
		if ( !TestIfAtRest() ) {
			gameLocal.DWarning( "rigid body not at rest for entity '%s' type '%s' at (%s)",
								self->name.c_str(), self->GetType()->classname, current.i.position.ToString(0) );
		}
		Rest();
		dropToFloor = false;
	// [EN] The body fell out of the world bounds: warn, put it to rest and stop
	//      dropping. If fraction != 0 and still inside the world, dropToFloor stays
	//      true and the drop will be repeated next frame.
	// [RU] Тело вышло за границы мира: предупреждаем, усыпляем и прекращаем сброс.
	//      Если fraction != 0 и тело ещё в мире, dropToFloor остаётся true и сброс
	//      повторится в следующем кадре.
	} else if ( IsOutsideWorld() ) {
		gameLocal.Warning( "rigid body outside world bounds for entity '%s' type '%s' at (%s)",
							self->name.c_str(), self->GetType()->classname, current.i.position.ToString(0) );
		Rest();
		dropToFloor = false;
	}
}

/*
================
idPhysics_RigidBody::DebugDraw
================
*/
/*
====================
[EN] DebugDraw: debug visualization controlled by console variables (cvars):
     rb_showBodies (all rigid bodies), rb_showActive (only awake bodies),
     rb_showMass (mass text), rb_showInertia (inertia tensor text),
     rb_showVelocity (velocity vectors). Drawn in the local player's view.
[RU] DebugDraw: отладочная визуализация по консольным переменным (cvar):
     rb_showBodies (все твёрдые тела), rb_showActive (только бодрствующие),
     rb_showMass (текст массы), rb_showInertia (текст тензора инерции),
     rb_showVelocity (векторы скорости). Рисуется в виде локального игрока.
====================
*/
void idPhysics_RigidBody::DebugDraw( void ) {

	// [EN] Draw the collision model (clip model wireframe) if rb_showBodies is
	//      set, or rb_showActive is set and this body is awake (atRest < 0).
	// [RU] Рисуем модель столкновений (каркас клип-модели), если включён
	//      rb_showBodies или включён rb_showActive и тело бодрствует (atRest < 0).
	if ( rb_showBodies.GetBool() || ( rb_showActive.GetBool() && current.atRest < 0 ) ) {
		collisionModelManager->DrawModel( clipModel->Handle(), clipModel->GetOrigin(), clipModel->GetAxis(), vec3_origin, 0.0f );
	}

	// [EN] rb_showMass: draw the mass number formatted with va() above the body.
	// [RU] rb_showMass: рисуем число массы (формат va()) над телом.
	if ( rb_showMass.GetBool() ) {
		gameRenderWorld->DrawText( va( "\n%1.2f", mass ), current.i.position, 0.08f, colorCyan, gameLocal.GetLocalPlayer()->viewAngles.ToMat3(), 1 );
	}

	// [EN] rb_showInertia: draw the 3x3 inertia tensor rows as text.
	// [RU] rb_showInertia: рисуем строки тензора инерции 3x3 текстом.
	if ( rb_showInertia.GetBool() ) {
		// [EN] I: read-only alias (non-const reference in original) to inertiaTensor.
		// [RU] I: псевдоним (в оригинале неконстантная ссылка) на inertiaTensor.
		idMat3 &I = inertiaTensor;
		gameRenderWorld->DrawText( va( "\n\n\n( %.1f %.1f %.1f )\n( %.1f %.1f %.1f )\n( %.1f %.1f %.1f )",
									I[0].x, I[0].y, I[0].z,
									I[1].x, I[1].y, I[1].z,
									I[2].x, I[2].y, I[2].z ),
									current.i.position, 0.05f, colorCyan, gameLocal.GetLocalPlayer()->viewAngles.ToMat3(), 1 );
	}

	// [EN] rb_showVelocity: draw velocity (linear/angular) debug lines for the clip model.
	// [RU] rb_showVelocity: рисуем отладочные линии скорости (линейной/угловой) клип-модели.
	if ( rb_showVelocity.GetBool() ) {
		DrawVelocity( clipModel->GetId(), 0.1f, 4.0f );
	}
}

/*
================
idPhysics_RigidBody::idPhysics_RigidBody
================
*/
/*
====================
[EN] idPhysics_RigidBody constructor: initializes default rigid body properties
     (clip mask MASK_SOLID, bouncyness 0.6, friction 0.6/0.6/0.0), zeroes the
     current state, sets default mass/inertia (1.0 / identity) and creates the
     cheap Euler ODE integrator (idODE_Euler) wired to RigidBodyDerivatives.
     dropToFloor/testSolid/noContact already start false via memset; noImpact,
     hasMaster, isOrientated are set explicitly. No clip model exists yet.
[RU] Конструктор idPhysics_RigidBody: задаёт свойства твёрдого тела по умолчанию
     (clipMask MASK_SOLID, упругость 0.6, трение 0.6/0.6/0.0), обнуляет текущее
     состояние, ставит массу/инерцию по умолчанию (1.0 / единичная) и создаёт
     дешёвый ODE-интегратор Эйлера (idODE_Euler) с RigidBodyDerivatives.
     dropToFloor/testSolid/noContact уже false из-за memset; noImpact, hasMaster,
     isOrientated задаются явно. Клип-модели ещё нет.
====================
*/
idPhysics_RigidBody::idPhysics_RigidBody( void ) {

	// [EN] Original comment: "set default rigid body properties". SetClipMask,
	//      SetBouncyness(0.6) and SetFriction(0.6, 0.6, 0.0) set base behavior.
	// [RU] Перевод исходного комментария: «установить свойства твёрдого тела по
	//      умолчанию». SetClipMask, SetBouncyness(0.6) и SetFriction(0.6, 0.6, 0.0)
	//      задают базовое поведение.
	// set default rigid body properties
	SetClipMask( MASK_SOLID );
	SetBouncyness( 0.6f );
	SetFriction( 0.6f, 0.6f, 0.0f );
	clipModel = NULL;

	// [EN] Zero the whole current state, then set sensible defaults: awake
	//      (atRest = -1) and a 1/60 s nominal time step (USERCMD_MSEC is the
	//      usercmd frame duration in milliseconds).
	// [RU] Обнуляем всё состояние current, затем разумные значения по умолчанию:
	//      бодрствует (atRest = -1) и номинальный шаг 1/60 с (USERCMD_MSEC —
	//      длительность кадра usercmd в миллисекундах).
	memset( &current, 0, sizeof( current ) );

	current.atRest = -1;
	current.lastTimeStep = USERCMD_MSEC;

	current.i.position.Zero();
	current.i.orientation.Identity();

	current.i.linearMomentum.Zero();
	current.i.angularMomentum.Zero();

	saved = current;

	// [EN] Default mass properties: mass 1, identity inertia, COM at origin.
	// [RU] Массовые свойства по умолчанию: масса 1, единичный тензор инерции,
	//      центр масс в начале координат.
	mass = 1.0f;
	inverseMass = 1.0f;
	centerOfMass.Zero();
	inertiaTensor.Identity();
	inverseInertiaTensor.Identity();

	// [EN] Original comment: "use the least expensive euler integrator". Create
	//      idODE_Euler with the number of floats in rigidBodyIState_t (16), the
	//      derivative callback and this pointer as clientData.
	// [RU] Перевод исходного комментария: «использовать самый дешёвый интегратор
	//      Эйлера». Создаём idODE_Euler с числом float в rigidBodyIState_t (16),
	//      callback производных и this как clientData.
	// use the least expensive euler integrator
	integrator = new idODE_Euler( sizeof(rigidBodyIState_t) / sizeof(float), RigidBodyDerivatives, this );

	// [EN] Runtime flags: not dropping, impacts enabled, contact detection enabled.
	// [RU] Рабочие флаги: не роняем, удары разрешены, определение контактов включено.
	dropToFloor = false;
	noImpact = false;
	noContact = false;

	// [EN] Master attachment flags: not attached and not inheriting rotation.
	// [RU] Флаги привязки к master: не привязано и не наследует поворот.
	hasMaster = false;
	isOrientated = false;

#ifdef RB_TIMINGS
	lastTimerReset = 0;
#endif
}

/*
================
idPhysics_RigidBody::~idPhysics_RigidBody
================
*/
/*
====================
[EN] Destructor: frees the owned clip model (if any) and deletes the ODE
     integrator. Contacts are managed by idPhysics_Base and are not deleted here.
[RU] Деструктор: освобождает принадлежащую клип-модель (если есть) и удаляет
     ODE-интегратор. Контакты управляются idPhysics_Base и здесь не удаляются.
====================
*/
idPhysics_RigidBody::~idPhysics_RigidBody( void ) {
	if ( clipModel ) {
		delete clipModel;
		clipModel = NULL;
	}
	delete integrator;
}

/*
================
idPhysics_RigidBody_SavePState
================
*/
/*
====================
[EN] idPhysics_RigidBody_SavePState: helper that writes every field of a
     rigidBodyPState_t to the savegame in a fixed order (must match
     idPhysics_RigidBody_RestorePState).
[RU] idPhysics_RigidBody_SavePState: помощник, записывающий все поля
     rigidBodyPState_t в сохранение в фиксированном порядке (должен совпадать с
     idPhysics_RigidBody_RestorePState).
@param savefile [EN] Savegame writer. [RU] Объект записи сохранения.
@param state [EN] State structure to serialize. [RU] Сериализуемая структура состояния.
====================
*/
void idPhysics_RigidBody_SavePState( idSaveGame *savefile, const rigidBodyPState_t &state ) {
	savefile->WriteInt( state.atRest );
	savefile->WriteFloat( state.lastTimeStep );
	savefile->WriteVec3( state.localOrigin );
	savefile->WriteMat3( state.localAxis );
	savefile->WriteVec6( state.pushVelocity );
	savefile->WriteVec3( state.externalForce );
	savefile->WriteVec3( state.externalTorque );

	savefile->WriteVec3( state.i.position );
	savefile->WriteMat3( state.i.orientation );
	savefile->WriteVec3( state.i.linearMomentum );
	savefile->WriteVec3( state.i.angularMomentum );
}

/*
================
idPhysics_RigidBody_RestorePState
================
*/
/*
====================
[EN] idPhysics_RigidBody_RestorePState: helper that reads a rigidBodyPState_t
     written by idPhysics_RigidBody_SavePState.
[RU] idPhysics_RigidBody_RestorePState: помощник, читающий rigidBodyPState_t,
     записанную idPhysics_RigidBody_SavePState.
@param savefile [EN] Savegame reader. [RU] Объект чтения сохранения.
@param state [EN] State structure to fill. [RU] Заполняемая структура состояния.
====================
*/
void idPhysics_RigidBody_RestorePState( idRestoreGame *savefile, rigidBodyPState_t &state ) {
	savefile->ReadInt( state.atRest );
	savefile->ReadFloat( state.lastTimeStep );
	savefile->ReadVec3( state.localOrigin );
	savefile->ReadMat3( state.localAxis );
	savefile->ReadVec6( state.pushVelocity );
	savefile->ReadVec3( state.externalForce );
	savefile->ReadVec3( state.externalTorque );

	savefile->ReadVec3( state.i.position );
	savefile->ReadMat3( state.i.orientation );
	savefile->ReadVec3( state.i.linearMomentum );
	savefile->ReadVec3( state.i.angularMomentum );
}

/*
================
idPhysics_RigidBody::Save
================
*/
/*
====================
[EN] Save: writes current and saved p-states, friction/bounciness, clip model,
     mass properties and flags into the savegame. The ODE integrator object is
     not serialized (it is recreated in the constructor).
[RU] Save: записывает в сохранение состояния current и saved, трение/упругость,
     клип-модель, массовые свойства и флаги. Объект ODE-интегратора не
     сериализуется (создаётся заново в конструкторе).
@param savefile [EN] Savegame writer. [RU] Объект записи сохранения.
====================
*/
void idPhysics_RigidBody::Save( idSaveGame *savefile ) const {

	idPhysics_RigidBody_SavePState( savefile, current );
	idPhysics_RigidBody_SavePState( savefile, saved );

	savefile->WriteFloat( linearFriction );
	savefile->WriteFloat( angularFriction );
	savefile->WriteFloat( contactFriction );
	savefile->WriteFloat( bouncyness );
	savefile->WriteClipModel( clipModel );

	savefile->WriteFloat( mass );
	savefile->WriteFloat( inverseMass );
	savefile->WriteVec3( centerOfMass );
	savefile->WriteMat3( inertiaTensor );
	savefile->WriteMat3( inverseInertiaTensor );

	savefile->WriteBool( dropToFloor );
	savefile->WriteBool( testSolid );
	savefile->WriteBool( noImpact );
	savefile->WriteBool( noContact );

	savefile->WriteBool( hasMaster );
	savefile->WriteBool( isOrientated );
}

/*
================
idPhysics_RigidBody::Restore
================
*/
/*
====================
[EN] Restore: reads back everything written by Save() in the same order.
     Note: clipModel is restored via ReadClipModel; the caller must have
     relinked it if needed (the original relies on the clip model pointer).
[RU] Restore: читает всё, что записано Save(), в том же порядке.
     Примечание: clipModel восстанавливается через ReadClipModel; при
     необходимости вызывающий должен перепривязать её (оригинал полагается на
     указатель клип-модели).
@param savefile [EN] Savegame reader. [RU] Объект чтения сохранения.
====================
*/
void idPhysics_RigidBody::Restore( idRestoreGame *savefile ) {

	idPhysics_RigidBody_RestorePState( savefile, current );
	idPhysics_RigidBody_RestorePState( savefile, saved );

	savefile->ReadFloat( linearFriction );
	savefile->ReadFloat( angularFriction );
	savefile->ReadFloat( contactFriction );
	savefile->ReadFloat( bouncyness );
	savefile->ReadClipModel( clipModel );

	savefile->ReadFloat( mass );
	savefile->ReadFloat( inverseMass );
	savefile->ReadVec3( centerOfMass );
	savefile->ReadMat3( inertiaTensor );
	savefile->ReadMat3( inverseInertiaTensor );

	savefile->ReadBool( dropToFloor );
	savefile->ReadBool( testSolid );
	savefile->ReadBool( noImpact );
	savefile->ReadBool( noContact );

	savefile->ReadBool( hasMaster );
	savefile->ReadBool( isOrientated );
}

/*
================
idPhysics_RigidBody::SetClipModel
================
*/
/*
====================
[EN] MAX_INERTIA_SCALE: maximum allowed ratio between inertia tensor diagonal
     axes (10.0). If a trace model is extremely elongated/flat so one axis
     exceeds the others by more than this factor, SetClipModel() clamps the
     larger axes.
[RU] MAX_INERTIA_SCALE: максимально допустимое отношение диагональных осей
     тензора инерции (10.0). Если trace-модель сильно вытянута/плоская и одна ось
     превышает другие сильнее этого множителя, SetClipModel() ограничивает
     большие оси.
====================
*/
#define MAX_INERTIA_SCALE		10.0f

/*
====================
[EN] SetClipModel: assigns the collision model (asserts it is a non-NULL trace
     model and density > 0), optionally frees the old one, links the new model,
     derives mass/centerOfMass/inertiaTensor from its volume and density, falls
     back to defaults on invalid mass, clamps unbalanced inertia tensors, then
     computes inverseMass and inverseInertiaTensor (original applies a magic
     factor 1/6 to the inverse inertia tensor) and zeroes momentum. The id
     parameter is ignored because a rigid body has only one clip model.
[RU] SetClipModel: назначает модель столкновений (проверяет, что это не NULL
     trace-модель и density > 0), при необходимости удаляет старую, привязывает
     новую, вычисляет mass/centerOfMass/inertiaTensor по объёму и плотности,
     откатывается к значениям по умолчанию при некорректной массе, ограничивает
     несбалансированный тензор инерции, затем считает inverseMass и
     inverseInertiaTensor (в оригинале обратный тензор инерции умножается на
     магический коэффициент 1/6) и обнуляет импульс. Параметр id игнорируется,
     т.к. у твёрдого тела одна клип-модель.
@param model [EN] New clip model (must be a trace model); ownership transfers to this object. [RU] Новая клип-модель (обязательно trace-модель); владение переходит объекту.
@param density [EN] Density used to compute mass properties, must be > 0. [RU] Плотность для расчёта массы, должна быть > 0.
@param id [EN] Clip model index (ignored, original parameter). [RU] Индекс клип-модели (игнорируется, параметр оригинала).
@param freeOld [EN] If true and an old clip model exists, delete it. [RU] Если true и старая клип-модель есть, удалить её.
====================
*/
void idPhysics_RigidBody::SetClipModel( idClipModel *model, const float density, int id, bool freeOld ) {
	// [EN] minIndex: index (0..2) of the smallest diagonal element of inertiaTensor.
	// [RU] minIndex: индекс (0..2) наименьшего диагонального элемента inertiaTensor.
	int minIndex;
	// [EN] inertiaScale: diagonal scaling matrix used to report/clamp axis ratios.
	// [RU] inertiaScale: диагональная матрица масштабирования для отношений осей.
	idMat3 inertiaScale;

	// [EN] Sanity asserts (original): must have an owning entity, a clip model,
	//      and it must be a trace model with positive density.
	// [RU] Проверки (оригинал): должна быть сущность-владелец, клип-модель, она
	//      должна быть trace-моделью и иметь положительную плотность.
	assert( self );
	// [EN] Original trailing comment: "we need a clip model".
	// [RU] Перевод исходного комментария: «нам нужна клип-модель».
	assert( model );					// we need a clip model
	// [EN] Original trailing comment: "and it should be a trace model".
	// [RU] Перевод исходного комментария: «и это должна быть trace-модель».
	assert( model->IsTraceModel() );	// and it should be a trace model
	// [EN] Original trailing comment: "density should be valid".
	// [RU] Перевод исходного комментария: «плотность должна быть корректной».
	assert( density > 0.0f );			// density should be valid

	// [EN] Replace the current clip model (unless it is the same one or freeOld
	//      is false), then link the new model at the current integration pose.
	// [RU] Заменяем текущую клип-модель (если это не та же самая и freeOld не
	//      false), затем привязываем новую в текущей позе интегрирования.
	if ( clipModel && clipModel != model && freeOld ) {
		delete clipModel;
	}
	clipModel = model;
	clipModel->Link( gameLocal.clip, self, 0, current.i.position, current.i.orientation );

	// [EN] Original comment: "get mass properties from the trace model".
	//      GetMassProperties() computes mass, center of mass and inertia tensor
	//      assuming constant density and the volume of the trace model.
	// [RU] Перевод исходного комментария: «получить массовые свойства из
	//      trace-модели». GetMassProperties() вычисляет массу, центр масс и тензор
	//      инерции по объёму trace-модели и постоянной плотности.
	// get mass properties from the trace model
	clipModel->GetMassProperties( density, mass, centerOfMass, inertiaTensor );

	// [EN] Original comment: "check whether or not the clip model has valid mass
	//      properties". Invalid mass (<= 0 or NaN) triggers a warning and safe
	//      defaults: mass 1, COM at origin, identity inertia.
	// [RU] Перевод исходного комментария: «проверить, корректны ли массовые
	//      свойства клип-модели». Некорректная масса (<= 0 или NaN) даёт
	//      предупреждение и значения по умолчанию: масса 1, ЦМ в нуле, единичная
	//      инерция.
	// check whether or not the clip model has valid mass properties
	if ( mass <= 0.0f || FLOAT_IS_NAN( mass ) ) {
		gameLocal.Warning( "idPhysics_RigidBody::SetClipModel: invalid mass for entity '%s' type '%s'",
							self->name.c_str(), self->GetType()->classname );
		mass = 1.0f;
		centerOfMass.Zero();
		inertiaTensor.Identity();
	}

	// [EN] Original comment: "check whether or not the inertia tensor is balanced".
	//      Build a diagonal matrix of axis ratios relative to the smallest diagonal
	//      element. If any ratio exceeds MAX_INERTIA_SCALE, warn and scale both
	//      larger axes in inertiaTensor so the tensor becomes better conditioned.
	// [RU] Перевод исходного комментария: «проверить, сбалансирован ли тензор
	//      инерции». Строим диагональную матрицу отношений осей к наименьшему
	//      диагональному элементу. Если отношение превышает MAX_INERTIA_SCALE,
	//      предупреждаем и масштабируем обе большие оси inertiaTensor, улучшая
	//      обусловленность тензора.
	// check whether or not the inertia tensor is balanced
	minIndex = Min3Index( inertiaTensor[0][0], inertiaTensor[1][1], inertiaTensor[2][2] );
	inertiaScale.Identity();
	inertiaScale[0][0] = inertiaTensor[0][0] / inertiaTensor[minIndex][minIndex];
	inertiaScale[1][1] = inertiaTensor[1][1] / inertiaTensor[minIndex][minIndex];
	inertiaScale[2][2] = inertiaTensor[2][2] / inertiaTensor[minIndex][minIndex];

	if ( inertiaScale[0][0] > MAX_INERTIA_SCALE || inertiaScale[1][1] > MAX_INERTIA_SCALE || inertiaScale[2][2] > MAX_INERTIA_SCALE ) {
		gameLocal.DWarning( "idPhysics_RigidBody::SetClipModel: unbalanced inertia tensor for entity '%s' type '%s'",
							self->name.c_str(), self->GetType()->classname );
		float min = inertiaTensor[minIndex][minIndex] * MAX_INERTIA_SCALE;
		inertiaScale[(minIndex+1)%3][(minIndex+1)%3] = min / inertiaTensor[(minIndex+1)%3][(minIndex+1)%3];
		inertiaScale[(minIndex+2)%3][(minIndex+2)%3] = min / inertiaTensor[(minIndex+2)%3][(minIndex+2)%3];
		inertiaTensor *= inertiaScale;
	}

	// [EN] Precompute inverse mass and inverse inertia. Original applies a
	//      magic scale 1/6 to inverseInertiaTensor (same in SetMass) — treat as
	//      original tuning. Zero linear/angular momentum afterwards.
	// [RU] Считаем обратную массу и обратный тензор инерции. В оригинале к
	//      inverseInertiaTensor применяется магический множитель 1/6 (как и в
	//      SetMass) — считаем это оригинальной настройкой. Затем обнуляем
	//      линейный/угловой импульс.
	inverseMass = 1.0f / mass;
	inverseInertiaTensor = inertiaTensor.Inverse() * ( 1.0f / 6.0f );

	current.i.linearMomentum.Zero();
	current.i.angularMomentum.Zero();
}

/*
================
idPhysics_RigidBody::GetClipModel
================
*/
/*
====================
[EN] GetClipModel: returns the body's clip model pointer (may be NULL before
     SetClipModel). The id index is ignored.
[RU] GetClipModel: возвращает указатель на клип-модель тела (может быть NULL до
     SetClipModel). Индекс id игнорируется.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] The clip model pointer. [RU] Указатель на клип-модель.
====================
*/
idClipModel *idPhysics_RigidBody::GetClipModel( int id ) const {
	return clipModel;
}

/*
================
idPhysics_RigidBody::GetNumClipModels
================
*/
/*
====================
[EN] GetNumClipModels: a rigid body always has exactly one clip model slot.
[RU] GetNumClipModels: у твёрдого тела всегда ровно один слот клип-модели.
@return [EN] Always 1. [RU] Всегда 1.
====================
*/
int idPhysics_RigidBody::GetNumClipModels( void ) const {
	return 1;
}

/*
================
idPhysics_RigidBody::SetMass
================
*/
/*
====================
[EN] SetMass: changes the mass and rescales the inertia tensor by the ratio
     new/old mass (same shape of mass distribution), recomputes inverse inertia
     (again with the original 1/6 factor) and inverse mass. id is ignored.
[RU] SetMass: меняет массу и масштабирует тензор инерции на отношение
     новая/старая масса (форма распределения та же), пересчитывает обратный
     тензор инерции (снова с оригинальным множителем 1/6) и обратную массу.
     id игнорируется.
@param mass [EN] New mass, must be > 0. [RU] Новая масса, должна быть > 0.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
====================
*/
void idPhysics_RigidBody::SetMass( float mass, int id ) {
	assert( mass > 0.0f );
	inertiaTensor *= mass / this->mass;
	inverseInertiaTensor = inertiaTensor.Inverse() * (1.0f / 6.0f);
	this->mass = mass;
	inverseMass = 1.0f / mass;
}

/*
================
idPhysics_RigidBody::GetMass
================
*/
/*
====================
[EN] GetMass: returns the current mass of the rigid body.
[RU] GetMass: возвращает текущую массу твёрдого тела.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] Mass. [RU] Масса.
====================
*/
float idPhysics_RigidBody::GetMass( int id ) const {
	return mass;
}

/*
================
idPhysics_RigidBody::SetFriction
================
*/
/*
====================
[EN] SetFriction: sets the three friction coefficients. Values outside [0, 1]
     cause the whole call to be ignored (original behavior, no warning).
[RU] SetFriction: задаёт три коэффициента трения. Значения вне [0, 1] приводят к
     полному игнорированию вызова (оригинальное поведение, без предупреждения).
@param linear [EN] Linear momentum damping coefficient [0..1]. [RU] Коэффициент демпфирования линейного импульса [0..1].
@param angular [EN] Angular momentum damping coefficient [0..1]. [RU] Коэффициент демпфирования углового импульса [0..1].
@param contact [EN] Contact surface friction coefficient [0..1]. [RU] Коэффициент трения о поверхности [0..1].
====================
*/
void idPhysics_RigidBody::SetFriction( const float linear, const float angular, const float contact ) {
	if (	linear < 0.0f || linear > 1.0f ||
			angular < 0.0f || angular > 1.0f ||
			contact < 0.0f || contact > 1.0f ) {
		return;
	}
	linearFriction = linear;
	angularFriction = angular;
	contactFriction = contact;
}

/*
================
idPhysics_RigidBody::SetBouncyness
================
*/
/*
====================
[EN] SetBouncyness: sets the restitution coefficient; values outside [0, 1] are
     ignored (spelling "bouncyness" is original).
[RU] SetBouncyness: задаёт коэффициент восстановления; значения вне [0, 1]
     игнорируются (написание "bouncyness" — оригинальное).
@param b [EN] Bounciness [0..1]. [RU] Упругость [0..1].
====================
*/
void idPhysics_RigidBody::SetBouncyness( const float b ) {
	if ( b < 0.0f || b > 1.0f ) {
		return;
	}
	bouncyness = b;
}

/*
================
idPhysics_RigidBody::Rest
================
*/
/*
====================
[EN] Rest: puts the body to sleep: records gameLocal.time (ms) in atRest, zeroes
     both momenta and calls self->BecomeInactive(TH_PHYSICS) so the entity's
     physics thought channel stops ticking until something wakes it.
[RU] Rest: усыпляет тело: записывает gameLocal.time (мс) в atRest, обнуляет оба
     момента и вызывает self->BecomeInactive(TH_PHYSICS), чтобы канал размышлений
     физики сущности перестал тикать до пробуждения.
====================
*/
void idPhysics_RigidBody::Rest( void ) {
	current.atRest = gameLocal.time;
	current.i.linearMomentum.Zero();
	current.i.angularMomentum.Zero();
	self->BecomeInactive( TH_PHYSICS );
}

/*
================
idPhysics_RigidBody::DropToFloor
================
*/
/*
====================
[EN] DropToFloor: schedules dropping onto the floor on the next Evaluate():
     sets dropToFloor and enables the one-time solid check (testSolid).
[RU] DropToFloor: планирует сброс на пол в следующем Evaluate(): ставит
     dropToFloor и включает одноразовую проверку на solid (testSolid).
====================
*/
void idPhysics_RigidBody::DropToFloor( void ) {
	dropToFloor = true;
	testSolid = true;
}

/*
================
idPhysics_RigidBody::NoContact
================
*/
/*
====================
[EN] NoContact: disables contact detection/friction for this body (noContact =
     true). Useful for bodies that should not rest on surfaces (e.g. projectiles).
[RU] NoContact: отключает определение контактов/трение для тела (noContact =
     true). Полезно для тел, которые не должны опираться на поверхности
     (например, снаряды).
====================
*/
void idPhysics_RigidBody::NoContact( void ) {
	noContact = true;
}

/*
================
idPhysics_RigidBody::Activate
================
*/
/*
====================
[EN] Activate: wakes the body (atRest = -1) and calls
     self->BecomeActive(TH_PHYSICS) to resume physics thinking for the entity.
[RU] Activate: будит тело (atRest = -1) и вызывает
     self->BecomeActive(TH_PHYSICS), возобновляя физические размышления сущности.
====================
*/
void idPhysics_RigidBody::Activate( void ) {
	current.atRest = -1;
	self->BecomeActive( TH_PHYSICS );
}

/*
================
idPhysics_RigidBody::PutToRest

  put to rest untill something collides with this physics object
================
*/
/*
====================
[EN] PutToRest: simply calls Rest(); the body stays suspended until a collision
     or explicit wake-up interacts with it.
[RU] PutToRest: просто вызывает Rest(); тело остаётся спящим, пока с ним не
     столкнутся или не разбудят явно.
[RU] Перевод исходного комментария: «усыпить, пока что-нибудь не столкнётся с
     этим физическим объектом» (опечатка "untill" сохранена в оригинале).
====================
*/
void idPhysics_RigidBody::PutToRest( void ) {
	Rest();
}

/*
================
idPhysics_RigidBody::EnableImpact
================
*/
/*
====================
[EN] EnableImpact: re-enables external impulses and forces (noImpact = false).
[RU] EnableImpact: снова разрешает внешние импульсы и силы (noImpact = false).
====================
*/
void idPhysics_RigidBody::EnableImpact( void ) {
	noImpact = false;
}

/*
================
idPhysics_RigidBody::DisableImpact
================
*/
/*
====================
[EN] DisableImpact: makes ApplyImpulse()/AddForce() no-ops (noImpact = true);
     collision responses inside Evaluate() still work.
[RU] DisableImpact: делает ApplyImpulse()/AddForce() пустышками (noImpact = true);
     реакции на столкновения внутри Evaluate() продолжают работать.
====================
*/
void idPhysics_RigidBody::DisableImpact( void ) {
	noImpact = true;
}

/*
================
idPhysics_RigidBody::SetContents
================
*/
/*
====================
[EN] SetContents: changes the contents bitmask of the clip model (collision
     filter category). id is ignored.
[RU] SetContents: меняет битовую маску contents клип-модели (категория
     фильтрации столкновений). id игнорируется.
@param contents [EN] New contents bitmask (CONTENTS_* flags). [RU] Новая маска contents (флаги CONTENTS_*).
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
====================
*/
void idPhysics_RigidBody::SetContents( int contents, int id ) {
	clipModel->SetContents( contents );
}

/*
================
idPhysics_RigidBody::GetContents
================
*/
/*
====================
[EN] GetContents: returns the contents bitmask of the clip model.
[RU] GetContents: возвращает битовую маску contents клип-модели.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] Contents bitmask. [RU] Битовая маска contents.
====================
*/
int idPhysics_RigidBody::GetContents( int id ) const {
	return clipModel->GetContents();
}

/*
================
idPhysics_RigidBody::GetBounds
================
*/
/*
====================
[EN] GetBounds: returns the local-space AABB of the clip model (no safety check
     for a NULL clip model in original).
[RU] GetBounds: возвращает локальные AABB границы клип-модели (в оригинале без
     проверки на NULL клип-модель).
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] Local bounds. [RU] Локальные границы.
====================
*/
const idBounds &idPhysics_RigidBody::GetBounds( int id ) const {
	return clipModel->GetBounds();
}

/*
================
idPhysics_RigidBody::GetAbsBounds
================
*/
/*
====================
[EN] GetAbsBounds: returns world-space (absolute) AABB of the clip model.
[RU] GetAbsBounds: возвращает мировые (абсолютные) AABB границы клип-модели.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] World-space bounds. [RU] Мировые границы.
====================
*/
const idBounds &idPhysics_RigidBody::GetAbsBounds( int id ) const {
	return clipModel->GetAbsBounds();
}

/*
================
idPhysics_RigidBody::Evaluate

  Evaluate the impulse based rigid body physics.
  When a collision occurs an impulse is applied at the moment of impact but
  the remaining time after the collision is ignored.
================
*/
/*
====================
[EN] Evaluate: main simulation step for the rigid body.
     Flow:
     - converts ms to seconds and remembers it in current.lastTimeStep;
     - if attached to a master, derives position/orientation from the master
       and momenta from its movement, then returns whether anything moved;
     - returns false while asleep or for a non-positive time step;
     - handles pending dropToFloor;
     - unlinks clip model, integrates next state, runs continuous collision
       trace, commits next -> current, applies collision impulse;
     - relinks clip model, gathers contacts, tests rest or applies contact
       friction, wakes contact entities, pushes the other entity;
     - clears accumulated push velocity/forces/torques; warns and rests when
       outside world bounds; returns true when the step was simulated.
[RU] Evaluate: основной шаг симуляции твёрдого тела.
     Порядок:
     - перевод мс в секунды и запоминание в current.lastTimeStep;
     - при привязке к master позиция/ориентация берутся у master, а импульсы из
       его движения, затем возвращается, сдвинулось ли что-нибудь;
     - возврат false, пока тело спит или шаг времени <= 0;
     - обработка отложенного dropToFloor;
     - отвязка клип-модели, интегрирование next, непрерывная трассировка
       столкновений, фиксация next -> current, применение импульса удара;
     - перепривязка клип-модели, сбор контактов, проверка покоя или контактное
       трение, пробуждение контактных сущностей, передача импульса другой сущности;
     - очистка pushVelocity/сил/моментов; предупреждение и сон за границами мира;
       возврат true, если шаг симулировался.
[RU] Перевод исходного комментария: «Вычислить импульсную физику твёрдого тела.
     При столкновении импульс применяется в момент удара, но оставшееся после
     столкновения время игнорируется».
@param timeStepMSec [EN] Frame duration in milliseconds. [RU] Длительность кадра в миллисекундах.
@param endTimeMSec [EN] Current game time in milliseconds (used only by RB_TIMINGS). [RU] Текущее игровое время в мс (только для RB_TIMINGS).
@return [EN] True if the body was integrated/moved/dropped this step; false if asleep or skipped. [RU] True, если тело интегрировалось/двигалось/падало на этом шаге; false если спит или пропущено.
====================
*/
bool idPhysics_RigidBody::Evaluate( int timeStepMSec, int endTimeMSec ) {
	// [EN] next: predicted next state produced by Integrate() and collision checks.
	// [RU] next: предсказанное следующее состояние из Integrate() и проверок столкновений.
	rigidBodyPState_t next;
	// [EN] angles: unused local left in the original code (likely a leftover).
	// [RU] angles: неиспользуемая локальная переменная из оригинала (похоже на остаток).
	idAngles angles;
	// [EN] collision: trace result when a collision is found.
	// [RU] collision: результат трассировки при найденном столкновении.
	trace_t collision;
	// [EN] impulse: collision impulse applied to this body.
	// [RU] impulse: импульс столкновения, применённый к этому телу.
	idVec3 impulse;
	// [EN] ent: other entity involved in the collision.
	// [RU] ent: другая сущность, участвующая в столкновении.
	idEntity *ent;
	// [EN] oldOrigin: body origin before master update; masterOrigin: master's
	//      current origin.
	// [RU] oldOrigin: начало тела до обновления от master; masterOrigin: текущее
	//      начало master.
	idVec3 oldOrigin, masterOrigin;
	// [EN] oldAxis: body orientation before master update; masterAxis: master's
	//      current orientation.
	// [RU] oldAxis: ориентация тела до обновления от master; masterAxis: текущая
	//      ориентация master.
	idMat3 oldAxis, masterAxis;
	// [EN] timeStep: frame duration converted to seconds.
	// [RU] timeStep: длительность кадра, переведённая в секунды.
	float timeStep;
	// [EN] collided: whether a collision happened; cameToRest: whether this step
	//      put the body to sleep.
	// [RU] collided: было ли столкновение; cameToRest: усыпило ли тело на этом шаге.
	bool collided, cameToRest = false;

	// [EN] Convert frame time to seconds and store it for contact direction math.
	// [RU] Переводим время кадра в секунды и сохраняем для расчёта контактов.
	timeStep = MS2SEC( timeStepMSec );
	current.lastTimeStep = timeStep;

	// [EN] Master-attached path: compute world pose from master position/axis
	//      and localOrigin/localAxis; if orientated, also rotate by masterAxis.
	//      Link the clip model, derive linear momentum m*(dPos/dt) and angular
	//      momentum I*omega(deltaOrientation/dt), clear external forces, and return
	//      whether the pose changed. Note: this runs before the timeStep <= 0 check,
	//      so a zero time step would divide by zero (original behavior).
	// [RU] Ветка привязки к master: мировая поза считается из позиции/осей master
	//      и localOrigin/localAxis; при orientated добавляется поворот masterAxis.
	//      Привязываем клип-модель, получаем линейный импульс m*(dPos/dt) и угловой
	//      I*omega(поворот/dt), обнуляем внешние силы и возвращаем, изменилась ли
	//      поза. Примечание: ветка выполняется до проверки timeStep <= 0, поэтому
	//      нулевой шаг даст деление на ноль (оригинальное поведение).
	if ( hasMaster ) {
		oldOrigin = current.i.position;
		oldAxis = current.i.orientation;
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.i.position = masterOrigin + current.localOrigin * masterAxis;
		if ( isOrientated ) {
			current.i.orientation = current.localAxis * masterAxis;
		}
		else {
			current.i.orientation = current.localAxis;
		}
		clipModel->Link( gameLocal.clip, self, clipModel->GetId(), current.i.position, current.i.orientation );
		current.i.linearMomentum = mass * ( ( current.i.position - oldOrigin ) / timeStep );
		current.i.angularMomentum = inertiaTensor * ( ( current.i.orientation * oldAxis.Transpose() ).ToAngularVelocity() / timeStep );
		current.externalForce.Zero();
		current.externalTorque.Zero();

		return ( current.i.position != oldOrigin || current.i.orientation != oldAxis );
	}

	// [EN] Original comment: "if the body is at rest". Skip simulation when asleep
	//      (atRest >= 0) or time step is non-positive; still debug-draw and return false.
	// [RU] Перевод исходного комментария: «если тело в покое». Пропускаем
	//      симуляцию, если спит (atRest >= 0) или шаг <= 0; рисуем отладку и
	//      возвращаем false.
	// if the body is at rest
	if ( current.atRest >= 0 || timeStep <= 0.0f ) {
		DebugDraw();
		return false;
	}

	// [EN] Original comment: "if putting the body to rest". Pending dropToFloor
	//      runs DropToFloorAndRest(), clears external forces and reports true.
	// [RU] Перевод исходного комментария: «если укладываем тело в покой». Отложенный
	//      dropToFloor вызывает DropToFloorAndRest(), обнуляет внешние силы и
	//      возвращает true.
	// if putting the body to rest
	if ( dropToFloor ) {
		DropToFloorAndRest();
		current.externalForce.Zero();
		current.externalTorque.Zero();
		return true;
	}

// [EN] Disabled timing start (RB_TIMINGS is #undef at the top of the file).
// [RU] Отключённый запуск таймера (RB_TIMINGS отключён #undef в начале файла).
#ifdef RB_TIMINGS
	timer_total.Start();
#endif

	// [EN] Original comment: "move the rigid body velocity into the frame of a
	//      pusher". The two following lines are original commented-out code that
	//      would add/subtract pushVelocity from momenta; currently disabled, while
	//      pushVelocity is merely zeroed at the end of the step.
	// [RU] Перевод исходного комментария: «перевести скорость твёрдого тела в кадр
	//      толкателя». Две следующие строки — оригинальный закомментированный код,
	//      добавляющий/вычитающий pushVelocity из импульсов; сейчас отключён, а
	//      pushVelocity в конце шага просто обнуляется.
	// move the rigid body velocity into the frame of a pusher
//	current.i.linearMomentum -= current.pushVelocity.SubVec3( 0 ) * mass;
//	current.i.angularMomentum -= current.pushVelocity.SubVec3( 1 ) * inertiaTensor;

	// [EN] Remove the clip model from the clip world while integrating so the
	//      motion trace does not hit itself; copy current into next.
	// [RU] Убираем клип-модель из клип-мира на время интегрирования, чтобы
	//      трассировка не попала в само тело; копируем current в next.
	clipModel->Unlink();

	next = current;

	// [EN] Original comment: "calculate next position and orientation" via Integrate.
	// [RU] Перевод исходного комментария: «вычислить следующую позицию и ориентацию»
	//      через Integrate.
	// calculate next position and orientation
	Integrate( timeStep, next );

#ifdef RB_TIMINGS
	timer_collision.Start();
#endif

	// [EN] Original comment: "check for collisions from the current to the next
	//      state". Continuous trace from current to next; on hit next is rewound
	//      to the impact pose.
	// [RU] Перевод исходного комментария: «проверить столкновения из текущего
	//      состояния в следующее». Непрерывная трассировка current -> next; при
	//      ударе next откатывается к позе удара.
	// check for collisions from the current to the next state
	collided = CheckForCollisions( timeStep, next, collision );

#ifdef RB_TIMINGS
	timer_collision.Stop();
#endif

	// [EN] Original comment: "set the new state": commit next to current.
	// [RU] Перевод исходного комментария: «установить новое состояние»: фиксируем
	//      next в current.
	// set the new state
	current = next;

	if ( collided ) {
		// [EN] Original comment: "apply collision impulse". If the entity callback
		//      asks for it, mark the body asleep starting at gameLocal.time.
		// [RU] Перевод исходного комментария: «применить импульс столкновения». Если
		//      callback сущности просит, помечаем тело спящим с gameLocal.time.
		// apply collision impulse
		if ( CollisionImpulse( collision, impulse ) ) {
			current.atRest = gameLocal.time;
		}
	}

	// [EN] Original comment: "update the position of the clip model".
	// [RU] Перевод исходного комментария: «обновить позицию клип-модели».
	// update the position of the clip model
	clipModel->Link( gameLocal.clip, self, clipModel->GetId(), current.i.position, current.i.orientation );

	DebugDraw();

	if ( !noContact ) {

#ifdef RB_TIMINGS
		timer_collision.Start();
#endif
		// [EN] Original comment: "get contacts" (fills the contacts list).
		// [RU] Перевод исходного комментария: «получить контакты» (заполняет список).
		// get contacts
		EvaluateContacts();

#ifdef RB_TIMINGS
		timer_collision.Stop();
#endif

		// [EN] Original comment: "check if the body has come to rest".
		// [RU] Перевод исходного комментария: «проверить, успокоилось ли тело».
		// check if the body has come to rest
		if ( TestIfAtRest() ) {
			// [EN] Original comment: "put to rest": suspend and remember cameToRest.
			// [RU] Перевод исходного комментария: «усыпить»: усыпляем и запоминаем cameToRest.
			// put to rest
			Rest();
			cameToRest = true;
		}  else {
			// [EN] Original comment: "apply contact friction".
			// [RU] Перевод исходного комментария: «применить контактное трение».
			// apply contact friction
			ContactFriction( timeStep );
		}
	}

	if ( current.atRest < 0 ) {
		ActivateContactEntities();
	}

	if ( collided ) {
		// [EN] Original comment: "if the rigid body didn't come to rest or the other
		//      entity is not at rest". Mirror the impulse onto the other entity with
		//      opposite sign (collision response). ent is NULL-checked here, although
		//      CollisionImpulse() earlier dereferenced it without a check.
		// [RU] Перевод исходного комментария: «если твёрдое тело не успокоилось или
		//      другая сущность не в покое». Передаём импульс другой сущности с
		//      противоположным знаком (реакция на столкновение). Здесь ent проверяется
		//      на NULL, хотя ранее CollisionImpulse() разыменовывал его без проверки.
		// if the rigid body didn't come to rest or the other entity is not at rest
		ent = gameLocal.entities[collision.c.entityNum];
		if ( ent && ( !cameToRest || !ent->IsAtRest() ) ) {
			// [EN] Original comment: "apply impact to other entity".
			// [RU] Перевод исходного комментария: «применить удар к другой сущности».
			// apply impact to other entity
			ent->ApplyImpulse( self, collision.c.id, collision.c.point, -impulse );
		}
	}

	// [EN] Original comment: "move the rigid body velocity back into the world frame".
	//      The commented-out lines below are the original disabled counterpart of
	//      the pusher-frame conversion above; only pushVelocity.Zero() executes.
	// [RU] Перевод исходного комментария: «перевести скорость твёрдого тела обратно
	//      в мировой кадр». Закомментированные строки ниже — оригинальная отключённая
	//      пара к преобразованию кадра толкателя выше; выполняется только
	//      pushVelocity.Zero().
	// move the rigid body velocity back into the world frame
//	current.i.linearMomentum += current.pushVelocity.SubVec3( 0 ) * mass;
//	current.i.angularMomentum += current.pushVelocity.SubVec3( 1 ) * inertiaTensor;
	current.pushVelocity.Zero();

	// [EN] Save the effective time step and clear per-step external force/torque.
	// [RU] Сохраняем фактический шаг и очищаем внешние силу/момент на шаг.
	current.lastTimeStep = timeStep;
	current.externalForce.Zero();
	current.externalTorque.Zero();

	// [EN] Warn if the body escaped world bounds and put it to sleep.
	// [RU] Предупреждаем, если тело вышло за границы мира, и усыпляем его.
	if ( IsOutsideWorld() ) {
		gameLocal.Warning( "rigid body moved outside world bounds for entity '%s' type '%s' at (%s)",
					self->name.c_str(), self->GetType()->classname, current.i.position.ToString(0) );
		Rest();
	}

// [EN] Disabled timing report block (dead code because RB_TIMINGS is #undef).
//      If enabled, rb_showTimings == 1 prints per-body timings and == 2 prints
//      per-frame summaries; timers reset when endTimeMSec passes lastTimerReset.
// [RU] Отключённый блок отчёта таймеров (мёртвый код, т.к. RB_TIMINGS отключён).
//      Если включить: rb_showTimings == 1 печатает тайминги тела, == 2 — сводку
//      за кадр; таймеры сбрасываются, когда endTimeMSec превышает lastTimerReset.
#ifdef RB_TIMINGS
	timer_total.Stop();

	if ( rb_showTimings->integer == 1 ) {
		gameLocal.Printf( "%12s: t %1.4f cd %1.4f\n",
						self->name.c_str(),
						timer_total.Milliseconds(), timer_collision.Milliseconds() );
		lastTimerReset = 0;
	}
	else if ( rb_showTimings->integer == 2 ) {
		numRigidBodies++;
		if ( endTimeMSec > lastTimerReset ) {
			gameLocal.Printf( "rb %d: t %1.4f cd %1.4f\n",
							numRigidBodies,
							timer_total.Milliseconds(), timer_collision.Milliseconds() );
		}
	}
	if ( endTimeMSec > lastTimerReset ) {
		lastTimerReset = endTimeMSec;
		numRigidBodies = 0;
		timer_total.Clear();
		timer_collision.Clear();
	}
#endif

	return true;
}

/*
================
idPhysics_RigidBody::UpdateTime
================
*/
/*
====================
[EN] UpdateTime: intentionally empty for rigid bodies; they read gameLocal.time
     directly and do not keep their own clock.
[RU] UpdateTime: намеренно пустой для твёрдых тел; они читают gameLocal.time
     напрямую и не хранят собственные часы.
@param endTimeMSec [EN] Current game time in milliseconds (unused). [RU] Текущее игровое время в мс (не используется).
====================
*/
void idPhysics_RigidBody::UpdateTime( int endTimeMSec ) {
}

/*
================
idPhysics_RigidBody::GetTime
================
*/
/*
====================
[EN] GetTime: returns the current game time.
[RU] GetTime: возвращает текущее игровое время.
@return [EN] gameLocal.time in milliseconds. [RU] gameLocal.time в миллисекундах.
====================
*/
int idPhysics_RigidBody::GetTime( void ) const {
	return gameLocal.time;
}

/*
================
idPhysics_RigidBody::GetImpactInfo
================
*/
/*
====================
[EN] GetImpactInfo: fills impactInfo_t with this body's inverse mass, inverse
     world inertia tensor, position of point relative to the center of mass and
     the body's velocity at that point (v_lin + w x r). Used by other bodies
     (and entities) to compute collision impulses.
[RU] GetImpactInfo: заполняет impactInfo_t обратной массой тела, обратным
     мировым тензором инерции, положением точки относительно центра масс и
     скоростью тела в этой точке (v_lin + w x r). Используется другими телами
     (и сущностями) для расчёта импульсов столкновения.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@param point [EN] World-space point of interest. [RU] Мировая точка интереса.
@param info [EN] Output impact information structure. [RU] Выходная структура данных удара.
====================
*/
void idPhysics_RigidBody::GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const {
	// [EN] linearVelocity: velocity of center of mass; angularVelocity: angular velocity.
	// [RU] linearVelocity: скорость центра масс; angularVelocity: угловая скорость.
	idVec3 linearVelocity, angularVelocity;
	// [EN] inverseWorldInertiaTensor: inverse inertia tensor in world space.
	// [RU] inverseWorldInertiaTensor: обратный тензор инерции в мировых координатах.
	idMat3 inverseWorldInertiaTensor;

	linearVelocity = inverseMass * current.i.linearMomentum;
	inverseWorldInertiaTensor = current.i.orientation.Transpose() * inverseInertiaTensor * current.i.orientation;
	angularVelocity = inverseWorldInertiaTensor * current.i.angularMomentum;

	info->invMass = inverseMass;
	info->invInertiaTensor = inverseWorldInertiaTensor;
	info->position = point - ( current.i.position + centerOfMass * current.i.orientation );
	info->velocity = linearVelocity + angularVelocity.Cross( info->position );
}

/*
================
idPhysics_RigidBody::ApplyImpulse
================
*/
/*
====================
[EN] ApplyImpulse: applies an impulse at a world point: adds impulse to linear
     momentum and r x impulse to angular momentum, then activates the body.
     Ignored entirely when noImpact is true. id is ignored.
[RU] ApplyImpulse: применяет импульс в мировой точке: добавляет импульс к
     линейному моменту и r x impulse к угловому, затем активирует тело. Полностью
     игнорируется при noImpact. id игнорируется.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@param point [EN] World-space point of application. [RU] Мировая точка приложения.
@param impulse [EN] Impulse vector (mass * units/sec). [RU] Вектор импульса (масса * юниты/с).
====================
*/
void idPhysics_RigidBody::ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse ) {
	if ( noImpact ) {
		return;
	}
	current.i.linearMomentum += impulse;
	current.i.angularMomentum += ( point - ( current.i.position + centerOfMass * current.i.orientation ) ).Cross( impulse );
	Activate();
}

/*
================
idPhysics_RigidBody::AddForce
================
*/
/*
====================
[EN] AddForce: accumulates an external force and its torque (r x force) for the
     next simulation step and wakes the body. Ignored when noImpact is true.
     Forces are cleared at the end of Evaluate(). id is ignored.
[RU] AddForce: накапливает внешнюю силу и её момент (r x force) на следующий шаг
     симуляции и будит тело. Игнорируется при noImpact. Силы очищаются в конце
     Evaluate(). id игнорируется.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@param point [EN] World-space point of application. [RU] Мировая точка приложения.
@param force [EN] Force vector for the next step. [RU] Вектор силы на следующий шаг.
====================
*/
void idPhysics_RigidBody::AddForce( const int id, const idVec3 &point, const idVec3 &force ) {
	if ( noImpact ) {
		return;
	}
	current.externalForce += force;
	current.externalTorque += ( point - ( current.i.position + centerOfMass * current.i.orientation ) ).Cross( force );
	Activate();
}

/*
================
idPhysics_RigidBody::IsAtRest
================
*/
/*
====================
[EN] IsAtRest: true when the body is asleep (atRest >= 0).
[RU] IsAtRest: true, когда тело спит (atRest >= 0).
@return [EN] True if at rest. [RU] True, если тело в покое.
====================
*/
bool idPhysics_RigidBody::IsAtRest( void ) const {
	return current.atRest >= 0;
}

/*
================
idPhysics_RigidBody::GetRestStartTime
================
*/
/*
====================
[EN] GetRestStartTime: returns game time in ms when the body fell asleep, or -1
     while it is active.
[RU] GetRestStartTime: возвращает игровое время в мс, когда тело уснуло, или -1,
     пока оно активно.
@return [EN] Rest start time in ms or -1. [RU] Время начала покоя в мс или -1.
====================
*/
int idPhysics_RigidBody::GetRestStartTime( void ) const {
	return current.atRest;
}

/*
================
idPhysics_RigidBody::IsPushable
================
*/
/*
====================
[EN] IsPushable: true when impacts are enabled and the body is not attached to
     a master (so another body may push it).
[RU] IsPushable: true, когда удары разрешены и тело не привязано к master
     (поэтому другое тело может его толкать).
@return [EN] True if pushable. [RU] True, если тело можно толкать.
====================
*/
bool idPhysics_RigidBody::IsPushable( void ) const {
	return ( !noImpact && !hasMaster );
}

/*
================
idPhysics_RigidBody::SaveState
================
*/
/*
====================
[EN] SaveState: snapshots current into saved. The engine calls this before
     physics evaluation so SetPushed() can compare saved vs current.
[RU] SaveState: сохраняет копию current в saved. Движок вызывает это перед
     физическим вычислением, чтобы SetPushed() сравнил saved и current.
====================
*/
void idPhysics_RigidBody::SaveState( void ) {
	saved = current;
}

/*
================
idPhysics_RigidBody::RestoreState
================
*/
/*
====================
[EN] RestoreState: restores current from saved, relinks the clip model at the
     restored pose and refreshes the contacts list.
[RU] RestoreState: восстанавливает current из saved, перепривязывает клип-модель
     в восстановленной позе и обновляет список контактов.
====================
*/
void idPhysics_RigidBody::RestoreState( void ) {
	current = saved;

	clipModel->Link( gameLocal.clip, self, clipModel->GetId(), current.i.position, current.i.orientation );

	EvaluateContacts();
}

/*
================
idPhysics::SetOrigin
================
*/
/*
====================
[EN] SetOrigin: sets body origin, converting from master space to world space
     when attached to a master; stores localOrigin, relinks the clip model and
     wakes the body. Original quirk: Link() reuses clipModel->GetAxis() instead
     of current.i.orientation.
[RU] SetOrigin: задаёт начало тела, переводя из пространства master в мировое
     при привязке; сохраняет localOrigin, перепривязывает клип-модель и будит
     тело. Особенность оригинала: Link() использует clipModel->GetAxis() вместо
     current.i.orientation.
@param newOrigin [EN] New origin (world space, or master space if attached). [RU] Новое начало (мировое или в системе master при привязке).
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
====================
*/
void idPhysics_RigidBody::SetOrigin( const idVec3 &newOrigin, int id ) {
	// [EN] masterOrigin: world origin of the master entity (when hasMaster).
	// [RU] masterOrigin: мировое начало master-сущности (когда hasMaster).
	idVec3 masterOrigin;
	// [EN] masterAxis: world orientation of the master entity (when hasMaster).
	// [RU] masterAxis: мировая ориентация master-сущности (когда hasMaster).
	idMat3 masterAxis;

	current.localOrigin = newOrigin;
	if ( hasMaster ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.i.position = masterOrigin + newOrigin * masterAxis;
	}
	else {
		current.i.position = newOrigin;
	}

	clipModel->Link( gameLocal.clip, self, clipModel->GetId(), current.i.position, clipModel->GetAxis() );

	Activate();
}

/*
================
idPhysics::SetAxis
================
*/
/*
====================
[EN] SetAxis: sets body orientation; if attached and orientated, newAxis is
     treated as local to the master (multiplied by masterAxis). relinks the clip
     model and wakes the body. Original quirk: Link() reuses clipModel->GetOrigin()
     instead of current.i.position.
[RU] SetAxis: задаёт ориентацию тела; если тело привязано и orientated, newAxis
     считается локальной относительно master (умножается на masterAxis).
     Перепривязывает клип-модель и будит тело. Особенность оригинала: Link()
     использует clipModel->GetOrigin() вместо current.i.position.
@param newAxis [EN] New orientation matrix (world, or master-local if attached/orientated). [RU] Новая матрица ориентации (мировая или локальная у master).
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
====================
*/
void idPhysics_RigidBody::SetAxis( const idMat3 &newAxis, int id ) {
	// [EN] masterOrigin: master's world origin (fetched when attached/orientated).
	// [RU] masterOrigin: мировое начало master (при привязке/orientated).
	idVec3 masterOrigin;
	// [EN] masterAxis: master's world orientation (fetched when attached/orientated).
	// [RU] masterAxis: мировая ориентация master (при привязке/orientated).
	idMat3 masterAxis;

	current.localAxis = newAxis;
	if ( hasMaster && isOrientated ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.i.orientation = newAxis * masterAxis;
	}
	else {
		current.i.orientation = newAxis;
	}

	clipModel->Link( gameLocal.clip, self, clipModel->GetId(), clipModel->GetOrigin(), current.i.orientation );

	Activate();
}

/*
================
idPhysics::Move
================
*/
/*
====================
[EN] Translate: moves the body by translation, relinks the clip model and
     wakes the body. Original behavior: adds the same translation to both
     localOrigin and world position, even when attached to a master (so the
     local offset changes in world units rather than master space).
[RU] Translate: сдвигает тело на translation, перепривязывает клип-модель и
     будит тело. Оригинальное поведение: одна и та же поправка добавляется и к
     localOrigin, и к мировой позиции даже при привязке к master (локальное
     смещение меняется в мировых юнитах, а не в системе master).
@param translation [EN] Translation vector in world units. [RU] Вектор сдвига в игровых юнитах.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
====================
*/
void idPhysics_RigidBody::Translate( const idVec3 &translation, int id ) {

	current.localOrigin += translation;
	current.i.position += translation;

	clipModel->Link( gameLocal.clip, self, clipModel->GetId(), current.i.position, clipModel->GetAxis() );

	Activate();
}

/*
================
idPhysics::Rotate
================
*/
/*
====================
[EN] Rotate: rotates the body by idRotation (axis, angle, origin): updates
     orientation and position, recomputes localAxis/localOrigin (through the
     master if attached; in that case localAxis is multiplied by the rotation
     matrix in the original), relinks the clip model and wakes the body.
[RU] Rotate: вращает тело на idRotation (ось, угол, начало): обновляет
     ориентацию и позицию, пересчитывает localAxis/localOrigin (через master при
     привязке; в оригинале localAxis умножается на матрицу вращения),
     перепривязывает клип-модель и будит тело.
@param rotation [EN] Rotation to apply. [RU] Применяемое вращение.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
====================
*/
void idPhysics_RigidBody::Rotate( const idRotation &rotation, int id ) {
	// [EN] masterOrigin: master's world origin (used when hasMaster).
	// [RU] masterOrigin: мировое начало master (используется при hasMaster).
	idVec3 masterOrigin;
	// [EN] masterAxis: master's world orientation (used when hasMaster).
	// [RU] masterAxis: мировая ориентация master (используется при hasMaster).
	idMat3 masterAxis;

	current.i.orientation *= rotation.ToMat3();
	current.i.position *= rotation;

	if ( hasMaster ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.localAxis *= rotation.ToMat3();
		current.localOrigin = ( current.i.position - masterOrigin ) * masterAxis.Transpose();
	}
	else {
		current.localAxis = current.i.orientation;
		current.localOrigin = current.i.position;
	}

	clipModel->Link( gameLocal.clip, self, clipModel->GetId(), current.i.position, current.i.orientation );

	Activate();
}

/*
================
idPhysics_RigidBody::GetOrigin
================
*/
/*
====================
[EN] GetOrigin: returns the body's world-space origin.
[RU] GetOrigin: возвращает мировое начало тела.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] Reference to the current origin. [RU] Ссылка на текущее начало.
====================
*/
const idVec3 &idPhysics_RigidBody::GetOrigin( int id ) const {
	return current.i.position;
}

/*
================
idPhysics_RigidBody::GetAxis
================
*/
/*
====================
[EN] GetAxis: returns the body's world-space orientation matrix.
[RU] GetAxis: возвращает мировую матрицу ориентации тела.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] Reference to the current orientation. [RU] Ссылка на текущую ориентацию.
====================
*/
const idMat3 &idPhysics_RigidBody::GetAxis( int id ) const {
	return current.i.orientation;
}

/*
================
idPhysics_RigidBody::SetLinearVelocity
================
*/
/*
====================
[EN] SetLinearVelocity: sets linear momentum = velocity * mass and wakes the body.
[RU] SetLinearVelocity: задаёт линейный импульс = скорость * масса и будит тело.
@param newLinearVelocity [EN] New linear velocity in units/sec. [RU] Новая линейная скорость в юнитах/с.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
====================
*/
void idPhysics_RigidBody::SetLinearVelocity( const idVec3 &newLinearVelocity, int id ) {
	current.i.linearMomentum = newLinearVelocity * mass;
	Activate();
}

/*
================
idPhysics_RigidBody::SetAngularVelocity
================
*/
/*
====================
[EN] SetAngularVelocity: sets angular momentum = newAngularVelocity * inertiaTensor
     (idVec3 * idMat3 is a row-vector multiply in idLib) and wakes the body.
[RU] SetAngularVelocity: задаёт угловой момент = newAngularVelocity * inertiaTensor
     (idVec3 * idMat3 в idLib — умножение вектор-строки) и будит тело.
@param newAngularVelocity [EN] New angular velocity in radians/sec. [RU] Новая угловая скорость в рад/с.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
====================
*/
void idPhysics_RigidBody::SetAngularVelocity( const idVec3 &newAngularVelocity, int id ) {
	current.i.angularMomentum = newAngularVelocity * inertiaTensor;
	Activate();
}

/*
================
idPhysics_RigidBody::GetLinearVelocity
================
*/
/*
====================
[EN] GetLinearVelocity: computes linear momentum * inverseMass. Original quirk:
     returns a reference to a function-local static vector, so the value is
     shared by all bodies and overwritten by the next call (not thread-safe).
[RU] GetLinearVelocity: вычисляет линейный импульс * inverseMass. Особенность
     оригинала: возвращает ссылку на статический локальный вектор функции,
     поэтому значение общее для всех тел и перезаписывается следующим вызовом
     (не потокобезопасно).
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] Reference to a shared static velocity vector. [RU] Ссылка на общий статический вектор скорости.
====================
*/
const idVec3 &idPhysics_RigidBody::GetLinearVelocity( int id ) const {
	// [EN] curLinearVelocity: function-local static result vector (original quirk:
	//      shared between calls/bodies, overwritten on each call).
	// [RU] curLinearVelocity: статический локальный вектор результата (особенность
	//      оригинала: общий для вызовов/тел, перезаписывается при каждом вызове).
	static idVec3 curLinearVelocity;
	curLinearVelocity = current.i.linearMomentum * inverseMass;
	return curLinearVelocity;
}

/*
================
idPhysics_RigidBody::GetAngularVelocity
================
*/
/*
====================
[EN] GetAngularVelocity: computes world angular velocity = I_world^-1 * L_ang,
     where I_world^-1 = R^T * inverseInertiaTensor * R. Original quirk: returns
     a reference to a function-local static vector shared by all calls/bodies.
[RU] GetAngularVelocity: вычисляет мировую угловую скорость = I_world^-1 * L_ang,
     где I_world^-1 = R^T * inverseInertiaTensor * R. Особенность оригинала:
     возвращает ссылку на статический локальный вектор, общий для всех вызовов/тел.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] Reference to a shared static angular velocity vector. [RU] Ссылка на общий статический вектор угловой скорости.
====================
*/
const idVec3 &idPhysics_RigidBody::GetAngularVelocity( int id ) const {
	// [EN] curAngularVelocity: function-local static result vector (original quirk).
	// [RU] curAngularVelocity: статический локальный вектор результата (особенность оригинала).
	static idVec3 curAngularVelocity;
	// [EN] inverseWorldInertiaTensor: inverse inertia tensor in world space.
	// [RU] inverseWorldInertiaTensor: обратный тензор инерции в мировых координатах.
	idMat3 inverseWorldInertiaTensor;

	inverseWorldInertiaTensor = current.i.orientation.Transpose() * inverseInertiaTensor * current.i.orientation;
	curAngularVelocity = inverseWorldInertiaTensor * current.i.angularMomentum;
	return curAngularVelocity;
}

/*
================
idPhysics_RigidBody::ClipTranslation
================
*/
/*
====================
[EN] ClipTranslation: traces the body's clip model translated by translation.
     If model is given, traces against that model only (TranslationModel);
     otherwise traces against the whole clip world using this body's clipMask.
[RU] ClipTranslation: трассирует клип-модель тела, сдвинутую на translation.
     Если задана model — трассировка только по ней (TranslationModel); иначе по
     всему клип-миру с clipMask этого тела.
@param results [EN] Output trace result. [RU] Выходной результат трассировки.
@param translation [EN] Translation to test. [RU] Проверяемое перемещение.
@param model [EN] Optional other clip model (NULL = world). [RU] Необязательная другая клип-модель (NULL = мир).
====================
*/
void idPhysics_RigidBody::ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const {
	if ( model ) {
		gameLocal.clip.TranslationModel( results, clipModel->GetOrigin(), clipModel->GetOrigin() + translation,
											clipModel, clipModel->GetAxis(), clipMask,
											model->Handle(), model->GetOrigin(), model->GetAxis() );
	}
	else {
		gameLocal.clip.Translation( results, clipModel->GetOrigin(), clipModel->GetOrigin() + translation,
											clipModel, clipModel->GetAxis(), clipMask, self );
	}
}

/*
================
idPhysics_RigidBody::ClipRotation
================
*/
/*
====================
[EN] ClipRotation: traces the body's clip model rotated by rotation. If model
     is given, tests against that model (RotationModel); otherwise against the
     clip world using this body's clipMask.
[RU] ClipRotation: трассирует клип-модель тела, повёрнутую на rotation. Если
     задана model — проверка по ней (RotationModel); иначе по клип-миру с
     clipMask этого тела.
@param results [EN] Output trace result. [RU] Выходной результат трассировки.
@param rotation [EN] Rotation to test. [RU] Проверяемое вращение.
@param model [EN] Optional other clip model (NULL = world). [RU] Необязательная другая клип-модель (NULL = мир).
====================
*/
void idPhysics_RigidBody::ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const {
	if ( model ) {
		gameLocal.clip.RotationModel( results, clipModel->GetOrigin(), rotation,
											clipModel, clipModel->GetAxis(), clipMask,
											model->Handle(), model->GetOrigin(), model->GetAxis() );
	}
	else {
		gameLocal.clip.Rotation( results, clipModel->GetOrigin(), rotation,
											clipModel, clipModel->GetAxis(), clipMask, self );
	}
}

/*
================
idPhysics_RigidBody::ClipContents
================
*/
/*
====================
[EN] ClipContents: checks what contents exist at the body's current clip model
     pose. With model it checks overlap against that model (ContentsModel with
     contents mask -1); without it queries world contents (Contents with NULL
     self / entity filter).
[RU] ClipContents: проверяет, какое содержимое находится в текущей позе
     клип-модели тела. С model — проверка пересечения с этой моделью
     (ContentsModel с маской -1); без неё — запрос содержимого мира (Contents с
     NULL в качестве фильтра сущности).
@param model [EN] Optional other clip model (NULL = world). [RU] Необязательная другая клип-модель (NULL = мир).
@return [EN] Contents bitmask at the body's pose. [RU] Битовая маска содержимого в позе тела.
====================
*/
int idPhysics_RigidBody::ClipContents( const idClipModel *model ) const {
	if ( model ) {
		return gameLocal.clip.ContentsModel( clipModel->GetOrigin(), clipModel, clipModel->GetAxis(), -1,
									model->Handle(), model->GetOrigin(), model->GetAxis() );
	}
	else {
		return gameLocal.clip.Contents( clipModel->GetOrigin(), clipModel, clipModel->GetAxis(), -1, NULL );
	}
}

/*
================
idPhysics_RigidBody::DisableClip
================
*/
/*
====================
[EN] DisableClip: disables the clip model (it stays linked but stops
     generating collisions/traces).
[RU] DisableClip: отключает клип-модель (остаётся привязанной, но перестаёт
     участвовать в столкновениях/трассировках).
====================
*/
void idPhysics_RigidBody::DisableClip( void ) {
	clipModel->Disable();
}

/*
================
idPhysics_RigidBody::EnableClip
================
*/
/*
====================
[EN] EnableClip: re-enables the clip model.
[RU] EnableClip: снова включает клип-модель.
====================
*/
void idPhysics_RigidBody::EnableClip( void ) {
	clipModel->Enable();
}

/*
================
idPhysics_RigidBody::UnlinkClip
================
*/
/*
====================
[EN] UnlinkClip: removes the clip model from the clip world (no traces/collisions
     see it until LinkClip()).
[RU] UnlinkClip: убирает клип-модель из клип-мира (трассировки/столкновения не
     видят её до LinkClip()).
====================
*/
void idPhysics_RigidBody::UnlinkClip( void ) {
	clipModel->Unlink();
}

/*
================
idPhysics_RigidBody::LinkClip
================
*/
/*
====================
[EN] LinkClip: links the clip model into the clip world at current world origin
     and orientation (uses clipModel->GetId() as owner id).
[RU] LinkClip: привязывает клип-модель к клип-миру в текущих мировых начале и
     ориентации (использует clipModel->GetId() как id владельца).
====================
*/
void idPhysics_RigidBody::LinkClip( void ) {
	clipModel->Link( gameLocal.clip, self, clipModel->GetId(), current.i.position, current.i.orientation );
}

/*
================
idPhysics_RigidBody::EvaluateContacts
================
*/
/*
====================
[EN] EvaluateContacts: clears the contacts list, requests up to 10 contacts
     from the clip world in the direction of momentum + gravity (linear part)
     and angular momentum (angular part), shrinks the list to the returned count,
     notifies contact entities via AddContactEntitiesForContacts() and returns
     whether any contact was found.
[RU] EvaluateContacts: очищает список контактов, запрашивает до 10 контактов
     из клип-мира в направлении импульса + гравитации (линейная часть) и
     углового импульса (угловая часть), ужимает список до возвращённого
     количества, уведомляет сущности контактов через
     AddContactEntitiesForContacts() и возвращает, найден ли хоть один контакт.
@return [EN] True if contacts.Num() != 0. [RU] True, если contacts.Num() != 0.
====================
*/
bool idPhysics_RigidBody::EvaluateContacts( void ) {
	// [EN] dir: 6-component direction vector: [0..2] linear contact direction,
	//      [3..5] angular contact direction.
	// [RU] dir: 6-компонентный вектор направления: [0..2] линейное направление
	//      контактов, [3..5] угловое направление контактов.
	idVec6 dir;
	// [EN] num: number of contacts actually returned by the clip world.
	// [RU] num: число контактов, реально возвращённых клип-миром.
	int num;

	// [EN] Clear old contacts, allocate room for up to 10 new ones (size kept
	//      fixed, false = don't shrink allocation), fill direction as
	//      momentum + dt*gravity*mass (predicting the next linear motion) and
	//      angular momentum, then normalize both halves.
	// [RU] Очищаем старые контакты, резервируем место до 10 новых (размер
	//      фиксирован, false = не ужимать выделение), задаём направление как
	//      импульс + dt*гравитация*масса (предсказание следующего движения) и
	//      угловой импульс, затем нормализуем обе половины.
	// [EN] Request contacts with CONTACT_EPSILON tolerance, resize to actual count,
	//      register hit entities and report whether any contact exists.
	// [RU] Запрашиваем контакты с допуском CONTACT_EPSILON, ужимаем до реального
	//      числа, регистрируем задетые сущности и сообщаем, есть ли контакты.
	ClearContacts();

	contacts.SetNum( 10, false );

	// [EN] Linear contact direction = linearMomentum + lastTimeStep * gravity * mass.
	// [RU] Линейное направление контактов = linearMomentum + lastTimeStep * gravity * mass.
	dir.SubVec3(0) = current.i.linearMomentum + current.lastTimeStep * gravityVector * mass;
	dir.SubVec3(1) = current.i.angularMomentum;
	dir.SubVec3(0).Normalize();
	dir.SubVec3(1).Normalize();
	// [EN] Query the clip world for contacts; num receives the found count.
	// [RU] Запрос контактов в клип-мире; num получает найденное количество.
	num = gameLocal.clip.Contacts( &contacts[0], 10, clipModel->GetOrigin(),
					dir, CONTACT_EPSILON, clipModel, clipModel->GetAxis(), clipMask, self );
	contacts.SetNum( num, false );

	AddContactEntitiesForContacts();

	return ( contacts.Num() != 0 );
}

/*
================
idPhysics_RigidBody::SetPushed
================
*/
/*
====================
[EN] SetPushed: computes how fast the body was pushed between saved and current
     states: linear push velocity += deltaPosition / dt, angular push velocity
     += rotation axis * (-angle in radians) / dt, stored in current.pushVelocity
     (sub-vectors 0 and 1). deltaTime is in milliseconds (converted via M_MS2SEC).
     Original remarks: the rotation is computed as (saved.orientation *
     current.orientation).ToRotation() — saved multiplied by current rather than
     the relative rotation — and the original comment mentions "af" (articulated
     figure), a leftover from shared AF code. Both kept as original behavior.
[RU] SetPushed: вычисляет, как быстро тело толкнули между состояниями saved и
     current: линейная скорость толчка += deltaPosition / dt, угловая += ось
     вращения * (-угол в радианах) / dt, сохраняется в current.pushVelocity
     (подвекторы 0 и 1). deltaTime в миллисекундах (перевод через M_MS2SEC).
     Замечания оригинала: поворот считается как (saved.orientation *
     current.orientation).ToRotation() — saved умножается на current, а не
     относительный поворот; исходный комментарий упоминает "af" (articulated
     figure, сочленённая фигура) — наследие общего кода AF. Сохранено как в оригинале.
@param deltaTime [EN] Time in milliseconds over which the push occurred. [RU] Время в миллисекундах, за которое произошёл толчок.
====================
*/
void idPhysics_RigidBody::SetPushed( int deltaTime ) {
	// [EN] rotation: rotation between saved and current orientations (original
	//      formula: saved * current, not saved * current^T).
	// [RU] rotation: поворот между ориентациями saved и current (оригинальная
	//      формула: saved * current, а не saved * current^T).
	idRotation rotation;

	rotation = ( saved.i.orientation * current.i.orientation ).ToRotation();

	// [EN] Original comment: "velocity with which the af is pushed". "af" means
	//      articulated figure; this rigid body reuses the pushVelocity fields for
	//      pusher tracking. Linear: dPos / dt; angular: axis * -angle(rad) / dt.
	// [RU] Перевод исходного комментария: «скорость, с которой толкают af». "af" —
	//      сочленённая фигура (articulated figure); твёрдое тело переиспользует
	//      поля pushVelocity для учёта толкателя. Линейная: dPos / dt; угловая:
	//      ось * -угол(рад) / dt.
	// velocity with which the af is pushed
	current.pushVelocity.SubVec3(0) += ( current.i.position - saved.i.position ) / ( deltaTime * idMath::M_MS2SEC );
	current.pushVelocity.SubVec3(1) += rotation.GetVec() * -DEG2RAD( rotation.GetAngle() ) / ( deltaTime * idMath::M_MS2SEC );
}

/*
================
idPhysics_RigidBody::GetPushedLinearVelocity
================
*/
/*
====================
[EN] GetPushedLinearVelocity: returns the linear velocity stored by SetPushed()
     (current.pushVelocity[0..2]). id is ignored.
[RU] GetPushedLinearVelocity: возвращает линейную скорость, записанную
     SetPushed() (current.pushVelocity[0..2]). id игнорируется.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] Reference to the linear push velocity sub-vector. [RU] Ссылка на подвектор линейной скорости толчка.
====================
*/
const idVec3 &idPhysics_RigidBody::GetPushedLinearVelocity( const int id ) const {
	return current.pushVelocity.SubVec3(0);
}

/*
================
idPhysics_RigidBody::GetPushedAngularVelocity
================
*/
/*
====================
[EN] GetPushedAngularVelocity: returns the angular velocity stored by
     SetPushed() (current.pushVelocity[3..5]). id is ignored.
[RU] GetPushedAngularVelocity: возвращает угловую скорость, записанную
     SetPushed() (current.pushVelocity[3..5]). id игнорируется.
@param id [EN] Clip model index (ignored). [RU] Индекс клип-модели (игнорируется).
@return [EN] Reference to the angular push velocity sub-vector. [RU] Ссылка на подвектор угловой скорости толчка.
====================
*/
const idVec3 &idPhysics_RigidBody::GetPushedAngularVelocity( const int id ) const {
	return current.pushVelocity.SubVec3(1);
}

/*
================
idPhysics_RigidBody::SetMaster
================
*/
/*
====================
[EN] SetMaster: attaches the body to a master entity (if not already attached):
     converts the current world pose into master-local localOrigin/localAxis
     (localAxis optionally includes master rotation), sets hasMaster/isOrientated
     and clears contacts. Passing master == NULL detaches an attached body and
     activates it; the world pose is left as the last computed one. Repeated
     calls with a non-NULL master while attached do nothing.
[RU] SetMaster: прикрепляет тело к master-сущности (если ещё не прикреплено):
     переводит текущую мировую позу в локальные у master localOrigin/localAxis
     (localAxis при orientated учитывает поворот master), ставит
     hasMaster/isOrientated и очищает контакты. master == NULL отсоединяет
     привязанное тело и активирует его; мировая поза остаётся последней
     вычисленной. Повторные вызовы с non-NULL master при уже установленной
     привязке ничего не делают.
@param master [EN] Master entity, or NULL to detach. [RU] Master-сущность или NULL для отсоединения.
@param orientated [EN] True if the body should inherit master rotation. [RU] True, если тело наследует поворот master.
====================
*/
void idPhysics_RigidBody::SetMaster( idEntity *master, const bool orientated ) {
	// [EN] masterOrigin: master's world origin (only when attaching).
	// [RU] masterOrigin: мировое начало master (только при прикреплении).
	idVec3 masterOrigin;
	// [EN] masterAxis: master's world orientation (only when attaching).
	// [RU] masterAxis: мировая ориентация master (только при прикреплении).
	idMat3 masterAxis;

	if ( master ) {
		if ( !hasMaster ) {
			// [EN] Original comment: "transform from world space to master space".
			//      position_local = (pos_world - masterOrigin) * masterAxis^T;
			//      if orientated: orientation_local = R * masterAxis^T, else R.
			// [RU] Перевод исходного комментария: «преобразовать из мирового
			//      пространства в пространство master».
			//      position_local = (pos_world - masterOrigin) * masterAxis^T;
			//      при orientated: orientation_local = R * masterAxis^T, иначе R.
			// transform from world space to master space
			self->GetMasterPosition( masterOrigin, masterAxis );
			current.localOrigin = ( current.i.position - masterOrigin ) * masterAxis.Transpose();
			if ( orientated ) {
				current.localAxis = current.i.orientation * masterAxis.Transpose();
			}
			else {
				current.localAxis = current.i.orientation;
			}
			hasMaster = true;
			isOrientated = orientated;
			ClearContacts();
		}
	}
	else {
		if ( hasMaster ) {
			hasMaster = false;
			Activate();
		}
	}
}

/*
====================
[EN] Network snapshot quantization constants (file-local definitions; only the
     RB_VELOCITY_* four are declared extern in the header):
     - RB_VELOCITY_MAX: 16000 units/sec maximum velocity magnitude;
     - RB_VELOCITY_TOTAL_BITS: 16 bits allocated for each velocity value;
     - RB_VELOCITY_EXPONENT_BITS: exponent bits needed for RB_VELOCITY_MAX;
     - RB_VELOCITY_MANTISSA_BITS: remaining mantissa bits (16 - 1 sign - exp);
     - RB_MOMENTUM_MAX: 1e20 maximum momentum magnitude;
     - RB_MOMENTUM_TOTAL_BITS: 16 bits per momentum component;
     - RB_MOMENTUM_EXPONENT_BITS: exponent bits for RB_MOMENTUM_MAX;
     - RB_MOMENTUM_MANTISSA_BITS: remaining mantissa bits;
     - RB_FORCE_MAX: 1e20 maximum force/torque magnitude;
     - RB_FORCE_TOTAL_BITS: 16 bits per force/torque component;
     - RB_FORCE_EXPONENT_BITS: exponent bits for RB_FORCE_MAX;
     - RB_FORCE_MANTISSA_BITS: remaining mantissa bits.
[RU] Константы квантования сетевых снапшотов (определения в этом файле; в
     заголовке extern объявлены только четыре RB_VELOCITY_*):
     - RB_VELOCITY_MAX: максимум скорости 16000 юнитов/с;
     - RB_VELOCITY_TOTAL_BITS: 16 бит на каждое значение скорости;
     - RB_VELOCITY_EXPONENT_BITS: биты экспоненты для RB_VELOCITY_MAX;
     - RB_VELOCITY_MANTISSA_BITS: оставшиеся биты мантиссы (16 - 1 знак - exp);
     - RB_MOMENTUM_MAX: максимум импульса 1e20;
     - RB_MOMENTUM_TOTAL_BITS: 16 бит на компоненту импульса;
     - RB_MOMENTUM_EXPONENT_BITS: биты экспоненты для RB_MOMENTUM_MAX;
     - RB_MOMENTUM_MANTISSA_BITS: оставшиеся биты мантиссы;
     - RB_FORCE_MAX: максимум силы/момента 1e20;
     - RB_FORCE_TOTAL_BITS: 16 бит на компоненту силы/момента;
     - RB_FORCE_EXPONENT_BITS: биты экспоненты для RB_FORCE_MAX;
     - RB_FORCE_MANTISSA_BITS: оставшиеся биты мантиссы.
====================
*/
// [EN] Maximum encoded velocity for snapshots (16000 units/sec).
// [RU] Максимальная кодируемая скорость в снапшотах (16000 юнитов/с).
const float	RB_VELOCITY_MAX				= 16000;
// [EN] Total bits per quantized velocity component (16).
// [RU] Всего бит на квантованную компоненту скорости (16).
const int	RB_VELOCITY_TOTAL_BITS		= 16;
// [EN] Exponent bits derived from RB_VELOCITY_MAX (+1 sign bit).
// [RU] Биты экспоненты из RB_VELOCITY_MAX (+1 бит знака).
const int	RB_VELOCITY_EXPONENT_BITS	= idMath::BitsForInteger( idMath::BitsForFloat( RB_VELOCITY_MAX ) ) + 1;
// [EN] Mantissa bits left for velocity components.
// [RU] Оставшиеся биты мантиссы для компонент скорости.
const int	RB_VELOCITY_MANTISSA_BITS	= RB_VELOCITY_TOTAL_BITS - 1 - RB_VELOCITY_EXPONENT_BITS;
// [EN] Maximum encoded momentum magnitude (1e20); not declared in header.
// [RU] Максимальная кодируемая величина импульса (1e20); не объявлена в заголовке.
const float	RB_MOMENTUM_MAX				= 1e20f;
// [EN] Total bits per quantized momentum component (16).
// [RU] Всего бит на квантованную компоненту импульса (16).
const int	RB_MOMENTUM_TOTAL_BITS		= 16;
// [EN] Exponent bits derived from RB_MOMENTUM_MAX.
// [RU] Биты экспоненты из RB_MOMENTUM_MAX.
const int	RB_MOMENTUM_EXPONENT_BITS	= idMath::BitsForInteger( idMath::BitsForFloat( RB_MOMENTUM_MAX ) ) + 1;
// [EN] Mantissa bits left for momentum components.
// [RU] Оставшиеся биты мантиссы для компонент импульса.
const int	RB_MOMENTUM_MANTISSA_BITS	= RB_MOMENTUM_TOTAL_BITS - 1 - RB_MOMENTUM_EXPONENT_BITS;
// [EN] Maximum encoded force/torque magnitude (1e20); not declared in header.
// [RU] Максимальная кодируемая величина силы/момента (1e20); не объявлена в заголовке.
const float	RB_FORCE_MAX				= 1e20f;
// [EN] Total bits per quantized force/torque component (16).
// [RU] Всего бит на квантованную компоненту силы/момента (16).
const int	RB_FORCE_TOTAL_BITS			= 16;
// [EN] Exponent bits derived from RB_FORCE_MAX.
// [RU] Биты экспоненты из RB_FORCE_MAX.
const int	RB_FORCE_EXPONENT_BITS		= idMath::BitsForInteger( idMath::BitsForFloat( RB_FORCE_MAX ) ) + 1;
// [EN] Mantissa bits left for force/torque components.
// [RU] Оставшиеся биты мантиссы для компонент силы/момента.
const int	RB_FORCE_MANTISSA_BITS		= RB_FORCE_TOTAL_BITS - 1 - RB_FORCE_EXPONENT_BITS;

/*
================
idPhysics_RigidBody::WriteToSnapshot
================
*/
/*
====================
[EN] WriteToSnapshot: serializes the dynamic rigid body state into a network
     delta message (idBitMsgDelta) for client-side prediction/interpolation:
     rest time (as long), position components, orientation as idCQuat (3-float
     compressed unit quaternion), quantized momenta, delta-encoded local origin
     and local quaternion, plus delta-from-zero quantized push velocity and
     external force/torque using the RB_* quantization bit constants.
[RU] WriteToSnapshot: записывает динамическое состояние твёрдого тела в сетевое
     дельта-сообщение (idBitMsgDelta) для клиентского предсказания/интерполяции:
     время покоя (long), компоненты позиции, ориентацию как idCQuat (сжатый
     единичный кватернион из 3 float), квантованные импульсы, дельта-кодированные
     локальные начало и кватернион, а также квантованные от нуля pushVelocity и
     внешние силу/момент с битовыми константами RB_*.
@param msg [EN] Output delta bit message. [RU] Выходное дельта-битовое сообщение.
====================
*/
void idPhysics_RigidBody::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// [EN] quat: compressed world orientation (idCQuat stores x,y,z of a unit
	//      quaternion, w is reconstructed); localQuat: compressed localAxis.
	// [RU] quat: сжатая мировая ориентация (idCQuat хранит x,y,z единичного
	//      кватерниона, w восстанавливается); localQuat: сжатый localAxis.
	idCQuat quat, localQuat;

	quat = current.i.orientation.ToCQuat();
	localQuat = current.localAxis.ToCQuat();

	msg.WriteLong( current.atRest );
	msg.WriteFloat( current.i.position[0] );
	msg.WriteFloat( current.i.position[1] );
	msg.WriteFloat( current.i.position[2] );
	msg.WriteFloat( quat.x );
	msg.WriteFloat( quat.y );
	msg.WriteFloat( quat.z );
	// [EN] Quantized momentum components (RB_MOMENTUM_EXPONENT_BITS /
	//      RB_MOMENTUM_MANTISSA_BITS).
	// [RU] Квантованные компоненты импульса (RB_MOMENTUM_EXPONENT_BITS /
	//      RB_MOMENTUM_MANTISSA_BITS).
	msg.WriteFloat( current.i.linearMomentum[0], RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	msg.WriteFloat( current.i.linearMomentum[1], RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	msg.WriteFloat( current.i.linearMomentum[2], RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	msg.WriteFloat( current.i.angularMomentum[0], RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	msg.WriteFloat( current.i.angularMomentum[1], RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	msg.WriteFloat( current.i.angularMomentum[2], RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	// [EN] Local origin/axis are written as deltas relative to world position and
	//      quaternion (usually close to them); pushVelocity and external force/
	//      torque are deltas from 0.0f with velocity/force bit allocations.
	// [RU] Локальные начало/ось пишутся дельтой от мировой позиции и кватерниона
	//      (обычно близки к ним); pushVelocity и внешние сила/момент — дельты от
	//      0.0f с разрядностью скорости/силы.
	msg.WriteDeltaFloat( current.i.position[0], current.localOrigin[0] );
	msg.WriteDeltaFloat( current.i.position[1], current.localOrigin[1] );
	msg.WriteDeltaFloat( current.i.position[2], current.localOrigin[2] );
	msg.WriteDeltaFloat( quat.x, localQuat.x );
	msg.WriteDeltaFloat( quat.y, localQuat.y );
	msg.WriteDeltaFloat( quat.z, localQuat.z );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[0], RB_VELOCITY_EXPONENT_BITS, RB_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[1], RB_VELOCITY_EXPONENT_BITS, RB_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[2], RB_VELOCITY_EXPONENT_BITS, RB_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.externalForce[0], RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.externalForce[1], RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.externalForce[2], RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.externalTorque[0], RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.externalTorque[1], RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.externalTorque[2], RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
}

/*
================
idPhysics_RigidBody::ReadFromSnapshot
================
*/
/*
====================
[EN] ReadFromSnapshot: inverse of WriteToSnapshot. Reads all fields in the same
     order, reconstructs orientation and localAxis matrices from idCQuat and
     relinks the clip model (if present) at the received pose. Does not call
     Activate() or touch saved state/contact list.
[RU] ReadFromSnapshot: обратная к WriteToSnapshot. Читает все поля в том же
     порядке, восстанавливает матрицы ориентации и localAxis из idCQuat и
     перепривязывает клип-модель (если есть) в полученной позе. Не вызывает
     Activate() и не трогает saved/список контактов.
@param msg [EN] Input delta bit message. [RU] Входное дельта-битовое сообщение.
====================
*/
void idPhysics_RigidBody::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	// [EN] quat: received compressed world orientation; localQuat: received
	//      compressed localAxis.
	// [RU] quat: полученная сжатая мировая ориентация; localQuat: полученный
	//      сжатый localAxis.
	idCQuat quat, localQuat;

	current.atRest = msg.ReadLong();
	current.i.position[0] = msg.ReadFloat();
	current.i.position[1] = msg.ReadFloat();
	current.i.position[2] = msg.ReadFloat();
	quat.x = msg.ReadFloat();
	quat.y = msg.ReadFloat();
	quat.z = msg.ReadFloat();
	current.i.linearMomentum[0] = msg.ReadFloat( RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	current.i.linearMomentum[1] = msg.ReadFloat( RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	current.i.linearMomentum[2] = msg.ReadFloat( RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	current.i.angularMomentum[0] = msg.ReadFloat( RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	current.i.angularMomentum[1] = msg.ReadFloat( RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	current.i.angularMomentum[2] = msg.ReadFloat( RB_MOMENTUM_EXPONENT_BITS, RB_MOMENTUM_MANTISSA_BITS );
	// [EN] Read delta-encoded local origin/axis relative to world position/quat,
	//      then quantized pushVelocity, externalForce and externalTorque from 0.0f.
	// [RU] Читаем дельта-локальные начало/ось относительно мировой позиции/квата,
	//      затем квантованные pushVelocity, externalForce и externalTorque от 0.0f.
	current.localOrigin[0] = msg.ReadDeltaFloat( current.i.position[0] );
	current.localOrigin[1] = msg.ReadDeltaFloat( current.i.position[1] );
	current.localOrigin[2] = msg.ReadDeltaFloat( current.i.position[2] );
	localQuat.x = msg.ReadDeltaFloat( quat.x );
	localQuat.y = msg.ReadDeltaFloat( quat.y );
	localQuat.z = msg.ReadDeltaFloat( quat.z );
	current.pushVelocity[0] = msg.ReadDeltaFloat( 0.0f, RB_VELOCITY_EXPONENT_BITS, RB_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[1] = msg.ReadDeltaFloat( 0.0f, RB_VELOCITY_EXPONENT_BITS, RB_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[2] = msg.ReadDeltaFloat( 0.0f, RB_VELOCITY_EXPONENT_BITS, RB_VELOCITY_MANTISSA_BITS );
	current.externalForce[0] = msg.ReadDeltaFloat( 0.0f, RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	current.externalForce[1] = msg.ReadDeltaFloat( 0.0f, RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	current.externalForce[2] = msg.ReadDeltaFloat( 0.0f, RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	current.externalTorque[0] = msg.ReadDeltaFloat( 0.0f, RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	current.externalTorque[1] = msg.ReadDeltaFloat( 0.0f, RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );
	current.externalTorque[2] = msg.ReadDeltaFloat( 0.0f, RB_FORCE_EXPONENT_BITS, RB_FORCE_MANTISSA_BITS );

	// [EN] Convert compressed quaternions back to 3x3 matrices; relink the clip
	//      model at the new pose when it exists (guarded against NULL).
	// [RU] Переводим сжатые кватернионы обратно в матрицы 3x3; перепривязываем
	//      клип-модель в новой позе, если она есть (с проверкой на NULL).
	current.i.orientation = quat.ToMat3();
	current.localAxis = localQuat.ToMat3();

	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, clipModel->GetId(), current.i.position, current.i.orientation );
	}
}
