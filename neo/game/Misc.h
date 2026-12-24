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
[EN] File overview (Misc.h): miscellaneous map/gameplay entity classes built
     on idEntity/idAFEntity_Gibbable. Includes:
       - idSpawnableEntity: inert spawnable model placeholder;
       - idPlayerStart: player spawn point/teleporter (staged teleport FX,
         private camera/exit, MP push);
       - idActivator: invisible trigger actuator bound to movers/targets;
       - idPathCorner: patrol/wander waypoint for monster AI;
       - idDamagable: damageable prop that changes model/shader and fires
         targets when broken (respawns/hides optionally);
       - idExplodable: hidden object exploding on activation;
       - idSpring and idForceField: physics force entities (spring between two
         bodies, field force/toggle/targets);
       - idAnimated: animated articulated-figure entity (sequence of anims,
         optional ragdoll, missile launch/events/sounds);
       - idStaticEntity/idFuncEmitter/idFuncSmoke/idFuncSplat: static model
         with fade/GUI/snapshot state, particle emitters/smoke/splat;
       - idTextEntity: in-world developer text; idLocationEntity and separator
         entities for location/vacuum names and vacuum portal control;
       - idBeam: connecting beam target/master entity with network sync;
       - idLiquid: touch-triggerable liquid surface model; idShaking:
         parametric shaking object; idEarthQuake: quake sound/push/pulse;
       - idFuncPortal/idFuncAASPortal/idFuncAASObstacle: toggle render portal,
         AAS area portal or AAS obstacle;
       - idFuncRadioChatter: radio voice chatter + HUD reset event;
       - idPhantomObjects: throws/shakes target objects around a player for
         scripted poltergeist events.
     In the game: these entities populate Doom 3 maps - spawn/teleports,
     patrol paths, breakable props, force fields, animated machinery/props,
     particle/smoke FX, quakes, doors' portals/AAS blocking, radio
     transmissions and scripted poltergeist/haunting set pieces.
[RU] Обзор файла (Misc.h): различные сущности карты/геймплея на базе
     idEntity/idAFEntity_Gibbable. Включает:
       - idSpawnableEntity: инертный спавнимый плейсхолдер-модель;
       - idPlayerStart: точка спавна/телепорт игрока (этапы FX телепорта,
         приватная камера/выход, толчок в MP);
       - idActivator: невидимый активатор триггеров для движущихся объектов/
         целей;
       - idPathCorner: точка пути патрулирования/блуждания монстров;
       - idDamagable: разрушаемый объект, меняющий модель/шейдер и
         активирующий цели при разрушении (с опцией скрытия/восстановления);
       - idExplodable: скрытый объект, взрывающийся при активации;
       - idSpring и idForceField: физические силовые сущности (пружина между
         двумя телами, поле сил/переключатель/цели);
       - idAnimated: анимированная AF-сущность (последовательность анимаций,
         опциональный ragdoll, запуск снарядов/события/звуки);
       - idStaticEntity/idFuncEmitter/idFuncSmoke/idFuncSplat: статичная модель
         с затуханием/GUI/снимком, эмиттеры частиц/дым/брызги;
       - idTextEntity: текст для разработчика в мире; idLocationEntity и
         разделители для имён локаций/вакуума и порталов вакуума;
       - idBeam: сущность-луч с целью/мастером и сетевой синхронизацией;
       - idLiquid: жидкостная поверхность с событием касания; idShaking:
         параметрически трясущийся объект; idEarthQuake: звук/толчок/импульсы
         землетрясения;
       - idFuncPortal/idFuncAASPortal/idFuncAASObstacle: переключение портала
         рендера, AAS-портала или AAS-препятствия;
       - idFuncRadioChatter: радиоболтовня + событие сброса HUD;
       - idPhantomObjects: бросает/трясёт целевые объекты вокруг игрока для
         сценарных полтергейст-сцен.
     В игре: эти сущности наполняют карты Doom 3 — спавн/телепорты, пути
     патруля, разрушаемые объекты, силовые поля, анимированная техника/реквизит,
     частицы/дым, землетрясения, порталы/AAS-блокировка дверей, радиопередачи и
     сценарные сцены полтергейста.
=============================================================================
*/
// [EN] Include guard for Misc.h. / [RU] Защита включения Misc.h.
#ifndef __GAME_MISC_H__
// [EN] Define the Misc.h include guard macro. / [RU] Определить макрос защиты заголовка Misc.h.
#define __GAME_MISC_H__


/*
====================
[EN] idSpawnableEntity (original comment translation: "A simple, spawnable
     entity with a model and no functionable ability of it's own. For example,
     it can be used as a placeholder during development, for marking locations
     on maps for script, or for simple placed models without any behavior that
     can be bound to other entities. Should not be subclassed.").
     It is driven by idEntity spawn/physics/rendering only.
[RU] idSpawnableEntity (перевод оригинального комментария: «Простая спавнимая
     сущность с моделью и без собственной функциональности. Например, может
     использоваться как плейсхолдер при разработке, для отметки мест на карте
     для скриптов или для простых размещённых моделей без поведения, которые
     можно привязать к другим сущностям. Не должна наследоваться»).
     Использует только спавн/физику/рендер idEntity.
====================
*/
/*
===============================================================================

idSpawnableEntity

A simple, spawnable entity with a model and no functionable ability of it's own.
For example, it can be used as a placeholder during development, for marking
locations on maps for script, or for simple placed models without any behavior
that can be bound to other entities.  Should not be subclassed.
===============================================================================
*/

// [EN] idSpawnableEntity: inert model entity class used for placed models/markers; behavior comes from idEntity/spawnArgs. / [RU] idSpawnableEntity: инертная модельная сущность для размещённых моделей/маркеров; поведение только от idEntity/spawnArgs.
class idSpawnableEntity : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idSpawnableEntity): registers class type/events (inherits idEntity event handling). / [RU] CLASS_PROTOTYPE(idSpawnableEntity): регистрирует тип класса/события (наследует обработку idEntity).
	CLASS_PROTOTYPE( idSpawnableEntity );

	// [EN] Spawn: inherits/forwards to idEntity::Spawn (no extra setup; just spawns as a renderable entity). / [RU] Spawn: наследует/вызывает idEntity::Spawn (без доп. настройки; спавнится как отображаемая сущность).
	void				Spawn( void );

private:
};

/*
====================
[EN] idPlayerStart (original comment translation: "Potential spawning position
     for players. The first time a player enters the game, they will be at an
     'initial' spot. Targets will be fired when someone spawns in on them. When
     triggered, will cause player to be teleported to spawn spot.").
     Also used as a teleporter: Event_TeleportPlayer selects player/activator,
     optionally plays staged teleport FX (Event_TeleportStage: flash, influence
     view, sound fade, then TeleportPlayer) or uses a private camera view
     entity and EV_Player_ExitTeleporter; direct teleport may push the player
     along the spot's axis in multiplayer; ClientReceiveEvent replicates it.
[RU] idPlayerStart (перевод оригинального комментария: «Потенциальная позиция
     спавна игроков. При первом входе в игру игрок окажется в 'initial' точке.
     При спавне на ней активируются цели. При срабатывании игрок
     телепортируется в точку спавна»).
     Также используется как телепорт: Event_TeleportPlayer выбирает игрока/
     активатора, при желании запускает поэтапный FX телепорта (Event_TeleportStage:
     вспышка, влияние на вид, затухание звука, затем TeleportPlayer) или
     приватную камеру-сущность и EV_Player_ExitTeleporter; прямой телепорт может
     толкнуть игрока по оси точки в мультиплеере; ClientReceiveEvent
     реплицирует событие.
====================
*/
/*
===============================================================================

  Potential spawning position for players.
  The first time a player enters the game, they will be at an 'initial' spot.
  Targets will be fired when someone spawns in on them.

  When triggered, will cause player to be teleported to spawn spot.

===============================================================================
*/

// [EN] idPlayerStart: player spawn/teleport point entity class. / [RU] idPlayerStart: сущность точки спавна/телепорта игрока.
class idPlayerStart : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idPlayerStart): registers class type and events. / [RU] CLASS_PROTOTYPE(idPlayerStart): регистрирует тип и события класса.
	CLASS_PROTOTYPE( idPlayerStart );

	// [EN] idPlayerStart internal event ids: EVENT_TELEPORTPLAYER (client/network teleport event) and EVENT_MAXEVENTS sentinel. / [RU] Внутренние id событий idPlayerStart: EVENT_TELEPORTPLAYER (сетевое событие телепорта) и ограничитель EVENT_MAXEVENTS.
	enum {
		// [EN] EVENT_TELEPORTPLAYER: client-side event carrying the player entity number to start teleport/visual FX. / [RU] EVENT_TELEPORTPLAYER: клиентское событие с номером сущности игрока для запуска телепорта/FX.
		EVENT_TELEPORTPLAYER = idEntity::EVENT_MAXEVENTS,
		// [EN] EVENT_MAXEVENTS: end sentinel of this class's event range. / [RU] EVENT_MAXEVENTS: ограничитель конца диапазона событий класса.
		EVENT_MAXEVENTS
	};

						// [EN] Constructor: initializes base idEntity and teleport state (teleportStage=0). / [RU] Конструктор: инициализирует базовый idEntity и состояние телепорта (teleportStage=0).
						idPlayerStart( void );

	// [EN] Spawn: sets teleportStage=0; base idEntity spawn handles model/spawnArgs (point itself invisible/spawn logic by player selection). / [RU] Spawn: сбрасывает teleportStage=0; базовый спавн idEntity обрабатывает модель/spawnArgs (сама точка невидима/используется при выборе спавна).
	void				Spawn( void );

	// [EN] Save: writes teleportStage to the savegame. / [RU] Save: записывает teleportStage в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads teleportStage from the savegame. / [RU] Restore: читает teleportStage из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] ClientReceiveEvent: handles network EVENT_TELEPORTPLAYER by reading the player entity number and calling Event_TeleportPlayer(player) on the client; falls back to idEntity. / [RU] ClientReceiveEvent: обрабатывает сетевой EVENT_TELEPORTPLAYER, читая номер сущности игрока, и вызывает Event_TeleportPlayer(player) на клиенте; иначе idEntity.
	virtual bool		ClientReceiveEvent( int event, int time, const idBitMsg &msg );

private:
	// [EN] teleportStage: current stage (0..2) of the staged teleport FX sequence (or 0 when idle). / [RU] teleportStage: текущий этап (0..2) поэтапного FX телепорта (или 0 в покое).
	int					teleportStage;

	// [EN] Event_TeleportPlayer: trigger activation handler: uses activator if it is idPlayer else local player; with visualFx spawnArgs runs staged FX, otherwise sends network event (if server) and calls TeleportPlayer immediately. / [RU] Event_TeleportPlayer: обработчик активации: берёт активатора-idPlayer или локального игрока; при spawnArg visualFx запускает поэтапный FX, иначе шлёт сетевое событие (если сервер) и сразу вызывает TeleportPlayer.
	void				Event_TeleportPlayer( idEntity *activator );
	// [EN] Event_TeleportStage: advances staged teleport (0: flash/influence/teleport sound/fade; 1: restore sound fade; 2: clear influence, TeleportPlayer, stop sound, reset stage). / [RU] Event_TeleportStage: продвигает этапы телепорта (0: вспышка/влияние/звук/затухание; 1: вернуть звук; 2: снять влияние, TeleportPlayer, стоп звука, сброс этапа).
	void				Event_TeleportStage( idEntity *player );
	// [EN] TeleportPlayer: moves player here; with visualEffect/visualView camera entity uses private camera/Teleport(destination) and schedules EV_Player_ExitTeleporter; otherwise direct Teleport (plus velocity push from spot axis in MP). / [RU] TeleportPlayer: переносит игрока сюда; при visualEffect/visualView использует приватную камеру-сущность, Teleport(destination) и планирует EV_Player_ExitTeleporter; иначе прямой Teleport (плюс толчок по оси точки в MP).
	void				TeleportPlayer( idPlayer *player );
};


