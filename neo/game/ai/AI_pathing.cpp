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
=============================================================================
[EN] File overview (AI_pathing.cpp): navigation helpers for Doom 3 AI.
     The first half implements 2D dynamic obstacle avoidance around moving
     actors/moveables and AAS walls: obstacles are projected onto the plane
     perpendicular to gravity, expanded for the AI bounding box, searched as a
     clockwise/counter-clockwise edge path tree and optimized to the shortest
     path. The second half predicts movement paths (PredictPath with AAS/world
     traces, stepping, sliding, gravity and stop events) and ballistic
     trajectories (Ballistics/PredictTrajectory/TestTrajectory) so monsters can
     steer around blockers and aim projectiles. It directly affects AI
     navigation, dodging and projectile aiming, not player controls or UI.
[RU] Обзор файла (AI_pathing.cpp): навигационные помощники ИИ Doom 3. Первая
     половина реализует 2D-обход динамических препятствий вокруг движущихся
     актёров/предметов и стен AAS: препятствия проецируются на плоскость,
     перпендикулярную гравитации, расширяются на габарит ИИ, ищутся деревом
     путей по рёбрам по/против часовой стрелки и оптимизируются до кратчайшего
     пути. Вторая половина предсказывает траектории движения (PredictPath с
     трассировками AAS/мира, шагами, скольжением, гравитацией и событиями
     остановки) и баллистические траектории (Ballistics/PredictTrajectory/
     TestTrajectory), чтобы монстры обходили преграды и прицеливались.
     Напрямую влияет на навигацию, уклонение и прицел ИИ, а не на управление/UI.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления).
#include "../../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: gameLocal, physics, clip models, AAS, entities, debug render and AI declarations. / [RU] Главный заголовок игры: gameLocal, физика, клип-модели, AAS, сущности, отладочный рендер и объявления ИИ.
#include "../Game_local.h"

/*
=============================================================================
[EN] Existing section comment translated: Dynamic Obstacle Avoidance.
       - assumes the AI lives inside a bounding box aligned with gravity;
       - obstacles near the AI are gathered;
       - if obstacles are found, AAS walls are also treated as obstacles;
       - each obstacle is represented by an oriented bounding box (OBB);
       - each OBB is projected onto a 2D plane orthogonal to AI gravity;
       - the 2D projection windings are expanded for the AI bbox;
       - a path tree is built using clockwise and counter-clockwise edge walks
         along winding edges;
       - the path tree is pruned and optimized;
       - the shortest path is chosen for navigation.
[RU] Перевод существующего комментария раздела: динамический обход препятствий.
       - предполагается, что ИИ находится в ограничивающем боксе, выровненном
         по гравитации;
       - собираются препятствия рядом с ИИ;
       - если препятствия найдены, стены AAS тоже считаются препятствиями;
       - каждое препятствие задаётся ориентированным боксом (OBB);
       - OBB проецируется на 2D-плоскость, ортогональную гравитации ИИ;
       - 2D-контуры проекций расширяются на габарит ИИ;
       - строится дерево путей обходом рёбер контура по часовой и против
         часовой стрелки;
       - дерево путей обрезается и оптимизируется;
       - для навигации выбирается кратчайший путь.
=============================================================================
*/
/*
===============================================================================

	Dynamic Obstacle Avoidance

	- assumes the AI lives inside a bounding box aligned with the gravity direction
	- obstacles in proximity of the AI are gathered
	- if obstacles are found the AAS walls are also considered as obstacles
	- every obstacle is represented by an oriented bounding box (OBB)
	- an OBB is projected onto a 2D plane orthogonal to AI's gravity direction
	- the 2D windings of the projections are expanded for the AI bbox
	- a path tree is build using clockwise and counter clockwise edge walks along the winding edges
	- the path tree is pruned and optimized
	- the shortest path is chosen for navigation

===============================================================================
*/

// [EN] MAX_OBSTACLE_RADIUS: extra world-space radius (256 units) expanded around start->seek segment for obstacle search. / [RU] MAX_OBSTACLE_RADIUS: доп. радиус (256 ед.) вокруг отрезка start->seek для поиска препятствий.
const float MAX_OBSTACLE_RADIUS			= 256.0f;
// [EN] PUSH_OUTSIDE_OBSTACLES: distance (0.5 units) used when pushing a point outside obstacle / expanding windings. / [RU] PUSH_OUTSIDE_OBSTACLES: дистанция (0.5 ед.) выталкивания точки наружу препятствия/расширения контуров.
const float PUSH_OUTSIDE_OBSTACLES		= 0.5f;
// [EN] CLIP_BOUNDS_EPSILON: safety margin (10 units) kept from clip search bounds for path nodes. / [RU] CLIP_BOUNDS_EPSILON: запас (10 ед.) от границ области поиска для узлов пути.
const float CLIP_BOUNDS_EPSILON			= 10.0f;
// [EN] MAX_AAS_WALL_EDGES: max AAS wall edges collected as static obstacles (256). / [RU] MAX_AAS_WALL_EDGES: максимум рёбер стен AAS как статических препятствий (256).
const int 	MAX_AAS_WALL_EDGES			= 256;
// [EN] MAX_OBSTACLES: capacity of the obstacle array (256). / [RU] MAX_OBSTACLES: ёмкость массива препятствий (256).
const int 	MAX_OBSTACLES				= 256;
// [EN] MAX_PATH_NODES: cap on allocated path tree nodes per query (256). / [RU] MAX_PATH_NODES: лимит узлов дерева путей на запрос (256).
const int	MAX_PATH_NODES				= 256;
// [EN] MAX_OBSTACLE_PATH: maximum waypoints in an optimized obstacle path (64). / [RU] MAX_OBSTACLE_PATH: максимум точек оптимизированного пути (64).
const int 	MAX_OBSTACLE_PATH			= 64;

/*
================
[EN] obstacle_t: one projected 2D obstacle used by obstacle avoidance. bounds[2]
     is its 2D axis-aligned bounds for quick rejection; winding is the projected
     (silhouette or wall strip) polygon expanded for the AI bounding box;
     entity is the blocking entity or NULL for an AAS wall. Used by path-tree
     edge walking and collision tests.
[RU] obstacle_t: одно спроецированное 2D-препятствие для обхода. bounds[2] —
     2D AABB для быстрого отсева; winding — спроецированный контур (силуэт или
     стеновая полоса), расширенный на бокс ИИ; entity — блокирующая сущность или
     NULL для стены AAS. Используется при обходе рёбер и проверках столкновений.
================
*/
typedef struct obstacle_s {
	// [EN] 2D axis-aligned bounds of expanded obstacle winding. / [RU] 2D AABB расширенного контура препятствия.
	idVec2				bounds[2];
	// [EN] 2D polygon winding of the expanded projected obstacle. / [RU] 2D-контур расширенной проекции препятствия.
	idWinding2D			winding;
	// [EN] Blocking entity pointer (NULL for AAS wall). / [RU] Указатель блокирующей сущности (NULL для стены AAS).
	idEntity *			entity;
} obstacle_t;

/*
================
[EN] pathNode_t: one node of the obstacle-avoidance path tree. dir is edge
     walk direction (0 or 1), pos 2D position, delta next step vector, dist
     squared distance to seek goal (set during pruning), obstacle/edgeNum index
     of the winding edge being followed (-1 = direct-to-goal edge), numNodes
     depth, parent/children[2] tree links, next intrusive queue pointer and
     Init() resetting defaults.
[RU] pathNode_t: узел дерева обхода препятствий. dir — направление обхода
     (0 или 1), pos — 2D-позиция, delta — вектор следующего шага, dist — квадрат
     расстояния до цели (при обрезке), obstacle/edgeNum — индекс ребра контура
     (-1 = прямо к цели), numNodes — глубина, parent/children[2] — связи дерева,
     next — указатель очереди, Init() сбрасывает значения.
================
*/
typedef struct pathNode_s {
	// [EN] Edge walk direction around obstacle (0 = one way, 1 = opposite). / [RU] Направление обхода препятствия (0/1 — противоположные).
	int					dir;
	// [EN] 2D world position of this path node. / [RU] 2D-позиция узла в мире.
	idVec2				pos;
	// [EN] 2D delta vector to the next node along edge/goal. / [RU] 2D-вектор к следующему узлу по ребру/цели.
	idVec2				delta;
	// [EN] Squared distance to seek position (filled by PrunePathTree). / [RU] Квадрат расстояния до цели (заполняет PrunePathTree).
	float				dist;
	// [EN] Index of obstacle being walked (-1 none). / [RU] Индекс обходимого препятствия (-1 нет).
	int					obstacle;
	// [EN] Index of winding edge currently followed (-1 direct goal). / [RU] Индекс ребра контура (-1 прямо к цели).
	int					edgeNum;
	// [EN] Depth = number of steps from root. / [RU] Глубина = число шагов от корня.
	int					numNodes;
	// [EN] Parent node in path tree (NULL for root). / [RU] Родительский узел дерева (NULL для корня).
	struct pathNode_s *	parent;
	// [EN] Up to two child branches (edge-walk directions). / [RU] До двух дочерних ветвей (направления обхода).
	struct pathNode_s *	children[2];
	// [EN] Intrusive next pointer used by idQueueTemplate. / [RU] Встроенный указатель next для idQueueTemplate.
	struct pathNode_s *	next;
	// [EN] Reset node fields to defaults. / [RU] Сбросить поля узла к значениям по умолчанию.
	void				Init();
} pathNode_t;

/*
================
[EN] pathNode_s::Init: resets a path node: dir=0, zero pos/delta,
     obstacle=-1, edgeNum=-1, numNodes=0, parent/children/next all NULL.
     Called after allocator allocation and on root creation.
[RU] pathNode_s::Init: сбрасывает узел: dir=0, нулевые pos/delta,
     obstacle=-1, edgeNum=-1, numNodes=0, parent/children/next = NULL.
     Вызывается после выделения и при создании корня.
================
*/
void pathNode_s::Init() {
	// [EN] Default edge direction 0. / [RU] Направление обхода по умолчанию 0.
	dir = 0;
	// [EN] Zero position. / [RU] Нулевая позиция.
	pos.Zero();
	// [EN] Zero delta vector. / [RU] Нулевой вектор delta.
	delta.Zero();
	// [EN] No obstacle. / [RU] Препятствия нет.
	obstacle = -1;
	// [EN] No edge being followed. / [RU] Ребро не выбрано.
	edgeNum = -1;
	// [EN] Depth zero. / [RU] Глубина ноль.
	numNodes = 0;
	// [EN] Clear tree/queue links. / [RU] Очистить связи дерева/очереди.
	parent = children[0] = children[1] = next = NULL;
}

// [EN] Global block allocator for path nodes (chunks of 128), reused across obstacle queries. / [RU] Глобальный блочный аллокатор узлов путей (блоки по 128), переиспользуется между запросами.
idBlockAlloc<pathNode_t, 128>	pathNodeAllocator;


/*
============
LineIntersectsPath
============
*/
/*
================
[EN] LineIntersectsPath: tests whether 2D segment start->end crosses the
     polyline from node to root. Builds plane1 through start/end and computes
     signed distance d0 of node position; walks parent chain computing d1 for
     parent. If signs of d0/d1 differ (path edge crosses infinite line), builds
     plane2 through node->pos and parent->pos and tests signed distances d2/d3
     of start/end; if their signs differ too, segments truly intersect ->
     return true. Moves d0=d1 and node=parent up to root; returns false if no
     intersection. Used to test line-of-sight shortcuts to goal.
[RU] LineIntersectsPath: проверяет, пересекает ли 2D-отрезок start->end
     ломаную от node к корню. Строит plane1 через start/end и считает знаковое
     расстояние d0 для позиции узла; идёт по родителям, считая d1. Если знаки
     d0/d1 различаются (ребро пересекает прямую), строит plane2 через
     node->pos и parent->pos и проверяет знаковые расстояния d2/d3 для start/end;
     если их знаки тоже различаются — отрезки пересекаются -> true. Сдвигает
     d0=d1 и node=parent к корню; без пересечений — false. Проверка прямого
     сокращения пути к цели.
@param start [EN] Segment start point / [RU] Начало отрезка
@param end [EN] Segment end point / [RU] Конец отрезка
@param node [EN] Path node whose ancestor chain is tested / [RU] Узел, чья цепочка родителей проверяется
@return [EN] true if segment intersects node-to-root path / [RU] true, если отрезок пересекает путь к корню
================
*/
bool LineIntersectsPath( const idVec2 &start, const idVec2 &end, const pathNode_t *node ) {
	// [EN] Local floats: signed plane distances for path/segment endpoints. / [RU] Локальные float: знаковые расстояния до плоскостей.
	float d0, d1, d2, d3;
	// [EN] Local 3-component 2D planes (normal x,y + offset z). / [RU] Локальные 3-компонентные 2D-плоскости (нормаль x,y + смещение z).
	idVec3 plane1, plane2;

	// [EN] Plane through query segment start/end. / [RU] Плоскость через отрезок start/end.
	plane1 = idWinding2D::Plane2DFromPoints( start, end );
	// [EN] Signed distance of initial node position to plane1. / [RU] Знаковое расстояние начального узла до plane1.
	d0 = plane1.x * node->pos.x + plane1.y * node->pos.y + plane1.z;
	// [EN] Walk node ancestors while parent exists. / [RU] Идти по предкам, пока есть родитель.
	while( node->parent ) {
		// [EN] Signed distance of parent position to plane1. / [RU] Знаковое расстояние родителя до plane1.
		d1 = plane1.x * node->parent->pos.x + plane1.y * node->parent->pos.y + plane1.z;
		// [EN] Path edge crosses query line (opposite side bits)? / [RU] Ребро пути пересекает прямую (разные знаки)?
		if ( FLOATSIGNBITSET( d0 ) ^ FLOATSIGNBITSET( d1 ) ) {
			// [EN] Plane through path edge node->pos .. parent->pos. / [RU] Плоскость через ребро node->pos .. parent->pos.
			plane2 = idWinding2D::Plane2DFromPoints( node->pos, node->parent->pos );
			// [EN] Signed distance of segment start to path-edge plane. / [RU] Расстояние начала отрезка до плоскости ребра.
			d2 = plane2.x * start.x + plane2.y * start.y + plane2.z;
			// [EN] Signed distance of segment end to path-edge plane. / [RU] Расстояние конца отрезка до плоскости ребра.
			d3 = plane2.x * end.x + plane2.y * end.y + plane2.z;
			// [EN] Segment endpoints also on opposite sides of path edge? / [RU] Концы отрезка тоже по разные стороны ребра?
			if ( FLOATSIGNBITSET( d2 ) ^ FLOATSIGNBITSET( d3 ) ) {
				// [EN] True segment intersection found. / [RU] Найдено настоящее пересечение отрезков.
				return true;
			}
		}
		// [EN] Carry parent's distance as new node distance. / [RU] Перенести расстояние родителя как расстояние узла.
		d0 = d1;
		// [EN] Move one step up towards root. / [RU] Подняться на шаг к корню.
		node = node->parent;
	}
	// [EN] No intersection with any path edge. / [RU] Пересечений с рёбрами пути нет.
	return false;
}

/*
============
PointInsideObstacle
============
*/
/*
================
[EN] PointInsideObstacle: returns index of first obstacle containing 2D point,
     or -1. For each obstacle: rejects quickly if point outside obstacle.bounds
     AABB; then uses winding.PointInside(point, 0.1f) tolerance test. Used for
     point-in-obstacle checks and pushing points outside obstacles.
[RU] PointInsideObstacle: возвращает индекс первого препятствия, содержащего
     2D-точку, или -1. Для каждого препятствия: быстрый отсев вне AABB
     obstacle.bounds, затем winding.PointInside(point, 0.1f) с допуском.
     Используется для проверки точки внутри препятствий и выталкивания наружу.
@param obstacles [EN] Obstacle array / [RU] Массив препятствий
@param numObstacles [EN] Number of obstacles / [RU] Число препятствий
@param point [EN] 2D point / [RU] 2D-точка
@return [EN] Containing obstacle index or -1 / [RU] Индекс препятствия или -1
================
*/
int PointInsideObstacle( const obstacle_t *obstacles, const int numObstacles, const idVec2 &point ) {
	// [EN] Local int: obstacle loop index. / [RU] Локальный int: индекс препятствия.
	int i;

	// [EN] Loop over obstacles. / [RU] Цикл по препятствиям.
	for ( i = 0; i < numObstacles; i++ ) {

		// [EN] Local pointer to obstacle's 2D bounds pair. / [RU] Локальный указатель на пару 2D-границ препятствия.
		const idVec2 *bounds = obstacles[i].bounds;
		// [EN] Point outside AABB: skip winding test. / [RU] Точка вне AABB: пропустить проверку контура.
		if ( point.x < bounds[0].x || point.y < bounds[0].y || point.x > bounds[1].x || point.y > bounds[1].y ) {
			// [EN] Next obstacle. / [RU] Следующее препятствие.
			continue;
		}

		// [EN] Not inside expanded winding within 0.1 tolerance? / [RU] Не внутри расширенного контура с допуском 0.1?
		if ( !obstacles[i].winding.PointInside( point, 0.1f ) ) {
			// [EN] Next obstacle. / [RU] Следующее препятствие.
			continue;
		}

		// [EN] Return first containing obstacle index. / [RU] Вернуть индекс первого содержащего препятствия.
		return i;
	}

	// [EN] Point not inside any obstacle. / [RU] Точка не внутри препятствий.
	return -1;
}

/*
============
GetPointOutsideObstacles
============
*/
/*
================
[EN] GetPointOutsideObstacles: pushes 2D point outside all obstacle windings
     and reports which obstacle/edge it came from. Initializes optional outputs
     obstacle/edgeNum to -1. If point inside obstacle bestObstacle: computes
     closest edge of that obstacle winding via oriented planes
     Plane2DFromPoints(w[i+1], w[i], true), signed distance d; picks minimum d
     (bestPlane, bestEdgeNum) (if obstacle is AAS wall entity==NULL, keeps first
     edge). Moves point out along -bestPlane by bestd+PUSH_OUTSIDE_OBSTACLES;
     if resulting point outside all obstacles, writes outputs and returns.
     Otherwise BFS queue over overlapping obstacles: visited array on stack,
     start from bestObstacle; for each queued obstacle i expand its winding w1
     by PUSH_OUTSIDE_OBSTACLES; for unvisited obstacle j with overlapping AABB
     enqueue/mark and expand w2 by 0.2; ray-intersect every edge of w1 against
     w2 (RayIntersection scales/edgeNums); for each of two hits compute
     candidate point = w1[k] + scale*dir; if candidate outside all obstacles,
     track nearest squared distance to original point (bestPoint/bestEdgeNum/
     bestObstacle j). After processing each queued obstacle, if any valid point
     found, set point/outputs and return. If queue exhausted without result,
     warn "GetPointOutsideObstacles: no valid point found". Affects AI start/goal
     correction in obstacle avoidance.
[RU] GetPointOutsideObstacles: выталкивает 2D-точку наружу всех контуров
     препятствий и сообщает препятствие/ребро. Инициализирует необязательные
     выходы obstacle/edgeNum в -1. Если точка внутри bestObstacle: ищет ближайшее
     ребро контура через ориентированные плоскости Plane2DFromPoints(w[i+1],
     w[i], true), знаковое расстояние d; берёт минимум d (bestPlane,
     bestEdgeNum) (для стены AAS entity==NULL — первое ребро). Сдвигает точку по
     -bestPlane на bestd+PUSH_OUTSIDE_OBSTACLES; если новая точка вне всех
     препятствий — выдать выходы и выйти. Иначе BFS по перекрывающимся
     препятствиям: массив visited на стеке, старт с bestObstacle; для каждого
     i в очереди расширяет w1 на PUSH_OUTSIDE_OBSTACLES; для непосещённого j с
     пересекающимся AABB добавляет в очередь/помечает и расширяет w2 на 0.2;
     пересекает луч каждого ребра w1 с w2 (масштабы/edgeNums RayIntersection);
     для двух попаданий считает кандидата w1[k]+scale*dir; если он вне всех
     препятствий — отслеживает ближайший квадрат расстояния до исходной точки
     (bestPoint/bestEdgeNum/bestObstacle j). После обработки элемента очереди,
     если валидная точка найдена, задаёт point/выходы и выходит. При исчерпании
     очереди без результата — предупреждение "no valid point found". Влияет на
     коррекцию старта/цели ИИ при обходе препятствий.
@param obstacles [EN] Obstacle array / [RU] Массив препятствий
@param numObstacles [EN] Number of obstacles / [RU] Число препятствий
@param point [EN] In/out 2D point pushed outside / [RU] Входная/выходная 2D-точка
@param obstacle [EN] Optional output obstacle index (may be NULL) / [RU] Необязательный выход индекса препятствия
@param edgeNum [EN] Optional output edge index (may be NULL) / [RU] Необязательный выход индекса ребра
================
*/
void GetPointOutsideObstacles( const obstacle_t *obstacles, const int numObstacles, idVec2 &point, int *obstacle, int *edgeNum ) {
	// [EN] Local ints: loops, best obstacle/edge, BFS queue bounds, edge hit indices. / [RU] Локальные int: циклы, лучшие препятствие/ребро, границы очереди, индексы рёбер.
	int i, j, k, n, bestObstacle, bestEdgeNum, queueStart, queueEnd, edgeNums[2];
	// [EN] Local floats: plane distance, best distance, two ray hit scales. / [RU] Локальные float: расстояние до плоскости, лучшее расстояние, два масштаба луча.
	float d, bestd, scale[2];
	// [EN] Local planes: current edge plane and best edge plane. / [RU] Локальные плоскости: текущего и лучшего ребра.
	idVec3 plane, bestPlane;
	// [EN] Local 2D vectors: candidate/best points and edge direction. / [RU] Локальные 2D-векторы: кандидат/лучшая точка и направление ребра.
	idVec2 newPoint, dir, bestPoint;
	// [EN] Local pointer: stack-allocated BFS queue of obstacle indices. / [RU] Локальный указатель: стековая очередь BFS индексов препятствий.
	int *queue;
	// [EN] Local pointer: stack-allocated visited flags for obstacles. / [RU] Локальный указатель: стековые флаги посещения препятствий.
	bool *obstacleVisited;
	// [EN] Local 2D windings: expanded winding copies for ray tests. / [RU] Локальные 2D-контуры: расширенные копии для лучей.
	idWinding2D w1, w2;

	// [EN] Optional output obstacle pointer provided? / [RU] Передан необязательный выход obstacle?
	if ( obstacle ) {
		// [EN] Default output obstacle = -1 (none). / [RU] Выход obstacle по умолчанию -1.
		*obstacle = -1;
	}
	// [EN] Optional output edge pointer provided? / [RU] Передан необязательный выход edgeNum?
	if ( edgeNum ) {
		// [EN] Default output edge = -1. / [RU] Выход edgeNum по умолчанию -1.
		*edgeNum = -1;
	}

	// [EN] Find obstacle currently containing original point. / [RU] Найти препятствие, содержащее исходную точку.
	bestObstacle = PointInsideObstacle( obstacles, numObstacles, point );
	// [EN] Point already outside all obstacles? / [RU] Точка уже вне всех препятствий?
	if ( bestObstacle == -1 ) {
		// [EN] Nothing to push: return. / [RU] Выталкивать нечего: выйти.
		return;
	}

	// [EN] Reference to containing obstacle's winding. / [RU] Ссылка на контур содержащего препятствия.
	const idWinding2D &w = obstacles[bestObstacle].winding;
	// [EN] Best plane distance starts infinity. / [RU] Лучшее расстояние до плоскости = бесконечность.
	bestd = idMath::INFINITY;
	// [EN] Default best edge index 0. / [RU] Индекс лучшего ребра по умолчанию 0.
	bestEdgeNum = 0;
	// [EN] Loop over winding edges. / [RU] Цикл по рёбрам контура.
	for ( i = 0; i < w.GetNumPoints(); i++ ) {
		// [EN] Oriented plane through edge reversed direction (outward normal). / [RU] Ориентированная плоскость ребра в обратном направлении (внешняя нормаль).
		plane = idWinding2D::Plane2DFromPoints( w[(i+1)%w.GetNumPoints()], w[i], true );
		// [EN] Signed distance from point to edge plane. / [RU] Знаковое расстояние от точки до плоскости ребра.
		d = plane.x * point.x + plane.y * point.y + plane.z;
		// [EN] Closer edge plane found? / [RU] Найдена более близкая плоскость ребра?
		if ( d < bestd ) {
			// [EN] Remember closest distance. / [RU] Запомнить ближайшее расстояние.
			bestd = d;
			// [EN] Remember closest edge plane. / [RU] Запомнить плоскость ближайшего ребра.
			bestPlane = plane;
			// [EN] Remember closest edge index. / [RU] Запомнить индекс ближайшего ребра.
			bestEdgeNum = i;
		}
		// if this is a wall always try to pop out at the first edge
		// [EN] Existing comment above translated: if obstacle is an AAS wall (entity NULL), always pop out at first edge. / [RU] Перевод комментария выше: если препятствие — стена AAS (entity NULL), выталкивать через первое ребро.
		if ( obstacles[bestObstacle].entity == NULL ) {
			// [EN] Stop scanning wall edges after first. / [RU] Остановить перебор рёбер стены после первого.
			break;
		}
	}

	// [EN] Candidate point pushed out along negative plane normal by bestd+PUSH_OUTSIDE_OBSTACLES. / [RU] Кандидат, вытолкнутый по -нормали плоскости на bestd+PUSH_OUTSIDE_OBSTACLES.
	newPoint = point - ( bestd + PUSH_OUTSIDE_OBSTACLES ) * bestPlane.ToVec2();
	// [EN] Candidate outside all obstacles? / [RU] Кандидат вне всех препятствий?
	if ( PointInsideObstacle( obstacles, numObstacles, newPoint ) == -1 ) {
		// [EN] Accept candidate point. / [RU] Принять точку-кандидата.
		point = newPoint;
		// [EN] Optional output obstacle pointer given? / [RU] Передан выход obstacle?
		if ( obstacle ) {
			// [EN] Report obstacle point was pushed from. / [RU] Сообщить препятствие, из которого вытолкнули.
			*obstacle = bestObstacle;
		}
		// [EN] Optional output edge pointer given? / [RU] Передан выход edgeNum?
		if ( edgeNum ) {
			// [EN] Report edge index used for push. / [RU] Сообщить индекс ребра выталкивания.
			*edgeNum = bestEdgeNum;
		}
		// [EN] Done after simple push. / [RU] Завершить после простого выталкивания.
		return;
	}

	// [EN] Stack-allocate BFS queue for numObstacles ints. / [RU] Выделить на стеке очередь BFS на numObstacles int.
	queue = (int *) _alloca( numObstacles * sizeof( queue[0] ) );
	// [EN] Stack-allocate visited flags array. / [RU] Выделить на стеке массив флагов посещения.
	obstacleVisited = (bool *) _alloca( numObstacles * sizeof( obstacleVisited[0] ) );

	// [EN] Queue front starts at 0. / [RU] Начало очереди 0.
	queueStart = 0;
	// [EN] Queue back starts after seed (1). / [RU] Конец очереди после стартового элемента (1).
	queueEnd = 1;
	// [EN] Seed BFS with initial containing obstacle. / [RU] Запустить BFS с исходного содержащего препятствия.
	queue[0] = bestObstacle;

	// [EN] Clear visited flags for all obstacles. / [RU] Очистить флаги посещения всех препятствий.
	memset( obstacleVisited, 0, numObstacles * sizeof( obstacleVisited[0] ) );
	// [EN] Mark seed obstacle visited. / [RU] Пометить стартовое препятствие посещённым.
	obstacleVisited[bestObstacle] = true;

	// [EN] Reset best candidate distance to infinity. / [RU] Сбросить лучшую дистанцию кандидата в бесконечность.
	bestd = idMath::INFINITY;
	// [EN] BFS loop over queued obstacles (pop i by incrementing queueStart). / [RU] Цикл BFS по препятствиям (i извлекается через queueStart).
	for ( i = queue[0]; queueStart < queueEnd; i = queue[++queueStart] ) {
		// [EN] Copy winding of current obstacle i. / [RU] Скопировать контур текущего препятствия i.
		w1 = obstacles[i].winding;
		// [EN] Expand copy w1 outward by PUSH_OUTSIDE_OBSTACLES. / [RU] Расширить копию w1 на PUSH_OUTSIDE_OBSTACLES.
		w1.Expand( PUSH_OUTSIDE_OBSTACLES );

		// [EN] Test all candidate obstacles j. / [RU] Проверить все препятствия-кандидаты j.
		for ( j = 0; j < numObstacles; j++ ) {
			// if the obstacle has been visited already
			// [EN] Existing comment "if the obstacle has been visited already" translated: skip visited obstacle. / [RU] Перевод комментария «if the obstacle has been visited already»: пропустить посещённое препятствие.
			if ( obstacleVisited[j] ) {
				// [EN] Already visited: next. / [RU] Уже посещено: дальше.
				continue;
			}
			// if the bounds do not intersect
			// [EN] Existing comment "if the bounds do not intersect" translated: quick 2D AABB disjoint test between i and j. / [RU] Перевод комментария «if the bounds do not intersect»: быстрый тест непересечения 2D AABB i и j.
			if ( obstacles[j].bounds[0].x > obstacles[i].bounds[1].x || obstacles[j].bounds[0].y > obstacles[i].bounds[1].y ||
					// [EN] Continuation of AABB disjoint condition. / [RU] Продолжение условия непересечения AABB.
					obstacles[j].bounds[1].x < obstacles[i].bounds[0].x || obstacles[j].bounds[1].y < obstacles[i].bounds[0].y ) {
				// [EN] Disjoint bounds: skip j. / [RU] Границы не пересекаются: пропустить j.
				continue;
			}

			// [EN] Enqueue overlapping obstacle j. / [RU] Добавить в очередь перекрывающее препятствие j.
			queue[queueEnd++] = j;
			// [EN] Mark j visited. / [RU] Пометить j посещённым.
			obstacleVisited[j] = true;

			// [EN] Copy winding of neighbor obstacle j. / [RU] Скопировать контур соседнего препятствия j.
			w2 = obstacles[j].winding;
			// [EN] Expand w2 slightly by 0.2 for robust ray hits. / [RU] Немного расширить w2 на 0.2 для надёжных лучей.
			w2.Expand( 0.2f );

			// [EN] Loop over edges k of w1. / [RU] Цикл по рёбрам k контура w1.
			for ( k = 0; k < w1.GetNumPoints(); k++ ) {
				// [EN] Edge direction vector of w1. / [RU] Вектор ребра контура w1.
				dir = w1[(k+1)%w1.GetNumPoints()] - w1[k];
				// [EN] Ray from w1 edge vertex along edge intersects w2? Skip if no. / [RU] Луч из вершины ребра w1 вдоль ребра пересекает w2? Пропустить если нет.
				if ( !w2.RayIntersection( w1[k], dir, scale[0], scale[1], edgeNums ) ) {
					// [EN] No intersection: next edge. / [RU] Нет пересечения: следующее ребро.
					continue;
				}
				// [EN] Process both ray hit scales. / [RU] Обработать оба масштаба попаданий луча.
				for ( n = 0; n < 2; n++ ) {
					// [EN] Candidate point at hit n. / [RU] Точка-кандидат попадания n.
					newPoint = w1[k] + scale[n] * dir;
					// [EN] Candidate outside all obstacle windings? / [RU] Кандидат вне всех контуров препятствий?
					if ( PointInsideObstacle( obstacles, numObstacles, newPoint ) == -1 ) {
						// [EN] Squared distance from candidate to original point. / [RU] Квадрат расстояния от кандидата до исходной точки.
						d = ( newPoint - point ).LengthSqr();
						// [EN] Closer candidate than previous best? / [RU] Кандидат ближе предыдущего лучшего?
						if ( d < bestd ) {
							// [EN] Remember new best distance. / [RU] Запомнить новую лучшую дистанцию.
							bestd = d;
							// [EN] Remember best candidate point. / [RU] Запомнить лучшую точку-кандидата.
							bestPoint = newPoint;
							// [EN] Remember edge index on neighbor j. / [RU] Запомнить индекс ребра соседа j.
							bestEdgeNum = edgeNums[n];
							// [EN] Remember obstacle j as containing/blocking. / [RU] Запомнить препятствие j.
							bestObstacle = j;
						}
					}
				}
			}
		}

		// [EN] Found valid point while processing current BFS obstacle? / [RU] Найдена валидная точка при обработке текущего препятствия BFS?
		if ( bestd < idMath::INFINITY ) {
			// [EN] Output best point. / [RU] Выдать лучшую точку.
			point = bestPoint;
			// [EN] Optional obstacle pointer? / [RU] Необязательный указатель obstacle?
			if ( obstacle ) {
				// [EN] Output best obstacle index. / [RU] Выдать индекс лучшего препятствия.
				*obstacle = bestObstacle;
			}
			// [EN] Optional edge pointer? / [RU] Необязательный указатель edgeNum?
			if ( edgeNum ) {
				// [EN] Output best edge index. / [RU] Выдать индекс лучшего ребра.
				*edgeNum = bestEdgeNum;
			}
			// [EN] Done after BFS found point. / [RU] Завершить после найденной BFS точки.
			return;
		}
	}
	// [EN] Warn when no valid point could be found by BFS. / [RU] Предупредить, что валидная точка не найдена.
	gameLocal.Warning( "GetPointOutsideObstacles: no valid point found" );
}

