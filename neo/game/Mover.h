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

// [EN] Include guard macro __GAME_MOVER_H__: prevents this header from being included more than once in one translation unit.
// [RU] Include guard macro __GAME_MOVER_H__: макрос защиты от повторного включения заголовка в одной единице трансляции.
#ifndef __GAME_MOVER_H__
#define __GAME_MOVER_H__

// [EN] EV_TeamBlocked: event definition (Mover.cpp) posted to a mover when one of its parts is blocked; arguments are the blocked and the blocking entity (used by doors/plats/elevators to reverse).
// [RU] EV_TeamBlocked: определение события (Mover.cpp), отправляемого муверу при блокировке одной из его частей; аргументы — заблокированная и блокирующая сущности (двери/платформы/лифты используют для реверса).
extern const idEventDef EV_TeamBlocked;
// [EN] EV_PartBlocked: event definition (Mover.cpp) sent when a mover part pushes into a blocking entity; carries the blocking entity (and lets the mover deal crush damage).
// [RU] EV_PartBlocked: определение события (Mover.cpp), приходящего при давлении части мувера на блокирующую сущность; несёт блокирующую сущность (позволяет нанести crush-урон).
extern const idEventDef EV_PartBlocked;
// [EN] EV_ReachedPos: event definition (Mover.cpp) fired by idMover/BeginMove when the translation profile reaches its end (stops waiting script threads / moves to finished stage).
// [RU] EV_ReachedPos: определение события (Mover.cpp), вызываемого idMover/BeginMove по завершении профиля перемещения (будит ожидающие потоки скрипта / переводит в завершённую стадию).
extern const idEventDef EV_ReachedPos;
// [EN] EV_ReachedAng: event definition (Mover.cpp) fired by BeginRotation when the angular profile reaches its end.
// [RU] EV_ReachedAng: определение события (Mover.cpp), вызываемого BeginRotation по завершении углового профиля.
extern const idEventDef EV_ReachedAng;

/*
===============================================================================
[EN] File overview (Mover.h): moving map entities built on idPhysics_Parametric
	 (direct kinematic extrapolation instead of rigid-body forces).
	 - idMover: general mover with acceleration/linear/deceleration stages,
	   optional rotation, sinusoidal bob/sway, spline following, GUI target
	   state updates and area-portal open/close. Script-driven via events.
	 - idSplinePath: marker entity whose spline curve can be followed by a
	   mover.
	 - idElevator: idMover that travels between floors, coordinating an inner
	   door and one door per floor (floorPos_N/floorDoor_N spawnargs).
	 - idMover_Binary: two-position mover base (pos1 = rest, pos2 = activated)
	   with teams/activate chains, wait/return logic, buddies, triggers.
	 - idDoor: binary mover door (touch/shoot/activate, locking, syncLock,
	   crushes, companion doors, spectator teleport, AAS area state).
	 - idPlat: binary mover lift/platform with its own thin top trigger.
	 - idMover_Periodic and idRotater/idBobber/idPendulum/idRiser: endlessly
	   repeating or sinusoidal movers (rotating fans, bobbing/pendulum items,
	   rising risers).
	 Terms: mover = entity whose physics pose is extrapolated kinematically;
	 spawnargs = per-entity key/value dictionary from the map/entityDef;
	 area portal = visibility portal between map areas (gameRenderWorld);
	 AAS = Area Awareness System navigation data (doors mark obstacles/portals);
	 GUI target = entity whose idUserInterface state strings are updated with
	 "movestate"/"floor"; buddy = entity whose SHADERPARM_MODE is toggled;
	 snapshot = compressed network state replicated from server to clients.

[RU] Обзор файла (Mover.h): движущиеся сущности карты на idPhysics_Parametric
	 (прямая кинематическая экстраполяция вместо сил твёрдого тела).
	 - idMover: общий мувер со стадиями разгона/линейного хода/торможения,
	   опциональным вращением, синусоидальным покачиванием, движением по
	   сплайну, обновлением GUI-целей и открытием/закрытием area-portal.
	   Управляется скриптами через события.
	 - idSplinePath: сущность-маркер, чей сплайн может использовать мувер.
	 - idElevator: idMover, ездящий между этажами и согласующий внутреннюю
	   дверь и по двери на этаж (spawnargs floorPos_N/floorDoor_N).
	 - idMover_Binary: базовый двухпозиционный мувер (pos1 — покой, pos2 —
	   активировано) с командами/цепочками активации, ожиданием/возвратом,
	   buddy-сущностями и триггерами.
	 - idDoor: дверь на binary mover (касание/выстрел/активация, замки,
	   syncLock, расплющивание, парные двери, телепорт наблюдателя, AAS).
	 - idPlat: платформа/лифт на binary mover с собственным тонким триггером.
	 - idMover_Periodic и idRotater/idBobber/idPendulum/idRiser: бесконечно
	   повторяющиеся/синусоидальные муверы (вентиляторы, качающиеся предметы,
	   поднимающиеся стойки).
	 Термины: мувер — сущность с кинематически экстраполируемой физикой;
	 spawnargs — словарь ключ/значение сущности из карты/entityDef; area portal
	 — портал видимости между зонами карты (gameRenderWorld); AAS — навигационные
	 данные Area Awareness System (двери помечают препятствия/порталы); GUI-цель
	 — сущность, чьи строки состояния idUserInterface обновляются "movestate"/
	 "floor"; buddy — сущность, у которой переключается SHADERPARM_MODE;
	 снапшот — сжатое сетевое состояние, реплицируемое с сервера клиентам.
===============================================================================
*/
/*
===============================================================================

  General movers.

===============================================================================
*/

/*
===============================================================================
[EN] idMover: general moving entity on idPhysics_Parametric. Translates along a trapezoidal profile (accel/linear/decel) to a destination, can also rotate, follow a spline path, bob/sway, update GUI targets, carry damage and open/close an area portal. All motion is driven from script events; BeginMove/BeginRotation set the kinematic extrapolation and EV_UpdateMove/EV_UpdateRotation/DoneMoving finalize it.
[RU] idMover: общая движущаяся сущность на idPhysics_Parametric. Перемещается по трапецеидальному профилю (разгон/линейно/торможение) к цели, умеет вращаться, идти по сплайну, покачиваться, обновлять GUI-цели, наносить урон и открывать/закрывать area-portal. Всё движение запускается событиями скриптов; BeginMove/BeginRotation задают кинематическую экстраполяцию, а EV_UpdateMove/EV_UpdateRotation/DoneMoving её завершают.
===============================================================================
*/
class idMover : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idMover in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idMover в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idMover );

	/*
	====================
	[EN] idMover: constructor; base idEntity initialisation (move fields are set in Spawn()).
	[RU] idMover: конструктор; базовая инициализация idEntity (поля движения задаются в Spawn()).
	====================
	*/
							idMover( void );

	/*
	====================
	[EN] Spawn: reads accel_time/decel_time/move_time (seconds converted to ms), move_speed, damage and health; sets dest_position/dest_angles from current pose; creates idPhysics_Parametric with copied clip model, clip mask MASK_SOLID, optional non-solid/nopush, NONE extrapolations; finds areaPortal on the entity bounds and resolves guiTarget* entities.
	[RU] Spawn: читает accel_time/decel_time/move_time (секунды в мс), move_speed, damage и health; задаёт dest_position/dest_angles по текущей позе; создаёт idPhysics_Parametric с копией клип-модели, маской MASK_SOLID, опциями nonsolid/nopush и NONE-экстраполяцией; ищет areaPortal по границам и находит guiTarget*-сущности.
	====================
	*/
	void					Spawn( void );

	/*
	====================
	[EN] Save: writes physicsObj, current move/rotation profiles, destination/delta poses, timings, thread ids, flags, lastCommand, damage, area portal state, guiTargets and spline follow state.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает physicsObj, текущие профили движения/вращения, целевые/дельтовые позы, тайминги, id потоков, флаги, lastCommand, damage, состояние area portal, guiTargets и состояние движения по сплайну.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads everything written by Save(); restores physicsObj, area portal state and, when a spline was active, posts EV_PostRestore to rebuild the spline after all entities exist.
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает всё, что записано в Save(); восстанавливает physicsObj, состояние area portal и при активном сплайне ставит EV_PostRestore, чтобы пересобрать сплайн после появления всех сущностей.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Killed: disables further damage (fl.takedamage = false) and activates its own targets (ActivateTargets(this)); the damage parameters are ignored in stock code.
	     @param inflictor [EN] entity that inflicted the lethal damage (unused) [RU] сущность, нанёсшая смертельный урон (не используется).
	     @param attacker [EN] entity credited as attacker (unused) [RU] сущность, засчитанная атакующим (не используется).
	     @param damage [EN] damage amount (unused) [RU] величина урона (не используется).
	     @param dir [EN] direction of the hit (unused) [RU] направление удара (не используется).
	     @param location [EN] hit location/joint (unused) [RU] место попадания/сустав (не используется).
	[RU] Killed: запрещает дальнейший урон (fl.takedamage = false) и активирует собственные цели (ActivateTargets(this)); параметры урона в стоковом коде не используются.
	====================
	*/
	virtual void			Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );

	/*
	====================
	[EN] WriteToSnapshot: writes physicsObj snapshot, move.stage and rot.stage (3 bits each), bind state and GUI targets into the network snapshot delta.
	     @param msg [EN] snapshot message being written [RU] сообщение снапшота для записи.
	[RU] WriteToSnapshot: пишет в дельту сетевого снапшота снапшот physicsObj, move.stage и rot.stage (по 3 бита), привязку и GUI-цели.
	====================
	*/
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads the snapshot fields written above; if anything changed and a stage changed, updates loop/move sounds accordingly and calls UpdateVisuals().
	     @param msg [EN] snapshot message being read [RU] сообщение снапшота для чтения.
	[RU] ReadFromSnapshot: читает поля снапшота, записанные выше; при изменении данных и смене стадии обновляет звуки движения/вращения и вызывает UpdateVisuals().
	====================
	*/
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );

	/*
	====================
	[EN] Hide: calls idEntity::Hide() and clears physicsObj contents to 0 so the mover no longer collides.
	[RU] Hide: вызывает idEntity::Hide() и очищает содержимое physicsObj в 0, чтобы мувер больше не сталкивался.
	====================
	*/
	virtual void			Hide( void );
	/*
	====================
	[EN] Show: calls idEntity::Show(), restores CONTENTS_SOLID if spawnarg "solid" (default true) and reattaches physicsObj via SetPhysics().
	[RU] Show: вызывает idEntity::Show(), возвращает CONTENTS_SOLID при spawnarg "solid" (по умолчанию true) и заново подключает physicsObj через SetPhysics().
	====================
	*/
	virtual void			Show( void );

	/*
	====================
	[EN] SetPortalState: asserts an areaPortal exists and sets its render-world portal state to PS_BLOCK_NONE (open) or PS_BLOCK_ALL (closed).
	     @param open [EN] true to open the portal, false to block it [RU] true — открыть портал, false — заблокировать.
	[RU] SetPortalState: проверяет наличие areaPortal и ставит состояние портала в мире рендера PS_BLOCK_NONE (открыт) или PS_BLOCK_ALL (закрыт).
	====================
	*/
	void					SetPortalState( bool open );

protected:
	/*
	====================
	[EN] moveStage_t: stages of a trapezoidal motion profile (translation/rotation):
	     ACCELERATION_STAGE - speeding up over move.acceleration ms;
	     LINEAR_STAGE - constant speed for move.movetime ms;
	     DECELERATION_STAGE - slowing down over move.deceleration ms;
	     FINISHED_STAGE - motion done; DoneMoving()/DoneRotating() runs.
	[RU] moveStage_t: стадии трапецеидального профиля движения (сдвиг/вращение):
	     ACCELERATION_STAGE — разгон за move.acceleration мс;
	     LINEAR_STAGE — равномерный ход move.movetime мс;
	     DECELERATION_STAGE — торможение за move.deceleration мс;
	     FINISHED_STAGE — движение завершено; вызывается DoneMoving()/DoneRotating().
	====================
	*/
	typedef enum {
		ACCELERATION_STAGE,
		LINEAR_STAGE,
		DECELERATION_STAGE,
		FINISHED_STAGE
	} moveStage_t;

	/*
	====================
	[EN] moverCommand_t: kind of the last active mover command (used by Event_SetCallback):
	     MOVER_NONE - idle;
	     MOVER_ROTATING - a rotation is in progress;
	     MOVER_MOVING - a translation move is in progress;
	     MOVER_SPLINE - following a spline path.
	[RU] moverCommand_t: вид последней активной команды мувера (используется в Event_SetCallback):
	     MOVER_NONE — простой;
	     MOVER_ROTATING — выполняется вращение;
	     MOVER_MOVING — выполняется линейное перемещение;
	     MOVER_SPLINE — движение по сплайну.
	====================
	*/
	typedef enum {
		MOVER_NONE,
		MOVER_ROTATING,
		MOVER_MOVING,
		MOVER_SPLINE
	} moverCommand_t;

// [EN] Translation of the original mover-direction comment: these negative constants are special direction tokens; if you add/renumber them, update script/doom_defs.script too.
// [RU] Перевод исходного комментария о направлениях мувера: эти отрицательные константы — специальные коды направлений; при добавлении/изменении порядка обновите также script/doom_defs.script.
	//
	// mover directions.  make sure to change script/doom_defs.script if you add any, or change their order
	//
	/*
	====================
	[EN] moverDir_t: special direction tokens (negative) accepted by VectorForDir():
	     DIR_UP=-1 / DIR_DOWN=-2 - world Z up/down;
	     DIR_LEFT=-3 / DIR_RIGHT=-4 - relative to the mover's yaw (yaw+90 / yaw-90);
	     DIR_FORWARD=-5 / DIR_BACK=-6 - mover yaw forward / reverse;
	     DIR_REL_UP=-7 / DIR_REL_DOWN=-8 - local Z up/down;
	     DIR_REL_LEFT=-9 / DIR_REL_RIGHT=-10 - local left/right;
	     DIR_REL_FORWARD=-11 / DIR_REL_BACK=-12 - local forward/back.
	[RU] moverDir_t: специальные коды направлений (отрицательные) для VectorForDir():
	     DIR_UP=-1 / DIR_DOWN=-2 — вверх/вниз по мировой Z;
	     DIR_LEFT=-3 / DIR_RIGHT=-4 — относительно yaw мувера (yaw+90 / yaw-90);
	     DIR_FORWARD=-5 / DIR_BACK=-6 — вперёд/назад по yaw мувера;
	     DIR_REL_UP=-7 / DIR_REL_DOWN=-8 — локальные вверх/вниз по Z;
	     DIR_REL_LEFT=-9 / DIR_REL_RIGHT=-10 — локальные влево/вправо;
	     DIR_REL_FORWARD=-11 / DIR_REL_BACK=-12 — локальные вперёд/назад.
	====================
	*/
	typedef enum {
		DIR_UP				= -1,
		DIR_DOWN			= -2,
		DIR_LEFT			= -3,
		DIR_RIGHT			= -4,
		DIR_FORWARD			= -5,
		DIR_BACK			= -6,
		DIR_REL_UP			= -7,
		DIR_REL_DOWN		= -8,
		DIR_REL_LEFT		= -9,
		DIR_REL_RIGHT		= -10,
		DIR_REL_FORWARD		= -11,
		DIR_REL_BACK		= -12
	} moverDir_t;

/*
===============================================================================
[EN] moveState_t: live translation profile of an idMover (also one stage of the rotation profile is stored in rotationState_t).
[RU] moveState_t: текущий профиль поступательного движения idMover (аналогичный профиль вращения хранится в rotationState_t).
===============================================================================
*/
	typedef struct {
	// [EN] stage: current stage of the motion profile (ACCELERATION/LINEAR/DECELERATION/FINISHED).
	// [RU] stage: текущая стадия профиля движения (ACCELERATION/LINEAR/DECELERATION/FINISHED).
		moveStage_t			stage;
	// [EN] acceleration: duration of the acceleration phase in milliseconds.
	// [RU] acceleration: длительность фазы разгона в миллисекундах.
		int					acceleration;
	// [EN] movetime: duration of the constant-speed phase in milliseconds.
	// [RU] movetime: длительность фазы равномерного движения в миллисекундах.
		int					movetime;
	// [EN] deceleration: duration of the deceleration phase in milliseconds.
	// [RU] deceleration: длительность фазы торможения в миллисекундах.
		int					deceleration;
	// [EN] dir: per-second linear delta (units/sec, scaled in BeginMove) fed to SetLinearExtrapolation().
	// [RU] dir: линейная дельта за секунду (юниты/сек, масштабируется в BeginMove) для SetLinearExtrapolation().
		idVec3				dir;
	} moveState_t;

