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
[EN] File overview (Projectile.h): projectile and debris entities used by
     weapons, traps and explosions. Defines idProjectile (generic flying damage
     object), idGuidedProjectile (homing), idSoulCubeMissile (Soul Cube special),
     idBFGProjectile (BFG beam damage) and idDebris (bouncing physical debris).
     They create shots/explosions and damage the player/monsters in the 3D world.
[RU] Обзор файла (Projectile.h): сущности снарядов и обломков для оружия, ловушек
     и взрывов. Определяет idProjectile (обычный летящий объект урона),
     idGuidedProjectile (самонаводящийся), idSoulCubeMissile (особый снаряд Soul
     Cube), idBFGProjectile (лучевой урон BFG) и idDebris (физические обломки).
     Они создают выстрелы/взрывы и наносят урон игроку/монстрам в 3D-мире.
=============================================================================
*/
#ifndef __GAME_PROJECTILE_H__
#define __GAME_PROJECTILE_H__

/*
===============================================================================

  idProjectile

===============================================================================
*/

// [EN] Script/AI event definition for projectile explosion (EV_Explode); handled by Event_Explode. / [RU] Определение события взрыва снаряда (EV_Explode); обрабатывается в Event_Explode.
extern const idEventDef EV_Explode;

/*
====================
idProjectile
[EN] Base projectile entity (rocket, plasma ball, grenade, bullet tracer): launched
     from an owner and position/direction, flies via rigid-body physics, collides
     with world/actors, explodes or fizzles, can apply splash/radius damage and
     emit light/smoke/decal effects. Its behavior changes combat damage and visuals.
[RU] Базовый снаряд (ракета, плазменный шар, граната, трассер): запускается от
     владельца с позиции/направления, летит на физике твёрдого тела, сталкивается
     с миром/актёрами, взрывается или гаснет, может наносить урон по радиусу и
     создавать свет/дым/декали. Его поведение меняет урон и визуал боя.
====================
*/
class idProjectile : public idEntity {
public :
	// [EN] Registers idProjectile in class/reflection system for spawning from entityDefs and scripts. / [RU] Регистрирует idProjectile в системе классов/рефлексии для спавна из entityDef и скриптов.
	CLASS_PROTOTYPE( idProjectile );

	// [EN] Constructor: initializes projectile state, flags, light/smoke/physics fields before Spawn/Create. / [RU] Конструктор: инициализирует состояние снаряда, флаги, свет/дым/физику до Spawn/Create.
							idProjectile();
	// [EN] Destructor: releases projectile light and owned resources when the projectile is removed. / [RU] Деструктор: освобождает свет снаряда и ресурсы при удалении снаряда.
	virtual					~idProjectile();

	// [EN] Spawn: reads spawnArgs (velocity, gravity, damage, flags, light/smoke) and sets up a projectile placed on the map or created by code. / [RU] Spawn: читает spawnArgs (скорость, гравитация, урон, флаги, свет/дым) и настраивает снаряд, размещённый на карте или созданный кодом.
	void					Spawn( void );

