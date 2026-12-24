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
[EN] File overview (AAS_pathing.cpp): implementation of the low-level path
     construction and wall-edge queries of idAASLocal (the Area Awareness
     System used by monsters). It does NOT compute area-to-area routes (that
     is AAS_routing.cpp); instead this file builds the next steering step of a
     route for walking and flying AI:
       - EdgeSplitPoint / FloorEdgeSplitPoint: intersect a vertical path plane
         with AAS floor edges to find where a straight line crosses from one
         area/face to another.
       - WalkPathValid: checks whether a monster can walk straight from an
         origin to a goal point across connected AAS floor areas, stepping
         over ledges/steps only within limits, and returns the furthest valid
         point/area. Used to straighten paths and avoid walls.
       - SubSampleWalkPath: binary/linear sampling of a straight segment using
         WalkPathValid to find the furthest safe point along it.
       - WalkPathToGoal: main walking path builder. Loops (max 10 iterations)
         calling RouteToGoalArea from AAS_routing, then checks whether the next
         reachability link can be straightened (WalkPathValid) or is a
         walk-off-ledge/barrier-jump/jump link; fills aasPath_t with moveGoal,
         moveAreaNum, secondaryGoal, reachability and path type.
       - FlyPathValid / SubSampleFlyPath / FlyPathToGoal: equivalent straight-
         line and route logic for flying monsters using file->Trace in AAS
         space instead of floor-walking checks.
       - GetWallEdges / SortWallEdges: collect AAS wall-boundary edges near an
         area (BFS over reachabilities within bounds) and chain them into
         continuous wall sequences. Used by dynamic obstacle avoidance to put
         invisible walls around AAS edges, keeping wide monsters from clipping
         corners.
     In the game: this is what lets monsters walk/fly toward the player or
     goals without running into walls or falling off ledges, and keeps their
     bodies from getting stuck on level geometry. It only produces navigation
     targets; actual movement/animation/physics is driven by idAI.
[RU] Обзор файла (AAS_pathing.cpp): реализация низкоуровневого построения пути
     и запросов рёбер стен idAASLocal (система AAS, используемая монстрами).
     Здесь НЕ считается маршрут между областями (это AAS_routing.cpp); файл
     строит следующий шаг управления для ходящих и летающих монстров:
       - EdgeSplitPoint / FloorEdgeSplitPoint: пересечение вертикальной
         плоскости пути с рёбрами пола AAS, чтобы найти, где прямая переходит
         из одной области/грани в другую.
       - WalkPathValid: проверяет, может ли монстр пройти по прямой от origin
         до цели через связанные области пола AAS, переступая уступы/ступени
         только в допустимых пределах, и возвращает дальнюю допустимую точку/
         область. Используется для спрямления пути и обхода стен.
       - SubSampleWalkPath: линейная выборка прямого отрезка через
         WalkPathValid для поиска дальней безопасной точки на нём.
       - WalkPathToGoal: основной построитель пешего пути. В цикле (до 10
         итераций) вызывает RouteToGoalArea из AAS_routing, затем проверяет,
         можно ли спрямить очередную связь reachability (WalkPathValid) или
         это связь схода с уступа/прыжка через барьер/прыжка; заполняет
         aasPath_t полями moveGoal, moveAreaNum, secondaryGoal, reachability и
         типом пути.
       - FlyPathValid / SubSampleFlyPath / FlyPathToGoal: аналогичная логика
         прямой и маршрута для летающих монстров через file->Trace в
         пространстве AAS вместо проверок пола.
       - GetWallEdges / SortWallEdges: собирают рёбра стен AAS около области
         (BFS по reachability в пределах bounds) и сцепляют их в непрерывные
         последовательности стен. Используется динамическим обходом препятствий
         для создания невидимых стен вдоль рёбер AAS, чтобы широкие монстры не
         задевали углы.
     В игре: именно это позволяет монстрам идти/лететь к игроку или целям, не
     врезаясь в стены и не падая с уступов, а их телам — не застревать в
     геометрии уровня. Здесь только вычисляются цели навигации; само движение/
     анимация/физика выполняются в idAI.
=============================================================================
*/
// [EN] Include the engine's precompiled header (common engine types and declarations). / [RU] Подключение предкомпилированного заголовка движка (общие типы и объявления движка).
#include "../../idlib/precompiled.h"
// [EN] Stop precompiled-header inclusion for this translation unit. / [RU] Остановка включения предкомпилированного заголовка в этом модуле.
#pragma hdrstop

// [EN] Include the concrete AAS implementation header (idAASLocal, AAS file/edge/face/area structures, path types, travel flags). / [RU] Подключение заголовка конкретной реализации AAS (idAASLocal, структуры файла AAS/рёбер/граней/областей, типы путей, travel-флаги).
#include "AAS_local.h"

// [EN] SUBSAMPLE_WALK_PATH = 1: enables walking-path subsampling (SubSampleWalkPath calls) when straight-line optimization fails or the next reach is far away. / [RU] SUBSAMPLE_WALK_PATH = 1: включает субдискретизацию пешего пути (вызовы SubSampleWalkPath), когда спрямление не удалось или следующая связь далеко.
#define SUBSAMPLE_WALK_PATH		1
// [EN] SUBSAMPLE_FLY_PATH = 0: flying-path subsampling is compiled OUT (the #if blocks around SubSampleFlyPath calls contain no code); SubSampleFlyPath itself is compiled but unused. / [RU] SUBSAMPLE_FLY_PATH = 0: субдискретизация полётного пути ОТКЛЮЧЕНА при компиляции (блоки #if вокруг вызовов SubSampleFlyPath пусты); сам SubSampleFlyPath компилируется, но не используется.
#define SUBSAMPLE_FLY_PATH		0

// [EN] maxWalkPathIterations: maximum number of RouteToGoalArea optimization steps in WalkPathToGoal (10 areas/links ahead). / [RU] maxWalkPathIterations: максимальное число шагов оптимизации RouteToGoalArea в WalkPathToGoal (10 областей/связей вперёд).
const int		maxWalkPathIterations		= 10;
// [EN] maxWalkPathDistance: 500 world units - maximum lookahead distance for straightening the walk path or accepting a far reach->start without checks. / [RU] maxWalkPathDistance: 500 мировых единиц — максимальная дистанция упреждения для спрямления пешего пути или принятия далёкой reach->start без проверок.
const float		maxWalkPathDistance			= 500.0f;
// [EN] walkPathSampleDistance: 8 units between intermediate samples in SubSampleWalkPath. / [RU] walkPathSampleDistance: 8 единиц между промежуточными выборками в SubSampleWalkPath.
const float		walkPathSampleDistance		= 8.0f;

// [EN] maxFlyPathIterations: maximum RouteToGoalArea steps in FlyPathToGoal (10). / [RU] maxFlyPathIterations: максимальное число шагов RouteToGoalArea в FlyPathToGoal (10).
const int		maxFlyPathIterations		= 10;
// [EN] maxFlyPathDistance: 500 world units - maximum flying lookahead distance. / [RU] maxFlyPathDistance: 500 мировых единиц — максимальная дистанция упреждения в полёте.
const float		maxFlyPathDistance			= 500.0f;
// [EN] flyPathSampleDistance: 8 units between samples for SubSampleFlyPath (used only if SUBSAMPLE_FLY_PATH is enabled). / [RU] flyPathSampleDistance: 8 единиц между выборками для SubSampleFlyPath (используется только при включённом SUBSAMPLE_FLY_PATH).
const float		flyPathSampleDistance		= 8.0f;


/*
====================
[EN] idAASLocal::EdgeSplitPoint
     Intersects one AAS edge with a plane and outputs the intersection point.
     Original comment translation: "calculates split point of the edge with the
     plane; returns true if the split point is between the edge vertices".
     Reads edge vertices v1/v2 from the AAS file, computes signed distances
     d1/d2 to the plane, rejects edges whose endpoints are on the same side
     (FLOATSIGNBITSET comparison) and otherwise linearly interpolates
     split = v1 + (d1/(d1-d2))*(v2-v1) and returns true. Used by
     FloorEdgeSplitPoint to find where a vertical path plane cuts floor edges.
[RU] idAASLocal::EdgeSplitPoint
     Пересекает одно ребро AAS с плоскостью и выдаёт точку пересечения.
     Перевод оригинального комментария: «вычисляет точку пересечения ребра с
     плоскостью; возвращает true, если точка пересечения между вершинами
     ребра». Читает вершины v1/v2 через AAS-файл, считает знаковые расстояния
     d1/d2 до плоскости, отбрасывает рёбра с концами по одну сторону
     (сравнение FLOATSIGNBITSET), иначе линейно интерполирует
     split = v1 + (d1/(d1-d2))*(v2-v1) и возвращает true. Используется
     FloorEdgeSplitPoint для поиска пересечения вертикальной плоскости пути с
     рёбрами пола.
@param split [EN] Output intersection point / [RU] Выходная точка пересечения
@param edgeNum [EN] AAS edge index (already abs'ed by caller) / [RU] Индекс ребра AAS (вызывающий уже берёт abs)
@param plane [EN] Plane to intersect the edge with / [RU] Плоскость пересечения
@return [EN] true if the edge crosses the plane (endpoints on opposite sides), false otherwise / [RU] true если ребро пересекает плоскость (концы по разные стороны), иначе false
[EN] In the game: internal navigation geometry helper; it does not move
     monsters itself, but lets path straightening detect area boundaries so
     monsters walk through doors/corners instead of into walls.
[RU] В игре: внутренний геометрический помощник навигации; сам монстров не
     двигает, но позволяет спрямлению пути определять границы областей, чтобы
     монстры проходили двери/углы, а не врезались в стены.
====================
*/
/*
============
idAASLocal::EdgeSplitPoint

  calculates split point of the edge with the plane
  returns true if the split point is between the edge vertices
============
*/
bool idAASLocal::EdgeSplitPoint( idVec3 &split, int edgeNum, const idPlane &plane ) const {
	// [EN] Pointer to the AAS edge record (two vertex numbers). / [RU] Указатель на запись ребра AAS (два номера вершин).
	const aasEdge_t *edge;
	// [EN] World-space endpoints of the edge. / [RU] Мировые концы ребра.
	idVec3 v1, v2;
	// [EN] Signed plane distances of both endpoints (positive/negative sides). / [RU] Знаковые расстояния концов до плоскости (положительная/отрицательная сторона).
	float d1, d2;

	// [EN] Fetch the edge record from the loaded AAS file. / [RU] Получить запись ребра из загруженного файла AAS.
	edge = &file->GetEdge( edgeNum );
	// [EN] First endpoint coordinates via its vertex index. / [RU] Координаты первого конца по индексу вершины.
	v1 = file->GetVertex( edge->vertexNum[0] );
	// [EN] Second endpoint coordinates. / [RU] Координаты второго конца.
	v2 = file->GetVertex( edge->vertexNum[1] );
	// [EN] Signed distance of v1 to the plane (dot(normal) - dist). / [RU] Знаковое расстояние v1 до плоскости (dot(нормаль) - dist).
	d1 = v1 * plane.Normal() - plane.Dist();
	// [EN] Signed distance of v2 to the plane. / [RU] Знаковое расстояние v2 до плоскости.
	d2 = v2 * plane.Normal() - plane.Dist();

	// [EN] Original commented-out near-plane epsilon test (disabled legacy code); the code below uses only the sign bits of d1/d2. / [RU] Оригинальная закомментированная проверка эпсилон около плоскости (отключённый устаревший код); ниже используются только знаковые биты d1/d2.
	//if ( (d1 < CM_CLIP_EPSILON && d2 < CM_CLIP_EPSILON) || (d1 > -CM_CLIP_EPSILON && d2 > -CM_CLIP_EPSILON) ) {
	// [EN] Same sign for both distances = both endpoints on one side: the edge does not cross the plane. / [RU] Одинаковый знак расстояний = оба конца по одну сторону: ребро не пересекает плоскость.
	if ( FLOATSIGNBITSET( d1 ) == FLOATSIGNBITSET( d2 ) ) {
		// [EN] No intersection. / [RU] Пересечения нет.
		return false;
	}
	// [EN] Linear interpolation at t = d1/(d1-d2) in [0,1]: exact intersection of segment v1-v2 with the plane. / [RU] Линейная интерполяция при t = d1/(d1-d2) в [0,1]: точное пересечение отрезка v1-v2 с плоскостью.
	split = v1 + (d1 / (d1 - d2)) * (v2 - v1);
	// [EN] Found a valid split point. / [RU] Найдена корректная точка пересечения.
	return true;
}

