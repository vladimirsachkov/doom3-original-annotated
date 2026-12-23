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

#ifndef __GAME_CAMERA_H__
#define __GAME_CAMERA_H__


/*
===============================================================================

[EN] File overview (Camera.h): declares the camera entity family used to show a
     temporary view different from the player's own eyes: idCamera (abstract
     base interface), idCameraView (static/attached viewpoint) and idCameraAnim
     (animation-driven fly-through camera loaded from a .camera file). The game
     switches to such an entity through gameLocal.SetCamera()/GetCamera().
     Terms: entity = idEntity object placed in the map; spawnargs = key/value
     settings of a map entity; renderView_t = view description (origin, axis,
     FOV, time) passed to the renderer every frame; FOV = field of view in degrees.

[RU] Обзор файла (Camera.h): объявляет семейство сущностей-камер, показывающих
     временный вид, отличный от вида из глаз игрока: idCamera (абстрактный
     базовый интерфейс), idCameraView (статическая/привязанная точка обзора) и
     idCameraAnim (камера, летящая по анимации из файла .camera). Игра
     переключается на такую сущность через gameLocal.SetCamera()/GetCamera().
     Термины: сущность (entity) — объект idEntity, размещённый на карте;
     spawnargs — пары «ключ-значение» из описания сущности на карте;
     renderView_t — описание вида (позиция, ориентация, FOV, время) для
     рендерера; FOV — угол поля зрения в градусах.

===============================================================================
*/
// [EN] (translation of the existing comment) Original note: "Camera providing an alternative view of the level."
// [RU] (перевод существующего комментария) Исходная заметка: «Камера, обеспечивающая альтернативный вид уровня».
/*
===============================================================================

Camera providing an alternative view of the level.

===============================================================================
*/

/*
====================
[EN] idCamera: abstract base class for all camera entities.
     It is an idEntity (ABSTRACT_PROTOTYPE, never spawned directly by its own
     class name); concrete subclasses override GetViewParms() to describe the
     view. The game keeps one active camera (gameLocal.SetCamera) and asks it for
     a render view; when the camera stops, control returns to the player's view.
     Lifecycle: created and owned by the map entity system (idGameLocal) and
     referenced by raw pointer while active.
[RU] idCamera: абстрактный базовый класс всех сущностей-камер.
     Это idEntity (ABSTRACT_PROTOTYPE, сама по себе по имени класса не
     спавнится); конкретные наследники переопределяют GetViewParms(), описывая
     вид. Игра хранит одну активную камеру (gameLocal.SetCamera) и запрашивает
     у неё вид для рендера; при остановке камеры управление возвращается к виду
     игрока. Владение: объект создаётся и принадлежит системе сущностей карты
     (idGameLocal), пока камера активна, на неё ссылаются сырым указателем.
====================
*/
class idCamera : public idEntity {
public:
// [EN] ABSTRACT_PROTOTYPE(idCamera): registers idCamera in Doom 3's runtime class system as an abstract class (it cannot be instantiated directly by name; concrete subclasses are created instead). Macro is unchanged.
// [RU] ABSTRACT_PROTOTYPE(idCamera): регистрирует idCamera в системе классов Doom 3 как абстрактный класс (его нельзя создать напрямую по имени; создаются конкретные наследники). Макрос не изменён.
	ABSTRACT_PROTOTYPE( idCamera );

/*
====================
[EN] Spawn: entity initialization called once when the camera is spawned. idCamera's own implementation is an empty no-op; subclasses set themselves up here (idCameraView reads spawnargs/fov, idCameraAnim loads its animation).
[RU] Spawn: инициализация сущности, вызывается один раз при спавне камеры. Реализация самого idCamera пуста; наследники настраиваются здесь (idCameraView читает spawnargs/fov, idCameraAnim загружает анимацию).
====================
*/
	void					Spawn( void );
/*
====================
[EN] GetViewParms: pure virtual method (declared with = 0). A concrete camera must fill the supplied renderView_t with its world origin, view axis and field-of-view values. Called from GetRenderView() and by cinematic code that needs the current camera view.
     @param view [EN] pointer to the renderView_t structure to fill with vieworg, viewaxis, fov_x/fov_y.
     @param view [RU] указатель на структуру renderView_t, которую нужно заполнить полями vieworg, viewaxis, fov_x/fov_y.
[RU] GetViewParms: чисто виртуальный метод (объявлен с = 0). Конкретная камера обязана заполнить переданную renderView_t своим мировым положением, осью взгляда и углом обзора. Вызывается из GetRenderView() и из кода катсцен, которому нужен текущий вид камеры.
====================
*/
	virtual void			GetViewParms( renderView_t *view ) = 0;
/*
====================
[EN] GetRenderView: returns this entity's renderView_t (the view object owned by idEntity) after asking the camera-specific GetViewParms() to fill it with the camera's pose and FOV.
     @return [EN] pointer to the entity's renderView_t; valid until the next view update.
     @return [RU] указатель на renderView_t сущности; действителен до следующего обновления вида.
[RU] GetRenderView: возвращает renderView_t этой сущности (объект вида, принадлежащий idEntity), предварительно заполнив его через GetViewParms() положением и FOV камеры.
====================
*/
	virtual renderView_t *	GetRenderView();
/*
====================
[EN] Stop: virtual hook called when the camera is no longer needed. The base implementation is an empty inline no-op ({}); subclasses override it to leave gameLocal's camera and release state.
[RU] Stop: виртуальный хук, вызываемый когда камера больше не нужна. Базовая реализация — пустая встроенная заглушка ({}); наследники переопределяют его, чтобы снять камеру в gameLocal и освободить состояние.
====================
*/
	virtual void			Stop( void ){} ;
};

