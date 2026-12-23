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

// [EN] Include guard macro __PHYSICS_STATIC_H__: prevents this header from being included more than once in one translation unit.
// [RU] Макрос-страж включения __PHYSICS_STATIC_H__: не даёт подключить этот заголовок дважды в одной единице трансляции.
#ifndef __PHYSICS_STATIC_H__
#define __PHYSICS_STATIC_H__

/*
===============================================================================

	[EN] File overview (Physics_Static.h): declares the pose struct
	     staticPState_t and the class idPhysics_Static — a "does not move by
	     itself" physics model with at most ONE collision clip model. Every
	     idEntity embeds one idPhysics_Static named defaultPhysicsObj, so most
	     non-moving map objects (static models, props, triggers, the world)
	     use it. Game code can still teleport/rotate it (SetOrigin, SetAxis,
	     Translate, Rotate) and bind it to a master entity (SetMaster +
	     Evaluate), but forces, impulses, gravity and contacts are ignored.
	     Terms: clip model (idClipModel) = collision shape registered in the
	     world's clip sectors; master = another entity this object follows;
	     snapshot = compact network state sent to clients.

	[RU] Обзор файла (Physics_Static.h): объявляет структуру положения
	     staticPState_t и класс idPhysics_Static — физическую модель
	     «неподвижного» объекта с не более чем ОДНОЙ клип-моделью (моделью
	     столкновений). Каждая сущность idEntity содержит такой объект под
	     именем defaultPhysicsObj, поэтому его используют почти все неподвижные
	     объекты карты (статичные модели, предметы, триггеры, мир). Игровой код
	     всё равно может двигать/поворачивать объект (SetOrigin, SetAxis,
	     Translate, Rotate) и привязывать его к мастеру (SetMaster + Evaluate),
	     но силы, импульсы, гравитация и контакты игнорируются.
	     Термины: клип-модель (idClipModel) — форма столкновений, зарегистрированная
	     в секторах мира; мастер — сущность, за которой следует объект;
	     снапшот (snapshot) — компактное состояние для передачи по сети клиентам.

===============================================================================
*/
/*
===============================================================================

	Physics for a non moving object using at most one collision model.

===============================================================================
*/
// [RU] Физика неподвижного объекта, использующего не более одной модели столкновений.

/*
===============================================================================

	[EN] staticPState_t: complete pose of one static clip model. It stores the
	     world-space pose (origin/axis) and, when the object is bound to a
	     master entity, also the pose in the master's local space
	     (localOrigin/localAxis) so Evaluate() can recompute the world pose
	     whenever the master moves. Shared by idPhysics_Static (one state) and
	     idPhysics_StaticMulti (a list of states, one per clip model).
	     "staticPState_t" is a typedef for "struct staticPState_s" (C++ lets
	     you omit the struct keyword). Just a plain data holder: no methods,
	     no ownership, copied freely by value.

	[RU] staticPState_t: полное положение одной статической клип-модели.
	     Хранит положение в мировом пространстве (origin/axis) и, если объект
	     привязан к сущности-мастеру, ещё и положение в локальном пространстве
	     мастера (localOrigin/localAxis), чтобы Evaluate() мог пересчитать
	     мировое положение при движении мастера. Используется и idPhysics_Static
	     (одно состояние), и idPhysics_StaticMulti (список состояний, по одному
	     на клип-модель). "staticPState_t" — это typedef для "struct
	     staticPState_s" (в C++ слово struct можно опускать). Простой контейнер
	     данных: без методов и владения, свободно копируется по значению.

===============================================================================
*/
typedef struct staticPState_s {
	// [EN] origin: world-space position of the clip model's origin (world units).
	// [RU] origin: позиция origin клип-модели в мировом пространстве (мировые юниты).
	idVec3					origin;
	// [EN] axis: world-space orientation (3x3 rotation matrix; its columns are the local axes).
	// [RU] axis: ориентация в мировом пространстве (матрица поворота 3x3; её столбцы — локальные оси).
	idMat3					axis;
	// [EN] localOrigin: origin relative to the master entity, expressed in the master's local axes (only used while hasMaster is true).
	// [RU] localOrigin: origin относительно сущности-мастера, выраженный в локальных осях мастера (используется только при hasMaster == true).
	idVec3					localOrigin;
	// [EN] localAxis: orientation relative to the master (equals axis when not orientated or when there is no master).
	// [RU] localAxis: ориентация относительно мастера (совпадает с axis, если объект не ориентируется по мастеру или мастера нет).
	idMat3					localAxis;
} staticPState_t;