	// [EN] Save: writes projectile state, flags, timers, light/smoke and physics into a savegame so a mid-flight shot resumes after loading. / [RU] Save: записывает состояние снаряда, флаги, таймеры, свет/дым и физику в сохранение, чтобы выстрел в полёте продолжился после загрузки. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores projectile state/physics/light from a savegame. / [RU] Restore: восстанавливает состояние/физику/свет снаряда из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	/* [EN] Create: initializes a projectile in memory for an owner at start position/direction (usually called from weapon fire before Launch); makes it exist as an entity. [RU] Create: инициализирует снаряд в памяти для владельца в точке старта/направлении (обычно при выстреле до Launch); создаёт сущность. @param owner [EN] Entity that fired it / [RU] Сущность-стрелявший @param start [EN] Start position / [RU] Начальная позиция @param dir [EN] Launch direction / [RU] Направление запуска */
	void					Create( idEntity *owner, const idVec3 &start, const idVec3 &dir );
	/* [EN] Launch: places and gives velocity to the projectile from start/dir, optionally with pushVelocity/inherited speed, timeSinceFire, launchPower and damage power; starts flight. Different per subclass. [RU] Launch: размещает снаряд с заданной скоростью из start/dir, с учётом pushVelocity, времени с выстрела, силы запуска и множителя урона; начинает полёт. В наследниках переопределяется. @param start [EN] Start position / [RU] Начальная позиция @param dir [EN] Direction / [RU] Направление @param pushVelocity [EN] Extra velocity from shooter / [RU] Доп. скорость стрелявшего @param timeSinceFire [EN] Delay since firing in seconds / [RU] Задержка с выстрела в секундах @param launchPower [EN] Launch speed multiplier / [RU] Множитель скорости запуска @param dmgPower [EN] Damage multiplier / [RU] Множитель урона */
	virtual void			Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, const float timeSinceFire = 0.0f, const float launchPower = 1.0f, const float dmgPower = 1.0f );
	// [EN] FreeLightDef: removes the projectile's dynamic light from the render world (called when it explodes/fizzles/ends). / [RU] FreeLightDef: убирает динамический свет снаряда из мира рендера (при взрыве/затухании/окончании).
	virtual void			FreeLightDef( void );

	// [EN] GetOwner: returns the entity that fired this projectile (for damage credit/self-hit filtering); may be NULL. / [RU] GetOwner: возвращает сущность, выпустившую снаряд (учёт урона/фильтр самопопадания); может быть NULL. / @return [EN] Owner entity pointer / [RU] Указатель на владельца
	idEntity *				GetOwner( void ) const;

	// [EN] Think: per-frame projectile update: moves physics, checks collisions/tracers, animates light/smoke, handles timers and removes when done. Core of projectile flight/impact. / [RU] Think: покадровое обновление снаряда: двигает физику, проверяет столкновения/трассеры, анимирует свет/дым, обрабатывает таймеры и удаляет по завершении. Основа полёта/попадания.
	virtual void			Think( void );
	/* [EN] Killed: called when another attack destroys the projectile (e.g. shot down); triggers explosion/fizzle and removes it. [RU] Killed: вызывается, когда атака уничтожает снаряд (например, сбит); запускает взрыв/затухание и удаляет его. @param inflictor [EN] Destroying entity / [RU] Сущность-источник @param attacker [EN] Attacker / [RU] Атакующий @param damage [EN] Damage amount / [RU] Урон @param dir [EN] Hit direction / [RU] Направление @param location [EN] Hit location / [RU] Место попадания */
	virtual void			Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
	/* [EN] Collide: physics collision callback; decides whether the projectile hits world/actors, triggers explosion/damage or bounces/fizzles based on flags. Directly changes damage and hit effects. [RU] Collide: колбэк столкновения физики; решает, попал ли снаряд в мир/актёра, запускает взрыв/урон или отскок/затухание по флагам. Прямо меняет урон и эффект попадания. @param collision [EN] Collision trace / [RU] Трейс столкновения @param velocity [EN] Velocity at impact / [RU] Скорость при ударе @return [EN] True if collision handled / [RU] true, если столкновение обработано */
	virtual bool			Collide( const trace_t &collision, const idVec3 &velocity );
	/* [EN] Explode: performs explosion at collision point: radius/splash damage, sound, particles/decals, activates targets and removes projectile; main damage-dealing effect. [RU] Explode: взрыв в точке столкновения: урон по радиусу, звук, частицы/декали, активация целей и удаление снаряда; основной источник урона. @param collision [EN] Hit trace / [RU] Трейс попадания @param ignore [EN] Entity to ignore for damage / [RU] Сущность, игнорируемая уроном */
	virtual void			Explode( const trace_t &collision, idEntity *ignore );
	// [EN] Fizzle: silent/non-damaging end of a projectile (timeout, out of water, no hit) with fade-out/removal effects instead of explosion. / [RU] Fizzle: тихое/без урона завершение снаряда (таймаут, вода, без попадания) с затуханием/удалением вместо взрыва.
	void					Fizzle( void );

	/* [EN] GetVelocity: static helper computing launch velocity vector from an entityDef dict (speed/direction params); used by weapons and scripts. [RU] GetVelocity: статический помощник, вычисляющий вектор скорости запуска из словаря entityDef; используют оружие и скрипты. @param projectile [EN] Projectile entityDef dict / [RU] Словарь entityDef снаряда @return [EN] Launch velocity / [RU] Вектор скорости запуска */
	static idVec3			GetVelocity( const idDict *projectile );
	/* [EN] GetGravity: static helper returning gravity vector configured for a projectile entityDef; determines arc/fall of thrown projectiles. [RU] GetGravity: статический помощник, возвращающий вектор гравитации снаряда из entityDef; определяет дугу/падение. @param projectile [EN] Projectile entityDef dict / [RU] Словарь entityDef @return [EN] Gravity vector / [RU] Вектор гравитации */
	static idVec3			GetGravity( const idDict *projectile );

	// [EN] Extra network event IDs for projectiles: EVENT_DAMAGE_EFFECT triggers a client-side damage effect; EVENT_MAXEVENTS is the marker. / [RU] Дополнительные сетевые события: EVENT_DAMAGE_EFFECT запускает эффект урона на клиенте; EVENT_MAXEVENTS — маркер.
	enum {
		EVENT_DAMAGE_EFFECT = idEntity::EVENT_MAXEVENTS,
		EVENT_MAXEVENTS
	};

	/* [EN] DefaultDamageEffect: static helper that spawns default impact smoke/decal/sound at a collision for a projectile definition; visual feedback when a shot hits. [RU] DefaultDamageEffect: статический помощник, создающий стандартный дым/декаль/звук попадания для снаряда; визуальная обратная связь при попадании. @param soundEnt [EN] Entity for sound origin / [RU] Сущность-источник звука @param projectileDef [EN] Projectile definition / [RU] Описание снаряда @param collision [EN] Hit trace / [RU] Трейс попадания @param velocity [EN] Impact velocity / [RU] Скорость удара */
	static void				DefaultDamageEffect( idEntity *soundEnt, const idDict &projectileDef, const trace_t &collision, const idVec3 &velocity );
	/* [EN] ClientPredictionCollide: client-side prediction of a projectile collision and optional damage effect; lets the local player see near-instant hits/effects before server confirm. Returns true if predicted collision should stop projectile. [RU] ClientPredictionCollide: клиентское предсказание столкновения снаряда и эффекта урона; игрок видит почти мгновенный попадание до подтверждения сервера. Возвращает true, если предсказанное столкновение останавливает снаряд. @param soundEnt [EN] Entity for sound / [RU] Сущность звука @param projectileDef [EN] Projectile definition / [RU] Описание снаряда @param collision [EN] Hit trace / [RU] Трейс @param velocity [EN] Impact velocity / [RU] Скорость @param addDamageEffect [EN] Spawn visual effect / [RU] Создать эффект @return [EN] True if collision predicted / [RU] true, если столкновение предсказано */
	static bool				ClientPredictionCollide( idEntity *soundEnt, const idDict &projectileDef, const trace_t &collision, const idVec3 &velocity, bool addDamageEffect );
	// [EN] ClientPredictionThink: per-frame client-side projectile prediction (physics/flight) so multiplayer/local client sees smooth motion before server updates. / [RU] ClientPredictionThink: покадровое клиентское предсказание полёта (физика) для плавного движения до обновлений сервера.
	virtual void			ClientPredictionThink( void );
	/* [EN] WriteToSnapshot: writes projectile network state (position, velocity, owner/state flags) into a snapshot delta; keeps clients synchronized. [RU] WriteToSnapshot: записывает сетевое состояние снаряда (позицию, скорость, владельца/флаги) в дельту снапшота; синхронизирует клиентов. @param msg [EN] Snapshot message / [RU] Сообщение снапшота */
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/* [EN] ReadFromSnapshot: reads projectile network state from a snapshot delta on clients, updating its physics/visuals. [RU] ReadFromSnapshot: читает сетевое состояние снаряда из дельты снапшота на клиентах, обновляя физику/визуал. @param msg [EN] Snapshot message / [RU] Сообщение снапшота */
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );
	/* [EN] ClientReceiveEvent: handles server-sent projectile events (e.g. EVENT_DAMAGE_EFFECT) on clients to replay impact effects at the same place. [RU] ClientReceiveEvent: обрабатывает события снаряда от сервера (например, EVENT_DAMAGE_EFFECT) на клиентах, повторяя эффект попадания в том же месте. @param event [EN] Event id / [RU] Id события @param time [EN] Game time / [RU] Время игры @param msg [EN] Message data / [RU] Данные сообщения @return [EN] True if handled / [RU] true, если обработано */
	virtual bool			ClientReceiveEvent( int event, int time, const idBitMsg &msg );

