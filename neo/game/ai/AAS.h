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
[EN] File overview (AAS.h): Area Awareness System navigation interface.
     AAS files store precomputed walkable/flyable areas of a map; monsters and
     NPCs query them to find paths, avoid walls/obstacles, know where they can
     reach and how long it takes. This is AI navigation data, not rendering.
[RU] Обзор файла (AAS.h): интерфейс навигационной системы Area Awareness
     System. AAS-файлы хранят предрассчитанные проходимые/летаемые области карты;
     монстры и NPC спрашивают их, чтобы искать путь, обходить стены/препятствия,
     понимать достижимость и время в пути. Это навигационные данные ИИ, а не рендер.
=============================================================================
*/
#ifndef __AAS_H__
#define __AAS_H__

/*
===============================================================================

	Area Awareness System

===============================================================================
*/

/* [EN] Path segment types returned by AAS routing: WALK (go straight on foot), WALKOFFLEDGE (step/fall off a ledge), BARRIERJUMP (jump over/onto a barrier), JUMP (generic jump link). Tells AI how to traverse the next link. [RU] Типы сегментов пути в маршрутизации AAS: WALK (идти пешком), WALKOFFLEDGE (шагнуть/упасть с уступа), BARRIERJUMP (прыжок через/на препятствие), JUMP (общий прыжок). Подсказывают ИИ, как пройти очередную связь. */
enum {
	PATHTYPE_WALK,
	PATHTYPE_WALKOFFLEDGE,
	PATHTYPE_BARRIERJUMP,
	PATHTYPE_JUMP
};

/*
====================
aasPath_s / aasPath_t
[EN] One navigation step produced by WalkPathToGoal/FlyPathToGoal: how to move
     (type), where to aim (moveGoal) in which area (moveAreaNum), an optional
     secondary aim point for complex geometry, and the reachability link used.
     AI code follows this to walk/fly toward its target without hitting walls.
[RU] Один шаг навигации из WalkPathToGoal/FlyPathToGoal: как двигаться (type),
     куда целиться (moveGoal) в какой области (moveAreaNum), необязательная вторая
     точка для сложной геометрии и использованная связь reachability.
     ИИ следует этому, чтобы идти/лететь к цели, не врезаясь в стены.
====================
*/
typedef struct aasPath_s {
	// [EN] Kind of movement for this step (PATHTYPE_WALK, WALKOFFLEDGE, BARRIERJUMP or JUMP); drives AI jump/walk behavior. / [RU] Тип движения на шаге (PATHTYPE_WALK, WALKOFFLEDGE, BARRIERJUMP или JUMP); определяет, идти ИИ или прыгать.
	int							type;			// path type
	// [EN] World-space point the AI should move toward for this step. / [RU] Мировая точка, к которой ИИ должен двигаться на этом шаге.
	idVec3						moveGoal;		// point the AI should move towards
	// [EN] Area number containing moveGoal; used to update the AI's current area and continue routing. / [RU] Номер области, содержащей moveGoal; по нему ИИ обновляет текущую область и продолжает маршрут.
	int							moveAreaNum;	// number of the area the AI should move towards
	// [EN] Secondary move point used for complex paths/steering (e.g. corner or jump landing). / [RU] Вторая точка движения для сложных путей/управления (например, угол или место приземления).
	idVec3						secondaryGoal;	// secondary move goal for complex navigation
	// [EN] Reachability link chosen for this step (edge/portal metadata connecting areas). / [RU] Выбранная связь достижимости (метаданные ребра/портала между областями).
	const idReachability *		reachability;	// reachability used for navigation
} aasPath_t;


