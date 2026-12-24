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
[EN] File overview (GameEdit.cpp): developer/editor-side game editing helpers.
     Implements idCursor3D (invisible cursor/drag-force entity used while
     dragging), idDragEntity (in-game physics dragging with a trace ray,
     idForce_Drag, debug labels, selection/delete/bind/unbind actions) and
     idEditEntities (g_editEntityMode entity picker/highlighter), plus the
     idGameEdit interface (global gameEdit) used by the Radiant/editor layer to
     inspect/spawn/modify entities and edit map entities. These features are
     developer tools: they affect the running game only when explicitly enabled
     (drag/edit cvars, cheat commands or editor calls), drawing debug visuals
     or changing entities/map files, while normal gameplay does not use them.
[RU] Обзор файла (GameEdit.cpp): средства редактирования игры для разработчика/
     редактора. Реализует idCursor3D (невидимая сущность-курсор с силой
     перетаскивания), idDragEntity (перетаскивание физики в игре лучом
     трассировки, idForce_Drag, отладочными подписями, выбор/удаление/привязка/
     отвязка) и idEditEntities (выбор/подсветка сущностей по g_editEntityMode),
     а также интерфейс idGameEdit (глобальный gameEdit) для Radiant/редактора:
     просмотр/спавн/изменение сущностей и правка сущностей карты. Это
     инструменты разработчика: на игру они влияют только при явном включении
     (cvar перетаскивания/редактирования, чит-команды или вызовы редактора),
     рисуя отладочные элементы или меняя сущности/файлы карт; обычный геймплей
     их не использует.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, render/debug helpers). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, отладочные помощники).
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: gameLocal, idEntity, physics, player, AF entities, map file and cvars used by editors/dragging. / [RU] Главный заголовок игры: gameLocal, idEntity, физика, игрок, AF-сущности, карта и cvars для редактора/перетаскивания.
#include "Game_local.h"


/*
===============================================================================

	Ingame cursor.

===============================================================================
*/

// [EN] Existing section banner "Ingame cursor" above translated: register idCursor3D as an idEntity subclass in the runtime class system with an empty event table (debug/drag helper, never used in normal play). / [RU] Перевод баннера «Ingame cursor» выше: зарегистрировать idCursor3D как наследника idEntity в системе классов с пустой таблицей событий (отладочный помощник перетаскивания, в обычной игре не используется).
CLASS_DECLARATION( idEntity, idCursor3D )
// [EN] Close idCursor3D class declaration (no class-specific events). / [RU] Закрыть объявление класса idCursor3D (своих событий нет).
END_CLASS

/*
===============
idCursor3D::idCursor3D
===============
*/
/*
===============
[EN] idCursor3D::idCursor3D: constructor for the invisible drag cursor entity;
     zeroes draggedPosition (world-space target point drawn as red arrow).
     Base idEntity constructor initializes entity fields; cursor object itself
     is spawned on demand by idDragEntity::Update. Developer drag helper only.
[RU] idCursor3D::idCursor3D: конструктор невидимой сущности-курсора
     перетаскивания; обнуляет draggedPosition (мировая целевая точка красной
     стрелки). Базовый конструктор idEntity инициализирует поля сущности; сам
     курсор создаётся по необходимости в idDragEntity::Update. Только отладка
     перетаскивания.
===============
*/
idCursor3D::idCursor3D( void ) {
	// [EN] Clear dragged target position to (0,0,0). / [RU] Обнулить целевую позицию перетаскивания (0,0,0).
	draggedPosition.Zero();
}

/*
===============
idCursor3D::~idCursor3D
===============
*/
/*
===============
[EN] idCursor3D::~idCursor3D: destructor; empty body, base idEntity destructor
     performs normal entity cleanup (its idForce_Drag member detaches itself
     when destroyed). Developer drag helper only.
[RU] idCursor3D::~idCursor3D: деструктор; тело пустое, базовый деструктор
     idEntity выполняет обычную очистку сущности (член idForce_Drag сам
     отвязывается при разрушении). Только отладка перетаскивания.
===============
*/
idCursor3D::~idCursor3D( void ) {
}

/*
===============
idCursor3D::Spawn
===============
*/
/*
===============
[EN] idCursor3D::Spawn: empty override of idEntity::Spawn. The cursor entity is
     configured entirely by idDragEntity::Update (force, physics, origin/axis)
     rather than from map spawn arguments. Affects only editing drag behavior.
[RU] idCursor3D::Spawn: пустое переопределение idEntity::Spawn. Сущность-курсор
     полностью настраивается в idDragEntity::Update (сила, физика, origin/ось),
     а не через spawnargs карты. Влияет только на редактирование/перетаскивание.
===============
*/
void idCursor3D::Spawn( void ) {
}

/*
===============
idCursor3D::Present
===============
*/
/*
===============
[EN] idCursor3D::Present: debug visualization for the drag cursor. Only runs
     when TH_UPDATEVISUALS is set: clears that flag (BecomeInactive), reads the
     entity physics origin and axis, draws a short yellow arrow from origin +
     axis[1]*-5 + axis[2]*5 to origin (size 2) and a red arrow from origin to
     draggedPosition (size 2) using gameRenderWorld debug renderer. Visible
     only as developer debug overlay during dragging; no gameplay simulation
     changes.
[RU] idCursor3D::Present: отладочная визуализация курсора перетаскивания.
     Работает только при установленном TH_UPDATEVISUALS: снимает флаг
     (BecomeInactive), берёт origin и ось физики сущности, рисует короткую
     жёлтую стрелку из origin + axis[1]*-5 + axis[2]*5 в origin (размер 2) и
     красную стрелку из origin в draggedPosition (размер 2) через отладочный
     рендер gameRenderWorld. Видно только как отладочная подсказка разработчика
     при перетаскивании; симуляцию игры не меняет.
===============
*/
void idCursor3D::Present( void ) {
	// don't present to the renderer if the entity hasn't changed
	// [EN] Existing comment above translated: skip presentation if entity visuals were not flagged changed (TH_UPDATEVISUALS off). / [RU] Перевод комментария выше: не представлять, если визуальные данные сущности не помечены изменёнными (TH_UPDATEVISUALS выключен).
	if ( !( thinkFlags & TH_UPDATEVISUALS ) ) {
		// [EN] Nothing changed: return without drawing. / [RU] Ничего не изменилось: выйти без отрисовки.
		return;
	}
	// [EN] Clear TH_UPDATEVISUALS flag so debug arrows are drawn only when marked again. / [RU] Снять TH_UPDATEVISUALS, чтобы отладочные стрелки рисовались только после нового запроса.
	BecomeInactive( TH_UPDATEVISUALS );

	// [EN] Local const reference: cursor entity world origin from physics. / [RU] Локальная const-ссылка: мировой origin сущности-курсора из физики.
	const idVec3 &origin = GetPhysics()->GetOrigin();
	// [EN] Local const reference: cursor entity world orientation axes (axis[0..2]). / [RU] Локальная const-ссылка: мировые оси ориентации курсора (axis[0..2]).
	const idMat3 &axis = GetPhysics()->GetAxis();
	// [EN] Draw small yellow reference arrow near cursor origin (up/back relative to axis) using DebugArrow size 2. / [RU] Нарисовать маленькую жёлтую опорную стрелку у origin курсора (относительно осей) через DebugArrow размер 2.
	gameRenderWorld->DebugArrow( colorYellow, origin + axis[1] * -5.0f + axis[2] * 5.0f, origin, 2 );
	// [EN] Draw red arrow from cursor origin to draggedPosition target point, size 2. / [RU] Нарисовать красную стрелку из origin курсора в целевую точку draggedPosition, размер 2.
	gameRenderWorld->DebugArrow( colorRed, origin, draggedPosition, 2 );
}

/*
===============
idCursor3D::Think
===============
*/
/*
===============
[EN] idCursor3D::Think: per-frame update of drag cursor. While TH_THINK is
     set, calls drag.Evaluate(gameLocal.time) to apply/maintain the drag force
     to the attached physics body; always calls Present() to update debug
     arrows when TH_UPDATEVISUALS set. Developer drag helper; no normal
     gameplay unless drag mode is used.
[RU] idCursor3D::Think: покадровое обновление курсора перетаскивания. Пока
     установлен TH_THINK, вызывает drag.Evaluate(gameLocal.time), применяя/
     поддерживая силу перетаскивания к привязанному физическому телу; всегда
     вызывает Present() для обновления отладочных стрелок при
     TH_UPDATEVISUALS. Отладочный помощник; в обычном геймплее не участвует.
===============
*/
void idCursor3D::Think( void ) {
	// [EN] Thinking active for drag cursor? / [RU] Активно обновление курсора перетаскивания?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Evaluate drag force at current game time (pulls physics body toward target). / [RU] Вычислить силу перетаскивания на текущем игровом времени (тянет физическое тело к цели).
		drag.Evaluate( gameLocal.time );
	}
	// [EN] Draw debug arrows if visuals flagged. / [RU] Нарисовать отладочные стрелки, если визуальные данные помечены.
	Present();
}


/*
===============================================================================

	Allows entities to be dragged through the world with physics.

===============================================================================
*/

// [EN] Existing section description above translated: this section "Allows entities to be dragged through the world with physics." Maximum trace ray length (2048 world units) used in idDragEntity::Update when picking a drag target. / [RU] Перевод описания секции выше: «Позволяет перетаскивать сущности по миру с помощью физики». Максимальная длина луча трассировки (2048 мировых единиц) при выборе цели перетаскивания в idDragEntity::Update.
#define MAX_DRAG_TRACE_DISTANCE			2048.0f

/*
==============
idDragEntity::idDragEntity
==============
*/
/*
==============
[EN] idDragEntity::idDragEntity: constructor; sets cursor entity pointer NULL
     and calls Clear() to reset drag/selection state. Created in gameLocal for
     in-game physics dragging; harmless when drag mode is never used.
[RU] idDragEntity::idDragEntity: конструктор; ставит указатель сущности-курсора
     NULL и вызывает Clear() для сброса состояния перетаскивания/выделения.
     Создаётся в gameLocal для перетаскивания физики в игре; безвреден, если
     режим перетаскивания не используется.
==============
*/
idDragEntity::idDragEntity( void ) {
	// [EN] No cursor entity allocated yet. / [RU] Сущность-курсор ещё не создана.
	cursor = NULL;
	// [EN] Reset drag and selection fields to empty state. / [RU] Сбросить поля перетаскивания и выделения в пустое состояние.
	Clear();
}

/*
==============
idDragEntity::~idDragEntity
==============
*/
/*
==============
[EN] idDragEntity::~idDragEntity: destructor. Stops any active drag, clears the
     safe selected entity pointer, deletes owned cursor entity if it was
     spawned, and clears cursor pointer. Only frees developer drag resources.
[RU] idDragEntity::~idDragEntity: деструктор. Останавливает активное
     перетаскивание, очищает безопасный указатель выбранной сущности, удаляет
     принадлежащую сущность-курсор (если создавалась) и обнуляет указатель
     cursor. Только освобождение ресурсов отладочного перетаскивания.
==============
*/
idDragEntity::~idDragEntity( void ) {
	// [EN] Drop active drag and deactivate cursor thinking. / [RU] Сбросить активное перетаскивание и отключить обновление курсора.
	StopDrag();
	// [EN] Forget selected entity. / [RU] Забыть выбранную сущность.
	selected = NULL;
	// [EN] Delete cursor entity if created (deleting NULL safe). / [RU] Удалить сущность-курсор, если создавалась (delete NULL безопасен).
	delete cursor;
	// [EN] Clear dangling cursor pointer after deletion. / [RU] Обнулить указатель курсора после удаления.
	cursor = NULL;
}


/*
==============
idDragEntity::Clear
==============
*/
/*
==============
[EN] idDragEntity::Clear: resets all drag bookkeeping state: dragEnt=NULL,
     joint=INVALID_JOINT, body id=0, localEntityPoint/localPlayerPoint zero,
     bodyName empty, selected=NULL. Does not delete cursor entity; used in
     constructor/reset paths. Affects only developer drag state.
[RU] idDragEntity::Clear: сбрасывает состояние перетаскивания: dragEnt=NULL,
     joint=INVALID_JOINT, id тела=0, localEntityPoint/localPlayerPoint в ноль,
     bodyName пустое, selected=NULL. Не удаляет сущность-курсор; используется в
     конструкторе/сбросе. Влияет только на состояние отладочного перетаскивания.
==============
*/
void idDragEntity::Clear() {
	// [EN] No entity currently dragged. / [RU] Никакая сущность сейчас не перетаскивается.
	dragEnt			= NULL;
	// [EN] No skeleton joint selected (drag whole body). / [RU] Сустав скелета не выбран (тащим тело целиком).
	joint			= INVALID_JOINT;
	// [EN] Physics body/part index starts at 0. / [RU] Индекс физического тела/части начинается с 0.
	id				= 0;
	// [EN] Clear grab point in entity local space. / [RU] Очистить точку захвата в локальном пространстве сущности.
	localEntityPoint.Zero();
	// [EN] Clear grab point in player space. / [RU] Очистить точку захвата в пространстве игрока.
	localPlayerPoint.Zero();
	// [EN] Clear dragged articulated body name. / [RU] Очистить имя перетаскиваемого тела артикулированной фигуры.
	bodyName.Clear();
	// [EN] Clear selected entity. / [RU] Очистить выбранную сущность.
	selected		= NULL;
}

/*
==============
idDragEntity::StopDrag
==============
*/
/*
==============
[EN] idDragEntity::StopDrag: ends current drag by clearing dragEnt pointer and,
     if cursor exists, calling cursor->BecomeInactive(TH_THINK) so cursor no
     longer evaluates idForce_Drag. Cursor entity remains allocated for reuse.
     Affects only developer drag mode.
[RU] idDragEntity::StopDrag: завершает перетаскивание, очищая указатель dragEnt
     и, если курсор есть, вызывая cursor->BecomeInactive(TH_THINK), чтобы
     курсор перестал вычислять idForce_Drag. Сущность-курсор остаётся
     выделенной для повторного использования. Влияет только на режим
     отладочного перетаскивания.
==============
*/
void idDragEntity::StopDrag( void ) {
	// [EN] Detach currently dragged entity pointer. / [RU] Отвязать указатель текущей перетаскиваемой сущности.
	dragEnt = NULL;
	// [EN] Cursor entity exists? / [RU] Сущность-курсор существует?
	if ( cursor ) {
		// [EN] Stop cursor TH_THINK updates (drag force no longer evaluated). / [RU] Остановить обновление курсора TH_THINK (сила перетаскивания больше не вычисляется).
		cursor->BecomeInactive( TH_THINK );
	}
}

