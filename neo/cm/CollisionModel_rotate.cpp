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

	[EN] File overview: rotational collision detection for the collision model
	     manager. It answers the question: "if a trace model (trm) or a single
	     point rotates around an arbitrary axis, what is the first polygon or
	     brush it hits?" The main entry point is Rotation(), which splits
	     rotations of 180 degrees or more into smaller steps and calls
	     Rotation180(). Rotation180() sweeps the trace model along its rotation
	     and:
	       - builds all work data (rotation axis, origin, heart plane, bounds);
	       - tests trm vertices, trm edges and model vertices against polygons;
	       - fills a trace_t result (fraction, contact point, normal, ...).
	     All trigonometric equations are solved for r = tan(angle / 2), because
	     sin(angle) and cos(angle) become simple rational functions of r:
	     sin = 2r/(1+r^2), cos = (1-r^2)/(1+r^2). This avoids atan/acos and
	     turns each intersection condition into a quadratic equation in r.

	[RU] Обзор файла: обнаружение столкновений при вращении для менеджера
	     коллизионных моделей. Файл отвечает на вопрос: «какую первую грань
	     (полигон) или браш заденет модель трассировки (trace model, trm) или
	     отдельная точка, если вращать её вокруг произвольной оси?» Главная
	     точка входа — Rotation(): она разбивает повороты на 180 градусов и
	     больше на меньшие шаги и вызывает Rotation180(). Rotation180()
	     «проворачивает» модель трассировки и:
	       - строит рабочие данные (ось и центр вращения, «сердечную»
	         плоскость, габариты);
	       - проверяет вершины и рёбра trm и вершины модели против полигонов;
	       - заполняет результат trace_t (долю поворота, точку контакта,
	         нормаль и т.д.).
	     Все тригонометрические уравнения решаются относительно r = tan(угол/2),
	     потому что sin и cos выражаются через r рационально:
	     sin = 2r/(1+r^2), cos = (1-r^2)/(1+r^2). Это избавляет от atan/acos
	     и превращает условие пересечения в квадратное уравнение относительно r.

	[EN] Glossary / terms used below:
	     - trace model (trm): a simple convex shape (box, cylinder, capsule,
	       convex hull) used as the moving collision volume; a NULL trm means
	       an optimized point trace;
	     - collision model: precomputed geometry of a map/entity (polygons,
	       edges, vertices, brushes) stored in an axial BSP tree;
	     - polygon: one convex planar face of the collision model; signed edge
	       numbers encode edge direction for winding/sidedness tests;
	     - brush: a convex solid defined by planes;
	     - Pluecker coordinates (idPluecker): 6 numbers describing a 3D line;
	       PermutedInnerProduct() gives the relative side/orientation of two
	       lines and is zero when they intersect;
	     - tanHalfAngle: tan(angle/2) of the currently tested rotation angle;
	       the engine searches for the smallest tangent (earliest angle);
	     - tw->maxTan: best (smallest positive tangent found so far); it plays
	       the role of "fraction" for rotations (smaller = earlier collision);
	     - heart plane: plane perpendicular to the rotation axis through the
	       trace start; rotation keeps the axial coordinate constant, so
	       polygons too far along the axis can be skipped;
	     - checkCount: global query counter; objects store it in checkcount to
	       avoid testing the same polygon/edge/vertex twice in one query;
	     - CONTACT_TRMVERTEX / CONTACT_EDGE / CONTACT_MODELVERTEX: contact
	       types telling which feature (trm vertex, polygon edge, model vertex)
	       caused the hit.

	[RU] Термины и словарик:
	     - модель трассировки (trm): простая выпуклая форма (коробка,
	       цилиндр, капсула, выпуклая оболочка), которой проверяют столкновения;
	       trm == NULL означает оптимизированную трассировку одной точки;
	     - коллизионная модель: заранее построенная геометрия карты/сущности
	       (полигоны, рёбра, вершины, браши) в осевом BSP-дереве;
	     - полигон: одна выпуклая плоская грань коллизионной модели; знак
	       номера ребра кодирует его направление для обхода и проверки сторон;
	     - браш: выпуклое твёрдое тело, заданное плоскостями;
	     - координаты Плюккера (idPluecker): 6 чисел, задающих прямую в 3D;
	       PermutedInnerProduct() даёт взаимное положение двух прямых и равен
	       нулю, когда они пересекаются;
	     - tanHalfAngle: тангенс половины проверяемого угла поворота; движок
	       ищет наименьший тангенс, то есть самый ранний угол столкновения;
	     - tw->maxTan: лучший (наименьший положительный) найденный тангенс;
	       для вращений он играет роль «доли» (меньше — раньше столкновение);
	     - сердечная плоскость (heart plane): плоскость через начало
	       трассировки перпендикулярно оси вращения; при вращении осевая
	       координата не меняется, поэтому далёкие по оси полигоны можно
	       пропускать;
	     - checkCount: глобальный счётчик запросов; объекты хранят его в
	       checkcount, чтобы не проверять один полигон/ребро/вершину дважды;
	     - CONTACT_TRMVERTEX / CONTACT_EDGE / CONTACT_MODELVERTEX: типы
	       контакта, показывающие, какая особенность геометрии дала попадание
	       (вершина trm, ребро полигона, вершина модели).

===============================================================================
*/
#include "../idlib/precompiled.h"
#pragma hdrstop

#include "CollisionModel_local.h"

/*
===============================================================================

	[RU] Обнаружение столкновений при вращательном движении

===============================================================================
*/
/*
===============================================================================

Collision detection for rotational motion

===============================================================================
*/

// [EN] CM_PL_RANGE_EPSILON: small tolerance (1e-4) added to Pluecker/plane checks so round-off errors in "is the point/edge inside the epsilon range" comparisons do not cause missed or flickering contacts. It is also added to CM_CLIP_EPSILON when building the epsilon-expanded polygon edge.
// [RU] CM_PL_RANGE_EPSILON: малый допуск (1e-4), добавляемый в проверки Плюккера/плоскостей, чтобы погрешность округления в сравнениях «попала ли точка/ребро в эпсилон-диапазон» не приводила к пропущенным или мерцающим контактам. Также прибавляется к CM_CLIP_EPSILON при построении эпсилон-расширенного ребра полигона.
// epsilon for round-off errors in epsilon calculations
#define CM_PL_RANGE_EPSILON			1e-4f
// [EN] ROTATION_AXIS_EPSILON: if a collision point is closer than this distance (a quarter of CM_CLIP_EPSILON, in world units) to the rotation axis, the contact is ignored: a point on the axis does not move during rotation, so such a "collision" would block rotation forever (e.g. a vertex lying on a hinge axis). Vertices this close to the axis are also marked unused in Rotation180.
// [RU] ROTATION_AXIS_EPSILON: если точка столкновения ближе этого расстояния (четверть CM_CLIP_EPSILON, в мировых юнитах) к оси вращения, контакт игнорируется: точка на оси при вращении не движется, и такое «столкновение» навсегда заблокировало бы поворот (например, вершина, лежащая на оси шарнира). Вершины, находящиеся так близко к оси, в Rotation180 также помечаются неиспользуемыми.
// if the collision point is this close to the rotation axis it is not considered a collision
#define ROTATION_AXIS_EPSILON		(CM_CLIP_EPSILON*0.25f)


/*
================
CM_RotatePoint

  rotates a point about an arbitrary axis using the tangent of half the rotation angle
================
*/
/*
===================
[EN] CM_RotatePoint: rotates a single point around an arbitrary axis through origin using only the tangent of half the rotation angle. The vector from origin to point is split into a part parallel to the axis (proj, unchanged by rotation) and a perpendicular part (v1). v2 = axis x v1 is the same perpendicular vector turned by 90 degrees, so the rotated point is v1*cos - v2*sin + proj + origin. The engine avoids sin()/cos() calls by rebuilding them from r = tanHalfAngle. Used by RotatePointThroughEpsilonPlane to obtain the collision point at the found angle.
[RU] CM_RotatePoint: поворачивает одну точку вокруг произвольной оси, проходящей через origin, используя только тангенс половины угла поворота. Вектор из origin в point раскладывается на часть вдоль оси (proj, при вращении не меняется) и перпендикулярную часть (v1). v2 = axis x v1 — та же перпендикулярная часть, повёрнутая на 90 градусов, поэтому повёрнутая точка равна v1*cos - v2*sin + proj + origin. Движок обходится без вызовов sin()/cos(), восстанавливая их из r = tanHalfAngle. Используется в RotatePointThroughEpsilonPlane для получения точки столкновения на найденном угле.
@param point [EN] In/out: point to rotate; on return its new rotated position. [RU] Вход/выход: точка для поворота; после вызова — её новое положение.
@param origin [EN] A point on the rotation axis (world or model units). [RU] Точка на оси вращения (мировые или модельные юниты).
@param axis [EN] Normalized rotation axis direction. [RU] Нормализованное направление оси вращения.
@param tanHalfAngle [EN] tan(angle/2) in radians, signed (sign selects rotation direction). [RU] tan(угол/2) в радианах, со знаком (знак задаёт направление поворота).
@return [EN] Nothing; point is modified in place. [RU] Ничего; point изменяется на месте.
===================
*/
void CM_RotatePoint( idVec3 &point, const idVec3 &origin, const idVec3 &axis, const float tanHalfAngle ) {
	// [EN] t = tanHalfAngle^2; d = 1/(1+t) common denominator; s = sin(angle); c = cos(angle). Stored in double to reduce round-off error.
	// [RU] t = tanHalfAngle^2; d = 1/(1+t) общий знаменатель; s = sin(угла); c = cos(угла). Хранятся в double для меньшей погрешности округления.
	double d, t, s, c;
	// [EN] proj = part of (point-origin) parallel to axis; v1 = perpendicular part; v2 = axis x v1 (perpendicular part rotated 90 degrees in the rotation direction).
	// [RU] proj — часть (point-origin) вдоль оси; v1 — перпендикулярная часть; v2 = axis x v1 (перпендикулярная часть, повёрнутая на 90 градусов в сторону вращения).
	idVec3 proj, v1, v2;

	// [EN] Move the point into a coordinate system centered on the rotation origin, then split it relative to the axis.
	// [RU] Переносим точку в систему координат с центром в origin вращения, затем раскладываем её относительно оси.
	point -= origin;
	proj = axis * ( point * axis );
	v1 = point - proj;
	v2 = axis.Cross( v1 );

	// r = tan( a / 2 );
	// sin(a) = 2*r/(1+r*r);
	// cos(a) = (1-r*r)/(1+r*r);
	// [RU] r = tan(a/2); sin(a) = 2*r/(1+r*r); cos(a) = (1-r*r)/(1+r*r) — так синус и косинус угла выражаются через тангенс половины угла (перевод комментария выше).
	t = tanHalfAngle * tanHalfAngle;
	d = 1.0f / ( 1.0f + t );
	s = 2.0f * tanHalfAngle * d;
	c = ( 1.0f - t ) * d;

	// [EN] Rebuild the rotated point: perpendicular part * cos minus (axis x perpendicular) * sin, plus the unchanged axial part and origin. For axis +Z, positive tanHalfAngle sends +X toward -Y, which matches the rotation convention of idRotation.
	// [RU] Собираем повёрнутую точку: перпендикулярная часть * cos минус (ось x перпендикуляр) * sin, плюс неизменная осевая часть и origin. Для оси +Z положительный tanHalfAngle уводит +X к -Y, что совпадает с соглашением о повороте в idRotation.
	point = v1 * c - v2 * s + proj + origin;
}

/*
================
CM_RotateEdge

  rotates an edge about an arbitrary axis using the tangent of half the rotation angle
================
*/
/*
===================
[EN] CM_RotateEdge: rotates both endpoints (start and end) of an edge around the same arbitrary axis through origin, using tan(angle/2). Unlike CM_RotatePoint, the sine/cosine coefficients are computed once and reused for both endpoints; each endpoint is moved relative to origin, split into axial (proj) and perpendicular (v1) parts, and rebuilt as v1*cos - v2*sin + proj + origin. Since both endpoints rotate by the same angle, the edge stays straight. Used by CollisionBetweenEdgeBounds to place the rotating trm edge at the candidate collision angle.
[RU] CM_RotateEdge: поворачивает оба конца (start и end) ребра вокруг одной и той же произвольной оси через origin, используя tan(угол/2). В отличие от CM_RotatePoint, коэффициенты синуса/косинуса считаются один раз и переиспользуются для обоих концов; каждый конец переносится относительно origin, раскладывается на осевую (proj) и перпендикулярную (v1) части и собирается как v1*cos - v2*sin + proj + origin. Так как оба конца поворачиваются на один угол, ребро остаётся прямым. Используется в CollisionBetweenEdgeBounds для установки вращающегося ребра trm в положение на проверяемом угле столкновения.
@param start [EN] In/out: first endpoint of the edge. [RU] Вход/выход: первый конец ребра.
@param end [EN] In/out: second endpoint of the edge. [RU] Вход/выход: второй конец ребра.
@param origin [EN] Point on the rotation axis. [RU] Точка на оси вращения.
@param axis [EN] Normalized rotation axis. [RU] Нормализованная ось вращения.
@param tanHalfAngle [EN] tan(angle/2) in radians with sign giving direction. [RU] tan(угол/2) в радианах; знак задаёт направление.
@return [EN] Nothing; start and end are modified in place. [RU] Ничего; start и end изменяются на месте.
===================
*/
void CM_RotateEdge( idVec3 &start, idVec3 &end, const idVec3 &origin, const idVec3 &axis, const float tanHalfAngle ) {
	// [EN] t = tanHalfAngle^2; d = 1/(1+t); s = sin(angle); c = cos(angle), shared by both endpoints.
	// [RU] t = tanHalfAngle^2; d = 1/(1+t); s = sin(угла); c = cos(угла) — общие для обоих концов.
	double d, t, s, c;
	// [EN] Scratch vectors reused for each endpoint: proj = axial component, v1 = perpendicular component, v2 = axis x v1.
	// [RU] Временные векторы, переиспользуемые для каждого конца: proj — осевая составляющая, v1 — перпендикулярная, v2 = axis x v1.
	idVec3 proj, v1, v2;

	// r = tan( a / 2 );
	// sin(a) = 2*r/(1+r*r);
	// cos(a) = (1-r*r)/(1+r*r);
	// [RU] r = tan(a/2); sin(a) = 2*r/(1+r*r); cos(a) = (1-r*r)/(1+r*r) — перевод комментария выше.
	t = tanHalfAngle * tanHalfAngle;
	d = 1.0f / ( 1.0f + t );
	s = 2.0f * tanHalfAngle * d;
	c = ( 1.0f - t ) * d;

	// [EN] Rotate the first endpoint start around origin.
	// [RU] Поворачиваем первый конец start вокруг origin.
	start -= origin;
	proj = axis * ( start * axis );
	v1 = start - proj;
	v2 = axis.Cross( v1 );
	// [EN] New position of the first endpoint (see CM_RotatePoint for the formula).
	// [RU] Новая позиция первого конца (формула — см. CM_RotatePoint).
	start = v1 * c - v2 * s + proj + origin;

	// [EN] Rotate the second endpoint end exactly the same way (reusing proj/v1/v2 scratch vectors).
	// [RU] Поворачиваем второй конец end точно так же (переиспользуя временные векторы proj/v1/v2).
	end -= origin;
	proj = axis * ( end * axis );
	v1 = end - proj;
	v2 = axis.Cross( v1 );
	end = v1 * c - v2 * s + proj + origin;
}

/*
================
idCollisionModelManagerLocal::CollisionBetweenEdgeBounds

  verifies if the collision of two edges occurs between the edge bounds
  also calculates the collision point and collision plane normal if the collision occurs between the bounds
================
*/
/*
===================
[EN] CollisionBetweenEdgeBounds: checks whether two finite edges intersect at a given rotation angle and, if so, computes the intersection point and collision normal. The first edge va-vb is the rotating trace-model edge: if tanHalfAngle is non-zero it is first rotated around tw->origin/tw->axis by that angle (CM_RotateEdge), otherwise it is used at its original position. The second edge vc-vd is static. Two Pluecker sign tests (the rotated edge line vs. rays through vc and vd, and the static edge line vs. rays through at and bt, both rays along dir) verify that the infinite lines cross inside the segments, then the exact intersection point is interpolated on at-bt and the normal is cross(rotated edge, static edge). Returns int used as bool.
[RU] CollisionBetweenEdgeBounds: проверяет, пересекаются ли два конечных ребра на заданном угле поворота, и, если да, вычисляет точку пересечения и нормаль столкновения. Первое ребро va-vb — вращающееся ребро модели трассировки: при ненулевом tanHalfAngle оно сначала поворачивается вокруг tw->origin/tw->axis на этот угол (CM_RotateEdge), иначе берётся в исходном положении. Второе ребро vc-vd неподвижно. Две проверки знаков Плюккера (прямая повёрнутого ребра против лучей через vc и vd и прямая неподвижного ребра против лучей через at и bt вдоль dir) убеждаются, что бесконечные прямые пересекаются внутри отрезков, затем точка пересечения точно интерполируется на at-bt, а нормаль равна cross(повёрнутое ребро, неподвижное ребро). Возвращает int, используемый как bool.
@param tw [EN] Collision work structure; uses tw->origin, tw->axis and the sign of tw->angle. [RU] Рабочая структура; использует tw->origin, tw->axis и знак tw->angle.
@param va [EN] First endpoint of the rotating edge at angle 0. [RU] Первый конец вращающегося ребра при угле 0.
@param vb [EN] Second endpoint of the rotating edge at angle 0. [RU] Второй конец вращающегося ребра при угле 0.
@param vc [EN] First endpoint of the static polygon edge. [RU] Первый конец неподвижного ребра полигона.
@param vd [EN] Second endpoint of the static polygon edge. [RU] Второй конец неподвижного ребра полигона.
@param tanHalfAngle [EN] tan(angle/2) to rotate va-vb to; 0 means use the edge as-is. [RU] tan(угол/2), на который поворачивается va-vb; 0 — использовать ребро как есть.
@param collisionPoint [EN] Output: intersection point (interpolated on the rotated edge at-bt). [RU] Выход: точка пересечения (интерполируется на повёрнутом ребре at-bt).
@param collisionNormal [EN] Output: normal of the collision plane = (bt-at) x (vd-vc), not normalized here. [RU] Выход: нормаль плоскости столкновения = (bt-at) x (vd-vc), здесь не нормализуется.
@return [EN] 1 (true) if the collision happens inside both edge bounds, 0 (false) otherwise. [RU] 1 (true), если столкновение произошло внутри обоих рёбер, иначе 0 (false).
===================
*/
int idCollisionModelManagerLocal::CollisionBetweenEdgeBounds( cm_traceWork_t *tw, const idVec3 &va, const idVec3 &vb,
												   const idVec3 &vc, const idVec3 &vd, float tanHalfAngle,
												   idVec3 &collisionPoint, idVec3 &collisionNormal ) {
	// [EN] d1, d2 = signed Pluecker side values (or line offsets) used to test straddling; d = plane offset of vc along dir1, later reused for other sums. All are floats in world/model units (or Pluecker products).
	// [RU] d1, d2 — знаковые значения сторон Плюккера (или смещения прямых) для проверки пересечения; d — смещение плоскости через vc вдоль dir1, позже переиспользуется для других сумм. Все float в мировых/модельных юнитах (или произведения Плюккера).
	float d1, d2, d;
	// [EN] at, bt = working copies of the rotating edge endpoints after rotation; dir1, dir2 = tangential motion directions of the two endpoints around the axis ((p-origin) x axis); dir = chosen ray direction shared by both "static edge vs endpoint rays" tests.
	// [RU] at, bt — рабочие копии концов вращающегося ребра после поворота; dir1, dir2 — касательные направления движения концов вокруг оси ((p-origin) x axis); dir — выбранное направление луча для обеих проверок «неподвижное ребро против лучей из концов».
	idVec3 at, bt, dir, dir1, dir2;
	// [EN] pl1, pl2 = Pluecker coordinates of the two lines used in each side test (rebuilt several times with FromLine/FromRay).
	// [RU] pl1, pl2 — координаты Плюккера двух прямых в каждой проверке сторон (несколько раз перестраиваются через FromLine/FromRay).
	idPluecker	pl1, pl2;

	// [EN] Work on copies at/bt so the caller's endpoints are untouched; if a candidate tangent is given, rotate the edge into that position.
	// [RU] Работаем с копиями at/bt, чтобы не менять концы вызывающего кода; если задан тангенс, поворачиваем ребро в это положение.
	at = va;
	bt = vb;
	if ( tanHalfAngle != 0.0f ) {
		CM_RotateEdge( at, bt, tw->origin, tw->axis, tanHalfAngle );
	}

	// [EN] Direction of motion of the edge endpoints around the axis: tangent = (p - origin) x axis. Use the direction of the endpoint that is farther from the axis (larger |dir1|^2 vs |dir2|^2), and reverse it when the total rotation angle is negative. This single direction approximates the ray along which the rotating edge sweeps during the tiny angle around the collision.
	// [RU] Направление движения концов ребра вокруг оси: касательная = (p - origin) x axis. Берём направление конца, более далёкого от оси (сравнение |dir1|^2 и |dir2|^2), и разворачиваем его при отрицательном полном угле поворота. Это одно направление приближает луч, вдоль которого вращающееся ребро движется за малый угол около столкновения.
	dir1 = (at - tw->origin).Cross( tw->axis );
	dir2 = (bt - tw->origin).Cross( tw->axis );
	if ( dir1 * dir1 > dir2 * dir2 ) {
		dir = dir1;
	}
	else {
		dir = dir2;
	}
	if ( tw->angle < 0.0f ) {
		dir = -dir;
	}

	// [EN] First bound test: line of the rotated edge at-bt vs. rays starting at vc and vd along dir. The permuted inner products d1, d2 have the same strict sign when both static endpoints lie on the same side of the first line, so the segments cannot cross -> return false. Zero values are allowed to continue (original strict > / < comparisons).
	// [RU] Первая проверка границ: прямая повёрнутого ребра at-bt против лучей из vc и vd вдоль dir. Переставленные скалярные произведения d1, d2 имеют одинаковый строгий знак, когда оба конца неподвижного ребра лежат по одну сторону от первой прямой, значит отрезки не пересекаются -> false. Нулевые значения не отсекаются (в оригинале строгие сравнения > и <).
	pl1.FromLine( at, bt );
	pl2.FromRay( vc, dir );
	d1 = pl1.PermutedInnerProduct( pl2 );
	pl2.FromRay( vd, dir );
	d2 = pl1.PermutedInnerProduct( pl2 );
	if ( ( d1 > 0.0f && d2 > 0.0f ) || ( d1 < 0.0f && d2 < 0.0f ) ) {
		return false;
	}

	// [EN] Second bound test, reversed: line of the static edge vc-vd vs. rays from at and bt along dir. Same logic catches intersections that would lie outside the rotated edge segment.
	// [RU] Вторая проверка границ, обратная: прямая неподвижного ребра vc-vd против лучей из at и bt вдоль dir. Та же логика отсекает пересечения, лежащие за пределами повёрнутого отрезка.
	pl1.FromLine( vc, vd );
	pl2.FromRay( at, dir );
	d1 = pl1.PermutedInnerProduct( pl2 );
	pl2.FromRay( bt, dir );
	d2 = pl1.PermutedInnerProduct( pl2 );
	if ( ( d1 > 0.0f && d2 > 0.0f ) || ( d1 < 0.0f && d2 < 0.0f ) ) {
		return false;
	}

	// [EN] Intersection point of lines at-bt and vc-vd: dir1 = (vd-vc) x dir is the normal of the plane containing vc, vd and parallel to dir; d = dir1·vc; the signed offsets d1, d2 of at and bt from that plane give the interpolation parameter d1/(d1-d2) along at->bt. If d1 == d2 the lines are parallel/coincident (or both endpoints lie in the plane) -> no single intersection point, return false.
	// [RU] Точка пересечения прямых at-bt и vc-vd: dir1 = (vd-vc) x dir — нормаль плоскости, содержащей vc, vd и параллельной dir; d = dir1·vc; знаковые смещения d1, d2 точек at и bt от этой плоскости дают параметр интерполяции d1/(d1-d2) вдоль at->bt. Если d1 == d2, прямые параллельны/совпадают (или оба конца лежат в плоскости) -> единственной точки пересечения нет, возвращаем false.
	// collision point on the edge at-bt
	// [RU] точка столкновения на ребре at-bt
	dir1 = (vd - vc).Cross( dir );
	d = dir1 * vc;
	d1 = dir1 * at - d;
	d2 = dir1 * bt - d;
	if ( d1 == d2 ) {
		return false;
	}
	collisionPoint = at + ( d1 / (d1 - d2) ) * ( bt - at );

	// [EN] Cross(bt-at, vd-vc) stores (bt-at) x (vd-vc): the normal of the plane containing both edges, computed from the already rotated endpoints at/bt.
	// [RU] Cross(bt-at, vd-vc) записывает (bt-at) x (vd-vc): нормаль плоскости, содержащей оба ребра, вычисленная по уже повёрнутым концам at/bt.
	// normal is cross product of the rotated edge va-vb and the edge vc-vd
	// [RU] нормаль — векторное произведение повёрнутого ребра va-vb (сейчас at-bt) и ребра vc-vd
	collisionNormal.Cross( bt-at, vd-vc );

	return true;
}

