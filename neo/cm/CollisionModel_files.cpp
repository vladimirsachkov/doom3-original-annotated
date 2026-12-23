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

	[EN] File overview: reading and writing of `.cm` collision model files
	     (collisionModel text files produced by the map compiler dmap and
	     loaded with the map). The file has a small text header: id "CM",
	     version "1.00" and the CRC of the map file it was built from, followed
	     by one block "collisionModel \"name\" { ... }" per model (the map
	     world plus one model per inline submodel). Each block stores vertices,
	     edges, BSP nodes, polygons and brushes in a compact text format that
	     idLexer can parse. Writing uses WriteFloatString with the same layout
	     that the parser expects. Original description: "Trace model vs.
	     polygonal model collision detection".

	[RU] Обзор файла: чтение и запись файлов коллизионных моделей `.cm`
	     (текстовые файлы collisionModel, которые создаёт компилятор карт dmap
	     и которые загружаются вместе с картой). Файл имеет небольшой
	     текстовый заголовок: идентификатор "CM", версию "1.00" и CRC файла
	     карты, из которого он собран, а затем по одному блоку
	     "collisionModel \"имя\" { ... }" на модель (мир карты плюс по модели
	     на каждый встроенный сабмодель). Каждый блок хранит вершины, рёбра,
	     узлы BSP-дерева, полигоны и браши в компактном текстовом формате,
	     который умеет разбирать idLexer. Запись идёт через WriteFloatString в
	     том же формате, который ожидает парсер. Исходное описание: «Trace
	     model vs. polygonal model collision detection» — «Обнаружение
	     столкновений модели трассировки с полигональной моделью».

	[EN] Glossary: BSP node — a tree node that splits space by an axis-aligned
	     plane (planeType 0/1/2 = x/y/z, -1 = leaf); leaf nodes hold lists of
	     polygon and brush references. Polygon = flat face of the model;
	     brush = convex solid made of planes; checkCount — a global counter
	     used as a "visited" stamp so that each polygon/brush is written or
	     counted once even if several tree nodes reference it.

	[RU] Словарик: узел BSP — узел дерева, разделяющий пространство
	     плоскостью, перпендикулярной оси (planeType 0/1/2 = x/y/z, -1 =
	     лист); листья хранят списки ссылок на полигоны и браши. Полигон —
	     плоская грань модели; браш — выпуклое тело из плоскостей; checkCount —
	     глобальный счётчик-«штамп»: с его помощью каждый полигон/браш
	     записывается или считается один раз, даже если на него ссылаются
	     несколько узлов дерева.

===============================================================================
*/
#include "../idlib/precompiled.h"
#pragma hdrstop

#include "CollisionModel_local.h"

// [EN] CM_FILE_EXT: file extension of collision model files ("cm").
// [RU] CM_FILE_EXT: расширение файлов коллизионных моделей ("cm").
#define CM_FILE_EXT			"cm"
// [EN] CM_FILEID: magic identifier written at the start of every .cm file.
// [RU] CM_FILEID: магический идентификатор в начале каждого .cm-файла.
#define CM_FILEID			"CM"
// [EN] CM_FILEVERSION: version string of the .cm format; the loader rejects files with a different version.
// [RU] CM_FILEVERSION: строка версии формата .cm; загрузчик отклоняет файлы с другой версией.
#define CM_FILEVERSION		"1.00"


/*
===============================================================================

Writing of collision model file

===============================================================================
*/

// [EN] Forward declarations of tree helpers implemented in CollisionModel_load.cpp:
// [RU] Предварительные объявления помощников для дерева, реализованных в CollisionModel_load.cpp:
// [EN] CM_GetNodeBounds(bounds, node) — computes the bounds of the model geometry covered by a BSP node/subtree.
// [RU] CM_GetNodeBounds(bounds, node) — вычисляет габариты геометрии модели под узлом/поддеревом BSP.
// [EN] CM_GetNodeContents(node) — returns the combined contents flags of a node/subtree.
// [RU] CM_GetNodeContents(node) — возвращает объединённые флаги содержимого узла/поддерева.
void CM_GetNodeBounds( idBounds *bounds, cm_node_t *node );
int CM_GetNodeContents( cm_node_t *node );


/*
===============================================================================

	[RU] Запись файла коллизионной модели (Writing of collision model file)

===============================================================================
*/
/*
================
idCollisionModelManagerLocal::WriteNodes
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::WriteNodes: recursively writes the BSP tree nodes in text form. Each node is written as "( planeType planeDist )" and indented with a tab. A node with planeType != -1 is an internal node and is followed by its two children (child[0] first, then child[1]); planeType == -1 marks a leaf and ends the recursion. The parser ParseNodes() reads the same layout.
[RU] idCollisionModelManagerLocal::WriteNodes: рекурсивно записывает узлы BSP-дерева в текстовом виде. Каждый узел пишется как "( planeType planeDist )" с отступом-табуляцией. Узел с planeType != -1 — внутренний, после него идут два потомка (сначала child[0], затем child[1]); planeType == -1 обозначает лист и завершает рекурсию. Парсер ParseNodes() читает тот же формат.
@param fp   [EN] Text file opened for writing.
            [RU] Текстовый файл, открытый на запись.
@param node [EN] Root of the node subtree to write.
            [RU] Корень записываемого поддерева узлов.
===================
*/
void idCollisionModelManagerLocal::WriteNodes( idFile *fp, cm_node_t *node ) {
	fp->WriteFloatString( "\t( %d %f )\n", node->planeType, node->planeDist );
	if ( node->planeType != -1 ) {
		WriteNodes( fp, node->children[0] );
		WriteNodes( fp, node->children[1] );
	}
}

