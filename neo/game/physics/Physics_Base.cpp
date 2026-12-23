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

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

/*
===============================================================================

	[EN] File overview: implementation of idPhysics_Base, the shared concrete
	base class for clip-model based physics in Doom 3. Most methods here are
	neutral stubs (return 0/NULL/false/vec3_origin or do nothing) so that simple
	physics models inherit sensible defaults; the useful shared logic is contact
	and ground-contact bookkeeping (contacts list, contactEntities list, ground
	queries), gravity storage, the IsOutsideWorld check and the DrawVelocity
	debug visualization. Concrete physics classes (idPhysics_Static,
	idPhysics_RigidBody, idPhysics_Parametric, ...) override the stubs they need.

	Terms used below:
	- clip model (idClipModel): collision shape placed in the collision world.
	- clip world (idClip): broadphase + trace/contact queries against all models.
	- trace_t: result of a trace/sweep (fraction 0..1, end position, normal, hit
	  entity number and clip model id).
	- contactInfo_t: one touching point (point, normal, dist, entityNum, id, ...).
	- contents/clipMask: bit flags of collision groups (what a model is / what it
	  collides with).
	- entityNum: index of an entity in gameLocal.entities[].

	[RU] Обзор файла: реализация idPhysics_Base — общего конкретного базового
	класса для физики на основе клип-моделей в Doom 3. Большинство методов здесь —
	нейтральные заглушки (возвращают 0/NULL/false/vec3_origin или ничего не
	делают), чтобы простые физические модели получали разумные значения по
	умолчанию; полезная общая логика — учёт контактов и контактов с полом
	(список contacts, список contactEntities, проверки пола), хранение
	гравитации, проверка IsOutsideWorld и отладочная визуализация DrawVelocity.
	Конкретные классы физики (idPhysics_Static, idPhysics_RigidBody,
	idPhysics_Parametric и т.д.) переопределяют нужные им заглушки.

	Термины ниже:
	- клип-модель (idClipModel): форма столкновений, размещённая в мире коллизий.
	- clip-мир (idClip): широкофазный поиск + трассировки/контакты по всем моделям.
	- trace_t: результат трассировки/свипа (доля 0..1, конечная позиция, нормаль,
	  номер задетой сущности и id клип-модели).
	- contactInfo_t: одна точка касания (точка, нормаль, dist, entityNum, id, ...).
	- contents/clipMask: битовые флаги групп столкновений (чем является модель /
	  с чем сталкивается).
	- entityNum: индекс сущности в gameLocal.entities[].

===============================================================================
*/

/*
===============================================================================

	[EN] CLASS_DECLARATION: registers idPhysics_Base as a concrete class derived
	     from idPhysics in the Doom 3 class system (reflection/savegame metadata).
	     END_CLASS closes the class description. Macros are untouched.
	[RU] CLASS_DECLARATION: регистрирует idPhysics_Base как конкретный класс,
	     производный от idPhysics, в системе классов Doom 3 (метаданные
	     рефлексии/сохранений). END_CLASS закрывает описание класса. Макросы не
	     изменены.

===============================================================================
*/
CLASS_DECLARATION( idPhysics, idPhysics_Base )
END_CLASS

/*
================
idPhysics_Base::idPhysics_Base
================
*/
/*
	====================
	[EN] idPhysics_Base: constructor. Initializes the base state: self = NULL
	     (no owning entity yet), clipMask = 0 (no collision mask), copies the
	     current map gravity via SetGravity(gameLocal.GetGravity()) and clears the
	     contact list. Derived constructors usually call SetSelf() afterwards.
	[RU] idPhysics_Base: конструктор. Инициализирует базовое состояние:
	     self = NULL (владеющей сущности ещё нет), clipMask = 0 (маска
	     столкновений не задана), копирует текущую гравитацию карты через
	     SetGravity(gameLocal.GetGravity()) и очищает список контактов.
	     Производные конструкторы обычно затем вызывают SetSelf().
	====================
	*/
idPhysics_Base::idPhysics_Base( void ) {
	self = NULL;
	clipMask = 0;
	// [EN] Take the gravity vector from the current map (gameLocal), which also
	//      computes gravityNormal for ground checks.
	// [RU] Берём вектор гравитации текущей карты (gameLocal), заодно вычисляется
	//      gravityNormal для проверок пола.
	SetGravity( gameLocal.GetGravity() );
	ClearContacts();
}

/*
================
idPhysics_Base::~idPhysics_Base
================
*/
/*
	====================
	[EN] ~idPhysics_Base: destructor. Steps:
	     1) If an owning entity still points back to this object (its GetPhysics()
	        equals this), clear that pointer with self->SetPhysics(NULL).
	     2) idForce::DeletePhysics(this) notifies every registered force that
	        this physics object is going away, so forces drop dangling pointers.
	     3) ClearContacts() unregisters this object from all touched entities and
	        empties the contact list.
	[RU] ~idPhysics_Base: деструктор. Шаги:
	     1) Если владеющая сущность всё ещё ссылается на этот объект (её
	        GetPhysics() равен this), сбрасываем указатель через
	        self->SetPhysics(NULL).
	     2) idForce::DeletePhysics(this) уведомляет все зарегистрированные силы об
	        удалении этого физического объекта, чтобы силы сбросили висячие
	        указатели.
	     3) ClearContacts() отписывает объект от всех задетых сущностей и очищает
	        список контактов.
	====================
	*/
idPhysics_Base::~idPhysics_Base( void ) {
	// [EN] Detach from the owning entity only if it still references us (another
	//      physics object may already have replaced us in the meantime).
	// [RU] Отвязываемся от владеющей сущности, только если она ещё ссылается
	//      на нас (за это время её мог заменить другой физический объект).
	if ( self && self->GetPhysics() == this ) {
		self->SetPhysics( NULL );
	}
	// [EN] Tell all idForce generators that this physics object is being removed.
	// [RU] Сообщаем всем генераторам idForce, что этот физический объект удаляется.
	idForce::DeletePhysics( this );
	// [EN] Unregister from contact entities and empty the contacts list.
	// [RU] Отписываемся от контактных сущностей и очищаем список контактов.
	ClearContacts();
}

/*
================
idPhysics_Base::Save
================
*/
/*
	====================
	[EN] Save: writes the complete idPhysics_Base state to a savegame in this
	     order: owning entity reference (WriteObject handles idEntity*), clipMask,
	     gravityVector, gravityNormal, then contacts count followed by each
	     contactInfo_t, then contactEntities count followed by each idEntityPtr
	     (contactEntity_t::Save). Derived classes call this base Save() and add
	     their own fields. See idSaveGame for the archive format.
	     @param savefile [EN] Savegame writer supplied by the game's save system.
	                     [RU] Объект записи сохранения, переданный системой сохранений игры.
	[RU] Save: записывает полное состояние idPhysics_Base в сохранение в таком
	     порядке: ссылка на владеющую сущность (WriteObject для idEntity*),
	     clipMask, gravityVector, gravityNormal, затем число контактов и каждый
	     contactInfo_t, затем число contactEntities и каждый idEntityPtr
	     (contactEntity_t::Save). Производные классы вызывают этот базовый Save()
	     и добавляют свои поля. Формат архива см. в idSaveGame.
	====================
	*/
void idPhysics_Base::Save( idSaveGame *savefile ) const {
	// [EN] i: shared loop counter used for both the contacts and contactEntities
	//      serialization loops below.
	// [RU] i: общий счётчик циклов для сериализации списков contacts и
	//      contactEntities ниже.
	int i;

	// [EN] Entity back-pointer; the save system maps the object pointer to an
	//      entity index and writes a NULL/valid reference.
	// [RU] Обратный указатель на сущность; система сохранений отображает
	//      указатель объекта в индекс сущности и пишет NULL/корректную ссылку.
	savefile->WriteObject( self );
	savefile->WriteInt( clipMask );
	savefile->WriteVec3( gravityVector );
	savefile->WriteVec3( gravityNormal );

	// [EN] Write how many contacts follow, then each contact entry.
	// [RU] Пишем, сколько контактов идёт следом, затем каждую запись контакта.
	savefile->WriteInt( contacts.Num() );
	for ( i = 0; i < contacts.Num(); i++ ) {
		savefile->WriteContactInfo( contacts[i] );
	}

	// [EN] Write how many contact entities follow, then each safe entity pointer.
	// [RU] Пишем, сколько контактных сущностей идёт следом, затем каждый
	//      безопасный указатель на сущность.
	savefile->WriteInt( contactEntities.Num() );
	for ( i = 0; i < contactEntities.Num(); i++ ) {
		contactEntities[i].Save( savefile );
	}
}

/*
================
idPhysics_Base::Restore
================
*/
/*
	====================
	[EN] Restore: reads the state written by Save() in the same order: owning
	     entity reference, clipMask, both gravity vectors, the contacts list
	     (count first, then entries after resizing the list) and the
	     contactEntities list (count, resize, then each idEntityPtr::Restore).
	     @param savefile [EN] Savegame reader supplied by the game's save system.
	                     [RU] Объект чтения сохранения, переданный системой сохранений игры.
	[RU] Restore: читает состояние, записанное Save(), в том же порядке: ссылка на
	     владеющую сущность, clipMask, оба вектора гравитации, список contacts
	     (сначала число, затем элементы после изменения размера списка) и список
	     contactEntities (число, изменение размера, затем idEntityPtr::Restore для
	     каждого).
	====================
	*/
