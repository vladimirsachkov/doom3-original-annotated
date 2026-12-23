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

#ifndef __GAME_SECURITYCAMERA_H__
#define __GAME_SECURITYCAMERA_H__

/*
===================================================================================

[EN] File overview (SecurityCamera.h): declares idSecurityCamera, a destructible
     security camera entity with a sweeping scan cone. It sweeps back and forth
     around a base yaw, tests whether any player is inside its scan distance,
     field of view and PVS (CanSeePlayer), and runs a small alert state machine
     (SCANNING -> ALERT -> LOSINGINTEREST -> ... / ACTIVATED) that plays sounds,
     fires targets, can spawn a spotlight, and can be shot down into a falling
     rigid body. Its view can be used as a render view (GetRenderView) for
     monitors. Terms: entity (idEntity), spawnargs = map entity key/values,
     PVS = potentially visible set used for culling checks, trace = line-of-sight
     ray test, pvsArea = area containing the camera, FOV = field of view (degrees),
     rigid body = physics object that falls/bounces under gravity.

[RU] Обзор файла (SecurityCamera.h): объявляет idSecurityCamera — разрушаемую
     сущность камеры слежения с качающимся сектором обзора. Камера качается
     вокруг базового yaw, проверяет, попал ли игрок в дальность сканирования,
     поле зрения и PVS (CanSeePlayer), и ведёт небольшой конечный автомат тревоги
     (SCANNING -> ALERT -> LOSINGINTEREST -> ... / ACTIVATED): проигрывает звуки,
     активирует цели, может создать прожектор и быть сбитой, превратившись в
     падающее твёрдое тело. Её вид может использоваться для рендера мониторов
     (GetRenderView). Термины: сущность (idEntity), spawnargs — пары «ключ-значение»
     на карте, PVS — потенциально видимое множество для отсечения, trace — лучевая
     проверка прямой видимости, pvsArea — область с камерой, FOV — угол поля
     зрения (градусы), твёрдое тело (rigid body) — физический объект, падающий под
     действием гравитации.

===================================================================================
*/
// [EN] (translation of the existing comment) Original note: "Security camera".
// [RU] (перевод существующего комментария) Исходная заметка: «Камера слежения».
/*
===================================================================================

	Security camera

===================================================================================
*/


