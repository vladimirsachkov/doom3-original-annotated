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
[EN] File overview (AAS_debug.cpp): developer-only debugging/visualization
     routines for idAASLocal (AAS navigation data used by monsters and bots).
     Draws AAS edges/faces/areas/reachability links as colored render-world
     debug lines, text and bounds, prints area flags/path travel times, shows
     walk/fly routes, cover areas, wall edges, push-into-area corrections and
     can pull the local player toward a chosen/random area for navigation
     testing. Triggered from idGameLocal::RunDebugInfo when cvar aas_test >= 0
     and controlled by aas_* cvars; visual diagnostics only, does not change
     normal AI pathfinding or gameplay when the debug cvars are off.
[RU] Обзор файла (AAS_debug.cpp): отладочные/визуализационные функции idAASLocal
     (навигационные данные AAS для монстров и ботов). Рисуют в отладочном слое
     мира рёбра/грани/области/связи достижимости AAS цветными линиями, текстом
     и рамками, печатают флаги областей/время пути, показывают маршруты ходьбы/
     полёта, укрытия, рёбра стен, корректировку точки внутрь области и умеют
     подтягивать локального игрока к выбранной/случайной области для проверки
     навигации. Вызывается из idGameLocal::RunDebugInfo при aas_test >= 0 и
     управляется cvar-ами aas_*; только визуальная диагностика, на обычный
     AI-поиск пути и геймплей при выключенных отладочных cvar не влияет.
=============================================================================
*/
#include "../../idlib/precompiled.h"
// [EN] Stop precompiled-header inclusion here so this translation unit uses the shared precompiled header. / [RU] Останавливает включение предкомпилированного заголовка: файл использует общий PCH.
#pragma hdrstop

// [EN] Include the local AAS implementation header (idAASLocal declarations, AAS types, debug helper prototypes). / [RU] Подключение локального заголовка AAS (объявления idAASLocal, типы AAS, прототипы отладочных помощников).
#include "AAS_local.h"
// [EN] Include game-local definitions for cvars (aas_goalArea, aas_showAreas, etc.), gameRenderWorld debug drawing and the local player. / [RU] Подключение определений игры для cvar-ов (aas_goalArea, aas_showAreas и т.д.), отладочной отрисовки gameRenderWorld и локального игрока.
#include "../Game_local.h"		// for cvars and debug drawing


/*
============
idAASLocal::DrawCone
============
*/
/*
====================
idAASLocal::DrawCone
[EN] Debug-draws a wireframe cone (base circle + side lines to an apex) starting
     at origin along dir with the given radius and color. Used to visualize
     points/radii such as cover positions in ShowHideArea. Developer overlay
     only; helps level designers see AI navigation volumes.
[RU] Отладочно рисует каркасный конус (окружность основания + боковые линии к
     вершине) из origin вдоль dir с заданным радиусом и цветом. Используется для
     визуализации точек/радиусов (например, укрытий в ShowHideArea). Только
     отладочный слой; помогает видеть навигационные объёмы AI.
====================
*/
void idAASLocal::DrawCone( const idVec3 &origin, const idVec3 &dir, float radius, const idVec4 &color ) const {
	// [EN] Loop counter for the circle segments (degrees around the base). / [RU] Счётчик сегментов окружности (градусы вокруг основания).
	int i;
	// [EN] Local orthonormal basis: axis[2]=dir direction, axis[0]/axis[1] perpendicular axes for the ring. / [RU] Локальный ортонормированный базис: axis[2]=направление dir, axis[0]/axis[1] — перпендикуляры для кольца.
	idMat3 axis;
	// [EN] center — base circle center, top — cone apex, p/lastp — current/previous ring points. / [RU] center — центр основания, top — вершина конуса, p/lastp — текущая/предыдущая точки кольца.
	idVec3 center, top, p, lastp;

	// [EN] Align the local Z axis with the requested cone direction. / [RU] Совмещает локальную ось Z с заданным направлением конуса.
	axis[2] = dir;
	// [EN] Compute two perpendicular vectors for axis[0] and axis[1] from dir. / [RU] Вычисляет два перпендикуляра axis[0] и axis[1] к dir.
	axis[2].NormalVectors( axis[0], axis[1] );
	// [EN] Flip axis[1] to keep a consistent winding/orientation for the ring. / [RU] Инвертирует axis[1] для согласованной ориентации кольца.
	axis[1] = -axis[1];

	// [EN] Base circle is offset by one unit along dir from the cone origin. / [RU] Основание смещено на единицу вдоль dir от начала конуса.
	center = origin + dir;
	// [EN] Cone apex is 3 radii further along dir from the base center. / [RU] Вершина конуса на 3 радиуса дальше вдоль dir от центра основания.
	top = center + dir * (3.0f * radius);
	// [EN] Start ring point at angle 0 (positive axis[1] side). / [RU] Начальная точка кольца под углом 0 (сторона +axis[1]).
	lastp = center + radius * axis[1];

	// [EN] Walk around the circle in 20-degree steps (18 segments) to build the base. / [RU] Обход окружности шагом 20 градусов (18 сегментов) для основания.
	for ( i = 20; i <= 360; i += 20 ) {
	// [EN] Compute current ring point using sin/cos on the two perpendicular axes. / [RU] Вычисляет текущую точку кольца через sin/cos по двум перпендикулярным осям.
		p = center + sin( DEG2RAD(i) ) * radius * axis[0] + cos( DEG2RAD(i) ) * radius * axis[1];
	// [EN] Debug line closing the base circle between the previous and current ring points. / [RU] Отладочная линия между предыдущей и текущей точками кольца (замыкает окружность).
		gameRenderWorld->DebugLine( color, lastp, p, 0 );
	// [EN] Debug line from the current ring point to the apex (cone side). / [RU] Отладочная линия от точки кольца к вершине (боковая грань конуса).
		gameRenderWorld->DebugLine( color, p, top, 0 );
	// [EN] Remember the current point as previous for the next segment. / [RU] Запоминает текущую точку как предыдущую для следующего сегмента.
		lastp = p;
	}
}