// [EN] (translation of the existing comment) idCameraView section header (original section comment).
// [RU] (перевод существующего комментария) Заголовок раздела idCameraView (исходный комментарий-разделитель).
/*
===============================================================================

idCameraView

===============================================================================
*/

/*
====================
[EN] idCameraView: concrete camera placed on the map like a normal entity.
     By default the view comes from this entity's own physics origin and axis;
     optional spawnargs attach the origin to another entity ('attachedTo') and/or
     aim the camera at another entity ('attachedView'). Activatable by a trigger
     (spawnarg 'trigger'), saved/restored in savegames.
[RU] idCameraView: конкретная камера, размещаемая на карте как обычная сущность.
     По умолчанию вид берётся из физического origin и axis самой сущности;
     необязательные spawnargs привязывают позицию к другой сущности ('attachedTo')
     и/или направляют камеру на другую сущность ('attachedView'). Может
     включаться триггером (spawnarg 'trigger'), сохраняется/загружается в сейвах.
====================
*/
class idCameraView : public idCamera {
public:
// [EN] CLASS_PROTOTYPE(idCameraView): registers the concrete camera class in Doom 3's runtime class system so it can be spawned from map entities/scripts. Macro unchanged.
// [RU] CLASS_PROTOTYPE(idCameraView): регистрирует конкретный класс камеры в системе классов Doom 3, чтобы его можно было спавнить из сущностей карты/скриптов. Макрос не изменён.
	CLASS_PROTOTYPE( idCameraView );
/*
====================
[EN] idCameraView: constructor (defined in Camera.cpp). Sets fov = 90.0f and clears attachedTo and attachedView to NULL.
[RU] idCameraView: конструктор (определён в Camera.cpp). Задаёт fov = 90.0f и обнуляет attachedTo и attachedView в NULL.
====================
*/
							idCameraView();

// [EN] (translation of the existing comment) Original inline note for Save/Restore: "save games" (these methods persist the camera in save files).
// [RU] (перевод существующего комментария) Исходная пометка к Save/Restore: «save games» (методы сохраняют камеру в файлах сохранений).
	// save games
/*
====================
[EN] Save: writes this camera's state to a savegame: fov, attachedTo and attachedView are serialized as floats/object references.
     @param savefile [EN] savegame writer supplied by the engine.
     @param savefile [RU] объект записи сохранения, переданный движком.
[RU] Save: записывает состояние камеры в сохранение: fov, attachedTo и attachedView сериализуются как число и ссылки на объекты.
====================
*/
	void					Save( idSaveGame *savefile ) const;				// archives object for save game file
/*
====================
[EN] Restore: reads the values written by Save() back from a savegame (fov, attachedTo, attachedView).
     @param savefile [EN] savegame reader supplied by the engine.
     @param savefile [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает значения, записанные Save(), обратно из сохранения (fov, attachedTo, attachedView).
====================
*/
	void					Restore( idRestoreGame *savefile );				// unarchives object from save game file

/*
====================
[EN] Spawn: initializes the camera view. Ensures 'cameraTarget' spawnarg is set (defaults to own 'name'), reads fov (default 90 degrees), posts EV_Camera_SetAttachments to resolve attachedTo/attachedView and calls UpdateChangeableSpawnArgs().
[RU] Spawn: инициализирует камеру. Гарантирует наличие spawnarg 'cameraTarget' (по умолчанию — собственное 'name'), читает fov (по умолчанию 90 градусов), откладывает событие EV_Camera_SetAttachments для поиска attachedTo/attachedView и вызывает UpdateChangeableSpawnArgs().
====================
*/
	void					Spawn( );
/*
====================
[EN] GetViewParms: computes the camera's view. Origin is taken from attachedTo if set, otherwise from this entity. If attachedView is set, the view axis points from the origin toward attachedView's physics origin; otherwise this entity's axis is used. fov is converted by gameLocal.CalcFov().
     @param view [EN] render view structure to fill (origin, axis, fov_x, fov_y).
     @param view [RU] структура вида для заполнения (origin, axis, fov_x, fov_y).
[RU] GetViewParms: вычисляет вид камеры. Origin берётся у attachedTo, если он задан, иначе у самой сущности. Если задан attachedView, ось взгляда направлена из origin к физическому origin attachedView; иначе используется axis этой сущности. fov переводится в углы через gameLocal.CalcFov().
====================
*/
	virtual void			GetViewParms( renderView_t *view );
/*
====================
[EN] Stop: deactivates this camera: logs a debug line if g_debugCinematic (a console variable, cvar) is on, clears the active game camera (gameLocal.SetCamera(NULL)) and activates its targets (ActivateTargets) for the local player.
[RU] Stop: выключает камеру: пишет отладочную строку при включённой консольной переменной g_debugCinematic (cvar), сбрасывает активную камеру игры (gameLocal.SetCamera(NULL)) и активирует её цели (ActivateTargets) от имени локального игрока.
====================
*/
	virtual void			Stop( void );

protected:
/*
====================
[EN] Event_Activate: script event handler for EV_Activate (map triggers/script threads). If spawnarg 'trigger' is true, toggles the game camera: sets this camera active when it is not current, otherwise clears it, with optional debug output.
     @param activator [EN] entity that activated the camera (not used by this handler).
     @param activator [RU] сущность, активировавшая камеру (в обработчике не используется).
[RU] Event_Activate: обработчик события EV_Activate (триггеры карты/скриптовые потоки). Если spawnarg 'trigger' истинен, переключает игровую камеру: делает эту камеру активной, когда она не текущая, иначе сбрасывает её; при отладке пишет лог.
====================
*/
	void					Event_Activate( idEntity *activator );
/*
====================
[EN] Event_SetAttachments: posted event that resolves the optional 'attachedTo' and 'attachedView' spawnargs into entity pointers via SetAttachment().
[RU] Event_SetAttachments: отложенное событие, которое превращает необязательные spawnargs 'attachedTo' и 'attachedView' в указатели на сущности через SetAttachment().
====================
*/
	void					Event_SetAttachments();
/*
====================
[EN] SetAttachment: reads spawnarg named by p; if its string is non-empty, finds the entity with that name via gameLocal.FindEntity() and stores it in *e. An empty spawnarg leaves *e unchanged (NULL or previous value).
     @param e [EN] address of the member pointer to fill (attachedTo or attachedView).
     @param e [RU] адрес поля-указателя для заполнения (attachedTo или attachedView).
     @param p [EN] name of the spawnarg key holding the target entity name.
     @param p [RU] имя ключа spawnarg, в котором хранится имя целевой сущности.
[RU] SetAttachment: читает spawnarg с именем p; если строка непустая, ищет сущность с таким именем через gameLocal.FindEntity() и записывает её в *e. Пустой spawnarg оставляет *e без изменений (NULL или прежнее значение).
====================
*/
	void					SetAttachment( idEntity **e, const char *p );
// [EN] fov: horizontal field of view in degrees for this camera (spawnarg 'fov', default 90). Converted to fov_x/fov_y by gameLocal.CalcFov(). Saved/restored in savegames.
// [RU] fov: горизонтальный угол обзора камеры в градусах (spawnarg 'fov', по умолчанию 90). Переводится в fov_x/fov_y через gameLocal.CalcFov(). Сохраняется/загружается в сейвах.
	float					fov;
// [EN] attachedTo: raw pointer to the entity whose physics origin should be used as the camera position; NULL (default) means use this camera entity itself. Saved/restored as an object reference.
// [RU] attachedTo: сырой указатель на сущность, чей физический origin используется как позиция камеры; NULL (по умолчанию) — использовать саму сущность-камеру. Сохраняется/загружается как ссылка на объект.
	idEntity				*attachedTo;
// [EN] attachedView: raw pointer to the entity the camera should look at; when non-NULL, the view axis is the normalized direction from camera origin to this entity's origin. NULL means use the camera entity's own axis. Saved/restored.
// [RU] attachedView: сырой указатель на сущность, на которую смотрит камера; если не NULL, ось взгляда — нормированное направление от позиции камеры к origin этой сущности. NULL — используется собственная axis камеры. Сохраняется/загружается.
	idEntity				*attachedView;
};



