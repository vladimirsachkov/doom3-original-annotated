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

// [EN] Include guard macro __GAME_MOVEABLE_H__: prevents this header from being included more than once in one translation unit.
// [RU] Include guard macro __GAME_MOVEABLE_H__: макрос защиты от повторного включения заголовка в одной единице трансляции.
#ifndef __GAME_MOVEABLE_H__
#define __GAME_MOVEABLE_H__

/*
===============================================================================
[EN] File overview (Moveable.h): entities driven by idPhysics_RigidBody.
	 - idMoveable: generic rigid body (barrels, crates, debris). Has health,
	   optional damage on impact, bounce sound/fx throttling and an optional
	   initial spline path.
	 - idBarrel: idMoveable that fakes rolling of a cylindrical barrel by
	   adding a visual-only extra rotation about the barrel axis.
	 - idExplodingBarrel: idBarrel that can burn for a while and then explode
	   (radius damage, debris, smoke, respawn).
	 Terms: spawnargs = key/value dictionary attached to every entity from the
	 map/entityDef; snapshot = compact network state sent to clients;
	 trace_t = collision trace result passed to Collide(); rigid body =
	 physics model integrating translation + rotation from forces.

[RU] Обзор файла (Moveable.h): сущности на физике твёрдого тела
	 (idPhysics_RigidBody).
	 - idMoveable: обычное твёрдое тело (бочки, ящики, обломки). Имеет здоровье,
	   дополнительный урон при ударе, ограничение частоты звука отскока/эффекта
	   и необязательный начальный сплайн-путь.
	 - idBarrel: idMoveable, имитирующий качение цилиндрической бочки
	   визуально дополнительным поворотом вокруг оси бочки.
	 - idExplodingBarrel: idBarrel, который может гореть и взорваться
	   (радиусный урон, обломки, дым, респаун).
	 Термины: spawnargs — словарь ключ/значение, прикреплённый к каждой
	 сущности из карты/entityDef; снапшот (snapshot) — компактное сетевое
	 состояние для клиентов; trace_t — результат столкновения/трассировки,
	 передаваемый в Collide(); твёрдое тело (rigid body) — физическая модель,
	 интегрирующая движение и вращение под действием сил.
===============================================================================
*/
/*
===============================================================================

  Entity using rigid body physics.

===============================================================================
*/

// [EN] EV_BecomeNonSolid: event definition (defined in Moveable.cpp) that switches a moveable to non-solid (CONTENTS_CORPSE|CONTENTS_RENDERMODEL); fired by scripts/events.
// [RU] EV_BecomeNonSolid: определение события (в Moveable.cpp), переводящего moveable в не-твёрдое состояние (CONTENTS_CORPSE|CONTENTS_RENDERMODEL); вызывается скриптами/событиями.
extern const idEventDef EV_BecomeNonSolid;
// [EN] EV_IsAtRest: event definition (Moveable.cpp) that queries the rigid body and returns 1 via idThread::ReturnInt() if it is at rest, 0 otherwise.
// [RU] EV_IsAtRest: определение события (Moveable.cpp), опрашивающее твёрдое тело и возвращающее 1 через idThread::ReturnInt(), если оно покоится, иначе 0.
extern const idEventDef EV_IsAtRest;

