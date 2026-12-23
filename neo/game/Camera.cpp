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

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"

/*
===============================================================================

  idCamera

  Base class for cameras

===============================================================================
*/

/*
===============================================================================

	[EN] File overview (Camera.cpp): implements the camera entities declared in
	     Camera.h. idCamera is the abstract base; idCameraView is a static
	     map-placed viewpoint (origin from the entity or 'attachedTo', look-at
	     target from 'attachedView', FOV from 'fov'); idCameraAnim plays a
	     keyframed .camera (MD5 camera) animation with optional cuts and loops.
	     The game uses at most one active camera via gameLocal.SetCamera() and
	     asks it for the frame's view through GetRenderView()/GetViewParms().
	     Terms: entity = idEntity object placed in the map; spawnargs = key/value
	     settings of an entity; event / idEventDef = named message dispatched by
	     EVENT tables, often posted from scripts or with PostEvent*; script
	     thread = a running script function tracked by idThread; cvar = console
	     variable (g_debugCinematic, g_showcamerainfo); TH_THINK = think flag
	     that makes an entity receive Think() every frame; PVS = potentially
	     visible set, the visibility areas updated by UpdatePVSAreas();
	     FOV = field of view in degrees; renderView_t = view description
	     (origin, axis, FOV, time) handed to the renderer.

	[RU] Обзор файла (Camera.cpp): реализует сущности-камеры, объявленные в
	     Camera.h. idCamera — абстрактная база; idCameraView — статическая
	     точка обзора на карте (позиция от сущности или 'attachedTo', цель
	     взгляда из 'attachedView', FOV из 'fov'); idCameraAnim проигрывает
	     покадровую анимацию .camera (формат MD5 camera) со склейками и циклами.
	     Игра использует не более одной активной камеры через gameLocal.SetCamera()
	     и запрашивает у неё вид кадра через GetRenderView()/GetViewParms().
	     Термины: сущность (entity) — объект idEntity на карте; spawnargs — пары
	     «ключ-значение» настроек сущности; событие / idEventDef — именованное
	     сообщение, рассылаемое таблицами EVENT, часто из скриптов или через
	     PostEvent*; скриптовый поток — выполняющаяся функция скрипта,
	     отслеживаемая idThread; cvar — консольная переменная (g_debugCinematic,
	     g_showcamerainfo); TH_THINK — флаг мышления, заставляющий сущность
	     получать Think() каждый кадр; PVS — потенциально видимый набор, зоны
	     видимости, обновляемые UpdatePVSAreas(); FOV — угол обзора в градусах;
	     renderView_t — описание вида (позиция, ось, FOV, время) для рендерера.

===============================================================================
*/
// [EN] ABSTRACT_DECLARATION / END_CLASS: registers the abstract base camera class idCamera (derived from idEntity) in the runtime class system; no events are mapped because it is never instantiated directly.
// [RU] ABSTRACT_DECLARATION / END_CLASS: регистрирует абстрактный базовый класс камеры idCamera (наследник idEntity) в системе классов; события не привязаны, так как напрямую он не создаётся.
ABSTRACT_DECLARATION( idEntity, idCamera )
END_CLASS

/*
=====================
idCamera::Spawn
=====================
*/
/*
=====================
[EN] idCamera::Spawn: empty base implementation; concrete cameras override it to read spawnargs and load their data.
[RU] idCamera::Spawn: пустая базовая реализация; конкретные камеры переопределяют её, чтобы прочитать spawnargs и загрузить свои данные.
=====================
*/
void idCamera::Spawn( void ) {
}

/*
=====================
idCamera::GetRenderView
=====================
*/
/*
=====================
[EN] idCamera::GetRenderView: obtains the entity's renderView_t, lets the concrete camera fill it via GetViewParms() and returns it.
     @return [EN] pointer to the entity's render view (owned by idEntity, valid until the next update).
             [RU] указатель на render view сущности (принадлежит idEntity, действителен до следующего обновления).
[RU] idCamera::GetRenderView: берёт renderView_t сущности, даёт конкретной камере заполнить его через GetViewParms() и возвращает указатель.
=====================
*/
renderView_t *idCamera::GetRenderView() {
	// [EN] rv: borrowed pointer to the entity's own render view; GetViewParms() fills it in place.
	// [RU] rv: заимствованный указатель на собственный render view сущности; GetViewParms() заполняет его на месте.
	renderView_t *rv = idEntity::GetRenderView();
	GetViewParms( rv );
	return rv;
}

/***********************************************************************

  idCameraView

***********************************************************************/
/*
====================
[EN] idCameraView: simple map camera. Position comes from this entity (or 'attachedTo'), aim from looking at 'attachedView' or own axis, FOV from 'fov'. Activation with spawnarg 'trigger' toggles it as the active game camera.
[RU] idCameraView: простая камера на карте. Позиция — у этой сущности (или 'attachedTo'), направление — на 'attachedView' или по своей оси, FOV — из 'fov'. Активация при spawnarg 'trigger' переключает её как активную камеру игры.
====================
*/
// [EN] EV_Camera_SetAttachments: event definition "<getattachments>" with no parameters; it is posted by idCameraView::Spawn so the entity lookups happen after the map is ready.
// [RU] EV_Camera_SetAttachments: определение события "<getattachments>" без параметров; отправляется из idCameraView::Spawn, чтобы поиск сущностей выполнился после готовности карты.
const idEventDef EV_Camera_SetAttachments( "<getattachments>", NULL );

/*
====================
[EN] CLASS_DECLARATION: registers idCameraView as a concrete idCamera and maps events: EV_Activate (the built-in activation event sent by triggers/scripts) to Event_Activate, and EV_Camera_SetAttachments to Event_SetAttachments.
[RU] CLASS_DECLARATION: регистрирует idCameraView как конкретную idCamera и привязывает события: EV_Activate (встроенное событие активации от триггеров/скриптов) к Event_Activate и EV_Camera_SetAttachments к Event_SetAttachments.
====================
*/
CLASS_DECLARATION( idCamera, idCameraView )
	EVENT( EV_Activate,				idCameraView::Event_Activate )
	EVENT( EV_Camera_SetAttachments, idCameraView::Event_SetAttachments )
END_CLASS


/*
===============
idCameraView::idCameraView
================
*/
/*
====================
[EN] idCameraView: constructor. Sets the default field of view to 90 degrees and clears the optional attachment pointers.
[RU] idCameraView: конструктор. Задаёт угол обзора по умолчанию 90 градусов и обнуляет необязательные указатели привязки.
====================
*/
idCameraView::idCameraView() {
	// [EN] fov: horizontal field of view in degrees (default 90; Spawn() later replaces it with the "fov" spawnarg).
	// [RU] fov: горизонтальный угол обзора в градусах (по умолчанию 90; Spawn() позже заменяет его spawnarg "fov").
	fov = 90.0f;
	// [EN] attachedTo: entity whose physics origin supplies the camera position; NULL means use this camera entity itself.
	// [RU] attachedTo: сущность, чей физический origin задаёт позицию камеры; NULL — использовать саму камеру.
	attachedTo = NULL;
	// [EN] attachedView: entity to look at; NULL means use this camera's own axis.
	// [RU] attachedView: сущность, на которую смотреть; NULL — использовать собственную ось камеры.
	attachedView = NULL;
}

/*
===============
idCameraView::Save
================
*/
/*
====================
[EN] idCameraView::Save: writes fov and the two attachment entity references into a savegame so the camera is restored identically.
     @param savefile [EN] savegame writer provided by the engine.
                     [RU] объект записи сохранения, переданный движком.
[RU] idCameraView::Save: записывает fov и ссылки на две сущности привязки в сохранение, чтобы камера восстановилась в том же виде.
====================
*/
void idCameraView::Save( idSaveGame *savefile ) const {
	savefile->WriteFloat( fov );
	savefile->WriteObject( attachedTo );
	savefile->WriteObject( attachedView );
}