/*
================
idCollisionModelManagerLocal::RotateEdgeThroughEdge

  calculates the tangent of half the rotation angle at which the edges collide
================
*/
/*
===================
[EN] RotateEdgeThroughEdge: calculates the tangent r = tan(angle/2) of the rotation angle at which the rotating line pl1 (a trm edge already transformed into the frame where the rotation axis is the z-axis, tw->matrix) intersects the static polygon edge vc-vd (given in model space). It solves v2*cos(t) + v1*sin(t) + v0 = 0 for r using the quadratic (v0-v2)*r^2 + 2*v1*r + (v0+v2) = 0. tanHalfAngle is initialized to tw->maxTan (current best) and lowered to the smallest root >= minTan; for a negative tw->angle roots are negated before filtering and the chosen tangent is negated at the end. Returns int used as bool: false only when there is no real root at all (degenerate/negative discriminant); true even if no root was better than tw->maxTan.
[RU] RotateEdgeThroughEdge: вычисляет тангенс r = tan(угол/2) угла поворота, при котором вращающаяся прямая pl1 (ребро trm, уже переведённое в систему координат, где ось вращения — z, через tw->matrix) пересекает неподвижное ребро полигона vc-vd (в пространстве модели). Решает v2*cos(t) + v1*sin(t) + v0 = 0 относительно r через квадратное уравнение (v0-v2)*r^2 + 2*v1*r + (v0+v2) = 0. tanHalfAngle инициализируется tw->maxTan (текущий лучший результат) и уменьшается до наименьшего корня >= minTan; при отрицательном tw->angle корни сначала меняют знак, а в конце знак выбранного тангенса восстанавливается. Возвращает int как bool: false только при отсутствии действительных корней (вырожденный случай/отрицательный дискриминант); true, даже если ни один корень не улучшил tw->maxTan.
@param tw [EN] Collision work structure; uses tw->maxTan, tw->angle, tw->origin and tw->matrix. [RU] Рабочая структура; использует tw->maxTan, tw->angle, tw->origin и tw->matrix.
@param pl1 [EN] Pluecker coordinates of the rotating line in the z-axis frame (trmEdge->plzaxis). [RU] Координаты Плюккера вращающейся прямой в системе с осью z (trmEdge->plzaxis).
@param vc [EN] First endpoint of the static polygon edge in model space. [RU] Первый конец неподвижного ребра полигона в пространстве модели.
@param vd [EN] Second endpoint of the static polygon edge in model space. [RU] Второй конец неподвижного ребра полигона в пространстве модели.
@param minTan [EN] Minimum tangent to consider (roots below it are ignored, e.g. collisions before a turning point). [RU] Минимальный учитываемый тангенс (меньшие корни игнорируются, например столкновения до точки поворота).
@param tanHalfAngle [EN] In/out: best known tangent; on entry tw->maxTan, possibly lowered to a smaller valid root (with sign of tw->angle). [RU] Вход/выход: лучший известный тангенс; на входе tw->maxTan, может уменьшиться до меньшего подходящего корня (со знаком tw->angle).
@return [EN] 1 (true) if a valid quadratic was solved (even if no root improved tanHalfAngle), 0 (false) if no real solution exists. [RU] 1 (true), если квадратное уравнение решено (даже если ни один корень не улучшил tanHalfAngle), 0 (false) при отсутствии действительного решения.
===================
*/
int idCollisionModelManagerLocal::RotateEdgeThroughEdge( cm_traceWork_t *tw, const idPluecker &pl1,
												const idVec3 &vc, const idVec3 &vd,
												const float minTan, float &tanHalfAngle ) {
	// [EN] v0, v1, v2 = coefficients of v2*cos(t) + v1*sin(t) + v0 = 0; a, b, c = quadratic coefficients; d = discriminant; sqrtd = sqrt(d); q = stable numerator; frac1, frac2 = the two root tangents (the name "frac" is historical: they are tan(angle/2) values, not interpolation fractions). All double to keep precision.
	// [RU] v0, v1, v2 — коэффициенты уравнения v2*cos(t) + v1*sin(t) + v0 = 0; a, b, c — коэффициенты квадратного уравнения; d — дискриминант; sqrtd = sqrt(d); q — устойчивый числитель; frac1, frac2 — два корня-тангенса (имя «frac» историческое: это значения tan(угол/2), а не доли интерполяции). Все double для точности.
	double v0, v1, v2, a, b, c, d, sqrtd, q, frac1, frac2;
	// [EN] ct, dt = endpoints of the static edge transformed into the z-axis frame around tw->origin.
	// [RU] ct, dt — концы неподвижного ребра, перенесённые в систему с осью z относительно tw->origin.
	idVec3 ct, dt;
	// [EN] pl2 = Pluecker coordinates of the static edge in the z-axis frame.
	// [RU] pl2 — координаты Плюккера неподвижного ребра в системе с осью z.
	idPluecker pl2;

		/*
		[EN] Original derivation kept below for reference. Idea: the rotated line a-b is described by Pluecker coordinates v that are linear combinations of cos(t) and sin(t); requiring the permuted inner product with the static edge pl2 to vanish gives v2*cos(t) + v1*sin(t) + v0 = 0. Substituting r = tan(t/2) (sin = 2r/(1+r^2), cos = (1-r^2)/(1+r^2)) turns it into the quadratic (v0-v2)*r^2 + (2*v1)*r + (v0+v2) = 0, which the code below solves for r. The final line ("MrE gives Pluecker a banana.. good monkey") is an original humorous remark.
		[RU] Оригинальный вывод сохранён ниже для справки. Идея: повёрнутая прямая a-b описывается координатами Плюккера v, линейно зависящими от cos(t) и sin(t); условие равенства нулю переставленного скалярного произведения с неподвижным ребром pl2 даёт v2*cos(t) + v1*sin(t) + v0 = 0. Подстановка r = tan(t/2) (sin = 2r/(1+r^2), cos = (1-r^2)/(1+r^2)) превращает его в квадратное уравнение (v0-v2)*r^2 + (2*v1)*r + (v0+v2) = 0, которое код ниже решает относительно r. Последняя строка («MrE gives Pluecker a banana.. good monkey») — оригинальная шутка автора.
		*/
	/*

	a = start of line being rotated
	b = end of line being rotated
	pl1 = pluecker coordinate for line (a - b)
	pl2 = pluecker coordinate for edge we might collide with (c - d)
	t = rotation angle around the z-axis
	solve pluecker inner product for t of rotating line a-b and line l2

	// start point of rotated line during rotation
	an[0] = a[0] * cos(t) + a[1] * sin(t)
	an[1] = a[0] * -sin(t) + a[1] * cos(t)
	an[2] = a[2];
	// end point of rotated line during rotation
	bn[0] = b[0] * cos(t) + b[1] * sin(t)
	bn[1] = b[0] * -sin(t) + b[1] * cos(t)
	bn[2] = b[2];

	pl1[0] = a[0] * b[1] - b[0] * a[1];
	pl1[1] = a[0] * b[2] - b[0] * a[2];
	pl1[2] = a[0] - b[0];
	pl1[3] = a[1] * b[2] - b[1] * a[2];
	pl1[4] = a[2] - b[2];
	pl1[5] = b[1] - a[1];

	v[0] = (a[0] * cos(t) + a[1] * sin(t)) * (b[0] * -sin(t) + b[1] * cos(t)) - (b[0] * cos(t) + b[1] * sin(t)) * (a[0] * -sin(t) + a[1] * cos(t));
	v[1] = (a[0] * cos(t) + a[1] * sin(t)) * b[2] - (b[0] * cos(t) + b[1] * sin(t)) * a[2];
	v[2] = (a[0] * cos(t) + a[1] * sin(t)) - (b[0] * cos(t) + b[1] * sin(t));
	v[3] = (a[0] * -sin(t) + a[1] * cos(t)) * b[2] - (b[0] * -sin(t) + b[1] * cos(t)) * a[2];
	v[4] = a[2] - b[2];
	v[5] = (b[0] * -sin(t) + b[1] * cos(t)) - (a[0] * -sin(t) + a[1] * cos(t));

	pl2[0] * v[4] + pl2[1] * v[5] + pl2[2] * v[3] + pl2[4] * v[0] + pl2[5] * v[1] + pl2[3] * v[2] = 0;

	v[0] = (a[0] * cos(t) + a[1] * sin(t)) * (b[0] * -sin(t) + b[1] * cos(t)) - (b[0] * cos(t) + b[1] * sin(t)) * (a[0] * -sin(t) + a[1] * cos(t));
	v[0] = (a[1] * b[1] - a[0] * b[0]) * cos(t) * sin(t) + (a[0] * b[1] + a[1] * b[0] * cos(t)^2) - (a[1] * b[0]) - ((b[1] * a[1] - b[0] * a[0]) * cos(t) * sin(t) + (b[0] * a[1] + b[1] * a[0]) * cos(t)^2 - (b[1] * a[0]))
	v[0] = - (a[1] * b[0]) - ( - (b[1] * a[0]))
	v[0] = (b[1] * a[0]) - (a[1] * b[0])

	v[0] = (a[0]*b[1]) - (a[1]*b[0]);
	v[1] = (a[0]*b[2] - b[0]*a[2]) * cos(t) + (a[1]*b[2] - b[1]*a[2]) * sin(t);
	v[2] = (a[0]-b[0]) * cos(t) + (a[1]-b[1]) * sin(t);
	v[3] = (b[0]*a[2] - a[0]*b[2]) * sin(t) + (a[1]*b[2] - b[1]*a[2]) * cos(t);
	v[4] = a[2] - b[2];
	v[5] = (a[0]-b[0]) * sin(t) + (b[1]-a[1]) * cos(t);

	v[0] = (a[0]*b[1]) - (a[1]*b[0]);
	v[1] = (a[0]*b[2] - b[0]*a[2]) * cos(t) + (a[1]*b[2] - b[1]*a[2]) * sin(t);
	v[2] = (a[0]-b[0]) * cos(t) - (b[1]-a[1]) * sin(t);
	v[3] = (a[0]*b[2] - b[0]*a[2]) * -sin(t) + (a[1]*b[2] - b[1]*a[2]) * cos(t);
	v[4] = a[2] - b[2];
	v[5] = (a[0]-b[0]) * sin(t) + (b[1]-a[1]) * cos(t);

	v[0] = pl1[0];
	v[1] = pl1[1] * cos(t) + pl1[3] * sin(t);
	v[2] = pl1[2] * cos(t) - pl1[5] * sin(t);
	v[3] = pl1[3] * cos(t) - pl1[1] * sin(t);
	v[4] = pl1[4];
	v[5] = pl1[5] * cos(t) + pl1[2] * sin(t);

	pl2[0] * v[4] + pl2[1] * v[5] + pl2[2] * v[3] + pl2[4] * v[0] + pl2[5] * v[1] + pl2[3] * v[2] = 0;

	0 =	pl2[0] * pl1[4] +
		pl2[1] * (pl1[5] * cos(t) + pl1[2] * sin(t)) +
		pl2[2] * (pl1[3] * cos(t) - pl1[1] * sin(t)) +
		pl2[4] * pl1[0] +
		pl2[5] * (pl1[1] * cos(t) + pl1[3] * sin(t)) +
		pl2[3] * (pl1[2] * cos(t) - pl1[5] * sin(t));

	v2 * cos(t) + v1 * sin(t) + v0 = 0;

	// rotation about the z-axis
	v0 = pl2[0] * pl1[4] + pl2[4] * pl1[0];
	v1 = pl2[1] * pl1[2] - pl2[2] * pl1[1] + pl2[5] * pl1[3] - pl2[3] * pl1[5];
	v2 = pl2[1] * pl1[5] + pl2[2] * pl1[3] + pl2[5] * pl1[1] + pl2[3] * pl1[2];

	// rotation about the x-axis
	//v0 = pl2[3] * pl1[2] + pl2[2] * pl1[3];
	//v1 = -pl2[5] * pl1[0] + pl2[4] * pl1[1] - pl2[1] * pl1[4] + pl2[0] * pl1[5];
	//v2 = pl2[4] * pl1[0] + pl2[5] * pl1[1] + pl2[0] * pl1[4] + pl2[1] * pl1[5];

	r = tan(t / 2);
	sin(t) = 2*r/(1+r*r);
	cos(t) = (1-r*r)/(1+r*r);

	v1 * 2 * r / (1 + r*r) + v2 * (1 - r*r) / (1 + r*r) + v0 = 0
	(v1 * 2 * r + v2 * (1 - r*r)) / (1 + r*r) = -v0
	(v1 * 2 * r + v2 - v2 * r*r) / (1 + r*r) = -v0
	v1 * 2 * r + v2 - v2 * r*r = -v0 * (1 + r*r)
	v1 * 2 * r + v2 - v2 * r*r = -v0 + -v0 * r*r
	(v0 - v2) * r * r + (2 * v1) * r + (v0 + v2) = 0;

	MrE gives Pluecker a banana.. good monkey

	*/

	// [EN] Default answer: keep the current best tangent tw->maxTan. It will only be lowered if a valid, earlier root is found.
	// [RU] Ответ по умолчанию: сохраняем текущий лучший тангенс tw->maxTan. Он уменьшится, только если найдётся подходящий более ранний корень.
	tanHalfAngle = tw->maxTan;

	// [EN] Transform the static edge vc-vd relative to tw->origin into the frame where the rotation axis is the z-axis (the columns of tw->matrix are vr, -vup, axis), then build its Pluecker coordinates pl2.
	// [RU] Переносим неподвижное ребро vc-vd относительно tw->origin в систему координат, где ось вращения совпадает с осью z (столбцы tw->matrix — vr, -vup, axis), и строим его координаты Плюккера pl2.
	// transform rotation axis to z-axis
	// [RU] преобразуем ось вращения к оси z
	ct = (vc - tw->origin) * tw->matrix;
	dt = (vd - tw->origin) * tw->matrix;

	pl2.FromLine( ct, dt );

	// [EN] Compute the three coefficients of v2*cos(t) + v1*sin(t) + v0 = 0 from the Pluecker inner product of the static edge pl2 and the rotating line pl1 (pl1 is already expressed in the z-axis frame, so rotating it by angle t around z just mixes its Pluecker components with cos(t)/sin(t)).
	// [RU] Вычисляем три коэффициента уравнения v2*cos(t) + v1*sin(t) + v0 = 0 из произведения Плюккера неподвижного ребра pl2 и вращающейся прямой pl1 (pl1 уже в системе с осью z, поэтому поворот на угол t вокруг z лишь смешивает её компоненты Плюккера с cos(t)/sin(t)).
	v0 = pl2[0] * pl1[4] + pl2[4] * pl1[0];
	v1 = pl2[1] * pl1[2] - pl2[2] * pl1[1] + pl2[5] * pl1[3] - pl2[3] * pl1[5];
	v2 = pl2[1] * pl1[5] + pl2[2] * pl1[3] + pl2[5] * pl1[1] + pl2[3] * pl1[2];

	// [EN] Quadratic equation in r = tan(t/2): a*r^2 + 2*b*r + c = 0 with a = v0-v2, b = v1, c = v0+v2.
	// [RU] Квадратное уравнение относительно r = tan(t/2): a*r^2 + 2*b*r + c = 0, где a = v0-v2, b = v1, c = v0+v2.
	a = v0 - v2;
	b = v1;
	c = v0 + v2;
	// [EN] Solve the quadratic. If a == 0 it degenerates into the linear equation 2*b*r + c = 0; if b is also 0 there is no solution (the line never crosses the edge while rotating about this axis). frac2 = 1e10 is a sentinel "infinity" standing for tan(pi/2) (a half-turn). Otherwise compute the discriminant d = b*b - c*a; d <= 0 (tangency or miss) is treated as no crossing. The cancellation-safe q formula gives roots q/a and c/q.
	// [RU] Решаем квадратное уравнение. При a == 0 оно вырождается в линейное 2*b*r + c = 0; если и b == 0, решения нет (прямая никогда не пересечёт ребро при вращении вокруг этой оси). frac2 = 1e10 — условная «бесконечность», изображающая tan(pi/2) (пол-оборота). Иначе считается дискриминант d = b*b - c*a; d <= 0 (касание или промах) считается отсутствием пересечения. Устойчивая формула q даёт корни q/a и c/q.
	if ( a == 0.0f ) {
		if ( b == 0.0f ) {
			return false;
		}
		frac1 = -c / ( 2.0f * b );
		// [RU] 1e10 — условное «бесконечное» значение, примерно равное tan(HALF_PI), то есть пол-обороту (перевод комментария в строке).
		frac2 = 1e10;	// = tan( idMath::HALF_PI )
	}
	else {
		// [EN] Discriminant of a*r^2 + 2*b*r + c = 0 is (2b)^2 - 4ac = 4*(b*b - c*a); the factor 4 is dropped.
		// [RU] Дискриминант a*r^2 + 2*b*r + c = 0 равен (2b)^2 - 4ac = 4*(b*b - c*a); множитель 4 опущен.
		d = b * b - c * a;
		if ( d <= 0.0f ) {
			return false;
		}
		sqrtd = sqrt( d );
		if ( b > 0.0f ) {
			q = - b + sqrtd;
		}
		else {
			q = - b - sqrtd;
		}
		frac1 = q / a;
		frac2 = c / q;
	}

	// [EN] The quadratic was solved for the positive rotation direction; for a negative tw->angle negate both root tangents so they describe the actual backward rotation.
	// [RU] Квадратное уравнение решалось для положительного направления вращения; при отрицательном tw->angle оба корня-тангенса меняют знак, чтобы описывать фактическое вращение назад.
	if ( tw->angle < 0.0f ) {
		frac1 = -frac1;
		frac2 = -frac2;
	}

	// [EN] Pick the smallest tangent that is not smaller than minTan and strictly improves the current best tanHalfAngle.
	// [RU] Выбираем наименьший тангенс, который не меньше minTan и строго улучшает текущий лучший tanHalfAngle.
	// get smallest tangent for which a collision occurs
	// [RU] ищем наименьший тангенс, при котором происходит столкновение (в диапазоне [minTan, текущий tanHalfAngle))
	if ( frac1 >= minTan && frac1 < tanHalfAngle ) {
		tanHalfAngle = frac1;
	}
	if ( frac2 >= minTan && frac2 < tanHalfAngle ) {
		tanHalfAngle = frac2;
	}

	// [EN] Restore the sign of the actual rotation direction. Returns true even when no root fell into the range (then tanHalfAngle stays equal to tw->maxTan).
	// [RU] Возвращаем выбранному тангенсу знак фактического направления вращения. Функция возвращает true, даже если ни один корень не попал в диапазон (тогда tanHalfAngle остаётся равным tw->maxTan).
	if ( tw->angle < 0.0f ) {
		tanHalfAngle = -tanHalfAngle;
	}

	return true;
}

/*
================
idCollisionModelManagerLocal::EdgeFurthestFromEdge

  calculates the direction of motion at the initial position, where dir < 0 means the edges move towards each other
  if the edges move away from each other the tangent of half the rotation angle at which
  the edges are furthest apart is also calculated
================
*/
/*
===================
[EN] EdgeFurthestFromEdge: called when the rotating trm edge is currently inside the thin tolerance band around a polygon edge (or outside it) to decide whether the edges are moving towards each other at the initial position and, if they are moving apart, at which tangent of half angle they are furthest from each other (the turning point where the gap reaches its maximum before they approach again). It evaluates the signed Pluecker distance f(t) = v2*cos(t) + v1*sin(t) + v0: at t = 0 f = c = v0+v2 and derivative = v1; the sign of dir tells whether f is decreasing (dir < 0 means edges move towards each other). If dir <= 0 it returns true immediately with tanHalfAngle = 0 (immediate collision). Otherwise it solves the derivative v1*cos(t) - v2*sin(t) = 0, which gives -v1*r^2 - 2*v2*r + v1 = 0 in r = tan(t/2), and picks the larger ahead tangent as the turning point. Returns int used as bool.
[RU] EdgeFurthestFromEdge: вызывается, когда вращающееся ребро trm находится внутри тонкой полосы допуска вокруг ребра полигона (или вне неё), чтобы определить, сближаются ли рёбра на начальной позиции, и, если они расходятся, при каком тангенсе половины угла они максимально далеки друг от друга (точка поворота, где зазор достигает максимума перед повторным сближением). Функция рассматривает знаковое расстояние Плюккера f(t) = v2*cos(t) + v1*sin(t) + v0: при t = 0 f = c = v0+v2 и производная равна v1; знак dir показывает, убывает ли f (dir < 0 — рёбра сближаются). Если dir <= 0, функция сразу возвращает true с tanHalfAngle = 0 (немедленное столкновение). Иначе решается уравнение производной v1*cos(t) - v2*sin(t) = 0, дающее -v1*r^2 - 2*v2*r + v1 = 0 при r = tan(t/2), и в качестве точки поворота берётся больший тангенс впереди. Возвращает int как bool.
@param tw [EN] Collision work structure; uses tw->angle, tw->origin and tw->matrix. [RU] Рабочая структура; использует tw->angle, tw->origin и tw->matrix.
@param pl1 [EN] Pluecker coordinates of the rotating line in the z-axis frame (trmEdge->plzaxis). [RU] Координаты Плюккера вращающейся прямой в системе с осью z (trmEdge->plzaxis).
@param vc [EN] First endpoint of the static polygon edge in model space. [RU] Первый конец неподвижного ребра полигона в пространстве модели.
@param vd [EN] Second endpoint of the static polygon edge in model space. [RU] Второй конец неподвижного ребра полигона в пространстве модели.
@param tanHalfAngle [EN] Output: 0 if the edges already approach (immediate collision), otherwise tangent of half angle at the furthest turning point (signed like tw->angle). [RU] Выход: 0, если рёбра уже сближаются (немедленное столкновение), иначе тангенс половины угла в самой дальней точке поворота (со знаком tw->angle).
@param dir [EN] Output: initial sign of motion of the signed distance; dir <= 0 means moving towards each other. [RU] Выход: начальный знак изменения знакового расстояния; dir <= 0 означает сближение.
@return [EN] 1 (true) if moving towards each other (immediate) or a furthest point ahead was found; 0 (false) if there is no valid turning point ahead. [RU] 1 (true), если рёбра сближаются (сразу) или найдена точка максимального удаления впереди; 0 (false), если подходящей точки поворота впереди нет.
===================
*/
int idCollisionModelManagerLocal::EdgeFurthestFromEdge( cm_traceWork_t *tw, const idPluecker &pl1,
												const idVec3 &vc, const idVec3 &vd,
												float &tanHalfAngle, float &dir ) {
	// [EN] Same scratch variables as in RotateEdgeThroughEdge: v0,v1,v2 = distance equation coefficients; a,b,c = derivative quadratic coefficients; d = discriminant; sqrtd, q = root helpers; frac1, frac2 = root tangents (again named "frac" historically).
	// [RU] Те же временные переменные, что в RotateEdgeThroughEdge: v0,v1,v2 — коэффициенты уравнения расстояния; a,b,c — коэффициенты квадратного уравнения производной; d — дискриминант; sqrtd, q — вспомогательные величины для корней; frac1, frac2 — корни-тангенсы (снова историческое имя «frac»).
	double v0, v1, v2, a, b, c, d, sqrtd, q, frac1, frac2;
	// [EN] ct, dt = endpoints of the static edge transformed into the z-axis frame around tw->origin.
	// [RU] ct, dt — концы неподвижного ребра, перенесённые в систему с осью z относительно tw->origin.
	idVec3 ct, dt;
	// [EN] pl2 = Pluecker coordinates of the static edge in the z-axis frame.
	// [RU] pl2 — координаты Плюккера неподвижного ребра в системе с осью z.
	idPluecker pl2;

		/*
		[EN] Original derivation kept below. The signed distance between the edges is f(t) = v2*cos(t) + v1*sin(t) + v0 (Pluecker inner product). The edges are furthest apart where its derivative vanishes: v1*cos(t) - v2*sin(t) = 0. Substituting r = tan(t/2) gives (-v1)*r^2 + (-2*v2)*r + v1 = 0, solved for r below.
		[RU] Оригинальный вывод сохранён ниже. Знаковое расстояние между рёбрами f(t) = v2*cos(t) + v1*sin(t) + v0 (произведение Плюккера). Рёбра максимально далеки там, где обращается в нуль производная: v1*cos(t) - v2*sin(t) = 0. Подстановка r = tan(t/2) даёт (-v1)*r^2 + (-2*v2)*r + v1 = 0, которое ниже решается относительно r.
		*/
	/*

	v2 * cos(t) + v1 * sin(t) + v0 = 0;

	// rotation about the z-axis
	v0 = pl2[0] * pl1[4] + pl2[4] * pl1[0];
	v1 = pl2[1] * pl1[2] - pl2[2] * pl1[1] + pl2[5] * pl1[3] - pl2[3] * pl1[5];
	v2 = pl2[1] * pl1[5] + pl2[2] * pl1[3] + pl2[5] * pl1[1] + pl2[3] * pl1[2];

	derivative:
	v1 * cos(t) - v2 * sin(t) = 0;

	r = tan(t / 2);
	sin(t) = 2*r/(1+r*r);
	cos(t) = (1-r*r)/(1+r*r);

	-v2 * 2 * r / (1 + r*r) + v1 * (1 - r*r)/(1+r*r);
	-v2 * 2 * r + v1 * (1 - r*r) / (1 + r*r) = 0;
	-v2 * 2 * r + v1 * (1 - r*r) = 0;
	(-v1) * r * r + (-2 * v2) * r + (v1) = 0;

	*/

	// [EN] Default: no turning point computed yet (tangent 0). Overwritten only if the edges are moving apart and an extremum ahead is found.
	// [RU] По умолчанию: точка поворота ещё не вычислена (тангенс 0). Перезаписывается, только если рёбра расходятся и впереди найден экстремум.
	tanHalfAngle = 0.0f;

	// [EN] Transform the static edge into the z-axis rotation frame and compute its Pluecker coordinates pl2; v0, v1, v2 are the coefficients of the signed distance function (same formulas as in RotateEdgeThroughEdge).
	// [RU] Переносим неподвижное ребро в систему координат с осью z и вычисляем его координаты Плюккера pl2; v0, v1, v2 — коэффициенты функции знакового расстояния (формулы как в RotateEdgeThroughEdge).
	// transform rotation axis to z-axis
	// [RU] преобразуем ось вращения к оси z
	ct = (vc - tw->origin) * tw->matrix;
	dt = (vd - tw->origin) * tw->matrix;

	pl2.FromLine( ct, dt );

	v0 = pl2[0] * pl1[4] + pl2[4] * pl1[0];
	v1 = pl2[1] * pl1[2] - pl2[2] * pl1[1] + pl2[5] * pl1[3] - pl2[3] * pl1[5];
	v2 = pl2[1] * pl1[5] + pl2[2] * pl1[3] + pl2[5] * pl1[1] + pl2[3] * pl1[2];

	// [EN] c = f(0) = v0 + v2 is the signed Pluecker distance at the starting angle, and its derivative at t = 0 is v1. The sign of the initial motion depends on the starting side (sign of c) and on the direction of rotation (sign of tw->angle): dir is chosen so that dir <= 0 exactly when the edges approach each other. Original logic:
	// [EN]   angle > 0: dir = v1 if c > 0 else -v1
	// [EN]   angle <= 0: dir = -v1 if c > 0 else v1
	// [RU] c = f(0) = v0 + v2 — знаковое расстояние Плюккера на начальном угле, его производная при t = 0 равна v1. Знак начального движения зависит от стартовой стороны (знак c) и направления вращения (знак tw->angle): dir выбирается так, что dir <= 0 ровно тогда, когда рёбра сближаются. Оригинальная логика:
	// [RU]   angle > 0: dir = v1, если c > 0, иначе -v1
	// [RU]   angle <= 0: dir = -v1, если c > 0, иначе v1
	// get the direction of motion at the initial position
	c = v0 + v2;
	if ( tw->angle > 0.0f ) {
		if ( c > 0.0f ) {
			dir = v1;
		}
		else {
			dir = -v1;
		}
	}
	else {
		if ( c > 0.0f ) {
			dir = -v1;
		}
		else {
			dir = v1;
		}
	}
	// [RU] отрицательное направление означает, что рёбра на начальной позиции сближаются
	// [EN] If dir <= 0 the edges already move towards each other, so no turning point is needed: return true with tanHalfAngle = 0 (immediate contact at the start angle).
	// [RU] Если dir <= 0, рёбра уже сближаются, поэтому точка поворота не нужна: возвращаем true с tanHalfAngle = 0 (контакт сразу на начальном угле).
	// negative direction means the edges move towards each other at the initial position
	if ( dir <= 0.0f ) {
		return true;
	}

	// [EN] Derivative equation v1*cos(t) - v2*sin(t) = 0 converted to r = tan(t/2): -v1*r^2 - 2*v2*r + v1 = 0, so a = -v1, b = -v2, c = v1. Solved like a standard quadratic; d <= 0 means no real turning point (distance monotonic).
	// [RU] Уравнение производной v1*cos(t) - v2*sin(t) = 0 в терминах r = tan(t/2): -v1*r^2 - 2*v2*r + v1 = 0, то есть a = -v1, b = -v2, c = v1. Решается как обычное квадратное уравнение; d <= 0 означает отсутствие действительной точки поворота (расстояние монотонно).
	a = -v1;
	b = -v2;
	c = v1;
	if ( a == 0.0f ) {
		if ( b == 0.0f ) {
			return false;
		}
		frac1 = -c / ( 2.0f * b );
		// [RU] 1e10 — условная «бесконечность» ≈ tan(HALF_PI) (пол-оборота)
		frac2 = 1e10;	// = tan( idMath::HALF_PI )
	}
	else {
		d = b * b - c * a;
		if ( d <= 0.0f ) {
			return false;
		}
		sqrtd = sqrt( d );
		if ( b > 0.0f ) {
			q = - b + sqrtd;
		}
		else {
			q = - b - sqrtd;
		}
		frac1 = q / a;
		frac2 = c / q;
	}

	// [EN] Apply the rotation direction sign to the root tangents. Then check whether both are negative: that would put the only extremum behind the starting angle, so no turning point exists ahead -> return false.
	// [RU] Учитываем знак направления вращения для корней-тангенсов. Затем проверяем, не отрицательны ли оба: тогда единственный экстремум позади начального угла и впереди точки поворота нет -> возвращаем false.
	if ( tw->angle < 0.0f ) {
		frac1 = -frac1;
		frac2 = -frac2;
	}

	// [EN] Both roots negative -> the extremum is behind the start, nothing ahead.
	// [RU] Оба корня отрицательны -> экстремум позади старта, впереди ничего нет.
	if ( frac1 < 0.0f && frac2 < 0.0f ) {
		return false;
	}

	// [EN] Pick the larger tangent: of the two turning points (entry/exit of the maximum distance condition) this is the one furthest ahead in the rotation. Restore the sign for negative rotation and report success.
	// [RU] Берём больший тангенс: из двух точек поворота это самая дальняя впереди по ходу вращения. Возвращаем знак для отрицательного вращения и сообщаем об успехе.
	if ( frac1 > frac2 ) {
		tanHalfAngle = frac1;
	}
	else {
		tanHalfAngle = frac2;
	}

	if ( tw->angle < 0.0f ) {
		tanHalfAngle = -tanHalfAngle;
	}

	return true;
}