void idPhysics_Base::Restore( idRestoreGame *savefile ) {
	// [EN] i: loop counter for contacts and contactEntities; num: temporary count
	//      read from the file so the lists can be resized before reading entries.
	// [RU] i: счётчик циклов контактов и contactEntities; num: временное число,
	//      прочитанное из файла, чтобы изменить размер списков до чтения элементов.
	int i, num;

	// [EN] reinterpret_cast<idClass *&>(self) lets the archive reader fill the
	//      entity pointer through a base-class reference (original id Tech 4
	//      idiom for serializing object pointers).
	// [RU] reinterpret_cast<idClass *&>(self) позволяет архиву заполнить указатель
	//      на сущность через ссылку на базовый класс (оригинальный приём id Tech 4
	//      для сериализации указателей на объекты).
	savefile->ReadObject( reinterpret_cast<idClass *&>( self ) );
	savefile->ReadInt( clipMask );
	savefile->ReadVec3( gravityVector );
	savefile->ReadVec3( gravityNormal );

	// [EN] Read contacts: resize the list to the stored count, then read entries.
	// [RU] Читаем контакты: меняем размер списка на сохранённое число, затем
	//      читаем элементы.
	savefile->ReadInt( num );
	contacts.SetNum( num );
	for ( i = 0; i < contacts.Num(); i++ ) {
		savefile->ReadContactInfo( contacts[i] );
	}

	// [EN] Read contact entities the same way (safe idEntityPtr entries).
	// [RU] Тем же способом читаем контактные сущности (безопасные idEntityPtr).
	savefile->ReadInt( num );
	contactEntities.SetNum( num );
	for ( i = 0; i < contactEntities.Num(); i++ ) {
		contactEntities[i].Restore( savefile );
	}
}

/*
================
idPhysics_Base::SetSelf
================
*/
/*
	====================
	[EN] SetSelf: stores the owning entity pointer in self.
	     @param e [EN] Entity that owns/uses this physics object; must not be
	              NULL (checked by assert in debug builds).
	              [RU] Сущность, владеющая этим физическим объектом/использующая
	              его; не может быть NULL (проверяется assert в отладочной сборке).
	[RU] SetSelf: сохраняет указатель на владеющую сущность в self.
	====================
	*/
void idPhysics_Base::SetSelf( idEntity *e ) {
	// [EN] Debug-only check that the caller did not pass NULL.
	// [RU] Проверка только в отладочной сборке, что вызывающий не передал NULL.
	assert( e );
	self = e;
}

/*
================
idPhysics_Base::SetClipModel
================
*/
/*
	====================
	[EN] SetClipModel: base stub does nothing — idPhysics_Base does not store
	     clip models. Derived classes override this to install a collision model.
	     @param model [EN] Clip model to install (unused in base).
	                  [RU] Устанавливаемая клип-модель (в базе не используется).
	     @param density [EN] Density for mass/inertia (unused in base).
	                    [RU] Плотность для массы/инерции (в базе не используется).
	     @param id [EN] Clip model slot index (unused in base).
	               [RU] Индекс слота клип-модели (в базе не используется).
	     @param freeOld [EN] Delete previous model if true (unused in base).
	                    [RU] Удалить предыдущую модель, если true (в базе не используется).
	[RU] SetClipModel: базовая заглушка ничего не делает — idPhysics_Base не хранит
	     клип-модели. Производные классы переопределяют метод, чтобы установить
	     модель столкновений.
	====================
	*/
void idPhysics_Base::SetClipModel( idClipModel *model, float density, int id, bool freeOld ) {
}

/*
================
idPhysics_Base::GetClipModel
================
*/
/*
	====================
	[EN] GetClipModel: base stub always returns NULL (no model stored here).
	     @param id [EN] Clip model slot index (unused in base).
	               [RU] Индекс слота клип-модели (в базе не используется).
	     @return [EN] Always NULL in the base class.
	             [RU] В базовом классе всегда NULL.
	[RU] GetClipModel: базовая заглушка всегда возвращает NULL (модель здесь не
	     хранится).
	====================
	*/
idClipModel *idPhysics_Base::GetClipModel( int id ) const {
	return NULL;
}

/*
================
idPhysics_Base::GetNumClipModels
================
*/
/*
	====================
	[EN] GetNumClipModels: base stub always returns 0.
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetNumClipModels: базовая заглушка всегда возвращает 0.
	====================
	*/
int idPhysics_Base::GetNumClipModels( void ) const {
	return 0;
}

/*
================
idPhysics_Base::SetMass
================
*/
/*
	====================
	[EN] SetMass: base stub does nothing (base object is treated as massless).
	     @param mass [EN] New mass (unused in base).
	                 [RU] Новая масса (в базе не используется).
	     @param id [EN] Clip model index or -1 for whole object (unused in base).
	               [RU] Индекс клип-модели или -1 для всего объекта (в базе не используется).
	[RU] SetMass: базовая заглушка ничего не делает (объект считается невесомым).
	====================
	*/
void idPhysics_Base::SetMass( float mass, int id ) {
}

/*
================
idPhysics_Base::GetMass
================
*/
/*
	====================
	[EN] GetMass: base stub always returns 0.0f (massless/static object).
	     @param id [EN] Clip model index or -1 for whole object (unused in base).
	               [RU] Индекс клип-модели или -1 для всего объекта (в базе не используется).
	     @return [EN] Always 0.0f in the base class.
	             [RU] В базовом классе всегда 0.0f.
	[RU] GetMass: базовая заглушка всегда возвращает 0.0f (невесомый/статический объект).
	====================
	*/
float idPhysics_Base::GetMass( int id ) const {
	return 0.0f;
}

/*
================
idPhysics_Base::SetContents
================
*/
/*
	====================
	[EN] SetContents: base stub does nothing (there is no clip model here to
	     change contents on).
	     @param contents [EN] New contents bit mask (unused in base).
	                    [RU] Новая битовая маска содержимого (в базе не используется).
	     @param id [EN] Clip model index or -1 (unused in base).
	               [RU] Индекс клип-модели или -1 (в базе не используется).
	[RU] SetContents: базовая заглушка ничего не делает (здесь нет клип-модели,
	     у которой можно менять содержимое).
	====================
	*/
void idPhysics_Base::SetContents( int contents, int id ) {
}

/*
================
idPhysics_Base::SetClipMask
================
*/
/*
	====================
	[EN] GetContents: base stub always returns 0 (no contents).
	     Note: the original separator comment above says "idPhysics_Base::SetClipMask"
	     although the function below is GetContents — a copy-paste slip in the
	     original source; it is preserved untouched.
	     @param id [EN] Clip model index or -1 (unused in base).
	               [RU] Индекс клип-модели или -1 (в базе не используется).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetContents: базовая заглушка всегда возвращает 0 (содержимого нет).
	     Примечание: исходный комментарий-разделитель выше гласит
	     «idPhysics_Base::SetClipMask», хотя ниже находится GetContents — опечатка
	     копированием в оригинальном коде; она сохранена без изменений.
	====================
	*/
int idPhysics_Base::GetContents( int id ) const {
	return 0;
}

/*
================
idPhysics_Base::SetClipMask
================
*/
/*
	====================
	[EN] SetClipMask: stores the collision mask in the clipMask member. The base
	     class keeps a single shared mask and ignores "id".
	     @param mask [EN] Contents bits this object collides with.
	                 [RU] Биты содержимого, с которым сталкивается объект.
	     @param id [EN] Clip model index (ignored; single mask shared by base).
	               [RU] Индекс клип-модели (игнорируется; в базе одна общая маска).
	[RU] SetClipMask: сохраняет маску столкновений в поле clipMask. Базовый класс
	     хранит одну общую маску и игнорирует "id".
	====================
	*/
void idPhysics_Base::SetClipMask( int mask, int id ) {
	clipMask = mask;
}

/*
================
idPhysics_Base::GetClipMask
================
*/
/*
	====================
	[EN] GetClipMask: returns the shared clipMask set by SetClipMask().
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Current collision mask bits.
	             [RU] Текущие биты маски столкновений.
	[RU] GetClipMask: возвращает общую маску clipMask, заданную SetClipMask().
	====================
	*/
int idPhysics_Base::GetClipMask( int id ) const {
	return clipMask;
}

/*
================
idPhysics_Base::GetBounds
================
*/
/*
	====================
	[EN] GetBounds: base stub always returns bounds_zero (a zero-sized box at the
	     origin) because no clip model is stored in the base class.
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to the global bounds_zero constant.
	             [RU] Ссылка на глобальную константу bounds_zero.
	[RU] GetBounds: базовая заглушка всегда возвращает bounds_zero (нулевой
	     параллелепипед в начале координат), так как клип-модель в базовом классе
	     не хранится.
	====================
	*/
const idBounds &idPhysics_Base::GetBounds( int id ) const {
	return bounds_zero;
}

/*
================
idPhysics_Base::GetAbsBounds
================
*/
/*
	====================
	[EN] GetAbsBounds: base stub always returns bounds_zero (no origin/axis
	     transform is applied because there is no clip model).
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to bounds_zero.
	             [RU] Ссылка на bounds_zero.
	[RU] GetAbsBounds: базовая заглушка всегда возвращает bounds_zero (преобразование
	     по позиции/осям не применяется, клип-модели нет).
	====================
	*/
const idBounds &idPhysics_Base::GetAbsBounds( int id ) const {
	return bounds_zero;
}

