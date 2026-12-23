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

  SecurityCamera.cpp

  Security camera that triggers targets when player is in view

*/

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"


// [EN] Translation of the header comment above: "SecurityCamera.cpp - a
//      security camera that activates its targets when the player is in view."
// [RU] Перевод заголовочного комментария выше: «SecurityCamera.cpp — охранная
//      камера, которая активирует свои цели, когда игрок находится в поле зрения».

/*
===============================================================================

	[EN] File overview (SecurityCamera.cpp): implements idSecurityCamera, the map
	     entity ("security_camera") that slowly sweeps its view left and right
	     like a CCTV camera and fires its targets when it spots a player.
	     Lifecycle: Spawn() parses spawnargs (sweepAngle, scanFov, scanDist...),
	     builds a collision trace model, stores its PVS area and starts the
	     TH_THINK loop; Think() runs physics, checks CanSeePlayer() (PVS filter,
	     distance, cone dot product, opaque trace) and updates the alert state
	     (SCANNING -> ALERT -> ACTIVATED -> LOSINGINTEREST -> SCANNING). The
	     behaviour is driven by posted events (EV_SecurityCam_*) and an optional
	     spot light entity is spawned as a child (Event_AddLight). Killed() swaps
	     in a rigid body so the destroyed camera falls. Saved with Save()/Restore().
	     Terms: spawnargs = map entity key/value settings; PVS = Potentially Visible
	     Set, precomputed area-to-area visibility; trace = ray/shape sweep returning
	     trace_t; think flags = per-entity update mask bits (TH_THINK,
	     TH_UPDATEVISUALS); event = deferred method call on the game event queue;
	     SND_CHANNEL_* = sound mixer channel selector; MASK_* / CONTENTS_* = collision
	     filter and content bits.

	[RU] Обзор файла (SecurityCamera.cpp): реализует idSecurityCamera — сущность
	     карты ("security_camera"), которая медленно поворачивает взгляд влево-
	     вправо, как камера наблюдения, и активирует свои цели, заметив игрока.
	     Жизненный цикл: Spawn() разбирает spawnargs (sweepAngle, scanFov,
	     scanDist...), строит коллизионную trace-модель, запоминает PVS-зону и
	     запускает цикл TH_THINK; Think() считает физику, проверяет
	     CanSeePlayer() (фильтр PVS, дистанция, скалярное произведение конуса,
	     трассировка непрозрачных препятствий) и обновляет состояние тревоги
	     (SCANNING -> ALERT -> ACTIVATED -> LOSINGINTEREST -> SCANNING).
	     Поведением управляют отложенные события (EV_SecurityCam_*), а
	     необязательный источник света создаётся дочерним (Event_AddLight).
	     Killed() подменяет физику на твёрдое тело, чтобы разрушенная камера
	     упала. Состояние сохраняется через Save()/Restore().
	     Термины: spawnargs — пары «ключ-значение» сущности на карте; PVS —
	     Potentially Visible Set, заранее рассчитанная видимость зон; trace —
	     «протягивание» луча/формы, возвращающее trace_t; think flags — биты
	     маски обновления сущности (TH_THINK, TH_UPDATEVISUALS); событие —
	     отложенный вызов метода через очередь событий игры; SND_CHANNEL_* —
	     канал микшера; MASK_* / CONTENTS_* — биты фильтра и содержимого коллизий.

===============================================================================
*/
/***********************************************************************

  idSecurityCamera
	
***********************************************************************/

// [EN] Event definitions (EV_*) used by idSecurityCamera. Each const idEventDef
//      registers a named event with the class event system; names in angle
//      brackets such as "<reverseSweep>" are internal (hidden from scripts):
//      EV_SecurityCam_ReverseSweep - flips sweep direction and starts a new leg;
//      EV_SecurityCam_ContinueSweep - resumes sweeping after alert/pause;
//      EV_SecurityCam_Pause - end of a sweep leg; waits sweepWait then reverses;
//      EV_SecurityCam_Alert - activates the camera targets after sightTime sec;
//      EV_SecurityCam_AddLight - creates the optional spot light after spawn.
// [RU] Определения событий (EV_*) для idSecurityCamera. Каждый const idEventDef
//      регистрирует именованное событие в системе событий; имена в угловых
//      скобках вроде "<reverseSweep>" — внутренние (скрыты от скриптов):
//      EV_SecurityCam_ReverseSweep — меняет направление и начинает новый проход;
//      EV_SecurityCam_ContinueSweep — возобновляет движение после тревоги/паузы;
//      EV_SecurityCam_Pause — конец прохода: пауза sweepWait и разворот;
//      EV_SecurityCam_Alert — активирует цели камеры через sightTime секунд;
//      EV_SecurityCam_AddLight — создаёт необязательный прожектор после спавна.
const idEventDef EV_SecurityCam_ReverseSweep( "<reverseSweep>" );
const idEventDef EV_SecurityCam_ContinueSweep( "<continueSweep>" );
const idEventDef EV_SecurityCam_Pause( "<pause>" );
const idEventDef EV_SecurityCam_Alert( "<alert>" );
const idEventDef EV_SecurityCam_AddLight( "<addLight>" );

// [EN] CLASS_DECLARATION / END_CLASS register idSecurityCamera as an idEntity
// [RU] CLASS_DECLARATION / END_CLASS регистрируют idSecurityCamera как наследника idEntity
// [EN] subclass in Doom 3's runtime class system and map each global EV_* event id
// [RU] в системе классов Doom 3 и сопоставляют каждый глобальный id события EV_*
// [EN] to the member function that handles it.
// [RU] методу-обработчику.
CLASS_DECLARATION( idEntity, idSecurityCamera )
	EVENT( EV_SecurityCam_ReverseSweep,		idSecurityCamera::Event_ReverseSweep )
	EVENT( EV_SecurityCam_ContinueSweep,	idSecurityCamera::Event_ContinueSweep )
	EVENT( EV_SecurityCam_Pause,			idSecurityCamera::Event_Pause )
	EVENT( EV_SecurityCam_Alert,			idSecurityCamera::Event_Alert )
	EVENT( EV_SecurityCam_AddLight,			idSecurityCamera::Event_AddLight )
END_CLASS

/*
================
idSecurityCamera::Save
================
*/
/*
====================
[EN] idSecurityCamera::Save: writes the camera's full dynamic state into a
     savegame. Fields written (all defined in SecurityCamera.h):
       angle - base yaw in degrees at the start of the current sweep leg;
       sweepAngle - absolute sweep range in degrees;
       modelAxis - model/physics axis index (0..2) used as view direction;
       flipAxis - true if the view direction is negated;
       scanDist - sight range in world units;
       scanFov - field of view in degrees;
       sweepStart / sweepEnd - gameLocal.time timestamps in ms when the current
         sweep leg started and should end (kept in float fields);
       negativeSweep - sweep direction flag (true = yaw increases);
       sweeping - true while the camera is actively rotating;
       alertMode - current alert state (enum SCANNING..ACTIVATED);
       stopSweeping - timestamp in ms when the sweep was interrupted by sight;
       scanFovCos - cos(scanFov / 2) threshold for the sight cone test;
       viewOffset - local offset of the render view origin (world units);
       pvsArea - PVS area index the camera stands in;
     then serializes physicsObj (rigid body used after death) and its collision
     trace model trm.
     @param savefile [EN] savegame writer supplied by the engine.
     @param savefile [RU] объект записи сохранения, переданный движком.
[RU] idSecurityCamera::Save: записывает полное динамическое состояние камеры в
     сохранение. Сохраняются поля (объявлены в SecurityCamera.h):
       angle — базовый yaw в градусах на старте текущего прохода;
       sweepAngle — абсолютный размах поворота в градусах;
       modelAxis — номер оси модели/физики (0..2), задающей направление взгляда;
       flipAxis — инверсия направления взгляда;
       scanDist — дальность зрения в мировых юнитах;
       scanFov — угол обзора в градусах;
       sweepStart / sweepEnd — метки gameLocal.time в мс начала и конца
         текущего прохода (хранятся в полях float);
       negativeSweep — направление поворота (true — yaw растёт);
       sweeping — идёт ли сейчас вращение;
       alertMode — текущее состояние тревоги (enum SCANNING..ACTIVATED);
       stopSweeping — время в мс, когда проход прервали из-за замеченного игрока;
       scanFovCos — порог cos(scanFov / 2) для проверки конуса зрения;
       viewOffset — локальное смещение точки обзора (мировые юниты);
       pvsArea — индекс PVS-зоны, где стоит камера;
     затем сериализуются physicsObj (твёрдое тело после смерти) и его
     коллизионная trace-модель trm.
====================
*/
void idSecurityCamera::Save( idSaveGame *savefile ) const {
	savefile->WriteFloat( angle );
	savefile->WriteFloat( sweepAngle );
	savefile->WriteInt( modelAxis );
	savefile->WriteBool( flipAxis );
	savefile->WriteFloat( scanDist );
	savefile->WriteFloat( scanFov );
							
	savefile->WriteFloat( sweepStart );
	savefile->WriteFloat( sweepEnd );
	savefile->WriteBool( negativeSweep );
	savefile->WriteBool( sweeping );
	savefile->WriteInt( alertMode );
	savefile->WriteFloat( stopSweeping );
	savefile->WriteFloat( scanFovCos );

	savefile->WriteVec3( viewOffset );
							
	savefile->WriteInt( pvsArea );
	savefile->WriteStaticObject( physicsObj );
	savefile->WriteTraceModel( trm );
}