/*
================
idCollisionModelManagerLocal::RotateTrmEdgeThroughPolygon
================
*/
/*
===================
[EN] RotateTrmEdgeThroughPolygon: tests one rotating trace-model edge against all edges of one collision-model polygon and records the earliest contact in tw->maxTan / tw->trace. First it applies cheap rejects: for a convex trm whose rotation axis intersects it, both endpoints behind the polygon plane cannot collide within a half-turn; the edge rotation bounds must intersect the polygon bounds and cross the polygon plane. Then for each polygon edge (skipping edges already checked in this query and internal edges) it compares the rotating trm edge line with the polygon edge line and with an epsilon-expanded copy of that edge using Pluecker signs. Depending on whether the rotating edge starts inside that tolerance band, it finds either an immediate contact, a contact after a turning point (EdgeFurthestFromEdge + RotateEdgeThroughEdge), or a normal first crossing (RotateEdgeThroughEdge). The resulting angle is validated with CollisionBetweenEdgeBounds, ignored if the collision point lies on the rotation axis, and otherwise stored as a CONTACT_EDGE contact (normal oriented toward the trm, contents/material from the polygon, modelFeature = signed polygon edge number, trmFeature = index of the trm edge in tw->edges). Updates tw->maxTan and tw->trace, returns nothing.
[RU] RotateTrmEdgeThroughPolygon: проверяет одно вращающееся ребро модели трассировки против всех рёбер одного полигона коллизионной модели и сохраняет самый ранний контакт в tw->maxTan / tw->trace. Сначала идут дешёвые отсечения: для выпуклой trm, ось вращения которой пересекает её, ребро с обоими концами за плоскостью полигона не может столкнуться за пол-оборота; габариты вращения ребра должны пересекать габариты полигона и пересекать плоскость полигона. Затем для каждого ребра полигона (пропуская уже проверенные в этом запросе и внутренние рёбра) прямая вращающегося ребра trm сравнивается по знакам Плюккера с ребром полигона и с его эпсилон-расширенной копией. В зависимости от того, стартует ли вращающееся ребро внутри этой полосы допуска, ищется либо немедленный контакт, либо контакт после точки поворота (EdgeFurthestFromEdge + RotateEdgeThroughEdge), либо обычное первое пересечение (RotateEdgeThroughEdge). Найденный угол проверяется через CollisionBetweenEdgeBounds, игнорируется, если точка столкновения лежит на оси вращения, иначе сохраняется как контакт CONTACT_EDGE (нормаль направлена к trm, contents/material от полигона, modelFeature — знаковый номер ребра полигона, trmFeature — индекс ребра trm в tw->edges). Обновляет tw->maxTan и tw->trace, ничего не возвращает.
@param tw [EN] Collision work structure with trm edge/vertex data and current best result. [RU] Рабочая структура с данными рёбер/вершин trm и текущим лучшим результатом.
@param poly [EN] Model polygon whose edges are tested. [RU] Полигон модели, рёбра которого проверяются.
@param trmEdge [EN] Rotating trace-model edge being tested. [RU] Проверяемое вращающееся ребро модели трассировки.
@return [EN] Nothing; possibly lowers tw->maxTan and overwrites tw->trace contact fields. [RU] Ничего; может уменьшить tw->maxTan и перезаписать поля контакта tw->trace.
===================
*/
void idCollisionModelManagerLocal::RotateTrmEdgeThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmEdge_t *trmEdge ) {
	// [EN] i = polygon edge index; j = coordinate index 0..2 for edge AABB; edgeNum = signed polygon edge number (abs gives index into model->edges, sign gives winding direction).
	// [RU] i — индекс ребра полигона; j — индекс координаты 0..2 для AABB ребра; edgeNum — знаковый номер ребра полигона (abs даёт индекс в model->edges, знак — направление обхода).
	int i, j, edgeNum;
	// [EN] f1, f2 = signed Pluecker products of the rotating trm edge against the polygon edge and its epsilon-expanded copy; startTan = tangent of the furthest point between the edges; dir = initial motion sign from EdgeFurthestFromEdge (<=0 approaching); tanHalfAngle = candidate collision tangent found for this polygon edge.
	// [RU] f1, f2 — знаковые произведения Плюккера вращающегося ребра trm против ребра полигона и его эпсилон-расширенной копии; startTan — тангенс самой дальней точки между рёбрами; dir — начальный знак движения из EdgeFurthestFromEdge (<=0 — сближение); tanHalfAngle — найденный для этого ребра полигона тангенс-кандидат.
	float f1, f2, startTan, dir, tanHalfAngle;
	// [EN] edge = polygon edge data in the collision model (shared by two adjacent polygons).
	// [RU] edge — данные ребра полигона в коллизионной модели (общие у двух соседних полигонов).
	cm_edge_t *edge;
	// [EN] v1, v2 = model vertices at the start/end of the polygon edge in the polygon's winding order.
	// [RU] v1, v2 — вершины модели в начале/конце ребра полигона в порядке его обхода.
	cm_vertex_t *v1, *v2;
	// [EN] collisionPoint, collisionNormal = candidate intersection point and normal returned by CollisionBetweenEdgeBounds; origin = projection of collisionPoint onto the rotation axis (not the rotation origin itself); epsDir = outward offset vector used to build epsilon-expanded edge copies.
	// [RU] collisionPoint, collisionNormal — кандидаты точки и нормали пересечения из CollisionBetweenEdgeBounds; origin — проекция collisionPoint на ось вращения (не сам центр вращения); epsDir — вектор наружного смещения для эпсилон-расширенных копий ребра.
	idVec3 collisionPoint, collisionNormal, origin, epsDir;
	// [EN] epsPl = Pluecker coordinates of the epsilon-expanded polygon edge copy.
	// [RU] epsPl — координаты Плюккера эпсилон-расширенной копии ребра полигона.
	idPluecker epsPl;
	// [EN] bounds = axis-aligned bounding box of the current polygon edge (min/max of its two endpoints).
	// [RU] bounds — выровненный по осям бокс текущего ребра полигона (min/max двух его концов).
	idBounds bounds;

	// [EN] Half-turn pruning for a convex trm pierced by the rotation axis: polygonSide is 1 for vertices behind the polygon plane; bitwise AND of both endpoints' polygonSide is non-zero only when BOTH endpoints are behind the plane. Such a trm edge cannot swing around to the front side of the polygon within a <=180 degree rotation.
	// [RU] Отсечение полуоборота для выпуклой trm, пронзённой осью вращения: polygonSide равен 1 для вершин за плоскостью полигона; побитовое И значений polygonSide обоих концов ненулевое только когда ОБА конца за плоскостью. Такое ребро trm не сможет выйти на лицевую сторону полигона за поворот <= 180 градусов.
	// if the trm is convex and the rotation axis intersects the trm
	// [RU] если trm выпуклая и ось вращения пересекает trm
	if ( tw->isConvex && tw->axisIntersectsTrm ) {
	// [RU] если обе точки за полигоном, ребро не может столкнуться за поворот в 180 градусов
		// if both points are behind the polygon the edge cannot collide within a 180 degrees rotation
		if ( tw->vertices[trmEdge->vertexNum[0]].polygonSide & tw->vertices[trmEdge->vertexNum[1]].polygonSide ) {
			return;
		}
	}

	// [EN] Bounds rejection: if the AABB swept by the rotating trm edge does not overlap the polygon's AABB, no edge of the polygon can be hit.
	// [RU] Отсечение по габаритам: если AABB, заметаемый вращающимся ребром trm, не пересекает AABB полигона, ни одно ребро полигона задеть нельзя.
	// if the trace model edge rotation bounds do not intersect the polygon bounds
	// [RU] если габариты вращения ребра trm не пересекают габариты полигона — пропускаем
	if ( !trmEdge->rotationBounds.IntersectsBounds( poly->bounds ) ) {
		return;
	}

	// [EN] The polygon is flat; the rotating edge can only cross its edges if its swept AABB straddles the polygon plane (SIDE_CROSS). PLANESIDE_FRONT/BACK means the whole rotation stays on one side and cannot cut the polygon boundary.
	// [RU] Полигон плоский; вращающееся ребро может пересечь его рёбра, только если заметаемый AABB пересекает плоскость полигона (SIDE_CROSS). PLANESIDE_FRONT/BACK означают, что весь поворот остаётся по одну сторону и не может пересечь границу полигона.
	// edge rotation bounds should cross polygon plane
	// [RU] габариты вращения ребра должны пересекать плоскость полигона
	if ( trmEdge->rotationBounds.PlaneSide( poly->plane ) != SIDE_CROSS ) {
		return;
	}

	// check edges for a collision
	// [EN] Walk every edge of the polygon. A polygon edge is stored as a signed edgeNum: abs(edgeNum) indexes model->edges, the sign tells whether the polygon traverses the edge in the canonical direction (used to choose start/end vertices and for sidedness tests). Edge data is shared between adjacent polygons, so checkcount avoids re-testing during one query, and internal edges (diagonals introduced when coplanar polygons are merged) can never be hit.
	// [RU] Проходим все рёбра полигона. Ребро хранится как знаковый edgeNum: abs(edgeNum) индексирует model->edges, знак показывает, проходит ли полигон ребро в каноническом направлении (используется для выбора начала/конца и проверок сторон). Данные рёбер общие у соседних полигонов, поэтому checkcount избавляет от повторной проверки за запрос, а внутренние рёбра (диагонали, возникающие при объединении копланарных полигонов) задеть невозможно.
	for ( i = 0; i < poly->numEdges; i++ ) {
		edgeNum = poly->edges[i];
		edge = tw->model->edges + abs(edgeNum);

		// [RU] если это ребро уже проверялось в текущем запросе
		// if this edge is already checked
		if ( edge->checkcount == idCollisionModelManagerLocal::checkCount ) {
			continue;
		}

		// [RU] с внутренними рёбрами столкновение невозможно никогда
		// can never collide with internal edges
		if ( edge->internal ) {
			continue;
		}

		// [EN] v1 is the start vertex in polygon winding order and v2 the end vertex: INTSIGNBITSET(edgeNum) is 1 for negative edgeNum, INTSIGNBITNOTSET is its complement (so the two picks are always opposite indices).
		// [RU] v1 — начальная вершина в порядке обхода полигона, v2 — конечная: INTSIGNBITSET(edgeNum) равен 1 для отрицательного edgeNum, INTSIGNBITNOTSET — дополнение (выборки всегда противоположны).
		v1 = tw->model->vertices + edge->vertexNum[INTSIGNBITSET(edgeNum)];
		v2 = tw->model->vertices + edge->vertexNum[INTSIGNBITNOTSET(edgeNum)];

		// [EN] Compute the edge AABB by taking per-axis min and max of the two vertex positions.
		// [RU] Считаем AABB ребра: по каждой оси берём минимум и максимум из позиций двух вершин.
		// edge bounds
		// [RU] габариты ребра
		for ( j = 0; j < 3; j++ ) {
			if ( v1->p[j] > v2->p[j] ) {
				bounds[0][j] = v2->p[j];
				bounds[1][j] = v1->p[j];
			}
			else {
				bounds[0][j] = v1->p[j];
				bounds[1][j] = v2->p[j];
			}
		}

		// [RU] если габариты вращения ребра trm не пересекают габариты ребра полигона — пропускаем
		// if the trace model edge rotation bounds do not intersect the polygon edge bounds
		if ( !trmEdge->rotationBounds.IntersectsBounds( bounds ) ) {
			continue;
		}

		// [EN] Pluecker side tests. f1 = permuted inner product of the rotating trm edge line (trmEdge->pl) and the polygon edge line: its sign tells on which side of the polygon edge the rotating edge passes. f2 does the same against a copy of the polygon edge shifted outwards by epsDir = edge->normal * (CM_CLIP_EPSILON + CM_PL_RANGE_EPSILON), i.e. an epsilon-expanded edge. The two lines form a thin tolerance band around the polygon edge.
		// [RU] Проверки сторон через Плюккера. f1 — переставленное скалярное произведение прямой ребра trm (trmEdge->pl) и прямой ребра полигона: его знак показывает, по какую сторону от ребра полигона проходит вращающееся ребро. f2 делает то же для копии ребра полигона, сдвинутой наружу на epsDir = edge->normal * (CM_CLIP_EPSILON + CM_PL_RANGE_EPSILON), то есть эпсилон-расширенного ребра. Две прямые образуют тонкую полосу допуска вокруг ребра полигона.
		f1 = trmEdge->pl.PermutedInnerProduct( tw->polygonEdgePlueckerCache[i] );

		// [RU] координаты Плюккера эпсилон-расширенного ребра
		// pluecker coordinate for epsilon expanded edge
		// [EN] epsDir offsets both endpoints along the edge normal by CM_CLIP_EPSILON + CM_PL_RANGE_EPSILON; FromLine then builds Pluecker coordinates of that shifted edge.
		// [RU] epsDir смещает оба конца вдоль нормали ребра на CM_CLIP_EPSILON + CM_PL_RANGE_EPSILON; FromLine строит координаты Плюккера этого сдвинутого ребра.
		epsDir = edge->normal * (CM_CLIP_EPSILON+CM_PL_RANGE_EPSILON);
		epsPl.FromLine( tw->model->vertices[edge->vertexNum[0]].p + epsDir,
						tw->model->vertices[edge->vertexNum[1]].p + epsDir );

		f2 = trmEdge->pl.PermutedInnerProduct( epsPl );

		// [EN] If f1 and f2 have opposite signs, the rotating edge starts inside the band between the polygon edge and its expanded copy. In that case it may already be moving towards the polygon edge (immediate hit at tan = 0) or first move away, reach a furthest point, and come back onto the expanded edge. If the signs are the same, the rotating edge is outside the band and only the usual first future crossing with the expanded edge matters.
		// [RU] Если f1 и f2 разных знаков, вращающееся ребро на старте находится внутри полосы между ребром полигона и его расширенной копией. Тогда оно может либо уже двигаться к ребру полигона (немедленное попадание при tan = 0), либо сначала отойти, достичь дальней точки и вернуться на расширенное ребро. Если знаки одинаковы, вращающееся ребро вне полосы, и важно только обычное первое будущее пересечение с расширенным ребром.
		// if the rotating edge is inbetween the polygon edge and the epsilon expanded edge
		// [RU] если вращающееся ребро находится между ребром полигона и эпсилон-расширенным ребром
		if ( ( f1 < 0.0f && f2 > 0.0f ) || ( f1 > 0.0f && f2 < 0.0f ) ) {

			// [EN] Determine whether the rotating edge initially approaches this polygon edge; if not, get the tangent startTan of the turning point where the gap is largest. If EdgeFurthestFromEdge returns false, stop processing this polygon edge and continue with the next one.
			// [RU] Определяем, сближается ли вращающееся ребро с этим ребром полигона изначально; если нет — получаем тангенс startTan точки поворота, где зазор максимален. Если EdgeFurthestFromEdge вернула false, прекращаем обработку этого ребра полигона и переходим к следующему.
			if ( !EdgeFurthestFromEdge( tw, trmEdge->plzaxis, v1->p, v2->p, startTan, dir ) ) {
				continue;
			}

			if ( dir <= 0.0f ) {
				// [RU] ребро движется к ребру полигона — останавливаемся немедленно (столкновение при угле 0)
				// moving towards the polygon edge so stop immediately
				tanHalfAngle = 0.0f;
			}
			// [EN] The rotating edge initially moves away. If the furthest turning point lies beyond the current best rotation angle (|startTan| >= tw->maxTan), it will never come close enough within this rotation -> skip. Otherwise search for a collision with the epsilon-expanded edge starting no earlier than |startTan| (the edge first moves away until the turning point). If RotateEdgeThroughEdge finds no root, use startTan itself: the grazing contact at the turning point is the best this pair can give.
			// [RU] Ребро изначально отходит. Если самая дальняя точка поворота лежит за текущим лучшим углом поворота (|startTan| >= tw->maxTan), за этот поворот оно не успеет достаточно приблизиться -> пропускаем. Иначе ищем столкновение с эпсилон-расширенным ребром не раньше |startTan| (до точки поворота ребро отходит). Если RotateEdgeThroughEdge не найдёт корень, берём сам startTan: касание в точке поворота — лучшее, что может дать эта пара.
			else if ( idMath::Fabs( startTan ) >= tw->maxTan ) {
				// [RU] за текущий поворот ребро никогда не выйдет за пределы startTan
				// never going to get beyond the start tangent during the current rotation
				// [RU] пропускаем это ребро полигона
				continue;
			}
			// [EN] Collision after the turning point with the epsilon-expanded edge (endpoints v1->p + epsDir, v2->p + epsDir); if there is no solution, fall back to startTan (the turning point itself).
			// [RU] Столкновение после точки поворота с эпсилон-расширенным ребром (концы v1->p + epsDir, v2->p + epsDir); если решения нет, откатываемся к startTan (сама точка поворота).
			else {
				// collide with the epsilon expanded edge
				if ( !RotateEdgeThroughEdge(tw, trmEdge->plzaxis, v1->p + epsDir, v2->p + epsDir, idMath::Fabs( startTan ), tanHalfAngle ) ) {
					tanHalfAngle = startTan;
				}
			}
		}
		// [EN] Rotating edge starts outside the tolerance band: find the first future crossing with a copy of the polygon edge shifted by CM_CLIP_EPSILON (slightly smaller expansion), starting from tangent 0. If no solution exists, this polygon edge cannot be hit during the rotation.
		// [RU] Вращающееся ребро стартует вне полосы допуска: ищем первое будущее пересечение с копией ребра полигона, сдвинутой на CM_CLIP_EPSILON (чуть меньшее расширение), начиная с тангенса 0. Если решения нет, это ребро полигона при повороте не задеть.
		else {
			// [RU] столкновение с эпсилон-расширенным ребром
			// collide with the epsilon expanded edge
			epsDir = edge->normal * CM_CLIP_EPSILON;
			if ( !RotateEdgeThroughEdge(tw, trmEdge->plzaxis, v1->p + epsDir, v2->p + epsDir, 0.0f, tanHalfAngle ) ) {
				continue;
			}
		}

		// [EN] A candidate is useful only if its angle is strictly earlier than the current best: |tanHalfAngle| < tw->maxTan. Skip otherwise.
		// [RU] Кандидат полезен, только если его угол строго раньше текущего лучшего: |tanHalfAngle| < tw->maxTan. Иначе пропускаем.
		if ( idMath::Fabs( tanHalfAngle ) >= tw->maxTan ) {
			continue;
		}

		// [RU] проверяем, попадает ли столкновение внутрь границ обоих рёбер
		// check if the collision is between the edge bounds
		// [EN] The tangent only defines infinite lines. CollisionBetweenEdgeBounds rotates the real trm edge (trmEdge->start..end) to the candidate angle and verifies that the intersection lies inside both finite segments, returning collisionPoint and collisionNormal.
		// [RU] Тангенс задаёт лишь бесконечные прямые. CollisionBetweenEdgeBounds поворачивает реальное ребро trm (trmEdge->start..end) на найденный угол и проверяет, что пересечение лежит внутри обоих конечных отрезков, возвращая collisionPoint и collisionNormal.
		if ( !CollisionBetweenEdgeBounds( tw, trmEdge->start, trmEdge->end, v1->p, v2->p,
												tanHalfAngle, collisionPoint, collisionNormal ) ) {
			continue;
		}

		// [EN] Project collisionPoint onto the rotation axis: origin is the point of the axis closest to collisionPoint (tw->origin + axis*(axis·(collisionPoint-tw->origin))). If collisionPoint is closer than ROTATION_AXIS_EPSILON to the axis, the edge touches the axis itself, which does not move under rotation; such a contact would block rotation forever, so it is ignored (rotation is allowed).
		// [RU] Проецируем collisionPoint на ось вращения: origin — ближайшая к collisionPoint точка оси (tw->origin + axis*(axis·(collisionPoint-tw->origin))). Если collisionPoint ближе ROTATION_AXIS_EPSILON к оси, ребро касается самой оси, которая при вращении не движется; такой контакт заблокировал бы поворот навсегда, поэтому он игнорируется (поворот разрешается).
		// allow rotation if the rotation axis goes through the collisionPoint
		// [RU] если ось вращения проходит через collisionPoint, столкновение игнорируется
		origin = tw->origin + tw->axis * ( tw->axis * ( collisionPoint - tw->origin ) );
		if ( ( collisionPoint - origin ).LengthSqr() < ROTATION_AXIS_EPSILON * ROTATION_AXIS_EPSILON ) {
			continue;
		}

		// [EN] Store this earlier contact: maxTan becomes |tanHalfAngle|; the contact plane normal is normalized and flipped if needed so it faces the start of the trm edge; dist = normal·v1->p (plane offset through the polygon edge vertex); contents and material come from the polygon; CONTACT_EDGE says the hit came from a trm edge against a polygon edge; modelFeature is the signed polygon edge number (edgeNum), trmFeature is the index of trmEdge in tw->edges (index 0 is unused); point is collisionPoint.
		// [RU] Сохраняем этот более ранний контакт: maxTan становится |tanHalfAngle|; нормаль плоскости контакта нормализуется и при необходимости разворачивается к началу ребра trm; dist = normal·v1->p (смещение плоскости через вершину ребра полигона); contents и material берутся у полигона; CONTACT_EDGE означает попадание ребра trm по ребру полигона; modelFeature — знаковый номер ребра полигона (edgeNum), trmFeature — индекс trmEdge в tw->edges (индекс 0 не используется); point — collisionPoint.
		// fill in trace structure
		// [RU] заполняем структуру результата трассировки
		tw->maxTan = idMath::Fabs( tanHalfAngle );
		tw->trace.c.normal = collisionNormal;
		tw->trace.c.normal.Normalize();
		tw->trace.c.dist = tw->trace.c.normal * v1->p;
		// [RU] убеждаемся, что плоскость столкновения обращена к модели трассировки
		// make sure the collision plane faces the trace model
		if ( (tw->trace.c.normal * trmEdge->start) - tw->trace.c.dist < 0 ) {
			tw->trace.c.normal = -tw->trace.c.normal;
			tw->trace.c.dist = -tw->trace.c.dist;
		}
		tw->trace.c.contents = poly->contents;
		tw->trace.c.material = poly->material;
		tw->trace.c.type = CONTACT_EDGE;
		tw->trace.c.modelFeature = edgeNum;
		tw->trace.c.trmFeature = trmEdge - tw->edges;
		tw->trace.c.point = collisionPoint;
		// [EN] Tangent 0 means the trm edge already touches at the current angle; no later polygon edge can produce an earlier hit, so stop scanning this polygon.
		// [RU] Тангенс 0 означает, что ребро trm уже касается на текущем угле; ни одно следующее ребро полигона не даст более раннего попадания, поэтому обход полигона прекращается.
		// if no collision can be closer
		// [RU] если столкновение не может быть раньше (угол 0) — выходим из цикла
		if ( tw->maxTan == 0.0f ) {
			break;
		}
	}
}

/*
================
idCollisionModelManagerLocal::RotatePointThroughPlane

  calculates the tangent of half the rotation angle at which the point collides with the plane
================
*/
/*
===================
[EN] RotatePointThroughPlane: calculates the tangent r = tan(angle/2) at which a point rotating around the axis hits a plane. The point and the plane normal are transformed into the frame where the rotation axis is the z-axis (tw->matrix), and the plane equation along the circular path becomes v2*cos(t) + v1*sin(t) + v0 = 0, which is converted to the quadratic (v0-v2)*r^2 + 2*v1*r + (v0+v2) = 0. tanHalfAngle is initialized to tw->maxTan and lowered to the smallest root >= minTan (only roots with r < current best are accepted; the sign of angle selects the rotation direction for negating roots). Returns int used as bool: false only when the quadratic has no real solution; true otherwise (even if no root was in range).
[RU] RotatePointThroughPlane: вычисляет тангенс r = tan(угол/2), при котором точка, вращающаяся вокруг оси, попадает в плоскость. Точка и нормаль плоскости переводятся в систему координат, где ось вращения — z (tw->matrix), и уравнение плоскости вдоль круговой траектории становится v2*cos(t) + v1*sin(t) + v0 = 0, которое превращается в квадратное (v0-v2)*r^2 + 2*v1*r + (v0+v2) = 0. tanHalfAngle инициализируется tw->maxTan и уменьшается до наименьшего корня >= minTan (принимаются только корни r < текущего лучшего; знак angle задаёт направление вращения для смены знака корней). Возвращает int как bool: false только при отсутствии действительных корней; иначе true (даже если ни один корень не попал в диапазон).
@param tw [EN] Collision work structure (const); uses tw->maxTan, tw->origin and tw->matrix. [RU] Рабочая структура (const); использует tw->maxTan, tw->origin и tw->matrix.
@param point [EN] Rotating point in model space (before rotation). [RU] Вращающаяся точка в пространстве модели (до поворота).
@param plane [EN] Target plane in model space. [RU] Целевая плоскость в пространстве модели.
@param angle [EN] Signed total rotation angle in degrees; its sign selects the rotation direction. [RU] Полный знаковый угол поворота в градусах; знак задаёт направление вращения.
@param minTan [EN] Minimum tangent to accept (earlier roots are ignored). [RU] Минимальный принимаемый тангенс (более ранние корни игнорируются).
@param tanHalfAngle [EN] In/out: best tangent; starts as tw->maxTan, may be lowered to a valid root (with sign of angle). [RU] Вход/выход: лучший тангенс; изначально tw->maxTan, может уменьшиться до подходящего корня (со знаком angle).
@return [EN] 1 (true) if the quadratic was solvable (even if no root improved tanHalfAngle), 0 (false) if no real solution exists. [RU] 1 (true), если уравнение решено (даже если корень не улучшил tanHalfAngle), 0 (false) при отсутствии действительного решения.
===================
*/
int idCollisionModelManagerLocal::RotatePointThroughPlane( const cm_traceWork_t *tw, const idVec3 &point, const idPlane &plane,
													const float angle, const float minTan, float &tanHalfAngle ) {
	// [EN] v0, v1, v2 = coefficients of the plane equation along the circular path; a, b, c = quadratic coefficients; d = discriminant (the variable first held the plane offset d, then is reused as discriminant — original variable reuse); sqrtd, q = root helpers; frac1, frac2 = root tangents (historical names).
	// [RU] v0, v1, v2 — коэффициенты уравнения плоскости вдоль круговой траектории; a, b, c — коэффициенты квадратного уравнения; d — дискриминант (сначала в переменной хранилась константа плоскости d, затем она переиспользуется как дискриминант — оригинальное переиспользование); sqrtd, q — вспомогательные величины для корней; frac1, frac2 — корни-тангенсы (исторические имена).
	double v0, v1, v2, a, b, c, d, sqrtd, q, frac1, frac2;
	// [EN] p = point in the rotation-axis frame; normal = plane normal in that frame.
	// [RU] p — точка в системе координат оси вращения; normal — нормаль плоскости в этой системе.
	idVec3 p, normal;

		/*
		[EN] Original derivation kept below. In the frame where the rotation axis is the z-axis, the rotated point is p(t) = (p0*cos + p1*sin, -p0*sin + p1*cos, p2). Substituting into the plane equation normal·p + d = 0 gives v2*cos(t) + v1*sin(t) + v0 = 0 with v0 = normal[2]*p[2] + d, v1 = normal[0]*p[1] - normal[1]*p[0], v2 = normal[0]*p[0] + normal[1]*p[1]. With r = tan(t/2) this becomes the quadratic (v0-v2)*r^2 + (2*v1)*r + (v0+v2) = 0.
		[RU] Оригинальный вывод сохранён ниже. В системе координат с осью вращения z повёрнутая точка p(t) = (p0*cos + p1*sin, -p0*sin + p1*cos, p2). Подстановка в уравнение плоскости normal·p + d = 0 даёт v2*cos(t) + v1*sin(t) + v0 = 0, где v0 = normal[2]*p[2] + d, v1 = normal[0]*p[1] - normal[1]*p[0], v2 = normal[0]*p[0] + normal[1]*p[1]. При r = tan(t/2) получается квадратное уравнение (v0-v2)*r^2 + (2*v1)*r + (v0+v2) = 0.
		*/
	/*

	p[0] = point[0] * cos(t) + point[1] * sin(t)
	p[1] = point[0] * -sin(t) + point[1] * cos(t)
	p[2] = point[2];

	normal[0] * (p[0] * cos(t) + p[1] * sin(t)) +
		normal[1] * (p[0] * -sin(t) + p[1] * cos(t)) +
			normal[2] * p[2] + dist = 0

	normal[0] * p[0] * cos(t) + normal[0] * p[1] * sin(t) +
		-normal[1] * p[0] * sin(t) + normal[1] * p[1] * cos(t) +
			normal[2] * p[2] + dist = 0

	v2 * cos(t) + v1 * sin(t) + v0

	// rotation about the z-axis
	v0 = normal[2] * p[2] + dist
	v1 = normal[0] * p[1] - normal[1] * p[0]
	v2 = normal[0] * p[0] + normal[1] * p[1]

	r = tan(t / 2);
	sin(t) = 2*r/(1+r*r);
	cos(t) = (1-r*r)/(1+r*r);

	v1 * 2 * r / (1 + r*r) + v2 * (1 - r*r) / (1 + r*r) + v0 = 0
	(v1 * 2 * r + v2 * (1 - r*r)) / (1 + r*r) = -v0
	(v1 * 2 * r + v2 - v2 * r*r) / (1 + r*r) = -v0
	v1 * 2 * r + v2 - v2 * r*r = -v0 * (1 + r*r)
	v1 * 2 * r + v2 - v2 * r*r = -v0 + -v0 * r*r
	(v0 - v2) * r * r + (2 * v1) * r + (v0 + v2) = 0;

	*/

	// [EN] Default: keep the current best tangent tw->maxTan; lowered only if a valid earlier root is found.
	// [RU] По умолчанию сохраняем текущий лучший тангенс tw->maxTan; уменьшается, только если найден подходящий более ранний корень.
	tanHalfAngle = tw->maxTan;

	// [EN] Transform into the rotation frame (axis -> z): p = (point - origin) * tw->matrix; d = plane[3] + plane.Normal()·tw->origin is the plane equation constant expressed relative to tw->origin (so the plane equation in the p-frame is normal·p(t) + d = 0); normal = plane.Normal() * tw->matrix rotates the plane normal into the same frame.
	// [RU] Переход в систему координат вращения (ось -> z): p = (point - origin) * tw->matrix; d = plane[3] + plane.Normal()·tw->origin — константа уравнения плоскости относительно tw->origin (так уравнение в системе p имеет вид normal·p(t) + d = 0); normal = plane.Normal() * tw->matrix поворачивает нормаль плоскости в ту же систему.
	// transform rotation axis to z-axis
	// [RU] преобразуем ось вращения к оси z
	p = (point - tw->origin) * tw->matrix;
	d = plane[3] + plane.Normal() * tw->origin;
	normal = plane.Normal() * tw->matrix;

	// [EN] Coefficients of the signed distance from the plane along the point's circular path: v0 = constant axial part + plane offset, v1 = sine coefficient, v2 = cosine coefficient.
	// [RU] Коэффициенты знакового расстояния до плоскости вдоль круговой траектории точки: v0 — постоянная осевая часть + смещение плоскости, v1 — коэффициент при синусе, v2 — коэффициент при косинусе.
	v0 = normal[2] * p[2] + d;
	v1 = normal[0] * p[1] - normal[1] * p[0];
	v2 = normal[0] * p[0] + normal[1] * p[1];

	// [EN] Quadratic in r = tan(t/2): a*r^2 + 2*b*r + c = 0 with a = v0-v2, b = v1, c = v0+v2. If a == 0 the equation is linear 2*b*r + c = 0 (and if b == 0 too, there is no solution). frac2 = 1e10 is a sentinel for tan(pi/2) (half-turn). Otherwise use the discriminant d = b*b - c*a: d <= 0 (tangent touch or miss) returns false. The stable q formula produces the two roots q/a and c/q. Note d is overwritten here from the plane constant to the discriminant.
	// [RU] Квадратное уравнение относительно r = tan(t/2): a*r^2 + 2*b*r + c = 0, где a = v0-v2, b = v1, c = v0+v2. При a == 0 уравнение линейное 2*b*r + c = 0 (а если и b == 0, решения нет). frac2 = 1e10 — условное значение для tan(pi/2) (пол-оборота). Иначе используется дискриминант d = b*b - c*a: d <= 0 (касание или промах) даёт false. Устойчивая формула q даёт два корня q/a и c/q. Обратите внимание: d здесь перезаписывается из константы плоскости в дискриминант.
	a = v0 - v2;
	b = v1;
	c = v0 + v2;
	if ( a == 0.0f ) {
		if ( b == 0.0f ) {
			return false;
		}
		frac1 = -c / ( 2.0f * b );
		// [RU] 1e10 — условная «бесконечность» ≈ tan(HALF_PI) (пол-оборота)
		frac2 = 1e10;	// = tan( idMath::HALF_PI )
	}
	else {
		d = b * b - c * a;
		if ( d <= 0.0f ) {
			return false;
		}
		sqrtd = sqrt( d );
		if ( b > 0.0f ) {
			q = - b + sqrtd;
		}
		else {
			q = - b - sqrtd;
		}
		frac1 = q / a;
		frac2 = c / q;
	}

	// [EN] Roots were computed for the positive rotation direction; for a negative angle negate them so they correspond to the actual rotation.
	// [RU] Корни вычислены для положительного направления вращения; при отрицательном угле меняем их знак, чтобы они соответствовали фактическому вращению.
	if ( angle < 0.0f ) {
		frac1 = -frac1;
		frac2 = -frac2;
	}

	// [EN] Choose the smallest tangent not smaller than minTan that strictly improves the current best tanHalfAngle.
	// [RU] Выбираем наименьший тангенс, не меньший minTan и строго улучшающий текущий лучший tanHalfAngle.
	// get smallest tangent for which a collision occurs
	// [RU] ищем наименьший тангенс, при котором происходит столкновение (в диапазоне [minTan, текущий tanHalfAngle))
	if ( frac1 >= minTan && frac1 < tanHalfAngle ) {
		tanHalfAngle = frac1;
	}
	if ( frac2 >= minTan && frac2 < tanHalfAngle ) {
		tanHalfAngle = frac2;
	}

	// [EN] Restore the sign of the actual rotation direction. Returns true even when neither root was in range (tanHalfAngle then keeps its previous value, initially tw->maxTan).
	// [RU] Возвращаем знак фактического направления вращения. Возвращается true, даже если ни один корень не попал в диапазон (тогда tanHalfAngle сохраняет прежнее значение, изначально tw->maxTan).
	if ( angle < 0.0f ) {
		tanHalfAngle = -tanHalfAngle;
	}

	return true;
}