/*
================
idCollisionModelManagerLocal::CountPolygonMemory
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::CountPolygonMemory: returns how many bytes the polygons referenced from this node subtree occupy in memory (header cm_polygon_t plus the variable-length edge array). The same polygon may be linked from several nodes, so p->checkcount is compared with the global checkCount to count each polygon only once. The method is const, yet it updates polygons' checkcount fields through pointers — original behavior.
[RU] idCollisionModelManagerLocal::CountPolygonMemory: возвращает, сколько байт занимают в памяти полигоны, на которые ссылается это поддерево узлов (заголовок cm_polygon_t плюс массив рёбер переменной длины). Один и тот же полигон может быть привязан к нескольким узлам, поэтому p->checkcount сравнивается с глобальным checkCount, чтобы посчитать каждый полигон один раз. Метод const, но меняет поле checkcount у полигонов через указатели — так в оригинале.
@param node [EN] Root of the node subtree to inspect.
            [RU] Корень проверяемого поддерева узлов.
@return [EN] Memory size in bytes.
        [RU] Размер памяти в байтах.
===================
*/
int idCollisionModelManagerLocal::CountPolygonMemory( cm_node_t *node ) const {
	// [EN] Iterator over the linked list of polygon references stored in the node.
	// [RU] Итератор по связному списку ссылок на полигоны в узле.
	cm_polygonRef_t *pref;
	// [EN] The polygon currently being counted.
	// [RU] Полигон, который сейчас считается.
	cm_polygon_t *p;
	// [EN] Accumulated memory size in bytes.
	// [RU] Накопленный размер памяти в байтах.
	int memory;

	memory = 0;
	for ( pref = node->polygons; pref; pref = pref->next ) {
		p = pref->p;
		// [EN] Already counted during this pass (referenced by another node): skip it.
		// [RU] Уже посчитан в этом проходе (на него ссылается другой узел): пропускаем.
		if ( p->checkcount == checkCount ) {
			continue;
		}
		// [EN] Stamp the polygon with the current pass number so other nodes will skip it.
		// [RU] Помечаем полигон номером текущего прохода, чтобы другие узлы его пропустили.
		p->checkcount = checkCount;

		// [EN] sizeof(cm_polygon_t) already includes edges[0] (an array of one element), so add only the remaining numEdges-1 entries.
		// [RU] sizeof(cm_polygon_t) уже включает edges[0] (массив из одного элемента), поэтому добавляем только оставшиеся numEdges-1 элементов.
		memory += sizeof( cm_polygon_t ) + ( p->numEdges - 1 ) * sizeof( p->edges[0] );
	}
	if ( node->planeType != -1 ) {
		memory += CountPolygonMemory( node->children[0] );
		memory += CountPolygonMemory( node->children[1] );
	}
	return memory;
}

/*
================
idCollisionModelManagerLocal::WritePolygons
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::WritePolygons: recursively writes every polygon referenced by the node subtree, once per polygon (the checkCount stamp skips polygons already written from another node). One polygon is written as: edge count, "( edge... )", plane normal and distance, bounds minimum, bounds maximum and the material name in quotes. The edge signs encode edge direction; the material name is later matched by the loader to recover contents flags.
[RU] idCollisionModelManagerLocal::WritePolygons: рекурсивно записывает каждый полигон, на который ссылается поддерево узлов, по одному разу на полигон (штамп checkCount пропускает полигоны, уже записанные из другого узла). Один полигон пишется так: число рёбер, "( ребро... )", нормаль и расстояние плоскости, минимум габаритов, максимум габаритов и имя материала в кавычках. Знаки рёбер кодируют их направление; по имени материала загрузчик позже восстановит флаги содержимого.
@param fp   [EN] Text file opened for writing.
            [RU] Текстовый файл, открытый на запись.
@param node [EN] Root of the node subtree to write.
            [RU] Корень записываемого поддерева узлов.
===================
*/
void idCollisionModelManagerLocal::WritePolygons( idFile *fp, cm_node_t *node ) {
	// [EN] Iterator over polygon references in the current node; p = current polygon; i = edge counter.
	// [RU] Итератор по ссылкам на полигоны в текущем узле; p — текущий полигон; i — счётчик рёбер.
	cm_polygonRef_t *pref;
	cm_polygon_t *p;
	int i;

	for ( pref = node->polygons; pref; pref = pref->next ) {
		p = pref->p;
		if ( p->checkcount == checkCount ) {
			continue;
		}
		p->checkcount = checkCount;
		fp->WriteFloatString( "\t%d (", p->numEdges );
		for ( i = 0; i < p->numEdges; i++ ) {
			fp->WriteFloatString( " %d", p->edges[i] );
		}
		fp->WriteFloatString( " ) ( %f %f %f ) %f", p->plane.Normal()[0], p->plane.Normal()[1], p->plane.Normal()[2], p->plane.Dist() );
		fp->WriteFloatString( " ( %f %f %f )", p->bounds[0][0], p->bounds[0][1], p->bounds[0][2] );
		fp->WriteFloatString( " ( %f %f %f )", p->bounds[1][0], p->bounds[1][1], p->bounds[1][2] );
		fp->WriteFloatString( " \"%s\"\n", p->material->GetName() );
	}
	if ( node->planeType != -1 ) {
		WritePolygons( fp, node->children[0] );
		WritePolygons( fp, node->children[1] );
	}
}

/*
================
idCollisionModelManagerLocal::CountBrushMemory
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::CountBrushMemory: same idea as CountPolygonMemory, but for brushes: returns the bytes occupied by all brushes referenced from the node subtree (cm_brush_t plus its variable-length plane array), counting each brush once using the checkCount stamp.
[RU] idCollisionModelManagerLocal::CountBrushMemory: та же идея, что и в CountPolygonMemory, но для брашей: возвращает число байт, занятых всеми брашами из поддерева узлов (cm_brush_t плюс массив плоскостей переменной длины), считая каждый браш один раз по штампу checkCount.
@param node [EN] Root of the node subtree to inspect.
            [RU] Корень проверяемого поддерева узлов.
@return [EN] Memory size in bytes.
        [RU] Размер памяти в байтах.
===================
*/
int idCollisionModelManagerLocal::CountBrushMemory( cm_node_t *node ) const {
	// [EN] Iterator over brush references in the node; b = current brush; memory = accumulated bytes.
	// [RU] Итератор по ссылкам на браши в узле; b — текущий браш; memory — накопленные байты.
	cm_brushRef_t *bref;
	cm_brush_t *b;
	int memory;

	memory = 0;
	for ( bref = node->brushes; bref; bref = bref->next ) {
		b = bref->b;
		if ( b->checkcount == checkCount ) {
			continue;
		}
		// [EN] Stamp the brush so that other nodes skip it in this pass.
		// [RU] Помечаем браш, чтобы другие узлы пропустили его в этом проходе.
		b->checkcount = checkCount;

		memory += sizeof( cm_brush_t ) + ( b->numPlanes - 1 ) * sizeof( b->planes[0] );
	}
	if ( node->planeType != -1 ) {
		memory += CountBrushMemory( node->children[0] );
		memory += CountBrushMemory( node->children[1] );
	}
	return memory;
}

