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

// [EN] Precompiled header (must be first).
// [RU] Предкомпилированный заголовок (должен идти первым).
#include "../idlib/precompiled.h"
// [EN] End of the precompiled part.
// [RU] Конец части с предкомпилированным заголовком.
#pragma hdrstop

// [EN] Game header: gameLocal, gameRenderWorld and the idPVS declaration.
// [RU] Заголовок игры: gameLocal, gameRenderWorld и объявление idPVS.
#include "Game_local.h"

// [EN] MAX_BOUNDS_AREAS: maximum number of areas a bounding box can touch (fixed-size arrays below).
// [RU] MAX_BOUNDS_AREAS: максимум областей, которых может касаться рамка (для массивов фиксированного размера).
#define MAX_BOUNDS_AREAS	16


// [EN] pvsPassage_t: one passage between two portals of an area.
// [RU] pvsPassage_t: один проход между двумя порталами области.
typedef struct pvsPassage_s {
// [EN] Original comment: bit set for all portals that can be seen through this passage.
// [RU] Комментарий оригинала: битовая карта порталов, видимых сквозь этот проход.
	byte *				canSee;		// bit set for all portals that can be seen through this passage
} pvsPassage_t;


// [EN] pvsPortal_t: one portal (opening between two areas) as used by the PVS builder.
// [RU] pvsPortal_t: один портал (проём между двумя областями) в том виде, как его использует построитель PVS.
typedef struct pvsPortal_s {
// [EN] Original comment: area this portal leads to.
// [RU] Комментарий оригинала: область, в которую ведёт портал.
	int					areaNum;	// area this portal leads to
// [EN] Original comment: winding goes counter clockwise seen from the area this portal is part of.
// [RU] Комментарий оригинала: контур идёт против часовой стрелки, если смотреть из области, которой принадлежит портал.
	idWinding *			w;			// winding goes counter clockwise seen from the area this portal is part of
// [EN] Original comment: winding bounds.
// [RU] Комментарий оригинала: габариты контура.
	idBounds			bounds;		// winding bounds
// [EN] Original comment: winding plane, normal points towards the area this portal leads to.
// [RU] Комментарий оригинала: плоскость контура, нормаль смотрит в область, куда ведёт портал.
	idPlane				plane;		// winding plane, normal points towards the area this portal leads to
// [EN] Original comment: passages to portals in the area this portal leads to.
// [RU] Комментарий оригинала: проходы к порталам области, в которую ведёт портал.
	pvsPassage_t *		passages;	// passages to portals in the area this portal leads to
// [EN] Original comment: true if pvs is calculated for this portal.
// [RU] Комментарий оригинала: true, если PVS для портала уже посчитан.
	bool				done;		// true if pvs is calculated for this portal
// [EN] Original comment: PVS for this portal.
// [RU] Комментарий оригинала: PVS этого портала.
	byte *				vis;		// PVS for this portal
// [EN] Original comment: used during construction.
// [RU] Комментарий оригинала: используется во время построения.
	byte *				mightSee;	// used during construction
} pvsPortal_t;


// [EN] pvsArea_t: an area of the world (a closed region connected through portals).
// [RU] pvsArea_t: область мира (замкнутая зона, связанная через порталы).
typedef struct pvsArea_s {
// [EN] Original comment: number of portals in this area.
// [RU] Комментарий оригинала: число порталов в области.
	int					numPortals;	// number of portals in this area
// [EN] Original comment: bounds of the whole area.
// [RU] Комментарий оригинала: габариты всей области.
	idBounds			bounds;		// bounds of the whole area
// [EN] Original comment: array with pointers to the portals of this area.
// [RU] Комментарий оригинала: массив указателей на порталы этой области.
	pvsPortal_t **		portals;	// array with pointers to the portals of this area
} pvsArea_t;


// [EN] pvsStack_t: entry of the recursion stack used while flooding through passages.
// [RU] pvsStack_t: запись стека рекурсии при обходе проходов.
typedef struct pvsStack_s {
// [EN] Original comment: next stack entry.
// [RU] Комментарий оригинала: следующая запись стека.
	struct pvsStack_s *	next;		// next stack entry
// [EN] Original comment: bit set for all portals that might be visible through this passage/portal stack.
// [RU] Комментарий оригинала: битовая карта порталов, которые могут быть видны через этот стек проходов/порталов.
	byte *				mightSee;	// bit set for all portals that might be visible through this passage/portal stack
} pvsStack_t;


// [EN] idPVS constructor.
// [RU] Конструктор idPVS.
/*
================
idPVS::idPVS
================
*/
// [EN] Constructor: zeroes the counters and the current-PVS pool.
// [RU] Конструктор: обнуляет счётчики и пул текущих PVS.
idPVS::idPVS( void ) {
// [EN] i: loop index.
// [RU] i: индекс цикла.
	int i;

// [EN] numAreas/numPortals: sizes of the world data, filled by Init.
// [RU] numAreas/numPortals: размеры данных мира, заполняются в Init.
	numAreas = 0;
	numPortals = 0;

// [EN] Arrays owned by the class, allocated in Init.
// [RU] Массивы класса, выделяемые в Init.
	connectedAreas = NULL;
	areaQueue = NULL;
	areaPVS = NULL;

// [EN] The MAX_CURRENT_PVS reusable handles all start free.
// [RU] Все MAX_CURRENT_PVS переиспользуемых дескрипторов изначально свободны.
	for ( i = 0; i < MAX_CURRENT_PVS; i++ ) {
// [EN] handle.i = -1 means "free slot".
// [RU] handle.i = -1 означает «слот свободен».
		currentPVS[i].handle.i = -1;
		currentPVS[i].handle.h = 0;
		currentPVS[i].pvs = NULL;
	}

// [EN] Temporary build data, freed by DestroyPVSData.
// [RU] Временные данные построения, освобождаются в DestroyPVSData.
	pvsAreas = NULL;
	pvsPortals = NULL;
}

// [EN] idPVS destructor.
// [RU] Деструктор idPVS.
/*
================
idPVS::~idPVS
================
*/
// [EN] Destructor: releases all arrays.
// [RU] Деструктор: освобождает все массивы.
idPVS::~idPVS( void ) {
	Shutdown();
}

// [EN] GetPortalCount: total number of portals in the world.
// [RU] GetPortalCount: общее число порталов в мире.
/*
================
idPVS::GetPortalCount
================
*/
// [EN] GetPortalCount: sums NumPortalsInArea over all areas.
// [RU] GetPortalCount: суммирует NumPortalsInArea по всем областям.
int idPVS::GetPortalCount( void ) const {
// [EN] i: area index / na: number of areas / np: portal count.
// [RU] i: индекс области / na: число областей / np: число порталов.
	int i, na, np;

// [EN] Areas come from the render world (the BSP leaf/area structure).
// [RU] Области берутся из мира рендера (структура листьев/областей BSP).
	na = gameRenderWorld->NumAreas();
	np = 0;
	for ( i = 0; i < na; i++ ) {
		np += gameRenderWorld->NumPortalsInArea( i );
	}
	return np;
}

// [EN] CreatePVSData: builds pvsPortal_t/pvsArea_t arrays from the render world.
// [RU] CreatePVSData: строит массивы pvsPortal_t/pvsArea_t из мира рендера.
/*
================
idPVS::CreatePVSData
================
*/
// [EN] CreatePVSData: allocates one portal record per world portal and groups them by area.
// [RU] CreatePVSData: выделяет запись на каждый портал мира и группирует их по областям.
void idPVS::CreatePVSData( void ) {
// [EN] i/j: loops / n: portals in an area / cp: current portal / exitPortal_t portal: one portal of the world.
// [RU] i/j: циклы / n: порталов в области / cp: текущий портал / exitPortal_t portal: один портал мира.
	int i, j, n, cp;
// [EN] portal: portal returned by the render world.
// [RU] portal: портал, возвращённый миром рендера.
	exitPortal_t portal;
// [EN] area: current area / p: current portal record / portalPtrs: backing store of all portal pointers.
// [RU] area: текущая область / p: текущая запись портала / portalPtrs: общий массив указателей на порталы.
	pvsArea_t *area;
	pvsPortal_t *p, **portalPtrs;

// [EN] Without portals there is nothing to do.
// [RU] Без порталов делать нечего.
	if ( !numPortals ) {
		return;
	}

// [EN] Allocate all records at once (pvsPortals) and the area array.
// [RU] Выделить все записи сразу (pvsPortals) и массив областей.
	pvsPortals = new pvsPortal_t[numPortals];
	pvsAreas = new pvsArea_t[numAreas];
	memset( pvsAreas, 0, numAreas * sizeof( *pvsAreas ) );

// [EN] cp: index of the next portal record to fill.
// [RU] cp: индекс следующей заполняемой записи портала.
	cp = 0;
// [EN] One flat array of portal pointers, sliced per area below.
// [RU] Один плоский массив указателей на порталы, нарезаемый ниже по областям.
	portalPtrs = new pvsPortal_t*[numPortals];

// [EN] For every area:
// [RU] Для каждой области:
	for ( i = 0; i < numAreas; i++ ) {

// [EN] area: its record.
// [RU] area: её запись.
		area = &pvsAreas[i];
// [EN] Start with an empty bounds.
// [RU] Начать с пустых габаритов.
		area->bounds.Clear();
// [EN] Its portals start where the previous area's pointers ended.
// [RU] Её порталы начинаются там, где закончились указатели предыдущей области.
		area->portals = portalPtrs + cp;

// [EN] Number of portals leaving this area.
// [RU] Число порталов, выходящих из этой области.
		n = gameRenderWorld->NumPortalsInArea( i );

// [EN] For every portal:
// [RU] Для каждого портала:
		for ( j = 0; j < n; j++ ) {

// [EN] Fetch it from the render world.
// [RU] Получить его из мира рендера.
			portal = gameRenderWorld->GetPortal( i, j );

// [EN] Take the next record.
// [RU] Взять следующую запись.
			p = &pvsPortals[cp++];
// [EN] Original comment: the winding goes counter clockwise seen from this area.
// [RU] Комментарий оригинала: контур идёт против часовой стрелки, если смотреть из этой области.
			// the winding goes counter clockwise seen from this area
// [EN] Copy the winding (the portal shape).
// [RU] Скопировать контур (форму портала).
			p->w = portal.w->Copy();
// [EN] Original comment: areas[1] is always the area the portal leads to.
// [RU] Комментарий оригинала: areas[1] всегда та область, в которую ведёт портал.
			p->areaNum = portal.areas[1];	// area[1] is always the area the portal leads to

// [EN] Visibility bit sets: one bit per portal.
// [RU] Битовые карты видимости: один бит на портал.
			p->vis = new byte[portalVisBytes];
			memset( p->vis, 0, portalVisBytes );
// [EN] Second bit set used while computing.
// [RU] Вторая битовая карта, используемая при вычислениях.
			p->mightSee = new byte[portalVisBytes];
			memset( p->mightSee, 0, portalVisBytes );
// [EN] Cache bounds and plane of the winding.
// [RU] Закэшировать габариты и плоскость контура.
			p->w->GetBounds( p->bounds );
			p->w->GetPlane( p->plane );
// [EN] Original comment: plane normal points to outside the area.
// [RU] Комментарий оригинала: нормаль плоскости смотрит наружу области.
			// plane normal points to outside the area
// [EN] Negate to make it point into the area the portal leads to.
// [RU] Инвертировать, чтобы она смотрела в область, куда ведёт портал.
			p->plane = -p->plane;
// [EN] Original comment: no PVS calculated for this portal yet.
// [RU] Комментарий оригинала: PVS для портала ещё не посчитан.
			// no PVS calculated for this portal yet
			p->done = false;

// [EN] Append the portal to its area.
// [RU] Добавить портал в его область.
			area->portals[area->numPortals] = p;
			area->numPortals++;

// [EN] Grow the area bounds by the portal bounds.
// [RU] Расширить габариты области габаритами портала.
			area->bounds += p->bounds;
		}
	}
}

// [EN] DestroyPVSData: frees what CreatePVSData allocated.
// [RU] DestroyPVSData: освобождает то, что выделил CreatePVSData.
/*
================
idPVS::DestroyPVSData
================
*/
// [EN] DestroyPVSData: releases the portal pointer array, the areas and the portal records.
// [RU] DestroyPVSData: освобождает массив указателей на порталы, области и записи порталов.
void idPVS::DestroyPVSData( void ) {
// [EN] i: portal index.
// [RU] i: индекс портала.
	int i;

// [EN] Already destroyed.
// [RU] Уже освобождено.
	if ( !pvsAreas ) {
		return;
	}

// [EN] Original comment: delete portal pointer array.
// [RU] Комментарий оригинала: удалить массив указателей на порталы.
	// delete portal pointer array
// [EN] All area pointer slices live in one allocation, which starts at area 0.
// [RU] Все срезы указателей областей живут в одном выделении, начинающемся с области 0.
	delete[] pvsAreas[0].portals;

// [EN] Original comment: delete all areas.
// [RU] Комментарий оригинала: удалить все области.
	// delete all areas
	delete[] pvsAreas;
	pvsAreas = NULL;

// [EN] Original comment: delete portal data.
// [RU] Комментарий оригинала: удалить данные порталов.
	// delete portal data
	for ( i = 0; i < numPortals; i++ ) {
// [EN] Per-portal visibility arrays.
// [RU] Массивы видимости каждого портала.
		delete[] pvsPortals[i].vis;
		delete[] pvsPortals[i].mightSee;
// [EN] And the winding copy.
// [RU] И копию контура.
		delete pvsPortals[i].w;
	}

// [EN] Original comment: delete portals.
// [RU] Комментарий оригинала: удалить порталы.
	// delete portals
	delete[] pvsPortals;
	pvsPortals = NULL;
}