/*
===============
idCameraView::Restore
================
*/
/*
====================
[EN] idCameraView::Restore: reads fov and the attachment entity references written by Save() back from a savegame.
     @param savefile [EN] savegame reader provided by the engine.
                     [RU] объект чтения сохранения, переданный движком.
[RU] idCameraView::Restore: читает из сохранения fov и ссылки на сущности привязки, записанные Save().
====================
*/
void idCameraView::Restore( idRestoreGame *savefile ) {
	savefile->ReadFloat( fov );
	// [EN] reinterpret_cast lets ReadObject restore the typed entity pointer through a reference to the base idClass.
	// [RU] reinterpret_cast позволяет ReadObject восстановить типизированный указатель сущности через ссылку на базовый idClass.
	savefile->ReadObject( reinterpret_cast<idClass *&>( attachedTo ) );
	savefile->ReadObject( reinterpret_cast<idClass *&>( attachedView ) );
}

/*
===============
idCameraView::Event_SetAttachments
================
*/
/*
====================
[EN] idCameraView::Event_SetAttachments: resolves the optional "attachedTo" and "attachedView" spawnargs (each holds an entity name) into entity pointers. Posted with zero delay from Spawn so targets already exist in the map.
[RU] idCameraView::Event_SetAttachments: превращает необязательные spawnargs "attachedTo" и "attachedView" (имя сущности) в указатели на сущности. Отправляется с нулевой задержкой из Spawn, когда цели уже есть на карте.
====================
*/
void idCameraView::Event_SetAttachments(  ) {
	// [EN] "attachedTo" is a spawnarg key whose string value names the entity providing the camera position.
	// [RU] "attachedTo" — ключ spawnarg, строковое значение которого задаёт имя сущности-позиции камеры.
	SetAttachment( &attachedTo, "attachedTo" );
	SetAttachment( &attachedView, "attachedView" );
}

/*
===============
idCameraView::Event_Activate
================
*/
/*
====================
[EN] idCameraView::Event_Activate: handler for the standard activation event. Only reacts when the spawnarg "trigger" is true; then toggles the game camera: first activation makes this camera active (gameLocal.SetCamera(this)), next activation turns it off (SetCamera(NULL)). Debug logging is controlled by the g_debugCinematic cvar.
     @param activator [EN] entity that activated the camera; not used by this handler.
                      [RU] сущность, активировавшая камеру; в этом обработчике не используется.
[RU] idCameraView::Event_Activate: обработчик стандартного события активации. Работает только если spawnarg "trigger" истинен; тогда переключает игровую камеру: первая активация включает эту камеру (gameLocal.SetCamera(this)), следующая выключает (SetCamera(NULL)). Отладочный лог управляется cvar g_debugCinematic.
====================
*/
void idCameraView::Event_Activate( idEntity *activator ) {
	// [EN] Without "trigger" set to 1 in the entity definition, activating this camera does nothing.
	// [RU] Без "trigger" = 1 в описании сущности активация этой камеры ничего не делает.
	if (spawnArgs.GetBool("trigger")) {
		if (gameLocal.GetCamera() != this) {
			// [EN] g_debugCinematic: cvar that prints camera start/stop/cut messages with the frame number and entity name.
			// [RU] g_debugCinematic: cvar, печатающий сообщения старта/остановки/склейки камеры с номером кадра и именем сущности.
			if ( g_debugCinematic.GetBool() ) {
				gameLocal.Printf( "%d: '%s' start\n", gameLocal.framenum, GetName() );
			}

			// [EN] Make this camera the active game camera; the player's view is replaced on the next render-view update.
			// [RU] Делаем эту камеру активной камерой игры; вид игрока заменяется при следующем обновлении render view.
			gameLocal.SetCamera(this);
		} else {
			if ( g_debugCinematic.GetBool() ) {
				gameLocal.Printf( "%d: '%s' stop\n", gameLocal.framenum, GetName() );
			}
			// [EN] Second activation switches back to the normal player view.
			// [RU] Повторная активация возвращает обычный вид игрока.
			gameLocal.SetCamera(NULL);
		}
	}
}

/*
=====================
idCameraView::Stop
=====================
*/
/*
====================
[EN] idCameraView::Stop: deactivates the camera: logs if g_debugCinematic is on, clears the active game camera and fires all targets of this entity (ActivateTargets) with the local player as activator. Unlike idCameraAnim, it does not check whether it is the current camera first.
[RU] idCameraView::Stop: выключает камеру: пишет лог при включённом g_debugCinematic, сбрасывает активную камеру игры и активирует все цели сущности (ActivateTargets) от имени локального игрока. В отличие от idCameraAnim, не проверяет предварительно, является ли она текущей камерой.
====================
*/
void idCameraView::Stop( void ) {
	if ( g_debugCinematic.GetBool() ) {
		gameLocal.Printf( "%d: '%s' stop\n", gameLocal.framenum, GetName() );
	}
	gameLocal.SetCamera(NULL);
	// [EN] Fire every entity targeted by this camera ("target" spawnarg), passing the local player as the activator.
	// [RU] Активируем все сущности, на которые указывает камера (spawnarg "target"), передавая локального игрока как активатора.
	ActivateTargets( gameLocal.GetLocalPlayer() );
}


/*
=====================
idCameraView::Spawn
=====================
*/
/*
====================
[EN] idCameraView::SetAttachment: reads the spawnarg named p; if its value is a non-empty string, looks up the entity with that name in the map (gameLocal.FindEntity) and stores the pointer in *e. An empty value leaves *e untouched.
     Note: the original banner comment above says "idCameraView::Spawn" (copy-paste in the original source); the function is SetAttachment.
     @param e [EN] address of the member pointer being filled (attachedTo or attachedView).
              [RU] адрес поля-указателя, которое заполняется (attachedTo или attachedView).
     @param p [EN] name of the spawnarg key holding the target entity name.
              [RU] имя ключа spawnarg, в котором записано имя целевой сущности.
[RU] idCameraView::SetAttachment: читает spawnarg с именем p; если его значение — непустая строка, ищет на карте сущность с таким именем (gameLocal.FindEntity) и записывает указатель в *e. Пустое значение оставляет *e без изменений.
     Примечание: исходный комментарий-заголовок сверху подписан "idCameraView::Spawn" (копипаста в оригинале); на самом деле функция называется SetAttachment.
====================
*/
void idCameraView::SetAttachment( idEntity **e, const char *p  ) {
	// [EN] cam: spawnarg string value (name of the target entity); strlen(cam) is 0 when the key is missing or empty.
	// [RU] cam: строковое значение spawnarg (имя целевой сущности); strlen(cam) равно 0, если ключ отсутствует или пуст.
	const char *cam = spawnArgs.GetString( p );
	if ( strlen ( cam ) ) {
		*e = gameLocal.FindEntity( cam );
	}
}


/*
=====================
idCameraView::Spawn
=====================
*/
/*
====================
[EN] idCameraView::Spawn: entity setup. Defaults the "cameraTarget" spawnarg to this entity's own "name" if unset, reads fov (degrees, default 90), posts EV_Camera_SetAttachments for the next event cycle and refreshes changeable spawnargs.
[RU] idCameraView::Spawn: настройка сущности. Если spawnarg "cameraTarget" не задан, подставляет собственное "name" сущности, читает fov (градусы, по умолчанию 90), откладывает EV_Camera_SetAttachments до следующего цикла событий и обновляет изменяемые spawnargs.
====================
*/
void idCameraView::Spawn( void ) {
	// if no target specified use ourself
	// [EN] cam: value of spawnarg "cameraTarget"; if empty it is set to this entity's "name". Original quirk: GetViewParms() never reads "cameraTarget", so this spawnarg looks like a legacy leftover (the view uses "attachedTo"/"attachedView" instead).
	// [RU] cam: значение spawnarg "cameraTarget"; если пусто — заменяется на "name" этой сущности. Особенность оригинала: GetViewParms() нигде не читает "cameraTarget", поэтому спарг выглядит устаревшим (вид использует "attachedTo"/"attachedView").
	const char *cam = spawnArgs.GetString("cameraTarget");
	if ( strlen ( cam ) == 0) {
		spawnArgs.Set("cameraTarget", spawnArgs.GetString("name"));
	}
	// [EN] fov: field of view in degrees from spawnarg "fov", default 90.
	// [RU] fov: угол обзора в градусах из spawnarg "fov", по умолчанию 90.
	fov = spawnArgs.GetFloat("fov", "90");

	// [EN] Post the attachment lookup event with 0 ms delay: it runs in the next event-processing pass, when all map entities exist.
	// [RU] Отправляем событие поиска привязок с задержкой 0 мс: оно выполнится на следующем проходе обработки событий, когда все сущности карты уже созданы.
	PostEventMS( &EV_Camera_SetAttachments, 0 );

	// [EN] Re-apply changeable spawnargs; NULL means there is no activator entity for this update.
	// [RU] Повторно применяем изменяемые spawnargs; NULL означает, что активирующей сущности при обновлении нет.
	UpdateChangeableSpawnArgs(NULL);
}