/*
================
idCollisionModelManagerLocal::WriteBrushes
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::WriteBrushes: recursively writes every brush referenced by the node subtree, once per brush (via the checkCount stamp). A brush is written as: plane count, "{" with one line per plane (normal x y z and distance), "}", bounds minimum, bounds maximum and the contents flags as a string produced by StringFromContents(). The parser ParseBrushes() reads both this string form and the old integer form.
[RU] idCollisionModelManagerLocal::WriteBrushes: рекурсивно записывает каждый браш из поддерева узлов, по одному разу на браш (через штамп checkCount). Браш пишется так: число плоскостей, "{" с одной строкой на плоскость (нормаль x y z и расстояние), "}", минимум габаритов, максимум габаритов и флаги содержимого строкой из StringFromContents(). Парсер ParseBrushes() читает и эту строковую форму, и старую целочисленную.
@param fp   [EN] Text file opened for writing.
            [RU] Текстовый файл, открытый на запись.
@param node [EN] Root of the node subtree to write.
            [RU] Корень записываемого поддерева узлов.
===================
*/
void idCollisionModelManagerLocal::WriteBrushes( idFile *fp, cm_node_t *node ) {
	// [EN] Iterator over brush references in the node; b = current brush; i = plane counter.
	// [RU] Итератор по ссылкам на браши в узле; b — текущий браш; i — счётчик плоскостей.
	cm_brushRef_t *bref;
	cm_brush_t *b;
	int i;

	for ( bref = node->brushes; bref; bref = bref->next ) {
		b = bref->b;
		if ( b->checkcount == checkCount ) {
			continue;
		}
		b->checkcount = checkCount;
		fp->WriteFloatString( "\t%d {\n", b->numPlanes );
		for ( i = 0; i < b->numPlanes; i++ ) {
			fp->WriteFloatString( "\t\t( %f %f %f ) %f\n", b->planes[i].Normal()[0], b->planes[i].Normal()[1], b->planes[i].Normal()[2], b->planes[i].Dist() );
		}
		fp->WriteFloatString( "\t} ( %f %f %f )", b->bounds[0][0], b->bounds[0][1], b->bounds[0][2] );
		fp->WriteFloatString( " ( %f %f %f ) \"%s\"\n", b->bounds[1][0], b->bounds[1][1], b->bounds[1][2], StringFromContents( b->contents ) );
	}
	if ( node->planeType != -1 ) {
		WriteBrushes( fp, node->children[0] );
		WriteBrushes( fp, node->children[1] );
	}
}

/*
================
idCollisionModelManagerLocal::WriteCollisionModel
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::WriteCollisionModel: writes one complete "collisionModel" block: name, vertices, edges, nodes (BSP tree), polygons and brushes, closed by "}". The global checkCount is incremented before each counting pass and before its writing pass, so CountPolygonMemory/WritePolygons and CountBrushMemory/WriteBrushes each treat every element exactly once and do not interact with each other. The polygonMemory/brushMemory numbers in the comments are hints for humans and for allocator pre-sizing by the loader.
[RU] idCollisionModelManagerLocal::WriteCollisionModel: записывает целиком один блок "collisionModel": имя, вершины, рёбра, узлы (BSP-дерево), полигоны и браши, закрывается символом "}". Глобальный checkCount увеличивается перед каждым проходом подсчёта и перед парным проходом записи, поэтому CountPolygonMemory/WritePolygons и CountBrushMemory/WriteBrushes обрабатывают каждый элемент ровно один раз и не мешают друг другу. Числа polygonMemory/brushMemory в комментариях — подсказки для человека и для предварительного резервирования памяти загрузчиком.
@param fp    [EN] Text file opened for writing.
             [RU] Текстовый файл, открытый на запись.
@param model [EN] Collision model to serialize.
             [RU] Коллизионная модель для сериализации.
===================
*/
void idCollisionModelManagerLocal::WriteCollisionModel( idFile *fp, cm_model_t *model ) {
	// [EN] i = loop counter; polygonMemory, brushMemory = byte sizes written into the header comments of the polygon/brush sections.
	// [RU] i — счётчик цикла; polygonMemory, brushMemory — размеры в байтах, записываемые в комментарии-заголовки секций полигонов и брашей.
	int i, polygonMemory, brushMemory;

	fp->WriteFloatString( "collisionModel \"%s\" {\n", model->name.c_str() );
	// vertices
	// [EN] Format of the vertices section: count, then one line per vertex "/* index */ ( x y z )".
	// [RU] Формат секции вершин: количество, затем строка на вершину "/* индекс */ ( x y z )".
	fp->WriteFloatString( "\tvertices { /* numVertices = */ %d\n", model->numVertices );
	for ( i = 0; i < model->numVertices; i++ ) {
		fp->WriteFloatString( "\t/* %d */ ( %f %f %f )\n", i, model->vertices[i].p[0], model->vertices[i].p[1], model->vertices[i].p[2] );
	}
	fp->WriteFloatString( "\t}\n" );
	// edges
	// [EN] Format of the edges section: count, then "/* index */ ( vertexNum0 vertexNum1 ) internal numUsers".
	// [RU] Формат секции рёбер: количество, затем "/* индекс */ ( vertexNum0 vertexNum1 ) internal numUsers".
	fp->WriteFloatString( "\tedges { /* numEdges = */ %d\n", model->numEdges );
	for ( i = 0; i < model->numEdges; i++ ) {
		fp->WriteFloatString( "\t/* %d */ ( %d %d ) %d %d\n", i, model->edges[i].vertexNum[0], model->edges[i].vertexNum[1], model->edges[i].internal, model->edges[i].numUsers );
	}
	fp->WriteFloatString( "\t}\n" );
	// nodes
	// [EN] Nodes section: the recursive ( ... ) tree written by WriteNodes().
	// [RU] Секция узлов: рекурсивное дерево из ( ... ), записываемое WriteNodes().
	fp->WriteFloatString( "\tnodes {\n" );
	WriteNodes( fp, model->node );
	fp->WriteFloatString( "\t}\n" );
	// polygons
	// [EN] New pass stamp for counting polygons; then another one for writing them (so the writer does not skip polygons because the counter marked them).
	// [RU] Новый штамп прохода для подсчёта полигонов; затем ещё один для их записи (чтобы писатель не пропустил полигоны, уже помеченные счётчиком при подсчёте).
	checkCount++;
	polygonMemory = CountPolygonMemory( model->node );
	// [EN] The number after "polygons" is the byte size of all polygons; ParsePolygons() uses it to allocate one memory block.
	// [RU] Число после "polygons" — размер в байтах всех полигонов; ParsePolygons() использует его для выделения одного блока памяти.
	fp->WriteFloatString( "\tpolygons /* polygonMemory = */ %d {\n", polygonMemory );
	checkCount++;
	WritePolygons( fp, model->node );
	fp->WriteFloatString( "\t}\n" );
	// brushes
	// [EN] New pass stamp for counting brushes, followed by the brush writing pass.
	// [RU] Новый штамп прохода для подсчёта брашей, затем проход записи брашей.
	checkCount++;
	brushMemory = CountBrushMemory( model->node );
	fp->WriteFloatString( "\tbrushes /* brushMemory = */ %d {\n", brushMemory );
	checkCount++;
	WriteBrushes( fp, model->node );
	fp->WriteFloatString( "\t}\n" );
	// closing brace
	// [EN] Closing brace of the collisionModel block. Every opening "{" written above has a matching "}" (including the section headers).
	// [RU] Закрывающая скобка блока collisionModel. У каждой открывающей "{" выше есть парная "}" (включая заголовки секций).
	fp->WriteFloatString( "}\n" );
}

