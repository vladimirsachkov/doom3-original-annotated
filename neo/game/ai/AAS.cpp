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
[EN] File overview (AAS.cpp): base factory/queries of the Area Awareness System
     and idAASLocal wrappers around the loaded idAASFile. Loads/caches navigation
     data, answers area/edge/plane/trace queries for AI pathfinding and exposes
     settings. If loading fails, monsters cannot navigate the map.
[RU] Обзор файла (AAS.cpp): базовые фабричные запросы Area Awareness System и
     обёртки idAASLocal над загруженным idAASFile. Загружает/кэширует навигационные
     данные, отвечает на запросы областей/рёбер/плоскостей/трасс для поиска пути ИИ
     и отдаёт настройки. При ошибке загрузки монстры не могут перемещаться по карте.
=============================================================================
*/
// [EN] Include precompiled engine headers used across the project. / [RU] Подключение предкомпилированных заголовков движка.
#include "../../idlib/precompiled.h"
#pragma hdrstop

// [EN] Include local AAS implementation declaration (idAASLocal/idAASFile). / [RU] Подключение объявления локальной реализации AAS (idAASLocal/idAASFile).
#include "AAS_local.h"

/*
====================
idAAS::Alloc
[EN] Factory: creates and returns a new idAASLocal instance; caller owns it and
     deletes via virtual destructor. Needed before loading navigation for a map.
[RU] Фабрика: создаёт и возвращает новый экземпляр idAASLocal; вызывающий владеет
     им и удаляет через виртуальный деструктор. Нужен до загрузки навигации карты.
====================
*/
/*
============
idAAS::Alloc
============
*/
idAAS *idAAS::Alloc( void ) {
	return new idAASLocal;
}

/*
============
idAAS::idAAS
============
*/
// [EN] Base virtual destructor: intentionally empty because concrete idAASLocal handles file/cache cleanup. / [RU] Базовый виртуальный деструктор: намеренно пустой, очистку файла/кэшей делает idAASLocal.
idAAS::~idAAS( void ) {
}

/*
====================
idAASLocal::idAASLocal
[EN] Constructor: initializes an empty AAS with no AAS file loaded (file=NULL);
     Init() must load map navigation data before queries.
[RU] Конструктор: создаёт пустой AAS без загруженного файла (file=NULL);
     Init() должен загрузить навигационные данные карты до запросов.
====================
*/
/*
============
idAASLocal::idAASLocal
============
*/
idAASLocal::idAASLocal( void ) {
	// [EN] No AAS file loaded yet; queries will safely return defaults until Init. / [RU] Файл AAS ещё не загружен; до Init запросы безопасно возвращают значения по умолчанию.
	file = NULL;
}

/*
====================
idAASLocal::~idAASLocal
[EN] Destructor: calls Shutdown to free loaded AAS file, routing caches, travel
     time tables and obstacles.
[RU] Деструктор: вызывает Shutdown, освобождая загруженный AAS-файл, кэши
     маршрутов, таблицы времени пути и препятствия.
====================
*/
/*
============
idAASLocal::~idAASLocal
============
*/
idAASLocal::~idAASLocal( void ) {
	Shutdown();
}

