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
/*
===============================================================================

	[EN] File overview: translational (straight-line) collision detection
	     between a trace model (trm) and a polygonal collision model
	     ("Trace model vs. polygonal model collision detection").

	     Core terms used throughout this file:
	     - trace model (trm): a small polygonal shape (usually convex: box,
	       cylinder, capsule, bone...) from idTraceModel that is moved through
	       the world; a NULL/zero-size trm is treated as a single point.
	     - collision model: static polygonal geometry of the world (map
	       brushes / models). Here every tested face is a convex polygon
	       (cm_polygon_t) with a plane, bounds, material, contents flags and
	       a list of signed edge indices.
	     - translation: straight-line movement from start to end; fraction is
	       the position along it, 0 = start, 1 = end. tw->trace.fraction holds
	       the earliest hit found (1.0 = free path).
	     - Pluecker coordinates (idPluecker): 6 numbers describing a directed
	       3D line. The sign of the permuted inner product of two such lines
	       tells on which side of one line the other passes. It is used both
	       for the edge-vs-edge intersection equation and for fast "inside
	       polygon" tests.
	     - sidedness cache: vertices and edges of the collision model store
	       bit fields side / sideSet. Each bit caches on which side of one
	       trace-model feature a model vertex/edge lies. sideSet marks that
	       the bit is valid; checkcount + the global checkCount reset these
	       caches lazily once per query (when checkcount != checkCount).
	     - CM_CLIP_EPSILON (0.25 world units): safety gap kept between the
	       trace model and surfaces: plane/edge intersection is computed
	       against edges/planes offset by this epsilon (see
	       CM_TranslationPlaneFraction and epsPl in
	       TranslateTrmEdgeThroughPolygon). CM_BOX_EPSILON (1.0 unit): extra
	       padding for bounds and culling tests.
	     - heart planes: two helper planes through the trace start whose
	       normals are perpendicular to the trace direction (so the trace line
	       lies in both). A polygon farther from either plane than every used
	       trace-model vertex is culled in TranslateTrmThroughPolygon.
	     - internal edge: edge that can never be the first contact (e.g. a
	       hidden edge inside a flat face); skipped by the tests.
	     - getContacts: manager flag set by Contacts() to collect ALL hits
	       into an array instead of keeping only the first one; CM_AddContact
	       stores one contact and resets fraction to 1 to keep searching.
	     - quickExit: flag telling the BSP traversal (CollisionModel_trace.cpp)
	       to stop walking the tree early.
	     - contact types written to trace.c.type: CONTACT_EDGE (trm edge hits
	       model edge), CONTACT_TRMVERTEX (trm vertex hits model polygon),
	       CONTACT_MODELVERTEX (model vertex hits trm polygon),
	       CONTACT_NONE (no contact).

	     Function map:
	     - TranslateEdgeThroughEdge: solves the fraction at which a moving trm
	       edge and a static model edge cross (Pluecker linear equation).
	     - CM_AddContact: saves one contact in contact-collection mode.
	     - CM_SetVertexSidedness / CM_SetEdgeSidedness: lazy bit caches for
	       Pluecker sidedness tests.
	     - TranslateTrmEdgeThroughPolygon / TranslateTrmVertexThroughPolygon /
	       TranslatePointThroughPolygon / TranslateVertexThroughTrmPolygon:
	       per-feature crossing tests; each updates tw->trace when it finds an
	       earlier collision.
	     - TranslateTrmThroughPolygon: tests one collision-model polygon
	       against the whole moving trace model, with culling, and shrinks the
	       remaining search bounds after a hit.
	     - CM_TranslationPlaneFraction: fraction at which a moving point
	       reaches a polygon plane (with clip epsilon).
	     - SetupTrm: copies trace model geometry into the work structure.
	     - SetupTranslationHeartPlanes: builds the two culling planes.
	     - Translation: main entry point used by the collision manager.

	[RU] Обзор файла: обнаружение столкновений при поступательном
	     (прямолинейном) перемещении между моделью трассировки (trace model,
	     сокр. trm) и полигональной коллизионной моделью («Trace model vs.
	     polygonal model collision detection»).

	     Основные термины, используемые по всему файлу:
	     - модель трассировки (trm): небольшая полигональная форма (обычно
	       выпуклая: коробка, цилиндр, капсула, «кость»...) из idTraceModel,
	       которую двигают по миру; NULL или trm нулевого размера считается
	       одной точкой.
	     - коллизионная модель: статическая полигональная геометрия мира
	       (браши/модели карты). Здесь каждая проверяемая грань — выпуклый
	       полигон (cm_polygon_t) с плоскостью, габаритами, материалом, флагами
	       содержимого и списком знаковых индексов рёбер.
	     - перемещение (translation): прямолинейное движение от start к end;
	       fraction — позиция вдоль него, 0 = начало, 1 = конец.
	       tw->trace.fraction хранит самое раннее найденное попадание
	       (1.0 = путь свободен).
	     - координаты Плюккера (idPluecker): 6 чисел, задающих направленную
	       3D-прямую. Знак переставленного скалярного произведения двух таких
	       прямых показывает, по какую сторону от одной прямой проходит другая.
	       Используется и в уравнении пересечения рёбер, и в быстрых проверках
	       «точка внутри полигона».
	     - кэш сторон (sidedness): вершины и рёбра коллизионной модели хранят
	       битовые поля side / sideSet. Каждый бит кэширует, по какую сторону
	       от одного элемента модели трассировки лежит вершина/ребро модели.
	       sideSet отмечает, что бит уже вычислен; checkcount и глобальный
	       checkCount лениво сбрасывают кэш раз за запрос (когда
	       checkcount != checkCount).
	     - CM_CLIP_EPSILON (0.25 мировых юнита): защитный зазор между моделью
	       трассировки и поверхностями: пересечения плоскостей/рёбер считаются
	       по рёбрам и плоскостям, сдвинутым на этот эпсилон (см.
	       CM_TranslationPlaneFraction и epsPl в
	       TranslateTrmEdgeThroughPolygon). CM_BOX_EPSILON (1.0 юнит):
	       дополнительный запас для габаритов и отсечений.
	     - сердечные плоскости (heart planes): две вспомогательные плоскости
	       через начало трассировки, нормали которых перпендикулярны
	       направлению движения (сама линия трассировки лежит в обеих).
	       Полигон, находящийся дальше от любой из них, чем любая используемая
	       вершина модели трассировки, отсекается в TranslateTrmThroughPolygon.
	     - внутреннее ребро (internal edge): ребро, которое никогда не может
	       стать первым контактом (например, скрытое ребро внутри плоской
	       грани); проверками пропускается.
	     - getContacts: флаг менеджера, включаемый Contacts() для сбора ВСЕХ
	       попаданий в массив вместо хранения только первого; CM_AddContact
	       сохраняет один контакт и сбрасывает fraction в 1, чтобы поиск
	       продолжался.
	     - quickExit: флаг, сообщающий обходу BSP-дерева
	       (CollisionModel_trace.cpp) о необходимости досрочно остановиться.
	     - типы контактов в trace.c.type: CONTACT_EDGE (ребро trm ударилось о
	       ребро модели), CONTACT_TRMVERTEX (вершина trm попала в полигон
	       модели), CONTACT_MODELVERTEX (вершина модели попала в полигон trm),
	       CONTACT_NONE (контакта нет).

	     Карта функций:
	     - TranslateEdgeThroughEdge: находит долю, при которой движущееся
	       ребро trm пересекает неподвижное ребро модели (линейное уравнение
	       Плюккера).
	     - CM_AddContact: сохраняет один контакт в режиме сбора контактов.
	     - CM_SetVertexSidedness / CM_SetEdgeSidedness: ленивые битовые кэши
	       для проверок сторон по Плюккеру.
	     - TranslateTrmEdgeThroughPolygon / TranslateTrmVertexThroughPolygon /
	       TranslatePointThroughPolygon / TranslateVertexThroughTrmPolygon:
	       проверки пересечения отдельных элементов; каждая обновляет
	       tw->trace при находке более раннего столкновения.
	     - TranslateTrmThroughPolygon: проверяет один полигон коллизионной
	       модели против всей движущейся модели трассировки, с отсечениями,
	       и сужает оставшиеся габариты поиска после попадания.
	     - CM_TranslationPlaneFraction: доля, на которой движущаяся точка
	       достигает плоскости полигона (с учётом clip-эпсилона).
	     - SetupTrm: копирует геометрию модели трассировки в рабочую структуру.
	     - SetupTranslationHeartPlanes: строит две сердечные плоскости отсечения.
	     - Translation: основная точка входа, используемая менеджером коллизий.

===============================================================================
*/

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "CollisionModel_local.h"

/*
===============================================================================

Collision detection for translational motion

===============================================================================
*/
/*
===============================================================================

	[RU] Обнаружение столкновений при поступательном (прямолинейном)
	перемещении.

===============================================================================
*/

/*
================
idCollisionModelManagerLocal::TranslateEdgeThroughEdge

  calculates fraction of the translation completed at which the edges collide
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::TranslateEdgeThroughEdge: computes the fraction of the current translation at which a moving trace-model edge and a static collision-model edge would cross, using Pluecker coordinates. The edge direction combined with the movement direction was precomputed in trmEdge->cross; d = l2[4]*cross[0] + l2[5]*cross[1] + l2[2]*cross[2] is the coefficient of t in the Pluecker intersection equation. If d == 0 the two lines are parallel (or degenerate) and can never cross -> *fraction = 1.0f and return false. Otherwise the numerator t = -l1.PermutedInnerProduct(l2) tells the situation at the start of the move: t == 0 means the lines already cross at fraction 0; in general *fraction = t / d. The result can be negative (crossing in the past, moving away) or greater than 1 (crossing beyond the end of the move); callers filter that out.
[RU] idCollisionModelManagerLocal::TranslateEdgeThroughEdge: вычисляет долю текущего перемещения, на которой движущееся ребро модели трассировки и неподвижное ребро коллизионной модели пересеклись бы, используя координаты Плюккера. Направление ребра вместе с направлением движения заранее вычислено в trmEdge->cross; d = l2[4]*cross[0] + l2[5]*cross[1] + l2[2]*cross[2] — коэффициент при t в уравнении пересечения Плюккера. Если d == 0, прямые параллельны (или вырождены) и никогда не пересекутся -> *fraction = 1.0f и возврат false. Иначе числитель t = -l1.PermutedInnerProduct(l2) описывает ситуацию в начале движения: t == 0 означает, что прямые уже пересекаются при доле 0; в общем случае *fraction = t / d. Результат может быть отрицательным (пересечение в прошлом, движение прочь) или больше 1 (пересечение за концом перемещения); вызывающий код это отфильтровывает.
@param cross [EN] precomputed cross vector between the moving trace-model edge direction and the trace direction (trmEdge->cross), supplies the denominator coefficients; [RU] заранее вычисленный вектор произведения направления движущегося ребра trm и направления трассировки (trmEdge->cross), задаёт коэффициенты знаменателя.
@param l1 [EN] Pluecker coordinates of the moving trace-model edge line (trmEdge->pl); [RU] координаты Плюккера прямой движущегося ребра модели трассировки (trmEdge->pl).
@param l2 [EN] Pluecker coordinates of the static collision-model edge line (cached polygon edge or its epsilon-expanded copy epsPl); [RU] координаты Плюккера прямой неподвижного ребра коллизионной модели (закэшированное ребро полигона или его копия epsPl, расширенная на эпсилон).
@param fraction [EN] output fraction of the translation at which the lines cross (0 if already crossing at start; 1 if parallel / no collision; otherwise t/d, may be outside 0..1); [RU] выходная доля перемещения, на которой прямые пересекаются (0, если уже пересекаются в начале; 1 при параллельности / отсутствии столкновения; иначе t/d, может быть вне 0..1).
@return [EN] int used as a boolean: 1 (true) if the lines are not parallel and *fraction was calculated, 0 (false) if d == 0 and no collision can ever happen; [RU] int, используемый как логическое значение: 1 (true), если прямые не параллельны и *fraction вычислена; 0 (false), если d == 0 и столкновения никогда не будет.
===================
*/
ID_INLINE int idCollisionModelManagerLocal::TranslateEdgeThroughEdge( idVec3 &cross, idPluecker &l1, idPluecker &l2, float *fraction ) {

	// [EN] d = denominator of the Pluecker intersection equation (from l2 and cross; zero means the edges never meet during this move); t = numerator = negated permuted inner product of l1 and l2 (zero means the lines already cross at the start of the move).
	// [RU] d — знаменатель уравнения пересечения Плюккера (из l2 и cross; ноль означает, что рёбра никогда не встретятся за это перемещение); t — числитель, отрицательное переставленное скалярное произведение l1 и l2 (ноль означает, что прямые уже пересекаются в начале движения).
	float d, t;

	/*
	[EN] The large comment block starting here is the original author's handwritten derivation of the Pluecker intersection equation solved for t. It is dead commented-out text (never compiled) kept as explanation; it derives v[0..5] and t from a, b, dir and l2. It also contains the original joking line "MrE pats Pluecker on the head.. good monkey" - an author's note, not code.
	[RU] Большой блок комментария, начинающийся здесь, — оригинальная рукописная выкладка автора уравнения пересечения Плюккера относительно t. Это мёртвый закомментированный текст (не компилируется), оставленный как пояснение; в нём выводятся v[0..5] и t из a, b, dir и l2. Внутри есть оригинальная шутливая строка "MrE pats Pluecker on the head.. good monkey" — заметка автора, а не код.
	*/
	/*

	a = start of line
	b = end of line
	dir = movement direction
	l1 = pluecker coordinate for line
	l2 = pluecker coordinate for edge we might collide with
	a+dir = start of line after movement
	b+dir = end of line after movement
	t = scale factor
	solve pluecker inner product for t of line (a+t*dir : b+t*dir) and line l2

	v[0] = (a[0]+t*dir[0]) * (b[1]+t*dir[1]) - (b[0]+t*dir[0]) * (a[1]+t*dir[1]);
	v[1] = (a[0]+t*dir[0]) * (b[2]+t*dir[2]) - (b[0]+t*dir[0]) * (a[2]+t*dir[2]);
	v[2] = (a[0]+t*dir[0]) - (b[0]+t*dir[0]);
	v[3] = (a[1]+t*dir[1]) * (b[2]+t*dir[2]) - (b[1]+t*dir[1]) * (a[2]+t*dir[2]);
	v[4] = (a[2]+t*dir[2]) - (b[2]+t*dir[2]);
	v[5] = (b[1]+t*dir[1]) - (a[1]+t*dir[1]);

	l2[0] * v[4] + l2[1] * v[5] + l2[2] * v[3] + l2[4] * v[0] + l2[5] * v[1] + l2[3] * v[2] = 0;

	solve t

	v[0] = (a[0]+t*dir[0]) * (b[1]+t*dir[1]) - (b[0]+t*dir[0]) * (a[1]+t*dir[1]);
	v[0] = (a[0]*b[1]) + a[0]*t*dir[1] + b[1]*t*dir[0] + (t*t*dir[0]*dir[1]) -
			((b[0]*a[1]) + b[0]*t*dir[1] + a[1]*t*dir[0] + (t*t*dir[0]*dir[1]));
	v[0] = a[0]*b[1] + a[0]*t*dir[1] + b[1]*t*dir[0] - b[0]*a[1] - b[0]*t*dir[1] - a[1]*t*dir[0];

	v[1] = (a[0]+t*dir[0]) * (b[2]+t*dir[2]) - (b[0]+t*dir[0]) * (a[2]+t*dir[2]);
	v[1] = (a[0]*b[2]) + a[0]*t*dir[2] + b[2]*t*dir[0] + (t*t*dir[0]*dir[2]) -
			((b[0]*a[2]) + b[0]*t*dir[2] + a[2]*t*dir[0] + (t*t*dir[0]*dir[2]));
	v[1] = a[0]*b[2] + a[0]*t*dir[2] + b[2]*t*dir[0] - b[0]*a[2] - b[0]*t*dir[2] - a[2]*t*dir[0];

	v[2] = (a[0]+t*dir[0]) - (b[0]+t*dir[0]);
	v[2] = a[0] - b[0];

	v[3] = (a[1]+t*dir[1]) * (b[2]+t*dir[2]) - (b[1]+t*dir[1]) * (a[2]+t*dir[2]);
	v[3] = (a[1]*b[2]) + a[1]*t*dir[2] + b[2]*t*dir[1] + (t*t*dir[1]*dir[2]) -
			((b[1]*a[2]) + b[1]*t*dir[2] + a[2]*t*dir[1] + (t*t*dir[1]*dir[2]));
	v[3] = a[1]*b[2] + a[1]*t*dir[2] + b[2]*t*dir[1] - b[1]*a[2] - b[1]*t*dir[2] - a[2]*t*dir[1];

	v[4] = (a[2]+t*dir[2]) - (b[2]+t*dir[2]);
	v[4] = a[2] - b[2];

	v[5] = (b[1]+t*dir[1]) - (a[1]+t*dir[1]);
	v[5] = b[1] - a[1];


	v[0] = a[0]*b[1] + a[0]*t*dir[1] + b[1]*t*dir[0] - b[0]*a[1] - b[0]*t*dir[1] - a[1]*t*dir[0];
	v[1] = a[0]*b[2] + a[0]*t*dir[2] + b[2]*t*dir[0] - b[0]*a[2] - b[0]*t*dir[2] - a[2]*t*dir[0];
	v[2] = a[0] - b[0];
	v[3] = a[1]*b[2] + a[1]*t*dir[2] + b[2]*t*dir[1] - b[1]*a[2] - b[1]*t*dir[2] - a[2]*t*dir[1];
	v[4] = a[2] - b[2];
	v[5] = b[1] - a[1];

	v[0] = (a[0]*dir[1] + b[1]*dir[0] - b[0]*dir[1] - a[1]*dir[0]) * t + a[0]*b[1] - b[0]*a[1];
	v[1] = (a[0]*dir[2] + b[2]*dir[0] - b[0]*dir[2] - a[2]*dir[0]) * t + a[0]*b[2] - b[0]*a[2];
	v[2] = a[0] - b[0];
	v[3] = (a[1]*dir[2] + b[2]*dir[1] - b[1]*dir[2] - a[2]*dir[1]) * t + a[1]*b[2] - b[1]*a[2];
	v[4] = a[2] - b[2];
	v[5] = b[1] - a[1];

	l2[4] * (a[0]*dir[1] + b[1]*dir[0] - b[0]*dir[1] - a[1]*dir[0]) * t + l2[4] * (a[0]*b[1] - b[0]*a[1])
		+ l2[5] * (a[0]*dir[2] + b[2]*dir[0] - b[0]*dir[2] - a[2]*dir[0]) * t + l2[5] * (a[0]*b[2] - b[0]*a[2])
		+ l2[3] * (a[0] - b[0])
		+ l2[2] * (a[1]*dir[2] + b[2]*dir[1] - b[1]*dir[2] - a[2]*dir[1]) * t + l2[2] * (a[1]*b[2] - b[1]*a[2])
		+ l2[0] * (a[2] - b[2])
		+ l2[1] * (b[1] - a[1]) = 0

	t = (- l2[4] * (a[0]*b[1] - b[0]*a[1]) -
			l2[5] * (a[0]*b[2] - b[0]*a[2]) -
			l2[3] * (a[0] - b[0]) -
			l2[2] * (a[1]*b[2] - b[1]*a[2]) -
			l2[0] * (a[2] - b[2]) -
			l2[1] * (b[1] - a[1])) /
				(l2[4] * (a[0]*dir[1] + b[1]*dir[0] - b[0]*dir[1] - a[1]*dir[0]) +
				l2[5] * (a[0]*dir[2] + b[2]*dir[0] - b[0]*dir[2] - a[2]*dir[0]) +
				l2[2] * (a[1]*dir[2] + b[2]*dir[1] - b[1]*dir[2] - a[2]*dir[1]));

	d = l2[4] * (a[0]*dir[1] + b[1]*dir[0] - b[0]*dir[1] - a[1]*dir[0]) +
		l2[5] * (a[0]*dir[2] + b[2]*dir[0] - b[0]*dir[2] - a[2]*dir[0]) +
		l2[2] * (a[1]*dir[2] + b[2]*dir[1] - b[1]*dir[2] - a[2]*dir[1]);

	t = - ( l2[4] * (a[0]*b[1] - b[0]*a[1]) +
			l2[5] * (a[0]*b[2] - b[0]*a[2]) +
			l2[3] * (a[0] - b[0]) +
			l2[2] * (a[1]*b[2] - b[1]*a[2]) +
			l2[0] * (a[2] - b[2]) +
			l2[1] * (b[1] - a[1]));
	t /= d;

	MrE pats Pluecker on the head.. good monkey

	edgeDir = a - b;
	d = l2[4] * (edgeDir[0]*dir[1] - edgeDir[1]*dir[0]) +
		l2[5] * (edgeDir[0]*dir[2] - edgeDir[2]*dir[0]) +
		l2[2] * (edgeDir[1]*dir[2] - edgeDir[2]*dir[1]);
	*/

	d = l2[4] * cross[0] + l2[5] * cross[1] + l2[2] * cross[2];

	if ( d == 0.0f ) {
		*fraction = 1.0f;
		// no collision ever
		// [RU] столкновения никогда не будет (прямые параллельны / вырождены).
		return false;
	}

	t = -l1.PermutedInnerProduct( l2 );
	// if the lines cross each other to begin with
		// [RU] если прямые пересекаются уже в самом начале движения.
	if ( t == 0.0f ) {
		*fraction = 0.0f;
		return true;
	}
	// fraction of movement at the time the lines cross each other
	// [RU] доля перемещения в момент, когда прямые пересекаются.
	*fraction = t / d;
	return true;
}