/*
====================
[EN] idAASLocal::FloorEdgeSplitPoint
     Walks the faces of AAS area `areaNum`, keeps only floor faces
     (FACE_FLOOR), intersects each floor edge with pathPlane using
     EdgeSplitPoint, measures signed distance from frontPlane and selects
     either the closest such point in front of frontPlane (`closest=true`,
     dist >= -0.1f and minimal) or the furthest such point (`closest=false`,
     maximal dist > bestDist starting at -0.1f). Original comment translation:
     "calculates either the closest or furthest point on the floor of the area
     which also lies on the pathPlane; the point has to be on the front side of
     the frontPlane to be valid". Outputs bestSplit and returns true when a
     valid point was found (closest: bestDist < maxWalkPathDistance; furthest:
     bestDist > -0.1f).
[RU] idAASLocal::FloorEdgeSplitPoint
     Обходит грани AAS-области `areaNum`, оставляет только грани пола
     (FACE_FLOOR), пересекает каждое ребро пола с pathPlane через
     EdgeSplitPoint, измеряет знаковое расстояние до frontPlane и выбирает
     либо ближайшую такую точку впереди frontPlane (`closest=true`,
     dist >= -0.1f и минимальна), либо самую дальнюю (`closest=false`,
     максимальный dist > bestDist, начиная с -0.1f). Перевод оригинального
     комментария: «вычисляет ближайшую или самую дальнюю точку на полу
     области, которая также лежит на pathPlane; точка должна быть с передней
     стороны frontPlane, чтобы быть допустимой». Выдаёт bestSplit и возвращает
     true при наличии точки (closest: bestDist < maxWalkPathDistance; furthest:
     bestDist > -0.1f).
@param bestSplit [EN] Output chosen split point / [RU] Выходная выбранная точка пересечения
@param areaNum [EN] AAS area whose floor faces are scanned / [RU] AAS-область, чьи грани пола просматриваются
@param pathPlane [EN] Vertical plane containing the straight path direction / [RU] Вертикальная плоскость, содержащая направление прямого пути
@param frontPlane [EN] Cross-section plane; only points in front of it (dist >= -0.1) are valid / [RU] Поперечная плоскость; допустимы только точки впереди неё (dist >= -0.1)
@param closest [EN] true = choose nearest valid point, false = choose furthest / [RU] true — выбрать ближайшую допустимую точку, false — самую дальнюю
@return [EN] true if a valid floor split point was found / [RU] true если найдена допустимая точка на полу
[EN] In the game: core of straight-line walk validation; it lets pathing
     decide where the monster's straight walk leaves the current area floor, so
     it can follow the shortest safe route through rooms/corridors.
[RU] В игре: ядро проверки прямого пешего пути; позволяет определять, где
     прямая ходьба монстра покидает пол текущей области, чтобы он шёл
     кратчайшим безопасным маршрутом через комнаты/коридоры.
====================
*/
/*
============
idAASLocal::FloorEdgeSplitPoint

  calculates either the closest or furthest point on the floor of the area which also lies on the pathPlane
  the point has to be on the front side of the frontPlane to be valid
============
*/
bool idAASLocal::FloorEdgeSplitPoint( idVec3 &bestSplit, int areaNum, const idPlane &pathPlane, const idPlane &frontPlane, bool closest ) const {
	// [EN] Loop counters and face/edge indices. / [RU] Счётчики циклов и индексы граней/рёбер.
	int i, j, faceNum, edgeNum;
	// [EN] Current AAS area record. / [RU] Текущая запись AAS-области.
	const aasArea_t *area;
	// [EN] Current AAS face record. / [RU] Текущая запись грани AAS.
	const aasFace_t *face;
	// [EN] Candidate split point on an edge. / [RU] Кандидатная точка пересечения на ребре.
	idVec3 split;
	// [EN] Distance to frontPlane and best distance seen so far. / [RU] Расстояние до frontPlane и лучшее найденное расстояние.
	float dist, bestDist;

	// [EN] Searching for the closest point ahead of frontPlane. / [RU] Поиск ближайшей точки впереди frontPlane.
	if ( closest ) {
		// [EN] Sentinel: nothing closer than maxWalkPathDistance found yet. / [RU] Ориентир: пока ничего ближе maxWalkPathDistance не найдено.
		bestDist = maxWalkPathDistance;
	// [EN] Searching for the furthest point ahead. / [RU] Поиск самой дальней точки впереди.
	} else {
		// [EN] Sentinel -0.1 (anything in front of frontPlane will beat it). / [RU] Ориентир -0.1 (любая точка впереди frontPlane его превысит).
		bestDist = -0.1f;
	}

	// [EN] Get the AAS area to scan. / [RU] Получить AAS-область для просмотра.
	area = &file->GetArea( areaNum );

	// [EN] Visit every face referenced by the area. / [RU] Обойти каждую грань, указанную в области.
	for ( i = 0; i < area->numFaces; i++ ) {
		// [EN] Face index (signed; sign encodes winding/backface). / [RU] Индекс грани (знаковый; знак кодирует обход/обратную сторону).
		faceNum = file->GetFaceIndex( area->firstFace + i );
		// [EN] Get the face record by absolute index. / [RU] Получить запись грани по модулю индекса.
		face = &file->GetFace( abs(faceNum) );

		// [EN] Only floor faces matter for walkable splits. / [RU] Для проходимых пересечений важны только грани пола.
		if ( !(face->flags & FACE_FLOOR ) ) {
			// [EN] Skip ceiling/wall faces. / [RU] Пропустить потолочные/стеновые грани.
			continue;
		}

		// [EN] Visit every edge of this floor face. / [RU] Обойти каждое ребро этой грани пола.
		for ( j = 0; j < face->numEdges; j++ ) {
			// [EN] Edge index (sign gives direction along the face). / [RU] Индекс ребра (знак задаёт направление вдоль грани).
			edgeNum = file->GetEdgeIndex( face->firstEdge + j );

			// [EN] Intersect the edge with pathPlane; skip edges that do not cross it. / [RU] Пересечь ребро с pathPlane; пропустить рёбра, которые его не пересекают.
			if ( !EdgeSplitPoint( split, abs( edgeNum ), pathPlane ) ) {
				// [EN] Edge does not cross the path plane. / [RU] Ребро не пересекает плоскость пути.
				continue;
			}
			// [EN] Signed progress of the split point relative to frontPlane (positive = ahead). / [RU] Знаковый прогресс точки пересечения относительно frontPlane (положительный — впереди).
			dist = frontPlane.Distance( split );
			// [EN] Choose nearest valid point. / [RU] Выбрать ближайшую допустимую точку.
			if ( closest ) {
				// [EN] Candidate is in front (within -0.1 tolerance) and closer than the current best. / [RU] Кандидат впереди (допуск -0.1) и ближе текущего лучшего.
				if ( dist >= -0.1f && dist < bestDist ) {
					// [EN] Remember new minimal distance. / [RU] Запомнить новое минимальное расстояние.
					bestDist = dist;
					// [EN] Remember the corresponding point. / [RU] Запомнить соответствующую точку.
					bestSplit = split;
				}
			// [EN] Choose furthest point. / [RU] Выбрать самую дальнюю точку.
			} else {
				// [EN] Any point further ahead than bestDist (bestDist initialized to -0.1). / [RU] Любая точка дальше bestDist (изначально -0.1).
				if ( dist > bestDist ) {
					// [EN] Remember new maximal distance. / [RU] Запомнить новое максимальное расстояние.
					bestDist = dist;
					// [EN] Remember the corresponding point. / [RU] Запомнить соответствующую точку.
					bestSplit = split;
				}
			}
		}
	}

	// [EN] Report whether search type found a valid point. / [RU] Сообщить, нашла ли выбранная стратегия допустимую точку.
	if ( closest ) {
		// [EN] Closest search succeeded if it found anything closer than the max-distance sentinel. / [RU] Поиск ближайшей успешен, если найдено что-то ближе ориентира максимальной дистанции.
		return ( bestDist < maxWalkPathDistance );
	// [EN] Furthest search. / [RU] Поиск самой дальней.
	} else {
		// [EN] Furthest succeeded if a point significantly in front was found. / [RU] Поиск дальней успешен, если найдена точка заметно впереди.
		return ( bestDist > -0.1f );
	}
}

