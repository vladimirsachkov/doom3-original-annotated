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
	полигональной моделью. Внутренние структуры данных, рабочая структура
	трассировки и объявление локального менеджера коллизий.

===============================================================================
*/

#include "CollisionModel.h"
// [EN] Public collision-model manager interface and contact/trace types used throughout this internal header.
// [RU] Публичный интерфейс менеджера коллизионных моделей и типы контактов/трассировки, используемые во всём этом внутреннем заголовке.

// [EN] Minimum size of a spatial-subdivision node region used when building the axial BSP tree.
// [RU] Минимальный размер области узла пространственного разбиения при построении осевого BSP-дерева.
#define MIN_NODE_SIZE						64.0f
// [EN] Maximum number of polygons that may be stored in one node before the node is split.
// [RU] Максимальное число полигонов, которое может храниться в одном узле до его разделения.
#define MAX_NODE_POLYGONS					128
// [EN] Maximum number of edges per polygon; also sizes per-polygon cache arrays in cm_traceWork_t.
// [RU] Максимальное число рёбер одного полигона; также задаёт размеры кэш-массивов в cm_traceWork_t.
#define CM_MAX_POLYGON_EDGES				64
// [EN] Arc length used when approximating rotational motion by linear translation steps.
// [RU] Длина дуги, используемая при аппроксимации вращения линейными шагами перемещения.
#define CIRCLE_APPROXIMATION_LENGTH			64.0f

// [EN] Maximum number of collision models/submodels the manager can hold.
// [RU] Максимальное число коллизионных моделей/подмоделей, которое может хранить менеджер.
#define	MAX_SUBMODELS						2048
// [EN] Handle/index reserved for the aggregate trace-model collision structure.
// [RU] Дескриптор/индекс, зарезервированный для составной структуры столкновений модели трассировки.
#define	TRACE_MODEL_HANDLE					MAX_SUBMODELS

// [EN] Grid size per axis for the vertex hash table; must be a power of two.
// [RU] Размер сетки по одной оси для хэш-таблицы вершин; должен быть степенью двойки.
#define VERTEX_HASH_BOXSIZE					(1<<6)	// must be power of 2
												// [RU] должно быть степенью двойки
// [EN] Total number of buckets in the vertex hash table.
// [RU] Общее число корзин хэш-таблицы вершин.
#define VERTEX_HASH_SIZE					(VERTEX_HASH_BOXSIZE*VERTEX_HASH_BOXSIZE)
// [EN] Number of buckets in the edge hash table.
// [RU] Число корзин хэш-таблицы рёбер.
#define EDGE_HASH_SIZE						(1<<14)

// [EN] Number of nodes in a small allocation block for the node allocator.
// [RU] Число узлов в малом блоке распределения для аллокатора узлов.
#define NODE_BLOCK_SIZE_SMALL				8
// [EN] Number of nodes in a large allocation block for the node allocator.
// [RU] Число узлов в большом блоке распределения для аллокатора узлов.
#define NODE_BLOCK_SIZE_LARGE				256
// [EN] Number of polygon/brush references in a small allocation block.
// [RU] Число ссылок на полигоны/браши в малом блоке распределения.
#define REFERENCE_BLOCK_SIZE_SMALL			8
// [EN] Number of polygon/brush references in a large allocation block.
// [RU] Число ссылок на полигоны/браши в большом блоке распределения.
#define REFERENCE_BLOCK_SIZE_LARGE			256

// [EN] Maximum number of winding fragments kept in a cm_windingList_t.
// [RU] Максимальное число фрагментов контуров, хранимых в cm_windingList_t.
#define MAX_WINDING_LIST					128		// quite a few are generated at times
												// [RU] иногда генерируется довольно много фрагментов
// [EN] Epsilon used during winding integration/clipping tests.
// [RU] Эпсилон, используемый при интегрировании/отсечении контуров.
#define INTEGRAL_EPSILON					0.01f
// [EN] Epsilon for treating two vertex positions as coincident.
// [RU] Эпсилон для признания двух позиций вершин совпадающими.
#define VERTEX_EPSILON						0.1f
// [EN] Epsilon used when chopping windings against brushes.
// [RU] Эпсилон, используемый при обрезании контуров брашами.
#define CHOP_EPSILON						0.1f


// [EN] A list of winding fragments produced while clipping polygon windings against brushes; all fragments share one plane normal and contents.
// [RU] Список фрагментов контуров, полученных при обрезании контуров полигонов брашами; все фрагменты имеют общую нормаль плоскости и содержимое.
typedef struct cm_windingList_s {
	int					numWindings;			// number of windings
												// [RU] количество контуров (фрагментов)
	idFixedWinding		w[MAX_WINDING_LIST];	// windings
												// [RU] массив контуров (фрагментов)
	idVec3				normal;					// normal for all windings
												// [RU] нормаль, общая для всех контуров
	idBounds			bounds;					// bounds of all windings in list
												// [RU] общие габариты всех контуров списка
	idVec3				origin;					// origin for radius
												// [RU] центр (начало), относительно которого задан радиус
	float				radius;					// radius relative to origin for all windings
												// [RU] радиус всех контуров относительно origin
	int					contents;				// winding surface contents
												// [RU] содержимое поверхности контуров
	int					primitiveNum;			// number of primitive the windings came from
												// [RU] номер примитива, из которого получены контуры
} cm_windingList_t;

/*
===============================================================================

Collision model

===============================================================================
*/
/*
===============================================================================

[RU] Коллизионная модель (структуры данных геометрии и пространственного
разбиения)

===============================================================================
*/

// [EN] One collision-model vertex: position plus cached bit sets used to avoid repeated sidedness tests during traces.
// [RU] Одна вершина коллизионной модели: позиция и кэшированные битовые наборы для избежания повторных проверок сторон при трассировке.
typedef struct cm_vertex_s {
	idVec3					p;					// vertex point
												// [RU] позиция вершины
	int						checkcount;			// for multi-check avoidance
												// [RU] счётчик для избежания повторных проверок
	unsigned long			side;				// each bit tells at which side this vertex passes one of the trace model edges
												// [RU] каждый бит хранит, с какой стороны вершина проходит мимо одного из рёбер модели трассировки
	unsigned long			sideSet;			// each bit tells if sidedness for the trace model edge has been calculated yet
												// [RU] каждый бит показывает, вычислена ли уже сторона для соответствующего ребра модели трассировки
} cm_vertex_t;

// [EN] One collision-model edge: vertex indices, flags and cached sidedness relative to trace-model vertices/edges.
// [RU] Одно ребро коллизионной модели: индексы вершин, флаги и кэшированная сторона относительно вершин/рёбер модели трассировки.
typedef struct cm_edge_s {
	int						checkcount;			// for multi-check avoidance
												// [RU] счётчик для избежания повторных проверок
	unsigned short			internal;			// a trace model can never collide with internal edges
												// [RU] модель трассировки никогда не может столкнуться с внутренними рёбрами
	unsigned short			numUsers;			// number of polygons using this edge
												// [RU] количество полигонов, использующих это ребро
	unsigned long			side;				// each bit tells at which side of this edge one of the trace model vertices passes
												// [RU] каждый бит хранит, с какой стороны этого ребра проходит одна из вершин модели трассировки
	unsigned long			sideSet;			// each bit tells if sidedness for the trace model vertex has been calculated yet
												// [RU] каждый бит показывает, вычислена ли уже сторона для соответствующей вершины модели трассировки
	int						vertexNum[2];		// start and end point of edge
												// [RU] индексы начальной и конечной вершин ребра
	idVec3					normal;				// edge normal
												// [RU] нормаль ребра
} cm_edge_t;

// [EN] Header of a contiguous memory block used by the polygon allocator; next points to the first free byte inside the block.
// [RU] Заголовок непрерывного блока памяти для аллокатора полигонов; next указывает на первый свободный байт внутри блока.
typedef struct cm_polygonBlock_s {
	int						bytesRemaining;		// [EN] free bytes left in this block; [RU] количество свободных байт в этом блоке
	byte *					next;				// [EN] pointer to the next free byte in the block; [RU] указатель на следующий свободный байт блока
} cm_polygonBlock_t;

// [EN] Collision-model polygon: a convex planar face with bounds, plane, material, contents and a variable-length list of edge indices.
// [RU] Полигон коллизионной модели: выпуклая плоская грань с габаритами, плоскостью, материалом, содержимым и списком индексов рёбер переменной длины.
typedef struct cm_polygon_s {
	idBounds				bounds;				// polygon bounds
												// [RU] габариты полигона
	int						checkcount;			// for multi-check avoidance
												// [RU] счётчик для избежания повторных проверок
	int						contents;			// contents behind polygon
												// [RU] содержимое за полигоном
	const idMaterial *		material;			// material
												// [RU] материал
	idPlane					plane;				// polygon plane
												// [RU] плоскость полигона
	int						numEdges;			// number of edges
												// [RU] количество рёбер
	int						edges[1];			// variable sized, indexes into cm_edge_t list
												// [RU] массив переменного размера: индексы (со знаком) в массив cm_edge_t
} cm_polygon_t;

// [EN] Single linked-list node referencing one polygon; stored in nodes of the spatial subdivision tree.
// [RU] Узел односвязного списка, ссылающийся на один полигон; хранится в узлах дерева пространственного разбиения.
typedef struct cm_polygonRef_s {
	cm_polygon_t *			p;					// pointer to polygon
												// [RU] указатель на полигон
	struct cm_polygonRef_s *next;				// next polygon in chain
												// [RU] следующий полигон в цепочке
} cm_polygonRef_t;

// [EN] Contiguous block from which cm_polygonRef_t entries are allocated; blocks themselves form a linked list.
// [RU] Непрерывный блок, из которого выделяются элементы cm_polygonRef_t; блоки связаны в список.
typedef struct cm_polygonRefBlock_s {
	cm_polygonRef_t *		nextRef;			// next polygon reference in block
												// [RU] следующая ссылка на полигон в блоке
	struct cm_polygonRefBlock_s *next;			// next block with polygon references
												// [RU] следующий блок со ссылками на полигоны
} cm_polygonRefBlock_t;

// [EN] Header of a contiguous memory block used by the brush allocator.
// [RU] Заголовок непрерывного блока памяти для аллокатора брашей.
typedef struct cm_brushBlock_s {
	int						bytesRemaining;		// [EN] free bytes left in this block; [RU] количество свободных байт в этом блоке
	byte *					next;				// [EN] pointer to the next free byte in the block; [RU] указатель на следующий свободный байт блока
} cm_brushBlock_t;

// [EN] Collision-model brush: a convex volume defined by bounding planes, with bounds, contents and material.
// [RU] Браш коллизионной модели: выпуклый объём, заданный ограничивающими плоскостями, с габаритами, содержимым и материалом.
typedef struct cm_brush_s {
	int						checkcount;			// for multi-check avoidance
												// [RU] счётчик для избежания повторных проверок
	idBounds				bounds;				// brush bounds
												// [RU] габариты браша
	int						contents;			// contents of brush
												// [RU] содержимое браша
	const idMaterial *		material;			// material
												// [RU] материал
	int						primitiveNum;		// number of brush primitive
												// [RU] номер примитива-браша
	int						numPlanes;			// number of bounding planes
												// [RU] количество ограничивающих плоскостей
	idPlane					planes[1];			// variable sized
												// [RU] массив плоскостей переменного размера
} cm_brush_t;

// [EN] Single linked-list node referencing one brush in the spatial subdivision tree.
// [RU] Узел односвязного списка, ссылающийся на один браш в дереве пространственного разбиения.
typedef struct cm_brushRef_s {
	cm_brush_t *			b;					// pointer to brush
												// [RU] указатель на браш
	struct cm_brushRef_s *	next;				// next brush in chain
												// [RU] следующий браш в цепочке
} cm_brushRef_t;

// [EN] Contiguous block from which cm_brushRef_t entries are allocated.
// [RU] Непрерывный блок, из которого выделяются элементы cm_brushRef_t.
typedef struct cm_brushRefBlock_s {
	cm_brushRef_t *			nextRef;			// next brush reference in block
												// [RU] следующая ссылка на браш в блоке
	struct cm_brushRefBlock_s *next;			// next block with brush references
												// [RU] следующий блок со ссылками на браши
} cm_brushRefBlock_t;

// [EN] Node of the axial BSP tree used for spatial subdivision: either an internal split along one axis or a leaf (planeType == -1) holding polygon/brush references.
// [RU] Узел осевого BSP-дерева пространственного разбиения: либо внутреннее разбиение по одной оси, либо лист (planeType == -1) со ссылками на полигоны/браши.
typedef struct cm_node_s {
	int						planeType;			// node axial plane type
												// [RU] тип осевой плоскости узла (0, 1, 2 — ось разбиения; -1 — лист)
	float					planeDist;			// node plane distance
												// [RU] расстояние до плоскости узла
	cm_polygonRef_t *		polygons;			// polygons in node
												// [RU] список полигонов в узле
	cm_brushRef_t *			brushes;			// brushes in node
												// [RU] список брашей в узле
	struct cm_node_s *		parent;				// parent of this node
												// [RU] родительский узел
	struct cm_node_s *		children[2];		// node children
												// [RU] дочерние узлы (0 — положительная сторона плоскости, 1 — отрицательная)
} cm_node_t;

// [EN] Contiguous block from which cm_node_t entries are allocated.
// [RU] Непрерывный блок, из которого выделяются элементы cm_node_t.
typedef struct cm_nodeBlock_s {
	cm_node_t *				nextNode;			// next node in block
												// [RU] следующий узел в блоке
	struct cm_nodeBlock_s *next;				// next block with nodes
												// [RU] следующий блок с узлами
} cm_nodeBlock_t;