/*
================
idCollisionModelManagerLocal::WriteCollisionModelsToFile
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::WriteCollisionModelsToFile: writes a complete .cm file for the range of loaded models [firstModel, lastModel) — note the loop condition is "i < lastModel", so lastModel is NOT included. The file path is derived from filename by replacing its extension with CM_FILE_EXT, opened through the virtual file system (the special "fs_devpath" option writes to the developer path), and starts with "CM \"1.00\"" plus the map CRC. The CRC lets the loader detect a .cm file that is older than its map.
[RU] idCollisionModelManagerLocal::WriteCollisionModelsToFile: записывает полный .cm-файл для диапазона загруженных моделей [firstModel, lastModel) — обратите внимание, условие цикла "i < lastModel", то есть lastModel НЕ включается. Путь берётся из filename заменой расширения на CM_FILE_EXT, файл открывается через виртуальную файловую систему (специальный режим "fs_devpath" пишет в путь разработчика) и начинается с "CM \"1.00\"" и CRC карты. По CRC загрузчик определяет, что .cm-файл устарел по сравнению с картой.
@param filename   [EN] Base file name (the extension is replaced with .cm).
                  [RU] Базовое имя файла (расширение заменяется на .cm).
@param firstModel [EN] First model index to write (inclusive).
                  [RU] Индекс первой записываемой модели (включительно).
@param lastModel  [EN] Model index to stop at (exclusive in the original loop).
                  [RU] Индекс модели, на которой цикл останавливается (в оригинале не включительно).
@param mapFileCRC [EN] CRC of the map file this collision data belongs to (written into the header).
                  [RU] CRC файла карты, к которой относятся эти данные (пишется в заголовок).
===================
*/
void idCollisionModelManagerLocal::WriteCollisionModelsToFile( const char *filename, int firstModel, int lastModel, unsigned int mapFileCRC ) {
	// [EN] i = model index in the write loop; fp = output file; name = file name with the .cm extension.
	// [RU] i — индекс модели в цикле записи; fp — выходной файл; name — имя файла с расширением .cm.
	int i;
	idFile *fp;
	idStr name;

	name = filename;
	name.SetFileExtension( CM_FILE_EXT );

	common->Printf( "writing %s\n", name.c_str() );
	// _D3XP was saving to fs_cdpath
	// [EN] "fs_devpath" is a special file system option: write into the development directory (fs_devpath) instead of the game search path.
	// [RU] "fs_devpath" — специальная опция файловой системы: писать в каталог разработки (fs_devpath), а не в путь поиска игры.
	fp = fileSystem->OpenFileWrite( name, "fs_devpath" );
	if ( !fp ) {
		common->Warning( "idCollisionModelManagerLocal::WriteCollisionModelsToFile: Error opening file %s\n", name.c_str() );
		return;
	}

	// write file id and version
	// [EN] Header line 1: CM_FILEID followed by the version string in quotes, i.e. CM "1.00".
	// [RU] Строка заголовка 1: CM_FILEID, затем версия в кавычках, то есть CM "1.00".
	fp->WriteFloatString( "%s \"%s\"\n\n", CM_FILEID, CM_FILEVERSION );
	// write the map file crc
	// [EN] Header line 2: unsigned map CRC as decimal text.
	// [RU] Строка заголовка 2: беззнаковый CRC карты десятичным текстом.
	fp->WriteFloatString( "%u\n\n", mapFileCRC );

	// write the collision models
	// [EN] Write each model in the half-open range (lastModel itself is not written).
	// [RU] Пишем каждую модель в полуоткрытом диапазоне (сама lastModel не пишется).
	for ( i = firstModel; i < lastModel; i++ ) {
		WriteCollisionModel( fp, models[ i ] );
	}

	fileSystem->CloseFile( fp );
}

/*
================
idCollisionModelManagerLocal::WriteCollisionModelForMapEntity
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::WriteCollisionModelForMapEntity: builds a collision model from a single map entity, writes it to filename.cm (header CRC is written as 0 because there is no whole-map CRC for one entity), optionally converts the result into an idTraceModel as a sanity test, and frees the temporary model. Returns false if the file could not be opened (the model is freed in that case too).
[RU] idCollisionModelManagerLocal::WriteCollisionModelForMapEntity: строит коллизионную модель из одной сущности карты, записывает её в filename.cm (CRC в заголовке пишется как 0, потому что для одной сущности нет CRC всей карты), при желании преобразует результат в idTraceModel как проверку, затем освобождает временную модель. Возвращает false, если файл не удалось открыть (модель в этом случае тоже освобождается).
@param mapEnt         [EN] Map entity (e.g. a brush entity) to convert into a collision model.
                      [RU] Сущность карты (например, brush-сущность) для преобразования в коллизионную модель.
@param filename       [EN] Output file base name (.cm is appended by SetFileExtension).
                      [RU] Базовое имя выходного файла (.cm добавляется через SetFileExtension).
@param testTraceModel [EN] When true, also builds an idTraceModel from the model as a self-test.
                      [RU] Если true — дополнительно строит idTraceModel из модели как самопроверку.
@return [EN] true on success; false if the file cannot be created (or the map entity yields no model).
        [RU] true при успехе; false, если файл не удаётся создать (или сущность не даёт модели).
===================
*/
bool idCollisionModelManagerLocal::WriteCollisionModelForMapEntity( const idMapEntity *mapEnt, const char *filename, const bool testTraceModel ) {
	// [EN] fp = output file; name = file name with .cm extension; model = temporary collision model built from the entity.
	// [RU] fp — выходной файл; name — имя файла с расширением .cm; model — временная коллизионная модель, построенная из сущности.
	idFile *fp;
	idStr name;
	cm_model_t *model;

	SetupHash();
	model = CollisionModelForMapEntity( mapEnt );
	model->name = filename;

	name = filename;
	name.SetFileExtension( CM_FILE_EXT );

	common->Printf( "writing %s\n", name.c_str() );
	fp = fileSystem->OpenFileWrite( name, "fs_devpath" );
	if ( !fp ) {
		common->Printf( "idCollisionModelManagerLocal::WriteCollisionModelForMapEntity: Error opening file %s\n", name.c_str() );
		FreeModel( model );
		return false;
	}

	// write file id and version
	// [EN] Same header as in WriteCollisionModelsToFile: id, version, and a zero CRC (single entity has no map CRC).
	// [RU] Тот же заголовок, что и в WriteCollisionModelsToFile: идентификатор, версия и нулевой CRC (у одиночной сущности нет CRC карты).
	fp->WriteFloatString( "%s \"%s\"\n\n", CM_FILEID, CM_FILEVERSION );
	// write the map file crc
	// [EN] Zero CRC: the loader treats 0 as "do not check CRC" (see "if ( mapFileCRC && ... )" in LoadCollisionModelFile).
	// [RU] Нулевой CRC: загрузчик считает 0 как «CRC не проверять» (см. "if ( mapFileCRC && ... )" в LoadCollisionModelFile).
	fp->WriteFloatString( "%u\n\n", 0 );

	// write the collision model
	// [EN] Serialize the temporary model, then close the file.
	// [RU] Сериализуем временную модель, затем закрываем файл.
	WriteCollisionModel( fp, model );

	fileSystem->CloseFile( fp );

	if ( testTraceModel ) {
		// [EN] testTraceModel: building an idTraceModel from the polygons verifies that the geometry can be represented as a convex trace shape; trm is unused afterwards.
		// [RU] testTraceModel: построение idTraceModel по полигонам проверяет, что геометрию можно представить выпуклой формой трассировки; дальше trm не используется.
		idTraceModel trm;
		TrmFromModel( model, trm );
	}

	FreeModel( model );

	return true;
}


