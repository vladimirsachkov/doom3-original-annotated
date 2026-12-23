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

#ifndef __CLIP_H__
#define __CLIP_H__

// ===========================================================================
// [EN] File overview (Clip.h): declares the collision/clipping layer of the game.
//      idClipModel is a shape owned by an entity or physics object (a trace model,
//      a collision model loaded from the map, or a render model whose mesh is
//      traced). idClip (one instance: gameLocal.clip) is the collision world: it
//      keeps a BSP-style tree of axis-aligned "clip sectors" over the map bounds,
//      links every active clip model into the leaves its world bounds overlap and
//      answers translation/rotation/motion traces, contact collection, contents
//      queries and debug drawing. The original English banner below says:
//      "Handles collision detection with the world and between physics objects."
//      [RU] Обзор файла (Clip.h): объявляет слой столкновений/клиппинга игры.
//      idClipModel — это форма, принадлежащая сущности или физическому объекту
//      (trace-модель, collision-модель, загруженная из карты, либо render-модель,
//      чья сетка трассируется). idClip (один экземпляр: gameLocal.clip) — это
//      мир столкновений: он хранит BSP-подобное дерево осевых «клип-секторов»
//      над границами карты, привязывает каждую активную клип-модель к листьям,
//      с которыми пересекаются её мировые границы, и выполняет трассировки
//      перемещения/вращения/движения, сбор контактов, запросы contents и
//      отладочную отрисовку. Оригинальный английский баннер ниже гласит:
//      «Обрабатывает обнаружение столкновений с миром и между физическими
//      объектами».
//
//      Terms / Термины:
//      - clip model (idClipModel): registered collision shape. / зарегистрированная
//        форма для столкновений.
//      - trace model (idTraceModel): convex shape built in code from polygons/edges
//        (box, cylinder, etc.), stored in a shared ref-counted cache.
//        [RU] trace-модель: выпуклая форма из кода (коробка, цилиндр и т.п.),
//        хранится в общем кэше со счётчиком ссылок.
//      - collision model (cmHandle_t): brush/BSP geometry loaded by the collision
//        model manager (neo/cm), usually coming from the .map file.
//        [RU] collision-модель: геометрия брашей/BSP из менеджера столкновений
//        (neo/cm), обычно загружается из .map-файла.
//      - render model: an entity's visual mesh in the render world (gameRenderWorld);
//        collisions against it use gameRenderWorld->ModelTrace, not neo/cm.
//        [RU] render-модель: визуальная сетка сущности в render-мире
//        (gameRenderWorld); столкновения с ней идут через gameRenderWorld->ModelTrace,
//        а не через neo/cm.
//      - contents / contentMask: bit flags (CONTENTS_SOLID, CONTENTS_BODY,
//        CONTENTS_TRIGGER, ...) describing what a shape "is" and what a query hits.
//        [RU] contents / contentMask: битовые флаги (CONTENTS_SOLID, CONTENTS_BODY,
//        CONTENTS_TRIGGER, ...), описывающие, чем является форма и что ищет запрос.
//      - passEntity: entity (often the mover itself) excluded from a query together
//        with missiles it owns, so a trace does not hit its own owner.
//        [RU] passEntity: сущность (обычно сам движущийся объект), исключаемая из
//        запроса вместе с её снарядами, чтобы трассировка не била в собственного
//        владельца.
// ===========================================================================
/*
===============================================================================

  Handles collision detection with the world and between physics objects.

===============================================================================
*/

// [EN] Macros converting between the clip-model id stored in contactInfo_t.id and
//      an md5 joint handle (jointHandle_t) of a render model. Render-model hits
//      encode the hit joint as a negative model id: valid ids (>= 0) become
//      INVALID_JOINT, any id < 0 maps to joint (-1 - id). Reverse conversion is
//      the second macro. Original macros are untouched.
// [RU] Макросы преобразования между id клип-модели в contactInfo_t.id и хендлом
//      сустава md5 (jointHandle_t) render-модели. Попадание в render-модель
//      кодирует сустав отрицательным id модели: корректные id (>= 0) дают
//      INVALID_JOINT, а id < 0 превращается в сустав (-1 - id). Обратное
//      преобразование — второй макрос. Оригинальные макросы не изменены.
#define CLIPMODEL_ID_TO_JOINT_HANDLE( id )	( ( id ) >= 0 ? INVALID_JOINT : ((jointHandle_t) ( -1 - id )) )
// [EN] Reverse of the macro above: jointHandle_t -> negative clip-model id
//      (-1 - id). Used when a render-model trace stores the hit joint in the clip
//      model's id field. [RU] Обратное к макросу выше: jointHandle_t -> отрицательный
//      id клип-модели (-1 - id). Используется, когда трассировка по render-модели
//      сохраняет поражённый сустав в поле id клип-модели.
#define JOINT_HANDLE_TO_CLIPMODEL_ID( id )	( -1 - id )

// [EN] Forward declarations: these classes are only used through pointers and
//      references in this header, so their full definitions can stay in other
//      headers (idClip and idClipModel are friends and need each other's members).
// [RU] Предварительные объявления: в этом заголовке эти классы используются
//      только через указатели и ссылки, поэтому их полные определения остаются в
//      других заголовках (idClip и idClipModel — друзья и обращаются к закрытым
//      полям друг друга).
class idClip;
class idClipModel;
class idEntity;


//===============================================================
//
//	idClipModel
//
//===============================================================

/*
===============================================================================

	[EN] idClipModel: the collision shape attached to an entity (or physics
	     object). A clip model is always exactly one of:
	       * trace model    (traceModelIndex != -1) - convex idTraceModel kept in a
	         global ref-counted cache (idClipModel::AllocTraceModel);
	       * collision model (collisionModelHandle != 0) - brush/BSP model loaded by
	         collisionModelManager (neo/cm);
	       * render model   (renderModelHandle != -1) - mesh of a render entity;
	         it is traced exactly through gameRenderWorld->ModelTrace.
	     Lifecycle: usually created by idPhysics::SetClipModel() (which takes
	     ownership and later `delete`s it, e.g. idPhysics_Static::~idPhysics_Static)
	     or lives inside idClip as temporaryClipModel/defaultClipModel. An entity
	     fills entity/id/owner, calls Link() to insert the shape into the idClip
	     sector tree, moves it with SetPosition()/Translate()/Rotate() (these unlink
	     it!) and links again. The destructor unlinks and releases its trace-model
	     cache reference; collision/render models are not owned by the clip model.
	     Modders meet clip models through entity physics: SetClipModel(new idClipModel(...), density),
	     GetPhysics()->GetClipModel(), or spawnargs such as "model" / "clipmodel".

	[RU] idClipModel: форма для столкновений, прикреплённая к сущности (или
	     физическому объекту). Клип-модель всегда является ровно одной из:
	       * trace-моделью (traceModelIndex != -1) — выпуклая idTraceModel из
	         глобального кэша со счётчиком ссылок (idClipModel::AllocTraceModel);
	       * collision-моделью (collisionModelHandle != 0) — модель брашей/BSP из
	         collisionModelManager (neo/cm);
	       * render-моделью (renderModelHandle != -1) — сеткой render-сущности;
	         трассируется точно через gameRenderWorld->ModelTrace.
	     Жизненный цикл: обычно создаётся в idPhysics::SetClipModel() (который
	     забирает владение и позже делает `delete`, например
	     idPhysics_Static::~idPhysics_Static) либо лежит внутри idClip как
	     temporaryClipModel/defaultClipModel. Сущность заполняет entity/id/owner,
	     вызывает Link() для вставки формы в дерево секторов idClip, двигает её
	     через SetPosition()/Translate()/Rotate() (они отвязывают модель!) и
	     привязывает снова. Деструктор отвязывает модель и освобождает ссылку на
	     trace-модель в кэше; collision/render-модели клип-модели не принадлежат.
	     Моддеры встречают клип-модели через физику сущностей:
	     SetClipModel(new idClipModel(...), density), GetPhysics()->GetClipModel()
	     или spawnargs вроде "model" / "clipmodel".

===============================================================================
*/
class idClipModel {

	// [EN] idClip is a friend so the clip world can read private fields
	//      (enabled, contents, absBounds, touchCount, traceModelIndex, ...) without
	//      virtual calls during traces. [RU] idClip — друг, чтобы мир столкновений
	//      читал закрытые поля (enabled, contents, absBounds, touchCount,
	//      traceModelIndex, ...) без виртуальных вызовов во время трассировок.
	friend class idClip;

public:
	// [EN] Default constructor: calls Init() and creates an empty, enabled clip
	//      model with CONTENTS_BODY, zero bounds and no shape loaded; entity/id/owner
	//      are NULL/0. [RU] Конструктор по умолчанию: вызывает Init() и создаёт
	//      пустую включённую клип-модель с CONTENTS_BODY, нулевыми границами и без
	//      загруженной формы; entity/id/owner равны NULL/0.
							idClipModel( void );
	// [EN] Constructor from a collision-model name: Init() then LoadModel(name).
	//      @param name [EN] name of a collision model understood by
	//                  collisionModelManager (e.g. a model defined in the map).
	//                  [RU] имя collision-модели, понятное collisionModelManager
	//                  (например, модель, определённая в карте).
	//      [RU] Конструктор по имени collision-модели: Init(), затем LoadModel(name).
							explicit idClipModel( const char *name );
	// [EN] Constructor from a trace model: Init() then LoadModel(trm), which puts
	//      the shape into the shared trace-model cache. contents stays CONTENTS_BODY.
	//      @param trm [EN] convex trace model (box/cylinder/custom) to collide with.
	//                 [RU] выпуклая trace-модель (коробка/цилиндр/своя), с которой
	//                 считаются столкновения.
	//      [RU] Конструктор из trace-модели: Init(), затем LoadModel(trm) —
	//      помещает форму в общий кэш trace-моделей; contents остаётся CONTENTS_BODY.
							explicit idClipModel( const idTraceModel &trm );
	// [EN] Constructor from a render-entity handle: Init(), sets contents to
	//      CONTENTS_RENDERMODEL and calls LoadModel(renderModelHandle) to copy the
	//      render entity's bounds.
	//      @param renderModelHandle [EN] qhandle_t of a render entity in
	//                               gameRenderWorld, or -1 for none.
	//                               [RU] qhandle_t render-сущности в gameRenderWorld
	//                               либо -1, если её нет.
	//      [RU] Конструктор по хендлу render-сущности: Init(), устанавливает
	//      contents = CONTENTS_RENDERMODEL и вызывает LoadModel(renderModelHandle),
	//      копируя границы render-сущности.
							explicit idClipModel( const int renderModelHandle );
	// [EN] Copy constructor: copies all state from *model (entity, id, owner,
	//      origin, axis, bounds, material, contents, handles) and, if the source
	//      uses a trace model, allocates a new cache reference to the same trace
	//      model. The copy starts unlinked (clipLinks = NULL) and with touchCount =
	//      -1. Quirk: does not call Init(); note LoadModel(trm) inside clears
	//      collisionModelHandle/renderModelHandle and then renderModelHandle is
	//      copied again from the source.
	//      @param model [EN] non-NULL clip model to copy.
	//                   [RU] ненулевая клип-модель, которую копируем.
	//      [RU] Конструктор копирования: копирует всё состояние из *model (entity,
	//      id, owner, origin, axis, bounds, material, contents, хендлы) и, если
	//      источник использует trace-модель, берёт новую ссылку в кэше на ту же
	//      trace-модель. Копия создаётся отвязанной (clipLinks = NULL) и с
	//      touchCount = -1. Особенность: Init() не вызывается; LoadModel(trm)
	//      внутри обнуляет collisionModelHandle/renderModelHandle, после чего
	//      renderModelHandle копируется из источника ещё раз.
							explicit idClipModel( const idClipModel *model );
	// [EN] Destructor: unlinks the clip model from the clip sectors and releases
	//      its trace-model cache reference (FreeTraceModel). It does not delete the
	//      collision model (owned by collisionModelManager) or touch the render
	//      entity/material. Original code comment: "make sure the clip model is no
	//      longer linked". [RU] Деструктор: отвязывает клип-модель от секторов и
	//      освобождает ссылку на trace-модель в кэше (FreeTraceModel). Не удаляет
	//      collision-модель (ею владеет collisionModelManager) и не трогает
	//      render-сущность/материал. Оригинальный комментарий: «убедиться, что
	//      клип-модель больше не привязана».
							~idClipModel( void );