/*
================
idCollisionModelManagerLocal::PointFurthestFromPlane

  calculates the direction of motion at the initial position, where dir < 0 means the point moves towards the plane
  if the point moves away from the plane the tangent of half the rotation angle at which
  the point is furthest away from the plane is also calculated
================
*/
/*
===================
[EN] PointFurthestFromPlane: computes the initial direction of motion of a rotating point relative to a plane and, if the point is moving away from the plane, the tangent of half the rotation angle at which the point is furthest away from the plane (the turning point of its signed distance). The signed plane distance along the point's circle is v2*cos(t) + v1*sin(t) + v0; its derivative vanishes at v1*cos(t) - v2*sin(t) = 0, which becomes -v1*r^2 - 2*v2*r + v1 = 0 in r = tan(t/2). dir is the initial derivative sign (negative = moving towards the plane); if dir <= 0 it returns true immediately with tanHalfAngle = 0. Otherwise it solves the derivative quadratic and returns the larger ahead tangent as the furthest point. Returns int used as bool.
[RU] PointFurthestFromPlane: вычисляет начальное направление движения вращающейся точки относительно плоскости и, если точка удаляется от плоскости, тангенс половины угла поворота, при котором точка максимально далека от плоскости (точка поворота её знакового расстояния). Знаковое расстояние до плоскости вдоль окружности точки равно v2*cos(t) + v1*sin(t) + v0; его производная обращается в нуль при v1*cos(t) - v2*sin(t) = 0, что даёт -v1*r^2 - 2*v2*r + v1 = 0 при r = tan(t/2). dir — знак начальной производной (отрицательный — движение к плоскости); если dir <= 0, функция сразу возвращает true с tanHalfAngle = 0. Иначе решается квадратное уравнение производной и в качестве самой дальней точки берётся больший тангенс впереди. Возвращает int как bool.
@param tw [EN] Collision work structure (const); uses tw->origin and tw->matrix. [RU] Рабочая структура (const); использует tw->origin и tw->matrix.
@param point [EN] Rotating point in model space. [RU] Вращающаяся точка в пространстве модели.
@param plane [EN] Reference plane in model space. [RU] Опорная плоскость в пространстве модели.
@param angle [EN] Signed total rotation angle in degrees. [RU] Полный знаковый угол поворота в градусах.
@param tanHalfAngle [EN] Output: 0 if the point moves towards the plane at start, otherwise tangent of half angle at the furthest point (signed like angle). [RU] Выход: 0, если точка в начале движется к плоскости, иначе тангенс половины угла в самой дальней точке (со знаком angle).
@param dir [EN] Output: initial sign of the distance derivative; dir <= 0 means moving towards the plane. [RU] Выход: начальный знак производной расстояния; dir <= 0 означает движение к плоскости.
@return [EN] 1 (true) if moving towards the plane (immediate) or a furthest point ahead was found; 0 (false) if no valid turning point exists ahead. [RU] 1 (true), если точка движется к плоскости (сразу) или найдена самая дальняя точка впереди; 0 (false), если подходящей точки поворота впереди нет.
===================
*/
int idCollisionModelManagerLocal::PointFurthestFromPlane( const cm_traceWork_t *tw, const idVec3 &point, const idPlane &plane,
													const float angle, float &tanHalfAngle, float &dir ) {

	// [EN] Scratch variables: v1, v2 = sine/cosine coefficients of the signed distance; a, b, c = derivative quadratic coefficients; d = discriminant; sqrtd, q = root helpers; frac1, frac2 = root tangents (historical names). Note v0 is not needed here (the constant only shifts the distance, not its derivative).
	// [RU] Временные переменные: v1, v2 — коэффициенты при синусе/косинусе знакового расстояния; a, b, c — коэффициенты квадратного уравнения производной; d — дискриминант; sqrtd, q — вспомогательные величины для корней; frac1, frac2 — корни-тангенсы (исторические имена). v0 здесь не нужна (константа сдвигает расстояние, но не его производную).
	double v1, v2, a, b, c, d, sqrtd, q, frac1, frac2;
	// [EN] p = point in the rotation-axis frame; normal = plane normal in that frame.
	// [RU] p — точка в системе координат оси вращения; normal — нормаль плоскости в этой системе.
	idVec3 p, normal;

		/*
		[EN] Original derivation kept below. The signed distance to the plane is v2*cos(t) + v1*sin(t) + v0; its extremum (where the point is furthest from the plane) satisfies derivative v1*cos(t) - v2*sin(t) = 0. With r = tan(t/2) this becomes (-v1)*r^2 + (-2*v2)*r + v1 = 0, solved below.
		[RU] Оригинальный вывод сохранён ниже. Знаковое расстояние до плоскости равно v2*cos(t) + v1*sin(t) + v0; его экстремум (где точка максимально далека от плоскости) удовлетворяет уравнению производной v1*cos(t) - v2*sin(t) = 0. При r = tan(t/2) получается (-v1)*r^2 + (-2*v2)*r + v1 = 0, которое решается ниже.
		*/
	/*

	v2 * cos(t) + v1 * sin(t) + v0 = 0;

	// rotation about the z-axis
	v0 = normal[2] * p[2] + dist
	v1 = normal[0] * p[1] - normal[1] * p[0]
	v2 = normal[0] * p[0] + normal[1] * p[1]

	derivative:
	v1 * cos(t) - v2 * sin(t) = 0;

	r = tan(t / 2);
	sin(t) = 2*r/(1+r*r);
	cos(t) = (1-r*r)/(1+r*r);

	-v2 * 2 * r / (1 + r*r) + v1 * (1 - r*r)/(1+r*r);
	-v2 * 2 * r + v1 * (1 - r*r) / (1 + r*r) = 0;
	-v2 * 2 * r + v1 * (1 - r*r) = 0;
	(-v1) * r * r + (-2 * v2) * r + (v1) = 0;

	*/

	// [EN] Default: no furthest tangent computed yet (0), used if the point moves towards the plane.
	// [RU] По умолчанию: тангенс дальней точки ещё не вычислен (0); используется, если точка движется к плоскости.
	tanHalfAngle = 0.0f;

	// [EN] Transform the point and plane normal into the rotation-axis frame: v1 and v2 are the sine and cosine coefficients of the signed distance from the plane along the point's circle (same formulas as in RotatePointThroughPlane, without the constant v0).
	// [RU] Переводим точку и нормаль плоскости в систему координат оси вращения: v1 и v2 — коэффициенты при синусе и косинусе знакового расстояния до плоскости вдоль окружности точки (формулы как в RotatePointThroughPlane, без константы v0).
	// transform rotation axis to z-axis
	// [RU] преобразуем ось вращения к оси z
	p = (point - tw->origin) * tw->matrix;
	normal = plane.Normal() * tw->matrix;

	v1 = normal[0] * p[1] - normal[1] * p[0];
	v2 = normal[0] * p[0] + normal[1] * p[1];

	// [EN] The derivative of the signed distance at t = 0 is v1; for a negative angle the motion is reversed, so dir = -v1, otherwise dir = v1. The original code assumes the point always starts in front of the plane (v0+v2 > 0) because its caller uses it only when the point is in the epsilon band of the polygon plane; v0 is not computed here at all.
	// [RU] Производная знакового расстояния при t = 0 равна v1; для отрицательного угла движение обращается, поэтому dir = -v1, иначе dir = v1. Оригинал предполагает, что точка всегда стартует перед плоскостью (v0+v2 > 0), т.к. вызывающий код использует функцию только когда точка в эпсилон-полосе плоскости полигона; v0 здесь вообще не вычисляется.
	// the point will always start at the front of the plane, therefore v0 + v2 > 0 is always true
	// [RU] точка всегда стартует перед плоскостью, поэтому v0 + v2 > 0 всегда (перевод комментария выше)
	if ( angle < 0.0f ) {
		dir = -v1;
	}
	else {
		dir = v1;
	}
	// [EN] dir <= 0 means the point moves towards the plane at the initial position: report success immediately with tanHalfAngle = 0 (collision at the start angle).
	// [RU] dir <= 0 означает, что точка изначально движется к плоскости: сразу сообщаем успех с tanHalfAngle = 0 (столкновение на начальном угле).
	// negative direction means the point moves towards the plane at the initial position
	// [RU] отрицательное направление означает, что точка на начальной позиции движется к плоскости
	if ( dir <= 0.0f ) {
		return true;
	}

	// [EN] Derivative quadratic -v1*r^2 - 2*v2*r + v1 = 0 (a = -v1, b = -v2, c = v1). Solve like in RotatePointThroughPlane; d <= 0 means no real extremum.
	// [RU] Квадратное уравнение производной -v1*r^2 - 2*v2*r + v1 = 0 (a = -v1, b = -v2, c = v1). Решаем как в RotatePointThroughPlane; d <= 0 означает отсутствие действительного экстремума.
	a = -v1;
	b = -v2;
	c = v1;
	if ( a == 0.0f ) {
		if ( b == 0.0f ) {
			return false;
		}
		frac1 = -c / ( 2.0f * b );
		// [RU] 1e10 — условная «бесконечность» ≈ tan(HALF_PI) (пол-оборота)
		frac2 = 1e10;	// = tan( idMath::HALF_PI )
	}
	else {
		d = b * b - c * a;
		if ( d <= 0.0f ) {
			return false;
		}
		sqrtd = sqrt( d );
		if ( b > 0.0f ) {
			q = - b + sqrtd;
		}
		else {
			q = - b - sqrtd;
		}
		frac1 = q / a;
		frac2 = c / q;
	}

	// [EN] Apply the rotation direction sign to the roots. If both are negative, the extremum lies behind the start and there is no future turning point -> false. Otherwise take the larger tangent (the furthest point ahead along the rotation), restore the sign and return true.
	// [RU] Учитываем знак направления вращения для корней. Если оба отрицательны, экстремум позади старта и впереди точки поворота нет -> false. Иначе берём больший тангенс (самую дальнюю впереди точку поворота), возвращаем знак и возвращаем true.
	if ( angle < 0.0f ) {
		frac1 = -frac1;
		frac2 = -frac2;
	}

	if ( frac1 < 0.0f && frac2 < 0.0f ) {
		return false;
	}

	if ( frac1 > frac2 ) {
		tanHalfAngle = frac1;
	}
	else {
		tanHalfAngle = frac2;
	}

	if ( angle < 0.0f ) {
		tanHalfAngle = -tanHalfAngle;
	}

	return true;
}

/*
================
idCollisionModelManagerLocal::RotatePointThroughEpsilonPlane
================
*/
/*
===================
[EN] RotatePointThroughEpsilonPlane: wrapper around RotatePointThroughPlane / PointFurthestFromPlane that handles the thick "epsilon-expanded" polygon plane (offset by +CM_CLIP_EPSILON) and produces the collision point and direction of motion. Steps: build the epsilon plane; reject if the distance from origin to that plane exceeds the radius of the point's rotation circle around origin; if the point initially moves away from the plane, require that at endPoint it is behind the epsilon plane and not moving away, otherwise reject; if the start point is already inside the epsilon range (distance <= CM_PL_RANGE_EPSILON), find the furthest point from the plane and search for a hit with the epsilon plane after it (or stop immediately if approaching, or fall back to the turning point tangent); otherwise search for the first crossing with the epsilon plane. Finally rotate point by the found tangent to get collisionPoint and compute the motion direction endDir at that point. Returns int used as bool.
[RU] RotatePointThroughEpsilonPlane: обёртка над RotatePointThroughPlane / PointFurthestFromPlane, работающая с толстой «эпсилон-расширенной» плоскостью полигона (сдвиг на +CM_CLIP_EPSILON) и возвращающая точку столкновения и направление движения. Шаги: строим эпсилон-плоскость; отсекаем, если расстояние от origin до неё больше радиуса окружности вращения точки вокруг origin; если точка изначально удаляется от плоскости, требуем, чтобы в endPoint она была за эпсилон-плоскостью и не удалялась от неё, иначе отсекаем; если стартовая точка уже в эпсилон-диапазоне (расстояние <= CM_PL_RANGE_EPSILON), ищем самую дальнюю от плоскости точку и ищем попадание в эпсилон-плоскость после неё (или останавливаемся сразу при сближении, или откатываемся к тангенсу точки поворота); иначе ищем первое пересечение с эпсилон-плоскостью. В конце поворачиваем point на найденный тангенс, получая collisionPoint, и считаем направление движения endDir в этой точке. Возвращает int как bool.
@param tw [EN] Collision work structure (const); uses tw->axis, tw->origin and tw->matrix. [RU] Рабочая структура (const); использует tw->axis, tw->origin и tw->matrix.
@param point [EN] Point position at the start of rotation (model space). [RU] Положение точки в начале поворота (пространство модели).
@param endPoint [EN] Point position at the end of the rotation (used to reject the "moving away" case). [RU] Положение точки в конце поворота (используется для отсечения случая «удаляется»).
@param plane [EN] Non-expanded polygon/model plane. [RU] Не расширенная плоскость полигона/модели.
@param angle [EN] Signed total rotation angle in degrees. [RU] Полный знаковый угол поворота в градусах.
@param origin [EN] Rotation origin projected into the point's rotation plane (used for directional tests). [RU] Центр вращения, спроецированный в плоскость вращения точки (для проверок направления).
@param tanHalfAngle [EN] Output: tangent of half the collision angle (0 if collision at start). [RU] Выход: тангенс половины угла столкновения (0 при столкновении на старте).
@param collisionPoint [EN] Output: point position at the collision angle. [RU] Выход: положение точки на угле столкновения.
@param endDir [EN] Output: direction of motion at the collision point. [RU] Выход: направление движения в точке столкновения.
@return [EN] 1 (true) if a collision candidate was found, 0 (false) otherwise. [RU] 1 (true), если кандидат столкновения найден, иначе 0 (false).
===================
*/
int idCollisionModelManagerLocal::RotatePointThroughEpsilonPlane( const cm_traceWork_t *tw, const idVec3 &point, const idVec3 &endPoint,
							const idPlane &plane, const float angle, const idVec3 &origin,
							float &tanHalfAngle, idVec3 &collisionPoint, idVec3 &endDir ) {
	// [EN] d = signed distance from a point to the epsilon plane (reused for several points); dir = initial motion sign from PointFurthestFromPlane (<=0 approaching); startTan = tangent of the furthest point when the start is already inside the epsilon band.
	// [RU] d — знаковое расстояние от точки до эпсилон-плоскости (переиспользуется для разных точек); dir — начальный знак движения из PointFurthestFromPlane (<=0 — сближение); startTan — тангенс самой дальней точки, когда старт уже в эпсилон-полосе.
	float d, dir, startTan;
	// [EN] vec = vector (point - origin), its squared length is the squared radius of the point's circular path; startDir = tangential direction of motion at the start position.
	// [RU] vec — вектор (point - origin), квадрат его длины — квадрат радиуса окружности точки; startDir — касательное направление движения в стартовой позиции.
	idVec3 vec, startDir;
	// [EN] epsPlane = copy of the polygon plane shifted by CM_CLIP_EPSILON (the "thick" collision plane).
	// [RU] epsPlane — копия плоскости полигона, сдвинутая на CM_CLIP_EPSILON («толстая» плоскость столкновения).
	idPlane epsPlane;

	// [EN] Build the epsilon-expanded plane: SetDist(Dist() + CM_CLIP_EPSILON) (Dist() is -d, so d decreases by epsilon) moves the zero plane outward along its normal towards the front/free side. A point approaching from the front therefore touches this plane slightly before the true surface, which prevents a rotating point from tunnelling through a zero-thickness plane due to floating point error.
	// [RU] Строим эпсилон-расширенную плоскость: SetDist(Dist() + CM_CLIP_EPSILON) (Dist() равен -d, поэтому d уменьшается на эпсилон) сдвигает нулевую плоскость наружу вдоль нормали в лицевую/свободную сторону. Точка, приближающаяся спереди, касается этой плоскости чуть раньше истинной поверхности, что не даёт вращающейся точке «проскочить» нулевую по толщине плоскость из-за погрешности вычислений.
	// epsilon expanded plane
	// [RU] эпсилон-расширенная плоскость
	epsPlane = plane;
	epsPlane.SetDist( epsPlane.Dist() + CM_CLIP_EPSILON );

	// [EN] Conservative rejection: the point travels on a circle around origin of radius |point-origin|. If the distance from origin to the epsilon plane (squared d) is larger than that radius squared, the circle never reaches the plane. Note the comparison uses signed distance squared and assumes origin is the center of the point's circular path.
	// [RU] Грубое отсечение: точка движется по окружности вокруг origin радиуса |point-origin|. Если расстояние от origin до эпсилон-плоскости (квадрат d) больше квадрата радиуса, окружность никогда не достанет плоскость. Сравнение использует квадрат знакового расстояния и предполагает, что origin — центр круговой траектории точки.
	// if the rotation sphere at the rotation origin is too far away from the polygon plane
	// [RU] если сфера вращения в центре origin слишком далека от плоскости полигона — отсекаем
	d = epsPlane.Distance( origin );
	vec = point - origin;
	if ( d * d > vec * vec  ) {
		return false;
	}

	// [EN] Motion direction at the start position: tangential velocity (point - origin) x axis, reversed for a negative angle. If startDir·normal >= 0 the point initially moves away from the plane (towards its front side). A collision can still happen only if the point ends up behind the epsilon plane at endPoint (signed distance < 0) and at the end position is not moving away from the plane (endDir·normal <= 0); otherwise there is no collision.
	// [RU] Направление движения в стартовой позиции: касательная скорость (point - origin) x axis, обращённая при отрицательном угле. Если startDir·normal >= 0, точка изначально удаляется от плоскости (в лицевую сторону). Столкновение всё же возможно, только если в endPoint точка окажется за эпсилон-плоскостью (знаковое расстояние < 0) и в конечной позиции не удаляется от плоскости (endDir·normal <= 0); иначе столкновения нет.
	// calculate direction of motion at vertex start position
	// [RU] вычисляем направление движения в стартовой позиции вершины
	startDir = ( point - origin ).Cross( tw->axis );
	if ( angle < 0.0f ) {
		startDir = -startDir;
	}
	// [RU] если в стартовой позиции точка движется от плоскости
	// if moving away from plane at start position
	// [EN] Check whether a point that initially moved away can still come back to the plane within this rotation (e.g. the rotation carries it around past the plane): it must be behind the epsilon plane at the end position and moving towards/along it there.
	// [RU] Проверяем, может ли точка, изначально уходившая от плоскости, всё же вернуться к ней за этот поворот: в конечной позиции она должна быть за эпсилон-плоскостью и двигаться к ней или вдоль неё.
	if ( startDir * epsPlane.Normal() >= 0.0f ) {
		// [RU] если конечная позиция вне эпсилон-диапазона — столкновения нет
		// if end position is outside epsilon range
		d = epsPlane.Distance( endPoint );
		if ( d >= 0.0f ) {
			return false;	// no collision
		}
		// [RU] вычисляем направление движения в конечной позиции вершины
		// calculate direction of motion at vertex end position
		endDir = ( endPoint - origin ).Cross( tw->axis );
		if ( angle < 0.0f ) {
			endDir = -endDir;
		}
		// [RU] если и в конечной позиции точка движется от плоскости — столкновения нет
		// if also moving away from plane at end position
		if ( endDir * epsPlane.Normal() > 0.0f ) {
			return false; // no collision
		}
	}

	// [EN] If the start point is already within the epsilon band of the plane (signed distance d <= CM_PL_RANGE_EPSILON), do not blindly report a hit at tan = 0: first find where the point is furthest from the plane. If the point is approaching the plane at the start (dir <= 0), the contact is immediate (tanHalfAngle = 0). If the turning point is beyond the current best tangent (|startTan| >= tw->maxTan), the point cannot come closer within the remaining rotation -> return false. Otherwise search for the collision with the epsilon plane after the turning point, starting from |startTan|; if there is no root, the turning point itself is the closest approach and its tangent startTan is used.
	// [EN] Original subtlety: the condition d <= CM_PL_RANGE_EPSILON also includes points behind the plane (negative d), not only points in front within epsilon; such points are handled by the same "furthest point first" logic with the non-expanded plane.
	// [RU] Если стартовая точка уже в эпсилон-полосе плоскости (знаковое расстояние d <= CM_PL_RANGE_EPSILON), не сообщаем попадание сразу при tan = 0: сначала ищем, где точка максимально удалена от плоскости. Если в начале она приближается к плоскости (dir <= 0), контакт немедленный (tanHalfAngle = 0). Если точка поворота дальше текущего лучшего тангенса (|startTan| >= tw->maxTan), за оставшийся поворот точка не успеет приблизиться -> false. Иначе ищем столкновение с эпсилон-плоскостью после точки поворота, начиная с |startTan|; если корня нет, ближайшее сближение достигается в самой точке поворота и берётся её тангенс startTan.
	// [RU] Оригинальная тонкость: условие d <= CM_PL_RANGE_EPSILON включает и точки за плоскостью (отрицательное d), а не только точки перед ней в пределах эпсилона; они обрабатываются той же логикой «сначала дальняя точка» с нерасширенной плоскостью.
	// if the start position is in the epsilon range
	// [RU] если стартовая позиция в эпсилон-диапазоне
	d = epsPlane.Distance( point );
	if ( d <= CM_PL_RANGE_EPSILON ) {

		// [RU] вычисляем тангенс половины угла поворота, при котором вершина максимально далека от плоскости
		// calculate tangent of half the rotation for which the vertex is furthest away from the plane
		if ( !PointFurthestFromPlane( tw, point, plane, angle, startTan, dir ) ) {
			return false;
		}

		// [EN] dir <= 0: the point is already moving towards the plane at start, collision happens at tangent 0.
		// [RU] dir <= 0: точка уже движется к плоскости на старте, столкновение происходит при тангенсе 0.
		if ( dir <= 0.0f ) {
			// moving towards the polygon plane so stop immediately
			tanHalfAngle = 0.0f;
		}
		// [EN] |startTan| >= tw->maxTan: the turning point lies beyond the current best collision angle; nothing in this rotation can beat it.
		// [RU] |startTan| >= tw->maxTan: точка поворота дальше текущего лучшего угла столкновения; за этот поворот его не превзойти.
		else if ( idMath::Fabs( startTan ) >= tw->maxTan ) {
			// never going to get beyond the start tangent during the current rotation
			return false;
		}
		else {
		// [EN] Search for the collision with the epsilon-expanded plane after the turning point; if no root exists, the point grazes the plane at its furthest point, so use startTan.
		// [RU] Ищем столкновение с эпсилон-расширенной плоскостью после точки поворота; если корня нет, точка касается плоскости в самой дальней точке, поэтому берём startTan.
			// calculate collision with epsilon expanded plane
			if ( !RotatePointThroughPlane( tw, point, epsPlane, angle, idMath::Fabs( startTan ), tanHalfAngle ) ) {
				tanHalfAngle = startTan;
			}
		}
	}
	// [EN] Not inside the epsilon band: the point starts in front of the plane (outside the tolerance). Find the first crossing of the epsilon plane from tangent 0; if there is no real solution, the point never reaches it during this rotation -> return false.
	// [RU] Вне эпсилон-полосы: точка стартует перед плоскостью (вне допуска). Ищем первое пересечение эпсилон-плоскости начиная с тангенса 0; если действительного решения нет, точка не достигает её за поворот -> false.
	else {
		// [RU] вычисляем столкновение с эпсилон-расширенной плоскостью
		// calculate collision with epsilon expanded plane
		if ( !RotatePointThroughPlane( tw, point, epsPlane, angle, 0.0f, tanHalfAngle ) ) {
			return false;
		}
	}

	// [EN] Compute the actual collision point: start from point and, if the tangent is non-zero, rotate it around the rotation axis (tw->origin, tw->axis) with CM_RotatePoint. When the tangent is 0 the point is already at the collision position.
	// [RU] Вычисляем фактическую точку столкновения: начинаем с point и, если тангенс не нулевой, поворачиваем её вокруг оси вращения (tw->origin, tw->axis) через CM_RotatePoint. При нулевом тангенсе точка уже в позиции столкновения.
	// calculate collision point
	collisionPoint = point;
	if ( tanHalfAngle != 0.0f ) {
		CM_RotatePoint( collisionPoint, tw->origin, tw->axis, tanHalfAngle );
	}
	// [EN] Direction of motion at the collision point, computed around the caller-supplied origin (the rotation origin projected into the point's rotation plane; only the perpendicular offset matters in the cross product with the axis). Sign adjusted for negative angles.
	// [RU] Направление движения в точке столкновения, вычисленное относительно переданного origin (центр вращения, спроецированный в плоскость вращения точки; в векторном произведении с осью важна только перпендикулярная составляющая). Знак корректируется для отрицательных углов.
	// calculate direction of motion at collision point
	// [RU] вычисляем направление движения в точке столкновения
	endDir = ( collisionPoint - origin ).Cross( tw->axis );
	if ( angle < 0.0f ) {
		endDir = -endDir;
	}
	return true;
}