/*
===============================================================================

	[EN] idPhysics_Static: physics model for a non-moving object with zero or
	     one clip model. Inherits idPhysics so it can be assigned to any entity's
	     physics pointer and used through the common physics interface.
	     Lifecycle: normally embedded by value in an entity (idEntity::
	     defaultPhysicsObj, which is the default physics of every entity);
	     SetSelf() binds it back to its owner entity; SetClipModel() takes
	     ownership of a heap-allocated idClipModel (freed in the destructor or
	     when replaced with freeOld=true). It never simulates motion:
	     Evaluate() only repositions the object while it follows a master
	     entity; force, velocity and contact calls are stubs.

	[RU] idPhysics_Static: физическая модель неподвижного объекта с нулём или
	     одной клип-моделью. Наследует idPhysics, поэтому её можно назначить
	     физикой любой сущности и использовать через общий физический интерфейс.
	     Жизненный цикл: обычно хранится по значению внутри сущности
	     (idEntity::defaultPhysicsObj — физика по умолчанию для каждой сущности);
	     SetSelf() связывает её с сущностью-владельцем; SetClipModel() забирает
	     владение выделенной в куче idClipModel (освобождается в деструкторе или
	     при замене с freeOld=true). Объект не симулирует движение: Evaluate()
	     лишь пересчитывает положение, пока он следует за мастером; вызовы сил,
	     скоростей и контактов — заглушки.

===============================================================================
*/
class idPhysics_Static : public idPhysics {

public:
	// [EN] CLASS_PROTOTYPE: registers idPhysics_Static in Doom 3's runtime class system so it can be created/saved/reflected like other game classes (macro is untouched).
	// [RU] CLASS_PROTOTYPE: регистрирует idPhysics_Static в системе классов Doom 3, чтобы класс создавался, сохранялся и отражался как остальные игровые классы (макрос не изменён).
	CLASS_PROTOTYPE( idPhysics_Static );

/*
====================
[EN] idPhysics_Static: constructor. Sets self and clipModel to NULL, zeroes origin/localOrigin, sets axis/localAxis to identity matrices and clears both master flags. No clip model is allocated here.
[RU] idPhysics_Static: конструктор. Обнуляет self и clipModel, обнуляет origin/localOrigin, делает axis/localAxis единичными матрицами и сбрасывает флаги мастера. Клип-модель здесь не создаётся.
====================
*/
							idPhysics_Static( void );
/*
====================
[EN] ~idPhysics_Static: virtual destructor. Detaches from the owning entity (clears its physics pointer only if it still points here), tells all forces to forget this physics object (idForce::DeletePhysics), and deletes the owned clip model.
[RU] ~idPhysics_Static: виртуальный деструктор. Отвязывается от сущности-владельца (сбрасывает её указатель physics, только если он ещё указывает сюда), просит все силы забыть этот объект (idForce::DeletePhysics) и удаляет принадлежащую клип-модель.
====================
*/
							~idPhysics_Static( void );

/*
====================
[EN] Save: writes this physics object to a savegame (self reference, current pose, clip model and master flags).
     @param savefile [EN] savegame writer provided by the engine.
                          [RU] объект записи сохранения, переданный движком.
[RU] Save: записывает этот физический объект в сохранение игры (ссылку на self, текущее положение, клип-модель и флаги мастера).
====================
*/
	void					Save( idSaveGame *savefile ) const;
/*
====================
[EN] Restore: reads back everything Save() wrote (self reference, pose, clip model, master flags).
     @param savefile [EN] savegame reader provided by the engine.
                          [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает обратно всё, что записал Save() (ссылку на self, положение, клип-модель, флаги мастера).
====================
*/
	void					Restore( idRestoreGame *savefile );

public:	// common physics interface
/*
====================
[EN] SetSelf: stores the entity that owns/uses this physics object; asserts that e is not NULL.
     @param e [EN] owning entity; must not be NULL.
                   [RU] сущность-владелец; не должна быть NULL.
[RU] SetSelf: сохраняет сущность, владеющую этим физическим объектом; проверяет, что e не NULL.
====================
*/
	void					SetSelf( idEntity *e );

/*
====================
[EN] SetClipModel: replaces the single clip model. Deletes the old model when it differs from model and freeOld is true; then links the new model (if any) into the world at the current pose with clip model id 0. Passing NULL removes the clip model (freeing the old one unless freeOld is false).
     @param model [EN] new clip model whose ownership is transferred to this object (may be NULL).
                       [RU] новая клип-модель, владение которой переходит объекту (может быть NULL).
     @param density [EN] ignored by static physics: a static object has no mass/inertia.
                         [RU] игнорируется статической физикой: у неподвижного объекта нет массы/инерции.
     @param id [EN] clip model index; ignored because only index 0 exists.
                    [RU] индекс клип-модели; игнорируется, так как существует только индекс 0.
     @param freeOld [EN] if true, delete the previous clip model when it is replaced.
                         [RU] если true — удалить предыдущую клип-модель при замене.
[RU] SetClipModel: заменяет единственную клип-модель. Удаляет старую модель, если она отличается от model и freeOld == true; затем привязывает новую модель (если она есть) к миру в текущем положении с id клип-модели 0. Передача NULL убирает клип-модель (старая освобождается, если freeOld не false).
====================
*/
	void					SetClipModel( idClipModel *model, float density, int id = 0, bool freeOld = true );
/*
====================
[EN] GetClipModel: returns this object's clip model, or the world's shared default clip model when none is set.
     @param id [EN] clip model index; ignored (there is at most one model).
                    [RU] индекс клип-модели; игнорируется (модель не более одной).
     @return [EN] pointer to the clip model (never NULL: falls back to gameLocal.clip.DefaultClipModel()).
                  [RU] указатель на клип-модель (никогда не NULL: при отсутствии возвращается gameLocal.clip.DefaultClipModel()).
[RU] GetClipModel: возвращает клип-модель объекта или общую клип-модель по умолчанию (DefaultClipModel), если своя не задана.
====================
*/
	idClipModel *			GetClipModel( int id = 0 ) const;
/*
====================
[EN] GetNumClipModels: returns 1 when a clip model is set, otherwise 0.
     @return [EN] number of clip models: 0 or 1.
                  [RU] число клип-моделей: 0 или 1.
[RU] GetNumClipModels: возвращает 1, если клип-модель задана, иначе 0.
====================
*/
	int						GetNumClipModels( void ) const;

/*
====================
[EN] SetMass: does nothing; a static object ignores mass because it never moves by forces or impulses.
     @param mass [EN] ignored.
                      [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetMass: ничего не делает; неподвижный объект игнорирует массу, так как не движется от сил и импульсов.
====================
*/
	void					SetMass( float mass, int id = -1 );
/*
====================
[EN] GetMass: always returns 0.0f because static physics stores no mass (conceptually an infinite-mass object).
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] always 0.0f.
                  [RU] всегда 0.0f.
[RU] GetMass: всегда возвращает 0.0f, так как статическая физика не хранит массу (концептуально объект бесконечной массы).
====================
*/
	float					GetMass( int id = -1 ) const;

/*
====================
[EN] SetContents: writes the contents bitmask (what this object 'is', e.g. solid, trigger) into its clip model when one exists. The mask is what other traces test against.
     @param contents [EN] contents bitmask (CONTENTS_* flags).
                          [RU] битовая маска содержимого (флаги CONTENTS_*).
     @param id [EN] ignored (only one clip model).
                    [RU] игнорируется (клип-модель одна).
[RU] SetContents: записывает битовую маску содержимого (чем является объект, например solid, trigger) в его клип-модель, если она есть. По этой маске проверяются другие трассировки.
====================
*/
	void					SetContents( int contents, int id = -1 );
/*
====================
[EN] GetContents: returns the contents bitmask of the clip model, or 0 when there is no clip model.
     @param id [EN] ignored (only one clip model).
                    [RU] игнорируется (клип-модель одна).
     @return [EN] contents bitmask, or 0 without a clip model.
                  [RU] битовая маска содержимого или 0 без клип-модели.
[RU] GetContents: возвращает битовую маску содержимого клип-модели или 0, если клип-модели нет.
====================
*/
	int						GetContents( int id = -1 ) const;

/*
====================
[EN] SetClipMask: does nothing; static physics does not store a clip mask and always traces with MASK_SOLID.
     @param mask [EN] ignored.
                      [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetClipMask: ничего не делает; статическая физика не хранит маску столкновений и всегда трассирует с MASK_SOLID.
====================
*/
	void					SetClipMask( int mask, int id = -1 );
/*
====================
[EN] GetClipMask: always returns 0 because no clip mask is stored (traces use MASK_SOLID directly).
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetClipMask: всегда возвращает 0, так как маска не хранится (трассировки используют MASK_SOLID напрямую).
====================
*/
	int						GetClipMask( int id = -1 ) const;

/*
====================
[EN] GetBounds: returns the clip model's bounds in its local space, or zero bounds (bounds_zero) when no clip model is set.
     @param id [EN] ignored (only one clip model).
                    [RU] игнорируется (клип-модель одна).
     @return [EN] reference to the local bounds (may be the global bounds_zero).
                  [RU] ссылка на локальные габариты (может быть глобальной bounds_zero).
[RU] GetBounds: возвращает габариты клип-модели в её локальном пространстве или нулевые габариты (bounds_zero), если клип-модели нет.
====================
*/
	const idBounds &		GetBounds( int id = -1 ) const;
/*
====================
[EN] GetAbsBounds: returns the clip model's bounds in world space; without a clip model returns a static bounds containing only current.origin.
     @param id [EN] ignored (only one clip model).
                    [RU] игнорируется (клип-модель одна).
     @return [EN] reference to the world-space bounds; the no-model fallback is a shared static object overwritten by later calls.
                  [RU] ссылка на мировые габариты; запасной вариант без модели — общий статический объект, перезаписываемый следующими вызовами.
[RU] GetAbsBounds: возвращает габариты клип-модели в мировом пространстве; без клип-модели — статические габариты из одной точки current.origin.
====================
*/
	const idBounds &		GetAbsBounds( int id = -1 ) const;

/*
====================
[EN] Evaluate: per-frame physics update. Without a master it does nothing and returns false. With a master it recomputes the world pose from the master's current pose and the stored local pose, relinks the clip model and returns true only if origin or axis changed.
     @param timeStepMSec [EN] time step in milliseconds; unused because a static object does not integrate motion.
                              [RU] шаг времени в миллисекундах; не используется, так как статический объект не интегрирует движение.
     @param endTimeMSec [EN] current game time in milliseconds; unused.
                             [RU] текущее игровое время в миллисекундах; не используется.
     @return [EN] true if the object moved this call (master present and pose changed), otherwise false.
                  [RU] true, если объект сдвинулся за этот вызов (мастер есть и положение изменилось), иначе false.
[RU] Evaluate: обновление физики за кадр. Без мастера ничего не делает и возвращает false. С мастером пересчитывает мировое положение из текущего положения мастера и сохранённого локального, перепривязывает клип-модель и возвращает true, только если origin или axis изменились.
====================
*/
	bool					Evaluate( int timeStepMSec, int endTimeMSec );
/*
====================
[EN] UpdateTime: does nothing; static physics keeps no simulation time.
     @param endTimeMSec [EN] game time in milliseconds; unused.
                             [RU] игровое время в миллисекундах; не используется.
[RU] UpdateTime: ничего не делает; статическая физика не хранит время симуляции.
====================
*/
	void					UpdateTime( int endTimeMSec );
/*
====================
[EN] GetTime: always returns 0 because no physics time is tracked.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetTime: всегда возвращает 0, так как время физики не отслеживается.
====================
*/
	int						GetTime( void ) const;

/*
====================
[EN] GetImpactInfo: fills *info with zeros. This describes an immovable object: inverse mass 0 and zero velocity, so other physics bodies bounce off / stop against it.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @param point [EN] impact point in world space; ignored because the result is always zero.
                       [RU] точка удара в мировом пространстве; игнорируется, так как результат всегда нулевой.
     @param info [EN] output impact information, overwritten with zeros.
                      [RU] выходная информация об ударе, заполняется нулями.
[RU] GetImpactInfo: заполняет *info нулями. Это описание неподвижного объекта: обратная масса 0 и нулевая скорость, поэтому другие тела отскакивают от него или останавливаются об него.
====================
*/
	void					GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const;
/*
====================
[EN] ApplyImpulse: does nothing; an impulse cannot move a static object.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @param point [EN] application point in world space; ignored.
                       [RU] точка приложения в мировом пространстве; игнорируется.
     @param impulse [EN] impulse vector; ignored.
                         [RU] вектор импульса; игнорируется.
[RU] ApplyImpulse: ничего не делает; импульс не может сдвинуть статический объект.
====================
*/
	void					ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse );
/*
====================
[EN] AddForce: does nothing; forces cannot move a static object.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @param point [EN] application point in world space; ignored.
                       [RU] точка приложения в мировом пространстве; игнорируется.
     @param force [EN] force vector; ignored.
                       [RU] вектор силы; игнорируется.
[RU] AddForce: ничего не делает; силы не могут сдвинуть статический объект.
====================
*/
	void					AddForce( const int id, const idVec3 &point, const idVec3 &force );
/*
====================
[EN] Activate: does nothing; a static object never sleeps and needs no waking up.
[RU] Activate: ничего не делает; статический объект никогда не «спит» и его не нужно будить.
====================
*/
	void					Activate( void );
/*
====================
[EN] PutToRest: does nothing; the object is always considered at rest.
[RU] PutToRest: ничего не делает; объект всегда считается находящимся в покое.
====================
*/
	void					PutToRest( void );
/*
====================
[EN] IsAtRest: always returns true because the object never moves on its own.
     @return [EN] always true.
                  [RU] всегда true.
[RU] IsAtRest: всегда возвращает true, так как объект не движется сам по себе.
====================
*/
	bool					IsAtRest( void ) const;
/*
====================
[EN] GetRestStartTime: always returns 0; static physics does not track rest timers.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetRestStartTime: всегда возвращает 0; статическая физика не отслеживает таймеры покоя.
====================
*/
	int						GetRestStartTime( void ) const;
