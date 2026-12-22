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

	[EN] Implementation of idForce_Spring, the spring force generator.
	[RU] Реализация idForce_Spring — генератора силы пружины.

===============================================================================
*/

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

// [EN] Class declaration macro: idForce_Spring derives from idForce.
// [RU] Макрос объявления класса: idForce_Spring наследует idForce.
CLASS_DECLARATION( idForce, idForce_Spring )
END_CLASS

/*
================
idForce_Spring::idForce_Spring
================
*/
/*
====================
[EN] idForce_Spring: constructor. Defaults: stiffness 100 for both stretch and
	     compression, no damping, restLength 0, both physics objects NULL,
	     both clip-model ids 0 and both local attachment points at the origin.
[RU] idForce_Spring: конструктор. По умолчанию: жёсткость 100 и для
	     растяжения, и для сжатия, без демпфирования, restLength 0, оба
	     физических объекта NULL, оба id клип-моделей 0 и обе локальные точки
	     крепления в начале координат.
====================
*/
idForce_Spring::idForce_Spring( void ) {
	// [EN] Stiffness used when stretched beyond restLength.
	// [RU] Жёсткость при растяжении сверх restLength.
	Kstretch		= 100.0f;
	// [EN] Stiffness used when compressed below restLength.
	// [RU] Жёсткость при сжатии ниже restLength.
	Kcompress		= 100.0f;
	// [EN] No velocity damping by default.
	// [RU] Демпфирование по скорости по умолчанию отключено.
	damping			= 0.0f;
	// [EN] Default rest length is zero.
	// [RU] Длина покоя по умолчанию равна нулю.
	restLength		= 0.0f;
	// [EN] First end is not attached to any physics object (anchored at p1).
	// [RU] Первый конец не привязан к физическому объекту (закреплён в p1).
	physics1		= NULL;
	// [EN] Clip-model id for the first end.
	// [RU] Id клип-модели для первого конца.
	id1				= 0;
	// [EN] Local attachment point for the first end.
	// [RU] Локальная точка крепления для первого конца.
	p1				= vec3_zero;
	// [EN] Second end is not attached to any physics object (anchored at p2).
	// [RU] Второй конец не привязан к физическому объекту (закреплён в p2).
	physics2		= NULL;
	// [EN] Clip-model id for the second end.
	// [RU] Id клип-модели для второго конца.
	id2				= 0;
	// [EN] Local attachment point for the second end.
	// [RU] Локальная точка крепления для второго конца.
	p2				= vec3_zero;
}

/*
================
idForce_Spring::~idForce_Spring
================
*/
/*
====================
[EN] idForce_Spring: destructor. Does nothing itself; the base destructor
	     removes this force from the global force list.
[RU] idForce_Spring: деструктор. Сам ничего не делает; базовый деструктор
	     удаляет эту силу из глобального списка сил.
====================
*/
idForce_Spring::~idForce_Spring( void ) {
	// [EN] No owned resources to release.
	// [RU] Освобождать собственные ресурсы не требуется.
}

/*
================
idForce_Spring::InitSpring
================
*/
/*
====================
[EN] InitSpring: stores the spring constants that control how the spring
	     behaves in Evaluate().
	     @param Kstretch [EN] Stretch stiffness (used when length > restLength).
	                     [RU] Жёсткость на растяжение (при length > restLength).
	     @param Kcompress [EN] Compression stiffness (used when length < restLength).
	                      [RU] Жёсткость на сжатие (при length < restLength).
	     @param damping [EN] Damping coefficient for relative velocity along the
	                    spring; values <= 0 disable damping.
	                    [RU] Коэффициент демпфирования относительной скорости вдоль
	                    пружины; значения <= 0 отключают демпфирование.
	     @param restLength [EN] Natural spring length where no force is produced.
	                       [RU] Естественная длина пружины, при которой сила не возникает.
[RU] InitSpring: сохраняет константы пружины, определяющие её поведение в Evaluate().
====================
*/
void idForce_Spring::InitSpring( float Kstretch, float Kcompress, float damping, float restLength ) {
	// [EN] Store stretch stiffness.
	// [RU] Сохраняем жёсткость на растяжение.
	this->Kstretch = Kstretch;
	// [EN] Store compression stiffness.
	// [RU] Сохраняем жёсткость на сжатие.
	this->Kcompress = Kcompress;
	// [EN] Store damping coefficient.
	// [RU] Сохраняем коэффициент демпфирования.
	this->damping = damping;
	// [EN] Store rest length.
	// [RU] Сохраняем длину покоя.
	this->restLength = restLength;
}