/*
================
CM_AddContact
================
*/
/*
===================
[EN] CM_AddContact: contact-collection helper used only when tw->getContacts is true (Contacts() sets the manager into that mode). It copies the current contact tw->trace.c into tw->contacts[tw->numContacts], increments numContacts, and resets tw->trace.fraction to 1.0f so the traversal keeps searching for further contacts instead of stopping at the earliest hit. If the array is already full (numContacts >= maxContacts) it just returns and silently drops the extra contact; it does not reset fraction in that case.
[RU] CM_AddContact: вспомогательная функция сбора контактов, используется только при tw->getContacts == true (Contacts() переводит менеджер в этот режим). Она копирует текущий контакт tw->trace.c в tw->contacts[tw->numContacts], увеличивает numContacts и сбрасывает tw->trace.fraction в 1.0f, чтобы обход продолжал искать остальные контакты, а не останавливался на самом раннем. Если массив уже заполнен (numContacts >= maxContacts), функция просто выходит, молча отбрасывая лишний контакт; fraction в этом случае не сбрасывается.
@param tw [EN] collision work structure holding the caller's contact array (contacts/maxContacts), the count numContacts and the current partial trace; [RU] рабочая структура, хранящая массив контактов вызывающего кода (contacts/maxContacts), счётчик numContacts и текущую частичную трассировку.
@return [EN] nothing; [RU] ничего.
===================
*/
ID_INLINE void CM_AddContact( cm_traceWork_t *tw ) {

	if ( tw->numContacts >= tw->maxContacts ) {
		return;
	}
	// copy contact information from trace_t
	// [RU] копируем информацию о контакте из trace_t.
	tw->contacts[tw->numContacts] = tw->trace.c;
	tw->numContacts++;
	// set fraction back to 1 to find all other contacts
	// [RU] сбрасываем fraction обратно в 1, чтобы найти все остальные контакты.
	tw->trace.fraction = 1.0f;
}

/*
================
CM_SetVertexSidedness

  stores for the given model vertex at which side of one of the trm edges it passes
================
*/
/*
===================
[EN] CM_SetVertexSidedness: lazily computes and caches one bit for collision-model vertex v: on which side of the trace-model edge (Pluecker line epl) the vertex's movement line vpl passes. The sign of the permuted inner product is extracted with FLOATSIGNBITSET(fl) (the float sign bit; a +0.0 result counts as side 0) and stored at bit position bitNum of v->side; bit bitNum of v->sideSet marks the cache as valid. If the bit is already set nothing is recomputed. bitNum is the trace-model edge number (edge->bitNum), so each model vertex remembers its side relative to every used trace-model edge for the rest of the current query.
[RU] CM_SetVertexSidedness: лениво вычисляет и кэширует один бит для вершины коллизионной модели v: по какую сторону от ребра модели трассировки (прямая Плюккера epl) проходит линия движения вершины vpl. Знак переставленного скалярного произведения извлекается через FLOATSIGNBITSET(fl) (знаковый бит float; результат +0.0 считается стороной 0) и записывается в позицию bitNum поля v->side; бит bitNum в v->sideSet помечает кэш как действительный. Если бит уже установлен, пересчёта нет. bitNum — номер ребра модели трассировки (edge->bitNum), поэтому каждая вершина модели помнит свою сторону относительно каждого используемого ребра trm до конца текущего запроса.
@param v [EN] collision-model vertex whose side/sideSet cache bit is updated; [RU] вершина коллизионной модели, у которой обновляется бит кэша side/sideSet.
@param vpl [EN] Pluecker coordinates of the model vertex's movement line (tw->polygonVertexPlueckerCache[i], built with FromRay(v->p, -tw->dir)); [RU] координаты Плюккера линии движения вершины модели (tw->polygonVertexPlueckerCache[i], построены через FromRay(v->p, -tw->dir)).
@param epl [EN] Pluecker coordinates of the trace-model edge (trmEdge->pl); [RU] координаты Плюккера ребра модели трассировки (trmEdge->pl).
@param bitNum [EN] bit position in v->side/v->sideSet (the trace-model edge's bitNum); [RU] позиция бита в v->side/v->sideSet (номер бита ребра модели трассировки).
@return [EN] nothing; [RU] ничего.
===================
*/
ID_INLINE void CM_SetVertexSidedness( cm_vertex_t *v, const idPluecker &vpl, const idPluecker &epl, const int bitNum ) {
	if ( !(v->sideSet & (1<<bitNum)) ) {
		// [EN] fl = permuted inner product of the vertex movement line and the trm edge line; only its sign bit is used.
		// [RU] fl — переставленное скалярное произведение линии движения вершины и линии ребра trm; используется только его знаковый бит.
		float fl;
		fl = vpl.PermutedInnerProduct( epl );
		v->side = (v->side & ~(1<<bitNum)) | (FLOATSIGNBITSET(fl) << bitNum);
		v->sideSet |= (1 << bitNum);
	}
}

/*
================
CM_SetEdgeSidedness

  stores for the given model edge at which side one of the trm vertices
================
*/
/*
===================
[EN] CM_SetEdgeSidedness: lazily computes and caches one bit for collision-model edge `edge`: on which side of this edge's line (Pluecker epl) the trace-model vertex's movement line (Pluecker vpl) passes. Same trick as CM_SetVertexSidedness: fl = vpl.PermutedInnerProduct(epl), FLOATSIGNBITSET(fl) is stored at bit position bitNum of edge->side and bit bitNum of edge->sideSet marks it valid. bitNum is the trace-model vertex number, so an edge caches one side bit per trace-model vertex (bits 0..numVerts-1).
[RU] CM_SetEdgeSidedness: лениво вычисляет и кэширует один бит для ребра коллизионной модели `edge`: по какую сторону от прямой этого ребра (Плюккер epl) проходит линия движения вершины модели трассировки (Плюккер vpl). Тот же приём, что и в CM_SetVertexSidedness: fl = vpl.PermutedInnerProduct(epl), FLOATSIGNBITSET(fl) записывается в позицию bitNum поля edge->side, а бит bitNum в edge->sideSet помечает его действительным. bitNum — номер вершины модели трассировки, поэтому ребро кэширует один бит стороны на каждую вершину trm (биты 0..numVerts-1).
@param edge [EN] collision-model edge whose side/sideSet cache bit is updated; [RU] ребро коллизионной модели, у которого обновляется бит кэша side/sideSet.
@param vpl [EN] Pluecker coordinates of the trace-model vertex's movement line (tw->vertices[vertexNum].pl); [RU] координаты Плюккера линии движения вершины модели трассировки (tw->vertices[vertexNum].pl).
@param epl [EN] Pluecker coordinates of the collision-model edge (tw->polygonEdgePlueckerCache[i]); [RU] координаты Плюккера ребра коллизионной модели (tw->polygonEdgePlueckerCache[i]).
@param bitNum [EN] bit position in edge->side/edge->sideSet (the trace-model vertex number); [RU] позиция бита в edge->side/edge->sideSet (номер вершины модели трассировки).
@return [EN] nothing; [RU] ничего.
===================
*/
ID_INLINE void CM_SetEdgeSidedness( cm_edge_t *edge, const idPluecker &vpl, const idPluecker &epl, const int bitNum ) {
	if ( !(edge->sideSet & (1<<bitNum)) ) {
		// [EN] fl = permuted inner product of the trace-model vertex movement line and this edge's line; only its sign bit is stored.
		// [RU] fl — переставленное скалярное произведение линии движения вершины trm и прямой этого ребра; сохраняется только его знаковый бит.
		float fl;
		fl = vpl.PermutedInnerProduct( epl );
		edge->side = (edge->side & ~(1<<bitNum)) | (FLOATSIGNBITSET(fl) << bitNum);
		edge->sideSet |= (1 << bitNum);
	}
}

/*
================
idCollisionModelManagerLocal::TranslateTrmEdgeThroughPolygon
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::TranslateTrmEdgeThroughPolygon: tests one moving trace-model edge (trmEdge) against every edge of collision-model polygon `poly` during the current translation and, if a nearer contact is found, updates tw->trace (type CONTACT_EDGE) with the contact plane, point, contents/material and feature indices. For each polygon edge: skip if already checked this query or if it is internal; first check that the two endpoints of trmEdge pass on different sides of the polygon edge line (sidedness cache in edge->side for trm vertices), then that the two endpoints of the polygon edge pass on different sides of the trmEdge line (sidedness cache in model vertices). If both segments straddle each other's supporting lines, solve the crossing fraction f1 against the exact polygon edge and f2 against the polygon edge shifted outward along edge->normal by CM_CLIP_EPSILON; reject if the exact crossing is behind the start (f1 < 0), beyond the movement (f2 > 1) or occurs earlier than the expanded one (f1 < f2). The contact is reported at f2 (clamped to 0 if negative), which keeps the trace model at least the clip epsilon away from the surface. In contact-collection mode the found contact is stored with CM_AddContact.
[RU] idCollisionModelManagerLocal::TranslateTrmEdgeThroughPolygon: проверяет одно движущееся ребро модели трассировки (trmEdge) против каждого ребра полигона коллизионной модели `poly` за текущее перемещение и, если найдено более близкое столкновение, обновляет tw->trace (тип CONTACT_EDGE): плоскость контакта, точку, содержимое/материал и номера элементов. Для каждого ребра полигона: пропустить, если оно уже проверялось в этом запросе или является внутренним; сначала проверить, что концы trmEdge проходят по разные стороны от прямой ребра полигона (кэш сторон в edge->side для вершин trm), затем — что концы ребра полигона проходят по разные стороны от прямой trmEdge (кэш сторон в вершинах модели). Если оба отрезка пересекают опорные прямые друг друга, вычисляется доля пересечения f1 с точным ребром полигона и f2 с ребром, сдвинутым наружу вдоль edge->normal на CM_CLIP_EPSILON; отбрасываем, если точное пересечение позади старта (f1 < 0), за концом перемещения (f2 > 1) или происходит раньше расширенного (f1 < f2). Контакт сообщается на доле f2 (прижатой к 0, если отрицательна), что удерживает модель трассировки на расстоянии не менее clip-эпсилона от поверхности. В режиме сбора контактов найденный контакт сохраняется через CM_AddContact.
@param tw [EN] collision work structure with trace model candidates, caches and current best trace; updated in place; [RU] рабочая структура с кандидатами модели трассировки, кэшами и текущим лучшим результатом; обновляется на месте.
@param poly [EN] collision-model polygon whose edges are tested; [RU] полигон коллизионной модели, чьи рёбра проверяются.
@param trmEdge [EN] moving trace-model edge being tested; its vertexNum/pl/cross/bitNum describe the edge; [RU] движущееся ребро модели трассировки; его vertexNum/pl/cross/bitNum описывают ребро.
@return [EN] nothing (updates tw->trace and possibly adds a contact); [RU] ничего (обновляет tw->trace и, возможно, добавляет контакт).
===================
*/
void idCollisionModelManagerLocal::TranslateTrmEdgeThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmEdge_t *trmEdge ) {
	// [EN] i = polygon edge loop index (also index into the polygon edge/vertex Pluecker caches); edgeNum = signed collision-model edge index (its sign encodes edge direction); f1 = crossing fraction with the exact polygon edge (rejection filter); f2 = crossing fraction with the clip-epsilon expanded polygon edge (stored result); dist = scratch signed distance (plane offset and later the trm edge plane offset for the contact point); d1, d2 = signed distances of the polygon edge endpoints to that scratch plane; start, end = polygon edge endpoints in model space; normal = scratch plane normal used to intersect the polygon edge and find the contact point; edge = pointer to the collision-model edge; v1, v2 = collision-model vertices at the polygon edge endpoints (their side cache is updated); pl = pointer to the cached Pluecker coordinates of the current polygon edge; epsPl = Pluecker coordinates of the polygon edge shifted outward along edge->normal by CM_CLIP_EPSILON.
	// [RU] i — индекс ребра полигона (он же индекс в кэшах Плюккера рёбер/вершин полигона); edgeNum — знаковый индекс ребра коллизионной модели (знак кодирует направление); f1 — доля пересечения с точным ребром полигона (фильтр отбраковки); f2 — доля пересечения с ребром, расширенным на clip-эпсилон (сохраняемый результат); dist — временное знаковое расстояние (смещение плоскости и затем смещение плоскости ребра trm для точки контакта); d1, d2 — знаковые расстояния концов ребра полигона до этой временной плоскости; start, end — концы ребра полигона в пространстве модели; normal — временная нормаль плоскости для пересечения ребра полигона и поиска точки контакта; edge — указатель на ребро коллизионной модели; v1, v2 — вершины коллизионной модели на концах ребра полигона (обновляется их кэш сторон); pl — указатель на закэшированные координаты Плюккера текущего ребра полигона; epsPl — координаты Плюккера ребра полигона, сдвинутого наружу вдоль edge->normal на CM_CLIP_EPSILON.
	int i, edgeNum;
	float f1, f2, dist, d1, d2;
	idVec3 start, end, normal;
	cm_edge_t *edge;
	cm_vertex_t *v1, *v2;
	idPluecker *pl, epsPl;

	// check edges for a collision
		// [RU] проверяем рёбра на столкновение.
	for ( i = 0; i < poly->numEdges; i++) {
		edgeNum = poly->edges[i];
		edge = tw->model->edges + abs(edgeNum);
		// if this edge is already checked
		// [RU] если это ребро уже проверялось в текущем запросе — пропускаем.
		if ( edge->checkcount == idCollisionModelManagerLocal::checkCount ) {
			continue;
		}
		// can never collide with internal edges
		// [RU] с внутренними рёбрами столкновение невозможно никогда.
		if ( edge->internal ) {
			continue;
		}
		pl = &tw->polygonEdgePlueckerCache[i];
		// get the sides at which the trm edge vertices pass the polygon edge
		// [RU] получаем стороны, с которых вершины ребра trm проходят мимо ребра полигона.
		CM_SetEdgeSidedness( edge, *pl, tw->vertices[trmEdge->vertexNum[0]].pl, trmEdge->vertexNum[0] );
		CM_SetEdgeSidedness( edge, *pl, tw->vertices[trmEdge->vertexNum[1]].pl, trmEdge->vertexNum[1] );
		// if the trm edge start and end vertex do not pass the polygon edge at different sides
		// [RU] если начало и конец ребра trm проходят мимо ребра полигона не с разных сторон — пропускаем.
		// [EN] (edge->side >> vertexNum[a]) extracts the cached side bit of each trm vertex; the XOR & 1 is 1 only when the two endpoints lie on opposite sides of the polygon edge line, i.e. the moving trm edge actually crosses that line.
		// [RU] (edge->side >> vertexNum[a]) извлекает закэшированный бит стороны каждой вершины trm; XOR & 1 равен 1, только когда концы лежат по разные стороны от прямой ребра полигона, то есть движущееся ребро trm действительно её пересекает.
		if ( !(((edge->side >> trmEdge->vertexNum[0]) ^ (edge->side >> trmEdge->vertexNum[1])) & 1) ) {
			continue;
		}
		// get the sides at which the polygon edge vertices pass the trm edge
		// [RU] получаем стороны, с которых вершины ребра полигона проходят мимо ребра trm.
		// [EN] The sign of edgeNum selects the edge orientation: for a positive edgeNum vertexNum[0] is the start (v1) and vertexNum[1] the end (v2); for a negative edgeNum the two endpoints are swapped.
		// [RU] Знак edgeNum задаёт ориентацию ребра: при положительном edgeNum vertexNum[0] — начало (v1), а vertexNum[1] — конец (v2); при отрицательном edgeNum концы меняются местами.
		v1 = tw->model->vertices + edge->vertexNum[INTSIGNBITSET(edgeNum)];
		CM_SetVertexSidedness( v1, tw->polygonVertexPlueckerCache[i], trmEdge->pl, trmEdge->bitNum );
		v2 = tw->model->vertices + edge->vertexNum[INTSIGNBITNOTSET(edgeNum)];
		CM_SetVertexSidedness( v2, tw->polygonVertexPlueckerCache[i+1], trmEdge->pl, trmEdge->bitNum );
		// if the polygon edge start and end vertex do not pass the trm edge at different sides
		// [RU] если начало и конец ребра полигона проходят мимо ребра trm не с разных сторон — пропускаем.
		if ( !((v1->side ^ v2->side) & (1<<trmEdge->bitNum)) ) {
			continue;
		}
		// if there is no possible collision between the trm edge and the polygon edge
		// [RU] если между ребром trm и ребром полигона столкновение невозможно — пропускаем.
		if ( !idCollisionModelManagerLocal::TranslateEdgeThroughEdge( trmEdge->cross, trmEdge->pl, *pl, &f1 ) ) {
			continue;
		}
		// if moving away from edge
		// [RU] если движение идёт от ребра (пересечение в прошлом) — пропускаем.
		if ( f1 < 0.0f ) {
			continue;
		}

		// pluecker coordinate for epsilon expanded edge
		// [RU] координаты Плюккера для ребра, расширенного на эпсилон.
		epsPl.FromLine( tw->model->vertices[edge->vertexNum[0]].p + edge->normal * CM_CLIP_EPSILON,
						tw->model->vertices[edge->vertexNum[1]].p + edge->normal * CM_CLIP_EPSILON );
		// calculate collision fraction with epsilon expanded edge
		// [RU] вычисляем долю столкновения с ребром, расширенным на эпсилон.
		if ( !idCollisionModelManagerLocal::TranslateEdgeThroughEdge( trmEdge->cross, trmEdge->pl, epsPl, &f2 ) ) {
			continue;
		}
		// if no collision with epsilon edge or moving away from edge
		// [RU] если столкновения с расширенным ребром нет (f2 > 1 — за концом движения) или точное ребро пересекается раньше расширенного (f1 < f2) — пропускаем.
		if ( f2 > 1.0f || f1 < f2 ) {
			continue;
		}

		// [EN] A negative f2 means the trm edge is already within the clip epsilon of the polygon edge at the start of the move, so the contact is reported at fraction 0.
		// [RU] Отрицательное f2 означает, что ребро trm уже находится в пределах clip-эпсилона от ребра полигона в начале движения, поэтому контакт сообщается при fraction 0.
		if ( f2 < 0.0f ) {
			f2 = 0.0f;
		}

		if ( f2 < tw->trace.fraction ) {
			tw->trace.fraction = f2;
			// create plane with normal vector orthogonal to both the polygon edge and the trm edge
			// [RU] создаём плоскость с нормалью, ортогональной одновременно ребру полигона и ребру trm.
			start = tw->model->vertices[edge->vertexNum[0]].p;
			end = tw->model->vertices[edge->vertexNum[1]].p;
			tw->trace.c.normal = ( end - start ).Cross( trmEdge->end - trmEdge->start );
			// FIXME: do this normalize when we know the first collision
			// [RU] FIXME оригинала: нормализовать вектор здесь стоит только тогда, когда уже известно, что это первое столкновение (иначе лишняя работа на каждом кандидате).
			tw->trace.c.normal.Normalize();
			tw->trace.c.dist = tw->trace.c.normal * start;
			// make sure the collision plane faces the trace model
			// [RU] убеждаемся, что плоскость столкновения обращена к модели трассировки (начало движения находится спереди от плоскости).
			if ( tw->trace.c.normal * trmEdge->start - tw->trace.c.dist < 0.0f ) {
				tw->trace.c.normal = -tw->trace.c.normal;
				tw->trace.c.dist = -tw->trace.c.dist;
			}
			tw->trace.c.contents = poly->contents;
			tw->trace.c.material = poly->material;
			tw->trace.c.type = CONTACT_EDGE;
			tw->trace.c.modelFeature = edgeNum;
			tw->trace.c.trmFeature = trmEdge - tw->edges;
			// calculate collision point
			// [RU] вычисляем точку столкновения.
			// [EN] normal is rebuilt from the permuted cross vector: (cross[2], -cross[1], cross[0]) is perpendicular to the trm edge, so the polygon edge is intersected with this normal's plane through trmEdge->start (dist = normal * trmEdge->start). d1/d2 are the signed distances of the polygon edge endpoints; f1 = d1/(d1-d2) is where the polygon edge crosses that plane.
			// [RU] normal собирается из переставленного вектора cross: (cross[2], -cross[1], cross[0]) перпендикулярна ребру trm, поэтому ребро полигона пересекается с плоскостью этой нормали через trmEdge->start (dist = normal * trmEdge->start). d1/d2 — знаковые расстояния концов ребра полигона; f1 = d1/(d1-d2) — где ребро полигона пересекает эту плоскость.
			normal[0] = trmEdge->cross[2];
			normal[1] = -trmEdge->cross[1];
			normal[2] = trmEdge->cross[0];
			dist = normal * trmEdge->start;
			d1 = normal * start - dist;
			d2 = normal * end - dist;
			f1 = d1 / ( d1 - d2 );
			//assert( f1 >= 0.0f && f1 <= 1.0f );
			// [RU] закомментированная в оригинале проверка, что точка пересечения лежит внутри ребра полигона.
			tw->trace.c.point = start + f1 * ( end - start );
			// if retrieving contacts
			// [RU] если включён сбор контактов.
			if ( tw->getContacts ) {
				CM_AddContact( tw );
			}
		}
	}
}