/*
====================
[EN] idActivator (original comment translation: "Non-displayed entity used to
     activate triggers when it touches them. Bind to a mover to have the mover
     activate a trigger as it moves. When target by triggers, activating the
     trigger will toggle the activator on and off. Check 'start_off' to have it
     spawn disabled.").
     It has a small invisible touch clip (4 units) with contents 0; Think runs
     physics and TouchTriggers each frame while thinking (stay_on keeps it
     active after triggering; otherwise it becomes inactive); Event_Activate
     toggles TH_THINK on/off.
[RU] idActivator (перевод оригинального комментария: «Неотображаемая сущность,
     активирующая триггеры при касании. Привяжите к mover, чтобы mover
     активировал триггер при движении. При активации триггером она
     переключается вкл/выкл. start_off — заспавнить выключенной»).
     Имеет маленький невидимый клип касания (4 единицы) с contents 0; Think
     запускает физику и TouchTriggers каждый кадр, пока активна (stay_on
     оставляет активной после срабатывания; иначе выключается); Event_Activate
     переключает TH_THINK.
====================
*/
/*
===============================================================================

  Non-displayed entity used to activate triggers when it touches them.
  Bind to a mover to have the mover activate a trigger as it moves.
  When target by triggers, activating the trigger will toggle the
  activator on and off. Check "start_off" to have it spawn disabled.

===============================================================================
*/

// [EN] idActivator: invisible moving trigger actuator entity class. / [RU] idActivator: класс невидимого движущегося активатора триггеров.
class idActivator : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idActivator): registers type/events. / [RU] CLASS_PROTOTYPE(idActivator): регистрирует тип/события.
	CLASS_PROTOTYPE( idActivator );

	// [EN] Spawn: reads stay_on and start_off spawnArgs, sets 4-unit invisible touch box with contents 0, activates TH_THINK unless start_off. / [RU] Spawn: читает stay_on/start_off, задаёт невидимый бокс касания 4 единицы с contents 0, включает TH_THINK если не start_off.
	void				Spawn( void );

	// [EN] Save: writes stay_on bool to the savegame. / [RU] Save: записывает bool stay_on в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads stay_on bool from the savegame. / [RU] Restore: читает bool stay_on из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] Think: runs physics, and while TH_THINK is set calls TouchTriggers(); on hit, becomes inactive unless stay_on; then presents. / [RU] Think: запускает физику и пока установлен TH_THINK вызывает TouchTriggers(); при касании выключается, если не stay_on; затем Present.
	virtual void		Think( void );

private:
	// [EN] stay_on: if true, the activator stays active (keeps touching triggers) after a trigger fires instead of disabling. / [RU] stay_on: если true, активатор остаётся активным (продолжает касаться триггеров) после срабатывания.
	bool				stay_on;

	// [EN] Event_Activate: EV_Activate handler toggling the activator's TH_THINK active state on/off. / [RU] Event_Activate: обработчик EV_Activate, переключающий активное состояние TH_THINK активатора.
	void				Event_Activate( idEntity *activator );
};


/*
====================
[EN] idPathCorner (original comment translation: "Path entities for monsters to
     follow."). Static/simple entity used as target for patrol/wander paths;
     RandomPath picks a random target idPathCorner (excluding ignore), debug
     draw shows bounds, Event_RandomPath returns such path to a script.
[RU] idPathCorner (перевод оригинального комментария: «Сущности-пути для
     следования монстров»). Простая сущность-цель для патруля/блуждания;
     RandomPath выбирает случайный idPathCorner среди targets (кроме ignore),
     отладка рисует габариты, Event_RandomPath возвращает путь скрипту.
====================
*/
/*
===============================================================================

  Path entities for monsters to follow.

===============================================================================
*/
// [EN] idPathCorner: monster patrol/wander waypoint entity class. / [RU] idPathCorner: класс точки пути патрулирования/блуждания монстров.
class idPathCorner : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idPathCorner): registers type/events (AI_RandomPath). / [RU] CLASS_PROTOTYPE(idPathCorner): регистрирует тип/события (AI_RandomPath).
	CLASS_PROTOTYPE( idPathCorner );

	// [EN] Spawn: empty override (base idEntity spawn handles entity/args; path corners need no extra setup). / [RU] Spawn: пустое переопределение (базовый спавн idEntity; точке пути ничего дополнительно не нужно).
	void				Spawn( void );

	// [EN] DrawDebugInfo: debug draws red bounding boxes at every spawned idPathCorner (developer visualization). / [RU] DrawDebugInfo: отладочная отрисовка красных боксов у всех idPathCorner (визуализация для разработчика).
	static void			DrawDebugInfo( void );

	// [EN] RandomPath: scans source->targets, collects idPathCorner targets excluding ignore, returns a random one (or NULL if none). / [RU] RandomPath: перебирает source->targets, собирает idPathCorner кроме ignore и возвращает случайный (или NULL если нет).
	static idPathCorner *RandomPath( const idEntity *source, const idEntity *ignore );

private:
	// [EN] Event_RandomPath: script event returning RandomPath(this, NULL) entity to the script thread. / [RU] Event_RandomPath: скриптовое событие, возвращающее RandomPath(this, NULL) в поток скрипта.
	void				Event_RandomPath( void );
};


/*
====================
[EN] idDamagable (original comment translation: "Object that fires targets and
     changes shader parms when damaged."). It has health/count; taking damage
     calls BecomeBroken (rate-limited by "wait"/nextTriggerTime): changes model
     to "broken", updates shader TIMEOFFSET/MODE (cycle/forcestate/random
     numstates), activates targets, optionally hides when hideWhenBroken and
     schedules Event_RestoreDamagable; count limits how many breaks before
     damage is disabled; EV_Activate also breaks it.
[RU] idDamagable (перевод оригинального комментария: «Объект, активирующий
     цели и меняющий параметры шейдера при повреждении»). Имеет health/count;
     урон вызывает BecomeBroken (с ограничением по "wait"/nextTriggerTime):
     смена модели на "broken", обновление shader TIMEOFFSET/MODE (cycle/
     forcestate/случайный numstates), активация targets, опциональное скрытие
     hideWhenBroken и планирование Event_RestoreDamagable; count ограничивает
     число разрушений до отключения урона; EV_Activate тоже ломает объект.
====================
*/
/*
===============================================================================

  Object that fires targets and changes shader parms when damaged.

===============================================================================
*/

// [EN] idDamagable: breakable prop entity class. / [RU] idDamagable: класс разрушаемого реквизита.
class idDamagable : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idDamagable): registers type/events. / [RU] CLASS_PROTOTYPE(idDamagable): регистрирует тип/события.
	CLASS_PROTOTYPE( idDamagable );

						// [EN] Constructor: count=0, nextTriggerTime=0. / [RU] Конструктор: count=0, nextTriggerTime=0.
						idDamagable( void );

	// [EN] Save: serializes count and nextTriggerTime to savegame. / [RU] Save: сериализует count и nextTriggerTime в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads count and nextTriggerTime from savegame. / [RU] Restore: читает count и nextTriggerTime из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] Spawn: reads health (default 5), count (default 1), verifies/caches broken model, enables takedamage and solid contents. / [RU] Spawn: читает health (по умолчанию 5), count (1), проверяет/кэширует broken-модель, включает takedamage и твёрдые contents.
	void				Spawn( void );
	// [EN] Killed: damage callback; if before nextTriggerTime restores health (ignores rapid hits), else BecomeBroken(attacker). / [RU] Killed: колбэк урона; до nextTriggerTime восстанавливает health (игнорирует частые удары), иначе BecomeBroken(attacker).
	void				Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );

private:
	// [EN] count: how many times the prop can be broken (decrements; when reaches 0 damage is disabled). / [RU] count: сколько раз объект можно сломать (уменьшается; при 0 урон отключается).
	int					count;
	// [EN] nextTriggerTime: earliest gameLocal.time (ms) when the next break/damage is allowed (wait throttle). / [RU] nextTriggerTime: раннее gameLocal.time (мс) следующего разрушения/урона (задержка wait).
	int					nextTriggerTime;

	// [EN] BecomeBroken: performs break: throttles, decrements count/health, switches model to broken, updates shader parms for animation state, activates targets, hides/restores when hideWhenBroken. / [RU] BecomeBroken: выполняет разрушение: проверяет задержку, уменьшает count/health, меняет модель на broken, обновляет shader-параметры состояния, активирует targets, скрывает/восстанавливает при hideWhenBroken.
	void				BecomeBroken( idEntity *activator );
	// [EN] Event_BecomeBroken: EV_Activate handler calling BecomeBroken(activator). / [RU] Event_BecomeBroken: обработчик EV_Activate, вызывающий BecomeBroken(activator).
	void				Event_BecomeBroken( idEntity *activator );
	// [EN] Event_RestoreDamagable: delayed event restoring health from spawnArgs and Show()ing hidden prop. / [RU] Event_RestoreDamagable: отложенное событие восстановления health из spawnArgs и Show() скрытого объекта.
	void				Event_RestoreDamagable( void );
};


/*
====================
[EN] idExplodable (original comment translation: "Hidden object that explodes
     when activated"). Spawn hides it; Event_Explode (EV_Activate) applies
     RadiusDamage using "def_damage" (default damage_explosion), plays
     snd_explode, sets white/timeoffest shader params, Show()s the explosion
     model briefly, queues EV_Remove after 2 seconds and activates targets.
[RU] idExplodable (перевод оригинального комментария: «Скрытый объект,
     взрывающийся при активации»). Spawn скрывает его; Event_Explode
     (EV_Activate) наносит RadiusDamage с "def_damage" (по умолчанию
     damage_explosion), играет snd_explode, ставит белые shader-параметры/
     timeoffset, кратко показывает модель взрыва через Show(), удаляет через
     2 секунды и активирует targets.
====================
*/
/*
===============================================================================

  Hidden object that explodes when activated

===============================================================================
*/

// [EN] idExplodable: hidden one-shot explosion entity class. / [RU] idExplodable: класс скрытого одноразового взрывающегося объекта.
class idExplodable : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idExplodable): registers type/events. / [RU] CLASS_PROTOTYPE(idExplodable): регистрирует тип/события.
	CLASS_PROTOTYPE( idExplodable );

	// [EN] Spawn: hides the entity until it is activated/exploded. / [RU] Spawn: скрывает сущность до активации/взрыва.
	void				Spawn( void );

private:
	// [EN] Event_Explode: EV_Activate handler performing RadiusDamage, sound/FX/shaders, temporary Show, delayed removal and target activation. / [RU] Event_Explode: обработчик EV_Activate, выполняющий RadiusDamage, звук/эффекты/шейдеры, временный Show, отложенное удаление и активацию targets.
	void				Event_Explode( idEntity *activator );
};