/*
================
idForce_Spring::SetPosition
================
*/
/*
====================
[EN] SetPosition: binds both ends of the spring. Each end is a physics object
	     (or NULL for a fixed world anchor), a clip-model id and a local point.
	     @param physics1 [EN] First physics object or NULL for a fixed end.
	                    [RU] Первый физический объект или NULL для фиксированного конца.
	     @param id1 [EN] Clip-model id on physics1.
	               [RU] Id клип-модели на physics1.
	     @param p1 [EN] Local attachment point on physics1 (world point if NULL).
	               [RU] Локальная точка крепления на physics1 (мировая точка при NULL).
	     @param physics2 [EN] Second physics object or NULL for a fixed end.
	                    [RU] Второй физический объект или NULL для фиксированного конца.
	     @param id2 [EN] Clip-model id on physics2.
	               [RU] Id клип-модели на physics2.
	     @param p2 [EN] Local attachment point on physics2 (world point if NULL).
	               [RU] Локальная точка крепления на physics2 (мировая точка при NULL).
[RU] SetPosition: привязывает оба конца пружины. Каждый конец — физический объект
	     (или NULL для фиксированного мирового якоря), id клип-модели и локальная
	     точка.
====================
*/
void idForce_Spring::SetPosition( idPhysics *physics1, int id1, const idVec3 &p1, idPhysics *physics2, int id2, const idVec3 &p2 ) {
	// [EN] First physics object.
	// [RU] Первый физический объект.
	this->physics1 = physics1;
	// [EN] First clip-model id.
	// [RU] Id первой клип-модели.
	this->id1 = id1;
	// [EN] First local attachment point.
	// [RU] Первая локальная точка крепления.
	this->p1 = p1;
	// [EN] Second physics object.
	// [RU] Второй физический объект.
	this->physics2 = physics2;
	// [EN] Second clip-model id.
	// [RU] Id второй клип-модели.
	this->id2 = id2;
	// [EN] Second local attachment point.
	// [RU] Вторая локальная точка крепления.
	this->p2 = p2;
}

