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

#ifndef __FORCE_CONSTANT_H__
#define __FORCE_CONSTANT_H__

/*
===============================================================================

	Constant force

	[RU] Постоянная сила

===============================================================================
*/

/*
===============================================================================

	[EN] File overview: declares idForce_Constant, a force generator that applies
	one fixed world-space force vector at a specific point on a physics object
	(for example, gravity-like pull, wind, or a constant push). The force is
	re-applied every Evaluate() call until the force object is removed.

	[RU] Обзор файла: объявляет idForce_Constant — генератор силы, который
	прикладывает один фиксированный вектор силы в мировых координатах в заданной
	точке физического объекта (например, подобие гравитации, ветер или постоянный
	толчок). Сила прикладывается заново при каждом вызове Evaluate(), пока объект
	силы не будет удалён.

===============================================================================
*/

/*
===============================================================================

	[EN] idForce_Constant: constant force generator.
	     - Stores a fixed force vector, a target physics object, a clip-model id
	       (which sub-model of the physics object to push) and a local point.
	     - Evaluate() converts the local point into world space using the physics
	       object's origin and axis, then calls AddForce() on the physics object.
	     - Save/Restore persist the force vector, id and point (the physics pointer
	       is intentionally NOT saved and must be re-bound by the owner).

	[RU] idForce_Constant: генератор постоянной силы.
	     - Хранит фиксированный вектор силы, целевой физический объект, id
	       клип-модели (какую часть физического объекта толкать) и локальную точку.
	     - Evaluate() переводит локальную точку в мировые координаты через origin и
	       axis физического объекта, затем вызывает AddForce() у этого объекта.
	     - Save/Restore сохраняют вектор силы, id и точку (указатель physics
	       намеренно НЕ сохраняется и должен быть восстановлен владельцем).

===============================================================================
*/
class idForce_Constant : public idForce {

public:
	// [EN] Registers the class with the Doom 3 class system.
	// [RU] Регистрирует класс в системе классов Doom 3.
	CLASS_PROTOTYPE( idForce_Constant );

	/*
	====================
	[EN] idForce_Constant: constructor. Initializes the force to zero, no physics
	     object, clip-model id 0 and the local application point to the origin.
	[RU] idForce_Constant: конструктор. Обнуляет силу, устанавливает отсутствие
	     физического объекта, id клип-модели 0 и локальную точку приложения в
	     начало координат.
	====================
	*/
						idForce_Constant( void );

	/*
	====================
	[EN] ~idForce_Constant: destructor. No owned resources to free; idForce's
	     destructor unregisters the object from forceList.
	[RU] ~idForce_Constant: деструктор. Освобождать собственные ресурсы не нужно;
	     деструктор idForce снимает объект с учёта в forceList.
	====================
	*/
	virtual				~idForce_Constant( void );


	/*
	====================
	[EN] Save: serializes the persistent state of this force into a savegame.
	     @param savefile [EN] Save game writer supplied by the game.
	                     [RU] Объект записи сохранения, переданный игрой.
	[RU] Save: сохраняет состояние этой силы в файл сохранения.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;

	/*
	====================
	[EN] Restore: reads the state previously written by Save(). The physics
	     pointer is not restored here; the owner must call SetPhysics() again.
	     @param savefile [EN] Save game reader supplied by the game.
	                     [RU] Объект чтения сохранения, переданный игрой.
	[RU] Restore: читает состояние, записанное Save(). Указатель physics здесь не
	     восстанавливается; владелец должен снова вызвать SetPhysics().
	====================
	*/
	void				Restore( idRestoreGame *savefile );

						// constant force
	/*
	====================
	[EN] SetForce: sets the constant force vector that will be applied.
	     @param force [EN] Force vector in world space (units depend on the physics
	                  system; typically mass * acceleration scale).
	                  [RU] Вектор силы в мировых координатах (единицы зависят от
	                  физической системы; обычно масштаб масса * ускорение).
	[RU] SetForce: задаёт постоянный вектор силы, который будет прикладываться.
	====================
	*/
	void				SetForce( const idVec3 &force );

						// set force position
	/*
	====================
	[EN] SetPosition: chooses the physics object, its clip-model id and the local
	     point where the force is applied. The point is local to the clip model and
	     is transformed to world space during Evaluate().
	     @param physics [EN] Target physics object (may be NULL to disable).
	                   [RU] Целевой физический объект (может быть NULL, чтобы отключить).
	     @param id [EN] Clip-model index of the physics object to push.
	               [RU] Индекс клип-модели физического объекта, к которой прикладывается сила.
	     @param point [EN] Application point in the clip model's local space.
	                  [RU] Точка приложения в локальном пространстве клип-модели.
	[RU] SetPosition: задаёт физический объект, id его клип-модели и локальную
	     точку приложения силы. Точка локальна для клип-модели и переводится в
	     мировые координаты в Evaluate().
	====================
	*/
	void				SetPosition( idPhysics *physics, int id, const idVec3 &point );

	/*
	====================
	[EN] SetPhysics: binds this force to a physics object. Usually called after
	     Restore() because the physics pointer is not saved.
	     @param physics [EN] Physics object to which the force should be applied.
	                   [RU] Физический объект, к которому нужно прикладывать силу.
	[RU] SetPhysics: привязывает силу к физическому объекту. Обычно вызывается
	     после Restore(), так как указатель physics не сохраняется.
	====================
	*/
	void				SetPhysics( idPhysics *physics );

public: // common force interface
	/*
	====================
	[EN] Evaluate: applies the stored force at the stored point on the bound
	     physics object for the current physics frame.
	     @param time [EN] Game time in milliseconds; unused because the force is
	                 constant, but kept for the idForce interface.
	                 [RU] Игровое время в миллисекундах; не используется, так как
	                 сила постоянна, но сохранено для интерфейса idForce.
	[RU] Evaluate: прикладывает сохранённую силу в сохранённой точке привязанного
	     физического объекта для текущего физического кадра.
	====================
	*/
	virtual void		Evaluate( int time );

	/*
	====================
	[EN] RemovePhysics: detaches the force if the given physics object is the one
	     it currently references.
	     @param phys [EN] Physics object being deleted.
	                 [RU] Удаляемый физический объект.
	[RU] RemovePhysics: отвязывает силу, если указанный физический объект — тот,
	     на который она сейчас ссылается.
	====================
	*/
	virtual void		RemovePhysics( const idPhysics *phys );

private:
	// force properties
	// [EN] Constant force vector applied on every Evaluate().
	// [RU] Постоянный вектор силы, прикладываемый при каждом Evaluate().
	idVec3				force;
	// [EN] Physics object this force acts on; NULL means Evaluate() does nothing.
	// [RU] Физический объект, на который действует сила; NULL — Evaluate() ничего не делает.
	idPhysics *			physics;
	// [EN] Clip-model id passed to AddForce/GetOrigin/GetAxis (which sub-body).
	// [RU] Id клип-модели, передаваемый в AddForce/GetOrigin/GetAxis (какое под-тело).
	int					id;
	// [EN] Application point in the local space of the selected clip model.
	// [RU] Точка приложения в локальном пространстве выбранной клип-модели.
	idVec3				point;
};

#endif /* !__FORCE_CONSTANT_H__ */