/*
===============================================================================

Loading of collision model file

===============================================================================
*/

/*
===============================================================================

	[RU] Загрузка файла коллизионной модели (Loading of collision model file)

===============================================================================
*/
/*
================
idCollisionModelManagerLocal::ParseVertices
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::ParseVertices: reads the "vertices" section as written by WriteCollisionModel: "{" count, then count triples (x y z) in parentheses. Allocates the vertex array, parses each position and resets the per-query cache fields (side, sideSet, checkcount) to zero.
[RU] idCollisionModelManagerLocal::ParseVertices: читает секцию "vertices" в формате WriteCollisionModel: "{" количество, затем count троек (x y z) в скобках. Выделяет массив вершин, разбирает каждую позицию и обнуляет поля кэша запроса (side, sideSet, checkcount).
@param src   [EN] Lexer positioned right after the "vertices" keyword.
             [RU] Лексер, стоящий сразу после ключевого слова "vertices".
@param model [EN] Collision model being filled.
             [RU] Заполняемая коллизионная модель.
===================
*/
void idCollisionModelManagerLocal::ParseVertices( idLexer *src, cm_model_t *model ) {
	// [EN] i = vertex loop counter.
	// [RU] i — счётчик цикла по вершинам.
	int i;

	src->ExpectTokenString( "{" );
	model->numVertices = src->ParseInt();
	model->maxVertices = model->numVertices;
	// [EN] maxVertices == numVertices: the loaded array is exactly the size needed; the vertices are referenced by index in edges and polygons.
	// [RU] maxVertices == numVertices: загруженный массив ровно нужного размера; вершины адресуются по индексу из рёбер и полигонов.
	model->vertices = (cm_vertex_t *) Mem_Alloc( model->maxVertices * sizeof( cm_vertex_t ) );
	for ( i = 0; i < model->numVertices; i++ ) {
		src->Parse1DMatrix( 3, model->vertices[i].p.ToFloatPtr() );
		model->vertices[i].side = 0;
		model->vertices[i].sideSet = 0;
		model->vertices[i].checkcount = 0;
	}
	src->ExpectTokenString( "}" );
}

/*
================
idCollisionModelManagerLocal::ParseEdges
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::ParseEdges: reads the "edges" section: count, then for each edge "( vertexNum0 vertexNum1 ) internal numUsers". Allocates the edge array; resets cache fields; sets the edge normal to zero (normals are computed later by CalculateEdgeNormals) and accumulates the number of internal edges. The sign of an edge number used in polygons stores the direction of the edge (arrays are indexed by abs(edgeNum)).
[RU] idCollisionModelManagerLocal::ParseEdges: читает секцию "edges": количество, затем для каждого ребра "( vertexNum0 vertexNum1 ) internal numUsers". Выделяет массив рёбер; обнуляет поля кэша; задаёт нормаль ребра нулевой (нормали считаются позже в CalculateEdgeNormals) и накапливает число внутренних рёбер. Знак номера ребра в полигонах кодирует направление ребра (массивы индексируются по abs(edgeNum)).
@param src   [EN] Lexer positioned right after the "edges" keyword.
             [RU] Лексер, стоящий сразу после ключевого слова "edges".
@param model [EN] Collision model being filled.
             [RU] Заполняемая коллизионная модель.
===================
*/
void idCollisionModelManagerLocal::ParseEdges( idLexer *src, cm_model_t *model ) {
	// [EN] i = edge loop counter.
	// [RU] i — счётчик цикла по рёбрам.
	int i;

	src->ExpectTokenString( "{" );
	model->numEdges = src->ParseInt();
	model->maxEdges = model->numEdges;
	model->edges = (cm_edge_t *) Mem_Alloc( model->maxEdges * sizeof( cm_edge_t ) );
	for ( i = 0; i < model->numEdges; i++ ) {
		src->ExpectTokenString( "(" );
		model->edges[i].vertexNum[0] = src->ParseInt();
		model->edges[i].vertexNum[1] = src->ParseInt();
		src->ExpectTokenString( ")" );
		model->edges[i].side = 0;
		model->edges[i].sideSet = 0;
		model->edges[i].internal = src->ParseInt();
		model->edges[i].numUsers = src->ParseInt();
		model->edges[i].normal = vec3_origin;
		model->edges[i].checkcount = 0;
		// [EN] internal is 0 or 1: the sum gives how many edges are shared by two polygons (non-boundary edges).
		// [RU] internal равен 0 или 1: сумма даёт число рёбер, общих для двух полигонов (не граничных рёбер).
		model->numInternalEdges += model->edges[i].internal;
	}
	src->ExpectTokenString( "}" );
}