/*
====================
[EN] idSpring: entity implementing a physical spring force between two bodies
     (ent1/ent2, body ids id1/id2, local anchor points p1/p2). Spawn initializes
     idForce_Spring from "constant"/"damping"/"restlength" and posts
     EV_PostSpawn; Event_LinkSpring resolves ent1/ent2 by name (default world),
     sets spring positions and activates TH_THINK; Think evaluates the spring
     force each tick and debug-draws a yellow line between anchors.
[RU] idSpring: сущность физической пружины между двумя телами (ent1/ent2,
     id тел id1/id2, локальные точки крепления p1/p2). Spawn инициализирует
     idForce_Spring из "constant"/"damping"/"restlength" и шлёт EV_PostSpawn;
     Event_LinkSpring находит ent1/ent2 по имени (по умолчанию world), задаёт
     позиции пружины и включает TH_THINK; Think каждый тик вычисляет силу
     пружины и рисует отладочную жёлтую линию между точками.
====================
*/
/*
===============================================================================

  idSpring

===============================================================================
*/

// [EN] idSpring: physical spring force entity class. / [RU] idSpring: класс сущности физической пружины.
class idSpring : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idSpring): registers type/events. / [RU] CLASS_PROTOTYPE(idSpring): регистрирует тип/события.
	CLASS_PROTOTYPE( idSpring );

	// [EN] Spawn: reads id1/id2/point1/point2/constant/damping/restlength, initializes idForce_Spring, clears ent1/ent2 and posts EV_PostSpawn link event. / [RU] Spawn: читает id1/id2/point1/point2/constant/damping/restlength, инициализирует idForce_Spring, очищает ent1/ent2 и шлёт EV_PostSpawn.
	void				Spawn( void );

	// [EN] Think: runs physics, evaluates spring force when thinking, computes anchor world positions for debug line, calls Present. / [RU] Think: запускает физику, вычисляет силу пружины при TH_THINK, считает мировые точки крепления для отладочной линии, вызывает Present.
	virtual void		Think( void );

private:
	// [EN] ent1: first attached entity (NULL until Event_LinkSpring; defaults to world). / [RU] ent1: первая привязанная сущность (NULL до Event_LinkSpring; по умолчанию world).
	idEntity *			ent1;
	// [EN] ent2: second attached entity. / [RU] ent2: вторая привязанная сущность.
	idEntity *			ent2;
	// [EN] id1: physics body/clip model id on ent1 for the spring anchor. / [RU] id1: id физического тела/клип-модели на ent1 для крепления пружины.
	int					id1;
	// [EN] id2: physics body/clip model id on ent2. / [RU] id2: id физического тела на ent2.
	int					id2;
	// [EN] p1: local anchor point on ent1 (transformed by ent1 axis each Think). / [RU] p1: локальная точка крепления на ent1 (умножается на ось ent1 в Think).
	idVec3				p1;
	// [EN] p2: local anchor point on ent2. / [RU] p2: локальная точка крепления на ent2.
	idVec3				p2;
	// [EN] spring: idForce_Spring force generator applying spring/damping forces between the bodies. / [RU] spring: генератор силы idForce_Spring, прикладывающий пружину/демпфирование между телами.
	idForce_Spring		spring;

	// [EN] Event_LinkSpring: EV_PostSpawn handler resolving ent1/ent2 by spawnArgs names, calling spring.SetPosition and activating TH_THINK. / [RU] Event_LinkSpring: обработчик EV_PostSpawn, находящий ent1/ent2 по spawnArgs, вызывающий spring.SetPosition и включающий TH_THINK.
	void				Event_LinkSpring( void );
};


/*
====================
[EN] idForceField: entity owning an idForce_Field volume (attached to its clip
     model) that pushes/affects physics objects: uniform force, explosion,
     implosion, randomTorque, apply force/impulse/velocity, playerOnly/
     monsterOnly filters; can be toggled on/off, saved/restored and can aim a
     uniform force toward its first target via Event_FindTargets.
[RU] idForceField: сущность с объёмом idForce_Field (на её клип-модели),
     воздействующим на физические объекты: однородная сила, взрыв, имплозия,
     случайный момент, применение force/impulse/velocity, фильтры playerOnly/
     monsterOnly; включается/выключается, сохраняется/восстанавливается и
     может направить однородную силу к первой цели через Event_FindTargets.
====================
*/
/*
===============================================================================

  idForceField

===============================================================================
*/

// [EN] idForceField: physical force field entity class. / [RU] idForceField: класс сущности силового поля.
class idForceField : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idForceField): registers type/events. / [RU] CLASS_PROTOTYPE(idForceField): регистрирует тип/события.
	CLASS_PROTOTYPE( idForceField );

	// [EN] Save: writes the idForce_Field static object to savegame. / [RU] Save: записывает статический объект idForce_Field в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads the idForce_Field static object from savegame. / [RU] Restore: читает статический объект idForce_Field из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] Spawn: configures force type (uniform/explosion/implosion/randomTorque), apply type (force/impulse/velocity), player/monster filters, moves clip model to forceField, starts TH_THINK if start_on. / [RU] Spawn: настраивает тип силы (uniform/explosion/implosion/randomTorque), тип применения (force/impulse/velocity), фильтры игрок/монстр, переносит клип-модель в forceField, включает TH_THINK при start_on.
	void				Spawn( void );

	// [EN] Think: evaluates the force field each tick while TH_THINK active, then calls Present. / [RU] Think: вычисляет силовое поле каждый тик при TH_THINK, затем Present.
	virtual void		Think( void );

private:
	// [EN] forceField: idForce_Field volume that computes and applies the force to bodies touching its clip model. / [RU] forceField: объём idForce_Field, вычисляющий и применяющий силу к телам в своей клип-модели.
	idForce_Field		forceField;

	// [EN] Toggle: switches force field evaluation on/off by toggling TH_THINK. / [RU] Toggle: переключает вычисление силового поля вкл/выкл через TH_THINK.
	void				Toggle( void );

	// [EN] Event_Activate: EV_Activate handler: toggles the field now and schedules EV_Toggle after "wait" delay (temporary activation/deactivation). / [RU] Event_Activate: обработчик EV_Activate: переключает поле сейчас и планирует EV_Toggle через "wait" (временная активация/деактивация).
	void				Event_Activate( idEntity *activator );
	// [EN] Event_Toggle: EV_Toggle handler calling Toggle(). / [RU] Event_Toggle: обработчик EV_Toggle, вызывающий Toggle().
	void				Event_Toggle( void );
	// [EN] Event_FindTargets: resolves target entities and sets uniform field force direction toward the first target's origin (relative to field origin). / [RU] Event_FindTargets: находит целевые сущности и задаёт направление однородной силы к origin первой цели (относительно origin поля).
	void				Event_FindTargets( void );
};


/*
====================
[EN] idAnimated: articulated-figure (AF) entity that plays one animation or a
     numbered sequence anim1..animN, with optional sound bone, combat clip
     model/takeDamage, ragdoll start/restore, footstep events and scripted
     "launchMissiles" events that fire projectiles from a launch joint toward a
     target joint over several shots. Used for animated machinery/props,
     scripted monsters/corpses or scripted set pieces.
[RU] idAnimated: AF-сущность, проигрывающая одну анимацию или
     пронумерованную последовательность anim1..animN, с опциональной костью
     звука, боевой клип-моделью/уроном, запуском ragdoll, событиями шагов и
     скриптовыми событиями "launchMissiles", стреляющими снарядами из кости
     запуска в целевую кость несколькими выстрелами. Используется для
     анимированной техники/реквизита, сценарных монстров/трупов и сцен.
====================
*/
/*
===============================================================================

  idAnimated

===============================================================================
*/

// [EN] idAnimated: animated AF entity class for map machinery/props/scripted sequences. / [RU] idAnimated: класс анимированной AF-сущности для техники/реквизита/сценариев.
class idAnimated : public idAFEntity_Gibbable {
public:
	// [EN] CLASS_PROTOTYPE(idAnimated): registers type/events. / [RU] CLASS_PROTOTYPE(idAnimated): регистрирует тип/события.
	CLASS_PROTOTYPE( idAnimated );

							// [EN] Constructor: initializes anim/blend/soundJoint/activator/activated/num_anims. / [RU] Конструктор: инициализирует anim/blend/soundJoint/activator/activated/num_anims.
							idAnimated();
							// [EN] Destructor: deletes the optional combatModel clip model and cleans base AF entity resources. / [RU] Деструктор: удаляет опциональную combatModel и очищает ресурсы базовой AF-сущности.
							~idAnimated();

	// [EN] Save: serializes animation index/state, blendFrames, soundJoint, activator/activated, num_anims and timing to savegame. / [RU] Save: сериализует индекс/состояние анимации, blendFrames, soundJoint, activator/activated, num_anims и тайминги в сохранение.
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores animation/state fields from savegame. / [RU] Restore: восстанавливает поля анимации/состояния из сохранения.
	void					Restore( idRestoreGame *savefile );

	// [EN] Spawn: resolves sound_bone joint, loads ragdoll AF, sets combatModel/takeDamage, reads blend_in/num_anims/anim/anim1, hide/start_anim, wait trigger event. / [RU] Spawn: находит кость sound_bone, загружает ragdoll AF, включает combatModel/takeDamage, читает blend_in/num_anims/anim/anim1, hide/start_anim, планирует событие wait.
	void					Spawn( void );
	// [EN] LoadAF: loads the articulated-figure ragdoll file named by spawnArg "ragdoll" into af; returns false if not specified/loaded. / [RU] LoadAF: загружает файл ragdoll из spawnArg "ragdoll" в af; false если не задан/не загружен.
	virtual bool			LoadAF( void );
	// [EN] StartRagdoll: activates ragdoll physics from current pose if AF loaded (disables normal clip first); returns false if no AF. / [RU] StartRagdoll: запускает физику ragdoll из текущей позы при загруженном AF (сначала отключает обычный клип); false если AF нет.
	bool					StartRagdoll( void );
	// [EN] GetPhysicsToSoundTransform: uses the animation soundJoint transform for sound playback position/orientation (axis from renderEntity). / [RU] GetPhysicsToSoundTransform: использует трансформацию soundJoint для позиции/ориентации звука (ось из renderEntity).
	virtual bool			GetPhysicsToSoundTransform( idVec3 &origin, idMat3 &axis );

private:
	// [EN] num_anims: number of animation sequence entries anim1..animN (0 = single anim). / [RU] num_anims: число анимаций последовательности anim1..animN (0 = одна anim).
	int						num_anims;
	// [EN] current_anim_index: index of the next animation in the sequence (1..num_anims). / [RU] current_anim_index: индекс следующей анимации последовательности (1..num_anims).
	int						current_anim_index;
	// [EN] anim: resolved idAnim index for single-animation mode. / [RU] anim: индекс анимации idAnim для одиночного режима.
	int						anim;
	// [EN] blendFrames: number of frames used to blend between animations (blend_in spawnArg). / [RU] blendFrames: число кадров смешивания между анимациями (spawn-аргумент blend_in).
	int						blendFrames;
	// [EN] soundJoint: joint handle (sound_bone) at which positional sounds are played. / [RU] soundJoint: хэндл кости (sound_bone) для позиционных звуков.
	jointHandle_t			soundJoint;
	// [EN] activator: safe pointer to the entity that activated this animated object (passed to targets/events). / [RU] activator: безопасный указатель на сущность, активировавшую объект (передаётся целям/событиям).
	idEntityPtr<idEntity>	activator;
	// [EN] activated: true once the single-animation object has started (prevents repeat activation). / [RU] activated: true после запуска одноразовой анимации (запрет повторной активации).
	bool					activated;