	// [EN] Loads a collision model by name into this clip model: clears the render
	//      handle, releases any cached trace model, asks collisionModelManager to
	//      load "name" and, on success, copies its bounds and contents from the
	//      manager. On failure sets bounds to zero and returns false (contents is
	//      left as it was).
	//      @param name [EN] collision model name (map model, "worldMap", etc.).
	//                  [RU] имя collision-модели (модель карты, "worldMap" и т.п.).
	//      @return [EN] true if the collision model was loaded, false otherwise.
	//              [RU] true, если collision-модель загружена, иначе false.
	//      [RU] Загружает collision-модель по имени: сбрасывает render-хендл,
	//      освобождает trace-модель из кэша, просит collisionModelManager
	//      загрузить "name" и при успехе копирует её bounds и contents. При неудаче
	//      обнуляет bounds и возвращает false (contents не меняется).
	bool					LoadModel( const char *name );
	// [EN] Installs a trace model: clears collision/render handles, releases the
	//      previous cached trace model (if any), allocates/gets a cached entry for
	//      trm and copies trm.bounds. Quirk: does not change `contents` (it stays
	//      whatever it was, normally CONTENTS_BODY from Init()).
	//      @param trm [EN] convex trace model to use for this clip model.
	//                 [RU] выпуклая trace-модель для этой клип-модели.
	//      [RU] Устанавливает trace-модель: обнуляет collision/render-хендлы,
	//      освобождает предыдущую trace-модель из кэша, выделяет/находит запись в
	//      кэше для trm и копирует trm.bounds. Особенность: `contents` не меняется
	//      (обычно остаётся CONTENTS_BODY из Init()).
	void					LoadModel( const idTraceModel &trm );
	// [EN] Installs a render model: clears the collision handle, stores
	//      renderModelHandle and, if it is not -1, copies `bounds` from the render
	//      entity returned by gameRenderWorld->GetRenderEntity(). Releases any
	//      cached trace model. Quirk: if the render entity is not found bounds keep
	//      their old value, and `contents` is not modified here (the int constructor
	//      sets CONTENTS_RENDERMODEL before calling this).
	//      @param renderModelHandle [EN] render entity handle or -1.
	//                               [RU] хендл render-сущности или -1.
	//      [RU] Устанавливает render-модель: обнуляет collision-хендл, сохраняет
	//      renderModelHandle и при значении != -1 копирует `bounds` из render-
	//      сущности (gameRenderWorld->GetRenderEntity()). Освобождает trace-модель.
	//      Особенность: если render-сущность не найдена, bounds остаются прежними;
	//      `contents` здесь не меняется (конструктор с int заранее ставит
	//      CONTENTS_RENDERMODEL).
	void					LoadModel( const int renderModelHandle );

	// [EN] Saves this clip model into a savegame: enabled, entity, id, owner, origin,
	//      axis, bounds, absBounds, material, contents, collision model *name*
	//      (resolved again on load), traceModelIndex (index in the trace-model cache
	//      saved by SaveTraceModels), renderModelHandle, linked flag and touchCount.
	//      @param savefile [EN] savegame writer.
	//                      [RU] объект записи сохранения.
	//      [RU] Сохраняет клип-модель в сохранение: enabled, entity, id, owner,
	//      origin, axis, bounds, absBounds, material, contents, *имя* collision-
	//      модели (заново загружается при чтении), traceModelIndex (индекс в кэше,
	//      сохраняемом SaveTraceModels), renderModelHandle, флаг привязки и
	//      touchCount.
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restores this clip model from a savegame written by Save(). Re-resolves
	//      the collision model by its saved name, increments the trace-model cache
	//      refCount if traceModelIndex >= 0 (cache must already be restored by
	//      RestoreTraceModels), ignores the saved renderModelHandle (reset to -1;
	//      it will be set when the model is linked again) and resets clipLinks to
	//      NULL / touchCount to -1. If the model was linked when saved, calls
	//      Link(gameLocal.clip, ...) right away.
	//      @param savefile [EN] savegame reader.
	//                      [RU] объект чтения сохранения.
	//      [RU] Восстанавливает клип-модель из сохранения, записанного Save().
	//      Заново загружает collision-модель по сохранённому имени, увеличивает
	//      refCount trace-модели в кэше при traceModelIndex >= 0 (кэш уже должен
	//      быть восстановлен через RestoreTraceModels), игнорирует сохранённый
	//      renderModelHandle (сбрасывает в -1; он будет установлен при повторной
	//      привязке) и сбрасывает clipLinks в NULL / touchCount в -1. Если модель
	//      была привязана, сразу вызывает Link(gameLocal.clip, ...).
	void					Restore( idRestoreGame *savefile );

	// [EN] Links the clip model into the clip world's sector tree using the already
	//      stored entity, id, origin, axis and bounds. Does nothing if entity is
	//      NULL (asserts in debug) or bounds are cleared; first unlinks if already
	//      linked. Original trailing comment: "must have been linked with an entity
	//      and id before". [RU] Привязывает клип-модель к дереву секторов мира,
	//      используя уже заданные entity, id, origin, axis и bounds. Ничего не
	//      делает при entity == NULL (assert в отладке) или «пустых» bounds; если
	//      модель уже привязана, сначала отвязывает. Оригинальный комментарий:
	//      «до этого должна быть задана сущность и id».
	//      @param clp [EN] clip world (usually gameLocal.clip) whose clipSectors tree
	//                 receives the model. [RU] мир столкновений (обычно
	//                 gameLocal.clip), в дерево секторов которого добавляется модель.
	void					Link( idClip &clp );				// must have been linked with an entity and id before
	// [EN] Convenience overload: stores entity/id/origin/axis, optionally takes a
	//      render model handle (updating renderModelHandle and copying bounds from
	//      its render entity if found) and then calls Link(clp). Note it does not
	//      set contents = CONTENTS_RENDERMODEL when a render handle is passed.
	//      @param clp [EN] clip world to link into; [RU] мир столкновений для привязки.
	//      @param ent [EN] entity owning/using this clip model; [RU] сущность-владелец клип-модели.
	//      @param newId [EN] numeric id distinguishing multiple clip models of the same entity;
	//                   [RU] числовой id для нескольких клип-моделей одной сущности.
	//      @param newOrigin [EN] world-space origin (position) of the model;
	//                       [RU] мировые координаты (позиция) модели.
	//      @param newAxis [EN] world-space orientation matrix (basis rows);
	//                     [RU] мировая матрица ориентации (строки базиса).
	//      @param renderModelHandle [EN] optional render entity handle, or -1;
	//                               [RU] необязательный хендл render-сущности или -1.
	//      [RU] Удобная перегрузка: сохраняет entity/id/origin/axis, при необходимости
	//      принимает render-хендл (обновляет renderModelHandle и копирует bounds из
	//      render-сущности, если она найдена) и вызывает Link(clp). Не выставляет
	//      contents = CONTENTS_RENDERMODEL при переданном render-хендле.
	void					Link( idClip &clp, idEntity *ent, int newId, const idVec3 &newOrigin, const idMat3 &newAxis, int renderModelHandle = -1 );
	// [EN] Removes all sector links of this clip model and frees the clipLink_t
	//      records back to the global block allocator. The shape, bounds and entity
	//      stay intact, so the model can be linked again. Original trailing comment:
	//      "unlink from sectors". [RU] Удаляет все связи клип-модели с секторами и
	//      возвращает записи clipLink_t в глобальный блочный аллокатор. Форма,
	//      bounds и сущность сохраняются, поэтому модель можно привязать снова.
	//      Оригинальный комментарий: «отвязать от секторов».
	void					Unlink( void );						// unlink from sectors
	// [EN] Moves the clip model to a new world origin/orientation. If it is linked,
	//      it is unlinked first; the caller must call Link() again for the new pose
	//      to participate in collision queries. Original trailing comment: "unlinks
	//      the clip model". [RU] Перемещает клип-модель в новые мировые origin/axis.
	//      Если модель привязана, сначала отвязывает; вызывающий код должен снова
	//      вызвать Link(), чтобы новая поза участвовала в запросах столкновений.
	//      Оригинальный комментарий: «отвязывает клип-модель».
	//      @param newOrigin [EN] new world-space position; [RU] новая позиция в мире.
	//      @param newAxis [EN] new world-space orientation; [RU] новая ориентация в мире.
	void					SetPosition( const idVec3 &newOrigin, const idMat3 &newAxis );	// unlinks the clip model
	// [EN] Translates the clip model by a world-space vector; implemented inline
	//      below. Unlinks the model first, so call Link() afterwards. Original
	//      trailing comment: "unlinks the clip model".
	//      @param translation [EN] offset added to origin, world units;
	//                         [RU] смещение, прибавляемое к origin, в мировых юнитах.
	//      [RU] Сдвигает клип-модель на мировой вектор; реализация inline ниже.
	//      Сначала отвязывает модель, поэтому после вызова нужен Link(). Оригинальный
	//      комментарий: «отвязывает клип-модель».
	void					Translate( const idVec3 &translation );							// unlinks the clip model
	// [EN] Rotates the clip model around the rotation's own origin (rotates both
	//      position and orientation); implemented inline below. Unlinks first.
	//      Original trailing comment: "unlinks the clip model".
	//      @param rotation [EN] idRotation (axis, angle, pivot origin) to apply;
	//                      [RU] idRotation (ось, угол, точка вращения) для применения.
	//      [RU] Вращает клип-модель вокруг origin самой ротации (меняются и позиция,
	//      и ориентация); реализация inline ниже. Сначала отвязывает модель.
	//      Оригинальный комментарий: «отвязывает клип-модель».
	void					Rotate( const idRotation &rotation );							// unlinks the clip model
	// [EN] Enables the clip model for collision queries (enabled = true). The model
	//      stays linked if it was linked. Original trailing comment: "enable for
	//      clipping". [RU] Включает клип-модель для запросов столкновений
	//      (enabled = true); модель остаётся привязанной. Оригинальный комментарий:
	//      «включить для клиппинга».
	void					Enable( void );						// enable for clipping
	// [EN] Disables the clip model for collision queries (enabled = false) while
	//      keeping it linked in the sector tree, so re-enabling is cheap. Queries
	//      skip disabled models. Original trailing comment: "keep linked but disable
	//      for clipping". [RU] Отключает клип-модель для запросов столкновений
	//      (enabled = false), оставляя её привязанной к дереву секторов, чтобы
	//      повторное включение было дешёвым. Запросы пропускают отключённые модели.
	//      Оригинальный комментарий: «оставить привязанной, но отключить для клиппинга».
	void					Disable( void );					// keep linked but disable for clipping
	// [EN] Sets the surface material used when a trace model is turned into a
	//      collision model by collisionModelManager->SetupTrmModel (its contents
	//      flags and surface properties come from the material). The pointer is not
	//      owned/copied.
	//      @param m [EN] material pointer (may be NULL); [RU] указатель на материал
	//                 (может быть NULL).
	//      [RU] Задаёт материал поверхности, используемый, когда trace-модель
	//      превращается в collision-модель через SetupTrmModel (флаги contents и
	//      свойства поверхности берутся из материала). Указатель не копируется и
	//      не принадлежит клип-модели.
	void					SetMaterial( const idMaterial *m );
	// [EN] Returns the material previously set by SetMaterial (may be NULL).
	//      @return [EN] surface material pointer; [RU] указатель на материал поверхности.
	//      [RU] Возвращает материал, заданный SetMaterial (может быть NULL).
	const idMaterial *		GetMaterial( void ) const;
	// [EN] Overrides the contents bit mask of this clip model (CONTENTS_SOLID,
	//      CONTENTS_BODY, CONTENTS_RENDERMODEL, CONTENTS_TRIGGER, ...). Used by
	//      entity physics to say what the shape is; queries match against it.
	//      Original trailing comment: "override contents".
	//      @param newContents [EN] new contents bit mask; [RU] новая битовая маска contents.
	//      [RU] Переопределяет битовую маску contents клип-модели (CONTENTS_SOLID,
	//      CONTENTS_BODY, CONTENTS_RENDERMODEL, CONTENTS_TRIGGER, ...). Физика
	//      сущностей задаёт ею «чем является» форма; запросы сопоставляются с ней.
	//      Оригинальный комментарий: «переопределить contents».
	void					SetContents( int newContents );		// override contents
	// [EN] Returns the current contents bit mask of this clip model.
	//      @return [EN] contents bit mask; [RU] битовая маска contents.
	//      [RU] Возвращает текущую битовую маску contents клип-модели.
	int						GetContents( void ) const;
	// [EN] Sets the entity that uses/owns this clip model (stored as a raw pointer;
	//      used for contact c.entityNum and passEntity filtering).
	//      @param newEntity [EN] entity pointer or NULL; [RU] указатель на сущность или NULL.
	//      [RU] Задаёт сущность, использующую эту клип-модель (сырой указатель;
	//      нужен для contactInfo_t.entityNum и фильтрации passEntity).
	void					SetEntity( idEntity *newEntity );
	// [EN] Returns the entity stored on this clip model (may be NULL).
	//      @return [EN] entity pointer; [RU] указатель на сущность.
	//      [RU] Возвращает сущность, записанную в клип-модели (может быть NULL).
	idEntity *				GetEntity( void ) const;
	// [EN] Sets the small numeric id that distinguishes several clip models of the
	//      same entity (e.g. body parts). It is copied into contactInfo_t.id on hit.
	//      [RU] Задаёт числовой id, различающий несколько клип-моделей одной
	//      сущности (например, части тела); при попадании копируется в contactInfo_t.id.
	//      @param newId [EN] new clip-model id; [RU] новый id клип-модели.
	void					SetId( int newId );
	// [EN] Returns the clip-model id set by SetId().
	//      @return [EN] clip-model id; [RU] id клип-модели.
	//      [RU] Возвращает id клип-модели, заданный SetId().
	int						GetId( void ) const;
	// [EN] Sets the "owner" entity of this clip model (e.g. the player who fired a
	//      missile or threw an object). GetTraceClipModels() uses it to avoid
	//      hitting your own projectiles/comparing passOwner.
	//      [RU] Задаёт сущность-«владельца» клип-модели (например, игрока, который
	//      выпустил снаряд или бросил предмет). GetTraceClipModels() использует его,
	//      чтобы не бить в собственные снаряды и сравнивать с passOwner.
	//      @param newOwner [EN] owner entity or NULL; [RU] сущность-владелец или NULL.
	void					SetOwner( idEntity *newOwner );
	// [EN] Returns the owner entity of this clip model (may be NULL).
	//      @return [EN] owner entity pointer; [RU] указатель на сущность-владельца.
	//      [RU] Возвращает сущность-владельца клип-модели (может быть NULL).
	idEntity *				GetOwner( void ) const;
	// [EN] Returns the clip model's local-space axis-aligned bounding box (relative
	//      to origin and oriented by axis). @return [EN] local bounds;
	//      [RU] локальные границы. [RU] Возвращает локальный осевой
	//      ограничивающий бокс клип-модели (относительно origin, ориентируется axis).
	const idBounds &		GetBounds( void ) const;
	// [EN] Returns the last computed world-space AABB (absBounds). It is refreshed
	//      by Link() (rotated bounds or translated bounds, expanded by
	//      vec3_boxEpsilon); after SetPosition()/Translate()/Rotate() it is stale
	//      until the model is linked again. @return [EN] world-space AABB;
	//      [RU] мировой AABB. [RU] Возвращает последний вычисленный мировой AABB
	//      (absBounds). Обновляется в Link() (повёрнутые или сдвинутые bounds плюс
	//      расширение vec3_boxEpsilon); после SetPosition()/Translate()/Rotate()
	//      значение устаревает до новой привязки.
	const idBounds &		GetAbsBounds( void ) const;
	// [EN] Returns the clip model's world-space origin (position in world units).
	//      @return [EN] world origin; [RU] мировые координаты origin.
	//      [RU] Возвращает мировые координаты origin клип-модели (в юнитах мира).
	const idVec3 &			GetOrigin( void ) const;
	// [EN] Returns the clip model's world-space orientation matrix (3 basis rows).
	//      @return [EN] world axis; [RU] мировые оси (матрица ориентации).
	//      [RU] Возвращает мировую матрицу ориентации клип-модели (3 строки базиса).
	const idMat3 &			GetAxis( void ) const;
	// [EN] True if this clip model currently holds a cached trace model
	//      (traceModelIndex != -1). Original trailing comment: "returns true if this
	//      is a trace model". @return [EN] true for trace model; [RU] true для trace-модели.
	//      [RU] True, если клип-модель хранит trace-модель из кэша
	//      (traceModelIndex != -1). Оригинальный комментарий: «возвращает true, если
	//      это trace-модель».
	bool					IsTraceModel( void ) const;			// returns true if this is a trace model
	// [EN] True if this clip model references a render entity
	//      (renderModelHandle != -1). Original trailing comment: "returns true if
	//      this is a render model". @return [EN] true for render model;
	//      [RU] true для render-модели. [RU] True, если клип-модель ссылается на
	//      render-сущность (renderModelHandle != -1). Оригинальный комментарий:
	//      «возвращает true, если это render-модель».
	bool					IsRenderModel( void ) const;		// returns true if this is a render model
	// [EN] True if the model is currently registered in the clip sector tree
	//      (clipLinks != NULL). Original trailing comment: "returns true if the clip
	//      model is linked". @return [EN] true when linked; [RU] true, если привязана.
	//      [RU] True, если модель сейчас зарегистрирована в дереве секторов
	//      (clipLinks != NULL). Оригинальный комментарий: «возвращает true, если
	//      клип-модель привязана».
	bool					IsLinked( void ) const;				// returns true if the clip model is linked
	// [EN] True if the model participates in collision queries (enabled flag).
	//      Original trailing comment: "returns true if enabled for collision
	//      detection". @return [EN] enabled flag; [RU] флаг включённости.
	//      [RU] True, если модель участвует в запросах столкновений (флаг enabled).
	//      Оригинальный комментарий: «возвращает true, если включена для
	//      обнаружения столкновений».
	bool					IsEnabled( void ) const;			// returns true if enabled for collision detection
	// [EN] True if this clip model is a trace model and its cached trace model is
	//      equal to trm (idTraceModel::operator==). False for collision/render
	//      models. @param trm [EN] trace model to compare with;
	//      [RU] trace-модель для сравнения. @return [EN] true on equality;
	//      [RU] true при равенстве. [RU] True, если это trace-модель и её кэшированная
	//      trace-модель равна trm (idTraceModel::operator==). Для collision/render-
	//      моделей — false.
	bool					IsEqual( const idTraceModel &trm ) const;
	// [EN] Returns the collision-model handle (cmHandle_t) that queries pass to
	//      collisionModelManager: the loaded collisionModelHandle when non-zero,
	//      otherwise a temporary trace-model handle created via SetupTrmModel(cached
	//      trace model, material). Render models have no handle (asserts
	//      renderModelHandle == -1); if no shape is loaded it logs a warning (the
	//      original note says this happens in multiplayer on combat models) and
	//      returns 0. Original trailing comment: "returns handle used to collide vs
	//      this model". [RU] Возвращает хендл collision-модели (cmHandle_t), который
	//      запросы передают в collisionModelManager: загруженный collisionModelHandle,
	//      если он ненулевой, иначе временный хендл trace-модели через
	//      SetupTrmModel(кэшированная trace-модель, material). У render-моделей хендла
	//      нет (assert renderModelHandle == -1); если форма не загружена, пишется
	//      предупреждение (оригинальная заметка: так бывает в мультиплеере на боевых
	//      моделях) и возвращается 0. Оригинальный комментарий: «возвращает хендл,
	//      используемый для столкновений с этой моделью».
	//      @return [EN] collision manager handle; [RU] хендл менеджера столкновений.
	cmHandle_t				Handle( void ) const;				// returns handle used to collide vs this model
	// [EN] Returns a pointer to the cached trace model when this is a trace model,
	//      otherwise NULL. The pointer is owned by the global trace-model cache and
	//      stays valid until ClearTraceModelCache/shutdown.
	//      @return [EN] cached trace model or NULL; [RU] кэшированная trace-модель или NULL.
	//      [RU] Возвращает указатель на кэшированную trace-модель, если это
	//      trace-модель, иначе NULL. Указатель принадлежит глобальному кэшу и валиден
	//      до ClearTraceModelCache/завершения.
	const idTraceModel *	GetTraceModel( void ) const;
	// [EN] Computes mass properties for a trace model from the cached volume,
	//      center of mass and inertia tensor (precomputed at density 1 by
	//      AllocTraceModel). Values are in the trace model's local space (not
	//      transformed by origin/axis). Fatal error if this is not a trace model.
	//      @param density [EN] mass per cubic world unit; [RU] масса на кубический юнит мира.
	//      @param mass [EN] output total mass = volume * density; [RU] выходная масса = объём * плотность.
	//      @param centerOfMass [EN] output center of mass in local coordinates;
	//                          [RU] выходной центр масс в локальных координатах.
	//      @param inertiaTensor [EN] output 3x3 inertia tensor scaled by density;
	//                            [RU] выходной тензор инерции 3x3, умноженный на плотность.
	//      [RU] Вычисляет массовые свойства trace-модели по кэшированным объёму,
	//      центру масс и тензору инерции (посчитаны при плотности 1 в
	//      AllocTraceModel). Значения в локальном пространстве trace-модели (без
	//      origin/axis). Если это не trace-модель — фатальная ошибка.
	void					GetMassProperties( const float density, float &mass, idVec3 &centerOfMass, idMat3 &inertiaTensor ) const;