/*
=====================
idCameraView::GetViewParms
=====================
*/
/*
====================
[EN] idCameraView::GetViewParms: fills the render view for this static camera. Camera position is the physics origin of attachedTo (if set) or of this entity. If attachedView is set, the view axis is built from the normalized direction from the camera to that entity's origin (x axis points at the target); otherwise the camera entity's own physics axis is used. fov is converted to horizontal/vertical fields of view by gameLocal.CalcFov().
     @param view [EN] render view structure to fill (vieworg, viewaxis, fov_x, fov_y).
                 [RU] структура вида для заполнения (vieworg, viewaxis, fov_x, fov_y).
[RU] idCameraView::GetViewParms: заполняет вид для этой статической камеры. Позиция — физический origin attachedTo (если задан) или самой сущности. Если задан attachedView, ось взгляда строится из нормированного направления от камеры к origin этой сущности (ось x смотрит на цель); иначе берётся физическая ось самой камеры. fov переводится в горизонтальный/вертикальный углы через gameLocal.CalcFov().
====================
*/
void idCameraView::GetViewParms( renderView_t *view ) {
	assert( view );
	
	// [EN] Original quirk: the earlier assert(view) already aborts in debug builds; this NULL check only matters in release builds.
	// [RU] Особенность оригинала: assert(view) выше уже прерывает отладку; эта проверка на NULL нужна только в release-сборке.
	if (view == NULL) {
		return;
	}

	// [EN] dir: world-space direction from the camera to attachedView (normalized into the view axis); ent: entity that provides the camera origin (attachedTo or this).
	// [RU] dir: мировое направление от камеры к attachedView (нормируется в ось взгляда); ent: сущность, задающая позицию камеры (attachedTo или эта).
	idVec3 dir;
	idEntity *ent;

	// [EN] Choose the entity whose physics origin is the camera position: attachedTo when specified, otherwise this camera entity.
	// [RU] Выбираем сущность, чей физический origin станет позицией камеры: attachedTo, если задан, иначе сама камера.
	if ( attachedTo ) {
		ent = attachedTo;
	} else {
		ent = this;
	}

	// [EN] Camera position in world units.
	// [RU] Позиция камеры в мировых юнитах.
	view->vieworg = ent->GetPhysics()->GetOrigin();
	// [EN] If a look-at target exists, aim at it; otherwise keep the entity's own orientation.
	// [RU] Если есть цель взгляда, смотрим на неё; иначе сохраняем собственную ориентацию сущности.
	if ( attachedView ) {
		// [EN] dir = vector from camera position to the look-at entity's origin; Normalize() makes it unit length and ToMat3() builds an orientation whose x axis is the view direction.
		// [RU] dir = вектор от позиции камеры к origin цели; Normalize() делает его единичным, а ToMat3() строит ориентацию, ось x которой направлена вдоль взгляда.
		dir = attachedView->GetPhysics()->GetOrigin() - view->vieworg;
		dir.Normalize();
		view->viewaxis = dir.ToMat3();
	} else {
		view->viewaxis = ent->GetPhysics()->GetAxis();
	}
	
	// [EN] Convert this camera's fov (horizontal, degrees) into renderer fields fov_x and fov_y, correcting for the screen aspect ratio.
	// [RU] Переводим fov камеры (горизонтальный, градусы) в поля рендерера fov_x и fov_y с учётом соотношения сторон экрана.
	gameLocal.CalcFov( fov, view->fov_x, view->fov_y );
}

/*
===============================================================================

  idCameraAnim

===============================================================================
*/

/*
====================
[EN] idCameraAnim: camera that plays a keyframed .camera animation. The "start"/"stop" events below drive playback; EV_Thread_SetCallback lets a script thread wait for the camera to finish (Stop() wakes it through idThread::ObjectMoveDone).
[RU] idCameraAnim: камера, проигрывающая покадровую анимацию .camera. События "start"/"stop" ниже управляют воспроизведением; EV_Thread_SetCallback позволяет скриптовому потоку ждать окончания камеры (Stop() будит его через idThread::ObjectMoveDone).
====================
*/
// [EN] EV_Camera_Start / EV_Camera_Stop: script event definitions "start" and "stop" with no parameters; scripts call them on the camera entity to begin or end the fly-through.
// [RU] EV_Camera_Start / EV_Camera_Stop: определения скриптовых событий "start" и "stop" без параметров; скрипты вызывают их у сущности-камеры, чтобы начать или завершить полёт.
const idEventDef EV_Camera_Start( "start", NULL );
const idEventDef EV_Camera_Stop( "stop", NULL );

/*
====================
[EN] CLASS_DECLARATION: registers idCameraAnim and maps its events: EV_Thread_SetCallback (script thread registers to wait for the camera) -> Event_SetCallback, EV_Camera_Stop -> Event_Stop, EV_Camera_Start -> Event_Start, EV_Activate -> Event_Activate.
[RU] CLASS_DECLARATION: регистрирует idCameraAnim и привязывает события: EV_Thread_SetCallback (скриптовый поток регистрируется в ожидании камеры) -> Event_SetCallback, EV_Camera_Stop -> Event_Stop, EV_Camera_Start -> Event_Start, EV_Activate -> Event_Activate.
====================
*/
CLASS_DECLARATION( idCamera, idCameraAnim )
	EVENT( EV_Thread_SetCallback,	idCameraAnim::Event_SetCallback )
	EVENT( EV_Camera_Stop,			idCameraAnim::Event_Stop )
	EVENT( EV_Camera_Start,			idCameraAnim::Event_Start )
	EVENT( EV_Activate,				idCameraAnim::Event_Activate )
END_CLASS


/*
=====================
idCameraAnim::idCameraAnim
=====================
*/
/*
====================
[EN] idCameraAnim: constructor. Resets playback fields: no waiting thread (threadNum = 0), zero offset, frameRate = 0 (filled by LoadAnim), cycle = 1 play, starttime = 0, no activator. The camera/cameraCuts lists start empty.
[RU] idCameraAnim: конструктор. Сбрасывает поля воспроизведения: нет ожидающего потока (threadNum = 0), нулевое смещение, frameRate = 0 (заполняет LoadAnim), cycle = 1 проход, starttime = 0, активатора нет. Списки camera/cameraCuts изначально пусты.
====================
*/
idCameraAnim::idCameraAnim() {
	// [EN] threadNum: number of the script thread waiting for this camera (0 = none); offset: world-space shift added to every frame position (0,0,0 here);
	//      frameRate: animation speed in frames per second (0 until LoadAnim); cycle: remaining play count (default 1); starttime: playback start time in ms;
	//      activator: entity that activated the camera (idEntityPtr, NULL here).
	// [RU] threadNum: номер скриптового потока, ожидающего камеру (0 — нет); offset: мировое смещение, прибавляемое к позиции каждого кадра (здесь (0,0,0));
	//      frameRate: скорость анимации в кадрах в секунду (0 до LoadAnim); cycle: сколько раз ещё проиграть (по умолчанию 1); starttime: время старта в мс;
	//      activator: сущность, активировавшая камеру (idEntityPtr, здесь NULL).
	threadNum = 0;
	offset.Zero();
	frameRate = 0;
	cycle = 1;
	starttime = 0;
	activator = NULL;

}

/*
=====================
idCameraAnim::~idCameraAnim
=====================
*/
/*
====================
[EN] idCameraAnim::~idCameraAnim: destructor. If this camera is currently the active game camera, clears gameLocal's camera pointer so it never dangles after deletion.
[RU] idCameraAnim::~idCameraAnim: деструктор. Если камера сейчас активна в игре, сбрасывает указатель камеры в gameLocal, чтобы после удаления не остался висячий указатель.
====================
*/
idCameraAnim::~idCameraAnim() {
	if ( gameLocal.GetCamera() == this ) {
		gameLocal.SetCamera( NULL );
	}
}

