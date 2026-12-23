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

#ifndef __PHYSICS_BASE_H__
#define __PHYSICS_BASE_H__

/*
===============================================================================

	Physics base for a moving object using one or more collision models.

===============================================================================
*/

/*
===============================================================================

	[EN] File overview: idPhysics_Base is the common concrete base class for
	physics models that move an object using one or more clip models. It
	implements the bookkeeping shared by all of them: the owning entity pointer,
	gravity vector/normal, collision mask, contact list, contact-entity list,
	ground-contact queries, push state and debug drawing. It deliberately does
	NOT simulate motion itself: Evaluate(), SetOrigin(), velocity accessors and
	clip installation are stubs that return neutral values, and derived classes
	(idPhysics_Static, idPhysics_RigidBody, idPhysics_Parametric, ...) override
	them. Objects of this class are created and owned by game entities.

	[EN] Translation of the original header above: physics base for a moving
	object using one or more collision (clip) models.

	[RU] Обзор файла: idPhysics_Base — общий конкретный базовый класс для
	физических моделей, которые двигают объект с помощью одной или нескольких
	клип-моделей. Он реализует общую «бухгалтерию»: указатель на владеющую
	сущность, вектор и нормаль гравитации, маску столкновений, список контактов,
	список контактных сущностей, запросы контакта с полом, состояние толчка и
	отладочную отрисовку. Само движение он намеренно НЕ симулирует: Evaluate(),
	SetOrigin(), доступ к скоростям и установка клипов — заглушки, возвращающие
	нейтральные значения, а производные классы (idPhysics_Static,
	idPhysics_RigidBody, idPhysics_Parametric и т.д.) их переопределяют. Объекты
	этого класса создаются и принадлежат игровым сущностям.

	[RU] Перевод исходного заголовка выше: базовая физика для движущегося
	объекта, использующего одну или несколько моделей столкновений (клип-моделей).

===============================================================================
*/
// [EN] contactEntity_t: type alias (macro, untouched) for idEntityPtr<idEntity>,
//      a "smart" pointer to an entity that becomes NULL when that entity is
//      deleted. Used for the contactEntities list so stale entity pointers
//      never need manual cleanup.
// [RU] contactEntity_t: псевдоним типа (макрос, не изменён) для
//      idEntityPtr<idEntity> — «умного» указателя на сущность, который
//      становится NULL при её удалении. Используется для списка contactEntities,
//      чтобы не чистить устаревшие указатели вручную.
#define contactEntity_t		idEntityPtr<idEntity>

/*
===============================================================================

	[EN] idPhysics_Base: concrete base class implementing the shared part of
	     idPhysics for clip-model based physics. Inherits idPhysics (abstract
	     interface) and registers itself with CLASS_PROTOTYPE for the class
	     system. Derived classes supply the actual simulation (motion, clip model
	     storage, velocities) and reuse the contact/ground/gravity helpers here.
	     Protected fields below hold all state owned by this base class.

	[RU] idPhysics_Base: конкретный базовый класс, реализующий общую часть
	     idPhysics для физики на основе клип-моделей. Наследует idPhysics
	     (абстрактный интерфейс) и регистрируется через CLASS_PROTOTYPE в системе
	     классов. Производные классы дают собственно симуляцию (движение,
	     хранение клип-моделей, скорости) и переиспользуют здешние помощники для
	     контактов/пола/гравитации. Защищённые поля ниже хранят всё состояние
	     этого базового класса.

===============================================================================
*/
class idPhysics_Base : public idPhysics {

public:
	// [EN] CLASS_PROTOTYPE: registers idPhysics_Base in Doom 3's class system
	//      (reflection/savegame metadata; macro unchanged).
	// [RU] CLASS_PROTOTYPE: регистрирует idPhysics_Base в системе классов Doom 3
	//      (метаданные рефлексии/сохранений; макрос не изменён).
	CLASS_PROTOTYPE( idPhysics_Base );

	/*
	====================
	[EN] idPhysics_Base: constructor. Sets self to NULL, clipMask to 0, copies
	     the current map gravity from gameLocal and clears contacts. The owning
	     entity must call SetSelf() afterwards.
	[RU] idPhysics_Base: конструктор. Обнуляет self, задаёт clipMask = 0,
	     копирует текущую гравитацию карты из gameLocal и очищает контакты.
	     Владеющая сущность должна затем вызвать SetSelf().
	====================
	*/
							idPhysics_Base( void );
	/*
	====================
	[EN] ~idPhysics_Base: destructor. If the owning entity still points to this
	     physics object, clears that back-pointer (self->SetPhysics(NULL)); tells
	     all idForce objects that this physics object is gone
	     (idForce::DeletePhysics) so they drop dangling pointers; clears contacts.
	[RU] ~idPhysics_Base: деструктор. Если владеющая сущность всё ещё ссылается
	     на этот физический объект, сбрасывает обратный указатель
	     (self->SetPhysics(NULL)); уведомляет все объекты idForce об удалении
	     этого объекта (idForce::DeletePhysics), чтобы они сбросили висячие
	     указатели; очищает контакты.
	====================
	*/
							~idPhysics_Base( void );