/*
==============
idDragEntity::Update
==============
*/
/*
==============
[EN] idDragEntity::Update: per-frame drag logic driven by the local player.
     Reads view position/axis via player->GetViewPos. If no entity is currently
     dragged (dragEnt NULL) and attack button is held (BUTTON_ATTACK):
       - traces a point ray from viewPoint along viewAxis[0] *
         MAX_DRAG_TRACE_DISTANCE (2048) against CONTENTS_SOLID|RENDERMODEL|BODY
         ignoring the player;
       - if hit (fraction<1): newEnt = gameLocal.entities[trace.c.entityNum];
         if that entity is bound to a master, maps trace.c.id to bind joint
         clipmodel id (joint handle->id) or bind body id, then switches newEnt
         to its bind master;
       - if newEnt is an active idAFEntity_Base: newJoint =
         CLIPMODEL_ID_TO_JOINT_HANDLE(trace.c.id), trace.c.id =
         af->BodyForClipModelId(trace.c.id), newBodyName = AF body name;
       - else if not idWorldspawn: for negative trace.c.id converts to joint
         handle, otherwise INVALID_JOINT; bodyName empty; worldspawn is ignored
         (newEnt=NULL);
       - with a valid newEnt: stores dragEnt/selected/joint/id/bodyName;
         lazily spawns idCursor3D via gameLocal.SpawnEntityType; computes
         localPlayerPoint = (hitPoint - viewPoint)*viewAxis^T and
         localEntityPoint = (hitPoint - phys->GetOrigin(id))*phys->GetAxis(id)^T;
         initializes cursor->drag with g_dragDamping, sets its physics/body/id
         and local point, shows cursor; for AF/RigidBody/Monster physics makes
         cursor active TH_THINK to evaluate drag force.
     If an entity is dragged (drag = dragEnt.GetEntity()):
       - if attack released: StopDrag() and return;
       - moves cursor origin to viewPoint + localPlayerPoint*viewAxis and axis
         to viewAxis; updates drag.SetDragPosition(cursor physics origin);
       - if dragging a skeleton joint with renderEntity+animator: samples joint
         world transform, sets cursor->draggedPosition to renderEntity origin +
         local joint * renderEntity axis and draws debug text (entity name,
         class, joint name, body name) at cursor; otherwise draggedPosition =
         cursor origin and draws name/class/bodyName text;
       - if a previously selected entity exists and g_dragShowSelection is true:
         draws its render bounds as yellow DebugBox.
     Affects physics dragging/debug overlay only in developer drag mode; no
     effect during normal play unless g_dragEntity/edit tools are used.
[RU] idDragEntity::Update: покадровая логика перетаскивания, управляемая
     локальным игроком. Берёт позицию/оси вида из player->GetViewPos. Если
     сейчас никто не перетаскивается (dragEnt NULL) и зажата кнопка атаки
     (BUTTON_ATTACK):
       - пускает точечный луч из viewPoint по viewAxis[0] *
         MAX_DRAG_TRACE_DISTANCE (2048) по
         CONTENTS_SOLID|RENDERMODEL|BODY, игнорируя игрока;
       - при попадании (fraction<1): newEnt = gameLocal.entities[trace.c.entityNum];
         если сущность привязана к мастеру, переводит trace.c.id в id
         клип-модели сустава (handle->id) или id тела привязки и заменяет
         newEnt на её bind master;
       - если newEnt — активная idAFEntity_Base: newJoint =
         CLIPMODEL_ID_TO_JOINT_HANDLE(trace.c.id), trace.c.id =
         af->BodyForClipModelId(trace.c.id), newBodyName = имя тела AF;
       - иначе если это не idWorldspawn: для отрицательного trace.c.id
         переводит в handle сустава, иначе INVALID_JOINT; bodyName пусто;
         worldspawn игнорируется (newEnt=NULL);
       - при валидном newEnt: сохраняет dragEnt/selected/joint/id/bodyName;
         при необходимости создаёт idCursor3D через SpawnEntityType; считает
         localPlayerPoint = (точка попадания - viewPoint)*viewAxis^T и
         localEntityPoint = (точка - phys->GetOrigin(id))*phys->GetAxis(id)^T;
         инициализирует cursor->drag значением g_dragDamping, задаёт
         физику/тело/id и локальную точку, показывает курсор; для физики
         AF/RigidBody/Monster активирует cursor TH_THINK для расчёта силы.
     Если сущность перетаскивается (drag = dragEnt.GetEntity()):
       - при отпускании атаки StopDrag() и выход;
       - двигает origin курсора в viewPoint + localPlayerPoint*viewAxis, ось —
         viewAxis; обновляет drag.SetDragPosition(origin физики курсора);
       - если тянется сустав скелета при наличии renderEntity+animator: берёт
         мировой трансформ сустава, ставит cursor->draggedPosition = origin
         renderEntity + локальный сустав * ось renderEntity и рисует
         отладочный текст (имя сущности, класс, сустав, имя тела) у курсора;
         иначе draggedPosition = origin курсора и рисует имя/класс/bodyName;
       - если есть ранее выбранная сущность и g_dragShowSelection истинна:
         рисует её границы рендера жёлтым DebugBox.
     Влияет на физическое перетаскивание/отладочный оверлей только в режиме
     разработчика; в обычной игре без g_dragEntity/редактора не проявляется.
@param player [EN] Local player providing view ray and attack button state / [RU] Локальный игрок, дающий луч вида и состояние кнопки атаки
==============
*/
void idDragEntity::Update( idPlayer *player ) {
	// [EN] Local vectors: player view position and temporary entity/body origin. / [RU] Локальные векторы: позиция вида игрока и временный origin сущности/тела.
	idVec3 viewPoint, origin;
	// [EN] Local matrices: player view axis and temporary physics body axis. / [RU] Локальные матрицы: оси вида игрока и временная ось физического тела.
	idMat3 viewAxis, axis;
	// [EN] Local trace_t: result of drag-target trace ray (hit point/entity/id/fraction). / [RU] Локальный trace_t: результат луча выбора цели (точка/сущность/id/доля).
	trace_t trace;
	// [EN] Local pointer: candidate entity under cursor after trace/bind conversion. / [RU] Локальный указатель: кандидат-сущность под курсором после трассировки/привязки.
	idEntity *newEnt;
	// [EN] Local idAngles: declared but unused in this function (original leftover). / [RU] Локальный idAngles: объявлен, но не используется (наследие оригинала).
	idAngles angles;
	// [EN] Local joint handle: skeleton joint to drag (or INVALID_JOINT). / [RU] Локальный handle сустава: сустав скелета для перетаскивания (или INVALID_JOINT).
	jointHandle_t newJoint;
	// [EN] Local string: name of dragged AF body. / [RU] Локальная строка: имя перетаскиваемого тела AF.
	idStr newBodyName;

	// [EN] Get player's eye/view world position and orientation axes. / [RU] Получить мировую позицию и оси вида/глаз игрока.
	player->GetViewPos( viewPoint, viewAxis );

	// if no entity selected for dragging
	// [EN] Existing comment "if no entity selected for dragging" above translated: only pick a new target when nothing is being dragged. / [RU] Перевод комментария «if no entity selected for dragging» выше: выбирать новую цель только если сейчас ничего не перетаскивается.
    if ( !dragEnt.GetEntity() ) {

		// [EN] Attack/use button pressed this frame starts drag selection. / [RU] Нажатие кнопки атаки/использования в этом кадре начинает выбор цели.
		if ( player->usercmd.buttons & BUTTON_ATTACK ) {

			// [EN] Trace point ray along view forward up to 2048 units against solid/render model/body contents, skipping player. / [RU] Точечный луч по направлению взгляда до 2048 единиц по содержимому solid/render model/body, игнорируя игрока.
			gameLocal.clip.TracePoint( trace, viewPoint, viewPoint + viewAxis[0] * MAX_DRAG_TRACE_DISTANCE, (CONTENTS_SOLID|CONTENTS_RENDERMODEL|CONTENTS_BODY), player );
			// [EN] Hit something before full ray length? / [RU] Попали во что-то раньше конца луча?
			if ( trace.fraction < 1.0f ) {

				// [EN] Candidate entity from global entity array at traced entity number. / [RU] Сущность-кандидат из глобального массива по номеру из трассировки.
				newEnt = gameLocal.entities[ trace.c.entityNum ];
				// [EN] Valid entity at hit location? / [RU] Валидная сущность в точке попадания?
				if ( newEnt ) {

					// [EN] Hit a bound child entity? Convert hit id to master's joint/body and target master. / [RU] Попали в привязанную дочернюю сущность? Перевести id попадания в сустав/тело мастера и выбрать мастера.
					if ( newEnt->GetBindMaster() ) {
						// [EN] Bound to a joint or to a body? / [RU] Привязана к суставу или к телу?
						if ( newEnt->GetBindJoint() ) {
							// [EN] Bound-joint case: trace.c.id encoded as JOINT_HANDLE_TO_CLIPMODEL_ID of master bind joint. / [RU] Случай привязки к суставу: trace.c.id кодируется как JOINT_HANDLE_TO_CLIPMODEL_ID сустава мастера.
							trace.c.id = JOINT_HANDLE_TO_CLIPMODEL_ID( newEnt->GetBindJoint() );
						} else {
							// [EN] Bound-body case: use bind body id as trace.c.id. / [RU] Случай привязки к телу: использовать id тела привязки как trace.c.id.
							trace.c.id = newEnt->GetBindBody();
						}
						// [EN] Switch candidate from bound child to its bind master entity. / [RU] Переключить кандидата с дочерней сущности на её bind master.
						newEnt = newEnt->GetBindMaster();
					}

					// [EN] Is hit entity an active articulated-figure entity? / [RU] Является ли сущность активной артикулированной фигурой (AF)?
					if ( newEnt->IsType( idAFEntity_Base::Type ) && static_cast<idAFEntity_Base *>(newEnt)->IsActiveAF() ) {
						// [EN] Local pointer af: cast candidate to active AF entity base. / [RU] Локальный указатель af: привести кандидата к базе активной AF-сущности.
						idAFEntity_Base *af = static_cast<idAFEntity_Base *>(newEnt);

						// joint being dragged
						// [EN] Existing comment "joint being dragged" above translated: convert trace clipmodel id to joint handle. / [RU] Перевод комментария «joint being dragged» выше: перевести clipmodel id трассировки в handle сустава.
						newJoint = CLIPMODEL_ID_TO_JOINT_HANDLE( trace.c.id );
						// get the body id from the trace model id which might be a joint handle
						// [EN] Existing comment "get the body id from the trace model id which might be a joint handle" above translated: map clipmodel id (possibly joint handle) to AF physics body id. / [RU] Перевод комментария «get the body id from the trace model id which might be a joint handle» выше: перевести clipmodel id (возможно handle сустава) в id тела физики AF.
						trace.c.id = af->BodyForClipModelId( trace.c.id );
						// get the name of the body being dragged
						// [EN] Existing comment "get the name of the body being dragged" above translated: store name of AF body id for debug display. / [RU] Перевод комментария «get the name of the body being dragged» выше: сохранить имя тела AF для отладочной подписи.
						newBodyName = af->GetAFPhysics()->GetBody( trace.c.id )->GetName();

					// [EN] Not an AF entity; ignore worldspawn and accept other entities. / [RU] Не AF-сущность; worldspawn игнорировать, остальные принимать.
					} else if ( !newEnt->IsType( idWorldspawn::Type ) ) {

						// [EN] Negative trace.c.id denotes a joint clipmodel handle? / [RU] Отрицательный trace.c.id означает handle сустава?
						if ( trace.c.id < 0 ) {
							// [EN] Non-AF non-worldspawn entity: negative id means joint handle to drag. / [RU] Не-AF и не worldspawn: отрицательный id означает handle сустава для перетаскивания.
							newJoint = CLIPMODEL_ID_TO_JOINT_HANDLE( trace.c.id );
						} else {
							// [EN] Non-negative id means whole physics body, no skeleton joint. / [RU] Неотрицательный id означает тело целиком, без сустава.
							newJoint = INVALID_JOINT;
						}
						// [EN] Non-AF entity has no articulated body name. / [RU] У не-AF сущности нет имени тела артикулированной фигуры.
						newBodyName = "";

					} else {

						// [EN] Worldspawn: no joint to drag. / [RU] Worldspawn: сустав для перетаскивания отсутствует.
						newJoint = INVALID_JOINT;
						// [EN] Worldspawn cannot be dragged: clear candidate. / [RU] Worldspawn нельзя перетаскивать: очистить кандидата.
						newEnt = NULL;
					}
				}
				// [EN] Have a draggable entity selected by trace? / [RU] Есть сущность, выбранная лучом для перетаскивания?
				if ( newEnt ) {
					// [EN] Store entity being dragged in safe pointer. / [RU] Сохранить перетаскиваемую сущность в безопасном указателе.
					dragEnt = newEnt;
					// [EN] Remember it as selected entity (for show-selection box/actions). / [RU] Запомнить как выбранную сущность (для рамки выделения/действий).
					selected = newEnt;
					// [EN] Store joint handle being dragged (or INVALID_JOINT for whole body). / [RU] Сохранить перетаскиваемый сустав (или INVALID_JOINT для тела).
					joint = newJoint;
					// [EN] Store physics body/part id (possibly clipmodel/joint encoded) being dragged. / [RU] Сохранить id перетаскиваемого тела/части (возможно кодированный clipmodel/сустав).
					id = trace.c.id;
					// [EN] Store AF body name for debug text. / [RU] Сохранить имя тела AF для отладочного текста.
					bodyName = newBodyName;

					// [EN] Cursor entity not allocated yet? / [RU] Сущность-курсор ещё не создана?
					if ( !cursor ) {
						// [EN] Spawn idCursor3D entity on demand and cast to idCursor3D*. / [RU] Создать сущность idCursor3D по необходимости и привести к idCursor3D*.
						cursor = ( idCursor3D * )gameLocal.SpawnEntityType( idCursor3D::Type );
					}

					// [EN] Local pointer phys: physics object of dragged entity. / [RU] Локальный указатель phys: физический объект перетаскиваемой сущности.
					idPhysics *phys = dragEnt.GetEntity()->GetPhysics();
					// [EN] Save hit point in player view local space: (hit - viewPoint) rotated by inverse viewAxis. / [RU] Сохранить точку попадания в локальных координатах вида игрока: (hit - viewPoint), умноженное на транспонированную viewAxis.
					localPlayerPoint = ( trace.c.point - viewPoint ) * viewAxis.Transpose();
					// [EN] Get dragged body/part origin in world space. / [RU] Получить мировой origin перетаскиваемого тела/части.
					origin = phys->GetOrigin( id );
					// [EN] Get dragged body/part world axis. / [RU] Получить мировые оси перетаскиваемого тела/части.
					axis = phys->GetAxis( id );
					// [EN] Save hit point in dragged body local space: (hit - body origin) rotated by inverse body axis. / [RU] Сохранить точку попадания в локальных координатах тела: (hit - origin тела), умноженное на транспонированную axis.
					localEntityPoint = ( trace.c.point - origin ) * axis.Transpose();

					// [EN] Initialize cursor drag force with damping from g_dragDamping cvar. / [RU] Инициализировать силу перетаскивания курсора демпфированием из cvar g_dragDamping.
					cursor->drag.Init( g_dragDamping.GetFloat() );
					// [EN] Attach drag force to dragged physics body id at local grabbed point. / [RU] Привязать силу к физическому телу id в локальной точке захвата.
					cursor->drag.SetPhysics( phys, id, localEntityPoint );
					// [EN] Make cursor entity visible (enables updates/drawing for it). / [RU] Сделать сущность-курсор видимой (включает обновление/отрисовку).
					cursor->Show();

					// [EN] Only AF, rigid body or monster physics needs cursor TH_THINK to evaluate drag force per frame. / [RU] Только для физики AF, твёрдого тела или монстра курсору нужен TH_THINK для расчёта силы каждый кадр.
					if ( phys->IsType( idPhysics_AF::Type ) ||
							phys->IsType( idPhysics_RigidBody::Type ) ||
								phys->IsType( idPhysics_Monster::Type ) ) {
						// [EN] Activate cursor thinking while dragging dynamic physics bodies. / [RU] Активировать обновление курсора при перетаскивании динамической физики.
						cursor->BecomeActive( TH_THINK );
					}
				}
			}
		}
	}

	// if there is an entity selected for dragging
	// [EN] Existing comment "if there is an entity selected for dragging" above translated: resolve safe pointer to currently dragged entity. / [RU] Перевод комментария «if there is an entity selected for dragging» выше: получить безопасный указатель текущей перетаскиваемой сущности.
	idEntity *drag = dragEnt.GetEntity();
	// [EN] Something is currently dragged? / [RU] Сейчас что-то перетаскивается?
	if ( drag ) {

		// [EN] Attack button released (no longer held)? / [RU] Кнопка атаки отпущена (больше не зажата)?
		if ( !( player->usercmd.buttons & BUTTON_ATTACK ) ) {
			// [EN] End drag on button release. / [RU] Прекратить перетаскивание при отпускании кнопки.
			StopDrag();
			// [EN] Skip rest of drag update this frame. / [RU] Пропустить остальную обработку перетаскивания в этом кадре.
			return;
		}

		// [EN] Place cursor at viewPoint + stored localPlayerPoint offset in current view orientation. / [RU] Поставить курсор в viewPoint + сохранённое localPlayerPoint в текущей ориентации вида.
		cursor->SetOrigin( viewPoint + localPlayerPoint * viewAxis );
		// [EN] Align cursor axes with player view axes. / [RU] Выровнять оси курсора по осям вида игрока.
		cursor->SetAxis( viewAxis );

		// [EN] Update drag force target position to cursor's current physics origin. / [RU] Обновить целевую позицию силы перетаскивания по текущему origin физики курсора.
		cursor->drag.SetDragPosition( cursor->GetPhysics()->GetOrigin() );

		// [EN] Local pointer: dragged entity's render entity data (origin/axis/bounds). / [RU] Локальный указатель: данные рендера перетаскиваемой сущности (origin/axis/bounds).
		renderEntity_t *renderEntity = drag->GetRenderEntity();
		// [EN] Local pointer: dragged entity's animator (skeleton sampling). / [RU] Локальный указатель: аниматор перетаскиваемой сущности (выборка скелета).
		idAnimator *dragAnimator = drag->GetAnimator();

		// [EN] Dragging a specific skeleton joint with valid render entity and animator? / [RU] Перетаскивается конкретный сустав скелета при наличии render entity и аниматора?
		if ( joint != INVALID_JOINT && renderEntity && dragAnimator ) {
			// [EN] Get joint local/model transform from animator into cursor->draggedPosition and temp axis. / [RU] Получить локальный/модельный трансформ сустава из аниматора в cursor->draggedPosition и временную axis.
			dragAnimator->GetJointTransform( joint, gameLocal.time, cursor->draggedPosition, axis );
			// [EN] Convert joint position to world: renderEntity origin + local joint * renderEntity axis. / [RU] Перевести позицию сустава в мир: origin renderEntity + локальный сустав * ось renderEntity.
			cursor->draggedPosition = renderEntity->origin + cursor->draggedPosition * renderEntity->axis;
			// [EN] Draw debug text at cursor: entity name, classname, joint name, body name (multi-line va string). / [RU] Нарисовать отладочный текст у курсора: имя сущности, класс, имя сустава, имя тела (многострочная va-строка).
			gameRenderWorld->DrawText( va( "%s\n%s\n%s, %s", drag->GetName(), drag->GetType()->classname, dragAnimator->GetJointName( joint ), bodyName.c_str() ), cursor->GetPhysics()->GetOrigin(), 0.1f, colorWhite, viewAxis, 1 );
		} else {
			// [EN] Whole-body drag: target point for red arrow is cursor physics origin. / [RU] Перетаскивание тела целиком: целевая точка красной стрелки — origin физики курсора.
			cursor->draggedPosition = cursor->GetPhysics()->GetOrigin();
			// [EN] Draw debug text at cursor: entity name, classname, body name. / [RU] Нарисовать отладочный текст у курсора: имя сущности, класс, имя тела.
			gameRenderWorld->DrawText( va( "%s\n%s\n%s", drag->GetName(), drag->GetType()->classname, bodyName.c_str() ), cursor->GetPhysics()->GetOrigin(), 0.1f, colorWhite, viewAxis, 1 );
		}
	}

	// if there is a selected entity
	// [EN] Existing comment "if there is a selected entity" above translated: optionally draw bounds of remembered selected entity when g_dragShowSelection true. / [RU] Перевод комментария «if there is a selected entity» выше: при g_dragShowSelection рисовать рамку запомненной выбранной сущности.
	if ( selected.GetEntity() && g_dragShowSelection.GetBool() ) {
		// draw the bbox of the selected entity
		// [EN] Existing comment "draw the bbox of the selected entity" above translated: get selected entity's render bounds data. / [RU] Перевод комментария «draw the bbox of the selected entity» выше: получить данные границ выбранной сущности.
		renderEntity_t *renderEntity = selected.GetEntity()->GetRenderEntity();
		// [EN] Render entity data exists? / [RU] Данные рендера существуют?
		if ( renderEntity ) {
			// [EN] Draw yellow debug box for bounds transformed by renderEntity origin/axis. / [RU] Нарисовать жёлтый отладочный бокс по границам, преобразованным origin/axis сущности.
			gameRenderWorld->DebugBox( colorYellow, idBox( renderEntity->bounds, renderEntity->origin, renderEntity->axis ) );
		}
	}
}

