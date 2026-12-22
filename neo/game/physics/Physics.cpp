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

	[EN] Implementation of the abstract idPhysics base class. Concrete physics
	models (static, rigid body, parametric, actor, articulated figure, etc.)
	inherit from idPhysics and implement the pure virtual interface declared in
	Physics.h. This file only contains the small default implementations that do
	not depend on a particular simulation model.

	[RU] Реализация абстрактного базового класса idPhysics. Конкретные физические
	модели (статические, твёрдое тело, параметрические, актёр, сочленённая фигура
	и т.д.) наследуют idPhysics и реализуют чисто виртуальный интерфейс из
	Physics.h. В этом файле находятся только небольшие реализации по умолчанию,
	не зависящие от конкретной модели симуляции.

===============================================================================
*/

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

// [EN] Abstract class declaration macro: idPhysics derives from idClass and is
//      never instantiated directly.
// [RU] Макрос объявления абстрактного класса: idPhysics наследует idClass и
//      никогда не создаётся напрямую.
ABSTRACT_DECLARATION( idClass, idPhysics )
END_CLASS


/*
================
idPhysics::~idPhysics
================
*/
/*
====================
[EN] idPhysics: virtual destructor. Empty because the base class owns no
	     resources; derived classes release their clip models and state.
[RU] idPhysics: виртуальный деструктор. Пуст, так как базовый класс не владеет
	     ресурсами; производные классы освобождают свои клип-модели и состояние.
====================
*/
idPhysics::~idPhysics( void ) {
	// [EN] No base-class resources to release.
	// [RU] Ресурсов базового класса для освобождения нет.
}

/*
================
idPhysics::Save
================
*/
/*
====================
[EN] Save: default savegame writer for physics state. This base implementation
	     writes nothing; derived physics classes override it to persist their
	     simulation data (origin, velocity, clip model setup, etc.).
	     @param savefile [EN] Save game writer supplied by the game.
	                     [RU] Объект записи сохранения, переданный игрой.
[RU] Save: запись состояния физики в файл сохранения по умолчанию. Базовая
	     реализация ничего не пишет; производные классы физики переопределяют
	     метод для сохранения своих данных симуляции (позиция, скорость,
	     настройка клип-модели и т.д.).
====================
*/
void idPhysics::Save( idSaveGame *savefile ) const {
	// [EN] Intentionally empty in the abstract base class.
	// [RU] Намеренно пусто в абстрактном базовом классе.
}

/*
================
idPhysics::Restore
================
*/
/*
====================
[EN] Restore: default savegame reader for physics state. This base
	     implementation reads nothing; derived physics classes override it to
	     reload the data written by their Save().
	     @param savefile [EN] Save game reader supplied by the game.
	                     [RU] Объект чтения сохранения, переданный игрой.
[RU] Restore: чтение состояния физики из файла сохранения по умолчанию. Базовая
	     реализация ничего не читает; производные классы переопределяют метод
	     для загрузки данных, записанных их Save().
====================
*/
void idPhysics::Restore( idRestoreGame *savefile ) {
	// [EN] Intentionally empty in the abstract base class.
	// [RU] Намеренно пусто в абстрактном базовом классе.
}

/*
================
idPhysics::SetClipBox
================
*/
/*
====================
[EN] SetClipBox: convenience helper that builds an axis-aligned box clip model
	     from the given bounds and hands it to SetClipModel() with the given
	     density. The new idClipModel is allocated on the heap and ownership is
	     transferred to the physics object (SetClipModel's default freeOld=true
	     replaces/deletes the previous clip model).
	     @param bounds [EN] Box extents in the physics object's local space.
	                   [RU] Габариты коробки в локальном пространстве физического объекта.
	     @param density [EN] Density used to compute mass/inertia from the box
	                    volume (interpretation depends on the concrete physics
	                    implementation).
	                    [RU] Плотность для вычисления массы/инерции по объёму
	                    коробки (интерпретация зависит от конкретной реализации физики).
[RU] SetClipBox: вспомогательный метод, создающий клип-модель
	     параллелепипеда по заданным границам и передающий её в SetClipModel() с
	     указанной плотностью. Новый idClipModel выделяется в куче, владение
	     переходит физическому объекту (freeOld=true по умолчанию в SetClipModel
	     заменяет/удаляет предыдущую клип-модель).
====================
*/
void idPhysics::SetClipBox( const idBounds &bounds, float density ) {
	// [EN] Build a trace model shaped like the bounds box, wrap it in a new clip
	//      model, and pass ownership to SetClipModel().
	// [RU] Создаём trace-модель формы коробки по bounds, оборачиваем её в новую
	//      клип-модель и передаём владение в SetClipModel().
	SetClipModel( new idClipModel( idTraceModel( bounds ) ), density );
}

/*
================
idPhysics::SnapTimeToPhysicsFrame
================
*/
/*
====================
[EN] SnapTimeToPhysicsFrame: rounds a time in milliseconds up to the next
	     multiple of the physics frame step USERCMD_MSEC (the ceiling). Exact
	     multiples are unchanged. Example: with USERCMD_MSEC = 16, t = 0 -> 0,
	     t = 1 -> 16, t = 16 -> 16, t = 17 -> 32.
	     @param t [EN] Time in milliseconds to snap.
	              [RU] Время в миллисекундах, которое нужно выровнять.
	     @return [EN] Smallest multiple of USERCMD_MSEC greater than or equal to t
	             (for non-negative t).
	             [RU] Наименьшее кратное USERCMD_MSEC, большее или равное t
	             (для неотрицательных t).
[RU] SnapTimeToPhysicsFrame: округляет время в миллисекундах вверх до
	     следующего кратного шагу физического кадра USERCMD_MSEC. Точные кратные
	     не меняются. Пример: при USERCMD_MSEC = 16, t = 0 -> 0, t = 1 -> 16,
	     t = 16 -> 16, t = 17 -> 32.
====================
*/
int idPhysics::SnapTimeToPhysicsFrame( int t ) {
	// [EN] Intermediate numerator: t shifted by step - 1 so that adding the
	//      remainder modulo the step rounds upward instead of downward.
	// [RU] Промежуточное значение: t, сдвинутое на шаг - 1, чтобы прибавление
	//      остатка по модулю шага округляло вверх, а не вниз.
	int s;
	// [EN] Compute ceiling to the physics frame grid.
	// [RU] Вычисляем округление вверх по сетке физических кадров.
	s = t + USERCMD_MSEC - 1;
	// [EN] Subtract the remainder to land on the multiple of USERCMD_MSEC.
	// [RU] Вычитаем остаток, чтобы попасть на кратное USERCMD_MSEC.
	return ( s - s % USERCMD_MSEC );
}
