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

#ifndef __PHYSICS_H__
#define __PHYSICS_H__

/*
===============================================================================

	Physics abstract class

	A physics object is a tool to manipulate the position and orientation of
	an entity. The physics object is a container for idClipModels used for
	collision detection. The physics deals with moving these collision models
	through the world according to the laws of physics or other rules.

	The mass of a clip model is the volume of the clip model times the density.
	An arbitrary mass can however be set for specific clip models or the
	whole physics object. The contents of a clip model is a set of bit flags
	that define the contents. The clip mask defines the contents a clip model
	collides with.

	The linear velocity of a physics object is a vector that defines the
	translation of the center of mass in units per second. The angular velocity
	of a physics object is a vector that passes through the center of mass. The
	direction of this vector defines the axis of rotation and the magnitude
	defines the rate of rotation about the axis in radians per second.
	The gravity is the change in velocity per second due to gravitational force.

	Entities update their visual position and orientation from the physics
	using GetOrigin() and GetAxis(). Direct origin and axis changes of
	entities should go through the physics. In other words the physics origin
	and axis are updated first and the entity updates it's visual position
	from the physics.

===============================================================================
*/

/*
===============================================================================

	[EN] File overview: Physics.h declares the abstract idPhysics interface,
	the shared contract between game entities and all physics simulation models
	(static, rigid body, parametric, actor, articulated figure, ...). An entity
	owns a physics object through a pointer; the physics object owns clip models
	(collision shapes) and answers movement, collision, gravity, contact and
	network snapshot queries. The engine only talks to this interface, so a mod
	can swap the physics model of an entity without changing the entity class.

	[EN] Translation of the original overview above: a physics object manipulates
	the position and orientation of an entity. It is a container for idClipModels
	used for collision detection (broadphase/clip world tests). The physics moves
	these collision models through the world according to physics laws or custom
	rules. Mass of a clip model = its volume * density; an arbitrary mass can be
	set per clip model or for the whole object. "Contents" is a bit mask saying
	what a clip model is made of; "clip mask" says which contents it collides
	with. Linear velocity is in world units per second (translation of the center
	of mass). Angular velocity is a vector through the center of mass: direction
	is the rotation axis, magnitude is radians per second. Gravity is the change
	in velocity per second caused by gravity. Entities copy their visual origin
	and axis from the physics via GetOrigin()/GetAxis(); direct changes should go
	through the physics so simulation state stays consistent.

	[RU] Обзор файла: Physics.h объявляет абстрактный интерфейс idPhysics —
	общий контракт между игровыми сущностями (entity) и всеми моделями
	физической симуляции (статическая, твёрдое тело, параметрическая, актёр,
	сочленённая фигура и т.д.). Сущность владеет физическим объектом через
	указатель; физический объект владеет клип-моделями (формами столкновений) и
	отвечает на запросы о перемещении, столкновениях, гравитации, контактах и
	сетевых снапшотах. Движок работает только с этим интерфейсом, поэтому мод
	может заменить физическую модель сущности, не меняя её класс.

	[RU] Перевод исходного обзора выше: физический объект управляет позицией и
	ориентацией сущности. Он является контейнером для idClipModel, используемых
	для обнаружения столкновений. Физика двигает эти клип-модели по миру по
	законам физики или собственным правилам. Масса клип-модели = её объём *
	плотность; произвольную массу можно задать для отдельной клип-модели или для
	всего объекта. «Contents» (содержимое) — битовые флаги того, из чего состоит
	клип-модель; «clip mask» (маска столкновений) — с каким содержимым она
	сталкивается. Линейная скорость — в мировых юнитах в секунду (смещение
	центра масс). Угловая скорость — вектор через центр масс: направление задаёт
	ось вращения, длина — радианы в секунду. Гравитация — изменение скорости за
	секунду под действием силы тяжести. Сущности берут видимые позицию и оси из
	физики через GetOrigin()/GetAxis(); прямые изменения следует делать через
	физику, чтобы состояние симуляции оставалось согласованным.

===============================================================================
*/
#define CONTACT_EPSILON			0.25f				// maximum contact seperation distance

// [EN] Forward declaration of idEntity: the physics interface only stores
//      pointers to entities (the entity that owns this physics object, ground
//      or blocking entities, contact entities), so the full class is not needed.
// [RU] Предварительное объявление idEntity: интерфейс физики хранит только
//      указатели на сущности (владелец физики, сущности под ногами или
//      блокирующие движение, контактные сущности), поэтому полный класс не нужен.
class idEntity;

/*
===============================================================================

	[EN] impactInfo_t: small plain-data struct returned by GetImpactInfo(). It
	describes how a physical body would react to an impulse applied at a point,
	so weapon/collision code can resolve pushes without knowing the concrete
	physics model. "inv" means inverse (1 / value); zero inverse mass means an
	immovable object.

	[RU] impactInfo_t: небольшая структура данных, которую возвращает
	GetImpactInfo(). Она описывает, как физическое тело отреагирует на импульс,
	приложенный в точке, чтобы код оружия/столкновений мог рассчитать толчок без
	знания конкретной модели физики. «inv» означает обратную величину (1 /
	значение); нулевая обратная масса означает неподвижный объект.

===============================================================================
*/
typedef struct impactInfo_s {
	// [EN] invMass: inverse mass of the body (1 / mass). 0 means immovable;
	//      mass itself would be infinite. Used to convert impulse into velocity.
	// [RU] invMass: обратная масса тела (1 / масса). 0 означает неподвижность;
	//      сама масса была бы бесконечной. Нужна для перевода импульса в скорость.

	float						invMass;			// inverse mass
	// [EN] invInertiaTensor: inverse of the 3x3 inertia tensor about the center
	//      of mass. Converts angular impulse into angular velocity (rad/s).
	// [RU] invInertiaTensor: обратный тензор инерции 3x3 относительно центра
	//      масс. Переводит угловой импульс в угловую скорость (рад/с).

	idMat3						invInertiaTensor;	// inverse inertia tensor
	// [EN] position: impact point relative to the center of mass, in world
	//      units. The offset from the center creates torque from a linear impulse.
	// [RU] position: точка удара относительно центра масс в мировых юнитах.
	//      Смещение от центра создаёт момент при приложении линейного импульса.

	idVec3						position;			// impact position relative to center of mass
	// [EN] velocity: current linear velocity of the body at the impact point
	//      (world units per second), including the rotational contribution.
	// [RU] velocity: текущая линейная скорость тела в точке удара (мировые
	//      юниты в секунду), с учётом вклада вращения.

	idVec3						velocity;			// velocity at the impact position
} impactInfo_t;