	// [EN] Static helper: asks collisionModelManager to load the named collision
	//      model (with the same `false` flag as LoadModel) and returns its handle
	//      (0 if loading failed). Useful to test whether a model exists.
	//      @param name [EN] collision model name; [RU] имя collision-модели.
	//      @return [EN] handle (0 on failure); [RU] хендл (0 при неудаче).
	//      [RU] Статический помощник: просит collisionModelManager загрузить
	//      указанную collision-модель (с тем же флагом `false`, что и LoadModel) и
	//      возвращает хендл (0 при неудаче). Удобно для проверки наличия модели.
	static cmHandle_t		CheckModel( const char *name );
	// [EN] Static: deletes every trace-model cache entry (`DeleteContents(true)`)
	//      and frees the hash index. After this all traceModelIndex values held by
	//      clip models are dangling, so call only when no clip models use the cache
	//      (shutdown / before RestoreTraceModels rebuilds it).
	//      [RU] Статический метод: удаляет все записи кэша trace-моделей
	//      (`DeleteContents(true)`) и освобождает хеш-индекс. После этого все
	//      traceModelIndex в клип-моделях становятся висячими, поэтому вызывать
	//      только когда кэш никем не используется (завершение / перед пересборкой в
	//      RestoreTraceModels).
	static void				ClearTraceModelCache( void );
	// [EN] Static: rough memory-size estimate of the cache, computed as
	//      traceModelCache.Num() * sizeof(idTraceModel). Quirk: this reports only the
	//      idTraceModel bodies and ignores trmCache_t extra fields (refCount/volume/
	//      centerOfMass/inertiaTensor), list and hash overhead.
	//      @return [EN] estimated bytes; [RU] оценка размера в байтах.
	//      [RU] Статический метод: грубая оценка памяти кэша как
	//      traceModelCache.Num() * sizeof(idTraceModel). Особенность: учитываются
	//      только сами idTraceModel, без дополнительных полей trmCache_t
	//      (refCount/volume/centerOfMass/inertiaTensor), списка и хеша.
	static int				TraceModelCacheSize( void );