/*
====================
aasGoal_s / aasGoal_t
[EN] Navigation goal returned by FindNearestGoal: the area number and world
     position of a reachable point that satisfies the caller's filter/callback.
     AI uses it to pick patrol/cover/attack positions.
[RU] Навигационная цель из FindNearestGoal: номер области и мировая позиция
     достижимой точки, удовлетворяющей фильтру/колбэку вызывающего.
     ИИ использует её для выбора позиций патруля/укрытия/атаки.
====================
*/
typedef struct aasGoal_s {
	// [EN] Number of the AAS area containing this goal point. / [RU] Номер области AAS, содержащей эту точку цели.
	int							areaNum;		// area the goal is in
	// [EN] World-space position of the goal for the AI to move to. / [RU] Мировая позиция цели для перемещения ИИ.
	idVec3						origin;			// position of goal
} aasGoal_t;


/*
====================
aasObstacle_s / aasObstacle_t
[EN] Axis-aligned obstacle box passed to FindNearestGoal/routing so the AI
     avoids temporary blockers (other characters, vehicles, moving doors).
     expAbsBounds is the box expanded by the agent radius used for clearance.
[RU] Ось-ориентированный бокс препятствия для FindNearestGoal/маршрутизации,
     чтобы ИИ обходил временные преграды (персонажей, транспорт, движущиеся двери).
     expAbsBounds — бокс, расширенный на радиус агента для запаса.
====================
*/
typedef struct aasObstacle_s {
	// [EN] Exact world-space bounds of the obstacle. / [RU] Точные мировые границы препятствия.
	idBounds					absBounds;		// absolute bounds of obstacle
	// [EN] Expanded bounds (obstacle plus clearance margin for the navigating agent). / [RU] Расширенные границы (препятствие плюс запас для движущегося агента).
	idBounds					expAbsBounds;	// expanded absolute bounds of obstacle
} aasObstacle_t;

/*
====================
idAASCallback
[EN] Abstract filter used by FindNearestGoal: TestArea is called for candidate
     areas and returns true when an area is acceptable (e.g. good cover or valid
     attack spot). Lets game code choose AI goals without changing AAS storage.
[RU] Абстрактный фильтр для FindNearestGoal: TestArea вызывается для областей-
     кандидатов и возвращает true, если область подходит (например, укрытие или
     точка атаки). Позволяет игровому коду выбирать цели ИИ без изменения AAS.
====================
*/
class idAASCallback {
public:
	// [EN] Virtual destructor: allows deleting concrete callback implementations through idAASCallback*. / [RU] Виртуальный деструктор: позволяет удалять реализации колбэка через idAASCallback*.
	virtual						~idAASCallback() {};
	/*
	[EN] TestArea: returns true if areaNum is an acceptable goal for the AI
	     (for example, provides cover or line of sight); called during FindNearestGoal.
	[RU] TestArea: возвращает true, если область areaNum подходит как цель ИИ
	     (например, даёт укрытие или линию видимости); вызывается в FindNearestGoal.
	@param aas [EN] AAS instance being queried / [RU] Экземпляр AAS для запроса
	@param areaNum [EN] Candidate area number / [RU] Номер области-кандидата
	@return [EN] True if the area is acceptable / [RU] true, если область подходит
	*/
	virtual	bool				TestArea( const class idAAS *aas, int areaNum ) = 0;
};

// [EN] Opaque handle returned by AddObstacle and accepted by RemoveObstacle; lets game code remove the exact dynamic obstacle later. / [RU] Непрозрачный дескриптор из AddObstacle для RemoveObstacle; позволяет игровому коду позже удалить конкретное динамическое препятствие.
typedef int aasHandle_t;

