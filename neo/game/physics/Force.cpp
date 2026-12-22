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

	[EN] Implementation of the idForce base class (see Force.h for the overview).
	[RU] Реализация базового класса idForce (обзор см. в Force.h).

===============================================================================
*/

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

// [EN] Class declaration macro registering idForce as deriving from idClass.
// [RU] Макрос объявления класса, регистрирующий idForce как наследника idClass.
CLASS_DECLARATION( idClass, idForce )
END_CLASS

// [EN] Definition of the static global registry holding pointers to all live
//      force generator objects. It is shared by every idForce instance.
// [RU] Определение статического глобального реестра, хранящего указатели на все
//      живые объекты-генераторы сил. Он общий для всех экземпляров idForce.
idList<idForce*> idForce::forceList;

/*
================
idForce::idForce
================
*/
/*
====================
[EN] idForce: constructor.
	     Registers this force object in the static forceList so the physics
	     system's cleanup helpers can reach it. This does not apply any force.
[RU] idForce: конструктор.
	     Регистрирует этот объект-силу в статическом forceList, чтобы служебные
	     функции очистки физической системы могли до него добраться. Сила при этом
	     не прикладывается.
====================
*/
idForce::idForce( void ) {
	// [EN] Add this newly created force to the global registry.
	// [RU] Добавляем вновь созданную силу в глобальный реестр.
	forceList.Append( this );
}

/*
================
idForce::~idForce
================
*/
/*
====================
[EN] idForce: destructor.
	     Removes this force object from the static forceList. Does not delete
	     any physics object and does not undo forces already applied.
[RU] idForce: деструктор.
	     Удаляет этот объект-силу из статического forceList. Не удаляет
	     физические объекты и не отменяет уже приложенные силы.
====================
*/
idForce::~idForce( void ) {
	// [EN] Remove this force from the global registry.
	// [RU] Удаляем эту силу из глобального реестра.
	forceList.Remove( this );
}

/*
================
idForce::DeletePhysics
================
*/
/*
====================
[EN] DeletePhysics: iterates over every registered force and asks it to drop
	     any references to the physics object that is about to be deleted.
	     This is a static helper, usually called from physics object teardown.
	     @param phys [EN] Physics object being deleted; forces must not keep a
	                  pointer to it after this call.
	                  [RU] Удаляемый физический объект; после этого вызова силы не
	                  должны хранить указатель на него.
[RU] DeletePhysics: перебирает все зарегистрированные силы и просит каждую
	     сбросить ссылки на удаляемый физический объект. Статический помощник,
	     обычно вызывается при разрушении физического объекта.
====================
*/
void idForce::DeletePhysics( const idPhysics *phys ) {
	// [EN] Loop index over the global force registry.
	// [RU] Индекс цикла по глобальному реестру сил.
	int i;

	// [EN] Ask each force to forget the physics object being deleted.
	// [RU] Просим каждую силу забыть удаляемый физический объект.
	for ( i = 0; i < forceList.Num(); i++ ) {
		forceList[i]->RemovePhysics( phys );
	}
}

/*
================
idForce::ClearForceList
================
*/
/*
====================
[EN] ClearForceList: empties the global list of force generators. The force
	     objects themselves are not destroyed; this only drops the registry
	     entries. Useful during level/physics shutdown to avoid stale entries.
[RU] ClearForceList: очищает глобальный список генераторов сил. Сами объекты
	     сил не уничтожаются; удаляются только записи реестра. Полезно при
	     завершении уровня/физики, чтобы не оставалось устаревших записей.
====================
*/
void idForce::ClearForceList( void ) {
	// [EN] Remove all pointers from the registry (objects stay alive).
	// [RU] Удаляем все указатели из реестра (объекты остаются живыми).
	forceList.Clear();
}

/*
================
idForce::Evaluate
================
*/
/*
====================
[EN] Evaluate: base implementation of the force evaluation step. It does
	     nothing because idForce is an interface/base for concrete forces.
	     @param time [EN] Game time in milliseconds up to which the force is
	                 evaluated; unused in the base implementation.
	                 [RU] Игровое время в миллисекундах, до которого вычисляется
	                 сила; в базовой реализации не используется.
[RU] Evaluate: базовая реализация шага вычисления силы. Ничего не делает,
	     так как idForce — интерфейс/основа для конкретных сил.
====================
*/
void idForce::Evaluate( int time ) {
	// [EN] Intentionally empty: derived forces override this method.
	// [RU] Намеренно пусто: производные силы переопределяют этот метод.
}

/*
================
idForce::RemovePhysics
================
*/
/*
====================
[EN] RemovePhysics: base implementation. Does nothing because idForce itself
	     holds no pointer to a physics object; derived classes override this to
	     clear their own references.
	     @param phys [EN] Physics object being removed; unused in the base class.
	                 [RU] Удаляемый физический объект; в базовом классе не
	                 используется.
[RU] RemovePhysics: базовая реализация. Ничего не делает, поскольку сам idForce
	     не хранит указатель на физический объект; производные классы
	     переопределяют метод для очистки собственных ссылок.
====================
*/
void idForce::RemovePhysics( const idPhysics *phys ) {
	// [EN] Intentionally empty: derived forces override this method.
	// [RU] Намеренно пусто: производные силы переопределяют этот метод.
}