/*
==============
idDragEntity::SetSelected
==============
*/
/*
==============
[EN] idDragEntity::SetSelected: stores a safe pointer to the given entity as
     the current selected entity (for show-selection box and Bind/Unbind/
     Delete actions) and stops any active drag. Pass NULL to clear selection.
     Developer editing helper; affects only drag/selection state.
[RU] idDragEntity::SetSelected: сохраняет безопасный указатель на сущность как
     текущую выбранную (для рамки выделения и действий Bind/Unbind/Delete) и
     останавливает активное перетаскивание. Передайте NULL для очистки выбора.
     Помощник редактирования; влияет только на состояние перетаскивания/выбора.
@param ent [EN] Entity to select or NULL / [RU] Выбираемая сущность или NULL
==============
*/
void idDragEntity::SetSelected( idEntity *ent ) {
	// [EN] Remember selected entity in safe pointer. / [RU] Запомнить выбранную сущность в безопасном указателе.
	selected = ent;
	// [EN] Stop any current drag operation. / [RU] Остановить текущее перетаскивание.
	StopDrag();
}

/*
==============
idDragEntity::DeleteSelected
==============
*/
/*
==============
[EN] idDragEntity::DeleteSelected: deletes the selected entity directly via
     `delete selected.GetEntity()` (original implementation; note header
     comment suggested EV_Remove posting, but actual code calls delete
     directly, which invokes entity destructor and cancels its events), clears
     selected pointer and stops drag. Developer edit action: removes that
     entity from the game world; only runs when explicitly invoked by editing
     controls/editor.
[RU] idDragEntity::DeleteSelected: удаляет выбранную сущность напрямую через
     `delete selected.GetEntity()` (оригинальная реализация; комментарий в
     заголовке говорил об отправке EV_Remove, но реальный код вызывает delete
     напрямую, запуская деструктор сущности и отмену её событий), очищает
     указатель selected и останавливает перетаскивание. Действие редактирования:
     удаляет сущность из игрового мира; выполняется только при явном вызове из
     элементов управления редактированием/редактора.
==============
*/
void idDragEntity::DeleteSelected( void ) {
	// [EN] Delete selected entity if alive (safe idEntityPtr resolves current pointer or NULL). / [RU] Удалить выбранную сущность, если жива (idEntityPtr даёт актуальный указатель или NULL).
	delete selected.GetEntity();
	// [EN] Clear selected pointer. / [RU] Очистить указатель выбранной сущности.
	selected = NULL;
	// [EN] Stop dragging (deactivates cursor). / [RU] Остановить перетаскивание (отключить курсор).
	StopDrag();
}

/*
==============
idDragEntity::BindSelected
==============
*/
/*
==============
[EN] idDragEntity::BindSelected: adds a bind constraint binding the body of
     the currently dragged articulated figure (dragEnt cast to idAFEntity_Base)
     to the joint currently being dragged, then binds the AF to worldspawn.
     Only proceeds if dragEnt is an active idAFEntity_Base. Reads all existing
     "bindConstraint " spawnargs to find highest bindN number and to delete an
     old constraint referencing the same dragged body name (parses first two
     tokens type and bodyName via idLexer). Creates key
     "bindConstraint bind<largestNum>" with value "ballAndSocket <bodyName>
     <jointName>", sets spawnargs "bind"="worldspawn", calls
     af->Bind(gameLocal.world, true). Developer binding action; alters physics
     constraints of that AF entity in the live game/editor.
[RU] idDragEntity::BindSelected: добавляет ограничение привязки, связывая тело
     текущей перетаскиваемой артикулированной фигуры (dragEnt как
     idAFEntity_Base) с перетаскиваемым суставом, затем привязывает AF к
     worldspawn. Работает только если dragEnt — активная idAFEntity_Base.
     Читает существующие spawnargs "bindConstraint ", чтобы найти наибольший
     номер bindN и удалить старое ограничение для того же имени тела
     (разбирает первые два токена типа и bodyName через idLexer). Создаёт ключ
     "bindConstraint bind<largestNum>" со значением "ballAndSocket <bodyName>
     <jointName>", ставит spawnargs "bind"="worldspawn", вызывает
     af->Bind(gameLocal.world, true). Действие привязки редактора; меняет
     физические ограничения этой AF-сущности в текущей игре/редакторе.
==============
*/
void idDragEntity::BindSelected( void ) {
	// [EN] Local ints: parsed bind constraint number and next free largestNum. / [RU] Локальные int: разобранный номер ограничения и следующий свободный largestNum.
	int num, largestNum;
	// [EN] Local lexer: parses bind constraint value tokens. / [RU] Локальный лексер: разбирает токены значения ограничения привязки.
	idLexer lexer;
	// [EN] Local tokens: constraint type and body name from value string. / [RU] Локальные токены: тип ограничения и имя тела из строки значения.
	idToken type, bodyName;
	// [EN] Local strings: spawnarg key/value and dragged body name to bind. / [RU] Локальные строки: ключ/значение spawnarg и имя перетаскиваемого тела.
	idStr key, value, bindBodyName;
	// [EN] Local pointer: iterator over bindConstraint spawnargs. / [RU] Локальный указатель: итератор по spawnargs bindConstraint.
	const idKeyValue *kv;
	// [EN] Local pointer: dragged entity cast to articulated-figure base. / [RU] Локальный указатель: перетаскиваемая сущность как база AF.
	idAFEntity_Base *af;

	// [EN] Cast dragged safe entity pointer to idAFEntity_Base*. / [RU] Привести указатель перетаскиваемой сущности к idAFEntity_Base*.
	af = static_cast<idAFEntity_Base *>(dragEnt.GetEntity());

	// [EN] Require non-NULL, actually an AF base type, and active articulated figure; otherwise abort. / [RU] Требовать non-NULL, тип AF и активную артикулированную фигуру; иначе выйти.
	if ( !af || !af->IsType( idAFEntity_Base::Type ) || !af->IsActiveAF() ) {
		// [EN] Nothing to bind: return. / [RU] Привязывать нечего: выйти.
		return;
	}

	// [EN] Get name of physics body `id` being dragged from AF physics. / [RU] Получить имя физического тела `id` из физики AF.
	bindBodyName = af->GetAFPhysics()->GetBody( id )->GetName();
	// [EN] Start searching free bindN number at 1. / [RU] Начать поиск свободного номера bindN с 1.
	largestNum = 1;

	// parse all the bind constraints
	// [EN] Existing comment "parse all the bind constraints" above translated: iterate spawnargs with prefix "bindConstraint ". / [RU] Перевод комментария «parse all the bind constraints» выше: перебрать spawnargs с префиксом "bindConstraint ".
	kv = af->spawnArgs.MatchPrefix( "bindConstraint ", NULL );
	// [EN] Loop over every existing bind constraint. / [RU] Цикл по всем существующим ограничениям привязки.
	while ( kv ) {
		// [EN] Full spawnarg key (e.g. "bindConstraint bind2"). / [RU] Полный ключ spawnarg (например, "bindConstraint bind2").
		key = kv->GetKey();
		// [EN] Strip prefix leaves "bindN". / [RU] Убрать префикс, останется "bindN".
		key.Strip( "bindConstraint " );
		// [EN] Parse integer N from "bindN"; success means valid constraint key. / [RU] Разобрать N из "bindN"; успех означает корректный ключ ограничения.
		if ( sscanf( key, "bind%d", &num ) ) {
			// [EN] Track next free index after highest existing N. / [RU] Отслеживать следующий свободный индекс после максимального N.
			if ( num >= largestNum ) {
				// [EN] largestNum = N + 1 so new key avoids collision. / [RU] largestNum = N + 1, чтобы новый ключ не конфликтовал.
				largestNum = num + 1;
			}
		}

		// [EN] Load constraint value string into lexer with key as source name for errors. / [RU] Загрузить строку значения ограничения в лексер с ключом как именем источника.
		lexer.LoadMemory( kv->GetValue(), kv->GetValue().Length(), kv->GetKey() );
		// [EN] Read first token (constraint type, e.g. ballAndSocket). / [RU] Прочитать первый токен (тип ограничения, например ballAndSocket).
		lexer.ReadToken( &type );
		// [EN] Read second token (bound body name). / [RU] Прочитать второй токен (имя привязанного тела).
		lexer.ReadToken( &bodyName );
		// [EN] Free lexer source memory after parsing. / [RU] Освободить память источника лексера после разбора.
		lexer.FreeSource();

		// if there already exists a bind constraint for this body
		// [EN] Existing comment "if there already exists a bind constraint for this body" above translated: case-insensitive compare old bodyName with dragged body name. / [RU] Перевод комментария «if there already exists a bind constraint for this body» выше: сравнить старое имя тела с перетаскиваемым без учёта регистра.
		if ( bodyName.Icmp( bindBodyName ) == 0 ) {
			// delete the bind constraint
			// [EN] Existing comment "delete the bind constraint" above translated: remove old constraint spawnarg for this body. / [RU] Перевод комментария «delete the bind constraint» выше: удалить старый spawnarg ограничения этого тела.
			af->spawnArgs.Delete( kv->GetKey() );
			// [EN] Stop iteration after deleting current key (old kv invalid). / [RU] Остановить перебор после удаления текущего ключа (старый kv недействителен).
			kv = NULL;
		}

		// [EN] Advance to next bindConstraint spawnarg (with kv NULL starts from beginning due deletion). / [RU] Перейти к следующему spawnarg bindConstraint (при kv NULL начинает с начала из-за удаления).
		kv = af->spawnArgs.MatchPrefix( "bindConstraint ", kv );
	}

	// [EN] Format new constraint key "bindConstraint bind<largestNum>". / [RU] Сформировать новый ключ "bindConstraint bind<largestNum>".
	sprintf( key, "bindConstraint bind%d", largestNum );
	// [EN] Format constraint value "ballAndSocket <dragged body name> <dragged joint name>". / [RU] Сформировать значение "ballAndSocket <имя тела> <имя сустава>".
	sprintf( value, "ballAndSocket %s %s", bindBodyName.c_str(), af->GetAnimator()->GetJointName( joint ) );

	// [EN] Add new bindConstraint spawnarg to AF entity. / [RU] Добавить новый spawnarg bindConstraint в AF-сущность.
	af->spawnArgs.Set( key, value );
	// [EN] Mark entity as bound to worldspawn for binding system. / [RU] Пометить сущность привязанной к worldspawn для системы привязки.
	af->spawnArgs.Set( "bind", "worldspawn" );
	// [EN] Bind AF to world with constraints applied (true = apply constraints/bind). / [RU] Привязать AF к миру с ограничениями (true = применить привязку/ограничения).
	af->Bind( gameLocal.world, true );
}

/*
==============
idDragEntity::UnbindSelected
==============
*/
/*
==============
[EN] idDragEntity::UnbindSelected: unbinds the selected entity if it is an
     active idAFEntity_Base: calls af->Unbind(), removes every "bindConstraint "
     spawnarg in a loop, then deletes "bind", "bindToJoint" and "bindToBody"
     spawnargs. Note: uses `selected` entity while BindSelected uses dragged
     entity. Developer edit action altering physics/binding of that AF; only
     when editing tools invoke it.
[RU] idDragEntity::UnbindSelected: отвязывает выбранную сущность, если это
     активная idAFEntity_Base: вызывает af->Unbind(), в цикле удаляет все
     spawnargs "bindConstraint ", затем удаляет spawnargs "bind",
     "bindToJoint", "bindToBody". Примечание: использует `selected`, тогда как
     BindSelected работает с перетаскиваемой сущностью. Действие редактирования,
     меняющее физику/привязку этой AF; только при вызове инструментами правки.
==============
*/
void idDragEntity::UnbindSelected( void ) {
	// [EN] Local pointer: iterator over bindConstraint spawnargs. / [RU] Локальный указатель: итератор по spawnargs bindConstraint.
	const idKeyValue *kv;
	// [EN] Local pointer: selected entity cast to AF base. / [RU] Локальный указатель: выбранная сущность как база AF.
	idAFEntity_Base *af;

	// [EN] Cast selected safe entity pointer to idAFEntity_Base*. / [RU] Привести указатель выбранной сущности к idAFEntity_Base*.
	af = static_cast<idAFEntity_Base *>(selected.GetEntity());

	// [EN] Require non-NULL active AF base; otherwise abort. / [RU] Требовать non-NULL активную AF; иначе выйти.
	if ( !af || !af->IsType( idAFEntity_Base::Type ) || !af->IsActiveAF() ) {
		// [EN] Nothing to unbind: return. / [RU] Отвязывать нечего: выйти.
		return;
	}

	// unbind the selected entity
	// [EN] Existing comment "unbind the selected entity" above translated: detach AF physics binding/constraints. / [RU] Перевод комментария «unbind the selected entity» выше: отсоединить физическую привязку/ограничения AF.
	af->Unbind();

	// delete all the bind constraints
	// [EN] Existing comment "delete all the bind constraints" above translated: start iterating bindConstraint spawnargs on selected entity. / [RU] Перевод комментария «delete all the bind constraints» выше: начать перебор spawnargs bindConstraint выбранной сущности.
	kv = selected.GetEntity()->spawnArgs.MatchPrefix( "bindConstraint ", NULL );
	// [EN] Loop while a bindConstraint spawnarg remains. / [RU] Цикл пока остаётся spawnarg bindConstraint.
	while ( kv ) {
		// [EN] Delete current bindConstraint key. / [RU] Удалить текущий ключ bindConstraint.
		selected.GetEntity()->spawnArgs.Delete( kv->GetKey() );
		// [EN] Restart matching from beginning because deletion invalidated kv. / [RU] Начать поиск заново с начала, т.к. удаление сделало kv недействительным.
		kv = selected.GetEntity()->spawnArgs.MatchPrefix( "bindConstraint ", NULL );
	}

	// delete any bind information
	// [EN] Existing comment "delete any bind information" above translated: remove generic bind spawnarg. / [RU] Перевод комментария «delete any bind information» выше: удалить общий spawnarg bind.
	af->spawnArgs.Delete( "bind" );
	// [EN] Remove bindToJoint spawnarg. / [RU] Удалить spawnarg bindToJoint.
	af->spawnArgs.Delete( "bindToJoint" );
	// [EN] Remove bindToBody spawnarg. / [RU] Удалить spawnarg bindToBody.
	af->spawnArgs.Delete( "bindToBody" );
}