/*
====================
idAASLocal::Init
[EN] Init: if the same map (name + CRC) is already loaded, keeps the AAS data and
     only removes obstacles; otherwise shuts down old data, loads the .aas file
     for mapName and sets up routing tables. Returns false if loading fails, which
     means monsters on this map have no navigation/pathfinding.
[RU] Init: если та же карта (имя + CRC) уже загружена, оставляет AAS-данные и
     только убирает препятствия; иначе выгружает старые данные, загружает .aas-файл
     для mapName и настраивает таблицы маршрутизации. false при ошибке загрузки —
     монстры на карте остаются без навигации/поиска пути.
@param mapName [EN] Map name used to find the .aas file / [RU] Имя карты для поиска .aas-файла
@param mapFileCRC [EN] CRC of map file that AAS must match / [RU] CRC файла карты, которому должен соответствовать AAS
@return [EN] True if navigation data is ready / [RU] true, если навигационные данные готовы
====================
*/
/*
============
idAASLocal::Init
============
*/
bool idAASLocal::Init( const idStr &mapName, unsigned int mapFileCRC ) {
	// [EN] Fast path: same map already loaded with matching CRC — reuse AAS and clear dynamic obstacles. / [RU] Быстрый путь: та же карта с совпадающим CRC уже загружена — переиспользуем AAS и очищаем препятствия.
	if ( file && mapName.Icmp( file->GetName() ) == 0 && mapFileCRC == file->GetCRC() ) {
		common->Printf( "Keeping %s\n", file->GetName() );
		RemoveAllObstacles();
	}
	else {
	// [EN] Different map or no data: free previous AAS/routing state first. / [RU] Другая карта или нет данных: сначала освободить прежний AAS/маршруты.
		Shutdown();

	// [EN] Load the AAS file for mapName/CRC through the AAS file manager. / [RU] Загрузить AAS-файл для mapName/CRC через менеджер AAS-файлов.
		file = AASFileManager->LoadAAS( mapName, mapFileCRC );
		if ( !file ) {
	// [EN] Loading failed: warn and return false so AI knows navigation is unavailable. / [RU] Ошибка загрузки: предупредить и вернуть false, чтобы ИИ знал об отсутствии навигации.
			common->DWarning( "Couldn't load AAS file: '%s'", mapName.c_str() );
			return false;
		}
	// [EN] Build routing caches/travel-time tables for the newly loaded AAS file. / [RU] Построить кэши маршрутов/таблицы времени пути для нового AAS-файла.
		SetupRouting();
	}
	// [EN] Init succeeded: navigation data is ready. / [RU] Init успешен: навигационные данные готовы.
	return true;
}

/*
====================
idAASLocal::Shutdown
[EN] Shutdown: frees routing caches/obstacles and releases the AAS file via the
     file manager; clears file pointer. Called on map unload/destructor or before
     loading another map.
[RU] Shutdown: освобождает кэши маршрутов/препятствия и освобождает AAS-файл через
     менеджер файлов; обнуляет указатель file. Вызывается при выгрузке карты/деструкторе
     или перед загрузкой другой карты.
====================
*/
/*
============
idAASLocal::Shutdown
============
*/
void idAASLocal::Shutdown( void ) {
	// [EN] Only clean up if a file was loaded. / [RU] Очищать только если файл был загружен.
	if ( file ) {
		ShutdownRouting();
		RemoveAllObstacles();
		AASFileManager->FreeAAS( file );
		file = NULL;
	}
}

/*
====================
idAASLocal::Stats
[EN] Stats: prints loaded AAS file info (areas/portals/settings) and routing cache
     statistics to console; developer diagnostic only, no gameplay effect.
[RU] Stats: печатает информацию о загруженном AAS-файле (области/порталы/настройки)
     и статистику кэшей маршрутов в консоль; только диагностика разработчика.
====================
*/
/*
============
idAASLocal::Stats
============
*/
	// [EN] Guard: nothing to print when no AAS file is loaded. / [RU] Проверка: печатать нечего, если AAS-файл не загружен.
void idAASLocal::Stats( void ) const {
	if ( !file ) {
		return;
	}
	// [EN] Print: file name, detailed AAS file info, and routing cache stats. / [RU] Вывести: имя файла, подробную информацию AAS и статистику кэшей маршрутов.
	common->Printf( "[%s]\n", file->GetName() );
	file->PrintInfo();
	RoutingStats();
}

/*
====================
idAASLocal::GetSettings
[EN] GetSettings: returns the AAS settings (agent bounds, speeds, gravity) from
     the loaded file, or NULL if no file is loaded. AI movement limits depend on it.
[RU] GetSettings: возвращает настройки AAS (габариты агента, скорости, гравитацию)
     из загруженного файла или NULL, если файла нет. От них зависят ограничения ИИ.
@return [EN] Settings pointer or NULL / [RU] Указатель настроек или NULL
====================
*/
/*
============
idAASLocal::GetSettings
============
*/
	// [EN] No file: return NULL settings. / [RU] Нет файла: вернуть NULL.
const idAASSettings *idAASLocal::GetSettings( void ) const {
	if ( !file ) {
		return NULL;
	}
	// [EN] Return pointer to file's settings structure. / [RU] Вернуть указатель на настройки файла.
	return &file->GetSettings();
}

/*
====================
idAASLocal::PointAreaNum
[EN] PointAreaNum: returns the AAS area containing origin via the loaded file,
     or 0 if no file/point outside areas. Tells whether AI is on navigable ground.
[RU] PointAreaNum: возвращает область AAS, содержащую origin, по загруженному файлу,
     или 0 если файла нет/точка вне областей. Показывает, стоит ли ИИ на навигации.
@param origin [EN] World point / [RU] Мировая точка
@return [EN] Area number or 0 / [RU] Номер области или 0
====================
*/
/*
============
idAASLocal::PointAreaNum
============
*/
	// [EN] No file loaded: report area 0. / [RU] Файл не загружен: вернуть область 0.