/*
====================
[EN] idAASLocal::WalkPathValid
     Original comment translation: "returns true if one can walk in a straight
     line between origin and goalOrigin". It advances a vertical path plane
     through the AAS floor faces from the start area toward the goal:
       - Returns true immediately (endPos=goalOrigin, endAreaNum=0) if no AAS
         file is loaded (legacy no-navigation fallback).
       - Builds pathPlane (vertical plane through origin in the direction
         goal-origin, normal = dir x gravityDir), frontPlane (plane through
         origin facing goal) and farPlane (same normal through goalOrigin).
       - Repeats: finds the furthest floor-edge point of the current area on
         pathPlane in front of frontPlane (FloorEdgeSplitPoint closest=false);
         if that point reaches/passes farPlane (distance > -0.5) or the current
         area is goalAreaNum, stops successfully. Otherwise moves frontPlane
         through the found point, scans the area's reachabilities for a
         TFL_WALK link that: does not go back to one of the last 4 areas, leads
         to an area whose travelFlags are a subset of travelFlags, is not an
         AREA_LEDGE area, has a floor split point p in front of frontPlane, the
         vertical step between the two points is within maxStepHeight and the
         horizontal gap is <= 0.2 units. If no such link exists returns false
         (straight walk blocked). Otherwise shifts the 4-area ring and continues
         in reach->toAreaNum.
       - On success writes endPos (furthest straight-walk point) and endAreaNum
         and returns true.
     goalAreaNum, when non-zero, lets it stop on entering that area. The local
     `lastAreaNum` is assigned but never used. Order of side effects: endPos and
     endAreaNum are only guaranteed meaningful on a true return.
[RU] idAASLocal::WalkPathValid
     Перевод оригинального комментария: «возвращает true, если можно пройти
     по прямой между origin и goalOrigin». Продвигает вертикальную плоскость
     пути по граням пола AAS от стартовой области к цели:
       - Сразу возвращает true (endPos=goalOrigin, endAreaNum=0), если файл AAS
         не загружен (устаревший запасной вариант без навигации).
       - Строит pathPlane (вертикальная плоскость через origin в направлении
         goal-origin, нормаль = dir x gravityDir), frontPlane (плоскость через
         origin лицом к цели) и farPlane (та же нормаль через goalOrigin).
       - Повторяет: находит самую дальнюю точку на ребре пола текущей области
         на pathPlane впереди frontPlane (FloorEdgeSplitPoint closest=false);
         если точка достигла/прошла farPlane (расстояние > -0.5) или текущая
         область равна goalAreaNum — успешный выход. Иначе переносит frontPlane
         через найденную точку, ищет среди reachability области связь TFL_WALK,
         которая: не ведёт назад в одну из последних 4 областей, ведёт в
         область, чьи travelFlags являются подмножеством travelFlags, не
         является областью AREA_LEDGE, имеет точку пересечения пола p впереди
         frontPlane, вертикальный перепад между точками в пределах
         maxStepHeight, а горизонтальный разрыв <= 0.2 единицы. Если такой
         связи нет — возвращает false (прямой проход заблокирован). Иначе
         сдвигает кольцо из 4 областей и продолжает в reach->toAreaNum.
       - При успехе пишет endPos (дальнюю точку прямого пути) и endAreaNum и
         возвращает true.
     Ненулевой goalAreaNum позволяет остановиться при входе в эту область.
     Локальная `lastAreaNum` присваивается, но нигде не используется. Побочные
     эффекты: endPos и endAreaNum гарантированно осмысленны только при возврате
     true.
@param areaNum [EN] AAS area containing origin / [RU] AAS-область, содержащая origin
@param origin [EN] Walking start position / [RU] Стартовая позиция ходьбы
@param goalAreaNum [EN] Goal area to stop at, or 0 to only stop at goalOrigin plane / [RU] Целевая область для остановки или 0 — останавливаться только на плоскости goalOrigin
@param goalOrigin [EN] Walking target position / [RU] Целевая позиция ходьбы
@param travelFlags [EN] Allowed travel flags (TFL_*) for traversed areas / [RU] Разрешённые travel-флаги (TFL_*) для проходимых областей
@param endPos [EN] Output furthest reachable straight-line point / [RU] Выход: дальняя достижимая точка прямой
@param endAreaNum [EN] Output AAS area of endPos / [RU] Выход: AAS-область точки endPos
@return [EN] true if a straight walk to (at least part of) goalOrigin is valid / [RU] true если прямой путь до (хотя бы части) goalOrigin допустим
[EN] In the game: used constantly while walking monsters chase the player or
     move to scripted goals, to straighten AAS routes and keep them on floor
     faces; wrong results would make monsters bump into walls or fall off
     ledges, but it does not itself change the 3D world.
[RU] В игре: постоянно используется при преследовании игрока или движении
     монстров к целям, чтобы спрямлять AAS-маршруты и держать их на гранях
     пола; ошибки заставляли бы монстров биться о стены или падать с уступов,
     но сама функция 3D-мир не меняет.
====================
*/
/*
============
idAASLocal::WalkPathValid

  returns true if one can walk in a straight line between origin and goalOrigin
============
*/
bool idAASLocal::WalkPathValid( int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags, idVec3 &endPos, int &endAreaNum ) const {
	// [EN] Current area, previous-area ring buffer (last 4) and its index. / [RU] Текущая область, кольцевой буфер прошлых областей (последние 4) и его индекс.
	int curAreaNum, lastAreaNum, lastAreas[4], lastAreaIndex;
	// [EN] Three working planes: vertical path plane, moving front cross-section, and far plane through the goal. / [RU] Три рабочие плоскости: вертикальная плоскость пути, подвижное переднее сечение и дальняя плоскость через цель.
	idPlane pathPlane, frontPlane, farPlane;
	// [EN] Current reachability link while scanning an area's exits. / [RU] Текущая связь reachability при переборе выходов области.
	idReachability *reach;
	// [EN] Current AAS area record. / [RU] Текущая запись AAS-области.
	const aasArea_t *area;
	// [EN] Scratch split point p (next area entry) and direction difference dir. / [RU] Вспомогательная точка p (вход в следующую область) и разница направлений dir.
	idVec3 p, dir;

	// [EN] No AAS file loaded: treat any straight movement as valid (fallback for old/no-nav maps). / [RU] Файл AAS не загружен: считать любое прямое движение допустимым (запасной вариант для старых карт без навигации).
	if ( file == NULL ) {
		// [EN] Claim the full segment up to the goal. / [RU] Заявить весь отрезок до цели.
		endPos = goalOrigin;
		// [EN] Report area 0 (no AAS area). / [RU] Сообщить область 0 (нет AAS-области).
		endAreaNum = 0;
		// [EN] Straight walk accepted. / [RU] Прямой путь принят.
		return true;
	}

	// [EN] Initialize the 4-slot ring of recently visited areas to the starting area. / [RU] Инициализировать 4-слотное кольцо недавно посещённых областей стартовой областью.
	lastAreas[0] = lastAreas[1] = lastAreas[2] = lastAreas[3] = areaNum;
	// [EN] Next slot to overwrite in lastAreas. / [RU] Следующий слот для записи в lastAreas.
	lastAreaIndex = 0;

	// [EN] pathPlane normal = (goal-origin) x gravityDir (vertical plane containing the walk direction). / [RU] Нормаль pathPlane = (goal-origin) x gravityDir (вертикальная плоскость, содержащая направление ходьбы).
	pathPlane.SetNormal( (goalOrigin - origin).Cross( file->GetSettings().gravityDir ) );
	// [EN] Normalize the plane normal. / [RU] Нормализовать нормаль плоскости.
	pathPlane.Normalize();
	// [EN] Place pathPlane through the origin point. / [RU] Провести pathPlane через точку origin.
	pathPlane.FitThroughPoint( origin );

	// [EN] frontPlane normal = normalized direction from origin toward goal. / [RU] Нормаль frontPlane = нормализованное направление от origin к цели.
	frontPlane.SetNormal( goalOrigin - origin );
	// [EN] Normalize frontPlane normal. / [RU] Нормализовать нормаль frontPlane.
	frontPlane.Normalize();
	// [EN] Start frontPlane at the origin (progress point). / [RU] Начать frontPlane в origin (точка прогресса).
	frontPlane.FitThroughPoint( origin );

	// [EN] farPlane has the same facing normal as frontPlane. / [RU] farPlane имеет ту же нормаль направления, что и frontPlane.
	farPlane.SetNormal( frontPlane.Normal() );
	// [EN] farPlane passes through the goal point (finish cross-section). / [RU] farPlane проходит через целевую точку (финишное сечение).
	farPlane.FitThroughPoint( goalOrigin );

	// [EN] Start scanning from the starting area. / [RU] Начать просмотр со стартовой области.
	curAreaNum = areaNum;
	// [EN] Legacy/unused variable mirroring the current area number (never read afterward). / [RU] Устаревшая/неиспользуемая переменная, дублирующая текущую область (далее не читается).
	lastAreaNum = curAreaNum;

	// [EN] Walk forward across areas until the goal plane/area or failure. / [RU] Идти вперёд по областям, пока не достигнем плоскости/области цели или неудачи.
	while ( 1 ) {

		// [EN] Existing comment translation: "find the furthest floor face split point on the path" - choose the furthest floor-edge crossing of pathPlane in this area. / [RU] Перевод существующего комментария: «найти самую дальнюю точку пересечения с полом на пути» — выбрать дальнее пересечение pathPlane с ребром пола этой области.
		// find the furthest floor face split point on the path
		// [EN] Query the furthest floor split point ahead of frontPlane in curAreaNum. / [RU] Запросить самую дальнюю точку пересечения пола впереди frontPlane в curAreaNum.
		if ( !FloorEdgeSplitPoint( endPos, curAreaNum, pathPlane, frontPlane, false ) ) {
			// [EN] No crossing found: fall back to the origin point (progress = start). / [RU] Пересечение не найдено: откат к точке origin (прогресс = старт).
			endPos = origin;
		}

		// [EN] Existing comment translation: "if we found a point near or further than the goal we're done" - the split reached the goal cross-section within 0.5 units. / [RU] Перевод существующего комментария: «если нашли точку рядом с целью или дальше неё — мы закончили» — точка пересечения дошла до финишного сечения в пределах 0.5 единиц.
		// if we found a point near or further than the goal we're done
		// [EN] endPos is at or past the farPlane (distance > -0.5): straight walk reaches the goal. / [RU] endPos на farPlane или за ней (расстояние > -0.5): прямой путь достигает цели.
		if ( farPlane.Distance( endPos ) > -0.5f ) {
			// [EN] Stop the scan successfully. / [RU] Успешно завершить просмотр.
			break;
		}

		// [EN] Existing comment translation: "if we reached the goal area we're done". / [RU] Перевод существующего комментария: «если дошли до целевой области — закончили».
		// if we reached the goal area we're done
		// [EN] Current area is the goal area: done. / [RU] Текущая область является целевой: готово.
		if ( curAreaNum == goalAreaNum ) {
			// [EN] Stop the scan. / [RU] Остановить просмотр.
			break;
		}

		// [EN] Advance frontPlane so it passes through endPos (new progress cross-section along the path normal). / [RU] Продвинуть frontPlane через endPos (новое сечение прогресса вдоль нормали пути).
		frontPlane.SetDist( frontPlane.Normal() * endPos );

		// [EN] Fetch current area to scan its reachabilities. / [RU] Получить текущую область для перебора её связей.
		area = &file->GetArea( curAreaNum );

		// [EN] Try every reachability link leaving the current area. / [RU] Перебрать все связи reachability, выходящие из текущей области.
		for ( reach = area->reach; reach; reach = reach->next ) {
			// [EN] Only plain walking links can extend a straight walk (no jumps/ledges). / [RU] Только обычные пешие связи могут продолжить прямой путь (без прыжков/уступов).
			if ( reach->travelType != TFL_WALK ) {
				// [EN] Skip non-walk reachability. / [RU] Пропустить не-пешую связь.
				continue;
			}

			// [EN] Existing comment translation: "if the reachability goes back to a previous area" - avoid immediate/4-recent cycles. / [RU] Перевод существующего комментария: «если связь возвращается в предыдущую область» — избегаем немедленных циклов по последним 4 областям.
			// if the reachability goes back to a previous area
			// [EN] Check whether toAreaNum equals any of the last four visited areas. / [RU] Проверить, совпадает ли toAreaNum с одной из последних четырёх посещённых областей.
			if ( reach->toAreaNum == lastAreas[0] || reach->toAreaNum == lastAreas[1] ||
					// [EN] Second half of the 4-area cycle check. / [RU] Вторая половина проверки цикла по 4 областям.
					reach->toAreaNum == lastAreas[2] || reach->toAreaNum == lastAreas[3] ) {
				// [EN] Skip looping reachability. / [RU] Пропустить зацикленную связь.
				continue;
			}

			// [EN] Existing comment translation: "if undesired travel flags are required to travel through the area" - the destination area must not require flags outside travelFlags. / [RU] Перевод существующего комментария: «если для прохода через область требуются нежелательные travel-флаги» — целевая область не должна требовать флагов вне travelFlags.
			// if undesired travel flags are required to travel through the area
			// [EN] `area.travelFlags & ~travelFlags` nonzero means the area needs forbidden capabilities (e.g. water/ladder). / [RU] Ненулевое `area.travelFlags & ~travelFlags` значит, что области нужны запрещённые возможности (например вода/лестница).
			if ( file->GetArea( reach->toAreaNum ).travelFlags & ~travelFlags ) {
				// [EN] Skip this reachability. / [RU] Пропустить эту связь.
				continue;
			}

			// [EN] Existing comment translation: "don't optimize through an area near a ledge" - avoid walking straight through ledge-risk areas. / [RU] Перевод существующего комментария: «не оптимизировать путь через область рядом с уступом» — избегаем прямого прохода через области риска срыва.
			// don't optimize through an area near a ledge
			// [EN] Skip destination areas flagged AREA_LEDGE. / [RU] Пропустить целевые области с флагом AREA_LEDGE.
			if ( file->GetArea( reach->toAreaNum ).flags & AREA_LEDGE ) {
				// [EN] Skip ledge area. / [RU] Пропустить область у уступа.
				continue;
			}

			// [EN] Existing comment translation: "find the closest floor face split point on the path" - entry point of the linked area on pathPlane. / [RU] Перевод существующего комментария: «найти ближайшую точку пересечения с полом на пути» — точка входа связанной области на pathPlane.
			// find the closest floor face split point on the path
			// [EN] Compute closest floor crossing p in toAreaNum ahead of the current frontPlane; skip if none. / [RU] Вычислить ближайшее пересечение пола p в toAreaNum впереди текущего frontPlane; пропустить, если нет.
			if ( !FloorEdgeSplitPoint( p, reach->toAreaNum, pathPlane, frontPlane, true ) ) {
				// [EN] No valid entry split point in destination area. / [RU] Нет допустимой точки входа в целевую область.
				continue;
			}

			// [EN] Existing comment translation: "direction parallel to gravity" - difference of gravity projections of endPos and p, i.e. vertical offset. / [RU] Перевод существующего комментария: «направление параллельно гравитации» — разность проекций endPos и p на гравитацию, т.е. вертикальный перепад.
			// direction parallel to gravity
			// [EN] Vertical component = (gravityDir*endPos*gravityDir) - (gravityDir*p*gravityDir) (gravity-projected difference). / [RU] Вертикальная составляющая = (gravityDir*endPos*gravityDir) - (gravityDir*p*gravityDir) (разность, спроецированная на гравитацию).
			dir = ( file->GetSettings().gravityDir * endPos * file->GetSettings().gravityDir ) -
						// [EN] Continuation of the gravity projection expression. / [RU] Продолжение выражения проекции на гравитацию.
						( file->GetSettings().gravityDir * p * file->GetSettings().gravityDir );
			// [EN] Reject step if vertical offset exceeds the AAS maxStepHeight (squared compare). / [RU] Отклонить шаг, если вертикальный перепад больше maxStepHeight из AAS (сравнение квадратов).
			if ( dir.LengthSqr() > Square( file->GetSettings().maxStepHeight ) ) {
				// [EN] Step too high/low. / [RU] Слишком большой перепад высоты.
				continue;
			}

			// [EN] Existing comment translation: "direction orthogonal to gravity" - horizontal distance between the two split points (after removing vertical part). / [RU] Перевод существующего комментария: «направление ортогонально гравитации» — горизонтальное расстояние между точками пересечения (после вычитания вертикальной части).
			// direction orthogonal to gravity
			// [EN] Horizontal component = (endPos - p) - vertical dir. / [RU] Горизонтальная составляющая = (endPos - p) - вертикальная dir.
			dir = endPos - p - dir;
			// [EN] Reject if the horizontal gap is larger than 0.2 units (area exit and next entry must touch). / [RU] Отклонить, если горизонтальный разрыв больше 0.2 единиц (выход из области и вход в следующую должны соприкасаться).
			if ( dir.LengthSqr() > Square( 0.2f ) ) {
				// [EN] Gap too wide: not a continuous straight walk. / [RU] Разрыв слишком велик: прямой проход не непрерывен.
				continue;
			}

			// [EN] First reachability passing all tests is chosen. / [RU] Выбрана первая связь, прошедшая все проверки.
			break;
		}

		// [EN] No walkable continuation found in this area. / [RU] В этой области не найдено пешего продолжения.
		if ( !reach ) {
			// [EN] Straight walk cannot continue to the goal. / [RU] Прямой путь не может продолжиться к цели.
			return false;
		}

		// [EN] Record the area we are leaving in the 4-slot ring. / [RU] Записать покидаемую область в 4-слотное кольцо.
		lastAreas[lastAreaIndex] = curAreaNum;
		// [EN] Advance ring index modulo 4. / [RU] Продвинуть индекс кольца по модулю 4.
		lastAreaIndex = ( lastAreaIndex + 1 ) & 3;

		// [EN] Continue straight-walk scan in the entered area. / [RU] Продолжить проверку прямого пути во входной области.
		curAreaNum = reach->toAreaNum;
	}

	// [EN] Output the area where the straight walk ended. / [RU] Выдать область, где закончился прямой путь.
	endAreaNum = curAreaNum;

	// [EN] Straight walk reached farPlane, goal area, or was valid up to endPos. / [RU] Прямой путь достиг farPlane, целевой области либо действителен до endPos.
	return true;
}

/*
====================
[EN] idAASLocal::SubSampleWalkPath
     Given a straight segment start..end (candidate optimized move goal) and
     the real creature origin, samples points along the segment every
     ~walkPathSampleDistance (8 units) and tests each with
     WalkPathValid(areaNum, origin, 0, nextPoint, ...). Returns the furthest
     sample point from start that the creature can still reach by a straight
     walk from origin, and writes the AAS area of the last accepted sample into
     endAreaNum (left unchanged if no sample passed). A defensive check stops
     if two consecutive sample points are farther apart than
     maxWalkPathDistance (with 8-unit sampling this normally never triggers).
     Only called when SUBSAMPLE_WALK_PATH is 1 (it is 1).
[RU] idAASLocal::SubSampleWalkPath
     Для прямого отрезка start..end (кандидат в оптимизированную цель
     движения) и реального origin существа проходит точки вдоль отрезка с
     шагом ~walkPathSampleDistance (8 единиц) и проверяет каждую через
     WalkPathValid(areaNum, origin, 0, nextPoint, ...). Возвращает самую
     дальнюю от start точку выборки, до которой существо всё ещё может дойти
     по прямой из origin, и записывает AAS-область последней принятой выборки
     в endAreaNum (не меняется, если ни одна не прошла). Защитная проверка
     останавливается, если две соседние точки выборки дальше, чем
     maxWalkPathDistance (при шаге 8 единиц обычно не срабатывает).
     Вызывается только при SUBSAMPLE_WALK_PATH == 1 (здесь 1).
@param areaNum [EN] AAS area containing origin / [RU] AAS-область, содержащая origin
@param origin [EN] Real creature origin used by WalkPathValid / [RU] Реальный origin существа для WalkPathValid
@param start [EN] Segment start (current valid move goal) / [RU] Начало отрезка (текущая допустимая цель)
@param end [EN] Segment end (candidate reach start) / [RU] Конец отрезка (кандидат начала связи)
@param travelFlags [EN] Allowed TFL_* flags / [RU] Разрешённые флаги TFL_*
@param endAreaNum [EN] Output area of the last accepted sample / [RU] Выход: область последней принятой выборки
@return [EN] Furthest safe point on start..end / [RU] Самая дальняя безопасная точка на start..end
[EN] In the game: smooths/straightens monster paths so they don't take
     zigzag routes around open floor; it only computes a target point, not the
     actual movement or 3D world.
[RU] В игре: сглаживает/спрямляет пути монстров, чтобы они не шли зигзагом
     по открытому полу; вычисляет только целевую точку, а не само движение и
     не 3D-мир.
====================
*/
/*
============
idAASLocal::SubSampleWalkPath
============
*/
idVec3 idAASLocal::SubSampleWalkPath( int areaNum, const idVec3 &origin, const idVec3 &start, const idVec3 &end, int travelFlags, int &endAreaNum ) const {
	// [EN] Loop index, number of samples along the segment, and temp area output. / [RU] Индекс цикла, число выборок вдоль отрезка и временный выход области.
	int i, numSamples, curAreaNum;
	// [EN] Segment direction, current sample point, next sample, scratch end point. / [RU] Направление отрезка, текущая точка выборки, следующая точка, вспомогательный конец.
	idVec3 dir, point, nextPoint, endPos;

	// [EN] Vector from segment start to end. / [RU] Вектор от начала отрезка к концу.
	dir = end - start;
	// [EN] Number of samples = length / 8 units + 1 (last index exclusive in loop below). / [RU] Число выборок = длина / 8 единиц + 1 (последний индекс не включается в цикл ниже).
	numSamples = (int) (dir.Length() / walkPathSampleDistance) + 1;

	// [EN] Initially the furthest accepted point is the segment start. / [RU] Изначально дальняя принятая точка — начало отрезка.
	point = start;
	// [EN] Test intermediate sample points (1 .. numSamples-1). / [RU] Проверять промежуточные точки выборки (1 .. numSamples-1).
	for ( i = 1; i < numSamples; i++ ) {
		// [EN] Interpolated sample at fraction i/numSamples along start->end. / [RU] Интерполированная точка с долей i/numSamples вдоль start->end.
		nextPoint = start + dir * ((float) i / numSamples);
		// [EN] Defensive jump-size guard: stop if consecutive samples are farther than maxWalkPathDistance (normally never true with 8-unit steps). / [RU] Защита от большого скачка: остановиться, если соседние выборки дальше maxWalkPathDistance (при шаге 8 единиц обычно никогда).
		if ( (point - nextPoint).LengthSqr() > Square( maxWalkPathDistance ) ) {
			// [EN] Return the previous accepted point. / [RU] Вернуть предыдущую принятую точку.
			return point;
		}
		// [EN] Validate a straight walk from origin to this sample (goalAreaNum 0 = no area stop). / [RU] Проверить прямой путь от origin к этой выборке (goalAreaNum 0 = без остановки по области).
		if ( !idAASLocal::WalkPathValid( areaNum, origin, 0, nextPoint, travelFlags, endPos, curAreaNum ) ) {
			// [EN] First invalid sample: keep the previous point as furthest safe. / [RU] Первая недопустимая выборка: предыдущая точка — дальняя безопасная.
			return point;
		}
		// [EN] Sample is reachable by straight walk: advance accepted point. / [RU] Выборка достижима по прямой: принять её как текущую.
		point = nextPoint;
		// [EN] Remember the AAS area of this accepted sample. / [RU] Запомнить AAS-область этой принятой выборки.
		endAreaNum = curAreaNum;
	}
	// [EN] All samples passed (or loop empty): return the furthest accepted point. / [RU] Все выборки пройдены (или цикл пуст): вернуть дальнюю принятую точку.
	return point;
}