// [EN] FloodFrontPortalPVS_r: recursive flood fill over the portal graph.
// [RU] FloodFrontPortalPVS_r: рекурсивное заполнение по графу порталов.
/*
================
idPVS::FloodFrontPortalPVS_r
================
*/
// [EN] FloodFrontPortalPVS_r: marks all portals reachable from `areaNum` in the mightSee set as visible.
// [RU] FloodFrontPortalPVS_r: помечает все порталы, достижимые из `areaNum` в множестве mightSee, как видимые.
// @param portal [EN] source portal whose vis set is filled / [RU] исходный портал, чья карта vis заполняется
// @param areaNum [EN] area currently being flooded / [RU] область, по которой идёт обход
void idPVS::FloodFrontPortalPVS_r( pvsPortal_t *portal, int areaNum ) const {
// [EN] i: portal index in the area / n: global portal number / p: current portal.
// [RU] i: индекс портала в области / n: глобальный номер портала / p: текущий портал.
	int i, n;
// [EN] area: current area.
// [RU] area: текущая область.
	pvsArea_t *area;
	pvsPortal_t *p;

// [EN] The area record.
// [RU] Запись области.
	area = &pvsAreas[ areaNum ];

// [EN] Walk its portals.
// [RU] Обойти её порталы.
	for ( i = 0; i < area->numPortals; i++ ) {
		p = area->portals[i];
// [EN] Global portal number (pointer difference).
// [RU] Глобальный номер портала (разность указателей).
		n = p - pvsPortals;
// [EN] Original comment: don't flood through if this portal is not at the front.
// [RU] Комментарий оригинала: не проходить дальше, если портал не спереди.
		// don't flood through if this portal is not at the front
// [EN] Bit test: n>>3 selects the byte, 1<<(n&7) the bit.
// [RU] Проверка бита: n>>3 выбирает байт, 1<<(n&7) — бит.
		if ( !( portal->mightSee[ n>>3 ] & (1 << (n&7)) ) ) {
			continue;
		}
// [EN] Original comment: don't flood through if already visited this portal.
// [RU] Комментарий оригинала: не проходить дальше, если портал уже посещён.
		// don't flood through if already visited this portal
		if ( portal->vis[ n>>3 ] & (1 << (n&7)) ) {
			continue;
		}
// [EN] Original comment: this portal might be visible.
// [RU] Комментарий оригинала: этот портал может быть виден.
		// this portal might be visible
		portal->vis[ n>>3 ] |= (1 << (n&7));
// [EN] Original comment: flood through the portal.
// [RU] Комментарий оригинала: пройти через портал дальше.
		// flood through the portal
		FloodFrontPortalPVS_r( portal, p->areaNum );
	}
}

// [EN] FrontPortalPVS: computes, for every portal, the set of portals potentially visible in front of it.
// [RU] FrontPortalPVS: для каждого портала вычисляет множество порталов, потенциально видимых перед ним.
/*
================
idPVS::FrontPortalPVS
================
*/
// [EN] FrontPortalPVS: O(portals x areas x portals) conservative visibility test, then a flood fill.
// [RU] FrontPortalPVS: консервативная проверка видимости за O(порталы × области × порталы), затем обход.
void idPVS::FrontPortalPVS( void ) const {
// [EN] i: source portal / j: area / k: winding point / n: target portal number / p: portal index in area / side1/side2/areaSide: plane side results.
// [RU] i: исходный портал / j: область / k: точка контура / n: номер целевого портала / p: индекс портала в области / side1/side2/areaSide: результаты «стороны плоскости».
	int i, j, k, n, p, side1, side2, areaSide;
// [EN] p1: source portal / p2: target portal.
// [RU] p1: исходный портал / p2: целевой портал.
	pvsPortal_t *p1, *p2;
// [EN] area: current area.
// [RU] area: текущая область.
	pvsArea_t *area;

// [EN] For every source portal.
// [RU] Для каждого исходного портала.
	for ( i = 0; i < numPortals; i++ ) {
// [EN] Its record.
// [RU] Его запись.
		p1 = &pvsPortals[i];

// [EN] Against every area.
// [RU] Против каждой области.
		for ( j = 0; j < numAreas; j++ ) {

// [EN] The area.
// [RU] Область.
			area = &pvsAreas[j];

// [EN] Which side of the portal plane the whole area is on.
// [RU] С какой стороны плоскости портала находится вся область.
			areaSide = side1 = area->bounds.PlaneSide( p1->plane );

// [EN] Original comment: if the whole area is at the back side of the portal.
// [RU] Комментарий оригинала: если вся область с обратной стороны портала.
			// if the whole area is at the back side of the portal
// [EN] Behind the source portal: it cannot be seen.
// [RU] Позади исходного портала: его не видно.
			if ( areaSide == PLANESIDE_BACK ) {
				continue;
			}

// [EN] For every portal of the area.
// [RU] Для каждого портала области.
			for ( p = 0; p < area->numPortals; p++ ) {
	
// [EN] Target portal.
// [RU] Целевой портал.
				p2 = area->portals[p];

// [EN] Original comment: if the whole area is not at the front we need to check.
// [RU] Комментарий оригинала: если область не полностью спереди, нужна проверка.
				// if we the whole area is not at the front we need to check
// [EN] Area straddles the plane: test the target portal.
// [RU] Область пересекает плоскость: проверить целевой портал.
				if ( areaSide != PLANESIDE_FRONT ) {
// [EN] Original comment: if the second portal is completely at the back side of the first portal.
// [RU] Комментарий оригинала: если второй портал полностью с обратной стороны первого.
					// if the second portal is completely at the back side of the first portal
					side1 = p2->bounds.PlaneSide( p1->plane );
					if ( side1 == PLANESIDE_BACK ) {
						continue;
					}
				}

// [EN] Original comment: if the first portal is completely at the front of the second portal.
// [RU] Комментарий оригинала: если первый портал полностью спереди второго.
				// if the first portal is completely at the front of the second portal
				side2 = p1->bounds.PlaneSide( p2->plane );
// [EN] Then the second portal cannot see the first one.
// [RU] Тогда второй портал не видит первый.
				if ( side2 == PLANESIDE_FRONT ) {
					continue;
				}

// [EN] Original comment: if the second portal is not completely at the front of the first portal.
// [RU] Комментарий оригинала: если второй портал не полностью спереди первого.
				// if the second portal is not completely at the front of the first portal
				if ( side1 != PLANESIDE_FRONT ) {
// [EN] Original comment: more accurate check.
// [RU] Комментарий оригинала: более точная проверка.
					// more accurate check
// [EN] Test all points of the target winding against the source plane.
// [RU] Проверить все точки контура цели относительно плоскости источника.
					for ( k = 0; k < p2->w->GetNumPoints(); k++ ) {
// [EN] Original comment: if more than an epsilon at the front side.
// [RU] Комментарий оригинала: если дальше эпсилона спереди.
						// if more than an epsilon at the front side
						if ( p1->plane.Side( (*p2->w)[k].ToVec3(), ON_EPSILON ) == PLANESIDE_FRONT ) {
							break;
						}
					}
// [EN] No point at the front: the second portal is behind the first.
// [RU] Ни одной точки спереди: второй портал позади первого.
					if ( k >= p2->w->GetNumPoints() ) {
// [EN] Original comment (on continue): second portal is at the back of the first portal.
// [RU] Комментарий оригинала (к continue): второй портал с обратной стороны первого.
						continue;	// second portal is at the back of the first portal
					}
				}

// [EN] Symmetric test for the first portal against the second plane.
// [RU] Симметричная проверка первого портала относительно плоскости второго.
				// if the first portal is not completely at the back side of the second portal
				if ( side2 != PLANESIDE_BACK ) {
					// more accurate check
					for ( k = 0; k < p1->w->GetNumPoints(); k++ ) {
						// if more than an epsilon at the back side
						if ( p2->plane.Side( (*p1->w)[k].ToVec3(), ON_EPSILON ) == PLANESIDE_BACK ) {
							break;
						}
					}
					if ( k >= p1->w->GetNumPoints() ) {
						continue;	// first portal is at the front of the second portal
					}
				}

// [EN] All conservative tests passed: mark the target as possibly visible.
// [RU] Все консервативные проверки пройдены: пометить цель как потенциально видимую.
				// the portal might be visible at the front
// [EN] Global number of the target portal.
// [RU] Глобальный номер целевого портала.
				n = p2 - pvsPortals;
// [EN] Set its bit.
// [RU] Выставить его бит.
				p1->mightSee[ n >> 3 ] |= 1 << (n&7);
			}
		}
	}

// [EN] Original comment: flood the front portal PVS for all portals.
// [RU] Комментарий оригинала: распространить PVS передних порталов для всех порталов.
	// flood the front portal pvs for all portals
// [EN] Now propagate the conservative sets along the portal graph.
// [RU] Теперь распространить консервативные множества по графу порталов.
	for ( i = 0; i < numPortals; i++ ) {
		p1 = &pvsPortals[i];
// [EN] Start from each portal into its area.
// [RU] Начать с каждого портала в его области.
		FloodFrontPortalPVS_r( p1, p1->areaNum );
	}
}