/*
============
GetFirstBlockingObstacle
============
*/
/*
================
[EN] GetFirstBlockingObstacle: finds the first obstacle hit by movement ray
     startPos -> startPos+delta. Builds swept 2D AABB bounds: start ±
     CM_BOX_EPSILON and extends the side matching delta sign by delta.x/delta.y
     (FLOATSIGNBITNOTSET selects upper when positive, lower when negative).
     blockingScale=INFINITY, dist=|delta|; loops obstacles skipping
     skipObstacle, skips bounds-disjoint; tests winding.RayIntersection(
     startPos, delta, scale1, scale2, edgeNums); accepts nearest scale1 when
     scale1<blockingScale and scale1*dist>-0.01 and scale2*dist>0.01, storing
     blockingScale, blockingObstacle and blockingEdgeNum=edgeNums[0]. Returns
     true if blockingScale < 1.0 (hit before full delta). Drives path tree
     branching when a segment is blocked.
[RU] GetFirstBlockingObstacle: находит первое препятствие на луче движения
     startPos -> startPos+delta. Строит сметаемый 2D AABB: start ±
     CM_BOX_EPSILON, расширяя сторону по знаку delta на delta.x/delta.y
     (FLOATSIGNBITNOTSET выбирает верх при положительном, низ при отрицательном).
     blockingScale=INFINITY, dist=|delta|; перебирает препятствия, пропуская
     skipObstacle и непересекающиеся AABB; проверяет winding.RayIntersection(
     startPos, delta, scale1, scale2, edgeNums); принимает ближайший scale1 при
     scale1<blockingScale, scale1*dist>-0.01 и scale2*dist>0.01, сохраняя
     blockingScale, blockingObstacle и blockingEdgeNum=edgeNums[0]. Возвращает
     true при blockingScale < 1.0 (попадание до конца delta). Управляет
     ветвлением дерева при блокировке сегмента.
@param obstacles [EN] Obstacle array / [RU] Массив препятствий
@param numObstacles [EN] Number of obstacles / [RU] Число препятствий
@param skipObstacle [EN] Obstacle index to ignore (-1 none) / [RU] Игнорируемый индекс (-1 нет)
@param startPos [EN] Ray start 2D / [RU] Начало луча 2D
@param delta [EN] Movement delta 2D / [RU] Дельта движения 2D
@param blockingScale [EN] Output fraction 0..1 along delta / [RU] Выходная доля 0..1 вдоль delta
@param blockingObstacle [EN] Output blocking obstacle index / [RU] Выходной индекс препятствия
@param blockingEdgeNum [EN] Output hit edge index / [RU] Выходной индекс ребра
@return [EN] true if blocked before end of delta / [RU] true, если заблокировано до конца delta
================
*/
bool GetFirstBlockingObstacle( const obstacle_t *obstacles, int numObstacles, int skipObstacle, const idVec2 &startPos, const idVec2 &delta, float &blockingScale, int &blockingObstacle, int &blockingEdgeNum ) {
	// [EN] Local ints: obstacle loop index and two hit edge indices. / [RU] Локальные int: индекс препятствия и два индекса рёбер.
	int i, edgeNums[2];
	// [EN] Local floats: delta length and two ray scales. / [RU] Локальные float: длина delta и два масштаба луча.
	float dist, scale1, scale2;
	// [EN] Local 2D AABB of swept movement segment. / [RU] Локальный 2D AABB сметаемого отрезка.
	idVec2 bounds[2];

	// get bounds for the current movement delta
	// [EN] Existing comment "get bounds for the current movement delta" translated: startPos minus epsilon for both axes. / [RU] Перевод комментария «get bounds for the current movement delta»: startPos минус эпсилон по обеим осям.
	bounds[0] = startPos - idVec2( CM_BOX_EPSILON, CM_BOX_EPSILON );
	// [EN] StartPos plus epsilon upper corner. / [RU] Верхний угол startPos + эпсилон.
	bounds[1] = startPos + idVec2( CM_BOX_EPSILON, CM_BOX_EPSILON );
	// [EN] Extend X bound by delta.x on side of movement sign. / [RU] Расширить границу X на delta.x в сторону знака движения.
	bounds[FLOATSIGNBITNOTSET(delta.x)].x += delta.x;
	// [EN] Extend Y bound by delta.y on side of movement sign. / [RU] Расширить границу Y на delta.y в сторону знака движения.
	bounds[FLOATSIGNBITNOTSET(delta.y)].y += delta.y;

	// test for obstacles blocking the path
	// [EN] Existing comment "test for obstacles blocking the path" translated: no block found yet (infinite scale). / [RU] Перевод комментария «test for obstacles blocking the path»: блокировка ещё не найдена (бесконечный масштаб).
	blockingScale = idMath::INFINITY;
	// [EN] Length of full movement delta. / [RU] Длина полного движения delta.
	dist = delta.Length();
	// [EN] Loop over obstacles. / [RU] Цикл по препятствиям.
	for ( i = 0; i < numObstacles; i++ ) {
		// [EN] Skip excluded obstacle (the one being walked around). / [RU] Пропустить исключённое препятствие (обходимое).
		if ( i == skipObstacle ) {
			// [EN] Continue loop. / [RU] Продолжить цикл.
			continue;
		}
		// [EN] Swept AABB disjoint from obstacle AABB? / [RU] Сметаемый AABB не пересекает AABB препятствия?
		if ( bounds[0].x > obstacles[i].bounds[1].x || bounds[0].y > obstacles[i].bounds[1].y ||
				// [EN] Continuation of AABB disjoint test. / [RU] Продолжение теста непересечения AABB.
				bounds[1].x < obstacles[i].bounds[0].x || bounds[1].y < obstacles[i].bounds[0].y ) {
			// [EN] Skip non-overlapping obstacle. / [RU] Пропустить непересекающее препятствие.
			continue;
		}
		// [EN] Ray startPos+delta intersects obstacle winding? / [RU] Луч startPos+delta пересекает контур препятствия?
		if ( obstacles[i].winding.RayIntersection( startPos, delta, scale1, scale2, edgeNums ) ) {
			// [EN] Valid nearer hit not behind/too close to ray start? / [RU] Валидное более близкое попадание не позади/вплотную к старту?
			if ( scale1 < blockingScale && scale1 * dist > -0.01f && scale2 * dist > 0.01f ) {
				// [EN] Remember earliest hit fraction. / [RU] Запомнить долю первого попадания.
				blockingScale = scale1;
				// [EN] Remember blocking obstacle index. / [RU] Запомнить индекс препятствия.
				blockingObstacle = i;
				// [EN] Remember hit edge index. / [RU] Запомнить индекс ребра попадания.
				blockingEdgeNum = edgeNums[0];
			}
		}
	}
	// [EN] Blocked if hit occurs before full delta (scale < 1). / [RU] Заблокировано, если попадание до конца delta (scale < 1).
	return ( blockingScale < 1.0f );
}