/*
====================
[EN] idAASLocal::WalkPathToGoal
     Builds the next walking steering step for the AI toward goalOrigin.
     Original header FIXME translation: "don't stop optimizing on first
     failure ?" - the algorithm stops tightening the path at the first failed
     straight-walk check.
     Steps:
       1) initialize path: type=PATHTYPE_WALK, moveGoal=origin,
          moveAreaNum=areaNum, secondaryGoal=origin, reachability=NULL;
       2) if there is no AAS file or start/goal are the same area: set
          moveGoal=goalOrigin and return true;
       3) loop i < maxWalkPathIterations (10): ask RouteToGoalArea for the
          next reachability from curAreaNum toward goalAreaNum; if it returns
          false break; if reach is NULL return false;
       4) for every area after the first (areaNum != curAreaNum): if reach-
          >start is farther than maxWalkPathDistance from origin, OR cannot be
          reached by a straight walk (WalkPathValid to reach->start fails),
          clamp path.moveGoal with SubSampleWalkPath(path.moveGoal..reach->start)
          and return true (path optimized as far as safe);
       5) set candidate moveGoal=reach->start, moveAreaNum=curAreaNum;
       6) if this reachability is not TFL_WALK (jump/barrier/ledge) break out
          to encode it as a special path type after the loop;
       7) if reach->end is not straight-walk reachable return true with the
          previous moveGoal (reach->start); else set moveGoal=reach->end,
          moveAreaNum=reach->toAreaNum;
       8) if reach->toAreaNum == goalAreaNum: if goalOrigin is straight-walk
          reachable set moveGoal=goalOrigin, moveAreaNum=goalAreaNum; otherwise
          (with SUBSAMPLE_WALK_PATH) clamp toward goalOrigin; either way return
          true;
       9) otherwise push curAreaNum into the 4-slot lastAreas ring, advance
          curAreaNum=reach->toAreaNum; if it repeats one of the last four areas
          warn "local routing minimum" and break;
      10) after the loop: if !reach return false; switch on reach->travelType:
          TFL_WALKOFFLEDGE sets type=PATHTYPE_WALKOFFLEDGE, secondaryGoal=
          reach->end, reachability=reach; TFL_BARRIERJUMP adds
          PATHTYPE_BARRIERJUMP with secondaryGoal=reach->end/reachability=reach;
          TFL_JUMP adds PATHTYPE_JUMP with secondaryGoal=reach->end/
          reachability=reach; return true.
     Note: `reach` is a local pointer not initialized before the loop and is
     later tested with `if (!reach)`; this relies on RouteToGoalArea always
     writing it (including NULL on failure). travelTime, endPos and endAreaNum
     are scratch outputs (endPos/endAreaNum only used by validity checks).
[RU] idAASLocal::WalkPathToGoal
     Строит следующий шаг пешего управления ИИ к goalOrigin.
     Перевод FIXME из оригинального заголовка: «не останавливать оптимизацию
     на первой ошибке?» — алгоритм прекращает уточнять путь при первой неудаче
     проверки прямого пути.
     Шаги:
       1) инициализация path: type=PATHTYPE_WALK, moveGoal=origin,
          moveAreaNum=areaNum, secondaryGoal=origin, reachability=NULL;
       2) если файла AAS нет или старт и цель в одной области: moveGoal=
          goalOrigin и вернуть true;
       3) цикл i < maxWalkPathIterations (10): запросить у RouteToGoalArea
          следующую связь из curAreaNum к goalAreaNum; при false — break; при
          reach == NULL вернуть false;
       4) для каждой области после первой (areaNum != curAreaNum): если
          reach->start дальше maxWalkPathDistance от origin ИЛИ недостижима
          прямым путём (WalkPathValid к reach->start не проходит), ограничить
          path.moveGoal через SubSampleWalkPath(path.moveGoal..reach->start) и
          вернуть true (путь оптимизирован настолько, насколько безопасно);
       5) задать кандидата moveGoal=reach->start, moveAreaNum=curAreaNum;
       6) если связь не TFL_WALK (прыжок/барьер/уступ) — выйти из цикла, чтобы
          закодировать особый тип пути после цикла;
       7) если reach->end не достижима прямым путём — вернуть true с прежним
          moveGoal (reach->start); иначе moveGoal=reach->end,
          moveAreaNum=reach->toAreaNum;
       8) если reach->toAreaNum == goalAreaNum: если goalOrigin достижима
          прямым путём — moveGoal=goalOrigin, moveAreaNum=goalAreaNum; иначе
          (при SUBSAMPLE_WALK_PATH) ограничить путь к goalOrigin; в любом случае
          вернуть true;
       9) иначе положить curAreaNum в 4-слотное кольцо lastAreas, перейти
          curAreaNum=reach->toAreaNum; при повторе одной из последних четырёх
          областей вывести предупреждение "local routing minimum" и break;
      10) после цикла: если !reach вернуть false; switch по reach->travelType:
          TFL_WALKOFFLEDGE ставит type=PATHTYPE_WALKOFFLEDGE, secondaryGoal=
          reach->end, reachability=reach; TFL_BARRIERJUMP добавляет
          PATHTYPE_BARRIERJUMP с secondaryGoal=reach->end/reachability=reach;
          TFL_JUMP добавляет PATHTYPE_JUMP с secondaryGoal=reach->end/
          reachability=reach; вернуть true.
     Примечание: локальный указатель `reach` не инициализируется до цикла и
     затем проверяется `if (!reach)`; это полагается на то, что
     RouteToGoalArea всегда его запишет (включая NULL при неудаче). travelTime,
     endPos и endAreaNum — вспомогательные выходы (endPos/endAreaNum нужны
     только проверкам).
@param path [EN] Output path step (type/moveGoal/moveAreaNum/secondaryGoal/reachability) / [RU] Выход: шаг пути (type/moveGoal/moveAreaNum/secondaryGoal/reachability)
@param areaNum [EN] Start AAS area containing origin / [RU] Стартовая AAS-область с origin
@param origin [EN] Start world position / [RU] Стартовая мировая позиция
@param goalAreaNum [EN] AAS area of the goal / [RU] AAS-область цели
@param goalOrigin [EN] Goal world position / [RU] Мировая позиция цели
@param travelFlags [EN] Allowed travel flags / [RU] Разрешённые travel-флаги
@return [EN] true if a path step was produced, false if no route exists / [RU] true если шаг пути построен, false если маршрута нет
[EN] In the game: the main walking path routine used by every walking monster
     (zombies, imps, hellknights, etc.) when chasing the player or moving to
     scripted goals. It decides the immediate steering target and whether the
     next step is walking, walking off a ledge, jumping a barrier or jumping;
     wrong output makes monsters stuck or falling, but only navigation
     targets are computed.
[RU] В игре: основная функция пешего пути для всех ходящих монстров (зомби,
     импы, рыцари ада и т.д.) при погоне за игроком или движении к целям
     скриптов. Определяет ближайшую цель управления и тип следующего шага:
     ходьба, сход с уступа, прыжок через барьер или прыжок; ошибки ведут к
     застреванию/падению монстров, но вычисляются только навигационные цели.
====================
*/
/*
============
idAASLocal::WalkPathToGoal

  FIXME: don't stop optimizing on first failure ?
============
*/
bool idAASLocal::WalkPathToGoal( aasPath_t &path, int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags ) const {
	// [EN] Loop index, RouteToGoalArea output travel time, current area, last-areas ring, last accepted end area. / [RU] Индекс цикла, выходное время пути RouteToGoalArea, текущая область, кольцо последних областей, область конца.
	int i, travelTime, curAreaNum, lastAreas[4], lastAreaIndex, endAreaNum;
	// [EN] Reachability link returned by RouteToGoalArea. / [RU] Связь reachability, возвращённая RouteToGoalArea.
	idReachability *reach;
	// [EN] Scratch endpoint returned by WalkPathValid checks. / [RU] Вспомогательная конечная точка от проверок WalkPathValid.
	idVec3 endPos;

	// [EN] Default path type: ordinary walking. / [RU] Тип пути по умолчанию: обычная ходьба.
	path.type = PATHTYPE_WALK;
	// [EN] Initial steering target is the start position itself. / [RU] Начальная цель управления — сама стартовая позиция.
	path.moveGoal = origin;
	// [EN] Initial move area is the start area. / [RU] Начальная область движения — стартовая область.
	path.moveAreaNum = areaNum;
	// [EN] No secondary (jump/ledge) goal initially. / [RU] Вторая (прыжковая/уступная) цель изначально отсутствует.
	path.secondaryGoal = origin;
	// [EN] No reachability link selected initially. / [RU] Связь reachability изначально не выбрана.
	path.reachability = NULL;

	// [EN] No AAS loaded or already in the goal area: the whole goal origin is directly valid. / [RU] Нет AAS или уже в целевой области: вся цель напрямую допустима.
	if ( file == NULL || areaNum == goalAreaNum ) {
		// [EN] Move straight to the exact goal point. / [RU] Идти прямо в точную точку цели.
		path.moveGoal = goalOrigin;
		// [EN] Success. / [RU] Успех.
		return true;
	}

	// [EN] Initialize the 4-slot visited-area ring with the start area. / [RU] Инициализировать 4-слотное кольцо посещённых областей стартовой областью.
	lastAreas[0] = lastAreas[1] = lastAreas[2] = lastAreas[3] = areaNum;
	// [EN] Ring slot to overwrite next. / [RU] Слот кольца для следующей записи.
	lastAreaIndex = 0;

	// [EN] Begin routing from the start area. / [RU] Начать маршрут из стартовой области.
	curAreaNum = areaNum;

	// [EN] Up to maxWalkPathIterations (10) optimization/route steps. / [RU] До maxWalkPathIterations (10) шагов оптимизации/маршрута.
	for ( i = 0; i < maxWalkPathIterations; i++ ) {

		// [EN] Ask the routing cache for the next reachability from curAreaNum toward goalAreaNum (starting from current path.moveGoal). / [RU] Запросить у кэша маршрутизации следующую связь из curAreaNum к goalAreaNum (от текущего path.moveGoal).
		if ( !idAASLocal::RouteToGoalArea( curAreaNum, path.moveGoal, goalAreaNum, travelFlags, travelTime, &reach ) ) {
			// [EN] No route from this area: leave the loop to inspect/fail on `reach`. / [RU] Маршрута из этой области нет: выйти из цикла к проверке/отказу по `reach`.
			break;
		}

		// [EN] Routed to the goal area without a further link: report failure (original behavior). / [RU] Маршрут дошёл до целевой области без дальней связи: сообщить об отказе (поведение оригинала).
		if ( !reach ) {
			// [EN] Return false. / [RU] Вернуть false.
			return false;
		}

		// [EN] Existing comment translation: "no need to check through the first area" - straight-walk checks only start once we leave the origin area. / [RU] Перевод существующего комментария: «не нужно проверять первую область» — проверки прямого пути начинаются только после выхода из стартовой области.
		// no need to check through the first area
		// [EN] Not in the starting area anymore: try to straighten the path toward this link. / [RU] Уже не в стартовой области: попытаться спрямить путь к этой связи.
		if ( areaNum != curAreaNum ) {
			// [EN] Existing comment translation: "only optimize a limited distance ahead" - cap straightening lookahead at maxWalkPathDistance. / [RU] Перевод существующего комментария: «оптимизировать только ограниченную дистанцию вперёд» — ограничить упреждение спрямления значением maxWalkPathDistance.
			// only optimize a limited distance ahead
			// [EN] Link start is farther than maxWalkPathDistance (500) from origin? / [RU] Начало связи дальше maxWalkPathDistance (500) от origin?
			if ( (reach->start - origin).LengthSqr() > Square( maxWalkPathDistance ) ) {
#if SUBSAMPLE_WALK_PATH
				// [EN] With walk subsampling enabled: clamp moveGoal to the furthest straight-walk point toward reach->start. / [RU] При включённой субдискретизации: ограничить moveGoal дальней точкой прямого пути к reach->start.
				path.moveGoal = SubSampleWalkPath( areaNum, origin, path.moveGoal, reach->start, travelFlags, path.moveAreaNum );
#endif
				// [EN] Path is optimized as far as the 500-unit lookahead allows: return true. / [RU] Путь оптимизирован настолько, насколько позволяет упреждение 500 единиц: вернуть true.
				return true;
			}

			// [EN] Can the creature walk straight from origin to reach->start? If not, clamp moveGoal to the safe prefix and return true. / [RU] Может ли существо пройти по прямой от origin до reach->start? Если нет — ограничить moveGoal безопасным префиксом и вернуть true.
			if ( !idAASLocal::WalkPathValid( areaNum, origin, 0, reach->start, travelFlags, endPos, endAreaNum ) ) {
#if SUBSAMPLE_WALK_PATH
				// [EN] Failed straight walk: clamp moveGoal via SubSampleWalkPath toward reach->start. / [RU] Прямой путь не прошёл: ограничить moveGoal через SubSampleWalkPath к reach->start.
				path.moveGoal = SubSampleWalkPath( areaNum, origin, path.moveGoal, reach->start, travelFlags, path.moveAreaNum );
#endif
				// [EN] Return the clamped path. / [RU] Вернуть ограниченный путь.
				return true;
			}
		}

		// [EN] Candidate steering target: start of the chosen reachability link. / [RU] Кандидатная цель управления: начало выбранной связи reachability.
		path.moveGoal = reach->start;
		// [EN] Candidate move area: the area we are leaving. / [RU] Кандидатная область движения: область, которую покидаем.
		path.moveAreaNum = curAreaNum;

		// [EN] Non-walk link (walk-off-ledge, barrier jump, jump): leave the loop to encode its type/landing point after the loop. / [RU] Не-пешая связь (сход с уступа, прыжок через барьер, прыжок): выйти из цикла, чтобы закодировать тип/точку приземления после него.
		if ( reach->travelType != TFL_WALK ) {
			// [EN] Stop optimizing. / [RU] Прекратить оптимизацию.
			break;
		}

		// [EN] Check whether the tail reach->end is straight-walk reachable; if not, keep moveGoal=reach->start and return true. / [RU] Проверить, достижим ли прямо конец связи reach->end; если нет — оставить moveGoal=reach->start и вернуть true.
		if ( !idAASLocal::WalkPathValid( areaNum, origin, 0, reach->end, travelFlags, endPos, endAreaNum ) ) {
			// [EN] Success with the current (start) goal. / [RU] Успех с текущей (начальной) целью.
			return true;
		}

		// [EN] Straight walk covers the whole reach: aim at its end. / [RU] Прямой путь покрывает всю связь: целимся в её конец.
		path.moveGoal = reach->end;
		// [EN] Next move area is the destination area of the link. / [RU] Следующая область движения — целевая область связи.
		path.moveAreaNum = reach->toAreaNum;

		// [EN] Link leads directly into the goal area. / [RU] Связь ведёт прямо в целевую область.
		if ( reach->toAreaNum == goalAreaNum ) {
			// [EN] Can we walk straight to the exact goalOrigin? If not, clamp and return. / [RU] Можем ли пройти прямо к точной goalOrigin? Если нет — ограничить и вернуть.
			if ( !idAASLocal::WalkPathValid( areaNum, origin, 0, goalOrigin, travelFlags, endPos, endAreaNum ) ) {
#if SUBSAMPLE_WALK_PATH
				// [EN] Clamp moveGoal toward goalOrigin using subsampling. / [RU] Ограничить moveGoal к goalOrigin через субдискретизацию.
				path.moveGoal = SubSampleWalkPath( areaNum, origin, path.moveGoal, goalOrigin, travelFlags, path.moveAreaNum );
#endif
				// [EN] Return the clamped path. / [RU] Вернуть ограниченный путь.
				return true;
			}
			// [EN] Exact goal origin is straight-walk reachable. / [RU] Точная цель достижима прямым путём.
			path.moveGoal = goalOrigin;
			// [EN] Mark the final goal area. / [RU] Отметить финальную область цели.
			path.moveAreaNum = goalAreaNum;
			// [EN] Done: path leads to the goal. / [RU] Готово: путь ведёт к цели.
			return true;
		}

		// [EN] Record the area we are leaving in the visited-area ring. / [RU] Записать покидаемую область в кольцо посещённых.
		lastAreas[lastAreaIndex] = curAreaNum;
		// [EN] Advance the ring index modulo 4. / [RU] Продвинуть индекс кольца по модулю 4.
		lastAreaIndex = ( lastAreaIndex + 1 ) & 3;

		// [EN] Move routing cursor to the next area. / [RU] Перевести курсор маршрута в следующую область.
		curAreaNum = reach->toAreaNum;

		// [EN] Did routing return to one of the last four areas (routing cycle/local minimum)? / [RU] Маршрут вернулся в одну из последних четырёх областей (цикл/локальный минимум)?
		if ( curAreaNum == lastAreas[0] || curAreaNum == lastAreas[1] ||
				// [EN] Second half of cycle check. / [RU] Вторая половина проверки цикла.
				curAreaNum == lastAreas[2] || curAreaNum == lastAreas[3] ) {
			// [EN] Warn about local routing minimum and stop optimizing. / [RU] Предупредить о локальном минимуме маршрута и прекратить оптимизацию.
			common->Warning( "idAASLocal::WalkPathToGoal: local routing minimum going from area %d to area %d", areaNum, goalAreaNum );
			break;
		}
	}

	// [EN] If the loop ended without a reachability (routing failed), return false. / [RU] Если цикл завершился без связи (маршрут не найден), вернуть false.
	if ( !reach ) {
		// [EN] No route. / [RU] Маршрута нет.
		return false;
	}

	// [EN] Interpret the selected reachability's travel type for the AI (walk off ledge / barrier jump / jump). / [RU] Истолковать travelType выбранной связи для ИИ (сход с уступа / прыжок через барьер / прыжок).
	switch( reach->travelType ) {
		// [EN] TFL_WALKOFFLEDGE: requires stepping/falling off a ledge. / [RU] TFL_WALKOFFLEDGE: требуется шаг/падение с уступа.
		case TFL_WALKOFFLEDGE:
			// [EN] Path type becomes walk-off-ledge. / [RU] Тип пути становится «сход с уступа».
			path.type = PATHTYPE_WALKOFFLEDGE;
			// [EN] Secondary goal = landing/end point of the ledge link. / [RU] Вторая цель = точка приземления/конца связи уступа.
			path.secondaryGoal = reach->end;
			// [EN] Expose chosen link. / [RU] Выдать выбранную связь.
			path.reachability = reach;
			break;
		// [EN] TFL_BARRIERJUMP: jump over/onto a barrier. / [RU] TFL_BARRIERJUMP: прыжок через/на барьер.
		case TFL_BARRIERJUMP:
			// [EN] Add barrier-jump path flag to the walk type. / [RU] Добавить флаг прыжка через барьер к типу ходьбы.
			path.type |= PATHTYPE_BARRIERJUMP;
			// [EN] Secondary goal = landing point behind the barrier. / [RU] Вторая цель = точка приземления за барьером.
			path.secondaryGoal = reach->end;
			// [EN] Store link. / [RU] Сохранить связь.
			path.reachability = reach;
			break;
		// [EN] TFL_JUMP: generic jump link. / [RU] TFL_JUMP: общая связь-прыжок.
		case TFL_JUMP:
			// [EN] Add jump path flag. / [RU] Добавить флаг прыжка.
			path.type |= PATHTYPE_JUMP;
			// [EN] Secondary goal = jump landing point. / [RU] Вторая цель = точка приземления прыжка.
			path.secondaryGoal = reach->end;
			// [EN] Store link. / [RU] Сохранить связь.
			path.reachability = reach;
			break;
		default:
			break;
	}

	// [EN] Path step valid (walk toward moveGoal / execute jump or ledge move). / [RU] Шаг пути действителен (идти к moveGoal / выполнить прыжок или сход с уступа).
	return true;
}