/*
====================
[EN] IsPushable: always returns false; a static object cannot be pushed by the player or other objects.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsPushable: всегда возвращает false; статический объект нельзя толкать игроком или другими объектами.
====================
*/
	bool					IsPushable( void ) const;

/*
====================
[EN] SaveState: does nothing; the pose is already saved by Save() and never changes through simulation.
[RU] SaveState: ничего не делает; положение уже сохраняется через Save() и не меняется симуляцией.
====================
*/
	void					SaveState( void );
/*
====================
[EN] RestoreState: does nothing because there is no temporary simulation state to restore.
[RU] RestoreState: ничего не делает, так как временного состояния симуляции, которое нужно восстанавливать, нет.
====================
*/
	void					RestoreState( void );

/*
====================
[EN] SetOrigin: moves the object. Stores newOrigin as localOrigin and, if bound to a master, converts it to world space through the master's pose; otherwise it becomes the world origin. Relinks the clip model.
     @param newOrigin [EN] new origin in world space, or in master space when a master is set (world units).
                           [RU] новый origin в мировом пространстве или в пространстве мастера, если мастер задан (мировые юниты).
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
[RU] SetOrigin: перемещает объект. Сохраняет newOrigin как localOrigin и, если есть мастер, переводит в мировое пространство через положение мастера; иначе значение становится мировым origin. Перепривязывает клип-модель.
====================
*/
	void					SetOrigin( const idVec3 &newOrigin, int id = -1 );
