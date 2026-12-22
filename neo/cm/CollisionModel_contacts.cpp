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

	Trace model vs. polygonal model collision detection.

===============================================================================
*/
/*
===============================================================================

	[RU] Обнаружение столкновений модели трассировки (trace model) с
	полигональной моделью.

===============================================================================
*/

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "CollisionModel_local.h"

/*
===============================================================================

Retrieving contacts

===============================================================================
*/
/*
===============================================================================

[RU] Получение контактных точек

===============================================================================
*/

/*
==================
idCollisionModelManagerLocal::Contacts
==================
*/
/**
 * [EN] Collects all contact points between the trace model and a collision model
 *      along a translation. This is implemented on top of Translation(): contact
 *      collection mode is enabled through static manager state so that every hit
 *      is appended to the caller's contacts array instead of only the first one.
 * [RU] Собирает все точки контакта между моделью трассировки и коллизионной
 *      моделью вдоль поступательного перемещения. Реализовано поверх Translation():
 *      через статическое состояние менеджера включается режим сбора контактов,
 *      поэтому каждое попадание добавляется в массив контактов вызывающего, а не
 *      только первое.
 * @param contacts [EN] output array receiving the collected contact descriptions; [RU] выходной массив для собранных описаний контактов.
 * @param maxContacts [EN] maximum number of entries that may be written to contacts; [RU] максимальное число записей, которое можно записать в contacts.
 * @param start [EN] start position of the trace model in world space; [RU] начальная позиция модели трассировки в мировых координатах.
 * @param dir [EN] idVec6 motion vector: SubVec3(0) is the translation direction, SubVec3(1) is reserved for rotational contacts (not implemented); [RU] вектор движения idVec6: SubVec3(0) — направление поступательного перемещения, SubVec3(1) зарезервирован под контакты при вращении (не реализовано).
 * @param depth [EN] translation distance along dir.SubVec3(0); [RU] дистанция поступательного перемещения вдоль dir.SubVec3(0).
 * @param trm [EN] trace model to move, or NULL for a point trace; [RU] перемещаемая модель трассировки или NULL для трассировки точки.
 * @param trmAxis [EN] orientation of the trace model; [RU] ориентация модели трассировки.
 * @param contentMask [EN] bit mask of contents flags the trace may collide with; [RU] битовая маска флагов содержимого, с которыми возможны столкновения.
 * @param model [EN] handle of the collision model to test against; [RU] дескриптор коллизионной модели, с которой проверяется столкновение.
 * @param origin [EN] origin (position) of the collision model in world space; [RU] начало (позиция) коллизионной модели в мировых координатах.
 * @param modelAxis [EN] orientation of the collision model; [RU] ориентация коллизионной модели.
 * @return [EN] number of contacts written to the contacts array; [RU] количество контактов, записанных в массив contacts.
 */
int idCollisionModelManagerLocal::Contacts( contactInfo_t *contacts, const int maxContacts, const idVec3 &start, const idVec6 &dir, const float depth,
								const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &origin, const idMat3 &modelAxis ) {
	trace_t results;		// [EN] temporary trace result; its contact data is ignored, contacts are gathered through manager state; [RU] временный результат трассировки; его данные о контакте не используются, контакты собираются через состояние менеджера
	idVec3 end;				// [EN] end position of the translation derived from start, dir and depth; [RU] конечная позиция перемещения, вычисленная из start, dir и depth

	// same as Translation but instead of storing the first collision we store all collisions as contacts
	// [RU] то же самое, что Translation, но вместо сохранения только первого столкновения мы сохраняем все столкновения как контакты
	// [EN] Switch the manager into contact-collection mode and publish the caller's output buffer/capacity.
	// [RU] Переводим менеджер в режим сбора контактов и публикуем выходной буфер и его ёмкость вызывающего.
	idCollisionModelManagerLocal::getContacts = true;
	idCollisionModelManagerLocal::contacts = contacts;
	idCollisionModelManagerLocal::maxContacts = maxContacts;
	idCollisionModelManagerLocal::numContacts = 0;
	// [EN] Translation part of dir (SubVec3(0)) scaled by depth gives the movement vector.
	// [RU] Поступательная часть dir (SubVec3(0)), умноженная на depth, задаёт вектор перемещения.
	end = start + dir.SubVec3(0) * depth;
	// [EN] Run the regular translation; hits are appended to contacts while getContacts is true.
	// [RU] Выполняем обычное перемещение; пока getContacts равно true, попадания добавляются в contacts.
	idCollisionModelManagerLocal::Translation( &results, start, end, trm, trmAxis, contentMask, model, origin, modelAxis );
	// [EN] Rotational part of dir (SubVec3(1)); non-zero would request rotational contacts.
	// [RU] Вращательная часть dir (SubVec3(1)); ненулевое значение запрашивало бы контакты при вращении.
	if ( dir.SubVec3(1).LengthSqr() != 0.0f ) {
		// FIXME: rotational contacts
		// [RU] TODO: контактные точки при вращении (пока не реализовано)
	}
	// [EN] Restore the default global state so normal traces store only the first collision again.
	// [RU] Восстанавливаем глобальное состояние по умолчанию, чтобы обычные трассировки снова сохраняли только первое столкновение.
	idCollisionModelManagerLocal::getContacts = false;
	idCollisionModelManagerLocal::maxContacts = 0;

	// [EN] Return how many contacts were actually collected (bounded by maxContacts in the translation code).
	// [RU] Возвращаем фактическое число собранных контактов (ограничено maxContacts в коде перемещения).
	return idCollisionModelManagerLocal::numContacts;
}
