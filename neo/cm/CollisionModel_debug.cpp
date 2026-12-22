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

Visualisation code

===============================================================================
*/
/*
===============================================================================

[RU] Код визуализации (отладочная отрисовка коллизионных моделей)

===============================================================================
*/

// [EN] Text names for the contents flag indices used by cm_drawMask and StringFromContents.
// [RU] Текстовые имена для индексов флагов содержимого, используемые cm_drawMask и StringFromContents.
const char *cm_contentsNameByIndex[] = {
	"none",							// 0
									// [RU] 0 — отсутствие содержимого
	"solid",						// 1
									// [RU] 1 — сплошное (твёрдое) тело
	"opaque",						// 2
									// [RU] 2 — непрозрачное содержимое
	"water",						// 3
									// [RU] 3 — вода
	"playerclip",					// 4
									// [RU] 4 — блокировка для игрока
	"monsterclip",					// 5
									// [RU] 5 — блокировка для монстров
	"moveableclip",					// 6
									// [RU] 6 — блокировка для движущихся объектов
	"ikclip",						// 7
									// [RU] 7 — блокировка для IK
	"blood",						// 8
									// [RU] 8 — кровь
	"body",							// 9
									// [RU] 9 — тело
	"corpse",						// 10
									// [RU] 10 — труп
	"trigger",						// 11
									// [RU] 11 — триггер
	"aas_solid",					// 12
									// [RU] 12 — твёрдое тело для AAS
	"aas_obstacle",					// 13
									// [RU] 13 — препятствие для AAS
	"flashlight_trigger",			// 14
									// [RU] 14 — триггер фонарика
	NULL							// [EN] terminator of the name table; [RU] завершающий элемент таблицы имён
};

// [EN] Contents bit flag corresponding to each name in cm_contentsNameByIndex.
// [RU] Бит флага содержимого, соответствующий каждому имени в cm_contentsNameByIndex.
int cm_contentsFlagByIndex[] = {
	-1,								// 0
									// [RU] 0 — «none»: флага нет (служебное значение -1)
	CONTENTS_SOLID,					// 1
									// [RU] 1 — флаг CONTENTS_SOLID
	CONTENTS_OPAQUE,				// 2
									// [RU] 2 — флаг CONTENTS_OPAQUE
	CONTENTS_WATER,					// 3
									// [RU] 3 — флаг CONTENTS_WATER
	CONTENTS_PLAYERCLIP,			// 4
									// [RU] 4 — флаг CONTENTS_PLAYERCLIP
	CONTENTS_MONSTERCLIP,			// 5
									// [RU] 5 — флаг CONTENTS_MONSTERCLIP
	CONTENTS_MOVEABLECLIP,			// 6
									// [RU] 6 — флаг CONTENTS_MOVEABLECLIP
	CONTENTS_IKCLIP,				// 7
									// [RU] 7 — флаг CONTENTS_IKCLIP
	CONTENTS_BLOOD,					// 8
									// [RU] 8 — флаг CONTENTS_BLOOD
	CONTENTS_BODY,					// 9
									// [RU] 9 — флаг CONTENTS_BODY
	CONTENTS_CORPSE,				// 10
									// [RU] 10 — флаг CONTENTS_CORPSE
	CONTENTS_TRIGGER,				// 11
									// [RU] 11 — флаг CONTENTS_TRIGGER
	CONTENTS_AAS_SOLID,				// 12
									// [RU] 12 — флаг CONTENTS_AAS_SOLID
	CONTENTS_AAS_OBSTACLE,			// 13
									// [RU] 13 — флаг CONTENTS_AAS_OBSTACLE
	CONTENTS_FLASHLIGHT_TRIGGER,	// 14
									// [RU] 14 — флаг CONTENTS_FLASHLIGHT_TRIGGER
	0								// [EN] terminator of the flag table; [RU] завершающий элемент таблицы флагов
};

// [EN] Mask name used by cm_drawMask to select which polygon contents are drawn (string completion uses the name table above).
// [RU] Имя маски, используемое cm_drawMask для выбора содержимого отрисовываемых полигонов (автодополнение строк берётся из таблицы имён выше).
idCVar cm_drawMask(			"cm_drawMask",			"none",		CVAR_GAME,				"collision mask", cm_contentsNameByIndex, idCmdSystem::ArgCompletion_String<cm_contentsNameByIndex> );
// [EN] RGBA color string ("r g b a") used when drawing ordinary collision model edges and filled polygons.
// [RU] Строка цвета RGBA ("r g b a"), используемая при отрисовке обычных рёбер коллизионной модели и залитых полигонов.
idCVar cm_drawColor(		"cm_drawColor",			"1 0 0 .5",	CVAR_GAME,				"color used to draw the collision models" );
// [EN] When true, DrawPolygon renders filled polygons instead of individual edges.
// [RU] Если true, DrawPolygon рисует залитые полигоны вместо отдельных рёбер.
idCVar cm_drawFilled(		"cm_drawFilled",		"0",		CVAR_GAME | CVAR_BOOL,	"draw filled polygons" );
// [EN] When true, internal edges (shared by polygons and not usable for collision) are drawn in green.
// [RU] Если true, внутренние рёбра (общие для полигонов и не участвующие в столкновениях) рисуются зелёным.
idCVar cm_drawInternal(		"cm_drawInternal",		"1",		CVAR_GAME | CVAR_BOOL,	"draw internal edges green" );
// [EN] When true, edge normals and polygon normals are drawn as arrows.
// [RU] Если true, нормали рёбер и полигонов рисуются стрелками.
idCVar cm_drawNormals(		"cm_drawNormals",		"0",		CVAR_GAME | CVAR_BOOL,	"draw polygon and edge normals" );
// [EN] When true, DrawPolygon culls polygons facing away from the view origin.
// [RU] Если true, DrawPolygon отсекает полигоны, обращённые от точки обзора.
idCVar cm_backFaceCull(		"cm_backFaceCull",		"0",		CVAR_GAME | CVAR_BOOL,	"cull back facing polygons" );
// [EN] When true, collision code performs extra debugging checks (used in Translation/Rotation debug blocks).
// [RU] Если true, код столкновений выполняет дополнительные отладочные проверки (используется в отладочных блоках Translation/Rotation).
idCVar cm_debugCollision(	"cm_debugCollision",	"0",		CVAR_GAME | CVAR_BOOL,	"debug the collision detection" );