/*
====================
[EN] SetAxis: reorients the object. Stores newAxis as localAxis and, only when bound to a master AND orientated, multiplies it by the master's axis; otherwise it becomes the world axis. Relinks the clip model.
     @param newAxis [EN] new orientation (3x3 rotation matrix).
                         [RU] новая ориентация (матрица поворота 3x3).
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
[RU] SetAxis: задаёт ориентацию объекта. Сохраняет newAxis как localAxis и, только если есть мастер И включена ориентация по мастеру, умножает на ось мастера; иначе значение становится мировой осью. Перепривязывает клип-модель.
====================
*/
	void					SetAxis( const idMat3 &newAxis, int id = -1 );

/*
====================
[EN] Translate: adds translation (world units) to both localOrigin and origin and relinks the clip model. Note: while a master is set, localOrigin is still shifted by the world-space vector (original behavior).
     @param translation [EN] world-space offset to add (world units).
                             [RU] смещение в мировом пространстве (мировые юниты).
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
[RU] Translate: прибавляет translation (мировые юниты) и к localOrigin, и к origin, затем перепривязывает клип-модель. Замечание: при наличии мастера localOrigin всё равно сдвигается мировым вектором (так в оригинале).
====================
*/
	void					Translate( const idVec3 &translation, int id = -1 );
/*
====================
[EN] Rotate: rotates the world pose around rotation's origin, updates the local pose (recomputed in master space when bound to a master) and relinks the clip model.
     @param rotation [EN] rotation to apply (origin, axis and angle).
                          [RU] применяемый поворот (origin, ось и угол).
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
[RU] Rotate: поворачивает мировое положение вокруг origin из rotation, обновляет локальное положение (пересчитывается в пространстве мастера, если мастер есть) и перепривязывает клип-модель.
====================
*/
	void					Rotate( const idRotation &rotation, int id = -1 );

/*
====================
[EN] GetOrigin: returns the current world-space origin of the object.
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
     @return [EN] const reference to current.origin.
                  [RU] const-ссылка на current.origin.
[RU] GetOrigin: возвращает текущий origin объекта в мировом пространстве.
====================
*/
	const idVec3 &			GetOrigin( int id = 0 ) const;
/*
====================
[EN] GetAxis: returns the current world-space orientation of the object.
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
     @return [EN] const reference to current.axis.
                  [RU] const-ссылка на current.axis.
[RU] GetAxis: возвращает текущую ориентацию объекта в мировом пространстве.
====================
*/
	const idMat3 &			GetAxis( int id = 0 ) const;

/*
====================
[EN] SetLinearVelocity: does nothing; a static object has no linear velocity.
     @param newLinearVelocity [EN] ignored.
                                   [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetLinearVelocity: ничего не делает; у статического объекта нет линейной скорости.
====================
*/
	void					SetLinearVelocity( const idVec3 &newLinearVelocity, int id = 0 );
/*
====================
[EN] SetAngularVelocity: does nothing; a static object has no angular velocity.
     @param newAngularVelocity [EN] ignored.
                                    [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetAngularVelocity: ничего не делает; у статического объекта нет угловой скорости.
====================
*/
	void					SetAngularVelocity( const idVec3 &newAngularVelocity, int id = 0 );

