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

	[EN] Implementation of idForce_Drag, the interactive drag force generator.
	[RU] Реализация idForce_Drag — генератора силы интерактивного перетаскивания.

===============================================================================
*/

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

// [EN] Class declaration macro: idForce_Drag derives from idForce.
// [RU] Макрос объявления класса: idForce_Drag наследует idForce.
CLASS_DECLARATION( idForce, idForce_Drag )
END_CLASS

/*
================
idForce_Drag::idForce_Drag
================
*/
/*
====================
[EN] idForce_Drag: constructor. Initializes an inactive drag with damping 0.5,
	     no physics object, clip-model id 0, local grab point at the origin and
	     drag target at the world origin.
[RU] idForce_Drag: конструктор. Инициализирует неактивное перетаскивание с
	     затуханием 0.5, без физического объекта, id клип-модели 0, локальной
	     точкой захвата в начале координат и целью в мировом начале координат.
====================
*/
idForce_Drag::idForce_Drag( void ) {
	// [EN] Default damping: half of the velocity is preserved each step.
	// [RU] Затухание по умолчанию: половина скорости сохраняется за шаг.
	damping			= 0.5f;
	// [EN] Target starts at the origin.
	// [RU] Цель изначально в начале координат.
	dragPosition	= vec3_zero;
	// [EN] No physics object bound yet.
	// [RU] Физический объект ещё не привязан.
	physics			= NULL;
	// [EN] Default clip-model id 0.
	// [RU] Id клип-модели по умолчанию 0.
	id				= 0;
	// [EN] Local grab point starts at the origin.
	// [RU] Локальная точка захвата изначально в начале координат.
	p				= vec3_zero;
	// [EN] Redundant reset of the drag target (same value as above).
	// [RU] Повторный сброс цели перетаскивания (то же значение, что выше).
	dragPosition	= vec3_zero;
}

/*
================
idForce_Drag::~idForce_Drag
================
*/
/*
====================
[EN] idForce_Drag: destructor. No owned resources; base destructor unregisters
	     the force from the global list.
[RU] idForce_Drag: деструктор. Собственных ресурсов нет; базовый деструктор
	     снимает силу с глобального списка.
====================
*/
idForce_Drag::~idForce_Drag( void ) {
	// [EN] Nothing to release.
	// [RU] Освобождать нечего.
}

/*
================
idForce_Drag::Init
================
*/
/*
====================
[EN] Init: sets the damping used when dragging. Only accepts values in the
	     half-open interval [0.0, 1.0); invalid values leave damping unchanged.
	     @param damping [EN] Damping coefficient; 0 follows the target very
	                    tightly, approaching 1 gives heavy/smooth dragging.
	                    [RU] Коэффициент затухания; 0 — очень плотное следование
	                    за целью, близко к 1 — тяжёлое/плавное перетаскивание.
[RU] Init: задаёт затухание, используемое при перетаскивании. Принимает только
	     значения из полуинтервала [0.0, 1.0); недопустимые значения оставляют
	     damping без изменений.
====================
*/
void idForce_Drag::Init( float damping ) {
	// [EN] Reject negative values and 1.0 or greater.
	// [RU] Отклоняем отрицательные значения и 1.0 или больше.
	if ( damping >= 0.0f && damping < 1.0f ) {
		this->damping = damping;
	}
}

/*
================
idForce_Drag::SetPhysics
================
*/
/*
====================
[EN] SetPhysics: assigns the physics object being dragged, its clip-model id
	     and the local grab point used to compute the dragged handle position.
	     @param phys [EN] Physics object to drag. (Parameter is named "phys" in
	                 the implementation despite being declared "physics" in the
	                 header; it stores into the member "physics".)
	                 [RU] Физический объект для перетаскивания. (В реализации
	                 параметр назван "phys", хотя в заголовке объявлен как
	                 "physics"; значение записывается в член "physics".)
	     @param id [EN] Clip-model index of that physics object.
	               [RU] Индекс клип-модели этого физического объекта.
	     @param p [EN] Grab point in the clip model's local space.
	              [RU] Точка захвата в локальном пространстве клип-модели.
[RU] SetPhysics: задаёт перетаскиваемый физический объект, id его клип-модели и
	     локальную точку захвата, используемую для вычисления позиции ручки.
====================
*/
void idForce_Drag::SetPhysics( idPhysics *phys, int id, const idVec3 &p ) {
	// [EN] Bind the physics object.
	// [RU] Привязываем физический объект.
	this->physics = phys;
	// [EN] Store the clip-model id.
	// [RU] Сохраняем id клип-модели.
	this->id = id;
	// [EN] Store the local grab point.
	// [RU] Сохраняем локальную точку захвата.
	this->p = p;
}