// [EN] FloodPassagePVS_r: recursion through passages, intersect visibility along the path.
// [RU] FloodPassagePVS_r: рекурсия по проходам, пересечение видимости вдоль пути.
/*
===============
idPVS::FloodPassagePVS_r
===============
*/
// [EN] FloodPassagePVS_r: from `source`, walk through `portal`, carrying the visibility of `prevStack`; returns the stack used.
// [RU] FloodPassagePVS_r: из `source` пройти через `portal`, неся видимость `prevStack`; возвращает использованный стек.
// @param source [EN] portal whose vis set is being computed / [RU] портал, чья карта vis вычисляется
// @param portal [EN] portal being passed through / [RU] портал, через который проходим
// @param prevStack [EN] stack entry with the visibility up to here / [RU] запись стека с видимостью до этого места
// @return [EN] the (possibly extended) stack / [RU] стек (возможно, расширенный)
pvsStack_t *idPVS::FloodPassagePVS_r( pvsPortal_t *source, const pvsPortal_t *portal, pvsStack_t *prevStack ) const {
// [EN] i: passage index / j: long index / n: portal number / m: current long of the new PVS.
// [RU] i: индекс прохода / j: индекс long / n: номер портала / m: текущее long нового PVS.
	int i, j, n, m;
// [EN] p: target portal / area: area being entered.
// [RU] p: целевой портал / area: область, в которую входим.
	pvsPortal_t *p;
// [EN] stack: current stack entry / passage: current passage.
// [RU] stack: текущая запись стека / passage: текущий проход.
	pvsArea_t *area;
// [EN] Word pointers used for fast bulk operations.
// [RU] Указатели на слова для быстрых пакетных операций.
	pvsStack_t *stack;
	pvsPassage_t *passage;
// [EN] sourceVis/passageVis/portalVis/mightSee: the four bit sets being intersected; prevMightSee: the previous stack's set; more: any newly visible bit.
// [RU] sourceVis/passageVis/portalVis/mightSee: четыре пересекаемых битовых набора; prevMightSee: набор предыдущего стека; more: есть ли новые видимые биты.
	long *sourceVis, *passageVis, *portalVis, *mightSee, *prevMightSee, more;

// [EN] Area the portal leads into.
// [RU] Область, в которую ведёт портал.
	area = &pvsAreas[portal->areaNum];

// [EN] Reuse the next stack entry or allocate a new one.
// [RU] Переиспользовать следующую запись стека или выделить новую.
	stack = prevStack->next;
// [EN] Original comment: if no next stack entry allocated.
// [RU] Комментарий оригинала: если следующая запись стека не выделена.
	// if no next stack entry allocated
	if ( !stack ) {
// [EN] One allocation holds the struct plus its bit set.
// [RU] Одно выделение содержит структуру и её битовую карту.
		stack = reinterpret_cast<pvsStack_t*>(new byte[sizeof(pvsStack_t) + portalVisBytes]);
// [EN] The bit set follows the struct in memory.
// [RU] Битовая карта идёт в памяти сразу за структурой.
		stack->mightSee = (reinterpret_cast<byte *>(stack)) + sizeof(pvsStack_t);
		stack->next = NULL;
		prevStack->next = stack;
	}

// [EN] Original comment: check all portals for flooding into other areas.
// [RU] Комментарий оригинала: проверить все порталы для прохода в другие области.
	// check all portals for flooding into other areas
// [EN] For every portal of the area.
// [RU] Для каждого портала области.
	for ( i = 0; i < area->numPortals; i++ ) {

// [EN] The passage from our portal to it.
// [RU] Проход от нашего портала к нему.
		passage = &portal->passages[i];

// [EN] Original comment: if this passage is completely empty.
// [RU] Комментарий оригинала: если проход полностью пуст.
		// if this passage is completely empty
// [EN] NULL = nothing can be seen through it.
// [RU] NULL = сквозь него ничего не видно.
		if ( !passage->canSee ) {
			continue;
		}

// [EN] Target portal and its global number.
// [RU] Целевой портал и его глобальный номер.
		p = area->portals[i];
		n = p - pvsPortals;

// [EN] Original comment: if this portal cannot be seen through our current portal/passage stack.
// [RU] Комментарий оригинала: если портал не виден через текущий стек порталов/проходов.
		// if this portal cannot be seen through our current portal/passage stack
		if ( !( prevStack->mightSee[n >> 3] & (1 << (n & 7)) ) ) {
			continue;
		}

// [EN] Original comment: mark the portal as visible.
// [RU] Комментарий оригинала: пометить портал как видимый.
		// mark the portal as visible
		source->vis[n >> 3] |= (1 << (n & 7));

// [EN] Original comment: get pointers to vis data.
// [RU] Комментарий оригинала: получить указатели на данные видимости.
		// get pointers to vis data
		prevMightSee = reinterpret_cast<long *>(prevStack->mightSee);
		passageVis = reinterpret_cast<long *>(passage->canSee);
		sourceVis = reinterpret_cast<long *>(source->vis);
		mightSee = reinterpret_cast<long *>(stack->mightSee);

// [EN] more: non-zero if some bit becomes visible that was not visible from the source yet.
// [RU] more: не ноль, если появился бит, ещё не видимый из исходного портала.
		more = 0;
// [EN] Original comment: use the portal PVS if it has been calculated.
// [RU] Комментарий оригинала: использовать PVS портала, если он уже посчитан.
		// use the portal PVS if it has been calculated
// [EN] Done portals have their own exact vis set.
// [RU] У готовых порталов есть собственный точный набор vis.
		if ( p->done ) {
			portalVis = reinterpret_cast<long *>(p->vis);
// [EN] Intersect all bit sets long by long.
// [RU] Пересечь все битовые наборы слово за словом.
			for ( j = 0; j < portalVisLongs; j++ ) {
// [EN] Original comment: get new PVS which is decreased by going through this passage.
// [RU] Комментарий оригинала: получить новый PVS, уменьшенный проходом.
				// get new PVS which is decreased by going through this passage
				m = *prevMightSee++ & *passageVis++ & *portalVis++;
// [EN] Original comment: check if anything might be visible through this passage that wasn't yet visible.
// [RU] Комментарий оригинала: проверить, не стало ли видно что-то новое через этот проход.
				// check if anything might be visible through this passage that wasn't yet visible
				more |= (m & ~(*sourceVis++));
// [EN] Original comment: store new PVS.
// [RU] Комментарий оригинала: сохранить новый PVS.
				// store new PVS
				*mightSee++ = m;
			}
		}
// [EN] Not computed yet: the passage already encodes what the portal might see (p->mightSee is implicitly stored in passageVis).
// [RU] Ещё не посчитан: проход уже содержит то, что портал мог бы видеть (p->mightSee неявно хранится в passageVis).
		else {
			// the p->mightSee is implicitely stored in the passageVis
// [EN] So only two sets need intersecting here.
// [RU] Поэтому здесь пересекаются только два набора.
			for ( j = 0; j < portalVisLongs; j++ ) {
				// get new PVS which is decreased by going through this passage
				m = *prevMightSee++ & *passageVis++;
				// check if anything might be visible through this passage that wasn't yet visible
				more |= (m & ~(*sourceVis++));
				// store new PVS
				*mightSee++ = m;
			}
		}

// [EN] Original comment: if nothing more can be seen.
// [RU] Комментарий оригинала: если больше ничего не видно.
		// if nothing more can be seen
		if ( !more ) {
			continue;
		}

// [EN] Original comment: go through the portal.
// [RU] Комментарий оригинала: пройти через портал.
		// go through the portal
// [EN] Recurse with the stack entry just filled; the returned tail is reused later.
// [RU] Рекурсия с только что заполненной записью стека; возвращённый хвост используется позже.
		stack->next = FloodPassagePVS_r( source, p, stack );
	}

	return stack;
}

// [EN] PassagePVS: computes the final PVS of each portal by flooding through passages.
// [RU] PassagePVS: вычисляет итоговый PVS каждого портала обходом проходов.
/*
===============
idPVS::PassagePVS
===============
*/
// [EN] PassagePVS: creates passages, floods each portal, then frees everything.
// [RU] PassagePVS: создаёт проходы, обходит каждый портал, затем освобождает всё.
void idPVS::PassagePVS( void ) const {
// [EN] i: source portal index.
// [RU] i: индекс исходного портала.
	int i;
// [EN] source: current source / stack: first stack entry / s: entry being freed.
// [RU] source: текущий источник / stack: первая запись стека / s: освобождаемая запись.
	pvsPortal_t *source;
	pvsStack_t *stack, *s;

// [EN] Original comment: create the passages.
// [RU] Комментарий оригинала: создать проходы.
	// create the passages
	CreatePassages();

// [EN] Original comment: allocate first stack entry.
// [RU] Комментарий оригинала: выделить первую запись стека.
	// allocate first stack entry
	stack = reinterpret_cast<pvsStack_t*>(new byte[sizeof(pvsStack_t) + portalVisBytes]);
	stack->mightSee = (reinterpret_cast<byte *>(stack)) + sizeof(pvsStack_t);
	stack->next = NULL;

// [EN] Original comment: calculate portal PVS by flooding through the passages.
// [RU] Комментарий оригинала: вычислить PVS порталов обходом проходов.
	// calculate portal PVS by flooding through the passages
	for ( i = 0; i < numPortals; i++ ) {
		source = &pvsPortals[i];
// [EN] Start with an empty visible set.
// [RU] Начать с пустого множества видимых.
		memset( source->vis, 0, portalVisBytes );
// [EN] Seed the stack with the conservative set of the source.
// [RU] Заполнить стек консервативным множеством источника.
		memcpy( stack->mightSee, source->mightSee, portalVisBytes );
// [EN] Flood from the source through itself.
// [RU] Обойти от источника через него самого.
		FloodPassagePVS_r( source, source, stack );
// [EN] Mark the portal as solved (later portals may reuse its PVS).
// [RU] Пометить портал решённым (следующие порталы смогут использовать его PVS).
		source->done = true;
	}

// [EN] Original comment: free the allocated stack.
// [RU] Комментарий оригинала: освободить выделенный стек.
	// free the allocated stack
// [EN] Walk the linked list, freeing each entry.
// [RU] Пройти по связанному списку, освобождая каждую запись.
	for ( s = stack; s; s = stack ) {
		stack = stack->next;
		delete[] s;
	}

// [EN] Original comment: destroy the passages.
// [RU] Комментарий оригинала: уничтожить проходы.
	// destroy the passages
	DestroyPassages();
}

// [EN] AddPassageBoundaries: adds the bounding planes of the passage between two windings.
// [RU] AddPassageBoundaries: добавляет ограничивающие плоскости прохода между двумя контурами.
/*
===============
idPVS::AddPassageBoundaries
===============
*/
// [EN] AddPassageBoundaries: tries every edge/vertex pair to find separating planes that contain the passage.
// [RU] AddPassageBoundaries: перебирает пары ребро/вершина, ища разделяющие плоскости, содержащие проход.
// @param source [EN] source winding / [RU] исходный контур
// @param pass [EN] winding of the portal to pass / [RU] контур проходимого портала
// @param flipClip [EN] flip the planes (second call) / [RU] инвертировать плоскости (второй вызов)
// @param bounds [EN] plane array to fill / [RU] массив плоскостей для заполнения
// @param numBounds [EN] in/out number of planes / [RU] число плоскостей (вход/выход)
// @param maxBounds [EN] capacity of bounds / [RU] ёмкость bounds
void idPVS::AddPassageBoundaries( const idWinding &source, const idWinding &pass, bool flipClip, idPlane *bounds, int &numBounds, int maxBounds ) const {
// [EN] i/l: edge endpoints / j: pass vertex / k: test vertex.
// [RU] i/l: концы ребра / j: вершина pass / k: проверяемая вершина.
	int			i, j, k, l;
// [EN] v1: edge direction / v2: edge-to-vertex vector / normal: candidate plane normal.
// [RU] v1: направление ребра / v2: вектор ребро-вершина / normal: нормаль кандидата.
	idVec3		v1, v2, normal;
// [EN] d: signed distance / dist: plane distance.
// [RU] d: знаковое расстояние / dist: расстояние плоскости.
	float		d, dist;
// [EN] flipTest: normal must be flipped / front: some pass point is at the front.
// [RU] flipTest: нормаль нужно инвертировать / front: какая-то точка pass спереди.
	bool		flipTest, front;
// [EN] plane: candidate separating plane.
// [RU] plane: плоскость-кандидат.
	idPlane		plane;


// [EN] Original comment: check all combinations.
// [RU] Комментарий оригинала: проверить все комбинации.
	// check all combinations	
// [EN] For each edge of the source winding.
// [RU] Для каждого ребра исходного контура.
	for ( i = 0; i < source.GetNumPoints(); i++ ) {

// [EN] Next vertex (the edge is i -> l).
// [RU] Следующая вершина (ребро i -> l).
		l = (i + 1) % source.GetNumPoints();
// [EN] Edge vector.
// [RU] Вектор ребра.
		v1 = source[l].ToVec3() - source[i].ToVec3();

// [EN] Original comment: find a vertex of pass that makes a plane that puts all vertices of pass on the front side and all vertices of source on the back side.
// [RU] Комментарий оригинала: найти вершину pass, дающую плоскость, у которой все вершины pass спереди, а все вершины source сзади.
		// find a vertex of pass that makes a plane that puts all of the
		// vertices of pass on the front side and all of the vertices of
		// source on the back side
// [EN] For every vertex of pass.
// [RU] Для каждой вершины pass.
		for ( j = 0; j < pass.GetNumPoints(); j++ ) {

// [EN] Vector from the source vertex to the pass vertex.
// [RU] Вектор от вершины source к вершине pass.
			v2 = pass[j].ToVec3() - source[i].ToVec3();

// [EN] Candidate normal.
// [RU] Нормаль-кандидат.
			normal = v1.Cross( v2 );
// [EN] Degenerate (nearly parallel) case: skip.
// [RU] Вырожденный (почти параллельный) случай: пропустить.
			if ( normal.Normalize() < 0.01f ) {
				continue;
			}
// [EN] Distance of the plane through that vertex.
// [RU] Расстояние плоскости через эту вершину.
			dist = normal * pass[j].ToVec3();

// [EN] Determine the side of the source portal.
// [RU] Определить сторону исходного портала.
			//
			// find out which side of the generated seperating plane has the
			// source portal
			//
// [EN] Test the other source vertices.
// [RU] Проверить остальные вершины source.
			flipTest = false;
			for ( k = 0; k < source.GetNumPoints(); k++ ) {
// [EN] Skip the two edge endpoints (they lie on the plane).
// [RU] Пропустить две вершины ребра (они лежат на плоскости).
				if ( k == i || k == l ) {
					continue;
				}
// [EN] Distance from the plane.
// [RU] Расстояние до плоскости.
				d = source[k].ToVec3() * normal - dist;
// [EN] Negative side:
// [RU] Отрицательная сторона:
				if ( d < -ON_EPSILON ) {
// [EN] Original comment: source is on the negative side, so we want all pass and target on the positive side.
// [RU] Комментарий оригинала: source с отрицательной стороны, значит pass и target должны быть с положительной.
					// source is on the negative side, so we want all
					// pass and target on the positive side
// [EN] Keep the normal.
// [RU] Оставить нормаль.
					flipTest = false;
					break;
				}
// [EN] Positive side:
// [RU] Положительная сторона:
				else if ( d > ON_EPSILON ) {
// [EN] Original comment: source is on the positive side, so we want all pass and target on the negative side.
// [RU] Комментарий оригинала: source с положительной стороны, значит pass и target должны быть с отрицательной.
					// source is on the positive side, so we want all
					// pass and target on the negative side
// [EN] Flip it.
// [RU] Инвертировать.
					flipTest = true;
					break;
				}
			}
// [EN] All source points on the plane: not a separating plane.
// [RU] Все точки source на плоскости: это не разделяющая плоскость.
			if ( k == source.GetNumPoints() ) {
// [EN] Original comment (on continue): planar with source portal.
// [RU] Комментарий оригинала (к continue): компланарно исходному порталу.
				continue;		// planar with source portal
			}

// [EN] Original comment: flip the normal if the source portal is backwards.
// [RU] Комментарий оригинала: инвертировать нормаль, если исходный портал «наоборот».
			// flip the normal if the source portal is backwards
// [EN] Apply the flip.
// [RU] Применить инверсию.
			if (flipTest) {
				normal = -normal;
				dist = -dist;
			}

// [EN] Original comment: if all of the pass portal points are now on the positive side, this is the separating plane.
// [RU] Комментарий оригинала: если все точки pass теперь с положительной стороны, это разделяющая плоскость.
			// if all of the pass portal points are now on the positive side,
			// this is the seperating plane
// [EN] front: at least one pass point strictly on the positive side.
// [RU] front: хотя бы одна точка pass строго с положительной стороны.
			front = false;
// [EN] Test the other pass vertices.
// [RU] Проверить остальные вершины pass.
			for ( k = 0; k < pass.GetNumPoints(); k++ ) {
// [EN] Skip the chosen vertex.
// [RU] Пропустить выбранную вершину.
				if ( k == j ) {
					continue;
				}
// [EN] Distance from the plane.
// [RU] Расстояние до плоскости.
				d = pass[k].ToVec3() * normal - dist;
// [EN] A point behind the plane: not a separating plane.
// [RU] Точка позади плоскости: это не разделяющая плоскость.
				if ( d < -ON_EPSILON ) {
					break;
				}
// [EN] Track points strictly in front.
// [RU] Отметить точки строго спереди.
				else if ( d > ON_EPSILON ) {
					front = true;
				}
			}
// [EN] Original comment (on continue): points on negative side, not a separating plane.
// [RU] Комментарий оригинала (к continue): точки с отрицательной стороны, не разделяющая плоскость.
			if ( k < pass.GetNumPoints() ) {
				continue;	// points on negative side, not a seperating plane
			}
// [EN] All pass points on the plane: degenerate, skip.
// [RU] Все точки pass на плоскости: вырожденный случай, пропустить.
			if ( !front ) {
// [EN] Original comment (on continue): planar with separating plane.
// [RU] Комментарий оригинала (к continue): компланарно разделяющей плоскости.
				continue;	// planar with seperating plane
			}

// [EN] Original comment: flip the normal if we want the back side.
// [RU] Комментарий оригинала: инвертировать нормаль, если нужна обратная сторона.
			// flip the normal if we want the back side
			if ( flipClip ) {
				plane.SetNormal( -normal );
				plane.SetDist( -dist );
			}
			else {
				plane.SetNormal( normal );
				plane.SetDist( dist );
			}

// [EN] Original comment: check if the plane is already a passage boundary.
// [RU] Комментарий оригинала: проверить, не является ли плоскость уже границей прохода.
			// check if the plane is already a passage boundary
			for ( k = 0; k < numBounds; k++ ) {
// [EN] Compare normal and distance with tolerances.
// [RU] Сравнить нормаль и расстояние с допусками.
				if ( plane.Compare( bounds[k], 0.001f, 0.01f ) ) {
					break;
				}
			}
// [EN] Already present: stop trying other vertices for this edge.
// [RU] Уже есть: прекратить перебор вершин для этого ребра.
			if ( k < numBounds ) {
				break;
			}

// [EN] Array full: warn and stop.
// [RU] Массив заполнен: предупредить и остановиться.
			if ( numBounds >= maxBounds ) {
				gameLocal.Warning( "max passage boundaries." );
				break;
			}
// [EN] Store the new boundary.
// [RU] Сохранить новую границу.
			bounds[numBounds] = plane;
// [EN] One more plane.
// [RU] На одну плоскость больше.
			numBounds++;
			break;
		}
	}
}