	// [EN] Static: writes the whole trace-model cache to the savegame: number of
	//      entries, then for each entry the idTraceModel and its cached volume,
	//      centerOfMass and inertiaTensor. refCounts are not saved (they are
	//      reconstructed when clip models are restored).
	//      @param savefile [EN] savegame writer; [RU] объект записи сохранения.
	//      [RU] Статический метод: записывает весь кэш trace-моделей в сохранение:
	//      число записей, затем для каждой — idTraceModel и кэшированные volume,
	//      centerOfMass, inertiaTensor. Счётчики ссылок не сохраняются (они
	//      восстанавливаются при чтении клип-моделей).
	static void				SaveTraceModels( idSaveGame *savefile );
	// [EN] Static: clears the cache and rebuilds it from the savegame: reads the
	//      count, creates a trmCache_t per entry, reads its trace model and mass
	//      properties, sets refCount = 0 (later incremented by idClipModel::Restore
	//      for each restored clip model) and re-adds the entry to the hash index.
	//      Must run before any idClipModel::Restore.
	//      @param savefile [EN] savegame reader; [RU] объект чтения сохранения.
	//      [RU] Статический метод: очищает кэш и восстанавливает его из сохранения:
	//      читает количество, создаёт trmCache_t на запись, читает trace-модель и
	//      массовые свойства, ставит refCount = 0 (потом idClipModel::Restore
	//      увеличит его для каждой восстановленной клип-модели) и заново добавляет
	//      запись в хеш. Должен выполняться до любого idClipModel::Restore.
	static void				RestoreTraceModels( idRestoreGame *savefile );

private:
	// [EN] enabled: true if the clip model takes part in collision queries. Disabled
	//      models stay linked (see Disable()) but are skipped by
	//      ClipModelsTouchingBounds_r. [RU] enabled: true, если клип-модель
	//      участвует в запросах столкновений. Отключённые модели остаются
	//      привязанными (см. Disable()), но пропускаются в
	//      ClipModelsTouchingBounds_r.
	bool					enabled;				// true if this clip model is used for clipping
	// [EN] entity: the entity using this clip model (raw pointer, not owned). Its
	//      entityNumber is copied into trace/contact results. [RU] entity: сущность,
	//      использующая эту клип-модель (сырой указатель, не владеет). Её
	//      entityNumber копируется в результаты trace/contact.
	idEntity *				entity;					// entity using this clip model
	// [EN] id: small id distinguishing multiple clip models of the same entity;
	//      stored in contactInfo_t.id. For render-model hits TraceRenderModel
	//      overwrites it with the encoded negative joint handle. [RU] id: небольшой
	//      id для нескольких клип-моделей одной сущности; попадает в
	//      contactInfo_t.id. При попадании в render-модель TraceRenderModel
	//      перезаписывает его закодированным отрицательным хендлом сустава.
	int						id;						// id for entities that use multiple clip models
	// [EN] owner: optional owning entity (e.g. player who launched a missile),
	//      checked by GetTraceClipModels to filter self/owned hits. Raw pointer.
	//      [RU] owner: необязательная сущность-владелец (например, игрок,
	//      запустивший снаряд); проверяется в GetTraceClipModels для фильтрации
	//      попаданий в себя/свои снаряды. Сырой указатель.
	idEntity *				owner;					// owner of the entity that owns this clip model
	// [EN] origin: world-space position of the clip model in world units.
	//      [RU] origin: позиция клип-модели в мировых координатах (юнитах мира).
	idVec3					origin;					// origin of clip model
	// [EN] axis: world-space orientation matrix of the clip model (3 basis rows;
	//      mat3_identity means axis-aligned). [RU] axis: мировая матрица ориентации
	//      клип-модели (3 строки базиса; mat3_identity — без поворота).
	idMat3					axis;					// orientation of clip model
	// [EN] bounds: local-space axis-aligned bounding box of the shape (relative to
	//      origin, rotated by axis). For render models copied from renderEntity->bounds.
	//      [RU] bounds: локальный осевой ограничивающий бокс формы (относительно
	//      origin, поворачивается axis). Для render-моделей копируется из
	//      renderEntity->bounds.
	idBounds				bounds;					// bounds
	// [EN] absBounds: cached world-space AABB used for broad-phase sector queries;
	//      recomputed in Link() and expanded by vec3_boxEpsilon. [RU] absBounds:
	//      кэшированный мировой AABB для широкофазных запросов по секторам;
	//      пересчитывается в Link() и расширяется на vec3_boxEpsilon.
	idBounds				absBounds;				// absolute bounds
	// [EN] material: surface material for trace models (passed to
	//      SetupTrmModel when the trace model becomes a temporary collision model);
	//      not owned. [RU] material: материал поверхности trace-моделей (передаётся в
	//      SetupTrmModel, когда trace-модель превращается во временную collision-
	//      модель); не принадлежит клип-модели.
	const idMaterial *		material;				// material for trace models
	// [EN] contents: bit mask of all CONTENTS_* flags describing what the shape is
	//      (CONTENTS_BODY by default, CONTENTS_RENDERMODEL for render models).
	//      Queries test (contents & contentMask). [RU] contents: битовая маска
	//      флагов CONTENTS_*, описывающая, чем является форма (по умолчанию
	//      CONTENTS_BODY, для render-моделей — CONTENTS_RENDERMODEL). Запросы
	//      проверяют (contents & contentMask).
	int						contents;				// all contents ored together
	// [EN] collisionModelHandle: handle of the loaded brush/BSP collision model in
	//      collisionModelManager (0 = none). Combined with renderModelHandle and
	//      traceModelIndex, at most one shape kind is active. [RU]
	//      collisionModelHandle: хендл загруженной collision-модели брашей/BSP в
	//      collisionModelManager (0 = нет). Вместе с renderModelHandle и
	//      traceModelIndex активен не более чем один вид формы.
	cmHandle_t				collisionModelHandle;	// handle to collision model
	// [EN] traceModelIndex: index into the global traceModelCache, or -1 if this is
	//      not a trace model. Holds one cache reference counted by refCount.
	//      [RU] traceModelIndex: индекс в глобальном traceModelCache или -1, если
	//      это не trace-модель. Держит одну ссылку в кэше (счётчик refCount).
	int						traceModelIndex;		// trace model used for collision detection
	// [EN] renderModelHandle: handle of the render entity in gameRenderWorld used
	//      for exact render-mesh collision via TraceRenderModel, or -1 if none.
	//      [RU] renderModelHandle: хендл render-сущности в gameRenderWorld для точных
	//      столкновений по сетке через TraceRenderModel, либо -1.
	int						renderModelHandle;		// render model def handle

	// [EN] clipLinks: head of the singly linked list (via nextLink) of clipLink_t
	//      records that connect this clip model to each leaf sector it overlaps;
	//      NULL means the model is not linked. [RU] clipLinks: голова односвязного
	//      списка (через nextLink) записей clipLink_t, связывающих эту клип-модель с
	//      каждым перекрытым листом-сектором; NULL означает, что модель не привязана.
	struct clipLink_s *		clipLinks;				// links into sectors
	// [EN] touchCount: query stamp (idClip::touchCount) of the last broad-phase
	//      traversal that added this model. Used to avoid adding the same model
	//      twice when it spans several sectors; -1 = never stamped. mutable in
	//      effect because it is updated during const queries. [RU] touchCount:
	//      штамп запроса (idClip::touchCount) последней широкофазной выборки,
	//      добавившей эту модель. Нужен, чтобы не добавлять модель дважды, если она
	//      лежит в нескольких секторах; -1 = ещё не помечалась. Фактически mutable,
	//      т.к. обновляется в const-запросах.
	int						touchCount;

	// [EN] Private helper: resets all fields to the empty-model defaults (enabled,
	//      CONTENTS_BODY, handles 0/-1/-1, clipLinks NULL, touchCount -1, identity
	//      axis, zero bounds/origin). Called by the non-copy constructors.
	//      [RU] Закрытый помощник: сбрасывает все поля в значения пустой модели
	//      (enabled, CONTENTS_BODY, хендлы 0/-1/-1, clipLinks NULL, touchCount -1,
	//      единичная axis, нулевые bounds/origin). Вызывается обычными конструкторами.
	void					Init( void );			// initialize
	// [EN] Recursive worker of Link(): descends the clip-sector tree with
	//      absBounds, recursing into both children when the box straddles a split
	//      plane, and prepends a clipLink_t to every leaf reached.
	//      @param node [EN] current sector tree node (root = clp.clipSectors);
	//                  [RU] текущий узел дерева секторов (корень = clp.clipSectors).
	//      [RU] Рекурсивный помощник Link(): спускается по дереву секторов с
	//      absBounds, при пересечении плоскости раздела заходит в оба поддерева и
	//      добавляет clipLink_t в начало списка каждого достигнутого листа.
	void					Link_r( struct clipSector_s *node );

	// [EN] Static: returns the cache index for an equal trace model or inserts a new
	//      cache entry (computing mass properties at density 1 and setting refCount
	//      = 1); existing entries just get refCount++.
	//      @param trm [EN] trace model to cache; [RU] trace-модель для кэширования.
	//      @return [EN] index in traceModelCache; [RU] индекс в traceModelCache.
	//      [RU] Статический метод: возвращает индекс в кэше для равной trace-модели
	//      или добавляет новую запись (считает массовые свойства при плотности 1 и
	//      ставит refCount = 1); существующей записи просто увеличивает refCount.
	static int				AllocTraceModel( const idTraceModel &trm );
	// [EN] Static: releases one reference to a cached trace model (refCount--).
	//      Out-of-range index or refCount <= 0 logs a warning and returns; the entry
	//      itself is never freed here (only ClearTraceModelCache frees memory).
	//      @param traceModelIndex [EN] index returned earlier by AllocTraceModel;
	//                             [RU] индекс, ранее возвращённый AllocTraceModel.
	//      [RU] Статический метод: освобождает одну ссылку на trace-модель в кэше
	//      (refCount--). Некорректный индекс или refCount <= 0 дают предупреждение и
	//      выход; сама запись здесь не удаляется (память освобождает только
	//      ClearTraceModelCache).
	static void				FreeTraceModel( int traceModelIndex );
	// [EN] Static: returns &traceModelCache[traceModelIndex]->trm. No bounds check
	//      is done — the index must come from AllocTraceModel or a valid savegame.
	//      @param traceModelIndex [EN] valid cache index; [RU] корректный индекс кэша.
	//      @return [EN] mutable pointer to the cached trace model; [RU] изменяемый
	//      указатель на кэшированную trace-модель. [RU] Статический метод:
	//      возвращает &traceModelCache[traceModelIndex]->trm. Проверки границ нет —
	//      индекс должен быть из AllocTraceModel или корректного сохранения.
	static idTraceModel *	GetCachedTraceModel( int traceModelIndex );
	// [EN] Static: computes a hash key from the trace model type, vertex/edge/polygon
	//      counts and the first bounds corner coordinates (FloatHash). Used as a
	//      bucket index in traceModelHash; collisions are resolved by operator==.
	//      @param trm [EN] trace model to hash; [RU] trace-модель для хеширования.
	//      @return [EN] hash key; [RU] хеш-ключ.
	//      [RU] Статический метод: вычисляет хеш-ключ по типу trace-модели, числу
	//      вершин/рёбер/полигонов и координатам первого угла bounds (FloatHash).
	//      Используется как индекс корзины в traceModelHash; коллизии разрешаются
	//      сравнением operator==.
	static int				GetTraceModelHashKey( const idTraceModel &trm );
};


// [EN] ID_INLINE Translate: moves the model by translation. Unlink() first because
//      the model's absBounds/sector links become invalid when origin changes; this
//      method does NOT link again (caller must Link()). origin is a world-space
//      position, translation is in world units.
//      @param translation [EN] offset added to origin; [RU] смещение к origin.
// [RU] ID_INLINE Translate: сдвигает модель на translation. Сначала Unlink(), так
//      как при смене origin absBounds и связи с секторами устаревают; заново метод
//      НЕ привязывает (нужен Link()). origin — мировая позиция, translation — в
//      мировых юнитах.
ID_INLINE void idClipModel::Translate( const idVec3 &translation ) {
	Unlink();
	origin += translation;
}

// [EN] ID_INLINE Rotate: rotates both the position (origin *= rotation rotates the
//      origin point around the rotation's own origin) and the orientation
//      (axis *= rotation.ToMat3()). Unlinks first and leaves the model unlinked;
//      caller must Link() again. Note the order: origin is rotated, then axis is
//      post-multiplied by the rotation matrix.
//      @param rotation [EN] rotation (axis + angle + pivot) to apply;
//                      [RU] вращение (ось + угол + центр) для применения.
// [RU] ID_INLINE Rotate: вращает и позицию (origin *= rotation поворачивает точку
//      origin вокруг центра самой ротации), и ориентацию (axis *= rotation.ToMat3()).
//      Сначала отвязывает модель и оставляет её отвязанной; нужен повторный Link().
//      Порядок: сначала поворачивается origin, затем axis умножается справа на
//      матрицу вращения.
ID_INLINE void idClipModel::Rotate( const idRotation &rotation ) {
	Unlink();
	origin *= rotation;
	axis *= rotation.ToMat3();
}

// [EN] ID_INLINE Enable: re-enables the clip model for collision queries (sets
//      enabled = true). It stays linked if it was linked. [RU] ID_INLINE Enable:
//      снова включает клип-модель в запросах столкновений (enabled = true).
//      Остаётся привязанной, если была привязана.
ID_INLINE void idClipModel::Enable( void ) {
	enabled = true;
}

// [EN] ID_INLINE Disable: excludes the clip model from collision queries without
//      unlinking it (enabled = false). Broad-phase traversal still sees its sector
//      links and skips it by the enabled check. [RU] ID_INLINE Disable: исключает
//      клип-модель из запросов столкновений без отвязывания (enabled = false).
//      Широкофазный обход всё ещё видит её связи с секторами и пропускает по
//      проверке enabled.
ID_INLINE void idClipModel::Disable( void ) {
	enabled = false;
}

// [EN] ID_INLINE SetMaterial: stores the material pointer used by
//      SetupTrmModel for trace models (not owned).
//      @param m [EN] material pointer; [RU] указатель на материал.
// [RU] ID_INLINE SetMaterial: сохраняет указатель материала, используемый
//      SetupTrmModel для trace-моделей (не принадлежит модели).
ID_INLINE void idClipModel::SetMaterial( const idMaterial *m ) {
	material = m;
}

// [EN] ID_INLINE GetMaterial: returns the stored material pointer (may be NULL).
//      @return [EN] material pointer; [RU] указатель на материал.
// [RU] ID_INLINE GetMaterial: возвращает сохранённый указатель материала (может
//      быть NULL).
ID_INLINE const idMaterial * idClipModel::GetMaterial( void ) const {
	return material;
}

// [EN] ID_INLINE SetContents: sets the CONTENTS_* bit mask of the model.
//      @param newContents [EN] new contents bit mask; [RU] новая маска contents.
// [RU] ID_INLINE SetContents: задаёт битовую маску CONTENTS_* модели.
ID_INLINE void idClipModel::SetContents( int newContents ) {
	contents = newContents;
}