protected:
	// [EN] Weak-safe pointer to the entity that fired the projectile; NULL if unknown/removed; used to ignore owner in self-collision/damage. / [RU] Безопасный указатель на сущность-стрелявшего; NULL если неизвестен/удалён; используется для игнорирования владельца при попадании/уроне.
	idEntityPtr<idEntity>	owner;

	// [EN] Bit flags controlling projectile behavior: detonation on world/actor, random shader spin, tracer rendering, and disabling splash damage. / [RU] Битовая структура флагов снаряда: взрыв при попадании в мир/актёра, случайное вращение шейдера, отрисовка трассера и отключение урона по площади.
	struct projectileFlags_s {
	// [EN] True if projectile should explode/detonate when it hits world geometry. / [RU] true, если снаряд должен взрываться при попадании в геометрию мира.
		bool				detonate_on_world			: 1;
	// [EN] True if projectile should explode/detonate when it hits an actor (monster/player). / [RU] true, если снаряд должен взрываться при попадании в актёра (монстра/игрока).
		bool				detonate_on_actor			: 1;
	// [EN] True to randomize shader spin phase for visual variety on projectile materials. / [RU] true для случайного вращения шейдера снаряда (визуальное разнообразие).
		bool				randomShaderSpin			: 1;
	// [EN] True if projectile is a bullet tracer (visual ray-like projectile, usually no physics/collision body). / [RU] true, если снаряд — пулевой трассер (визуальный луч, обычно без физики/коллизии).
		bool				isTracer					: 1;
	// [EN] True to suppress splash/radius damage on explosion (direct hit only). / [RU] true чтобы отключить урон по площади при взрыве (только прямое попадание).
		bool				noSplashDamage				: 1;
	} projectileFlags;

	// [EN] Thrust force applied to projectile (rocket/thruster) in physics units; accelerates it after launch. / [RU] Сила тяги снаряда (ракета/ускоритель) в физических единицах; ускоряет его после запуска.
	float					thrust;
	// [EN] Game time (ms) when thrust ends (0/negative means not thrusting); controls acceleration duration. / [RU] Время игры (мс), когда тяга заканчивается (0/отрицательное — не работает); длительность ускорения.
	int						thrust_end;
	// [EN] Damage multiplier for this projectile (from launchPower/dmgPower); scales damage dealt on hit/explosion. / [RU] Множитель урона снаряда (из launchPower/dmgPower); масштабирует урон при попадании/взрыве.
	float					damagePower;

	// [EN] Dynamic renderLight_t describing the projectile's glow/light; added to the render world while flying. / [RU] Динамический renderLight_t со свечением/светом снаряда; добавляется в мир рендера во время полёта.
	renderLight_t			renderLight;
	// [EN] Render-world light handle returned by AddLightDef; used to update/remove the projectile light. / [RU] Хэндл света из AddLightDef; используется для обновления/удаления света снаряда.
	qhandle_t				lightDefHandle;				// handle to renderer light def
	// [EN] Offset of the light from the projectile origin. / [RU] Смещение света относительно origin снаряда.
	idVec3					lightOffset;
	// [EN] Game time when projectile light starts/appears. / [RU] Время игры, когда свет снаряда появляется.
	int						lightStartTime;
	// [EN] Game time when projectile light ends/disappears. / [RU] Время игры, когда свет снаряда исчезает.
	int						lightEndTime;
	// [EN] Light color RGB derived from projectile definition. / [RU] RGB-цвет света из описания снаряда.
	idVec3					lightColor;

	// [EN] Constant force generator used for projectile thrust (passed to physics). / [RU] Генератор постоянной силы для тяги снаряда (передаётся физике).
	idForce_Constant		thruster;
	// [EN] Rigid-body physics object simulating projectile flight, gravity and collisions. / [RU] Объект физики твёрдого тела: полёт снаряда, гравитация и столкновения.
	idPhysics_RigidBody		physicsObj;

	// [EN] Smoke particle declaration emitted while projectile flies; NULL if no smoke trail. / [RU] Объявление дымовых частиц в полёте; NULL если дыма нет.
	const idDeclParticle *	smokeFly;
	// [EN] Game time of last smoke particle emission (throttles trail emission). / [RU] Время игры последней эмиссии дыма (ограничивает частоту следа).
	int						smokeFlyTime;

	// [EN] Projectile life-cycle states: SPAWNED, CREATED, LAUNCHED, FIZZLED, EXPLODED; must match script/doom_defs.script values if changed. Drives Think/collision behavior. / [RU] Состояния жизненного цикла снаряда: SPAWNED, CREATED, LAUNCHED, FIZZLED, EXPLODED; должны совпадать со значениями script/doom_defs.script. Управляют Think/столкновениями.
	typedef enum {
		// must update these in script/doom_defs.script if changed
		SPAWNED = 0,
		CREATED = 1,
		LAUNCHED = 2,
		FIZZLED = 3,
		EXPLODED = 4
	} projectileState_t;

	// [EN] Current life-cycle state of this projectile (spawned/created/launched/fizzled/exploded). / [RU] Текущее состояние жизненного цикла снаряда (spawned/created/launched/fizzled/exploded).
	projectileState_t		state;