	/*
	====================
	[EN] Save: writes base physics state (self entity reference, clipMask,
	     gravityVector, gravityNormal, contacts list, contactEntities list) into a
	     savegame. Non-virtual; derived classes call it plus save their own fields.
	     @param savefile [EN] Savegame writer provided by the game.
	                     [RU] Объект записи сохранения, переданный игрой.
	[RU] Save: записывает базовое состояние физики (ссылку на сущность self,
	     clipMask, gravityVector, gravityNormal, список contacts и список
	     contactEntities) в сохранение. Невиртуальный; производные классы
	     вызывают его и сохраняют свои поля.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads back everything written by Save() in the same order:
	     self entity reference, clipMask, gravity vectors, contact list and
	     contact entity list.
	     @param savefile [EN] Savegame reader provided by the game.
	                     [RU] Объект чтения сохранения, переданный игрой.
	[RU] Restore: читает обратно всё, что записал Save(), в том же порядке:
	     ссылку на сущность self, clipMask, векторы гравитации, список контактов
	     и список контактных сущностей.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	// [EN] Common physics interface: implementations of the idPhysics virtual
	//      methods. Base versions below are neutral stubs unless noted otherwise.
	// [RU] Общий интерфейс физики: реализации виртуальных методов idPhysics.
	//      Базовые версии ниже — нейтральные заглушки, если не указано иное.
public:	// common physics interface

	/*
	====================
	[EN] SetSelf: stores the entity that uses this physics object.
	     @param e [EN] Owning entity (must not be NULL; asserted).
	              [RU] Владеющая сущность (не может быть NULL; проверяется assert).
	[RU] SetSelf: сохраняет сущность, использующую этот физический объект.
	====================
	*/
	void					SetSelf( idEntity *e );

	/*
	====================
	[EN] SetClipModel: base implementation does nothing — idPhysics_Base owns no
	     clip model storage. Derived classes override it to install the collision
	     model and take ownership.
	     @param model [EN] Clip model to install (owned by physics afterwards).
	                  [RU] Устанавливаемая клип-модель (после вызова принадлежит физике).
	     @param density [EN] Density for mass/inertia computation.
	                    [RU] Плотность для вычисления массы/инерции.
	     @param id [EN] Clip model slot index (default 0).
	               [RU] Индекс слота клип-модели (по умолчанию 0).
	     @param freeOld [EN] Delete the previously stored clip model if true.
	                    [RU] Удалить предыдущую клип-модель, если true.
	[RU] SetClipModel: базовая реализация ничего не делает — idPhysics_Base не
	     хранит клип-модели. Производные классы переопределяют метод, чтобы
	     установить модель столкновений и забрать владение.
	====================
	*/
	void					SetClipModel( idClipModel *model, float density, int id = 0, bool freeOld = true );
	/*
	====================
	[EN] GetClipModel: base implementation returns NULL (no clip model stored in
	     the base class). Derived classes override it.
	     @param id [EN] Clip model slot index (default 0).
	               [RU] Индекс слота клип-модели (по умолчанию 0).
	     @return [EN] Always NULL in the base class.
	             [RU] В базовом классе всегда NULL.
	[RU] GetClipModel: базовая реализация возвращает NULL (в базовом классе
	     клип-модель не хранится). Производные классы переопределяют метод.
	====================
	*/
	idClipModel *			GetClipModel( int id = 0 ) const;
	/*
	====================
	[EN] GetNumClipModels: base implementation returns 0 because the base class
	     stores no clip models.
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetNumClipModels: базовая реализация возвращает 0, так как базовый
	     класс не хранит клип-модели.
	====================
	*/
	int						GetNumClipModels( void ) const;

	/*
	====================
	[EN] SetMass: base implementation is a no-op (the base object is treated as
	     massless/static); dynamic derived classes override it.
	     @param mass [EN] New mass in game mass units.
	                 [RU] Новая масса в игровых единицах массы.
	     @param id [EN] Clip model index, or -1 for the whole object (ignored in
	               the base class).
	               [RU] Индекс клип-модели или -1 для всего объекта (в базовом
	               классе игнорируется).
	[RU] SetMass: базовая реализация ничего не делает (базовый объект считается
	     невесомым/статическим); динамические производные классы переопределяют.
	====================
	*/
	void					SetMass( float mass, int id = -1 );
	/*
	====================
	[EN] GetMass: base implementation always returns 0.0f.
	     @param id [EN] Clip model index, or -1 for the whole object (ignored).
	               [RU] Индекс клип-модели или -1 для всего объекта (игнорируется).
	     @return [EN] Always 0.0f in the base class.
	             [RU] В базовом классе всегда 0.0f.
	[RU] GetMass: базовая реализация всегда возвращает 0.0f.
	====================
	*/
	float					GetMass( int id = -1 ) const;

	/*
	====================
	[EN] SetContents: base implementation is a no-op (no clip model to modify).
	     @param contents [EN] Collision contents bit mask.
	                    [RU] Битовая маска содержимого для столкновений.
	     @param id [EN] Clip model index, or -1 for the whole object (ignored).
	               [RU] Индекс клип-модели или -1 для всего объекта (игнорируется).
	[RU] SetContents: базовая реализация ничего не делает (нет клип-модели).
	====================
	*/
	void					SetContents( int contents, int id = -1 );
	/*
	====================
	[EN] GetContents: base implementation always returns 0.
	     @param id [EN] Clip model index, or -1 for the whole object (ignored).
	               [RU] Индекс клип-модели или -1 для всего объекта (игнорируется).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetContents: базовая реализация всегда возвращает 0.
	====================
	*/
	int						GetContents( int id = -1 ) const;