/*
================
CM_TranslationPlaneFraction
================
*/

/*
===================
[EN] CM_TranslationPlaneFraction: returns the fraction (0..1) along the movement segment start..end at which a moving point reaches the polygon plane while keeping CM_CLIP_EPSILON (0.25 world units) distance from it: result = (d1 - CM_CLIP_EPSILON) / (d1 - d2), where d1 = plane.Distance(start) and d2 = plane.Distance(end). Returns 1.0f when the plane cannot be reached during this move: the end point is still at least CM_CLIP_EPSILON in front of the plane (d2 - epsilon >= 0), the start point is already behind/on the plane (d1 <= 0), or the motion does not approach the plane (d1 - d2 <= 0). Two versions exist: the original reference implementation inside "#if 0" (explicit float comparisons, not compiled) and the active "#else" implementation which uses float sign-bit macros for speed. Subtle original differences: for an exactly zero start distance +0.0f the active FLOATSIGNBITSET(d1) sees no sign bit and continues, while the dead version's d1 <= 0.0f returned 1.0f; the active check FLOATSIGNBITNOTSET(d2eps) returns 1.0f also when d2eps == +0.0f (end exactly CM_CLIP_EPSILON in front). The active version also overwrites d2 with the difference (d1 - d2).
[RU] CM_TranslationPlaneFraction: возвращает долю (0..1) вдоль отрезка движения start..end, на которой движущаяся точка достигает плоскости полигона, оставаясь на расстоянии CM_CLIP_EPSILON (0.25 мировых юнита) от неё: результат = (d1 - CM_CLIP_EPSILON) / (d1 - d2), где d1 = plane.Distance(start), d2 = plane.Distance(end). Возвращает 1.0f, когда плоскость за это перемещение недостижима: конечная точка всё ещё как минимум на CM_CLIP_EPSILON спереди от плоскости (d2 - эпсилон >= 0), начальная точка уже позади/на плоскости (d1 <= 0) или движение не приближается к плоскости (d1 - d2 <= 0). Есть две версии: исходная эталонная внутри "#if 0" (явные сравнения float, не компилируется) и активная "#else", использующая макросы знакового бита float ради скорости. Тонкие отличия оригинала: при точно нулевом расстоянии старта +0.0f активный FLOATSIGNBITSET(d1) не видит знакового бита и продолжает, тогда как мёртвая версия с d1 <= 0.0f возвращала 1.0f; активная проверка FLOATSIGNBITNOTSET(d2eps) возвращает 1.0f также при d2eps == +0.0f (конец ровно на CM_CLIP_EPSILON спереди). В активной версии d2 ещё и перезаписывается разностью (d1 - d2).
@param plane [EN] polygon plane; its normal points to the front/open side, positive distance = in front of the polygon; [RU] плоскость полигона; нормаль смотрит на переднюю/открытую сторону, положительное расстояние = спереди от полигона.
@param start [EN] start point of the movement in model space; [RU] начальная точка движения в пространстве модели.
@param end [EN] end point of the movement in model space; [RU] конечная точка движения в пространстве модели.
@return [EN] fraction 0..1 where the moving point reaches the plane offset by CM_CLIP_EPSILON, or 1.0f if it never gets there / moves away; may be slightly negative when start is already within the clip epsilon (callers clamp it to 0); [RU] доля 0..1, где движущаяся точка достигает плоскости, смещённой на CM_CLIP_EPSILON, или 1.0f, если она туда не попадает / движется прочь; может быть слегка отрицательной, когда старт уже в пределах clip-эпсилона (вызывающие коды прижимают её к 0).
===================
*/
#if 0

// [EN] Dead reference implementation kept inside "#if 0" (never compiled): same math with explicit float comparisons.
// [RU] Мёртвая эталонная реализация внутри "#if 0" (не компилируется): та же математика с явными сравнениями float.
float CM_TranslationPlaneFraction( idPlane &plane, idVec3 &start, idVec3 &end ) {
	// [EN] d1 = signed distance from start to the plane (positive = front side); d2 = signed distance from end to the plane. (Dead reference version: only d1 and d2.)
	// [RU] d1 — знаковое расстояние от start до плоскости (положительное = передняя сторона); d2 — знаковое расстояние от end до плоскости. (Мёртвая эталонная версия: только d1 и d2.)
	float d1, d2;

	d2 = plane.Distance( end );
	// if the end point is closer to the plane than an epsilon we still take it for a collision
		// [RU] если конечная точка ближе к плоскости, чем эпсилон, всё равно считаем это столкновением.
	if ( d2 >= CM_CLIP_EPSILON ) {
		return 1.0f;
	}
	d1 = plane.Distance( start );

	// if completely behind the polygon
		// [RU] если полностью позади полигона.
	if ( d1 <= 0.0f ) {
		return 1.0f;
	}
	// leaves polygon
		// [RU] уходит от полигона (не приближается к плоскости).
	if ( d1 <= d2 ) {
		return 1.0f;
	}
	return (d1-CM_CLIP_EPSILON) / (d1-d2);
}

#else

// [EN] Active implementation: equivalent math using float sign-bit macros instead of comparisons (see the full contract in the function block above).
// [RU] Активная реализация: эквивалентная математика с макросами знакового бита float вместо сравнений (полный контракт — в блоке функции выше).
float CM_TranslationPlaneFraction( idPlane &plane, idVec3 &start, idVec3 &end ) {
	// [EN] d1 = signed distance from start to the plane; d2 = signed distance from end to the plane, later overwritten with (d1 - d2); d2eps = d2 - CM_CLIP_EPSILON, negative only when the end point comes closer to the plane than the clip epsilon.
	// [RU] d1 — знаковое расстояние от start до плоскости; d2 — знаковое расстояние от end до плоскости, позже перезаписывается на (d1 - d2); d2eps = d2 - CM_CLIP_EPSILON, отрицательно только когда конечная точка подходит к плоскости ближе clip-эпсилона.
	float d1, d2, d2eps;

	d2 = plane.Distance( end );
	// if the end point is closer to the plane than an epsilon we still take it for a collision
	// [RU] если конечная точка ближе к плоскости, чем эпсилон, всё равно считаем это столкновением.
	// if ( d2 >= CM_CLIP_EPSILON ) {
	// [RU] закомментированное в оригинале условие ( d2 >= CM_CLIP_EPSILON ).
	d2eps = d2 - CM_CLIP_EPSILON;
	// [EN] FLOATSIGNBITNOTSET(x) is true when the sign bit of x is 0 (x >= 0 for ordinary floats): the end point is not yet within the clip epsilon of the plane, so no collision can happen along this move.
	// [RU] FLOATSIGNBITNOTSET(x) истинно, когда знаковый бит x равен 0 (x >= 0 для обычных чисел): конечная точка ещё не вошла в пределы clip-эпсилона от плоскости, значит столкновения за это перемещение не будет.
	if ( FLOATSIGNBITNOTSET(d2eps) ) {
		return 1.0f;
	}
	d1 = plane.Distance( start );

	// if completely behind the polygon
	// [RU] если полностью позади полигона.
	if ( FLOATSIGNBITSET(d1) ) {
		return 1.0f;
	}
	// if going towards the front of the plane and
	// the start and end point are not at equal distance from the plane
	// [RU] если движение идёт к передней стороне плоскости и начальная и конечная точки не на равном расстоянии от плоскости.
	// if ( d1 > d2 )
	// [RU] закомментированное в оригинале условие ( d1 > d2 ).
	d2 = d1 - d2;
	if ( d2 <= 0.0f ) {
		return 1.0f;
	}
	return (d1-CM_CLIP_EPSILON) / d2;
}

#endif

/*
================
idCollisionModelManagerLocal::TranslateTrmVertexThroughPolygon
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::TranslateTrmVertexThroughPolygon: tests whether one moving trace-model vertex v (index bitNum in tw->vertices) passes through collision-model polygon `poly` during the translation. First f = fraction where the vertex reaches the polygon plane (offset by CM_CLIP_EPSILON via CM_TranslationPlaneFraction); if f is not earlier than the current best hit the polygon is skipped. Then for every polygon edge the vertex's sidedness against that edge line is cached with CM_SetEdgeSidedness (bit bitNum for this trm vertex) and tested with the edge direction bit: INTSIGNBITSET(edgeNum) ^ sideBit must be 0, i.e. the crossing point must lie on the inner side of every edge; otherwise the path misses the convex polygon and the function returns. On success it updates tw->trace: fraction f clamped to >= 0, contact plane = polygon plane, contents/material from the polygon, type CONTACT_TRMVERTEX, modelFeature = low 32 bits of the &poly pointer reinterpreted as int (original quirk, not a real index), trmFeature = vertex index, point interpolated between v->p and v->endp. In contact-collection mode it adds the contact and marks the vertex unused so the same trm vertex is not reported repeatedly as a contact.
[RU] idCollisionModelManagerLocal::TranslateTrmVertexThroughPolygon: проверяет, проходит ли одна движущаяся вершина модели трассировки v (индекс bitNum в tw->vertices) через полигон коллизионной модели `poly` за перемещение. Сначала f = доля, на которой вершина достигает плоскости полигона (смещённой на CM_CLIP_EPSILON через CM_TranslationPlaneFraction); если f не раньше текущего лучшего попадания, полигон пропускается. Затем для каждого ребра полигона сторона вершины относительно прямой ребра кэшируется через CM_SetEdgeSidedness (бит bitNum этой вершины trm) и проверяется с битом направления ребра: INTSIGNBITSET(edgeNum) ^ sideBit должен быть 0, то есть точка пересечения обязана лежать с внутренней стороны каждого ребра; иначе путь минует выпуклый полигон, и функция выходит. При успехе обновляется tw->trace: fraction f, прижатый к >= 0, плоскость контакта = плоскость полигона, содержимое/материал из полигона, тип CONTACT_TRMVERTEX, modelFeature = младшие 32 бита указателя &poly, переинтерпретированные как int (особенность оригинала, а не настоящий индекс), trmFeature = индекс вершины, точка интерполируется между v->p и v->endp. В режиме сбора контактов контакт добавляется, а вершина помечается неиспользуемой, чтобы одна и та же вершина trm не попадала в контакты повторно.
@param tw [EN] collision work structure (polygon caches, current best trace, contact buffer state); [RU] рабочая структура (кэши полигона, текущий лучший результат, состояние буфера контактов).
@param poly [EN] collision-model polygon being passed through; [RU] полигон коллизионной модели, через который проходит вершина.
@param v [EN] moving trace-model vertex (start position v->p, end position v->endp, movement Pluecker v->pl); [RU] движущаяся вершина модели трассировки (начало v->p, конец v->endp, линия движения v->pl).
@param bitNum [EN] trace-model vertex index, used as the bit position in each polygon edge's side cache; [RU] индекс вершины модели трассировки, используемый как номер бита в кэше сторон каждого ребра полигона.
@return [EN] nothing (updates tw->trace on a hit, maybe adds a contact); [RU] ничего (обновляет tw->trace при попадании, возможно добавляет контакт).
===================
*/
void idCollisionModelManagerLocal::TranslateTrmVertexThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmVertex_t *v, int bitNum ) {
	// [EN] i = polygon edge loop index; edgeNum = signed edge index of the current polygon edge; f = fraction at which the moving vertex reaches the polygon plane (clip-epsilon shifted); edge = pointer to the current collision-model edge.
	// [RU] i — индекс ребра полигона; edgeNum — знаковый индекс текущего ребра полигона; f — доля, на которой движущаяся вершина достигает плоскости полигона (со сдвигом на clip-эпсилон); edge — указатель на текущее ребро коллизионной модели.
	int i, edgeNum;
	float f;
	cm_edge_t *edge;

	// [EN] f = fraction where the moving vertex touches the polygon's clip-epsilon plane; if it is not earlier than the best hit found so far (f >= tw->trace.fraction) this polygon cannot improve the trace and is skipped.
	// [RU] f — доля, на которой движущаяся вершина касается плоскости полигона со сдвигом на clip-эпсилон; если она не раньше лучшего найденного попадания (f >= tw->trace.fraction), полигон не может улучшить результат и пропускается.
	f = CM_TranslationPlaneFraction( poly->plane, v->p, v->endp );
	if ( f < tw->trace.fraction ) {

		for ( i = 0; i < poly->numEdges; i++ ) {
			edgeNum = poly->edges[i];
			edge = tw->model->edges + abs(edgeNum);
			CM_SetEdgeSidedness( edge, tw->polygonEdgePlueckerCache[i], v->pl, bitNum );
			// [EN] Polygon edges are oriented counter-clockwise as seen from the front; the vertex passes on the inner side of an edge when the cached Pluecker side bit equals the edge orientation bit. INTSIGNBITSET(edgeNum) ^ sideBit != 0 means the vertex is on the outer side of this edge, so the path cannot hit the polygon interior -> return immediately.
			// [RU] Рёбра полигона ориентированы против часовой стрелки при взгляде спереди; вершина проходит с внутренней стороны ребра, когда закэшированный бит стороны Плюккера совпадает с битом ориентации ребра. INTSIGNBITSET(edgeNum) ^ sideBit != 0 означает, что вершина с внешней стороны этого ребра, поэтому путь не может попасть внутрь полигона -> сразу возврат.
			if ( INTSIGNBITSET(edgeNum) ^ ((edge->side >> bitNum) & 1) ) {
				return;
			}
		}
		if ( f < 0.0f ) {
			f = 0.0f;
		}
		tw->trace.fraction = f;
		// collision plane is the polygon plane
		// [RU] плоскость столкновения — плоскость полигона.
		tw->trace.c.normal = poly->plane.Normal();
		tw->trace.c.dist = poly->plane.Dist();
		tw->trace.c.contents = poly->contents;
		tw->trace.c.material = poly->material;
		tw->trace.c.type = CONTACT_TRMVERTEX;
		// [EN] Original quirk: the polygon pointer &poly is reinterpreted as int and stored in modelFeature, so only the low 32 address bits become a pseudo "feature" value. It is not a real polygon index and must not be used to look anything up.
		// [RU] Особенность оригинала: указатель на полигон &poly переинтерпретируется как int и попадает в modelFeature, поэтому псевдо-значением становятся только младшие 32 бита адреса. Это не настоящий индекс полигона, и по нему нельзя ничего искать.
		tw->trace.c.modelFeature = *reinterpret_cast<int *>(&poly);
		tw->trace.c.trmFeature = v - tw->vertices;
		tw->trace.c.point = v->p + tw->trace.fraction * ( v->endp - v->p );
		// if retrieving contacts
		// [RU] если включён сбор контактов.
		if ( tw->getContacts ) {
			CM_AddContact( tw );
			// no need to store the trm vertex more than once as a contact
			// [RU] не нужно сохранять вершину trm как контакт более одного раза.
			v->used = false;
		}
	}
}

