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

	[EN] File overview: "contents" queries and the "position test" helpers used
	     by the collision model manager. Contents answers the question "which
	     contents flags (solid, water, monster clip, ...) are at this point or
	     overlap this trace model?" without moving anything.
	     TestTrmVertsInBrush and TestTrmInPolygon are helpers for the special
	     position-test trace (tw->positionTest): they check whether a trace
	     model already touches a brush or a polygon at the very start of a move.

	[RU] Обзор файла: запросы «содержимого» (contents) и вспомогательные
	     функции «проверки позиции» (position test), используемые менеджером
	     коллизионных моделей. Contents отвечает на вопрос «какие флаги
	     содержимого (твёрдое тело, вода, monster clip, ...) находятся в этой
	     точке или пересекаются с этой моделью трассировки?», ничего не двигая.
	     TestTrmVertsInBrush и TestTrmInPolygon — помощники специальной
	     трассировки «проверка позиции» (tw->positionTest): они проверяют, не
	     касается ли модель трассировки браша или полигона уже в самом начале
	     движения.
	     Исходное описание «Trace model vs. polygonal model collision detection»
	     переводится как «Обнаружение столкновений модели трассировки с
	     полигональной моделью».

	[EN] Glossary:
	     - trace model (trm) — a simple convex shape (box, cylinder, capsule,
	       convex hull) that is moved through the world;
	     - brush — a convex solid defined by planes (map walls, crates, ...);
	     - polygon — one face of a collision model;
	     - contents flags — a bit mask describing what a space is made of
	       (CONTENTS_SOLID, CONTENTS_WATER, ...);
	     - checkCount — a global counter incremented for every query; each
	       brush/polygon remembers the counter value of the last query that
	       touched it in its checkcount field, so it is tested at most once
	       per query (if checkcount == checkCount it was already handled);
	     - Pluecker coordinates (pl) — 6 numbers describing a 3D line; their
	       permuted inner product tells on which side of one line another
	       line passes.

	[RU] Словарик:
	     - модель трассировки (trm) — простая выпуклая форма (коробка,
	       цилиндр, капсула, выпуклая оболочка), которую двигают по миру;
	     - браш (brush) — выпуклое твёрдое тело, заданное плоскостями (стены
	       карты, ящики, ...);
	     - полигон — одна грань коллизионной модели;
	     - флаги содержимого — битовая маска, описывающая, из чего состоит
	       пространство (CONTENTS_SOLID, CONTENTS_WATER, ...);
	     - checkCount — глобальный счётчик, увеличиваемый на каждый запрос;
	       каждый браш/полигон помнит в поле checkcount значение счётчика
	       последнего запроса, поэтому проверяется не более раза за запрос
	       (если checkcount == checkCount — его уже обработали);
	     - координаты Плюккера (pl) — 6 чисел, описывающих 3D-прямую; их
	       переставленное скалярное произведение показывает, по какую сторону
	       от одной прямой проходит другая.

===============================================================================
*/
#include "../idlib/precompiled.h"
#pragma hdrstop

#include "CollisionModel_local.h"

/*
===============================================================================

Contents test

===============================================================================
*/

/*
===============================================================================

	[RU] Проверка содержимого (Contents test)

===============================================================================
*/
/*
================
idCollisionModelManagerLocal::TestTrmVertsInBrush

  returns true if any of the trm vertices is inside the brush
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::TestTrmVertsInBrush: returns true if any vertex of the trace model (stored in tw->vertices) lies inside brush b. A point is inside a convex brush when its signed distance to every brush plane is negative (the front side of each plane points outside the brush). On success tw->trace is filled with a contact at fraction 0 (the move is blocked immediately) using the plane closest to the vertex. checkcount makes each brush be tested at most once per query because the same brush can be referenced by several nodes of the BSP tree.
[RU] idCollisionModelManagerLocal::TestTrmVertsInBrush: возвращает true, если хоть одна вершина модели трассировки (из tw->vertices) лежит внутри браша b. Точка внутри выпуклого браша, когда её знаковое расстояние до каждой плоскости браша отрицательно (лицевая сторона каждой плоскости смотрит наружу). При попадании tw->trace заполняется контактом при fraction = 0 (движение блокируется сразу) с использованием плоскости, ближайшей к вершине. checkcount гарантирует, что каждый браш проверяется не более раза за запрос, так как на один браш могут ссылаться несколько узлов BSP-дерева.
@param tw [EN] Trace work state: trace model vertices, trace bounds, contents mask and the result trace.
          [RU] Рабочее состояние трассировки: вершины модели трассировки, её границы, маска содержимого и результирующая трассировка.
@param b  [EN] Brush to test against.
          [RU] Браш, с которым проверяется пересечение.
@return [EN] true if a trace model vertex is inside the brush (tw->trace holds a CONTACT_TRMVERTEX contact); false otherwise.
        [RU] true, если вершина модели трассировки внутри браша (tw->trace содержит контакт CONTACT_TRMVERTEX); иначе false.
===================
*/
bool idCollisionModelManagerLocal::TestTrmVertsInBrush( cm_traceWork_t *tw, cm_brush_t *b ) {
	// [EN] i = brush plane counter; j = trace model vertex counter; numVerts = how many vertices to test (1 for a point trace); bestPlane = index of the plane with the largest (closest to zero) negative distance.
	// [RU] i — счётчик плоскостей браша; j — счётчик вершин модели трассировки; numVerts — сколько вершин проверять (1 для точечной трассировки); bestPlane — индекс плоскости с наибольшим (ближайшим к нулю) отрицательным расстоянием.
	int i, j, numVerts, bestPlane;
	// [EN] d = signed distance from the current vertex to the current plane (negative = inside side); bestd = best (maximum) of those negative distances found so far.
	// [RU] d — знаковое расстояние от текущей вершины до текущей плоскости (отрицательное = внутренняя сторона); bestd — лучшее (максимальное) из найденных отрицательных расстояний.
	float d, bestd;
	// [EN] Pointer to the position of the trace model vertex currently being tested.
	// [RU] Указатель на позицию проверяемой вершины модели трассировки.
	idVec3 *p;

	// [EN] This brush was already tested during the current query, so skip it (the earlier test would have set the trace if needed).
	// [RU] Этот браш уже проверялся в текущем запросе, поэтому пропускаем его (предыдущая проверка уже установила бы trace, если было нужно).
	if ( b->checkcount == idCollisionModelManagerLocal::checkCount ) {
		return false;
	}
	// [EN] Remember that the brush has been tested in this query.
	// [RU] Запоминаем, что браш проверен в этом запросе.
	b->checkcount = idCollisionModelManagerLocal::checkCount;

	// [EN] The brush contains none of the contents types we are looking for (bit mask intersection is empty).
	// [RU] Браш не содержит ни одного из типов содержимого, которые мы ищем (пересечение битовых масок пусто).
	if ( !(b->contents & tw->contents) ) {
		return false;
	}

	// if the brush bounds don't intersect the trace bounds
	// [RU] Если габаритные коробки браша и трассировки не пересекаются — браш не может содержать вершины.
	if ( !b->bounds.IntersectsBounds( tw->bounds ) ) {
		return false;
	}

	// [EN] A point trace has no trace model volume; only vertex 0 (the point itself) is tested.
	// [RU] У точечной трассировки нет объёма модели; проверяется только вершина 0 (сама точка).
	if ( tw->pointTrace ) {
		numVerts = 1;
	}
	else {
		numVerts = tw->numVerts;
	}

	for ( j = 0; j < numVerts; j++ ) {
		p = &tw->vertices[j].p;

		// see if the point is inside the brush
		// [RU] Проверяем, находится ли точка внутри браша.
		bestPlane = 0;
		bestd = -idMath::INFINITY;
		// [EN] A point is inside a convex brush only if it is behind ALL planes; as soon as one distance is >= 0 the point is outside, so the loop breaks.
		// [RU] Точка внутри выпуклого браша, только если она позади ВСЕХ плоскостей; как только одно расстояние >= 0, точка снаружи — цикл прерывается.
		for ( i = 0; i < b->numPlanes; i++ ) {
			d = b->planes[i].Distance( *p );
			if ( d >= 0.0f ) {
				break;
			}
			if ( d > bestd ) {
				bestd = d;
				bestPlane = i;
			}
		}
		// [EN] The loop finished without a break: every plane distance was negative, so the vertex is inside the brush. Fill the trace contact at fraction 0.
		// [RU] Цикл завершился без break: все расстояния до плоскостей отрицательны, значит вершина внутри браша. Заполняем контакт трассировки при fraction = 0.
		if ( i >= b->numPlanes ) {
			tw->trace.fraction = 0.0f;
			// [EN] CONTACT_TRMVERTEX means the contact happened at a vertex of the trace model (j is that vertex's index).
			// [RU] CONTACT_TRMVERTEX означает, что контакт произошёл в вершине модели трассировки (j — индекс этой вершины).
			tw->trace.c.type = CONTACT_TRMVERTEX;
			tw->trace.c.normal = b->planes[bestPlane].Normal();
			tw->trace.c.dist = b->planes[bestPlane].Dist();
			tw->trace.c.contents = b->contents;
			tw->trace.c.material = b->material;
			tw->trace.c.point = *p;
			tw->trace.c.modelFeature = 0;
			tw->trace.c.trmFeature = j;
			return true;
		}
	}
	return false;
}