	// [EN] PlayNextAnim: plays the next animX in sequence (with blend and cycle count), schedules EV_AnimDone and triggers ActivateTargets/events when done. / [RU] PlayNextAnim: проигрывает следующую animX последовательности (со смешиванием и числом циклов), планирует EV_AnimDone и активирует targets/события по завершении.
	void					PlayNextAnim( void );

	// [EN] Event_Activate: EV_Activate handler: if sequence mode calls PlayNextAnim and stores activator; otherwise (once) starts Event_Start via EV_Animated_Start. / [RU] Event_Activate: обработчик EV_Activate: в режиме последовательности вызывает PlayNextAnim и запоминает activator; иначе (однократно) запускает Event_Start через EV_Animated_Start.
	void					Event_Activate( idEntity *activator );
	// [EN] Event_Start: shows entity, plays sequence/single anim (cycle count), sets shader TIMEOFFSET, forces animator/visual update. / [RU] Event_Start: показывает сущность, запускает последовательность/одну анимацию (с числом циклов), ставит shader TIMEOFFSET, обновляет аниматор/визуал.
	void					Event_Start( void );
	// [EN] Event_StartRagdoll: script event starting ragdoll physics (StartRagdoll) for this animated entity. / [RU] Event_StartRagdoll: скриптовое событие запуска физики ragdoll (StartRagdoll).
	void					Event_StartRagdoll( void );
	// [EN] Event_AnimDone: animation-end event carrying animIndex; advances/finishes the animation sequence or activates targets. / [RU] Event_AnimDone: событие конца анимации с animIndex; продвигает/завершает последовательность или активирует targets.
	void					Event_AnimDone( int animIndex );
	// [EN] Event_Footstep: plays "snd_footstep" sound on body channel (animation footstep event). / [RU] Event_Footstep: проигрывает звук "snd_footstep" на телесном канале (событие шага анимации).
	void					Event_Footstep( void );
	// [EN] Event_LaunchMissiles: script event resolving projectile def/joints and scheduling repeated missile launches (projectilename, sound, launchjoint, targetjoint, numshots, framedelay). / [RU] Event_LaunchMissiles: скриптовое событие, находящее def снаряда/кости и планирующее серию запусков (projectilename, sound, launchjoint, targetjoint, numshots, framedelay).
	void					Event_LaunchMissiles( const char *projectilename, const char *sound, const char *launchjoint, const char *targetjoint, int numshots, int framedelay );
	// [EN] Event_LaunchMissilesUpdate: fires one projectile from launchjoint toward targetjoint, recurses after framedelay while numshots > 0. / [RU] Event_LaunchMissilesUpdate: запускает один снаряд из launchjoint в targetjoint и повторяется через framedelay, пока numshots > 0.
	void					Event_LaunchMissilesUpdate( int launchjoint, int targetjoint, int numshots, int framedelay );
};


/*
====================
[EN] idStaticEntity: non-moving map entity with model/color/GUI that can be
     hidden/shown, faded to a color over time, toggled by EV_Activate (flips
     shader TIMEOFFSET/MODE and visibility when "hide" key exists), optionally
     runs its GUI via Think (expensive runGui) and replicates hidden/color/GUI
     state in snapshots. Some static entities may be optimized into inline
     geometry by dmap.
[RU] idStaticEntity: неподвижная сущность карты с моделью/цветом/GUI, которую
     можно скрывать/показывать, плавно менять цвет, переключать EV_Activate
     (меняет shader TIMEOFFSET/MODE и видимость при ключе "hide"), при
     runGui обновляет GUI в Think и передаёт скрытость/цвет/GUI в снимках.
     Часть статических сущностей может оптимизироваться dmap во встроенную
     геометрию.
====================
*/
/*
===============================================================================

  idStaticEntity

===============================================================================
*/

// [EN] idStaticEntity: static model entity class with fade/GUI/toggle support. / [RU] idStaticEntity: класс статической модельной сущности с затуханием/GUI/переключением.
class idStaticEntity : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idStaticEntity): registers type/events. / [RU] CLASS_PROTOTYPE(idStaticEntity): регистрирует тип/события.
	CLASS_PROTOTYPE( idStaticEntity );

						// [EN] Constructor: initializes spawnTime/active/fade fields/runGui. / [RU] Конструктор: инициализирует spawnTime/active/поля затухания/runGui.
						idStaticEntity( void );

	// [EN] Save: writes spawnTime/active/fadeFrom/fadeTo/fadeStart/fadeEnd/runGui to savegame. / [RU] Save: записывает spawnTime/active/fadeFrom/fadeTo/fadeStart/fadeEnd/runGui в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads saved static entity state from savegame. / [RU] Restore: читает сохранённое состояние статической сущности из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] Spawn: hides inline/inlineAllStatics entities; sets solid/hidden contents, random shader time for .prt particles, resets fades, enables TH_THINK if runGui. / [RU] Spawn: скрывает inline/inlineAllStatics сущности; задаёт solid/hidden contents, случайный shader time для .prt, сбрасывает затухание, включает TH_THINK при runGui.
	void				Spawn( void );
	// [EN] ShowEditingDialog: opens the particle editor tool for this entity's spawnArgs (developer/editing helper). / [RU] ShowEditingDialog: открывает редактор частиц для spawnArgs этой сущности (помощник разработчика/редактора).
	void				ShowEditingDialog( void );
	// [EN] Hide: hides rendered entity via idEntity::Hide and clears physics contents to 0. / [RU] Hide: скрывает сущность через idEntity::Hide и обнуляет contents физики.
	virtual void		Hide( void );
	// [EN] Show: shows entity via idEntity::Show and restores CONTENTS_SOLID if solid spawnArg set. / [RU] Show: показывает сущность через idEntity::Show и возвращает CONTENTS_SOLID при spawnArg solid.
	virtual void		Show( void );
	// [EN] Fade: starts color interpolation from current color to `to` over fadeTime seconds (activates TH_THINK). / [RU] Fade: запускает интерполяцию цвета от текущего к `to` за fadeTime секунд (включает TH_THINK).
	void				Fade( const idVec4 &to, float fadeTime );
	// [EN] Think: base think plus per-frame GUI StateChanged when runGui (unless PDA open) and color fade interpolation/deactivation. / [RU] Think: базовый think плюс обновление GUI StateChanged при runGui (если PDA не открыт) и интерполяция затухания цвета.
	virtual void		Think( void );

	// [EN] WriteToSnapshot: writes physics, bind, color, GUI and hidden bit for network snapshot sync. / [RU] WriteToSnapshot: пишет физику, привязку, цвет, GUI и бит скрытости для сетевого снимка.
	virtual void		WriteToSnapshot( idBitMsgDelta &msg ) const;
	// [EN] ReadFromSnapshot: reads snapshot fields, hides/shows if changed, updates visuals on change. / [RU] ReadFromSnapshot: читает поля снимка, скрывает/показывает при изменении, обновляет визуал при изменениях.
	virtual void		ReadFromSnapshot( const idBitMsgDelta &msg );

private:
	// [EN] Event_Activate: EV_Activate handler: resets spawnTime, toggles active, flips hide if spawnArg "hide" exists, updates shader TIMEOFFSET/parm5/MODE, requests visuals update. / [RU] Event_Activate: обработчик EV_Activate: сбрасывает spawnTime, переключает active, переворачивает видимость при spawnArg "hide", обновляет shader TIMEOFFSET/parm5/MODE, запрашивает обновление визуала.
	void				Event_Activate( idEntity *activator );

	// [EN] spawnTime: gameLocal.time (ms) when the entity spawned/was last activated. / [RU] spawnTime: gameLocal.time (мс) спавна/последней активации сущности.
	int					spawnTime;
	// [EN] active: current toggled state (affects shader parm[5] and TIMEOFFSET/MODE). / [RU] active: текущее переключаемое состояние (влияет на shader parm[5] и TIMEOFFSET/MODE).
	bool				active;
	// [EN] fadeFrom: starting RGBA color when Fade() began. / [RU] fadeFrom: начальный RGBA-цвет при запуске Fade().
	idVec4				fadeFrom;
	// [EN] fadeTo: target RGBA color of the current fade. / [RU] fadeTo: целевой RGBA-цвет текущего затухания.
	idVec4				fadeTo;
	// [EN] fadeStart: gameLocal.time (ms) when the fade started. / [RU] fadeStart: gameLocal.time (мс) начала затухания.
	int					fadeStart;
	// [EN] fadeEnd: gameLocal.time (ms) when the fade finishes (0 = no fade). / [RU] fadeEnd: gameLocal.time (мс) окончания затухания (0 = нет).
	int					fadeEnd;
	// [EN] runGui: if true, Think keeps the entity active (TH_THINK) to update renderEntity GUI state each frame. / [RU] runGui: если true, Think держит сущность активной (TH_THINK) для обновления GUI renderEntity каждый кадр.
	bool				runGui;
};


/*
====================
[EN] idFuncEmitter: static entity carrying a particle emitter model/shader
     (e.g. fire/steam/teleporter particle). Spawn can start hidden/stopped
     (start_off sets PARTICLE_STOPTIME); Event_Activate toggles visibility and
     particle stop time; replicates hidden state in network snapshots.
[RU] idFuncEmitter: статическая сущность-эмиттер частиц (модель/шейдер,
     например огонь/пар/телепорт). Spawn может стартовать скрытой/остановленной
     (start_off выставляет PARTICLE_STOPTIME); Event_Activate переключает
     видимость и время остановки частиц; скрытость реплицируется в снимках.
====================
*/
/*
===============================================================================

idFuncEmitter

===============================================================================
*/

// [EN] idFuncEmitter: particle emitter static entity class. / [RU] idFuncEmitter: класс статической сущности-эмиттера частиц.
class idFuncEmitter : public idStaticEntity {
public:
	// [EN] CLASS_PROTOTYPE(idFuncEmitter): registers type/events. / [RU] CLASS_PROTOTYPE(idFuncEmitter): регистрирует тип/события.
	CLASS_PROTOTYPE( idFuncEmitter );

						// [EN] Constructor: hidden = false. / [RU] Конструктор: hidden = false.
						idFuncEmitter( void );

	// [EN] Save: writes hidden bool to savegame. / [RU] Save: записывает bool hidden в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads hidden bool from savegame. / [RU] Restore: читает bool hidden из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] Spawn: if start_off, sets hidden=true and SHADERPARM_PARTICLE_STOPTIME=MS2SEC(1) to freeze particles; otherwise hidden=false. / [RU] Spawn: при start_off ставит hidden=true и SHADERPARM_PARTICLE_STOPTIME=MS2SEC(1) для остановки частиц; иначе hidden=false.
	void				Spawn( void );
	// [EN] Event_Activate: toggles hidden/PARTICLE_STOPTIME (turns emitter on/off). / [RU] Event_Activate: переключает hidden/PARTICLE_STOPTIME (вкл/выкл эмиттер).
	void				Event_Activate( idEntity *activator );

	// [EN] WriteToSnapshot: base static snapshot plus hidden particle-emitter state. / [RU] WriteToSnapshot: базовый снимок статической сущности плюс скрытое состояние эмиттера.
	virtual void		WriteToSnapshot( idBitMsgDelta &msg ) const;
	// [EN] ReadFromSnapshot: restores static state and hidden/particle stop state on clients. / [RU] ReadFromSnapshot: восстанавливает состояние статической сущности и скрытость/остановку эмиттера на клиентах.
	virtual void		ReadFromSnapshot( const idBitMsgDelta &msg );

private:
	// [EN] hidden: true when emitter particles are stopped/hidden. / [RU] hidden: true когда частицы эмиттера остановлены/скрыты.
	bool				hidden;

};


