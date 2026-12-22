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

#ifndef __FORCE_DRAG_H__
#define __FORCE_DRAG_H__

/*
===============================================================================

	Drag force

	[RU] Сила перетаскивания

===============================================================================
*/

/*
===============================================================================

	[EN] File overview: declares idForce_Drag, a "drag" force that pulls a chosen
	point on a physics object toward a target drag position while preserving the
	object's rotation about its center of mass. It is used for interactive
	dragging (e.g. moving objects with the cursor in the editor/game) and is
	implemented by directly setting linear and angular velocities rather than
	accumulating forces/torques.

	[RU] Обзор файла: объявляет idForce_Drag — «силу перетаскивания», которая
	тянет выбранную точку физического объекта к целевой позиции перетаскивания,
	сохраняя вращение объекта вокруг центра масс. Используется для интерактивного
	перетаскивания (например, перемещения объектов курсором в редакторе/игре) и
	реализуется прямым заданием линейной и угловой скоростей, а не накоплением
	сил/моментов.

===============================================================================
*/

/*
===============================================================================

	[EN] idForce_Drag: drag force generator.
	     - A physics object, clip-model id and local grab point p define the
	       dragged handle; dragPosition is the world-space target.
	     - damping (0..1) controls how much of the current velocity is kept versus
	       how aggressively the handle is pulled to the target.
	     - Evaluate() computes the rotation that would align the handle with the
	       target and sets angular velocity, then updates linear velocity so the
	       grabbed point moves toward the target.

	[RU] idForce_Drag: генератор силы перетаскивания.
	     - Физический объект, id клип-модели и локальная точка захвата p задают
	       перетаскиваемую «ручку»; dragPosition — целевая точка в мировых
	       координатах.
	     - damping (0..1) управляет тем, какая доля текущей скорости сохраняется,
	       а насколько сильно ручка притягивается к цели.
	     - Evaluate() вычисляет поворот, совмещающий ручку с целью, и задаёт
	       угловую скорость, затем обновляет линейную скорость так, чтобы точка
	       захвата двигалась к цели.

===============================================================================
*/
class idForce_Drag : public idForce {

public:
	// [EN] Registers the class with the Doom 3 class system.
	// [RU] Регистрирует класс в системе классов Doom 3.
	CLASS_PROTOTYPE( idForce_Drag );

	/*
	====================
	[EN] idForce_Drag: constructor. Sets default damping (0.5), no physics
	     object, clip-model id 0, local grab point and drag target at the origin.
	[RU] idForce_Drag: конструктор. Задаёт затухание по умолчанию (0.5),
	     отсутствие физического объекта, id клип-модели 0, локальную точку
	     захвата и цель перетаскивания в начале координат.
	====================
	*/
						idForce_Drag( void );

	/*
	====================
	[EN] ~idForce_Drag: destructor. No owned resources; the base destructor
	     unregisters the force from forceList.
	[RU] ~idForce_Drag: деструктор. Собственных ресурсов нет; базовый деструктор
	     снимает силу с учёта в forceList.
	====================
	*/
	virtual				~idForce_Drag( void );

						// initialize the drag force
	/*
	====================
	[EN] Init: sets the damping factor used by Evaluate().
	     @param damping [EN] Damping in the range [0, 1): 0 means the handle is
	                    snapped toward the target as fast as possible, values near
	                    1 make dragging smoother/heavier. Out-of-range values are
	                    ignored, keeping the previous damping.
	                    [RU] Затухание в диапазоне [0, 1): 0 означает максимально
	                    быстрое притягивание ручки к цели, значения близкие к 1
	                    делают перетаскивание плавнее/тяжелее. Значения вне
	                    диапазона игнорируются, сохраняется прежнее затухание.
	[RU] Init: задаёт коэффициент затухания, используемый в Evaluate().
	====================
	*/
	void				Init( float damping );

						// set physics object being dragged
	/*
	====================
	[EN] SetPhysics: binds the physics object being dragged and the local grab
	     point on it.
	     @param physics [EN] Physics object to drag.
	                   [RU] Физический объект, который перетаскивают.
	     @param id [EN] Clip-model index of the physics object.
	               [RU] Индекс клип-модели физического объекта.
	     @param p [EN] Grab point in the clip model's local space.
	              [RU] Точка захвата в локальном пространстве клип-модели.
	[RU] SetPhysics: привязывает перетаскиваемый физический объект и локальную
	     точку захвата на нём.
	====================
	*/
	void				SetPhysics( idPhysics *physics, int id, const idVec3 &p );