	/*
	====================
	[EN] SetClipMask: stores the collision mask in the clipMask member (the base
	     class ignores "id" and keeps a single shared mask). Used by ground and
	     clip queries.
	     @param mask [EN] Contents bits this object collides with.
	                 [RU] Биты содержимого, с которым сталкивается объект.
	     @param id [EN] Clip model index (ignored in the base class).
	               [RU] Индекс клип-модели (в базовом классе игнорируется).
	[RU] SetClipMask: сохраняет маску столкновений в поле clipMask (базовый класс
	     игнорирует "id" и хранит одну общую маску). Используется запросами
	     контактов с полом и клип-запросами.
	====================
	*/
	void					SetClipMask( int mask, int id = -1 );
	/*
	====================
	[EN] GetClipMask: returns the shared clipMask stored by SetClipMask().
	     @param id [EN] Clip model index (ignored in the base class).
	               [RU] Индекс клип-модели (в базовом классе игнорируется).
	     @return [EN] Current collision mask bits.
	             [RU] Текущие биты маски столкновений.
	[RU] GetClipMask: возвращает общую маску clipMask, заданную SetClipMask().
	====================
	*/
	int						GetClipMask( int id = -1 ) const;

	/*
	====================
	[EN] GetBounds: base implementation always returns bounds_zero (a zero-sized
	     box at the origin), because the base class has no clip model.
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to bounds_zero.
	             [RU] Ссылка на bounds_zero.
	[RU] GetBounds: базовая реализация всегда возвращает bounds_zero (нулевой
	     параллелепипед в начале координат), так как клип-модели нет.
	====================
	*/
	const idBounds &		GetBounds( int id = -1 ) const;
	/*
	====================
	[EN] GetAbsBounds: base implementation always returns bounds_zero (it does
	     not transform anything by origin/axis).
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to bounds_zero.
	             [RU] Ссылка на bounds_zero.
	[RU] GetAbsBounds: базовая реализация всегда возвращает bounds_zero (ничего
	     не преобразует по позиции/осям).
	====================
	*/
	const idBounds &		GetAbsBounds( int id = -1 ) const;

	/*
	====================
	[EN] Evaluate: base implementation does nothing and returns false (object
	     never moves). Derived physics models override this with real simulation.
	     @param timeStepMSec [EN] Step length in milliseconds.
	                        [RU] Длительность шага в миллисекундах.
	     @param endTimeMSec [EN] Absolute end time of the step, milliseconds.
	                       [RU] Абсолютное время окончания шага, миллисекунды.
	     @return [EN] Always false in the base class.
	             [RU] В базовом классе всегда false.
	[RU] Evaluate: базовая реализация ничего не делает и возвращает false (объект
	     не движется). Производные модели физики переопределяют метод реальной
	     симуляцией.
	====================
	*/
	bool					Evaluate( int timeStepMSec, int endTimeMSec );
	/*
	====================
	[EN] UpdateTime: base implementation is a no-op (the base class keeps no
	     physics clock; derived classes that store one override this).
	     @param endTimeMSec [EN] New absolute game time in milliseconds.
	                       [RU] Новое абсолютное игровое время в миллисекундах.
	[RU] UpdateTime: базовая реализация ничего не делает (базовый класс не хранит
	     часы физики; производные классы с собственным временем переопределяют).
	====================
	*/
	void					UpdateTime( int endTimeMSec );
	/*
	====================
	[EN] GetTime: base implementation always returns 0 (no clock in the base).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetTime: базовая реализация всегда возвращает 0 (часов в базе нет).
	====================
	*/
	int						GetTime( void ) const;