/*
============
idAASLocal::DrawReachability
============
*/
/*
====================
idAASLocal::DrawReachability
[EN] Debug-draws one AAS reachability link: a cyan arrow from start to end,
     its edge number as text at the midpoint (facing the player's view) and a
     small type switch placeholder (walk links currently cast but draw nothing
     extra). Helps developers verify area-to-area connections used by AI.
[RU] Отладочно рисует одну связь достижимости AAS: голубую стрелку от start к end,
     номер ребра текстом на середине (по направлению взгляда игрока) и заглушку
     переключателя типа (для walk-связей приведение есть, доп. отрисовки нет).
     Помогает разработчикам проверять связи областей для AI.
====================
*/
void idAASLocal::DrawReachability( const idReachability *reach ) const {
	// [EN] Draw a cyan arrow showing the direction/placement of the reachability link. / [RU] Рисует голубую стрелку направления/положения связи достижимости.
	gameRenderWorld->DebugArrow( colorCyan, reach->start, reach->end, 2 );

	// [EN] Draw text only if a local player exists (its view axis orients the label). / [RU] Текст рисуется только при наличии локального игрока (ось взгляда задаёт ориентацию).
	if ( gameLocal.GetLocalPlayer() ) {
	// [EN] Print the edge number at the link midpoint using the player's view orientation. / [RU] Печатает номер ребра в середине связи с ориентацией по взгляду игрока.
		gameRenderWorld->DrawText( va( "%d", reach->edgeNum ), ( reach->start + reach->end ) * 0.5f, 0.1f, colorWhite, gameLocal.GetLocalPlayer()->viewAxis );
	}

	// [EN] Dispatch on the travel type of the link (walking, flying, etc.). / [RU] Ветвление по типу перемещения связи (ходьба, полёт и т.д.).
	switch( reach->travelType ) {
	// [EN] Walk links are cast to their subtype (placeholder for future debug geometry). / [RU] Связи-ходьба приводятся к подтипу (заготовка для будущей отладочной геометрии).
		case TFL_WALK: {
	// [EN] Typed pointer to idReachability_Walk (currently unused in drawing). / [RU] Типизированный указатель на idReachability_Walk (в отрисовке пока не используется).
			const idReachability_Walk *walk = static_cast<const idReachability_Walk *>(reach);
			break;
		}
	// [EN] Other travel types have no extra debug drawing yet. / [RU] Для остальных типов перемещения доп. отрисовки пока нет.
		default: {
			break;
		}
	}
}

/*
============
idAASLocal::DrawEdge
============
*/
/*
====================
idAASLocal::DrawEdge
[EN] Debug-draws a single AAS edge as a red line or arrow between its two
     vertices and labels it with the edge number (elevated 4 units). Visual
     verification tool for AAS geometry; no AI/gameplay effect.
[RU] Отладочно рисует одно ребро AAS красной линией или стрелкой между двумя
     вершинами и подписывает номер ребра (поднят на 4 юнита). Инструмент
     визуальной проверки геометрии AAS; на AI/геймплей не влияет.
====================
*/
void idAASLocal::DrawEdge( int edgeNum, bool arrow ) const {
	// [EN] Pointer to the AAS edge record from the loaded AAS file. / [RU] Указатель на запись ребра AAS из загруженного файла.
	const aasEdge_t *edge;
	// [EN] Pointer to the chosen debug color (always red in the original). / [RU] Указатель на выбранный цвет отладки (в оригинале всегда красный).
	idVec4 *color;

	// [EN] Guard: nothing to draw if no AAS file is loaded. / [RU] Проверка: рисовать нечего, если файл AAS не загружен.
	if ( !file ) {
		return;
	}

	// [EN] Fetch the edge by number and default its color to red. / [RU] Берёт ребро по номеру и задаёт цвет по умолчанию — красный.
	edge = &file->GetEdge( edgeNum );
	color = &colorRed;
	// [EN] Draw an arrow when requested (e.g. floor edges in DrawFace), otherwise a plain line. / [RU] При arrow рисует стрелку (например, рёбра пола в DrawFace), иначе простую линию.
	if ( arrow ) {
	// [EN] Arrow from vertex 0 to vertex 1 marks the edge direction. / [RU] Стрелка от вершины 0 к вершине 1 показывает направление ребра.
		gameRenderWorld->DebugArrow( *color, file->GetVertex( edge->vertexNum[0] ), file->GetVertex( edge->vertexNum[1] ), 1 );
	} else {
	// [EN] Plain red line between the edge's two vertices. / [RU] Простая красная линия между двумя вершинами ребра.
		gameRenderWorld->DebugLine( *color, file->GetVertex( edge->vertexNum[0] ), file->GetVertex( edge->vertexNum[1] ) );
	}

	// [EN] Edge number label is drawn only when the local player exists for view orientation. / [RU] Подпись номера ребра рисуется только при наличии локального игрока (ориентация по взгляду).
	if ( gameLocal.GetLocalPlayer() ) {
	// [EN] Draw the edge number at the midpoint, shifted up by 4 units to avoid z-fighting. / [RU] Рисует номер ребра в середине, поднятый на 4 юнита, чтобы избежать мерцания.
		gameRenderWorld->DrawText( va( "%d", edgeNum ), ( file->GetVertex( edge->vertexNum[0] ) + file->GetVertex( edge->vertexNum[1] ) ) * 0.5f + idVec3(0,0,4), 0.1f, colorRed, gameLocal.GetLocalPlayer()->viewAxis );
	}
}

/*
============
idAASLocal::DrawFace
============
*/
/*
====================
idAASLocal::DrawFace
[EN] Debug-draws one AAS face: outlines all its edges (floor edges as arrows),
     computes the average vertex (face midpoint) and draws a green arrow along
     the face plane normal (or opposite if side=true). Shows face orientation
     so developers can validate AAS hulls/floor/walls; debug only.
[RU] Отладочно рисует грань AAS: обводит все её рёбра (рёбра пола — стрелками),
     вычисляет среднюю вершину (центр грани) и рисует зелёную стрелку по нормали
     плоскости (или противоположно при side=true). Показывает ориентацию грани для
     проверки оболочек/пола/стен AAS; только отладка.
====================
*/
void idAASLocal::DrawFace( int faceNum, bool side ) const {
	// [EN] Edge loop counter i, signed edge index j, face edge count and first edge offset. / [RU] Счётчик рёбер i, знаковый индекс ребра j, число рёбер грани и смещение первого ребра.
	int i, j, numEdges, firstEdge;
	// [EN] Pointer to the face record being drawn. / [RU] Указатель на запись грани.
	const aasFace_t *face;
	// [EN] mid — averaged face center, end — tip of the normal arrow. / [RU] mid — центр грани, end — конец стрелки нормали.
	idVec3 mid, end;

	// [EN] Guard against drawing when no AAS file is loaded. / [RU] Защита от отрисовки без загруженного AAS-файла.
	if ( !file ) {
		return;
	}

	// [EN] Fetch face data: edge count and offset into the face-edge index list. / [RU] Данные грани: число рёбер и смещение в списке индексов рёбер.
	face = &file->GetFace( faceNum );
	numEdges = face->numEdges;
	firstEdge = face->firstEdge;

	// [EN] Accumulator for the face center starts at zero. / [RU] Накопитель центра грани начинается с нуля.
	mid = vec3_origin;
	// [EN] Iterate over every edge surrounding the face. / [RU] Цикл по всем рёбрам, окружающим грань.
	for ( i = 0; i < numEdges; i++ ) {
	// [EN] Draw the edge (abs index); floor edges are drawn as arrows, others as lines. / [RU] Рисует ребро (abs-индекс); рёбра-полы стрелками, остальные линиями.
		DrawEdge( abs( file->GetEdgeIndex( firstEdge + i ) ), ( face->flags & FACE_FLOOR ) != 0 );
	// [EN] Read the signed edge index (sign indicates which vertex order/face side). / [RU] Читает знаковый индекс ребра (знак указывает порядок вершин/сторону грани).
		j = file->GetEdgeIndex( firstEdge + i );
	// [EN] Add the appropriate vertex (vertexNum[0] if j>=0, vertexNum[1] if j<0) to the center sum. / [RU] Добавляет нужную вершину (vertexNum[0] при j>=0, vertexNum[1] при j<0) в сумму центра.
		mid += file->GetVertex( file->GetEdge( abs( j ) ).vertexNum[ j < 0 ] );
	}

	// [EN] Average the accumulated vertices to approximate the face center. / [RU] Усредняет вершины для приблизительного центра грани.
	mid /= numEdges;
	// [EN] side=true flips the normal arrow to the opposite side of the face. / [RU] side=true разворачивает стрелку нормали на противоположную сторону грани.
	if ( side ) {
	// [EN] Arrow tip 5 units along the negative face plane normal. / [RU] Конец стрелки на 5 юнитов по отрицательной нормали плоскости грани.
		end = mid - 5.0f * file->GetPlane( file->GetFace( faceNum ).planeNum ).Normal();
	} else {
	// [EN] Arrow tip 5 units along the positive face plane normal. / [RU] Конец стрелки на 5 юнитов по положительной нормали плоскости грани.
		end = mid + 5.0f * file->GetPlane( file->GetFace( faceNum ).planeNum ).Normal();
	}
	// [EN] Green normal arrow visualizing which way the face points. / [RU] Зелёная стрелка нормали, показывающая направление грани.
	gameRenderWorld->DebugArrow( colorGreen, mid, end, 1 );
}