/*
===============================================================================
[EN] idMoveable: generic entity simulated by idPhysics_RigidBody. Spawned
	 from a map/entityDef with spawnargs like "model"/"clipmodel", "density",
	 "friction", "bouncyness", "health", "def_damage", "broken", "explode",
	 "unbindondeath", "allowStep", "nonsolid", "owner", "init_velocity".
	 Lifecycle: Spawn() builds the trace model and physics; Think() advances
	 the optional initial spline; Collide() is called by the physics system on
	 impacts; Killed() handles destruction; snapshots replicate physics state.

[RU] idMoveable: обычная сущность на физике idPhysics_RigidBody. Спавнится из
	 карты/entityDef со spawnargs вроде "model"/"clipmodel", "density",
	 "friction", "bouncyness", "health", "def_damage", "broken", "explode",
	 "unbindondeath", "allowStep", "nonsolid", "owner", "init_velocity".
	 Жизненный цикл: Spawn() строит trace-модель и физику; Think() двигает
	 необязательный начальный сплайн; Collide() зовётся физикой при ударах;
	 Killed() обрабатывает разрушение; снапшоты передают состояние физики.
===============================================================================
*/
class idMoveable : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idMoveable in the runtime class system
	     (macro untouched; enables saving, restoring and script type checks).
	[RU] CLASS_PROTOTYPE: регистрирует idMoveable в системе классов (макрос не
	     изменён; нужно для сохранений, загрузки и проверки типов в скриптах).
	====================
	*/
	CLASS_PROTOTYPE( idMoveable );

	/*
	====================
	[EN] idMoveable: constructor; initialises base entity fields (physics and
	     spawnargs are filled later by Spawn()).
	[RU] idMoveable: конструктор; инициализирует базовые поля сущности (физика
	     и spawnargs заполняются позже в Spawn()).
	====================
	*/
							idMoveable( void );
	/*
	====================
	[EN] ~idMoveable: destructor; releases the owned initialSpline via
	     idEntity/physics teardown (the spline pointer is deleted when the
	     path finishes or by the owning cleanup in Moveable.cpp).
	[RU] ~idMoveable: деструктор; освобождает принадлежащий initialSpline при
	     разрушении (сплайн удаляется по завершении пути либо при очистке в
	     Moveable.cpp).
	====================
	*/
							~idMoveable( void );

	/*
	====================
	[EN] Spawn: reads spawnargs (clip model, density, friction, bouncyness,
	     health, broken model, damage, mass, nodrop, noimpact/notPushable,
	     nonsolid, allowStep) and configures the rigid-body physics object;
	     queues EV_SetOwnerFromSpawnArgs.
	[RU] Spawn: читает spawnargs (клип-модель, плотность, трение, упругость,
	     здоровье, модель поломки, урон, массу, nodrop, noimpact/notPushable,
	     nonsolid, allowStep) и настраивает физику твёрдого тела; ставит в
	     очередь EV_SetOwnerFromSpawnArgs.
	====================
	*/
	void					Spawn( void );

	/*
	====================
	[EN] Save: writes moveable state (broken model, damage, collide fx, damage
	     velocities, initial spline, flags, timers) to a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает состояние moveable (модель поломки, урон, fx
	     столкновений, пороги скоростей урона, начальный сплайн, флаги,
	     таймеры) в сохранение.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads the state saved by Save() back, reattaches the initial
	     spline if present and re-posts delayed events.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает состояние, записанное Save(), привязывает обратно
	     начальный сплайн при наличии и заново ставит отложенные события.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Think: per-frame update; while TH_THINK is set it follows the initial
	     spline path and deactivates TH_THINK when the path ends, then calls
	     idEntity::Think().
	[RU] Think: покадровое обновление; пока выставлен TH_THINK, ведёт объект по
	     начальному сплайну и снимает TH_THINK по окончании пути, затем
	     вызывает idEntity::Think().
	====================
	*/
	virtual void			Think( void );

	/*
	====================
	[EN] Hide: hides the render entity and sets physics contents to 0 so the
	     object stops colliding while hidden.
	[RU] Hide: скрывает модель и выставляет содержимое физики в 0, чтобы
	     скрытый объект не сталкивался.
	====================
	*/
	virtual void			Hide( void );
	/*
	====================
	[EN] Show: shows the entity again and restores CONTENTS_SOLID unless the
	     spawnarg "nonsolid" is set.
	[RU] Show: снова показывает сущность и возвращает CONTENTS_SOLID, если не
	     задан spawnarg "nonsolid".
	====================
	*/
	virtual void			Show( void );

	/*
	====================
	[EN] AllowStep: tells AI/monster stepping logic whether monsters may step
	     on this object (spawnarg "allowStep", default true).
	     @return [EN] true if stepping on this moveable is allowed. [RU] true, если на этот объект разрешено наступать.
	[RU] AllowStep: сообщает логике шага монстров, можно ли наступать на этот
	     объект (spawnarg "allowStep", по умолчанию true).
	====================
	*/
	bool					AllowStep( void ) const;
	/*
	====================
	[EN] EnableDamage: enables or disables collision damage; if duration > 0
	     posts EV_EnableDamage after that many seconds to restore the flag.
	     @param enable [EN] true to allow collision damage, false to disable. [RU] true — разрешить урон при ударах, false — запретить.
	     @param duration [EN] seconds until the flag is reset (0 = permanent). [RU] секунды до сброса флага (0 = навсегда).
	[RU] EnableDamage: включает/выключает урон при столкновениях; если
	     duration > 0, через столько секунд ставит EV_EnableDamage для возврата
	     флага.
	====================
	*/
	void					EnableDamage( bool enable, float duration );
	/*
	====================
	[EN] Collide: physics callback on contact with another object; may play
	     the bounce sound, apply "def_damage" to the hit entity above
	     min/maxDamageVelocity and spawn "fx_collide". Original behavior:
	     always returns false.
	     @param collision [EN] trace result describing the contact (normal, point, entity). [RU] результат трассировки с контактом (нормаль, точка, сущность).
	     @param velocity [EN] linear velocity at impact in units/second. [RU] линейная скорость в момент удара (юниты/сек).
	     @return [EN] always false in original code. [RU] в оригинале всегда false.
	[RU] Collide: физический callback при контакте с другим объектом; может
	     проиграть звук отскока, нанести "def_damage" задетой сущности выше
	     min/maxDamageVelocity и запустить "fx_collide". В оригинале всегда
	     возвращает false.
	====================
	*/
	virtual bool			Collide( const trace_t &collision, const idVec3 &velocity );
	/*
	====================
	[EN] Killed: called when health drops to zero or below; unbinds from the
	     master if unbindOnDeath, swaps to brokenModel, schedules removal when
	     explode is set (1000 ms if no broken model), clears GUI, activates
	     targets and disables taking damage.
	     @param inflictor [EN] entity that caused the killing blow. [RU] сущность, нанёсшая смертельный удар.
	     @param attacker [EN] entity credited with the attack. [RU] сущность, засчитанная как атакующий.
	     @param damage [EN] final damage amount. [RU] итоговая величина урона.
	     @param dir [EN] direction of the killing hit. [RU] направление смертельного удара.
	     @param location [EN] hit location index / joint, or -1/INVALID_JOINT. [RU] индекс места попадания / сустав или -1/INVALID_JOINT.
	[RU] Killed: вызывается при падении здоровья до нуля и ниже; отвязывает от
	     мастера при unbindOnDeath, меняет модель на brokenModel, при explode
	     планирует удаление (через 1000 мс, если нет brokenModel), сбрасывает
	     GUI, активирует цели и запрещает дальнейший урон.
	====================
	*/
	virtual void			Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
	/*
	====================
	[EN] WriteToSnapshot: serialises the rigid-body physics state into the
	     network snapshot delta.
	     @param msg [EN] snapshot message being written. [RU] сообщение снапшота для записи.
	[RU] WriteToSnapshot: записывает состояние физики твёрдого тела в дельту
	     сетевого снапшота.
	====================
	*/
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads the physics state from a snapshot delta and
	     refreshes visuals if anything changed.
	     @param msg [EN] snapshot message being read. [RU] сообщение снапшота для чтения.
	[RU] ReadFromSnapshot: читает состояние физики из дельты снапшота и
	     обновляет визуал, если что-то изменилось.
	====================
	*/
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );

protected:
	// [EN] physicsObj: rigid-body physics object owned by this entity (mass, friction, bounce, velocity, collision clip model).
	// [RU] physicsObj: физический объект твёрдого тела (масса, трение, упругость, скорость, клип-модель столкновений).
	idPhysics_RigidBody		physicsObj;				// physics object
	// [EN] brokenModel: spawnarg "broken" model shown instead of the original when health reaches zero. Trailing note: model set when health drops down to or below zero.
	// [RU] brokenModel: модель из spawnarg "broken", подставляемая при нулевом здоровье. Исходный комментарий: model set when health drops down to or below zero.
	idStr					brokenModel;			// model set when health drops down to or below zero
	// [EN] damage: name of the damage definition ("def_damage") applied on hard impacts; empty means no impact damage. Trailing note: if > 0 apply damage to hit entities.
	// [RU] damage: имя определения урона ("def_damage"), применяемого при сильных ударах; пусто — урона нет. Исходный комментарий: if > 0 apply damage to hit entities.
	idStr					damage;					// if > 0 apply damage to hit entities
	// [EN] fxCollide: name of the effect entity ("fx_collide") spawned at the first contact point, rate-limited by nextCollideFxTime. Trailing note: fx system to start when collides with something.
	// [RU] fxCollide: имя эффекта ("fx_collide"), создаваемого в точке первого контакта; частота ограничена nextCollideFxTime. Исходный комментарий: fx system to start when collides with something.
	idStr					fxCollide;				// fx system to start when collides with something
	// [EN] nextCollideFxTime: gameLocal.time (milliseconds) before which fxCollide must not spawn again; set to time + 3500 on spawn. Trailing note: next time it is ok to spawn collision fx.
	// [RU] nextCollideFxTime: gameLocal.time (мс), до которого fxCollide не создаётся повторно; при срабатывании ставится time + 3500. Исходный комментарий: next time it is ok to spawn collision fx.
	int						nextCollideFxTime;		// next time it is ok to spawn collision fx
	// [EN] minDamageVelocity: minimum impact speed along the contact normal (units/second, spawnarg default 100) before impact damage applies. Trailing note: minimum velocity before moveable applies damage.
	// [RU] minDamageVelocity: минимальная скорость удара по нормали контакта (юниты/сек, spawnarg по умолчанию 100), ниже которой урон не наносится. Исходный комментарий: minimum velocity before moveable applies damage.
	float					minDamageVelocity;		// minimum velocity before moveable applies damage
	// [EN] maxDamageVelocity: impact speed (units/second, spawnarg default 200) at which damage scale reaches 1.0; between min and max it scales by sqrt. Trailing note: velocity at which the maximum damage is applied.
	// [RU] maxDamageVelocity: скорость удара (юниты/сек, spawnarg по умолчанию 200), при которой масштаб урона достигает 1.0; между min и max растёт как sqrt. Исходный комментарий: velocity at which the maximum damage is applied.
	float					maxDamageVelocity;		// velocity at which the maximum damage is applied
	// [EN] initialSpline: optional spline curve (from the entity's spline) moved uniformly in initialSplineTime ms; owned and deleted when finished. Trailing note: initial spline path the moveable follows.
	// [RU] initialSpline: необязательный сплайн (от сплайна сущности), равномерно проходимый за initialSplineTime мс; принадлежит объекту и удаляется по завершении. Исходный комментарий: initial spline path the moveable follows.
	idCurve_Spline<idVec3> *initialSpline;			// initial spline path the moveable follows
	// [EN] initialSplineDir: unit tangent of the spline at the start, rotated into the body's local space; used to compute angular velocity while following. Trailing note: initial relative direction along the spline path.
	// [RU] initialSplineDir: единичная касательная сплайна в начале, повёрнутая в локальное пространство тела; по ней считается угловая скорость при движении. Исходный комментарий: initial relative direction along the spline path.
	idVec3					initialSplineDir;		// initial relative direction along the spline path
	// [EN] explode: spawnarg "explode"; if true and no broken model is set, Killed() posts EV_Remove after 1000 ms. Trailing note: entity explodes when health drops down to or below zero.
	// [RU] explode: spawnarg "explode"; если true и модель поломки не задана, Killed() ставит EV_Remove через 1000 мс. Исходный комментарий: entity explodes when health drops down to or below zero.
	bool					explode;				// entity explodes when health drops down to or below zero
	// [EN] unbindOnDeath: spawnarg "unbindondeath"; if true Killed() calls Unbind() to detach from bind master. Trailing note: unbind from master when health drops down to or below zero.
	// [RU] unbindOnDeath: spawnarg "unbindondeath"; если true, Killed() вызывает Unbind() и отцепляет объект от мастера. Исходный комментарий: unbind from master when health drops down to or below zero.
	bool					unbindOnDeath;			// unbind from master when health drops down to or below zero
	// [EN] allowStep: spawnarg "allowStep" (default true); whether monsters may step onto this object. Trailing note: allow monsters to step on the object.
	// [RU] allowStep: spawnarg "allowStep" (по умолчанию true); можно ли монстрам наступать на объект. Исходный комментарий: allow monsters to step on the object.
	bool					allowStep;				// allow monsters to step on the object
	// [EN] canDamage: gate for impact damage; Spawn() sets it to false when spawnarg "damageWhenActive" is set, true otherwise; EnableDamage()/EV_EnableDamage toggle it. Trailing note: only apply damage when this is set.
	// [RU] canDamage: разрешение урона при ударах; Spawn() ставит false при spawnarg "damageWhenActive", иначе true; EnableDamage()/EV_EnableDamage переключают его. Исходный комментарий: only apply damage when this is set.
	bool					canDamage;				// only apply damage when this is set
	// [EN] nextDamageTime: gameLocal.time (ms) before which impact damage cannot be applied again; set to time + 1000 after a hit. Trailing note: next time the movable can hurt the player.
	// [RU] nextDamageTime: gameLocal.time (мс), до которого урон при ударе не повторяется; после удара ставится time + 1000. Исходный комментарий: next time the movable can hurt the player.
	int						nextDamageTime;			// next time the movable can hurt the player
	// [EN] nextSoundTime: gameLocal.time (ms) before which the bounce sound ("snd_bounce") is suppressed; set to time + 500 after playing. Trailing note: next time the moveable can make a sound.
	// [RU] nextSoundTime: gameLocal.time (мс), до которого звук отскока ("snd_bounce") не проигрывается; после звука ставится time + 500. Исходный комментарий: next time the moveable can make a sound.
	int						nextSoundTime;			// next time the moveable can make a sound

	/*
	====================
	[EN] GetRenderModelMaterial: returns renderEntity.customShader if set,
	     otherwise the shader of surface 0 of the current render model, or
	     NULL. Used to give the collision clip model a matching material.
	     @return [EN] material for the render model, or NULL if none. [RU] материал модели или NULL, если его нет.
	[RU] GetRenderModelMaterial: возвращает renderEntity.customShader, если он
	     задан, иначе шейдер поверхности 0 текущей модели рендера, либо NULL.
	     Нужен, чтобы клип-модель столкновений получила тот же материал.
	====================
	*/
	const idMaterial *		GetRenderModelMaterial( void ) const;
	/*
	====================
	[EN] BecomeNonSolid: switches physics contents to CONTENTS_CORPSE |
	     CONTENTS_RENDERMODEL so bullets still hit it but characters walk
	     through; also updates the clip mask.
	[RU] BecomeNonSolid: переключает содержимое физики на CONTENTS_CORPSE |
	     CONTENTS_RENDERMODEL, чтобы пули ещё попадали, а персонажи проходили
	     насквозь; заодно обновляет маску столкновений.
	====================
	*/
	void					BecomeNonSolid( void );
	/*
	====================
	[EN] InitInitialSpline: grabs the entity's spline, makes it uniform over
	     "initialSplineTime" ms (default 300), shifts it to startTime, stores
	     the starting local direction and activates TH_THINK.
	     @param startTime [EN] gameLocal.time (milliseconds) at which the spline starts. [RU] gameLocal.time (мс), с которого стартует сплайн.
	[RU] InitInitialSpline: берёт сплайн сущности, делает его равномерным на
	     "initialSplineTime" мс (по умолчанию 300), сдвигает на startTime,
	     запоминает начальное локальное направление и включает TH_THINK.
	====================
	*/
	void					InitInitialSpline( int startTime );
	/*
	====================
	[EN] FollowInitialSplinePath: if an initial spline exists and its end
	     time is in the future, sets linear and angular velocity toward the
	     spline sample for gameLocal.time and returns true; otherwise deletes
	     the spline and returns false.
	     @return [EN] true while still following the spline, false when done/absent. [RU] true, пока объект идёт по сплайну; false по завершении/отсутствии.
	[RU] FollowInitialSplinePath: если начальный сплайн есть и его конец ещё не
	     достигнут, задаёт линейную и угловую скорость к точке сплайна на
	     gameLocal.time и возвращает true; иначе удаляет сплайн и возвращает false.
	====================
	*/
	bool					FollowInitialSplinePath( void );

	/*
	====================
	[EN] Event_Activate: script/EV_Activate handler. Shows the entity, enables
	     impacts (unless "notPushable"), activates physics, applies spawnarg
	     initial velocities (optionally delayed via post events) and starts the
	     initial spline.
	     @param activator [EN] entity that activated this moveable. [RU] сущность, активировавшая объект.
	[RU] Event_Activate: обработчик скриптового EV_Activate. Показывает объект,
	     включает удары (если не "notPushable"), активирует физику, применяет
	     начальные скорости из spawnargs (при задержке — через события) и
	     запускает начальный сплайн.
	====================
	*/
	void					Event_Activate( idEntity *activator );
	/*
	====================
	[EN] Event_BecomeNonSolid: event wrapper that simply calls BecomeNonSolid().
	[RU] Event_BecomeNonSolid: обёртка события, просто вызывает BecomeNonSolid().
	====================
	*/
	void					Event_BecomeNonSolid( void );
	/*
	====================
	[EN] Event_SetOwnerFromSpawnArgs: reads "owner" spawnarg (an entity name),
	     finds that entity and sends EV_SetOwner to this entity (posted at
	     Spawn time so other entities already exist).
	[RU] Event_SetOwnerFromSpawnArgs: читает spawnarg "owner" (имя сущности),
	     находит её и отправляет этой сущности EV_SetOwner (вызывается из
	     Spawn, когда остальные сущности уже созданы).
	====================
	*/
	void					Event_SetOwnerFromSpawnArgs( void );
	/*
	====================
	[EN] Event_IsAtRest: event handler returning physicsObj.IsAtRest() to the
	     calling script thread via idThread::ReturnInt().
	[RU] Event_IsAtRest: обработчик события, возвращающий physicsObj.IsAtRest()
	     вызвавшему потоку скрипта через idThread::ReturnInt().
	====================
	*/
	void					Event_IsAtRest( void );
	/*
	====================
	[EN] Event_EnableDamage: event handler setting canDamage to (enable != 0).
	     @param enable [EN] 1.0 to enable impact damage, 0.0 to disable it. [RU] 1.0 — включить урон при ударах, 0.0 — выключить.
	[RU] Event_EnableDamage: обработчик события, ставящий canDamage в
	     (enable != 0).
	====================
	*/
	void					Event_EnableDamage( float enable );
};