/*
===============
idCameraAnim::Save
================
*/
/*
====================
[EN] idCameraAnim::Save: writes playback state to a savegame: threadNum, offset, frameRate, starttime, cycle and the activator entity reference. The frames/cuts themselves are not written because Restore() reloads them from the .camera file.
     @param savefile [EN] savegame writer provided by the engine.
                     [RU] объект записи сохранения, переданный движком.
[RU] idCameraAnim::Save: записывает состояние воспроизведения в сохранение: threadNum, offset, frameRate, starttime, cycle и ссылку на сущность activator. Сами кадры/склейки не пишутся, так как Restore() заново загружает их из файла .camera.
====================
*/
void idCameraAnim::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( threadNum );
	savefile->WriteVec3( offset );
	savefile->WriteInt( frameRate );
	savefile->WriteInt( starttime );
	savefile->WriteInt( cycle );
	activator.Save( savefile );
}

/*
===============
idCameraAnim::Restore
================
*/
/*
====================
[EN] idCameraAnim::Restore: reads the playback state written by Save() and then calls LoadAnim() to rebuild cameraCuts and camera from the .camera file selected by spawnargs.
     @param savefile [EN] savegame reader provided by the engine.
                     [RU] объект чтения сохранения, переданный движком.
[RU] idCameraAnim::Restore: читает состояние воспроизведения, записанное Save(), а затем вызывает LoadAnim(), чтобы заново построить cameraCuts и camera из файла .camera, выбранного spawnargs.
====================
*/
void idCameraAnim::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( threadNum );
	savefile->ReadVec3( offset );
	savefile->ReadInt( frameRate );
	savefile->ReadInt( starttime );
	savefile->ReadInt( cycle );
	activator.Restore( savefile );

	// [EN] Frames and cuts are not stored in the savegame; re-parse the animation file to restore them.
	// [RU] Кадры и склейки не хранятся в сохранении; заново разбираем файл анимации, чтобы их восстановить.
	LoadAnim();
}

/*
=====================
idCameraAnim::Spawn
=====================
*/
/*
====================
[EN] idCameraAnim::Spawn: entity setup. If spawnarg "old_origin" is present (a vector), offset = current physics origin - old_origin so the authored animation coordinates are shifted to where this camera entity stands on the map; otherwise offset is zero. Marks the entity cinematic (keeps thinking during cinematics) and loads the animation.
[RU] idCameraAnim::Spawn: настройка сущности. Если задан spawnarg "old_origin" (вектор), offset = текущий физический origin - old_origin, чтобы авторские координаты анимации сместились к месту камеры на карте; иначе смещение ноль. Помечает сущность кинематографической (продолжает думать во время катсцен) и загружает анимацию.
====================
*/
void idCameraAnim::Spawn( void ) {
	// [EN] offset: world-space vector added to every parsed camera frame position. If "old_origin" exists, the difference between the map placement and the original position becomes the offset.
	// [RU] offset: мировой вектор, прибавляемый к позиции каждого кадра анимации. Если "old_origin" задан, смещением становится разница между положением на карте и исходной позицией.
	if ( spawnArgs.GetVector( "old_origin", "0 0 0", offset ) ) {
		offset = GetPhysics()->GetOrigin() - offset;
	} else {
		offset.Zero();
	}

	// [EN] Original note above: always think during cinematics. cinematic = true tells the entity system not to suspend this entity while a cinematic plays.
	// [RU] Перевод исходного комментария выше: всегда работать во время катсцен. cinematic = true говорит системе сущностей не приостанавливать эту сущность во время катсцены.
	// always think during cinematics
	// [EN] cinematic: idEntity flag; entities marked cinematic keep running Think() while a cinematic camera is active.
	// [RU] cinematic: флаг idEntity; помеченные сущности продолжают вызывать Think(), пока активна кинематографическая камера.
	cinematic = true;

	LoadAnim();
}