/*
============
GetObstacles
============
*/
/*
================
[EN] GetObstacles: gathers dynamic obstacles for obstacle avoidance and builds
     their expanded 2D windings. Starts seekDelta=seekPos-startPos; computes
     expBounds = physics 2D bounds ± CM_BOX_EPSILON; projects physics abs
     bounds along -gravityNormal into (stepHeight, headHeight) and adds
     aas maxStepHeight to stepHeight. clipBounds = startPos/seekPos bounds
     expanded MAX_OBSTACLE_RADIUS; clipMask = physics clip mask; queries
     ClipModelsTouchingBounds for trace models. For each clip model:
       - actors (idActor): skip self physics, ignore entity, dead health<=0;
         if actor velocity length >10 and physics velocity >10 and same
         direction dot>0 (moving together), skip; moveables always obstacles;
         all other entities skipped;
       - skip if obstacle can be stepped over: vertical projection max <
         stepHeight or min > headHeight;
       - project clipModel oriented box onto gravity plane via
         idBox::GetParallelProjectionSilhouetteVerts; build 2D obstacle winding
         from silhouette verts; debug white arrows if ai_showObstacleAvoidance;
         expand winding.ExpandForAxialBox(expBounds) for AI bbox; store bounds
         and entity.
     If no obstacles -> return 0. If start point not inside obstacle and path
     start->seek is not blocked by GetFirstBlockingObstacle -> return 0 (AAS
     path already valid). Otherwise if aas: collect TFL_WALK wall edges of
     areaNum in clipBounds (max MAX_AAS_WALL_EDGES), sort them, build wall
     obstacle strips for each edge: winding [end, start, start-edgeDir-
     edgeNormal*halfBoundsSize, end+edgeDir-edgeNormal*halfBoundsSize], adjust
     shared corners using last/next edge vertex/normal, store bounds, entity
     NULL. Debug green arrows for all obstacles when ai_showObstacleAvoidance.
     Returns numObstacles. Core of AI detour generation around characters/
     moveables/walls. Note stock code assumes clipModel->GetEntity() non-NULL.
[RU] GetObstacles: собирает динамические препятствия для обхода и строит их
     расширенные 2D-контуры. seekDelta=seekPos-startPos; expBounds = 2D bounds
     физики ± CM_BOX_EPSILON; проекция abs bounds физики вдоль -gravityNormal в
     (stepHeight, headHeight), к stepHeight добавляется aas->maxStepHeight.
     clipBounds = bounds отрезка startPos/seekPos, расширенные на
     MAX_OBSTACLE_RADIUS; clipMask = маска клипа физики; запрос
     ClipModelsTouchingBounds по trace-моделям. Для каждой клип-модели:
       - актёры (idActor): пропуск себя, ignore-сущности и мёртвых health<=0;
         если скорость актёра >10 и скорость физики >10 и направления
         совпадают (dot>0) — пропуск; moveables всегда препятствия; остальные
         сущности пропускаются;
       - пропуск если можно перешагнуть: вертикальная проекция max <
         stepHeight или min > headHeight;
       - ориентированный бокс клипа проецируется на плоскость гравитации через
         idBox::GetParallelProjectionSilhouetteVerts; из силуэта строится 2D-контур;
         при ai_showObstacleAvoidance — белые отладочные стрелки; контур
         расширяется ExpandForAxialBox(expBounds) на габарит ИИ; сохраняются
         bounds и entity.
     Если препятствий нет — вернуть 0. Если старт не внутри препятствия и
     отрезок start->seek не блокируется GetFirstBlockingObstacle — вернуть 0
     (путь AAS уже валиден). Иначе при aas: собрать рёбра стен TFL_WALK области
     areaNum в clipBounds (до MAX_AAS_WALL_EDGES), отсортировать, построить
     полосы стен для каждого ребра: контур [end, start, start-edgeDir-
     edgeNormal*halfBoundsSize, end+edgeDir-edgeNormal*halfBoundsSize], с
     поправкой общих углов по вершинам/нормалям соседних рёбер; bounds, entity
     NULL. При ai_showObstacleAvoidance — зелёные стрелки всех препятствий.
     Возвращает numObstacles. Основа построения обхода ИИ вокруг персонажей/
     предметов/стен. Оригинал предполагает clipModel->GetEntity() != NULL.
@param physics [EN] AI physics object / [RU] Физика ИИ
@param aas [EN] AAS navigation or NULL / [RU] AAS-навигация или NULL
@param ignore [EN] Entity to ignore (e.g. enemy) / [RU] Игнорируемая сущность (враг)
@param areaNum [EN] AAS area of AI / [RU] Область AAS ИИ
@param startPos [EN] AI start position / [RU] Стартовая позиция ИИ
@param seekPos [EN] Desired seek position / [RU] Желаемая цель
@param obstacles [EN] Output obstacle array / [RU] Выходной массив препятствий
@param maxObstacles [EN] Capacity of output array / [RU] Ёмкость массива
@param clipBounds [EN] Output search bounds / [RU] Выходные границы поиска
@return [EN] Number of obstacles gathered / [RU] Число собранных препятствий
================
*/
int GetObstacles( const idPhysics *physics, const idAAS *aas, const idEntity *ignore, int areaNum, const idVec3 &startPos, const idVec3 &seekPos, obstacle_t *obstacles, int maxObstacles, idBounds &clipBounds ) {
	// [EN] Local ints: loops, clip model count, obstacle count, vert count, clip mask, blocking results. / [RU] Локальные int: циклы, число клипов/препятствий/вершин, маска, результаты блокировки.
	int i, j, numListedClipModels, numObstacles, numVerts, clipMask, blockingObstacle, blockingEdgeNum;
	// [EN] Local arrays: wall edge indices and vertex numbers for wall strips. / [RU] Локальные массивы: индексы рёбер стен и номера вершин для полос.
	int wallEdges[MAX_AAS_WALL_EDGES], numWallEdges, verts[2], lastVerts[2], nextVerts[2];
	// [EN] Local floats: step/head heights and blocking scale/min/max projection. / [RU] Локальные float: высоты шага/головы и масштаб блокировки/проекции.
	float stepHeight, headHeight, blockingScale, min, max;
	// [EN] Local vectors: seek direction, silhouette verts, wall edge endpoints. / [RU] Локальные векторы: направление цели, вершины силуэта, концы рёбер стен.
	idVec3 seekDelta, silVerts[32], start, end, nextStart, nextEnd;
	// [EN] Local 2D vectors: AI expanded bounds and wall edge directions/normals. / [RU] Локальные 2D-векторы: расширенные границы ИИ и направления/нормали рёбер.
	idVec2 expBounds[2], edgeDir, edgeNormal, nextEdgeDir, nextEdgeNormal, lastEdgeNormal;
	// [EN] Local 2D vector: unused obstacle delta variable in stock code. / [RU] Локальный 2D-вектор: неиспользуемая переменная obDelta в оригинале.
	idVec2 obDelta;
	// [EN] Local pointer: physics of obstacle actor. / [RU] Локальный указатель: физика актёра-препятствия.
	idPhysics *obPhys;
	// [EN] Local box: obstacle oriented box for projection. / [RU] Локальный бокс: ориентированный бокс препятствия для проекции.
	idBox box;
	// [EN] Local pointer: entity owning obstacle clip model. / [RU] Локальный указатель: сущность-владелец клипа.
	idEntity *obEnt;
	// [EN] Local pointer: current clip model. / [RU] Локальный указатель: текущая клип-модель.
	idClipModel *clipModel;
	// [EN] Local array: clip models touching search bounds. / [RU] Локальный массив: клип-модели в границах поиска.
	idClipModel *clipModelList[ MAX_GENTITIES ];

	// [EN] Start with zero obstacles. / [RU] Начать с нуля препятствий.
	numObstacles = 0;

	// [EN] 3D delta from start to seek position. / [RU] 3D-дельта от старта к цели.
	seekDelta = seekPos - startPos;
	// [EN] AI 2D lower bounds minus collision epsilon. / [RU] Нижние 2D-границы ИИ минус эпсилон.
	expBounds[0] = physics->GetBounds()[0].ToVec2() - idVec2( CM_BOX_EPSILON, CM_BOX_EPSILON );
	// [EN] AI 2D upper bounds plus collision epsilon. / [RU] Верхние 2D-границы ИИ плюс эпсилон.
	expBounds[1] = physics->GetBounds()[1].ToVec2() + idVec2( CM_BOX_EPSILON, CM_BOX_EPSILON );

	// [EN] Project AI abs bounds along -gravity normal to get stepHeight/headHeight limits. / [RU] Спроецировать abs bounds ИИ вдоль -гравитации в пределы stepHeight/headHeight.
	physics->GetAbsBounds().AxisProjection( -physics->GetGravityNormal(), stepHeight, headHeight );
	// [EN] Raise steppable height threshold by AAS maxStepHeight. / [RU] Увеличить порог перешагивания на AAS maxStepHeight.
	stepHeight += aas->GetSettings()->maxStepHeight;

	// clip bounds for the obstacle search space
	// [EN] Existing comment "clip bounds for the obstacle search space" translated: initialize bounds at startPos. / [RU] Перевод комментария «clip bounds for the obstacle search space»: инициализировать границы в startPos.
	clipBounds[0] = clipBounds[1] = startPos;
	// [EN] Include seek position in search bounds. / [RU] Включить цель в границы поиска.
	clipBounds.AddPoint( seekPos );
	// [EN] Expand search bounds by MAX_OBSTACLE_RADIUS. / [RU] Расширить границы на MAX_OBSTACLE_RADIUS.
	clipBounds.ExpandSelf( MAX_OBSTACLE_RADIUS );
	// [EN] Use AI physics clip mask for obstacle query. / [RU] Использовать маску клипа физики ИИ для поиска.
	clipMask = physics->GetClipMask();

	// find all obstacles touching the clip bounds
	// [EN] Existing comment "find all obstacles touching the clip bounds" translated: list clip models in clipBounds matching clipMask. / [RU] Перевод комментария «find all obstacles touching the clip bounds»: собрать клипы в clipBounds по clipMask.
	numListedClipModels = gameLocal.clip.ClipModelsTouchingBounds( clipBounds, clipMask, clipModelList, MAX_GENTITIES );

	// [EN] Loop over listed clip models until obstacle capacity reached. / [RU] Цикл по найденным клипам до заполнения массива препятствий.
	for ( i = 0; i < numListedClipModels && numObstacles < MAX_OBSTACLES; i++ ) {
		// [EN] Current clip model. / [RU] Текущая клип-модель.
		clipModel = clipModelList[i];
		// [EN] Owning entity of clip model. / [RU] Сущность-владелец клип-модели.
		obEnt = clipModel->GetEntity();

		// [EN] Only trace models can be obstacles. / [RU] Только trace-модели могут быть препятствиями.
		if ( !clipModel->IsTraceModel() ) {
			// [EN] Skip non-trace model. / [RU] Пропустить не trace-модель.
			continue;
		}

		// [EN] Is obstacle an actor (monster/NPC/player)? / [RU] Препятствие — актёр (монстр/NPC/игрок)?
		if ( obEnt->IsType( idActor::Type ) ) {
			// [EN] Get actor physics. / [RU] Получить физику актёра.
			obPhys = obEnt->GetPhysics();
			// ignore myself, my enemy, and dead bodies
			// [EN] Existing comment above translated: ignore self physics, ignore entity (enemy) and dead actors (health<=0). / [RU] Перевод комментария выше: игнорировать себя, ignore-сущность (врага) и мёртвых (health<=0).
			if ( ( obPhys == physics ) || ( obEnt == ignore ) || ( obEnt->health <= 0 ) ) {
				// [EN] Skip ignored actor. / [RU] Пропустить игнорируемого актёра.
				continue;
			}
			// if the actor is moving
			// [EN] Existing comment "if the actor is moving" translated: local vector v1 = actor linear velocity. / [RU] Перевод комментария «if the actor is moving»: локальный вектор v1 = линейная скорость актёра.
			idVec3 v1 = obPhys->GetLinearVelocity();
			// [EN] Actor moving faster than 10 units/s? / [RU] Актёр движется быстрее 10 ед/с?
			if ( v1.LengthSqr() > Square( 10.0f ) ) {
				// [EN] Local vector v2 = AI physics linear velocity. / [RU] Локальный вектор v2 = линейная скорость физики ИИ.
				idVec3 v2 = physics->GetLinearVelocity();
				// [EN] AI also moving faster than 10 units/s? / [RU] ИИ тоже движется быстрее 10 ед/с?
				if ( v2.LengthSqr() > Square( 10.0f ) ) {
					// if moving in about the same direction
					// [EN] Existing comment "if moving in about the same direction" translated: positive dot means moving together; skip obstacle. / [RU] Перевод комментария «if moving in about the same direction»: положительный dot — движутся вместе; пропустить.
					if ( v1 * v2 > 0.0f ) {
						// [EN] Skip actor moving in same direction. / [RU] Пропустить актёра, идущего в ту же сторону.
						continue;
					}
				}
			}
		// [EN] Else if obstacle is a moveable physics object. / [RU] Иначе если препятствие — движимый физический объект.
		} else if ( obEnt->IsType( idMoveable::Type ) ) {
			// moveables are considered obstacles
		// [EN] Existing comment "moveables are considered obstacles" translated; otherwise ignore all other entity types. / [RU] Перевод комментария «moveables are considered obstacles»; иначе все прочие типы сущностей игнорировать.
		} else {
			// ignore everything else
			// [EN] Existing comment "ignore everything else" translated: skip static/world-like entities. / [RU] Перевод комментария «ignore everything else»: пропустить прочие сущности.
			continue;
		}

		// check if we can step over the object
		// [EN] Existing comment "check if we can step over the object" translated: project obstacle abs bounds along vertical axis to min/max heights. / [RU] Перевод комментария «check if we can step over the object»: спроецировать abs bounds препятствия по вертикали в min/max.
		clipModel->GetAbsBounds().AxisProjection( -physics->GetGravityNormal(), min, max );
		// [EN] Entire obstacle below step height or above head height? / [RU] Препятствие целиком ниже шага или выше головы?
		if ( max < stepHeight || min > headHeight ) {
			// can step over this one
			// [EN] Existing comment "can step over this one" translated: skip obstacle AI can ignore. / [RU] Перевод комментария «can step over this one»: пропустить препятствие, которое можно перешагнуть.
			continue;
		}

		// project a box containing the obstacle onto the floor plane
		// [EN] Existing comment "project a box containing the obstacle onto the floor plane" translated: build oriented box from clip model local bounds/origin/axis. / [RU] Перевод комментария «project a box containing the obstacle onto the floor plane»: построить ориентированный бокс из bounds/origin/axis клипа.
		box = idBox( clipModel->GetBounds(), clipModel->GetOrigin(), clipModel->GetAxis() );
		// [EN] Compute silhouette vertices of box projected along AI gravity direction. / [RU] Вычислить вершины силуэта бокса вдоль гравитации ИИ.
		numVerts = box.GetParallelProjectionSilhouetteVerts( physics->GetGravityNormal(), silVerts );

		// create a 2D winding for the obstacle;
		// [EN] Existing comment "create a 2D winding for the obstacle;" translated: take next obstacle slot and clear winding. / [RU] Перевод комментария «create a 2D winding for the obstacle;»: взять следующий слот препятствия и очистить контур.
		obstacle_t &obstacle = obstacles[numObstacles++];
		// [EN] Clear obstacle 2D winding. / [RU] Очистить 2D-контур препятствия.
		obstacle.winding.Clear();
		// [EN] Loop over silhouette vertices. / [RU] Цикл по вершинам силуэта.
		for ( j = 0; j < numVerts; j++ ) {
			// [EN] Add projected 2D point to obstacle winding. / [RU] Добавить спроецированную 2D-точку в контур.
			obstacle.winding.AddPoint( silVerts[j].ToVec2() );
		}

		// [EN] Developer obstacle visualization enabled? / [RU] Включена отладочная визуализация препятствий?
		if ( ai_showObstacleAvoidance.GetBool() ) {
			// [EN] Loop silhouette verts for debug arrows. / [RU] Цикл по вершинам силуэта для отладочных стрелок.
			for ( j = 0; j < numVerts; j++ ) {
				// [EN] Place debug silhouette at AI start height. / [RU] Поместить отладочный силуэт на высоту старта ИИ.
				silVerts[j].z = startPos.z;
			}
			// [EN] Connect each silhouette vertex to next with debug arrow. / [RU] Соединить вершины силуэта отладочными стрелками.
			for ( j = 0; j < numVerts; j++ ) {
				// [EN] Draw white arrow along projected silhouette edge. / [RU] Нарисовать белую стрелку вдоль ребра силуэта.
				gameRenderWorld->DebugArrow( colorWhite, silVerts[j], silVerts[(j+1)%numVerts], 4 );
			}
		}

		// expand the 2D winding for collision with a 2D box
		// [EN] Existing comment "expand the 2D winding for collision with a 2D box" translated: Minkowski-expand obstacle winding by AI expanded bounds. / [RU] Перевод комментария «expand the 2D winding for collision with a 2D box»: расширить контур препятствия на габарит ИИ.
		obstacle.winding.ExpandForAxialBox( expBounds );
		// [EN] Compute 2D AABB of expanded winding. / [RU] Вычислить 2D AABB расширенного контура.
		obstacle.winding.GetBounds( obstacle.bounds );
		// [EN] Remember owning entity (NULL only for walls created later). / [RU] Запомнить сущность-владельца (NULL только у стен позже).
		obstacle.entity = obEnt;
	}

	// if there are no dynamic obstacles the path should be through valid AAS space
	// [EN] Existing comment "if there are no dynamic obstacles the path should be through valid AAS space" translated: return 0 obstacles. / [RU] Перевод комментария «if there are no dynamic obstacles the path should be through valid AAS space»: вернуть 0 препятствий.
	if ( numObstacles == 0 ) {
		// [EN] No avoidance needed. / [RU] Обход не требуется.
		return 0;
	}

	// if the current path doesn't intersect any dynamic obstacles the path should be through valid AAS space
	// [EN] Existing comment above translated: if start is outside obstacles, test whether direct segment start->seek is blocked. / [RU] Перевод комментария выше: если старт вне препятствий, проверить блокировку прямого отрезка start->seek.
	if ( PointInsideObstacle( obstacles, numObstacles, startPos.ToVec2() ) == -1 ) {
		// [EN] If no obstacle blocks direct path in 2D, AAS route is valid. / [RU] Если прямой путь в 2D не заблокирован, маршрут AAS валиден.
		if ( !GetFirstBlockingObstacle( obstacles, numObstacles, -1, startPos.ToVec2(), seekDelta.ToVec2(), blockingScale, blockingObstacle, blockingEdgeNum ) ) {
			// [EN] Return no obstacles needed. / [RU] Вернуть 0 (обход не нужен).
			return 0;
		}
	}

	// create obstacles for AAS walls
	// [EN] Existing comment "create obstacles for AAS walls" translated: only if AAS available; build wall strips behind walk edges. / [RU] Перевод комментария «create obstacles for AAS walls»: при наличии AAS построить полосы стен за рёбрами ходьбы.
	if ( aas ) {
		// [EN] Half AI expanded bounds width for wall thickness. / [RU] Половина ширины габарита ИИ для толщины стены.
		float halfBoundsSize = ( expBounds[ 1 ].x - expBounds[ 0 ].x ) * 0.5f;

		// [EN] Collect AAS wall edges of area inside clipBounds for TFL_WALK. / [RU] Собрать рёбра стен AAS области в clipBounds для TFL_WALK.
		numWallEdges = aas->GetWallEdges( areaNum, clipBounds, TFL_WALK, wallEdges, MAX_AAS_WALL_EDGES );
		// [EN] Sort wall edges around area boundary. / [RU] Отсортировать рёбра стен по границе области.
		aas->SortWallEdges( wallEdges, numWallEdges );

		// [EN] Clear previous edge vertex numbers. / [RU] Сбросить номера вершин предыдущего ребра.
		lastVerts[0] = lastVerts[1] = 0;
		// [EN] Clear previous edge normal. / [RU] Сбросить нормаль предыдущего ребра.
		lastEdgeNormal.Zero();
		// [EN] Clear next edge vertex numbers. / [RU] Сбросить номера вершин следующего ребра.
		nextVerts[0] = nextVerts[1] = 0;
		// [EN] Loop over wall edges while obstacle capacity allows. / [RU] Цикл по рёбрам стен, пока есть место в препятствиях.
		for ( i = 0; i < numWallEdges && numObstacles < MAX_OBSTACLES; i++ ) {
			// [EN] Get start/end world points of wall edge i. / [RU] Получить мировые точки start/end ребра стены i.
            aas->GetEdge( wallEdges[i], start, end );
			// [EN] Get AAS vertex numbers for edge i. / [RU] Получить номера вершин AAS ребра i.
			aas->GetEdgeVertexNumbers( wallEdges[i], verts );
			// [EN] 2D edge direction end-start. / [RU] 2D-направление ребра end-start.
			edgeDir = end.ToVec2() - start.ToVec2();
			// [EN] Normalize edge direction. / [RU] Нормализовать направление ребра.
			edgeDir.Normalize();
			// [EN] Inward/outward normal x = edgeDir.y. / [RU] Нормаль x = edgeDir.y.
			edgeNormal.x = edgeDir.y;
			// [EN] Normal y = -edgeDir.x. / [RU] Нормаль y = -edgeDir.x.
			edgeNormal.y = -edgeDir.x;
			// [EN] Not last wall edge? / [RU] Не последнее ребро стены?
			if ( i < numWallEdges-1 ) {
				// [EN] Get next wall edge endpoints. / [RU] Получить концы следующего ребра.
				aas->GetEdge( wallEdges[i+1], nextStart, nextEnd );
				// [EN] Get vertex numbers of next edge. / [RU] Получить номера вершин следующего ребра.
				aas->GetEdgeVertexNumbers( wallEdges[i+1], nextVerts );
				// [EN] 2D direction of next edge. / [RU] 2D-направление следующего ребра.
				nextEdgeDir = nextEnd.ToVec2() - nextStart.ToVec2();
				// [EN] Normalize next edge direction. / [RU] Нормализовать направление следующего ребра.
				nextEdgeDir.Normalize();
				// [EN] Next edge normal x. / [RU] Нормаль следующего ребра x.
				nextEdgeNormal.x = nextEdgeDir.y;
				// [EN] Next edge normal y. / [RU] Нормаль следующего ребра y.
				nextEdgeNormal.y = -nextEdgeDir.x;
			}

			// [EN] Take next obstacle slot for wall strip. / [RU] Взять следующий слот препятствия для полосы стены.
			obstacle_t &obstacle = obstacles[numObstacles++];
			// [EN] Clear wall obstacle winding. / [RU] Очистить контур стены.
			obstacle.winding.Clear();
			// [EN] Point 0: wall edge end. / [RU] Точка 0: конец ребра стены.
			obstacle.winding.AddPoint( end.ToVec2() );
			// [EN] Point 1: wall edge start. / [RU] Точка 1: начало ребра стены.
			obstacle.winding.AddPoint( start.ToVec2() );
			// [EN] Point 2: start offset backward and inward normal*halfBoundsSize. / [RU] Точка 2: начало со сдвигом назад и по нормали*halfBoundsSize.
			obstacle.winding.AddPoint( start.ToVec2() - edgeDir - edgeNormal * halfBoundsSize );
			// [EN] Point 3: end offset forward and inward normal*halfBoundsSize. / [RU] Точка 3: конец со сдвигом вперёд и по нормали*halfBoundsSize.
			obstacle.winding.AddPoint( end.ToVec2() + edgeDir - edgeNormal * halfBoundsSize );
			// [EN] Previous edge shares vertex with current start? / [RU] Предыдущее ребро делит вершину с началом текущего?
			if ( lastVerts[1] == verts[0] ) {
				// [EN] Miter corner: shift point 2 by previous normal*halfBoundsSize. / [RU] Угол: сдвинуть точку 2 на нормаль предыдущего*halfBoundsSize.
				obstacle.winding[2] -= lastEdgeNormal * halfBoundsSize;
			// [EN] No shared corner with previous edge. / [RU] Нет общего угла с предыдущим ребром.
			} else {
				// [EN] Extend point 1 backward by edgeDir. / [RU] Продлить точку 1 назад на edgeDir.
				obstacle.winding[1] -= edgeDir;
			}
			// [EN] Current edge shares vertex with next edge start? / [RU] Текущее ребро делит вершину с началом следующего?
			if ( verts[1] == nextVerts[0] ) {
				// [EN] Miter corner: shift point 3 by next normal*halfBoundsSize. / [RU] Угол: сдвинуть точку 3 на нормаль следующего*halfBoundsSize.
				obstacle.winding[3] -= nextEdgeNormal * halfBoundsSize;
			// [EN] No shared corner with next edge. / [RU] Нет общего угла со следующим ребром.
			} else {
				// [EN] Extend point 0 forward by edgeDir. / [RU] Продлить точку 0 вперёд на edgeDir.
				obstacle.winding[0] += edgeDir;
			}
			// [EN] Compute wall strip 2D bounds. / [RU] Вычислить 2D-границы полосы стены.
			obstacle.winding.GetBounds( obstacle.bounds );
			// [EN] Wall obstacle has no entity (NULL). / [RU] У стены нет сущности (NULL).
			obstacle.entity = NULL;

			// [EN] Save current edge verts as previous for next iteration. / [RU] Сохранить вершины текущего ребра как предыдущие.
			memcpy( lastVerts, verts, sizeof( lastVerts ) );
			// [EN] Save current edge normal as previous. / [RU] Сохранить нормаль текущего ребра как предыдущую.
			lastEdgeNormal = edgeNormal;
		}
	}

	// show obstacles
	// [EN] Existing comment "show obstacles" translated: debug draw all obstacle windings as green arrows. / [RU] Перевод комментария «show obstacles»: отладочно нарисовать все контуры препятствий зелёными стрелками.
	if ( ai_showObstacleAvoidance.GetBool() ) {
		// [EN] Loop all obstacles for debug display. / [RU] Цикл по всем препятствиям для отладки.
		for ( i = 0; i < numObstacles; i++ ) {
			// [EN] Reference current obstacle. / [RU] Ссылка на текущее препятствие.
			obstacle_t &obstacle = obstacles[i];
			// [EN] Copy winding points to debug silVerts at start height. / [RU] Скопировать точки контура в отладочный silVerts на высоту старта.
			for ( j = 0; j < obstacle.winding.GetNumPoints(); j++ ) {
				// [EN] 2D point of winding into debug vertex. / [RU] 2D-точка контура в отладочную вершину.
				silVerts[j].ToVec2() = obstacle.winding[j];
				// [EN] Debug vertex Z = start height. / [RU] Z отладочной вершины = высота старта.
				silVerts[j].z = startPos.z;
			}
			// [EN] Draw each winding edge as green arrow. / [RU] Нарисовать каждое ребро контура зелёной стрелкой.
			for ( j = 0; j < obstacle.winding.GetNumPoints(); j++ ) {
				// [EN] Debug green arrow along winding edge. / [RU] Отладочная зелёная стрелка вдоль ребра контура.
				gameRenderWorld->DebugArrow( colorGreen, silVerts[j], silVerts[(j+1)%obstacle.winding.GetNumPoints()], 4 );
			}
		}
	}

	// [EN] Return total obstacles (dynamic + wall). / [RU] Вернуть общее число препятствий (динамических + стен).
	return numObstacles;
}

/*
============
FreePathTree_r
============
*/
/*
================
[EN] FreePathTree_r: recursively frees a path tree subtree: frees child[0]
     subtree, child[1] subtree, then returns node to pathNodeAllocator.
     Called after path query/pruning to recycle nodes.
[RU] FreePathTree_r: рекурсивно освобождает поддерево путей: освобождает
     поддерево child[0], затем child[1], затем возвращает узел в
     pathNodeAllocator. Вызывается после запроса/обрезки для переиспользования.
================
*/
void FreePathTree_r( pathNode_t *node ) {
	// [EN] First child subtree exists? / [RU] Есть поддерево первого потомка?
	if ( node->children[0] ) {
		// [EN] Recursively free child 0. / [RU] Рекурсивно освободить child 0.
		FreePathTree_r( node->children[0] );
	}
	// [EN] Second child subtree exists? / [RU] Есть поддерево второго потомка?
	if ( node->children[1] ) {
		// [EN] Recursively free child 1. / [RU] Рекурсивно освободить child 1.
		FreePathTree_r( node->children[1] );
	}
	// [EN] Return current node to block allocator. / [RU] Вернуть узел в блочный аллокатор.
	pathNodeAllocator.Free( node );
}

/*
============
DrawPathTree
============
*/
/*
================
[EN] DrawPathTree: developer visualization of obstacle path tree. Traverses
     all tree nodes through node->next queue links (root list populated by
     idQueueTemplate). For each node finds first existing child (child 0 or
     1) and draws a debug arrow from node->pos to child->pos at fixed Z=height;
     arrow color: yellow if node->edgeNum == -1 (direct goal edge), else red
     for child 0 / blue for child 1 (ternary i?blue:red). No gameplay effect.
[RU] DrawPathTree: отладочная визуализация дерева обхода препятствий. Идёт по
     узлам через ссылки node->next (список очереди, заполняемый
     idQueueTemplate). Для каждого узла находит первого существующего потомка
     (child 0 или 1) и рисует стрелку от node->pos к child->pos на высоте
     Z=height; цвет: жёлтый при node->edgeNum == -1 (прямо к цели), иначе
     красный для child 0 / синий для child 1. На игру не влияет.
@param root [EN] Tree root / [RU] Корень дерева
@param height [EN] Z coordinate for debug arrows / [RU] Координата Z отладочных стрелок
================
*/
void DrawPathTree( const pathNode_t *root, const float height ) {
	// [EN] Local int loop index over children. / [RU] Локальный int-индекс потомков.
	int i;
	// [EN] Local vectors: debug arrow start/end in 3D. / [RU] Локальные векторы: начало/конец отладочной стрелки.
	idVec3 start, end;
	// [EN] Local pointer: iterated tree node. / [RU] Локальный указатель: перебираемый узел.
	const pathNode_t *node;

	// [EN] Walk nodes via queue list pointer next. / [RU] Идти по узлам через указатель очереди next.
	for ( node = root; node; node = node->next ) {
		// [EN] Check both child branches. / [RU] Проверить обе дочерние ветви.
		for ( i = 0; i < 2; i++ ) {
			// [EN] Child branch i exists? / [RU] Ветвь i существует?
			if ( node->children[i] ) {
				// [EN] Arrow start XY = node position. / [RU] XY начала стрелки = позиция узла.
				start.ToVec2() = node->pos;
				// [EN] Arrow start Z = debug height. / [RU] Z начала стрелки = высота отладки.
				start.z = height;
				// [EN] Arrow end XY = child position. / [RU] XY конца стрелки = позиция потомка.
				end.ToVec2() = node->children[i]->pos;
				// [EN] Arrow end Z = debug height. / [RU] Z конца стрелки = высота отладки.
				end.z = height;
				// [EN] Draw debug arrow color-coded by edge type/direction. / [RU] Нарисовать стрелку с цветом по типу/направлению ребра.
				gameRenderWorld->DebugArrow( node->edgeNum == -1 ? colorYellow : i ? colorBlue : colorRed, start, end, 1 );
				// [EN] Only first existing child per node drawn. / [RU] Рисуется только первый существующий потомок узла.
				break;
			}
		}
	}
}

/*
============
GetPathNodeDelta
============
*/
/*
================
[EN] GetPathNodeDelta: computes next movement delta for a path tree node
     around an obstacle edge. numPoints = winding points of node's obstacle.
     Loop: edgeNum = (node->edgeNum + node->dir) % numPoints; delta = winding[
     edgeNum] - pos; if delta length^2 > 0.01 break; otherwise advance edgeNum
     by (2*dir-1) modulo numPoints to skip zero-length/duplicate vertices
     (dir 0 walks one way, 1 the other). If not `blocked`, tests direct goal
     shortcut: seekDelta=seekPos-pos; facing = ((2*dir-1) * cross(delta,
     seekDelta)) >=0; if facing and line node->pos -> seekPos does not
     intersect path to parent (LineIntersectsPath), set delta=seekPos-pos and
     edgeNum=-1 (direct edge to goal). If delta remains along obstacle edge
     (edgeNum != -1), walks ancestor nodes n: for ancestors on the same
     obstacle and edgeNum, tests whether edge segments actually overlap via
     dot products along node->delta (if projections separated, continue);
     if overlapping ancestor found return false (edge already visited/merged).
     Otherwise return true (valid new delta). Used while building path tree.
[RU] GetPathNodeDelta: вычисляет следующий вектор движения узла дерева вокруг
     ребра препятствия. numPoints = число точек контура препятствия узла.
     Цикл: edgeNum=(node->edgeNum+node->dir)%numPoints; delta=winding[edgeNum]-
     pos; при |delta|^2>0.01 break; иначе edgeNum сдвигается на (2*dir-1) по
     модулю numPoints, пропуская нулевые/совпадающие вершины (dir 0/1 — два
     направления обхода). Если !blocked, проверяется прямое сокращение к цели:
     seekDelta=seekPos-pos; facing=((2*dir-1)*cross(delta,seekDelta))>=0; если
     ребро смотрит на цель и отрезок node->pos -> seekPos не пересекает путь до
     родителя (LineIntersectsPath), ставится delta=seekPos-pos и edgeNum=-1
     (прямое ребро к цели). Если delta остаётся вдоль ребра (edgeNum != -1),
     идёт по предкам n: для предков с тем же препятствием и edgeNum проверяет
     перекрытие отрезков рёбер через скалярные произведения вдоль node->delta
     (если проекции разнесены — continue); при найденном перекрытии возвращает
     false (ребро уже пройдено). Иначе true (новый валидный вектор).
@param node [EN] Path node to compute delta for (modified in place) / [RU] Узел для расчёта delta (изменяется)
@param obstacles [EN] Obstacle array / [RU] Массив препятствий
@param seekPos [EN] Final seek position 2D / [RU] Итоговая цель 2D
@param blocked [EN] true when delta must follow obstacle edge (no goal shortcut) / [RU] true — идти строго по ребру без сокращения к цели
@return [EN] true if node was added/valid for queue / [RU] true, если узел валиден для очереди
================
*/
bool GetPathNodeDelta( pathNode_t *node, const obstacle_t *obstacles, const idVec2 &seekPos, bool blocked ) {
	// [EN] Local ints: winding point count and computed edge index. / [RU] Локальные int: число точек контура и индекс ребра.
	int numPoints, edgeNum;
	// [EN] Local bool: whether current edge faces goal. / [RU] Локальный bool: смотрит ли ребро на цель.
	bool facing;
	// [EN] Local 2D vectors: seek delta and edge direction (dir unused in stock). / [RU] Локальные 2D-векторы: дельта к цели и направление ребра (dir не используется).
	idVec2 seekDelta, dir;
	// [EN] Local pointer: ancestor node iterator. / [RU] Локальный указатель: итератор предков.
	pathNode_t *n;

	// [EN] Number of vertices of current obstacle winding. / [RU] Число вершин контура текущего препятствия.
	numPoints = obstacles[node->obstacle].winding.GetNumPoints();

	// get delta along the current edge
	// [EN] Existing comment "get delta along the current edge" translated: find next non-zero-length edge vertex. / [RU] Перевод комментария «get delta along the current edge»: найти следующую вершину ребра с ненулевой длиной.
	while( 1 ) {
		// [EN] Candidate edge index stepped by dir. / [RU] Индекс ребра со сдвигом на dir.
		edgeNum = ( node->edgeNum + node->dir ) % numPoints;
		// [EN] Delta to candidate edge vertex. / [RU] Вектор до вершины ребра-кандидата.
		node->delta = obstacles[node->obstacle].winding[edgeNum] - node->pos;
		// [EN] Non-degenerate edge delta (> 0.01 squared)? / [RU] Ненулевая длина ребра (> 0.01 в квадрате)?
		if ( node->delta.LengthSqr() > 0.01f ) {
			// [EN] Found valid edge direction. / [RU] Найдено валидное направление ребра.
			break;
		}
		// [EN] Skip zero-length edge: advance vertex by ±1 depending on dir. / [RU] Пропустить нулевое ребро: сдвинуть вершину на ±1 по dir.
		node->edgeNum = ( node->edgeNum + numPoints + ( 2 * node->dir - 1 ) ) % numPoints;
	}

	// if not blocked
	// [EN] Existing comment "if not blocked" translated: test direct shortcut to goal when edge not forced. / [RU] Перевод комментария «if not blocked»: проверить прямое сокращение к цели, когда ребро не навязано.
	if ( !blocked ) {

		// test if the current edge faces the goal
		// [EN] Existing comment "test if the current edge faces the goal" translated: vector from node to seek goal. / [RU] Перевод комментария «test if the current edge faces the goal»: вектор от узла к цели.
		seekDelta = seekPos - node->pos;
		// [EN] Edge faces goal: cross(delta, seekDelta) sign matches walk direction. / [RU] Ребро смотрит на цель: знак cross(delta, seekDelta) совпадает с направлением обхода.
		facing = ( ( 2 * node->dir - 1 ) * ( node->delta.x * seekDelta.y - node->delta.y * seekDelta.x ) ) >= 0.0f;

		// if the current edge faces goal and the line from the current
		// position to the goal does not intersect the current path
		// [EN] Existing comments above translated: if edge faces goal and direct line node->goal does not intersect path tree back to parent. / [RU] Перевод комментариев выше: если ребро смотрит на цель и прямая node->цель не пересекает путь до родителя.
		if ( facing && !LineIntersectsPath( node->pos, seekPos, node->parent ) ) {
			// [EN] Shortcut: delta points directly to seek position. / [RU] Сокращение: delta направлен прямо к цели.
			node->delta = seekPos - node->pos;
			// [EN] Mark node as direct-to-goal edge. / [RU] Пометить узел как прямое ребро к цели.
			node->edgeNum = -1;
		}
	}

	// if the delta is along the obstacle edge
	// [EN] Existing comment "if the delta is along the obstacle edge" translated: still walking an obstacle edge. / [RU] Перевод комментария «if the delta is along the obstacle edge»: всё ещё идём по ребру препятствия.
	if ( node->edgeNum != -1 ) {
		// if the edge is found going from this node to the root node
		// [EN] Existing comment "if the edge is found going from this node to the root node" translated: check ancestors for same obstacle/edge. / [RU] Перевод комментария «if the edge is found going from this node to the root node»: проверить предков на то же препятствие/ребро.
		for ( n = node->parent; n; n = n->parent ) {

			// [EN] Different obstacle or edge number? / [RU] Другое препятствие или номер ребра?
			if ( node->obstacle != n->obstacle || node->edgeNum != n->edgeNum ) {
				// [EN] Skip unrelated ancestor. / [RU] Пропустить неподходящего предка.
				continue;
			}

			// test whether or not the edge segments actually overlap
			// [EN] Existing comment above translated: dot-product projection check whether ancestor segment and node delta are separated. / [RU] Перевод комментария выше: проверка скалярными произведениями, разнесены ли отрезок предка и delta узла.
			if ( n->pos * node->delta > ( node->pos + node->delta ) * node->delta ) {
				// [EN] Ancestor segment before node delta: no overlap. / [RU] Отрезок предка до delta узла: нет перекрытия.
				continue;
			}
			// [EN] Node delta before ancestor segment: no overlap. / [RU] Delta узла до отрезка предка: нет перекрытия.
			if ( node->pos * node->delta > ( n->pos + n->delta ) * node->delta ) {
				// [EN] No overlap: keep checking older ancestors. / [RU] Нет перекрытия: проверить более старых предков.
				continue;
			}

			// [EN] Overlap found on ancestor n; stop ancestor scan. / [RU] Найдено перекрытие с предком n; выйти из цикла предков.
			break;
		}
		// [EN] Ancestor overlap found? / [RU] Найдено перекрытие с предком?
		if ( n ) {
			// [EN] Edge segment already covered: reject node delta. / [RU] Отрезок ребра уже пройден: отклонить delta узла.
			return false;
		}
	}
	// [EN] Delta is valid/new along edge or direct goal. / [RU] Delta валиден/нов вдоль ребра или к цели.
	return true;
}

