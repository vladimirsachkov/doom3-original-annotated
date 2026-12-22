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

#ifndef __FORCE_H__
#define __FORCE_H__

/*
===============================================================================

	Force base class

	A force object applies a force to a physics object.

===============================================================================
*/

/*
===============================================================================

	[EN] File overview: declares idForce, the abstract base class for all force
	generators in the Doom 3 physics system. A force generator is a small object
	that is evaluated every physics frame and adds forces/torques (or modifies
	velocities) on one or more physics objects. idForce keeps a global registry
	(forceList) of every live force so physics objects can be detached cleanly.

	[RU] Обзор файла: объявляет idForce — абстрактный базовый класс для всех
	генераторов сил в физической системе Doom 3. Генератор силы — это небольшой
	объект, который вычисляется каждый физический кадр и прикладывает силы/моменты
	(или изменяет скорости) к одному или нескольким физическим объектам. idForce
	хранит глобальный реестр (forceList) всех живых сил, чтобы физические объекты
	можно было корректно отвязать.

===============================================================================
*/

// [EN] Forward declaration of the entity class; forces only need pointers to it
//      in derived classes, so a full definition is not required here.
// [RU] Предварительное объявление класса сущности; производным классам сил
//      нужны только указатели на него, поэтому полное определение здесь не нужно.
class idEntity;
// [EN] Forward declaration of the physics object interface (idPhysics).
// [RU] Предварительное объявление интерфейса физического объекта (idPhysics).
class idPhysics;

/*
===============================================================================

	[EN] idForce: base class for force generators.
	     - Inherits idClass so it participates in Doom 3's class/reflection system.
	     - Constructor/destructor automatically add/remove the object from the
	       static forceList registry.
	     - Evaluate() is called by the physics system to apply the force; the base
	       implementation does nothing and derived classes override it.
	     - RemovePhysics() lets a physics object notify all forces that it is being
	       deleted so they can drop dangling pointers.

	[RU] idForce: базовый класс генераторов сил.
	     - Наследует idClass, поэтому участвует в системе классов/рефлексии Doom 3.
	     - Конструктор/деструктор автоматически добавляют/удаляют объект из
	       статического реестра forceList.
	     - Evaluate() вызывается физической системой для применения силы; базовая
	       реализация ничего не делает, производные классы её переопределяют.
	     - RemovePhysics() позволяет физическому объекту уведомить все силы о своём
	       удалении, чтобы они сбросили висячие указатели.

===============================================================================
*/
class idForce : public idClass {

public:
	// [EN] Registers the class with the Doom 3 class system (macro is untouched).
	// [RU] Регистрирует класс в системе классов Doom 3 (макрос не изменён).
	CLASS_PROTOTYPE( idForce );

	/*
	====================
	[EN] idForce: constructor.
	     Adds this force object to the global forceList so it is known to the
	     physics teardown helpers and can be evaluated/removed collectively.
	[RU] idForce: конструктор.
	     Добавляет этот объект-силу в глобальный forceList, чтобы он был известен
	     служебным функциям очистки физики и мог обрабатываться/удаляться сообща.
	====================
	*/
						idForce( void );

	/*
	====================
	[EN] ~idForce: virtual destructor.
	     Removes this force object from the global forceList. Virtual so derived
	     forces are destroyed correctly through an idForce pointer.
	[RU] ~idForce: виртуальный деструктор.
	     Удаляет этот объект-силу из глобального forceList. Виртуальный, чтобы
	     производные силы корректно разрушались через указатель idForce.
	====================
	*/
	virtual				~idForce( void );

	/*
	====================
	[EN] DeletePhysics: static helper that tells every registered force that the
	     given physics object is going away.
	     @param phys [EN] Physics object being deleted; each force checks whether it
	                  references it and clears that reference.
	                  [RU] Удаляемый физический объект; каждая сила проверяет, ссылается
	                  ли она на него, и сбрасывает ссылку.
	[RU] DeletePhysics: статический помощник, уведомляющий все зарегистрированные
	     силы о том, что указанный физический объект удаляется.
	====================
	*/
	static void			DeletePhysics( const idPhysics *phys );

	/*
	====================
	[EN] ClearForceList: clears the global registry of force objects. It only
	     empties the list (no objects are deleted) and is used during shutdown or
	     full physics reset to avoid dangling registry entries.
	[RU] ClearForceList: очищает глобальный реестр объектов-сил. Только очищает
	     список (объекты не удаляются); используется при завершении работы или
	     полном сбросе физики, чтобы избежать висячих записей реестра.
	====================
	*/
	static void			ClearForceList( void );

public: // common force interface
						// evalulate the force up to the given time
	/*
	====================
	[EN] Evaluate: applies the force for the given time. Base implementation is
	     an empty no-op; derived classes (Constant, Drag, Spring) override it.
	     @param time [EN] Game time in milliseconds up to which the force is
	                 evaluated (passed by the physics system).
	                 [RU] Игровое время в миллисекундах, до которого вычисляется
	                 сила (передаётся физической системой).
	[RU] Evaluate: применяет силу на заданный момент времени. Базовая реализация
	     пуста; производные классы (Constant, Drag, Spring) её переопределяют.
	====================
	*/
	virtual void		Evaluate( int time );
						// removes any pointers to the physics object
	/*
	====================
	[EN] RemovePhysics: called when a physics object is deleted. Derived classes
	     clear any pointer equal to phys. Base implementation does nothing.
	     @param phys [EN] Physics object that is being removed/deleted.
	                 [RU] Физический объект, который удаляется/отсоединяется.
	[RU] RemovePhysics: вызывается при удалении физического объекта. Производные
	     классы сбрасывают любой указатель, равный phys. Базовая реализация пуста.
	====================
	*/
	virtual void		RemovePhysics( const idPhysics *phys );

private:

	// [EN] Global list of all currently existing idForce objects. The constructor
	//      appends "this" and the destructor removes it. Because the list stores
	//      raw pointers, forces must not outlive ClearForceList/reinit cycles in an
	//      uncontrolled way; the code assumes balanced construction/destruction.
	// [RU] Глобальный список всех существующих объектов idForce. Конструктор
	//      добавляет "this", деструктор удаляет. Так как список хранит «сырые»
	//      указатели, силы не должны переживать циклы ClearForceList/reinit
	//      бесконтрольно; код предполагает сбалансированное создание/уничтожение.
	static idList<idForce*> forceList;
};

#endif /* !__FORCE_H__ */