	/*
	====================
	[EN] GetImpactInfo: base implementation only zeroes the output struct, which
	     means invMass = 0 and invInertiaTensor = 0 — an immovable (static) body.
	     @param id [EN] Clip model index that was hit (unused in base).
	               [RU] Индекс клип-модели, по которой пришёлся удар (в базе не используется).
	     @param point [EN] Impact point in world coordinates (unused in base).
	                  [RU] Точка удара в мировых координатах (в базе не используется).
	     @param info [EN] Output struct; zero-filled by the base implementation.
	                 [RU] Выходная структура; в базовой реализации заполняется нулями.
	[RU] GetImpactInfo: базовая реализация только обнуляет выходную структуру, то
	     есть invMass = 0 и invInertiaTensor = 0 — неподвижное (статическое) тело.
	====================
	*/
	void					GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const;
	/*
	====================
	[EN] ApplyImpulse: base implementation ignores the impulse (immovable body).
	     @param id [EN] Clip model index (unused).
	               [RU] Индекс клип-модели (не используется).
	     @param point [EN] Application point in world coordinates (unused).
	                  [RU] Точка приложения в мировых координатах (не используется).
	     @param impulse [EN] Impulse vector (unused).
	                    [RU] Вектор импульса (не используется).
	[RU] ApplyImpulse: базовая реализация игнорирует импульс (неподвижное тело).
	====================
	*/
	void					ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse );
	/*
	====================
	[EN] AddForce: base implementation ignores the force (immovable body).
	     @param id [EN] Clip model index (unused).
	               [RU] Индекс клип-модели (не используется).
	     @param point [EN] Application point in world coordinates (unused).
	                  [RU] Точка приложения в мировых координатах (не используется).
	     @param force [EN] Force vector (unused).
	                  [RU] Вектор силы (не используется).
	[RU] AddForce: базовая реализация игнорирует силу (неподвижное тело).
	====================
	*/
	void					AddForce( const int id, const idVec3 &point, const idVec3 &force );
	/*
	====================
	[EN] Activate: base implementation is a no-op (there is no sleeping state
	     in the base class; IsAtRest() is always true).
	[RU] Activate: базовая реализация ничего не делает (в базовом классе нет
	     состояния сна; IsAtRest() всегда true).
	====================
	*/
	void					Activate( void );
	/*
	====================
	[EN] PutToRest: base implementation is a no-op (the base object is already
	     considered at rest).
	[RU] PutToRest: базовая реализация ничего не делает (базовый объект и так
	     считается находящимся в покое).
	====================
	*/
	void					PutToRest( void );
	/*
	====================
	[EN] IsAtRest: base implementation always returns true.
	     @return [EN] Always true in the base class.
	             [RU] В базовом классе всегда true.
	[RU] IsAtRest: базовая реализация всегда возвращает true.
	====================
	*/
	bool					IsAtRest( void ) const;
	/*
	====================
	[EN] GetRestStartTime: base implementation always returns 0 (no rest timer).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetRestStartTime: базовая реализация всегда возвращает 0 (таймера покоя нет).
	====================
	*/
	int						GetRestStartTime( void ) const;
	/*
	====================
	[EN] IsPushable: base implementation always returns true.
	     @return [EN] Always true in the base class.
	             [RU] В базовом классе всегда true.
	[RU] IsPushable: базовая реализация всегда возвращает true.
	====================
	*/
	bool					IsPushable( void ) const;

	/*
	====================
	[EN] SaveState: base implementation is a no-op (the base class has no
	     simulation state to back up).
	[RU] SaveState: базовая реализация ничего не делает (в базовом классе нет
	     состояния симуляции для резервной копии).
	====================
	*/
	void					SaveState( void );
	/*
	====================
	[EN] RestoreState: base implementation is a no-op (nothing was saved).
	[RU] RestoreState: базовая реализация ничего не делает (сохранять было нечего).
	====================
	*/
	void					RestoreState( void );

	/*
	====================
	[EN] SetOrigin: base implementation is a no-op — the base class stores no
	     origin; derived classes manage their clip model position.
	     @param newOrigin [EN] New origin (world or master space).
	                      [RU] Новое начало координат (мировое или мастер-пространство).
	     @param id [EN] Clip model index, or -1 for all/whole object.
	               [RU] Индекс клип-модели или -1 для всего объекта.
	[RU] SetOrigin: базовая реализация ничего не делает — базовый класс не хранит
	     позицию; производные классы управляют положением своей клип-модели.
	====================
	*/
	void					SetOrigin( const idVec3 &newOrigin, int id = -1 );
	/*
	====================
	[EN] SetAxis: base implementation is a no-op (no orientation stored here).
	     @param newAxis [EN] New 3x3 orientation matrix.
	                    [RU] Новая матрица ориентации 3x3.
	     @param id [EN] Clip model index, or -1 for all/whole object.
	               [RU] Индекс клип-модели или -1 для всего объекта.
	[RU] SetAxis: базовая реализация ничего не делает (ориентация здесь не хранится).
	====================
	*/
	void					SetAxis( const idMat3 &newAxis, int id = -1 );

	/*
	====================
	[EN] Translate: base implementation is a no-op (no motion in the base).
	     @param translation [EN] Displacement vector (world units).
	                        [RU] Вектор смещения (мировые юниты).
	     @param id [EN] Clip model index, or -1 for all/whole object.
	               [RU] Индекс клип-модели или -1 для всего объекта.
	[RU] Translate: базовая реализация ничего не делает (движения в базе нет).
	====================
	*/
	void					Translate( const idVec3 &translation, int id = -1 );
	/*
	====================
	[EN] Rotate: base implementation is a no-op (no motion in the base).
	     @param rotation [EN] Rotation to apply (axis, angle in degrees).
	                     [RU] Применяемый поворот (ось, угол в градусах).
	     @param id [EN] Clip model index, or -1 for all/whole object.
	               [RU] Индекс клип-модели или -1 для всего объекта.
	[RU] Rotate: базовая реализация ничего не делает (движения в базе нет).
	====================
	*/
	void					Rotate( const idRotation &rotation, int id = -1 );

	/*
	====================
	[EN] GetOrigin: base implementation always returns the zero vector
	     vec3_origin.
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to vec3_origin.
	             [RU] Ссылка на vec3_origin.
	[RU] GetOrigin: базовая реализация всегда возвращает нулевой вектор vec3_origin.
	====================
	*/
	const idVec3 &			GetOrigin( int id = 0 ) const;
	/*
	====================
	[EN] GetAxis: base implementation always returns the identity matrix
	     mat3_identity (no rotation).
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to mat3_identity.
	             [RU] Ссылка на mat3_identity.
	[RU] GetAxis: базовая реализация всегда возвращает единичную матрицу
	     mat3_identity (без поворота).
	====================
	*/
	const idMat3 &			GetAxis( int id = 0 ) const;

	/*
	====================
	[EN] SetLinearVelocity: base implementation is a no-op (no velocity state).
	     @param newLinearVelocity [EN] New linear velocity (world units/second).
	                              [RU] Новая линейная скорость (мировые юниты/с).
	     @param id [EN] Clip model index (default 0, ignored).
	               [RU] Индекс клип-модели (по умолчанию 0, игнорируется).
	[RU] SetLinearVelocity: базовая реализация ничего не делает (скорость не хранится).
	====================
	*/
	void					SetLinearVelocity( const idVec3 &newLinearVelocity, int id = 0 );
	/*
	====================
	[EN] SetAngularVelocity: base implementation is a no-op (no rotation state).
	     @param newAngularVelocity [EN] New angular velocity (radians/second).
	                               [RU] Новая угловая скорость (радианы/секунду).
	     @param id [EN] Clip model index (default 0, ignored).
	               [RU] Индекс клип-модели (по умолчанию 0, игнорируется).
	[RU] SetAngularVelocity: базовая реализация ничего не делает (вращение не хранится).
	====================
	*/
	void					SetAngularVelocity( const idVec3 &newAngularVelocity, int id = 0 );

	/*
	====================
	[EN] GetLinearVelocity: base implementation always returns vec3_origin.
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to vec3_origin (zero velocity).
	             [RU] Ссылка на vec3_origin (нулевая скорость).
	[RU] GetLinearVelocity: базовая реализация всегда возвращает vec3_origin.
	====================
	*/
	const idVec3 &			GetLinearVelocity( int id = 0 ) const;
	/*
	====================
	[EN] GetAngularVelocity: base implementation always returns vec3_origin.
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to vec3_origin (no rotation).
	             [RU] Ссылка на vec3_origin (вращения нет).
	[RU] GetAngularVelocity: базовая реализация всегда возвращает vec3_origin.
	====================
	*/
	const idVec3 &			GetAngularVelocity( int id = 0 ) const;

	/*
	====================
	[EN] SetGravity: stores the gravity vector and its normalized direction.
	     gravityNormal is computed by normalizing newGravity (zero vector stays
	     zero). Called by the constructor with gameLocal.GetGravity().
	     @param newGravity [EN] Gravity acceleration vector (world units/s^2).
	                       [RU] Вектор ускорения свободного падения (мировые юниты/с^2).
	[RU] SetGravity: сохраняет вектор гравитации и его нормализованное
	     направление. gravityNormal получается нормализацией newGravity (нулевой
	     вектор остаётся нулевым). Вызывается конструктором с gameLocal.GetGravity().
	====================
	*/
	void					SetGravity( const idVec3 &newGravity );
	/*
	====================
	[EN] GetGravity: returns the gravity vector (direction and magnitude).
	     @return [EN] Reference to gravityVector.
	             [RU] Ссылка на gravityVector.
	[RU] GetGravity: возвращает вектор гравитации (направление и величину).
	====================
	*/
	const idVec3 &			GetGravity( void ) const;
	/*
	====================
	[EN] GetGravityNormal: returns the normalized gravity direction (unit
	     vector). Ground tests compare contact normals against -gravityNormal.
	     @return [EN] Reference to gravityNormal.
	             [RU] Ссылка на gravityNormal.
	[RU] GetGravityNormal: возвращает нормализованное направление гравитации
	     (единичный вектор). Проверка пола сравнивает нормали контактов с
	     -gravityNormal.
	====================
	*/
	const idVec3 &			GetGravityNormal( void ) const;

	/*
	====================
	[EN] ClipTranslation: base implementation only zeroes the trace_t result
	     (fraction 0, no hit) — no collision sweep is performed.
	     @param results [EN] Output trace result, zero-filled.
	                    [RU] Выходной результат трассировки, заполняется нулями.
	     @param translation [EN] Attempted displacement (unused).
	                        [RU] Пробуемое смещение (не используется).
	     @param model [EN] Alternative clip model (unused).
	                  [RU] Альтернативная клип-модель (не используется).
	[RU] ClipTranslation: базовая реализация только обнуляет результат trace_t
	     (доля 0, попадания нет) — свип столкновений не выполняется.
	====================
	*/
	void					ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const;
	/*
	====================
	[EN] ClipRotation: base implementation only zeroes the trace_t result
	     (no rotation sweep is performed).
	     @param results [EN] Output trace result, zero-filled.
	                    [RU] Выходной результат трассировки, заполняется нулями.
	     @param rotation [EN] Attempted rotation (unused).
	                     [RU] Пробуемый поворот (не используется).
	     @param model [EN] Alternative clip model (unused).
	                  [RU] Альтернативная клип-модель (не используется).
	[RU] ClipRotation: базовая реализация только обнуляет результат trace_t
	     (свип вращения не выполняется).
	====================
	*/
	void					ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const;
	/*
	====================
	[EN] ClipContents: base implementation always returns 0 (nothing overlaps).
	     @param model [EN] Clip model to test (unused).
	                  [RU] Проверяемая клип-модель (не используется).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] ClipContents: базовая реализация всегда возвращает 0 (пересечений нет).
	====================
	*/
	int						ClipContents( const idClipModel *model ) const;

	/*
	====================
	[EN] DisableClip: base implementation is a no-op (no clip models here).
	[RU] DisableClip: базовая реализация ничего не делает (клип-моделей здесь нет).
	====================
	*/
	void					DisableClip( void );
	/*
	====================
	[EN] EnableClip: base implementation is a no-op (no clip models here).
	[RU] EnableClip: базовая реализация ничего не делает (клип-моделей здесь нет).
	====================
	*/
	void					EnableClip( void );

	/*
	====================
	[EN] UnlinkClip: base implementation is a no-op (no clip models here).
	[RU] UnlinkClip: базовая реализация ничего не делает (клип-моделей здесь нет).
	====================
	*/
	void					UnlinkClip( void );
	/*
	====================
	[EN] LinkClip: base implementation is a no-op (no clip models here).
	[RU] LinkClip: базовая реализация ничего не делает (клип-моделей здесь нет).
	====================
	*/
	void					LinkClip( void );

	/*
	====================
	[EN] EvaluateContacts: base implementation does not search for contacts; it
	     just returns false while keeping the existing contacts list untouched.
	     Derived classes override it and typically fill the list with
	     AddGroundContacts() and friends.
	     @return [EN] Always false in the base class.
	             [RU] В базовом классе всегда false.
	[RU] EvaluateContacts: базовая реализация не ищет контакты, а просто
	     возвращает false, оставляя существующий список контактов без изменений.
	     Производные классы переопределяют метод и обычно наполняют список через
	     AddGroundContacts() и подобные помощники.
	====================
	*/
	bool					EvaluateContacts( void );
	/*
	====================
	[EN] GetNumContacts: returns the current number of entries in the contacts
	     list maintained by this base class.
	     @return [EN] Number of contacts.
	             [RU] Количество контактов.
	[RU] GetNumContacts: возвращает текущее число записей в списке contacts,
	     который ведёт этот базовый класс.
	====================
	*/
	int						GetNumContacts( void ) const;
	/*
	====================
	[EN] GetContact: returns the contact at index "num" from the contacts list.
	     @param num [EN] Contact index; the original code performs no bounds
	                check (valid range 0 .. GetNumContacts()-1).
	                [RU] Индекс контакта; оригинальный код не проверяет границы
	                (допустимо 0 .. GetNumContacts()-1).
	     @return [EN] Reference to the contact info.
	             [RU] Ссылка на информацию о контакте.
	[RU] GetContact: возвращает контакт по индексу "num" из списка contacts.
	====================
	*/
	const contactInfo_t &	GetContact( int num ) const;
	/*
	====================
	[EN] ClearContacts: for every contact in the list, finds the touched entity
	     via gameLocal.entities[entityNum] and calls its RemoveContactEntity(self)
	     so the entity forgets us; then empties the contacts list (capacity is
	     kept). Called by the constructor/destructor.
	[RU] ClearContacts: для каждого контакта находит задетую сущность через
	     gameLocal.entities[entityNum] и вызывает её RemoveContactEntity(self),
	     чтобы сущность забыла о нас; затем очищает список contacts (ёмкость
	     сохраняется). Вызывается конструктором/деструктором.
	====================
	*/
	void					ClearContacts( void );
	/*
	====================
	[EN] AddContactEntity: records that this physics object touches entity "e".
	     Scans contactEntities, removes entries whose entity was already deleted
	     (GetEntity() == NULL), and appends "e" only if not already present.
	     @param e [EN] Entity to remember as a contact entity.
	              [RU] Сущность, которую нужно запомнить как контактную.
	[RU] AddContactEntity: запоминает, что этот физический объект касается
	     сущности "e". Проходит по contactEntities, удаляет записи с уже
	     удалёнными сущностями (GetEntity() == NULL) и добавляет "e", только если
	     её ещё нет в списке.
	====================
	*/
	void					AddContactEntity( idEntity *e );
	/*
	====================
	[EN] RemoveContactEntity: removes entity "e" from contactEntities (and drops
	     entries for deleted entities on the way); returns after removing the
	     first match.
	     @param e [EN] Entity to remove from the contact entity list.
	              [RU] Сущность, удаляемая из списка контактных сущностей.
	[RU] RemoveContactEntity: удаляет сущность "e" из contactEntities (попутно
	     вычищая записи удалённых сущностей); возвращается после удаления первого
	     совпадения.
	====================
	*/
	void					RemoveContactEntity( idEntity *e );

	/*
	====================
	[EN] HasGroundContacts: returns true if at least one contact is a ground
	     contact, i.e. contact normal * -gravityNormal > 0 (the surface pushes
	     against gravity).
	     @return [EN] True if any contact supports the object against gravity.
	             [RU] True, если какой-либо контакт поддерживает объект против гравитации.
	[RU] HasGroundContacts: возвращает true, если есть хотя бы один контакт с
	     полом, то есть normal * -gravityNormal > 0 (поверхность направлена против
	     гравитации).
	====================
	*/
	bool					HasGroundContacts( void ) const;
	/*
	====================
	[EN] IsGroundEntity: returns true if a ground contact belongs to the entity
	     with number entityNum (entityNum is the index in gameLocal.entities).
	     @param entityNum [EN] Entity number to look for.
	                      [RU] Номер сущности, которую ищем.
	     @return [EN] True if that entity is a ground contact.
	             [RU] True, если эта сущность является контактом с полом.
	[RU] IsGroundEntity: возвращает true, если контакт с полом принадлежит
	     сущности с номером entityNum (индекс в gameLocal.entities).
	====================
	*/
	bool					IsGroundEntity( int entityNum ) const;
	/*
	====================
	[EN] IsGroundClipModel: returns true if a ground contact belongs to clip
	     model "id" of entity entityNum.
	     @param entityNum [EN] Entity number owning the clip model.
	                      [RU] Номер сущности-владельца клип-модели.
	     @param id [EN] Clip model id/index within that entity.
	               [RU] Идентификатор/индекс клип-модели внутри этой сущности.
	     @return [EN] True if that exact clip model is a ground contact.
	             [RU] True, если именно эта клип-модель — контакт с полом.
	[RU] IsGroundClipModel: возвращает true, если контакт с полом принадлежит
	     клип-модели "id" сущности entityNum.
	====================
	*/
	bool					IsGroundClipModel( int entityNum, int id ) const;

	/*
	====================
	[EN] SetPushed: base implementation is a no-op (no pushed velocity state).
	     @param deltaTime [EN] Time of the push in milliseconds (unused).
	                      [RU] Время толчка в миллисекундах (не используется).
	[RU] SetPushed: базовая реализация ничего не делает (скорость толчка не хранится).
	====================
	*/
	void					SetPushed( int deltaTime );
	/*
	====================
	[EN] GetPushedLinearVelocity: base implementation always returns vec3_origin.
	     @param id [EN] Clip model index (default 0, ignored).
	               [RU] Индекс клип-модели (по умолчанию 0, игнорируется).
	     @return [EN] Reference to vec3_origin (no pushed velocity).
	             [RU] Ссылка на vec3_origin (скорости толчка нет).
	[RU] GetPushedLinearVelocity: базовая реализация всегда возвращает vec3_origin.
	====================
	*/
	const idVec3 &			GetPushedLinearVelocity( const int id = 0 ) const;
	/*
	====================
	[EN] GetPushedAngularVelocity: base implementation always returns vec3_origin.
	     @param id [EN] Clip model index (default 0, ignored).
	               [RU] Индекс клип-модели (по умолчанию 0, игнорируется).
	     @return [EN] Reference to vec3_origin (no pushed angular velocity).
	             [RU] Ссылка на vec3_origin (угловой скорости толчка нет).
	[RU] GetPushedAngularVelocity: базовая реализация всегда возвращает vec3_origin.
	====================
	*/
	const idVec3 &			GetPushedAngularVelocity( const int id = 0 ) const;

	/*
	====================
	[EN] SetMaster: base implementation is a no-op (the base class has no master
	     tracking; derived classes implement following a master entity).
	     @param master [EN] Master entity or NULL (unused in base).
	                   [RU] Мастер-сущность или NULL (в базе не используется).
	     @param orientated [EN] Also follow the master orientation (default true).
	                       [RU] Следовать также ориентации мастера (по умолчанию true).
	[RU] SetMaster: базовая реализация ничего не делает (в базовом классе нет
	     отслеживания мастера; производные классы реализуют следование за мастером).
	====================
	*/
	void					SetMaster( idEntity *master, const bool orientated = true );

	/*
	====================
	[EN] GetBlockingInfo: base implementation always returns NULL (never blocked).
	     @return [EN] Always NULL in the base class.
	             [RU] В базовом классе всегда NULL.
	[RU] GetBlockingInfo: базовая реализация всегда возвращает NULL (блокировки нет).
	====================
	*/
	const trace_t *			GetBlockingInfo( void ) const;
	/*
	====================
	[EN] GetBlockingEntity: base implementation always returns NULL.
	     @return [EN] Always NULL in the base class.
	             [RU] В базовом классе всегда NULL.
	[RU] GetBlockingEntity: базовая реализация всегда возвращает NULL.
	====================
	*/
	idEntity *				GetBlockingEntity( void ) const;

	/*
	====================
	[EN] GetLinearEndTime: base implementation always returns 0 (no predefined
	     linear motion).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetLinearEndTime: базовая реализация всегда возвращает 0 (заданного
	     линейного движения нет).
	====================
	*/
	int						GetLinearEndTime( void ) const;
	/*
	====================
	[EN] GetAngularEndTime: base implementation always returns 0 (no predefined
	     angular motion).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetAngularEndTime: базовая реализация всегда возвращает 0 (заданного
	     углового движения нет).
	====================
	*/
	int						GetAngularEndTime( void ) const;

	/*
	====================
	[EN] WriteToSnapshot: base implementation is a no-op (nothing is networked
	     by the base class).
	     @param msg [EN] Snapshot delta message (unused).
	                [RU] Дельта-сообщение снапшота (не используется).
	[RU] WriteToSnapshot: базовая реализация ничего не делает (базовый класс
	     ничего не передаёт по сети).
	====================
	*/
	void					WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: base implementation is a no-op (nothing is read from
	     the network by the base class).
	     @param msg [EN] Snapshot delta message (unused).
	                [RU] Дельта-сообщение снапшота (не используется).
	[RU] ReadFromSnapshot: базовая реализация ничего не делает (базовый класс
	     ничего не читает из сети).
	====================
	*/
	void					ReadFromSnapshot( const idBitMsgDelta &msg );