// [EN] Complete collision model: geometry arrays, axial BSP tree root, allocator block lists and statistics.
// [RU] Полная коллизионная модель: массивы геометрии, корень осевого BSP-дерева, списки блоков аллокаторов и статистика.
typedef struct cm_model_s {
	idStr					name;				// model name
												// [RU] имя модели
	idBounds				bounds;				// model bounds
												// [RU] габариты модели
	int						contents;			// all contents of the model ored together
												// [RU] все флаги содержимого модели, объединённые побитовым ИЛИ
	bool					isConvex;			// set if model is convex
												// [RU] установлен, если модель выпуклая
	// model geometry
	// [RU] геометрия модели
	int						maxVertices;		// size of vertex array
												// [RU] размер массива вершин
	int						numVertices;		// number of vertices
												// [RU] количество вершин
	cm_vertex_t *			vertices;			// array with all vertices used by the model
												// [RU] массив всех вершин модели
	int						maxEdges;			// size of edge array
												// [RU] размер массива рёбер
	int						numEdges;			// number of edges
												// [RU] количество рёбер
	cm_edge_t *				edges;				// array with all edges used by the model
												// [RU] массив всех рёбер модели
	cm_node_t *				node;				// first node of spatial subdivision
												// [RU] корневой узел пространственного разбиения
	// blocks with allocated memory
	// [RU] блоки выделенной памяти
	cm_nodeBlock_t *		nodeBlocks;			// list with blocks of nodes
												// [RU] список блоков с узлами
	cm_polygonRefBlock_t *	polygonRefBlocks;	// list with blocks of polygon references
												// [RU] список блоков со ссылками на полигоны
	cm_brushRefBlock_t *	brushRefBlocks;		// list with blocks of brush references
												// [RU] список блоков со ссылками на браши
	cm_polygonBlock_t *		polygonBlock;		// memory block with all polygons
												// [RU] блок памяти со всеми полигонами
	cm_brushBlock_t *		brushBlock;			// memory block with all brushes
												// [RU] блок памяти со всеми брашами
	// statistics
	// [RU] статистика
	int						numPolygons;		// [EN] number of unique polygons in the model; [RU] количество уникальных полигонов в модели
	int						polygonMemory;		// [EN] bytes allocated for polygons; [RU] объём памяти в байтах, выделенный под полигоны
	int						numBrushes;			// [EN] number of unique brushes in the model; [RU] количество уникальных брашей в модели
	int						brushMemory;		// [EN] bytes allocated for brushes; [RU] объём памяти в байтах, выделенный под браши
	int						numNodes;			// [EN] number of axial BSP nodes; [RU] количество узлов осевого BSP-дерева
	int						numBrushRefs;		// [EN] number of brush references; [RU] количество ссылок на браши
	int						numPolygonRefs;		// [EN] number of polygon references; [RU] количество ссылок на полигоны
	int						numInternalEdges;	// [EN] number of edges marked internal; [RU] количество рёбер, помеченных как внутренние
	int						numSharpEdges;		// [EN] number of sharp edges (adjacent plane normals strongly diverging) counted while calculating edge normals; [RU] количество «острых» рёбер (с сильным расхождением нормалей смежных плоскостей), подсчитанных при вычислении нормалей рёбер
	int						numRemovedPolys;	// [EN] polygons removed because they were inside solid/brushes; [RU] количество полигонов, удалённых как находящиеся внутри твёрдого тела/брашей
	int						numMergedPolys;		// [EN] polygons removed by merging into neighbours; [RU] количество полигонов, удалённых в результате объединения с соседними
	int						usedMemory;			// [EN] total bytes attributed to the model; [RU] суммарный объём памяти в байтах, отнесённый к модели
} cm_model_t;

/*
===============================================================================

Data used during collision detection calculations

===============================================================================
*/
/*
===============================================================================

[RU] Данные, используемые во время вычислений обнаружения столкновений

===============================================================================
*/

// [EN] Per-vertex state of the trace model during one collision query (current/end positions, movement Pluecker line, rotation data).
// [RU] Состояние одной вершины модели трассировки в ходе одного запроса столкновения (текущая/конечная позиции, плюккерова прямая перемещения, данные вращения).
typedef struct cm_trmVertex_s {
	int used;										// true if this vertex is used for collision detection
													// [RU] true, если вершина участвует в обнаружении столкновений
	idVec3 p;										// vertex position
													// [RU] позиция вершины
	idVec3 endp;									// end point of vertex after movement
													// [RU] конечная точка вершины после перемещения
	int polygonSide;								// side of polygon this vertex is on (rotational collision)
													// [RU] сторона полигона, на которой находится вершина (при вращении)
	idPluecker pl;									// pluecker coordinate for vertex movement
													// [RU] плюккерова координата линии перемещения вершины
	idVec3 rotationOrigin;							// rotation origin for this vertex
													// [RU] центр вращения для этой вершины
	idBounds rotationBounds;						// rotation bounds for this vertex
													// [RU] габариты, заметаемые вершиной при вращении
} cm_trmVertex_t;

// [EN] Per-edge state of the trace model: endpoints, vertex indices, Pluecker coordinates (line and rotated-about-z line) and rotation bounds.
// [RU] Состояние одного ребра модели трассировки: концы, индексы вершин, плюккеровы координаты (прямая и прямая при вращении вокруг z) и габариты вращения.
typedef struct cm_trmEdge_s {
	int used;										// true when vertex is used for collision detection
													// [RU] true, когда ребро участвует в обнаружении столкновений (комментарий оригинала: «вершина»)
	idVec3 start;									// start of edge
													// [RU] начало ребра
	idVec3 end;										// end of edge
													// [RU] конец ребра
	int vertexNum[2];								// indexes into cm_traceWork_t->vertices
													// [RU] индексы в массиве cm_traceWork_t->vertices
	idPluecker pl;									// pluecker coordinate for edge
													// [RU] плюккерова координата ребра
	idVec3 cross;									// (z,-y,x) of cross product between edge dir and movement dir
													// [RU] (z,-y,x) векторного произведения направления ребра и направления перемещения
	idBounds rotationBounds;						// rotation bounds for this edge
													// [RU] габариты, заметаемые ребром при вращении
	idPluecker plzaxis;								// pluecker coordinate for rotation about the z-axis
													// [RU] плюккерова координата ребра при вращении вокруг оси z
	unsigned short bitNum;							// vertex bit number
													// [RU] номер бита вершины
} cm_trmEdge_t;

// [EN] Per-polygon state of the trace model: plane, edge index list and rotation bounds.
// [RU] Состояние одного полигона модели трассировки: плоскость, список индексов рёбер и габариты вращения.
typedef struct cm_trmPolygon_s {
	int used;										// [EN] true if the polygon participates in the current query; [RU] true, если полигон участвует в текущем запросе
	idPlane plane;									// polygon plane
													// [RU] плоскость полигона
	int numEdges;									// number of edges
													// [RU] количество рёбер
	int edges[MAX_TRACEMODEL_POLYEDGES];			// index into cm_traceWork_t->edges
													// [RU] индексы (со знаком) в массив cm_traceWork_t->edges
	idBounds rotationBounds;						// rotation bounds for this polygon
													// [RU] габариты, заметаемые полигоном при вращении
} cm_trmPolygon_t;

// [EN] Shared work structure for a single collision query (trace model state, transformation, search bounds, best result and optional contact output).
// [RU] Общая рабочая структура одного запроса столкновения (состояние модели трассировки, преобразование, область поиска, лучший результат и опциональный вывод контактов).
typedef struct cm_traceWork_s {
	int numVerts;									// [EN] number of active trace-model vertices; [RU] количество активных вершин модели трассировки
	cm_trmVertex_t vertices[MAX_TRACEMODEL_VERTS];	// trm vertices
													// [RU] вершины модели трассировки
	int numEdges;									// [EN] number of active trace-model edges; [RU] количество активных рёбер модели трассировки
	cm_trmEdge_t edges[MAX_TRACEMODEL_EDGES+1];		// trm edges
													// [RU] рёбра модели трассировки (индекс 0 не используется)
	int numPolys;									// [EN] number of active trace-model polygons; [RU] количество активных полигонов модели трассировки
	cm_trmPolygon_t polys[MAX_TRACEMODEL_POLYS];	// trm polygons
													// [RU] полигоны модели трассировки
	cm_model_t *model;								// model colliding with
													// [RU] модель, с которой проверяется столкновение
	idVec3 start;									// start of trace
													// [RU] начало трассировки
	idVec3 end;										// end of trace
													// [RU] конец трассировки
	idVec3 dir;										// trace direction
													// [RU] направление трассировки (вектор перемещения)
	idBounds bounds;								// bounds of full trace
													// [RU] габариты всей трассировки
	idBounds size;									// bounds of transformed trm relative to start
													// [RU] габариты преобразованной модели трассировки относительно start
	idVec3 extents;									// largest of abs(size[0]) and abs(size[1]) for BSP trace
													// [RU] максимальные из abs(size[0]) и abs(size[1]) по осям для обхода BSP
	int contents;									// ignore polygons that do not have any of these contents flags
													// [RU] игнорировать полигоны, у которых нет ни одного из этих флагов содержимого
	trace_t trace;									// collision detection result
													// [RU] результат обнаружения столкновений (лучшее найденное попадание)

	bool rotation;									// true if calculating rotational collision
													// [RU] true, если вычисляется столкновение при вращении
	bool pointTrace;								// true if only tracing a point
													// [RU] true, если трассируется только точка
	bool positionTest;								// true if not tracing but doing a position test
													// [RU] true, если выполняется проверка положения, а не трассировка
	bool isConvex;									// true if the trace model is convex
													// [RU] true, если модель трассировки выпуклая
	bool axisIntersectsTrm;							// true if the rotation axis intersects the trace model
													// [RU] true, если ось вращения пересекает модель трассировки
	bool getContacts;								// true if retrieving contacts
													// [RU] true, если выполняется сбор контактных точек
	bool quickExit;									// set to quickly stop the collision detection calculations
													// [RU] устанавливается для быстрого прекращения вычислений столкновений

	idVec3 origin;									// origin of rotation in model space
													// [RU] центр вращения в пространстве модели
	idVec3 axis;									// rotation axis in model space
													// [RU] ось вращения в пространстве модели
	idMat3 matrix;									// rotates axis of rotation to the z-axis
													// [RU] матрица, совмещающая ось вращения с осью z
	float angle;									// angle for rotational collision
													// [RU] угол вращения для расчёта столкновения
	float maxTan;									// max tangent of half the positive angle used instead of fraction
													// [RU] максимальный тангенс половины положительного угла, используется вместо доли
	float radius;									// rotation radius of trm start
													// [RU] радиус вращения начала модели трассировки
	idRotation modelVertexRotation;					// inverse rotation for model vertices
													// [RU] обратное вращение для вершин модели

	contactInfo_t *contacts;						// array with contacts
													// [RU] массив для сохраняемых контактов
	int maxContacts;								// max size of contact array
													// [RU] максимальный размер массива контактов
	int numContacts;								// number of contacts found
													// [RU] количество найденных контактов

	idPlane heartPlane1;							// polygons should be near anough the trace heart planes
													// [RU] полигоны должны быть достаточно близко к «сердечным» плоскостям трассировки
	float maxDistFromHeartPlane1;					// [EN] maximum allowed distance of a polygon from heartPlane1; [RU] максимально допустимое расстояние от полигона до heartPlane1
	idPlane heartPlane2;							// [EN] second heart plane (its normal is perpendicular to the trace direction); [RU] вторая «сердечная» плоскость (её нормаль перпендикулярна направлению трассировки)
	float maxDistFromHeartPlane2;					// [EN] maximum allowed distance of a polygon from heartPlane2; [RU] максимально допустимое расстояние от полигона до heartPlane2
	idPluecker polygonEdgePlueckerCache[CM_MAX_POLYGON_EDGES];	// [EN] cache of Pluecker coordinates of the polygon's edges for one polygon test; [RU] кэш плюккеровых координат рёбер текущего проверяемого полигона
	idPluecker polygonVertexPlueckerCache[CM_MAX_POLYGON_EDGES];	// [EN] cache of Pluecker coordinates of the polygon's vertices' movement rays; [RU] кэш плюккеровых координат лучей перемещения вершин полигона
	idVec3 polygonRotationOriginCache[CM_MAX_POLYGON_EDGES];	// [EN] cache of per-vertex rotation origins projected onto the rotation plane; [RU] кэш центров вращения вершин, спроецированных на плоскость вращения
} cm_traceWork_t;

/*
===============================================================================

Collision Map

===============================================================================
*/
/*
===============================================================================

[RU] Коллизионная карта (предзагруженное дерево .proc и локальный менеджер
коллизионных моделей)

===============================================================================
*/

// [EN] Node of the precomputed procedural BSP tree (.proc) loaded for pruning polygons hidden inside solid areas.
// [RU] Узел предвычисленного процедурного BSP-дерева (.proc), загружаемого для отсечения полигонов, скрытых внутри твёрдых областей.
typedef struct cm_procNode_s {
	idPlane plane;					// [EN] splitting plane of this proc node; [RU] секущая плоскость этого узла .proc
	int children[2];				// negative numbers are (-1 - areaNumber), 0 = solid
									// [RU] отрицательные числа означают (-1 - areaNumber), 0 = твёрдое тело
} cm_procNode_t;