private:
	// [EN] True when projectile physics should be synchronized over network snapshots (server->clients). / [RU] true, когда физика снаряда синхронизируется сетевыми снапшотами (сервер->клиенты).
	bool					netSyncPhysics;

	/* [EN] AddDefaultDamageEffect: applies default impact smoke/decal/sound for the current collision; called from Collide/Think only. [RU] AddDefaultDamageEffect: применяет стандартный дым/декаль/звук попадания для столкновения; вызывается только из Collide/Think. @param collision [EN] Hit trace / [RU] Трейс попадания @param velocity [EN] Impact velocity / [RU] Скорость удара */
	void					AddDefaultDamageEffect( const trace_t &collision, const idVec3 &velocity );

	// [EN] Event_Explode: script event handler that calls Explode at the projectile's current collision/location; lets map scripts/weapon events explode a projectile. / [RU] Event_Explode: обработчик события, вызывающий Explode в текущей точке снаряда; позволяет скриптам карты/оружию взорвать снаряд.
	void					Event_Explode( void );
	// [EN] Event_Fizzle: script event handler that fizzles/removes the projectile without damage. / [RU] Event_Fizzle: обработчик события, тихо удаляющий снаряд без урона.
	void					Event_Fizzle( void );
	/* [EN] Event_RadiusDamage: applies splash damage to nearby entities around the explosion, optionally ignoring one entity; affects player/monster health. [RU] Event_RadiusDamage: наносит урон по площади ближайшим сущностям вокруг взрыва, при необходимости игнорируя одну; влияет на здоровье игрока/монстров. @param ignore [EN] Entity to skip / [RU] Игнорируемая сущность */
	void					Event_RadiusDamage( idEntity *ignore );
	/* [EN] Event_Touch: handler when a projectile touches an entity (physics trigger); forwards to collision/explosion handling. [RU] Event_Touch: обработчик касания снарядом сущности (физический триггер); передаёт в обработку столкновения/взрыва. @param other [EN] Touched entity / [RU] Задетая сущность @param trace [EN] Touch trace / [RU] Трейс касания */
	void					Event_Touch( idEntity *other, trace_t *trace );
	// [EN] Event_GetProjectileState: script/AI getter returning the current projectile state value (spawned/created/launched/fizzled/exploded). / [RU] Event_GetProjectileState: скриптовый/AI геттер, возвращающий текущее состояние снаряда (spawned/created/launched/fizzled/exploded).
	void					Event_GetProjectileState( void );
};

/*
====================
idGuidedProjectile
[EN] Homing projectile that steers toward its enemy (or launch direction) after
     launch: tracks target, limits turn rate, optionally bursts/switches to unguided
     flight near the target. Used for guided weapons/monster attacks; changes how
     players/monsters dodge or aim.
[RU] Самонаводящийся снаряд, который после запуска поворачивает к врагу (или
     стартовому направлению): отслеживает цель, ограничивает скорость поворота,
     при необходимости переходит в неуправляемый полёт у цели. Используется для
     управляемого оружия/атак монстров; меняет тактику уклонения/прицеливания.
====================
*/
class idGuidedProjectile : public idProjectile {
public :
	// [EN] Registers idGuidedProjectile in the class system for spawning from entityDefs/scripts. / [RU] Регистрирует idGuidedProjectile в системе классов для спавна из entityDef/скриптов.
	CLASS_PROTOTYPE( idGuidedProjectile );

	// [EN] Constructor: initializes guided flight fields (speed, target, randomness, turn rate, burst) before Spawn/Launch. / [RU] Конструктор: инициализирует поля наведения (скорость, цель, разброс, поворот, burst) до Spawn/Launch.
							idGuidedProjectile( void );
	// [EN] Destructor: base projectile cleanup; no extra owned resources besides base. / [RU] Деструктор: очистка базового снаряда; дополнительных ресурсов нет.
							~idGuidedProjectile( void );

