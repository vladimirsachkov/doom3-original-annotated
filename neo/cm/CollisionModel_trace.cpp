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

Trace through the spatial subdivision

===============================================================================
*/
/*
===============================================================================

[RU] Трассировка через пространственное разбиение модели

===============================================================================
*/

/*
================
idCollisionModelManagerLocal::TraceTrmThroughNode
================
*/
/**
 * [EN] Tests the trace model against all collision geometry stored directly in a
 *      single spatial-subdivision node. The kind of test depends on the mode
 *      flags in tw: position test (already inside solid), rotation, or translation.
 *      Returns as soon as any test reports a hit, because the work structure keeps
 *      the best (earliest) collision found so far.
 * [RU] Проверяет модель трассировки со всей геометрией столкновений, хранящейся
 *      непосредственно в одном узле пространственного разбиения. Вид проверки
 *      зависит от флагов режима в tw: проверка положения (уже внутри твёрдого
 *      тела), вращение или поступательное перемещение. Возврат происходит сразу
 *      при первом же попадании, поскольку рабочая структура хранит лучшее
 *      (самое раннее) найденное столкновение.
 * @param tw [EN] shared collision-detection work structure with the current trace state and cached trace model; [RU] общая рабочая структура обнаружения столкновений с текущим состоянием трассировки и закэшированной моделью трассировки.
 * @param node [EN] spatial-subdivision node whose polygons and brushes are tested; [RU] узел пространственного разбиения, полигоны и браши которого проверяются.
 * @return [EN] nothing (results are written into tw->trace); [RU] ничего (результаты записываются в tw->trace).
 */
void idCollisionModelManagerLocal::TraceTrmThroughNode( cm_traceWork_t *tw, cm_node_t *node ) {
	cm_polygonRef_t *pref;		// [EN] iterator over polygon references stored in this node; [RU] итератор по ссылкам на полигоны, хранящимся в этом узле
	cm_brushRef_t *bref;		// [EN] iterator over brush references stored in this node; [RU] итератор по ссылкам на браши, хранящимся в этом узле

	// position test
	// [RU] проверка положения (поиск уже имеющегося пересечения)
	if ( tw->positionTest ) {
		// if already stuck in solid
		// [RU] если уже застряли в твёрдом теле
		if ( tw->trace.fraction == 0.0f ) {
			return;
		}
		// test if any of the trm vertices is inside a brush
		// [RU] проверяем, находится ли какая-либо вершина модели трассировки внутри браша
		for ( bref = node->brushes; bref; bref = bref->next ) {
			if ( idCollisionModelManagerLocal::TestTrmVertsInBrush( tw, bref->b ) ) {
				return;
			}
		}
		// if just testing a point we're done
		// [RU] если проверяется только точка, на этом всё
		if ( tw->pointTrace ) {
			return;
		}
		// test if the trm is stuck in any polygons
		// [RU] проверяем, не застряла ли модель трассировки в каком-либо полигоне
		for ( pref = node->polygons; pref; pref = pref->next ) {
			if ( idCollisionModelManagerLocal::TestTrmInPolygon( tw, pref->p ) ) {
				return;
			}
		}
	}
	else if ( tw->rotation ) {
		// rotate through all polygons in this leaf
		// [RU] вращаем модель трассировки через все полигоны этого листа
		for ( pref = node->polygons; pref; pref = pref->next ) {
			if ( idCollisionModelManagerLocal::RotateTrmThroughPolygon( tw, pref->p ) ) {
				return;
			}
		}
	}
	else {
		// trace through all polygons in this leaf
		// [RU] трассируем через все полигоны этого листа
		for ( pref = node->polygons; pref; pref = pref->next ) {
			if ( idCollisionModelManagerLocal::TranslateTrmThroughPolygon( tw, pref->p ) ) {
				return;
			}
		}
	}
}

/*
================
idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r
================
*/
//#define NO_SPATIAL_SUBDIVISION
// [EN] Debug-only macro: when defined, the axial BSP tree is skipped and both children are recursed unconditionally.
// [RU] Отладочный макрос: если определён, осевое BSP-дерево игнорируется и оба дочерних узла обходятся без условий.