/*
================
idCollisionModelManagerLocal::TranslatePointThroughPolygon
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::TranslatePointThroughPolygon: optimized special case of TranslateTrmVertexThroughPolygon for point traces (tw->pointTrace, single vertex tw->vertices[0]). It uses the same CM_TranslationPlaneFraction test and the same polygon-edge inside test, but because there is only one trace-model vertex it reuses the collision model's edge->checkcount and the whole edge->side field as a single bit: the first time an edge is encountered in this query (checkcount != checkCount) its Pluecker line is rebuilt, the sign of the vertex movement line's permuted inner product with it is stored in edge->side (0/1), and checkcount is stamped. The original commented-out condition is kept above the active XOR test. Contact reporting and the pointer-bit modelFeature quirk are identical to the general version.
[RU] idCollisionModelManagerLocal::TranslatePointThroughPolygon: оптимизированный частный случай TranslateTrmVertexThroughPolygon для трассировки точки (tw->pointTrace, единственная вершина tw->vertices[0]). Используется та же проверка CM_TranslationPlaneFraction и та же проверка «внутри полигона» по рёбрам, но так как вершина trm одна, задействуются edge->checkcount ребра коллизионной модели и всё поле edge->side как один бит: при первом обращении к ребру в этом запросе (checkcount != checkCount) заново строится его прямая Плюккера, знак переставленного скалярного произведения с линией движения вершины записывается в edge->side (0/1), а в checkcount ставится текущий счётчик. Закомментированное в оригинале условие сохранено над активной XOR-проверкой. Заполнение контакта и особенность с указателем в modelFeature такие же, как в общей версии.
@param tw [EN] collision work structure (current best trace, point-trace flag, caches); [RU] рабочая структура (текущий лучший результат, флаг трассировки точки, кэши).
@param poly [EN] collision-model polygon being passed through; [RU] полигон коллизионной модели, через который проходит точка.
@param v [EN] the single trace-model vertex representing the point (tw->vertices[0]); [RU] единственная вершина модели трассировки, представляющая точку (tw->vertices[0]).
@return [EN] nothing (updates tw->trace on a hit, maybe adds a contact); [RU] ничего (обновляет tw->trace при попадании, возможно добавляет контакт).
===================
*/
void idCollisionModelManagerLocal::TranslatePointThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmVertex_t *v ) {
	// [EN] i = polygon edge loop index; edgeNum = signed polygon edge index; f = fraction at which the point reaches the polygon plane; edge = pointer to the current collision-model edge; pl = Pluecker coordinates of that edge, computed only when the edge has not been seen yet in this query.
	// [RU] i — индекс ребра полигона; edgeNum — знаковый индекс ребра полигона; f — доля, на которой точка достигает плоскости полигона; edge — указатель на текущее ребро коллизионной модели; pl — координаты Плюккера этого ребра, вычисляемые только если ребро ещё не встречалось в этом запросе.
	int i, edgeNum;
	float f;
	cm_edge_t *edge;
	idPluecker pl;

	f = CM_TranslationPlaneFraction( poly->plane, v->p, v->endp );
	if ( f < tw->trace.fraction ) {

		for ( i = 0; i < poly->numEdges; i++ ) {
			edgeNum = poly->edges[i];
			edge = tw->model->edges + abs(edgeNum);
			// if we didn't yet calculate the sidedness for this edge
			// [RU] если мы ещё не вычисляли сторону для этого ребра.
			if ( edge->checkcount != idCollisionModelManagerLocal::checkCount ) {
				// [EN] fl = permuted inner product of the point's movement line and this polygon edge line; only its sign bit is stored in edge->side.
				// [RU] fl — переставленное скалярное произведение линии движения точки и прямой этого ребра полигона; в edge->side сохраняется только его знаковый бит.
				float fl;
				edge->checkcount = idCollisionModelManagerLocal::checkCount;
				pl.FromLine(tw->model->vertices[edge->vertexNum[0]].p, tw->model->vertices[edge->vertexNum[1]].p);
				// [EN] In the point-trace fast path there is only one trace-model vertex (bit 0), so the whole edge->side field is reused as one bit 0/1: which side of the polygon edge the point passes on. checkcount prevents recomputing the same edge for every polygon that shares it.
				// [RU] В быстром пути для точки у модели трассировки только одна вершина (бит 0), поэтому всё поле edge->side используется как один бит 0/1: с какой стороны ребра полигона проходит точка. checkcount избавляет от пересчёта одного и того же ребра в разных полигонах.
				fl = v->pl.PermutedInnerProduct( pl );
				edge->side = FLOATSIGNBITSET(fl);
			}
			// if the point passes the edge at the wrong side
			// [RU] если точка проходит ребро не с той стороны.
			//if ( (edgeNum > 0) == edge->side ) {
			// [RU] закомментированное в оригинале старое условие ( (edgeNum > 0) == edge->side ).
			// [EN] Same inside test as in the general version, but the side bit is the plain 0/1 value in edge->side; the commented-out line just above is the original formulation kept for reference.
			// [RU] Та же проверка «внутри», что и в общей версии, но бит стороны — это обычное значение 0/1 в edge->side; закомментированная строка чуть выше — исходная формулировка, оставленная для справки.
			if ( INTSIGNBITSET(edgeNum) ^ edge->side ) {
				return;
			}
		}
		if ( f < 0.0f ) {
			f = 0.0f;
		}
		tw->trace.fraction = f;
		// collision plane is the polygon plane
		// [RU] плоскость столкновения — плоскость полигона.
		tw->trace.c.normal = poly->plane.Normal();
		tw->trace.c.dist = poly->plane.Dist();
		tw->trace.c.contents = poly->contents;
		tw->trace.c.material = poly->material;
		tw->trace.c.type = CONTACT_TRMVERTEX;
		// [EN] Original quirk (same as in the general version): the polygon pointer &poly is reinterpreted as int and stored in modelFeature; it is not a real polygon index.
		// [RU] Особенность оригинала (как и в общей версии): указатель на полигон &poly переинтерпретируется как int и записывается в modelFeature; это не настоящий индекс полигона.
		tw->trace.c.modelFeature = *reinterpret_cast<int *>(&poly);
		tw->trace.c.trmFeature = v - tw->vertices;
		tw->trace.c.point = v->p + tw->trace.fraction * ( v->endp - v->p );
		// if retrieving contacts
		// [RU] если включён сбор контактов.
		if ( tw->getContacts ) {
			CM_AddContact( tw );
			// no need to store the trm vertex more than once as a contact
			// [RU] не нужно сохранять вершину trm как контакт более одного раза.
			v->used = false;
		}
	}
}

/*
================
idCollisionModelManagerLocal::TranslateVertexThroughTrmPolygon
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::TranslateVertexThroughTrmPolygon: tests whether a collision-model vertex v (belonging to polygon `poly`) moving along the relative segment v->p .. endp passes through trace-model polygon `trmpoly`. In the trace model's frame of reference (see TranslateTrmThroughPolygon) the static model vertex moves by endp = v->p - tw->dir with Pluecker line pl. First f = fraction where the segment reaches the trmpoly plane; if f is not earlier than the current best trace fraction it returns. Then for each edge of trmpoly (signed index into tw->edges, the trace model's edges) the vertex sidedness against the trm edge line is cached via CM_SetVertexSidedness (bit edge->bitNum) and tested; if the vertex passes on the outer side of any trm edge the path misses the trm polygon and the function returns. On success tw->trace is updated: fraction f (clamped >= 0), contact plane is the negated (inverse) trmpoly plane so that it faces the incoming model vertex, contents and material come from the collision-model polygon `poly`, type CONTACT_MODELVERTEX, modelFeature = collision-model vertex index, trmFeature = trm polygon index, point interpolated along v->p..endp; in contact mode CM_AddContact stores it.
[RU] idCollisionModelManagerLocal::TranslateVertexThroughTrmPolygon: проверяет, проходит ли вершина коллизионной модели v (принадлежащая полигону `poly`), движущаяся по относительному отрезку v->p .. endp, через полигон модели трассировки `trmpoly`. В системе отсчёта модели трассировки (см. TranslateTrmThroughPolygon) неподвижная вершина модели движется на endp = v->p - tw->dir с линией Плюккера pl. Сначала f = доля, на которой отрезок достигает плоскости trmpoly; если f не раньше текущего лучшего fraction трассировки, функция выходит. Затем для каждого ребра trmpoly (знаковый индекс в tw->edges, рёбра модели трассировки) сторона вершины относительно прямой ребра trm кэшируется через CM_SetVertexSidedness (бит edge->bitNum) и проверяется; если вершина проходит с внешней стороны любого ребра trm, путь минует полигон trm, и функция выходит. При успехе обновляется tw->trace: fraction f (прижатый к >= 0), плоскость контакта — отрицательная (обратная) плоскость trmpoly, обращённая к набегающей вершине модели, содержимое и материал берутся из полигона коллизионной модели `poly`, тип CONTACT_MODELVERTEX, modelFeature = индекс вершины коллизионной модели, trmFeature = индекс полигона trm, точка интерполируется вдоль v->p..endp; в режиме контактов она сохраняется через CM_AddContact.
@param tw [EN] collision work structure (trm polygons/edges, current best trace); [RU] рабочая структура (полигоны/рёбра trm, текущий лучший результат).
@param trmpoly [EN] trace-model polygon being passed through (its plane and edge list are tested); [RU] полигон модели трассировки, через который проходит вершина (проверяются его плоскость и список рёбер).
@param poly [EN] collision-model polygon owning v; supplies contents and material for the contact; [RU] полигон коллизионной модели, которому принадлежит v; даёт содержимое и материал для контакта.
@param v [EN] moving collision-model vertex (its side cache bit is updated); [RU] движущаяся вершина коллизионной модели (обновляется бит её кэша сторон).
@param endp [EN] end position of the model vertex for the relative movement (v->p - tw->dir); [RU] конечная позиция вершины модели при относительном перемещении (v->p - tw->dir).
@param pl [EN] Pluecker coordinates of the vertex's relative movement line; [RU] координаты Плюккера линии относительного движения вершины.
@return [EN] nothing (updates tw->trace on a hit, maybe adds a contact); [RU] ничего (обновляет tw->trace при попадании, возможно добавляет контакт).
===================
*/
void idCollisionModelManagerLocal::TranslateVertexThroughTrmPolygon( cm_traceWork_t *tw, cm_trmPolygon_t *trmpoly, cm_polygon_t *poly, cm_vertex_t *v, idVec3 &endp, idPluecker &pl ) {
	// [EN] i = trm polygon edge loop index; edgeNum = signed edge index into the trace model's edges (sign gives edge orientation); f = fraction at which the moving model vertex reaches the trm polygon plane; edge = pointer to the current trm edge (tw->edges, NOT the collision model's edges).
	// [RU] i — индекс ребра полигона trm; edgeNum — знаковый индекс ребра модели трассировки (знак задаёт ориентацию); f — доля, на которой движущаяся вершина модели достигает плоскости полигона trm; edge — указатель на текущее ребро trm (tw->edges, а НЕ рёбра коллизионной модели).
	int i, edgeNum;
	float f;
	cm_trmEdge_t *edge;

	f = CM_TranslationPlaneFraction( trmpoly->plane, v->p, endp );
	if ( f < tw->trace.fraction ) {

		for ( i = 0; i < trmpoly->numEdges; i++ ) {
			edgeNum = trmpoly->edges[i];
			edge = tw->edges + abs(edgeNum);

			CM_SetVertexSidedness( v, pl, edge->pl, edge->bitNum );
			if ( INTSIGNBITSET(edgeNum) ^ ((v->side >> edge->bitNum) & 1) ) {
				return;
			}
		}
		if ( f < 0.0f ) {
			f = 0.0f;
		}
		tw->trace.fraction = f;
		// collision plane is the inverse trm polygon plane
		// [RU] плоскость столкновения — обратная плоскость полигона trm.
		tw->trace.c.normal = -trmpoly->plane.Normal();
		tw->trace.c.dist = -trmpoly->plane.Dist();
		// [EN] The contact surface belongs to collision-model polygon `poly`, so contents and material are taken from poly even though the contact plane is the trm polygon's plane. modelFeature is the collision-model vertex index (v - tw->model->vertices) and trmFeature is the trm polygon index (trmpoly - tw->polys).
		// [RU] Контактная поверхность принадлежит полигону коллизионной модели `poly`, поэтому содержимое и материал берутся из poly, хотя плоскость контакта — плоскость полигона trm. modelFeature — индекс вершины коллизионной модели (v - tw->model->vertices), trmFeature — индекс полигона trm (trmpoly - tw->polys).
		tw->trace.c.contents = poly->contents;
		tw->trace.c.material = poly->material;
		tw->trace.c.type = CONTACT_MODELVERTEX;
		tw->trace.c.modelFeature = v - tw->model->vertices;
		tw->trace.c.trmFeature = trmpoly - tw->polys;
		tw->trace.c.point = v->p + tw->trace.fraction * ( endp - v->p );
		// if retrieving contacts
		// [RU] если включён сбор контактов.
		if ( tw->getContacts ) {
			CM_AddContact( tw );
		}
	}
}