/*
============
BuildPathTree
============
*/
/*
================
[EN] BuildPathTree: explores obstacle boundaries to build a path tree from
     startPos to seekPos. root allocated, Init, pos=startPos, delta=seekPos-
     startPos, numNodes=0, added to pathNodeQueue (intrusive queue on next).
     Loop while queue yields node and allocator count < MAX_PATH_NODES:
     treeQueue.Add(node); prune if numNodes > bestNumNodes*2. endPos = pos+
     delta; reject if outside clipBounds with CLIP_BOUNDS_EPSILON margin.
     If GetFirstBlockingObstacle(node, pos, delta) blocks:
       - remember path.firstObstacle (first obstacle entity hit);
       - shorten node->delta *= blockingScale to hit point;
       - if node->edgeNum == -1 (was direct to goal): allocate two children
         dir 0/1, Init, parent=node, pos=hit point, obstacle=blockingObstacle,
         edgeNum=blockingEdgeNum, numNodes+1; GetPathNodeDelta(child,...,
         true) and enqueue each valid child;
       - else (already walking edge): allocate single child for node->dir,
         same dir/parent/pos/obstacle/edgeNum/numNodes+1; GetPathNodeDelta(
         child,...,true) enqueue if valid.
     Else (no block):
       - allocate child in node->children[node->dir], Init, dir=node->dir,
         parent=node, pos=node+delta, numNodes+1;
       - if node->edgeNum == -1 (free path to goal): update bestNumNodes if
         node->numNodes smaller, continue (stop this branch);
       - else continue walking around same obstacle: child->obstacle=
         node->obstacle; finalize next edgeNum = (edgeNum + points + (2*dir-1))
         % points; GetPathNodeDelta(child,...,false) enqueue if valid.
     Returns root. Builds candidate detours around obstacles for AI.
[RU] BuildPathTree: исследует границы препятствий, строя дерево путей от
     startPos к seekPos. Корень выделяется, Init, pos=startPos, delta=seekPos-
     startPos, numNodes=0, добавляется в pathNodeQueue (очередь на next).
     Цикл, пока очередь даёт узел и счётчик аллокатора < MAX_PATH_NODES:
     treeQueue.Add(node); отсечь если numNodes > bestNumNodes*2. endPos=a pos+
     delta; отклонить выход за clipBounds с запасом CLIP_BOUNDS_EPSILON.
     Если GetFirstBlockingObstacle(node,pos,delta) блокирует:
       - запомнить path.firstObstacle (первое препятствие-сущность);
       - укоротить node->delta *= blockingScale до точки удара;
       - при node->edgeNum == -1 (шли прямо к цели): выделить двух потомков
         dir 0/1, Init, parent=node, pos=точка удара, obstacle=blockingObstacle,
         edgeNum=blockingEdgeNum, numNodes+1; GetPathNodeDelta(child,...,true) и
         добавить валидных в очередь;
       - иначе (уже идём по ребру): выделить одного потомка для node->dir с тем
         же dir/parent/pos/obstacle/edgeNum и numNodes+1; GetPathNodeDelta(...,
         true) в очередь при валидности.
     Если блокировки нет:
       - выделить потомка в node->children[node->dir], Init, dir=node->dir,
         parent=node, pos=node+delta, numNodes+1;
       - при node->edgeNum == -1 (свободный путь к цели): обновить
         bestNumNodes если numNodes меньше, continue (ветка завершена);
       - иначе продолжение обхода того же препятствия: child->obstacle=
         node->obstacle; следующий edgeNum=(edgeNum+points+(2*dir-1))%points;
         GetPathNodeDelta(child,...,false) в очередь при валидности.
     Возвращает root. Строит варианты обхода препятствий для ИИ.
@param obstacles [EN] Obstacle array / [RU] Массив препятствий
@param numObstacles [EN] Number of obstacles / [RU] Число препятствий
@param clipBounds [EN] Search bounds / [RU] Границы поиска
@param startPos [EN] Start 2D position / [RU] Стартовая 2D-позиция
@param seekPos [EN] Goal 2D position / [RU] Целевая 2D-позиция
@param path [EN] Output path info (firstObstacle) / [RU] Выходная информация пути (firstObstacle)
@return [EN] Root of built path tree / [RU] Корень построенного дерева
================
*/
pathNode_t *BuildPathTree( const obstacle_t *obstacles, int numObstacles, const idBounds &clipBounds, const idVec2 &startPos, const idVec2 &seekPos, obstaclePath_t &path ) {
	// [EN] Local ints: blocking obstacle/edge results, winding point count, best goal depth cap. / [RU] Локальные int: результаты блокировки, число точек контура, лучший лимит глубины.
	int blockingEdgeNum, blockingObstacle, obstaclePoints, bestNumNodes = MAX_OBSTACLE_PATH;
	// [EN] Local float: fraction along delta where obstacle blocks. / [RU] Локальный float: доля delta, где препятствие блокирует.
	float blockingScale;
	// [EN] Local pointers: root, current node and allocated child. / [RU] Локальные указатели: корень, текущий узел и созданный потомок.
	pathNode_t *root, *node, *child;
	// gcc 4.0
	// [EN] Existing comment "gcc 4.0" translated: intrusive queues on pathNode_t::next for BFS node processing and tree tracking. / [RU] Перевод комментария «gcc 4.0»: встроенные очереди на pathNode_t::next для обхода узлов и учёта дерева.
	idQueueTemplate<pathNode_t, offsetof( pathNode_t, next ) > pathNodeQueue, treeQueue;
	// [EN] Allocate root path node. / [RU] Выделить корневой узел.
	root = pathNodeAllocator.Alloc();
	// [EN] Initialize root defaults. / [RU] Инициализировать значения корня.
	root->Init();
	// [EN] Root position = start 2D position. / [RU] Позиция корня = стартовая 2D-позиция.
	root->pos = startPos;

	// [EN] Initial delta points straight at seek goal. / [RU] Начальная delta направлена прямо к цели.
	root->delta = seekPos - root->pos;
	// [EN] Root depth zero. / [RU] Глубина корня ноль.
	root->numNodes = 0;
	// [EN] Enqueue root for expansion. / [RU] Добавить корень в очередь раскрытия.
	pathNodeQueue.Add( root );

	// [EN] Process queue while nodes available and allocation limit not exceeded. / [RU] Обрабатывать очередь, пока есть узлы и не превышен лимит аллокации.
	for ( node = pathNodeQueue.Get(); node && pathNodeAllocator.GetAllocCount() < MAX_PATH_NODES; node = pathNodeQueue.Get() ) {

		// [EN] Track processed node in tree queue. / [RU] Учесть обработанный узел в очереди дерева.
		treeQueue.Add( node );

		// if this path has more than twice the number of nodes than the best path so far
		// [EN] Existing comment above translated: abandon branches more than twice deeper than best known path. / [RU] Перевод комментария выше: отбросить ветви глубже лучшего пути более чем в 2 раза.
		if ( node->numNodes > bestNumNodes * 2 ) {
			// [EN] Skip over-deep branch. / [RU] Пропустить слишком глубокую ветвь.
			continue;
		}

		// don't move outside of the clip bounds
		// [EN] Existing comment "don't move outside of the clip bounds" translated: endpoint of current delta. / [RU] Перевод комментария «don't move outside of the clip bounds»: конечная точка текущей delta.
		idVec2 endPos = node->pos + node->delta;
		// [EN] Endpoint outside clip bounds with epsilon margin on X/Y? / [RU] Конечная точка вне clipBounds с запасом эпсилон по X/Y?
		if ( endPos.x - CLIP_BOUNDS_EPSILON < clipBounds[0].x || endPos.x + CLIP_BOUNDS_EPSILON > clipBounds[1].x ||
				// [EN] Continuation of bounds check for Y axis. / [RU] Продолжение проверки границ по оси Y.
				endPos.y - CLIP_BOUNDS_EPSILON < clipBounds[0].y || endPos.y + CLIP_BOUNDS_EPSILON > clipBounds[1].y ) {
			// [EN] Out-of-bounds branch skipped. / [RU] Ветвь вне границ пропущена.
			continue;
		}

		// if an obstacle is blocking the path
		// [EN] Existing comment "if an obstacle is blocking the path" translated: test segment node->pos -> node->pos+delta against obstacles. / [RU] Перевод комментария «if an obstacle is blocking the path»: проверить отрезок node->pos -> +delta по препятствиям.
		if ( GetFirstBlockingObstacle( obstacles, numObstacles, node->obstacle, node->pos, node->delta, blockingScale, blockingObstacle, blockingEdgeNum ) ) {

			// [EN] First obstacle on path not recorded yet? / [RU] Первое препятствие ещё не записано?
			if ( path.firstObstacle == NULL ) {
				// [EN] Store first blocking obstacle entity (may be NULL for wall). / [RU] Сохранить сущность первого препятствия (NULL для стены).
				path.firstObstacle = obstacles[blockingObstacle].entity;
			}

			// [EN] Shorten node delta to collision point along ray. / [RU] Укоротить delta узла до точки столкновения.
			node->delta *= blockingScale;

			// [EN] Node was heading straight to goal (not following obstacle edge)? / [RU] Узел шёл прямо к цели (не по ребру)?
			if ( node->edgeNum == -1 ) {
				// [EN] Allocate first branch child (edge walk dir 0). / [RU] Выделить первого потомка (обход dir 0).
				node->children[0] = pathNodeAllocator.Alloc();
				// [EN] Initialize child 0 fields. / [RU] Инициализировать поля child 0.
				node->children[0]->Init();
				// [EN] Allocate second branch child (edge walk dir 1). / [RU] Выделить второго потомка (обход dir 1).
				node->children[1] = pathNodeAllocator.Alloc();
				// [EN] Initialize child 1 fields. / [RU] Инициализировать поля child 1.
				node->children[1]->Init();
				// [EN] Child 0 direction = 0. / [RU] Направление child 0 = 0.
				node->children[0]->dir = 0;
				// [EN] Child 1 direction = 1. / [RU] Направление child 1 = 1.
				node->children[1]->dir = 1;
				// [EN] Both children parent = current node. / [RU] Родитель обоих потомков = текущий узел.
				node->children[0]->parent = node->children[1]->parent = node;
				// [EN] Both children start at collision position node->pos + delta. / [RU] Оба потомка стартуют в точке столкновения node->pos+delta.
				node->children[0]->pos = node->children[1]->pos = node->pos + node->delta;
				// [EN] Both children walk around blocking obstacle. / [RU] Оба потомка обходят блокирующее препятствие.
				node->children[0]->obstacle = node->children[1]->obstacle = blockingObstacle;
				// [EN] Both start from hit edge number. / [RU] Оба начинают с ребра попадания.
				node->children[0]->edgeNum = node->children[1]->edgeNum = blockingEdgeNum;
				// [EN] Depth incremented for both children. / [RU] Глубина увеличена для обоих потомков.
				node->children[0]->numNodes = node->children[1]->numNodes = node->numNodes + 1;
				// [EN] Compute valid edge delta for child 0 with blocked=true? / [RU] Вычислить валидную delta ребра для child 0 при blocked=true?
				if ( GetPathNodeDelta( node->children[0], obstacles, seekPos, true ) ) {
					// [EN] Enqueue valid child 0. / [RU] Добавить валидного child 0 в очередь.
					pathNodeQueue.Add( node->children[0] );
				}
				// [EN] Compute valid edge delta for child 1? / [RU] Вычислить валидную delta для child 1?
				if ( GetPathNodeDelta( node->children[1], obstacles, seekPos, true ) ) {
					// [EN] Enqueue valid child 1. / [RU] Добавить валидного child 1 в очередь.
					pathNodeQueue.Add( node->children[1] );
				}
			// [EN] Node already walking an obstacle edge. / [RU] Узел уже идёт по ребру препятствия.
			} else {
				// [EN] Allocate single continuing child in node->dir branch. / [RU] Выделить одного продолжающего потомка в ветви node->dir.
				node->children[node->dir] = child = pathNodeAllocator.Alloc();
				// [EN] Initialize child fields. / [RU] Инициализировать поля child.
				child->Init();
				// [EN] Child keeps same walk direction. / [RU] Потомок сохраняет направление обхода.
				child->dir = node->dir;
				// [EN] Child parent = current node. / [RU] Родитель потомка = текущий узел.
				child->parent = node;
				// [EN] Child starts at hit position node->pos+delta. / [RU] Потомок стартует в точке удара node->pos+delta.
				child->pos = node->pos + node->delta;
				// [EN] Child continues around new blocking obstacle. / [RU] Потомок продолжает вокруг нового препятствия.
				child->obstacle = blockingObstacle;
				// [EN] Child starts on hit edge. / [RU] Потомок начинает с ребра попадания.
				child->edgeNum = blockingEdgeNum;
				// [EN] Child depth = node depth + 1. / [RU] Глубина потомка = глубина узла + 1.
				child->numNodes = node->numNodes + 1;
				// [EN] Compute edge delta for child (blocked=true)? / [RU] Вычислить delta ребра для потомка (blocked=true)?
				if ( GetPathNodeDelta( child, obstacles, seekPos, true ) ) {
					// [EN] Enqueue valid continuing child. / [RU] Добавить валидного потомка в очередь.
					pathNodeQueue.Add( child );
				}
			}
		// [EN] Delta segment is not blocked. / [RU] Отрезок delta не заблокирован.
		} else {
			// [EN] Allocate child in node->dir branch for unblocked movement. / [RU] Выделить потомка в ветви node->dir для свободного движения.
			node->children[node->dir] = child = pathNodeAllocator.Alloc();
			// [EN] Initialize child fields. / [RU] Инициализировать поля потомка.
			child->Init();
			// [EN] Child keeps node direction. / [RU] Потомок сохраняет направление узла.
			child->dir = node->dir;
			// [EN] Child parent = node. / [RU] Родитель потомка = node.
			child->parent = node;
			// [EN] Child position = node->pos + delta. / [RU] Позиция потомка = node->pos + delta.
			child->pos = node->pos + node->delta;
			// [EN] Child depth increments. / [RU] Глубина потомка увеличивается.
			child->numNodes = node->numNodes + 1;

			// there is a free path towards goal
			// [EN] Existing comment "there is a free path towards goal" translated: node was direct-to-goal edge and reached goal unblocked. / [RU] Перевод комментария «there is a free path towards goal»: узел шёл прямо к цели и дошёл без блокировки.
			if ( node->edgeNum == -1 ) {
				// [EN] This goal path shorter than best found? / [RU] Этот путь к цели короче лучшего?
				if ( node->numNodes < bestNumNodes ) {
					// [EN] Update best goal depth. / [RU] Обновить лучшую глубину цели.
					bestNumNodes = node->numNodes;
				}
				// [EN] Stop exploring this branch. / [RU] Прекратить раскрытие этой ветви.
				continue;
			}

			// [EN] Child keeps walking around same obstacle as node. / [RU] Потомок продолжает обход того же препятствия.
			child->obstacle = node->obstacle;
			// [EN] Number of vertices in that obstacle winding. / [RU] Число вершин контура этого препятствия.
			obstaclePoints = obstacles[node->obstacle].winding.GetNumPoints();
			// [EN] Advance edge index by ±1 according to dir modulo winding count. / [RU] Сдвинуть индекс ребра на ±1 по dir по модулю числа вершин.
			child->edgeNum = ( node->edgeNum + obstaclePoints + ( 2 * node->dir - 1 ) ) % obstaclePoints;

			// [EN] Compute delta for child with shortcut-to-goal allowed (blocked=false)? / [RU] Вычислить delta для потомка с разрешённым сокращением к цели (blocked=false)?
			if ( GetPathNodeDelta( child, obstacles, seekPos, false ) ) {
				// [EN] Enqueue valid child. / [RU] Добавить валидного потомка в очередь.
				pathNodeQueue.Add( child );
			}
		}
	}

	// [EN] Return root of built tree. / [RU] Вернуть корень построенного дерева.
	return root;
}

/*
============
PrunePathTree
============
*/
/*
================
[EN] PrunePathTree: trims the path tree to keep only branches leading to
     positions closest to seekPos. Traverses tree depth-first updating each
     visited node's dist = squared distance to seekPos. At each leaf, walks
     ancestors back up until a branching node (both children) is found to pick
     node closest to goal (smallest dist); frees all subtrees below that best
     node (FreePathTree_r) and nulls its children; then searches upward for
     next unexplored right branch (children[1] != lastNode) and continues
     traversal there. Pruned tree contains one best-continuing branch per
     explored branch, used by OptimizePath.
[RU] PrunePathTree: обрезает дерево путей, оставляя ветви к ближайшим к цели
     позициям. Обходит дерево в глубину, обновляя dist = квадрат расстояния до
     seekPos у посещённых узлов. На каждом листе поднимается по предкам до
     узла с двумя детьми, выбирая узел с минимальным dist (ближайший к цели);
     освобождает поддеревья под лучшим узлом (FreePathTree_r) и обнуляет его
     children; затем ищет вверх следующую неисследованную правую ветвь
     (children[1] != lastNode) и продолжает обход. Оставшееся дерево содержит
     по одной лучшей ветви, используется OptimizePath.
@param root [EN] Root of path tree / [RU] Корень дерева
@param seekPos [EN] Goal 2D position / [RU] Целевая 2D-позиция
================
*/
void PrunePathTree( pathNode_t *root, const idVec2 &seekPos ) {
	// [EN] Local int: child loop index. / [RU] Локальный int: индекс потомка.
	int i;
	// [EN] Local float: best squared distance among ancestors/leaf. / [RU] Локальный float: лучший квадрат расстояния.
	float bestDist;
	// [EN] Local pointers: DFS node, previous parent-child link, ancestor iterator, best node. / [RU] Локальные указатели: узел DFS, связь родитель-потомок, предок, лучший узел.
	pathNode_t *node, *lastNode, *n, *bestNode;

	// [EN] Start DFS at root. / [RU] Начать обход с корня.
	node = root;
	// [EN] Traverse while node non-NULL. / [RU] Обход, пока node не NULL.
	while( node ) {

		// [EN] Store squared distance from node to seek goal. / [RU] Сохранить квадрат расстояния от узла до цели.
		node->dist = ( seekPos - node->pos ).LengthSqr();

		// [EN] Left child exists? / [RU] Левый потомок есть?
		if ( node->children[0] ) {
			// [EN] Descend into child 0. / [RU] Спуститься в child 0.
			node = node->children[0];
		// [EN] Else right child exists? / [RU] Иначе правый потомок есть?
		} else if ( node->children[1] ) {
			// [EN] Descend into child 1. / [RU] Спуститься в child 1.
			node = node->children[1];
		// [EN] Leaf node reached. / [RU] Достигнут лист.
		} else {

			// find the node closest to the goal along this path
			// [EN] Existing comment "find the node closest to the goal along this path" translated: initialize best distance to infinity, best node = leaf. / [RU] Перевод комментария «find the node closest to the goal along this path»: инициализировать лучшую дистанцию бесконечностью, лучший узел = лист.
			bestDist = idMath::INFINITY;
			// [EN] Default best node = leaf. / [RU] Лучший узел по умолчанию = лист.
			bestNode = node;
			// [EN] Walk from leaf up to root. / [RU] Идти от листа к корню.
			for ( n = node; n; n = n->parent ) {
				// [EN] Stop at branching node (two children)? / [RU] Остановиться на узле с двумя детьми?
				if ( n->children[0] && n->children[1] ) {
					// [EN] Do not consider branching ancestor. / [RU] Не рассматривать разветвляющегося предка.
					break;
				}
				// [EN] Ancestor closer to goal than best? / [RU] Предок ближе к цели, чем лучший?
				if ( n->dist < bestDist ) {
					// [EN] Update best squared distance. / [RU] Обновить лучший квадрат расстояния.
					bestDist = n->dist;
					// [EN] Update best node. / [RU] Обновить лучший узел.
					bestNode = n;
				}
			}

			// free tree down from the best node
			// [EN] Existing comment "free tree down from the best node" translated: delete both child subtrees of best node. / [RU] Перевод комментария «free tree down from the best node»: удалить оба поддерева лучшего узла.
			for ( i = 0; i < 2; i++ ) {
				// [EN] Child i exists? / [RU] Потомок i есть?
				if ( bestNode->children[i] ) {
					// [EN] Free child i subtree. / [RU] Освободить поддерево child i.
					FreePathTree_r( bestNode->children[i] );
					// [EN] Clear child i pointer. / [RU] Обнулить указатель child i.
					bestNode->children[i] = NULL;
				}
			}

			// [EN] Climb from bestNode seeking an unexplored right branch. / [RU] Подниматься от bestNode в поиске неисследованной правой ветви.
			for ( lastNode = bestNode, node = bestNode->parent; node; lastNode = node, node = node->parent ) {
				// [EN] Ancestor has right child that is not the path we came from? / [RU] У предка есть правый потомок не с пройденного пути?
				if ( node->children[1] && ( node->children[1] != lastNode ) ) {
					// [EN] Continue DFS into that right subtree. / [RU] Продолжить обход в это правое поддерево.
					node = node->children[1];
					// [EN] Stop climbing. / [RU] Прекратить подъём.
					break;
				}
			}
		}
	}
}