protected:
	// [EN] self: back-pointer to the entity that owns and uses this physics
	//      object (set by SetSelf). Not owned here; the entity owns the physics.
	//      Checked in the destructor to clear self->SetPhysics(NULL).
	// [RU] self: обратный указатель на сущность, владеющую этим физическим
	//      объектом и использующую его (задаётся через SetSelf). Здесь не
	//      владеется; сущность владеет физикой. Проверяется в деструкторе для
	//      сброса self->SetPhysics(NULL).
	idEntity *				self;					// entity using this physics object
	// [EN] clipMask: CONTENTS_* bit mask of what this physics object collides
	//      with; changed by SetClipMask(), used by contact/ground clipping.
	// [RU] clipMask: битовая маска CONTENTS_*, с чем сталкивается этот физический
	//      объект; меняется через SetClipMask(), используется при подборе
	//      контактов/пола.
	int						clipMask;				// contents the physics object collides with
	// [EN] gravityVector: gravity acceleration vector (direction * magnitude),
	//      world units per second squared. Defaults to the map gravity
	//      (gameLocal.GetGravity()); changed by SetGravity().
	// [RU] gravityVector: вектор ускорения свободного падения (направление *
	//      величина), мировые юниты в секунду в квадрате. По умолчанию —
	//      гравитация карты (gameLocal.GetGravity()); меняется через SetGravity().
	idVec3					gravityVector;			// direction and magnitude of gravity
	// [EN] gravityNormal: unit vector (normalized gravityVector) pointing "down".
	//      If gravity is zero, it stays zero. Ground tests use -gravityNormal.
	// [RU] gravityNormal: единичный вектор (нормализованный gravityVector),
	//      направленный «вниз». Если гравитация нулевая, остаётся нулевым.
	//      Проверка пола использует -gravityNormal.
	idVec3					gravityNormal;			// normalized direction of gravity
	// [EN] contacts: dynamic list of contactInfo_t for the current frame
	//      (point, normal, distance, entityNum, clip model id, material, ...).
	//      Rebuilt by derived EvaluateContacts(); queried by ground checks and
	//      cleared by ClearContacts().
	// [RU] contacts: динамический список contactInfo_t на текущий кадр
	//      (точка, нормаль, расстояние, entityNum, id клип-модели, материал, ...).
	//      Пересобирается EvaluateContacts() производного класса; читается
	//      проверками пола и очищается ClearContacts().
	idList<contactInfo_t>	contacts;				// contacts with other physics objects
	// [EN] contactEntities: list of contactEntity_t (idEntityPtr<idEntity>)
	//      entities currently touching this object. Safe pointers auto-null when
	//      the entity dies; used to activate (wake) touched entities.
	// [RU] contactEntities: список contactEntity_t (idEntityPtr<idEntity>) —
	//      сущностей, касающихся этого объекта. Безопасные указатели сами
	//      обнуляются при удалении сущности; используются для активации
	//      (пробуждения) задетых сущностей.
	idList<contactEntity_t>	contactEntities;		// entities touching this physics object