/*
============
idAASLocal::DrawArea
============
*/
/*
====================
idAASLocal::DrawArea
[EN] Debug-draws an entire AAS area: all bounding faces (with side flags) and
     every outgoing reachability link. Used by ShowArea/ShowHideArea/tests to
     visualize an AI navigation area; does not affect AI movement.
[RU] Отладочно рисует область AAS целиком: все её грани (с учётом стороны) и все
     исходящие связи достижимости. Используется в ShowArea/ShowHideArea/тестах для
     визуализации навигационной области AI; на движение AI не влияет.
====================
*/
void idAASLocal::DrawArea( int areaNum ) const {
	// [EN] Face loop counter, face count and first face index of the area. / [RU] Счётчик граней, число граней и индекс первой грани области.
	int i, numFaces, firstFace;
	// [EN] Pointer to the AAS area record. / [RU] Указатель на запись области AAS.
	const aasArea_t *area;
	// [EN] Iterator over the linked list of reachability links leaving this area. / [RU] Итератор по связному списку связей достижимости, выходящих из области.
	idReachability *reach;

	// [EN] Guard against drawing without a loaded AAS file. / [RU] Защита от отрисовки без загруженного AAS-файла.
	if ( !file ) {
		return;
	}

	// [EN] Read area face count and starting index into the area-face list. / [RU] Читает число граней области и начальный индекс в списке граней.
	area = &file->GetArea( areaNum );
	numFaces = area->numFaces;
	firstFace = area->firstFace;

	// [EN] Draw each face; negative index means the back side is processed. / [RU] Рисует каждую грань; отрицательный индекс означает обработку обратной стороны.
	for ( i = 0; i < numFaces; i++ ) {
	// [EN] abs(faceIndex) selects the face, faceIndex<0 passes side=true to flip the normal. / [RU] abs(faceIndex) выбирает грань, faceIndex<0 передаёт side=true для разворота нормали.
		DrawFace( abs( file->GetFaceIndex( firstFace + i ) ), file->GetFaceIndex( firstFace + i ) < 0 );
	}

	// [EN] Walk the area's reachability list and draw every link. / [RU] Проходит связный список достижимости области и рисует каждую связь.
	for ( reach = area->reach; reach; reach = reach->next ) {
	// [EN] Draw one reachability arrow/label. / [RU] Рисует одну стрелку/подпись достижимости.
		DrawReachability( reach );
	}
}

/*
============
idAASLocal::DefaultSearchBounds
============
*/
/*
====================
idAASLocal::DefaultSearchBounds
[EN] Returns the default AAS bounding box (boundingBoxes[0]) used by
     PointReachableAreaNum lookups to search for an area around a point.
[RU] Возвращает стандартный габарит AAS (boundingBoxes[0]), используемый в
     PointReachableAreaNum для поиска области вокруг точки.
====================
*/
const idBounds &idAASLocal::DefaultSearchBounds( void ) const {
	// [EN] First configured bounding box from AAS settings; used as default search volume. / [RU] Первый габарит из настроек AAS; используется как объём поиска по умолчанию.
	return file->GetSettings().boundingBoxes[0];
}