static idVec4 cm_color;		// [EN] cached parsed RGBA color for collision model drawing; [RU] закэшированный разобранный цвет RGBA для отрисовки коллизионных моделей

/*
================
idCollisionModelManagerLocal::ContentsFromString
================
*/
/**
 * [EN] Parses a comma-separated list of contents names (using the same names as
 *      cm_contentsNameByIndex) and combines their flag values with bitwise OR.
 *      Unknown tokens and commas are ignored.
 * [RU] Разбирает список имён содержимого через запятую (те же имена, что в
 *      cm_contentsNameByIndex) и объединяет их флаги побитовым ИЛИ. Неизвестные
 *      токены и запятые игнорируются.
 * @param string [EN] text containing whitespace/comma separated contents names; [RU] текст со списком имён содержимого, разделённых пробелами и запятыми.
 * @return [EN] bitwise OR of the matching CONTENTS_* flags, or 0 if none matched; [RU] побитовое ИЛИ подходящих флагов CONTENTS_* или 0, если ничего не совпало.
 */
int idCollisionModelManagerLocal::ContentsFromString( const char *string ) const {
	int i, contents = 0;		// [EN] i: table index; contents: accumulated bit mask; [RU] i: индекс в таблице; contents: накопленная битовая маска
	idLexer src( string, idStr::Length( string ), "ContentsFromString" );	// [EN] lexer used to split the input string into tokens; [RU] лексер для разбиения входной строки на токены
	idToken token;			// [EN] current token read from the input; [RU] текущий токен, прочитанный из входа

	// [EN] Read tokens until the end of the string.
	// [RU] Читаем токены до конца строки.
	while( src.ReadToken( &token ) ) {
		// [EN] Skip comma separators between names.
		// [RU] Пропускаем запятые-разделители между именами.
		if ( token == "," ) {
			continue;
		}
		// [EN] Linear search in the name table (index 0 is the "none" placeholder and is skipped).
		// [RU] Линейный поиск в таблице имён (индекс 0 — служебное "none", он пропускается).
		for ( i = 1; cm_contentsNameByIndex[i] != NULL; i++ ) {
			if ( token.Icmp( cm_contentsNameByIndex[i] ) == 0 ) {
				contents |= cm_contentsFlagByIndex[i];
				break;
			}
		}
	}

	return contents;
}

/*
================
idCollisionModelManagerLocal::StringFromContents
================
*/
/**
 * [EN] Builds a comma-separated string of contents names for the bits set in
 *      contents, in the order of cm_contentsFlagByIndex. The result lives in a
 *      single static buffer, so the returned pointer is overwritten by the next call.
 * [RU] Строит строку из имён содержимого через запятую для установленных битов
 *      contents в порядке cm_contentsFlagByIndex. Результат находится в одном
 *      статическом буфере, поэтому следующий вызов перезаписывает его.
 * @param contents [EN] bit mask of CONTENTS_* flags to convert; [RU] битовая маска флагов CONTENTS_* для преобразования.
 * @return [EN] pointer to a static string with comma-separated names (empty string if no known flag is set); [RU] указатель на статическую строку с именами через запятую (пустая строка, если ни один известный флаг не установлен).
 */
const char *idCollisionModelManagerLocal::StringFromContents( const int contents ) const {
	int i, length = 0;		// [EN] i: flag table index; length: number of characters written so far; [RU] i: индекс в таблице флагов; length: число уже записанных символов
	static char contentsString[MAX_STRING_CHARS];	// [EN] static output buffer (shared between calls); [RU] статический выходной буфер (общий для всех вызовов)

	contentsString[0] = '\0';

	// [EN] Append the name of every set flag, prefixing all entries after the first with a comma.
	// [RU] Добавляем имя каждого установленного флага, отделяя все записи после первой запятой.
	for ( i = 1; cm_contentsFlagByIndex[i] != 0; i++ ) {
		if ( contents & cm_contentsFlagByIndex[i] ) {
			if ( length != 0 ) {
				length += idStr::snPrintf( contentsString + length, sizeof( contentsString ) - length, "," );
			}
			length += idStr::snPrintf( contentsString + length, sizeof( contentsString ) - length, cm_contentsNameByIndex[i] );
		}
	}

	return contentsString;
}

