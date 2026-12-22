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

#ifndef __FORCE_SPRING_H__
#define __FORCE_SPRING_H__

/*
===============================================================================

	Spring force

	[RU] Сила пружины

===============================================================================
*/

/*
===============================================================================

	[EN] File overview: declares idForce_Spring, a spring force generator that
	connects two points on two physics objects (either object may be NULL, which
	effectively pins that end to a fixed world point stored in p1/p2). The spring
	pulls the points together when stretched beyond restLength and pushes them
	apart when compressed, with separate stiffness constants for stretch and
	compression plus optional velocity damping.

	[RU] Обзор файла: объявляет idForce_Spring — генератор силы пружины, который
	соединяет две точки на двух физических объектах (любой объект может быть
	NULL, что фактически закрепляет его конец в фиксированной мировой точке,
	хранящейся в p1/p2). Пружина стягивает точки, когда растяжение превышает
	restLength, и расталкивает их при сжатии, с раздельными коэффициентами
	жёсткости для растяжения и сжатия и необязательным демпфированием по скорости.

===============================================================================
*/

/*
===============================================================================

	[EN] idForce_Spring: spring force generator.
	     - InitSpring() sets the stiffness values (Kstretch, Kcompress), damping
	       and restLength.
	     - SetPosition() binds the two attachment points (physics object, clip
	       model id and local point for each end).
	     - Evaluate() computes the world positions of both ends, their velocities
	       (when damping is enabled), the direction and length of the spring, and
	       applies equal and opposite forces along the spring axis at both points.
	     - Nonlinear force law: stiffness * (length - restLength)^2 along the
	       spring direction, minus a damping term.

	[RU] idForce_Spring: генератор силы пружины.
	     - InitSpring() задаёт жёсткость (Kstretch, Kcompress), демпфирование и
	       restLength.
	     - SetPosition() привязывает две точки крепления (физический объект, id
	       клип-модели и локальную точку для каждого конца).
	     - Evaluate() вычисляет мировые позиции обоих концов, их скорости (при
	       включённом демпфировании), направление и длину пружины и прикладывает
	       равные и противоположные силы вдоль оси пружины в обеих точках.
	     - Нелинейный закон силы: жёсткость * (length - restLength)^2 вдоль
	       направления пружины минус член демпфирования.

===============================================================================
*/
class idForce_Spring : public idForce {

public:
	// [EN] Registers the class with the Doom 3 class system.
	// [RU] Регистрирует класс в системе классов Doom 3.
	CLASS_PROTOTYPE( idForce_Spring );

	/*
	====================
	[EN] idForce_Spring: constructor. Sets default stiffness 100 for stretch and
	     compression, zero damping, zero rest length, both physics objects NULL
	     and both attachment points at the local origin.
	[RU] idForce_Spring: конструктор. Задаёт жёсткость по умолчанию 100 для
	     растяжения и сжатия, нулевое демпфирование, нулевую длину покоя, оба
	     физических объекта NULL и обе точки крепления в локальном начале координат.
	====================
	*/
						idForce_Spring( void );

	/*
	====================
	[EN] ~idForce_Spring: destructor. No owned resources; base destructor
	     removes the force from forceList.
	[RU] ~idForce_Spring: деструктор. Собственных ресурсов нет; базовый
	     деструктор удаляет силу из forceList.
	====================
	*/
	virtual				~idForce_Spring( void );

						// initialize the spring
	/*
	====================
	[EN] InitSpring: configures the physical parameters of the spring.
	     @param Kstretch [EN] Stiffness coefficient used when the spring is longer
	                     than restLength (must be > 0 to act; <= 0 disables pull).
	                     [RU] Коэффициент жёсткости при длине больше restLength
	                     (должен быть > 0, чтобы действовать; <= 0 отключает тягу).
	     @param Kcompress [EN] Stiffness coefficient used when the spring is shorter
	                      than restLength (<= 0 disables push).
	                      [RU] Коэффициент жёсткости при длине меньше restLength
	                      (<= 0 отключает толкание).
	     @param damping [EN] Velocity damping factor; > 0 makes Evaluate() query
	                    impact info to obtain point velocities and subtract a
	                    damping force along the spring.
	                    [RU] Коэффициент демпфирования по скорости; > 0 заставляет
	                    Evaluate() запрашивать impact info для получения скоростей
	                    точек и вычитать силу демпфирования вдоль пружины.
	     @param restLength [EN] Natural length of the spring at which neither
	                       stretch nor compression force is generated.
	                       [RU] Естественная длина пружины, при которой не
	                       возникает ни силы растяжения, ни силы сжатия.
	[RU] InitSpring: задаёт физические параметры пружины.
	====================
	*/
	void				InitSpring( float Kstretch, float Kcompress, float damping, float restLength );