/*
============
OptimizePath
============
*/
/*
================
[EN] OptimizePath: builds a shortcut path from root to leafNode around
     obstacles into optimizedPath[]. Starts path[0]=root->pos, numPathPoints=1.
     Outer loop curNode from root until leafNode: inner loop nextNode from
     leafNode upward until parent==curNode, looking for farthest shortcut:
       - skip nodes on same obstacle as curNode (shortcuts only between
         different obstacle objects/walls);
       - curPos=curNode->pos; curDelta=nextNode->pos-curPos; curLength=delta
         length; swept bounds of segment with CM_BOX_EPSILON; test every
         obstacle inside bounds via winding.RayIntersection(curPos, curDelta,
         scale1, scale2, edgeNums);
       - shortcut blocked if a hit scale in [0,1] and (obstacle differs from
         nextNode->obstacle OR hit distance is at least 0.5 units before
         segment end), then break inner loop; if no obstacle blocked, break
         with farther nextNode as shortcut;
     append nextNode->pos to optimizedPath and advance curNode=nextNode.
     Returns number of path points. Reduces edge-walk nodes to direct visible
     segments for smooth AI movement.
[RU] OptimizePath: строит сокращённый путь от корня к leafNode в обход
     препятствий в optimizedPath[]. Начинает path[0]=root->pos,
     numPathPoints=1. Внешний цикл curNode от корня до leafNode: внутренний
     цикл nextNode от leafNode вверх до parent==curNode ищет самый дальний
     допустимый короткий путь:
       - пропускать узлы на том же препятствии, что curNode (сокращения только
         между разными объектами/стенами);
       - curPos=curNode->pos; curDelta=nextNode->pos-curPos; curLength=длина;
         сметаемые bounds отрезка с CM_BOX_EPSILON; проверка всех препятствий в
         bounds через winding.RayIntersection(curPos,curDelta,scale1,scale2,
         edgeNums);
       - сокращение заблокировано, если попадание scale в [0,1] и (препятствие
         не nextNode->obstacle ИЛИ дистанция попадания минимум на 0.5 ед.
         раньше конца отрезка) -> break внутреннего; если ни одно препятствие
         не заблокировало, break с более дальним nextNode;
     добавить nextNode->pos в optimizedPath и curNode=nextNode.
     Возвращает число точек. Сворачивает обход рёбер в прямые видимые отрезки
     для плавного движения ИИ.
@param root [EN] Path tree root / [RU] Корень дерева
@param leafNode [EN] Goal leaf node / [RU] Листовой узел цели
@param obstacles [EN] Obstacle array / [RU] Массив препятствий
@param numObstacles [EN] Number of obstacles / [RU] Число препятствий
@param optimizedPath [EN] Output optimized 2D points / [RU] Выходные точки пути
@return [EN] Number of points in optimizedPath / [RU] Число точек в optimizedPath
================
*/
int OptimizePath( const pathNode_t *root, const pathNode_t *leafNode, const obstacle_t *obstacles, int numObstacles, idVec2 optimizedPath[MAX_OBSTACLE_PATH] ) {
	// [EN] Local ints: obstacle loop, point count, hit edge indices. / [RU] Локальные int: цикл препятствий, число точек, индексы рёбер.
	int i, numPathPoints, edgeNums[2];
	// [EN] Local pointers: current and candidate next path nodes. / [RU] Локальные указатели: текущий и кандидат следующий узел.
	const pathNode_t *curNode, *nextNode;
	// [EN] Local 2D vectors: segment start, delta and swept bounds. / [RU] Локальные 2D-векторы: начало отрезка, delta и сметаемые bounds.
	idVec2 curPos, curDelta, bounds[2];
	// [EN] Local floats: ray hit scales and segment length. / [RU] Локальные float: масштабы лучей и длина отрезка.
	float scale1, scale2, curLength;

	// [EN] First optimized point is root position. / [RU] Первая точка пути = позиция корня.
	optimizedPath[0] = root->pos;
	// [EN] One point stored so far. / [RU] Пока сохранена одна точка.
	numPathPoints = 1;

	// [EN] Outer shortcut loop until reaching leaf goal node. / [RU] Внешний цикл сокращений до листового узла цели.
	for ( nextNode = curNode = root; curNode != leafNode; curNode = nextNode ) {

		// [EN] Try farthest shortcut candidate walking up from leaf toward curNode. / [RU] Проверить самых дальних кандидатов, поднимаясь от листа к curNode.
		for ( nextNode = leafNode; nextNode->parent != curNode; nextNode = nextNode->parent ) {

			// can only take shortcuts when going from one object to another
			// [EN] Existing comment "can only take shortcuts when going from one object to another" translated: skip same-obstacle nodes. / [RU] Перевод комментария «can only take shortcuts when going from one object to another»: пропустить узлы того же препятствия.
			if ( nextNode->obstacle == curNode->obstacle ) {
				// [EN] Same obstacle: try parent node. / [RU] То же препятствие: пробовать предка.
				continue;
			}

			// [EN] Current shortcut segment start. / [RU] Начало текущего отрезка сокращения.
			curPos = curNode->pos;
			// [EN] Delta from curNode to candidate nextNode. / [RU] Вектор от curNode к кандидату nextNode.
			curDelta = nextNode->pos - curPos;
			// [EN] Shortcut segment length. / [RU] Длина отрезка сокращения.
			curLength = curDelta.Length();

			// get bounds for the current movement delta
			// [EN] Existing comment "get bounds for the current movement delta" translated: swept 2D bounds start minus epsilon. / [RU] Перевод комментария «get bounds for the current movement delta»: сметаемые 2D bounds начало минус эпсилон.
			bounds[0] = curPos - idVec2( CM_BOX_EPSILON, CM_BOX_EPSILON );
			// [EN] Swept bounds upper corner start plus epsilon. / [RU] Верхний угол start + эпсилон.
			bounds[1] = curPos + idVec2( CM_BOX_EPSILON, CM_BOX_EPSILON );
			// [EN] Extend X bound by curDelta.x on movement side. / [RU] Расширить X на curDelta.x в сторону движения.
			bounds[FLOATSIGNBITNOTSET(curDelta.x)].x += curDelta.x;
			// [EN] Extend Y bound by curDelta.y on movement side. / [RU] Расширить Y на curDelta.y в сторону движения.
			bounds[FLOATSIGNBITNOTSET(curDelta.y)].y += curDelta.y;

			// test if the shortcut intersects with any obstacles
			// [EN] Existing comment "test if the shortcut intersects with any obstacles" translated: test all obstacles against shortcut segment. / [RU] Перевод комментария «test if the shortcut intersects with any obstacles»: проверить все препятствия по отрезку.
			for ( i = 0; i < numObstacles; i++ ) {
				// [EN] Segment AABB disjoint obstacle AABB? / [RU] AABB отрезка не пересекает AABB препятствия?
				if ( bounds[0].x > obstacles[i].bounds[1].x || bounds[0].y > obstacles[i].bounds[1].y ||
						// [EN] Continuation of shortcut bounds disjoint test. / [RU] Продолжение теста непересечения AABB.
						bounds[1].x < obstacles[i].bounds[0].x || bounds[1].y < obstacles[i].bounds[0].y ) {
					// [EN] Skip non-overlapping obstacle. / [RU] Пропустить непересекающее препятствие.
					continue;
				}
				// [EN] Ray curPos+curDelta intersects obstacle winding? / [RU] Луч curPos+curDelta пересекает контур препятствия?
				if ( obstacles[i].winding.RayIntersection( curPos, curDelta, scale1, scale2, edgeNums ) ) {
					// [EN] Hit 1 blocks shortcut (endpoint obstacle exempt unless hit 0.5 before end)? / [RU] Попадание 1 блокирует (кроме конца на nextNode obstacle, если не раньше 0.5 ед.)?
					if ( scale1 >= 0.0f && scale1 <= 1.0f && ( i != nextNode->obstacle || scale1 * curLength < curLength - 0.5f ) ) {
						// [EN] Shortcut blocked by hit 1. / [RU] Сокращение заблокировано попаданием 1.
						break;
					}
					// [EN] Same test for second ray hit scale2. / [RU] Та же проверка для второго попадания scale2.
					if ( scale2 >= 0.0f && scale2 <= 1.0f && ( i != nextNode->obstacle || scale2 * curLength < curLength - 0.5f ) ) {
						// [EN] Shortcut blocked by hit 2. / [RU] Сокращение заблокировано попаданием 2.
						break;
					}
				}
			}
			// [EN] No obstacle blocked shortcut (loop exhausted)? / [RU] Ни одно препятствие не заблокировало (цикл завершён)?
			if ( i >= numObstacles ) {
				// [EN] Accept this candidate as shortcut. / [RU] Принять кандидата как сокращение.
				break;
			}
		}

		// store the next position along the optimized path
		// [EN] Existing comment "store the next position along the optimized path" translated: append shortcut endpoint. / [RU] Перевод комментария «store the next position along the optimized path»: добавить конечную точку сокращения.
		optimizedPath[numPathPoints++] = nextNode->pos;
	}

	// [EN] Return number of optimized path points. / [RU] Вернуть число точек оптимизированного пути.
	return numPathPoints;
}

/*
============
PathLength
============
*/
/*
================
[EN] PathLength: computes total length of optimized 2D path points using
     LengthFast between consecutive points, plus penalty 100 if the first
     segment direction dot curDir is negative (prefer continuing in current
     movement direction, smoother AI turns). Used to compare candidate paths in
     FindOptimalPath.
[RU] PathLength: считает суммарную длину оптимизированного 2D-пути через
     LengthFast между соседними точками плюс штраф 100, если направление
     первого отрезка скалярно отрицательно с curDir (предпочтение текущего
     направления движения, плавнее повороты ИИ). Для сравнения вариантов пути.
@param optimizedPath [EN] Path points / [RU] Точки пути
@param numPathPoints [EN] Number of points / [RU] Число точек
@param curDir [EN] Current movement direction 2D / [RU] Текущее направление движения 2D
@return [EN] Path length with direction penalty / [RU] Длина пути со штрафом направления
================
*/
float PathLength( idVec2 optimizedPath[MAX_OBSTACLE_PATH], int numPathPoints, const idVec2 &curDir ) {
	// [EN] Local int loop index over segments. / [RU] Локальный int-индекс сегментов.
	int i;
	// [EN] Local float accumulated path length. / [RU] Локальный float накопленная длина пути.
	float pathLength;

	// calculate the path length
	// [EN] Existing comment "calculate the path length" translated: start length 0. / [RU] Перевод комментария «calculate the path length»: начать длину с 0.
	pathLength = 0.0f;
	// [EN] Loop over consecutive point pairs. / [RU] Цикл по соседним парам точек.
	for ( i = 0; i < numPathPoints-1; i++ ) {
		// [EN] Add fast segment length. / [RU] Добавить быструю длину сегмента.
		pathLength += ( optimizedPath[i+1] - optimizedPath[i] ).LengthFast();
	}

	// add penalty if this path does not go in the current direction
	// [EN] Existing comment above translated: add 100 penalty if first path segment goes against current direction. / [RU] Перевод комментария выше: штраф 100, если первый сегмент идёт против текущего направления.
	if ( curDir * ( optimizedPath[1] - optimizedPath[0] ) < 0.0f ) {
		// [EN] Apply direction reversal penalty. / [RU] Применить штраф за разворот.
		pathLength += 100.0f;
	}
	// [EN] Return final path length. / [RU] Вернуть итоговую длину пути.
	return pathLength;
}

/*
============
FindOptimalPath

  Returns true if there is a path all the way to the goal.
============
*/
/*
================
[EN] FindOptimalPath: finds best path in pruned tree and sets seekPos to first
     step of optimized path. Existing comment above translated: "Returns true
     if there is a path all the way to the goal." Outputs seekPos=(first
     optimized point x,y, height). Traverses tree depth-first:
       - pathToGoalExists |= node->dist < 0.1 (some node reached goal within
         0.1 squared distance);
       - if node->dist <= bestNode->dist:
           if abs(node->dist - bestNode->dist) < 0.1 (tie):
             if !optimizedPathCalculated: optimize to current bestNode, store
             bestPathLength and seekPos.xy=optimizedPath[1];
             optimize to node, compute pathLength; if shorter update bestNode,
             bestNumPathPoints, bestPathLength, seekPos.xy=optimizedPath[1];
             optimizedPathCalculated=true;
           else (strictly closer): bestNode=node; optimizedPathCalculated=false.
       - DFS child0 then child1 else climb parents to next unexplored child1.
     After traversal: if no pathToGoalExists, seekPos.xy=root->children[0]->pos
     (fallback first branch); else if optimizedPath not calculated, optimize
     bestNode and set seekPos.xy=optimizedPath[1]. If ai_showObstacleAvoidance,
     optimize bestNode and draw cyan debug arrows along path at height+4.
     Returns pathToGoalExists. Determines AI's next immediate detour step.
[RU] FindOptimalPath: ищет лучший путь в обрезанном дереве и ставит seekPos в
     первую точку оптимизированного пути. Перевод комментария выше: «возвращает
     true, если путь до цели существует». seekPos=(первая точка x,y, height).
     Обходит дерево в глубину:
       - pathToGoalExists |= node->dist < 0.1 (есть узел у цели);
       - если node->dist <= bestNode->dist:
           при |node->dist - bestNode->dist| < 0.1 (равенство):
             если !optimizedPathCalculated: оптимизировать до текущего bestNode,
             сохранить bestPathLength и seekPos.xy=optimizedPath[1];
             оптимизировать до node, посчитать pathLength; если короче —
             обновить bestNode, bestNumPathPoints, bestPathLength, seekPos.xy;
             optimizedPathCalculated=true;
           иначе (строго ближе): bestNode=node; optimizedPathCalculated=false.
       - DFS child0, затем child1, иначе подъём к следующему child1.
     После обхода: если нет pathToGoalExists — seekPos.xy=root->children[0]->pos
     (запасное первое направление); иначе если путь не оптимизирован —
     оптимизировать bestNode и seekPos.xy=optimizedPath[1]. При
     ai_showObstacleAvoidance оптимизировать bestNode и нарисовать голубые
     стрелки пути на высоте height+4. Возвращает pathToGoalExists. Определяет
     ближайший шаг обхода ИИ.
@param root [EN] Pruned tree root / [RU] Корень обрезанного дерева
@param obstacles [EN] Obstacle array / [RU] Массив препятствий
@param numObstacles [EN] Number of obstacles / [RU] Число препятствий
@param height [EN] Z height for seekPos/debug / [RU] Высота Z для seekPos/отладки
@param curDir [EN] Current AI movement direction / [RU] Текущее направление движения ИИ
@param seekPos [EN] Output next seek position / [RU] Выходная следующая позиция цели
@return [EN] true if path all the way to goal exists / [RU] true, если путь до цели существует
================
*/
bool FindOptimalPath( const pathNode_t *root, const obstacle_t *obstacles, int numObstacles, const float height, const idVec3 &curDir, idVec3 &seekPos ) {
	// [EN] Local ints: loop index, current/best optimized point counts. / [RU] Локальные int: индекс, текущее/лучшее число точек.
	int i, numPathPoints, bestNumPathPoints;
	// [EN] Local pointers: DFS node, previous path child, best node. / [RU] Локальные указатели: узел DFS, предыдущий потомок, лучший узел.
	const pathNode_t *node, *lastNode, *bestNode;
	// [EN] Local array: optimized path points buffer. / [RU] Локальный массив: буфер точек оптимизированного пути.
	idVec2 optimizedPath[MAX_OBSTACLE_PATH];
	// [EN] Local floats: current and best path lengths. / [RU] Локальные float: текущая и лучшая длина пути.
	float pathLength, bestPathLength;
	// [EN] Local bools: whether goal path exists and best path optimized. / [RU] Локальные bool: есть ли путь к цели и оптимизирован ли лучший.
	bool pathToGoalExists, optimizedPathCalculated;

	// [EN] Zero seekPos XY before computing. / [RU] Обнулить XY seekPos перед расчётом.
	seekPos.Zero();
	// [EN] Preserve seekPos Z = height. / [RU] Сохранить Z seekPos = height.
	seekPos.z = height;

	// [EN] No path to goal found yet. / [RU] Путь к цели ещё не найден.
	pathToGoalExists = false;
	// [EN] No optimized path computed yet. / [RU] Оптимизированный путь ещё не посчитан.
	optimizedPathCalculated = false;

	// [EN] Start with root as best node. / [RU] Начать с корня как лучшего узла.
	bestNode = root;
	// [EN] Zero best path point count. / [RU] Ноль лучших точек пути.
	bestNumPathPoints = 0;
	// [EN] Infinite best path length. / [RU] Бесконечная лучшая длина пути.
	bestPathLength = idMath::INFINITY;

	// [EN] DFS starts at root. / [RU] DFS начинается с корня.
	node = root;
	// [EN] Traverse while node exists. / [RU] Обход, пока узел существует.
	while( node ) {

		// [EN] Mark goal existence if node within squared distance 0.1. / [RU] Отметить наличие цели, если квадрат расстояния < 0.1.
		pathToGoalExists |= ( node->dist < 0.1f );

		// [EN] Node closer or equal to current best node? / [RU] Узел ближе или равен лучшему?
		if ( node->dist <= bestNode->dist ) {

			// [EN] Distance nearly tied with best (within 0.1 squared)? / [RU] Дистанция почти равна лучшей (в пределах 0.1 квадрата)?
			if ( idMath::Fabs( node->dist - bestNode->dist ) < 0.1f ) {

				// [EN] Best candidate path not optimized yet? / [RU] Лучший кандидат ещё не оптимизирован?
				if ( !optimizedPathCalculated ) {
					// [EN] Optimize path to previous best node first. / [RU] Сначала оптимизировать путь к предыдущему лучшему узлу.
					bestNumPathPoints = OptimizePath( root, bestNode, obstacles, numObstacles, optimizedPath );
					// [EN] Compute length of previous best optimized path. / [RU] Посчитать длину предыдущего лучшего пути.
					bestPathLength = PathLength( optimizedPath, bestNumPathPoints, curDir.ToVec2() );
					// [EN] Set seekPos XY to first step of previous best path. / [RU] Поставить XY seekPos в первый шаг предыдущего лучшего пути.
					seekPos.ToVec2() = optimizedPath[1];
				}

				// [EN] Optimize path to current node. / [RU] Оптимизировать путь к текущему узлу.
				numPathPoints = OptimizePath( root, node, obstacles, numObstacles, optimizedPath );
				// [EN] Compute length of current optimized path. / [RU] Посчитать длину текущего optimized-пути.
				pathLength = PathLength( optimizedPath, numPathPoints, curDir.ToVec2() );

				// [EN] Current path shorter than best? / [RU] Текущий путь короче лучшего?
				if ( pathLength < bestPathLength ) {
					// [EN] Update best node to current. / [RU] Обновить лучший узел на текущий.
					bestNode = node;
					// [EN] Update best optimized point count. / [RU] Обновить число точек лучшего пути.
					bestNumPathPoints = numPathPoints;
					// [EN] Update best path length. / [RU] Обновить лучшую длину.
					bestPathLength = pathLength;
					// [EN] Update seekPos XY to current path's first step. / [RU] Обновить XY seekPos первым шагом текущего пути.
					seekPos.ToVec2() = optimizedPath[1];
				}
				// [EN] Mark optimized path calculated for current best. / [RU] Отметить, что путь для текущего лучшего посчитан.
				optimizedPathCalculated = true;

			// [EN] Strictly closer node than best. / [RU] Узел строго ближе лучшего.
			} else {

				// [EN] New best node is current node. / [RU] Новый лучший узел — текущий.
				bestNode = node;
				// [EN] Need to optimize this new best later. / [RU] Новый лучший нужно оптимизировать позже.
				optimizedPathCalculated = false;
			}
		}

		// [EN] Descend into left child if present. / [RU] Спуститься в левого потомка, если есть.
		if ( node->children[0] ) {
			// [EN] Go to child 0. / [RU] Перейти к child 0.
			node = node->children[0];
		// [EN] Else descend into right child if present. / [RU] Иначе спуститься в правого потомка.
		} else if ( node->children[1] ) {
			// [EN] Go to child 1. / [RU] Перейти к child 1.
			node = node->children[1];
		// [EN] Leaf: climb to next unexplored right subtree. / [RU] Лист: подняться к следующему непройденному правому поддереву.
		} else {
			// [EN] Climb parents tracking last visited child. / [RU] Подниматься по родителям, помня последнего потомка.
			for ( lastNode = node, node = node->parent; node; lastNode = node, node = node->parent ) {
				// [EN] Parent has unexplored right child? / [RU] У родителя есть непройденный правый потомок?
				if ( node->children[1] && node->children[1] != lastNode ) {
					// [EN] Continue DFS in right child. / [RU] Продолжить DFS в правом потомке.
					node = node->children[1];
					// [EN] Stop climbing. / [RU] Прекратить подъём.
					break;
				}
			}
		}
	}

	// [EN] No path reaches goal? / [RU] Путь до цели не найден?
	if ( !pathToGoalExists ) {
		// [EN] Fallback seekPos XY to first branch child position (root->children[0]). / [RU] Запасной seekPos XY = позиция первого потомка root->children[0].
		seekPos.ToVec2() = root->children[0]->pos;
	// [EN] Path exists but best optimized path not calculated? / [RU] Путь есть, но лучший optimized не посчитан?
	} else if ( !optimizedPathCalculated ) {
		// [EN] Optimize path to bestNode using temporary buffer. / [RU] Оптимизировать путь к bestNode во временный буфер.
		OptimizePath( root, bestNode, obstacles, numObstacles, optimizedPath );
		// [EN] Set seekPos XY to first step of best optimized path. / [RU] Поставить XY seekPos в первый шаг лучшего пути.
		seekPos.ToVec2() = optimizedPath[1];
	}

	// [EN] Developer obstacle avoidance visualization enabled? / [RU] Включена отладочная визуализация обхода препятствий?
	if ( ai_showObstacleAvoidance.GetBool() ) {
		// [EN] Local vectors: debug arrow endpoints. / [RU] Локальные векторы: концы отладочных стрелок.
		idVec3 start, end;
		// [EN] Draw debug path 4 units above AI height. / [RU] Рисовать путь на 4 единицы выше высоты ИИ.
		start.z = end.z = height + 4.0f;
		// [EN] Compute optimized path points for debug drawing. / [RU] Вычислить точки optimized-пути для отладки.
		numPathPoints = OptimizePath( root, bestNode, obstacles, numObstacles, optimizedPath );
		// [EN] Loop over consecutive optimized points. / [RU] Цикл по соседним точкам пути.
		for ( i = 0; i < numPathPoints-1; i++ ) {
			// [EN] Arrow start XY = path point i. / [RU] XY начала стрелки = точка i.
			start.ToVec2() = optimizedPath[i];
			// [EN] Arrow end XY = next path point. / [RU] XY конца стрелки = следующая точка.
			end.ToVec2() = optimizedPath[i+1];
			// [EN] Draw cyan debug arrow for optimized path segment. / [RU] Нарисовать голубую отладочную стрелку сегмента пути.
			gameRenderWorld->DebugArrow( colorCyan, start, end, 1 );
		}
	}

	// [EN] Return whether path reaches goal. / [RU] Вернуть наличие пути до цели.
	return pathToGoalExists;
}

/*
============
idAI::FindPathAroundObstacles

  Finds a path around dynamic obstacles using a path tree with clockwise and counter clockwise edge walks.
============
*/
/*
================
[EN] idAI::FindPathAroundObstacles: static entry point for dynamic obstacle
     avoidance. Existing comment above translated: "Finds a path around dynamic
     obstacles using a path tree with clockwise and counter clockwise edge
     walks." Initializes output path: seekPos=seekPos, firstObstacle=NULL,
     startPosOutsideObstacles=startPos, startPosObstacle=NULL,
     seekPosOutsideObstacles=seekPos, seekPosObstacle=NULL. If !aas returns
     true (no AAS = no obstacle avoidance; direct movement). Builds AAS bounds:
     bounds[1]=aas bbox[0][1], bounds[0]=-bounds[1], bounds[1].z=32.0; obtains
     reachable areaNum via PointReachableAreaNum(startPosOutsideObstacles,
     bounds, WALK|FLY) and pushes start point into that area via
     PushPointIntoAreaNum. Gathers obstacles with GetObstacles(...,
     MAX_OBSTACLES, clipBounds). Pushes start point outside obstacles with
     GetPointOutsideObstacles, records path.startPosObstacle entity if any;
     same for seek point -> path.seekPosObstacle. If pushed start and seek
     collapse to same point (<1 squared) while original start/seek differ >2
     units, returns false (no path around obstacle). Builds path tree via
     BuildPathTree(obstacles,num,clipBounds,startOutside2D,seekOutside2D,
     path) (sets firstObstacle). Debug DrawPathTree if ai_showObstacleAvoidance.
     Prunes tree with PrunePathTree(root,seekOutside2D). Finds optimal detour
     with FindOptimalPath(root,obstacles,num,physics origin z, physics linear
     velocity, path.seekPos). Frees tree and returns pathToGoalExists.
     Directly controls how AI steers around characters/moveables/walls.
[RU] idAI::FindPathAroundObstacles: статическая точка входа динамического
     обхода препятствий. Перевод комментария выше: «ищет путь вокруг
     динамических препятствий деревом путей с обходом рёбер по и против часовой
     стрелки». Инициализирует выходной path: seekPos=seekPos, firstObstacle=NULL,
     startPosOutsideObstacles=startPos, startPosObstacle=NULL,
     seekPosOutsideObstacles=seekPos, seekPosObstacle=NULL. Без aas возвращает
     true (нет AAS — нет обхода, прямое движение). Строит bounds AAS:
     bounds[1]=bbox[0][1], bounds[0]=-bounds[1], bounds[1].z=32.0; получает
     достижимую область areaNum через PointReachableAreaNum(startPosOutside,
     bounds, WALK|FLY) и вдвигает старт в область через PushPointIntoAreaNum.
     Собирает препятствия GetObstacles(..., MAX_OBSTACLES, clipBounds).
     Выталкивает стартовую точку из препятствий GetPointOutsideObstacles и
     запоминает сущность path.startPosObstacle; то же для цели ->
     path.seekPosObstacle. Если вытолкнутые старт и цель совпали (<1 в квадрате),
     а исходные отличаются >2 единиц — вернуть false (обхода нет). Строит дерево
     путей BuildPathTree(obstacles,num,clipBounds,startOutside2D,seekOutside2D,
     path), которое может задать firstObstacle. При ai_showObstacleAvoidance —
     DrawPathTree. Обрезает дерево PrunePathTree(root,seekOutside2D). Ищет
     оптимальный обход FindOptimalPath(root,obstacles,num,physics z, линейная
     скорость физики, path.seekPos). Освобождает дерево и возвращает
     pathToGoalExists. Напрямую управляет обходом персонажей/предметов/стен.
@param physics [EN] AI physics object / [RU] Физика ИИ
@param aas [EN] AAS navigation or NULL / [RU] AAS-навигация или NULL
@param ignore [EN] Entity to ignore / [RU] Игнорируемая сущность
@param startPos [EN] Start world position / [RU] Стартовая мировая позиция
@param seekPos [EN] Desired seek world position / [RU] Желаемая мировая цель
@param path [EN] In/out obstacle path result / [RU] Вход/выход результат обхода
@return [EN] true if a path to goal exists / [RU] true, если путь к цели есть
================
*/
bool idAI::FindPathAroundObstacles( const idPhysics *physics, const idAAS *aas, const idEntity *ignore, const idVec3 &startPos, const idVec3 &seekPos, obstaclePath_t &path ) {
	// [EN] Local ints: obstacle count, AAS area number, containing obstacle index. / [RU] Локальные int: число препятствий, область AAS, индекс содержащего препятствия.
	int numObstacles, areaNum, insideObstacle;
	// [EN] Local array: projected obstacles for this query. / [RU] Локальный массив: спроецированные препятствия запроса.
	obstacle_t obstacles[MAX_OBSTACLES];
	// [EN] Local bounds: obstacle search bounds. / [RU] Локальные границы: границы поиска препятствий.
	idBounds clipBounds;
	// [EN] Local bounds: AAS bounding box for area lookup. / [RU] Локальные границы: бокс AAS для поиска области.
	idBounds bounds;
	// [EN] Local pointer: path tree root. / [RU] Локальный указатель: корень дерева путей.
	pathNode_t *root;
	// [EN] Local bool: whether a full path to goal exists. / [RU] Локальный bool: есть ли полный путь к цели.
	bool pathToGoalExists;

	// [EN] Start output seekPos with requested seek position. / [RU] Задать выходной seekPos запрошенной целью.
	path.seekPos = seekPos;
	// [EN] No first blocking obstacle yet. / [RU] Первое препятствие ещё не определено.
	path.firstObstacle = NULL;
	// [EN] Start position initially unchanged. / [RU] Стартовая позиция изначально без изменений.
	path.startPosOutsideObstacles = startPos;
	// [EN] No obstacle containing start yet. / [RU] Препятствие со стартом ещё не найдено.
	path.startPosObstacle = NULL;
	// [EN] Seek position initially unchanged. / [RU] Цель изначально без изменений.
	path.seekPosOutsideObstacles = seekPos;
	// [EN] No obstacle containing seek yet. / [RU] Препятствие с целью ещё не найдено.
	path.seekPosObstacle = NULL;

	// [EN] No AAS navigation loaded? / [RU] AAS-навигация не загружена?
	if ( !aas ) {
		// [EN] Without AAS treat path as unblocked (direct steering). / [RU] Без AAS считать путь свободным (прямое движение).
		return true;
	}

	// [EN] AAS bounding box upper corner from settings [0][1]. / [RU] Верхний угол бокса AAS из settings [0][1].
	bounds[1] = aas->GetSettings()->boundingBoxes[0][1];
	// [EN] Lower corner is negative upper for symmetric box. / [RU] Нижний угол = минус верхний для симметрии.
	bounds[0] = -bounds[1];
	// [EN] Limit Z height to 32. / [RU] Ограничить высоту Z до 32.
	bounds[1].z = 32.0f;

	// get the AAS area number and a valid point inside that area
	// [EN] Existing comment above translated: find reachable AAS area number for start point (walk/fly). / [RU] Перевод комментария выше: найти достижимую область AAS для старта (ходьба/полёт).
	areaNum = aas->PointReachableAreaNum( path.startPosOutsideObstacles, bounds, (AREA_REACHABLE_WALK|AREA_REACHABLE_FLY) );
	// [EN] Push start point inside found AAS area. / [RU] Вдвинуть стартовую точку в найденную область AAS.
	aas->PushPointIntoAreaNum( areaNum, path.startPosOutsideObstacles );

	// get all the nearby obstacles
	// [EN] Existing comment "get all the nearby obstacles" translated: collect dynamic/AAS wall obstacles near start->seek. / [RU] Перевод комментария «get all the nearby obstacles»: собрать динамические/стеновые препятствия около start->seek.
	numObstacles = GetObstacles( physics, aas, ignore, areaNum, path.startPosOutsideObstacles, path.seekPosOutsideObstacles, obstacles, MAX_OBSTACLES, clipBounds );

	// get a source position outside the obstacles
	// [EN] Existing comment "get a source position outside the obstacles" translated: push start point outside obstacles, recording containing obstacle. / [RU] Перевод комментария «get a source position outside the obstacles»: вытолкнуть старт из препятствий с записью содержащего.
	GetPointOutsideObstacles( obstacles, numObstacles, path.startPosOutsideObstacles.ToVec2(), &insideObstacle, NULL );
	// [EN] Start point was inside an obstacle? / [RU] Старт был внутри препятствия?
	if ( insideObstacle != -1 ) {
		// [EN] Remember entity containing start (may be NULL for wall). / [RU] Запомнить сущность, содержащую старт (NULL для стены).
		path.startPosObstacle = obstacles[insideObstacle].entity;
	}

	// get a goal position outside the obstacles
	// [EN] Existing comment "get a goal position outside the obstacles" translated: push seek point outside obstacles. / [RU] Перевод комментария «get a goal position outside the obstacles»: вытолкнуть цель из препятствий.
	GetPointOutsideObstacles( obstacles, numObstacles, path.seekPosOutsideObstacles.ToVec2(), &insideObstacle, NULL );
	// [EN] Seek point was inside an obstacle? / [RU] Цель была внутри препятствия?
	if ( insideObstacle != -1 ) {
		// [EN] Remember entity containing seek position. / [RU] Запомнить сущность, содержащую цель.
		path.seekPosObstacle = obstacles[insideObstacle].entity;
	}

	// if start and destination are pushed to the same point, we don't have a path around the obstacle
	// [EN] Existing comment above translated: if pushed start and goal are within 1 unit while originals are far (>2 units), obstacle blocks passage. / [RU] Перевод комментария выше: если вытолкнутые старт и цель в пределах 1 ед., а исходные далеко (>2 ед.), препятствие перекрывает проход.
	if ( ( path.seekPosOutsideObstacles.ToVec2() - path.startPosOutsideObstacles.ToVec2() ).LengthSqr() < Square( 1.0f ) ) {
		// [EN] Original start/seek separated more than 2 units? / [RU] Исходные старт/цель разнесены больше 2 единиц?
		if ( ( seekPos.ToVec2() - startPos.ToVec2() ).LengthSqr() > Square( 2.0f ) ) {
			// [EN] No path around obstacle exists. / [RU] Пути вокруг препятствия нет.
			return false;
		}
	}

	// build a path tree
	// [EN] Existing comment "build a path tree" translated: build obstacle edge-walk tree from corrected start/goal. / [RU] Перевод комментария «build a path tree»: построить дерево обхода рёбер из скорректированных старта/цели.
	root = BuildPathTree( obstacles, numObstacles, clipBounds, path.startPosOutsideObstacles.ToVec2(), path.seekPosOutsideObstacles.ToVec2(), path );

	// draw the path tree
	// [EN] Existing comment "draw the path tree" translated: debug draw tree when ai_showObstacleAvoidance enabled. / [RU] Перевод комментария «draw the path tree»: отладочно нарисовать дерево при ai_showObstacleAvoidance.
	if ( ai_showObstacleAvoidance.GetBool() ) {
		// [EN] Draw path tree at AI physics origin height. / [RU] Нарисовать дерево путей на высоте origin физики ИИ.
		DrawPathTree( root, physics->GetOrigin().z );
	}

	// prune the tree
	// [EN] Existing comment "prune the tree" translated: prune branches to closest-to-goal nodes. / [RU] Перевод комментария «prune the tree»: обрезать ветви к ближайшим к цели узлам.
	PrunePathTree( root, path.seekPosOutsideObstacles.ToVec2() );

	// find the optimal path
	// [EN] Existing comment "find the optimal path" translated: optimize/prune tree and write next seek position. / [RU] Перевод комментария «find the optimal path»: оптимизировать дерево и записать следующую позицию цели.
	pathToGoalExists = FindOptimalPath( root, obstacles, numObstacles, physics->GetOrigin().z, physics->GetLinearVelocity(), path.seekPos );

	// free the tree
	// [EN] Existing comment "free the tree" translated: return all path nodes to allocator. / [RU] Перевод комментария «free the tree»: вернуть все узлы дерева аллокатору.
	FreePathTree_r( root );

	// [EN] Return whether path around obstacles to goal exists. / [RU] Вернуть наличие пути к цели вокруг препятствий.
	return pathToGoalExists;
}