/*
====================
[EN] idFuncSmoke: entity that emits a global smoke particle trail declared in
     "smoke" spawnArg at its origin. Spawn reads particle decl, start_off
     handling; Think calls gameLocal.smokeParticles->EmitSmoke each frame while
     TH_UPDATEPARTICLES active (restarting continuous smoke or stopping once
     finite smoke finishes); Event_Activate toggles/restarts emission.
[RU] idFuncSmoke: сущность, испускающая глобальный шлейф дыма из
     декларации "smoke" в своём origin. Spawn читает декларацию частиц и
     start_off; Think каждый кадр вызывает gameLocal.smokeParticles->EmitSmoke,
     пока активен TH_UPDATEPARTICLES (перезапуская непрерывный дым или
     останавливаясь после конечного); Event_Activate переключает/перезапускает
     испускание.
====================
*/
/*
===============================================================================

idFuncSmoke

===============================================================================
*/

// [EN] idFuncSmoke: smoke trail particle entity class. / [RU] idFuncSmoke: класс сущности дымового шлейфа.
class idFuncSmoke : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idFuncSmoke): registers type/events. / [RU] CLASS_PROTOTYPE(idFuncSmoke): регистрирует тип/события.
	CLASS_PROTOTYPE( idFuncSmoke );

							// [EN] Constructor: smokeTime=0, smoke=NULL, restart=false. / [RU] Конструктор: smokeTime=0, smoke=NULL, restart=false.
							idFuncSmoke();

	// [EN] Spawn: resolves "smoke" particle decl; start_off disables; otherwise sets smokeTime=now, restart=true, activates TH_UPDATEPARTICLES; contents=0. / [RU] Spawn: находит декларацию частиц "smoke"; start_off выключает; иначе smokeTime=сейчас, restart=true, включает TH_UPDATEPARTICLES; contents=0.
	void					Spawn( void );

	// [EN] Save: writes smokeTime, smoke particle decl and restart flag to savegame. / [RU] Save: записывает smokeTime, декларацию частиц smoke и флаг restart в сохранение.
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads smokeTime, smoke particle and restart flag from savegame. / [RU] Restore: читает smokeTime, частицы smoke и restart из сохранения.
	void					Restore( idRestoreGame *savefile );

	// [EN] Think: if not dormant/has smoke, emits smoke from origin each frame while TH_UPDATEPARTICLES and visible; restarts emission if restart flag or finishes when EmitSmoke returns false. / [RU] Think: если не спит и есть дым, испускает дым из origin каждый кадр при TH_UPDATEPARTICLES и видимости; перезапускает при restart или завершается, когда EmitSmoke вернул false.
	virtual void			Think( void );
	// [EN] Event_Activate: toggles smoke emission: if active, sets restart=false (stop after current particles); else activates/restarts with smokeTime=now. / [RU] Event_Activate: переключает испускание дыма: если активно — restart=false (догорает); иначе включает/перезапускает с smokeTime=сейчас.
	void					Event_Activate( idEntity *activator );

private:
	// [EN] smokeTime: gameLocal.time (ms) when the current smoke trail emission started (used as particle time offset). / [RU] smokeTime: gameLocal.time (мс) начала текущего испускания дыма (смещение времени частиц).
	int						smokeTime;
	// [EN] smoke: resolved idDeclParticle declaration of the smoke effect, or NULL. / [RU] smoke: найденная декларация idDeclParticle дымового эффекта или NULL.
	const idDeclParticle *	smoke;
	// [EN] restart: true when emission should restart automatically after finishing (continuous smoke). / [RU] restart: true когда испускание должно автоматически перезапускаться после завершения (непрерывный дым).
	bool					restart;
};


/*
====================
[EN] idFuncSplat: particle emitter subclass whose activation also schedules a
     blood/splat decal burst (Event_Splat projects random "mtr_splat*" decals
     with splatCount/size/distance/angle and plays snd_splat) after splatDelay,
     and plays snd_spurt immediately. Used for gore/debris bursts.
[RU] idFuncSplat: наследник эмиттера частиц, активация которого планирует
     всплеск декалей/крови (Event_Splat проецирует случайные декали
     "mtr_splat*" с splatCount/size/distance/angle и играет snd_splat) через
     splatDelay и сразу играет snd_spurt. Для всплесков крови/обломков.
====================
*/
/*
===============================================================================

idFuncSplat

===============================================================================
*/

// [EN] idFuncSplat: emitter entity class with delayed splat decal burst. / [RU] idFuncSplat: класс эмиттера с отложенным всплеском декалей.
class idFuncSplat : public idFuncEmitter {
public:
	// [EN] CLASS_PROTOTYPE(idFuncSplat): registers type/events. / [RU] CLASS_PROTOTYPE(idFuncSplat): регистрирует тип/события.
	CLASS_PROTOTYPE( idFuncSplat );

	// [EN] Constructor: initializes idFuncEmitter base (hidden=false). / [RU] Конструктор: инициализирует базовый idFuncEmitter (hidden=false).
	idFuncSplat( void );

	// [EN] Spawn: empty override (base emitter spawn handles start_off/model). / [RU] Spawn: пустое переопределение (базовый спавн эмиттера).
	void				Spawn( void );

private:
	// [EN] Event_Activate: toggles emitter and triggers splat burst (starts snd_spurt, schedules Event_Splat after splatDelay). / [RU] Event_Activate: переключает эмиттер и запускает всплеск (snd_spurt, планирует Event_Splat через splatDelay).
	void				Event_Activate( idEntity *activator );
	// [EN] Event_Splat: projects splatCount random "mtr_splat" decals downward from origin with splatSize/splatDistance/splatAngle and plays snd_splat. / [RU] Event_Splat: проецирует splatCount случайных декалей "mtr_splat" вниз из origin с splatSize/splatDistance/splatAngle и играет snd_splat.
	void				Event_Splat();
};


/*
====================
[EN] idTextEntity: in-world debug/注释 text entity. Spawn reads "text" and
     "playerOriented" and activates TH_THINK only when developer cvar or
     "force" is set; Think draws the text in the 3D world (oriented to player
     view or entity axis) and debug arrows to its targets. Not shown in normal
     gameplay unless forced.
[RU] idTextEntity: текстовая сущность для отладочных надписей в мире. Spawn
     читает "text"/"playerOriented" и включает TH_THINK только при developer
     или "force"; Think рисует текст в 3D-мире (к игроку или по оси сущности) и
     отладочные стрелки к targets. В обычной игре не видна без force.
====================
*/
/*
===============================================================================

idTextEntity

===============================================================================
*/

// [EN] idTextEntity: in-world developer text entity class. / [RU] idTextEntity: класс текстовой сущности для отладки в мире.
class idTextEntity : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idTextEntity): registers type/events. / [RU] CLASS_PROTOTYPE(idTextEntity): регистрирует тип/события.
	CLASS_PROTOTYPE( idTextEntity );

	// [EN] Spawn: caches text/playerOriented/force; activates TH_THINK if developer cvar or force set. / [RU] Spawn: кэширует text/playerOriented/force; включает TH_THINK при developer или force.
	void				Spawn( void );

	// [EN] Save: writes text string and playerOriented bool to savegame. / [RU] Save: записывает строку text и bool playerOriented в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads text string and playerOriented bool from savegame. / [RU] Restore: читает строку text и bool playerOriented из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] Think: if TH_THINK, draws text at origin (player-facing or entity axis) and blue debug arrows from origin to each target; otherwise deactivates all think flags. / [RU] Think: при TH_THINK рисует текст в origin (к игроку или по оси) и синие отладочные стрелки к targets; иначе снимает все think-флаги.
	virtual void		Think( void );

private:
	// [EN] text: text string to display (also accessible to scripts? cached from spawnArgs). / [RU] text: отображаемая строка текста (кэшируется из spawnArgs).
	idStr				text;
	// [EN] playerOriented: if true text faces the local player's view angles instead of entity axis. / [RU] playerOriented: если true, текст обращён к виду локального игрока вместо оси сущности.
	bool				playerOriented;
};


/*
====================
[EN] idLocationEntity: named map location volume/point ("location" spawnArg)
     used by gameLocal.SpreadLocations/LocationForPoint to show the current
     area name in the player's HUD.
[RU] idLocationEntity: именованная локация карты ("location" spawnArg),
     используемая gameLocal.SpreadLocations/LocationForPoint для показа
     названия текущей области в HUD игрока.
====================
*/
/*
===============================================================================

idLocationEntity

===============================================================================
*/

// [EN] idLocationEntity: map location-name entity class. / [RU] idLocationEntity: класс сущности-названия локации карты.
class idLocationEntity : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idLocationEntity): registers type. / [RU] CLASS_PROTOTYPE(idLocationEntity): регистрирует тип.
	CLASS_PROTOTYPE( idLocationEntity );

	// [EN] Spawn: base idEntity spawn; location entity registers with gameLocal via location system/SpreadLocations. / [RU] Spawn: базовый спавн idEntity; локация регистрируется через систему локаций/SpreadLocations.
	void				Spawn( void );

	// [EN] GetLocation: returns localized location name string for this entity (from spawnArgs "location"). / [RU] GetLocation: возвращает локализованную строку названия локации (из spawnArgs "location").
	const char *		GetLocation( void ) const;

private:
};

// [EN] idLocationSeparatorEntity: invisible entity used to separate/define boundaries between location areas (split location volumes). / [RU] idLocationSeparatorEntity: невидимая сущность-разделитель границ между локациями.
class idLocationSeparatorEntity : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idLocationSeparatorEntity): registers type. / [RU] CLASS_PROTOTYPE(idLocationSeparatorEntity): регистрирует тип.
	CLASS_PROTOTYPE( idLocationSeparatorEntity );

	// [EN] Spawn: base idEntity spawn; marks location separator (used by gameLocal location spreading). / [RU] Spawn: базовый спавн idEntity; отмечает разделитель локаций (для распространения локаций gameLocal).
	void				Spawn( void );

private:
};

// [EN] idVacuumSeparatorEntity (original source comments in Misc.cpp misspell separator as "Seperator"): entity placed at a portal/window that can be triggered to let vacuum (outside/no-air) through the portal, e.g. a blown-out window in a vacuum level. Spawn finds the render portal at its origin; Event_Activate toggles portal state and vacuum area; Save/Restore persist portal/state. / [RU] idVacuumSeparatorEntity (в комментариях Misc.cpp опечатка "Seperator"): сущность у портала/окна, которую можно активировать, чтобы впустить вакуум (внешнюю зону без воздуха) через портал, например выбитое окно на уровне с вакуумом. Spawn находит портал рендера в origin; Event_Activate переключает портал и зону вакуума; Save/Restore сохраняют состояние.
class idVacuumSeparatorEntity : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idVacuumSeparatorEntity): registers type/events. / [RU] CLASS_PROTOTYPE(idVacuumSeparatorEntity): регистрирует тип/события.
	CLASS_PROTOTYPE( idVacuumSeparatorEntity );

						// [EN] Constructor: portal handle = 0. / [RU] Конструктор: хэндл портала = 0.
						idVacuumSeparatorEntity( void );

	// [EN] Spawn: finds render portal intersecting bounds around "origin" spawnArg (expanded 16); warns if none; sets up portal/vacuum area state. / [RU] Spawn: находит портал рендера у bounds вокруг spawnArg "origin" (расширение 16); предупреждает если нет; настраивает состояние портала/зоны вакуума.
	void				Spawn( void );

	// [EN] Save: writes portal handle and current render portal state to savegame. / [RU] Save: записывает хэндл портала и текущее состояние портала рендера в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads portal handle/state and re-applies portal state via gameLocal.SetPortalState. / [RU] Restore: читает хэндл/состояние портала и применяет его через gameLocal.SetPortalState.
	void				Restore( idRestoreGame *savefile );

	// [EN] Event_Activate: EV_Activate handler toggling the portal/vacuum state (opens/closes vacuum flow through the window). / [RU] Event_Activate: обработчик EV_Activate, переключающий состояние портала/вакуума (открыть/закрыть поток вакуума через окно).
	void				Event_Activate( idEntity *activator );