/*
================
idCollisionModelManagerLocal::ParseNodes
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::ParseNodes: recursively reads one BSP node "( planeType planeDist )" and, when planeType != -1, its two children. Each node gets a unique number (model->numNodes is incremented first) and is allocated from a block of nodes: the small block size for the first NODE_BLOCK_SIZE_SMALL nodes, the large block size afterwards (original allocation strategy in AllocNode). parent links the node to its parent (NULL for the root). Returns the new node.
[RU] idCollisionModelManagerLocal::ParseNodes: рекурсивно читает один узел BSP "( planeType planeDist )" и, если planeType != -1, двух его потомков. Каждый узел получает уникальный номер (model->numNodes увеличивается заранее) и выделяется из блока узлов: первые NODE_BLOCK_SIZE_SMALL узлов — из маленького блока, дальше — из большого (так устроен AllocNode в оригинале). parent связывает узел с родителем (NULL для корня). Возвращает новый узел.
@param src    [EN] Lexer positioned at the next node.
              [RU] Лексер, стоящий на очередном узле.
@param model  [EN] Collision model being filled.
              [RU] Заполняемая коллизионная модель.
@param parent [EN] Parent node, or NULL when parsing the root.
              [RU] Родительский узел или NULL при разборе корня.
@return [EN] Parsed node.
        [RU] Разобранный узел.
===================
*/
cm_node_t *idCollisionModelManagerLocal::ParseNodes( idLexer *src, cm_model_t *model, cm_node_t *parent ) {
	// [EN] node: the node being created and returned.
	// [RU] node: создаваемый и возвращаемый узел.
	cm_node_t *node;

	model->numNodes++;
	// [EN] The first small batch of nodes uses small blocks, later nodes use large blocks; the ternary chooses which block size AllocNode should use.
	// [RU] Для первых небольших партий узлов используются маленькие блоки, для следующих — большие; тернарный оператор выбирает размер блока для AllocNode.
	node = AllocNode( model, model->numNodes < NODE_BLOCK_SIZE_SMALL ? NODE_BLOCK_SIZE_SMALL : NODE_BLOCK_SIZE_LARGE );
	node->brushes = NULL;
	node->polygons = NULL;
	node->parent = parent;
	src->ExpectTokenString( "(" );
	node->planeType = src->ParseInt();
	node->planeDist = src->ParseFloat();
	src->ExpectTokenString( ")" );
	if ( node->planeType != -1 ) {
		node->children[0] = ParseNodes( src, model, node );
		node->children[1] = ParseNodes( src, model, node );
	}
	return node;
}

/*
================
idCollisionModelManagerLocal::ParsePolygons
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::ParsePolygons: reads the "polygons" section. If the token right after the keyword is a number, it is the byte size of the polygon block (written by WriteCollisionModel as polygonMemory); one block is allocated and polygons are carved out of it by AllocPolygon(). Then, until "}", each polygon is read: edge count, "( edge... )", plane normal (3 floats) and distance, bounds minimum and maximum, and the material name as a string. The material is resolved through declManager->FindMaterial(); the polygon's contents flags are taken from the material, checkcount is reset, and the polygon is inserted into the BSP tree with R_FilterPolygonIntoTree().
[RU] idCollisionModelManagerLocal::ParsePolygons: читает секцию "polygons". Если токен сразу после ключевого слова — число, это размер блока полигонов в байтах (WriteCollisionModel пишет его как polygonMemory); под него выделяется один блок, а полигоны нарезаются из него в AllocPolygon(). Затем до "}" читается каждый полигон: число рёбер, "( ребро... )", нормаль плоскости (3 float) и расстояние, минимум и максимум габаритов и имя материала строкой. Материал находится через declManager->FindMaterial(); флаги содержимого полигона берутся из материала, checkcount обнуляется, а полигон вставляется в BSP-дерево через R_FilterPolygonIntoTree().
@param src   [EN] Lexer positioned right after the "polygons" keyword.
             [RU] Лексер, стоящий сразу после ключевого слова "polygons".
@param model [EN] Collision model being filled.
             [RU] Заполняемая коллизионная модель.
===================
*/
void idCollisionModelManagerLocal::ParsePolygons( idLexer *src, cm_model_t *model ) {
	// [EN] p = current polygon; i = edge counter; numEdges = per-polygon edge count; normal = temporary plane normal; token = lexer token (size number / material name).
	// [RU] p — текущий полигон; i — счётчик рёбер; numEdges — число рёбер полигона; normal — временная нормаль плоскости; token — токен лексера (число размера / имя материала).
	cm_polygon_t *p;
	int i, numEdges;
	idVec3 normal;
	idToken token;

	if ( src->CheckTokenType( TT_NUMBER, 0, &token ) ) {
		// [EN] One memory block holds a header (bytesRemaining, next) plus the payload; AllocPolygon() then bump-allocates each polygon from next/bytesRemaining, so the number of separate allocations stays tiny.
		// [RU] Один блок памяти хранит заголовок (bytesRemaining, next) плюс полезные данные; AllocPolygon() затем последовательно нарезает из next/bytesRemaining каждый полигон, поэтому отдельных выделений памяти очень мало.
		model->polygonBlock = (cm_polygonBlock_t *) Mem_Alloc( sizeof( cm_polygonBlock_t ) + token.GetIntValue() );
		model->polygonBlock->bytesRemaining = token.GetIntValue();
		model->polygonBlock->next = ( (byte *) model->polygonBlock ) + sizeof( cm_polygonBlock_t );
	}

	src->ExpectTokenString( "{" );
	while ( !src->CheckTokenString( "}" ) ) {
		// parse polygon
		// [RU] Разбираем полигон.
		numEdges = src->ParseInt();
		p = AllocPolygon( model, numEdges );
		p->numEdges = numEdges;
		src->ExpectTokenString( "(" );
		for ( i = 0; i < p->numEdges; i++ ) {
			p->edges[i] = src->ParseInt();
		}
		src->ExpectTokenString( ")" );
		src->Parse1DMatrix( 3, normal.ToFloatPtr() );
		p->plane.SetNormal( normal );
		p->plane.SetDist( src->ParseFloat() );
		src->Parse1DMatrix( 3, p->bounds[0].ToFloatPtr() );
		src->Parse1DMatrix( 3, p->bounds[1].ToFloatPtr() );
		src->ExpectTokenType( TT_STRING, 0, &token );
		// get material
		// [RU] Получаем материал (по имени из файла).
		p->material = declManager->FindMaterial( token );
		// [EN] Contents flags for collision queries come from the material definition (e.g. a solid surface, water, a trigger volume).
		// [RU] Флаги содержимого для коллизионных запросов берутся из описания материала (например, твёрдая поверхность, вода, триггерный объём).
		p->contents = p->material->GetContentFlags();
		p->checkcount = 0;
		// filter polygon into tree
		// [RU] Вставляем полигон в дерево.
		R_FilterPolygonIntoTree( model, model->node, NULL, p );
	}
}