/*
===============================================================================
[EN] rotationState_t: live rotation profile of an idMover (private field rot).
[RU] rotationState_t: текущий профиль вращения idMover (закрытое поле rot).
===============================================================================
*/
	typedef struct {
	// [EN] stage: current rotation stage (same enum as translation).
	// [RU] stage: текущая стадия вращения (то же перечисление, что и для сдвига).
		moveStage_t			stage;
	// [EN] acceleration: acceleration phase duration in milliseconds.
	// [RU] acceleration: длительность фазы разгона в миллисекундах.
		int					acceleration;
	// [EN] movetime: constant angular speed phase duration in milliseconds.
	// [RU] movetime: длительность фазы равномерного вращения в миллисекундах.
		int					movetime;
	// [EN] deceleration: deceleration phase duration in milliseconds.
	// [RU] deceleration: длительность фазы торможения в миллисекундах.
		int					deceleration;
	// [EN] rot: per-second angular delta in degrees/sec (pitch/yaw/roll) fed to SetAngularExtrapolation().
	// [RU] rot: угловая дельта за секунду в градусах/сек (pitch/yaw/roll) для SetAngularExtrapolation().
		idAngles			rot;
	} rotationState_t;

	// [EN] physicsObj: parametric (kinematic extrapolation) physics object owned by the mover.
	// [RU] physicsObj: параметрический физический объект (кинематическая экстраполяция), принадлежащий муверу.
	idPhysics_Parametric	physicsObj;

	/*
	====================
	[EN] Event_OpenPortal: if areaPortal is set, opens the associated area portal via SetPortalState(true).
	[RU] Event_OpenPortal: если areaPortal задан, открывает связанный портал через SetPortalState(true).
	====================
	*/
	void					Event_OpenPortal( void );
	/*
	====================
	[EN] Event_ClosePortal: if areaPortal is set, closes the associated area portal via SetPortalState(false).
	[RU] Event_ClosePortal: если areaPortal задан, закрывает связанный портал через SetPortalState(false).
	====================
	*/
	void					Event_ClosePortal( void );
	/*
	====================
	[EN] Event_PartBlocked: if damage > 0, applies "damage_moverCrush" (with `damage`) to blockingEntity; also debug-prints when g_debugMover is on.
	     @param blockingEntity [EN] entity blocking the mover [RU] сущность, блокирующая мувер.
	[RU] Event_PartBlocked: если damage > 0, наносит blockingEntity урон "damage_moverCrush" в размере `damage`; также печатает отладку при g_debugMover.
	====================
	*/
	void					Event_PartBlocked( idEntity *blockingEntity );

	/*
	====================
	[EN] MoveToPos: converts world pos into the mover's local coordinates, stores it in dest_position and starts BeginMove(NULL).
	     @param pos [EN] destination position in world coordinates (game units) [RU] целевая позиция в мировых координатах (игровые юниты).
	[RU] MoveToPos: переводит мировую точку pos в локальные координаты мувера, сохраняет в dest_position и запускает BeginMove(NULL).
	====================
	*/
	void					MoveToPos( const idVec3 &pos);
	/*
	====================
	[EN] UpdateMoveSound: switches translation sounds for the stage: start snd_accel+snd_move, snd_move, stop snd_move + start snd_decel, stop snd_move on finish.
	     @param stage [EN] current translation stage [RU] текущая стадия перемещения.
	[RU] UpdateMoveSound: переключает звуки движения по стадии: запуск snd_accel+snd_move, snd_move, остановка snd_move + запуск snd_decel, остановка snd_move в конце.
	====================
	*/
	void					UpdateMoveSound( moveStage_t stage );
	/*
	====================
	[EN] UpdateRotationSound: same sound handling as UpdateMoveSound but for rotation stages.
	     @param stage [EN] current rotation stage [RU] текущая стадия вращения.
	[RU] UpdateRotationSound: та же обработка звуков, что в UpdateMoveSound, но для стадий вращения.
	====================
	*/
	void					UpdateRotationSound( moveStage_t stage );
	/*
	====================
	[EN] SetGuiStates: writes state to the "movestate" GUI string of all guiTargets and to every own renderEntity GUI, firing StateChanged.
	     @param state [EN] movestate string (from guiBinaryMoverStates) [RU] строка movestate (из guiBinaryMoverStates).
	[RU] SetGuiStates: пишет state в строку GUI "movestate" у всех guiTargets и у каждого собственного GUI renderEntity с вызовом StateChanged.
	====================
	*/
	void					SetGuiStates( const char *state );
	/*
	====================
	[EN] FindGuiTargets: resolves entities from spawnargs with prefix "guiTarget" into guiTargets via gameLocal.GetTargets().
	[RU] FindGuiTargets: заполняет guiTargets сущностями из spawnargs с префиксом "guiTarget" через gameLocal.GetTargets().
	====================
	*/
	void					FindGuiTargets( void );
	/*
	====================
	[EN] SetGuiState: for every gui target entity sets key=val string on all its renderEntity GUIs and calls StateChanged(time, true) and UpdateVisuals().
	     @param key [EN] GUI state key [RU] ключ состояния GUI.
	     @param val [EN] GUI state value [RU] значение состояния GUI.
	[RU] SetGuiState: каждой guiTarget-сущности ставит строку key=val во все её GUI renderEntity, вызывает StateChanged(time, true) и UpdateVisuals().
	====================
	*/
	void					SetGuiState( const char *key, const char *val ) const;

	/*
	====================
	[EN] DoneMoving: snaps final position to dest_position (unless lastCommand == MOVER_SPLINE), clears lastCommand, wakes a waiting script thread via idThread::ObjectMoveDone(move_thread, this), resets move_thread and stops SND_CHANNEL_BODY.
	[RU] DoneMoving: фиксирует конечную позицию dest_position (если lastCommand != MOVER_SPLINE), сбрасывает lastCommand, будит ожидающий поток скрипта через idThread::ObjectMoveDone(move_thread, this), обнуляет move_thread и глушит SND_CHANNEL_BODY.
	====================
	*/
	virtual void			DoneMoving( void );
	/*
	====================
	[EN] DoneRotating: clears lastCommand, wakes the waiting rotation script thread via ObjectMoveDone(rotate_thread, this), resets rotate_thread and stops SND_CHANNEL_BODY.
	[RU] DoneRotating: сбрасывает lastCommand, будит ожидающий поток вращения через ObjectMoveDone(rotate_thread, this), обнуляет rotate_thread и глушит SND_CHANNEL_BODY.
	====================
	*/
	virtual void			DoneRotating( void );
	/*
	====================
	[EN] BeginMove: builds the translation profile from current local origin to dest_position (snaps times to physics frames, computes move_time from move_speed when non-zero or from time-based setting), fills move (moveState_t) and fires EV_ReachedPos. Original quirk: the thread parameter is not used in the body (move_thread is reset to 0).
	     @param thread [EN] calling script thread (declared, unused in stock body) [RU] вызывающий поток скрипта (объявлен, в стоковом теле не используется).
	[RU] BeginMove: строит профиль перемещения от текущего локального origin до dest_position (выравнивает времена по физическим кадрам, считает move_time по move_speed при ненулевой скорости либо по заданному времени), заполняет move (moveState_t) и шлёт EV_ReachedPos. Особенность оригинала: параметр thread в теле не используется (move_thread сбрасывается в 0).
	====================
	*/
	virtual void			BeginMove( idThread *thread = NULL );
	/*
	====================
	[EN] BeginRotation: builds the rotation profile from current local angles to dest_angles using move_time (forced to 1 ms if 0), snaps accel/decel/move times, fills rot (rotationState_t), sets stopRotation = stopwhendone || decel != 0 and fires EV_ReachedAng. Original quirk: thread is not used in the body.
	     @param thread [EN] calling script thread (declared, unused in stock body) [RU] вызывающий поток скрипта (объявлен, в стоковом теле не используется).
	     @param stopwhendone [EN] true to stop angular motion cleanly at dest_angles when done [RU] true — по завершении остановить вращение точно в dest_angles.
	[RU] BeginRotation: строит профиль вращения от текущих локальных углов до dest_angles по move_time (при 0 принудительно 1 мс), выравнивает времена разгона/торможения/движения, заполняет rot (rotationState_t), ставит stopRotation = stopwhendone || decel != 0 и шлёт EV_ReachedAng. Особенность оригинала: thread в теле не используется.
	====================
	*/
	virtual void			BeginRotation( idThread *thread, bool stopwhendone );
	// [EN] move: current translation profile (stage/timings/dir); protected so idElevator and script helpers can adjust it.
	// [RU] move: текущий профиль перемещения (стадия/тайминги/dir); protected, чтобы idElevator и скриптовые помощники могли его менять.
	moveState_t				move;