/*
================
idForce_Spring::Evaluate
================
*/
/*
====================
[EN] Evaluate: computes the spring force between the two attachment points and
	     applies it to the bound physics objects.
	     Algorithm:
	       - Start with pos1 = p1, pos2 = p2 so that a NULL physics object means
	         the corresponding end is fixed at that world position.
	       - If a physics object exists, compute its world attachment point as
	         origin(id) + p * axis(id), and when damping > 0 query
	         GetImpactInfo() at that point to get its velocity.
	       - force = pos2 - pos1 is the spring axis (not yet normalized).
	       - dampingForce projects the relative velocity (velocity2 - velocity1)
	         onto that axis: damping * ((relVel . force) / (force . force)) * force.
	       - length = force.Normalize() makes force a unit vector from pos1 to
	         pos2 and stores the current distance in length.
	       - If length > restLength (stretched) and Kstretch > 0: apply
	         Square(length - restLength) * Kstretch along force (minus damping)
	         to physics1 at pos1 and the opposite force to physics2 at pos2
	         (pulls the ends together).
	       - Otherwise (compressed, length <= restLength) and Kcompress > 0:
	         compute the same magnitude using Kcompress and apply it with
	         reversed signs: -force to physics1 and +force to physics2 (pushes
	         the ends apart).
	     @param time [EN] Game time in milliseconds; not used by this method.
	                 [RU] Игровое время в миллисекундах; методом не используется.
[RU] Evaluate: вычисляет силу пружины между двумя точками крепления и
	     прикладывает её к привязанным физическим объектам.
	     Алгоритм:
	       - Начинаем с pos1 = p1, pos2 = p2, чтобы NULL-объект означал
	         фиксированный конец в соответствующей мировой точке.
	       - Если физический объект есть, его мировая точка крепления равна
	         origin(id) + p * axis(id); при damping > 0 запрашивается
	         GetImpactInfo() в этой точке для получения скорости.
	       - force = pos2 - pos1 — ось пружины (ещё не нормализованная).
	       - dampingForce проецирует относительную скорость (velocity2 - velocity1)
	         на эту ось: damping * ((relVel . force) / (force . force)) * force.
	       - length = force.Normalize() делает force единичным вектором от pos1 к
	         pos2 и сохраняет текущее расстояние в length.
	       - Если length > restLength (растяжение) и Kstretch > 0: прикладываем
	         Square(length - restLength) * Kstretch вдоль force (минус демпфирование)
	         к physics1 в pos1 и противоположную силу к physics2 в pos2
	         (стягивает концы).
	       - Иначе (сжатие, length <= restLength) и Kcompress > 0: вычисляем ту же
	         величину с Kcompress и прикладываем с обратными знаками: -force к
	         physics1 и +force к physics2 (расталкивает концы).
====================
*/
void idForce_Spring::Evaluate( int time ) {
	// [EN] Current distance between the two attachment points.
	// [RU] Текущее расстояние между двумя точками крепления.
	float length;
	// [EN] Temporary orientation matrix of a physics clip model.
	// [RU] Временная матрица ориентации клип-модели физического объекта.
	idMat3 axis;
	// [EN] World positions of both ends, their velocities, the computed spring
	//      force and the damping force vector.
	// [RU] Мировые позиции обоих концов, их скорости, вычисленная сила пружины
	//      и вектор силы демпфирования.
	idVec3 pos1, pos2, velocity1, velocity2, force, dampingForce;
	// [EN] Impact information filled by GetImpactInfo (position, velocity, etc.).
	// [RU] Информация о воздействии, заполняемая GetImpactInfo (позиция, скорость и т.д.).
	impactInfo_t info;

	// [EN] Default world positions: local p values (used as world anchors when
	//      the corresponding physics pointer is NULL).
	// [RU] Позиции по умолчанию: значения p (используются как мировые якоря,
	//      если соответствующий указатель physics равен NULL).
	pos1 = p1;
	pos2 = p2;
	// [EN] Assume both ends are stationary unless velocities are queried below.
	// [RU] Считаем оба конца неподвижными, пока скорости не запрошены ниже.
	velocity1 = velocity2 = vec3_origin;

	// [EN] Resolve the first attachment point on physics1, if any.
	// [RU] Определяем первую точку крепления на physics1, если он задан.
	if ( physics1 ) {
		// [EN] Get orientation of clip model id1.
		// [RU] Получаем ориентацию клип-модели id1.
		axis = physics1->GetAxis( id1 );
		// [EN] Start from the clip model's world origin.
		// [RU] Начинаем с мирового origin клип-модели.
		pos1 = physics1->GetOrigin( id1 );
		// [EN] Add local offset p1 rotated into world space.
		// [RU] Добавляем локальное смещение p1, повёрнутое в мировые координаты.
		pos1 += p1 * axis;
		// [EN] Damping needs the velocity of the attachment point.
		// [RU] Для демпфирования нужна скорость точки крепления.
		if ( damping > 0.0f ) {
			physics1->GetImpactInfo( id1, pos1, &info );
			velocity1 = info.velocity;
		}
	}

	// [EN] Resolve the second attachment point on physics2, if any.
	// [RU] Определяем вторую точку крепления на physics2, если он задан.
	if ( physics2 ) {
		// [EN] Get orientation of clip model id2.
		// [RU] Получаем ориентацию клип-модели id2.
		axis = physics2->GetAxis( id2 );
		// [EN] Start from the clip model's world origin.
		// [RU] Начинаем с мирового origin клип-модели.
		pos2 = physics2->GetOrigin( id2 );
		// [EN] Add local offset p2 rotated into world space.
		// [RU] Добавляем локальное смещение p2, повёрнутое в мировые координаты.
		pos2 += p2 * axis;
		// [EN] Query point velocity for damping.
		// [RU] Запрашиваем скорость точки для демпфирования.
		if ( damping > 0.0f ) {
			physics2->GetImpactInfo( id2, pos2, &info );
			velocity2 = info.velocity;
		}
	}

	// [EN] Spring axis vector from pos1 to pos2 (length not yet normalized).
	// [RU] Вектор оси пружины от pos1 к pos2 (длина ещё не нормализована).
	force = pos2 - pos1;
	// [EN] Damping force along the spring: scalar projection of relative velocity
	//      onto the (unnormalized) force vector, scaled by damping, then applied
	//      as a vector along force. Note the denominator force * force; if both
	//      points coincide it is zero.
	// [RU] Сила демпфирования вдоль пружины: скалярная проекция относительной
	//      скорости на (ненормализованный) вектор force, умноженная на damping,
	//      затем направленная вдоль force. В знаменателе force * force; если обе
	//      точки совпадают, он равен нулю.
	dampingForce = ( damping * ( ((velocity2 - velocity1) * force) / (force * force) ) ) * force;
	// [EN] Normalize force to unit direction pos1->pos2 and save the distance.
	// [RU] Нормализуем force до единичного направления pos1->pos2 и сохраняем расстояние.
	length = force.Normalize();

	// if the spring is stretched
	// [EN] Translation: "if the spring is stretched" (length exceeds rest length).
	// [RU] Перевод: «если пружина растянута» (длина превышает длину покоя).
	if ( length > restLength ) {
		// [EN] Only pull if stretch stiffness is positive.
		// [RU] Стягиваем, только если жёсткость на растяжение положительна.
		if ( Kstretch > 0.0f ) {
			// [EN] Force magnitude = Kstretch * (extension)^2 along pos1->pos2,
			//      minus damping; note the quadratic dependence on extension.
			// [RU] Величина силы = Kstretch * (растяжение)^2 вдоль pos1->pos2,
			//      минус демпфирование; обратите внимание на квадратичную
			//      зависимость от растяжения.
			force = ( Square( length - restLength ) * Kstretch ) * force - dampingForce;
			// [EN] Pull physics1 toward physics2 (+force at pos1).
			// [RU] Тянем physics1 к physics2 (+force в pos1).
			if ( physics1 ) {
				physics1->AddForce( id1, pos1, force );
			}
			// [EN] Pull physics2 toward physics1 (equal and opposite -force at pos2).
			// [RU] Тянем physics2 к physics1 (равная и противоположная -force в pos2).
			if ( physics2 ) {
				physics2->AddForce( id2, pos2, -force );
			}
		}
	}
	else {
		// [EN] Spring is at or below rest length: compress/push apart.
		// [RU] Пружина на длине покоя или сжата: расталкиваем концы.
		if ( Kcompress > 0.0f ) {
			// [EN] Compression magnitude uses Kcompress with the squared (negative
			//      extension)^2, along pos1->pos2, minus damping.
			// [RU] Величина сжатия использует Kcompress с квадратом (отрицательного
			//      удлинения)^2 вдоль pos1->pos2, минус демпфирование.
			force = ( Square( length - restLength ) * Kcompress ) * force - dampingForce;
			// [EN] Push physics1 away from physics2 (-force at pos1).
			// [RU] Толкаем physics1 от physics2 (-force в pos1).
			if ( physics1 ) {
				physics1->AddForce( id1, pos1, -force );
			}
			// [EN] Push physics2 away from physics1 (+force at pos2).
			// [RU] Толкаем physics2 от physics1 (+force в pos2).
			if ( physics2 ) {
				physics2->AddForce( id2, pos2, force );
			}
		}
	}
}

/*
================
idForce_Spring::RemovePhysics
================
*/
/*
====================
[EN] RemovePhysics: clears each end's physics pointer if it matches the physics
	     object being deleted. The end then becomes a fixed world anchor at p1/p2.
	     @param phys [EN] Physics object being deleted.
	                 [RU] Удаляемый физический объект.
[RU] RemovePhysics: сбрасывает указатель физического объекта для каждого конца,
	     если он совпадает с удаляемым объектом. Конец после этого становится
	     фиксированным мировым якорем в p1/p2.
====================
*/
void idForce_Spring::RemovePhysics( const idPhysics *phys ) {
	// [EN] Detach first end if it references the deleted physics object.
	// [RU] Отвязываем первый конец, если он ссылается на удаляемый физический объект.
	if ( physics1 == phys ) {
		physics1 = NULL;
	}
	// [EN] Detach second end if it references the deleted physics object.
	// [RU] Отвязываем второй конец, если он ссылается на удаляемый физический объект.
	if ( physics2 == phys ) {
		physics2 = NULL;
	}
}