// [EN] ID_INLINE GetContents: returns the CONTENTS_* bit mask.
//      @return [EN] contents bit mask; [RU] битовая маска contents.
// [RU] ID_INLINE GetContents: возвращает битовую маску CONTENTS_*.
ID_INLINE int idClipModel::GetContents( void ) const {
	return contents;
}

// [EN] ID_INLINE SetEntity: stores the entity using this clip model (raw pointer).
//      @param newEntity [EN] entity pointer or NULL; [RU] сущность или NULL.
// [RU] ID_INLINE SetEntity: сохраняет сущность-пользователя клип-модели (сырой
//      указатель).
ID_INLINE void idClipModel::SetEntity( idEntity *newEntity ) {
	entity = newEntity;
}

// [EN] ID_INLINE GetEntity: returns the stored entity pointer (may be NULL).
//      @return [EN] entity pointer; [RU] указатель на сущность.
// [RU] ID_INLINE GetEntity: возвращает сохранённый указатель на сущность (может
//      быть NULL).
ID_INLINE idEntity *idClipModel::GetEntity( void ) const {
	return entity;
}

// [EN] ID_INLINE SetId: stores the clip-model id used in contactInfo_t.id.
//      @param newId [EN] new id; [RU] новый id.
// [RU] ID_INLINE SetId: сохраняет id клип-модели, попадающий в contactInfo_t.id.
ID_INLINE void idClipModel::SetId( int newId ) {
	id = newId;
}

// [EN] ID_INLINE GetId: returns the clip-model id.
//      @return [EN] id; [RU] id.
// [RU] ID_INLINE GetId: возвращает id клип-модели.
ID_INLINE int idClipModel::GetId( void ) const {
	return id;
}

// [EN] ID_INLINE SetOwner: stores the owner entity (e.g. missile owner) used for
//      passEntity filtering. @param newOwner [EN] owner entity or NULL;
//      [RU] сущность-владелец или NULL. [RU] ID_INLINE SetOwner: сохраняет
//      сущность-владельца (например, владельца снаряда), используемую при
//      фильтрации passEntity.
ID_INLINE void idClipModel::SetOwner( idEntity *newOwner ) {
	owner = newOwner;
}

// [EN] ID_INLINE GetOwner: returns the owner entity pointer (may be NULL).
//      @return [EN] owner entity or NULL; [RU] сущность-владелец или NULL.
// [RU] ID_INLINE GetOwner: возвращает указатель на сущность-владельца (может быть
//      NULL).
ID_INLINE idEntity *idClipModel::GetOwner( void ) const {
	return owner;
}

// [EN] ID_INLINE GetBounds: returns the local-space bounding box by const
//      reference. @return [EN] local bounds; [RU] локальные границы.
// [RU] ID_INLINE GetBounds: возвращает локальный ограничивающий бокс по const-
//      ссылке.
ID_INLINE const idBounds &idClipModel::GetBounds( void ) const {
	return bounds;
}

// [EN] ID_INLINE GetAbsBounds: returns the cached world-space AABB (valid after
//      the last Link()). @return [EN] world-space absBounds; [RU] мировой absBounds.
// [RU] ID_INLINE GetAbsBounds: возвращает кэшированный мировой AABB (актуален
//      после последнего Link()).
ID_INLINE const idBounds &idClipModel::GetAbsBounds( void ) const {
	return absBounds;
}

// [EN] ID_INLINE GetOrigin: returns world-space origin by const reference.
//      @return [EN] world origin; [RU] мировые координаты origin.
// [RU] ID_INLINE GetOrigin: возвращает мировые координаты origin по const-ссылке.
ID_INLINE const idVec3 &idClipModel::GetOrigin( void ) const {
	return origin;
}

// [EN] ID_INLINE GetAxis: returns world-space orientation matrix by const
//      reference. @return [EN] world axis; [RU] мировые оси.
// [RU] ID_INLINE GetAxis: возвращает мировую матрицу ориентации по const-ссылке.
ID_INLINE const idMat3 &idClipModel::GetAxis( void ) const {
	return axis;
}

// [EN] ID_INLINE IsRenderModel: true when renderModelHandle != -1.
//      @return [EN] true for a render model; [RU] true для render-модели.
// [RU] ID_INLINE IsRenderModel: true, когда renderModelHandle != -1.
ID_INLINE bool idClipModel::IsRenderModel( void ) const {
	return ( renderModelHandle != -1 );
}

// [EN] ID_INLINE IsTraceModel: true when traceModelIndex != -1.
//      @return [EN] true for a trace model; [RU] true для trace-модели.
// [RU] ID_INLINE IsTraceModel: true, когда traceModelIndex != -1.
ID_INLINE bool idClipModel::IsTraceModel( void ) const {
	return ( traceModelIndex != -1 );
}

// [EN] ID_INLINE IsLinked: true when clipLinks != NULL (model is registered in
//      the clip sectors). @return [EN] true if linked; [RU] true, если привязана.
// [RU] ID_INLINE IsLinked: true, когда clipLinks != NULL (модель зарегистрирована
//      в секторах).
ID_INLINE bool idClipModel::IsLinked( void ) const {
	return ( clipLinks != NULL );
}

// [EN] ID_INLINE IsEnabled: returns the enabled flag.
//      @return [EN] true if enabled; [RU] true, если включена.
// [RU] ID_INLINE IsEnabled: возвращает флаг enabled.
ID_INLINE bool idClipModel::IsEnabled( void ) const {
	return enabled;
}

// [EN] ID_INLINE IsEqual: true if this is a trace model and the cached trace model
//      equals trm (idTraceModel::operator==). False for render/collision models.
//      @param trm [EN] trace model to compare with; [RU] trace-модель для сравнения.
//      @return [EN] true if equal; [RU] true при равенстве.
// [RU] ID_INLINE IsEqual: true, если это trace-модель и кэшированная trace-модель
//      равна trm (idTraceModel::operator==). Для render/collision-моделей — false.
ID_INLINE bool idClipModel::IsEqual( const idTraceModel &trm ) const {
	return ( traceModelIndex != -1 && *GetCachedTraceModel( traceModelIndex ) == trm );
}

// [EN] ID_INLINE GetTraceModel: returns NULL when this is not a trace model,
//      otherwise the cached idTraceModel pointer. Note the return type is const
//      idTraceModel*, and the cached object itself lives in the global cache.
//      @return [EN] cached trace model or NULL; [RU] кэшированная trace-модель или NULL.
// [RU] ID_INLINE GetTraceModel: возвращает NULL, если это не trace-модель, иначе
//      указатель на кэшированную idTraceModel. Тип возврата const idTraceModel*,
//      сам объект живёт в глобальном кэше.
ID_INLINE const idTraceModel *idClipModel::GetTraceModel( void ) const {
	if ( !IsTraceModel() ) {
		return NULL;
	}
	return idClipModel::GetCachedTraceModel( traceModelIndex );
}


//===============================================================
//
//	idClip
//
//===============================================================

/*
===============================================================================

	[EN] idClip: the game's collision world / broad-phase + query dispatcher.
	     There is one long-lived instance in gameLocal.clip. It owns:
	       * clipSectors - preallocated BSP tree of MAX_SECTORS nodes splitting
	         worldBounds along the longest axis down to MAX_SECTOR_DEPTH; each leaf
	         holds a list of clipLink_t entries for models overlapping it;
	       * temporaryClipModel - scratch clip model used by TraceBounds();
	       * defaultClipModel - small built-in cube trace model (16x16x16 units).
	     Lifecycle: constructed with gameLocal; Init() after the world map is
	     loaded ("worldMap" collision model defines worldBounds); Shutdown() when
	     the map is torn down. Queries are const and not re-entrant (touchCount is
	     a mutable query stamp): temporaryClipModel is shared, so TraceBounds() must
	     not be called recursively or from multiple threads.
	     Modders: gameLocal.clip.Translation(...) for bullet/line/sweep tests,
	     TracePoint/TraceBounds, Contents for water/trigger checks, etc.

	[RU] idClip: мир столкновений игры — широкофазный фильтр и диспетчер
	     запросов. В игре один долгоживущий экземпляр gameLocal.clip. Ему
	     принадлежат:
	       * clipSectors — заранее выделенное BSP-дерево из MAX_SECTORS узлов,
	         делящее worldBounds по самой длинной оси до глубины MAX_SECTOR_DEPTH;
	         каждый лист хранит список clipLink_t для перекрывающих его моделей;
	       * temporaryClipModel — рабочая клип-модель для TraceBounds();
	       * defaultClipModel — встроенная маленькая cube trace-модель (16x16x16
	         юнитов).
	     Жизненный цикл: создаётся вместе с gameLocal; Init() после загрузки карты
	     (collision-модель "worldMap" задаёт worldBounds); Shutdown() при выгрузке
	     карты. Запросы const и не реентерабельны (touchCount — изменяемый штамп
	     запроса): temporaryClipModel общий, поэтому TraceBounds() нельзя вызывать
	     рекурсивно или из нескольких потоков.
	     Моддерам: gameLocal.clip.Translation(...) для пуль/лучей/свипов,
	     TracePoint/TraceBounds, Contents для проверки воды/триггеров и т.д.

===============================================================================
*/
class idClip {

	// [EN] idClipModel is a friend because Link()/Unlink()/Link_r() directly manage
	//      the link records stored in clipSectors. [RU] idClipModel — друг, так как
	//      Link()/Unlink()/Link_r() напрямую работают с записями связей в
	//      clipSectors.
	friend class idClipModel;

public:
	// [EN] Constructor: zeros the sector pointer/counters and worldBounds. Quirk:
	//      touchCount is NOT initialized here (Init() sets it to -1), so the object
	//      must not be queried before Init(). The two embedded clip models are
	//      default-constructed before this body runs.
	//      [RU] Конструктор: обнуляет указатель на секторы, счётчики и worldBounds.
	//      Особенность: touchCount здесь НЕ инициализируется (Init() ставит -1),
	//      поэтому до Init() запросы выполнять нельзя. Две встроенные клип-модели
	//      конструируются по умолчанию до входа в тело конструктора.
							idClip( void );

	// [EN] Initializes the clip world for a freshly loaded map: allocates the
	//      MAX_SECTORS sector array, loads the "worldMap" collision model to obtain
	//      worldBounds, builds the sector tree, creates the default 16x16x16 box
	//      clip model, resets stats and sets touchCount = -1. (Calling it twice
	//      without Shutdown leaks the previous clipSectors array in the original.)
	//      [RU] Инициализирует мир столкновений для загруженной карты: выделяет
	//      массив из MAX_SECTORS секторов, загружает collision-модель "worldMap" для
	//      получения worldBounds, строит дерево секторов, создаёт стандартную
	//      клип-модель-коробку 16x16x16, сбрасывает статистику и ставит
	//      touchCount = -1. (Повторный вызов без Shutdown в оригинале утекает прежний
	//      массив clipSectors.)
	void					Init( void );
	// [EN] Tears down the clip world on map unload: deletes clipSectors, releases
	//      the cached trace models of temporaryClipModel and defaultClipModel, and
	//      calls clipLinkAllocator.Shutdown() to free all clipLink_t blocks. It
	//      assumes all other clip models have already been unlinked/destroyed and the
	//      trace-model cache still exists.
	//      [RU] Разбирает мир столкновений при выгрузке карты: удаляет clipSectors,
	//      освобождает trace-модели temporaryClipModel и defaultClipModel и вызывает
	//      clipLinkAllocator.Shutdown() для освобождения всех блоков clipLink_t.
	//      Предполагает, что остальные клип-модели уже отвязаны/удалены, а кэш
	//      trace-моделей ещё существует.
	void					Shutdown( void );