// [EN] CreatePassages: builds the passage visibility between portals of the same area.
// [RU] CreatePassages: строит видимость проходов между порталами одной области.
/*
================
idPVS::CreatePassages
================
*/
// [EN] MAX_PASSAGE_BOUNDS: maximum number of bounding planes of one passage.
// [RU] MAX_PASSAGE_BOUNDS: максимум ограничивающих плоскостей одного прохода.
#define MAX_PASSAGE_BOUNDS		128

// [EN] CreatePassages: for each portal, builds the passages to all portals of its area.
// [RU] CreatePassages: для каждого портала строит проходы ко всем порталам его области.
void idPVS::CreatePassages( void ) const {
// [EN] i: source portal / j: target index / l: bound index / n: target number / numBounds: bounds used / front: planes fully in front / passageMemory: bytes used / byteNum, bitNum: bit loop.
// [RU] i: исходный портал / j: индекс цели / l: индекс границы / n: номер цели / numBounds: использовано границ / front: плоскости полностью спереди / passageMemory: использовано байт / byteNum, bitNum: цикл по битам.
	int i, j, l, n, numBounds, front, passageMemory, byteNum, bitNum;
// [EN] sides: plane side of each boundary for the target portal.
// [RU] sides: сторона каждой границы для целевого портала.
	int sides[MAX_PASSAGE_BOUNDS];
// [EN] passageBounds: separating planes of the current passage.
// [RU] passageBounds: разделяющие плоскости текущего прохода.
	idPlane passageBounds[MAX_PASSAGE_BOUNDS];
// [EN] source/target: portals / p: portal being tested.
// [RU] source/target: порталы / p: проверяемый портал.
	pvsPortal_t *source, *target, *p;
// [EN] area: area of the source.
// [RU] area: область источника.
	pvsArea_t *area;
// [EN] passage: current passage record.
// [RU] passage: текущая запись прохода.
	pvsPassage_t *passage;
// [EN] winding: copy of a portal winding for clipping.
// [RU] winding: копия контура портала для отсечения.
	idFixedWinding winding;
// [EN] canSee: bit byte being built / mightSee: candidate bits / bit: current bit mask.
// [RU] canSee: собираемый байт битов / mightSee: биты-кандидаты / bit: текущая битовая маска.
	byte canSee, mightSee, bit;

// [EN] Accumulated passage memory (for the log line at the end).
// [RU] Накопленная память проходов (для итоговой строки в логе).
	passageMemory = 0;
// [EN] For every source portal.
// [RU] Для каждого исходного портала.
	for ( i = 0; i < numPortals; i++ ) {
// [EN] The portal and its area.
// [RU] Портал и его область.
		source = &pvsPortals[i];
		area = &pvsAreas[source->areaNum];

// [EN] One passage to each portal of the area.
// [RU] Один проход на каждый портал области.
		source->passages = new pvsPassage_t[area->numPortals];

// [EN] For every portal of the area (possible target).
// [RU] Для каждого портала области (возможная цель).
		for ( j = 0; j < area->numPortals; j++ ) {
// [EN] Target portal and its global number.
// [RU] Целевой портал и его глобальный номер.
			target = area->portals[j];
			n = target - pvsPortals;

// [EN] Passage record for this pair.
// [RU] Запись прохода для этой пары.
			passage = &source->passages[j];

// [EN] Original comment: if the source portal cannot see this portal.
// [RU] Комментарий оригинала: если исходный портал не видит этот.
			// if the source portal cannot see this portal
// [EN] Bit test on the conservative set.
// [RU] Проверка бита в консервативном множестве.
			if ( !( source->mightSee[ n>>3 ] & (1 << (n&7)) ) ) {
// [EN] Original comment: not all portals in the area have to be visible because areas are not necessarily convex; also no passage has to be created for the portal opposite to the source.
// [RU] Комментарий оригинала: не все порталы области обязаны быть видны, ведь области не обязательно выпуклы; проход для портала, противоположного источнику, тоже не нужен.
				// not all portals in the area have to be visible because areas are not necesarily convex
				// also no passage has to be created for the portal which is the opposite of the source
// [EN] NULL passage = "cannot see".
// [RU] NULL-проход = «не видно».
				passage->canSee = NULL;
				continue;
			}

// [EN] Otherwise allocate its visibility set.
// [RU] Иначе выделить его карту видимости.
			passage->canSee = new byte[portalVisBytes];
// [EN] Account for the memory.
// [RU] Учесть память.
			passageMemory += portalVisBytes;

// [EN] Original comment: boundary plane normals point inwards.
// [RU] Комментарий оригинала: нормали граничных плоскостей смотрят внутрь.
			// boundary plane normals point inwards
// [EN] No boundaries yet.
// [RU] Границ пока нет.
			numBounds = 0;
// [EN] Add the boundaries of source seen from pass...
// [RU] Добавить границы source, видимые из pass...
			AddPassageBoundaries( *(source->w), *(target->w), false, passageBounds, numBounds, MAX_PASSAGE_BOUNDS );
// [EN] ...and of pass seen from source (flipped).
// [RU] ...и границы pass, видимые из source (инвертированные).
			AddPassageBoundaries( *(target->w), *(source->w), true, passageBounds, numBounds, MAX_PASSAGE_BOUNDS );

// [EN] Original comment: get all portals visible through this passage.
// [RU] Комментарий оригинала: получить все порталы, видимые сквозь проход.
			// get all portals visible through this passage
// [EN] One byte = eight portals at a time.
// [RU] Один байт = восемь порталов за раз.
			for ( byteNum = 0; byteNum < portalVisBytes; byteNum++) {

// [EN] Result byte.
// [RU] Байт результата.
				canSee = 0;
// [EN] A portal is a candidate if both ends might see it.
// [RU] Портал-кандидат, если его видят оба конца.
				mightSee = source->mightSee[byteNum] & target->mightSee[byteNum];

// [EN] Original comment: go through eight portals at a time to speed things up.
// [RU] Комментарий оригинала: обрабатывать по восемь порталов за раз для скорости.
				// go through eight portals at a time to speed things up
// [EN] For each of the eight bits.
// [RU] Для каждого из восьми битов.
				for ( bitNum = 0; bitNum < 8; bitNum++ ) {

// [EN] Bit mask.
// [RU] Битовая маска.
					bit = 1 << bitNum;

// [EN] Skip if not a candidate.
// [RU] Пропустить, если не кандидат.
					if ( !( mightSee & bit ) ) {
						continue;
					}

// [EN] The portal this bit stands for.
// [RU] Портал, которому соответствует бит.
					p = &pvsPortals[(byteNum << 3) + bitNum];
	
// [EN] Portals of the source area are not interesting.
// [RU] Порталы исходной области неинтересны.
					if ( p->areaNum == source->areaNum ) {
						continue;
					}

// [EN] Test the target portal against every passage boundary.
// [RU] Проверить целевой портал против каждой границы прохода.
					for ( front = 0, l = 0; l < numBounds; l++ ) {
// [EN] Plane side of the target bounds.
// [RU] Сторона плоскости для габаритов цели.
						sides[l] = p->bounds.PlaneSide( passageBounds[l] );
// [EN] Original comment: if completely at the back of the passage bounding plane.
// [RU] Комментарий оригинала: если полностью сзади граничной плоскости прохода.
						// if completely at the back of the passage bounding plane
						if ( sides[l] == PLANESIDE_BACK ) {
							break;
						}
// [EN] Original comment: if completely at the front.
// [RU] Комментарий оригинала: если полностью спереди.
						// if completely at the front
						if ( sides[l] == PLANESIDE_FRONT ) {
							front++;
						}
					}
// [EN] Original comment: if completely outside the passage.
// [RU] Комментарий оригинала: если полностью вне прохода.
					// if completely outside the passage
					if ( l < numBounds ) {
						continue;
					}

// [EN] Original comment: if not at the front of all bounding planes and thus not completely inside the passage.
// [RU] Комментарий оригинала: если не спереди всех границ, значит не полностью внутри прохода.
					// if not at the front of all bounding planes and thus not completely inside the passage
					if ( front != numBounds ) {
// [EN] Exact test: clip the target winding against the crossing planes.
// [RU] Точная проверка: отсечь контур цели пересекающими плоскостями.

// [EN] Copy the winding (clipping modifies it).
// [RU] Скопировать контур (отсечение его меняет).
						winding = *p->w;
// [EN] For every boundary.
// [RU] Для каждой границы.

						for ( l = 0; l < numBounds; l++ ) {
// [EN] Original comment: only clip if the winding possibly crosses this plane.
// [RU] Комментарий оригинала: отсекать, только если контур может пересекать плоскость.
							// only clip if the winding possibly crosses this plane
							if ( sides[l] != PLANESIDE_CROSS ) {
								continue;
							}
// [EN] Original comment: clip away the part at the back of the bounding plane.
// [RU] Комментарий оригинала: отсечь часть сзади граничной плоскости.
							// clip away the part at the back of the bounding plane
							winding.ClipInPlace( passageBounds[l] );
// [EN] Original comment: if completely clipped away.
// [RU] Комментарий оригинала: если контур полностью отсечён.
							// if completely clipped away
							if ( !winding.GetNumPoints() ) {
								break;
							}
						}
// [EN] Original comment: if completely outside the passage.
// [RU] Комментарий оригинала: если полностью вне прохода.
						// if completely outside the passage
						if ( l < numBounds ) {
							continue;
						}
					}

// [EN] The portal is visible through the passage: set its bit.
// [RU] Портал виден сквозь проход: выставить его бит.
					canSee |= bit;
				}

// [EN] Original comment: store results of all eight portals.
// [RU] Комментарий оригинала: сохранить результат всех восьми порталов.
				// store results of all eight portals
				passage->canSee[byteNum] = canSee;
			}

// [EN] Original comment: can always see the target portal.
// [RU] Комментарий оригинала: целевой портал виден всегда.
			// can always see the target portal
			passage->canSee[n >> 3] |= (1 << (n&7));
		}
	}
// [EN] Print the memory used, in bytes or KB.
// [RU] Напечатать использованную память в байтах или КБ.
	if ( passageMemory < 1024 ) {
		gameLocal.Printf( "%5d bytes passage memory used to build PVS\n", passageMemory );
	}
	else {
		gameLocal.Printf( "%5d KB passage memory used to build PVS\n", passageMemory>>10 );
	}
}