/*
===============================================================================

	Handles ingame entity editing.

===============================================================================
*/

/*
==============
idEditEntities::idEditEntities
==============
*/
/*
==============
[EN] Existing section description above translated: "Handles ingame entity
     editing." idEditEntities::idEditEntities: constructor; clears selectable
     class list and sets selection throttle timestamp to 0. Developer
     entity-inspection
     helper used with g_editEntityMode; affects only editor selection/debug
     overlay.
[RU] Перевод описания секции выше: «Обрабатывает редактирование сущностей в
     игре». idEditEntities::idEditEntities: конструктор; очищает список
     выбираемых классов и ставит метку ограничения выбора в 0. Помощник
     просмотра сущностей разработчиком при g_editEntityMode; влияет только на
     выбор в редакторе/отладочный оверлей.
==============
*/
idEditEntities::idEditEntities( void ) {
	// [EN] Start with no selectable entity classes until DisplayEntities rebuilds list. / [RU] Начать без выбираемых классов, пока DisplayEntities не перестроит список.
	selectableEntityClasses.Clear();
	// [EN] Reset selection throttle time to 0 (allowed immediately). / [RU] Сбросить время ограничения выбора в 0 (разрешено сразу).
	nextSelectTime = 0;
}

/*
=============
idEditEntities::SelectEntity
=============
*/
/*
=============
[EN] idEditEntities::SelectEntity: picks an entity under the player's aim in
     edit mode. Returns false if g_editEntityMode is 0 or no selectable classes
     registered. Throttled: if gameLocal.time < nextSelectTime returns true
     without tracing (original behavior may claim selection while throttled);
     otherwise sets nextSelectTime=time+300 ms, builds ray end=origin+dir*4096,
     loops selectable classes calling FindTraceEntity(origin,end,typeInfo,skip)
     and stops at first hit. If hit entity found: clears old selected list; if
     EntityIsSelectable(ent) adds it to selection, prints entity number/class/
     name to console, opens ent->ShowEditingDialog() and returns true. Else
     returns false. Developer edit utility; changes selection state/opens
     dialog only, no normal gameplay.
[RU] idEditEntities::SelectEntity: выбирает сущность под прицелом игрока в
     режиме редактирования. Возвращает false, если g_editEntityMode == 0 или
     список выбираемых классов пуст. Ограничение частоты: если
     gameLocal.time < nextSelectTime, возвращает true без трассировки
     (оригинал может сообщать об успехе при пропуске); иначе ставит
     nextSelectTime=time+300 мс, строит конец луча origin+dir*4096, перебирает
     классы через FindTraceEntity(origin,end,typeInfo,skip) до первого
     попадания. Если сущность найдена: очищает старый список выбранных; если
     EntityIsSelectable(ent) добавляет её в выбор, печатает номер/класс/имя в
     консоль, вызывает ent->ShowEditingDialog() и возвращает true. Иначе false.
     Инструмент редактирования; меняет только выбор/открывает диалог, не
     обычный геймплей.
@param origin [EN] Ray origin (world units) / [RU] Начало луча (мировые единицы)
@param dir [EN] Ray direction (normalized by caller) / [RU] Направление луча (нормализует вызывающий)
@param skip [EN] Entity to ignore in trace (usually player) / [RU] Игнорируемая сущность (обычно игрок)
@return [EN] true if selection handled/found (see throttle note), false otherwise / [RU] true если выбор обработан/найден (см. примечание), иначе false
=============
*/
bool idEditEntities::SelectEntity( const idVec3 &origin, const idVec3 &dir, const idEntity *skip ) {
	// [EN] Local vector: far end of selection ray (origin + dir*4096). / [RU] Локальный вектор: дальний конец луча выбора (origin + dir*4096).
	idVec3		end;
	// [EN] Local pointer: traced entity candidate. / [RU] Локальный указатель: найденная трассировкой сущность.
	idEntity	*ent;

	// [EN] Edit mode disabled or no selectable classes configured? / [RU] Режим правки выключен или выбираемые классы не заданы?
	if ( !g_editEntityMode.GetInteger() || selectableEntityClasses.Num() == 0 ) {
		// [EN] Nothing to select: return false. / [RU] Выбирать нечего: вернуть false.
		return false;
	}

	// [EN] Selection throttled (within 300 ms of last pick)? / [RU] Выбор ограничен по частоте (в пределах 300 мс с прошлого)?
	if ( gameLocal.time < nextSelectTime ) {
		// [EN] Throttle active: return true without tracing (original quirk; callers see success). / [RU] Ограничение активно: вернуть true без трассировки (особенность оригинала; вызывающий видит успех).
		return true;
	}
	// [EN] Next allowed selection attempt is 300 ms later. / [RU] Следующая разрешённая попытка через 300 мс.
	nextSelectTime = gameLocal.time + 300;

	// [EN] Ray end point 4096 units along dir. / [RU] Конец луча на 4096 единиц по dir.
	end = origin + dir * 4096.0f;

	// [EN] No hit entity yet. / [RU] Попавшей сущности пока нет.
	ent = NULL;
	// [EN] Try each registered selectable class in order. / [RU] Пробовать каждый зарегистрированный выбираемый класс по порядку.
	for ( int i = 0; i < selectableEntityClasses.Num(); i++ ) {
		// [EN] Trace ray for an entity whose runtime class matches this selectable type, skipping skip entity. / [RU] Трассировать луч для сущности класса этого типа, игнорируя skip.
		ent = gameLocal.FindTraceEntity( origin, end, *selectableEntityClasses[i].typeInfo, skip );
		// [EN] Found matching entity: stop checking remaining classes. / [RU] Нашли подходящую сущность: прекратить перебор классов.
		if ( ent ) {
			// [EN] Break class loop. / [RU] Выйти из цикла классов.
			break;
		}
	}
	// [EN] Did ray hit a candidate entity? / [RU] Луч нашёл сущность-кандидата?
	if ( ent ) {
		// [EN] Clear previous selection (flags and selectedEntities list). / [RU] Очистить прежний выбор (флаги и список selectedEntities).
		ClearSelectedEntities();
		// [EN] Is hit entity actually among selectable classes? / [RU] Действительно ли найденная сущность входит в выбираемые классы?
		if ( EntityIsSelectable( ent ) ) {
			// [EN] Mark and add entity to selected list. / [RU] Пометить и добавить сущность в список выбранных.
			AddSelectedEntity( ent );
			// [EN] Print entity number, classname and target name to console. / [RU] Вывести номер сущности, класс и имя в консоль.
			gameLocal.Printf( "entity #%d: %s '%s'\n", ent->entityNumber, ent->GetClassname(), ent->name.c_str() );
			// [EN] Open the entity's editing dialog in game. / [RU] Открыть диалог редактирования сущности в игре.
			ent->ShowEditingDialog();
			// [EN] Report successful selection. / [RU] Сообщить об успешном выборе.
			return true;
		}
	}
	// [EN] No selectable entity found/selected: return false. / [RU] Выбираемая сущность не найдена/не выбрана: вернуть false.
	return false;
}

/*
=============
idEditEntities::AddSelectedEntity
=============
*/
/*
=============
[EN] idEditEntities::AddSelectedEntity: marks ent->fl.selected=true and appends
     ent to selectedEntities list only if not already present
     (AddUnique). Developer selection bookkeeping; affects debug bounding box
     color and editor actions on selected entities, not normal gameplay.
[RU] idEditEntities::AddSelectedEntity: ставит ent->fl.selected=true и добавляет
     сущность в selectedEntities, только если её там нет (AddUnique). Учёт
     выбора для редактора; влияет на цвет отладочной рамки и действия
     редактора над выбранными сущностями, не на обычный геймплей.
@param ent [EN] Entity to mark/add as selected / [RU] Сущность для отметки/добавления в выбранные
=============
*/
void idEditEntities::AddSelectedEntity(idEntity *ent) {
	// [EN] Set entity's selected debug flag true. / [RU] Установить флаг выбора сущности true.
	ent->fl.selected = true;
	// [EN] Add entity pointer to selected list if absent. / [RU] Добавить указатель в список выбранных, если его там нет.
	selectedEntities.AddUnique(ent);
}

/*
==============
idEditEntities::RemoveSelectedEntity
==============
*/
/*
==============
[EN] idEditEntities::RemoveSelectedEntity: removes ent pointer from
     selectedEntities if present; does not clear ent->fl.selected flag itself.
     Developer selection list bookkeeping.
[RU] idEditEntities::RemoveSelectedEntity: удаляет указатель ent из
     selectedEntities, если он есть; флаг ent->fl.selected сам не сбрасывает.
     Учёт списка выбора редактора.
@param ent [EN] Entity pointer to remove from selection list / [RU] Указатель сущности для удаления из списка выбранных
==============
*/
void idEditEntities::RemoveSelectedEntity( idEntity *ent ) {
	// [EN] Is entity pointer currently in selected list? / [RU] Есть ли указатель сущности в списке выбранных?
    if ( selectedEntities.Find( ent ) ) {
		// [EN] Remove it from selected list (flag remains set in original). / [RU] Удалить из списка (флаг в оригинале остаётся установлен).
		selectedEntities.Remove( ent );
	}
}

/*
=============
idEditEntities::ClearSelectedEntities
=============
*/
/*
=============
[EN] idEditEntities::ClearSelectedEntities: resets fl.selected=false for every
     entity currently in selectedEntities, then clears the list. Developer
     selection reset used before selecting new entity/editing actions.
[RU] idEditEntities::ClearSelectedEntities: сбрасывает fl.selected=false у
     каждой сущности из selectedEntities, затем очищает список. Сброс выбора
     редактора перед выбором новой сущности/действиями правки.
=============
*/
void idEditEntities::ClearSelectedEntities() {
	// [EN] Local loop index i and cached selected count. / [RU] Локальный индекс i и сохранённое число выбранных.
	int i, count;

	// [EN] Cache number of selected entities before clearing. / [RU] Запомнить число выбранных до очистки.
	count = selectedEntities.Num();
	// [EN] Loop over all remembered selected entities. / [RU] Цикл по всем запомненным выбранным сущностям.
	for ( i = 0; i < count; i++ ) {
		// [EN] Clear selected flag on entity i. / [RU] Сбросить флаг выбора у сущности i.
		selectedEntities[i]->fl.selected = false;
	}
	// [EN] Empty selected entity list. / [RU] Очистить список выбранных сущностей.
	selectedEntities.Clear();
}


/*
=============
idEditEntities::EntityIsSelectable
=============
*/
/*
=============
[EN] idEditEntities::EntityIsSelectable: checks whether ent's runtime type
     equals one of selectableEntityClasses typeInfo entries (order matters).
     If matched: optionally writes that class's textKey into *text (spawnarg
     key to display); optionally writes debug color into *color: red if
     ent->fl.selected, else by class index i: 1=yellow, 2=blue, default=green.
     Returns true on match, false otherwise. Developer selection/filter helper;
     no gameplay logic.
[RU] idEditEntities::EntityIsSelectable: проверяет, совпадает ли тип ent с одним
     из typeInfo в selectableEntityClasses (порядок важен). При совпадении:
     при наличии text записывает textKey класса в *text (ключ spawnarg для
     показа); при наличии color пишет цвет отладки: красный если
     ent->fl.selected, иначе по индексу i: 1=жёлтый, 2=синий, иначе зелёный.
     Возвращает true при совпадении, иначе false. Помощник выбора/фильтра
     редактора; игровой логики не меняет.
@param ent [EN] Entity to test / [RU] Проверяемая сущность
@param color [EN] Optional out color pointer / [RU] Необязательный выходной цвет
@param text [EN] Optional out textKey pointer / [RU] Необязательный выходной textKey
@return [EN] true if type is selectable / [RU] true если тип выбираем
=============
*/
bool idEditEntities::EntityIsSelectable( idEntity *ent, idVec4 *color, idStr *text ) {
	// [EN] Iterate configured selectable classes in order. / [RU] Перебрать настроенные выбираемые классы по порядку.
	for ( int i = 0; i < selectableEntityClasses.Num(); i++ ) {
		// [EN] Does entity runtime type match this selectable class descriptor? / [RU] Совпадает ли тип сущности с дескриптором класса?
		if ( ent->GetType() == selectableEntityClasses[i].typeInfo ) {
			// [EN] Caller wants textKey string? / [RU] Нужна ли строка textKey?
			if ( text ) {
				// [EN] Return this class's spawnarg key for display. / [RU] Вернуть ключ spawnarg этого класса для отображения.
				*text = selectableEntityClasses[i].textKey;
			}
			// [EN] Caller wants debug color? / [RU] Нужен ли отладочный цвет?
			if ( color ) {
				// [EN] Entity is selected? / [RU] Сущность выбрана?
				if ( ent->fl.selected ) {
					// [EN] Selected entities drawn red. / [RU] Выбранные сущности рисуются красным.
					*color = colorRed;
				// [EN] Unselected: color depends on selectable class index. / [RU] Не выбрана: цвет зависит от индекса класса.
				} else {
					// [EN] Switch on selectable class index for debug color. / [RU] Выбор цвета по индексу класса.
					switch( i ) {
					// [EN] Second selectable class (index 1): yellow. / [RU] Второй выбираемый класс (индекс 1): жёлтый.
					case 1 :
						// [EN] Set color yellow. / [RU] Задать жёлтый цвет.
						*color = colorYellow;
						// [EN] Stop color switch. / [RU] Выйти из switch цвета.
						break;
					// [EN] Third selectable class (index 2): blue. / [RU] Третий выбираемый класс (индекс 2): синий.
					case 2 :
						// [EN] Set color blue. / [RU] Задать синий цвет.
						*color = colorBlue;
						// [EN] Stop color switch. / [RU] Выйти из switch цвета.
						break;
					// [EN] All other class indices (0, 3+): green. / [RU] Остальные индексы (0, 3+): зелёный.
					default:
						// [EN] Set color green. / [RU] Задать зелёный цвет.
						*color = colorGreen;
					}
				}
			}
			// [EN] Matching type found: entity is selectable. / [RU] Подходящий тип найден: сущность выбираема.
			return true;
		}
	}
	// [EN] No selectable class matched. / [RU] Ни один выбираемый класс не совпал.
	return false;
}