/*
================
idCollisionModelManagerLocal::ParseBrushes
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::ParseBrushes: reads the "brushes" section. Like ParsePolygons, an optional number right after the keyword gives the byte size of one memory block for all brushes (brushMemory); the section then continues with "{". Each brush is: plane count, "{" with planes (normal x y z, distance), "}", bounds minimum and maximum, and the contents. The contents may be a plain integer (old .cm files) or a contents string parsed by ContentsFromString(). checkcount and primitiveNum are reset, and the brush is added to the BSP tree with R_FilterBrushIntoTree().
[RU] idCollisionModelManagerLocal::ParseBrushes: читает секцию "brushes". Как и в ParsePolygons, необязательное число сразу после ключевого слова задаёт размер в байтах одного блока памяти для всех брашей (brushMemory); затем идёт "{". Каждый браш: число плоскостей, "{" с плоскостями (нормаль x y z, расстояние), "}", минимум и максимум габаритов и содержимое. Содержимое может быть целым числом (старые .cm-файлы) или строкой, разбираемой ContentsFromString(). checkcount и primitiveNum обнуляются, браш добавляется в BSP-дерево через R_FilterBrushIntoTree().
@param src   [EN] Lexer positioned right after the "brushes" keyword.
             [RU] Лексер, стоящий сразу после ключевого слова "brushes".
@param model [EN] Collision model being filled.
             [RU] Заполняемая коллизионная модель.
===================
*/
void idCollisionModelManagerLocal::ParseBrushes( idLexer *src, cm_model_t *model ) {
	// [EN] b = current brush; i = plane counter; numPlanes = per-brush plane count; normal = temporary plane normal; token = lexer token (size number / contents).
	// [RU] b — текущий браш; i — счётчик плоскостей; numPlanes — число плоскостей браша; normal — временная нормаль плоскости; token — токен лексера (число размера / содержимое).
	cm_brush_t *b;
	int i, numPlanes;
	idVec3 normal;
	idToken token;

	if ( src->CheckTokenType( TT_NUMBER, 0, &token ) ) {
		// [EN] Single memory block for all brushes, same bump-allocation idea as for polygons.
		// [RU] Один блок памяти для всех брашей, та же идея последовательного выделения, что и для полигонов.
		model->brushBlock = (cm_brushBlock_t *) Mem_Alloc( sizeof( cm_brushBlock_t ) + token.GetIntValue() );
		model->brushBlock->bytesRemaining = token.GetIntValue();
		model->brushBlock->next = ( (byte *) model->brushBlock ) + sizeof( cm_brushBlock_t );
	}

	src->ExpectTokenString( "{" );
	while ( !src->CheckTokenString( "}" ) ) {
		// parse brush
		// [RU] Разбираем браш.
		numPlanes = src->ParseInt();
		b = AllocBrush( model, numPlanes );
		b->numPlanes = numPlanes;
		src->ExpectTokenString( "{" );
		for ( i = 0; i < b->numPlanes; i++ ) {
			src->Parse1DMatrix( 3, normal.ToFloatPtr() );
			b->planes[i].SetNormal( normal );
			b->planes[i].SetDist( src->ParseFloat() );
		}
		src->ExpectTokenString( "}" );
		src->Parse1DMatrix( 3, b->bounds[0].ToFloatPtr() );
		src->Parse1DMatrix( 3, b->bounds[1].ToFloatPtr() );
		src->ReadToken( &token );
		if ( token.type == TT_NUMBER ) {
			// [RU] Старые .cm-файлы хранят содержимое одним целым числом.
			b->contents = token.GetIntValue();		// old .cm files use a single integer
		} else {
			// [EN] New files store contents as text flags (e.g. "solid"); the string helper converts names into bit flags.
			// [RU] Новые файлы хранят содержимое текстовыми флагами (например, "solid"); строковый помощник переводит имена в битовые флаги.
			b->contents = ContentsFromString( token );
		}
		b->checkcount = 0;
		b->primitiveNum = 0;
		// filter brush into tree
		// [RU] Вставляем браш в дерево.
		R_FilterBrushIntoTree( model, model->node, NULL, b );
	}
}

/*
================
idCollisionModelManagerLocal::ParseCollisionModel
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::ParseCollisionModel: parses one "collisionModel \"name\" { ... }" block into a newly allocated model slot. The block may contain "vertices", "edges", "nodes", "polygons" and "brushes" sub-blocks in any order (each is parsed by its own function); any other token is a fatal lexer error. After parsing, the function computes edge normals (CalculateEdgeNormals), the model bounds and combined contents (CM_GetNodeBounds/CM_GetNodeContents) and the memory usage statistic. Returns false only when there are no free model slots (after common->Error, which normally terminates the game) — otherwise true.
[RU] idCollisionModelManagerLocal::ParseCollisionModel: разбирает один блок "collisionModel \"имя\" { ... }" в только что выделенную ячейку модели. Внутри блока могут быть подсекции "vertices", "edges", "nodes", "polygons" и "brushes" в любом порядке (каждую разбирает своя функция); любой другой токен — фатальная ошибка лексера. После разбора функция считает нормали рёбер (CalculateEdgeNormals), габариты и объединённые флаги содержимого модели (CM_GetNodeBounds/CM_GetNodeContents) и статистику памяти. Возвращает false только если нет свободных ячеек моделей (после common->Error, который обычно завершает игру), иначе true.
@param src [EN] Lexer positioned right after the "collisionModel" keyword.
           [RU] Лексер, стоящий сразу после ключевого слова "collisionModel".
@return [EN] true if the model was parsed.
        [RU] true, если модель разобрана.
===================
*/
bool idCollisionModelManagerLocal::ParseCollisionModel( idLexer *src ) {
	// [EN] model = newly allocated model slot; token = current keyword or name token.
	// [RU] model — новая ячейка модели; token — текущий токен-ключевое слово или имя.
	cm_model_t *model;
	idToken token;

	if ( numModels >= MAX_SUBMODELS ) {
		common->Error( "LoadModel: no free slots" );
		return false;
	}
	model = AllocModel();
	models[numModels ] = model;
	numModels++;
	// parse the file
	// [RU] Разбираем файл: ждём строку с именем модели, затем "{" и подсекции.
	src->ExpectTokenType( TT_STRING, 0, &token );
	model->name = token;
	src->ExpectTokenString( "{" );
	while ( !src->CheckTokenString( "}" ) ) {

		src->ReadToken( &token );

		// [EN] Section dispatch: each keyword invokes its parser; unknown keywords fall through to src->Error at the bottom of the loop.
		// [RU] Выбор подсекции: каждое ключевое слово вызывает свой парсер; неизвестные слова доходят до src->Error в конце цикла.
		if ( token == "vertices" ) {
			ParseVertices( src, model );
			continue;
		}

		if ( token == "edges" ) {
			ParseEdges( src, model );
			continue;
		}

		if ( token == "nodes" ) {
			src->ExpectTokenString( "{" );
			model->node = ParseNodes( src, model, NULL );
			src->ExpectTokenString( "}" );
			continue;
		}

		if ( token == "polygons" ) {
			ParsePolygons( src, model );
			continue;
		}

		if ( token == "brushes" ) {
			ParseBrushes( src, model );
			continue;
		}

		src->Error( "ParseCollisionModel: bad token \"%s\"", token.c_str() );
	}
	// calculate edge normals
	// [RU] Считаем нормали рёбер (используется checkCount как штамп обхода).
	checkCount++;
	CalculateEdgeNormals( model, model->node );
	// get model bounds from brush and polygon bounds
	// [RU] Получаем габариты модели по габаритам брашей и полигонов.
	CM_GetNodeBounds( &model->bounds, model->node );
	// get model contents
	// [RU] Получаем общие флаги содержимого модели.
	model->contents = CM_GetNodeContents( model->node );
	// total memory used by this model
	// [RU] Считаем суммарную память, занятую этой моделью (вершины, рёбра, полигоны, браши, узлы, ссылки).
	model->usedMemory = model->numVertices * sizeof(cm_vertex_t) +
						model->numEdges * sizeof(cm_edge_t) +
						model->polygonMemory +
						model->brushMemory +
						model->numNodes * sizeof(cm_node_t) +
						model->numPolygonRefs * sizeof(cm_polygonRef_t) +
						model->numBrushRefs * sizeof(cm_brushRef_t);

	return true;
}