int idAASLocal::PointAreaNum( const idVec3 &origin ) const {
	if ( !file ) {
		return 0;
	}
	// [EN] Delegate lookup to the loaded AAS file. / [RU] Передать поиск загруженному AAS-файлу.
	return file->PointAreaNum( origin );
}

/*
====================
idAASLocal::PointReachableAreaNum
[EN] PointReachableAreaNum: finds the nearest reachable area for a point within
     searchBounds and allowed areaFlags using the loaded file; 0 if none/no file.
     Used to place AI entities onto the navigation mesh.
[RU] PointReachableAreaNum: находит ближайшую достижимую область для точки в
     searchBounds с допустимыми areaFlags по файлу; 0 если нет/файл не загружен.
     Используется для размещения сущностей ИИ на навигационной сетке.
@param origin [EN] World point / [RU] Мировая точка
@param searchBounds [EN] Search box / [RU] Бокс поиска
@param areaFlags [EN] Allowed area flags / [RU] Разрешённые флаги областей
@return [EN] Area number or 0 / [RU] Номер области или 0
====================
*/
/*
============
idAASLocal::PointReachableAreaNum
============
*/
	// [EN] No file: return 0. / [RU] Нет файла: вернуть 0.
int idAASLocal::PointReachableAreaNum( const idVec3 &origin, const idBounds &searchBounds, const int areaFlags ) const {
	if ( !file ) {
		return 0;
	}

	// [EN] Ask file for reachable area with no travel-flag filtering (TFL_INVALID). / [RU] Запросить у файла достижимую область без фильтра флагов движения (TFL_INVALID).
	return file->PointReachableAreaNum( origin, searchBounds, areaFlags, TFL_INVALID );
}

/*
====================
idAASLocal::BoundsReachableAreaNum
[EN] BoundsReachableAreaNum: returns the first reachable area overlapping the
     given bounds with area flags; 0 if none/no file. Used for large AI agents.
[RU] BoundsReachableAreaNum: возвращает первую достижимую область, пересекающую
     заданные границы, с флагами областей; 0 если нет/файл не загружен. Для крупных
     агентов ИИ.
@param bounds [EN] Agent bounds / [RU] Границы агента
@param areaFlags [EN] Allowed area flags / [RU] Разрешённые флаги
@return [EN] Area number or 0 / [RU] Номер области или 0
====================
*/
/*
============
idAASLocal::BoundsReachableAreaNum
============
*/
	// [EN] No file: return 0. / [RU] Нет файла: вернуть 0.
int idAASLocal::BoundsReachableAreaNum( const idBounds &bounds, const int areaFlags ) const {
	if ( !file ) {
		return 0;
	}

	// [EN] Delegate bounds query to loaded file with invalid travel flags. / [RU] Передать запрос границ файлу без фильтра флагов движения.
	return file->BoundsReachableAreaNum( bounds, areaFlags, TFL_INVALID );
}

/*
====================
idAASLocal::PushPointIntoAreaNum
[EN] PushPointIntoAreaNum: moves origin inside the given area if it is slightly
     outside/near a wall; prevents AI getting stuck on navmesh edges. No-op without file.
[RU] PushPointIntoAreaNum: сдвигает origin внутрь указанной области, если точка чуть
     снаружи/у стены; не даёт ИИ застрять на краю навмеша. Без файла ничего не делает.
@param areaNum [EN] Target area / [RU] Целевая область
@param origin [EN] Point corrected in place / [RU] Точка, исправляемая на месте
====================
*/
/*
============
idAASLocal::PushPointIntoAreaNum
============
*/
	// [EN] No file: nothing to adjust. / [RU] Нет файла: корректировать нечего.
void idAASLocal::PushPointIntoAreaNum( int areaNum, idVec3 &origin ) const {
	if ( !file ) {
		return;
	}
	// [EN] Delegate point adjustment to the loaded AAS file. / [RU] Передать корректировку точки загруженному AAS-файлу.
	file->PushPointIntoAreaNum( areaNum, origin );
}