/*
=============
idEditEntities::DisplayEntities
=============
*/
/*
=============
[EN] idEditEntities::DisplayEntities: rebuilds selectableEntityClasses from
     cvar g_editEntityMode and draws debug overlays for matching entities near
     the local player. Mode mapping: 1=idLight ("texture"); 2=idSound
     ("s_shader")+idLight; 3=idAFEntity_Base ("articulatedFigure");
     4=idFuncEmitter ("model"); 5=idAI ("name"); 6=idEntity ("name");
     7=idEntity ("model"); default returns (debug drawing off). Bounds around
     local player physics origin: viewBounds expanded 512, viewTextBounds 128;
     axis = player viewAngles.ToMat3(). Iterates spawnedEntities linked list:
     resets textKey/color, skips non-selectable; skips inactive AF entities;
     for Sound/selected or FuncEmitter/selected sets drawArrows; for Sound
     resolves idSoundShader via declManager->FindSound(spawnArgs key) and paints
     magenta if shader has default sound or DS_DEFAULTED state; skips entities
     outside viewBounds; draws DebugBounds of origin expanded 8; when drawArrows
     draws 6 colored axis arrows/labels (x+/x- white? white, y+/y- green,
     z+/z- blue, length 20, text 0.15) and when textKey nonempty draws its
     spawnarg value above entity (origin+12z, scale 0.25) inside
     viewTextBounds. Developer overlay only; renders debug geometry/text, no
     gameplay simulation changes.
[RU] idEditEntities::DisplayEntities: перестраивает selectableEntityClasses по
     cvar g_editEntityMode и рисует отладочные элементы для подходящих сущностей
     рядом с локальным игроком. Режимы: 1=idLight ("texture"); 2=idSound
     ("s_shader")+idLight; 3=idAFEntity_Base ("articulatedFigure");
     4=idFuncEmitter ("model"); 5=idAI ("name"); 6=idEntity ("name");
     7=idEntity ("model"); default — выход (отладка выключена). Границы вокруг
     origin физики игрока: viewBounds расширен на 512, viewTextBounds на 128;
     axis = viewAngles.ToMat3() игрока. Перебирает связный список
     spawnedEntities: сбрасывает textKey/цвет, пропускает невыбираемые;
     пропускает неактивные AF; для Sound/выбранных или FuncEmitter/выбранных
     включает drawArrows; для Sound находит idSoundShader через
     declManager->FindSound(spawnArgs textKey) и красит magenta при
     HasDefaultSound() или DS_DEFAULTED; пропускает сущности вне viewBounds;
     рисует DebugBounds от origin с Expand(8); при drawArrows рисует 6 цветных
     стрелок осей/подписей (x+/x- белые, y+/y- зелёные, z+/z- синие, длина 20,
     текст 0.15); если textKey непустой — значение spawnarg над сущностью
     (origin+12z, масштаб 0.25) в пределах viewTextBounds. Только оверлей
     разработчика; меняет отладочную графику/текст, симуляцию игры не трогает.
=============
*/
void idEditEntities::DisplayEntities( void ) {
	// [EN] Local pointer: iterated spawned entity. / [RU] Локальный указатель: перебираемая сущность.
	idEntity *ent;

	// [EN] No local player means GUI/editor not in game: return without drawing. / [RU] Нет локального игрока (не в игре): выйти без отрисовки.
	if ( !gameLocal.GetLocalPlayer() ) {
		// [EN] Abort display. / [RU] Прекратить отображение.
		return;
	}

	// [EN] Rebuild selectable classes list from current edit mode. / [RU] Перестроить список выбираемых классов по текущему режиму.
	selectableEntityClasses.Clear();
	// [EN] Local descriptor for one selectable class entry (typeInfo+textKey). / [RU] Локальный дескриптор записи класса (typeInfo+textKey).
	selectedTypeInfo_t sit;

	// [EN] Branch on g_editEntityMode cvar integer. / [RU] Ветвление по целому cvar g_editEntityMode.
	switch( g_editEntityMode.GetInteger() ) {
		// [EN] Mode 1: lights only. / [RU] Режим 1: только источники света.
		case 1:
			// [EN] Selectable class idLight. / [RU] Выбираемый класс idLight.
			sit.typeInfo = &idLight::Type;
			// [EN] Show spawnarg "texture" for lights. / [RU] Показывать spawnarg "texture" для света.
			sit.textKey = "texture";
			// [EN] Register light descriptor. / [RU] Зарегистрировать дескриптор света.
			selectableEntityClasses.Append( sit );
			// [EN] End mode 1. / [RU] Конец режима 1.
			break;
		// [EN] Mode 2: sounds and lights. / [RU] Режим 2: звуки и свет.
		case 2:
			// [EN] Sound entities selectable. / [RU] Выбираемые сущности звука.
			sit.typeInfo = &idSound::Type;
			// [EN] Show "s_shader" for sounds. / [RU] Показывать "s_shader" для звуков.
			sit.textKey = "s_shader";
			// [EN] Register sound descriptor. / [RU] Зарегистрировать дескриптор звука.
			selectableEntityClasses.Append( sit );
			// [EN] Also allow lights in mode 2. / [RU] Также разрешить свет в режиме 2.
			sit.typeInfo = &idLight::Type;
			// [EN] Lights show "texture". / [RU] Свет показывает "texture".
			sit.textKey = "texture";
			// [EN] Register light descriptor (index 1 -> yellow debug color). / [RU] Зарегистрировать дескриптор света (индекс 1 -> жёлтый).
			selectableEntityClasses.Append( sit );
			// [EN] End mode 2. / [RU] Конец режима 2.
			break;
		// [EN] Mode 3: articulated figures / AF entities. / [RU] Режим 3: артикулированные фигуры/AF.
		case 3:
			// [EN] Selectable base class idAFEntity_Base. / [RU] Выбираемый базовый класс idAFEntity_Base.
			sit.typeInfo = &idAFEntity_Base::Type;
			// [EN] Show "articulatedFigure" spawnarg. / [RU] Показывать spawnarg "articulatedFigure".
			sit.textKey = "articulatedFigure";
			// [EN] Register AF descriptor. / [RU] Зарегистрировать дескриптор AF.
			selectableEntityClasses.Append( sit );
			// [EN] End mode 3. / [RU] Конец режима 3.
			break;
		// [EN] Mode 4: particle emitter entities. / [RU] Режим 4: сущности-эмиттеры частиц.
		case 4:
			// [EN] Selectable class idFuncEmitter. / [RU] Выбираемый класс idFuncEmitter.
			sit.typeInfo = &idFuncEmitter::Type;
			// [EN] Show "model" spawnarg. / [RU] Показывать spawnarg "model".
			sit.textKey = "model";
			// [EN] Register FuncEmitter descriptor. / [RU] Зарегистрировать дескриптор FuncEmitter.
			selectableEntityClasses.Append( sit );
			// [EN] End mode 4. / [RU] Конец режима 4.
			break;
		// [EN] Mode 5: AI entities. / [RU] Режим 5: AI-сущности.
		case 5:
			// [EN] Selectable class idAI. / [RU] Выбираемый класс idAI.
			sit.typeInfo = &idAI::Type;
			// [EN] Show "name" spawnarg for AI. / [RU] Показывать spawnarg "name" для AI.
			sit.textKey = "name";
			// [EN] Register AI descriptor. / [RU] Зарегистрировать дескриптор AI.
			selectableEntityClasses.Append( sit );
			// [EN] End mode 5. / [RU] Конец режима 5.
			break;
		// [EN] Mode 6: all entities showing "name". / [RU] Режим 6: все сущности с показом "name".
		case 6:
			// [EN] Selectable base class idEntity. / [RU] Выбираемый базовый класс idEntity.
			sit.typeInfo = &idEntity::Type;
			// [EN] Show "name". / [RU] Показывать "name".
			sit.textKey = "name";
			// [EN] Register generic entity descriptor. / [RU] Зарегистрировать общий дескриптор сущности.
			selectableEntityClasses.Append( sit );
			// [EN] End mode 6. / [RU] Конец режима 6.
			break;
		// [EN] Mode 7: all entities showing "model". / [RU] Режим 7: все сущности с показом "model".
		case 7:
			// [EN] Selectable base class idEntity. / [RU] Выбираемый базовый класс idEntity.
			sit.typeInfo = &idEntity::Type;
			// [EN] Show "model". / [RU] Показывать "model".
			sit.textKey = "model";
			// [EN] Register generic entity descriptor (duplicate type for alternate text). / [RU] Зарегистрировать общий дескриптор (дубль типа для другого текста).
			selectableEntityClasses.Append( sit );
			// [EN] End mode 7. / [RU] Конец режима 7.
			break;
		// [EN] Unknown/zero mode: no debug display. / [RU] Неизвестный/нулевой режим: без отладочного вывода.
		default:
			// [EN] Return from DisplayEntities without drawing. / [RU] Выйти из DisplayEntities без отрисовки.
			return;
	}

	// [EN] Local bounds cube centered at local player physics origin for nearby entity filtering. / [RU] Локальные границы вокруг origin физики игрока для фильтра близких сущностей.
	idBounds viewBounds( gameLocal.GetLocalPlayer()->GetPhysics()->GetOrigin() );
	// [EN] Separate center bounds for displaying entity text labels. / [RU] Отдельные границы вокруг центра для текстовых подписей сущностей.
	idBounds viewTextBounds( gameLocal.GetLocalPlayer()->GetPhysics()->GetOrigin() );
	// [EN] Local matrix: player view orientation (for debug text/arrow orientation). / [RU] Локальная матрица: ориентация вида игрока (для текста/стрелок).
	idMat3 axis = gameLocal.GetLocalPlayer()->viewAngles.ToMat3();

	// [EN] Expand bounds cube by 512 units to include nearby entities. / [RU] Расширить куб на 512 единиц для близких сущностей.
	viewBounds.ExpandSelf( 512 );
	// [EN] Expand text label bounds by 128 units. / [RU] Расширить границы текстовых подписей на 128 единиц.
	viewTextBounds.ExpandSelf( 128 );

	// [EN] Local string: per-entity spawnarg key used for display text (from class descriptor). / [RU] Локальная строка: ключ spawnarg сущности для текста (из дескриптора класса).
	idStr textKey;

	// [EN] Iterate all spawned entities via intrusive spawnNode list. / [RU] Перебрать все заспавненные сущности через список spawnNode.
	for( ent = gameLocal.spawnedEntities.Next(); ent != NULL; ent = ent->spawnNode.Next() ) {

		// [EN] Local color for this entity's debug box/arrows. / [RU] Локальный цвет рамки/стрелок сущности.
		idVec4 color;

		// [EN] Clear display text key before class check. / [RU] Сбросить ключ текста перед проверкой класса.
		textKey = "";
		// [EN] Skip entity if not of selectable class (or no display text). / [RU] Пропустить сущность, если её класс не выбираем.
		if ( !EntityIsSelectable( ent, &color, &textKey ) ) {
			// [EN] Continue to next spawned entity. / [RU] Перейти к следующей сущности.
			continue;
		}

		// [EN] Local flag: whether to draw axis arrows for this entity. / [RU] Локальный флаг: рисовать ли стрелки осей сущности.
		bool drawArrows = false;
		// [EN] AF entity special filtering? / [RU] Специальная фильтрация AF-сущности?
		if ( ent->GetType() == &idAFEntity_Base::Type ) {
			// [EN] Skip inactive articulated figures (no active AF simulation). / [RU] Пропустить неактивные артикулированные фигуры.
			if ( !static_cast<idAFEntity_Base *>(ent)->IsActiveAF() ) {
				// [EN] Continue with next entity. / [RU] Перейти к следующей сущности.
				continue;
			}
		// [EN] Sound entity special display? / [RU] Особый вывод для звуковой сущности?
		} else if ( ent->GetType() == &idSound::Type ) {
			// [EN] Selected sound entities display axis arrows. / [RU] Выбранные звуковые сущности показывают стрелки осей.
			if ( ent->fl.selected ) {
				// [EN] Enable axis arrows. / [RU] Включить стрелки осей.
				drawArrows = true;
			}
			// [EN] Resolve sound shader decl from entity spawnarg textKey ("s_shader"). / [RU] Найти декларацию звукового шейдера из spawnarg textKey ("s_shader").
			const idSoundShader * ss = declManager->FindSound( ent->spawnArgs.GetString( textKey ) );
			// [EN] Missing/defaulted sound shader? / [RU] Звуковой шейдер по умолчанию/отсутствует?
			if ( ss->HasDefaultSound() || ss->base->GetState() == DS_DEFAULTED ) {
				// [EN] Mark missing/defaulted sound with magenta debug color. / [RU] Пометить отсутствующий/стандартный звук пурпурным цветом.
				color.Set( 1.0f, 0.0f, 1.0f, 1.0f );
			}
		// [EN] Particle emitter entity special display? / [RU] Особый вывод для эмиттера частиц?
		} else if ( ent->GetType() == &idFuncEmitter::Type ) {
			// [EN] Selected emitters display axis arrows. / [RU] Выбранные эмиттеры показывают стрелки осей.
			if ( ent->fl.selected ) {
				// [EN] Enable axis arrows. / [RU] Включить стрелки осей.
				drawArrows = true;
			}
		}

		// [EN] Skip entity outside 512-unit viewBounds cube. / [RU] Пропустить сущность вне куба viewBounds (512).
		if ( !viewBounds.ContainsPoint( ent->GetPhysics()->GetOrigin() ) ) {
			// [EN] Continue to next entity. / [RU] Перейти к следующей сущности.
			continue;
		}

		// [EN] Draw debug bounds cube around entity origin (expanded by 8 units) in its color. / [RU] Нарисовать отладочную рамку куба вокруг origin сущности (расширение 8) её цветом.
		gameRenderWorld->DebugBounds( color, idBounds( ent->GetPhysics()->GetOrigin() ).Expand( 8 ) );
		// [EN] Draw 6 world-axis arrows with labels for selected sounds/emitters. / [RU] Нарисовать 6 стрелок мировых осей с подписями для выбранных звуков/эмиттеров.
		if ( drawArrows ) {
			// [EN] Local vector start: entity physics origin for axis arrows. / [RU] Локальный вектор start: origin физики сущности для стрелок осей.
			idVec3 start = ent->GetPhysics()->GetOrigin();
			// [EN] Local vector end: +X arrow endpoint 20 units. / [RU] Локальный вектор end: конец стрелки +X на 20 единиц.
			idVec3 end = start + idVec3( 1, 0, 0 ) * 20.0f;
			// [EN] Draw white +X axis arrow size 2. / [RU] Нарисовать белую стрелку оси +X размером 2.
			gameRenderWorld->DebugArrow( colorWhite, start, end, 2 );
			// [EN] Draw "x+" text label offset 4 units along +X from arrow end. / [RU] Нарисовать подпись "x+" со смещением 4 по +X от конца стрелки.
			gameRenderWorld->DrawText( "x+", end + idVec3( 4, 0, 0 ), 0.15f, colorWhite, axis );
			// [EN] -X arrow endpoint 20 units. / [RU] Конец стрелки -X на 20 единиц.
			end = start + idVec3( 1, 0, 0 ) * -20.0f;
			// [EN] Draw white -X axis arrow size 2. / [RU] Нарисовать белую стрелку оси -X размером 2.
			gameRenderWorld->DebugArrow( colorWhite, start, end, 2 );
			// [EN] Draw "x-" label offset -4 along X. / [RU] Нарисовать подпись "x-" со смещением -4 по X.
			gameRenderWorld->DrawText( "x-", end + idVec3( -4, 0, 0 ), 0.15f, colorWhite, axis );
			// [EN] +Y arrow endpoint 20 units. / [RU] Конец стрелки +Y на 20 единиц.
			end = start + idVec3( 0, 1, 0 ) * +20.0f;
			// [EN] Draw green +Y axis arrow size 2. / [RU] Нарисовать зелёную стрелку оси +Y размером 2.
			gameRenderWorld->DebugArrow( colorGreen, start, end, 2 );
			// [EN] Draw "y+" label offset 4 along Y. / [RU] Нарисовать подпись "y+" со смещением 4 по Y.
			gameRenderWorld->DrawText( "y+", end + idVec3( 0, 4, 0 ), 0.15f, colorWhite, axis );
			// [EN] -Y arrow endpoint 20 units. / [RU] Конец стрелки -Y на 20 единиц.
			end = start + idVec3( 0, 1, 0 ) * -20.0f;
			// [EN] Draw green -Y axis arrow size 2. / [RU] Нарисовать зелёную стрелку оси -Y размером 2.
			gameRenderWorld->DebugArrow( colorGreen, start, end, 2 );
			// [EN] Draw "y-" label offset -4 along Y. / [RU] Нарисовать подпись "y-" со смещением -4 по Y.
			gameRenderWorld->DrawText( "y-", end + idVec3( 0, -4, 0 ), 0.15f, colorWhite, axis );
			// [EN] +Z arrow endpoint 20 units. / [RU] Конец стрелки +Z на 20 единиц.
			end = start + idVec3( 0, 0, 1 ) * +20.0f;
			// [EN] Draw blue +Z axis arrow size 2. / [RU] Нарисовать синюю стрелку оси +Z размером 2.
			gameRenderWorld->DebugArrow( colorBlue, start, end, 2 );
			// [EN] Draw "z+" label offset 4 along Z. / [RU] Нарисовать подпись "z+" со смещением 4 по Z.
			gameRenderWorld->DrawText( "z+", end + idVec3( 0, 0, 4 ), 0.15f, colorWhite, axis );
			// [EN] -Z arrow endpoint 20 units. / [RU] Конец стрелки -Z на 20 единиц.
			end = start + idVec3( 0, 0, 1 ) * -20.0f;
			// [EN] Draw blue -Z axis arrow size 2. / [RU] Нарисовать синюю стрелку оси -Z размером 2.
			gameRenderWorld->DebugArrow( colorBlue, start, end, 2 );
			// [EN] Draw "z-" label offset -4 along Z. / [RU] Нарисовать подпись "z-" со смещением -4 по Z.
			gameRenderWorld->DrawText( "z-", end + idVec3( 0, 0, -4 ), 0.15f, colorWhite, axis );
		}

		// [EN] Any display text key for this entity? / [RU] Есть ли ключ текста для этой сущности?
		if ( textKey.Length() ) {
			// [EN] Local pointer: value of entity spawnarg textKey (e.g. name/model/s_shader). / [RU] Локальный указатель: значение spawnarg textKey (имя/модель/звук и т.п.).
			const char *text = ent->spawnArgs.GetString( textKey );
			// [EN] Entity inside 128-unit text label bounds? / [RU] Сущность внутри границ текстовых подписей (128)?
			if ( viewTextBounds.ContainsPoint( ent->GetPhysics()->GetOrigin() ) ) {
				// [EN] Draw property text 12 units above entity origin, scale 0.25, white, aligned to view axis, depth? last arg 1. / [RU] Нарисовать текст свойства на 12 единиц выше origin сущности, масштаб 0.25, белый, по оси вида, аргумент 1.
				gameRenderWorld->DrawText( text, ent->GetPhysics()->GetOrigin() + idVec3(0, 0, 12), 0.25, colorWhite, axis, 1 );
			}
		}
	}
}