	// [EN] Save: saves guided projectile fields (speed/target/angles/timers/burst settings) in addition to base projectile state. / [RU] Save: сохраняет поля наведения (скорость/цель/углы/таймеры/burst) вместе с базовым состоянием. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores guided projectile fields and base state from a savegame. / [RU] Restore: восстанавливает поля наведения и базовое состояние из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	// [EN] Spawn: initializes guiding parameters (speed, turn_max, clamp_dist, burst mode/distance/velocity) from spawnArgs for a guided shot. / [RU] Spawn: настраивает параметры наведения (speed, turn_max, clamp_dist, burst) из spawnArgs для самонаводящегося выстрела.
	void					Spawn( void );
	// [EN] Think: per-frame guidance update: steers velocity toward seek point, updates random jitter, checks burst/unguided transition, then calls base projectile Think. Changes homing behavior in combat. / [RU] Think: покадровое наведение: поворачивает скорость к точке прицеливания, обновляет случайный разброс, проверяет переход burst/unguided, затем базовый Think. Меняет поведение самонаведения в бою.
	virtual void			Think( void );
	/* [EN] Launch: launches guided projectile with initial direction/speed, sets burst mode from spawnArgs and inherits launchPower/dmgPower; starts homing flight. [RU] Launch: запускает снаряд с начальным направлением/скоростью, включает burst по spawnArgs и наследует силу/урон; начинает самонаведение. @param start [EN] Start position / [RU] Начальная позиция @param dir [EN] Initial direction / [RU] Начальное направление @param pushVelocity [EN] Extra velocity / [RU] Доп. скорость @param timeSinceFire [EN] Delay since firing / [RU] Задержка с выстрела @param launchPower [EN] Speed multiplier / [RU] Множитель скорости @param dmgPower [EN] Damage multiplier / [RU] Множитель урона */
	virtual void			Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, const float timeSinceFire = 0.0f, const float launchPower = 1.0f, const float dmgPower = 1.0f );

protected:
	// [EN] Current flight speed of the guided projectile (units/s); drives velocity and turn radius. / [RU] Текущая скорость полёта самонаводящегося снаряда (ед/с); задаёт скорость и радиус поворота.
	float					speed;
	// [EN] Weak pointer to the enemy being homed on; may become NULL if target dies/removed, then it flies straight. / [RU] Безопасный указатель на цель наведения; может стать NULL при смерти/удалении цели — тогда летит прямо.
	idEntityPtr<idEntity>	enemy;
	/* [EN] GetSeekPos: computes the world point the projectile should steer toward (target or launch direction); subclass SoulCube overrides for special phase behavior. [RU] GetSeekPos: вычисляет мировую точку, к которой снаряд должен поворачивать (цель или направление запуска); SoulCube переопределяет для особых фаз. @param out [EN] Output seek position / [RU] Выходная точка прицеливания */
	virtual void			GetSeekPos( idVec3 &out );

private:
	// [EN] Random angular scale for jittering homing direction; makes guided flight wobble. / [RU] Случайный угловой масштаб для дрожания наведения; придаёт самонаведению колебания.
	idAngles				rndScale;
	// [EN] Current random angular offset added to guidance direction. / [RU] Текущее случайное угловое смещение к направлению наведения.
	idAngles				rndAng;
	// [EN] Current projectile orientation angles used to build its physics axis. / [RU] Текущие углы ориентации снаряда для оси физики.
	idAngles				angles;
	// [EN] Game time when random jitter values were last updated. / [RU] Время игры последнего обновления случайного разброса.
	int						rndUpdateTime;
	// [EN] Maximum turn rate (degrees/sec or per-frame limit) for steering toward seek point. / [RU] Максимальная скорость поворота к точке прицеливания (ограничение наведения).
	float					turn_max;
	// [EN] Distance from target at which steering is clamped/limited (prevents overshooting near target). / [RU] Дистанция до цели, на которой ограничивается руление (защита от проскока около цели).
	float					clamp_dist;
	// [EN] True while projectile should switch to unguided/burst mode when close to target. / [RU] true, пока снаряд должен перейти в неуправляемый/burst-режим около цели.
	bool					burstMode;
	// [EN] True after guided phase ends and projectile flies unguided/ballistic. / [RU] true, когда фаза наведения закончилась и снаряд летит без управления.
	bool					unGuided;
	// [EN] Distance to target at which burst mode triggers. / [RU] Дистанция до цели, при которой срабатывает burst-режим.
	float					burstDist;
	// [EN] Extra velocity/speed added when burst mode triggers. / [RU] Добавочная скорость при срабатывании burst-режима.
	float					burstVelocity;
};