/*
================
idCollisionModelManagerLocal::DrawEdge
================
*/
/**
 * [EN] Draws one collision-model edge as a debug arrow. The sign of edgeNum
 *      determines which endpoint is the start of the arrow. Internal edges are
 *      drawn green when enabled, edges used by more than two polygons are drawn
 *      blue, and other edges use the color from cm_drawColor. If cm_drawNormals
 *      is set, a cyan arrow shows the edge normal from the edge midpoint.
 * [RU] Рисует одно ребро коллизионной модели отладочной стрелкой. Знак edgeNum
 *      определяет, какая вершина является началом стрелки. Внутренние рёбра
 *      рисуются зелёным (если включено), рёбра, используемые более чем двумя
 *      полигонами, — синим, остальные — цветом из cm_drawColor. Если включён
 *      cm_drawNormals, из середины ребра рисуется голубая стрелка нормали.
 * @param model [EN] collision model owning the vertices and edges; [RU] коллизионная модель, которой принадлежат вершины и рёбра.
 * @param edgeNum [EN] signed edge index: abs(edgeNum) selects the edge, sign selects vertex order; [RU] знаковый индекс ребра: abs(edgeNum) выбирает ребро, знак задаёт порядок вершин.
 * @param origin [EN] world-space translation of the model; [RU] перенос модели в мировых координатах.
 * @param axis [EN] world-space orientation of the model; [RU] ориентация модели в мировых координатах.
 * @return [EN] nothing; [RU] ничего.
 */
void idCollisionModelManagerLocal::DrawEdge( cm_model_t *model, int edgeNum, const idVec3 &origin, const idMat3 &axis ) {
	int side;			// [EN] 1 if edgeNum is negative, selecting the swapped start vertex; [RU] 1, если edgeNum отрицателен (начальная вершина берётся в обратном порядке)
	cm_edge_t *edge;	// [EN] edge record addressed by abs(edgeNum); [RU] запись ребра с индексом abs(edgeNum)
	idVec3 start, end, mid;	// [EN] world-space endpoints and midpoint used for drawing; [RU] мировые конечные точки и середина, используемые для отрисовки
	bool isRotated;		// [EN] true if the model axis actually rotates vertices; [RU] true, если ось модели действительно поворачивает вершины

	isRotated = axis.IsRotated();

	edge = model->edges + abs(edgeNum);
	side = edgeNum < 0;

	// [EN] Fetch endpoints from the model's vertex array according to the edge sign, rotate them, and translate to world space.
	// [RU] Берём конечные точки из массива вершин модели с учётом знака ребра, поворачиваем и переносим в мировые координаты.
	start = model->vertices[edge->vertexNum[side]].p;
	end = model->vertices[edge->vertexNum[!side]].p;
	if ( isRotated ) {
		start *= axis;
		end *= axis;
	}
	start += origin;
	end += origin;

	// [EN] Select edge color by category: internal (optional green), shared by >2 polygons (blue), otherwise configured color.
	// [RU] Выбираем цвет ребра по категории: внутреннее (опционально зелёное), общее для >2 полигонов (синее), иначе заданный цвет.
	if ( edge->internal ) {
		if ( cm_drawInternal.GetBool() ) {
			session->rw->DebugArrow( colorGreen, start, end, 1 );
		}
	} else {
		if ( edge->numUsers > 2 ) {
			session->rw->DebugArrow( colorBlue, start, end, 1 );
		} else {
			session->rw->DebugArrow( cm_color, start, end, 1 );
		}
	}

	// [EN] Optionally draw the 5-unit edge normal arrow starting at the midpoint, rotated with the model if needed.
	// [RU] При необходимости рисуем стрелку нормали ребра длиной 5 единиц из середины, повёрнутую вместе с моделью.
	if ( cm_drawNormals.GetBool() ) {
		mid = (start + end) * 0.5f;
		if ( isRotated ) {
			end = mid + 5 * (axis * edge->normal);
		} else {
			end = mid + 5 * edge->normal;
		}
		session->rw->DebugArrow( colorCyan, mid, end, 1 );
	}
}

/*
================
idCollisionModelManagerLocal::DrawPolygon
================
*/
/**
 * [EN] Draws one collision-model polygon. Depending on cvars it may be culled
 *      when facing away from viewOrigin, draw its normal arrow, render as a
 *      filled winding, or draw each of its edges once (deduplicated through
 *      checkCount). DrawPolygon works in the model's world transform, while
 *      viewOrigin is expected in model-local space as prepared by DrawModel.
 * [RU] Рисует один полигон коллизионной модели. В зависимости от cvar-ов он
 *      может быть отсечён как обращённый от viewOrigin, может рисоваться его
 *      стрелка нормали, залитый контур или каждое ребро по одному разу (с
 *      дедупликацией через checkCount). DrawPolygon работает в мировом
 *      преобразовании модели, а viewOrigin ожидается в локальном пространстве
 *      модели, как его подготавливает DrawModel.
 * @param model [EN] collision model owning the polygon; [RU] коллизионная модель, которой принадлежит полигон.
 * @param p [EN] polygon to draw; [RU] отрисовываемый полигон.
 * @param origin [EN] world-space translation of the model; [RU] перенос модели в мировых координатах.
 * @param axis [EN] world-space orientation of the model; [RU] ориентация модели в мировых координатах.
 * @param viewOrigin [EN] view position in model-local space, used for back-face culling; [RU] позиция обзора в локальном пространстве модели для отсечения обратных сторон.
 * @return [EN] nothing; [RU] ничего.
 */