// [EN] DestroyPassages: frees the passages created by CreatePassages.
// [RU] DestroyPassages: освобождает проходы, созданные CreatePassages.
/*
================
idPVS::DestroyPassages
================
*/
// [EN] DestroyPassages: deletes each passage bit set and the passage array.
// [RU] DestroyPassages: удаляет карты видимости и массив проходов.
void idPVS::DestroyPassages( void ) const {
// [EN] i: portal index / j: passage index.
// [RU] i: индекс портала / j: индекс прохода.
	int i, j;
// [EN] p: current portal / area: its area.
// [RU] p: текущий портал / area: его область.
	pvsPortal_t *p;
	pvsArea_t *area;

// [EN] For each portal.
// [RU] Для каждого портала.
	for ( i = 0; i < numPortals; i++ ) {
// [EN] Its record.
// [RU] Его запись.
		p = &pvsPortals[i];
// [EN] Its area.
// [RU] Его область.
		area = &pvsAreas[p->areaNum];
// [EN] For each passage.
// [RU] Для каждого прохода.
		for ( j = 0; j < area->numPortals; j++ ) {
// [EN] Free the bit set if it exists.
// [RU] Освободить карту видимости, если она есть.
			if ( p->passages[j].canSee ) {
				delete[] p->passages[j].canSee;
			}
		}
// [EN] And the passage array itself.
// [RU] И сам массив проходов.
		delete[] p->passages;
	}
}

// [EN] CopyPortalPVSToMightSee: seeds the conservative sets with the front-portal PVS.
// [RU] CopyPortalPVSToMightSee: заполняет консервативные множества PVS передних порталов.
/*
================
idPVS::CopyPortalPVSToMightSee
================
*/
// [EN] CopyPortalPVSToMightSee: copies vis into mightSee for every portal.
// [RU] CopyPortalPVSToMightSee: копирует vis в mightSee для каждого портала.
void idPVS::CopyPortalPVSToMightSee( void ) const {
// [EN] i: portal index.
// [RU] i: индекс портала.
	int i;
// [EN] p: current portal.
// [RU] p: текущий портал.
	pvsPortal_t *p;

// [EN] For each portal.
// [RU] Для каждого портала.
	for ( i = 0; i < numPortals; i++ ) {
		p = &pvsPortals[i];
// [EN] Byte copy of the whole bit set.
// [RU] Побайтовая копия всей битовой карты.
		memcpy( p->mightSee, p->vis, portalVisBytes );
	}
}

// [EN] AreaPVSFromPortalPVS: converts the per-portal PVS into the per-area PVS used by the game.
// [RU] AreaPVSFromPortalPVS: превращает PVS порталов в PVS областей, которым пользуется игра.
/*
================
idPVS::AreaPVSFromPortalPVS
================
*/
// [EN] AreaPVSFromPortalPVS: for each area merges the PVS of its portals and marks the visible areas; returns the total number of visible area pairs.
// [RU] AreaPVSFromPortalPVS: для каждой области объединяет PVS её порталов и отмечает видимые области; возвращает общее число пар «область видит область».
// @return [EN] total number of visible area pairs / [RU] общее число видимых пар областей
int idPVS::AreaPVSFromPortalPVS( void ) const {
// [EN] i: area / j: portal or area index / k: long index / areaNum: visible area / totalVisibleAreas: counter.
// [RU] i: область / j: индекс портала или области / k: индекс long / areaNum: видимая область / totalVisibleAreas: счётчик.
	int i, j, k, areaNum, totalVisibleAreas;
// [EN] p1/p2: word pointers of two portal PVS sets.
// [RU] p1/p2: указатели на слова двух PVS порталов.
	long *p1, *p2;
// [EN] pvs: PVS of the current area / portalPVS: merged PVS of its portals.
// [RU] pvs: PVS текущей области / portalPVS: объединённый PVS её порталов.
	byte *pvs, *portalPVS;
// [EN] area: current area record.
// [RU] area: запись текущей области.
	pvsArea_t *area;

// [EN] Result counter.
// [RU] Счётчик результата.
	totalVisibleAreas = 0;

// [EN] Nothing to do without portals.
// [RU] Без порталов делать нечего.
	if ( !numPortals ) {
		return totalVisibleAreas;
	}

// [EN] Clear all area PVS.
// [RU] Очистить все PVS областей.
	memset( areaPVS, 0, numAreas * areaVisBytes );

// [EN] For every area.
// [RU] Для каждой области.
	for ( i = 0; i < numAreas; i++ ) {
		area = &pvsAreas[i];
// [EN] Its PVS row.
// [RU] Его строка PVS.
		pvs = areaPVS + i * areaVisBytes;

// [EN] Original comment: the area is visible to itself.
// [RU] Комментарий оригинала: область видит саму себя.
		// the area is visible to itself
		pvs[ i >> 3 ] |= 1 << (i & 7);

// [EN] Empty area: only itself.
// [RU] Пустая область: только сама себя.
		if ( !area->numPortals ) {
			continue;
		}

// [EN] Original comment: store the PVS of all portals in this area at the first portal.
// [RU] Комментарий оригинала: собрать PVS всех порталов области в первом портале.
		// store the PVS of all portals in this area at the first portal
// [EN] Or all portal PVS sets together.
// [RU] Объединить все PVS порталов.
		for ( j = 1; j < area->numPortals; j++ ) {
// [EN] First portal's set (destination).
// [RU] Набор первого портала (приёмник).
			p1 = reinterpret_cast<long *>(area->portals[0]->vis);
// [EN] Set of portal j (source).
// [RU] Набор портала j (источник).
			p2 = reinterpret_cast<long *>(area->portals[j]->vis);
// [EN] OR them long by long.
// [RU] Объединить их по long.
			for ( k = 0; k < portalVisLongs; k++ ) {
				*p1++ |= *p2++;
			}
		}

// [EN] Original comment: the portals of this area are always visible.
// [RU] Комментарий оригинала: порталы этой области видны всегда.
		// the portals of this area are always visible
// [EN] For each portal of the area.
// [RU] Для каждого портала области.
		for ( j = 0; j < area->numPortals; j++ ) {
// [EN] Its global number.
// [RU] Его глобальный номер.
			k = area->portals[j] - pvsPortals;
// [EN] Set its own bit.
// [RU] Выставить его собственный бит.
			area->portals[0]->vis[ k >> 3 ] |= 1 << (k & 7);
		}

// [EN] Original comment: set all areas to visible that can be seen from the portals of this area.
// [RU] Комментарий оригинала: отметить все области, видимые из порталов этой области.
		// set all areas to visible that can be seen from the portals of this area
// [EN] Merged portal PVS.
// [RU] Объединённый PVS порталов.
		portalPVS = area->portals[0]->vis;
// [EN] For each portal again.
// [RU] Снова для каждого портала.
		for ( j = 0; j < numPortals; j++ ) {
			// if this portal is visible
// [EN] If visible...
// [RU] Если виден...
			if ( portalPVS[j>>3] & (1 << (j&7)) ) {
// [EN] ...mark the area it leads to.
// [RU] ...отметить область, в которую он ведёт.
				areaNum = pvsPortals[j].areaNum;
				pvs[ areaNum >> 3 ] |= 1 << (areaNum & 7);
			}
		}

// [EN] Original comment: count the number of visible areas.
// [RU] Комментарий оригинала: подсчитать число видимых областей.
		// count the number of visible areas
		for ( j = 0; j < numAreas; j++ ) {
			if ( pvs[j>>3] & (1 << (j&7)) ) {
				totalVisibleAreas++;
			}
		}
// [EN] Total across all areas (used for the average in Init).
// [RU] Всего по всем областям (для среднего в Init).
	}
	return totalVisibleAreas;
}

/*
// [EN] Init: recomputes the whole PVS for the current map.
// [RU] Init: заново вычисляет весь PVS текущей карты.
================
idPVS::Init
================
*/
// [EN] Init: allocates the PVS arrays and runs the build pipeline (front portals, passages, area PVS).
// [RU] Init: выделяет массивы PVS и запускает конвейер построения (передние порталы, проходы, PVS областей).
void idPVS::Init( void ) {
// [EN] totalVisibleAreas: sum of visible area pairs.
// [RU] totalVisibleAreas: сумма видимых пар областей.
	int totalVisibleAreas;

// [EN] Drop any previous data.
// [RU] Сбросить предыдущие данные.
	Shutdown();

// [EN] Number of areas of the world.
// [RU] Число областей мира.
	numAreas = gameRenderWorld->NumAreas();
// [EN] No areas (empty world): nothing to do.
// [RU] Областей нет (пустой мир): делать нечего.
	if ( numAreas <= 0 ) {
		return;
	}

// [EN] Working arrays for the connected-area search: one flag per area and a BFS queue.
// [RU] Рабочие массивы для поиска связанных областей: по флагу на область и очередь обхода.
	connectedAreas = new bool[numAreas];
	areaQueue = new int[numAreas];

// [EN] Bytes/longs per area PVS row, rounded up to 32 bits.
// [RU] Байт/long в строке PVS области, с округлением до 32 бит.
	areaVisBytes = ( ((numAreas+31)&~31) >> 3);
	areaVisLongs = areaVisBytes/sizeof(long);

// [EN] The area PVS matrix.
// [RU] Матрица PVS областей.
	areaPVS = new byte[numAreas * areaVisBytes];
// [EN] Start as "everything visible" and let the passages narrow it down.
// [RU] Начать с «видно всё» и сузить проходами.
	memset( areaPVS, 0xFF, numAreas * areaVisBytes );

// [EN] Number of portals in the world.
// [RU] Число порталов мира.
	numPortals = GetPortalCount();

// [EN] Same rounding for the portal bit sets.
// [RU] То же округление для битовых карт порталов.
	portalVisBytes = ( ((numPortals+31)&~31) >> 3);
	portalVisLongs = portalVisBytes/sizeof(long);

// [EN] The current-PVS pool, one bit set per handle.
// [RU] Пул текущих PVS, по одной битовой карте на дескриптор.
	for ( int i = 0; i < MAX_CURRENT_PVS; i++ ) {
		currentPVS[i].handle.i = -1;
		currentPVS[i].handle.h = 0;
		currentPVS[i].pvs = new byte[areaVisBytes];
		memset( currentPVS[i].pvs, 0, areaVisBytes );
	}

// [EN] Time the whole PVS build.
// [RU] Замерить время построения PVS.
	idTimer timer;
	timer.Start();

// [EN] 1) Build portal/area records.
// [RU] 1) Построить записи порталов и областей.
	CreatePVSData();

// [EN] 2) Conservative front-portal visibility.
// [RU] 2) Консервативная видимость передних порталов.
	FrontPortalPVS();

// [EN] 3) Seed mightSee with it.
// [RU] 3) Заполнить mightSee им.
	CopyPortalPVSToMightSee();

// [EN] 4) Exact PVS through passages.
// [RU] 4) Точный PVS через проходы.
	PassagePVS();

// [EN] 5) Collapse portal PVS into area PVS.
// [RU] 5) Свернуть PVS порталов в PVS областей.
	totalVisibleAreas = AreaPVSFromPortalPVS();

// [EN] 6) Free temporary data.
// [RU] 6) Освободить временные данные.
	DestroyPVSData();

// [EN] Stop the timer.
// [RU] Остановить таймер.
	timer.Stop();

// [EN] Report time and statistics.
// [RU] Вывести время и статистику.
	gameLocal.Printf( "%5.0f msec to calculate PVS\n", timer.Milliseconds() );
	gameLocal.Printf( "%5d areas\n", numAreas );
	gameLocal.Printf( "%5d portals\n", numPortals );
// [EN] Average number of visible areas per area (integer division).
// [RU] Среднее число видимых областей на область (целочисленное деление).
	gameLocal.Printf( "%5d areas visible on average\n", totalVisibleAreas / numAreas );
	if ( numAreas * areaVisBytes < 1024 ) {
		gameLocal.Printf( "%5d bytes PVS data\n", numAreas * areaVisBytes );
	}
	else {
		gameLocal.Printf( "%5d KB PVS data\n", (numAreas * areaVisBytes) >> 10 );
	}
}

// [EN] Shutdown: frees everything allocated by Init.
// [RU] Shutdown: освобождает всё, что выделил Init.
/*
================
idPVS::Shutdown
================
*/
// [EN] Shutdown: deletes the working arrays and the current-PVS pool.
// [RU] Shutdown: удаляет рабочие массивы и пул текущих PVS.
void idPVS::Shutdown( void ) {
// [EN] NOTE: these use scalar delete on arrays allocated with new[] (an original bug); it is kept as is.
// [RU] ВНИМАНИЕ: здесь скалярный delete для массивов, выделенных new[] (ошибка оригинала); оставлено как есть.
	if ( connectedAreas ) {
		delete connectedAreas;
		connectedAreas = NULL;
	}
	if ( areaQueue ) {
		delete areaQueue;
		areaQueue = NULL;
	}
	if ( areaPVS ) {
		delete areaPVS;
		areaPVS = NULL;
	}
	if ( currentPVS ) {
		for ( int i = 0; i < MAX_CURRENT_PVS; i++ ) {
			delete currentPVS[i].pvs;
			currentPVS[i].pvs = NULL;
		}
	}
}