/*
====================
idAASLocal::AreaCenter
[EN] AreaCenter: returns the precomputed center point of an AAS area, or zero
     vector if no file. Used by AI anchors/debug markers.
[RU] AreaCenter: возвращает предрасчитанную центральную точку области AAS или
     нулевой вектор, если файла нет. Используется якорями ИИ/отладкой.
@param areaNum [EN] Area number / [RU] Номер области
@return [EN] World-space center / [RU] Мировая центральная точка
====================
*/
/*
============
idAASLocal::AreaCenter
============
*/
	// [EN] No file: return world origin. / [RU] Нет файла: вернуть начало координат.
idVec3 idAASLocal::AreaCenter( int areaNum ) const {
	if ( !file ) {
		return vec3_origin;
	}
	// [EN] Return center stored in the area data. / [RU] Вернуть центр из данных области.
	return file->GetArea( areaNum ).center;
}

/*
====================
idAASLocal::AreaFlags
[EN] AreaFlags: returns the content/type flags of an AAS area (or 0 without file);
     influences whether AI may use the area.
[RU] AreaFlags: возвращает флаги содержимого/типа области AAS (или 0 без файла);
     влияют на то, может ли ИИ использовать область.
@param areaNum [EN] Area number / [RU] Номер области
@return [EN] Flags bitmask / [RU] Битовая маска флагов
====================
*/
/*
============
idAASLocal::AreaFlags
============
*/
	// [EN] No file: no flags. / [RU] Нет файла: флагов нет.
int idAASLocal::AreaFlags( int areaNum ) const {
	if ( !file ) {
		return 0;
	}
	// [EN] Return flags field of the area. / [RU] Вернуть поле flags области.
	return file->GetArea( areaNum ).flags;
}

/*
====================
idAASLocal::AreaTravelFlags
[EN] AreaTravelFlags: returns travel-mode flags allowed through an AAS area
     (walk/fly/etc.) or 0 without file; routing uses them to filter paths.
[RU] AreaTravelFlags: возвращает флаги разрешённых способов движения через область
     AAS (ходьба/полёт и т.д.) или 0 без файла; маршрутизация фильтрует пути.
@param areaNum [EN] Area number / [RU] Номер области
@return [EN] Travel flags / [RU] Флаги движения
====================
*/
/*
============
idAASLocal::AreaTravelFlags
============
*/
	// [EN] No file: no travel flags. / [RU] Нет файла: флагов движения нет.
int idAASLocal::AreaTravelFlags( int areaNum ) const {
	if ( !file ) {
		return 0;
	}
	// [EN] Return travelFlags field of the area. / [RU] Вернуть поле travelFlags области.
	return file->GetArea( areaNum ).travelFlags;
}

/*
====================
idAASLocal::Trace
[EN] Trace: traces a line through AAS areas via the loaded file and fills trace
     with first hit area/fraction. Without a file it marks the whole segment blocked
     (fraction 0, lastAreaNum 0, numAreas 0) and returns true.
[RU] Trace: трассирует линию по областям AAS через загруженный файл и заполняет trace
     первой областью/долей попадания. Без файла помечает весь отрезок заблокированным
     (fraction 0, lastAreaNum 0, numAreas 0) и возвращает true.
@param trace [EN] Output trace data / [RU] Выходные данные трейса
@param start [EN] Start point / [RU] Начало
@param end [EN] End point / [RU] Конец
@return [EN] True if blocked / [RU] true, если заблокировано
====================
*/
/*
============
idAASLocal::Trace
============
*/
bool idAASLocal::Trace( aasTrace_t &trace, const idVec3 &start, const idVec3 &end ) const {
	// [EN] No file: return a fully blocked trace so callers treat line as obstructed. / [RU] Нет файла: вернуть полностью заблокированный трейс, чтобы вызывающие считали линию закрытой.
	if ( !file ) {
		trace.fraction = 0.0f;
		trace.lastAreaNum = 0;
		trace.numAreas = 0;
		return true;
	}
	// [EN] Perform AAS trace through loaded file. / [RU] Выполнить трассировку AAS по загруженному файлу.
	return file->Trace( trace, start, end );
}