void idCollisionModelManagerLocal::DrawPolygon( cm_model_t *model, cm_polygon_t *p, const idVec3 &origin, const idMat3 &axis, const idVec3 &viewOrigin ) {
	int i, edgeNum;			// [EN] i: edge loop counter; edgeNum: signed edge index from polygon; [RU] i: счётчик цикла по рёбрам; edgeNum: знаковый индекс ребра полигона
	cm_edge_t *edge;		// [EN] edge record referenced by the current edge index; [RU] запись ребра, на которую ссылается текущий индекс
	idVec3 center, end, dir;	// [EN] center: polygon centroid; end: arrow tip; dir: view-to-vertex direction for culling; [RU] center: центроид полигона; end: конец стрелки; dir: направление от обзора к вершине для отсечения

	// [EN] Optional back-face culling: test direction from view origin to a polygon vertex against the polygon plane normal.
	// [RU] Необязательное отсечение обратных сторон: проверяем направление от точки обзора к вершине полигона относительно нормали плоскости полигона.
	if ( cm_backFaceCull.GetBool() ) {
		edgeNum = p->edges[0];
		edge = model->edges + abs(edgeNum);
		dir = model->vertices[edge->vertexNum[0]].p - viewOrigin;
		if ( dir * p->plane.Normal() > 0.0f ) {
			return;
		}
	}

	// [EN] Optional polygon normal arrow: average all edge start vertices to get the centroid, then draw a 5-unit magenta arrow along the normal.
	// [RU] Необязательная стрелка нормали полигона: усредняем начальные вершины рёбер для получения центроида, затем рисуем пурпурную стрелку длиной 5 единиц по нормали.
	if ( cm_drawNormals.GetBool() ) {
		center = vec3_origin;
		for ( i = 0; i < p->numEdges; i++ ) {
			edgeNum = p->edges[i];
			edge = model->edges + abs(edgeNum);
			center += model->vertices[edge->vertexNum[edgeNum < 0]].p;
		}
		center *= (1.0f / p->numEdges);
		if ( axis.IsRotated() ) {
			center = center * axis + origin;
			end = center + 5 * (axis * p->plane.Normal());
		} else {
			center += origin;
			end = center + 5 * p->plane.Normal();
		}
		session->rw->DebugArrow( colorMagenta, center, end, 1 );
	}

	// [EN] Either draw the whole polygon as a filled winding or draw each boundary edge, skipping edges already drawn during this checkCount pass.
	// [RU] Либо рисуем весь полигон как залитый контур, либо рисуем каждое граничное ребро, пропуская уже нарисованные в этом проходе checkCount рёбра.
	if ( cm_drawFilled.GetBool() ) {
		idFixedWinding winding;	// [EN] temporary winding built from polygon vertices for filled drawing; [RU] временный контур из вершин полигона для залитой отрисовки
		// [EN] Build the winding in reverse edge order, transforming every vertex into world space.
		// [RU] Строим контур в обратном порядке рёбер, преобразуя каждую вершину в мировые координаты.
		for ( i = p->numEdges - 1; i >= 0; i-- ) {
			edgeNum = p->edges[i];
			edge = model->edges + abs(edgeNum);
			winding += origin + model->vertices[edge->vertexNum[INTSIGNBITSET(edgeNum)]].p * axis;
		}
		session->rw->DebugPolygon( cm_color, winding );
	} else {
		for ( i = 0; i < p->numEdges; i++ ) {
			edgeNum = p->edges[i];
			edge = model->edges + abs(edgeNum);
			if ( edge->checkcount == checkCount ) {
				continue;
			}
			edge->checkcount = checkCount;
			DrawEdge( model, edgeNum, origin, axis );
		}
	}
}

/*
================
idCollisionModelManagerLocal::DrawNodePolygons
================
*/
/**
 * [EN] Walks the axial BSP tree iteratively and draws all polygons relevant to
 *      the current view. A radius greater than zero restricts drawing to
 *      polygons whose bounds overlap the box [viewOrigin-radius, viewOrigin+radius]
 *      and allows skipping BSP subtrees that cannot overlap it. Each polygon is
 *      drawn at most once per checkCount pass and only if its contents match the
 *      cm_drawMask selection.
 * [RU] Итеративно обходит осевое BSP-дерево и рисует все полигоны, актуальные
 *      для текущего вида. Радиус больше нуля ограничивает отрисовку полигонами,
 *      чьи рамки пересекают бокс [viewOrigin-radius, viewOrigin+radius], и
 *      позволяет пропускать поддеревья BSP, которые с ним не пересекаются.
 *      Каждый полигон рисуется не более одного раза за проход checkCount и
 *      только если его содержимое соответствует выбору cm_drawMask.
 * @param model [EN] collision model being drawn; [RU] отрисовываемая коллизионная модель.
 * @param node [EN] starting BSP node (the traversal continues iteratively through its children); [RU] начальный узел BSP (обход продолжается итеративно по его потомкам).
 * @param origin [EN] world-space model origin; [RU] начало модели в мировых координатах.
 * @param axis [EN] world-space model orientation; [RU] ориентация модели в мировых координатах.
 * @param viewOrigin [EN] view origin transformed into model-local space, used for radius culling and passed to DrawPolygon; [RU] начало обзора в локальном пространстве модели для отсечения по радиусу и передачи в DrawPolygon.
 * @param radius [EN] if non-zero, only draw polygons within this radius around viewOrigin; 0 disables radius culling; [RU] если не ноль, рисуются только полигоны в пределах этого радиуса вокруг viewOrigin; 0 отключает отсечение по радиусу.
 * @return [EN] nothing; [RU] ничего.
 */