/*
============
idAI::FreeObstacleAvoidanceNodes
============
*/
/*
================
[EN] idAI::FreeObstacleAvoidanceNodes: shuts down global pathNodeAllocator
     freeing cached path-node blocks (called when level/map shuts down or AI
     system cleans up). No gameplay state changed.
[RU] idAI::FreeObstacleAvoidanceNodes: завершает работу глобального
     pathNodeAllocator, освобождая блоки узлов путей (вызывается при выгрузке
     уровня/очистке ИИ). Игровое состояние не меняет.
================
*/
void idAI::FreeObstacleAvoidanceNodes( void ) {
	// [EN] Release all allocator blocks for path nodes. / [RU] Освободить все блоки аллокатора узлов путей.
	pathNodeAllocator.Shutdown();
}


/*
===============================================================================

	Path Prediction

	Uses the AAS to quickly and accurately predict a path for a certain
	period of time based on an initial position and velocity.

===============================================================================
*/

/*
=============================================================================
[EN] Existing section comment translated: Path Prediction. Uses AAS to quickly
     and accurately predict a path for a time period from initial position and
     velocity. OVERCLIP (1.001) slightly overshoots plane projection to avoid
     numerical sticking; MAX_FRAME_SLIDE = 5 limits slide iterations per frame.
[RU] Перевод комментария раздела: предсказание пути. Использует AAS для
     быстрого и точного предсказания траектории на время из начальной позиции и
     скорости. OVERCLIP (1.001) слегка перешагивает плоскость проекции во
     избежание залипания; MAX_FRAME_SLIDE = 5 ограничивает скольжения за кадр.
=============================================================================
*/
// [EN] OVERCLIP: overshoot factor for projecting velocity/delta onto collision planes. / [RU] OVERCLIP: коэффициент перешагивания при проекции скорости/delta на плоскость.
const float OVERCLIP			= 1.001f;
// [EN] Maximum surface-slide iterations per simulation frame (5). / [RU] Максимум скольжений по поверхности за кадр (5).
const int MAX_FRAME_SLIDE		= 5;

/*
================
[EN] pathTrace_t: temporary result of one PathTrace segment: fraction along
     segment (0..1), endPos final point, normal collision normal, blockingEntity
     entity/world blocking or NULL. Used inside PredictPath/PathTrace.
[RU] pathTrace_t: временный результат одного отрезка PathTrace: fraction вдоль
     отрезка (0..1), endPos конечная точка, normal нормаль столкновения,
     blockingEntity блокирующая сущность/мир или NULL. Используется в
     PredictPath/PathTrace.
================
*/
typedef struct pathTrace_s {
	// [EN] Fraction of movement completed before hit (1 = free). / [RU] Доля пройденного пути до удара (1 = свободно).
	float					fraction;
	// [EN] End position after trace. / [RU] Конечная позиция после трассировки.
	idVec3					endPos;
	// [EN] Normal of blocking plane/entity. / [RU] Нормаль блокирующей плоскости/сущности.
	idVec3					normal;
	// [EN] Entity blocking movement (NULL if none). / [RU] Сущность, блокирующая движение (NULL если нет).
	const idEntity *		blockingEntity;
} pathTrace_t;

/*
============
PathTrace

  Returns true if a stop event was triggered.
============
*/
/*
================
[EN] PathTrace: traces movement start->end for entity using AAS if available
     and entity collision, returning true if a stop event was triggered.
     Existing comment above translated: "Returns true if a stop event was
     triggered." Zeroes trace. If !aas or !aas->GetSettings(): uses
     gameLocal.clip.Translation(clipTrace, start, end, ent clip model, axis,
     MASK_MONSTERSOLID, ent) (original NOTE says expensive ledge detection
     could be done without AAS but is not); fills trace fraction/endPos/normal/
     blockingEntity from clipTrace. Else uses AAS: aasTrace.getOutOfSolid=true;
     if stopEvent&SE_ENTER_LEDGE_AREA sets flags|=AREA_LEDGE; if
     stopEvent&SE_ENTER_OBSTACLE sets travelFlags|=TFL_INVALID; aas->Trace(
     aasTrace,start,end); then checks entity collisions along start->
     aasTrace.endpos with gameLocal.clip.TranslationEntities(...). If no entity
     hit (clipTrace.fraction>=1): fills trace from AAS (fraction, endPos,
     plane normal via GetPlane(planeNum), blockingEntity=gameLocal.world);
     if aasTrace.fraction<1: for SE_ENTER_LEDGE_AREA and blocking area flag
     AREA_LEDGE fills path.endPos/endNormal/endEvent=SE_ENTER_LEDGE_AREA/
     blockingEntity, debug red line if ai_debugMove, returns true; similarly
     for SE_ENTER_OBSTACLE and blocking area travel flag TFL_INVALID -> event
     SE_ENTER_OBSTACLE, returns true. If entity hit blocked first, fills trace
     from clipTrace. Finally if trace.fraction>=1 sets blockingEntity=NULL and
     returns false (no stop event). Used per segment in PredictPath.
[RU] PathTrace: трассирует движение start->end для сущности через AAS (если
     есть) и столкновения сущностей; возвращает true при срабатывании события
     остановки. Перевод комментария выше: «возвращает true, если сработало
     событие остановки». Обнуляет trace. Без aas/GetSettings(): используется
     gameLocal.clip.Translation(clipTrace,start,end,клип сущности,ось,
     MASK_MONSTERSOLID,ent) (NOTE: без AAS можно было бы дорого проверять
     обрывы, но это не сделано); trace заполняется из clipTrace. Иначе AAS:
     aasTrace.getOutOfSolid=true; stopEvent&SE_ENTER_LEDGE_AREA -> flags|=
     AREA_LEDGE; stopEvent&SE_ENTER_OBSTACLE -> travelFlags|=TFL_INVALID;
     aas->Trace(aasTrace,start,end); затем столкновения сущностей на отрезке
     start->aasTrace.endpos через TranslationEntities. Если сущности не мешают
     (clipTrace.fraction>=1): trace из AAS (fraction, endPos, нормаль плоскости
     GetPlane(planeNum), blockingEntity=gameLocal.world); при
     aasTrace.fraction<1: для SE_ENTER_LEDGE_AREA и флага AREA_LEDGE у
     блокирующей области заполняются path.endPos/endNormal/endEvent=
     SE_ENTER_LEDGE_AREA/blockingEntity, при ai_debugMove красная линия,
     возврат true; аналогично SE_ENTER_OBSTACLE и TFL_INVALID ->
     SE_ENTER_OBSTACLE, возврат true. Если сначала ударила сущность — trace из
     clipTrace. Если trace.fraction>=1, blockingEntity=NULL; возврат false
     (события нет). Используется по сегментам в PredictPath.
@param ent [EN] Moving entity / [RU] Движущаяся сущность
@param aas [EN] AAS navigation or NULL / [RU] AAS-навигация или NULL
@param start [EN] Segment start world position / [RU] Начало отрезка
@param end [EN] Segment end world position / [RU] Конец отрезка
@param stopEvent [EN] Stop event flags mask (SE_*) / [RU] Маска событий остановки (SE_*)
@param trace [EN] Output trace result / [RU] Выходной результат трассировки
@param path [EN] Output predicted path to fill on event / [RU] Выходной путь при событии
@return [EN] true if stop event triggered / [RU] true, если событие остановки сработало
================
*/
bool PathTrace( const idEntity *ent, const idAAS *aas, const idVec3 &start, const idVec3 &end, int stopEvent, struct pathTrace_s &trace, predictedPath_t &path ) {
	// [EN] Local clip trace for entity collision. / [RU] Локальная трассировка столкновений сущностей.
	trace_t clipTrace;
	// [EN] Local AAS trace result. / [RU] Локальный результат трассировки AAS.
	aasTrace_t aasTrace;

	// [EN] Zero trace result before tracing. / [RU] Обнулить результат trace.
	memset( &trace, 0, sizeof( trace ) );

	// [EN] AAS unavailable or has no settings? / [RU] AAS недоступна или без настроек?
	if ( !aas || !aas->GetSettings() ) {

		// [EN] Fallback: clip translation with entity clip model/mask MASK_MONSTERSOLID ignoring self. / [RU] Запасной путь: clip Translation клип-моделью сущности с MASK_MONSTERSOLID без себя.
		gameLocal.clip.Translation( clipTrace, start, end, ent->GetPhysics()->GetClipModel(),
									// [EN] Continuation of Translation call (axis and clip mask/ignore). / [RU] Продолжение вызова Translation (ось, маска, ignore).
									ent->GetPhysics()->GetClipModel()->GetAxis(), MASK_MONSTERSOLID, ent );

		// NOTE: could do (expensive) ledge detection here for when there is no AAS file

		// [EN] Existing NOTE above translated: expensive ledge detection could be done without AAS but is omitted; copy clip fraction. / [RU] Перевод NOTE выше: дорогое определение обрывов без AAS не делается; скопировать fraction.
		trace.fraction = clipTrace.fraction;
		// [EN] Copy end position from clip trace. / [RU] Скопировать конечную позицию из clipTrace.
		trace.endPos = clipTrace.endpos;
		// [EN] Copy collision normal. / [RU] Скопировать нормаль столкновения.
		trace.normal = clipTrace.c.normal;
		// [EN] Resolve blocking entity from collision entity number. / [RU] Найти блокирующую сущность по номеру.
		trace.blockingEntity = gameLocal.entities[ clipTrace.c.entityNum ];
	// [EN] AAS available: trace in AAS space. / [RU] AAS доступна: трассировать в пространстве AAS.
	} else {
		// [EN] AAS trace should push out of solid space. / [RU] Трассировка AAS должна выталкивать из solid.
		aasTrace.getOutOfSolid = true;
		// [EN] Stop when entering ledge area requested? / [RU] Запрошена остановка при входе в зону обрыва?
		if ( stopEvent & SE_ENTER_LEDGE_AREA ) {
			// [EN] Mark ledge areas as blockers in AAS trace. / [RU] Пометить области обрывов как блокирующие в AAS-трассировке.
			aasTrace.flags |= AREA_LEDGE;
		}
		// [EN] Stop when entering obstacle area requested? / [RU] Запрошена остановка при входе в область препятствия?
		if ( stopEvent & SE_ENTER_OBSTACLE ) {
			// [EN] Mark invalid obstacle-flag areas as blockers. / [RU] Пометить области с TFL_INVALID как блокирующие.
			aasTrace.travelFlags |= TFL_INVALID;
		}

		// [EN] Run AAS trace along segment. / [RU] Выполнить AAS-трассировку отрезка.
		aas->Trace( aasTrace, start, end );

		// [EN] Check entity collisions from start to AAS end position. / [RU] Проверить столкновения сущностей от старта до конца AAS.
		gameLocal.clip.TranslationEntities( clipTrace, start, aasTrace.endpos, ent->GetPhysics()->GetClipModel(),
											// [EN] Continuation: clip axis, MASK_MONSTERSOLID and ignore self. / [RU] Продолжение: ось клипа, MASK_MONSTERSOLID и игнор себя.
											ent->GetPhysics()->GetClipModel()->GetAxis(), MASK_MONSTERSOLID, ent );

		// [EN] No entity blocked along AAS path? / [RU] Ни одна сущность не заблокировала путь AAS?
		if ( clipTrace.fraction >= 1.0f ) {

			// [EN] Use AAS fraction as trace fraction. / [RU] Использовать fraction AAS.
			trace.fraction = aasTrace.fraction;
			// [EN] Use AAS end position. / [RU] Использовать конечную позицию AAS.
			trace.endPos = aasTrace.endpos;
			// [EN] Collision normal from AAS blocking plane. / [RU] Нормаль столкновения из блокирующей плоскости AAS.
			trace.normal = aas->GetPlane( aasTrace.planeNum ).Normal();
			// [EN] World is initial blocking entity for AAS wall block. / [RU] Мир — начальная блокирующая сущность для стены AAS.
			trace.blockingEntity = gameLocal.world;

			// [EN] AAS trace stopped before reaching end? / [RU] AAS-трассировка остановилась до конца?
			if ( aasTrace.fraction < 1.0f ) {
				// [EN] Ledge stop requested? / [RU] Запрошена остановка из-за обрыва?
				if ( stopEvent & SE_ENTER_LEDGE_AREA ) {
					// [EN] Blocking area flagged as ledge? / [RU] Блокирующая область помечена как обрыв?
					if ( aas->AreaFlags( aasTrace.blockingAreaNum ) & AREA_LEDGE ) {
						// [EN] Record end position in predicted path. / [RU] Записать конечную позицию в путь.
						path.endPos = trace.endPos;
						// [EN] Record end normal. / [RU] Записать конечную нормаль.
						path.endNormal = trace.normal;
						// [EN] Record stop event SE_ENTER_LEDGE_AREA. / [RU] Записать событие SE_ENTER_LEDGE_AREA.
						path.endEvent = SE_ENTER_LEDGE_AREA;
						// [EN] Record blocking entity. / [RU] Записать блокирующую сущность.
						path.blockingEntity = trace.blockingEntity;

						// [EN] AI move debug cvar enabled? / [RU] Включена отладка движения ИИ?
						if ( ai_debugMove.GetBool() ) {
							// [EN] Draw red debug line start -> AAS stop point. / [RU] Нарисовать красную линию start -> точка остановки AAS.
							gameRenderWorld->DebugLine( colorRed, start, aasTrace.endpos );
						}
						// [EN] Stop event triggered for ledge. / [RU] Событие остановки из-за обрыва сработало.
						return true;
					}
				}
				// [EN] Obstacle stop requested? / [RU] Запрошена остановка из-за препятствия?
				if ( stopEvent & SE_ENTER_OBSTACLE ) {
					// [EN] Blocking area has TFL_INVALID obstacle travel flag? / [RU] У блокирующей области флаг TFL_INVALID?
					if ( aas->AreaTravelFlags( aasTrace.blockingAreaNum ) & TFL_INVALID ) {
						// [EN] Record end position for obstacle event. / [RU] Записать конечную позицию для препятствия.
						path.endPos = trace.endPos;
						// [EN] Record end normal. / [RU] Записать нормаль.
						path.endNormal = trace.normal;
						// [EN] Record stop event SE_ENTER_OBSTACLE. / [RU] Записать событие SE_ENTER_OBSTACLE.
						path.endEvent = SE_ENTER_OBSTACLE;
						// [EN] Record blocking entity. / [RU] Записать блокирующую сущность.
						path.blockingEntity = trace.blockingEntity;

						// [EN] AI debug movement enabled? / [RU] Отладка движения ИИ включена?
						if ( ai_debugMove.GetBool() ) {
							// [EN] Draw red debug line to obstacle stop. / [RU] Нарисовать красную линию к точке остановки.
							gameRenderWorld->DebugLine( colorRed, start, aasTrace.endpos );
						}
						// [EN] Obstacle stop event triggered. / [RU] Событие остановки из-за препятствия сработало.
						return true;
					}
				}
			}
		// [EN] Entity collision blocked before AAS end. / [RU] Столкновение с сущностью заблокировало раньше конца AAS.
		} else {
			// [EN] Copy entity-blocked fraction. / [RU] Скопировать fraction блокировки сущностью.
			trace.fraction = clipTrace.fraction;
			// [EN] Copy entity-blocked end position. / [RU] Скопировать конечную позицию при блокировке сущностью.
			trace.endPos = clipTrace.endpos;
			// [EN] Copy entity collision normal. / [RU] Скопировать нормаль столкновения с сущностью.
			trace.normal = clipTrace.c.normal;
			// [EN] Resolve blocking entity. / [RU] Найти блокирующую сущность.
			trace.blockingEntity = gameLocal.entities[ clipTrace.c.entityNum ];
		}
	}

	// [EN] Full segment traversed (trace fraction 1)? / [RU] Отрезок пройден полностью (fraction 1)?
	if ( trace.fraction >= 1.0f ) {
		// [EN] No blocking entity on free path. / [RU] На свободном пути нет блокирующей сущности.
		trace.blockingEntity = NULL;
	}

	// [EN] No stop event triggered. / [RU] Событие остановки не сработало.
	return false;
}