// [EN] Concrete collision-model manager implementing the public idCollisionModelManager interface, including model loading/building, tracing, contacts and debug drawing.
// [RU] Конкретный менеджер коллизионных моделей, реализующий публичный интерфейс idCollisionModelManager: загрузку/построение моделей, трассировку, контакты и отладочную отрисовку.
class idCollisionModelManagerLocal : public idCollisionModelManager {
public:
	// load collision models from a map file
	// [RU] загрузить коллизионные модели из файла карты
	/**
	 * [EN] Builds collision models for all entities of the supplied map file and makes them available for queries.
	 * [RU] Строит коллизионные модели для всех сущностей переданного файла карты и делает их доступными для запросов.
	 * @param mapFile [EN] parsed map file to build collision models from; [RU] разобранный файл карты для построения коллизионных моделей.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			LoadMap( const idMapFile *mapFile );
	// frees all the collision models
	// [RU] освобождает все коллизионные модели
	/**
	 * [EN] Frees every loaded collision model, their memory blocks, hash tables and proc-BSP data.
	 * [RU] Освобождает все загруженные коллизионные модели, их блоки памяти, хэш-таблицы и данные .proc BSP.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FreeMap( void );

	// get clip handle for model
	// [RU] получить дескриптор (clip handle) модели
	/**
	 * [EN] Finds or loads a collision model by name and returns its handle; only .cm files are loaded when precache is true.
	 * [RU] Находит или загружает коллизионную модель по имени и возвращает её дескриптор; при precache == true загружаются только файлы .cm.
	 * @param modelName [EN] name/path of the collision model; [RU] имя/путь коллизионной модели.
	 * @param precache [EN] if true, do not spend time converting render models into collision models; [RU] если true, не тратить время на преобразование render-моделей в коллизионные.
	 * @return [EN] model handle, or 0/negative on failure; [RU] дескриптор модели или 0/отрицательное значение при ошибке.
	 */
	cmHandle_t		LoadModel( const char *modelName, const bool precache );
	// sets up a trace model for collision with other trace models
	// [RU] создаёт структуру модели трассировки для столкновений с другими моделями трассировки
	/**
	 * [EN] Registers a trace model's polygons/brush in the reusable trace-model slot (models[MAX_SUBMODELS]) and returns its handle.
	 * [RU] Регистрирует полигоны/браш модели трассировки в переиспользуемом слоте (models[MAX_SUBMODELS]) и возвращает его дескриптор.
	 * @param trm [EN] trace model geometry to register; [RU] геометрия регистрируемой модели трассировки.
	 * @param material [EN] material associated with the trace-model surfaces; [RU] материал поверхностей модели трассировки.
	 * @return [EN] TRACE_MODEL_HANDLE (the slot index; also returned with empty geometry for an invalid or empty trace model); [RU] TRACE_MODEL_HANDLE (индекс слота; возвращается и при пустой геометрии для недопустимой или пустой модели трассировки).
	 */
	cmHandle_t		SetupTrmModel( const idTraceModel &trm, const idMaterial *material );
	// create trace model from a collision model, returns true if succesfull
	// [RU] создать модель трассировки из коллизионной модели; возвращает true при успехе
	/**
	 * [EN] Loads the named model and converts its collision geometry into a trace model.
	 * [RU] Загружает указанную модель и преобразует её геометрию столкновений в модель трассировки.
	 * @param modelName [EN] name of the model to convert; [RU] имя преобразуемой модели.
	 * @param trm [EN] output trace model receiving the converted geometry; [RU] выходная модель трассировки для преобразованной геометрии.
	 * @return [EN] true on success; [RU] true при успехе.
	 */
	bool			TrmFromModel( const char *modelName, idTraceModel &trm );

	// name of the model
	// [RU] имя модели
	/**
	 * [EN] Returns the name string of a loaded collision model.
	 * [RU] Возвращает строку имени загруженной коллизионной модели.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @return [EN] model name, or NULL for an invalid handle; [RU] имя модели или NULL при недопустимом дескрипторе.
	 */
	const char *	GetModelName( cmHandle_t model ) const;
	// bounds of the model
	// [RU] габариты модели
	/**
	 * [EN] Retrieves the model's bounding box.
	 * [RU] Получает ограничивающий бокс модели.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param bounds [EN] output bounds of the model; [RU] выходные габариты модели.
	 * @return [EN] true if the handle is valid; [RU] true, если дескриптор корректен.
	 */
	bool			GetModelBounds( cmHandle_t model, idBounds &bounds ) const;
	// all contents flags of brushes and polygons ored together
	// [RU] все флаги содержимого брашей и полигонов, объединённые побитовым ИЛИ
	/**
	 * [EN] Returns the combined contents flags of the model.
	 * [RU] Возвращает объединённые флаги содержимого модели.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param contents [EN] output bit mask of all contents flags; [RU] выходная битовая маска всех флагов содержимого.
	 * @return [EN] true if the handle is valid; [RU] true, если дескриптор корректен.
	 */
	bool			GetModelContents( cmHandle_t model, int &contents ) const;
	// get the vertex of a model
	// [RU] получить вершину модели
	/**
	 * [EN] Retrieves one model vertex position by index.
	 * [RU] Получает позицию одной вершины модели по индексу.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param vertexNum [EN] zero-based vertex index; [RU] индекс вершины, начиная с нуля.
	 * @param vertex [EN] output vertex position; [RU] выходная позиция вершины.
	 * @return [EN] true if handle and index are valid; [RU] true, если дескриптор и индекс корректны.
	 */
	bool			GetModelVertex( cmHandle_t model, int vertexNum, idVec3 &vertex ) const;
	// get the edge of a model
	// [RU] получить ребро модели
	/**
	 * [EN] Retrieves the endpoints of one model edge by index.
	 * [RU] Получает конечные точки одного ребра модели по индексу.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param edgeNum [EN] zero-based edge index; [RU] индекс ребра, начиная с нуля.
	 * @param start [EN] output start vertex of the edge; [RU] выходная начальная вершина ребра.
	 * @param end [EN] output end vertex of the edge; [RU] выходная конечная вершина ребра.
	 * @return [EN] true if handle and index are valid; [RU] true, если дескриптор и индекс корректны.
	 */
	bool			GetModelEdge( cmHandle_t model, int edgeNum, idVec3 &start, idVec3 &end ) const;
	// get the polygon of a model
	// [RU] получить полигон модели
	/**
	 * [EN] Retrieves one polygon of the model as a winding of its vertices.
	 * [RU] Получает один полигон модели в виде контура из его вершин.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param polygonNum [EN] zero-based polygon index; [RU] индекс полигона, начиная с нуля.
	 * @param winding [EN] output winding filled with the polygon vertices; [RU] выходной контур, заполняемый вершинами полигона.
	 * @return [EN] true if handle and index are valid; [RU] true, если дескриптор и индекс корректны.
	 */
	bool			GetModelPolygon( cmHandle_t model, int polygonNum, idFixedWinding &winding ) const;