/*
===============================================================================

	[EN] idPhysics: abstract base class of every physics model in the game.
	     - Inherits idClass, so physics objects can participate in Doom 3's
	       class/reflection system (ABSTRACT_PROTOTYPE below).
	     - Pure abstract interface: almost every method ends with "= 0" and must
	       be implemented by derived classes such as idPhysics_Static,
	       idPhysics_RigidBody, idPhysics_Parametric or idPhysics_Actor.
	     - Lifecycle: an entity creates/owns one physics object, passes itself via
	       SetSelf(), installs clip models with SetClipModel(), and the game calls
	       Evaluate() each physics tick. The optional "id" argument selects which
	       clip model is addressed; its default (-1 or 0, per method) addresses the
	       whole object / the first clip model.
	     - Save/Restore are deliberately non-virtual helper methods; derived
	       classes hide them with their own versions.

	[RU] idPhysics: абстрактный базовый класс всех физических моделей игры.
	     - Наследует idClass, поэтому физические объекты участвуют в системе
	       классов/рефлексии Doom 3 (см. ABSTRACT_PROTOTYPE ниже).
	     - Чисто абстрактный интерфейс: почти каждый метод заканчивается на
	       "= 0" и должен быть реализован производными классами, например
	       idPhysics_Static, idPhysics_RigidBody, idPhysics_Parametric или
	       idPhysics_Actor.
	     - Жизненный цикл: сущность создаёт/владеет одним физическим объектом,
	       передаёт себя через SetSelf(), задаёт клип-модели через SetClipModel(),
	       а игра вызывает Evaluate() на каждом физическом такте. Необязательный
	       аргумент "id" выбирает клип-модель; значение по умолчанию (-1 или 0,
	       зависит от метода) адресует весь объект / первую клип-модель.
	     - Save/Restore намеренно не виртуальные вспомогательные методы;
	       производные классы скрывают их собственными версиями.

===============================================================================
*/
class idPhysics : public idClass {

public:
	// [EN] ABSTRACT_PROTOTYPE: registers this abstract class with the Doom 3
	//      class system (declares class metadata used by the reflection system).
	// [RU] ABSTRACT_PROTOTYPE: регистрирует этот абстрактный класс в системе
	//      классов Doom 3 (объявляет метаданные класса для рефлексии).
	ABSTRACT_PROTOTYPE( idPhysics );

	/*
	====================
	[EN] ~idPhysics: virtual destructor. The base class owns no resources, so the
	     default implementation is empty; derived classes delete their clip
	     models and release simulation state.
	[RU] ~idPhysics: виртуальный деструктор. Базовый класс не владеет ресурсами,
	     поэтому реализация по умолчанию пуста; производные классы удаляют свои
	     клип-модели и освобождают состояние симуляции.
	====================
	*/
	virtual						~idPhysics( void );
	/*
	====================
	[EN] SnapTimeToPhysicsFrame: static helper that rounds a millisecond time up
	     to the next physics frame boundary (a multiple of USERCMD_MSEC, the
	     fixed physics/command step in ms). Used to align end times of movement
	     or events with physics ticks. Implemented in Physics.cpp.
	     @param t [EN] Time in milliseconds to round up.
	              [RU] Время в миллисекундах, округляемое вверх.
	     @return [EN] Smallest multiple of USERCMD_MSEC >= t (for t >= 0).
	             [RU] Наименьшее кратное USERCMD_MSEC >= t (для t >= 0).
	[RU] SnapTimeToPhysicsFrame: статический помощник, округляющий время в
	     миллисекундах вверх до границы физического кадра (кратной USERCMD_MSEC —
	     фиксированному шагу команд/физики в мс). Применяется для выравнивания
	     времени окончания движения или событий по физическим тактам. Реализация
	     в Physics.cpp.
	====================
	*/
	static int					SnapTimeToPhysicsFrame( int t );