/*
====================
idAAS
[EN] Abstract Area Awareness System interface used by AI: loads map AAS data,
     finds areas/reachability, computes walk/fly paths and travel times, handles
     dynamic obstacles and disabled areas. Changing AAS state changes where and
     how monsters can move, but does not render anything.
[RU] Абстрактный интерфейс Area Awareness System для ИИ: загружает AAS-данные
     карты, находит области/достижимость, строит пути ходьбы/полёта и время в
     пути, обрабатывает динамические препятствия и отключённые области. Изменение
     состояния AAS меняет, куда и как могут ходить монстры, но ничего не рисует.
====================
*/
class idAAS {
public:
	/*
	[EN] Alloc: creates and returns a new platform AAS object (idAASLocal); caller
	     owns it and deletes it via the virtual destructor. Needed before loading a map.
	[RU] Alloc: создаёт и возвращает новый объект AAS (idAASLocal); вызывающий
	     владеет им и удаляет через виртуальный деструктор. Нужен до загрузки карты.
	@return [EN] New AAS instance / [RU] Новый экземпляр AAS
	*/
	static idAAS *				Alloc( void );
	// [EN] Pure virtual destructor: releases AAS data when the game/map unloads it. / [RU] Чисто виртуальный деструктор: освобождает данные AAS при выгрузке карты/игры.
	virtual						~idAAS( void ) = 0;
								// Initialize for the given map.
	/*
	[EN] Init: loads the AAS file for the named map and verifies its CRC; false
	     means no navigation data, so monsters on this map cannot path and stand still.
	[RU] Init: загружает AAS-файл для карты и сверяет CRC; false означает отсутствие
	     навигационных данных, поэтому монстры на карте не могут строить путь и стоят.
	@param mapName [EN] Map name used to find the .aas file / [RU] Имя карты для поиска .aas-файла
	@param mapFileCRC [EN] CRC of the map file that the AAS data must match / [RU] CRC файла карты, с которым должны совпасть AAS-данные
	@return [EN] True if the AAS file loaded / [RU] true, если AAS-файл загружен
	*/
	virtual bool				Init( const idStr &mapName, unsigned int mapFileCRC ) = 0;
								// Print AAS stats.
	/*
	[EN] Stats: prints AAS statistics (areas, portals, memory) to the console;
	     developer diagnostic only, no gameplay effect.
	[RU] Stats: печатает статистику AAS (области, порталы, память) в консоль;
	     только отладочная диагностика, на геймплей не влияет.
	*/
	virtual void				Stats( void ) const = 0;
								// Test from the given origin.
	/*
	[EN] Test: prints/visualizes how AAS treats the given origin point; developer
	     debugging tool, does not change AI navigation.
	[RU] Test: проверяет и выводит, как AAS обрабатывает заданную точку; инструмент
	     отладки, не меняет навигацию ИИ.
	@param origin [EN] World point to test / [RU] Мировая точка для проверки
	*/
	virtual void				Test( const idVec3 &origin ) = 0;
								// Get the AAS settings.
	/*
	[EN] GetSettings: returns the AAS settings (agent bounds, walk/step/jump
	     speeds, gravity) loaded from the AAS file; AI movement uses these limits.
	[RU] GetSettings: возвращает настройки AAS (габариты агента, скорости ходьбы/
	     шага/прыжка, гравитацию) из AAS-файла; ИИ учитывает эти ограничения.
	@return [EN] Read-only AAS settings / [RU] Настройки AAS только для чтения
	*/
	virtual const idAASSettings *GetSettings( void ) const = 0;
								// Returns the number of the area the origin is in.
	/*
	[EN] PointAreaNum: returns the number of the area containing origin, or 0 if
	     the point is in solid/void; used to tell whether an entity is on navigation data.
	[RU] PointAreaNum: возвращает номер области, содержащей origin, или 0, если
	     точка в стене/пустоте; показывает, находится ли сущность на навигационных данных.
	@param origin [EN] World position to look up / [RU] Мировая позиция для поиска
	@return [EN] Area number or 0 / [RU] Номер области или 0
	*/
	virtual int					PointAreaNum( const idVec3 &origin ) const = 0;
								// Returns the number of the nearest reachable area for the given point.
	/*
	[EN] PointReachableAreaNum: returns the nearest area reachable from a point
	     with the given bounding box and area flags; used to place an AI on the navmesh.
	[RU] PointReachableAreaNum: возвращает ближайшую достижимую область для точки с
	     заданным bounding box и флагами areas; используется, чтобы поставить ИИ на навмеш.
	@param origin [EN] World position to start from / [RU] Мировая позиция для старта
	@param bounds [EN] Bounding box of the AI/entity / [RU] Габаритный бокс ИИ/сущности
	@param areaFlags [EN] Allowed area flags mask / [RU] Маска разрешённых флагов областей
	@return [EN] Reachable area number or 0 / [RU] Номер достижимой области или 0
	*/
	virtual int					PointReachableAreaNum( const idVec3 &origin, const idBounds &bounds, const int areaFlags ) const = 0;
								// Returns the number of the first reachable area in or touching the bounds.
	/*
	[EN] BoundsReachableAreaNum: returns the first reachable area that overlaps
	     the given bounds; used for large monsters/objects occupying several areas.
	[RU] BoundsReachableAreaNum: возвращает первую достижимую область, пересекающую
	     заданные границы; используется для больших монстров/объектов в нескольких областях.
	@param bounds [EN] Bounding box to test / [RU] Проверяемый bounding box
	@param areaFlags [EN] Allowed area flags mask / [RU] Маска разрешённых флагов областей
	@return [EN] Reachable area number or 0 / [RU] Номер достижимой области или 0
	*/
	virtual int					BoundsReachableAreaNum( const idBounds &bounds, const int areaFlags ) const = 0;
								// Push the point into the area.
	/*
	[EN] PushPointIntoAreaNum: moves origin inside the given area if it is slightly
	     outside (near wall/edge); prevents AI from being stuck in invalid space.
	[RU] PushPointIntoAreaNum: сдвигает origin внутрь указанной области, если точка
	     чуть снаружи (у стены/края); не даёт ИИ застрять в неверном месте.
	@param areaNum [EN] Target area number / [RU] Номер целевой области
	@param origin [EN] Point to adjust in place / [RU] Точка для корректировки на месте
	*/
	virtual void				PushPointIntoAreaNum( int areaNum, idVec3 &origin ) const = 0;
								// Returns a reachable point inside the given area.
	/*
	[EN] AreaCenter: returns a reachable world point near the center of a given
	     area; used for AI anchors, spawning or debug display.
	[RU] AreaCenter: возвращает достижимую мировую точку около центра области;
	     используется для якорей ИИ, спавна или отладочного отображения.
	@param areaNum [EN] Area number / [RU] Номер области
	@return [EN] World-space center point / [RU] Мировая точка в центре
	*/
	virtual idVec3				AreaCenter( int areaNum ) const = 0;
								// Returns the area flags.
	/*
	[EN] AreaFlags: returns the flags of an area (contents/type such as water,
	     ladder, portal) that influence whether AI may use it.
	[RU] AreaFlags: возвращает флаги области (содержимое/тип: вода, лестница, портал),
	     которые влияют на разрешение ИИ использовать её.
	@param areaNum [EN] Area number / [RU] Номер области
	@return [EN] Area flags bitmask / [RU] Битовая маска флагов области
	*/
	virtual int					AreaFlags( int areaNum ) const = 0;
								// Returns the travel flags for traveling through the area.
	/*
	[EN] AreaTravelFlags: returns which travel types are allowed through an area
	     (walk, swim, crouch, fly, etc.); routing checks these flags to choose paths.
	[RU] AreaTravelFlags: возвращает разрешённые способы передвижения через область
	     (ходьба, плавание, присед, полёт и т.п.); маршрутизация проверяет их при выборе пути.
	@param areaNum [EN] Area number / [RU] Номер области
	@return [EN] Travel flags bitmask / [RU] Битовая маска флагов передвижения
	*/
	virtual int					AreaTravelFlags( int areaNum ) const = 0;
								// Trace through the areas and report the first collision.
	/*
	[EN] Trace: traces a line through AAS areas from start to end and fills trace
	     with the first AAS collision/area data; used for AI movement/visibility
	     checks, not for bullet/rendering collision.
	[RU] Trace: трассирует линию по областям AAS от start до end и заполняет trace
	     данными первого столкновения/области AAS; используется для проверки движения/
	     видимости ИИ, а не для пуль и рендера.
	@param trace [EN] Output trace structure / [RU] Выходная структура трейса
	@param start [EN] World start point / [RU] Мировая начальная точка
	@param end [EN] World end point / [RU] Мировая конечная точка
	@return [EN] True if the line is blocked / [RU] true, если линия заблокирована
	*/
	virtual bool				Trace( aasTrace_t &trace, const idVec3 &start, const idVec3 &end ) const = 0;
								// Get a plane for a trace.
	/* [EN] GetPlane: returns the plane geometry used by a trace/wall plane index; helps AI/path code understand obstacle orientation. [RU] GetPlane: возвращает плоскость по индексу плоскости трейса/стены; помогает коду ИИ/пути понять ориентацию препятствия. @param planeNum [EN] Plane index from a trace / [RU] Индекс плоскости из трейса */
	virtual const idPlane &		GetPlane( int planeNum ) const = 0;
								// Get wall edges.
	/*
	[EN] GetWallEdges: collects edge numbers of wall/area boundaries near an area
	     and bounds filtered by travelFlags; used by AI to follow walls, strafe or patch.
	[RU] GetWallEdges: собирает номера рёбер границ стен/областей около области и
	     границ с фильтром travelFlags; ИИ использует их для обхода стен, стрейфа или патчинга.
	@param areaNum [EN] Current area number / [RU] Номер текущей области
	@param bounds [EN] Search bounds / [RU] Границы поиска
	@param travelFlags [EN] Travel flags filter / [RU] Фильтр флагов передвижения
	@param edges [EN] Output array of edge numbers / [RU] Выходной массив номеров рёбер
	@param maxEdges [EN] Capacity of edges / [RU] Ёмкость массива edges
	@return [EN] Number of collected edges / [RU] Число собранных рёбер
	*/
	virtual int					GetWallEdges( int areaNum, const idBounds &bounds, int travelFlags, int *edges, int maxEdges ) const = 0;
								// Sort the wall edges to create continuous sequences of walls.
	/* [EN] SortWallEdges: orders wall edge numbers into continuous wall sequences so AI can follow a wall from start to end. [RU] SortWallEdges: упорядочивает номера рёбер в непрерывные последовательности стен, чтобы ИИ мог следовать вдоль стены. @param edges [EN] Edge numbers to sort in place / [RU] Номера рёбер для сортировки на месте @param numEdges [EN] Edge count / [RU] Число рёбер */
	virtual void				SortWallEdges( int *edges, int numEdges ) const = 0;
								// Get the vertex numbers for an edge.
	/* [EN] GetEdgeVertexNumbers: returns the two vertex indices of an AAS edge; used for geometric queries and debug drawing. [RU] GetEdgeVertexNumbers: возвращает индексы двух вершин ребра AAS; используется для геометрии и отладки. @param edgeNum [EN] Edge number / [RU] Номер ребра @param verts [EN] Output two vertex indices / [RU] Выходной массив из двух индексов вершин */
	virtual void				GetEdgeVertexNumbers( int edgeNum, int verts[2] ) const = 0;
								// Get an edge.
	/* [EN] GetEdge: returns world-space start and end points of an AAS edge; used for wall following and navigation geometry. [RU] GetEdge: возвращает мировые начальную и конечную точки ребра AAS; используется для обхода стен и навигационной геометрии. @param edgeNum [EN] Edge number / [RU] Номер ребра @param start [EN] Output start point / [RU] Выходная начальная точка @param end [EN] Output end point / [RU] Выходная конечная точка */
	virtual void				GetEdge( int edgeNum, idVec3 &start, idVec3 &end ) const = 0;
								// Find all areas within or touching the bounds with the given contents and disable/enable them for routing.
	/*
	[EN] SetAreaState: disables or re-enables all areas inside bounds matching
	     areaContents for routing; used for doors, elevators or scripted blockers so
	     AI stops routing through closed passages and re-routes when opened.
	[RU] SetAreaState: отключает или снова включает для маршрутизации области внутри
	     bounds с указанным areaContents; нужно для дверей, лифтов и скриптовых преград,
	     чтобы ИИ не шёл через закрытый проход и перестроил путь после открытия.
	@param bounds [EN] Region of areas to change / [RU] Область изменяемых зон
	@param areaContents [EN] Contents/flag mask of affected areas / [RU] Маска содержимого/флагов затрагиваемых областей
	@param disabled [EN] True to disable routing through them / [RU] true — отключить маршрутизацию через них
	@return [EN] True if any area changed / [RU] true, если изменилась хотя бы одна область
	*/
	virtual bool				SetAreaState( const idBounds &bounds, const int areaContents, bool disabled ) = 0;
								// Add an obstacle to the routing system.
	/*
	[EN] AddObstacle: registers a temporary axis-aligned bounds obstacle for AI
	     routing and returns a handle; used by moving blockers so monsters path around.
	[RU] AddObstacle: регистрирует временное препятствие-бокс для маршрутизации ИИ
	     и возвращает дескриптор; используется для движущихся преград, чтобы монстры их обходили.
	@param bounds [EN] World-space obstacle bounds / [RU] Мировые границы препятствия
	@return [EN] Handle for RemoveObstacle / [RU] Дескриптор для RemoveObstacle
	*/
	virtual aasHandle_t			AddObstacle( const idBounds &bounds ) = 0;
								// Remove an obstacle from the routing system.
	/* [EN] RemoveObstacle: removes a previously added dynamic obstacle by handle so AI can route through that place again. [RU] RemoveObstacle: удаляет ранее добавленное динамическое препятствие по дескриптору, чтобы ИИ снова мог идти через это место. @param handle [EN] Handle from AddObstacle / [RU] Дескриптор из AddObstacle */
	virtual void				RemoveObstacle( const aasHandle_t handle ) = 0;
								// Remove all obstacles from the routing system.
	// [EN] RemoveAllObstacles: clears all dynamic obstacles at once (level reset/unload) so routing returns to static AAS data. / [RU] RemoveAllObstacles: сбрасывает все динамические препятствия сразу (сброс/выгрузка уровня), возвращая маршрутизацию к статическим данным AAS.
	virtual void				RemoveAllObstacles( void ) = 0;
								// Returns the travel time towards the goal area in 100th of a second.
	/*
	[EN] TravelTimeToGoalArea: returns travel time toward goalAreaNum in 1/100 s
	     (0 means unreachable); AI compares options and picks the fastest target/path.
	[RU] TravelTimeToGoalArea: возвращает время в пути до goalAreaNum в сотых долях
	     секунды (0 — недостижимо); ИИ сравнивает варианты и выбирает быстрейшую цель/путь.
	@param areaNum [EN] Start area / [RU] Начальная область
	@param origin [EN] Start world position / [RU] Начальная мировая позиция
	@param goalAreaNum [EN] Destination area / [RU] Целевая область
	@param travelFlags [EN] Allowed travel types / [RU] Разрешённые типы передвижения
	@return [EN] Travel time in 1/100 s, 0 if unreachable / [RU] Время в 1/100 с, 0 если недостижимо
	*/
	virtual int					TravelTimeToGoalArea( int areaNum, const idVec3 &origin, int goalAreaNum, int travelFlags ) const = 0;
								// Get the travel time and first reachability to be used towards the goal, returns true if there is a path.
	/*
	[EN] RouteToGoalArea: finds travel time and the first reachability link toward
	     the goal; returns false if no path exists. Core query for AI path following.
	[RU] RouteToGoalArea: находит время в пути и первую связь достижимости к цели;
	     возвращает false, если пути нет. Основной запрос для движения ИИ по маршруту.
	@param areaNum [EN] Start area / [RU] Начальная область
	@param origin [EN] Start position / [RU] Начальная позиция
	@param goalAreaNum [EN] Destination area / [RU] Целевая область
	@param travelFlags [EN] Allowed travel types / [RU] Разрешённые типы передвижения
	@param travelTime [EN] Output travel time in 1/100 s / [RU] Выходное время в 1/100 с
	@param reach [EN] Output first reachability link / [RU] Выходная первая связь достижимости
	@return [EN] True if a route exists / [RU] true, если маршрут существует
	*/
	virtual bool				RouteToGoalArea( int areaNum, const idVec3 origin, int goalAreaNum, int travelFlags, int &travelTime, idReachability **reach ) const = 0;
								// Creates a walk path towards the goal.
	/*
	[EN] WalkPathToGoal: builds the next walking step toward the goal and fills
	     path (type, move goal, area, link); false means no walking path. Directly
	     controls how walking monsters chase or patrol the player.
	[RU] WalkPathToGoal: строит следующий шаг ходьбы к цели и заполняет path
	     (тип, цель движения, область, связь); false — пешего пути нет. Напрямую
	     определяет, как ходячие монстры преследуют игрока или патрулируют.
	@param path [EN] Output next path step / [RU] Выходной следующий шаг пути
	@param areaNum [EN] Current area / [RU] Текущая область
	@param origin [EN] Current world position / [RU] Текущая мировая позиция
	@param goalAreaNum [EN] Goal area / [RU] Целевая область
	@param goalOrigin [EN] Goal world position / [RU] Целевая мировая позиция
	@param travelFlags [EN] Allowed travel types / [RU] Разрешённые типы передвижения
	@return [EN] True if a path step was built / [RU] true, если шаг пути построен
	*/
	virtual bool				WalkPathToGoal( aasPath_t &path, int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags ) const = 0;
								// Returns true if one can walk along a straight line from the origin to the goal origin.
	/*
	[EN] WalkPathValid: checks whether the AI can walk straight from origin to
	     goalOrigin and returns the valid end point/area if blocked earlier; used
	     to clip/simplify movement and avoid walking into walls.
	[RU] WalkPathValid: проверяет, может ли ИИ идти прямо от origin до goalOrigin,
	     и возвращает допустимую конечную точку/область при более раннем препятствии;
	     обрезает/упрощает движение и не даёт упереться в стену.
	@param areaNum [EN] Start area / [RU] Начальная область
	@param origin [EN] Start position / [RU] Начальная позиция
	@param goalAreaNum [EN] Goal area / [RU] Целевая область
	@param goalOrigin [EN] Goal position / [RU] Позиция цели
	@param travelFlags [EN] Allowed travel types / [RU] Разрешённые типы передвижения
	@param endPos [EN] Output reachable end point / [RU] Выходная достижимая конечная точка
	@param endAreaNum [EN] Output area of endPos / [RU] Выходная область точки endPos
	@return [EN] True if the full straight path is valid / [RU] true, если прямой путь полностью допустим
	*/
	virtual bool				WalkPathValid( int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags, idVec3 &endPos, int &endAreaNum ) const = 0;
								// Creates a fly path towards the goal.
	/*
	[EN] FlyPathToGoal: same as WalkPathToGoal but for flying navigation
	     (flying monsters/projectiles); fills path with the next flying step.
	[RU] FlyPathToGoal: то же, что WalkPathToGoal, но для полёта (летающие монстры/
	     снаряды); заполняет path следующим шагом полёта.
	@param path [EN] Output next path step / [RU] Выходной следующий шаг пути
	@param areaNum [EN] Current area / [RU] Текущая область
	@param origin [EN] Current world position / [RU] Текущая мировая позиция
	@param goalAreaNum [EN] Goal area / [RU] Целевая область
	@param goalOrigin [EN] Goal world position / [RU] Целевая мировая позиция
	@param travelFlags [EN] Allowed travel types / [RU] Разрешённые типы передвижения
	@return [EN] True if a flying path step was built / [RU] true, если шаг полёта построен
	*/
	virtual bool				FlyPathToGoal( aasPath_t &path, int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags ) const = 0;
								// Returns true if one can fly along a straight line from the origin to the goal origin.
	/* [EN] FlyPathValid: checks a straight flying segment and returns its valid end point/area; used for flying AI steering. [RU] FlyPathValid: проверяет прямой отрезок полёта и возвращает допустимую конечную точку/область; используется для управления летающим ИИ. @param areaNum [EN] Start area / [RU] Начальная область @param origin [EN] Start position / [RU] Начальная позиция @param goalAreaNum [EN] Goal area / [RU] Целевая область @param goalOrigin [EN] Goal position / [RU] Позиция цели @param travelFlags [EN] Allowed travel types / [RU] Разрешённые типы передвижения @param endPos [EN] Output valid end point / [RU] Выходная допустимая конечная точка @param endAreaNum [EN] Output area of endPos / [RU] Выходная область endPos @return [EN] True if full segment is valid / [RU] true, если весь отрезок допустим */
	virtual bool				FlyPathValid( int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags, idVec3 &endPos, int &endAreaNum ) const = 0;
								// Show the walk path from the origin towards the area.
	/* [EN] ShowWalkPath: draws/debug-prints the walking path to a goal for developers; does not move AI by itself. [RU] ShowWalkPath: рисует/печатает пеший путь к цели для разработчиков; сам ИИ не двигает. @param origin [EN] Start point / [RU] Начальная точка @param goalAreaNum [EN] Goal area / [RU] Целевая область @param goalOrigin [EN] Goal point / [RU] Точка цели */
	virtual void				ShowWalkPath( const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin ) const = 0;
								// Show the fly path from the origin towards the area.
	/* [EN] ShowFlyPath: draws/debug-prints the flying path to a goal for developers; debug only. [RU] ShowFlyPath: рисует/печатает путь полёта к цели для разработчиков; только отладка. @param origin [EN] Start point / [RU] Начальная точка @param goalAreaNum [EN] Goal area / [RU] Целевая область @param goalOrigin [EN] Goal point / [RU] Точка цели */
	virtual void				ShowFlyPath( const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin ) const = 0;
								// Find the nearest goal which satisfies the callback.
	/*
	[EN] FindNearestGoal: searches areas around origin for the cheapest reachable
	     goal satisfying callback (and avoiding obstacles), fills goal; used by AI to
	     choose patrol points, cover or attack positions.
	[RU] FindNearestGoal: ищет вокруг origin ближайшую достижимую область-цель,
	     удовлетворяющую callback (и обходящую препятствия), заполняет goal; ИИ
	     использует её для патрульных точек, укрытий или позиций атаки.
	@param goal [EN] Output chosen goal / [RU] Выходная выбранная цель
	@param areaNum [EN] Current AI area / [RU] Текущая область ИИ
	@param origin [EN] Current AI position / [RU] Текущая позиция ИИ
	@param target [EN] Target to stay near / [RU] Цель, рядом с которой искать
	@param travelFlags [EN] Allowed travel types / [RU] Разрешённые типы передвижения
	@param obstacles [EN] Optional obstacle array / [RU] Необязательный массив препятствий
	@param numObstacles [EN] Number of obstacles / [RU] Число препятствий
	@param callback [EN] Filter deciding acceptable areas / [RU] Фильтр допустимых областей
	@return [EN] True if a goal was found / [RU] true, если цель найдена
	*/
	virtual bool				FindNearestGoal( aasGoal_t &goal, int areaNum, const idVec3 origin, const idVec3 &target, int travelFlags, aasObstacle_t *obstacles, int numObstacles, idAASCallback &callback ) const = 0;
};

// [EN] End of AAS navigation header include guard. / [RU] Конец стража включения заголовка навигации AAS.
#endif /* !__AAS_H__ */