	// translates a trm and reports the first collision if any
	// [RU] перемещает модель трассировки и сообщает о первом столкновении, если оно есть
	/**
	 * [EN] Performs translational collision detection for a trace model or point and stores the earliest hit in results.
	 * [RU] Выполняет обнаружение столкновений при поступательном перемещении модели трассировки или точки и сохраняет самое раннее попадание в results.
	 * @param results [EN] output trace result; [RU] выходной результат трассировки.
	 * @param start [EN] movement start in world space; [RU] начало перемещения в мировых координатах.
	 * @param end [EN] movement end in world space; [RU] конец перемещения в мировых координатах.
	 * @param trm [EN] trace model, or NULL for a point trace; [RU] модель трассировки или NULL для трассировки точки.
	 * @param trmAxis [EN] trace model orientation; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] contents mask of collidable surfaces; [RU] маска содержимого сталкивающихся поверхностей.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param modelOrigin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param modelAxis [EN] world-space model orientation; [RU] ориентация модели в мировых координатах.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			Translation( trace_t *results, const idVec3 &start, const idVec3 &end,
								const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis );
	// rotates a trm and reports the first collision if any
	// [RU] вращает модель трассировки и сообщает о первом столкновении, если оно есть
	/**
	 * [EN] Performs rotational collision detection for a trace model or point and stores the earliest hit in results.
	 * [RU] Выполняет обнаружение столкновений при вращении модели трассировки или точки и сохраняет самое раннее попадание в results.
	 * @param results [EN] output trace result; [RU] выходной результат трассировки.
	 * @param start [EN] initial trace model position in world space; [RU] начальная позиция модели трассировки в мировых координатах.
	 * @param rotation [EN] rotation to apply; [RU] применяемое вращение.
	 * @param trm [EN] trace model, or NULL to rotate a point; [RU] модель трассировки или NULL для вращения точки.
	 * @param trmAxis [EN] trace model orientation; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] contents mask of collidable surfaces; [RU] маска содержимого сталкивающихся поверхностей.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param modelOrigin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param modelAxis [EN] world-space model orientation; [RU] ориентация модели в мировых координатах.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			Rotation( trace_t *results, const idVec3 &start, const idRotation &rotation,
								const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis );
	// returns the contents the trm is stuck in or 0 if the trm is in free space
	// [RU] возвращает содержимое, в котором застряла модель трассировки, или 0, если она в свободном пространстве
	/**
	 * [EN] Performs a position test and returns the contents overlapped by the trace model at start.
	 * [RU] Выполняет проверку положения и возвращает содержимое, с которым пересекается модель трассировки в start.
	 * @param start [EN] trace model position in world space; [RU] позиция модели трассировки в мировых координатах.
	 * @param trm [EN] trace model, or NULL for a point test; [RU] модель трассировки или NULL для проверки точки.
	 * @param trmAxis [EN] trace model orientation; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] contents flags to test for; [RU] проверяемые флаги содержимого.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param modelOrigin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param modelAxis [EN] world-space model orientation; [RU] ориентация модели в мировых координатах.
	 * @return [EN] touched contents flags, or 0 in free space; [RU] флаги содержимого, которого касается модель, или 0 в свободном пространстве.
	 */
	int				Contents( const idVec3 &start,
								const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis );
	// stores all contact points of the trm with the model, returns the number of contacts
	// [RU] сохраняет все точки контакта модели трассировки с моделью и возвращает их количество
	/**
	 * [EN] Collects all contacts along a translation and returns how many were stored.
	 * [RU] Собирает все контакты вдоль поступательного перемещения и возвращает число сохранённых.
	 * @param contacts [EN] output contact array; [RU] выходной массив контактов.
	 * @param maxContacts [EN] maximum number of contacts to write; [RU] максимальное число записываемых контактов.
	 * @param start [EN] start position in world space; [RU] начальная позиция в мировых координатах.
	 * @param dir [EN] idVec6 motion vector (translation direction in SubVec3(0), reserved rotation part in SubVec3(1)); [RU] вектор движения idVec6 (направление в SubVec3(0), зарезервированная вращательная часть в SubVec3(1)).
	 * @param depth [EN] translation distance along dir.SubVec3(0); [RU] дистанция перемещения вдоль dir.SubVec3(0).
	 * @param trm [EN] trace model, or NULL for a point; [RU] модель трассировки или NULL для точки.
	 * @param trmAxis [EN] trace model orientation; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] contents mask of collidable surfaces; [RU] маска содержимого сталкивающихся поверхностей.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param modelOrigin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param modelAxis [EN] world-space model orientation; [RU] ориентация модели в мировых координатах.
	 * @return [EN] number of contacts stored; [RU] количество сохранённых контактов.
	 */
	int				Contacts( contactInfo_t *contacts, const int maxContacts, const idVec3 &start, const idVec6 &dir, const float depth,
								const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis );
	// test collision detection
	// [RU] тестирование обнаружения столкновений
	/**
	 * [EN] Runs the built-in collision benchmark/self-test (see cm_test* cvars in CollisionModel_debug.cpp).
	 * [RU] Запускает встроенный бенчмарк/самотест столкновений (см. cvar-ы cm_test* в CollisionModel_debug.cpp).
	 * @param origin [EN] current origin used as benchmark start in walk mode; [RU] текущее начало, используемое как старт бенчмарка в режиме walk.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			DebugOutput( const idVec3 &origin );
	// draw a model
	// [RU] нарисовать модель
	/**
	 * [EN] Debug-renders a collision model around a view position.
	 * [RU] Отладочно отрисовывает коллизионную модель вокруг позиции обзора.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param origin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param axis [EN] world-space model orientation; [RU] ориентация модели в мировых координатах.
	 * @param viewOrigin [EN] world-space view origin; [RU] начало обзора в мировых координатах.
	 * @param radius [EN] drawing radius around the view origin (0 disables culling); [RU] радиус отрисовки вокруг точки обзора (0 отключает отсечение).
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			DrawModel( cmHandle_t model, const idVec3 &origin, const idMat3 &axis,
											const idVec3 &viewOrigin, const float radius );
	// print model information, use -1 handle for accumulated model info
	// [RU] вывести информацию о модели; дескриптор -1 — суммарная информация по моделям
	/**
	 * [EN] Prints information for one collision model or accumulated statistics for handle -1.
	 * [RU] Выводит информацию по одной коллизионной модели или суммарную статистику при дескрипторе -1.
	 * @param model [EN] model handle, or -1 for accumulated info; [RU] дескриптор модели или -1 для суммарной информации.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ModelInfo( cmHandle_t model );
	// list all loaded models
	// [RU] вывести список всех загруженных моделей
	/**
	 * [EN] Prints all loaded collision models.
	 * [RU] Выводит все загруженные коллизионные модели.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ListModels( void );
	// write a collision model file for the map entity
	// [RU] записать файл коллизионной модели для сущности карты
	/**
	 * [EN] Builds a collision model for one map entity and writes it to disk as a .cm file.
	 * [RU] Строит коллизионную модель для одной сущности карты и записывает её на диск в файл .cm.
	 * @param mapEnt [EN] map entity providing brushes/patches; [RU] сущность карты, задающая браши/патчи.
	 * @param filename [EN] output file name; [RU] имя выходного файла.
	 * @param testTraceModel [EN] if true, also convert the written model to a trace model as a consistency test; [RU] если true, дополнительно преобразовать записанную модель в модель трассировки для проверки.
	 * @return [EN] true if the file was written; [RU] true, если файл записан.
	 */
	bool			WriteCollisionModelForMapEntity( const idMapEntity *mapEnt, const char *filename, const bool testTraceModel = true );

private:			// CollisionMap_translate.cpp
					// [RU] файл CollisionModel_translate.cpp: обнаружение столкновений при поступательном перемещении
	/**
	 * [EN] Solves the Pluecker intersection for the fraction of translation at which two lines/edges cross.
	 * [RU] Решает плюккерово уравнение пересечения для доли перемещения, при которой две прямые/ребра пересекаются.
	 * @param cross [EN] cross product vector between edge direction and movement direction used as the denominator; [RU] векторное произведение направления ребра и направления перемещения, используемое как знаменатель.
	 * @param l1 [EN] Pluecker coordinates of the moving line; [RU] плюккеровы координаты движущейся прямой.
	 * @param l2 [EN] Pluecker coordinates of the line/edge being collided with; [RU] плюккеровы координаты прямой/ребра, с которым проверяется столкновение.
	 * @param fraction [EN] output fraction of the translation where the lines intersect (1.0 if parallel/never); [RU] выходная доля перемещения, где прямые пересекаются (1.0 при параллельности/отсутствии пересечения).
	 * @return [EN] true if the lines are not parallel and a collision fraction was computed, false otherwise; [RU] true, если прямые не параллельны и доля столкновения вычислена, иначе false.
	 */
	int				TranslateEdgeThroughEdge( idVec3 &cross, idPluecker &l1, idPluecker &l2, float *fraction );
	/**
	 * [EN] Tests a moving trace-model edge against all edges of one polygon during a translation.
	 * [RU] Проверяет движущееся ребро модели трассировки против всех рёбер одного полигона при поступательном перемещении.
	 * @param tw [EN] collision work structure with current trace state; [RU] рабочая структура с текущим состоянием трассировки.
	 * @param poly [EN] polygon being tested; [RU] проверяемый полигон.
	 * @param trmEdge [EN] trace-model edge being moved; [RU] перемещаемое ребро модели трассировки.
	 * @return [EN] nothing (updates tw->trace on a hit); [RU] ничего (обновляет tw->trace при попадании).
	 */
	void			TranslateTrmEdgeThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmEdge_t *trmEdge );
	/**
	 * [EN] Tests a moving trace-model vertex passing through a polygon.
	 * [RU] Проверяет прохождение движущейся вершины модели трассировки через полигон.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param poly [EN] polygon being tested; [RU] проверяемый полигон.
	 * @param v [EN] trace-model vertex being moved; [RU] перемещаемая вершина модели трассировки.
	 * @param bitNum [EN] vertex index/bit used for sidedness caching; [RU] индекс/бит вершины для кэширования сторон.
	 * @return [EN] nothing (updates tw->trace on a hit); [RU] ничего (обновляет tw->trace при попадании).
	 */
	void			TranslateTrmVertexThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmVertex_t *v, int bitNum );
	/**
	 * [EN] Optimized translation test of a single point (point trace) through a polygon.
	 * [RU] Оптимизированная проверка прохождения одной точки (точечная трассировка) через полигон.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param poly [EN] polygon being tested; [RU] проверяемый полигон.
	 * @param v [EN] single trace-model vertex representing the point; [RU] единственная вершина модели трассировки, представляющая точку.
	 * @return [EN] nothing (updates tw->trace on a hit); [RU] ничего (обновляет tw->trace при попадании).
	 */
	void			TranslatePointThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmVertex_t *v );
	/**
	 * [EN] Tests a model vertex moving along a segment through a trace-model polygon.
	 * [RU] Проверяет вершину модели, движущуюся по отрезку, через полигон модели трассировки.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param trmpoly [EN] trace-model polygon being passed through; [RU] полигон модели трассировки, через который проходит вершина.
	 * @param poly [EN] model polygon owning the vertex (used for contact data); [RU] полигон модели, которому принадлежит вершина (для данных контакта).
	 * @param v [EN] moving model vertex; [RU] движущаяся вершина модели.
	 * @param endp [EN] end position of the model vertex for the translation; [RU] конечная позиция вершины модели при перемещении.
	 * @param pl [EN] Pluecker coordinates of the vertex's movement line; [RU] плюккеровы координаты линии перемещения вершины.
	 * @return [EN] nothing (updates tw->trace on a hit); [RU] ничего (обновляет tw->trace при попадании).
	 */
	void			TranslateVertexThroughTrmPolygon( cm_traceWork_t *tw, cm_trmPolygon_t *trmpoly, cm_polygon_t *poly, cm_vertex_t *v, idVec3 &endp, idPluecker &pl );
	/**
	 * [EN] Tests the whole translating trace model against one polygon (vertices, edges, and model vertices through TRM polygons).
	 * [RU] Проверяет всю поступательно движущуюся модель трассировки против одного полигона (вершины, рёбра и вершины модели через полигоны модели трассировки).
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param p [EN] polygon to test against; [RU] проверяемый полигон.
	 * @return [EN] true if the trace is completely blocked at fraction 0 (or a convex quick-exit was triggered), false otherwise; [RU] true, если трассировка полностью заблокирована при доле 0 (или сработал быстрый выход для выпуклой модели), иначе false.
	 */
	bool			TranslateTrmThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *p );
	/**
	 * [EN] Sets up the two translation "heart planes" through tw->start whose normals are perpendicular to the normalized trace direction.
	 * [RU] Строит две «сердечные плоскости» перемещения через tw->start, нормали которых перпендикулярны нормализованному направлению трассировки.
	 * @param tw [EN] collision work structure with start and dir already set; [RU] рабочая структура с уже заданными start и dir.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			SetupTranslationHeartPlanes( cm_traceWork_t *tw );
	/**
	 * [EN] Copies the trace model's vertices, edges, polygons and convexity flag into the work structure, clearing "used" flags.
	 * [RU] Копирует вершины, рёбра, полигоны и признак выпуклости модели трассировки в рабочую структуру, сбрасывая флаги used.
	 * @param tw [EN] destination collision work structure; [RU] целевая рабочая структура столкновений.
	 * @param trm [EN] source trace model geometry; [RU] исходная геометрия модели трассировки.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			SetupTrm( cm_traceWork_t *tw, const idTraceModel *trm );

private:			// CollisionMap_rotate.cpp
					// [RU] файл CollisionModel_rotate.cpp: обнаружение столкновений при вращении
	/**
	 * [EN] Verifies whether two edges collide within their bounds during rotation and computes the collision point and normal.
	 * [RU] Проверяет, сталкиваются ли два ребра в пределах своих границ при вращении, и вычисляет точку и нормаль столкновения.
	 * @param tw [EN] collision work structure (origin, axis, angle); [RU] рабочая структура (центр, ось, угол).
	 * @param va [EN] start point of the rotating edge at the tested angle; [RU] начальная точка вращающегося ребра при проверяемом угле.
	 * @param vb [EN] end point of the rotating edge at the tested angle; [RU] конечная точка вращающегося ребра при проверяемом угле.
	 * @param vc [EN] start point of the static edge; [RU] начальная точка неподвижного ребра.
	 * @param vd [EN] end point of the static edge; [RU] конечная точка неподвижного ребра.
	 * @param tanHalfAngle [EN] tangent of half the rotation angle being tested (0 means unrotated); [RU] тангенс половины проверяемого угла вращения (0 — без поворота).
	 * @param collisionPoint [EN] output collision point on the static edge; [RU] выходная точка столкновения на неподвижном ребре.
	 * @param collisionNormal [EN] output normal of the collision plane; [RU] выходная нормаль плоскости столкновения.
	 * @return [EN] true if the collision lies within both edge bounds, false otherwise; [RU] true, если столкновение лежит в пределах обоих рёбер, иначе false.
	 */
	int				CollisionBetweenEdgeBounds( cm_traceWork_t *tw, const idVec3 &va, const idVec3 &vb,
											const idVec3 &vc, const idVec3 &vd, float tanHalfAngle,
											idVec3 &collisionPoint, idVec3 &collisionNormal );
	/**
	 * [EN] Calculates the tangent of half the rotation angle at which the rotating line pl1 hits edge vc-vd.
	 * [RU] Вычисляет тангенс половины угла вращения, при котором вращающаяся прямая pl1 сталкивается с ребром vc-vd.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param pl1 [EN] Pluecker coordinates of the rotating line; [RU] плюккеровы координаты вращающейся прямой.
	 * @param vc [EN] start point of the target edge; [RU] начальная точка целевого ребра.
	 * @param vd [EN] end point of the target edge; [RU] конечная точка целевого ребра.
	 * @param minTan [EN] minimum tangent value to consider; [RU] минимальное учитываемое значение тангенса.
	 * @param tanHalfAngle [EN] in/out tangent of half angle: initialized to tw->maxTan and lowered on a valid solution; [RU] входной/выходной тангенс половины угла: инициализируется tw->maxTan и уменьшается при корректном решении.
	 * @return [EN] false if no real solution exists, true otherwise; [RU] false, если действительного решения нет, иначе true.
	 */
	int				RotateEdgeThroughEdge( cm_traceWork_t *tw, const idPluecker &pl1,
											const idVec3 &vc, const idVec3 &vd,
											const float minTan, float &tanHalfAngle );
	/**
	 * [EN] Computes the initial motion direction of two edges and, when they move apart, the tangent of half the rotation angle at which they are furthest apart.
	 * [RU] Вычисляет начальное направление движения двух рёбер и, если они расходятся, тангенс половины угла вращения, при котором они максимально удалены друг от друга.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param pl1 [EN] Pluecker coordinates of the moving/rotating line; [RU] плюккеровы координаты движущейся/вращающейся прямой.
	 * @param vc [EN] start point of the other edge; [RU] начальная точка другого ребра.
	 * @param vd [EN] end point of the other edge; [RU] конечная точка другого ребра.
	 * @param tanHalfAngle [EN] output tangent of half angle at the furthest/turning point; [RU] выходной тангенс половины угла в точке максимума/поворота.
	 * @param dir [EN] output initial direction of motion (negative means moving towards each other); [RU] выходное начальное направление движения (отрицательное — сближение).
	 * @return [EN] true if direction/tangent was determined, false if no valid solution exists; [RU] true, если направление/тангенс определены, false при отсутствии корректного решения.
	 */
	int				EdgeFurthestFromEdge( cm_traceWork_t *tw, const idPluecker &pl1,
											const idVec3 &vc, const idVec3 &vd,
											float &tanHalfAngle, float &dir );
	/**
	 * [EN] Tests a rotating trace-model edge against one polygon and records the earliest collision in tw.
	 * [RU] Проверяет вращающееся ребро модели трассировки против одного полигона и сохраняет самое раннее столкновение в tw.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param poly [EN] polygon to test against; [RU] проверяемый полигон.
	 * @param trmEdge [EN] rotating trace-model edge; [RU] вращающееся ребро модели трассировки.
	 * @return [EN] nothing (updates tw->maxTan and tw->trace on a hit); [RU] ничего (обновляет tw->maxTan и tw->trace при попадании).
	 */
	void			RotateTrmEdgeThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmEdge_t *trmEdge );
	/**
	 * [EN] Calculates the tangent of half the rotation angle at which a rotating point collides with a plane.
	 * [RU] Вычисляет тангенс половины угла вращения, при котором вращающаяся точка сталкивается с плоскостью.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param point [EN] point being rotated; [RU] вращающаяся точка.
	 * @param plane [EN] target plane; [RU] целевая плоскость.
	 * @param angle [EN] total signed rotation angle; [RU] полный знаковый угол вращения.
	 * @param minTan [EN] minimum tangent to consider; [RU] минимальный учитываемый тангенс.
	 * @param tanHalfAngle [EN] in/out tangent of half angle; [RU] входной/выходной тангенс половины угла.
	 * @return [EN] true if a valid tangent was found (or no update needed), false if no solution exists; [RU] true, если корректный тангенс найден, false при отсутствии решения.
	 */
	int				RotatePointThroughPlane( const cm_traceWork_t *tw, const idVec3 &point, const idPlane &plane,
											const float angle, const float minTan, float &tanHalfAngle );
	/**
	 * [EN] Calculates the initial motion direction of a rotating point relative to a plane and the tangent of half angle where the point is furthest from the plane.
	 * [RU] Вычисляет начальное направление движения вращающейся точки относительно плоскости и тангенс половины угла, при котором точка максимально удалена от плоскости.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param point [EN] point being rotated; [RU] вращающаяся точка.
	 * @param plane [EN] reference plane; [RU] опорная плоскость.
	 * @param angle [EN] total signed rotation angle; [RU] полный знаковый угол вращения.
	 * @param tanHalfAngle [EN] output tangent of half angle at the furthest point; [RU] выходной тангенс половины угла в точке максимума.
	 * @param dir [EN] output initial direction of motion (negative means moving towards the plane); [RU] выходное начальное направление движения (отрицательное — движение к плоскости).
	 * @return [EN] true if direction/tangent was determined, false if no valid solution exists; [RU] true, если направление/тангенс определены, false при отсутствии корректного решения.
	 */
	int				PointFurthestFromPlane( const cm_traceWork_t *tw, const idVec3 &point, const idPlane &plane,
											const float angle, float &tanHalfAngle, float &dir );
	/**
	 * [EN] Tests a rotating point against an epsilon-expanded plane and computes the first collision angle, point and end direction.
	 * [RU] Проверяет вращающуюся точку против плоскости, расширенной на эпсилон, и вычисляет первый угол столкновения, точку и конечное направление.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param point [EN] point at the start of rotation; [RU] точка в начале вращения.
	 * @param endPoint [EN] point at the end of rotation; [RU] точка в конце вращения.
	 * @param plane [EN] polygon/model plane; [RU] плоскость полигона/модели.
	 * @param angle [EN] total signed rotation angle; [RU] полный знаковый угол вращения.
	 * @param origin [EN] rotation origin projected for the point; [RU] центр вращения, спроецированный для точки.
	 * @param tanHalfAngle [EN] output tangent of half the collision angle; [RU] выходной тангенс половины угла столкновения.
	 * @param collisionPoint [EN] output point at collision; [RU] выходная точка столкновения.
	 * @param endDir [EN] output direction of motion at the end position; [RU] выходное направление движения в конечной позиции.
	 * @return [EN] true if a collision was found, false otherwise; [RU] true, если столкновение найдено, иначе false.
	 */
	int				RotatePointThroughEpsilonPlane( const cm_traceWork_t *tw, const idVec3 &point, const idVec3 &endPoint,
											const idPlane &plane, const float angle, const idVec3 &origin,
											float &tanHalfAngle, idVec3 &collisionPoint, idVec3 &endDir );
	/**
	 * [EN] Tests a rotating trace-model vertex against polygon edges/plane.
	 * [RU] Проверяет вращающуюся вершину модели трассировки против рёбер/плоскости полигона.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param poly [EN] polygon being tested; [RU] проверяемый полигон.
	 * @param v [EN] rotating trace-model vertex; [RU] вращающаяся вершина модели трассировки.
	 * @param vertexNum [EN] index of the vertex in tw->vertices; [RU] индекс вершины в tw->vertices.
	 * @return [EN] nothing (updates tw->maxTan/tw->trace on a hit); [RU] ничего (обновляет tw->maxTan/tw->trace при попадании).
	 */
	void			RotateTrmVertexThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmVertex_t *v, int vertexNum);
	/**
	 * [EN] Tests a rotating model vertex against a polygon of the trace model.
	 * [RU] Проверяет вращающуюся вершину модели против полигона модели трассировки.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param trmpoly [EN] trace-model polygon being tested; [RU] проверяемый полигон модели трассировки.
	 * @param poly [EN] model polygon owning the vertex (contact source); [RU] полигон модели, которому принадлежит вершина (источник контакта).
	 * @param v [EN] rotating model vertex; [RU] вращающаяся вершина модели.
	 * @param rotationOrigin [EN] rotation origin projected into the vertex's rotation plane; [RU] центр вращения, спроецированный в плоскость вращения вершины.
	 * @return [EN] nothing (updates tw->maxTan/tw->trace on a hit); [RU] ничего (обновляет tw->maxTan/tw->trace при попадании).
	 */
	void			RotateVertexThroughTrmPolygon( cm_traceWork_t *tw, cm_trmPolygon_t *trmpoly, cm_polygon_t *poly,
											cm_vertex_t *v, idVec3 &rotationOrigin );
	/**
	 * [EN] Tests the whole rotating trace model against one polygon (vertices, edges, and model vertices against TRM polygons).
	 * [RU] Проверяет всю вращающуюся модель трассировки против одного полигона (вершины, рёбра и вершины модели против полигонов модели трассировки).
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param p [EN] polygon to test against; [RU] проверяемый полигон.
	 * @return [EN] true if the maximum tangent became zero (collision at the initial angle / early stop), false otherwise; [RU] true, если максимальный тангенс стал нулевым (столкновение при начальном угле / ранний останов), иначе false.
	 */
	bool			RotateTrmThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *p );
	/**
	 * [EN] Computes an axis-aligned bounding box enclosing a point moving from start to end under rotation around axis through origin (for rotations < 180 degrees).
	 * [RU] Вычисляет выровненный по осям бокс, охватывающий точку, движущуюся из start в end при вращении вокруг оси через origin (для углов < 180 градусов).
	 * @param origin [EN] rotation origin; [RU] центр вращения.
	 * @param axis [EN] normalized rotation axis; [RU] нормализованная ось вращения.
	 * @param start [EN] point position at the start angle; [RU] позиция точки в начальном угле.
	 * @param end [EN] point position at the end angle; [RU] позиция точки в конечном угле.
	 * @param bounds [EN] output bounding box, expanded by CM_BOX_EPSILON; [RU] выходной ограничивающий бокс, расширенный на CM_BOX_EPSILON.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			BoundsForRotation( const idVec3 &origin, const idVec3 &axis, const idVec3 &start, const idVec3 &end, idBounds &bounds );
	/**
	 * [EN] Exact rotational collision detection for rotations with magnitude not exceeding 180 degrees (or split into <180-degree steps by the caller), filling results.
	 * [RU] Точное обнаружение столкновений при вращении на угол не более 180 градусов (или разбитый вызывающим кодом на шаги <180), с заполнением results.
	 * @param results [EN] output trace result; [RU] выходной результат трассировки.
	 * @param rorg [EN] rotation origin in world space; [RU] центр вращения в мировых координатах.
	 * @param axis [EN] normalized rotation axis in world space; [RU] нормализованная ось вращения в мировых координатах.
	 * @param startAngle [EN] starting angle of this rotation segment; [RU] начальный угол этого сегмента вращения.
	 * @param endAngle [EN] ending angle of this rotation segment; [RU] конечный угол этого сегмента вращения.
	 * @param start [EN] trace model position at the start; [RU] позиция модели трассировки в начале.
	 * @param trm [EN] trace model, or NULL for a point; [RU] модель трассировки или NULL для точки.
	 * @param trmAxis [EN] trace model orientation; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] contents mask of collidable surfaces; [RU] маска содержимого сталкивающихся поверхностей.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param origin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param modelAxis [EN] world-space model orientation; [RU] ориентация модели в мировых координатах.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			Rotation180( trace_t *results, const idVec3 &rorg, const idVec3 &axis,
									const float startAngle, const float endAngle, const idVec3 &start,
									const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
									cmHandle_t model, const idVec3 &origin, const idMat3 &modelAxis );

private:			// CollisionMap_contents.cpp
					// [RU] файл CollisionModel_contents.cpp: проверка содержимого (position tests)
	/**
	 * [EN] Returns true if any active trace-model vertex lies inside brush b, recording a contact in tw on a hit.
	 * [RU] Возвращает true, если какая-либо активная вершина модели трассировки находится внутри браша b, записывая контакт в tw при попадании.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param b [EN] brush to test against; [RU] проверяемый браш.
	 * @return [EN] true if a vertex is inside the brush; [RU] true, если вершина находится внутри браша.
	 */
	bool			TestTrmVertsInBrush( cm_traceWork_t *tw, cm_brush_t *b );
	/**
	 * [EN] Returns true if the trace model intersects/is inside polygon p at its current position.
	 * [RU] Возвращает true, если модель трассировки пересекает полигон p / находится в нём в текущей позиции.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param p [EN] polygon to test; [RU] проверяемый полигон.
	 * @return [EN] true if the trace model intersects the polygon; [RU] true, если модель трассировки пересекает полигон.
	 */
	bool			TestTrmInPolygon( cm_traceWork_t *tw, cm_polygon_t *p );
	/**
	 * [EN] Finds the leaf node of model's BSP tree that contains point p.
	 * [RU] Находит листовой узел BSP-дерева модели, содержащий точку p.
	 * @param p [EN] point in model space; [RU] точка в пространстве модели.
	 * @param model [EN] collision model whose tree is searched; [RU] коллизионная модель, чьё дерево ищется.
	 * @return [EN] leaf node containing the point; [RU] листовой узел, содержащий точку.
	 */
	cm_node_t *		PointNode( const idVec3 &p, cm_model_t *model );
	/**
	 * [EN] Returns the contents flags at point p (0 if the point is in free space).
	 * [RU] Возвращает флаги содержимого в точке p (0, если точка в свободном пространстве).
	 * @param p [EN] point in model space; [RU] точка в пространстве модели.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @return [EN] contents flags of the brush containing p, or 0; [RU] флаги содержимого браша, содержащего p, или 0.
	 */
	int				PointContents( const idVec3 p, cmHandle_t model );
	/**
	 * [EN] Transforms a world-space point into model space and returns its contents.
	 * [RU] Преобразует мировую точку в пространство модели и возвращает её содержимое.
	 * @param p [EN] point in world space; [RU] точка в мировых координатах.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param origin [EN] model origin in world space; [RU] начало модели в мировых координатах.
	 * @param modelAxis [EN] model orientation in world space; [RU] ориентация модели в мировых координатах.
	 * @return [EN] contents flags at the point, or 0 in free space; [RU] флаги содержимого в точке или 0 в свободном пространстве.
	 */
	int				TransformedPointContents( const idVec3 &p, cmHandle_t model, const idVec3 &origin, const idMat3 &modelAxis );
	/**
	 * [EN] Implements position-test collision detection for a trace model, returning the contents it is stuck in and filling results.
	 * [RU] Реализует проверку положения для модели трассировки, возвращая содержимое, в котором она находится, и заполняя results.
	 * @param results [EN] output trace result (fraction 0 when contents are found); [RU] выходной результат трассировки (fraction 0 при обнаруженном содержимом).
	 * @param start [EN] position of the trace model in world space; [RU] позиция модели трассировки в мировых координатах.
	 * @param trm [EN] trace model, or NULL for a point; [RU] модель трассировки или NULL для точки.
	 * @param trmAxis [EN] trace model orientation; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] contents mask to test for; [RU] проверяемая маска содержимого.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param modelOrigin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param modelAxis [EN] world-space model orientation; [RU] ориентация модели в мировых координатах.
	 * @return [EN] contents found at the trace model position, or 0; [RU] найденное содержимое в позиции модели трассировки или 0.
	 */
	int				ContentsTrm( trace_t *results, const idVec3 &start,
									const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
									cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis );

private:			// CollisionMap_trace.cpp
					// [RU] файл CollisionModel_trace.cpp: обход пространственного разбиения
	/**
	 * [EN] Dispatches the appropriate test (position/rotation/translation) for all geometry stored in one node.
	 * [RU] Запускает нужную проверку (положение/вращение/перемещение) для всей геометрии, хранящейся в одном узле.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param node [EN] BSP node to test; [RU] проверяемый узел BSP.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			TraceTrmThroughNode( cm_traceWork_t *tw, cm_node_t *node );
	/**
	 * [EN] Recursively traces a segment through the axial BSP tree, visiting near and far children in order.
	 * [RU] Рекурсивно трассирует отрезок через осевое BSP-дерево, посещая ближний и дальний дочерние узлы по порядку.
	 * @param tw [EN] collision work structure; [RU] рабочая структура столкновений.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @param p1f [EN] fraction of the full trace at p1; [RU] доля полной трассировки в p1.
	 * @param p2f [EN] fraction of the full trace at p2; [RU] доля полной трассировки в p2.
	 * @param p1 [EN] segment start in model space; [RU] начало отрезка в пространстве модели.
	 * @param p2 [EN] segment end in model space; [RU] конец отрезка в пространстве модели.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			TraceThroughAxialBSPTree_r( cm_traceWork_t *tw, cm_node_t *node, float p1f, float p2f, idVec3 &p1, idVec3 &p2);
	/**
	 * [EN] Traces the prepared work structure through the whole model (directly for translations, or as approximated chord steps for rotations).
	 * [RU] Трассирует подготовленную рабочую структуру через всю модель (напрямую для перемещений или аппроксимирующими хордовыми шагами для вращений).
	 * @param tw [EN] fully prepared collision work structure; [RU] полностью подготовленная рабочая структура столкновений.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			TraceThroughModel( cm_traceWork_t *tw );
	/**
	 * [EN] Recursive procedural-BSP trace helper declared for compatibility with the render-world equivalent; no definition exists in the collision-model sources, so it is currently unused.
	 * [RU] Рекурсивный вспомогательный метод трассировки по процедурному BSP, объявленный по аналогии с RenderWorld; определения в исходниках коллизионных моделей нет, поэтому метод не используется.
	 * @param results [EN] trace result to update; [RU] обновляемый результат трассировки.
	 * @param parentNodeNum [EN] parent proc-node index; [RU] индекс родительского узла .proc.
	 * @param nodeNum [EN] current proc-node index; [RU] индекс текущего узла .proc.
	 * @param p1f [EN] fraction of the trace at p1; [RU] доля трассировки в p1.
	 * @param p2f [EN] fraction of the trace at p2; [RU] доля трассировки в p2.
	 * @param p1 [EN] segment start; [RU] начало отрезка.
	 * @param p2 [EN] segment end; [RU] конец отрезка.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			RecurseProcBSP_r( trace_t *results, int parentNodeNum, int nodeNum, float p1f, float p2f, const idVec3 &p1, const idVec3 &p2 );

private:			// CollisionMap_load.cpp
					// [RU] файл CollisionModel_load.cpp: загрузка, построение и освобождение моделей
	/**
	 * [EN] Resets all manager fields to their initial empty state without freeing existing model pointers.
	 * [RU] Сбрасывает все поля менеджера в исходное пустое состояние, не освобождая существующие указатели моделей.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			Clear( void );
	/**
	 * [EN] Frees the shared trace-model polygons/brush and the temporary model stored at models[MAX_SUBMODELS].
	 * [RU] Освобождает общие полигоны/браш модели трассировки и временную модель, хранящуюся в models[MAX_SUBMODELS].
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FreeTrmModelStructure( void );
					// model deallocation
					// [RU] освобождение памяти модели
	/**
	 * [EN] Recursively clears references to polygon p in the BSP tree without freeing the references themselves.
	 * [RU] Рекурсивно обнуляет ссылки на полигон p в BSP-дереве, не освобождая сами ссылки.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @param p [EN] polygon whose references are cleared; [RU] полигон, ссылки на который обнуляются.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			RemovePolygonReferences_r( cm_node_t *node, cm_polygon_t *p );
	/**
	 * [EN] Recursively clears references to brush b in the BSP tree without freeing the references.
	 * [RU] Рекурсивно обнуляет ссылки на браш b в BSP-дереве, не освобождая сами ссылки.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @param b [EN] brush whose references are cleared; [RU] браш, ссылки на который обнуляются.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			RemoveBrushReferences_r( cm_node_t *node, cm_brush_t *b );
	/**
	 * [EN] Releases a BSP node back to its node block (nodes are pool-allocated and freed with the block).
	 * [RU] Возвращает узел BSP в его блок (узлы выделяются пулом и освобождаются вместе с блоком).
	 * @param node [EN] node to release; [RU] освобождаемый узел.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FreeNode( cm_node_t *node );
	/**
	 * [EN] Releases a single polygon reference structure.
	 * [RU] Освобождает одну структуру-ссылку на полигон.
	 * @param pref [EN] polygon reference to free; [RU] освобождаемая ссылка на полигон.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FreePolygonReference( cm_polygonRef_t *pref );
	/**
	 * [EN] Releases a single brush reference structure.
	 * [RU] Освобождает одну структуру-ссылку на браш.
	 * @param bref [EN] brush reference to free; [RU] освобождаемая ссылка на браш.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FreeBrushReference( cm_brushRef_t *bref );
	/**
	 * [EN] Frees a polygon's memory and updates model statistics/memory accounting.
	 * [RU] Освобождает память полигона и обновляет статистику/учёт памяти модели.
	 * @param model [EN] model owning the polygon; [RU] модель, которой принадлежит полигон.
	 * @param poly [EN] polygon to free; [RU] освобождаемый полигон.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FreePolygon( cm_model_t *model, cm_polygon_t *poly );
	/**
	 * [EN] Frees a brush's memory and updates model statistics/memory accounting.
	 * [RU] Освобождает память браша и обновляет статистику/учёт памяти модели.
	 * @param model [EN] model owning the brush; [RU] модель, которой принадлежит браш.
	 * @param brush [EN] brush to free; [RU] освобождаемый браш.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FreeBrush( cm_model_t *model, cm_brush_t *brush );
	/**
	 * [EN] Recursively frees all nodes, polygon references and brush references in a BSP subtree.
	 * [RU] Рекурсивно освобождает все узлы, ссылки на полигоны и ссылки на браши в поддереве BSP.
	 * @param model [EN] model owning the tree; [RU] модель, которой принадлежит дерево.
	 * @param headNode [EN] root of the model's BSP tree; [RU] корень BSP-дерева модели.
	 * @param node [EN] current node in the recursion; [RU] текущий узел рекурсии.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FreeTree_r( cm_model_t *model, cm_node_t *headNode, cm_node_t *node );
	/**
	 * [EN] Frees a complete model: tree, geometry arrays, all allocator blocks and the model structure itself.
	 * [RU] Освобождает модель целиком: дерево, массивы геометрии, все блоки аллокаторов и саму структуру модели.
	 * @param model [EN] model to free; [RU] освобождаемая модель.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FreeModel( cm_model_t *model );
					// merging polygons
					// [RU] объединение полигонов
	/**
	 * [EN] Replaces references to polygons p1/p2 in the subtree rooted at node with references to newp, avoiding duplicates in a node.
	 * [RU] Заменяет ссылки на полигоны p1/p2 в поддереве от node ссылками на newp, не допуская дубликатов в одном узле.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @param p1 [EN] first replaced polygon; [RU] первый заменяемый полигон.
	 * @param p2 [EN] second replaced polygon; [RU] второй заменяемый полигон.
	 * @param newp [EN] merged replacement polygon; [RU] новый объединённый полигон.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ReplacePolygons( cm_model_t *model, cm_node_t *node, cm_polygon_t *p1, cm_polygon_t *p2, cm_polygon_t *newp );
	/**
	 * [EN] Attempts to merge two adjacent coplanar polygons into one, returning the new polygon or NULL if they cannot be merged.
	 * [RU] Пытается объединить два смежных компланарных полигона в один; возвращает новый полигон или NULL, если объединение невозможно.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param p1 [EN] first polygon to merge; [RU] первый объединяемый полигон.
	 * @param p2 [EN] second polygon to merge; [RU] второй объединяемый полигон.
	 * @return [EN] pointer to the merged polygon, or NULL if not mergeable; [RU] указатель на объединённый полигон или NULL, если объединение невозможно.
	 */
	cm_polygon_t *	TryMergePolygons( cm_model_t *model, cm_polygon_t *p1, cm_polygon_t *p2 );
	/**
	 * [EN] Tries to merge the given polygon with any polygon already stored in the BSP subtree; returns true if a merge occurred.
	 * [RU] Пытается объединить заданный полигон с любым полигоном, уже находящимся в поддереве BSP; возвращает true, если объединение произошло.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] current BSP node/subtree root; [RU] текущий узел/корень поддерева BSP.
	 * @param polygon [EN] candidate polygon to merge; [RU] полигон-кандидат для объединения.
	 * @return [EN] true if the polygon was merged into an existing one; [RU] true, если полигон был объединён с существующим.
	 */
	bool			MergePolygonWithTreePolygons( cm_model_t *model, cm_node_t *node, cm_polygon_t *polygon );
	/**
	 * [EN] Traverses the BSP tree and tries to merge every polygon with neighbouring polygons.
	 * [RU] Обходит BSP-дерево и пытается объединить каждый полигон с соседними.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			MergeTreePolygons( cm_model_t *model, cm_node_t *node );
					// finding internal edges
					// [RU] поиск внутренних рёбер
	/**
	 * [EN] Tests whether point v lies inside polygon p (in its plane and within its edges).
	 * [RU] Проверяет, лежит ли точка v внутри полигона p (в его плоскости и в пределах его рёбер).
	 * @param model [EN] model owning the polygon; [RU] модель, которой принадлежит полигон.
	 * @param p [EN] polygon to test; [RU] проверяемый полигон.
	 * @param v [EN] vertex position to test; [RU] проверяемая позиция вершины.
	 * @return [EN] true if the point is inside the polygon; [RU] true, если точка внутри полигона.
	 */
	bool			PointInsidePolygon( cm_model_t *model, cm_polygon_t *p, idVec3 &v );
	/**
	 * [EN] Finds edges shared by polygons p1 and p2 and marks them as internal when appropriate.
	 * [RU] Находит рёбра, общие для полигонов p1 и p2, и при необходимости помечает их как внутренние.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param p1 [EN] first polygon; [RU] первый полигон.
	 * @param p2 [EN] second polygon; [RU] второй полигон.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FindInternalEdgesOnPolygon( cm_model_t *model, cm_polygon_t *p1, cm_polygon_t *p2 );
	/**
	 * [EN] Checks one polygon against other polygons in the BSP subtree to find its internal edges.
	 * [RU] Проверяет один полигон против других полигонов в поддереве BSP для поиска его внутренних рёбер.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @param polygon [EN] polygon whose edges are examined; [RU] полигон, чьи рёбра исследуются.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FindInternalPolygonEdges( cm_model_t *model, cm_node_t *node, cm_polygon_t *polygon );
	/**
	 * [EN] Runs internal-edge discovery over all polygons in the BSP subtree.
	 * [RU] Запускает поиск внутренних рёбер для всех полигонов поддерева BSP.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FindInternalEdges( cm_model_t *model, cm_node_t *node );
	/**
	 * [EN] Finds edges of polygon p that are fully contained in other polygons.
	 * [RU] Находит рёбра полигона p, полностью содержащиеся в других полигонах.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param p [EN] polygon whose edges are tested; [RU] полигон, чьи рёбра проверяются.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FindContainedEdges( cm_model_t *model, cm_polygon_t *p );
					// loading of proc BSP tree
					// [RU] загрузка дерева .proc BSP
	/**
	 * [EN] Parses the "nodes" section of a .proc file into the procNodes array.
	 * [RU] Разбирает секцию "nodes" файла .proc в массив procNodes.
	 * @param src [EN] lexer positioned at the .proc nodes data; [RU] лексер, установленный на данные узлов .proc.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ParseProcNodes( idLexer *src );
	/**
	 * [EN] Loads a .proc file by name and parses its BSP nodes for later polygon pruning.
	 * [RU] Загружает файл .proc по имени и разбирает его узлы BSP для последующего отсечения полигонов.
	 * @param name [EN] name of the .proc file/map; [RU] имя файла .proc/карты.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			LoadProcBSP( const char *name );
					// removal of contained polygons
					// [RU] удаление полигонов, скрытых внутри твёрдого тела
	/**
	 * [EN] Recursively tests whether winding w is completely chopped away by the proc-BSP subtree rooted at nodeNum, using normal/origin/radius bounds.
	 * [RU] Рекурсивно проверяет, полностью ли контур w отсекается поддеревом .proc BSP от nodeNum, с использованием нормали/начала/радиуса.
	 * @param nodeNum [EN] index of the current proc node; [RU] индекс текущего узла .proc.
	 * @param w [EN] winding being tested; [RU] проверяемый контур.
	 * @param normal [EN] plane normal of the winding; [RU] нормаль плоскости контура.
	 * @param origin [EN] origin/center used for radius bounds; [RU] начало/центр для оценки по радиусу.
	 * @param radius [EN] radius around origin covering the winding; [RU] радиус вокруг origin, покрывающий контур.
	 * @return [EN] non-zero if the winding is chopped away, 0 otherwise; [RU] ненулевое значение, если контур отсечён, иначе 0.
	 */
	int				R_ChoppedAwayByProcBSP( int nodeNum, idFixedWinding *w, const idVec3 &normal, const idVec3 &origin, const float radius );
	/**
	 * [EN] Tests whether winding w on the given plane/contents is completely chopped away by the loaded proc BSP.
	 * [RU] Проверяет, полностью ли контур w на заданной плоскости/содержимом отсекается загруженным .proc BSP.
	 * @param w [EN] winding to test; [RU] проверяемый контур.
	 * @param plane [EN] plane of the winding; [RU] плоскость контура.
	 * @param contents [EN] contents/side flags for the winding; [RU] флаги содержимого/стороны контура.
	 * @return [EN] non-zero if chopped away, 0 otherwise; [RU] ненулевое значение, если отсечён, иначе 0.
	 */
	int				ChoppedAwayByProcBSP( const idFixedWinding &w, const idPlane &plane, int contents );
	/**
	 * [EN] Clips every winding in the list against brush b, replacing them with the remaining fragments and updating bounds/radius.
	 * [RU] Обрезает каждый контур списка брашем b, заменяя их оставшимися фрагментами и обновляя габариты/радиус.
	 * @param list [EN] list of windings being processed; [RU] список обрабатываемых контуров.
	 * @param b [EN] brush used as the clipping volume; [RU] браш, используемый как объём отсечения.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ChopWindingListWithBrush( cm_windingList_t *list, cm_brush_t *b );
	/**
	 * [EN] Recursively clips the winding list with all brushes stored in the BSP subtree.
	 * [RU] Рекурсивно обрезает список контуров всеми брашами, хранящимися в поддереве BSP.
	 * @param list [EN] list of windings being clipped; [RU] список обрезаемых контуров.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			R_ChopWindingListWithTreeBrushes( cm_windingList_t *list, cm_node_t *node );
	/**
	 * [EN] Clips winding w against all brushes in the model tree (and proc BSP when applicable); returns a surviving winding fragment, the original winding, or NULL if fully removed.
	 * [RU] Обрезает контур w всеми брашами дерева модели (и .proc BSP, когда применимо); возвращает выживший фрагмент, исходный контур или NULL, если контур полностью удалён.
	 * @param w [EN] input winding to clip; [RU] входной обрезаемый контур.
	 * @param plane [EN] plane of the winding; [RU] плоскость контура.
	 * @param contents [EN] contents flags behind the winding; [RU] флаги содержимого за контуром.
	 * @param patch [EN] patch/primitive index for bookkeeping; [RU] индекс патча/примитива для учёта.
	 * @param headNode [EN] root node of the model BSP tree; [RU] корневой узел BSP-дерева модели.
	 * @return [EN] pointer to the surviving winding, or NULL if no part survives; [RU] указатель на выживший контур или NULL, если ничего не осталось.
	 */
	idFixedWinding *WindingOutsideBrushes( idFixedWinding *w, const idPlane &plane, int contents, int patch, cm_node_t *headNode );
					// creation of axial BSP tree
					// [RU] создание осевого BSP-дерева
	/**
	 * [EN] Allocates a new cm_model_t and initializes its geometry pointers and counters to empty values.
	 * [RU] Выделяет новую cm_model_t и инициализирует её указатели геометрии и счётчики пустыми значениями.
	 * @return [EN] pointer to the new empty model; [RU] указатель на новую пустую модель.
	 */
	cm_model_t *	AllocModel( void );
	/**
	 * [EN] Allocates one node from the model's node block allocator.
	 * [RU] Выделяет один узел из блочного аллокатора узлов модели.
	 * @param model [EN] model owning the node blocks; [RU] модель, которой принадлежат блоки узлов.
	 * @param blockSize [EN] number of nodes to allocate when a new block is needed; [RU] число узлов в новом блоке при его выделении.
	 * @return [EN] pointer to the allocated (uninitialized) node; [RU] указатель на выделенный (неинициализированный) узел.
	 */
	cm_node_t *		AllocNode( cm_model_t *model, int blockSize );
	/**
	 * [EN] Allocates one polygon reference from the model's reference block allocator.
	 * [RU] Выделяет одну ссылку на полигон из блочного аллокатора ссылок модели.
	 * @param model [EN] model owning the reference blocks; [RU] модель, которой принадлежат блоки ссылок.
	 * @param blockSize [EN] number of references per newly allocated block; [RU] число ссылок в новом блоке.
	 * @return [EN] pointer to the allocated polygon reference; [RU] указатель на выделенную ссылку на полигон.
	 */
	cm_polygonRef_t*AllocPolygonReference( cm_model_t *model, int blockSize );
	/**
	 * [EN] Allocates one brush reference from the model's reference block allocator.
	 * [RU] Выделяет одну ссылку на браш из блочного аллокатора ссылок модели.
	 * @param model [EN] model owning the reference blocks; [RU] модель, которой принадлежат блоки ссылок.
	 * @param blockSize [EN] number of references per newly allocated block; [RU] число ссылок в новом блоке.
	 * @return [EN] pointer to the allocated brush reference; [RU] указатель на выделенную ссылку на браш.
	 */
	cm_brushRef_t *	AllocBrushReference( cm_model_t *model, int blockSize );
	/**
	 * [EN] Allocates a polygon with room for numEdges edge indices from the model's polygon memory blocks.
	 * [RU] Выделяет полигон с местом под numEdges индексов рёбер из блоков памяти полигонов модели.
	 * @param model [EN] model owning the polygon block; [RU] модель, которой принадлежит блок полигонов.
	 * @param numEdges [EN] number of edge slots required; [RU] требуемое число слотов под рёбра.
	 * @return [EN] pointer to the allocated polygon; [RU] указатель на выделенный полигон.
	 */
	cm_polygon_t *	AllocPolygon( cm_model_t *model, int numEdges );
	/**
	 * [EN] Allocates a brush with room for numPlanes planes from the model's brush memory blocks.
	 * [RU] Выделяет браш с местом под numPlanes плоскостей из блоков памяти брашей модели.
	 * @param model [EN] model owning the brush block; [RU] модель, которой принадлежит блок брашей.
	 * @param numPlanes [EN] number of plane slots required; [RU] требуемое число слотов под плоскости.
	 * @return [EN] pointer to the allocated brush; [RU] указатель на выделенный браш.
	 */
	cm_brush_t *	AllocBrush( cm_model_t *model, int numPlanes );
	/**
	 * [EN] Links polygon p into the polygon reference list of node and updates reference statistics.
	 * [RU] Добавляет полигон p в список ссылок узла и обновляет статистику ссылок.
	 * @param model [EN] model owning the node and polygon; [RU] модель, которой принадлежат узел и полигон.
	 * @param node [EN] destination BSP node; [RU] целевой узел BSP.
	 * @param p [EN] polygon to link; [RU] добавляемый полигон.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			AddPolygonToNode( cm_model_t *model, cm_node_t *node, cm_polygon_t *p );
	/**
	 * [EN] Links brush b into the brush reference list of node and updates reference statistics.
	 * [RU] Добавляет браш b в список ссылок узла и обновляет статистику ссылок.
	 * @param model [EN] model owning the node and brush; [RU] модель, которой принадлежат узел и браш.
	 * @param node [EN] destination BSP node; [RU] целевой узел BSP.
	 * @param b [EN] brush to link; [RU] добавляемый браш.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			AddBrushToNode( cm_model_t *model, cm_node_t *node, cm_brush_t *b );
	/**
	 * [EN] Allocates the reusable trace-model model slot at models[MAX_SUBMODELS], its leaf node, vertex/edge arrays, "_tracemodel" material, polygon references and brush.
	 * [RU] Выделяет переиспользуемый слот модели трассировки models[MAX_SUBMODELS], её листовой узел, массивы вершин/рёбер, материал "_tracemodel", ссылки на полигоны и браш.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			SetupTrmModelStructure( void );
	/**
	 * [EN] Recursively inserts polygon reference pref (or a new reference to p when pref is NULL) into the BSP subtree, descending into both children when it straddles a split plane.
	 * [RU] Рекурсивно вставляет ссылку на полигон pref (или новую ссылку на p, если pref == NULL) в поддерево BSP, спускаясь в оба потомка при пересечении секущей плоскости.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @param pref [EN] existing polygon reference to insert, or NULL to allocate one; [RU] существующая ссылка на полигон или NULL для создания новой.
	 * @param p [EN] polygon being inserted; [RU] вставляемый полигон.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			R_FilterPolygonIntoTree( cm_model_t *model, cm_node_t *node, cm_polygonRef_t *pref, cm_polygon_t *p );
	/**
	 * [EN] Recursively inserts brush reference pref (or a new reference to b when pref is NULL) into the BSP subtree, descending into both children when it straddles a split plane.
	 * [RU] Рекурсивно вставляет ссылку на браш pref (или новую ссылку на b, если pref == NULL) в поддерево BSP, спускаясь в оба потомка при пересечении секущей плоскости.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @param pref [EN] existing brush reference to insert, or NULL to allocate one; [RU] существующая ссылка на браш или NULL для создания новой.
	 * @param b [EN] brush being inserted; [RU] вставляемый браш.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			R_FilterBrushIntoTree( cm_model_t *model, cm_node_t *node, cm_brushRef_t *pref, cm_brush_t *b );
	/**
	 * [EN] Recursively creates the axial BSP tree by choosing a splitter for the bounds, creating two child nodes, filtering straddling geometry down, and recursing.
	 * [RU] Рекурсивно строит осевое BSP-дерево: выбирает секущую плоскость для области, создаёт два дочерних узла, спускает пересекающую геометрию вниз и рекурсирует.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] node whose region is being subdivided; [RU] узел, область которого разбивается.
	 * @param bounds [EN] bounds of the node's region; [RU] габариты области узла.
	 * @return [EN] node (with children created or marked as a leaf); [RU] узел (с созданными потомками или помеченный как лист).
	 */
	cm_node_t *		R_CreateAxialBSPTree( cm_model_t *model, cm_node_t *node, const idBounds &bounds );
	/**
	 * [EN] Starts axial BSP tree creation for the whole model.
	 * [RU] Запускает построение осевого BSP-дерева для всей модели.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] root node to build from; [RU] корневой узел для построения.
	 * @return [EN] resulting root node; [RU] полученный корневой узел.
	 */
	cm_node_t *		CreateAxialBSPTree( cm_model_t *model, cm_node_t *node );
					// creation of raw polygons
					// [RU] создание исходных полигонов
	/**
	 * [EN] Allocates/clears the vertex and edge hash tables used while building raw polygons.
	 * [RU] Выделяет/очищает хэш-таблицы вершин и рёбер, используемые при построении исходных полигонов.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			SetupHash(void);
	/**
	 * [EN] Frees the vertex and edge hash tables.
	 * [RU] Освобождает хэш-таблицы вершин и рёбер.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ShutdownHash(void);
	/**
	 * [EN] Clears hash entries whose bounds may intersect the given bounds region.
	 * [RU] Очищает записи хэш-таблицы, чьи области могут пересекать заданную область bounds.
	 * @param bounds [EN] region of interest for clearing; [RU] область интереса для очистки.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ClearHash( idBounds &bounds );
	/**
	 * [EN] Computes the hash bucket index for a 3D vector.
	 * [RU] Вычисляет индекс корзины хэш-таблицы для трёхмерного вектора.
	 * @param vec [EN] vector to hash; [RU] хэшируемый вектор.
	 * @return [EN] hash bucket index; [RU] индекс корзины хэша.
	 */
	int				HashVec(const idVec3 &vec);
	/**
	 * [EN] Looks up vertex position v in the hash table, adding it to the model if new, and returns its index.
	 * [RU] Ищет позицию вершины v в хэш-таблице, добавляя её в модель при отсутствии, и возвращает индекс.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param v [EN] vertex position; [RU] позиция вершины.
	 * @param vertexNum [EN] output vertex index (existing or newly created); [RU] выходной индекс вершины (существующей или новой).
	 * @return [EN] vertex index; [RU] индекс вершины.
	 */
	int				GetVertex( cm_model_t *model, const idVec3 &v, int *vertexNum );
	/**
	 * [EN] Looks up or creates an edge between v1 and v2 using vertex index v1num, returning its index.
	 * [RU] Ищет или создаёт ребро между v1 и v2 с использованием индекса вершины v1num и возвращает его индекс.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param v1 [EN] start vertex position; [RU] позиция начальной вершины.
	 * @param v2 [EN] end vertex position; [RU] позиция конечной вершины.
	 * @param edgeNum [EN] output edge index; [RU] выходной индекс ребра.
	 * @param v1num [EN] known index of vertex v1; [RU] известный индекс вершины v1.
	 * @return [EN] edge index; [RU] индекс ребра.
	 */
	int				GetEdge( cm_model_t *model, const idVec3 &v1, const idVec3 &v2, int *edgeNum, int v1num );
	/**
	 * [EN] Creates and registers a collision polygon from winding w with the given plane, material and primitive number.
	 * [RU] Создаёт и регистрирует коллизионный полигон из контура w с заданными плоскостью, материалом и номером примитива.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param w [EN] polygon winding; [RU] контур полигона.
	 * @param plane [EN] polygon plane; [RU] плоскость полигона.
	 * @param material [EN] surface material; [RU] материал поверхности.
	 * @param primitiveNum [EN] source primitive index; [RU] номер исходного примитива.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			CreatePolygon( cm_model_t *model, idFixedWinding *w, const idPlane &plane, const idMaterial *material, int primitiveNum );
	/**
	 * [EN] Converts a winding into collision polygon(s): rejects/trims parts removed by the proc BSP and brushes, then creates the polygon (and a reversed back-side polygon for two-sided materials).
	 * [RU] Преобразует контур в коллизионный полигон(ы): отбрасывает/обрезает части, удалённые .proc BSP и брашами, затем создаёт полигон (и обратный полигон для двусторонних материалов).
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param w [EN] polygon winding; [RU] контур полигона.
	 * @param plane [EN] polygon plane; [RU] плоскость полигона.
	 * @param material [EN] surface material; [RU] материал поверхности.
	 * @param primitiveNum [EN] source primitive index (negative for patch triangles, where abs(primitiveNum) is the real primitive number); [RU] номер исходного примитива (отрицательный для треугольников патча, где abs(primitiveNum) — реальный номер примитива).
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			PolygonFromWinding( cm_model_t *model, idFixedWinding *w, const idPlane &plane, const idMaterial *material, int primitiveNum );
	/**
	 * [EN] Calculates normals for edges in the BSP subtree from adjacent polygon planes.
	 * [RU] Вычисляет нормали рёбер в поддереве BSP по плоскостям смежных полигонов.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			CalculateEdgeNormals( cm_model_t *model, cm_node_t *node );
	/**
	 * [EN] Creates collision polygons from a patch mesh's triangles.
	 * [RU] Создаёт коллизионные полигоны из треугольников патч-меша.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param mesh [EN] patch mesh geometry; [RU] геометрия патч-меша.
	 * @param material [EN] surface material; [RU] материал поверхности.
	 * @param primitiveNum [EN] source primitive index; [RU] номер исходного примитива.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			CreatePatchPolygons( cm_model_t *model, idSurface_Patch &mesh, const idMaterial *material, int primitiveNum );
	/**
	 * [EN] Subdivides a map patch and creates collision polygons from its triangles.
	 * [RU] Разбивает патч карты на сегменты и создаёт коллизионные полигоны из его треугольников.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param patch [EN] map patch to convert; [RU] преобразуемый патч карты.
	 * @param primitiveNum [EN] source primitive index; [RU] номер исходного примитива.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ConvertPatch( cm_model_t *model, const idMapPatch *patch, int primitiveNum );
	/**
	 * [EN] Creates a collision polygon for each collidable side (material with CONTENTS_REMOVE_UTIL) of a map brush by clipping the side's base winding against the other side planes.
	 * [RU] Создаёт коллизионный полигон для каждой сталкиваемой стороны (материал с CONTENTS_REMOVE_UTIL) браша карты, обрезая базовый контур стороны другими плоскостями сторон.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param mapBrush [EN] map brush whose sides are converted; [RU] браш карты, стороны которого преобразуются.
	 * @param primitiveNum [EN] source primitive index; [RU] номер исходного примитива.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ConvertBrushSides( cm_model_t *model, const idMapBrush *mapBrush, int primitiveNum );
	/**
	 * [EN] Converts a map brush into a collision brush volume (bounds, planes, contents, material) used for contents/position tests and links it into the tree; brush-side polygons are created separately by ConvertBrushSides.
	 * [RU] Преобразует браш карты в объём коллизионного браша (габариты, плоскости, содержимое, материал) для проверок содержимого/положения и добавляет его в дерево; полигоны сторон создаются отдельно функцией ConvertBrushSides.
	 * @param model [EN] model being built; [RU] строимая модель.
	 * @param mapBrush [EN] map brush to convert; [RU] преобразуемый браш карты.
	 * @param primitiveNum [EN] source primitive index; [RU] номер исходного примитива.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ConvertBrush( cm_model_t *model, const idMapBrush *mapBrush, int primitiveNum );
	/**
	 * [EN] Prints statistics and geometry counts for one model.
	 * [RU] Выводит статистику и счётчики геометрии одной модели.
	 * @param model [EN] model whose info is printed; [RU] модель, информацию о которой нужно вывести.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			PrintModelInfo( const cm_model_t *model );
	/**
	 * [EN] Zeroes the supplied model structure and fills it with summed geometry information and statistics from all currently loaded models.
	 * [RU] Обнуляет переданную структуру модели и заполняет её суммарной информацией о геометрии и статистикой всех загруженных моделей.
	 * @param model [EN] output accumulator model receiving total counts and memory use; [RU] выходная модель-аккумулятор для суммарных счётчиков и используемой памяти.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			AccumulateModelInfo( cm_model_t *model );
	/**
	 * [EN] Updates polygon edge indices in the BSP subtree according to edgeRemap after array compaction.
	 * [RU] Обновляет индексы рёбер полигонов в поддереве BSP согласно edgeRemap после уплотнения массивов.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @param edgeRemap [EN] old-to-new edge index map; [RU] карта соответствия старых и новых индексов рёбер.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			RemapEdges( cm_node_t *node, int *edgeRemap );
	/**
	 * [EN] Compacts vertex and edge arrays, removing entries made unused by polygon merging/removal, and rewrites all indices.
	 * [RU] Уплотняет массивы вершин и рёбер, удаляя записи, ставшие неиспользуемыми после объединения/удаления полигонов, и переписывает все индексы.
	 * @param model [EN] model to optimize; [RU] оптимизируемая модель.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			OptimizeArrays( cm_model_t *model );
	/**
	 * [EN] Finalizes a built model: merges polygons, finds internal edges, computes normals, compacts arrays, and fills bounds, contents and memory statistics.
	 * [RU] Завершает построение модели: объединяет полигоны, находит внутренние рёбра, вычисляет нормали, уплотняет массивы и заполняет габариты, содержимое и статистику памяти.
	 * @param model [EN] model being finalized; [RU] завершаемая модель.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			FinishModel( cm_model_t *model );
	/**
	 * [EN] Tries to load a matching precomputed .cm file; otherwise loads the .proc BSP, builds collision models for all map entities, frees .proc data, writes a .cm file, and prints accumulated statistics.
	 * [RU] Пытается загрузить подходящий предвычисленный файл .cm; иначе загружает .proc BSP, строит коллизионные модели для всех сущностей карты, освобождает данные .proc, записывает файл .cm и выводит суммарную статистику.
	 * @param mapFile [EN] map file being processed; [RU] обрабатываемый файл карты.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			BuildModels( const idMapFile *mapFile );
	/**
	 * [EN] Finds a loaded model by name and returns its handle, or -1 if not found.
	 * [RU] Ищет загруженную модель по имени и возвращает её дескриптор или -1, если не найдена.
	 * @param name [EN] model name to search for; [RU] искомое имя модели.
	 * @return [EN] model handle, or -1 when absent; [RU] дескриптор модели или -1 при отсутствии.
	 */
	cmHandle_t		FindModel( const char *name );
	/**
	 * [EN] Builds a collision model from one map entity (brushes and patches).
	 * [RU] Строит коллизионную модель из одной сущности карты (браши и патчи).
	 * @param mapEnt [EN] map entity to convert; [RU] преобразуемая сущность карты.
	 * @return [EN] new collision model (possibly empty when no collidable primitives exist), or NULL when the entity has no primitives; [RU] новая коллизионная модель (возможно пустая, если нет сталкиваемых примитивов) или NULL, если у сущности нет примитивов.
	 */
	cm_model_t *	CollisionModelForMapEntity( const idMapEntity *mapEnt );	// brush/patch model from .map
																			// [RU] модель из брашей/патчей файла .map
	/**
	 * [EN] Loads an ASE/LWO/MA render model and converts its collision surfaces into a collision model.
	 * [RU] Загружает render-модель ASE/LWO/MA и преобразует её поверхности столкновений в коллизионную модель.
	 * @param fileName [EN] render model file name; [RU] имя файла render-модели.
	 * @return [EN] new collision model, or NULL if unsupported/failed; [RU] новая коллизионная модель или NULL при неподдерживаемом формате/ошибке.
	 */
	cm_model_t *	LoadRenderModel( const char *fileName );					// ASE/LWO models
																			// [RU] модели ASE/LWO
	/**
	 * [EN] Recursively copies polygon definitions from a BSP subtree into the trace model; returns false if the trace model polygon limit is exceeded.
	 * [RU] Рекурсивно копирует определения полигонов из поддерева BSP в модель трассировки; возвращает false при превышении лимита полигонов.
	 * @param trm [EN] trace model being built; [RU] строимая модель трассировки.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @return [EN] true on success, false if too many polygons; [RU] true при успехе, false при слишком большом числе полигонов.
	 */
	bool			TrmFromModel_r( idTraceModel &trm, cm_node_t *node );
	/**
	 * [EN] Converts a built collision model into a trace model, validating vertex/edge limits and closed-hull edge usage, and detecting convexity.
	 * [RU] Преобразует построенную коллизионную модель в модель трассировки, проверяя лимиты вершин/рёбер и замкнутость оболочки, а также определяя выпуклость.
	 * @param model [EN] source collision model; [RU] исходная коллизионная модель.
	 * @param trm [EN] output trace model; [RU] выходная модель трассировки.
	 * @return [EN] true if conversion succeeded; [RU] true при успешном преобразовании.
	 */
	bool			TrmFromModel( const cm_model_t *model, idTraceModel &trm );