void idCollisionModelManagerLocal::DrawNodePolygons( cm_model_t *model, cm_node_t *node,
										   const idVec3 &origin, const idMat3 &axis,
										   const idVec3 &viewOrigin, const float radius ) {
	int i;					// [EN] axis loop counter used by the radius overlap test; [RU] счётчик осей в проверке пересечения с радиусом
	cm_polygon_t *p;		// [EN] current polygon pointer; [RU] указатель на текущий полигон
	cm_polygonRef_t *pref;	// [EN] iterator over polygon references in the current node; [RU] итератор по ссылкам на полигоны в текущем узле

	// [EN] Iteratively descend the tree; each iteration handles one node and either stops at a leaf or moves to one child (recursing only into children[1] when the view is near the splitting plane).
	// [RU] Итеративно спускаемся по дереву; каждая итерация обрабатывает один узел и либо останавливается на листе, либо переходит в одного потомка (рекурсивно обходя только children[1], когда точка обзора близка к секущей плоскости).
	while (1) {
		for ( pref = node->polygons; pref; pref = pref->next ) {
			p = pref->p;
			if ( radius ) {
				// polygon bounds should overlap with trace bounds
				// [RU] рамка полигона должна пересекаться с рамкой трассировки (боксом вокруг точки обзора)
				for ( i = 0; i < 3; i++ ) {
					if ( p->bounds[0][i] > viewOrigin[i] + radius ) {
						break;
					}
					if ( p->bounds[1][i] < viewOrigin[i] - radius ) {
						break;
					}
				}
				if ( i < 3 ) {
					continue;
				}
			}
			if ( p->checkcount == checkCount ) {
				continue;
			}
			// [EN] Contents mask filter: cm_contentsFlagByIndex maps the integer selected through cm_drawMask back to a CONTENTS_* bit.
			// [RU] Фильтр по маске содержимого: cm_contentsFlagByIndex преобразует целое значение из cm_drawMask обратно в бит CONTENTS_*.
			if ( !( p->contents & cm_contentsFlagByIndex[cm_drawMask.GetInteger()] ) ) {
				continue;
			}

			DrawPolygon( model, p, origin, axis, viewOrigin );
			p->checkcount = checkCount;
		}
		if ( node->planeType == -1 ) {
			break;
		}
		// [EN] Descend only into the half-space containing the view (with radius margin); if the view sphere crosses the plane, also recursively draw children[1] and continue iteratively with children[0].
		// [RU] Спускаемся только в полупространство, содержащее точку обзора (с запасом radius); если сфера обзора пересекает плоскость, дополнительно рекурсивно рисуем children[1] и продолжаем итеративно с children[0].
		if ( radius && viewOrigin[node->planeType] > node->planeDist + radius  ) {
			node = node->children[0];
		} else if ( radius && viewOrigin[node->planeType] < node->planeDist - radius  ) {
			node = node->children[1];
		} else {
			DrawNodePolygons( model, node->children[1], origin, axis, viewOrigin, radius );
			node = node->children[0];
		}
	}
}

/*
================
idCollisionModelManagerLocal::DrawModel
================
*/
/**
 * [EN] Public debug drawing entry point for a collision model identified by
 *      handle. It validates the handle, refreshes the cached draw color when
 *      cm_drawColor changed, transforms the view origin into model space, bumps
 *      the global checkCount so each polygon/edge is drawn once, and starts the
 *      node traversal.
 * [RU] Публичная точка входа отладочной отрисовки коллизионной модели по
 *      дескриптору handle. Проверяет дескриптор, обновляет кэш цвета при
 *      изменении cm_drawColor, переводит точку обзора в пространство модели,
 *      увеличивает глобальный checkCount (чтобы каждый полигон/ребро рисовались
 *      один раз) и запускает обход узлов.
 * @param handle [EN] collision model handle (index into the models array); [RU] дескриптор коллизионной модели (индекс в массиве models).
 * @param modelOrigin [EN] world-space translation of the model; [RU] перенос модели в мировых координатах.
 * @param modelAxis [EN] world-space orientation of the model; [RU] ориентация модели в мировых координатах.
 * @param viewOrigin [EN] world-space view position used for radius culling; [RU] позиция обзора в мировых координатах для отсечения по радиусу.
 * @param radius [EN] drawing radius around the view origin (0 disables radius culling); [RU] радиус отрисовки вокруг точки обзора (0 отключает отсечение по радиусу).
 * @return [EN] nothing; [RU] ничего.
 */
void idCollisionModelManagerLocal::DrawModel( cmHandle_t handle, const idVec3 &modelOrigin, const idMat3 &modelAxis,
					const idVec3 &viewOrigin, const float radius ) {

	cm_model_t *model;		// [EN] model addressed by handle; [RU] модель, выбранная по дескриптору
	idVec3 viewPos;			// [EN] view origin transformed into model-local space; [RU] точка обзора, преобразованная в локальное пространство модели

	// [EN] Handle validity check preserved verbatim from the original source; as written, the conjunction handle < 0 && handle >= numModels can never be true.
	// [RU] Проверка допустимости дескриптора сохранена дословно из исходного кода; в текущем виде условие handle < 0 && handle >= numModels никогда не истинно.
	if ( handle < 0 && handle >= numModels ) {
		return;
	}

	// [EN] Re-parse the color cvar only when it has been modified since the last call.
	// [RU] Заново разбираем cvar цвета только если он менялся с прошлого вызова.
	if ( cm_drawColor.IsModified() ) {
		sscanf( cm_drawColor.GetString(), "%f %f %f %f", &cm_color.x, &cm_color.y, &cm_color.z, &cm_color.w );
		cm_drawColor.ClearModified();
	}

	model = models[ handle ];
	// [EN] Convert the world-space view origin to model-local coordinates by undoing translation and rotation.
	// [RU] Переводим мировую точку обзора в локальные координаты модели, отменяя перенос и поворот.
	viewPos = (viewOrigin - modelOrigin) * modelAxis.Transpose();
	checkCount++;
	DrawNodePolygons( model, model->node, modelOrigin, modelAxis, viewPos, radius );
}