/*
============
idAASLocal::ShowArea
============
*/
/*
====================
idAASLocal::ShowArea
[EN] Debug visualization/printing for the AAS area under origin: finds the
     reachable area, optionally routes to aas_goalArea and prints travel time,
     prints the area's flags/contents whenever the area changes, draws a yellow
     bounds marker if the point had to be pushed into the area, and draws the
     area geometry. Developer diagnostic; shows how AI navigation sees the world.
[RU] Отладочная визуализация/печать области AAS под origin: находит достижимую
     область, при aas_goalArea строит маршрут и печатает время пути, печатает
     флаги/содержимое области при её смене, рисует жёлтый маркер границ, если точку
     пришлось сдвинуть внутрь области, и рисует геометрию области. Диагностика
     разработчика; показывает, как AI-навигация видит мир.
====================
*/
void idAASLocal::ShowArea( const idVec3 &origin ) const {
	// [EN] Static cache of the last printed area number so flags are printed only when the area changes. / [RU] Статический кэш последнего напечатанного номера области: флаги печатаются только при смене области.
	static int lastAreaNum;
	// [EN] Reachable AAS area number containing origin. / [RU] Номер достижимой области AAS, содержащий origin.
	int areaNum;
	// [EN] Pointer to the area record for the current area (used for flag printing). / [RU] Указатель на запись текущей области (для печати флагов).
	const aasArea_t *area;
	// [EN] Copy of origin that may be pushed inside the area (for marker/debug test). / [RU] Копия origin, которую можно сдвинуть внутрь области (для маркера/проверки).
	idVec3 org;

	// [EN] Find the walkable or flyable area reachable from origin using default bounds. / [RU] Находит область для ходьбы или полёта, достижимую из origin, в стандартных границах.
	areaNum = PointReachableAreaNum( origin, DefaultSearchBounds(), (AREA_REACHABLE_WALK|AREA_REACHABLE_FLY) );
	// [EN] Keep original origin for comparison, then push the copy into the area. / [RU] Сохраняет исходный origin для сравнения, затем сдвигает копию внутрь области.
	org = origin;
	PushPointIntoAreaNum( areaNum, org );

	// [EN] If aas_goalArea is set, test routing from this area to that goal area. / [RU] Если задан aas_goalArea, проверяет маршрут из этой области к целевой.
	if ( aas_goalArea.GetInteger() ) {
	// [EN] Local output for route travel time (ms) and the first reachability link of the route. / [RU] Локальные переменные для времени пути (мс) и первой связи достижимости маршрута.
		int travelTime;
		idReachability *reach;

	// [EN] Compute route using walk/air travel types; returns success and fills travelTime/reach. / [RU] Строит маршрут типа ходьба/воздух; возвращает успех и заполняет travelTime/reach.
		RouteToGoalArea( areaNum, org, aas_goalArea.GetInteger(), TFL_WALK|TFL_AIR, travelTime, &reach );
	// [EN] Print travel time to the console, overwriting the line with \r for live readout. / [RU] Печатает время пути в консоль с \r для обновления строки на месте.
		gameLocal.Printf( "\rtt = %4d", travelTime );
	// [EN] If a first reachability link exists, print its destination area and draw that area. / [RU] Если есть первая связь, печатает область назначения и рисует её.
		if ( reach ) {
			gameLocal.Printf( " to area %4d", reach->toAreaNum );
	// [EN] Highlight the first route hop's destination area geometry. / [RU] Подсвечивает геометрию области первого шага маршрута.
			DrawArea( reach->toAreaNum );
		}
	}

	// [EN] Print area info only when the area number changed since last call. / [RU] Печатает информацию об области только при смене её номера с прошлого вызова.
	if ( areaNum != lastAreaNum ) {
		area = &file->GetArea( areaNum );
	// [EN] Print the area number prefix. / [RU] Печатает префикс с номером области.
		gameLocal.Printf( "area %d: ", areaNum );
	// [EN] Report AREA_LEDGE flag (area near a drop-off/ledge). / [RU] Сообщает флаг AREA_LEDGE (область у обрыва/края).
		if ( area->flags & AREA_LEDGE ) {
			gameLocal.Printf( "AREA_LEDGE " );
		}
	// [EN] Report AREA_REACHABLE_WALK flag (walkable AI navigation area). / [RU] Сообщает флаг AREA_REACHABLE_WALK (достижима пешком).
		if ( area->flags & AREA_REACHABLE_WALK ) {
			gameLocal.Printf( "AREA_REACHABLE_WALK " );
		}
	// [EN] Report AREA_REACHABLE_FLY flag (reachable by flying monsters). / [RU] Сообщает флаг AREA_REACHABLE_FLY (достижима для летающих монстров).
		if ( area->flags & AREA_REACHABLE_FLY ) {
			gameLocal.Printf( "AREA_REACHABLE_FLY " );
		}
	// [EN] Report AREACONTENTS_CLUSTERPORTAL contents (area is a visportal/cluster portal). / [RU] Сообщает содержимое AREACONTENTS_CLUSTERPORTAL (область — портал кластера).
		if ( area->contents & AREACONTENTS_CLUSTERPORTAL ) {
			gameLocal.Printf( "AREACONTENTS_CLUSTERPORTAL " );
		}
	// [EN] Report AREACONTENTS_OBSTACLE contents (area contains an obstacle). / [RU] Сообщает содержимое AREACONTENTS_OBSTACLE (в области есть препятствие).
		if ( area->contents & AREACONTENTS_OBSTACLE ) {
			gameLocal.Printf( "AREACONTENTS_OBSTACLE " );
		}
	// [EN] Finish the area info line in the console. / [RU] Завершает строку информации об области в консоли.
		gameLocal.Printf( "\n" );
	// [EN] Remember the printed area number. / [RU] Запоминает напечатанный номер области.
		lastAreaNum = areaNum;
	}

	// [EN] If PushPointIntoAreaNum moved the point, visualize the pushed position with bounds. / [RU] Если PushPointIntoAreaNum сдвинул точку, показывает новую позицию рамкой.
	if ( org != origin ) {
	// [EN] Use the default AAS box flattened to zero height (flat marker on the floor). / [RU] Берёт стандартный габарит AAS и сплющивает по Z (плоский маркер на полу).
		idBounds bnds = file->GetSettings().boundingBoxes[ 0 ];
		bnds[ 1 ].z = bnds[ 0 ].z;
	// [EN] Draw yellow debug bounds at the pushed point. / [RU] Рисует жёлтые отладочные границы в сдвинутой точке.
		gameRenderWorld->DebugBounds( colorYellow, bnds, org );
	}

	// [EN] Draw the found area geometry and reachability links. / [RU] Рисует геометрию найденной области и связи достижимости.
	DrawArea( areaNum );
}

/*
============
idAASLocal::ShowWalkPath
============
*/
/*
====================
idAASLocal::ShowWalkPath
[EN] Debug-shows a walking route from origin to goalAreaNum/goalOrigin: follows
     RouteToGoalArea hops (up to 100), drawing green arrows to each hop start
     and the link itself (cyan arrow + edge label), then draws a blue arrow to
     the immediate WalkPathToGoal moveGoal. Reveals how walking AI navigates;
     purely visual, does not move anything.
[RU] Отладочно показывает пеший маршрут из origin к goalAreaNum/goalOrigin: идёт по
     шагам RouteToGoalArea (до 100), рисуя зелёные стрелки к началу каждого шага и
     саму связь (голубая стрелка + номер ребра), затем синюю стрелку к ближайшей
     цели WalkPathToGoal moveGoal. Показывает, как ходит AI; только визуализация.
====================
*/
void idAASLocal::ShowWalkPath( const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin ) const {
	// [EN] Hop counter i (max 100), start/current area numbers and route travel time. / [RU] Счётчик шагов i (до 100), номера стартовой/текущей областей и время пути.
	int i, areaNum, curAreaNum, travelTime;
	// [EN] First reachability link returned for the current area by the routing query. / [RU] Первая связь достижимости, возвращённая для текущей области.
	idReachability *reach;
	// [EN] org — current walking point (start of the next hop), areaCenter — unused local. / [RU] org — текущая точка пути (начало следующего шага), areaCenter — неиспользуемая переменная.
	idVec3 org, areaCenter;
	// [EN] Output path structure filled by WalkPathToGoal for the immediate move goal. / [RU] Выходная структура пути из WalkPathToGoal для ближайшей цели движения.
	aasPath_t path;

	// [EN] Guard: return if no AAS file is loaded. / [RU] Проверка: выходить, если файл AAS не загружен.
	if ( !file ) {
		return;
	}

	// [EN] Start from origin; find the walk-reachable area and push the copy into it. / [RU] Старт из origin; находит область для ходьбы и сдвигает копию внутрь неё.
	org = origin;
	areaNum = PointReachableAreaNum( org, DefaultSearchBounds(), AREA_REACHABLE_WALK );
	PushPointIntoAreaNum( areaNum, org );
	// [EN] Current area for the routing loop starts at the origin's area. / [RU] Текущая область для цикла маршрута начинается с области origin.
	curAreaNum = areaNum;

	// [EN] Limit hops to 100 to avoid infinite loops on malformed route data. / [RU] Ограничение в 100 шагов, чтобы избежать бесконечного цикла при плохих данных.
	for ( i = 0; i < 100; i++ ) {

	// [EN] Query the next route hop (walk/air); stop if routing fails. / [RU] Запрашивает следующий шаг маршрута (ходьба/воздух); стоп при неудаче.
		if ( !RouteToGoalArea( curAreaNum, org, goalAreaNum, TFL_WALK|TFL_AIR, travelTime, &reach ) ) {
			break;
		}

	// [EN] Stop if routing succeeded but returned no link (already at goal). / [RU] Стоп, если маршрут найден, но связи нет (уже в цели).
		if ( !reach ) {
			break;
		}

	// [EN] Green arrow from the current point to the start of the reachability link. / [RU] Зелёная стрелка от текущей точки к началу связи достижимости.
		gameRenderWorld->DebugArrow( colorGreen, org, reach->start, 2 );
	// [EN] Draw the link itself (cyan arrow + edge number label). / [RU] Рисует саму связь (голубая стрелка + номер ребра).
		DrawReachability( reach );

	// [EN] Stop once the link leads directly into the goal area. / [RU] Стоп, когда связь ведёт прямо в целевую область.
		if ( reach->toAreaNum == goalAreaNum ) {
			break;
		}

	// [EN] Advance to the link's destination area and move the point to its end. / [RU] Переход к области назначения и точке конца связи.
		curAreaNum = reach->toAreaNum;
		org = reach->end;
	}

	// [EN] Ask the real walking path solver for the immediate move goal and draw it in blue. / [RU] Запрашивает у реального решателя пешего пути ближайшую цель движения и рисует её синим.
	if ( WalkPathToGoal( path, areaNum, origin, goalAreaNum, goalOrigin, TFL_WALK|TFL_AIR ) ) {
	// [EN] Blue arrow from original origin to the next immediate moveGoal used by AI. / [RU] Синяя стрелка от исходного origin к ближайшей moveGoal, используемой AI.
		gameRenderWorld->DebugArrow( colorBlue, origin, path.moveGoal, 2 );
	}
}