/*
====================
idSoulCubeMissile
[EN] Special Soul Cube weapon projectile: launches, homes to a target, enters
     kill/orbit phase to destroy the target (bosses), then returns to the owner.
     Its phases (killPhase/returnPhase) and orbit/return logic define the Soul
     Cube's boss-killing/healing gameplay.
[RU] Особый снаряд оружия Soul Cube: запускается, наводится на цель, переходит в
     фазу убийства/орбиты для уничтожения цели (боссов), затем возвращается к
     владельцу. Фазы (killPhase/returnPhase) и логика орбиты/возврата определяют
     игровой эффект Soul Cube (убийство босса и лечение игрока).
====================
*/
class idSoulCubeMissile : public idGuidedProjectile {
public:
	// [EN] Registers idSoulCubeMissile in the class system. / [RU] Регистрирует idSoulCubeMissile в системе классов.
	CLASS_PROTOTYPE ( idSoulCubeMissile );
	// [EN] Destructor: base guided projectile cleanup. / [RU] Деструктор: очистка базового самонаводящегося снаряда.
	~idSoulCubeMissile();
	// [EN] Save: saves Soul Cube missile phase/velocity/orbit/target state in addition to base guided fields. / [RU] Save: сохраняет фазы/скорость/орбиту/цель Soul Cube вместе с базовыми полями. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores Soul Cube missile state/phase fields from a savegame. / [RU] Restore: восстанавливает состояние/фазы Soul Cube из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	// [EN] Spawn: initializes Soul Cube missile timers, smoke particle and phase defaults from spawnArgs. / [RU] Spawn: инициализирует таймеры, дым и фазы Soul Cube из spawnArgs.
	void					Spawn( void );
	// [EN] Think: runs Soul Cube phases (flight/orbit/kill/return), emits kill smoke, checks whether it reached the owner, then base guided Think. Drives Soul Cube gameplay effect. / [RU] Think: выполняет фазы Soul Cube (полёт/орбита/убийство/возврат), выпускает дым убийства, проверяет возврат к владельцу, затем базовый Think. Определяет игровой эффект Soul Cube.
	virtual void			Think( void );
	/* [EN] Launch: starts Soul Cube missile in two-stage motion (startingVelocity -> endingVelocity over accelTime), sets orbit/launch timing and launches guided flight. [RU] Launch: запускает Soul Cube в двухэтапное движение (startingVelocity -> endingVelocity за accelTime), задаёт тайминги орбиты/запуска и включает наведение. @param start [EN] Start position / [RU] Начальная позиция @param dir [EN] Direction / [RU] Направление @param pushVelocity [EN] Extra velocity / [RU] Доп. скорость @param timeSinceFire [EN] Delay since firing / [RU] Задержка @param power [EN] Launch speed multiplier / [RU] Множитель скорости @param dmgPower [EN] Damage multiplier / [RU] Множитель урона */
	virtual void			Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, const float timeSinceFire = 0.0f, const float power = 1.0f, const float dmgPower = 1.0f );

protected:
	/* [EN] GetSeekPos: provides Soul Cube's seek target depending on phase (enemy during attack, owner during return). [RU] GetSeekPos: даёт цель наведения по фазе (враг при атаке, владелец при возврате). @param out [EN] Output seek position / [RU] Выходная точка прицеливания */
	virtual void			GetSeekPos( idVec3 &out );
	// [EN] ReturnToOwner: switches missile to return phase toward its owner (after killing target/expiry), bringing Soul Cube back and healing the player. / [RU] ReturnToOwner: переключает снаряд в фазу возврата к владельцу (после убийства цели/истечения), возвращая Soul Cube и леча игрока.
	void					ReturnToOwner( void );
	/* [EN] KillTarget: executes kill phase on target at current direction: triggers target death/damage, starts kill smoke particles; affects boss/player health. [RU] KillTarget: выполняет фазу убийства цели по направлению: запускает смерть/урон цели и дым; влияет на здоровье босса/игрока. @param dir [EN] Kill direction / [RU] Направление удара */
	void					KillTarget( const idVec3 &dir );

private:
	// [EN] Initial velocity vector at launch. / [RU] Начальный вектор скорости при запуске.
	idVec3					startingVelocity;
	// [EN] Target velocity vector the missile accelerates toward over accelTime. / [RU] Целевой вектор скорости, к которому снаряд ускоряется за accelTime.
	idVec3					endingVelocity;
	// [EN] Acceleration duration in seconds for changing startingVelocity to endingVelocity. / [RU] Длительность ускорения в секундах при переходе от начальной к конечной скорости.
	float					accelTime;
	// [EN] Game time (ms) when missile was launched; used for phase timing. / [RU] Время игры (мс) запуска; для тайминга фаз.
	int						launchTime;
	// [EN] True while missile executes kill sequence on its target. / [RU] true, пока снаряд выполняет последовательность убийства цели.
	bool					killPhase;
	// [EN] True while missile returns to its owner after attack. / [RU] true, пока снаряд возвращается к владельцу после атаки.
	bool					returnPhase;
	// [EN] Destination position (target/owner) used by Soul Cube movement. / [RU] Позиция назначения (цель/владелец) для движения Soul Cube.
	idVec3					destOrg;
	// [EN] Center position around which Soul Cube orbits during kill phase. / [RU] Центр орбиты Soul Cube во время фазы убийства.
	idVec3					orbitOrg;
	// [EN] Game time (ms) when orbit phase started. / [RU] Время игры (мс) начала орбитальной фазы.
	int						orbitTime;
	// [EN] Game time (ms) when kill smoke emission starts. / [RU] Время игры (мс) начала эмиссии дыма убийства.
	int						smokeKillTime;
	// [EN] Particle declaration for kill smoke effect; NULL if none. / [RU] Объявление частиц дыма убийства; NULL если нет.
	const idDeclParticle *	smokeKill;
};

/* [EN] beamTarget_t: one target hit by BFG beams with its render entity/model handle and lifetime info. [RU] beamTarget_t: одна цель под лучами BFG с её renderEntity/хэндлом модели и данными времени жизни. */
struct beamTarget_t {
	// [EN] Weak-safe pointer to target entity; NULL if target died/removed. / [RU] Безопасный указатель на сущность-цель; NULL при смерти/удалении.
	idEntityPtr<idEntity>	target;
	// [EN] Render entity used to draw a beam/effect from BFG to this target. / [RU] Render-сущность для отрисовки луча/эффекта от BFG к цели.
	renderEntity_t			renderEntity;
	// [EN] Handle of the beam's render model in the render world. / [RU] Хэндл модели луча в мире рендера.
	qhandle_t				modelDefHandle;
};