// [EN] GetConnectedAreas: breadth-first search of areas reachable from srcArea through view-transparent portals.
// [RU] GetConnectedAreas: обход в ширину областей, достижимых из srcArea через порталы, прозрачные для обзора.
/*
================
idPVS::GetConnectedAreas

  assumes the 'areas' array is initialized to false
================
*/
// [EN] GetConnectedAreas: fills areas[] with all areas reachable without a view-blocking portal.
// [RU] GetConnectedAreas: заполняет areas[] всеми областями, достижимыми без блокирующих обзор порталов.
// @param srcArea [EN] start area / [RU] начальная область
// @param areas [EN] bool array of size numAreas, assumed initialized to false / [RU] массив bool размера numAreas, заранее обнулённый
void idPVS::GetConnectedAreas( int srcArea, bool *areas ) const {
// [EN] curArea: area being expanded / nextArea: neighbour.
// [RU] curArea: раскрываемая область / nextArea: сосед.
	int curArea, nextArea;
// [EN] queueStart/queueEnd: BFS queue limits.
// [RU] queueStart/queueEnd: границы очереди обхода.
	int queueStart, queueEnd;
// [EN] i: portal index / n: portals in the area.
// [RU] i: индекс портала / n: порталов в области.
	int i, n;
// [EN] portal: portal being examined.
// [RU] portal: проверяемый портал.
	exitPortal_t portal;

// [EN] The source is connected to itself.
// [RU] Источник связан сам с собой.
	queueStart = -1;
	queueEnd = 0;
	areas[srcArea] = true;

// [EN] BFS: pop the next area, expand all its portals.
// [RU] BFS: взять следующую область, раскрыть все её порталы.
	for ( curArea = srcArea; queueStart < queueEnd; curArea = areaQueue[++queueStart] ) {

// [EN] Its portals.
// [RU] Её порталы.
		n = gameRenderWorld->NumPortalsInArea( curArea );

		for ( i = 0; i < n; i++ ) {
// [EN] Inspect one.
// [RU] Проверить один.
			portal = gameRenderWorld->GetPortal( curArea, i );

// [EN] A portal blocked for view stops the search.
// [RU] Портал, блокирующий обзор, останавливает поиск.
			if ( portal.blockingBits & PS_BLOCK_VIEW ) {
				continue;
			}

// [EN] Original comment: area[1] is always the area the portal leads to.
// [RU] Комментарий оригинала: area[1] всегда та область, в которую ведёт портал.
			// area[1] is always the area the portal leads to
			nextArea = portal.areas[1];

// [EN] Original comment: if already visited this area.
// [RU] Комментарий оригинала: если область уже посещена.
			// if already visited this area
			if ( areas[nextArea] ) {
				continue;
			}

// [EN] Original comment: add area to queue.
// [RU] Комментарий оригинала: добавить область в очередь.
			// add area to queue
			areaQueue[queueEnd++] = nextArea;
			areas[nextArea] = true;
		}
	}
}

// [EN] GetPVSArea: area containing a point.
// [RU] GetPVSArea: область, содержащая точку.
/*
================
idPVS::GetPVSArea
================
*/
// [EN] GetPVSArea: asks the render world (-1 if the point is outside).
// [RU] GetPVSArea: спрашивает мир рендера (-1, если точка вне).
// @param point [EN] position / [RU] позиция
// @return [EN] area number or -1 / [RU] номер области или -1
int idPVS::GetPVSArea( const idVec3 &point ) const {
	return gameRenderWorld->PointInArea( point );
}

// [EN] GetPVSAreas: areas containing a bounding box.
// [RU] GetPVSAreas: области, которых касается рамка.
/*
================
idPVS::GetPVSAreas
================
*/
// [EN] GetPVSAreas: fills areas[] with at most maxAreas area numbers.
// [RU] GetPVSAreas: заполняет areas[] не более чем maxAreas номерами областей.
// @param bounds [EN] box / [RU] рамка
// @param areas [EN] output array / [RU] выходной массив
// @param maxAreas [EN] capacity / [RU] ёмкость
// @return [EN] number of areas written / [RU] число записанных областей
int idPVS::GetPVSAreas( const idBounds &bounds, int *areas, int maxAreas ) const {
	return gameRenderWorld->BoundsInAreas( bounds, areas, maxAreas );
}

// [EN] SetupCurrentPVS: computes and caches the PVS from a source.
// [RU] SetupCurrentPVS: вычисляет и кэширует PVS от источника.
/*
================
idPVS::SetupCurrentPVS
================
*/
// [EN] SetupCurrentPVS (point): area of the point, then the common version.
// [RU] SetupCurrentPVS (точка): область точки, затем общая версия.
// @param source [EN] view point / [RU] точка обзора
// @param type [EN] PVS type / [RU] тип PVS
// @return [EN] handle to the cached PVS / [RU] дескриптор закэшированного PVS
pvsHandle_t idPVS::SetupCurrentPVS( const idVec3 &source, const pvsType_t type ) const {
// [EN] sourceArea: area containing the point (-1 if none).
// [RU] sourceArea: область точки (-1, если нет).
	int sourceArea;

// [EN] Delegate to the area version.
// [RU] Передать в версию для области.
	sourceArea = gameRenderWorld->PointInArea( source );

	return SetupCurrentPVS( sourceArea, type );
}

// [EN] SetupCurrentPVS (bounds): PVS from all areas a box touches.
// [RU] SetupCurrentPVS (рамка): PVS от всех областей, которых касается рамка.
/*
================
idPVS::SetupCurrentPVS
================
*/
// [EN] SetupCurrentPVS (bounds): collects the areas and delegates.
// [RU] SetupCurrentPVS (рамка): собирает области и делегирует.
// @param source [EN] box / [RU] рамка
// @param type [EN] PVS type / [RU] тип PVS
// @return [EN] handle to the cached PVS / [RU] дескриптор закэшированного PVS
pvsHandle_t idPVS::SetupCurrentPVS( const idBounds &source, const pvsType_t type ) const {
// [EN] numSourceAreas: areas found / sourceAreas: their numbers (at most MAX_BOUNDS_AREAS).
// [RU] numSourceAreas: найдено областей / sourceAreas: их номера (не более MAX_BOUNDS_AREAS).
	int numSourceAreas, sourceAreas[MAX_BOUNDS_AREAS];

// [EN] Query the render world.
// [RU] Запросить мир рендера.
	numSourceAreas = gameRenderWorld->BoundsInAreas( source, sourceAreas, MAX_BOUNDS_AREAS );

	return SetupCurrentPVS( sourceAreas, numSourceAreas, type );
}

// [EN] SetupCurrentPVS (one area): the main implementation for a single area.
// [RU] SetupCurrentPVS (одна область): основная реализация для одной области.
/*
================
idPVS::SetupCurrentPVS
================
*/
// [EN] SetupCurrentPVS (area): allocates a handle and fills it with the area PVS, optionally filtered by connectivity.
// [RU] SetupCurrentPVS (область): выделяет дескриптор и заполняет его PVS области, при необходимости фильтруя по связности.
// @param sourceArea [EN] source area / [RU] исходная область
// @param type [EN] PVS type / [RU] тип PVS
// @return [EN] handle (must be freed with FreeCurrentPVS) / [RU] дескриптор (освобождается FreeCurrentPVS)
pvsHandle_t idPVS::SetupCurrentPVS( const int sourceArea, const pvsType_t type ) const {
// [EN] i: area index.
// [RU] i: индекс области.
	int i;
// [EN] handle: slot returned to the caller.
// [RU] handle: слот, возвращаемый вызывающему.
	pvsHandle_t handle;

// [EN] Allocate a slot keyed by the area number (reused if the same PVS is requested again).
// [RU] Выделить слот с ключом по номеру области (переиспользуется при повторном запросе).
	handle = AllocCurrentPVS( *reinterpret_cast<const unsigned int *>(&sourceArea) );

// [EN] Invalid area: return an empty PVS.
// [RU] Неверная область: вернуть пустой PVS.
	if ( sourceArea < 0 || sourceArea >= numAreas ) {
		memset( currentPVS[handle.i].pvs, 0, areaVisBytes );
		return handle;
	}

// [EN] Normal PVS: copy the area's row. For PVS_CONNECTED_AREAS start with "all visible" and filter below.
// [RU] Обычный PVS: скопировать строку области. Для PVS_CONNECTED_AREAS начать с «видно всё» и отфильтровать ниже.
	if ( type != PVS_CONNECTED_AREAS ) {
		memcpy( currentPVS[handle.i].pvs, areaPVS + sourceArea * areaVisBytes, areaVisBytes );
	} else {
		memset( currentPVS[handle.i].pvs, -1, areaVisBytes );
	}

// [EN] PVS_ALL_PORTALS_OPEN: no connectivity filtering.
// [RU] PVS_ALL_PORTALS_OPEN: без фильтрации по связности.
	if ( type == PVS_ALL_PORTALS_OPEN ) {
		return handle;
	}

// [EN] Otherwise compute the connected areas from the source.
// [RU] Иначе вычислить связанные области от источника.
	memset( connectedAreas, 0, numAreas * sizeof( *connectedAreas ) );

	GetConnectedAreas( sourceArea, connectedAreas );

// [EN] Remove every area that is not connected.
// [RU] Убрать все несвязанные области.
	for ( i = 0; i < numAreas; i++ ) {
		if ( !connectedAreas[i] ) {
			currentPVS[handle.i].pvs[i>>3] &= ~(1 << (i&7));
		}
	}

	return handle;
}

// [EN] SetupCurrentPVS (multiple areas): merges the PVS of several source areas.
// [RU] SetupCurrentPVS (несколько областей): объединяет PVS нескольких исходных областей.
/*
================
idPVS::SetupCurrentPVS
================
*/
// [EN] SetupCurrentPVS (areas): merges all source area rows and filters by connectivity.
// [RU] SetupCurrentPVS (areas): объединяет строки всех исходных областей и фильтрует по связности.
// @param sourceAreas [EN] array of area numbers / [RU] массив номеров областей
// @param numSourceAreas [EN] number of areas / [RU] число областей
// @param type [EN] PVS type / [RU] тип PVS
// @return [EN] handle (must be freed) / [RU] дескриптор (нужно освободить)
pvsHandle_t idPVS::SetupCurrentPVS( const int *sourceAreas, const int numSourceAreas, const pvsType_t type ) const {
// [EN] i/j: loops.
// [RU] i/j: циклы.
	int i, j;
// [EN] h: hash of all source areas, used as the handle key.
// [RU] h: хеш всех исходных областей, ключ дескриптора.
	unsigned int h;
// [EN] vis/pvs: word pointers used to OR rows together.
// [RU] vis/pvs: указатели на слова для объединения строк.
	long *vis, *pvs;
// [EN] handle: returned slot.
// [RU] handle: возвращаемый слот.
	pvsHandle_t handle;

// [EN] XOR-combine the area numbers into a key.
// [RU] Объединить номера областей в ключ через XOR.
	h = 0;
	for ( i = 0; i < numSourceAreas; i++ ) {
		h ^= *reinterpret_cast<const unsigned int *>(&sourceAreas[i]);
	}
// [EN] Allocate the slot.
// [RU] Выделить слот.
	handle = AllocCurrentPVS( h );

// [EN] Empty or invalid source: empty PVS.
// [RU] Пустой или неверный источник: пустой PVS.
	if ( !numSourceAreas || sourceAreas[0] < 0 || sourceAreas[0] >= numAreas) {
		memset( currentPVS[handle.i].pvs, 0, areaVisBytes );
		return handle;
	}

// [EN] Copy the first row, then OR the others into it (only for non-connected types).
// [RU] Скопировать первую строку, затем объединить в неё остальные (только для несвязанных типов).
	if ( type != PVS_CONNECTED_AREAS ) {
		// merge PVS of all areas the source is in
// [EN] First area's row.
// [RU] Строка первой области.
		memcpy( currentPVS[handle.i].pvs, areaPVS + sourceAreas[0] * areaVisBytes, areaVisBytes );
// [EN] For the remaining areas.
// [RU] Для остальных областей.
		for ( i = 1; i < numSourceAreas; i++ ) {

// [EN] Sanity check: numbers from BoundsInAreas are valid, but be defensive.
// [RU] Проверка: номера из BoundsInAreas корректны, но подстраховаться.
			assert( sourceAreas[i] >= 0 && sourceAreas[i] < numAreas );

// [EN] Row pointers.
// [RU] Указатели на строки.
			vis = reinterpret_cast<long*>(areaPVS + sourceAreas[i] * areaVisBytes);
			pvs = reinterpret_cast<long*>(currentPVS[handle.i].pvs);
// [EN] Long-by-long OR.
// [RU] Объединение по long.
			for ( j = 0; j < areaVisLongs; j++ ) {
				*pvs++ |= *vis++;
			}
		}
// [EN] Connected-areas mode starts from "all visible" and filters below.
// [RU] Режим связанных областей начинается с «видно всё» и фильтруется ниже.
	} else {
		memset( currentPVS[handle.i].pvs, -1, areaVisBytes );
	}

// [EN] All-portals-open: done.
// [RU] Все порталы открыты: готово.
	if ( type == PVS_ALL_PORTALS_OPEN ) {
		return handle;
	}

// [EN] Compute connected areas from all sources.
// [RU] Вычислить связанные области от всех источников.
	memset( connectedAreas, 0, numAreas * sizeof( *connectedAreas ) );

// [EN] Original comment: get all areas connected to any of the source areas.
// [RU] Комментарий оригинала: получить все области, связанные хотя бы с одной исходной.
	// get all areas connected to any of the source areas
	for ( i = 0; i < numSourceAreas; i++ ) {
// [EN] Only start a search from areas not yet marked (a small optimization).
// [RU] Запускать поиск только из ещё не отмеченных областей (небольшая оптимизация).
		if ( !connectedAreas[sourceAreas[i]] ) {
			GetConnectedAreas( sourceAreas[i], connectedAreas );
		}
	}

// [EN] Original comment: remove unconnected areas from the PVS.
// [RU] Комментарий оригинала: убрать несвязанные области из PVS.
	// remove unconnected areas from the PVS
	for ( i = 0; i < numAreas; i++ ) {
		if ( !connectedAreas[i] ) {
			currentPVS[handle.i].pvs[i>>3] &= ~(1 << (i&7));
		}
	}

	return handle;
}