/*
============
idAI::PredictPath

  Can also be used when there is no AAS file available however ledges are not detected.
============
*/
/*
================
[EN] idAI::PredictPath: simulates entity movement from start with velocity
     over totalTime in frameTime steps and returns true if a stopEvent was
     triggered. Existing comment above translated: "Can also be used when
     there is no AAS file available however ledges are not detected."
     Reads gravity, gravityDir, invGravityDir, maxStepHeight, minFloorCos from
     AAS settings if available, else defaults DEFAULT_GRAVITY_VEC3, (0,0,-1),
     (0,0,1), 14.0, 0.7. Initializes outputs: endPos=start, endVelocity=
     velocity, endNormal=0, endEvent=0, endTime=0, blockingEntity=NULL.
     curStart=start, curVelocity=velocity. numFrames=ceil(totalTime/frameTime);
     curFrameTime=frameTime. For each frame i: on last frame curFrameTime=
     totalTime - i*curFrameTime (partial remainder); delta=curVelocity*
     curFrameTime*0.001 (movement this frame); set path.endVelocity/
     endTime=i*frameTime. Sliding loop j<MAX_FRAME_SLIDE (5): save lineStart=
     curStart; stepping loop step<3: curEnd=curStart+delta; PathTrace -> if
     stop event return true. If step>0: step-down test from trace.endPos
     downward by previous stepUp; PathTrace -> return true on event; if
     stepped result did not move farther than lastEnd within 0.1 or surface
     normal dot invGravityDir < minFloorCos (not walkable floor): if
     stopEvent&SE_BLOCKED set path.endPos=lastEnd, endEvent=SE_BLOCKED, debug
     red line, return true; else curStart=lastEnd and break step loop.
     Otherwise (step==0 or after): store endNormal/blockingEntity; if trace
     unblocked (fraction>=1) or floor surface (normal dot invGravityDir >
     minFloorCos): curStart=trace.endPos and break step loop. Save lastEnd=
     trace.endPos; step up by invGravityDir*maxStepHeight; PathTrace step-up
     -> return true on event; scale stepUp by trace.fraction, curStart=
     trace.endPos and try next step. After step loop debug red line lineStart->
     curStart if ai_debugMove; if trace.fraction>=1 break slide loop (free
     movement done). Else project delta and curVelocity onto trace.normal
     plane with OVERCLIP to slide along surface. If stopEvent&SE_BLOCKED and
     horizontal velocity relative to gravity reversed compared to original
     velocity: path.endPos=curStart, endEvent=SE_BLOCKED, return true. After
     slide loop if j>=MAX_FRAME_SLIDE and stopEvent&SE_BLOCKED: set blocked
     endPos/event and return true. Add gravity to curVelocity: +=gravity*
     frameTime*0.001. After all frames: endTime=totalTime, endVelocity=
     curVelocity, endPos=curStart, endEvent=0; return false. Used by AI for
     movement prediction/steering/attack checks.
[RU] idAI::PredictPath: моделирует движение сущности из start со скоростью
     velocity за totalTime шагами frameTime; возвращает true при срабатывании
     stopEvent. Перевод комментария выше: «можно использовать без AAS-файла,
     но обрывы тогда не определяются». Берёт gravity, gravityDir,
     invGravityDir, maxStepHeight, minFloorCos из настроек AAS, иначе значения
     по умолчанию DEFAULT_GRAVITY_VEC3, (0,0,-1), (0,0,1), 14.0, 0.7.
     Инициализирует выходы: endPos=start, endVelocity=velocity, endNormal=0,
     endEvent=0, endTime=0, blockingEntity=NULL. curStart=start,
     curVelocity=velocity. numFrames=ceil(totalTime/frameTime);
     curFrameTime=frameTime. Для каждого кадра i: на последнем кадре
     curFrameTime=totalTime - i*curFrameTime (остаток); delta=curVelocity*
     curFrameTime*0.001; path.endVelocity/endTime=i*frameTime. Цикл скольжения
     j<MAX_FRAME_SLIDE (5): сохранить lineStart=curStart; цикл шагов step<3:
     curEnd=curStart+delta; PathTrace -> при событии вернуть true. При step>0:
     проверка шага вниз из trace.endPos на прошлый stepUp; PathTrace -> true при
     событии; если шаг не продвинул дальше lastEnd в пределах 0.1 или нормаль
     поверхности * invGravityDir < minFloorCos (не пол): при stopEvent&
     SE_BLOCKED задать path.endPos=lastEnd, endEvent=SE_BLOCKED, красная линия
     отладки, вернуть true; иначе curStart=lastEnd и break цикла шагов.
     Иначе: сохранить endNormal/blockingEntity; если trace не заблокирован
     (fraction>=1) или пол (normal*invGravityDir > minFloorCos): curStart=
     trace.endPos и break шагов. Сохранить lastEnd=trace.endPos; шаг вверх
     invGravityDir*maxStepHeight; PathTrace вверх -> true при событии; умножить
     stepUp на trace.fraction, curStart=trace.endPos, следующий step. После
     шагов при ai_debugMove красная линия lineStart->curStart; если
     trace.fraction>=1 — break цикла скольжения. Иначе спроецировать delta и
     curVelocity на плоскость trace.normal с OVERCLIP (скольжение). При
     stopEvent&SE_BLOCKED и развороте горизонтальной скорости относительно
     исходной velocity: path.endPos=curStart, endEvent=SE_BLOCKED, true. После
     скольжения при j>=MAX_FRAME_SLIDE и SE_BLOCKED — blocked endPos/event,
     true. Добавить гравитацию: curVelocity += gravity*frameTime*0.001. После
     всех кадров: endTime=totalTime, endVelocity=curVelocity, endPos=curStart,
     endEvent=0; false. Используется ИИ для предсказания движения/руления/атак.
@param ent [EN] Moving entity / [RU] Движущаяся сущность
@param aas [EN] AAS navigation or NULL / [RU] AAS-навигация или NULL
@param start [EN] Initial world position / [RU] Начальная позиция
@param velocity [EN] Initial velocity units/s / [RU] Начальная скорость ед/с
@param totalTime [EN] Total prediction time ms / [RU] Полное время прогноза мс
@param frameTime [EN] Simulation frame step ms / [RU] Шаг кадра симуляции мс
@param stopEvent [EN] Stop event flags mask / [RU] Маска событий остановки
@param path [EN] Output predicted path / [RU] Выходной предсказанный путь
@return [EN] true if stop event triggered / [RU] true при событии остановки
================
*/
bool idAI::PredictPath( const idEntity *ent, const idAAS *aas, const idVec3 &start, const idVec3 &velocity, int totalTime, int frameTime, int stopEvent, predictedPath_t &path ) {
	// [EN] Local ints: loops, frame count, current frame duration. / [RU] Локальные int: циклы, число кадров, длительность кадра.
	int i, j, step, numFrames, curFrameTime;
	// [EN] Local vectors: frame delta, current segment, velocity, last/step positions. / [RU] Локальные векторы: delta кадра, текущий отрезок, скорость, прошлая/шаговая позиции.
	idVec3 delta, curStart, curEnd, curVelocity, lastEnd, stepUp, tmpStart;
	// [EN] Local vectors: gravity vector/direction and inverse gravity direction. / [RU] Локальные векторы: гравитация, её направление и обратное направление.
	idVec3 gravity, gravityDir, invGravityDir;
	// [EN] Local floats: max step-up height and minimum floor cosine. / [RU] Локальные float: макс. высота шага и мин. косинус пола.
	float maxStepHeight, minFloorCos;
	// [EN] Local path trace result for current segment. / [RU] Локальный результат трассировки текущего отрезка.
	pathTrace_t trace;

	// [EN] AAS and its settings available? / [RU] AAS и её настройки доступны?
	if ( aas && aas->GetSettings() ) {
		// [EN] Use AAS gravity vector. / [RU] Использовать гравитацию AAS.
		gravity = aas->GetSettings()->gravity;
		// [EN] Use AAS gravity direction. / [RU] Использовать направление гравитации AAS.
		gravityDir = aas->GetSettings()->gravityDir;
		// [EN] Use inverse gravity direction. / [RU] Использовать обратное направление гравитации.
		invGravityDir = aas->GetSettings()->invGravityDir;
		// [EN] Use AAS max step height. / [RU] Использовать maxStepHeight AAS.
		maxStepHeight = aas->GetSettings()->maxStepHeight;
		// [EN] Use AAS min floor cosine. / [RU] Использовать minFloorCos AAS.
		minFloorCos = aas->GetSettings()->minFloorCos;
	// [EN] Fallback constants without AAS. / [RU] Запасные константы без AAS.
	} else {
		// [EN] Default gravity vector. / [RU] Вектор гравитации по умолчанию.
		gravity = DEFAULT_GRAVITY_VEC3;
		// [EN] Default gravity points down Z. / [RU] Гравитация по умолчанию вниз по Z.
		gravityDir = idVec3( 0, 0, -1 );
		// [EN] Inverse gravity points up Z. / [RU] Обратная гравитация вверх по Z.
		invGravityDir = idVec3( 0, 0, 1 );
		// [EN] Default step-up height 14 units. / [RU] Высота шага по умолчанию 14 ед.
		maxStepHeight = 14.0f;
		// [EN] Default walkable floor cosine 0.7 (~45°). / [RU] Косинус пола по умолчанию 0.7 (~45°).
		minFloorCos = 0.7f;
	}

	// [EN] Initial predicted endPos = start. / [RU] Начальный endPos = start.
	path.endPos = start;
	// [EN] Initial predicted endVelocity = input velocity. / [RU] Начальный endVelocity = входная скорость.
	path.endVelocity = velocity;
	// [EN] No surface normal yet. / [RU] Нормали поверхности пока нет.
	path.endNormal.Zero();
	// [EN] No stop event yet. / [RU] События остановки нет.
	path.endEvent = 0;
	// [EN] Elapsed time starts at 0. / [RU] Прошло время 0.
	path.endTime = 0;
	// [EN] No blocking entity yet. / [RU] Блокирующей сущности нет.
	path.blockingEntity = NULL;

	// [EN] Current simulated position starts at start. / [RU] Текущая позиция симуляции = start.
	curStart = start;
	// [EN] Current simulated velocity starts at velocity. / [RU] Текущая скорость симуляции = velocity.
	curVelocity = velocity;

	// [EN] Number of frames = ceil(totalTime/frameTime). / [RU] Число кадров = ceil(totalTime/frameTime).
	numFrames = ( totalTime + frameTime - 1 ) / frameTime;
	// [EN] Current frame duration starts at frameTime. / [RU] Длительность кадра = frameTime.
	curFrameTime = frameTime;
	// [EN] Simulate frame by frame. / [RU] Моделировать кадр за кадром.
	for ( i = 0; i < numFrames; i++ ) {

		// [EN] Last frame of prediction? / [RU] Последний кадр прогноза?
		if ( i == numFrames-1 ) {
			// [EN] Trim last frame to remaining time totalTime - i*frameTime. / [RU] Урезать последний кадр до остатка totalTime - i*frameTime.
			curFrameTime = totalTime - i * curFrameTime;
		}

		// [EN] Frame movement delta = velocity * frame duration in seconds. / [RU] delta кадра = скорость * длительность в секундах.
		delta = curVelocity * curFrameTime * 0.001f;

		// [EN] Store velocity at this predicted frame. / [RU] Сохранить скорость на этом кадре прогноза.
		path.endVelocity = curVelocity;
		// [EN] Store elapsed predicted time for this frame. / [RU] Сохранить прошедшее время кадра.
		path.endTime = i * frameTime;

		// allow sliding along a few surfaces per frame
		// [EN] Existing comment "allow sliding along a few surfaces per frame" translated: up to MAX_FRAME_SLIDE slide iterations. / [RU] Перевод комментария «allow sliding along a few surfaces per frame»: до MAX_FRAME_SLIDE скольжений за кадр.
		for ( j = 0; j < MAX_FRAME_SLIDE; j++ ) {

			// [EN] Remember segment start for debug line. / [RU] Запомнить начало отрезка для отладочной линии.
			idVec3 lineStart = curStart;

			// allow stepping up three times per frame
			// [EN] Existing comment "allow stepping up three times per frame" translated: up to 3 step-up attempts. / [RU] Перевод комментария «allow stepping up three times per frame»: до 3 попыток шага вверх.
			for ( step = 0; step < 3; step++ ) {

				// [EN] Try moving full frame delta. / [RU] Попробовать сдвинуться на полный delta.
				curEnd = curStart + delta;
				// [EN] Trace segment; if stop event triggered return true. / [RU] Трассировать отрезок; при событии остановки вернуть true.
				if ( PathTrace( ent, aas, curStart, curEnd, stopEvent, trace, path ) ) {
					// [EN] Stop event during move. / [RU] Событие остановки при движении.
					return true;
				}

				// [EN] After step-up attempt, step down? / [RU] После шага вверх спуститься вниз?
				if ( step ) {

					// step down at end point
					// [EN] Existing comment "step down at end point" translated: start downward trace from moved end position. / [RU] Перевод комментария «step down at end point»: начать трассировку вниз из достигнутой позиции.
					tmpStart = trace.endPos;
					// [EN] End point = tmpStart - stepUp (drop back down). / [RU] Конец = tmpStart - stepUp (опуститься обратно).
					curEnd = tmpStart - stepUp;
					// [EN] Trace step-down; stop event returns true. / [RU] Трассировать спуск; событие остановки -> true.
					if ( PathTrace( ent, aas, tmpStart, curEnd, stopEvent, trace, path ) ) {
						// [EN] Stop event during step down. / [RU] Событие остановки при спуске.
						return true;
					}

					// if not moved any further than without stepping up, or if not on a floor surface
					// [EN] Existing comment above translated: step-up did not move farther than lastEnd within 0.1, or landed non-floor surface. / [RU] Перевод комментария выше: шаг вверх не продвинул дальше lastEnd в пределах 0.1 или приземление не на пол.
					if ( (lastEnd - start).LengthSqr() > (trace.endPos - start).LengthSqr() - 0.1f ||
								// [EN] Continuation: surface normal dot invGravityDir below minFloorCos. / [RU] Продолжение: нормаль * invGravityDir меньше minFloorCos.
								( trace.normal * invGravityDir ) < minFloorCos ) {
						// [EN] Blocked stop event requested? / [RU] Запрошено событие блокировки?
						if ( stopEvent & SE_BLOCKED ) {
							// [EN] Report blocked at last valid end position. / [RU] Сообщить блокировку в последней валидной позиции.
							path.endPos = lastEnd;
							// [EN] End event SE_BLOCKED. / [RU] Событие SE_BLOCKED.
							path.endEvent = SE_BLOCKED;

							// [EN] AI debug movement enabled? / [RU] Отладка движения ИИ включена?
							if ( ai_debugMove.GetBool() ) {
								// [EN] Draw red line for blocked frame. / [RU] Нарисовать красную линию блокировки кадра.
								gameRenderWorld->DebugLine( colorRed, lineStart, lastEnd );
							}

							// [EN] Stop event triggered by block. / [RU] Событие остановки по блокировке.
							return true;
						}

						// [EN] No SE_BLOCKED requested: revert to last valid position. / [RU] SE_BLOCKED не нужен: вернуться в последнюю валидную позицию.
						curStart = lastEnd;
						// [EN] Stop step-up attempts. / [RU] Прекратить попытки шага вверх.
						break;
					}
				}

				// [EN] Save collision normal of current trace. / [RU] Сохранить нормаль столкновения трассировки.
				path.endNormal = trace.normal;
				// [EN] Save blocking entity of current trace. / [RU] Сохранить блокирующую сущность трассировки.
				path.blockingEntity = trace.blockingEntity;

				// if the trace is not blocked or blocked by a floor surface
				// [EN] Existing comment above translated: not blocked (fraction>=1) or hit surface is walkable floor. / [RU] Перевод комментария выше: не заблокировано (fraction>=1) или удар о проходимый пол.
				if ( trace.fraction >= 1.0f || ( trace.normal * invGravityDir ) > minFloorCos ) {
					// [EN] Accept moved start position. / [RU] Принять перемещённую стартовую позицию.
					curStart = trace.endPos;
					// [EN] Stop step attempts. / [RU] Прекратить попытки шагов.
					break;
				}

				// save last result
				// [EN] Existing comment "save last result" translated: remember last valid end before trying to step over obstacle. / [RU] Перевод комментария «save last result»: запомнить последний валидный конец перед шагом через препятствие.
				lastEnd = trace.endPos;

				// step up
				// [EN] Existing comment "step up" translated: upward vector of maxStepHeight. / [RU] Перевод комментария «step up»: вектор вверх на maxStepHeight.
				stepUp = invGravityDir * maxStepHeight;
				// [EN] Trace upward step; stop event returns true. / [RU] Трассировать шаг вверх; событие остановки -> true.
				if ( PathTrace( ent, aas, curStart, curStart + stepUp, stopEvent, trace, path ) ) {
					// [EN] Stop event during step up. / [RU] Событие остановки при шаге вверх.
					return true;
				}
				// [EN] Shorten stepUp to actual free upward fraction. / [RU] Укоротить stepUp на фактическую долю свободного подъёма.
				stepUp *= trace.fraction;
				// [EN] Move start up to stepped-up end position. / [RU] Поднять старт в достигнутую позицию.
				curStart = trace.endPos;
			}

			// [EN] Debug movement enabled? / [RU] Отладка движения включена?
			if ( ai_debugMove.GetBool() ) {
				// [EN] Draw red line from before slide to current position. / [RU] Нарисовать красную линию от начала до текущей позиции.
				gameRenderWorld->DebugLine( colorRed, lineStart, curStart );
			}

			// [EN] Free movement completed (trace fraction 1)? / [RU] Свободное движение завершено (fraction 1)?
			if ( trace.fraction >= 1.0f ) {
				// [EN] No surface hit: stop sliding loop. / [RU] Поверхность не задета: прекратить скольжение.
				break;
			}

			// [EN] Slide remaining frame delta along hit plane with OVERCLIP. / [RU] Скользить остатком delta по плоскости удара с OVERCLIP.
			delta.ProjectOntoPlane( trace.normal, OVERCLIP );
			// [EN] Slide current velocity along hit plane. / [RU] Скользить текущей скоростью по плоскости удара.
			curVelocity.ProjectOntoPlane( trace.normal, OVERCLIP );

			// [EN] Blocked report requested? / [RU] Нужно сообщить о блокировке?
			if ( stopEvent & SE_BLOCKED ) {
				// if going backwards
				// [EN] Existing comment "if going backwards" translated: horizontal velocity reversed relative to original movement. / [RU] Перевод комментария «if going backwards»: горизонтальная скорость развернулась относительно исходной.
				if ( (curVelocity - gravityDir * curVelocity * gravityDir ) *
						// [EN] Continuation: dot of horizontal curVelocity and original velocity < 0. / [RU] Продолжение: скалярное произведение горизонтальных curVelocity и velocity < 0.
						(velocity - gravityDir * velocity * gravityDir) < 0.0f ) {
					// [EN] Movement went backwards: report blocked at curStart. / [RU] Движение пошло назад: сообщить блокировку в curStart.
					path.endPos = curStart;
					// [EN] End event SE_BLOCKED. / [RU] Событие SE_BLOCKED.
					path.endEvent = SE_BLOCKED;

					// [EN] Stop event triggered. / [RU] Событие остановки сработало.
					return true;
				}
			}
		}

		// [EN] Exhausted all surface slides this frame? / [RU] Исчерпаны все скольжения кадра?
		if ( j >= MAX_FRAME_SLIDE ) {
			// [EN] Blocked report requested? / [RU] Нужно сообщить о блокировке?
			if ( stopEvent & SE_BLOCKED ) {
				// [EN] Report blocked position. / [RU] Сообщить позицию блокировки.
				path.endPos = curStart;
				// [EN] End event SE_BLOCKED. / [RU] Событие SE_BLOCKED.
				path.endEvent = SE_BLOCKED;
				// [EN] Stop event triggered. / [RU] Событие остановки сработало.
				return true;
			}
		}

		// add gravity
		// [EN] Existing comment "add gravity" translated: integrate gravity velocity over frameTime seconds. / [RU] Перевод комментария «add gravity»: интегрировать скорость гравитации за frameTime секунд.
		curVelocity += gravity * frameTime * 0.001f;
	}

	// [EN] Prediction completed full totalTime. / [RU] Прогноз завершил всё время totalTime.
	path.endTime = totalTime;
	// [EN] Output final simulated velocity. / [RU] Выдать итоговую скорость симуляции.
	path.endVelocity = curVelocity;
	// [EN] Output final simulated position. / [RU] Выдать итоговую позицию.
	path.endPos = curStart;
	// [EN] No stop event. / [RU] События остановки нет.
	path.endEvent = 0;

	// [EN] No stop event triggered during prediction. / [RU] Во время прогноза событий остановки не было.
	return false;
}


/*
===============================================================================

	Trajectory Prediction

	Finds the best collision free trajectory for a clip model based on an
	initial position, target position and speed.

===============================================================================
*/

/*
=============================================================================
[EN] Existing section comment translated: Trajectory Prediction. Finds the
     best collision-free trajectory for a clip model based on initial
     position, target position and speed (used for AI projectile aiming).
[RU] Перевод комментария раздела: предсказание траектории. Находит лучшую
     траекторию без столкновений для клип-модели по начальной позиции, цели и
     скорости (используется для прицеливания снарядов ИИ).
=============================================================================
*/
/*
=====================
Ballistics

  get the ideal aim pitch angle in order to hit the target
  also get the time it takes for the projectile to arrive at the target
=====================
*/
/*
================
[EN] ballistics_s / ballistics_t: ballistic solution for a projectile: angle
     is launch pitch in degrees normalized to [-180,180] (existing inline
     comment translated), time is flight duration in seconds to reach target
     (existing inline comment translated). Ballistics fills up to two solutions
     (low/high arc).
[RU] ballistics_s / ballistics_t: баллистическое решение для снаряда: angle —
     угол запуска в градусах в диапазоне [-180,180] (перевод встроенного
     комментария), time — время полёта в секундах до цели (перевод встроенного
     комментария). Ballistics даёт до двух решений (низкая/высокая дуга).
================
*/
typedef struct ballistics_s {
	// [EN] Existing inline comment "angle in degrees in the range [-180, 180]" translated: launch angle. / [RU] Перевод встроенного комментария «angle in degrees in the range [-180, 180]»: угол запуска.
	float				angle;		// angle in degrees in the range [-180, 180]
	// [EN] Existing inline comment "time it takes before the projectile arrives" translated: flight time seconds. / [RU] Перевод встроенного комментария «time it takes before the projectile arrives»: время полёта в секундах.
	float				time;		// time it takes before the projectile arrives
} ballistics_t;

/*
================
[EN] Ballistics: computes ideal launch pitch angle(s) and flight times to hit
     target end from start with projectile speed under gravity (z component).
     Existing banner above translated: "get the ideal aim pitch angle in order
     to hit the target; also get the time it takes for the projectile to arrive
     at the target." Defines horizontal distance x = |end.xy-start.xy| and
     height y = end.z-start.z; derives quadratic coefficients a=4y^2+4x^2,
     b=-4*speed^2-4*y*gravity, c=gravity^2 for projectile equation; discriminant
     d=b^2-4ac; if d<=0 or a==0 returns 0 solutions. Solves roots p[0/1]=
     (-b±sqrt(d))/(2a); for each positive root p: d=sqrt(p); launch angle =
     atan2(0.5*(2*y*p-gravity)/d, d*x); flight time = x/(cos(angle)*speed);
     normalize angle RAD2DEG via AngleNormalize180; count solutions n (0..2).
     Returns n. Used by PredictTrajectory for AI weapon aiming.
[RU] Ballistics: вычисляет идеальный угол(ы) запуска и время полёта до цели end
     из start со скоростью снаряда и гравитацией (z-компонента). Перевод баннера
     выше: «получить идеальный угол прицела для попадания в цель и время полёта
     снаряда до цели». Горизонтальная дистанция x=|end.xy-start.xy|, высота
     y=end.z-start.z; коэффициенты уравнения a=4y^2+4x^2,
     b=-4*speed^2-4*y*gravity, c=gravity^2; дискриминант d=b^2-4ac; при d<=0
     или a==0 — 0 решений. Корни p[0/1]=(-b±sqrt(d))/(2a); для каждого
     положительного p: d=sqrt(p); угол=atan2(0.5*(2*y*p-gravity)/d, d*x);
     время=x/(cos(угол)*speed); угол нормируется RAD2DEG через AngleNormalize180;
     счётчик решений n (0..2). Возвращает n. Для прицеливания оружия ИИ.
@param start [EN] Projectile start world position / [RU] Стартовая позиция снаряда
@param end [EN] Target world position / [RU] Целевая позиция
@param speed [EN] Projectile speed / [RU] Скорость снаряда
@param gravity [EN] Gravity z component / [RU] Z-компонента гравитации
@param bal [EN] Output array (up to 2 solutions) / [RU] Выходной массив (до 2 решений)
@return [EN] Number of solutions (0..2) / [RU] Число решений (0..2)
================
*/
static int Ballistics( const idVec3 &start, const idVec3 &end, float speed, float gravity, ballistics_t bal[2] ) {
	// [EN] Local ints: solution count and root loop. / [RU] Локальные int: число решений и цикл корней.
	int n, i;
	// [EN] Local floats: horizontal distance x, height y, quadratic a/b/c, discriminant sqrt, inverse a, roots p[2]. / [RU] Локальные float: дистанция x, высота y, коэффициенты a/b/c, sqrt дискриминанта, 1/a, корни p[2].
	float x, y, a, b, c, d, sqrtd, inva, p[2];

	// [EN] Horizontal 2D distance from start to end. / [RU] Горизонтальная 2D-дистанция от start до end.
	x = ( end.ToVec2() - start.ToVec2() ).Length();
	// [EN] Vertical difference end.z - start.z. / [RU] Вертикальная разница end.z - start.z.
	y = end[2] - start[2];

	// [EN] Quadratic coefficient a. / [RU] Коэффициент a.
	a = 4.0f * y * y + 4.0f * x * x;
	// [EN] Quadratic coefficient b. / [RU] Коэффициент b.
	b = -4.0f * speed * speed - 4.0f * y * gravity;
	// [EN] Quadratic coefficient c. / [RU] Коэффициент c.
	c = gravity * gravity;

	// [EN] Discriminant b^2 - 4ac. / [RU] Дискриминант b^2 - 4ac.
	d = b * b - 4.0f * a * c;
	// [EN] No real roots or degenerate equation? / [RU] Нет действительных корней или вырожденное уравнение?
	if ( d <= 0.0f || a == 0.0f ) {
		// [EN] No ballistic solution. / [RU] Баллистических решений нет.
		return 0;
	}
	// [EN] Square root of discriminant. / [RU] Корень дискриминанта.
	sqrtd = idMath::Sqrt( d );
	// [EN] Inverse of 2a (0.5/a). / [RU] Обратное 2a (0.5/a).
	inva = 0.5f / a;
	// [EN] First root p[0] with +sqrt(d). / [RU] Первый корень p[0] с +sqrt(d).
	p[0] = ( - b + sqrtd ) * inva;
	// [EN] Second root p[1] with -sqrt(d). / [RU] Второй корень p[1] с -sqrt(d).
	p[1] = ( - b - sqrtd ) * inva;
	// [EN] Zero valid solutions collected. / [RU] Ноль собранных решений.
	n = 0;
	// [EN] Test both quadratic roots. / [RU] Проверить оба корня.
	for ( i = 0; i < 2; i++ ) {
		// [EN] Non-positive root invalid? / [RU] Неположительный корень невалиден?
		if ( p[i] <= 0.0f ) {
			// [EN] Skip invalid root. / [RU] Пропустить невалидный корень.
			continue;
		}
		// [EN] Square root of positive root p. / [RU] Корень положительного p.
		d = idMath::Sqrt( p[i] );
		// [EN] Launch angle radians from atan2 vertical/horizontal terms. / [RU] Угол запуска в радианах через atan2.
		bal[n].angle = atan2( 0.5f * ( 2.0f * y * p[i] - gravity ) / d, d * x );
		// [EN] Flight time = horizontal distance / (cos(angle)*speed). / [RU] Время полёта = x / (cos(угол)*speed).
		bal[n].time = x / ( cos( bal[n].angle ) * speed );
		// [EN] Convert angle to degrees normalized to [-180,180]. / [RU] Перевести угол в градусы и нормировать [-180,180].
		bal[n].angle = idMath::AngleNormalize180( RAD2DEG( bal[n].angle ) );
		// [EN] Count valid solution. / [RU] Учесть валидное решение.
		n++;
	}

	// [EN] Return number of ballistic solutions. / [RU] Вернуть число баллистических решений.
	return n;
}

/*
=====================
HeightForTrajectory

Returns the maximum hieght of a given trajectory
=====================
*/
/*
================
[EN] HeightForTrajectory: computes maximum Z height of a trajectory starting
     at start.z with vertical velocity zVel and gravity. Time to apex t=zVel/
     gravity; maxHeight = start.z - 0.5*gravity*t*t (with negative gravity this
     adds zVel²/(2|g|)). Existing banner typo "hieght" translated in meaning.
     Returns maxHeight. Helper for trajectory height checks.
[RU] HeightForTrajectory: вычисляет максимальную высоту Z траектории из start.z
     с вертикальной скоростью zVel и гравитацией. Время до вершины t=zVel/
     gravity; maxHeight = start.z - 0.5*gravity*t*t (при отрицательной
     гравитации прибавляет zVel²/(2|g|)). Возвращает maxHeight. Помощник проверки
     высоты траектории.
@param start [EN] Start position / [RU] Стартовая позиция
@param zVel [EN] Initial vertical velocity / [RU] Начальная вертикальная скорость
@param gravity [EN] Gravity z component / [RU] Z-компонента гравитации
@return [EN] Maximum trajectory Z / [RU] Максимальная высота Z траектории
================
*/
static float HeightForTrajectory( const idVec3 &start, float zVel, float gravity ) {
	// [EN] Local floats: maximum height and time to apex. / [RU] Локальные float: максимальная высота и время до вершины.
	float maxHeight, t;

	// [EN] Time to reach apex zVel/gravity. / [RU] Время до вершины zVel/gravity.
	t = zVel / gravity;
	// maximum height of projectile
	// [EN] Existing comment "maximum height of projectile" translated: integrate start.z - 0.5*gravity*t^2. / [RU] Перевод комментария «maximum height of projectile»: вычислить start.z - 0.5*gravity*t^2.
	maxHeight = start.z - 0.5f * gravity * ( t * t );

	// [EN] Return computed maximum height. / [RU] Вернуть вычисленную максимальную высоту.
	return maxHeight;
}