/*
============
idAASLocal::ShowFlyPath
============
*/
/*
====================
idAASLocal::ShowFlyPath
[EN] Debug-shows a flying route from origin to goalAreaNum/goalOrigin: follows
     RouteToGoalArea hops with TFL_FLY (up to 100), drawing purple hop arrows and
     reachability links, then a blue arrow to FlyPathToGoal's moveGoal. Used to
     inspect flying-monster navigation (e.g. lost souls/floating enemies); visual
     debugging only.
[RU] Отладочно показывает маршрут полёта из origin к goalAreaNum/goalOrigin: идёт по
     шагам RouteToGoalArea с TFL_FLY (до 100), рисуя фиолетовые стрелки шагов и
     связи достижимости, затем синюю стрелку к moveGoal из FlyPathToGoal. Для
     проверки навигации летающих монстров; только визуальная отладка.
====================
*/
void idAASLocal::ShowFlyPath( const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin ) const {
	// [EN] Hop counter i, start/current area numbers and route travel time. / [RU] Счётчик шагов i, номера стартовой/текущей областей и время пути.
	int i, areaNum, curAreaNum, travelTime;
	// [EN] First reachability link for the current hop. / [RU] Первая связь достижимости текущего шага.
	idReachability *reach;
	// [EN] org — current flight point, areaCenter — unused local. / [RU] org — текущая точка полёта, areaCenter — неиспользуемая переменная.
	idVec3 org, areaCenter;
	// [EN] Output path structure for the fly path solver. / [RU] Выходная структура пути для решателя полёта.
	aasPath_t path;

	// [EN] Guard: return if no AAS file is loaded. / [RU] Проверка: выходить, если файл AAS не загружен.
	if ( !file ) {
		return;
	}

	// [EN] Start at origin; find the fly-reachable area and push the point inside. / [RU] Старт из origin; находит область для полёта и сдвигает точку внутрь неё.
	org = origin;
	areaNum = PointReachableAreaNum( org, DefaultSearchBounds(), AREA_REACHABLE_FLY );
	PushPointIntoAreaNum( areaNum, org );
	// [EN] Routing loop starts from the origin area. / [RU] Цикл маршрута начинается с области origin.
	curAreaNum = areaNum;

	// [EN] Hop limit of 100 to bound the debug loop. / [RU] Ограничение в 100 шагов для отладочного цикла.
	for ( i = 0; i < 100; i++ ) {

	// [EN] Query next hop allowing walk, fly and air travel; stop on failure. / [RU] Запрашивает следующий шаг с типами ходьба/полёт/воздух; стоп при неудаче.
		if ( !RouteToGoalArea( curAreaNum, org, goalAreaNum, TFL_WALK|TFL_FLY|TFL_AIR, travelTime, &reach ) ) {
			break;
		}

	// [EN] No link means the point is already in the goal area. / [RU] Нет связи — точка уже в целевой области.
		if ( !reach ) {
			break;
		}

	// [EN] Purple arrow from current point to the start of the flight link. / [RU] Фиолетовая стрелка от текущей точки к началу связи полёта.
		gameRenderWorld->DebugArrow( colorPurple, org, reach->start, 2 );
	// [EN] Draw the reachability link arrow and edge label. / [RU] Рисует стрелку связи достижимости и номер ребра.
		DrawReachability( reach );

	// [EN] Stop when the link reaches the goal area. / [RU] Стоп, когда связь достигает целевой области.
		if ( reach->toAreaNum == goalAreaNum ) {
			break;
		}

	// [EN] Move to the next area/point along the route. / [RU] Переход к следующей области/точке маршрута.
		curAreaNum = reach->toAreaNum;
		org = reach->end;
	}

	// [EN] Compute the real flying path's immediate move goal and draw it in blue. / [RU] Вычисляет ближайшую цель реального пути полёта и рисует её синим.
	if ( FlyPathToGoal( path, areaNum, origin, goalAreaNum, goalOrigin, TFL_WALK|TFL_FLY|TFL_AIR ) ) {
	// [EN] Blue arrow from origin to the fly path moveGoal. / [RU] Синяя стрелка от origin к moveGoal пути полёта.
		gameRenderWorld->DebugArrow( colorBlue, origin, path.moveGoal, 2 );
	}
}