/*
================
CM_SetTrmEdgeSidedness
================
*/
/*
===================
[EN] CM_SetTrmEdgeSidedness: macro that lazily caches on which side of a collision model edge (its Pluecker coordinates epl) a trace model edge (Pluecker coordinates bpl) passes. The sign of the permuted inner product gives one bit; the bit is stored in edge->side at position bitNum, and edge->sideSet remembers that the bit is valid. The cache is reset once per query (when edge->checkcount != checkCount), so a trace model edge tested against many polygons computes its Pluecker product only once per polygon edge.
[RU] CM_SetTrmEdgeSidedness: макрос, лениво кэширующий, по какую сторону от ребра коллизионной модели (его координаты Плюккера epl) проходит ребро модели трассировки (координаты Плюккера bpl). Знак переставленного скалярного произведения даёт один бит; бит хранится в edge->side на позиции bitNum, а edge->sideSet помнит, что бит уже действителен. Кэш сбрасывается раз за запрос (когда edge->checkcount != checkCount), поэтому ребро модели трассировки при проверке со многими полигонами вычисляет произведение Плюккера лишь один раз на каждое ребро полигона.
@param edge   [EN] Collision model edge whose side/sideSet cache fields are updated. [RU] Ребро коллизионной модели, чьи поля кэша side/sideSet обновляются.
@param bpl    [EN] Pluecker coordinates of the trace model edge (tw->edges[i].pl). [RU] Координаты Плюккера ребра модели трассировки (tw->edges[i].pl).
@param epl    [EN] Pluecker coordinates of the polygon edge (tw->polygonEdgePlueckerCache[...]). [RU] Координаты Плюккера ребра полигона (tw->polygonEdgePlueckerCache[...]).
@param bitNum [EN] Bit position used to store the result (the trace model edge number). [RU] Номер бита для хранения результата (номер ребра модели трассировки).
===================
*/
#define CM_SetTrmEdgeSidedness( edge, bpl, epl, bitNum ) {							\
	if ( !(edge->sideSet & (1<<bitNum)) ) {											\
		float fl;																	\
		fl = (bpl).PermutedInnerProduct( epl );										\
		edge->side = (edge->side & ~(1<<bitNum)) | (FLOATSIGNBITSET(fl) << bitNum);	\
		edge->sideSet |= (1 << bitNum);												\
	}																				\
}

/*
================
CM_SetTrmPolygonSidedness
================
*/
/*
===================
[EN] CM_SetTrmPolygonSidedness: macro that lazily caches on which side of the trace model polygon's plane the collision model vertex v lies. Unlike the edge version it cannot use the float sign bit, because for a zero distance the sign bit is not reliable; it compares fl < 0.0f explicitly (the original comment inside the macro says the same: "cannot use float sign bit because it is undetermined when fl == 0.0f"). The result bit is stored in v->side at position bitNum, and v->sideSet marks the bit as computed.
[RU] CM_SetTrmPolygonSidedness: макрос, лениво кэширующий, по какую сторону от плоскости полигона модели трассировки лежит вершина v коллизионной модели. В отличие от варианта для рёбер он не может использовать знаковый бит float, потому что при нулевом расстоянии он не определён; поэтому явно сравнивается fl < 0.0f (оригинальный комментарий внутри макроса говорит то же: «нельзя использовать знаковый бит float, так как при fl == 0.0f он не определён»). Бит результата хранится в v->side на позиции bitNum, а v->sideSet помечает бит как вычисленный.
@param v      [EN] Collision model vertex whose side/sideSet cache fields are updated. [RU] Вершина коллизионной модели, чьи поля side/sideSet обновляются.
@param plane  [EN] Plane of the trace model polygon (tw->polys[j].plane). [RU] Плоскость полигона модели трассировки (tw->polys[j].plane).
@param bitNum [EN] Bit position used to store the result (the trace model polygon number j). [RU] Номер бита для хранения результата (номер полигона модели трассировки j).
===================
*/
#define CM_SetTrmPolygonSidedness( v, plane, bitNum ) {								\
	if ( !((v)->sideSet & (1<<bitNum)) ) {											\
		float fl;																	\
		fl = plane.Distance( (v)->p );												\
		/* cannot use float sign bit because it is undetermined when fl == 0.0f */	\
		if ( fl < 0.0f ) {															\
			(v)->side |= (1 << bitNum);												\
		}																			\
		else {																		\
			(v)->side &= ~(1 << bitNum);											\
		}																			\
		(v)->sideSet |= (1 << bitNum);												\
	}																				\
}