/*
===============================================================================

  A barrel using rigid body physics. The barrel has special handling of
  the view model orientation to make it look like it rolls instead of slides.

===============================================================================
*/

/*
===============================================================================
[EN] idBarrel: a cylindrical idMoveable that looks like it rolls instead of
	 sliding. Physics is still a normal rigid body; BarrelThink() measures how
	 far the barrel moved along the ground versus how much it already rotated
	 about its cylinder axis, and builds a visual-only extra rotation matrix
	 (returned by GetPhysicsToVisualTransform()). Spawn() assumes a vertical
	 barrel (axis parallel to Z) and computes the radius from the X bounds.

[RU] idBarrel: цилиндрический idMoveable, который выглядит катящимся, а не
	 скользящим. Физика остаётся обычным твёрдым телом; BarrelThink() сравнивает
	 пройденное по земле расстояние с уже произошедшим поворотом вокруг оси
	 цилиндра и строит дополнительную визуальную матрицу поворота (её отдаёт
	 GetPhysicsToVisualTransform()). Spawn() считает бочку вертикальной (ось
	 параллельна Z) и вычисляет радиус по границам X.
===============================================================================
*/
class idBarrel : public idMoveable {

public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idBarrel in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idBarrel в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idBarrel );
	/*
	====================
	[EN] idBarrel: constructor. Sets radius = 1, barrelAxis = 0, zeroes
	     lastOrigin, identity lastAxis/additionalAxis, zero additionalRotation
	     and enables network sync for the barrel state.
	[RU] idBarrel: конструктор. Ставит radius = 1, barrelAxis = 0, обнуляет
	     lastOrigin, задаёт единичные lastAxis/additionalAxis, нулевой
	     additionalRotation и включает сетевую синхронизацию состояния бочки.
	====================
	*/
							idBarrel();

	/*
	====================
	[EN] Spawn: computes the barrel radius from the X size of physics bounds,
	     fixes barrelAxis = 2 (Z), records the initial origin/axis and resets
	     additional rotation.
	[RU] Spawn: вычисляет радиус бочки по размеру физических границ по X,
	     фиксирует barrelAxis = 2 (Z), запоминает начальные origin/axis и
	     сбрасывает дополнительный поворот.
	====================
	*/
	void					Spawn( void );

	/*
	====================
	[EN] Save: writes barrel visual-rolling state (radius, barrelAxis,
	     lastOrigin, lastAxis, additionalRotation, additionalAxis).
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает состояние визуального качения (radius, barrelAxis,
	     lastOrigin, lastAxis, additionalRotation, additionalAxis).
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads the barrel visual-rolling state written by Save().
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает состояние визуального качения, записанное Save().
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] BarrelThink: runs physics, and if the barrel moved on the ground
	     computes the difference between linear ground travel and rotation
	     about the cylinder axis; the excess is converted (degrees) into
	     additionalRotation and a new additionalAxis so the visual model
	     appears to roll. Updates lastOrigin/lastAxis and presents.
	[RU] BarrelThink: выполняет шаг физики и, если бочка двигалась по земле,
	     считает разницу между пройденным расстоянием и поворотом вокруг оси
	     цилиндра; избыток (в градусах) добавляется к additionalRotation и
	     пересчитывает additionalAxis, чтобы модель визуально катилась.
	     Обновляет lastOrigin/lastAxis и вызывает Present().
	====================
	*/
	void					BarrelThink( void );
	/*
	====================
	[EN] Think: follows the initial spline if TH_THINK is active, then always
	     runs BarrelThink().
	[RU] Think: ведёт объект по начальному сплайну при активном TH_THINK, затем
	     всегда вызывает BarrelThink().
	====================
	*/
	virtual void			Think( void );
	/*
	====================
	[EN] GetPhysicsToVisualTransform: offsets the render model relative to
	     physics: zero origin and the accumulated additionalAxis rotation.
	     @param origin [EN] output offset added to the physics origin (set to zero). [RU] выходное смещение к физическому origin (ставится в ноль).
	     @param axis [EN] output rotation matrix applied to the visual model (set to additionalAxis). [RU] выходная матрица поворота визуальной модели (ставится в additionalAxis).
	     @return [EN] always true (a transform is always provided). [RU] всегда true (преобразование задаётся всегда).
	[RU] GetPhysicsToVisualTransform: задаёт смещение модели рендера
	     относительно физики: нулевой origin и накопленный поворот additionalAxis.
	====================
	*/
	virtual bool			GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis );
	/*
	====================
	[EN] ClientPredictionThink: on network clients prediction simply calls
	     Think() so the visual rolling stays in sync.
	[RU] ClientPredictionThink: на сетевых клиентах предсказание просто вызывает
	     Think(), чтобы визуальное качение оставалось синхронным.
	====================
	*/
	virtual void			ClientPredictionThink( void );