/*
====================
[EN] idAASLocal::FlyPathValid
     Original comment translation: "returns true if one can fly in a straight
     line between origin and goalOrigin". If no AAS file is loaded, reports the
     full segment valid (endPos=goalOrigin, endAreaNum=0). Otherwise performs
     file->Trace(trace, origin, goalOrigin) through the AAS space (a 3D trace
     between areas, not level collision), stores the trace endpoint in endPos
     and its last area in endAreaNum, and returns true only if the trace
     reached the end (fraction >= 1.0). goalAreaNum and travelFlags are
     accepted for interface symmetry but unused.
[RU] idAASLocal::FlyPathValid
     Перевод оригинального комментария: «возвращает true, если можно пролететь
     по прямой между origin и goalOrigin». Если файл AAS не загружен, сообщает
     весь отрезок допустимым (endPos=goalOrigin, endAreaNum=0). Иначе выполняет
     file->Trace(trace, origin, goalOrigin) через пространство AAS (3D-трасса
     между областями, не коллизия уровня), сохраняет конечную точку трассы в
     endPos и её последнюю область в endAreaNum и возвращает true только если
     трасса дошла до конца (fraction >= 1.0). goalAreaNum и travelFlags
     оставлены для симметрии интерфейса и не используются.
@param areaNum [EN] Start AAS area (unused directly; trace uses origin) / [RU] Стартовая AAS-область (напрямую не используется; трасса идёт из origin)
@param origin [EN] Flight start position / [RU] Стартовая позиция полёта
@param goalAreaNum [EN] Goal area (unused) / [RU] Целевая область (не используется)
@param goalOrigin [EN] Flight target position / [RU] Целевая позиция полёта
@param travelFlags [EN] Travel flags (unused) / [RU] Travel-флаги (не используются)
@param endPos [EN] Output trace endpoint / [RU] Выход: конечная точка трассы
@param endAreaNum [EN] Output last area reached by the trace / [RU] Выход: последняя достигнутая область трассы
@return [EN] true if the straight flight is unobstructed in AAS space / [RU] true если прямой полёт беспрепятственен в пространстве AAS
[EN] In the game: lets flying monsters (cherubs, lost souls) fly straight at
     the player/goal without passing through level geometry; it only validates
     a segment and returns the stop point on obstruction.
[RU] В игре: позволяет летающим монстрам (херувимы, души) лететь прямо к
     игроку/цели, не проходя сквозь геометрию уровня; только проверяет отрезок
     и возвращает точку остановки при препятствии.
====================
*/
/*
============
idAASLocal::FlyPathValid

  returns true if one can fly in a straight line between origin and goalOrigin
============
*/
bool idAASLocal::FlyPathValid( int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags, idVec3 &endPos, int &endAreaNum ) const {
	// [EN] Result of the AAS-space trace (endpos, fraction, lastAreaNum). / [RU] Результат трассы в пространстве AAS (endpos, fraction, lastAreaNum).
	aasTrace_t trace;

	// [EN] No AAS loaded: assume straight flight always valid. / [RU] AAS не загружен: считать прямой полёт всегда допустимым.
	if ( file == NULL ) {
		// [EN] Claim full flight to the goal. / [RU] Заявить весь полёт до цели.
		endPos = goalOrigin;
		// [EN] No area information. / [RU] Информации об области нет.
		endAreaNum = 0;
		// [EN] Valid. / [RU] Допустимо.
		return true;
	}

	// [EN] Trace the straight flight segment through AAS areas. / [RU] Трассировать прямой отрезок полёта через области AAS.
	file->Trace( trace, origin, goalOrigin );

	// [EN] Output point where the AAS trace stopped. / [RU] Выход: точка, где остановилась AAS-трасса.
	endPos = trace.endpos;
	// [EN] Output area containing the trace endpoint. / [RU] Выход: область, содержащая конец трассы.
	endAreaNum = trace.lastAreaNum;

	// [EN] Trace reached the destination (fraction 1.0): clear straight flight. / [RU] Трасса дошла до цели (fraction 1.0): прямой полёт свободен.
	if ( trace.fraction >= 1.0f ) {
		// [EN] Valid straight flight. / [RU] Прямой полёт допустим.
		return true;
	}

	// [EN] Trace stopped early (blocked by AAS geometry/void): invalid. / [RU] Трасса остановилась раньше (заблокирована геометрией/пустотой AAS): недопустимо.
	return false;
}