// [EN] MergeCurrentPVS: unions two cached PVS handles into a new one.
// [RU] MergeCurrentPVS: объединяет два закэшированных PVS в новый.
/*
================
idPVS::MergeCurrentPVS
================
*/
// [EN] MergeCurrentPVS: validates both handles, allocates a third and ORs the bit sets.
// [RU] MergeCurrentPVS: проверяет оба дескриптора, выделяет третий и объединяет битовые карты.
// @param pvs1 [EN] first handle / [RU] первый дескриптор
// @param pvs2 [EN] second handle / [RU] второй дескриптор
// @return [EN] new handle / [RU] новый дескриптор
pvsHandle_t idPVS::MergeCurrentPVS( pvsHandle_t pvs1, pvsHandle_t pvs2 ) const {
// [EN] i: word index.
// [RU] i: индекс слова.
	int i;
// [EN] pvs1Ptr/pvs2Ptr/ptr: word pointers of the three sets.
// [RU] pvs1Ptr/pvs2Ptr/ptr: указатели на слова трёх наборов.
	long *pvs1Ptr, *pvs2Ptr, *ptr;
// [EN] handle: result.
// [RU] handle: результат.
	pvsHandle_t handle;

// [EN] Both handles must be live and match their generation counter h.
// [RU] Оба дескриптора должны быть живы и совпадать со своим счётчиком поколения h.
	if ( pvs1.i < 0 || pvs1.i >= MAX_CURRENT_PVS || pvs1.h != currentPVS[pvs1.i].handle.h ||
		pvs2.i < 0 || pvs2.i >= MAX_CURRENT_PVS || pvs2.h != currentPVS[pvs2.i].handle.h ) {
// [EN] Invalid use of a stale handle: fatal.
// [RU] Использование устаревшего дескриптора: фатально.
		gameLocal.Error( "idPVS::MergeCurrentPVS: invalid handle" );
	}

// [EN] Key of the merged set.
// [RU] Ключ объединённого набора.
	handle = AllocCurrentPVS( pvs1.h ^ pvs2.h );

	ptr = reinterpret_cast<long*>(currentPVS[handle.i].pvs);
	pvs1Ptr = reinterpret_cast<long*>(currentPVS[pvs1.i].pvs);
	pvs2Ptr = reinterpret_cast<long*>(currentPVS[pvs2.i].pvs);

// [EN] Long-by-long OR.
// [RU] Объединение по long.
	for ( i = 0; i < areaVisLongs; i++ ) {
		*ptr++ = *pvs1Ptr++ | *pvs2Ptr++;
	}

	return handle;
}

// [EN] AllocCurrentPVS: takes a free slot from the pool.
// [RU] AllocCurrentPVS: берёт свободный слот из пула.
/*
================
idPVS::AllocCurrentPVS
================
*/
// [EN] AllocCurrentPVS: returns a free handle keyed by h, or aborts if none is left.
// [RU] AllocCurrentPVS: возвращает свободный дескриптор с ключом h или падает, если места нет.
// @param h [EN] key of the requested PVS / [RU] ключ запрашиваемого PVS
// @return [EN] free handle / [RU] свободный дескриптор
pvsHandle_t idPVS::AllocCurrentPVS( unsigned int h ) const {
// [EN] i: slot index.
// [RU] i: индекс слота.
	int i;
// [EN] handle: result.
// [RU] handle: результат.
	pvsHandle_t handle;

// [EN] Linear search for a free slot (i == -1).
// [RU] Линейный поиск свободного слота (i == -1).
	for ( i = 0; i < MAX_CURRENT_PVS; i++ ) {
		if ( currentPVS[i].handle.i == -1 ) {
			currentPVS[i].handle.i = i;
			currentPVS[i].handle.h = h;
			return currentPVS[i].handle;
		}
	}

// [EN] All MAX_CURRENT_PVS slots are in use: this is a programming error.
// [RU] Все MAX_CURRENT_PVS слотов заняты: это ошибка в коде.
	gameLocal.Error( "idPVS::AllocCurrentPVS: no free PVS left" );

	handle.i = -1;
	handle.h = 0;
	return handle;
}

// [EN] FreeCurrentPVS: returns a handle to the pool.
// [RU] FreeCurrentPVS: возвращает дескриптор в пул.
/*
================
idPVS::FreeCurrentPVS
================
*/
// [EN] FreeCurrentPVS: validates and marks the slot free.
// [RU] FreeCurrentPVS: проверяет и помечает слот свободным.
// @param handle [EN] handle to release / [RU] освобождаемый дескриптор
void idPVS::FreeCurrentPVS( pvsHandle_t handle ) const {
// [EN] Stale or foreign handle: fatal.
// [RU] Устаревший или чужой дескриптор: фатально.
	if ( handle.i < 0 || handle.i >= MAX_CURRENT_PVS || handle.h != currentPVS[handle.i].handle.h ) {
		gameLocal.Error( "idPVS::FreeCurrentPVS: invalid handle" );
	}
// [EN] i = -1 marks the slot free; h stays for generation checking.
// [RU] i = -1 помечает слот свободным; h остаётся для проверки поколения.
	currentPVS[handle.i].handle.i = -1;
}

// [EN] InCurrentPVS (point): is a point visible from the PVS?
// [RU] InCurrentPVS (точка): видна ли точка из PVS?
/*
================
idPVS::InCurrentPVS
================
*/
// [EN] InCurrentPVS (point): looks up the point's area and tests its bit.
// [RU] InCurrentPVS (точка): находит область точки и проверяет её бит.
// @param handle [EN] PVS handle / [RU] дескриптор PVS
// @param target [EN] point to test / [RU] проверяемая точка
// @return [EN] true if visible / [RU] true, если видна
bool idPVS::InCurrentPVS( const pvsHandle_t handle, const idVec3 &target ) const {
// [EN] targetArea: area of the point.
// [RU] targetArea: область точки.
	int targetArea;

// [EN] Validate the handle first.
// [RU] Сначала проверить дескриптор.
	if ( handle.i < 0 || handle.i >= MAX_CURRENT_PVS ||
		handle.h != currentPVS[handle.i].handle.h ) {
		gameLocal.Error( "idPVS::InCurrentPVS: invalid handle" );
	}

// [EN] Points outside any area are never visible.
// [RU] Точки вне областей не видны никогда.
	targetArea = gameRenderWorld->PointInArea( target );

// [EN] Outside the world.
// [RU] Вне мира.
	if ( targetArea == -1 ) {
		return false;
	}

// [EN] Bit test in the PVS row.
// [RU] Проверка бита в строке PVS.
	return ( ( currentPVS[handle.i].pvs[targetArea>>3] & (1 << (targetArea&7)) ) != 0 );
}

// [EN] InCurrentPVS (bounds): is a box visible?
// [RU] InCurrentPVS (рамка): видна ли рамка?
/*
================
idPVS::InCurrentPVS
================
*/
// [EN] InCurrentPVS (bounds): true if any area the box touches is visible.
// [RU] InCurrentPVS (рамка): true, если видна хоть одна область, которой касается рамка.
// @param handle [EN] PVS handle / [RU] дескриптор PVS
// @param target [EN] box to test / [RU] проверяемая рамка
// @return [EN] true if visible / [RU] true, если видна
bool idPVS::InCurrentPVS( const pvsHandle_t handle, const idBounds &target ) const {
// [EN] i: area index / numTargetAreas: areas touched / targetAreas: their numbers.
// [RU] i: индекс области / numTargetAreas: затронуто областей / targetAreas: их номера.
	int i, numTargetAreas, targetAreas[MAX_BOUNDS_AREAS];

// [EN] Handle validation (same as above).
// [RU] Проверка дескриптора (как выше).
	if ( handle.i < 0 || handle.i >= MAX_CURRENT_PVS ||
		handle.h != currentPVS[handle.i].handle.h ) {
		gameLocal.Error( "idPVS::InCurrentPVS: invalid handle" );
	}

// [EN] Which areas does the box touch?
// [RU] Каких областей касается рамка?
	numTargetAreas = gameRenderWorld->BoundsInAreas( target, targetAreas, MAX_BOUNDS_AREAS );

// [EN] Visible if one of them is in the PVS.
// [RU] Видна, если одна из них есть в PVS.
	for ( i = 0; i < numTargetAreas; i++ ) {
		if ( currentPVS[handle.i].pvs[targetAreas[i]>>3] & (1 << (targetAreas[i]&7)) ) {
			return true;
		}
	}
	return false;
}

// [EN] InCurrentPVS (area number): is one area visible?
// [RU] InCurrentPVS (номер области): видна ли одна область?
/*
================
idPVS::InCurrentPVS
================
*/
// [EN] InCurrentPVS (area): range-check the area and test its bit.
// [RU] InCurrentPVS (область): проверить диапазон и бит области.
// @param handle [EN] PVS handle / [RU] дескриптор PVS
// @param targetArea [EN] area number / [RU] номер области
// @return [EN] true if visible / [RU] true, если видна
bool idPVS::InCurrentPVS( const pvsHandle_t handle, const int targetArea ) const {

// [EN] Handle validation.
// [RU] Проверка дескриптора.
	if ( handle.i < 0 || handle.i >= MAX_CURRENT_PVS ||
		handle.h != currentPVS[handle.i].handle.h ) {
		gameLocal.Error( "idPVS::InCurrentPVS: invalid handle" );
	}

// [EN] Invalid area: not visible.
// [RU] Неверная область: не видна.
	if ( targetArea < 0 || targetArea >= numAreas ) {
		return false;
	}

// [EN] Bit test.
// [RU] Проверка бита.
	return ( ( currentPVS[handle.i].pvs[targetArea>>3] & (1 << (targetArea&7)) ) != 0 );
}

// [EN] InCurrentPVS (area list): is any of several areas visible?
// [RU] InCurrentPVS (список областей): видна ли хоть одна из нескольких областей?
/*
================
idPVS::InCurrentPVS
================
*/
// [EN] InCurrentPVS (areas): true if any valid area of the list is visible.
// [RU] InCurrentPVS (области): true, если видна хоть одна корректная область из списка.
// @param handle [EN] PVS handle / [RU] дескриптор PVS
// @param targetAreas [EN] area numbers / [RU] номера областей
// @param numTargetAreas [EN] how many / [RU] сколько их
// @return [EN] true if visible / [RU] true, если видна
bool idPVS::InCurrentPVS( const pvsHandle_t handle, const int *targetAreas, int numTargetAreas ) const {
// [EN] i: list index.
// [RU] i: индекс списка.
	int i;

// [EN] Handle validation.
// [RU] Проверка дескриптора.
	if ( handle.i < 0 || handle.i >= MAX_CURRENT_PVS ||
		handle.h != currentPVS[handle.i].handle.h ) {
		gameLocal.Error( "idPVS::InCurrentPVS: invalid handle" );
	}

// [EN] Skip invalid numbers, stop at the first visible one.
// [RU] Пропускать неверные номера, остановиться на первом видимом.
	for ( i = 0; i < numTargetAreas; i++ ) {
		if ( targetAreas[i] < 0 || targetAreas[i] >= numAreas ) {
			continue;
		}
		if ( currentPVS[handle.i].pvs[targetAreas[i]>>3] & (1 << (targetAreas[i]&7)) ) {
			return true;
		}
	}
	return false;
}