/*
================
idSecurityCamera::Restore
================
*/
/*
====================
[EN] idSecurityCamera::Restore: reads back, in the same order as Save(), all
     camera fields (angle, sweepAngle, modelAxis, flipAxis, scanDist, scanFov,
     sweepStart, sweepEnd, negativeSweep, sweeping, alertMode, stopSweeping,
     scanFovCos, viewOffset, pvsArea), then restores physicsObj and trm. Called
     by the savegame loader after the entity has been created and linked.
     @param savefile [EN] savegame reader supplied by the engine.
     @param savefile [RU] объект чтения сохранения, переданный движком.
[RU] idSecurityCamera::Restore: читает в том же порядке, что и Save(), все поля
     камеры (angle, sweepAngle, modelAxis, flipAxis, scanDist, scanFov,
     sweepStart, sweepEnd, negativeSweep, sweeping, alertMode, stopSweeping,
     scanFovCos, viewOffset, pvsArea), затем восстанавливает physicsObj и trm.
     Вызывается загрузчиком сохранения после создания и привязки сущности.
====================
*/
void idSecurityCamera::Restore( idRestoreGame *savefile ) {
	savefile->ReadFloat( angle );
	savefile->ReadFloat( sweepAngle );
	savefile->ReadInt( modelAxis );
	savefile->ReadBool( flipAxis );
	savefile->ReadFloat( scanDist );
	savefile->ReadFloat( scanFov );
							
	savefile->ReadFloat( sweepStart );
	savefile->ReadFloat( sweepEnd );
	savefile->ReadBool( negativeSweep );
	savefile->ReadBool( sweeping );
	savefile->ReadInt( alertMode );
	savefile->ReadFloat( stopSweeping );
	savefile->ReadFloat( scanFovCos );

	savefile->ReadVec3( viewOffset );
							
	savefile->ReadInt( pvsArea );
	savefile->ReadStaticObject( physicsObj );
	savefile->ReadTraceModel( trm );
}

/*
================
idSecurityCamera::Spawn
================
*/
/*
====================
[EN] idSecurityCamera::Spawn: initializes the camera when the map loads.
     Reads spawnargs: sweepAngle (degrees, default 90; negative value means
     "sweep increasing yaw"), health (default 100; if non-zero the camera can be
     damaged), scanFov (degrees, default 90), scanDist (world units, default 200),
     flipAxis (bool), modelAxis (0..2, silently reset to 0 if out of range),
     viewOffset (vector, default "0 0 0"), spotLight (bool, spawns a matching
     idLight via EV_SecurityCam_AddLight), cameraTarget (default: own name),
     clipmodel (collision model; falls back to the visual "model").
     Side effects: converts negative sweepAngle into the negativeSweep flag and
     abs() value, precomputes scanFovCos = cos(half FOV), takes the initial yaw
     from the physics axis, starts the sweep, sets alert mode SCANNING, enables
     TH_THINK, makes the entity damageable when health is non-zero, stores the
     PVS area, builds trm and sets solidity/clipmask, then calls
     UpdateChangeableSpawnArgs(NULL). Calls gameLocal.Error on a bad model.
     Locals: str - scratch string for cameraTarget/model names.
     @return [EN] none (void); early return after gameLocal.Error on bad model.
     @return [RU] нет (void); досрочный выход после gameLocal.Error при плохой модели.
[RU] idSecurityCamera::Spawn: инициализирует камеру при загрузке карты.
     Читает spawnargs: sweepAngle (градусы, по умолчанию 90; отрицательное
     значение означает «yaw растёт»), health (по умолчанию 100; если не 0,
     камеру можно повредить), scanFov (градусы, по умолчанию 90), scanDist
     (мировые юниты, по умолчанию 200), flipAxis (bool), modelAxis (0..2, при
     выходе за диапазон молча становится 0), viewOffset (вектор, "0 0 0"),
     spotLight (bool — создаёт соответствующий idLight через
     EV_SecurityCam_AddLight), cameraTarget (по умолчанию — собственное имя),
     clipmodel (коллизионная модель; иначе визуальная "model").
     Побочные эффекты: отрицательный sweepAngle превращается в флаг
     negativeSweep и abs()-значение, заранее считается scanFovCos = cos(половины
     FOV), начальный yaw берётся из оси физики, запускается проход, ставится
     режим SCANNING, включается TH_THINK, при health != 0 сущность становится
     уязвимой, запоминается PVS-зона, строится trm, задаются solid/маска
     столкновений и вызывается UpdateChangeableSpawnArgs(NULL). При плохой
     модели вызывает gameLocal.Error.
     Локальные: str — временная строка для имён cameraTarget/model.
====================
*/
void idSecurityCamera::Spawn( void ) {
	// [EN] str: scratch string used below to hold cameraTarget, clipmodel and model names (default cameraTarget = own name).
	// [RU] str: временная строка ниже — хранит имена cameraTarget, clipmodel и model (cameraTarget по умолчанию равен имени камеры).
	idStr	str;

	// [EN] spawnargs block: sweepAngle in degrees (default 90, sign sets direction), health (default 100; idEntity field used for damage), scanFov in degrees (default 90), scanDist in world units (default 200), flipAxis bool. modelAxis below is clamped to 0..2.
	// [RU] блок spawnargs: sweepAngle в градусах (по умолчанию 90, знак задаёт направление), health (по умолчанию 100; поле idEntity для урона), scanFov в градусах (90), scanDist в мировых юнитах (200), flipAxis bool. modelAxis ниже ограничивается 0..2.
	sweepAngle	= spawnArgs.GetFloat( "sweepAngle", "90" );
	health		= spawnArgs.GetInt( "health", "100" );
	scanFov		= spawnArgs.GetFloat( "scanFov", "90" );
	scanDist	= spawnArgs.GetFloat( "scanDist", "200" );
	flipAxis	= spawnArgs.GetBool( "flipAxis" );

	modelAxis	= spawnArgs.GetInt( "modelAxis" );
	if ( modelAxis < 0 || modelAxis > 2 ) {
		modelAxis = 0;
	}

	// [EN] viewOffset: local view-position offset from the camera origin (world units). If spawnarg spotLight is true, queue EV_SecurityCam_AddLight for 0 ms (next event processing) so the light is spawned once the entity is fully set up.
	// [RU] viewOffset: локальное смещение точки обзора от origin камеры (мировые юниты). Если spawnarg spotLight истинен, событие EV_SecurityCam_AddLight ставится в очередь на 0 мс (ближайшая обработка событий), чтобы свет создался после полной настройки сущности.
	spawnArgs.GetVector( "viewOffset", "0 0 0", viewOffset );

	if ( spawnArgs.GetBool( "spotLight" ) ) {
		PostEventMS( &EV_SecurityCam_AddLight, 0 );
	}

	// [EN] A negative sweepAngle means the camera sweeps toward increasing yaw: remember it in negativeSweep and keep the magnitude in sweepAngle (degrees). scanFovCos = cos(scanFov * PI / 360) = cosine of half the FOV in radians, later compared with the dot product of view axis and direction-to-player.
	// [RU] Отрицательный sweepAngle означает поворот в сторону увеличения yaw: запоминаем в negativeSweep, а в sweepAngle храним модуль (градусы). scanFovCos = cos(scanFov * PI / 360) = косинус половины угла обзора в радианах; позже сравнивается со скалярным произведением оси взгляда и направления на игрока.
	negativeSweep = ( sweepAngle < 0 ) ? true : false;
	sweepAngle = abs( sweepAngle );

	scanFovCos = cos( scanFov * idMath::PI / 360.0f );

	// [EN] angle: base yaw (degrees) of the current sweep leg, taken from the entity's initial physics orientation. StartSweep() begins the timer, SetAlertMode(SCANNING) sets the initial state (and shader skin), BecomeActive(TH_THINK) enables Think() each frame.
	// [RU] angle: базовый yaw (градусы) текущего прохода, берётся из начальной ориентации физики. StartSweep() запускает таймер, SetAlertMode(SCANNING) ставит начальное состояние (и скин-шейдер), BecomeActive(TH_THINK) включает Think() каждый кадр.
	angle = GetPhysics()->GetAxis().ToAngles().yaw;
	StartSweep();
	SetAlertMode( SCANNING );
	BecomeActive( TH_THINK );

	// [EN] health is inherited from idEntity (spawnarg above); any non-zero value makes the camera damageable (fl.takedamage) so it can be broken.
	// [RU] health наследуется от idEntity (spawnarg выше); любое ненулевое значение делает камеру уязвимой (fl.takedamage), чтобы её можно было разбить.
	if ( health ) {
		fl.takedamage = true;
	}

	// [EN] pvsArea: index of the renderer visibility area (PVS area) containing the camera origin; used by CanSeePlayer() to set up a PVS handle.
	// [RU] pvsArea: индекс зоны видимости рендерера (PVS-зоны), в которой находится origin камеры; используется в CanSeePlayer() для создания PVS-дескриптора.
	pvsArea = gameLocal.pvs.GetPVSArea( GetPhysics()->GetOrigin() );
	// if no target specified use ourself
	// [EN] Default cameraTarget to the camera's own name: idEntity uses cameraTarget for remote render-map shaders. If the spawnarg is empty, write own name back into spawnArgs.
	// [RU] По умолчанию cameraTarget — собственное имя камеры: idEntity использует cameraTarget для шейдеров удалённой карты рендера. Если spawnarg пуст, его имя записывается обратно в spawnArgs.
	str = spawnArgs.GetString( "cameraTarget" );
	if ( str.Length() == 0 ) {
		spawnArgs.Set( "cameraTarget", spawnArgs.GetString( "name" ) );
	}

	// [EN] Translation of the comment above: collision model setup. First try spawnarg "clipmodel"; if empty, use the visual "model" spawnarg. TrmFromModel converts the model into trace model trm; failure is fatal (gameLocal.Error) and then returns.
	// [RU] Перевод комментария выше: настройка коллизионной модели. Сначала пробуется spawnarg "clipmodel"; если пуст — визуальный "model". TrmFromModel превращает модель в trace-модель trm; ошибка фатальна (gameLocal.Error), после чего идёт return.
	// check if a clip model is set
	spawnArgs.GetString( "clipmodel", "", str );
	if ( !str[0] ) {
		str = spawnArgs.GetString( "model" );		// use the visual model
	}

	if ( !collisionModelManager->TrmFromModel( str, trm ) ) {
		gameLocal.Error( "idSecurityCamera '%s': cannot load collision model %s", name.c_str(), str.c_str() );
		return;
	}

	// [EN] Make the camera a solid collision object (CONTENTS_SOLID) and let its physics collide with solid world, bodies, corpses and moveable clips (MASK_* / CONTENTS_* bit masks).
	// [RU] Камера становится твёрдым объектом коллизий (CONTENTS_SOLID); физика сталкивается с твёрдым миром, телами, трупами и подвижными клипами (битовые маски MASK_* / CONTENTS_*).
	GetPhysics()->SetContents( CONTENTS_SOLID );
	GetPhysics()->SetClipMask( MASK_SOLID | CONTENTS_BODY | CONTENTS_CORPSE | CONTENTS_MOVEABLECLIP );
	// setup the physics
	// [EN] Apply changeable spawnargs through the standard idEntity hook (with NULL = re-read own spawnArgs), finishing the setup.
	// [RU] Применить изменяемые spawnargs через стандартный хук idEntity (NULL = перечитать собственные spawnArgs), завершая настройку.
	UpdateChangeableSpawnArgs( NULL );
}