						// set the entities and positions on these entities the spring is attached to
	/*
	====================
	[EN] SetPosition: attaches the two ends of the spring. Each end is defined by
	     a physics object (may be NULL for a fixed/world-anchored end), a
	     clip-model id and a local point p1/p2. The world position of each end is
	     origin(id) + p * axis(id), or just p if the physics pointer is NULL.
	     @param physics1 [EN] First physics object (NULL = end 1 is fixed at p1).
	                    [RU] Первый физический объект (NULL = конец 1 закреплён в p1).
	     @param id1 [EN] Clip-model id on physics1.
	               [RU] Id клип-модели на physics1.
	     @param p1 [EN] Attachment point on physics1 in local space (world point
	               if physics1 is NULL).
	               [RU] Точка крепления на physics1 в локальном пространстве
	               (мировая точка, если physics1 == NULL).
	     @param physics2 [EN] Second physics object (NULL = end 2 fixed at p2).
	                    [RU] Второй физический объект (NULL = конец 2 закреплён в p2).
	     @param id2 [EN] Clip-model id on physics2.
	               [RU] Id клип-модели на physics2.
	     @param p2 [EN] Attachment point on physics2 in local space (world point
	               if physics2 is NULL).
	               [RU] Точка крепления на physics2 в локальном пространстве
	               (мировая точка, если physics2 == NULL).
	[RU] SetPosition: привязывает два конца пружины. Каждый конец задаётся
	     физическим объектом (может быть NULL для фиксированного/мирового конца),
	     id клип-модели и локальной точкой p1/p2. Мировая позиция конца равна
	     origin(id) + p * axis(id), либо просто p, если указатель physics NULL.
	====================
	*/
	void				SetPosition(	idPhysics *physics1, int id1, const idVec3 &p1,
										idPhysics *physics2, int id2, const idVec3 &p2 );

public: // common force interface
	/*
	====================
	[EN] Evaluate: computes spring forces for this frame and adds them to both
	     physics objects.
	     @param time [EN] Game time in milliseconds; unused, included for the
	                 idForce interface (spring is currently position/velocity
	                 based only).
	                 [RU] Игровое время в миллисекундах; не используется, оставлено
	                 для интерфейса idForce (пружина пока основана только на
	                 позиции/скорости).
	[RU] Evaluate: вычисляет силы пружины на этот кадр и добавляет их обоим
	     физическим объектам.
	====================
	*/
	virtual void		Evaluate( int time );

	/*
	====================
	[EN] RemovePhysics: clears physics1 and/or physics2 if they match the deleted
	     physics object.
	     @param phys [EN] Physics object being deleted.
	                 [RU] Удаляемый физический объект.
	[RU] RemovePhysics: сбрасывает physics1 и/или physics2, если они совпадают с
	     удаляемым физическим объектом.
	====================
	*/
	virtual void		RemovePhysics( const idPhysics *phys );

private:

	// spring properties
	// [EN] Stiffness when stretched (length > restLength); must be > 0 to pull.
	// [RU] Жёсткость при растяжении (length > restLength); > 0 для стягивания.
	float				Kstretch;
	// [EN] Stiffness when compressed (length < restLength); must be > 0 to push.
	// [RU] Жёсткость при сжатии (length < restLength); > 0 для расталкивания.
	float				Kcompress;
	// [EN] Velocity damping factor; 0 disables velocity queries and damping force.
	// [RU] Коэффициент демпфирования по скорости; 0 отключает опрос скоростей и силу демпфирования.
	float				damping;
	// [EN] Rest (natural) length of the spring.
	// [RU] Длина покоя (естественная длина) пружины.
	float				restLength;

	// positioning
	// [EN] First physics object (NULL means the first end is fixed in world at p1).
	// [RU] Первый физический объект (NULL — первый конец закреплён в мире в p1).
	idPhysics *			physics1;	// first physics object
	// [EN] Clip-model id of the first physics object.
	// [RU] Id клип-модели первого физического объекта.
	int					id1;		// clip model id of first physics object
	// [EN] Attachment point on the first clip model (local space, or world if physics1 NULL).
	// [RU] Точка крепления на первой клип-модели (локально, или мир, если physics1 NULL).
	idVec3				p1;			// position on clip model
	// [EN] Second physics object (NULL means the second end is fixed in world at p2).
	// [RU] Второй физический объект (NULL — второй конец закреплён в мире в p2).
	idPhysics *			physics2;	// second physics object
	// [EN] Clip-model id of the second physics object.
	// [RU] Id клип-модели второго физического объекта.
	int					id2;		// clip model id of second physics object
	// [EN] Attachment point on the second clip model (local space, or world if physics2 NULL).
	// [RU] Точка крепления на второй клип-модели (локально, или мир, если physics2 NULL).
	idVec3				p2;			// position on clip model

};

#endif /* !__FORCE_SPRING_H__ */