/*
=====================
idAI::TestTrajectory
=====================
*/
/*
================
[EN] idAI::TestTrajectory: tests whether a ballistic arc from start to end is
     collision-free and stays below max_height. Computes apex maxHeight from
     zVel/gravity (t=zVel/gravity; maxHeight=start.z-0.5*gravity*t*t) and time
     t to fall from apex to end height: sqrt((maxHeight-end.z)/(0.5*-gravity)).
     Builds piecewise-linear parabola points: points[0]=start. If t<time (apex
     occurs before end): numSegments=4 with points[1] midway in time between
     start and apex ((time-t)/2), points[2] apex at time-t, points[3] midway
     between apex and end (time - t/2), using horizontal interpolation start->
     end * (t2/time) and z=start.z+t2*zVel+0.5*gravity*t2². Else numSegments=2
     with points[1] halfway time*0.5. points[numSegments]=end. If drawtime,
     debug red lines between points. Reject (false) if any points[i].z (i<
     numSegments) exceeds max_height. Then result=true; for each segment traces
     clip translation with gameLocal.clip.Translation(points[i],points[i+1],
     clip, mat3_identity, clipmask, ignore); on first hit (fraction<1) result
     = (gameLocal.GetTraceEntity(trace)==targetEntity) and break. Debug bounds
     at trace.endpos green if result else yellow when drawtime (clip bounds
     expanded 1 or point box). Returns result. Checks if AI projectile arc hits
     target without world obstruction.
[RU] idAI::TestTrajectory: проверяет, свободна ли баллистическая дуга от start
     до end от столкновений и не выше ли max_height. Считает apex maxHeight из
     zVel/gravity (t=zVel/gravity; maxHeight=start.z-0.5*gravity*t*t) и время t
     падения с вершины до высоты end: sqrt((maxHeight-end.z)/(0.5*-gravity)).
     Строит кусочно-линейную параболу: points[0]=start. При t<time (вершина до
     конца): numSegments=4, points[1] посередине по времени start->вершина
     ((time-t)/2), points[2] вершина на time-t, points[3] посередине
     вершина->end (time-t/2), горизонтальная интерполяция start->end*(t2/time),
     z=start.z+t2*zVel+0.5*gravity*t2². Иначе numSegments=2, points[1] на
     половине time*0.5. points[numSegments]=end. При drawtime — красные
     отладочные линии. Отклонить (false), если points[i].z (i<numSegments) выше
     max_height. Затем result=true; для каждого сегмента трассировка
     gameLocal.clip.Translation(... clip, mat3_identity, clipmask, ignore); при
     первом попадании (fraction<1) result=(GetTraceEntity(trace)==targetEntity)
     и break. При drawtime — отладочные bounds в trace.endpos зелёные при
     result, жёлтые иначе. Возвращает result. Проверяет, попадёт ли снаряд ИИ
     в цель без препятствий.
@param start [EN] Arc start / [RU] Начало дуги
@param end [EN] Target point / [RU] Целевая точка
@param zVel [EN] Initial vertical velocity / [RU] Начальная вертикальная скорость
@param gravity [EN] Gravity z component / [RU] Z-компонента гравитации
@param time [EN] Total flight time seconds / [RU] Полное время полёта, с
@param max_height [EN] Max allowed absolute Z / [RU] Максимально допустимый Z
@param clip [EN] Projectile clip model (may be NULL) / [RU] Клип-модель снаряда (может быть NULL)
@param clipmask [EN] Collision mask / [RU] Маска столкновений
@param ignore [EN] Entity ignored by trace / [RU] Игнорируемая сущность
@param targetEntity [EN] Expected hit target entity / [RU] Ожидаемая цель
@param drawtime [EN] Debug draw duration ms (0 = off) / [RU] Длительность отладки мс (0 = выкл)
@return [EN] true if arc reaches target without obstruction and under max height / [RU] true, если дуга доходит до цели без препятствий и ниже лимита
================
*/
bool idAI::TestTrajectory( const idVec3 &start, const idVec3 &end, float zVel, float gravity, float time, float max_height, const idClipModel *clip, int clipmask, const idEntity *ignore, const idEntity *targetEntity, int drawtime ) {
	// [EN] Local ints: segment loop index and segment count. / [RU] Локальные int: индекс сегментов и их число.
	int i, numSegments;
	// [EN] Local floats: computed apex height and times. / [RU] Локальные float: высота вершины и времена.
	float maxHeight, t, t2;
	// [EN] Local array: polyline points approximating parabola (up to 5). / [RU] Локальный массив: точки ломаной параболы (до 5).
	idVec3 points[5];
	// [EN] Local trace result for each segment. / [RU] Локальный результат трассировки сегмента.
	trace_t trace;
	// [EN] Local bool: final collision-free-to-target result. / [RU] Локальный bool: итог попадания в цель.
	bool result;

	// [EN] Time to apex = zVel/gravity. / [RU] Время до вершины = zVel/gravity.
	t = zVel / gravity;
	// maximum height of projectile
	// [EN] Existing comment "maximum height of projectile" translated: apex Z. / [RU] Перевод комментария «maximum height of projectile»: Z вершины.
	maxHeight = start.z - 0.5f * gravity * ( t * t );
	// time it takes to fall from the top to the end height
	// [EN] Existing comment above translated: time to fall from apex to end height. / [RU] Перевод комментария выше: время падения с вершины до высоты end.
	t = idMath::Sqrt( ( maxHeight - end.z ) / ( 0.5f * -gravity ) );

	// start of parabolic
	// [EN] Existing comment "start of parabolic" translated: first point is start. / [RU] Перевод комментария «start of parabolic»: первая точка = start.
	points[0] = start;

	// [EN] Apex reached before end of flight? / [RU] Вершина достигается до конца полёта?
	if ( t < time ) {
		// [EN] Use 4 segments including apex. / [RU] Использовать 4 сегмента с вершиной.
		numSegments = 4;
		// point in the middle between top and start
		// [EN] Existing comment above translated: half of rise time between start and apex. / [RU] Перевод комментария выше: половина времени подъёма от start до вершины.
		t2 = ( time - t ) * 0.5f;
		// [EN] Interpolate XY of midpoint start->apex. / [RU] Интерполировать XY середины start->вершина.
		points[1].ToVec2() = start.ToVec2() + (end.ToVec2() - start.ToVec2()) * ( t2 / time );
		// [EN] Z of midpoint start->apex via projectile formula. / [RU] Z середины start->вершина по формуле снаряда.
		points[1].z = start.z + t2 * zVel + 0.5f * gravity * t2 * t2;
		// top of parabolic
		// [EN] Existing comment "top of parabolic" translated: time to apex (time-t). / [RU] Перевод комментария «top of parabolic»: время до вершины (time-t).
		t2 = time - t;
		// [EN] XY of parabola apex. / [RU] XY вершины параболы.
		points[2].ToVec2() = start.ToVec2() + (end.ToVec2() - start.ToVec2()) * ( t2 / time );
		// [EN] Z of parabola apex. / [RU] Z вершины параболы.
		points[2].z = start.z + t2 * zVel + 0.5f * gravity * t2 * t2;
		// point in the middel between top and end
		// [EN] Existing comment "point in the middel between top and end" translated: time halfway from apex to end. / [RU] Перевод комментария «point in the middel between top and end»: время середины вершина->end.
		t2 = time - t * 0.5f;
		// [EN] XY of midpoint apex->end. / [RU] XY середины вершина->end.
		points[3].ToVec2() = start.ToVec2() + (end.ToVec2() - start.ToVec2()) * ( t2 / time );
		// [EN] Z of midpoint apex->end. / [RU] Z середины вершина->end.
		points[3].z = start.z + t2 * zVel + 0.5f * gravity * t2 * t2;
	// [EN] Apex at/after end flight time (shorter arc). / [RU] Вершина в/после конца полёта (короткая дуга).
	} else {
		// [EN] Only 2 segments (start->mid->end). / [RU] Только 2 сегмента (start->середина->end).
		numSegments = 2;
		// point halfway through
		// [EN] Existing comment "point halfway through" translated: half flight time. / [RU] Перевод комментария «point halfway through»: половина времени полёта.
		t2 = time * 0.5f;
		// [EN] XY halfway start->end. / [RU] XY половины start->end.
		points[1].ToVec2() = start.ToVec2() + ( end.ToVec2() - start.ToVec2() ) * 0.5f;
		// [EN] Z at half flight time. / [RU] Z на половине времени полёта.
		points[1].z = start.z + t2 * zVel + 0.5f * gravity * t2 * t2;
	}

	// end of parabolic
	// [EN] Existing comment "end of parabolic" translated: final point is target end. / [RU] Перевод комментария «end of parabolic»: последняя точка = цель end.
	points[numSegments] = end;

	// [EN] Debug drawing requested? / [RU] Запрошена отладочная отрисовка?
	if ( drawtime ) {
		// [EN] Loop over polyline segments. / [RU] Цикл по сегментам ломаной.
		for ( i = 0; i < numSegments; i++ ) {
			// [EN] Draw red debug line for parabola segment. / [RU] Нарисовать красную отладочную линию сегмента параболы.
			gameRenderWorld->DebugLine( colorRed, points[i], points[i+1], drawtime );
		}
	}

	// make sure projectile doesn't go higher than we want it to go
	// [EN] Existing comment above translated: ensure projectile arc does not exceed max_height. / [RU] Перевод комментария выше: убедиться, что дуга не выше max_height.
	for ( i = 0; i < numSegments; i++ ) {
		// [EN] Point higher than allowed absolute Z? / [RU] Точка выше допустимого Z?
		if ( points[i].z > max_height ) {
			// goes higher than we want to allow
			// [EN] Existing comment "goes higher than we want to allow" translated: reject trajectory. / [RU] Перевод комментария «goes higher than we want to allow»: отклонить траекторию.
			return false;
		}
	}

	// [EN] Assume trajectory clears unless blocked by wrong entity. / [RU] Предположить, что траектория свободна, пока не удар в не-цель.
	result = true;
	// [EN] Trace each polyline segment against clip mask/entities. / [RU] Трассировать каждый сегмент ломаной по маске/сущностям.
	for ( i = 0; i < numSegments; i++ ) {
		// [EN] Clip translation along segment i with identity axes. / [RU] Clip Translation вдоль сегмента i с единичными осями.
		gameLocal.clip.Translation( trace, points[i], points[i+1], clip, mat3_identity, clipmask, ignore );
		// [EN] Segment hit something before end? / [RU] Сегмент во что-то попал до конца?
		if ( trace.fraction < 1.0f ) {
			// [EN] Hit entity is expected target? / [RU] Задетая сущность — ожидаемая цель?
			if ( gameLocal.GetTraceEntity( trace ) == targetEntity ) {
				// [EN] Target hit: trajectory successful. / [RU] Цель задета: траектория успешна.
				result = true;
			// [EN] Hit something else. / [RU] Задета другая сущность.
			} else {
				// [EN] Obstruction: trajectory fails. / [RU] Препятствие: траектория неудачна.
				result = false;
			}
			// [EN] First hit decides; stop segment checks. / [RU] Первое попадание решает; прекратить проверку сегментов.
			break;
		}
	}

	// [EN] Debug draw impact bounds? / [RU] Отладочно нарисовать bounds попадания?
	if ( drawtime ) {
		// [EN] Clip model provided? / [RU] Клип-модель передана?
		if ( clip ) {
			// [EN] Draw expanded clip bounds at trace endpos green/yellow by result. / [RU] Нарисовать расширенные bounds клипа в trace.endpos зелёным/жёлтым по result.
			gameRenderWorld->DebugBounds( result ? colorGreen : colorYellow, clip->GetBounds().Expand( 1.0f ), trace.endpos, drawtime );
		// [EN] No clip model: draw small point bounds. / [RU] Без клипа: нарисовать малый бокс точки.
		} else {
			// [EN] Local bounds around trace end point. / [RU] Локальные границы вокруг конечной точки.
			idBounds bnds( trace.endpos );
			// [EN] Expand debug point bounds by 1 unit. / [RU] Расширить отладочные bounds на 1 единицу.
			bnds.ExpandSelf( 1.0f );
			// [EN] Draw point debug bounds color-coded by result. / [RU] Нарисовать отладочные bounds точки цветом по result.
			gameRenderWorld->DebugBounds( result ? colorGreen : colorYellow, bnds, vec3_zero, drawtime );
		}
	}

	// [EN] Return whether arc reaches target collision-free. / [RU] Вернуть, доходит ли дуга до цели без препятствий.
	return result;
}

/*
=====================
idAI::PredictTrajectory

  returns true if there is a collision free trajectory for the clip model
  aimDir is set to the ideal aim direction in order to hit the target
=====================
*/
/*
================
[EN] idAI::PredictTrajectory: finds a collision-free launch direction for a
     projectile clip moving at projectileSpeed under projGravity from firePos
     to target. Existing comment above translated: "returns true if there is a
     collision free trajectory for the clip model; aimDir is set to the ideal
     aim direction in order to hit the target." Asserts targetEntity non-null.
     If targetEntity abs bounds intersect clip bounds translated to firePos
     (projectile starts inside target): aimDir=normalize(target-firePos),
     return true. If projectileSpeed<=0 or projGravity==vec3_origin (straight
     shot): aimDir=normalize(target-firePos); clip translation firePos->target
     with mask/ignore; debug line/bounds if drawtime; return true if trace
     fraction>=1 or traced entity is targetEntity. Else n=Ballistics(firePos,
     target,speed,projGravity.z,ballistics[2]); if n==0: aimDir direct
     normalized, return false. If n==2 and second angle smaller than first,
     swap both angles and times so first is smallest (flatter shot). For each
     solution i<n: pitch=DEG2RAD(angle); compute sin/cos; dir[i]=horizontal
     target-firePos scaled by cos and normalized (InvSqrt), z=sin; zVel=speed*
     dir[i].z. If ai_debugTrajectory: simulate 99 steps of flight (t=time/100,
     velocity=dir*speed, pos+=velocity*t, velocity+=projGravity*t, cyan debug
     lines). Call TestTrajectory(firePos,target,zVel,projGravity.z,time,
     firePos.z+max_height,clip,clipmask,ignore,targetEntity,drawtime); if true
     set aimDir=dir[i] and return true. If none work set aimDir=dir[0] and
     return false. Core of AI hitscan/projectile aiming at player/enemies.
[RU] idAI::PredictTrajectory: ищет свободное от столкновений направление
     запуска снаряда со скоростью projectileSpeed и гравитацией projGravity из
     firePos в target. Перевод комментария выше: «возвращает true при свободной
     траектории; aimDir становится идеальным направлением для попадания».
     Проверяет targetEntity != NULL. Если abs bounds цели пересекают bounds
     клипа, сдвинутые в firePos (снаряд стартует внутри цели):
     aimDir=normalize(target-firePos), true. Если speed<=0 или projGravity==0
     (прямой выстрел): aimDir=normalize(target-firePos); Translation firePos->
     target с маской/ignore; отладка при drawtime; true если fraction>=1 или
     задета targetEntity. Иначе n=Ballistics(firePos,target,speed,
     projGravity.z,ballistics[2]); при n==0: aimDir прямо к цели, false. При
     n==2 и втором угле меньше первого — поменять углы и времена местами, чтобы
     первый был меньше (более пологая траектория). Для каждого решения i<n:
     pitch=DEG2RAD(angle); SinCos; dir[i]=горизонтальный target-firePos,
     нормированный (InvSqrt) и *cos, z=sin; zVel=speed*dir[i].z. При
     ai_debugTrajectory: симуляция 99 шагов (t=time/100, velocity=dir*speed,
     pos+=velocity*t, velocity+=projGravity*t, голубые линии). Вызов
     TestTrajectory(firePos,target,zVel,projGravity.z,time,firePos.z+max_height,
     clip,clipmask,ignore,targetEntity,drawtime); при true aimDir=dir[i] и true.
     Если ни одно не подошло — aimDir=dir[0] и false. Основа прицеливания ИИ.
@param firePos [EN] Projectile spawn position / [RU] Позиция выстрела
@param target [EN] Target point / [RU] Цель
@param projectileSpeed [EN] Speed units/s (<=0 = straight) / [RU] Скорость ед/с (<=0 = прямо)
@param projGravity [EN] Projectile gravity vector (zero = straight) / [RU] Гравитация снаряда (ноль = прямо)
@param clip [EN] Projectile clip model / [RU] Клип-модель снаряда
@param clipmask [EN] Collision mask / [RU] Маска столкновений
@param max_height [EN] Max arc height above firePos / [RU] Макс. высота дуги над firePos
@param ignore [EN] Entity ignored by trace / [RU] Игнорируемая сущность
@param targetEntity [EN] Target entity to hit / [RU] Целевая сущность
@param drawtime [EN] Debug draw duration ms / [RU] Длительность отладки мс
@param aimDir [EN] Output ideal aim direction / [RU] Выходное идеальное направление
@return [EN] true if collision-free trajectory to target exists / [RU] true, если свободная траектория до цели есть
================
*/
bool idAI::PredictTrajectory( const idVec3 &firePos, const idVec3 &target, float projectileSpeed, const idVec3 &projGravity, const idClipModel *clip, int clipmask, float max_height, const idEntity *ignore, const idEntity *targetEntity, int drawtime, idVec3 &aimDir ) {
	// [EN] Local ints: solution count and loops. / [RU] Локальные int: число решений и циклы.
	int n, i, j;
	// [EN] Local floats: vertical velocity, angle swap temp, time, pitch, sin/cos. / [RU] Локальные float: верт. скорость, временный угол, время, pitch, sin/cos.
	float zVel, a, t, pitch, s, c;
	// [EN] Local clip trace result (straight-shot mode). / [RU] Локальный результат трассировки (прямой выстрел).
	trace_t trace;
	// [EN] Local array: up to two ballistic solutions. / [RU] Локальный массив: до двух баллистических решений.
	ballistics_t ballistics[2];
	// [EN] Local array: unit aim direction for each solution. / [RU] Локальный массив: единичное направление для каждого решения.
	idVec3 dir[2];
	// [EN] Local vector: debug trajectory velocity. / [RU] Локальный вектор: скорость отладочной траектории.
	idVec3 velocity;
	// [EN] Local vectors: debug trajectory positions. / [RU] Локальные векторы: позиции отладочной траектории.
	idVec3 lastPos, pos;

	// [EN] A target entity is required for collision check. / [RU] Целевая сущность обязательна для проверки.
	assert( targetEntity );

	// check if the projectile starts inside the target
	// [EN] Existing comment above translated: projectile starts already inside target bounds? / [RU] Перевод комментария выше: снаряд стартует уже внутри bounds цели?
	if ( targetEntity->GetPhysics()->GetAbsBounds().IntersectsBounds( clip->GetBounds().Translate( firePos ) ) ) {
		// [EN] Aim directly at target. / [RU] Прицелиться прямо в цель.
		aimDir = target - firePos;
		// [EN] Normalize aim direction. / [RU] Нормализовать направление.
		aimDir.Normalize();
		// [EN] Starting inside target counts as hit. / [RU] Старт внутри цели считается попаданием.
		return true;
	}

	// if no velocity or the projectile is not affected by gravity
	// [EN] Existing comment above translated: no speed or zero gravity = straight-line shot. / [RU] Перевод комментария выше: нет скорости или нулевая гравитация = прямой выстрел.
	if ( projectileSpeed <= 0.0f || projGravity == vec3_origin ) {

		// [EN] Aim directly at target. / [RU] Прицелиться прямо в цель.
		aimDir = target - firePos;
		// [EN] Normalize aim direction. / [RU] Нормализовать направление.
		aimDir.Normalize();

		// [EN] Trace straight line from firePos to target with clip/mask/ignore. / [RU] Трассировать прямую firePos->target с clip/маской/ignore.
		gameLocal.clip.Translation( trace, firePos, target, clip, mat3_identity, clipmask, ignore );

		// [EN] Debug draw requested? / [RU] Запрошена отладочная отрисовка?
		if ( drawtime ) {
			// [EN] Draw red debug line firePos->target. / [RU] Нарисовать красную линию firePos->target.
			gameRenderWorld->DebugLine( colorRed, firePos, target, drawtime );
			// [EN] Local bounds around trace end point for debug. / [RU] Локальные bounds вокруг конца трассировки.
			idBounds bnds( trace.endpos );
			// [EN] Expand debug bounds by 1 unit. / [RU] Расширить bounds на 1 единицу.
			bnds.ExpandSelf( 1.0f );
			// [EN] Draw debug bounds green if clear or hit target, yellow otherwise. / [RU] Нарисовать bounds зелёным при свободном пути/цели, жёлтым иначе.
			gameRenderWorld->DebugBounds( ( trace.fraction >= 1.0f || ( gameLocal.GetTraceEntity( trace ) == targetEntity ) ) ? colorGreen : colorYellow, bnds, vec3_zero, drawtime );
		}

		// [EN] Straight shot succeeds if path clear or first hit is target. / [RU] Прямой выстрел успешен, если путь свободен или первая цель — targetEntity.
		return ( trace.fraction >= 1.0f || ( gameLocal.GetTraceEntity( trace ) == targetEntity ) );
	}

	// [EN] Compute ballistic angle/time solutions for gravity z component. / [RU] Вычислить баллистические решения по z-гравитации.
	n = Ballistics( firePos, target, projectileSpeed, projGravity[2], ballistics );
	// [EN] No ballistic solutions? / [RU] Баллистических решений нет?
	if ( n == 0 ) {
		// there is no valid trajectory
		// [EN] Existing comment "there is no valid trajectory" translated: fallback aim directly at target. / [RU] Перевод комментария «there is no valid trajectory»: запасной прицел прямо в цель.
		aimDir = target - firePos;
		// [EN] Normalize fallback direction. / [RU] Нормализовать запасное направление.
		aimDir.Normalize();
		// [EN] Trajectory impossible. / [RU] Траектория невозможна.
		return false;
	}

	// make sure the first angle is the smallest
	// [EN] Existing comment above translated: if two solutions, sort so first angle is smaller (flatter). / [RU] Перевод комментария выше: при двух решениях первый угол должен быть меньше (положе).
	if ( n == 2 ) {
		// [EN] Second angle smaller than first? / [RU] Второй угол меньше первого?
		if ( ballistics[1].angle < ballistics[0].angle ) {
			// [EN] Swap angles using temp a. / [RU] Поменять углы через временную a.
			a = ballistics[0].angle; ballistics[0].angle = ballistics[1].angle; ballistics[1].angle = a;
			// [EN] Swap corresponding flight times using temp t. / [RU] Поменять соответствующие времена полёта через t.
			t = ballistics[0].time; ballistics[0].time = ballistics[1].time; ballistics[1].time = t;
		}
	}

	// test if there is a collision free trajectory
	// [EN] Existing comment "test if there is a collision free trajectory" translated: try each solution. / [RU] Перевод комментария «test if there is a collision free trajectory»: проверить каждое решение.
	for ( i = 0; i < n; i++ ) {
		// [EN] Launch pitch radians from solution angle degrees. / [RU] Угол запуска в радианах из градусов решения.
		pitch = DEG2RAD( ballistics[i].angle );
		// [EN] Compute sin/cos of pitch into s/c. / [RU] Вычислить sin/cos угла в s/c.
		idMath::SinCos( pitch, s, c );
		// [EN] Vector target - firePos. / [RU] Вектор target - firePos.
		dir[i] = target - firePos;
		// [EN] Zero Z to build horizontal component. / [RU] Обнулить Z для горизонтальной компоненты.
		dir[i].z = 0.0f;
		// [EN] Scale horizontal direction by cos(pitch) and normalize via InvSqrt. / [RU] Масштабировать горизонталь на cos(pitch) и нормировать через InvSqrt.
		dir[i] *= c * idMath::InvSqrt( dir[i].LengthSqr() );
		// [EN] Set vertical component to sin(pitch). / [RU] Задать вертикальную компоненту sin(pitch).
		dir[i].z = s;

		// [EN] Vertical launch velocity = speed * dir.z. / [RU] Вертикальная скорость запуска = speed*dir.z.
		zVel = projectileSpeed * dir[i].z;

		// [EN] Debug trajectory drawing cvar enabled? / [RU] Включена отладочная отрисовка траектории?
		if ( ai_debugTrajectory.GetBool() ) {
			// [EN] Debug simulation time step = flight time / 100. / [RU] Шаг времени отладочной симуляции = время/100.
			t = ballistics[i].time / 100.0f;
			// [EN] Initial debug velocity = direction * speed. / [RU] Начальная скорость отладки = direction*speed.
			velocity = dir[i] * projectileSpeed;
			// [EN] Last debug position starts at firePos. / [RU] Прошлая позиция отладки = firePos.
			lastPos = firePos;
			// [EN] Current debug position starts at firePos. / [RU] Текущая позиция отладки = firePos.
			pos = firePos;
			// [EN] Simulate 99 debug steps. / [RU] Симулировать 99 шагов отладки.
			for ( j = 1; j < 100; j++ ) {
				// [EN] Advance debug position by velocity*t. / [RU] Продвинуть позицию на velocity*t.
				pos += velocity * t;
				// [EN] Apply gravity to debug velocity. / [RU] Применить гравитацию к скорости отладки.
				velocity += projGravity * t;
				// [EN] Draw cyan debug line segment. / [RU] Нарисовать голубой сегмент отладки.
				gameRenderWorld->DebugLine( colorCyan, lastPos, pos );
				// [EN] Update last debug position. / [RU] Обновить прошлую позицию отладки.
				lastPos = pos;
			}
		}

		// [EN] Test full arc with height limit relative to firePos.z; success if clear to target. / [RU] Проверить дугу с лимитом высоты от firePos.z; успех при пути к цели.
		if ( TestTrajectory( firePos, target, zVel, projGravity[2], ballistics[i].time, firePos.z + max_height, clip, clipmask, ignore, targetEntity, drawtime ) ) {
			// [EN] Output chosen launch direction. / [RU] Выдать выбранное направление запуска.
			aimDir = dir[i];
			// [EN] Collision-free trajectory found. / [RU] Свободная траектория найдена.
			return true;
		}
	}

	// [EN] No solution worked: output first direction as fallback. / [RU] Ни одно решение не подошло: выдать первое направление как запасное.
	aimDir = dir[0];

	// there is no collision free trajectory
	// [EN] Existing comment "there is no collision free trajectory" translated: report failure. / [RU] Перевод комментария «there is no collision free trajectory»: сообщить о неудаче.
	return false;
}
