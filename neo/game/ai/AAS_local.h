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
[EN] File overview (AAS_local.h): concrete Area Awareness System implementation
     (idAASLocal) and its routing caches/obstacles. Loads .aas navigation data,
     computes travel times between areas/clusters, caches routes for fast AI
     queries, tracks dynamic obstacles and disabled areas, and builds walk/fly
     paths. It directly controls how monsters and NPCs navigate the level.
[RU] Обзор файла (AAS_local.h): конкретная реализация Area Awareness System
     (idAASLocal) и её кэши маршрутизации/препятствия. Загружает .aas-данные,
     считает время пути между областями/кластерами, кэширует маршруты для быстрых
     запросов ИИ, отслеживает динамические препятствия и отключённые зоны, строит
     пути ходьбы/полёта. Определяет, как монстры и NPC перемещаются по уровню.
=============================================================================
*/
#ifndef __AAS_LOCAL_H__
#define __AAS_LOCAL_H__

// [EN] Include the abstract AAS interface that idAASLocal implements. / [RU] Подключение абстрактного интерфейса AAS, который реализует idAASLocal.
#include "AAS.h"
// [EN] Include PVS definitions used when loading/using AAS data with visibility. / [RU] Подключение PVS, используемого при работе с AAS-данными и видимостью.
#include "../Pvs.h"


/*
====================
idRoutingCache
[EN] One cached routing result: travel times/reachabilities from a start area
     through a cluster or from a portal to all areas, keyed by area, cluster and
     travel flags. Speeds up repeated AI path queries; oldest entries are evicted
     when memory is full. Affects AI navigation performance, not direct gameplay.
[RU] Один кэш маршрутизации: время пути/достижимость от стартовой области через
     кластер или от портала ко всем областям, с ключом по области, кластеру и
     флагам движения. Ускоряет повторные запросы ИИ; при нехватке памяти удаляются
     самые старые записи. Влияет на скорость навигации ИИ, не на геймплей напрямую.
====================
*/
class idRoutingCache {
	// [EN] Friend idAASLocal may fill/read cache internals directly. / [RU] Дружественный idAASLocal может напрямую заполнять/читать внутренности кэша.
	friend class idAASLocal;

public:
	/* [EN] Constructor: allocates a cache of given size for reachabilities/travel times; used when AI first routes through a cluster/portal. [RU] Конструктор: выделяет кэш заданного размера под достижимость/время пути; используется при первом маршруте ИИ через кластер/портал. @param size [EN] Number of entries/areas in cache / [RU] Число записей/областей в кэше */
								idRoutingCache( int size );
	// [EN] Destructor: frees reachability and travel-time arrays owned by this cache. / [RU] Деструктор: освобождает массивы достижимости и времени пути, принадлежащие кэшу.
								~idRoutingCache( void );

	// [EN] Size: returns cache memory size in bytes for cache eviction/accounting; affects routing cache memory limits. / [RU] Size: возвращает размер кэша в байтах для вытеснения/учёта; влияет на лимит памяти кэша маршрутов. / @return [EN] Size in bytes / [RU] Размер в байтах
	int							Size( void ) const;

private:
	// [EN] Cache type: area cache or portal cache; determines how travelTimes/reachabilities are interpreted. / [RU] Тип кэша: area или portal; определяет трактовку travelTimes/reachabilities.
	int							type;					// portal or area cache
	// [EN] Size of the cache (number of entries); also used for memory accounting/eviction. / [RU] Размер кэша (число записей); используется для учёта памяти/вытеснения.
	int							size;					// size of cache
	// [EN] Cluster number this cache belongs to (areas grouped for routing). / [RU] Номер кластера, к которому относится кэш (группы областей для маршрутизации).
	int							cluster;				// cluster of the cache
	// [EN] Starting area/portal number for this cache. / [RU] Номер стартовой области/портала для этого кэша.
	int							areaNum;				// area of the cache
	// [EN] Combination of travel flags (walk/fly/etc.) this cache was computed for; different flags need a different cache. / [RU] Комбинация флагов движения (ходьба/полёт и т.д.), для которой посчитан кэш; другие флаги требуют другого кэша.
	int							travelFlags;			// combinations of the travel flags
	// [EN] Next cache in the LRU/list of caches; used to link/unlink and evict oldest. / [RU] Следующий кэш в списке LRU; для связывания/отвязывания и вытеснения старых.
	idRoutingCache *			next;					// next in list
	// [EN] Previous cache in the list. / [RU] Предыдущий кэш в списке.
	idRoutingCache *			prev;					// previous in list
	// [EN] Next cache in time-based list (oldest-to-newest order) for LRU eviction. / [RU] Следующий кэш во временном списке (от старых к новым) для LRU-вытеснения.
	idRoutingCache *			time_next;				// next in time based list
	// [EN] Previous cache in time-based list. / [RU] Предыдущий кэш во временном списке.
	idRoutingCache *			time_prev;				// previous in time based list
	// [EN] Travel time to the start area/portal in 1/100 seconds; added to other travel times. / [RU] Время пути до стартовой области/портала в 1/100 с; прибавляется к остальным.
	unsigned short				startTravelTime;		// travel time to start with
	// [EN] Reachability link used to enter each destination area from the start; drives AI direction choice. / [RU] Ссылка достижимости для входа в каждую целевую область из старта; определяет выбор направления ИИ.
	unsigned char *				reachabilities;			// reachabilities used for routing
	// [EN] Travel time in 1/100 s to every area covered by this cache; used by route queries. / [RU] Время пути в 1/100 с до каждой области кэша; используется в запросах маршрута.
	unsigned short *			travelTimes;			// travel time for every area
};