/*
================
idSecurityCamera::Event_AddLight
================
*/
/*
====================
[EN] idSecurityCamera::Event_AddLight: creates an idLight spotlight that matches
     the camera's field of view and attaches it to the camera. Posted by Spawn()
     when spawnarg "spotLight" is set. Computes the view axis dir = GetAxis();
     target = origin + dir * scanDist; the up/right edge rays are dir tilted by
     tan(half scanFov) along the camera's up/right vectors, scaled to scanDist and
     expressed relative to target, which is exactly what a projected Doom 3
     spotlight expects (light_target, light_up, light_right). lightOffset shifts
     the light's own origin; "angle" is the yaw of axis[0]. The new entity is
     bound to this camera with Bind(this, true) so it follows the camera.
     Locals: args - spawnargs for the new light; right/up - camera side and up
     vectors, later reused for the edge ray vectors relative to target; target -
     point scanDist ahead on the view axis; temp - declared but NEVER used
     (original dead local); dir - camera view axis; radius - tan(half scanFov);
     lightOffset - spawnarg offset of the light origin from the camera;
     spotLight - the spawned idLight (may be NULL if spawn failed).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::Event_AddLight: создаёт прожектор idLight, совпадающий с
     полем зрения камеры, и прикрепляет его к камере. Ставится в очередь из
     Spawn(), если задан spawnarg "spotLight". Вычисляет ось взгляда dir =
     GetAxis(); target = origin + dir * scanDist; крайние лучи up/right — это dir,
     наклонённый на tan(половины scanFov) вдоль up/right камеры, умноженный на
     scanDist и взятый относительно target — именно это ожидает проекционный
     источник света Doom 3 (light_target, light_up, light_right). lightOffset
     сдвигает origin самого света; "angle" — yaw оси axis[0]. Новая сущность
     привязывается к камере через Bind(this, true) и следует за ней.
     Локальные: args — spawnargs нового света; right/up — боковой и верхний
     векторы камеры (потом переиспользуются как лучи краёв относительно target);
     target — точка в scanDist вперёд по оси взгляда; temp — объявлена, но НИГДЕ
     не используется (мёртвая переменная оригинала); dir — ось взгляда камеры;
     radius — tan(половины scanFov); lightOffset — смещение origin света из
     spawnarg; spotLight — созданный idLight (может быть NULL при неудаче).
====================
*/
void idSecurityCamera::Event_AddLight( void ) {
	idDict	args;
	idVec3	right, up, target, temp;
	idVec3	dir;
	float	radius;
	idVec3	lightOffset;
	idLight	*spotLight;
	
	// [EN] Build an orthonormal right/up basis around the camera view axis dir (NormalVectors). target: point scanDist world units ahead. radius = tan(scanFov/2 in radians) is the half-width of the view frustum at distance 1.
	// [RU] Строим ортонормированный базис right/up вокруг оси взгляда dir (NormalVectors). target — точка на scanDist мировых юнитов впереди. radius = tan(scanFov/2 в радианах) — полуширина конуса зрения на расстоянии 1.
	dir = GetAxis();
	dir.NormalVectors( right, up );
	target = GetPhysics()->GetOrigin() + dir * scanDist;
		
	radius = tan( scanFov * idMath::PI / 360.0f );
	up = dir + up * radius;
	up.Normalize();
	up = GetPhysics()->GetOrigin() + up * scanDist;
	up -= target;
	
	right = dir + right * radius;
	right.Normalize();
	right = GetPhysics()->GetOrigin() + right * scanDist;
	right -= target;

	// [EN] lightOffset: optional world-axes offset added to the camera origin for the light. Fill the new light's spawnargs: origin, projection target and the up/right edge vectors relative to target; "angle" is the yaw (degrees) of physics axis[0].
	// [RU] lightOffset: необязательное смещение origin света в мировых осях. Заполняем spawnargs нового света: origin, target проекции и векторы краёв up/right относительно target; "angle" — yaw (градусы) физической оси axis[0].
	spawnArgs.GetVector( "lightOffset", "0 0 0", lightOffset );
	
	args.Set( "origin", ( GetPhysics()->GetOrigin() + lightOffset ).ToString() );
	args.Set( "light_target", target.ToString() );
	args.Set( "light_right", right.ToString() );
	args.Set( "light_up", up.ToString() );
	args.SetFloat( "angle", GetPhysics()->GetAxis()[0].ToYaw() );

	// [EN] Spawn the light entity, bind it to this camera (second arg true = keep orientation) and refresh its visuals. Quirk: the light angle uses axis[0] regardless of modelAxis.
	// [RU] Создаём сущность света, привязываем к камере (второй аргумент true — сохранять ориентацию) и обновляем визуал. Особенность: угол света берётся из axis[0] независимо от modelAxis.
	spotLight = static_cast<idLight *>( gameLocal.SpawnEntityType( idLight::Type, &args ) );
	spotLight->Bind( this, true );
	spotLight->UpdateVisuals();
}