/**
 * [EN] Recursively walks the axial BSP tree along the straight trace segment p1..p2,
 *      testing every node that overlaps the moving trace-model bounding box and
 *      pruning subtrees that cannot contain an earlier hit. p1f/p2f are the
 *      fractions of the full trace represented by p1/p2, used to stop recursion
 *      once the current best hit is closer than the segment being visited.
 * [RU] Рекурсивно обходит осевое BSP-дерево вдоль прямого отрезка трассировки
 *      p1..p2, проверяя каждый узел, пересекающийся с ограничивающей рамкой
 *      движущейся модели трассировки, и отсекая поддеревья, которые не могут
 *      содержать более раннее попадание. p1f/p2f — доли полной трассировки,
 *      соответствующие p1/p2; они используются, чтобы прекратить рекурсию, когда
 *      текущее лучшее попадание ближе, чем посещаемый отрезок.
 * @param tw [EN] shared collision-detection work structure (ranges, extents, best trace); [RU] общая рабочая структура (диапазоны, экстенты, лучший результат трассировки).
 * @param node [EN] current BSP node to visit; [RU] текущий посещаемый узел BSP-дерева.
 * @param p1f [EN] fraction along the full trace where the current segment starts; [RU] доля полной трассировки, где начинается текущий отрезок.
 * @param p2f [EN] fraction along the full trace where the current segment ends; [RU] доля полной трассировки, где текущий отрезок заканчивается.
 * @param p1 [EN] start point of the current segment in model space; [RU] начальная точка текущего отрезка в пространстве модели.
 * @param p2 [EN] end point of the current segment in model space; [RU] конечная точка текущего отрезка в пространстве модели.
 * @return [EN] nothing (results are accumulated in tw->trace); [RU] ничего (результаты накапливаются в tw->trace).
 */
void idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( cm_traceWork_t *tw, cm_node_t *node, float p1f, float p2f, idVec3 &p1, idVec3 &p2) {
	float		t1, t2, offset;		// [EN] t1/t2: signed distances of p1/p2 to the node plane; offset: trace half-extent along the split axis; [RU] t1/t2: знаковые расстояния от p1/p2 до плоскости узла; offset: половина экстента трассировки вдоль оси разбиения
	float		frac, frac2;		// [EN] segment fractions where the trace volume enters the near child and leaves the far child; [RU] доли отрезка, где объём трассировки входит в ближний дочерний узел и покидает дальний
	float		idist;				// [EN] reciprocal of (t1 - t2), used to compute the interpolation fractions; [RU] величина, обратная (t1 - t2), для вычисления долей интерполяции
	idVec3		mid;				// [EN] intermediate point on the segment at a child-plane crossing; [RU] промежуточная точка на отрезке в месте пересечения с плоскостью узла
	int			side;				// [EN] index of the near child along the trace direction; [RU] индекс ближнего дочернего узла по направлению трассировки
	float		midf;				// [EN] fraction along the full trace corresponding to mid; [RU] доля полной трассировки, соответствующая mid

	if ( !node ) {
		return;
	}

	if ( tw->quickExit ) {
		return;		// stop immediately
		// [RU] немедленно остановиться
	}

	if ( tw->trace.fraction <= p1f ) {
		return;		// already hit something nearer
		// [RU] уже найдено более близкое попадание
	}

	// if we need to test this node for collisions
	// [RU] если в этом узле нужно проверять столкновения
	if ( node->polygons || (tw->positionTest && node->brushes) ) {
		// trace through node with collision data
		// [RU] трассируем через узел, содержащий данные столкновений
		idCollisionModelManagerLocal::TraceTrmThroughNode( tw, node );
	}
	// if already stuck in solid
	// [RU] если уже застряли в твёрдом теле
	if ( tw->positionTest && tw->trace.fraction == 0.0f ) {
		return;
	}
	// if this is a leaf node
	// [RU] если это листовой узел
	if ( node->planeType == -1 ) {
		return;
	}
#ifdef NO_SPATIAL_SUBDIVISION
	// [EN] Debug path: ignore the splitting plane and visit both children with the same segment.
	// [RU] Отладочный путь: игнорируем секущую плоскость и посещаем оба дочерних узла с тем же отрезком.
	idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( tw, node->children[0], p1f, p2f, p1, p2 );
	idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( tw, node->children[1], p1f, p2f, p1, p2 );
	return;
#endif
	// distance from plane for trace start and end
	// [RU] расстояние от плоскости для начала и конца трассировки
	t1 = p1[node->planeType] - node->planeDist;
	t2 = p2[node->planeType] - node->planeDist;
	// adjust the plane distance appropriately for mins/maxs
	// [RU] корректируем расстояние до плоскости с учётом габаритов (mins/maxs) трассировки
	offset = tw->extents[node->planeType];
	// see which sides we need to consider
	// [RU] определяем, какие стороны нужно рассматривать
	if ( t1 >= offset && t2 >= offset ) {
		// [EN] Whole segment lies on the positive side (child 0) beyond the extent, so only that child can be hit.
		// [RU] Весь отрезок лежит на положительной стороне (потомок 0) за пределами экстента, поэтому попадание возможно только в нём.
		idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( tw, node->children[0], p1f, p2f, p1, p2 );
		return;
	}

	if ( t1 < -offset && t2 < -offset ) {
		// [EN] Whole segment lies on the negative side (child 1) beyond the extent, so only that child can be hit.
		// [RU] Весь отрезок лежит на отрицательной стороне (потомок 1) за пределами экстента, поэтому попадание возможно только в нём.
		idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( tw, node->children[1], p1f, p2f, p1, p2 );
		return;
	}

	// [EN] The segment crosses the slab of the splitting plane. Compute the entry (frac)
	// [EN] and exit (frac2) parameters and which child is visited first (side).
	// [RU] Отрезок пересекает слой секущей плоскости. Вычисляем параметр входа (frac)
	// [RU] и выхода (frac2), а также какой дочерний узел посещается первым (side).
	if ( t1 < t2 ) {
		idist = 1.0f / (t1-t2);
		side = 1;
		frac2 = (t1 + offset) * idist;
		frac = (t1 - offset) * idist;
	} else if (t1 > t2) {
		idist = 1.0f / (t1-t2);
		side = 0;
		frac2 = (t1 - offset) * idist;
		frac = (t1 + offset) * idist;
	} else {
		// [EN] Segment is parallel to the plane; choose child 0 and degenerate fractions.
		// [RU] Отрезок параллелен плоскости; выбираем потомок 0 и вырожденные доли.
		side = 0;
		frac = 1.0f;
		frac2 = 0.0f;
	}

	// move up to the node
	// [RU] перемещаемся до узла (в точку входа в слой плоскости)
	if ( frac < 0.0f ) {
		frac = 0.0f;
	}
	else if ( frac > 1.0f ) {
		frac = 1.0f;
	}

	// [EN] Fraction of the full trace at the entry point and its position on the segment.
	// [RU] Доля полной трассировки в точке входа и её позиция на отрезке.
	midf = p1f + (p2f - p1f)*frac;

	mid[0] = p1[0] + frac*(p2[0] - p1[0]);
	mid[1] = p1[1] + frac*(p2[1] - p1[1]);
	mid[2] = p1[2] + frac*(p2[2] - p1[2]);

	// [EN] Visit the child on the starting side first, up to the entry point.
	// [RU] Сначала посещаем дочерний узел со стороны начала отрезка, до точки входа.
	idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( tw, node->children[side], p1f, midf, p1, mid );


	// go past the node
	// [RU] проходим дальше за узел (в точку выхода из слоя плоскости)
	if ( frac2 < 0.0f ) {
		frac2 = 0.0f;
	}
	else if ( frac2 > 1.0f ) {
		frac2 = 1.0f;
	}
		
	midf = p1f + (p2f - p1f)*frac2;

	mid[0] = p1[0] + frac2*(p2[0] - p1[0]);
	mid[1] = p1[1] + frac2*(p2[1] - p1[1]);
	mid[2] = p1[2] + frac2*(p2[2] - p1[2]);

	// [EN] Then visit the opposite child from the exit point to the end of the segment.
	// [RU] Затем посещаем противоположный дочерний узел от точки выхода до конца отрезка.
	idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( tw, node->children[side^1], midf, p2f, mid, p2 );
}