/*
====================
idRoutingUpdate
[EN] Temporary work item used while updating a routing cache: current area,
     cluster, accumulated travel time, per-area travel times and start point.
     Exists only during Dijkstra-like routing update; no lasting gameplay state.
[RU] Временный элемент при обновлении кэша маршрутизации: текущая область,
     кластер, накопленное время пути, времена по областям и стартовая точка.
     Существует только во время обновления маршрута; постоянного игрового состояния
     не хранит.
====================
*/
class idRoutingUpdate {
	// [EN] Friend idAASLocal accesses update list nodes while routing. / [RU] Дружественный idAASLocal работает с элементами списка обновлений при маршрутизации.
	friend class idAASLocal;

private:
	// [EN] Cluster number being updated. / [RU] Номер обновляемого кластера.
	int							cluster;				// cluster number of this update
	// [EN] Area number represented by this work item. / [RU] Номер области, представляемой элементом.
	int							areaNum;				// area number of this update
	// [EN] Accumulated temporary travel time to this area in 1/100 s. / [RU] Накопленное временное время пути до области в 1/100 с.
	unsigned short				tmpTravelTime;			// temporary travel time
	// [EN] Pointer to the area's internal travel times table for relaxation. / [RU] Указатель на таблицу внутренних времён пути области для релаксации.
	unsigned short *			areaTravelTimes;		// travel times within the area
	// [EN] World start point inside the area used for travel-time calculation. / [RU] Мировая стартовая точка внутри области для расчёта времени пути.
	idVec3						start;					// start point into area
	// [EN] Next work item in the update list. / [RU] Следующий элемент в списке обновлений.
	idRoutingUpdate *			next;					// next in list
	// [EN] Previous work item in the update list. / [RU] Предыдущий элемент в списке обновлений.
	idRoutingUpdate *			prev;					// prev in list
	// [EN] True while this item is linked in the update list; avoids duplicate insertions. / [RU] true, пока элемент в списке обновлений; защищает от повторного добавления.
	bool						isInList;				// true if the update is in the list
};


/*
====================
idRoutingObstacle
[EN] Dynamic obstacle registered by game code: axis-aligned bounds and the AAS
     areas it overlaps. Used to temporarily disable routing through those areas
     so AI paths around characters/vehicles/moving blockers.
[RU] Динамическое препятствие из игрового кода: мировые границы и области AAS,
     которые они перекрывают. Временно отключает маршрутизацию через эти области,
     чтобы ИИ обходил персонажей/технику/движущиеся преграды.
====================
*/
class idRoutingObstacle {
	// [EN] Friend idAASLocal reads bounds/areas to update obstacle routing state. / [RU] Дружественный idAASLocal читает границы/области для обновления состояния маршрутов.
	friend class idAASLocal;
	// [EN] Default constructor: empty obstacle created by AddObstacle. / [RU] Конструктор по умолчанию: пустое препятствие, создаётся в AddObstacle.
								idRoutingObstacle( void ) { }

private:
	// [EN] World-space bounding box of the obstacle. / [RU] Мировой ограничивающий бокс препятствия.
	idBounds					bounds;					// obstacle bounds
	// [EN] List of AAS area numbers overlapped by the bounds; disabled/re-enabled when obstacle added/removed. / [RU] Список номеров областей AAS, перекрытых боксом; отключаются/включаются при добавлении/удалении препятствия.
	idList<int>					areas;					// areas the bounds are in
};