/*
====================
idBFGProjectile
[EN] BFG weapon projectile: flies/explodes into an area and then spawns damaging
     beams toward nearby enemies, applying periodic damage (damageFreq) around
     its position. Its beam targets, second model and damage timing define the
     BFG's lethal area effect on the player/monsters.
[RU] Снаряд оружия BFG: летит/взрывается в области, затем создаёт поражающие лучи
     к ближайшим врагам и периодически наносит урон (damageFreq) вокруг себя.
     Цели лучей, вторая модель и тайминг урона определяют зону поражения BFG.
====================
*/
class idBFGProjectile : public idProjectile {
public :
	// [EN] Registers idBFGProjectile in class system for spawning from BFG weapon definitions. / [RU] Регистрирует idBFGProjectile в системе классов для спавна из описания BFG.
	CLASS_PROTOTYPE( idBFGProjectile );

	// [EN] Constructor: initializes BFG beam list/second model/damage timing before Spawn. / [RU] Конструктор: инициализирует список лучей/вторую модель/тайминг урона до Spawn.
							idBFGProjectile();
	// [EN] Destructor: frees BFG beams and second model resources when projectile is removed. / [RU] Деструктор: освобождает лучи BFG и вторую модель при удалении снаряда.
							~idBFGProjectile();

	// [EN] Save: saves BFG beam targets, second model and damage timing/fields into a savegame. / [RU] Save: сохраняет цели лучей BFG, вторую модель и тайминг/поля в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores BFG beam targets/model and damage state from a savegame. / [RU] Restore: восстанавливает цели лучей/модель и состояние урона BFG из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	// [EN] Spawn: initializes BFG explosion/beam parameters (damageFreq, second model, beam list) from spawnArgs. / [RU] Spawn: инициализирует параметры взрыва/лучей BFG (damageFreq, вторая модель, список лучей) из spawnArgs.
	void					Spawn( void );
	// [EN] Think: runs BFG beam damage over time: updates beam targets, applies periodic damage and spawns/removes beams, then base projectile update. Controls BFG area damage gameplay. / [RU] Think: выполняет периодический урон BFG: обновляет цели лучей, наносит урон и создаёт/удаляет лучи, затем базовое обновление. Управляет зоной поражения BFG.
	virtual void			Think( void );
	virtual void			Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity, const float timeSinceFire = 0.0f, const float launchPower = 1.0f, const float dmgPower = 1.0f );
	/* [EN] Explode: BFG special explosion: activates beam targets around explosion, adds second model and damage frequency; starts continuous damage phase. [RU] Explode: особый взрыв BFG: включает цели лучей вокруг взрыва, добавляет вторую модель и частоту урона; запускает фазу постоянного урона. @param collision [EN] Hit trace / [RU] Трейс попадания @param ignore [EN] Entity ignored / [RU] Игнорируемая сущность */
	virtual void			Explode( const trace_t &collision, idEntity *ignore );

private:
	// [EN] List of targets currently hit by BFG beams; each holds target pointer and beam render entity/handle. / [RU] Список целей под лучами BFG; хранит указатель цели и render-сущность/хэндл луча.
	idList<beamTarget_t>	beamTargets;
	// [EN] Second render entity/model used for the BFG explosion/beam visual; added to the render world when active. / [RU] Вторая render-сущность/модель для визуала взрыва/лучей BFG; добавляется в мир при активности.
	renderEntity_t			secondModel;
	// [EN] Render-world handle of secondModel; used to update/free second model. / [RU] Хэндл secondModel в мире рендера; для обновления/освобождения второй модели.
	qhandle_t				secondModelDefHandle;
	// [EN] Game time (ms) when BFG damage is applied next; controls damage frequency tick. / [RU] Время игры (мс) следующего нанесения урона BFG; управляет тиком частоты урона.
	int						nextDamageTime;
	// [EN] Name of the damage definition used repeatedly for BFG beam damage (def_damageFreq spawn key). / [RU] Имя damage-определения для периодического урона BFG (spawn-ключ def_damageFreq).
	idStr					damageFreq;

	// [EN] FreeBeams: removes all active BFG beam render entities/models from the render world and clears beamTargets. / [RU] FreeBeams: удаляет все активные сущности/модели лучей BFG из мира рендера и очищает beamTargets.
	void					FreeBeams();
	// [EN] Event_RemoveBeams: script/timed event handler that calls FreeBeams to stop BFG beams. / [RU] Event_RemoveBeams: обработчик события, вызывающий FreeBeams для остановки лучей BFG.
	void					Event_RemoveBeams();
	// [EN] ApplyDamage: applies damageFreq damage from BFG to all valid beam targets at the current time; hurts player/monsters in the BFG zone. / [RU] ApplyDamage: наносит урон damageFreq всем валидным целям лучей BFG в текущий момент; ранит игрока/монстров в зоне BFG.
	void					ApplyDamage();
};

/*
===============================================================================

  idDebris

===============================================================================
*/

/*
====================
idDebris
[EN] Physical debris/prop entity (gibs, broken pieces, thrown objects) with
     rigid-body physics: launched with velocity, bounces off world/actors with
     bounce sound, can explode/fizzle/despawn after a lifetime. Creates hit
     effects and temporary obstacles in the 3D world.
[RU] Физический обломок/предмет (гибсы, куски, брошенные объекты) с физикой
     твёрдого тела: запускается со скоростью, отскакивает от мира/актёров со
     звуком, может взорваться/погаснуть/исчезнуть по времени жизни. Создаёт
     эффекты попаданий и временные препятствия в 3D-мире.
====================
*/
class idDebris : public idEntity {
public :
	// [EN] Registers idDebris in the class system for spawning debris from entityDefs/scripts. / [RU] Регистрирует idDebris в системе классов для спавна обломков из entityDef/скриптов.
	CLASS_PROTOTYPE( idDebris );