/*
================
idCameraAnim::Load
================
*/
/*
====================
[EN] idCameraAnim::LoadAnim: loads and parses the MD5 camera (.camera) animation file. The spawnarg "anim" names the animation key; the spawnarg "anim <key>" holds the file path (extension replaced by MD5_CAMERA_EXT). The file starts with "MD5Version <version>", a "commandline <token>" line, "numFrames N", "frameRate F", "numCuts C", a "cuts { ... }" list of frame indices and a "camera { ... }" block with numFrames entries (3 floats position t, 3 floats compressed quaternion q, 1 float fov). Missing keys/files or invalid values call gameLocal.Error() which aborts the current map load/script with an error message.
[RU] idCameraAnim::LoadAnim: загружает и разбирает файл анимации камеры MD5 (.camera). Spawnarg "anim" задаёт ключ анимации; spawnarg "anim <key>" хранит путь к файлу (расширение заменяется на MD5_CAMERA_EXT). Файл начинается с "MD5Version <версия>", строки "commandline <токен>", затем "numFrames N", "frameRate F", "numCuts C", список индексов кадров "cuts { ... }" и блок "camera { ... }" из numFrames записей (3 числа позиции t, 3 числа сжатого кватерниона q, 1 число fov). Отсутствие ключей/файла или неверные значения вызывают gameLocal.Error(), который прерывает загрузку карты/скрипт с сообщением об ошибке.
====================
*/
void idCameraAnim::LoadAnim( void ) {
	// [EN] version: .camera format version read from the file; parser: lexer (idLexer) that tokenizes the text file;
	//      token: scratch token used to skip the commandline string; numFrames: number of camera keyframes;
	//      numCuts: number of hard camera cuts; i: loop counter; filename: resolved .camera file path;
	//      key: animation key name from spawnarg "anim".
	// [RU] version: версия формата .camera из файла; parser: лексер (idLexer), разбивающий текстовый файл на токены;
	//      token: временный токен для пропуска строки commandline; numFrames: число ключевых кадров камеры;
	//      numCuts: число жёстких склеек камеры; i: счётчик цикла; filename: итоговый путь к файлу .camera;
	//      key: имя ключа анимации из spawnarg "anim".
	int			version;
	idLexer		parser( LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT );
	idToken		token;
	int			numFrames;
	int			numCuts;
	int			i;
	idStr		filename;
	const char	*key;

	// [EN] Read the animation key ("anim"); the actual file name is looked up under the key "anim <key>".
	// [RU] Читаем ключ анимации ("anim"); само имя файла ищется по ключу "anim <key>".
	key = spawnArgs.GetString( "anim" );
	if ( !key ) {
		gameLocal.Error( "Missing 'anim' key on '%s'", name.c_str() );
	}

	// [EN] va("anim %s", key) builds the spawnarg key such as "anim walk"; its value is the path to the camera file without extension.
	// [RU] va("anim %s", key) строит имя spawnarg, например "anim walk"; его значение — путь к файлу камеры без расширения.
	filename = spawnArgs.GetString( va( "anim %s", key ) );
	if ( !filename.Length() ) {
		gameLocal.Error( "Missing 'anim %s' key on '%s'", key, name.c_str() );
	}

	// [EN] Force the .camera extension (MD5_CAMERA_EXT) on the resolved file name.
	// [RU] Принудительно ставим расширение .camera (MD5_CAMERA_EXT) для найденного имени файла.
	filename.SetFileExtension( MD5_CAMERA_EXT );
	// [EN] LoadFile opens and tokenizes the file; false means the file is missing or unreadable -> fatal game error.
	// [RU] LoadFile открывает и токенизирует файл; false означает, что файл отсутствует или не читается -> фатальная ошибка игры.
	if ( !parser.LoadFile( filename ) ) {
		gameLocal.Error( "Unable to load '%s' on '%s'", filename.c_str(), name.c_str() );
	}

	// [EN] Reset both lists and set granularity 1 so every parsed element is allocated exactly (no extra slack).
	// [RU] Очищаем оба списка и задаём шаг 1, чтобы каждый элемент выделялся точно (без запаса).
	cameraCuts.Clear();
	cameraCuts.SetGranularity( 1 );
	camera.Clear();
	camera.SetGranularity( 1 );

	// [EN] Parse the header: "MD5Version" token followed by the version number, which must equal MD5_VERSION.
	// [RU] Разбираем заголовок: токен "MD5Version" и номер версии, который должен совпадать с MD5_VERSION.
	parser.ExpectTokenString( MD5_VERSION_STRING );
	version = parser.ParseInt();
	if ( version != MD5_VERSION ) {
		parser.Error( "Invalid version %d.  Should be version %d\n", version, MD5_VERSION );
	}

	// [EN] Original note above: skip the commandline. The next token ("commandline") and one following token (the export command line) are consumed and ignored.
	// [RU] Перевод исходного комментария выше: пропустить командную строку. Читаются и игнорируются токен "commandline" и следующий за ним один токен (командная строка экспорта).
	// skip the commandline
	parser.ExpectTokenString( "commandline" );
	parser.ReadToken( &token );

	// [EN] Original note above: parse num frames. numFrames must be > 0.
	// [RU] Перевод исходного комментария выше: разобрать число кадров. numFrames должен быть > 0.
	// parse num frames
	parser.ExpectTokenString( "numFrames" );
	numFrames = parser.ParseInt();
	if ( numFrames <= 0 ) {
		parser.Error( "Invalid number of frames: %d", numFrames );
	}

	// [EN] Original note above: parse framerate. frameRate is stored in frames per second and must be > 0 (also avoids division by zero later).
	// [RU] Перевод исходного комментария выше: разобрать частоту кадров. frameRate хранится в кадрах в секунду и должен быть > 0 (это же исключает деление на ноль позже).
	// parse framerate
	parser.ExpectTokenString( "frameRate" );
	frameRate = parser.ParseInt();
	if ( frameRate <= 0 ) {
		parser.Error( "Invalid framerate: %d", frameRate );
	}

	// [EN] Original note above: parse num cuts. numCuts must be between 0 and numFrames inclusive.
	// [RU] Перевод исходного комментария выше: разобрать число склеек. numCuts должно быть от 0 до numFrames включительно.
	// parse num cuts
	parser.ExpectTokenString( "numCuts" );
	numCuts = parser.ParseInt();
	if ( ( numCuts < 0 ) || ( numCuts > numFrames ) ) {
		parser.Error( "Invalid number of camera cuts: %d", numCuts );
	}

	// [EN] Original note above: parse the camera cuts. Each cut is a frame index in [1, numFrames-1] meaning the camera jumps (no interpolation) across that point.
	// [RU] Перевод исходного комментария выше: разобрать склейки камеры. Каждая склейка — индекс кадра в [1, numFrames-1], означающий скачок камеры (без интерполяции) через эту точку.
	// parse the camera cuts
	parser.ExpectTokenString( "cuts" );
	parser.ExpectTokenString( "{" );
	cameraCuts.SetNum( numCuts );
	for( i = 0; i < numCuts; i++ ) {
		cameraCuts[ i ] = parser.ParseInt();
		if ( ( cameraCuts[ i ] < 1 ) || ( cameraCuts[ i ] >= numFrames ) ) {
			parser.Error( "Invalid camera cut" );
		}
	}
	parser.ExpectTokenString( "}" );

	// [EN] Original note above: parse the camera frames. For every frame: 3 floats = position t (world units), 3 floats = compressed quaternion q (idCQuat orientation), 1 float = fov in degrees.
	// [RU] Перевод исходного комментария выше: разобрать кадры камеры. Для каждого кадра: 3 float = позиция t (мировые юниты), 3 float = сжатый кватернион q (ориентация idCQuat), 1 float = fov в градусах.
	// parse the camera frames
	parser.ExpectTokenString( "camera" );
	parser.ExpectTokenString( "{" );
	camera.SetNum( numFrames );
	for( i = 0; i < numFrames; i++ ) {
		parser.Parse1DMatrix( 3, camera[ i ].t.ToFloatPtr() );
		parser.Parse1DMatrix( 3, camera[ i ].q.ToFloatPtr() );
		camera[ i ].fov = parser.ParseFloat();
	}
	parser.ExpectTokenString( "}" );

// [EN] Original disabled debug block (#if 0, never compiled): it would print per-frame change of position/quaternion between consecutive keyframes and draw debug graphs. Dead variables inside: gGraph, tGraph, qGraph, dtGraph, dqGraph (idDebugGraph plots); t (position distance between frames), q (quaternion distance), diff_t/diff_q (change of that distance), last_t/last_q (previous values).
// [RU] Исходный отключённый отладочный блок (#if 0, не компилируется): он печатал бы изменение позиции/кватерниона между соседними ключевыми кадрами и рисовал отладочные графики. Мёртвые переменные внутри: gGraph, tGraph, qGraph, dtGraph, dqGraph (графики idDebugGraph); t (расстояние позиций между кадрами), q (расстояние кватернионов), diff_t/diff_q (изменение этого расстояния), last_t/last_q (предыдущие значения).
#if 0
	if ( !gameLocal.GetLocalPlayer() ) {
		return;
	}

	idDebugGraph gGraph;
	idDebugGraph tGraph;
	idDebugGraph qGraph;
	idDebugGraph dtGraph;
	idDebugGraph dqGraph;
	gGraph.SetNumSamples( numFrames );
	tGraph.SetNumSamples( numFrames );
	qGraph.SetNumSamples( numFrames );
	dtGraph.SetNumSamples( numFrames );
	dqGraph.SetNumSamples( numFrames );

	gameLocal.Printf( "\n\ndelta vec:\n" );
	float diff_t, last_t, t;
	float diff_q, last_q, q;
	diff_t = last_t = 0.0f;
	diff_q = last_q = 0.0f;
	for( i = 1; i < numFrames; i++ ) {
		t = ( camera[ i ].t - camera[ i - 1 ].t ).Length();
		q = ( camera[ i ].q.ToQuat() - camera[ i - 1 ].q.ToQuat() ).Length();
		diff_t = t - last_t;
		diff_q = q - last_q;
		gGraph.AddValue( ( i % 10 ) == 0 );
		tGraph.AddValue( t );
		qGraph.AddValue( q );
		dtGraph.AddValue( diff_t );
		dqGraph.AddValue( diff_q );

		gameLocal.Printf( "%d: %.8f  :  %.8f,     %.8f  :  %.8f\n", i, t, diff_t, q, diff_q  );
		last_t = t;
		last_q = q;
	}

	gGraph.Draw( colorBlue, 300.0f );
	tGraph.Draw( colorOrange, 60.0f );
	dtGraph.Draw( colorYellow, 6000.0f );
	qGraph.Draw( colorGreen, 60.0f );
	dqGraph.Draw( colorCyan, 6000.0f );
#endif
}

/*
===============
idCameraAnim::Start
================
*/
/*
====================
[EN] idCameraAnim::Start: begins playback. Reads spawnarg "cycle" (number of passes; 0 is replaced by 1, so the animation always plays at least once), logs if g_debugCinematic is on, stores starttime = gameLocal.time (ms), makes this the active game camera, activates TH_THINK so Think() runs, and if the local player already built a render view for this exact game time, forces CalculateRenderView() so the camera takes effect on this frame.
[RU] idCameraAnim::Start: запускает воспроизведение. Читает spawnarg "cycle" (число проходов; 0 заменяется на 1, так что анимация всегда играет хотя бы раз), пишет лог при g_debugCinematic, запоминает starttime = gameLocal.time (мс), делает камеру активной камерой игры, включает TH_THINK для вызова Think() и, если локальный игрок уже построил вид для этого же игрового времени, заставляет вызвать CalculateRenderView(), чтобы камера заработала уже в этом кадре.
====================
*/
void idCameraAnim::Start( void ) {
	// [EN] cycle: how many times to play the animation; 0 from the spawnarg is treated as 1.
	// [RU] cycle: сколько раз проиграть анимацию; 0 из spawnarg трактуется как 1.
	cycle = spawnArgs.GetInt( "cycle" );
	if ( !cycle ) {
		cycle = 1;
	}

	if ( g_debugCinematic.GetBool() ) {
		gameLocal.Printf( "%d: '%s' start\n", gameLocal.framenum, GetName() );
	}

	// [EN] starttime: game time in ms when this playback pass started; GetViewParms() measures elapsed time from it.
	// [RU] starttime: игровое время в мс начала текущего прохода; GetViewParms() отсчитывает от него прошедшее время.
	starttime = gameLocal.time;
	gameLocal.SetCamera( this );
	// [EN] BecomeActive(TH_THINK): set the think flag so the entity's Think() is called every frame.
	// [RU] BecomeActive(TH_THINK): выставляем флаг мышления, чтобы Think() сущности вызывался каждый кадр.
	BecomeActive( TH_THINK );

	// if the player has already created the renderview for this frame, have him update it again so that the camera starts this frame
	// [EN] The render view timestamp equals gameLocal.time only if the player already prepared this frame's view; rebuilding it makes the new camera visible immediately.
	// [RU] Отметка времени render view равна gameLocal.time, только если игрок уже подготовил вид этого кадра; пересборка делает новую камеру видимой сразу.
	if ( gameLocal.GetLocalPlayer()->GetRenderView()->time == gameLocal.time ) {
		gameLocal.GetLocalPlayer()->CalculateRenderView();
	}
}