/*
================
idPhysics_Base::Evaluate
================
*/
/*
	====================
	[EN] Evaluate: base stub does nothing and returns false, i.e. the object
	     never moves. Derived classes override it with actual simulation.
	     @param timeStepMSec [EN] Step length in milliseconds (unused in base).
	                        [RU] Длительность шага в миллисекундах (в базе не используется).
	     @param endTimeMSec [EN] Absolute end time in milliseconds (unused in base).
	                       [RU] Абсолютное время окончания в миллисекундах (в базе не используется).
	     @return [EN] Always false in the base class.
	             [RU] В базовом классе всегда false.
	[RU] Evaluate: базовая заглушка ничего не делает и возвращает false, то есть
	     объект не движется. Производные классы переопределяют метод реальной
	     симуляцией.
	====================
	*/
bool idPhysics_Base::Evaluate( int timeStepMSec, int endTimeMSec ) {
	return false;
}

/*
================
idPhysics_Base::UpdateTime
================
*/
/*
	====================
	[EN] UpdateTime: base stub is a no-op; the base class keeps no physics clock.
	     @param endTimeMSec [EN] New absolute game time in milliseconds (unused).
	                       [RU] Новое абсолютное игровое время в миллисекундах (не используется).
	[RU] UpdateTime: базовая заглушка ничего не делает; базовый класс не хранит
	     часы физики.
	====================
	*/
void idPhysics_Base::UpdateTime( int endTimeMSec ) {
}

/*
================
idPhysics_Base::GetTime
================
*/
/*
	====================
	[EN] GetTime: base stub always returns 0 (no clock).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetTime: базовая заглушка всегда возвращает 0 (часов нет).
	====================
	*/
int idPhysics_Base::GetTime( void ) const {
	return 0;
}

/*
================
idPhysics_Base::GetImpactInfo
================
*/
/*
	====================
	[EN] GetImpactInfo: base stub only zeroes the output struct. That gives
	     invMass = 0 and invInertiaTensor = 0, which describes an immovable
	     (static) body: impulses cannot change its velocity.
	     @param id [EN] Clip model index that was hit (unused in base).
	               [RU] Индекс клип-модели, по которой пришёлся удар (в базе не используется).
	     @param point [EN] Impact point in world coordinates (unused in base).
	                  [RU] Точка удара в мировых координатах (в базе не используется).
	     @param info [EN] Output impact information; zero-filled here.
	                 [RU] Выходная информация об ударе; здесь заполняется нулями.
	[RU] GetImpactInfo: базовая заглушка только обнуляет выходную структуру. Это
	     даёт invMass = 0 и invInertiaTensor = 0, что описывает неподвижное
	     (статическое) тело: импульсы не могут изменить его скорость.
	====================
	*/
void idPhysics_Base::GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const {
	// [EN] Zero all fields (invMass = 0, invInertiaTensor = 0, position = 0, velocity = 0).
	// [RU] Обнуляем все поля (invMass = 0, invInertiaTensor = 0, position = 0, velocity = 0).
	memset( info, 0, sizeof( *info ) );
}

/*
================
idPhysics_Base::ApplyImpulse
================
*/
/*
	====================
	[EN] ApplyImpulse: base stub ignores the impulse (immovable body).
	     @param id [EN] Clip model index (unused).
	               [RU] Индекс клип-модели (не используется).
	     @param point [EN] Application point in world coordinates (unused).
	                  [RU] Точка приложения в мировых координатах (не используется).
	     @param impulse [EN] Impulse vector (unused).
	                    [RU] Вектор импульса (не используется).
	[RU] ApplyImpulse: базовая заглушка игнорирует импульс (неподвижное тело).
	====================
	*/
void idPhysics_Base::ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse ) {
}

/*
================
idPhysics_Base::AddForce
================
*/
/*
	====================
	[EN] AddForce: base stub ignores the force (immovable body).
	     @param id [EN] Clip model index (unused).
	               [RU] Индекс клип-модели (не используется).
	     @param point [EN] Application point in world coordinates (unused).
	                  [RU] Точка приложения в мировых координатах (не используется).
	     @param force [EN] Force vector (unused).
	                  [RU] Вектор силы (не используется).
	[RU] AddForce: базовая заглушка игнорирует силу (неподвижное тело).
	====================
	*/
void idPhysics_Base::AddForce( const int id, const idVec3 &point, const idVec3 &force ) {
}

/*
================
idPhysics_Base::Activate
================
*/
/*
	====================
	[EN] Activate: base stub is a no-op (the base object has no sleep state).
	[RU] Activate: базовая заглушка ничего не делает (у базового объекта нет
	     состояния сна).
	====================
	*/
void idPhysics_Base::Activate( void ) {
}

/*
================
idPhysics_Base::PutToRest
================
*/
/*
	====================
	[EN] PutToRest: base stub is a no-op (base object is always at rest).
	[RU] PutToRest: базовая заглушка ничего не делает (базовый объект всегда в покое).
	====================
	*/
void idPhysics_Base::PutToRest( void ) {
}

/*
================
idPhysics_Base::IsAtRest
================
*/
/*
	====================
	[EN] IsAtRest: base stub always returns true.
	     @return [EN] Always true in the base class.
	             [RU] В базовом классе всегда true.
	[RU] IsAtRest: базовая заглушка всегда возвращает true.
	====================
	*/
bool idPhysics_Base::IsAtRest( void ) const {
	return true;
}

/*
================
idPhysics_Base::GetRestStartTime
================
*/
/*
	====================
	[EN] GetRestStartTime: base stub always returns 0 (no rest timer).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetRestStartTime: базовая заглушка всегда возвращает 0 (таймера покоя нет).
	====================
	*/
int idPhysics_Base::GetRestStartTime( void ) const {
	return 0;
}

/*
================
idPhysics_Base::IsPushable
================
*/
/*
	====================
	[EN] IsPushable: base stub always returns true.
	     @return [EN] Always true in the base class.
	             [RU] В базовом классе всегда true.
	[RU] IsPushable: базовая заглушка всегда возвращает true.
	====================
	*/
bool idPhysics_Base::IsPushable( void ) const {
	return true;
}

/*
================
idPhysics_Base::SaveState
================
*/
/*
	====================
	[EN] SaveState: base stub is a no-op (no simulation state to back up).
	[RU] SaveState: базовая заглушка ничего не делает (нет состояния симуляции
	     для резервной копии).
	====================
	*/
void idPhysics_Base::SaveState( void ) {
}

/*
================
idPhysics_Base::RestoreState
================
*/
/*
	====================
	[EN] RestoreState: base stub is a no-op (nothing was saved).
	[RU] RestoreState: базовая заглушка ничего не делает (сохранять было нечего).
	====================
	*/
void idPhysics_Base::RestoreState( void ) {
}

/*
================
idPhysics_Base::SetOrigin
================
*/
/*
	====================
	[EN] SetOrigin: base stub is a no-op; derived classes move their clip model.
	     @param newOrigin [EN] New origin (world or master space; unused in base).
	                      [RU] Новое начало координат (мировое или мастер-пространство; в базе не используется).
	     @param id [EN] Clip model index or -1 (unused in base).
	               [RU] Индекс клип-модели или -1 (в базе не используется).
	[RU] SetOrigin: базовая заглушка ничего не делает; производные классы двигают
	     свою клип-модель.
	====================
	*/
void idPhysics_Base::SetOrigin( const idVec3 &newOrigin, int id ) {
}

/*
================
idPhysics_Base::SetAxis
================
*/
/*
	====================
	[EN] SetAxis: base stub is a no-op; derived classes set their clip model axis.
	     @param newAxis [EN] New 3x3 orientation matrix (unused in base).
	                    [RU] Новая матрица ориентации 3x3 (в базе не используется).
	     @param id [EN] Clip model index or -1 (unused in base).
	               [RU] Индекс клип-модели или -1 (в базе не используется).
	[RU] SetAxis: базовая заглушка ничего не делает; производные классы задают оси
	     своей клип-модели.
	====================
	*/
void idPhysics_Base::SetAxis( const idMat3 &newAxis, int id ) {
}

/*
================
idPhysics_Base::Translate
================
*/
/*
	====================
	[EN] Translate: base stub is a no-op (no movement here).
	     @param translation [EN] Displacement vector (unused in base).
	                        [RU] Вектор смещения (в базе не используется).
	     @param id [EN] Clip model index or -1 (unused in base).
	               [RU] Индекс клип-модели или -1 (в базе не используется).
	[RU] Translate: базовая заглушка ничего не делает (движения здесь нет).
	====================
	*/
void idPhysics_Base::Translate( const idVec3 &translation, int id ) {
}

/*
================
idPhysics_Base::Rotate
================
*/
/*
	====================
	[EN] Rotate: base stub is a no-op (no rotation here).
	     @param rotation [EN] Rotation to apply (unused in base).
	                     [RU] Применяемый поворот (в базе не используется).
	     @param id [EN] Clip model index or -1 (unused in base).
	               [RU] Индекс клип-модели или -1 (в базе не используется).
	[RU] Rotate: базовая заглушка ничего не делает (вращения здесь нет).
	====================
	*/
void idPhysics_Base::Rotate( const idRotation &rotation, int id ) {
}

/*
================
idPhysics_Base::GetOrigin
================
*/
/*
	====================
	[EN] GetOrigin: base stub always returns the zero vector vec3_origin.
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to vec3_origin.
	             [RU] Ссылка на vec3_origin.
	[RU] GetOrigin: базовая заглушка всегда возвращает нулевой вектор vec3_origin.
	====================
	*/