/*
================
idCollisionModelManagerLocal::RotateTrmVertexThroughPolygon
================
*/
/*
===================
[EN] RotateTrmVertexThroughPolygon: tests one rotating trace-model vertex against one collision-model polygon and records the earliest contact in tw->maxTan / tw->trace. Rejects: for a convex trm crossed by the rotation axis, vertices already behind the polygon plane cannot collide within a half-turn; the vertex rotation bounds must overlap the polygon bounds and cross the polygon plane. Then RotatePointThroughEpsilonPlane finds the candidate tangent, collision point and direction of motion along the plane. If the candidate is earlier than tw->maxTan, a Pluecker ray through collisionPoint along endDir is checked against every polygon edge (using cached edge Pluecker coordinates) to ensure the point lies inside the convex polygon. On success it stores a CONTACT_TRMVERTEX contact with the polygon plane, polygon contents/material, modelFeature = polygon pointer reinterpreted as int, trmFeature = vertex index, point = collisionPoint. Original quirk: the vertexNum parameter is never used in the body (trmFeature is computed as v - tw->vertices).
[RU] RotateTrmVertexThroughPolygon: проверяет одну вращающуюся вершину модели трассировки против одного полигона коллизионной модели и сохраняет самый ранний контакт в tw->maxTan / tw->trace. Отсечения: для выпуклой trm, пронзённой осью вращения, вершины уже за плоскостью полигона не могут столкнуться за пол-оборота; габариты вращения вершины должны пересекать габариты полигона и пересекать плоскость полигона. Затем RotatePointThroughEpsilonPlane находит тангенс-кандидат, точку столкновения и направление движения вдоль плоскости. Если кандидат раньше tw->maxTan, луч Плюккера через collisionPoint вдоль endDir проверяется против каждого ребра полигона (по кэшированным координатам Плюккера) — точка должна лежать внутри выпуклого полигона. При успехе сохраняется контакт CONTACT_TRMVERTEX с плоскостью полигона, contents/material полигона, modelFeature — указатель на полигон, переинтерпретированный как int, trmFeature — индекс вершины, point = collisionPoint. Оригинальная особенность: параметр vertexNum в теле функции нигде не используется (trmFeature считается как v - tw->vertices).
@param tw [EN] Collision work structure with trm vertex data and current best result. [RU] Рабочая структура с данными вершин trm и текущим лучшим результатом.
@param poly [EN] Model polygon being tested. [RU] Проверяемый полигон модели.
@param v [EN] Rotating trace-model vertex (entry in tw->vertices). [RU] Вращающаяся вершина модели трассировки (элемент tw->vertices).
@param vertexNum [EN] Index of the vertex in tw->vertices; unused in the original body (kept in signature). [RU] Индекс вершины в tw->vertices; в оригинальном теле не используется (оставлен в сигнатуре).
@return [EN] Nothing; possibly lowers tw->maxTan and overwrites tw->trace contact fields. [RU] Ничего; может уменьшить tw->maxTan и перезаписать поля контакта tw->trace.
===================
*/
void idCollisionModelManagerLocal::RotateTrmVertexThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *poly, cm_trmVertex_t *v, int vertexNum ) {
	// [EN] i = polygon edge index.
	// [RU] i — индекс ребра полигона.
	int i;
	// [EN] tanHalfAngle = tangent of half the candidate collision angle returned by RotatePointThroughEpsilonPlane (always non-negative |tan| here because that function receives tw->angle directly and returns signed tangent; Fabs is used below for the comparison).
	// [RU] tanHalfAngle — тангенс половины угла-кандидата столкновения из RotatePointThroughEpsilonPlane (для сравнения ниже используется Fabs).
	float tanHalfAngle;
	// [EN] endDir = direction of motion at the collision point (orientation of the Pluecker ray used for the inside-polygon test); collisionPoint = candidate collision point.
	// [RU] endDir — направление движения в точке столкновения (ориентация луча Плюккера для проверки «внутри полигона»); collisionPoint — точка-кандидат столкновения.
	idVec3 endDir, collisionPoint;
	// [EN] pl = Pluecker coordinates of the ray through collisionPoint along endDir.
	// [RU] pl — координаты Плюккера луча через collisionPoint вдоль endDir.
	idPluecker pl;

	// [EN] Half-turn pruning: polygonSide is 1 when the vertex is behind the polygon plane. For a convex trm pierced by the rotation axis, a vertex that starts behind the plane cannot swing to the front side within a <=180 degree rotation.
	// [RU] Отсечение полуоборота: polygonSide равен 1, когда вершина за плоскостью полигона. Для выпуклой trm, пронзённой осью вращения, вершина, начавшая за плоскостью, не выйдет на лицевую сторону за поворот <= 180 градусов.
	// if the trm vertex is behind the polygon plane it cannot collide with the polygon within a 180 degrees rotation
	// [RU] если вершина trm за плоскостью полигона, она не может столкнуться с полигоном за поворот в 180 градусов
	if ( tw->isConvex && tw->axisIntersectsTrm && v->polygonSide ) {
		return;
	}

	// [RU] если габариты вращения вершины trm не пересекают габариты полигона — пропускаем
	// if the trace model vertex rotation bounds do not intersect the polygon bounds
	if ( !v->rotationBounds.IntersectsBounds( poly->bounds ) ) {
		return;
	}

	// [RU] габариты вращения вершины должны пересекать плоскость полигона
	// vertex rotation bounds should cross polygon plane
	if ( v->rotationBounds.PlaneSide( poly->plane ) != SIDE_CROSS ) {
		return;
	}

	// [EN] Rotate the trm vertex v through the epsilon-expanded polygon plane: returns the first collision angle tangent (tanHalfAngle), the collision point and the motion direction there (endDir). If false, the vertex never reaches the plane in this rotation.
	// [RU] Вращаем вершину trm v через эпсилон-расширенную плоскость полигона: функция возвращает тангенс первого угла столкновения (tanHalfAngle), точку столкновения и направление движения в ней (endDir). Если false — вершина не достигает плоскости за этот поворот.
	// rotate the vertex through the epsilon plane
	// [RU] вращаем вершину через эпсилон-плоскость
	if ( !RotatePointThroughEpsilonPlane( tw, v->p, v->endp, poly->plane, tw->angle, v->rotationOrigin,
											tanHalfAngle, collisionPoint, endDir ) ) {
		return;
	}

	// [EN] The candidate must beat the current best (|tanHalfAngle| < tw->maxTan). The plane test only says the vertex crossed the infinite plane, so verify that the crossing point lies inside the convex polygon: build a Pluecker ray through collisionPoint along endDir and compare it with every polygon edge from the precomputed cache. In a convex polygon, passing inside means being on the correct side of every edge: for a negative edgeNum the permuted inner product must be <= 0 (positive means outside), for a positive edgeNum it must be >= 0 (negative means outside); any violation returns immediately.
	// [RU] Кандидат должен быть раньше текущего лучшего (|tanHalfAngle| < tw->maxTan). Проверка плоскости говорит лишь о пересечении бесконечной плоскости, поэтому убеждаемся, что точка пересечения внутри выпуклого полигона: строим луч Плюккера через collisionPoint вдоль endDir и сравниваем с каждым ребром полигона из кэша. Для выпуклого полигона «внутри» означает быть с правильной стороны каждого ребра: при отрицательном edgeNum переставленное скалярное произведение должно быть <= 0 (положительное — снаружи), при положительном edgeNum — >= 0 (отрицательное — снаружи); любое нарушение сразу возвращает управление.
	if ( idMath::Fabs( tanHalfAngle ) < tw->maxTan ) {
		// [RU] проверяем, что 'collisionPoint', движущаяся вдоль 'endDir', проходит между рёбрами полигона
		// verify if 'collisionPoint' moving along 'endDir' moves between polygon edges
		// [EN] FromRay builds the Pluecker line through collisionPoint in direction endDir. The polygon edge cache stores edges in canonical direction (vertex 0 -> vertex 1), while poly->edges[i] sign gives the winding direction; hence the sign test differs for negative and positive edge numbers.
		// [RU] FromRay строит прямую Плюккера через collisionPoint в направлении endDir. Кэш рёбер полигона хранит рёбра в каноническом направлении (вершина 0 -> вершина 1), а знак poly->edges[i] задаёт направление обхода; поэтому проверка знака различается для отрицательных и положительных номеров рёбер.
		pl.FromRay( collisionPoint, endDir );
		for ( i = 0; i < poly->numEdges; i++ ) {
			if ( poly->edges[i] < 0 ) {
				if ( pl.PermutedInnerProduct( tw->polygonEdgePlueckerCache[i] ) > 0.0f ) {
					return;
				}
			}
			else {
				if ( pl.PermutedInnerProduct( tw->polygonEdgePlueckerCache[i] ) < 0.0f ) {
					return;
				}
			}
		}
		// [EN] Store the contact: maxTan becomes |tanHalfAngle|; the contact plane is the polygon plane (normal and dist copied directly); contents and material come from the polygon; CONTACT_TRMVERTEX says the hit was produced by a trm vertex passing through a model polygon; modelFeature stores the polygon pointer reinterpreted as an integer (same original convention as in CollisionModel_translate.cpp); trmFeature is the index of the vertex in tw->vertices (computed here as v - tw->vertices, since vertexNum is unused); point is the collision point. Original quirk: the vertexNum argument is never referenced in this function.
		// [RU] Сохраняем контакт: maxTan становится |tanHalfAngle|; плоскость контакта — плоскость полигона (нормаль и dist копируются напрямую); contents и material берутся у полигона; CONTACT_TRMVERTEX означает попадание вершины trm через полигон модели; modelFeature хранит указатель на полигон, переинтерпретированный как целое (то же оригинальное соглашение, что в CollisionModel_translate.cpp); trmFeature — индекс вершины в tw->vertices (считается здесь как v - tw->vertices, т.к. vertexNum не используется); point — точка столкновения. Оригинальная особенность: аргумент vertexNum в этой функции нигде не упоминается.
		tw->maxTan = idMath::Fabs( tanHalfAngle );
		// [RU] плоскость столкновения — плоскость полигона
		// collision plane is the polygon plane
		tw->trace.c.normal = poly->plane.Normal();
		tw->trace.c.dist = poly->plane.Dist();
		tw->trace.c.contents = poly->contents;
		tw->trace.c.material = poly->material;
		tw->trace.c.type = CONTACT_TRMVERTEX;
		// [EN] Original pointer-to-int trick: the polygon pointer bits are stored in modelFeature (for CONTACT_TRMVERTEX the model feature is a polygon pointer, unlike CONTACT_EDGE which stores an edge number).
		// [RU] Оригинальный приём «указатель как int»: биты указателя на полигон сохраняются в modelFeature (для CONTACT_TRMVERTEX признак модели — указатель на полигон, в отличие от CONTACT_EDGE, где хранится номер ребра).
		tw->trace.c.modelFeature = *reinterpret_cast<int *>(&poly);
		tw->trace.c.trmFeature = v - tw->vertices;
		tw->trace.c.point = collisionPoint;
	}
}

/*
================
idCollisionModelManagerLocal::RotateVertexThroughTrmPolygon
================
*/
/*
===================
[EN] RotateVertexThroughTrmPolygon: the "relative motion" counterpart of RotateTrmVertexThroughPolygon. Instead of rotating the trm forward, a static model vertex v is treated as rotating backwards (by -tw->angle, see tw->modelVertexRotation) through a trm polygon. Rejects: for a convex trm pierced by the axis, vertices behind the trm polygon plane cannot collide within a half-turn; the model vertex must be inside the trm polygon's swept rotation bounds; vertices on the rotation axis are skipped. It computes the model vertex end position, calls RotatePointThroughEpsilonPlane with angle = -tw->angle and the trm polygon's plane, and if the candidate is earlier than tw->maxTan checks with a Pluecker ray that the collision point lies inside the trm polygon. On success stores a CONTACT_MODELVERTEX contact whose plane is the flipped trm polygon plane. Original quirks: the computed collisionPoint is never used afterwards; the stored contact point is v->p (model vertex at the start of the rotation) and dist is computed from v->p as well; contents/material are taken from the model polygon poly passed in.
[RU] RotateVertexThroughTrmPolygon: «обратная» по относительному движению функция к RotateTrmVertexThroughPolygon. Вместо вращения trm вперёд неподвижная вершина модели v рассматривается как вращающаяся назад (на -tw->angle, см. tw->modelVertexRotation) через полигон trm. Отсечения: для выпуклой trm, пронзённой осью, вершины за плоскостью полигона trm не могут столкнуться за пол-оборота; вершина модели должна быть внутри заметаемых габаритов вращения полигона trm; вершины на оси вращения пропускаются. Вычисляется конечная позиция вершины модели, вызывается RotatePointThroughEpsilonPlane с углом -tw->angle и плоскостью полигона trm, и если кандидат раньше tw->maxTan, лучом Плюккера проверяется, что точка столкновения внутри полигона trm. При успехе сохраняется контакт CONTACT_MODELVERTEX, плоскость которого — развёрнутая плоскость полигона trm. Оригинальные особенности: вычисленная collisionPoint далее нигде не используется; сохранённая точка контакта — v->p (вершина модели в начале поворота), и dist тоже считается от v->p; contents/material берутся у полигона модели poly.
@param tw [EN] Collision work structure with trm edges/polygons and current best result. [RU] Рабочая структура с рёбрами/полигонами trm и текущим лучшим результатом.
@param trmpoly [EN] Trace-model polygon being passed through. [RU] Полигон модели трассировки, через который проходит вершина.
@param poly [EN] Model polygon owning the vertex (source of contents/material only). [RU] Полигон модели, которому принадлежит вершина (источник только contents/material).
@param v [EN] Model vertex rotating in the relative frame. [RU] Вершина модели, вращающаяся в относительной системе.
@param rotationOrigin [EN] Rotation origin projected into the rotation plane through this vertex. [RU] Центр вращения, спроецированный в плоскость вращения через эту вершину.
@return [EN] Nothing; possibly lowers tw->maxTan and overwrites tw->trace contact fields. [RU] Ничего; может уменьшить tw->maxTan и перезаписать поля контакта tw->trace.
===================
*/
void idCollisionModelManagerLocal::RotateVertexThroughTrmPolygon( cm_traceWork_t *tw, cm_trmPolygon_t *trmpoly, cm_polygon_t *poly, cm_vertex_t *v, idVec3 &rotationOrigin ) {
	// [EN] i = trm polygon edge index; edgeNum = signed trm edge number from trmpoly->edges.
	// [RU] i — индекс ребра полигона trm; edgeNum — знаковый номер ребра trm из trmpoly->edges.
	int i, edgeNum;
	// [EN] tanHalfAngle = tangent of half the candidate collision angle from RotatePointThroughEpsilonPlane (angle passed is -tw->angle).
	// [RU] tanHalfAngle — тангенс половины угла-кандидата столкновения из RotatePointThroughEpsilonPlane (передаётся угол -tw->angle).
	float tanHalfAngle;
	// [EN] dir = (v->p - rotationOrigin), used only to detect a vertex lying on the rotation axis; endp = model vertex position after the full relative rotation; endDir = motion direction at the collision point; collisionPoint = computed collision point (filled by RotatePointThroughEpsilonPlane but never read afterwards — original quirk).
	// [RU] dir — (v->p - rotationOrigin), используется только для обнаружения вершины на оси вращения; endp — положение вершины модели после полного относительного поворота; endDir — направление движения в точке столкновения; collisionPoint — вычисленная точка столкновения (заполняется RotatePointThroughEpsilonPlane, но далее не читается — оригинальная особенность).
	idVec3 dir, endp, endDir, collisionPoint;
	// [EN] pl = Pluecker coordinates of the ray through collisionPoint along endDir for the inside-trm-polygon test.
	// [RU] pl — координаты Плюккера луча через collisionPoint вдоль endDir для проверки «внутри полигона trm».
	idPluecker pl;
	// [EN] edge = trm edge data (tw->edges[abs(edgeNum)]) used in the inside-polygon test.
	// [RU] edge — данные ребра trm (tw->edges[abs(edgeNum)]) для проверки «внутри полигона».
	cm_trmEdge_t *edge;

	// [RU] если вершина полигона модели за плоскостью плоскости trm, она не может столкнуться с полигоном trm за поворот в 180 градусов
	// if the polygon vertex is behind the trm plane it cannot collide with the trm polygon within a 180 degrees rotation
	if ( tw->isConvex && tw->axisIntersectsTrm && trmpoly->plane.Distance( v->p ) < 0.0f ) {
		return;
	}

	// [RU] если вершина модели вне габаритов вращения полигона trm — пропускаем
	// if the model vertex is outside the trm polygon rotation bounds
	if ( !trmpoly->rotationBounds.ContainsPoint( v->p ) ) {
		return;
	}

	// [EN] If the model vertex lies on the rotation axis, it does not move during rotation, so it cannot sweep across the trm polygon -> skip. dir is perpendicular to the axis (from projected origin to the vertex), so its squared length is the squared distance from the vertex to the axis.
	// [RU] Если вершина модели лежит на оси вращения, она при вращении не движется и не может «провести» по полигону trm -> пропускаем. dir перпендикулярен оси (от спроецированного центра к вершине), поэтому квадрат его длины — квадрат расстояния от вершины до оси.
	// if the rotation axis goes through the polygon vertex
	// [RU] если ось вращения проходит через вершину полигона — пропускаем
	dir = v->p - rotationOrigin;
	if ( dir * dir < ROTATION_AXIS_EPSILON * ROTATION_AXIS_EPSILON ) {
		return;
	}

	// [EN] Compute where the model vertex ends up after the full relative rotation: tw->modelVertexRotation is the inverse rotation by -tw->angle around the same model-space origin and axis (see Rotation180). Because the trm is kept static in this test, the model vertex moves backwards relative to it.
	// [RU] Вычисляем, где вершина модели окажется после полного относительного поворота: tw->modelVertexRotation — обратное вращение на -tw->angle вокруг тех же модельных центра и оси (см. Rotation180). Так как в этом тесте trm считается неподвижной, вершина модели движется назад относительно неё.
	// calculate vertex end position
	// [RU] вычисляем конечную позицию вершины
	endp = v->p;
	tw->modelVertexRotation.RotatePoint( endp );

	// [EN] Reuse the point-vs-epsilon-plane routine with the opposite angle (-tw->angle) and the trm polygon plane: the model vertex is treated as a rotating point colliding with the trm polygon. If it returns false, this trm polygon is not hit.
	// [RU] Переиспользуем процедуру «точка против эпсилон-плоскости» с противоположным углом (-tw->angle) и плоскостью полигона trm: вершина модели рассматривается как вращающаяся точка, сталкивающаяся с полигоном trm. Если вернулось false, этот полигон trm не задет.
	// rotate the vertex through the epsilon plane
	// [RU] вращаем вершину через эпсилон-плоскость
	if ( !RotatePointThroughEpsilonPlane( tw, v->p, endp, trmpoly->plane, -tw->angle, rotationOrigin,
											tanHalfAngle, collisionPoint, endDir ) ) {
		return;
	}

	// [EN] Candidate must be earlier than the current best (|tanHalfAngle| < tw->maxTan). The plane crossing is valid only if the collision point lies inside the trm polygon: build a Pluecker ray through collisionPoint along endDir and compare against every edge of the trm polygon using edge->pl (trm polygon edge numbers in trmpoly->edges are signed exactly like model polygon edges).
	// [RU] Кандидат должен быть раньше текущего лучшего (|tanHalfAngle| < tw->maxTan). Пересечение плоскости действительно, только если точка столкновения внутри полигона trm: строим луч Плюккера через collisionPoint вдоль endDir и сравниваем с каждым ребром полигона trm через edge->pl (номера рёбер полигона trm в trmpoly->edges знаковые, как у полигонов модели).
	if ( idMath::Fabs( tanHalfAngle ) < tw->maxTan ) {
		// [RU] проверяем, что 'collisionPoint', движущаяся вдоль 'endDir', проходит между рёбрами полигона
		// verify if 'collisionPoint' moving along 'endDir' moves between polygon edges
		// [EN] The ray's Pluecker coordinates; trm polygon edges use sign conventions identical to model polygon edges because the trm winding order is preserved.
		// [RU] Координаты Плюккера луча; рёбра полигона trm используют те же соглашения о знаках, что и рёбра полигона модели, т.к. порядок обхода trm сохраняется.
		pl.FromRay( collisionPoint, endDir );
		for ( i = 0; i < trmpoly->numEdges; i++ ) {
			edgeNum = trmpoly->edges[i];
			edge = tw->edges + abs(edgeNum);
			if ( edgeNum < 0 ) {
				if ( pl.PermutedInnerProduct( edge->pl ) > 0.0f ) {
					return;
				}
			}
			else {
				if ( pl.PermutedInnerProduct( edge->pl ) < 0.0f ) {
					return;
				}
			}
		}
		// [EN] Original quirks: the collisionPoint computed by RotatePointThroughEpsilonPlane is never used to fill the contact; the stored point is v->p (the model vertex at the start of the rotation) and dist is computed from v->p too. Contact plane is the flipped trm polygon plane (-trmpoly->plane.Normal()), because in the relative-motion frame the model vertex approaches the trm face from the opposite side; but dist = normal·v->p (a plane through the model vertex position, not through collisionPoint). contents/material come from the model polygon poly; CONTACT_MODELVERTEX says a model vertex hit a trm polygon; modelFeature = index of v in tw->model->vertices; trmFeature = index of trmpoly in tw->polys.
		// [RU] Оригинальные особенности: вычисленная RotatePointThroughEpsilonPlane точка collisionPoint никак не используется для контакта; сохраняемая точка — v->p (вершина модели в начале поворота), и dist тоже считается от v->p. Плоскость контакта — развёрнутая плоскость полигона trm (-trmpoly->plane.Normal()), потому что в системе относительного движения вершина модели подходит к грани trm с противоположной стороны; но dist = normal·v->p (плоскость через позицию вершины модели, а не через collisionPoint). contents/material берутся у полигона модели poly; CONTACT_MODELVERTEX означает попадание вершины модели в полигон trm; modelFeature — индекс v в tw->model->vertices; trmFeature — индекс trmpoly в tw->polys.
		tw->maxTan = idMath::Fabs( tanHalfAngle );
		// [RU] плоскость столкновения — развёрнутая плоскость полигона trm
		// collision plane is the flipped trm polygon plane
		tw->trace.c.normal = -trmpoly->plane.Normal();
		tw->trace.c.dist = tw->trace.c.normal * v->p;
		tw->trace.c.contents = poly->contents;
		tw->trace.c.material = poly->material;
		tw->trace.c.type = CONTACT_MODELVERTEX;
		tw->trace.c.modelFeature = v - tw->model->vertices;
		tw->trace.c.trmFeature = trmpoly - tw->polys;
		tw->trace.c.point = v->p;
	}
}