private:
	// [EN] radius: barrel cylinder radius in game units, computed as half the X extent of the physics bounds. Trailing note: radius of barrel.
	// [RU] radius: радиус цилиндра бочки в игровых юнитах, половина размера физических границ по X. Исходный комментарий: radius of barrel.
	float					radius;					// radius of barrel
	// [EN] barrelAxis: axis index (0=X, 1=Y, 2=Z) the cylinder is parallel to; Spawn() always sets it to 2. Trailing note: one of the coordinate axes the barrel cylinder is parallel to.
	// [RU] barrelAxis: индекс оси (0=X, 1=Y, 2=Z), которой параллелен цилиндр; Spawn() всегда ставит 2. Исходный комментарий: one of the coordinate axes the barrel cylinder is parallel to.
	int						barrelAxis;				// one of the coordinate axes the barrel cylinder is parallel to
	// [EN] lastOrigin: physics origin (world units) at the previous BarrelThink() frame; used to measure ground travel. Trailing note: origin of the barrel the last think frame.
	// [RU] lastOrigin: физический origin (мировые юниты) на прошлом кадре BarrelThink(); по нему измеряется пройденное расстояние. Исходный комментарий: origin of the barrel the last think frame.
	idVec3					lastOrigin;				// origin of the barrel the last think frame
	// [EN] lastAxis: physics orientation matrix at the previous BarrelThink() frame; used to derive rotation about barrelAxis. Trailing note: axis of the barrel the last think frame.
	// [RU] lastAxis: матрица ориентации физики на прошлом кадре BarrelThink(); по ней вычисляется поворот вокруг barrelAxis. Исходный комментарий: axis of the barrel the last think frame.
	idMat3					lastAxis;				// axis of the barrel the last think frame
	// [EN] additionalRotation: accumulated visual-only extra roll angle in degrees about the barrel cylinder axis. Trailing note: additional rotation of the barrel about it's axis.
	// [RU] additionalRotation: накопленный только для визуала дополнительный угол качения в градусах вокруг оси цилиндра бочки. Исходный комментарий: additional rotation of the barrel about it's axis.
	float					additionalRotation;		// additional rotation of the barrel about it's axis
	// [EN] additionalAxis: rotation matrix built from additionalRotation; returned to the renderer as the visual-only transform. Trailing note: additional rotation axis.
	// [RU] additionalAxis: матрица поворота, построенная из additionalRotation; отдаётся рендеру как визуальное преобразование. Исходный комментарий: additional rotation axis.
	idMat3					additionalAxis;			// additional rotation axis
};