/*
====================
[EN] GetLinearVelocity: always returns the zero vector (vec3_origin).
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] const reference to vec3_origin (0,0,0).
                  [RU] const-ссылка на vec3_origin (0,0,0).
[RU] GetLinearVelocity: всегда возвращает нулевой вектор (vec3_origin).
====================
*/
	const idVec3 &			GetLinearVelocity( int id = 0 ) const;
/*
====================
[EN] GetAngularVelocity: always returns the zero vector (vec3_origin).
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] const reference to vec3_origin (0,0,0).
                  [RU] const-ссылка на vec3_origin (0,0,0).
[RU] GetAngularVelocity: всегда возвращает нулевой вектор (vec3_origin).
====================
*/
	const idVec3 &			GetAngularVelocity( int id = 0 ) const;

/*
====================
[EN] SetGravity: does nothing; gravity would not move a static object.
     @param newGravity [EN] ignored.
                            [RU] игнорируется.
[RU] SetGravity: ничего не делает; гравитация не сдвинула бы статический объект.
====================
*/
	void					SetGravity( const idVec3 &newGravity );
/*
====================
[EN] GetGravity: returns the gravity vector (0, 0, -g_gravity) taken from cvar g_gravity on the first call (stored in a static local, so later cvar changes are not picked up).
     @return [EN] const reference to the cached gravity vector.
                  [RU] const-ссылка на закэшированный вектор гравитации.
[RU] GetGravity: возвращает вектор гравитации (0, 0, -g_gravity), взятый из cvar g_gravity при первом вызове (хранится в статической локальной переменной, поэтому последующие изменения cvar не учитываются).
====================
*/
	const idVec3 &			GetGravity( void ) const;
/*
====================
[EN] GetGravityNormal: returns the unit gravity direction (0, 0, -1).
     @return [EN] const reference to (0,0,-1).
                  [RU] const-ссылка на (0,0,-1).
[RU] GetGravityNormal: возвращает единичное направление гравитации (0, 0, -1).
====================
*/
	const idVec3 &			GetGravityNormal( void ) const;

/*
====================
[EN] ClipTranslation: sweeps this object's clip model by translation and writes the first collision into results. Collides against a specific model when model is non-NULL, otherwise against the whole world except self; always uses content mask MASK_SOLID.
     @param results [EN] output trace result (fraction, end position, hit contact).
                         [RU] выходной результат трассировки (доля пути, конечная позиция, контакт).
     @param translation [EN] movement vector in world units.
                             [RU] вектор перемещения в мировых юнитах.
     @param model [EN] optional specific clip model to collide with; NULL means the whole world.
                       [RU] необязательная конкретная клип-модель для столкновения; NULL означает весь мир.
[RU] ClipTranslation: «протягивает» клип-модель объекта на translation и записывает первое столкновение в results. Сталкивается с конкретной моделью, если model != NULL, иначе со всем миром кроме self; всегда использует маску содержимого MASK_SOLID.
====================
*/
	void					ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const;
/*
====================
[EN] ClipRotation: rotates this object's clip model by rotation and writes the first collision into results. Collides against model when non-NULL, otherwise against the world except self; always uses MASK_SOLID.
     @param results [EN] output trace result.
                         [RU] выходной результат трассировки.
     @param rotation [EN] rotation to sweep through.
                          [RU] поворот, который нужно «протянуть».
     @param model [EN] optional specific clip model to collide with; NULL means the whole world.
                       [RU] необязательная конкретная клип-модель для столкновения; NULL означает весь мир.
[RU] ClipRotation: поворачивает клип-модель объекта на rotation и записывает первое столкновение в results. Сталкивается с model, если она задана, иначе с миром кроме self; всегда использует MASK_SOLID.
====================
*/
	void					ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const;
/*
====================
[EN] ClipContents: returns the bitwise OR of contents flags overlapped by this object's clip model at its current pose, tested against a specific model (model != NULL) or the whole world (model == NULL). Returns 0 when this object has no clip model.
     @param model [EN] clip model to test against, or NULL for the world.
                       [RU] клип-модель для проверки или NULL для мира.
     @return [EN] bitmask of overlapped contents flags, or 0.
                  [RU] битовая маска пересечённых флагов содержимого или 0.
[RU] ClipContents: возвращает побитовое ИЛИ флагов содержимого, с которыми пересекается клип-модель объекта в текущем положении; проверка идёт по конкретной модели (model != NULL) или по всему миру (model == NULL). Возвращает 0, если у объекта нет клип-модели.
====================
*/
	int						ClipContents( const idClipModel *model ) const;

/*
====================
[EN] DisableClip: disables the clip model for collision detection (it stays linked in the world but is ignored by traces).
[RU] DisableClip: отключает клип-модель для обнаружения столкновений (она остаётся привязанной к миру, но игнорируется трассировками).
====================
*/
	void					DisableClip( void );