/*
====================
[EN] idAASLocal::SubSampleFlyPath
     Flying counterpart of SubSampleWalkPath: divides segment start..end into
     ~flyPathSampleDistance (8 units) samples, tests each point with
     FlyPathValid(areaNum, origin, 0, nextPoint, ...) and returns the furthest
     sample still reachable by a straight flight from origin, writing the last
     accepted area into endAreaNum. Has the same defensive maxFlyPathDistance
     consecutive-sample check. NOTE: SUBSAMPLE_FLY_PATH is 0, so this function
     has no callers in compiled code (dead code unless the macro is changed).
[RU] idAASLocal::SubSampleFlyPath
     Полётный аналог SubSampleWalkPath: делит отрезок start..end на выборки с
     шагом ~flyPathSampleDistance (8 единиц), проверяет каждую точку через
     FlyPathValid(areaNum, origin, 0, nextPoint, ...) и возвращает самую дальнюю
     выборку, всё ещё достижимую прямым полётом из origin, записывая область
     последней принятой точки в endAreaNum. Та же защитная проверка соседних
     выборок на maxFlyPathDistance. ВНИМАНИЕ: SUBSAMPLE_FLY_PATH == 0, поэтому
     в скомпилированном коде вызовов нет (мёртвый код, если не менять макрос).
@param areaNum [EN] Start area / [RU] Стартовая область
@param origin [EN] Real flying creature origin / [RU] Реальный origin летающего существа
@param start [EN] Segment start / [RU] Начало отрезка
@param end [EN] Segment end / [RU] Конец отрезка
@param travelFlags [EN] Travel flags passed to FlyPathValid / [RU] Travel-флаги для FlyPathValid
@param endAreaNum [EN] Output area of the last accepted sample / [RU] Выход: область последней принятой выборки
@return [EN] Furthest safe point on start..end / [RU] Самая дальняя безопасная точка на start..end
[EN] In the game: would smooth flying paths like walk subsampling, but is
     currently unused; it computes only a point, no world change.
[RU] В игре: должна была бы сглаживать полётные пути подобно пешей
     субдискретизации, но сейчас не используется; вычисляет только точку, мир
     не меняет.
====================
*/
/*
============
idAASLocal::SubSampleFlyPath
============
*/
idVec3 idAASLocal::SubSampleFlyPath( int areaNum, const idVec3 &origin, const idVec3 &start, const idVec3 &end, int travelFlags, int &endAreaNum ) const {
	// [EN] Loop index, sample count, temp area output. / [RU] Индекс цикла, число выборок, временный выход области.
	int i, numSamples, curAreaNum;
	// [EN] Direction, current/next sample points, scratch endpoint. / [RU] Направление, текущая/следующая точки выборки, вспомогательный конец.
	idVec3 dir, point, nextPoint, endPos;

	// [EN] Segment direction vector. / [RU] Вектор направления отрезка.
	dir = end - start;
	// [EN] Sample count along the segment (8-unit spacing + 1). / [RU] Число выборок вдоль отрезка (шаг 8 единиц + 1).
	numSamples = (int) (dir.Length() / flyPathSampleDistance) + 1;

	// [EN] Start point is the initial accepted position. / [RU] Начальная точка изначально принята.
	point = start;
	// [EN] Test intermediate points along the segment. / [RU] Проверять промежуточные точки вдоль отрезка.
	for ( i = 1; i < numSamples; i++ ) {
		// [EN] Interpolated point at i/numSamples. / [RU] Интерполированная точка при i/numSamples.
		nextPoint = start + dir * ((float) i / numSamples);
		// [EN] Defensive guard on sample spacing vs maxFlyPathDistance. / [RU] Защитная проверка шага выборки против maxFlyPathDistance.
		if ( (point - nextPoint).LengthSqr() > Square( maxFlyPathDistance ) ) {
			// [EN] Stop at previous accepted point. / [RU] Остановиться на предыдущей принятой точке.
			return point;
		}
		// [EN] Validate a straight flight from origin to nextPoint. / [RU] Проверить прямой полёт от origin к nextPoint.
		if ( !idAASLocal::FlyPathValid( areaNum, origin, 0, nextPoint, travelFlags, endPos, curAreaNum ) ) {
			// [EN] First blocked sample: return previous safe point. / [RU] Первая заблокированная выборка: вернуть предыдущую безопасную точку.
			return point;
		}
		// [EN] Accept the valid sample. / [RU] Принять допустимую выборку.
		point = nextPoint;
		// [EN] Remember the area of the accepted sample. / [RU] Запомнить область принятой выборки.
		endAreaNum = curAreaNum;
	}
	// [EN] Return the furthest accepted point. / [RU] Вернуть самую дальнюю принятую точку.
	return point;
}

/*
====================
[EN] idAASLocal::FlyPathToGoal
     Flying counterpart of WalkPathToGoal. Builds the next flying steering step
     toward goalOrigin using RouteToGoalArea and FlyPathValid. Original header
     FIXME translation: "don't stop optimizing on first failure ?".
     Behavior mirrors WalkPathToGoal with these differences:
       - loops up to maxFlyPathIterations (10) and uses maxFlyPathDistance;
       - straight-flight validation uses FlyPathValid(...) instead of
         WalkPathValid;
       - there is NO `travelType != TFL_WALK` break and NO post-loop switch to
         set jump/ledge path types, secondaryGoal or reachability: path.type
         stays PATHTYPE_WALK (0), secondaryGoal stays origin, reachability
         stays NULL; non-walk links are simply routed/returned as goals;
       - SUBSAMPLE_FLY_PATH is 0, so all SubSampleFlyPath(...) lines inside
         #if blocks are compiled out; when straight-flight checks fail or the
         next reach->start is too far, the function returns true immediately
         with the last chosen path.moveGoal (no subsampling).
       - On routing cycle (curAreaNum reappears among the last 4 areas) warns
         "idAASLocal::FlyPathToGoal: local routing minimum..." and breaks.
       - If no file or start area == goalAreaNum: moveGoal=goalOrigin, true.
     Like the walk version, local `reach` is tested after the loop and relies
     on RouteToGoalArea writing it.
[RU] idAASLocal::FlyPathToGoal
     Полётный аналог WalkPathToGoal. Строит следующий шаг полёта к goalOrigin
     через RouteToGoalArea и FlyPathValid. Перевод FIXME из оригинального
     заголовка: «не останавливать оптимизацию на первой ошибке?».
     Поведение повторяет WalkPathToGoal со следующими отличиями:
       - цикл до maxFlyPathIterations (10), используется maxFlyPathDistance;
       - проверка прямого полёта идёт через FlyPathValid(...), а не
         WalkPathValid;
       - НЕТ проверки `travelType != TFL_WALK` и НЕТ switch после цикла для
         типов прыжков/уступов: path.type остаётся PATHTYPE_WALK (0),
         secondaryGoal остаётся origin, reachability остаётся NULL; не-пешие
         связи просто маршрутизируются/выдаются как цели;
       - SUBSAMPLE_FLY_PATH == 0, поэтому все строки SubSampleFlyPath(...)
         внутри блоков #if отключены при компиляции; при неудаче проверки
         прямого полёта или слишком далёком reach->start функция сразу
         возвращает true с последним выбранным path.moveGoal (без
         субдискретизации);
       - при цикле маршрута (curAreaNum повторяется среди последних 4
         областей) выводится предупреждение "idAASLocal::FlyPathToGoal: local
         routing minimum..." и break;
       - если файла нет или стартовая область == goalAreaNum: moveGoal=
         goalOrigin, true.
     Как и в пешей версии, локальный `reach` проверяется после цикла и
     полагается на то, что RouteToGoalArea его запишет.
@param path [EN] Output flying path step / [RU] Выход: шаг полётного пути
@param areaNum [EN] Start area / [RU] Стартовая область
@param origin [EN] Start position / [RU] Стартовая позиция
@param goalAreaNum [EN] Goal area / [RU] Целевая область
@param goalOrigin [EN] Goal position / [RU] Целевая позиция
@param travelFlags [EN] Travel flags / [RU] Travel-флаги
@return [EN] true if a path step was produced, false if no route / [RU] true если шаг построен, false если маршрута нет
[EN] In the game: guides flying monsters (and other AAS flyers) toward the
     player/goals; only produces the steering goal and validity result, not
     movement or world changes.
[RU] В игре: ведёт летающих монстров (и других летунов AAS) к игроку/целям;
     только выдаёт цель управления и результат проверки, не движение и не
     изменение мира.
====================
*/
/*
============
idAASLocal::FlyPathToGoal

  FIXME: don't stop optimizing on first failure ?
============
*/
bool idAASLocal::FlyPathToGoal( aasPath_t &path, int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags ) const {
	// [EN] Loop counter, routing time output, current area, 4-area ring, last accepted area. / [RU] Счётчик цикла, выход времени маршрута, текущая область, кольцо 4 областей, последняя принятая область.
	int i, travelTime, curAreaNum, lastAreas[4], lastAreaIndex, endAreaNum;
	// [EN] Reachability returned by RouteToGoalArea. / [RU] Связь reachability из RouteToGoalArea.
	idReachability *reach;
	// [EN] Scratch output endpoint for FlyPathValid. / [RU] Вспомогательный конец для FlyPathValid.
	idVec3 endPos;

	// [EN] Default path type walk (even for flying routes in original code). / [RU] Тип пути по умолчанию — ходьба (даже для полётных маршрутов в оригинале).
	path.type = PATHTYPE_WALK;
	// [EN] Initial move goal is the origin. / [RU] Начальная цель движения — origin.
	path.moveGoal = origin;
	// [EN] Initial move area is the start area. / [RU] Начальная область движения — стартовая область.
	path.moveAreaNum = areaNum;
	// [EN] Secondary goal initially origin (never changed in this function). / [RU] Вторая цель изначально origin (в этой функции не меняется).
	path.secondaryGoal = origin;
	// [EN] No reachability stored (never changed in this function). / [RU] Связь не сохраняется (в этой функции не меняется).
	path.reachability = NULL;

	// [EN] No AAS or already in goal area: direct goal valid. / [RU] Нет AAS или уже в целевой области: прямая цель допустима.
	if ( file == NULL || areaNum == goalAreaNum ) {
		// [EN] Fly straight to the goal origin. / [RU] Лететь прямо в origin цели.
		path.moveGoal = goalOrigin;
		// [EN] Success. / [RU] Успех.
		return true;
	}

	// [EN] Initialize the recent-area ring to the start area. / [RU] Инициализировать кольцо последних областей стартовой областью.
	lastAreas[0] = lastAreas[1] = lastAreas[2] = lastAreas[3] = areaNum;
	// [EN] Ring write index. / [RU] Индекс записи кольца.
	lastAreaIndex = 0;

	// [EN] Current routing area starts at areaNum. / [RU] Текущая область маршрута начинается с areaNum.
	curAreaNum = areaNum;

	// [EN] Up to maxFlyPathIterations (10) routing steps. / [RU] До maxFlyPathIterations (10) шагов маршрута.
	for ( i = 0; i < maxFlyPathIterations; i++ ) {

		// [EN] Request next reachability from curAreaNum toward goalAreaNum. / [RU] Запросить следующую связь из curAreaNum к goalAreaNum.
		if ( !idAASLocal::RouteToGoalArea( curAreaNum, path.moveGoal, goalAreaNum, travelFlags, travelTime, &reach ) ) {
			// [EN] No route: leave loop. / [RU] Маршрута нет: выйти из цикла.
			break;
		}

		// [EN] NULL link: fail (original behavior). / [RU] Связь NULL: отказ (поведение оригинала).
		if ( !reach ) {
			// [EN] No path. / [RU] Пути нет.
			return false;
		}

		// [EN] Existing comment translation: "no need to check through the first area" - straightening checks begin after leaving the start area. / [RU] Перевод существующего комментария: «не нужно проверять первую область» — проверки спрямления начинаются после выхода из стартовой области.
		// no need to check through the first area
		// [EN] Only straighten after the first area. / [RU] Спрямлять только после первой области.
		if ( areaNum != curAreaNum ) {
			// [EN] Next link start farther than maxFlyPathDistance (500) from origin? / [RU] Начало следующей связи дальше maxFlyPathDistance (500) от origin?
			if ( (reach->start - origin).LengthSqr() > Square( maxFlyPathDistance ) ) {
#if SUBSAMPLE_FLY_PATH
				// [EN] SubSampleFlyPath call is inside #if SUBSAMPLE_FLY_PATH (currently 0 -> compiled out). / [RU] Вызов SubSampleFlyPath внутри #if SUBSAMPLE_FLY_PATH (сейчас 0 -> отключён при компиляции).
				path.moveGoal = SubSampleFlyPath( areaNum, origin, path.moveGoal, reach->start, travelFlags, path.moveAreaNum );
#endif
				// [EN] Stop optimizing due to lookahead limit and return current path. / [RU] Прекратить оптимизацию по лимиту упреждения и вернуть текущий путь.
				return true;
			}

			// [EN] If straight flight to reach->start fails: (disabled subsample) return current path. / [RU] Если прямой полёт к reach->start не проходит: (субдискретизация отключена) вернуть текущий путь.
			if ( !idAASLocal::FlyPathValid( areaNum, origin, 0, reach->start, travelFlags, endPos, endAreaNum ) ) {
#if SUBSAMPLE_FLY_PATH
				// [EN] SubSampleFlyPath call compiled out (SUBSAMPLE_FLY_PATH == 0). / [RU] Вызов SubSampleFlyPath отключён при компиляции (SUBSAMPLE_FLY_PATH == 0).
				path.moveGoal = SubSampleFlyPath( areaNum, origin, path.moveGoal, reach->start, travelFlags, path.moveAreaNum );
#endif
				// [EN] Return current path. / [RU] Вернуть текущий путь.
				return true;
			}
		}

		// [EN] Aim for the start of the link. / [RU] Целиться в начало связи.
		path.moveGoal = reach->start;
		// [EN] Area of that point is the current area. / [RU] Область этой точки — текущая область.
		path.moveAreaNum = curAreaNum;

		// [EN] Can the flyer reach reach->end by straight flight? If not, keep start goal and return. / [RU] Может ли летун по прямой достичь reach->end? Если нет — оставить целью начало и вернуть.
		if ( !idAASLocal::FlyPathValid( areaNum, origin, 0, reach->end, travelFlags, endPos, endAreaNum ) ) {
			// [EN] Return with the previous goal (reach->start). / [RU] Вернуть с предыдущей целью (reach->start).
			return true;
		}

		// [EN] Link end is straight-flight reachable: aim for its end. / [RU] Конец связи достижим прямым полётом: целиться в его конец.
		path.moveGoal = reach->end;
		// [EN] Move area becomes the link's destination area. / [RU] Область движения становится целевой областью связи.
		path.moveAreaNum = reach->toAreaNum;

		// [EN] Entered the goal area. / [RU] Вошли в целевую область.
		if ( reach->toAreaNum == goalAreaNum ) {
			// [EN] Can the flyer reach the exact goalOrigin directly? / [RU] Может ли летун напрямую достичь точной goalOrigin?
			if ( !idAASLocal::FlyPathValid( areaNum, origin, 0, goalOrigin, travelFlags, endPos, endAreaNum ) ) {
#if SUBSAMPLE_FLY_PATH
				// [EN] SubSampleFlyPath call compiled out (SUBSAMPLE_FLY_PATH == 0). / [RU] Вызов SubSampleFlyPath отключён (SUBSAMPLE_FLY_PATH == 0).
				path.moveGoal = SubSampleFlyPath( areaNum, origin, path.moveGoal, goalOrigin, travelFlags, path.moveAreaNum );
#endif
				// [EN] Return path toward goal area entry (reach->end stays moveGoal). / [RU] Вернуть путь к входу в целевую область (moveGoal остаётся reach->end).
				return true;
			}
			// [EN] Exact goal origin is straight-flight reachable. / [RU] Точная цель достижима прямым полётом.
			path.moveGoal = goalOrigin;
			// [EN] Mark goal area. / [RU] Отметить целевую область.
			path.moveAreaNum = goalAreaNum;
			// [EN] Finished with exact goal. / [RU] Завершено с точной целью.
			return true;
		}

		// [EN] Record current area in the recent-area ring. / [RU] Записать текущую область в кольцо последних областей.
		lastAreas[lastAreaIndex] = curAreaNum;
		// [EN] Advance ring index modulo 4. / [RU] Продвинуть индекс кольца по модулю 4.
		lastAreaIndex = ( lastAreaIndex + 1 ) & 3;

		// [EN] Advance to destination area. / [RU] Перейти к целевой области.
		curAreaNum = reach->toAreaNum;

		// [EN] Check whether the new area repeats among the last four. / [RU] Проверить, повторяется ли новая область среди последних четырёх.
		if ( curAreaNum == lastAreas[0] || curAreaNum == lastAreas[1] ||
				// [EN] Second half of the cycle check. / [RU] Вторая половина проверки цикла.
				curAreaNum == lastAreas[2] || curAreaNum == lastAreas[3] ) {
			// [EN] Log routing cycle warning (local minimum). / [RU] Вывести предупреждение о цикле маршрута (локальный минимум).
			common->Warning( "idAASLocal::FlyPathToGoal: local routing minimum going from area %d to area %d", areaNum, goalAreaNum );
			// [EN] Stop routing loop. / [RU] Остановить цикл маршрутизации.
			break;
		}
	}

	// [EN] No reachability selected (routing failed): return false. / [RU] Связь не выбрана (маршрут не найден): вернуть false.
	if ( !reach ) {
		// [EN] No flying route. / [RU] Полётного маршрута нет.
		return false;
	}

	// [EN] Flying path step produced. / [RU] Шаг полётного пути построен.
	return true;
}