	// Must not be virtual
	/*
	====================
	[EN] Save: non-virtual savegame writer. Base implementation writes nothing;
	     concrete physics classes define their own Save() that persists their
	     simulation state (origin, velocities, clip model, etc.). Marked "Must
	     not be virtual" in the original code: the save system calls the concrete
	     class's method directly.
	     @param savefile [EN] Save game writer provided by the game.
	                     [RU] Объект записи сохранения, переданный игрой.
	[RU] Save: невиртуальная запись в сохранение. Базовая реализация ничего не
	     пишет; конкретные классы физики определяют свой Save(), сохраняющий их
	     состояние симуляции (позицию, скорости, клип-модель и т.д.). В оригинале
	     помечен «Must not be virtual» (не должен быть виртуальным): система
	     сохранений вызывает метод конкретного класса напрямую.
	====================
	*/
	void						Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: non-virtual savegame reader; counterpart of Save(). Base
	     implementation reads nothing, concrete physics classes reload the data
	     written by their own Save().
	     @param savefile [EN] Save game reader provided by the game.
	                     [RU] Объект чтения сохранения, переданный игрой.
	[RU] Restore: невиртуальное чтение сохранения; парный метод к Save().
	     Базовая реализация ничего не читает, конкретные классы физики
	     загружают данные, записанные их собственным Save().
	====================
	*/
	void						Restore( idRestoreGame *savefile );

public:	// common physics interface
								// set pointer to entity using physics
	/*
	====================
	[EN] SetSelf (pure virtual): set the entity that owns/uses this physics
	     object. Called once when the physics object is attached to an entity;
	     contact/blocking reports use this pointer to identify "us".
	     @param e [EN] Owning entity (must not be NULL).
	              [RU] Владеющая сущность (не может быть NULL).
	[RU] SetSelf (чисто виртуальный): задать сущность, владеющую этим физическим
	     объектом/использующую его. Вызывается при привязке физики к сущности;
	     отчёты о контактах и блокировках используют этот указатель для
	     идентификации «нас».
	====================
	*/
	virtual void				SetSelf( idEntity *e ) = 0;
								// clip models
	/*
	====================
	[EN] SetClipModel (pure virtual): installs the collision model for clip
	     index "id" (default 0). The model is created with new idClipModel(...)
	     and its ownership passes to the physics object; if freeOld is true (the
	     default) the previously installed model is deleted.
	     @param model [EN] New clip model; owned by the physics object afterwards.
	                   [RU] Новая клип-модель; после вызова принадлежит физическому объекту.
	     @param density [EN] Density used to derive mass/inertia from the model
	                    volume (units are game-specific; 0 lets a model-specific
	                    default apply in some implementations).
	                    [RU] Плотность для вычисления массы/инерции по объёму
	                    модели (единицы зависят от игры; 0 в некоторых реализациях
	                    означает значение по умолчанию).
	     @param id [EN] Clip model slot index (default 0).
	               [RU] Индекс слота клип-модели (по умолчанию 0).
	     @param freeOld [EN] If true, delete the clip model previously stored in
	                    that slot (default true).
	                    [RU] Если true — удалить ранее установленную в этом слоте
	                    клип-модель (по умолчанию true).
	[RU] SetClipModel (чисто виртуальный): устанавливает модель столкновений для
	     слота "id" (по умолчанию 0). Модель создаётся через new idClipModel(...),
	     и владение переходит физическому объекту; если freeOld == true (по
	     умолчанию), старая модель удаляется.
	====================
	*/
	virtual void				SetClipModel( idClipModel *model, float density, int id = 0, bool freeOld = true ) = 0;
	/*
	====================
	[EN] SetClipBox: non-pure virtual convenience method (implemented in
	     Physics.cpp) that wraps the given bounds into a new box-shaped
	     idClipModel and forwards it to SetClipModel(box, density).
	     @param bounds [EN] Axis-aligned box extents in the object's local space
	                   (world units).
	                   [RU] Габариты параллелепипеда в локальном пространстве
	                   объекта (мировые юниты).
	     @param density [EN] Density passed to SetClipModel for mass/inertia.
	                    [RU] Плотность, передаваемая в SetClipModel для массы/инерции.
	[RU] SetClipBox: не чисто виртуальный удобный метод (реализован в
	     Physics.cpp): оборачивает bounds в новую коробчатую idClipModel и
	     передаёт её в SetClipModel(box, density).
	====================
	*/
	virtual void				SetClipBox( const idBounds &bounds, float density );
	/*
	====================
	[EN] GetClipModel (pure virtual): returns the clip model in slot "id" (or
	     NULL if the physics model has none).
	     @param id [EN] Clip model slot index (default 0).
	               [RU] Индекс слота клип-модели (по умолчанию 0).
	     @return [EN] Pointer to the clip model, owned by this physics object.
	             [RU] Указатель на клип-модель, принадлежащую этому объекту.
	[RU] GetClipModel (чисто виртуальный): возвращает клип-модель слота "id"
	     (или NULL, если модель физики их не использует).
	====================
	*/
	virtual idClipModel *		GetClipModel( int id = 0 ) const = 0;
	/*
	====================
	[EN] GetNumClipModels (pure virtual): returns how many clip models this
	     physics object currently holds (0 for model-less physics).
	     @return [EN] Number of clip models.
	             [RU] Количество клип-моделей.
	[RU] GetNumClipModels (чисто виртуальный): возвращает число клип-моделей,
	     которыми владеет физический объект (0, если модель физики их не хранит).
	====================
	*/
	virtual int					GetNumClipModels( void ) const = 0;
	// [EN] Mass accessors: id == -1 (default) addresses the whole physics object
	//      or all clip models; a non-negative id addresses one clip model.
	// [RU] Доступ к массе: id == -1 (по умолчанию) адресует весь физический
	//      объект или все клип-модели; неотрицательный id — конкретную клип-модель.
								// get/set the mass of a specific clip model or the whole physics object
	/*
	====================
	[EN] SetMass (pure virtual): sets the mass (game mass units, not weight).
	     Derived classes may recompute inverse mass and inertia.
	     @param mass [EN] New mass; must be > 0 where the model simulates dynamics.
	                 [RU] Новая масса; должна быть > 0 там, где модель моделирует динамику.
	     @param id [EN] Clip model index, or -1 (default) for the whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	[RU] SetMass (чисто виртуальный): задаёт массу (в игровых единицах массы, не
	     вес). Производные классы могут пересчитать обратную массу и инерцию.
	====================
	*/
	virtual void				SetMass( float mass, int id = -1 ) = 0;
	/*
	====================
	[EN] GetMass (pure virtual): returns the mass of a clip model or the whole
	     object (0 for static/parametric physics that ignore mass).
	     @param id [EN] Clip model index, or -1 (default) for the whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	     @return [EN] Mass in game mass units.
	             [RU] Масса в игровых единицах массы.
	[RU] GetMass (чисто виртуальный): возвращает массу клип-модели или всего
	     объекта (0 для статической/параметрической физики, игнорирующей массу).
	====================
	*/
	virtual float				GetMass( int id = -1 ) const = 0;
	// [EN] Contents accessors: "contents" is a bit mask of collision groups
	//      (e.g. world solid, player body, monster clip, weapon clip) describing
	//      what the model is; it is tested against another model's clip mask.
	// [RU] Доступ к содержимому: "contents" — битовая маска групп столкновений
	//      (например, твёрдый мир, тело игрока, клип монстров, клип оружия),
	//      описывающая, чем является модель; она проверяется против маски
	//      столкновений другой модели.
								// get/set the contents of a specific clip model or the whole physics object
	/*
	====================
	[EN] SetContents (pure virtual): sets the collision contents bit mask.
	     @param contents [EN] New contents bits (CONTENTS_* flags from the game).
	                    [RU] Новые биты содержимого (флаги CONTENTS_* из игры).
	     @param id [EN] Clip model index, or -1 (default) for the whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	[RU] SetContents (чисто виртуальный): задаёт битовую маску содержимого для
	     обнаружения столкновений.
	====================
	*/
	virtual void				SetContents( int contents, int id = -1 ) = 0;
	/*
	====================
	[EN] GetContents (pure virtual): returns the collision contents bit mask.
	     @param id [EN] Clip model index, or -1 (default) for the whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	     @return [EN] Contents bit mask (CONTENTS_* flags).
	             [RU] Битовая маска содержимого (флаги CONTENTS_*).
	[RU] GetContents (чисто виртуальный): возвращает битовую маску содержимого.
	====================
	*/
	virtual int					GetContents( int id = -1 ) const = 0;
	// [EN] Clip mask accessors: the clip mask selects which contents this object
	//      collides with during traces and contact generation.
	// [RU] Доступ к маске столкновений: clip mask определяет, с каким
	//      содержимым объект сталкивается при трассировке и поиске контактов.
								// get/set the contents a specific clip model or the whole physics object collides with
	/*
	====================
	[EN] SetClipMask (pure virtual): sets the mask of contents this physics
	     object collides with.
	     @param mask [EN] Collision mask bits (CONTENTS_* flags to collide with).
	                 [RU] Биты маски столкновений (флаги CONTENTS_*, с которыми
	                 нужно сталкиваться).
	     @param id [EN] Clip model index, or -1 (default) for the whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	[RU] SetClipMask (чисто виртуальный): задаёт маску содержимого, с которым
	     этот физический объект сталкивается.
	====================
	*/
	virtual void				SetClipMask( int mask, int id = -1 ) = 0;
	/*
	====================
	[EN] GetClipMask (pure virtual): returns the collision mask.
	     @param id [EN] Clip model index, or -1 (default) for the whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	     @return [EN] Collision mask bits.
	             [RU] Биты маски столкновений.
	[RU] GetClipMask (чисто виртуальный): возвращает маску столкновений.
	====================
	*/
	virtual int					GetClipMask( int id = -1 ) const = 0;
	// [EN] Bounds accessors. GetBounds() returns bounds relative to the clip
	//      model's own origin/axis; GetAbsBounds() returns axis-aligned bounds in
	//      world space. Both are in world units.
	// [RU] Доступ к габаритам. GetBounds() возвращает габариты относительно
	//      собственных начала/осей клип-модели; GetAbsBounds() — выровненные по
	//      осям мира габариты в мировом пространстве. Оба в мировых юнитах.
								// get the bounds of a specific clip model or the whole physics object
	/*
	====================
	[EN] GetBounds (pure virtual): local-space bounding box of a clip model.
	     @param id [EN] Clip model index, or -1 (default) for the whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	     @return [EN] Reference to local bounds (bounds_zero if no model).
	             [RU] Ссылка на локальные габариты (bounds_zero, если модели нет).
	[RU] GetBounds (чисто виртуальный): ограничивающий параллелепипед клип-модели
	     в локальном пространстве.
	====================
	*/
	virtual const idBounds &	GetBounds( int id = -1 ) const = 0;
	/*
	====================
	[EN] GetAbsBounds (pure virtual): world-space, axis-aligned bounding box.
	     @param id [EN] Clip model index, or -1 (default) for the whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	     @return [EN] Reference to absolute bounds in world space.
	             [RU] Ссылка на абсолютные габариты в мировом пространстве.
	[RU] GetAbsBounds (чисто виртуальный): выровненный по осям мира
	     ограничивающий параллелепипед в мировых координатах.
	====================
	*/
	virtual const idBounds &	GetAbsBounds( int id = -1 ) const = 0;
	// [EN] Evaluate advances the simulation by a time step and returns true if
	//      the object moved (so the owning entity must refresh its visual
	//      transform). endTimeMSec is absolute game time in ms, timeStepMSec is
	//      the step size in ms.
	// [RU] Evaluate продвигает симуляцию на шаг времени и возвращает true,
	//      если объект сдвинулся (тогда сущность обязана обновить видимую
	//      трансформацию). endTimeMSec — абсолютное игровое время в мс,
	//      timeStepMSec — длительность шага в мс.
								// evaluate the physics with the given time step, returns true if the object moved
	/*
	====================
	[EN] Evaluate (pure virtual): steps the physics simulation up to endTimeMSec
	     with a step of timeStepMSec milliseconds. Called every physics frame.
	     @param timeStepMSec [EN] Length of this simulation step in milliseconds.
	                        [RU] Длительность этого шага симуляции в миллисекундах.
	     @param endTimeMSec [EN] Absolute game time at the end of the step, ms.
	                       [RU] Абсолютное игровое время на конец шага, мс.
	     @return [EN] True if the object moved/rotated during this step.
	             [RU] True, если объект сдвинулся/повернулся за этот шаг.
	[RU] Evaluate (чисто виртуальный): выполняет шаг физической симуляции до
	     endTimeMSec с шагом timeStepMSec миллисекунд. Вызывается каждый
	     физический кадр.
	====================
	*/
	virtual bool				Evaluate( int timeStepMSec, int endTimeMSec ) = 0;
								// update the time without moving
	/*
	====================
	[EN] UpdateTime (pure virtual): moves the physics clock forward to
	     endTimeMSec without moving the object (used when the object is at rest
	     or frozen).
	     @param endTimeMSec [EN] New absolute game time in milliseconds.
	                       [RU] Новое абсолютное игровое время в миллисекундах.
	[RU] UpdateTime (чисто виртуальный): переводит часы физики на endTimeMSec
	     без перемещения объекта (когда объект спит или заморожен).
	====================
	*/
	virtual void				UpdateTime( int endTimeMSec ) = 0;
								// get the last physics update time
	/*
	====================
	[EN] GetTime (pure virtual): returns the time of the last physics update.
	     @return [EN] Last update time in milliseconds.
	             [RU] Время последнего обновления в миллисекундах.
	[RU] GetTime (чисто виртуальный): возвращает время последнего обновления
	     физики.
	====================
	*/
	virtual int					GetTime( void ) const = 0;
								// collision interaction between different physics objects
	/*
	====================
	[EN] GetImpactInfo (pure virtual): computes invMass, invInertiaTensor and the
	     body velocity at "point" for collision response between physics objects.
	     @param id [EN] Clip model index that was hit.
	               [RU] Индекс клип-модели, по которой пришёлся удар.
	     @param point [EN] Impact point in world coordinates (world units).
	                  [RU] Точка удара в мировых координатах (мировые юниты).
	     @param info [EN] Output struct filled by the method.
	                 [RU] Выходная структура, заполняемая методом.
	[RU] GetImpactInfo (чисто виртуальный): вычисляет invMass, invInertiaTensor и
	     скорость тела в точке "point" для расчёта отклика на столкновение.
	====================
	*/
	virtual void				GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const = 0;
	/*
	====================
	[EN] ApplyImpulse (pure virtual): applies an instantaneous impulse at a world
	     point, changing linear and angular velocity immediately.
	     @param id [EN] Clip model index to affect.
	               [RU] Индекс затрагиваемой клип-модели.
	     @param point [EN] Application point in world coordinates.
	                  [RU] Точка приложения в мировых координатах.
	     @param impulse [EN] Impulse vector (mass * velocity change, world units).
	                    [RU] Вектор импульса (масса * изменение скорости, мировые юниты).
	[RU] ApplyImpulse (чисто виртуальный): прикладывает мгновенный импульс в
	     мировой точке, сразу меняя линейную и угловую скорость.
	====================
	*/
	virtual void				ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse ) = 0;
	/*
	====================
	[EN] AddForce (pure virtual): registers a continuous force acting at a world
	     point; it affects the object during subsequent Evaluate() calls (may
	     also create torque depending on the implementation).
	     @param id [EN] Clip model index to affect.
	               [RU] Индекс затрагиваемой клип-модели.
	     @param point [EN] Application point in world coordinates.
	                  [RU] Точка приложения в мировых координатах.
	     @param force [EN] Force vector in world units.
	                  [RU] Вектор силы в мировых единицах.
	[RU] AddForce (чисто виртуальный): добавляет постоянную силу, действующую в
	     мировой точке; она влияет на объект в последующих вызовах Evaluate()
	     (в зависимости от реализации может создавать и момент).
	====================
	*/
	virtual void				AddForce( const int id, const idVec3 &point, const idVec3 &force ) = 0;
	/*
	====================
	[EN] Activate (pure virtual): wakes the physics object up so it resumes
	     simulation after resting (called when pushed or touched).
	[RU] Activate (чисто виртуальный): «будит» физический объект, чтобы он снова
	     симулировался после покоя (вызывается при толчке или касании).
	====================
	*/
	virtual void				Activate( void ) = 0;
	/*
	====================
	[EN] PutToRest (pure virtual): puts the object to sleep immediately; it stops
	     simulating until Activate() is called (optimization for idle objects).
	[RU] PutToRest (чисто виртуальный): немедленно усыпляет объект; он перестаёт
	     симулироваться до вызова Activate() (оптимизация простаивающих объектов).
	====================
	*/
	virtual void				PutToRest( void ) = 0;
	/*
	====================
	[EN] IsAtRest (pure virtual): returns true while the object is asleep and not
	     moving, so the game can skip updates.
	     @return [EN] True if at rest.
	             [RU] True, если объект находится в покое.
	[RU] IsAtRest (чисто виртуальный): возвращает true, пока объект спит и не
	     движется, чтобы игра могла пропускать обновления.
	====================
	*/
	virtual bool				IsAtRest( void ) const = 0;
	/*
	====================
	[EN] GetRestStartTime (pure virtual): game time in milliseconds at which the
	     object last went to rest (0 if never / not tracked).
	     @return [EN] Rest start time in milliseconds.
	             [RU] Время начала покоя в миллисекундах.
	[RU] GetRestStartTime (чисто виртуальный): игровое время в миллисекундах,
	     когда объект последний раз успокоился (0, если не отслеживается).
	====================
	*/
	virtual int					GetRestStartTime( void ) const = 0;
	/*
	====================
	[EN] IsPushable (pure virtual): returns true if other entities/player pushes
	     may move this physics object.
	     @return [EN] True if the object can be pushed.
	             [RU] True, если объект можно толкать.
	[RU] IsPushable (чисто виртуальный): возвращает true, если толчки других
	     сущностей/игрока могут двигать этот физический объект.
	====================
	*/
	virtual bool				IsPushable( void ) const = 0;
	// [EN] SaveState / RestoreState store and reload the full simulation state
	//      in memory (used for savegame previews, undo or level transitions),
	//      unlike Save/Restore which write to disk through a savegame object.
	// [RU] SaveState / RestoreState сохраняют и восстанавливают полное состояние
	//      симуляции в памяти (для предпросмотра сохранений, отмены или переходов
	//      между уровнями), в отличие от Save/Restore, пишущих на диск через
	//      объект сохранения.
								// save and restore the physics state
	/*
	====================
	[EN] SaveState (pure virtual): copies the current simulation state into an
	     internal backup so RestoreState() can return to it later.
	[RU] SaveState (чисто виртуальный): копирует текущее состояние симуляции во
	     внутренний резерв, чтобы позже вернуться к нему через RestoreState().
	====================
	*/
	virtual void				SaveState( void ) = 0;
	/*
	====================
	[EN] RestoreState (pure virtual): restores the state previously captured by
	     SaveState().
	[RU] RestoreState (чисто виртуальный): восстанавливает состояние, ранее
	     сохранённое SaveState().
	====================
	*/
	virtual void				RestoreState( void ) = 0;
	// [EN] Position/orientation setters. Without a master entity, coordinates
	//      are in world space; with a master entity they are in master space.
	// [RU] Установка позиции/ориентации. Без мастер-сущности координаты
	//      мировые; при наличии мастер-сущности — в пространстве мастера.
								// set the position and orientation in master space or world space if no master set
	/*
	====================
	[EN] SetOrigin (pure virtual): teleports the clip model/object to
	     newOrigin (world or master space, see above); does not sweep/collide.
	     @param newOrigin [EN] New origin vector (world units).
	                      [RU] Новый вектор начала координат (мировые юниты).
	     @param id [EN] Clip model index, or -1 (default) for all/whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	[RU] SetOrigin (чисто виртуальный): мгновенно переносит клип-модель/объект в
	     newOrigin (мировое или мастер-пространство, см. выше); без свипа и
	     проверки столкновений.
	====================
	*/
	virtual void				SetOrigin( const idVec3 &newOrigin, int id = -1 ) = 0;
	/*
	====================
	[EN] SetAxis (pure virtual): sets the orientation matrix (3x3, columns are
	     the local x/y/z axes in world or master space) without moving.
	     @param newAxis [EN] New orientation matrix.
	                    [RU] Новая матрица ориентации.
	     @param id [EN] Clip model index, or -1 (default) for all/whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	[RU] SetAxis (чисто виртуальный): задаёт матрицу ориентации (3x3, столбцы —
	     локальные оси x/y/z в мировом или мастер-пространстве) без переноса.
	====================
	*/
	virtual void				SetAxis( const idMat3 &newAxis, int id = -1 ) = 0;
	// [EN] Translate/Rotate move the object through the world with collision
	//      clipping (unlike SetOrigin/SetAxis which teleport directly).
	// [RU] Translate/Rotate двигают объект по миру с проверкой столкновений
	//      (в отличие от SetOrigin/SetAxis, которые переносят напрямую).
								// translate or rotate the physics object in world space
	/*
	====================
	[EN] Translate (pure virtual): moves the object by the translation vector in
	     world space, stopping/sliding at obstacles according to the model.
	     @param translation [EN] Displacement vector for this move (world units).
	                        [RU] Вектор смещения за это перемещение (мировые юниты).
	     @param id [EN] Clip model index, or -1 (default) for all/whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	[RU] Translate (чисто виртуальный): смещает объект на вектор translation в
	     мировом пространстве, при необходимости останавливаясь/скользя по
	     препятствиям согласно модели.
	====================
	*/
	virtual void				Translate( const idVec3 &translation, int id = -1 ) = 0;
	/*
	====================
	[EN] Rotate (pure virtual): rotates the object around an arbitrary axis in
	     world space by the given rotation, clipped against obstacles.
	     @param rotation [EN] Rotation (origin, axis, angle in degrees).
	                     [RU] Вращение (начало, ось, угол в градусах).
	     @param id [EN] Clip model index, or -1 (default) for all/whole object.
	               [RU] Индекс клип-модели или -1 (по умолчанию) для всего объекта.
	[RU] Rotate (чисто виртуальный): вращает объект вокруг произвольной оси в
	     мировом пространстве на заданный поворот с учётом препятствий.
	====================
	*/
	virtual void				Rotate( const idRotation &rotation, int id = -1 ) = 0;
	// [EN] World-space pose getters: origin is in world units, axis columns are
	//      the orthonormal local axes expressed in world space. id selects the
	//      clip model (default 0 = first/main clip model).
	// [RU] Получение позы в мировом пространстве: origin в мировых юнитах,
	//      столбцы axis — ортонормированные локальные оси в мировом пространстве.
	//      id выбирает клип-модель (по умолчанию 0 — первая/основная).
								// get the position and orientation in world space
	/*
	====================
	[EN] GetOrigin (pure virtual): returns the world-space origin of a clip model.
	     @param id [EN] Clip model index (default 0).
	               [RU] Индекс клип-модели (по умолчанию 0).
	     @return [EN] Reference to origin vector (world units).
	             [RU] Ссылка на вектор начала координат (мировые юниты).
	[RU] GetOrigin (чисто виртуальный): возвращает начало координат клип-модели в
	     мировом пространстве.
	====================
	*/
	virtual const idVec3 &		GetOrigin( int id = 0 ) const = 0;
	/*
	====================
	[EN] GetAxis (pure virtual): returns the world-space orientation matrix.
	     @param id [EN] Clip model index (default 0).
	               [RU] Индекс клип-модели (по умолчанию 0).
	     @return [EN] Reference to 3x3 orientation matrix.
	             [RU] Ссылка на матрицу ориентации 3x3.
	[RU] GetAxis (чисто виртуальный): возвращает матрицу ориентации в мировом
	     пространстве.
	====================
	*/
	virtual const idMat3 &		GetAxis( int id = 0 ) const = 0;
	// [EN] Velocity setters: linear velocity is in world units per second, angular
	//      velocity is in radians per second around the world axes.
	// [RU] Установка скоростей: линейная скорость — мировые юниты в секунду,
	//      угловая — радианы в секунду вокруг мировых осей.
								// set linear and angular velocity
	/*
	====================
	[EN] SetLinearVelocity (pure virtual): sets the velocity of the center of mass.
	     @param newLinearVelocity [EN] New linear velocity, world units/second.
	                              [RU] Новая линейная скорость, мировые юниты/с.
	     @param id [EN] Clip model index (default 0).
	               [RU] Индекс клип-модели (по умолчанию 0).
	[RU] SetLinearVelocity (чисто виртуальный): задаёт скорость центра масс.
	====================
	*/
	virtual void				SetLinearVelocity( const idVec3 &newLinearVelocity, int id = 0 ) = 0;
	/*
	====================
	[EN] SetAngularVelocity (pure virtual): sets the rotation rate vector.
	     @param newAngularVelocity [EN] Angular velocity in radians/second.
	                               [RU] Угловая скорость в радианах/секунду.
	     @param id [EN] Clip model index (default 0).
	               [RU] Индекс клип-модели (по умолчанию 0).
	[RU] SetAngularVelocity (чисто виртуальный): задаёт вектор угловой скорости.
	====================
	*/
	virtual void				SetAngularVelocity( const idVec3 &newAngularVelocity, int id = 0 ) = 0;
	// [EN] Velocity getters returning references to the stored vectors.
	// [RU] Получение скоростей: возвращают ссылки на хранимые векторы.
								// get linear and angular velocity
	/*
	====================
	[EN] GetLinearVelocity (pure virtual): returns the center-of-mass velocity.
	     @param id [EN] Clip model index (default 0).
	               [RU] Индекс клип-модели (по умолчанию 0).
	     @return [EN] Reference to linear velocity vector (world units/second).
	             [RU] Ссылка на вектор линейной скорости (мировые юниты/с).
	[RU] GetLinearVelocity (чисто виртуальный): возвращает скорость центра масс.
	====================
	*/
	virtual const idVec3 &		GetLinearVelocity( int id = 0 ) const = 0;
	/*
	====================
	[EN] GetAngularVelocity (pure virtual): returns the angular velocity vector.
	     @param id [EN] Clip model index (default 0).
	               [RU] Индекс клип-модели (по умолчанию 0).
	     @return [EN] Reference to angular velocity (radians/second).
	             [RU] Ссылка на угловую скорость (радианы/секунду).
	[RU] GetAngularVelocity (чисто виртуальный): возвращает вектор угловой скорости.
	====================
	*/
	virtual const idVec3 &		GetAngularVelocity( int id = 0 ) const = 0;
	// [EN] Gravity accessors: gravityVector stores direction and magnitude (world
	//      units per second squared); gravityNormal stores only the normalized
	//      direction (unit vector).
	// [RU] Доступ к гравитации: gravityVector хранит направление и величину
	//      (мировые юниты в секунду в квадрате); gravityNormal — только
	//      нормализованное направление (единичный вектор).
								// gravity
	/*
	====================
	[EN] SetGravity (pure virtual): sets the gravity acceleration vector and
	     updates the normalized gravity direction accordingly.
	     @param newGravity [EN] Gravity vector; magnitude is acceleration.
	                       [RU] Вектор гравитации; длина — ускорение.
	[RU] SetGravity (чисто виртуальный): задаёт вектор ускорения свободного
	     падения и обновляет нормализованное направление гравитации.
	====================
	*/
	virtual void				SetGravity( const idVec3 &newGravity ) = 0;
	/*
	====================
	[EN] GetGravity (pure virtual): returns the gravity vector (direction and
	     magnitude).
	     @return [EN] Reference to the gravity vector.
	             [RU] Ссылка на вектор гравитации.
	[RU] GetGravity (чисто виртуальный): возвращает вектор гравитации
	     (направление и величину).
	====================
	*/
	virtual const idVec3 &		GetGravity( void ) const = 0;
	/*
	====================
	[EN] GetGravityNormal (pure virtual): returns the unit vector pointing "down"
	     along gravity; used to decide whether a contact is ground.
	     @return [EN] Reference to normalized gravity direction.
	             [RU] Ссылка на нормализованное направление гравитации.
	[RU] GetGravityNormal (чисто виртуальный): возвращает единичный вектор «вниз»
	     вдоль гравитации; по нему определяется, является ли контакт полом.
	====================
	*/
	virtual const idVec3 &		GetGravityNormal( void ) const = 0;
	// [EN] Collision queries: ClipTranslation/ClipRotation trace the object's clip
	//      model moving as given and fill a trace_t with the first hit (fraction,
	//      normal, hit entity, etc.). trace_t is the standard trace result struct
	//      of the collision system; "model" allows testing another temporary clip
	//      model instead of the installed one.
	// [RU] Запросы столкновений: ClipTranslation/ClipRotation трассируют клип-модель
	//      объекта при заданном перемещении и заполняют trace_t первым попаданием
	//      (доля пути, нормаль, задетая сущность и т.д.). trace_t — стандартная
	//      структура результата трассировки; "model" позволяет проверить другую
	//      временную клип-модель вместо установленной.
								// get first collision when translating or rotating this physics object
	/*
	====================
	[EN] ClipTranslation (pure virtual): sweeps the object by "translation" and
	     reports the first collision.
	     @param results [EN] Output trace result (overwritten).
	                    [RU] Выходной результат трассировки (перезаписывается).
	     @param translation [EN] Attempted displacement vector (world units).
	                        [RU] Пробуемый вектор смещения (мировые юниты).
	     @param model [EN] Alternative clip model to test, or NULL to use the
	                  object's own clip model.
	                  [RU] Альтернативная клип-модель для проверки или NULL,
	                  чтобы использовать собственную клип-модель объекта.
	[RU] ClipTranslation (чисто виртуальный): проводит свип объекта на
	     "translation" и сообщает о первом столкновении.
	====================
	*/
	virtual void				ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const = 0;
	/*
	====================
	[EN] ClipRotation (pure virtual): sweeps the object through "rotation" and
	     reports the first collision.
	     @param results [EN] Output trace result (overwritten).
	                    [RU] Выходной результат трассировки (перезаписывается).
	     @param rotation [EN] Attempted rotation (axis and angle).
	                     [RU] Пробуемый поворот (ось и угол).
	     @param model [EN] Alternative clip model, or NULL to use the object's own.
	                  [RU] Альтернативная клип-модель или NULL для собственной.
	[RU] ClipRotation (чисто виртуальный): проводит свип объекта на "rotation" и
	     сообщает о первом столкновении.
	====================
	*/
	virtual void				ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const = 0;
	/*
	====================
	[EN] ClipContents (pure virtual): returns the OR of the contents masks of
	     everything the given clip model currently overlaps (0 if none).
	     @param model [EN] Clip model to test against the world.
	                  [RU] Клип-модель для проверки на пересечения с миром.
	     @return [EN] Bit mask of overlapped contents.
	             [RU] Битовая маска пересечённого содержимого.
	[RU] ClipContents (чисто виртуальный): возвращает побитовое ИЛИ масок
	     содержимого всего, с чем пересекается данная клип-модель (0, если ни с чем).
	====================
	*/
	virtual int					ClipContents( const idClipModel *model ) const = 0;
	// [EN] Clip enable/disable and link/unlink. Disabling excludes the clip
	//      model(s) from collision tests; unlinking removes them from the clip
	//      world's spatial structure (cheaper than deleting and re-adding).
	// [RU] Включение/выключение и привязка/отвязка клипов. Disable исключает
	//      клип-модели из проверок столкновений; Unlink убирает их из
	//      пространственной структуры clip-мира (дешевле удаления и добавления).
								// disable/enable the clip models contained by this physics object
	/*
	====================
	[EN] DisableClip (pure virtual): makes the clip model(s) non-colliding
	     without deleting them.
	[RU] DisableClip (чисто виртуальный): делает клип-модели неучаствующими в
	     столкновениях, не удаляя их.
	====================
	*/
	virtual void				DisableClip( void ) = 0;
	/*
	====================
	[EN] EnableClip (pure virtual): re-enables collision for clip models
	     previously disabled with DisableClip().
	[RU] EnableClip (чисто виртуальный): снова включает столкновения для
	     клип-моделей, отключённых через DisableClip().
	====================
	*/
	virtual void				EnableClip( void ) = 0;
	// [EN] Link/unlink control whether the clip model is present in the clip
	//      world (linked) or temporarily removed (unlinked). A physics object
	//      being teleported or toggled often unlinks first to avoid stale
	//      collision state.
	// [RU] Link/unlink управляют тем, находится ли клип-модель в clip-мире
	//      (привязана) или временно изъята (отвязана). Объект физики при
	//      телепортации или переключении часто сначала отвязывается, чтобы не
	//      оставить устаревшее состояние столкновений.
								// link/unlink the clip models contained by this physics object
	/*
	====================
	[EN] UnlinkClip (pure virtual): removes the clip model(s) from the clip
	     world's spatial index so they collide with nothing until LinkClip().
	[RU] UnlinkClip (чисто виртуальный): убирает клип-модели из
	     пространственного индекса clip-мира, пока не будет вызван LinkClip().
	====================
	*/
	virtual void				UnlinkClip( void ) = 0;
	/*
	====================
	[EN] LinkClip (pure virtual): inserts the clip model(s) back into the clip
	     world's spatial index.
	[RU] LinkClip (чисто виртуальный): возвращает клип-модели в
	     пространственный индекс clip-мира.
	====================
	*/
	virtual void				LinkClip( void ) = 0;
	// [EN] Contacts: a contact is a touching point with another object's clip
	//      model (point, normal, distance, entityNum, clip model id). Contacts are
	//      rebuilt by EvaluateContacts() and stored in a list owned by the physics
	//      object.
	// [RU] Контакты: контакт — точка касания с клип-моделью другого объекта
	//      (точка, нормаль, расстояние, entityNum, id клип-модели). Контакты
	//      пересобираются EvaluateContacts() и хранятся в списке физического
	//      объекта.
								// contacts
	/*
	====================
	[EN] EvaluateContacts (pure virtual): finds current contacts between this
	     object and the world/other objects, rebuilding the contact list.
	     @return [EN] True if at least one contact exists.
	             [RU] True, если есть хотя бы один контакт.
	[RU] EvaluateContacts (чисто виртуальный): находит текущие контакты объекта
	     с миром/другими объектами, пересобирая список контактов.
	====================
	*/
	virtual bool				EvaluateContacts( void ) = 0;
	/*
	====================
	[EN] GetNumContacts (pure virtual): number of contacts in the current list.
	     @return [EN] Contact count.
	             [RU] Количество контактов.
	[RU] GetNumContacts (чисто виртуальный): число контактов в текущем списке.
	====================
	*/
	virtual int					GetNumContacts( void ) const = 0;
	/*
	====================
	[EN] GetContact (pure virtual): random access to a contact from the list.
	     @param num [EN] Contact index, 0 <= num < GetNumContacts(); no bounds
	                check in release builds.
	                [RU] Индекс контакта, 0 <= num < GetNumContacts(); проверки
	                границ в release-сборке нет.
	     @return [EN] Reference to the contact info.
	             [RU] Ссылка на информацию о контакте.
	[RU] GetContact (чисто виртуальный): доступ к контакту по индексу.
	====================
	*/
	virtual const contactInfo_t &GetContact( int num ) const = 0;
	/*
	====================
	[EN] ClearContacts (pure virtual): removes all contacts and unregisters this
	     physics object from the contact lists of the entities it touched.
	[RU] ClearContacts (чисто виртуальный): очищает все контакты и убирает этот
	     физический объект из списков контактных сущностей, которых он касался.
	====================
	*/
	virtual void				ClearContacts( void ) = 0;
	/*
	====================
	[EN] AddContactEntity (pure virtual): remembers an entity touched by this
	     physics object so it can be activated (woken up) later.
	     @param e [EN] Entity to add to the contact entity list.
	              [RU] Сущность, добавляемая в список контактных сущностей.
	[RU] AddContactEntity (чисто виртуальный): запоминает сущность, задетую этим
	     физическим объектом, чтобы позже её можно было активировать (разбудить).
	====================
	*/
	virtual void				AddContactEntity( idEntity *e ) = 0;
	/*
	====================
	[EN] RemoveContactEntity (pure virtual): removes an entity from the contact
	     entity list (called when that entity is deleted or no longer touched).
	     @param e [EN] Entity to remove.
	              [RU] Удаляемая сущность.
	[RU] RemoveContactEntity (чисто виртуальный): удаляет сущность из списка
	     контактных сущностей (вызывается при удалении сущности или прекращении
	     касания).
	====================
	*/
	virtual void 				RemoveContactEntity( idEntity *e ) = 0;
	// [EN] Ground contacts: a contact is "ground" when its surface normal points
	//      opposite to the gravity normal (i.e. the surface supports the object
	//      against gravity, normal * -gravityNormal > 0).
	// [RU] Контакты с полом: контакт считается «полом», если нормаль поверхности
	//      направлена против гравитации (поверхность удерживает объект,
	//      normal * -gravityNormal > 0).
								// ground contacts
	/*
	====================
	[EN] HasGroundContacts (pure virtual): returns true if any contact is with
	     ground relative to gravity.
	     @return [EN] True if standing on ground.
	             [RU] True, если объект стоит на полу/земле.
	[RU] HasGroundContacts (чисто виртуальный): возвращает true, если есть
	     контакт с полом относительно гравитации.
	====================
	*/
	virtual bool				HasGroundContacts( void ) const = 0;
	/*
	====================
	[EN] IsGroundEntity (pure virtual): checks whether the physics object stands
	     on the entity with the given entity number.
	     @param entityNum [EN] Entity number (index in gameLocal.entities).
	                      [RU] Номер сущности (индекс в gameLocal.entities).
	     @return [EN] True if a ground contact belongs to that entity.
	             [RU] True, если контакт с полом принадлежит этой сущности.
	[RU] IsGroundEntity (чисто виртуальный): проверяет, стоит ли объект на
	     сущности с указанным номером.
	====================
	*/
	virtual bool				IsGroundEntity( int entityNum ) const = 0;
	/*
	====================
	[EN] IsGroundClipModel (pure virtual): like IsGroundEntity, but also requires
	     a specific clip model index of that entity.
	     @param entityNum [EN] Entity number owning the clip model.
	                      [RU] Номер сущности-владельца клип-модели.
	     @param id [EN] Clip model index on that entity.
	               [RU] Индекс клип-модели у этой сущности.
	     @return [EN] True if that exact clip model supports the object.
	             [RU] True, если именно эта клип-модель служит опорой.
	[RU] IsGroundClipModel (чисто виртуальный): как IsGroundEntity, но требует
	     ещё и конкретный индекс клип-модели этой сущности.
	====================
	*/
	virtual bool				IsGroundClipModel( int entityNum, int id ) const = 0;
	// [EN] Master entity: a "master" is another entity (for example a moving
	//      platform or a security camera base) to which this physics object is
	//      attached. Its origin/axis follow the master's; orientated=true also
	//      makes orientation follow the master.
	// [RU] Мастер-сущность: «мастер» — другая сущность (например, движущаяся
	//      платформа или основание камеры), к которой привязан этот физический
	//      объект. Его позиция/оси следуют за мастером; orientated=true также
	//      заставляет ориентацию следовать за мастером.
								// set the master entity for objects bound to a master
	/*
	====================
	[EN] SetMaster (pure virtual): binds the physics object to a master entity
	     (NULL detaches it).
	     @param master [EN] Master entity, or NULL to detach.
	                   [RU] Мастер-сущность или NULL, чтобы отвязать.
	     @param orientated [EN] If true, orientation is locked to the master too
	                       (default true).
	                       [RU] Если true, ориентация тоже привязана к мастеру
	                       (по умолчанию true).
	[RU] SetMaster (чисто виртуальный): привязывает физический объект к
	     мастер-сущности (NULL — отвязать).
	====================
	*/
	virtual void				SetMaster( idEntity *master, const bool orientated = true ) = 0;
	// [EN] Pushed state: when an entity is pushed (e.g. by the player or a moving
	//      object) the physics records its velocity before/after the push for a
	//      short time so "being pushed" effects and movement can use it.
	// [RU] Состояние толчка: когда сущность толкают (игрок или движущийся
	//      объект), физика на короткое время запоминает скорость до/после толчка,
	//      чтобы эффекты «толкания» и перемещение могли её использовать.
								// set pushed state
	/*
	====================
	[EN] SetPushed (pure virtual): marks the object as pushed and computes the
	     pushed velocity over the given time delta.
	     @param deltaTime [EN] Time over which the push happened, milliseconds.
	                      [RU] Время, за которое произошёл толчок, миллисекунды.
	[RU] SetPushed (чисто виртуальный): помечает объект как толкаемый и вычисляет
	     скорость толчка за заданный интервал времени.
	====================
	*/
	virtual void				SetPushed( int deltaTime ) = 0;
	/*
	====================
	[EN] GetPushedLinearVelocity (pure virtual): linear velocity acquired from
	     the last push.
	     @param id [EN] Clip model index (default 0).
	               [RU] Индекс клип-модели (по умолчанию 0).
	     @return [EN] Reference to pushed linear velocity (world units/second).
	             [RU] Ссылка на линейную скорость толчка (мировые юниты/с).
	[RU] GetPushedLinearVelocity (чисто виртуальный): линейная скорость,
	     полученная от последнего толчка.
	====================
	*/
	virtual const idVec3 &		GetPushedLinearVelocity( const int id = 0 ) const = 0;
	/*
	====================
	[EN] GetPushedAngularVelocity (pure virtual): angular velocity acquired from
	     the last push.
	     @param id [EN] Clip model index (default 0).
	               [RU] Индекс клип-модели (по умолчанию 0).
	     @return [EN] Reference to pushed angular velocity (radians/second).
	             [RU] Ссылка на угловую скорость толчка (радианы/секунду).
	[RU] GetPushedAngularVelocity (чисто виртуальный): угловая скорость,
	     полученная от последнего толчка.
	====================
	*/
	virtual const idVec3 &		GetPushedAngularVelocity( const int id = 0 ) const = 0;
	// [EN] Blocking info: when movement was blocked last frame, the physics keeps
	//      the trace_t of the blocking hit and the blocking entity. A trace_t
	//      holds the hit fraction, end position, surface normal and the clip
	//      model/entity hit.
	// [RU] Информация о блокировке: если движение было заблокировано в прошлом
	//      кадре, физика хранит trace_t блокирующего попадания и сущность-блокер.
	//      trace_t содержит долю пути, конечную позицию, нормаль поверхности и
	//      задётые клип-модель/сущность.
								// get blocking info, returns NULL if the object is not blocked
	/*
	====================
	[EN] GetBlockingInfo (pure virtual): returns the trace of the blocking hit,
	     or NULL if the object is not blocked.
	     @return [EN] Pointer to blocking trace result, or NULL when not blocked.
	             [RU] Указатель на результат блокирующей трассировки или NULL,
	             если объект не заблокирован.
	[RU] GetBlockingInfo (чисто виртуальный): возвращает трассировку
	     блокирующего попадания или NULL, если объект не заблокирован.
	====================
	*/
	virtual const trace_t *		GetBlockingInfo( void ) const = 0;
	/*
	====================
	[EN] GetBlockingEntity (pure virtual): returns the entity that blocked the
	     last move, or NULL if none.
	     @return [EN] Blocking entity pointer, or NULL.
	             [RU] Указатель на блокирующую сущность или NULL.
	[RU] GetBlockingEntity (чисто виртуальный): возвращает сущность,
	     заблокировавшую последнее движение, или NULL.
	====================
	*/
	virtual idEntity *			GetBlockingEntity( void ) const = 0;
	// [EN] Predefined-motion end times: for parametric/scripted motion these
	//      return the game time in milliseconds when the current linear/angular
	//      move reaches its destination (0 if unknown/no move). They let scripts
	//      and pushed entities know when motion ends.
	// [RU] Время окончания заданного движения: для параметрического/скриптового
	//      движения возвращают игровое время в миллисекундах, когда текущее
	//      линейное/угловое перемещение достигнет цели (0, если неизвестно/нет
	//      движения). Нужны скриптам и толкаемым сущностям.
								// movement end times in msec for reached events at the end of predefined motion
	/*
	====================
	[EN] GetLinearEndTime (pure virtual): end time of the current linear move.
	     @return [EN] Game time in milliseconds, or 0 if not applicable.
	             [RU] Игровое время в миллисекундах или 0, если неприменимо.
	[RU] GetLinearEndTime (чисто виртуальный): время окончания текущего
	     линейного перемещения.
	====================
	*/
	virtual int					GetLinearEndTime( void ) const = 0;
	/*
	====================
	[EN] GetAngularEndTime (pure virtual): end time of the current angular move.
	     @return [EN] Game time in milliseconds, or 0 if not applicable.
	             [RU] Игровое время в миллисекундах или 0, если неприменимо.
	[RU] GetAngularEndTime (чисто виртуальный): время окончания текущего
	     углового перемещения.
	====================
	*/
	virtual int					GetAngularEndTime( void ) const = 0;
	// [EN] Networking: WriteToSnapshot/ReadFromSnapshot serialize the physics
	//      state into/from a delta bit message for client-server snapshots, so
	//      clients can predict/reproduce object motion without full savegames.
	// [RU] Сеть: WriteToSnapshot/ReadFromSnapshot сериализуют состояние физики в
	//      дельта-сообщение (idBitMsgDelta) и обратно для снапшотов клиент-сервер,
	//      чтобы клиенты могли предсказывать/воспроизводить движение объектов без
	//      полных сохранений.
								// networking
	/*
	====================
	[EN] WriteToSnapshot (pure virtual): writes the physics state into a network
	     snapshot delta message (no-op by default in simple physics models).
	     @param msg [EN] Bit message delta to write into.
	                [RU] Дельта-сообщение (битовый буфер) для записи.
	[RU] WriteToSnapshot (чисто виртуальный): записывает состояние физики в
	     дельта-сообщение сетевого снапшота (в простых моделях физики — пусто).
	====================
	*/
	virtual void				WriteToSnapshot( idBitMsgDelta &msg ) const = 0;
	/*
	====================
	[EN] ReadFromSnapshot (pure virtual): reads the physics state from a network
	     snapshot delta message (no-op by default in simple physics models).
	     @param msg [EN] Bit message delta to read from.
	                [RU] Дельта-сообщение (битовый буфер) для чтения.
	[RU] ReadFromSnapshot (чисто виртуальный): читает состояние физики из
	     дельта-сообщения сетевого снапшота (в простых моделях физики — пусто).
	====================
	*/
	virtual void				ReadFromSnapshot( const idBitMsgDelta &msg ) = 0;
};

#endif /* !__PHYSICS_H__ */