// [EN] DrawPVS (point): debug drawing of the PVS.
// [RU] DrawPVS (точка): отладочная отрисовка PVS.
/*
================
idPVS::DrawPVS
================
*/
// [EN] DrawPVS (point): draws the outline of every visible portal, red for the source area.
// [RU] DrawPVS (точка): рисует контуры всех видимых порталов, красным для исходной области.
// @param source [EN] viewpoint / [RU] точка обзора
// @param type [EN] PVS type / [RU] тип PVS
void idPVS::DrawPVS( const idVec3 &source, const pvsType_t type ) const {
// [EN] i/j: loops / k: point index / numPoints: points of the portal / n: portals in area / sourceArea: area of the viewpoint.
// [RU] i/j: циклы / k: индекс точки / numPoints: точек портала / n: порталов в области / sourceArea: область точки обзора.
	int i, j, k, numPoints, n, sourceArea;
// [EN] portal: portal being drawn.
// [RU] portal: рисуемый портал.
	exitPortal_t portal;
// [EN] plane: its plane.
// [RU] plane: его плоскость.
	idPlane plane;
// [EN] offset: small push along the normal so lines are not hidden inside the wall.
// [RU] offset: небольшой сдвиг по нормали, чтобы линии не прятались в стене.
	idVec3 offset;
// [EN] color: red for the source area, cyan for the others.
// [RU] color: красный для исходной области, голубой для остальных.
	idVec4 *color;
// [EN] handle: the PVS being drawn.
// [RU] handle: рисуемый PVS.
	pvsHandle_t handle;

// [EN] Area of the viewpoint.
// [RU] Область точки обзора.
	sourceArea = gameRenderWorld->PointInArea( source );

// [EN] Outside the world: nothing to draw.
// [RU] Вне мира: рисовать нечего.
	if ( sourceArea == -1 ) {
		return;
	}

// [EN] Compute the PVS for this viewpoint.
// [RU] Вычислить PVS для этой точки обзора.
	handle = SetupCurrentPVS( source, type );

// [EN] For every area.
// [RU] Для каждой области.
	for ( j = 0; j < numAreas; j++ ) {

// [EN] Skip if not visible.
// [RU] Пропустить, если не видна.
		if ( !( currentPVS[handle.i].pvs[j>>3] & (1 << (j&7)) ) ) {
			continue;
		}

// [EN] Source area drawn red.
// [RU] Исходная область рисуется красным.
		if ( j == sourceArea ) {
			color = &colorRed;
		}
// [EN] Others cyan.
// [RU] Остальные голубым.
		else {
			color = &colorCyan;
		}

// [EN] Number of portals in the area.
// [RU] Число порталов в области.
		n = gameRenderWorld->NumPortalsInArea( j );

// [EN] Original comment: draw all the portals of the area.
// [RU] Комментарий оригинала: нарисовать все порталы области.
		// draw all the portals of the area
// [EN] For each portal.
// [RU] Для каждого портала.
		for ( i = 0; i < n; i++ ) {
// [EN] Fetch it.
// [RU] Получить его.
			portal = gameRenderWorld->GetPortal( j, i );

// [EN] Number of points of its winding.
// [RU] Число точек его контура.
			numPoints = portal.w->GetNumPoints();

// [EN] Its plane and the offset along the normal.
// [RU] Его плоскость и сдвиг по нормали.
			portal.w->GetPlane( plane );
// [EN] Push the lines 4 units out of the plane.
// [RU] Сдвинуть линии на 4 юнита от плоскости.
			offset = plane.Normal() * 4.0f;
// [EN] Draw every edge as a debug line (closing the loop with %).
// [RU] Нарисовать каждое ребро отладочной линией (замыкая цикл через %).
			for ( k = 0; k < numPoints; k++ ) {
				gameRenderWorld->DebugLine( *color, (*portal.w)[k].ToVec3() + offset, (*portal.w)[(k+1)%numPoints].ToVec3() + offset );
			}
		}
	}

// [EN] Give the handle back.
// [RU] Вернуть дескриптор.
	FreeCurrentPVS( handle );
}

// [EN] DrawPVS (bounds): debug drawing for a box source.
// [RU] DrawPVS (рамка): отладочная отрисовка для источника-рамки.
/*
================
idPVS::DrawPVS
================
*/
// [EN] DrawPVS (bounds): same drawing, but the source is a box and may touch several areas.
// [RU] DrawPVS (bounds): та же отрисовка, но источник — рамка, касающаяся нескольких областей.
// @param source [EN] box / [RU] рамка
// @param type [EN] PVS type / [RU] тип PVS
void idPVS::DrawPVS( const idBounds &source, const pvsType_t type ) const {
// [EN] i/j/k: loops / numPoints: points of a portal / n: portals in an area / num: source areas / areas: their numbers.
// [RU] i/j/k: циклы / numPoints: точек портала / n: порталов в области / num: исходных областей / areas: их номера.
	int i, j, k, numPoints, n, num, areas[MAX_BOUNDS_AREAS];
// [EN] portal: portal being drawn.
// [RU] portal: рисуемый портал.
	exitPortal_t portal;
// [EN] plane: its plane.
// [RU] plane: его плоскость.
	idPlane plane;
// [EN] offset: normal offset for the lines.
// [RU] offset: сдвиг линий по нормали.
	idVec3 offset;
// [EN] color: red for source areas, cyan otherwise.
// [RU] color: красный для исходных областей, иначе голубой.
	idVec4 *color;
// [EN] handle: PVS being drawn.
// [RU] handle: рисуемый PVS.
	pvsHandle_t handle;

// [EN] Areas touched by the box.
// [RU] Области, которых касается рамка.
	num = gameRenderWorld->BoundsInAreas( source, areas, MAX_BOUNDS_AREAS );

// [EN] None: nothing to draw.
// [RU] Ни одной: рисовать нечего.
	if ( !num ) {
		return;
	}

// [EN] PVS for these areas.
// [RU] PVS для этих областей.
	handle = SetupCurrentPVS( source, type );

// [EN] For every area.
// [RU] Для каждой области.
	for ( j = 0; j < numAreas; j++ ) {

// [EN] Skip invisible ones.
// [RU] Пропустить невидимые.
		if ( !( currentPVS[handle.i].pvs[j>>3] & (1 << (j&7)) ) ) {
			continue;
		}

// [EN] Check whether this area is one of the source areas.
// [RU] Проверить, входит ли область в исходные.
		for ( i = 0; i < num; i++ ) {
			if ( j == areas[i] ) {
				break;
			}
		}
// [EN] Source areas red...
// [RU] Исходные области красным...
		if ( i < num ) {
			color = &colorRed;
		}
// [EN] ...others cyan.
// [RU] ...остальные голубым.
		else {
			color = &colorCyan;
		}

// [EN] Portals of the area.
// [RU] Порталы области.
		n = gameRenderWorld->NumPortalsInArea( j );

// [EN] Original comment: draw all the portals of the area.
// [RU] Комментарий оригинала: нарисовать все порталы области.
		// draw all the portals of the area
// [EN] Same drawing loop as in the point version.
// [RU] Тот же цикл отрисовки, что и в версии для точки.
		for ( i = 0; i < n; i++ ) {
			portal = gameRenderWorld->GetPortal( j, i );

			numPoints = portal.w->GetNumPoints();

			portal.w->GetPlane( plane );
			offset = plane.Normal() * 4.0f;
			for ( k = 0; k < numPoints; k++ ) {
				gameRenderWorld->DebugLine( *color, (*portal.w)[k].ToVec3() + offset, (*portal.w)[(k+1)%numPoints].ToVec3() + offset );
			}
		}
	}

// [EN] Release the handle.
// [RU] Освободить дескриптор.
	FreeCurrentPVS( handle );
}

// [EN] DrawCurrentPVS: draws an already computed PVS.
// [RU] DrawCurrentPVS: рисует уже вычисленный PVS.
/*
================
idPVS::DrawPVS
================
*/
// [EN] DrawCurrentPVS: same drawing as DrawPVS, but takes an existing handle instead of computing one.
// [RU] DrawCurrentPVS: та же отрисовка, что DrawPVS, но принимает готовый дескриптор вместо вычисления.
// @param handle [EN] PVS to draw / [RU] рисуемый PVS
// @param source [EN] viewpoint used to color the source area / [RU] точка обзора для подсветки исходной области
void idPVS::DrawCurrentPVS( const pvsHandle_t handle, const idVec3 &source ) const {
// [EN] i/j/k: loops / numPoints: points / n: portals / sourceArea: area of the viewpoint.
// [RU] i/j/k: циклы / numPoints: точек / n: порталов / sourceArea: область точки обзора.
	int i, j, k, numPoints, n, sourceArea;
// [EN] portal: portal being drawn.
// [RU] portal: рисуемый портал.
	exitPortal_t portal;
// [EN] plane: its plane.
// [RU] plane: его плоскость.
	idPlane plane;
// [EN] offset: normal offset for the lines.
// [RU] offset: сдвиг линий по нормали.
	idVec3 offset;
// [EN] color: chosen per area.
// [RU] color: выбирается для каждой области.
	idVec4 *color;

// [EN] Validate the handle.
// [RU] Проверить дескриптор.
	if ( handle.i < 0 || handle.i >= MAX_CURRENT_PVS ||
		handle.h != currentPVS[handle.i].handle.h ) {
		gameLocal.Error( "idPVS::DrawCurrentPVS: invalid handle" );
	}

// [EN] Area of the viewpoint.
// [RU] Область точки обзора.
	sourceArea = gameRenderWorld->PointInArea( source );

// [EN] Outside the world: nothing to draw.
// [RU] Вне мира: рисовать нечего.
	if ( sourceArea == -1 ) {
		return;
	}

// [EN] For every area.
// [RU] Для каждой области.
	for ( j = 0; j < numAreas; j++ ) {

// [EN] Skip invisible ones.
// [RU] Пропустить невидимые.
		if ( !( currentPVS[handle.i].pvs[j>>3] & (1 << (j&7)) ) ) {
			continue;
		}

// [EN] Source area red, others cyan.
// [RU] Исходная область красным, остальные голубым.
		if ( j == sourceArea ) {
			color = &colorRed;
		}
		else {
			color = &colorCyan;
		}

// [EN] Portals of the area.
// [RU] Порталы области.
		n = gameRenderWorld->NumPortalsInArea( j );

// [EN] Original comment: draw all the portals of the area.
// [RU] Комментарий оригинала: нарисовать все порталы области.
		// draw all the portals of the area
// [EN] Drawing loop (same as above).
// [RU] Цикл отрисовки (как выше).
		for ( i = 0; i < n; i++ ) {
			portal = gameRenderWorld->GetPortal( j, i );

			numPoints = portal.w->GetNumPoints();

			portal.w->GetPlane( plane );
			offset = plane.Normal() * 4.0f;
			for ( k = 0; k < numPoints; k++ ) {
				gameRenderWorld->DebugLine( *color, (*portal.w)[k].ToVec3() + offset, (*portal.w)[(k+1)%numPoints].ToVec3() + offset );
			}
		}
	}
}

// [EN] ASYNC_WRITE_PVS: optional client/server PVS consistency check (disabled by default).
// [RU] ASYNC_WRITE_PVS: необязательная проверка совпадения PVS клиента и сервера (по умолчанию отключена).
#if ASYNC_WRITE_PVS

// [EN] WritePVS: sends the current PVS of a handle to the client.
// [RU] WritePVS: отправляет клиенту текущий PVS дескриптора.
/*
===================
idPVS::WritePVS
===================
*/
// [EN] WritePVS: appends the raw bit set to the message.
// [RU] WritePVS: дописывает сырую битовую карту в сообщение.
// @param handle [EN] PVS to send / [RU] отправляемый PVS
// @param msg [EN] outgoing message / [RU] исходящее сообщение
void idPVS::WritePVS( const pvsHandle_t handle, idBitMsg &msg ) {
	msg.WriteData( currentPVS[ handle.i ].pvs, areaVisBytes );
}

// [EN] ReadPVS: compares a received PVS with the local one (debug only).
// [RU] ReadPVS: сравнивает полученный PVS с локальным (только отладка).
/*
===================
idPVS::ReadPVS
===================
*/
// [EN] ReadPVS: prints both bit sets when they differ.
// [RU] ReadPVS: печатает обе битовые карты при расхождении.
// @param handle [EN] local PVS / [RU] локальный PVS
// @param msg [EN] received message / [RU] полученное сообщение
void idPVS::ReadPVS( const pvsHandle_t handle, const idBitMsg &msg ) {
// [EN] l_pvs: received bit set (at most 256 bytes) / i: loop index.
// [RU] l_pvs: полученная битовая карта (не более 256 байт) / i: индекс цикла.
	byte	l_pvs[ 256 ];
	int		i;

// [EN] The temporary buffer is big enough for the current world.
// [RU] Временный буфер достаточно велик для текущего мира.
	assert( areaVisBytes <= 256 );
// [EN] Read the received set.
// [RU] Прочитать полученную карту.
	msg.ReadData( l_pvs, areaVisBytes );
// [EN] Compare with the local one.
// [RU] Сравнить с локальной.
	if ( memcmp( l_pvs, currentPVS[ handle.i ].pvs, areaVisBytes ) ) {
// [EN] Different: print a header and both sets in hex.
// [RU] Разные: напечатать заголовок и обе карты в hex.
		common->Printf( "PVS not matching ( %d areaVisBytes ) - server then client:\n", areaVisBytes );
		for ( i = 0; i < areaVisBytes; i++ ) {
			common->Printf( "%x ", l_pvs[ i ] );
		}
		common->Printf( "\n" );
		for ( i = 0; i < areaVisBytes; i++ ) {
			common->Printf( "%x ", currentPVS[ handle.i ].pvs[ i ] );
		}
		common->Printf( "\n" );
	}
}

// [EN] End of the ASYNC_WRITE_PVS block.
// [RU] Конец блока ASYNC_WRITE_PVS.
#endif