/*
================
idCollisionModelManagerLocal::LoadCollisionModelFile
================
*/
/*
===================
[EN] idCollisionModelManagerLocal::LoadCollisionModelFile: loads a .cm file: replaces the extension of name with .cm, opens it with idLexer (string concatenation and $ precompilation are disabled), checks the "CM" id and the "1.00" version, reads the map CRC and — when mapFileCRC is non-zero — rejects the file as "out of date" if the stored CRC differs. Then it reads tokens until the end of the file; every "collisionModel" token starts ParseCollisionModel(), any other token raises a lexer error. Returns false (after deleting the lexer) for a missing/invalid file; true when all models were parsed. Old .cm files without "CM" or with another version are rejected with a warning.
[RU] idCollisionModelManagerLocal::LoadCollisionModelFile: загружает .cm-файл: заменяет расширение name на .cm, открывает его через idLexer (склейка строк и $ -предкомпиляция отключены), проверяет идентификатор "CM" и версию "1.00", читает CRC карты и — если mapFileCRC не равен нулю — отклоняет файл как «устаревший» при несовпадении CRC. Затем читает токены до конца файла; каждый токен "collisionModel" запускает ParseCollisionModel(), любой другой токен — ошибка лексера. Возвращает false (после удаления лексера) при отсутствующем/неверном файле; true, когда все модели разобраны. Старые .cm-файлы без "CM" или с другой версией отклоняются с предупреждением.
@param name       [EN] File name without or with an extension; the extension is replaced by .cm.
                  [RU] Имя файла с расширением или без; расширение заменяется на .cm.
@param mapFileCRC [EN] CRC of the current map file; 0 disables the freshness check.
                  [RU] CRC текущего файла карты; 0 отключает проверку свежести.
@return [EN] true if the file was loaded, false otherwise.
        [RU] true, если файл загружен, иначе false.
===================
*/
bool idCollisionModelManagerLocal::LoadCollisionModelFile( const char *name, unsigned int mapFileCRC ) {
	// [EN] fileName = name with .cm extension; token = current lexer token; src = lexer reading the file; crc = map CRC stored in the file.
	// [RU] fileName — name с расширением .cm; token — текущий токен лексера; src — лексер, читающий файл; crc — CRC карты, записанный в файле.
	idStr fileName;
	idToken token;
	idLexer *src;
	unsigned int crc;

	// load it
	// [RU] Загружаем файл: путь с расширением .cm.
	fileName = name;
	fileName.SetFileExtension( CM_FILE_EXT );
	src = new idLexer( fileName );
	// [EN] Lexer flags: no implicit concatenation of adjacent string literals, and no "$" precompiled-string expansion, so names and paths are read literally.
	// [RU] Флаги лексера: нет неявной склейки соседних строковых литералов и нет раскрытия "$"-предкомпилированных строк, поэтому имена и пути читаются буквально.
	src->SetFlags( LEXFL_NOSTRINGCONCAT | LEXFL_NODOLLARPRECOMPILE );
	if ( !src->IsLoaded() ) {
		delete src;
		return false;
	}

	if ( !src->ExpectTokenString( CM_FILEID ) ) {
		common->Warning( "%s is not an CM file.", fileName.c_str() );
		delete src;
		return false;
	}

	if ( !src->ReadToken( &token ) || token != CM_FILEVERSION ) {
		common->Warning( "%s has version %s instead of %s", fileName.c_str(), token.c_str(), CM_FILEVERSION );
		delete src;
		return false;
	}

	if ( !src->ExpectTokenType( TT_NUMBER, TT_INTEGER, &token ) ) {
		common->Warning( "%s has no map file CRC", fileName.c_str() );
		delete src;
		return false;
	}

	crc = token.GetUnsignedLongValue();
	// [EN] mapFileCRC == 0 means "do not check"; otherwise a mismatch means the map was recompiled after this .cm was generated, so the collision data is stale and the file is refused.
	// [RU] mapFileCRC == 0 означает «не проверять»; иначе несовпадение значит, что карту перекомпилировали после генерации этого .cm, коллизионные данные устарели и файл отклоняется.
	if ( mapFileCRC && crc != mapFileCRC ) {
		common->Printf( "%s is out of date\n", fileName.c_str() );
		delete src;
		return false;
	}

	// parse the file
	// [RU] Разбираем файл: читаем токены до конца, каждый "collisionModel" — отдельная модель.
	while ( 1 ) {
		if ( !src->ReadToken( &token ) ) {
			break;
		}

		if ( token == "collisionModel" ) {
			if ( !ParseCollisionModel( src ) ) {
				delete src;
				return false;
			}
			continue;
		}

		src->Error( "idCollisionModelManagerLocal::LoadCollisionModelFile: bad token \"%s\"", token.c_str() );
	}

	delete src;

	return true;
}