/*
====================
idAASLocal
[EN] Real AAS implementation loaded from .aas files: owns the AAS file, routing
     caches, travel-time tables and obstacle list; implements pathfinding, area
     state changes, walk/fly paths and debug visualization. AI navigation depends
     on it; errors/disabled areas can stop monsters from moving through a map.
[RU] Реальная реализация AAS из .aas-файлов: владеет AAS-файлом, кэшами
     маршрутов, таблицами времени пути и списком препятствий; реализует поиск
     путей, изменение состояния областей, пешие и воздушные пути и отладку. От неё
     зависит навигация ИИ; ошибки/отключённые области могут не пустить монстров.
====================
*/
class idAASLocal : public idAAS {
public:
	// [EN] Constructor: initializes an empty AAS (no file loaded); Init must load map data before use. / [RU] Конструктор: создаёт пустой AAS (файл не загружен); Init должен загрузить данные карты до использования.
								idAASLocal( void );
	// [EN] Destructor: frees loaded AAS file, routing caches, travel-time arrays and obstacles. / [RU] Деструктор: освобождает загруженный AAS-файл, кэши маршрутов, таблицы времени и препятствия.
	virtual						~idAASLocal( void );
	/* [EN] Init: loads the .aas file for mapName matching mapFileCRC, initializes file data and routing tables; false means no navigation for this map. [RU] Init: загружает .aas-файл карты mapName с проверкой mapFileCRC, инициализирует данные и таблицы маршрутизации; false — навигации на карте нет. @param mapName [EN] Map name / [RU] Имя карты @param mapFileCRC [EN] Expected map CRC / [RU] Ожидаемый CRC карты @return [EN] True on success / [RU] true при успехе */
	virtual bool				Init( const idStr &mapName, unsigned int mapFileCRC );
	// [EN] Shutdown: frees all AAS data/caches for the current map; called on map unload. / [RU] Shutdown: освобождает все данные/кэши AAS текущей карты; вызывается при выгрузке карты.
	virtual void				Shutdown( void );
	// [EN] Stats: prints AAS memory/area/portal/cache statistics to console; developer diagnostic only. / [RU] Stats: печатает статистику памяти/областей/порталов/кэшей AAS в консоль; только отладочная диагностика.
	virtual void				Stats( void ) const;
	/* [EN] Test: prints AAS area/tracing diagnostics for a world origin; developer debugging only. [RU] Test: выводит диагностику области AAS/трассировки для мировой точки; только отладка. @param origin [EN] World point / [RU] Мировая точка */
	virtual void				Test( const idVec3 &origin );
	// [EN] GetSettings: returns settings from the loaded AAS file (agent bounds, speeds, gravity); AI movement limits depend on them. / [RU] GetSettings: возвращает настройки из AAS-файла (габариты агента, скорости, гравитацию); от них зависят ограничения движения ИИ. / @return [EN] AAS settings / [RU] Настройки AAS
	virtual const idAASSettings *GetSettings( void ) const;
	/* [EN] PointAreaNum: finds area containing origin via the loaded AAS file; returns 0 if outside all areas. [RU] PointAreaNum: находит область, содержащую origin, по AAS-файлу; 0, если точка вне областей. @param origin [EN] World point / [RU] Мировая точка @return [EN] Area number or 0 / [RU] Номер области или 0 */
	virtual int					PointAreaNum( const idVec3 &origin ) const;
	/* [EN] PointReachableAreaNum: finds nearest reachable area for a point/bounds/flags; used to place AI on navmesh. [RU] PointReachableAreaNum: находит ближайшую достижимую область для точки/границ/флагов; ставит ИИ на навмеш. @param origin [EN] World point / [RU] Мировая точка @param searchBounds [EN] Search box / [RU] Бокс поиска @param areaFlags [EN] Allowed area flags / [RU] Разрешённые флаги @return [EN] Area number or 0 / [RU] Номер области или 0 */
	virtual int					PointReachableAreaNum( const idVec3 &origin, const idBounds &searchBounds, const int areaFlags ) const;
	/* [EN] BoundsReachableAreaNum: finds first reachable area overlapping bounds with flags; used for large agents. [RU] BoundsReachableAreaNum: находит первую достижимую область, пересекающую границы; для крупных агентов. @param bounds [EN] Agent bounds / [RU] Границы агента @param areaFlags [EN] Allowed flags / [RU] Разрешённые флаги @return [EN] Area number or 0 / [RU] Номер области или 0 */
	virtual int					BoundsReachableAreaNum( const idBounds &bounds, const int areaFlags ) const;
	/* [EN] PushPointIntoAreaNum: pushes a point inside the given area if it is near/outside a wall; prevents AI getting stuck. [RU] PushPointIntoAreaNum: сдвигает точку внутрь области, если она у стены/снаружи; не даёт ИИ застрять. @param areaNum [EN] Target area / [RU] Целевая область @param origin [EN] Point adjusted in place / [RU] Точка, изменяемая на месте */
	virtual void				PushPointIntoAreaNum( int areaNum, idVec3 &origin ) const;
	/* [EN] AreaCenter: returns a reachable center point of an area for AI anchors/targets. [RU] AreaCenter: возвращает достижимую центральную точку области для якорей/целей ИИ. @param areaNum [EN] Area number / [RU] Номер области @return [EN] Center world point / [RU] Мировая центральная точка */
	virtual idVec3				AreaCenter( int areaNum ) const;
	/* [EN] AreaFlags: returns content/type flags of an area; AI routing checks them. [RU] AreaFlags: возвращает флаги содержимого/типа области; маршрутизация ИИ их проверяет. @param areaNum [EN] Area number / [RU] Номер области @return [EN] Flags mask / [RU] Маска флагов */
	virtual int					AreaFlags( int areaNum ) const;
	/* [EN] AreaTravelFlags: returns allowed travel modes (walk/fly/etc.) of an area; routing uses them to block unsuitable paths. [RU] AreaTravelFlags: возвращает разрешённые способы движения области; маршрутизация блокирует неподходящие пути. @param areaNum [EN] Area number / [RU] Номер области @return [EN] Travel flags / [RU] Флаги движения */
	virtual int					AreaTravelFlags( int areaNum ) const;
	/* [EN] Trace: traces a line through AAS areas to find the first blocking wall/area and fills trace; used by AI path/visibility checks. [RU] Trace: трассирует линию по областям AAS до первой преграды и заполняет trace; для проверок пути/видимости ИИ. @param trace [EN] Output trace / [RU] Выходной трейс @param start [EN] Start point / [RU] Начало @param end [EN] End point / [RU] Конец @return [EN] True if blocked / [RU] true, если заблокировано */
	virtual bool				Trace( aasTrace_t &trace, const idVec3 &start, const idVec3 &end ) const;
	/* [EN] GetPlane: returns the plane for a plane number from AAS trace/wall data; used for edge/obstacle geometry. [RU] GetPlane: возвращает плоскость по номеру из данных AAS; для геометрии рёбер/препятствий. @param planeNum [EN] Plane index / [RU] Индекс плоскости @return [EN] Plane reference / [RU] Ссылка на плоскость */
	virtual const idPlane &		GetPlane( int planeNum ) const;
	/* [EN] GetWallEdges: collects wall edge numbers near an area/bounds with travel flags; AI uses them to follow/avoid walls. [RU] GetWallEdges: собирает номера рёбер стен около области/границ с флагами; ИИ обходит/следует стенам. @param areaNum [EN] Current area / [RU] Текущая область @param bounds [EN] Search bounds / [RU] Границы поиска @param travelFlags [EN] Travel filter / [RU] Фильтр движения @param edges [EN] Output array / [RU] Выходной массив @param maxEdges [EN] Capacity / [RU] Ёмкость @return [EN] Edge count / [RU] Число рёбер */
	virtual int					GetWallEdges( int areaNum, const idBounds &bounds, int travelFlags, int *edges, int maxEdges ) const;
	/* [EN] SortWallEdges: sorts wall edges into continuous wall sequences for AI wall-following. [RU] SortWallEdges: упорядочивает рёбра стен в непрерывные последовательности для обхода стен ИИ. @param edges [EN] Edge array (in place) / [RU] Массив рёбер @param numEdges [EN] Count / [RU] Число */
	virtual void				SortWallEdges( int *edges, int numEdges ) const;
	/* [EN] GetEdgeVertexNumbers: returns two vertex indices of an AAS edge; geometry/debug queries. [RU] GetEdgeVertexNumbers: возвращает индексы двух вершин ребра AAS; геометрия/отладка. @param edgeNum [EN] Edge number / [RU] Номер ребра @param verts [EN] Output indices / [RU] Выходные индексы */
	virtual void				GetEdgeVertexNumbers( int edgeNum, int verts[2] ) const;
	/* [EN] GetEdge: returns world start/end points of an AAS edge; used by AI wall following/debug. [RU] GetEdge: возвращает мировые начало/конец ребра AAS; обход стен/отладка. @param edgeNum [EN] Edge number / [RU] Номер ребра @param start [EN] Start point / [RU] Начало @param end [EN] End point / [RU] Конец */
	virtual void				GetEdge( int edgeNum, idVec3 &start, idVec3 &end ) const;
	/* [EN] SetAreaState: disables/re-enables areas inside bounds matching contents for routing; doors/blockers stop AI routing through closed passages. [RU] SetAreaState: отключает/включает области в границах для маршрутизации; двери/преграды не пускают ИИ через закрытые проходы. @param bounds [EN] Region / [RU] Область @param areaContents [EN] Contents mask / [RU] Маска содержимого @param disabled [EN] True to disable / [RU] true — отключить @return [EN] True if changed / [RU] true, если изменено */
	virtual bool				SetAreaState( const idBounds &bounds, const int areaContents, bool disabled );
	/* [EN] AddObstacle: adds dynamic obstacle bounds, disables overlapped areas for routing, returns handle; AI routes around moving blockers. [RU] AddObstacle: добавляет динамическое препятствие, отключает перекрытые области и возвращает дескриптор; ИИ обходит преграды. @param bounds [EN] Obstacle bounds / [RU] Границы препятствия @return [EN] Handle / [RU] Дескриптор */
	virtual aasHandle_t			AddObstacle( const idBounds &bounds );
	/* [EN] RemoveObstacle: removes obstacle by handle and re-enables its areas; AI may route there again. [RU] RemoveObstacle: удаляет препятствие по дескриптору и включает его области; ИИ снова может идти туда. @param handle [EN] Obstacle handle / [RU] Дескриптор препятствия */
	virtual void				RemoveObstacle( const aasHandle_t handle );
	// [EN] RemoveAllObstacles: deletes all dynamic obstacles and re-enables all their areas (map reset/unload). / [RU] RemoveAllObstacles: удаляет все динамические препятствия и снова включает их области (сброс/выгрузка карты).
	virtual void				RemoveAllObstacles( void );
	/* [EN] TravelTimeToGoalArea: returns cached travel time to goal area in 1/100 s (0 unreachable); AI picks fastest target/path. [RU] TravelTimeToGoalArea: возвращает кэшированное время до цели в 1/100 с (0 — недостижимо); ИИ выбирает быструю цель/путь. @param areaNum [EN] Start area / [RU] Стартовая область @param origin [EN] Start point / [RU] Старт @param goalAreaNum [EN] Goal area / [RU] Целевая область @param travelFlags [EN] Travel flags / [RU] Флаги движения @return [EN] Travel time / [RU] Время пути */
	virtual int					TravelTimeToGoalArea( int areaNum, const idVec3 &origin, int goalAreaNum, int travelFlags ) const;
	/* [EN] RouteToGoalArea: returns travel time and first reachability link to goal using caches; false if no path. Core AI routing query. [RU] RouteToGoalArea: возвращает время и первую связь достижимости к цели через кэши; false, если пути нет. Основной запрос маршрута ИИ. @param areaNum [EN] Start area / [RU] Стартовая область @param origin [EN] Start point / [RU] Старт @param goalAreaNum [EN] Goal area / [RU] Цель @param travelFlags [EN] Travel flags / [RU] Флаги @param travelTime [EN] Output time / [RU] Выходное время @param reach [EN] Output first link / [RU] Выходная первая связь @return [EN] True if route exists / [RU] true, если путь есть */
	virtual bool				RouteToGoalArea( int areaNum, const idVec3 origin, int goalAreaNum, int travelFlags, int &travelTime, idReachability **reach ) const;
	/* [EN] WalkPathToGoal: builds next walking path step (type, goal, area, link) toward goal; walking monsters follow it. [RU] WalkPathToGoal: строит следующий пеший шаг пути к цели; ходячие монстры следуют ему. @param path [EN] Output step / [RU] Выходной шаг @param areaNum [EN] Current area / [RU] Текущая область @param origin [EN] Current point / [RU] Текущая точка @param goalAreaNum [EN] Goal area / [RU] Цель @param goalOrigin [EN] Goal point / [RU] Точка цели @param travelFlags [EN] Travel flags / [RU] Флаги @return [EN] True if step built / [RU] true, если шаг построен */
	virtual bool				WalkPathToGoal( aasPath_t &path, int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags ) const;
	/* [EN] WalkPathValid: checks straight walk line, clips to valid end point/area; prevents AI walking into walls. [RU] WalkPathValid: проверяет прямой пеший отрезок, обрезает до допустимой точки/области; не даёт ИИ врезаться в стены. @param areaNum [EN] Start area / [RU] Старт @param origin [EN] Start point / [RU] Начало @param goalAreaNum [EN] Goal area / [RU] Цель @param goalOrigin [EN] Goal point / [RU] Точка цели @param travelFlags [EN] Travel flags / [RU] Флаги @param endPos [EN] Output valid end / [RU] Выходной конец @param endAreaNum [EN] Output end area / [RU] Выходная область @return [EN] True if full path valid / [RU] true, если весь путь допустим */
	virtual bool				WalkPathValid( int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags, idVec3 &endPos, int &endAreaNum ) const;
	/* [EN] FlyPathToGoal: builds next flying path step toward goal for flying AI/projectiles. [RU] FlyPathToGoal: строит следующий шаг полёта к цели для летающего ИИ/снарядов. @param path [EN] Output step / [RU] Выходной шаг @param areaNum [EN] Current area / [RU] Текущая область @param origin [EN] Current point / [RU] Текущая точка @param goalAreaNum [EN] Goal area / [RU] Цель @param goalOrigin [EN] Goal point / [RU] Точка цели @param travelFlags [EN] Travel flags / [RU] Флаги @return [EN] True if step built / [RU] true, если шаг построен */
	virtual bool				FlyPathToGoal( aasPath_t &path, int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags ) const;
	/* [EN] FlyPathValid: checks straight flying segment and clips to valid end point/area. [RU] FlyPathValid: проверяет прямой отрезок полёта и обрезает до допустимой точки/области. @param areaNum [EN] Start area / [RU] Старт @param origin [EN] Start point / [RU] Начало @param goalAreaNum [EN] Goal area / [RU] Цель @param goalOrigin [EN] Goal point / [RU] Точка цели @param travelFlags [EN] Travel flags / [RU] Флаги @param endPos [EN] Output end / [RU] Выходной конец @param endAreaNum [EN] Output area / [RU] Выходная область @return [EN] True if valid / [RU] true, если допустимо */
	virtual bool				FlyPathValid( int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin, int travelFlags, idVec3 &endPos, int &endAreaNum ) const;
	/* [EN] ShowWalkPath: debug-draws walking path to a goal for developers; no direct AI movement. [RU] ShowWalkPath: отладочная отрисовка пешего пути к цели; сам ИИ не двигает. @param origin [EN] Start point / [RU] Начало @param goalAreaNum [EN] Goal area / [RU] Цель @param goalOrigin [EN] Goal point / [RU] Точка цели */
	virtual void				ShowWalkPath( const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin ) const;
	/* [EN] ShowFlyPath: debug-draws flying path to a goal; developer only. [RU] ShowFlyPath: отладочная отрисовка пути полёта к цели; только разработчику. @param origin [EN] Start point / [RU] Начало @param goalAreaNum [EN] Goal area / [RU] Цель @param goalOrigin [EN] Goal point / [RU] Точка цели */
	virtual void				ShowFlyPath( const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin ) const;
	/* [EN] FindNearestGoal: finds closest reachable area satisfying callback/obstacles; AI uses for patrol/cover/attack positions. [RU] FindNearestGoal: находит ближайшую достижимую область, подходящую callback/препятствиям; ИИ выбирает патруль/укрытие/атаку. @param goal [EN] Output goal / [RU] Выходная цель @param areaNum [EN] Current area / [RU] Текущая область @param origin [EN] Current point / [RU] Текущая точка @param target [EN] Reference target / [RU] Опорная цель @param travelFlags [EN] Travel flags / [RU] Флаги @param obstacles [EN] Dynamic obstacles / [RU] Препятствия @param numObstacles [EN] Count / [RU] Число @param callback [EN] Area filter / [RU] Фильтр областей @return [EN] True if found / [RU] true, если найдено */
	virtual bool				FindNearestGoal( aasGoal_t &goal, int areaNum, const idVec3 origin, const idVec3 &target, int travelFlags, aasObstacle_t *obstacles, int numObstacles, idAASCallback &callback ) const;

private:
	// [EN] Loaded AAS navigation file with areas, portals, planes and reachability tables; NULL until Init succeeds. / [RU] Загруженный AAS-файл с областями, порталами, плоскостями и таблицами достижимости; NULL до успешного Init.
	idAASFile *					file;
	// [EN] Map name this AAS was loaded for; used for diagnostics/identification. / [RU] Имя карты, для которой загружен AAS; используется для диагностики/идентификации.
	idStr						name;

private:	// routing data
	// [EN] Per-area cache matrix: for each cluster and area, cached travel times to all areas in that cluster. / [RU] Матрица кэшей по областям: для каждого кластера и области — кэш времени пути ко всем областям кластера.
	idRoutingCache ***			areaCacheIndex;			// for each area in each cluster the travel times to all other areas in the cluster
	// [EN] Number of entries in areaCacheIndex (size of the cache index). / [RU] Число элементов в areaCacheIndex (размер индекса кэша).
	int							areaCacheIndexSize;		// number of area cache entries
	// [EN] Portal cache index: for each area, cached travel times from each portal. / [RU] Индекс портальных кэшей: для каждой области — время пути от каждого портала.
	idRoutingCache **			portalCacheIndex;		// for each area in the world the travel times from each portal
	// [EN] Number of entries in portalCacheIndex. / [RU] Число элементов в portalCacheIndex.
	int							portalCacheIndexSize;	// number of portal cache entries
	// [EN] Working memory for updating area routing caches (list of routing updates). / [RU] Рабочая память для обновления кэшей маршрутов областей (список обновлений).
	idRoutingUpdate *			areaUpdate;				// memory used to update the area routing cache
	// [EN] Working memory for updating portal routing caches. / [RU] Рабочая память для обновления портальных кэшей маршрутов.
	idRoutingUpdate *			portalUpdate;			// memory used to update the portal routing cache
	// [EN] Scratch travel times to goal areas used by routing/path queries. / [RU] Вспомогательные времена пути до целевых областей для запросов маршрута/пути.
	unsigned short *			goalAreaTravelTimes;	// travel times to goal areas
	// [EN] Precomputed travel times through each area between its portals/points; used in path calculations. / [RU] Предрасчитанные времена прохода через области между порталами/точками; используются в расчёте пути.
	unsigned short *			areaTravelTimes;		// travel times through the areas
	// [EN] Number of entries in areaTravelTimes. / [RU] Число элементов в areaTravelTimes.
	int							numAreaTravelTimes;		// number of area travel times
	// [EN] Start of LRU cache list (oldest cache) for eviction when memory limit is exceeded. / [RU] Начало LRU-списка кэшей (самый старый кэш) для вытеснения при превышении памяти.
	mutable idRoutingCache *	cacheListStart;			// start of list with cache sorted from oldest to newest
	// [EN] End of LRU cache list (newest cache). / [RU] Конец LRU-списка кэшей (самый новый кэш).
	mutable idRoutingCache *	cacheListEnd;			// end of list with cache sorted from oldest to newest
	// [EN] Total memory used by cached routes in bytes; DeleteOldestCache keeps it under a limit. / [RU] Общая память кэшей маршрутов в байтах; DeleteOldestCache держит её в лимите.
	mutable int					totalCacheMemory;		// total cache memory used
	// [EN] List of active dynamic obstacles (owned); used by AddObstacle/RemoveObstacle/SetObstacleState. / [RU] Список активных динамических препятствий (владелец); используется AddObstacle/RemoveObstacle/SetObstacleState.
	idList<idRoutingObstacle *>	obstacleList;			// list with obstacles

private:	// routing
	// [EN] SetupRouting: allocates travel-time tables/cache indexes after AAS load; false means routing could not initialize. / [RU] SetupRouting: выделяет таблицы времени/индексы кэшей после загрузки AAS; false — маршрутизация не инициализирована.
	bool						SetupRouting( void );
	// [EN] ShutdownRouting: frees all routing cache/travel-time memory, inverse of SetupRouting. / [RU] ShutdownRouting: освобождает память кэшей/времени маршрутизации, обратное SetupRouting.
	void						ShutdownRouting( void );
	/* [EN] AreaTravelTime: computes travel time in 1/100 s between two points inside an area; used for precise route timing. [RU] AreaTravelTime: считает время пути в 1/100 с между двумя точками области; точный тайминг маршрута. @param areaNum [EN] Area number / [RU] Номер области @param start [EN] Start point / [RU] Начало @param end [EN] End point / [RU] Конец @return [EN] Time in 1/100 s / [RU] Время в 1/100 с */
	unsigned short				AreaTravelTime( int areaNum, const idVec3 &start, const idVec3 &end ) const;
	// [EN] CalculateAreaTravelTimes: precomputes areaTravelTimes table for all areas after load; required for fast routing. / [RU] CalculateAreaTravelTimes: предрасчитывает таблицу areaTravelTimes для всех областей после загрузки; нужна для быстрой маршрутизации.
	void						CalculateAreaTravelTimes( void );
	// [EN] DeleteAreaTravelTimes: frees precomputed area travel-time table (on shutdown/purge). / [RU] DeleteAreaTravelTimes: освобождает таблицу времён прохода по областям (при выгрузке/сбросе).
	void						DeleteAreaTravelTimes( void );
	// [EN] SetupRoutingCache: allocates cache indexes and working updates/memory; enables cached route lookups. / [RU] SetupRoutingCache: выделяет индексы кэшей и рабочую память обновлений; включает кэшированный поиск маршрутов.
	void						SetupRoutingCache( void );
	/* [EN] DeleteClusterCache: frees all cached routes belonging to a cluster; used when cluster routing changes (areas disabled/obstacles). [RU] DeleteClusterCache: освобождает кэши маршрутов кластера; вызывается при изменении маршрутизации кластера (отключение областей/препятствия). @param clusterNum [EN] Cluster number / [RU] Номер кластера */
	void						DeleteClusterCache( int clusterNum );
	// [EN] DeletePortalCache: frees all portal routing caches; used when portal/area state changes invalidate routes. / [RU] DeletePortalCache: освобождает все портальные кэши маршрутов; при изменении состояния порталов/областей.
	void						DeletePortalCache( void );
	// [EN] ShutdownRoutingCache: frees all routing caches and cache index memory. / [RU] ShutdownRoutingCache: освобождает все кэши маршрутов и память индексов.
	void						ShutdownRoutingCache( void );
	// [EN] RoutingStats: prints cache memory/entry statistics to console; developer diagnostic only. / [RU] RoutingStats: печатает статистику памяти/записей кэша в консоль; только отладка.
	void						RoutingStats( void ) const;
	/* [EN] LinkCache: inserts a cache at the newest end of LRU/time lists for eviction tracking. [RU] LinkCache: вставляет кэш в конец LRU/временного списка для учёта вытеснения. @param cache [EN] Cache to link / [RU] Кэш для добавления */
	void						LinkCache( idRoutingCache *cache ) const;
	/* [EN] UnlinkCache: removes a cache from LRU/time lists before deletion/replacement. [RU] UnlinkCache: убирает кэш из LRU/временных списков перед удалением/заменой. @param cache [EN] Cache to unlink / [RU] Кэш для изъятия */
	void						UnlinkCache( idRoutingCache *cache ) const;
	// [EN] DeleteOldestCache: evicts oldest cache entries to keep total memory under limit; frees memory without affecting correctness. / [RU] DeleteOldestCache: удаляет самые старые кэши, чтобы держать память в лимите; освобождает память без потери корректности.
	void						DeleteOldestCache( void ) const;
	/* [EN] GetAreaReachability: returns reachability link by area number + index; route builders use it to move between areas. [RU] GetAreaReachability: возвращает связь достижимости по номеру области и индексу; построители маршрутов переходят так между областями. @param areaNum [EN] Area number / [RU] Номер области @param reachabilityNum [EN] Link index / [RU] Индекс связи @return [EN] Reachability pointer / [RU] Указатель на связь */
	idReachability *			GetAreaReachability( int areaNum, int reachabilityNum ) const;
	/* [EN] ClusterAreaNum: maps a global area number to its local index inside a cluster; used by cache lookup. [RU] ClusterAreaNum: переводит глобальный номер области в локальный индекс внутри кластера; используется при поиске кэша. @param clusterNum [EN] Cluster number / [RU] Номер кластера @param areaNum [EN] Global area number / [RU] Глобальный номер области @return [EN] Local cluster-area index / [RU] Локальный индекс */
	int							ClusterAreaNum( int clusterNum, int areaNum ) const;
	/* [EN] UpdateAreaRoutingCache: recomputes travel times/reachabilities in an area cache from its start area using current AAS/area state. [RU] UpdateAreaRoutingCache: пересчитывает времена/достижимость в кэше области от стартовой области по текущему состоянию AAS. @param areaCache [EN] Cache to update / [RU] Обновляемый кэш */
	void						UpdateAreaRoutingCache( idRoutingCache *areaCache ) const;
	/* [EN] GetAreaRoutingCache: returns/creates cached intra-cluster route for cluster/area/travelFlags; evicts old caches if needed. [RU] GetAreaRoutingCache: возвращает/создаёт кэш маршрутов внутри кластера для кластера/области/флагов; при необходимости вытесняет старые. @param clusterNum [EN] Cluster / [RU] Кластер @param areaNum [EN] Area / [RU] Область @param travelFlags [EN] Travel flags / [RU] Флаги @return [EN] Cache pointer or NULL / [RU] Указатель кэша или NULL */
	idRoutingCache *			GetAreaRoutingCache( int clusterNum, int areaNum, int travelFlags ) const;
	/* [EN] UpdatePortalRoutingCache: recomputes portal cache travel times through clusters; used when areas/obstacles change. [RU] UpdatePortalRoutingCache: пересчитывает времена портального кэша по кластерам; при изменении областей/препятствий. @param portalCache [EN] Cache to update / [RU] Обновляемый кэш */
	void						UpdatePortalRoutingCache( idRoutingCache *portalCache ) const;
	/* [EN] GetPortalRoutingCache: returns/creates portal cache for cluster/area/travelFlags for long-distance routes. [RU] GetPortalRoutingCache: возвращает/создаёт портальный кэш для кластера/области/флагов для дальних маршрутов. @param clusterNum [EN] Cluster / [RU] Кластер @param areaNum [EN] Area / [RU] Область @param travelFlags [EN] Travel flags / [RU] Флаги @return [EN] Cache pointer or NULL / [RU] Указатель кэша или NULL */
	idRoutingCache *			GetPortalRoutingCache( int clusterNum, int areaNum, int travelFlags ) const;
	/* [EN] RemoveRoutingCacheUsingArea: invalidates caches that include an area after its state/obstacle changes; AI routes recalculate. [RU] RemoveRoutingCacheUsingArea: сбрасывает кэши, использующие область, после изменения её состояния/препятствий; маршруты ИИ пересчитываются. @param areaNum [EN] Area number / [RU] Номер области */
	void						RemoveRoutingCacheUsingArea( int areaNum );
	/* [EN] DisableArea: marks area unavailable for routing and invalidates caches; AI stops routing through it (e.g. closed door/obstacle). [RU] DisableArea: помечает область недоступной для маршрутизации и сбрасывает кэши; ИИ не ходит через неё (закрытая дверь/препятствие). @param areaNum [EN] Area number / [RU] Номер области */
	void						DisableArea( int areaNum );
	/* [EN] EnableArea: re-enables area for routing after blocker removed; AI can route through again. [RU] EnableArea: снова включает область для маршрутизации после снятия преграды; ИИ снова может через неё ходить. @param areaNum [EN] Area number / [RU] Номер области */
	void						EnableArea( int areaNum );
	/* [EN] SetAreaState_r: recursive tree traversal changing disabled state of areas inside bounds/contents; used by SetAreaState. [RU] SetAreaState_r: рекурсивный обход дерева, меняющий состояние областей в границах/содержимом; вызывается из SetAreaState. @param nodeNum [EN] Tree node / [RU] Узел дерева @param bounds [EN] Region / [RU] Область @param areaContents [EN] Contents mask / [RU] Маска содержимого @param disabled [EN] New disabled state / [RU] Новое состояние @return [EN] True if changed / [RU] true, если изменено */
	bool						SetAreaState_r( int nodeNum, const idBounds &bounds, const int areaContents, bool disabled );
	/* [EN] GetBoundsAreas_r: recursively collects area numbers intersecting bounds; used by obstacles/area queries. [RU] GetBoundsAreas_r: рекурсивно собирает номера областей, пересекающих границы; используется препятствиями/запросами областей. @param nodeNum [EN] Tree node / [RU] Узел дерева @param bounds [EN] Search bounds / [RU] Границы @param areas [EN] Output list / [RU] Выходной список */
	void						GetBoundsAreas_r( int nodeNum, const idBounds &bounds, idList<int> &areas ) const;
	/* [EN] SetObstacleState: disables/re-enables areas overlapped by an obstacle; SetObstacleState(true) blocks routes through it. [RU] SetObstacleState: отключает/включает области под препятствием; SetObstacleState(true) блокирует маршруты через него. @param obstacle [EN] Obstacle data / [RU] Данные препятствия @param enable [EN] True to enable routing (remove block) / [RU] true — включить маршрутизацию (снять блок) */
	void						SetObstacleState( const idRoutingObstacle *obstacle, bool enable );

private:	// pathing
	/* [EN] EdgeSplitPoint: finds intersection point of a navigation edge with a splitting plane; used to refine path around obstacles. [RU] EdgeSplitPoint: находит точку пересечения навигационного ребра с плоскостью разреза; уточняет путь вокруг препятствий. @param split [EN] Output split point / [RU] Выходная точка разреза @param edgeNum [EN] Edge number / [RU] Номер ребра @param plane [EN] Splitting plane / [RU] Плоскость разреза @return [EN] True if edge was split / [RU] true, если ребро пересекается */
	bool						EdgeSplitPoint( idVec3 &split, int edgeNum, const idPlane &plane ) const;
	/* [EN] FloorEdgeSplitPoint: finds closest edge split point on an area floor given split/front planes; refines walk paths. [RU] FloorEdgeSplitPoint: находит ближайшую точку разреза ребра пола области по плоскостям; уточняет пешие пути. @param split [EN] Output point / [RU] Выходная точка @param areaNum [EN] Area / [RU] Область @param splitPlane [EN] Split plane / [RU] Плоскость разреза @param frontPlane [EN] Front plane / [RU] Передняя плоскость @param closest [EN] Pick closest vs first / [RU] Ближайшая или первая @return [EN] True if found / [RU] true, если найдено */
	bool						FloorEdgeSplitPoint( idVec3 &split, int areaNum, const idPlane &splitPlane, const idPlane &frontPlane, bool closest ) const;
	/* [EN] SubSampleWalkPath: samples a straight walking segment into valid points/areas; lets AI follow curved/obstructed walk paths. [RU] SubSampleWalkPath: разбивает прямой пеший отрезок на допустимые точки/области; ИИ следует изогнутым/препятственным пешим путям. @param areaNum [EN] Start area / [RU] Стартовая область @param origin [EN] Start origin / [RU] Стартовый origin @param start [EN] Segment start / [RU] Начало отрезка @param end [EN] Segment end / [RU] Конец отрезка @param travelFlags [EN] Travel flags / [RU] Флаги @param endAreaNum [EN] Output end area / [RU] Выходная конечная область @return [EN] Adjusted end point / [RU] Скорректированный конец */
	idVec3						SubSampleWalkPath( int areaNum, const idVec3 &origin, const idVec3 &start, const idVec3 &end, int travelFlags, int &endAreaNum ) const;
	/* [EN] SubSampleFlyPath: same as SubSampleWalkPath for flying movement; used by flying AI to follow paths around walls. [RU] SubSampleFlyPath: то же, что SubSampleWalkPath, для полёта; летающий ИИ обходит стены. @param areaNum [EN] Start area / [RU] Стартовая область @param origin [EN] Start origin / [RU] Стартовый origin @param start [EN] Segment start / [RU] Начало отрезка @param end [EN] Segment end / [RU] Конец отрезка @param travelFlags [EN] Travel flags / [RU] Флаги @param endAreaNum [EN] Output end area / [RU] Выходная конечная область @return [EN] Adjusted end point / [RU] Скорректированный конец */
	idVec3						SubSampleFlyPath( int areaNum, const idVec3 &origin, const idVec3 &start, const idVec3 &end, int travelFlags, int &endAreaNum ) const;

private:	// debug
	// [EN] DefaultSearchBounds: returns default bounds used when searching areas around a point (cached static bounds). / [RU] DefaultSearchBounds: возвращает стандартные границы для поиска областей вокруг точки (статический кэш). / @return [EN] Default bounds reference / [RU] Ссылка на стандартные границы
	const idBounds &			DefaultSearchBounds( void ) const;
	/* [EN] DrawCone: debug-draws a cone from origin along dir with radius/color for AI/navigation debugging. [RU] DrawCone: отладочная отрисовка конуса из origin по dir с радиусом/цветом для отладки ИИ. @param origin [EN] Cone apex / [RU] Вершина конуса @param dir [EN] Direction / [RU] Направление @param radius [EN] Cone radius / [RU] Радиус @param color [EN] Debug color / [RU] Цвет отладки */
	void						DrawCone( const idVec3 &origin, const idVec3 &dir, float radius, const idVec4 &color ) const;
	/* [EN] DrawArea: debug-draws the geometry of an AAS area; developer-only visualization. [RU] DrawArea: отладочная отрисовка геометрии области AAS; только визуализация для разработчика. @param areaNum [EN] Area number / [RU] Номер области */
	void						DrawArea( int areaNum ) const;
	/* [EN] DrawFace: debug-draws a face of the AAS geometry, optionally back side; developer only. [RU] DrawFace: отладочная отрисовка грани геометрии AAS (при необходимости обратной стороны); только разработчику. @param faceNum [EN] Face index / [RU] Номер грани @param side [EN] Back side flag / [RU] Флаг обратной стороны */
	void						DrawFace( int faceNum, bool side ) const;
	/* [EN] DrawEdge: debug-draws an AAS edge with optional direction arrow; developer only. [RU] DrawEdge: отладочная отрисовка ребра AAS с необязательной стрелкой направления; только разработчику. @param edgeNum [EN] Edge index / [RU] Номер ребра @param arrow [EN] Draw direction arrow / [RU] Рисовать стрелку */
	void						DrawEdge( int edgeNum, bool arrow ) const;
	/* [EN] DrawReachability: debug-draws a reachability link (jump/walk connection) between areas; developer only. [RU] DrawReachability: отладочная отрисовка связи достижимости (переход/прыжок) между областями; только разработчику. @param reach [EN] Reachability link / [RU] Ссылка достижимости */
	void						DrawReachability( const idReachability *reach ) const;
	/* [EN] ShowArea: prints/draws the AAS area containing origin for developer debugging. [RU] ShowArea: выводит/рисует область AAS, содержащую origin, для отладки. @param origin [EN] World point / [RU] Мировая точка */
	void						ShowArea( const idVec3 &origin ) const;
	/* [EN] ShowWallEdges: prints/draws wall edges near origin for developer debugging. [RU] ShowWallEdges: выводит/рисует рёбра стен около origin для отладки. @param origin [EN] World point / [RU] Мировая точка */
	void						ShowWallEdges( const idVec3 &origin ) const;
	/* [EN] ShowHideArea: debug helper toggling visibility of an area near origin (aimed at targerAreaNum); developer only. [RU] ShowHideArea: отладочный помощник переключения видимости области около origin (цель targerAreaNum); только разработчику. @param origin [EN] World point / [RU] Мировая точка @param targerAreaNum [EN] Area to show/hide (name kept from source) / [RU] Область для показа/скрытия (имя сохранено из исходника) */
	void						ShowHideArea( const idVec3 &origin, int targerAreaNum ) const;
	/* [EN] PullPlayer: debug helper moving the player toward/through navigation areas for testing; developer command only. [RU] PullPlayer: отладочный помощник перемещения игрока по навигационным областям для теста; только команда разработчика. @param origin [EN] Start point / [RU] Начальная точка @param toAreaNum [EN] Destination area / [RU] Целевая область @return [EN] True if moved / [RU] true, если перемещён */
	bool						PullPlayer( const idVec3 &origin, int toAreaNum ) const;
	/* [EN] RandomPullPlayer: debug helper teleporting the player to a random reachable area from origin for nav testing. [RU] RandomPullPlayer: отладочный помощник телепорта игрока в случайную достижимую область от origin для теста навигации. @param origin [EN] Start point / [RU] Начальная точка */
	void						RandomPullPlayer( const idVec3 &origin ) const;
	/* [EN] ShowPushIntoArea: debug helper showing how PushPointIntoAreaNum moves a point into an area; developer only. [RU] ShowPushIntoArea: отладочный помощник показывает, как PushPointIntoAreaNum сдвигает точку в область; только разработчику. @param origin [EN] World point / [RU] Мировая точка */
	void						ShowPushIntoArea( const idVec3 &origin ) const;
};

// [EN] End of local AAS header include guard. / [RU] Конец стража включения локального заголовка AAS.
#endif /* !__AAS_LOCAL_H__ */