/*
================
idCollisionModelManagerLocal::TranslateTrmThroughPolygon

  returns true if the polygon blocks the complete translation
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::TranslateTrmThroughPolygon: tests the whole translating trace model against one collision-model polygon p. Returns true if the caller (TraceTrmThroughNode) should stop testing further polygons: either because the polygon blocks the complete translation (tw->trace.fraction becomes 0.0f) or because the convex-model quickExit shortcut was triggered. Steps: skip already checked polygons (p->checkcount) and polygons whose contents do not intersect tw->contents; reject if polygon bounds do not intersect the trace bounds; reject if the motion is not approaching the polygon's front side (dot(plane.normal, tw->dir) > 0, since normals point outward and the trace must move against them); cull polygons too far from either trace heart plane (bounds distance to heartPlane1/2 > maxDistFromHeartPlane1/2). For a point trace it delegates to TranslatePointThroughPolygon. Otherwise the swept trace bounds must cross the polygon plane: only PLANESIDE_CROSS continues; for PLANESIDE_FRONT on a convex model it sets quickExit and returns true (the convex solid lies wholly behind this face's plane, so staying in front means the solid cannot be touched), while other cases return false (non-convex front falls through to the default branch). Then it builds cached Pluecker lines for the polygon edges and the polygon vertices' relative movement rays (-tw->dir), resets sideSet caches lazily, tests used trace-model vertices through the polygon, used trace-model edges through the polygon, and finally polygon vertices through used trace-model polygons (in the trm's frame). After a hit in normal (non-contact) mode it shrinks tw->bounds to the actually traveled sub-box for faster culling of later polygons.
[RU] idCollisionModelManagerLocal::TranslateTrmThroughPolygon: проверяет всю поступательно движущуюся модель трассировки против одного полигона коллизионной модели p. Возвращает true, если вызывающему коду (TraceTrmThroughNode) нужно прекратить проверку следующих полигонов: либо полигон полностью блокирует перемещение (tw->trace.fraction становится 0.0f), либо сработало сокращение quickExit для выпуклой модели. Шаги: пропустить уже проверенные полигоны (p->checkcount) и полигоны, чьё содержимое не пересекается с tw->contents; отклонить, если габариты полигона не пересекаются с габаритами трассировки; отклонить, если движение не приближается к передней стороне полигона (dot(plane.normal, tw->dir) > 0, так как нормали смотрят наружу и трассировка должна двигаться против них); отсечь полигоны, слишком далёкие от сердечных плоскостей трассировки (расстояние габаритов до heartPlane1/2 > maxDistFromHeartPlane1/2). Для трассировки точки работа передаётся в TranslatePointThroughPolygon. Иначе заметаемые габариты трассировки должны пересекать плоскость полигона: продолжает только PLANESIDE_CROSS; для PLANESIDE_FRONT на выпуклой модели ставится quickExit и возвращается true (выпуклое тело целиком лежит позади плоскости этой грани, поэтому нахождение спереди означает, что тело не задеть), остальные случаи возвращают false (для невыпуклой модели передняя сторона проваливается в ветку default). Затем строятся кэшированные линии Плюккера рёбер полигона и лучей относительного движения его вершин (-tw->dir), лениво сбрасываются кэши sideSet, проверяются используемые вершины trm через полигон, используемые рёбра trm через полигон и, наконец, вершины полигона через используемые полигоны trm (в системе отсчёта trm). После попадания в обычном режиме (без сбора контактов) tw->bounds сужаются до реально пройденного под-бокса для более быстрого отсечения следующих полигонов.
@param tw [EN] collision work structure with trace model geometry, bounds, caches and current best trace; updated in place (trace and possibly bounds); [RU] рабочая структура с геометрией модели трассировки, габаритами, кэшами и текущим лучшим результатом; обновляется на месте (trace и, возможно, bounds).
@param p [EN] collision-model polygon being tested; [RU] проверяемый полигон коллизионной модели.
@return [EN] true if the translation is completely blocked at fraction 0 or the convex quickExit shortcut fired (caller should stop), false otherwise; [RU] true, если перемещение полностью заблокировано при fraction 0 или сработало сокращение quickExit для выпуклой модели (вызывающему пора остановиться), иначе false.
===================
*/
bool idCollisionModelManagerLocal::TranslateTrmThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *p ) {
	// [EN] i = polygon edge / polygon vertex loop index; j = trace-model polygon loop index; k = 0/1 loop over the two endpoints of a polygon edge (also inner loop over trm polygon edges in the vertex pass); edgeNum = signed collision-model edge index; fraction = saved tw->trace.fraction before this polygon (after a closer hit in non-contact mode it is not changed again; if constant, see comment on the update branch); d = scratch distance from polygon bounds to a heart plane; endp = end position of a polygon vertex during relative movement, and later the world/model-space end point of the current best trace for bounds shrinking; pl = pointer into tw->polygonVertexPlueckerCache for the tested model vertex; bv = pointer to a trace-model vertex; be = pointer to a trace-model edge; bp = pointer to a trace-model polygon; v = pointer to a collision-model vertex; e = pointer to a collision-model edge.
	// [RU] i — индекс ребра/вершины полигона; j — индекс полигона модели трассировки; k — цикл 0/1 по двум концам ребра полигона (он же внутренний цикл по рёбрам полигона trm в проходе вершин); edgeNum — знаковый индекс ребра коллизионной модели; fraction — сохранённое tw->trace.fraction до этого полигона (после более близкого попадания в режиме без контактов больше не меняется; см. комментарий к ветке обновления); d — временное расстояние от габаритов полигона до сердечной плоскости; endp — конечная позиция вершины полигона при относительном движении, а позже конечная точка текущего лучшего результата для сужения габаритов; pl — указатель в tw->polygonVertexPlueckerCache для проверяемой вершины модели; bv — указатель на вершину модели трассировки; be — указатель на ребро модели трассировки; bp — указатель на полигон модели трассировки; v — указатель на вершину коллизионной модели; e — указатель на ребро коллизионной модели.
	int i, j, k, edgeNum;
	float fraction, d;
	idVec3 endp;
	idPluecker *pl;
	cm_trmVertex_t *bv;
	cm_trmEdge_t *be;
	cm_trmPolygon_t *bp;
	cm_vertex_t *v;
	cm_edge_t *e;

	// if already checked this polygon
	// [RU] если этот полигон уже проверялся в текущем запросе.
	if ( p->checkcount == idCollisionModelManagerLocal::checkCount ) {
		return false;
	}
	p->checkcount = idCollisionModelManagerLocal::checkCount;

	// if this polygon does not have the right contents behind it
	// [RU] если содержимое за этим полигоном не подходит под маску tw->contents.
	if ( !(p->contents & tw->contents) ) {
		return false;
	}

	// if the the trace bounds do not intersect the polygon bounds
	// [RU] если габариты трассировки не пересекаются с габаритами полигона.
	if ( !tw->bounds.IntersectsBounds( p->bounds ) ) {
		return false;
	}

	// only collide with the polygon if approaching at the front
	// [RU] сталкиваться с полигоном можно только при приближении к его передней стороне (нормаль смотрит наружу, поэтому движение должно быть против нормали).
	if ( ( p->plane.Normal() * tw->dir ) > 0.0f ) {
		return false;
	}

	// if the polygon is too far from the first heart plane
	// [RU] если полигон слишком далеко от первой сердечной плоскости.
	d = p->bounds.PlaneDistance( tw->heartPlane1 );
	if ( idMath::Fabs(d) > tw->maxDistFromHeartPlane1 ) {
		return false;
	}

	// if the polygon is too far from the second heart plane
	// [RU] если полигон слишком далеко от второй сердечной плоскости.
	d = p->bounds.PlaneDistance( tw->heartPlane2 );
	if ( idMath::Fabs(d) > tw->maxDistFromHeartPlane2 ) {
		return false;
	}
	fraction = tw->trace.fraction;

	// fast point trace
	// [RU] быстрая трассировка точки.
	if ( tw->pointTrace ) {
		idCollisionModelManagerLocal::TranslatePointThroughPolygon( tw, p, &tw->vertices[0] );
	}
	else {

		// trace bounds should cross polygon plane
		// [RU] габариты трассировки должны пересекать плоскость полигона.
		// [EN] The swept trace bounds must cross the polygon plane: if the whole bounds are in front of this face's plane (PLANESIDE_FRONT) and the collision model is convex, the solid cannot be touched (a convex solid lies entirely behind every one of its face planes), so quickExit tells the BSP traversal to stop early. For a non-convex model the front case simply falls through to the default branch (original C++ switch fallthrough without break) and returns false; PLANESIDE_BACK/ON are always rejected too because the trace never reaches this front face.
		// [RU] Заметаемые габариты трассировки должны пересекать плоскость полигона: если все габариты спереди от плоскости этой грани (PLANESIDE_FRONT), а коллизионная модель выпуклая, коснуться тела невозможно (выпуклое тело целиком лежит позади плоскостей всех своих граней), поэтому quickExit сообщает обходу BSP-дерева о досрочной остановке. Для невыпуклой модели случай «спереди» просто проваливается в ветку default (исходный fallthrough в switch без break) и возвращает false; PLANESIDE_BACK/ON тоже всегда отвергаются, так как трассировка не достигает этой передней грани.
		switch ( tw->bounds.PlaneSide( p->plane ) ) {
			case PLANESIDE_CROSS:
				break;
			case PLANESIDE_FRONT:
				if ( tw->model->isConvex ) {
					tw->quickExit = true;
					return true;
				}
			default:
				return false;
		}

		// calculate pluecker coordinates for the polygon edges and polygon vertices
		// [RU] вычисляем координаты Плюккера для рёбер и вершин полигона.
		for ( i = 0; i < p->numEdges; i++ ) {
			edgeNum = p->edges[i];
			e = tw->model->edges + abs(edgeNum);
			// reset sidedness cache if this is the first time we encounter this edge during this trace
			// [RU] сбрасываем кэш сторон, если это первое обращение к этому ребру в текущем запросе.
			if ( e->checkcount != idCollisionModelManagerLocal::checkCount ) {
				e->sideSet = 0;
			}
			// pluecker coordinate for edge
			// [RU] координаты Плюккера ребра.
			tw->polygonEdgePlueckerCache[i].FromLine( tw->model->vertices[e->vertexNum[0]].p,
														tw->model->vertices[e->vertexNum[1]].p );

			// [EN] The sign of edgeNum selects the start vertex of the directed polygon edge (vertexNum[0] for a positive edgeNum, vertexNum[1] for a negative one). The cached Pluecker ray below uses -tw->dir because in the trace model's frame of reference a static collision-model vertex moves opposite to the trace model.
			// [RU] Знак edgeNum выбирает начальную вершину направленного ребра полигона (vertexNum[0] при положительном edgeNum, vertexNum[1] при отрицательном). Кэшируемый луч Плюккера ниже использует -tw->dir, потому что в системе отсчёта модели трассировки неподвижная вершина коллизионной модели движется навстречу движению модели.
			v = &tw->model->vertices[e->vertexNum[INTSIGNBITSET(edgeNum)]];
			// reset sidedness cache if this is the first time we encounter this vertex during this trace
			// [RU] сбрасываем кэш сторон, если это первое обращение к этой вершине в текущем запросе.
			if ( v->checkcount != idCollisionModelManagerLocal::checkCount ) {
				v->sideSet = 0;
			}
			// pluecker coordinate for vertex movement vector
			// [RU] координаты Плюккера вектора движения вершины.
			tw->polygonVertexPlueckerCache[i].FromRay( v->p, -tw->dir );
		}
		// copy first to last so we can easily cycle through for the edges
		// [RU] копируем первый элемент в последний, чтобы удобно перебирать рёбра по кругу.
		tw->polygonVertexPlueckerCache[p->numEdges] = tw->polygonVertexPlueckerCache[0];
		// [EN] Thanks to this wrap-around copy cache[i+1] is always the next vertex of the polygon: edge i uses caches[i] and caches[i+1], and the later vertex pass reads cache[i + k] for the k-th endpoint of edge i.
		// [RU] Благодаря этой копии по кругу cache[i+1] всегда является следующей вершиной полигона: ребро i использует кэши [i] и [i+1], а последующий проход по вершинам читает cache[i + k] для k-го конца ребра i.

		// trace trm vertices through polygon
		// [RU] трассируем вершины trm через полигон.
		for ( i = 0; i < tw->numVerts; i++ ) {
			bv = tw->vertices + i;
			if ( bv->used ) {
				idCollisionModelManagerLocal::TranslateTrmVertexThroughPolygon( tw, p, bv, i );
			}
		}

		// trace trm edges through polygon
		// [RU] трассируем рёбра trm через полигон.
		for ( i = 1; i <= tw->numEdges; i++ ) {
			be = tw->edges + i;
			if ( be->used ) {
				idCollisionModelManagerLocal::TranslateTrmEdgeThroughPolygon( tw, p, be);
			}
		}

		// trace all polygon vertices through the trm
		// [RU] трассируем все вершины полигона через trm.
		for ( i = 0; i < p->numEdges; i++ ) {
			edgeNum = p->edges[i];
			e = tw->model->edges + abs(edgeNum);

			if ( e->checkcount == idCollisionModelManagerLocal::checkCount ) {
				continue;
			}
			// set edge check count
			// [RU] отмечаем ребро как проверенное в этом запросе.
			e->checkcount = idCollisionModelManagerLocal::checkCount;
			// can never collide with internal edges
			// [RU] с внутренними рёбрами столкновение невозможно никогда.
			if ( e->internal ) {
				continue;
			}
			// got to check both vertices because we skip internal edges
			// [RU] нужно проверить обе вершины, потому что внутренние рёбра пропускаются.
			for ( k = 0; k < 2; k++ ) {

				v = tw->model->vertices + e->vertexNum[k ^ INTSIGNBITSET(edgeNum)];
				// if this vertex is already checked
				// [RU] если эта вершина уже проверялась — пропускаем.
				if ( v->checkcount == idCollisionModelManagerLocal::checkCount ) {
					continue;
				}
				// set vertex check count
				// [RU] отмечаем вершину как проверенную в этом запросе.
				v->checkcount = idCollisionModelManagerLocal::checkCount;

				// if the vertex is outside the trace bounds
				// [RU] если вершина вне габаритов трассировки — пропускаем.
				if ( !tw->bounds.ContainsPoint( v->p ) ) {
					continue;
				}

				// vertex end point after movement
				// [RU] конечная точка вершины после перемещения.
				// [EN] Relative movement: while the trace model moves by +tw->dir, a static model vertex moves by -tw->dir in the trace model's frame; endp is used for the line/plane intersection and for the Pluecker line below.
				// [RU] Относительное перемещение: пока модель трассировки движется на +tw->dir, неподвижная вершина модели в её системе отсчёта движется на -tw->dir; endp используется для пересечения с плоскостью и для линии Плюккера ниже.
				endp = v->p - tw->dir;
				// pluecker coordinate for vertex movement vector
				// [RU] координаты Плюккера линии движения вершины.
				// [EN] i + k selects the cached Pluecker line of this endpoint (k = 0 is the edge's start vertex, k = 1 its end vertex due to the wrap-around copy above); the vertex order is flipped by INTSIGNBITSET(edgeNum) to match the signed edge direction.
				// [RU] i + k выбирает закэшированную линию Плюккера этого конца (k = 0 — начальная вершина ребра, k = 1 — конечная благодаря копии по кругу выше); порядок вершин переворачивается через INTSIGNBITSET(edgeNum), чтобы совпадать со знаком направления ребра.
				pl = &tw->polygonVertexPlueckerCache[i+k];

				for ( j = 0; j < tw->numPolys; j++ ) {
					bp = tw->polys + j;
					if ( bp->used ) {
						idCollisionModelManagerLocal::TranslateVertexThroughTrmPolygon( tw, bp, p, v, endp, *pl );
					}
				}
			}
		}
	}

	// if there was a collision with this polygon and we are not retrieving contacts
	// [RU] если было столкновение с этим полигоном и мы не собираем контакты.
	if ( tw->trace.fraction < fraction && !tw->getContacts ) {
		fraction = tw->trace.fraction;
		endp = tw->start + fraction * tw->dir;
		// decrease bounds
		// [RU] уменьшаем габариты.
		// [EN] Tighten the trace bounds to the sub-box actually traveled: on each axis the minimum is the earlier of start/end plus size[0] (negative offset) minus CM_BOX_EPSILON, and the maximum is the later point plus size[1] (positive offset) plus CM_BOX_EPSILON. Already tested polygons are done; later polygons are culled against this smaller box. In contact-collection mode bounds are intentionally not shrunk (fraction was reset to 1 to keep finding all contacts).
		// [RU] Сужаем габариты трассировки до реально пройденной части: по каждой оси минимум — более ранняя из start/end плюс size[0] (отрицательное смещение) минус CM_BOX_EPSILON, максимум — более поздняя точка плюс size[1] (положительное смещение) плюс CM_BOX_EPSILON. Уже проверенные полигоны позади; последующие отсекаются по этому меньшему боксу. В режиме сбора контактов габариты намеренно не сужаются (fraction сбрасывается в 1, чтобы продолжать находить все контакты).
		for ( i = 0; i < 3; i++ ) {
			if ( tw->start[i] < endp[i] ) {
				tw->bounds[0][i] = tw->start[i] + tw->size[0][i] - CM_BOX_EPSILON;
				tw->bounds[1][i] = endp[i] + tw->size[1][i] + CM_BOX_EPSILON;
			}
			else {
				tw->bounds[0][i] = endp[i] + tw->size[0][i] - CM_BOX_EPSILON;
				tw->bounds[1][i] = tw->start[i] + tw->size[1][i] + CM_BOX_EPSILON;
			}
		}
	}

	// [EN] Return true when the polygon blocked the whole translation (fraction became exactly 0.0f), telling TraceTrmThroughNode to stop immediately; the early convex quickExit path above also returns true. Returning false lets the traversal continue with other polygons.
	// [RU] Возвращаем true, когда полигон полностью заблокировал перемещение (fraction стал ровно 0.0f), сообщая TraceTrmThroughNode о немедленной остановке; ранний путь quickExit для выпуклой модели выше тоже возвращает true. False позволяет обходу продолжить проверку других полигонов.
	return ( tw->trace.fraction == 0.0f );
}

/*
================
idCollisionModelManagerLocal::SetupTrm
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::SetupTrm: copies the immutable trace-model geometry into the work structure tw and clears all "used" flags. Vertices (0-based) copy position and used = false. Edges are 1-based (index 0 unused, mirroring idTraceModel::edges): edge i copies its two vertex numbers and used = false. Polygons copy numEdges and the signed edge index list, set the plane normal from trm->polys[i].normal (plane distance is fitted later in Translation after vertices are placed/transformed), and clear used. Finally copies trm->isConvex into tw->isConvex. No transformations, offsets or rotations are applied here; Translation does that afterwards.
[RU] idCollisionModelManagerLocal::SetupTrm: копирует неизменяемую геометрию модели трассировки в рабочую структуру tw и сбрасывает все флаги «used». Вершины (с нуля) копируют позицию и used = false. Рёбра нумеруются с единицы (индекс 0 не используется, как и в idTraceModel::edges): ребро i копирует два номера вершин и used = false. Полигоны копируют numEdges и список знаковых индексов рёбер, задают нормаль плоскости из trm->polys[i].normal (расстояние плоскости подгоняется позже в Translation после расстановки/преобразования вершин) и сбрасывают used. В конце trm->isConvex копируется в tw->isConvex. Никакие преобразования, смещения и повороты здесь не применяются; это делает Translation позже.
@param tw [EN] destination collision work structure (its arrays receive the copied geometry); [RU] целевая рабочая структура (её массивы получают скопированную геометрию).
@param trm [EN] source trace model (read-only); [RU] исходная модель трассировки (только для чтения).
@return [EN] nothing; [RU] ничего.
===================
*/
void idCollisionModelManagerLocal::SetupTrm( cm_traceWork_t *tw, const idTraceModel *trm ) {
	// [EN] i = loop index over trace-model vertices, edges and polygons; j = loop index over the edges of one trace-model polygon.
	// [RU] i — индекс цикла по вершинам, рёбрам и полигонам модели трассировки; j — индекс цикла по рёбрам одного полигона модели трассировки.
	int i, j;

	// vertices
	// [RU] вершины.
	tw->numVerts = trm->numVerts;
	for ( i = 0; i < trm->numVerts; i++ ) {
		tw->vertices[i].p = trm->verts[i];
		tw->vertices[i].used = false;
	}
	// edges
	// [RU] рёбра.
	tw->numEdges = trm->numEdges;
	// [EN] Trace-model edges are 1-based: index 0 is unused (as in idTraceModel), allowing a signed edge index to encode direction while abs(edgeNum) selects the edge in tw->edges.
	// [RU] Рёбра модели трассировки нумеруются с единицы: индекс 0 не используется (как и в idTraceModel), что позволяет знаковому индексу ребра кодировать направление, а abs(edgeNum) выбирать ребро в tw->edges.
	for ( i = 1; i <= trm->numEdges; i++ ) {
		tw->edges[i].vertexNum[0] = trm->edges[i].v[0];
		tw->edges[i].vertexNum[1] = trm->edges[i].v[1];
		tw->edges[i].used = false;
	}
	// polygons
	// [RU] полигоны.
	tw->numPolys = trm->numPolys;
	for ( i = 0; i < trm->numPolys; i++ ) {
		tw->polys[i].numEdges = trm->polys[i].numEdges;
		for ( j = 0; j < trm->polys[i].numEdges; j++ ) {
			tw->polys[i].edges[j] = trm->polys[i].edges[j];
		}
		// [EN] Only the polygon normal is copied here; the plane distance (dist) is fitted later in Translation() by calling FitThroughPoint() on the start of the polygon's first transformed edge.
		// [RU] Здесь копируется только нормаль полигона; расстояние плоскости (dist) подгоняется позже в Translation() вызовом FitThroughPoint() по началу первого преобразованного ребра полигона.
		tw->polys[i].plane.SetNormal( trm->polys[i].normal );
		tw->polys[i].used = false;
	}
	// is the trace model convex or not
	// [RU] выпуклая ли модель трассировки или нет.
	tw->isConvex = trm->isConvex;
}