/*
===============================================================================

  A barrel using rigid body physics and special handling of the view model
  orientation to make it look like it rolls instead of slides. The barrel
  can burn and explode when damaged.

===============================================================================
*/

/*
===============================================================================
[EN] idExplodingBarrel: idBarrel that can burn and explode when damaged.
	 Lifecycle/state machine (explode_state_t):
	   NORMAL -> BURNING (Killed with "burn" > 0) -> EV_Explode after that
	   many seconds -> BURNEXPIRED -> Killed() actually explodes; or
	   NORMAL -> EXPLODING directly (Killed with burn <= 0 or Damage with
	   radius damage). Explosion hides the barrel, applies radius damage,
	   spawns debris, smoke/light and optionally respawns it at the captured
	   spawnOrigin/spawnAxis. Network event EVENT_EXPLODE triggers explosion
	   effects on clients.

[RU] idExplodingBarrel: idBarrel, который может гореть и взорваться от урона.
	 Жизненный цикл/автомат состояний (explode_state_t):
	   NORMAL -> BURNING (Killed при "burn" > 0) -> EV_Explode через указанное
	   число секунд -> BURNEXPIRED -> Killed() реально взрывает бочку; или
	   NORMAL -> EXPLODING напрямую (Killed при burn <= 0 либо Damage с
	   радиусным уроном). Взрыв скрывает бочку, наносит радиусный урон,
	   порождает обломки, дым/свет и при необходимости возрождает её в
	   сохранённых spawnOrigin/spawnAxis. Сетевое событие EVENT_EXPLODE
	   запускает эффекты взрыва на клиентах.
===============================================================================
*/
class idExplodingBarrel : public idBarrel {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idExplodingBarrel in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idExplodingBarrel в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idExplodingBarrel );

	/*
	====================
	[EN] idExplodingBarrel: constructor. Zeroes spawnOrigin/spawnAxis,
	     state = NORMAL, handles = -1, zeroed render entity/light structs and
	     timers.
	[RU] idExplodingBarrel: конструктор. Обнуляет spawnOrigin/spawnAxis,
	     state = NORMAL, хэндлы = -1, структуры render entity/light и таймеры.
	====================
	*/
							idExplodingBarrel();
	/*
	====================
	[EN] ~idExplodingBarrel: destructor. Frees the particle entity def and
	     point light def from the render world if their handles are valid.
	[RU] ~idExplodingBarrel: деструктор. Освобождает в мире рендера сущность
	     частиц и определение источника света, если их хэндлы действительны.
	====================
	*/
							~idExplodingBarrel();

	/*
	====================
	[EN] Spawn: reads "health" (default 5) and "time", enables damage, saves
	     the initial physics origin/axis for respawn, sets state NORMAL,
	     handles to -1 and clears render structures; then idBarrel::Spawn()
	     sets up barrel geometry (called by entity spawn chain).
	[RU] Spawn: читает "health" (по умолчанию 5) и "time", включает урон,
	     сохраняет начальные origin/axis физики для респауна, ставит state
	     NORMAL, хэндлы в -1 и очищает структуры рендера; затем idBarrel::Spawn()
	     настраивает геометрию бочки (вызывается цепочкой спавна сущности).
	====================
	*/
	void					Spawn( void );

	/*
	====================
	[EN] Save: writes spawn origin/axis, state, render handles, particle
	     render entity, light, timers and `time` to a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает начальные origin/axis, состояние, хэндлы рендера,
	     render entity частиц, свет, таймеры и `time` в сохранение.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads back everything written by Save().
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает обратно всё, что записано в Save().
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Think: runs BarrelThink() then updates the burning light fade
	     (250 ms ramp based on lightTime) or frees it after it expires; on the
	     server it stops thinking unless burning/exploding; updates the smoke
	     particle entity position while its handle is valid.
	[RU] Think: вызывает BarrelThink(), затем обновляет затухание света
	     горения (нарастание 250 мс по lightTime) или освобождает его по
	     истечении; на сервере снимает TH_THINK, если бочка не горит и не
	     взрывается; двигает сущность дыма, пока её хэндл действителен.
	====================
	*/
	virtual void			Think( void );
	/*
	====================
	[EN] Damage: if the damage definition has "radius" and the barrel is still
	     solid and has no bind master, schedules EV_Explode in 400 ms;
	     otherwise passes the damage to idEntity::Damage().
	     @param inflictor [EN] entity that caused the damage. [RU] сущность, вызвавшая урон.
	     @param attacker [EN] entity credited as attacker. [RU] сущность, засчитанная атакующим.
	     @param dir [EN] world direction of the damage. [RU] мировое направление урона.
	     @param damageDefName [EN] name of the damage definition (spawnarg def_damage). [RU] имя определения урона (spawnarg def_damage).
	     @param damageScale [EN] multiplier applied to the damage definition. [RU] множитель к определению урона.
	     @param location [EN] hit location index/joint. [RU] индекс места попадания/сустав.
	[RU] Damage: если в определении урона есть "radius", а бочка ещё твёрдая
	     и не привязана к мастеру, планирует EV_Explode через 400 мс; иначе
	     передаёт урон в idEntity::Damage().
	====================
	*/
	virtual void			Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, 
								const char *damageDefName, const float damageScale, const int location );
	/*
	====================
	[EN] Killed: if "burn" > 0 and state is NORMAL, enters BURNING, plays
	     snd_burn, adds burn particles and schedules EV_Explode after "burn"
	     seconds; otherwise sets EXPLODING, hides the barrel, applies
	     "def_splash_damage" radius damage, exploding effects, spawns debris
	     defs, stops physics, schedules respawn or removal, and activates
	     targets if "triggerTargets" is set. Ignored if hidden or already
	     burning/exploding.
	     @param inflictor [EN] entity that caused the lethal damage. [RU] сущность, вызвавшая смертельный урон.
	     @param attacker [EN] entity credited as attacker. [RU] сущность, засчитанная атакующим.
	     @param damage [EN] damage amount (events may pass 0). [RU] величина урона (события могут передавать 0).
	     @param dir [EN] direction of the hit. [RU] направление удара.
	     @param location [EN] hit location index/joint. [RU] индекс места попадания/сустав.
	[RU] Killed: если "burn" > 0 и состояние NORMAL — переходит в BURNING,
	     играет snd_burn, добавляет частицы горения и планирует EV_Explode
	     через "burn" секунд; иначе ставит EXPLODING, скрывает бочку, наносит
	     радиусный урон "def_splash_damage", эффекты взрыва, создаёт обломки
	     def_debris, останавливает физику, планирует респаун или удаление и
	     активирует цели при "triggerTargets". Игнорируется, если бочка скрыта
	     или уже горит/взрывается.
	====================
	*/
	virtual void			Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );

	/*
	====================
	[EN] WriteToSnapshot: writes idMoveable physics state plus one bit for
	     IsHidden() so clients can hide/show the barrel.
	     @param msg [EN] snapshot message being written. [RU] сообщение снапшота для записи.
	[RU] WriteToSnapshot: пишет состояние физики idMoveable плюс один бит
	     IsHidden(), чтобы клиенты могли скрыть/показать бочку.
	====================
	*/
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads idMoveable physics state and the hidden bit,
	     calling Hide() or Show() accordingly.
	     @param msg [EN] snapshot message being read. [RU] сообщение снапшота для чтения.
	[RU] ReadFromSnapshot: читает состояние физики idMoveable и бит скрытости,
	     вызывая Hide() или Show().
	====================
	*/
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );
	/*
	====================
	[EN] ClientReceiveEvent: handles replicated server events on clients;
	     EVENT_EXPLODE reads the server timestamp and plays exploding effects
	     if recent enough ("explode_lapse" ms), otherwise defers to
	     idBarrel::ClientReceiveEvent().
	     @param event [EN] event id (EVENT_EXPLODE or a base-class event). [RU] id события (EVENT_EXPLODE или событие базового класса).
	     @param time [EN] local client time when the event arrived (ms). [RU] локальное время клиента при получении события (мс).
	     @param msg [EN] event payload message. [RU] сообщение с данными события.
	     @return [EN] true if the event was consumed, false otherwise. [RU] true, если событие обработано, иначе false.
	[RU] ClientReceiveEvent: обрабатывает реплицированные события сервера на
	     клиентах; EVENT_EXPLODE читает серверную метку времени и запускает
	     эффекты взрыва, если событие достаточно свежее ("explode_lapse" мс),
	     иначе передаёт событие в idBarrel::ClientReceiveEvent().
	====================
	*/
	virtual bool			ClientReceiveEvent( int event, int time, const idBitMsg &msg );

	/*
	====================
	[EN] Event ids owned by idExplodingBarrel, starting after idEntity's
	     EVENT_MAXEVENTS:
	       EVENT_EXPLODE - server->client event that plays explosion effects;
	       EVENT_MAXEVENTS - next free id for further subclasses.
	[RU] Id событий idExplodingBarrel, начиная после EVENT_MAXEVENTS
	     базового idEntity:
	       EVENT_EXPLODE - событие сервер->клиент для эффектов взрыва;
	       EVENT_MAXEVENTS - следующий свободный id для наследников.
	====================
	*/
	enum {
		EVENT_EXPLODE = idEntity::EVENT_MAXEVENTS,
		EVENT_MAXEVENTS
	};