/*
================
idCollisionModelManagerLocal::RotateTrmThroughPolygon

  returns true if the polygon blocks the complete rotation
================
*/
/*
===================
[EN] RotateTrmThroughPolygon: tests the whole rotating trace model against one collision-model polygon (or the single vertex 0 in point-trace mode) and updates tw->maxTan/tw->trace with any earlier contact found. It rejects polygons already checked in this query (checkcount), polygons without matching contents flags, polygons whose bounds miss tw->bounds, polygons too far from the rotation heart plane, and polygons not crossed by the rotation bounds (PLANESIDE_CROSS required; for a convex model PLANESIDE_FRONT triggers tw->quickExit and returns true to stop the BSP walk early). For the polygon it caches per-vertex polygonSide values, Pluecker coordinates of every polygon edge, and projected rotation origins of polygon vertices, then dispatches to RotateTrmVertexThroughPolygon, RotateTrmEdgeThroughPolygon and, for model vertices, RotateVertexThroughTrmPolygon (against every used trm polygon). Returns true if tw->maxTan became 0 (this polygon blocks rotation at the current angle) or if the convex quick-exit was triggered (caller stops traversal); otherwise false.
[RU] RotateTrmThroughPolygon: проверяет всю вращающуюся модель трассировки против одного полигона коллизионной модели (или одной вершины 0 в режиме трассировки точки) и обновляет tw->maxTan/tw->trace, если найдено более раннее столкновение. Отсеиваются полигоны, уже проверенные в этом запросе (checkcount), полигоны без подходящих флагов содержимого, полигоны, габариты которых не пересекают tw->bounds, слишком далёкие от сердечной плоскости вращения и полигоны, чью плоскость не пересекают габариты вращения (нужен PLANESIDE_CROSS; для выпуклой модели PLANESIDE_FRONT включает tw->quickExit и возвращает true для ранней остановки обхода BSP). Для полигона кэшируются значения polygonSide по вершинам, координаты Плюккера каждого ребра полигона и спроецированные центры вращения вершин полигона, затем вызываются RotateTrmVertexThroughPolygon, RotateTrmEdgeThroughPolygon и для вершин модели RotateVertexThroughTrmPolygon (против каждого используемого полигона trm). Возвращает true, если tw->maxTan стал нулём (полигон блокирует вращение на текущем угле) или если сработал быстрый выход для выпуклой модели (вызывающий код прекращает обход); иначе false.
@param tw [EN] Collision work structure with trm geometry, bounds, current best tangent and result. [RU] Рабочая структура с геометрией trm, габаритами, текущим лучшим тангенсом и результатом.
@param p [EN] Model polygon to test against. [RU] Проверяемый полигон модели.
@return [EN] true if tw->maxTan == 0 (collision at the current angle stops rotation) or the convex quickExit was set; false otherwise. [RU] true, если tw->maxTan == 0 (столкновение на текущем угле останавливает вращение) или установлен quickExit для выпуклой модели; иначе false.
===================
*/
bool idCollisionModelManagerLocal::RotateTrmThroughPolygon( cm_traceWork_t *tw, cm_polygon_t *p ) {
	// [EN] i = polygon edge / trm vertex / loop counter; j = trm polygon loop / coordinate counter; k = endpoint selector 0..1 of a polygon edge; edgeNum = signed edge number from p->edges.
	// [RU] i — счётчик рёбер полигона / вершин trm / циклов; j — счётчик полигонов trm / координат; k — выбор конца 0..1 ребра полигона; edgeNum — знаковый номер ребра из p->edges.
	int i, j, k, edgeNum;
	// [EN] d = generic scratch float: signed distance of a trm vertex to the polygon plane, then plane distance of the polygon bounds to the heart plane (reused — original style).
	// [RU] d — универсальная временная float-переменная: знаковое расстояние вершины trm до плоскости полигона, затем расстояние габаритов полигона до сердечной плоскости (переиспользуется — оригинальный стиль).
	float d;
	// [EN] bv = current trm vertex (tw->vertices[i]).
	// [RU] bv — текущая вершина trm (tw->vertices[i]).
	cm_trmVertex_t *bv;
	// [EN] be = current trm edge (tw->edges[i], 1-based).
	// [RU] be — текущее ребро trm (tw->edges[i], нумерация с 1).
	cm_trmEdge_t *be;
	// [EN] bp = current trm polygon (tw->polys[j]).
	// [RU] bp — текущий полигон trm (tw->polys[j]).
	cm_trmPolygon_t *bp;
	// [EN] v = current collision-model vertex.
	// [RU] v — текущая вершина коллизионной модели.
	cm_vertex_t *v;
	// [EN] e = current collision-model edge (tw->model->edges[abs(edgeNum)]).
	// [RU] e — текущее ребро коллизионной модели (tw->model->edges[abs(edgeNum)]).
	cm_edge_t *e;
	// [EN] rotationOrigin = pointer to the cached projected rotation origin for the current polygon vertex (element of tw->polygonRotationOriginCache).
	// [RU] rotationOrigin — указатель на кэшированный спроецированный центр вращения текущей вершины полигона (элемент tw->polygonRotationOriginCache).
	idVec3 *rotationOrigin;

	// [EN] Each polygon is tested at most once per query: checkcount holds the checkCount value of the query that last processed it. The polygon is marked as checked before all early rejects, so even rejected polygons count as visited.
	// [RU] Каждый полигон проверяется не более раза за запрос: checkcount хранит значение checkCount того запроса, который его обработал. Полигон помечается проверенным до всех ранних выходов, поэтому даже отсеянные полигоны считаются посещёнными.
	// if already checked this polygon
	// [RU] если этот полигон уже проверялся в текущем запросе
	if ( p->checkcount == idCollisionModelManagerLocal::checkCount ) {
		return false;
	}
	p->checkcount = idCollisionModelManagerLocal::checkCount;

	// [EN] Contents filter: p->contents is the bit mask of what lies behind the polygon; tw->contents is the mask the trace is interested in. If their bitwise AND is zero, hitting this polygon cannot produce a contact of a wanted type.
	// [RU] Фильтр содержимого: p->contents — битовая маска того, что находится за полигоном; tw->contents — маска того, что интересует трассировку. Если побитовое И равно нулю, попадание в этот полигон не даст контакта нужного типа.
	// if this polygon does not have the right contents behind it
	// [RU] если за этим полигоном нет нужного типа содержимого
	if ( !(p->contents & tw->contents) ) {
		return false;
	}

	// [RU] если габариты трассировки не пересекают габариты полигона
	// if the the trace bounds do not intersect the polygon bounds
	if ( !tw->bounds.IntersectsBounds( p->bounds ) ) {
		return false;
	}

	// [EN] Back-face culling for convex trace models. A convex shape cannot touch the back side of a plane it lies completely behind. If the trm reference point (tw->start) is behind the polygon plane and the rotation axis passes through the trm (axisIntersectsTrm: the whole trm spins around an axis inside it), the polygon can never be hit -> return false.
	// [EN] Original incomplete code: in the other case (axis does not intersect the trm) the else branch contains only a comment describing an intended extra test ("direction of motion at start and end ... intersections of the rotation axis with the expanded heart planes ...") and is EMPTY — that optimization was never implemented. Later bounds and heart-plane checks still reject many such polygons.
	// [RU] Отсечение обратных сторон для выпуклых моделей трассировки. Выпуклая фигура не может коснуться обратной стороны плоскости, за которой целиком лежит. Если опорная точка trm (tw->start) находится за плоскостью полигона и ось вращения пересекает trm (axisIntersectsTrm: вся trm вращается вокруг оси внутри неё), полигон никогда не будет задет -> return false.
	// [RU] Оригинальный незавершённый код: в другом случае (ось не пересекает trm) ветка else содержит только комментарий с описанием задуманной дополнительной проверки («направление движения в начале и конце ... пересечения оси вращения с расширенными сердечными плоскостями ...») и ПУСТА — эта оптимизация так и не была реализована. Последующие проверки габаритов и сердечной плоскости всё равно отсеивают многие такие полигоны.
	// back face culling
	// [RU] отсечение обратных сторон
	if ( tw->isConvex ) {
	// [RU] если центр выпуклой trm находится за плоскостью полигона
		// if the center of the convex trm is behind the polygon plane
		// [EN] p->plane.Distance(tw->start) < 0 means the trm reference point is on the back side of the polygon plane.
		// [RU] p->plane.Distance(tw->start) < 0 означает, что опорная точка trm находится с обратной стороны плоскости полигона.
		if ( p->plane.Distance( tw->start ) < 0.0f ) {
		// [RU] если ось вращения пересекает модель трассировки
			// if the rotation axis intersects the trace model
			if ( tw->axisIntersectsTrm ) {
				return false;
			}
			else {
			// [EN] Translation of the original comment above: "if the direction of motion at the start and end position of the center of the trm both go towards or away from the polygon plane, or if the intersections of the rotation axis with the expanded heart planes are both in front of the polygon plane".
			// [RU] Перевод оригинального комментария выше: «если направления движения в начальной и конечной позициях центра trm обе направлены к плоскости полигона или от неё, либо если пересечения оси вращения с расширенными сердечными плоскостями обе находятся перед плоскостью полигона».
			// [EN] Original quirk: the else block contains no code implementing this test.
			// [RU] Оригинальная особенность: в блоке else нет кода, реализующего эту проверку.
				// if the direction of motion at the start and end position of the
				// center of the trm both go towards or away from the polygon plane
				// or if the intersections of the rotation axis with the expanded heart planes
				// are both in front of the polygon plane
			}
		}
	}

	// [EN] Heart plane rejection: tw->heartPlane1 is perpendicular to the rotation axis through tw->start. Rotation keeps every point's axial coordinate, so the whole trm stays within tw->maxDistFromHeartPlane1 of this plane. p->bounds.PlaneDistance(heartPlane1) is the signed distance of the polygon bounds to the plane; if its absolute value exceeds the allowed band, the polygon can never be touched -> skip.
	// [RU] Отсечение по сердечной плоскости: tw->heartPlane1 перпендикулярна оси вращения и проходит через tw->start. Вращение сохраняет осевую координату каждой точки, поэтому вся trm остаётся в пределах tw->maxDistFromHeartPlane1 от этой плоскости. p->bounds.PlaneDistance(heartPlane1) — знаковое расстояние габаритов полигона до плоскости; если модуль больше допустимой полосы, полигон никогда не будет задет -> пропускаем.
	// if the polygon is too far from the first heart plane
	// [RU] если полигон слишком далёк от первой сердечной плоскости
	d = p->bounds.PlaneDistance( tw->heartPlane1 );
	if ( idMath::Fabs(d) > tw->maxDistFromHeartPlane1 ) {
		return false;
	}

	// [EN] Rotation bounds vs polygon plane: PLANESIDE_CROSS means the swept AABB straddles the plane (the only case where rotating trm can cut through the polygon). PLANESIDE_FRONT means the whole sweep is in front of the plane; for a convex collision model everything lies behind this supporting plane, so nothing can be hit: set tw->quickExit and return true to abort the whole BSP traversal early. Any other case (PLANESIDE_BACK or PLANESIDE_ON) means the polygon faces away or is unreachable -> skip.
	// [RU] Габариты вращения против плоскости полигона: PLANESIDE_CROSS означает, что заметаемый AABB пересекает плоскость (только в этом случае вращающаяся trm может пересечь полигон). PLANESIDE_FRONT означает, что весь заметаемый объём перед плоскостью; для выпуклой коллизионной модели всё лежит за этой опорной плоскостью, поэтому попасть ни во что нельзя: ставим tw->quickExit и возвращаем true для ранней остановки обхода всего BSP-дерева. Остальные случаи (PLANESIDE_BACK/PLANESIDE_ON) означают, что полигон обращён от нас или недостижим -> пропускаем.
	// rotation bounds should cross polygon plane
	// [RU] габариты вращения должны пересекать плоскость полигона
	switch( tw->bounds.PlaneSide( p->plane ) ) {
		case PLANESIDE_CROSS:
			break;
		case PLANESIDE_FRONT:
			if ( tw->model->isConvex ) {
				tw->quickExit = true;
				return true;
			}
		default:
			return false;
	}

	// [EN] Cache which side of the polygon plane each trm vertex starts on: FLOATSIGNBITSET(d) extracts the sign bit of the float distance, giving 1 for a negative distance (behind the polygon plane, back side) and 0 otherwise. It is stored as an integer in bv->polygonSide and later combined with bitwise AND in RotateTrmEdgeThroughPolygon / checked directly in RotateTrmVertexThroughPolygon.
	// [RU] Кэшируем, с какой стороны плоскости полигона стартует каждая вершина trm: FLOATSIGNBITSET(d) извлекает знаковый бит float-расстояния, давая 1 при отрицательном расстоянии (за плоскостью полигона, обратная сторона) и 0 иначе. Хранится как целое в bv->polygonSide и позже используется через побитовое И в RotateTrmEdgeThroughPolygon / напрямую в RotateTrmVertexThroughPolygon.
	for ( i = 0; i < tw->numVerts; i++ ) {
		bv = tw->vertices + i;
		// [RU] вычисляем, с какой стороны плоскости полигона находится эта вершина
		// calculate polygon side this vertex is on
		// [EN] FLOATSIGNBITSET returns 1 for a negative float (behind the plane) and 0 for non-negative; the result is kept as int in polygonSide.
		// [RU] FLOATSIGNBITSET возвращает 1 для отрицательного float (за плоскостью) и 0 для неотрицательного; результат хранится как int в polygonSide.
		d = p->plane.Distance( bv->p );
		bv->polygonSide = FLOATSIGNBITSET( d );
	}

	// [EN] Precompute per-polygon-edge data used by the edge/vertex tests below:
	// [EN] - polygonEdgePlueckerCache[i] = Pluecker coordinates of the polygon edge as the line from e->vertexNum[0] to e->vertexNum[1] (canonical edge direction, independent of the signed edgeNum);
	// [EN] - polygonRotationOriginCache[i] = rotation origin projected onto the rotation plane through vertex v, where v is the edge's start vertex in polygon winding order (vertexNum[INTSIGNBITSET(edgeNum)]: vertexNum[0] for positive edgeNum, vertexNum[1] for negative). This projected point is the center of the circular path of that vertex around the rotation axis.
	// [RU] Предвычисляем данные по рёбрам полигона для проверок рёбер/вершин ниже:
	// [RU] - polygonEdgePlueckerCache[i] = координаты Плюккера ребра полигона как прямой из e->vertexNum[0] в e->vertexNum[1] (каноническое направление ребра, не зависит от знака edgeNum);
	// [RU] - polygonRotationOriginCache[i] = центр вращения, спроецированный в плоскость вращения через вершину v, где v — начальная вершина ребра в порядке обхода полигона (vertexNum[INTSIGNBITSET(edgeNum)]: vertexNum[0] для положительного edgeNum, vertexNum[1] для отрицательного). Этот спроецированный центр — центр круговой траектории вершины вокруг оси вращения.
	for ( i = 0; i < p->numEdges; i++ ) {
		edgeNum = p->edges[i];
		e = tw->model->edges + abs(edgeNum);
		// [EN] Select the polygon-winding start vertex of the edge: vertexNum[0] for a positive edgeNum, vertexNum[1] for a negative one (INTSIGNBITSET gives 0/1). This v is used only for the projected rotation origin cache below.
		// [RU] Выбираем начальную вершину ребра в порядке обхода полигона: vertexNum[0] для положительного edgeNum, vertexNum[1] для отрицательного (INTSIGNBITSET даёт 0/1). Эта v используется только для кэша спроецированного центра вращения ниже.
		v = tw->model->vertices + e->vertexNum[INTSIGNBITSET(edgeNum)];

		// [RU] координаты Плюккера для ребра
		// pluecker coordinate for edge
		// [EN] Canonical direction is always vertexNum[0] -> vertexNum[1], regardless of the sign of edgeNum (the sign is handled separately in the inside tests via tw->polygonEdgePlueckerCache).
		// [RU] Каноническое направление всегда vertexNum[0] -> vertexNum[1], независимо от знака edgeNum (знак отдельно учитывается в проверках «внутри» через tw->polygonEdgePlueckerCache).
		tw->polygonEdgePlueckerCache[i].FromLine( tw->model->vertices[e->vertexNum[0]].p,
													tw->model->vertices[e->vertexNum[1]].p );

		// [RU] вычисляем центр вращения, спроецированный в плоскость вращения через вершину
		// calculate rotation origin projected into rotation plane through the vertex
		// [EN] Projection of tw->origin onto the plane perpendicular to tw->axis through v->p: tw->origin + axis*(axis·(v->p - tw->origin)). Rotation of vertex v is a circle around this projected point.
		// [RU] Проекция tw->origin на плоскость, перпендикулярную tw->axis и проходящую через v->p: tw->origin + axis*(axis·(v->p - tw->origin)). Вращение вершины v — окружность вокруг этой спроецированной точки.
		tw->polygonRotationOriginCache[i] = tw->origin + tw->axis * ( tw->axis * ( v->p - tw->origin ) );
	}
	// [EN] Duplicate cache[0] at index numEdges so that the cache[i+k] lookup below can read the origin for the last vertex (k = 1 on the last edge) without an explicit wrap-around check.
	// [RU] Дублируем cache[0] по индексу numEdges, чтобы обращение cache[i+k] ниже могло прочитать центр для последней вершины (k = 1 на последнем ребре) без явной проверки выхода за границу массива.
	// copy first to last so we can easily cycle through
	// [RU] копируем первый элемент в последний, чтобы удобно идти по кругу
	tw->polygonRotationOriginCache[p->numEdges] = tw->polygonRotationOriginCache[0];

	// [EN] Fast path for a point trace: only vertex 0 exists and it is tested against the polygon as a rotating trm vertex. For a full trm trace all used trm vertices and edges are tested, and then polygon vertices are tested against used trm polygons (relative motion).
	// [RU] Быстрый путь для трассировки точки: существует только вершина 0, и она проверяется против полигона как вращающаяся вершина trm. Для полной trm проверяются все используемые вершины и рёбра trm, а затем вершины полигона — против используемых полигонов trm (относительное движение).
	// fast point rotation
	// [RU] быстрый поворот точки
	if ( tw->pointTrace ) {
		RotateTrmVertexThroughPolygon( tw, p, &tw->vertices[0], 0 );
	}
	else {
		// [RU] вращаем вершины trm через полигон
		// rotate trm vertices through polygon
		for ( i = 0; i < tw->numVerts; i++ ) {
			bv = tw->vertices + i;
			if ( bv->used ) {
				RotateTrmVertexThroughPolygon( tw, p, bv, i );
			}
		}

		// [RU] вращаем рёбра trm через полигон
		// rotate trm edges through polygon
		for ( i = 1; i <= tw->numEdges; i++ ) {
			be = tw->edges + i;
			if ( be->used ) {
				RotateTrmEdgeThroughPolygon( tw, p, be );
			}
		}

		// [RU] вращаем все вершины полигона через trm
		// rotate all polygon vertices through the trm
		// [EN] Reverse test direction: instead of rotating trm vertices through the model polygon, each model vertex is treated as rotating backwards (by -tw->angle) through the used trm polygons. Each polygon edge is visited once per query (e->checkcount); internal edges can never collide but both their vertices still have to be processed, so the inner k loop tests both endpoints of every edge, ordering them by XOR with the edge sign bit (k ^ INTSIGNBITSET(edgeNum): k=0 picks the winding start vertex, k=1 the end vertex). Each model vertex is also tested at most once per query (v->checkcount) and skipped if it lies outside tw->bounds (the union of trm polygon rotation bounds).
		// [RU] Обратное направление проверки: вместо вращения вершин trm через полигон модели каждая вершина модели считается вращающейся назад (на -tw->angle) через используемые полигоны trm. Каждое ребро полигона обходится раз за запрос (e->checkcount); внутренние рёбра не могут столкнуться, но обе их вершины всё равно нужно обработать, поэтому внутренний цикл k проверяет оба конца каждого ребра, упорядочивая их через XOR со знаком ребра (k ^ INTSIGNBITSET(edgeNum): k=0 — начальная вершина обхода, k=1 — конечная). Каждая вершина модели также проверяется не более раза за запрос (v->checkcount) и пропускается, если лежит вне tw->bounds (объединения габаритов вращения полигонов trm).
		for ( i = 0; i < p->numEdges; i++ ) {
			edgeNum = p->edges[i];
			e = tw->model->edges + abs(edgeNum);

			if ( e->checkcount == idCollisionModelManagerLocal::checkCount ) {
				continue;
			}
			// [RU] помечаем ребро как проверенное в этом запросе
			// set edge check count
			e->checkcount = idCollisionModelManagerLocal::checkCount;
			// [RU] с внутренними рёбрами столкновение невозможно
			// can never collide with internal edges
			if ( e->internal ) {
				continue;
			}
			// [RU] проверяем обе вершины, потому что внутренние рёбра пропускаются
			// got to check both vertices because we skip internal edges
			for ( k = 0; k < 2; k++ ) {

				v = tw->model->vertices + e->vertexNum[k ^ INTSIGNBITSET(edgeNum)];

				// [RU] если эта вершина уже проверялась
				// if this vertex is already checked
				if ( v->checkcount == idCollisionModelManagerLocal::checkCount ) {
					continue;
				}
				// [RU] помечаем вершину как проверенную в этом запросе
				// set vertex check count
				v->checkcount = idCollisionModelManagerLocal::checkCount;

				// [RU] если вершина вне габаритов вращения trm
				// if the vertex is outside the trm rotation bounds
				if ( !tw->bounds.ContainsPoint( v->p ) ) {
					continue;
				}

				// [EN] Cache index trick: polygonRotationOriginCache[i] is the projected origin of edge i's start vertex; cache[i+1] is the start vertex of the next edge, which is the end vertex of edge i (polygon edges form a closed cycle and cache[numEdges] duplicates cache[0]). So the projected rotation origin for the second vertex (k = 1) is cache[i+1], even on the last edge.
				// [RU] Приём с индексацией кэша: polygonRotationOriginCache[i] — спроецированный центр начальной вершины ребра i; cache[i+1] — начальная вершина следующего ребра, то есть конечная вершина ребра i (рёбра полигона образуют замкнутый цикл, а cache[numEdges] дублирует cache[0]). Поэтому центр вращения для второй вершины (k = 1) берётся как cache[i+1], даже на последнем ребре.
				rotationOrigin = &tw->polygonRotationOriginCache[i+k];

				// [EN] Test this model vertex against every used trm polygon (relative-motion test). *rotationOrigin is passed by value: the callee uses it as the center of the vertex's circular path to compute its motion direction.
				// [RU] Проверяем эту вершину модели против каждого используемого полигона trm (тест относительного движения). *rotationOrigin передаётся по значению: вызываемая функция использует его как центр окружности вершины для вычисления направления движения.
				for ( j = 0; j < tw->numPolys; j++ ) {
					bp = tw->polys + j;
					if ( bp->used ) {
						RotateVertexThroughTrmPolygon( tw, bp, p, v, *rotationOrigin );
					}
				}
			}
		}
	}

	// [EN] Return true only if maxTan became zero: a contact was found at the current angle, so this polygon blocks the entire remaining rotation (the caller stop testing more polygons for this query).
	// [RU] Возвращаем true, только если maxTan стал нулём: найден контакт на текущем угле, значит этот полигон блокирует всё оставшееся вращение (вызывающий код прекращает проверять другие полигоны в этом запросе).
	return ( tw->maxTan == 0.0f );
}

/*
================
idCollisionModelManagerLocal::BoundsForRotation

  only for rotations < 180 degrees
================
*/
/*
===================
[EN] BoundsForRotation: computes an axis-aligned bounding box that encloses the path of a point rotated from position start to position end around axis through origin, for rotations strictly less than 180 degrees, and expands it by CM_BOX_EPSILON. For each coordinate axis: if the tangential velocity directions at start and end (v1, v2 = (p-origin) x axis) change sign, the circular arc passes through an extremum along that axis inside the interval, so the bound reaches origin[i] +/- sqrt(radiusSqr * (1 - axis[i]^2)); the sign of (midpoint - origin[i]) chooses which extremum. Otherwise the coordinate is monotonic and min..max of start/end is used.
[RU] BoundsForRotation: вычисляет выровненный по осям бокс, охватывающий путь точки, повёрнутой из start в end вокруг оси через origin, для поворотов строго меньше 180 градусов, и расширяет его на CM_BOX_EPSILON. Для каждой оси: если касательные направления движения в start и end (v1, v2 = (p-origin) x axis) меняют знак, дуга окружности внутри интервала проходит через экстремум по этой оси, поэтому граница доходит до origin[i] +/- sqrt(radiusSqr * (1 - axis[i]^2)); знак (середина дуги - origin[i]) выбирает нужный экстремум. Иначе координата монотонна и берётся min..max от start и end.
@param origin [EN] Rotation origin (point on the axis; may be projected per vertex). [RU] Центр вращения (точка на оси; может быть спроецирован для вершины).
@param axis [EN] Normalized rotation axis. [RU] Нормализованная ось вращения.
@param start [EN] Point position at the start angle. [RU] Позиция точки на начальном угле.
@param end [EN] Point position at the end angle. [RU] Позиция точки на конечном угле.
@param bounds [EN] Output: bounding box enclosing the arc, expanded by CM_BOX_EPSILON on every side. [RU] Выход: бокс, охватывающий дугу, расширенный на CM_BOX_EPSILON со всех сторон.
@return [EN] Nothing; bounds is overwritten. [RU] Ничего; bounds перезаписывается.
===================
*/
void idCollisionModelManagerLocal::BoundsForRotation( const idVec3 &origin, const idVec3 &axis, const idVec3 &start, const idVec3 &end, idBounds &bounds ) {
	// [EN] i = coordinate axis index 0..2.
	// [RU] i — индекс координатной оси 0..2.
	int i;
	// [EN] radiusSqr = squared radius of the circle on which the point rotates around origin (computed from start).
	// [RU] radiusSqr — квадрат радиуса окружности, по которой точка вращается вокруг origin (вычислен по start).
	float radiusSqr;
	// [EN] v1, v2 = cross products (start-origin) x axis and (end-origin) x axis: tangent directions at start and end (proportional to the derivative of the position).
	// [RU] v1, v2 — векторные произведения (start-origin) x axis и (end-origin) x axis: касательные направления в start и end (пропорциональны производной позиции).
	idVec3 v1, v2;

	// [EN] radiusSqr uses start only and assumes |start-origin| == |end-origin| (true for an exact rotation). v1/v2 are tangential vectors; the true derivative is axis x (p-origin) = -((p-origin) x axis), and the minus sign does not change the opposite-sign test below.
	// [RU] radiusSqr считается только по start и предполагает |start-origin| == |end-origin| (верно для точного поворота). v1/v2 — касательные векторы; истинная производная равна axis x (p-origin) = -((p-origin) x axis), и знак минус не влияет на проверку разных знаков ниже.
	radiusSqr = ( start - origin ).LengthSqr();
	v1 = ( start - origin ).Cross( axis );
	v2 = ( end - origin ).Cross( axis );

	for ( i = 0; i < 3; i++ ) {
	// [EN] A coordinate component passes through an extremum inside the arc exactly when the corresponding components of v1 and v2 have opposite signs (the derivative changes sign along this axis). The extremum of the circle along axis i is origin[i] +/- sqrt(radiusSqr * (1 - axis[i]^2)): the circle lies in a plane perpendicular to axis and its extent along axis i is radius * sqrt(1 - axis[i]^2). If the arc's midpoint coordinate is above origin[i], the upper extremum is reached, otherwise the lower one. A rotation of 180 degrees or more could cross the extremum twice, which is why this function is documented as "only for rotations < 180 degrees".
	// [RU] Компонента координаты проходит через экстремум внутри дуги ровно тогда, когда соответствующие компоненты v1 и v2 имеют разные знаки (производная меняет знак по этой оси). Экстремум окружности по оси i равен origin[i] +/- sqrt(radiusSqr * (1 - axis[i]^2)): окружность лежит в плоскости, перпендикулярной axis, и её размах по оси i равен radius * sqrt(1 - axis[i]^2). Если координата середины дуги выше origin[i], достигается верхний экстремум, иначе нижний. Поворот на 180 градусов и больше мог бы пересечь экстремум дважды — поэтому функция предназначена «только для поворотов < 180 градусов».
		// if the derivative changes sign along this axis during the rotation from start to end
		// [RU] если производная меняет знак вдоль этой оси при повороте от start к end
		if ( ( v1[i] > 0.0f && v2[i] < 0.0f ) || ( v1[i] < 0.0f && v2[i] > 0.0f ) ) {
			if ( ( 0.5f * (start[i] + end[i]) - origin[i] ) > 0.0f ) {
				bounds[0][i] = Min( start[i], end[i] );
				bounds[1][i] = origin[i] + idMath::Sqrt( radiusSqr * ( 1.0f - axis[i] * axis[i] ) );
			}
			else {
				bounds[0][i] = origin[i] - idMath::Sqrt( radiusSqr * ( 1.0f - axis[i] * axis[i] ) );
				bounds[1][i] = Max( start[i], end[i] );
			}
		}
		else if ( start[i] > end[i] ) {
			bounds[0][i] = end[i];
			bounds[1][i] = start[i];
		}
		else {
			bounds[0][i] = start[i];
			bounds[1][i] = end[i];
		}
	// [EN] Expand the resulting interval by CM_BOX_EPSILON on both sides so that rounding errors and epsilon-expanded collision surfaces do not cause geometry near the arc to be missed.
	// [RU] Расширяем полученный интервал на CM_BOX_EPSILON с обеих сторон, чтобы из-за округления и эпсилон-расширенных поверхностей столкновений не пропустить геометрию рядом с дугой.
		// expand for epsilons
		// [RU] расширяем на эпсилоны
		bounds[0][i] -= CM_BOX_EPSILON;
		bounds[1][i] += CM_BOX_EPSILON;
	}
}