/*
================
idCollisionModelManagerLocal::SetupTranslationHeartPlanes
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::SetupTranslationHeartPlanes: builds two helper culling planes ("heart planes") through the trace starting point tw->start, both containing the trace direction: dir = normalized tw->dir; idVec3::NormalVectors(dir, normal1, normal2) produces two unit vectors perpendicular to dir and to each other; heartPlane1 gets normal1 and is fitted through tw->start, heartPlane2 gets normal2 and is fitted through tw->start. During TranslateTrmThroughPolygon, polygons whose bounds lie farther from either plane than the maximum distance of any used trace-model vertex (maxDistFromHeartPlane1/2) are culled because the swept trace model can never touch them during this pure translation. tw->dir itself is left unnormalized (it is the full movement vector).
[RU] idCollisionModelManagerLocal::SetupTranslationHeartPlanes: строит две вспомогательные плоскости отсечения («сердечные плоскости») через начальную точку трассировки tw->start, обе содержат направление движения: dir = нормализованный tw->dir; idVec3::NormalVectors(dir, normal1, normal2) даёт два единичных вектора, перпендикулярных dir и друг другу; heartPlane1 получает normal1 и проводится через tw->start, heartPlane2 получает normal2 и проводится через tw->start. В TranslateTrmThroughPolygon полигоны, чьи габариты лежат дальше от любой из плоскостей, чем максимальное расстояние любой используемой вершины модели трассировки (maxDistFromHeartPlane1/2), отсекаются, так как заметаемая модель трассировки не может их коснуться за это чисто поступательное перемещение. Сам tw->dir остаётся ненормализованным (это полный вектор перемещения).
@param tw [EN] collision work structure with tw->dir and tw->start already set; receives heartPlane1 and heartPlane2; [RU] рабочая структура с уже заданными tw->dir и tw->start; получает heartPlane1 и heartPlane2.
@return [EN] nothing; [RU] ничего.
===================
*/
void idCollisionModelManagerLocal::SetupTranslationHeartPlanes( cm_traceWork_t *tw ) {
	// [EN] dir = normalized copy of the trace direction (tw->dir stays unnormalized because it holds the full movement vector); normal1, normal2 = two unit vectors perpendicular to dir and to each other, produced by idVec3::NormalVectors.
	// [RU] dir — нормализованная копия направления трассировки (tw->dir остаётся ненормализованным, так как хранит полный вектор перемещения); normal1, normal2 — два единичных вектора, перпендикулярных dir и друг другу, их вычисляет idVec3::NormalVectors.
	idVec3 dir, normal1, normal2;

	// calculate trace heart planes
	// [RU] вычисляем сердечные плоскости трассировки.
	dir = tw->dir;
	dir.Normalize();
	dir.NormalVectors( normal1, normal2 );
	tw->heartPlane1.SetNormal( normal1 );
	tw->heartPlane1.FitThroughPoint( tw->start );
	tw->heartPlane2.SetNormal( normal2 );
	tw->heartPlane2.FitThroughPoint( tw->start );
}

/*
================
idCollisionModelManagerLocal::Translation
================
*/
/*
===================
[EN] entered: debug-only static recursion guard compiled only under _DEBUG. When the cvar cm_debugCollision is enabled (see CollisionModel_debug.cpp), Translation() performs extra Contents() and Translation() calls to detect traces that start or end stuck inside solid. entered is set to 1 around those nested calls so that the nested Translation() call skips the same debug checks (otherwise it would recurse forever). 0 = not inside a nested debug check. Not thread-safe (a single file-static variable shared by all calls).
[RU] entered: отладочная статическая защита от рекурсии, компилируется только при _DEBUG. Когда включена cvar-переменная cm_debugCollision (см. CollisionModel_debug.cpp), Translation() делает дополнительные вызовы Contents() и Translation(), чтобы находить трассировки, начинающиеся или заканчивающиеся внутри твёрдого тела. entered выставляется в 1 на время этих вложенных вызовов, чтобы вложенный Translation() пропускал те же отладочные проверки (иначе была бы бесконечная рекурсия). 0 — не внутри вложенной отладочной проверки. Не потокобезопасно (одна файловая статическая переменная, общая для всех вызовов).
===================
*/
#ifdef _DEBUG
static int entered = 0;
#endif