/*
================
idForce_Drag::SetDragPosition
================
*/
/*
====================
[EN] SetDragPosition: sets the world-space point the grabbed handle should be
	     pulled toward.
	     @param pos [EN] New drag target in world space.
	                [RU] Новая цель перетаскивания в мировых координатах.
[RU] SetDragPosition: задаёт точку в мировых координатах, к которой должно
	     притягиваться захваченное место объекта.
====================
*/
void idForce_Drag::SetDragPosition( const idVec3 &pos ) {
	// [EN] Copy the target position.
	// [RU] Копируем целевую позицию.
	this->dragPosition = pos;
}

/*
================
idForce_Drag::GetDragPosition
================
*/
/*
====================
[EN] GetDragPosition: returns a const reference to the world-space drag target.
	     @return [EN] Reference to the member dragPosition.
	             [RU] Ссылка на член dragPosition.
[RU] GetDragPosition: возвращает константную ссылку на цель перетаскивания в
	     мировых координатах.
====================
*/
const idVec3 &idForce_Drag::GetDragPosition( void ) const {
	// [EN] Caller must not modify the returned reference through const_cast;
	//      the reference remains valid while this force object lives.
	// [RU] Вызывающий не должен изменять возвращённую ссылку через const_cast;
	//      ссылка действительна, пока жив этот объект силы.
	return this->dragPosition;
}

/*
================
idForce_Drag::GetDraggedPosition
================
*/
/*
====================
[EN] GetDraggedPosition: computes the world-space position of the local grab
	     point p on the currently bound physics object:
	       origin(id) + p * axis(id)
	     where axis(id) is the clip model's 3x3 orientation.
	     @return [EN] World-space handle position (by value). Assumes physics is
	             not NULL (no NULL check is performed here).
	             [RU] Позиция ручки в мировых координатах (по значению). Предполагает,
	             что physics не NULL (проверка на NULL здесь не выполняется).
[RU] GetDraggedPosition: вычисляет позицию в мировых координатах локальной точки
	     захвата p на текущем привязанном физическом объекте:
	       origin(id) + p * axis(id)
	     где axis(id) — матрица ориентации 3x3 клип-модели.
====================
*/
const idVec3 idForce_Drag::GetDraggedPosition( void ) const {
	// [EN] Transform local p into world space and return the result.
	// [RU] Переводим локальную точку p в мировые координаты и возвращаем результат.
	return ( physics->GetOrigin( id ) + p * physics->GetAxis( id ) );
}