/*
====================
[EN] EnableClip: re-enables the clip model for collision detection.
[RU] EnableClip: снова включает клип-модель для обнаружения столкновений.
====================
*/
	void					EnableClip( void );

/*
====================
[EN] UnlinkClip: removes the clip model from the world's clip sectors, so it no longer participates in any spatial queries.
[RU] UnlinkClip: убирает клип-модель из секторов мира, поэтому она больше не участвует в пространственных запросах.
====================
*/
	void					UnlinkClip( void );
/*
====================
[EN] LinkClip: (re)links the clip model into the world at the stored pose using clip model id 0.
[RU] LinkClip: (пере)привязывает клип-модель к миру в сохранённом положении с id клип-модели 0.
====================
*/
	void					LinkClip( void );

/*
====================
[EN] EvaluateContacts: always returns false; a static object generates no contacts.
     @return [EN] always false (no contacts).
                  [RU] всегда false (контактов нет).
[RU] EvaluateContacts: всегда возвращает false; статический объект не создаёт контактов.
====================
*/
	bool					EvaluateContacts( void );
/*
====================
[EN] GetNumContacts: always returns 0.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetNumContacts: всегда возвращает 0.
====================
*/
	int						GetNumContacts( void ) const;
/*
====================
[EN] GetContact: returns a zeroed static contactInfo_t; the static object stores no contacts.
     @param num [EN] contact index; ignored.
                     [RU] индекс контакта; игнорируется.
     @return [EN] reference to a shared zeroed contactInfo_t.
                  [RU] ссылка на общую обнулённую contactInfo_t.
[RU] GetContact: возвращает обнулённую статическую contactInfo_t; статический объект не хранит контакты.
====================
*/
	const contactInfo_t &	GetContact( int num ) const;
/*
====================
[EN] ClearContacts: does nothing because there are no contacts to clear.
[RU] ClearContacts: ничего не делает, так как контактов нет.
====================
*/
	void					ClearContacts( void );
/*
====================
[EN] AddContactEntity: does nothing; static physics does not track entities it touches.
     @param e [EN] entity to ignore/subtract from contacts; ignored.
                   [RU] сущность, которую нужно исключить из контактов; игнорируется.
[RU] AddContactEntity: ничего не делает; статическая физика не отслеживает затронутые сущности.
====================
*/
	void					AddContactEntity( idEntity *e );
/*
====================
[EN] RemoveContactEntity: does nothing; static physics has no contact entity list.
     @param e [EN] entity to restore to contacts; ignored.
                   [RU] сущность, которую нужно вернуть в контакты; игнорируется.
[RU] RemoveContactEntity: ничего не делает; у статической физики нет списка контактирующих сущностей.
====================
*/
	void					RemoveContactEntity( idEntity *e );

/*
====================
[EN] HasGroundContacts: always returns false.
     @return [EN] always false.
                  [RU] всегда false.
[RU] HasGroundContacts: всегда возвращает false.
====================
*/
	bool					HasGroundContacts( void ) const;
/*
====================
[EN] IsGroundEntity: always returns false; a static object never stands on anything.
     @param entityNum [EN] entity index to test; ignored.
                           [RU] индекс сущности для проверки; игнорируется.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsGroundEntity: всегда возвращает false; статический объект ни на чём не стоит.
====================
*/
	bool					IsGroundEntity( int entityNum ) const;
/*
====================
[EN] IsGroundClipModel: always returns false.
     @param entityNum [EN] entity index to test; ignored.
                           [RU] индекс сущности для проверки; игнорируется.
     @param id [EN] clip model index to test; ignored.
                    [RU] индекс клип-модели для проверки; игнорируется.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsGroundClipModel: всегда возвращает false.
====================
*/
	bool					IsGroundClipModel( int entityNum, int id ) const;

/*
====================
[EN] SetPushed: does nothing; a static object cannot be pushed.
     @param deltaTime [EN] time span in milliseconds; ignored.
                           [RU] интервал времени в миллисекундах; игнорируется.
[RU] SetPushed: ничего не делает; статический объект нельзя толкнуть.
====================
*/
	void					SetPushed( int deltaTime );
/*
====================
[EN] GetPushedLinearVelocity: always returns vec3_origin (the object is never pushed).
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetPushedLinearVelocity: всегда возвращает vec3_origin (объект никогда не толкают).
====================
*/
	const idVec3 &			GetPushedLinearVelocity( const int id = 0 ) const;
/*
====================
[EN] GetPushedAngularVelocity: always returns vec3_origin.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetPushedAngularVelocity: всегда возвращает vec3_origin.
====================
*/
	const idVec3 &			GetPushedAngularVelocity( const int id = 0 ) const;