/*
====================
[EN] wallEdge_t: temporary record used while sorting wall edges into linked
     sequences: signed edge index, its two directed vertex numbers and a pointer
     to the next edge in the same continuous wall sequence.
[RU] wallEdge_t: временная запись для сортировки рёбер стен в связанные
     последовательности: знаковый индекс ребра, два направленных номера вершин
     и указатель на следующее ребро той же непрерывной последовательности.
====================
*/
typedef struct wallEdge_s {
	// [EN] edgeNum: signed AAS edge index (sign selects orientation). / [RU] edgeNum: знаковый индекс ребра AAS (знак задаёт ориентацию).
	int					edgeNum;
	// [EN] verts[2]: directed start/end vertex numbers of the edge (from GetEdgeVertexNumbers). / [RU] verts[2]: направленные номера начальной/конечной вершин ребра (из GetEdgeVertexNumbers).
	int					verts[2];
	// [EN] next: next edge in the merged continuous wall chain. / [RU] next: следующее ребро в объединённой непрерывной цепочке стены.
	struct wallEdge_s *	next;
} wallEdge_t;

/*
====================
[EN] idAASLocal::SortWallEdges
     Sorts an array of signed AAS edge indices (produced by GetWallEdges) into
     continuous wall sequences: edges whose end vertex equals the next edge's
     start vertex are linked in order. Uses alloca16 arrays of wallEdge_t and
     per-sequence first/last pointers (temporary stack storage). Initially each
     edge is its own sequence; the outer loop repeatedly scans pairs of
     sequences and merges (a) when first[i].verts[0] == last[j].verts[1]
     (append sequence i after j: last[j]->next = first[i]; first[i]=first[j]);
     or (b) when last[i].verts[1] == first[j].verts[0] (append j after i:
     last[i]->next = first[j]). After a merge the array shrinks by one (shifting
     sequenceFirst/Last), numSequences-- and i restarts from -1 so all pairs are
     rechecked. Finally walks every remaining sequence and writes its edgeNum
     values back into edges[] in chain order.
     Original quirks/limitations: vertex orientation must match (edge end to
     next edge start); in merge case (b) sequenceLast[i] is NOT updated to
     sequenceLast[j], so the tracked tail of that merged chain stays stale for
     later merges; closed loops may not be chained into one ring; alloca16 stack
     usage grows with numEdges.
[RU] idAASLocal::SortWallEdges
     Сортирует массив знаковых индексов рёбер AAS (из GetWallEdges) в
     непрерывные последовательности стен: рёбра, у которых конечная вершина
     совпадает с начальной вершиной следующего, сцепляются по порядку.
     Использует alloca16-массивы wallEdge_t и указатели first/last на
     последовательность (временная память в стеке). Изначально каждое ребро —
     своя последовательность; внешний цикл многократно перебирает пары и
     объединяет: (a) при first[i].verts[0] == last[j].verts[1] (дописать i после
     j: last[j]->next = first[i]; first[i]=first[j]); либо (b) при
     last[i].verts[1] == first[j].verts[0] (дописать j после i:
     last[i]->next = first[j]). После слияния массив сжимается на один
     (сдвиг sequenceFirst/Last), numSequences-- и i начинается заново с -1,
     чтобы перепроверить все пары. В конце каждая оставшаяся последовательность
     обходится, и её edgeNum пишутся обратно в edges[] по порядку цепочки.
     Особенности/ограничения оригинала: ориентация вершин должна совпадать
     (конец ребра — начало следующего); в случае слияния (b) sequenceLast[i] НЕ
     обновляется на sequenceLast[j], поэтому отслеживаемый хвост цепочки
     остаётся устаревшим для следующих слияний; замкнутые петли могут не
     сцепиться в одно кольцо; расход стека alloca16 растёт с numEdges.
@param edges [EN] In/out array of signed AAS edge indices (length numEdges) / [RU] Вход/выход: массив знаковых индексов рёбер AAS (длина numEdges)
@param numEdges [EN] Number of edges in the array / [RU] Число рёбер в массиве
@return [EN] Nothing (reorders edges[] in place) / [RU] Ничего (переставляет edges[] на месте)
[EN] In the game: orders AAS wall edges so dynamic obstacle avoidance can
     build a continuous wall strip around rooms/corners; this keeps wide
     monsters from scraping through corners while chasing the player. It only
     reorders navigation data.
[RU] В игре: упорядочивает рёбра стен AAS, чтобы динамический обход
     препятствий строил непрерывную полосу стен вокруг комнат/углов; это не
     даёт широким монстрам «протискиваться» сквозь углы при погоне за игроком.
     Функция лишь переставляет навигационные данные.
====================
*/
/*
============
idAASLocal::SortWallEdges
============
*/
void idAASLocal::SortWallEdges( int *edges, int numEdges ) const {
	// [EN] Outer/inner loop counters and number of remaining sequences. / [RU] Счётчики внешнего/внутреннего циклов и число оставшихся последовательностей.
	int i, j, k, numSequences;
	// [EN] First/last pointers for each sequence and working edge records. / [RU] Указатели первого/последнего элемента каждой последовательности и рабочие записи рёбер.
	wallEdge_t **sequenceFirst, **sequenceLast, *wallEdges, *wallEdge;

	// [EN] Stack-allocate numEdges wall-edge records. / [RU] Выделить в стеке numEdges записей рёбер стен.
	wallEdges = (wallEdge_t *) _alloca16( numEdges * sizeof( wallEdge_t ) );
	// [EN] Stack-allocate first-pointer array (one per edge/sequence). / [RU] Выделить в стеке массив первых указателей (по одному на ребро/последовательность).
	sequenceFirst = (wallEdge_t **)_alloca16( numEdges * sizeof( wallEdge_t * ) );
	// [EN] Stack-allocate last-pointer array. / [RU] Выделить в стеке массив последних указателей.
	sequenceLast = (wallEdge_t **)_alloca16( numEdges * sizeof( wallEdge_t * ) );

	// [EN] Initialize one singleton sequence per input edge. / [RU] Инициализировать по одной одиночной последовательности на каждое входное ребро.
	for ( i = 0; i < numEdges; i++ ) {
		// [EN] Store signed edge index. / [RU] Сохранить знаковый индекс ребра.
		wallEdges[i].edgeNum = edges[i];
		// [EN] Get directed start/end vertex numbers for this signed edge. / [RU] Получить направленные номера начальной/конечной вершин этого знакового ребра.
		GetEdgeVertexNumbers( edges[i], wallEdges[i].verts );
		// [EN] No successor yet. / [RU] Продолжения пока нет.
		wallEdges[i].next = NULL;
		// [EN] Sequence starts at this edge. / [RU] Последовательность начинается с этого ребра.
		sequenceFirst[i] = &wallEdges[i];
		// [EN] Sequence ends at this edge. / [RU] Последовательность заканчивается на этом ребре.
		sequenceLast[i] = &wallEdges[i];
	}
	// [EN] Initially numEdges independent sequences. / [RU] Изначально numEdges независимых последовательностей.
	numSequences = numEdges;

	// [EN] Repeatedly try to merge sequences until no pair can be joined. / [RU] Повторять попытки слияния последовательностей, пока пары можно соединять.
	for ( i = 0; i < numSequences; i++ ) {
		// [EN] Compare sequence i with every later sequence j. / [RU] Сравнивать последовательность i с каждой следующей j.
		for ( j = i+1; j < numSequences; j++ ) {
			// [EN] Case A: sequence j's last edge ends at the same vertex where sequence i's first edge starts (chain j -> i). / [RU] Случай A: последнее ребро последовательности j заканчивается в той же вершине, где начинается первое ребро i (цепочка j -> i).
			if ( sequenceFirst[i]->verts[0] == sequenceLast[j]->verts[1] ) {
				// [EN] Link j's tail to i's head. / [RU] Связать хвост j с головой i.
				sequenceLast[j]->next = sequenceFirst[i];
				// [EN] Merged sequence now starts at first[j] (tail remains last[i]). / [RU] Объединённая последовательность теперь начинается с first[j] (хвост остаётся last[i]).
				sequenceFirst[i] = sequenceFirst[j];
				// [EN] Merged: stop scanning j for this i (remaining cleanup below). / [RU] Объединено: прекратить перебор j для этого i (ниже очистка массива).
				break;
			}
			// [EN] Case B: sequence i's last edge ends where sequence j's first edge starts (chain i -> j). / [RU] Случай B: последнее ребро i заканчивается там, где начинается первое ребро j (цепочка i -> j).
			if ( sequenceLast[i]->verts[1] == sequenceFirst[j]->verts[0] ) {
				// [EN] Link i's tail to j's head. NOTE: sequenceLast[i] is not updated to last[j] (original quirk). / [RU] Связать хвост i с головой j. ВНИМАНИЕ: sequenceLast[i] не обновляется на last[j] (особенность оригинала).
				sequenceLast[i]->next = sequenceFirst[j];
				// [EN] Merged: break inner loop. / [RU] Объединено: выйти из внутреннего цикла.
				break;
			}
		}
		// [EN] A merge happened for this i if j stopped before numSequences. / [RU] Слияние для этого i произошло, если j остановился раньше numSequences.
		if ( j < numSequences ) {
			// [EN] One fewer sequence remains. / [RU] Осталась на одну последовательность меньше.
			numSequences--;
			// [EN] Shift sequences after the removed slot j left by one. / [RU] Сдвинуть последовательности после удалённого слота j на одну влево.
			for ( k = j; k < numSequences; k++ ) {
				// [EN] Move next first-pointer down. / [RU] Сдвинуть следующий указатель начала вниз.
				sequenceFirst[k] = sequenceFirst[k+1];
				// [EN] Move next last-pointer down. / [RU] Сдвинуть следующий указатель конца вниз.
				sequenceLast[k] = sequenceLast[k+1];
			}
			// [EN] Restart outer scan from the beginning (i becomes 0 on next iteration) after a merge. / [RU] Перезапустить внешний просмотр с начала (i станет 0 на следующей итерации) после слияния.
			i = -1;
		}
	}

	// [EN] Output write index. / [RU] Индекс записи результата.
	k = 0;
	// [EN] Visit each remaining wall sequence. / [RU] Обойти каждую оставшуюся последовательность стен.
	for ( i = 0; i < numSequences; i++ ) {
		// [EN] Walk the linked chain from its first edge to the end. / [RU] Пройти связанную цепочку от первого ребра до конца.
		for ( wallEdge = sequenceFirst[i]; wallEdge; wallEdge = wallEdge->next ) {
			// [EN] Copy its signed edge number into the output array in chain order. / [RU] Скопировать знаковый номер ребра в выходной массив в порядке цепочки.
			edges[k++] = wallEdge->edgeNum;
		}
	}
}