// [EN] (translation of the existing comment) Original note: "A camera which follows a path defined by an animation."
// [RU] (перевод существующего комментария) Исходная заметка: «Камера, которая движется по пути, заданному анимацией».
/*
===============================================================================

A camera which follows a path defined by an animation.

===============================================================================
*/

/*
====================
[EN] cameraFrame_t: one keyframe of an idCameraAnim animation. One frame stores
     where the camera is (t), how it is rotated (q) and its FOV in degrees (fov).
     Frames are parsed from a .camera file and interpolated during playback.
[RU] cameraFrame_t: один ключевой кадр анимации idCameraAnim. Кадр хранит,
     где находится камера (t), как она повёрнута (q) и её FOV в градусах (fov).
     Кадры читаются из файла .camera и интерполируются при воспроизведении.
====================
*/
typedef struct {
// [EN] q: camera orientation stored as a compressed quaternion (idCQuat) to save memory/disk; interpolated between keyframes during playback.
// [RU] q: ориентация камеры в виде сжатого кватерниона (idCQuat) для экономии памяти/диска; интерполируется между ключевыми кадрами при воспроизведении.
	idCQuat				q;
// [EN] t: camera position in world units relative to the animation's origin; the entity's offset is added when the view is built.
// [RU] t: позиция камеры в мировых юнитах относительно начала анимации; при построении вида прибавляется смещение сущности offset.
	idVec3				t;
// [EN] fov: field of view in degrees for this keyframe; linearly interpolated between neighboring frames and converted via gameLocal.CalcFov().
// [RU] fov: угол обзора в градусах для этого ключевого кадра; линейно интерполируется между соседними кадрами и переводится через gameLocal.CalcFov().
	float				fov;
} cameraFrame_t;