/*
====================
[EN] SetMaster: binds this object to master (converting the current world pose into the master's local space) or unbinds it when master is NULL. orientated controls whether the master's rotation also rotates this object. Does nothing if already bound when a master is passed.
     @param master [EN] entity to follow, or NULL to unbind.
                        [RU] сущность, за которой следовать, или NULL для отвязки.
     @param orientated [EN] true = inherit master rotation, false = keep own world orientation.
                            [RU] true — наследовать поворот мастера, false — сохранять собственную мировую ориентацию.
[RU] SetMaster: привязывает объект к master (переводя текущее мировое положение в локальное пространство мастера) или отвязывает при master == NULL. orientated определяет, поворачивает ли поворот мастера этот объект. Если объект уже привязан, повторный вызов с мастером ничего не делает.
====================
*/
	void					SetMaster( idEntity *master, const bool orientated = true );

/*
====================
[EN] GetBlockingInfo: always returns NULL because a static object is never blocked while moving.
     @return [EN] always NULL.
                  [RU] всегда NULL.
[RU] GetBlockingInfo: всегда возвращает NULL, так как статический объект никогда не блокируется при движении.
====================
*/
	const trace_t *			GetBlockingInfo( void ) const;
/*
====================
[EN] GetBlockingEntity: always returns NULL.
     @return [EN] always NULL.
                  [RU] всегда NULL.
[RU] GetBlockingEntity: всегда возвращает NULL.
====================
*/
	idEntity *				GetBlockingEntity( void ) const;

/*
====================
[EN] GetLinearEndTime: always returns 0 (no predefined linear motion ends).
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetLinearEndTime: всегда возвращает 0 (линейное движение не заканчивается).
====================
*/
	int						GetLinearEndTime( void ) const;
/*
====================
[EN] GetAngularEndTime: always returns 0 (no predefined angular motion ends).
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetAngularEndTime: всегда возвращает 0 (угловое движение не заканчивается).
====================
*/
	int						GetAngularEndTime( void ) const;

/*
====================
[EN] WriteToSnapshot: writes the pose into a network snapshot: world origin (3 floats), axis as a compact quaternion (3 floats) and delta-encoded local origin/local axis quaternion relative to the world values.
     @param msg [EN] delta bit message being written to.
                     [RU] дельта-битовое сообщение, в которое идёт запись.
[RU] WriteToSnapshot: записывает положение в сетевой снапшот: мировой origin (3 float), ось в виде компактного кватерниона (3 float) и дельта-кодированные локальные origin и кватернион оси относительно мировых значений.
====================
*/
	void					WriteToSnapshot( idBitMsgDelta &msg ) const;
/*
====================
[EN] ReadFromSnapshot: reads the pose written by WriteToSnapshot back into current (origin, axis, localOrigin, localAxis). It does not relink the clip model.
     @param msg [EN] delta bit message being read from.
                     [RU] дельта-битовое сообщение, из которого идёт чтение.
[RU] ReadFromSnapshot: читает положение, записанное WriteToSnapshot, обратно в current (origin, axis, localOrigin, localAxis). Клип-модель при этом не перепривязывается.
====================
*/
	void					ReadFromSnapshot( const idBitMsgDelta &msg );

protected:
	// [EN] self: entity that uses this physics object (back-pointer, set by SetSelf; not owned, may be NULL before SetSelf). Original comment: "entity using this physics object".
	// [RU] self: сущность, использующая этот физический объект (обратный указатель, задаётся SetSelf; не принадлежит объекту, до SetSelf может быть NULL). Перевод исходного комментария: «сущность, использующая этот физический объект».
	idEntity *				self;					// entity using this physics object
	// [EN] current: pose of the single clip model — world pose plus master-local pose. Original comment: "physics state".
	// [RU] current: положение единственной клип-модели — мировое и локальное у мастера. Перевод исходного комментария: «состояние физики».
	staticPState_t			current;				// physics state
	// [EN] clipModel: owned collision model, or NULL when the object has none; deleted by the destructor. Original comment: "collision model".
	// [RU] clipModel: принадлежащая объекту модель столкновений или NULL, если её нет; удаляется деструктором. Перевод исходного комментария: «модель столкновений».
	idClipModel *			clipModel;				// collision model

	// master
	// [RU] мастер (привязка к сущности-мастеру)
	// [EN] hasMaster: true when the object is bound to a master entity and follows it.
	// [RU] hasMaster: true, когда объект привязан к сущности-мастеру и следует за ней.
	bool					hasMaster;
	// [EN] isOrientated: true when the master's rotation is also applied to this object.
	// [RU] isOrientated: true, когда поворот мастера применяется и к этому объекту.
	bool					isOrientated;
};

#endif /* !__PHYSICS_STATIC_H__ */