/*
================
idSecurityCamera::DrawFov
================
*/
/*
====================
[EN] idSecurityCamera::DrawFov: draws the camera's field-of-view cone on screen
     for debugging, but only when the cvar g_showEntityInfo is true (called from
     Think()). It uses gameRenderWorld->DebugLine to draw a 12-segment outer circle
     at distance scanDist (red), rays from the camera origin to each outer point
     (red), an inner circle at half radius (blue) and lines from inner points to
     the cone center (blue). Purely visual, no gameplay effect; debug lines stay
     for one frame unless re-issued.
     Locals: i - loop index for the 12 circle segments; radius - tan(half scanFov)
     half-width at unit distance; a - segment angle (radians); s, c - sin/cos of a;
     halfRadius - half of radius (inner ring); right, up - basis vectors of the
     camera view; color - red RGBA for outer cone; color2 - blue RGBA for inner
     cone; lastPoint/point - previous/current outer ring point at scanDist;
     lastHalfPoint/halfPoint - previous/current inner ring point;
     center - point scanDist ahead on the view axis; dir - view axis.
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::DrawFov: рисует конус обзора камеры на экране для
     отладки, только если cvar g_showEntityInfo истинен (вызывается из Think()).
     Через gameRenderWorld->DebugLine рисует внешнюю окружность из 12 сегментов
     на расстоянии scanDist (красным), лучи от origin камеры к каждой внешней
     точке (красным), внутреннюю окружность половинного радиуса (синим) и линии
     от внутренних точек к центру конуса (синим). Чисто визуально, на геймплей не
     влияет; отладочные линии живут один кадр, если не перерисовать.
     Локальные: i — индекс 12 сегментов; radius — tan(половины scanFov), ширина
     на единичном расстоянии; a — угол сегмента (радианы); s, c — sin/cos(a);
     halfRadius — половина radius (внутреннее кольцо); right, up — базис камеры;
     color — красный RGBA внешнего конуса; color2 — синий RGBA внутреннего;
     lastPoint/point — предыдущая/текущая точка внешнего кольца на scanDist;
     lastHalfPoint/halfPoint — предыдущая/текущая точка внутреннего кольца;
     center — точка на scanDist вперёд по оси взгляда; dir — ось взгляда.
====================
*/
void idSecurityCamera::DrawFov( void ) {
	int i;
	float radius, a, s, c, halfRadius;
	idVec3 right, up;
	idVec4 color(1, 0, 0, 1), color2(0, 0, 1, 1);
	idVec3 lastPoint, point, lastHalfPoint, halfPoint, center;

	// [EN] dir: camera view axis; right/up: perpendicular basis from NormalVectors. radius = tan(half FOV) is the outer ring half-width at unit distance; lastPoint/lastHalfPoint start at the top of each ring (up direction) on the circle plane at scanDist; center is the cone tip at scanDist.
	// [RU] dir: ось взгляда; right/up: перпендикулярный базис из NormalVectors. radius = tan(половины FOV) — полуширина внешнего кольца на единичном расстоянии; lastPoint/lastHalfPoint стартуют сверху каждого кольца (направление up) в плоскости на scanDist; center — вершина конуса на scanDist.
	idVec3 dir = GetAxis();
	dir.NormalVectors( right, up );

	radius = tan( scanFov * idMath::PI / 360.0f );
	halfRadius = radius * 0.5f;
	lastPoint = dir + up * radius;
	lastPoint.Normalize();
	lastPoint = GetPhysics()->GetOrigin() + lastPoint * scanDist;
	lastHalfPoint = dir + up * halfRadius;
	lastHalfPoint.Normalize();
	lastHalfPoint = GetPhysics()->GetOrigin() + lastHalfPoint * scanDist;
	center = GetPhysics()->GetOrigin() + dir * scanDist;
	// [EN] 12-segment loop: a = angle around the view axis; SinCos(a, s, c) gives point = normalize(dir + right*sin(a)*radius + up*cos(a)*radius) * scanDist; draw outer ring segment, ray from origin to point (red); inner ring uses halfRadius and lines to center (blue).
	// [RU] Цикл из 12 сегментов: a — угол вокруг оси взгляда; SinCos(a, s, c) даёт point = normalize(dir + right*sin(a)*radius + up*cos(a)*radius) * scanDist; рисуем сегмент внешнего кольца и луч из origin в point (красным); внутреннее кольцо — halfRadius и линии к center (синим).
	for ( i = 1; i < 12; i++ ) {
		a = idMath::TWO_PI * i / 12.0f;
		idMath::SinCos( a, s, c );
		point = dir + right * s * radius + up * c * radius;
		point.Normalize();
		point = GetPhysics()->GetOrigin() + point * scanDist;
		gameRenderWorld->DebugLine( color, lastPoint, point );
		gameRenderWorld->DebugLine( color, GetPhysics()->GetOrigin(), point );
		lastPoint = point;

		halfPoint = dir + right * s * halfRadius + up * c * halfRadius;
		halfPoint.Normalize();
		halfPoint = GetPhysics()->GetOrigin() + halfPoint * scanDist;
		gameRenderWorld->DebugLine( color2, point, halfPoint );
		gameRenderWorld->DebugLine( color2, lastHalfPoint, halfPoint );
		lastHalfPoint = halfPoint;

		gameRenderWorld->DebugLine( color2, halfPoint, center );
	}
}

/*
================
idSecurityCamera::GetRenderView
================
*/
/*
====================
[EN] idSecurityCamera::GetRenderView: returns the entity's renderView_t (used by
     remote render-map shaders / cameraTarget) patched for this security camera:
     square field of view fov_x = fov_y = scanFov (degrees; original uses the same
     value vertically and horizontally), viewaxis rebuilt from the current view
     axis (GetAxis(), converted to angles then back to a matrix) and vieworg =
     physics origin + viewOffset. Calls idEntity::GetRenderView() for the base.
     @return [EN] pointer to the entity-owned renderView_t (not to be deleted).
     @return [RU] указатель на renderView_t, принадлежащий сущности (удалять нельзя).
[RU] idSecurityCamera::GetRenderView: возвращает renderView_t сущности
     (используется шейдерами удалённой карты рендера / cameraTarget), настроенный
     под камеру: квадратный угол обзора fov_x = fov_y = scanFov (градусы; в
     оригинале одно значение и по горизонтали, и по вертикали), viewaxis
     пересобран из текущей оси взгляда (GetAxis() → углы → матрица), vieworg =
     origin физики + viewOffset. Базовая версия берётся из idEntity::GetRenderView().
====================
*/
renderView_t *idSecurityCamera::GetRenderView() {
	// [EN] rv: base render view structure owned by idEntity. Overwrite FOV (degrees), view axes and view position with camera-specific values.
	// [RU] rv: базовая структура вида из idEntity. Перезаписываем FOV (градусы), оси и позицию вида значениями камеры.
	renderView_t *rv = idEntity::GetRenderView();
	rv->fov_x = scanFov;
	rv->fov_y = scanFov;
	rv->viewaxis = GetAxis().ToAngles().ToMat3();
	rv->vieworg = GetPhysics()->GetOrigin() + viewOffset;
	return rv;
}

/*
================
idSecurityCamera::CanSeePlayer
================
*/
/*
====================
[EN] idSecurityCamera::CanSeePlayer: returns true if any player is currently
     visible to the camera. Optimization pipeline per client: (1) take a PVS handle
     for the camera's own pvsArea; (2) skip NULL, non-player or fl.notarget
     entities; (3) PVS test - if the player's areas are not in the camera's PVS,
     it cannot be seen (areas are precomputed visibility regions); (4) distance
     test - player must be within scanDist world units; (5) FOV cone test -
     normalized direction dotted with camera forward axis must be >= scanFovCos;
     (6) line-of-sight trace from the camera origin to the player's eye point with
     MASK_OPAQUE, ignoring this camera; visible if the trace hit nothing
     (fraction == 1.0) or hit exactly that player entity. Frees the PVS handle on
     every exit path.
     Locals: i - client index; dist - distance to player origin (world units);
     ent - client entity cast to idPlayer; tr - trace result (trace_t);
     dir - normalized vector from camera to player (length = dist);
     handle - temporary PVS handle; eye - player eye offset returned by EyeOffset().
     @return [EN] true if any player is in range, inside the view cone and not
     blocked by opaque geometry; otherwise false.
     @return [RU] true, если какой-либо игрок в пределах дальности, внутри конуса
     зрения и не закрыт непрозрачной геометрией; иначе false.
[RU] idSecurityCamera::CanSeePlayer: возвращает true, если камере сейчас виден
     хотя бы один игрок. Конвейер проверок для каждого клиента: (1) берём
     PVS-дескриптор для собственной pvsArea камеры; (2) пропускаем NULL, не
     игроков и сущности с fl.notarget; (3) проверка PVS — если зоны игрока не
     входят в PVS камеры, он не видим (зоны — заранее рассчитанные области
     видимости); (4) дистанция — игрок ближе scanDist мировых юнитов; (5) конус
     обзора — нормированное направление, скалярно умноженное на ось взгляда,
     должно быть >= scanFovCos; (6) трассировка линии видимости от origin камеры
     до точки глаз игрока с MASK_OPAQUE, игнорируя саму камеру; видно, если луч
     ничего не задел (fraction == 1.0) или задел именно этого игрока. PVS-дескриптор
     освобождается на каждом пути выхода.
     Локальные: i — индекс клиента; dist — расстояние до origin игрока (мировые
     юниты); ent — сущность клиента, приведённая к idPlayer; tr — результат
     трассировки (trace_t); dir — нормированный вектор от камеры к игроку (длина
     = dist); handle — временный PVS-дескриптор; eye — смещение глаз игрока из
     EyeOffset().
====================
*/
bool idSecurityCamera::CanSeePlayer( void ) {
	int i;
	float dist;
	idPlayer *ent;
	trace_t tr;
	idVec3 dir;
	pvsHandle_t handle;

	// [EN] handle: PVS handle for the camera's own area (gameLocal.pvs is the map's idPVS). Loop only over gameLocal.numClients slots of gameLocal.entities (players live in the first client slots).
	// [RU] handle: PVS-дескриптор собственной зоны камеры (gameLocal.pvs — idPVS карты). Цикл только по первым gameLocal.numClients слотам gameLocal.entities (игроки живут в клиентских слотах).
	handle = gameLocal.pvs.SetupCurrentPVS( pvsArea );

	// [EN] ent: slot cast to idPlayer (may be NULL). Skip empty slots and players flagged fl.notarget (never targeted/attacked, e.g. during cinematics/debug).
	// [RU] ent: слот, приведённый к idPlayer (может быть NULL). Пропускаем пустые слоты и игроков с флагом fl.notarget (не цель/не атакуются, например в катсценах/отладке).
	for ( i = 0; i < gameLocal.numClients; i++ ) {
		ent = static_cast<idPlayer*>(gameLocal.entities[ i ]);

		if ( !ent || ( ent->fl.notarget ) ) {
			continue;
		}

	// [EN] Translation of the comment above: PVS reject. InCurrentPVS(handle, playerAreas, count) checks whether any area the player occupies is in the camera's potentially visible set; if not, no geometry line of sight needs to be traced.
	// [RU] Перевод комментария выше: отсечение по PVS. InCurrentPVS(handle, playerAreas, count) проверяет, есть ли хоть одна зона игрока в потенциально видимом множестве камеры; если нет — трассировать линию видимости не нужно.
		// if there is no way we can see this player
		if ( !gameLocal.pvs.InCurrentPVS( handle, ent->GetPVSAreas(), ent->GetNumPVSAreas() ) ) {
			continue;
		}

	// [EN] dir: vector camera→player, Normalize() returns its original length in dist (world units). Reject if dist > scanDist (too far) or dot(dir, forward) < scanFovCos (outside the cone; both vectors are unit length, so the dot product is cos of the angle between them).
	// [RU] dir: вектор камера→игрок, Normalize() возвращает исходную длину в dist (мировые юниты). Отсекаем при dist > scanDist (далеко) или dot(dir, вперёд) < scanFovCos (вне конуса; оба вектора единичные, поэтому скалярное произведение — косинус угла между ними).
		dir = ent->GetPhysics()->GetOrigin() - GetPhysics()->GetOrigin();
		dist = dir.Normalize();

		if ( dist > scanDist ) {
			continue;
		}

		if ( dir * GetAxis() < scanFovCos ) {
			continue;
		}

	// [EN] eye: player eye offset (EyeOffset()) added to the player physics origin as trace target. Quirk: the same eye value is used as a world-space offset; the trace aims at player origin + eye.
	// [RU] eye: смещение глаз игрока (EyeOffset()), прибавляемое к origin физики игрока как цель луча. Особенность: значение eye используется как мировое смещение; луч целится в origin игрока + eye.
		idVec3 eye;

		eye = ent->EyeOffset();

	// [EN] TracePoint: cast a ray from the camera origin to the player's eye point through the collision world (gameLocal.clip), colliding only with opaque surfaces (MASK_OPAQUE) and ignoring this camera entity. tr.fraction is 0..1 along the ray; GetTraceEntity(tr) returns the entity hit (if any).
	// [RU] TracePoint: луч из origin камеры в точку глаз игрока через коллизионный мир (gameLocal.clip), только по непрозрачным поверхностям (MASK_OPAQUE), игнорируя саму камеру. tr.fraction — доля 0..1 вдоль луча; GetTraceEntity(tr) возвращает задетую сущность (если есть).
		gameLocal.clip.TracePoint( tr, GetPhysics()->GetOrigin(), ent->GetPhysics()->GetOrigin() + eye, MASK_OPAQUE, this );
	// [EN] Visible if the ray reached the end (fraction 1.0, nothing opaque in the way) or the first hit belongs to the player entity itself. Free the PVS handle before returning true. After the client loop, free the handle and return false.
	// [RU] Видно, если луч дошёл до конца (fraction 1.0, непрозрачных препятствий нет) или первое попадание принадлежит самому игроку. Перед return true PVS-дескриптор освобождается. После цикла клиентов дескриптор освобождается и возвращается false.
		if ( tr.fraction == 1.0 || ( gameLocal.GetTraceEntity( tr ) == ent ) ) {
			gameLocal.pvs.FreeCurrentPVS( handle );
			return true;
		}
	}

	gameLocal.pvs.FreeCurrentPVS( handle );

	return false;
}