/*
=====================
idCameraAnim::Stop
=====================
*/
/*
====================
[EN] idCameraAnim::Stop: stops playback if this is still the active game camera: logs if g_debugCinematic, clears TH_THINK, resets gameLocal's camera to NULL, wakes a waiting script thread (idThread::ObjectMoveDone(threadNum, this)) and clears threadNum, then activates targets of this entity with the stored activator.
[RU] idCameraAnim::Stop: останавливает воспроизведение, если эта камера всё ещё активна: пишет лог при g_debugCinematic, снимает TH_THINK, сбрасывает камеру gameLocal в NULL, будит ожидающий скриптовый поток (idThread::ObjectMoveDone(threadNum, this)) и обнуляет threadNum, затем активирует цели сущности от имени сохранённого activator.
====================
*/
void idCameraAnim::Stop( void ) {
	// [EN] Only the currently active camera may stop playback; otherwise this is a stale Stop call and is ignored.
	// [RU] Останавливать воспроизведение может только текущая активная камера; иначе вызов Stop устарел и игнорируется.
	if ( gameLocal.GetCamera() == this ) {
		if ( g_debugCinematic.GetBool() ) {
			gameLocal.Printf( "%d: '%s' stop\n", gameLocal.framenum, GetName() );
		}

		// [EN] Clear the think flag, return the view to the player (SetCamera(NULL)), and if a script thread was waiting, wake it and forget its number.
		// [RU] Снимаем флаг мышления, возвращаем вид игроку (SetCamera(NULL)) и, если скриптовый поток ждал, будим его и забываем его номер.
		BecomeInactive( TH_THINK );
		gameLocal.SetCamera( NULL );
		if ( threadNum ) {
			idThread::ObjectMoveDone( threadNum, this );
			threadNum = 0;
		}
		// [EN] Activate every entity targeted by the camera, passing the stored activator (may be NULL after a save/load if it was never activated).
		// [RU] Активируем все цели камеры, передавая сохранённый activator (может быть NULL после сохранения/загрузки, если камеру так и не активировали).
		ActivateTargets( activator.GetEntity() );
	}
}

/*
=====================
idCameraAnim::Think
=====================
*/
/*
====================
[EN] idCameraAnim::Think: per-frame update while TH_THINK is set. During a normal cinematic GetViewParms() handles frame advance and looping, so Think() only does work when gameLocal.skipCinematic is true (the player is skipping the cinematic and GetViewParms is not called). In that case it computes the current frame the same way; once the frame runs past the end it decrements cycle, and either advances starttime by one animation pass to loop or calls Stop(). One-frame animations never end here.
[RU] idCameraAnim::Think: обновление каждый кадр, пока установлен TH_THINK. При обычной катсцене кадры и циклы обрабатывает GetViewParms(), поэтому Think() работает только при gameLocal.skipCinematic (игрок пропускает катсцену и GetViewParms не вызывается). Тогда кадр вычисляется так же; когда кадр выходит за конец, cycle уменьшается, и либо starttime сдвигается на длительность прохода для цикла, либо вызывается Stop(). Одно-кадровые анимации здесь никогда не заканчиваются.
====================
*/
void idCameraAnim::Think( void ) {
	// [EN] frame: current animation frame index; frameTime: elapsed playback time (milliseconds when frameRate == USERCMD_HZ, otherwise elapsed_ms * frameRate).
	// [RU] frame: текущий индекс кадра анимации; frameTime: прошедшее время воспроизведения (миллисекунды при frameRate == USERCMD_HZ, иначе elapsed_ms * frameRate).
	int frame;
	int frameTime;

	if ( thinkFlags & TH_THINK ) {
		// [EN] Translation of the original comment above: check completion in Think when the cinematic is skipped, because idCameraAnim::GetViewParms is not called while skipping.
		// [RU] Перевод исходного комментария выше: проверяем завершение в Think при пропуске катсцены, потому что idCameraAnim::GetViewParms при пропуске не вызывается.
		// check if we're done in the Think function when the cinematic is being skipped (idCameraAnim::GetViewParms isn't called when skipping cinematics).
		if ( !gameLocal.skipCinematic ) {
			return;
		}

		// [EN] Original note below: 1-frame animations never end (mostly used for static cameras, so they stay on that frame).
		// [RU] Перевод исходного комментария ниже: одно-кадровые анимации никогда не заканчиваются (в основном это статичные камеры, поэтому кадр остаётся навсегда).
		if ( camera.Num() < 2 ) {
			// 1 frame anims never end
			return;
		}

		// [EN] Special case: frameRate == USERCMD_HZ (60 fps) steps exactly one animation frame per game tick, where gameLocal.msec is the tick length in ms. Otherwise elapsed ms are scaled by fps and divided by 1000 to get whole frames.
		// [RU] Особый случай: frameRate == USERCMD_HZ (60 fps) означает ровно один кадр анимации за игровой тик, где gameLocal.msec — длительность тика в мс. Иначе прошедшие мс умножаются на fps и делятся на 1000, давая целые кадры.
		if ( frameRate == USERCMD_HZ ) {
			frameTime	= gameLocal.time - starttime;
			frame		= frameTime / gameLocal.msec;
		} else {
			frameTime	= ( gameLocal.time - starttime ) * frameRate;
			frame		= frameTime / 1000;
		}
		
		// [EN] End check: each camera cut makes the effective frame count larger by one (cuts skip frames), hence camera.Num() + cameraCuts.Num() - 2 is the last valid start index. Decrement cycle; if passes remain, shift starttime by one animation duration in ms to loop; otherwise stop. Original quirk: the loop shift uses (camera.Num() - cameraCuts.Num()) * 1000 / frameRate, which differs from the +cameraCuts.Num() used in the end check when cuts exist.
		// [RU] Проверка конца: каждая склейка увеличивает эффективное число кадров на один (склейки пропускают кадры), поэтому camera.Num() + cameraCuts.Num() - 2 — последний допустимый начальный индекс. Уменьшаем cycle; если проходы остались, сдвигаем starttime на длительность анимации в мс для цикла; иначе останавливаемся. Особенность оригинала: сдвиг цикла считается как (camera.Num() - cameraCuts.Num()) * 1000 / frameRate, что при наличии склеек отличается от +cameraCuts.Num() в проверке конца.
		if ( frame > camera.Num() + cameraCuts.Num() - 2 ) {
			if ( cycle > 0 ) {
				cycle--;
			}

			if ( cycle != 0 ) {
				// advance start time so that we loop
				starttime += ( ( camera.Num() - cameraCuts.Num() ) * 1000 ) / frameRate;
			} else {
				Stop();
			}
		}
	}
}