	// [EN] Constructor: initializes debris state, physics, smoke and bounce sound before Spawn/Create. / [RU] Конструктор: инициализирует состояние обломка, физику, дым и звук отскока до Spawn/Create.
							idDebris();
	// [EN] Destructor: releases debris resources when the debris entity is removed. / [RU] Деструктор: освобождает ресурсы обломка при удалении сущности.
							~idDebris();

	// save games
	// [EN] Save: archives debris state (owner, physics, smoke, bounce sound) into savegame. / [RU] Save: сохраняет состояние обломка (владелец, физика, дым, звук отскока) в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;					// archives object for save game file
	// [EN] Restore: restores debris state from a savegame. / [RU] Restore: восстанавливает состояние обломка из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );					// unarchives object from save game file

	// [EN] Spawn: reads debris spawnArgs (model, physics, smoke, sounds, lifetime/explode settings) for map-placed debris. / [RU] Spawn: читает spawnArgs обломка (модель, физика, дым, звуки, время жизни/взрыв) для обломка с карты.
	void					Spawn( void );

	/* [EN] Create: initializes debris owned by an entity at start position/orientation, ready for launch. [RU] Create: инициализирует обломок с владельцем в начальной позиции/ориентации, готовый к запуску. @param owner [EN] Owning/source entity / [RU] Сущность-владелец/источник @param start [EN] Start position / [RU] Начальная позиция @param axis [EN] Start orientation / [RU] Начальная ориентация */
	void					Create( idEntity *owner, const idVec3 &start, const idMat3 &axis );
	// [EN] Launch: gives debris its initial velocity/random impulse and enables physics/thinking so it flies/bounces. / [RU] Launch: задаёт обломку начальную скорость/случайный импульс и включает физику/обновление, чтобы он летел/отскакивал.
	void					Launch( void );
	// [EN] Think: per-frame debris update: runs physics, emits smoke trail, handles bounce/explode timers and removal. Controls visible debris movement. / [RU] Think: покадровое обновление обломка: физика, дымовой след, таймеры отскока/взрыва/удаления. Управляет движением обломков.
	void					Think( void );
	/* [EN] Killed: called if debris is damaged/destroyed; triggers Explode/Fizzle and removal. [RU] Killed: вызывается при повреждении/уничтожении обломка; запускает Explode/Fizzle и удаление. @param inflictor [EN] Damage source / [RU] Источник урона @param attacker [EN] Attacker / [RU] Атакующий @param damage [EN] Amount / [RU] Урон @param dir [EN] Direction / [RU] Направление @param location [EN] Hit location / [RU] Место */
	void					Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
	// [EN] Explode: debris explodes with damage/effects and removes itself; used for explosive debris. / [RU] Explode: обломок взрывается с уроном/эффектами и удаляется; для взрывных обломков.
	void					Explode( void );
	// [EN] Fizzle: removes debris without explosion (lifetime end/quiet despawn). / [RU] Fizzle: удаляет обломок без взрыва (конец времени жизни/тихое исчезновение).
	void					Fizzle( void );
	/* [EN] Collide: physics callback when debris hits world/actor; plays bounce sound, may explode or stop, returns whether collision handled. [RU] Collide: колбэк физики при ударе обломка о мир/актёра; играет звук отскока, может взорваться/остановиться, возвращает признак обработки. @param collision [EN] Hit trace / [RU] Трейс удара @param velocity [EN] Velocity at impact / [RU] Скорость удара @return [EN] True if handled / [RU] true, если обработано */
	virtual bool			Collide( const trace_t &collision, const idVec3 &velocity );


private:
	// [EN] Weak-safe pointer to debris owner/source entity (for damage credit/ignoring); may be NULL. / [RU] Безопасный указатель на владельца/источник обломка; может быть NULL.
	idEntityPtr<idEntity>	owner;
	// [EN] Rigid-body physics object simulating debris flight, bounce and collisions. / [RU] Объект физики твёрдого тела для полёта, отскоков и столкновений обломка.
	idPhysics_RigidBody		physicsObj;
	// [EN] Smoke particle declaration emitted while debris flies; NULL if no trail. / [RU] Объявление дымовых частиц при полёте обломка; NULL если следа нет.
	const idDeclParticle *	smokeFly;
	// [EN] Game time (ms) of last smoke emission or smoke start; controls smoke timing. / [RU] Время игры (мс) последней эмиссии/старта дыма; управляет таймингом дыма.
	int						smokeFlyTime;
	// [EN] Sound shader played when debris bounces; NULL if no bounce sound. / [RU] Звуковой шейдер при отскоке обломка; NULL если звука нет.
	const idSoundShader *	sndBounce;


	// [EN] Event_Explode: script event handler calling Explode on this debris. / [RU] Event_Explode: обработчик события, вызывающий Explode для обломка.
	void					Event_Explode( void );
	// [EN] Event_Fizzle: script event handler calling Fizzle on this debris. / [RU] Event_Fizzle: обработчик события, вызывающий Fizzle для обломка.
	void					Event_Fizzle( void );
};

// [EN] End of projectile/debris header include guard. / [RU] Конец стража включения заголовка снарядов/обломков.
#endif /* !__GAME_PROJECTILE_H__ */
