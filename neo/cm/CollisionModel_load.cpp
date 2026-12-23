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

	It is more important to minimize the number of collision polygons
	than it is to minimize the number of edges used for collision
	detection (total edges - internal edges).

	Stitching the world tends to minimize the number of edges used
	for collision detection (more internal edges). However stitching
	also results in more collision polygons which usually makes a
	stitched world slower.

	In an average map over 30% of all edges is internal.

===============================================================================
*/

/*
===============================================================================
	[EN] File overview (CollisionModel_load.cpp): building, loading, optimizing
	     and freeing collision models. A collision model (cm_model_t) is the
	     simplified geometry the physics/trace code uses for a map (world) or an
	     inline/submodel entity: vertices, edges, convex planar polygons, convex
	     "brushes" (convex solids used for contents/position tests), and an axial
	     BSP tree that spatially sorts their references. This file contains:
	       - freeing of all that data (FreeModel/FreeMap/FreeTree_r/...);
	       - .proc BSP loading (ParseProcNodes/LoadProcBSP) and polygon pruning
	         against solid space and against brushes (ChoppedAwayByProcBSP,
	         ChopWindingListWithBrush, WindingOutsideBrushes);
	       - polygon merging and internal-edge detection (TryMergePolygons,
	         FindInternalEdges, CalculateEdgeNormals);
	       - building the axial BSP tree (CreateAxialBSPTree, CM_FindSplitter);
	       - compacting vertices/edges and converting map entities / render
	         models (ASE, LWO, MA) / trace models into collision models;
	       - the public helpers GetModel* / ModelInfo / ListModels.
	     [RU] Обзор файла (CollisionModel_load.cpp): построение, загрузка,
	     оптимизация и освобождение коллизионных моделей. Коллизионная модель
	     (cm_model_t) — упрощённая геометрия, которую физика и трассировка
	     используют для карты (мира) или inline-модели/подмодели сущности:
	     вершины, рёбра, выпуклые плоские полигоны, выпуклые «браши» (convex
	     solids для проверок содержимого/позиции) и осевое BSP-дерево, которое
	     пространственно упорядочивает ссылки на них. В файле находятся:
	       - освобождение всех этих данных (FreeModel/FreeMap/FreeTree_r/...);
	       - загрузка BSP из .proc (ParseProcNodes/LoadProcBSP) и отсечение
	         полигонов внутри твёрдого пространства и брашей
	         (ChoppedAwayByProcBSP, ChopWindingListWithBrush,
	         WindingOutsideBrushes);
	       - слияние полигонов и поиск внутренних рёбер (TryMergePolygons,
	         FindInternalEdges, CalculateEdgeNormals);
	       - построение осевого BSP-дерева (CreateAxialBSPTree, CM_FindSplitter);
	       - уплотнение массивов вершин/рёбер и преобразование сущностей карты /
	         render-моделей (ASE, LWO, MA) / моделей трассировки в коллизионные
	         модели;
	       - публичные помощники GetModel* / ModelInfo / ListModels.

	[EN] Translation of the original header note above: minimizing the number of
	     collision polygons matters more than minimizing the number of edges used
	     for collision detection ("total edges minus internal edges"). Stitching
	     the world (merging faces) reduces the number of tested edges by creating
	     more internal edges, but produces more polygons and usually makes a
	     stitched world slower. In an average map over 30% of all edges are
	     internal.
	[RU] Перевод исходного примечания в шапке: уменьшить число коллизионных
	     полигонов важнее, чем уменьшить число рёбер, участвующих в обнаружении
	     столкновений («всего рёбер минус внутренние рёбра»). «Сшивание» мира
	     (слияние граней) уменьшает число проверяемых рёбер за счёт роста числа
	     внутренних рёбер, но создаёт больше полигонов, и обычно сшитый мир
	     работает медленнее. В средней карте свыше 30% всех рёбер — внутренние.

	[EN] Glossary for this file:
	     - collision model (cm_model): simplified collision geometry of a map
	       entity or model; model 0 / numModels == 0 is always the world;
	     - brush: convex solid defined by outward-pointing planes; used for
	       contents queries and "position test" traces, not for sliding traces;
	     - polygon: convex planar face with a list of directed edge indices;
	     - edge index: positive means traverse the edge from vertexNum[0] to
	       vertexNum[1], negative means the opposite direction; edge 0 is a dummy
	       unused slot so that 0 can mean "no edge";
	     - winding: an ordered polygon contour (idFixedWinding) in the polygon's
	       plane; "chopping" a winding splits it against brush planes;
	     - patch: curved map surface (idMapPatch) that is subdivided into a mesh
	       and turned into triangles/quads;
	     - axial BSP tree: spatial subdivision where each internal node splits
	       space along X, Y or Z (planeType 0/1/2); children[0] is the front
	       (positive) side, children[1] the back side; planeType == -1 is a leaf;
	     - .proc BSP: BSP tree written by the map compiler (dmap) into a .proc
	       file; here its "nodes" section is used only to throw away collision
	       polygons that are completely inside solid space;
	     - .cm file: cached binary/text collision-model file (see
	       CollisionModel_files.cpp); CRC and LoadCollisionModelFile reuse it;
	     - checkCount / checkcount: every optimization/trace pass increments the
	       global checkCount; objects store the pass number in checkcount so
	       the same polygon/brush/edge is processed at most once per pass;
	     - CONTENTS_REMOVE_UTIL: mask (~(AREAPORTAL|NOCSG)) used to decide
	       whether a material/surface takes part in collision at all.
	     [RU] Словарик по файлу:
	     - коллизионная модель (cm_model): упрощённая геометрия столкновений
	       сущности карты или модели; модель 0 / numModels == 0 — всегда мир;
	     - браш (brush): выпуклое тело, заданное плоскостями, направленными
	       наружу; используется для запросов содержимого и трассировки «проверка
	       позиции», но не для скользящей трассировки;
	     - полигон: выпуклая плоская грань со списком направленных индексов
	       рёбер;
	     - индекс ребра: положительный — обход от vertexNum[0] к vertexNum[1],
	       отрицательный — в обратную сторону; ребро 0 — фиктивный пустой слот,
	       чтобы 0 мог означать «нет ребра»;
	     - контур (winding): упорядоченный контур полигона (idFixedWinding) в
	       его плоскости; «обрезка» (chopping) делит контур плоскостями браша;
	     - патч (patch): изогнутая поверхность карты (idMapPatch), которая
	       разбивается на сетку и превращается в треугольники/четырёхугольники;
	     - осевое BSP-дерево: пространственное разбиение, где каждый внутренний
	       узел делит пространство по X, Y или Z (planeType 0/1/2); children[0] —
	       лицевая (положительная) сторона, children[1] — тыльная; planeType == -1
	       означает лист;
	     - .proc BSP: дерево, которое компилятор карт (dmap) пишет в файл .proc;
	       здесь из него читается только секция "nodes", чтобы выбрасывать
	       коллизионные полигоны, целиком лежащие внутри твёрдого тела;
	     - файл .cm: кэш коллизионных моделей (см. CollisionModel_files.cpp);
	       LoadCollisionModelFile переиспользует его по имени и CRC;
	     - checkCount / checkcount: каждый проход оптимизации/трассировки
	       увеличивает глобальный checkCount; объекты хранят номер прохода в
	       checkcount, поэтому один полигон/браш/ребро обрабатывается не более
	       раза за проход;
	     - CONTENTS_REMOVE_UTIL: маска (~(AREAPORTAL|NOCSG)), по которой
	       решается, участвует ли материал/поверхность в столкновениях вообще.
===============================================================================
*/
#include "../idlib/precompiled.h"
#pragma hdrstop

#include "CollisionModel_local.h"


// [EN] collisionModelManagerLocal: the single concrete collision-model manager object (static global); collisionModelManager is the public base-class pointer the rest of the engine uses to reach it.
// [RU] collisionModelManagerLocal: единственный конкретный объект-менеджер коллизионных моделей (статический глобал); collisionModelManager — публичный указатель базового класса, через который остальной движок обращается к нему.
idCollisionModelManagerLocal	collisionModelManagerLocal;
idCollisionModelManager *		collisionModelManager = &collisionModelManagerLocal;

// [EN] Scratch lists of winding fragments used while pruning polygons against brushes: cm_windingList is the input/working list in WindingOutsideBrushes, cm_outList and cm_tmpList are the output and temporary lists used by ChopWindingListWithBrush. Allocated lazily in SetupHash, freed in ShutdownHash.
// [RU] Вспомогательные списки фрагментов контуров при отсечении полигонов брашами: cm_windingList — входной/рабочий список в WindingOutsideBrushes, cm_outList и cm_tmpList — выходной и временный списки в ChopWindingListWithBrush. Выделяются лениво в SetupHash и освобождаются в ShutdownHash.
cm_windingList_t *				cm_windingList;
cm_windingList_t *				cm_outList;
cm_windingList_t *				cm_tmpList;

// [EN] Hash tables (idHashIndex) that speed up finding shared vertices and edges while a model is being converted: cm_vertexHash maps grid buckets to vertex indices, cm_edgeHash maps vertex-pair keys to edge indices. They are created in SetupHash, cleared/resized per model, and deleted in ShutdownHash.
// [RU] Хэш-таблицы (idHashIndex), ускоряющие поиск общих вершин и рёбер при построении модели: cm_vertexHash сопоставляет корзинам сетки индексы вершин, cm_edgeHash сопоставляет ключам пар вершин индексы рёбер. Создаются в SetupHash, очищаются/меняют размер под модель и удаляются в ShutdownHash.
idHashIndex *					cm_vertexHash;
idHashIndex *					cm_edgeHash;

// [EN] cm_modelBounds: bounding box of the model currently being loaded; used by the hash functions as the origin of the vertex grid. cm_vertexShift: power-of-two grid shift computed in ClearHash (originally used by the old HashVec; the active HashVec uses a fixed >>2 grid, so the shift is legacy data).
// [RU] cm_modelBounds: габаритная коробка модели, которая сейчас загружается; используется хэш-функциями как начало отсчёта сетки вершин. cm_vertexShift: сдвиг сетки-степень-двойки, вычисляемый в ClearHash (использовался старой версией HashVec; активная HashVec использует фиксированный сдвиг >>2, так что переменная осталась с прежних версий).
idBounds						cm_modelBounds;
int								cm_vertexShift;


// [EN] Section: .proc BSP loading. The procedural BSP tree from the map compiler is read only to prune collision polygons that are completely enclosed in solid space (an optimization for the world model).
// [RU] Раздел: загрузка .proc BSP. Дерево BSP компилятора карт читается только для отсечения коллизионных полигонов, полностью окружённых твёрдым пространством (оптимизация для модели мира).
/*
===============================================================================

Proc BSP tree for data pruning

===============================================================================
*/

/*
================
idCollisionModelManagerLocal::ParseProcNodes
================
*/
/*
====================
[EN] ParseProcNodes: reads the "nodes" section of a .proc file from the given lexer. It expects "{", reads the node count, allocates a zero-cleared cm_procNode_t array in procNodes, then for every node reads a 4-component plane (normal xyz + distance) and two integer child indices. A negative count is a fatal lexer error. Note: node 0 is the root and child values > 0 are node indices, 0 means solid leaf, negative values mean (-1 - areaNumber) empty leaf.
     @param src [EN] lexer already positioned at the "{" of the nodes section (ownership stays with caller, not deleted here).
                [RU] лексер, уже установленный на "{" секции nodes (владение остаётся у вызывающего, здесь не удаляется).
     @return [EN] none; [RU] ничего (заполняет numProcNodes и procNodes менеджера).
[RU] ParseProcNodes: читает секцию "nodes" файла .proc из переданного лексера. Ожидает "{", читает количество узлов, выделяет обнулённый массив cm_procNode_t в procNodes, затем для каждого узла читает плоскость из 4 чисел (нормаль xyz + расстояние) и два целых индекса потомков. Отрицательное количество — фатальная ошибка лексера. Узел 0 — корень; значение > 0 — индекс узла, 0 — лист «твёрдое тело», отрицательное значение — пустой лист (-1 - номер области).
====================
*/
// [EN] i: loop counter over the parsed nodes; node: pointer to the proc node currently being filled.
// [RU] i: счётчик узлов; node: указатель на заполняемый узел .proc.
void idCollisionModelManagerLocal::ParseProcNodes( idLexer *src ) {
	int i;

	// [EN] Consume the opening brace of the nodes section; the format is: { <numNodes> { <plane x y z d> <child0> <child1> } ... }
	// [RU] Поглощаем открывающую скобку секции nodes; формат: { <число узлов> { <плоскость x y z d> <потомок0> <потомок1> } ... }
	src->ExpectTokenString( "{" );

	numProcNodes = src->ParseInt();
	if ( numProcNodes < 0 ) {
		src->Error( "ParseProcNodes: bad numProcNodes" );
	}
	procNodes = (cm_procNode_t *)Mem_ClearedAlloc( numProcNodes * sizeof( cm_procNode_t ) );

	for ( i = 0; i < numProcNodes; i++ ) {
		cm_procNode_t *node;

		node = &procNodes[i];

		src->Parse1DMatrix( 4, node->plane.ToFloatPtr() );
		node->children[0] = src->ParseInt();
		node->children[1] = src->ParseInt();
	}

	src->ExpectTokenString( "}" );
}

// [EN] Original note translated: "FIXME: if the nodes would be at the start of the .proc file it would speed things up considerably" - the loader has to lex and skip all model/shadowModel/interAreaPortals sections before reaching "nodes".
// [RU] Перевод исходного примечания: «FIXME: если бы узлы находились в начале файла .proc, загрузка заметно ускорилась бы» — перед секцией "nodes" загрузчик вынужден пропускать секции model, shadowModel и interAreaPortals.
/*
================
idCollisionModelManagerLocal::LoadProcBSP

  FIXME: if the nodes would be at the start of the .proc file it would speed things up considerably
================
*/
/*
====================
[EN] LoadProcBSP: loads "<name>.proc" (extension replaced with PROC_FILE_EXT = "proc") through an idLexer, checks the file identifier "mapProcFile003", then scans top-level tokens: skips braced sections "model", "shadowModel" and "interAreaPortals", and when it sees "nodes" calls ParseProcNodes. On any load/format problem it prints a warning and returns leaving procNodes NULL. The lexer is always deleted before returning.
     @param name [EN] map/model base name (e.g. "maps/game/mymap"); its extension is replaced with ".proc".
                [RU] базовое имя карты/модели (например, "maps/game/mymap"); расширение заменяется на ".proc".
     @return [EN] none; on success numProcNodes/procNodes are filled, otherwise a warning is printed and they remain empty/NULL.
             [RU] ничего; при успехе заполняются numProcNodes/procNodes, при ошибке выводится предупреждение и они остаются пустыми/NULL.
[RU] LoadProcBSP: загружает "<name>.proc" (расширение заменяется на PROC_FILE_EXT = "proc") через idLexer, проверяет идентификатор файла "mapProcFile003", затем просматривает токены верхнего уровня: пропускает секции в фигурных скобках "model", "shadowModel", "interAreaPortals", а на токене "nodes" вызывает ParseProcNodes. При ошибке загрузки/формата выводит предупреждение и возвращает управление, оставляя procNodes пустым. Лексер всегда удаляется перед выходом.
====================
*/
// [EN] filename: name with the .proc extension; token: current lexer token; src: heap-allocated lexer (new idLexer), must be deleted on every exit path.
// [RU] filename: имя с расширением .proc; token: текущий токен лексера; src: лексер в куче (new idLexer), удаляется на каждом пути выхода.
void idCollisionModelManagerLocal::LoadProcBSP( const char *name ) {
	idStr filename;
	idToken token;
	idLexer *src;

	// load it
	filename = name;
	filename.SetFileExtension( PROC_FILE_EXT );
	// [EN] LEXFL_NOSTRINGCONCAT | LEXFL_NODOLLARPRECOMPILE: read the file as plain tokens (no string concatenation, no $ preprocessor expansion of #define-like macros).
	// [RU] LEXFL_NOSTRINGCONCAT | LEXFL_NODOLLARPRECOMPILE: читать файл как обычные токены (без склейки строк и без $-подстановок препроцессора).
	src = new idLexer( filename, LEXFL_NOSTRINGCONCAT | LEXFL_NODOLLARPRECOMPILE );
	if ( !src->IsLoaded() ) {
		common->Warning( "idCollisionModelManagerLocal::LoadProcBSP: couldn't load %s", filename.c_str() );
		delete src;
		return;
	}

	// [EN] The first token of a valid .proc file is the file id PROC_FILE_ID ("mapProcFile003"); Icmp compares case-insensitively and returns 0 when equal.
	// [RU] Первый токен корректного файла .proc — идентификатор PROC_FILE_ID ("mapProcFile003"); Icmp сравнивает без учёта регистра и возвращает 0 при совпадении.
	if ( !src->ReadToken( &token ) || token.Icmp( PROC_FILE_ID ) ) {
		common->Warning( "idCollisionModelManagerLocal::LoadProcBSP: bad id '%s' instead of '%s'", token.c_str(), PROC_FILE_ID );
		delete src;
		return;
	}

	// parse the file
	while ( 1 ) {
		if ( !src->ReadToken( &token ) ) {
			break;
		}

		// [EN] Skip braced sections we do not need: "model" and "shadowModel" hold collision/render model data, "interAreaPortals" holds portal connectivity. Only "nodes" is parsed; other unknown tokens trigger a lexer Error.
		// [RU] Пропускаем ненужные секции в скобках: "model" и "shadowModel" содержат данные моделей, "interAreaPortals" — связность порталов. Разбирается только "nodes"; неизвестный токен вызывает Error лексера.
		if ( token == "model" ) {
			src->SkipBracedSection();
			continue;
		}

		if ( token == "shadowModel" ) {
			src->SkipBracedSection();
			continue;
		}

		if ( token == "interAreaPortals" ) {
			src->SkipBracedSection();
			continue;
		}

		if ( token == "nodes" ) {
			ParseProcNodes( src );
			break;
		}

		src->Error( "idCollisionModelManagerLocal::LoadProcBSP: bad token \"%s\"", token.c_str() );
	}

	delete src;
}

// [EN] Section: freeing the collision map (all loaded models, the trace-model temporary structure, hash tables and scratch lists).
// [RU] Раздел: освобождение коллизионной карты (всех загруженных моделей, временной структуры модели трассировки, хэш-таблиц и вспомогательных списков).
/*
===============================================================================

Free map

===============================================================================
*/

/*
================
idCollisionModelManagerLocal::Clear
================
*/
/*
====================
[EN] Clear: resets every per-map manager field to its empty state (name, load flag, counters, model array pointer, trace-model slots, proc BSP pointers and contact buffer pointers). It does NOT free memory pointed to by those fields - callers must call FreeMap()/FreeModel() first; Clear() is called at the start of map loading and after FreeMap().
     @return [EN] none; [RU] ничего.
[RU] Clear: сбрасывает все поля менеджера, относящиеся к текущей карте, в пустое состояние (имя, флаг загрузки, счётчики, указатель на массив моделей, слоты модели трассировки, указатели .proc BSP и буфера контактов). НЕ освобождает память по этим указателям — перед вызовом нужно освободить модели через FreeMap()/FreeModel(); вызывается в начале загрузки карты и после FreeMap().
====================
*/
void idCollisionModelManagerLocal::Clear( void ) {
	mapName.Clear();
	mapFileTime = 0;
	loaded = 0;
	checkCount = 0;
	maxModels = 0;
	numModels = 0;
	models = NULL;
	memset( trmPolygons, 0, sizeof( trmPolygons ) );
	trmBrushes[0] = NULL;
	trmMaterial = NULL;
	numProcNodes = 0;
	procNodes = NULL;
	getContacts = false;
	contacts = NULL;
	maxContacts = 0;
	numContacts = 0;
}

/*
================
idCollisionModelManagerLocal::RemovePolygonReferences_r
================
*/
/*
====================
[EN] RemovePolygonReferences_r: walks the BSP subtree below "node" following the same axial split decisions as when polygon p was inserted, and for every reference node in which pref->p == p sets pref->p = NULL (leaving the reference node itself in the list; it is later skipped/freed by FreeTree_r). Because polygon merging can link the same polygon into several branches, the walk must continue after a match instead of returning (see the original commented-out "return"). The traversal is iterative for child[0] and recursive for child[1] when p's bounds cross the node plane.
     @param node [EN] starting BSP node (usually the model head node).
                [RU] начальный узел BSP (обычно корневой узел модели).
     @param p [EN] polygon whose references are being cleared (it is being freed).
                [RU] полигон, ссылки на который обнуляются (он освобождается).
     @return [EN] none; [RU] ничего.
[RU] RemovePolygonReferences_r: обходит поддерево BSP ниже node по тем же осевым решениям, что и при вставке полигона p, и в каждом узле, где pref->p == p, ставит pref->p = NULL (сама ссылка остаётся в списке; её позже пропустит/освободит FreeTree_r). Так как слияние полигонов может сослаться на один полигон в нескольких ветвях, обход продолжается после совпадения, а не завершается (см. закомментированный в оригинале "return"). Для child[0] обход итеративный, для child[1] — рекурсивный, если габариты p пересекают плоскость узла.
====================
*/
// [EN] pref: current polygon reference in the node's linked list.
// [RU] pref: текущая ссылка на полигон в связном списке узла.
void idCollisionModelManagerLocal::RemovePolygonReferences_r( cm_node_t *node, cm_polygon_t *p ) {
	cm_polygonRef_t *pref;

	while( node ) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			if ( pref->p == p ) {
				pref->p = NULL;
				// [EN] Original note translated: "cannot return here because we can have links down the tree due to polygon merging".
				// [RU] Перевод исходного замечания: «здесь нельзя вернуться, потому что из-за слияния полигонов ссылки на него могут быть ниже по дереву».
				// cannot return here because we can have links down the tree due to polygon merging
				//return;
			}
		}
		// if leaf node
		if ( node->planeType == -1 ) {
			break;
		}
		// [EN] Plane type 0/1/2 selects X/Y/Z. Bounds entirely in front (min > planeDist) go to children[0]; entirely behind (max < planeDist) go to children[1]; straddling polygons can be linked in both subtrees, so recurse into children[1] and continue with children[0].
		// [RU] Тип плоскости 0/1/2 выбирает X/Y/Z. Габариты целиком спереди (min > planeDist) уходят в children[0]; целиком сзади (max < planeDist) — в children[1]; полигоны, пересекающие плоскость, могут быть в обоих поддеревьях, поэтому рекурсивно обрабатываем children[1] и продолжаем с children[0].
		if ( p->bounds[0][node->planeType] > node->planeDist ) {
			node = node->children[0];
		}
		else if ( p->bounds[1][node->planeType] < node->planeDist ) {
			node = node->children[1];
		}
		else {
			RemovePolygonReferences_r( node->children[1], p );
			node = node->children[0];
		}
	}
}

/*
================
idCollisionModelManagerLocal::RemoveBrushReferences_r
================
*/
/*
====================
[EN] RemoveBrushReferences_r: same idea as RemovePolygonReferences_r but for a brush b. Unlike polygons, brushes are never merged, so each brush is referenced at most once; therefore the function returns immediately after nulling the first matching reference.
     @param node [EN] current BSP node (start at the model head node).
                [RU] текущий узел BSP (начинать с корня модели).
     @param b [EN] brush whose references are being removed.
                [RU] браш, ссылки на который удаляются.
     @return [EN] none; [RU] ничего.
[RU] RemoveBrushReferences_r: то же, что RemovePolygonReferences_r, но для браша b. В отличие от полигонов браши не сливаются и имеют не более одной ссылки, поэтому функция сразу возвращается после обнуления первой подходящей ссылки.
====================
*/
// [EN] bref: current brush reference in the node's linked list.
// [RU] bref: текущая ссылка на браш в связном списке узла.
void idCollisionModelManagerLocal::RemoveBrushReferences_r( cm_node_t *node, cm_brush_t *b ) {
	cm_brushRef_t *bref;

	while( node ) {
		for ( bref = node->brushes; bref; bref = bref->next ) {
			if ( bref->b == b ) {
				bref->b = NULL;
				return;
			}
		}
		// if leaf node
		if ( node->planeType == -1 ) {
			break;
		}
		if ( b->bounds[0][node->planeType] > node->planeDist ) {
			node = node->children[0];
		}
		else if ( b->bounds[1][node->planeType] < node->planeDist ) {
			node = node->children[1];
		}
		else {
			RemoveBrushReferences_r( node->children[1], b );
			node = node->children[0];
		}
	}
}

/*
================
idCollisionModelManagerLocal::FreeNode
================
*/
/*
====================
[EN] FreeNode: intentionally empty. BSP nodes are carved out of contiguous allocation blocks (model->nodeBlocks, see AllocNode) and the whole blocks are released later in FreeModel; individual nodes must not be freed here.
     @param node [EN] node that is being "freed" (unused).
                [RU] узел, который «освобождается» (не используется).
     @return [EN] none; [RU] ничего.
[RU] FreeNode: намеренно пустая. Узлы BSP выделяются из непрерывных блоков (model->nodeBlocks, см. AllocNode), а целиком блоки освобождаются позже в FreeModel, поэтому отдельные узлы здесь освобождать нельзя.
====================
*/
// [EN] Original notes translated: "don't free the node here; the nodes are allocated in blocks which are freed when the model is freed".
// [RU] Перевод исходных замечаний: «не освобождаем узел здесь; узлы выделены блоками, которые освобождаются при освобождении модели».
void idCollisionModelManagerLocal::FreeNode( cm_node_t *node ) {
	// don't free the node here
	// the nodes are allocated in blocks which are freed when the model is freed
}

/*
================
idCollisionModelManagerLocal::FreePolygonReference
================
*/
/*
====================
[EN] FreePolygonReference: intentionally empty; polygon references also live in blocks (model->polygonRefBlocks, see AllocPolygonReference) that are freed as a whole in FreeModel.
     @param pref [EN] polygon reference being "freed" (unused).
                [RU] ссылка на полигон, которая «освобождается» (не используется).
     @return [EN] none; [RU] ничего.
[RU] FreePolygonReference: намеренно пустая; ссылки на полигоны тоже живут в блоках (model->polygonRefBlocks, см. AllocPolygonReference), освобождаемых целиком в FreeModel.
====================
*/
// [EN] Original notes translated: "don't free the polygon reference here; the polygon references are allocated in blocks which are freed when the model is freed".
// [RU] Перевод исходных замечаний: «не освобождаем ссылку на полигон здесь; ссылки на полигоны выделены блоками, которые освобождаются при освобождении модели».
void idCollisionModelManagerLocal::FreePolygonReference( cm_polygonRef_t *pref ) {
	// don't free the polygon reference here
	// the polygon references are allocated in blocks which are freed when the model is freed
}

/*
================
idCollisionModelManagerLocal::FreeBrushReference
================
*/
/*
====================
[EN] FreeBrushReference: intentionally empty; brush references are allocated in blocks (model->brushRefBlocks) freed in FreeModel.
     @param bref [EN] brush reference being "freed" (unused).
                [RU] ссылка на браш, которая «освобождается» (не используется).
     @return [EN] none; [RU] ничего.
[RU] FreeBrushReference: намеренно пустая; ссылки на браши выделяются блоками (model->brushRefBlocks), освобождаемыми в FreeModel.
====================
*/
// [EN] Original notes translated: "don't free the brush reference here; the brush references are allocated in blocks which are freed when the model is freed".
// [RU] Перевод исходных замечаний: «не освобождаем ссылку на браш здесь; ссылки на браши выделены блоками, которые освобождаются при освобождении модели».
void idCollisionModelManagerLocal::FreeBrushReference( cm_brushRef_t *bref ) {
	// don't free the brush reference here
	// the brush references are allocated in blocks which are freed when the model is freed
}

/*
================
idCollisionModelManagerLocal::FreePolygon
================
*/
/*
====================
[EN] FreePolygon: accounts for removing one polygon: decrements model->numPolygons and subtracts its variable-sized footprint from model->polygonMemory. The memory itself is released only when the polygon was allocated individually (model->polygonBlock == NULL); polygons allocated inside a .cm-loading arena block stay in that block until FreeModel frees the whole block. Original quirk: if a model has a polygonBlock but the block ran out and AllocPolygon fell back to Mem_Alloc, that individual allocation is not freed here (because only polygonBlock == NULL triggers Mem_Free).
     @param model [EN] model owning the polygon (statistics are updated).
                [RU] модель-владелец полигона (обновляется статистика).
     @param poly [EN] polygon being removed from the model.
                [RU] удаляемый полигон.
     @return [EN] none; [RU] ничего.
[RU] FreePolygon: учитывает удаление одного полигона: уменьшает model->numPolygons и вычитает его размер переменной длины из model->polygonMemory. Память освобождается только если полигон выделялся отдельно (model->polygonBlock == NULL); полигоны из арены .cm остаются в блоке до освобождения блока в FreeModel. Особенность оригинала: если блок polygonBlock существует, но исчерпан и AllocPolygon выделил полигон через Mem_Alloc, такая отдельная аллокация здесь не освобождается (Mem_Free вызывается только при polygonBlock == NULL).
====================
*/
void idCollisionModelManagerLocal::FreePolygon( cm_model_t *model, cm_polygon_t *poly ) {
	model->numPolygons--;
	model->polygonMemory -= sizeof( cm_polygon_t ) + ( poly->numEdges - 1 ) * sizeof( poly->edges[0] );
	if ( model->polygonBlock == NULL ) {
		Mem_Free( poly );
	}
}

/*
================
idCollisionModelManagerLocal::FreeBrush
================
*/
/*
====================
[EN] FreeBrush: accounting counterpart of FreePolygon for a brush: decrements numBrushes and subtracts sizeof(cm_brush_t) + (numPlanes-1)*sizeof(idPlane) from model->brushMemory; frees the brush only if model->brushBlock == NULL (same arena/fallback quirk as FreePolygon).
     @param model [EN] model owning the brush.
                [RU] модель-владелец браша.
     @param brush [EN] brush being removed.
                [RU] удаляемый браш.
     @return [EN] none; [RU] ничего.
[RU] FreeBrush: аналог FreePolygon для браша: уменьшает numBrushes и вычитает sizeof(cm_brush_t) + (numPlanes-1)*sizeof(idPlane) из model->brushMemory; освобождает браш только при model->brushBlock == NULL (та же особенность арены, что и в FreePolygon).
====================
*/
void idCollisionModelManagerLocal::FreeBrush( cm_model_t *model, cm_brush_t *brush ) {
	model->numBrushes--;
	model->brushMemory -= sizeof( cm_brush_t ) + ( brush->numPlanes - 1 ) * sizeof( brush->planes[0] );
	if ( model->brushBlock == NULL ) {
		Mem_Free( brush );
	}
}

/*
================
idCollisionModelManagerLocal::FreeTree_r
================
*/
/*
====================
[EN] FreeTree_r: recursively tears down the BSP subtree rooted at node (headNode is the model root and is passed down so references can be cleared across the whole tree). For every polygon reference in the node: if it points to a real polygon p, RemovePolygonReferences_r(headNode,p) nulls all other references to p in the tree and FreePolygon(model,p) frees/accounts it; then the reference itself is popped and passed to FreePolygonReference. Brushes are handled identically. Finally if the node is internal (planeType != -1) both children are freed and nulled; FreeNode(node) is called.
     @param model [EN] model being destroyed.
                [RU] уничтожаемая модель.
     @param headNode [EN] root of the BSP tree (constant during recursion).
                [RU] корень BSP-дерева (не меняется при рекурсии).
     @param node [EN] current subtree node.
                [RU] текущий узел поддерева.
     @return [EN] none; [RU] ничего.
[RU] FreeTree_r: рекурсивно разрушает поддерево BSP с корнем node (headNode — корень модели, передаётся вниз, чтобы обнулять ссылки по всему дереву). Для каждой ссылки на полигон в узле: если она указывает на реальный полигон p, RemovePolygonReferences_r(headNode,p) обнуляет все остальные ссылки на p в дереве, а FreePolygon(model,p) освобождает/учитывает его; затем ссылка удаляется из списка и передаётся в FreePolygonReference. Браши обрабатываются так же. Наконец, если узел внутренний (planeType != -1), оба потомка освобождаются и обнуляются; вызывается FreeNode(node).
====================
*/
// [EN] pref: current polygon reference being popped; p: polygon it points to (may be NULL if already nulled by an earlier duplicate reference); bref: current brush reference; b: brush it points to (may be NULL).
// [RU] pref: текущая извлекаемая ссылка на полигон; p: полигон, на который она указывает (может быть NULL, если ссылку уже обнулила предыдущая дублирующая); bref: текущая ссылка на браш; b: браш, на который она указывает (может быть NULL).
void idCollisionModelManagerLocal::FreeTree_r( cm_model_t *model, cm_node_t *headNode, cm_node_t *node ) {
	cm_polygonRef_t *pref;
	cm_polygon_t *p;
	cm_brushRef_t *bref;
	cm_brush_t *b;

	// free all polygons at this node
	for ( pref = node->polygons; pref; pref = node->polygons ) {
		p = pref->p;
		if ( p ) {
			// remove all other references to this polygon
			RemovePolygonReferences_r( headNode, p );
			FreePolygon( model, p );
		}
		node->polygons = pref->next;
		FreePolygonReference( pref );
	}
	// free all brushes at this node
	for ( bref = node->brushes; bref; bref = node->brushes ) {
		b = bref->b;
		if ( b ) {
			// remove all other references to this brush
			RemoveBrushReferences_r( headNode, b );
			FreeBrush( model, b );
		}
		node->brushes = bref->next;
		FreeBrushReference( bref );
	}
	// recurse down the tree
	// [EN] An internal node is identified by planeType != -1 (planeType 0/1/2 = X/Y/Z split); leaf nodes hold only the polygon/brush lists already freed above.
	// [RU] Внутренний узел определяется по planeType != -1 (planeType 0/1/2 = разбиение по X/Y/Z); листья содержат только уже освобождённые списки полигонов/брашей.
	if ( node->planeType != -1 ) {
		FreeTree_r( model, headNode, node->children[0] );
		node->children[0] = NULL;
		FreeTree_r( model, headNode, node->children[1] );
		node->children[1] = NULL;
	}
	FreeNode( node );
}

/*
================
idCollisionModelManagerLocal::FreeModel
================
*/
/*
====================
[EN] FreeModel: destroys a complete collision model: frees the BSP tree contents (FreeTree_r), then every polygon-reference block, brush-reference block and node block from the model's linked lists, then the optional polygon/brush arenas (polygonBlock/brushBlock), the edge array, the vertex array and finally deletes the cm_model_t itself. The caller must remove/forget the pointer from its own array afterwards.
     @param model [EN] model to destroy (must not be used afterwards).
                [RU] уничтожаемая модель (после вызова использовать нельзя).
     @return [EN] none; [RU] ничего.
[RU] FreeModel: уничтожает коллизионную модель целиком: освобождает содержимое BSP-дерева (FreeTree_r), затем все блоки ссылок на полигоны, блоки ссылок на браши и блоки узлов из связных списков модели, затем необязательные арены полигонов/брашей (polygonBlock/brushBlock), массив рёбер, массив вершин и в конце удаляет сам cm_model_t. Вызывающий должен убрать/забыть указатель в своём массиве.
====================
*/
// [EN] polygonRefBlock / nextPolygonRefBlock: current and saved-next block of polygon references; brushRefBlock / nextBrushRefBlock: same for brush references; nodeBlock / nextNodeBlock: same for BSP node blocks. "next" is saved before Mem_Free because freeing invalidates the block memory.
// [RU] polygonRefBlock / nextPolygonRefBlock: текущий и сохранённый следующий блок ссылок на полигоны; brushRefBlock / nextBrushRefBlock: то же для ссылок на браши; nodeBlock / nextNodeBlock: то же для блоков узлов BSP. Поле "next" сохраняется до Mem_Free, так как после освобождения память блока недействительна.
void idCollisionModelManagerLocal::FreeModel( cm_model_t *model ) {
	cm_polygonRefBlock_t *polygonRefBlock, *nextPolygonRefBlock;
	cm_brushRefBlock_t *brushRefBlock, *nextBrushRefBlock;
	cm_nodeBlock_t *nodeBlock, *nextNodeBlock;

	// free the tree structure
	if ( model->node ) {
		FreeTree_r( model, model->node, model->node );
	}
	// free blocks with polygon references
	for ( polygonRefBlock = model->polygonRefBlocks; polygonRefBlock; polygonRefBlock = nextPolygonRefBlock ) {
		nextPolygonRefBlock = polygonRefBlock->next;
		Mem_Free( polygonRefBlock );
	}
	// free blocks with brush references
	for ( brushRefBlock = model->brushRefBlocks; brushRefBlock; brushRefBlock = nextBrushRefBlock ) {
		nextBrushRefBlock = brushRefBlock->next;
		Mem_Free( brushRefBlock );
	}
	// free blocks with nodes
	for ( nodeBlock = model->nodeBlocks; nodeBlock; nodeBlock = nextNodeBlock ) {
		nextNodeBlock = nodeBlock->next;
		Mem_Free( nodeBlock );
	}
	// free block allocated polygons
	Mem_Free( model->polygonBlock );
	// free block allocated brushes
	Mem_Free( model->brushBlock );
	// free edges
	Mem_Free( model->edges );
	// free vertices
	Mem_Free( model->vertices );
	// free the model
	delete model;
}

/*
================
idCollisionModelManagerLocal::FreeMap
================
*/
/*
====================
[EN] FreeMap: releases the whole collision map loaded by LoadMap: frees every model in models[0..maxModels-1] (skipping NULL slots), destroys the trace-model temporary structure and its slot (FreeTrmModelStructure), frees the models pointer array, resets all manager fields via Clear() and finally deletes the hash tables/scratch lists via ShutdownHash(). If nothing was marked as loaded, it only calls Clear() and returns early (original behaviour: in that path ShutdownHash() is not called, which is harmless only because LoadMap calls ShutdownHash() at its end).
     @return [EN] none; [RU] ничего.
[RU] FreeMap: освобождает всю коллизионную карту, загруженную LoadMap: освобождает все модели models[0..maxModels-1] (пропуская NULL), уничтожает временную структуру модели трассировки и её слот (FreeTrmModelStructure), освобождает массив указателей models, сбрасывает поля менеджера через Clear() и в конце удаляет хэш-таблицы/вспомогательные списки через ShutdownHash(). Если карта не была помечена загруженной, функция только вызывает Clear() и выходит (особенность оригинала: в этом пути ShutdownHash() не вызывается, что безопасно лишь потому, что LoadMap сам вызывает ShutdownHash() в конце).
====================
*/
// [EN] i: model slot index in the models array.
// [RU] i: индекс слота в массиве моделей.
void idCollisionModelManagerLocal::FreeMap( void ) {
	int i;

	if ( !loaded ) {
		Clear();
		return;
	}

	for ( i = 0; i < maxModels; i++ ) {
		if ( !models[i] ) {
			continue;
		}
		FreeModel( models[i] );
	}

	FreeTrmModelStructure();

	Mem_Free( models );

	Clear();

	ShutdownHash();
}

/*
================
idCollisionModelManagerLocal::FreeTrmModelStructure
================
*/
/*
====================
[EN] FreeTrmModelStructure: frees the reusable trace-model collision structure stored in the extra slot models[MAX_SUBMODELS] (created by SetupTrmModelStructure). It frees every pre-allocated trace-model polygon (trmPolygons[i]->p) and the single position-test brush (trmBrushes[0]->b), then clears the node's polygon/brush lists (so FreeTree_r will not double-free them through the references) and destroys the model with FreeModel. Returns early if the slot is empty. Original quirks: it does not null models[MAX_SUBMODELS] (dangling slot until the array is freed in FreeMap), and it assumes all MAX_TRACEMODEL_POLYS entries of trmPolygons[] are valid.
     @return [EN] none; [RU] ничего.
[RU] FreeTrmModelStructure: освобождает переиспользуемую структуру столкновений модели трассировки в дополнительном слоте models[MAX_SUBMODELS] (создана в SetupTrmModelStructure). Освобождает все заранее созданные полигоны модели трассировки (trmPolygons[i]->p) и единственный браш для проверки позиции (trmBrushes[0]->b), затем очищает списки полигонов/брашей узла (чтобы FreeTree_r не освободил их повторно через ссылки) и уничтожает модель через FreeModel. Если слот пуст — выходит сразу. Особенности оригинала: models[MAX_SUBMODELS] не обнуляется (висячий слот до освобождения массива в FreeMap), и предполагается, что все MAX_TRACEMODEL_POLYS элементов trmPolygons[] корректны.
====================
*/
// [EN] i: index over the fixed trace-model polygon slots (MAX_TRACEMODEL_POLYS = 16).
// [RU] i: индекс по фиксированным слотам полигонов модели трассировки (MAX_TRACEMODEL_POLYS = 16).
void idCollisionModelManagerLocal::FreeTrmModelStructure( void ) {
	int i;

	assert( models );
	if ( !models[MAX_SUBMODELS] ) {
		return;
	}

	for ( i = 0; i < MAX_TRACEMODEL_POLYS; i++ ) {
		FreePolygon( models[MAX_SUBMODELS], trmPolygons[i]->p );
	}
	FreeBrush( models[MAX_SUBMODELS], trmBrushes[0]->b );

	models[MAX_SUBMODELS]->node->polygons = NULL;
	models[MAX_SUBMODELS]->node->brushes = NULL;
	FreeModel( models[MAX_SUBMODELS] );
}


// [EN] Section: edge normals. Each collision edge stores one "normal" used by the trace code to push the trace model away from the edge; it is derived from the planes of the polygons sharing the edge.
// [RU] Раздел: нормали рёбер. Каждое ребро коллизионной модели хранит одну «нормаль», по которой трассировка отталкивает модель трассировки от ребра; она выводится из плоскостей полигонов, использующих ребро.
/*
===============================================================================

Edge normals

===============================================================================
*/

/*
================
idCollisionModelManagerLocal::CalculateEdgeNormals
================
*/
// [EN] SHARP_EDGE_DOT: cosine threshold (-0.7, about 134 degrees between plane normals) below which two faces meeting at an edge are treated as a "sharp" edge; for sharp edges CalculateEdgeNormals builds a long bisector-style normal pointing outside both polygons and counts the edge in model->numSharpEdges.
// [RU] SHARP_EDGE_DOT: порог косинуса (-0.7, около 134 градусов между нормалями плоскостей), ниже которого две грани, сходящиеся в ребре, считаются «острым» ребром; для острых рёбер CalculateEdgeNormals строит длинную нормаль-биссектрису наружу обоих полигонов и учитывает ребро в model->numSharpEdges.
#define SHARP_EDGE_DOT	-0.7f

/*
====================
[EN] CalculateEdgeNormals: computes cm_edge_t::normal for every edge of the model by walking the BSP tree (iterative for child[0], recursive for child[1]) and visiting each polygon once per pass (checkcount == checkCount). For an edge whose normal is still zero: if only one polygon uses it, normal = polygon normal x edge direction (normalized, pointing outward from the face); otherwise (two users) it takes this polygon's plane normal, to be blended when the other polygon is visited. If the edge already has a normal from the neighbouring polygon: dot = existing normal . this plane normal; for a sharp edge (dot < SHARP_EDGE_DOT) it forms a long normal pointing outside both polygons using cross products with the edge direction and rescales it by (0.5/(0.5+0.5*SHARP_EDGE_DOT)) / length, incrementing model->numSharpEdges; for a normal edge it stores s*(n1+n2) with s = 0.5/(0.5+0.5*dot), i.e. a normalized average weighted so the result is unit length along the bisector. Original quirk: numSharpEdges counts sharp blending events (per polygon pair), not necessarily unique edges. Direction quirks are kept as in the original.
     @param model [EN] model whose edges are being updated.
                [RU] модель, рёбра которой обновляются.
     @param node [EN] current BSP node (start at model->node).
                [RU] текущий узел BSP (начинать с model->node).
     @return [EN] none; [RU] ничего.
[RU] CalculateEdgeNormals: вычисляет cm_edge_t::normal для каждого ребра модели, обходя BSP-дерево (итеративно child[0], рекурсивно child[1]) и посещая каждый полигон не более раза за проход (checkcount == checkCount). Если нормаль ребра ещё нулевая: при одном пользователе normal = нормаль полигона x направление ребра (с нормировкой, наружу от грани); при двух пользователях берётся нормаль плоскости этого полигона, которая будет смешана при обработке соседнего полигона. Если нормаль уже задана соседним полигоном: dot = существующая нормаль . нормаль этой плоскости; для острого ребра (dot < SHARP_EDGE_DOT) строится длинная нормаль наружу обоих полигонов через векторные произведения с направлением ребра и масштабируется на (0.5/(0.5+0.5*SHARP_EDGE_DOT)) / длину, при этом увеличивается model->numSharpEdges; для обычного ребра записывается s*(n1+n2), где s = 0.5/(0.5+0.5*dot), то есть нормированная средняя, дающая единичную длину по биссектрисе. Особенность оригинала: numSharpEdges считает события острого смешивания (по паре полигонов), а не обязательно уникальные рёбра. Знаки направлений сохранены как в оригинале.
====================
*/
// [EN] pref: current polygon reference; p: polygon being processed; edge: edge record of the current polygon edge; dot: cosine between the accumulated edge normal and the current plane normal; s: scaling factor that normalizes the blended normal; i: index over the polygon's edges; edgeNum: signed edge index (sign = traversal direction); dir: edge direction vector used for cross products.
// [RU] pref: текущая ссылка на полигон; p: обрабатываемый полигон; edge: запись ребра текущего ребра полигона; dot: косинус между накопленной нормалью ребра и нормалью текущей плоскости; s: масштабный коэффициент, нормирующий смешанную нормаль; i: индекс по рёбрам полигона; edgeNum: знаковый индекс ребра (знак = направление обхода); dir: вектор направления ребра для векторных произведений.
void idCollisionModelManagerLocal::CalculateEdgeNormals( cm_model_t *model, cm_node_t *node ) {
	cm_polygonRef_t *pref;
	cm_polygon_t *p;
	cm_edge_t *edge;
	float dot, s;
	int i, edgeNum;
	idVec3 dir;

	while( 1 ) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			p = pref->p;
			// if we checked this polygon already
			// [EN] checkcount dedupe: a polygon can be linked at several nodes/subtrees after merging, so process it only once in this pass.
			// [RU] Защита через checkcount: после слияния полигон может быть привязан к нескольким узлам/поддеревьям, поэтому обрабатываем его только один раз за проход.
			if ( p->checkcount == checkCount ) {
				continue;
			}
			p->checkcount = checkCount;

			for ( i = 0; i < p->numEdges; i++ ) {
				edgeNum = p->edges[i];
				edge = model->edges + abs( edgeNum );
				// [EN] Zero normal means this is the first polygon touching the edge in this pass. Single user: derive a perpendicular normal as planeNormal x edgeDir. Two users: temporarily use this polygon's plane normal; when the other polygon is processed dot with its plane normal selects the averaging or the sharp-edge branch.
				// [RU] Нулевая нормаль означает, что это первый полигон, коснувшийся ребра в этом проходе. Один пользователь: нормаль перпендикулярна плоскости и ребру, planeNormal x edgeDir. Два пользователя: временно берём нормаль плоскости этого полигона; когда обработается соседний полигон, скалярное произведение с его нормалью выберет ветку усреднения или острого ребра.
				if ( edge->normal[0] == 0.0f && edge->normal[1] == 0.0f && edge->normal[2] == 0.0f ) {
					// if the edge is only used by this polygon
					if ( edge->numUsers == 1 ) {
						// [EN] Original quirk kept: the two endpoints are chosen with boolean index expressions vertexNum[edgeNum < 0] and vertexNum[edgeNum > 0], so for a positive edge dir is vertex[1] - vertex[0] and for a negative edge it is vertex[0] - vertex[1] - always opposite to the traversal direction. The resulting normal sign is what the original trace code expects; do not "fix" it.
						// [RU] Особенность оригинала сохранена: концы выбираются булевыми индексами vertexNum[edgeNum < 0] и vertexNum[edgeNum > 0], поэтому для положительного ребра dir = vertex[1] - vertex[0], а для отрицательного — vertex[0] - vertex[1], то есть всегда противоположен направлению обхода. Знак получившейся нормали — тот, которого ожидает оригинальный код трассировки; не «исправляйте» это.
						dir = model->vertices[ edge->vertexNum[edgeNum < 0]].p - model->vertices[ edge->vertexNum[edgeNum > 0]].p;
						edge->normal = p->plane.Normal().Cross( dir );
						edge->normal.Normalize();
					} else {
						// the edge is used by more than one polygon
						edge->normal = p->plane.Normal();
					}
				} else {
					dot = edge->normal * p->plane.Normal();
					// if the two planes make a very sharp edge
					// [EN] Sharp edge: the two plane normals point strongly away from each other (dot < -0.7 means the angle between them exceeds ~134 degrees). The code builds a long normal pointing outside both polygons as n1 x dir + n2 x (-dir) and rescales it to a length derived from SHARP_EDGE_DOT; numSharpEdges is incremented on every such blend, so it counts sharp blending events rather than unique edges.
					// [RU] Острое ребро: нормали плоскостей сильно расходятся (dot < -0.7 означает угол между ними больше ~134 градусов). Код строит длинную нормаль наружу обоих полигонов как n1 x dir + n2 x (-dir) и перемасштабирует её под длину, определяемую SHARP_EDGE_DOT; numSharpEdges увеличивается при каждом таком смешивании, то есть считает события смешивания, а не уникальные рёбра.
					if ( dot < SHARP_EDGE_DOT ) {
						// max length normal pointing outside both polygons
						dir = model->vertices[ edge->vertexNum[edgeNum > 0]].p - model->vertices[ edge->vertexNum[edgeNum < 0]].p;
						edge->normal = edge->normal.Cross( dir ) + p->plane.Normal().Cross( -dir );
						edge->normal *= ( 0.5f / ( 0.5f + 0.5f * SHARP_EDGE_DOT ) ) / edge->normal.Length();
						model->numSharpEdges++;
					} else {
						// [EN] Regular edge: normalized average of the two plane normals, s = 0.5/(0.5+0.5*dot) compensates the length shrink when the normals differ.
						// [RU] Обычное ребро: нормированная средняя двух нормалей плоскостей; s = 0.5/(0.5+0.5*dot) компенсирует укорочение суммы, когда нормали не совпадают.
						s = 0.5f / ( 0.5f + 0.5f * dot );
						edge->normal = s * ( edge->normal + p->plane.Normal() );
					}
				}
			}
		}
		// if leaf node
		if ( node->planeType == -1 ) {
			break;
		}
		CalculateEdgeNormals( model, node->children[1] );
		node = node->children[0];
	}
}

// [EN] Section: allocating collision model structures and converting a trace model (simple convex shape used for movement) into the shared temporary collision model. Trace models (item boxes, player/corpse bounds, etc.) are rebuilt on the fly in the last model slot models[MAX_SUBMODELS].
// [RU] Раздел: выделение структур коллизионной модели и преобразование модели трассировки (простой выпуклой формы для перемещения) во временную общую коллизионную модель. Модели трассировки (ящики предметов, габариты игрока/трупов и т.п.) перестраиваются «на лету» в последнем слоте models[MAX_SUBMODELS].
/*
===============================================================================

Trace model to general collision model

===============================================================================
*/

/*
================
idCollisionModelManagerLocal::AllocModel
================
*/
/*
====================
[EN] AllocModel: allocates a fresh zeroed cm_model_t with operator new and initialises it to an empty model: contents 0, not convex, no vertices/edges/tree/blocks, all counters and memory statistics zero. The caller is responsible for eventually freeing it with FreeModel (and for putting it into the manager's models array).
     @return [EN] pointer to the new empty model (never NULL; allocation aborts on out-of-memory in idlib).
             [RU] указатель на новую пустую модель (никогда не NULL; при нехватке памяти idlib аварийно завершает работу).
[RU] AllocModel: выделяет новую обнулённую cm_model_t через operator new и инициализирует её пустой моделью: contents 0, не выпуклая, нет вершин/рёбер/дерева/блоков, все счётчики и статистика памяти равны нулю. Вызывающий сам отвечает за последующее освобождение через FreeModel (и за помещение модели в массив models менеджера).
====================
*/
// [EN] model: the newly allocated model being initialised.
// [RU] model: новая выделенная модель, которую инициализируем.
cm_model_t *idCollisionModelManagerLocal::AllocModel( void ) {
	cm_model_t *model;

	model = new cm_model_t;
	model->contents = 0;
	model->isConvex = false;
	model->maxVertices = 0;
	model->numVertices = 0;
	model->vertices = NULL;
	model->maxEdges = 0;
	model->numEdges = 0;
	model->edges= NULL;
	model->node = NULL;
	model->nodeBlocks = NULL;
	model->polygonRefBlocks = NULL;
	model->brushRefBlocks = NULL;
	model->polygonBlock = NULL;
	model->brushBlock = NULL;
	model->numPolygons = model->polygonMemory =
	model->numBrushes = model->brushMemory =
	model->numNodes = model->numBrushRefs =
	model->numPolygonRefs = model->numInternalEdges =
	model->numSharpEdges = model->numRemovedPolys =
	model->numMergedPolys = model->usedMemory = 0;

	return model;
}

/*
================
idCollisionModelManagerLocal::AllocNode
================
*/
/*
====================
[EN] AllocNode: returns one cm_node_t from a pool of contiguous blocks belonging to the model. If the current block list is empty or its free list (stored in the node's parent field while the node is free) is exhausted, a new block of blockSize nodes is allocated with Mem_ClearedAlloc and its nodes are chained via parent. Then the head node is popped: model->nodeBlocks->nextNode is advanced to node->parent and node->parent is set to NULL. The caller initialises the rest of the node fields (planeType, children, lists; for recycled nodes those fields may contain old data unless cleared).
     @param model [EN] model that owns the node pool.
                [RU] модель, которой принадлежит пул узлов.
     @param blockSize [EN] number of nodes to allocate when a new block is needed (NODE_BLOCK_SIZE_SMALL/LARGE).
                    [RU] число узлов в новом блоке, когда требуется выделение (NODE_BLOCK_SIZE_SMALL/LARGE).
     @return [EN] pointer to the allocated node; [RU] указатель на выделенный узел.
[RU] AllocNode: возвращает один cm_node_t из пула непрерывных блоков модели. Если список блоков пуст или свободный список текущего блока (хранится в поле parent, пока узел свободен) исчерпан, выделяется новый блок из blockSize узлов через Mem_ClearedAlloc и узлы связываются через parent. Затем головной узел извлекается: model->nodeBlocks->nextNode сдвигается на node->parent, а node->parent обнуляется. Остальные поля узла инициализирует вызывающий (planeType, children, списки; у переиспользованных узлов там могут остаться старые данные, если их не очистить).
====================
*/
// [EN] i: loop counter building the free chain inside a fresh block; node: current/result node; nodeBlock: header of the block being allocated. Layout: [cm_nodeBlock_t header][blockSize cm_node_t nodes]. While a node is free its parent field acts as the "next free node" link (original reuse of the parent field).
// [RU] i: счётчик построения цепочки свободных узлов в новом блоке; node: текущий/возвращаемый узел; nodeBlock: заголовок выделяемого блока. Раскладка: [заголовок cm_nodeBlock_t][blockSize узлов cm_node_t]. Пока узел свободен, его поле parent служит ссылкой на «следующий свободный узел» (оригинальное переиспользование поля parent).
cm_node_t *idCollisionModelManagerLocal::AllocNode( cm_model_t *model, int blockSize ) {
	int i;
	cm_node_t *node;
	cm_nodeBlock_t *nodeBlock;

	if ( !model->nodeBlocks || !model->nodeBlocks->nextNode ) {
		nodeBlock = (cm_nodeBlock_t *) Mem_ClearedAlloc( sizeof( cm_nodeBlock_t ) + blockSize * sizeof(cm_node_t) );
		nodeBlock->nextNode = (cm_node_t *) ( ( (byte *) nodeBlock ) + sizeof( cm_nodeBlock_t ) );
		nodeBlock->next = model->nodeBlocks;
		model->nodeBlocks = nodeBlock;
		node = nodeBlock->nextNode;
		for ( i = 0; i < blockSize - 1; i++ ) {
			node->parent = node + 1;
			node = node->parent;
		}
		node->parent = NULL;
	}

	node = model->nodeBlocks->nextNode;
	model->nodeBlocks->nextNode = node->parent;
	node->parent = NULL;

	return node;
}

/*
================
idCollisionModelManagerLocal::AllocPolygonReference
================
*/
/*
====================
[EN] AllocPolygonReference: allocates one cm_polygonRef_t from the per-model block list model->polygonRefBlocks (contrast with node blocks, the blocks here are allocated with Mem_Alloc, not zeroed, and the free chain is stored in the reference's own "next" field). When the block list is empty or the current free list is exhausted a new block of blockSize references is placed in front of the list, its references are chained via next, and the head reference is popped and returned. Caller fills pref->p and links it into a node list.
     @param model [EN] model owning the reference pool.
                [RU] модель, которой принадлежит пул ссылок.
     @param blockSize [EN] number of references per new block (REFERENCE_BLOCK_SIZE_SMALL/LARGE).
                    [RU] число ссылок в новом блоке (REFERENCE_BLOCK_SIZE_SMALL/LARGE).
     @return [EN] pointer to a free polygon reference; [RU] указатель на свободную ссылку на полигон.
[RU] AllocPolygonReference: выделяет один cm_polygonRef_t из списка блоков модели model->polygonRefBlocks (в отличие от блоков узлов, здесь блоки выделяются через Mem_Alloc без обнуления, а цепочка свободных элементов хранится в поле next самой ссылки). Когда список блоков пуст или свободных элементов в текущем блоке нет, новый блок из blockSize ссылок вставляется в начало списка, ссылки связываются через next, и головная ссылка извлекается. Вызывающий заполняет pref->p и вставляет ссылку в список узла.
====================
*/
// [EN] i: loop counter over the new block; pref: current/result reference; prefBlock: header of the newly allocated block.
// [RU] i: счётчик по новому блоку; pref: текущая/возвращаемая ссылка; prefBlock: заголовок выделенного блока.
cm_polygonRef_t *idCollisionModelManagerLocal::AllocPolygonReference( cm_model_t *model, int blockSize ) {
	int i;
	cm_polygonRef_t *pref;
	cm_polygonRefBlock_t *prefBlock;

	if ( !model->polygonRefBlocks || !model->polygonRefBlocks->nextRef ) {
		prefBlock = (cm_polygonRefBlock_t *) Mem_Alloc( sizeof( cm_polygonRefBlock_t ) + blockSize * sizeof(cm_polygonRef_t) );
		prefBlock->nextRef = (cm_polygonRef_t *) ( ( (byte *) prefBlock ) + sizeof( cm_polygonRefBlock_t ) );
		prefBlock->next = model->polygonRefBlocks;
		model->polygonRefBlocks = prefBlock;
		pref = prefBlock->nextRef;
		for ( i = 0; i < blockSize - 1; i++ ) {
			pref->next = pref + 1;
			pref = pref->next;
		}
		pref->next = NULL;
	}

	pref = model->polygonRefBlocks->nextRef;
	model->polygonRefBlocks->nextRef = pref->next;

	return pref;
}

/*
================
idCollisionModelManagerLocal::AllocBrushReference
================
*/
/*
====================
[EN] AllocBrushReference: exact counterpart of AllocPolygonReference for cm_brushRef_t entries stored in model->brushRefBlocks; allocates a block of blockSize references with Mem_Alloc when needed, chains them via next, pops and returns the head entry.
     @param model [EN] model owning the brush-reference pool.
                [RU] модель, которой принадлежит пул ссылок на браши.
     @param blockSize [EN] number of references per new block (REFERENCE_BLOCK_SIZE_SMALL/LARGE).
                    [RU] число ссылок в новом блоке (REFERENCE_BLOCK_SIZE_SMALL/LARGE).
     @return [EN] pointer to a free brush reference; [RU] указатель на свободную ссылку на браш.
[RU] AllocBrushReference: точный аналог AllocPolygonReference для элементов cm_brushRef_t из model->brushRefBlocks; при необходимости выделяет блок из blockSize ссылок через Mem_Alloc, связывает их через next, извлекает и возвращает головной элемент.
====================
*/
// [EN] i: loop counter over the new block; bref: current/result reference; brefBlock: header of the newly allocated block.
// [RU] i: счётчик по новому блоку; bref: текущая/возвращаемая ссылка; brefBlock: заголовок выделенного блока.
cm_brushRef_t *idCollisionModelManagerLocal::AllocBrushReference( cm_model_t *model, int blockSize ) {
	int i;
	cm_brushRef_t *bref;
	cm_brushRefBlock_t *brefBlock;

	if ( !model->brushRefBlocks || !model->brushRefBlocks->nextRef ) {
		brefBlock = (cm_brushRefBlock_t *) Mem_Alloc( sizeof(cm_brushRefBlock_t) + blockSize * sizeof(cm_brushRef_t) );
		brefBlock->nextRef = (cm_brushRef_t *) ( ( (byte *) brefBlock ) + sizeof(cm_brushRefBlock_t) );
		brefBlock->next = model->brushRefBlocks;
		model->brushRefBlocks = brefBlock;
		bref = brefBlock->nextRef;
		for ( i = 0; i < blockSize - 1; i++ ) {
			bref->next = bref + 1;
			bref = bref->next;
		}
		bref->next = NULL;
	}

	bref = model->brushRefBlocks->nextRef;
	model->brushRefBlocks->nextRef = bref->next;

	return bref;
}

/*
================
idCollisionModelManagerLocal::AllocPolygon
================
*/
/*
====================
[EN] AllocPolygon: allocates space for a polygon with numEdges edge indices. cm_polygon_t already contains edges[1], so the size is sizeof(cm_polygon_t) + (numEdges-1)*sizeof(edges[0]). Updates model->numPolygons and model->polygonMemory. If the model has a polygon arena (model->polygonBlock, set up when loading a .cm file in CollisionModel_files.cpp) with enough remaining bytes, the polygon is carved from it; otherwise it is allocated individually with Mem_Alloc (always the case while building a map in this file). Fields are NOT initialised here - the caller fills them.
     @param model [EN] owning model (statistics and optional arena).
                [RU] модель-владелец (статистика и необязательная арена).
     @param numEdges [EN] number of edges the polygon will have (at least 1).
                    [RU] число рёбер полигона (не меньше 1).
     @return [EN] pointer to uninitialised polygon storage; [RU] указатель на неинициализированную память полигона.
[RU] AllocPolygon: выделяет память под полигон с numEdges индексами рёбер. cm_polygon_t уже содержит edges[1], поэтому размер равен sizeof(cm_polygon_t) + (numEdges-1)*sizeof(edges[0]). Обновляет model->numPolygons и model->polygonMemory. Если у модели есть арена полигонов (model->polygonBlock, создаётся при загрузке .cm в CollisionModel_files.cpp) с достаточным остатком байт, полигон вырезается из неё; иначе выделяется отдельно через Mem_Alloc (так всегда происходит при построении карты в этом файле). Поля здесь НЕ инициализируются — это делает вызывающий.
====================
*/
// [EN] poly: resulting polygon pointer; size: exact byte size of this variable-length polygon.
// [RU] poly: результирующий указатель на полигон; size: точный размер полигона в байтах.
cm_polygon_t *idCollisionModelManagerLocal::AllocPolygon( cm_model_t *model, int numEdges ) {
	cm_polygon_t *poly;
	int size;

	size = sizeof( cm_polygon_t ) + ( numEdges - 1 ) * sizeof( poly->edges[0] );
	model->numPolygons++;
	model->polygonMemory += size;
	if ( model->polygonBlock && model->polygonBlock->bytesRemaining >= size ) {
		poly = (cm_polygon_t *) model->polygonBlock->next;
		model->polygonBlock->next += size;
		model->polygonBlock->bytesRemaining -= size;
	} else {
		poly = (cm_polygon_t *) Mem_Alloc( size );
	}
	return poly;
}

/*
================
idCollisionModelManagerLocal::AllocBrush
================
*/
/*
====================
[EN] AllocBrush: allocates storage for a brush with numPlanes planes; size = sizeof(cm_brush_t) + (numPlanes-1)*sizeof(planes[0]) because planes[1] is already part of cm_brush_t. Updates numBrushes/brushMemory, uses model->brushBlock arena when present and large enough, otherwise Mem_Alloc. Fields are left uninitialised for the caller.
     @param model [EN] owning model.
                [RU] модель-владелец.
     @param numPlanes [EN] number of bounding planes of the brush.
                    [RU] количество ограничивающих плоскостей браша.
     @return [EN] pointer to uninitialised brush storage; [RU] указатель на неинициализированную память браша.
[RU] AllocBrush: выделяет память под браш с numPlanes плоскостями; размер = sizeof(cm_brush_t) + (numPlanes-1)*sizeof(planes[0]), так как planes[1] уже входит в cm_brush_t. Обновляет numBrushes/brushMemory, использует арену model->brushBlock при наличии и достаточном размере, иначе Mem_Alloc. Поля остаются неинициализированными для вызывающего.
====================
*/
// [EN] brush: resulting brush pointer; size: exact byte size of this variable-length brush.
// [RU] brush: результирующий указатель на браш; size: точный размер браша в байтах.
cm_brush_t *idCollisionModelManagerLocal::AllocBrush( cm_model_t *model, int numPlanes ) {
	cm_brush_t *brush;
	int size;

	size = sizeof( cm_brush_t ) + ( numPlanes - 1 ) * sizeof( brush->planes[0] );
	model->numBrushes++;
	model->brushMemory += size;
	if ( model->brushBlock && model->brushBlock->bytesRemaining >= size ) {
		brush = (cm_brush_t *) model->brushBlock->next;
		model->brushBlock->next += size;
		model->brushBlock->bytesRemaining -= size;
	} else {
		brush = (cm_brush_t *) Mem_Alloc( size );
	}
	return brush;
}

/*
================
idCollisionModelManagerLocal::AddPolygonToNode
================
*/
/*
====================
[EN] AddPolygonToNode: allocates a polygon reference for polygon p and prepends it to the linked list node->polygons, incrementing model->numPolygonRefs. The block size passed to AllocPolygonReference is REFERENCE_BLOCK_SIZE_SMALL (8) while fewer than 8 references exist in the model and REFERENCE_BLOCK_SIZE_LARGE (256) afterwards. Original quirk: the choice is based on the total reference counter, not on the occupation of the current block.
     @param model [EN] model owning the reference and its counter.
                [RU] модель, которой принадлежат ссылка и её счётчик.
     @param node [EN] BSP node whose polygon list receives the reference.
                [RU] узел BSP, в список полигонов которого добавляется ссылка.
     @param p [EN] polygon to reference.
                [RU] полигон, на который создаётся ссылка.
     @return [EN] none; [RU] ничего.
[RU] AddPolygonToNode: выделяет ссылку на полигон p и вставляет её в начало связного списка node->polygons, увеличивая model->numPolygonRefs. В AllocPolygonReference передаётся REFERENCE_BLOCK_SIZE_SMALL (8), пока ссылок в модели меньше 8, и REFERENCE_BLOCK_SIZE_LARGE (256) после. Особенность оригинала: выбор опирается на общий счётчик ссылок, а не на заполненность текущего блока.
====================
*/
// [EN] pref: newly allocated polygon reference.
// [RU] pref: только что выделенная ссылка на полигон.
void idCollisionModelManagerLocal::AddPolygonToNode( cm_model_t *model, cm_node_t *node, cm_polygon_t *p ) {
	cm_polygonRef_t *pref;

	pref = AllocPolygonReference( model, model->numPolygonRefs < REFERENCE_BLOCK_SIZE_SMALL ? REFERENCE_BLOCK_SIZE_SMALL : REFERENCE_BLOCK_SIZE_LARGE );
	pref->p = p;
	pref->next = node->polygons;
	node->polygons = pref;
	model->numPolygonRefs++;
}

/*
================
idCollisionModelManagerLocal::AddBrushToNode
================
*/
/*
====================
[EN] AddBrushToNode: allocates a brush reference for brush b and prepends it to node->brushes, incrementing model->numBrushRefs; same small/large block-size choice based on total reference count as AddPolygonToNode.
     @param model [EN] model owning the reference and its counter.
                [RU] модель, которой принадлежат ссылка и её счётчик.
     @param node [EN] BSP node whose brush list receives the reference.
                [RU] узел BSP, в список брашей которого добавляется ссылка.
     @param b [EN] brush to reference.
                [RU] браш, на который создаётся ссылка.
     @return [EN] none; [RU] ничего.
[RU] AddBrushToNode: выделяет ссылку на браш b и вставляет её в начало списка node->brushes, увеличивая model->numBrushRefs; выбор малого/большого блока по общему счётчику ссылок, как в AddPolygonToNode.
====================
*/
// [EN] bref: newly allocated brush reference.
// [RU] bref: только что выделенная ссылка на браш.
void idCollisionModelManagerLocal::AddBrushToNode( cm_model_t *model, cm_node_t *node, cm_brush_t *b ) {
	cm_brushRef_t *bref;

	bref = AllocBrushReference( model, model->numBrushRefs < REFERENCE_BLOCK_SIZE_SMALL ? REFERENCE_BLOCK_SIZE_SMALL : REFERENCE_BLOCK_SIZE_LARGE );
	bref->b = b;
	bref->next = node->brushes;
	node->brushes = bref;
	model->numBrushRefs++;
}

/*
================
idCollisionModelManagerLocal::SetupTrmModelStructure
================
*/
/*
====================
[EN] SetupTrmModelStructure: builds the single reusable temporary collision model used for trace models into the extra slot models[MAX_SUBMODELS] (index MAX_SUBMODELS, one past the normal model slots). It creates one leaf node (planeType = -1), allocates cleared arrays for MAX_TRACEMODEL_VERTS (32) vertices and MAX_TRACEMODEL_EDGES+1 (33) edges (edge 0 is the dummy edge), loads the "_tracemodel" material (fatal error if missing), allocates MAX_TRACEMODEL_POLYS (16) polygon references each owning a polygon of MAX_TRACEMODEL_POLYEDGES (16) edges with bounds cleared, zero plane, checkcount 0, contents = -1 ("all contents") and the trace material, and allocates one brush reference owning a brush with room for MAX_TRACEMODEL_POLYS planes (contents = -1, bounds cleared, checkcount 0, numPlanes 0) used for the position test. Requires models array to exist (assert). Original quirks: the brush's material field is never initialised (AllocBrush uses Mem_Alloc, not cleared) and model statistics count the pre-allocated polygons/brushes via AllocPolygon/AllocBrush.
     @return [EN] none; [RU] ничего.
[RU] SetupTrmModelStructure: строит единственную переиспользуемую временную коллизионную модель для моделей трассировки в дополнительном слоте models[MAX_SUBMODELS] (индекс MAX_SUBMODELS, на один дальше обычных слотов). Создаёт один лист (planeType = -1), выделяет обнулённые массивы на MAX_TRACEMODEL_VERTS (32) вершин и MAX_TRACEMODEL_EDGES+1 (33) ребра (ребро 0 — фиктивное), загружает материал "_tracemodel" (фатальная ошибка, если его нет), выделяет MAX_TRACEMODEL_POLYS (16) ссылок, каждая со своим полигоном на MAX_TRACEMODEL_POLYEDGES (16) рёбер (bounds очищены, плоскость нулевая, checkcount 0, contents = -1 «всё содержимое», материал трассировки), и одну ссылку на браш с местом под MAX_TRACEMODEL_POLYS плоскостей (contents = -1, bounds очищены, checkcount 0, numPlanes 0) для проверки позиции. Требует существования массива models (assert). Особенности оригинала: поле material у браша не инициализируется (AllocBrush использует Mem_Alloc без обнуления), а статистика модели учитывает заранее созданные полигоны/браши через AllocPolygon/AllocBrush.
====================
*/
// [EN] i: loop index over the trace-model polygon slots; node: the single leaf node of the temporary structure; model: the temporary cm_model_t stored at models[MAX_SUBMODELS].
// [RU] i: индекс слота полигона модели трассировки; node: единственный лист временной структуры; model: временная cm_model_t, хранимая в models[MAX_SUBMODELS].
void idCollisionModelManagerLocal::SetupTrmModelStructure( void ) {
	int i;
	cm_node_t *node;
	cm_model_t *model;

	// setup model
	model = AllocModel();

	assert( models );
	models[MAX_SUBMODELS] = model;
	// create node to hold the collision data
	node = (cm_node_t *) AllocNode( model, 1 );
	node->planeType = -1;
	model->node = node;
	// allocate vertex and edge arrays
	model->numVertices = 0;
	model->maxVertices = MAX_TRACEMODEL_VERTS;
	model->vertices = (cm_vertex_t *) Mem_ClearedAlloc( model->maxVertices * sizeof(cm_vertex_t) );
	model->numEdges = 0;
	model->maxEdges = MAX_TRACEMODEL_EDGES+1;
	model->edges = (cm_edge_t *) Mem_ClearedAlloc( model->maxEdges * sizeof(cm_edge_t) );
	// create a material for the trace model polygons
	// [EN] All trace-model polygons use the special material "_tracemodel" (found without precaching); it is replaced per call in SetupTrmModel when a real material is supplied.
	// [RU] Все полигоны модели трассировки используют специальный материал "_tracemodel" (ищется без предзагрузки); SetupTrmModel подменяет его на реальный материал, если он передан.
	trmMaterial = declManager->FindMaterial( "_tracemodel", false );
	if ( !trmMaterial ) {
		common->FatalError( "_tracemodel material not found" );
	}

	// allocate polygons
	for ( i = 0; i < MAX_TRACEMODEL_POLYS; i++ ) {
		trmPolygons[i] = AllocPolygonReference( model, MAX_TRACEMODEL_POLYS );
		trmPolygons[i]->p = AllocPolygon( model, MAX_TRACEMODEL_POLYEDGES );
		trmPolygons[i]->p->bounds.Clear();
		trmPolygons[i]->p->plane.Zero();
		trmPolygons[i]->p->checkcount = 0;
		trmPolygons[i]->p->contents = -1;		// all contents
		trmPolygons[i]->p->material = trmMaterial;
		trmPolygons[i]->p->numEdges = 0;
	}
	// [EN] Brush used only for "position test" traces (e.g. can this point/shape exist here without moving): it is filled with the trace model's planes each time a convex trace model is set up.
	// [RU] Браш используется только для трассировки «проверка позиции» (можно ли этой точке/форме находиться здесь без движения): он заполняется плоскостями модели трассировки каждый раз при настройке выпуклой модели трассировки.
	// allocate brush for position test
	trmBrushes[0] = AllocBrushReference( model, 1 );
	trmBrushes[0]->b = AllocBrush( model, MAX_TRACEMODEL_POLYS );
	trmBrushes[0]->b->primitiveNum = 0;
	trmBrushes[0]->b->bounds.Clear();
	trmBrushes[0]->b->checkcount = 0;
	trmBrushes[0]->b->contents = -1;		// all contents
	trmBrushes[0]->b->numPlanes = 0;
}

/*
================
idCollisionModelManagerLocal::SetupTrmModel

Trace models (item boxes, etc) are converted to collision models on the fly, using the last model slot
as a reusable temporary buffer
================
*/
/*
====================
[EN] SetupTrmModel: converts a trace model (simple convex shape: box, cylinder, capsule, convex hull...) into the shared temporary collision model stored at models[MAX_SUBMODELS] and returns the special handle TRACE_MODEL_HANDLE (= MAX_SUBMODELS). The previous contents of that slot are discarded by simply clearing the node's polygon and brush lists (the pre-allocated polygon/brush objects are reused). If the trace model is invalid or has no polygons, the lists stay empty and the handle is still returned. Otherwise it copies vertices (sideSet = 0), edges starting at index 1 (leaving index 0 as dummy; copies vertex indices, normal, internal = false, sideSet = 0), copies each polygon's edges/plane/bounds/material into trmPolygons[i]->p and links it at the node, and if the trace model is convex fills trmBrushes[0]->b with the polygon planes and bounds and links that brush too. Finally stores trm.bounds and trm.isConvex in the temporary model. Original quirks: model->numPolygons is overwritten with trm.numPolys (statistics only), polygon checkcount is not reset, and the convex brush's material is not updated.
     @param trm [EN] trace model geometry supplied by the caller (already built by idTraceModel).
                [RU] геометрия модели трассировки от вызывающего (уже построена idTraceModel).
     @param material [EN] material assigned to the generated polygons (NULL means use trmMaterial, the "_tracemodel" material).
                    [RU] материал создаваемых полигонов (NULL означает использовать trmMaterial, материал "_tracemodel").
     @return [EN] TRACE_MODEL_HANDLE (MAX_SUBMODELS) - the handle of the shared temporary trace-model slot.
             [RU] TRACE_MODEL_HANDLE (MAX_SUBMODELS) — дескриптор общего временного слота модели трассировки.
[RU] SetupTrmModel: преобразует модель трассировки (простую выпуклую форму: коробку, цилиндр, капсулу, выпуклую оболочку...) во временную общую коллизионную модель в слоте models[MAX_SUBMODELS] и возвращает специальный дескриптор TRACE_MODEL_HANDLE (= MAX_SUBMODELS). Прежнее содержимое слота отбрасывается простой очисткой списков полигонов и брашей узла (заранее созданные объекты полигонов/браша переиспользуются). Если модель трассировки недопустима или не содержит полигонов, списки остаются пустыми, а дескриптор всё равно возвращается. Иначе копируются вершины (sideSet = 0), рёбра начиная с индекса 1 (индекс 0 остаётся фиктивным; копируются индексы вершин, нормаль, internal = false, sideSet = 0), для каждого полигона копируются рёбра/плоскость/габариты/материал в trmPolygons[i]->p, и полигон привязывается к узлу; если модель выпуклая, trmBrushes[0]->b заполняется плоскостями и габаритами полигонов и браш тоже привязывается. В конце в временную модель записываются trm.bounds и trm.isConvex. Особенности оригинала: model->numPolygons перезаписывается значением trm.numPolys (только статистика), checkcount полигонов не сбрасывается, материал выпуклого браша не обновляется.
====================
*/
// [EN] i/j: loop counters; vertex: destination vertex entry; edge: destination edge entry (from index 1); poly: destination polygon (trmPolygons[i]->p); model: the temporary model models[MAX_SUBMODELS]; trmVert/trmEdge/trmPoly: pointers into the source trace model arrays.
// [RU] i/j: счётчики циклов; vertex: заполняемая вершина; edge: заполняемое ребро (с индекса 1); poly: заполняемый полигон (trmPolygons[i]->p); model: временная модель models[MAX_SUBMODELS]; trmVert/trmEdge/trmPoly: указатели на массивы исходной модели трассировки.
cmHandle_t idCollisionModelManagerLocal::SetupTrmModel( const idTraceModel &trm, const idMaterial *material ) {
	int i, j;
	cm_vertex_t *vertex;
	cm_edge_t *edge;
	cm_polygon_t *poly;
	cm_model_t *model;
	const traceModelVert_t *trmVert;
	const traceModelEdge_t *trmEdge;
	const traceModelPoly_t *trmPoly;

	assert( models );

	if ( material == NULL ) {
		material = trmMaterial;
	}

	model = models[MAX_SUBMODELS];
	// [EN] Clearing the two list heads hides the previously registered trace model without freeing the pre-allocated polygon/brush objects, which are reused below.
	// [RU] Очистка двух голов списков «прячет» ранее зарегистрированную модель трассировки без освобождения заранее созданных полигонов/браша, которые переиспользуются ниже.
	model->node->brushes = NULL;
	model->node->polygons = NULL;
	// if not a valid trace model
	// [EN] Invalid/empty trace model: nothing more is copied, the caller still gets TRACE_MODEL_HANDLE pointing at the temporary slot with empty lists.
	// [RU] Недопустимая/пустая модель трассировки: больше ничего не копируется, вызывающий всё равно получает TRACE_MODEL_HANDLE на временный слот с пустыми списками.
	if ( trm.type == TRM_INVALID || !trm.numPolys ) {
		return TRACE_MODEL_HANDLE;
	}
	// vertices
	model->numVertices = trm.numVerts;
	vertex = model->vertices;
	trmVert = trm.verts;
	for ( i = 0; i < trm.numVerts; i++, vertex++, trmVert++ ) {
		vertex->p = *trmVert;
		vertex->sideSet = 0;
	}
	// edges
	model->numEdges = trm.numEdges;
	// [EN] Trace-model edges are 1-based: index 0 is a dummy entry, so copying starts at model->edges + 1 and trm.edges + 1.
	// [RU] Рёбра модели трассировки нумеруются с единицы: индекс 0 — фиктивный, поэтому копирование начинается с model->edges + 1 и trm.edges + 1.
	edge = model->edges + 1;
	trmEdge = trm.edges + 1;
	for ( i = 0; i < trm.numEdges; i++, edge++, trmEdge++ ) {
		edge->vertexNum[0] = trmEdge->v[0];
		edge->vertexNum[1] = trmEdge->v[1];
		edge->normal = trmEdge->normal;
		edge->internal = false;
		edge->sideSet = 0;
	}
	// polygons
	model->numPolygons = trm.numPolys;
	trmPoly = trm.polys;
	for ( i = 0; i < trm.numPolys; i++, trmPoly++ ) {
		poly = trmPolygons[i]->p;
		poly->numEdges = trmPoly->numEdges;
		for ( j = 0; j < trmPoly->numEdges; j++ ) {
			poly->edges[j] = trmPoly->edges[j];
		}
		// [EN] The polygon's plane is rebuilt from the trace model's packed normal + distance, and its bounds are copied; contents of the pre-allocated trace polygon stay -1 ("all contents").
		// [RU] Плоскость полигона восстанавливается из упакованных нормали и расстояния модели трассировки, габариты копируются; contents заранее созданного полигона остаётся -1 («всё содержимое»).
		poly->plane.SetNormal( trmPoly->normal );
		poly->plane.SetDist( trmPoly->dist );
		poly->bounds = trmPoly->bounds;
		poly->material = material;
		// link polygon at node
		trmPolygons[i]->next = model->node->polygons;
		model->node->polygons = trmPolygons[i];
	}
	// if the trace model is convex
	// [EN] Only convex trace models get a brush: the position-test trace treats it as a convex volume bounded by the same planes as the polygons.
	// [RU] Браш получает только выпуклая модель трассировки: трассировка «проверка позиции» рассматривает его как выпуклый объём, ограниченный теми же плоскостями, что и полигоны.
	if ( trm.isConvex ) {
		// setup brush for position test
		trmBrushes[0]->b->numPlanes = trm.numPolys;
		for ( i = 0; i < trm.numPolys; i++ ) {
			trmBrushes[0]->b->planes[i] = trmPolygons[i]->p->plane;
		}
		trmBrushes[0]->b->bounds = trm.bounds;
		// link brush at node
		trmBrushes[0]->next = model->node->brushes;
		model->node->brushes = trmBrushes[0];
	}
	// model bounds
	// [EN] Store the overall bounds and convexity on the temporary model; the collision code reads them for quick rejection and position tests.
	// [RU] Сохраняем общие габариты и выпуклость во временной модели; код столкновений читает их для быстрого отсева и проверки позиции.
	model->bounds = trm.bounds;
	// convex
	model->isConvex = trm.isConvex;

	return TRACE_MODEL_HANDLE;
}

// [EN] Section title translation: "Optimisation, removal of polygons contained within brushes or solid" - here polygons that lie completely inside solid .proc space or inside collision brushes are discarded while a model is built.
// [RU] Перевод заголовка раздела: «Оптимизация, удаление полигонов, находящихся внутри брашей или твёрдого тела» — здесь при построении модели выбрасываются полигоны, целиком лежащие внутри твёрдого пространства .proc или внутри коллизионных брашей.
/*
===============================================================================

Optimisation, removal of polygons contained within brushes or solid

===============================================================================
*/

/*
============
idCollisionModelManagerLocal::R_ChoppedAwayByProcBSP
============
*/
/*
====================
[EN] R_ChoppedAwayByProcBSP: recursive worker for ChoppedAwayByProcBSP. It follows winding w down the .proc BSP subtree starting at nodeNum and returns true only if EVERY fragment of w ends in a solid leaf. The winding is approximated by a sphere (origin + radius): if the sphere is completely in front of the node plane the whole winding goes to children[0]; if completely behind it goes to children[1]; otherwise the winding is split by the node plane (front part stays in *w, back part goes to local "back"). For a split (SIDE_CROSS), both halves must be inside solid space: if either child is a negative (empty area) leaf the function returns false; the back half is recursed only when its child is another internal node (> 0) and the front half continues iteratively down children[0]. When the loop reaches a leaf: nodeNum == 0 means solid -> true, nodeNum < 0 means empty area -> false. Node numbering convention of .proc files: children[0] = front, children[1] = back, 0 = solid, negative = (-1 - areaNumber).
     @param nodeNum [EN] index of the current .proc node (0 = root; > 0 internal node).
                    [RU] индекс текущего узла .proc (0 = корень; > 0 — внутренний узел).
     @param w [EN] winding being tested; split in place during the descent (front part remains here).
              [RU] проверяемый контур; при спуске делится на месте (лицевая часть остаётся здесь).
     @param normal [EN] normal of the plane of winding w; used to choose a side when w lies exactly on a split plane.
                   [RU] нормаль плоскости контура w; нужна для выбора стороны, когда w лежит точно на секущей плоскости.
     @param origin [EN] center of the bounding sphere around the original winding.
                   [RU] центр охватывающей сферы исходного контура.
     @param radius [EN] radius of that bounding sphere (world units, includes CHOP_EPSILON).
                   [RU] радиус этой охватывающей сферы (в игровых юнитах, включает CHOP_EPSILON).
     @return [EN] true if the winding is completely inside solid .proc space (can be removed); false if any part survives in empty space or no .proc tree is present.
             [RU] true, если контур целиком внутри твёрдого пространства .proc (его можно удалить); false, если какая-либо часть остаётся в пустом пространстве.
[RU] R_ChoppedAwayByProcBSP: рекурсивный обработчик для ChoppedAwayByProcBSP. Спускает контур w по поддереву .proc BSP от nodeNum и возвращает true только если ВСЕ фрагменты w попали в листья «твёрдое тело». Контур приближается сферой (origin + radius): если сфера целиком спереди плоскости узла, весь контур уходит в children[0]; если целиком сзади — в children[1]; иначе контур делится плоскостью узла (лицевая часть остаётся в *w, тыльная — в локальный "back"). При разбиении (SIDE_CROSS) обе половины должны быть в твёрдом пространстве: если любой потомок — отрицательный лист (пустая область), функция возвращает false; тыльная половина рекурсируется только если её потомок — внутренний узел (> 0), а лицевая продолжает итеративный спуск по children[0]. Дойдя до листа: nodeNum == 0 означает твёрдое тело -> true, nodeNum < 0 — пустая область -> false. Соглашение .proc: children[0] — лицевая сторона, children[1] — тыльная, 0 — твёрдое тело, отрицательное значение — (-1 - номер области).
====================
*/
// [EN] res: side of the current winding relative to the node plane (SIDE_FRONT/BACK/ON/CROSS); back: back-side fragment produced by Split; node: current proc node; dist: signed distance from the winding's bounding sphere center (origin) to the node plane.
// [RU] res: сторона текущего контура относительно плоскости узла (SIDE_FRONT/BACK/ON/CROSS); back: фрагмент с тыльной стороны после Split; node: текущий узел .proc; dist: знаковое расстояние от центра охватывающей сферы (origin) до плоскости узла.
int idCollisionModelManagerLocal::R_ChoppedAwayByProcBSP( int nodeNum, idFixedWinding *w, const idVec3 &normal, const idVec3 &origin, const float radius ) {
	int res;
	idFixedWinding back;
	cm_procNode_t *node;
	float dist;

	do {
		node = procNodes + nodeNum;
		// [EN] Quick sphere-vs-plane classification: beyond +radius the whole winding is in front, below -radius it is fully behind; only the overlapping zone needs an exact winding split.
		// [RU] Быстрая классификация «сфера — плоскость»: при dist > +radius весь контур спереди, при dist < -radius — полностью сзади; точное деление контура нужно только в перекрывающей зоне.
		dist = node->plane.Normal() * origin + node->plane[3];
		if ( dist > radius ) {
			res = SIDE_FRONT;
		}
		else if ( dist < -radius ) {
			res = SIDE_BACK;
		}
		else {
			// [EN] Split modifies w in place (front part stays in w) and writes the back part to "back"; res reports SIDE_ON when the whole winding lies in the plane.
			// [RU] Split изменяет w на месте (лицевая часть остаётся в w) и пишет тыльную часть в "back"; res == SIDE_ON, когда весь контур лежит в плоскости.
			res = w->Split( &back, node->plane, CHOP_EPSILON );
		}
		if ( res == SIDE_FRONT ) {
			nodeNum = node->children[0];
		}
		else if ( res == SIDE_BACK ) {
			nodeNum = node->children[1];
		}
		else if ( res == SIDE_ON ) {
			// continue with the side the winding faces
			// [EN] Winding lies exactly on the split plane: follow the child on the side its face normal points to, so the surface continues into the half-space it faces.
			// [RU] Контур лежит точно в секущей плоскости: идём в потомка с той стороны, куда смотрит его нормаль, чтобы поверхность продолжалась в полупространство, куда она обращена.
			if ( node->plane.Normal() * normal > 0.0f ) {
				nodeNum = node->children[0];
			}
			else {
				nodeNum = node->children[1];
			}
		}
		else {
			// if either node is not solid
			// [EN] A negative child is an empty-area leaf, so that part of the winding would remain visible and is not chopped away; return false. If the back child is 0 it is solid and needs no recursion; only positive (internal) children are recursed.
			// [RU] Отрицательный потомок — лист пустой области, значит эта часть контура останется и не отсекается; возвращаем false. Если тыльный потомок равен 0, это твёрдое тело и рекурсия не нужна; рекурсия выполняется только для положительных (внутренних) узлов.
			if ( node->children[0] < 0 || node->children[1] < 0 ) {
				return false;
			}
			// only recurse if the node is not solid
			if ( node->children[1] > 0 ) {
				if ( !R_ChoppedAwayByProcBSP( node->children[1], &back, normal, origin, radius ) ) {
					return false;
				}
			}
			nodeNum = node->children[0];
		}
	} while ( nodeNum > 0 );
	// [EN] The loop stopped at a leaf: 0 is the solid leaf (everything chopped away -> true), a negative value is an empty-area leaf (something survived -> false).
	// [RU] Цикл остановился на листе: 0 — лист твёрдого тела (всё отсечено -> true), отрицательное значение — лист пустой области (что-то осталось -> false).
	if ( nodeNum < 0 ) {
		return false;
	}
	return true;
}

/*
============
idCollisionModelManagerLocal::ChoppedAwayByProcBSP
============
*/
/*
====================
[EN] ChoppedAwayByProcBSP: high-level check whether a planar winding w is completely inside solid space according to the loaded .proc BSP. It returns false immediately when no .proc tree was loaded (procNodes == NULL) or when the surface is not solid (contents has no CONTENTS_SOLID bit, e.g. water or fog volumes are kept). Otherwise it copies the winding, computes a bounding sphere for it (center origin, radius = half-diagonal + CHOP_EPSILON) and calls R_ChoppedAwayByProcBSP starting at root node 0. The int result is used as a boolean by all callers. Original note: this pruning is applied only to the world model (callers check numModels == 0), because inline models live in local coordinates not covered by the world .proc tree.
     @param w [EN] planar winding to test (must lie on "plane").
              [RU] плоский контур для проверки (должен лежать в плоскости plane).
     @param plane [EN] plane of the polygon; its normal selects a child when the winding lies on a .proc split plane.
                  [RU] плоскость полигона; её нормаль выбирает потомка, когда контур лежит на секущей плоскости .proc.
     @param contents [EN] contents flags of the polygon's material; non-solid polygons are never pruned here.
                     [RU] флаги содержимого материала полигона; не-твёрдые полигоны здесь не отсекаются.
     @return [EN] true (1) if the whole winding is inside solid .proc space and can be discarded; false (0) otherwise.
             [RU] true (1), если весь контур внутри твёрдого пространства .proc и его можно выбросить; иначе false (0).
[RU] ChoppedAwayByProcBSP: проверка верхнего уровня, целиком ли плоский контур w лежит в твёрдом пространстве по загруженному .proc BSP. Сразу возвращает false, если дерево .proc не загружено (procNodes == NULL) или поверхность не твёрдая (в contents нет бита CONTENTS_SOLID; например, водоёмы и туман не отсекаются). Иначе копирует контур, строит охватывающую сферу (центр origin, радиус = половина диагонали + CHOP_EPSILON) и вызывает R_ChoppedAwayByProcBSP с корня 0. Результат int используется всеми вызывающими как логический. Примечание оригинала: отсечение применяется только к модели мира (вызывающие проверяют numModels == 0), так как inline-модели живут в локальных координатах, не покрытых мировым .proc-деревом.
====================
*/
// [EN] neww: local copy of w that gets split during the descent; bounds: bounds of neww; radius: bounding-sphere radius around the winding; origin: first the half-size vector, then the bounding-sphere center.
// [RU] neww: локальная копия w, которая делится при спуске; bounds: габариты neww; radius: радиус охватывающей сферы контура; origin: сначала вектор половинных размеров, затем центр сферы.
int idCollisionModelManagerLocal::ChoppedAwayByProcBSP( const idFixedWinding &w, const idPlane &plane, int contents ) {
	idFixedWinding neww;
	idBounds bounds;
	float radius;
	idVec3 origin;

	// if the .proc file has no BSP tree
	if ( procNodes == NULL ) {
		return false;
	}
	// don't chop if the polygon is not solid
	// [EN] Non-solid surfaces (water, glass with non-solid contents, etc.) are never removed by the solid-space check.
	// [RU] Не-твёрдые поверхности (вода, стекло без флага твёрдости и т. п.) никогда не удаляются проверкой твёрдого пространства.
	if ( !(contents & CONTENTS_SOLID) ) {
		return false;
	}
	// make a local copy of the winding
	neww = w;
	neww.GetBounds( bounds );
	origin = (bounds[1] - bounds[0]) * 0.5f;
	radius = origin.Length() + CHOP_EPSILON;
	origin = bounds[0] + origin;
	//
	return R_ChoppedAwayByProcBSP( 0, &neww, plane.Normal(), origin, radius );
}

// [EN] Original header comment translated: "ChopWindingWithBrush - returns the least number of winding fragments outside the brush" (note the name in the log strings and the header is the older shorter name; the actual function is ChopWindingListWithBrush).
// [RU] Перевод исходного комментария: «ChopWindingWithBrush — возвращает наименьшее число фрагментов контура вне браша» (в строках лога и заголовке осталось старое короткое имя; на самом деле функция называется ChopWindingListWithBrush).
/*
=============
idCollisionModelManagerLocal::ChopWindingWithBrush

  returns the least number of winding fragments outside the brush
=============
*/
/*
====================
[EN] ChopWindingListWithBrush: clips every winding in "list" against convex brush b and writes the surviving fragments (the parts OUTSIDE the brush) back into "list". It works with negated brush planes (-b->planes[i]), so the front side of a negated plane is the inside of the brush and the back side is outside: a winding entirely behind any negated plane (SIDE_BACK) lies completely outside the brush and is kept untouched. For every winding the function tries each brush plane as the first splitting plane and keeps the start plane that yields the fewest fragments (in the common case the winding is cut off with one fragment). Fragments are collected in scratch lists cm_tmpList and cm_outList (globals), so the function is not reentrant. Special cases: brush with more planes than MAX_POINTS_ON_WINDING is ignored (sidedness array limit); when a winding lies exactly on a brush side plane (SIDE_ON) and it comes from a brush-side polygon (primitiveNum >= 0) with the same facing direction as the brush side, the function returns immediately leaving all windings unchanged - this deliberately keeps coplanar faces (e.g. decal brush sides) so no gaps/Z-fighting artifacts appear. Original quirks: the warning text says "ChopWindingWithBrush" instead of the real name; the output list capacity is checked against MAX_WINDING_LIST (128).
     @param list [EN] winding list being filtered: input windings, bounds/origin/radius, common plane normal, contents and primitiveNum; replaced on return by the surviving fragments.
                 [RU] фильтруемый список контуров: входные контуры, bounds/origin/radius, общая нормаль плоскости, contents и primitiveNum; по возвращении заменяется уцелевшими фрагментами.
     @param b [EN] convex brush to chop the windings against (its planes point outward).
              [RU] выпуклый браш, которым обрезаются контуры (его плоскости направлены наружу).
     @return [EN] none; [RU] ничего.
[RU] ChopWindingListWithBrush: обрезает каждый контур из list выпуклым брашем b и записывает уцелевшие фрагменты (части ВНЕ браша) обратно в list. Работа идёт с обращёнными плоскостями браша (-b->planes[i]), поэтому лицевая сторона обращённой плоскости — внутренность браша, а тыльная — внешность: контур целиком сзади любой обращённой плоскости (SIDE_BACK) лежит полностью вне браша и сохраняется без изменений. Для каждого контура функция пробует каждую плоскость браша в роли первой секущей и выбирает стартовую плоскость, дающую меньше всего фрагментов (обычно контур отсекается одним фрагментом). Фрагменты собираются во вспомогательных списках cm_tmpList и cm_outList (глобальные), поэтому функция не реентерабельна. Особые случаи: браш с числом плоскостей больше MAX_POINTS_ON_WINDING игнорируется (ограничение массива sidedness); если контур лежит точно в плоскости стороны браша (SIDE_ON) и происходит из полигона стороны браша (primitiveNum >= 0) с тем же направлением, что и сторона браша, функция сразу возвращается, не меняя список, — так намеренно сохраняются совпадающие грани (например, стороны брашей-декалей), чтобы не было щелей и Z-fighting. Особенности оригинала: в тексте предупреждения написано "ChopWindingWithBrush" вместо настоящего имени; вместимость выходного списка проверяется по MAX_WINDING_LIST (128).
====================
*/
// [EN] i: generic loop counter; k: index of the input winding in list->w; res: side of the current fragment relative to a plane; startPlane: index of the brush plane tried as the first split plane; planeNum: current brush plane index (wraps around); bestNumWindings: fewest fragments found so far for the current input winding; back/front: temporary fragment windings (front holds the current front piece, back receives the back piece from Split); plane: negated brush plane currently used; chopped: true once at least one split produced fragments (otherwise the winding was outside or fully inside); sidedness[]: per brush plane side of the whole list, computed once before the per-winding loop; dist: distance from list->origin to a plane used for the sphere early-out.
// [RU] i: общий счётчик цикла; k: индекс входного контура в list->w; res: сторона текущего фрагмента относительно плоскости; startPlane: индекс плоскости браша, пробуемой как первая секущая; planeNum: текущий индекс плоскости браша (по кругу); bestNumWindings: минимальное найденное число фрагментов для текущего входного контура; back/front: временные контуры-фрагменты (front хранит текущую лицевую часть, back получает тыльную часть из Split); plane: текущая обращённая плоскость браша; chopped: true, как только хотя бы одно деление дало фрагменты (иначе контур снаружи или целиком внутри); sidedness[]: сторона всего списка для каждой плоскости браша, вычисляется один раз до цикла по контурам; dist: расстояние от list->origin до плоскости для быстрого отсева по сфере.
void idCollisionModelManagerLocal::ChopWindingListWithBrush( cm_windingList_t *list, cm_brush_t *b ) {
	int i, k, res, startPlane, planeNum, bestNumWindings;
	idFixedWinding back, front;
	idPlane plane;
	bool chopped;
	int sidedness[MAX_POINTS_ON_WINDING];
	float dist;

	// [EN] sidedness[] is sized MAX_POINTS_ON_WINDING (64); brushes with more planes are skipped (original safety guard).
	// [RU] Массив sidedness[] имеет размер MAX_POINTS_ON_WINDING (64); браши с большим числом плоскостей пропускаются (защита оригинала).
	if ( b->numPlanes > MAX_POINTS_ON_WINDING ) {
		return;
	}

	// get sidedness for the list of windings
	for ( i = 0; i < b->numPlanes; i++ ) {
		// [EN] Precompute each brush plane's side relative to the whole list: plane = -b->planes[i] has its normal pointing INTO the brush. If the list's bounding sphere is entirely on the front (inside) side -> SIDE_FRONT; entirely behind (outside the brush) -> SIDE_BACK; otherwise test the list bounds against the plane and map PLANESIDE_FRONT/BACK to SIDE_FRONT/SIDE_BACK, anything crossing to SIDE_CROSS.
		// [RU] Заранее вычисляем сторону каждой плоскости браша для всего списка: у плоскости plane = -b->planes[i] нормаль смотрит ВНУТРЬ браша. Если охватывающая сфера списка целиком спереди (внутри) -> SIDE_FRONT; целиком сзади (вне браша) -> SIDE_BACK; иначе проверяем габариты списка относительно плоскости и переводим PLANESIDE_FRONT/BACK в SIDE_FRONT/SIDE_BACK, а пересечение — в SIDE_CROSS.
		plane = -b->planes[i];

		dist = plane.Distance( list->origin );
		if ( dist > list->radius ) {
			sidedness[i] = SIDE_FRONT;
		}
		else if ( dist < -list->radius ) {
			sidedness[i] = SIDE_BACK;
		}
		else {
			sidedness[i] = list->bounds.PlaneSide( plane );
			if ( sidedness[i] == PLANESIDE_FRONT ) {
				sidedness[i] = SIDE_FRONT;
			}
			else if ( sidedness[i] == PLANESIDE_BACK ) {
				sidedness[i] = SIDE_BACK;
			}
			else {
				sidedness[i] = SIDE_CROSS;
			}
		}
	}

	cm_outList->numWindings = 0;
	for ( k = 0; k < list->numWindings; k++ ) {
		//
		startPlane = 0;
		// [EN] bestNumWindings starts at 1 + numPlanes as a sentinel "no candidate yet"; a single surviving fragment is the theoretical best (break).
		// [RU] bestNumWindings начинается с 1 + numPlanes как заведомо недостижимый максимум «кандидатов ещё нет»; один уцелевший фрагмент — теоретический минимум (break).
		bestNumWindings = 1 + b->numPlanes;
		chopped = false;
		do {
			front = list->w[k];
			cm_tmpList->numWindings = 0;
			// [EN] Iterate over all brush planes starting from startPlane and wrapping around (planeNum = (startPlane + i) % numPlanes). front is reset from the original winding for each start plane.
			// [RU] Перебираем все плоскости браша начиная с startPlane по кругу (planeNum = (startPlane + i) % numPlanes). Перед каждой стартовой плоскостью front сбрасывается в исходный контур.
			for ( planeNum = startPlane, i = 0; i < b->numPlanes; i++, planeNum++ ) {

				if ( planeNum >= b->numPlanes ) {
					planeNum = 0;
				}

				res = sidedness[planeNum];

				if ( res == SIDE_CROSS ) {
					plane = -b->planes[planeNum];
					// [EN] Only split the current front fragment when it actually crosses this brush plane; otherwise reuse the precomputed side.
					// [RU] Делим текущий лицевой фрагмент только если он действительно пересекает эту плоскость браша; иначе используем заранее вычисленную сторону.
					res = front.Split( &back, plane, CHOP_EPSILON );
				}

				// NOTE:	disabling this can create gaps at places where Z-fighting occurs
				//			Z-fighting should not occur but what if there is a decal brush side
				//			with exactly the same size as another brush side ?
				// only leave windings on a brush if the winding plane and brush side plane face the same direction
				// [EN] Early exit (leaves the whole list unchanged) when the winding lies on a brush side plane facing the same direction: the polygon is coplanar with a brush face of the same orientation and must survive. primitiveNum >= 0 excludes patches (patches are passed negative primitiveNum), so only real brush-side polygons get this exemption. Original warning: disabling this can create gaps where Z-fighting occurs; Z-fighting should not occur, but what if a decal brush side has exactly the same size as another brush side?
				// [RU] Досрочный выход (список остаётся без изменений), когда контур лежит в плоскости стороны браша с тем же направлением: полигон компланарен грани браша той же ориентации и должен выжить. primitiveNum >= 0 исключает патчи (им передаётся отрицательный primitiveNum), так что льгота только для полигонов реальных сторон брашей. Замечание оригинала: отключение этой проверки может создать щели там, где возникает Z-fighting; Z-fighting не должен возникать, но что если сторона браша-декаля точно совпадает по размеру с другой стороной браша?
				if ( res == SIDE_ON && list->primitiveNum >= 0 && (list->normal * b->planes[planeNum].Normal()) > 0 ) {
					// return because all windings in the list will be on this brush side plane
					return;
				}

				// [EN] SIDE_BACK against the inward-pointing plane means the whole current fragment lies outside the brush -> it is not cut by this brush at all: append the ORIGINAL winding to the output list, mark not chopped and stop testing start planes for this winding.
				// [RU] SIDE_BACK относительно направленной внутрь плоскости означает, что весь текущий фрагмент лежит вне браша -> браш его вообще не режет: добавляем ИСХОДНЫЙ контур в выходной список, сбрасываем chopped и прекращаем перебор стартовых плоскостей для этого контура.
				if ( res == SIDE_BACK ) {
					if ( cm_outList->numWindings >= MAX_WINDING_LIST ) {
						common->Warning( "idCollisionModelManagerLocal::ChopWindingWithBrush: primitive %d more than %d windings", list->primitiveNum, MAX_WINDING_LIST );
						return;
					}
					// winding and brush didn't intersect, store the original winding
					cm_outList->w[cm_outList->numWindings] = list->w[k];
					cm_outList->numWindings++;
					chopped = false;
					break;
				}

				// [EN] SIDE_CROSS: the back fragment (outside the brush) is kept as a candidate fragment in cm_tmpList, while the front part continues to be cut by the remaining brush planes (front stays in the loop variable front). Overflowing MAX_WINDING_LIST aborts with a warning.
				// [RU] SIDE_CROSS: тыльный фрагмент (вне браша) сохраняется как кандидат в cm_tmpList, а лицевая часть продолжает обрезаться остальными плоскостями браша (front остаётся в переменной цикла). Переполнение MAX_WINDING_LIST прерывает работу с предупреждением.
				if ( res == SIDE_CROSS ) {
					if ( cm_tmpList->numWindings >= MAX_WINDING_LIST ) {
						common->Warning( "idCollisionModelManagerLocal::ChopWindingWithBrush: primitive %d more than %d windings", list->primitiveNum, MAX_WINDING_LIST );
						return;
					}
					// store the front winding in the temporary list
					cm_tmpList->w[cm_tmpList->numWindings] = back;
					cm_tmpList->numWindings++;
					chopped = true;
				}

				// if already found a start plane which generates less fragments
				// [EN] If this start plane already produced at least as many fragments as the best candidate, abandon the start plane early.
				// [RU] Если эта стартовая плоскость уже дала не меньше фрагментов, чем лучший кандидат, прекращаем её перебор досрочно.
				if ( cm_tmpList->numWindings >= bestNumWindings ) {
					break;
				}
			}

			// [EN] Better candidate found: copy its fragments to the output list at the current write position (cm_outList->numWindings is not advanced yet, so a later better candidate simply overwrites them) and update bestNumWindings. If only one fragment remains it cannot be improved, so stop.
			// [RU] Найден лучший кандидат: копируем его фрагменты в выходной список по текущей позиции записи (cm_outList->numWindings ещё не увеличивается, поэтому следующий лучший кандидат просто перезапишет их) и обновляем bestNumWindings. Если остался один фрагмент, улучшить уже нельзя — останавливаемся.
			// find the best start plane to get the least number of fragments outside the brush
			if ( cm_tmpList->numWindings < bestNumWindings ) {
				bestNumWindings = cm_tmpList->numWindings;
				// store windings from temporary list in the out list
				for ( i = 0; i < cm_tmpList->numWindings; i++ ) {
					if ( cm_outList->numWindings + i >= MAX_WINDING_LIST ) {
						common->Warning( "idCollisionModelManagerLocal::ChopWindingWithBrush: primitive %d more than %d windings", list->primitiveNum, MAX_WINDING_LIST );
						return;
					}
					cm_outList->w[cm_outList->numWindings+i] = cm_tmpList->w[i];
				}
				// if only one winding left then we can't do any better
				if ( bestNumWindings == 1 ) {
					break;
				}
			}

			// try the next start plane
			startPlane++;

		} while ( chopped && startPlane < b->numPlanes );
		//
		// [EN] Only if a split happened do the best fragments occupy the output list; advance numWindings by bestNumWindings. Not chopped means either the original winding was already appended (SIDE_BACK) or the winding is entirely inside the brush (all SIDE_FRONT: no fragments appended, winding disappears).
		// [RU] Только если было деление, лучшие фрагменты занимают место в выходном списке; увеличиваем numWindings на bestNumWindings. Если chopped == false, значит исходный контур уже добавлен (SIDE_BACK) либо контур целиком внутри браша (все SIDE_FRONT: фрагменты не добавлены, контур исчезает).
		if ( chopped ) {
			cm_outList->numWindings += bestNumWindings;
		}
	}
	// [EN] Copy the output list back over the input list so the caller sees the surviving fragments.
	// [RU] Копируем выходной список обратно во входной, чтобы вызывающий увидел уцелевшие фрагменты.
	for ( k = 0; k < cm_outList->numWindings; k++ ) {
		list->w[k] = cm_outList->w[k];
	}
	list->numWindings = cm_outList->numWindings;
}

/*
============
idCollisionModelManagerLocal::R_ChopWindingListWithTreeBrushes
============
*/
/*
====================
[EN] R_ChopWindingListWithTreeBrushes: walks the BSP tree below node (iteratively down children[0], recursively into children[1]) and chops the winding list against every brush stored at the visited nodes. A brush is skipped (and its checkcount marked) if it was already visited in this pass (checkCount), if it is the brush the windings came from (same primitiveNum), if its contents differ from the winding contents (different contents are not allowed to remove each other), or if its bounds do not overlap the list bounds on any axis. The function returns early as soon as no winding fragments are left.
     @param list [EN] winding list being filtered (numWindings, bounds, contents, primitiveNum, normal are used and updated by ChopWindingListWithBrush).
                 [RU] фильтруемый список контуров (numWindings, bounds, contents, primitiveNum, normal используются и обновляются в ChopWindingListWithBrush).
     @param node [EN] current BSP node (start at the model head node).
                 [RU] текущий узел BSP (начинать с корневого узла модели).
     @return [EN] none; [RU] ничего.
[RU] R_ChopWindingListWithTreeBrushes: обходит BSP-дерево ниже node (итеративно по children[0], рекурсивно по children[1]) и обрезает список контуров каждым брашем из посещённых узлов. Браш пропускается (с отметкой checkcount), если он уже посещён в этом проходе (checkCount), если это браш, из которого пришли контуры (тот же primitiveNum), если его contents отличаются от contents контуров (разное содержимое не может удалять друг друга) или если его габариты не пересекаются с габаритами списка ни по одной оси. Функция выходит досрочно, как только не осталось ни одного фрагмента.
====================
*/
// [EN] i: axis counter for the manual bounds-overlap test; bref: current brush reference; b: brush it points to.
// [RU] i: счётчик осей ручной проверки пересечения габаритов; bref: текущая ссылка на браш; b: браш, на который она указывает.
void idCollisionModelManagerLocal::R_ChopWindingListWithTreeBrushes( cm_windingList_t *list, cm_node_t *node ) {
	int i;
	cm_brushRef_t *bref;
	cm_brush_t *b;

	while( 1 ) {
		for ( bref = node->brushes; bref; bref = bref->next ) {
			b = bref->b;
			// if we checked this brush already
			if ( b->checkcount == checkCount ) {
				continue;
			}
			b->checkcount = checkCount;
			// if the windings in the list originate from this brush
			// [EN] Skip the brush that produced these windings: a brush side must not chop away its own polygon.
			// [RU] Пропускаем браш, породивший эти контуры: сторона браша не должна отрезать собственный полигон.
			if ( b->primitiveNum == list->primitiveNum ) {
				continue;
			}
			// if brush has a different contents
			// [EN] Only brushes with identical contents flags may remove windings (e.g. solid polygons are not removed by water brushes).
			// [RU] Удалять контуры могут только браши с точно такими же флагами содержимого (например, твёрдые полигоны не удаляются брашами воды).
			if ( b->contents != list->contents ) {
				continue;
			}
			// brush bounds and winding list bounds should overlap
			for ( i = 0; i < 3; i++ ) {
				if ( list->bounds[0][i] > b->bounds[1][i] ) {
					break;
				}
				if ( list->bounds[1][i] < b->bounds[0][i] ) {
					break;
				}
			}
			if ( i < 3 ) {
				continue;
			}
			// chop windings in the list with brush
			// [EN] ChopWindingListWithBrush replaces list's windings with fragments outside b; if nothing remains, no further brushes/nodes need to be visited.
			// [RU] ChopWindingListWithBrush заменяет контуры списка фрагментами вне b; если ничего не осталось, дальше браши и узлы можно не посещать.
			ChopWindingListWithBrush( list, b );
			// if all windings are chopped away we're done
			if ( !list->numWindings ) {
				return;
			}
		}
		// if leaf node
		if ( node->planeType == -1 ) {
			break;
		}
		// [EN] Descend like other tree walks: bounds fully in front of the node plane -> children[0], fully behind -> children[1], otherwise check children[1] recursively and continue with children[0].
		// [RU] Спуск как в остальных обходах дерева: габариты целиком спереди плоскости узла -> children[0], целиком сзади -> children[1], иначе рекурсивно проверяем children[1] и продолжаем с children[0].
		if ( list->bounds[0][node->planeType] > node->planeDist ) {
			node = node->children[0];
		}
		else if ( list->bounds[1][node->planeType] < node->planeDist ) {
			node = node->children[1];
		}
		else {
			R_ChopWindingListWithTreeBrushes( list, node->children[1] );
			if ( !list->numWindings ) {
				return;
			}
			node = node->children[0];
		}
	}
}

// [EN] Original comment translated: "Returns one winding which is not fully contained in brushes. We always favor less polygons over a stitched world. If the winding is partly contained and the contained pieces can be chopped off without creating multiple winding fragments then the chopped winding is returned."
// [RU] Перевод исходного комментария: «Возвращает один контур, не содержащийся целиком в брашах. Мы всегда предпочитаем меньше полигонов сшитому миру. Если контур частично содержится в брашах и содержащиеся куски можно отрезать, не создавая нескольких фрагментов, возвращается обрезанный контур».
/*
============
idCollisionModelManagerLocal::WindingOutsideBrushes

  Returns one winding which is not fully contained in brushes.
  We always favor less polygons over a stitched world.
  If the winding is partly contained and the contained pieces can be chopped off
  without creating multiple winding fragments then the chopped winding is returned.
============
*/
/*
====================
[EN] WindingOutsideBrushes: given a candidate polygon winding w, removes the parts of it that lie inside collision brushes and returns ONE winding to be used as the polygon, or NULL if the whole winding is inside brushes. It sets up the global cm_windingList with the winding's bounds (expanded by CHOP_EPSILON), bounding sphere origin/radius, normal, contents and primitiveNum, increments checkCount for a fresh checkcount pass and runs R_ChopWindingListWithTreeBrushes from headNode. Results: 0 fragments -> NULL (remove polygon); 1 fragment -> return it (a pointer into the global cm_windingList, valid only until the next call); more than 1 fragment: for non-world models (numModels != 0) the original w is returned (avoid splitting into many polygons); for the world model each fragment is tested with ChoppedAwayByProcBSP - if more than one survives the original w is returned, if exactly one survives that fragment is returned, if none survives NULL is returned. Original strategy: fewer polygons are preferred over a fully stitched/chopped world.
     @param w [EN] candidate polygon winding (also returned unchanged when keeping the original is cheaper).
              [RU] контур-кандидат полигона (тоже возвращается без изменений, когда сохранить исходный выгоднее).
     @param plane [EN] plane of the polygon (its normal is stored in the list for the SIDE_ON coplanarity test and passed to the .proc check).
                  [RU] плоскость полигона (её нормаль сохраняется в списке для проверки компланарности SIDE_ON и передаётся в проверку .proc).
     @param contents [EN] contents flags of the polygon's material.
                     [RU] флаги содержимого материала полигона.
     @param primitiveNum [EN] number of the map primitive that produced the winding (negative for patches); brushes with the same number are ignored.
                         [RU] номер примитива карты, породившего контур (отрицательный для патчей); браши с тем же номером игнорируются.
     @param headNode [EN] head node of the BSP tree whose brushes are used for chopping (model->node).
                     [RU] корневой узел BSP-дерева, браши которого используются для обрезки (model->node).
     @return [EN] pointer to the surviving winding (NULL = polygon lies inside brushes), pointing either to the global cm_windingList->w[] (temporary!) or to the caller's w.
             [RU] указатель на уцелевший контур (NULL = полигон лежит внутри брашей), указывающий либо на глобальный cm_windingList->w[] (временно!), либо на w вызывающего.
[RU] WindingOutsideBrushes: по контуру-кандидату w отрезает части, лежащие внутри коллизионных брашей, и возвращает ОДИН контур для полигона или NULL, если контур целиком внутри брашей. Заполняет глобальный cm_windingList: габариты контура (расширенные на CHOP_EPSILON), центр и радиус охватывающей сферы, нормаль, contents и primitiveNum, увеличивает checkCount для нового прохода и запускает R_ChopWindingListWithTreeBrushes от headNode. Результаты: 0 фрагментов -> NULL (полигон удаляется); 1 фрагмент -> возвращается он (указатель в глобальный cm_windingList, годен только до следующего вызова); больше 1 фрагмента: для не-мировых моделей (numModels != 0) возвращается исходный w (не плодим полигоны); для модели мира каждый фрагмент проверяется ChoppedAwayByProcBSP — если уцелело больше одного, возвращается исходный w, если ровно один — возвращается этот фрагмент, если ни одного — NULL. Оригинальная стратегия: меньше полигонов важнее полностью сшитого/обрезанного мира.
====================
*/
// [EN] i: loop counter over winding points/fragments; windingLeft: index of the single fragment not chopped away by the .proc BSP (-1 if none).
// [RU] i: счётчик по точкам контура/фрагментам; windingLeft: индекс единственного фрагмента, не отсечённого .proc BSP (-1, если такого нет).
idFixedWinding *idCollisionModelManagerLocal::WindingOutsideBrushes( idFixedWinding *w, const idPlane &plane, int contents, int primitiveNum, cm_node_t *headNode ) {
	int i, windingLeft;

	cm_windingList->bounds.Clear();
	for ( i = 0; i < w->GetNumPoints(); i++ ) {
		cm_windingList->bounds.AddPoint( (*w)[i].ToVec3() );
	}

	// [EN] Bounding sphere for quick winding-vs-plane classification: half-extent vector -> radius (length + epsilon), then origin moved to the box center (bounds[0] + half extent).
	// [RU] Охватывающая сфера для быстрой классификации «контур — плоскость»: вектор половинных размеров -> радиус (длина + эпсилон), затем origin сдвигается в центр коробки (bounds[0] + половина).
	cm_windingList->origin = (cm_windingList->bounds[1] - cm_windingList->bounds[0]) * 0.5;
	cm_windingList->radius = cm_windingList->origin.Length() + CHOP_EPSILON;
	cm_windingList->origin = cm_windingList->bounds[0] + cm_windingList->origin;
	cm_windingList->bounds[0] -= idVec3( CHOP_EPSILON, CHOP_EPSILON, CHOP_EPSILON );
	cm_windingList->bounds[1] += idVec3( CHOP_EPSILON, CHOP_EPSILON, CHOP_EPSILON );

	// [EN] Prepare the single-winding list and a fresh checkcount pass, then run the brush chopping over the whole tree.
	// [RU] Готовим список из одного контура и новый проход checkCount, затем обрезаем контурами по всему дереву брашей.
	cm_windingList->w[0] = *w;
	cm_windingList->numWindings = 1;
	cm_windingList->normal = plane.Normal();
	cm_windingList->contents = contents;
	cm_windingList->primitiveNum = primitiveNum;
	//
	checkCount++;
	R_ChopWindingListWithTreeBrushes( cm_windingList, headNode );
	//
	if ( !cm_windingList->numWindings ) {
		return NULL;
	}
	// [EN] Exactly one fragment: it is the clean chopped polygon (may be smaller than the input w), returned directly from the global work list.
	// [RU] Ровно один фрагмент: это готовый обрезанный полигон (может быть меньше входного w), возвращается прямо из глобального рабочего списка.
	if ( cm_windingList->numWindings == 1 ) {
		return &cm_windingList->w[0];
	}
	// if not the world model
	// [EN] Not the world model: if chopping would split the winding into several pieces, keep the original single winding instead (fewer polygons is preferred for submodels).
	// [RU] Не модель мира: если обрезка разбивает контур на несколько кусков, оставляем исходный цельный контур (для подмоделей предпочтительнее меньше полигонов).
	if ( numModels != 0 ) {
		return w;
	}
	// check if winding fragments would be chopped away by the proc BSP tree
	windingLeft = -1;
	// [EN] World model with several fragments: count how many fragments are NOT completely inside solid .proc space. 0 survivors -> polygon fully hidden (NULL); 1 survivor -> use it; 2 or more -> keep the original winding w to avoid several polygons.
	// [RU] Мировая модель с несколькими фрагментами: считаем, сколько фрагментов НЕ лежат целиком в твёрдом пространстве .proc. 0 уцелевших -> полигон полностью скрыт (NULL); 1 уцелевший -> используем его; 2 и более -> оставляем исходный контур w, чтобы не плодить полигоны.
	for ( i = 0; i < cm_windingList->numWindings; i++ ) {
		if ( !ChoppedAwayByProcBSP( cm_windingList->w[i], plane, contents ) ) {
			if ( windingLeft >= 0 ) {
				return w;
			}
			windingLeft = i;
		}
	}
	if ( windingLeft >= 0 ) {
		return &cm_windingList->w[windingLeft];
	}
	return NULL;
}

// [EN] Section: merging polygons. Two neighbouring coplanar polygons of the same material that share an edge in opposite directions are replaced by one polygon, reducing polygon count (at the cost of creating internal edges).
// [RU] Раздел: слияние полигонов. Два соседних компланарных полигона одного материала, имеющих общее ребро в противоположных направлениях, заменяются одним полигоном — это уменьшает число полигонов (ценой появления внутренних рёбер).
/*
===============================================================================

Merging polygons

===============================================================================
*/

/*
=============
idCollisionModelManagerLocal::ReplacePolygons

  does not allow for a node to have multiple references to the same polygon
=============
*/
/*
====================
[EN] ReplacePolygons: in every BSP node reachable under "node" where either p1 or p2 could be referenced, rewrites references to p1/p2 so they point to newp, and removes duplicate references so that a node holds at most ONE reference to newp (the original note: "does not allow for a node to have multiple references to the same polygon"). The first matching reference in a node is simply repointed; any further matching reference in the same node is unlinked and freed (model->numPolygonRefs decremented). Nodes are visited like in other tree walks: both p1 and p2 entirely in front -> children[0]; both entirely behind -> children[1]; otherwise recurse into children[1] and continue with children[0]. Called by MergePolygonWithTreePolygons right after a successful merge.
     @param model [EN] model owning the tree and the reference counter.
                [RU] модель, которой принадлежат дерево и счётчик ссылок.
     @param node [EN] current BSP node (call with model->node).
                [RU] текущий узел BSP (вызывать с model->node).
     @param p1 [EN] first old polygon being replaced.
                [RU] первый старый полигон, который заменяется.
     @param p2 [EN] second old polygon being replaced.
                [RU] второй старый полигон, который заменяется.
     @param newp [EN] merged polygon that p1/p2 references now point to.
                  [RU] объединённый полигон, на который теперь указывают ссылки p1/p2.
     @return [EN] none; [RU] ничего.
[RU] ReplacePolygons: в каждом узле BSP, достижимом под node, где могут быть ссылки на p1 или p2, переписывает ссылки на p1/p2 так, чтобы они указывали на newp, и удаляет дубликаты, чтобы в узле оставалась не более ОДНОЙ ссылки на newp (исходное примечание: «не допускает, чтобы у узла было несколько ссылок на один полигон»). Первая подходящая ссылка в узле просто перенаправляется; каждая следующая подходящая ссылка в том же узле отцепляется и освобождается (model->numPolygonRefs уменьшается). Обход узлов как в остальных функциях: оба полигона p1 и p2 целиком спереди -> children[0]; оба целиком сзади -> children[1]; иначе рекурсия в children[1] и продолжение с children[0]. Вызывается из MergePolygonWithTreePolygons сразу после успешного слияния.
====================
*/
// [EN] pref: current reference in the node list; lastpref: last kept reference (to unlink duplicates); nextpref: saved next reference because pref may be unlinked; p: polygon referenced by pref; linked: true once newp is already present in this node.
// [RU] pref: текущая ссылка в списке узла; lastpref: последняя оставленная ссылка (для отцепления дубликатов); nextpref: сохранённая следующая ссылка, так как pref может быть отцеплена; p: полигон, на который указывает pref; linked: true, когда newp уже присутствует в этом узле.
void idCollisionModelManagerLocal::ReplacePolygons( cm_model_t *model, cm_node_t *node, cm_polygon_t *p1, cm_polygon_t *p2, cm_polygon_t *newp ) {
	cm_polygonRef_t *pref, *lastpref, *nextpref;
	cm_polygon_t *p;
	bool linked;

	while( 1 ) {
		linked = false;
		lastpref = NULL;
		for ( pref = node->polygons; pref; pref = nextpref ) {
			nextpref = pref->next;
			//
			p = pref->p;
			// if this polygon reference should change
			if ( p == p1 || p == p2 ) {
				// if the new polygon is already linked at this node
				if ( linked ) {
					if ( lastpref ) {
						lastpref->next = nextpref;
					}
					else {
						node->polygons = nextpref;
					}
					FreePolygonReference( pref );
					model->numPolygonRefs--;
				}
				else {
					pref->p = newp;
					linked = true;
					lastpref = pref;
				}
			}
			else {
				lastpref = pref;
			}
		}
		// if leaf node
		if ( node->planeType == -1 ) {
			break;
		}
		// [EN] Descend only when BOTH old polygons are entirely on the same side of the node plane; otherwise the replacement can be needed in both subtrees.
		// [RU] Спускаемся только если ОБА старых полигона целиком по одну сторону плоскости узла; иначе замена может понадобиться в обоих поддеревьях.
		if ( p1->bounds[0][node->planeType] > node->planeDist && p2->bounds[0][node->planeType] > node->planeDist ) {
			node = node->children[0];
		}
		else if ( p1->bounds[1][node->planeType] < node->planeDist && p2->bounds[1][node->planeType] < node->planeDist ) {
			node = node->children[1];
		}
		else {
			ReplacePolygons( model, node->children[1], p1, p2, newp );
			node = node->children[0];
		}
	}
}

// [EN] Original function header translation: TryMergePolygons - tries to build one merged polygon from two adjacent coplanar polygons; returns NULL when they cannot be merged.
// [RU] Перевод заголовка функции: TryMergePolygons — пытается построить один общий полигон из двух смежных компланарных полигонов; возвращает NULL, если слить их нельзя.
/*
=============
idCollisionModelManagerLocal::TryMergePolygons
=============
*/
// [EN] CONTINUOUS_EPSILON: tolerance (0.005) for the dot-product tests that decide whether two edges meeting at a merged corner are collinear (then the corner edge can be replaced by one new edge) or form a real corner.
// [RU] CONTINUOUS_EPSILON: допуск (0.005) для скалярных произведений, решающих, коллинеарны ли два ребра в углу объединённого полигона (тогда угловое ребро заменяется одним новым) или образуют настоящий угол.
#define	CONTINUOUS_EPSILON	0.005f
// [EN] NORMAL_EPSILON: tolerance (0.01) used to decide that two polygons are coplanar: plane distances and each normal component must differ by no more than this.
// [RU] NORMAL_EPSILON: допуск (0.01) для признания двух полигонов компланарными: расстояние до плоскости и каждая компонента нормали должны отличаться не больше чем на эту величину.
#define NORMAL_EPSILON		0.01f

/*
====================
[EN] TryMergePolygons: tries to merge two coplanar adjacent polygons p1 and p2 into one new convex polygon. Rejection tests first: different material, plane distance or any normal component differing by more than NORMAL_EPSILON, or non-overlapping bounds on any axis. Then it searches for shared edges (two patterns): a boundary edge of p1 whose next edge is the previous edge of p2 used in the opposite direction, and the opposite configuration; four indices are recorded: p1BeforeShare/p1AfterShare and p2BeforeShare/p2AfterShare bounding the chains of edges that remain in the merged polygon (the shared edges disappear). Original comment: this allows merging polygons with multiple shared edges (polygons with multiple shared edges probably never occur though). Convexity checks: at each of the two joints the direction of the next polygon's edge is tested against normal x delta of the previous edge; dot < -CONTINUOUS_EPSILON means the merged polygon would be concave -> NULL. If the corner is collinear (dot <= CONTINUOUS_EPSILON) the two adjacent edges can be replaced by a single GetEdge between the outer vertices (keep1/keep2 false); if GetEdge returns 0 (degenerate) the original edge is kept. The new edge list is assembled in winding order: optional new edge 2, p1 chain, optional new edge 1, p2 chain. Finally a new polygon is allocated, p1's header (plane/material/contents/...) is copied with memcpy, the new edges and size are written, checkcount is reset, numUsers is incremented for every copied (non-new) edge and bounds become the union of both polygons' bounds. Original quirks: newEdges is a fixed array of CM_MAX_POLYGON_EDGES (64) with no overflow check, and the memcpy from p1 relies on cm_polygon_t being a plain data struct.
     @param model [EN] model that owns the edge array and allocates the new polygon (GetEdge/AllocPolygon).
                  [RU] модель, которой принадлежат рёбра и которая выделяет новый полигон (GetEdge/AllocPolygon).
     @param p1 [EN] first polygon to merge (its plane/bounds are used as the reference).
                [RU] первый сливаемый полигон (его плоскость/габариты берутся за основу).
     @param p2 [EN] second polygon to merge (must share an edge in the opposite direction).
                [RU] второй сливаемый полигон (должен иметь общее ребро в противоположном направлении).
     @return [EN] pointer to the newly allocated merged polygon, or NULL if the polygons cannot be merged.
             [RU] указатель на новый выделенный объединённый полигон или NULL, если слить нельзя.
[RU] TryMergePolygons: пытается слить два компланарных смежных полигона p1 и p2 в один новый выпуклый полигон. Сначала отсев: разные материалы, разница расстояний до плоскости или любой компоненты нормали больше NORMAL_EPSILON, либо непересекающиеся габариты хотя бы по одной оси. Затем ищутся общие рёбра (два шаблона): граничное ребро p1, следующее ребро которого совпадает с предыдущим ребром p2, использованным в противоположном направлении, и обратная конфигурация; запоминаются четыре индекса p1BeforeShare/p1AfterShare и p2BeforeShare/p2AfterShare, ограничивающие цепочки рёбер, остающихся в объединённом полигоне (общие рёбра исчезают). Примечание оригинала: это позволяет сливать полигоны с несколькими общими рёбрами (хотя несколько общих рёбер, вероятно, почти никогда не встречаются). Проверка выпуклости: в каждом из двух стыков направление ребра соседнего полигона проверяется против normal x delta предыдущего ребра; dot < -CONTINUOUS_EPSILON значит, что объединённый полигон был бы невыпуклым -> NULL. Если угол коллинеарный (dot <= CONTINUOUS_EPSILON), два соседних ребра заменяются одним новым ребром GetEdge между внешними вершинами (keep1/keep2 = false); если GetEdge вернул 0 (вырожденный случай), остаётся исходное ребро. Новый список рёбер собирается по порядку обхода: необязательное новое ребро 2, цепочка p1, необязательное новое ребро 1, цепочка p2. В конце выделяется новый полигон, заголовок p1 (плоскость/материал/contents/...) копируется через memcpy, записываются новые рёбра и их число, checkcount сбрасывается, numUsers увеличивается для каждого скопированного (не нового) ребра, а габариты становятся объединением габаритов обоих полигонов. Особенности оригинала: newEdges — фиксированный массив CM_MAX_POLYGON_EDGES (64) без проверки переполнения, а memcpy из p1 рассчитывает на то, что cm_polygon_t — простая структура данных.
====================
*/
// [EN] i, j: edge loop counters; nexti: (i+1) mod p1->numEdges; prevj: (j-1) mod p2->numEdges; p1BeforeShare, p1AfterShare, p2BeforeShare, p2AfterShare: indices delimiting the shared-edge joints in both polygons (-1 = not found); newEdges[]/newNumEdges: edge list of the merged polygon; edgeNum, edgeNum1, edgeNum2: signed edge indices read from polygons; newEdgeNum1/newEdgeNum2: replacement edges created for collinear corners (0 = none); edge: edge record pointer; newp: resulting merged polygon; delta, normal: vectors for the convexity test; dot: cosine-like value of the corner turn; keep1/keep2: true if the corresponding corner is a real turn and its old edge must be kept.
// [RU] i, j: счётчики циклов по рёбрам; nexti: (i+1) mod p1->numEdges; prevj: (j-1) mod p2->numEdges; p1BeforeShare, p1AfterShare, p2BeforeShare, p2AfterShare: индексы, ограничивающие стыки общих рёбер в обоих полигонах (-1 = не найдено); newEdges[]/newNumEdges: список рёбер объединённого полигона; edgeNum, edgeNum1, edgeNum2: знаковые индексы рёбер из полигонов; newEdgeNum1/newEdgeNum2: новые рёбра для коллинеарных углов (0 = нет); edge: указатель на запись ребра; newp: результирующий полигон; delta, normal: векторы для проверки выпуклости; dot: величина поворота в углу; keep1/keep2: true, если угол настоящий и старое ребро нужно сохранить.
cm_polygon_t *idCollisionModelManagerLocal::TryMergePolygons( cm_model_t *model, cm_polygon_t *p1, cm_polygon_t *p2 ) {
	int i, j, nexti, prevj;
	int p1BeforeShare, p1AfterShare, p2BeforeShare, p2AfterShare;
	int newEdges[CM_MAX_POLYGON_EDGES], newNumEdges;
	int edgeNum, edgeNum1, edgeNum2, newEdgeNum1, newEdgeNum2;
	cm_edge_t *edge;
	cm_polygon_t *newp;
	idVec3 delta, normal;
	float dot;
	bool keep1, keep2;

	if ( p1->material != p2->material ) {
		return NULL;
	}
	if ( idMath::Fabs( p1->plane.Dist() - p2->plane.Dist() ) > NORMAL_EPSILON ) {
		return NULL;
	}
	for ( i = 0; i < 3; i++ ) {
		if ( idMath::Fabs( p1->plane.Normal()[i] - p2->plane.Normal()[i] ) > NORMAL_EPSILON ) {
			return NULL;
		}
		if ( p1->bounds[0][i] > p2->bounds[1][i] ) {
			return NULL;
		}
		if ( p1->bounds[1][i] < p2->bounds[0][i] ) {
			return NULL;
		}
	}
	// [EN] Original comment translated: "this allows for merging polygons with multiple shared edges; polygons with multiple shared edges probably never occur tho ;)". Four indices start at -1 meaning "not found yet".
	// [RU] Перевод исходного комментария: «это позволяет сливать полигоны с несколькими общими рёбрами; хотя полигоны с несколькими общими рёбрами, вероятно, почти никогда не встречаются ;)». Четыре индекса начинаются с -1 («ещё не найдено»).
	// this allows for merging polygons with multiple shared edges
	// polygons with multiple shared edges probably never occur tho ;)
	p1BeforeShare = p1AfterShare = p2BeforeShare = p2AfterShare = -1;
	for ( i = 0; i < p1->numEdges; i++ ) {
		nexti = (i+1)%p1->numEdges;
		for ( j = 0; j < p2->numEdges; j++ ) {
			prevj = (j+p2->numEdges-1)%p2->numEdges;
			//
			// [EN] First joint pattern: current edges are different, but p1's next edge equals p2's previous edge by absolute index and the signed indices differ (opposite traversal directions) -> the shared edge ends at i on p1 (p1BeforeShare = i) and starts after j on p2 (p2AfterShare = j).
			// [RU] Первый шаблон стыка: текущие рёбра разные, но следующее ребро p1 совпадает с предыдущим ребром p2 по модулю и знаковые индексы различны (обход в противоположных направлениях) -> общее ребро заканчивается на i у p1 (p1BeforeShare = i) и начинается после j у p2 (p2AfterShare = j).
			if ( abs(p1->edges[i]) != abs(p2->edges[j]) ) {
				// if the next edge of p1 and the previous edge of p2 are the same
				if ( abs(p1->edges[nexti]) == abs(p2->edges[prevj]) ) {
					// if both polygons don't use the edge in the same direction
					if ( p1->edges[nexti] != p2->edges[prevj] ) {
						p1BeforeShare = i;
						p2AfterShare = j;
					}
					break;
				}
			}
			// if both polygons don't use the edge in the same direction
			// [EN] Second joint pattern: p1->edges[i] and p2->edges[j] are the same edge (equal absolute index) traversed in opposite directions, and the next edge of p1 is not the previous edge of p2 -> the shared edge starts at p1AfterShare = nexti and p2's kept chain ends at p2BeforeShare = prevj.
			// [RU] Второй шаблон стыка: p1->edges[i] и p2->edges[j] — одно и то же ребро (равные модули), пройденное в противоположных направлениях, и следующее ребро p1 не равно предыдущему ребру p2 -> общее ребро начинается с p1AfterShare = nexti, а цепочка p2 заканчивается на p2BeforeShare = prevj.
			else if ( p1->edges[i] != p2->edges[j] ) {
				// if the next edge of p1 and the previous edge of p2 are not the same
				if ( abs(p1->edges[nexti]) != abs(p2->edges[prevj]) ) {
					p1AfterShare = nexti;
					p2BeforeShare = prevj;
					break;
				}
			}
		}
	}
	if ( p1BeforeShare < 0 || p1AfterShare < 0 || p2BeforeShare < 0 || p2AfterShare < 0 ) {
		return NULL;
	}

	// [EN] Convexity test for the corner where p2's chain joins p1's start: normal = p1 plane normal x direction of p1's edge before the shared chain. Then the first edge of p2 after the shared part is projected on that normal. A negative dot beyond -CONTINUOUS_EPSILON means the turn goes inward -> concave -> reject the merge. Otherwise keep1 says whether it is a real corner (dot > CONTINUOUS_EPSILON) or almost collinear.
	// [RU] Проверка выпуклости угла, где цепочка p2 примыкает к началу p1: normal = нормаль плоскости p1 x направление ребра p1 перед общей цепочкой. Затем первое ребро p2 после общей части проецируется на эту нормаль. Отрицательный dot меньше -CONTINUOUS_EPSILON означает поворот внутрь -> невыпуклость -> слияние отклоняется. Иначе keep1 показывает, настоящий ли это угол (dot > CONTINUOUS_EPSILON) или почти коллинеарный.
	// check if the new polygon would still be convex
	edgeNum = p1->edges[p1BeforeShare];
	edge = model->edges + abs(edgeNum);
	delta = model->vertices[edge->vertexNum[INTSIGNBITNOTSET(edgeNum)]].p - 
					model->vertices[edge->vertexNum[INTSIGNBITSET(edgeNum)]].p;
	normal = p1->plane.Normal().Cross( delta );
	normal.Normalize();

	edgeNum = p2->edges[p2AfterShare];
	edge = model->edges + abs(edgeNum);
	delta = model->vertices[edge->vertexNum[INTSIGNBITNOTSET(edgeNum)]].p -
					model->vertices[edge->vertexNum[INTSIGNBITSET(edgeNum)]].p;

	dot = delta * normal;
	if (dot < -CONTINUOUS_EPSILON)
		return NULL;			// not a convex polygon
	keep1 = (bool)(dot > CONTINUOUS_EPSILON);

	edgeNum = p2->edges[p2BeforeShare];
	edge = model->edges + abs(edgeNum);
	delta = model->vertices[edge->vertexNum[INTSIGNBITNOTSET(edgeNum)]].p -
					model->vertices[edge->vertexNum[INTSIGNBITSET(edgeNum)]].p;
	normal = p1->plane.Normal().Cross( delta );
	normal.Normalize();

	edgeNum = p1->edges[p1AfterShare];
	edge = model->edges + abs(edgeNum);
	delta = model->vertices[edge->vertexNum[INTSIGNBITNOTSET(edgeNum)]].p -
					model->vertices[edge->vertexNum[INTSIGNBITSET(edgeNum)]].p;

	dot = delta * normal;
	if (dot < -CONTINUOUS_EPSILON)
		return NULL;			// not a convex polygon
	keep2 = (bool)(dot > CONTINUOUS_EPSILON);

	newEdgeNum1 = newEdgeNum2 = 0;
	// [EN] Collinear corner at joint 1: replace the two collinear edges by one new edge from the start vertex of p1->edges[p1BeforeShare] to the end vertex of p2->edges[p2AfterShare]. If GetEdge cannot create it (returns edge 0) fall back to keeping the original edges (keep1 = true).
	// [RU] Коллинеарный угол в стыке 1: заменяем два коллинеарных ребра одним новым от начальной вершины p1->edges[p1BeforeShare] до конечной вершины p2->edges[p2AfterShare]. Если GetEdge не может его создать (вернул ребро 0), оставляем исходные рёбра (keep1 = true).
	// get new edges if we need to replace colinear ones
	if ( !keep1 ) {
		edgeNum1 = p1->edges[p1BeforeShare];
		edgeNum2 = p2->edges[p2AfterShare];
		GetEdge( model, model->vertices[model->edges[abs(edgeNum1)].vertexNum[INTSIGNBITSET(edgeNum1)]].p,
					model->vertices[model->edges[abs(edgeNum2)].vertexNum[INTSIGNBITNOTSET(edgeNum2)]].p,
						&newEdgeNum1, -1 );
		if ( newEdgeNum1 == 0 ) {
			keep1 = true;
		}
	}
	if ( !keep2 ) {
		edgeNum1 = p2->edges[p2BeforeShare];
		edgeNum2 = p1->edges[p1AfterShare];
		GetEdge( model, model->vertices[model->edges[abs(edgeNum1)].vertexNum[INTSIGNBITSET(edgeNum1)]].p,
					model->vertices[model->edges[abs(edgeNum2)].vertexNum[INTSIGNBITNOTSET(edgeNum2)]].p,
						&newEdgeNum2, -1 );
		if ( newEdgeNum2 == 0 ) {
			keep2 = true;
		}
	}
	// [EN] Build the merged polygon's edge list. The (+ (!keep)) offsets skip the original edge at a corner that was replaced by a new edge; ranges wrap around the end of the polygon's edge array. Order: optional newEdgeNum2, p1 chain, optional newEdgeNum1, p2 chain.
	// [RU] Собираем список рёбер объединённого полигона. Смещения (+ (!keep)) пропускают исходное ребро в углу, заменённом новым ребром; диапазоны заворачиваются через конец массива рёбер полигона. Порядок: необязательное newEdgeNum2, цепочка p1, необязательное newEdgeNum1, цепочка p2.
	// set edges for new polygon
	newNumEdges = 0;
	if ( !keep2 ) {
		newEdges[newNumEdges++] = newEdgeNum2;
	}
	if ( p1AfterShare < p1BeforeShare ) {
		for ( i = p1AfterShare + (!keep2); i <= p1BeforeShare - (!keep1); i++ ) {
			newEdges[newNumEdges++] = p1->edges[i];
		}
	}
	else {
		for ( i = p1AfterShare + (!keep2); i < p1->numEdges; i++ ) {
			newEdges[newNumEdges++] = p1->edges[i];
		}
		for ( i = 0; i <= p1BeforeShare - (!keep1); i++ ) {
			newEdges[newNumEdges++] = p1->edges[i];
		}
	}
	if ( !keep1 ) {
		newEdges[newNumEdges++] = newEdgeNum1;
	}
	if ( p2AfterShare < p2BeforeShare ) {
		for ( i = p2AfterShare + (!keep1); i <= p2BeforeShare - (!keep2); i++ ) {
			newEdges[newNumEdges++] = p2->edges[i];
		}
	}
	else {
		for ( i = p2AfterShare + (!keep1); i < p2->numEdges; i++ ) {
			newEdges[newNumEdges++] = p2->edges[i];
		}
		for ( i = 0; i <= p2BeforeShare - (!keep2); i++ ) {
			newEdges[newNumEdges++] = p2->edges[i];
		}
	}

	// [EN] Allocate the merged polygon and copy p1's scalar header (plane, contents, material, stats...) with memcpy; edges, numEdges, checkcount and bounds are overwritten below.
	// [RU] Выделяем объединённый полигон и копируем скалярный заголовок p1 (плоскость, contents, материал, статистику...) через memcpy; рёбра, numEdges, checkcount и габариты перезаписываются ниже.
	newp = AllocPolygon( model, newNumEdges );
	memcpy( newp, p1, sizeof(cm_polygon_t) );
	memcpy( newp->edges, newEdges, newNumEdges * sizeof(int) );
	newp->numEdges = newNumEdges;
	newp->checkcount = 0;
	// [EN] Count one more user for every edge copied from the old polygons; edges created by GetEdge above already have numUsers == 1 and are skipped here. The old polygons' usage counts are decremented later by MergePolygonWithTreePolygons.
	// [RU] Увеличиваем счётчик пользователей для каждого ребра, скопированного из старых полигонов; созданные выше через GetEdge рёбра уже имеют numUsers == 1 и здесь пропускаются. Счётчики старых полигонов уменьшаются позже в MergePolygonWithTreePolygons.
	// increase usage count for the edges of this polygon
	for ( i = 0; i < newp->numEdges; i++ ) {
		if ( !keep1 && newp->edges[i] == newEdgeNum1 ) {
			continue;
		}
		if ( !keep2 && newp->edges[i] == newEdgeNum2 ) {
			continue;
		}
		model->edges[abs(newp->edges[i])].numUsers++;
	}
	// [EN] Merged bounds are the union of both polygons' bounds (idBounds operator+ returns the enclosing box).
	// [RU] Габариты объединённого полигона — объединение габаритов обоих полигонов (оператор+ idBounds возвращает объемлющую коробку).
	// create new bounds from the merged polygons
	newp->bounds = p1->bounds + p2->bounds;

	return newp;
}

/*
=============
idCollisionModelManagerLocal::MergePolygonWithTreePolygons
=============
*/
/*
====================
[EN] MergePolygonWithTreePolygons: searches the BSP tree for a polygon that can be merged with "polygon" (TryMergePolygons) and, on the first success, performs the merge: increments model->numMergedPolys, calls ReplacePolygons(model, model->node, polygon, p, newp) to repoint every reference in the whole tree from the two old polygons to the new one, decrements the edge usage count of every edge of both old polygons, frees both old polygons (FreePolygon) and returns true. The traversal goes down like other tree walks (bounds fully in front -> children[0], fully behind -> children[1], straddling -> recurse children[1] first and continue with children[0]). Original quirk: after a successful merge the caller's "polygon" pointer is freed (dangling), so the caller must restart its scan from the node list; MergeTreePolygons does exactly that.
     @param model [EN] model owning the tree and edge array.
                [RU] модель, которой принадлежат дерево и массив рёбер.
     @param node [EN] current BSP node to scan (start at model->node).
                [RU] текущий узел BSP для просмотра (начинать с model->node).
     @param polygon [EN] polygon to merge with another polygon of the tree.
                    [RU] полигон, который пытаемся слить с другим полигоном дерева.
     @return [EN] true if a merge happened (polygon and its partner are freed, tree updated); false if no partner was found.
             [RU] true, если слияние произошло (polygon и его партнёр освобождены, дерево обновлено); false, если партнёр не найден.
[RU] MergePolygonWithTreePolygons: ищет в BSP-дереве полигон, который можно слить с polygon (TryMergePolygons), и при первом успехе выполняет слияние: увеличивает model->numMergedPolys, вызывает ReplacePolygons(model, model->node, polygon, p, newp), чтобы перенаправить все ссылки дерева с двух старых полигонов на новый, уменьшает счётчик пользователей каждого ребра обоих старых полигонов, освобождает оба старых полигона (FreePolygon) и возвращает true. Спуск по дереву как в остальных обходах (габариты целиком спереди -> children[0], целиком сзади -> children[1], пересекают -> сначала рекурсия в children[1], затем children[0]). Особенность оригинала: после успешного слияния указатель polygon вызывающего освобождён (висячий), поэтому вызывающий обязан перезапустить просмотр списка узла; MergeTreePolygons так и делает.
====================
*/
// [EN] i: edge loop counter; pref: current polygon reference in the node list; p: candidate partner polygon; newp: merged polygon returned by TryMergePolygons (NULL if not mergeable).
// [RU] i: счётчик цикла по рёбрам; pref: текущая ссылка на полигон в списке узла; p: полигон-кандидат на партнёра; newp: объединённый полигон из TryMergePolygons (NULL, если слить нельзя).
bool idCollisionModelManagerLocal::MergePolygonWithTreePolygons( cm_model_t *model, cm_node_t *node, cm_polygon_t *polygon ) {
	int i;
	cm_polygonRef_t *pref;
	cm_polygon_t *p, *newp;

	while( 1 ) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			p = pref->p;
			//
			if ( p == polygon ) {
				continue;
			}
			//
			newp = TryMergePolygons( model, polygon, p );
			// [EN] TryMergePolygons does not modify anything; it only allocates and returns a new polygon or NULL. Only on success do the destructive steps follow below.
			// [RU] TryMergePolygons ничего не изменяет, а только создаёт и возвращает новый полигон или NULL. Разрушающие шаги ниже выполняются только при успехе.
			// if polygons were merged
			if ( newp ) {
				model->numMergedPolys++;
				// replace links to the merged polygons with links to the new polygon
				// [EN] ReplacePolygons rewrites the references across the WHOLE tree starting from model->node, not just the current node, because both polygons may be linked at several nodes.
				// [RU] ReplacePolygons переписывает ссылки по ВСЕМУ дереву от model->node, а не только в текущем узле, так как оба полигона могут быть привязаны к нескольким узлам.
				ReplacePolygons( model, model->node, polygon, p, newp );
				// [EN] The new polygon already incremented usage counts for the edges it copied (in TryMergePolygons), so old polygons now release their references; edges that end up with zero users are removed later by OptimizeArrays.
				// [RU] Новый полигон уже увеличил счётчики для скопированных рёбер (в TryMergePolygons), поэтому старые полигоны теперь освобождают свои ссылки; рёбра с нулевым числом пользователей позже удалит OptimizeArrays.
				// decrease usage count for edges of both merged polygons
				for ( i = 0; i < polygon->numEdges; i++ ) {
					model->edges[abs(polygon->edges[i])].numUsers--;
				}
				for ( i = 0; i < p->numEdges; i++ ) {
					model->edges[abs(p->edges[i])].numUsers--;
				}
				// free merged polygons
				FreePolygon( model, polygon );
				FreePolygon( model, p );

				return true;
			}
		}
		// if leaf node
		if ( node->planeType == -1 ) {
			break;
		}
		// [EN] Descend only when the polygon's bounds lie fully on one side of the node plane; polygons crossing the plane are linked into both subtrees.
		// [RU] Спускаемся, только когда габариты полигона целиком по одну сторону плоскости узла; полигоны, пересекающие плоскость, привязаны к обоим поддеревьям.
		if ( polygon->bounds[0][node->planeType] > node->planeDist ) {
			node = node->children[0];
		}
		else if ( polygon->bounds[1][node->planeType] < node->planeDist ) {
			node = node->children[1];
		}
		else {
			// [EN] Straddling the plane: first look for a merge partner in the back subtree; if found, stop. Otherwise continue iteratively with the front subtree.
			// [RU] Полигон пересекает плоскость: сначала ищем партнёра в тыльном поддереве; если нашли — останавливаемся. Иначе продолжаем итеративно с лицевым поддеревом.
			if ( MergePolygonWithTreePolygons( model, node->children[1], polygon ) ) {
				return true;
			}
			node = node->children[0];
		}
	}
	return false;
}

/*
=============
idCollisionModelManagerLocal::MergeTreePolygons

  try to merge any two polygons with the same surface flags and the same contents
=============
*/
/*
====================
[EN] MergeTreePolygons: repeatedly scans the polygons stored at every node of the BSP tree and tries to merge each polygon with any other polygon of the model via MergePolygonWithTreePolygons (which always searches from the root model->node). checkcount deduplicates polygons per outer pass (checkCount is incremented by the caller FinishModel before calling). After a successful merge the current for-loop is broken and the do-while restarts the scan of the same node because the polygon list was modified and the tested polygon was freed. Then recursion into children[1] and iterative continuation with children[0], as in other tree walks. Original note translated: "try to merge any two polygons with the same surface flags and the same contents" (the implementation compares the material pointer, which carries surface flags and content flags, plus plane coplanarity and shared-edge geometry).
     @param model [EN] model being optimized.
                [RU] оптимизируемая модель.
     @param node [EN] current BSP node (start at model->node).
                [RU] текущий узел BSP (начинать с model->node).
     @return [EN] none; [RU] ничего.
[RU] MergeTreePolygons: многократно просматривает полигоны каждого узла BSP-дерева и пытается слить каждый полигон с любым другим полигоном модели через MergePolygonWithTreePolygons (всегда ищущую с корня model->node). checkcount исключает повторную обработку полигона за проход (checkCount увеличивает вызывающий FinishModel). После успешного слияния цикл for прерывается, и do-while перезапускает просмотр того же узла, так как список полигонов изменился, а проверенный полигон был освобождён. Затем рекурсия в children[1] и итеративное продолжение с children[0], как в остальных обходах. Перевод исходного примечания: «пытается слить любые два полигона с одинаковыми флаговыми признаками поверхности и одинаковым содержимым» (на практике сравнивается указатель материала, несущего флаги поверхности и содержимого, плюс компланарность плоскостей и геометрия общего ребра).
====================
*/
// [EN] pref: current polygon reference; p: polygon being tested; merge: true if the last scan merged something and the node scan must be repeated.
// [RU] pref: текущая ссылка на полигон; p: проверяемый полигон; merge: true, если последний просмотр что-то слил и просмотр узла нужно повторить.
void idCollisionModelManagerLocal::MergeTreePolygons( cm_model_t *model, cm_node_t *node ) {
	cm_polygonRef_t *pref;
	cm_polygon_t *p;
	bool merge;

	while( 1 ) {
		do {
			merge = false;
			for ( pref = node->polygons; pref; pref = pref->next ) {
				p = pref->p;
				// if we checked this polygon already
				// [EN] Polygon already tested in this pass (checkCount): skip. New polygons created by merges have checkcount 0 and will be tested again, which is intended.
				// [RU] Полигон уже проверялся в этом проходе (checkCount): пропускаем. Новые полигоны после слияния имеют checkcount 0 и будут проверены снова — так и задумано.
				if ( p->checkcount == checkCount ) {
					continue;
				}
				p->checkcount = checkCount;
				// try to merge this polygon with other polygons in the tree
				if ( MergePolygonWithTreePolygons( model, model->node, p ) ) {
					merge = true;
					break;
				}
			}
		// [EN] Repeat scanning this node while merges keep happening; each successful merge changes the list and frees the old polygon pointers.
		// [RU] Повторяем просмотр узла, пока происходят слияния; каждое успешное слияние меняет список и освобождает старые указатели полигонов.
		} while (merge);
		// if leaf node
		if ( node->planeType == -1 ) {
			break;
		}
		MergeTreePolygons( model, node->children[1] );
		node = node->children[0];
	}
}

// [EN] Section: find internal edges. An internal edge is shared by two polygons of the same contents whose planes face towards each other; the trace code never has to test collisions against it, so marking internal edges speeds up traces and allows OptimizeArrays to drop unused edges.
// [RU] Раздел: поиск внутренних рёбер. Внутреннее ребро — общее для двух полигонов с одинаковым содержимым, чьи плоскости обращены друг к другу; трассировке никогда не нужно проверять столкновение с ним, поэтому пометка внутренних рёбер ускоряет трассировку и позволяет OptimizeArrays удалить неиспользуемые рёбра.
/*
===============================================================================

Find internal edges

===============================================================================
*/

// [EN] Original pseudo-code translated: if (two polygons have the same contents) if (the normals of the two polygon planes face towards each other) if (an edge is shared between the polygons) if (the edge is not shared in the same direction) then this is an internal edge; else if (this edge is on the plane of the other polygon) if (this edge is fully inside the winding of the other polygon) then this edge is an internal edge.
// [RU] Перевод исходного псевдокода: если (два полигона имеют одинаковое содержимое) и (нормали плоскостей двух полигонов обращены навстречу друг другу), то если (ребро общее для полигонов) и (ребро используется не в одном и том же направлении) — это внутреннее ребро; иначе если (это ребро лежит в плоскости другого полигона) и (ребро целиком внутри контура другого полигона) — это внутреннее ребро.
/*

	if (two polygons have the same contents)
		if (the normals of the two polygon planes face towards each other)
			if (an edge is shared between the polygons)
				if (the edge is not shared in the same direction)
					then this is an internal edge
			else
				if (this edge is on the plane of the other polygon)
					if (this edge if fully inside the winding of the other polygon)
						then this edge is an internal edge

*/

/*
=============
idCollisionModelManagerLocal::PointInsidePolygon
=============
*/
/*
====================
[EN] PointInsidePolygon: returns true if point v lies inside (or on the boundary within VERTEX_EPSILON of) the convex polygon p. For every directed edge of p it builds dir1 = v2 - v1, dir2 = dir1 x polygonNormal (this points to the inside for a convex polygon whose vertices are wound around the plane normal) and tests vec = v - v1 against dir2; if vec . dir2 > VERTEX_EPSILON the point is outside. The parameter v is a non-const reference in the original signature but is not modified.
     @param model [EN] model owning the vertices/edges used by p.
                [RU] модель, которой принадлежат вершины/рёбра полигона p.
     @param p [EN] convex planar polygon to test against.
                [RU] выпуклый плоский полигон для проверки.
     @param v [EN] point in the plane of p to test (read-only in practice).
              [RU] точка в плоскости p, которую проверяем (фактически только читается).
     @return [EN] true if v is inside p, false if it is clearly outside.
             [RU] true, если v внутри p; false, если точка явно снаружи.
[RU] PointInsidePolygon: возвращает true, если точка v лежит внутри (или на границе с точностью VERTEX_EPSILON) выпуклого полигона p. Для каждого направленного ребра p строится dir1 = v2 - v1, dir2 = dir1 x polygonNormal (для выпуклого полигона, обойдённого вокруг нормали, это направление внутрь) и проверяется vec = v - v1 относительно dir2; если vec . dir2 > VERTEX_EPSILON, точка снаружи. Параметр v в оригинальной сигнатуре — неконстантная ссылка, но не изменяется.
====================
*/
// [EN] i: edge index loop counter; edgeNum: signed edge index of p; v1/v2: start/end vertex pointers of the current edge; dir1: edge direction; dir2: inward normal of the edge in the polygon plane; vec: vector from the edge start to tested point v; edge: edge record of the current edge.
// [RU] i: счётчик рёбер полигона; edgeNum: знаковый индекс ребра p; v1/v2: указатели на начальную/конечную вершину текущего ребра; dir1: направление ребра; dir2: внутренняя нормаль ребра в плоскости полигона; vec: вектор от начала ребра к проверяемой точке v; edge: запись текущего ребра.
bool idCollisionModelManagerLocal::PointInsidePolygon( cm_model_t *model, cm_polygon_t *p, idVec3 &v ) {
	int i, edgeNum;
	idVec3 *v1, *v2, dir1, dir2, vec;
	cm_edge_t *edge;

	for ( i = 0; i < p->numEdges; i++ ) {
		edgeNum = p->edges[i];
		edge = model->edges + abs(edgeNum);
		//
		// [EN] Directed edge endpoints: start vertex = vertexNum[INTSIGNBITSET(edgeNum)] (index 0 for positive edge, 1 for negative), end vertex = vertexNum[INTSIGNBITNOTSET(edgeNum)].
		// [RU] Концы направленного ребра: начальная вершина = vertexNum[INTSIGNBITSET(edgeNum)] (индекс 0 для положительного ребра, 1 для отрицательного), конечная = vertexNum[INTSIGNBITNOTSET(edgeNum)].
		v1 = &model->vertices[edge->vertexNum[INTSIGNBITSET(edgeNum)]].p;
		v2 = &model->vertices[edge->vertexNum[INTSIGNBITNOTSET(edgeNum)]].p;
		dir1 = (*v2) - (*v1);
		vec = v - (*v1);
		dir2 = dir1.Cross( p->plane.Normal() );
		if ( vec * dir2 > VERTEX_EPSILON ) {
			return false;
		}
	}
	return true;
}

/*
=============
idCollisionModelManagerLocal::FindInternalEdgesOnPolygon
=============
*/
/*
====================
[EN] FindInternalEdgesOnPolygon: checks all non-internal edges of polygon p1 against polygon p2 (both must have the same contents; caller checks that) and marks edges that are internal as cm_edge_t::internal = true, incrementing model->numInternalEdges. Quick bounds test first: if bounds of p1 and p2 do not overlap/touch on any axis, return. For every edge of p1: skip if already internal; find its start v1 and end v2; skip if either endpoint lies outside p2's bounds expanded by VERTEX_EPSILON. If the edge is shared with p2 (found by absolute index in p2's edge list): skip it when it has more than 2 users (cannot decide from one pair; original note: could still be internal but we'd have to test all polygons using the edge) or when both polygons traverse it in the same direction (polygons can lie on top of each other or one obscures the other). If the edge is NOT shared: both vertices must lie on p2's plane within VERTEX_EPSILON. Then the plane normals must "face towards each other": dir1 = v2 - v1; dir2 = p1Normal x dir1; if p2Normal . dir2 < 0 the edge is rejected. Original quirk: the rejection uses "break" (with "//continue;" commented out in the original), so it stops checking the remaining edges of p1 instead of only skipping this edge. If the edge was not shared, both endpoints must also be inside p2's winding (PointInsidePolygon). Finally the edge is marked internal and counted. Original FIXME (kept): doubled geometry causes problems.
     @param model [EN] model owning the edge array.
                [RU] модель, которой принадлежит массив рёбер.
     @param p1 [EN] polygon whose edges are being classified; its normal and edges drive the tests.
                [RU] полигон, чьи рёбра классифицируются; его нормаль и рёбра используются в проверках.
     @param p2 [EN] neighbouring polygon that may share or contain edges of p1.
                [RU] соседний полигон, который может делить рёбра с p1 или содержать их.
     @return [EN] none; [RU] ничего.
[RU] FindInternalEdgesOnPolygon: проверяет все не-внутренние рёбра полигона p1 относительно полигона p2 (у них должно быть одинаковое содержимое; это проверяет вызывающий) и помечает внутренние рёбра как cm_edge_t::internal = true, увеличивая model->numInternalEdges. Сначала быстрая проверка габаритов: если габариты p1 и p2 не пересекаются/не соприкасаются ни по одной оси — выход. Для каждого ребра p1: пропустить уже внутреннее; найти начало v1 и конец v2; пропустить, если хотя бы один конец вне габаритов p2, расширенных на VERTEX_EPSILON. Если ребро общее с p2 (поиск по модулю индекса в списке рёбер p2): пропустить, если у него больше 2 пользователей (нельзя решить по одной паре; замечание оригинала: оно всё ещё может быть внутренним, но пришлось бы проверять все полигоны, использующие ребро) или если оба полигона проходят его в одном направлении (полигоны могут лежать друг на друге или один перекрывает другой). Если ребро НЕ общее: обе вершины должны лежать в плоскости p2 с точностью VERTEX_EPSILON. Затем нормали плоскостей должны «смотреть навстречу»: dir1 = v2 - v1; dir2 = p1Normal x dir1; если p2Normal . dir2 < 0, ребро отклоняется. Особенность оригинала: при отклонении стоит "break" (а "//continue;" закомментирован в оригинале), поэтому проверка оставшихся рёбер p1 прекращается, а не пропускается только это ребро. Если ребро не общее, обе его вершины должны также лежать внутри контура p2 (PointInsidePolygon). В конце ребро помечается внутренним и учитывается в счётчике. Исходный FIXME (сохранён): удвоенная геометрия создаёт проблемы.
====================
*/
// [EN] i: edge loop index over p1; j: edge loop index over p2; k: scratch index / axis counter / absolute edge index; edgeNum: signed edge index in p1; edge: edge record; v1/v2: edge start/end vertex pointers; dir1: edge direction; dir2: test normal perpendicular to the edge; d: temporary distance/bounds value.
// [RU] i: индекс ребра p1; j: индекс ребра p2; k: вспомогательный индекс / счётчик осей / модуль индекса ребра; edgeNum: знаковый индекс ребра в p1; edge: запись ребра; v1/v2: указатели на начало/конец ребра; dir1: направление ребра; dir2: проверочная нормаль, перпендикулярная ребру; d: временное расстояние/значение габаритов.
void idCollisionModelManagerLocal::FindInternalEdgesOnPolygon( cm_model_t *model, cm_polygon_t *p1, cm_polygon_t *p2 ) {
	int i, j, k, edgeNum;
	cm_edge_t *edge;
	idVec3 *v1, *v2, dir1, dir2;
	float d;

	// bounds of polygons should overlap or touch
	for ( i = 0; i < 3; i++ ) {
		if ( p1->bounds[0][i] > p2->bounds[1][i] ) {
			return;
		}
		if ( p1->bounds[1][i] < p2->bounds[0][i] ) {
			return;
		}
	}
	//
	// [EN] Original FIXME translated: "doubled geometry causes problems" (overlapping coplanar faces confuse the shared/non-shared edge logic below).
	// [RU] Перевод исходного FIXME: «удвоенная геометрия создаёт проблемы» (перекрывающиеся компланарные грани запутывают логику общих/необщих рёбер ниже).
	// FIXME: doubled geometry causes problems
	//
	for ( i = 0; i < p1->numEdges; i++ ) {
		edgeNum = p1->edges[i];
		edge = model->edges + abs(edgeNum);
		// if already an internal edge
		if ( edge->internal ) {
			continue;
		}
		//
		v1 = &model->vertices[edge->vertexNum[INTSIGNBITSET(edgeNum)]].p;
		v2 = &model->vertices[edge->vertexNum[INTSIGNBITNOTSET(edgeNum)]].p;
		// [EN] Both endpoints of the edge must be inside p2's bounds expanded by VERTEX_EPSILON; the loop breaks with k < 3 when one axis fails, and the edge is then skipped.
		// [RU] Оба конца ребра должны лежать внутри габаритов p2, расширенных на VERTEX_EPSILON; при неудаче по оси цикл прерывается с k < 3, и ребро пропускается.
		// if either of the two vertices is outside the bounds of the other polygon
		for ( k = 0; k < 3; k++ ) {
			d = p2->bounds[1][k] + VERTEX_EPSILON;
			if ( (*v1)[k] > d || (*v2)[k] > d ) {
				break;
			}
			d = p2->bounds[0][k] - VERTEX_EPSILON;
			if ( (*v1)[k] < d || (*v2)[k] < d ) {
				break;
			}
		}
		if ( k < 3 ) {
			continue;
		}
		//
		k = abs(edgeNum);
		for ( j = 0; j < p2->numEdges; j++ ) {
			if ( k == abs(p2->edges[j]) ) {
				break;
			}
		}
		// [EN] Shared edge case: j < p2->numEdges means the same absolute edge index appears in p2. The edge is internal unless it has more than two users or both polygons use it in the same direction (in which case the two polygons are back-to-back or overlaid and the edge stays a real collision edge).
		// [RU] Случай общего ребра: j < p2->numEdges означает, что тот же по модулю индекс ребра есть в p2. Ребро внутреннее, если у него не больше двух пользователей и полигоны используют его в противоположных направлениях (при одинаковом направлении полигоны лежат «спина к спине» или наложены, и ребро остаётся реальным ребром столкновений).
		// if the edge is shared between the two polygons
		if ( j < p2->numEdges ) {
			// if the edge is used by more than 2 polygons
			// [EN] More than 2 users: original note - could still be internal but all polygons using the edge would have to be tested; skipped conservatively.
			// [RU] Больше 2 пользователей: замечание оригинала — ребро всё ещё могло бы быть внутренним, но пришлось бы проверять все использующие его полигоны; консервативно пропускаем.
			if ( edge->numUsers > 2 ) {
				// could still be internal but we'd have to test all polygons using the edge
				continue;
			}
			// if the edge goes in the same direction for both polygons
			if ( edgeNum == p2->edges[j] ) {
				// the polygons can lay ontop of each other or one can obscure the other
				continue;
			}
		}
		// the edge was not shared
		// [EN] Not shared: both endpoints of the edge must lie on p2's plane within VERTEX_EPSILON; otherwise no internal edge.
		// [RU] Ребро не общее: оба его конца должны лежать в плоскости p2 с точностью VERTEX_EPSILON; иначе это не внутреннее ребро.
		else {
			// both vertices should be on the plane of the other polygon
			d = p2->plane.Distance( *v1 );
			if ( idMath::Fabs(d) > VERTEX_EPSILON ) {
				continue;
			}
			d = p2->plane.Distance( *v2 );
			if ( idMath::Fabs(d) > VERTEX_EPSILON ) {
				continue;
			}
		}
		// [EN] Facing test: dir2 = p1Normal x edgeDirection points towards the interior of p1 from the edge; if p2's normal has a negative dot with it, the planes do not face each other. Original quirk: the code does "break" (with "//continue;" commented out above it), aborting the whole edge loop of p1 instead of skipping only this edge.
		// [RU] Проверка ориентации: dir2 = p1Normal x направление ребра смотрит внутрь p1 от ребра; если нормаль p2 даёт отрицательное скалярное произведение с dir2, плоскости не обращены навстречу. Особенность оригинала: стоит "break" (а "//continue;" закомментирован выше), то есть прерывается весь цикл по рёбрам p1, а не пропускается только это ребро.
		// the two polygon plane normals should face towards each other
		dir1 = (*v2) - (*v1);
		dir2 = p1->plane.Normal().Cross( dir1 );
		if ( p2->plane.Normal() * dir2 < 0 ) {
			//continue;
			break;
		}
		// if the edge was not shared
		// [EN] Non-shared edge must lie completely inside the other polygon: both endpoints are checked with PointInsidePolygon against p2.
		// [RU] Необщее ребро должно целиком лежать внутри другого полигона: обе вершины проверяются PointInsidePolygon относительно p2.
		if ( j >= p2->numEdges ) {
			// both vertices of the edge should be inside the winding of the other polygon
			if ( !PointInsidePolygon( model, p2, *v1 ) ) {
				continue;
			}
			if ( !PointInsidePolygon( model, p2, *v2 ) ) {
				continue;
			}
		}
		// [EN] All tests passed: mark the edge internal (the trace code ignores internal edges) and count it in the model statistics.
		// [RU] Все проверки пройдены: помечаем ребро внутренним (код трассировки игнорирует внутренние рёбра) и увеличиваем счётчик модели.
		// we got another internal edge
		edge->internal = true;
		model->numInternalEdges++;
	}
}

/*
=============
idCollisionModelManagerLocal::FindInternalPolygonEdges
=============
*/
/*
====================
[EN] FindInternalPolygonEdges: for one polygon, scans the whole BSP tree below node for polygons with the same contents and calls FindInternalEdgesOnPolygon(model, polygon, p) for each neighbour. Polygons whose material is two-sided (CT_TWO_SIDED) or creates back sides (ShouldCreateBackSides) are skipped immediately: such surfaces generate mirrored/back polygons and their edges should not be treated as internal. Original FIXME: each pair of polygons can be checked multiple times because this scan does not use an extra checkcount for the pair (only the outer FindInternalEdges pass marks polygons with checkCount).
     @param model [EN] model owning the geometry.
                [RU] модель, которой принадлежит геометрия.
     @param node [EN] current BSP node to scan.
                [RU] текущий узел BSP для просмотра.
     @param polygon [EN] polygon whose edges are being classified.
                    [RU] полигон, чьи рёбра классифицируются.
     @return [EN] none; [RU] ничего.
[RU] FindInternalPolygonEdges: для одного полигона просматривает всё BSP-дерево ниже node в поисках полигонов с тем же содержимым и вызывает FindInternalEdgesOnPolygon(model, polygon, p) для каждого соседа. Полигоны с двусторонним материалом (CT_TWO_SIDED) или создающие обратные стороны (ShouldCreateBackSides) сразу пропускаются: такие поверхности порождают зеркальные/обратные полигоны, и их рёбра не следует считать внутренними. Исходный FIXME: каждая пара полигонов может проверяться многократно, так как для пары не используется отдельный checkcount (отметку checkCount ставит только внешний проход FindInternalEdges).
====================
*/
// [EN] pref: current polygon reference; p: candidate neighbour polygon.
// [RU] pref: текущая ссылка на полигон; p: полигон-кандидат в соседи.
void idCollisionModelManagerLocal::FindInternalPolygonEdges( cm_model_t *model, cm_node_t *node, cm_polygon_t *polygon ) {
	cm_polygonRef_t *pref;
	cm_polygon_t *p;

	// [EN] Skip two-sided materials and materials that generate back-side polygons: their duplicated/mirrored geometry would make internal-edge classification unreliable.
	// [RU] Пропускаем двусторонние материалы и материалы, создающие обратные стороны: их продублированная/зеркальная геометрия сделала бы классификацию внутренних рёбер ненадёжной.
	if ( polygon->material->GetCullType() == CT_TWO_SIDED || polygon->material->ShouldCreateBackSides() ) {
		return;
	}

	while( 1 ) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			p = pref->p;
			//
			// FIXME: use some sort of additional checkcount because currently
			//			polygons can be checked multiple times
			//
			// if the polygons don't have the same contents
			// [EN] Only polygons with identical contents flags may share internal edges.
			// [RU] Только полигоны с одинаковыми флагами содержимого могут иметь общие внутренние рёбра.
			if ( p->contents != polygon->contents ) {
				continue;
			}
			if ( p == polygon ) {
				continue;
			}
			FindInternalEdgesOnPolygon( model, polygon, p );
		}
		// if leaf node
		if ( node->planeType == -1 ) {
			break;
		}
		// [EN] Standard BSP descent for the tested polygon's bounds: fully in front -> children[0]; fully behind -> children[1]; straddling -> recurse into children[1] and continue with children[0].
		// [RU] Обычный спуск по BSP для габаритов проверяемого полигона: целиком спереди -> children[0]; целиком сзади -> children[1]; пересекает плоскость -> рекурсия в children[1] и продолжение с children[0].
		if ( polygon->bounds[0][node->planeType] > node->planeDist ) {
			node = node->children[0];
		}
		else if ( polygon->bounds[1][node->planeType] < node->planeDist ) {
			node = node->children[1];
		}
		else {
			FindInternalPolygonEdges( model, node->children[1], polygon );
			node = node->children[0];
		}
	}
}

/*
=============
idCollisionModelManagerLocal::FindContainedEdges
=============
*/
/*
====================
[EN] FindContainedEdges: alternative/additional pass that marks edges internal when the whole edge is inside solid .proc space. For every non-internal edge of p it builds a degenerate two-point winding from the edge's start and end vertices and calls ChoppedAwayByProcBSP(w, p->plane, p->contents); if the edge is fully inside solid space it sets edge->internal = true. NOTE: model->numInternalEdges is not incremented here, and in the current code this function is never called - its call is commented out in FindInternalEdges (dead code kept from earlier versions).
     @param model [EN] model owning the edge/vertex arrays.
                [RU] модель, которой принадлежат массивы рёбер и вершин.
     @param p [EN] polygon whose edges are tested.
                [RU] полигон, чьи рёбра проверяются.
     @return [EN] none; [RU] ничего.
[RU] FindContainedEdges: альтернативный/дополнительный проход, помечающий рёбра внутренними, если всё ребро лежит внутри твёрдого пространства .proc. Для каждого не-внутреннего ребра p строится вырожденный контур из двух точек (начало и конец ребра) и вызывается ChoppedAwayByProcBSP(w, p->plane, p->contents); если ребро целиком в твёрдом пространстве, ставится edge->internal = true. ВАЖНО: model->numInternalEdges здесь не увеличивается, и в текущем коде функция нигде не вызывается — её вызов закомментирован в FindInternalEdges (мёртвый код прежних версий).
====================
*/
// [EN] i: edge index loop counter; edgeNum: signed edge index of p; edge: edge record; w: two-point winding representing the edge segment.
// [RU] i: счётчик рёбер p; edgeNum: знаковый индекс ребра p; edge: запись ребра; w: двухточечный контур, представляющий отрезок ребра.
void idCollisionModelManagerLocal::FindContainedEdges( cm_model_t *model, cm_polygon_t *p ) {
	int i, edgeNum;
	cm_edge_t *edge;
	idFixedWinding w;

	for ( i = 0; i < p->numEdges; i++ ) {
		edgeNum = p->edges[i];
		edge = model->edges + abs(edgeNum);
		if ( edge->internal ) {
			continue;
		}
		w.Clear();
		w += model->vertices[edge->vertexNum[INTSIGNBITSET(edgeNum)]].p;
		w += model->vertices[edge->vertexNum[INTSIGNBITNOTSET(edgeNum)]].p;
		if ( ChoppedAwayByProcBSP( w, p->plane, p->contents ) ) {
			edge->internal = true;
		}
	}
}

/*
=============
idCollisionModelManagerLocal::FindInternalEdges
=============
*/
/*
====================
[EN] FindInternalEdges: entry point for the internal-edge pass. Walks the BSP tree (iterative child[0], recursive child[1]) and for every polygon not yet processed in this checkCount pass marks it (checkcount = checkCount) and calls FindInternalPolygonEdges(model, model->node, p) which scans the whole tree for matching neighbours. checkCount must be incremented by the caller (FinishModel does it) before this call. Note: the call to FindContainedEdges(model, p) is commented out in the original code, so only polygon-pair sharing logic runs.
     @param model [EN] model being optimized.
                [RU] оптимизируемая модель.
     @param node [EN] current BSP node (start at model->node).
                [RU] текущий узел BSP (начинать с model->node).
     @return [EN] none; [RU] ничего.
[RU] FindInternalEdges: точка входа прохода поиска внутренних рёбер. Обходит BSP-дерево (итеративно child[0], рекурсивно child[1]) и для каждого ещё не обработанного в этом проходе checkCount полигона ставит отметку (checkcount = checkCount) и вызывает FindInternalPolygonEdges(model, model->node, p), которая сканирует всё дерево в поисках подходящих соседей. Перед вызовом вызывающий (FinishModel) должен увеличить checkCount. Примечание: вызов FindContainedEdges(model, p) закомментирован в оригинале, поэтому работает только логика общих рёбер пары полигонов.
====================
*/
// [EN] pref: current polygon reference; p: polygon being processed.
// [RU] pref: текущая ссылка на полигон; p: обрабатываемый полигон.
void idCollisionModelManagerLocal::FindInternalEdges( cm_model_t *model, cm_node_t *node ) {
	cm_polygonRef_t *pref;
	cm_polygon_t *p;

	while( 1 ) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			p = pref->p;
			// if we checked this polygon already
			if ( p->checkcount == checkCount ) {
				continue;
			}
			p->checkcount = checkCount;

			// [EN] Start the neighbour search from the model root (model->node) for every polygon; checkcount on polygons prevents re-processing within this pass.
			// [RU] Поиск соседей для каждого полигона начинается с корня модели (model->node); checkcount полигонов предотвращает повторную обработку за проход.
			FindInternalPolygonEdges( model, model->node, p );

			//FindContainedEdges( model, p );
		}
		// if leaf node
		if ( node->planeType == -1 ) {
			break;
		}
		FindInternalEdges( model, node->children[1] );
		node = node->children[0];
	}
}

// [EN] Section: spatial subdivision. The axial BSP tree sorts polygon and brush references into nodes split along the X, Y or Z axis so traces and content queries only visit nearby geometry.
// [RU] Раздел: пространственное разбиение. Осевое BSP-дерево распределяет ссылки на полигоны и браши по узлам, секущим пространство по оси X, Y или Z, чтобы трассировка и запросы содержимого посещали только близкую геометрию.
/*
===============================================================================

Spatial subdivision

===============================================================================
*/

/*
================
CM_FindSplitter
================
*/
/*
====================
[EN] CM_FindSplitter (static): chooses an axis-aligned split plane for a tree node. First it sorts the three axes by node extent descending (simple bubble-like pass). If even the largest extent is smaller than MIN_NODE_SIZE (64 world units) but the node holds more than MAX_NODE_POLYGONS (128) polygons, forceSplit is enabled so tiny nodes with too many polygons are still split. Then, starting from the largest axis, it searches candidate split coordinates among the bounding-box planes of brushes and polygons stored at this node AND its ancestors (so a consistently placed split can be reused deeper). A candidate must lie strictly inside the node bounds; its "t" is the doubled distance from the node center (smaller t = more centered), and the most centered candidate is kept in *planeType/*planeDist. For each axis: if no candidate was found (bestt == size[i]) or !forceSplit && bestt < MIN_NODE_SIZE, stop trying further axes. When a candidate was found: forced splits return immediately; otherwise the split is accepted only if both sides are at least MIN_NODE_SIZE*0.5 away from the plane (do not create splitters very close to the node bounds). Returns true when a splitter was selected. Original quirk: for each axis iteration bestt is reset to size[i], while *planeType/*planeDist are only written when a better candidate is found; if an axis is rejected by the half-min-size check, *planeType/*planeDist keep that rejected candidate until another axis writes them, and the function still returns false only if no axis passes.
     @param node [EN] node being split (its list and its ancestors' lists are scanned).
                [RU] разбиваемый узел (просматриваются его списки и списки предков).
     @param bounds [EN] bounds of the region represented by node.
                   [RU] габариты области, представляемой узлом.
     @param planeType [EN] output: axis index 0=X, 1=Y, 2=Z of the chosen split plane.
                      [RU] выход: индекс оси выбранной секущей плоскости 0=X, 1=Y, 2=Z.
     @param planeDist [EN] output: coordinate of the chosen split plane along planeType.
                      [RU] выход: координата выбранной секущей плоскости по оси planeType.
     @return [EN] true if a valid splitter was found, false if the node should become a leaf.
             [RU] true, если подходящая секущая найдена; false, если узел должен стать листом.
[RU] CM_FindSplitter (static): выбирает параллельную оси секущую плоскость для узла дерева. Сначала три оси сортируются по убыванию протяжённости узла (простой пузырьковый проход). Если даже наибольшая протяжённость меньше MIN_NODE_SIZE (64 мировых юнита), но в узле больше MAX_NODE_POLYGONS (128) полигонов, включается forceSplit — такие маленькие узлы всё равно делятся. Затем начиная с самой длинной оси перебираются координаты-кандидаты из габаритов брашей и полигонов этого узла И его предков (чтобы удачное разбиение можно было переиспользовать глубже). Кандидат должен лежать строго внутри габаритов узла; его "t" — удвоенное расстояние до центра узла (меньше t = ближе к центру), и самый центрированный кандидат сохраняется в *planeType/*planeDist. Для каждой оси: если кандидат не найден (bestt == size[i]) или !forceSplit && bestt < MIN_NODE_SIZE, дальнейшие оси не перебираются. Если кандидат найден: при forceSplit сразу возвращается true; иначе разбиение принимается только если обе стороны не ближе MIN_NODE_SIZE*0.5 к плоскости (не создаём секущие вплотную к границам узла). Возвращает true, если секущая выбрана. Особенность оригинала: в каждой итерации по оси bestt сбрасывается в size[i], а *planeType/*planeDist пишутся только при найденном кандидате; если ось отклонена проверкой полуминимального размера, значения могут остаться от отклонённого кандидата, но функция вернёт false, только если ни одна ось не прошла.
====================
*/
// [EN] i, j: loop counters; type: axis currently being tried (0..2); axis[3]: axis indices sorted by extent descending; polyCount: number of polygons at the node (only counted for tiny nodes); dist: candidate plane coordinate; t: centering measure abs((max-dist)-(dist-min)); bestt: best (smallest) centering measure found so far on the current axis; size[3]: node extents along the three AXES sorted descending (size[i] corresponds to axis[i]); bref: brush reference from the node or an ancestor; pref: polygon reference; n: current node walking up the parent chain; forceSplit: allow splitting nodes smaller than MIN_NODE_SIZE when they contain too many polygons.
// [RU] i, j: счётчики циклов; type: текущая пробуемая ось (0..2); axis[3]: индексы осей, отсортированные по убыванию протяжённости; polyCount: число полигонов узла (считается только для маленьких узлов); dist: координата плоскости-кандидата; t: мера центрированности abs((max-dist)-(dist-min)); bestt: лучшая (наименьшая) мера центрированности на текущей оси; size[3]: протяжённости узла по трём ОСЯМ, отсортированные по убыванию (size[i] соответствует axis[i]); bref: ссылка на браш узла или предка; pref: ссылка на полигон; n: текущий узел при подъёме по цепочке parent; forceSplit: разрешить деление узлов меньше MIN_NODE_SIZE, если в них слишком много полигонов.
static int CM_FindSplitter( const cm_node_t *node, const idBounds &bounds, int *planeType, float *planeDist ) {
	int i, j, type, axis[3], polyCount;
	float dist, t, bestt, size[3];
	cm_brushRef_t *bref;
	cm_polygonRef_t *pref;
	const cm_node_t *n;
	bool forceSplit = false;

	for ( i = 0; i < 3; i++ ) {
		size[i] = bounds[1][i] - bounds[0][i];
		axis[i] = i;
	}
	// [EN] Sort the three axes by node extent so the longest axis is tried first (axis[] keeps the original axis index, size[] the matching extent).
	// [RU] Сортируем три оси по протяжённости узла, чтобы самой длинной осью пробовать первой (axis[] хранит исходный индекс оси, size[] — соответствующую протяжённость).
	// sort on largest axis
	for ( i = 0; i < 2; i++ ) {
		if ( size[i] < size[i+1] ) {
			t = size[i];
			size[i] = size[i+1];
			size[i+1] = t;
			j = axis[i];
			axis[i] = axis[i+1];
			axis[i+1] = j;
			i = -1;
		}
	}
	// [EN] Node too small for normal splits: if it still contains more than MAX_NODE_POLYGONS (128) polygons, force a split anyway to avoid huge leaf lists.
	// [RU] Узел слишком мал для обычных разбиений: если в нём всё ещё больше MAX_NODE_POLYGONS (128) полигонов, разбиение форсируется, чтобы не допускать огромных списков в листе.
	// if the node is too small for further splits
	if ( size[0] < MIN_NODE_SIZE ) {
		polyCount = 0;
		for ( pref = node->polygons; pref; pref = pref->next) {
			polyCount++;
		}
		if ( polyCount > MAX_NODE_POLYGONS ) {
			forceSplit = true;
		}
	}
	// [EN] Try each axis starting with the longest. bestt starts at the axis extent; any valid candidate has a smaller centering measure t, so bestt < size[i] at the end means "found a candidate".
	// [RU] Пробуем каждую ось, начиная с самой длинной. bestt начинается с протяжённости оси; у любого допустимого кандидата мера t меньше, поэтому bestt < size[i] в конце означает «кандидат найден».
	// find an axial aligned splitter
	for ( i = 0; i < 3; i++ ) {
		// start with the largest axis first
		type = axis[i];
		bestt = size[i];
		// [EN] Without forced split, stop as soon as the current axis is shorter than MIN_NODE_SIZE (the remaining axes are even shorter because they are sorted descending).
		// [RU] Без форсированного разбиения останавливаемся, как только текущая ось короче MIN_NODE_SIZE (остальные оси ещё короче, так как отсортированы по убыванию).
		// if the node is small anough in this axis direction
		if ( !forceSplit && bestt < MIN_NODE_SIZE ) {
			break;
		}
		// [EN] Candidate split coordinates come from brush bounding boxes at this node and at all ancestor nodes (n = node; n; n = n->parent). Both min and max coordinates of a brush bounds are considered; a coordinate already equal to/outside the node bounds is useless.
		// [RU] Координаты-кандидаты берутся из габаритов брашей этого узла и всех узлов-предков (n = node; n; n = n->parent). Рассматриваются обе координаты (min и max) габаритов браша; координата на границе узла или вне её бесполезна.
		// find an axial splitter from the brush bounding boxes
		// also try brushes from parent nodes
		for ( n = node; n; n = n->parent ) {
			for ( bref = n->brushes; bref; bref = bref->next) {
				for ( j = 0; j < 2; j++ ) {
					dist = bref->b->bounds[j][type];
					// if the splitter is already used or outside node bounds
					if ( dist >= bounds[1][type] || dist <= bounds[0][type] ) {
						continue;
					}
					// [EN] Most centered candidate: t = |(max - dist) - (dist - min)| is twice the distance from the node center, so smaller t wins.
					// [RU] Самый центрированный кандидат: t = |(max - dist) - (dist - min)| — удвоенное расстояние до центра узла, поэтому побеждает меньший t.
					// find the most centered splitter
					t = abs((bounds[1][type] - dist) - (dist - bounds[0][type]));
					if ( t < bestt ) {
						bestt = t;
						*planeType = type;
						*planeDist = dist;
					}
				}
			}
		}
		// [EN] Same candidate search using the bounding boxes of polygons at this node and ancestors (the original comment mentions brushes, but the loop iterates pref->p->bounds).
		// [RU] Тот же поиск кандидатов по габаритам полигонов этого узла и предков (в исходном комментарии говорится о брашах, но цикл перебирает pref->p->bounds).
		// find an axial splitter from the polygon bounding boxes
		// also try brushes from parent nodes
		for ( n = node; n; n = n->parent ) {
			for ( pref = n->polygons; pref; pref = pref->next) {
				for ( j = 0; j < 2; j++ ) {
					dist = pref->p->bounds[j][type];
					// if the splitter is already used or outside node bounds
					if ( dist >= bounds[1][type] || dist <= bounds[0][type] ) {
						continue;
					}
					// find the most centered splitter
					t = abs((bounds[1][type] - dist) - (dist - bounds[0][type]));
					if ( t < bestt ) {
						bestt = t;
						*planeType = type;
						*planeDist = dist;
					}
				}
			}
		}
		// [EN] A candidate was found on this axis. Forced splits accept it immediately; normal splits require the plane to be at least MIN_NODE_SIZE*0.5 away from both node bounds, otherwise this axis is skipped (original rule: don't create splitters real close to the bounds).
		// [RU] На этой оси найден кандидат. Форсированное разбиение принимает его сразу; обычное требует, чтобы плоскость была не ближе MIN_NODE_SIZE*0.5 к обеим границам узла, иначе ось пропускается (правило оригинала: не создавать секущие вплотную к границам).
		// if we found a splitter on the largest axis
		if ( bestt < size[i] ) {
			// if forced split due to lots of polygons
			if ( forceSplit ) {
				return true;
			}
			// don't create splitters real close to the bounds
			if ( bounds[1][type] - *planeDist > (MIN_NODE_SIZE*0.5f) &&
				*planeDist - bounds[0][type] > (MIN_NODE_SIZE*0.5f) ) {
				return true;
			}
		}
	}
	return false;
}

/*
================
CM_R_InsideAllChildren
================
*/
/*
====================
[EN] CM_R_InsideAllChildren (static): returns true only if "bounds" crosses the split plane of every internal node in the subtree rooted at node. For the current node: if bounds[0][planeType] >= planeDist the bounds lie entirely on the front side, if bounds[1][planeType] <= planeDist they lie entirely on the back side - in both cases false. Then both children must also return true. If the node is a leaf (planeType == -1) the result is true. In other words: true means the object spans all children of this node and therefore must stay referenced at this node (it cannot be pushed down into a single child). Used by the BSP filtering code.
     @param node [EN] subtree root to test (must not be NULL; asserted).
                [RU] корень проверяемого поддерева (не NULL; проверяется assert).
     @param bounds [EN] bounding box of the polygon or brush being placed.
                   [RU] габаритная коробка размещаемого полигона или браша.
     @return [EN] true if bounds straddles every split plane in the subtree, false otherwise.
             [RU] true, если bounds пересекает каждую секущую плоскость поддерева; иначе false.
[RU] CM_R_InsideAllChildren (static): возвращает true только если bounds пересекает секущую плоскость каждого внутреннего узла поддерева с корнем node. Для текущего узла: если bounds[0][planeType] >= planeDist, габариты целиком на лицевой стороне; если bounds[1][planeType] <= planeDist — целиком на тыльной; в обоих случаях false. Затем оба потомка тоже должны вернуть true. Для листа (planeType == -1) результат true. Иными словами, true означает, что объект занимает все дочерние области узла и потому должен остаться привязанным к этому узлу (его нельзя спустить в одного потомка). Используется кодом фильтрации BSP.
====================
*/
static int CM_R_InsideAllChildren( cm_node_t *node, const idBounds &bounds ) {
	assert(node != NULL);
	if ( node->planeType != -1 ) {
		// [EN] Entirely on the front side (min >= planeDist) or entirely on the back side (max <= planeDist) means the bounds do not straddle this node's split plane, so they are not "inside all children".
		// [RU] Целиком на лицевой стороне (min >= planeDist) или целиком на тыльной (max <= planeDist) означает, что габариты не пересекают секущую плоскость узла, то есть не «внутри всех потомков».
		if ( bounds[0][node->planeType] >= node->planeDist ) {
			return false;
		}
		if ( bounds[1][node->planeType] <= node->planeDist ) {
			return false;
		}
		if ( !CM_R_InsideAllChildren( node->children[0], bounds ) ) {
			return false;
		}
		if ( !CM_R_InsideAllChildren( node->children[1], bounds ) ) {
			return false;
		}
	}
	return true;
}

/*
================
idCollisionModelManagerLocal::R_FilterPolygonIntoTree
================
*/
/*
====================
[EN] R_FilterPolygonIntoTree: links polygon p into the correct place of the BSP subtree rooted at node. Starting at node, while the current node is internal: if CM_R_InsideAllChildren(node, p->bounds) is true, the polygon spans the whole node region and stays HERE (break), so it is stored at the highest (closest to root) node that fully covers it. Otherwise, if the polygon bounds are entirely in front (min >= planeDist) descend into children[0]; if entirely behind (max <= planeDist) descend into children[1]; if the polygon straddles the plane, recursively add it to children[1] (with pref = NULL so a new reference is allocated there) and continue the loop with children[0]. At the final node the existing reference pref is prepended when pref != NULL (reusing the reference moved down from an ancestor), otherwise a fresh reference is allocated via AddPolygonToNode.
     @param model [EN] owning model (needed when new references are allocated).
                [RU] модель-владелец (нужна при выделении новых ссылок).
     @param node [EN] subtree root where the search starts.
                [RU] корень поддерева, с которого начинается поиск.
     @param pref [EN] existing reference to reuse (or NULL to allocate a new one).
                [RU] существующая ссылка для переиспользования (или NULL, чтобы выделить новую).
     @param p [EN] polygon being linked.
              [RU] размещаемый полигон.
     @return [EN] none; [RU] ничего.
[RU] R_FilterPolygonIntoTree: привязывает полигон p в нужное место поддерева BSP с корнем node. Начиная с node, пока узел внутренний: если CM_R_InsideAllChildren(node, p->bounds) истинна, полигон занимает всю область узла и остаётся ЗДЕСЬ (break) — то есть хранится в самом верхнем (ближайшем к корню) узле, который его полностью покрывает. Иначе, если габариты полигона целиком спереди (min >= planeDist) — спуск в children[0]; если целиком сзади (max <= planeDist) — в children[1]; если полигон пересекает плоскость — рекурсивно добавляем его в children[1] (с pref = NULL, чтобы там выделилась новая ссылка) и продолжаем цикл с children[0]. В конечном узле существующая ссылка pref вставляется в начало списка, если pref != NULL (переиспользуем ссылку, спущенную от предка), иначе выделяется новая через AddPolygonToNode.
====================
*/
void idCollisionModelManagerLocal::R_FilterPolygonIntoTree( cm_model_t *model, cm_node_t *node, cm_polygonRef_t *pref, cm_polygon_t *p ) {
	assert(node != NULL);
	while ( node->planeType != -1 ) {
		if ( CM_R_InsideAllChildren( node, p->bounds ) ) {
			break;
		}
		if ( p->bounds[0][node->planeType] >= node->planeDist ) {
			node = node->children[0];
		}
		else if ( p->bounds[1][node->planeType] <= node->planeDist ) {
			node = node->children[1];
		}
		else {
			R_FilterPolygonIntoTree( model, node->children[1], NULL, p );
			node = node->children[0];
		}
	}
	if ( pref ) {
		pref->next = node->polygons;
		node->polygons = pref;
	}
	else {
		AddPolygonToNode( model, node, p );
	}
}

/*
================
idCollisionModelManagerLocal::R_FilterBrushIntoTree
================
*/
/*
====================
[EN] R_FilterBrushIntoTree: exact brush counterpart of R_FilterPolygonIntoTree. Links brush b into the subtree at node: stays at the first node whose whole subtree region is spanned by the brush bounds (CM_R_InsideAllChildren), otherwise descends to children[0] (entirely front) or children[1] (entirely behind), and when the bounds straddle the split plane recursively adds the brush to children[1] (new reference) and continues with children[0]. At the destination node it prepends the reused reference pref if given, else allocates a new reference with AddBrushToNode.
     @param model [EN] owning model (for new references).
                [RU] модель-владелец (для новых ссылок).
     @param node [EN] subtree root where the search starts.
                [RU] корень поддерева, с которого начинается поиск.
     @param pref [EN] existing brush reference to reuse, or NULL.
                [RU] существующая ссылка на браш для переиспользования или NULL.
     @param b [EN] brush being linked.
              [RU] размещаемый браш.
     @return [EN] none; [RU] ничего.
[RU] R_FilterBrushIntoTree: точный аналог R_FilterPolygonIntoTree для браша. Привязывает браш b в поддерево с корнем node: остаётся в первом узле, чья область поддерева целиком покрывается габаритами браша (CM_R_InsideAllChildren), иначе спускается в children[0] (целиком спереди) или children[1] (целиком сзади), а при пересечении секущей плоскости рекурсивно добавляет браш в children[1] (новая ссылка) и продолжает с children[0]. В целевом узле вставляет в начало переиспользуемую ссылку pref, если она задана, иначе выделяет новую через AddBrushToNode.
====================
*/
void idCollisionModelManagerLocal::R_FilterBrushIntoTree( cm_model_t *model, cm_node_t *node, cm_brushRef_t *pref, cm_brush_t *b ) {
	assert(node != NULL);
	while ( node->planeType != -1 ) {
		if ( CM_R_InsideAllChildren( node, b->bounds ) ) {
			break;
		}
		if ( b->bounds[0][node->planeType] >= node->planeDist ) {
			node = node->children[0];
		}
		else if ( b->bounds[1][node->planeType] <= node->planeDist ) {
			node = node->children[1];
		}
		else {
			R_FilterBrushIntoTree( model, node->children[1], NULL, b );
			node = node->children[0];
		}
	}
	if ( pref ) {
		pref->next = node->brushes;
		node->brushes = pref;
	}
	else {
		AddBrushToNode( model, node, b );
	}
}

/*
================
idCollisionModelManagerLocal::R_CreateAxialBSPTree

  a brush or polygon is linked in the node closest to the root where
  the brush or polygon is inside all children
================
*/
/*
====================
[EN] R_CreateAxialBSPTree: recursive builder of the axial BSP tree. First asks CM_FindSplitter for a split plane; if none is found the node becomes a leaf (planeType = -1) and is returned. Otherwise two child nodes are allocated (children[0] = front, children[1] = back), zeroed with memset, linked to their parent and their bounds are derived from "bounds" by cutting at planeDist along planeType. The node stores planeType/planeDist and both children; model->numNodes is increased by 2 (the root node created by the caller is not counted, so numNodes counts only nodes created by splits). Then for the current node and all its ancestors, every polygon and brush reference whose object does not lie inside all children of that ancestor (CM_R_InsideAllChildren == false) is pushed down into the proper subtree by R_FilterPolygonIntoTree / R_FilterBrushIntoTree and unlinked from the ancestor's list (reusing the reference node, prevpref/nextpref relink the list). Finally both children are built recursively. Original note translated: "a brush or polygon is linked in the node closest to the root where the brush or polygon is inside all children".
     @param model [EN] model being built.
                [RU] строящаяся модель.
     @param node [EN] node to split (already linked in the tree, may already hold references).
                [RU] разбиваемый узел (уже в дереве, может содержать ссылки).
     @param bounds [EN] bounding box of the region represented by node.
                   [RU] габариты области, представляемой узлом.
     @return [EN] the same node pointer (now an internal node or a leaf).
             [RU] тот же указатель узла (теперь внутренний узел или лист).
[RU] R_CreateAxialBSPTree: рекурсивный построитель осевого BSP-дерева. Сначала спрашивает у CM_FindSplitter секущую плоскость; если её нет, узел становится листом (planeType = -1) и возвращается. Иначе выделяются два дочерних узла (children[0] — лицевой, children[1] — тыльный), обнуляются через memset, привязываются к родителю, а их габариты получаются из bounds сечением по planeDist вдоль planeType. Узел сохраняет planeType/planeDist и обоих потомков; model->numNodes увеличивается на 2 (корневой узел, созданный вызывающим, не считается, поэтому numNodes учитывает только узлы, созданные разбиениями). Затем для текущего узла и всех его предков каждая ссылка на полигон/браш, чей объект не лежит внутри всех потомков этого предка (CM_R_InsideAllChildren == false), спускается в нужное поддерево через R_FilterPolygonIntoTree / R_FilterBrushIntoTree и отцепляется от списка предка (ссылка переиспользуется, prevpref/nextpref перешивают список). В конце рекурсивно строятся оба потомка. Перевод исходного примечания: «браш или полигон привязывается в ближайшем к корню узле, где браш или полигон находится внутри всех потомков».
====================
*/
// [EN] planeType: chosen axis 0/1/2; planeDist: split coordinate along that axis; pref/nextpref/prevpref: traversal of the polygon-reference list (prev/next kept to unlink moved references); bref/nextbref/prevbref: same for brush references; frontNode/backNode: the two new children (children[0]/children[1]); n: current node walking up parent links; frontBounds/backBounds: bounds of the front and back half-spaces (bounds cut at planeDist).
// [RU] planeType: выбранная ось 0/1/2; planeDist: координата сечения по этой оси; pref/nextpref/prevpref: обход списка ссылок на полигоны (prev/next нужны для отцепления перенесённых ссылок); bref/nextbref/prevbref: то же для ссылок на браши; frontNode/backNode: два новых потомка (children[0]/children[1]); n: текущий узел при подъёме по parent; frontBounds/backBounds: габариты лицевого и тыльного полупространств (bounds, разрезанные по planeDist).
cm_node_t *idCollisionModelManagerLocal::R_CreateAxialBSPTree( cm_model_t *model, cm_node_t *node, const idBounds &bounds ) {
	int planeType;
	float planeDist;
	cm_polygonRef_t *pref, *nextpref, *prevpref;
	cm_brushRef_t *bref, *nextbref, *prevbref;
	cm_node_t *frontNode, *backNode, *n;
	idBounds frontBounds, backBounds;

	if ( !CM_FindSplitter( node, bounds, &planeType, &planeDist ) ) {
		node->planeType = -1;
		return node;
	}
	// [EN] Create the two children from the node pool, zero all fields (planeType, lists, children = 0) and then set the parent pointer. numNodes += 2 because these two nodes are newly created by the split; the original root was allocated by the caller without counting.
	// [RU] Создаём двух потомков из пула узлов, обнуляем все поля (planeType, списки, children = 0) и затем ставим указатель parent. numNodes += 2, потому что эти два узла созданы разбиением; исходный корень выделялся вызывающим без подсчёта.
	// create two child nodes
	frontNode = AllocNode( model, NODE_BLOCK_SIZE_LARGE );
	memset( frontNode, 0, sizeof(cm_node_t) );
	frontNode->parent = node;
	frontNode->planeType = -1;
	//
	backNode = AllocNode( model, NODE_BLOCK_SIZE_LARGE );
	memset( backNode, 0, sizeof(cm_node_t) );
	backNode->parent = node;
	backNode->planeType = -1;
	//
	model->numNodes += 2;
	// set front node bounds
	// [EN] Front child covers [planeDist .. bounds max] along planeType (children[0]); back child covers [bounds min .. planeDist] (children[1]). The split plane itself belongs to both (>= / <= checks in filtering).
	// [RU] Лицевой потомок покрывает [planeDist .. max] по planeType (children[0]); тыльный — [min .. planeDist] (children[1]). Сама секущая плоскость принадлежит обоим (проверки >= / <= при фильтрации).
	frontBounds = bounds;
	frontBounds[0][planeType] = planeDist;
	// set back node bounds
	backBounds = bounds;
	backBounds[1][planeType] = planeDist;
	//
	node->planeType = planeType;
	node->planeDist = planeDist;
	node->children[0] = frontNode;
	node->children[1] = backNode;
	// [EN] Re-filter references from this node and every ancestor: anything that no longer spans all children of an ancestor is pushed down (the move may go several levels deep via R_FilterPolygonIntoTree/R_FilterBrushIntoTree). The ancestor loop starts at node and walks up through parent, so references that became movable at any higher level are fixed too.
	// [RU] Перефильтровываем ссылки этого узла и всех предков: всё, что больше не занимает всех потомков предка, спускается вниз (перенос может уйти на несколько уровней через R_FilterPolygonIntoTree/R_FilterBrushIntoTree). Цикл предков начинается с node и идёт вверх по parent, поэтому ссылки, ставшие подвижными на любом верхнем уровне, тоже исправляются.
	// filter polygons and brushes down the tree if necesary
	for ( n = node; n; n = n->parent ) {
		prevpref = NULL;
		for ( pref = n->polygons; pref; pref = nextpref) {
			nextpref = pref->next;
			// if polygon is not inside all children
			if ( !CM_R_InsideAllChildren( n, pref->p->bounds ) ) {
				// filter polygon down the tree
				// [EN] The moved reference pref is reused by R_FilterPolygonIntoTree at the destination; here it is unlinked from list n by linking prevpref->next (or n->polygons) to nextpref.
				// [RU] Перенесённая ссылка pref переиспользуется в R_FilterPolygonIntoTree в месте назначения; здесь она отцепляется от списка узла n через prevpref->next (или n->polygons) = nextpref.
				R_FilterPolygonIntoTree( model, n, pref, pref->p );
				if ( prevpref ) {
					prevpref->next = nextpref;
				}
				else {
					n->polygons = nextpref;
				}
			}
			else {
				prevpref = pref;
			}
		}
		prevbref = NULL;
		for ( bref = n->brushes; bref; bref = nextbref) {
			nextbref = bref->next;
			// if brush is not inside all children
			if ( !CM_R_InsideAllChildren( n, bref->b->bounds ) ) {
				// filter brush down the tree
				// [EN] Same for brushes: R_FilterBrushIntoTree moves the reference further down the tree and the list of node n drops it.
				// [RU] То же для брашей: R_FilterBrushIntoTree переносит ссылку глубже по дереву, а список узла n её удаляет.
				R_FilterBrushIntoTree( model, n, bref, bref->b );
				if ( prevbref ) {
					prevbref->next = nextbref;
				}
				else {
					n->brushes = nextbref;
				}
			}
			else {
				prevbref = bref;
			}
		}
	}
	R_CreateAxialBSPTree( model, frontNode, frontBounds );
	R_CreateAxialBSPTree( model, backNode, backBounds );
	return node;
}

// [EN] Commented-out original debug helper (dead code kept for reference): cm_numSavedPolygonLinks and cm_numSavedBrushLinks were global counters intended to estimate how many polygon/brush links are saved by storing an object once at the highest node instead of duplicating it in every descendant. CM_R_CountChildren counted descendant internal children, and CM_R_TestOptimisation accumulated (numChildren - 1) * count. It is disabled in the original source.
// [RU] Закомментированный отладочный помощник оригинала (мёртвый код для справки): cm_numSavedPolygonLinks и cm_numSavedBrushLinks — глобальные счётчики, которыми пытались оценить, сколько ссылок на полигоны/браши экономится, если хранить объект один раз в самом верхнем узле вместо дублирования во всех потомках. CM_R_CountChildren считала внутренних потомков, а CM_R_TestOptimisation накапливала (numChildren - 1) * count. В исходнике отключено.
/*
int cm_numSavedPolygonLinks;
int cm_numSavedBrushLinks;

int CM_R_CountChildren( cm_node_t *node ) {
	if ( node->planeType == -1 ) {
		return 0;
	}
	return 2 + CM_R_CountChildren(node->children[0]) + CM_R_CountChildren(node->children[1]);
}

void CM_R_TestOptimisation( cm_node_t *node ) {
	int polyCount, brushCount, numChildren;
	cm_polygonRef_t *pref;
	cm_brushRef_t *bref;

	if ( node->planeType == -1 ) {
		return;
	}
	polyCount = 0;
	for ( pref = node->polygons; pref; pref = pref->next) {
		polyCount++;
	}
	brushCount = 0;
	for ( bref = node->brushes; bref; bref = bref->next) {
		brushCount++;
	}
	if ( polyCount || brushCount ) {
		numChildren = CM_R_CountChildren( node );
		cm_numSavedPolygonLinks += (numChildren - 1) * polyCount;
		cm_numSavedBrushLinks += (numChildren - 1) * brushCount;
	}
	CM_R_TestOptimisation( node->children[0] );
	CM_R_TestOptimisation( node->children[1] );
}
*/

/*
================
idCollisionModelManagerLocal::CreateAxialBSPTree
================
*/
/*
====================
[EN] CreateAxialBSPTree: builds the axial BSP tree for a model starting from the given head node (usually the only initial node holding all polygon/brush references). It computes the head node's bounds as the union of the bounds of all referenced polygons and brushes, then calls R_CreateAxialBSPTree which creates the splits and redistributes the references.
     @param model [EN] model being built.
                [RU] строящаяся модель.
     @param node [EN] head node with the initial reference lists.
                [RU] корневой узел с исходными списками ссылок.
     @return [EN] pointer to the built tree root (same as node).
             [RU] указатель на корень построенного дерева (тот же node).
[RU] CreateAxialBSPTree: строит осевое BSP-дерево модели начиная с заданного головного узла (обычно это единственный начальный узел со всеми ссылками на полигоны/браши). Вычисляет габариты головного узла как объединение габаритов всех его полигонов и брашей, затем вызывает R_CreateAxialBSPTree, который создаёт разбиения и перераспределяет ссылки.
====================
*/
// [EN] pref: polygon reference iterator; bref: brush reference iterator; bounds: accumulated bounds of all objects at the head node.
// [RU] pref: итератор ссылок на полигоны; bref: итератор ссылок на браши; bounds: накопленные габариты всех объектов головного узла.
cm_node_t *idCollisionModelManagerLocal::CreateAxialBSPTree( cm_model_t *model, cm_node_t *node ) {
	cm_polygonRef_t *pref;
	cm_brushRef_t *bref;
	idBounds bounds;

	// [EN] idBounds::Clear() makes an invalid "inverted" box; operator+= expands it to include each bounds, so after the loops bounds covers all polygons and brushes in the node.
	// [RU] idBounds::Clear() делает некорректную «вывернутую» коробку; operator+= расширяет её под каждый объект, поэтому после циклов bounds охватывает все полигоны и браши узла.
	// get head node bounds
	bounds.Clear();
	for ( pref = node->polygons; pref; pref = pref->next) {
		bounds += pref->p->bounds;
	}
	for ( bref = node->brushes; bref; bref = bref->next) {
		bounds += bref->b->bounds;
	}

	// create axial BSP tree from head node
	node = R_CreateAxialBSPTree( model, node, bounds );

	return node;
}

// [EN] Section: raw polygon and brush data. While a model is built from a map entity, vertices and edges are deduplicated through hash tables, map brushes/patches are converted into polygons/brush volumes, and temporary arrays are compacted.
// [RU] Раздел: исходные данные полигонов и брашей. При построении модели из сущности карты вершины и рёбра дедуплицируются через хэш-таблицы, браши/патчи карты преобразуются в полигоны/объёмы брашей, а временные массивы уплотняются.
/*
===============================================================================

Raw polygon and brush data

===============================================================================
*/

/*
================
idCollisionModelManagerLocal::SetupHash
================
*/
/*
====================
[EN] SetupHash: lazily creates the shared loading helpers if they do not exist yet: two idHashIndex tables (cm_vertexHash with VERTEX_HASH_SIZE buckets and cm_edgeHash with EDGE_HASH_SIZE buckets; the second constructor argument 1024 is the initial index size) and the three cm_windingList_t scratch lists used by polygon-vs-brush chopping. Called at the start of map loading and of LoadRenderModel; safe to call more than once.
     @return [EN] none; [RU] ничего.
[RU] SetupHash: лениво создаёт общие вспомогательные структуры загрузки, если их ещё нет: две таблицы idHashIndex (cm_vertexHash на VERTEX_HASH_SIZE корзин и cm_edgeHash на EDGE_HASH_SIZE корзин; второй аргумент конструктора 1024 — начальный размер индекса) и три вспомогательных списка cm_windingList_t для обрезки полигонов брашами. Вызывается в начале загрузки карты и в LoadRenderModel; повторный вызов безопасен.
====================
*/
void idCollisionModelManagerLocal::SetupHash( void ) {
	if ( !cm_vertexHash ) {
		cm_vertexHash = new idHashIndex( VERTEX_HASH_SIZE, 1024 );
	}
	if ( !cm_edgeHash ) {
		cm_edgeHash = new idHashIndex( EDGE_HASH_SIZE, 1024 );
	}
	// init variables used during loading and optimization
	if ( !cm_windingList ) {
		cm_windingList = new cm_windingList_t;
	}
	if ( !cm_outList ) {
		cm_outList = new cm_windingList_t;
	}
	if ( !cm_tmpList ) {
		cm_tmpList = new cm_windingList_t;
	}
}

/*
================
idCollisionModelManagerLocal::ShutdownHash
================
*/
/*
====================
[EN] ShutdownHash: deletes and nulls the two hash tables and the three scratch winding lists created by SetupHash. Called at the end of LoadMap, LoadRenderModel and FreeMap; after it the globals are NULL and SetupHash can create them again.
     @return [EN] none; [RU] ничего.
[RU] ShutdownHash: удаляет и обнуляет две хэш-таблицы и три вспомогательных списка контуров, созданные SetupHash. Вызывается в конце LoadMap, LoadRenderModel и FreeMap; после него глобальные указатели равны NULL, и SetupHash может создать всё заново.
====================
*/
void idCollisionModelManagerLocal::ShutdownHash( void ) {
	delete cm_vertexHash;
	cm_vertexHash = NULL;
	delete cm_edgeHash;
	cm_edgeHash = NULL;
	delete cm_tmpList;
	cm_tmpList = NULL;
	delete cm_outList;
	cm_outList = NULL;
	delete cm_windingList;
	cm_windingList = NULL;
}

/*
================
idCollisionModelManagerLocal::ClearHash
================
*/
/*
====================
[EN] ClearHash: empties both hash tables and prepares the vertex hash grid for the model with the given bounds. It stores bounds in cm_modelBounds and computes cm_vertexShift from the largest horizontal extent (X or Y) divided by VERTEX_HASH_BOXSIZE (64, truncated to int), then rounds it up to a power of two exponent i (loop while (1<<i) < shift) and stores i (or 1 when i == 0). Original quirk: the active HashVec ignores cm_vertexShift (it uses a fixed >>2 grid over x, y and z), so the shift is a leftover from the older 2D hash that is commented out inside HashVec.
     @param bounds [EN] bounding box of the model being loaded (used as the hash grid origin/extent reference).
                   [RU] габариты загружаемой модели (используются как начало отсчёта/масштаб сетки хэша).
     @return [EN] none; [RU] ничего.
[RU] ClearHash: очищает обе хэш-таблицы и подготавливает сетку хэша вершин под модель с заданными габаритами. Сохраняет bounds в cm_modelBounds и вычисляет cm_vertexShift как наибольший горизонтальный размер (X или Y), делённый на VERTEX_HASH_BOXSIZE (64, с усечением в int), затем округляет его вверх до степени двойки i (цикл пока (1<<i) < shift) и записывает i (или 1 при i == 0). Особенность оригинала: активная HashVec игнорирует cm_vertexShift (использует фиксированную сетку >>2 по x, y и z), так что сдвиг остался от старого 2D-хэша, закомментированного внутри HashVec.
====================
*/
// [EN] i: exponent of the rounded power-of-two shift; f: temporary Y extent; max: largest horizontal extent (X compared with Y).
// [RU] i: показатель степени округлённого сдвига-степени-двойки; f: временная протяжённость по Y; max: наибольшая горизонтальная протяжённость (сравнение X и Y).
void idCollisionModelManagerLocal::ClearHash( idBounds &bounds ) {
	int i;
	float f, max;

	cm_vertexHash->Clear();
	cm_edgeHash->Clear();

	cm_modelBounds = bounds;
	// [EN] Largest horizontal size = max(X size, Y size); division by VERTEX_HASH_BOXSIZE gives the grid cell size in world units, which is then replaced by ceil(log2(cell size)) stored in cm_vertexShift.
	// [RU] Наибольший горизонтальный размер = max(размер X, размер Y); деление на VERTEX_HASH_BOXSIZE даёт размер ячейки сетки в мировых юнитах, который затем заменяется на ceil(log2(размер ячейки)) в cm_vertexShift.
	max = bounds[1].x - bounds[0].x;
	f = bounds[1].y - bounds[0].y;
	if ( f > max ) {
		max = f;
	}
	cm_vertexShift = (float) max / VERTEX_HASH_BOXSIZE;
	for ( i = 0; (1<<i) < cm_vertexShift; i++ ) {
	}
	if ( i == 0 ) {
		cm_vertexShift = 1;
	}
	else {
		cm_vertexShift = i;
	}
}

/*
================
idCollisionModelManagerLocal::HashVec
================
*/
/*
====================
[EN] HashVec (ID_INLINE): returns a 13-bit hash bucket index (VERTEX_HASH_SIZE - 1 mask, VERTEX_HASH_SIZE = 64*64 = 4096) for a position in model space. The active implementation translates the point relative to cm_modelBounds[0], rounds to integers (+0.5 cast), adds 2 and shifts right by 2 (a fixed 4-unit grid), and combines x + y*VERTEX_HASH_BOXSIZE + z masked with VERTEX_HASH_SIZE-1. The function is only a hash: collisions are resolved later by exact distance comparisons in GetVertex. Original quirks: the older 2D version using cm_vertexShift is kept as a commented-out block; the active formula multiplies only y by VERTEX_HASH_BOXSIZE and adds z directly (unusual mixing, still fine as a hash); points left of cm_modelBounds[0] produce negative intermediate values (implementation-defined shift of negative ints, accepted by the original).
     @param vec [EN] vertex position in model space.
                [RU] позиция вершины в пространстве модели.
     @return [EN] hash bucket index in [0 .. VERTEX_HASH_SIZE-1]; [RU] индекс корзины хэша в диапазоне [0 .. VERTEX_HASH_SIZE-1].
[RU] HashVec (ID_INLINE): возвращает индекс корзины хэша (маска VERTEX_HASH_SIZE - 1, VERTEX_HASH_SIZE = 64*64 = 4096) для позиции в пространстве модели. Активная реализация сдвигает точку относительно cm_modelBounds[0], округляет до целых (+0.5 и приведение к int), прибавляет 2 и сдвигает вправо на 2 (фиксированная сетка с шагом 4 юнита), затем смешивает x + y*VERTEX_HASH_BOXSIZE + z с маской VERTEX_HASH_SIZE-1. Это только хэш: коллизии разрешаются позже точным сравнением расстояний в GetVertex. Особенности оригинала: старая 2D-версия с cm_vertexShift оставлена закомментированным блоком; активная формула умножает на VERTEX_HASH_BOXSIZE только y и прибавляет z напрямую (необычное смешивание, но как хэш работает); точки левее cm_modelBounds[0] дают отрицательные промежуточные значения (сдвиг отрицательных int — зависящее от реализации поведение, оригиналом допускается).
====================
*/
// [EN] x, y, z: integer grid coordinates relative to cm_modelBounds[0] on a fixed 4-unit grid.
// [RU] x, y, z: целочисленные координаты сетки относительно cm_modelBounds[0] с фиксированным шагом 4 юнита.
ID_INLINE int idCollisionModelManagerLocal::HashVec(const idVec3 &vec) {
	// [EN] Original commented-out variant of the hash translated: it hashed only X and Y (2D projection), shifted by cm_vertexShift and asserted that the result stayed in [0..VERTEX_HASH_BOXSIZE-1] on both axes, returning y*VERTEX_HASH_BOXSIZE + x. The active 3D variant below replaced it.
	// [RU] Перевод закомментированного варианта хэша из оригинала: он хэшировал только X и Y (2D-проекция), сдвигал на cm_vertexShift и проверял assert'ом, что результат по обеим осям в [0..VERTEX_HASH_BOXSIZE-1], возвращая y*VERTEX_HASH_BOXSIZE + x. Активная 3D-версия ниже заменила его.
	/*
	int x, y;

	x = (((int)(vec[0] - cm_modelBounds[0].x + 0.5 )) >> cm_vertexShift) & (VERTEX_HASH_BOXSIZE-1);
	y = (((int)(vec[1] - cm_modelBounds[0].y + 0.5 )) >> cm_vertexShift) & (VERTEX_HASH_BOXSIZE-1);

	assert (x >= 0 && x < VERTEX_HASH_BOXSIZE && y >= 0 && y < VERTEX_HASH_BOXSIZE);

	return y * VERTEX_HASH_BOXSIZE + x;
	*/
	int x, y, z;

	// [EN] Active hash: +2 before >>2 rounds negative offsets toward zero-ish (adds half a cell), then the three grid coordinates are combined into one bucket with a power-of-two mask. cm_vertexShift is NOT used here.
	// [RU] Активный хэш: +2 перед >>2 сдвигает отрицательные смещения к нулю (добавляет половину ячейки), затем три координаты сетки смешиваются в одну корзину маской степени двойки. cm_vertexShift здесь НЕ используется.
	x = (((int) (vec[0] - cm_modelBounds[0].x + 0.5)) + 2) >> 2;
	y = (((int) (vec[1] - cm_modelBounds[0].y + 0.5)) + 2) >> 2;
	z = (((int) (vec[2] - cm_modelBounds[0].z + 0.5)) + 2) >> 2;
	return (x + y * VERTEX_HASH_BOXSIZE + z) & (VERTEX_HASH_SIZE-1);
}

/*
================
idCollisionModelManagerLocal::GetVertex
================
*/
/*
====================
[EN] GetVertex: looks up vertex v in the model's vertex array using cm_vertexHash, or adds it if it is new. First each coordinate that lies within INTEGRAL_EPSILON (0.01) of an integer is snapped to that integer (keeps map coordinates clean and improves matching). The snapped point is hashed with HashVec and all vertices in that bucket are compared component by component with tolerance VERTEX_EPSILON (0.1): z first (as the original comment says, because the hash was originally based on X/Y), then x and y. If a matching vertex is found, *vertexNum receives its index and the function returns true (nonzero = already existed). Otherwise the vertex array is grown if needed (newMax = oldMax * 1.5 + 1; copy to a new cleared Mem_ClearedAlloc buffer, resize the hash index), the new vertex is stored with checkcount = 0, *vertexNum = new index, the vertex is added to the hash, numVertices is incremented and the function returns false (newly created). Original note: the vertex is added via model->vertices[model->numVertices], side/sideSet are zero from the cleared allocation.
     @param model [EN] model whose vertex array/hash is used.
                [RU] модель, чей массив вершин и хэш используются.
     @param v [EN] position to find or insert.
              [RU] позиция, которую нужно найти или вставить.
     @param vertexNum [EN] output: index of the existing or newly added vertex.
                      [RU] выход: индекс существующей или только что добавленной вершины.
     @return [EN] true (1) if the vertex already existed, false (0) if a new vertex was added.
             [RU] true (1), если вершина уже существовала; false (0), если добавлена новая.
[RU] GetVertex: ищет вершину v в массиве вершин модели через cm_vertexHash или добавляет её, если она новая. Сначала каждая координата в пределах INTEGRAL_EPSILON (0.01) от целого притягивается к этому целому (сохраняет координаты карты аккуратными и улучшает совпадения). Сглаженная точка хэшируется HashVec, и все вершины корзины сравниваются покомпонентно с допуском VERTEX_EPSILON (0.1): сначала z (как говорит исходный комментарий — хэш изначально строился по X/Y), затем x и y. При совпадении *vertexNum получает индекс вершины, функция возвращает true (ненулевое = уже существовала). Иначе при необходимости массив вершин растёт (новый размер = старый * 1.5 + 1; копирование в новый обнулённый буфер Mem_ClearedAlloc, изменение размера хэш-индекса), новая вершина записывается с checkcount = 0, *vertexNum = новый индекс, вершина добавляется в хэш, numVertices увеличивается, функция возвращает false (создана новая). Замечание оригинала: вершина добавляется через model->vertices[model->numVertices], поля side/sideSet нулевые благодаря обнулённому буферу.
====================
*/
// [EN] i: axis loop counter and loop variable after growth; hashKey: bucket index from HashVec; vn: index of a vertex in the hash bucket chain; vert: snapped copy of v; p: pointer to an existing vertex position being compared.
// [RU] i: счётчик осей и переменная цикла роста; hashKey: индекс корзины из HashVec; vn: индекс вершины в цепочке корзины; vert: сглаженная копия v; p: указатель на позицию существующей сравниваемой вершины.
int idCollisionModelManagerLocal::GetVertex( cm_model_t *model, const idVec3 &v, int *vertexNum ) {
	int i, hashKey, vn;
	idVec3 vert, *p;
	
	// [EN] Snap coordinates that are within INTEGRAL_EPSILON of an integer to exactly that integer (idMath::Rint rounds to nearest integer). This makes vertices generated by different map primitives match.
	// [RU] Притягиваем координаты в пределах INTEGRAL_EPSILON от целого точно к этому целому (idMath::Rint округляет к ближайшему целому). Это позволяет совпадать вершинам, порождённым разными примитивами карты.
	for (i = 0; i < 3; i++) {
		if ( idMath::Fabs(v[i] - idMath::Rint(v[i])) < INTEGRAL_EPSILON )
			vert[i] = idMath::Rint(v[i]);
		else
			vert[i] = v[i];
	}

	hashKey = HashVec( vert );

	// [EN] Walk the bucket chain: First(key) returns the first stored index for hashKey, Next(vn) the next one. A candidate matches only if all three coordinates differ by less than VERTEX_EPSILON; then it is the same vertex.
	// [RU] Проходим цепочку корзины: First(key) возвращает первый сохранённый индекс для hashKey, Next(vn) — следующий. Кандидат совпадает, только если все три координаты отличаются меньше чем на VERTEX_EPSILON; тогда это одна и та же вершина.
	for (vn = cm_vertexHash->First( hashKey ); vn >= 0; vn = cm_vertexHash->Next( vn ) ) {
		p = &model->vertices[vn].p;
		// [EN] Original comment translated: "first compare z-axis because hash is based on x-y plane" (leftover from the old 2D hash; the active hash mixes x, y and z).
		// [RU] Перевод исходного комментария: «сначала сравниваем ось z, потому что хэш основан на плоскости x-y» (наследие старого 2D-хэша; активный хэш смешивает x, y и z).
		// first compare z-axis because hash is based on x-y plane
		if (idMath::Fabs(vert[2] - (*p)[2]) < VERTEX_EPSILON &&
			idMath::Fabs(vert[0] - (*p)[0]) < VERTEX_EPSILON &&
			idMath::Fabs(vert[1] - (*p)[1]) < VERTEX_EPSILON )
		{
			*vertexNum = vn;
			return true;
		}
	}

	// [EN] Vertex array growth: increase capacity by 1.5x+1, allocate a new zero-cleared buffer, copy old vertices, free the old buffer and resize the hash index table to the new capacity.
	// [RU] Рост массива вершин: увеличиваем ёмкость в 1.5 раза + 1, выделяем новый обнулённый буфер, копируем старые вершины, освобождаем старый буфер и меняем размер индексной таблицы хэша под новую ёмкость.
	if ( model->numVertices >= model->maxVertices ) {
		// [EN] oldVertices: temporary pointer to the old vertex buffer that is copied into the newly allocated (and cleared) larger array and then freed with Mem_Free.
		// [RU] oldVertices: временный указатель на старый буфер вершин, который копируется в новый выделенный (обнулённый) массив большего размера и затем освобождается через Mem_Free.
		cm_vertex_t *oldVertices;

		// resize vertex array
		model->maxVertices = (float) model->maxVertices * 1.5f + 1;
		oldVertices = model->vertices;
		model->vertices = (cm_vertex_t *) Mem_ClearedAlloc( model->maxVertices * sizeof(cm_vertex_t) );
		memcpy( model->vertices, oldVertices, model->numVertices * sizeof(cm_vertex_t) );
		Mem_Free( oldVertices );

		cm_vertexHash->ResizeIndex( model->maxVertices );
	}
	model->vertices[model->numVertices].p = vert;
	model->vertices[model->numVertices].checkcount = 0;
	*vertexNum = model->numVertices;
	// add vertice to hash
	cm_vertexHash->Add( hashKey, model->numVertices );
	//
	model->numVertices++;
	return false;
}

/*
================
idCollisionModelManagerLocal::GetEdge
================
*/
/*
====================
[EN] GetEdge: resolves the directed edge from vertex v1 to vertex v2, creating it (or its reverse) when needed, and returns whether the edge already existed. Edge index 0 is reserved as a dummy "no edge" slot: if numEdges == 0 it is bumped to 1 so the first real edge is 1. If v1num != -1 the caller already knows the vertex index of v1 (and it should already exist); otherwise GetVertex looks v1 up. GetVertex(v2) is always called. Both calls are combined with bitwise &=, so "found" is true only if both vertices already existed. If v1num == v2num (zero-length edge / collapsed by snapping) *edgeNum = 0 and true is returned. The edge hash key is generated from the (unordered) vertex pair. Only when both vertices already existed is the hash searched: the loop accepts only edges with numUsers == 1 and only in reversed vertex order (vertexNum[0] == v2num && vertexNum[1] == v1num) - that is the same undirected edge traversed the other way, so *edgeNum = -e (negative = reversed traversal) and numUsers is incremented. Original quirks: the same-direction lookup is commented out, so an edge already used by two polygons in both directions is never reused by a third polygon; instead a new edge record is created (and stored with v1num/v2num); comments in the original mention "only allow at most two users that use the edge in opposite direction". If no existing edge is found, the edge array is grown when needed (1.5x+1, Mem_ClearedAlloc copy, hash resize), the new edge is initialised (vertexNum[0]=v1num, vertexNum[1]=v2num, internal=false, checkcount=0, numUsers=1, normal zero), *edgeNum = new index, the edge is added to the hash, numEdges is incremented and false (0 = newly created) is returned.
     @param model [EN] model owning vertex/edge arrays and edge hash.
                [RU] модель, которой принадлежат массивы вершин/рёбер и хэш рёбер.
     @param v1 [EN] first endpoint position.
               [RU] позиция первой конечной точки.
     @param v2 [EN] second endpoint position.
               [RU] позиция второй конечной точки.
     @param edgeNum [EN] output: signed edge index (0 = degenerate edge, negative = existing edge traversed in reverse).
                    [RU] выход: знаковый индекс ребра (0 = вырожденное ребро, отрицательный = существующее ребро в обратном обходе).
     @param v1num [EN] pre-resolved vertex index of v1, or -1 if unknown.
                 [RU] заранее известный индекс вершины v1 или -1, если неизвестен.
     @return [EN] true (1) if the edge already existed (hash hit or degenerate), false (0) if a new edge record was created.
             [RU] true (1), если ребро уже существовало (попадание в хэш или вырожденный случай); false (0), если создана новая запись ребра.
[RU] GetEdge: находит направленное ребро из вершины v1 в v2, при необходимости создавая его (или обратное), и возвращает, существовало ли ребро раньше. Индекс 0 зарезервирован как фиктивный слот «нет ребра»: если numEdges == 0, он поднимается до 1, чтобы первое реальное ребро имело индекс 1. Если v1num != -1, вызывающий уже знает индекс v1 (и вершина должна существовать); иначе GetVertex ищет v1. GetVertex(v2) вызывается всегда. Оба вызова объединяются побитовым &=, поэтому "found" истинно только если обе вершины уже существовали. Если v1num == v2num (нулевое ребро / вершины схлопнулись после сглаживания), *edgeNum = 0 и возвращается true. Ключ хэша рёбер строится по паре вершин (без порядка). Поиск по хэшу выполняется только если обе вершины уже существовали: цикл принимает только рёбра с numUsers == 1 и только в обратном порядке вершин (vertexNum[0] == v2num && vertexNum[1] == v1num) — это то же ребро, пройденное в другую сторону, поэтому *edgeNum = -e (отрицательный индекс = обратный обход) и numUsers увеличивается. Особенности оригинала: поиск в том же направлении закомментирован, поэтому ребро, уже использованное двумя полигонами в обоих направлениях, никогда не переиспользуется третьим полигоном; вместо этого создаётся новая запись ребра (и сохраняется с v1num/v2num); комментарий оригинала: «разрешаем не более двух пользователей, использующих ребро в противоположных направлениях». Если существующее ребро не найдено, массив рёбер растёт при необходимости (1.5x+1, копирование в Mem_ClearedAlloc, изменение размера хэша), новая запись инициализируется (vertexNum[0]=v1num, vertexNum[1]=v2num, internal=false, checkcount=0, numUsers=1, normal = 0), *edgeNum = новый индекс, ребро добавляется в хэш, numEdges увеличивается и возвращается false (0 = создано новое).
====================
*/
// [EN] v2num: vertex index of v2; hashKey: hash key of the vertex pair; e: edge index iterating the hash bucket; found: bitwise AND of "v1 already existed" and "v2 already existed" (controls whether hash lookup is allowed); vertexNum: pointer to the two vertex indices of a candidate edge.
// [RU] v2num: индекс вершины v2; hashKey: хэш-ключ пары вершин; e: индекс ребра при обходе корзины; found: побитовое И «v1 существовала» и «v2 существовала» (разрешает ли поиск по хэшу); vertexNum: указатель на два индекса вершин ребра-кандидата.
int idCollisionModelManagerLocal::GetEdge( cm_model_t *model, const idVec3 &v1, const idVec3 &v2, int *edgeNum, int v1num ) {
	int v2num, hashKey, e;
	int found, *vertexNum;

	// [EN] Edge 0 is a dummy slot so that edge index 0 can mean "no edge" (e.g. for degenerate edges); skip it by starting real edges at index 1.
	// [RU] Ребро 0 — фиктивный слот, чтобы индекс 0 мог означать «нет ребра» (например, для вырожденных рёбер); реальные рёбра начинаются с индекса 1.
	// the first edge is a dummy
	if ( model->numEdges == 0 ) {
		model->numEdges = 1;
	}

	if ( v1num != -1 ) {
		found = 1;
	}
	else {
		found = GetVertex( model, v1, &v1num );
	}
	found &= GetVertex( model, v2, &v2num );
	// [EN] Same vertex index for both endpoints: the edge has zero length (often after snapping), so no edge is created and edgeNum = 0 reports "no edge"; returning true treats it as already resolved.
	// [RU] Одинаковый индекс у обеих вершин: ребро нулевой длины (часто после сглаживания), поэтому ребро не создаётся и edgeNum = 0 означает «нет ребра»; возврат true трактует его как уже разрешённое.
	// if both vertices are the same or snapped onto each other
	if ( v1num == v2num ) {
		*edgeNum = 0;
		return true;
	}
	hashKey = cm_edgeHash->GenerateKey( v1num, v2num );
	// if both vertices where already stored
	if (found) {
		for (e = cm_edgeHash->First( hashKey ); e >= 0; e = cm_edgeHash->Next( e ) )
		{
			// [EN] Original NOTE translated: "only allow at most two users that use the edge in opposite direction" - the lookup below matches ONLY the reversed vertex order and only when numUsers == 1.
			// [RU] Перевод исходного NOTE: «разрешаем не более двух пользователей, использующих ребро в противоположном направлении» — поиск ниже совпадает ТОЛЬКО с обратным порядком вершин и только при numUsers == 1.
			// NOTE: only allow at most two users that use the edge in opposite direction
			if ( model->edges[e].numUsers != 1 ) {
				continue;
			}

			vertexNum = model->edges[e].vertexNum;
			if ( vertexNum[0] == v2num ) {
				if ( vertexNum[1] == v1num ) {
					// [EN] Reversed edge found: negative edge index tells traversals to walk the edge from vertexNum[1] to vertexNum[0]; numUsers++ then records the second (and last allowed) polygon using this edge. Broken out of the loop with e >= 0.
					// [RU] Найдено обратное ребро: отрицательный индекс означает обход ребра от vertexNum[1] к vertexNum[0]; numUsers++ фиксирует второй (и последний допустимый) полигон, использующий ребро. Выход из цикла с e >= 0.
					// negative for a reversed edge
					*edgeNum = -e;
					break;
				}
			}
			// [EN] Original commented-out same-direction branch translated: if the edge already existed in the same vertex order, it would return the positive index e. It is disabled in the original, so a second polygon walking the same direction cannot reuse an edge that is already in the hash the other way round (numUsers == 1 with matching order would actually only be possible if the hash key was added that way).
			// [RU] Перевод закомментированной ветки того же направления: если ребро уже существовало в том же порядке вершин, возвращался бы положительный индекс e. Ветка отключена в оригинале, поэтому второй полигон, идущий в том же направлении, не может переиспользовать ребро, уже лежащее в хэше в обратном порядке.
			/*
			else if ( vertexNum[0] == v1num ) {
				if ( vertexNum[1] == v2num ) {
					*edgeNum = e;
					break;
				}
			}
			*/
		}
		// [EN] Hash hit: e >= 0 after the loop means an existing reversed edge was found; its user count was incremented above and true is returned.
		// [RU] Попадание в хэш: e >= 0 после цикла означает, что найдено существующее обратное ребро; его счётчик пользователей уже увеличен выше, возвращается true.
		// if edge found in hash
		if ( e >= 0 ) {
			model->edges[e].numUsers++;
			return true;
		}
	}
	// [EN] Edge array growth: capacity = old*1.5+1, new zeroed buffer, copy old edges, free old buffer, resize the edge hash index table.
	// [RU] Рост массива рёбер: ёмкость = старая*1.5+1, новый обнулённый буфер, копирование старых рёбер, освобождение старого буфера, изменение размера индексной таблицы хэша рёбер.
	if ( model->numEdges >= model->maxEdges ) {
		// [EN] oldEdges: temporary pointer to the old edge buffer that is copied into the newly allocated (and cleared) larger array and then freed with Mem_Free.
		// [RU] oldEdges: временный указатель на старый буфер рёбер, который копируется в новый выделенный (обнулённый) массив большего размера и затем освобождается через Mem_Free.
		cm_edge_t *oldEdges;

		// resize edge array
		model->maxEdges = (float) model->maxEdges * 1.5f + 1;
		oldEdges = model->edges;
		model->edges = (cm_edge_t *) Mem_ClearedAlloc( model->maxEdges * sizeof(cm_edge_t) );
		memcpy( model->edges, oldEdges, model->numEdges * sizeof(cm_edge_t) );
		Mem_Free( oldEdges );

		cm_edgeHash->ResizeIndex( model->maxEdges );
	}
	// [EN] New edge record: endpoints in order v1num -> v2num, not internal, checkcount 0, used once so far, zero normal (CalculateEdgeNormals fills it later). It is added to the edge hash, *edgeNum receives the positive index and false is returned.
	// [RU] Новая запись ребра: концы в порядке v1num -> v2num, не внутреннее, checkcount 0, пока один пользователь, нулевая нормаль (CalculateEdgeNormals заполнит позже). Ребро добавляется в хэш, *edgeNum получает положительный индекс, возвращается false.
	// setup edge
	model->edges[model->numEdges].vertexNum[0] = v1num;
	model->edges[model->numEdges].vertexNum[1] = v2num;
	model->edges[model->numEdges].internal = false;
	model->edges[model->numEdges].checkcount = 0;
	model->edges[model->numEdges].numUsers = 1; // used by one polygon atm
	model->edges[model->numEdges].normal.Zero();
	//
	*edgeNum = model->numEdges;
	// add edge to hash
	cm_edgeHash->Add( hashKey, model->numEdges );

	model->numEdges++;

	return false;
}

/*
================
idCollisionModelManagerLocal::CreatePolygon
================
*/
/*
====================
[EN] CreatePolygon: turns a winding into a collision polygon with shared edges. It walks the winding (i = current point, j = next point, wrapping to 0 at the end) and calls GetEdge for every side; when v1num is already known from the previous edge it is passed to GetEdge to skip one vertex lookup. An edge index of 0 means the edge was degenerate (collapsed vertices) and is skipped. Fewer than 3 remaining edges -> invalid polygon, return. If any absolute edge index occurs twice in the list, the polygon is self-touching/invalid -> return. If there are more than CM_MAX_POLYGON_EDGES (64) edges, a warning is printed and the list is truncated to 64. The polygon is allocated with AllocPolygon(model, numPolyEdges), filled with contents = material->GetContentFlags(), material, checkcount = 0, the given plane and the winding bounds, its edges are copied (signed, preserving traversal direction) and it is inserted into the BSP tree at model->node with R_FilterPolygonIntoTree. Original quirks: parameter primitiveNum is not used by this function; the warning prints numPolyEdges (the actual count, e.g. "has more than 70 edges") rather than the limit 64; a polygon that is too large is truncated instead of rejected; the warning text also mentions the polygon's count rather than CM_MAX_POLYGON_EDGES.
     @param model [EN] model receiving the polygon (vertex/edge arrays, edge hash, tree).
                [RU] модель, в которую добавляется полигон (массивы вершин/рёбер, хэш рёбер, дерево).
     @param w [EN] convex winding in the polygon plane (points already simplified).
              [RU] выпуклый контур в плоскости полигона (точки уже упрощены).
     @param plane [EN] polygon plane (normal + distance); also stored on the polygon.
                  [RU] плоскость полигона (нормаль + расстояние); сохраняется в полигоне.
     @param material [EN] material whose contents flags, cull type and pointer are stored on the polygon.
                      [RU] материал, чьи флаги содержимого, тип отсечения и указатель сохраняются в полигоне.
     @param primitiveNum [EN] number of the source map primitive (unused here; patches pass negative values to PolygonFromWinding).
                         [RU] номер исходного примитива карты (здесь не используется; патчи передают отрицательные значения в PolygonFromWinding).
     @return [EN] none; [RU] ничего.
[RU] CreatePolygon: превращает контур в коллизионный полигон с общими рёбрами. Обходит контур (i — текущая точка, j — следующая, с заворотом в 0 в конце) и вызывает GetEdge для каждой стороны; если v1num уже известен из предыдущего ребра, он передаётся в GetEdge, чтобы пропустить один поиск вершины. Индекс ребра 0 означает вырожденное ребро (схлопнувшиеся вершины) и пропускается. Меньше 3 оставшихся рёбер -> полигон недопустим, выход. Если какой-либо модуль индекса ребра встречается в списке дважды, полигон самокасающийся/недопустимый -> выход. Если рёбер больше CM_MAX_POLYGON_EDGES (64), выводится предупреждение и список обрезается до 64. Полигон выделяется AllocPolygon(model, numPolyEdges), заполняется: contents = material->GetContentFlags(), material, checkcount = 0, заданная плоскость и габариты контура, копируются рёбра (со знаком, сохраняя направление обхода) и полигон вставляется в BSP-дерево в model->node через R_FilterPolygonIntoTree. Особенности оригинала: параметр primitiveNum функцией не используется; предупреждение печатает numPolyEdges (фактическое число, например «has more than 70 edges»), а не предел 64; слишком большой полигон обрезается, а не отбрасывается.
====================
*/
// [EN] i, j: current and next winding point indices; edgeNum: signed edge index read from polyEdges; v1num: vertex index of the current point, reused as the first vertex of the next edge (-1 = unknown); numPolyEdges: number of valid edges collected; polyEdges[]: signed edge indices of the new polygon (up to MAX_POINTS_ON_WINDING = 64); bounds: bounds of the winding; p: newly allocated polygon.
// [RU] i, j: индексы текущей и следующей точки контура; edgeNum: знаковый индекс ребра из polyEdges; v1num: индекс вершины текущей точки, переиспользуемый как первая вершина следующего ребра (-1 = неизвестен); numPolyEdges: число собранных допустимых рёбер; polyEdges[]: знаковые индексы рёбер нового полигона (до MAX_POINTS_ON_WINDING = 64); bounds: габариты контура; p: новый выделенный полигон.
void idCollisionModelManagerLocal::CreatePolygon( cm_model_t *model, idFixedWinding *w, const idPlane &plane, const idMaterial *material, int primitiveNum ) {
	int i, j, edgeNum, v1num;
	int numPolyEdges, polyEdges[MAX_POINTS_ON_WINDING];
	idBounds bounds;
	cm_polygon_t *p;

	// [EN] Original comment translated: "turn the winding into a sequence of edges". Consecutive points (i, j) form each side; v1num starts unknown (-1) and is set from the previous edge's end vertex (see below) to halve GetVertex work.
	// [RU] Перевод исходного комментария: «превращаем контур в последовательность рёбер». Соседние точки (i, j) образуют сторону; v1num изначально неизвестен (-1) и берётся из конечной вершины предыдущего ребра (см. ниже), чтобы вдвое сократить работу GetVertex.
	// turn the winding into a sequence of edges
	numPolyEdges = 0;
	v1num = -1;		// first vertex unknown
	for ( i = 0, j = 1; i < w->GetNumPoints(); i++, j++ ) {
		if ( j >= w->GetNumPoints() ) {
			j = 0;
		}
		GetEdge( model, (*w)[i].ToVec3(), (*w)[j].ToVec3(), &polyEdges[numPolyEdges], v1num );
		if ( polyEdges[numPolyEdges] ) {
			// [EN] Edge accepted: the end vertex of this edge becomes the known start vertex (v1num) of the next edge. End vertex = vertexNum[INTSIGNBITNOTSET(edge)] (index 1 for positive edge, 0 for negative). Zero edges (collapsed sides) are dropped and v1num is left as it was for the next side.
			// [RU] Ребро принято: конечная вершина этого ребра становится известной начальной вершиной (v1num) следующего ребра. Конечная вершина = vertexNum[INTSIGNBITNOTSET(edge)] (индекс 1 для положительного ребра, 0 для отрицательного). Нулевые рёбра (схлопнувшиеся стороны) отбрасываются, а v1num остаётся прежним для следующей стороны.
			// last vertex of this edge is the first vertex of the next edge
			v1num = model->edges[ abs(polyEdges[numPolyEdges]) ].vertexNum[ INTSIGNBITNOTSET(polyEdges[numPolyEdges]) ];
			// this edge is valid so keep it
			numPolyEdges++;
		}
	}
	// [EN] A valid polygon needs at least 3 sides; after dropping degenerate edges fewer than 3 means the polygon is rejected silently.
	// [RU] Корректному полигону нужно минимум 3 стороны; после отбрасывания вырожденных рёбер их меньше 3 — полигон молча отбрасывается.
	// should have at least 3 edges
	if ( numPolyEdges < 3 ) {
		return;
	}
	// [EN] Duplicate edge check: if the same absolute edge (undirected) appears twice in the polygon's edge list, the polygon touches itself and is rejected.
	// [RU] Проверка повторяющихся рёбер: если одно и то же ребро (без учёта направления) встречается в списке дважды, полигон самокасается и отбрасывается.
	// the polygon is invalid if some edge is found twice
	for ( i = 0; i < numPolyEdges; i++ ) {
		for ( j = i+1; j < numPolyEdges; j++ ) {
			if ( abs(polyEdges[i]) == abs(polyEdges[j]) ) {
				return;
			}
		}
	}
	// [EN] Safety clamp to CM_MAX_POLYGON_EDGES (64): a warning is printed with the original count and the edge list is truncated to the first 64 edges. Original quirk: truncation keeps a partial polygon instead of rejecting it.
	// [RU] Защитное ограничение CM_MAX_POLYGON_EDGES (64): печатается предупреждение с исходным числом рёбер, а список обрезается до первых 64 рёбер. Особенность оригинала: при обрезании остаётся часть полигона, а не отказ от него.
	// don't overflow max edges
	if ( numPolyEdges > CM_MAX_POLYGON_EDGES ) {
		common->Warning( "idCollisionModelManagerLocal::CreatePolygon: polygon has more than %d edges", numPolyEdges );
		numPolyEdges = CM_MAX_POLYGON_EDGES;
	}

	w->GetBounds( bounds );

	// [EN] Fill the variable-length polygon: numEdges, contents flags (all material content flags), material pointer, checkcount reset, plane, bounds, then copy the signed edge list. Finally insert it into the BSP tree (the tree root already exists as a single leaf at this stage).
	// [RU] Заполняем полигон переменной длины: numEdges, флаги содержимого (все флаги содержимого материала), указатель материала, сброс checkcount, плоскость, габариты, затем копируем знаковый список рёбер. В конце вставляем полигон в BSP-дерево (на этом этапе корень дерева — единственный лист).
	p = AllocPolygon( model, numPolyEdges );
	p->numEdges = numPolyEdges;
	p->contents = material->GetContentFlags();
	p->material = material;
	p->checkcount = 0;
	p->plane = plane;
	p->bounds = bounds;
	for ( i = 0; i < numPolyEdges; i++ ) {
		edgeNum = polyEdges[i];
		p->edges[i] = edgeNum;
	}
	R_FilterPolygonIntoTree( model, model->node, NULL, p );
}

// [EN] Original NOTE translated: for patches primitiveNum < 0 and abs(primitiveNum) is the real primitive number (CreatePatchPolygons passes -primitiveNum; brushes pass their non-negative index). The negative sign lets ChopWindingListWithBrush tell patch polygons from brush-side polygons.
// [RU] Перевод исходного NOTE: для патчей primitiveNum < 0 и abs(primitiveNum) — настоящий номер примитива (CreatePatchPolygons передаёт -primitiveNum; браши передают свой неотрицательный индекс). Отрицательный знак позволяет ChopWindingListWithBrush отличать полигоны патчей от полигонов сторон брашей.
/*
================
idCollisionModelManagerLocal::PolygonFromWinding

  NOTE: for patches primitiveNum < 0 and abs(primitiveNum) is the real number
================
*/
/*
====================
[EN] PolygonFromWinding: main entry point that turns a polygon winding into zero, one or two collision polygons after pruning. Steps: read contents from material->GetContentFlags(); if this is the world model (numModels == 0) and the winding is completely inside solid .proc space (ChoppedAwayByProcBSP) increment model->numRemovedPolys and drop it. Call WindingOutsideBrushes to remove the parts lying inside brushes; it returns the surviving winding (possibly a chopped fragment in the global list, possibly the original pointer w, or NULL when fully contained). NULL -> numRemovedPolys++ and return. A winding reported as IsHuge() (unbounded plane base winding, e.g. from broken geometry) triggers a warning "is degenerate" and is skipped. Otherwise CreatePolygon(model, w, plane, material, primitiveNum) adds the front polygon; if the material is two-sided (CT_TWO_SIDED) or ShouldCreateBackSides(), the winding is reversed and a second polygon with -plane (the back side) is created. Original quirks: the parameter w is reassigned locally to the WindingOutsideBrushes result; when it points into the global cm_windingList the data must be consumed before the next Pruning call (CreatePolygon copies the edges immediately); degenerate warning prints abs(primitiveNum).
     @param model [EN] model receiving the polygons.
                [RU] модель, в которую добавляются полигоны.
     @param w [EN] winding of the candidate polygon (not owned; may be replaced locally by a fragment pointer).
              [RU] контур полигона-кандидата (не во владении; локально может быть заменён указателем на фрагмент).
     @param plane [EN] plane of the winding; for two-sided surfaces -plane is used for the back polygon.
                  [RU] плоскость контура; для двусторонних поверхностей для обратного полигона используется -plane.
     @param material [EN] surface material: content flags, culling type and back-side creation flags.
                      [RU] материал поверхности: флаги содержимого, тип отсечения и флаг создания обратных сторон.
     @param primitiveNum [EN] source primitive index (negative for patches; see NOTE above).
                         [RU] индекс исходного примитива (отрицательный для патчей; см. NOTE выше).
     @return [EN] none; [RU] ничего.
[RU] PolygonFromWinding: главная точка входа, превращающая контур полигона в ноль, один или два коллизионных полигона после отсечения. Шаги: читаем contents из material->GetContentFlags(); если это модель мира (numModels == 0) и контур целиком внутри твёрдого пространства .proc (ChoppedAwayByProcBSP), увеличиваем model->numRemovedPolys и отбрасываем его. Вызываем WindingOutsideBrushes, чтобы убрать части внутри брашей; она возвращает уцелевший контур (возможно, обрезанный фрагмент в глобальном списке, возможно, исходный указатель w или NULL, если контур целиком внутри). NULL -> numRemovedPolys++ и выход. Контур с IsHuge() (неограниченный базовый контур плоскости, например из битой геометрии) вызывает предупреждение "is degenerate" и пропускается. Иначе CreatePolygon(model, w, plane, material, primitiveNum) добавляет лицевой полигон; если материал двусторонний (CT_TWO_SIDED) или ShouldCreateBackSides(), контур разворачивается и создаётся второй полигон с -plane (обратная сторона). Особенности оригинала: параметр w локально переназначается результатом WindingOutsideBrushes; если он указывает в глобальный cm_windingList, данные нужно использовать до следующего вызова (CreatePolygon сразу копирует рёбра); в предупреждении печатается abs(primitiveNum).
====================
*/
// [EN] contents: content flags of the material used by the .proc check; (no other locals - w is reused for the surviving winding).
// [RU] contents: флаги содержимого материала для проверки .proc; (других локальных переменных нет — w переиспользуется для уцелевшего контура).
void idCollisionModelManagerLocal::PolygonFromWinding( cm_model_t *model, idFixedWinding *w, const idPlane &plane, const idMaterial *material, int primitiveNum ) {
	int contents;

	contents = material->GetContentFlags();

	// if this polygon is part of the world model
	// [EN] Only the world model (numModels == 0 while it is being built) is pruned against the .proc BSP; inline models use local space.
	// [RU] Только модель мира (numModels == 0 во время её построения) отсекается по .proc BSP; inline-модели используют локальное пространство.
	if ( numModels == 0 ) {
		// if the polygon is fully chopped away by the proc bsp tree
		if ( ChoppedAwayByProcBSP( *w, plane, contents ) ) {
			model->numRemovedPolys++;
			return;
		}
	}

	// [EN] Original comment translated: "get one winding that is not or only partly contained in brushes". The returned pointer may point into the global cm_windingList (see WindingOutsideBrushes) or be the original w.
	// [RU] Перевод исходного комментария: «получаем один контур, который не содержится или лишь частично содержится в брашах». Возвращённый указатель может указывать в глобальный cm_windingList (см. WindingOutsideBrushes) или быть исходным w.
	// get one winding that is not or only partly contained in brushes
	w = WindingOutsideBrushes( w, plane, contents, primitiveNum, model->node );

	// if the polygon is fully contained within a brush
	if ( !w ) {
		model->numRemovedPolys++;
		return;
	}

	// [EN] IsHuge() detects the enormous base windings generated by BaseForPlane (e.g. a brush side that was never clipped down); such a polygon would poison bounds and trace math, so it is reported as degenerate.
	// [RU] IsHuge() определяет огромные базовые контуры, создаваемые BaseForPlane (например, сторону браша, которую не обрезали); такой полигон испортил бы габариты и математику трассировки, поэтому он считается вырожденным.
	if ( w->IsHuge() ) {
		common->Warning( "idCollisionModelManagerLocal::PolygonFromWinding: model %s primitive %d is degenerate", model->name.c_str(), abs(primitiveNum) );
		return;
	}

	CreatePolygon( model, w, plane, material, primitiveNum );

	// [EN] Two-sided surfaces get a mirrored back-face polygon: the winding is reversed in place and the same polygon is created with the opposite plane (-plane). Contents/material stay the same.
	// [RU] Двусторонние поверхности получают зеркальный обратный полигон: контур разворачивается на месте и тот же полигон создаётся с противоположной плоскостью (-plane). Содержимое и материал остаются теми же.
	if ( material->GetCullType() == CT_TWO_SIDED || material->ShouldCreateBackSides() ) {
		w->ReverseSelf();
		CreatePolygon( model, w, -plane, material, primitiveNum );
	}
}

/*
=================
idCollisionModelManagerLocal::CreatePatchPolygons
=================
*/
/*
====================
[EN] CreatePatchPolygons: tessellates an already subdivided bezier patch mesh (idSurface_Patch) into collision polygons. For every grid cell (i = column 0..width-2, j = row 0..height-2) the four corner vertices are v1 = j*width+i (top-left), v2 = v1+1 (top-right), v3 = v1+width+1 (bottom-right), v4 = v1+width (bottom-left). It builds the plane of triangle (v1, v2, v3) via (v2-v1) x (v3-v1); if the normal is non-zero it fits the plane through v1 and measures the distance of v4: if |distance| < 0.1 world units the cell is treated as flat and emitted as one quad winding (v1, v2, v3, v4); otherwise only triangle (v1, v2, v3) is emitted. In either case the second triangle (v1, v3, v4) is then built with its own plane and emitted too (even if the first triangle was degenerate). Every PolygonFromWinding call receives -primitiveNum, following the patch convention that patch primitive numbers are negative.
     @param model [EN] model receiving the polygons.
                [RU] модель, в которую добавляются полигоны.
     @param mesh [EN] subdivided patch mesh (reference to idSurface_Patch).
                 [RU] разбитая на сетку поверхность патча (ссылка на idSurface_Patch).
     @param material [EN] material of the patch surface (content flags, culling).
                      [RU] материал поверхности патча (флаги содержимого, отсечение).
     @param primitiveNum [EN] index of the patch primitive in the map entity; negated when passed on.
                         [RU] индекс примитива-патча в сущности карты; при передаче меняет знак.
     @return [EN] none; [RU] ничего.
[RU] CreatePatchPolygons: разбивает уже подразделённую сетку патча Безье (idSurface_Patch) на коллизионные полигоны. Для каждой ячейки сетки (i — столбец 0..width-2, j — строка 0..height-2) четыре угла: v1 = j*width+i (левый верх), v2 = v1+1 (правый верх), v3 = v1+width+1 (правый низ), v4 = v1+width (левый низ). Строится плоскость треугольника (v1, v2, v3) через (v2-v1) x (v3-v1); если нормаль ненулевая, плоскость проводится через v1 и измеряется расстояние до v4: при |расстоянии| < 0.1 мировых юнитов ячейка считается плоской и выдаётся одним четырёхугольным контуром (v1, v2, v3, v4); иначе выдаётся только треугольник (v1, v2, v3). В любом случае затем строится и выдаётся второй треугольник (v1, v3, v4) со своей плоскостью (даже если первый треугольник вырожден). Во все вызовы PolygonFromWinding передаётся -primitiveNum, по соглашению патчей их номера примитивов отрицательны.
====================
*/
// [EN] i, j: grid column/row counters; dot: signed distance of the fourth corner v4 from the plane of triangle v1-v2-v3; v1..v4: mesh vertex indices of the cell corners; w: scratch winding; plane: scratch plane; d1, d2: edge vectors used for the cross-product normal.
// [RU] i, j: счётчики столбца/строки сетки; dot: знаковое расстояние четвёртого угла v4 до плоскости треугольника v1-v2-v3; v1..v4: индексы вершин сетки в углах ячейки; w: вспомогательный контур; plane: вспомогательная плоскость; d1, d2: векторы сторон для нормали через векторное произведение.
void idCollisionModelManagerLocal::CreatePatchPolygons( cm_model_t *model, idSurface_Patch &mesh, const idMaterial *material, int primitiveNum ) {
	int i, j;
	float dot;
	int v1, v2, v3, v4;
	idFixedWinding w;
	idPlane plane;
	idVec3 d1, d2;

	for ( i = 0; i < mesh.GetWidth() - 1; i++ ) {
		for ( j = 0; j < mesh.GetHeight() - 1; j++ ) {

			// [EN] Row-major grid indexing: width columns, height rows; v1/v2 are the top edge of the quad, v4/v3 the bottom edge.
			// [RU] Индексация сетки построчно: width столбцов, height строк; v1/v2 — верхнее ребро ячейки, v4/v3 — нижнее.
			v1 = j * mesh.GetWidth() + i;
			v2 = v1 + 1;
			v3 = v1 + mesh.GetWidth() + 1;
			v4 = v1 + mesh.GetWidth();

			d1 = mesh[v2].xyz - mesh[v1].xyz;
			d2 = mesh[v3].xyz - mesh[v1].xyz;
			// [EN] Plane of the first triangle: normal = (v2-v1) x (v3-v1); Normalize() returns the original length, so 0 means the three points are collinear (degenerate triangle) and that triangle is skipped.
			// [RU] Плоскость первого треугольника: нормаль = (v2-v1) x (v3-v1); Normalize() возвращает исходную длину, поэтому 0 означает коллинеарность трёх точек (вырожденный треугольник) и треугольник пропускается.
			plane.SetNormal( d1.Cross(d2) );
			if ( plane.Normalize() != 0.0f ) {
				plane.FitThroughPoint( mesh[v1].xyz );
				dot = plane.Distance( mesh[v4].xyz );
				// if we can turn it into a quad
				// [EN] Flatness test: if the fourth corner v4 is closer than 0.1 world units to the plane of the first triangle, the whole cell is planar enough to become one quad winding (v1,v2,v3,v4); otherwise it is emitted as two triangles below.
				// [RU] Проверка плоскостности: если четвёртый угол v4 ближе 0.1 мирового юнита к плоскости первого треугольника, вся ячейка достаточно плоская, чтобы стать одним четырёхугольным контуром (v1,v2,v3,v4); иначе она выдаётся двумя треугольниками ниже.
				if ( idMath::Fabs(dot) < 0.1f ) {
					w.Clear();
					w += mesh[v1].xyz;
					w += mesh[v2].xyz;
					w += mesh[v3].xyz;
					w += mesh[v4].xyz;

					PolygonFromWinding( model, &w, plane, material, -primitiveNum );
					continue;
				}
				else {
					// [EN] Non-planar cell: emit the first triangle (v1, v2, v3) with the plane computed above, then fall through to build the second triangle (v1, v3, v4) with its own plane.
					// [RU] Неплоская ячейка: выдаём первый треугольник (v1, v2, v3) с вычисленной выше плоскостью, затем переходим ко второму треугольнику (v1, v3, v4) со своей плоскостью.
					// create one of the triangles
					w.Clear();
					w += mesh[v1].xyz;
					w += mesh[v2].xyz;
					w += mesh[v3].xyz;

					PolygonFromWinding( model, &w, plane, material, -primitiveNum );
				}
			}
			// [EN] Second triangle of the cell: plane from (v3-v1) x (v4-v1), fitted through v1; skipped when its normal is zero (degenerate).
			// [RU] Второй треугольник ячейки: плоскость из (v3-v1) x (v4-v1), проведённая через v1; пропускается при нулевой нормали (вырожденный).
			// create the other triangle
			d1 = mesh[v3].xyz - mesh[v1].xyz;
			d2 = mesh[v4].xyz - mesh[v1].xyz;
			plane.SetNormal( d1.Cross(d2) );
			if ( plane.Normalize() != 0.0f ) {
				plane.FitThroughPoint( mesh[v1].xyz );

				w.Clear();
				w += mesh[v1].xyz;
				w += mesh[v3].xyz;
				w += mesh[v4].xyz;

				PolygonFromWinding( model, &w, plane, material, -primitiveNum );
			}
		}
	}
}

/*
=================
CM_EstimateVertsAndEdges
=================
*/
/*
====================
[EN] CM_EstimateVertsAndEdges (static): estimates how many vertices and edges a map entity's primitives can produce, to pre-allocate the collision model's vertex and edge arrays with one allocation. For a patch (TYPE_PATCH) it assumes the maximum tessellation without adding vertices: width*height vertices and (width-1)*height + width*(height-1) + (width-1)*(height-1) edges of the quad grid. For a brush (TYPE_BRUSH) it uses an approximate cylinder-like formula: (numSides - 2) * 2 vertices and (numSides - 2) * 3 edges (the original comment: "assume cylinder with a polygon with (numSides - 2) edges ontop and on the bottom"). The estimate can be too small; GetVertex/GetEdge grow the arrays when necessary, so it is only a capacity hint. Other primitive types are ignored.
     @param mapEnt [EN] map entity whose primitives are inspected.
                   [RU] сущность карты, примитивы которой оцениваются.
     @param numVerts [EN] output: estimated vertex count (initialised to 0, then accumulated).
                     [RU] выход: оценка числа вершин (сбрасывается в 0 и накапливается).
     @param numEdges [EN] output: estimated edge count (initialised to 0, then accumulated).
                     [RU] выход: оценка числа рёбер (сбрасывается в 0 и накапливается).
     @return [EN] none; [RU] ничего.
[RU] CM_EstimateVertsAndEdges (static): оценивает, сколько вершин и рёбер могут дать примитивы сущности карты, чтобы заранее выделить массивы вершин и рёбер коллизионной модели одним блоком. Для патча (TYPE_PATCH) предполагается максимальное тесселирование без добавления вершин: width*height вершин и (width-1)*height + width*(height-1) + (width-1)*(height-1) рёбер сетки четырёхугольников. Для браша (TYPE_BRUSH) используется приближённая формула как для цилиндра: (numSides - 2) * 2 вершин и (numSides - 2) * 3 рёбер (комментарий оригинала: «предполагаем цилиндр с многоугольником из (numSides - 2) рёбер сверху и снизу»). Оценка может оказаться заниженной; GetVertex/GetEdge при необходимости увеличивают массивы, так что это только подсказка для начальной ёмкости. Остальные типы примитивов игнорируются.
====================
*/
// [EN] j: primitive loop counter; width, height: patch control-grid dimensions; mapPrim: current primitive pointer.
// [RU] j: счётчик примитивов; width, height: размеры сетки патча; mapPrim: указатель на текущий примитив.
static void CM_EstimateVertsAndEdges( const idMapEntity *mapEnt, int *numVerts, int *numEdges ) {
	int j, width, height;

	*numVerts = *numEdges = 0;
	for ( j = 0; j < mapEnt->GetNumPrimitives(); j++ ) {
		const idMapPrimitive *mapPrim;
		mapPrim = mapEnt->GetPrimitive(j);
		if ( mapPrim->GetType() == idMapPrimitive::TYPE_PATCH ) {
			// assume maximum tesselation without adding verts
			width = static_cast<const idMapPatch*>(mapPrim)->GetWidth();
			height = static_cast<const idMapPatch*>(mapPrim)->GetHeight();
			*numVerts += width * height;
			*numEdges += (width-1) * height + width * (height-1) + (width-1) * (height-1);
			continue;
		}
		if ( mapPrim->GetType() == idMapPrimitive::TYPE_BRUSH ) {
			// assume cylinder with a polygon with (numSides - 2) edges ontop and on the bottom
			*numVerts += (static_cast<const idMapBrush*>(mapPrim)->GetNumSides() - 2) * 2;
			*numEdges += (static_cast<const idMapBrush*>(mapPrim)->GetNumSides() - 2) * 3;
			continue;
		}
	}
}

// [EN] Original function name in the header comment is misspelled "ConverPatch" (missing 't'); the real function is ConvertPatch.
// [RU] В исходном комментарии-заголовке имя функции написано с опечаткой «ConverPatch» (пропущена 't'); настоящая функция — ConvertPatch.
/*
=================
idCollisionModelManagerLocal::ConverPatch
=================
*/
/*
====================
[EN] ConvertPatch: converts one map patch (curved surface) into collision polygons. It finds the patch material by name (declManager->FindMaterial) and skips the patch if the material has no bits in CONTENTS_REMOVE_UTIL (i.e. only area-portal/nocgs contents -> not a collidable surface). It copies the map patch into a temporary idSurface_Patch, subdivides it: when the patch has an explicit subdivision count (GetExplicitlySubdivided) it uses SubdivideExplicit(horz, vert, false, true) to avoid cracks with matching brushes; otherwise adaptive Subdivide(DEFAULT_CURVE_MAX_ERROR_CD, DEFAULT_CURVE_MAX_ERROR_CD, DEFAULT_CURVE_MAX_LENGTH_CD, false). Then CreatePatchPolygons tessellates the mesh into triangles/quads and the temporary copy is deleted. Original quirk: material is dereferenced without a NULL check (FindMaterial is expected to return a valid default material).
     @param model [EN] model receiving the polygons.
                [RU] модель, в которую добавляются полигоны.
     @param patch [EN] map patch primitive (control points, material, subdivision settings).
                [RU] примитив-патч карты (контрольные точки, материал, настройки разбиения).
     @param primitiveNum [EN] index of this primitive in its map entity (passed on, negated inside CreatePatchPolygons).
                         [RU] индекс этого примитива в сущности карты (передаётся дальше и меняет знак в CreatePatchPolygons).
     @return [EN] none; [RU] ничего.
[RU] ConvertPatch: преобразует один патч карты (изогнутую поверхность) в коллизионные полигоны. Находит материал патча по имени (declManager->FindMaterial) и пропускает патч, если у материала нет битов в CONTENTS_REMOVE_UTIL (то есть только area-portal/nocgs — не сталкиваемая поверхность). Копирует патч карты во временный idSurface_Patch и разбивает его: если у патча явно задано число разбиений (GetExplicitlySubdivided), используется SubdivideExplicit(horz, vert, false, true), чтобы избежать щелей со стыкующимися брашами; иначе адаптивное Subdivide(DEFAULT_CURVE_MAX_ERROR_CD, DEFAULT_CURVE_MAX_ERROR_CD, DEFAULT_CURVE_MAX_LENGTH_CD, false). Затем CreatePatchPolygons превращает сетку в треугольники/четырёхугольники, временная копия удаляется. Особенность оригинала: material разыменовывается без проверки на NULL (ожидается, что FindMaterial вернёт корректный материал по умолчанию).
====================
*/
// [EN] material: resolved material of the patch; cp: temporary heap copy of the patch as a subdivided surface (new idSurface_Patch, deleted at the end).
// [RU] material: найденный материал патча; cp: временная копия патча в куче как подразделённая поверхность (new idSurface_Patch, удаляется в конце).
void idCollisionModelManagerLocal::ConvertPatch( cm_model_t *model, const idMapPatch *patch, int primitiveNum ) {
	const idMaterial *material;
	idSurface_Patch *cp;

	material = declManager->FindMaterial( patch->GetMaterial() );
	// [EN] CONTENTS_REMOVE_UTIL = ~(CONTENTS_AREAPORTAL | CONTENTS_NOCSG): a material whose flags have no bits outside those two passes; if nothing remains the surface does not take part in collision.
	// [RU] CONTENTS_REMOVE_UTIL = ~(CONTENTS_AREAPORTAL | CONTENTS_NOCSG): материал проходит проверку, если у него есть хоть один бит вне этих двух; если не осталось ничего — поверхность не участвует в столкновениях.
	if ( !( material->GetContentFlags() & CONTENTS_REMOVE_UTIL ) ) {
		return;
	}

	// copy the patch
	cp = new idSurface_Patch( *patch );

	// if the patch has an explicit number of subdivisions use it to avoid cracks
	// [EN] Explicit subdivision count: use the map's own horizontal/vertical division counts (SubdivideExplicit with sDivisible=true and loop=false... arguments are (horz, vert, generateNormals=false, true)) so the collision mesh matches neighbouring geometry and no cracks appear. Otherwise subdivide adaptively by curve error/length constants.
	// [RU] Явное число разбиений: используем заданные в карте количества делений по горизонтали/вертикали (SubdivideExplicit с аргументами (horz, vert, generateNormals=false, true)), чтобы коллизионная сетка совпадала с соседней геометрией и не было щелей. Иначе разбиваем адаптивно по константам ошибки/длины кривой.
	if ( patch->GetExplicitlySubdivided() ) {
		cp->SubdivideExplicit( patch->GetHorzSubdivisions(), patch->GetVertSubdivisions(), false, true );
	} else {
		cp->Subdivide( DEFAULT_CURVE_MAX_ERROR_CD, DEFAULT_CURVE_MAX_ERROR_CD, DEFAULT_CURVE_MAX_LENGTH_CD, false );
	}

	// create collision polygons for the patch
	CreatePatchPolygons( model, *cp, material, primitiveNum );

	delete cp;
}

/*
================
idCollisionModelManagerLocal::ConvertBrushSides
================
*/
/*
====================
[EN] ConvertBrushSides: creates the collision polygons for all collidable sides of a map brush. First it copies all side planes into a stack array (allocated with _alloca16, valid until return) and runs FixDegeneracies(DEGENERATE_DIST_EPSILON) on each plane so nearly-degenerate planes do not break clipping. For every side i: resolve its material; skip the side if the material has no bits in CONTENTS_REMOVE_UTIL. Build a huge base winding on plane -planes[i] (winding whose front faces the opposite of the brush side's outward normal), then clip it in place against -planes[j] for every other side j (other sides are inward-facing for clipping). The remaining points are the side polygon; if any points survive, PolygonFromWinding adds the polygon with plane planes[i] (outward normal) and the side's material. Original quirk: material is dereferenced without a NULL check; clipping uses epsilon 0 (ClipInPlace(-planes[j], 0)).
     @param model [EN] model receiving the polygons.
                [RU] модель, в которую добавляются полигоны.
     @param mapBrush [EN] map brush whose sides are converted.
                     [RU] браш карты, стороны которого преобразуются.
     @param primitiveNum [EN] index of the brush primitive in its map entity (passed to PolygonFromWinding).
                         [RU] индекс примитива-браша в сущности карты (передаётся в PolygonFromWinding).
     @return [EN] none; [RU] ничего.
[RU] ConvertBrushSides: создаёт коллизионные полигоны для всех сталкиваемых сторон браша карты. Сначала копирует плоскости всех сторон в стековый массив (_alloca16, живёт до возврата) и вызывает FixDegeneracies(DEGENERATE_DIST_EPSILON) для каждой плоскости, чтобы почти вырожденные плоскости не ломали обрезку. Для каждой стороны i: находим материал; пропускаем сторону, если у материала нет битов в CONTENTS_REMOVE_UTIL. Строим огромный базовый контур в плоскости -planes[i] (его лицевая сторона смотрит противоположно внешней нормали стороны браша), затем обрезаем его на месте плоскостями -planes[j] всех остальных сторон j. Оставшиеся точки — полигон стороны; если точки остались, PolygonFromWinding добавляет полигон с плоскостью planes[i] (внешняя нормаль) и материалом стороны. Особенность оригинала: material разыменовывается без проверки на NULL; обрезка идёт с эпсилоном 0 (ClipInPlace(-planes[j], 0)).
====================
*/
// [EN] i: side index being converted; j: clipping plane index; mapSide: current map brush side; w: clipping winding (base winding clipped in place); planes: array of all side planes (from _alloca16, fixed for degeneracies); material: side material.
// [RU] i: индекс преобразуемой стороны; j: индекс обрезающей плоскости; mapSide: текущая сторона браша карты; w: обрезаемый контур (базовый контур, обрезаемый на месте); planes: массив плоскостей всех сторон (из _alloca16, исправленных от вырожденности); material: материал стороны.
void idCollisionModelManagerLocal::ConvertBrushSides( cm_model_t *model, const idMapBrush *mapBrush, int primitiveNum ) {
	int i, j;
	idMapBrushSide *mapSide;
	idFixedWinding w;
	idPlane *planes;
	const idMaterial *material;

	// [EN] Side planes are copied once and fixed so that clipping below uses consistent, non-degenerate planes; _alloca16 allocates the array on the stack, so its memory is released automatically when the function returns.
	// [RU] Плоскости сторон копируются один раз и исправляются, чтобы обрезка ниже использовала согласованные невырожденные плоскости; _alloca16 выделяет массив на стеке, поэтому память освобождается автоматически при выходе из функции.
	// fix degenerate planes
	planes = (idPlane *) _alloca16( mapBrush->GetNumSides() * sizeof( planes[0] ) );
	for ( i = 0; i < mapBrush->GetNumSides(); i++ ) {
		planes[i] = mapBrush->GetSide(i)->GetPlane();
		planes[i].FixDegeneracies( DEGENERATE_DIST_EPSILON );
	}

	// create a collision polygon for each brush side
	for ( i = 0; i < mapBrush->GetNumSides(); i++ ) {
		mapSide = mapBrush->GetSide(i);
		material = declManager->FindMaterial( mapSide->GetMaterial() );
		if ( !( material->GetContentFlags() & CONTENTS_REMOVE_UTIL ) ) {
			continue;
		}
		// [EN] BaseForPlane(-planes[i]) creates a huge square winding in plane -planes[i] (outward normal negated), i.e. facing inward; clipping it against the inward-facing planes -planes[j] of all other sides leaves exactly the side's polygon in the original outward orientation.
		// [RU] BaseForPlane(-planes[i]) создаёт огромный квадратный контур в плоскости -planes[i] (внешняя нормаль обращена), то есть смотрящий внутрь; обрезка его обращёнными внутрь плоскостями -planes[j] всех остальных сторон оставляет ровно полигон стороны в исходной внешней ориентации.
		w.BaseForPlane( -planes[i] );
		for ( j = 0; j < mapBrush->GetNumSides() && w.GetNumPoints(); j++ ) {
			if ( i == j ) {
				continue;
			}
			w.ClipInPlace( -planes[j], 0 );
		}

		// [EN] If the clipped winding still has points, the side is visible/collidable; send it through the pruning pipeline with the original outward plane planes[i].
		// [RU] Если после обрезки в контуре остались точки, сторона видима/сталкиваема; отправляем её в конвейер отсечения с исходной внешней плоскостью planes[i].
		if ( w.GetNumPoints() ) {
			PolygonFromWinding( model, &w, planes[i], material, primitiveNum );
		}
	}
}

/*
================
idCollisionModelManagerLocal::ConvertBrush
================
*/
/*
====================
[EN] ConvertBrush: converts a map brush into a collision brush volume (cm_brush_t) used for contents queries and position-test traces, and links it into the model tree (polygons of brush sides are produced separately by ConvertBrushSides). It copies and FixDegeneracies all side planes, then for the first numSides-1 sides resolves the material, ORs its collision-relevant content flags into "contents", builds and clips the side winding and accumulates its points into "bounds". The last side is skipped for bounds (original note: "we are only getting the bounds for the brush so there's no need to create a winding for the last brush side"). If the accumulated contents is 0, no brush is created. Otherwise AllocBrush(model, numSides) is filled: checkcount 0, contents, material, primitiveNum, bounds, numPlanes = numSides and all planes copied; then AddBrushToNode links it at model->node. Original quirks: brush->material is simply the material of the LAST processed side (variable material keeps the last loop value), so the brush has one material even though sides may differ; material is dereferenced without a NULL check.
     @param model [EN] model receiving the brush.
                [RU] модель, в которую добавляется браш.
     @param mapBrush [EN] map brush being converted.
                     [RU] преобразуемый браш карты.
     @param primitiveNum [EN] index of the brush primitive in its map entity, stored in brush->primitiveNum.
                         [RU] индекс примитива-браша в сущности карты, сохраняется в brush->primitiveNum.
     @return [EN] none; [RU] ничего.
[RU] ConvertBrush: преобразует браш карты в коллизионный объём-браш (cm_brush_t) для запросов содержимого и трассировки «проверка позиции» и добавляет его в дерево модели (полигоны сторон браша создаются отдельно в ConvertBrushSides). Копирует и исправляет FixDegeneracies все плоскости сторон, затем для первых numSides-1 сторон находит материал, побитовым ИЛИ добавляет его флаги содержимого (в пределах CONTENTS_REMOVE_UTIL) в contents, строит и обрезает контур стороны и добавляет его точки в bounds. Последняя сторона пропускается при сборе габаритов (замечание оригинала: «нам нужны только габариты браша, поэтому создавать контур для последней стороны не нужно»). Если накопленный contents равен 0, браш не создаётся. Иначе AllocBrush(model, numSides) заполняется: checkcount 0, contents, material, primitiveNum, bounds, numPlanes = numSides, копируются все плоскости; затем AddBrushToNode привязывает браш к model->node. Особенности оригинала: brush->material — просто материал ПОСЛЕДНЕЙ обработанной стороны (переменная material хранит последнее значение цикла), хотя материалы сторон могут различаться; material разыменовывается без проверки на NULL.
====================
*/
// [EN] i, j: side/clip loop counters; contents: OR of collision content flags of all processed sides; bounds: bounds accumulated from the side vertices; mapSide: current map brush side; brush: new cm_brush_t; planes: stack array of fixed side planes; w: clipping winding; material: material of the current (last processed) side.
// [RU] i, j: счётчики сторон и обрезающих плоскостей; contents: ИЛИ флагов содержимого всех обработанных сторон; bounds: габариты, накопленные по вершинам сторон; mapSide: текущая сторона браша; brush: новый cm_brush_t; planes: стековый массив исправленных плоскостей; w: обрезаемый контур; material: материал текущей (последней обработанной) стороны.
void idCollisionModelManagerLocal::ConvertBrush( cm_model_t *model, const idMapBrush *mapBrush, int primitiveNum ) {
	int i, j, contents;
	idBounds bounds;
	idMapBrushSide *mapSide;
	cm_brush_t *brush;
	idPlane *planes;
	idFixedWinding w;
	const idMaterial *material = NULL;

	contents = 0;
	bounds.Clear();

	// fix degenerate planes
	planes = (idPlane *) _alloca16( mapBrush->GetNumSides() * sizeof( planes[0] ) );
	for ( i = 0; i < mapBrush->GetNumSides(); i++ ) {
		planes[i] = mapBrush->GetSide(i)->GetPlane();
		planes[i].FixDegeneracies( DEGENERATE_DIST_EPSILON );
	}

	// [EN] Original note translated: "we are only getting the bounds for the brush so there's no need to create a winding for the last brush side" (loop runs to numSides - 1).
	// [RU] Перевод исходного примечания: «нам нужны только габариты браша, поэтому нет необходимости создавать контур для последней стороны браша» (цикл идёт до numSides - 1).
	// we are only getting the bounds for the brush so there's no need
	// to create a winding for the last brush side
	for ( i = 0; i < mapBrush->GetNumSides() - 1; i++ ) {
		mapSide = mapBrush->GetSide(i);
		material = declManager->FindMaterial( mapSide->GetMaterial() );
		contents |= ( material->GetContentFlags() & CONTENTS_REMOVE_UTIL );
		w.BaseForPlane( -planes[i] );
		for ( j = 0; j < mapBrush->GetNumSides() && w.GetNumPoints(); j++ ) {
			if ( i == j ) {
				continue;
			}
			w.ClipInPlace( -planes[j], 0 );
		}

		for ( j = 0; j < w.GetNumPoints(); j++ ) {
			bounds.AddPoint( w[j].ToVec3() );
		}
	}
	// [EN] No collidable contents on any side -> no brush volume at all (the brush is only useful if something can query its contents).
	// [RU] Ни у одной стороны нет сталкиваемого содержимого -> объём-браш не создаётся (браш полезен только если можно запросить его содержимое).
	if ( !contents ) {
		return;
	}
	// [EN] Fill the brush record. Note that material here is the material of the last processed side; all side planes are copied in their original outward orientation, so a point is inside the brush when it is behind every plane.
	// [RU] Заполняем запись браша. Обратите внимание: material здесь — материал последней обработанной стороны; все плоскости копируются в исходной внешней ориентации, поэтому точка внутри браша, когда она позади каждой плоскости.
	// create brush for position test
	brush = AllocBrush( model, mapBrush->GetNumSides() );
	brush->checkcount = 0;
	brush->contents = contents;
	brush->material = material;
	brush->primitiveNum = primitiveNum;
	brush->bounds = bounds;
	brush->numPlanes = mapBrush->GetNumSides();
	for (i = 0; i < mapBrush->GetNumSides(); i++) {
		brush->planes[i] = planes[i];
	}
	AddBrushToNode( model, model->node, brush );
}

// [EN] Original header comment translated: "CM_CountNodeBrushes" (note: it counts only the brushes directly attached to this one node, not the whole subtree).
// [RU] Перевод заголовка функции: «CM_CountNodeBrushes» (замечание: считает только браши, привязанные непосредственно к этому узлу, а не ко всему поддереву).
/*
================
CM_CountNodeBrushes
================
*/
/*
====================
[EN] CM_CountNodeBrushes (static): counts the brush references stored directly at the given node (walks node->brushes only, not recursively). Used by CollisionModelForMapEntity to decide whether the model is complex enough to need an axial BSP tree (brushCount > 4).
     @param node [EN] node whose brush list is counted.
                 [RU] узел, список брашей которого подсчитывается.
     @return [EN] number of brushes at this node; [RU] число брашей в этом узле.
[RU] CM_CountNodeBrushes (static): считает ссылки на браши, хранящиеся непосредственно в данном узле (обходит только node->brushes, без рекурсии). Используется в CollisionModelForMapEntity, чтобы решить, нужна ли модели осевое BSP-дерево (brushCount > 4).
====================
*/
// [EN] count: number of brushes found; bref: iterator over node->brushes.
// [RU] count: число найденных брашей; bref: итератор по node->brushes.
static int CM_CountNodeBrushes( const cm_node_t *node ) {
	int count;
	cm_brushRef_t *bref;

	count = 0;
	for ( bref = node->brushes; bref; bref = bref->next ) {
		count++;
	}
	return count;
}

/*
================
CM_R_GetModelBounds
================
*/
/*
====================
[EN] CM_R_GetNodeBounds (static): recursive helper that expands *bounds to contain the bounding boxes of all polygons and brushes in the subtree rooted at node. It handles children[0] iteratively and children[1] recursively, like other tree walks. Used by CM_GetNodeBounds.
     @param bounds [EN] in/out bounds accumulator (caller clears it first).
                   [RU] накопитель габаритов (вызывающий очищает его заранее).
     @param node [EN] current BSP node.
                 [RU] текущий узел BSP.
     @return [EN] none; [RU] ничего.
[RU] CM_R_GetNodeBounds (static): рекурсивный помощник, расширяющий *bounds так, чтобы охватить габаритные коробки всех полигонов и брашей поддерева с корнем node. Как и в других обходах, children[0] обрабатывается итеративно, children[1] — рекурсивно. Используется в CM_GetNodeBounds.
====================
*/
// [EN] pref: polygon reference iterator; bref: brush reference iterator.
// [RU] pref: итератор ссылок на полигоны; bref: итератор ссылок на браши.
static void CM_R_GetNodeBounds( idBounds *bounds, cm_node_t *node ) {
	cm_polygonRef_t *pref;
	cm_brushRef_t *bref;

	while ( 1 ) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			bounds->AddPoint( pref->p->bounds[0] );
			bounds->AddPoint( pref->p->bounds[1] );
		}
		for ( bref = node->brushes; bref; bref = bref->next ) {
			bounds->AddPoint( bref->b->bounds[0] );
			bounds->AddPoint( bref->b->bounds[1] );
		}
		if ( node->planeType == -1 ) {
			break;
		}
		CM_R_GetNodeBounds( bounds, node->children[1] );
		node = node->children[0];
	}
}

/*
================
CM_GetNodeBounds
================
*/
/*
====================
[EN] CM_GetNodeBounds: computes the bounding box of the whole subtree rooted at node by clearing *bounds, collecting all polygon/brush bounds via CM_R_GetNodeBounds, and if nothing was added (still cleared/invalid) replacing it with a zero box at the origin (bounds->Zero()). So an empty model gets bounds [0,0,0]-[0,0,0] rather than an invalid box.
     @param bounds [EN] output bounding box (overwritten).
                   [RU] выходные габариты (перезаписываются).
     @param node [EN] root node of the subtree (model->node).
                 [RU] корневой узел поддерева (model->node).
     @return [EN] none; [RU] ничего.
[RU] CM_GetNodeBounds: вычисляет габаритную коробку всего поддерева с корнем node: очищает *bounds, собирает габариты всех полигонов/брашей через CM_R_GetNodeBounds и, если ничего не добавлено (коробка всё ещё очищена/некорректна), заменяет её нулевой коробкой в начале координат (bounds->Zero()). Так пустая модель получает габариты [0,0,0]-[0,0,0], а не некорректную коробку.
====================
*/
void CM_GetNodeBounds( idBounds *bounds, cm_node_t *node ) {
	bounds->Clear();
	CM_R_GetNodeBounds( bounds, node );
	if ( bounds->IsCleared() ) {
		bounds->Zero();
	}
}

/*
================
CM_GetNodeContents
================
*/
/*
====================
[EN] CM_GetNodeContents: ORs together the contents flags of all polygons and brushes in the subtree rooted at node (iterative for children[0], recursive for children[1]) and returns the combined mask. FinishModel stores this in model->contents so callers can quickly know what kinds of space a model contains.
     @param node [EN] root node of the subtree (model->node).
                 [RU] корневой узел поддерева (model->node).
     @return [EN] bitwise OR of all contents flags in the subtree (0 if empty).
             [RU] побитовое ИЛИ всех флагов содержимого поддерева (0, если пусто).
[RU] CM_GetNodeContents: объединяет побитовым ИЛИ флаги содержимого всех полигонов и брашей поддерева с корнем node (итеративно для children[0], рекурсивно для children[1]) и возвращает итоговую маску. FinishModel сохраняет её в model->contents, чтобы вызывающие могли быстро узнать, какие виды пространства содержит модель.
====================
*/
// [EN] contents: accumulated flags; pref: polygon reference iterator; bref: brush reference iterator.
// [RU] contents: накопленные флаги; pref: итератор ссылок на полигоны; bref: итератор ссылок на браши.
int CM_GetNodeContents( cm_node_t *node ) {
	int contents;
	cm_polygonRef_t *pref;
	cm_brushRef_t *bref;

	contents = 0;
	while ( 1 ) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			contents |= pref->p->contents;
		}
		for ( bref = node->brushes; bref; bref = bref->next ) {
			contents |= bref->b->contents;
		}
		if ( node->planeType == -1 ) {
			break;
		}
		contents |= CM_GetNodeContents( node->children[1] );
		node = node->children[0];
	}
	return contents;
}

/*
==================
idCollisionModelManagerLocal::RemapEdges
==================
*/
/*
====================
[EN] RemapEdges: walks the BSP tree below node and rewrites the edge indices of every polygon (once per checkCount pass, using polygon checkcount) through the mapping table edgeRemap. The sign of the edge index is preserved: a negative index -k becomes -edgeRemap[k], a positive k becomes edgeRemap[k], so traversal direction is kept. Called by OptimizeArrays with a fresh checkCount after the edge array was compacted.
     @param node [EN] current BSP node (call with model->node).
                 [RU] текущий узел BSP (вызывать с model->node).
     @param edgeRemap [EN] old edge index -> new edge index table (index 0 unused; remap[0] should be 0).
                      [RU] таблица «старый индекс ребра -> новый индекс ребра» (индекс 0 не используется; remap[0] должен быть 0).
     @return [EN] none; [RU] ничего.
[RU] RemapEdges: обходит BSP-дерево ниже node и переписывает индексы рёбер каждого полигона (не более раза за проход checkCount, по checkcount полигона) через таблицу edgeRemap. Знак индекса ребра сохраняется: отрицательный -k становится -edgeRemap[k], положительный k становится edgeRemap[k], поэтому направление обхода не меняется. Вызывается из OptimizeArrays с новым checkCount после уплотнения массива рёбер.
====================
*/
// [EN] pref: polygon reference iterator; p: current polygon; i: edge index loop counter.
// [RU] pref: итератор ссылок на полигоны; p: текущий полигон; i: счётчик рёбер полигона.
void idCollisionModelManagerLocal::RemapEdges( cm_node_t *node, int *edgeRemap ) {
	cm_polygonRef_t *pref;
	cm_polygon_t *p;
	int i;

	while ( 1 ) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			p = pref->p;
			// [EN] Same checkcount dedupe as in other tree passes: a polygon may be linked at several nodes, remap its edges only once.
			// [RU] Та же защита checkcount, что и в других проходах: полигон может быть привязан к нескольким узлам, переназначаем его рёбра только один раз.
			// if we checked this polygon already
			if ( p->checkcount == checkCount ) {
				continue;
			}
			p->checkcount = checkCount;
			for ( i = 0; i < p->numEdges; i++ ) {
				if ( p->edges[i] < 0 ) {
					p->edges[i] = -edgeRemap[ abs(p->edges[i]) ];
				}
				else {
					p->edges[i] = edgeRemap[ p->edges[i] ];
				}
			}
		}
		if ( node->planeType == -1 ) {
			break;
		}

		RemapEdges( node->children[1], edgeRemap );
		node = node->children[0];
	}
}

// [EN] Original function header comment translated: "due to polygon merging and polygon removal the vertex and edge array can have a lot of unused entries."
// [RU] Перевод исходного комментария к функции: «из-за слияния и удаления полигонов в массивах вершин и рёбер может остаться много неиспользуемых записей».
/*
==================
idCollisionModelManagerLocal::OptimizeArrays

  due to polygon merging and polygon removal the vertex and edge array
  can have a lot of unused entries.
==================
*/
/*
====================
[EN] OptimizeArrays: compacts the model's vertex and edge arrays after merging/removal left holes. Step 1 (vertices): allocate remap[] for max(numVertices, numEdges) ints with Mem_ClearedAlloc. Mark every vertex referenced by any edge (loop i = 0..numEdges-1, INCLUDING the dummy edge 0 whose vertexNum entries are zero, so vertex 0 is always marked used - original quirk). Then build the new compact vertex array in place: for each old vertex marked used assign remap[i] = newNumVertices and copy the record down; update numVertices. Update vertexNum[0]/[1] of edges 1..numEdges-1 through remap. Step 2 (edges): keep edge 0 (dummy) implicitly, newNumEdges starts at 1; for i = 1..numEdges-1 if edges[i].numUsers != 0 assign remap[i] = newNumEdges and copy the edge record down; then checkCount++ and RemapEdges(model->node, remap) rewrites polygon edge lists, numEdges = newNumEdges. Finally remap[] is freed and vertices/edges arrays are reallocated to their exact new sizes (Mem_ClearedAlloc + memcpy + Mem_Free). Original quirks: after compaction the hash tables are stale (that is fine, loading is finished); vertices referenced only by unused edges are kept because marking uses all edges before edges are compacted; vertex 0 is kept even if unreferenced.
     @param model [EN] model whose arrays are compacted (node tree must already exist).
                [RU] модель, массивы которой уплотняются (дерево узлов уже должно существовать).
     @return [EN] none; [RU] ничего.
[RU] OptimizeArrays: уплотняет массивы вершин и рёбер модели после того, как слияние/удаление оставило «дыры». Шаг 1 (вершины): выделяем remap[] на max(numVertices, numEdges) int через Mem_ClearedAlloc. Помечаем каждую вершину, на которую ссылается хоть одно ребро (цикл i = 0..numEdges-1, ВКЛЮЧАЯ фиктивное ребро 0, у которого vertexNum равны нулю, поэтому вершина 0 всегда помечается используемой — особенность оригинала). Затем строим новый компактный массив вершин на месте: для каждой помеченной старой вершины remap[i] = newNumVertices и копируем запись вниз; обновляем numVertices. Обновляем vertexNum[0]/[1] рёбер 1..numEdges-1 через remap. Шаг 2 (рёбра): ребро 0 (фиктивное) сохраняется неявно, newNumEdges начинается с 1; для i = 1..numEdges-1, если edges[i].numUsers != 0, remap[i] = newNumEdges и копируем запись ребра вниз; затем checkCount++ и RemapEdges(model->node, remap) переписывает списки рёбер полигонов, numEdges = newNumEdges. В конце remap[] освобождается, а массивы вершин/рёбер перевыделяются под точные новые размеры (Mem_ClearedAlloc + memcpy + Mem_Free). Особенности оригинала: после уплотнения хэш-таблицы устаревают (это нормально, загрузка завершена); вершины, на которые ссылаются только неиспользуемые рёбра, сохраняются, так как пометка идёт по всем рёбрам до их уплотнения; вершина 0 сохраняется даже без ссылок.
====================
*/
// [EN] i: loop counter; newNumVertices: compacted vertex count; newNumEdges: compacted edge count (starts at 1 to keep dummy edge 0); v: pointer to the two vertex indices of the current edge; remap: shared int table (first used as used-vertex flags, then as vertex remap, then as edge remap); oldEdges/oldVertices: saved pointers to the old buffers for copying and freeing.
// [RU] i: счётчик циклов; newNumVertices: новое число вершин; newNumEdges: новое число рёбер (начинается с 1, сохраняя фиктивное ребро 0); v: указатель на два индекса вершин текущего ребра; remap: общая таблица int (сначала флаги используемых вершин, затем переназначение вершин, затем переназначение рёбер); oldEdges/oldVertices: сохранённые указатели на старые буферы для копирования и освобождения.
void idCollisionModelManagerLocal::OptimizeArrays( cm_model_t *model ) {
	int i, newNumVertices, newNumEdges, *v;
	int *remap;
	cm_edge_t *oldEdges;
	cm_vertex_t *oldVertices;

	remap = (int *) Mem_ClearedAlloc( Max( model->numVertices, model->numEdges ) * sizeof( int ) );
	// [EN] Mark vertices used by edges as 1. Original quirk: the loop starts at i = 0, so the dummy edge 0 (vertexNum = {0,0}) always marks vertex 0 as used.
	// [RU] Помечаем используемые рёбрами вершины единицей. Особенность оригинала: цикл начинается с i = 0, поэтому фиктивное ребро 0 (vertexNum = {0,0}) всегда помечает вершину 0 используемой.
	// get all used vertices
	for ( i = 0; i < model->numEdges; i++ ) {
		remap[ model->edges[i].vertexNum[0] ] = true;
		remap[ model->edges[i].vertexNum[1] ] = true;
	}
	// create remap index and move vertices
	newNumVertices = 0;
	for ( i = 0; i < model->numVertices; i++ ) {
		if ( remap[ i ] ) {
			remap[ i ] = newNumVertices;
			model->vertices[ newNumVertices ] = model->vertices[ i ];
			newNumVertices++;
		}
	}
	model->numVertices = newNumVertices;
	// [EN] Rewrite edge endpoint indices to the new compact vertex numbering (edge 0 is a dummy and is skipped).
	// [RU] Переписываем индексы концов рёбер на новую компактную нумерацию вершин (фиктивное ребро 0 пропускается).
	// change edge vertex indexes
	for ( i = 1; i < model->numEdges; i++ ) {
		v = model->edges[i].vertexNum;
		v[0] = remap[ v[0] ];
		v[1] = remap[ v[1] ];
	}

	// create remap index and move edges
	newNumEdges = 1;
	for ( i = 1; i < model->numEdges; i++ ) {
		// [EN] An edge is kept if at least one polygon still uses it (numUsers != 0); edges freed by merging have numUsers == 0 and are dropped.
		// [RU] Ребро сохраняется, если им ещё пользуется хотя бы один полигон (numUsers != 0); рёбра, освобождённые слиянием, имеют numUsers == 0 и отбрасываются.
		// if the edge is used
		if ( model->edges[ i ].numUsers ) {
			remap[ i ] = newNumEdges;
			model->edges[ newNumEdges ] = model->edges[ i ];
			newNumEdges++;
		}
	}
	// change polygon edge indexes
	checkCount++;
	// [EN] Fresh checkCount pass so RemapEdges processes every polygon once, then the new edge count is stored.
	// [RU] Новый проход checkCount, чтобы RemapEdges обработала каждый полигон один раз, затем сохраняется новое число рёбер.
	RemapEdges( model->node, remap );
	model->numEdges = newNumEdges;

	Mem_Free( remap );

	// [EN] Shrink vertex and edge buffers to exact sizes: allocate a cleared buffer, copy the compacted prefix, free the old buffer (Mem_Free on the old pointer).
	// [RU] Сжимаем буферы вершин и рёбер до точных размеров: выделяем обнулённый буфер, копируем уплотнённый префикс, освобождаем старый буфер (Mem_Free старого указателя).
	// realloc vertices
	oldVertices = model->vertices;
	if ( oldVertices ) {
		model->vertices = (cm_vertex_t *) Mem_ClearedAlloc( model->numVertices * sizeof(cm_vertex_t) );
		memcpy( model->vertices, oldVertices, model->numVertices * sizeof(cm_vertex_t) );
		Mem_Free( oldVertices );
	}

	// realloc edges
	oldEdges = model->edges;
	if ( oldEdges ) {
		model->edges = (cm_edge_t *) Mem_ClearedAlloc( model->numEdges * sizeof(cm_edge_t) );
		memcpy( model->edges, oldEdges, model->numEdges * sizeof(cm_edge_t) );
		Mem_Free( oldEdges );
	}
}

// [EN] Original header translation: FinishModel - final optimization/finalization step after all polygons and brushes of a model have been created.
// [RU] Перевод заголовка: FinishModel — завершающий шаг оптимизации/финализации после создания всех полигонов и брашей модели.
/*
================
idCollisionModelManagerLocal::FinishModel
================
*/
/*
====================
[EN] FinishModel: final pipeline run for a freshly built collision model. It runs four optimization passes, each with its own checkCount++ so checkcount dedupe works independently per pass: (1) MergeTreePolygons - merge coplanar neighbours; (2) FindInternalEdges - mark edges never needing collision tests; (3) CalculateEdgeNormals - compute cm_edge_t::normal for traces; (4) OptimizeArrays - compact vertex/edge arrays. Then it computes model->bounds via CM_GetNodeBounds, model->contents via CM_GetNodeContents and an approximate model->usedMemory byte count from the array sizes and polygon/brush/node/reference statistics. The two hash-spread debug Printf calls are commented out in the original.
     @param model [EN] model whose BSP tree and polygon lists are already built.
                [RU] модель, чьё BSP-дерево и списки полигонов уже построены.
     @return [EN] none; [RU] ничего.
[RU] FinishModel: завершающий конвейер для только что построенной коллизионной модели. Выполняет четыре прохода оптимизации, каждый со своим checkCount++, чтобы защита checkcount работала независимо: (1) MergeTreePolygons — слияние компланарных соседей; (2) FindInternalEdges — пометка рёбер, не требующих проверки столкновений; (3) CalculateEdgeNormals — вычисление cm_edge_t::normal для трассировки; (4) OptimizeArrays — уплотнение массивов вершин/рёбер. Затем вычисляются model->bounds через CM_GetNodeBounds, model->contents через CM_GetNodeContents и приблизительный объём model->usedMemory в байтах по размерам массивов и статистике полигонов/брашей/узлов/ссылок. Два отладочных Printf о разбросе хэша закомментированы в оригинале.
====================
*/
void idCollisionModelManagerLocal::FinishModel( cm_model_t *model ) {
	// [EN] Pass 1: merge coplanar polygons with the same material; must run BEFORE internal edges and normals because it changes edge usage.
	// [RU] Проход 1: слияние компланарных полигонов с одинаковым материалом; должен идти ДО поиска внутренних рёбер и нормалей, так как меняет использование рёбер.
	// try to merge polygons
	checkCount++;
	MergeTreePolygons( model, model->node );
	// [EN] Pass 2: mark internal edges (edges shared by two faces facing each other) - a mesh can never collide with an internal edge, so trace code skips them.
	// [RU] Проход 2: помечаем внутренние рёбра (общие для двух обращённых друг к другу граней) — сетка никогда не сталкивается с внутренним ребром, поэтому трассировка их пропускает.
	// find internal edges (no mesh can ever collide with internal edges)
	checkCount++;
	FindInternalEdges( model, model->node );
	// calculate edge normals
	checkCount++;
	CalculateEdgeNormals( model, model->node );

	//common->Printf( "%s vertex hash spread is %d\n", model->name.c_str(), cm_vertexHash->GetSpread() );
	//common->Printf( "%s edge hash spread is %d\n", model->name.c_str(), cm_edgeHash->GetSpread() );

	// [EN] Pass 4: remove unused vertices/edges left over by merging/removal; then recompute bounds and contents from the final tree and estimate used memory in bytes (block overheads are not counted exactly).
	// [RU] Проход 4: удаляем неиспользуемые вершины/рёбра, оставшиеся после слияния/удаления; затем пересчитываем габариты и содержимое по итоговому дереву и оцениваем занятую память в байтах (накладные расходы блоков учитываются приблизительно).
	// remove all unused vertices and edges
	OptimizeArrays( model );
	// get model bounds from brush and polygon bounds
	CM_GetNodeBounds( &model->bounds, model->node );
	// get model contents
	model->contents = CM_GetNodeContents( model->node );
	// total memory used by this model
	model->usedMemory = model->numVertices * sizeof(cm_vertex_t) +
						model->numEdges * sizeof(cm_edge_t) +
						model->polygonMemory +
						model->brushMemory +
						model->numNodes * sizeof(cm_node_t) +
						model->numPolygonRefs * sizeof(cm_polygonRef_t) +
						model->numBrushRefs * sizeof(cm_brushRef_t);
}

// [EN] Original header translation: LoadRenderModel - builds a collision model directly from a render model file (ASE, LWO or MA) when no precomputed .cm file is available.
// [RU] Перевод заголовка: LoadRenderModel — строит коллизионную модель прямо из файла render-модели (ASE, LWO или MA), когда готового .cm-файла нет.
/*
================
idCollisionModelManagerLocal::LoadRenderModel
================
*/
/*
====================
[EN] LoadRenderModel: converts an ASE, LWO or MA render model (file name "fileName") into a new collision model. Steps: check the file extension (only "ase", "lwo" or "ma"; other formats return NULL); check renderModelManager->CheckModel and get the render model via FindModel; allocate the model and a single leaf root node; pre-scan surfaces to see whether ANY surface's shader has SURF_COLLISION ("collision surface"); compute maxVertices/maxEdges by summing geometry->numVerts / numIndexes of surfaces that have collision contents (shader content flags & CONTENTS_REMOVE_UTIL) and, if the model has any collision surface, only of surfaces flagged SURF_COLLISION. Allocate cleared vertex/edge arrays, call SetupHash, resize both hash indices to these capacities and ClearHash(bounds of the render model). Then for every accepted surface and every triangle (indexes j, j+1, j+2 in steps of 3) build a winding from vertices [j+2], [j+1], [j+0] (reversed index order), compute its plane with GetPlane, negate it (original winding/orientation convention) and feed it to PolygonFromWinding(model, &w, plane, surf->shader, 1) - note primitiveNum is always 1 for render models. After all surfaces: CreateAxialBSPTree, isConvex = false, FinishModel, ShutdownHash and a Printf "loaded collision model %s". Returns the new model (not yet stored in the manager's models array; LoadModel does that).
     @param fileName [EN] file name/path of the render model (e.g. "models/objects/foo.ase").
                    [RU] имя/путь render-модели (например, "models/objects/foo.ase").
     @return [EN] pointer to the new collision model, or NULL if the extension is unsupported or the render model is not found.
             [RU] указатель на новую коллизионную модель или NULL, если расширение не поддерживается либо render-модель не найдена.
[RU] LoadRenderModel: преобразует render-модель ASE, LWO или MA (файл "fileName") в новую коллизионную модель. Шаги: проверка расширения (только "ase", "lwo" или "ma", иначе NULL); проверка renderModelManager->CheckModel и получение render-модели через FindModel; выделение модели и единственного корневого листа; предварительный проход по поверхностям — есть ли хоть у одной шейдер с SURF_COLLISION («collision surface»); подсчёт maxVertices/maxEdges суммированием geometry->numVerts / numIndexes по поверхностям со сталкиваемым содержимым (флаги содержимого шейдера & CONTENTS_REMOVE_UTIL), а если в модели есть collision surface — только по поверхностям с SURF_COLLISION. Выделяются обнулённые массивы вершин/рёбер, вызывается SetupHash, размеры обоих хэш-индексов подгоняются под ёмкости, ClearHash(bounds render-модели). Затем для каждой принятой поверхности и каждого треугольника (индексы j, j+1, j+2 с шагом 3) строится контур из вершин [j+2], [j+1], [j+0] (обратный порядок индексов), вычисляется плоскость через GetPlane, отрицается (соглашение ориентации оригинала) и передаётся в PolygonFromWinding(model, &w, plane, surf->shader, 1) — primitiveNum всегда равен 1. После всех поверхностей: CreateAxialBSPTree, isConvex = false, FinishModel, ShutdownHash и Printf "loaded collision model %s". Возвращает новую модель (ещё не помещённую в массив models менеджера; это делает LoadModel).
====================
*/
// [EN] i, j: surface and triangle-index loop counters; renderModel: loaded render model; surf: current surface; w: triangle winding; node: initial leaf node; model: new collision model; plane: triangle plane; bounds: render-model bounds for the hash; collisionSurface: true if any surface uses a SURF_COLLISION shader; extension: file extension string of fileName.
// [RU] i, j: счётчики поверхностей и индексов треугольников; renderModel: загруженная render-модель; surf: текущая поверхность; w: контур треугольника; node: начальный узел-лист; model: новая коллизионная модель; plane: плоскость треугольника; bounds: габариты render-модели для хэша; collisionSurface: true, если хоть одна поверхность использует шейдер с SURF_COLLISION; extension: строка расширения файла fileName.
cm_model_t *idCollisionModelManagerLocal::LoadRenderModel( const char *fileName ) {
	int i, j;
	idRenderModel *renderModel;
	const modelSurface_t *surf;
	idFixedWinding w;
	cm_node_t *node;
	cm_model_t *model;
	idPlane plane;
	idBounds bounds;
	bool collisionSurface;
	idStr extension;

	// [EN] Only ASE, LWO and MA render-model formats are converted here (other formats must come from a .cm file); extension comparison is case-insensitive.
	// [RU] Здесь преобразуются только форматы render-моделей ASE, LWO и MA (остальные должны загружаться из .cm-файла); сравнение расширения без учёта регистра.
	// only load ASE and LWO models
	idStr( fileName ).ExtractFileExtension( extension );
	if ( ( extension.Icmp( "ase" ) != 0 ) && ( extension.Icmp( "lwo" ) != 0 ) && ( extension.Icmp( "ma" ) != 0 ) ) {
		return NULL;
	}

	if ( !renderModelManager->CheckModel( fileName ) ) {
		return NULL;
	}

	renderModel = renderModelManager->FindModel( fileName );

	model = AllocModel();
	model->name = fileName;
	node = AllocNode( model, NODE_BLOCK_SIZE_SMALL );
	node->planeType = -1;
	model->node = node;

	model->maxVertices = 0;
	model->numVertices = 0;
	model->maxEdges = 0;
	model->numEdges = 0;

	// [EN] Bounds of the render model are used only as the extent/origin of the vertex hash grid (ClearHash); the final collision bounds are recomputed by FinishModel.
	// [RU] Габариты render-модели используются только как протяжённость/начало сетки хэша вершин (ClearHash); итоговые габариты столкновений пересчитываются в FinishModel.
	bounds = renderModel->Bounds( NULL );

	// [EN] First pass over surfaces: if ANY surface shader has SURF_COLLISION, the model is treated as having a dedicated collision mesh and only surfaces with SURF_COLLISION are converted (visual-only surfaces are ignored).
	// [RU] Первый проход по поверхностям: если хоть у одного шейдера есть SURF_COLLISION, модель считается имеющей отдельную коллизионную сетку, и преобразуются только поверхности с SURF_COLLISION (чисто визуальные игнорируются).
	collisionSurface = false;
	for ( i = 0; i < renderModel->NumSurfaces(); i++ ) {
		surf = renderModel->Surface( i );
		if ( surf->shader->GetSurfaceFlags() & SURF_COLLISION ) {
			collisionSurface = true;
		}
	}

	for ( i = 0; i < renderModel->NumSurfaces(); i++ ) {
		surf = renderModel->Surface( i );
		// [EN] Surface without collision contents (only AREAPORTAL/NOCSG flags or none) is skipped entirely.
		// [RU] Поверхность без сталкиваемого содержимого (только флаги AREAPORTAL/NOCSG или пусто) полностью пропускается.
		// if this surface has no contents
		if ( ! ( surf->shader->GetContentFlags() & CONTENTS_REMOVE_UTIL ) ) {
			continue;
		}
		// [EN] If the model has dedicated collision surfaces, skip every surface that is not flagged SURF_COLLISION.
		// [RU] Если в модели есть выделенные collision-поверхности, пропускаем все поверхности без флага SURF_COLLISION.
		// if the model has a collision surface and this surface is not a collision surface
		if ( collisionSurface && !( surf->shader->GetSurfaceFlags() & SURF_COLLISION ) ) {
			continue;
		}
		// [EN] Capacity estimate: index count (3 per triangle) is an upper bound for the number of edges GetEdge may create; surfaces skipped by the two filters above contribute nothing.
		// [RU] Оценка ёмкости: число индексов (3 на треугольник) — верхняя граница числа рёбер, которое может создать GetEdge; пропущенные двумя фильтрами выше поверхности ничего не добавляют.
		// get max verts and edges
		model->maxVertices += surf->geometry->numVerts;
		model->maxEdges += surf->geometry->numIndexes;
	}

	model->vertices = (cm_vertex_t *) Mem_ClearedAlloc( model->maxVertices * sizeof(cm_vertex_t) );
	model->edges = (cm_edge_t *) Mem_ClearedAlloc( model->maxEdges * sizeof(cm_edge_t) );

	// [EN] Hash setup for the whole model: buckets are resized to the estimated capacities, ClearHash prepares the grid from the render-model bounds so vertices of neighbouring triangles match.
	// [RU] Подготовка хэша на всю модель: таблицы увеличиваются под оценки ёмкостей, ClearHash готовит сетку по габаритам render-модели, чтобы вершины соседних треугольников совпадали.
	// setup hash to speed up finding shared vertices and edges
	SetupHash();

	cm_vertexHash->ResizeIndex( model->maxVertices );
	cm_edgeHash->ResizeIndex( model->maxEdges );

	ClearHash( bounds );

	for ( i = 0; i < renderModel->NumSurfaces(); i++ ) {
		surf = renderModel->Surface( i );
		// if this surface has no contents
		if ( ! ( surf->shader->GetContentFlags() & CONTENTS_REMOVE_UTIL ) ) {
			continue;
		}
		// if the model has a collision surface and this surface is not a collision surface
		if ( collisionSurface && !( surf->shader->GetSurfaceFlags() & SURF_COLLISION ) ) {
			continue;
		}

		// [EN] Each triangle: indexes are read in reverse order [j+2], [j+1], [j+0] and the resulting plane is negated, matching the engine's clockwise winding convention. Note the original quirk: every triangle is passed the same primitiveNum = 1.
		// [RU] Каждый треугольник: индексы читаются в обратном порядке [j+2], [j+1], [j+0], а полученная плоскость отрицается — под соглашение движка о часовом обходе. Особенность оригинала: всем треугольникам передаётся один и тот же primitiveNum = 1.
		for ( j = 0; j < surf->geometry->numIndexes; j += 3 ) {
			w.Clear();
			w += surf->geometry->verts[ surf->geometry->indexes[ j + 2 ] ].xyz;
			w += surf->geometry->verts[ surf->geometry->indexes[ j + 1 ] ].xyz;
			w += surf->geometry->verts[ surf->geometry->indexes[ j + 0 ] ].xyz;
			w.GetPlane( plane );
			plane = -plane;
			PolygonFromWinding( model, &w, plane, surf->shader, 1 );
		}
	}

	// [EN] Build the axial BSP tree over all polygons created from the triangles; the model is then finalized (merge, internal edges, normals, compaction) and the shared hashes are released.
	// [RU] Строим осевое BSP-дерево по всем полигонам из треугольников; затем модель финализируется (слияние, внутренние рёбра, нормали, уплотнение), а общие хэши освобождаются.
	// create a BSP tree for the model
	model->node = CreateAxialBSPTree( model, model->node );

	model->isConvex = false;

	FinishModel( model );

	// shutdown the hash
	ShutdownHash();

	common->Printf( "loaded collision model %s\n", model->name.c_str() );

	return model;
}

// [EN] Original header translation: CollisionModelForMapEntity - creates a collision model from the brushes and patches of one map entity (the world entity or an inline model such as a moving platform, door, or static mesh).
// [RU] Перевод заголовка: CollisionModelForMapEntity — создаёт коллизионную модель из брашей и патчей одной сущности карты (world-сущности или inline-модели: движущаяся платформа, дверь, статическая геометрия).
/*
================
idCollisionModelManagerLocal::CollisionModelForMapEntity
================
*/
/*
====================
[EN] CollisionModelForMapEntity: creates a complete collision model from one map entity (the world entity, an inline brush model or a patch mesh). Entities without primitives return NULL immediately. Name selection: entity epair "model", else epair "name", else "worldMap" for the first model (numModels == 0) or "unnamed inline model" for later ones. It allocates a fresh cm_model_t and one small leaf node, asks CM_EstimateVertsAndEdges for vertex/edge capacities, allocates cleared vertex/edge arrays and resizes the shared hash indices for them. First pass: every brush primitive is converted with ConvertBrush (bounds, planes, contents) so the brush volumes exist. Then it counts the brush references at the root node (CM_CountNodeBrushes): if more than 4 brushes exist the axial BSP tree is built (CreateAxialBSPTree) to sort the references spatially; otherwise the root simply becomes a leaf (planeType = -1) with all references in one list. The hash grid bounds are taken from the node bounds when there are brushes, else a fixed [-256..256] cube is used. ClearHash resets the hash for this model because different models never share vertices/edges. Second pass: patches are converted with ConvertPatch and brush sides with ConvertBrushSides into collision polygons (the negative primitive number convention for patches lets brush-chopping tell patches and brush sides apart). Finally FinishModel runs merge/internal-edges/normals/compaction and the model is returned (caller stores it in models[]).
     @param mapEnt [EN] map entity whose primitives (TYPE_BRUSH, TYPE_PATCH) are converted.
                   [RU] сущность карты, примитивы которой (TYPE_BRUSH, TYPE_PATCH) преобразуются.
     @return [EN] pointer to the new collision model, or NULL if the entity has no primitives.
             [RU] указатель на новую коллизионную модель или NULL, если у сущности нет примитивов.
[RU] CollisionModelForMapEntity: создаёт полноценную коллизионную модель из одной сущности карты (world-сущность, inline-модель из брашей или сетка патча). Сущности без примитивов сразу дают NULL. Выбор имени: epair сущности "model", иначе epair "name", иначе "worldMap" для первой модели (numModels == 0) или "unnamed inline model" для последующих. Выделяются новая cm_model_t и один небольшой узел-лист; CM_EstimateVertsAndEdges оценивает ёмкости массивов вершин/рёбер, выделяются обнулённые массивы, и размеры общих хэш-индексов подгоняются под них. Первый проход: каждый примитив-браш преобразуется ConvertBrush (габариты, плоскости, содержимое), чтобы объёмы брашей существовали. Затем считается число ссылок на браши в корневом узле (CM_CountNodeBrushes): при более чем 4 брашах строится осевое BSP-дерево (CreateAxialBSPTree) для пространственной сортировки ссылок; иначе корень становится листом (planeType = -1) с одним общим списком. Габариты сетки хэша берутся из габаритов узла при наличии брашей, иначе используется фиксированный куб [-256..256]. ClearHash сбрасывает хэш под эту модель, так как разные модели не разделяют вершины/рёбра. Второй проход: патчи преобразуются ConvertPatch, стороны брашей — ConvertBrushSides в коллизионные полигоны (соглашение об отрицательном номере примитива для патчей позволяет при обрезке брашами отличать патчи от сторон брашей). В конце FinishModel выполняет слияние, поиск внутренних рёбер, нормали и уплотнение, и модель возвращается (вызывающий сохраняет её в models[]).
====================
*/
// [EN] model: new collision model; bounds: scratch bounds used (from brushes or fallback cube) for the vertex hash grid; name: chosen model name string; i: primitive loop counter; brushCount: number of brushes linked at the root node.
// [RU] model: новая коллизионная модель; bounds: вспомогательные габариты (из брашей или запасной куб) для сетки хэша вершин; name: выбранная строка имени модели; i: счётчик примитивов; brushCount: число брашей, привязанных к корневому узлу.
cm_model_t *idCollisionModelManagerLocal::CollisionModelForMapEntity( const idMapEntity *mapEnt ) {
	cm_model_t *model;
	idBounds bounds;
	const char *name;
	int i, brushCount;

	// if the entity has no primitives
	if ( mapEnt->GetNumPrimitives() < 1 ) {
		return NULL;
	}

	// [EN] Name for the collision model (used for .cm lookup/diagnostics): prefer epair "model" (the model path of brush entities), then "name", then a default. The first model built for a map is always the world ("worldMap").
	// [RU] Имя коллизионной модели (для поиска .cm и диагностики): сначала epair "model" (путь модели у brush-сущностей), затем "name", затем значение по умолчанию. Первая модель карты — всегда мир ("worldMap").
	// get a name for the collision model
	mapEnt->epairs.GetString( "model", "", &name );
	if ( !name[0] ) {
		mapEnt->epairs.GetString( "name", "", &name );
		if ( !name[0] ) {
			if ( !numModels ) {
				// first model is always the world
				name = "worldMap";
			}
			else {
				name = "unnamed inline model";
			}
		}
	}

	model = AllocModel();
	model->node = AllocNode( model, NODE_BLOCK_SIZE_SMALL );

	CM_EstimateVertsAndEdges( mapEnt, &model->maxVertices, &model->maxEdges );
	model->numVertices = 0;
	model->numEdges = 0;
	model->vertices = (cm_vertex_t *) Mem_ClearedAlloc( model->maxVertices * sizeof(cm_vertex_t) );
	model->edges = (cm_edge_t *) Mem_ClearedAlloc( model->maxEdges * sizeof(cm_edge_t) );

	cm_vertexHash->ResizeIndex( model->maxVertices );
	cm_edgeHash->ResizeIndex( model->maxEdges );

	model->name = name;
	model->isConvex = false;

	// convert brushes
	for ( i = 0; i < mapEnt->GetNumPrimitives(); i++ ) {
		idMapPrimitive	*mapPrim;

		mapPrim = mapEnt->GetPrimitive(i);
		if ( mapPrim->GetType() == idMapPrimitive::TYPE_BRUSH ) {
			ConvertBrush( model, static_cast<idMapBrush*>(mapPrim), i );
			continue;
		}
	}

	// [EN] Spatial subdivision heuristic: with at most 4 brushes a single leaf list is cheap enough; with more brushes an axial BSP tree is built so traces only visit nearby brushes. When the tree is not built the root is explicitly marked as a leaf; CreateAxialBSPTree itself also sets planeType to -1 when no splitter is found.
	// [RU] Эвристика пространственного разбиения: при не более чем 4 брашах достаточно одного списка-листа; при большем числе строится осевое BSP-дерево, чтобы трассировка посещала только близкие браши. Если дерево не строится, корень явно помечается листом; CreateAxialBSPTree сама ставит planeType = -1, когда секущая не найдена.
	// create an axial bsp tree for the model if it has more than just a bunch brushes
	brushCount = CM_CountNodeBrushes( model->node );
	if ( brushCount > 4 ) {
		model->node = CreateAxialBSPTree( model, model->node );
	} else {
		model->node->planeType = -1;
	}

	// [EN] Bounds for the vertex hash grid: if the entity has brushes take the real bounds of their subtree, otherwise use a fixed 512x512x512 cube around the origin (patch/brush-side vertices are then hashed relative to it).
	// [RU] Габариты для сетки хэша вершин: если у сущности есть браши — реальные габариты их поддерева, иначе фиксированный куб 512x512x512 вокруг начала координат (относительно него затем хэшируются вершины патчей/сторон брашей).
	// get bounds for hash
	if ( brushCount ) {
		CM_GetNodeBounds( &bounds, model->node );
	} else {
		bounds[0].Set( -256, -256, -256 );
		bounds[1].Set( 256, 256, 256 );
	}

	// [EN] Each model has its own vertex/edge numbering, so the shared hash tables are cleared before polygons of this model are created.
	// [RU] У каждой модели своя нумерация вершин/рёбер, поэтому перед созданием полигонов этой модели общие хэш-таблицы очищаются.
	// different models do not share edges and vertices with each other, so clear the hash
	ClearHash( bounds );

	// [EN] Second pass creates the actual collision polygons from patches (ConvertPatch tessellates and passes negative primitive numbers) and from brush sides (ConvertBrushSides clips each side's base winding). Brush volumes themselves were already created in the first pass.
	// [RU] Второй проход создаёт собственно коллизионные полигоны из патчей (ConvertPatch тесселирует и передаёт отрицательные номера примитивов) и из сторон брашей (ConvertBrushSides обрезает базовый контур каждой стороны). Сами объёмы брашей уже созданы в первом проходе.
	// create polygons from patches and brushes
	for ( i = 0; i < mapEnt->GetNumPrimitives(); i++ ) {
		idMapPrimitive	*mapPrim;

		mapPrim = mapEnt->GetPrimitive(i);
		if ( mapPrim->GetType() == idMapPrimitive::TYPE_PATCH ) {
			ConvertPatch( model, static_cast<idMapPatch*>(mapPrim), i );
			continue;
		}
		if ( mapPrim->GetType() == idMapPrimitive::TYPE_BRUSH ) {
			ConvertBrushSides( model, static_cast<idMapBrush*>(mapPrim), i );
			continue;
		}
	}

	FinishModel( model );

	return model;
}

/*
================
idCollisionModelManagerLocal::FindModel
================
*/
/*
====================
[EN] FindModel: searches the currently loaded models for a model whose name matches "name" case-insensitively (idStr::Icmp == 0) and returns its index (which is also its cmHandle_t). Returns -1 when no loaded model has that name. Linear scan over models[0..numModels-1], including the world model 0.
     @param name [EN] model name/path to look for.
                [RU] имя/путь модели для поиска.
     @return [EN] model index >= 0 if found, -1 otherwise.
             [RU] индекс модели >= 0 при совпадении, иначе -1.
[RU] FindModel: ищет среди загруженных моделей модель, имя которой совпадает с "name" без учёта регистра (idStr::Icmp == 0), и возвращает её индекс (он же cmHandle_t). Если загруженной модели с таким именем нет — возвращает -1. Линейный просмотр models[0..numModels-1], включая модель мира 0.
====================
*/
// [EN] i: model slot index scanned from 0.
// [RU] i: индекс слота модели, перебираемый с 0.
cmHandle_t idCollisionModelManagerLocal::FindModel( const char *name ) {
	int i;

	// check if this model is already loaded
	for ( i = 0; i < numModels; i++ ) {
		if ( !models[i]->name.Icmp( name ) ) {
			break;
		}
	}
	// if the model is already loaded
	if ( i < numModels ) {
		return i;
	}
	return -1;
}

/*
==================
idCollisionModelManagerLocal::PrintModelInfo
==================
*/
/*
====================
[EN] PrintModelInfo: prints a human-readable memory/geometry report for one model via common->Printf: vertex, edge, polygon, brush, node, polygon-reference and brush-reference counts with their memory in KB ((bytes >> 10)), then the number of internal edges, sharp edges, removed polygons, merged polygons and total used memory in KB. Used by ModelInfo and as diagnostics in TrmFromModel failures.
     @param model [EN] model (or an accumulated statistics struct, see AccumulateModelInfo) to print.
                  [RU] модель (или накопленная структура статистики, см. AccumulateModelInfo) для печати.
     @return [EN] none; [RU] ничего.
[RU] PrintModelInfo: печатает отчёт о геометрии и памяти модели через common->Printf: количество вершин, рёбер, полигонов, брашей, узлов, ссылок на полигоны и браши с их памятью в КБ ((байты >> 10)), затем число внутренних рёбер, острых рёбер, удалённых полигонов, объединённых полигонов и общий объём использованной памяти в КБ. Используется в ModelInfo и для диагностики при ошибках TrmFromModel.
====================
*/
void idCollisionModelManagerLocal::PrintModelInfo( const cm_model_t *model ) {
	common->Printf( "%6i vertices (%i KB)\n", model->numVertices, (model->numVertices * sizeof(cm_vertex_t))>>10 );
	common->Printf( "%6i edges (%i KB)\n", model->numEdges, (model->numEdges * sizeof(cm_edge_t))>>10 );
	common->Printf( "%6i polygons (%i KB)\n", model->numPolygons, model->polygonMemory>>10 );
	common->Printf( "%6i brushes (%i KB)\n", model->numBrushes, model->brushMemory>>10 );
	common->Printf( "%6i nodes (%i KB)\n", model->numNodes, (model->numNodes * sizeof(cm_node_t))>>10 );
	common->Printf( "%6i polygon refs (%i KB)\n", model->numPolygonRefs, (model->numPolygonRefs * sizeof(cm_polygonRef_t))>>10 );
	common->Printf( "%6i brush refs (%i KB)\n", model->numBrushRefs, (model->numBrushRefs * sizeof(cm_brushRef_t))>>10 );
	common->Printf( "%6i internal edges\n", model->numInternalEdges );
	common->Printf( "%6i sharp edges\n", model->numSharpEdges );
	common->Printf( "%6i contained polygons removed\n", model->numRemovedPolys );
	common->Printf( "%6i polygons merged\n", model->numMergedPolys );
	common->Printf( "%6i KB total memory used\n", model->usedMemory>>10 );
}

/*
================
idCollisionModelManagerLocal::AccumulateModelInfo
================
*/
/*
====================
[EN] AccumulateModelInfo: fills the given model struct with the sum of the statistics of all loaded models models[0..numModels-1]: counts of vertices, edges, polygons, brushes, nodes, brush/polygon refs, internal/sharp edges, removed/merged polygons, polygon/brush memory and total used memory. It first zeroes the whole struct with memset. Original quirk: cm_model_t contains an idStr "name" member (a C++ object) which is overwritten with memset here; this is the original code and works because the struct is used purely as a stats container (never destroyed or reinitialized as an idStr). Used for the "-1 = all models" report and the end-of-BuildModels summary.
     @param model [EN] output statistics struct (overwritten; no pointers are touched).
                [RU] выходная структура статистики (перезаписывается; указатели не затрагиваются).
     @return [EN] none; [RU] ничего.
[RU] AccumulateModelInfo: заполняет переданную структуру модели суммой статистики всех загруженных моделей models[0..numModels-1]: количество вершин, рёбер, полигонов, брашей, узлов, ссылок на браши/полигоны, внутренних/острых рёбер, удалённых/объединённых полигонов, память полигонов/брашей и общую использованную память. Сначала вся структура обнуляется через memset. Особенность оригинала: cm_model_t содержит член idStr "name" (C++-объект), который здесь перезаписывается memset; это исходный код, и он работает, потому что структура используется только как контейнер статистики (никогда не разрушается и не инициализируется заново как idStr). Применяется для отчёта "-1 = все модели" и итогов в конце BuildModels.
====================
*/
// [EN] i: model slot loop counter.
// [RU] i: счётчик слотов моделей.
void idCollisionModelManagerLocal::AccumulateModelInfo( cm_model_t *model ) {
	int i;

	memset( model, 0, sizeof( *model ) );
	// [EN] Original comment translated: "accumulate statistics of all loaded models" (the trace-model temporary slot MAX_SUBMODELS is not included).
	// [RU] Перевод исходного комментария: «накапливаем статистику всех загруженных моделей» (временный слот модели трассировки MAX_SUBMODELS не учитывается).
	// accumulate statistics of all loaded models
	for ( i = 0; i < numModels; i++ ) {
		model->numVertices += models[i]->numVertices;
		model->numEdges += models[i]->numEdges;
		model->numPolygons += models[i]->numPolygons;
		model->polygonMemory += models[i]->polygonMemory;
		model->numBrushes += models[i]->numBrushes;
		model->brushMemory += models[i]->brushMemory;
		model->numNodes += models[i]->numNodes;
		model->numBrushRefs += models[i]->numBrushRefs;
		model->numPolygonRefs += models[i]->numPolygonRefs;
		model->numInternalEdges += models[i]->numInternalEdges;
		model->numSharpEdges += models[i]->numSharpEdges;
		model->numRemovedPolys += models[i]->numRemovedPolys;
		model->numMergedPolys += models[i]->numMergedPolys;
		model->usedMemory += models[i]->usedMemory;
	}
}

/*
================
idCollisionModelManagerLocal::ModelInfo
================
*/
/*
====================
[EN] ModelInfo: console/debug command body that prints information about one collision model. model == -1 means "all loaded models": it accumulates the statistics into a local cm_model_t and prints them. Otherwise the handle is validated (negative, above MAX_SUBMODELS or above maxModels, or an empty models[] slot -> prints an "invalid model handle"/"invalid model" message) and PrintModelInfo is called for models[model]. Original quirk: the bounds check uses "model > maxModels" (not >=), but the models array has maxModels+1 entries and slot maxModels is either the trace model or NULL, so the following !models[model] check catches it.
     @param model [EN] model handle to inspect, or -1 for the aggregate report.
                [RU] дескриптор модели для отчёта или -1 для суммарного отчёта.
     @return [EN] none; [RU] ничего.
[RU] ModelInfo: тело консольной/отладочной команды, печатающей информацию о коллизионной модели. model == -1 означает «все загруженные модели»: статистика собирается в локальную cm_model_t и печатается. Иначе дескриптор проверяется (отрицательный, больше MAX_SUBMODELS или maxModels, либо пустой слот models[] -> печатается сообщение "invalid model handle"/"invalid model") и для models[model] вызывается PrintModelInfo. Особенность оригинала: в проверке границ используется "model > maxModels" (а не >=), но массив models имеет maxModels+1 элементов, и слот maxModels — либо модель трассировки, либо NULL, поэтому следующая проверка !models[model] его отсекает.
====================
*/
// [EN] modelInfo: stack-local statistics container used when model == -1.
// [RU] modelInfo: локальная на стеке структура статистики для случая model == -1.
void idCollisionModelManagerLocal::ModelInfo( cmHandle_t model ) {
	cm_model_t modelInfo;

	if ( model == -1 ) {
		AccumulateModelInfo( &modelInfo );
		PrintModelInfo( &modelInfo );
		return;
	}
	if ( model < 0 || model > MAX_SUBMODELS || model > maxModels ) {
		common->Printf( "idCollisionModelManagerLocal::ModelInfo: invalid model handle\n" );
		return;
	}
	if ( !models[model] ) {
		common->Printf( "idCollisionModelManagerLocal::ModelInfo: invalid model\n" );
		return;
	}

	PrintModelInfo( models[model] );
}

/*
================
idCollisionModelManagerLocal::ListModels
================
*/
/*
====================
[EN] ListModels: debug command that prints one line per loaded collision model: slot index, used memory in KB (usedMemory >> 10) and model name, then a summary line with total memory in KB and the number of models.
     @return [EN] none; [RU] ничего.
[RU] ListModels: отладочная команда, печатающая по строке на каждую загруженную коллизионную модель: индекс слота, использованную память в КБ (usedMemory >> 10) и имя модели, затем итоговую строку с общей памятью в КБ и числом моделей.
====================
*/
// [EN] i: model slot loop counter; totalMemory: accumulated used memory in bytes.
// [RU] i: счётчик слотов моделей; totalMemory: накопленная использованная память в байтах.
void idCollisionModelManagerLocal::ListModels( void ) {
	int i, totalMemory;

	totalMemory = 0;
	for ( i = 0; i < numModels; i++ ) {
		common->Printf( "%4d: %5d KB   %s\n", i, (models[i]->usedMemory>>10), models[i]->name.c_str() );
		totalMemory += models[i]->usedMemory;
	}
	common->Printf( "%4d KB in %d models\n", (totalMemory>>10), numModels );
}

/*
================
idCollisionModelManagerLocal::BuildModels
================
*/
/*
====================
[EN] BuildModels: makes sure collision models exist for the given map file. First it tries LoadCollisionModelFile(map name, geometry CRC): if a valid cached .cm file exists it is loaded and no geometry conversion is done. Otherwise (cache missing or CRC mismatch): if the map has zero entities it returns without building anything (original quirk: timer.Stop() is skipped on this early return, harmless because the timer is local); loads the .proc BSP with LoadProcBSP for solid-space pruning; loops over all map entities, checking numModels against MAX_SUBMODELS (Error if exceeded), creating each model via CollisionModelForMapEntity and storing it in models[numModels] when non-NULL; frees procNodes (proc BSP is used only for optimization) and calls WriteCollisionModelsToFile(map name, 0, numModels, geometryCRC) to cache the result. Finally stops the timer and prints statistics: total collision data summary via AccumulateModelInfo + PrintModelInfo, model count and elapsed milliseconds.
     @param mapFile [EN] map file being loaded (name, geometry CRC, modification time, entity list).
                    [RU] файл карты (имя, геометрический CRC, время изменения, список сущностей).
     @return [EN] none; [RU] ничего.
[RU] BuildModels: обеспечивает наличие коллизионных моделей для данного файла карты. Сначала пробует LoadCollisionModelFile(имя карты, геометрический CRC): если есть валидный кэш .cm, он загружается и геометрия не конвертируется. Иначе (кэша нет или CRC не совпал): если в карте нет сущностей — выход без построения (особенность оригинала: timer.Stop() при этом раннем выходе пропускается, что безвредно, так как таймер локальный); загружается .proc BSP через LoadProcBSP для отсечения внутри твёрдого тела; перебираются все сущности карты с проверкой numModels против MAX_SUBMODELS (Error при превышении), каждая модель создаётся CollisionModelForMapEntity и при не-NULL сохраняется в models[numModels]; освобождается procNodes (proc BSP нужен только для оптимизации) и вызывается WriteCollisionModelsToFile(имя карты, 0, numModels, geometryCRC) для кэширования результата. В конце таймер останавливается и печатается статистика: сводка данных столкновений через AccumulateModelInfo + PrintModelInfo, число моделей и затраченные миллисекунды.
====================
*/
// [EN] i: entity loop counter; mapEnt: current map entity; timer: idTimer measuring the loading time (Milliseconds() after Stop()).
// [RU] i: счётчик сущностей; mapEnt: текущая сущность карты; timer: idTimer, измеряющий время загрузки (Milliseconds() после Stop()).
void idCollisionModelManagerLocal::BuildModels( const idMapFile *mapFile ) {
	int i;
	const idMapEntity *mapEnt;

	idTimer timer;
	timer.Start();

	// [EN] Cache hit: LoadCollisionModelFile returns true when a .cm file matching the map name and geometry CRC was loaded; then the geometry below is skipped entirely.
	// [RU] Попадание в кэш: LoadCollisionModelFile возвращает true, когда загружен .cm-файл, совпадающий с именем карты и геометрическим CRC; тогда вся геометрия ниже пропускается.
	if ( !LoadCollisionModelFile( mapFile->GetName(), mapFile->GetGeometryCRC() ) ) {

		// [EN] Empty map: nothing to build, return (note: this early return bypasses timer.Stop() and all statistics printing below).
		// [RU] Пустая карта: строить нечего, выходим (замечание: этот ранний выход пропускает timer.Stop() и всю печать статистики ниже).
		if ( !mapFile->GetNumEntities() ) {
			return;
		}

		// load the .proc file bsp for data optimisation
		LoadProcBSP( mapFile->GetName() );

		// convert brushes and patches to collision data
		for ( i = 0; i < mapFile->GetNumEntities(); i++ ) {
			mapEnt = mapFile->GetEntity(i);

			if ( numModels >= MAX_SUBMODELS ) {
				common->Error( "idCollisionModelManagerLocal::BuildModels: more than %d collision models", MAX_SUBMODELS );
				break;
			}
			// [EN] One collision model per map entity that has primitives; CollisionModelForMapEntity returns NULL for entities without primitives (e.g. plain point/light entities) and those slots stay untouched.
			// [RU] По одной коллизионной модели на сущность карты с примитивами; CollisionModelForMapEntity возвращает NULL для сущностей без примитивов (например, точечных/световых) — такие слоты не заполняются.
			models[numModels] = CollisionModelForMapEntity( mapEnt );
			if ( models[ numModels] ) {
				numModels++;
			}
		}

		// [EN] .proc BSP nodes are needed only during the conversion (pruning), so they are freed before writing the .cm cache.
		// [RU] Узлы .proc BSP нужны только во время преобразования (отсечения), поэтому освобождаются до записи кэша .cm.
		// free the proc bsp which is only used for data optimization
		Mem_Free( procNodes );
		procNodes = NULL;

		// [EN] Write the freshly built models into the .cm cache file so the next load with the same geometry CRC is instant.
		// [RU] Записываем только что построенные модели в кэш-файл .cm, чтобы следующая загрузка с тем же геометрическим CRC была мгновенной.
		// write the collision models to a file
		WriteCollisionModelsToFile( mapFile->GetName(), 0, numModels, mapFile->GetGeometryCRC() );
	}

	timer.Stop();

	// [EN] Accumulate the statistics of all loaded models into a stack local (original: plain local struct, stats only) and print them along with the elapsed time in milliseconds.
	// [RU] Собираем статистику всех загруженных моделей в локальную переменную (в оригинале — обычная локальная структура только для статистики) и печатаем её вместе с затраченным временем в миллисекундах.
	// print statistics on collision data
	cm_model_t model;
	AccumulateModelInfo( &model );
	common->Printf( "collision data:\n" );
	common->Printf( "%6i models\n", numModels );
	PrintModelInfo( &model );
	common->Printf( "%.0f msec to load collision data.\n", timer.Milliseconds() );
}


/*
================
idCollisionModelManagerLocal::LoadMap
================
*/
/*
====================
[EN] LoadMap: loads/builds all collision models for a map file. If mapFile is NULL it raises common->Error. If a collision map is already loaded: when map name AND file modification time match, it prints "Using loaded version" and returns immediately (reuse); if only the name matches it prints "Reloading modified map" and falls through to FreeMap. In all reload cases FreeMap() releases the previous map. Then it resets the manager (Clear), allocates the models array of maxModels+1 = MAX_SUBMODELS+1 pointers (the extra slot index MAX_SUBMODELS holds the shared trace-model structure), sets up hash tables and the trace-model structure, builds all models from the map (BuildModels reads the map's .cm cache or builds new collision data), stores mapName and mapFileTime, marks loaded = true and deletes the hash tables at the end.
     @param mapFile [EN] map file to load collision models from; must not be NULL.
                    [RU] файл карты для загрузки коллизионных моделей; не должен быть NULL.
     @return [EN] none; [RU] ничего.
[RU] LoadMap: загружает/строит все коллизионные модели для файла карты. Если mapFile == NULL — common->Error. Если коллизионная карта уже загружена: при совпадении имени карты И времени изменения файла печатается "Using loaded version" и происходит немедленный выход (переиспользование); при совпадении только имени печатается "Reloading modified map" и выполняется FreeMap. Во всех случаях перезагрузки FreeMap() освобождает предыдущую карту. Затем менеджер сбрасывается (Clear), выделяется массив models из maxModels+1 = MAX_SUBMODELS+1 указателей (дополнительный слот с индексом MAX_SUBMODELS хранит общую структуру модели трассировки), настраиваются хэш-таблицы и структура модели трассировки, строятся все модели карты (BuildModels читает .cm-кэш карты или строит новые данные столкновений), сохраняются mapName и mapFileTime, ставится loaded = true, и в конце удаляются хэш-таблицы.
====================
*/
void idCollisionModelManagerLocal::LoadMap( const idMapFile *mapFile ) {

	if ( mapFile == NULL ) {
		common->Error( "idCollisionModelManagerLocal::LoadMap: NULL mapFile" );
	}

	// [EN] Reuse check: if the same map name and the same file timestamp are already loaded, keep the current collision data; otherwise free it and reload. This makes level restarts (same map) cheap.
	// [RU] Проверка переиспользования: если та же карта с тем же временем изменения файла уже загружена, оставляем текущие данные столкновений; иначе освобождаем их и грузим заново. Это ускоряет перезапуск уровня (та же карта).
	// check whether we can keep the current collision map based on the mapName and mapFileTime
	if ( loaded ) {
		if ( mapName.Icmp( mapFile->GetName() ) == 0 ) {
			if ( mapFile->GetFileTime() == mapFileTime ) {
				common->DPrintf( "Using loaded version\n" );
				return;
			}
			common->DPrintf( "Reloading modified map\n" );
		}
		FreeMap();
	}

	// [EN] Reset all manager fields (Clear does not free memory, so FreeMap was called above when needed), then allocate the models array. maxModels+1 entries: index MAX_SUBMODELS is the special trace-model slot (TRACE_MODEL_HANDLE).
	// [RU] Сбрасываем все поля менеджера (Clear не освобождает память, поэтому FreeMap при необходимости уже вызван выше), затем выделяем массив models. Элементов maxModels+1: индекс MAX_SUBMODELS — специальный слот модели трассировки (TRACE_MODEL_HANDLE).
	// clear the collision map
	Clear();

	// models
	maxModels = MAX_SUBMODELS;
	numModels = 0;
	models = (cm_model_t **) Mem_ClearedAlloc( (maxModels+1) * sizeof(cm_model_t *) );

	// setup hash to speed up finding shared vertices and edges
	SetupHash();

	// setup trace model structure
	SetupTrmModelStructure();

	// build collision models
	BuildModels( mapFile );

	// [EN] Remember the map name and file time so a later LoadMap with the same map can skip reloading; loaded = true marks the collision map as valid.
	// [RU] Запоминаем имя карты и время изменения файла, чтобы следующий LoadMap той же карты мог пропустить перезагрузку; loaded = true отмечает коллизионную карту как готовую.
	// save name and time stamp
	mapName = mapFile->GetName();
	mapFileTime = mapFile->GetFileTime();
	loaded = true;

	// shutdown the hash
	ShutdownHash();
}

/*
===================
idCollisionModelManagerLocal::GetModelName
===================
*/
/*
====================
[EN] GetModelName: returns the name string of the model with the given handle. If the handle is out of range (negative, > MAX_SUBMODELS, >= numModels) or models[model] is NULL, prints an error message and returns an empty string "". Original quirks: the error message says "GetModelBounds" (copy-paste from GetModelBounds); the header comment in CollisionModel_local.h says NULL is returned for an invalid handle, but the implementation returns "".
     @param model [EN] model handle (index in models[]).
                  [RU] дескриптор модели (индекс в models[]).
     @return [EN] pointer to the model's name string (owned by the model), or "" for an invalid handle.
             [RU] указатель на строку имени модели (принадлежит модели) или "" при недопустимом дескрипторе.
[RU] GetModelName: возвращает строку имени модели с данным дескриптором. Если дескриптор вне диапазона (отрицательный, > MAX_SUBMODELS, >= numModels) или models[model] == NULL, печатается сообщение об ошибке и возвращается пустая строка "". Особенности оригинала: в сообщении об ошибке написано "GetModelBounds" (копипаста из GetModelBounds); комментарий в заголовке CollisionModel_local.h обещает NULL при недопустимом дескрипторе, но реализация возвращает "".
====================
*/
const char *idCollisionModelManagerLocal::GetModelName( cmHandle_t model ) const {
	// [EN] Unified handle validation: range plus non-NULL slot. Note that the error text mentions GetModelBounds (original copy-paste bug kept as is).
	// [RU] Единая проверка дескриптора: диапазон плюс непустой слот. Обратите внимание: текст ошибки упоминает GetModelBounds (исходная опечатка копипасты, оставлена как есть).
	if ( model < 0 || model > MAX_SUBMODELS || model >= numModels || !models[model] ) {
		common->Printf( "idCollisionModelManagerLocal::GetModelBounds: invalid model handle\n" );
		return "";
	}
	return models[model]->name.c_str();
}

/*
===================
idCollisionModelManagerLocal::GetModelBounds
===================
*/
/*
====================
[EN] GetModelBounds: copies the model's overall bounding box (computed in FinishModel from all polygons/brushes) into the output parameter. Invalid handles print an error and return false without touching bounds.
     @param model [EN] model handle.
                  [RU] дескриптор модели.
     @param bounds [EN] output: model bounding box in model space (world units).
                   [RU] выход: габаритная коробка модели в пространстве модели (мировые юниты).
     @return [EN] true on success, false for an invalid handle.
             [RU] true при успехе, false при недопустимом дескрипторе.
[RU] GetModelBounds: копирует общие габариты модели (вычислены в FinishModel по всем полигонам/брашам) в выходной параметр. При недопустимом дескрипторе печатает ошибку и возвращает false, не трогая bounds.
====================
*/
bool idCollisionModelManagerLocal::GetModelBounds( cmHandle_t model, idBounds &bounds ) const {

	if ( model < 0 || model > MAX_SUBMODELS || model >= numModels || !models[model] ) {
		common->Printf( "idCollisionModelManagerLocal::GetModelBounds: invalid model handle\n" );
		return false;
	}

	bounds = models[model]->bounds;
	return true;
}

/*
===================
idCollisionModelManagerLocal::GetModelContents
===================
*/
/*
====================
[EN] GetModelContents: returns the bitwise OR of all contents flags of the model's polygons and brushes (computed by CM_GetNodeContents in FinishModel) through the output parameter. Invalid handles print an error and return false.
     @param model [EN] model handle.
                  [RU] дескриптор модели.
     @param contents [EN] output: contents bit mask (CONTENTS_SOLID, CONTENTS_WATER, ... combined).
                     [RU] выход: битовая маска содержимого (объединённые CONTENTS_SOLID, CONTENTS_WATER, ...).
     @return [EN] true on success, false for an invalid handle.
             [RU] true при успехе, false при недопустимом дескрипторе.
[RU] GetModelContents: возвращает через выходной параметр побитовое ИЛИ всех флагов содержимого полигонов и брашей модели (вычислено CM_GetNodeContents в FinishModel). При недопустимом дескрипторе печатает ошибку и возвращает false.
====================
*/
bool idCollisionModelManagerLocal::GetModelContents( cmHandle_t model, int &contents ) const {
	if ( model < 0 || model > MAX_SUBMODELS || model >= numModels || !models[model] ) {
		common->Printf( "idCollisionModelManagerLocal::GetModelContents: invalid model handle\n" );
		return false;
	}

	contents = models[model]->contents;

	return true;
}

/*
===================
idCollisionModelManagerLocal::GetModelVertex
===================
*/
/*
====================
[EN] GetModelVertex: outputs the position of vertex number vertexNum of the model (model->vertices[vertexNum].p). Checks both the model handle and 0 <= vertexNum < numVertices; on any problem it prints an error and returns false.
     @param model [EN] model handle.
                  [RU] дескриптор модели.
     @param vertexNum [EN] vertex index (0-based, as used by edges).
                      [RU] индекс вершины (с нуля, как в рёбрах).
     @param vertex [EN] output: vertex position in model space.
                   [RU] выход: позиция вершины в пространстве модели.
     @return [EN] true on success, false on invalid handle or vertex number.
             [RU] true при успехе, false при недопустимом дескрипторе или номере вершины.
[RU] GetModelVertex: выводит позицию вершины с номером vertexNum модели (model->vertices[vertexNum].p). Проверяет и дескриптор модели, и 0 <= vertexNum < numVertices; при любой проблеме печатает ошибку и возвращает false.
====================
*/
bool idCollisionModelManagerLocal::GetModelVertex( cmHandle_t model, int vertexNum, idVec3 &vertex ) const {
	if ( model < 0 || model > MAX_SUBMODELS || model >= numModels || !models[model] ) {
		common->Printf( "idCollisionModelManagerLocal::GetModelVertex: invalid model handle\n" );
		return false;
	}

	if ( vertexNum < 0 || vertexNum >= models[model]->numVertices ) {
		common->Printf( "idCollisionModelManagerLocal::GetModelVertex: invalid vertex number\n" );
		return false;
	}

	vertex = models[model]->vertices[vertexNum].p;

	return true;
}

/*
===================
idCollisionModelManagerLocal::GetModelEdge
===================
*/
/*
====================
[EN] GetModelEdge: outputs the two endpoint positions of an edge. The incoming edgeNum may be negative (meaning reversed traversal in polygon edge lists); its absolute value is used. Endpoint start = vertices[edge.vertexNum[0]].p, end = vertices[edge.vertexNum[1]].p (edge orientation as stored). Invalid handle or abs(edgeNum) >= numEdges prints an error and returns false. Original quirk: edge index 0 is the dummy "no edge" slot, abs(edgeNum) == 0 passes the range check and returns vertex 0 for both endpoints instead of being rejected.
     @param model [EN] model handle.
                  [RU] дескриптор модели.
     @param edgeNum [EN] signed or unsigned edge index (absolute value is used).
                    [RU] знаковый или беззнаковый индекс ребра (используется модуль).
     @param start [EN] output: start vertex position of the edge.
                  [RU] выход: позиция начальной вершины ребра.
     @param end [EN] output: end vertex position of the edge.
                [RU] выход: позиция конечной вершины ребра.
     @return [EN] true on success, false on invalid handle/edge number.
             [RU] true при успехе, false при недопустимом дескрипторе/номере ребра.
[RU] GetModelEdge: выводит позиции двух концов ребра. Входной edgeNum может быть отрицательным (обратный обход в списках рёбер полигонов); используется его модуль. Начало = vertices[edge.vertexNum[0]].p, конец = vertices[edge.vertexNum[1]].p (ориентация ребра как в записи). При недопустимом дескрипторе или abs(edgeNum) >= numEdges печатается ошибка и возвращается false. Особенность оригинала: индекс 0 — фиктивный слот «нет ребра», abs(edgeNum) == 0 проходит проверку диапазона и возвращает вершину 0 для обоих концов вместо отказа.
====================
*/
bool idCollisionModelManagerLocal::GetModelEdge( cmHandle_t model, int edgeNum, idVec3 &start, idVec3 &end ) const {
	if ( model < 0 || model > MAX_SUBMODELS || model >= numModels || !models[model] ) {
		common->Printf( "idCollisionModelManagerLocal::GetModelEdge: invalid model handle\n" );
		return false;
	}

	edgeNum = abs( edgeNum );
	if ( edgeNum >= models[model]->numEdges ) {
		common->Printf( "idCollisionModelManagerLocal::GetModelEdge: invalid edge number\n" );
		return false;
	}

	start = models[model]->vertices[models[model]->edges[edgeNum].vertexNum[0]].p;
	end = models[model]->vertices[models[model]->edges[edgeNum].vertexNum[1]].p;

	return true;
}

/*
===================
idCollisionModelManagerLocal::GetModelPolygon
===================
*/
/*
====================
[EN] GetModelPolygon: fills the output winding with the vertices of a collision polygon. IMPORTANT original quirk: the parameter named polygonNum is not an index! The implementation reinterprets its address as a cm_polygon_t** and dereferences it: poly = *reinterpret_cast<cm_polygon_t **>(&polygonNum), so callers pass the raw pointer value of a cm_polygon_t packed into a 32-bit int (legacy public API; see CollisionModel.h). There is no validation of that pointer. For every edge of the polygon the winding gets the edge's START vertex: vertexNum[INTSIGNBITSET(edgeNum)] (index 0 for positive edge, 1 for negative); adding them in edge order reconstructs the polygon contour. Only the model handle is validated; on invalid handle prints an error and returns false.
     @param model [EN] model handle (validated).
                  [RU] дескриптор модели (проверяется).
     @param polygonNum [EN] bit pattern of a cm_polygon_t pointer stored in an int (not an index!).
                       [RU] битовое представление указателя cm_polygon_t в int (не индекс!).
     @param winding [EN] output: winding built from the polygon's vertices (cleared first).
                    [RU] выход: контур, построенный по вершинам полигона (сначала очищается).
     @return [EN] true (always true for a valid model handle).
             [RU] true (всегда true при допустимом дескрипторе модели).
[RU] GetModelPolygon: заполняет выходной контур вершинами коллизионного полигона. ВАЖНАЯ особенность оригинала: параметр polygonNum — не индекс! Реализация интерпретирует адрес его переменной как cm_polygon_t** и разыменовывает: poly = *reinterpret_cast<cm_polygon_t **>(&polygonNum), поэтому вызывающие передают сюда битовое значение указателя cm_polygon_t, упакованное в 32-битный int (устаревший публичный API; см. CollisionModel.h). Указатель никак не проверяется. Для каждого ребра полигона в контур добавляется НАЧАЛЬНАЯ вершина ребра: vertexNum[INTSIGNBITSET(edgeNum)] (индекс 0 для положительного ребра, 1 для отрицательного); сложение в порядке рёбер восстанавливает контур полигона. Проверяется только дескриптор модели; при недопустимом дескрипторе печатается ошибка и возвращается false.
====================
*/
// [EN] i: polygon edge loop counter; edgeNum: signed edge index read from poly->edges[i]; poly: polygon pointer recovered from the polygonNum argument bits.
// [RU] i: счётчик рёбер полигона; edgeNum: знаковый индекс ребра из poly->edges[i]; poly: указатель на полигон, восстановленный из битов аргумента polygonNum.
bool idCollisionModelManagerLocal::GetModelPolygon( cmHandle_t model, int polygonNum, idFixedWinding &winding ) const {
	int i, edgeNum;
	cm_polygon_t *poly;

	if ( model < 0 || model > MAX_SUBMODELS || model >= numModels || !models[model] ) {
		common->Printf( "idCollisionModelManagerLocal::GetModelPolygon: invalid model handle\n" );
		return false;
	}

	// [EN] Original quirk: polygonNum carries the bit pattern of a cm_polygon_t pointer (reinterpretation of the parameter's address), not a polygon index; no validity check is done.
	// [RU] Особенность оригинала: polygonNum несёт битовый узор указателя cm_polygon_t (переинтерпретация адреса параметра), а не индекс полигона; корректность не проверяется.
	poly = *reinterpret_cast<cm_polygon_t **>(&polygonNum);
	winding.Clear();
	// [EN] Each directed edge contributes its start vertex (INTSIGNBITSET(edgeNum) selects vertexNum[1] for negative edges, vertexNum[0] for positive ones).
	// [RU] Каждое направленное ребро даёт свою начальную вершину (INTSIGNBITSET(edgeNum) выбирает vertexNum[1] для отрицательных рёбер и vertexNum[0] для положительных).
	for ( i = 0; i < poly->numEdges; i++ ) {
		edgeNum = poly->edges[i];
		winding += models[model]->vertices[ models[model]->edges[abs(edgeNum)].vertexNum[INTSIGNBITSET(edgeNum)] ].p;
	}

	return true;
}

/*
==================
idCollisionModelManagerLocal::LoadModel
==================
*/
/*
====================
[EN] LoadModel: returns a handle for the collision model "modelName", loading it if necessary. 1) If a model with that name is already loaded (FindModel) its handle is returned. 2) If all MAX_SUBMODELS slots are used common->Error("no free slots") and 0 is returned. 3) Try LoadCollisionModelFile(modelName, 0) (a .cm cache for this model): if it loaded something, FindModel is called again; a found handle is returned, otherwise a warning says the .cm contains a different model. 4) If "precache" is true, stop here and return 0 - precaching only pulls .cm files and must not spend memory/time converting render models. 5) Otherwise try LoadRenderModel(modelName) (ASE/LWO/MA); if it produced a model, store it in models[numModels], increment numModels and return the new index; else return 0. Original quirk: handle 0 is both a valid index (the first model, usually the world) and the failure return value, so callers cannot distinguish "model at slot 0" from "failed" by the return value alone.
     @param modelName [EN] name/path of the collision model to load (e.g. an ASE/LWO/MA path or .cm name).
                      [RU] имя/путь загружаемой коллизионной модели (например, путь ASE/LWO/MA или имя .cm).
     @param precache [EN] if true only .cm files are loaded; render-model conversion is skipped and 0 returned on cache miss.
                     [RU] если true, загружаются только .cm-файлы; конвертация render-моделей пропускается и при промахе кэша возвращается 0.
     @return [EN] model handle (>= 0), or 0 when loading failed / was skipped.
             [RU] дескриптор модели (>= 0) или 0 при ошибке/пропуске загрузки.
[RU] LoadModel: возвращает дескриптор коллизионной модели "modelName", при необходимости загружая её. 1) Если модель с таким именем уже загружена (FindModel), её дескриптор возвращается. 2) Если заняты все MAX_SUBMODELS слотов, common->Error("no free slots") и возвращается 0. 3) Пробуем LoadCollisionModelFile(modelName, 0) (.cm-кэш этой модели): если что-то загрузилось, снова вызывается FindModel; найденный дескриптор возвращается, иначе предупреждение, что .cm содержит другую модель. 4) Если "precache" истинно, на этом остановка и возврат 0 — предзагрузка тянет только .cm и не должна тратить память/время на конвертацию render-моделей. 5) Иначе пробуем LoadRenderModel(modelName) (ASE/LWO/MA); если модель создана, она сохраняется в models[numModels], numModels увеличивается и возвращается новый индекс; иначе 0. Особенность оригинала: дескриптор 0 — одновременно допустимый индекс (первая модель, обычно мир) и код ошибки, поэтому вызывающие не могут отличить «модель в слоте 0» от «ошибка» только по возвращаемому значению.
====================
*/
// [EN] handle: result of FindModel / newly assigned model index.
// [RU] handle: результат FindModel / индекс только что добавленной модели.
cmHandle_t idCollisionModelManagerLocal::LoadModel( const char *modelName, const bool precache ) {
	int handle;

	handle = FindModel( modelName );
	if ( handle >= 0 ) {
		return handle;
	}

	if ( numModels >= MAX_SUBMODELS ) {
		common->Error( "idCollisionModelManagerLocal::LoadModel: no free slots\n" );
		return 0;
	}

	// [EN] First try the binary/text .cm cache created by earlier builds (WriteCollisionModelsToFile); only then fall back to converting the render model.
	// [RU] Сначала пробуем .cm-кэш, созданный предыдущими сборками (WriteCollisionModelsToFile); только потом переходим к конвертации render-модели.
	// try to load a .cm file
	if ( LoadCollisionModelFile( modelName, 0 ) ) {
		handle = FindModel( modelName );
		if ( handle >= 0 ) {
			return handle;
		} else {
			common->Warning( "idCollisionModelManagerLocal::LoadModel: collision file for '%s' contains different model", modelName );
		}
	}

	// [EN] Precache mode: a missing .cm is not an error and render-model conversion is intentionally skipped to save memory; caller gets 0.
	// [RU] Режим предзагрузки: отсутствие .cm не ошибка, и конвертация render-модели намеренно пропускается для экономии памяти; вызывающий получает 0.
	// if only precaching .cm files do not waste memory converting render models
	if ( precache ) {
		return 0;
	}

	// [EN] Fallback: convert an ASE/LWO/MA render model into a collision model and append it to the models array (index numModels before the increment).
	// [RU] Запасной путь: конвертируем render-модель ASE/LWO/MA в коллизионную и добавляем в массив models (индекс numModels до увеличения).
	// try to load a .ASE or .LWO model and convert it to a collision model
	models[numModels] = LoadRenderModel( modelName );
	if ( models[numModels] != NULL ) {
		numModels++;
		return ( numModels - 1 );
	}

	return 0;
}

// [EN] Original header translation: TrmFromModel_r - recursive/iterative worker that copies polygons from a collision model's BSP tree into a trace model.
// [RU] Перевод заголовка: TrmFromModel_r — рекурсивно-итеративный обработчик, копирующий полигоны из BSP-дерева коллизионной модели в модель трассировки.
/*
==================
idCollisionModelManagerLocal::TrmFromModel_r
==================
*/
/*
====================
[EN] TrmFromModel_r: walks the BSP tree below node (iterative for children[0], recursive for children[1]) and copies every polygon not yet seen in this checkCount pass (checkcount == checkCount is skipped) into the trace model trm: bounds, normal = plane.Normal(), dist = plane.Dist(), numEdges and each signed edge index. After copying it increments trm.numPolys. If trm.numPolys is already MAX_TRACEMODEL_POLYS (16) it returns false (the model has too many polygons to be represented by a trace model). Original quirk: p->numEdges is copied into trm.polys[].edges[MAX_TRACEMODEL_POLYEDGES] (16) without checking that the polygon has at most 16 edges (CreatePolygon allows up to 64), so a polygon with more edges could overflow the array.
     @param trm [EN] output trace model being filled (numPolys starts at 0, checkCount already incremented).
                [RU] выходная модель трассировки (numPolys начинается с 0, checkCount уже увеличен).
     @param node [EN] current BSP node (start at model->node).
                [RU] текущий узел BSP (начинать с model->node).
     @return [EN] true if all polygons fitted, false if the MAX_TRACEMODEL_POLYS limit was exceeded.
             [RU] true, если все полигоны поместились; false при превышении лимита MAX_TRACEMODEL_POLYS.
[RU] TrmFromModel_r: обходит BSP-дерево ниже node (итеративно для children[0], рекурсивно для children[1]) и копирует каждый ещё не виденный в этом проходе checkCount полигон (checkcount == checkCount пропускается) в модель трассировки trm: габариты, normal = plane.Normal(), dist = plane.Dist(), numEdges и каждый знаковый индекс ребра. После копирования trm.numPolys увеличивается. Если trm.numPolys уже равно MAX_TRACEMODEL_POLYS (16), возвращается false (в модели слишком много полигонов для модели трассировки). Особенность оригинала: p->numEdges копируется в trm.polys[].edges[MAX_TRACEMODEL_POLYEDGES] (16) без проверки, что у полигона не больше 16 рёбер (CreatePolygon допускает до 64), поэтому полигон с большим числом рёбер может переполнить массив.
====================
*/
// [EN] pref: polygon reference iterator; p: current polygon; i: edge loop counter.
// [RU] pref: итератор ссылок на полигоны; p: текущий полигон; i: счётчик рёбер.
bool idCollisionModelManagerLocal::TrmFromModel_r( idTraceModel &trm, cm_node_t *node ) {
	cm_polygonRef_t *pref;
	cm_polygon_t *p;
	int i;

	while ( 1 ) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			p = pref->p;

			if ( p->checkcount == checkCount ) {
				continue;
			}

			p->checkcount = checkCount;

			if ( trm.numPolys >= MAX_TRACEMODEL_POLYS ) {
				return false;
			}
			// copy polygon properties
			trm.polys[ trm.numPolys ].bounds = p->bounds;
			trm.polys[ trm.numPolys ].normal = p->plane.Normal();
			trm.polys[ trm.numPolys ].dist = p->plane.Dist();
			trm.polys[ trm.numPolys ].numEdges = p->numEdges;
			// copy edge index
			for ( i = 0; i < p->numEdges; i++ ) {
				trm.polys[ trm.numPolys ].edges[ i ] = p->edges[ i ];
			}
			trm.numPolys++;
		}
		if ( node->planeType == -1 ) {
			break;
		}
		if ( !TrmFromModel_r( trm, node->children[1] ) ) {
			return false;
		}
		node = node->children[0];
	}
	return true;
}

/*
==================
idCollisionModelManagerLocal::TrmFromModel

  NOTE: polygon merging can merge colinear edges and as such might cause dangling edges.
==================
*/
/*
====================
[EN] TrmFromModel(model, trm): converts a collision model into an idTraceModel (a simple convex/custom shape used by physics and character movement). Size checks first: model->numVertices <= MAX_TRACEMODEL_VERTS (32) and model->numEdges <= MAX_TRACEMODEL_EDGES+1 (33, plus one because the collision model has the first unused dummy edge). On failure prints the reason + PrintModelInfo and returns false. Initialises trm: type TRM_CUSTOM, numVerts 0, numEdges 1 (dummy edge 0), numPolys 0, bounds cleared. Copies polygons with checkCount++ and TrmFromModel_r; if that fails prints "too many polygons" + model info and returns false. Copies vertices into trm.verts[] and expands trm.bounds; sets numVerts. Copies edges i = 0..model->numEdges-1 into trm.edges[i] (so trace-model edge indices match collision-model edge indices; indices 0 is the dummy) and sets trm.numEdges = model->numEdges - 1. Verifies the hull is closed: every edge 1..numEdges must be used exactly twice by polygon edges (numEdgeUsers[i] == 2); otherwise prints "dangling edges, the model has to be an enclosed hull" + info and returns false. Convexity: assumes isConvex = true and checks every trace-model vertex against every polygon plane (normal*vert - dist > 0.01 => outside/front => not convex). Sets trm.offset = center of bounds, calls trm.GenerateEdgeNormals() and returns true.
     @param model [EN] collision model to convert (built, optimized).
                  [RU] коллизионная модель для преобразования (построенная, оптимизированная).
     @param trm [EN] output trace model receiving the geometry.
                [RU] выходная модель трассировки, принимающая геометрию.
     @return [EN] true on success; false with diagnostics if any limit is exceeded, the hull is open, etc.
             [RU] true при успехе; false с диагностикой при превышении лимита, незамкнутой оболочке и т.п.
[RU] TrmFromModel(model, trm): преобразует коллизионную модель в idTraceModel (простую выпуклую/пользовательскую форму для физики и движения персонажей). Сначала проверки размера: model->numVertices <= MAX_TRACEMODEL_VERTS (32) и model->numEdges <= MAX_TRACEMODEL_EDGES+1 (33, плюс один, так как в коллизионной модели есть первый фиктивный ребро). При неудаче печатается причина + PrintModelInfo и возвращается false. Инициализация trm: type = TRM_CUSTOM, numVerts 0, numEdges 1 (фиктивное ребро 0), numPolys 0, bounds очищаются. Копируются полигоны (checkCount++ и TrmFromModel_r); при неудаче печатается "too many polygons" + информация о модели и возвращается false. Копируются вершины в trm.verts[] и расширяются trm.bounds; задаётся numVerts. Копируются рёбра i = 0..model->numEdges-1 в trm.edges[i] (так индексы рёбер модели трассировки совпадают с индексами коллизионной модели; индекс 0 — фиктивный) и задаётся trm.numEdges = model->numEdges - 1. Проверяется замкнутость оболочки: каждое ребро 1..numEdges должно использоваться рёбрами полигонов ровно дважды (numEdgeUsers[i] == 2); иначе печатается "dangling edges, the model has to be an enclosed hull" + информация и возвращается false. Выпуклость: предполагается isConvex = true, затем каждая вершина модели трассировки проверяется против каждой плоскости полигона (normal*vert - dist > 0.01 => вершина спереди => не выпуклая). Задаётся trm.offset = центр габаритов, вызывается trm.GenerateEdgeNormals(), возвращается true.
====================
*/
// [EN] i, j: loop counters (vertices, edges, polygons); numEdgeUsers[MAX_TRACEMODEL_EDGES+1]: per-edge user count collected from polygon edge lists to check the closed-hull condition.
// [RU] i, j: счётчики циклов (вершины, рёбра, полигоны); numEdgeUsers[MAX_TRACEMODEL_EDGES+1]: число использований каждого ребра по спискам полигонов для проверки замкнутости оболочки.
bool idCollisionModelManagerLocal::TrmFromModel( const cm_model_t *model, idTraceModel &trm ) {
	int i, j, numEdgeUsers[MAX_TRACEMODEL_EDGES+1];

	// if the model has too many vertices to fit in a trace model
	if ( model->numVertices > MAX_TRACEMODEL_VERTS ) {
		common->Printf( "idCollisionModelManagerLocal::TrmFromModel: model %s has too many vertices.\n", model->name.c_str() );
		PrintModelInfo( model );
		return false;
	}

	// [EN] Plus one: the collision model's edge array includes dummy edge 0, so a trace model whose maximum edge number is MAX_TRACEMODEL_EDGES has MAX_TRACEMODEL_EDGES+1 collision edges.
	// [RU] Плюс один: массив рёбер коллизионной модели включает фиктивное ребро 0, поэтому модель трассировки с максимальным номером ребра MAX_TRACEMODEL_EDGES имеет MAX_TRACEMODEL_EDGES+1 коллизионных рёбер.
	// plus one because the collision model accounts for the first unused edge
	if ( model->numEdges > MAX_TRACEMODEL_EDGES+1 ) {
		common->Printf( "idCollisionModelManagerLocal::TrmFromModel: model %s has too many edges.\n", model->name.c_str() );
		PrintModelInfo( model );
		return false;
	}

	// [EN] Initial trace-model state: custom hull, no vertices/polygons yet, one dummy edge at index 0, cleared bounds.
	// [RU] Начальное состояние модели трассировки: пользовательская оболочка, вершин/полигонов ещё нет, одно фиктивное ребро с индексом 0, габариты очищены.
	trm.type = TRM_CUSTOM;
	trm.numVerts = 0;
	trm.numEdges = 1;
	trm.numPolys = 0;
	trm.bounds.Clear();

	// [EN] Copy polygons first (checkCount++ gives them a fresh pass number); on failure TrmFromModel_r already stopped at MAX_TRACEMODEL_POLYS and reports too many polygons.
	// [RU] Сначала копируем полигоны (checkCount++ даёт им новый номер прохода); при неудаче TrmFromModel_r остановилась на MAX_TRACEMODEL_POLYS и сообщает о слишком большом числе полигонов.
	// copy polygons
	checkCount++;
	if ( !TrmFromModel_r( trm, model->node ) ) {
		common->Printf( "idCollisionModelManagerLocal::TrmFromModel: model %s has too many polygons.\n", model->name.c_str() );
		PrintModelInfo( model );
		return false;
	}

	// [EN] Copy vertices and accumulate bounds; vertex indices of edges/polygons are reused unchanged.
	// [RU] Копируем вершины и накапливаем габариты; индексы вершин в рёбрах/полигонах переиспользуются без изменений.
	// copy vertices
	for ( i = 0; i < model->numVertices; i++ ) {
		trm.verts[ i ] = model->vertices[ i ].p;
		trm.bounds.AddPoint( trm.verts[ i ] );
	}
	trm.numVerts = model->numVertices;

	// [EN] Edges are copied 1:1 including index 0 (dummy), so trace-model edge index i refers to the same edge as collision-model edge i; then numEdges excludes the dummy.
	// [RU] Рёбра копируются один к одному, включая индекс 0 (фиктивный), чтобы индекс ребра i в модели трассировки указывал на то же ребро, что и в коллизионной модели; затем numEdges не учитывает фиктивное ребро.
	// copy edges
	for ( i = 0; i < model->numEdges; i++ ) {
		trm.edges[ i ].v[0] = model->edges[ i ].vertexNum[0];
		trm.edges[ i ].v[1] = model->edges[ i ].vertexNum[1];
	}
	// minus one because the collision model accounts for the first unused edge
	trm.numEdges = model->numEdges - 1;

	// [EN] Closed-hull check: every real edge must be referenced by exactly two polygon edges; a different count means a dangling/open edge and the model cannot be used as a colliding trace-model hull.
	// [RU] Проверка замкнутости: каждое реальное ребро должно упоминаться ровно двумя рёбрами полигонов; другое число означает висячее/открытое ребро, и модель нельзя использовать как сталкивающуюся оболочку модели трассировки.
	// each edge should be used exactly twice
	memset( numEdgeUsers, 0, sizeof(numEdgeUsers) );
	for ( i = 0; i < trm.numPolys; i++ ) {
		for ( j = 0; j < trm.polys[i].numEdges; j++ ) {
			numEdgeUsers[ abs( trm.polys[i].edges[j] ) ]++;
		}
	}
	for ( i = 1; i <= trm.numEdges; i++ ) {
		if ( numEdgeUsers[i] != 2 ) {
			common->Printf( "idCollisionModelManagerLocal::TrmFromModel: model %s has dangling edges, the model has to be an enclosed hull.\n", model->name.c_str() );
			PrintModelInfo( model );
			return false;
		}
	}

	// [EN] Convexity check: a convex trace model has no vertex strictly in front of any of its polygon planes (tolerance 0.01 world units); on the first violation isConvex becomes false and the loops stop early.
	// [RU] Проверка выпуклости: у выпуклой модели трассировки нет вершин строго спереди какой-либо её плоскости полигона (допуск 0.01 мирового юнита); при первом нарушении isConvex становится false и циклы прерываются.
	// assume convex
	trm.isConvex = true;
	// check if really convex
	for ( i = 0; i < trm.numPolys; i++ ) {
		// to be convex no vertices should be in front of any polygon plane
		for ( j = 0; j < trm.numVerts; j++ ) {
			if ( trm.polys[ i ].normal * trm.verts[ j ] - trm.polys[ i ].dist > 0.01f ) {
				trm.isConvex = false;
				break;
			}
		}
		if ( j < trm.numVerts ) {
			break;
		}
	}

	// [EN] offset is the trace model's local origin: the center of its bounding box. GenerateEdgeNormals precomputes the edge normals used by trace-model vs trace-model collision code.
	// [RU] offset — локальное начало модели трассировки: центр её габаритной коробки. GenerateEdgeNormals заранее вычисляет нормали рёбер, используемые при столкновениях «модель трассировки с моделью трассировки».
	// offset to center of model
	trm.offset = trm.bounds.GetCenter();

	trm.GenerateEdgeNormals();

	return true;
}

// [EN] Original header translation: TrmFromModel(modelName, trm) - convenience wrapper that loads a collision model by name and converts it to a trace model.
// [RU] Перевод заголовка: TrmFromModel(modelName, trm) — удобная обёртка, загружающая коллизионную модель по имени и преобразующая её в модель трассировки.
/*
==================
idCollisionModelManagerLocal::TrmFromModel
==================
*/
/*
====================
[EN] TrmFromModel(modelName, trm): loads the named collision model (LoadModel(modelName, false), so .cm cache or ASE/LWO/MA conversion may run) and converts it to a trace model using TrmFromModel(models[handle], trm). If LoadModel returns 0 the model is reported as "not found" and false is returned. Original quirk: 0 is also the valid handle of the first loaded model (usually the world model), so if the requested model occupies slot 0 this wrapper wrongly treats it as not found (in normal game flow slot 0 is the world/aggregate and named submodels have non-zero handles).
     @param modelName [EN] name of the collision model to load/convert.
                      [RU] имя коллизионной модели для загрузки/преобразования.
     @param trm [EN] output trace model.
                [RU] выходная модель трассировки.
     @return [EN] true on success (model found and converted); false if not found or conversion failed.
             [RU] true при успехе (модель найдена и преобразована); false, если модель не найдена или преобразование не удалось.
[RU] TrmFromModel(modelName, trm): загружает указанную по имени коллизионную модель (LoadModel(modelName, false), так что может сработать .cm-кэш или конвертация ASE/LWO/MA) и преобразует её в модель трассировки через TrmFromModel(models[handle], trm). Если LoadModel вернул 0, модель считается «не найдена» и возвращается false. Особенность оригинала: 0 — одновременно допустимый дескриптор первой загруженной модели (обычно мир), поэтому если нужная модель занимает слот 0, обёртка ошибочно сочтёт её ненайденной (в обычном потоке игры слот 0 — мир/агрегат, а именные подмодели имеют ненулевые дескрипторы).
====================
*/
// [EN] handle: index returned by LoadModel.
// [RU] handle: индекс, возвращённый LoadModel.
bool idCollisionModelManagerLocal::TrmFromModel( const char *modelName, idTraceModel &trm ) {
	cmHandle_t handle;

	handle = LoadModel( modelName, false );
	if ( !handle ) {
		common->Printf( "idCollisionModelManagerLocal::TrmFromModel: model %s not found.\n", modelName );
		return false;
	}

	return TrmFromModel( models[ handle ], trm );
}