private:
	// [EN] rot: current rotation profile (stage/timings/angular delta); private.
	// [RU] rot: текущий профиль вращения (стадия/тайминги/угловая дельта); private.
	rotationState_t			rot;

	// [EN] move_thread: idThread number of the script thread waiting for the translation to finish (0 = none).
	// [RU] move_thread: номер idThread потока скрипта, ожидающего завершения перемещения (0 = нет).
	int						move_thread;
	// [EN] rotate_thread: idThread number of the script thread waiting for the rotation to finish (0 = none).
	// [RU] rotate_thread: номер idThread потока скрипта, ожидающего завершения вращения (0 = нет).
	int						rotate_thread;
	// [EN] dest_angles: target local angles (pitch/yaw/roll degrees) for rotation moves.
	// [RU] dest_angles: целевые локальные углы (pitch/yaw/roll в градусах) для вращения.
	idAngles				dest_angles;
	// [EN] angle_delta: residual angular delta scaled per second by BeginRotation and stored in rot.rot.
	// [RU] angle_delta: остаточная угловая дельта, отмасштабированная на секунду в BeginRotation и сохраняемая в rot.rot.
	idAngles				angle_delta;
	// [EN] dest_position: target local origin (game units) for translation moves.
	// [RU] dest_position: целевой локальный origin (игровые юниты) для перемещения.
	idVec3					dest_position;
	// [EN] move_delta: remaining translation vector scaled per second by BeginMove and stored in move.dir.
	// [RU] move_delta: оставшийся вектор перемещения, отмасштабированный на секунду в BeginMove и сохраняемый в move.dir.
	idVec3					move_delta;
	// [EN] move_speed: constant speed in units/second used to compute move_time (0 = use move_time instead).
	// [RU] move_speed: постоянная скорость в юнитах/сек для расчёта move_time (0 = использовать move_time).
	float					move_speed;
	// [EN] move_time: total movement/rotation duration in milliseconds (also shared by BeginRotation).
	// [RU] move_time: общая длительность перемещения/вращения в миллисекундах (используется и BeginRotation).
	int						move_time;
	// [EN] deceltime: deceleration time in milliseconds (non-zero enables a deceleration stage).
	// [RU] deceltime: время торможения в миллисекундах (ненулевое включает стадию торможения).
	int						deceltime;
	// [EN] acceltime: acceleration time in milliseconds (non-zero enables an acceleration stage).
	// [RU] acceltime: время разгона в миллисекундах (ненулевое включает стадию разгона).
	int						acceltime;
	// [EN] stopRotation: true when the current rotation must stop exactly at dest_angles (set by BeginRotation or non-zero deceleration).
	// [RU] stopRotation: true, когда текущее вращение должно остановиться точно в dest_angles (ставится BeginRotation или ненулевым торможением).
	bool					stopRotation;
	// [EN] useSplineAngles: when true a spline-following mover also aligns its orientation with the spline path.
	// [RU] useSplineAngles: при true мувер на сплайне также ориентируется по направлению сплайна.
	bool					useSplineAngles;
	// [EN] splineEnt: safe pointer to the idSplinePath entity whose spline the mover follows; used to restore spline state from savegames.
	// [RU] splineEnt: безопасный указатель на сущность idSplinePath, по сплайну которой идёт мувер; нужен для восстановления сплайна из сохранения.
	idEntityPtr<idEntity>	splineEnt;
	// [EN] lastCommand: last active mover command kind (moverCommand_t), cleared by DoneMoving/DoneRotating/Event_SetCallback.
	// [RU] lastCommand: вид последней активной команды мувера (moverCommand_t), сбрасывается в DoneMoving/DoneRotating/Event_SetCallback.
	moverCommand_t			lastCommand;
	// [EN] damage: crush damage amount (spawnarg "damage") applied as damage_moverCrush to entities blocking the mover.
	// [RU] damage: величина урона расплющивания (spawnarg "damage"), наносимого как damage_moverCrush блокирующим мувер сущностям.
	float					damage;

	// [EN] areaPortal: handle of the render-world area portal overlapped by this mover, or 0 if none (original trailing note: 0 = no portal).
	// [RU] areaPortal: хэндл area portal мира рендера, перекрываемого мувером, или 0, если портала нет (исходный комментарий: 0 = no portal).
	qhandle_t				areaPortal;		// 0 = no portal

	// [EN] guiTargets: safe pointers to entities whose GUIs receive "movestate" state updates.
	// [RU] guiTargets: безопасные указатели на сущности, чьи GUI получают обновления состояния "movestate".
	idList< idEntityPtr<idEntity> >	guiTargets;

	/*
	====================
	[EN] VectorForDir: converts a moverDir_t constant or a yaw angle in degrees into a world/local direction vector (special negative values select up/down/left/right/forward/back).
	     @param dir [EN] moverDir_t negative token or yaw angle in degrees [RU] отрицательный код moverDir_t или угол рыскания в градусах.
	     @param vec [EN] output direction vector [RU] выходной вектор направления.
	[RU] VectorForDir: переводит константу moverDir_t или угол рыскания в градусах в мировой/локальный вектор направления (отрицательные спецзначения задают вверх/вниз/влево/вправо/вперёд/назад).
	====================
	*/
	void					VectorForDir( float dir, idVec3 &vec );
	/*
	====================
	[EN] GetSpline: declared helper returning splineEntity->GetSpline(); original quirk: no definition or call exists in stock neo/game/Mover.cpp (dead declaration), though Event_StartSpline performs the lookup inline.
	     @param splineEntity [EN] entity owning the spline (idSplinePath) [RU] сущность-владелец сплайна (idSplinePath).
	     @return [EN] spline curve pointer or NULL [RU] указатель на сплайн или NULL.
	[RU] GetSpline: объявленный помощник, возвращающий splineEntity->GetSpline(); особенность оригинала: в стоковом neo/game/Mover.cpp нет ни определения, ни вызова (мёртвое объявление), хотя Event_StartSpline делает поиск сплайна встроенно.
	====================
	*/
	idCurve_Spline<idVec3> *GetSpline( idEntity *splineEntity ) const;

	/*
	====================
	[EN] Event_SetCallback: script callback registration; if a rotation/translation/spline is active and its waiting-thread slot is empty, records CurrentThreadNum() and returns true to idThread::ReturnInt, else returns false.
	[RU] Event_SetCallback: регистрация скриптового callback; если активно вращение/перемещение/сплайн и слот ожидающего потока пуст, записывает CurrentThreadNum() и возвращает true через idThread::ReturnInt, иначе false.
	====================
	*/
	void					Event_SetCallback( void );	
	/*
	====================
	[EN] Event_TeamBlocked: EV_TeamBlocked handler; stock body only prints a debug line when g_debugMover is enabled, using both entity names.
	     @param blockedPart [EN] mover part that was blocked [RU] часть мувера, которая была заблокирована.
	     @param blockingEntity [EN] entity blocking it [RU] блокирующая сущность.
	[RU] Event_TeamBlocked: обработчик EV_TeamBlocked; в стоковом теле лишь печатает отладочную строку при g_debugMover, используя имена обеих сущностей.
	====================
	*/
	void					Event_TeamBlocked( idEntity *blockedPart, idEntity *blockingEntity );
	/*
	====================
	[EN] Event_StopMoving: sets dest_position to current local origin and calls DoneMoving() to end the move immediately.
	[RU] Event_StopMoving: ставит dest_position в текущий локальный origin и вызывает DoneMoving() для немедленного завершения хода.
	====================
	*/
	void					Event_StopMoving( void );
	/*
	====================
	[EN] Event_StopRotating: sets dest_angles to current local angles, disables angular extrapolation (NONE) and calls DoneRotating().
	[RU] Event_StopRotating: ставит dest_angles в текущие локальные углы, отключает угловую экстраполяцию (NONE) и вызывает DoneRotating().
	====================
	*/
	void					Event_StopRotating( void );
	/*
	====================
	[EN] Event_UpdateMove: per-stage translation driver: applies ACCELLINEAR/LINEAR/DECELLINEAR extrapolation for the current move.stage, advances stage, and calls DoneMoving() at FINISHED_STAGE (debug prints when g_debugMover).
	[RU] Event_UpdateMove: пошаговый драйвер перемещения: применяет экстраполяцию ACCELLINEAR/LINEAR/DECELLINEAR для текущего move.stage, переводит стадию и вызывает DoneMoving() на FINISHED_STAGE (отладка при g_debugMover).
	====================
	*/
	void					Event_UpdateMove( void );
	/*
	====================
	[EN] Event_UpdateRotation: per-stage rotation driver; applies angular extrapolation, handles NOSTOP rotation in LINEAR if stopRotation is false and no deceleration, and in FINISHED_STAGE snaps dest_angles (if stopRotation) or keeps constant angular velocity, then DoneRotating().
	[RU] Event_UpdateRotation: пошаговый драйвер вращения; применяет угловую экстраполяцию, в LINEAR при stopRotation == false и без торможения использует NOSTOP, а в FINISHED_STAGE фиксирует dest_angles (при stopRotation), либо сохраняет постоянную угловую скорость, затем DoneRotating().
	====================
	*/
	void					Event_UpdateRotation( void );
	/*
	====================
	[EN] Event_SetMoveSpeed: errors if speed <= 0; sets move_speed = speed and move_time = 0 so each move computes its own duration.
	     @param speed [EN] movement speed in units/second (> 0) [RU] скорость движения в юнитах/сек (> 0).
	[RU] Event_SetMoveSpeed: ошибка при speed <= 0; ставит move_speed = speed и move_time = 0, чтобы каждый ход сам вычислял длительность.
	====================
	*/
	void					Event_SetMoveSpeed( float speed );
	/*
	====================
	[EN] Event_SetMoveTime: errors if time <= 0; sets move_speed = 0 and move_time = SEC2MS(time).
	     @param time [EN] move duration in seconds (> 0) [RU] длительность хода в секундах (> 0).
	[RU] Event_SetMoveTime: ошибка при time <= 0; ставит move_speed = 0 и move_time = SEC2MS(time).
	====================
	*/
	void					Event_SetMoveTime( float time );
	/*
	====================
	[EN] Event_SetDecelerationTime: errors if time < 0; sets deceltime = SEC2MS(time).
	     @param time [EN] deceleration duration in seconds [RU] длительность торможения в секундах.
	[RU] Event_SetDecelerationTime: ошибка при time < 0; ставит deceltime = SEC2MS(time).
	====================
	*/
	void					Event_SetDecelerationTime( float time );
	/*
	====================
	[EN] Event_SetAccellerationTime (original spelling with double 'l'): errors if time < 0; sets acceltime = SEC2MS(time).
	     @param time [EN] acceleration duration in seconds [RU] длительность разгона в секундах.
	[RU] Event_SetAccellerationTime (исходное написание с двойной 'l'): ошибка при time < 0; ставит acceltime = SEC2MS(time).
	====================
	*/
	void					Event_SetAccellerationTime( float time );
	/*
	====================
	[EN] Event_MoveTo: sets dest_position to ent's origin converted to local coordinates and starts BeginMove(CurrentThread()).
	     @param ent [EN] destination entity to move to [RU] сущность-цель, к которой нужно приехать.
	[RU] Event_MoveTo: ставит dest_position в origin сущности ent в локальных координатах и запускает BeginMove(CurrentThread()).
	====================
	*/
	void					Event_MoveTo( idEntity *ent );
	/*
	====================
	[EN] Event_MoveToPos: wrapper calling MoveToPos(pos).
	     @param pos [EN] destination position in world coordinates [RU] целевая позиция в мировых координатах.
	[RU] Event_MoveToPos: обёртка, вызывающая MoveToPos(pos).
	====================
	*/
	void					Event_MoveToPos( idVec3 &pos );
	/*
	====================
	[EN] Event_MoveDir: computes direction from VectorForDir(angle), sets dest_position = current local origin + dir * distance and starts BeginMove(CurrentThread()).
	     @param angle [EN] moverDir_t code or yaw degrees [RU] код moverDir_t или угол рыскания в градусах.
	     @param distance [EN] travel distance in game units [RU] дистанция хода в игровых юнитах.
	[RU] Event_MoveDir: получает направление из VectorForDir(angle), ставит dest_position = текущий локальный origin + dir * distance и запускает BeginMove(CurrentThread()).
	====================
	*/
	void					Event_MoveDir( float angle, float distance );
	/*
	====================
	[EN] Event_MoveAccelerateTo: from the current linear velocity ramps speed up to `speed` over `time` seconds using ACCELLINEAR extrapolation (errors if time < 0 or not moving; returns if already at/over speed).
	     @param speed [EN] target speed in units/second [RU] целевая скорость в юнитах/сек.
	     @param time [EN] acceleration ramp duration in seconds [RU] длительность разгона в секундах.
	[RU] Event_MoveAccelerateTo: от текущей линейной скорости разгоняет до `speed` за `time` секунд через экстраполяцию ACCELLINEAR (ошибка при time < 0 или если не движется; выход, если скорость уже >= целевой).
	====================
	*/
	void					Event_MoveAccelerateTo( float speed, float time );
	/*
	====================
	[EN] Event_MoveDecelerateTo: from the current linear velocity slows down to `speed` over `time` seconds using DECELLINEAR extrapolation (errors if time < 0 or not moving; returns if already slower).
	     @param speed [EN] target speed in units/second [RU] целевая скорость в юнитах/сек.
	     @param time [EN] deceleration ramp duration in seconds [RU] длительность торможения в секундах.
	[RU] Event_MoveDecelerateTo: от текущей линейной скорости замедляет до `speed` за `time` секунд через экстраполяцию DECELLINEAR (ошибка при time < 0 или если не движется; выход, если скорость уже меньше).
	====================
	*/
	void					Event_MoveDecelerateTo( float speed, float time );
	/*
	====================
	[EN] Event_RotateDownTo: validates axis 0..2 (pitch/yaw/roll), sets dest_angles[axis] = angle (subtracting 360 if angle > current to rotate downward) and starts BeginRotation(CurrentThread(), true).
	     @param axis [EN] angle component 0=pitch, 1=yaw, 2=roll [RU] компонента угла 0=pitch, 1=yaw, 2=roll.
	     @param angle [EN] target angle in degrees [RU] целевой угол в градусах.
	[RU] Event_RotateDownTo: проверяет axis 0..2 (pitch/yaw/roll), ставит dest_angles[axis] = angle (вычитая 360, если angle > текущего, чтобы вращаться вниз) и запускает BeginRotation(CurrentThread(), true).
	====================
	*/
	void					Event_RotateDownTo( int axis, float angle );
	/*
	====================
	[EN] Event_RotateUpTo: validates axis 0..2, sets dest_angles[axis] = angle (adding 360 if angle < current to rotate upward) and starts BeginRotation(CurrentThread(), true).
	     @param axis [EN] angle component 0=pitch, 1=yaw, 2=roll [RU] компонента угла 0=pitch, 1=yaw, 2=roll.
	     @param angle [EN] target angle in degrees [RU] целевой угол в градусах.
	[RU] Event_RotateUpTo: проверяет axis 0..2, ставит dest_angles[axis] = angle (добавляя 360, если angle < текущего, чтобы вращаться вверх) и запускает BeginRotation(CurrentThread(), true).
	====================
	*/
	void					Event_RotateUpTo( int axis, float angle );
	/*
	====================
	[EN] Event_RotateTo: sets dest_angles = angles and starts BeginRotation(CurrentThread(), true).
	     @param angles [EN] target local angles (degrees) [RU] целевые локальные углы (градусы).
	[RU] Event_RotateTo: ставит dest_angles = angles и запускает BeginRotation(CurrentThread(), true).
	====================
	*/
	void					Event_RotateTo( idAngles &angles );
	/*
	====================
	[EN] Event_Rotate: continuous rotation; if already rotating finishes that command, computes dest_angles = current + angles * active move duration in seconds ((move_time - (acceltime+deceltime)/2)*0.001) and starts BeginRotation(CurrentThread(), false).
	     @param angles [EN] angular velocity-like delta in degrees per active move duration [RU] угловая дельта в градусах за время активного хода.
	[RU] Event_Rotate: непрерывное вращение; если уже вращается, завершает прошлую команду, считает dest_angles = текущие + angles * длительность хода в секундах ((move_time - (acceltime+deceltime)/2)*0.001) и запускает BeginRotation(CurrentThread(), false).
	====================
	*/
	void					Event_Rotate( idAngles &angles );
	/*
	====================
	[EN] Event_RotateOnce: one-shot rotation; finishes any active rotation, sets dest_angles = current + angles and starts BeginRotation(CurrentThread(), true).
	     @param angles [EN] angular offset to add in degrees [RU] угловая добавка к текущим углам в градусах.
	[RU] Event_RotateOnce: разовый поворот; завершает активное вращение, ставит dest_angles = текущие + angles и запускает BeginRotation(CurrentThread(), true).
	====================
	*/
	void					Event_RotateOnce( idAngles &angles );
	/*
	====================
	[EN] Event_Bob: starts a sinusoidal linear extrapolation (DECELSINE|NOSTOP) with start delay speed*1000*phase ms, rate speed*500, from current local origin with amplitude depth*2.
	     @param speed [EN] bobbing frequency/speed parameter (spawnarg speed, default 4) [RU] параметр частоты/скорости покачивания (spawnarg speed, по умолчанию 4).
	     @param phase [EN] starting phase offset (fraction of period) [RU] начальный сдвиг фазы (доля периода).
	     @param depth [EN] motion depth vector in game units [RU] вектор глубины движения в игровых юнитах.
	[RU] Event_Bob: запускает синусоидальную линейную экстраполяцию (DECELSINE|NOSTOP) с задержкой speed*1000*phase мс, темпом speed*500, от текущего локального origin с амплитудой depth*2.
	====================
	*/
	void					Event_Bob( float speed, float phase, idVec3 &depth );
	/*
	====================
	[EN] Event_Sway: computes duration = |depth|/speed seconds and starts angular DECELSINE|NOSTOP extrapolation with angular speed depth/(duration*sqrt(0.5)), start delay duration*1000*phase ms.
	     @param speed [EN] sway speed (must be > 0; assertion in implementation) [RU] скорость покачивания (должна быть > 0; assert в реализации).
	     @param phase [EN] starting phase offset (fraction) [RU] начальный сдвиг фазы (доля).
	     @param depth [EN] angular depth in degrees (pitch/yaw/roll) [RU] угловая глубина в градусах (pitch/yaw/roll).
	[RU] Event_Sway: считает duration = |depth|/speed секунд и запускает угловую экстраполяцию DECELSINE|NOSTOP с угловой скоростью depth/(duration*sqrt(0.5)) и задержкой duration*1000*phase мс.
	====================
	*/
	void					Event_Sway( float speed, float phase, idAngles &depth );
	/*
	====================
	[EN] Event_SetAccelSound: legacy setter whose body is commented out in stock Mover.cpp (no-op); kept for script compatibility.
	     @param sound [EN] acceleration sound shader name (unused) [RU] имя звукового шейдера разгона (не используется).
	[RU] Event_SetAccelSound: устаревший сеттер, тело которого закомментировано в стоковом Mover.cpp (ничего не делает); оставлен для совместимости скриптов.
	====================
	*/
	void					Event_SetAccelSound( const char *sound );
	/*
	====================
	[EN] Event_SetDecelSound: legacy setter with commented-out body in stock code (no-op).
	     @param sound [EN] deceleration sound shader name (unused) [RU] имя звукового шейдера торможения (не используется).
	[RU] Event_SetDecelSound: устаревший сеттер с закомментированным телом в стоковом коде (ничего не делает).
	====================
	*/
	void					Event_SetDecelSound( const char *sound );
	/*
	====================
	[EN] Event_SetMoveSound: legacy setter with commented-out body in stock code (no-op).
	     @param sound [EN] movement loop sound shader name (unused) [RU] имя звукового шейдера движения (не используется).
	[RU] Event_SetMoveSound: устаревший сеттер с закомментированным телом в стоковом коде (ничего не делает).
	====================
	*/
	void					Event_SetMoveSound( const char *sound );
	/*
	====================
	[EN] Event_FindGuiTargets: event wrapper calling FindGuiTargets().
	[RU] Event_FindGuiTargets: обёртка события, вызывающая FindGuiTargets().
	====================
	*/
	void					Event_FindGuiTargets( void );
	/*
	====================
	[EN] Event_InitGuiTargets: sets gui state to guiBinaryMoverStates[MOVER_POS1].
	[RU] Event_InitGuiTargets: ставит GUI-состояние guiBinaryMoverStates[MOVER_POS1].
	====================
	*/
	void					Event_InitGuiTargets( void );
	/*
	====================
	[EN] Event_EnableSplineAngles: sets useSplineAngles = true so future spline moves orient the mover along the path.
	[RU] Event_EnableSplineAngles: ставит useSplineAngles = true, чтобы последующие движения по сплайну ориентировали мувер вдоль пути.
	====================
	*/
	void					Event_EnableSplineAngles( void );
	/*
	====================
	[EN] Event_DisableSplineAngles: sets useSplineAngles = false (mover keeps its own orientation on splines).
	[RU] Event_DisableSplineAngles: ставит useSplineAngles = false (мувер сохраняет собственную ориентацию на сплайне).
	====================
	*/
	void					Event_DisableSplineAngles( void );
	/*
	====================
	[EN] Event_RemoveInitialSplineAngles: if the physics object has a spline, sets angular extrapolation NONE at -ToAngles(first spline derivative at time 0), cancelling initial spline-driven rotation.
	[RU] Event_RemoveInitialSplineAngles: если у физики есть сплайн, задаёт угловую экстраполяцию NONE со значением -ToAngles(первая производная сплайна в момент 0), отменяя начальный поворот по сплайну.
	====================
	*/
	void					Event_RemoveInitialSplineAngles( void );
	/*
	====================
	[EN] Event_StartSpline: stores splineEntity in splineEnt, takes its spline, sets lastCommand = MOVER_SPLINE, clamps accel/decel times into move_time, makes the spline uniform over move_time ms shifted to start now, sets physicsObj spline extrapolation (with useSplineAngles) and linear NONE.
	     @param splineEntity [EN] entity providing the spline (idSplinePath or entity with a spline) [RU] сущность-источник сплайна (idSplinePath или сущность со сплайном).
	[RU] Event_StartSpline: сохраняет splineEntity в splineEnt, берёт её сплайн, ставит lastCommand = MOVER_SPLINE, вписывает accel/decel в move_time, делает сплайн равномерным на move_time мс со сдвигом старта на «сейчас», задаёт сплайновую экстраполяцию physicsObj (с useSplineAngles) и линейную NONE.
	====================
	*/
	void					Event_StartSpline( idEntity *splineEntity );
	/*
	====================
	[EN] Event_StopSpline: clears the physics spline (SetSpline(NULL, 0, 0, useSplineAngles)) and resets splineEnt.
	[RU] Event_StopSpline: снимает сплайн с физики (SetSpline(NULL, 0, 0, useSplineAngles)) и сбрасывает splineEnt.
	====================
	*/
	void					Event_StopSpline( void );
	/*
	====================
	[EN] Event_Activate: shows the mover and calls Event_StartSpline(this) (used when a mover itself has/uses a spline).
	     @param activator [EN] activating entity (unused in stock body) [RU] активировавшая сущность (в стоковом теле не используется).
	[RU] Event_Activate: показывает мувер и вызывает Event_StartSpline(this) (когда мувер сам является/пользуется сплайном).
	====================
	*/
	void					Event_Activate( idEntity *activator );
	/*
	====================
	[EN] Event_PostRestore: runs after Restore() when a spline was active: re-fetches the spline from splineEnt, makes it uniform over total ms, shifts to start, sets physicsObj spline extrapolation with accel/decel and useSplineAng != 0, resets linear extrapolation to NONE at dest_position.
	     @param start [EN] spline start time in milliseconds [RU] время начала сплайна в миллисекундах.
	     @param total [EN] total spline duration in milliseconds [RU] полная длительность сплайна в миллисекундах.
	     @param accel [EN] spline acceleration time in milliseconds [RU] время разгона на сплайне в миллисекундах.
	     @param decel [EN] spline deceleration time in milliseconds [RU] время торможения на сплайне в миллисекундах.
	     @param useSplineAng [EN] non-zero to orient the mover along the spline [RU] ненулевое — ориентировать мувер по сплайну.
	[RU] Event_PostRestore: выполняется после Restore() при активном сплайне: заново берёт сплайн из splineEnt, делает равномерным на total мс, сдвигает на start, задаёт сплайновую экстраполяцию physicsObj с accel/decel и useSplineAng != 0, сбрасывает линейную экстраполяцию в NONE в dest_position.
	====================
	*/
	void					Event_PostRestore( int start, int total, int accel, int decel, int useSplineAng );
	/*
	====================
	[EN] Event_IsMoving: returns true via idThread::ReturnInt when physics linear extrapolation type != EXTRAPOLATION_NONE, else false.
	[RU] Event_IsMoving: возвращает true через idThread::ReturnInt, если тип линейной экстраполяции физики != EXTRAPOLATION_NONE, иначе false.
	====================
	*/
	void					Event_IsMoving( void );
	/*
	====================
	[EN] Event_IsRotating: returns true via idThread::ReturnInt when physics angular extrapolation type != EXTRAPOLATION_NONE, else false.
	[RU] Event_IsRotating: возвращает true через idThread::ReturnInt, если тип угловой экстраполяции физики != EXTRAPOLATION_NONE, иначе false.
	====================
	*/
	void					Event_IsRotating( void );
};

/*
===============================================================================
[EN] idSplinePath: marker entity whose spline curve (built by the entity/spline system from its spawnargs) is referenced by movers via Event_StartSpline/splineEnt. It adds no fields or behaviour of its own.
[RU] idSplinePath: сущность-маркер, чей сплайн (строится системой сущностей/сплайнов по spawnargs) используется муверами через Event_StartSpline/splineEnt. Своих полей и поведения не добавляет.
===============================================================================
*/
class idSplinePath : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idSplinePath in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idSplinePath в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idSplinePath );

	/*
	====================
	[EN] idSplinePath: constructor; empty body in stock Mover.cpp (base idEntity initialisation only).
	[RU] idSplinePath: конструктор; пустое тело в стоковом Mover.cpp (только базовая инициализация idEntity).
	====================
	*/
							idSplinePath();

	/*
	====================
	[EN] Spawn: empty override in stock Mover.cpp (the spline data itself is set up by other entity/spawn code).
	[RU] Spawn: пустое переопределение в стоковом Mover.cpp (сам сплайн настраивается другим кодом спавна/сущностей).
	====================
	*/
	void					Spawn( void );
};


/*
===============================================================================
[EN] floorInfo_s: one elevator floor entry, parsed in idElevator::Spawn() from floorPos_<N> spawnargs: destination position, door entity name (floorDoor_<N>) and floor number N.
[RU] floorInfo_s: запись одного этажа лифта, разбирается в idElevator::Spawn() из spawnargs floorPos_<N>: позиция назначения, имя сущности двери (floorDoor_<N>) и номер этажа N.
===============================================================================
*/
struct floorInfo_s {
	// [EN] pos: target position of the elevator car for this floor (game units).
	// [RU] pos: целевая позиция кабины лифта на этом этаже (игровые единицы).
	idVec3					pos;
	// [EN] door: name of the idDoor entity serving this floor (spawnarg floorDoor_<N>).
	// [RU] door: имя сущности-idDoor, обслуживающей этот этаж (spawnarg floorDoor_<N>).
	idStr					door;
	// [EN] floor: floor number N (from floorPos_<N> spawnarg suffix).
	// [RU] floor: номер этажа N (из суффикса spawnarg floorPos_<N>).
	int						floor;
};