private:			// CollisionMap_files.cpp
					// [RU] файл CollisionModel_files.cpp: чтение и запись файлов коллизионных моделей (.cm)
					// writing
					// [RU] запись
	/**
	 * [EN] Recursively writes node split planes of the BSP tree in text format.
	 * [RU] Рекурсивно записывает секущие плоскости узлов BSP-дерева в текстовом формате.
	 * @param fp [EN] output file; [RU] выходной файл.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			WriteNodes( idFile *fp, cm_node_t *node );
	/**
	 * [EN] Counts bytes needed for all unique polygons in the BSP subtree.
	 * [RU] Подсчитывает объём памяти в байтах для всех уникальных полигонов поддерева BSP.
	 * @param node [EN] root of the subtree to count; [RU] корень поддерева для подсчёта.
	 * @return [EN] polygon memory in bytes; [RU] объём памяти полигонов в байтах.
	 */
	int				CountPolygonMemory( cm_node_t *node ) const;
	/**
	 * [EN] Recursively writes all unique polygons in the BSP subtree in text format.
	 * [RU] Рекурсивно записывает все уникальные полигоны поддерева BSP в текстовом формате.
	 * @param fp [EN] output file; [RU] выходной файл.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			WritePolygons( idFile *fp, cm_node_t *node );
	/**
	 * [EN] Counts bytes needed for all unique brushes in the BSP subtree.
	 * [RU] Подсчитывает объём памяти в байтах для всех уникальных брашей поддерева BSP.
	 * @param node [EN] root of the subtree to count; [RU] корень поддерева для подсчёта.
	 * @return [EN] brush memory in bytes; [RU] объём памяти брашей в байтах.
	 */
	int				CountBrushMemory( cm_node_t *node ) const;
	/**
	 * [EN] Recursively writes all unique brushes in the BSP subtree in text format.
	 * [RU] Рекурсивно записывает все уникальные браши поддерева BSP в текстовом формате.
	 * @param fp [EN] output file; [RU] выходной файл.
	 * @param node [EN] current BSP node; [RU] текущий узел BSP.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			WriteBrushes( idFile *fp, cm_node_t *node );
	/**
	 * [EN] Writes a complete collisionModel block (vertices, edges, nodes, polygons, brushes) to the file.
	 * [RU] Записывает в файл полный блок collisionModel (вершины, рёбра, узлы, полигоны, браши).
	 * @param fp [EN] output file; [RU] выходной файл.
	 * @param model [EN] model to serialize; [RU] сериализуемая модель.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			WriteCollisionModel( idFile *fp, cm_model_t *model );
	/**
	 * [EN] Writes models in the half-open index range [firstModel, lastModel) to one .cm file with version and map CRC header.
	 * [RU] Записывает модели из полуоткрытого диапазона индексов [firstModel, lastModel) в один файл .cm с заголовком версии и CRC карты.
	 * @param filename [EN] output file base name; [RU] базовое имя выходного файла.
	 * @param firstModel [EN] first model index to write (inclusive); [RU] первый записываемый индекс модели (включительно).
	 * @param lastModel [EN] end model index to write (exclusive); [RU] конечный индекс записи моделей (не включая).
	 * @param mapFileCRC [EN] CRC of the source map file stored in the header; [RU] CRC исходного файла карты, сохраняемый в заголовке.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			WriteCollisionModelsToFile( const char *filename, int firstModel, int lastModel, unsigned int mapFileCRC );
					// loading
					// [RU] загрузка
	/**
	 * [EN] Recursively parses a node subtree from a .cm file, allocating nodes and linking them to parent.
	 * [RU] Рекурсивно разбирает поддерево узлов из файла .cm, выделяя узлы и связывая их с родителем.
	 * @param src [EN] lexer reading the .cm file; [RU] лексер, читающий файл .cm.
	 * @param model [EN] model receiving the nodes; [RU] модель, в которую добавляются узлы.
	 * @param parent [EN] parent node for the parsed subtree; [RU] родительский узел для разбираемого поддерева.
	 * @return [EN] newly parsed node; [RU] новый разобранный узел.
	 */
	cm_node_t *		ParseNodes( idLexer *src, cm_model_t *model, cm_node_t *parent );
	/**
	 * [EN] Parses the vertices block of a .cm file into a newly allocated vertex array.
	 * [RU] Разбирает блок вершин файла .cm в новый массив вершин.
	 * @param src [EN] lexer reading the .cm file; [RU] лексер, читающий файл .cm.
	 * @param model [EN] model receiving vertices; [RU] модель, в которую записываются вершины.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ParseVertices( idLexer *src, cm_model_t *model );
	/**
	 * [EN] Parses the edges block of a .cm file into a newly allocated edge array.
	 * [RU] Разбирает блок рёбер файла .cm в новый массив рёбер.
	 * @param src [EN] lexer reading the .cm file; [RU] лексер, читающий файл .cm.
	 * @param model [EN] model receiving edges; [RU] модель, в которую записываются рёбра.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ParseEdges( idLexer *src, cm_model_t *model );
	/**
	 * [EN] Parses the polygons block of a .cm file, allocating polygons and filtering them into the model tree.
	 * [RU] Разбирает блок полигонов файла .cm, выделяя полигоны и распределяя их по дереву модели.
	 * @param src [EN] lexer reading the .cm file; [RU] лексер, читающий файл .cm.
	 * @param model [EN] model receiving polygons; [RU] модель, в которую записываются полигоны.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ParsePolygons( idLexer *src, cm_model_t *model );
	/**
	 * [EN] Parses the brushes block of a .cm file, allocating brushes and filtering them into the model tree.
	 * [RU] Разбирает блок брашей файла .cm, выделяя браши и распределяя их по дереву модели.
	 * @param src [EN] lexer reading the .cm file; [RU] лексер, читающий файл .cm.
	 * @param model [EN] model receiving brushes; [RU] модель, в которую записываются браши.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			ParseBrushes( idLexer *src, cm_model_t *model );
	/**
	 * [EN] Parses one collisionModel block from a .cm file into a new model and appends it to the models array.
	 * [RU] Разбирает один блок collisionModel из файла .cm в новую модель и добавляет её в массив models.
	 * @param src [EN] lexer reading the .cm file; [RU] лексер, читающий файл .cm.
	 * @return [EN] true on success; [RU] true при успехе.
	 */
	bool			ParseCollisionModel( idLexer *src );
	/**
	 * [EN] Opens and parses a .cm collision model file, checking CRC when required, and adds its models.
	 * [RU] Открывает и разбирает файл коллизионной модели .cm, при необходимости проверяя CRC, и добавляет его модели.
	 * @param name [EN] collision model file/base name; [RU] имя файла/базовое имя коллизионной модели.
	 * @param mapFileCRC [EN] expected map CRC (0 to skip/accept); [RU] ожидаемый CRC карты (0 — пропустить проверку/принять).
	 * @return [EN] true if the file was loaded; [RU] true, если файл загружен.
	 */
	bool			LoadCollisionModelFile( const char *name, unsigned int mapFileCRC );