protected:
							// add ground contacts for the clip model
	/*
	====================
	[EN] AddGroundContacts: appends ground contacts for the given clip model to
	     the contacts list (up to 10), using CONTACT_EPSILON and clipMask.
	     @param clipModel [EN] Clip model whose surroundings are tested.
	                      [RU] Клип-модель, окрестности которой проверяются.
	[RU] AddGroundContacts: добавляет контакты с полом для данной клип-модели в
	     список contacts (до 10), используя CONTACT_EPSILON и clipMask. Перевод
	     исходной заметки: добавить контакты с полом для клип-модели.
	====================
	*/
	void					AddGroundContacts( const idClipModel *clipModel );
							// add contact entity links to contact entities
	/*
	====================
	[EN] AddContactEntitiesForContacts: registers this physics object on every
	     entity found in the contacts list (except self) so those entities know
	     they are touched. Stale/deleted contacts are skipped.
	[RU] AddContactEntitiesForContacts: регистрирует этот физический объект у
	     каждой сущности из списка контактов (кроме self), чтобы они знали, что
	     их касаются. Удалённые/устаревшие контакты пропускаются. Перевод исходной
	     заметки: добавить связи с контактными сущностями.
	====================
	*/
	void					AddContactEntitiesForContacts( void );
							// active all contact entities
	/*
	====================
	[EN] ActivateContactEntities: calls ActivatePhysics(self) on every entity in
	     contactEntities (waking it if it is sleeping), removing entries whose
	     entity pointer became NULL.
	[RU] ActivateContactEntities: вызывает ActivatePhysics(self) у каждой сущности
	     из contactEntities (будит её, если она спит), удаляя записи с
	     обнулившимися указателями на сущность. Перевод исходной заметки:
	     активировать все контактные сущности.
	====================
	*/
	void					ActivateContactEntities( void );
							// returns true if the whole physics object is outside the world bounds
	/*
	====================
	[EN] IsOutsideWorld: checks whether GetAbsBounds() lies completely outside
	     the world bounds expanded by 128.0 world units (fall-out safety margin).
	     @return [EN] True if the object is outside the playable world volume.
	             [RU] True, если объект вне игрового объёма мира.
	[RU] IsOutsideWorld: проверяет, лежит ли GetAbsBounds() целиком вне габаритов
	     мира, расширенных на 128.0 мировых юнитов (запас безопасности для
	     выпавших объектов). Перевод исходной заметки: возвращает true, если весь
	     физический объект вне габаритов мира.
	====================
	*/
	bool					IsOutsideWorld( void ) const;
							// draw linear and angular velocity
	/*
	====================
	[EN] DrawVelocity: debug-visualizes velocities of clip model "id" in the
	     render world (red arrow for linear, blue arc/arrow for angular).
	     Note: angular velocity magnitude is multiplied by angularScale and used
	     as arc angle in degrees (clamped to 60..360, drawn in 20-degree steps).
	     @param id [EN] Clip model index to read velocities/origin/axis from.
	               [RU] Индекс клип-модели, у которой берутся скорости/позиция/оси.
	     @param linearScale [EN] Multiplier converting linear velocity to arrow length.
	                        [RU] Множитель, переводящий линейную скорость в длину стрелки.
	     @param angularScale [EN] Multiplier converting angular velocity (rad/s)
	                         to the drawn arc angle in degrees.
	                         [RU] Множитель, переводящий угловую скорость (рад/с)
	                         в нарисованный угол дуги в градусах.
	[RU] DrawVelocity: отладочная визуализация скоростей клип-модели "id" в
	     рендер-мире (красная стрелка — линейная, синяя дуга/стрелка — угловая).
	     Примечание: модуль угловой скорости умножается на angularScale и
	     используется как угол дуги в градусах (ограничен 60..360, рисуется
	     шагами по 20 градусов). Перевод исходной заметки: нарисовать линейную и
	     угловую скорость.
	====================
	*/
	void					DrawVelocity( int id, float linearScale, float angularScale ) const;
};

#endif /* !__PHYSICS_BASE_H__ */