/*
===============================================================================

	idGameEdit

===============================================================================
*/

// [EN] Existing section banner "idGameEdit" above translated: global editor/game interface object used by Radiant/embedded editor tools; gameEdit pointer is the public access point. / [RU] Перевод баннера «idGameEdit» выше: глобальный объект интерфейса игры/редактора для Radiant/встроенных инструментов; указатель gameEdit — публичная точка доступа.
idGameEdit			gameEditLocal;
// [EN] Global public pointer to the single idGameEdit implementation (gameEditLocal). / [RU] Глобальный публичный указатель на единственную реализацию idGameEdit (gameEditLocal).
idGameEdit *		gameEdit = &gameEditLocal;


/*
=============
idGameEdit::GetSelectedEntities
=============
*/
/*
=============
[EN] idGameEdit::GetSelectedEntities: collects up to max entity pointers whose
     fl.selected flag is true by walking the spawnedEntities linked list into
     caller's list[] array, stopping when num reaches max; returns number
     collected. Editor query only; no gameplay changes.
[RU] idGameEdit::GetSelectedEntities: собирает до max указателей сущностей с
     флагом fl.selected=true, проходя связный список spawnedEntities в массив
     list[] вызывающего и останавливаясь при num>=max; возвращает число
     собранных. Только запрос редактора; игру не меняет.
@param list [EN] Output array of selected entity pointers / [RU] Выходной массив указателей выбранных сущностей
@param max [EN] Maximum number of entries to write / [RU] Максимум записываемых элементов
@return [EN] Number of selected entities written / [RU] Число записанных выбранных сущностей
=============
*/
int idGameEdit::GetSelectedEntities( idEntity *list[], int max ) {
	// [EN] Local counter of collected entities starts 0. / [RU] Локальный счётчик собранных сущностей с 0.
	int num = 0;
	// [EN] Local pointer: iterated spawned entity. / [RU] Локальный указатель: перебираемая сущность.
	idEntity *ent;

	// [EN] Walk every spawned entity through spawnNode list. / [RU] Пройти все заспавненные сущности по списку spawnNode.
	for( ent = gameLocal.spawnedEntities.Next(); ent != NULL; ent = ent->spawnNode.Next() ) {
		// [EN] Is this entity flagged selected? / [RU] Сущность помечена выбранной?
		if ( ent->fl.selected ) {
			// [EN] Store pointer into output list and increment count. / [RU] Записать указатель в выходной список и увеличить счётчик.
			list[num++] = ent;
			// [EN] Reached caller limit? / [RU] Достигнут лимит вызывающего?
			if ( num >= max ) {
				// [EN] Stop collecting further selected entities. / [RU] Прекратить сбор выбранных сущностей.
				break;
			}
		}
	}
	// [EN] Return number of selected entities collected. / [RU] Вернуть число собранных выбранных сущностей.
	return num;
}

/*
=============
idGameEdit::TriggerSelected
=============
*/
/*
=============
[EN] idGameEdit::TriggerSelected: for every spawned entity with fl.selected
     true, processes EV_Activate event immediately passing the local player as
     activator (simulating player "use"/trigger on all selected entities).
     Developer/editor activation action; can affect live gameplay entities
     (doors, lights, scripts, etc.) when invoked from editor tools.
[RU] idGameEdit::TriggerSelected: каждой заспавненной сущности с
     fl.selected=true немедленно обрабатывает событие EV_Activate, передавая
     локального игрока как активатора (имитация «использовать»/триггера на всех
     выбранных). Действие редактора; может влиять на живые игровые сущности
     (двери, свет, скрипты и т.п.) при вызове из инструментов.
=============
*/
void idGameEdit::TriggerSelected() {
	// [EN] Local pointer: iterated spawned entity. / [RU] Локальный указатель: перебираемая сущность.
	idEntity *ent;
	// [EN] Walk all spawned entities. / [RU] Пройти все заспавненные сущности.
	for( ent = gameLocal.spawnedEntities.Next(); ent != NULL; ent = ent->spawnNode.Next() ) {
		// [EN] Only selected entities are triggered. / [RU] Триггерить только выбранные сущности.
		if ( ent->fl.selected ) {
			// [EN] Activate entity now with local player as activator. / [RU] Активировать сущность сейчас с локальным игроком как активатором.
			ent->ProcessEvent( &EV_Activate, gameLocal.GetLocalPlayer() );
		}
	}
}

/*
================
idGameEdit::ClearEntitySelection
================
*/
/*
===============
[EN] idGameEdit::ClearEntitySelection: clears fl.selected=false on every spawned
     entity and calls gameLocal.editEntities->ClearSelectedEntities() to clear
     the edit selection list. Developer selection reset; no simulation change.
[RU] idGameEdit::ClearEntitySelection: сбрасывает fl.selected=false у всех
     заспавненных сущностей и вызывает
     gameLocal.editEntities->ClearSelectedEntities() для очистки списка выбора.
     Сброс выбора редактора; симуляцию не меняет.
===============
*/
void idGameEdit::ClearEntitySelection() {
	// [EN] Local pointer: iterated spawned entity. / [RU] Локальный указатель: перебираемая сущность.
	idEntity *ent;

	// [EN] Walk all spawned entities to clear selected flag. / [RU] Пройти все сущности, сбрасывая флаг выбора.
	for( ent = gameLocal.spawnedEntities.Next(); ent != NULL; ent = ent->spawnNode.Next() ) {
		// [EN] Clear selected flag on entity. / [RU] Сбросить флаг выбора сущности.
		ent->fl.selected = false;
	}
	// [EN] Clear editEntities internal selection list. / [RU] Очистить внутренний список выбора editEntities.
	gameLocal.editEntities->ClearSelectedEntities();
}

/*
================
idGameEdit::AddSelectedEntity
================
*/
/*
===============
[EN] idGameEdit::AddSelectedEntity: if ent non-NULL, delegates to
     gameLocal.editEntities->AddSelectedEntity(ent) to mark and list it as
     selected. Developer selection bookkeeping only.
[RU] idGameEdit::AddSelectedEntity: если ent не NULL, передаёт в
     gameLocal.editEntities->AddSelectedEntity(ent), помечая и добавляя
     сущность в выбранные. Только учёт выбора редактора.
@param ent [EN] Entity to select or NULL / [RU] Выбираемая сущность или NULL
===============
*/
void idGameEdit::AddSelectedEntity( idEntity *ent ) {
	// [EN] Ignore NULL entity pointer. / [RU] Игнорировать NULL-указатель сущности.
	if ( ent ) {
		// [EN] Register entity as selected in edit helper. / [RU] Зарегистрировать сущность как выбранную в помощнике редактирования.
		gameLocal.editEntities->AddSelectedEntity( ent );
	}
}

/*
================
idGameEdit::FindEntityDefDict
================
*/
/*
===============
[EN] idGameEdit::FindEntityDefDict: returns entity declaration dictionary for
     name from gameLocal, creating a default definition when makeDefault is
     true. Editor lookup helper; no direct gameplay change.
[RU] idGameEdit::FindEntityDefDict: возвращает словарь декларации сущности по
     имени из gameLocal, создавая стандартное определение при makeDefault.
     Помощник поиска редактора; напрямую игру не меняет.
@param name [EN] entityDef name / [RU] имя entityDef
@param makeDefault [EN] Create default def if missing / [RU] Создать стандартное определение при отсутствии
@return [EN] Dictionary pointer or NULL / [RU] Указатель словаря или NULL
===============
*/
const idDict *idGameEdit::FindEntityDefDict( const char *name, bool makeDefault ) const {
	// [EN] Delegate to gameLocal entity def dictionary lookup. / [RU] Передать поиск словаря entityDef в gameLocal.
	return gameLocal.FindEntityDefDict( name, makeDefault );
}

/*
================
idGameEdit::SpawnEntityDef
================
*/
/*
===============
[EN] idGameEdit::SpawnEntityDef: spawns a new game entity from spawn arguments
     dictionary via gameLocal.SpawnEntityDef, writing its pointer to *ent.
     Editor/developer action: does create a real entity in the current game
     world when called; only executes on editor/script request.
[RU] idGameEdit::SpawnEntityDef: спавнит новую игровую сущность по словарю
     аргументов через gameLocal.SpawnEntityDef и записывает указатель в *ent.
     Действие редактора/разработчика: создаёт реальную сущность в текущем мире
     при вызове; выполняется только по запросу редактора/скрипта.
@param args [EN] Spawn arguments dictionary / [RU] Словарь аргументов спавна
@param ent [EN] Output pointer receiving spawned entity / [RU] Выходной указатель на созданную сущность
===============
*/
void idGameEdit::SpawnEntityDef( const idDict &args, idEntity **ent ) {
	// [EN] Delegate entity spawning to gameLocal. / [RU] Передать спавн сущности в gameLocal.
	gameLocal.SpawnEntityDef( args, ent );
}

/*
================
idGameEdit::FindEntity
================
*/
/*
===============
[EN] idGameEdit::FindEntity: looks up a spawned entity by name via
     gameLocal.FindEntity; returns pointer or NULL. Editor query only.
[RU] idGameEdit::FindEntity: ищет заспавненную сущность по имени через
     gameLocal.FindEntity; возвращает указатель или NULL. Только запрос редактора.
@param name [EN] Entity targetname / [RU] Имя (targetname) сущности
@return [EN] Entity pointer or NULL / [RU] Указатель сущности или NULL
===============
*/
idEntity *idGameEdit::FindEntity( const char *name ) const {
	// [EN] Delegate name lookup to gameLocal. / [RU] Передать поиск по имени в gameLocal.
	return gameLocal.FindEntity( name );
}

/*
=============
idGameEdit::GetUniqueEntityName

generates a unique name for a given classname
=============
*/
/*
=============
[EN] idGameEdit::GetUniqueEntityName: generates a unique entity name string
     "<classname>_<id>" by trying id=0..MAX_GENTITIES-1 (uses static char
     name[1024] buffer) and stopping at first candidate not found by
     gameLocal.FindEntity. If all are taken, falls back to one more name with
     id==MAX_GENTITIES (original comment says MAX_GENTITIES+1), returned in
     same static buffer (overwritten by next call, not reentrant).
     Editor spawning helper; determines names of newly created map/game
     entities, not normal gameplay logic.
[RU] idGameEdit::GetUniqueEntityName: генерирует уникальное имя сущности
     "<classname>_<id>", перебирая id=0..MAX_GENTITIES-1 (статический буфер
     name[1024]) и останавливаясь на первом имени, которого нет в
     gameLocal.FindEntity. Если все заняты, берёт ещё одно с id==MAX_GENTITIES
     (в оригинальном комментарии сказано MAX_GENTITIES+1), возвращая тот же
     статический буфер (перезаписывается следующим вызовом, не реентерабельно).
     Помощник спавна редактора; определяет имена новых сущностей, не обычную
     игровую логику.
@param classname [EN] Entity class name prefix / [RU] Префикс имени класса
@return [EN] Pointer to static unique name buffer / [RU] Указатель на статический буфер имени
=============
*/
const char *idGameEdit::GetUniqueEntityName( const char *classname ) const {
	// [EN] Local loop id candidate number. / [RU] Локальный номер-кандидат id.
	int			id;
	// [EN] Static output buffer for generated name (shared across calls). / [RU] Статический выходной буфер имени (общий для вызовов).
	static char	name[1024];

	// can only have MAX_GENTITIES, so if we have a spot available, we're guaranteed to find one
	// [EN] Existing comment above translated: only MAX_GENTITIES slots exist, so if any id is free one must be found. / [RU] Перевод комментария выше: всего MAX_GENTITIES слотов, поэтому если свободный id есть, он найдётся.
	for( id = 0; id < MAX_GENTITIES; id++ ) {
		// [EN] Format candidate name "<classname>_<id>" into static buffer. / [RU] Сформировать имя "<classname>_<id>" в статическом буфере.
		idStr::snPrintf( name, sizeof( name ), "%s_%d", classname, id );
		// [EN] Is candidate name unused by any spawned entity? / [RU] Имя ещё не занято заспавненной сущностью?
		if ( !gameLocal.FindEntity( name ) ) {
			// [EN] Free candidate found: return static name buffer. / [RU] Свободное имя найдено: вернуть статический буфер.
			return name;
		}
	}

	// id == MAX_GENTITIES + 1, which can't be in use if we get here
	// [EN] Existing comment above translated: after loop id == MAX_GENTITIES (original says +1), still generate fallback name and return it. / [RU] Перевод комментария выше: после цикла id == MAX_GENTITIES (в оригинале +1), всё равно сформировать запасное имя и вернуть.
	idStr::snPrintf( name, sizeof( name ), "%s_%d", classname, id );
	// [EN] Return fallback static buffer. / [RU] Вернуть запасной статический буфер.
	return name;
}

/*
================
idGameEdit::EntityGetOrigin
================
*/
/*
===============
[EN] idGameEdit::EntityGetOrigin: if ent non-NULL writes its physics origin
     into output org (caller-provided reference); NULL leaves org unchanged.
     Editor query only.
[RU] idGameEdit::EntityGetOrigin: если ent не NULL, записывает origin физики
     сущности в выходной org; при NULL org не меняется. Только запрос редактора.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@param org [EN] Output origin / [RU] Выходной origin
===============
*/
void  idGameEdit::EntityGetOrigin( idEntity *ent, idVec3 &org ) const {
	// [EN] Only read existing entity. / [RU] Читать только существующую сущность.
	if ( ent ) {
		// [EN] Copy physics origin to output. / [RU] Скопировать origin физики в выход.
		org = ent->GetPhysics()->GetOrigin();
	}
}

/*
================
idGameEdit::EntityGetAxis
================
*/
/*
===============
[EN] idGameEdit::EntityGetAxis: if ent non-NULL copies its physics world axis
     matrix into output axis; NULL leaves axis unchanged. Editor query only.
[RU] idGameEdit::EntityGetAxis: если ent не NULL, копирует мировую матрицу осей
     физики в выходную axis; при NULL axis не меняется. Только запрос редактора.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@param axis [EN] Output axis matrix / [RU] Выходная матрица осей
===============
*/
void idGameEdit::EntityGetAxis( idEntity *ent, idMat3 &axis ) const {
	// [EN] Only read existing entity. / [RU] Читать только существующую сущность.
	if ( ent ) {
		// [EN] Copy physics axis matrix to output. / [RU] Скопировать матрицу осей физики в выход.
		axis = ent->GetPhysics()->GetAxis();
	}
}

/*
================
idGameEdit::EntitySetOrigin
================
*/
/*
===============
[EN] idGameEdit::EntitySetOrigin: if ent non-NULL calls ent->SetOrigin(org),
     teleporting/moving the entity (and its physics) to new origin. Editor
     modification action: changes entity position in live game when invoked.
[RU] idGameEdit::EntitySetOrigin: если ent не NULL, вызывает ent->SetOrigin(org),
     перемещая сущность (и её физику) в новый origin. Действие редактора:
     меняет позицию сущности в живой игре при вызове.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@param org [EN] New origin / [RU] Новый origin
===============
*/
void idGameEdit::EntitySetOrigin( idEntity *ent, const idVec3 &org ) {
	// [EN] Only modify existing entity. / [RU] Изменять только существующую сущность.
	if ( ent ) {
		// [EN] Set entity origin (updates physics/render transform). / [RU] Задать origin сущности (обновляет физику/трансформ рендера).
		ent->SetOrigin( org );
	}
}

/*
================
idGameEdit::EntitySetAxis
================
*/
/*
===============
[EN] idGameEdit::EntitySetAxis: if ent non-NULL calls ent->SetAxis(axis),
     changing entity orientation. Editor action modifying entity in live game.
[RU] idGameEdit::EntitySetAxis: если ent не NULL, вызывает ent->SetAxis(axis),
     меняя ориентацию сущности. Действие редактора над живой сущностью.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@param axis [EN] New orientation matrix / [RU] Новая матрица ориентации
===============
*/
void idGameEdit::EntitySetAxis( idEntity *ent, const idMat3 &axis ) {
	// [EN] Only modify existing entity. / [RU] Изменять только существующую сущность.
	if ( ent ) {
		// [EN] Apply new axis to entity. / [RU] Применить новые оси к сущности.
		ent->SetAxis( axis );
	}
}