/*
====================
idAASLocal::GetPlane
[EN] GetPlane: returns plane geometry by index from the AAS file; without file
     returns a static zero dummy plane (safe reference). Used for edge/trace geometry.
[RU] GetPlane: возвращает геометрию плоскости по индексу из AAS-файла; без файла —
     статическую нулевую плоскость (безопасная ссылка). Для геометрии рёбер/трейсов.
@param planeNum [EN] Plane index / [RU] Индекс плоскости
@return [EN] Plane reference / [RU] Ссылка на плоскость
====================
*/
/*
============
idAASLocal::GetPlane
============
*/
	// [EN] No file: return reference to static dummy zero plane. / [RU] Нет файла: вернуть ссылку на статическую нулевую плоскость.
const idPlane &idAASLocal::GetPlane( int planeNum ) const {
	if ( !file ) {
		static idPlane dummy;
		return dummy;
	}
	// [EN] Return requested plane from AAS geometry. / [RU] Вернуть запрошенную плоскость из геометрии AAS.
	return file->GetPlane( planeNum );
}

/*
====================
idAASLocal::GetEdgeVertexNumbers
[EN] GetEdgeVertexNumbers: fills verts[0..1] with the two vertex indices of an AAS
     edge; sign of edgeNum selects edge orientation (INTSIGNBITSET/NOTSET). Without
     file returns zero indices. Used for wall/edge geometry and debug drawing.
[RU] GetEdgeVertexNumbers: заполняет verts[0..1] двумя индексами вершин ребра AAS;
     знак edgeNum задаёт ориентацию ребра (INTSIGNBITSET/NOTSET). Без файла возвращает
     нулевые индексы. Используется геометрией стен/рёбер и отладкой.
@param edgeNum [EN] Signed edge number / [RU] Знаковый номер ребра
@param verts [EN] Output two vertex indices / [RU] Выходной массив из двух индексов
====================
*/
/*
============
idAASLocal::GetEdgeVertexNumbers
============
*/
	// [EN] No file: zero both output vertices. / [RU] Нет файла: обнулить обе выходные вершины.
void idAASLocal::GetEdgeVertexNumbers( int edgeNum, int verts[2] ) const {
	if ( !file ) {
		verts[0] = verts[1] = 0;
		return;
	}
	// [EN] Pointer to the edge's two stored vertex numbers (abs(edgeNum) selects edge, sign selects order). / [RU] Указатель на два номера вершин ребра (abs(edgeNum) выбирает ребро, знак — порядок).
	const int *v = file->GetEdge( abs(edgeNum) ).vertexNum;
	// [EN] verts[0] gets vertex selected by sign bit of edgeNum. / [RU] verts[0] получает вершину по знаковому биту edgeNum.
	verts[0] = v[INTSIGNBITSET(edgeNum)];
	// [EN] verts[1] gets the opposite vertex. / [RU] verts[1] получает противоположную вершину.
	verts[1] = v[INTSIGNBITNOTSET(edgeNum)];
}

/*
====================
idAASLocal::GetEdge
[EN] GetEdge: returns world-space start/end points of an AAS edge; sign of
     edgeNum selects direction/order, abs(edgeNum) selects the edge. Without file
     zeroes start/end. Used by AI wall following and debug visualization.
[RU] GetEdge: возвращает мировые начало/конец ребра AAS; знак edgeNum задаёт
     направление/порядок, abs(edgeNum) выбирает ребро. Без файла обнуляет start/end.
     Используется обходом стен ИИ и отладочной визуализацией.
@param edgeNum [EN] Signed edge number / [RU] Знаковый номер ребра
@param start [EN] Output start point / [RU] Выходное начало
@param end [EN] Output end point / [RU] Выходной конец
====================
*/
/*
============
idAASLocal::GetEdge
============
*/
	// [EN] No file: zero output endpoints. / [RU] Нет файла: обнулить выходные точки.
void idAASLocal::GetEdge( int edgeNum, idVec3 &start, idVec3 &end ) const {
	if ( !file ) {
		start.Zero();
		end.Zero();
		return;
	}
	// [EN] Vertex-number pair of the edge selected by abs(edgeNum). / [RU] Пара номеров вершин ребра, выбранного abs(edgeNum).
	const int *v = file->GetEdge( abs(edgeNum) ).vertexNum;
	// [EN] Start point uses vertex chosen by sign bit of edgeNum. / [RU] Начальная точка — вершина по знаковому биту edgeNum.
	start = file->GetVertex( v[INTSIGNBITSET(edgeNum)] );
	// [EN] End point uses the opposite vertex. / [RU] Конечная точка — противоположная вершина.
	end = file->GetVertex( v[INTSIGNBITNOTSET(edgeNum)] );
}