/*
================
idCollisionModelManagerLocal::Rotation180
================
*/
/*
===================
[EN] Rotation180: exact rotational collision detection for one rotation segment whose angle is strictly between -180 and 180 degrees. It fills the shared work structure (a function-static cm_traceWork_t tw, reused between calls) with model-space rotation data, converts the trace segment into either an optimized point trace (trm == NULL or zero-size trm) or a full trace-model trace, calls TraceThroughModel to walk the collision model's BSP tree, and stores the resulting trace_t: fraction of the segment, contact data (transformed back to world space when the model is rotated), end position (world start rotated by startAngle + angleSpan*fraction) and end orientation. Handles startAngle/endAngle so the caller (Rotation) can split large rotations into sub-segments; `start` is the trace position corresponding to angle 0.
[RU] Rotation180: точное обнаружение столкновений при вращении для одного сегмента с углом строго между -180 и 180 градусами. Заполняет общую рабочую структуру (статическую внутри функции cm_traceWork_t tw, переиспользуемую между вызовами) данными вращения в пространстве модели, превращает сегмент трассировки либо в оптимизированную трассировку точки (trm == NULL или trm нулевого размера), либо в полную трассировку модели, вызывает TraceThroughModel для обхода BSP-дерева коллизионной модели и сохраняет результат trace_t: долю сегмента, данные контакта (переведённые обратно в мир, если модель повёрнута), конечную позицию (мировой start, повёрнутый на startAngle + angleSpan*fraction) и конечную ориентацию. Обрабатывает startAngle/endAngle, чтобы вызывающий код (Rotation) мог разбивать большие повороты на подсегменты; `start` — позиция трассировки, соответствующая углу 0.
@param results [EN] Output trace result: fraction (0..1 of this segment), endpos, endAxis, contact info. [RU] Выходной результат: fraction (0..1 доли сегмента), endpos, endAxis, данные контакта.
@param rorg [EN] Rotation origin in world space. [RU] Центр вращения в мировых координатах.
@param axis [EN] Rotation axis in world space, assumed normalized. [RU] Ось вращения в мировых координатах, предполагается нормализованной.
@param startAngle [EN] Starting angle of this segment in degrees (absolute angle for startRotation). [RU] Начальный угол сегмента в градусах (абсолютный угол для startRotation).
@param endAngle [EN] Ending angle of this segment in degrees (absolute angle for endRotation). [RU] Конечный угол сегмента в градусах (абсолютный угол для endRotation).
@param start [EN] Trace position in world space at angle 0 of the caller's rotation. [RU] Позиция трассировки в мировых координатах при угле 0 вращения вызывающего кода.
@param trm [EN] Trace model, or NULL for a point trace. [RU] Модель трассировки или NULL для трассировки точки.
@param trmAxis [EN] Trace model orientation in world space. [RU] Ориентация модели трассировки в мировых координатах.
@param contentMask [EN] Contents flags that can produce contacts. [RU] Флаги содержимого, которые могут дать контакт.
@param model [EN] Collision model handle (index into models[]). [RU] Дескриптор коллизионной модели (индекс в models[]).
@param modelOrigin [EN] Model origin in world space. [RU] Начало модели в мировых координатах.
@param modelAxis [EN] Model orientation in world space. [RU] Ориентация модели в мировых координатах.
@return [EN] Nothing; results is overwritten. [RU] Ничего; results перезаписывается.
===================
*/
void idCollisionModelManagerLocal::Rotation180( trace_t *results, const idVec3 &rorg, const idVec3 &axis,
										const float startAngle, const float endAngle, const idVec3 &start,
										const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
										cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) {
	// [EN] i = main loop counter (vertices, edges, polygons, coordinates 0..2); j = inner polygon-edge loop counter; edgeNum = signed edge number from poly->edges.
	// [RU] i — основной счётчик циклов (вершины, рёбра, полигоны, координаты 0..2); j — внутренний счётчик рёбер полигона; edgeNum — знаковый номер ребра из poly->edges.
	int i, j, edgeNum;
	// [EN] d = generic scratch float reused for several quantities (axis projection, circle sagitta, vertex distance from axis, Pluecker sides); maxErr = sagitta approximation error of the circular arc (world units) added to BSP extents; initialTan = tan(|angle|/2) saved to detect "no collision" when tw.maxTan stays unchanged.
	// [RU] d — универсальная временная float-переменная (проекция на ось, стрелка окружности, расстояние вершины от оси, стороны Плюккера); maxErr — погрешность аппроксимации дуги окружности (мировые юниты), добавляемая к экстентам BSP; initialTan — tan(|angle|/2), сохраняется для определения «столкновений не было», если tw.maxTan не изменился.
	float d, maxErr, initialTan;
	// [EN] model_rotated, trm_rotated = true when modelAxis / trmAxis is not identity (non-zero rotation); control whether vectors are brought into model space and how polygon planes are rotated.
	// [RU] model_rotated, trm_rotated — true, когда modelAxis / trmAxis не единичная матрица (есть поворот); управляют переводом векторов в пространство модели и поворотом плоскостей полигонов.
	bool model_rotated, trm_rotated;
	// [EN] Declared locals in the original code: vr, vup = two unit vectors perpendicular to axis (from axis.NormalVectors, building tw.matrix); at, bt = edge endpoints transformed into the z-axis frame (Pluecker plzaxis). Unused leftovers (original quirks): dir, dir1, dir2, tmp, org are declared but never referenced in this function (likely copied from the translation trace code).
	// [RU] Объявленные локальные переменные оригинала: vr, vup — два единичных вектора, перпендикулярных axis (из axis.NormalVectors, для построения tw.matrix); at, bt — концы ребра, перенесённые в систему с осью z (для plzaxis). Неиспользуемые остатки (оригинальные особенности): dir, dir1, dir2, tmp, org объявлены, но нигде в этой функции не упоминаются (вероятно, скопированы из кода поступательной трассировки).
	idVec3 dir, dir1, dir2, tmp, vr, vup, org, at, bt;
	// [EN] invModelAxis = transpose of modelAxis (inverse rotation matrix, world -> model space); tmpAxis = combined trmAxis * invModelAxis when both are rotated; endAxis = declared but never used in this function (original leftover).
	// [RU] invModelAxis — транспонированная modelAxis (обратная матрица поворота, мир -> пространство модели); tmpAxis — совместная trmAxis * invModelAxis, когда повёрнуты обе; endAxis — объявлена, но в этой функции не используется (оригинальный остаток).
	idMat3 invModelAxis, endAxis, tmpAxis;
	// [EN] startRotation, endRotation = idRotation objects rotating around tw.origin/tw.axis by absolute angles startAngle and endAngle (in model space; endRotation is later re-created in world space to compute results->endpos).
	// [RU] startRotation, endRotation — объекты idRotation, вращающие вокруг tw.origin/tw.axis на абсолютные углы startAngle и endAngle (в пространстве модели; позже endRotation пересоздаётся в мировом пространстве для вычисления results->endpos).
	idRotation startRotation, endRotation;
	// [EN] plaxis = Pluecker coordinates of the rotation axis ray (from tw.origin along tw.axis), used to test whether the axis passes through the trm.
	// [RU] plaxis — координаты Плюккера луча оси вращения (из tw.origin вдоль tw.axis), используются для проверки, проходит ли ось через trm.
	idPluecker plaxis;
	// [EN] poly = pointer to the current trm polygon in tw.polys.
	// [RU] poly — указатель на текущий полигон trm в tw.polys.
	cm_trmPolygon_t *poly;
	// [EN] edge = pointer to the current trm edge in tw.edges (index 0 is unused).
	// [RU] edge — указатель на текущее ребро trm в tw.edges (индекс 0 не используется).
	cm_trmEdge_t *edge;
	// [EN] vert = pointer to the current trm vertex in tw.vertices.
	// [RU] vert — указатель на текущую вершину trm в tw.vertices.
	cm_trmVertex_t *vert;
	// [EN] Function-static, 16-byte aligned scratch work structure shared by every Rotation180 call (not thread-safe, not re-entrant; reused to avoid zeroing/allocating a large object per trace). All fields used by the rotation trace are re-initialized below.
	// [RU] Статическая (на всю функцию), выровненная по 16 байт рабочая структура, общая для всех вызовов Rotation180 (не потокобезопасна, не допускает повторного входа; переиспользуется, чтобы не обнулять и не выделять большой объект на каждую трассировку). Все используемые поля инициализируются ниже.
	ALIGN16( static cm_traceWork_t tw );

	// [EN] Validate the model handle: must be non-negative, not greater than MAX_SUBMODELS (models[] has a slot for the special trace-model handle TRACE_MODEL_HANDLE == MAX_SUBMODELS) and within the allocated maxModels capacity; the slot must be loaded (non-NULL). Invalid handles print a diagnostic via common->Printf and return without touching results.
	// [RU] Проверяем дескриптор модели: он должен быть неотрицательным, не больше MAX_SUBMODELS (в models[] есть слот для специального дескриптора TRACE_MODEL_HANDLE == MAX_SUBMODELS) и в пределах выделенной ёмкости maxModels; слот должен быть загружен (не NULL). При неверном дескрипторе через common->Printf печатается диагностика и происходит выход без изменения results.
	if ( model < 0 || model > MAX_SUBMODELS || model > idCollisionModelManagerLocal::maxModels ) {
		common->Printf("idCollisionModelManagerLocal::Rotation180: invalid model handle\n");
		return;
	}
	if ( !idCollisionModelManagerLocal::models[model] ) {
		common->Printf("idCollisionModelManagerLocal::Rotation180: invalid model\n");
		return;
	}

	// [EN] Start a new query: increment the global query counter so every polygon/edge/vertex checkcount cache from previous queries becomes stale and objects are re-tested at most once in this call.
	// [RU] Начинаем новый запрос: увеличиваем глобальный счётчик запросов, поэтому кэши checkcount полигонов/рёбер/вершин от прошлых запросов устаревают, а объекты проверяются не более раза за этот вызов.
	idCollisionModelManagerLocal::checkCount++;

	// [EN] Initialize the work structure for a rotation trace: no hit yet (fraction 1, CONTACT_NONE), requested contents mask, trm always considered convex (isConvex = true), rotation mode on, not a position test, axisIntersectsTrm/quickExit cleared, rotation span = endAngle - startAngle (asserted to be strictly between -180 and 180 degrees).
	// [RU] Инициализируем рабочую структуру для вращательной трассировки: попадания ещё нет (fraction 1, CONTACT_NONE), маска содержимого, trm всегда считается выпуклой (isConvex = true), режим вращения включён, это не проверка положения, axisIntersectsTrm/quickExit сброшены, размах поворота = endAngle - startAngle (assert проверяет, что он строго между -180 и 180 градусами).
	tw.trace.fraction = 1.0f;
	tw.trace.c.contents = 0;
	tw.trace.c.type = CONTACT_NONE;
	tw.contents = contentMask;
	tw.isConvex = true;
	tw.rotation = true;
	tw.positionTest = false;
	tw.axisIntersectsTrm = false;
	tw.quickExit = false;
	tw.angle = endAngle - startAngle;
	assert( tw.angle > -180.0f && tw.angle < 180.0f );
	// [EN] maxTan = tan(|tw.angle|/2) = tan((PI/360)*angle): the rotation analogue of the trace fraction, measured in tangent of half angle because that is what all intersection solvers use. initialTan keeps this value to detect at the end whether any contact lowered maxTan. Note angle is in degrees (PI/360 converts degrees/2 to radians).
	// [RU] maxTan = tan(|tw.angle|/2) = tan((PI/360)*angle): аналог доли трассировки для вращения, измеряемый в тангенсе половины угла, потому что именно с ним работают все решатели пересечений. initialTan хранит это значение, чтобы в конце понять, уменьшил ли какой-либо контакт maxTan. Обратите внимание: angle в градусах (PI/360 переводит градусы/2 в радианы).
	tw.maxTan = initialTan = idMath::Fabs( tan( ( idMath::PI / 360.0f ) * tw.angle ) );
	tw.model = idCollisionModelManagerLocal::models[model];
	// [EN] Bring the trace start into model space (subtract modelOrigin) so all tests can work in the model's local coordinates; the model stays fixed and the trace model rotates around the given origin/axis.
	// [RU] Переводим начало трассировки в пространство модели (вычитаем modelOrigin), чтобы все проверки шли в локальных координатах модели; модель остаётся неподвижной, а модель трассировки вращается вокруг заданных центра/оси.
	tw.start = start - modelOrigin;
	// [RU] ось вращения; предполагается, что axis нормализована
	// rotation axis, axis is assumed to be normalized
	tw.axis = axis;
	// [EN] Assert that the axis is normalized (squared length close to 1); the rest of the math assumes a unit axis.
	// [RU] Проверяем, что ось нормализована (квадрат длины близок к 1); вся дальнейшая математика рассчитана на единичную ось.
	assert( tw.axis[0] * tw.axis[0] + tw.axis[1] * tw.axis[1] + tw.axis[2] * tw.axis[2] > 0.99f );
	// [EN] Project the rotation origin into the plane perpendicular to axis that passes through tw.start: d = axis·(origin - start), origin -= d*axis. Sliding the origin along the axis does not change the rotation, and after this origin and start share the same axial coordinate, which simplifies the rotation-plane and heart-plane computations (note: this changes the origin's coordinate along axis, not perpendicular to it).
	// [RU] Проецируем центр вращения в плоскость, перпендикулярную axis и проходящую через tw.start: d = axis·(origin - start), origin -= d*axis. Сдвиг центра вдоль оси не меняет вращение, и после него origin и start имеют одинаковую осевую координату, что упрощает вычисления плоскости вращения и сердечной плоскости (меняется координата вдоль оси, а не поперёк).
	// rotation origin projected into rotation plane through tw.start
	// [RU] центр вращения спроецирован в плоскость вращения через tw.start
	tw.origin = rorg - modelOrigin;
	d = (tw.axis * tw.origin) - ( tw.axis * tw.start );
	tw.origin = tw.origin - d * tw.axis;
	// [EN] Rotation radius of the trace start point: distance from the projected origin to tw.start (used only for the circle approximation error maxErr below).
	// [RU] Радиус вращения начальной точки: расстояние от спроецированного origin до tw.start (используется только для погрешности аппроксимации окружности maxErr ниже).
	// radius of rotation
	// [RU] радиус вращения
	tw.radius = ( tw.start - tw.origin ).Length();
	// [EN] maxErr = sagitta (maximum deviation) when the circular arc of the start point is approximated by straight segments of length CIRCLE_APPROXIMATION_LENGTH (64 units), which is how the axial BSP tree traversal effectively probes the swept volume. For a circle of radius r, a chord of length L has sagitta r - sqrt(r^2 - (L/2)^2); if r <= L/2 the expression under the root is <= 0 and maxErr is clamped to the full radius r. This error is later added to the BSP extents so geometry near the arc cannot be missed.
	// [RU] maxErr — стрелка (максимальное отклонение) при приближении дуги окружности начальной точки прямыми отрезками длиной CIRCLE_APPROXIMATION_LENGTH (64 юнита), которые фактически проверяет обход осевого BSP-дерева. Для окружности радиуса r хорда длины L имеет стрелку r - sqrt(r^2 - (L/2)^2); если r <= L/2, под корнем <= 0 и maxErr ограничивается полным радиусом r. Эта ошибка позже добавляется к экстентам BSP, чтобы не пропустить геометрию рядом с дугой.
	// maximum error of the circle approximation traced through the axial BSP tree
	// [RU] максимальная ошибка аппроксимации окружности при обходе осевого BSP-дерева
	// [EN] Original quirk: d is overwritten here from the origin projection with r^2 - (L/2)^2; if d > 0 the sagitta formula is used, otherwise maxErr = r.
	// [RU] Оригинальная особенность: d перезаписывается здесь из проекции центра на r^2 - (L/2)^2; если d > 0 используется формула стрелки, иначе maxErr = r.
	d = tw.radius * tw.radius - (CIRCLE_APPROXIMATION_LENGTH*CIRCLE_APPROXIMATION_LENGTH*0.25f);
	if ( d > 0.0f ) {
		maxErr = tw.radius - idMath::Sqrt( d );
	} else {
		maxErr = tw.radius;
	}

	// [EN] If the collision model itself is rotated in the world (modelAxis != identity), rotate the trace data into model space instead of rotating the model: invModelAxis = transpose(modelAxis) (inverse of a rotation matrix), tw.axis and tw.origin are multiplied by it. tw.start is transformed later in each branch (point trace / trm trace).
	// [RU] Если сама коллизионная модель повёрнута в мире (modelAxis != единичная), переводим данные трассировки в пространство модели вместо поворота модели: invModelAxis = transpose(modelAxis) (обратная матрица поворота), на неё умножаются tw.axis и tw.origin. tw.start переводится позже в каждой ветке (точечная трассировка / трассировка trm).
	model_rotated = modelAxis.IsRotated();
	if ( model_rotated ) {
		invModelAxis = modelAxis.Transpose();
		tw.axis *= invModelAxis;
		tw.origin *= invModelAxis;
	}

	// [EN] idRotation objects for this segment's absolute start and end angles around the model-space origin/axis; later they rotate trm vertices, edges and reference points to startAngle and endAngle.
	// [RU] Объекты idRotation для абсолютных начального и конечного углов сегмента вокруг модельных центра/оси; позже они поворачивают вершины, рёбра и опорные точки trm на startAngle и endAngle.
	startRotation.Set( tw.origin, tw.axis, startAngle );
	endRotation.Set( tw.origin, tw.axis, endAngle );

	// [EN] Build tw.matrix mapping vectors into the frame where the rotation axis is the z-axis. In Doom 3 row-vector * matrix convention (result[j] = sum_i v[i]*m[i][j]), matrix columns are the new basis vectors: column 0 = vr, column 1 = -vup, column 2 = axis, where vr and vup are perpendicular to axis (from idVec3::NormalVectors). After v * tw.matrix the z component equals v·axis, so rotating around axis becomes rotating around z. The minus on vup only fixes the handedness of the 2D frame.
	// [RU] Строим tw.matrix, переводящую векторы в систему координат, где ось вращения — z. При принятом в Doom 3 умножении вектора-строки на матрицу (result[j] = sum_i v[i]*m[i][j]) столбцы матрицы — новые базисные векторы: столбец 0 = vr, столбец 1 = -vup, столбец 2 = axis, где vr и vup перпендикулярны axis (из idVec3::NormalVectors). После v * tw.matrix компонента z равна v·axis, поэтому вращение вокруг axis превращается во вращение вокруг z. Минус перед vup лишь фиксирует ориентацию двумерной системы координат.
	// create matrix which rotates the rotation axis to the z-axis
	// [RU] создаём матрицу, поворачивающую ось вращения к оси z
	tw.axis.NormalVectors( vr, vup );
	tw.matrix[0][0] = vr[0];
	tw.matrix[1][0] = vr[1];
	tw.matrix[2][0] = vr[2];
	tw.matrix[0][1] = -vup[0];
	tw.matrix[1][1] = -vup[1];
	tw.matrix[2][1] = -vup[2];
	tw.matrix[0][2] = tw.axis[0];
	tw.matrix[1][2] = tw.axis[1];
	tw.matrix[2][2] = tw.axis[2];

	// [EN] Optimized point trace path: used when no trace model is passed (trm == NULL, e.g. line-of-sight/sight traces or bullet traces) or when the trace model's bounding box is degenerate in all three axes (size <= 0, effectively a single point). Then the swept volume is only the circular arc of one point and no trm vertices/edges/polygons are prepared.
	// [RU] Ветка оптимизированной трассировки точки: используется, когда модель трассировки не передана (trm == NULL, например трассировка видимости/луча) или её габаритный бокс вырожден по всем трём осям (размер <= 0, фактически одна точка). Тогда заметаемый объём — только дуга окружности одной точки, и геометрия trm (вершины/рёбра/полигоны) не готовится.
	// if optimized point trace
	// [RU] если это оптимизированная трассировка точки (нет trm или её размеры <= 0 по всем осям)
	if ( !trm || ( trm->bounds[1][0] - trm->bounds[0][0] <= 0.0f &&
					trm->bounds[1][1] - trm->bounds[0][1] <= 0.0f &&
					trm->bounds[1][2] - trm->bounds[0][2] <= 0.0f ) ) {

		// [EN] tw.axis and tw.origin were already moved to model space; if the model is rotated, also move the trace point tw.start into model space (the point has no trmAxis of its own).
		// [RU] tw.axis и tw.origin уже переведены в пространство модели; если модель повёрнута, переводим туда же точку трассировки tw.start (у точки нет собственной trmAxis).
		if ( model_rotated ) {
			// [RU] поворачиваем трассировку вместо модели
			// rotate trace instead of model
			tw.start *= invModelAxis;
		}
		// [EN] Compute the arc endpoints in model space: tw.end is initialized to the angle-0 position; if startAngle != 0, tw.start is rotated from angle 0 to startAngle (startRotation), and tw.end is rotated from angle 0 to endAngle (endRotation). So the two positions bound exactly the arc swept by this segment.
		// [RU] Вычисляем концы дуги в пространстве модели: tw.end инициализируется позицией при угле 0; если startAngle != 0, tw.start поворачивается с угла 0 на startAngle (startRotation), а tw.end — с угла 0 на endAngle (endRotation). Так две позиции ограничивают ровно дугу, заметаемую этим сегментом.
		tw.end = tw.start;
		// [RU] если старт не с нулевого угла
		// if we start at a specific angle
		if ( startAngle != 0.0f ) {
			startRotation.RotatePoint( tw.start );
		}
		// calculate end position of rotation
		endRotation.RotatePoint( tw.end );

		// [EN] Fill the single pseudo-vertex (index 0) used by the generic polygon tests: start/end positions of the point, its projected rotation origin (tw.origin projected into the rotation plane through the point) and the AABB swept by that circular arc (BoundsForRotation). tw.bounds equals these vertex bounds; there are no edges or polygons in a point trace.
		// [RU] Заполняем единственную псевдовершину (индекс 0), используемую общими проверками полигонов: начальную/конечную позиции точки, спроецированный центр её вращения (tw.origin, спроецированный в плоскость вращения через точку) и AABB, заметаемый этой дугой (BoundsForRotation). tw.bounds равны габаритам этой вершины; рёбер и полигонов у точечной трассировки нет.
		// calculate rotation origin projected into rotation plane through the vertex
		// [RU] вычисляем центр вращения, спроецированный в плоскость вращения через вершину
		tw.numVerts = 1;
		tw.vertices[0].p = tw.start;
		tw.vertices[0].endp = tw.end;
		tw.vertices[0].used = true;
		tw.vertices[0].rotationOrigin = tw.origin + tw.axis * ( tw.axis * ( tw.vertices[0].p - tw.origin ) );
		BoundsForRotation( tw.vertices[0].rotationOrigin, tw.axis, tw.start, tw.end, tw.vertices[0].rotationBounds );
		// [RU] габариты вращения
		// rotation bounds
		// [EN] The full trace bounds are just the swept bounds of this single point.
		// [RU] Общие габариты трассировки — это просто заметаемые габариты этой одной точки.
		tw.bounds = tw.vertices[0].rotationBounds;
		tw.numEdges = tw.numPolys = 0;

		// [EN] Not a position test: trace for a single point; the generic polygon test routine checks vertex 0 only.
		// [RU] Это не проверка положения: трассируем одну точку; общая процедура проверки полигона проверяет только вершину 0.
		// collision with single point
		// [RU] столкновение с одной точкой
		tw.pointTrace = true;

		// [EN] BSP extents are half-sizes of the box swept in the axial BSP tree. A point itself has zero size, but the straight-segment approximation of its arc deviates from the true circle by at most maxErr, so each extent is maxErr + CM_BOX_EPSILON.
		// [RU] Экстенты BSP — половинные размеры бокса, заметаемого в осевом BSP-дереве. У точки размер нулевой, но приближение её дуги отрезками отклоняется от истинной окружности не более чем на maxErr, поэтому каждый экстент равен maxErr + CM_BOX_EPSILON.
		// extents is set to maximum error of the circle approximation traced through the axial BSP tree
		// [RU] extents задаются как максимальная ошибка аппроксимации окружности при обходе осевого BSP-дерева
		tw.extents[0] = tw.extents[1] = tw.extents[2] = maxErr + CM_BOX_EPSILON;

		// [EN] Setup the rotation heart plane: plane through tw.start with normal tw.axis. Rotation keeps the axial coordinate constant, so the point stays on this plane; polygons farther from it than maxDistFromHeartPlane1 = CM_BOX_EPSILON are rejected by RotateTrmThroughPolygon.
		// [RU] Строим сердечную плоскость вращения: плоскость через tw.start с нормалью tw.axis. Вращение сохраняет осевую координату, поэтому точка остаётся на этой плоскости; полигоны дальше от неё, чем maxDistFromHeartPlane1 = CM_BOX_EPSILON, отсеиваются в RotateTrmThroughPolygon.
		// setup rotation heart plane
		// [RU] настраиваем сердечную плоскость вращения
		tw.heartPlane1.SetNormal( tw.axis );
		tw.heartPlane1.FitThroughPoint( tw.start );
		tw.maxDistFromHeartPlane1 = CM_BOX_EPSILON;

		// [EN] Trace the prepared point through the collision model's BSP tree: TraceThroughModel (CollisionModel_trace.cpp) walks nodes, calls RotateTrmThroughPolygon at leaves (which for pointTrace tests vertex 0 only) and updates tw.trace/tw.maxTan.
		// [RU] Трассируем подготовленную точку через BSP-дерево коллизионной модели: TraceThroughModel (CollisionModel_trace.cpp) обходит узлы, в листьях вызывает RotateTrmThroughPolygon (которая при pointTrace проверяет только вершину 0) и обновляет tw.trace/tw.maxTan.
		// trace through the model
		idCollisionModelManagerLocal::TraceThroughModel( &tw );

		// [EN] Convert internal state to the public trace_t result. fraction: if tw.maxTan is still initialTan nothing was hit -> 1.0 (full segment done); otherwise the collision angle is 2*atan(maxTan) in radians = atan(maxTan) * 2*180/PI degrees, divided by |tw.angle| gives the fraction of this segment (abs used so negative rotations also give positive fraction). Assert fraction <= 1. Then recompute world-space end position: reset endRotation to world rorg/axis and absolute angle startAngle + angleSpan*fraction, and rotate world start into results->endpos. endAxis is identity for a point.
		// [RU] Переводим внутреннее состояние в публичный результат trace_t. fraction: если tw.maxTan всё ещё равен initialTan, попаданий не было -> 1.0 (сегмент пройден полностью); иначе угол столкновения равен 2*atan(maxTan) радиан = atan(maxTan) * 2*180/PI градусов, деление на |tw.angle| даёт долю этого сегмента (abs нужен, чтобы и для отрицательных поворотов доля была положительной). Проверяем fraction <= 1. Затем пересчитываем конечную позицию в мире: пересоздаём endRotation с мировыми rorg/axis и абсолютным углом startAngle + angleSpan*fraction и поворачиваем мировой start в results->endpos. endAxis для точки — единичная матрица.
		// store results
		// [RU] сохраняем результаты
		*results = tw.trace;
		results->endpos = start;
		if ( tw.maxTan == initialTan ) {
			results->fraction = 1.0f;
		} else {
			results->fraction = idMath::Fabs( atan( tw.maxTan ) * ( 2.0f * 180.0f / idMath::PI ) / tw.angle );
		}
		assert( results->fraction <= 1.0f );
		endRotation.Set( rorg, axis, startAngle + (endAngle-startAngle) * results->fraction );
		endRotation.RotatePoint( results->endpos );
		results->endAxis.Identity();

		if ( results->fraction < 1.0f ) {
			// [EN] Contact data stored in tw.trace is in model space. If the model was rotated, rotate the contact normal and point back to world space (multiply by modelAxis); in all cases add modelOrigin to the point and add normal·modelOrigin to dist: a contact plane is stored as normal·p = dist, so after translating the point by modelOrigin the new dist is normal·(p + modelOrigin) = dist + normal·modelOrigin.
			// [RU] Данные контакта в tw.trace хранятся в пространстве модели. Если модель была повёрнута, поворачиваем нормаль и точку контакта обратно в мир (умножением на modelAxis); в любом случае прибавляем modelOrigin к точке и normal·modelOrigin к dist: плоскость контакта хранится как normal·p = dist, поэтому после сдвига точки на modelOrigin новое dist равно normal·(p + modelOrigin) = dist + normal·modelOrigin.
			// rotate trace plane normal if there was a collision with a rotated model
			if ( model_rotated ) {
				results->c.normal *= modelAxis;
				results->c.point *= modelAxis;
			}
			// [EN] Translate contact point and plane distance from model space to world space by modelOrigin.
			// [RU] Переводим точку контакта и расстояние плоскости из пространства модели в мировое сдвигом на modelOrigin.
			results->c.point += modelOrigin;
			results->c.dist += modelOrigin * results->c.normal;
		}
		return;
	}

	// [EN] Full trace model path: disable point mode, copy trm geometry into tw via SetupTrm (vertices in trm-local coordinates, edges with vertex indices, polygons with signed edge lists and local plane normals; all used flags cleared), then transform vertices, planes, bounds and heart plane into model space at the start/end angles.
	// [RU] Ветка полной модели трассировки: выключаем точечный режим, копируем геометрию trm в tw через SetupTrm (вершины в локальных координатах trm, рёбра с индексами вершин, полигоны со знаковыми списками рёбер и локальными нормалями плоскостей; все флаги used сброшены), затем переводим вершины, плоскости, габариты и сердечную плоскость в пространство модели на начальном и конечном углах.
	tw.pointTrace = false;

	// [RU] настраиваем структуру trm
	// setup trm structure
	idCollisionModelManagerLocal::SetupTrm( &tw, trm );

	// [EN] trm_rotated = true if the trace model has its own orientation (trmAxis is not identity). Rotated trm vertices are multiplied by trmAxis before translation to tw.start.
	// [RU] trm_rotated = true, если у модели трассировки есть собственная ориентация (trmAxis не единичная). Повёрнутые вершины trm умножаются на trmAxis до переноса на tw.start.
	trm_rotated = trmAxis.IsRotated();

	// [EN] Vertex pipeline: local trm vertex -> multiply by trmAxis (if trm rotated) -> add tw.start (world/model-space start at angle 0, before trm->offset is added) -> multiply by invModelAxis (if model rotated, bringing the vertex into model space) -> copy to endp -> rotate p by startRotation (from angle 0 to startAngle) -> rotate endp by endRotation (from angle 0 to endAngle). Important: endp is copied BEFORE startRotation, so it is the angle-0 position rotated directly to endAngle, not startAngle + endAngle.
	// [RU] Конвейер вершин: локальная вершина trm -> умножить на trmAxis (если trm повёрнута) -> прибавить tw.start (начало в мире/пространстве модели на угле 0, до добавления trm->offset) -> умножить на invModelAxis (если модель повёрнута, перевод в пространство модели) -> скопировать в endp -> повернуть p через startRotation (с угла 0 на startAngle) -> повернуть endp через endRotation (с угла 0 на endAngle). Важно: endp копируется ДО startRotation, поэтому это позиция при угле 0, повёрнутая сразу на endAngle, а не на startAngle + endAngle.
	// calculate vertex positions
	// [RU] если trm повёрнута — поворачиваем её вершины вокруг стартовой позиции
	if ( trm_rotated ) {
		for ( i = 0; i < tw.numVerts; i++ ) {
			// rotate trm around the start position
			tw.vertices[i].p *= trmAxis;
		}
	}
	for ( i = 0; i < tw.numVerts; i++ ) {
	// [RU] ставим trm в стартовую позицию
		// set trm at start position
		tw.vertices[i].p += tw.start;
	}
	if ( model_rotated ) {
		for ( i = 0; i < tw.numVerts; i++ ) {
			tw.vertices[i].p *= invModelAxis;
		}
	}
	for ( i = 0; i < tw.numVerts; i++ ) {
		tw.vertices[i].endp = tw.vertices[i].p;
	}
	// [RU] если старт не с нулевого угла
	// if we start at a specific angle
	if ( startAngle != 0.0f ) {
		for ( i = 0; i < tw.numVerts; i++ ) {
			startRotation.RotatePoint( tw.vertices[i].p );
		}
	}
	for ( i = 0; i < tw.numVerts; i++ ) {
	// [RU] конечная позиция вершины
		// end position of vertex
		endRotation.RotatePoint( tw.vertices[i].endp );
	}

	// [EN] Shift the reference trace point tw.start by trm->offset (the trm bounding-box center offset from its local origin, see idTraceModel::offset; rotated by trmAxis if the trm is rotated). Original behavior (same as in CollisionModel_translate.cpp): vertices above were positioned relative to the un-offset tw.start, while tw.start/tw.end, extents and heart plane below use the offset reference point. Only the reference start is shifted here; the rotation of tw.start below rotates it around tw.origin.
	// [RU] Сдвигаем опорную точку трассировки tw.start на trm->offset (смещение центра габаритного бокса trm от локального начала, см. idTraceModel::offset; повёрнуто на trmAxis, если trm повёрнута). Оригинальное поведение (как в CollisionModel_translate.cpp): вершины выше размещались относительно tw.start без смещения, а tw.start/tw.end, экстенты и сердечная плоскость ниже используют точку со смещением. Здесь сдвигается только опорная точка; поворот tw.start ниже вращает её вокруг tw.origin.
	// add offset to start point
	// [RU] добавляем смещение к начальной точке
	if ( trm_rotated ) {
		tw.start += trm->offset * trmAxis;
	} else {
		tw.start += trm->offset;
	}
	// [RU] если модель повёрнута
	// if the model is rotated
	if ( model_rotated ) {
		// [RU] поворачиваем трассировку вместо модели
		// rotate trace instead of model
		tw.start *= invModelAxis;
	}
	// [EN] Compute the reference start/end points of the trace (tw.start with offset): tw.end starts as tw.start at angle 0; tw.start is rotated by startAngle (if non-zero) and tw.end by endAngle, both around model-space tw.origin/axis. These reference points are used for extents relative to start and for the heart plane (the actual trm vertices follow the same angles but were positioned without the offset).
	// [RU] Вычисляем опорные начальную/конечную точки трассировки (tw.start со смещением): tw.end сначала равен tw.start при угле 0; tw.start поворачивается на startAngle (если не ноль), а tw.end — на endAngle вокруг модельных tw.origin/axis. Эти опорные точки используются для экстентов относительно start и для сердечной плоскости (реальные вершины trm следуют тем же углам, но размещались без смещения).
	tw.end = tw.start;
	// [RU] если старт не с нулевого угла
	// if we start at a specific angle
	if ( startAngle != 0.0f ) {
		startRotation.RotatePoint( tw.start );
	}
	// [RU] вычисляем конечную позицию вращения
	// calculate end position of rotation
	endRotation.RotatePoint( tw.end );

	// [EN] Setup per-vertex rotation data: project the rotation origin into the plane perpendicular to axis through the vertex (vert->rotationOrigin), compute the AABB swept by the vertex on its circular arc from p to endp (BoundsForRotation), and mark the vertex used only if it lies farther than ROTATION_AXIS_EPSILON from the rotation axis (squared distance between vertex and its projected origin). Vertices on the axis do not move during rotation and are skipped; SetupTrm already cleared all used flags, so they stay false.
	// [RU] Настраиваем данные вращения каждой вершины: проецируем центр вращения в плоскость, перпендикулярную оси и проходящую через вершину (vert->rotationOrigin), считаем AABB, заметаемый вершиной на дуге от p до endp (BoundsForRotation), и помечаем вершину используемой только если она дальше ROTATION_AXIS_EPSILON от оси вращения (квадрат расстояния между вершиной и её спроецированным центром). Вершины на оси при вращении не движутся и пропускаются; SetupTrm уже сбросил все флаги used, поэтому у них остаётся false.
	// setup trm vertices
	for ( vert = tw.vertices, i = 0; i < tw.numVerts; i++, vert++ ) {
		// [RU] вычисляем центр вращения, спроецированный в плоскость вращения через вершину
		// calculate rotation origin projected into rotation plane through the vertex
		vert->rotationOrigin = tw.origin + tw.axis * ( tw.axis * ( vert->p - tw.origin ) );
		// [RU] вычисляем габариты вращения для этой вершины
		// calculate rotation bounds for this vertex
		BoundsForRotation( vert->rotationOrigin, tw.axis, vert->p, vert->endp, vert->rotationBounds );
		// [RU] если ось вращения проходит через вершину, вершина не используется
		// if the rotation axis goes through the vertex then the vertex is not used
		d = ( vert->p - vert->rotationOrigin ).LengthSqr();
		if ( d > ROTATION_AXIS_EPSILON * ROTATION_AXIS_EPSILON ) {
			vert->used = true;
		}
	}

	// [EN] Setup per-edge data: an edge is used if at least one of its endpoints is used. Original style: bitwise OR '|' is used instead of logical '||' (used is 0 or 1, so the result is equivalent). Store edge start/end points, Pluecker coordinates of the edge at its start position (pl), and Pluecker coordinates of the edge transformed into the z-axis frame around tw.origin (plzaxis, used by the z-axis intersection solvers). Edge rotation bounds are the union of both endpoint rotation bounds. bitNum is reset to 0 and later reused as a 2-bit cache when detecting whether the rotation axis intersects the trm.
	// [RU] Настраиваем данные каждого ребра: ребро используется, если используется хотя бы один его конец. Оригинальный стиль: побитовое ИЛИ '|' вместо логического '||' (used равно 0 или 1, результат эквивалентен). Сохраняем начало/конец ребра, координаты Плюккера ребра в стартовом положении (pl) и координаты Плюккера ребра, перенесённого в систему с осью z вокруг tw.origin (plzaxis — используют решатели пересечений относительно оси z). Габариты вращения ребра — объединение габаритов вращения обоих концов. bitNum сбрасывается в 0 и позже переиспользуется как 2-битный кэш при определении, пересекает ли ось вращения trm.
	// setup trm edges
	for ( edge = tw.edges + 1, i = 1; i <= tw.numEdges; i++, edge++ ) {
		// [EN] Translation: "if the rotation axis goes through both edge vertices then the edge is not used". In code this is expressed positively: the edge is used when either endpoint is used (bitwise | of the two used flags), so it is skipped only when both endpoints are on the axis.
		// [RU] Перевод: «если ось вращения проходит через обе вершины ребра, ребро не используется». В коде это выражено положительно: ребро используется, когда используется хотя бы один конец (побитовое | двух флагов used), и пропускается, только когда обе вершины на оси.
		// if the rotation axis goes through both the edge vertices then the edge is not used
		// [RU] если ось вращения проходит через обе вершины ребра, ребро не используется
		if ( tw.vertices[edge->vertexNum[0]].used | tw.vertices[edge->vertexNum[1]].used ) {
			edge->used = true;
		}
		// [RU] начало, конец и координата Плюккера ребра
		// edge start, end and pluecker coordinate
		edge->start = tw.vertices[edge->vertexNum[0]].p;
		edge->end = tw.vertices[edge->vertexNum[1]].p;
		edge->pl.FromLine( edge->start, edge->end );
		// [RU] координата Плюккера ребра, вращающегося вокруг оси z
		// pluecker coordinate for edge being rotated about the z-axis
		// [EN] Transform both endpoints into the z-axis rotation frame (relative to tw.origin) and build the Pluecker line used by RotateEdgeThroughEdge/EdgeFurthestFromEdge.
		// [RU] Переводим оба конца в систему вращения с осью z (относительно tw.origin) и строим прямую Плюккера для RotateEdgeThroughEdge/EdgeFurthestFromEdge.
		at = ( edge->start - tw.origin ) * tw.matrix;
		bt = ( edge->end - tw.origin ) * tw.matrix;
		edge->plzaxis.FromLine( at, bt );
		// [RU] берём габариты вращения ребра как объединение габаритов вращения обеих вершин
		// get edge rotation bounds from the rotation bounds of both vertices
		edge->rotationBounds = tw.vertices[edge->vertexNum[0]].rotationBounds;
		edge->rotationBounds.AddBounds( tw.vertices[edge->vertexNum[1]].rotationBounds );
		// [RU] используется для вычисления, пересекает ли ось вращения trm
		// used to calculate if the rotation axis intersects the trm
		edge->bitNum = 0;
	}

	// [EN] Clear the full trace bounds; they are accumulated below from the rotation bounds of all trm polygons.
	// [RU] Очищаем общие габариты трассировки; ниже они накапливаются из габаритов вращения всех полигонов trm.
	tw.bounds.Clear();

	// [EN] Rotate the trm polygon plane normals into model space. SetupTrm copied only local normals (plane distances are still 0). Depending on whether trm and/or model are rotated, multiply planes by trmAxis*invModelAxis, trmAxis, or invModelAxis. Original style: 'trm_rotated & model_rotated' is a bitwise AND of two bools acting as logical AND.
	// [RU] Поворачиваем нормали плоскостей полигонов trm в пространство модели. SetupTrm скопировал только локальные нормали (расстояния плоскостей ещё 0). В зависимости от того, повёрнуты ли trm и/или модель, умножаем плоскости на trmAxis*invModelAxis, trmAxis или invModelAxis. Оригинальный стиль: 'trm_rotated & model_rotated' — побитовое И двух bool, работающее как логическое И.
	// rotate trm polygon planes
	// [RU] поворачиваем плоскости полигонов trm
	if ( trm_rotated & model_rotated ) {
		// [EN] Combined rotation matrix when both trm and model are rotated; applied to all polygon plane normals.
		// [RU] Совместная матрица поворота, когда повёрнуты и trm, и модель; применяется ко всем нормалям плоскостей полигонов.
		tmpAxis = trmAxis * invModelAxis;
		for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
			poly->plane *= tmpAxis;
		}
	} else if ( trm_rotated ) {
		for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
			poly->plane *= trmAxis;
		}
	} else if ( model_rotated ) {
		for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
			poly->plane *= invModelAxis;
		}
	}

	// [EN] Finalize each trm polygon in model space: mark it used; set its plane distance so the plane passes through the start point of its first edge (FitThroughPoint); build the polygon rotation bounds as the union of all its edges' rotation bounds; add those bounds to the global tw.bounds.
	// [RU] Завершаем настройку каждого полигона trm в пространстве модели: помечаем используемым; задаём расстояние плоскости так, чтобы она проходила через начальную точку первого ребра (FitThroughPoint); строим габариты вращения полигона как объединение габаритов всех его рёбер; добавляем их в общие tw.bounds.
	// setup trm polygons
	for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
		poly->used = true;
		// [RU] задаём расстояние плоскости полигона trm
		// set trm polygon plane distance
		poly->plane.FitThroughPoint( tw.edges[abs(poly->edges[0])].start );
		// [RU] получаем габариты полигона из габаритов рёбер
		// get polygon bounds from edge bounds
		poly->rotationBounds.Clear();
		for ( j = 0; j < poly->numEdges; j++ ) {
			// [RU] добавляем габариты вращения ребра в габариты вращения полигона
			// add edge rotation bounds to polygon rotation bounds
			edge = &tw.edges[abs( poly->edges[j] )];
			poly->rotationBounds.AddBounds( edge->rotationBounds );
		}
		// [RU] получаем габариты трассировки из габаритов полигонов
		// get trace bounds from polygon bounds
		tw.bounds.AddBounds( poly->rotationBounds );
	}

	// [EN] Compute BSP trace extents: tw.size[0/1] are the offsets of the trace bounds relative to tw.start, and tw.extents[i] = max(|size[0][i]|, |size[1][i]|) + maxErr + CM_BOX_EPSILON. MaxErr accounts for the straight-segment approximation of the circular arc, CM_BOX_EPSILON is safety padding. These extents are used by the axial BSP tree traversal in CollisionModel_trace.cpp to decide which subtrees the swept volume can touch.
	// [RU] Вычисляем экстенты трассировки для BSP: tw.size[0/1] — смещения габаритов трассировки относительно tw.start, а tw.extents[i] = max(|size[0][i]|, |size[1][i]|) + maxErr + CM_BOX_EPSILON. MaxErr учитывает приближение дуги окружности отрезками, CM_BOX_EPSILON — страховочный допуск. Эти экстенты использует обход осевого BSP-дерева в CollisionModel_trace.cpp, чтобы решать, какие поддеревья может задеть заметаемый объём.
	// extents including the maximum error of the circle approximation traced through the axial BSP tree
	// [RU] extents с учётом максимальной ошибки аппроксимации окружности при обходе осевого BSP-дерева
	for ( i = 0; i < 3; i++ ) {
		tw.size[0][i] = tw.bounds[0][i] - tw.start[i];
		tw.size[1][i] = tw.bounds[1][i] - tw.start[i];
		if ( idMath::Fabs( tw.size[0][i] ) > idMath::Fabs( tw.size[1][i] ) ) {
			tw.extents[i] = idMath::Fabs( tw.size[0][i] ) + maxErr + CM_BOX_EPSILON;
		} else {
			tw.extents[i] = idMath::Fabs( tw.size[1][i] ) + maxErr + CM_BOX_EPSILON;
		}
	}

	// [EN] Detect whether the rotation axis intersects the trm (used together with vertex polygonSide for convex back-face pruning). If tw.start == tw.origin, the reference point itself lies on the axis -> axisIntersectsTrm = true. Otherwise build the Pluecker line plaxis of the axis ray from tw.origin along tw.axis and test each trm polygon whose plane normal is not pointing along +axis (poly->plane.Normal()·tw->axis > 0 is skipped). For an edge, compute once (cached in edge->bitNum: bit 0 = FLOATSIGNBITSET(side), bit 1 = 2 marks computed) on which side of the axis line the edge lies via the permuted inner product. Compare that bit with the edge direction sign INTSIGNBITSET(edgeNum): if they differ the axis line exits the polygon through this edge, so break to the next polygon. If all edges agree (loop reaches numEdges), the axis passes through the polygon interior -> axisIntersectsTrm = true and stop; this also means the axis passes through the convex trm. Quirk: the cm_trmEdge_t::bitNum field (originally "vertex bit number") is repurposed here as a 2-bit cache shared between polygons through the same edge.
	// [RU] Определяем, пересекает ли ось вращения trm (используется вместе с polygonSide вершин для отсечения обратных сторон выпуклой trm). Если tw.start == tw.origin, сама опорная точка лежит на оси -> axisIntersectsTrm = true. Иначе строим прямую Плюккера plaxis луча оси из tw.origin вдоль tw.axis и проверяем каждый полигон trm, чья нормаль плоскости не направлена вдоль +axis (при poly->plane.Normal()·tw->axis > 0 пропускаем). Для ребра один раз вычисляем (кэш в edge->bitNum: бит 0 = FLOATSIGNBITSET(side), бит 1 = 2 означает «вычислено»), по какую сторону от прямой оси лежит ребро, через переставленное скалярное произведение. Сравниваем этот бит со знаком направления ребра INTSIGNBITSET(edgeNum): если они различаются, прямая оси выходит из полигона через это ребро — break и переход к следующему полигону. Если все рёбра согласованы (цикл дошёл до numEdges), ось проходит через внутренность полигона -> axisIntersectsTrm = true и остановка; значит, ось проходит и через выпуклую trm. Особенность: поле cm_trmEdge_t::bitNum (изначально «номер бита вершины») здесь переиспользуется как 2-битный кэш, общий для полигонов, использующих одно ребро.
	// for back-face culling
	// [RU] для отсечения обратных сторон
	if ( tw.isConvex ) {
		if ( tw.start == tw.origin ) {
			tw.axisIntersectsTrm = true;
		} else {
		// [RU] определяем, пересекает ли ось вращения trm
			// determine if the rotation axis intersects the trm
			plaxis.FromRay( tw.origin, tw.axis );
			for ( poly = tw.polys, i = 0; i < tw.numPolys; i++, poly++ ) {
			// [RU] отсекаем обратные стороны полигонов
				// back face cull polygons
				if ( poly->plane.Normal() * tw.axis > 0.0f ) {
					continue;
				}
			// [RU] проверяем, проходит ли ось между рёбрами полигона
				// test if the axis goes between the polygon edges
				for ( j = 0; j < poly->numEdges; j++ ) {
					edgeNum = poly->edges[j];
					edge = tw.edges + abs(edgeNum);
					if ( !(edge->bitNum & 2) ) {
						d = plaxis.PermutedInnerProduct( edge->pl );
					// [EN] FLOATSIGNBITSET(d) gives the side bit (0/1), OR with 2 marks the cache as computed; next time this edge is encountered the side is read from the cache instead of recomputing the Pluecker product.
					// [RU] FLOATSIGNBITSET(d) даёт бит стороны (0/1), ИЛИ с 2 помечает кэш как вычисленный; при следующей встрече этого ребра сторона читается из кэша без повторного вычисления произведения Плюккера.
						edge->bitNum = FLOATSIGNBITSET( d ) | 2;
					}
				// [EN] Compare the cached side bit (bit 0) with the edge orientation sign; mismatch means the axis is outside the polygon at this edge, so break.
				// [RU] Сравниваем кэшированный бит стороны (бит 0) со знаком ориентации ребра; несовпадение означает, что ось вне полигона по этому ребру, поэтому break.
					if ( ( edge->bitNum ^ INTSIGNBITSET( edgeNum ) ) & 1 ) {
						break;
					}
				}
				if ( j >= poly->numEdges ) {
					tw.axisIntersectsTrm = true;
					break;
				}
			}
		}
	}

	// [EN] Setup the rotation heart plane: plane perpendicular to the rotation axis through tw.start. maxDistFromHeartPlane1 becomes the largest absolute distance of any trm vertex from this plane plus CM_BOX_EPSILON. Since rotation preserves the coordinate along the axis, no polygon farther from the plane than that can be touched; RotateTrmThroughPolygon rejects such polygons early.
	// [RU] Строим сердечную плоскость вращения: плоскость, перпендикулярная оси вращения, через tw.start. maxDistFromHeartPlane1 становится наибольшим абсолютным расстоянием любой вершины trm от этой плоскости плюс CM_BOX_EPSILON. Вращение сохраняет координату вдоль оси, поэтому полигон дальше этого расстояния от плоскости задеть невозможно; RotateTrmThroughPolygon рано отсеивает такие полигоны.
	// setup rotation heart plane
	// [RU] настраиваем сердечную плоскость вращения
	tw.heartPlane1.SetNormal( tw.axis );
	tw.heartPlane1.FitThroughPoint( tw.start );
	tw.maxDistFromHeartPlane1 = 0.0f;
	for ( i = 0; i < tw.numVerts; i++ ) {
		d = idMath::Fabs( tw.heartPlane1.Distance( tw.vertices[i].p ) );
		if ( d > tw.maxDistFromHeartPlane1 ) {
			tw.maxDistFromHeartPlane1 = d;
		}
	}
	tw.maxDistFromHeartPlane1 += CM_BOX_EPSILON;

	// [EN] Prepare the inverse rotation by -tw->angle around the same model-space origin and axis. It is used by RotateVertexThroughTrmPolygon: instead of rotating the trm, model vertices are rotated backwards by the same angle and tested against the static trm polygons (relative motion).
	// [RU] Готовим обратное вращение на -tw->angle вокруг тех же модельных центра и оси. Оно используется в RotateVertexThroughTrmPolygon: вместо вращения trm вершины модели поворачиваются назад на тот же угол и проверяются против неподвижных полигонов trm (относительное движение).
	// inverse rotation to rotate model vertices towards trace model
	// [RU] обратное вращение для поворота вершин модели навстречу модели трассировки
	tw.modelVertexRotation.Set( tw.origin, tw.axis, -tw.angle );

	// [RU] трассируем через модель
	// trace through the model
	idCollisionModelManagerLocal::TraceThroughModel( &tw );

	// [EN] Convert internal state to public trace_t: copy tw.trace, compute fraction exactly as in the point-trace branch (1.0 if maxTan == initialTan, else 2*|atan(maxTan)| converted to degrees divided by |tw.angle|); assert fraction <= 1. Compute final world-space endpos by rotating world start around world rorg/axis by absolute angle startAngle + angleSpan*fraction using a re-created endRotation. endAxis = trmAxis * endRotation.ToMat3(): the trm orientation (trmAxis at angle 0) composed with the final rotation matrix (row-vector convention). If a collision occurred, contact data (in model space) is converted back to world: rotated by modelAxis if the model was rotated, shifted by modelOrigin, dist += normal·modelOrigin.
	// [RU] Переводим внутреннее состояние в публичный trace_t: копируем tw.trace, считаем fraction точно как в ветке точки (1.0, если maxTan == initialTan, иначе 2*|atan(maxTan)| в градусах, делённое на |tw.angle|); проверяем fraction <= 1. Вычисляем конечную мировую endpos, поворачивая мировой start вокруг мировых rorg/axis на абсолютный угол startAngle + angleSpan*fraction новым endRotation. endAxis = trmAxis * endRotation.ToMat3(): ориентация trm (trmAxis при угле 0), скомпонованная с итоговой матрицей поворота (соглашение вектор-строка). Если было столкновение, данные контакта (в пространстве модели) переводятся обратно в мир: поворот на modelAxis, если модель была повёрнута, сдвиг на modelOrigin, dist += normal·modelOrigin.
	// store results
	// [RU] сохраняем результаты
	*results = tw.trace;
	results->endpos = start;
	if ( tw.maxTan == initialTan ) {
		results->fraction = 1.0f;
	} else {
		results->fraction = idMath::Fabs( atan( tw.maxTan ) * ( 2.0f * 180.0f / idMath::PI ) / tw.angle );
	}
	assert( results->fraction <= 1.0f );
	endRotation.Set( rorg, axis, startAngle + (endAngle-startAngle) * results->fraction );
	endRotation.RotatePoint( results->endpos );
	results->endAxis = trmAxis * endRotation.ToMat3();

	if ( results->fraction < 1.0f ) {
		// [RU] поворачиваем нормаль плоскости трассировки, если столкновение было с повёрнутой моделью
		// rotate trace plane normal if there was a collision with a rotated model
		if ( model_rotated ) {
			results->c.normal *= modelAxis;
			results->c.point *= modelAxis;
		}
		// [EN] Translate contact point and plane distance from model space to world space by modelOrigin.
		// [RU] Переводим точку контакта и расстояние плоскости из пространства модели в мировое сдвигом на modelOrigin.
		results->c.point += modelOrigin;
		results->c.dist += modelOrigin * results->c.normal;
	}
}