private:			// CollisionMap_debug
					// [RU] файл CollisionModel_debug.cpp: отладочная отрисовка и утилиты
	/**
	 * [EN] Converts a comma-separated contents name list into a bit mask of CONTENTS_* flags.
	 * [RU] Преобразует список имён содержимого через запятую в битовую маску флагов CONTENTS_*.
	 * @param string [EN] text with contents names; [RU] текст с именами содержимого.
	 * @return [EN] combined contents bit mask; [RU] объединённая битовая маска содержимого.
	 */
	int				ContentsFromString( const char *string ) const;
	/**
	 * [EN] Converts a contents bit mask into a comma-separated name string stored in a static buffer.
	 * [RU] Преобразует битовую маску содержимого в строку имён через запятую в статическом буфере.
	 * @param contents [EN] bit mask of CONTENTS_* flags; [RU] битовая маска флагов CONTENTS_*.
	 * @return [EN] pointer to static string of names; [RU] указатель на статическую строку имён.
	 */
	const char *	StringFromContents( const int contents ) const;
	/**
	 * [EN] Draws one model edge (and optionally its normal) using the debug renderer.
	 * [RU] Рисует одно ребро модели (и при необходимости его нормаль) через отладочный рендерер.
	 * @param model [EN] collision model owning the edge; [RU] коллизионная модель, которой принадлежит ребро.
	 * @param edgeNum [EN] signed edge index selecting edge and vertex order; [RU] знаковый индекс ребра, задающий ребро и порядок вершин.
	 * @param origin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param axis [EN] world-space model axis; [RU] ориентация модели в мировых координатах.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			DrawEdge( cm_model_t *model, int edgeNum, const idVec3 &origin, const idMat3 &axis );
	/**
	 * [EN] Draws one model polygon (edges or filled), optionally culling back faces and drawing its normal.
	 * [RU] Рисует один полигон модели (рёбра или заливку), при необходимости отсекая обратные стороны и рисуя нормаль.
	 * @param model [EN] collision model owning the polygon; [RU] коллизионная модель, которой принадлежит полигон.
	 * @param p [EN] polygon to draw; [RU] отрисовываемый полигон.
	 * @param origin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param axis [EN] world-space model axis; [RU] ориентация модели в мировых координатах.
	 * @param viewOrigin [EN] view origin in model-local space; [RU] начало обзора в локальном пространстве модели.
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			DrawPolygon( cm_model_t *model, cm_polygon_t *p, const idVec3 &origin, const idMat3 &axis,
								const idVec3 &viewOrigin );
	/**
	 * [EN] Iteratively traverses the BSP tree and draws all polygons within radius of viewOrigin matching cm_drawMask.
	 * [RU] Итеративно обходит BSP-дерево и рисует все полигоны в пределах радиуса от viewOrigin, подходящие под cm_drawMask.
	 * @param model [EN] collision model being drawn; [RU] отрисовываемая коллизионная модель.
	 * @param node [EN] starting BSP node; [RU] начальный узел BSP.
	 * @param origin [EN] world-space model origin; [RU] начало модели в мировых координатах.
	 * @param axis [EN] world-space model axis; [RU] ориентация модели в мировых координатах.
	 * @param viewOrigin [EN] view origin in model-local space; [RU] начало обзора в локальном пространстве модели.
	 * @param radius [EN] culling radius around viewOrigin (0 disables culling); [RU] радиус отсечения вокруг viewOrigin (0 отключает отсечение).
	 * @return [EN] nothing; [RU] ничего.
	 */
	void			DrawNodePolygons( cm_model_t *model, cm_node_t *node, const idVec3 &origin, const idMat3 &axis,
								const idVec3 &viewOrigin, const float radius );