/*
============
idAASLocal::ShowWallEdges
============
*/
/*
====================
idAASLocal::ShowWallEdges
[EN] Debug-draws AAS wall edges within 256 units of origin: collects up to 1024
     walk wall edges via GetWallEdges, draws each as a red line and labels its
     edge number. Helps verify AAS wall geometry for AI navigation; developer
     overlay only.
[RU] Отладочно рисует рёбра стен AAS в радиусе 256 юнитов от origin: собирает до
     1024 пеших wall-рёбер через GetWallEdges, рисует каждое красной линией и
     подписывает номер. Помогает проверять геометрию стен AAS; только оверлей
     разработчика.
====================
*/
void idAASLocal::ShowWallEdges( const idVec3 &origin ) const {
	// [EN] Loop index, area number, collected edge count and fixed output array of 1024 edge numbers. / [RU] Индекс цикла, номер области, число собранных рёбер и массив из 1024 номеров рёбер.
	int i, areaNum, numEdges, edges[1024];
	// [EN] Start/end world positions of the current wall edge. / [RU] Начальная/конечная мировые точки текущего ребра стены.
	idVec3 start, end;
	// [EN] Local player pointer used for text orientation. / [RU] Указатель на локального игрока для ориентации текста.
	idPlayer *player;

	// [EN] Need a local player to draw labels; bail out if there is none. / [RU] Для подписей нужен локальный игрок; без него выходим.
	player = gameLocal.GetLocalPlayer();
	if ( !player ) {
		return;
	}

	// [EN] Find the walk/fly reachable area at origin. / [RU] Находит область для ходьбы/полёта в origin.
	areaNum = PointReachableAreaNum( origin, DefaultSearchBounds(), (AREA_REACHABLE_WALK|AREA_REACHABLE_FLY) );
	// [EN] Gather walk wall edges near origin (bounds expanded by 256 units), at most 1024. / [RU] Собирает пешие wall-рёбра около origin (границы расширены на 256), максимум 1024.
	numEdges = GetWallEdges( areaNum, idBounds( origin ).Expand( 256.0f ), TFL_WALK, edges, 1024 );
	// [EN] Draw each collected wall edge and its number. / [RU] Рисует каждое собранное ребро стены и его номер.
	for ( i = 0; i < numEdges; i++ ) {
	// [EN] Resolve edge number into its start/end world points. / [RU] Преобразует номер ребра в мировые точки начала/конца.
		GetEdge( edges[i], start, end );
	// [EN] Red debug line along the wall edge. / [RU] Красная отладочная линия вдоль ребра стены.
		gameRenderWorld->DebugLine( colorRed, start, end );
	// [EN] White edge number label at the edge midpoint facing the player's view. / [RU] Белая подпись номера ребра в середине с ориентацией по взгляду игрока.
		gameRenderWorld->DrawText( va( "%d", edges[i] ), ( start + end ) * 0.5f, 0.1f, colorWhite, player->viewAxis );
	}
}

/*
============
idAASLocal::ShowHideArea
============
*/
/*
====================
idAASLocal::ShowHideArea
[EN] Debug-finds and draws a hiding spot for a target position: treats the
     target as an obstacle (expanded 16 units), marks it with a yellow cone,
     uses idAASFindCover callback with FindNearestGoal to locate the nearest
     goal hidden from the target, draws that area, the walking path to it and a
     white cone at the chosen cover origin. Visualizes cover selection for AI.
[RU] Отладочно ищет и рисует укрытие от целевой позиции: считает цель препятствием
     (расширено на 16 юнитов), помечает её жёлтым конусом, через callback
     idAASFindCover и FindNearestGoal находит ближайшую скрытую от цели область,
     рисует её, пеший путь к ней и белый конус в точке укрытия. Визуализирует
     выбор укрытия для AI.
====================
*/
void idAASLocal::ShowHideArea( const idVec3 &origin, int targetAreaNum ) const {
	// [EN] Area under origin and number of obstacle entries passed to the goal search. / [RU] Область под origin и число препятствий для поиска цели.
	int areaNum, numObstacles;
	// [EN] World position of the target center (the point to hide from). / [RU] Мировая позиция центра цели (от кого прячемся).
	idVec3 target;
	// [EN] Output goal structure filled by FindNearestGoal (area + origin). / [RU] Выходная структура цели из FindNearestGoal (область + точка).
	aasGoal_t goal;
	// [EN] Static array of up to 10 obstacles (only [0] is used: the target). / [RU] Массив до 10 препятствий (используется только [0] — цель).
	aasObstacle_t obstacles[10];

	// [EN] Find the walk/fly reachable area at origin. / [RU] Находит область для ходьбы/полёта в origin.
	areaNum = PointReachableAreaNum( origin, DefaultSearchBounds(), (AREA_REACHABLE_WALK|AREA_REACHABLE_FLY) );
	// [EN] Target position is the center of targetAreaNum. / [RU] Целевая позиция — центр области targetAreaNum.
	target = AreaCenter( targetAreaNum );

	// [EN] Original comment kept below: the target itself is treated as an obstacle. / [RU] Оригинальный комментарий ниже: цель считается препятствием.
	// consider the target an obstacle
	// [EN] Obstacle 0 is a 16-unit expanded box around the target, so goals hidden from it are preferred. / [RU] Препятствие 0 — бокс вокруг цели, расширенный на 16, чтобы предпочитать скрытые от неё цели.
	obstacles[0].absBounds = idBounds( target ).Expand( 16 );
	// [EN] Only one obstacle is registered for the search. / [RU] Для поиска регистрируется только одно препятствие.
	numObstacles = 1;

	// [EN] Yellow cone marks the target/hide-from position and its 16-unit radius. / [RU] Жёлтый конус отмечает позицию цели/укрытия-от и её радиус 16.
	DrawCone( target, idVec3(0,0,1), 16.0f, colorYellow );

	// [EN] Cover callback: accepts only areas not visible from the target (uses PVS). / [RU] Callback укрытия: принимает только области, не видимые с цели (по PVS).
	idAASFindCover findCover( target );
	// [EN] Search the nearest walk/air goal hidden from the target; on success draw area, path and cover cone. / [RU] Ищет ближайшую цель ходьбой/воздухом, скрытую от цели; при успехе рисует область, путь и конус укрытия.
	if ( FindNearestGoal( goal, areaNum, origin, target, TFL_WALK|TFL_AIR, obstacles, numObstacles, findCover ) ) {
	// [EN] Draw geometry of the found cover area. / [RU] Рисует геометрию найденной области укрытия.
		DrawArea( goal.areaNum );
	// [EN] Draw the walking path from origin to the cover goal. / [RU] Рисует пеший путь от origin к укрытию.
		ShowWalkPath( origin, goal.areaNum, goal.origin );
	// [EN] White cone marks the chosen cover origin. / [RU] Белый конус отмечает выбранную точку укрытия.
		DrawCone( goal.origin, idVec3(0,0,1), 16.0f, colorWhite );
	}
}