/*
================
idGameEdit::EntitySetColor
================
*/
/*
===============
[EN] idGameEdit::EntitySetColor: if ent non-NULL calls ent->SetColor(color)
     with an RGB color vector (editor color override/preview). Modifies render
     tint of the live entity; affects visuals only, not gameplay logic.
[RU] idGameEdit::EntitySetColor: если ent не NULL, вызывает
     ent->SetColor(color) с вектором цвета RGB (переопределение/предпросмотр
     цвета в редакторе). Меняет оттенок рендера живой сущности; только визуал,
     не игровая логика.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@param color [EN] RGB color vector / [RU] Вектор цвета RGB
===============
*/
void idGameEdit::EntitySetColor( idEntity *ent, const idVec3 color ) {
	// [EN] Only modify existing entity. / [RU] Изменять только существующую сущность.
	if ( ent ) {
		// [EN] Apply color to entity render state. / [RU] Применить цвет к состоянию рендера сущности.
		ent->SetColor( color );
	}
}

/*
================
idGameEdit::EntityTranslate
================
*/
/*
===============
[EN] idGameEdit::EntityTranslate: if ent non-NULL calls
     ent->GetPhysics()->Translate(org), moving its physics body by relative
     delta org (editor nudge/translation). Modifies live entity position.
[RU] idGameEdit::EntityTranslate: если ent не NULL, вызывает
     ent->GetPhysics()->Translate(org), сдвигая физическое тело на
     относительное смещение org (сдвиг в редакторе). Меняет позицию живой
     сущности.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@param org [EN] Relative translation vector / [RU] Вектор относительного смещения
===============
*/
void idGameEdit::EntityTranslate( idEntity *ent, const idVec3 &org ) {
	// [EN] Only translate existing entity. / [RU] Двигать только существующую сущность.
	if ( ent ) {
		// [EN] Translate entity physics by delta vector. / [RU] Сдвинуть физику сущности на вектор дельты.
		ent->GetPhysics()->Translate( org );
	}
}

/*
================
idGameEdit::EntityGetSpawnArgs
================
*/
/*
===============
[EN] idGameEdit::EntityGetSpawnArgs: returns pointer to entity's spawnArgs
     idDict if ent non-NULL, otherwise NULL. Editor inspection helper (allows
     editor to read/key-value inspect spawn args).
[RU] idGameEdit::EntityGetSpawnArgs: возвращает указатель на idDict spawnArgs
     сущности, если ent не NULL, иначе NULL. Помощник просмотра редактора
     (чтение spawnargs).
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@return [EN] Spawn args dictionary pointer or NULL / [RU] Указатель словаря spawnargs или NULL
===============
*/
const idDict *idGameEdit::EntityGetSpawnArgs( idEntity *ent ) const {
	// [EN] Existing entity? / [RU] Сущность существует?
	if ( ent ) {
		// [EN] Return address of entity's spawn args dictionary. / [RU] Вернуть адрес словаря spawnargs сущности.
		return &ent->spawnArgs;
	}
	// [EN] No entity: return NULL. / [RU] Сущности нет: вернуть NULL.
	return NULL;
}

/*
================
idGameEdit::EntityUpdateChangeableSpawnArgs
================
*/
/*
===============
[EN] idGameEdit::EntityUpdateChangeableSpawnArgs: if ent non-NULL applies
     editor dictionary to runtime-changeable spawn properties via
     ent->UpdateChangeableSpawnArgs(dict). Editor action altering live entity
     settings (e.g. light/sound properties); no effect for NULL.
[RU] idGameEdit::EntityUpdateChangeableSpawnArgs: если ent не NULL, применяет
     словарь редактора к изменяемым во время игры свойствам спавна через
     ent->UpdateChangeableSpawnArgs(dict). Действие редактора, меняющее
     настройки живой сущности (свет/звук и т.п.); для NULL ничего не делает.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@param dict [EN] Updated spawn property dictionary / [RU] Обновлённый словарь свойств спавна
===============
*/
void idGameEdit::EntityUpdateChangeableSpawnArgs( idEntity *ent, const idDict *dict ) {
	// [EN] Only update existing entity. / [RU] Обновлять только существующую сущность.
	if ( ent ) {
		// [EN] Apply changeable spawn args from dict. / [RU] Применить изменяемые spawnargs из dict.
		ent->UpdateChangeableSpawnArgs( dict );
	}
}

/*
================
idGameEdit::EntityChangeSpawnArgs
================
*/
/*
===============
[EN] idGameEdit::EntityChangeSpawnArgs: if ent non-NULL iterates every key/value
     of newArgs: if value string non-empty calls ent->spawnArgs.Set(key,value),
     otherwise deletes key from ent->spawnArgs. Editor action that rewrites the
     live entity's spawn arguments to match editor dictionary (empty value
     means remove key). Affects live entity settings/behavior when called.
[RU] idGameEdit::EntityChangeSpawnArgs: если ent не NULL, перебирает каждую
     пару ключ/значение newArgs: при непустом значении вызывает
     ent->spawnArgs.Set(key,value), иначе удаляет ключ из ent->spawnArgs.
     Действие редактора, приводящее spawnargs живой сущности к словарю
     редактора (пустое значение = удалить ключ). При вызове влияет на
     настройки/поведение живой сущности.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@param newArgs [EN] Dictionary with new spawn arg values / [RU] Словарь новых значений spawnargs
===============
*/
void idGameEdit::EntityChangeSpawnArgs( idEntity *ent, const idDict *newArgs ) {
	// [EN] Only modify existing entity. / [RU] Изменять только существующую сущность.
	if ( ent ) {
		// [EN] Loop over all key/value pairs in newArgs. / [RU] Цикл по всем парам ключ/значение newArgs.
		for ( int i = 0 ; i < newArgs->GetNumKeyVals () ; i ++ ) {
			// [EN] Local pointer: current new key/value pair. / [RU] Локальный указатель: текущая новая пара ключ/значение.
			const idKeyValue *kv = newArgs->GetKeyVal( i );

			// [EN] Non-empty value means key should exist/be set. / [RU] Непустое значение означает, что ключ должен быть установлен.
			if ( kv->GetValue().Length() > 0 ) {
				// [EN] Set entity spawnarg key to new value. / [RU] Установить spawnarg сущности key = новое значение.
				ent->spawnArgs.Set ( kv->GetKey() ,kv->GetValue() );
			// [EN] Empty value means remove key from entity spawn args. / [RU] Пустое значение означает удалить ключ из spawnargs сущности.
			} else {
				// [EN] Delete key from entity spawn args. / [RU] Удалить ключ из spawnargs сущности.
				ent->spawnArgs.Delete ( kv->GetKey() );
			}
		}
	}
}

/*
================
idGameEdit::EntityUpdateVisuals
================
*/
/*
===============
[EN] idGameEdit::EntityUpdateVisuals: if ent non-NULL calls
     ent->UpdateVisuals() to refresh its render model/skin/state immediately.
     Editor action updating live entity visuals only.
[RU] idGameEdit::EntityUpdateVisuals: если ent не NULL, вызывает
     ent->UpdateVisuals() для немедленного обновления модели/скина/состояния
     рендера. Действие редактора, обновляющее только визуал живой сущности.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
===============
*/
void idGameEdit::EntityUpdateVisuals( idEntity *ent ) {
	// [EN] Only refresh existing entity. / [RU] Обновлять только существующую сущность.
	if ( ent ) {
		// [EN] Force entity visuals update. / [RU] Принудительно обновить визуал сущности.
		ent->UpdateVisuals();
	}
}

/*
================
idGameEdit::EntitySetModel
================
*/
/*
===============
[EN] idGameEdit::EntitySetModel: if ent non-NULL stores "model" spawnarg=val
     and calls ent->SetModel(val) to switch render model at runtime. Editor
     action altering live entity appearance/model; no effect for NULL.
[RU] idGameEdit::EntitySetModel: если ent не NULL, записывает spawnarg
     "model"=val и вызывает ent->SetModel(val), меняя модель рендера на лету.
     Действие редактора, меняющее модель/вид живой сущности; для NULL ничего.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
@param val [EN] New model path/name / [RU] Новый путь/имя модели
===============
*/
void idGameEdit::EntitySetModel( idEntity *ent, const char *val ) {
	// [EN] Only modify existing entity. / [RU] Изменять только существующую сущность.
	if ( ent ) {
		// [EN] Update spawnarg "model" to new model name. / [RU] Обновить spawnarg "model" новым именем модели.
		ent->spawnArgs.Set( "model", val );
		// [EN] Switch entity render model. / [RU] Сменить модель рендера сущности.
		ent->SetModel( val );
	}
}

/*
================
idGameEdit::EntityStopSound
================
*/
/*
===============
[EN] idGameEdit::EntityStopSound: if ent non-NULL calls
     ent->StopSound(SND_CHANNEL_ANY, false) to silence all channels of the live
     entity (no network broadcast). Editor action affecting entity audio only.
[RU] idGameEdit::EntityStopSound: если ent не NULL, вызывает
     ent->StopSound(SND_CHANNEL_ANY, false), отключая все звуки живой сущности
     (без сетевой рассылки). Действие редактора, влияющее только на звук.
@param ent [EN] Entity or NULL / [RU] Сущность или NULL
===============
*/
void idGameEdit::EntityStopSound( idEntity *ent ) {
	// [EN] Only stop sound on existing entity. / [RU] Останавливать звук только у существующей сущности.
	if ( ent ) {
		// [EN] Stop all sound channels without broadcast. / [RU] Остановить все звуковые каналы без рассылки.
		ent->StopSound( SND_CHANNEL_ANY, false );
	}
}

/*
================
idGameEdit::EntityDelete
================
*/
/*
===============
[EN] idGameEdit::EntityDelete: deletes the given entity immediately via
     `delete ent` (C++ delete NULL is safe; destructor cancels pending events
     and cleans up). Editor action removing an entity from the live game world;
     only runs when explicitly invoked by editor tools.
[RU] idGameEdit::EntityDelete: немедленно удаляет сущность через `delete ent`
     (delete NULL безопасен; деструктор отменяет события и очищает ресурсы).
     Действие редактора, удаляющее сущность из живого мира; выполняется только
     при явном вызове из редактора.
@param ent [EN] Entity to delete (may be NULL) / [RU] Удаляемая сущность (может быть NULL)
===============
*/
void idGameEdit::EntityDelete( idEntity *ent ) {
	// [EN] Delete entity object (destructor removes from world/cancels events). / [RU] Удалить объект сущности (деструктор удаляет из мира/отменяет события).
	delete ent;
}

/*
================
idGameEdit::PlayerIsValid
================
*/
/*
===============
[EN] idGameEdit::PlayerIsValid: returns true if gameLocal has a local player
     (game in progress), false otherwise. Editor query to guard other PlayerGet*
     calls; no state change.
[RU] idGameEdit::PlayerIsValid: возвращает true, если у gameLocal есть локальный
     игрок (игра идёт), иначе false. Запрос редактора для проверки перед
     PlayerGet*; состояние не меняет.
@return [EN] true if local player exists / [RU] true если локальный игрок есть
===============
*/
bool idGameEdit::PlayerIsValid() const {
	// [EN] Check whether gameLocal.GetLocalPlayer() is non-NULL. / [RU] Проверить, что gameLocal.GetLocalPlayer() не NULL.
	return ( gameLocal.GetLocalPlayer() != NULL );
}

/*
================
idGameEdit::PlayerGetOrigin
================
*/
/*
===============
[EN] idGameEdit::PlayerGetOrigin: copies local player's physics origin into
     output org. Assumes local player exists (check PlayerIsValid); no guard in
     original. Editor query only.
[RU] idGameEdit::PlayerGetOrigin: копирует origin физики локального игрока в
     выходной org. Предполагает наличие игрока (проверяйте PlayerIsValid);
     проверки в оригинале нет. Только запрос редактора.
@param org [EN] Output player origin / [RU] Выходной origin игрока
===============
*/
void idGameEdit::PlayerGetOrigin( idVec3 &org ) const {
	// [EN] Read local player physics origin. / [RU] Прочитать origin физики локального игрока.
	org = gameLocal.GetLocalPlayer()->GetPhysics()->GetOrigin();
}

/*
================
idGameEdit::PlayerGetAxis
================
*/
/*
===============
[EN] idGameEdit::PlayerGetAxis: copies local player's physics orientation matrix
     into output axis. Assumes local player exists; editor query only.
[RU] idGameEdit::PlayerGetAxis: копирует матрицу ориентации физики локального
     игрока в выходную axis. Предполагает наличие игрока; только запрос редактора.
@param axis [EN] Output player orientation matrix / [RU] Выходная матрица ориентации игрока
===============
*/
void idGameEdit::PlayerGetAxis( idMat3 &axis ) const {
	// [EN] Read local player physics axis matrix. / [RU] Прочитать матрицу осей физики локального игрока.
	axis = gameLocal.GetLocalPlayer()->GetPhysics()->GetAxis();
}

/*
================
idGameEdit::PlayerGetViewAngles
================
*/
/*
===============
[EN] idGameEdit::PlayerGetViewAngles: copies local player's viewAngles (yaw,
     pitch, roll) into output angles. Assumes player exists; editor query only.
[RU] idGameEdit::PlayerGetViewAngles: копирует viewAngles локального игрока
     (yaw, pitch, roll) в выходные angles. Предполагает наличие игрока; только
     запрос редактора.
@param angles [EN] Output view angles / [RU] Выходные углы обзора
===============
*/
void idGameEdit::PlayerGetViewAngles( idAngles &angles ) const {
	// [EN] Copy local player viewAngles field. / [RU] Скопировать поле viewAngles локального игрока.
	angles = gameLocal.GetLocalPlayer()->viewAngles;
}

/*
================
idGameEdit::PlayerGetEyePosition
================
*/
/*
===============
[EN] idGameEdit::PlayerGetEyePosition: copies local player's eye position into
     output org. Assumes player exists; editor query only.
[RU] idGameEdit::PlayerGetEyePosition: копирует позицию глаз локального игрока
     в выходной org. Предполагает наличие игрока; только запрос редактора.
@param org [EN] Output eye position / [RU] Выходная позиция глаз
===============
*/
void idGameEdit::PlayerGetEyePosition( idVec3 &org ) const {
	// [EN] Read local player eye position. / [RU] Прочитать позицию глаз локального игрока.
	org = gameLocal.GetLocalPlayer()->GetEyePosition();
}


/*
================
idGameEdit::MapGetEntityDict
================
*/
/*
===============
[EN] idGameEdit::MapGetEntityDict: returns pointers to idMapFile's entity
     key/value dictionary (epairs) for map entity with target name `name`, or
     NULL if no level map, empty/missing name, or entity not found. Works on
     the editor map structure (not live entities); read/query for editor.
[RU] idGameEdit::MapGetEntityDict: возвращает указатель на словарь пар
     ключ/значение (epairs) сущности idMapFile для сущности карты с именем
     `name`, либо NULL если карты нет, имя пустое/отсутствует или сущность не
     найдена. Работает со структурой карты редактора (не живыми сущностями);
     запрос редактора.
@param name [EN] Map entity targetname / [RU] Имя (targetname) сущности карты
@return [EN] Pointer to epairs dictionary or NULL / [RU] Указатель на словарь epairs или NULL
===============
*/
const idDict *idGameEdit::MapGetEntityDict( const char *name ) const {
	// [EN] Local pointer: current level map file structure. / [RU] Локальный указатель: структура файла карты уровня.
	idMapFile *mapFile = gameLocal.GetLevelMap();
	// [EN] Need valid map file and non-empty name. / [RU] Нужны корректный файл карты и непустое имя.
	if ( mapFile && name && *name ) {
		// [EN] Find map entity by targetname in map file. / [RU] Найти сущность карты по имени в файле карты.
		idMapEntity *mapent = mapFile->FindEntity( name );
		// [EN] Entity found? / [RU] Сущность найдена?
		if ( mapent ) {
			// [EN] Return address of its epairs dictionary. / [RU] Вернуть адрес её словаря epairs.
			return &mapent->epairs;
		}
	}
	// [EN] No entity/map found: return NULL. / [RU] Сущность/карта не найдены: вернуть NULL.
	return NULL;
}