/*
================
idSecurityCamera::SetAlertMode
================
*/
/*
====================
[EN] idSecurityCamera::SetAlertMode: switches the camera alert state. Only values
     in range SCANNING(0)..ACTIVATED(3) are accepted into alertMode; an invalid
     value leaves alertMode unchanged (quirk) but the shader parameter is still
     rewritten. Writes alertMode to renderEntity.shaderParms[SHADERPARM_MODE] so
     the model's material/skin can show the state, then calls UpdateVisuals().
     @param alert [EN] requested alert state: SCANNING (sweeping), LOSINGINTEREST
     (lost sight), ALERT (player seen), ACTIVATED (targets fired).
     @param alert [RU] запрошенное состояние: SCANNING (обзор), LOSINGINTEREST
     (потерял из виду), ALERT (увидел игрока), ACTIVATED (цели сработали).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::SetAlertMode: переключает состояние тревоги камеры. В
     alertMode принимаются только значения SCANNING(0)..ACTIVATED(3); при
     недопустимом значении alertMode не меняется (особенность оригинала), но
     параметр шейдера всё равно перезаписывается. Записывает alertMode в
     renderEntity.shaderParms[SHADERPARM_MODE], чтобы материал/скин модели мог
     показать состояние, затем вызывает UpdateVisuals().
====================
*/
void idSecurityCamera::SetAlertMode( int alert ) {
	// [EN] Validate the enum range (SCANNING=0, LOSINGINTEREST=1, ALERT=2, ACTIVATED=3, declared in SecurityCamera.h). SHADERPARM_MODE is the generic shader state parameter used here for the camera skin/overlay.
	// [RU] Проверка диапазона enum (SCANNING=0, LOSINGINTEREST=1, ALERT=2, ACTIVATED=3, объявлен в SecurityCamera.h). SHADERPARM_MODE — универсальный параметр состояния шейдера, здесь для скина/оверлея камеры.
	if (alert >= SCANNING && alert <= ACTIVATED) {
		alertMode = alert;
	}
	renderEntity.shaderParms[ SHADERPARM_MODE ] = alertMode;
	UpdateVisuals();
}

/*
================
idSecurityCamera::Think
================
*/
/*
====================
[EN] idSecurityCamera::Think: per-frame update, called while the entity is active
     on TH_THINK. Steps: (1) if TH_THINK and cvar g_showEntityInfo -> DrawFov();
     (2) if health <= 0 stop TH_THINK and return immediately (original behavior:
     RunPhysics()/Present() are skipped on that frame); (3) RunPhysics();
     (4) if still TH_THINK: when CanSeePlayer() is true and state is SCANNING,
     enter ALERT: remember stopSweeping = current time, cancel the pending sweep
     pause/reverse event, stop moving sound, play snd_sight, schedule
     EV_SecurityCam_Alert after spawnarg sightTime (default 5 s). When the player
     is not visible and state is ALERT, switch to LOSINGINTEREST, cancel the
     alert event and schedule EV_SecurityCam_ContinueSweep after sightResume
     (default 1.5 s). While sweeping, interpolate yaw between angle and
     angle +/- sweepAngle using pct = (now - sweepStart)/(sweepEnd - sweepStart)
     and travel = pct * sweepAngle; negativeSweep adds travel, otherwise it is
     subtracted; apply with SetAngles. (5) Present().
     Locals: pct - fraction 0..1 of the current sweep leg elapsed;
     travel - yaw offset in degrees from angle; sightTime - alert delay in
     seconds from spawnarg "sightTime"; sightResume - resume delay in seconds
     from spawnarg "sightResume"; a - camera angles copy whose yaw is updated.
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::Think: обновление каждый кадр, пока сущность активна по
     TH_THINK. Шаги: (1) при TH_THINK и cvar g_showEntityInfo — DrawFov();
     (2) если health <= 0, снять TH_THINK и сразу выйти (особенность оригинала:
     RunPhysics()/Present() в этот кадр пропускаются); (3) RunPhysics();
     (4) если TH_THINK ещё активен: когда CanSeePlayer() истинно и состояние
     SCANNING — перейти в ALERT: запомнить stopSweeping = текущее время,
     отменить отложенное событие паузы/разворота, остановить звук движения,
     проиграть snd_sight, поставить EV_SecurityCam_Alert через spawnarg
     sightTime (по умолчанию 5 с). Когда игрок не виден и состояние ALERT —
     перейти в LOSINGINTEREST, отменить событие тревоги и поставить
     EV_SecurityCam_ContinueSweep через sightResume (по умолчанию 1.5 с). Пока
     sweeping, интерполируем yaw между angle и angle +/- sweepAngle:
     pct = (сейчас - sweepStart)/(sweepEnd - sweepStart), travel = pct *
     sweepAngle; negativeSweep прибавляет travel, иначе вычитает; применяем
     через SetAngles. (5) Present().
     Локальные: pct — доля 0..1 прошедшего времени текущего прохода; travel —
     смещение yaw в градусах от angle; sightTime — задержка тревоги в секундах
     из spawnarg "sightTime"; sightResume — задержка возобновления в секундах
     из spawnarg "sightResume"; a — копия углов камеры, у которой меняется yaw.
====================
*/
void idSecurityCamera::Think( void ) {
	// [EN] pct/travel: sweep interpolation fraction and yaw offset (degrees). g_showEntityInfo is a debug cvar; DrawFov only runs while TH_THINK is set.
	// [RU] pct/travel: доля интерполяции прохода и смещение yaw (градусы). g_showEntityInfo — отладочный cvar; DrawFov выполняется только при TH_THINK.
	float pct;
	float travel;

	if ( thinkFlags & TH_THINK ) {
		if ( g_showEntityInfo.GetBool() ) {
			DrawFov();
		}

	// [EN] health is the inherited idEntity field. When the camera is dead it stops thinking and returns before RunPhysics/Present (original quirk).
	// [RU] health — унаследованное поле idEntity. Мёртвая камера перестаёт думать и выходит до RunPhysics/Present (особенность оригинала).
		if (health <= 0) {
			BecomeInactive( TH_THINK );
			return;
		}
	}

	// [EN] Translation of the comment above: update the physics object (RunPhysics moves/pushes the entity according to its physics model).
	// [RU] Перевод комментария выше: обновить физический объект (RunPhysics двигает/толкает сущность согласно её физической модели).
	// run physics
	RunPhysics();

	// [EN] Re-check TH_THINK because RunPhysics may alter think flags. If the camera sees a player while in SCANNING state, raise the alert:
	// [RU] Перепроверяем TH_THINK, так как RunPhysics может изменить флаги. Если камера видит игрока в состоянии SCANNING, поднимаем тревогу:
	if ( thinkFlags & TH_THINK ) {
		if (CanSeePlayer()) {
	// [EN] SCANNING -> ALERT only once per sighting. stopSweeping stores the current gameLocal.time (ms) so Event_ContinueSweep can later compute how much of the leg was left. Cancel whichever sweep event is pending (Pause when actively sweeping, ReverseSweep when paused), stop all sounds (SND_CHANNEL_ANY) and start the sight sound on the body channel. sightTime (seconds, default 5) delays EV_SecurityCam_Alert.
	// [RU] SCANNING -> ALERT только один раз на замеченного игрока. stopSweeping хранит текущее gameLocal.time (мс), чтобы Event_ContinueSweep потом вычислил остаток прохода. Отменяется ожидающее событие прохода (Pause при движении, ReverseSweep на паузе), останавливаются все звуки (SND_CHANNEL_ANY) и запускается звук snd_sight на канале тела. sightTime (секунды, по умолчанию 5) задерживает EV_SecurityCam_Alert.
			if (alertMode == SCANNING) {
				float	sightTime;

				SetAlertMode(ALERT);
				stopSweeping = gameLocal.time;
				if (sweeping) {
					CancelEvents( &EV_SecurityCam_Pause );
				} else {
					CancelEvents( &EV_SecurityCam_ReverseSweep );
				}
				sweeping = false;
				StopSound( SND_CHANNEL_ANY, false );
				StartSound( "snd_sight", SND_CHANNEL_BODY, 0, false, NULL );

				sightTime = spawnArgs.GetFloat( "sightTime", "5" );
				PostEventSec(&EV_SecurityCam_Alert, sightTime);
			}
		} else {
	// [EN] Player no longer visible after an alert: ALERT -> LOSINGINTEREST, cancel the pending alert event, read sightResume (seconds, default 1.5) and schedule EV_SecurityCam_ContinueSweep to resume sweeping.
	// [RU] Игрок пропал после тревоги: ALERT -> LOSINGINTEREST, отменяем ожидающее событие тревоги, читаем sightResume (секунды, по умолчанию 1.5) и ставим EV_SecurityCam_ContinueSweep для возобновления прохода.
			if (alertMode == ALERT) {
				float	sightResume;

				SetAlertMode(LOSINGINTEREST);
				CancelEvents( &EV_SecurityCam_Alert );
				
				sightResume = spawnArgs.GetFloat( "sightResume", "1.5" );
				PostEventSec( &EV_SecurityCam_ContinueSweep, sightResume );
			}

	// [EN] While sweeping, rotate the camera around the vertical axis. Similarly to Spawn, a = current physics angles (so pitch/roll are preserved); pct is elapsed fraction of [sweepStart, sweepEnd] (timestamps in ms); travel = pct * sweepAngle (degrees). negativeSweep means yaw = angle + travel, otherwise yaw = angle - travel.
	// [RU] Пока sweeping, вращаем камеру вокруг вертикальной оси. Как и в Spawn, a — текущие углы физики (pitch/roll сохраняются); pct — доля прошедшего времени отрезка [sweepStart, sweepEnd] (метки в мс); travel = pct * sweepAngle (градусы). При negativeSweep yaw = angle + travel, иначе yaw = angle - travel.
			if ( sweeping ) {
				idAngles a = GetPhysics()->GetAxis().ToAngles();

				pct = ( gameLocal.time - sweepStart ) / ( sweepEnd - sweepStart );
				travel = pct * sweepAngle;
				if ( negativeSweep ) {
					a.yaw = angle + travel;
				} else {
					a.yaw = angle - travel;
				}

				SetAngles( a );
			}
		}
	}
	// [EN] Present(): send the current renderEntity to the renderer if needed (see Present() below).
	// [RU] Present(): передать текущий renderEntity рендереру при необходимости (см. Present() ниже).
	Present();
}