/*
=====================
idCameraAnim::GetViewParms
=====================
*/
/*
====================
[EN] idCameraAnim::GetViewParms: evaluates the animation for the current game time and fills the render view. Elapsed = gameLocal.time - starttime. For normal frame rates: frame = elapsed*fps/1000 and lerp = fractional part; for frameRate == USERCMD_HZ: frame = elapsed_ms / gameLocal.msec (one frame per game tick) and no interpolation. cameraCuts are frame indices where the camera hard-cuts, so each passed cut shifts the used frame forward by one. Beyond the last frame the camera decrements cycle; if cycles remain it advances starttime by one animation length and recomputes the view recursively, otherwise Stop() is called (and if that activated another camera, that camera supplies the view; else the last frame is kept). Shapes: vieworg = frame position + offset, viewaxis from quaternion, fov_x/fov_y via gameLocal.CalcFov(); PVS areas are updated for the camera origin.
     @param view [EN] render view structure to fill with origin, axis and field of view.
                 [RU] структура вида для заполнения позицией, осью и углом обзора.
[RU] idCameraAnim::GetViewParms: вычисляет анимацию для текущего игрового времени и заполняет вид. Прошло = gameLocal.time - starttime. При обычной частоте: frame = elapsed*fps/1000 и lerp = дробная часть; при frameRate == USERCMD_HZ: frame = elapsed_ms / gameLocal.msec (один кадр за игровой тик) без интерполяции. cameraCuts — индексы кадров жёсткой склейки: каждая пройденная склейка сдвигает используемый кадр вперёд на один. За последним кадром цикл (cycle) уменьшается; если проходы остались, starttime сдвигается на длительность анимации и вид пересчитывается рекурсивно, иначе вызывается Stop() (и если он активировал другую камеру, вид берётся у неё; иначе остаётся последний кадр). Итог: vieworg = позиция кадра + offset, viewaxis из кватерниона, fov_x/fov_y через gameLocal.CalcFov(); для позиции камеры обновляются зоны PVS.
====================
*/
void idCameraAnim::GetViewParms( renderView_t *view ) {
	// [EN] realFrame: frame index before skipping cuts (shown by g_showcamerainfo); frame: playback frame after skipping cuts;
	//      frameTime: scaled elapsed time; lerp: interpolation factor 0..1 between frame and frame+1; invlerp: 1 - lerp;
	//      camFrame: pointer to the current keyframe pair (camFrame[0], camFrame[1]); i: cut-loop counter;
	//      cut: number of cuts passed so far (debug message); q1,q2,q3: start/end/result quaternions for the spherical interpolation.
	// [RU] realFrame: индекс кадра до пропуска склеек (показывается при g_showcamerainfo); frame: кадр после пропуска склеек;
	//      frameTime: масштабированное прошедшее время; lerp: коэффициент интерполяции 0..1 между кадром и следующим; invlerp: 1 - lerp;
	//      camFrame: указатель на текущую пару ключевых кадров (camFrame[0], camFrame[1]); i: счётчик цикла склеек;
	//      cut: сколько склеек пройдено (для отладочной печати); q1,q2,q3: начальный/конечный/итоговый кватернионы для сферической интерполяции.
	int				realFrame;
	int				frame;
	int				frameTime;
	float			lerp;
	float			invlerp;
	cameraFrame_t	*camFrame;
	int				i;
	int				cut;
	idQuat			q1, q2, q3;

	assert( view );
	if ( !view ) {
		return;
	}

		// [EN] Original note below: no frames loaded, most likely in the middle of a restore; leave the view untouched. FIXME (original): better to avoid calling GetViewParms during a restore.
		// [RU] Перевод исходного комментария ниже: кадры ещё не загружены, скорее всего идёт восстановление из сохранения; вид не трогаем. FIXME (оригинал): лучше не вызывать GetViewParms во время восстановления.
	if ( camera.Num() == 0 ) {
		// we most likely are in the middle of a restore
		// FIXME: it would be better to fix it so this doesn't get called during a restore
		return;
	}

	// [EN] Frame/time math: at frameRate == USERCMD_HZ one animation frame lasts one game tick (gameLocal.msec ms) and lerp stays 0 (no sub-frame interpolation). Otherwise elapsed ms * frameRate gives time in 1/1000 frames; whole part is the frame, remainder/1000 is lerp.
	// [RU] Расчёт кадра/времени: при frameRate == USERCMD_HZ один кадр анимации длится один игровой тик (gameLocal.msec мс), а lerp = 0 (без подкадровой интерполяции). Иначе прошедшие мс * frameRate дают время в 1/1000 кадра; целая часть — кадр, остаток/1000 — lerp.
	if ( frameRate == USERCMD_HZ ) {
		frameTime	= gameLocal.time - starttime;
		frame		= frameTime / gameLocal.msec;
		lerp		= 0.0f;
	} else {
		frameTime	= ( gameLocal.time - starttime ) * frameRate;
		frame		= frameTime / 1000;
		lerp		= ( frameTime % 1000 ) * 0.001f;
	}

	// [EN] Original note above: skip any frames where camera cuts occur. realFrame is the raw computed frame; for each cut already passed, frame is incremented so the cut frame itself is never blended with the next one.
	// [RU] Перевод исходного комментария выше: пропустить кадры, на которых происходят склейки. realFrame — исходный вычисленный кадр; для каждой уже пройденной склейки frame увеличивается, чтобы кадр склейки не смешивался со следующим.
	// skip any frames where camera cuts occur
	realFrame = frame;
	cut = 0;
	for( i = 0; i < cameraCuts.Num(); i++ ) {
		if ( frame < cameraCuts[ i ] ) {
			break;
		}
		frame++;
		cut++;
	}

	// [EN] Debug print: recompute the frame/cut one game tick earlier (prevFrameTime, prevFrame, prevCut) and print "cut N" when the cut number changed. Original note: prevFrameTime uses the same *frameRate scaling even when frameRate == USERCMD_HZ.
	// [RU] Отладочная печать: пересчитываем кадр/склейку на один игровой тик раньше (prevFrameTime, prevFrame, prevCut) и печатаем "cut N", когда номер склейки изменился. Замечание об оригинале: prevFrameTime использует то же умножение на frameRate даже при frameRate == USERCMD_HZ.
	if ( g_debugCinematic.GetBool() ) {
		int prevFrameTime	= ( gameLocal.time - starttime - gameLocal.msec ) * frameRate;
		int prevFrame		= prevFrameTime / 1000;
		int prevCut;

		prevCut = 0;
		for( i = 0; i < cameraCuts.Num(); i++ ) {
			if ( prevFrame < cameraCuts[ i ] ) {
				break;
			}
			prevFrame++;
			prevCut++;
		}

		if ( prevCut != cut ) {
			gameLocal.Printf( "%d: '%s' cut %d\n", gameLocal.framenum, GetName(), cut );
		}
	}

	// clamp to the first frame.  also check if this is a one frame anim.  one frame anims would end immediately,
	// but since they're mainly used for static cams anyway, just stay on it infinitely.
	// [EN] Original note above: clamp to the first frame; also check one-frame anims. They would end immediately, but since they are mainly used for static cameras they just stay on frame 0 forever. Note camera[0].q is idCQuat, converted via ToQuat() then ToMat3().
	// [RU] Перевод исходного комментария выше: ограничить первым кадром; также проверка одно-кадровых анимаций. Они закончились бы сразу, но используются в основном для статичных камер, поэтому навсегда остаются на кадре 0. Заметим: camera[0].q — idCQuat, преобразуется через ToQuat(), затем ToMat3().
	if ( ( frame < 0 ) || ( camera.Num() < 2 ) ) {
		view->viewaxis = camera[ 0 ].q.ToQuat().ToMat3();
		view->vieworg = camera[ 0 ].t + offset;
		view->fov_x = camera[ 0 ].fov;
	// [EN] Past the end of the animation: decrement cycle; if passes remain, advance starttime by one full pass (camera.Num() - cameraCuts.Num()) * 1000 / frameRate and recurse to recompute the view for the new time. Otherwise stop: if Stop() activated another camera, use that camera's view; else hold the very last frame.
	// [RU] Конец анимации: уменьшаем cycle; если проходы остались, сдвигаем starttime на длительность прохода (camera.Num() - cameraCuts.Num()) * 1000 / frameRate и рекурсивно пересчитываем вид для нового времени. Иначе останавливаемся: если Stop() активировал другую камеру — берём её вид; иначе остаёмся на самом последнем кадре.
	} else if ( frame > camera.Num() - 2 ) {
		if ( cycle > 0 ) {
			cycle--;
		}

		if ( cycle != 0 ) {
			// advance start time so that we loop
			starttime += ( ( camera.Num() - cameraCuts.Num() ) * 1000 ) / frameRate;
			GetViewParms( view );
			return;
		}

		Stop();
		if ( gameLocal.GetCamera() != NULL ) {
			// we activated another camera when we stopped, so get it's viewparms instead
			gameLocal.GetCamera()->GetViewParms( view );
			return;
		} else {
			// just use our last frame
			camFrame = &camera[ camera.Num() - 1 ];
			view->viewaxis = camFrame->q.ToQuat().ToMat3();
			view->vieworg = camFrame->t + offset;
			view->fov_x = camFrame->fov;
		}
	// [EN] No sub-frame interpolation: use the current frame directly. Original quirk: here camFrame[0].q.ToMat3() is called on the compressed quaternion type, while the first-frame branch uses camera[0].q.ToQuat().ToMat3(); both yield the same orientation.
	// [RU] Без подкадровой интерполяции: берём текущий кадр напрямую. Особенность оригинала: здесь camFrame[0].q.ToMat3() вызывается у сжатого кватерниона, тогда как ветка первого кадра использует camera[0].q.ToQuat().ToMat3(); результат одинаков.
	} else if ( lerp == 0.0f ) {
		camFrame = &camera[ frame ];
		view->viewaxis = camFrame[ 0 ].q.ToMat3();
		view->vieworg = camFrame[ 0 ].t + offset;
		view->fov_x = camFrame[ 0 ].fov;
	// [EN] Sub-frame interpolation between camFrame[0] (current frame) and camFrame[1] (next frame): spherical linear interpolation (Slerp) of quaternions for rotation, linear blend for origin (plus offset) and for fov.
	// [RU] Подкадровая интерполяция между camFrame[0] (текущий кадр) и camFrame[1] (следующий кадр): сферическая линейная интерполяция (Slerp) кватернионов для поворота, линейное смешение позиции (плюс offset) и fov.
	} else {
		camFrame = &camera[ frame ];
		invlerp = 1.0f - lerp;
		q1 = camFrame[ 0 ].q.ToQuat();
		q2 = camFrame[ 1 ].q.ToQuat();
		q3.Slerp( q1, q2, lerp );
		view->viewaxis = q3.ToMat3();
		view->vieworg = camFrame[ 0 ].t * invlerp + camFrame[ 1 ].t * lerp + offset;
		view->fov_x = camFrame[ 0 ].fov * invlerp + camFrame[ 1 ].fov * lerp;
	}

	// [EN] Convert horizontal fov_x (degrees) into renderer fov_x/fov_y; original behavior: the hidden fov_x member of idCamera is not updated from the animation frame here.
	// [RU] Переводим горизонтальный fov_x (градусы) в fov_x/fov_y рендерера; так в оригинале: скрытое поле fov_x класса idCamera здесь не обновляется из кадра анимации.
	gameLocal.CalcFov( view->fov_x, view->fov_x, view->fov_y );

	// [EN] Original note above: setup the PVS (potentially visible set) for this frame. UpdatePVSAreas tells the visibility system which PVS areas contain the camera point.
	// [RU] Перевод исходного комментария выше: настроить PVS (потенциально видимый набор) для этого кадра. UpdatePVSAreas сообщает системе видимости, в каких зонах PVS находится точка камеры.
	// setup the pvs for this frame
	UpdatePVSAreas( view->vieworg );
	
// [EN] Original disabled debug block (#if 0): would draw a debug box/axes at the camera position each new game time (lastFrame, lastFrameVec are its static locals). Never compiled.
// [RU] Исходный отключённый отладочный блок (#if 0): рисовал бы отладочный бокс/оси в позиции камеры при каждом новом игровом времени (lastFrame, lastFrameVec — его статические локальные переменные). Не компилируется.
#if 0
	static int lastFrame = 0;
	static idVec3 lastFrameVec( 0.0f, 0.0f, 0.0f );
	if ( gameLocal.time != lastFrame ) {
		gameRenderWorld->DebugBounds( colorCyan, idBounds( view->vieworg ).Expand( 16.0f ), vec3_origin, gameLocal.msec );
		gameRenderWorld->DebugLine( colorRed, view->vieworg, view->vieworg + idVec3( 0.0f, 0.0f, 2.0f ), 10000, false );
		gameRenderWorld->DebugLine( colorCyan, lastFrameVec, view->vieworg, 10000, false );
		gameRenderWorld->DebugLine( colorYellow, view->vieworg + view->viewaxis[ 0 ] * 64.0f, view->vieworg + view->viewaxis[ 0 ] * 66.0f, 10000, false );
		gameRenderWorld->DebugLine( colorOrange, view->vieworg + view->viewaxis[ 0 ] * 64.0f, view->vieworg + view->viewaxis[ 0 ] * 64.0f + idVec3( 0.0f, 0.0f, 2.0f ), 10000, false );
		lastFrameVec = view->vieworg;
		lastFrame = gameLocal.time;
	}
#endif

	// [EN] g_showcamerainfo: cvar that prints the current frame (realFrame + 1, 1-based) over the total number of non-cut frames in the console; ^5 and ^7 are Doom 3 color codes in the format string.
	// [RU] g_showcamerainfo: cvar, печатающий в консоль текущий кадр (realFrame + 1, с единицы) из общего числа кадров без склеек; ^5 и ^7 — цветовые коды Doom 3 в строке формата.
	if ( g_showcamerainfo.GetBool() ) {
		gameLocal.Printf( "^5Frame: ^7%d/%d\n\n\n", realFrame + 1, camera.Num() - cameraCuts.Num() );
	}
}

