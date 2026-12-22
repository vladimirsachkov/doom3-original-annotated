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
===============================================================================

	[EN] Implementation of idForce_Constant, the constant force generator.
	[RU] Реализация idForce_Constant — генератора постоянной силы.

===============================================================================
*/

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

// [EN] Class declaration macro: idForce_Constant derives from idForce.
// [RU] Макрос объявления класса: idForce_Constant наследует idForce.
CLASS_DECLARATION( idForce, idForce_Constant )
END_CLASS

/*
================
idForce_Constant::idForce_Constant
================
*/
/*
====================
[EN] idForce_Constant: constructor. Initializes an inactive constant force:
	     zero force, no physics object, clip-model id 0, application point at
	     the local origin.
[RU] idForce_Constant: конструктор. Инициализирует неактивную постоянную силу:
	     нулевая сила, нет физического объекта, id клип-модели 0, точка
	     приложения в локальном начале координат.
====================
*/
idForce_Constant::idForce_Constant( void ) {
	// [EN] Force vector starts at zero (no push until SetForce is called).
	// [RU] Вектор силы изначально нулевой (толчка нет, пока не вызван SetForce).
	force		= vec3_zero;
	// [EN] No physics object bound yet; Evaluate() will be a no-op.
	// [RU] Физический объект ещё не привязан; Evaluate() будет ничего не делать.
	physics		= NULL;
	// [EN] Default clip-model index (the body's main clip model).
	// [RU] Индекс клип-модели по умолчанию (основная клип-модель тела).
	id			= 0;
	// [EN] Application point defaults to the local origin.
	// [RU] Точка приложения по умолчанию — локальное начало координат.
	point		= vec3_zero;
}

/*
================
idForce_Constant::~idForce_Constant
================
*/
/*
====================
[EN] idForce_Constant: destructor. Does nothing itself; the base idForce
	     destructor removes the object from the global force list.
[RU] idForce_Constant: деструктор. Сам ничего не делает; базовый деструктор
	     idForce удаляет объект из глобального списка сил.
====================
*/
idForce_Constant::~idForce_Constant( void ) {
	// [EN] No owned resources to release.
	// [RU] Освобождать собственные ресурсы не требуется.
}

/*
================
idForce_Constant::Save
================
*/
/*
====================
[EN] Save: writes the force vector, clip-model id and local application point
	     to the savegame. The physics pointer is deliberately omitted because it
	     references a runtime object, not persistent state.
	     @param savefile [EN] Save game writer used to serialize the fields.
	                     [RU] Объект записи сохранения для сериализации полей.
[RU] Save: записывает вектор силы, id клип-модели и локальную точку приложения
	     в файл сохранения. Указатель physics намеренно не сохраняется, так как
	     ссылается на объект времени выполнения, а не на постоянное состояние.
====================
*/
void idForce_Constant::Save( idSaveGame *savefile ) const {
	// [EN] Persist the constant force vector.
	// [RU] Сохраняем постоянный вектор силы.
	savefile->WriteVec3( force );
	// [EN] Persist the clip-model id used for origin/axis/AddForce.
	// [RU] Сохраняем id клип-модели для origin/axis/AddForce.
	savefile->WriteInt( id );
	// [EN] Persist the local application point.
	// [RU] Сохраняем локальную точку приложения.
	savefile->WriteVec3( point );
}

/*
================
idForce_Constant::Restore
================
*/
/*
====================
[EN] Restore: reads back the fields written by Save(). The physics pointer is
	     not restored; the owner of the force must call SetPhysics() afterwards.
	     @param savefile [EN] Save game reader used to deserialize the fields.
	                     [RU] Объект чтения сохранения для десериализации полей.
[RU] Restore: читает обратно поля, записанные Save(). Указатель physics не
	     восстанавливается; владелец силы должен после этого вызвать SetPhysics().
====================
*/
void idForce_Constant::Restore( idRestoreGame *savefile ) {
	// Owner needs to call SetPhysics!!
	// [EN] Translation of the comment above: the physics pointer is not stored in
	//      the savegame, so the owning object must re-bind it after Restore().
	// [RU] Перевод комментария выше: указатель physics не хранится в файле
	//      сохранения, поэтому владеющий объект должен заново привязать его
	//      после Restore().
	// [EN] Read the constant force vector back.
	// [RU] Читаем обратно постоянный вектор силы.
	savefile->ReadVec3( force );
	// [EN] Read the clip-model id back.
	// [RU] Читаем обратно id клип-модели.
	savefile->ReadInt( id );
	// [EN] Read the local application point back.
	// [RU] Читаем обратно локальную точку приложения.
	savefile->ReadVec3( point );
}