/*
====================
[EN] idCameraAnim: concrete camera that plays a keyframed fly-through animation.
     The animation is loaded from an MD5 camera file (.camera) selected by the
     spawnargs 'anim' / 'anim <key>'. While active it is the game camera and fills
     the render view from the interpolated frames (with support for cuts and
     looping via 'cycle'). A script thread can wait for the camera to finish via
     Event_SetCallback(); Stop() wakes it with idThread::ObjectMoveDone().
[RU] idCameraAnim: конкретная камера, воспроизводящая покадровую анимацию полёта.
     Анимация загружается из файла камеры MD5 (.camera), выбранного spawnargs
     'anim' / 'anim <key>'. Пока камера активна, она является камерой игры и
     заполняет вид рендера интерполированными кадрами (поддерживаются склейки
     cameraCuts и циклы 'cycle'). Скриптовый поток может ждать окончания через
     Event_SetCallback(); Stop() будит его вызовом idThread::ObjectMoveDone().
====================
*/
class idCameraAnim : public idCamera {
public:
// [EN] CLASS_PROTOTYPE(idCameraAnim): registers the animation camera class in Doom 3's runtime class system. Macro unchanged.
// [RU] CLASS_PROTOTYPE(idCameraAnim): регистрирует класс камеры-анимации в системе классов Doom 3. Макрос не изменён.
	CLASS_PROTOTYPE( idCameraAnim );

/*
====================
[EN] idCameraAnim: constructor (defined in Camera.cpp). Sets threadNum = 0, offset = (0,0,0), frameRate = 0, cycle = 1, starttime = 0 and clears the activator entity pointer; camera/cameraCuts lists start empty.
[RU] idCameraAnim: конструктор (определён в Camera.cpp). Обнуляет threadNum, offset, frameRate, starttime, задаёт cycle = 1 и очищает указатель activator; списки camera и cameraCuts изначально пусты.
====================
*/
							idCameraAnim();
/*
====================
[EN] ~idCameraAnim: destructor. If this camera is currently the active game camera (gameLocal.GetCamera() == this), clears it with gameLocal.SetCamera(NULL) so the game does not keep a dangling camera pointer.
[RU] ~idCameraAnim: деструктор. Если камера сейчас активна в игре (gameLocal.GetCamera() == this), сбрасывает её через gameLocal.SetCamera(NULL), чтобы игра не хранила висячий указатель на камеру.
====================
*/
							~idCameraAnim();

// [EN] (translation of the existing comment) Original inline note for Save/Restore: "save games" (these methods persist the camera in save files).
// [RU] (перевод существующего комментария) Исходная пометка к Save/Restore: «save games» (методы сохраняют камеру в файлах сохранений).
	// save games
/*
====================
[EN] Save: writes playback state to a savegame: threadNum, offset, frameRate, starttime, cycle and the activator entity reference. The frame/cut lists are not written here; Restore() re-reads them from the .camera file with LoadAnim().
     @param savefile [EN] savegame writer supplied by the engine.
     @param savefile [RU] объект записи сохранения, переданный движком.
[RU] Save: записывает состояние воспроизведения в сохранение: threadNum, offset, frameRate, starttime, cycle и ссылку на сущность activator. Списки кадров/склеек здесь не пишутся; Restore() заново читает их из файла .camera через LoadAnim().
====================
*/
	void					Save( idSaveGame *savefile ) const;				// archives object for save game file
/*
====================
[EN] Restore: reads the playback state saved by Save() and then calls LoadAnim() to rebuild cameraCuts and camera from the .camera file named by spawnargs.
     @param savefile [EN] savegame reader supplied by the engine.
     @param savefile [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает состояние воспроизведения, записанное Save(), а затем вызывает LoadAnim(), чтобы заново построить cameraCuts и camera из файла .camera, указанного в spawnargs.
====================
*/
	void					Restore( idRestoreGame *savefile );				// unarchives object from save game file

/*
====================
[EN] Spawn: sets up the animation camera. If spawnarg 'old_origin' is present, offset = current physics origin - old_origin (so the animation keeps its authored world placement); otherwise offset is zero. Marks the entity cinematic (think even during cinematics) and calls LoadAnim().
[RU] Spawn: настраивает камеру-анимацию. Если задан spawnarg 'old_origin', offset = текущий физический origin - old_origin (чтобы анимация сохранила авторское положение в мире); иначе offset = (0,0,0). Помечает сущность как кинематографическую (работает и во время катсцен) и вызывает LoadAnim().
====================
*/
	void					Spawn( void );
/*
====================
[EN] GetViewParms: evaluates the animation at gameLocal.time - starttime. For regular frame rates it holds/interpolates the two neighboring cameraFrame_t entries; for frameRate == USERCMD_HZ it advances one frame per game tick. Frames listed in cameraCuts are skipped as interpolation targets (instant cuts). Sets vieworg (frame position + offset), viewaxis and fov; when the animation passes its end it loops while cycle remains or calls Stop().
     @param view [EN] render view structure to fill with origin, axis and FOV.
     @param view [RU] структура вида для заполнения позицией, осью и FOV.
[RU] GetViewParms: вычисляет анимацию по времени gameLocal.time - starttime. При обычной частоте кадров берётся/интерполируется пара соседних cameraFrame_t; при frameRate == USERCMD_HZ кадр меняется раз в игровой тик. Кадры из cameraCuts не интерполируются (мгновенная склейка). Заполняет vieworg (позиция кадра + offset), viewaxis и fov; по достижении конца анимация зацикливается, пока cycle не исчерпан, иначе вызывается Stop().
====================
*/
	virtual void			GetViewParms( renderView_t *view );

private:
// [EN] threadNum: number of the script thread waiting for this camera to finish (0 = none). Recorded by Event_SetCallback(); Stop() reports completion with idThread::ObjectMoveDone(threadNum, this). Saved/restored.
// [RU] threadNum: номер скриптового потока, ожидающего завершения камеры (0 — нет). Запоминается в Event_SetCallback(); Stop() сообщает о завершении через idThread::ObjectMoveDone(threadNum, this). Сохраняется/загружается.
	int						threadNum;
// [EN] offset: world-space offset in units added to every animation frame position. Computed at Spawn from spawnarg 'old_origin' as entity origin - old_origin, or zero if absent. Saved/restored.
// [RU] offset: мировое смещение в юнитах, прибавляемое к позиции каждого кадра анимации. Вычисляется в Spawn из spawnarg 'old_origin' как origin сущности - old_origin, либо ноль. Сохраняется/загружается.
	idVec3					offset;
// [EN] frameRate: animation playback speed in frames per second, parsed from the .camera file. The special value USERCMD_HZ switches GetViewParms to one-frame-per-game-tick stepping. Saved/restored.
// [RU] frameRate: скорость воспроизведения анимации в кадрах в секунду, читается из файла .camera. Особое значение USERCMD_HZ переключает GetViewParms на шаг «один кадр за игровой тик». Сохраняется/загружается.
	int						frameRate;
// [EN] starttime: gameLocal.time in milliseconds when the current playback pass began. Loop iterations advance it by the animation length, and elapsed frame time is computed as gameLocal.time - starttime. Saved/restored.
// [RU] starttime: gameLocal.time в миллисекундах, когда начался текущий проход воспроизведения. При зацикливании сдвигается на длительность анимации; прошедшее время кадра = gameLocal.time - starttime. Сохраняется/загружается.
	int						starttime;
// [EN] cycle: how many times the animation still has to play. At Start() it is read from spawnarg 'cycle' (0 replaced by 1); each time the last frame is passed it is decremented and playback stops when it reaches 0. Saved/restored.
// [RU] cycle: сколько раз ещё должна проиграться анимация. В Start() берётся из spawnarg 'cycle' (0 заменяется на 1); при проходе последнего кадра уменьшается, и при достижении 0 воспроизведение останавливается. Сохраняется/загружается.
	int						cycle;
// [EN] cameraCuts: sorted list of frame indices where a hard cut occurs in the .camera file; interpolation is not blended across these frames. Filled by LoadAnim() and rebuilt on Restore() (not written to savegames directly).
// [RU] cameraCuts: отсортированный список индексов кадров, где в файле .camera происходит жёсткая склейка; через такие кадры интерполяция не смешивается. Заполняется в LoadAnim() и перестраивается в Restore() (напрямую в сейв не пишется).
	idList<int>				cameraCuts;
// [EN] camera: list of all animation keyframes (cameraFrame_t: position t, compressed quaternion q, fov) parsed from the .camera file by LoadAnim(). Filled in Restore() via LoadAnim() rather than serialized.
// [RU] camera: список всех ключевых кадров анимации (cameraFrame_t: позиция t, сжатый кватернион q, fov), прочитанных из файла .camera в LoadAnim(). В Restore() заполняется через LoadAnim(), а не сериализуется напрямую.
	idList<cameraFrame_t>	camera;
// [EN] activator: entity reference to whoever activated the camera (set in Event_Activate); passed to ActivateTargets() when the camera stops. idEntityPtr is a savegame-safe reference that serializes as an entity object reference.
// [RU] activator: ссылка на сущность, активировавшую камеру (задаётся в Event_Activate); передаётся в ActivateTargets() при остановке камеры. idEntityPtr — безопасная для сохранений ссылка, сериализуемая как ссылка на объект-сущность.
	idEntityPtr<idEntity>	activator;

/*
====================
[EN] Start: begins camera playback. Reads 'cycle' (0 becomes 1), prints a debug line if enabled, sets starttime = gameLocal.time, makes this the active game camera (gameLocal.SetCamera(this)), becomes active for thinking (TH_THINK); if the local player already built a render view for this frame, forces a recalculation so the camera takes effect immediately.
[RU] Start: запускает воспроизведение. Читает 'cycle' (0 становится 1), при отладке пишет строку, задаёт starttime = gameLocal.time, делает камеру активной (gameLocal.SetCamera(this)), включает мышление (TH_THINK); если локальный игрок уже построил вид для этого кадра, заставляет пересчитать его, чтобы камера заработала сразу.
====================
*/
	void					Start( void );
/*
====================
[EN] Stop: declared private here but overrides the virtual idCamera::Stop(). If this is the active game camera, deactivates thinking, clears the game camera (SetCamera(NULL)), wakes a waiting script thread via idThread::ObjectMoveDone(threadNum, this) and clears threadNum, then activates targets using the stored activator.
[RU] Stop: объявлен в private, но переопределяет виртуальный idCamera::Stop(). Если это активная камера игры, выключает мышление, сбрасывает камеру (SetCamera(NULL)), будит ожидающий скриптовый поток через idThread::ObjectMoveDone(threadNum, this) и обнуляет threadNum, затем активирует цели от имени сохранённого activator.
====================
*/
	void					Stop( void );
/*
====================
[EN] Think: per-frame update while TH_THINK is set. It only advances anything when gameLocal.skipCinematic is true (cinematic skipping): computes the current frame; once the frame passes the end of the camera list it decrements cycle, advances starttime to loop if cycles remain, or calls Stop() when cycle reaches 0. During normal playback GetViewParms() handles looping.
[RU] Think: обновление каждый кадр, пока установлен TH_THINK. Продвигает анимацию только при gameLocal.skipCinematic (пропуск катсцены): вычисляет текущий кадр; когда кадр выходит за конец списка, уменьшает cycle, сдвигает starttime для нового цикла или вызывает Stop() при cycle == 0. При обычном воспроизведении зацикливание делает GetViewParms().
====================
*/
	void					Think( void );

/*
====================
[EN] LoadAnim: loads and parses the .camera animation file. Looks up the animation name from spawnargs 'anim' and 'anim <key>', appends the .camera extension, reads it with idLexer (MD5 camera format: version, commandline, numFrames, frameRate, cuts and per-frame position/quaternion/fov) into cameraCuts and camera. Calls gameLocal.Error() on missing files or malformed data.
[RU] LoadAnim: загружает и разбирает файл анимации .camera. Берёт имя анимации из spawnargs 'anim' и 'anim <key>', добавляет расширение .camera, читает через idLexer (формат камеры MD5: версия, командная строка, numFrames, frameRate, склейки и для каждого кадра позиция/кватернион/fov) в cameraCuts и camera. При отсутствии файла или ошибке формата вызывает gameLocal.Error().
====================
*/
	void					LoadAnim( void );
/*
====================
[EN] Event_Start: script event handler that simply calls Start() to begin camera playback.
[RU] Event_Start: обработчик скриптового события, просто вызывающий Start() для запуска камеры.
====================
*/
	void					Event_Start( void );
/*
====================
[EN] Event_Stop: script event handler that simply calls Stop() to end camera playback and restore the player view.
[RU] Event_Stop: обработчик скриптового события, просто вызывающий Stop() для остановки камеры и возврата вида игрока.
====================
*/
	void					Event_Stop( void );
/*
====================
[EN] Event_SetCallback: called by a script thread that wants to wait for this camera. If this camera is the active one and no thread is registered yet, stores the current thread number in threadNum and returns true to script; otherwise returns false. Stop() later wakes that thread with ObjectMoveDone().
[RU] Event_SetCallback: вызывается скриптовым потоком, желающим дождаться окончания камеры. Если камера активна и поток ещё не зарегистрирован, сохраняет номер текущего потока в threadNum и возвращает true в скрипт; иначе возвращает false. Позже Stop() будит этот поток через ObjectMoveDone().
====================
*/
	void					Event_SetCallback( void );
/*
====================
[EN] Event_Activate: script event handler for EV_Activate. Stores the activator entity, then toggles playback: if the camera is already thinking (active) it calls Stop(), otherwise it calls Start().
     @param activator [EN] entity that triggered this camera; stored for target activation on Stop().
     @param activator [RU] сущность, активировавшая камеру; сохраняется для активации целей в Stop().
[RU] Event_Activate: обработчик события EV_Activate. Сохраняет сущность-активатор, затем переключает воспроизведение: если камера уже думает (активна) — вызывает Stop(), иначе Start().
====================
*/
	void					Event_Activate( idEntity *activator );
};

#endif /* !__GAME_CAMERA_H__ */