/*
===================
[EN] idCollisionModelManagerLocal::Translation: main worker for straight-line (translational) collision detection. Callers are the public idCollisionModelManager translation methods and Contacts(); game physics uses them to move players, monsters, items and bullets through the world. Inputs: a world-space movement start..end, either a trace model (trm + trmAxis) or NULL/zero-size trm for an optimized point trace, the contentMask of surfaces that may be hit, and the collision model handle plus its world placement (modelOrigin, modelAxis). Output: *results is filled with the earliest hit (fraction, endpos, endAxis, contact c); results is owned by the caller and is zeroed first. All work happens in the collision model's local space: positions are shifted by -modelOrigin and, if modelAxis is rotated, the trace model and trace path are rotated by invModelAxis (transpose = inverse rotation) instead of rotating the whole model. A single static 16-byte-aligned cm_traceWork_t tw is reused (kept static to avoid a large stack frame and because of alignment), so this function is not reentrant and not thread-safe. If start equals end exactly, the call is a position test delegated to ContentsTrm(). If the trace model is NULL or has zero-size bounds on all axes, it takes the fast point-trace path. Moves longer than CM_MAX_TRACE_DIST (4096 units) are rejected for non-point traces (fraction set to 0, console message). In contact-collection mode (manager flag getContacts, set by Contacts()) hits are appended through CM_AddContact into the manager's contact array and *results is left untouched. Original engine caveat (see CollisionModel.h): if the move starts inside solid with start != end, the first contact is not guaranteed to be reported.
[RU] idCollisionModelManagerLocal::Translation: основная рабочая функция обнаружения столкновений при прямолинейном (поступательном) перемещении. Её вызывают публичные методы перемещения idCollisionModelManager и Contacts(); игровая физика использует их для движения игроков, монстров, предметов и пуль по миру. Входы: перемещение start..end в мировых координатах, модель трассировки (trm + trmAxis) либо NULL/модель нулевого размера для оптимизированной трассировки точки, маска содержимого contentMask поверхностей, с которыми возможно столкновение, и дескриптор коллизионной модели с её размещением в мире (modelOrigin, modelAxis). Выход: *results заполняется самым ранним попаданием (fraction, endpos, endAxis, контакт c); results принадлежит вызывающему коду и сначала обнуляется. Весь расчёт идёт в локальном пространстве коллизионной модели: позиции сдвигаются на -modelOrigin, а если modelAxis повёрнута, модель трассировки и путь поворачиваются на invModelAxis (транспонирование = обратный поворот) вместо поворота всей модели. Переиспользуется одна статическая выровненная на 16 байт cm_traceWork_t tw (статическая, чтобы не занимать большой стек и ради выравнивания), поэтому функция нереентерабельна и не потокобезопасна. Если start точно равен end, выполняется проверка положения через ContentsTrm(). Если trm равен NULL или его габариты нулевого размера по всем осям, включается быстрый путь трассировки точки. Перемещения длиннее CM_MAX_TRACE_DIST (4096 юнитов) для не-точечных трассировок отвергаются (fraction = 0, сообщение в консоль). В режиме сбора контактов (флаг менеджера getContacts, включаемый Contacts()) попадания добавляются через CM_AddContact в массив контактов менеджера, а *results не трогается. Предупреждение оригинального движка (см. CollisionModel.h): если перемещение с start != end начинается внутри твёрдого тела, первое столкновение может быть не найдено.
@param results [EN] output trace structure owned by caller; zeroed at entry, then filled with the best hit (normal mode) or left zeroed in contact mode; [RU] выходная структура трассировки, принадлежит вызывающему; в начале обнуляется, затем заполняется лучшим попаданием (обычный режим) или остаётся обнулённой в режиме контактов.
@param start [EN] movement start point in world space; [RU] начальная точка перемещения в мировых координатах.
@param end [EN] movement end point in world space; [RU] конечная точка перемещения в мировых координатах.
@param trm [EN] trace model shape, or NULL to treat the trace as a point; [RU] форма модели трассировки или NULL, чтобы считать трассировку точкой.
@param trmAxis [EN] orientation of the trace model in world space; [RU] ориентация модели трассировки в мировых координатах.
@param contentMask [EN] bit mask of contents flags (CONTENTS_SOLID, CONTENTS_WATER, ...) the trace may collide with; [RU] битовая маска флагов содержимого (CONTENTS_SOLID, CONTENTS_WATER, ...), с которыми возможно столкновение.
@param model [EN] collision model handle/index into the static models array; [RU] дескриптор/индекс коллизионной модели в статическом массиве models.
@param modelOrigin [EN] position of the collision model in world space; [RU] позиция коллизионной модели в мировых координатах.
@param modelAxis [EN] orientation of the collision model in world space; [RU] ориентация коллизионной модели в мировых координатах.
@return [EN] nothing (results are written to *results or to the static contacts array); [RU] ничего (результат записывается в *results или в статический массив контактов).
===================
*/
void idCollisionModelManagerLocal::Translation( trace_t *results, const idVec3 &start, const idVec3 &end,
										const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
										cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) {

	// [EN] i = generic loop counter (axes, vertices, edges, polygons, contacts); j = inner loop counter (edges of one trace-model polygon while marking used trm polygons); dist = scratch signed distance/projection (dot products for facing polygons and absolute distances of vertices to heart planes); model_rotated = cached flag: modelAxis is not identity; trm_rotated = cached flag: trmAxis is not identity; dir1, dir2 = declared but never used anywhere in the original function (leftover unused locals); dir = scratch vector: rotated trm->offset and edge direction (start - end) when building edge->cross; invModelAxis = transpose (inverse rotation) of modelAxis when the collision model is rotated; tmpAxis = combined rotation trmAxis * invModelAxis used on trace-model polygon planes when both are rotated; poly = pointer iterating tw.polys; edge = pointer iterating tw.edges (1-based); vert = pointer iterating tw.vertices; tw = static 16-byte-aligned (ALIGN16) work structure reused for every translation call; because it is static the function is not reentrant.
	// [RU] i — общий счётчик циклов (оси, вершины, рёбра, полигоны, контакты); j — внутренний счётчик (рёбра одного полигона trm при пометке используемых полигонов); dist — временное знаковое расстояние/проекция (скалярные произведения для обращённых полигонов и абсолютные расстояния вершин до сердечных плоскостей); model_rotated — кэшированный флаг: modelAxis не единичная; trm_rotated — кэшированный флаг: trmAxis не единичная; dir1, dir2 — объявлены, но нигде в оригинальной функции не используются (лишние локальные переменные); dir — временный вектор: повёрнутый trm->offset и направление ребра (start - end) при построении edge->cross; invModelAxis — транспонированная (обратный поворот) modelAxis при повёрнутой коллизионной модели; tmpAxis — совместный поворот trmAxis * invModelAxis для плоскостей полигонов trm, когда повёрнуты обе; poly — указатель для обхода tw.polys; edge — указатель для обхода tw.edges (с единицы); vert — указатель для обхода tw.vertices; tw — статическая выровненная на 16 байт (ALIGN16) рабочая структура, переиспользуемая для каждого вызова Translation; из-за статичности функция нереентерабельна.
	int i, j;
	float dist;
	bool model_rotated, trm_rotated;
	idVec3 dir1, dir2, dir;
	idMat3 invModelAxis, tmpAxis;
	cm_trmPolygon_t *poly;
	cm_trmEdge_t *edge;
	cm_trmVertex_t *vert;
	ALIGN16( static cm_traceWork_t tw );

	// [EN] These three asserts guard against aliasing: *results is zeroed with memset and then start/end/trmAxis are read, so none of them may point into the memory of *results. This check exists only in debug builds (assert compiles away in release).
	// [RU] Эти три assert защищают от наложения памяти: *results обнуляется через memset, а затем читаются start/end/trmAxis, поэтому ни один из них не должен указывать внутрь памяти *results. Проверка есть только в отладочной сборке (в release assert исчезает).
	assert( ((byte *)&start) < ((byte *)results) || ((byte *)&start) >= (((byte *)results) + sizeof( trace_t )) );
	assert( ((byte *)&end) < ((byte *)results) || ((byte *)&end) >= (((byte *)results) + sizeof( trace_t )) );
	assert( ((byte *)&trmAxis) < ((byte *)results) || ((byte *)&trmAxis) >= (((byte *)results) + sizeof( trace_t )) );

	// [EN] Zero the caller's result: fraction becomes 0.0f ("blocked / no movement"), endpos/endAxis are zero and the contact is cleared (type CONTACT_NONE == 0, contents 0, material NULL, normal/dist/point zero). All normal paths below overwrite the relevant fields; an invalid model handle returns it zeroed.
	// [RU] Обнуляем результат вызывающего: fraction становится 0.0f («заблокировано / нет движения»), endpos/endAxis нулевые, контакт очищен (тип CONTACT_NONE == 0, contents 0, material NULL, normal/dist/point нулевые). Все обычные ветки ниже перезаписывают нужные поля; при недопустимом дескрипторе модели функция возвращает его обнулённым.
	memset( results, 0, sizeof( *results ) );

	// [EN] Validate the model handle: it must be >= 0, <= maxModels and <= MAX_SUBMODELS. Original quirk: the code uses ">" rather than ">=" in both upper-bound comparisons, so the handle TRACE_MODEL_HANDLE (== MAX_SUBMODELS, the extra slot reserved for trace-model vs trace-model collisions) passes this range check; the models array has a slot for it. If invalid, print a diagnostic and return with zeroed results. Note MAX_SUBMODELS itself is allowed; maxModels is normally MAX_SUBMODELS once the manager is initialized.
	// [RU] Проверяем дескриптор модели: он должен быть >= 0, <= maxModels и <= MAX_SUBMODELS. Особенность оригинала: в обоих сравнениях сверху используется ">", а не ">=", поэтому дескриптор TRACE_MODEL_HANDLE (== MAX_SUBMODELS, дополнительный слот для столкновений «модель трассировки против модели трассировки») проходит проверку диапазона; для него в массиве models есть слот. При ошибке печатается диагностика и возвращается обнулённый результат. Сам MAX_SUBMODELS разрешён; maxModels обычно равен MAX_SUBMODELS после инициализации менеджера.
	if ( model < 0 || model > MAX_SUBMODELS || model > idCollisionModelManagerLocal::maxModels ) {
		common->Printf("idCollisionModelManagerLocal::Translation: invalid model handle\n");
		return;
	}
	// [EN] The selected slot must contain a loaded collision model; otherwise print a message and return the zeroed result.
	// [RU] В выбранном слоте должна быть загруженная коллизионная модель; иначе печатаем сообщение и возвращаем обнулённый результат.
	if ( !idCollisionModelManagerLocal::models[model] ) {
		common->Printf("idCollisionModelManagerLocal::Translation: invalid model\n");
		return;
	}

	// if case special position test
	// [RU] особый случай: проверка положения (start совпадает с end).
	// [EN] Exact equality of all three coordinates means the trace model does not move: this is a position test ("which contents does the shape overlap right now?"). It is forwarded to ContentsTrm() (which runs a position-test traversal: tw.positionTest = true) and fills results, including contact.c.contents; the function then returns immediately. The comparison is bit-exact per component, with no epsilon.
	// [RU] Точное равенство всех трёх координат означает, что модель трассировки не движется: это проверка положения («какое содержимое форма занимает прямо сейчас?»). Вызов передаётся в ContentsTrm() (выполняет обход в режиме проверки положения: tw.positionTest = true) и заполняет results, включая contact.c.contents; после этого функция сразу возвращает управление. Сравнение побитово точное по каждой компоненте, без эпсилона.
	if ( start[0] == end[0] && start[1] == end[1] && start[2] == end[2] ) {
		idCollisionModelManagerLocal::ContentsTrm( results, start, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
		return;
	}

#ifdef _DEBUG
		// [EN] startsolid = debug-only flag, set to true when the debug check below finds that the starting position already overlaps colliding contents. It is assigned but never read anywhere in the function (a leftover debug variable in the original code; it might have been intended for the final missed-collision check).
		// [RU] startsolid — отладочный флаг, выставляемый в true, если отладочная проверка ниже обнаруживает, что стартовая позиция уже пересекает сталкивающееся содержимое. Он присваивается, но нигде в функции не читается (лишняя отладочная переменная оригинала; возможно, задумывалась для финальной проверки пропущенных столкновений).
	bool startsolid = false;
	// test whether or not stuck to begin with
		// [RU] проверяем, не застряли ли мы в твёрдом теле уже в начале.
	if ( cm_debugCollision.GetBool() ) {
			// [EN] !entered prevents infinite recursion (the debug code calls Contents() and, later in the function, Translation() recursively); !getContacts skips this check during contact collection where *results is unused. Contents(..., -1, ...) tests against ALL contents flags, and & contentMask checks whether any of those belong to the currently traced contents types.
			// [RU] !entered предотвращает бесконечную рекурсию (отладочный код вызывает Contents() и позже в функции Translation() рекурсивно); !getContacts пропускает проверку при сборе контактов, где *results не используется. Contents(..., -1, ...) проверяет ВСЕ флаги содержимого, а & contentMask проверяет, относится ли хоть один из них к искомым типам содержимого.
		if ( !entered && !idCollisionModelManagerLocal::getContacts ) {
			entered = 1;
			// if already messed up to begin with
			// [RU] если уже «испорчено» в самом начале (старт внутри твёрдого тела).
			if ( idCollisionModelManagerLocal::Contents( start, trm, trmAxis, -1, model, modelOrigin, modelAxis ) & contentMask ) {
				startsolid = true;
			}
			entered = 0;
		}
	}
#endif

	// [EN] Start of a new query: increment the manager-wide checkCount. Every polygon, brush, edge and vertex stores in its checkcount field the checkCount value of the last query that touched it; since the counter changed, all those caches are now stale and are reset lazily on first use during this trace (sideSet cleared when checkcount != checkCount). Wraparound of int is not handled specially (original behavior).
	// [RU] Начало нового запроса: увеличиваем общий для менеджера checkCount. Каждый полигон, браш, ребро и вершина хранят в поле checkcount значение checkCount последнего запроса, который их касался; значение счётчика изменилось, поэтому все кэши устарели и сбрасываются лениво при первом обращении в этой трассировке (sideSet очищается, когда checkcount != checkCount). Переполнение int специально не обрабатывается (исходное поведение).
	idCollisionModelManagerLocal::checkCount++;

	// [EN] Initialize the work structure for this query: trace.fraction = 1.0 (no collision, full movement); trace.c.contents = 0 and trace.c.type = CONTACT_NONE (no contact yet). tw.contents = contentMask (surfaces we may hit). isConvex = true (for a point trace it stays true; for a full trm SetupTrm overwrites it with trm->isConvex). rotation = false and positionTest = false (pure translation, not a rotation or stationary position test); quickExit = false (BSP traversal not stopped yet). getContacts/contacts/maxContacts are copied from the manager's static state (set up by Contacts(); otherwise false/NULL/0), numContacts is reset to 0. tw.model points to the collision model. tw.start/tw.end are shifted by -modelOrigin into model-local coordinates (rotation is applied later through invModelAxis); tw.dir = end - start is the full movement vector in that local space.
	// [RU] Инициализируем рабочую структуру для этого запроса: trace.fraction = 1.0 (столкновения нет, полное перемещение); trace.c.contents = 0 и trace.c.type = CONTACT_NONE (контакта ещё нет). tw.contents = contentMask (поверхности, с которыми возможно столкновение). isConvex = true (для трассировки точки так и остаётся true; для полной trm SetupTrm перезаписывает его на trm->isConvex). rotation = false и positionTest = false (чистое перемещение, а не вращение и не проверка неподвижного положения); quickExit = false (обход BSP ещё не остановлен). getContacts/contacts/maxContacts копируются из статического состояния менеджера (заполняются в Contacts(); иначе false/NULL/0), numContacts сбрасывается в 0. tw.model указывает на коллизионную модель. tw.start/tw.end сдвигаются на -modelOrigin в локальные координаты модели (поворот применяется позже через invModelAxis); tw.dir = end - start — полный вектор перемещения в этом локальном пространстве.
	tw.trace.fraction = 1.0f;
	tw.trace.c.contents = 0;
	tw.trace.c.type = CONTACT_NONE;
	tw.contents = contentMask;
	tw.isConvex = true;
	tw.rotation = false;
	tw.positionTest = false;
	tw.quickExit = false;
	tw.getContacts = idCollisionModelManagerLocal::getContacts;
	tw.contacts = idCollisionModelManagerLocal::contacts;
	tw.maxContacts = idCollisionModelManagerLocal::maxContacts;
	tw.numContacts = 0;
	tw.model = idCollisionModelManagerLocal::models[model];
	tw.start = start - modelOrigin;
	tw.end = end - modelOrigin;
	tw.dir = end - start;

	// [EN] Check whether the collision model is rotated. IsRotated() compares the axis matrix against identity with a small epsilon. If rotated, its transpose is the inverse rotation (axis matrices are orthonormal and vectors are row vectors in idlib: v * M rotates v), stored in invModelAxis to bring the trace model and path into model space without touching the model geometry.
	// [RU] Проверяем, повёрнута ли коллизионная модель. IsRotated() сравнивает матрицу осей с единичной с небольшим эпсилоном. Если модель повёрнута, её транспонированная матрица является обратным поворотом (матрицы осей ортонормированы, а векторы в idlib — строковые: v * M поворачивает v), она сохраняется в invModelAxis, чтобы перевести модель трассировки и путь в пространство модели без изменения геометрии самой модели.
	model_rotated = modelAxis.IsRotated();
	if ( model_rotated ) {
		invModelAxis = modelAxis.Transpose();
	}

	// if optimized point trace
	// [RU] если включена оптимизированная трассировка точки.
	// [EN] Optimized point-trace condition: no trace model at all (NULL), or a trace model whose bounding box has zero (or negative) size on every one of the three axes (a degenerate shape equivalent to a point). It then follows a separate fast path that treats the move as a single moving point.
	// [RU] Условие оптимизированной трассировки точки: модели трассировки нет вовсе (NULL) либо её габаритная коробка имеет нулевой (или отрицательный) размер по всем трём осям (вырожденная форма, эквивалентная точке). Далее идёт отдельный быстрый путь, рассматривающий перемещение как движение одной точки.
	if ( !trm || ( trm->bounds[1][0] - trm->bounds[0][0] <= 0.0f &&
					trm->bounds[1][1] - trm->bounds[0][1] <= 0.0f &&
					trm->bounds[1][2] - trm->bounds[0][2] <= 0.0f ) ) {

		if ( model_rotated ) {
			// rotate trace instead of model
			// [RU] поворачиваем трассировку, а не модель.
			tw.start *= invModelAxis;
			tw.end *= invModelAxis;
			tw.dir *= invModelAxis;
		}

		// trace bounds
		// [RU] габариты трассировки.
		// [EN] Build the swept bounds of the moving point: for each axis the smaller of start/end minus CM_BOX_EPSILON (1.0 world unit) becomes the minimum and the larger plus CM_BOX_EPSILON becomes the maximum. tw.extents is set to CM_BOX_EPSILON on all axes (half-extent of a point volume for the BSP slab test) and tw.size is zeroed because a point has no geometric extent.
		// [RU] Строим заметаемые габариты движущейся точки: по каждой оси меньшее из start/end минус CM_BOX_EPSILON (1.0 мирового юнита) становится минимумом, а большее плюс CM_BOX_EPSILON — максимумом. tw.extents по всем осям задаётся равным CM_BOX_EPSILON (полуэкстент точечного объёма для проверки слоя в BSP), а tw.size обнуляется, так как у точки нет геометрического размера.
		for ( i = 0; i < 3; i++ ) {
			if ( tw.start[i] < tw.end[i] ) {
				tw.bounds[0][i] = tw.start[i] - CM_BOX_EPSILON;
				tw.bounds[1][i] = tw.end[i] + CM_BOX_EPSILON;
			}
			else {
				tw.bounds[0][i] = tw.end[i] - CM_BOX_EPSILON;
				tw.bounds[1][i] = tw.start[i] + CM_BOX_EPSILON;
			}
		}
		tw.extents[0] = tw.extents[1] = tw.extents[2] = CM_BOX_EPSILON;
		tw.size.Zero();

		// setup trace heart planes
		// [RU] строим сердечные плоскости трассировки.
		idCollisionModelManagerLocal::SetupTranslationHeartPlanes( &tw );
		// [EN] For a point trace the maximum allowed distance from each heart plane is just CM_BOX_EPSILON, because the trace model has no vertices other than the point itself (which lies in both planes through tw.start, so the true max distance is zero plus the box epsilon).
		// [RU] Для трассировки точки максимально допустимое расстояние до каждой сердечной плоскости равно просто CM_BOX_EPSILON, так как у модели трассировки нет вершин, кроме самой точки (она лежит в обеих плоскостях через tw.start, поэтому истинный максимум равен нулю плюс box-эпсилон).
		tw.maxDistFromHeartPlane1 = CM_BOX_EPSILON;
		tw.maxDistFromHeartPlane2 = CM_BOX_EPSILON;
		// collision with single point
		// [RU] столкновение с одной точкой.
		// [EN] The point trace is represented as a trace model with exactly one vertex (index 0): its start position tw.start, end position start + dir, and Pluecker coordinates of the movement ray; it has zero edges and zero polygons, and pointTrace = true selects the optimized point testing code (TranslatePointThroughPolygon).
		// [RU] Трассировка точки представляется моделью трассировки ровно с одной вершиной (индекс 0): её начальная позиция tw.start, конечная start + dir и координаты Плюккера луча движения; рёбер и полигонов нет, а pointTrace = true включает оптимизированный код проверки точки (TranslatePointThroughPolygon).
		tw.numVerts = 1;
		tw.vertices[0].p = tw.start;
		tw.vertices[0].endp = tw.vertices[0].p + tw.dir;
		tw.vertices[0].pl.FromRay( tw.vertices[0].p, tw.dir );
		tw.numEdges = tw.numPolys = 0;
		tw.pointTrace = true;
		// trace through the model
		// [RU] трассируем через модель.
		idCollisionModelManagerLocal::TraceThroughModel( &tw );
		// store results
		// [RU] сохраняем результаты.
		*results = tw.trace;
		results->endpos = start + results->fraction * (end - start);
		// [EN] A point has no orientation, so endAxis is always set to the identity matrix here (original behavior: trmAxis is ignored for point traces). endpos is interpolated in world space along start..end by the resulting fraction.
		// [RU] У точки нет ориентации, поэтому endAxis здесь всегда задаётся единичной матрицей (исходное поведение: trmAxis для точечной трассировки игнорируется). endpos интерполируется в мировых координатах вдоль start..end по полученной доле.
		results->endAxis = mat3_identity;

		if ( results->fraction < 1.0f ) {
			// rotate trace plane normal if there was a collision with a rotated model
			// [RU] поворачиваем нормаль плоскости трассировки, если было столкновение с повёрнутой моделью.
			// [EN] Convert the contact from model-local space to world space: normal and point are rotated by modelAxis (inverse of the invModelAxis used inside; idlib row-vector convention), then point is shifted by modelOrigin and dist is adjusted by modelOrigin * normal so that the plane equation dot(normal, x) = dist stays valid relative to the world origin.
			// [RU] Переводим контакт из локального пространства модели в мировое: normal и point поворачиваются на modelAxis (обратный к использованному внутри invModelAxis; векторно-матричное соглашение idlib), затем point сдвигается на modelOrigin, а dist корректируется на modelOrigin * normal, чтобы уравнение плоскости dot(normal, x) = dist оставалось верным относительно мирового начала координат.
			if ( model_rotated ) {
				results->c.normal *= modelAxis;
				results->c.point *= modelAxis;
			}
			results->c.point += modelOrigin;
			results->c.dist += modelOrigin * results->c.normal;
		}
		// [EN] Publish how many contacts were collected to the manager static numContacts (read by Contacts(); 0 in normal mode where no contacts are collected).
		// [RU] Публикуем в статическое поле менеджера numContacts, сколько контактов собрано (его читает Contacts(); в обычном режиме, где контакты не собираются, это 0).
		idCollisionModelManagerLocal::numContacts = tw.numContacts;
		return;
	}

	// the trace fraction is too inaccurate to describe translations over huge distances
	// [RU] доля трассировки слишком неточна для описания перемещений на огромные расстояния.
	// [EN] This guard runs only for full trace models, after the point-trace branch above, so point traces are not distance-limited (as noted in CollisionModel.h). Any non-point move whose squared length exceeds CM_MAX_TRACE_DIST^2 (4096^2 world units) is rejected outright.
	// [RU] Эта проверка выполняется только для полноценных моделей трассировки, после ветки точки выше, поэтому для точечных трассировок ограничения по дистанции нет (как указано в CollisionModel.h). Любое не-точечное перемещение, квадрат длины которого превышает CM_MAX_TRACE_DIST^2 (4096^2 мировых юнитов), сразу отвергается.
	if ( tw.dir.LengthSqr() > Square( CM_MAX_TRACE_DIST ) ) {
		results->fraction = 0.0f;
		results->endpos = start;
		results->endAxis = trmAxis;
		results->c.normal = vec3_origin;
		results->c.material = NULL;
		results->c.point = start;
		// [EN] If a render world exists (session->rw is non-NULL, i.e. not during dedicated-server or early startup without rendering), draw the rejected movement as a red debug arrow so it is visible in-game; then print a console message. Contact fields stay as zeroed by memset (type CONTACT_NONE, contents 0, normal zero, material NULL, dist 0, point = start via assignment above).
		// [RU] Если существует render world (session->rw не NULL, то есть это не выделенный сервер и не ранний этап запуска без рендера), рисуем отвергнутое перемещение красной отладочной стрелкой, чтобы его было видно в игре; затем печатаем сообщение в консоль. Поля контакта остаются обнулёнными из memset (тип CONTACT_NONE, contents 0, normal нулевая, material NULL, dist 0, point = start после присваивания выше).
		if ( session->rw ) {
			session->rw->DebugArrow( colorRed, start, end, 1 );
		}
		common->Printf( "idCollisionModelManagerLocal::Translation: huge translation\n" );
		return;
	}

	// [EN] From here on a full trace model is processed: for the point-trace branch already returned, so only full trace models arrive here; pointTrace is cleared and the previously used tw.size bounds are reset before recomputing the transformed geometry.
	// [RU] Далее обрабатывается полноценная модель трассировки: ветка точки уже вернула управление, сюда попадают только полные модели; pointTrace сбрасывается, а ранее использованные габариты tw.size очищаются перед пересчётом преобразованной геометрии.
	tw.pointTrace = false;
	tw.size.Clear();

	// setup trm structure
	// [RU] копируем структуру модели трассировки в рабочую.
	idCollisionModelManagerLocal::SetupTrm( &tw, trm );

	trm_rotated = trmAxis.IsRotated();

	// calculate vertex positions
	// [RU] вычисляем позиции вершин.
	if ( trm_rotated ) {
		for ( i = 0; i < tw.numVerts; i++ ) {
			// rotate trm around the start position
			// [RU] поворачиваем модель трассировки вокруг начальной позиции.
			tw.vertices[i].p *= trmAxis;
		}
	}
	for ( i = 0; i < tw.numVerts; i++ ) {
		// set trm at start position
		// [RU] помещаем модель трассировки в начальную позицию.
		tw.vertices[i].p += tw.start;
	}
	if ( model_rotated ) {
		for ( i = 0; i < tw.numVerts; i++ ) {
			// rotate trm around model instead of rotating the model
			// [RU] поворачиваем модель трассировки относительно модели вместо поворота самой модели.
			tw.vertices[i].p *= invModelAxis;
		}
	}

	// add offset to start point
	// [RU] добавляем смещение к начальной точке.
	if ( trm_rotated ) {
	// [EN] trm->offset is the vector from the trace model's reference point to the center of its geometry (e.g. center of box bounds; see idTraceModel::SetupBox). If the trm is rotated, the offset is rotated by trmAxis first. The vertices above were placed using trm->verts (which already include the geometry coordinates relative to the reference point), so only the trace path start/end are shifted here: the path now runs through the shape's center.
	// [RU] trm->offset — вектор от опорной точки модели трассировки к центру её геометрии (например, центру габаритов коробки; см. idTraceModel::SetupBox). Если trm повёрнута, смещение сначала поворачивается на trmAxis. Вершины выше расставлены по trm->verts (в них уже заложены координаты геометрии относительно опорной точки), поэтому здесь сдвигаются только начало/конец пути трассировки: теперь путь проходит через центр формы.
		dir = trm->offset * trmAxis;
		tw.start += dir;
		tw.end += dir;
	} else {
		tw.start += trm->offset;
		tw.end += trm->offset;
	}
	if ( model_rotated ) {
		// rotate trace instead of model
		// [RU] поворачиваем трассировку, а не модель.
		tw.start *= invModelAxis;
		tw.end *= invModelAxis;
		tw.dir *= invModelAxis;
	}

	// rotate trm polygon planes
	// [RU] поворачиваем плоскости полигонов модели трассировки.
	// [EN] Four orientation cases for the trace-model polygon planes: (1) both rotated -> rotate by tmpAxis = trmAxis * invModelAxis; (2) only the trace model rotated -> trmAxis; (3) only the collision model rotated -> invModelAxis; (4) neither -> planes from SetupTrm are already in the right frame. Original style: the first condition uses bitwise & on two bools instead of && (works here because values are 0/1 bools).
	// [RU] Четыре случая ориентации плоскостей полигонов модели трассировки: (1) повёрнуты обе -> на tmpAxis = trmAxis * invModelAxis; (2) повёрнута только модель трассировки -> trmAxis; (3) повёрнута только коллизионная модель -> invModelAxis; (4) не повёрнута ни одна -> плоскости из SetupTrm уже в нужной системе. Особенность стиля оригинала: первое условие использует побитовое & для двух bool вместо && (здесь работает, потому что bool равны 0/1).
	if ( trm_rotated & model_rotated ) {
		tmpAxis = trmAxis * invModelAxis;
		for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
			poly->plane *= tmpAxis;
		}
	} else if ( trm_rotated ) {
		for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
			poly->plane *= trmAxis;
		}
	} else if ( model_rotated ) {
		for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
			poly->plane *= invModelAxis;
		}
	}

	// setup trm polygons
	// [RU] настраиваем полигоны модели трассировки.
	for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
		// if the trm poly plane is facing in the movement direction
		// [RU] если плоскость полигона модели трассировки обращена в направлении движения.
		// [EN] A polygon can be the first thing hit only if its outward normal points along the motion (dot(plane.normal, tw.dir) > 0): these are the leading faces of the convex trace model. For a non-convex trace model polygons parallel to the motion (dist == 0.0f) are also included because concave geometry may still collide with them.
		// [RU] Полигон может первым принять удар, только если его внешняя нормаль направлена по движению (dot(plane.normal, tw.dir) > 0): это передние грани выпуклой модели трассировки. Для невыпуклой модели трассировки дополнительно включаются полигоны, параллельные движению (dist == 0.0f), так как вогнутая геометрия всё ещё может с ними столкнуться.
		dist = poly->plane.Normal() * tw.dir;
		if ( dist > 0.0f || ( !trm->isConvex && dist == 0.0f ) ) {
			// this trm poly and it's edges and vertices need to be used for collision
			// [RU] этот полигон trm, его рёбра и вершины должны участвовать в обнаружении столкновений.
			// [EN] Mark the polygon and every edge (abs index: edges are 1-based, the sign in poly->edges encodes direction) and both endpoint vertices of every edge as "used"; unused polygons/edges/vertices are ignored in the rest of this trace.
			// [RU] Помечаем полигон и каждое его ребро (индекс по модулю: рёбра нумеруются с 1, знак в poly->edges кодирует направление), а также обе концевые вершины каждого ребра как «используемые»; неиспользуемые полигоны/рёбра/вершины в остальной части этой трассировки игнорируются.
			poly->used = true;
			for ( j = 0; j < poly->numEdges; j++ ) {
				edge = &tw.edges[abs( poly->edges[j] )];
				edge->used = true;
				tw.vertices[edge->vertexNum[0]].used = true;
				tw.vertices[edge->vertexNum[1]].used = true;
			}
		}
	}

	// setup trm vertices
	// [RU] настраиваем вершины модели трассировки.
	for ( vert = tw.vertices, i = 0; i < tw.numVerts; i++, vert++ ) {
		// [EN] Only "used" vertices are prepared; unused vertices have no valid movement line or end position and are skipped everywhere later.
		// [RU] Готовятся только «используемые» вершины; у неиспользуемых вершин нет корректной линии движения и конечной позиции, и далее они везде пропускаются.
		if ( !vert->used ) {
			continue;
		}
		// get axial trm size after rotations
		// [RU] получаем осевые габариты модели трассировки после поворотов.
		// [EN] tw.size accumulates the bounding box of vertex offsets relative to tw.start: AddPoint expands bounds so size[0][axis] becomes the minimum (negative) offset and size[1][axis] the maximum (positive) offset.
		// [RU] tw.size накапливает габаритную коробку смещений вершин относительно tw.start: AddPoint расширяет границы, так что size[0][axis] становится минимальным (отрицательным) смещением, а size[1][axis] — максимальным (положительным).
		tw.size.AddPoint( vert->p - tw.start );
		// calculate the end position of each vertex for a full trace
		// [RU] вычисляем конечную позицию каждой вершины для полного перемещения.
		vert->endp = vert->p + tw.dir;
		// pluecker coordinate for vertex movement line
		// [RU] координаты Плюккера линии движения вершины.
		vert->pl.FromRay( vert->p, tw.dir );
	}

	// setup trm edges
	// [RU] настраиваем рёбра модели трассировки.
	// [EN] Edges are 1-based (index 0 is unused as in idTraceModel), so the loop starts at tw.edges + 1; unused edges are skipped.
	// [RU] Рёбра нумеруются с 1 (индекс 0 не используется, как и в idTraceModel), поэтому цикл начинается с tw.edges + 1; неиспользуемые рёбра пропускаются.
	for ( edge = tw.edges + 1, i = 1; i <= tw.numEdges; i++, edge++ ) {
		if ( !edge->used ) {
			continue;
		}
		// edge start, end and pluecker coordinate
		// [RU] начало, конец и координаты Плюккера ребра.
		edge->start = tw.vertices[edge->vertexNum[0]].p;
		edge->end = tw.vertices[edge->vertexNum[1]].p;
		edge->pl.FromLine( edge->start, edge->end );
		// calculate normal of plane through movement plane created by the edge
		// [RU] вычисляем нормаль плоскости, образованной движением ребра.
		// [EN] `dir` is temporarily reused as the edge direction vector (start - end). The three component products of that direction with tw.dir are stored in edge->cross[0..2] (a permuted cross-product layout; see the cm_trmEdge_t::cross comment). TranslateEdgeThroughEdge combines these values with the polygon edge's Pluecker coordinates to obtain the denominator d of the crossing fraction.
		// [RU] `dir` временно переиспользуется как вектор направления ребра (start - end). Три попарных произведения этого направления с tw.dir сохраняются в edge->cross[0..2] (переставленная раскладка векторного произведения; см. комментарий к cm_trmEdge_t::cross). TranslateEdgeThroughEdge комбинирует эти значения с координатами Плюккера ребра полигона, получая знаменатель d доли пересечения.
		dir = edge->start - edge->end;
		edge->cross[0] = dir[0] * tw.dir[1] - dir[1] * tw.dir[0];
		edge->cross[1] = dir[0] * tw.dir[2] - dir[2] * tw.dir[0];
		edge->cross[2] = dir[1] * tw.dir[2] - dir[2] * tw.dir[1];
		// bit for vertex sidedness bit cache
		// [RU] номер бита для кэша сторон вершин.
		// [EN] bitNum = i (the 1-based edge index) is the bit position used in vertex->side / vertex->sideSet to cache on which side of this trace-model edge each collision-model vertex passes (see CM_SetVertexSidedness). Using the edge index (1..numEdges <= 32) fits into unsigned long bit fields.
		// [RU] bitNum = i (номер ребра с 1) — позиция бита в vertex->side / vertex->sideSet для кэширования того, по какую сторону от этого ребра trm проходит каждая вершина коллизионной модели (см. CM_SetVertexSidedness). Использование номера ребра (1..numEdges <= 32) помещается в битовые поля unsigned long.
		edge->bitNum = i;
	}

	// set trm plane distances
	// [RU] задаём расстояния плоскостей модели трассировки.
	for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
		if ( poly->used ) {
			// [EN] Fit the polygon plane distance through the start vertex of the polygon's first edge, so the rotated/transformed plane matches the current vertex positions (its normal was already set in SetupTrm and rotated above).
			// [RU] Подгоняем расстояние плоскости полигона через начальную вершину его первого ребра, чтобы повёрнутая/преобразованная плоскость соответствовала текущим позициям вершин (нормаль уже была задана в SetupTrm и повёрнута выше).
			poly->plane.FitThroughPoint( tw.edges[abs(poly->edges[0])].start );
		}
	}

	// bounds for full trace, a little bit larger for epsilons
	// [RU] габариты полной трассировки, немного увеличенные под эпсилоны.
	// [EN] Swept AABB of the full trace: for each axis the minimum is the earlier of start/end plus size[0] (negative offset) minus CM_BOX_EPSILON, and the maximum is the later of start/end plus size[1] (positive offset) plus CM_BOX_EPSILON. extents[i] stores the larger absolute extent of the two sides on that axis plus CM_BOX_EPSILON; the axial BSP traversal uses extents as the half-width of the moving trace volume along split axes.
	// [RU] Заметаемый AABB полной трассировки: по каждой оси минимум — более ранняя из start/end плюс size[0] (отрицательное смещение) минус CM_BOX_EPSILON, максимум — более поздняя из start/end плюс size[1] (положительное смещение) плюс CM_BOX_EPSILON. extents[i] хранит больший по модулю экстент из двух сторон по этой оси плюс CM_BOX_EPSILON; обход осевого BSP использует extents как полуширину движущегося объёма трассировки вдоль осей разбиения.
	for ( i = 0; i < 3; i++ ) {
		if ( tw.start[i] < tw.end[i] ) {
			tw.bounds[0][i] = tw.start[i] + tw.size[0][i] - CM_BOX_EPSILON;
			tw.bounds[1][i] = tw.end[i] + tw.size[1][i] + CM_BOX_EPSILON;
		} else {
			tw.bounds[0][i] = tw.end[i] + tw.size[0][i] - CM_BOX_EPSILON;
			tw.bounds[1][i] = tw.start[i] + tw.size[1][i] + CM_BOX_EPSILON;
		}
		if ( idMath::Fabs( tw.size[0][i] ) > idMath::Fabs( tw.size[1][i] ) ) {
			tw.extents[i] = idMath::Fabs( tw.size[0][i] ) + CM_BOX_EPSILON;
		} else {
			tw.extents[i] = idMath::Fabs( tw.size[1][i] ) + CM_BOX_EPSILON;
		}
	}

	// setup trace heart planes
	// [RU] строим сердечные плоскости трассировки.
	idCollisionModelManagerLocal::SetupTranslationHeartPlanes( &tw );
	tw.maxDistFromHeartPlane1 = 0;
	tw.maxDistFromHeartPlane2 = 0;
	// calculate maximum trm vertex distance from both heart planes
	// [RU] вычисляем максимальное расстояние вершин trm до обеих сердечных плоскостей.
	// [EN] Only used vertices matter; for each one the absolute distance to heartPlane1 and heartPlane2 is computed and the maximum is kept. A polygon farther from either heart plane than this maximum cannot be touched by the trace model during this translation and is culled in TranslateTrmThroughPolygon.
	// [RU] Учитываются только используемые вершины; для каждой вычисляется абсолютное расстояние до heartPlane1 и heartPlane2, и максимум сохраняется. Полигон, находящийся дальше от любой сердечной плоскости, чем этот максимум, не может быть задет моделью трассировки за это перемещение и отсекается в TranslateTrmThroughPolygon.
	for ( vert = tw.vertices, i = 0; i < tw.numVerts; i++, vert++ ) {
		if ( !vert->used ) {
			continue;
		}
		dist = idMath::Fabs( tw.heartPlane1.Distance( vert->p ) );
		if ( dist > tw.maxDistFromHeartPlane1 ) {
			tw.maxDistFromHeartPlane1 = dist;
		}
		dist = idMath::Fabs( tw.heartPlane2.Distance( vert->p ) );
		if ( dist > tw.maxDistFromHeartPlane2 ) {
			tw.maxDistFromHeartPlane2 = dist;
		}
	}
	// for epsilons
	// [RU] добавка на эпсилоны.
	tw.maxDistFromHeartPlane1 += CM_BOX_EPSILON;
	tw.maxDistFromHeartPlane2 += CM_BOX_EPSILON;

	// trace through the model
	// [RU] трассируем через модель.
	idCollisionModelManagerLocal::TraceThroughModel( &tw );

	// if we're getting contacts
	// [RU] если собираем контактные точки.
	if ( tw.getContacts ) {
		// move all contacts to world space
		// [RU] переводим все контакты в мировое пространство.
		// [EN] Each contact added by CM_AddContact was stored in model-local space: first rotate normal and point by modelAxis if the model was rotated, then (only if modelOrigin is non-zero) shift point by modelOrigin and adjust dist by modelOrigin * normal. In contact mode *results is not filled; only the manager static numContacts is published to the count collected in tw.numContacts.
		// [RU] Каждый контакт, добавленный CM_AddContact, хранился в локальном пространстве модели: сначала normal и point поворачиваются на modelAxis, если модель повёрнута, затем (только при ненулевом modelOrigin) point сдвигается на modelOrigin, а dist корректируется на modelOrigin * normal. В режиме контактов *results не заполняется; в статическое поле менеджера numContacts публикуется количество, собранное в tw.numContacts.
		if ( model_rotated ) {
			for ( i = 0; i < tw.numContacts; i++ ) {
				tw.contacts[i].normal *= modelAxis;
				tw.contacts[i].point *= modelAxis;
			}
		}
		if ( modelOrigin != vec3_origin ) {
			for ( i = 0; i < tw.numContacts; i++ ) {
				tw.contacts[i].point += modelOrigin;
				tw.contacts[i].dist += modelOrigin * tw.contacts[i].normal;
			}
		}
		idCollisionModelManagerLocal::numContacts = tw.numContacts;
	} else {
		// store results
		// [RU] сохраняем результаты.
		// [EN] Normal (non-contact) result: copy the best trace, compute the world-space end position by interpolating start..end with fraction, and set endAxis = trmAxis (pure translation does not change orientation). The contact fields in results->c are still in model-local space and are converted to world space below when fraction < 1.0.
		// [RU] Обычный (не контактный) результат: копируем лучшую трассировку, вычисляем конечную позицию в мире интерполяцией start..end по fraction и задаём endAxis = trmAxis (поступательное перемещение не меняет ориентацию). Поля контакта в results->c всё ещё в локальном пространстве модели и преобразуются в мировое ниже при fraction < 1.0.
		*results = tw.trace;
		results->endpos = start + results->fraction * ( end - start );
		results->endAxis = trmAxis;

		if ( results->fraction < 1.0f ) {
			// if the fraction is tiny the actual movement could end up zero
			// [RU] если доля очень мала, фактическое перемещение может получиться нулевым.
			// [EN] If fraction > 0 but endpos compares equal to start within idVec3::Compare's default epsilon, the movement is effectively zero: fraction is snapped to 0 so callers never see a tiny non-zero fraction with an unchanged position.
			// [RU] Если fraction > 0, но endpos в пределах стандартного эпсилона idVec3::Compare совпадает со start, перемещение фактически нулевое: fraction прижимается к 0, чтобы вызывающий код не получил крошечную ненулевую долю при неизменившейся позиции.
			if ( results->fraction > 0.0f && results->endpos.Compare( start ) ) {
				results->fraction = 0.0f;
			}
			// rotate trace plane normal if there was a collision with a rotated model
			// [RU] поворачиваем нормаль плоскости трассировки, если было столкновение с повёрнутой моделью.
			// [EN] Same model-local to world conversion of the contact as in the point-trace branch: rotate normal and point by modelAxis when the model is rotated, then shift point by modelOrigin and add modelOrigin * normal to dist so the contact plane is expressed relative to the world origin.
			// [RU] То же преобразование контакта из локального пространства модели в мировое, что и в ветке точки: при повёрнутой модели поворачиваем normal и point на modelAxis, затем сдвигаем point на modelOrigin и прибавляем modelOrigin * normal к dist, чтобы плоскость контакта была выражена относительно мирового начала координат.
			if ( model_rotated ) {
				results->c.normal *= modelAxis;
				results->c.point *= modelAxis;
			}
			results->c.point += modelOrigin;
			results->c.dist += modelOrigin * results->c.normal;
		}
	}