/*
===============================================================================
[EN] idElevator: multi-floor elevator on idMover. Reads floorPos_N/floorDoor_N entries and an inner door (spawnarg innerdoor); doors on the team are bound to the elevator. A small state machine (elevatorState_t) waits for all doors to close before moving to pendingFloor, then opens the floor/inner doors on arrival. Supports GUI commands ("changefloor <n>"), trigger/activate-to-floor spawnargs, and optional auto-return to returnFloor.
[RU] idElevator: многоэтажный лифт на idMover. Читает записи floorPos_N/floorDoor_N и внутреннюю дверь (spawnarg innerdoor); двери команды привязываются к лифту. Небольшой автомат состояний (elevatorState_t) ждёт закрытия всех дверей перед ходом на pendingFloor, затем по прибытии открывает дверь этажа и внутреннюю. Поддерживает GUI-команды ("changefloor <n>"), spawnargs триггера/активации этажа и опциональный автовозврат на returnFloor.
===============================================================================
*/
class idElevator : public idMover {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idElevator in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idElevator в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idElevator );

	/*
	====================
	[EN] idElevator: constructor; state = INIT, clears floorInfo and zeroes current/pending/last floor, controlsDisabled, lastTouchTime, returnFloor and returnTime.
	[RU] idElevator: конструктор; state = INIT, очищает floorInfo и обнуляет этажи current/pending/last, controlsDisabled, lastTouchTime, returnFloor и returnTime.
	====================
	*/
							idElevator( void );

	/*
	====================
	[EN] Spawn: reads pendingFloor from spawnarg "floor" (default 1), set initial GUI states; parses returnTime, returnFloor and every floorPos_N spawnarg into floorInfo with matching floorDoor_N; resets lastTouchTime/state = INIT, activates TH_THINK|TH_PHYSICS, posts EV_Mover_InitGuiTargets and enables controls.
	[RU] Spawn: читает pendingFloor из spawnarg "floor" (по умолчанию 1), ставит начальные GUI-состояния; разбирает returnTime, returnFloor и каждый spawnarg floorPos_N в floorInfo с парной floorDoor_N; сбрасывает lastTouchTime/state = INIT, включает TH_THINK|TH_PHYSICS, ставит EV_Mover_InitGuiTargets и разрешает управление.
	====================
	*/
	void					Spawn();

	/*
	====================
	[EN] Save: writes state, floorInfo entries (pos/door/floor), current/pending/last floor, controlsDisabled, returnTime, returnFloor and lastTouchTime.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает state, записи floorInfo (pos/door/floor), этажи current/pending/last, controlsDisabled, returnTime, returnFloor и lastTouchTime.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads all idElevator state written by Save().
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает всё состояние idElevator, записанное Save().
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] HandleSingleGuiCommand: parses a GUI lexer command; if controls are enabled and the token is "changefloor <n>", opens doors if already on that floor, otherwise goes to the floor (delaying 0.5 s if the inner door is open) and returns true; returns false for other commands. entityGui is not used by the stock body.
	     @param entityGui [EN] GUI entity issuing the command (unused in stock body) [RU] сущность GUI, отправившая команду (в стоковом теле не используется).
	     @param src [EN] lexer positioned on the GUI command arguments [RU] лексер, установленный на аргументы GUI-команды.
	     @return [EN] true if the command was consumed [RU] true, если команда обработана.
	[RU] HandleSingleGuiCommand: разбирает команду из GUI-лексера; если управление разрешено и токен "changefloor <n>", открывает двери при совпадении этажа, иначе едет на этаж (с задержкой 0.5 с, если внутренняя дверь открыта) и возвращает true; для прочих команд false. entityGui в стоковом теле не используется.
	====================
	*/
	virtual bool			HandleSingleGuiCommand( idEntity *entityGui, idLexer *src );
	/*
	====================
	[EN] Event_GotoFloor: if floor exists in floorInfo: when the inner door is blocked/open reposts EV_GotoFloor after 0.5 s; otherwise disables and closes all doors, sets state = WAITING_ON_DOORS and pendingFloor = floor.
	     @param floor [EN] target floor number from floorInfo [RU] номер целевого этажа из floorInfo.
	[RU] Event_GotoFloor: если этаж есть в floorInfo: при заблокированной/открытой внутренней двери перезапускает EV_GotoFloor через 0.5 с; иначе выключает и закрывает все двери, ставит state = WAITING_ON_DOORS и pendingFloor = floor.
	====================
	*/
	void					Event_GotoFloor( int floor );
	/*
	====================
	[EN] GetFloorInfo: returns a pointer to the floorInfo entry with the given floor number, or NULL. Pointer is into the owned list and may be invalidated by list changes.
	     @param floor [EN] floor number to find [RU] искомый номер этажа.
	     @return [EN] pointer to floorInfo_s entry or NULL [RU] указатель на запись floorInfo_s или NULL.
	[RU] GetFloorInfo: возвращает указатель на запись floorInfo с указанным номером этажа или NULL. Указатель ведёт в собственный список и может стать недействительным при его изменении.
	====================
	*/
	floorInfo_s *			GetFloorInfo( int floor );

protected:
	/*
	====================
	[EN] DoneMoving: calls idMover::DoneMoving(), enables the proper doors, updates statusGui entities' "floor" state to currentFloor, and either posts EV_PostArrival after pauseTime when spawnarg pauseOnFloor == currentFloor, or calls Event_PostFloorArrival().
	[RU] DoneMoving: вызывает idMover::DoneMoving(), включает нужные двери, обновляет строку "floor" у statusGui-сущностей на currentFloor и либо ставит EV_PostArrival через pauseTime при spawnarg pauseOnFloor == currentFloor, либо вызывает Event_PostFloorArrival().
	====================
	*/
	virtual void			DoneMoving( void );
	/*
	====================
	[EN] BeginMove: sets controlsDisabled = true, closes and disables all doors, clears statusGui "floor" strings, sets moving GUI states and delegates to idMover::BeginMove(thread).
	     @param thread [EN] calling script thread forwarded to idMover::BeginMove [RU] вызывающий поток скрипта, передаваемый в idMover::BeginMove.
	[RU] BeginMove: ставит controlsDisabled = true, закрывает и выключает все двери, очищает строки "floor" у statusGui, ставит GUI-состояния движения и передаёт управление idMover::BeginMove(thread).
	====================
	*/
	virtual void			BeginMove( idThread *thread = NULL );
	/*
	====================
	[EN] SpawnTrigger: declared helper to create the elevator trigger; original quirk: no definition or call exists in stock neo/game/Mover.cpp (dead declaration).
	     @param pos [EN] trigger position (game units) [RU] позиция триггера (игровые единицы).
	[RU] SpawnTrigger: объявленный помощник для создания триггера лифта; особенность оригинала: в стоковом neo/game/Mover.cpp нет ни определения, ни вызова (мёртвое объявление).
	====================
	*/
	void					SpawnTrigger( const idVec3 &pos );
	/*
	====================
	[EN] GetLocalTriggerPosition: declared override-like helper with no parameters; original quirk: no definition or call exists in stock neo/game/Mover.cpp (dead declaration).
	[RU] GetLocalTriggerPosition: объявленный помощник без параметров; особенность оригинала: в стоковом neo/game/Mover.cpp нет ни определения, ни вызова (мёртвое объявление).
	====================
	*/
	void					GetLocalTriggerPosition();
	/*
	====================
	[EN] Event_Touch: EV_Touch handler throttled to once per 2000 ms and visible only for players; if the elevator is not currently moving (TH_PHYSICS off), spawnarg trigger is set and triggerFloor != currentFloor, posts EV_GotoFloor after 0.25 s. trace is unused.
	     @param other [EN] entity that touched the elevator trigger [RU] сущность, коснувшаяся триггера лифта.
	     @param trace [EN] collision trace (unused) [RU] трассировка столкновения (не используется).
	[RU] Event_Touch: обработчик EV_Touch с ограничением раз в 2000 мс и только для игроков; если лифт не движется (TH_PHYSICS снят), задан spawnarg trigger и triggerFloor != currentFloor, ставит EV_GotoFloor через 0.25 с. trace не используется.
	====================
	*/
	void					Event_Touch( idEntity *other, trace_t *trace );

private:
	/*
	====================
	[EN] elevatorState_t: idElevator state machine:
	     INIT - just spawned; binds doors and starts initial move to pendingFloor;
	     IDLE - waiting for a new floor request;
	     WAITING_ON_DOORS - a floor was requested and the elevator waits until the inner door is closed before moving.
	[RU] elevatorState_t: автомат состояний idElevator:
	     INIT — только создан; привязывает двери и запускает старт на pendingFloor;
	     IDLE — ожидает нового запроса этажа;
	     WAITING_ON_DOORS — этаж запрошен, лифт ждёт закрытия внутренней двери перед ходом.
	====================
	*/
	typedef enum {
		INIT,
		IDLE,
		WAITING_ON_DOORS
	} elevatorState_t;

	// [EN] state: current elevatorState_t (INIT/IDLE/WAITING_ON_DOORS).
	// [RU] state: текущее состояние elevatorState_t (INIT/IDLE/WAITING_ON_DOORS).
	elevatorState_t			state;
	// [EN] floorInfo: list of floor entries (position, door name, floor number) parsed from floorPos_N spawnargs.
	// [RU] floorInfo: список этажей (позиция, имя двери, номер этажа), разобранный из spawnargs floorPos_N.
	idList<floorInfo_s>		floorInfo;
	// [EN] currentFloor: floor number where the car currently is.
	// [RU] currentFloor: номер этажа, где сейчас находится кабина.
	int						currentFloor;
	// [EN] pendingFloor: floor number the elevator is heading to / requested.
	// [RU] pendingFloor: номер этажа, куда едет/запрошен лифт.
	int						pendingFloor;
	// [EN] lastFloor: previous floor before the current trip; used to reverse when blocked.
	// [RU] lastFloor: предыдущий этаж до текущей поездки; используется для реверса при блокировке.
	int						lastFloor;
	// [EN] controlsDisabled: true while moving (HandleSingleGuiCommand ignores floor requests).
	// [RU] controlsDisabled: true во время движения (HandleSingleGuiCommand игнорирует запросы этажа).
	bool					controlsDisabled;
	// [EN] returnTime: delay in seconds before the elevator automatically returns to returnFloor (0 = disabled).
	// [RU] returnTime: задержка в секундах до автоматического возврата лифта на returnFloor (0 = отключено).
	float					returnTime;
	// [EN] returnFloor: floor number to return to after returnTime.
	// [RU] returnFloor: номер этажа для автовозврата через returnTime.
	int						returnFloor;
	// [EN] lastTouchTime: gameLocal.time (ms) of the last trigger touch; 2000 ms throttle.
	// [RU] lastTouchTime: gameLocal.time (мс) последнего касания триггера; пауза 2000 мс.
	int						lastTouchTime;

	/*
	====================
	[EN] GetDoor: finds entity by name, verifies it is an idDoor, and returns its move master if that master is also an idDoor; otherwise NULL.
	     @param name [EN] entity name of the door (NULL/empty returns NULL) [RU] имя сущности двери (NULL/пусто возвращает NULL).
	     @return [EN] pointer to the door's move master, or NULL [RU] указатель на move master двери или NULL.
	[RU] GetDoor: находит сущность по имени, проверяет, что это idDoor, и возвращает её move master, если он тоже idDoor; иначе NULL.
	====================
	*/
	class idDoor *			GetDoor( const char *name );
	/*
	====================
	[EN] Think: elevator state machine. INIT binds the inner door to this team (clearing its open/close sounds), sets floor doors' companion to inner door, starts Event_GotoFloor(pendingFloor), disables doors and updates GUI; WAITING_ON_DOORS waits until inner door is closed, then records lastFloor, sets currentFloor = pendingFloor, moves to its floor pos; always runs RunPhysics and Present.
	[RU] Think: автомат состояний лифта. INIT привязывает внутреннюю дверь к команде (очищая её звуки открытия/закрытия), назначает её компаньоном дверям этажей, запускает Event_GotoFloor(pendingFloor), выключает двери и обновляет GUI; WAITING_ON_DOORS ждёт закрытия внутренней двери, затем запоминает lastFloor, ставит currentFloor = pendingFloor и едет к позиции этажа; всегда выполняет RunPhysics и Present.
	====================
	*/
	void					Think( void );
	/*
	====================
	[EN] OpenInnerDoor: opens the inner door named by spawnarg "innerdoor" if found.
	[RU] OpenInnerDoor: открывает внутреннюю дверь из spawnarg "innerdoor", если она найдена.
	====================
	*/
	void					OpenInnerDoor( void );
	/*
	====================
	[EN] OpenFloorDoor: opens the door associated with the given floor entry, if any.
	     @param floor [EN] floor number whose door to open [RU] номер этажа, чью дверь открыть.
	[RU] OpenFloorDoor: открывает дверь, связанную с указанным этажом, если она есть.
	====================
	*/
	void					OpenFloorDoor( int floor );
	/*
	====================
	[EN] CloseAllDoors: calls Close() on the inner door and on every floor door in floorInfo.
	[RU] CloseAllDoors: вызывает Close() у внутренней двери и у каждой двери этажа из floorInfo.
	====================
	*/
	void					CloseAllDoors( void );
	/*
	====================
	[EN] DisableAllDoors: calls Enable(false) on the inner door and every floor door.
	[RU] DisableAllDoors: вызывает Enable(false) у внутренней двери и у каждой двери этажа.
	====================
	*/
	void					DisableAllDoors( void );
	/*
	====================
	[EN] EnableProperDoors: enables the inner door and the door of currentFloor (first matching floorInfo entry).
	[RU] EnableProperDoors: включает внутреннюю дверь и дверь текущего этажа currentFloor (первую подходящую запись floorInfo).
	====================
	*/
	void					EnableProperDoors( void );

	/*
	====================
	[EN] Event_TeamBlocked: if blockedEntity is this elevator, sends it back to lastFloor; if blockedEntity is an idDoor belonging to the same move team as the inner door, blocks the inner door and opens inner/current-floor doors.
	     @param blockedEntity [EN] elevator or door that was blocked [RU] лифт или дверь, которые заблокированы.
	     @param blockingEntity [EN] entity blocking it (unused in stock body) [RU] блокирующая сущность (в стоковом теле не используется).
	[RU] Event_TeamBlocked: если blockedEntity — этот лифт, отправляет его обратно на lastFloor; если blockedEntity — idDoor из той же команды движения, что и внутренняя дверь, блокирует внутреннюю дверь и открывает внутреннюю дверь и дверь текущего этажа.
	====================
	*/
	void					Event_TeamBlocked( idEntity *blockedEntity, idEntity *blockingEntity );
	/*
	====================
	[EN] Event_Activate: when spawnarg trigger is set and triggerFloor != currentFloor, calls Event_GotoFloor(triggerFloor); activator is unused.
	     @param activator [EN] activating entity (unused) [RU] активировавшая сущность (не используется).
	[RU] Event_Activate: при заданном spawnarg trigger и triggerFloor != currentFloor вызывает Event_GotoFloor(triggerFloor); activator не используется.
	====================
	*/
	void					Event_Activate( idEntity *activator );
	/*
	====================
	[EN] Event_PostFloorArrival: opens current floor and inner doors, updates GUI states, re-enables controls and, when returnTime > 0 and returnFloor != currentFloor, posts EV_GotoFloor(returnFloor) after returnTime seconds.
	[RU] Event_PostFloorArrival: открывает дверь текущего этажа и внутреннюю дверь, обновляет GUI-состояния, снова разрешает управление и при returnTime > 0 и returnFloor != currentFloor ставит EV_GotoFloor(returnFloor) через returnTime секунд.
	====================
	*/
	void					Event_PostFloorArrival();

};


/*
===============================================================================
[EN] Binary movers (original banner "Binary movers."): moverState_t and idMover_Binary below describe movers with exactly two resting positions (pos1 = rest, pos2 = activated), used by doors, plats and buttons.
[RU] Двоичные муверы (исходный баннер "Binary movers."): moverState_t и idMover_Binary ниже описывают муверы ровно с двумя положениями (pos1 — покой, pos2 — активировано), используются дверями, платформами и кнопками.
===============================================================================
*/
/*
===============================================================================

  Binary movers.

===============================================================================
*/

	/*
	====================
	[EN] moverState_t: states of a two-position (binary) mover:
	     MOVER_POS1 - at rest at pos1;
	     MOVER_POS2 - reached pos2 (activated);
	     MOVER_1TO2 - travelling from pos1 to pos2;
	     MOVER_2TO1 - travelling back from pos2 to pos1.
	[RU] moverState_t: состояния двухпозиционного (двоичного) мувера:
	     MOVER_POS1 — покой в pos1;
	     MOVER_POS2 — достигнута pos2 (активировано);
	     MOVER_1TO2 — движение из pos1 в pos2;
	     MOVER_2TO1 — возврат из pos2 в pos1.
	====================
	*/
typedef enum {
	MOVER_POS1,
	MOVER_POS2,
	MOVER_1TO2,
	MOVER_2TO1
} moverState_t;