/*
============
idAASLocal::PullPlayer
============
*/
/*
====================
idAASLocal::PullPlayer
[EN] Debug helper that pulls the local player toward toAreaNum: computes a
     walk path, turns the player's view delta 10% toward dir, sets horizontal
     linear velocity to 100 units/s while preserving vertical velocity. Returns
     true if the player was pulled/updated, false if no area/route or already at
     the area center, true if there is no player/physics. Does NOT teleport;
     affects the player only when debug cvars call it.
[RU] Отладочный помощник, подтягивающий игрока к toAreaNum: строит пеший путь,
     доворачивает delta-угол взгляда на 10% к направлению, задаёт горизонтальную
     скорость 100 ед/с с сохранением вертикальной. Возвращает true, если игрок
     подтянут/обновлён, false при отсутствии области/маршрута или если игрок уже в
     центре, true если нет игрока/физики. НЕ телепортирует; влияет на игрока только
     при вызове из отладочных cvar.
====================
*/
bool idAASLocal::PullPlayer( const idVec3 &origin, int toAreaNum ) const {
	// [EN] Area number containing the current origin. / [RU] Номер области, содержащей текущий origin.
	int areaNum;
	// [EN] areaCenter — target center, dir — movement/camera direction, vel — current velocity. / [RU] areaCenter — центр цели, dir — направление движения/взгляда, vel — текущая скорость.
	idVec3 areaCenter, dir, vel;
	// [EN] Angle difference between desired view direction and current player view. / [RU] Угловая разница между желаемым направлением взгляда и текущим взглядом игрока.
	idAngles delta;
	// [EN] Output path from WalkPathToGoal (only moveGoal is used). / [RU] Выходной путь из WalkPathToGoal (используется только moveGoal).
	aasPath_t path;
	// [EN] Local player pointer (may be NULL). / [RU] Указатель на локального игрока (может быть NULL).
	idPlayer *player;

	// [EN] Bail out returning true if there is no local player. / [RU] Выход с true, если локального игрока нет.
	player = gameLocal.GetLocalPlayer();
	if ( !player ) {
		return true;
	}

	// [EN] Fetch player physics; bail out returning true if missing. / [RU] Берёт физику игрока; выход с true, если её нет.
	idPhysics *physics = player->GetPhysics();
	if ( !physics ) {
		return true;
	}

	// [EN] A zero destination area means nothing to pull toward; return false. / [RU] Нулевая целевая область — тянуть некуда; возвращает false.
	if ( !toAreaNum ) {
		return false;
	}

	// [EN] Find the walk/fly area at origin and the target area center. / [RU] Находит область для ходьбы/полёта в origin и центр целевой области.
	areaNum = PointReachableAreaNum( origin, DefaultSearchBounds(), (AREA_REACHABLE_WALK|AREA_REACHABLE_FLY) );
	areaCenter = AreaCenter( toAreaNum );
	// [EN] If the player's expanded (8 units) bounds already contain the area center, do nothing. / [RU] Если расширенные на 8 границы игрока уже содержат центр области — ничего не делаем.
	if ( player->GetPhysics()->GetAbsBounds().Expand( 8 ).ContainsPoint( areaCenter ) ) {
		return false;
	}
	// [EN] Compute the walking path to the target area center; if none, return false. / [RU] Строит пеший путь к центру целевой области; если нет — возвращает false.
	if ( WalkPathToGoal( path, areaNum, origin, toAreaNum, areaCenter, TFL_WALK|TFL_AIR ) ) {
	// [EN] Desired direction is from origin to the immediate move goal. / [RU] Желаемое направление — от origin к ближайшей цели движения.
		dir = path.moveGoal - origin;
	// [EN] Halve the vertical component so the player turns less sharply up/down. / [RU] Уменьшает вертикальную составляющую вдвое, чтобы игрок меньше смотрел вверх/вниз.
		dir[2] *= 0.5f;
	// [EN] Normalize direction for angle conversion. / [RU] Нормализует направление для перевода в углы.
		dir.Normalize();
	// [EN] Compute the angle delta needed from current player view (cmdAngles + deltaViewAngles) to the path direction. / [RU] Вычисляет угловую дельту от текущего взгляда (cmdAngles + deltaViewAngles) к направлению пути.
		delta = dir.ToAngles() - player->cmdAngles - player->GetDeltaViewAngles();
	// [EN] Wrap delta into [-180, 180] degrees for shortest turn. / [RU] Приводит дельту к [-180, 180] градусам для кратчайшего поворота.
		delta.Normalize180();
	// [EN] Turn the view only 10% of the delta per call for a smooth debug nudge. / [RU] Доворачивает взгляд только на 10% дельты за вызов для плавного отладочного подтягивания.
		player->SetDeltaViewAngles( player->GetDeltaViewAngles() + delta * 0.1f );
	// [EN] Flatten direction (zero Z), normalize and scale to 100 units/s horizontal speed. / [RU] Обнуляет Z, нормализует и масштабирует до горизонтальной скорости 100 ед/с.
		dir[2] = 0.0f;
		dir.Normalize();
		dir *= 100.0f;
	// [EN] Preserve the player's current vertical velocity component. / [RU] Сохраняет текущую вертикальную скорость игрока.
		vel = physics->GetLinearVelocity();
	// [EN] Copy only vel[2] into the new velocity vector. / [RU] Переносит только vel[2] в новый вектор скорости.
		dir[2] = vel[2];
	// [EN] Apply the pull velocity to the player's physics; the engine moves the player as if walking. / [RU] Применяет скорость подтягивания к физике игрока; движок двигает его как при ходьбе.
		physics->SetLinearVelocity( dir );
	// [EN] Player was pulled/updated successfully. / [RU] Игрок успешно подтянут/обновлён.
		return true;
	}
	// [EN] No path to the target: report failure. / [RU] Пути к цели нет: сообщаем о неудаче.
	else {
		return false;
	}
}

/*
============
idAASLocal::RandomPullPlayer
============
*/
/*
====================
idAASLocal::RandomPullPlayer
[EN] Debug helper for navigation testing: tries to pull the player to the area
     in aas_pullPlayer; if that fails, picks a reachable (walk/fly) area using a
     random rotating scan, stores its number in aas_pullPlayer, and on the next
     successful pull shows the walking path to it. Quirk: scan has no break, so
     the last reachable area in circular order wins. Alters the player only
     when aas_randomPullPlayer debug cvar is enabled.
[RU] Отладочный помощник для проверки навигации: пытается подтянуть игрока к
     области из aas_pullPlayer; при неудаче выбирает достижимую (ходьба/полёт)
     область случайным круговым сканом, пишет её номер в aas_pullPlayer, а при
     успешном подтягивании показывает пеший путь к ней. Особенность: в скане нет
     break, поэтому выбирается последняя достижимая область в круговом порядке.
     Меняет игрока только при включённом отладочном cvar aas_randomPullPlayer.
====================
*/
void idAASLocal::RandomPullPlayer( const idVec3 &origin ) const {
	// [EN] rnd — random starting area offset, i — scan index, n — current circular area index. / [RU] rnd — случайное начальное смещение, i — индекс скана, n — текущий круговой индекс области.
	int rnd, i, n;

	// [EN] If pulling to the configured aas_pullPlayer area fails, choose a new reachable area. / [RU] Если подтягивание к области из aas_pullPlayer не удалось, выбираем новую достижимую область.
	if ( !PullPlayer( origin, aas_pullPlayer.GetInteger() ) ) {

	// [EN] Pick a random fractional start index scaled to the area count. / [RU] Выбирает случайную дробную стартовую точку в диапазоне числа областей.
		rnd = gameLocal.random.RandomFloat() * file->GetNumAreas();

	// [EN] Scan every area once starting from the random offset (circularly). / [RU] Просматривает все области по разу, начиная со случайного смещения (по кругу).
		for ( i = 0; i < file->GetNumAreas(); i++ ) {
	// [EN] Current circular index (rnd+i) modulo area count. / [RU] Текущий круговой индекс (rnd+i) по модулю числа областей.
			n = (rnd + i) % file->GetNumAreas();
	// [EN] Consider only areas reachable by walking or flying; remember the last such one (no break). / [RU] Учитывает только области для ходьбы или полёта; запоминает последнюю подходящую (без break).
			if ( file->GetArea( n ).flags & (AREA_REACHABLE_WALK|AREA_REACHABLE_FLY) ) {
	// [EN] Store the chosen area number into aas_pullPlayer for the next Test() pass. / [RU] Записывает выбранный номер области в aas_pullPlayer для следующего прохода Test().
				aas_pullPlayer.SetInteger( n );
			}
		}
	// [EN] Pull succeeded this call: visualize the walking path to that area center. / [RU] Подтягивание в этом вызове удалось: показываем пеший путь к центру этой области.
	} else {
	// [EN] Draw the walking path from origin to the current aas_pullPlayer area center. / [RU] Рисует пеший путь от origin к центру текущей области aas_pullPlayer.
		ShowWalkPath( origin, aas_pullPlayer.GetInteger(), AreaCenter( aas_pullPlayer.GetInteger() ) );
	}
}