/*
===============
idCameraAnim::Event_Activate
================
*/
/*
====================
[EN] idCameraAnim::Event_Activate: activation toggles playback. Remembers the activator entity (for ActivateTargets on stop); if the camera is already thinking (playing) it calls Stop(), otherwise Start().
     @param _activator [EN] entity that activated the camera; stored in member activator. The name starts with '_' to avoid shadowing the member.
                       [RU] сущность, активировавшая камеру; сохраняется в поле activator. Имя начинается с '_', чтобы не перекрывать поле-член.
[RU] idCameraAnim::Event_Activate: активация переключает воспроизведение. Запоминает сущность-активатор (для ActivateTargets при остановке); если камера уже думает (играет) — вызывает Stop(), иначе Start().
====================
*/
void idCameraAnim::Event_Activate( idEntity *_activator ) {
	activator = _activator;
	if ( thinkFlags & TH_THINK ) {
		Stop();
	} else {
		Start();
	}
}

/*
===============
idCameraAnim::Event_Start
================
*/
/*
====================
[EN] idCameraAnim::Event_Start: script event handler "start" that simply calls Start() to begin camera playback.
[RU] idCameraAnim::Event_Start: обработчик скриптового события "start", просто вызывающий Start() для запуска камеры.
====================
*/
void idCameraAnim::Event_Start( void ) {
	Start();
}

/*
===============
idCameraAnim::Event_Stop
================
*/
/*
====================
[EN] idCameraAnim::Event_Stop: script event handler "stop" that simply calls Stop() to end playback and return to the player view.
[RU] idCameraAnim::Event_Stop: обработчик скриптового события "stop", просто вызывающий Stop() для остановки камеры и возврата вида игрока.
====================
*/
void idCameraAnim::Event_Stop( void ) {
	Stop();
}

/*
================
idCameraAnim::Event_SetCallback
================
*/
/*
====================
[EN] idCameraAnim::Event_SetCallback: called by a script thread that wants to wait for the camera to finish. If this camera is the active game camera and no thread is registered yet, stores the current script thread number (idThread::CurrentThreadNum()) in threadNum and returns 1/true to the script; otherwise returns 0/false. Stop() later wakes that thread with idThread::ObjectMoveDone(threadNum, this).
[RU] idCameraAnim::Event_SetCallback: вызывается скриптовым потоком, желающим дождаться окончания камеры. Если эта камера активна и поток ещё не зарегистрирован, сохраняет номер текущего скриптового потока (idThread::CurrentThreadNum()) в threadNum и возвращает 1/true в скрипт; иначе возвращает 0/false. Позже Stop() будит этот поток через idThread::ObjectMoveDone(threadNum, this).
====================
*/
void idCameraAnim::Event_SetCallback( void ) {
	if ( ( gameLocal.GetCamera() == this ) && !threadNum ) {
		threadNum = idThread::CurrentThreadNum();
		idThread::ReturnInt( true );
	} else {
		idThread::ReturnInt( false );
	}
}