/*
===============================================================================
[EN] idMover_Binary: base for doors, plats and other two-position movers. Pieces with the same spawnarg "team" form one move team: one moveMaster plus an activateChain of slaves, all moved in sync by MatchActivateTeam(). Each mover has pos1/pos2, a parametric physics object, timings (duration/accelTime/decelTime), wait-before-return, crush damage, GUI target list and optional buddy entities. Use_BinaryMover()/GotoPosition1/2 drive it; events handle activation, world blocking, portals, saving and snapshots.
[RU] idMover_Binary: база дверей, платформ и прочих двухпозиционных муверов. Части с одинаковым spawnarg "team" образуют одну команду движения: один moveMaster и цепочка activateChain ведомых, синхронно двигаемых MatchActivateTeam(). У каждого мувера есть pos1/pos2, параметрическая физика, тайминги (duration/accelTime/decelTime), ожидание перед возвратом, crush-урон, список GUI-целей и опциональные buddy-сущности. Движение ведут Use_BinaryMover()/GotoPosition1/2; события обрабатывают активацию, блокировку мира, порталы, сохранение и снапшоты.
===============================================================================
*/
class idMover_Binary : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idMover_Binary in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idMover_Binary в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idMover_Binary );

	/*
	====================
	[EN] idMover_Binary: constructor; zeroes endpoints, sets moverState = MOVER_POS1, moveMaster/activateChain = NULL, zeroes legacy sound fields, wait/damage/duration/accelTime/decelTime, activatedBy = this, stateStartTime = 0, team empty, enabled = false, move_thread = 0, updateStatus = 0, areaPortal = 0, blocked = false and enables network sync.
	[RU] idMover_Binary: конструктор; обнуляет конечные точки, ставит moverState = MOVER_POS1, moveMaster/activateChain = NULL, обнуляет устаревшие звуковые поля, wait/damage/duration/accelTime/decelTime, activatedBy = this, stateStartTime = 0, пустую team, enabled = false, move_thread = 0, updateStatus = 0, areaPortal = 0, blocked = false и включает сетевую синхронизацию.
	====================
	*/
							idMover_Binary();
	/*
	====================
	[EN] ~idMover_Binary: destructor; unlinks this mover from its team's activateChain, promoting the next slave to moveMaster when this was the master.
	[RU] ~idMover_Binary: деструктор; исключает мувер из activateChain команды, назначая следующего ведомого новым moveMaster, если удалялся мастер.
	====================
	*/
							~idMover_Binary();

	/*
	====================
	[EN] Spawn: resets move_thread/enabled/areaPortal/activateChain; reads wait, updateStatus, all "buddy*" spawnargs into buddies and "team"; finds the first spawned mover with that team as moveMaster (or this), joins its physics team; builds idPhysics_Parametric with copied clip model, MASK_SOLID, optional solid/nopush; sets refSound origin to team bounds center; resolves guiTarget*.
	[RU] Spawn: сбрасывает move_thread/enabled/areaPortal/activateChain; читает wait, updateStatus, все spawnargs "buddy*" в buddies и "team"; находит первую созданную мувер-сущность той же команды как moveMaster (или себя), присоединяется к её физической команде; строит idPhysics_Parametric с копией клип-модели, MASK_SOLID, опциями solid/nopush; ставит refSound.origin в центр границ команды; находит guiTarget*.
	====================
	*/
	void					Spawn( void );

	/*
	====================
	[EN] Save: writes pos1/pos2, moverState, moveMaster/activateChain, legacy sound fields, wait/damage/duration/accelTime/decelTime, activatedBy, stateStartTime, team, enabled, move_thread, updateStatus, buddies, physicsObj, areaPortal (+portal state), blocked and guiTargets.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает pos1/pos2, moverState, moveMaster/activateChain, устаревшие звуковые поля, wait/damage/duration/accelTime/decelTime, activatedBy, stateStartTime, team, enabled, move_thread, updateStatus, buddies, physicsObj, areaPortal (+состояние портала), blocked и guiTargets.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads all state written by Save(), restores physicsObj and portal state, clears and refills guiTargets.
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает всё состояние, записанное Save(), восстанавливает physicsObj и состояние портала, очищает и заново заполняет guiTargets.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] PreBind: converts local pos1/pos2 into world coordinates before the entity is bound to a master.
	[RU] PreBind: переводит локальные pos1/pos2 в мировые координаты перед привязкой сущности к мастеру.
	====================
	*/
	virtual void			PreBind( void );
	/*
	====================
	[EN] PostBind: converts world pos1/pos2 back into local coordinates of the new bind master.
	[RU] PostBind: переводит мировые pos1/pos2 обратно в локальные координаты нового мастера привязки.
	====================
	*/
	virtual void			PostBind( void );

	/*
	====================
	[EN] Enable: simply stores the enabled flag (whether the mover can be used/move).
	     @param b [EN] true to enable, false to disable [RU] true — включить, false — выключить.
	[RU] Enable: просто сохраняет флаг enabled (можно ли использовать/двигать мувер).
	====================
	*/
	void					Enable( bool b );
	/*
	====================
	[EN] InitSpeed: initialises endpoints and timings: pos1=mpos1, pos2=mpos2; accel/decel times snapped from seconds; duration = snapped(distance*1000/speed) ms (speed default 100, min 1 ms); sets moverState = MOVER_POS1, NONE physics extrapolation, origin pos1 and posts EV_Mover_InitGuiTargets.
	     @param mpos1 [EN] first (rest) position in local coordinates [RU] первая (покой) позиция в локальных координатах.
	     @param mpos2 [EN] second (activated) position in local coordinates [RU] вторая (активированная) позиция в локальных координатах.
	     @param mspeed [EN] movement speed in units/second (0 -> 100) [RU] скорость движения в юнитах/сек (0 -> 100).
	     @param maccelTime [EN] acceleration time in seconds [RU] время разгона в секундах.
	     @param mdecelTime [EN] deceleration time in seconds [RU] время торможения в секундах.
	[RU] InitSpeed: задаёт конечные точки и тайминги: pos1=mpos1, pos2=mpos2; времена разгона/торможения из секунд с привязкой к физкадрам; duration = snapped(расстояние*1000/скорость) мс (скорость по умолчанию 100, минимум 1 мс); ставит moverState = MOVER_POS1, NONE-экстраполяцию, origin pos1 и ставит EV_Mover_InitGuiTargets.
	====================
	*/
	void					InitSpeed( idVec3 &mpos1, idVec3 &mpos2, float mspeed, float maccelTime, float mdecelTime );
	/*
	====================
	[EN] InitTime: like InitSpeed but takes total move time mtime (seconds); timings are snapped to physics frames, duration at least 1 ms; sets pos1/pos2, moverState = MOVER_POS1, NONE extrapolation, origin pos1 and posts EV_Mover_InitGuiTargets.
	     @param mpos1 [EN] first (rest) position in local coordinates [RU] первая (покой) позиция в локальных координатах.
	     @param mpos2 [EN] second (activated) position in local coordinates [RU] вторая (активированная) позиция в локальных координатах.
	     @param mtime [EN] total move duration in seconds [RU] полная длительность хода в секундах.
	     @param maccelTime [EN] acceleration time in seconds [RU] время разгона в секундах.
	     @param mdecelTime [EN] deceleration time in seconds [RU] время торможения в секундах.
	[RU] InitTime: как InitSpeed, но берёт общее время хода mtime (секунды); времена выравниваются по физкадрам, duration минимум 1 мс; ставит pos1/pos2, moverState = MOVER_POS1, NONE-экстраполяцию, origin pos1 и ставит EV_Mover_InitGuiTargets.
	====================
	*/
	void					InitTime( idVec3 &mpos1, idVec3 &mpos2, float mtime, float maccelTime, float mdecelTime );
	/*
	====================
	[EN] GotoPosition1: moves the whole team to pos1 (closing). Only the master acts (slaves forward). No-op if already POS1/2TO1; from POS2 cancels the return timer and, unless "toggle", triggers EV_Mover_ReturnToPos1; from 1TO2 reverses mid-travel using physics end time.
	[RU] GotoPosition1: переводит всю команду в pos1 (закрытие). Действует только мастер (ведомые переадресуют). Ничего не делает в POS1/2TO1; из POS2 снимает таймер возврата и, если не "toggle", запускает EV_Mover_ReturnToPos1; из 1TO2 разворачивает на середине хода по времени физики.
	====================
	*/
	void					GotoPosition1( void );
	/*
	====================
	[EN] GotoPosition2: moves the team to pos2 (opening). Only the master acts. No-op in POS2/1TO2; from POS1 starts MOVER_1TO2 and opens the area portal; from 2TO1 reverses mid-travel using physics end time.
	[RU] GotoPosition2: переводит команду в pos2 (открытие). Действует только мастер. Ничего не делает в POS2/1TO2; из POS1 запускает MOVER_1TO2 и открывает area portal; из 2TO1 разворачивает на середине хода по времени физики.
	====================
	*/
	void					GotoPosition2( void );
	/*
	====================
	[EN] Use_BinaryMover: main "use" entry (touches/activations). Only the master acts, ignores disabled movers, remembers activator in activatedBy; POS1 starts 1TO2 (gameLocal.time + USERCMD_MSEC), opens portal and updates GUI; POS2 with wait == -1 stays open, else schedules EV_Mover_ReturnToPos1 (immediately for toggle, after wait seconds otherwise); 2TO1/1TO2 reverse via GotoPosition2/1.
	     @param activator [EN] entity that used the mover (stored in activatedBy and passed to targets later) [RU] сущность, использовавшая мувер (сохраняется в activatedBy и позже передаётся целям).
	[RU] Use_BinaryMover: основная точка «использования» (касания/активации). Действует только мастер, игнорирует выключенные муверы, запоминает activator в activatedBy; из POS1 запускает 1TO2 (gameLocal.time + USERCMD_MSEC), открывает портал и обновляет GUI; из POS2 при wait == -1 остаётся открытым, иначе планирует EV_Mover_ReturnToPos1 (сразу при toggle, иначе через wait секунд); из 2TO1/1TO2 разворачивает через GotoPosition2/1.
	====================
	*/
	void					Use_BinaryMover( idEntity *activator );
	/*
	====================
	[EN] SetGuiStates: writes state to the "movestate" GUI string on this mover and every member of its activateChain that has guiTargets.
	     @param state [EN] movestate string to set [RU] строка movestate для установки.
	[RU] SetGuiStates: пишет state в строку GUI "movestate" у этого мувера и каждого члена activateChain, имеющего guiTargets.
	====================
	*/
	void					SetGuiStates( const char *state );
	/*
	====================
	[EN] UpdateBuddies: when updateStatus == 2, for every entity name in buddies sets SHADERPARM_MODE = val and calls UpdateVisuals().
	     @param val [EN] shader parameter mode value (0 or 1 from arrival processing) [RU] значение режима параметра шейдера (0 или 1 при прибытии).
	[RU] UpdateBuddies: при updateStatus == 2 каждой сущности с именем из buddies ставит SHADERPARM_MODE = val и вызывает UpdateVisuals().
	====================
	*/
	void					UpdateBuddies( int val );
	/*
	====================
	[EN] GetActivateChain: returns the next mover in the team's activate chain (NULL at end).
	     @return [EN] next team member pointer or NULL [RU] указатель на следующего члена команды или NULL.
	[RU] GetActivateChain: возвращает следующий мувер в цепочке активации команды (NULL в конце).
	====================
	*/
	idMover_Binary *		GetActivateChain( void ) const { return activateChain; }
	/*
	====================
	[EN] GetMoveMaster: returns the master mover controlling this team (may be this).
	     @return [EN] team master pointer [RU] указатель на мастера команды.
	[RU] GetMoveMaster: возвращает мастер-мувер, управляющий этой командой (может быть this).
	====================
	*/
	idMover_Binary *		GetMoveMaster( void ) const { return moveMaster; }
	/*
	====================
	[EN] BindTeam: binds every mover in the activateChain to bindTo via Bind(bindTo, true).
	     @param bindTo [EN] entity to bind all team members to [RU] сущность, к которой привязать всех членов команды.
	[RU] BindTeam: привязывает каждый мувер из activateChain к bindTo через Bind(bindTo, true).
	====================
	*/
	void					BindTeam( idEntity *bindTo );
	/*
	====================
	[EN] SetBlocked: sets blocked = b on all team members; when b is true also activates every entity named by "triggerBlocked*" spawnargs with the team activator.
	     @param b [EN] true when team became blocked [RU] true, когда команда заблокирована.
	[RU] SetBlocked: ставит blocked = b всем членам команды; при b == true также активирует все сущности из spawnargs "triggerBlocked*" с активатором команды.
	====================
	*/
	void					SetBlocked( bool b );
	/*
	====================
	[EN] IsBlocked: returns the blocked flag of this mover.
	     @return [EN] true if the mover is blocked [RU] true, если мувер заблокирован.
	[RU] IsBlocked: возвращает флаг blocked этого мувера.
	====================
	*/
	bool					IsBlocked( void );
	/*
	====================
	[EN] GetActivator: resolves activatedBy to the entity that last used the mover (or NULL).
	     @return [EN] last activator entity or NULL [RU] последняя активировавшая сущность или NULL.
	[RU] GetActivator: возвращает сущность из activatedBy, последней использовавшей мувер (или NULL).
	====================
	*/
	idEntity *				GetActivator( void ) const;

	/*
	====================
	[EN] WriteToSnapshot: writes physicsObj, moverState (3 bits) and bind state to a snapshot delta.
	     @param msg [EN] snapshot message being written [RU] сообщение снапшота для записи.
	[RU] WriteToSnapshot: пишет physicsObj, moverState (3 бита) и состояние привязки в дельту снапшота.
	====================
	*/
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads the snapshot; if changed, updates mover sound when moverState changed and calls UpdateVisuals().
	     @param msg [EN] snapshot message being read [RU] сообщение снапшота для чтения.
	[RU] ReadFromSnapshot: читает снапшот; при изменениях обновляет звук мувера при смене moverState и вызывает UpdateVisuals().
	====================
	*/
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );

	/*
	====================
	[EN] SetPortalState: asserts areaPortal and sets its portal state to PS_BLOCK_NONE (open) or PS_BLOCK_ALL (closed).
	     @param open [EN] true to open, false to close the portal [RU] true — открыть, false — закрыть портал.
	[RU] SetPortalState: проверяет areaPortal и ставит состояние портала PS_BLOCK_NONE (открыт) или PS_BLOCK_ALL (закрыт).
	====================
	*/
	void					SetPortalState( bool open );