/*
================
idForce_Constant::SetPosition
================
*/
/*
====================
[EN] SetPosition: sets which physics object/clip-model and which local point the
	     constant force is applied to.
	     @param physics [EN] Target physics object.
	                   [RU] Целевой физический объект.
	     @param id [EN] Clip-model index within that physics object.
	               [RU] Индекс клип-модели внутри этого физического объекта.
	     @param point [EN] Application point in the clip model's local space.
	                  [RU] Точка приложения в локальном пространстве клип-модели.
[RU] SetPosition: задаёт, к какому физическому объекту/клип-модели и в какой
	     локальной точке прикладывается постоянная сила.
====================
*/
void idForce_Constant::SetPosition( idPhysics *physics, int id, const idVec3 &point ) {
	// [EN] Store the target physics object (no reference counting here).
	// [RU] Сохраняем целевой физический объект (без подсчёта ссылок).
	this->physics = physics;
	// [EN] Store the clip-model index.
	// [RU] Сохраняем индекс клип-модели.
	this->id = id;
	// [EN] Store the local application point.
	// [RU] Сохраняем локальную точку приложения.
	this->point = point;
}

/*
================
idForce_Constant::SetForce
================
*/
/*
====================
[EN] SetForce: assigns the constant force vector applied every frame.
	     @param force [EN] Force vector in world space.
	                  [RU] Вектор силы в мировых координатах.
[RU] SetForce: задаёт постоянный вектор силы, прикладываемый каждый кадр.
====================
*/
void idForce_Constant::SetForce( const idVec3 &force ) {
	// [EN] Copy the vector into this force object.
	// [RU] Копируем вектор в этот объект силы.
	this->force = force;
}

/*
================
idForce_Constant::SetPhysics
================
*/
/*
====================
[EN] SetPhysics: changes the physics object the force acts on. Called after
	     Restore() to re-establish the runtime binding.
	     @param physics [EN] New target physics object (may be NULL).
	                   [RU] Новый целевой физический объект (может быть NULL).
[RU] SetPhysics: меняет физический объект, на который действует сила.
	     Вызывается после Restore() для восстановления привязки времени выполнения.
====================
*/
void idForce_Constant::SetPhysics( idPhysics *physics ) {
	// [EN] Replace the stored physics pointer.
	// [RU] Заменяем сохранённый указатель на физический объект.
	this->physics = physics;
}

/*
================
idForce_Constant::Evaluate
================
*/
/*
====================
[EN] Evaluate: applies the constant force. The local application point is
	     transformed to world space:
	       worldPoint = physics->GetOrigin(id) + point * physics->GetAxis(id)
	     where GetAxis(id) is the 3x3 orientation matrix of the clip model, so
	     "point * axis" rotates the local offset into world space. The force is
	     then added at that world point via physics->AddForce(id, p, force),
	     which may also produce a torque if the point is off the center of mass.
	     @param time [EN] Game time in milliseconds; unused for a constant force.
	                 [RU] Игровое время в миллисекундах; не используется для
	                 постоянной силы.
[RU] Evaluate: прикладывает постоянную силу. Локальная точка приложения
	     переводится в мировые координаты:
	       worldPoint = physics->GetOrigin(id) + point * physics->GetAxis(id)
	     где GetAxis(id) — матрица ориентации 3x3 клип-модели, поэтому
	     "point * axis" поворачивает локальное смещение в мировые координаты.
	     Затем сила добавляется в эту мировую точку через
	     physics->AddForce(id, p, force), что может создать и момент, если
	     точка не совпадает с центром масс.
====================
*/
void idForce_Constant::Evaluate( int time ) {
	// [EN] World-space position where the force will be applied.
	// [RU] Позиция в мировых координатах, куда будет приложена сила.
	idVec3 p;

	// [EN] Do nothing if no physics object is bound.
	// [RU] Ничего не делаем, если физический объект не привязан.
	if ( !physics ) {
		return;
	}

	// [EN] Transform the local application point into world space using the
	//      clip model's origin and orientation.
	// [RU] Переводим локальную точку приложения в мировые координаты через
	//      origin и ориентацию клип-модели.
	p = physics->GetOrigin( id ) + point * physics->GetAxis( id );

	// [EN] Add the constant force at the computed world point.
	// [RU] Добавляем постоянную силу в вычисленную мировую точку.
	physics->AddForce( id, p, force );
}

/*
================
idForce_Constant::RemovePhysics
================
*/
/*
====================
[EN] RemovePhysics: clears the physics pointer if the given object is the one
	     this force currently uses, preventing a dangling pointer when that
	     physics object is deleted.
	     @param phys [EN] Physics object being destroyed.
	                 [RU] Уничтожаемый физический объект.
[RU] RemovePhysics: сбрасывает указатель physics, если переданный объект — тот,
	     который сейчас используется этой силой, предотвращая висячий указатель
	     при удалении физического объекта.
====================
*/
void idForce_Constant::RemovePhysics( const idPhysics *phys ) {
	// [EN] Only detach if it is our bound physics object.
	// [RU] Отвязываем только если это наш привязанный физический объект.
	if ( physics == phys ) {
		physics = NULL;
	}
}