/*
================
idCollisionModelManagerLocal::TestTrmInPolygon

  returns true if the trm intersects the polygon
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::TestTrmInPolygon: returns true if the trace model intersects polygon p (used by the position test / initial-overlap check). Fast rejects: the polygon was already tested in this query, its contents do not match the mask, its bounds do not intersect the trace bounds, or the trace bounds lie entirely on one side of the polygon plane (when the whole collision model is convex and the bounds are on the front side, tw->quickExit is set so the caller can stop early). Then three geometric tests are performed:
	 1) if the trace model is convex: any vertex of the polygon inside the trace model (CONTACT_MODELVERTEX);
	 2) any trace model edge crossing the polygon plane and passing through the polygon (CONTACT_EDGE);
	 3) any polygon edge crossing a trace model polygon and passing through it (CONTACT_EDGE).
	On a hit tw->trace is set to fraction 0 with the contact details. The active #if 1 code caches Pluecker side bits in edge->side / vertex->side; the #else branch is the original slower reference code kept for comparison and not compiled.
[RU] idCollisionModelManagerLocal::TestTrmInPolygon: возвращает true, если модель трассировки пересекает полигон p (используется в проверке позиции / проверке начального пересечения). Быстрые отказы: полигон уже проверялся в этом запросе; его содержимое не подходит под маску; его габариты не пересекаются с габаритами трассировки; либо габариты трассировки целиком лежат по одну сторону от плоскости полигона (если вся коллизионная модель выпуклая и габариты спереди, ставится tw->quickExit, чтобы вызывающий мог остановиться досрочно). Затем выполняются три геометрические проверки:
	 1) если модель трассировки выпуклая: любая вершина полигона внутри модели трассировки (CONTACT_MODELVERTEX);
	 2) любое ребро модели трассировки, пересекающее плоскость полигона и проходящее через полигон (CONTACT_EDGE);
	 3) любое ребро полигона, пересекающее полигон модели трассировки и проходящее через него (CONTACT_EDGE).
	При попадании tw->trace получает fraction 0 и данные контакта. Активный код #if 1 кэширует биты сторон Плюккера в edge->side / vertex->side; ветка #else — старый более медленный эталонный код, оставленный для сравнения и не компилируемый.
@param tw [EN] Trace work state with the trace model geometry prepared (vertices, edges, polygons) and the result trace.
          [RU] Рабочее состояние трассировки с подготовленной геометрией модели трассировки (вершины, рёбра, полигоны) и результирующей трассировкой.
@param p  [EN] Collision model polygon to test against.
          [RU] Полигон коллизионной модели для проверки.
@return [EN] true if the trace model touches/intersects the polygon (tw->trace filled, fraction = 0); false otherwise.
        [RU] true, если модель трассировки касается/пересекает полигон (tw->trace заполнен, fraction = 0); иначе false.
===================
*/
bool idCollisionModelManagerLocal::TestTrmInPolygon( cm_traceWork_t *tw, cm_polygon_t *p ) {
	// [EN] i = polygon edge / trm vertex loop index; j = trm polygon / vertex / polygon edge loop index; k = trm polygon loop in the convex vertex test; edgeNum = signed number of a collision model edge (sign encodes edge direction); flip = 1 when the tested edge goes from behind the plane to the front; trmEdgeNum = signed edge number inside the trace model; bitNum = cache bit number; bestPlane = index of the trm polygon whose plane is closest to a polygon vertex (when testing if that vertex is inside the trm).
	// [RU] i — индекс рёбер полигона / вершин trm; j — индекс полигонов trm / вершин / рёбер полигона; k — счётчик полигонов trm в проверке вершин выпуклого trm; edgeNum — знаковый номер ребра коллизионной модели (знак кодирует направление ребра); flip — 1, если проверяемое ребро идёт из-за плоскости на переднюю сторону; trmEdgeNum — знаковый номер ребра внутри модели трассировки; bitNum — номер бита кэша; bestPlane — индекс полигона trm, чья плоскость ближе всего к вершине полигона (при проверке, внутри ли вершина trm).
	int i, j, k, edgeNum, flip, trmEdgeNum, bitNum, bestPlane;
	// [EN] sides: for each trace model vertex, -1 if it is behind the polygon plane and +1 otherwise; two vertices with the same sign mean their edge does not cross the plane.
	// [RU] sides: для каждой вершины модели трассировки -1, если она позади плоскости полигона, и +1 иначе; одинаковый знак у двух вершин значит, что их ребро не пересекает плоскость.
	int sides[MAX_TRACEMODEL_VERTS];
	// [EN] d = signed distance to a plane; bestd = largest negative distance found so far (used to choose the closest trm polygon plane).
	// [RU] d — знаковое расстояние до плоскости; bestd — наибольшее отрицательное расстояние, найденное к этому моменту (нужно, чтобы выбрать ближайшую плоскость trm).
	float d, bestd;
	// [EN] Pointer to the current edge of the trace model.
	// [RU] Указатель на текущее ребро модели трассировки.
	cm_trmEdge_t *trmEdge;
	// [EN] Pointer to the current edge of the collision model (looked up by abs(edgeNum), because the sign of edgeNum stores direction).
	// [RU] Указатель на текущее ребро коллизионной модели (ищется по abs(edgeNum), так как знак edgeNum хранит направление).
	cm_edge_t *edge;
	// [EN] v = current collision model vertex; v1, v2 = start and end vertices of the polygon edge being tested against trm polygons.
	// [RU] v — текущая вершина коллизионной модели; v1, v2 — начальная и конечная вершины ребра полигона, проверяемого против полигонов trm.
	cm_vertex_t *v, *v1, *v2;

	// if already checked this polygon
	// [RU] Этот полигон уже проверялся в текущем запросе — пропускаем.
	if ( p->checkcount == idCollisionModelManagerLocal::checkCount ) {
		return false;
	}
	// [EN] Mark the polygon as tested in this query.
	// [RU] Помечаем полигон как проверенный в этом запросе.
	p->checkcount = idCollisionModelManagerLocal::checkCount;

	// if this polygon does not have the right contents behind it
	// [RU] Содержимое за полигоном не подходит под маску поиска.
	if ( !(p->contents & tw->contents) ) {
		return false;
	}

	// if the polygon bounds don't intersect the trace bounds
	// [RU] Габариты полигона не пересекаются с габаритами трассировки — пересечения быть не может.
	if ( !p->bounds.IntersectsBounds( tw->bounds ) ) {
		return false;
	}

	// bounds should cross polygon plane
	// [RU] Габариты должны пересекать плоскость полигона.
	// [EN] Bounds vs. polygon plane: only PLANESIDE_CROSS can produce a hit for a non-convex model. If the bounds are entirely on the FRONT side of the plane and the whole collision model is convex, the trace model cannot touch the solid (the solid lies behind the plane), so quickExit tells the caller to stop.
	// [RU] Габариты против плоскости полигона: пересечение возможно только при PLANESIDE_CROSS для невыпуклой модели. Если габариты целиком на ПЕРЕДНЕЙ стороне плоскости, а вся коллизионная модель выпуклая, модель трассировки не может коснуться твёрдого тела (оно лежит за плоскостью), поэтому quickExit сообщает вызывающему коду об остановке.
	switch( tw->bounds.PlaneSide( p->plane ) ) {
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

	// if the trace model is convex
	// [RU] Если модель трассировки выпуклая — проверяем её особым случаем.
	if ( tw->isConvex ) {
		// test if any polygon vertices are inside the trm
		// [RU] Проверяем, не находится ли какая-нибудь вершина полигона внутри trm.
		for ( i = 0; i < p->numEdges; i++ ) {
			edgeNum = p->edges[i];
			edge = tw->model->edges + abs(edgeNum);
			// if this edge is already tested
			// [RU] Если это ребро уже проверялось — пропускаем.
			// [EN] The polygon vertex count is derived from its edges: each edge contributes two vertices (endpoints). An already-tested edge means its vertices were considered already.
			// [RU] Число вершин полигона определяется по его рёбрам: каждое ребро даёт две вершины (концы). Уже проверенное ребро значит, что его вершины уже рассмотрены.
			if ( edge->checkcount == idCollisionModelManagerLocal::checkCount ) {
				continue;
			}

			for ( j = 0; j < 2; j++ ) {
				v = &tw->model->vertices[edge->vertexNum[j]];
				// if this vertex is already tested
				// [RU] Если эта вершина уже проверялась — пропускаем.
				if ( v->checkcount == idCollisionModelManagerLocal::checkCount ) {
					continue;
				}

				// [EN] Test whether vertex v is inside the convex trace model: its distance to every trace model polygon plane must be negative (planes point outward). bestPlane keeps the plane closest to v so it can become the contact plane.
				// [RU] Проверяем, находится ли вершина v внутри выпуклой модели трассировки: расстояние до плоскости каждого её полигона должно быть отрицательным (плоскости смотрят наружу). bestPlane хранит ближайшую к v плоскость, чтобы она стала плоскостью контакта.
				bestPlane = 0;
				bestd = -idMath::INFINITY;
				for ( k = 0; k < tw->numPolys; k++ ) {
					d = tw->polys[k].plane.Distance( v->p );
					if ( d >= 0.0f ) {
						break;
					}
					if ( d > bestd ) {
						bestd = d;
						bestPlane = k;
					}
				}
				// [EN] All trace model planes had negative distance: the polygon vertex is inside the trace model. Report a CONTACT_MODELVERTEX contact (the model's vertex is touching the trace model interior).
				// [RU] Все плоскости trm дали отрицательное расстояние: вершина полигона внутри модели трассировки. Сообщаем контакт CONTACT_MODELVERTEX (вершина модели оказалась внутри trm).
				if ( k >= tw->numPolys ) {
					tw->trace.fraction = 0.0f;
					tw->trace.c.type = CONTACT_MODELVERTEX;
					tw->trace.c.normal = -tw->polys[bestPlane].plane.Normal();
					tw->trace.c.dist = -tw->polys[bestPlane].plane.Dist();
					tw->trace.c.contents = p->contents;
					tw->trace.c.material = p->material;
					tw->trace.c.point = v->p;
					// [EN] modelFeature = vertex number of the collision model; trmFeature = 0 because the contact is against the trm volume, not a specific trm vertex/edge.
					// [RU] modelFeature — номер вершины коллизионной модели; trmFeature = 0, потому что контакт с объёмом trm, а не с конкретной её вершиной/ребром.
					tw->trace.c.modelFeature = edge->vertexNum[j];
					tw->trace.c.trmFeature = 0;
					return true;
				}
			}
		}
	}

	for ( i = 0; i < p->numEdges; i++ ) {
		edgeNum = p->edges[i];
		edge = tw->model->edges + abs(edgeNum);
		// reset sidedness cache if this is the first time we encounter this edge
		// [RU] Сбрасываем кэш сторон, если это первое обращение к ребру в текущем запросе.
		if ( edge->checkcount != idCollisionModelManagerLocal::checkCount ) {
			edge->sideSet = 0;
		}
		// pluecker coordinate for edge
		// [RU] Координаты Плюккера для ребра (кэшируются один раз на запрос).
		tw->polygonEdgePlueckerCache[i].FromLine( tw->model->vertices[edge->vertexNum[0]].p,
													tw->model->vertices[edge->vertexNum[1]].p );
		v = &tw->model->vertices[edge->vertexNum[INTSIGNBITSET(edgeNum)]];
		// reset sidedness cache if this is the first time we encounter this vertex
		// [RU] Сбрасываем кэш сторон, если это первое обращение к вершине в текущем запросе.
		if ( v->checkcount != idCollisionModelManagerLocal::checkCount ) {
			v->sideSet = 0;
		}
		v->checkcount = idCollisionModelManagerLocal::checkCount;
	}

	// get side of polygon for each trm vertex
	// [RU] Определяем сторону полигона для каждой вершины trm.
	for ( i = 0; i < tw->numVerts; i++ ) {
		d = p->plane.Distance( tw->vertices[i].p );
		sides[i] = d < 0.0f ? -1 : 1;
	}

	// test if any trm edges go through the polygon
	// [RU] Проверяем, проходит ли какое-нибудь ребро trm сквозь полигон.
	for ( i = 1; i <= tw->numEdges; i++ ) {
		// if the trm edge does not cross the polygon plane
		// [RU] Если ребро trm не пересекает плоскость полигона — пропускаем.
		// [EN] Both vertices are on the same side of the plane, so the edge cannot cross the polygon plane: skip it.
		// [RU] Обе вершины ребра по одну сторону плоскости — ребро не пересекает плоскость полигона, пропускаем.
		if ( sides[tw->edges[i].vertexNum[0]] == sides[tw->edges[i].vertexNum[1]] ) {
			continue;
		}
		// check from which side to which side the trm edge goes
		// [RU] Проверяем, с какой стороны на какую переходит ребро trm.
		// [EN] flip = 1 when vertex 0 of the trm edge is behind the plane (side -1 set its sign bit); it tells the direction in which the trm edge crosses the polygon plane.
		// [RU] flip = 1, когда вершина 0 ребра trm позади плоскости (сторона -1 выставила знаковый бит); задаёт направление, в котором ребро trm пересекает плоскость полигона.
		flip = INTSIGNBITSET( sides[tw->edges[i].vertexNum[0]] );
		// test if trm edge goes through the polygon between the polygon edges
		// [RU] Проверяем, проходит ли ребро trm через полигон между его рёбрами.
		for ( j = 0; j < p->numEdges; j++ ) {
			edgeNum = p->edges[j];
			edge = tw->model->edges + abs(edgeNum);
#if 1
			CM_SetTrmEdgeSidedness( edge, tw->edges[i].pl, tw->polygonEdgePlueckerCache[j], i );
			if ( INTSIGNBITSET(edgeNum) ^ ((edge->side >> i) & 1) ^ flip ) {
				break;
			}
#else
			d = tw->edges[i].pl.PermutedInnerProduct( tw->polygonEdgePlueckerCache[j] );
			if ( flip ) {
				d = -d;
			}
			if ( edgeNum > 0 ) {
				if ( d <= 0.0f ) {
					break;
				}
			}
			else {
				if ( d >= 0.0f ) {
					break;
				}
			}
#endif
		}
		// [EN] No polygon edge stopped the loop, so the crossing point lies inside the polygon. Report a CONTACT_EDGE contact; point = the trm edge endpoint that is on the polygon's inner side (index [ !flip ]), normal = polygon plane.
		// [RU] Ни одно ребро полигона не прервало цикл — точка пересечения лежит внутри полигона. Сообщаем контакт CONTACT_EDGE; point — конец ребра trm, находящийся с внутренней стороны полигона (индекс [ !flip ]), normal — плоскость полигона.
		if ( j >= p->numEdges ) {
			tw->trace.fraction = 0.0f;
			tw->trace.c.type = CONTACT_EDGE;
			tw->trace.c.normal = p->plane.Normal();
			tw->trace.c.dist = p->plane.Dist();
			tw->trace.c.contents = p->contents;
			tw->trace.c.material = p->material;
			tw->trace.c.point = tw->vertices[tw->edges[i].vertexNum[ !flip ]].p;
			// [EN] Original quirk: the polygon pointer p is reinterpreted as an int, so only the low 32 bits of the pointer address are stored as a pseudo "model feature". This is not a real feature index and should not be used to look anything up.
			// [RU] Особенность оригинала: указатель на полигон p переинтерпретируется как int, поэтому в «modelFeature» попадают только младшие 32 бита адреса. Это псевдоним, а не настоящий индекс элемента модели; по нему нельзя ничего искать.
			tw->trace.c.modelFeature = *reinterpret_cast<int *>(&p);
			tw->trace.c.trmFeature = i;
			return true;
		}
	}

	// test if any polygon edges go through the trm polygons
	// [RU] Проверяем, проходит ли какое-нибудь ребро полигона через полигоны trm.
	for ( i = 0; i < p->numEdges; i++ ) {
		edgeNum = p->edges[i];
		edge = tw->model->edges + abs(edgeNum);
		if ( edge->checkcount == idCollisionModelManagerLocal::checkCount ) {
			continue;
		}
		edge->checkcount = idCollisionModelManagerLocal::checkCount;

		for ( j = 0; j < tw->numPolys; j++ ) {
#if 1
			v1 = tw->model->vertices + edge->vertexNum[0];
			CM_SetTrmPolygonSidedness( v1, tw->polys[j].plane, j );
			v2 = tw->model->vertices + edge->vertexNum[1];
			CM_SetTrmPolygonSidedness( v2, tw->polys[j].plane, j );
			// if the polygon edge does not cross the trm polygon plane
			// [RU] Если ребро полигона не пересекает плоскость полигона trm — пропускаем.
			if ( !(((v1->side ^ v2->side) >> j) & 1) ) {
				continue;
			}
			// [EN] flip = 1 when the polygon edge starts behind the trm polygon plane (v1 side bit is 1) and ends in front of it.
			// [RU] flip = 1, если ребро полигона начинается позади плоскости полигона trm (бит стороны v1 равен 1), а заканчивается спереди.
			flip = (v1->side >> j) & 1;
#else
			float d1, d2;

			v1 = tw->model->vertices + edge->vertexNum[0];
			d1 = tw->polys[j].plane.Distance( v1->p );
			v2 = tw->model->vertices + edge->vertexNum[1];
			d2 = tw->polys[j].plane.Distance( v2->p );
			// if the polygon edge does not cross the trm polygon plane
			// [RU] (Отключённая ветка #else) Если ребро полигона не пересекает плоскость trm — пропускаем.
			if ( (d1 >= 0.0f && d2 >= 0.0f) || (d1 <= 0.0f && d2 <= 0.0f) ) {
				continue;
			}
			flip = false;
			if ( d1 < 0.0f ) {
				flip = true;
			}
#endif
			// test if polygon edge goes through the trm polygon between the trm polygon edges
			// [RU] Проверяем, проходит ли ребро полигона через полигон trm между рёбрами этого полигона trm.
			for ( k = 0; k < tw->polys[j].numEdges; k++ ) {
				trmEdgeNum = tw->polys[j].edges[k];
				trmEdge = tw->edges + abs(trmEdgeNum);
#if 1
				bitNum = abs(trmEdgeNum);
				CM_SetTrmEdgeSidedness( edge, trmEdge->pl, tw->polygonEdgePlueckerCache[i], bitNum );
				if ( INTSIGNBITSET(trmEdgeNum) ^ ((edge->side >> bitNum) & 1) ^ flip ) {
					break;
				}
#else
				d = trmEdge->pl.PermutedInnerProduct( tw->polygonEdgePlueckerCache[i] );
				if ( flip ) {
					d = -d;
				}
				if ( trmEdgeNum > 0 ) {
					if ( d <= 0.0f ) {
						break;
					}
				}
				else {
					if ( d >= 0.0f ) {
						break;
					}
				}
#endif
			}
			// [EN] The polygon edge passes through the trace model polygon j: report a CONTACT_EDGE contact, with point on the model edge (endpoint [ !flip ]) and modelFeature = signed edge number edgeNum.
			// [RU] Ребро полигона проходит через полигон модели трассировки j: сообщаем контакт CONTACT_EDGE, точка на ребре модели (конец [ !flip ]), modelFeature = знаковый номер ребра edgeNum.
			if ( k >= tw->polys[j].numEdges ) {
				tw->trace.fraction = 0.0f;
				tw->trace.c.type = CONTACT_EDGE;
				tw->trace.c.normal = -tw->polys[j].plane.Normal();
				tw->trace.c.dist = -tw->polys[j].plane.Dist();
				tw->trace.c.contents = p->contents;
				tw->trace.c.material = p->material;
				tw->trace.c.point = tw->model->vertices[edge->vertexNum[ !flip ]].p;
				tw->trace.c.modelFeature = edgeNum;
				tw->trace.c.trmFeature = j;
				return true;
			}
		}
	}
	return false;
}

/*
================
idCollisionModelManagerLocal::PointNode
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::PointNode: walks the collision model's BSP tree from the root down to the leaf that contains point p. Each internal node stores a coordinate axis (planeType: 0 = x, 1 = y, 2 = z, -1 = leaf) and a coordinate value planeDist: if p[axis] > planeDist the search goes to children[0], otherwise to children[1]. The leaf holds the brush references for that region of space.
[RU] idCollisionModelManagerLocal::PointNode: проходит по BSP-дереву коллизионной модели от корня до листа, содержащего точку p. Каждый внутренний узел хранит ось координат (planeType: 0 = x, 1 = y, 2 = z, -1 = лист) и значение координаты planeDist: если p[ось] > planeDist, спускаемся в children[0], иначе в children[1]. Лист хранит ссылки на браши для этой области пространства.
@param p     [EN] Point in the model's local space.
             [RU] Точка в локальном пространстве модели.
@param model [EN] Collision model whose tree is walked.
             [RU] Коллизионная модель, по дереву которой идём.
@return [EN] Leaf node containing the point (asserts if a child pointer is unexpectedly NULL).
        [RU] Узел-лист, содержащий точку (assert, если дочерний указатель неожиданно NULL).
===================
*/
cm_node_t *idCollisionModelManagerLocal::PointNode( const idVec3 &p, cm_model_t *model ) {
	// [EN] Current tree node; starts at the root and descends until a leaf (planeType == -1) is reached.
	// [RU] Текущий узел дерева; начинается с корня и спускается, пока не достигнет листа (planeType == -1).
	cm_node_t *node;

	node = model->node;
	while ( node->planeType != -1 ) {
		// [EN] Convenient indexing trick: node->planeType (0,1,2) is used directly as the vector component of p. Larger coordinate -> children[0]; else -> children[1].
		// [RU] Удобный приём индексации: node->planeType (0,1,2) используется прямо как номер компоненты вектора p. Координата больше -> children[0]; иначе -> children[1].
		if (p[node->planeType] > node->planeDist) {
			node = node->children[0];
		}
		else {
			node = node->children[1];
		}

		assert( node != NULL );
	}
	return node;
}

/*
================
idCollisionModelManagerLocal::PointContents
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::PointContents: returns the contents flags of the space at point p in the model's local coordinate system. The BSP tree finds the leaf for the point; every brush referenced by that leaf is checked: first a fast bounds test, then a plane test (a point is inside a convex brush if its distance to every plane is < 0). The contents of the first brush that contains the point are returned; 0 means "empty space" (none of the brushes contain the point).
[RU] idCollisionModelManagerLocal::PointContents: возвращает флаги содержимого пространства в точке p в локальных координатах модели. BSP-дерево находит лист для точки; проверяется каждый браш из этого листа: сначала быстрая проверка габаритов, затем проверка по плоскостям (точка внутри выпуклого браша, если расстояние до каждой плоскости < 0). Возвращается содержимое первого браша, содержащего точку; 0 означает «пустое пространство» (ни один браш не содержит точку).
@param p     [EN] Point in the collision model's local space.
             [RU] Точка в локальном пространстве коллизионной модели.
@param model [EN] Handle (index) of the collision model.
             [RU] Дескриптор (индекс) коллизионной модели.
@return [EN] Bit mask of contents flags at the point (e.g. CONTENTS_SOLID) or 0 if the point is in empty space.
        [RU] Битовая маска флагов содержимого в точке (например, CONTENTS_SOLID) или 0, если точка в пустом пространстве.
===================
*/
int idCollisionModelManagerLocal::PointContents( const idVec3 p, cmHandle_t model ) {
	// [EN] Loop counter, reused for the bounds test (0..2) and the plane loop (0..numPlanes).
	// [RU] Счётчик цикла, используется и для проверки габаритов (0..2), и для цикла по плоскостям (0..numPlanes).
	int i;
	// [EN] Signed distance from the point to the current brush plane; negative means the inner side.
	// [RU] Знаковое расстояние от точки до текущей плоскости браша; отрицательное — внутренняя сторона.
	float d;
	// [EN] Leaf node of the BSP tree that contains the point.
	// [RU] Узел-лист BSP-дерева, содержащий точку.
	cm_node_t *node;
	// [EN] Iterator over the linked list of brush references stored in the leaf.
	// [RU] Итератор по связному списку ссылок на браши, хранящихся в листе.
	cm_brushRef_t *bref;
	// [EN] The brush currently being checked.
	// [RU] Браш, проверяемый в данный момент.
	cm_brush_t *b;
	// [EN] Pointer to the current plane of the brush.
	// [RU] Указатель на текущую плоскость браша.
	idPlane *plane;

	node = idCollisionModelManagerLocal::PointNode( p, idCollisionModelManagerLocal::models[model] );
	for ( bref = node->brushes; bref; bref = bref->next ) {
		b = bref->b;
		// test if the point is within the brush bounds
		// [RU] Проверяем, попадает ли точка в габаритную коробку браша.
		for ( i = 0; i < 3; i++ ) {
			// [EN] Outside the box if the coordinate is below the minimum (break) or above the maximum (break). If the loop ends with i == 3 the point is inside the box.
			// [RU] Вне коробки, если координата меньше минимума (break) или больше максимума (break). Если цикл закончился с i == 3, точка внутри коробки.
			if ( p[i] < b->bounds[0][i] ) {
				break;
			}
			if ( p[i] > b->bounds[1][i] ) {
				break;
			}
		}
		if ( i < 3 ) {
			continue;
		}
		// test if the point is inside the brush
		// [RU] Проверяем, находится ли точка внутри браша.
		// [EN] Walk the brush planes; a distance >= 0 means the point is on or outside that face, so it cannot be strictly inside the brush.
		// [RU] Проходим плоскости браша; расстояние >= 0 означает, что точка на этой грани или снаружи неё, а значит, не может быть строго внутри браша.
		plane = b->planes;
		for ( i = 0; i < b->numPlanes; i++, plane++ ) {
			d = plane->Distance( p );
			if ( d >= 0 ) {
				break;
			}
		}
		// [EN] All planes were passed: the point is inside this brush, so its contents flags are the answer.
		// [RU] Все плоскости пройдены: точка внутри этого браша, поэтому его флаги содержимого и есть ответ.
		if ( i >= b->numPlanes ) {
			return b->contents;
		}
	}
	// [EN] No brush from this leaf contains the point: empty space.
	// [RU] Ни один браш из этого листа не содержит точку: пустое пространство.
	return 0;
}

/*
==================
idCollisionModelManagerLocal::TransformedPointContents
==================
*/
/*
===================
[EN] idCollisionModelManagerLocal::TransformedPointContents: converts the world-space point p into the collision model's local space and asks PointContents() for the contents flags. A model placed at modelOrigin with orientation modelAxis stores its geometry in local coordinates, so the point must first be moved by -modelOrigin and then rotated by modelAxis.
[RU] idCollisionModelManagerLocal::TransformedPointContents: переводит точку p из мировых координат в локальное пространство коллизионной модели и спрашивает у PointContents() флаги содержимого. Модель, размещённая в modelOrigin с ориентацией modelAxis, хранит геометрию в локальных координатах, поэтому точку сначала сдвигают на -modelOrigin, а затем поворачивают на modelAxis.
@param p         [EN] Point in world space.
                 [RU] Точка в мировых координатах.
@param model     [EN] Collision model handle.
                 [RU] Дескриптор коллизионной модели.
@param origin    [EN] Position (origin) of the collision model in the world.
                 [RU] Позиция (origin) коллизионной модели в мире.
@param modelAxis [EN] Orientation of the collision model in the world.
                 [RU] Ориентация коллизионной модели в мире.
@return [EN] Contents flags at the point (0 = empty space).
        [RU] Флаги содержимого в точке (0 = пустое пространство).
===================
*/
int	idCollisionModelManagerLocal::TransformedPointContents( const idVec3 &p, cmHandle_t model, const idVec3 &origin, const idMat3 &modelAxis ) {
	// [EN] p_l: the point in the collision model's local coordinate system.
	// [RU] p_l: точка в локальной системе координат коллизионной модели.
	idVec3 p_l;

	// subtract origin offset
	// [RU] Вычитаем смещение начала координат модели.
	// [EN] Move the origin to the model's position.
	// [RU] Переносим начало координат в позицию модели.
	p_l = p - origin;
	// [EN] idlib uses row-vector math: vector * matrix rotates the vector. (No transpose is needed because the point is transformed world -> local with the same axis matrix that transforms local -> world.)
	// [RU] В idlib векторы умножаются справа: вектор * матрица поворачивает вектор. (Транспонирование не нужно: точка переводится из мира в локальные координаты той же матрицей осей, что переводит локальные в мировые.)
	if ( modelAxis.IsRotated() ) {
		p_l *= modelAxis;
	}
	return idCollisionModelManagerLocal::PointContents( p_l, model );
}


/*
==================
idCollisionModelManagerLocal::ContentsTrm
==================
*/
/*
===================
[EN] idCollisionModelManagerLocal::ContentsTrm: the worker behind Contents(). It answers which contents flags overlap the trace model placed at `start` (in world space) without translating it. Fast path: a NULL trm or a zero-size trace model is just a point -> TransformedPointContents(). Otherwise a full trace-work structure (cm_traceWork_t tw) is prepared: vertices, edges and polygons of the trace model are transformed into the collision model's local space (the model itself is not rotated; instead the trace model is rotated by the inverse model axis), bounds with a small epsilon are built, and TraceThroughModel() is called in "position test" mode to find any brush/polygon touching the trace model at its current place. The result trace is copied to *results; fraction is 1.0 when the position is free (contents == 0) and 0.0 when something blocks it.
[RU] idCollisionModelManagerLocal::ContentsTrm: рабочая функция, стоящая за Contents(). Отвечает, какие флаги содержимого пересекаются с моделью трассировки, поставленной в точку `start` (мировые координаты), без её перемещения. Быстрый путь: NULL-модель трассировки или модель нулевого размера — это просто точка -> TransformedPointContents(). Иначе готовится полная структура трассировки (cm_traceWork_t tw): вершины, рёбра и полигоны модели трассировки переводятся в локальное пространство коллизионной модели (сама модель не поворачивается; вместо этого модель трассировки поворачивается на обратную ось модели), строятся габариты с небольшим эпсилоном и вызывается TraceThroughModel() в режиме «проверки позиции», чтобы найти любой браш/полигон, касающийся модели трассировки на текущем месте. Результирующая трассировка копируется в *results; fraction равен 1.0, когда позиция свободна (contents == 0), и 0.0, когда что-то мешает.
@param results     [EN] Output trace: contents flags, contact information and fraction (1 = free, 0 = blocked).
                   [RU] Выходная трассировка: флаги содержимого, данные контакта и fraction (1 — свободно, 0 — заблокировано).
@param start       [EN] Position of the trace model in world space.
                   [RU] Позиция модели трассировки в мировых координатах.
@param trm         [EN] Trace model (shape) to test, or NULL for a pure point query.
                   [RU] Модель трассировки (форма) для проверки или NULL для чисто точечного запроса.
@param trmAxis     [EN] Orientation of the trace model in world space.
                   [RU] Ориентация модели трассировки в мировых координатах.
@param contentMask [EN] Bit mask of contents flags to look for (CONTENTS_SOLID, CONTENTS_WATER, ...).
                   [RU] Битовая маска искомых флагов содержимого (CONTENTS_SOLID, CONTENTS_WATER, ...).
@param model       [EN] Handle (index) of the collision model.
                   [RU] Дескриптор (индекс) коллизионной модели.
@param modelOrigin [EN] Position of the collision model in world space.
                   [RU] Позиция коллизионной модели в мировых координатах.
@param modelAxis   [EN] Orientation of the collision model in world space.
                   [RU] Ориентация коллизионной модели в мировых координатах.
@return [EN] The contents flags found (same value as results->c.contents); 0 means free space.
        [RU] Найденные флаги содержимого (то же, что results->c.contents); 0 означает свободное пространство.
===================
*/
int idCollisionModelManagerLocal::ContentsTrm( trace_t *results, const idVec3 &start,
									const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
									cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) {
	// [EN] Loop counter for vertices/edges/polygons/axes.
	// [RU] Счётчик циклов по вершинам/рёбрам/полигонам/осям.
	int i;
	// [EN] Cached flags: whether the collision model / trace model orientation is actually rotated (identity check avoids work).
	// [RU] Кэшированные флаги: действительно ли ориентация коллизионной модели / модели трассировки повёрнута (проверка на единичную матрицу экономит работу).
	bool model_rotated, trm_rotated;
	// [EN] invModelAxis: transposed (inverse) model orientation used to bring the trace model into model-local space; tmpAxis: combined rotation trmAxis * invModelAxis.
	// [RU] invModelAxis: транспонированная (обратная) ориентация модели, переводящая модель трассировки в локальное пространство модели; tmpAxis: совместный поворот trmAxis * invModelAxis.
	idMat3 invModelAxis, tmpAxis;
	// [EN] Temporary offset vector (the rotated trm->offset).
	// [RU] Временный вектор смещения (повёрнутый trm->offset).
	idVec3 dir;
	// [EN] tw: large working structure for one trace query, allocated on the stack and aligned to 16 bytes for SIMD code. It holds the copied trace model geometry in world/model space and the partial trace result.
	// [RU] tw: большая рабочая структура одного запроса трассировки, лежит на стеке и выровнена на 16 байт для SIMD-кода. Хранит скопированную геометрию модели трассировки в мировом/локальном пространстве и промежуточный результат трассировки.
	ALIGN16( cm_traceWork_t tw );

	// fast point case
	// [EN] Fast point case: no trace model, or its bounding box has zero size on all three axes (a degenerate shape = a point).
	// [RU] Быстрый случай точки: модели трассировки нет или её габаритная коробка имеет нулевой размер по всем трём осям (вырожденная форма = точка).
	if ( !trm || ( trm->bounds[1][0] - trm->bounds[0][0] <= 0.0f &&
					trm->bounds[1][1] - trm->bounds[0][1] <= 0.0f &&
					trm->bounds[1][2] - trm->bounds[0][2] <= 0.0f ) ) {

		// [EN] For a point query just look up the contents flags. fraction is stored as a bool converted to float: 1.0f when contents == 0 (free), 0.0f when something was found.
		// [RU] Для точечного запроса просто узнаём флаги содержимого. fraction получается из bool, преобразованного во float: 1.0f при contents == 0 (свободно), 0.0f если что-то найдено.
		results->c.contents = idCollisionModelManagerLocal::TransformedPointContents( start, model, modelOrigin, modelAxis );
		results->fraction = ( results->c.contents == 0 );
		results->endpos = start;
		results->endAxis = trmAxis;

		return results->c.contents;
	}

	// [EN] Start a new query: bump the global counter so all cached checkcount values from the previous query become stale.
	// [RU] Начинаем новый запрос: увеличиваем глобальный счётчик, чтобы все старые значения checkcount от предыдущего запроса стали недействительными.
	idCollisionModelManagerLocal::checkCount++;

	// [EN] Initialize the working structure: assume no collision (fraction 1), empty contents, no contact type.
	// [RU] Инициализируем рабочую структуру: считаем, что столкновения нет (fraction 1), содержимое пустое, типа контакта нет.
	tw.trace.fraction = 1.0f;
	tw.trace.c.contents = 0;
	tw.trace.c.type = CONTACT_NONE;
	// [EN] Only objects whose contents intersect contentMask are considered.
	// [RU] Учитываются только объекты, чьё содержимое пересекается с contentMask.
	tw.contents = contentMask;
	// [EN] isConvex = true: the trace model of an idCollisionModelManagerLocal::Contents query is convex. rotation = false: no rotational sweep. positionTest = true: we only check the shape at its current position (no translation). pointTrace = false: it is a volume trace. quickExit = false: not yet known if the query can stop early. numContacts = 0: no contacts collected.
	// [RU] isConvex = true: модель трассировки в запросе Contents выпуклая. rotation = false: нет вращательного движения. positionTest = true: проверяется только форма на текущем месте (без перемещения). pointTrace = false: это объёмная трассировка. quickExit = false: досрочная остановка пока не запрошена. numContacts = 0: контакты не собираются.
	tw.isConvex = true;
	tw.rotation = false;
	tw.positionTest = true;
	tw.pointTrace = false;
	tw.quickExit = false;
	tw.numContacts = 0;
	// [EN] Geometry sources: the collision model that is queried and the trace start relative to the model origin. end == start because there is no motion.
	// [RU] Источники геометрии: опрашиваемая коллизионная модель и начало трассировки относительно origin модели. end == start, потому что движения нет.
	tw.model = idCollisionModelManagerLocal::models[model];
	tw.start = start - modelOrigin;
	tw.end = tw.start;

	// [EN] If the model is rotated, prepare its inverse (transpose of a rotation matrix) so the trace model can be rotated by the inverse instead of rotating the model data.
	// [RU] Если модель повёрнута, готовим обратную матрицу (транспонирование матрицы поворота), чтобы поворачивать модель трассировки обратной матрицей вместо поворота данных модели.
	model_rotated = modelAxis.IsRotated();
	if ( model_rotated ) {
		invModelAxis = modelAxis.Transpose();
	}

	// setup trm structure
	// [RU] Копируем структуру модели трассировки (вершины, рёбра, полигоны, смещение) в рабочую структуру tw.
	idCollisionModelManagerLocal::SetupTrm( &tw, trm );

	trm_rotated = trmAxis.IsRotated();

	// calculate vertex positions
	// [RU] Вычисляем позиции вершин.
	if ( trm_rotated ) {
		for ( i = 0; i < tw.numVerts; i++ ) {
			// rotate trm around the start position
			// [RU] Поворачиваем trm вокруг начала координат (позиция ещё не добавлена, вершины хранятся относительно центра trm).
			tw.vertices[i].p *= trmAxis;
		}
	}
	for ( i = 0; i < tw.numVerts; i++ ) {
		// set trm at start position
		// [RU] Переносим trm в стартовую позицию.
		tw.vertices[i].p += tw.start;
	}
	if ( model_rotated ) {
		for ( i = 0; i < tw.numVerts; i++ ) {
			// rotate trm around model instead of rotating the model
			// [RU] Поворачиваем trm обратной матрицей модели вместо поворота самой модели.
			tw.vertices[i].p *= invModelAxis;
		}
	}

	// add offset to start point
	// [RU] Добавляем смещение (offset) модели трассировки к стартовой точке: многие формы задают свой центр не в нуле.
	if ( trm_rotated ) {
		dir = trm->offset * trmAxis;
		tw.start += dir;
		tw.end += dir;
	} else {
		tw.start += trm->offset;
		tw.end += trm->offset;
	}
	// [EN] The start/end points of the trace must live in the same rotated space as the vertices above.
	// [RU] Начальная/конечная точки трассировки должны быть в том же повёрнутом пространстве, что и вершины выше.
	if ( model_rotated ) {
		// rotate trace instead of model
		// [RU] Поворачиваем трассировку вместо поворота модели.
		tw.start *= invModelAxis;
		tw.end *= invModelAxis;
	}


	// setup trm vertices
	// [RU] Настраиваем вершины trm.
	// [EN] tw.size = axis-aligned extents of the trace model relative to tw.start (min/max offsets on each axis).
	// [RU] tw.size — габариты модели трассировки относительно tw.start по осям (мин/макс смещения по каждой оси).
	tw.size.Clear();
	for ( i = 0; i < tw.numVerts; i++ ) {
		// get axial trm size after rotations
		// [RU] Получаем осевые размеры trm после поворотов.
		tw.size.AddPoint( tw.vertices[i].p - tw.start );
	}

	// setup trm edges
	// [RU] Настраиваем рёбра trm.
	// [EN] Edges are numbered from 1 (index 0 is unused). Each edge stores its endpoints and their Pluecker coordinates for the sidedness tests.
	// [RU] Рёбра нумеруются с 1 (индекс 0 не используется). Каждое ребро хранит концы и их координаты Плюккера для проверок сторон.
	for ( i = 1; i <= tw.numEdges; i++ ) {
		// edge start, end and pluecker coordinate
		// [RU] Начало, конец ребра и его координаты Плюккера.
		tw.edges[i].start = tw.vertices[tw.edges[i].vertexNum[0]].p;
		tw.edges[i].end = tw.vertices[tw.edges[i].vertexNum[1]].p;
		tw.edges[i].pl.FromLine( tw.edges[i].start, tw.edges[i].end );
	}

	// setup trm polygons
	// [RU] Настраиваем полигоны trm.
	// [EN] Rotate the polygon planes into the model's local space. Original code uses bitwise "&" on two bools in the condition; for bool values it gives the same result as logical "&&" (kept as-is).
	// [RU] Поворачиваем плоскости полигонов в локальное пространство модели. В оригинале в условии побитовое "&" над двумя bool; для bool оно даёт тот же результат, что логическое "&&" (оставлено как есть).
	if ( trm_rotated & model_rotated ) {
		tmpAxis = trmAxis * invModelAxis;
		for ( i = 0; i < tw.numPolys; i++ ) {
			tw.polys[i].plane *= tmpAxis;
		}
	} else if ( trm_rotated ) {
		for ( i = 0; i < tw.numPolys; i++ ) {
			tw.polys[i].plane *= trmAxis;
		}
	} else if ( model_rotated ) {
		for ( i = 0; i < tw.numPolys; i++ ) {
			tw.polys[i].plane *= invModelAxis;
		}
	}
	// [EN] After rotations, re-fit each polygon plane exactly through the first vertex of its first edge (removes accumulated floating-point drift).
	// [RU] После поворотов заново подгоняем плоскость каждого полигона точно через первую вершину его первого ребра (убирает накопленную погрешность вычислений).
	for ( i = 0; i < tw.numPolys; i++ ) {
		tw.polys[i].plane.FitThroughPoint( tw.edges[abs(tw.polys[i].edges[0])].start );
	}

	// bounds for full trace, a little bit larger for epsilons
	// [RU] Габариты для всей трассировки, чуть увеличенные на эпсилоны.
	// [EN] For each axis build the bounding box of the trace model placed at start, expanded by CM_BOX_EPSILON so touching faces still register. tw.extents stores the maximum reach from the center along the axis.
	// [RU] Для каждой оси строим габаритную коробку модели трассировки в позиции start, расширенную на CM_BOX_EPSILON, чтобы касающиеся грани всё равно учитывались. tw.extents хранит максимальный вылет от центра вдоль оси.
	for ( i = 0; i < 3; i++ ) {
		if ( tw.start[i] < tw.end[i] ) {
			tw.bounds[0][i] = tw.start[i] + tw.size[0][i] - CM_BOX_EPSILON;
			tw.bounds[1][i] = tw.end[i] + tw.size[1][i] + CM_BOX_EPSILON;
		} else {
			tw.bounds[0][i] = tw.end[i] + tw.size[0][i] - CM_BOX_EPSILON;
			tw.bounds[1][i] = tw.start[i] + tw.size[1][i] + CM_BOX_EPSILON;
		}
		if ( idMath::Fabs(tw.size[0][i]) > idMath::Fabs(tw.size[1][i]) ) {
			tw.extents[i] = idMath::Fabs( tw.size[0][i] ) + CM_BOX_EPSILON;
		} else {
			tw.extents[i] = idMath::Fabs( tw.size[1][i] ) + CM_BOX_EPSILON;
		}
	}

	// trace through the model
	// [RU] Запускаем обход дерева модели (та же функция, что и в обычной трассировке, но в режиме проверки позиции).
	idCollisionModelManagerLocal::TraceThroughModel( &tw );

	// [EN] Copy the trace found by TraceThroughModel. fraction again is 1.0 (free) or 0.0 (blocked); endpos is the unchanged start and endAxis is the unchanged trmAxis because the query does not move anything.
	// [RU] Копируем трассировку, найденную TraceThroughModel. fraction снова равен 1.0 (свободно) или 0.0 (заблокировано); endpos — неизменённый start, endAxis — неизменённый trmAxis, потому что запрос ничего не двигает.
	*results = tw.trace;
	results->fraction = ( results->c.contents == 0 );
	results->endpos = start;
	results->endAxis = trmAxis;

	return results->c.contents;
}

/*
==================
idCollisionModelManagerLocal::Contents
==================
*/
/*
===================
[EN] idCollisionModelManagerLocal::Contents: public entry point of the contents query. Validates the model handle and then delegates to ContentsTrm(). Invalid handles print a message and return 0 (empty contents). Note the original validation uses "model > maxModels" instead of ">=", so the check is one position loose; the following "!models[model]" check catches most bad slots.
[RU] idCollisionModelManagerLocal::Contents: публичная точка входа запроса содержимого. Проверяет дескриптор модели и вызывает ContentsTrm(). Неверный дескриптор печатает сообщение и возвращает 0 (пустое содержимое). Заметьте: в оригинальной проверке стоит "model > maxModels" вместо ">=", то есть проверка на одну позицию мягче; следующая проверка "!models[model]" ловит большинство плохих ячеек.
@param start       [EN] Position of the trace model in world space.
                   [RU] Позиция модели трассировки в мировых координатах.
@param trm         [EN] Trace model (shape), or NULL for a point query.
                   [RU] Модель трассировки (форма) или NULL для точечного запроса.
@param trmAxis     [EN] Orientation of the trace model.
                   [RU] Ориентация модели трассировки.
@param contentMask [EN] Bit mask of contents flags to look for.
                   [RU] Битовая маска искомых флагов содержимого.
@param model       [EN] Collision model handle.
                   [RU] Дескриптор коллизионной модели.
@param modelOrigin [EN] Position of the collision model in world space.
                   [RU] Позиция коллизионной модели в мировых координатах.
@param modelAxis   [EN] Orientation of the collision model in world space.
                   [RU] Ориентация коллизионной модели в мировых координатах.
@return [EN] Contents flags found at the trace model's position (0 = free space); also 0 for an invalid model.
        [RU] Найденные флаги содержимого в позиции модели трассировки (0 = свободное пространство); 0 также при неверной модели.
===================
*/
int idCollisionModelManagerLocal::Contents( const idVec3 &start,
									const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
									cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) {
	// [EN] Temporary trace filled by ContentsTrm(); only its contents field is used here.
	// [RU] Временная трассировка, которую заполняет ContentsTrm(); здесь используется только её поле contents.
	trace_t results;

	// [EN] Range check of the handle (see the note about ">" vs ">=" above) and of the model table.
	// [RU] Проверка диапазона дескриптора (см. примечание про ">" и ">=" выше) и таблицы моделей.
	if ( model < 0 || model > idCollisionModelManagerLocal::maxModels || model > MAX_SUBMODELS ) {
		common->Printf("idCollisionModelManagerLocal::Contents: invalid model handle\n");
		return 0;
	}
	// [EN] The model table itself or this slot is NULL: no collision model was loaded for this handle.
	// [RU] Сама таблица моделей или эта ячейка равна NULL: для этого дескриптора коллизионная модель не загружена.
	if ( !idCollisionModelManagerLocal::models || !idCollisionModelManagerLocal::models[model] ) {
		common->Printf("idCollisionModelManagerLocal::Contents: invalid model\n");
		return 0;
	}

	return ContentsTrm( &results, start, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
}