private:
	// [EN] portal: render world portal handle (qhandle_t) found at Spawn. / [RU] portal: хэндл портала render world (qhandle_t), найденный в Spawn.
	qhandle_t			portal;
};

// [EN] idVacuumEntity: marker entity defining a vacuum/no-air volume in the map (used with gameLocal.vacuumAreaNum to drain player air). / [RU] idVacuumEntity: сущность-маркер объёма вакуума/без воздуха на карте (с gameLocal.vacuumAreaNum для отнимания воздуха у игрока).
class idVacuumEntity : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idVacuumEntity): registers type. / [RU] CLASS_PROTOTYPE(idVacuumEntity): регистрирует тип.
	CLASS_PROTOTYPE( idVacuumEntity );

	// [EN] Spawn: base spawn plus vacuum-area registration (gameLocal.vacuumAreaNum) when appropriate. / [RU] Spawn: базовый спавн и регистрация зоны вакуума (gameLocal.vacuumAreaNum).
	void				Spawn( void );

private:
};


/*
====================
[EN] idBeam: beam entity visualised as "_BEAM" model between its origin and a
     target beam/point. Spawn sets width shader parm, hides until linked,
     posts EV_PostSpawn; Event_MatchTarget links to a target idBeam and sets
     itself as that target's master; a master beam follows its slave's origin
     via Think/SetBeamTarget; Event_Activate toggles visibility; Show sets beam
     end to target origin; snapshot sync handles active state/physics.
[RU] idBeam: сущность-луч (модель "_BEAM") между своим origin и целевым
     лучом/точкой. Spawn задаёт ширину в shader-параметре, скрывает до
     связывания, шлёт EV_PostSpawn; Event_MatchTarget связывает с целевым
     idBeam и назначает себя его мастером; мастер-луч в Think/SetBeamTarget
     следует за origin ведомого; Event_Activate переключает видимость; Show
     ставит конец луча в origin цели; снимок синхронизирует состояние/физику.
====================
*/
/*
===============================================================================

  idBeam

===============================================================================
*/

// [EN] idBeam: beam/laser/lightning line entity class. / [RU] idBeam: класс сущности луча/лазера/молнии.
class idBeam : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idBeam): registers type/events. / [RU] CLASS_PROTOTYPE(idBeam): регистрирует тип/события.
	CLASS_PROTOTYPE( idBeam );

						// [EN] Constructor: initializes base entity (target/master pointers cleared via idEntityPtr defaults; beam hidden until spawned). / [RU] Конструктор: инициализирует базовую сущность (указатели target/master пустые; луч скрыт до Spawn).
						idBeam();

	// [EN] Spawn: reads width into SHADERPARM_BEAM_WIDTH, sets "_BEAM" model, hides initially and posts EV_PostSpawn. / [RU] Spawn: читает width в SHADERPARM_BEAM_WIDTH, ставит модель "_BEAM", изначально скрывает и шлёт EV_PostSpawn.
	void				Spawn( void );

	// [EN] Save: writes target/master idEntityPtr spawn ids and entity state to savegame. / [RU] Save: записывает spawn id ссылок target/master и состояние сущности в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads target/master pointers and state from savegame. / [RU] Restore: читает указатели target/master и состояние из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] Think: hides if target disappeared, runs physics, and if it has a master beam updates the master's beam target to own origin (or own beam endpoint via master relationship). / [RU] Think: скрывает при исчезновении цели, запускает физику и при наличии мастера обновляет endpoint мастера на свой origin.
	virtual void		Think( void );

	// [EN] SetMaster: assigns masterbeam as this beam's master (called by Event_MatchTarget). / [RU] SetMaster: назначает masterbeam мастером этого луча (вызывается Event_MatchTarget).
	void				SetMaster( idBeam *masterbeam );
	// [EN] SetBeamTarget: updates beam end shader parms (BEAM_END_X/Y/Z) to origin and calls UpdateVisuals if changed. / [RU] SetBeamTarget: обновляет конечные shader-параметры луча (BEAM_END_X/Y/Z) на origin и вызывает UpdateVisuals при изменении.
	void				SetBeamTarget( const idVec3 &origin );

	// [EN] Show: shows the beam and immediately snaps its end point to target beam's current origin. / [RU] Show: показывает луч и сразу ставит его конец в текущий origin цели.
	virtual void		Show( void );

	// [EN] WriteToSnapshot: writes physics/bind/active beam state to network snapshot. / [RU] WriteToSnapshot: пишет физику/привязку/активное состояние луча в сетевой снимок.
	virtual void		WriteToSnapshot( idBitMsgDelta &msg ) const;
	// [EN] ReadFromSnapshot: reads beam network state (physics/bind) on clients. / [RU] ReadFromSnapshot: читает сетевое состояние луча (физика/привязка) на клиентах.
	virtual void		ReadFromSnapshot( const idBitMsgDelta &msg );

private:
	// [EN] Event_MatchTarget: finds first idBeam in targets, sets this beam's target and registers itself as target's master, shows if not start_off. / [RU] Event_MatchTarget: находит первый idBeam в targets, назначает его целью и себя его мастером, показывает если не start_off.
	void				Event_MatchTarget( void );
	// [EN] Event_Activate: EV_Activate handler toggling beam visibility (Show/Hide). / [RU] Event_Activate: обработчик EV_Activate, переключающий видимость луча (Show/Hide).
	void				Event_Activate( idEntity *activator );

	// [EN] target: safe pointer to the idBeam at which the beam ends. / [RU] target: безопасный указатель на idBeam, в котором заканчивается луч.
	idEntityPtr<idBeam>	target;
	// [EN] master: safe pointer to the master idBeam that renders this beam (slave sets master to itself in MatchTarget). / [RU] master: безопасный указатель на мастер-луч idBeam, отрисовывающий этот луч.
	idEntityPtr<idBeam>	master;
};


/*
====================
[EN] idLiquid: liquid surface entity intended to use an idRenderModelLiquid
     and trigger touches. NOTE: in this source tree the implementation in
     Misc.cpp is stubbed out (commented out model reset/contents and touch
     intersection with a "FIXME: for QuakeCon" note); fields remain for
     save/restore compatibility.
[RU] idLiquid: сущность поверхности жидкости, задуманная с
     idRenderModelLiquid и триггером касаний. ВНИМАНИЕ: в этом дереве
     реализация в Misc.cpp заглушена (закомментированы сброс модели/contents и
     пересечение касания с пометкой "FIXME: for QuakeCon"); поля остались для
     совместимости сохранений.
====================
*/
/*
===============================================================================

  idLiquid

===============================================================================
*/

// [EN] Forward declaration of idRenderModelLiquid procedural liquid surface model (not instantiated by stubbed idLiquid::Spawn in this tree). / [RU] Предварительное объявление процедурной модели жидкости idRenderModelLiquid (не создаётся заглушенным Spawn в этом дереве).
class idRenderModelLiquid;

// [EN] idLiquid: liquid surface entity class (stubbed implementation in this tree). / [RU] idLiquid: класс сущности поверхности жидкости (заглушенная реализация в этом дереве).
class idLiquid : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idLiquid): registers type/events. / [RU] CLASS_PROTOTYPE(idLiquid): регистрирует тип/события.
	CLASS_PROTOTYPE( idLiquid );

	// [EN] Spawn: stubbed in Misc.cpp (commented code would validate/reset liquid model and set CONTENTS_TRIGGER). / [RU] Spawn: заглушен в Misc.cpp (закомментированный код проверял/сбрасывал модель жидкости и ставил CONTENTS_TRIGGER).
	void				Spawn( void );

	// [EN] Save: writes model pointer/state to savegame (stub path). / [RU] Save: записывает указатель/состояние модели в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads model pointer/state from savegame. / [RU] Restore: читает указатель/состояние модели из сохранения.
	void				Restore( idRestoreGame *savefile );

private:
	// [EN] Event_Touch: physical touch handler intended to intersect other physics bounds with the liquid model (commented out in this tree with FIXME QuakeCon note). / [RU] Event_Touch: обработчик касания, задуманный для пересечения габаритов физики с моделью жидкости (закомментирован в этом дереве с FIXME QuakeCon).
	void				Event_Touch( idEntity *other, trace_t *trace );


	// [EN] model: pointer to the idRenderModelLiquid surface model (unused by stubbed Spawn). / [RU] model: указатель на модель поверхности idRenderModelLiquid (не используется заглушенным Spawn).
	idRenderModelLiquid *model;
};


/*
====================
[EN] idShaking: entity whose model shakes/tilts continuously around its origin
     via idPhysics_Parametric angular extrapolation (sinusoidal shake angles
     and period from spawnArgs). start_off disables at spawn; Activate toggles
     shaking on/off; saves/restores parametric physics object and active flag.
     Used for vibrating machinery/fixtures/ambient horror effects.
[RU] idShaking: сущность, модель которой постоянно трясётся/наклоняется вокруг
     origin через угловую экстраполяцию idPhysics_Parametric (синусоидальные
     shake-углы и период из spawnArgs). start_off отключает при спавне;
     Activate переключает тряску; сохраняет/восстанавливает параметрическую
     физику и флаг active. Для вибрирующей техники/предметов/хоррор-эффектов.
====================
*/
/*
===============================================================================

  idShaking

===============================================================================
*/

// [EN] idShaking: parametric shaking entity class. / [RU] idShaking: класс параметрически трясущейся сущности.
class idShaking : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idShaking): registers type/events. / [RU] CLASS_PROTOTYPE(idShaking): регистрирует тип/события.
	CLASS_PROTOTYPE( idShaking );

							// [EN] Constructor: active = false. / [RU] Конструктор: active = false.
							idShaking();

	// [EN] Spawn: sets up idPhysics_Parametric with entity clip model/origin/axis and MASK_SOLID, assigns physics; starts shaking unless start_off. / [RU] Spawn: настраивает idPhysics_Parametric с клип-моделью/origin/axis и MASK_SOLID, назначает физику; запускает тряску если не start_off.
	void					Spawn( void );

	// [EN] Save: writes active flag and parametric physics object to savegame. / [RU] Save: записывает флаг active и параметрическую физику в сохранение.
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads active flag/physicsObj and restores entity physics pointer to &physicsObj. / [RU] Restore: читает active/physicsObj и возвращает физику сущности на &physicsObj.
	void					Restore( idRestoreGame *savefile );

private:
	// [EN] physicsObj: idPhysics_Parametric object providing sinusoidal angular extrapolation for shaking. / [RU] physicsObj: объект idPhysics_Parametric с синусоидальной угловой экстраполяцией для тряски.
	idPhysics_Parametric	physicsObj;
	// [EN] active: true while shaking extrapolation is running. / [RU] active: true пока работает экстраполяция тряски.
	bool					active;

	// [EN] BeginShaking: starts random-phase decelerating sine angular extrapolation with shake/period spawnArgs and sets active=true. / [RU] BeginShaking: запускает синусоидальную угловую экстраполяцию со случайной фазой по shake/period и ставит active=true.
	void					BeginShaking( void );
	// [EN] Event_Activate: EV_Activate handler toggling shaking: begins if not active, else stops extrapolation/reset active=false. / [RU] Event_Activate: обработчик EV_Activate, переключающий тряску: запускает, если не активна, иначе сбрасывает экстраполяцию/active=false.
	void					Event_Activate( idEntity *activator );
};