/*
================
idSecurityCamera::GetAxis
================
*/
/*
====================
[EN] idSecurityCamera::GetAxis: returns the camera's forward/view axis as one
     row of the physics rotation matrix: axis[modelAxis] where modelAxis is 0=X,
     1=Y, 2=Z (spawnarg "modelAxis"), negated when flipAxis is true (spawnarg
     "flipAxis"), so maps can point the camera along any model axis in either
     direction. Note the stray semicolon after the closing brace in the original.
     @return [EN] unit-length view direction vector in world space.
     @return [RU] единичный вектор направления взгляда в мировом пространстве.
[RU] idSecurityCamera::GetAxis: возвращает ось взгляда камеры — строку матрицы
     поворота физики: axis[modelAxis], где modelAxis 0=X, 1=Y, 2=Z (spawnarg
     "modelAxis"), со знаком минус при flipAxis == true (spawnarg "flipAxis"),
     чтобы на карте камеру можно было направить по любой оси модели в любую
     сторону. В оригинале после закрывающей скобки стоит лишняя «;».
====================
*/
const idVec3 idSecurityCamera::GetAxis( void ) const {
	// [EN] flipAxis selects the sign; modelAxis selects the axis of GetPhysics()->GetAxis().
	// [RU] flipAxis выбирает знак; modelAxis — номер оси в GetPhysics()->GetAxis().
	return (flipAxis) ? -GetPhysics()->GetAxis()[modelAxis] : GetPhysics()->GetAxis()[modelAxis];
};

/*
================
idSecurityCamera::SweepSpeed
================
*/
/*
====================
[EN] idSecurityCamera::SweepSpeed: returns spawnarg "sweepSpeed" (default 5).
     Despite the name it is used as a duration in SECONDS for one full sweep leg:
     StartSweep() converts it with SEC2MS(); Event_ContinueSweep() mistakenly
     converts it back with MS2SEC() (see there). Modders change the sweep period
     through the "sweepSpeed" spawnarg.
     @return [EN] sweep leg duration in seconds (default 5).
     @return [RU] длительность одного прохода в секундах (по умолчанию 5).
[RU] idSecurityCamera::SweepSpeed: возвращает spawnarg "sweepSpeed" (по умолчанию
     5). Несмотря на имя, используется как длительность в СЕКУНДАХ одного
     прохода: StartSweep() переводит её через SEC2MS(); Event_ContinueSweep() по
     ошибке переводит обратно через MS2SEC() (см. там). Моддеры меняют период
     поворота через spawnarg "sweepSpeed".
====================
*/
float idSecurityCamera::SweepSpeed( void ) const {
	// [EN] Default "5" seconds; read from the entity spawnargs every call.
	// [RU] По умолчанию "5" секунд; читается из spawnargs сущности при каждом вызове.
	return spawnArgs.GetFloat( "sweepSpeed", "5" );
}

/*
================
idSecurityCamera::StartSweep
================
*/
/*
====================
[EN] idSecurityCamera::StartSweep: starts a new sweep leg. Sets sweeping = true,
     sweepStart = gameLocal.time (ms), computes the leg duration speed =
     SEC2MS(SweepSpeed()) (SweepSpeed is in seconds, e.g. 5 s -> 5000 ms),
     sweepEnd = sweepStart + speed, posts EV_SecurityCam_Pause to fire after
     `speed` ms (end of leg) and starts looping/one-shot sound "snd_moving" on
     SND_CHANNEL_BODY.
     Locals: speed - leg duration in milliseconds (int).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::StartSweep: начинает новый проход. Ставит sweeping = true,
     sweepStart = gameLocal.time (мс), считает длительность speed =
     SEC2MS(SweepSpeed()) (SweepSpeed в секундах, например 5 с -> 5000 мс),
     sweepEnd = sweepStart + speed, ставит EV_SecurityCam_Pause через `speed` мс
     (конец прохода) и запускает звук "snd_moving" на SND_CHANNEL_BODY.
     Локальные: speed — длительность прохода в миллисекундах (int).
====================
*/
void idSecurityCamera::StartSweep( void ) {
	int speed;

	// [EN] sweeping: true while rotating. sweepStart/sweepEnd are stored in float fields but hold millisecond timestamps (original). Sound channel SND_CHANNEL_BODY is the entity's main body channel; SND_CHANNEL_ANY affects all channels (used for stops).
	// [RU] sweeping: true, пока камера вращается. sweepStart/sweepEnd хранятся в полях float, но содержат метки времени в миллисекундах (оригинал). Канал SND_CHANNEL_BODY — основной канал тела сущности; SND_CHANNEL_ANY затрагивает все каналы (для остановки).
	sweeping = true;
	sweepStart = gameLocal.time;
	speed = SEC2MS( SweepSpeed() );
	sweepEnd = sweepStart + speed;
   	PostEventMS( &EV_SecurityCam_Pause, speed );
	StartSound( "snd_moving", SND_CHANNEL_BODY, 0, false, NULL );
}