const idVec3 &idPhysics_Base::GetOrigin( int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_Base::GetAxis
================
*/
/*
	====================
	[EN] GetAxis: base stub always returns the identity matrix mat3_identity.
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to mat3_identity.
	             [RU] Ссылка на mat3_identity.
	[RU] GetAxis: базовая заглушка всегда возвращает единичную матрицу mat3_identity.
	====================
	*/
const idMat3 &idPhysics_Base::GetAxis( int id ) const {
	return mat3_identity;
}

/*
================
idPhysics_Base::SetLinearVelocity
================
*/
/*
	====================
	[EN] SetLinearVelocity: base stub is a no-op (no velocity storage here).
	     @param newLinearVelocity [EN] New linear velocity (unused in base).
	                              [RU] Новая линейная скорость (в базе не используется).
	     @param id [EN] Clip model index (unused in base).
	               [RU] Индекс клип-модели (в базе не используется).
	[RU] SetLinearVelocity: базовая заглушка ничего не делает (скорость здесь не
	     хранится).
	====================
	*/
void idPhysics_Base::SetLinearVelocity( const idVec3 &newLinearVelocity, int id ) {
}

/*
================
idPhysics_Base::SetAngularVelocity
================
*/
/*
	====================
	[EN] SetAngularVelocity: base stub is a no-op (no angular velocity storage).
	     @param newAngularVelocity [EN] New angular velocity (unused in base).
	                               [RU] Новая угловая скорость (в базе не используется).
	     @param id [EN] Clip model index (unused in base).
	               [RU] Индекс клип-модели (в базе не используется).
	[RU] SetAngularVelocity: базовая заглушка ничего не делает (угловая скорость
	     здесь не хранится).
	====================
	*/
void idPhysics_Base::SetAngularVelocity( const idVec3 &newAngularVelocity, int id ) {
}

/*
================
idPhysics_Base::GetLinearVelocity
================
*/
/*
	====================
	[EN] GetLinearVelocity: base stub always returns vec3_origin (zero velocity).
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to vec3_origin.
	             [RU] Ссылка на vec3_origin.
	[RU] GetLinearVelocity: базовая заглушка всегда возвращает vec3_origin
	     (нулевая скорость).
	====================
	*/
const idVec3 &idPhysics_Base::GetLinearVelocity( int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_Base::GetAngularVelocity
================
*/
/*
	====================
	[EN] GetAngularVelocity: base stub always returns vec3_origin (no rotation).
	     @param id [EN] Clip model index (ignored).
	               [RU] Индекс клип-модели (игнорируется).
	     @return [EN] Reference to vec3_origin.
	             [RU] Ссылка на vec3_origin.
	[RU] GetAngularVelocity: базовая заглушка всегда возвращает vec3_origin
	     (вращения нет).
	====================
	*/
const idVec3 &idPhysics_Base::GetAngularVelocity( int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_Base::SetGravity
================
*/
/*
	====================
	[EN] SetGravity: stores the gravity acceleration vector in gravityVector and
	     its normalized direction in gravityNormal. Used both by the constructor
	     (with the map gravity) and by derived classes when gravity changes.
	     @param newGravity [EN] Gravity vector (direction and magnitude, world
	                       units per second squared).
	                       [RU] Вектор гравитации (направление и величина, мировые
	                       юниты в секунду в квадрате).
	[RU] SetGravity: сохраняет вектор ускорения свободного падения в
	     gravityVector, а его нормализованное направление — в gravityNormal.
	     Используется конструктором (с гравитацией карты) и производными классами
	     при изменении гравитации.
	====================
	*/
void idPhysics_Base::SetGravity( const idVec3 &newGravity ) {
	gravityVector = newGravity;
	gravityNormal = newGravity;
	// [EN] Normalize() turns the copied vector into a unit direction; for a zero
	//      vector the result stays zero, so gravityNormal is always safe to use.
	// [RU] Normalize() превращает скопированный вектор в единичное направление;
	//      для нулевого вектора результат остаётся нулевым, поэтому gravityNormal
	//      всегда безопасно использовать.
	gravityNormal.Normalize();
}

/*
================
idPhysics_Base::GetGravity
================
*/
/*
	====================
	[EN] GetGravity: returns the stored gravity vector (direction and magnitude).
	     @return [EN] Reference to gravityVector.
	             [RU] Ссылка на gravityVector.
	[RU] GetGravity: возвращает сохранённый вектор гравитации (направление и
	     величину).
	====================
	*/
const idVec3 &idPhysics_Base::GetGravity( void ) const {
	return gravityVector;
}

/*
================
idPhysics_Base::GetGravityNormal
================
*/
/*
	====================
	[EN] GetGravityNormal: returns the normalized gravity direction (unit vector).
	     @return [EN] Reference to gravityNormal.
	             [RU] Ссылка на gravityNormal.
	[RU] GetGravityNormal: возвращает нормализованное направление гравитации
	     (единичный вектор).
	====================
	*/
const idVec3 &idPhysics_Base::GetGravityNormal( void ) const {
	return gravityNormal;
}

/*
================
idPhysics_Base::ClipTranslation
================
*/
/*
	====================
	[EN] ClipTranslation: base stub performs no collision sweep; it only fills the
	     output trace_t with zero bytes. Original behavior: a zeroed trace_t has
	     fraction = 0.0 (which normally means "blocked immediately"), so callers
	     must not treat this base result as a real free path. Derived classes
	     override this with a real gameLocal.clip.Translation() call.
	     @param results [EN] Output trace result, zero-filled.
	                    [RU] Выходной результат трассировки, заполняется нулями.
	     @param translation [EN] Attempted displacement (unused in base).
	                        [RU] Пробуемое смещение (в базе не используется).
	     @param model [EN] Alternative clip model (unused in base).
	                  [RU] Альтернативная клип-модель (в базе не используется).
	[RU] ClipTranslation: базовая заглушка не выполняет свип столкновений, а лишь
	     заполняет выходной trace_t нулевыми байтами. Оригинальное поведение: у
	     обнулённого trace_t fraction = 0.0 (обычно это значит «заблокировано
	     сразу»), поэтому вызывающий код не должен считать этот базовый результат
	     реальным свободным путём. Производные классы переопределяют метод
	     настоящим вызовом gameLocal.clip.Translation().
	====================
	*/
void idPhysics_Base::ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const {
	// [EN] Zero the whole trace_t structure (no real clip test is done here).
	// [RU] Обнуляем всю структуру trace_t (настоящая проверка столкновений не выполняется).
	memset( &results, 0, sizeof( trace_t ) );
}

/*
================
idPhysics_Base::ClipRotation
================
*/
/*
	====================
	[EN] ClipRotation: base stub performs no rotation sweep; it only zeroes the
	     output trace_t (see ClipTranslation about fraction = 0). Derived classes
	     override it with a real clip.Rotation() query.
	     @param results [EN] Output trace result, zero-filled.
	                    [RU] Выходной результат трассировки, заполняется нулями.
	     @param rotation [EN] Attempted rotation (unused in base).
	                     [RU] Пробуемый поворот (в базе не используется).
	     @param model [EN] Alternative clip model (unused in base).
	                  [RU] Альтернативная клип-модель (в базе не используется).
	[RU] ClipRotation: базовая заглушка не выполняет свип вращения, а только
	     обнуляет выходной trace_t (см. ClipTranslation про fraction = 0).
	     Производные классы переопределяют метод настоящим запросом
	     clip.Rotation().
	====================
	*/
void idPhysics_Base::ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const {
	// [EN] Zero the whole trace_t structure (no real clip test is done here).
	// [RU] Обнуляем всю структуру trace_t (настоящая проверка столкновений не выполняется).
	memset( &results, 0, sizeof( trace_t ) );
}

/*
================
idPhysics_Base::ClipContents
================
*/
/*
	====================
	[EN] ClipContents: base stub always returns 0 (no overlapping contents).
	     @param model [EN] Clip model to test against the world (unused in base).
	                  [RU] Клип-модель для проверки пересечений с миром (в базе не используется).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] ClipContents: базовая заглушка всегда возвращает 0 (пересечений нет).
	====================
	*/
int idPhysics_Base::ClipContents( const idClipModel *model ) const {
	return 0;
}

/*
================
idPhysics_Base::DisableClip
================
*/
/*
	====================
	[EN] DisableClip: base stub is a no-op (no clip models in the base class).
	[RU] DisableClip: базовая заглушка ничего не делает (в базовом классе нет
	     клип-моделей).
	====================
	*/
void idPhysics_Base::DisableClip( void ) {
}

/*
================
idPhysics_Base::EnableClip
================
*/
/*
	====================
	[EN] EnableClip: base stub is a no-op (no clip models in the base class).
	[RU] EnableClip: базовая заглушка ничего не делает (в базовом классе нет
	     клип-моделей).
	====================
	*/
void idPhysics_Base::EnableClip( void ) {
}

/*
================
idPhysics_Base::UnlinkClip
================
*/
/*
	====================
	[EN] UnlinkClip: base stub is a no-op (no clip models in the base class).
	[RU] UnlinkClip: базовая заглушка ничего не делает (в базовом классе нет
	     клип-моделей).
	====================
	*/
void idPhysics_Base::UnlinkClip( void ) {
}

/*
================
idPhysics_Base::LinkClip
================
*/
/*
	====================
	[EN] LinkClip: base stub is a no-op (no clip models in the base class).
	[RU] LinkClip: базовая заглушка ничего не делает (в базовом классе нет
	     клип-моделей).
	====================
	*/
void idPhysics_Base::LinkClip( void ) {
}

/*
================
idPhysics_Base::EvaluateContacts
================
*/
/*
	====================
	[EN] EvaluateContacts: base stub does not search for contacts and returns
	     false, leaving the contacts list unchanged. Derived classes override it
	     (typically calling AddGroundContacts(), AddContactEntitiesForContacts()
	     and ActivateContactEntities()).
	     @return [EN] Always false in the base class.
	             [RU] В базовом классе всегда false.
	[RU] EvaluateContacts: базовая заглушка не ищет контакты и возвращает false,
	     оставляя список контактов без изменений. Производные классы
	     переопределяют метод (обычно вызывая AddGroundContacts(),
	     AddContactEntitiesForContacts() и ActivateContactEntities()).
	====================
	*/
bool idPhysics_Base::EvaluateContacts( void ) {
	return false;
}

/*
================
idPhysics_Base::GetNumContacts
================
*/
/*
	====================
	[EN] GetNumContacts: returns the number of entries in the contacts list.
	     @return [EN] Current contact count.
	             [RU] Текущее количество контактов.
	[RU] GetNumContacts: возвращает число записей в списке contacts.
	====================
	*/
int idPhysics_Base::GetNumContacts( void ) const {
	return contacts.Num();
}

/*
================
idPhysics_Base::GetContact
================
*/
/*
	====================
	[EN] GetContact: returns the contact at index "num". No bounds check in the
	     original code, so the caller must keep 0 <= num < contacts.Num().
	     @param num [EN] Contact index in the contacts list.
	                [RU] Индекс контакта в списке contacts.
	     @return [EN] Reference to the stored contactInfo_t.
	             [RU] Ссылка на хранимую contactInfo_t.
	[RU] GetContact: возвращает контакт по индексу "num". В оригинале нет проверки
	     границ, поэтому вызывающий должен соблюдать 0 <= num < contacts.Num().
	====================
	*/
const contactInfo_t &idPhysics_Base::GetContact( int num ) const {
	return contacts[num];
}

/*
================
idPhysics_Base::ClearContacts
================
*/
/*
	====================
	[EN] ClearContacts: unregisters this physics object from every entity it
	     currently touches, then empties the contacts list. For each contact the
	     entity is looked up by contacts[i].entityNum; if it still exists,
	     ent->RemoveContactEntity(self) removes the back-link. Finally
	     contacts.SetNum(0, false) sets the count to zero while keeping the
	     allocated buffer for reuse (second argument false = do not reallocate).
	[RU] ClearContacts: отписывает этот физический объект от каждой сущности,
	     которой он сейчас касается, затем очищает список контактов. Для каждого
	     контакта сущность ищется по contacts[i].entityNum; если она существует,
	     ent->RemoveContactEntity(self) удаляет обратную ссылку. В конце
	     contacts.SetNum(0, false) обнуляет количество, сохраняя выделенный буфер
	     для повторного использования (второй аргумент false — не перевыделять).
	====================
	*/
void idPhysics_Base::ClearContacts( void ) {
	// [EN] i: loop index over contacts; ent: entity currently referenced by the
	//      contact (may be NULL if it was already deleted).
	// [RU] i: индекс цикла по contacts; ent: сущность из контакта (может быть
	//      NULL, если она уже удалена).
	int i;
	idEntity *ent;

	// [EN] Walk all contacts and remove our back-link from the touched entities.
	// [RU] Проходим по всем контактам и убираем нашу обратную ссылку из задетых сущностей.
	for ( i = 0; i < contacts.Num(); i++ ) {
		// [EN] entityNum indexes gameLocal.entities[]; deleted slots are NULL.
		// [RU] entityNum индексирует gameLocal.entities[]; удалённые слоты равны NULL.
		ent = gameLocal.entities[ contacts[i].entityNum ];
		if ( ent ) {
			ent->RemoveContactEntity( self );
		}
	}
	// [EN] Drop all entries without freeing memory; capacity stays for reuse.
	// [RU] Сбрасываем все записи без освобождения памяти; ёмкость остаётся для
	//      повторного использования.
	contacts.SetNum( 0, false );
}

/*
================
idPhysics_Base::AddContactEntity
================
*/
/*
	====================
	[EN] AddContactEntity: records entity "e" as touching this physics object.
	     It walks contactEntities, removes entries whose entity was deleted
	     (safe pointer returns NULL) and checks whether "e" is already present;
	     if not, Alloc() appends a new default slot and assigns "e" to it.
	     Original quirk: after removing a stale entry with RemoveIndex(i--) the
	     loop does not "continue", so the comparison "ent == e" below still runs
	     with ent == NULL (only relevant if e itself is NULL, which callers avoid).
	     @param e [EN] Entity to remember in the contact entities list.
	              [RU] Сущность, которую нужно запомнить в списке контактных сущностей.
	[RU] AddContactEntity: запоминает сущность "e" как касающуюся этого
	     физического объекта. Метод идёт по contactEntities, удаляет записи с
	     удалёнными сущностями (безопасный указатель возвращает NULL) и проверяет,
	     есть ли уже "e"; если нет, Alloc() добавляет новый слот и записывает туда
	     "e". Оригинальная особенность: после удаления устаревшей записи через
	     RemoveIndex(i--) цикл не делает "continue", поэтому сравнение "ent == e"
	     ниже всё равно выполняется при ent == NULL (важно, только если само e
	     равно NULL, чего вызывающие избегают).
	====================
	*/
void idPhysics_Base::AddContactEntity( idEntity *e ) {
	// [EN] i: loop index; ent: entity from the safe pointer (NULL if deleted);
	//      found: true once "e" is already present in contactEntities.
	// [RU] i: индекс цикла; ent: сущность из безопасного указателя (NULL, если
	//      удалена); found: true, когда "e" уже есть в contactEntities.
	int i;
	idEntity *ent;
	bool found = false;

	// [EN] Scan existing entries, pruning dead entities and checking for duplicates.
	// [RU] Просматриваем существующие записи, вычищая удалённые и проверяя дубликаты.
	for ( i = 0; i < contactEntities.Num(); i++ ) {
		ent = contactEntities[i].GetEntity();
		// [EN] Deleted entity -> remove the entry; i-- compensates for the shift so
		//      the next element (now at i) is visited after i++.
		// [RU] Сущность удалена -> удаляем запись; i-- компенсирует сдвиг, чтобы
		//      следующий элемент (теперь на месте i) был обработан после i++.
		if ( ent == NULL ) {
			contactEntities.RemoveIndex( i-- );
		}
		// [EN] Original behavior: this check is still reached for a removed NULL
		//      entry; harmless because e is normally a valid non-NULL entity.
		// [RU] Оригинальное поведение: эта проверка всё равно выполняется для
		//      удалённой NULL-записи; безвредно, так как e обычно валидная
		//      ненулевая сущность.
		if ( ent == e ) {
			found = true;
		}
	}
	// [EN] Not present yet -> Alloc() appends an empty idEntityPtr slot and we
	//      assign the entity to it.
	// [RU] Ещё не записана -> Alloc() добавляет пустой слот idEntityPtr и мы
	//      присваиваем в него сущность.
	if ( !found ) {
		contactEntities.Alloc() = e;
	}
}

/*
================
idPhysics_Base::RemoveContactEntity
================
*/
/*
	====================
	[EN] RemoveContactEntity: removes entity "e" from contactEntities. Walking
	     the list, NULL entries (entity already deleted) are pruned with
	     RemoveIndex(i--) and skipped via continue; the first entry equal to "e"
	     is removed and the function returns immediately. Thus duplicates after
	     the first match, if any, are not removed in one call.
	     @param e [EN] Entity to remove from the contact entities list.
	              [RU] Сущность, удаляемая из списка контактных сущностей.
	[RU] RemoveContactEntity: удаляет сущность "e" из contactEntities. При обходе
	     NULL-записи (сущность уже удалена) вычищаются через RemoveIndex(i--) и
	     пропускаются через continue; первая запись, равная "e", удаляется, и
	     функция сразу возвращается. Поэтому возможные дубликаты после первого
	     совпадения за один вызов не удаляются.
	====================
	*/
void idPhysics_Base::RemoveContactEntity( idEntity *e ) {
	// [EN] i: loop index; ent: entity extracted from the safe pointer at i.
	// [RU] i: индекс цикла; ent: сущность из безопасного указателя в позиции i.
	int i;
	idEntity *ent;

	// [EN] Scan entries; prune stale ones and stop at the first match with "e".
	// [RU] Идём по записям; чистим устаревшие и останавливаемся на первом
	//      совпадении с "e".
	for ( i = 0; i < contactEntities.Num(); i++ ) {
		ent = contactEntities[i].GetEntity();
		if ( !ent ) {
			contactEntities.RemoveIndex( i-- );
			continue;
		}
		// [EN] Found the requested entity: remove it and leave (see note above).
		// [RU] Нашли нужную сущность: удаляем её и выходим (см. примечание выше).
		if ( ent == e ) {
			contactEntities.RemoveIndex( i-- );
			return;
		}
	}
}

/*
================
idPhysics_Base::HasGroundContacts
================
*/
/*
	====================
	[EN] HasGroundContacts: returns true if any stored contact is a ground
	     contact. A contact is ground when its surface normal points against
	     gravity: normal * -gravityNormal > 0 (dot product > 0 means the normal
	     has a positive component along "up", i.e. the surface pushes the object
	     away from gravity). Uses the contacts list filled by EvaluateContacts().
	     @return [EN] True if at least one ground contact exists.
	             [RU] True, если существует хотя бы один контакт с полом.
	[RU] HasGroundContacts: возвращает true, если какой-либо сохранённый контакт
	     является контактом с полом. Контакт считается полом, когда нормаль
	     поверхности направлена против гравитации: normal * -gravityNormal > 0
	     (скалярное произведение > 0 означает положительную составляющую нормали
	     «вверх», то есть поверхность толкает объект против гравитации).
	     Использует список contacts, заполненный EvaluateContacts().
	====================
	*/
bool idPhysics_Base::HasGroundContacts( void ) const {
	// [EN] i: index over the contacts list.
	// [RU] i: индекс по списку contacts.
	int i;

	for ( i = 0; i < contacts.Num(); i++ ) {
		// [EN] Dot product with -gravityNormal > 0 -> normal points up against gravity.
		// [RU] Скалярное произведение с -gravityNormal > 0 -> нормаль направлена вверх против гравитации.
		if ( contacts[i].normal * -gravityNormal > 0.0f ) {
			return true;
		}
	}
	return false;
}

/*
================
idPhysics_Base::IsGroundEntity
================
*/
/*
	====================
	[EN] IsGroundEntity: returns true if a contact both belongs to entity
	     "entityNum" and is a ground contact (same normal test as
	     HasGroundContacts). Derived classes keep entityNum of each contact in
	     contactInfo_t.
	     @param entityNum [EN] Entity number (index in gameLocal.entities[]).
	                      [RU] Номер сущности (индекс в gameLocal.entities[]).
	     @return [EN] True if that entity is currently supporting the object.
	             [RU] True, если эта сущность сейчас служит опорой объекту.
	[RU] IsGroundEntity: возвращает true, если контакт принадлежит сущности
	     "entityNum" и является контактом с полом (та же проверка нормали, что и в
	     HasGroundContacts). Производные классы хранят entityNum каждого контакта
	     в contactInfo_t.
	====================
	*/
bool idPhysics_Base::IsGroundEntity( int entityNum ) const {
	// [EN] i: index over the contacts list.
	// [RU] i: индекс по списку contacts.
	int i;

	for ( i = 0; i < contacts.Num(); i++ ) {
		// [EN] Both the entity number must match and the normal must point against gravity.
		// [RU] Должен совпасть номер сущности и нормаль должна быть направлена против гравитации.
		if ( contacts[i].entityNum == entityNum && ( contacts[i].normal * -gravityNormal > 0.0f ) ) {
			return true;
		}
	}
	return false;
}

/*
================
idPhysics_Base::IsGroundClipModel
================
*/
/*
	====================
	[EN] IsGroundClipModel: like IsGroundEntity, but the ground contact must also
	     come from clip model "id" of entity "entityNum" (each contact stores the
	     clip model id in contactInfo_t::id, used when an entity has several clip
	     models). The normal test is the same: normal * -gravityNormal > 0.
	     @param entityNum [EN] Entity number owning the clip model.
	                      [RU] Номер сущности-владельца клип-модели.
	     @param id [EN] Clip model id inside that entity.
	               [RU] Id клип-модели внутри этой сущности.
	     @return [EN] True if that exact clip model is a ground contact.
	             [RU] True, если именно эта клип-модель — контакт с полом.
	[RU] IsGroundClipModel: как IsGroundEntity, но контакт с полом должен также
	     принадлежать клип-модели "id" сущности "entityNum" (каждый контакт хранит
	     id клип-модели в contactInfo_t::id; полезно, когда у сущности несколько
	     клип-моделей). Проверка нормали та же: normal * -gravityNormal > 0.
	====================
	*/
bool idPhysics_Base::IsGroundClipModel( int entityNum, int id ) const {
	// [EN] i: index over the contacts list.
	// [RU] i: индекс по списку contacts.
	int i;

	for ( i = 0; i < contacts.Num(); i++ ) {
		// [EN] Match entity number, clip model id, and ground normal direction.
		// [RU] Совпадают номер сущности, id клип-модели и нормаль направлена против гравитации.
		if ( contacts[i].entityNum == entityNum && contacts[i].id == id && ( contacts[i].normal * -gravityNormal > 0.0f ) ) {
			return true;
		}
	}
	return false;
}

/*
================
idPhysics_Base::SetPushed
================
*/
/*
	====================
	[EN] SetPushed: base stub is a no-op (the base class does not record pushed
	     velocities; derived classes that support being pushed override it).
	     @param deltaTime [EN] Time interval of the push in milliseconds (unused).
	                      [RU] Длительность толчка в миллисекундах (не используется).
	[RU] SetPushed: базовая заглушка ничего не делает (базовый класс не хранит
	     скорости толчка; производные классы с поддержкой толчков переопределяют).
	====================
	*/
void idPhysics_Base::SetPushed( int deltaTime ) {
}

/*
================
idPhysics_Base::GetPushedLinearVelocity
================
*/
/*
	====================
	[EN] GetPushedLinearVelocity: base stub always returns vec3_origin.
	     @param id [EN] Clip model index (ignored in base).
	               [RU] Индекс клип-модели (в базе игнорируется).
	     @return [EN] Reference to vec3_origin (zero pushed velocity).
	             [RU] Ссылка на vec3_origin (нулевая скорость толчка).
	[RU] GetPushedLinearVelocity: базовая заглушка всегда возвращает vec3_origin.
	====================
	*/
const idVec3 &idPhysics_Base::GetPushedLinearVelocity( const int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_Base::GetPushedAngularVelocity
================
*/
/*
	====================
	[EN] GetPushedAngularVelocity: base stub always returns vec3_origin.
	     @param id [EN] Clip model index (ignored in base).
	               [RU] Индекс клип-модели (в базе игнорируется).
	     @return [EN] Reference to vec3_origin (zero pushed angular velocity).
	             [RU] Ссылка на vec3_origin (нулевая угловая скорость толчка).
	[RU] GetPushedAngularVelocity: базовая заглушка всегда возвращает vec3_origin.
	====================
	*/
const idVec3 &idPhysics_Base::GetPushedAngularVelocity( const int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_Base::SetMaster
================
*/
/*
	====================
	[EN] SetMaster: base stub is a no-op (the base class does not follow a master
	     entity; derived classes like idPhysics_Parametric implement master-bound
	     motion).
	     @param master [EN] Master entity or NULL (unused in base).
	                   [RU] Мастер-сущность или NULL (в базе не используется).
	     @param orientated [EN] Also lock orientation to the master (unused in base).
	                       [RU] Привязывать также ориентацию к мастеру (в базе не используется).
	[RU] SetMaster: базовая заглушка ничего не делает (базовый класс не следует за
	     мастер-сущностью; производные классы вроде idPhysics_Parametric
	     реализуют движение, привязанное к мастеру).
	====================
	*/
void idPhysics_Base::SetMaster( idEntity *master, const bool orientated ) {
}

/*
================
idPhysics_Base::GetBlockingInfo
================
*/
/*
	====================
	[EN] GetBlockingInfo: base stub always returns NULL (nothing ever blocks the
	     base object because it does not move).
	     @return [EN] Always NULL in the base class.
	             [RU] В базовом классе всегда NULL.
	[RU] GetBlockingInfo: базовая заглушка всегда возвращает NULL (базовый объект
	     ничто не блокирует, так как он не движется).
	====================
	*/
const trace_t *idPhysics_Base::GetBlockingInfo( void ) const {
	return NULL;
}

/*
================
idPhysics_Base::GetBlockingEntity
================
*/
/*
	====================
	[EN] GetBlockingEntity: base stub always returns NULL.
	     @return [EN] Always NULL in the base class.
	             [RU] В базовом классе всегда NULL.
	[RU] GetBlockingEntity: базовая заглушка всегда возвращает NULL.
	====================
	*/
idEntity *idPhysics_Base::GetBlockingEntity( void ) const {
	return NULL;
}

/*
================
idPhysics_Base::GetLinearEndTime
================
*/
/*
	====================
	[EN] GetLinearEndTime: base stub always returns 0 (no predefined linear move).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetLinearEndTime: базовая заглушка всегда возвращает 0 (заданного
	     линейного перемещения нет).
	====================
	*/
int idPhysics_Base::GetLinearEndTime( void ) const {
	return 0;
}

/*
================
idPhysics_Base::GetAngularEndTime
================
*/
/*
	====================
	[EN] GetAngularEndTime: base stub always returns 0 (no predefined angular move).
	     @return [EN] Always 0 in the base class.
	             [RU] В базовом классе всегда 0.
	[RU] GetAngularEndTime: базовая заглушка всегда возвращает 0 (заданного
	     углового перемещения нет).
	====================
	*/
int idPhysics_Base::GetAngularEndTime( void ) const {
	return 0;
}

/*
================
idPhysics_Base::AddGroundContacts
================
*/
/*
	====================
	[EN] AddGroundContacts: asks the collision world for ground contacts under
	     the given clip model and appends them to the contacts list. Steps:
	     1) index = current contacts.Num(); grow the list by 10 slots so there is
	        room for up to 10 new contacts (SetNum with resize=false avoids
	        shrinking/reallocating when capacity is already enough).
	     2) Build idVec6 dir: first 3 components = gravityNormal (search direction
	        along gravity), last 3 components = vec3_origin.
	     3) gameLocal.clip.Contacts() queries the clip world starting at the clip
	        model origin, with max 10 results, depth/separation CONTACT_EPSILON
	        (0.25 world units), the model and its axis, collision mask clipMask,
	        and passEntity = self (so we do not collide with ourselves).
	     4) SetNum(index + num, false) trims the list to the contacts actually
	        found, keeping remaining capacity.
	     @param clipModel [EN] Clip model whose underside is tested for ground.
	                      [RU] Клип-модель, нижняя часть которой проверяется на пол.
	[RU] AddGroundContacts: запрашивает у мира столкновений контакты с полом под
	     данной клип-моделью и добавляет их в список contacts. Шаги:
	     1) index = текущее contacts.Num(); список увеличивается на 10 слотов,
	        чтобы вместить до 10 новых контактов (SetNum с resize=false не
	        перевыделяет память, если ёмкости уже хватает).
	     2) Формируется idVec6 dir: первые 3 компоненты = gravityNormal
	        (направление поиска вдоль гравитации), последние 3 = vec3_origin.
	     3) gameLocal.clip.Contacts() ищет в clip-мире от позиции клип-модели,
	        максимум 10 результатов, глубина/зазор CONTACT_EPSILON (0.25 мировых
	        юнита), сама модель и её оси, маска столкновений clipMask и
	        passEntity = self (чтобы не сталкиваться с собой).
	     4) SetNum(index + num, false) урезает список до реально найденных
	        контактов, сохраняя оставшуюся ёмкость.
	====================
	*/
void idPhysics_Base::AddGroundContacts( const idClipModel *clipModel ) {
	// [EN] dir: idVec6 search specification for clip.Contacts() — SubVec3(0) is
	//      the sweep direction (gravityNormal), SubVec3(1) is set to vec3_origin.
	//      index: insertion position (old contacts count). num: number of new
	//      contacts returned by clip.Contacts().
	// [RU] dir: idVec6-описание поиска для clip.Contacts() — SubVec3(0) задаёт
	//      направление (gravityNormal), SubVec3(1) равен vec3_origin.
	//      index: позиция вставки (старое число контактов). num: число новых
	//      контактов, возвращённых clip.Contacts().
	idVec6 dir;
	int index, num;

	// [EN] Remember where new contacts start and reserve room for 10 more slots.
	// [RU] Запоминаем, откуда начнутся новые контакты, и резервируем ещё 10 слотов.
	index = contacts.Num();
	contacts.SetNum( index + 10, false );

	// [EN] Search straight "down" along gravityNormal, second half of dir unused.
	// [RU] Ищем строго «вниз» вдоль gravityNormal, вторая половина dir не используется.
	dir.SubVec3(0) = gravityNormal;
	dir.SubVec3(1) = vec3_origin;
	// [EN] Contacts are searched inside CONTACT_EPSILON of the clip model and
	//      written starting at contacts[index]; self is excluded from hits.
	// [RU] Контакты ищутся в пределах CONTACT_EPSILON от клип-модели и пишутся
	//      начиная с contacts[index]; self исключается из попаданий.
	num = gameLocal.clip.Contacts( &contacts[index], 10, clipModel->GetOrigin(),
					dir, CONTACT_EPSILON, clipModel, clipModel->GetAxis(), clipMask, self );
	// [EN] Trim logical size from index+10 down to index+num (found contacts).
	// [RU] Урезаем логический размер с index+10 до index+num (найденные контакты).
	contacts.SetNum( index + num, false );
}

/*
================
idPhysics_Base::AddContactEntitiesForContacts
================
*/
/*
	====================
	[EN] AddContactEntitiesForContacts: for every contact in the contacts list,
	     looks up the touched entity by entityNum and, if it exists and is not
	     this object's own entity, calls ent->AddContactEntity(self) so the other
	     entity remembers that we touch it (used to wake it when we move).
	[RU] AddContactEntitiesForContacts: для каждого контакта из списка contacts
	     находит задетую сущность по entityNum и, если она существует и не
	     является собственной сущностью этого объекта, вызывает
	     ent->AddContactEntity(self), чтобы другая сущность помнила, что мы её
	     касаемся (нужно, чтобы будить её при нашем движении).
	====================
	*/
void idPhysics_Base::AddContactEntitiesForContacts( void ) {
	// [EN] i: contact loop index; ent: entity referenced by the current contact.
	// [RU] i: индекс цикла по контактам; ent: сущность текущего контакта.
	int i;
	idEntity *ent;

	// [EN] For each contact register ourselves on the touched entity (skip self).
	// [RU] Для каждого контакта регистрируемся у задетой сущности (пропуская self).
	for ( i = 0; i < contacts.Num(); i++ ) {
		ent = gameLocal.entities[ contacts[i].entityNum ];
		// [EN] Ignore NULL (deleted) entities and our own entity to avoid self-links.
		// [RU] Пропускаем NULL (удалённые) сущности и собственную сущность, чтобы
		//      избежать ссылок на себя.
		if ( ent && ent != self ) {
			ent->AddContactEntity( self );
		}
	}
}

/*
================
idPhysics_Base::ActivateContactEntities
================
*/
/*
	====================
	[EN] ActivateContactEntities: walks the contactEntities list and calls
	     ent->ActivatePhysics(self) on each live entity, waking it if it was
	     sleeping (for example a dead body or object resting after being pushed).
	     Deleted entities (safe pointer returns NULL) are removed with
	     RemoveIndex(i--) so the loop does not skip the next element.
	[RU] ActivateContactEntities: проходит по списку contactEntities и вызывает
	     ent->ActivatePhysics(self) у каждой живой сущности, пробуждая её, если
	     она спала (например, труп или объект, успокоившийся после толчка).
	     Удалённые сущности (безопасный указатель вернул NULL) удаляются через
	     RemoveIndex(i--), чтобы цикл не пропустил следующий элемент.
	====================
	*/
void idPhysics_Base::ActivateContactEntities( void ) {
	// [EN] i: contactEntities loop index; ent: entity from the safe pointer.
	// [RU] i: индекс цикла по contactEntities; ent: сущность из безопасного указателя.
	int i;
	idEntity *ent;

	// [EN] Wake each live contact entity; prune dead ones as we go.
	// [RU] Будим каждую живую контактную сущность; попутно чистим удалённые.
	for ( i = 0; i < contactEntities.Num(); i++ ) {
		ent = contactEntities[i].GetEntity();
		if ( ent ) {
			ent->ActivatePhysics( self );
		// [EN] Entity already deleted: remove slot; i-- makes the next iteration
		//      revisit the same index now occupied by the following element.
		// [RU] Сущность уже удалена: удаляем слот; i-- заставляет следующую
		//      итерацию снова проверить тот же индекс, куда сдвинулся следующий элемент.
		} else {
			contactEntities.RemoveIndex( i-- );
		}
	}
}

/*
================
idPhysics_Base::IsOutsideWorld
================
*/
/*
	====================
	[EN] IsOutsideWorld: returns true when the absolute (world-space) bounding
	     box of this physics object does not intersect the world bounds enlarged
	     by 128.0 world units. The 128-unit margin prevents false positives for
	     objects legitimately brushing the map boundary. Typically used by the
	     game to delete or reset entities that fell out of the level.
	     @return [EN] True if the object is completely outside the expanded world.
	             [RU] True, если объект полностью вне расширенного мира.
	[RU] IsOutsideWorld: возвращает true, когда абсолютный (мировой)
	     ограничивающий параллелепипед объекта не пересекается с габаритами мира,
	     расширенными на 128.0 мировых юнитов. Запас в 128 юнитов не даёт ложно
	     срабатывать объектам, законно задевающим границу карты. Обычно
	     используется игрой для удаления или сброса сущностей, выпавших из уровня.
	====================
	*/
bool idPhysics_Base::IsOutsideWorld( void ) const {
	// [EN] Expand(128.0f) grows the world box by 128 units on every side;
	//      IntersectsBounds() checks whether our GetAbsBounds() overlaps it.
	//      No overlap -> outside.
	// [RU] Expand(128.0f) расширяет коробку мира на 128 юнитов с каждой стороны;
	//      IntersectsBounds() проверяет пересечение с нашим GetAbsBounds().
	//      Нет пересечения -> объект вне мира.
	if ( !gameLocal.clip.GetWorldBounds().Expand( 128.0f ).IntersectsBounds( GetAbsBounds() ) ) {
		return true;
	}
	return false;
}

/*
================
idPhysics_Base::DrawVelocity
================
*/
/*
	====================
	[EN] DrawVelocity: debug-only visualization of the velocities of clip model
	     "id" through gameRenderWorld (arrows/lines are visible only when debug
	     graphics are enabled).
	     Linear part: velocity * linearScale; if speed > 0.1 units/s, the vector
	     is truncated to max 10 units length and drawn as a red arrow from the
	     object origin.
	     Angular part: Normalize() returns the angular speed in rad/s; it is
	     multiplied by angularScale and used as an arc ANGLE IN DEGREES, clamped
	     to 60..360 and drawn in 20-degree segments as a blue ring of radius 4
	     world units around the rotation axis, ending with a blue arrow.
	     Original quirks preserved: (a) "org" is assigned only inside the linear
	     branch, so if linear speed <= 0.1 the angular branch below uses an
	     uninitialized "org"; (b) line `vec -= vec * dir * vec;` multiplies the
	     dot product by vec instead of dir, so it is not a true perpendicular
	     projection (it is kept as in the original).
	     @param id [EN] Clip model index whose velocities/origin/axis are drawn.
	               [RU] Индекс клип-модели, чьи скорости/позиция/оси рисуются.
	     @param linearScale [EN] Multiplier from linear velocity to arrow length
	                        (world units per unit/s).
	                        [RU] Множитель от линейной скорости к длине стрелки
	                        (мировые юниты на юнит/с).
	     @param angularScale [EN] Multiplier from angular velocity (rad/s) to the
	                         arc angle in degrees drawn on screen.
	                         [RU] Множитель от угловой скорости (рад/с) к углу дуги
	                         в градусах, рисуемому на экране.
	[RU] DrawVelocity: отладочная визуализация скоростей клип-модели "id" через
	     gameRenderWorld (стрелки/линии видны только при включённой отладочной
	     графике).
	     Линейная часть: скорость * linearScale; если модуль > 0.1 юнита/с, вектор
	     обрезается до длины 10 юнитов и рисуется красной стрелкой из позиции
	     объекта.
	     Угловая часть: Normalize() возвращает модуль угловой скорости в рад/с; он
	     умножается на angularScale и используется как УГОЛ ДУГИ В ГРАДУСАХ,
	     ограничивается 60..360 и рисуется сегментами по 20 градусов в виде синего
	     кольца радиусом 4 мировых юнита вокруг оси вращения с синей стрелкой в
	     конце.
	     Сохранены оригинальные особенности: (а) "org" присваивается только внутри
	     линейной ветви, поэтому при линейной скорости <= 0.1 угловая ветвь ниже
	     использует неинициализированный "org"; (б) строка `vec -= vec * dir * vec;`
	     умножает скалярное произведение на vec, а не на dir, то есть это не
	     настоящее перпендикулярное проецирование (оставлено как в оригинале).
	====================
	*/
void idPhysics_Base::DrawVelocity( int id, float linearScale, float angularScale ) const {
	// [EN] Local variables: dir = velocity vector reused for linear then angular
	//      part; org = object origin in world space (assigned only in the linear
	//      branch!); vec = radius vector from the rotation axis to the ring;
	//      start/end = endpoints of the current debug line segment;
	//      axis = object orientation matrix; length = scaled angular speed used as
	//      arc angle in degrees; a = current arc angle of the ring loop (degrees).
	// [RU] Локальные переменные: dir — вектор скорости, переиспользуется для
	//      линейной и угловой частей; org — позиция объекта в мире (задаётся
	//      только в линейной ветви!); vec — радиус-вектор от оси вращения к
	//      кольцу; start/end — концы текущего отладочного отрезка; axis — матрица
	//      ориентации объекта; length — масштабированная угловая скорость,
	//      используемая как угол дуги в градусах; a — текущий угол дуги кольца
	//      (градусы).
	idVec3 dir, org, vec, start, end;
	idMat3 axis;
	float length, a;

	// [EN] --- Linear velocity arrow ---
	// [RU] --- Стрелка линейной скорости ---
	dir = GetLinearVelocity( id );
	// [EN] Scale velocity into arrow length (world units).
	// [RU] Масштабируем скорость в длину стрелки (мировые юниты).
	dir *= linearScale;
	// [EN] Draw only if speed (after scaling) exceeds 0.1 units (compare squared
	//      length with 0.1^2 to avoid a square root). Note: org is set only here.
	// [RU] Рисуем, только если скорость (после масштабирования) больше 0.1
	//      юнита (сравниваем квадрат длины с 0.1^2, чтобы избежать корня).
	//      Важно: org задаётся только здесь.
	if ( dir.LengthSqr() > Square( 0.1f ) ) {
		// [EN] Limit the arrow to at most 10 world units long.
		// [RU] Ограничиваем стрелку длиной не более 10 мировых юнитов.
		dir.Truncate( 10.0f );
		// [EN] Arrow starts at the object's origin.
		// [RU] Стрелка начинается в позиции объекта.
		org = GetOrigin( id );
		// [EN] Red debug arrow, line width 1.
		// [RU] Красная отладочная стрелка, толщина линии 1.
		gameRenderWorld->DebugArrow( colorRed, org, org + dir, 1 );
	}

	// [EN] --- Angular velocity ring ---
	//      Original quirk: if the linear branch above was skipped, org is still
	//      uninitialized when used below.
	// [RU] --- Кольцо угловой скорости ---
	//      Оригинальная особенность: если линейная ветвь выше не выполнялась, org
	//      остаётся неинициализированным при использовании ниже.
	dir = GetAngularVelocity( id );
	// [EN] Normalize() unit vector and return its former length = angular speed
	//      in radians/second.
	// [RU] Normalize() делает вектор единичным и возвращает его прежнюю длину —
	//      модуль угловой скорости в радианах/секунду.
	length = dir.Normalize();
	// [EN] Convert angular speed to a screen arc angle in degrees (debug scale).
	// [RU] Переводим угловую скорость в угол дуги на экране в градусах (отладочный масштаб).
	length *= angularScale;
	// [EN] Ignore very slow rotation (angle <= 0.1 degree).
	// [RU] Игнорируем очень медленное вращение (угол <= 0.1 градуса).
	if ( length > 0.1f ) {
		// [EN] Clamp the drawn arc to 60..360 degrees so tiny rotations still show
		//      a visible ring and long ones do not wrap more than a full circle.
		// [RU] Ограничиваем рисуемую дугу 60..360 градусами, чтобы даже малое
		//      вращение давало заметное кольцо, а большое не превышало полный оборот.
		if ( length < 60.0f ) {
			length = 60.0f;
		}
		else if ( length > 360.0f ) {
			length = 360.0f;
		}
		// [EN] Pick a radius vector perpendicular-ish to the rotation axis: start
		//      with the object's local Z axis (third column of axis).
		// [RU] Выбираем радиус-вектор, почти перпендикулярный оси вращения:
		//      начинаем с локальной оси Z объекта (третий столбец axis).
		axis = GetAxis( id );
		vec = axis[2];
		// [EN] If local Z is nearly parallel to the rotation axis (|dot| > 0.99),
		//      use the local X axis instead so a ring can be formed.
		// [RU] Если локальная Z почти параллельна оси вращения (|dot| > 0.99),
		//      берём локальную X, чтобы кольцо вообще строилось.
		if ( idMath::Fabs( dir * vec ) > 0.99f ) {
			vec = axis[0];
		}
		// [EN] Original formula: vec -= vec * dir * vec, i.e. vec -= (vec·dir)*vec.
		//      Intended as removing the component along the axis, but the code
		//      multiplies by vec instead of dir (kept as original behavior).
		// [RU] Оригинальная формула: vec -= vec * dir * vec, то есть
		//      vec -= (vec·dir)*vec. Задумано как удаление составляющей вдоль оси,
		//      но код умножает на vec, а не на dir (оставлено как в оригинале).
		vec -= vec * dir * vec;
		// [EN] Make the radius vector unit length; ring radius is 4 world units.
		// [RU] Делаем радиус-вектор единичным; радиус кольца — 4 мировых юнита.
		vec.Normalize();
		vec *= 4.0f;
		// [EN] First point of the ring: origin + radius vector.
		// [RU] Первая точка кольца: позиция объекта + радиус-вектор.
		start = org + vec;
		// [EN] Draw the arc as straight segments every 20 degrees from 20 up to
		//      length (the clamped arc angle). a is the current angle in degrees.
		// [RU] Рисуем дугу отрезками через каждые 20 градусов от 20 до length
		//      (ограниченный угол дуги). a — текущий угол в градусах.
		for ( a = 20.0f; a < length; a += 20.0f ) {
			// [EN] Rotate the radius vector by -a degrees around axis dir
			//      (negative angle matches idRotation's direction convention) and
			//      compute the next ring point.
			// [RU] Поворачиваем радиус-вектор на -a градусов вокруг оси dir
			//      (отрицательный угол соответствует соглашению idRotation) и
			//      получаем следующую точку кольца.
			end = org + idRotation( vec3_origin, dir, -a ).ToMat3() * vec;
			// [EN] Blue segment from the previous point to the new one, width 1.
			// [RU] Синий отрезок от предыдущей точки к новой, толщина 1.
			gameRenderWorld->DebugLine( colorBlue, start, end, 1 );
			// [EN] Advance the start point for the next segment.
			// [RU] Сдвигаем начальную точку для следующего отрезка.
			start = end;
		}
		// [EN] Final ring point at full angle -length, drawn as an arrow head.
		// [RU] Последняя точка кольца на полном угле -length, рисуется как наконечник стрелки.
		end = org + idRotation( vec3_origin, dir, -length ).ToMat3() * vec;
		// [EN] Blue arrow closing the arc, width 1.
		// [RU] Синяя стрелка, замыкающая дугу, толщина 1.
		gameRenderWorld->DebugArrow( colorBlue, start, end, 1 );
	}
}

/*
================
idPhysics_Base::WriteToSnapshot
================
*/
/*
	====================
	[EN] WriteToSnapshot: base stub writes nothing to the network snapshot —
	     idPhysics_Base has no networked state; derived classes that need
	     client-side prediction override it.
	     @param msg [EN] Delta bit message to write state into (unused here).
	                [RU] Дельта-сообщение, куда пишется состояние (здесь не используется).
	[RU] WriteToSnapshot: базовая заглушка ничего не пишет в сетевой снапшот — у
	     idPhysics_Base нет сетевого состояния; производные классы, которым нужно
	     клиентское предсказание, переопределяют метод.
	====================
	*/
void idPhysics_Base::WriteToSnapshot( idBitMsgDelta &msg ) const {
}

/*
================
idPhysics_Base::ReadFromSnapshot
================
*/
/*
	====================
	[EN] ReadFromSnapshot: base stub reads nothing from the network snapshot.
	     @param msg [EN] Delta bit message to read state from (unused here).
	                [RU] Дельта-сообщение, из которого читается состояние (здесь не используется).
	[RU] ReadFromSnapshot: базовая заглушка ничего не читает из сетевого снапшота.
	====================
	*/
void idPhysics_Base::ReadFromSnapshot( const idBitMsgDelta &msg ) {
}