						// set position to drag towards
	/*
	====================
	[EN] SetDragPosition: sets the world-space target point the grabbed point
	     should be pulled toward.
	     @param pos [EN] Target position in world space.
	                [RU] Целевая позиция в мировых координатах.
	[RU] SetDragPosition: задаёт целевую точку в мировых координатах, к которой
	     должна притягиваться точка захвата.
	====================
	*/
	void				SetDragPosition( const idVec3 &pos );

						// get the position dragged towards
	/*
	====================
	[EN] GetDragPosition: returns a const reference to the current world-space
	     drag target (see dragPosition).
	     @return [EN] Reference to the drag target position.
	             [RU] Ссылка на целевую позицию перетаскивания.
	[RU] GetDragPosition: возвращает константную ссылку на текущую целевую точку
	     перетаскивания в мировых координатах (см. dragPosition).
	====================
	*/
	const idVec3 &		GetDragPosition( void ) const;

						// get the position on the dragged physics object
	/*
	====================
	[EN] GetDraggedPosition: computes the current world-space position of the
	     grabbed local point p on the bound physics object:
	       GetOrigin(id) + p * GetAxis(id).
	     Note: this dereferences physics without a NULL check.
	     @return [EN] World-space position of the dragged handle point.
	             [RU] Позиция перетаскиваемой точки захвата в мировых координатах.
	[RU] GetDraggedPosition: вычисляет текущую позицию в мировых координатах для
	     локальной точки захвата p на привязанном физическом объекте:
	       GetOrigin(id) + p * GetAxis(id).
	     Примечание: разыменовывает physics без проверки на NULL.
	====================
	*/
	const idVec3		GetDraggedPosition( void ) const;

public: // common force interface
	/*
	====================
	[EN] Evaluate: updates the bound physics object's angular and linear
	     velocities so the grabbed point is dragged toward dragPosition with the
	     configured damping.
	     @param time [EN] Game time in milliseconds; not used directly, the
	                 calculation uses fixed USERCMD_MSEC time step for velocity.
	                 [RU] Игровое время в миллисекундах; напрямую не используется,
	                 расчёт применяет фиксированный шаг USERCMD_MSEC для скорости.
	[RU] Evaluate: обновляет угловую и линейную скорости привязанного физического
	     объекта так, чтобы точка захвата тянулась к dragPosition с заданным
	     затуханием.
	====================
	*/
	virtual void		Evaluate( int time );

	/*
	====================
	[EN] RemovePhysics: clears the physics pointer if it equals the deleted
	     physics object.
	     @param phys [EN] Physics object being deleted.
	                 [RU] Удаляемый физический объект.
	[RU] RemovePhysics: сбрасывает указатель physics, если он равен удаляемому
	     физическому объекту.
	====================
	*/
	virtual void		RemovePhysics( const idPhysics *phys );

private:

	// properties
	// [EN] Damping factor in [0, 1): fraction of current velocity preserved and
	//      weight applied to the positional correction (see Evaluate).
	// [RU] Коэффициент затухания в [0, 1): доля сохраняемой текущей скорости и
	//      вес позиционной коррекции (см. Evaluate).
	float				damping;

	// positioning
	// [EN] Physics object being dragged.
	// [RU] Перетаскиваемый физический объект.
	idPhysics *			physics;		// physics object
	// [EN] Clip-model id of the physics object.
	// [RU] Id клип-модели физического объекта.
	int					id;				// clip model id of physics object
	// [EN] Grab point in the clip model's local space.
	// [RU] Точка захвата в локальном пространстве клип-модели.
	idVec3				p;				// position on clip model
	// [EN] World-space target the grabbed point is dragged toward.
	// [RU] Целевая точка в мировых координатах, к которой тянется точка захвата.
	idVec3				dragPosition;	// drag towards this position
};

#endif /* !__FORCE_DRAG_H__ */