/*
================
idForce_Drag::Evaluate
================
*/
/*
====================
[EN] Evaluate: drives the physics object toward the drag target by directly
	     setting velocities (this force does not accumulate AddForce/AddTorque).
	     Steps:
	       1. If there is a trace-model clip model, query its mass properties
	          (with density 1.0) to find the local center of mass; otherwise use
	          the clip-model origin.
	       2. Convert center of mass, grab point and target into world space.
	       3. Compute rotation that maps the current handle direction onto the
	          direction from the center of mass to the target and set that
	          angular velocity on the physics object.
	       4. Blend the current linear velocity (scaled by damping) with a
	          positional correction along the direction to the target, scaled by
	          (1 - damping) and by the distance difference l1 - l2.
	     @param time [EN] Game time in milliseconds; not used directly because the
	                 velocities are expressed per fixed USERCMD_MSEC frame.
	                 [RU] Игровое время в миллисекундах; напрямую не используется,
	                 так как скорости выражены на фиксированный кадр USERCMD_MSEC.
[RU] Evaluate: тянет физический объект к цели перетаскивания, напрямую задавая
	     скорости (сила не накапливает AddForce/AddTorque).
	     Шаги:
	       1. Если клип-модель является trace-моделью, запрашиваются её массовые
	          свойства (плотность 1.0), чтобы найти локальный центр масс; иначе
	          используется начало координат клип-модели.
	       2. Центр масс, точка захвата и цель переводятся в мировые координаты.
	       3. Вычисляется поворот, совмещающий текущее направление ручки с
	          направлением от центра масс к цели, и задаётся угловая скорость.
	       4. Текущая линейная скорость (умноженная на damping) смешивается с
	          позиционной коррекцией вдоль направления к цели, масштабированной
	          на (1 - damping) и разность расстояний l1 - l2.
====================
*/
void idForce_Drag::Evaluate( int time ) {
	// [EN] l1/l2 become the distances from the center of mass to the target and
	//      to the current handle point after Normalize(); mass is filled by
	//      GetMassProperties but not used further here.
	// [RU] l1/l2 после Normalize() становятся расстояниями от центра масс до
	//      цели и до текущей точки ручки; mass заполняется GetMassProperties,
	//      но далее здесь не используется.
	float l1, l2, mass;
	// [EN] World-space handle position, unit direction/distance vectors,
	//      resulting linear velocity and world-space center of mass.
	// [RU] Позиция ручки в мировых координатах, единичные направляющие/расстояния,
	//      итоговая линейная скорость и центр масс в мировых координатах.
	idVec3 dragOrigin, dir1, dir2, velocity, centerOfMass;
	// [EN] Local inertia tensor filled by GetMassProperties; unused afterwards.
	// [RU] Локальный тензор инерции, заполняемый GetMassProperties; далее не используется.
	idMat3 inertiaTensor;
	// [EN] Rotation from current handle direction to target direction.
	// [RU] Поворот от текущего направления ручки к направлению на цель.
	idRotation rotation;
	// [EN] Clip model of the dragged body (bounds/mass source).
	// [RU] Клип-модель перетаскиваемого тела (источник габаритов/массы).
	idClipModel *clipModel;

	// [EN] Without a physics object there is nothing to drag.
	// [RU] Без физического объекта перетаскивать нечего.
	if ( !physics ) {
		return;
	}

	// [EN] Get the clip model to query mass properties if it is a trace model.
	// [RU] Получаем клип-модель, чтобы запросить массовые свойства, если это trace-модель.
	clipModel = physics->GetClipModel( id );
	if ( clipModel != NULL && clipModel->IsTraceModel() ) {
		// [EN] Density 1.0 supplies local center of mass and inertia tensor;
		//      only centerOfMass is consumed below.
		// [RU] Плотность 1.0 даёт локальный центр масс и тензор инерции; ниже
		//      используется только centerOfMass.
		clipModel->GetMassProperties( 1.0f, mass, centerOfMass, inertiaTensor );
	} else {
		// [EN] Fallback: assume local center of mass at the model origin.
		// [RU] Запасной вариант: считаем локальный центр масс в начале координат модели.
		centerOfMass.Zero();
	}

	// [EN] Transform local center of mass to world space.
	// [RU] Переводим локальный центр масс в мировые координаты.
	centerOfMass = physics->GetOrigin( id ) + centerOfMass * physics->GetAxis( id );
	// [EN] Current world-space position of the grabbed handle point.
	// [RU] Текущая мировая позиция захваченной точки ручки.
	dragOrigin = physics->GetOrigin( id ) + p * physics->GetAxis( id );

	// [EN] Vector from center of mass to the drag target.
	// [RU] Вектор от центра масс к цели перетаскивания.
	dir1 = dragPosition - centerOfMass;
	// [EN] Vector from center of mass to the current handle position.
	// [RU] Вектор от центра масс к текущей позиции ручки.
	dir2 = dragOrigin - centerOfMass;
	// [EN] Normalize dir1 and keep its original length in l1.
	// [RU] Нормализуем dir1 и сохраняем исходную длину в l1.
	l1 = dir1.Normalize();
	// [EN] Normalize dir2 and keep its original length in l2.
	// [RU] Нормализуем dir2 и сохраняем исходную длину в l2.
	l2 = dir2.Normalize();

	// [EN] Build rotation around center of mass taking dir2 to dir1
	//      (axis dir2 x dir1, angle = acos of dot product in degrees).
	// [RU] Строим поворот вокруг центра масс, переводящий dir2 в dir1
	//      (ось dir2 x dir1, угол = acos скалярного произведения в градусах).
	rotation.Set( centerOfMass, dir2.Cross( dir1 ), RAD2DEG( idMath::ACos( dir1 * dir2 ) ) );
	// [EN] Convert the rotation vector (axis * angle in radians) to angular
	//      velocity per second by dividing by the frame duration in seconds,
	//      then assign it to the physics object.
	// [RU] Преобразуем вектор поворота (ось * угол в радианах) в угловую скорость
	//      в секунду делением на длительность кадра в секундах, затем задаём её
	//      физическому объекту.
	physics->SetAngularVelocity( rotation.ToAngularVelocity() / MS2SEC( USERCMD_MSEC ), id );

	// [EN] Linear velocity: keep damping * current velocity, add a pull toward
	//      the target proportional to (l1 - l2) * (1 - damping) / frameTime.
	// [RU] Линейная скорость: сохраняем damping * текущую скорость, добавляем
	//      тягу к цели пропорционально (l1 - l2) * (1 - damping) / длительность кадра.
	velocity = physics->GetLinearVelocity( id ) * damping + dir1 * ( ( l1 - l2 ) * ( 1.0f - damping ) / MS2SEC( USERCMD_MSEC ) );
	// [EN] Apply the resulting linear velocity to the physics object.
	// [RU] Применяем полученную линейную скорость к физическому объекту.
	physics->SetLinearVelocity( velocity, id );
}

/*
================
idForce_Drag::RemovePhysics
================
*/
/*
====================
[EN] RemovePhysics: detaches from the physics object being deleted so no
	     dangling pointer remains.
	     @param phys [EN] Physics object being deleted.
	                 [RU] Удаляемый физический объект.
[RU] RemovePhysics: отвязывается от удаляемого физического объекта, чтобы не
	     остался висячий указатель.
====================
*/
void idForce_Drag::RemovePhysics( const idPhysics *phys ) {
	// [EN] Clear our pointer only if it matches the deleted object.
	// [RU] Сбрасываем наш указатель только если он совпадает с удаляемым объектом.
	if ( physics == phys ) {
		physics = NULL;
	}
}