protected:
	// [EN] pos1: first/rest endpoint local position (game units); converted to world in PreBind and back in PostBind.
	// [RU] pos1: локальная позиция первой/покой точки (игровые единицы); переводится в мир в PreBind и обратно в PostBind.
	idVec3					pos1;
	// [EN] pos2: second/activated endpoint local position; converted similarly.
	// [RU] pos2: локальная позиция второй/активированной точки; переводится аналогично.
	idVec3					pos2;
	// [EN] moverState: current binary mover state (POS1/POS2/1TO2/2TO1).
	// [RU] moverState: текущее состояние двоичного мувера (POS1/POS2/1TO2/2TO1).
	moverState_t			moverState;
	// [EN] moveMaster: pointer to the team master mover (this when this is the master).
	// [RU] moveMaster: указатель на мастер-мувер команды (this, если это мастер).
	idMover_Binary *		moveMaster;
	// [EN] activateChain: singly linked list of other team movers (next slave, NULL at end).
	// [RU] activateChain: односвязный список остальных муверов команды (следующий ведомый, NULL в конце).
	idMover_Binary *		activateChain;
	// [EN] soundPos1: legacy saved/restored integer sound field, not referenced by stock movement code (original quirk).
	// [RU] soundPos1: устаревшее сохраняемое целое поле звука, в стоковом коде движения не используется (особенность оригинала).
	int						soundPos1;
	// [EN] sound1to2: legacy saved/restored integer sound field, unused by stock movement code (original quirk).
	// [RU] sound1to2: устаревшее сохраняемое целое поле звука, не используется стоковым кодом движения (особенность оригинала).
	int						sound1to2;
	// [EN] sound2to1: legacy saved/restored integer sound field, unused by stock movement code (original quirk).
	// [RU] sound2to1: устаревшее сохраняемое целое поле звука, не используется стоковым кодом движения (особенность оригинала).
	int						sound2to1;
	// [EN] soundPos2: legacy saved/restored integer sound field, unused by stock movement code (original quirk).
	// [RU] soundPos2: устаревшее сохраняемое целое поле звука, не используется стоковым кодом движения (особенность оригинала).
	int						soundPos2;
	// [EN] soundLoop: legacy saved/restored integer sound field, unused by stock movement code (original quirk).
	// [RU] soundLoop: устаревшее сохраняемое целое поле звука, не используется стоковым кодом движения (особенность оригинала).
	int						soundLoop;
	// [EN] wait: seconds to stay at pos2 before auto-returning to pos1 (-1 = never return).
	// [RU] wait: секунды ожидания в pos2 до автовозврата в pos1 (-1 = никогда не возвращаться).
	float					wait;
	// [EN] damage: crush damage amount applied to blocking entities (float).
	// [RU] damage: величина crush-урона блокирующим сущностям (float).
	float					damage;
	// [EN] duration: travel time between pos1 and pos2 in milliseconds.
	// [RU] duration: время хода между pos1 и pos2 в миллисекундах.
	int						duration;
	// [EN] accelTime: acceleration portion of duration in milliseconds.
	// [RU] accelTime: часть duration на разгон в миллисекундах.
	int						accelTime;
	// [EN] decelTime: deceleration portion of duration in milliseconds.
	// [RU] decelTime: часть duration на торможение в миллисекундах.
	int						decelTime;
	// [EN] activatedBy: safe pointer to the entity that activated/used the mover (passed to targets on arrival); constructor sets it to this.
	// [RU] activatedBy: безопасный указатель на активировавшую/использовавшую мувер сущность (передаётся целям при прибытии); конструктор ставит this.
	idEntityPtr<idEntity>	activatedBy;
	// [EN] stateStartTime: gameLocal.time (ms) when the current moverState was entered.
	// [RU] stateStartTime: gameLocal.time (мс) входа в текущее moverState.
	int						stateStartTime;
	// [EN] team: team name (spawnarg "team"); movers sharing it move together under one master.
	// [RU] team: имя команды (spawnarg "team"); муверы с одинаковым именем движутся вместе под одним мастером.
	idStr					team;
	// [EN] enabled: whether the mover accepts use/activation and will auto-return.
	// [RU] enabled: принимает ли мувер использование/активацию и будет ли автовозврат.
	bool					enabled;
	// [EN] move_thread: idThread number waiting for the current 1TO2/2TO1 move (0 = none).
	// [RU] move_thread: номер idThread, ожидающего текущего хода 1TO2/2TO1 (0 = нет).
	int						move_thread;
	// [EN] updateStatus: spawnarg updateStatus; original trailing note says "1 = lock behaviour, 2 = open close status", and stock code only checks == 2 to call UpdateBuddies().
	// [RU] updateStatus: spawnarg updateStatus; исходный комментарий "1 = lock behaviour, 2 = open close status", а стоковый код проверяет только == 2 для вызова UpdateBuddies().
	int						updateStatus;		// 1 = lock behaviour, 2 = open close status
	// [EN] buddies: entity names from "buddy*" spawnargs whose SHADERPARM_MODE is updated when the mover arrives.
	// [RU] buddies: имена сущностей из spawnargs "buddy*", у которых обновляется SHADERPARM_MODE при прибытии мувера.
	idStrList				buddies;
	// [EN] physicsObj: parametric physics object (linear/angular extrapolation) owned by this binary mover.
	// [RU] physicsObj: параметрический физический объект (линейная/угловая экстраполяция), принадлежащий двоичному муверу.
	idPhysics_Parametric	physicsObj;
	// [EN] areaPortal: handle of the associated render-world area portal, or 0 if none (original trailing note: 0 = no portal).
	// [RU] areaPortal: хэндл связанного area portal в мире рендера или 0, если его нет (исходный комментарий: 0 = no portal).
	qhandle_t				areaPortal;			// 0 = no portal
	// [EN] blocked: true while the team is obstructed; cleared on arrival or by SetBlocked(false).
	// [RU] blocked: true, пока команда заблокирована; сбрасывается при прибытии или SetBlocked(false).
	bool					blocked;
	// [EN] guiTargets: safe pointers to GUI target entities whose GUIs get "movestate" updates.
	// [RU] guiTargets: безопасные указатели на GUI-цели, чьи GUI получают обновления "movestate".
	idList< idEntityPtr<idEntity> >	guiTargets;

	/*
	====================
	[EN] MatchActivateTeam: calls SetMoverState(newstate, time) on this mover and every slave in activateChain so all parts move together.
	     @param newstate [EN] new moverState_t for the whole team [RU] новое moverState_t для всей команды.
	     @param time [EN] start time in gameLocal.time milliseconds [RU] время старта в миллисекундах gameLocal.time.
	[RU] MatchActivateTeam: вызывает SetMoverState(newstate, time) у этого мувера и каждого ведомого в activateChain, чтобы все части двигались синхронно.
	====================
	*/
	void					MatchActivateTeam( moverState_t newstate, int time );
	/*
	====================
	[EN] JoinActivateTeam: inserts this mover at the head of master's activateChain.
	     @param master [EN] team master to join [RU] мастер команды, к которой присоединиться.
	[RU] JoinActivateTeam: вставляет этот мувер в начало activateChain мастера.
	====================
	*/
	void					JoinActivateTeam( idMover_Binary *master );

	/*
	====================
	[EN] UpdateMoverSound: for the team master only, plays snd_open on MOVER_1TO2 and snd_close on MOVER_2TO1 (no sound for POS1/POS2).
	     @param state [EN] new mover state [RU] новое состояние мувера.
	[RU] UpdateMoverSound: только для мастера команды проигрывает snd_open при MOVER_1TO2 и snd_close при MOVER_2TO1 (для POS1/POS2 звука нет).
	====================
	*/
	void					UpdateMoverSound( moverState_t state );
	/*
	====================
	[EN] SetMoverState: assigns moverState, clears move_thread, plays state sound, records stateStartTime = time, signals SIG_MOVER_* and sets physics linear extrapolation/interpolation between pos1/pos2 using duration, accelTime and decelTime.
	     @param newstate [EN] state to enter [RU] состояние для перехода.
	     @param time [EN] start timestamp in milliseconds (gameLocal.time) [RU] время старта в миллисекундах (gameLocal.time).
	[RU] SetMoverState: назначает moverState, сбрасывает move_thread, проигрывает звук состояния, записывает stateStartTime = time, шлёт сигнал SIG_MOVER_* и задаёт линейную экстраполяцию/интерполяцию физики между pos1/pos2 по duration, accelTime и decelTime.
	====================
	*/
	void					SetMoverState( moverState_t newstate, int time );
	/*
	====================
	[EN] GetMoverState: returns the current binary mover state.
	     @return [EN] current moverState_t [RU] текущее moverState_t.
	[RU] GetMoverState: возвращает текущее состояние двоичного мувера.
	====================
	*/
	moverState_t			GetMoverState( void ) const { return moverState; }
	/*
	====================
	[EN] FindGuiTargets: resolves "guiTarget" spawnargs into guiTargets using gameLocal.GetTargets().
	[RU] FindGuiTargets: заполняет guiTargets из spawnargs "guiTarget" через gameLocal.GetTargets().
	====================
	*/
	void					FindGuiTargets( void );
	/*
	====================
	[EN] SetGuiState: writes key=val to every GUI of every guiTarget entity, fires StateChanged(time, true) and UpdateVisuals().
	     @param key [EN] GUI state key [RU] ключ состояния GUI.
	     @param val [EN] GUI state value [RU] значение состояния GUI.
	[RU] SetGuiState: пишет key=val во все GUI каждой guiTarget-сущности, вызывает StateChanged(time, true) и UpdateVisuals().
	====================
	*/
	void					SetGuiState( const char *key, const char *val ) const;

	/*
	====================
	[EN] Event_SetCallback: if moverState is 1TO2 or 2TO1, records CurrentThreadNum() in move_thread and returns true to the script via idThread::ReturnInt, else returns false.
	[RU] Event_SetCallback: если moverState равен 1TO2 или 2TO1, записывает CurrentThreadNum() в move_thread и возвращает true скрипту через idThread::ReturnInt, иначе false.
	====================
	*/
	void					Event_SetCallback( void );
	/*
	====================
	[EN] Event_ReturnToPos1: starts the team moving back to pos1 (MatchActivateTeam(MOVER_2TO1, gameLocal.time)).
	[RU] Event_ReturnToPos1: запускает возврат команды в pos1 (MatchActivateTeam(MOVER_2TO1, gameLocal.time)).
	====================
	*/
	void					Event_ReturnToPos1( void );
	/*
	====================
	[EN] Event_Use_BinaryMover: event wrapper calling Use_BinaryMover(activator).
	     @param activator [EN] entity using the mover [RU] сущность, использующая мувер.
	[RU] Event_Use_BinaryMover: обёртка события, вызывающая Use_BinaryMover(activator).
	====================
	*/
	void					Event_Use_BinaryMover( idEntity *activator );
	/*
	====================
	[EN] Event_Reached_BinaryMover: arrival handler. On 1TO2: wakes waiting thread, master plays snd_opened, sets MOVER_POS2, updates GUI, UpdateBuddies(1), schedules EV_Mover_ReturnToPos1 after wait seconds if enabled/wait >= 0/not toggle, activates targets with team activator, clears blocked. On 2TO1: wakes thread, sets MOVER_POS1, GUI, UpdateBuddies(0), master closes portal, schedules EV_Activate after wait if continuous, clears blocked; other states raise an error.
	[RU] Event_Reached_BinaryMover: обработчик прибытия. При 1TO2: будит ожидающий поток, мастер играет snd_opened, ставит MOVER_POS2, обновляет GUI, UpdateBuddies(1), планирует EV_Mover_ReturnToPos1 через wait секунд при enabled/wait >= 0/не toggle, активирует цели с активатором команды, сбрасывает blocked. При 2TO1: будит поток, ставит MOVER_POS1, GUI, UpdateBuddies(0), мастер закрывает портал, планирует EV_Activate через wait при continuous, сбрасывает blocked; иные состояния дают ошибку.
	====================
	*/
	void					Event_Reached_BinaryMover( void );
	/*
	====================
	[EN] Event_MatchActivateTeam: event wrapper calling MatchActivateTeam(newstate, time).
	     @param newstate [EN] state to apply to all team movers [RU] состояние для всех муверов команды.
	     @param time [EN] start time in milliseconds [RU] время старта в миллисекундах.
	[RU] Event_MatchActivateTeam: обёртка события, вызывающая MatchActivateTeam(newstate, time).
	====================
	*/
	void					Event_MatchActivateTeam( moverState_t newstate, int time );
	/*
	====================
	[EN] Event_Enable: EV_Mover_Enable handler. Original behavior/quirk: it loops the team and calls Enable(false) on every member (same as Event_Disable), i.e. stock code does not actually enable the team.
	[RU] Event_Enable: обработчик EV_Mover_Enable. Особенность оригинала: цикл по команде вызывает Enable(false) у всех членов (так же, как Event_Disable), т.е. стоковый код фактически не включает команду.
	====================
	*/
	void					Event_Enable( void );
	/*
	====================
	[EN] Event_Disable: EV_Mover_Disable handler; loops the team and calls Enable(false) on every member.
	[RU] Event_Disable: обработчик EV_Mover_Disable; проходит по команде и вызывает Enable(false) у всех членов.
	====================
	*/
	void					Event_Disable( void );
	/*
	====================
	[EN] Event_OpenPortal: for every mover in the master's chain with areaPortal set, opens its portal.
	[RU] Event_OpenPortal: каждому муверу в цепочке мастера с заданным areaPortal открывает портал.
	====================
	*/
	void					Event_OpenPortal( void );
	/*
	====================
	[EN] Event_ClosePortal: for every visible mover in the master's chain with areaPortal set, closes its portal.
	[RU] Event_ClosePortal: каждому видимому муверу в цепочке мастера с заданным areaPortal закрывает портал.
	====================
	*/
	void					Event_ClosePortal( void );
	/*
	====================
	[EN] Event_FindGuiTargets: event wrapper calling FindGuiTargets().
	[RU] Event_FindGuiTargets: обёртка события, вызывающая FindGuiTargets().
	====================
	*/
	void					Event_FindGuiTargets( void );
	/*
	====================
	[EN] Event_InitGuiTargets: when guiTargets is non-empty, sets "movestate" GUI string to guiBinaryMoverStates[MOVER_POS1].
	[RU] Event_InitGuiTargets: при непустом guiTargets ставит строку GUI "movestate" в guiBinaryMoverStates[MOVER_POS1].
	====================
	*/
	void					Event_InitGuiTargets( void );

	/*
	====================
	[EN] GetMovedir: maps -1 to +Z (up), -2 to -Z (down) and any other value to the forward vector of yaw angle dir in degrees.
	     @param dir [EN] special -1/-2 or yaw angle in degrees [RU] спецзначение -1/-2 или угол рыскания в градусах.
	     @param movedir [EN] output direction vector [RU] выходной вектор направления.
	[RU] GetMovedir: отображает -1 в +Z (вверх), -2 в -Z (вниз), а любое другое значение — в вектор вперёд для угла рыскания dir в градусах.
	====================
	*/
	static void				GetMovedir( float dir, idVec3 &movedir );
};

/*
===============================================================================
[EN] idDoor: two-position door on idMover_Binary. Spawn computes the travel direction/distance (movedir or angle, lip) and a door trigger volume spanning all team parts; touching/shooting/activating the trigger (or targets) opens the door. Supports locking (spawnarg locked, snd_locked sounds, syncLock interlock), crushes (crusher flag, damage), buddy shader mode, optional companion doors, spectator teleports through closed doors, AAS area state and area portals. Doors sharing a team move together.
[RU] idDoor: двухпозиционная дверь на idMover_Binary. Spawn вычисляет направление/дистанцию хода (movedir или angle, lip) и объём триггера, охватывающий все части команды; касание/выстрел/активация триггера (или цели) открывают дверь. Поддерживает замки (spawnarg locked, звуки snd_locked, взаимоблокировку syncLock), расплющивание (флаг crusher, damage), shader-режим buddy, парные двери companion, телепорт наблюдателей через закрытую дверь, состояние AAS-области и area-порталы. Двери одной команды движутся синхронно.
===============================================================================
*/
class idDoor : public idMover_Binary {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idDoor in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idDoor в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idDoor );

	/*
	====================
	[EN] idDoor: constructor; triggersize = 1, crusher/noTouch/aas_area_closed = false, clears buddyStr, trigger/sndTrigger = NULL, nextSndTriggerTime = 0, localTriggerOrigin zero, localTriggerAxis identity, requires/syncLock empty, removeItem = 0, companionDoor = NULL, normalAxisIndex = 0.
	[RU] idDoor: конструктор; triggersize = 1, crusher/noTouch/aas_area_closed = false, очищает buddyStr, trigger/sndTrigger = NULL, nextSndTriggerTime = 0, localTriggerOrigin в ноль, localTriggerAxis единичная, requires/syncLock пусты, removeItem = 0, companionDoor = NULL, normalAxisIndex = 0.
	====================
	*/
							idDoor( void );
	/*
	====================
	[EN] ~idDoor: destructor; deletes the owned trigger and sndTrigger clip models.
	[RU] ~idDoor: деструктор; удаляет принадлежащие клип-модели trigger и sndTrigger.
	====================
	*/
							~idDoor( void );

	/*
	====================
	[EN] Spawn: computes movement direction (movedir or angle yaw), speed/wait/lip/damage/triggersize/crusher/start_open/no_touch/syncLock/buddy/requires/removeItem; calculates pos1 (origin) and pos2 (origin + (|movedir|*size - lip)*movedir); InitTime or InitSpeed; schedules start_open/trigger/sound-trigger spawn; finds areaPortal; closes portal unless start_open; applies "locked"; handles "continuous"; disables sound occlusion; resets companionDoor/enabled/blocked.
	[RU] Spawn: вычисляет направление хода (movedir или yaw angle), speed/wait/lip/damage/triggersize/crusher/start_open/no_touch/syncLock/buddy/requires/removeItem; считает pos1 (origin) и pos2 (origin + (|movedir|*size - lip)*movedir); InitTime или InitSpeed; планирует start_open/спавн триггеров; ищет areaPortal; закрывает портал если не start_open; применяет "locked"; обрабатывает "continuous"; отключает окклюзию звука; сбрасывает companionDoor/enabled/blocked.
	====================
	*/
	void					Spawn( void );

	/*
	====================
	[EN] Save: writes triggersize, crusher, noTouch, aas_area_closed, buddyStr, nextSndTriggerTime, local trigger pose, requires, removeItem, syncLock, normalAxisIndex, trigger/sndTrigger clip models and companionDoor.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает triggersize, crusher, noTouch, aas_area_closed, buddyStr, nextSndTriggerTime, локальную позу триггера, requires, removeItem, syncLock, normalAxisIndex, клип-модели trigger/sndTrigger и companionDoor.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads the saved door state, re-applies AAS area state and restores trigger clip models/companion door.
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает сохранённое состояние двери, заново применяет AAS-состояние области и восстанавливает клип-модели триггеров/companion-дверь.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Think: calls idMover_Binary::Think(); while TH_PHYSICS is active it updates the world poses of trigger and sndTrigger relative to the master entity's origin/axis.
	[RU] Think: вызывает idMover_Binary::Think(); пока активен TH_PHYSICS, обновляет мировые позы trigger и sndTrigger относительно origin/axis мастера.
	====================
	*/
	virtual void			Think( void );
	/*
	====================
	[EN] PreBind: calls idMover_Binary::PreBind() (converts endpoints to world space).
	[RU] PreBind: вызывает idMover_Binary::PreBind() (переводит конечные точки в мировые координаты).
	====================
	*/
	virtual void			PreBind( void );
	/*
	====================
	[EN] PostBind: calls idMover_Binary::PostBind() and recomputes local trigger pose from trigger (or sndTrigger if trigger is NULL).
	[RU] PostBind: вызывает idMover_Binary::PostBind() и пересчитывает локальную позу триггера по trigger (или sndTrigger, если trigger == NULL).
	====================
	*/
	virtual void			PostBind( void );
	/*
	====================
	[EN] Hide: hides the whole door team (and companions), disables triggers, opens portals and clears AAS area state and physics clip models.
	[RU] Hide: прячет всю команду двери (и companion-двери), выключает триггеры, открывает порталы, сбрасывает AAS-состояние области и отключает клип-модели физики.
	====================
	*/
	virtual void			Hide( void );
	/*
	====================
	[EN] Show: shows the team and companions again, re-enables triggers and clip models, restores portal/AAS states.
	[RU] Show: снова показывает команду и companion-двери, включает триггеры и клип-модели, восстанавливает состояния портала/AAS.
	====================
	*/
	virtual void			Show( void );

	/*
	====================
	[EN] IsOpen: returns true when moverState != MOVER_POS1 (door is open or opening/closing away from rest).
	     @return [EN] true if door is not at pos1 [RU] true, если дверь не в pos1.
	[RU] IsOpen: возвращает true, когда moverState != MOVER_POS1 (дверь открыта или движется не в покой).
	====================
	*/
	bool					IsOpen( void );
	/*
	====================
	[EN] IsNoTouch: returns the noTouch flag (door cannot be opened by walking into it).
	     @return [EN] true if touch opening is disabled [RU] true, если открытие касанием отключено.
	[RU] IsNoTouch: возвращает флаг noTouch (дверь нельзя открыть касанием).
	====================
	*/
	bool					IsNoTouch( void );
	/*
	====================
	[EN] IsLocked: returns spawnarg "locked" value (0 = unlocked, non-zero = locked; value 2 has special unlock-once behavior in Event_Activate).
	     @return [EN] spawnarg locked integer value [RU] целое значение spawnarg locked.
	[RU] IsLocked: возвращает значение spawnarg "locked" (0 = открыто, ненулевое = заперто; значение 2 имеет особое поведение разовой разблокировки в Event_Activate).
	====================
	*/
	int						IsLocked( void );
	/*
	====================
	[EN] Lock: sets "locked" = f on every door of the team, spawns sound trigger for locked sounds, plays snd_unlocked when unlocking previously locked master, updates AAS area state, and closes the door when f is non-zero.
	     @param f [EN] new locked value (0 = unlock, non-zero = lock) [RU] новое значение locked (0 = отпереть, ненулевое = запереть).
	[RU] Lock: ставит "locked" = f каждой двери команды, создаёт звуковой триггер для snd_locked, играет snd_unlocked при снятии замка с ранее запертой двери-мастера, обновляет AAS-состояние и закрывает дверь при ненулевом f.
	====================
	*/
	void					Lock( int f );
	/*
	====================
	[EN] Use: if RequirementMet(activator, requires, removeItem) and syncLock door is not open, activates targets with activator and calls Use_BinaryMover(activator).
	     @param other [EN] entity that touched/used the door (unused in stock body) [RU] сущность, коснувшаяся/использовавшая дверь (в стоковом теле не используется).
	     @param activator [EN] activator passed to targets and the binary mover [RU] активатор, передаваемый целям и двоичному муверу.
	[RU] Use: если RequirementMet(activator, requires, removeItem) и дверь syncLock не открыта, активирует цели с activator и вызывает Use_BinaryMover(activator).
	====================
	*/
	void					Use( idEntity *other, idEntity *activator );
	/*
	====================
	[EN] Close: starts closing the door via GotoPosition1().
	[RU] Close: запускает закрытие двери через GotoPosition1().
	====================
	*/
	void					Close( void );
	/*
	====================
	[EN] Open: starts opening the door via GotoPosition2().
	[RU] Open: запускает открытие двери через GotoPosition2().
	====================
	*/
	void					Open( void );
	/*
	====================
	[EN] SetCompanion: links this door to a companion door so blocking/hiding/showing propagate between them.
	     @param door [EN] companion door (may be NULL) [RU] companion-дверь (может быть NULL).
	[RU] SetCompanion: связывает дверь с companion-дверью, чтобы блокировка/скрытие/показ распространялись между ними.
	====================
	*/
	void					SetCompanion( idDoor *door );