/*
================
idGameEdit::MapSave
================
*/
/*
===============
[EN] idGameEdit::MapSave: writes the current level map file to disk using
     path if non-NULL/non-empty? (here passes path directly if non-NULL else
     mapFile->GetName()) with extension ".map". Editor save action affecting
     the map file on disk, not live game entities directly.
[RU] idGameEdit::MapSave: сохраняет файл карты уровня на диск, используя path
     (если передан) иначе mapFile->GetName(), с расширением ".map". Действие
     сохранения редактора; влияет на файл карты на диске, не напрямую на живые
     сущности.
@param path [EN] Optional output path or NULL / [RU] Необязательный путь или NULL
===============
*/
void idGameEdit::MapSave( const char *path ) const {
	// [EN] Local pointer: level map file to save. / [RU] Локальный указатель: файл карты для сохранения.
	idMapFile *mapFile = gameLocal.GetLevelMap();
	// [EN] Map exists? / [RU] Карта существует?
	if (mapFile) {
		// [EN] Write map to path or original map name with .map extension. / [RU] Записать карту в path или исходное имя карты с расширением .map.
		mapFile->Write( (path) ? path : mapFile->GetName(), ".map");
	}
}

/*
================
idGameEdit::MapSetEntityKeyVal
================
*/
/*
===============
[EN] idGameEdit::MapSetEntityKeyVal: finds map entity by name in level map
     file and sets key/value pair in its epairs dictionary (or does nothing if
     map/name/entity missing). Editor map-edit action: changes map file data,
     not live entity (unless later reloaded/respawned).
[RU] idGameEdit::MapSetEntityKeyVal: находит сущность карты по имени в файле
     карты и задаёт пару ключ/значение в её словаре epairs (или ничего не
     делает, если карты/имени/сущности нет). Действие правки карты: меняет
     данные файла карты, а не живую сущность (до перезагрузки/спавна).
@param name [EN] Map entity targetname / [RU] Имя сущности карты
@param key [EN] Key to set / [RU] Устанавливаемый ключ
@param val [EN] Value / [RU] Значение
===============
*/
void idGameEdit::MapSetEntityKeyVal( const char *name, const char *key, const char *val ) const {
	// [EN] Local pointer: current level map file. / [RU] Локальный указатель: текущий файл карты.
	idMapFile *mapFile = gameLocal.GetLevelMap();
	// [EN] Need map file and non-empty entity name. / [RU] Нужны файл карты и непустое имя сущности.
	if ( mapFile && name && *name ) {
		// [EN] Find map entity by name. / [RU] Найти сущность карты по имени.
		idMapEntity *mapent = mapFile->FindEntity( name );
		// [EN] Entity found? / [RU] Сущность найдена?
		if ( mapent ) {
			// [EN] Set key/value directly in map entity's epairs dictionary. / [RU] Задать ключ/значение прямо в словаре epairs сущности карты.
			mapent->epairs.Set( key, val );
		}
	}
}

/*
================
idGameEdit::MapCopyDictToEntity
================
*/
/*
===============
[EN] idGameEdit::MapCopyDictToEntity: finds map entity by name in level map
     file and copies every key/value pair of dict into its epairs dictionary
     (overwriting matching keys, adding new). Editor map-edit action changing
     map entity definition, not live entity.
[RU] idGameEdit::MapCopyDictToEntity: находит сущность карты по имени в файле
     карты и копирует все пары ключ/значение dict в её словарь epairs
     (перезаписывая совпадающие ключи, добавляя новые). Действие правки карты
     редактором; меняет описание сущности в карте, не живую сущность.
@param name [EN] Map entity targetname / [RU] Имя сущности карты
@param dict [EN] Dictionary of values to copy / [RU] Словарь копируемых значений
===============
*/
void idGameEdit::MapCopyDictToEntity( const char *name, const idDict *dict ) const {
	// [EN] Local pointer: level map file. / [RU] Локальный указатель: файл карты.
	idMapFile *mapFile = gameLocal.GetLevelMap();
	// [EN] Need valid map and non-empty name. / [RU] Нужны карта и непустое имя.
	if ( mapFile && name && *name ) {
		// [EN] Find map entity by targetname. / [RU] Найти сущность карты по имени.
		idMapEntity *mapent = mapFile->FindEntity( name );
		// [EN] Entity found? / [RU] Сущность найдена?
		if ( mapent ) {
			// [EN] Loop all key/value pairs in source dict. / [RU] Цикл по всем парам ключ/значение исходного dict.
			for ( int i = 0; i < dict->GetNumKeyVals(); i++ ) {
				// [EN] Local pointer: source key/value pair. / [RU] Локальный указатель: исходная пара ключ/значение.
				const idKeyValue *kv = dict->GetKeyVal( i );
				// [EN] Get key string. / [RU] Получить строку ключа.
				const char *key = kv->GetKey();
				// [EN] Get value string. / [RU] Получить строку значения.
				const char *val = kv->GetValue();
				// [EN] Copy pair into map entity epairs. / [RU] Скопировать пару в epairs сущности карты.
				mapent->epairs.Set( key, val );
			}
		}
	}
}



/*
================
idGameEdit::MapGetUniqueMatchingKeyVals
================
*/
/*
===============
[EN] idGameEdit::MapGetUniqueMatchingKeyVals: scans every map entity and
     collects the string value of epairs key `key` into list[] up to max,
     skipping empty strings; returns count. NOTE original name says "Unique"
     but function does not deduplicate values (duplicates are appended);
     returned pointers point into map entities' stored strings. Editor map
     query for e.g. class/soundgroup enumeration; map data unchanged.
[RU] idGameEdit::MapGetUniqueMatchingKeyVals: проходит все сущности карты и
     собирает строковое значение ключа epairs `key` в list[] до max, пропуская
     пустые строки; возвращает count. ПРИМЕЧАНИЕ: в имени сказано "Unique", но
     функция не убирает дубликаты (повторы добавляются); возвращаемые указатели
     смотрят в строки сущностей карты. Запрос редактора (например, перечень
     class/soundgroup); данные карты не меняет.
@param key [EN] Epairs key to read from each entity / [RU] Ключ epairs для чтения у каждой сущности
@param list [EN] Output array of string pointers / [RU] Выходной массив указателей на строки
@param max [EN] Maximum output entries / [RU] Максимум выходных элементов
@return [EN] Number of collected values / [RU] Число собранных значений
===============
*/
int idGameEdit::MapGetUniqueMatchingKeyVals( const char *key, const char *list[], int max ) const {
	// [EN] Local pointer: level map file. / [RU] Локальный указатель: файл карты.
	idMapFile *mapFile = gameLocal.GetLevelMap();
	// [EN] Local variable: collected count starts 0. / [RU] Локальная переменная: счётчик собранных с 0.
	int count = 0;
	// [EN] Only scan if map exists. / [RU] Сканировать только при наличии карты.
	if ( mapFile ) {
		// [EN] Loop over all map entities. / [RU] Цикл по всем сущностям карты.
		for ( int i = 0; i < mapFile->GetNumEntities(); i++ ) {
			// [EN] Get map entity i pointer. / [RU] Получить указатель сущности карты i.
			idMapEntity *ent = mapFile->GetEntity( i );
			// [EN] Valid entity? / [RU] Сущность существует?
			if ( ent ) {
				// [EN] Read key value string from entity epairs. / [RU] Прочитать строку значения ключа из epairs сущности.
				const char *k = ent->epairs.GetString( key );
				// [EN] Non-NULL, non-empty and list capacity available? / [RU] Не NULL, не пусто и есть место в списке?
				if ( k && *k && count < max ) {
					// [EN] Append string pointer and increment count. / [RU] Добавить указатель строки и увеличить count.
					list[count++] = k;
				}
			}
		}
	}
	// [EN] Return number of values collected. / [RU] Вернуть число собранных значений.
	return count;
}

/*
================
idGameEdit::MapAddEntity
================
*/
/*
===============
[EN] idGameEdit::MapAddEntity: adds a new map entity to the level map file with
     epairs copied from dict: allocates new idMapEntity, copies *dict into
     epairs, calls mapFile->AddEntity(ent). If no map, does nothing. Editor
     map-edit action changing map structure/entities; affects map file data,
     not live game entities until reload.
[RU] idGameEdit::MapAddEntity: добавляет новую сущность карты в файл карты с
     epairs, скопированными из dict: создаёт новый idMapEntity, копирует *dict
     в epairs, вызывает mapFile->AddEntity(ent). Без карты ничего не делает.
     Действие правки карты редактором; меняет структуру/сущности карты, не
     живые сущности до перезагрузки.
@param dict [EN] Spawn key/value dictionary for new map entity / [RU] Словарь ключ/значение для новой сущности карты
===============
*/
void idGameEdit::MapAddEntity( const idDict *dict ) const {
	// [EN] Local pointer: level map file. / [RU] Локальный указатель: файл карты.
	idMapFile *mapFile = gameLocal.GetLevelMap();
	// [EN] Only add if map exists. / [RU] Добавлять только при наличии карты.
	if ( mapFile ) {
		// [EN] Allocate new map entity object. / [RU] Создать новый объект сущности карты.
		idMapEntity *ent = new idMapEntity();
		// [EN] Copy provided spawn arguments into new entity epairs. / [RU] Скопировать переданные аргументы спавна в epairs новой сущности.
		ent->epairs = *dict;
		// [EN] Append new entity to map file. / [RU] Добавить новую сущность в файл карты.
		mapFile->AddEntity( ent );
	}
}

/*
================
idGameEdit::MapRemoveEntity
================
*/
/*
===============
[EN] idGameEdit::MapRemoveEntity: finds map entity by targetname in level map
     file and removes it from map (mapFile->RemoveEntity), if map/name/entity
     exist. Editor map-edit action modifying map entity list, not live game
     entities directly.
[RU] idGameEdit::MapRemoveEntity: находит сущность карты по имени в файле карты
     и удаляет её из карты (mapFile->RemoveEntity), если карта/имя/сущность
     существуют. Действие правки карты редактором; меняет список сущностей
     карты, не живые сущности напрямую.
@param name [EN] Map entity targetname to remove / [RU] Имя удаляемой сущности карты
===============
*/
void idGameEdit::MapRemoveEntity( const char *name ) const {
	// [EN] Local pointer: level map file. / [RU] Локальный указатель: файл карты.
	idMapFile *mapFile = gameLocal.GetLevelMap();
	// [EN] Only remove if map exists. / [RU] Удалять только при наличии карты.
	if ( mapFile ) {
		// [EN] Find map entity by name. / [RU] Найти сущность карты по имени.
		idMapEntity *ent = mapFile->FindEntity( name );
		// [EN] Entity found? / [RU] Сущность найдена?
		if ( ent ) {
			// [EN] Remove entity from map file. / [RU] Удалить сущность из файла карты.
			mapFile->RemoveEntity( ent );
		}
	}
}


/*
================
idGameEdit::MapGetEntitiesMatchignClassWithString
================
*/
/*
===============
[EN] idGameEdit::MapGetEntitiesMatchingClassWithString: scans map entities and
     collects "name" epairs values for entities whose "classname" Icmp matches
     classname parameter (case-insensitive) up to max, returns count.
     If `match` is non-NULL/non-empty, it additionally requires epairs
     "soundgroup" Icmp-equal to `match` (hard-coded key; original function name
     includes typo "Matchign" in banner but parameter is match); otherwise all
     matching-class entities' names are returned. Output pointers refer to
     stored map strings. Editor map query only.
[RU] idGameEdit::MapGetEntitiesMatchingClassWithString: сканирует сущности
     карты и собирает значения epairs "name" для сущностей, у которых
     "classname" Icmp-совпадает с classname (без учёта регистра), до max,
     возвращает count. Если `match` не NULL/не пуст, дополнительно требуется
     epairs "soundgroup" Icmp-равный `match` (жёстко заданный ключ; в баннере
     оригинала опечатка "Matchign", параметр — match); иначе возвращаются имена
     всех сущностей подходящего класса. Указатели ссылаются на строки карты.
     Только запрос редактора.
@param classname [EN] Required classname value / [RU] Требуемое значение classname
@param match [EN] Optional soundgroup match or NULL/empty / [RU] Необязательное совпадение soundgroup или NULL/пусто
@param list [EN] Output array for entity name pointers / [RU] Выходной массив указателей на имена сущностей
@param max [EN] Maximum outputs / [RU] Максимум элементов
@return [EN] Number collected / [RU] Число собранных
===============
*/
int idGameEdit::MapGetEntitiesMatchingClassWithString( const char *classname, const char *match, const char *list[], const int max ) const {
	// [EN] Local pointer: level map file. / [RU] Локальный указатель: файл карты.
	idMapFile *mapFile = gameLocal.GetLevelMap();
	// [EN] Count starts at 0. / [RU] Счётчик начинается с 0.
	int count = 0;
	// [EN] Scan only if map exists. / [RU] Сканировать только при наличии карты.
	if ( mapFile ) {
		// [EN] Local count of map entities. / [RU] Локальное число сущностей карты.
		int entCount = mapFile->GetNumEntities();
		// [EN] Loop over all map entities by index. / [RU] Цикл по всем сущностям карты по индексу.
		for ( int i = 0 ; i < entCount; i++ ) {
			// [EN] Get map entity i. / [RU] Получить сущность карты i.
			idMapEntity *ent = mapFile->GetEntity(i);
			// [EN] Valid entity? / [RU] Сущность существует?
			if (ent) {
				// [EN] Local string: read entity classname epairs. / [RU] Локальная строка: прочитать classname сущности.
				idStr work = ent->epairs.GetString("classname");
				// [EN] Case-insensitive classname match? / [RU] Совпадение classname без учёта регистра?
				if ( work.Icmp( classname ) == 0 ) {
					// [EN] Additional match string provided? / [RU] Задана дополнительная строка match?
					if ( match && *match ) {
						// [EN] Reuse work string: read entity "soundgroup" epairs (hard-coded match field). / [RU] Переиспользовать work: прочитать epairs "soundgroup" (жёстко заданное поле сравнения).
						work = ent->epairs.GetString( "soundgroup" );
						// [EN] Within output limit and soundgroup matches match string? / [RU] В пределах лимита и soundgroup совпадает с match?
						if ( count < max && work.Icmp( match ) == 0 ) {
							// [EN] Store entity "name" epairs string pointer into output list and increment count. / [RU] Записать указатель на строку epairs "name" в список и увеличить count.
							list[count++] = ent->epairs.GetString( "name" );
						}
					// [EN] No match filter: within limit, store entity name pointer. / [RU] Без фильтра match: при наличии места записать имя сущности.
					} else if ( count < max ) {
						// [EN] Append entity "name" string pointer and increment count. / [RU] Добавить указатель строки "name" и увеличить count.
						list[count++] = ent->epairs.GetString( "name" );
					}
				}
			}
		}
	}
	// [EN] Return total matching entity names collected. / [RU] Вернуть число собранных подходящих имён.
	return count;
}


/*
================
idGameEdit::MapEntityTranslate
================
*/
/*
===============
[EN] idGameEdit::MapEntityTranslate: finds map entity by name in level map
     file, reads its "origin" epairs vector (default empty -> zero), adds
     translation vector v, and writes updated origin back via SetVector.
     Editor map-edit action moving a map entity's stored origin (e.g. Radiant
     drag/translate); affects map file data/entities placed from map, not live
     running entities directly.
[RU] idGameEdit::MapEntityTranslate: находит сущность карты по имени в файле
     карты, читает вектор "origin" из epairs (по умолчанию пусто -> ноль),
     прибавляет вектор смещения v и записывает новый origin через SetVector.
     Действие правки карты редактором, двигающее сохранённый origin сущности
     (например, перетаскивание в Radiant); влияет на данные карты/сущности при
     спавне из карты, не на уже работающие живые сущности напрямую.
@param name [EN] Map entity targetname / [RU] Имя сущности карты
@param v [EN] Translation delta vector / [RU] Вектор смещения
===============
*/
void idGameEdit::MapEntityTranslate( const char *name, const idVec3 &v ) const {
	// [EN] Local pointer: level map file. / [RU] Локальный указатель: файл карты.
	idMapFile *mapFile = gameLocal.GetLevelMap();
	// [EN] Need valid map and non-empty name. / [RU] Нужны карта и непустое имя.
	if ( mapFile && name && *name ) {
		// [EN] Find map entity by name. / [RU] Найти сущность карты по имени.
		idMapEntity *mapent = mapFile->FindEntity( name );
		// [EN] Entity found? / [RU] Сущность найдена?
		if ( mapent ) {
			// [EN] Local vector: current map entity origin. / [RU] Локальный вектор: текущий origin сущности карты.
			idVec3 origin;
			// [EN] Read "origin" vector from epairs; empty default leaves zero? (idDict fills default/zero). / [RU] Прочитать вектор "origin" из epairs (пустое значение по умолчанию).
			mapent->epairs.GetVector( "origin", "", origin );
			// [EN] Add translation delta to origin. / [RU] Прибавить смещение к origin.
			origin += v;
			// [EN] Store updated origin back to map entity epairs. / [RU] Записать обновлённый origin обратно в epairs сущности карты.
			mapent->epairs.SetVector( "origin", origin );
		}
	}
}