/*
	[EN] Debug-only sanity check (compiled under _DEBUG and controlled by cvar cm_debugCollision, default 0): runs after the result is formed, and only if the trace did not start inside solid (startsolid still unused) and we are not collecting contacts (getContacts false). It calls Contents() at results->endpos with content mask -1; if that reports any contents overlapping contentMask, the trace model ended up stuck inside a solid, meaning a collision was missed. Then it calls Contents() once more (so a debugger breakpoint can inspect why the trm is stuck) and re-runs Translation() into a local trace_t tr to reproduce the failing case. The recursive Translation() skips this debug block because entered == 1; after the check entered is reset to 0.
	[RU] Отладочная проверка (компилируется при _DEBUG и управляется cvar-переменной cm_debugCollision, по умолчанию 0): выполняется после формирования результата и только если трассировка не начиналась внутри твёрдого тела (startsolid при этом не используется) и мы не собираем контакты (getContacts == false). Вызывается Contents() в results->endpos с маской содержимого -1; если он возвращает содержимое, пересекающееся с contentMask, модель трассировки оказалась застрявшей в твёрдом теле, то есть столкновение было пропущено. Затем Contents() вызывается ещё раз (чтобы отладчик/точка останова могли разобраться, почему trm застряла), и повторно запускается Translation() в локальную trace_t tr для воспроизведения ошибки. Рекурсивный Translation() пропускает этот отладочный блок, так как entered == 1; после проверки entered сбрасывается в 0.
*/
#ifdef _DEBUG
	// test for missed collisions
		// [RU] проверка пропущенных столкновений.
	if ( cm_debugCollision.GetBool() ) {
		if ( !entered && !idCollisionModelManagerLocal::getContacts ) {
			entered = 1;
			// if the trm is stuck in the model
			// [RU] если модель трассировки застряла в модели.
			// [EN] Contents(..., -1, ...) uses contents mask -1, meaning all contents flags; if its result ANDed with contentMask is non-zero, the final position is inside a solid/volume of a type we were tracing against. (A non-zero result triggers the diagnostic block below.)
			// [RU] Contents(..., -1, ...) использует маску содержимого -1, то есть все флаги содержимого; если её результат, умноженный побитово на contentMask, ненулевой, конечная позиция находится внутри твёрдого тела/объёма того типа, с которым велась трассировка. (Ненулевой результат запускает диагностический блок ниже.)
			if ( idCollisionModelManagerLocal::Contents( results->endpos, trm, trmAxis, -1, model, modelOrigin, modelAxis ) & contentMask ) {
				// [EN] tr = scratch trace result for the diagnostic recursive Translation() call; its value is intentionally never read in the original code (it exists to reproduce the missed collision under a debugger).
				// [RU] tr — черновая структура результата для диагностического рекурсивного вызова Translation(); её значение в оригинале намеренно нигде не читается (существует, чтобы воспроизвести пропущенное столкновение под отладчиком).
				trace_t tr;

				// test where the trm is stuck in the model
				// [RU] проверяем, где именно модель трассировки застряла в модели.
				idCollisionModelManagerLocal::Contents( results->endpos, trm, trmAxis, -1, model, modelOrigin, modelAxis );
				// re-run collision detection to find out where it failed
				// [RU] повторно запускаем обнаружение столкновений, чтобы выяснить, где оно ошиблось.
				// [EN] Because entered == 1, this recursive Translation() skips its own debug sections; the call exists so a missed collision can be reproduced under a debugger. The call uses the original world-space start/end/trm/trmAxis/contentMask/model/modelOrigin/modelAxis arguments.
				// [RU] Поскольку entered == 1, этот рекурсивный вызов Translation() пропускает собственные отладочные секции; вызов нужен, чтобы пропущенное столкновение можно было воспроизвести под отладчиком. Используются исходные аргументы start/end/trm/trmAxis/contentMask/model/modelOrigin/modelAxis в мировых координатах.
				idCollisionModelManagerLocal::Translation( &tr, start, end, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
			}
			entered = 0;
		}
	}
#endif
}