private:
	// [EN] triggersize: expansion/thickness in game units used when computing the door trigger bounds (default 120).
	// [RU] triggersize: расширение/толщина в игровых единицах для расчёта границ триггера двери (по умолчанию 120).
	float					triggersize;
	// [EN] crusher: when true a blocked door does not reverse and keeps crushing/damaging blockers.
	// [RU] crusher: при true заблокированная дверь не разворачивается и продолжает давить/урон блокирующим.
	bool					crusher;
	// [EN] noTouch: true disables touch activation through trigger; door must be opened by activation/shooting/other targets.
	// [RU] noTouch: true отключает открытие касанием триггера; дверь открывается активацией/выстрелом/другими целями.
	bool					noTouch;
	// [EN] aas_area_closed: cached closed state passed to gameLocal.SetAASAreaState() for navigation/AI.
	// [RU] aas_area_closed: кэшированное состояние закрытости, передаваемое в gameLocal.SetAASAreaState() для навигации/ИИ.
	bool					aas_area_closed;
	// [EN] buddyStr: name of a buddy entity (spawnarg "buddy") whose SHADERPARM_MODE is set to 1 when a locked door is activated.
	// [RU] buddyStr: имя buddy-сущности (spawnarg "buddy"), которой ставится SHADERPARM_MODE = 1 при активации запертой двери.
	idStr					buddyStr;
	// [EN] trigger: owned clip model with CONTENTS_TRIGGER spanning all door parts; detects touches/spectator teleports.
	// [RU] trigger: принадлежащая двери клип-модель с CONTENTS_TRIGGER, охватывающая все части двери; ловит касания/телепорт наблюдателей.
	idClipModel *			trigger;
	// [EN] sndTrigger: owned smaller trigger used only to play "snd_locked" when a player touches a locked door (throttled by nextSndTriggerTime).
	// [RU] sndTrigger: принадлежащий двери меньший триггер только для звука "snd_locked" при касании запертой двери игроком (ограничен nextSndTriggerTime).
	idClipModel *			sndTrigger;
	// [EN] nextSndTriggerTime: gameLocal.time (ms) before which the locked sound cannot play again; set to time + 10000.
	// [RU] nextSndTriggerTime: gameLocal.time (мс), до которого звук замка не повторяется; ставится time + 10000.
	int						nextSndTriggerTime;
	// [EN] localTriggerOrigin: trigger origin (game units) expressed in the move master's local coordinate system.
	// [RU] localTriggerOrigin: origin триггера (игровые единицы) в локальной системе координат мастера движения.
	idVec3					localTriggerOrigin;
	// [EN] localTriggerAxis: trigger orientation matrix in the move master's local coordinate system.
	// [RU] localTriggerAxis: матрица ориентации триггера в локальной системе координат мастера движения.
	idMat3					localTriggerAxis;
	// [EN] requires: inventory requirement description checked by RequirementMet() before the door can be used.
	// [RU] requires: описание требуемого инвентаря для RequirementMet() перед использованием двери.
	idStr					requires;
	// [EN] removeItem: flag/count passed to RequirementMet() indicating whether required items are removed.
	// [RU] removeItem: флаг/количество для RequirementMet(), удалять ли требуемые предметы.
	int						removeItem;
	// [EN] syncLock: name of another door that must be closed (not IsOpen()) before this door can move.
	// [RU] syncLock: имя другой двери, которая должна быть закрыта (не IsOpen()) до движения этой двери.
	idStr					syncLock;
	// [EN] normalAxisIndex: index (0..2) of the thinnest/expanded bounds axis, used for door trigger and spectator teleport; original trailing note: door faces X or Y for spectator teleports.
	// [RU] normalAxisIndex: индекс (0..2) самой тонкой/расширенной оси границ для триггера двери и телепорта наблюдателя; исходный комментарий: door faces X or Y for spectator teleports.
	int						normalAxisIndex;		// door faces X or Y for spectator teleports
	// [EN] companionDoor: companion idDoor linked via SetCompanion (NULL if none); block/hide/show propagate to it.
	// [RU] companionDoor: парная idDoor из SetCompanion (NULL, если нет); к ней передаются блокировка/скрытие/показ.
	idDoor *				companionDoor;

	/*
	====================
	[EN] SetAASAreaState: stores aas_area_closed and calls gameLocal.SetAASAreaState on the door bounds with CLUSTERPORTAL|OBSTACLE flags.
	     @param closed [EN] true to mark the area closed/obstacle, false to clear [RU] true — пометить область закрытой/препятствием, false — снять.
	[RU] SetAASAreaState: сохраняет aas_area_closed и вызывает gameLocal.SetAASAreaState по границам двери с флагами CLUSTERPORTAL|OBSTACLE.
	====================
	*/
	void					SetAASAreaState( bool closed );

	/*
	====================
	[EN] GetLocalTriggerPosition: computes localTriggerOrigin/localTriggerAxis of the given trigger clip model relative to the master entity's current pose.
	     @param trigger [EN] clip model whose local pose is stored (may be NULL) [RU] клип-модель, чья локальная поза сохраняется (может быть NULL).
	[RU] GetLocalTriggerPosition: вычисляет localTriggerOrigin/localTriggerAxis указанной клип-модели триггера относительно текущей позы мастера.
	====================
	*/
	void					GetLocalTriggerPosition( const idClipModel *trigger );
	/*
	====================
	[EN] CalcTriggerBounds: unions physics bounds of all door parts in the team, marks team parts shootable, finds the thinnest axis (stored in normalAxisIndex), expands bounds by size along it and converts to local origin.
	     @param size [EN] expansion in game units [RU] расширение в игровых единицах.
	     @param bounds [EN] output local trigger bounds [RU] выходные локальные границы триггера.
	[RU] CalcTriggerBounds: объединяет физические границы всех дверей команды, помечает их доступными для выстрелов, находит самую тонкую ось (в normalAxisIndex), расширяет границы на size по ней и переводит в локальный origin.
	====================
	*/
	void					CalcTriggerBounds( float size, idBounds &bounds );

	/*
	====================
	[EN] Event_Reached_BinaryMover: activates entities listed in "triggerClosed*" when arriving at pos1 (2TO1) or "triggerOpened*" when arriving at pos2 (1TO2), then delegates to idMover_Binary::Event_Reached_BinaryMover().
	[RU] Event_Reached_BinaryMover: активирует сущности из "triggerClosed*" при прибытии в pos1 (2TO1) или "triggerOpened*" при прибытии в pos2 (1TO2), затем вызывает idMover_Binary::Event_Reached_BinaryMover().
	====================
	*/
	void					Event_Reached_BinaryMover( void );
	/*
	====================
	[EN] Event_TeamBlocked: sets blocked, and unless crusher is set reverses the door (Use_BinaryMover with team activator) and forwards the event to companionDoor.
	     @param blockedEntity [EN] blocked door part [RU] заблокированная часть двери.
	     @param blockingEntity [EN] entity blocking it (forwarded to companion) [RU] блокирующая сущность (передаётся companion).
	[RU] Event_TeamBlocked: ставит blocked и, если не crusher, разворачивает дверь (Use_BinaryMover с активатором команды) и передаёт событие companionDoor.
	====================
	*/
	void					Event_TeamBlocked( idEntity *blockedEntity, idEntity *blockingEntity );
	/*
	====================
	[EN] Event_PartBlocked: if damage > 0 applies "damage_moverCrush" with this damage to blockingEntity.
	     @param blockingEntity [EN] entity obstructing the door [RU] сущность, мешающая двери.
	[RU] Event_PartBlocked: если damage > 0, наносит blockingEntity "damage_moverCrush" в размере damage.
	====================
	*/
	void					Event_PartBlocked( idEntity *blockingEntity );
	/*
	====================
	[EN] Event_Touch: ignores disabled doors. If trace hit this door's trigger and door is touchable/unlocked/not already opening, calls Use(this, other). If trace hit sndTrigger, player touches a locked door and cooldown expired, plays "snd_locked" and sets nextSndTriggerTime = time + 10000.
	     @param other [EN] entity touching the trigger [RU] сущность, коснувшаяся триггера.
	     @param trace [EN] collision trace identifying which trigger was hit [RU] трассировка столкновения, определяющая задетый триггер.
	[RU] Event_Touch: игнорирует выключенные двери. Если луч попал в trigger этой двери и дверь доступна для касания/не заперта/не открывается, вызывает Use(this, other). Если попал в sndTrigger, игрок касается запертой двери и пауза прошла, играет "snd_locked" и ставит nextSndTriggerTime = time + 10000.
	====================
	*/
	void					Event_Touch( idEntity *other, trace_t *trace );
	/*
	====================
	[EN] Event_Activate: if door is locked: spawns trigger if needed, updates buddy shader mode, remembers old locked value, calls Lock(0) and returns if old_lock == 2; then checks syncLock (returns if it is open), calls ActivateTargets(activator), sets own SHADERPARM_MODE = 1, UpdateVisuals() and Use_BinaryMover(activator).
	     @param activator [EN] entity activating the door [RU] сущность, активировавшая дверь.
	[RU] Event_Activate: если дверь заперта: создаёт триггер при необходимости, обновляет режим shader у buddy, запоминает старое locked, вызывает Lock(0) и выходит при old_lock == 2; затем проверяет syncLock (выход, если открыта), вызывает ActivateTargets(activator), ставит свой SHADERPARM_MODE = 1, UpdateVisuals() и Use_BinaryMover(activator).
	====================
	*/
	void					Event_Activate( idEntity *activator );
	/*
	====================
	[EN] Event_StartOpen: for spawnarg "start_open": swaps pos1/pos2 (pos1 = old pos2/origin, pos2 = current origin) and reinitialises timings with InitTime or InitSpeed.
	[RU] Event_StartOpen: для spawnarg "start_open": меняет местами pos1/pos2 (pos1 = старый pos2/origin, pos2 = текущий origin) и заново инициализирует тайминги через InitTime или InitSpeed.
	====================
	*/
	void					Event_StartOpen( void );
	/*
	====================
	[EN] Event_SpawnDoorTrigger: returns if trigger exists; if any team door has "toggle", marks all doors toggle and returns without a trigger; otherwise spawns optional sound trigger, computes bounds, creates trigger clip model, stores local pose and calls MatchActivateTeam.
	[RU] Event_SpawnDoorTrigger: выходит, если trigger уже есть; если у какой-либо двери команды есть "toggle", ставит toggle всем дверям и выходит без триггера; иначе создаёт при необходимости звуковой триггер, считает границы, создаёт клип-модель триггера, сохраняет локальную позу и вызывает MatchActivateTeam.
	====================
	*/
	void					Event_SpawnDoorTrigger( void );
	/*
	====================
	[EN] Event_SpawnSoundTrigger: returns if sndTrigger exists; otherwise builds half-size bounds, creates and links sndTrigger clip model and stores its local pose.
	[RU] Event_SpawnSoundTrigger: выходит, если sndTrigger уже есть; иначе строит границы половинного размера, создаёт и привязывает клип-модель sndTrigger и сохраняет её локальную позу.
	====================
	*/
	void					Event_SpawnSoundTrigger( void );
	/*
	====================
	[EN] Event_Close: event wrapper calling Close().
	[RU] Event_Close: обёртка события, вызывающая Close().
	====================
	*/
	void					Event_Close( void );
	/*
	====================
	[EN] Event_Open: event wrapper calling Open().
	[RU] Event_Open: обёртка события, вызывающая Open().
	====================
	*/
	void					Event_Open( void );
	/*
	====================
	[EN] Event_Lock: event wrapper calling Lock(f).
	     @param f [EN] new locked value [RU] новое значение locked.
	[RU] Event_Lock: обёртка события, вызывающая Lock(f).
	====================
	*/
	void					Event_Lock( int f );
	/*
	====================
	[EN] Event_IsOpen: returns IsOpen() as a float to the script thread via idThread::ReturnFloat.
	[RU] Event_IsOpen: возвращает IsOpen() как float в поток скрипта через idThread::ReturnFloat.
	====================
	*/
	void					Event_IsOpen( void );
	/*
	====================
	[EN] Event_Locked: returns spawnarg "locked" as a float to the script thread via idThread::ReturnFloat.
	[RU] Event_Locked: возвращает spawnarg "locked" как float в поток скрипта через idThread::ReturnFloat.
	====================
	*/
	void					Event_Locked( void );
	/*
	====================
	[EN] Event_SpectatorTouch: asserts other is a spectating idPlayer; throttled by p->lastSpectateTeleport (1000 ms). If door has trigger and is closed, teleports the spectator through the door to the opposite side along normalAxisIndex (midpoint of trigger bounds).
	     @param other [EN] touching spectating player [RU] коснувшийся игрок-наблюдатель.
	     @param trace [EN] collision trace of the touch [RU] трассировка касания.
	[RU] Event_SpectatorTouch: проверяет, что other — наблюдатель idPlayer; ограничено p->lastSpectateTeleport (1000 мс). Если у двери есть trigger и она закрыта, телепортирует наблюдателя сквозь дверь на противоположную сторону по normalAxisIndex (в середину границ триггера).
	====================
	*/
	void					Event_SpectatorTouch( idEntity *other, trace_t *trace );
	/*
	====================
	[EN] Event_OpenPortal: for each door in this team, opens its areaPortal and clears AAS area state (SetAASAreaState(false)).
	[RU] Event_OpenPortal: каждой двери команды открывает её areaPortal и снимает AAS-состояние области (SetAASAreaState(false)).
	====================
	*/
	void					Event_OpenPortal( void );
	/*
	====================
	[EN] Event_ClosePortal: for each visible door in the team, closes its areaPortal and sets AAS area state to IsLocked() || IsNoTouch().
	[RU] Event_ClosePortal: каждой видимой двери команды закрывает её areaPortal и ставит AAS-состояние области в IsLocked() || IsNoTouch().
	====================
	*/
	void					Event_ClosePortal( void );
};

/*
===============================================================================
[EN] idPlat: lift/platform binary mover. pos1 is the lower/rest position and pos2 the upper one (height from spawnarg "height" or bounds Z minus "lip"); touches by a living player on a thin top trigger start it. Supports speed/time, accel/decel times, wait and crush damage.
[RU] idPlat: платформа/лифт на двоичном мувере. pos1 — нижняя/покой позиция, pos2 — верхняя (высота из spawnarg "height" либо Z-размер границ минус "lip"); касание живым игроком тонкого верхнего триггера запускает движение. Поддерживает скорость/время, разгон/торможение, ожидание и crush-урон.
===============================================================================
*/
class idPlat : public idMover_Binary {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idPlat in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idPlat в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idPlat );

	/*
	====================
	[EN] idPlat: constructor; trigger = NULL, localTriggerOrigin zero, localTriggerAxis identity.
	[RU] idPlat: конструктор; trigger = NULL, localTriggerOrigin в ноль, localTriggerAxis единичная.
	====================
	*/
							idPlat( void );
	/*
	====================
	[EN] ~idPlat: destructor; deletes the owned trigger clip model.
	[RU] ~idPlat: деструктор; удаляет принадлежащую клип-модель trigger.
	====================
	*/
							~idPlat( void );

	/*
	====================
	[EN] Spawn: reads speed (100), damage (0), wait (1 s), lip (8), accel_time/decel_time (0.25 s) and height (default bounds Z size - lip); sets pos2 = current origin, pos1 = pos2 shifted down by height on Z; calls InitTime or InitSpeed; sets state MOVER_POS1, UpdateVisuals() and spawns a plat trigger at pos1 unless no_touch.
	[RU] Spawn: читает speed (100), damage (0), wait (1 с), lip (8), accel_time/decel_time (0.25 с) и height (по умолчанию Z-размер границ минус lip); ставит pos2 = текущий origin, pos1 = pos2 со сдвигом вниз по Z на height; вызывает InitTime или InitSpeed; ставит состояние MOVER_POS1, UpdateVisuals() и создаёт триггер платформы в pos1, если не no_touch.
	====================
	*/
	void					Spawn( void );

	/*
	====================
	[EN] Save: writes trigger clip model, localTriggerOrigin and localTriggerAxis.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает клип-модель trigger, localTriggerOrigin и localTriggerAxis.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads trigger clip model, localTriggerOrigin and localTriggerAxis.
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает клип-модель trigger, localTriggerOrigin и localTriggerAxis.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Think: calls idMover_Binary::Think(); while TH_PHYSICS is active, updates the trigger's world pose relative to the master entity.
	[RU] Think: вызывает idMover_Binary::Think(); пока активен TH_PHYSICS, обновляет мировую позу триггера относительно мастера.
	====================
	*/
	virtual void			Think( void );
	/*
	====================
	[EN] PreBind: calls idMover_Binary::PreBind().
	[RU] PreBind: вызывает idMover_Binary::PreBind().
	====================
	*/
	virtual void			PreBind( void );
	/*
	====================
	[EN] PostBind: calls idMover_Binary::PostBind() and recomputes local trigger position from trigger.
	[RU] PostBind: вызывает idMover_Binary::PostBind() и пересчитывает локальную позицию триггера по trigger.
	====================
	*/
	virtual void			PostBind( void );