/*
====================
[EN] idEarthQuake: script-map derived earthquake entity-trigger. Spawn reads
     wait/random/triggered/playerOriented/shakeTime; if not triggered schedules
     self EV_Activate after wait. Event_Activate (rate-limited by
     nextTriggerTime) toggles random mode (disabled alternately for untriggered
     quakes), activates targets, plays snd_quake (player-oriented or positional),
     sets shake window and schedules next event; Think during shakeTime applies
     RadiusPush proportional to current sound shake amplitude at the player's
     view, then deactivates/removes when finished.
[RU] idEarthQuake: сущность-генератор землетрясения из скриптов/карты.
     Spawn читает wait/random/triggered/playerOriented/shakeTime; если не
     triggered, планирует собственный EV_Activate через wait. Event_Activate
     (с ограничением nextTriggerTime) переключает случайный режим (для
     нетриггерных землетрясений — вкл/выкл), активирует targets, играет
     snd_quake (ориентированно на игрока или позиционно), задаёт окно тряски и
     планирует следующее событие; Think во время shakeTime применяет RadiusPush
     пропорционально текущей амплитуде звука у вида игрока, затем выключается/
     удаляется.
====================
*/
/*
===============================================================================

  idEarthQuake

===============================================================================
*/

// [EN] idEarthQuake: earthquake shake/push entity class. / [RU] idEarthQuake: класс сущности землетрясения (тряска/толчок).
class idEarthQuake : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idEarthQuake): registers type/events. / [RU] CLASS_PROTOTYPE(idEarthQuake): регистрирует тип/события.
	CLASS_PROTOTYPE( idEarthQuake );

						// [EN] Constructor: zeroes wait/random/timers/flags/shakeTime. / [RU] Конструктор: обнуляет wait/random/таймеры/флаги/shakeTime.
						idEarthQuake();

	// [EN] Spawn: reads wait/random/triggered/playerOriented/shakeTime, schedules self-activation if not triggered, starts inactive. / [RU] Spawn: читает wait/random/triggered/playerOriented/shakeTime, планирует самозапуск если не triggered, стартует неактивной.
	void				Spawn( void );

	// [EN] Save: writes nextTriggerTime/shakeStopTime/wait/random/triggered/playerOriented/disabled/shakeTime to savegame. / [RU] Save: записывает nextTriggerTime/shakeStopTime/wait/random/triggered/playerOriented/disabled/shakeTime в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads earthquake timing/state fields from savegame. / [RU] Restore: читает поля таймингов/состояния землетрясения из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] Think: while shaking window active, computes shakeVolume from sound world at player view and calls RadiusPush around origin; deactivates/removes when window ends. / [RU] Think: пока идёт окно тряски, вычисляет shakeVolume звукового мира у вида игрока и вызывает RadiusPush вокруг origin; выключается/удаляется по окончании.
	virtual void		Think( void );

private:
	// [EN] nextTriggerTime: earliest gameLocal.time (ms) for the next earthquake activation. / [RU] nextTriggerTime: раннее gameLocal.time (мс) следующей активации землетрясения.
	int					nextTriggerTime;
	// [EN] shakeStopTime: gameLocal.time (ms) when the current shaking/push window ends. / [RU] shakeStopTime: gameLocal.time (мс) конца текущего окна тряски/толчка.
	int					shakeStopTime;
	// [EN] wait: base delay in seconds between quake activations (spawn arg wait). / [RU] wait: базовая задержка в секундах между активациями (spawn-аргумент wait).
	float				wait;
	// [EN] random: extra random seconds added to wait (spawn arg random). / [RU] random: дополнительная случайная добавка секунд к wait (spawn-аргумент random).
	float				random;
	// [EN] triggered: true = only externally triggered (no automatic periodic re-arm); false = auto/random self-triggered. / [RU] triggered: true = только внешний запуск (без авто-повтора); false = автоматический/случайный самозапуск.
	bool				triggered;
	// [EN] playerOriented: if true snd_quake plays globally oriented to the player; else positional at entity origin. / [RU] playerOriented: если true snd_quake играет глобально у игрока; иначе позиционно в origin сущности.
	bool				playerOriented;
	// [EN] disabled: toggled state for untriggered quakes (stops periodic activation when true). / [RU] disabled: состояние переключения для нетриггерных землетрясений (останавливает периодический запуск при true).
	bool				disabled;
	// [EN] shakeTime: duration in seconds of the active push/shake window after activation. / [RU] shakeTime: длительность в секундах окна активного толчка/тряски после активации.
	float				shakeTime;

	// [EN] Event_Activate: EV_Activate handler: rate-limits, handles toggle/disabled for untriggered mode, activates targets, plays snd_quake, arms shake/next trigger timers. / [RU] Event_Activate: обработчик EV_Activate: ограничивает частоту, обрабатывает переключение/disabled для нетриггерного режима, активирует targets, играет snd_quake, запускает таймеры тряски/следующего запуска.
	void				Event_Activate( idEntity *activator );
};


/*
====================
[EN] idFuncPortal: entity controlling a render-world portal (areaportal) at
     its bounds: Spawn finds portal via gameRenderWorld->FindPortal(expanded
     bounds), sets initial blocking state from start_on (PS_BLOCK_ALL /
     PS_BLOCK_NONE); Event_Activate toggles state and updates portal; Save/
     Restore persist portal handle and state and reapply it. Used toggling
     visibility through windows/doors/blocked corridors.
[RU] idFuncPortal: сущность, управляющая порталом рендера (areaportal) в своих
     границах: Spawn находит портал через gameRenderWorld->FindPortal
     (расширенные bounds), ставит начальное состояние блокировки из start_on
     (PS_BLOCK_ALL / PS_BLOCK_NONE); Event_Activate переключает состояние и
     обновляет портал; Save/Restore сохраняют хэндл/состояние и применяют
     обратно. Используется для переключения видимости через окна/двери/
     перекрытые коридоры.
====================
*/
/*
===============================================================================

  idFuncPortal

===============================================================================
*/

// [EN] idFuncPortal: togglable render portal entity class. / [RU] idFuncPortal: класс сущности переключаемого портала рендера.
class idFuncPortal : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idFuncPortal): registers type/events. / [RU] CLASS_PROTOTYPE(idFuncPortal): регистрирует тип/события.
	CLASS_PROTOTYPE( idFuncPortal );

						// [EN] Constructor: portal=0, state=false. / [RU] Конструктор: portal=0, state=false.
						idFuncPortal();

	// [EN] Spawn: finds portal at expanded entity bounds; if found sets state=start_on and applies PS_BLOCK_ALL/PS_BLOCK_NONE via gameLocal.SetPortalState. / [RU] Spawn: находит портал у расширенных bounds; при наличии ставит state=start_on и применяет PS_BLOCK_ALL/PS_BLOCK_NONE через gameLocal.SetPortalState.
	void				Spawn( void );

	// [EN] Save: writes portal handle and state to savegame. / [RU] Save: записывает хэндл портала и state в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads portal/state and re-applies portal blocking state. / [RU] Restore: читает portal/state и заново применяет состояние блокировки портала.
	void				Restore( idRestoreGame *savefile );

private:
	// [EN] portal: render world portal handle (qhandle_t) found at Spawn. / [RU] portal: хэндл портала render world (qhandle_t), найденный в Spawn.
	qhandle_t			portal;
	// [EN] state: current blocking state (true = PS_BLOCK_ALL/blocked, false = PS_BLOCK_NONE/open). / [RU] state: текущее состояние блокировки (true = PS_BLOCK_ALL/закрыт, false = PS_BLOCK_NONE/открыт).
	bool				state;

	// [EN] Event_Activate: EV_Activate handler toggling state and updating portal blocking via gameLocal.SetPortalState. / [RU] Event_Activate: обработчик EV_Activate, переключающий state и обновляющий блокировку портала через gameLocal.SetPortalState.
	void				Event_Activate( idEntity *activator );
};

/*
====================
[EN] idFuncAASPortal: entity controlling an AAS cluster portal in its bounds:
     Spawn reads start_on and calls gameLocal.SetAASAreaState(absBounds,
     AREACONTENTS_CLUSTERPORTAL, state); Event_Activate toggles state and
     updates AAS cluster portal state. Blocks/unblocks AI navigation through
     a door/area (monsters cannot path across when closed).
[RU] idFuncAASPortal: сущность, управляющая AAS-порталом кластера в своих
     границах: Spawn читает start_on и вызывает gameLocal.SetAASAreaState(
     absBounds, AREACONTENTS_CLUSTERPORTAL, state); Event_Activate переключает
     state и обновляет состояние портала кластера AAS. Блокирует/открывает
     навигацию ИИ через дверь/область (монстры не прокладывают путь при
     закрытом портале).
====================
*/
/*
===============================================================================

  idFuncAASPortal

===============================================================================
*/

// [EN] idFuncAASPortal: AAS cluster portal toggling entity class. / [RU] idFuncAASPortal: класс сущности переключения AAS-портала кластера.
class idFuncAASPortal : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idFuncAASPortal): registers type/events. / [RU] CLASS_PROTOTYPE(idFuncAASPortal): регистрирует тип/события.
	CLASS_PROTOTYPE( idFuncAASPortal );

						// [EN] Constructor: state=false. / [RU] Конструктор: state=false.
						idFuncAASPortal();

	// [EN] Spawn: reads start_on into state and sets AREACONTENTS_CLUSTERPORTAL state for areas in entity bounds. / [RU] Spawn: читает start_on в state и задаёт состояние AREACONTENTS_CLUSTERPORTAL для областей в bounds сущности.
	void				Spawn( void );

	// [EN] Save: writes state bool to savegame. / [RU] Save: записывает bool state в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads state and re-applies AREACONTENTS_CLUSTERPORTAL to AAS areas. / [RU] Restore: читает state и заново применяет AREACONTENTS_CLUSTERPORTAL к областям AAS.
	void				Restore( idRestoreGame *savefile );

private:
	// [EN] state: current AAS portal open/closed boolean. / [RU] state: текущее состояние открытости AAS-портала.
	bool				state;

	// [EN] Event_Activate: EV_Activate handler toggling state and updating AAS cluster portal area state. / [RU] Event_Activate: обработчик EV_Activate, переключающий state и состояние AAS-портала кластера.
	void				Event_Activate( idEntity *activator );
};

/*
====================
[EN] idFuncAASObstacle: entity marking an AAS obstacle in its bounds (e.g.
     closed door/blocked path for AI): Spawn reads start_on and calls
     gameLocal.SetAASAreaState(absBounds, AREACONTENTS_OBSTACLE, state);
     Event_Activate toggles state and updates AAS area obstacle flags.
[RU] idFuncAASObstacle: сущность, отмечающая AAS-препятствие в своих границах
     (например закрытая дверь/перекрытый путь для ИИ): Spawn читает start_on
     и вызывает gameLocal.SetAASAreaState(absBounds, AREACONTENTS_OBSTACLE,
     state); Event_Activate переключает state и флаги препятствия областей AAS.
====================
*/
/*
===============================================================================

  idFuncAASObstacle

===============================================================================
*/