/*
===============================================================================

Speed test code

===============================================================================
*/
/*
===============================================================================

[RU] Код тестирования производительности (бенчмарк трассировок и вращений)

===============================================================================
*/

// [EN] Master switch: DebugOutput does nothing unless this is true.
// [RU] Главный переключатель: DebugOutput ничего не делает, пока он не включён.
static idCVar cm_testCollision(		"cm_testCollision",		"0",					CVAR_GAME | CVAR_BOOL,		"" );
// [EN] Enables the rotational part of the benchmark inside DebugOutput.
// [RU] Включает вращательную часть бенчмарка в DebugOutput.
static idCVar cm_testRotation(		"cm_testRotation",		"1",					CVAR_GAME | CVAR_BOOL,		"" );
// [EN] Collision model handle used by the benchmark traces.
// [RU] Дескриптор коллизионной модели, используемой в тестовых трассировках.
static idCVar cm_testModel(			"cm_testModel",			"0",					CVAR_GAME | CVAR_INTEGER,	"" );
// [EN] Number of traces per timed batch.
// [RU] Количество трассировок в одном измеряемом пакете.
static idCVar cm_testTimes(			"cm_testTimes",			"1000",					CVAR_GAME | CVAR_INTEGER,	"" );
// [EN] If true, all batch traces share the same randomly chosen direction/origin vector.
// [RU] Если true, все трассировки пакета используют один и тот же случайно выбранный вектор направления/начала.
static idCVar cm_testRandomMany(	"cm_testRandomMany",	"0",					CVAR_GAME | CVAR_BOOL,		"" );
// [EN] Trace start position string ("x y z") used when cm_testWalk is false.
// [RU] Строка начальной позиции трассировки ("x y z"), используется когда cm_testWalk выключен.
static idCVar cm_testOrigin(		"cm_testOrigin",		"0 0 0",				CVAR_GAME,					"" );
// [EN] One-shot flag: when true, accumulated benchmark statistics are reset and the flag is cleared.
// [RU] Одноразовый флаг: при true накопленная статистика бенчмарка сбрасывается, после чего флаг очищается.
static idCVar cm_testReset(			"cm_testReset",			"0",					CVAR_GAME | CVAR_BOOL,		"" );
// [EN] Bounds of the box trace model ("x0 y0 z0 x1 y1 z1") built with idTraceModel.
// [RU] Границы коробовой модели трассировки ("x0 y0 z0 x1 y1 z1") для idTraceModel.
static idCVar cm_testBox(			"cm_testBox",			"-16 -16 0 16 16 64",	CVAR_GAME,					"" );
// [EN] Rotation angles ("pitch yaw roll") applied to the box trace model axis.
// [RU] Углы поворота ("pitch yaw roll") для оси коробовой модели трассировки.
static idCVar cm_testBoxRotation(	"cm_testBoxRotation",	"0 0 0",				CVAR_GAME,					"" );
// [EN] If true, the benchmark start follows the supplied origin and writes it to cm_testOrigin.
// [RU] Если true, начало бенчмарка следует за переданным origin и записывается в cm_testOrigin.
static idCVar cm_testWalk(			"cm_testWalk",			"1",					CVAR_GAME | CVAR_BOOL,		"" );
// [EN] Scale used for random translation endpoints.
// [RU] Масштаб для случайных конечных точек перемещения.
static idCVar cm_testLength(		"cm_testLength",		"1024",					CVAR_GAME | CVAR_FLOAT,		"" );
// [EN] Scale used for the second random-vector generation feeding rotation origins.
// [RU] Масштаб второй генерации случайных векторов, задающих начала вращения.
static idCVar cm_testRadius(		"cm_testRadius",		"64",					CVAR_GAME | CVAR_FLOAT,		"" );
// [EN] Rotation angle in degrees used for the rotation benchmark.
// [RU] Угол вращения в градусах для теста вращения.
static idCVar cm_testAngle(			"cm_testAngle",			"60",					CVAR_GAME | CVAR_FLOAT,		"" );

// [EN] Accumulated timing statistics (in milliseconds) for translation and rotation benchmarks.
// [RU] Накопленная статистика времени (в миллисекундах) для тестов перемещения и вращения.
static int total_translation;			// [EN] sum of all translation batch times; [RU] сумма времени всех пакетов перемещения
static int min_translation = 999999;	// [EN] shortest observed translation batch time; [RU] минимальное наблюдённое время пакета перемещения
static int max_translation = -999999;	// [EN] longest observed translation batch time; [RU] максимальное наблюдённое время пакета перемещения
static int num_translation = 0;			// [EN] number of translation batches measured; [RU] число измеренных пакетов перемещения
static int total_rotation;				// [EN] sum of all rotation batch times; [RU] сумма времени всех пакетов вращения
static int min_rotation = 999999;		// [EN] shortest observed rotation batch time; [RU] минимальное наблюдённое время пакета вращения
static int max_rotation = -999999;		// [EN] longest observed rotation batch time; [RU] максимальное наблюдённое время пакета вращения
static int num_rotation = 0;			// [EN] number of rotation batches measured; [RU] число измеренных пакетов вращения
static idVec3 start;					// [EN] current trace start position for the benchmark; [RU] текущая начальная позиция трассировки для бенчмарка
static idVec3 *testend;					// [EN] heap array of generated endpoints/rotation origins (cm_testTimes entries); [RU] массив в куче для сгенерированных конечных точек/начал вращения (cm_testTimes элементов)

#include "../sys/sys_public.h"
// [EN] Provides platform declarations needed by the benchmark code below.
// [RU] Предоставляет платформенные объявления, необходимые коду бенчмарка ниже.