private:
	// [EN] trigger: owned thin clip model just above the rest position that detects the player stepping on the platform.
	// [RU] trigger: принадлежащая платформе тонкая клип-модель чуть выше позиции покоя, ловящая шаг игрока на платформу.
	idClipModel *			trigger;
	// [EN] localTriggerOrigin: trigger origin in the move master's local coordinates.
	// [RU] localTriggerOrigin: origin триггера в локальных координатах мастера.
	idVec3					localTriggerOrigin;
	// [EN] localTriggerAxis: trigger orientation in the move master's local coordinates.
	// [RU] localTriggerAxis: ориентация триггера в локальных координатах мастера.
	idMat3					localTriggerAxis;

	/*
	====================
	[EN] GetLocalTriggerPosition: stores the trigger's origin/axis relative to the master entity into localTriggerOrigin/localTriggerAxis.
	     @param trigger [EN] clip model to convert (NULL returns immediately) [RU] клип-модель для пересчёта (NULL — немедленный выход).
	[RU] GetLocalTriggerPosition: сохраняет origin/axis триггера относительно мастера в localTriggerOrigin/localTriggerAxis.
	====================
	*/
	void					GetLocalTriggerPosition( const idClipModel *trigger );
	/*
	====================
	[EN] SpawnPlatTrigger: creates the thin top trigger inset 33 units from platform bounds sides and 8 units above the top; original quirk: parameter pos is not used in the body (bounds/origin are taken from physics).
	     @param pos [EN] platform position argument (unused in stock body) [RU] аргумент позиции платформы (в стоковом теле не используется).
	[RU] SpawnPlatTrigger: создаёт тонкий верхний триггер, вписанный на 33 юнита от боковых границ платформы и на 8 юнитов выше верха; особенность оригинала: параметр pos в теле не используется (границы/origin берутся из физики).
	====================
	*/
	void					SpawnPlatTrigger( idVec3 &pos );

	/*
	====================
	[EN] Event_TeamBlocked: reverses the platform by calling Use_BinaryMover(activatedBy.GetEntity()).
	     @param blockedEntity [EN] blocked part (unused) [RU] заблокированная часть (не используется).
	     @param blockingEntity [EN] blocking entity (unused) [RU] блокирующая сущность (не используется).
	[RU] Event_TeamBlocked: разворачивает платформу вызовом Use_BinaryMover(activatedBy.GetEntity()).
	====================
	*/
	void					Event_TeamBlocked( idEntity *blockedEntity, idEntity *blockingEntity );
	/*
	====================
	[EN] Event_PartBlocked: if damage > 0 applies "damage_moverCrush" with this damage to blockingEntity.
	     @param blockingEntity [EN] entity obstructing the platform [RU] сущность, мешающая платформе.
	[RU] Event_PartBlocked: если damage > 0, наносит blockingEntity "damage_moverCrush" в размере damage.
	====================
	*/
	void					Event_PartBlocked( idEntity *blockingEntity );
	/*
	====================
	[EN] Event_Touch: only reacts to players; if platform is at rest (MOVER_POS1), trace hit its trigger and other->health > 0, calls Use_BinaryMover(other).
	     @param other [EN] touching entity (must be a living player) [RU] коснувшаяся сущность (должна быть живым игроком).
	     @param trace [EN] collision trace identifying the trigger hit [RU] трассировка столкновения, определяющая задетый триггер.
	[RU] Event_Touch: реагирует только на игроков; если платформа в покое (MOVER_POS1), луч попал в её триггер и other->health > 0, вызывает Use_BinaryMover(other).
	====================
	*/
	void					Event_Touch( idEntity *other, trace_t *trace );
};


/*
===============================================================================
[EN] Special periodic movers (original banner "Special periodic movers."): idMover_Periodic base and its endlessly looping/sinusoidal subclasses idRotater, idBobber, idPendulum, idRiser. They use idPhysics_Parametric extreme-value (sine) or linear-no-stop extrapolations and run Think() continuously.
[RU] Особые периодические муверы (исходный баннер "Special periodic movers."): база idMover_Periodic и её бесконечно повторяющиеся/синусоидальные наследники idRotater, idBobber, idPendulum, idRiser. Используют синусоидальные (sine) или линейные без остановки экстраполяции idPhysics_Parametric и постоянно работают в Think().
===============================================================================
*/
/*
===============================================================================

  Special periodic movers.

===============================================================================
*/

/*
===============================================================================
[EN] idMover_Periodic: base for continuously moving entities. Stores its own idPhysics_Parametric and crush damage; Spawn() reads damage/solid, Think() runs physics unless dormant, snapshots replicate physics and bind state. Subclasses configure physics in their Spawn().
[RU] idMover_Periodic: база непрерывно движущихся сущностей. Хранит собственную idPhysics_Parametric и crush-урон; Spawn() читает damage/solid, Think() ведёт физику если не спит, снапшоты реплицируют физику и привязку. Наследники настраивают физику в своём Spawn().
===============================================================================
*/
class idMover_Periodic : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idMover_Periodic in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idMover_Periodic в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idMover_Periodic );

	/*
	====================
	[EN] idMover_Periodic: constructor; damage = 0 and fl.neverDormant = false.
	[RU] idMover_Periodic: конструктор; damage = 0 и fl.neverDormant = false.
	====================
	*/
							idMover_Periodic( void );

	/*
	====================
	[EN] Spawn: reads "damage" (default 0) and, when spawnarg "solid" (default 1) is false, clears physics contents.
	[RU] Spawn: читает "damage" (по умолчанию 0) и при ложном spawnarg "solid" (по умолчанию 1) очищает содержимое физики.
	====================
	*/
	void					Spawn( void );
	
	/*
	====================
	[EN] Save: writes damage and physicsObj.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает damage и physicsObj.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads damage and physicsObj, then calls RestorePhysics(&physicsObj).
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает damage и physicsObj, затем вызывает RestorePhysics(&physicsObj).
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Think: returns immediately if CheckDormant() (completely hidden from players), otherwise runs RunPhysics() and Present().
	[RU] Think: сразу выходит при CheckDormant() (полностью скрыт от игроков), иначе выполняет RunPhysics() и Present().
	====================
	*/
	virtual void			Think( void );

	/*
	====================
	[EN] WriteToSnapshot: writes physicsObj state and bind state to the snapshot delta.
	     @param msg [EN] snapshot message being written [RU] сообщение снапшота для записи.
	[RU] WriteToSnapshot: пишет состояние physicsObj и привязки в дельту снапшота.
	====================
	*/
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads physics and bind state; calls UpdateVisuals() if anything changed.
	     @param msg [EN] snapshot message being read [RU] сообщение снапшота для чтения.
	[RU] ReadFromSnapshot: читает состояние физики и привязки; вызывает UpdateVisuals() при изменениях.
	====================
	*/
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );

protected:
	// [EN] physicsObj: parametric physics object configured by subclasses (linear/angular extrapolation).
	// [RU] physicsObj: параметрический физический объект, настраиваемый наследниками (линейная/угловая экстраполяция).
	idPhysics_Parametric	physicsObj;
	// [EN] damage: crush damage amount applied to blocking entities (spawnarg "damage").
	// [RU] damage: величина crush-урона блокирующим сущностям (spawnarg "damage").
	float					damage;

	/*
	====================
	[EN] Event_TeamBlocked: empty handler in stock code (periodic movers do not react to team blocking).
	     @param blockedEntity [EN] blocked part (unused) [RU] заблокированная часть (не используется).
	     @param blockingEntity [EN] blocking entity (unused) [RU] блокирующая сущность (не используется).
	[RU] Event_TeamBlocked: пустой обработчик в стоковом коде (периодические муверы не реагируют на блокировку команды).
	====================
	*/
	void					Event_TeamBlocked( idEntity *blockedEntity, idEntity *blockingEntity );
	/*
	====================
	[EN] Event_PartBlocked: if damage > 0 applies "damage_moverCrush" with this damage to blockingEntity.
	     @param blockingEntity [EN] entity obstructing the periodic mover [RU] сущность, мешающая периодическому муверу.
	[RU] Event_PartBlocked: если damage > 0, наносит blockingEntity "damage_moverCrush" в размере damage.
	====================
	*/
	void					Event_PartBlocked( idEntity *blockingEntity );
};

/*
===============================================================================
[EN] idRotater: continuously rotating mover (fans, gears). Spawn configures angular LINEAR|NOSTOP extrapolation; EV_Activate toggles rotation on/off, reading "speed" (deg/sec) and choosing axis from "x_axis"/"y_axis" spawnargs (default yaw).
[RU] idRotater: непрерывно вращающийся мувер (вентиляторы, шестерни). Spawn задаёт угловую экстраполяцию LINEAR|NOSTOP; EV_Activate переключает вращение, читая "speed" (град/сек) и выбирая ось по spawnargs "x_axis"/"y_axis" (по умолчанию yaw).
===============================================================================
*/
class idRotater : public idMover_Periodic {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idRotater in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idRotater в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idRotater );

	/*
	====================
	[EN] idRotater: constructor; initialises activatedBy = this.
	[RU] idRotater: конструктор; инициализирует activatedBy = this.
	====================
	*/
							idRotater( void );

	/*
	====================
	[EN] Spawn: builds parametric physics from copied clip model, MASK_SOLID, optional nopush pusher, NONE linear extrapolation and angular LINEAR|NOSTOP from current angles; if "start_on" is set processes EV_Activate on itself.
	[RU] Spawn: создаёт параметрическую физику с копией клип-модели, MASK_SOLID, опциональным pusher при nopush, линейной NONE и угловой LINEAR|NOSTOP от текущих углов; при "start_on" обрабатывает EV_Activate на себе.
	====================
	*/
	void					Spawn( void );

	/*
	====================
	[EN] Save: writes activatedBy.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает activatedBy.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads activatedBy.
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает activatedBy.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

private:
	// [EN] activatedBy: safe pointer to the entity that last activated the rotater (set to this in constructor).
	// [RU] activatedBy: безопасный указатель на последнюю активировавшую ротатор сущность (в конструкторе ставится this).
	idEntityPtr<idEntity>	activatedBy;

	/*
	====================
	[EN] Event_Activate: records activator; toggles spawnarg "rotate". Turning on reads "speed" (default 100) and "x_axis"/"y_axis" booleans: x_axis -> roll delta (Z component), y_axis -> pitch delta (X component), else yaw delta (Y component); sets angular LINEAR|NOSTOP with that delta (0 when turning off).
	     @param activator [EN] entity that activated the rotater [RU] сущность, активировавшая ротатор.
	[RU] Event_Activate: запоминает activator; переключает spawnarg "rotate". При включении читает "speed" (по умолчанию 100) и булевы "x_axis"/"y_axis": x_axis -> roll-дельта (компонента Z), y_axis -> pitch-дельта (X), иначе yaw-дельта (Y); задаёт угловую LINEAR|NOSTOP с этой дельтой (0 при выключении).
	====================
	*/
	void					Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idBobber: sinusoidal up/down (or along X/Y) bobbing mover. Spawn reads speed (4), height (32), phase (0), x_axis/y_axis and starts a DECELSINE|NOSTOP linear extrapolation.
[RU] idBobber: синусоидально покачивающийся мувер (вверх/вниз или по X/Y). Spawn читает speed (4), height (32), phase (0), x_axis/y_axis и запускает линейную экстраполяцию DECELSINE|NOSTOP.
===============================================================================
*/
class idBobber : public idMover_Periodic {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idBobber in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idBobber в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idBobber );

	/*
	====================
	[EN] idBobber: constructor; empty body in stock Mover.cpp.
	[RU] idBobber: конструктор; пустое тело в стоковом Mover.cpp.
	====================
	*/
							idBobber( void );

	/*
	====================
	[EN] Spawn: chooses bob axis from x_axis/y_axis (default Z) with amplitude "height"; configures physicsObj with copied clip model, MASK_SOLID, optional nopush, linear DECELSINE|NOSTOP extrapolation starting at phase*1000 ms, rate speed*500 and delta amplitude "depth"*2.
	[RU] Spawn: выбирает ось покачивания по x_axis/y_axis (по умолчанию Z) с амплитудой "height"; настраивает physicsObj с копией клип-модели, MASK_SOLID, опциональным nopush и линейной экстраполяцией DECELSINE|NOSTOP со стартом phase*1000 мс, темпом speed*500 и амплитудой delta*2.
	====================
	*/
	void					Spawn( void );

private:
};

/*
===============================================================================
[EN] idPendulum: sine-swinging pendulum mover. Spawn reads speed (30 deg/s) and phase (0); frequency comes from spawnarg "freq" (must be > 0) or is derived from gravity and pendulum length (bounds Z, min 8 units).
[RU] idPendulum: синусоидально качающийся маятниковый мувер. Spawn читает speed (30 град/сек) и phase (0); частота берётся из spawnarg "freq" (должна быть > 0) либо вычисляется по гравитации и длине маятника (Z-границы, минимум 8 юнитов).
===============================================================================
*/
class idPendulum : public idMover_Periodic {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idPendulum in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idPendulum в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idPendulum );

	/*
	====================
	[EN] idPendulum: constructor; empty body in stock Mover.cpp.
	[RU] idPendulum: конструктор; пустое тело в стоковом Mover.cpp.
	====================
	*/
							idPendulum( void );

	/*
	====================
	[EN] Spawn: reads speed/phase and freq (error if freq <= 0) or computes freq = sqrt(g/(3*length))/(2*pi) with length = |bounds[0].z| clamped to >= 8; configures physicsObj with angular DECELSINE|NOSTOP extrapolation (start phase*1000 ms, duration 500/freq ms, angular delta (0, 0, speed*2) i.e. roll).
	[RU] Spawn: читает speed/phase и freq (ошибка при freq <= 0) либо считает freq = sqrt(g/(3*length))/(2*pi) при length = |bounds[0].z| не меньше 8; настраивает physicsObj с угловой экстраполяцией DECELSINE|NOSTOP (старт phase*1000 мс, длительность 500/freq мс, угловая дельта (0, 0, speed*2), т.е. roll).
	====================
	*/
	void					Spawn( void );

private:
};

/*
===============================================================================
[EN] idRiser: rising/retracting mover. Spawn sets up a stationary parametric body (respecting "solid" and "nopush"); EV_Activate either hides it when spawnarg "hide" is set and it is visible, or shows it and linearly raises it by "height" (default 32) over "time" seconds (default 4).
[RU] idRiser: поднимающийся/убирающийся мувер. Spawn создаёт неподвижное параметрическое тело (с учётом "solid" и "nopush"); EV_Activate либо прячет его при spawnarg "hide" и видимости, либо показывает и линейно поднимает на "height" (по умолчанию 32) за "time" секунд (по умолчанию 4).
===============================================================================
*/
class idRiser : public idMover_Periodic {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idRiser in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idRiser в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idRiser );

	/*
	====================
	[EN] idRiser: constructor; empty body in stock Mover.cpp.
	[RU] idRiser: конструктор; пустое тело в стоковом Mover.cpp.
	====================
	*/
	idRiser( void );

	/*
	====================
	[EN] Spawn: configures physicsObj (copied clip model, origin/axis, MASK_SOLID, contents 0 when "solid" is false, optional nopush pusher, linear NONE extrapolation) and calls SetPhysics(&physicsObj).
	[RU] Spawn: настраивает physicsObj (копия клип-модели, origin/axis, MASK_SOLID, содержимое 0 при "solid" == false, опциональный pusher при nopush, линейная NONE экстраполяция) и вызывает SetPhysics(&physicsObj).
	====================
	*/
	void					Spawn( void );

private:
	/*
	====================
	[EN] Event_Activate: if visible and spawnarg "hide" is true, hides the riser; otherwise shows it and starts LINEAR linear extrapolation from current origin by +height (default 32) over time*1000 ms (time default 4 s).
	     @param activator [EN] entity that activated the riser (unused in stock body) [RU] сущность, активировавшая стойку (в стоковом теле не используется).
	[RU] Event_Activate: если объект видим и spawnarg "hide" истинен, прячет стойку; иначе показывает её и запускает LINEAR-экстраполяцию от текущего origin на +height (по умолчанию 32) за time*1000 мс (time по умолчанию 4 с).
	====================
	*/
	void					Event_Activate( idEntity *activator );
};

#endif /* !__GAME_MOVER_H__ */