/*
================
idCollisionModelManagerLocal::TraceThroughModel
================
*/
/**
 * [EN] Entry point for tracing the prepared cm_traceWork_t through the collision
 *      model. A pure translation is traced directly through the axial BSP tree.
 *      A rotation is approximated by a sequence of straight translations along
 *      the circle swept by the rotation (chord steps), followed by a final step.
 * [RU] Точка входа для трассировки подготовленной cm_traceWork_t через
 *      коллизионную модель. Чистое поступательное перемещение трассируется
 *      напрямую через осевое BSP-дерево. Вращение аппроксимируется
 *      последовательностью прямолинейных перемещений по окружности, которую
 *      описывает вращение (хордовые шаги), с завершающим шагом в конце.
 * @param tw [EN] fully initialized collision-detection work structure; [RU] полностью инициализированная рабочая структура обнаружения столкновений.
 * @return [EN] nothing (the best hit is stored in tw->trace); [RU] ничего (лучшее попадание сохраняется в tw->trace).
 */
void idCollisionModelManagerLocal::TraceThroughModel( cm_traceWork_t *tw ) {
	float d;			// [EN] arc length covered by the rotation along the circle of radius tw->radius; [RU] длина дуги, описываемой вращением по окружности радиуса tw->radius
	int i, numSteps;	// [EN] i: step counter; numSteps: number of linear approximation steps; [RU] i: счётчик шагов; numSteps: число шагов линейной аппроксимации
	idVec3 start, end;	// [EN] start and end points of the current linear approximation step; [RU] начальная и конечная точки текущего шага линейной аппроксимации
	idRotation rot;		// [EN] temporary rotation used to compute each intermediate point on the approximated circle; [RU] временное вращение для вычисления каждой промежуточной точки аппроксимируемой окружности

	if ( !tw->rotation ) {
		// trace through spatial subdivision and then through leafs
		// [RU] трассируем через пространственное разбиение, а затем через листовые узлы
		idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( tw, tw->model->node, 0, 1, tw->start, tw->end );
	}
	else {
		// approximate the rotation with a series of straight line movements
		// [RU] аппроксимируем вращение серией прямолинейных перемещений
		// total length covered along circle
		// [RU] полная длина, проходимая по окружности
		d = tw->radius * DEG2RAD( tw->angle );
		// if more than one step
		// [RU] если требуется более одного шага
		if ( d > CIRCLE_APPROXIMATION_LENGTH ) {
			// number of steps for the approximation
			// [RU] количество шагов аппроксимации
			// [EN] NOTE: the existing source computes the step count as CIRCLE_APPROXIMATION_LENGTH / d here; comment reflects code as-is.
			// [RU] ПРИМЕЧАНИЕ: существующий исходный код вычисляет число шагов как CIRCLE_APPROXIMATION_LENGTH / d; комментарий отражает код как есть.
			numSteps = (int) (CIRCLE_APPROXIMATION_LENGTH / d);
			// start of approximation
			// [RU] начало аппроксимации
			start = tw->start;
			// trace circle approximation steps through the BSP tree
			// [RU] трассируем шаги аппроксимации окружности через BSP-дерево
			for ( i = 0; i < numSteps; i++ ) {
				// calculate next point on approximated circle
				// [RU] вычисляем следующую точку на аппроксимируемой окружности
				rot.Set( tw->origin, tw->axis, tw->angle * ((float) (i+1) / numSteps) );
				end = start * rot;
				// trace through spatial subdivision and then through leafs
				// [RU] трассируем через пространственное разбиение, а затем через листовые узлы
				idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( tw, tw->model->node, 0, 1, start, end );
				// no need to continue if something was hit already
				// [RU] продолжать не нужно, если уже что-то было задето
				if ( tw->trace.fraction < 1.0f ) {
					return;
				}
				start = end;
			}
		}
		else {
			start = tw->start;
		}
		// last step of the approximation
		// [RU] последний шаг аппроксимации
		idCollisionModelManagerLocal::TraceThroughAxialBSPTree_r( tw, tw->model->node, 0, 1, start, tw->end );
	}
}