/*
================
idSecurityCamera::Event_ContinueSweep
================
*/
/*
====================
[EN] idSecurityCamera::Event_ContinueSweep: resumes the sweep after an alert or
     losing interest. pct = (stopSweeping - sweepStart) / (sweepEnd - sweepStart)
     is the fraction of the leg that had already been swept when interrupted
     (timestamps in ms). f = gameLocal.time - (sweepEnd - sweepStart) * pct shifts
     sweepStart backwards so that the same remaining fraction (1 - pct) is left;
     then it restarts the leg timer, re-schedules EV_SecurityCam_Pause for the
     remaining time, plays "snd_moving", sets SCANNING and sweeping = true.
     ORIGINAL QUIRK: speed is declared int and assigned
     MS2SEC(SweepSpeed()) instead of SEC2MS(...): SweepSpeed returns seconds,
     MS2SEC multiplies by 0.001 and truncates to int, so for the default "5"
     speed becomes 0, sweepEnd = sweepStart and the remaining pause delay becomes
     0 ms. This is preserved original behavior, not fixed here.
     Locals: pct - fraction (0..1) of the interrupted leg already completed;
     f - shifted sweepStart timestamp in ms; speed - truncated leg duration in ms
     (effectively broken, see quirk above).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::Event_ContinueSweep: возобновляет проход после тревоги или
     потери интереса. pct = (stopSweeping - sweepStart) / (sweepEnd - sweepStart)
     — доля уже пройденного участка на момент прерывания (метки в мс).
     f = gameLocal.time - (sweepEnd - sweepStart) * pct сдвигает sweepStart назад,
     чтобы осталась та же доля (1 - pct); затем таймер прохода перезапускается,
     EV_SecurityCam_Pause ставится на оставшееся время, играет "snd_moving",
     ставится SCANNING и sweeping = true.
     ОСОБЕННОСТЬ ОРИГИНАЛА: speed объявлен int и получает MS2SEC(SweepSpeed())
     вместо SEC2MS(...): SweepSpeed возвращает секунды, MS2SEC умножает на
     0.001 и обрезает до int, поэтому при значении по умолчанию "5" speed = 0,
     sweepEnd = sweepStart, а задержка паузы становится 0 мс. Это сохранённое
     поведение оригинала, здесь не исправляется.
     Локальные: pct — доля (0..1) уже пройденного прерванного прохода; f —
     сдвинутая метка sweepStart в мс; speed — обрезанная длительность в мс
     (фактически сломана, см. выше).
====================
*/
void idSecurityCamera::Event_ContinueSweep( void ) {
	// [EN] stopSweeping was recorded in Think() when the player was spotted; sweepStart/sweepEnd are ms timestamps of the interrupted leg. Note the MS2SEC/SEC2MS mismatch described above is left as in the original.
	// [RU] stopSweeping записан в Think() при обнаружении игрока; sweepStart/sweepEnd — метки мс прерванного прохода. Несоответствие MS2SEC/SEC2MS выше оставлено как в оригинале.
	float pct = (stopSweeping - sweepStart) / (sweepEnd - sweepStart);
	float f = gameLocal.time - (sweepEnd - sweepStart) * pct;
	int speed;

	sweepStart = f;
	speed = MS2SEC( SweepSpeed() );
	sweepEnd = sweepStart + speed;
   	PostEventMS( &EV_SecurityCam_Pause, speed * (1.0 - pct));
	StartSound( "snd_moving", SND_CHANNEL_BODY, 0, false, NULL );
	SetAlertMode(SCANNING);
	sweeping = true;
}

/*
================
idSecurityCamera::Event_Alert
================
*/
/*
====================
[EN] idSecurityCamera::Event_Alert: fired sightTime seconds after the camera first
     spots a player. Switches to ACTIVATED (shader skin state), stops any sound
     and plays "snd_activate", calls ActivateTargets(this) so entities targeted
     by the camera fire, cancels a pending ContinueSweep event, then reads
     spawnarg "wait" (seconds, default 20) and schedules ContinueSweep after it
     so the camera returns to sweeping.
     Locals: wait - how long to stay ACTIVATED before resuming sweep, seconds.
     @param [EN] none (void function).
     @param [RU] нет (void-функция).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::Event_Alert: срабатывает через sightTime секунд после
     того, как камера заметила игрока. Переключает режим на ACTIVATED (состояние
     скина), глушит звук и играет "snd_activate", вызывает ActivateTargets(this),
     чтобы сработали цели камеры, отменяет ожидающее событие ContinueSweep, читает
     spawnarg "wait" (секунды, по умолчанию 20) и ставит ContinueSweep через это
     время, возвращая камеру к обзору.
     Локальные: wait — сколько секунд оставаться в ACTIVATED до возобновления.
====================
*/
void idSecurityCamera::Event_Alert( void ) {
	float	wait;

	// [EN] ActivateTargets(entity) is the standard idEntity trigger: it activates every entity whose target/targetname chain points to this camera. Sound channel BODY is used for the one-shot activation sound.
	// [RU] ActivateTargets(entity) — стандартный триггер idEntity: активирует все сущности, чья цепочка target/targetname указывает на камеру. Канал BODY используется для одноразового звука активации.
	SetAlertMode(ACTIVATED);
	StopSound( SND_CHANNEL_ANY, false );
	StartSound( "snd_activate", SND_CHANNEL_BODY, 0, false, NULL );
	ActivateTargets(this);
	CancelEvents( &EV_SecurityCam_ContinueSweep );

	wait = spawnArgs.GetFloat( "wait", "20" );
	PostEventSec( &EV_SecurityCam_ContinueSweep, wait );
}

/*
================
idSecurityCamera::Event_ReverseSweep
================
*/
/*
====================
[EN] idSecurityCamera::Event_ReverseSweep: called after the pause at the end of a
     leg. Stores the current yaw as the new base angle (degrees, from the physics
     axis), flips negativeSweep (so the next leg goes the other way) and starts a
     new sweep leg with StartSweep().
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::Event_ReverseSweep: вызывается после паузы в конце
     прохода. Запоминает текущий yaw как новый базовый angle (градусы, из оси
     физики), инвертирует negativeSweep (следующий проход идёт в другую сторону)
     и запускает новый проход через StartSweep().
====================
*/
void idSecurityCamera::Event_ReverseSweep( void ) {
	// [EN] angle is the baseline yaw of the new leg; because the camera stopped rotated, this makes the sweep start where the previous leg ended.
	// [RU] angle — базовый yaw нового прохода; камера остановилась повёрнутой, поэтому новый проход начинается там, где закончился предыдущий.
	angle = GetPhysics()->GetAxis().ToAngles().yaw;
	negativeSweep = !negativeSweep;
	StartSweep();
}

/*
================
idSecurityCamera::Event_Pause
================
*/
/*
====================
[EN] idSecurityCamera::Event_Pause: fires when a sweep leg timeline expires.
     Reads spawnarg "sweepWait" (seconds, default 0.5), sets sweeping = false,
     stops all sounds and plays "snd_stop", then schedules EV_SecurityCam_ReverseSweep
     after sweepWait seconds so the camera pauses briefly at each end of its arc.
     Locals: sweepWait - pause duration in seconds (spawnarg "sweepWait").
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::Event_Pause: срабатывает по истечении времени прохода.
     Читает spawnarg "sweepWait" (секунды, по умолчанию 0.5), ставит sweeping =
     false, останавливает все звуки и играет "snd_stop", затем ставит
     EV_SecurityCam_ReverseSweep через sweepWait секунд — короткая пауза в каждом
     конце дуги.
     Локальные: sweepWait — длительность паузы в секундах (spawnarg "sweepWait").
====================
*/
void idSecurityCamera::Event_Pause( void ) {
	float	sweepWait;

	// [EN] sweeping=false stops the yaw interpolation in Think() while paused; PostEventSec schedules the reverse event after float seconds.
	// [RU] sweeping=false останавливает интерполяцию yaw в Think() на паузе; PostEventSec ставит событие разворота через дробные секунды.
	sweepWait = spawnArgs.GetFloat( "sweepWait", "0.5" );
	sweeping = false;
	StopSound( SND_CHANNEL_ANY, false );
	StartSound( "snd_stop", SND_CHANNEL_BODY, 0, false, NULL );
   	PostEventSec( &EV_SecurityCam_ReverseSweep, sweepWait );
}