/*
====================
[EN] idAASLocal::GetWallEdges
     Collects signed AAS edge indices that form solid walls around an area and
     nearby reachable areas inside `bounds` (BFS). Returns the number of edges
     written (up to maxEdges):
       - Returns 0 if no AAS file.
       - Stack-allocates a visited-byte array (zeroed) and an area queue sized
         by file->GetNumAreas() (alloca16; stack memory proportional to map
         area count).
       - Starts BFS at areaNum; for each dequeued area and each of its faces:
         only FACE_FLOOR faces are considered. For every edge of a floor face:
           * skip if the same absolute edge (abs(edge1Num)) is used by another
             FACE_FLOOR face of the same area (interior floor edge, not a wall);
           * skip if any reachability of the area whose travelType matches
             travelFlags uses this absolute edge (portal/step edge, not a
             wall);
           * skip if the signed edge1Num is already in edges[] (duplicate);
           * otherwise append edge1Num and stop early when numEdges reaches
             maxEdges.
       - After scanning an area, all reachabilities whose travelType matches
         travelFlags enqueue destination areas that are not yet visited and
         whose area bounds intersect the search `bounds`.
     Note edges are appended with the signed orientation read from the face;
     duplicate detection compares signed values while wall/portal checks use
     abs(edge). Callers (AI dynamic obstacle avoidance) pass a bounds around
     the monster's area and then SortWallEdges to chain them into wall strips.
[RU] idAASLocal::GetWallEdges
     Собирает знаковые индексы рёбер AAS, образующих сплошные стены вокруг
     области и соседних достижимых областей в пределах `bounds` (BFS).
     Возвращает число записанных рёбер (не более maxEdges):
       - Возвращает 0, если файла AAS нет.
       - В стеке (alloca16) выделяет массив посещённых байт (обнулённый) и
         очередь областей размером file->GetNumAreas() (память стека
         пропорциональна числу областей карты).
       - Запускает BFS из areaNum; для каждой извлечённой области и каждой её
         грани: рассматриваются только грани FACE_FLOOR. Для каждого ребра
         грани пола:
           * пропустить, если то же абсолютное ребро (abs(edge1Num))
             используется другой гранью FACE_FLOOR той же области (внутреннее
             ребро пола, не стена);
           * пропустить, если какая-либо связь reachability области с
             travelType по travelFlags использует это абсолютное ребро (ребро-
             портал/ступень, не стена);
           * пропустить, если знаковый edge1Num уже есть в edges[] (дубликат);
           * иначе добавить edge1Num и досрочно выйти, когда numEdges достигнет
             maxEdges.
       - После обхода граней области все связи reachability с travelType по
         travelFlags ставят в очередь целевые области, ещё не посещённые и чьи
         bounds пересекаются с искомыми `bounds`.
     Примечание: рёбра добавляются со знаковой ориентацией из грани; проверка
     дубликатов сравнивает знаковые значения, а проверки стен/порталов — abs.
     Вызывающие (динамический обход препятствий ИИ) передают bounds вокруг
     области монстра и затем SortWallEdges для склейки в полосы стен.
@param areaNum [EN] Starting AAS area containing the AI / [RU] Стартовая AAS-область с ИИ
@param bounds [EN] World bounds limiting which neighboring areas are searched / [RU] Мировые границы, ограничивающие поиск соседних областей
@param travelFlags [EN] Reachability travel flags that connect searchable areas (e.g. TFL_WALK) / [RU] Travel-флаги связей для обхода областей (например TFL_WALK)
@param edges [EN] Output array receiving signed edge indices (capacity maxEdges) / [RU] Выходной массив знаковых индексов рёбер (ёмкость maxEdges)
@param maxEdges [EN] Maximum number of edges to write / [RU] Максимальное число записываемых рёбер
@return [EN] Number of wall edges written / [RU] Число записанных рёбер стен
[EN] In the game: used by monster dynamic obstacle avoidance to know where AAS
     walls are so it can route wide monsters around corners instead of letting
     them clip into geometry while chasing the player. It only gathers
     navigation geometry, no world change.
[RU] В игре: используется динамическим обходом препятствий монстров, чтобы
     знать, где стены AAS, и вести широких монстров вокруг углов, не давая им
     врезаться в геометрию при погоне за игроком. Только собирает навигационную
     геометрию, мир не меняет.
====================
*/
/*
============
idAASLocal::GetWallEdges
============
*/
int idAASLocal::GetWallEdges( int areaNum, const idBounds &bounds, int travelFlags, int *edges, int maxEdges ) const {
	// [EN] Loop counters, face/edge indices (signed and absolute), edge count. / [RU] Счётчики циклов, индексы граней/рёбер (знаковые и абсолютные), число рёбер.
	int i, j, k, l, face1Num, face2Num, edge1Num, edge2Num, numEdges, absEdge1Num;
	// [EN] BFS queue of areas, current area and queue front/back indices. / [RU] Очередь BFS областей, текущая область и индексы начала/конца очереди.
	int *areaQueue, curArea, queueStart, queueEnd;
	// [EN] Per-area visited flags (byte array on stack). / [RU] Флаги посещения областей (байтовый массив в стеке).
	byte *areasVisited;
	// [EN] Current area record. / [RU] Текущая запись области.
	const aasArea_t *area;
	// [EN] First (floor) face and comparison face records. / [RU] Записи первой (пол) грани и сравниваемой грани.
	const aasFace_t *face1, *face2;
	// [EN] Reachability iterator over an area's links. / [RU] Итератор связей reachability области.
	idReachability *reach;

	// [EN] No AAS file: no wall edges. / [RU] Файла AAS нет: рёбер стен нет.
	if ( !file ) {
		// [EN] Return zero edges. / [RU] Вернуть ноль рёбер.
		return 0;
	}

	// [EN] Edges collected so far. / [RU] Собрано рёбер на данный момент.
	numEdges = 0;

	// [EN] Stack-allocate one visited byte per AAS area. / [RU] Выделить в стеке по одному байту посещения на область AAS.
	areasVisited = (byte *) _alloca16( file->GetNumAreas() );
	// [EN] Clear all visited flags (all areas unvisited). / [RU] Очистить все флаги посещения (все области не посещены).
	memset( areasVisited, 0, file->GetNumAreas() * sizeof( byte ) );
	// [EN] Stack-allocate BFS queue capable of holding every area once. / [RU] Выделить в стеке очередь BFS, вмещающую каждую область по разу.
	areaQueue = (int *) _alloca16( file->GetNumAreas() * sizeof( int ) );

	// [EN] Queue front index -1 so the first increment reads slot 0. / [RU] Индекс начала очереди -1, чтобы первое увеличение прочитало слот 0.
	queueStart = -1;
	// [EN] Queue back index 0 (one item will be inserted). / [RU] Индекс конца очереди 0 (будет вставлен один элемент).
	queueEnd = 0;
	// [EN] Enqueue the starting area. / [RU] Поставить стартовую область в очередь.
	areaQueue[0] = areaNum;
	// [EN] Mark starting area visited. / [RU] Пометить стартовую область посещённой.
	areasVisited[areaNum] = true;

	// [EN] BFS loop over all reachable areas inside bounds. / [RU] Цикл BFS по всем достижимым областям в пределах bounds.
	for ( curArea = areaNum; queueStart < queueEnd; curArea = areaQueue[++queueStart] ) {

		// [EN] Get current area record. / [RU] Получить запись текущей области.
		area = &file->GetArea( curArea );

		// [EN] Scan every face of the area for floor faces. / [RU] Просмотреть каждую грань области в поисках граней пола.
		for ( i = 0; i < area->numFaces; i++ ) {
			// [EN] Face index (signed). / [RU] Индекс грани (знаковый).
			face1Num = file->GetFaceIndex( area->firstFace + i );
			// [EN] Face record by absolute index. / [RU] Запись грани по модулю индекса.
			face1 = &file->GetFace( abs(face1Num) );

			// [EN] Only floor faces contribute wall boundaries. / [RU] Границы стен дают только грани пола.
			if ( !(face1->flags & FACE_FLOOR ) ) {
				// [EN] Skip non-floor face. / [RU] Пропустить не-пол.
				continue;
			}

			// [EN] Scan each edge of this floor face. / [RU] Просмотреть каждое ребро этой грани пола.
			for ( j = 0; j < face1->numEdges; j++ ) {
				// [EN] Signed edge index from the face. / [RU] Знаковый индекс ребра из грани.
				edge1Num = file->GetEdgeIndex( face1->firstEdge + j );
				// [EN] Absolute edge index for undirected comparisons. / [RU] Абсолютный индекс ребра для сравнений без учёта направления.
				absEdge1Num = abs( edge1Num );

				// [EN] Existing comment translation: "test if the edge is shared by another floor face of this area" - interior floor edges are not walls. / [RU] Перевод существующего комментария: «проверить, общее ли это ребро с другой гранью пола этой области» — внутренние рёбра пола не являются стенами.
				// test if the edge is shared by another floor face of this area
				// [EN] Compare against every other face of the same area. / [RU] Сравнить с каждой другой гранью той же области.
				for ( k = 0; k < area->numFaces; k++ ) {
					// [EN] Skip the face itself. / [RU] Пропустить саму грань.
					if ( k == i ) {
						// [EN] Next comparison face. / [RU] Следующая сравниваемая грань.
						continue;
					}
					// [EN] Other face index. / [RU] Индекс другой грани.
					face2Num = file->GetFaceIndex( area->firstFace + k );
					// [EN] Other face record. / [RU] Запись другой грани.
					face2 = &file->GetFace( abs(face2Num) );

					// [EN] Only other floor faces matter for sharing. / [RU] Для общего ребра важны только другие грани пола.
					if ( !(face2->flags & FACE_FLOOR ) ) {
						// [EN] Skip non-floor comparison face. / [RU] Пропустить не-пол.
						continue;
					}

					// [EN] Look for the same absolute edge among face2's edges. / [RU] Искать то же абсолютное ребро среди рёбер face2.
					for ( l = 0; l < face2->numEdges; l++ ) {
						// [EN] Absolute edge index of face2. / [RU] Абсолютный индекс ребра face2.
						edge2Num = abs( file->GetEdgeIndex( face2->firstEdge + l ) );
						// [EN] Same physical edge found. / [RU] Найдено то же физическое ребро.
						if ( edge2Num == absEdge1Num ) {
							// [EN] Stop searching face2. / [RU] Прекратить поиск по face2.
							break;
						}
					}
					// [EN] l < face2->numEdges means the edge was found in another floor face: interior edge. / [RU] l < face2->numEdges означает, что ребро найдено в другой грани пола: внутреннее ребро.
					if ( l < face2->numEdges ) {
						// [EN] Stop scanning more faces: this edge is interior. / [RU] Прекратить просмотр граней: это внутреннее ребро.
						break;
					}
				}
				// [EN] k < area->numFaces means a shared floor face was found: skip this edge. / [RU] k < area->numFaces значит найдена общая грань пола: пропустить это ребро.
				if ( k < area->numFaces ) {
					// [EN] Not a wall edge. / [RU] Это не ребро стены.
					continue;
				}

				// [EN] Existing comment translation: "test if the edge is used by a reachability" - links between areas are portals/steps, not walls. / [RU] Перевод существующего комментария: «проверить, используется ли ребро связью reachability» — связи между областями являются порталами/ступенями, а не стенами.
				// test if the edge is used by a reachability
				// [EN] Scan reachabilities leaving the area. / [RU] Перебрать связи reachability, выходящие из области.
				for ( reach = area->reach; reach; reach = reach->next ) {
					// [EN] Reachability relevant for requested travel flags? / [RU] Связь относится к запрошенным travel-флагам?
					if ( reach->travelType & travelFlags ) {
						// [EN] Same edge used by a matching reachability? / [RU] То же ребро используется подходящей связью?
						if ( reach->edgeNum == absEdge1Num ) {
							// [EN] Found: stop search. / [RU] Найдено: прекратить поиск.
							break;
						}
					}
				}
				// [EN] Reachability still non-NULL means the edge is a portal for travelFlags: skip as wall. / [RU] Reachability всё ещё не NULL — ребро является порталом для travelFlags: пропустить как стену.
				if ( reach ) {
					// [EN] Skip portal edge. / [RU] Пропустить ребро-портал.
					continue;
				}

				// [EN] Existing comment translation: "test if the edge is already in the list" - avoid duplicates across visited areas. / [RU] Перевод существующего комментария: «проверить, есть ли ребро уже в списке» — избегаем дубликатов между посещёнными областями.
				// test if the edge is already in the list
				// [EN] Linear search in already collected edges. / [RU] Линейный поиск среди уже собранных рёбер.
				for ( k = 0; k < numEdges; k++ ) {
					// [EN] Signed edge index already present? / [RU] Знаковый индекс ребра уже присутствует?
					if ( edge1Num == edges[k] ) {
						// [EN] Duplicate found. / [RU] Найден дубликат.
						break;
					}
				}
				// [EN] Already listed: skip. / [RU] Уже в списке: пропустить.
				if ( k < numEdges ) {
					// [EN] Next edge. / [RU] Следующее ребро.
					continue;
				}

				// [EN] Existing comment translation: "add the edge to the list". / [RU] Перевод существующего комментария: «добавить ребро в список».
				// add the edge to the list
				// [EN] Append signed edge index and increment count. / [RU] Добавить знаковый индекс ребра и увеличить счётчик.
				edges[numEdges++] = edge1Num;
				// [EN] Output buffer full? / [RU] Выходной буфер заполнен?
				if ( numEdges >= maxEdges ) {
					// [EN] Return the collected count early (capacity reached). / [RU] Досрочно вернуть число собранных рёбер (достигнута ёмкость).
					return numEdges;
				}
			}
		}

		// [EN] Existing comment translation: "add new areas to the queue" - expand BFS through reachabilities matching travelFlags. / [RU] Перевод существующего комментария: «добавить новые области в очередь» — расширяем BFS по связям, подходящим под travelFlags.
		// add new areas to the queue
		// [EN] Iterate reachabilities of the current area. / [RU] Перебрать связи текущей области.
		for ( reach = area->reach; reach; reach = reach->next ) {
			// [EN] Only links allowed by requested travelFlags. / [RU] Только связи, разрешённые travelFlags.
			if ( reach->travelType & travelFlags ) {
				// [EN] Existing comment translation: "if the area the reachability leads to hasn't been visited yet and the area bounds touch the search bounds". / [RU] Перевод существующего комментария: «если область, в которую ведёт связь, ещё не посещена и её границы касаются границ поиска».
				// if the area the reachability leads to hasn't been visited yet and the area bounds touch the search bounds
				// [EN] Enqueue destination area if unvisited and intersecting search bounds. / [RU] Поставить целевую область в очередь, если она не посещена и пересекает bounds поиска.
				if ( !areasVisited[reach->toAreaNum] && bounds.IntersectsBounds( file->GetArea( reach->toAreaNum ).bounds ) ) {
					// [EN] Push area at queue tail. / [RU] Добавить область в хвост очереди.
					areaQueue[queueEnd++] = reach->toAreaNum;
					// [EN] Mark visited so it is enqueued at most once. / [RU] Пометить посещённой, чтобы она попала в очередь не более раза.
					areasVisited[reach->toAreaNum] = true;
				}
			}
		}
	}
	// [EN] Return total number of wall edges collected. / [RU] Вернуть общее число собранных рёбер стен.
	return numEdges;
}