/*
====================
[EN] idSecurityCamera: sweep-scanning security camera entity. Rotates its yaw
     between sweepStart/sweepEnd around `angle`, detects players through
     CanSeePlayer() (PVS, distance, cone, opaque trace), and reacts via an
     alertMode state machine (sounds, targets, optional spotlight, damage FX).
     Started by the map; can take damage and when killed becomes a falling
     rigid body.
[RU] idSecurityCamera: камера слежения, сканирующая сектор. Поворачивает yaw между
     sweepStart/sweepEnd вокруг `angle`, обнаруживает игроков через CanSeePlayer()
     (PVS, дистанция, конус, непрозрачная трассировка) и реагирует через автомат
     alertMode (звуки, цели, необязательный прожектор, FX урона). Создаётся картой;
     получает урон, а после уничтожения становится падающим твёрдым телом.
====================
*/
class idSecurityCamera : public idEntity {
public:
// [EN] CLASS_PROTOTYPE(idSecurityCamera): registers the security camera class in Doom 3's runtime class system so it can be spawned from maps/scripts. Macro unchanged.
// [RU] CLASS_PROTOTYPE(idSecurityCamera): регистрирует класс камеры слежения в системе классов Doom 3, чтобы её можно было спавнить с карт/скриптов. Макрос не изменён.
	CLASS_PROTOTYPE( idSecurityCamera );

/*
====================
[EN] Spawn: initializes the camera from spawnargs. Reads sweepAngle (default 90; negative value enables negativeSweep and absolute value is used), health (default 100), scanFov (default 90 deg), scanDist (default 200 units), flipAxis, modelAxis (clamped to 0..2, invalid becomes 0), "viewOffset" (default 0 0 0), optionally posts Event_AddLight for "spotLight". Computes scanFovCos, sets angle to current physics yaw, calls StartSweep() and SetAlertMode(SCANNING), becomes active for TH_THINK, enables takedamage when health != 0, stores pvsArea = gameLocal.pvs.GetPVSArea(origin), defaults "cameraTarget" to own name, loads collision trace model trm from spawnarg "clipmodel" or "model" (gameLocal.Error on failure), sets CONTENTS_SOLID and clip mask MASK_SOLID|CONTENTS_BODY|CONTENTS_CORPSE|CONTENTS_MOVEABLECLIP, and finishes with UpdateChangeableSpawnArgs(NULL).
[RU] Spawn: инициализирует камеру по spawnargs. Читает sweepAngle (по умолчанию 90; отрицательное значение включает negativeSweep и берётся по модулю), health (по умолчанию 100), scanFov (по умолчанию 90 град.), scanDist (по умолчанию 200 юнитов), flipAxis, modelAxis (приводится к 0..2, неверное -> 0), "viewOffset" (по умолчанию 0 0 0), при "spotLight" откладывает Event_AddLight. Вычисляет scanFovCos, ставит angle по текущему yaw физики, вызывает StartSweep() и SetAlertMode(SCANNING), включает TH_THINK, разрешает урон при health != 0, сохраняет pvsArea = gameLocal.pvs.GetPVSArea(origin), по умолчанию задаёт "cameraTarget" = собственное имя, загружает коллизионную модель trm из spawnarg "clipmodel" или "model" (gameLocal.Error при ошибке), ставит CONTENTS_SOLID и маску MASK_SOLID|CONTENTS_BODY|CONTENTS_CORPSE|CONTENTS_MOVEABLECLIP и завершает UpdateChangeableSpawnArgs(NULL).
====================
*/
	void					Spawn( void );

/*
====================
[EN] Save: writes camera state to a savegame: angle, sweepAngle, modelAxis, flipAxis, scanDist, scanFov, sweepStart, sweepEnd, negativeSweep, sweeping, alertMode, stopSweeping, scanFovCos, viewOffset, pvsArea, the static physicsObj and the trm trace model.
     @param savefile [EN] savegame writer supplied by the engine.
     @param savefile [RU] объект записи сохранения, переданный движком.
[RU] Save: записывает состояние камеры в сохранение: angle, sweepAngle, modelAxis, flipAxis, scanDist, scanFov, sweepStart, sweepEnd, negativeSweep, sweeping, alertMode, stopSweeping, scanFovCos, viewOffset, pvsArea, статический объект physicsObj и модель trm.
====================
*/
	void					Save( idSaveGame *savefile ) const;
/*
====================
[EN] Restore: reads the state written by Save() back from a savegame (all sweep, alert, scan, PVS, physics and trace model fields).
     @param savefile [EN] savegame reader supplied by the engine.
     @param savefile [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает обратно из сохранения состояние, записанное Save() (все поля качания, тревоги, сканирования, PVS, физики и модели).
====================
*/
	void					Restore( idRestoreGame *savefile );

/*
====================
[EN] Think: per-frame update called while TH_THINK is active. Optionally debug-draws the scan FOV when g_showEntityInfo (console variable, cvar) is on; if health <= 0 deactivates TH_THINK and returns. Runs physics. While still TH_THINK: when CanSeePlayer() is true and alertMode == SCANNING, switches to ALERT, records stopSweeping = gameLocal.time, cancels the pending pause/reverse event according to `sweeping`, sets sweeping = false, stops sounds and starts "snd_sight", then posts Event_Alert after "sightTime" (default 5 s); when the player is not seen and alertMode == ALERT, switches to LOSINGINTEREST, cancels Event_Alert and posts Event_ContinueSweep after "sightResume" (default 1.5 s); when `sweeping` is true, updates yaw to angle +/-(pct * sweepAngle) with pct = (time - sweepStart)/(sweepEnd - sweepStart). Calls Present().
[RU] Think: обновление каждый кадр при активном TH_THINK. При включённой консольной переменной g_showEntityInfo (cvar) отладочно рисует сектор обзора; при health <= 0 снимает TH_THINK и выходит. Выполняет физику. Пока TH_THINK: если CanSeePlayer() истинно и alertMode == SCANNING — переходит в ALERT, запоминает stopSweeping = gameLocal.time, отменяет отложенное событие паузы/разворота по флагу `sweeping`, ставит sweeping = false, останавливает звуки и запускает "snd_sight", затем откладывает Event_Alert через "sightTime" (по умолчанию 5 с); если игрок не виден и alertMode == ALERT — переходит в LOSINGINTEREST, отменяет Event_Alert и откладывает Event_ContinueSweep через "sightResume" (по умолчанию 1.5 с); если `sweeping` истинно — обновляет yaw как angle +/- (pct * sweepAngle), где pct = (time - sweepStart)/(sweepEnd - sweepStart). Вызывает Present().
====================
*/
	virtual void			Think( void );

/*
====================
[EN] GetRenderView: builds a renderView_t for this camera view. Calls idEntity::GetRenderView(), then sets fov_x = fov_y = scanFov, viewaxis = GetAxis().ToAngles().ToMat3(), vieworg = physics origin + viewOffset. Used by security monitors/remote render targets.
     @return [EN] pointer to this entity's renderView_t filled with the camera view (owned by the entity).
     @return [RU] указатель на renderView_t сущности, заполненный видом камеры (принадлежит сущности).
[RU] GetRenderView: формирует renderView_t для вида этой камеры. Вызывает idEntity::GetRenderView(), затем задаёт fov_x = fov_y = scanFov, viewaxis = GetAxis().ToAngles().ToMat3(), vieworg = физический origin + viewOffset. Используется мониторами/удалёнными целями рендера.
====================
*/
	virtual renderView_t *	GetRenderView();
/*
====================
[EN] Killed: destruction handler when health drops to 0. Stops sweeping and sounds, spawns optional "fx_destroyed" effect via idEntityFx::StartFx(), then turns the camera into a physical object: configures the owned physicsObj with a clip model made from trm, sets origin/axis, bounciness 0.2, friction 0.6/0.6/0.2, gravity, solid contents and clip mask, assigns SetPhysics(&physicsObj) and calls DropToFloor() so the broken camera falls.
     @param inflictor [EN] entity that caused the killing damage (unused here).
     @param inflictor [RU] сущность, нанёсшая смертельный урон (здесь не используется).
     @param attacker [EN] entity credited with the kill (unused here).
     @param attacker [RU] сущность-виновник уничтожения (здесь не используется).
     @param damage [EN] amount of damage (unused here).
     @param damage [RU] величина урона (здесь не используется).
     @param dir [EN] damage direction (unused here).
     @param dir [RU] направление урона (здесь не используется).
     @param location [EN] hit location index (unused here).
     @param location [RU] индекс места попадания (здесь не используется).
[RU] Killed: обработчик уничтожения при health <= 0. Останавливает качание и звуки, запускает необязательный эффект "fx_destroyed" через idEntityFx::StartFx(), затем превращает камеру в физический объект: настраивает принадлежащий physicsObj с клип-моделью из trm, задаёт origin/axis, упругость 0.2, трение 0.6/0.6/0.2, гравитацию, сплошные contents и clip mask, вызывает SetPhysics(&physicsObj) и DropToFloor(), чтобы сломанная камера упала.
====================
*/
	virtual void			Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
/*
====================
[EN] Pain: damage feedback handler. If spawnarg "fx_damage" is non-empty starts that FX on this entity via idEntityFx::StartFx(), then returns true (damage is accepted / handled as normal hurt).
     @param inflictor [EN] entity that inflicted the damage (unused here).
     @param inflictor [RU] сущность, нанёсшая урон (здесь не используется).
     @param attacker [EN] entity credited as attacker (unused here).
     @param attacker [RU] сущность-атакующий (здесь не используется).
     @param damage [EN] amount of damage (unused here).
     @param damage [RU] величина урона (здесь не используется).
     @param dir [EN] damage direction (unused here).
     @param dir [RU] направление урона (здесь не используется).
     @param location [EN] hit location index (unused here).
     @param location [RU] индекс места попадания (здесь не используется).
     @return [EN] always true, so damage is applied normally (the camera is breakable by health).
     @return [RU] всегда true, чтобы урон применялся обычно (камера разрушается по health).
[RU] Pain: обработчик реакции на урон. Если spawnarg "fx_damage" непуст, запускает этот FX на сущности через idEntityFx::StartFx(), затем возвращает true (урон принимается / обрабатывается как обычный).
====================
*/
	virtual bool			Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
/*
====================
[EN] Present: sends the camera model to the renderer when TH_UPDATEVISUALS is set. Clears the flag; if the inherited cameraTarget entity is set, points renderEntity.remoteRenderView at cameraTarget->GetRenderView() so monitors can render the camera target's view; skips if there is no hModel or the entity is hidden; otherwise AddEntityDef first time (storing modelDefHandle) or UpdateEntityDef.
[RU] Present: передаёт модель камеры рендереру при установленном TH_UPDATEVISUALS. Сбрасывает флаг; если унаследованное поле cameraTarget задано, направляет renderEntity.remoteRenderView на cameraTarget->GetRenderView(), чтобы мониторы могли рисовать вид цели камеры; выходит без hModel или при скрытой сущности; иначе первый раз AddEntityDef (сохраняя modelDefHandle), затем UpdateEntityDef.
====================
*/
	virtual void			Present( void );


private:

// [EN] Alert state machine constants (int alertMode): SCANNING = sweeping normally and looking for a player; LOSINGINTEREST = lost sight after ALERT, waiting sightResume seconds before resuming the sweep; ALERT = just spotted a player (sound + sightTime delay before ACTIVATED); ACTIVATED = alarm triggered: targets activated, waiting "wait" seconds before resuming sweep.
// [RU] Константы автомата тревоги (int alertMode): SCANNING — обычное сканирование в поиске игрока; LOSINGINTEREST — потеря цели после ALERT, ожидание sightResume секунд до возобновления сканирования; ALERT — только что замечен игрок (звук + задержка sightTime до ACTIVATED); ACTIVATED — тревога сработала: цели активированы, ожидание "wait" секунд до возобновления сканирования.
	enum { SCANNING, LOSINGINTEREST, ALERT, ACTIVATED };

// [EN] angle: base yaw angle in degrees around which the camera sweeps. Initialized in Spawn() from the physics axis yaw and refreshed in Event_ReverseSweep() to the current yaw; the sweep adds or subtracts travel from it. Saved/restored.
// [RU] angle: базовый угол yaw в градусах, вокруг которого качается камера. Задаётся в Spawn() из yaw физической оси и обновляется в Event_ReverseSweep() текущим yaw; при качании к нему прибавляется или вычитается travel. Сохраняется/загружается.
	float					angle;
// [EN] sweepAngle: sweep range in degrees (absolute value of spawnarg "sweepAngle", default 90; its sign at Spawn decides the initial negativeSweep direction). At the end of a leg the camera has turned by +/-sweepAngle from `angle`. Saved/restored.
// [RU] sweepAngle: размах качания в градусах (модуль spawnarg "sweepAngle", по умолчанию 90; знак при Spawn определяет начальное направление negativeSweep). В конце полуцикла камера отклоняется на +/-sweepAngle от `angle`. Сохраняется/загружается.
	float					sweepAngle;
// [EN] modelAxis: index (0, 1 or 2) of the entity's local axis column used as the camera's viewing direction (spawnarg "modelAxis", values outside 0..2 are replaced by 0 in Spawn()). GetAxis() returns that physics axis column (optionally negated by flipAxis). Saved/restored.
// [RU] modelAxis: индекс (0, 1 или 2) столбца локальной оси сущности, используемого как направление взгляда камеры (spawnarg "modelAxis", значения вне 0..2 заменяются на 0 в Spawn()). GetAxis() возвращает этот столбец физической оси (с возможным отрицанием при flipAxis). Сохраняется/загружается.
	int						modelAxis;
// [EN] flipAxis: spawnarg "flipAxis": when true, the view direction GetAxis() is the negated physics axis[modelAxis] (camera faces backwards relative to the model axis). Saved/restored.
// [RU] flipAxis: spawnarg "flipAxis": если true, направление взгляда GetAxis() — отрицательный физический столбец axis[modelAxis] (камера смотрит назад относительно оси модели). Сохраняется/загружается.
	bool					flipAxis;
// [EN] scanDist: maximum detection distance in world units (spawnarg "scanDist", default 200). A player farther than scanDist is ignored by CanSeePlayer(); also the length of the scan cone used for the debug FOV drawing and optional spotlight.
// [RU] scanDist: максимальная дальность обнаружения в мировых юнитах (spawnarg "scanDist", по умолчанию 200). Игрок дальше scanDist игнорируется в CanSeePlayer(); также длина конуса сканирования для отладочной отрисовки FOV и необязательного прожектора.
	float					scanDist;
// [EN] scanFov: scan cone field of view in degrees (spawnarg "scanFov", default 90). Used to compute scanFovCos, as the render view fov_x/fov_y in GetRenderView(), for debug FOV drawing and spotlight shape. Saved/restored.
// [RU] scanFov: угол поля зрения конуса сканирования в градусах (spawnarg "scanFov", по умолчанию 90). Используется для вычисления scanFovCos, как fov_x/fov_y в GetRenderView(), для отладочной отрисовки и формы прожектора. Сохраняется/загружается.
	float					scanFov;
							
// [EN] sweepStart: gameLocal.time in milliseconds when the current sweep leg started; left bound of the sweep interpolation pct = (time - sweepStart)/(sweepEnd - sweepStart). Set by StartSweep()/Event_ContinueSweep(). Saved/restored.
// [RU] sweepStart: gameLocal.time в миллисекундах, когда начался текущий полуцикл качания; левая граница интерполяции pct = (time - sweepStart)/(sweepEnd - sweepStart). Задаётся в StartSweep()/Event_ContinueSweep(). Сохраняется/загружается.
	float					sweepStart;
// [EN] sweepEnd: gameLocal.time in milliseconds when the current sweep leg should finish; right bound of the sweep interpolation. Set in StartSweep() = sweepStart + SEC2MS(SweepSpeed()) and recomputed in Event_ContinueSweep() for the resumed leg. When time reaches it, the scheduled Pause event reverses the direction. Saved/restored.
// [RU] sweepEnd: gameLocal.time в миллисекундах, когда должен закончиться текущий полуцикл качания; правая граница интерполяции. Задаётся в StartSweep() = sweepStart + SEC2MS(SweepSpeed()) и пересчитывается в Event_ContinueSweep() для возобновлённого полуцикла. По достижении отложенное событие Pause меняет направление. Сохраняется/загружается.
	float					sweepEnd;
// [EN] negativeSweep: sweep direction flag: false means yaw = angle - travel, true means yaw = angle + travel. Initialized from the sign of spawnarg sweepAngle (negative => true) and toggled in Event_ReverseSweep(). Saved/restored.
// [RU] negativeSweep: флаг направления качания: false — yaw = angle - travel, true — yaw = angle + travel. Инициализируется по знаку spawnarg sweepAngle (отрицательный => true) и переключается в Event_ReverseSweep(). Сохраняется/загружается.
	bool					negativeSweep;
// [EN] sweeping: true while the camera is actively sweeping (yaw updated in Think()); set false when paused at the end of a leg, while alerted, or destroyed. Saved/restored.
// [RU] sweeping: true, пока камера активно качается (yaw обновляется в Think()); ставится в false на паузе в конце полуцикла, при тревоге или уничтожении. Сохраняется/загружается.
	bool					sweeping;
// [EN] alertMode: current alert state machine value: SCANNING, LOSINGINTEREST, ALERT or ACTIVATED (see enum above). Set via SetAlertMode(), which also copies it into renderEntity shaderParms[SHADERPARM_MODE] for model/light feedback. Saved/restored.
// [RU] alertMode: текущее состояние автомата тревоги: SCANNING, LOSINGINTEREST, ALERT или ACTIVATED (см. enum выше). Задаётся через SetAlertMode(), который также копирует его в renderEntity.shaderParms[SHADERPARM_MODE] для отображения на модели/свете. Сохраняется/загружается.
	int						alertMode;
// [EN] stopSweeping: gameLocal.time (stored as float) in milliseconds when the camera stopped sweeping because it saw the player; used by Event_ContinueSweep() to compute how far along the leg it was and resume from the same sweep position. Saved/restored.
// [RU] stopSweeping: gameLocal.time (хранится как float) в миллисекундах, когда камера перестала качаться из-за обнаружения игрока; используется в Event_ContinueSweep() для вычисления пройденной доли полуцикла и возобновления с того же места. Сохраняется/загружается.
	float					stopSweeping;
// [EN] scanFovCos: cosine of half the scanFov angle: cos(scanFov * PI / 360). CanSeePlayer() rejects a target whose normalized direction dotted with GetAxis() is less than this value (outside the cone). Precomputed in Spawn() and saved/restored.
// [RU] scanFovCos: косинус половины угла scanFov: cos(scanFov * PI / 360). CanSeePlayer() отбрасывает цель, у которой скалярное произведение нормированного направления на GetAxis() меньше этого значения (вне конуса). Вычисляется в Spawn() и сохраняется/загружается.
	float					scanFovCos;

// [EN] viewOffset: world-space offset in units (spawnarg "viewOffset", default 0 0 0) added to the physics origin to get vieworg in GetRenderView(). Saved/restored.
// [RU] viewOffset: смещение в мировых юнитах (spawnarg "viewOffset", по умолчанию 0 0 0), прибавляемое к физическому origin для получения vieworg в GetRenderView(). Сохраняется/загружается.
	idVec3					viewOffset;
							
// [EN] pvsArea: index of the render-world PVS area containing the camera origin (computed in Spawn() with gameLocal.pvs.GetPVSArea()). CanSeePlayer() builds its current-PVS handle from this area to skip hidden players. Saved/restored.
// [RU] pvsArea: индекс области PVS мира рендера, содержащей origin камеры (вычисляется в Spawn() через gameLocal.pvs.GetPVSArea()). CanSeePlayer() строит из этой области дескриптор текущего PVS, чтобы отсеивать невидимых игроков. Сохраняется/загружается.
	int						pvsArea;
// [EN] physicsObj: owned rigid-body physics object (idPhysics_RigidBody). While the camera is alive the entity uses its default/static physics; in Killed() this object is configured with a clip model from trm, gravity, friction and bounciness, then installed with SetPhysics(&physicsObj) and DropToFloor() so the destroyed camera falls to the floor. Serialized as a static object in savegames.
// [RU] physicsObj: принадлежащий камере физический объект-твёрдое тело (idPhysics_RigidBody). Пока камера цела, используется стандартная/статическая физика сущности; в Killed() этот объект настраивается клип-моделью из trm, гравитацией, трением и упругостью, затем устанавливается через SetPhysics(&physicsObj) и DropToFloor(), чтобы разрушенная камера упала на пол. Сериализуется как статический объект в сохранениях.
	idPhysics_RigidBody		physicsObj;
// [EN] trm: idTraceModel collision model of the camera, loaded in Spawn() from spawnarg "clipmodel" (or "model" if empty) via collisionModelManager->TrmFromModel(); failure is fatal (gameLocal.Error). Used to build clip models (initial collision and the falling physicsObj on death). Saved/restored as a trace model.
// [RU] trm: коллизионная модель idTraceModel камеры, загружается в Spawn() из spawnarg "clipmodel" (или "model", если пусто) через collisionModelManager->TrmFromModel(); ошибка фатальна (gameLocal.Error). Используется для клип-моделей (начальные столкновения и падающий physicsObj при смерти). Сохраняется/загружается как trace model.
	idTraceModel			trm;

/*
====================
[EN] StartSweep: begins a sweep leg: sets sweeping = true, sweepStart = gameLocal.time, duration = SEC2MS(SweepSpeed()) milliseconds, sweepEnd = sweepStart + duration, posts EV_SecurityCam_Pause after that duration and starts sound "snd_moving" on SND_CHANNEL_BODY.
[RU] StartSweep: начинает полуцикл качания: ставит sweeping = true, sweepStart = gameLocal.time, длительность = SEC2MS(SweepSpeed()) миллисекунд, sweepEnd = sweepStart + длительность, откладывает EV_SecurityCam_Pause через эту длительность и запускает звук "snd_moving" на SND_CHANNEL_BODY.
====================
*/
	void					StartSweep( void );
/*
====================
[EN] CanSeePlayer: returns true if any local client player is detectable. Builds a current PVS handle for pvsArea via gameLocal.pvs.SetupCurrentPVS(); loops over gameLocal.entities[0..numClients-1] as idPlayer, skipping missing/notarget players, players whose PVS areas are not in the camera PVS, players farther than scanDist, and players outside the scan cone (dir dot GetAxis() < scanFovCos). Then traces a point from the camera origin to the player's origin + EyeOffset() with MASK_OPAQUE, ignoring this camera; if the trace fraction is 1.0 or hit the player entity, frees the handle and returns true. Otherwise frees the handle and returns false.
     @return [EN] true if at least one visible player is inside the scan cone and line of sight; false otherwise.
     @return [RU] true, если хотя бы один видимый игрок в конусе сканирования и прямой видимости; иначе false.
[RU] CanSeePlayer: возвращает true, если обнаружен кто-либо из локальных игроков. Строит дескриптор текущего PVS для pvsArea через gameLocal.pvs.SetupCurrentPVS(); перебирает gameLocal.entities[0..numClients-1] как idPlayer, пропуская отсутствующих/notarget, игроков с областями PVS вне PVS камеры, дальше scanDist и вне конуса (dir·GetAxis() < scanFovCos). Затем трассирует точку от origin камеры к origin игрока + EyeOffset() с MASK_OPAQUE, игнорируя саму камеру; если доля трассировки 1.0 или попадание в сущность игрока — освобождает дескриптор и возвращает true. Иначе освобождает дескриптор и возвращает false.
====================
*/
	bool					CanSeePlayer( void );
/*
====================
[EN] SetAlertMode: sets alertMode when status is in the valid range SCANNING..ACTIVATED (silently ignores other values), writes the resulting alertMode into renderEntity.shaderParms[SHADERPARM_MODE] and calls UpdateVisuals() so the model/light reflects the state.
     @param status [EN] new alert state (SCANNING, LOSINGINTEREST, ALERT or ACTIVATED).
     @param status [RU] новое состояние тревоги (SCANNING, LOSINGINTEREST, ALERT или ACTIVATED).
[RU] SetAlertMode: задаёт alertMode, если status в допустимом диапазоне SCANNING..ACTIVATED (иные значения молча игнорируются), записывает итоговый alertMode в renderEntity.shaderParms[SHADERPARM_MODE] и вызывает UpdateVisuals(), чтобы модель/свет отразили состояние.
====================
*/
	void					SetAlertMode( int status );
/*
====================
[EN] DrawFov: debug drawing of the scan cone: uses GetAxis() and NormalVectors() for right/up, tan(scanFov*PI/360) as cone radius, and draws a 12-segment outline plus half-radius lines at scanDist from the physics origin with gameRenderWorld->DebugLine.
[RU] DrawFov: отладочная отрисовка конуса сканирования: берёт GetAxis() и NormalVectors() для right/up, tan(scanFov*PI/360) как радиус конуса и рисует 12-сегментный контур и линии полурадиуса на расстоянии scanDist от физического origin через gameRenderWorld->DebugLine.
====================
*/
	void					DrawFov( void );
/*
====================
[EN] GetAxis: returns the camera's world-space viewing direction vector (unit length): the physics axis column modelAxis, negated when flipAxis is true. Uses the physics pose, not just the base angle. (Original return type is `const idVec3` by value.)
     @return [EN] unit view direction vector in world space.
     @return [RU] единичный вектор направления взгляда в мировом пространстве.
[RU] GetAxis: возвращает мировое направление взгляда камеры (единичный вектор): столбец modelAxis физической оси, с отрицанием при flipAxis. Использует физическое положение, а не только базовый угол. (В оригинале тип возврата — `const idVec3` по значению.)
====================
*/
	const idVec3			GetAxis( void ) const;
/*
====================
[EN] SweepSpeed: returns spawnarg "sweepSpeed" as a float (default 5). Despite the name it is used as a duration in seconds for a sweep leg: StartSweep() converts it with SEC2MS(SweepSpeed()).
     @return [EN] configured sweep duration value (spawnarg "sweepSpeed", default 5).
     @return [RU] настроенное значение длительности качания (spawnarg "sweepSpeed", по умолчанию 5).
[RU] SweepSpeed: возвращает spawnarg "sweepSpeed" как float (по умолчанию 5). Несмотря на имя, используется как длительность полуцикла качания в секундах: StartSweep() переводит её через SEC2MS(SweepSpeed()).
====================
*/
	float					SweepSpeed( void ) const;

/*
====================
[EN] Event_ReverseSweep: called by the scheduled pause at the end of a sweep leg. Sets angle to the current physics yaw (so the new leg starts where the previous ended), flips negativeSweep and calls StartSweep() to sweep back the other way.
[RU] Event_ReverseSweep: вызывается по событию паузы в конце полуцикла качания. Ставит angle равным текущему физическому yaw (новый полуцикл начинается там, где закончился предыдущий), переключает negativeSweep и вызывает StartSweep() для качания в обратную сторону.
====================
*/
	void					Event_ReverseSweep( void );
/*
====================
[EN] Event_ContinueSweep: resumes the sweep after LOSINGINTEREST (sightResume) or ACTIVATED (wait). Computes pct = (stopSweeping - sweepStart)/(sweepEnd - sweepStart), sets sweepStart = gameLocal.time - (sweepEnd - sweepStart)*pct (re-anchoring the leg so it continues from the same position), recomputes sweepEnd, posts EV_SecurityCam_Pause for the remaining time, starts "snd_moving", sets alertMode back to SCANNING and sweeping = true. Original-code quirk: speed is recomputed with MS2SEC(SweepSpeed()) instead of SEC2MS used in StartSweep(), so the resumed sweepEnd may collapse to sweepStart (or be wrongly scaled).
[RU] Event_ContinueSweep: возобновляет качание после LOSINGINTEREST (sightResume) или ACTIVATED (wait). Вычисляет pct = (stopSweeping - sweepStart)/(sweepEnd - sweepStart), задаёт sweepStart = gameLocal.time - (sweepEnd - sweepStart)*pct (перепривязка полуцикла, чтобы продолжить с того же места), пересчитывает sweepEnd, откладывает EV_SecurityCam_Pause на оставшееся время, запускает "snd_moving", возвращает alertMode в SCANNING и sweeping = true. Особенность оригинала: скорость пересчитывается через MS2SEC(SweepSpeed()) вместо SEC2MS в StartSweep(), поэтому sweepEnd после возобновления может схлопнуться к sweepStart (или масштабироваться неверно).
====================
*/
	void					Event_ContinueSweep( void );
/*
====================
[EN] Event_Pause: scheduled at the end of a sweep leg. Reads spawnarg "sweepWait" (default 0.5 s), sets sweeping = false, stops the moving sound, plays "snd_stop" on SND_CHANNEL_BODY and posts EV_SecurityCam_ReverseSweep after sweepWait seconds.
[RU] Event_Pause: вызывается в конце полуцикла качания. Читает spawnarg "sweepWait" (по умолчанию 0.5 с), ставит sweeping = false, останавливает звук движения, играет "snd_stop" на SND_CHANNEL_BODY и откладывает EV_SecurityCam_ReverseSweep через sweepWait секунд.
====================
*/
	void					Event_Pause( void );
/*
====================
[EN] Event_Alert: alarm handler posted sightTime seconds after the player is first seen. Sets alertMode = ACTIVATED, stops sounds, plays "snd_activate", calls ActivateTargets(this), cancels any pending Event_ContinueSweep and posts a new Event_ContinueSweep after spawnarg "wait" (default 20 s).
[RU] Event_Alert: обработчик тревоги, откладывается через sightTime секунд после первого обнаружения игрока. Ставит alertMode = ACTIVATED, останавливает звуки, играет "snd_activate", вызывает ActivateTargets(this), отменяет ожидающий Event_ContinueSweep и заново откладывает Event_ContinueSweep через spawnarg "wait" (по умолчанию 20 с).
====================
*/
	void					Event_Alert( void );
/*
====================
[EN] Event_AddLight: spawns a spot light matching the scan cone when spawnarg "spotLight" is set in Spawn(). Computes view direction GetAxis() with NormalVectors(right, up), target = origin + dir * scanDist, cone edge points using tan(scanFov*PI/360) and lightOffset spawnarg (default 0 0 0), builds an idDict (origin, light_target, light_right, light_up, angle = yaw of physics axis[0]), spawns an idLight via gameLocal.SpawnEntityType(idLight::Type), binds it to this camera (Bind(this, true)) and updates its visuals.
[RU] Event_AddLight: создаёт прожектор под конус сканирования, если в Spawn() задан spawnarg "spotLight". Вычисляет направление GetAxis() и NormalVectors(right, up), target = origin + dir * scanDist, краевые точки конуса через tan(scanFov*PI/360) и spawnarg lightOffset (по умолчанию 0 0 0), собирает idDict (origin, light_target, light_right, light_up, angle = yaw физической оси axis[0]), создаёт idLight через gameLocal.SpawnEntityType(idLight::Type), привязывает его к камере (Bind(this, true)) и обновляет визуал.
====================
*/
	void					Event_AddLight( void );
};

#endif /* !__GAME_SECURITYCAMERA_H__ */