/*
============
idSecurityCamera::Killed
============
*/
/*
====================
[EN] idSecurityCamera::Killed: death callback when the camera's health reaches 0.
     Stops sweeping and all sounds, optionally starts the particle effect named by
     spawnarg "fx_destroyed" (idEntityFx::StartFx), then replaces the entity's
     default static physics with its own rigid body physicsObj: attaches self,
     creates a new idClipModel from trm with density/size parameter 0.02f (the
     physics object takes ownership), copies the current origin/axis, sets
     bounciness 0.2, friction (0.6, 0.6, 0.2), world gravity, solid contents and
     solid clip mask, switches SetPhysics(&physicsObj) and drops it to the floor.
     @param inflictor [EN] entity that delivered the killing damage (unused here).
     @param inflictor [RU] сущность, нанёсшая смертельный урон (здесь не используется).
     @param attacker [EN] entity credited with the kill (unused here).
     @param attacker [RU] сущность-виновник смерти (здесь не используется).
     @param damage [EN] amount of damage dealt (unused here).
     @param damage [RU] величина нанесённого урона (здесь не используется).
     @param dir [EN] direction of the damage (unused here).
     @param dir [RU] направление урона (здесь не используется).
     @param location [EN] hit location index on the model (unused here).
     @param location [RU] индекс места попадания на модели (здесь не используется).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::Killed: обработчик смерти при health <= 0. Останавливает
     проход и все звуки, при необходимости запускает эффект частиц из spawnarg
     "fx_destroyed" (idEntityFx::StartFx), затем заменяет стандартную статическую
     физику сущности на собственное твёрдое тело physicsObj: привязывает self,
     создаёт новый idClipModel из trm с параметром 0.02f (владельцем становится
     физический объект), копирует текущие origin/axis, задаёт упругость 0.2,
     трение (0.6, 0.6, 0.2), гравитацию мира, твёрдое содержимое и маску
     столкновений, вызывает SetPhysics(&physicsObj) и роняет тело на пол.
====================
*/
void idSecurityCamera::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	// [EN] sweeping=false stops the Think() yaw update; StopSound ANY silences the moving sound. fx_destroyed spawnarg names an optional particle/sound effect (.fx) started at this entity.
	// [RU] sweeping=false останавливает обновление yaw в Think(); StopSound ANY глушит звук движения. spawnarg fx_destroyed — необязательный эффект частиц/звука (.fx), запускаемый на сущности.
	sweeping = false;
	StopSound( SND_CHANNEL_ANY, false );
	const char *fx = spawnArgs.GetString( "fx_destroyed" );
	if ( fx[0] != '\0' ) {
		idEntityFx::StartFx( fx, NULL, NULL, this, true );
	}

	physicsObj.SetSelf( this );
	// [EN] idClipModel(trm): collision shape built from the trace model; second argument 0.02f is the mass/density-like parameter passed to SetClipModel; physicsObj now owns the clip model and frees it in its destructor. The same trm was used in Spawn().
	// [RU] idClipModel(trm): форма столкновений из trace-модели; второй аргумент 0.02f — параметр массы/плотности для SetClipModel; теперь physicsObj владеет клип-моделью и освободит её в деструкторе. Та же trm использовалась в Spawn().
	physicsObj.SetClipModel( new idClipModel( trm ), 0.02f );
	physicsObj.SetOrigin( GetPhysics()->GetOrigin() );
	physicsObj.SetAxis( GetPhysics()->GetAxis() );
	// [EN] Rigid body tuning: bounciness 0.2, three friction values (0.6, 0.6, 0.2: linear/angular/contact), world gravity from gameLocal.GetGravity(); solid contents and clip mask so it collides with the world and other solid things. SetPhysics(&physicsObj) points idEntity::physics at this member (stored in the entity, not heap-owned by physics).
	// [RU] Настройка твёрдого тела: упругость 0.2, три значения трения (0.6, 0.6, 0.2: линейное/угловое/контактное), гравитация мира из gameLocal.GetGravity(); твёрдое содержимое и маска, чтобы тело сталкивалось с миром и твёрдыми объектами. SetPhysics(&physicsObj) переводит idEntity::physics на этот член (хранится в сущности, не в куче).
	physicsObj.SetBouncyness( 0.2f );
	physicsObj.SetFriction( 0.6f, 0.6f, 0.2f );
	physicsObj.SetGravity( gameLocal.GetGravity() );
	physicsObj.SetContents( CONTENTS_SOLID );
	physicsObj.SetClipMask( MASK_SOLID | CONTENTS_BODY | CONTENTS_CORPSE | CONTENTS_MOVEABLECLIP );
	SetPhysics( &physicsObj );
	// [EN] DropToFloor lets physicsObj settle on the ground under gravity immediately after the switch.
	// [RU] DropToFloor позволяет physicsObj сразу осесть на полу под действием гравитации после переключения.
	physicsObj.DropToFloor();
}


/*
============
idSecurityCamera::Pain
============
*/
/*
====================
[EN] idSecurityCamera::Pain: damage feedback callback called for non-fatal hits.
     Reads spawnarg "fx_damage"; if non-empty, spawns that .fx effect on this
     entity via idEntityFx::StartFx(fx, NULL, NULL, this, true). Always returns
     true (damage was "felt"; return value tells the damage code whether the
     entity handled the pain). Health/fatal handling is done by idEntity's damage
     code which calls Killed() when health reaches zero.
     @param inflictor [EN] entity that caused the damage (unused here).
     @param inflictor [RU] сущность, нанёсшая урон (здесь не используется).
     @param attacker [EN] entity credited as attacker (unused here).
     @param attacker [RU] сущность-атакующий (здесь не используется).
     @param damage [EN] damage amount (unused here).
     @param damage [RU] величина урона (здесь не используется).
     @param dir [EN] damage direction (unused here).
     @param dir [RU] направление урона (здесь не используется).
     @param location [EN] hit location on the model (unused here).
     @param location [RU] место попадания на модели (здесь не используется).
     @return [EN] always true (the hit was acknowledged).
     @return [RU] всегда true (попадание подтверждено).
[RU] idSecurityCamera::Pain: обратная связь при несмертельном попадании. Читает
     spawnarg "fx_damage"; если он непустой, запускает этот .fx-эффект на
     сущности через idEntityFx::StartFx(fx, NULL, NULL, this, true). Всегда
     возвращает true (урон «почувствован»; результат говорит коду урона, что
     сущность обработала боль). Летальный исход/health обрабатывает код урона
     idEntity, который вызывает Killed() при health <= 0.
====================
*/
bool idSecurityCamera::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	// [EN] fx: name of the optional damage particle effect from spawnargs (empty string when none).
	// [RU] fx: имя необязательного эффекта частиц при уроне из spawnargs (пустая строка, если нет).
	const char *fx = spawnArgs.GetString( "fx_damage" );
	if ( fx[0] != '\0' ) {
		idEntityFx::StartFx( fx, NULL, NULL, this, true );
	}
	return true;
}


/*
================
idSecurityCamera::Present

Present is called to allow entities to generate refEntities, lights, etc for the renderer.
================
*/
// [EN] Translation of the existing comment above: Present is called so entities
//      can generate renderer-side data such as renderEntities and lights. This
//      camera only registers/updates its renderEntity model and, if cameraTarget
//      is set, supplies that entity's render view for remote render-map shaders.
// [RU] Перевод существующего комментария выше: Present вызывается, чтобы
//      сущности могли подготовить данные для рендерера (renderEntities, свет и
//      т.п.). Камера лишь регистрирует/обновляет модель renderEntity и, если
//      задан cameraTarget, передаёт его вид для шейдеров удалённой карты рендера.

/*
====================
[EN] idSecurityCamera::Present: hands the camera's visual representation to the
     renderer. Does nothing unless TH_UPDATEVISUALS is set (then clears that bit).
     If cameraTarget is set, assigns cameraTarget->GetRenderView() to
     renderEntity.remoteRenderView (remote security-monitor views). Skips when
     there is no model or the entity is hidden. Otherwise adds the renderEntity to
     the render world on first call (modelDefHandle == -1) or updates the existing
     definition (modelDefHandle is inherited from idEntity).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSecurityCamera::Present: передаёт визуальное представление камеры
     рендереру. Ничего не делает без бита TH_UPDATEVISUALS (при наличии сбрасывает
     его). Если задан cameraTarget, записывает cameraTarget->GetRenderView() в
     renderEntity.remoteRenderView (удалённые экраны наблюдения). Пропускает, если
     нет модели или сущность скрыта. Иначе при первом вызове добавляет renderEntity
     в мир рендера (modelDefHandle == -1) или обновляет существующее определение
     (modelDefHandle наследуется от idEntity).
====================
*/
void idSecurityCamera::Present( void ) {
	// [EN] Translation of the comment above: skip rendering work when TH_UPDATEVISUALS is not set; clear the flag once handled.
	// [RU] Перевод комментария выше: не выполнять работу рендера без бита TH_UPDATEVISUALS; после обработки бит сбрасывается.
	// don't present to the renderer if the entity hasn't changed
	if ( !( thinkFlags & TH_UPDATEVISUALS ) ) {
		return;
	}
	BecomeInactive( TH_UPDATEVISUALS );

	// [EN] Translation of the comment above: cameraTarget is an idEntity* (spawnarg "cameraTarget") whose render view is shown by remote render-map shaders/monitors.
	// [RU] Перевод комментария выше: cameraTarget — указатель idEntity* (spawnarg "cameraTarget"), чей вид показывают шейдеры/мониторы удалённой карты рендера.
	// camera target for remote render views
	if ( cameraTarget ) {
		renderEntity.remoteRenderView = cameraTarget->GetRenderView();
	}

	// [EN] Translation of the comment above: without hModel or while IsHidden() the camera has nothing to draw, so return without touching the render world.
	// [RU] Перевод комментария выше: без hModel или при IsHidden() камере нечего рисовать — выходим, не трогая мир рендера.
	// if set to invisible, skip
	if ( !renderEntity.hModel || IsHidden() ) {
		return;
	}

	// [EN] Translation of the comment above: first Present adds the entity definition; later calls update it in place. Both calls are renderer-side and cheap to skip while hidden.
	// [RU] Перевод комментария выше: первый Present добавляет определение сущности, последующие обновляют его на месте. Оба вызова на стороне рендерера; пока сущность скрыта, их можно не делать.
	// add to refresh list
	if ( modelDefHandle == -1 ) {
		modelDefHandle = gameRenderWorld->AddEntityDef( &renderEntity );
	} else {
		gameRenderWorld->UpdateEntityDef( modelDefHandle, &renderEntity );
	}
}