	// clip versus the rest of the world
	// [EN] Translation: sweeps the given trace model (or a point when mdl == NULL)
	//      from start to end through the world and all non-pass entities; returns
	//      true if anything was hit (results.fraction < 1.0). The world is tested
	//      first and immediately returns true if blocked at fraction 0. passEntity
	//      (and missiles it owns) are skipped; render models are first rejected by
	//      their expanded AABB and then traced exactly. Original nearby comment:
	//      "clip versus the rest of the world".
	//      @param results [EN] output trace: fraction 0..1, endpos, endAxis, contact;
	//                     [RU] выходная трассировка: fraction 0..1, endpos, endAxis, контакт.
	//      @param start [EN] start position of the shape/point in world space;
	//                   [RU] начальная позиция формы/точки в мире.
	//      @param end [EN] requested end position (world units); [RU] желаемая конечная позиция.
	//      @param mdl [EN] clip model whose trace model is swept, or NULL for point;
	//                 [RU] клип-модель, чья trace-модель движется, или NULL для точки.
	//      @param trmAxis [EN] orientation of the moved trace model; [RU] ориентация движимой trace-модели.
	//      @param contentMask [EN] bit mask of contents to collide with; [RU] маска contents для столкновений.
	//      @param passEntity [EN] entity to ignore (with its owned projectiles), may be NULL;
	//                        [RU] игнорируемая сущность (и её снаряды), может быть NULL.
	//      @return [EN] true if blocked before reaching end; [RU] true, если движение прервано до end.
	//      [RU] Translation: свип trace-модели (или точки при mdl == NULL) из start в
	//      end по миру и всем сущностям, кроме passEntity; возвращает true при
	//      попадании (results.fraction < 1.0). Сначала проверяется мир, и при
	//      блокировке на fraction 0 сразу возвращается true. passEntity (и её
	//      снаряды) пропускаются; render-модели отсеиваются по расширенному AABB, а
	//      затем трассируются точно. Оригинальный комментарий рядом: «клип против
	//      остального мира».
	bool					Translation( trace_t &results, const idVec3 &start, const idVec3 &end,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity );
	// [EN] Rotation: rotates the trace model (or point) around rotation's origin
	//      starting at start, against world and non-pass entities. Returns true if
	//      blocked before completing the rotation. Render models are never tested
	//      for rotation (broad-phase candidates with renderModelHandle != -1 are
	//      skipped).
	//      @param results [EN] output rotation trace (fraction/endpos/endAxis/contact);
	//                     [RU] выходная трассировка вращения.
	//      @param start [EN] pivot/start position of the rotation in world space;
	//                   [RU] начальная позиция (центр вращения).
	//      @param rotation [EN] rotation to apply (axis, angle, origin); [RU] применяемое вращение.
	//      @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
	//      @param trmAxis [EN] orientation of the rotated trace model; [RU] ориентация вращаемой trace-модели.
	//      @param contentMask [EN] contents bit mask to collide with; [RU] маска contents для столкновений.
	//      @param passEntity [EN] entity ignored by the query, may be NULL; [RU] игнорируемая сущность или NULL.
	//      @return [EN] true if rotation was blocked; [RU] true, если вращение заблокировано.
	//      [RU] Rotation: вращает trace-модель (или точку) вокруг origin ротации из
	//      позиции start против мира и сущностей кроме passEntity. Возвращает true,
	//      если вращение не удалось завершить. Render-модели при вращении не
	//      проверяются (кандидаты с renderModelHandle != -1 пропускаются).
	bool					Rotation( trace_t &results, const idVec3 &start, const idRotation &rotation,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity );
	// [EN] Motion: combined translation start->end followed by rotation around the
	//      reached end position. Falls back to pure Rotation/Translation for
	//      degenerate cases and returns false immediately for no motion. Returns
	//      true if either phase hit something; the resulting results combine the
	//      translation and rotation traces (original code chooses the rotational
	//      trace if it hit, else the translational one, takes endAxis from the
	//      rotation phase and sets fraction = Max(translation fraction, rotation
	//      fraction)).
	//      @param results [EN] output trace; [RU] выходная трассировка.
	//      @param start [EN] start position (must equal rotation.GetOrigin()); [RU] начальная позиция (= origin ротации).
	//      @param end [EN] end position of the translation phase; [RU] конечная позиция фазы перемещения.
	//      @param rotation [EN] rotation applied after translating; [RU] вращение после перемещения.
	//      @param mdl [EN] clip model or NULL for a point (point ignores rotation);
	//                 [RU] клип-модель или NULL для точки (точка игнорирует вращение).
	//      @param trmAxis [EN] initial orientation; [RU] начальная ориентация.
	//      @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
	//      @param passEntity [EN] entity ignored by the query, may be NULL; [RU] игнорируемая сущность или NULL.
	//      @return [EN] true if translation or rotation was blocked; [RU] true, если перемещение или вращение заблокировано.
	//      [RU] Motion: совместное перемещение start->end с последующим вращением
	//      вокруг достигнутой конечной позиции. В вырожденных случаях вызывает
	//      чистые Rotation/Translation, при отсутствии движения сразу возвращает
	//      false. Возвращает true, если сработала любая из фаз; результаты
	//      комбинируют трассировки перемещения и вращения (оригинал берёт
	//      вращательную при попадании, иначе поступательную, endAxis — из фазы
	//      вращения, fraction = Max(fraction перемещения, fraction вращения)).
	bool					Motion( trace_t &results, const idVec3 &start, const idVec3 &end, const idRotation &rotation,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity );
	// [EN] Contacts: collects contact points found while moving the trace model
	//      along dir for distance depth, against the world and non-pass entities.
	//      Render models are skipped. World contacts are written first with
	//      entityNum = ENTITYNUM_WORLD and id = 0; then each candidate entity adds
	//      its contacts with entityNum/id of its clip model. Stops when maxContacts
	//      entries are stored. Returns the number of contacts written.
	//      @param contacts [EN] output array of maxContacts contactInfo_t entries;
	//                      [RU] выходной массив из maxContacts записей contactInfo_t.
	//      @param maxContacts [EN] capacity of contacts; [RU] ёмкость массива contacts.
	//      @param start [EN] starting position of the trace model (world space);
	//                   [RU] начальная позиция trace-модели (мир).
	//      @param dir [EN] idVec6: SubVec3(0) is movement direction, SubVec3(1) is
	//                 reserved for rotation (unimplemented in collision manager);
	//                 [RU] idVec6: SubVec3(0) — направление движения, SubVec3(1)
	//                 зарезервирован под вращение (не реализовано в менеджере).
	//      @param depth [EN] translation distance along dir.SubVec3(0); [RU] длина перемещения вдоль dir.SubVec3(0).
	//      @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
	//      @param trmAxis [EN] orientation of the trace model; [RU] ориентация trace-модели.
	//      @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
	//      @param passEntity [EN] entity ignored (with owned projectiles), may be NULL;
	//                        [RU] игнорируемая сущность (с её снарядами) или NULL.
	//      @return [EN] number of contacts written (<= maxContacts); [RU] число записанных контактов (<= maxContacts).
	//      [RU] Contacts: собирает точки контакта при движении trace-модели по
	//      направлению dir на расстояние depth против мира и сущностей кроме
	//      passEntity. Render-модели пропускаются. Сначала пишутся контакты мира с
	//      entityNum = ENTITYNUM_WORLD и id = 0, затем каждая сущность добавляет свои
	//      контакты с entityNum/id своей клип-модели. Останавливается при заполнении
	//      maxContacts. Возвращает число записанных контактов.
	int						Contacts( contactInfo_t *contacts, const int maxContacts, const idVec3 &start, const idVec6 &dir, const float depth,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity );
	// [EN] Contents: returns the bitwise OR of all contents flags (matching
	//      contentMask) present at the position of the given trace model/point,
	//      including the world and all non-pass entities. Render models are skipped.
	//      Returns 0 when the shape sits in empty space.
	//      @param start [EN] world-space position of the shape/point; [RU] позиция формы/точки в мире.
	//      @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
	//      @param trmAxis [EN] orientation of the trace model; [RU] ориентация trace-модели.
	//      @param contentMask [EN] contents bit mask to test for; [RU] маска проверяемых contents.
	//      @param passEntity [EN] entity ignored by the query, may be NULL; [RU] игнорируемая сущность или NULL.
	//      @return [EN] OR of matching contents flags (0 = free space); [RU] OR подходящих флагов contents (0 = пусто).
	//      [RU] Contents: возвращает побитовое ИЛИ всех флагов contents (из
	//      contentMask), присутствующих в позиции trace-модели/точки, включая мир и
	//      все сущности кроме passEntity. Render-модели пропускаются. Возвращает 0,
	//      если форма находится в пустоте.
	int						Contents( const idVec3 &start,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity );

	// special case translations versus the rest of the world
	// [EN] TracePoint: special-case point trace (no clip model) from start to end;
	//      implemented inline below as Translation(results, start, end, NULL,
	//      mat3_identity, contentMask, passEntity). Returns true if blocked
	//      (fraction < 1.0). Original nearby comment: "special case translations
	//      versus the rest of the world".
	//      @param results [EN] output trace; [RU] выходная трассировка.
	//      @param start [EN] ray start in world space; [RU] начало луча в мире.
	//      @param end [EN] ray end in world space; [RU] конец луча в мире.
	//      @param contentMask [EN] contents bit mask to hit; [RU] маска contents, с которой сталкиваемся.
	//      @param passEntity [EN] entity ignored by the query, may be NULL; [RU] игнорируемая сущность или NULL.
	//      @return [EN] true if the ray hit before reaching end; [RU] true при попадании до end.
	//      [RU] TracePoint: частный случай трассировки точки (без клип-модели) из
	//      start в end; реализован inline ниже через Translation(..., NULL,
	//      mat3_identity, ...). Возвращает true при блокировке (fraction < 1.0).
	//      Оригинальный комментарий рядом: «частный случай перемещения против
	//      остального мира».
	bool					TracePoint( trace_t &results, const idVec3 &start, const idVec3 &end,
								int contentMask, const idEntity *passEntity );
	// [EN] TraceBounds: sweeps an axis-aligned box `bounds` (local, centered as
	//      given) from start to end by loading it into the shared temporaryClipModel
	//      as an idTraceModel(bounds). Returns true if blocked (fraction < 1.0).
	//      Side effect: overwrites temporaryClipModel; not re-entrant.
	//      @param results [EN] output trace; [RU] выходная трассировка.
	//      @param start [EN] start position of the box origin; [RU] начальная позиция начала координат коробки.
	//      @param end [EN] desired end position of the box origin; [RU] желаемая конечная позиция коробки.
	//      @param bounds [EN] box extents in local space; [RU] размеры коробки в локальном пространстве.
	//      @param contentMask [EN] contents bit mask to hit; [RU] маска contents для столкновений.
	//      @param passEntity [EN] entity ignored by the query, may be NULL; [RU] игнорируемая сущность или NULL.
	//      @return [EN] true if the swept box hit something; [RU] true, если движущаяся коробка во что-то попала.
	//      [RU] TraceBounds: свип осевой коробки `bounds` (локальной, как задана) из
	//      start в end через общую temporaryClipModel, куда загружается
	//      idTraceModel(bounds). Возвращает true при блокировке (fraction < 1.0).
	//      Побочный эффект: перезаписывает temporaryClipModel; не реентерабельно.
	bool					TraceBounds( trace_t &results, const idVec3 &start, const idVec3 &end, const idBounds &bounds,
								int contentMask, const idEntity *passEntity );

	// clip versus a specific model
	// [EN] TranslationModel: sweeps the trace model/point against one specific
	//      collision model handle `model` placed at modelOrigin/modelAxis (no
	//      entities or world unless model is the world handle 0). Thin wrapper that
	//      increments the translation statistic and calls
	//      collisionModelManager->Translation. Original nearby comment: "clip versus
	//      a specific model".
	//      @param results [EN] output trace; [RU] выходная трассировка.
	//      @param start [EN] start position in world space; [RU] начальная позиция в мире.
	//      @param end [EN] end position in world space; [RU] конечная позиция в мире.
	//      @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
	//      @param trmAxis [EN] orientation of the moved trace model; [RU] ориентация движимой trace-модели.
	//      @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
	//      @param model [EN] cmHandle_t of the collision model to test against; [RU] хендл collision-модели для проверки.
	//      @param modelOrigin [EN] world-space origin of that collision model; [RU] мировой origin collision-модели.
	//      @param modelAxis [EN] world-space orientation of that collision model; [RU] мировая ориентация collision-модели.
	//      [RU] TranslationModel: свип trace-модели/точки против одной конкретной
	//      collision-модели с хендлом `model`, размещённой в modelOrigin/modelAxis
	//      (без сущностей и мира, если model не хендл мира 0). Обёртка: увеличивает
	//      статистику перемещений и вызывает collisionModelManager->Translation.
	//      Оригинальный комментарий рядом: «клип против конкретной модели».
	void					TranslationModel( trace_t &results, const idVec3 &start, const idVec3 &end,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis );
	// [EN] RotationModel: rotates the trace model/point against one specific
	//      collision model handle `model` at modelOrigin/modelAxis; increments the
	//      rotation statistic and calls collisionModelManager->Rotation.
	//      @param results [EN] output trace; [RU] выходная трассировка.
	//      @param start [EN] rotation start/pivot position in world space; [RU] начальная позиция/центр вращения в мире.
	//      @param rotation [EN] rotation to apply; [RU] применяемое вращение.
	//      @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
	//      @param trmAxis [EN] orientation of the rotated trace model; [RU] ориентация вращаемой trace-модели.
	//      @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
	//      @param model [EN] cmHandle_t of the collision model; [RU] хендл collision-модели.
	//      @param modelOrigin [EN] model origin in world space; [RU] origin модели в мире.
	//      @param modelAxis [EN] model orientation in world space; [RU] ориентация модели в мире.
	//      [RU] RotationModel: вращает trace-модель/точку против одной
	//      collision-модели `model` в modelOrigin/modelAxis; увеличивает статистику
	//      вращений и вызывает collisionModelManager->Rotation.
	void					RotationModel( trace_t &results, const idVec3 &start, const idRotation &rotation,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis );
	// [EN] ContactsModel: collects contacts between the trace model/point and one
	//      specific collision model handle `model`; increments the contacts
	//      statistic and returns collisionModelManager->Contacts(...).
	//      @param contacts [EN] output contact array; [RU] выходной массив контактов.
	//      @param maxContacts [EN] capacity of contacts; [RU] ёмкость массива contacts.
	//      @param start [EN] starting position in world space; [RU] начальная позиция в мире.
	//      @param dir [EN] idVec6 movement direction (SubVec3(0)); [RU] idVec6 направление движения (SubVec3(0)).
	//      @param depth [EN] movement distance; [RU] длина перемещения.
	//      @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
	//      @param trmAxis [EN] orientation of the trace model; [RU] ориентация trace-модели.
	//      @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
	//      @param model [EN] cmHandle_t of the collision model; [RU] хендл collision-модели.
	//      @param modelOrigin [EN] model origin in world space; [RU] origin модели в мире.
	//      @param modelAxis [EN] model orientation in world space; [RU] ориентация модели в мире.
	//      @return [EN] number of contacts written; [RU] число записанных контактов.
	//      [RU] ContactsModel: собирает контакты trace-модели/точки с одной
	//      collision-моделью `model`; увеличивает статистику контактов и возвращает
	//      результат collisionModelManager->Contacts(...).
	int						ContactsModel( contactInfo_t *contacts, const int maxContacts, const idVec3 &start, const idVec6 &dir, const float depth,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis );
	// [EN] ContentsModel: queries contents at the trace model/point against one
	//      specific collision model handle `model`; increments the contents
	//      statistic and returns collisionModelManager->Contents(...).
	//      @param start [EN] world-space position to test; [RU] проверяемая позиция в мире.
	//      @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
	//      @param trmAxis [EN] orientation of the trace model; [RU] ориентация trace-модели.
	//      @param contentMask [EN] contents bit mask to test for; [RU] маска проверяемых contents.
	//      @param model [EN] cmHandle_t of the collision model; [RU] хендл collision-модели.
	//      @param modelOrigin [EN] model origin in world space; [RU] origin модели в мире.
	//      @param modelAxis [EN] model orientation in world space; [RU] ориентация модели в мире.
	//      @return [EN] matching contents flags (0 = free); [RU] подходящие флаги contents (0 = пусто).
	//      [RU] ContentsModel: запрос contents в позиции trace-модели/точки против
	//      одной collision-модели `model`; увеличивает статистику contents и
	//      возвращает результат collisionModelManager->Contents(...).
	int						ContentsModel( const idVec3 &start,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis );

	// clip versus all entities but not the world
	// [EN] TranslationEntities: sweeps the trace model/point from start to end
	//      against entities only (the world is not tested here; callers test world
	//      separately) with the same passEntity filtering. Original nearby comment:
	//      "clip versus all entities but not the world". Results start at fraction 1
	//      (no hit) and are updated with the closest entity hit.
	//      @param results [EN] output trace; [RU] выходная трассировка.
	//      @param start [EN] start position in world space; [RU] начальная позиция в мире.
	//      @param end [EN] end position in world space; [RU] конечная позиция в мире.
	//      @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
	//      @param trmAxis [EN] orientation of the trace model; [RU] ориентация trace-модели.
	//      @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
	//      @param passEntity [EN] entity ignored by the query (with owned projectiles);
	//                        [RU] игнорируемая сущность (с её снарядами).
	//      [RU] TranslationEntities: свип trace-модели/точки из start в end только
	//      по сущностям (мир здесь не проверяется; вызывающий проверяет его
	//      отдельно) с той же фильтрацией passEntity. Оригинальный комментарий
	//      рядом: «клип против всех сущностей, но не мира». Изначально results имеет
	//      fraction 1 (нет попадания) и обновляется ближайшим попаданием в сущность.
	void					TranslationEntities( trace_t &results, const idVec3 &start, const idVec3 &end,
								const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity );

	// get a contact feature
	// [EN] GetModelContactFeature: converts a contact's geometric feature back into
	//      model geometry in world space and returns it in `winding` (a fixed-capacity
	//      idFixedWinding polygon/point list): an edge for CONTACT_EDGE, a vertex
	//      for CONTACT_MODELVERTEX, the polygon for CONTACT_TRMVERTEX, or the single
	//      contact point for render models. Returns false only if conversion fails
	//      (currently the implementation always returns true). Original nearby
	//      comment: "get a contact feature".
	//      @param contact [EN] contact from a previous query; [RU] контакт из предыдущего запроса.
	//      @param clipModel [EN] clip model the contact belongs to, or NULL for world;
	//                        [RU] клип-модель контакта или NULL для мира.
	//      @param winding [EN] output winding in world space; [RU] выходной контур/точки в мировых координатах.
	//      @return [EN] true if a feature was produced (original always true);
	//              [RU] true, если признак получен (в оригинале всегда true).
	//      [RU] GetModelContactFeature: преобразует геометрический признак контакта
	//      обратно в геометрию модели в мировых координатах и кладёт в `winding`
	//      (idFixedWinding фиксированной ёмкости): ребро для CONTACT_EDGE, вершину
	//      для CONTACT_MODELVERTEX, полигон для CONTACT_TRMVERTEX или одну точку
	//      контакта для render-модели. False только при неудаче (сейчас реализация
	//      всегда возвращает true). Оригинальный комментарий рядом: «получить признак
	//      контакта».
	bool					GetModelContactFeature( const contactInfo_t &contact, const idClipModel *clipModel, idFixedWinding &winding ) const;

	// get entities/clip models within or touching the given bounds
	// [EN] EntitiesTouchingBounds: fills entityList with distinct entities owning at
	//      least one clip model that overlaps / touches `bounds` and matches
	//      contentMask; returns the count (capped at maxCount, with a warning if
	//      truncated). Internally gathers clip models and removes duplicates.
	//      @param bounds [EN] query AABB in world space; [RU] мировой AABB запроса.
	//      @param contentMask [EN] contents bit mask to match; [RU] маска contents для сопоставления.
	//      @param entityList [EN] output array of entity pointers; [RU] выходной массив указателей на сущности.
	//      @param maxCount [EN] capacity of entityList; [RU] ёмкость массива entityList.
	//      @return [EN] number of entities written; [RU] число записанных сущностей.
	//      [RU] EntitiesTouchingBounds: заполняет entityList различными сущностями,
	//      владеющими хотя бы одной клип-моделью, пересекающей `bounds` и подходящей
	//      под contentMask; возвращает количество (не больше maxCount, при
	//      переполнении предупреждение). Внутри собирает клип-модели и убирает дубли.
	int						EntitiesTouchingBounds( const idBounds &bounds, int contentMask, idEntity **entityList, int maxCount ) const;
	// [EN] ClipModelsTouchingBounds: broad-phase query returning up to maxCount clip
	//      model pointers whose world AABB overlaps `bounds` (expanded by
	//      vec3_boxEpsilon) and whose contents match contentMask. Only enabled and
	//      linked models are considered. Each model appears once. Returns the number
	//      written. Original nearby comment: "get entities/clip models within or
	//      touching the given bounds".
	//      @param bounds [EN] query AABB in world space; [RU] мировой AABB запроса.
	//      @param contentMask [EN] contents bit mask to match (e.g. -1 = all);
	//                         [RU] маска contents (-1 = все).
	//      @param clipModelList [EN] output array of clip model pointers;
	//                            [RU] выходной массив указателей на клип-модели.
	//      @param maxCount [EN] capacity of clipModelList; [RU] ёмкость массива.
	//      @return [EN] number of clip models written; [RU] число записанных клип-моделей.
	//      [RU] ClipModelsTouchingBounds: широкофазный запрос — до maxCount указателей
	//      на клип-модели, чей мировой AABB пересекает `bounds` (расширенный на
	//      vec3_boxEpsilon), а contents подходят под contentMask. Учитываются только
	//      включённые и привязанные модели, каждая один раз. Возвращает число
	//      записанных. Оригинальный комментарий рядом: «получить сущности/клип-модели
	//      внутри или касающиеся заданных границ».
	int						ClipModelsTouchingBounds( const idBounds &bounds, int contentMask, idClipModel **clipModelList, int maxCount ) const;

	// [EN] Returns the map's world bounding box loaded from "worldMap" in Init()
	//      (inline below). @return [EN] world bounds; [RU] границы мира.
	// [RU] Возвращает ограничивающий бокс мира, загруженный из "worldMap" в Init()
	//      (inline ниже).
	const idBounds &		GetWorldBounds( void ) const;
	// [EN] Returns a pointer to the shared built-in default clip model (a
	//      16x16x16-unit cube trace model created in Init(), owned by idClip).
	//      Callers must not delete it and should not keep it linked after use.
	//      @return [EN] default clip model pointer; [RU] указатель на стандартную клип-модель.
	//      [RU] Возвращает указатель на общую встроенную клип-модель по умолчанию
	//      (trace-модель коробки 16x16x16, создаётся в Init(), принадлежит idClip).
	//      Удалять её нельзя, а после использования не стоит оставлять привязанной.
	idClipModel *			DefaultClipModel( void );