/*
============
idAASLocal::ShowPushIntoArea
============
*/
/*
====================
idAASLocal::ShowPushIntoArea
[EN] Debug-draws how PushPointIntoAreaNum corrects origin: finds the
     reachable area, pushes a copy of the point inside the area polygon, and
     draws a green arrow from the original point to the corrected one. Shows the
     small navigation snap AI uses when a point is just outside an area.
[RU] Отладочно показывает, как PushPointIntoAreaNum корректирует origin: находит
     достижимую область, сдвигает копию точки внутрь полигона области и рисует
     зелёную стрелку от исходной точки к исправленной. Показывает сдвиг, который
     навигация AI делает, когда точка чуть вне области.
====================
*/
void idAASLocal::ShowPushIntoArea( const idVec3 &origin ) const {
	// [EN] Reachable area number found for the point. / [RU] Номер достижимой области для точки.
	int areaNum;
	// [EN] Copy of origin that gets pushed into the area. / [RU] Копия origin, сдвигаемая внутрь области.
	idVec3 target;

	// [EN] Start target as origin, find its area and push the copy inside. / [RU] Старт target = origin, поиск области и сдвиг копии внутрь.
	target = origin;
	areaNum = PointReachableAreaNum( target, DefaultSearchBounds(), (AREA_REACHABLE_WALK|AREA_REACHABLE_FLY) );
	// [EN] Correct target so it lies inside the found area polygon. / [RU] Корректирует target, чтобы точка лежала внутри полигона области.
	PushPointIntoAreaNum( areaNum, target );
	// [EN] Green arrow from the original point to the corrected point. / [RU] Зелёная стрелка от исходной точки к исправленной.
	gameRenderWorld->DebugArrow( colorGreen, origin, target, 1 );
}

/*
============
idAASLocal::Test
============
*/
/*
====================
idAASLocal::Test
[EN] Entry point for the AAS developer test overlay: called every debug frame
     (idGameLocal::RunDebugInfo) when aas_test >= 0. Dispatches to all enabled
     aas_* debug displays: random/configured player pulling, walk path, fly path,
     hide/cover area, current area info, wall edges and push-into-area snap.
     Purely diagnostic; does not change AI/gameplay except pulling the player
     when those explicit debug cvars are set.
[RU] Точка входа отладочного оверлея AAS: вызывается каждый отладочный кадр
     (idGameLocal::RunDebugInfo) при aas_test >= 0. Запускает включённые
     отладочные режимы aas_*: случайное/заданное подтягивание игрока, пеший путь,
     путь полёта, область укрытия, информацию текущей области, рёбра стен и сдвиг
     точки внутрь области. Только диагностика; не меняет AI/геймплей, кроме
     подтягивания игрока при явно включённых отладочных cvar.
====================
*/
void idAASLocal::Test( const idVec3 &origin ) {

	// [EN] Do nothing until an AAS file is loaded. / [RU] Ничего не делать, пока файл AAS не загружен.
	if ( !file ) {
		return;
	}

	// [EN] aas_randomPullPlayer: enable random destination pulling test. / [RU] aas_randomPullPlayer: тест подтягивания к случайной области.
	if ( aas_randomPullPlayer.GetBool() ) {
		RandomPullPlayer( origin );
	}
	// [EN] aas_pullPlayer within valid area range: show path to it and pull the player. / [RU] aas_pullPlayer в допустимом диапазоне: путь к области и подтягивание игрока.
	if ( ( aas_pullPlayer.GetInteger() > 0 ) && ( aas_pullPlayer.GetInteger() < file->GetNumAreas() ) ) {
		ShowWalkPath( origin, aas_pullPlayer.GetInteger(), AreaCenter( aas_pullPlayer.GetInteger() ) );
		PullPlayer( origin, aas_pullPlayer.GetInteger() );
	}
	// [EN] aas_showPath within range: draw walking path to that area's center. / [RU] aas_showPath в диапазоне: нарисовать пеший путь к центру области.
	if ( ( aas_showPath.GetInteger() > 0 ) && ( aas_showPath.GetInteger() < file->GetNumAreas() ) ) {
		ShowWalkPath( origin, aas_showPath.GetInteger(), AreaCenter( aas_showPath.GetInteger() ) );
	}
	// [EN] aas_showFlyPath within range: draw flying path to that area's center. / [RU] aas_showFlyPath в диапазоне: нарисовать путь полёта к центру области.
	if ( ( aas_showFlyPath.GetInteger() > 0 ) && ( aas_showFlyPath.GetInteger() < file->GetNumAreas() ) ) {
		ShowFlyPath( origin, aas_showFlyPath.GetInteger(), AreaCenter( aas_showFlyPath.GetInteger() ) );
	}
	// [EN] aas_showHideArea within range: visualize best cover area hidden from that area. / [RU] aas_showHideArea в диапазоне: показать лучшее укрытие, скрытое от этой области.
	if ( ( aas_showHideArea.GetInteger() > 0 ) && ( aas_showHideArea.GetInteger() < file->GetNumAreas() ) ) {
		ShowHideArea( origin, aas_showHideArea.GetInteger() );
	}
	// [EN] aas_showAreas: print and draw the AAS area under the player. / [RU] aas_showAreas: напечатать и нарисовать область AAS под игроком.
	if ( aas_showAreas.GetBool() ) {
		ShowArea( origin );
	}
	// [EN] aas_showWallEdges: draw walk wall edges around the player. / [RU] aas_showWallEdges: нарисовать пешие рёбра стен около игрока.
	if ( aas_showWallEdges.GetBool() ) {
		ShowWallEdges( origin );
	}
	// [EN] aas_showPushIntoArea: draw the snap arrow of origin into its area. / [RU] aas_showPushIntoArea: нарисовать стрелку сдвига origin внутрь его области.
	if ( aas_showPushIntoArea.GetBool() ) {
		ShowPushIntoArea( origin );
	}
}