// [EN] idFuncAASObstacle: AAS area obstacle toggling entity class. / [RU] idFuncAASObstacle: класс сущности переключения AAS-препятствия области.
class idFuncAASObstacle : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idFuncAASObstacle): registers type/events. / [RU] CLASS_PROTOTYPE(idFuncAASObstacle): регистрирует тип/события.
	CLASS_PROTOTYPE( idFuncAASObstacle );

						// [EN] Constructor: state=false. / [RU] Конструктор: state=false.
						idFuncAASObstacle();

	// [EN] Spawn: reads start_on into state and sets AREACONTENTS_OBSTACLE on AAS areas in bounds. / [RU] Spawn: читает start_on в state и ставит AREACONTENTS_OBSTACLE на области AAS в bounds.
	void				Spawn( void );

	// [EN] Save: writes state bool to savegame. / [RU] Save: записывает bool state в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads state and re-applies AREACONTENTS_OBSTACLE to AAS areas. / [RU] Restore: читает state и заново применяет AREACONTENTS_OBSTACLE к областям AAS.
	void				Restore( idRestoreGame *savefile );

private:
	// [EN] state: current AAS obstacle active/inactive boolean. / [RU] state: текущее состояние активности AAS-препятствия.
	bool				state;

	// [EN] Event_Activate: EV_Activate handler toggling state and updating AREACONTENTS_OBSTACLE for AAS areas in bounds. / [RU] Event_Activate: обработчик EV_Activate, переключающий state и AREACONTENTS_OBSTACLE для областей AAS в bounds.
	void				Event_Activate( idEntity *activator );
};


/*
====================
[EN] idFuncRadioChatter: radio transmission trigger: Event_Activate shows the
     HUD radio overlay ("radioChatterUp"), plays snd_radiochatter on
     SND_CHANNEL_RADIO (global, uses sound length +150ms for time), schedules
     Event_ResetRadioHud after time; reset hides HUD radio overlay
     ("radioChatterDown") and activates targets. Used for scripted radio
     dialogues/announcements.
[RU] idFuncRadioChatter: триггер радиопередачи: Event_Activate показывает
     оверлей радио в HUD ("radioChatterUp"), проигрывает snd_radiochatter на
     SND_CHANNEL_RADIO (глобально, время = длина звука +150мс), планирует
     Event_ResetRadioHud через time; сброс скрывает оверлей
     ("radioChatterDown") и активирует targets. Для сценарных радиодиалогов/
     объявлений.
====================
*/
/*
===============================================================================

idFuncRadioChatter

===============================================================================
*/

// [EN] idFuncRadioChatter: radio chatter HUD/sound trigger entity class. / [RU] idFuncRadioChatter: класс сущности-триггера радиоболтовни (HUD/звук).
class idFuncRadioChatter : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idFuncRadioChatter): registers type/events. / [RU] CLASS_PROTOTYPE(idFuncRadioChatter): регистрирует тип/события.
	CLASS_PROTOTYPE( idFuncRadioChatter );

						// [EN] Constructor: time = 0. / [RU] Конструктор: time = 0.
						idFuncRadioChatter();

	// [EN] Spawn: reads time (default 5.0s) fallback radio overlay duration from spawnArgs "time". / [RU] Spawn: читает time (по умолчанию 5.0с) — резервную длительность оверлея радио из spawnArgs "time".
	void				Spawn( void );

	// [EN] Save: writes time float to savegame. / [RU] Save: записывает float time в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads time float from savegame. / [RU] Restore: читает float time из сохранения.
	void				Restore( idRestoreGame *savefile );

private:
	// [EN] time: duration in seconds before radio HUD is reset (from sound length+0.15s or spawnArg "time"). / [RU] time: длительность в секундах до сброса радиов HUD (из длины звука+0.15с или spawnArg "time").
	float				time;
	// [EN] Event_Activate: EV_Activate handler: shows radioChatterUp on HUD, plays snd_radiochatter globally with length-based time, schedules Event_ResetRadioHud. / [RU] Event_Activate: обработчик EV_Activate: показывает radioChatterUp в HUD, играет snd_radiochatter глобально с временем по длине звука, планирует Event_ResetRadioHud.
	void				Event_Activate( idEntity *activator );
	// [EN] Event_ResetRadioHud: hides radio HUD overlay (radioChatterDown) on player and activates targets when transmission ends. / [RU] Event_ResetRadioHud: скрывает оверлей радио (radioChatterDown) у игрока и активирует targets по окончании передачи.
	void				Event_ResetRadioHud( idEntity *activator );
};


/*
====================
[EN] idPhantomObjects: scripted poltergeist entity that throws and shakes target
     objects around a target actor (player/activator). Spawn reads throw_time
     (minus shake_time), speed, shake_time, min_wait/max_wait, shake_ang and
     hides itself with contents 0; Event_Activate (toggle) resolves non-null
     targets, sets target actor, computes staggered throw times within
     throw_time, fills lastTargetPos with target eye position and activates
     TH_THINK; Think traces target visibility, shudders objects with random
     angular velocity during shake_time, then predicts ballistic velocity via
     idAI::PredictTrajectory toward the target's last visible eye position and
     re-throws after min/max wait; Event_Throw/Event_ShakeObject helpers; Save/
     Restore persist all state/timers/positions.
[RU] idPhantomObjects: сценарная сущность-полтергейст, бросающая и трясущая
     целевые объекты вокруг актёра-цели (игрока/активатора). Spawn читает
     throw_time (минус shake_time), speed, shake_time, min_wait/max_wait,
     shake_ang и скрывает себя с contents 0; Event_Activate (переключатель)
     отбрасывает null-цели, задаёт актёра-цель, вычисляет распределённые
     времена бросков в пределах throw_time, заполняет lastTargetPos позицией
     глаз цели и включает TH_THINK; Think проверяет видимость цели, трясёт
     объекты случайной угловой скоростью в течение shake_time, затем
     предсказывает баллистическую скорость через idAI::PredictTrajectory к
     последней видимой позиции глаз цели и повторяет бросок через min/max
     задержку; помощники Event_Throw/Event_ShakeObject; Save/Restore хранят
     всё состояние/таймеры/позиции.
====================
*/
/*
===============================================================================

  idPhantomObjects

===============================================================================
*/

// [EN] idPhantomObjects: poltergeist object-throwing/shaking entity class. / [RU] idPhantomObjects: класс сущности-полтергейста (бросание/тряска объектов).
class idPhantomObjects : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idPhantomObjects): registers type/events. / [RU] CLASS_PROTOTYPE(idPhantomObjects): регистрирует тип/события.
	CLASS_PROTOTYPE( idPhantomObjects );

						// [EN] Constructor: clears target/timers/shake/speed/wait fields and neverDormant=false. / [RU] Конструктор: обнуляет target/таймеры/shake/speed/wait и neverDormant=false.
						idPhantomObjects();

	// [EN] Spawn: reads time (throw_time -= shake_time, clamp >=0), speed, shake_time, min_wait/max_wait, shake_ang; hides entity and sets contents 0. / [RU] Spawn: читает time (throw_time -= shake_time, >=0), speed, shake_time, min_wait/max_wait, shake_ang; скрывает сущность и ставит contents 0.
	void				Spawn( void );

	// [EN] Save: writes timers, shake parameters, target, targetTime list and lastTargetPos list to savegame. / [RU] Save: записывает таймеры, параметры тряски, target, список targetTime и lastTargetPos в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads phantom state/timers/target/positions from savegame. / [RU] Restore: читает состояние/таймеры/target/позиции полтергейста из сохранения.
	void				Restore( idRestoreGame *savefile );

	// [EN] Think: while TH_THINK, checks target/end_time/cinematic; updates lastTargetPos when target eye is visible; alternates shaking objects (random angular velocity) and throwing them via PredictTrajectory/SetLinearVelocity (enabling damage on moveables); reschedules next throw; deactivates when no active objects. / [RU] Think: при TH_THINK проверяет цель/end_time/катсцену; обновляет lastTargetPos при видимости глаз цели; чередует тряску объектов (случайная угловая скорость) и бросок через PredictTrajectory/SetLinearVelocity (включая урон для moveable); планирует следующий бросок; выключается, когда активных объектов нет.
	virtual void		Think( void );

private:
	// [EN] Event_Activate: EV_Activate handler toggling phantom session: stops if active; else gathers targets, picks target actor/player, computes staggered throw times and activates TH_THINK. / [RU] Event_Activate: обработчик EV_Activate, переключающий сессию полтергейста: останавливает если активна; иначе собирает targets, выбирает актёра/игрока-цель, вычисляет времена бросков и включает TH_THINK.
	void				Event_Activate( idEntity *activator );
	// [EN] Event_Throw: script/event helper that throws a target object toward the current target (ballistic velocity). / [RU] Event_Throw: скриптовый помощник, бросающий целевой объект в текущую цель (баллистическая скорость).
	void				Event_Throw( void );
	// [EN] Event_ShakeObject: script/event helper that makes object shake starting at starttime (random angular velocity based on shake_ang/shake_time). / [RU] Event_ShakeObject: помощник, заставляющий объект трястись с starttime (случайная угловая скорость по shake_ang/shake_time).
	void				Event_ShakeObject( idEntity *object, int starttime );

	// [EN] end_time: gameLocal.time (ms) when the phantom session ends (0 = unlimited). / [RU] end_time: gameLocal.time (мс) окончания сессии полтергейста (0 = без ограничения).
	int					end_time;
	// [EN] throw_time: total time in seconds for launching all target objects (time - shake_time). / [RU] throw_time: общее время в секундах для запуска всех целевых объектов (time - shake_time).
	float				throw_time;
	// [EN] shake_time: duration in seconds objects shudder before being thrown. / [RU] shake_time: длительность в секундах тряски объектов перед броском.
	float				shake_time;
	// [EN] shake_ang: maximum random angular velocity components for shaking objects (spawnArg shake_ang). / [RU] shake_ang: максимальные компоненты случайной угловой скорости тряски (spawnArg shake_ang).
	idVec3				shake_ang;
	// [EN] speed: launch speed of thrown objects (spawnArg speed). / [RU] speed: скорость запуска брошенных объектов (spawnArg speed).
	float				speed;
	// [EN] min_wait: minimum gameLocal.time delay (ms) before a thrown object is thrown again. / [RU] min_wait: минимальная задержка gameLocal.time (мс) до повторного броска объекта.
	int					min_wait;
	// [EN] max_wait: maximum delay (ms) before re-throwing an object. / [RU] max_wait: максимальная задержка (мс) до повторного броска объекта.
	int					max_wait;
	// [EN] target: safe pointer to the idActor (player/activator) at whose eyes objects are thrown. / [RU] target: безопасный указатель на idActor (игрока/активатора), в глаза которого бросают объекты.
	idEntityPtr<idActor>target;
	// [EN] targetTime: per-target scheduled throw/shake timestamps (gameLocal.time ms). / [RU] targetTime: запланированные временные метки броска/тряски для каждого объекта (gameLocal.time мс).
	idList<int>			targetTime;
	// [EN] lastTargetPos: last visible eye position of the target for each object (0..targets.Num()-1). / [RU] lastTargetPos: последняя видимая позиция глаз цели для каждого объекта (0..targets.Num()-1).
	idList<idVec3>		lastTargetPos;
};

// [EN] End of Misc.h include guard (closes __GAME_MISC_H__). / [RU] Конец защиты включения Misc.h (закрывает __GAME_MISC_H__).
#endif /* !__GAME_MISC_H__ */