private:			// collision map data
					// [RU] данные коллизионной карты
	idStr			mapName;				// [EN] name of the map file currently loaded; [RU] имя текущего загруженного файла карты
	ID_TIME_T			mapFileTime;		// [EN] modification timestamp of the loaded map file; [RU] время модификации загруженного файла карты
	int				loaded;					// [EN] non-zero when collision data for the current map has been loaded (allows reuse when name and file time match); [RU] ненулевое значение, когда данные столкновений текущей карты загружены (позволяет переиспользовать их при совпадении имени и времени файла)
					// for multi-check avoidance
					// [RU] для избежания повторных проверок
	int				checkCount;				// [EN] incrementing pass counter compared against cached checkcount fields; [RU] счётчик проходов, сравниваемый с кэшированными полями checkcount
					// models
					// [RU] модели
	int				maxModels;				// [EN] allocated capacity of the models array; [RU] выделенная ёмкость массива models
	int				numModels;				// [EN] number of models currently in the models array; [RU] число моделей в массиве models
	cm_model_t **	models;					// [EN] array of pointers to loaded collision models; [RU] массив указателей на загруженные коллизионные модели
					// polygons and brush for trm model
					// [RU] полигоны и браш для структуры модели трассировки
	cm_polygonRef_t*trmPolygons[MAX_TRACEMODEL_POLYS];	// [EN] polygon references making up a registered trace model's collision shape; [RU] ссылки на полигоны, составляющие форму зарегистрированной модели трассировки
	cm_brushRef_t *	trmBrushes[1];			// [EN] brush reference(s) making up a registered trace model's collision shape; [RU] ссылка(и) на браш, составляющие форму зарегистрированной модели трассировки
	const idMaterial *trmMaterial;			// [EN] material assigned to the trace-model collision surfaces; [RU] материал поверхностей столкновений модели трассировки
					// for data pruning
					// [RU] для отсечения данных
	int				numProcNodes;			// [EN] number of nodes in the loaded .proc BSP; [RU] число узлов в загруженном .proc BSP
	cm_procNode_t *	procNodes;				// [EN] array of parsed .proc BSP nodes; [RU] массив разобранных узлов .proc BSP
					// for retrieving contact points
					// [RU] для получения контактных точек
	bool			getContacts;			// [EN] true while Translation should collect all contacts; [RU] true, пока Translation должен собирать все контакты
	contactInfo_t *	contacts;				// [EN] caller's contact output buffer; [RU] выходной буфер контактов вызывающего
	int				maxContacts;			// [EN] capacity of the contacts buffer; [RU] ёмкость буфера контактов
	int				numContacts;			// [EN] number of contacts collected so far; [RU] количество собранных на данный момент контактов
};

// for debugging
// [RU] для отладки
// [EN] Global cvar (defined in CollisionModel_debug.cpp) that enables extra collision debugging checks.
// [RU] Глобальный cvar (определён в CollisionModel_debug.cpp), включающий дополнительные отладочные проверки столкновений.
extern idCVar cm_debugCollision;