/*
================
idCollisionModelManagerLocal::Rotation
================
*/
// [EN] Debug-only re-entrancy guard for Rotation(): prevents the debug self-checks below from recursively calling Rotation() and looping forever when cm_debugCollision is enabled (only compiled in debug builds).
// [RU] Отладочный защитный флаг повторного входа для Rotation(): не даёт отладочным самопроверкам ниже рекурсивно вызывать Rotation() и уходить в бесконечную рекурсию при включённом cm_debugCollision (компилируется только в отладочных сборках).
#ifdef _DEBUG
// [EN] entered: recursion guard; 0 = not inside a debug Contents/Rotation self-check, 1 = self-check in progress.
// [RU] entered — защита от рекурсии; 0 = не внутри отладочной самопроверки Contents/Rotation, 1 = самопроверка выполняется.
static int entered = 0;
#endif

/*
===================
[EN] Rotation: public entry point for rotational collision detection of a trace model (or a point when trm == NULL) rotated by the given idRotation. Zero angle is treated as a position test (ContentsTrm). Angles of 180 degrees or more (in absolute value) are split into several Rotation180 calls each strictly smaller than 180 degrees (two steps for 180..360, three 120-degree steps for >=360), because Rotation180's math and asserts require |angle| < 180. Smaller angles call Rotation180 once from 0 to rotation.GetAngle(). Results are stored in *results. Debug builds optionally run cm_debugCollision self-checks before/after the trace (variables startsolid / tr are only used for debugger inspection).
[RU] Rotation: публичная точка входа для обнаружения столкновений при вращении модели трассировки (или точки при trm == NULL) на заданный idRotation. Нулевой угол трактуется как проверка положения (ContentsTrm). Углы от 180 градусов и больше (по модулю) разбиваются на несколько вызовов Rotation180, каждый строго меньше 180 градусов (два шага для 180..360, три шага по 120 градусов для >=360), потому что математика и assert-ы Rotation180 требуют |angle| < 180. Меньшие углы вызывают один Rotation180 от 0 до rotation.GetAngle(). Результат сохраняется в *results. В debug-сборках при cm_debugCollision выполняются самопроверки до/после трассировки (переменные startsolid / tr нужны только для просмотра в отладчике).
@param results [EN] Output trace result (fraction, endpos, endAxis, contact, contents). [RU] Выходной результат трассировки (fraction, endpos, endAxis, контакт, contents).
@param start [EN] Trace model (or point) position in world space at the start; must not alias results memory. [RU] Позиция модели трассировки (или точки) в мире на старте; не должна пересекаться с памятью results.
@param rotation [EN] Rotation to apply: origin, axis (vec) and signed angle in degrees. [RU] Применяемое вращение: центр, ось (vec) и знаковый угол в градусах.
@param trm [EN] Trace model, or NULL for a point trace. [RU] Модель трассировки или NULL для трассировки точки.
@param trmAxis [EN] Trace model orientation in world space; must not alias results memory. [RU] Ориентация модели трассировки в мире; не должна пересекаться с памятью results.
@param contentMask [EN] Contents flags that can block the rotation. [RU] Флаги содержимого, которые могут заблокировать вращение.
@param model [EN] Collision model handle. [RU] Дескриптор коллизионной модели.
@param modelOrigin [EN] Model origin in world space. [RU] Начало модели в мировых координатах.
@param modelAxis [EN] Model orientation in world space. [RU] Ориентация модели в мировых координатах.
@return [EN] Nothing; *results is filled. [RU] Ничего; заполняется *results.
===================
*/
void idCollisionModelManagerLocal::Rotation( trace_t *results, const idVec3 &start, const idRotation &rotation,
										const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
										cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) {
	// [EN] tmp = declared but never used in this function (original leftover).
	// [RU] tmp — объявлена, но в этой функции не используется (оригинальный остаток).
	idVec3 tmp;
	// [EN] maxa = target total angle magnitude limit for the split rotation (360 for |angle|>=360, else the rotation angle itself); stepa = signed angle of one sub-rotation step; a = current absolute angle of the step loop; lasta = previous step's absolute angle (start of the current segment).
	// [RU] maxa — целевой предел полного угла для разбитого поворота (360 при |angle|>=360, иначе сам угол поворота); stepa — знаковый угол одного шага; a — текущий абсолютный угол цикла шагов; lasta — абсолютный угол предыдущего шага (начало текущего сегмента).
	float maxa, stepa, a, lasta;

	// [EN] Safety assertions: the input references start and trmAxis must not point inside the output results structure, because results is memset just below while the inputs are still read afterwards.
	// [RU] Страховочные проверки: входные ссылки start и trmAxis не должны указывать внутрь выходной структуры results, потому что results ниже обнуляется memset, а входные данные ещё читаются дальше.
	assert( ((byte *)&start) < ((byte *)results) || ((byte *)&start) > (((byte *)results) + sizeof( trace_t )) );
	assert( ((byte *)&trmAxis) < ((byte *)results) || ((byte *)&trmAxis) > (((byte *)results) + sizeof( trace_t )) );

	// [EN] Zero the whole result structure first so every field has a deterministic default value (fraction 0, contact type CONTACT_NONE, NULL material, ...); subsequent steps overwrite it.
	// [RU] Сначала обнуляем всю структуру результата, чтобы у всех полей было предсказуемое значение по умолчанию (fraction 0, тип контакта CONTACT_NONE, NULL-материал, ...); дальнейшие шаги её перезапишут.
	memset( results, 0, sizeof( *results ) );

	// [EN] Zero rotation angle is a "special position test": instead of sweeping, ask which contents already overlap the trm/point at start (delegates to ContentsTrm, which fills results and returns).
	// [RU] Нулевой угол поворота — «специальная проверка положения»: вместо заметания спрашиваем, какое содержимое уже пересекает trm/точку в start (вызывается ContentsTrm, которая заполняет results и возвращает управление).
	// if special position test
	// [RU] если это специальная проверка положения (угол 0)
	if ( rotation.GetAngle() == 0.0f ) {
		idCollisionModelManagerLocal::ContentsTrm( results, start, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
		return;
	}

#ifdef _DEBUG
	// [EN] Debug-only pre-check (cvar cm_debugCollision, debug builds only): test whether the trm is already stuck in solid at the starting position before rotating. The result is stored in startsolid and never read — original debug aid for a breakpoint/inspection. entered prevents nested debug checks during Contents().
	// [RU] Отладочная предварительная проверка (cvar cm_debugCollision, только debug-сборки): проверяем, не застряла ли trm в твёрдом теле уже в стартовой позиции до поворота. Результат пишется в startsolid и нигде не читается — оригинальная отладочная помощь для точки останова/просмотра. entered предотвращает вложенные отладочные проверки во время Contents().
	// [EN] startsolid = true if Contents(start, ...) & contentMask is non-zero (set but unused — original debug-only variable).
	// [RU] startsolid = true, если Contents(start, ...) & contentMask ненулевое (записывается, но не используется — оригинальная отладочная переменная).
	bool startsolid = false;
	// [RU] проверяем, не застряли ли мы уже в самом начале
	// test whether or not stuck to begin with
	if ( cm_debugCollision.GetBool() ) {
		if ( !entered ) {
			entered = 1;
		// [RU] если уже всё сломано в самом начале
			// if already messed up to begin with
			if ( idCollisionModelManagerLocal::Contents( start, trm, trmAxis, -1, model, modelOrigin, modelAxis ) & contentMask ) {
				startsolid = true;
			}
			entered = 0;
		}
	}
#endif

	// [EN] Large rotations are split into sub-rotations strictly smaller than 180 degrees because Rotation180 asserts and assumes |angle| < 180 and its tangent-based math only handles less than a half-turn per call:
	// [EN]   - angle >= 360: maxa = 360, stepa = 120 -> three steps of 120 degrees;
	// [EN]   - angle <= -360: maxa = -360, stepa = -120 -> three steps of -120 degrees;
	// [EN]   - otherwise (180 <= |angle| < 360): maxa = angle, stepa = angle/2 -> two equal steps (each |stepa| < 180).
	// [EN] Original quirk: for |angle| > 360 the loop covers only |maxa| = 360 degrees (one turn), while the final fraction below divides by the full rotation.GetAngle(), so e.g. a 720-degree request performs only one turn and reports fraction scaled by 360/720.
	// [RU] Большие повороты разбиваются на подповороты строго меньше 180 градусов, потому что Rotation180 требует |angle| < 180 (assert и математика на тангенсе половины угла рассчитаны на неполный оборот за вызов):
	// [RU]   - angle >= 360: maxa = 360, stepa = 120 -> три шага по 120 градусов;
	// [RU]   - angle <= -360: maxa = -360, stepa = -120 -> три шага по -120 градусов;
	// [RU]   - иначе (180 <= |angle| < 360): maxa = angle, stepa = angle/2 -> два равных шага (каждый |stepa| < 180).
	// [RU] Оригинальная особенность: при |angle| > 360 цикл покрывает только |maxa| = 360 градусов (один оборот), а итоговая доля ниже делится на полный rotation.GetAngle(), поэтому, например, запрос на 720 градусов выполняет лишь один оборот и возвращает fraction, масштабированную на 360/720.
	if ( rotation.GetAngle() >= 180.0f || rotation.GetAngle() <= -180.0f) {
		// [EN] Three 120-degree steps for a full turn or more (strictly < 180 each). For a negative angle the sign of maxa/stepa is negative, see the else-if below.
		// [RU] Три шага по 120 градусов для полного оборота и больше (каждый строго < 180). Для отрицательного угла знаки maxa/stepa отрицательны (см. else-if ниже).
		if ( rotation.GetAngle() >= 360.0f ) {
			maxa = 360.0f;
			// [RU] три шага, каждый строго < 180 градусов
			stepa = 120.0f;			// three steps strictly < 180 degrees
		} else if ( rotation.GetAngle() <= -360.0f ) {
			maxa = -360.0f;
			// [RU] три шага, каждый строго < 180 градусов (отрицательное направление)
			stepa = -120.0f;		// three steps strictly < 180 degrees
		} else {
			maxa = rotation.GetAngle();
			// [RU] два шага, каждый строго < 180 градусов
			stepa = rotation.GetAngle() * 0.5f;	// two steps strictly < 180 degrees
		}
		// [EN] Step loop: lasta = previous absolute angle, a = current absolute angle (first step starts at a = stepa with lasta = 0). The loop condition |a| < |maxa| + 1.0f includes the final step with a 1-degree slack for floating point rounding. Each iteration tests the segment [lasta, a] with Rotation180. On the first colliding segment (fraction < 1), convert the segment fraction to a fraction of the whole rotation: how far into this segment we stopped is lasta + stepa * results->fraction, divided by the original rotation.GetAngle(); both numerator and denominator are negative for negative rotations, giving a positive fraction.
		// [RU] Цикл шагов: lasta — предыдущий абсолютный угол, a — текущий абсолютный угол (первый шаг начинается с a = stepa при lasta = 0). Условие |a| < |maxa| + 1.0f включает последний шаг с запасом в 1 градус на округление. Каждая итерация проверяет сегмент [lasta, a] через Rotation180. На первом сегменте со столкновением (fraction < 1) доля сегмента пересчитывается в долю всего поворота: пройденный угол = lasta + stepa * results->fraction, делённый на исходный rotation.GetAngle(); для отрицательных поворотов и числитель, и знаменатель отрицательны, что даёт положительную долю.
		for ( lasta = 0.0f, a = stepa; fabs( a ) < fabs( maxa ) + 1.0f; lasta = a, a += stepa ) {
			// [RU] частичный поворот (сегмент меньше 180 градусов)
			// partial rotation
			// [EN] Segment call: startAngle = lasta, endAngle = a, same world start/trm/model parameters; Rotation180 writes segment results into results (fraction relative to this segment).
			// [RU] Вызов сегмента: startAngle = lasta, endAngle = a, те же мировые start/trm/параметры модели; Rotation180 записывает результат сегмента в results (fraction — доля этого сегмента).
			idCollisionModelManagerLocal::Rotation180( results, rotation.GetOrigin(), rotation.GetVec(), lasta, a, start, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
			// [RU] если есть столкновение
			// if there is a collision
			if ( results->fraction < 1.0f ) {
				// [RU] доля от полного поворота
				// fraction of total rotation
				results->fraction = (lasta + stepa * results->fraction) / rotation.GetAngle();
				return;
			}
		}
		// [EN] Every segment completed without a collision: the whole rotation is free, fraction = 1.0.
		// [RU] Все сегменты пройдены без столкновения: весь поворот свободен, fraction = 1.0.
		results->fraction = 1.0f;
		return;
	}

	// [EN] Ordinary case |angle| < 180: one exact Rotation180 call from angle 0 to rotation.GetAngle().
	// [RU] Обычный случай |angle| < 180: один точный вызов Rotation180 от угла 0 до rotation.GetAngle().
	idCollisionModelManagerLocal::Rotation180( results, rotation.GetOrigin(), rotation.GetVec(), 0.0f, rotation.GetAngle(), start, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );

#ifdef _DEBUG
	// [EN] Debug-only missed-collision self-check (cvar cm_debugCollision, debug builds only): after the rotation, test whether the trm ended up stuck inside contentMask at its final position (Contents != 0). If so, call Contents once more (return value ignored — original code) and re-run the entire Rotation into a local trace_t tr "to find out where it failed"; that result is also never read by the game, it exists only for debugger inspection/breakpoints/asserts inside the rerun. entered guards against recursive re-entry of this check.
	// [RU] Отладочная самопроверка пропущенных столкновений (cvar cm_debugCollision, только debug-сборки): после поворота проверяем, не оказалась ли trm застрявшей в contentMask в конечной позиции (Contents != 0). Если да, ещё раз вызываем Contents (результат игнорируется — так в оригинале) и повторяем весь Rotation в локальную trace_t tr «чтобы выяснить, где он ошибся»; этот результат игра тоже не читает, он нужен только для отладчика/точек останова/assert при повторе. entered защищает от рекурсивного повторного входа в эту проверку.
	// test for missed collisions
	if ( cm_debugCollision.GetBool() ) {
		if ( !entered ) {
			entered = 1;
			// [RU] если trm застряла в модели
			// if the trm is stuck in the model
			if ( idCollisionModelManagerLocal::Contents( results->endpos, trm, results->endAxis, -1, model, modelOrigin, modelAxis ) & contentMask ) {
				// [EN] tr = local scratch trace_t for the debug rerun; it is never read afterwards (original code).
				// [RU] tr — локальный черновой trace_t для отладочного повтора; далее он нигде не читается (так в оригинале).
				trace_t tr;

				// [EN] Original quirk: this Contents call repeats the same query as the if condition above and its return value is discarded; the next line re-runs the whole Rotation into tr.
				// [RU] Оригинальная особенность: этот вызов Contents повторяет тот же запрос, что и условие if выше, а его результат отбрасывается; следующая строка заново запускает весь Rotation в tr.
				// test where the trm is stuck in the model
				// [RU] проверяем, где именно trm застряла в модели
				idCollisionModelManagerLocal::Contents( results->endpos, trm, results->endAxis, -1, model, modelOrigin, modelAxis );
				// [RU] повторно запускаем обнаружение столкновений, чтобы выяснить, где оно ошиблось
				// re-run collision detection to find out where it failed
				// [EN] Recursive debug rerun with the same arguments; entered == 1 so the nested call skips its own debug checks and simply recomputes the trace into tr (result unused).
				// [RU] Рекурсивный отладочный повтор с теми же аргументами; entered == 1, поэтому вложенный вызов пропускает свои отладочные проверки и просто пересчитывает трассировку в tr (результат не используется).
				idCollisionModelManagerLocal::Rotation( &tr, start, rotation, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
			}
			entered = 0;
		}
	}
#endif
}