private:
	/*
	====================
	[EN] explode_state_t: barrel explosion state machine values:
	       NORMAL - intact, not burning;
	       BURNING - burning fuse running, EV_Explode scheduled after "burn";
	       BURNEXPIRED - fuse expired; Killed() is exploding the barrel;
	       EXPLODING - direct explosion (Killed without burn / radius damage).
	     Note: EOF of stock code has no explicit return to NORMAL except
	     Event_Respawn() sets state = NORMAL directly.
	[RU] explode_state_t: состояния автомата взрыва бочки:
	       NORMAL - целая, не горит;
	       BURNING - идёт фитиль горения, EV_Explode запланирован через "burn";
	       BURNEXPIRED - фитиль догорел, Killed() взрывает бочку;
	       EXPLODING - прямой взрыв (Killed без burn / радиусный урон).
	     Примечание: в стоковом коде явный возврат в NORMAL делает только
	     Event_Respawn(), присваивая state = NORMAL.
	====================
	*/
	typedef enum {
		NORMAL = 0,
		BURNING,
		BURNEXPIRED,
		EXPLODING
	} explode_state_t;
	// [EN] state: current explode_state_t of the barrel (NORMAL/BURNING/BURNEXPIRED/EXPLODING); saved as int.
	// [RU] state: текущее состояние explode_state_t бочки (NORMAL/BURNING/BURNEXPIRED/EXPLODING); сохраняется как int.
	explode_state_t			state;

	// [EN] spawnOrigin: world-space origin (game units) captured at Spawn() and restored by Event_Respawn().
	// [RU] spawnOrigin: мировой origin (игровые юниты), сохранённый в Spawn() и восстанавливаемый в Event_Respawn().
	idVec3					spawnOrigin;
	// [EN] spawnAxis: orientation matrix captured at Spawn() and restored by Event_Respawn().
	// [RU] spawnAxis: матрица ориентации, сохранённая в Spawn() и восстанавливаемая в Event_Respawn().
	idMat3					spawnAxis;
	// [EN] particleModelDefHandle: render-world handle for the burn/smoke model entity, or -1 if none; freed in the destructor and before recreating.
	// [RU] particleModelDefHandle: хэндл сущности модели горения/дыма в мире рендера или -1; освобождается в деструкторе и перед пересозданием.
	qhandle_t				particleModelDefHandle;
	// [EN] lightDefHandle: render-world handle for the burning point light, or -1 if none; freed in the destructor or after fade-out.
	// [RU] lightDefHandle: хэндл точечного света горения в мире рендера или -1; освобождается в деструкторе или после затухания.
	qhandle_t				lightDefHandle;
	// [EN] particleRenderEntity: render entity description (origin, axes, shader parms, hModel) of the burn/smoke particle model sent to the renderer.
	// [RU] particleRenderEntity: описание сущности рендера (origin, оси, параметры шейдера, hModel) модели частиц горения/дыма, передаваемое рендеру.
	renderEntity_t			particleRenderEntity;
	// [EN] light: render light description of the glow while burning; its shaderParms are ramped over 250 ms in Think().
	// [RU] light: описание источника света для свечения при горении; его shaderParms нарастают за 250 мс в Think().
	renderLight_t			light;
	// [EN] particleTime: realClientTime (ms) when particles were added; saved/restored, but the stock code does not read it afterwards (original quirk).
	// [RU] particleTime: realClientTime (мс) момента добавления частиц; сохраняется/читается, но далее стоковый код его не использует (особенность оригинала).
	int						particleTime;
	// [EN] lightTime: realClientTime/gameLocal.time (ms) when the light was created; Think() uses it to ramp brightness over 250 ms and to free the light.
	// [RU] lightTime: realClientTime/gameLocal.time (мс) создания света; Think() использует его для нарастания яркости за 250 мс и освобождения света.
	int						lightTime;
	// [EN] time: value read from spawnarg "time" (seconds) and saved/restored, but otherwise unused in stock Moveable.cpp (original quirk).
	// [RU] time: значение spawnarg "time" (секунды), сохраняется/читается, но больше в стоковом Moveable.cpp не используется (особенность оригинала).
	float					time;

	/*
	====================
	[EN] AddParticles: frees any previous particle entity, clears
	     particleRenderEntity, looks up model def/material by name, places it
	     at the barrel center, and creates a new render entity; when burn is
	     true it activates TH_THINK so the barrel keeps updating.
	     @param name [EN] modelDef/material name of the particle model (may be NULL/empty = no-op). [RU] имя modelDef/материала частиц (NULL/пусто — ничего не делает).
	     @param burn [EN] true for burning (color 0, diversity 1, activates thinking), false for explosion smoke. [RU] true для горения (цвет 0, diversity 1, включает TH_THINK), false для дыма взрыва.
	[RU] AddParticles: освобождает предыдущую сущность частиц, очищает
	     particleRenderEntity, ищет modeldef/материал по имени, ставит его в
	     центр бочки и создаёт новую сущность рендера; при burn = true включает
	     TH_THINK, чтобы бочка продолжала обновляться.
	====================
	*/
	void					AddParticles( const char *name, bool burn );
	/*
	====================
	[EN] AddLight: frees any previous light, fills `light` as a point light
	     with radius from "light_radius" and shader `name` at barrel origin
	     +128 Z, adds it to the render world and activates TH_THINK.
	     @param name [EN] material/shader name for the point light. [RU] имя материала/шейдера точечного света.
	     @param burn [EN] declared but not used in stock code (original quirk). [RU] объявлен, но в стоковом коде не используется (особенность оригинала).
	[RU] AddLight: освобождает предыдущий свет, заполняет `light` как точечный
	     источник с радиусом из "light_radius" и шейдером `name` в origin
	     бочки +128 по Z, добавляет его в мир рендера и включает TH_THINK.
	====================
	*/
	void					AddLight( const char *name , bool burn );
	/*
	====================
	[EN] ExplodingEffects: plays snd_explode, swaps model to "model_damage"
	     (and shows it), adds detonation particles ("model_detonate"), the
	     explosion light ("mtr_lightexplode") and projects a burn mark decal
	     ("mtr_burnmark").
	[RU] ExplodingEffects: играет snd_explode, меняет модель на "model_damage"
	     (и показывает её), добавляет частицы детонации ("model_detonate"),
	     свет взрыва ("mtr_lightexplode") и проецирует декаль подпалины
	     ("mtr_burnmark").
	====================
	*/
	void					ExplodingEffects( void );

	/*
	====================
	[EN] Event_Activate: activation event simply calls Killed(activator,
	     activator, 0, vec3_origin, 0), detonating the barrel immediately.
	     @param activator [EN] entity that activated the barrel. [RU] сущность, активировавшая бочку.
	[RU] Event_Activate: событие активации просто вызывает Killed(activator,
	     activator, 0, vec3_origin, 0), сразу взрывая бочку.
	====================
	*/
	void					Event_Activate( idEntity *activator );
	/*
	====================
	[EN] Event_Respawn: respawns the barrel at spawnOrigin/spawnAxis with
	     full health and CONTENTS_SOLID, state NORMAL; if a player is closer
	     than "respawn_range" (default 256 units) it re-posts itself after
	     "respawn_again" seconds (default 10).
	[RU] Event_Respawn: возрождает бочку в spawnOrigin/spawnAxis с полным
	     здоровьем и CONTENTS_SOLID, состояние NORMAL; если игрок ближе
	     "respawn_range" (по умолчанию 256 юнитов), заново ставит себя через
	     "respawn_again" секунд (по умолчанию 10).
	====================
	*/
	void					Event_Respawn();
	/*
	====================
	[EN] Event_Explode: if the barrel is NORMAL or BURNING, sets state
	     BURNEXPIRED and calls Killed(NULL, NULL, 0, vec3_zero, 0) to explode.
	[RU] Event_Explode: если бочка в NORMAL или BURNING, ставит BURNEXPIRED и
	     вызывает Killed(NULL, NULL, 0, vec3_zero, 0) для взрыва.
	====================
	*/
	void					Event_Explode();
	/*
	====================
	[EN] Event_TriggerTargets: calls ActivateTargets(this) to fire the
	     barrel's target entities (scheduled event).
	[RU] Event_TriggerTargets: вызывает ActivateTargets(this), запуская цели
	     бочки (отложенное событие).
	====================
	*/
	void					Event_TriggerTargets();
};

#endif /* !__GAME_MOVEABLE_H__ */