/**
 * [EN] Internal collision-detection performance test. When cm_testCollision is
 *      enabled it generates a batch of random translation endpoints, times
 *      cm_testTimes translations of a box trace model against cm_testModel,
 *      updates min/max/average statistics, then optionally repeats the process
 *      for rotations using cm_testAngle. Used for development benchmarking only;
 *      the origin parameter supplies the start position when cm_testWalk is set.
 * [RU] Внутренний тест производительности обнаружения столкновений. Если
 *      включён cm_testCollision, генерируется пакет случайных конечных точек,
 *      замеряются cm_testTimes перемещений коробовой модели трассировки против
 *      cm_testModel, обновляется статистика min/max/среднее, затем при
 *      необходимости аналогично замеряются вращения с углом cm_testAngle.
 *      Используется только для отладки производительности; параметр origin
 *      задаёт начальную позицию, когда включён cm_testWalk.
 * @param origin [EN] current world-space origin used as trace start when cm_testWalk is true; [RU] текущее мировое начало, используемое как старт трассировки при включённом cm_testWalk.
 * @return [EN] nothing; [RU] ничего.
 */
void idCollisionModelManagerLocal::DebugOutput( const idVec3 &origin ) {
	int i, k, t;			// [EN] i: axis/loop counter; k: batch element counter; t: measured batch time in milliseconds; [RU] i: счётчик осей/циклов; k: счётчик элементов пакета; t: измеренное время пакета в миллисекундах
	char buf[128];			// [EN] formatted batch-size prefix printed in statistics lines; [RU] форматированный префикс размера пакета для строк статистики
	idVec3 end;				// [EN] temporary endpoint position; [RU] временная конечная позиция
	idAngles boxAngles;		// [EN] parsed rotation angles of the box trace model; [RU] разобранные углы поворота коробовой модели трассировки
	idMat3 modelAxis, boxAxis;	// [EN] modelAxis: fixed identity model orientation; boxAxis: trace model rotation matrix; [RU] modelAxis: фиксированная единичная ориентация модели; boxAxis: матрица поворота модели трассировки
	idBounds bounds;		// [EN] bounds of the box trace model; [RU] границы коробовой модели трассировки
	trace_t trace;			// [EN] trace result filled by each benchmark call (contents not inspected); [RU] результат трассировки, заполняемый каждым вызовом теста (содержимое не анализируется)

	if ( !cm_testCollision.GetBool() ) {
		return;
	}

	testend = (idVec3 *) Mem_Alloc( cm_testTimes.GetInteger() * sizeof(idVec3 ) );

	// [EN] Reset statistics when the one-shot reset flag is set or, in walk mode, because the original condition !start.Compare(start) is always true.
	// [RU] Сбрасываем статистику по одноразовому флагу сброса или, в режиме walk, поскольку исходное условие !start.Compare(start) всегда истинно.
	if ( cm_testReset.GetBool() || ( cm_testWalk.GetBool() && !start.Compare( start ) ) ) {
		total_translation = total_rotation = 0;
		min_translation = min_rotation = 999999;
		max_translation = max_rotation = -999999;
		num_translation = num_rotation = 0;
		cm_testReset.SetBool( false );
	}

	// [EN] Choose the start position: either follow origin (walk mode) and mirror it into cm_testOrigin, or parse cm_testOrigin.
	// [RU] Выбираем начальную позицию: либо следуем за origin (режим walk) с записью в cm_testOrigin, либо разбираем cm_testOrigin.
	if ( cm_testWalk.GetBool() ) {
		start = origin;
		cm_testOrigin.SetString( va( "%1.2f %1.2f %1.2f", start[0], start[1], start[2] ) );
	} else {
		sscanf( cm_testOrigin.GetString(), "%f %f %f", &start[0], &start[1], &start[2] );
	}

	// [EN] Parse the box bounds and box rotation cvars, build the box axis, and use an identity model axis.
	// [RU] Разбираем cvar-ы границ и поворота коробки, строим ось коробки и используем единичную ось модели.
	sscanf( cm_testBox.GetString(), "%f %f %f %f %f %f", &bounds[0][0], &bounds[0][1], &bounds[0][2],
										&bounds[1][0], &bounds[1][1], &bounds[1][2] );
	sscanf( cm_testBoxRotation.GetString(), "%f %f %f", &boxAngles[0], &boxAngles[1], &boxAngles[2] );
	boxAxis = boxAngles.ToMat3();
	modelAxis.Identity();

	idTraceModel itm( bounds );	// [EN] box-shaped trace model constructed from the parsed bounds; [RU] коробовая модель трассировки, построенная по разобранным границам
	idRandom random( 0 );		// [EN] deterministic random generator with fixed seed 0; [RU] детерминированный генератор случайных чисел с фиксированным зерном 0
	idTimer timer;				// [EN] timer used to measure each benchmark batch; [RU] таймер для измерения каждого пакета бенчмарка

	// [EN] Generate translation endpoints: either one random endpoint copied to the whole batch, or an independent random endpoint per batch entry.
	// [RU] Генерируем конечные точки перемещения: либо одна случайная точка, копируемая на весь пакет, либо независимая случайная точка для каждого элемента пакета.
	if ( cm_testRandomMany.GetBool() ) {
		// if many traces in one random direction
		// [RU] если много трассировок в одном случайном направлении
		for ( i = 0; i < 3; i++ ) {
			testend[0][i] = start[i] + random.CRandomFloat() * cm_testLength.GetFloat();
		}
		for ( k = 1; k < cm_testTimes.GetInteger(); k++ ) {
			testend[k] = testend[0];
		}
	} else {
		// many traces each in a different random direction
		// [RU] много трассировок, каждая в своём случайном направлении
		for ( k = 0; k < cm_testTimes.GetInteger(); k++ ) {
			for ( i = 0; i < 3; i++ ) {
				testend[k][i] = start[i] + random.CRandomFloat() * cm_testLength.GetFloat();
			}
		}
	}

	// translational collision detection
	// [RU] обнаружение столкновений при поступательном перемещении
	timer.Clear();
	timer.Start();
	for ( i = 0; i < cm_testTimes.GetInteger(); i++ ) {
		// [EN] Trace the box model from start to each generated endpoint against contents SOLID|PLAYERCLIP.
		// [RU] Трассируем коробовую модель от start до каждой сгенерированной конечной точки против содержимого SOLID|PLAYERCLIP.
		Translation( &trace, start, testend[i], &itm, boxAxis, CONTENTS_SOLID|CONTENTS_PLAYERCLIP, cm_testModel.GetInteger(), vec3_origin, modelAxis );
	}
	timer.Stop();
	t = timer.Milliseconds();
	// [EN] Update min/max/sum/count statistics and report the batch time and average.
	// [RU] Обновляем статистику min/max/сумма/количество и выводим время пакета и среднее.
	if ( t < min_translation ) min_translation = t;
	if ( t > max_translation ) max_translation = t;
	num_translation++;
	total_translation += t;
	// [EN] Format the batch size: values over 9999 are shown as thousands with a 'K' suffix.
	// [RU] Форматируем размер пакета: значения больше 9999 показываются в тысячах с суффиксом 'K'.
	if ( cm_testTimes.GetInteger() > 9999 ) {
		sprintf( buf, "%3dK", (int ) ( cm_testTimes.GetInteger() / 1000 ) );
	} else {
		sprintf( buf, "%4d", cm_testTimes.GetInteger() );
	}
	common->Printf("%s translations: %4d milliseconds, (min = %d, max = %d, av = %1.1f)\n", buf, t, min_translation, max_translation, (float) total_translation / num_translation );

	// [EN] Regenerate testend[] using cm_testRadius; these vectors become rotation origins for the rotation test below.
	// [RU] Заново генерируем testend[] с использованием cm_testRadius; эти векторы становятся началами вращения для теста вращения ниже.
	if ( cm_testRandomMany.GetBool() ) {
		// if many traces in one random direction
		// [RU] если много трассировок в одном случайном направлении
		for ( i = 0; i < 3; i++ ) {
			testend[0][i] = start[i] + random.CRandomFloat() * cm_testRadius.GetFloat();
		}
		for ( k = 1; k < cm_testTimes.GetInteger(); k++ ) {
			testend[k] = testend[0];
		}
	} else {
		// many traces each in a different random direction
		// [RU] много трассировок, каждая в своём случайном направлении
		for ( k = 0; k < cm_testTimes.GetInteger(); k++ ) {
			for ( i = 0; i < 3; i++ ) {
				testend[k][i] = start[i] + random.CRandomFloat() * cm_testRadius.GetFloat();
			}
		}
	}

	if ( cm_testRotation.GetBool() ) {
		// rotational collision detection
		// [RU] обнаружение столкновений при вращении
		// [EN] Pick one random normalized rotation axis and a rotation of cm_testAngle degrees around it.
		// [RU] Выбираем одну случайную нормализованную ось вращения и вращение на cm_testAngle градусов вокруг неё.
		idVec3 vec( random.CRandomFloat(), random.CRandomFloat(), random.RandomFloat() );	// [EN] random axis candidate, normalized before use; [RU] случайный кандидат оси вращения, нормализуется перед использованием
		vec.Normalize();
		idRotation rotation( vec3_origin, vec, cm_testAngle.GetFloat() );	// [EN] rotation by cm_testAngle degrees around vec through the origin; [RU] вращение на cm_testAngle градусов вокруг vec через начало координат

		timer.Clear();
		timer.Start();
		for ( i = 0; i < cm_testTimes.GetInteger(); i++ ) {
			// [EN] Rotate around the current testend[i] origin; the same axis and angle are reused for every iteration.
			// [RU] Вращаем вокруг текущего начала testend[i]; одна и та же ось и угол используются на каждой итерации.
			rotation.SetOrigin( testend[i] );
			Rotation( &trace, start, rotation, &itm, boxAxis, CONTENTS_SOLID|CONTENTS_PLAYERCLIP, cm_testModel.GetInteger(), vec3_origin, modelAxis );
		}
		timer.Stop();
		t = timer.Milliseconds();
		// [EN] Update rotation statistics and print the same style of report as for translations.
		// [RU] Обновляем статистику вращений и выводим отчёт в том же стиле, что и для перемещений.
		if ( t < min_rotation ) min_rotation = t;
		if ( t > max_rotation ) max_rotation = t;
		num_rotation++;
		total_rotation += t;
		if ( cm_testTimes.GetInteger() > 9999 ) {
			sprintf( buf, "%3dK", (int ) ( cm_testTimes.GetInteger() / 1000 ) );
		} else {
			sprintf( buf, "%4d", cm_testTimes.GetInteger() );
		}
		common->Printf("%s rotation: %4d milliseconds, (min = %d, max = %d, av = %1.1f)\n", buf, t, min_rotation, max_rotation, (float) total_rotation / num_rotation );
	}

	// [EN] Release the temporary endpoint array and clear the pointer.
	// [RU] Освобождаем временный массив точек и обнуляем указатель.
	Mem_Free( testend );
	testend = NULL;
}