							// stats and debug drawing
	// [EN] Debug: prints the query counters (translations, rotations, motions,
	//      render-model traces, contents, contacts) with gameLocal.Printf and resets
	//      them to zero. Note: numMotions is never incremented anywhere in this
	//      file, so "m =" always prints 0 (original behavior). Original nearby
	//      comment: "stats and debug drawing".
	//      [RU] Отладка: печатает счётчики запросов (перемещения, вращения,
	//      движения, трассировки render-моделей, contents, контакты) через
	//      gameLocal.Printf и обнуляет их. Примечание: numMotions нигде в этом файле
	//      не увеличивается, поэтому "m =" всегда печатает 0 (поведение оригинала).
	//      Оригинальный комментарий рядом: «статистика и отладочная отрисовка».
	void					PrintStatistics( void );
	// [EN] Debug: draws all enabled clip models whose bounds fall within `radius`
	//      of `eye` (render models as cyan bounding boxes, others as collision
	//      model wireframes using collisionModelManager->DrawModel). Models owned
	//      by passEntity are skipped.
	//      @param eye [EN] viewpoint position in world space; [RU] позиция камеры в мире.
	//      @param radius [EN] draw radius around eye in world units; [RU] радиус отрисовки вокруг eye в юнитах.
	//      @param passEntity [EN] entity to skip (e.g. the player), may be NULL;
	//                        [RU] пропускаемая сущность (например, игрок), может быть NULL.
	//      [RU] Отладка: рисует все включённые клип-модели в радиусе `radius` от
	//      `eye` (render-модели — голубыми боксами, остальные — каркасом
	//      collision-модели через collisionModelManager->DrawModel). Модели сущности
	//      passEntity пропускаются.
	void					DrawClipModels( const idVec3 &eye, const float radius, const idEntity *passEntity );
	// [EN] Debug: obtains the contact geometry via GetModelContactFeature and draws
	//      it with DebugLine/DrawText: for a single point (vertex) a normal segment
	//      plus a tangent cross, for edges/polygons the outline; labels the feature
	//      with the hit material name for 5000 ms. Returns true on success.
	//      @param contact [EN] contact whose feature should be drawn; [RU] контакт, признак которого рисуем.
	//      @param clipModel [EN] clip model the contact belongs to, or NULL for world;
	//                        [RU] клип-модель контакта или NULL для мира.
	//      @param lifetime [EN] debug line lifetime in milliseconds (0 = one frame? see RenderWorld);
	//                      [RU] время жизни отладочных линий в миллисекундах (0 = до очистки).
	//      @return [EN] true if the feature was drawn; [RU] true, если признак отрисован.
	//      [RU] Отладка: получает геометрию контакта через GetModelContactFeature и
	//      рисует её через DebugLine/DrawText: для одной точки (вершины) — отрезок
	//      нормали и крест касательных, для рёбер/полигонов — контур; подписывает
	//      признак именем материала на 5000 мс. Возвращает true при успехе.
	bool					DrawModelContactFeature( const contactInfo_t &contact, const idClipModel *clipModel, int lifetime ) const;

private:
	// [EN] numClipSectors: number of sector nodes used so far by the recursive
	//      builder; also acts as the next free index in clipSectors. [RU]
	//      numClipSectors: число уже использованных узлов секторов при рекурсивной
	//      сборке; одновременно индекс следующего свободного элемента clipSectors.
	int						numClipSectors;
	// [EN] clipSectors: heap array of MAX_SECTORS sector nodes (root at [0]),
	//      allocated in Init(), deleted in Shutdown(). [RU] clipSectors: массив из
	//      MAX_SECTORS узлов секторов в куче (корень в [0]), выделяется в Init(),
	//      удаляется в Shutdown().
	struct clipSector_s *	clipSectors;
	// [EN] worldBounds: world-space AABB of the map's "worldMap" collision model;
	//      the sector tree covers exactly this box. [RU] worldBounds: мировой AABB
	//      collision-модели "worldMap"; дерево секторов покрывает ровно эту коробку.
	idBounds				worldBounds;
	// [EN] temporaryClipModel: reusable scratch clip model filled by TraceBounds()
	//      with an idTraceModel(bounds) each call; owned by value. [RU]
	//      temporaryClipModel: переиспользуемая рабочая клип-модель, которую
	//      TraceBounds() каждый раз заполняет idTraceModel(bounds); хранится по
	//      значению.
	idClipModel				temporaryClipModel;
	// [EN] defaultClipModel: built-in cube trace model ([-8,8]^3, 16 units per side)
	//      created in Init() and returned by DefaultClipModel(). [RU]
	//      defaultClipModel: встроенная trace-модель коробки ([-8,8]^3, 16 юнитов по
	//      стороне), создаётся в Init() и возвращается DefaultClipModel().
	idClipModel				defaultClipModel;
	// [EN] touchCount: mutable stamp incremented by every ClipModelsTouchingBounds()
	//      query; clip models store the stamp in their own touchCount to be reported
	//      only once per query. Starts at -1 in Init(). [RU] touchCount: изменяемый
	//      штамп, увеличиваемый каждым запросом ClipModelsTouchingBounds(); клип-
	//      модели хранят его у себя в touchCount, чтобы попасть в результат запроса
	//      только один раз. В Init() равен -1.
	mutable int				touchCount;
							// statistics
	// [EN] numTranslations: statistics counter of collisionModelManager->Translation
	//      calls (world + per-entity), reset by PrintStatistics/Init. [RU]
	//      numTranslations: счётчик статистики вызовов collisionModelManager->Translation
	//      (мир + сущности), сбрасывается в PrintStatistics/Init.
	int						numTranslations;
	// [EN] numRotations: statistics counter of collisionModelManager->Rotation
	//      calls, reset by PrintStatistics/Init. [RU] numRotations: счётчик
	//      статистики вызовов collisionModelManager->Rotation, сбрасывается в
	//      PrintStatistics/Init.
	int						numRotations;
	// [EN] numMotions: legacy statistics counter printed as "m ="; it is initialized
	//      and reset but never incremented in Clip.cpp (original quirk/dead stat).
	//      [RU] numMotions: устаревший счётчик статистики, печатается как "m =";
	//      инициализируется и сбрасывается, но в Clip.cpp никогда не увеличивается
	//      (особенность оригинала / мёртвая статистика).
	int						numMotions;
	// [EN] numRenderModelTraces: statistics counter of exact render-model traces
	//      (TraceRenderModel / gameRenderWorld->ModelTrace). [RU] numRenderModelTraces:
	//      счётчик статистики точных трассировок render-моделей (TraceRenderModel /
	//      gameRenderWorld->ModelTrace).
	int						numRenderModelTraces;
	// [EN] numContents: statistics counter of collisionModelManager->Contents calls.
	//      [RU] numContents: счётчик статистики вызовов collisionModelManager->Contents.
	int						numContents;
	// [EN] numContacts: statistics counter of collisionModelManager->Contacts calls.
	//      [RU] numContacts: счётчик статистики вызовов collisionModelManager->Contacts.
	int						numContacts;

private:
	// [EN] Recursive sector-tree builder: allocates one node from clipSectors,
	//      splits `bounds` at the middle of the longest axis until depth ==
	//      MAX_SECTOR_DEPTH (leaf has axis -1), and records the largest leaf extent
	//      per axis in maxSector for diagnostics.
	//      @param depth [EN] current tree depth (root = 0, leaves at MAX_SECTOR_DEPTH);
	//                   [RU] текущая глубина дерева (корень 0, листья на MAX_SECTOR_DEPTH).
	//      @param bounds [EN] region covered by this node; [RU] область, покрываемая узлом.
	//      @param maxSector [EN] in/out per-axis maximum leaf size (diagnostic);
	//                       [RU] входной/выходной максимум размера листа по осям (диагностика).
	//      @return [EN] pointer to the node created for this call; [RU] указатель на созданный узел.
	//      [RU] Рекурсивная сборка дерева секторов: выделяет узел из clipSectors,
	//      делит `bounds` пополам по самой длинной оси, пока depth != MAX_SECTOR_DEPTH
	//      (у листа axis = -1), и запоминает максимальный размер листа по осям в
	//      maxSector для диагностики.
	struct clipSector_s *	CreateClipSectors_r( const int depth, const idBounds &bounds, idVec3 &maxSector );
	// [EN] Recursive broad-phase worker: walks the sector tree with parms.bounds
	//      (going into both children if the query box straddles the split) and at
	//      leaves adds enabled, content-matching, non-duplicate models whose
	//      absBounds really overlap the query box to parms.list.
	//      @param node [EN] current sector node; [RU] текущий узел секторов.
	//      @param parms [EN] query state (bounds, mask, output list, count, max);
	//                   [RU] состояние запроса (границы, маска, список, счётчик, максимум).
	//      [RU] Рекурсивный широкофазный обход: идёт по дереву с parms.bounds (при
	//      пересечении плоскости раздела заходит в оба поддерева) и в листьях
	//      добавляет в parms.list включённые, подходящие по contents и ещё не
	//      добавленные модели, чьи absBounds реально пересекают коробку запроса.
	void					ClipModelsTouchingBounds_r( const struct clipSector_s *node, struct listParms_s &parms ) const;
	// [EN] Helper: returns the cached trace model of mdl, or NULL when mdl is NULL
	//      (point trace). If mdl is non-NULL but not a trace model it raises a fatal
	//      gameLocal.Error (clip models used as moving shapes must be trace models).
	//      @param mdl [EN] clip model or NULL; [RU] клип-модель или NULL.
	//      @return [EN] cached trace model or NULL; [RU] кэшированная trace-модель или NULL.
	//      [RU] Помощник: возвращает кэшированную trace-модель mdl или NULL, если
	//      mdl == NULL (трассировка точки). Если mdl не NULL, но не trace-модель —
	//      фатальная ошибка gameLocal.Error (движущаяся форма должна быть
	//      trace-моделью).
	const idTraceModel *	TraceModelForClipModel( const idClipModel *mdl ) const;
	// [EN] Broad-phase + pass filtering: gathers clip models touching bounds with
	//      contentMask, then replaces skipped entries (passEntity itself, passOwner,
	//      projectiles owned by passEntity or passOwner) with NULL. Returns the
	//      original array length including NULL holes; callers skip NULL.
	//      @param bounds [EN] world-space query AABB; [RU] мировой AABB запроса.
	//      @param contentMask [EN] contents bit mask to match; [RU] маска contents.
	//      @param passEntity [EN] entity to exclude with its projectiles, may be NULL;
	//                        [RU] исключаемая сущность с её снарядами или NULL.
	//      @param clipModelList [EN] output array (at least MAX_GENTITIES entries);
	//                            [RU] выходной массив (минимум MAX_GENTITIES элементов).
	//      @return [EN] number of slots returned (including NULLs); [RU] число слотов (включая NULL).
	//      [RU] Широкофазный отбор + фильтрация pass: собирает клип-модели,
	//      касающиеся bounds с contentMask, затем заменяет пропущенные записи
	//      (сам passEntity, passOwner, снаряды passEntity или passOwner) на NULL.
	//      Возвращает исходную длину массива вместе с NULL-дырами; вызывающие
	//      пропускают NULL.
	int						GetTraceClipModels( const idBounds &bounds, int contentMask, const idEntity *passEntity, idClipModel **clipModelList ) const;
	// [EN] Exact trace against one render model: quick AABB rejection using
	//      touch->absBounds expanded by radius, then gameRenderWorld->ModelTrace for
	//      a sphere of `radius` swept from start to end; fills trace (fraction,
	//      endpos, endAxis, contact) and stores the encoded hit joint in touch->id.
	//      @param trace [EN] output trace (fraction set to 1 when nothing is hit);
	//                   [RU] выходная трассировка (fraction = 1, если попаданий нет).
	//      @param start [EN] sweep start in world space; [RU] начало свипа в мире.
	//      @param end [EN] sweep end in world space; [RU] конец свипа в мире.
	//      @param radius [EN] sphere radius (bounding radius of the moved trace model, 0 for point);
	//                      [RU] радиус сферы (радиус bounding-сферы движимой trace-модели, 0 для точки).
	//      @param axis [EN] orientation stored in trace.endAxis; [RU] ориентация для trace.endAxis.
	//      @param touch [EN] non-const render-model clip model that was hit (its id
	//                  is overwritten with the encoded joint); [RU] render-клип-модель,
	//                  в которую попали (её id перезаписывается кодом сустава).
	//      [RU] Точная трассировка по одной render-модели: быстрое отсечение по AABB
	//      touch->absBounds, расширенному на radius, затем gameRenderWorld->ModelTrace
	//      для сферы радиуса `radius`, движущейся из start в end; заполняет trace
	//      (fraction, endpos, endAxis, контакт) и пишет закодированный сустав в touch->id.
	void					TraceRenderModel( trace_t &trace, const idVec3 &start, const idVec3 &end, const float radius, const idMat3 &axis, idClipModel *touch ) const;
};


// [EN] ID_INLINE TracePoint: performs a point translation (no clip model,
//      identity axis) via Translation(...) and reports whether it hit anything
//      (results.fraction < 1.0). mat3_identity is the unrotated basis matrix.
//      @param results [EN] output trace; [RU] выходная трассировка.
//      @param start [EN] ray start in world space; [RU] начало луча в мире.
//      @param end [EN] ray end in world space; [RU] конец луча в мире.
//      @param contentMask [EN] contents bit mask to hit; [RU] маска contents.
//      @param passEntity [EN] entity ignored by the query, may be NULL; [RU] игнорируемая сущность или NULL.
//      @return [EN] true if anything was hit; [RU] true при попадании.
// [RU] ID_INLINE TracePoint: трассировка точки (без клип-модели, единичная
//      ориентация) через Translation(...); возвращает, было ли попадание
//      (results.fraction < 1.0). mat3_identity — матрица без поворота.
ID_INLINE bool idClip::TracePoint( trace_t &results, const idVec3 &start, const idVec3 &end, int contentMask, const idEntity *passEntity ) {
	Translation( results, start, end, NULL, mat3_identity, contentMask, passEntity );
	return ( results.fraction < 1.0f );
}

// [EN] ID_INLINE TraceBounds: loads the local box bounds into temporaryClipModel
//      as idTraceModel(bounds), sweeps it with identity orientation through
//      Translation(...) and returns true if blocked (fraction < 1.0). Not
//      re-entrant because temporaryClipModel is shared.
//      @param results [EN] output trace; [RU] выходная трассировка.
//      @param start [EN] start position of the box origin; [RU] начальная позиция origin коробки.
//      @param end [EN] end position of the box origin; [RU] конечная позиция origin коробки.
//      @param bounds [EN] local box extents; [RU] локальные размеры коробки.
//      @param contentMask [EN] contents bit mask to hit; [RU] маска contents.
//      @param passEntity [EN] entity ignored by the query, may be NULL; [RU] игнорируемая сущность или NULL.
//      @return [EN] true if the swept box was blocked; [RU] true, если движущаяся коробка заблокирована.
// [RU] ID_INLINE TraceBounds: загружает локальные границы коробки в
//      temporaryClipModel как idTraceModel(bounds), двигает её с единичной
//      ориентацией через Translation(...) и возвращает true при блокировке
//      (fraction < 1.0). Не реентерабельно: temporaryClipModel общая.
ID_INLINE bool idClip::TraceBounds( trace_t &results, const idVec3 &start, const idVec3 &end, const idBounds &bounds, int contentMask, const idEntity *passEntity ) {
	temporaryClipModel.LoadModel( idTraceModel( bounds ) );
	Translation( results, start, end, &temporaryClipModel, mat3_identity, contentMask, passEntity );
	return ( results.fraction < 1.0f );
}

// [EN] ID_INLINE GetWorldBounds: returns worldBounds by const reference; valid
//      after Init(). @return [EN] map world bounds; [RU] границы мира карты.
// [RU] ID_INLINE GetWorldBounds: возвращает worldBounds по const-ссылке; актуально
//      после Init().
ID_INLINE const idBounds & idClip::GetWorldBounds( void ) const {
	return worldBounds;
}

// [EN] ID_INLINE DefaultClipModel: returns the address of the embedded default
//      16x16x16 cube clip model. The pointer stays valid for the idClip lifetime;
//      do not delete it. @return [EN] default clip model pointer;
//      [RU] указатель на стандартную клип-модель.
// [RU] ID_INLINE DefaultClipModel: возвращает адрес встроенной клип-модели
//      коробки 16x16x16. Указатель валиден всё время жизни idClip; удалять нельзя.
ID_INLINE idClipModel *idClip::DefaultClipModel( void ) {
	return &defaultClipModel;
}

#endif /* !__CLIP_H__ */
