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
[EN] File overview (AAS_routing.cpp): routing implementation for the Area
     Awareness System (AAS) used by Doom 3 AI to navigate maps. It stores and
     computes travel times/reachability links between AAS areas and clusters,
     caches route lookups (area caches inside clusters and portal caches across
     clusters) with LRU eviction under a memory cap, precomputes per-area
     travel-time tables, manages dynamic obstacles (disabled areas) and answers
     RouteToGoalArea/TravelTimeToGoalArea/FindNearestGoal queries. It is pure
     AI navigation infrastructure: changes affect how monsters, NPCs and any
     AAS user pathfind and move, not player weapons/UI directly.
[RU] Обзор файла (AAS_routing.cpp): реализация маршрутизации для Area
     Awareness System (AAS), используемой ИИ Doom 3 для навигации по картам.
     Хранит и считает времена пути/связи достижимости между областями и
     кластерами AAS, кэширует запросы маршрутов (кэши областей внутри кластеров
     и портальные кэши между кластерами) с LRU-вытеснением при лимите памяти,
     предрасчитывает таблицы времён прохода по областям, управляет динамическими
     препятствиями (отключёнными областями) и отвечает на запросы
     RouteToGoalArea/TravelTimeToGoalArea/FindNearestGoal. Это чисто
     инфраструктура навигации ИИ: изменения влияют на поиск путей и движение
     монстров/NPC и всех пользователей AAS, а не напрямую на оружие/UI игрока.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления).
#include "../../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] AAS internal header: idAASLocal/idAASFile declarations, routing cache/update structs and area/portal data. / [RU] Внутренний заголовок AAS: объявления idAASLocal/idAASFile, структуры кэша/обновлений и данные областей/порталов.
#include "AAS_local.h"
// [EN] Game header included for gameLocal.Printf/Error diagnostics; existing inline comment "for print and error" translated. / [RU] Заголовок игры для диагностики gameLocal.Printf/Error; перевод встроенного комментария «for print and error».
#include "../Game_local.h"		// for print and error

// [EN] Cache type id 1: area routing cache (intra-cluster travel times from an area). / [RU] Тип кэша 1: кэш маршрутизации областей (времена пути внутри кластера от области).
#define CACHETYPE_AREA				1
// [EN] Cache type id 2: portal routing cache (inter-cluster travel times via portals). / [RU] Тип кэша 2: портальный кэш маршрутизации (времена пути между кластерами через порталы).
#define CACHETYPE_PORTAL			2

// [EN] Maximum total memory (2 MiB) for routing caches before oldest caches are evicted. / [RU] Максимальная общая память (2 МиБ) под кэши маршрутов до вытеснения самых старых.
#define MAX_ROUTING_CACHE_MEMORY	(2*1024*1024)

// [EN] Extra travel-time penalty (250 = 2.5 s in 1/100 s units) added for paths through ledge-adjacent areas when flying is not allowed. / [RU] Дополнительный штраф времени (250 = 2.5 с в единицах 1/100 с) для путей через области у обрывов, когда полёт запрещён.
#define LEDGE_TRAVELTIME_PANALTY	250

/*
============
[EN] Section: idRoutingCache - one cached routing table for an area cache
     (intra-cluster) or portal cache (inter-cluster). Buckets contain
     travel times and reachability indices for all areas/portals covered by
     the cache; owned arrays are allocated in constructor and freed in destructor.
[RU] Раздел: idRoutingCache - одна кэшированная таблица маршрутизации для кэша
     области (внутри кластера) или портального кэша (между кластерами). Массивы
     хранят времена пути и индексы достижимости для всех областей/порталов
     кэша; выделяются в конструкторе и освобождаются в деструкторе.
============
*/
/*
============
idRoutingCache::idRoutingCache
============
*/
/*
============
[EN] idRoutingCache::idRoutingCache: allocates cache of `size` entries.
     Clears metadata (areaNum, cluster, linked-list pointers next/prev/time_
     next/time_prev, travelFlags, startTravelTime, type), stores size, then
     allocates zeroed byte reachabilities[size] and unsigned short
     travelTimes[size] arrays used by route queries. Called when AI first
     requests a route for a cluster area/portal with given travel flags.
[RU] idRoutingCache::idRoutingCache: выделяет кэш из `size` записей. Обнуляет
     метаданные (areaNum, cluster, указатели списков next/prev/time_next/
     time_prev, travelFlags, startTravelTime, type), сохраняет размер, затем
     выделяет обнулённые массивы reachabilities[size] (byte) и travelTimes[size]
     (unsigned short) для запросов маршрута. Вызывается при первом запросе ИИ
     маршрута для области/портала кластера с заданными флагами движения.
@param size [EN] Number of entries in cache / [RU] Число записей в кэше
============
*/
idRoutingCache::idRoutingCache( int size ) {
	// [EN] No associated area/portal yet. / [RU] Связанной области/портала ещё нет.
	areaNum = 0;
	// [EN] No associated cluster yet. / [RU] Связанного кластера ещё нет.
	cluster = 0;
	// [EN] Not linked into horizontal cache chains. / [RU] Не привязан к горизонтальным цепочкам кэшей.
	next = prev = NULL;
	// [EN] Not linked into LRU/time list. / [RU] Не привязан к LRU/временному списку.
	time_next = time_prev = NULL;
	// [EN] No travel flags key yet. / [RU] Ключ флагов движения ещё не задан.
	travelFlags = 0;
	// [EN] Zero extra start travel time. / [RU] Нулевое дополнительное стартовое время пути.
	startTravelTime = 0;
	// [EN] Cache type unset until caller marks area or portal cache. / [RU] Тип кэша не задан до пометки вызывающим (area/portal).
	type = 0;
	// [EN] Store cache entry count. / [RU] Сохранить число записей кэша.
	this->size = size;
	// [EN] Allocate reachability index array (one byte per entry). / [RU] Выделить массив индексов достижимости (байт на запись).
	reachabilities = new byte[size];
	// [EN] Zero reachability indices (0 = no route). / [RU] Обнулить индексы достижимости (0 = нет маршрута).
	memset( reachabilities, 0, size * sizeof( reachabilities[0] ) );
	// [EN] Allocate travel-time array (unsigned short per entry). / [RU] Выделить массив времён пути (unsigned short на запись).
	travelTimes = new unsigned short[size];
	// [EN] Zero travel times (0 = unreachable). / [RU] Обнулить времена пути (0 = недостижимо).
	memset( travelTimes, 0, size * sizeof( travelTimes[0] ) );
}

/*
============
idRoutingCache::~idRoutingCache
============
*/
/*
============
[EN] idRoutingCache::~idRoutingCache: frees owned reachabilities and
     travelTimes arrays. Cache must be unlinked from indexes/LRU list before
     deletion (done by DeleteOldestCache/DeleteClusterCache/DeletePortalCache).
[RU] idRoutingCache::~idRoutingCache: освобождает принадлежащие кэшу массивы
     reachabilities и travelTimes. Перед удалением кэш должен быть отвязан от
     индексов/LRU-списка (делают DeleteOldestCache/DeleteClusterCache/
     DeletePortalCache).
============
*/
idRoutingCache::~idRoutingCache( void ) {
	// [EN] Free reachability index array. / [RU] Освободить массив индексов достижимости.
	delete [] reachabilities;
	// [EN] Free travel-time array. / [RU] Освободить массив времён пути.
	delete [] travelTimes;
}

/*
============
idRoutingCache::Size
============
*/
/*
============
[EN] idRoutingCache::Size: returns total memory footprint in bytes:
     sizeof(idRoutingCache) + size*sizeof(byte) + size*sizeof(unsigned short).
     Used for totalCacheMemory accounting and LRU eviction decisions.
[RU] idRoutingCache::Size: возвращает полный объём памяти в байтах:
     sizeof(idRoutingCache) + size*sizeof(byte) + size*sizeof(unsigned short).
     Используется для учёта totalCacheMemory и решения о вытеснении LRU.
@return [EN] Memory size in bytes / [RU] Размер памяти в байтах
============
*/
int idRoutingCache::Size( void ) const {
	// [EN] Compute header + arrays size in bytes. / [RU] Вычислить размер заголовка + массивов в байтах.
	return sizeof( idRoutingCache ) + size * sizeof( reachabilities[0] ) + size * sizeof( travelTimes[0] );
}

/*
============
idAASLocal::AreaTravelTime
============
*/
/*
============
[EN] idAASLocal::AreaTravelTime: computes travel time (in 1/100 s) between
     two world points inside the given AAS area. Base distance is Euclidean
     length, then scaled by movement speed of the area's travel type: crouch
     areas speed 100 (factor 100/100), water areas speed 150 (100/150), other
     areas speed 300 (100/300); minimum result is 1 (never 0 for nonzero
     distance). Affects estimated AI route times.
[RU] idAASLocal::AreaTravelTime: вычисляет время пути (в 1/100 с) между двумя
     мировыми точками внутри области AAS. База — евклидова длина, затем
     масштабируется скоростью типа движения области: присед — 100 (100/100),
     вода — 150 (100/150), обычная — 300 (100/300); минимум 1 (никогда 0 при
     ненулевой дистанции). Влияет на оценку времени маршрутов ИИ.
@param areaNum [EN] AAS area number / [RU] Номер области AAS
@param start [EN] World start point / [RU] Начальная мировая точка
@param end [EN] World end point / [RU] Конечная мировая точка
@return [EN] Travel time in 1/100 second units (at least 1) / [RU] Время в единицах 1/100 с (минимум 1)
============
*/
unsigned short idAASLocal::AreaTravelTime( int areaNum, const idVec3 &start, const idVec3 &end ) const {
	// [EN] Local float: distance between points scaled to travel time. / [RU] Локальный float: расстояние между точками, переведённое во время.
	float dist;

	// [EN] Euclidean distance between start and end. / [RU] Евклидово расстояние между start и end.
	dist = ( end - start ).Length();

	// [EN] Crouch area (slower movement)? / [RU] Область приседа (медленное движение)?
	if ( file->GetArea( areaNum ).travelFlags & TFL_CROUCH ) {
		// [EN] Crouch speed 100: multiply distance by 100/100 (100 = 1/100 s units). / [RU] Скорость приседа 100: умножить дистанцию на 100/100 (в единицах 1/100 с).
		dist *= 100.0f / 100.0f;
	// [EN] Water/swim area? / [RU] Водная область/плавание?
	} else if ( file->GetArea( areaNum ).travelFlags & TFL_WATER ) {
		// [EN] Water speed 150: scale by 100/150. / [RU] Скорость в воде 150: масштаб 100/150.
		dist *= 100.0f / 150.0f;
	// [EN] Normal walking area speed 300. / [RU] Обычная область ходьбы, скорость 300.
	} else {
		// [EN] Walk speed 300: scale by 100/300. / [RU] Скорость ходьбы 300: масштаб 100/300.
		dist *= 100.0f / 300.0f;
	}
	// [EN] Distance below 1 unit? / [RU] Дистанция меньше 1 единицы?
	if ( dist < 1.0f ) {
		// [EN] Minimum travel-time step = 1. / [RU] Минимальный шаг времени = 1.
		return 1;
	}
	// [EN] Round scaled distance to nearest integer time unit. / [RU] Округлить масштабированную дистанцию до целого времени.
	return (unsigned short) idMath::FtoiFast( dist );
}

/*
============
idAASLocal::CalculateAreaTravelTimes
============
*/
/*
============
[EN] idAASLocal::CalculateAreaTravelTimes: precomputes the per-area
     travel-time table (areaTravelTimes) used by routing. First pass over all
     areas: skips non-walk/non-fly areas; counts outgoing reaches (area.reach)
     and incoming reversed reaches (area.rev_reach), accumulating
     numAreaTravelTimes += numReach * numRevReach (pairs needed). Allocates
     flat unsigned short array of that many entries. Second pass: for every
     walk/fly area, indexes outgoing reachabilities from 0 (assert <
     MAX_REACH_PER_AREA, fatal error otherwise), sets reach->number,
     reach->disableCount=0, points reach->areaTravelTimes into flat buffer,
     then for each reversed reachability computes AreaTravelTime(areaNum,
     reach->start, rev_reach->end) into reach->areaTravelTimes[j] and tracks
     max `maxt`; advances flat buffer by j entries. If area is a portal
     (cluster < 0) stores maxt via SetPortalMaxTravelTime(-cluster, maxt).
     Final assert checks buffer bounds. Precomputation lets Dijkstra-like
     route updates quickly sum travel times through areas.
[RU] idAASLocal::CalculateAreaTravelTimes: предрасчитывает таблицу времён
     прохода по областям (areaTravelTimes) для маршрутизации. Первый проход по
     областям: пропускает области без walk/fly; считает исходящие связи
     (area.reach) и входящие обратные (area.rev_reach), накапливая
     numAreaTravelTimes += numReach * numRevReach (нужные пары). Выделяет общий
     массив unsigned short на это число записей. Второй проход: для каждой
     walk/fly области нумерует исходящие связи с 0 (assert < MAX_REACH_PER_AREA,
     иначе фатальная ошибка), ставит reach->number, reach->disableCount=0,
     направляет reach->areaTravelTimes в общий буфер, затем для каждой обратной
     связи считает AreaTravelTime(areaNum, reach->start, rev_reach->end) в
     reach->areaTravelTimes[j] и отслеживает максимум `maxt`; сдвигает буфер на
     j записей. Если область — портал (cluster < 0), сохраняет maxt через
     SetPortalMaxTravelTime(-cluster, maxt). Финальный assert проверяет границы
     буфера. Предрасчёт позволяет обновлениям маршрутов быстро суммировать
     времена прохода по областям.
============
*/
void idAASLocal::CalculateAreaTravelTimes(void) {
	// [EN] Local ints: area/pair loop counters, reach counts, time and max time. / [RU] Локальные int: счётчики областей/пар, числа связей, время и максимум.
	int n, i, j, numReach, numRevReach, t, maxt;
	// [EN] Local pointer: write cursor into flat areaTravelTimes buffer. / [RU] Локальный указатель: курсор записи в общий буфер areaTravelTimes.
	byte *bytePtr;
	// [EN] Local pointers: outgoing and incoming reachability iterators. / [RU] Локальные указатели: итераторы исходящих и входящих связей.
	idReachability *reach, *rev_reach;

	// get total memory for all area travel times
	// [EN] Existing comment "get total memory for all area travel times" translated: start counting required entries. / [RU] Перевод комментария «get total memory for all area travel times»: начать подсчёт нужных записей.
	numAreaTravelTimes = 0;
	// [EN] Loop over all AAS areas to count pairs. / [RU] Цикл по всем областям AAS для подсчёта пар.
	for ( n = 0; n < file->GetNumAreas(); n++ ) {

		// [EN] Skip areas not reachable by walking or flying. / [RU] Пропустить области, недостижимые ходьбой или полётом.
		if ( !(file->GetArea( n ).flags & (AREA_REACHABLE_WALK|AREA_REACHABLE_FLY)) ) {
			// [EN] Continue to next area. / [RU] Перейти к следующей области.
			continue;
		}

		// [EN] Count outgoing reachabilities from area n. / [RU] Считать исходящие связи области n.
		numReach = 0;
		// [EN] Walk area's reachability list. / [RU] Пройти список исходящих связей области.
		for ( reach = file->GetArea( n ).reach; reach; reach = reach->next ) {
			// [EN] Increment outgoing count. / [RU] Увеличить счётчик исходящих.
			numReach++;
		}

		// [EN] Count incoming reversed reachabilities. / [RU] Считать входящие обратные связи.
		numRevReach = 0;
		// [EN] Walk area's reversed reachability list. / [RU] Пройти список обратных связей области.
		for ( rev_reach = file->GetArea( n ).rev_reach; rev_reach; rev_reach = rev_reach->rev_next ) {
			// [EN] Increment incoming count. / [RU] Увеличить счётчик входящих.
			numRevReach++;
		}
		// [EN] Add numReach*numRevReach entries for this area. / [RU] Добавить numReach*numRevReach записей для этой области.
		numAreaTravelTimes += numReach * numRevReach;
	}

	// [EN] Allocate flat unsigned short buffer for all area travel times. / [RU] Выделить общий буфер unsigned short для всех времён прохода.
	areaTravelTimes = (unsigned short *) Mem_Alloc( numAreaTravelTimes * sizeof( unsigned short ) );
	// [EN] Byte cursor starts at buffer beginning. / [RU] Байтовый курсор начинается с начала буфера.
	bytePtr = (byte *) areaTravelTimes;

	// [EN] Second pass over all areas to fill buffer. / [RU] Второй проход по областям для заполнения буфера.
	for ( n = 0; n < file->GetNumAreas(); n++ ) {

		// [EN] Skip non walk/fly areas again. / [RU] Снова пропустить не walk/fly области.
		if ( !(file->GetArea( n ).flags & (AREA_REACHABLE_WALK|AREA_REACHABLE_FLY)) ) {
			// [EN] Continue to next area. / [RU] Перейти к следующей области.
			continue;
		}

		// for each reachability that starts in this area calculate the travel time
		// towards all the reachabilities that lead towards this area
		// [EN] Existing comments above translated: for each outgoing reachability of area n, compute travel times to all incoming/portal reversed reachabilities; initialize best/max time maxt and index i. / [RU] Перевод комментариев выше: для каждой исходящей связи области n посчитать времена до всех входящих обратных связей; инициализировать максимум maxt и индекс i.
		for ( maxt = i = 0, reach = file->GetArea( n ).reach; reach; reach = reach->next, i++ ) {
			// [EN] Assert reachability index fits fixed max. / [RU] Проверить, что индекс связи не превышает максимум.
			assert( i < MAX_REACH_PER_AREA );
			// [EN] Runtime check for too many reachabilities. / [RU] Проверка превышения числа связей.
			if ( i >= MAX_REACH_PER_AREA ) {
				// [EN] Fatal error when limit exceeded. / [RU] Фатальная ошибка при превышении лимита.
				gameLocal.Error( "i >= MAX_REACH_PER_AREA" );
			}
			// [EN] Store reachability ordinal number in its area. / [RU] Сохранить порядковый номер связи в области.
			reach->number = i;
			// [EN] Reset obstacle disable counter. / [RU] Сбросить счётчик отключений препятствиями.
			reach->disableCount = 0;
			// [EN] Point reachability's area travel-time row into flat buffer. / [RU] Направить строку времён связи в общий буфер.
			reach->areaTravelTimes = (unsigned short *) bytePtr;
			// [EN] Loop over incoming reversed reachabilities j. / [RU] Цикл по входящим обратным связям j.
			for ( j = 0, rev_reach = file->GetArea( n ).rev_reach; rev_reach; rev_reach = rev_reach->rev_next, j++ ) {
				// [EN] Travel time from reach start to reversed-reach end inside area n. / [RU] Время пути от start связи до end обратной связи внутри области n.
				t = AreaTravelTime( n, reach->start, rev_reach->end );
				// [EN] Store computed time in row j. / [RU] Сохранить вычисленное время в элементе j.
				reach->areaTravelTimes[j] = t;
				// [EN] New maximum travel time? / [RU] Новое максимальное время?
				if ( t > maxt ) {
					// [EN] Update area/portal max travel time. / [RU] Обновить максимум времени области/портала.
					maxt = t;
				}
			}
			// [EN] Advance flat buffer by number of incoming reach rows written. / [RU] Сдвинуть буфер на число записанных входящих связей.
			bytePtr += j * sizeof( unsigned short );
		}

		// if this area is a portal
		// [EN] Existing comment "if this area is a portal" translated: negative cluster marks portal area. / [RU] Перевод комментария «if this area is a portal»: отрицательный cluster означает область-портал.
		if ( file->GetArea( n ).cluster < 0 ) {
			// set the maximum travel time through this portal
			// [EN] Existing comment "set the maximum travel time through this portal" translated: store maxt for portal index -cluster. / [RU] Перевод комментария «set the maximum travel time through this portal»: сохранить maxt для портала -cluster.
			file->SetPortalMaxTravelTime( -file->GetArea( n ).cluster, maxt );
		}
	}

	// [EN] Assert write cursor did not exceed allocated travel-time buffer. / [RU] Проверить, что курсор не вышел за выделенный буфер.
	assert( ( (unsigned int) bytePtr - (unsigned int) areaTravelTimes ) <= numAreaTravelTimes * sizeof( unsigned short ) );
}

/*
============
idAASLocal::DeleteAreaTravelTimes
============
*/
/*
============
[EN] idAASLocal::DeleteAreaTravelTimes: frees the flat precomputed
     areaTravelTimes buffer, clears pointer and entry count. Called during
     routing shutdown; no gameplay effect beyond freeing memory/resetting
     routing data.
[RU] idAASLocal::DeleteAreaTravelTimes: освобождает общий буфер areaTravelTimes,
     обнуляет указатель и счётчик записей. Вызывается при выключении
     маршрутизации; кроме освобождения памяти/сброса данных эффекта нет.
============
*/
void idAASLocal::DeleteAreaTravelTimes( void ) {
	// [EN] Free flat travel-time buffer. / [RU] Освободить общий буфер времён.
	Mem_Free( areaTravelTimes );
	// [EN] Clear pointer. / [RU] Обнулить указатель.
	areaTravelTimes = NULL;
	// [EN] Reset entry count. / [RU] Сбросить число записей.
	numAreaTravelTimes = 0;
}

/*
============
idAASLocal::SetupRoutingCache
============
*/
/*
============
[EN] idAASLocal::SetupRoutingCache: allocates routing cache index and
     working memory. Counts areaCacheIndexSize = sum of each cluster's
     numReachableAreas; allocates a single block holding clusterCount
     idRoutingCache** headers + areaCacheIndexSize idRoutingCache* slots,
     points areaCacheIndex[i] to consecutive slot ranges for each cluster.
     portalCacheIndexSize = numAreas, allocates portalCacheIndex array of
     per-area portal cache heads. Allocates areaUpdate[numAreas],
     portalUpdate[numPortals+1] working update arrays and
     goalAreaTravelTimes[numAreas]. Initializes empty LRU cache list and
     totalCacheMemory=0. All allocations zeroed. Sets up routing infrastructure.
[RU] idAASLocal::SetupRoutingCache: выделяет индексы кэшей маршрутизации и
     рабочую память. Считает areaCacheIndexSize = сумма numReachableAreas по
     кластерам; выделяет одним блоком clusterCount заголовков idRoutingCache**
     + areaCacheIndexSize слотов idRoutingCache*, направляя areaCacheIndex[i]
     на последовательные диапазоны слотов каждого кластера.
     portalCacheIndexSize = numAreas, выделяет portalCacheIndex (головы
     портальных кэшей по областям). Выделяет areaUpdate[numAreas],
     portalUpdate[numPortals+1] и goalAreaTravelTimes[numAreas]. Инициализирует
     пустой LRU-список и totalCacheMemory=0. Все выделения обнулены. Настройка
     инфраструктуры маршрутизации.
============
*/
void idAASLocal::SetupRoutingCache( void ) {
	// [EN] Local int: cluster loop index. / [RU] Локальный int: индекс кластера.
	int i;
	// [EN] Local pointer: byte cursor for contiguous cache index allocation. / [RU] Локальный указатель: байтовый курсор для непрерывного блока индексов.
	byte *bytePtr;

	// [EN] Reset total area cache entry count. / [RU] Сбросить общее число записей кэшей областей.
	areaCacheIndexSize = 0;
	// [EN] Sum reachable areas across all clusters. / [RU] Суммировать достижимые области по всем кластерам.
	for ( i = 0; i < file->GetNumClusters(); i++ ) {
		// [EN] Add cluster's reachable area count. / [RU] Добавить число достижимых областей кластера.
		areaCacheIndexSize += file->GetCluster( i ).numReachableAreas;
	}
	// [EN] Allocate zeroed block for cluster header pointers and cache slot pointers. / [RU] Выделить обнулённый блок для заголовков кластеров и слотов указателей кэшей.
	areaCacheIndex = (idRoutingCache ***) Mem_ClearedAlloc( file->GetNumClusters() * sizeof( idRoutingCache ** ) +
													// [EN] Continuation of allocation size: area cache slot pointers. / [RU] Продолжение размера выделения: слоты указателей кэшей областей.
													areaCacheIndexSize * sizeof( idRoutingCache *) );
	// [EN] Cursor starts after cluster header pointers. / [RU] Курсор начинается после заголовков кластеров.
	bytePtr = ((byte *)areaCacheIndex) + file->GetNumClusters() * sizeof( idRoutingCache ** );
	// [EN] Assign each cluster its contiguous array of cache slot pointers. / [RU] Назначить каждому кластеру непрерывный массив указателей слотов кэша.
	for ( i = 0; i < file->GetNumClusters(); i++ ) {
		// [EN] Cluster i's area cache pointer array starts at cursor. / [RU] Массив указателей кэшей областей кластера i начинается с курсора.
		areaCacheIndex[i] = ( idRoutingCache ** ) bytePtr;
		// [EN] Advance cursor by cluster's reachable area count. / [RU] Сдвинуть курсор на число достижимых областей кластера.
		bytePtr += file->GetCluster( i ).numReachableAreas * sizeof( idRoutingCache * );
	}

	// [EN] One portal cache head per area. / [RU] Одна голова портального кэша на область.
	portalCacheIndexSize = file->GetNumAreas();
	// [EN] Allocate zeroed per-area portal cache head pointers. / [RU] Выделить обнулённые указатели голов портальных кэшей по областям.
	portalCacheIndex = (idRoutingCache **) Mem_ClearedAlloc( portalCacheIndexSize * sizeof( idRoutingCache * ) );

	// [EN] Allocate working update items for area cache builds (one per area). / [RU] Выделить рабочие элементы обновлений кэшей областей (по одному на область).
	areaUpdate = (idRoutingUpdate *) Mem_ClearedAlloc( file->GetNumAreas() * sizeof( idRoutingUpdate ) );
	// [EN] Allocate working update items for portal cache builds (portals + extra slot). / [RU] Выделить рабочие элементы обновлений портальных кэшей (порталы + доп. слот).
	portalUpdate = (idRoutingUpdate *) Mem_ClearedAlloc( (file->GetNumPortals()+1) * sizeof( idRoutingUpdate ) );

	// [EN] Allocate scratch travel times to goal areas (one per area). / [RU] Выделить вспомогательные времена пути к целевым областям (по области).
	goalAreaTravelTimes = (unsigned short *) Mem_ClearedAlloc( file->GetNumAreas() * sizeof( unsigned short ) );

	// [EN] Empty LRU/time cache list. / [RU] Пустой LRU/временной список кэшей.
	cacheListStart = cacheListEnd = NULL;
	// [EN] No cache memory accounted yet. / [RU] Память кэшей ещё не учтена.
	totalCacheMemory = 0;
}

/*
============
idAASLocal::DeleteClusterCache
============
*/
/*
============
[EN] idAASLocal::DeleteClusterCache: deletes all routing caches for one
     cluster. For each reachable area index i of the cluster, repeatedly takes
     head cache of areaCacheIndex[clusterNum][i], advances head to cache->next,
     unlinks cache from LRU/time list and deletes it (freeing its arrays).
     Used when areas in a cluster are disabled/enabled or obstacles change.
[RU] idAASLocal::DeleteClusterCache: удаляет все кэши маршрутизации одного
     кластера. Для каждого индекса достижимой области i берёт голову
     areaCacheIndex[clusterNum][i], сдвигает голову на cache->next, отвязывает
     кэш из LRU/временного списка и удаляет его (освобождая массивы). При
     отключении/включении областей кластера или изменении препятствий.
@param clusterNum [EN] Cluster number / [RU] Номер кластера
============
*/
void idAASLocal::DeleteClusterCache( int clusterNum ) {
	// [EN] Local int: reachable area index. / [RU] Локальный int: индекс достижимой области.
	int i;
	// [EN] Local pointer: cache being deleted. / [RU] Локальный указатель: удаляемый кэш.
	idRoutingCache *cache;

	// [EN] Loop over each reachable area slot in cluster. / [RU] Цикл по слотам достижимых областей кластера.
	for ( i = 0; i < file->GetCluster( clusterNum ).numReachableAreas; i++ ) {
		// [EN] Walk chain of caches for this cluster area. / [RU] Пройти цепочку кэшей области кластера.
		for ( cache = areaCacheIndex[clusterNum][i]; cache; cache = areaCacheIndex[clusterNum][i] ) {
			// [EN] Advance head to next cache in chain. / [RU] Сдвинуть голову на следующий кэш цепочки.
			areaCacheIndex[clusterNum][i] = cache->next;
			// [EN] Remove cache from LRU/time list and memory accounting. / [RU] Убрать кэш из LRU/временного списка и учёта памяти.
			UnlinkCache( cache );
			// [EN] Delete cache object and arrays. / [RU] Удалить объект кэша и массивы.
			delete cache;
		}
	}
}

/*
============
idAASLocal::DeletePortalCache
============
*/
/*
============
[EN] idAASLocal::DeletePortalCache: deletes all portal routing caches stored
     in portalCacheIndex for every area. For each area i walks chain of caches
     from portalCacheIndex[i], advances head to next, unlinks from LRU list
     and deletes each cache. Used when portal/area state invalidates
     inter-cluster routes.
[RU] idAASLocal::DeletePortalCache: удаляет все портальные кэши маршрутизации
     в portalCacheIndex для всех областей. Для каждой области i идёт по
     цепочке кэшей от portalCacheIndex[i], сдвигает голову на следующий,
     отвязывает из LRU-списка и удаляет кэш. При изменении состояния
     порталов/областей, ломающем межкластерные маршруты.
============
*/
void idAASLocal::DeletePortalCache( void ) {
	// [EN] Local int: area index. / [RU] Локальный int: индекс области.
	int i;
	// [EN] Local pointer: cache being deleted. / [RU] Локальный указатель: удаляемый кэш.
	idRoutingCache *cache;

	// [EN] Loop over all areas. / [RU] Цикл по всем областям.
	for ( i = 0; i < file->GetNumAreas(); i++ ) {
		// [EN] Walk portal cache chain of area i. / [RU] Пройти цепочку портальных кэшей области i.
		for ( cache = portalCacheIndex[i]; cache; cache = portalCacheIndex[i] ) {
			// [EN] Advance area portal cache head to next. / [RU] Сдвинуть голову портального кэша области на следующий.
			portalCacheIndex[i] = cache->next;
			// [EN] Remove cache from LRU list/accounting. / [RU] Убрать кэш из LRU-списка/учёта.
			UnlinkCache( cache );
			// [EN] Delete cache. / [RU] Удалить кэш.
			delete cache;
		}
	}
}

/*
============
idAASLocal::ShutdownRoutingCache
============
*/
/*
============
[EN] idAASLocal::ShutdownRoutingCache: deletes all cluster area caches and
     portal caches, frees areaCacheIndex (triple pointer), portalCacheIndex,
     areaUpdate, portalUpdate and goalAreaTravelTimes arrays, clears pointers
     and sizes, resets LRU list and totalCacheMemory. Frees all routing cache
     memory; called on routing shutdown/map unload.
[RU] idAASLocal::ShutdownRoutingCache: удаляет все кэши областей кластеров и
     портальные кэши, освобождает areaCacheIndex (тройной указатель),
     portalCacheIndex, areaUpdate, portalUpdate и goalAreaTravelTimes,
     обнуляет указатели/размеры, сбрасывает LRU-список и totalCacheMemory.
     Освобождает всю память кэшей маршрутов при выключении/выгрузке карты.
============
*/
void idAASLocal::ShutdownRoutingCache( void ) {
	// [EN] Local int: cluster loop index. / [RU] Локальный int: индекс кластера.
	int i;

	// [EN] Delete caches of every cluster. / [RU] Удалить кэши каждого кластера.
	for ( i = 0; i < file->GetNumClusters(); i++ ) {
		// [EN] Delete cluster i area caches. / [RU] Удалить кэши областей кластера i.
		DeleteClusterCache( i );
	}

	// [EN] Delete all portal caches. / [RU] Удалить все портальные кэши.
	DeletePortalCache();

	// [EN] Free area cache index block. / [RU] Освободить блок индексов кэшей областей.
	Mem_Free( areaCacheIndex );
	// [EN] Clear area cache index pointer. / [RU] Обнулить указатель areaCacheIndex.
	areaCacheIndex = NULL;
	// [EN] Reset area cache index size. / [RU] Сбросить размер areaCacheIndexSize.
	areaCacheIndexSize = 0;
	// [EN] Free portal cache index array. / [RU] Освободить массив portalCacheIndex.
	Mem_Free( portalCacheIndex );
	// [EN] Clear portal cache index pointer. / [RU] Обнулить portalCacheIndex.
	portalCacheIndex = NULL;
	// [EN] Reset portal cache index size. / [RU] Сбросить размер portalCacheIndexSize.
	portalCacheIndexSize = 0;
	// [EN] Free area update working array. / [RU] Освободить рабочий массив areaUpdate.
	Mem_Free( areaUpdate );
	// [EN] Clear area update pointer. / [RU] Обнулить areaUpdate.
	areaUpdate = NULL;
	// [EN] Free portal update working array. / [RU] Освободить рабочий массив portalUpdate.
	Mem_Free( portalUpdate );
	// [EN] Clear portal update pointer. / [RU] Обнулить portalUpdate.
	portalUpdate = NULL;
	// [EN] Free goal area travel-times array. / [RU] Освободить массив goalAreaTravelTimes.
	Mem_Free( goalAreaTravelTimes );
	// [EN] Clear goal times pointer. / [RU] Обнулить goalAreaTravelTimes.
	goalAreaTravelTimes = NULL;

	// [EN] Reset LRU cache list. / [RU] Сбросить LRU-список кэшей.
	cacheListStart = cacheListEnd = NULL;
	// [EN] Reset cache memory counter. / [RU] Сбросить счётчик памяти кэшей.
	totalCacheMemory = 0;
}

/*
============
idAASLocal::SetupRouting
============
*/
/*
============
[EN] idAASLocal::SetupRouting: initializes routing after AAS file load by
     precomputing area travel times and allocating cache indexes/working
     memory. Always returns true in stock code. Without it AI route queries
     cannot work.
[RU] idAASLocal::SetupRouting: инициализирует маршрутизацию после загрузки AAS:
     предрасчитывает времена прохода по областям и выделяет индексы кэшей/
     рабочую память. В оригинале всегда возвращает true. Без этого запросы
     маршрутов ИИ не работают.
@return [EN] Always true / [RU] Всегда true
============
*/
bool idAASLocal::SetupRouting( void ) {
	// [EN] Precompute per-area/portal travel-time table. / [RU] Предрасчитать таблицу времён прохода по областям/порталам.
	CalculateAreaTravelTimes();
	// [EN] Allocate routing cache indexes and update arrays. / [RU] Выделить индексы кэшей и массивы обновлений.
	SetupRoutingCache();
	// [EN] Report successful setup. / [RU] Сообщить об успешной настройке.
	return true;
}

/*
============
idAASLocal::ShutdownRouting
============
*/
/*
============
[EN] idAASLocal::ShutdownRouting: tears down routing data for the loaded
     AAS: frees precomputed area travel times and all routing caches/indexes.
     Called when AAS shuts down/unloads; prevents routing memory leaks.
[RU] idAASLocal::ShutdownRouting: сворачивает данные маршрутизации загруженной
     AAS: освобождает предрасчитанные времена прохода и все кэши/индексы.
     Вызывается при выключении/выгрузке AAS; предотвращает утечки памяти.
============
*/
void idAASLocal::ShutdownRouting( void ) {
	// [EN] Free precomputed area travel-time buffer. / [RU] Освободить буфер времён прохода по областям.
	DeleteAreaTravelTimes();
	// [EN] Free all routing caches and index arrays. / [RU] Освободить все кэши маршрутов и массивы индексов.
	ShutdownRoutingCache();
}

/*
============
idAASLocal::RoutingStats
============
*/
/*
============
[EN] idAASLocal::RoutingStats: developer diagnostic that walks current LRU
     cache list (oldest to newest) summing counts and estimated memory of
     area caches (CACHETYPE_AREA) and portal caches (other types), then prints
     six lines via gameLocal.Printf: number/size of area caches, portal caches,
     total caches (using totalCacheMemory), area travel times count/size,
     area cache index entries, portal cache index entries. No gameplay change.
[RU] idAASLocal::RoutingStats: отладочная диагностика: проходит текущий
     LRU-список кэшей (от старых к новым), суммируя количество и память кэшей
     областей (CACHETYPE_AREA) и портальных (остальные), затем печатает шесть
     строк через gameLocal.Printf: число/размер кэшей областей, портальных,
     всего кэшей (по totalCacheMemory), число времён прохода, записей индекса
     кэшей областей и портальных кэшей. Игровое состояние не меняет.
============
*/
void idAASLocal::RoutingStats( void ) const {
	// [EN] Local pointer: iterated cache in LRU list. / [RU] Локальный указатель: перебираемый кэш в LRU-списке.
	idRoutingCache *cache;
	// [EN] Local ints: counts of area and portal caches. / [RU] Локальные int: число кэшей областей и порталов.
	int numAreaCache, numPortalCache;
	// [EN] Local ints: memory totals in bytes for both cache kinds. / [RU] Локальные int: суммарная память в байтах для обоих типов.
	int totalAreaCacheMemory, totalPortalCacheMemory;

	// [EN] Start cache counts at zero. / [RU] Начать счётчики кэшей с нуля.
	numAreaCache = numPortalCache = 0;
	// [EN] Start memory totals at zero. / [RU] Начать суммы памяти с нуля.
	totalAreaCacheMemory = totalPortalCacheMemory = 0;
	// [EN] Walk all live caches in LRU order via time_next. / [RU] Пройти все живые кэши в LRU-порядке по time_next.
	for ( cache = cacheListStart; cache; cache = cache->time_next ) {
		// [EN] Area-type cache? / [RU] Кэш типа области?
		if ( cache->type == CACHETYPE_AREA ) {
			// [EN] Count area cache. / [RU] Учесть кэш области.
			numAreaCache++;
			// [EN] Add area cache memory: header + size*(ushort time + byte reachability). / [RU] Добавить память кэша области: заголовок + size*(ushort время + byte достижимость).
			totalAreaCacheMemory += sizeof( idRoutingCache ) + cache->size * (sizeof( unsigned short ) + sizeof( byte ));
		// [EN] Portal cache (any non-area type). / [RU] Портальный кэш (любой не-area тип).
		} else {
			// [EN] Count portal cache. / [RU] Учесть портальный кэш.
			numPortalCache++;
			// [EN] Add portal cache memory. / [RU] Добавить память портального кэша.
			totalPortalCacheMemory += sizeof( idRoutingCache ) + cache->size * (sizeof( unsigned short ) + sizeof( byte ));
		}
	}

	// [EN] Print area cache count and KB size. / [RU] Напечатать число и КБ кэшей областей.
	gameLocal.Printf( "%6d area cache (%d KB)\n", numAreaCache, totalAreaCacheMemory >> 10 );
	// [EN] Print portal cache count and KB size. / [RU] Напечатать число и КБ портальных кэшей.
	gameLocal.Printf( "%6d portal cache (%d KB)\n", numPortalCache, totalPortalCacheMemory >> 10 );
	// [EN] Print total cache count and total accounted memory KB. / [RU] Напечатать общее число кэшей и учтённую память в КБ.
	gameLocal.Printf( "%6d total cache (%d KB)\n", numAreaCache + numPortalCache, totalCacheMemory >> 10 );
	// [EN] Print number and KB of precomputed area travel-time entries. / [RU] Напечатать число и КБ предрасчитанных времён прохода.
	gameLocal.Printf( "%6d area travel times (%d KB)\n", numAreaTravelTimes, ( numAreaTravelTimes * sizeof( unsigned short ) ) >> 10 );
	// [EN] Print number and KB of area cache index pointers. / [RU] Напечатать число и КБ указателей индекса кэшей областей.
	gameLocal.Printf( "%6d area cache entries (%d KB)\n", areaCacheIndexSize, ( areaCacheIndexSize * sizeof( idRoutingCache * ) ) >> 10 );
	// [EN] Print number and KB of portal cache index pointers. / [RU] Напечатать число и КБ указателей индекса портальных кэшей.
	gameLocal.Printf( "%6d portal cache entries (%d KB)\n", portalCacheIndexSize, ( portalCacheIndexSize * sizeof( idRoutingCache * ) ) >> 10 );
}

/*
============
idAASLocal::RemoveRoutingCacheUsingArea
============
*/
/*
============
[EN] idAASLocal::RemoveRoutingCacheUsingArea: invalidates all routing caches
     affected by areaNum. Gets its cluster: if normal cluster (>0), deletes all
     caches of that cluster (DeleteClusterCache). If area is a portal
     (cluster negative), deletes caches of both portal's front and back
     clusters[0]/[1], then always calls DeletePortalCache() to drop all portal
     caches. Forces recomputation after area state/obstacles change.
[RU] idAASLocal::RemoveRoutingCacheUsingArea: сбрасывает все кэши маршрутов,
     зависящие от areaNum. Берёт кластер области: для обычного (>0) удаляет все
     кэши этого кластера (DeleteClusterCache). Если область — портал
     (отрицательный cluster), удаляет кэши обоих кластеров портала clusters[0]
     и [1], затем всегда вызывает DeletePortalCache() для сброса всех портальных
     кэшей. Заставляет пересчитать маршруты после смены состояния области/препятствий.
@param areaNum [EN] Area/portal number / [RU] Номер области/портала
============
*/
void idAASLocal::RemoveRoutingCacheUsingArea( int areaNum ) {
	// [EN] Local int: cluster number of area. / [RU] Локальный int: номер кластера области.
	int clusterNum;

	// [EN] Read area's cluster id. / [RU] Прочитать id кластера области.
	clusterNum = file->GetArea( areaNum ).cluster;
	// [EN] Normal (positive) cluster? / [RU] Обычный (положительный) кластер?
	if ( clusterNum > 0 ) {
		// remove all the cache in the cluster the area is in
		// [EN] Existing comment above translated: drop every cached route in that cluster. / [RU] Перевод комментария выше: удалить все кэшированные маршруты этого кластера.
		DeleteClusterCache( clusterNum );
	}
	// [EN] Negative cluster means area is a cluster portal. / [RU] Отрицательный cluster означает область-портал.
	else {
		// if this is a portal remove all cache in both the front and back cluster
		// [EN] Existing comment above translated: portal affects both front/back clusters; drop front cluster cache (clusters[0]). / [RU] Перевод комментария выше: портал влияет на передний/задний кластеры; удалить кэш переднего кластера (clusters[0]).
		DeleteClusterCache( file->GetPortal( -clusterNum ).clusters[0] );
		// [EN] Drop back cluster cache (clusters[1]). / [RU] Удалить кэш заднего кластера (clusters[1]).
		DeleteClusterCache( file->GetPortal( -clusterNum ).clusters[1] );
	}
	// [EN] Drop all portal caches (inter-cluster reachability changed). / [RU] Сбросить все портальные кэши (межкластерная достижимость изменилась).
	DeletePortalCache();
}

/*
============
idAASLocal::DisableArea
============
*/
/*
============
[EN] idAASLocal::DisableArea: marks an area invalid for routing and clears
     affected caches. Asserts areaNum in (0, numAreas); if already TFL_INVALID
     returns; otherwise adds TFL_INVALID travel flag to area and calls
     RemoveRoutingCacheUsingArea(areaNum). AI stops routing through disabled
     areas (e.g. closed door blockers), affecting monster navigation.
[RU] idAASLocal::DisableArea: помечает область недействительной для маршрутов
     и сбрасывает затронутые кэши. Проверяет areaNum в (0, numAreas); если уже
     TFL_INVALID — выход; иначе добавляет флаг TFL_INVALID и вызывает
     RemoveRoutingCacheUsingArea(areaNum). ИИ перестаёт вести маршруты через
     отключённые области (закрытые двери/блокеры), влияя на навигацию монстров.
@param areaNum [EN] Area number to disable / [RU] Номер отключаемой области
============
*/
void idAASLocal::DisableArea( int areaNum ) {
	// [EN] Validate area index range. / [RU] Проверить диапазон индекса области.
	assert( areaNum > 0 && areaNum < file->GetNumAreas() );

	// [EN] Already disabled? / [RU] Уже отключена?
	if ( file->GetArea( areaNum ).travelFlags & TFL_INVALID ) {
		// [EN] Nothing to do. / [RU] Ничего делать не нужно.
		return;
	}

	// [EN] Mark area invalid for travel. / [RU] Пометить область недействительной для движения.
	file->SetAreaTravelFlag( areaNum, TFL_INVALID );

	// [EN] Invalidate routing caches containing this area. / [RU] Сбросить кэши маршрутов с этой областью.
	RemoveRoutingCacheUsingArea( areaNum );
}

/*
============
idAASLocal::EnableArea
============
*/
/*
============
[EN] idAASLocal::EnableArea: re-enables a previously disabled area for
     routing. Asserts range; if TFL_INVALID not set returns; removes
     TFL_INVALID flag and invalidates affected routing caches so AI can route
     through the area again (e.g. opened door). Affects monster navigation.
[RU] idAASLocal::EnableArea: снова разрешает отключённую область для маршрутов.
     Проверяет диапазон; если TFL_INVALID не установлен — выход; снимает флаг
     TFL_INVALID и сбрасывает затронутые кэши, чтобы ИИ снова мог ходить через
     область (например, открытая дверь). Влияет на навигацию монстров.
@param areaNum [EN] Area number to enable / [RU] Номер включаемой области
============
*/
void idAASLocal::EnableArea( int areaNum ) {
	// [EN] Validate area index range. / [RU] Проверить диапазон индекса области.
	assert( areaNum > 0 && areaNum < file->GetNumAreas() );

	// [EN] Not currently disabled? / [RU] Сейчас не отключена?
	if ( !( file->GetArea( areaNum ).travelFlags & TFL_INVALID ) ) {
		// [EN] Nothing to enable. / [RU] Включать нечего.
		return;
	}

	// [EN] Clear TFL_INVALID flag on area. / [RU] Снять флаг TFL_INVALID с области.
	file->RemoveAreaTravelFlag( areaNum, TFL_INVALID );

	// [EN] Invalidate caches containing this area. / [RU] Сбросить кэши с этой областью.
	RemoveRoutingCacheUsingArea( areaNum );
}

/*
============
idAASLocal::SetAreaState_r
============
*/
/*
============
[EN] idAASLocal::SetAreaState_r: recursive traversal of AAS BSP node tree to
     disable/enable cluster portal areas overlapping the query bounds and
     matching areaContents. While nodeNum != 0: if nodeNum < 0 it is a portal
     leaf area (-nodeNum); if its contents match areaContents mask, calls
     DisableArea or EnableArea (per disabled flag), marks foundClusterPortal
     true and breaks. Otherwise fetches node and classifies bounds against its
     splitting plane: PLANESIDE_BACK -> child[1], PLANESIDE_FRONT -> child[0],
     PLANESIDE_CROSS -> recurse into child[1] and OR returned flag, continue
     with child[0]. Returns true if any matching portal was touched.
[RU] idAASLocal::SetAreaState_r: рекурсивный обход BSP-дерева AAS для
     отключения/включения областей-порталов кластеров, пересекающих bounds и
     подходящих по areaContents. Пока nodeNum != 0: если nodeNum < 0 — это
     лист-портал (-nodeNum); при совпадении contents с маской areaContents
     вызывает DisableArea/EnableArea по disabled, ставит foundClusterPortal и
     выходит. Иначе берёт узел и классифицирует bounds относительно секущей
     плоскости: BACK -> child[1], FRONT -> child[0], CROSS -> рекурсия в child[1]
     с OR результата, затем child[0]. Возвращает true, если затронут хотя бы
     один подходящий портал.
@param nodeNum [EN] Tree node number (negative = portal area leaf) / [RU] Номер узла (отрицательный = лист-портал)
@param bounds [EN] World-space bounds to test / [RU] Мировые границы для проверки
@param areaContents [EN] Required contents mask / [RU] Требуемая маска содержимого
@param disabled [EN] true to disable, false to enable / [RU] true — отключить, false — включить
@return [EN] true if any matching portal area changed / [RU] true, если затронут подходящий портал
============
*/
bool idAASLocal::SetAreaState_r( int nodeNum, const idBounds &bounds, const int areaContents, bool disabled ) {
	// [EN] Local int: plane-side classification result. / [RU] Локальный int: результат классификации стороны плоскости.
	int res;
	// [EN] Local pointer: current AAS BSP node. / [RU] Локальный указатель: текущий узел BSP AAS.
	const aasNode_t *node;
	// [EN] Local bool: whether a matching cluster portal was found. / [RU] Локальный bool: найден ли подходящий портал кластера.
	bool foundClusterPortal = false;

	// [EN] Walk while node number non-zero. / [RU] Идти, пока номер узла не ноль.
	while( nodeNum != 0 ) {
		// [EN] Negative node = portal leaf area? / [RU] Отрицательный узел = лист-портал?
		if ( nodeNum < 0 ) {
			// if this area is a cluster portal
			// [EN] Existing comment "if this area is a cluster portal" translated: check whether portal area contents include requested mask. / [RU] Перевод комментария «if this area is a cluster portal»: проверить, входят ли contents портала в запрошенную маску.
			if ( file->GetArea( -nodeNum ).contents & areaContents ) {
				// [EN] Must disable? / [RU] Нужно отключить?
				if ( disabled ) {
					// [EN] Disable portal area. / [RU] Отключить область-портал.
					DisableArea( -nodeNum );
				// [EN] Otherwise enable it. / [RU] Иначе включить её.
				} else {
					// [EN] Enable portal area. / [RU] Включить область-портал.
					EnableArea( -nodeNum );
				}
				// [EN] Report that a cluster portal was modified. / [RU] Отметить, что портал кластера изменён.
				foundClusterPortal |= true;
			}
			// [EN] Leaf handled: stop descent. / [RU] Лист обработан: прекратить спуск.
			break;
		}
		// [EN] Get internal BSP node. / [RU] Получить внутренний узел BSP.
		node = &file->GetNode( nodeNum );
		// [EN] Classify bounds against node's splitting plane. / [RU] Классифицировать bounds относительно секущей плоскости узла.
		res = bounds.PlaneSide( file->GetPlane( node->planeNum ) );
		// [EN] Bounds entirely behind plane? / [RU] Bounds целиком позади плоскости?
		if ( res == PLANESIDE_BACK ) {
			// [EN] Descend into back child (children[1]). / [RU] Спуститься в задний потомок (children[1]).
			nodeNum = node->children[1];
		}
		// [EN] Bounds entirely in front of plane? / [RU] Bounds целиком спереди плоскости?
		else if ( res == PLANESIDE_FRONT ) {
			// [EN] Descend into front child (children[0]). / [RU] Спуститься в передний потомок (children[0]).
			nodeNum = node->children[0];
		}
		// [EN] Bounds cross the plane: visit both subtrees. / [RU] Bounds пересекают плоскость: обойти оба поддерева.
		else {
			// [EN] Visit back subtree recursively, OR its found flag. / [RU] Рекурсивно обойти заднее поддерево, добавив его флаг.
			foundClusterPortal |= SetAreaState_r( node->children[1], bounds, areaContents, disabled );
			// [EN] Continue iterative descent into front subtree. / [RU] Продолжить итеративный спуск в переднее поддерево.
			nodeNum = node->children[0];
		}
	}

	// [EN] Return whether any portal area matched. / [RU] Вернуть, был ли затронут хотя бы один портал.
	return foundClusterPortal;
}

/*
============
idAASLocal::SetAreaState
============
*/
/*
============
[EN] idAASLocal::SetAreaState: disables/re-enables portal areas touching
     world-space `bounds` with given `areaContents` mask. Returns false if no
     AAS file loaded. Expands bounds by AAS bounding box offsets: expBounds[0]
     = bounds[0] - settings.boundingBoxes[0][1], expBounds[1] = bounds[1] -
     settings.boundingBoxes[0][0] (converts/expands to AAS coordinate space).
     Calls SetAreaState_r starting at root node 1 and returns its result.
     Used by doors/blockers to cut off AI routes through affected portals.
[RU] idAASLocal::SetAreaState: отключает/включает области-порталы, касающиеся
     мировых `bounds` с маской `areaContents`. Возвращает false без AAS-файла.
     Расширяет границы смещениями boundingBoxes AAS: expBounds[0] = bounds[0] -
     settings.boundingBoxes[0][1], expBounds[1] = bounds[1] -
     settings.boundingBoxes[0][0]. Вызывает SetAreaState_r с корня 1 и
     возвращает результат. Используется дверями/блокерами для перекрытия
     маршрутов ИИ через затронутые порталы.
@param bounds [EN] World region to update / [RU] Мировая область обновления
@param areaContents [EN] Required area contents mask / [RU] Требуемая маска содержимого
@param disabled [EN] true to disable, false to enable / [RU] true — отключить, false — включить
@return [EN] Result of recursive update (found portal) / [RU] Результат рекурсии (найден портал)
============
*/
bool idAASLocal::SetAreaState( const idBounds &bounds, const int areaContents, bool disabled ) {
	// [EN] Local bounds: expanded query bounds. / [RU] Локальные границы: расширенные границы запроса.
	idBounds expBounds;

	// [EN] No AAS file loaded? / [RU] AAS-файл не загружен?
	if ( !file ) {
		// [EN] Cannot change area state. / [RU] Невозможно изменить состояние областей.
		return false;
	}

	// [EN] Expand lower bound by AAS box upper offset. / [RU] Расширить нижнюю границу на верхнее смещение бокса AAS.
	expBounds[0] = bounds[0] - file->GetSettings().boundingBoxes[0][1];
	// [EN] Expand upper bound by AAS box lower offset. / [RU] Расширить верхнюю границу на нижнее смещение бокса AAS.
	expBounds[1] = bounds[1] - file->GetSettings().boundingBoxes[0][0];

	// find all areas within or touching the bounds with the given contents and disable/enable them for routing
	// [EN] Existing comment above translated: traverse BSP to disable/enable matching portal areas; returns found-portal flag. / [RU] Перевод комментария выше: обойти BSP и переключить подходящие области-порталы; вернуть флаг найденного портала.
	return SetAreaState_r( 1, expBounds, areaContents, disabled );
}

/*
============
idAASLocal::GetBoundsAreas_r
============
*/
/*
============
[EN] idAASLocal::GetBoundsAreas_r: recursively collects numbers of AAS
     portal/area leaves whose BSP region intersects `bounds` into `areas`.
     While nodeNum != 0: negative node is leaf portal -> append -nodeNum and
     break; otherwise classify bounds against node plane: BACK -> child[1],
     FRONT -> child[0], CROSS -> recurse child[1] and continue with child[0].
     Used by AddObstacle to find all areas overlapped by an obstacle box.
[RU] idAASLocal::GetBoundsAreas_r: рекурсивно собирает номера листьев-порталов
     AAS, чья область BSP пересекает `bounds`, в `areas`. Пока nodeNum != 0:
     отрицательный узел — лист-портал -> добавить -nodeNum и выйти; иначе
     классифицировать bounds по плоскости узла: BACK -> child[1], FRONT ->
     child[0], CROSS -> рекурсия child[1] и далее child[0]. Используется в
     AddObstacle для поиска всех областей, перекрытых боксом препятствия.
@param nodeNum [EN] Current BSP node / [RU] Текущий узел BSP
@param bounds [EN] World bounds to test / [RU] Мировые границы для проверки
@param areas [EN] Output list of area numbers / [RU] Выходной список номеров областей
============
*/
void idAASLocal::GetBoundsAreas_r( int nodeNum, const idBounds &bounds, idList<int> &areas ) const {
	// [EN] Local int: plane-side result. / [RU] Локальный int: результат стороны плоскости.
	int res;
	// [EN] Local pointer: current BSP node. / [RU] Локальный указатель: текущий узел BSP.
	const aasNode_t *node;

	// [EN] Traverse while node non-zero. / [RU] Обход, пока номер узла не ноль.
	while( nodeNum != 0 ) {
		// [EN] Negative node = portal leaf? / [RU] Отрицательный узел = лист-портал?
		if ( nodeNum < 0 ) {
			// [EN] Append leaf's area number (-nodeNum). / [RU] Добавить номер области листа (-nodeNum).
			areas.Append( -nodeNum );
			// [EN] Done with this branch. / [RU] Завершить эту ветку.
			break;
		}
		// [EN] Get node at nodeNum. / [RU] Получить узел nodeNum.
		node = &file->GetNode( nodeNum );
		// [EN] Classify bounds against split plane. / [RU] Классифицировать bounds относительно секущей плоскости.
		res = bounds.PlaneSide( file->GetPlane( node->planeNum ) );
		// [EN] Entirely back side? / [RU] Целиком с задней стороны?
		if ( res == PLANESIDE_BACK ) {
			// [EN] Visit back child. / [RU] Перейти в задний потомок.
			nodeNum = node->children[1];
		}
		// [EN] Entirely front side? / [RU] Целиком с передней стороны?
		else if ( res == PLANESIDE_FRONT ) {
			// [EN] Visit front child. / [RU] Перейти в передний потомок.
			nodeNum = node->children[0];
		}
		// [EN] Straddles plane: visit both children. / [RU] Пересекает плоскость: посетить оба потомка.
		else {
			// [EN] Recurse back child now. / [RU] Рекурсивно обойти задний потомок.
			GetBoundsAreas_r( node->children[1], bounds, areas );
			// [EN] Continue iteratively into front child. / [RU] Продолжить итеративно в передний потомок.
			nodeNum = node->children[0];
		}
	}
}

/*
============
idAASLocal::SetObstacleState
============
*/
/*
============
[EN] idAASLocal::SetObstacleState: updates reachability links inside areas
     overlapped by an obstacle. For each obstacle area: invalidates routing
     caches for that area; iterates area->rev_reach links and decides `inside`
     = obstacle bounds contain rev_reach->end OR any segment from
     rev_reach->end to an outgoing reach->start intersects obstacle bounds.
     For inside links: if `enable` is true, decrements rev_reach->disableCount
     and when <=0 clears TFL_INVALID and clamps count to 0; if `enable` false,
     sets TFL_INVALID and increments disableCount.
     STOCK QUIRK: AddObstacle calls this with enable=true while RemoveObstacle/
     RemoveAllObstacles call with false, so the enable=true branch clears the
     invalid flag/decrements counter (looks inverted relative to call names);
     this is preserved exactly as original code and documented here.
[RU] idAASLocal::SetObstacleState: обновляет связи достижимости в областях,
     перекрытых препятствием. Для каждой области препятствия сбрасывает кэши
     маршрутов; перебирает area->rev_reach и определяет `inside` = bounds
     препятствия содержат rev_reach->end ИЛИ отрезок от rev_reach->end до
     reach->start любой исходящей связи пересекает bounds препятствия. Для
     попавших связей: при `enable` true уменьшается rev_reach->disableCount и
     при <=0 снимается TFL_INVALID и счётчик обнуляется; при `enable` false
     ставится TFL_INVALID и счётчик увеличивается.
     ОСОБЕННОСТЬ ОРИГИНАЛА: AddObstacle передаёт enable=true, а RemoveObstacle/
     RemoveAllObstacles — false, т.е. ветка enable=true снимает TFL_INVALID и
     уменьшает счётчик (выглядит инвертированно относительно имён вызовов);
     код сохранён без изменений и пояснён.
@param obstacle [EN] Dynamic obstacle / [RU] Динамическое препятствие
@param enable [EN] Flag controlling decrement/clear (true) vs set/increment (false) / [RU] Флаг: true — уменьшить/снять, false — установить/увеличить
============
*/
void idAASLocal::SetObstacleState( const idRoutingObstacle *obstacle, bool enable ) {
	// [EN] Local int: obstacle areas loop index. / [RU] Локальный int: индекс областей препятствия.
	int i;
	// [EN] Local pointer: current area data. / [RU] Локальный указатель: данные текущей области.
	const aasArea_t *area;
	// [EN] Local pointers: outgoing and incoming reachability iterators. / [RU] Локальные указатели: итераторы исходящих и входящих связей.
	idReachability *reach, *rev_reach;
	// [EN] Local bool: whether reachability touches obstacle bounds. / [RU] Локальный bool: касается ли связь границ препятствия.
	bool inside;

	// [EN] Loop over every area overlapped by obstacle. / [RU] Цикл по всем областям, перекрытым препятствием.
	for ( i = 0; i < obstacle->areas.Num(); i++ ) {

		// [EN] Invalidate routing caches using this obstacle area. / [RU] Сбросить кэши маршрутов с этой областью препятствия.
		RemoveRoutingCacheUsingArea( obstacle->areas[i] );

		// [EN] Fetch area record. / [RU] Получить запись области.
		area = &file->GetArea( obstacle->areas[i] );

		// [EN] Loop over incoming reversed reachabilities of area. / [RU] Цикл по входящим обратным связям области.
		for ( rev_reach = area->rev_reach; rev_reach; rev_reach = rev_reach->rev_next ) {

			// [EN] Skip unreachable/invalid link already. / [RU] Пропустить уже недействительную связь.
			if ( rev_reach->travelType & TFL_INVALID ) {
				// [EN] Continue to next incoming link. / [RU] Перейти к следующей входящей связи.
				continue;
			}

			// [EN] Assume link does not touch obstacle. / [RU] Предположить, что связь не касается препятствия.
			inside = false;

			// [EN] Incoming link's end point inside obstacle bounds? / [RU] Конец входящей связи внутри bounds препятствия?
			if ( obstacle->bounds.ContainsPoint( rev_reach->end ) ) {
				// [EN] Mark inside. / [RU] Пометить как внутри.
				inside = true;
			}
			// [EN] Otherwise test segments from link end to outgoing link starts. / [RU] Иначе проверить отрезки от конца связи до начал исходящих связей.
			else {
				// [EN] Loop over outgoing reachabilities of area. / [RU] Цикл по исходящим связям области.
				for ( reach = area->reach; reach; reach = reach->next ) {
					// [EN] Segment rev_reach->end .. reach->start intersects obstacle bounds? / [RU] Отрезок rev_reach->end .. reach->start пересекает границы препятствия?
					if ( obstacle->bounds.LineIntersection( rev_reach->end, reach->start ) ) {
						// [EN] Segment crosses obstacle. / [RU] Отрезок пересекает препятствие.
						inside = true;
						// [EN] One intersection enough. / [RU] Достаточно одного пересечения.
						break;
					}
				}
			}

			// [EN] Link touches obstacle? / [RU] Связь касается препятствия?
			if ( inside ) {
				// [EN] `enable` true branch: decrement disable counter (inverted-looking vs call names). / [RU] Ветка enable=true: уменьшить счётчик отключений (выглядит инвертировано относительно имён вызовов).
				if ( enable ) {
					// [EN] One less obstacle disabling this link. / [RU] На одно отключение меньше.
					rev_reach->disableCount--;
					// [EN] Counter reached zero or below? / [RU] Счётчик дошёл до нуля или ниже?
					if ( rev_reach->disableCount <= 0 ) {
						// [EN] Clear TFL_INVALID so link becomes routable again. / [RU] Снять TFL_INVALID, чтобы связь снова стала проходимой.
						rev_reach->travelType &= ~TFL_INVALID;
						// [EN] Clamp counter to zero. / [RU] Ограничить счётчик нулём.
						rev_reach->disableCount = 0;
					}
				}
				// [EN] `enable` false branch: mark invalid and count obstacle. / [RU] Ветка enable=false: пометить недействительной и учесть препятствие.
				else {
					// [EN] Set TFL_INVALID on reachability. / [RU] Установить TFL_INVALID на связь.
					rev_reach->travelType |= TFL_INVALID;
					// [EN] Increase obstacle disable counter. / [RU] Увеличить счётчик отключений.
					rev_reach->disableCount++;
				}
			}
		}
	}
}

/*
============
idAASLocal::AddObstacle
============
*/
/*
============
[EN] idAASLocal::AddObstacle: registers a dynamic obstacle box for AI
     routing. Returns -1 if no AAS file. Allocates idRoutingObstacle, expands
     input bounds into AAS space (bounds[0]-settings.boundingBoxes[0][1],
     bounds[1]-settings.boundingBoxes[0][0]), collects overlapped area/portal
     numbers via GetBoundsAreas_r(root 1), calls SetObstacleState(obstacle,
     true) (see stock inverted-looking flag semantics noted there), appends to
     obstacleList and returns its index as handle. Used for characters/vehicles
     blocking AI paths.
[RU] idAASLocal::AddObstacle: регистрирует динамический бокс препятствия для
     маршрутизации ИИ. Возвращает -1 без AAS-файла. Выделяет idRoutingObstacle,
     переводит bounds в пространство AAS (bounds[0]-boundingBoxes[0][1],
     bounds[1]-boundingBoxes[0][0]), собирает перекрытые области/порталы через
     GetBoundsAreas_r(корень 1), вызывает SetObstacleState(obstacle, true)
     (см. отмеченную инвертированную семантику флага), добавляет в obstacleList
     и возвращает его индекс как handle. Используется для персонажей/техники,
     блокирующих пути ИИ.
@param bounds [EN] World-space obstacle bounds / [RU] Мировые границы препятствия
@return [EN] Obstacle handle index or -1 / [RU] Индекс-хэндл препятствия или -1
============
*/
aasHandle_t idAASLocal::AddObstacle( const idBounds &bounds ) {
	// [EN] Local pointer: new obstacle record. / [RU] Локальный указатель: новая запись препятствия.
	idRoutingObstacle *obstacle;

	// [EN] No AAS file: cannot add obstacle. / [RU] Нет AAS-файла: нельзя добавить препятствие.
	if ( !file ) {
		// [EN] Return invalid handle. / [RU] Вернуть неверный хэндл.
		return -1;
	}

	// [EN] Allocate obstacle record. / [RU] Выделить запись препятствия.
	obstacle = new idRoutingObstacle;
	// [EN] Convert lower obstacle bound into AAS coordinates. / [RU] Перевести нижнюю границу препятствия в координаты AAS.
	obstacle->bounds[0] = bounds[0] - file->GetSettings().boundingBoxes[0][1];
	// [EN] Convert upper obstacle bound into AAS coordinates. / [RU] Перевести верхнюю границу препятствия в координаты AAS.
	obstacle->bounds[1] = bounds[1] - file->GetSettings().boundingBoxes[0][0];
	// [EN] Collect all portal/area leaves intersecting obstacle bounds. / [RU] Собрать все листья-порталы/области, пересекающие bounds препятствия.
	GetBoundsAreas_r( 1, obstacle->bounds, obstacle->areas );
	// [EN] Apply obstacle state with enable=true (stock inverted-looking call; see SetObstacleState notes). / [RU] Применить состояние препятствия с enable=true (инвертированный вызов оригинала; см. SetObstacleState).
	SetObstacleState( obstacle, true );

	// [EN] Append obstacle to owned list. / [RU] Добавить препятствие в принадлежащий список.
	obstacleList.Append( obstacle );
	// [EN] Return index of appended obstacle as handle. / [RU] Вернуть индекс добавленного препятствия как хэндл.
	return obstacleList.Num() - 1;
}

/*
============
idAASLocal::RemoveObstacle
============
*/
/*
============
[EN] idAASLocal::RemoveObstacle: removes dynamic obstacle by handle. Returns
     if no AAS file; validates handle in [0, obstacleList.Num()); calls
     SetObstacleState(obstacle, false) (stock inverted-looking call), deletes
     obstacle object and removes its slot (indices of later handles shift).
     Intended to re-allow AI routes occupied by removed blocker.
[RU] idAASLocal::RemoveObstacle: удаляет динамическое препятствие по хэндлу.
     Выходит без AAS-файла; проверяет handle в [0, obstacleList.Num());
     вызывает SetObstacleState(obstacle, false) (инвертированный вызов
     оригинала), удаляет объект и убирает слот (хэндлы следующих сдвигаются).
     Должно снова разрешать маршруты ИИ через освободившееся место.
@param handle [EN] Obstacle handle / [RU] Хэндл препятствия
============
*/
void idAASLocal::RemoveObstacle( const aasHandle_t handle ) {
	// [EN] No AAS file loaded? / [RU] AAS-файл не загружен?
	if ( !file ) {
		// [EN] Nothing to remove. / [RU] Нечего удалять.
		return;
	}
	// [EN] Handle within stored obstacle range? / [RU] Хэндл в диапазоне списка препятствий?
	if ( ( handle >= 0 ) && ( handle < obstacleList.Num() ) ) {
		// [EN] Update obstacle state with enable=false (stock inverted-looking call). / [RU] Обновить состояние препятствия с enable=false (инвертированный вызов оригинала).
		SetObstacleState( obstacleList[handle], false );

		// [EN] Delete obstacle object. / [RU] Удалить объект препятствия.
		delete obstacleList[handle];
		// [EN] Remove handle slot from list. / [RU] Убрать слот хэндла из списка.
		obstacleList.RemoveIndex( handle );
	}
}

/*
============
idAASLocal::RemoveAllObstacles
============
*/
/*
============
[EN] idAASLocal::RemoveAllObstacles: removes all dynamic obstacles. If no
     AAS file returns. Loops obstacleList calling SetObstacleState(obstacle,
     false) for each, deletes every obstacle object, then clears the list.
     Called on map reset/unload; intended to clear AI route blocking.
[RU] idAASLocal::RemoveAllObstacles: удаляет все динамические препятствия. Без
     AAS-файла выходит. Для каждого препятствия вызывает SetObstacleState(...,
     false), удаляет объект и очищает список. Вызывается при сбросе/выгрузке
     карты; должен снимать блокировку маршрутов ИИ.
============
*/
void idAASLocal::RemoveAllObstacles( void ) {
	// [EN] Local int: obstacle list loop index. / [RU] Локальный int: индекс цикла по препятствиям.
	int i;

	// [EN] No AAS file loaded? / [RU] AAS-файл не загружен?
	if ( !file ) {
		// [EN] Nothing to clear. / [RU] Нечего очищать.
		return;
	}

	// [EN] Loop over all obstacles. / [RU] Цикл по всем препятствиям.
	for ( i = 0; i < obstacleList.Num(); i++ ) {
		// [EN] Update obstacle state with enable=false. / [RU] Обновить состояние препятствия с enable=false.
		SetObstacleState( obstacleList[i], false );
		// [EN] Delete obstacle object. / [RU] Удалить объект препятствия.
		delete obstacleList[i];
	}
	// [EN] Clear obstacle list after deleting all entries. / [RU] Очистить список препятствий после удаления всех элементов.
	obstacleList.Clear();
}

/*
============
idAASLocal::LinkCache

  link the cache in the cache list sorted from oldest to newest cache
============
*/
/*
============
[EN] idAASLocal::LinkCache: inserts/moves a routing cache to newest end of
     LRU/time list. Existing comment above translated: "link the cache in the
     cache list sorted from oldest to newest cache". If cache already linked
     (time_next/time_prev set or it is cacheListStart) unlinks it first.
     Adds cache->Size() to totalCacheMemory, sets time_next=NULL and
     time_prev=cacheListEnd, links old end's time_next to cache, updates
     cacheListEnd and sets cacheListStart if list was empty. Used whenever a
     cache is accessed/created so oldest unused caches are evicted first.
[RU] idAASLocal::LinkCache: вставляет/перемещает кэш в самый новый конец
     LRU/временного списка. Перевод комментария выше: «связать кэш в списке,
     отсортированном от самого старого к новому». Если кэш уже связан
     (time_next/time_prev заданы или это cacheListStart) — сначала отвязать.
     Добавляет cache->Size() к totalCacheMemory, ставит time_next=NULL,
     time_prev=cacheListEnd, связывает time_next старого конца с кэшем,
     обновляет cacheListEnd и при пустом списке cacheListStart. Вызывается при
     доступе/создании кэша, чтобы первыми вытеснялись давно не использованные.
@param cache [EN] Routing cache to link / [RU] Кэш маршрутизации для связи
============
*/
void idAASLocal::LinkCache( idRoutingCache *cache ) const {

	// if the cache is already linked
	// [EN] Existing comment "if the cache is already linked" translated: check time pointers or list head. / [RU] Перевод комментария «if the cache is already linked»: проверить временные указатели или голову списка.
	if ( cache->time_next || cache->time_prev || cacheListStart == cache ) {
		// [EN] Remove from current list position first. / [RU] Сначала убрать из текущей позиции списка.
		UnlinkCache( cache );
	}

	// [EN] Account cache memory after linking. / [RU] Учесть память кэша при добавлении.
	totalCacheMemory += cache->Size();

	// add cache to the end of the list
	// [EN] Existing comment "add cache to the end of the list" translated: cache becomes newest, no next. / [RU] Перевод комментария «add cache to the end of the list»: кэш становится самым новым, next = NULL.
	cache->time_next = NULL;
	// [EN] Previous time node is current list end. / [RU] Предыдущий по времени — текущий конец списка.
	cache->time_prev = cacheListEnd;
	// [EN] Non-empty list? / [RU] Список непуст?
	if ( cacheListEnd ) {
		// [EN] Old end now points forward to new cache. / [RU] Старый конец теперь указывает на новый кэш.
		cacheListEnd->time_next = cache;
	}
	// [EN] Cache becomes new list end. / [RU] Кэш становится новым концом списка.
	cacheListEnd = cache;
	// [EN] Empty list so far? / [RU] Список был пуст?
	if ( !cacheListStart ) {
		// [EN] Cache also becomes list start. / [RU] Кэш также становится началом списка.
		cacheListStart = cache;
	}
}

/*
============
idAASLocal::UnlinkCache
============
*/
/*
============
[EN] idAASLocal::UnlinkCache: removes cache from LRU/time list and subtracts
     cache->Size() from totalCacheMemory. Fixes neighbors: if time_next exists
     its time_prev points to cache->time_prev else cacheListEnd moves back;
     if time_prev exists its time_next points to cache->time_next else
     cacheListStart moves forward; finally clears cache's time_next/time_prev.
     Used before eviction/deletion/re-linking.
[RU] idAASLocal::UnlinkCache: убирает кэш из LRU/временного списка и вычитает
     cache->Size() из totalCacheMemory. Правятся соседи: если есть time_next,
     его time_prev = cache->time_prev, иначе cacheListEnd сдвигается назад;
     если есть time_prev, его time_next = cache->time_next, иначе
     cacheListStart сдвигается вперёд; в конце time_next/time_prev обнуляются.
     Используется перед вытеснением/удалением/перепривязкой.
@param cache [EN] Cache to unlink / [RU] Кэш для отвязки
============
*/
void idAASLocal::UnlinkCache( idRoutingCache *cache ) const {

	// [EN] Subtract cache memory from total. / [RU] Вычесть память кэша из общей.
	totalCacheMemory -= cache->Size();

	// unlink the cache
	// [EN] Existing comment "unlink the cache" translated: fix next node or tail pointer. / [RU] Перевод комментария «unlink the cache»: поправить следующий узел или хвост списка.
	if ( cache->time_next ) {
		// [EN] Next node's prev skips cache. / [RU] Предыдущий у следующего узла минует кэш.
		cache->time_next->time_prev = cache->time_prev;
	// [EN] Cache was tail. / [RU] Кэш был хвостом.
	} else {
		// [EN] Move tail back to cache's previous. / [RU] Сдвинуть хвост к предыдущему кэшу.
		cacheListEnd = cache->time_prev;
	}
	// [EN] Previous node exists? / [RU] Предыдущий узел есть?
	if ( cache->time_prev ) {
		// [EN] Previous node's next skips cache. / [RU] Следующий у предыдущего узла минует кэш.
		cache->time_prev->time_next = cache->time_next;
	// [EN] Cache was head. / [RU] Кэш был головой.
	} else {
		// [EN] Move head forward. / [RU] Сдвинуть голову вперёд.
		cacheListStart = cache->time_next;
	}
	// [EN] Clear cache's time links. / [RU] Очистить временные связи кэша.
	cache->time_next = cache->time_prev = NULL;
}

/*
============
idAASLocal::DeleteOldestCache
============
*/
/*
============
[EN] idAASLocal::DeleteOldestCache: evicts least-recently-used cache (head
     cacheListStart) when memory cap exceeded. Asserts list non-empty; unlinks
     oldest from time list; then unlinks it from its primary area/portal chain:
     if cache->next exists its prev = cache->prev; if cache->prev exists its
     next = cache->next; otherwise cache is chain head — replace areaCacheIndex
     slot (for CACHETYPE_AREA, using ClusterAreaNum) or portalCacheIndex[areaNum]
     (for CACHETYPE_PORTAL) with cache->next; finally deletes cache. Only
     affects routing memory/performance, not correctness.
[RU] idAASLocal::DeleteOldestCache: вытесняет самый старый (LRU) кэш
     (cacheListStart) при превышении лимита памяти. Проверяет непустоту списка;
     отвязывает от временного списка; затем убирает из основной цепочки
     области/портала: если cache->next есть — его prev = cache->prev; если
     cache->prev есть — его next = cache->next; иначе кэш был головой цепочки —
     заменяет слот areaCacheIndex (для CACHETYPE_AREA через ClusterAreaNum) или
     portalCacheIndex[areaNum] (для CACHETYPE_PORTAL) на cache->next; затем
     удаляет кэш. Влияет только на память/производительность маршрутизации.
============
*/
void idAASLocal::DeleteOldestCache( void ) const {
	// [EN] Local pointer: cache being evicted. / [RU] Локальный указатель: вытесняемый кэш.
	idRoutingCache *cache;

	// [EN] Time list must be non-empty. / [RU] Временной список должен быть непуст.
	assert( cacheListStart );

	// unlink the oldest cache
	// [EN] Existing comment "unlink the oldest cache" translated: it is list head. / [RU] Перевод комментария «unlink the oldest cache»: это голова списка.
	cache = cacheListStart;
	// [EN] Remove it from LRU list and memory accounting. / [RU] Убрать из LRU-списка и учёта памяти.
	UnlinkCache( cache );

	// unlink the oldest cache from the area or portal cache index
	// [EN] Existing comment "unlink the oldest cache from the area or portal cache index" translated: fix next node's prev pointer if any. / [RU] Перевод комментария «unlink the oldest cache from the area or portal cache index»: поправить prev следующего узла, если он есть.
	if ( cache->next ) {
		// [EN] Next cache skips evicted one backwards. / [RU] Следующий кэш пропускает удалённый назад.
		cache->next->prev = cache->prev;
	}
	// [EN] Previous cache exists? / [RU] Предыдущий кэш есть?
	if ( cache->prev ) {
		// [EN] Previous cache skips evicted one forwards. / [RU] Предыдущий кэш пропускает удалённый вперёд.
		cache->prev->next = cache->next;
	}
	// [EN] No previous: cache was chain head in area cache index. / [RU] Предыдущего нет: кэш был головой в индексе кэшей областей.
	else if ( cache->type == CACHETYPE_AREA ) {
		// [EN] Update area cache slot for its cluster/area to next cache. / [RU] Обновить слот кэша области кластера на следующий кэш.
		areaCacheIndex[cache->cluster][ClusterAreaNum( cache->cluster, cache->areaNum )] = cache->next;
	}
	// [EN] Or cache was head in portal cache index. / [RU] Или кэш был головой в индексе портальных кэшей.
	else if ( cache->type == CACHETYPE_PORTAL ) {
		// [EN] Update portal cache head for its area to next cache. / [RU] Обновить голову портального кэша области на следующий кэш.
		portalCacheIndex[cache->areaNum] = cache->next;
	}

	// [EN] Delete evicted cache object/arrays. / [RU] Удалить объект/массивы вытесненного кэша.
	delete cache;
}

/*
============
idAASLocal::GetAreaReachability
============
*/
/*
============
[EN] idAASLocal::GetAreaReachability: returns the reachability link with
     ordinal reachabilityNum in areaNum's outgoing reach list (0-based).
     Walks area.reach chain decrementing counter until negative then returns
     link; returns NULL if index out of range. Maps saved cache byte indices
     back to actual reachability objects during route queries.
[RU] idAASLocal::GetAreaReachability: возвращает связь достижимости с
     порядковым номером reachabilityNum в списке исходящих связей области
     (с 0). Идёт по цепочке area.reach, уменьшая счётчик до отрицательного и
     возвращая связь; NULL при выходе за диапазон. Переводит сохранённые
     байтовые индексы кэша в реальные объекты связей при запросах маршрута.
@param areaNum [EN] Area number / [RU] Номер области
@param reachabilityNum [EN] 0-based outgoing link index / [RU] Индекс исходящей связи с 0
@return [EN] Reachability pointer or NULL / [RU] Указатель связи или NULL
============
*/
idReachability *idAASLocal::GetAreaReachability( int areaNum, int reachabilityNum ) const {
	// [EN] Local pointer: iterated reachability. / [RU] Локальный указатель: перебираемая связь.
	idReachability *reach;

	// [EN] Walk outgoing reachabilities of area. / [RU] Пройти исходящие связи области.
	for ( reach = file->GetArea( areaNum ).reach; reach; reach = reach->next ) {
		// [EN] Countdown index; past target when negative. / [RU] Уменьшить индекс; отрицательный означает выход за цель.
		if ( --reachabilityNum < 0 ) {
			// [EN] Return matching reachability. / [RU] Вернуть нужную связь.
			return reach;
		}
	}
	// [EN] Index not found: return NULL. / [RU] Индекс не найден: вернуть NULL.
	return NULL;
}

/*
============
idAASLocal::ClusterAreaNum
============
*/
/*
============
[EN] idAASLocal::ClusterAreaNum: maps global areaNum to its local index
     within clusterNum for cache indexing. If area belongs to a positive
     cluster (normal area) returns area.clusterAreaNum. If area is a cluster
     portal (cluster <= 0), chooses portal side: side = (portal.clusters[0]
     != clusterNum) ? 1 : 0 and returns portal.clusterAreaNum[side], i.e.
     local index of that portal area on the side of clusterNum. Used by all
     cache lookups/updates.
[RU] idAASLocal::ClusterAreaNum: переводит глобальный areaNum в локальный
     индекс внутри clusterNum для индексации кэша. Для обычной области
     (положительный cluster) возвращает area.clusterAreaNum. Для области-
     портала (cluster <= 0) выбирает сторону портала: side = (portal.
     clusters[0] != clusterNum) ? 1 : 0 и возвращает portal.clusterAreaNum[side]
     — локальный индекс портала со стороны clusterNum. Используется во всех
     поисках/обновлениях кэша.
@param clusterNum [EN] Cluster number / [RU] Номер кластера
@param areaNum [EN] Global area number / [RU] Глобальный номер области
@return [EN] Local area index inside cluster / [RU] Локальный индекс области в кластере
============
*/
ID_INLINE int idAASLocal::ClusterAreaNum( int clusterNum, int areaNum ) const {
	// [EN] Local ints: portal side index and area's cluster number. / [RU] Локальные int: сторона портала и номер кластера области.
	int side, areaCluster;

	// [EN] Get cluster number of area. / [RU] Получить номер кластера области.
	areaCluster = file->GetArea( areaNum ).cluster;
	// [EN] Normal (non-portal) area cluster? / [RU] Обычный (не портал) кластер области?
	if ( areaCluster > 0 ) {
		// [EN] Return area's stored local index in its cluster. / [RU] Вернуть сохранённый локальный индекс области в кластере.
		return file->GetArea( areaNum ).clusterAreaNum;
	}
	// [EN] Area is a portal: select side matching requested cluster. / [RU] Область — портал: выбрать сторону нужного кластера.
	else {
		// [EN] Side 1 unless portal's clusters[0] equals clusterNum (then 0). / [RU] Сторона 1, если clusters[0] портала не равен clusterNum (тогда 0).
		side = file->GetPortal( -areaCluster ).clusters[0] != clusterNum;
		// [EN] Return portal's local area index for that side. / [RU] Вернуть локальный индекс области портала для этой стороны.
		return file->GetPortal( -areaCluster ).clusterAreaNum[side];
	}
}

/*
============
idAASLocal::UpdateAreaRoutingCache
============
*/
/*
============
[EN] idAASLocal::UpdateAreaRoutingCache: recomputes an area cache's
     travelTimes/reachabilities using Dijkstra-like propagation over reversed
     reachability edges. numReachableAreas = cluster.numReachableAreas;
     clusterAreaNum = local index of cache start area (areaCache->areaNum);
     returns if out of range. Initializes start area travel time to
     startTravelTime, badTravelFlags = ~travelFlags mask, zero
     startAreaTravelTimes local array; sets up single initial idRoutingUpdate
     in areaUpdate[clusterAreaNum] (areaNum, areaTravelTimes=&start array,
     tmpTravelTime=startTravelTime, linked as update list head/tail). While
     update list non-empty: pop head curUpdate, clear isInList, iterate
     area.rev_reach with index i; skip links whose travelType intersects
     badTravelFlags; nextAreaNum = reach->fromAreaNum; skip if nextArea
     travelFlags bad; skip if nextArea cluster >0 and differs from cache
     cluster (but allow portal areas cluster<=0 to flood across); compute
     clusterAreaNum of nextArea and skip if out of range; t = accumulated
     tmpTravelTime + areaTravelTimes[i] + reach->travelTime; if next area not
     yet reached or t is smaller, store travelTimes[clusterAreaNum]=t,
     reachabilities[clusterAreaNum]=reach->number (reversed reachability index
     needed to enter destination), fill/update areaUpdate entry with next area,
     time, areaTravelTimes pointer, add LEDGE_TRAVELTIME_PANALTY to
     tmpTravelTime if flying disallowed and nextArea has AREA_LEDGE, then
     append entry to BFS/priority update list if not already in it.
     Fills cache with travel times and links from all cluster areas to start.
[RU] idAASLocal::UpdateAreaRoutingCache: пересчитывает travelTimes/
     reachabilities кэша области алгоритмом в стиле Дейкстры по обратным
     связям достижимости. numReachableAreas = cluster.numReachableAreas;
     clusterAreaNum = локальный индекс стартовой области кэша
     (areaCache->areaNum); выход при выходе за диапазон. Ставит стартовому
     времени startTravelTime, badTravelFlags = ~travelFlags, обнуляет
     локальный массив startAreaTravelTimes; создаёт единственный
     idRoutingUpdate в areaUpdate[clusterAreaNum] (areaNum, areaTravelTimes=
     &start, tmpTravelTime=startTravelTime, голова/хвост списка обновлений).
     Пока список не пуст: извлечь голову curUpdate, сбросить isInList, пройти
     area.rev_reach с индексом i; пропустить связи с travelType & badTravel
     Flags; nextAreaNum = reach->fromAreaNum; пропустить при плохих
     travelFlags nextArea; пропустить если cluster nextArea >0 и не равен
     кластеру кэша (порталы cluster<=0 разрешены); вычислить clusterAreaNum и
     пропустить вне диапазона; t = tmpTravelTime + areaTravelTimes[i] +
     reach->travelTime; если область ещё не достигнута или t меньше:
     сохранить travelTimes[clusterAreaNum]=t,
     reachabilities[clusterAreaNum]=reach->number (индекс обратной связи для
     входа в целевую область), заполнить/обновить запись areaUpdate (следующая
     область, время, указатель areaTravelTimes), добавить
     LEDGE_TRAVELTIME_PANALTY при запрете полёта и флаге AREA_LEDGE, затем
     добавить элемент в список обновлений, если его там нет. Заполняет кэш
     временами/ссылками от всех областей кластера к стартовой.
@param areaCache [EN] Area routing cache to recompute / [RU] Кэш маршрутов области для пересчёта
============
*/
void idAASLocal::UpdateAreaRoutingCache( idRoutingCache *areaCache ) const {
	// [EN] Local ints: loop index, next area/cluster ids, bad flags mask, local index, reachable count. / [RU] Локальные int: индекс, id следующей области/кластера, маска плохих флагов, локальный индекс, число достижимых.
	int i, nextAreaNum, cluster, badTravelFlags, clusterAreaNum, numReachableAreas;
	// [EN] Local ushort: candidate travel time and start area's zero travel-time row. / [RU] Локальные ushort: кандидат времени и нулевая строка времён стартовой области.
	unsigned short t, startAreaTravelTimes[MAX_REACH_PER_AREA];
	// [EN] Local pointers: update list head/tail, current and next update items. / [RU] Локальные указатели: голова/хвост списка, текущий и следующий элементы.
	idRoutingUpdate *updateListStart, *updateListEnd, *curUpdate, *nextUpdate;
	// [EN] Local pointer: iterated reversed reachability. / [RU] Локальный указатель: перебираемая обратная связь.
	idReachability *reach;
	// [EN] Local pointer: area reached by link. / [RU] Локальный указатель: область, достигаемая связью.
	const aasArea_t *nextArea;

	// number of reachability areas within this cluster
	// [EN] Existing comment "number of reachability areas within this cluster" translated: read cluster reachable area count. / [RU] Перевод комментария «number of reachability areas within this cluster»: прочитать число достижимых областей кластера.
	numReachableAreas = file->GetCluster( areaCache->cluster ).numReachableAreas;

	// number of the start area within the cluster
	// [EN] Existing comment "number of the start area within the cluster" translated: local index of cache start area. / [RU] Перевод комментария «number of the start area within the cluster»: локальный индекс стартовой области кэша.
	clusterAreaNum = ClusterAreaNum( areaCache->cluster, areaCache->areaNum );
	// [EN] Start area outside reachable set? / [RU] Стартовая область вне достижимого набора?
	if ( clusterAreaNum >= numReachableAreas ) {
		// [EN] Cannot build cache: return. / [RU] Кэш построить нельзя: выйти.
		return;
	}

	// [EN] Initial cost to start area = startTravelTime. / [RU] Начальная стоимость до стартовой области = startTravelTime.
	areaCache->travelTimes[clusterAreaNum] = areaCache->startTravelTime;
	// [EN] Invert travel flags: bits set mean disallowed travel types. / [RU] Инвертировать флаги движения: установленные биты запрещены.
	badTravelFlags = ~areaCache->travelFlags;
	// [EN] Zero start area's internal travel-time row. / [RU] Обнулить строку внутренних времён стартовой области.
	memset( startAreaTravelTimes, 0, sizeof( startAreaTravelTimes ) );

	// initialize first update
	// [EN] Existing comment "initialize first update" translated: use areaUpdate slot for start area as initial update. / [RU] Перевод комментария «initialize first update»: использовать слот areaUpdate стартовой области как начальное обновление.
	curUpdate = &areaUpdate[clusterAreaNum];
	// [EN] Starting update represents cache's start area. / [RU] Начальный элемент представляет стартовую область кэша.
	curUpdate->areaNum = areaCache->areaNum;
	// [EN] Start area has zero internal travel-time row. / [RU] У стартовой области нулевая строка внутренних времён.
	curUpdate->areaTravelTimes = startAreaTravelTimes;
	// [EN] Initial accumulated travel time = startTravelTime. / [RU] Начальное накопленное время = startTravelTime.
	curUpdate->tmpTravelTime = areaCache->startTravelTime;
	// [EN] No next item in list. / [RU] Следующего элемента в списке нет.
	curUpdate->next = NULL;
	// [EN] No previous item in list. / [RU] Предыдущего элемента в списке нет.
	curUpdate->prev = NULL;
	// [EN] List head is start update. / [RU] Голова списка — начальный элемент.
	updateListStart = curUpdate;
	// [EN] List tail is start update. / [RU] Хвост списка — начальный элемент.
	updateListEnd = curUpdate;

	// while there are updates in the list
	// [EN] Existing comment "while there are updates in the list" translated: process pending routing relaxations. / [RU] Перевод комментария «while there are updates in the list»: обрабатывать отложенные релаксации маршрутов.
	while( updateListStart ) {

		// [EN] Pop current update from list head. / [RU] Извлечь текущий элемент из головы списка.
		curUpdate = updateListStart;
		// [EN] Has next node? / [RU] Есть следующий узел?
		if ( curUpdate->next ) {
			// [EN] Next node's prev becomes NULL (new head). / [RU] Prev следующего узла становится NULL (новая голова).
			curUpdate->next->prev = NULL;
		}
		// [EN] It was the only/tail node. / [RU] Это был единственный/хвостовой узел.
		else {
			// [EN] List becomes empty at tail. / [RU] Хвост списка становится пустым.
			updateListEnd = NULL;
		}
		// [EN] Advance list head to next node. / [RU] Сдвинуть голову списка на следующий узел.
		updateListStart = curUpdate->next;

		// [EN] Current update no longer in list. / [RU] Текущий элемент больше не в списке.
		curUpdate->isInList = false;

		// [EN] Iterate reversed reachabilities (incoming links to current area) with index i. / [RU] Перебрать обратные связи (входящие в текущую область) с индексом i.
		for ( i = 0, reach = file->GetArea( curUpdate->areaNum ).rev_reach; reach; reach = reach->rev_next, i++ ) {

			// if the reachability uses an undesired travel type
			// [EN] Existing comment "if the reachability uses an undesired travel type" translated: link requires forbidden flag. / [RU] Перевод комментария «if the reachability uses an undesired travel type»: связь требует запрещённый флаг.
			if ( reach->travelType & badTravelFlags ) {
				// [EN] Skip forbidden reachability. / [RU] Пропустить запрещённую связь.
				continue;
			}

			// next area the reversed reachability leads to
			// [EN] Existing comment "next area the reversed reachability leads to" translated: source area of incoming link. / [RU] Перевод комментария «next area the reversed reachability leads to»: исходная область входящей связи.
			nextAreaNum = reach->fromAreaNum;
			// [EN] Get next area record. / [RU] Получить запись следующей области.
			nextArea = &file->GetArea( nextAreaNum );

			// if traveling through the next area requires an undesired travel flag
			// [EN] Existing comment "if traveling through the next area requires an undesired travel flag" translated: skip areas with forbidden flags. / [RU] Перевод комментария «if traveling through the next area requires an undesired travel flag»: пропустить области с запрещёнными флагами.
			if ( nextArea->travelFlags & badTravelFlags ) {
				// [EN] Skip forbidden next area. / [RU] Пропустить запрещённую следующую область.
				continue;
			}

			// get the cluster number of the area
			// [EN] Existing comment "get the cluster number of the area" translated: cluster of next area. / [RU] Перевод комментария «get the cluster number of the area»: кластер следующей области.
			cluster = nextArea->cluster;
			// don't leave the cluster, however do flood into cluster portals
			// [EN] Existing comment above translated: do not leave the cluster, but allow flooding into cluster portals (cluster <= 0). / [RU] Перевод комментария выше: не выходить из кластера, но пускать распространение в порталы кластера (cluster <= 0).
			if ( cluster > 0 && cluster != areaCache->cluster ) {
				// [EN] Skip area from another cluster. / [RU] Пропустить область другого кластера.
				continue;
			}

			// get the number of the area in the cluster
			// [EN] Existing comment "get the number of the area in the cluster" translated: local index of next area in cache cluster. / [RU] Перевод комментария «get the number of the area in the cluster»: локальный индекс следующей области в кластере кэша.
			clusterAreaNum = ClusterAreaNum( areaCache->cluster, nextAreaNum );
			// [EN] Local index outside reachable area count? / [RU] Локальный индекс вне числа достижимых областей?
			if ( clusterAreaNum >= numReachableAreas ) {
				// [EN] Existing inline comment "should never happen" translated: skip; unexpected out-of-range index. / [RU] Перевод встроенного комментария «should never happen»: пропустить; неожиданный индекс вне диапазона.
				continue;	// should never happen
			}

			// [EN] Debug assert cache has slot for local area index. / [RU] Проверить, что в кэше есть слот для локального индекса.
			assert( clusterAreaNum < areaCache->size );

			// time already travelled plus the traveltime through the current area
			// plus the travel time of the reachability towards the next area
			// [EN] Existing comments above translated: total time = traveled so far + time across current area + reachability link time. / [RU] Перевод комментариев выше: суммарное время = пройденное + время по текущей области + время связи.
			t = curUpdate->tmpTravelTime + curUpdate->areaTravelTimes[i] + reach->travelTime;

			// [EN] Next area unreached (0) or new time improves it? / [RU] Следующая область не достигнута (0) или новое время лучше?
			if ( !areaCache->travelTimes[clusterAreaNum] || t < areaCache->travelTimes[clusterAreaNum] ) {

				// [EN] Record best travel time to next area. / [RU] Записать лучшее время пути до следующей области.
				areaCache->travelTimes[clusterAreaNum] = t;
				// [EN] Record reversed reachability index; existing inline comment "reversed reachability used to get into this area" translated: route link to enter area from next area. / [RU] Записать индекс обратной связи; перевод встроенного комментария «reversed reachability used to get into this area»: связь для входа в область со следующей.
				areaCache->reachabilities[clusterAreaNum] = reach->number; // reversed reachability used to get into this area
				// [EN] Get reusable update slot for next area's local index. / [RU] Взять слот обновления для локального индекса следующей области.
				nextUpdate = &areaUpdate[clusterAreaNum];
				// [EN] Update targets next area. / [RU] Обновление относится к следующей области.
				nextUpdate->areaNum = nextAreaNum;
				// [EN] Store new accumulated travel time. / [RU] Сохранить новое накопленное время.
				nextUpdate->tmpTravelTime = t;
				// [EN] Use reachability's precomputed internal area travel-time row. / [RU] Использовать предрасчитанную строку времён области у связи.
				nextUpdate->areaTravelTimes = reach->areaTravelTimes;

				// if we are not allowed to fly
				// [EN] Existing comment "if we are not allowed to fly" translated: apply ground ledge penalty when TFL_FLY forbidden. / [RU] Перевод комментария «if we are not allowed to fly»: применить штраф обрывов, если TFL_FLY запрещён.
				if ( badTravelFlags & TFL_FLY ) {
					// avoid areas near ledges
					// [EN] Existing comment "avoid areas near ledges" translated: next area flagged AREA_LEDGE? / [RU] Перевод комментария «avoid areas near ledges»: у следующей области флаг AREA_LEDGE?
					if ( file->GetArea( nextAreaNum ).flags & AREA_LEDGE ) {
						// [EN] Add ledge penalty to update's temporary travel time. / [RU] Добавить штраф обрыва к временному времени обновления.
						nextUpdate->tmpTravelTime += LEDGE_TRAVELTIME_PANALTY;
					}
				}

				// [EN] Update entry not yet in pending list? / [RU] Элемент ещё не в списке ожидания?
				if ( !nextUpdate->isInList ) {
					// [EN] No next node (will be appended). / [RU] Следующего узла нет (будет добавлен в хвост).
					nextUpdate->next = NULL;
					// [EN] Link previous to current list tail. / [RU] Связать предыдущий с текущим хвостом.
					nextUpdate->prev = updateListEnd;
					// [EN] Non-empty list? / [RU] Список непуст?
					if ( updateListEnd ) {
						// [EN] Tail now points to nextUpdate. / [RU] Хвост теперь указывает на nextUpdate.
						updateListEnd->next = nextUpdate;
					}
					// [EN] List was empty. / [RU] Список был пуст.
					else {
						// [EN] nextUpdate becomes list head too. / [RU] nextUpdate становится и головой списка.
						updateListStart = nextUpdate;
					}
					// [EN] nextUpdate becomes new tail. / [RU] nextUpdate становится новым хвостом.
					updateListEnd = nextUpdate;
					// [EN] Mark update as queued in list. / [RU] Пометить элемент как находящийся в списке.
					nextUpdate->isInList = true;
				}
			}
		}
	}
}

/*
============
idAASLocal::GetAreaRoutingCache
============
*/
/*
============
[EN] idAASLocal::GetAreaRoutingCache: returns cached intra-cluster routing
     table for (clusterNum, areaNum, travelFlags), creating it on miss.
     clusterAreaNum = ClusterAreaNum(clusterNum, areaNum); clusterCache =
     areaCacheIndex[clusterNum][clusterAreaNum]; scans clusterCache chain for
     cache with same travelFlags. If not found: allocates idRoutingCache with
     size=cluster.numReachableAreas, sets type=CACHETYPE_AREA, cluster, areaNum,
     startTravelTime=1, travelFlags, prev=NULL, next=clusterCache; links old
     head's prev; stores as new head in areaCacheIndex; fills it via
     UpdateAreaRoutingCache. Calls LinkCache(cache) to refresh LRU position and
     returns it. Core route lookup acceleration for AI.
[RU] idAASLocal::GetAreaRoutingCache: возвращает кэшированную таблицу
     маршрутов внутри кластера для (clusterNum, areaNum, travelFlags), создавая
     её при промахе. clusterAreaNum = ClusterAreaNum(clusterNum, areaNum);
     clusterCache = areaCacheIndex[clusterNum][clusterAreaNum]; ищет в цепочке
     clusterCache кэш с теми же travelFlags. Если нет: выделяет idRoutingCache
     размером cluster.numReachableAreas, ставит type=CACHETYPE_AREA, cluster,
     areaNum, startTravelTime=1, travelFlags, prev=NULL, next=clusterCache;
     правит prev старой головы; сохраняет новой головой в areaCacheIndex;
     заполняет через UpdateAreaRoutingCache. Вызывает LinkCache(cache) для
     обновления LRU и возвращает его. Ускоряет запросы маршрутов ИИ.
@param clusterNum [EN] Cluster number / [RU] Номер кластера
@param areaNum [EN] Destination area number / [RU] Номер целевой области
@param travelFlags [EN] Allowed travel flags / [RU] Разрешённые флаги движения
@return [EN] Cache pointer / [RU] Указатель на кэш
============
*/
idRoutingCache *idAASLocal::GetAreaRoutingCache( int clusterNum, int areaNum, int travelFlags ) const {
	// [EN] Local int: local area index within cluster. / [RU] Локальный int: индекс области внутри кластера.
	int clusterAreaNum;
	// [EN] Local pointers: found/created cache and chain head. / [RU] Локальные указатели: найденный/созданный кэш и голова цепочки.
	idRoutingCache *cache, *clusterCache;

	// number of the area in the cluster
	// [EN] Existing comment "number of the area in the cluster" translated: compute local index of area in cluster. / [RU] Перевод комментария «number of the area in the cluster»: вычислить локальный индекс области в кластере.
	clusterAreaNum = ClusterAreaNum( clusterNum, areaNum );
	// pointer to the cache for the area in the cluster
	// [EN] Existing comment "pointer to the cache for the area in the cluster" translated: get chain head for that area slot. / [RU] Перевод комментария «pointer to the cache for the area in the cluster»: получить голову цепочки слота области.
	clusterCache = areaCacheIndex[clusterNum][clusterAreaNum];
	// check if cache without undesired travel flags already exists
	// [EN] Existing comment "check if cache without undesired travel flags already exists" translated: search chain for matching travelFlags. / [RU] Перевод комментария «check if cache without undesired travel flags already exists»: искать в цепочке кэш с теми же travelFlags.
	for ( cache = clusterCache; cache; cache = cache->next ) {
		// [EN] Cache computed for exact same travel flags? / [RU] Кэш посчитан для тех же флагов движения?
		if ( cache->travelFlags == travelFlags ) {
			// [EN] Found matching cache; stop search. / [RU] Найден подходящий кэш; прекратить поиск.
			break;
		}
	}
	// if no cache found
	// [EN] Existing comment "if no cache found" translated: cache miss, create new cache. / [RU] Перевод комментария «if no cache found»: промах, создать новый кэш.
	if ( !cache ) {
		// [EN] Allocate cache sized to cluster reachable areas. / [RU] Выделить кэш размером с достижимые области кластера.
		cache = new idRoutingCache( file->GetCluster( clusterNum ).numReachableAreas );
		// [EN] Mark cache as area cache. / [RU] Пометить кэш как кэш областей.
		cache->type = CACHETYPE_AREA;
		// [EN] Store cluster number key. / [RU] Сохранить номер кластера.
		cache->cluster = clusterNum;
		// [EN] Store destination area number key. / [RU] Сохранить номер целевой области.
		cache->areaNum = areaNum;
		// [EN] Start with travel time 1 unit (nonzero base cost). / [RU] Начать с времени 1 (ненулевая базовая стоимость).
		cache->startTravelTime = 1;
		// [EN] Store travel flags key. / [RU] Сохранить ключ флагов движения.
		cache->travelFlags = travelFlags;
		// [EN] No previous cache in chain (new head). / [RU] Предыдущего кэша в цепочке нет (новая голова).
		cache->prev = NULL;
		// [EN] Old head becomes next in chain. / [RU] Старая голова становится следующей в цепочке.
		cache->next = clusterCache;
		// [EN] Old head exists? / [RU] Старая голова есть?
		if ( clusterCache ) {
			// [EN] Old head's prev points to new cache. / [RU] Prev старой головы указывает на новый кэш.
			clusterCache->prev = cache;
		}
		// [EN] Install new cache as chain head for cluster area slot. / [RU] Установить новый кэш головой цепочки слота области кластера.
		areaCacheIndex[clusterNum][clusterAreaNum] = cache;
		// [EN] Fill cache with recomputed times/reachabilities. / [RU] Заполнить кэш пересчитанными временами/связями.
		UpdateAreaRoutingCache( cache );
	}
	// [EN] Mark cache as recently used in LRU list. / [RU] Отметить кэш как недавно использованный в LRU.
	LinkCache( cache );
	// [EN] Return cached area routing table. / [RU] Вернуть кэшированную таблицу маршрутов области.
	return cache;
}

/*
============
idAASLocal::UpdatePortalRoutingCache
============
*/
/*
============
[EN] idAASLocal::UpdatePortalRoutingCache: recomputes a portal cache
     (travel times/reachabilities from portals to all goal areas across
     clusters) using iterative propagation over portal graph. Arrays:
     i/portalNum/clusterAreaNum indices, t travel time, portal/cluster records,
     area cache, update list pointers. Initializes extra update slot
     portalUpdate[numPortals] with cache's cluster, areaNum and
     startTravelTime; links it as single-element update list. While list is
     non-empty: pop head curUpdate (fix next->prev, update end/head, clear
     isInList); get cluster of curUpdate->cluster and its area routing cache
     GetAreaRoutingCache(cluster, curUpdate->areaNum, portalCache->travelFlags).
     For each portal of that cluster (via cluster->firstPortal..numPortals,
     portal index portalNum): get portal; local clusterAreaNum of portal area;
     skip if beyond reachable count; t = areaCache->travelTimes[clusterAreaNum];
     skip if 0; t += curUpdate->tmpTravelTime; if portal not reached or t
     improves: portalCache->travelTimes[portalNum]=t,
     portalCache->reachabilities[portalNum]=areaCache->reachabilities[
     clusterAreaNum], nextUpdate=portalUpdate[portalNum], choose opposite
     cluster of portal (if clusters[0]==curUpdate->cluster use clusters[1]
     else clusters[0]), set areaNum=portal->areaNum, tmpTravelTime =
     t + portal->maxAreaTravelTime (travel through portal area), append update
     to list tail if not inList. Computes costs between clusters through portals.
[RU] idAASLocal::UpdatePortalRoutingCache: пересчитывает портальный кэш (времена
     пути/связи от порталов ко всем целевым областям между кластерами)
     итеративным распространением по графу порталов. Массивы: индексы
     i/portalNum/clusterAreaNum, время t, записи portal/cluster, кэш области,
     указатели списка обновлений. Инициализирует дополнительный слот
     portalUpdate[numPortals] полями cluster, areaNum и startTravelTime кэша;
     делает его единственным элементом списка. Пока список не пуст: извлечь
     голову curUpdate (поправить next->prev, конец/голову, сбросить isInList);
     взять кластер curUpdate->cluster и кэш его области
     GetAreaRoutingCache(cluster, curUpdate->areaNum, portalCache->travelFlags).
     Для каждого портала кластера (cluster->firstPortal..numPortals, индекс
     portalNum): получить портал; локальный clusterAreaNum области портала;
     пропустить если вне достижимых; t = areaCache->travelTimes[clusterAreaNum];
     пропустить если 0; t += curUpdate->tmpTravelTime; если портал ещё не
     достигнут или t лучше: записать portalCache->travelTimes[portalNum]=t,
     portalCache->reachabilities[portalNum]=areaCache->reachabilities[
     clusterAreaNum], nextUpdate=portalUpdate[portalNum], выбрать
     противоположный кластер портала (если clusters[0]==curUpdate->cluster —
     clusters[1], иначе clusters[0]), задать areaNum=portal->areaNum,
     tmpTravelTime = t + portal->maxAreaTravelTime (проход через область
     портала), добавить элемент в хвост списка если его там нет. Считает
     стоимость прохода между кластерами через порталы.
@param portalCache [EN] Portal routing cache to recompute / [RU] Портальный кэш маршрутов для пересчёта
============
*/
void idAASLocal::UpdatePortalRoutingCache( idRoutingCache *portalCache ) const {
	// [EN] Local ints: loop index, portal number, local cluster-area index. / [RU] Локальные int: индекс, номер портала, локальный индекс области в кластере.
	int i, portalNum, clusterAreaNum;
	// [EN] Local ushort: candidate portal travel time. / [RU] Локальный ushort: кандидат времени пути до портала.
	unsigned short t;
	// [EN] Local pointer: portal record. / [RU] Локальный указатель: запись портала.
	const aasPortal_t *portal;
	// [EN] Local pointer: cluster record. / [RU] Локальный указатель: запись кластера.
	const aasCluster_t *cluster;
	// [EN] Local pointer: area routing cache for current cluster/area. / [RU] Локальный указатель: кэш маршрутов области текущего кластера.
	idRoutingCache *cache;
	// [EN] Local pointers: update list head/tail and current/next work items. / [RU] Локальные указатели: голова/хвост списка и текущий/следующий элементы.
	idRoutingUpdate *updateListStart, *updateListEnd, *curUpdate, *nextUpdate;

	// [EN] Use extra portalUpdate slot (index numPortals) as initial update. / [RU] Использовать доп. слот portalUpdate (индекс numPortals) как начальный элемент.
	curUpdate = &portalUpdate[ file->GetNumPortals() ];
	// [EN] Initial update starts in cache's cluster. / [RU] Начальный элемент стартует в кластере кэша.
	curUpdate->cluster = portalCache->cluster;
	// [EN] Initial update starts at cache's area. / [RU] Начальный элемент стартует в области кэша.
	curUpdate->areaNum = portalCache->areaNum;
	// [EN] Initial accumulated time = cache startTravelTime. / [RU] Начальное накопленное время = startTravelTime кэша.
	curUpdate->tmpTravelTime = portalCache->startTravelTime;

	//put the area to start with in the current read list
	// [EN] Existing comment "put the area to start with in the current read list" translated: initialize single-element update list with no next. / [RU] Перевод комментария «put the area to start with in the current read list»: инициализировать список из одного элемента без next.
	curUpdate->next = NULL;
	// [EN] No previous item. / [RU] Предыдущего элемента нет.
	curUpdate->prev = NULL;
	// [EN] List head = initial update. / [RU] Голова списка = начальный элемент.
	updateListStart = curUpdate;
	// [EN] List tail = initial update. / [RU] Хвост списка = начальный элемент.
	updateListEnd = curUpdate;

	// while there are updates in the current list
	// [EN] Existing comment "while there are updates in the current list" translated: process pending portal relaxations. / [RU] Перевод комментария «while there are updates in the current list»: обрабатывать отложенные релаксации порталов.
	while( updateListStart ) {

		// [EN] Pop head update. / [RU] Извлечь головной элемент.
		curUpdate = updateListStart;
		// remove the current update from the list
		// [EN] Existing comment "remove the current update from the list" translated: fix new head's prev pointer if list continues. / [RU] Перевод комментария «remove the current update from the list»: поправить prev новой головы, если список продолжается.
		if ( curUpdate->next ) {
			// [EN] New head has no previous. / [RU] У новой головы нет предыдущего.
			curUpdate->next->prev = NULL;
		}
		// [EN] Current update was last item. / [RU] Текущий элемент был последним.
		else {
			// [EN] List tail becomes empty. / [RU] Хвост списка становится пустым.
			updateListEnd = NULL;
		}
		// [EN] Advance list head to next update. / [RU] Сдвинуть голову на следующее обновление.
		updateListStart = curUpdate->next;
		// current update is removed from the list
		// [EN] Existing comment "current update is removed from the list" translated: clear in-list flag. / [RU] Перевод комментария «current update is removed from the list»: сбросить флаг нахождения в списке.
		curUpdate->isInList = false;

		// [EN] Get cluster record of current update. / [RU] Получить запись кластера текущего обновления.
		cluster = &file->GetCluster( curUpdate->cluster );
		// [EN] Get/fill area routing cache for current cluster/area/travelFlags. / [RU] Получить/построить кэш маршрутов области текущего кластера с флагами.
		cache = GetAreaRoutingCache( curUpdate->cluster, curUpdate->areaNum, portalCache->travelFlags );

		// take all portals of the cluster
		// [EN] Existing comment "take all portals of the cluster" translated: iterate portal indices of cluster. / [RU] Перевод комментария «take all portals of the cluster»: перебрать индексы порталов кластера.
		for ( i = 0; i < cluster->numPortals; i++ ) {
			// [EN] Resolve global portal number from cluster portal list. / [RU] Получить глобальный номер портала из списка кластера.
			portalNum = file->GetPortalIndex( cluster->firstPortal + i );
			// [EN] Debug assert portal fits cache size. / [RU] Проверить, что портал помещается в размер кэша.
			assert( portalNum < portalCache->size );
			// [EN] Get portal record. / [RU] Получить запись портала.
			portal = &file->GetPortal( portalNum );

			// [EN] Local cluster-area index of portal's area in current cluster. / [RU] Локальный индекс области портала в текущем кластере.
			clusterAreaNum = ClusterAreaNum( curUpdate->cluster, portal->areaNum );
			// [EN] Portal area outside reachable set of cluster? / [RU] Область портала вне достижимого набора кластера?
			if ( clusterAreaNum >= cluster->numReachableAreas ) {
				// [EN] Skip unreachable portal area. / [RU] Пропустить недостижимую область портала.
				continue;
			}

			// [EN] Travel time from current area to portal area (from area cache). / [RU] Время пути от текущей области до области портала (из кэша области).
			t = cache->travelTimes[clusterAreaNum];
			// [EN] Zero means unreachable? / [RU] Ноль означает недостижимость?
			if ( t == 0 ) {
				// [EN] Skip unreachable portal. / [RU] Пропустить недостижимый портал.
				continue;
			}
			// [EN] Add accumulated time to reach current area. / [RU] Добавить накопленное время достижения текущей области.
			t += curUpdate->tmpTravelTime;

			// [EN] Portal not yet reached or improved time? / [RU] Портал ещё не достигнут или время улучшилось?
			if ( !portalCache->travelTimes[portalNum] || t < portalCache->travelTimes[portalNum] ) {

				// [EN] Store best travel time to portal. / [RU] Сохранить лучшее время пути до портала.
				portalCache->travelTimes[portalNum] = t;
				// [EN] Store reachability index leading to portal area. / [RU] Сохранить индекс связи, ведущей в область портала.
				portalCache->reachabilities[portalNum] = cache->reachabilities[clusterAreaNum];
				// [EN] Get reusable update slot for portalNum. / [RU] Взять слот обновления для portalNum.
				nextUpdate = &portalUpdate[portalNum];
				// [EN] Is current update on portal's front cluster? / [RU] Текущее обновление в переднем кластере портала?
				if ( portal->clusters[0] == curUpdate->cluster ) {
					// [EN] Continue into back cluster (clusters[1]). / [RU] Перейти в задний кластер (clusters[1]).
					nextUpdate->cluster = portal->clusters[1];
				}
				// [EN] Otherwise current cluster is back side. / [RU] Иначе текущий кластер — задняя сторона.
				else {
					// [EN] Continue into front cluster (clusters[0]). / [RU] Перейти в передний кластер (clusters[0]).
					nextUpdate->cluster = portal->clusters[0];
				}
				// [EN] Continue routing from portal's area. / [RU] Продолжить маршрут из области портала.
				nextUpdate->areaNum = portal->areaNum;
				// add travel time through the actual portal area for the next update
				// [EN] Existing comment above translated: add travel time through portal area (maxAreaTravelTime) plus t. / [RU] Перевод комментария выше: добавить время прохода через область портала (maxAreaTravelTime) к t.
				nextUpdate->tmpTravelTime = t + portal->maxAreaTravelTime;

				// [EN] Update item not yet queued? / [RU] Элемент ещё не в очереди?
				if ( !nextUpdate->isInList ) {

					// [EN] Will append, no next node. / [RU] Будет добавлен в хвост, next = NULL.
					nextUpdate->next = NULL;
					// [EN] Previous is current list tail. / [RU] Предыдущий — текущий хвост списка.
					nextUpdate->prev = updateListEnd;
					// [EN] List non-empty? / [RU] Список непуст?
					if ( updateListEnd ) {
						// [EN] Tail links to nextUpdate. / [RU] Хвост ссылается на nextUpdate.
						updateListEnd->next = nextUpdate;
					}
					// [EN] List was empty. / [RU] Список был пуст.
					else {
						// [EN] nextUpdate becomes head. / [RU] nextUpdate становится головой.
						updateListStart = nextUpdate;
					}
					// [EN] nextUpdate becomes tail. / [RU] nextUpdate становится хвостом.
					updateListEnd = nextUpdate;
					// [EN] Mark item queued. / [RU] Пометить элемент в очереди.
					nextUpdate->isInList = true;
				}
			}
		}
	}
}

/*
============
idAASLocal::GetPortalRoutingCache
============
*/
/*
============
[EN] idAASLocal::GetPortalRoutingCache: returns cached portal routing table
     for (clusterNum, areaNum, travelFlags), building it on miss. Scans chain
     portalCacheIndex[areaNum] for cache with same travelFlags. On miss:
     allocates idRoutingCache(file->GetNumPortals()), sets type=
     CACHETYPE_PORTAL, cluster=clusterNum, areaNum, startTravelTime=1,
     travelFlags, prev=NULL, next=old head, fixes old head prev, installs as
     new head, and fills via UpdatePortalRoutingCache. Then LinkCache(cache)
     updates LRU and returns it. Used for inter-cluster routes.
[RU] idAASLocal::GetPortalRoutingCache: возвращает портальную таблицу
     маршрутов для (clusterNum, areaNum, travelFlags), строя её при промахе.
     Ищет в цепочке portalCacheIndex[areaNum] кэш с теми же travelFlags. При
     промахе: выделяет idRoutingCache(file->GetNumPortals()), ставит
     type=CACHETYPE_PORTAL, cluster=clusterNum, areaNum, startTravelTime=1,
     travelFlags, prev=NULL, next=старая голова, правит prev старой головы,
     ставит новой головой и заполняет через UpdatePortalRoutingCache. Затем
     LinkCache(cache) обновляет LRU и возвращает кэш. Для межкластерных маршрутов.
@param clusterNum [EN] Cluster number / [RU] Номер кластера
@param areaNum [EN] Goal/portal area number / [RU] Номер целевой области/портала
@param travelFlags [EN] Allowed travel flags / [RU] Разрешённые флаги движения
@return [EN] Cache pointer / [RU] Указатель на кэш
============
*/
idRoutingCache *idAASLocal::GetPortalRoutingCache( int clusterNum, int areaNum, int travelFlags ) const {
	// [EN] Local pointer: found/created portal cache. / [RU] Локальный указатель: найденный/созданный портальный кэш.
	idRoutingCache *cache;

	// check if cache without undesired travel flags already exists
	// [EN] Existing comment "check if cache without undesired travel flags already exists" translated: search portal cache chain for matching flags. / [RU] Перевод комментария «check if cache without undesired travel flags already exists»: искать в цепочке портальных кэшей совпадение флагов.
	for ( cache = portalCacheIndex[areaNum]; cache; cache = cache->next ) {
		// [EN] Same travel flags? / [RU] Те же флаги движения?
		if ( cache->travelFlags == travelFlags ) {
			// [EN] Found cache; stop scan. / [RU] Кэш найден; прекратить поиск.
			break;
		}
	}
	// if no cache found
	// [EN] Existing comment "if no cache found" translated: create new portal cache. / [RU] Перевод комментария «if no cache found»: создать новый портальный кэш.
	if ( !cache ) {
		// [EN] Allocate cache sized to all portals. / [RU] Выделить кэш размером со все порталы.
		cache = new idRoutingCache( file->GetNumPortals() );
		// [EN] Mark as portal cache type. / [RU] Пометить тип как портальный кэш.
		cache->type = CACHETYPE_PORTAL;
		// [EN] Store cluster number key. / [RU] Сохранить номер кластера.
		cache->cluster = clusterNum;
		// [EN] Store area number key. / [RU] Сохранить номер области.
		cache->areaNum = areaNum;
		// [EN] Nonzero initial travel time. / [RU] Ненулевое начальное время пути.
		cache->startTravelTime = 1;
		// [EN] Store travel flags key. / [RU] Сохранить ключ флагов движения.
		cache->travelFlags = travelFlags;
		// [EN] New head: no previous cache. / [RU] Новая голова: предыдущего кэша нет.
		cache->prev = NULL;
		// [EN] Next is old chain head. / [RU] Next — старая голова цепочки.
		cache->next = portalCacheIndex[areaNum];
		// [EN] Old head exists? / [RU] Старая голова существует?
		if ( portalCacheIndex[areaNum] ) {
			// [EN] Old head's prev points to new cache. / [RU] Prev старой головы указывает на новый кэш.
			portalCacheIndex[areaNum]->prev = cache;
		}
		// [EN] Install cache as new portal chain head for area. / [RU] Установить кэш новой головой портальной цепочки области.
		portalCacheIndex[areaNum] = cache;
		// [EN] Fill cache with recomputed portal routes. / [RU] Заполнить кэш пересчитанными портальными маршрутами.
		UpdatePortalRoutingCache( cache );
	}
	// [EN] Refresh cache position in LRU list. / [RU] Обновить позицию кэша в LRU-списке.
	LinkCache( cache );
	// [EN] Return portal routing cache. / [RU] Вернуть портальный кэш маршрутов.
	return cache;
}

/*
============
idAASLocal::RouteToGoalArea
============
*/
/*
============
[EN] idAASLocal::RouteToGoalArea: core routing query used by AI: finds route
     from start areaNum/origin to goalAreaNum with travelFlags; outputs
     travelTime (1/100 s) and first reachability link *reach; returns false
     if impossible. First sets travelTime=0,*reach=NULL; false without file;
     true if start area already goal; validates areaNum and goalAreaNum
     ranges (prints diagnostic and returns false if out of range). While
     totalCacheMemory > MAX_ROUTING_CACHE_MEMORY calls DeleteOldestCache().
     Reads clusters of source/goal areas.
     Case source area is a cluster portal (clusterNum < 0): if goal is also
     portal uses clusters[0] as assumed goal cluster; gets portal cache
     GetPortalRoutingCache(goalClusterNum, goalAreaNum, travelFlags); sets
     *reach = GetAreaReachability(areaNum, portalCache->reachabilities[
     -clusterNum]); travelTime = portalCache->travelTimes[-clusterNum] +
     AreaTravelTime(areaNum, origin, (*reach)->start); returns true.
     Otherwise initializes bestTime=0, bestReach=NULL. If goal is a portal of
     source cluster (goalClusterNum<0 and one of portal clusters equals
     source cluster) maps goalClusterNum=clusterNum. If both areas are in the
     same positive cluster: gets area cache for goal area, local index of
     start area; if reachable sets bestReach from cached reachability and
     bestTime = cache time + AreaTravelTime(start origin -> bestReach start);
     else clusterCache=NULL. If not same cluster clusterCache=NULL.
     Re-reads cluster ids; if goal is portal switches goalClusterNum to
     portal clusters[0]; gets portal cache for goal; gets source cluster
     record and local start area index; if start area not reachable returns
     false. Scans every portal of source cluster: skip if goal unreachable
     from portal (portalCache time 0); get portal area cache and skip if
     portal unreachable from source (area cache time 0); resolve reachability
     r for start area; if same-cluster clusterCache exists, checks next
     reachability from portal and skips portals whose next reachability leads
     back into same cluster/portal; total t = portal-to-goal time + source-to-
     portal time + portal->maxAreaTravelTime (using max time through portal
     area because exact entry reachability unknown, per original NOTE); if
     no bestTime or t < bestTime updates bestReach=r, bestTime=t. If no
     bestReach returns false; else outputs bestReach/travelTime and returns
     true. Directly determines whether/which way AI walks through the map.
[RU] idAASLocal::RouteToGoalArea: основной запрос маршрута для ИИ: ищет путь
     от стартовой области areaNum/origin к goalAreaNum с travelFlags;
     возвращает travelTime (1/100 с) и первую связь *reach; false если пути
     нет. Сначала travelTime=0,*reach=NULL; false без файла; true если
     стартовая область уже цель; проверяет диапазоны areaNum и goalAreaNum
     (при выходе печатает диагностику и false). Пока totalCacheMemory >
     MAX_ROUTING_CACHE_MEMORY вызывает DeleteOldestCache(). Читает кластеры
     исходной и целевой областей.
     Если стартовая область — портал (clusterNum < 0): при цели-портале
     берёт clusters[0] как кластер цели; получает портальный кэш
     GetPortalRoutingCache(goalClusterNum, goalAreaNum, travelFlags); ставит
     *reach = GetAreaReachability(areaNum, portalCache->reachabilities[
     -clusterNum]); travelTime = portalCache->travelTimes[-clusterNum] +
     AreaTravelTime(areaNum, origin, (*reach)->start); возвращает true.
     Иначе bestTime=0,bestReach=NULL. Если цель — портал исходного кластера
     (goalClusterNum<0 и один из clusters портала равен исходному кластеру),
     goalClusterNum=clusterNum. Если обе области в одном положительном
     кластере: берёт кэш области цели, локальный индекс старта; если
     достижимо — bestReach из кэша и bestTime = время кэша +
     AreaTravelTime(origin -> start bestReach); иначе clusterCache=NULL.
     Если кластеры разные — clusterCache=NULL.
     Перечитывает кластеры; если цель-портал, goalClusterNum=clusters[0];
     получает портальный кэш цели; берёт кластер исходной области и локальный
     индекс старта; если стартовая область не достижима — false. Перебирает
     все порталы исходного кластера: пропуск если цель недостижима от портала
     (время 0); кэш области портала и пропуск если портал недостижим от старта
     (время 0); связь r для старта; если clusterCache (один кластер), проверяет
     следующую связь от портала и пропускает портал, ведущий обратно в тот же
     кластер/портал; суммарное t = время портал->цель + время старт->портал +
     portal->maxAreaTravelTime (максимальное время прохода портала, т.к. точная
     входящая связь неизвестна — NOTE оригинала); если нет bestTime или t <
     bestTime, обновляет bestReach=r,bestTime=t. Без bestReach — false; иначе
     выдаёт bestReach/travelTime и true. Определяет, пойдёт ли и каким путём ИИ.
@param areaNum [EN] Start area number / [RU] Номер стартовой области
@param origin [EN] Start world position / [RU] Стартовая мировая позиция
@param goalAreaNum [EN] Goal area number / [RU] Номер целевой области
@param travelFlags [EN] Allowed travel flags / [RU] Разрешённые флаги движения
@param travelTime [EN] Output travel time in 1/100 s / [RU] Выходное время в 1/100 с
@param reach [EN] Output first reachability link / [RU] Выходная первая связь достижимости
@return [EN] true if route found / [RU] true, если маршрут найден
============
*/
bool idAASLocal::RouteToGoalArea( int areaNum, const idVec3 origin, int goalAreaNum, int travelFlags, int &travelTime, idReachability **reach ) const {
	// [EN] Local ints: cluster ids, portal number, portal loop, cluster-area index. / [RU] Локальные int: id кластеров, номер портала, цикл порталов, индекс области в кластере.
	int clusterNum, goalClusterNum, portalNum, i, clusterAreaNum;
	// [EN] Local ushorts: candidate time t and best time found. / [RU] Локальные ushort: кандидат t и лучшее найденное время.
	unsigned short int t, bestTime;
	// [EN] Local pointer: portal record. / [RU] Локальный указатель: запись портала.
	const aasPortal_t *portal;
	// [EN] Local pointer: source cluster record. / [RU] Локальный указатель: запись исходного кластера.
	const aasCluster_t *cluster;
	// [EN] Local pointers: area/portal/same-cluster routing caches. / [RU] Локальные указатели: кэши областей/порталов/того же кластера.
	idRoutingCache *areaCache, *portalCache, *clusterCache;
	// [EN] Local reachability pointers: best first link and iterated portal/next links. / [RU] Локальные указатели связей: лучшая первая связь и портальные/следующие связи.
	idReachability *bestReach, *r, *nextr;

	// [EN] Default output travel time = 0. / [RU] Выходное время по умолчанию = 0.
	travelTime = 0;
	// [EN] Default output reachability = NULL. / [RU] Выходная связь по умолчанию = NULL.
	*reach = NULL;

	// [EN] No AAS file loaded? / [RU] AAS-файл не загружен?
	if ( !file ) {
		// [EN] No route available. / [RU] Маршрут недоступен.
		return false;
	}

	// [EN] Already in goal area? / [RU] Уже в целевой области?
	if ( areaNum == goalAreaNum ) {
		// [EN] Zero-cost trivial route found. / [RU] Тривиальный маршрут нулевой стоимости найден.
		return true;
	}

	// [EN] Start area out of valid range? / [RU] Стартовая область вне диапазона?
	if ( areaNum <= 0 || areaNum >= file->GetNumAreas() ) {
		// [EN] Print start-area range diagnostic. / [RU] Напечатать диагностику диапазона стартовой области.
		gameLocal.Printf( "RouteToGoalArea: areaNum %d out of range\n", areaNum );
		// [EN] Cannot route. / [RU] Маршрут невозможен.
		return false;
	}
	// [EN] Goal area out of valid range? / [RU] Целевая область вне диапазона?
	if ( goalAreaNum <= 0 || goalAreaNum >= file->GetNumAreas() ) {
		// [EN] Print goal-area range diagnostic. / [RU] Напечатать диагностику диапазона цели.
		gameLocal.Printf( "RouteToGoalArea: goalAreaNum %d out of range\n", goalAreaNum );
		// [EN] Cannot route. / [RU] Маршрут невозможен.
		return false;
	}

	// [EN] Evict oldest caches while memory exceeds cap. / [RU] Вытеснять старые кэши, пока память выше лимита.
	while( totalCacheMemory > MAX_ROUTING_CACHE_MEMORY ) {
		// [EN] Delete least-recently-used cache. / [RU] Удалить самый старый (LRU) кэш.
		DeleteOldestCache();
	}

	// [EN] Cluster of start area. / [RU] Кластер стартовой области.
	clusterNum = file->GetArea( areaNum ).cluster;
	// [EN] Cluster of goal area. / [RU] Кластер целевой области.
	goalClusterNum = file->GetArea( goalAreaNum ).cluster;

	// if the source area is a cluster portal, read directly from the portal cache
	// [EN] Existing comment "if the source area is a cluster portal, read directly from the portal cache" translated: negative cluster marks portal source area. / [RU] Перевод комментария «if the source area is a cluster portal, read directly from the portal cache»: отрицательный cluster означает стартовую область-портал.
	if ( clusterNum < 0 ) {
		// if the goal area is a portal
		// [EN] Existing comment "if the goal area is a portal" translated: goal also portal? / [RU] Перевод комментария «if the goal area is a portal»: цель тоже портал?
		if ( goalClusterNum < 0 ) {
			// just assume the goal area is part of the front cluster
			// [EN] Existing comment "just assume the goal area is part of the front cluster" translated: get portal record of goal portal. / [RU] Перевод комментария «just assume the goal area is part of the front cluster»: получить запись портала цели.
			portal = &file->GetPortal( -goalClusterNum );
			// [EN] Use portal's front cluster as goal cluster. / [RU] Использовать передний кластер портала как кластер цели.
			goalClusterNum = portal->clusters[0];
		}
		// get the portal routing cache
		// [EN] Existing comment "get the portal routing cache" translated: fetch/build portal cache for goal cluster/area/flags. / [RU] Перевод комментария «get the portal routing cache»: получить/построить портальный кэш для кластера/области цели и флагов.
		portalCache = GetPortalRoutingCache( goalClusterNum, goalAreaNum, travelFlags );
		// [EN] First reachability from portal source area using cache index -clusterNum. / [RU] Первая связь из стартовой области-портала по индексу кэша -clusterNum.
		*reach = GetAreaReachability( areaNum, portalCache->reachabilities[-clusterNum] );
		// [EN] Travel time = portal cache time + travel time from origin to first reach start. / [RU] Время = время портального кэша + время от origin до начала первой связи.
		travelTime = portalCache->travelTimes[-clusterNum] + AreaTravelTime( areaNum, origin, (*reach)->start );
		// [EN] Route exists via portal source. / [RU] Маршрут через стартовый портал существует.
		return true;
	}

	// [EN] No best time found yet. / [RU] Лучшее время пока не найдено.
	bestTime = 0;
	// [EN] No best reachability yet. / [RU] Лучшая связь пока не найдена.
	bestReach = NULL;

	// check if the goal area is a portal of the source area cluster
	// [EN] Existing comment "check if the goal area is a portal of the source area cluster" translated: goal is portal? / [RU] Перевод комментария «check if the goal area is a portal of the source area cluster»: цель — портал?
	if ( goalClusterNum < 0 ) {
		// [EN] Get goal portal record. / [RU] Получить запись портала-цели.
		portal = &file->GetPortal( -goalClusterNum );
		// [EN] Portal touches source cluster on either side? / [RU] Портал примыкает к исходному кластеру с любой стороны?
		if ( portal->clusters[0] == clusterNum || portal->clusters[1] == clusterNum) {
			// [EN] Treat goal as part of source cluster. / [RU] Считать цель частью исходного кластера.
			goalClusterNum = clusterNum;
		}
	}

	// if both areas are in the same cluster
	// [EN] Existing comment "if both areas are in the same cluster" translated: both clusters positive and identical. / [RU] Перевод комментария «if both areas are in the same cluster»: оба кластера положительны и совпадают.
	if ( clusterNum > 0 && goalClusterNum > 0 && clusterNum == goalClusterNum ) {
		// [EN] Get/fill area cache for cluster aiming at goal area. / [RU] Получить/заполнить кэш области кластера с целью goalAreaNum.
		clusterCache = GetAreaRoutingCache( clusterNum, goalAreaNum, travelFlags );
		// [EN] Local area index of start inside cluster. / [RU] Локальный индекс стартовой области в кластере.
		clusterAreaNum = ClusterAreaNum( clusterNum, areaNum );
		// [EN] Start area can reach goal area in cache? / [RU] Стартовая область достигает цели по кэшу?
		if ( clusterCache->travelTimes[clusterAreaNum] ) {
			// [EN] Resolve first reachability link from cache index. / [RU] Найти первую связь по индексу из кэша.
			bestReach = GetAreaReachability( areaNum, clusterCache->reachabilities[clusterAreaNum] );
			// [EN] Time = cached travel time + time from origin to reach start. / [RU] Время = время кэша + время от origin до начала связи.
			bestTime = clusterCache->travelTimes[clusterAreaNum] + AreaTravelTime( areaNum, origin, bestReach->start );
		}
		// [EN] Start area cannot reach goal in same cluster. / [RU] Старт не достигает цели в том же кластере.
		else {
			// [EN] Mark no same-cluster cache. / [RU] Пометить отсутствие кэша того же кластера.
			clusterCache = NULL;
		}
	}
	// [EN] Areas are in different clusters (or portal). / [RU] Области в разных кластерах (или портал).
	else {
		// [EN] No same-cluster cache in cross-cluster case. / [RU] Нет кэша одного кластера при межкластерном маршруте.
		clusterCache = NULL;
	}

	// [EN] Re-read source area cluster. / [RU] Перечитать кластер исходной области.
	clusterNum = file->GetArea( areaNum ).cluster;
	// [EN] Re-read goal area cluster. / [RU] Перечитать кластер целевой области.
	goalClusterNum = file->GetArea( goalAreaNum ).cluster;

	// if the goal area is a portal
	// [EN] Existing comment "if the goal area is a portal" translated: portal goal handling for portal cache. / [RU] Перевод комментария «if the goal area is a portal»: обработка цели-портала для портального кэша.
	if ( goalClusterNum < 0 ) {
		// just assume the goal area is part of the front cluster
		// [EN] Existing comment "just assume the goal area is part of the front cluster" translated: take goal portal record. / [RU] Перевод комментария «just assume the goal area is part of the front cluster»: взять запись портала-цели.
		portal = &file->GetPortal( -goalClusterNum );
		// [EN] Use portal's front cluster as goal cluster. / [RU] Использовать передний кластер портала как кластер цели.
		goalClusterNum = portal->clusters[0];
	}
	// get the portal routing cache
	// [EN] Existing comment "get the portal routing cache" translated: obtain/build portal cache for goal cluster. / [RU] Перевод комментария «get the portal routing cache»: получить/построить портальный кэш кластера цели.
	portalCache = GetPortalRoutingCache( goalClusterNum, goalAreaNum, travelFlags );

	// the cluster the area is in
	// [EN] Existing comment "the cluster the area is in" translated: get source cluster record. / [RU] Перевод комментария «the cluster the area is in»: получить запись исходного кластера.
	cluster = &file->GetCluster( clusterNum );
	// current area inside the current cluster
	// [EN] Existing comment "current area inside the current cluster" translated: local index of source area. / [RU] Перевод комментария «current area inside the current cluster»: локальный индекс исходной области.
	clusterAreaNum = ClusterAreaNum( clusterNum, areaNum );
	// if the area is not a reachable area
	// [EN] Existing comment "if the area is not a reachable area" translated: source area outside reachable set? / [RU] Перевод комментария «if the area is not a reachable area»: стартовая область вне достижимого набора?
	if ( clusterAreaNum >= cluster->numReachableAreas) {
		// [EN] Source area cannot be used for routing. / [RU] Стартовая область непригодна для маршрута.
		return false;
	}

	// find the portal of the source area cluster leading towards the goal area
	// [EN] Existing comment "find the portal of the source area cluster leading towards the goal area" translated: scan all cluster portals. / [RU] Перевод комментария «find the portal of the source area cluster leading towards the goal area»: перебрать все порталы кластера.
	for ( i = 0; i < cluster->numPortals; i++ ) {
		// [EN] Global portal number for cluster portal list entry i. / [RU] Глобальный номер портала для i-го портала списка кластера.
		portalNum = file->GetPortalIndex( cluster->firstPortal + i );

		// if the goal area isn't reachable from the portal
		// [EN] Existing comment "if the goal area isn't reachable from the portal" translated: portal cache time 0 means unreachable. / [RU] Перевод комментария «if the goal area isn't reachable from the portal»: время 0 в портальном кэше = недостижимо.
		if ( !portalCache->travelTimes[portalNum] ) {
			// [EN] Skip portal that cannot reach goal. / [RU] Пропустить портал без пути к цели.
			continue;
		}

		// [EN] Get portal record. / [RU] Получить запись портала.
		portal = &file->GetPortal( portalNum );
		// get the cache of the portal area
		// [EN] Existing comment "get the cache of the portal area" translated: area cache from source cluster to portal area. / [RU] Перевод комментария «get the cache of the portal area»: кэш области от исходного кластера к области портала.
		areaCache = GetAreaRoutingCache( clusterNum, portal->areaNum, travelFlags );
		// if the portal is not reachable from this area
		// [EN] Existing comment "if the portal is not reachable from this area" translated: source cannot reach portal area? / [RU] Перевод комментария «if the portal is not reachable from this area»: исходная область не достигает портал?
		if ( !areaCache->travelTimes[clusterAreaNum] ) {
			// [EN] Skip unreachable portal. / [RU] Пропустить недостижимый портал.
			continue;
		}

		// [EN] Resolve first reachability from source area toward portal area. / [RU] Найти первую связь от исходной области к области портала.
		r = GetAreaReachability( areaNum, areaCache->reachabilities[clusterAreaNum] );

		// [EN] Same-cluster direct cache exists? / [RU] Есть прямой кэш того же кластера?
		if ( clusterCache ) {
			// if the next reachability from the portal leads back into the cluster
			// [EN] Existing comment "if the next reachability from the portal leads back into the cluster" translated: resolve next reachability after portal from portal cache. / [RU] Перевод комментария «if the next reachability from the portal leads back into the cluster»: найти следующую связь после портала из портального кэша.
			nextr = GetAreaReachability( portal->areaNum, portalCache->reachabilities[portalNum] );
			// [EN] Next reachability enters a portal area or returns to source cluster? / [RU] Следующая связь входит в портал или возвращается в исходный кластер?
			if ( file->GetArea( nextr->toAreaNum ).cluster < 0 || file->GetArea( nextr->toAreaNum ).cluster == clusterNum ) {
				// [EN] Skip portal that loops back. / [RU] Пропустить портал с возвратом.
				continue;
			}
		}

		// the total travel time is the travel time from the portal area to the goal area
		// plus the travel time from the source area towards the portal area
		// [EN] Existing comments above translated: total travel time = portal-to-goal time + source-to-portal-area time. / [RU] Перевод комментариев выше: суммарное время = время портал->цель + время старт->область портала.
		t = portalCache->travelTimes[portalNum] + areaCache->travelTimes[clusterAreaNum];
		// NOTE:	Should add the exact travel time through the portal area.
		//			However we add the largest travel time through the portal area.
		//			We cannot directly calculate the exact travel time through the portal area
		//			because the reachability used to travel into the portal area is not known.
		// [EN] Existing NOTE above translated: should add exact time through portal area, but adds worst-case portal->maxAreaTravelTime because exact incoming reachability is unknown. / [RU] Перевод NOTE выше: нужно было бы добавить точное время прохода портала, но прибавляется максимальное portal->maxAreaTravelTime, т.к. точная входящая связь неизвестна.
		t += portal->maxAreaTravelTime;

		// if the time is better than the one already found
		// [EN] Existing comment "if the time is better than the one already found" translated: first candidate or smaller time? / [RU] Перевод комментария «if the time is better than the one already found»: первый кандидат или меньшее время?
		if ( !bestTime || t < bestTime ) {
			// [EN] Remember reachability of best route. / [RU] Запомнить связь лучшего маршрута.
			bestReach = r;
			// [EN] Remember best travel time. / [RU] Запомнить лучшее время.
			bestTime = t;
		}
	}

	// [EN] No reachable portal/route found? / [RU] Достижимый портал/маршрут не найден?
	if ( !bestReach ) {
		// [EN] Route query failed. / [RU] Запрос маршрута не удался.
		return false;
	}

	// [EN] Output first reachability of best route. / [RU] Выдать первую связь лучшего маршрута.
	*reach = bestReach;
	// [EN] Output best travel time. / [RU] Выдать лучшее время пути.
	travelTime = bestTime;

	// [EN] Route found successfully. / [RU] Маршрут успешно найден.
	return true;
}

/*
============
idAASLocal::TravelTimeToGoalArea
============
*/
/*
============
[EN] idAASLocal::TravelTimeToGoalArea: convenience wrapper returning travel
     time in 1/100 s from areaNum/origin to goalAreaNum with travelFlags.
     Returns 0 if no AAS file or RouteToGoalArea fails (no route); otherwise
     returns computed travelTime. Used by AI to compare/select navigation
     targets and estimate arrival times.
[RU] idAASLocal::TravelTimeToGoalArea: удобная обёртка, возвращающая время
     пути в 1/100 с от areaNum/origin к goalAreaNum с travelFlags. Возвращает 0
     без AAS-файла или при неудаче RouteToGoalArea (нет маршрута); иначе
     вычисленное travelTime. Используется ИИ для сравнения/выбора целей и
     оценки времени прибытия.
@param areaNum [EN] Start area / [RU] Стартовая область
@param origin [EN] Start world point / [RU] Стартовая мировая точка
@param goalAreaNum [EN] Goal area / [RU] Целевая область
@param travelFlags [EN] Allowed travel flags / [RU] Разрешённые флаги движения
@return [EN] Travel time in 1/100 s or 0 if unreachable / [RU] Время в 1/100 с или 0, если недостижимо
============
*/
int idAASLocal::TravelTimeToGoalArea( int areaNum, const idVec3 &origin, int goalAreaNum, int travelFlags ) const {
	// [EN] Local int: output travel time from routing query. / [RU] Локальный int: выходное время из запроса маршрута.
	int travelTime;
	// [EN] Local pointer: output first reachability (unused here). / [RU] Локальный указатель: выходная первая связь (здесь не используется).
	idReachability *reach;

	// [EN] No AAS file loaded? / [RU] AAS-файл не загружен?
	if ( !file ) {
		// [EN] Unreachable/unknown time = 0. / [RU] Недостижимо/неизвестно = 0.
		return 0;
	}

	// [EN] Route query failed? / [RU] Запрос маршрута не удался?
	if ( !RouteToGoalArea( areaNum, origin, goalAreaNum, travelFlags, travelTime, &reach ) ) {
		// [EN] Report no route as time 0. / [RU] Нет маршрута -> время 0.
		return 0;
	}
	// [EN] Return computed travel time. / [RU] Вернуть вычисленное время пути.
	return travelTime;
}

/*
============
idAASLocal::FindNearestGoal
============
*/
/*
============
[EN] idAASLocal::FindNearestGoal: searches reachable AAS areas for the best
     goal accepted by callback & obstacles (AI uses for cover/patrol/attack
     spots). Early failures: if file NULL or areaNum <= 0 sets goal to input
     area/origin and returns false. If callback.TestArea(this, areaNum) true,
     returns that area/origin immediately with true. Expands each obstacle's
     absBounds by AAS bounding-box offsets into expAbsBounds. Sets
     badTravelFlags=~travelFlags, zeroes goalAreaTravelTimes via SIMD, computes
     targetDist = |target-origin|. Initializes areaUpdate[areaNum] with areaNum,
     tmpTravelTime=0, start=origin, next/prev NULL and makes it update list
     head/tail. bestTravelTime=0, bestAreaNum=0.
     While update list non-empty: pop head curUpdate, clear isInList; if a
     best exists and curUpdate->tmpTravelTime >= bestTravelTime skip. Loop over
     outgoing reachabilities of current area with index i: skip bad travelType;
     nextAreaNum=reach->toAreaNum; nextArea=&GetArea; skip if next area has bad
     travelFlags. t = curUpdate->tmpTravelTime + AreaTravelTime(current area,
     curUpdate->start, reach->start) + reach->travelTime. Project target onto
     movement segment start->reach->end: v1=(reach->end-start).Normalize(),
     v2=target-start, p=start+(v2·v1)*v1; check p within start/end bounds on
     each of 3 axes with 0.1 tolerance; if inside all axes dist=|target-p| else
     dist=|target-reach->end|. If dist < targetDist add penalty
     (targetDist-dist)*10 to t (avoids moving closer to target heuristic per
     original comment). Prune if best exists and t >= bestTravelTime; prune if
     goalAreaTravelTimes[nextAreaNum] already nonzero and <= t. Check every
     obstacle: if segment curUpdate->start -> reach->end intersects
     expAbsBounds, break; if any obstacle intersected skip. Store
     goalAreaTravelTimes[nextAreaNum]=t; fill areaUpdate[nextAreaNum] with
     areaNum, tmpTravelTime=t, start=reach->end; if flying forbidden and next
     area AREA_LEDGE add LEDGE_TRAVELTIME_PANALTY; append update to list tail
     if not inList. Then, unless nextArea is AREA_LEDGE: add travel time
     through next area from reach->end to nextArea->center to t; if no best or
     t < bestTravelTime and callback.TestArea(this, reach->toAreaNum) passes,
     record bestTravelTime=t and bestAreaNum=reach->toAreaNum. After loop if
     bestAreaNum set: goal.areaNum=bestAreaNum, goal.origin=AreaCenter(
     bestAreaNum), return true; otherwise return false. Directly selects where
     AI monsters/NPCs move for cover, attacks, patrol or scripted goals.
[RU] idAASLocal::FindNearestGoal: ищет достижимые области AAS для лучшей цели,
     принимаемой callback и обходящей препятствия (ИИ использует для
     укрытий/патруля/атак). Ранние выходы: при file NULL или areaNum <= 0
     записывает goal=входные area/origin и возвращает false. Если
     callback.TestArea(this, areaNum) истинен — сразу возвращает эту область/
     origin с true. Расширяет absBounds каждого препятствия смещениями
     boundingBoxes AAS в expAbsBounds. Ставит badTravelFlags=~travelFlags,
     обнуляет goalAreaTravelTimes через SIMD, считает targetDist=|target-origin|.
     Инициализирует areaUpdate[areaNum] полями areaNum, tmpTravelTime=0,
     start=origin, next/prev NULL, делает его головой/хвостом списка.
     bestTravelTime=0, bestAreaNum=0.
     Пока список не пуст: извлечь голову curUpdate, сбросить isInList; если уже
     есть лучший и tmpTravelTime >= bestTravelTime — пропустить. Перебрать
     исходящие связи текущей области с индексом i: пропустить плохие
     travelType; nextAreaNum=reach->toAreaNum; nextArea=&GetArea; пропустить
     при плохих travelFlags следующей области. t = tmpTravelTime +
     AreaTravelTime(текущая область, start, reach->start) + reach->travelTime.
     Спроецировать target на отрезок start->reach->end:
     v1=(reach->end-start).Normalize(), v2=target-start,
     p=start+(v2·v1)*v1; проверить p в пределах start/end по каждой из 3 осей с
     допуском 0.1; если внутри всех — dist=|target-p|, иначе
     dist=|target-reach->end|. Если dist < targetDist добавить штраф
     (targetDist-dist)*10 к t (эвристика «избегать приближения к цели» по
     комментарию оригинала). Отсечь если есть лучший и t >= bestTravelTime;
     отсечь если goalAreaTravelTimes[nextAreaNum] уже ненулевое и <= t.
     Проверить все препятствия: если отрезок start -> reach->end пересекает
     expAbsBounds — break; при пересечении любого пропустить. Записать
     goalAreaTravelTimes[nextAreaNum]=t; заполнить areaUpdate[nextAreaNum]:
     areaNum, tmpTravelTime=t, start=reach->end; если полёт запрещён и у
     следующей области AREA_LEDGE, добавить LEDGE_TRAVELTIME_PANALTY; добавить
     в хвост списка если не inList. Затем, если nextArea не AREA_LEDGE:
     добавить время прохода следующей области от reach->end до её center к t;
     если нет лучшего или t < bestTravelTime и callback.TestArea(this,
     reach->toAreaNum) прошёл — запомнить bestTravelTime=t,
     bestAreaNum=reach->toAreaNum. После цикла при bestAreaNum:
     goal.areaNum=bestAreaNum, goal.origin=AreaCenter(bestAreaNum), true; иначе
     false. Напрямую выбирает, куда пойдут монстры/NPC для укрытий, атак,
     патруля или скриптовых целей.
@param goal [EN] Output goal area/origin / [RU] Выходная цель (область/точка)
@param areaNum [EN] Start area number / [RU] Номер стартовой области
@param origin [EN] Start world position / [RU] Стартовая мировая позиция
@param target [EN] Reference/target position / [RU] Опорная/целевая позиция
@param travelFlags [EN] Allowed travel flags / [RU] Разрешённые флаги движения
@param obstacles [EN] Dynamic obstacle array / [RU] Массив динамических препятствий
@param numObstacles [EN] Number of obstacles / [RU] Число препятствий
@param callback [EN] Area filter callback / [RU] Колбэк-фильтр областей
@return [EN] true if a goal is found / [RU] true, если цель найдена
============
*/
bool idAASLocal::FindNearestGoal( aasGoal_t &goal, int areaNum, const idVec3 origin, const idVec3 &target, int travelFlags, aasObstacle_t *obstacles, int numObstacles, idAASCallback &callback ) const {
	// [EN] Local ints: field loops, bad flags mask, next/best area numbers. / [RU] Локальные int: циклы, маска плохих флагов, номера следующей/лучшей области.
	int i, j, k, badTravelFlags, nextAreaNum, bestAreaNum;
	// [EN] Local ushorts: candidate time and best found time. / [RU] Локальные ushort: кандидат времени и лучшее найденное время.
	unsigned short t, bestTravelTime;
	// [EN] Local pointers: update list head/tail and current/next work items. / [RU] Локальные указатели: голова/хвост списка и текущий/следующий элементы.
	idRoutingUpdate *updateListStart, *updateListEnd, *curUpdate, *nextUpdate;
	// [EN] Local pointer: iterated outgoing reachability. / [RU] Локальный указатель: перебираемая исходящая связь.
	idReachability *reach;
	// [EN] Local pointer: next area record. / [RU] Локальный указатель: запись следующей области.
	const aasArea_t *nextArea;
	// [EN] Local vectors: movement/target direction and projected point. / [RU] Локальные векторы: направление движения/цели и проекция точки.
	idVec3 v1, v2, p;
	// [EN] Local floats: distance from origin target and distance from path to target. / [RU] Локальные float: дистанция от старта до цели и от пути до цели.
	float targetDist, dist;

	// [EN] Missing AAS file or invalid start area? / [RU] Нет AAS-файла или неверная стартовая область?
	if ( file == NULL || areaNum <= 0 ) {
		// [EN] Echo input area into output goal. / [RU] Записать входную область в выходную цель.
		goal.areaNum = areaNum;
		// [EN] Echo input origin into output goal. / [RU] Записать входной origin в выходную цель.
		goal.origin = origin;
		// [EN] Goal not found. / [RU] Цель не найдена.
		return false;
	}

	// if the first area is valid goal, just return the origin
	// [EN] Existing comment above translated: if start area itself passes callback filter, return it immediately as goal. / [RU] Перевод комментария выше: если стартовая область проходит фильтр callback, сразу вернуть её как цель.
	if ( callback.TestArea( this, areaNum ) ) {
		// [EN] Goal area = start area. / [RU] Целевая область = стартовая.
		goal.areaNum = areaNum;
		// [EN] Goal origin = start origin. / [RU] Цель = стартовая точка.
		goal.origin = origin;
		// [EN] Valid goal found. / [RU] Подходящая цель найдена.
		return true;
	}

	// setup obstacles
	// [EN] Existing comment "setup obstacles" translated: expand each obstacle's absolute bounds by AAS box offsets for clearance checks. / [RU] Перевод комментария «setup obstacles»: расширить absBounds каждого препятствия смещениями бокса AAS для проверки зазора.
	for ( k = 0; k < numObstacles; k++ ) {
		// [EN] Expand obstacle lower bound. / [RU] Расширить нижнюю границу препятствия.
		obstacles[k].expAbsBounds[0] = obstacles[k].absBounds[0] - file->GetSettings().boundingBoxes[0][1];
		// [EN] Expand obstacle upper bound. / [RU] Расширить верхнюю границу препятствия.
		obstacles[k].expAbsBounds[1] = obstacles[k].absBounds[1] - file->GetSettings().boundingBoxes[0][0];
	}

	// [EN] Inverse travel flags: bits set mean forbidden travel types. / [RU] Инвертированные флаги: установленные биты запрещены.
	badTravelFlags = ~travelFlags;
	// [EN] Zero per-area best travel-time table via SIMD memset. / [RU] Обнулить таблицу лучших времён по областям через SIMD memset.
	SIMDProcessor->Memset( goalAreaTravelTimes, 0, file->GetNumAreas() * sizeof( unsigned short ) );

	// [EN] Euclidean distance from origin to target. / [RU] Евклидово расстояние от origin до target.
	targetDist = (target - origin).Length();

	// initialize first update
	// [EN] Existing comment "initialize first update" translated: reuse areaUpdate slot of start area as initial queue element. / [RU] Перевод комментария «initialize first update»: использовать слот areaUpdate стартовой области как начальный элемент очереди.
	curUpdate = &areaUpdate[areaNum];
	// [EN] Initial update area = start area. / [RU] Начальная область обновления = стартовая.
	curUpdate->areaNum = areaNum;
	// [EN] Zero temporal travel time at start. / [RU] Нулевое временное время на старте.
	curUpdate->tmpTravelTime = 0;
	// [EN] Start point = origin. / [RU] Стартовая точка = origin.
	curUpdate->start = origin;
	// [EN] No next element. / [RU] Следующего элемента нет.
	curUpdate->next = NULL;
	// [EN] No previous element. / [RU] Предыдущего элемента нет.
	curUpdate->prev = NULL;
	// [EN] Queue head = initial update. / [RU] Голова очереди = начальный элемент.
	updateListStart = curUpdate;
	// [EN] Queue tail = initial update. / [RU] Хвост очереди = начальный элемент.
	updateListEnd = curUpdate;

	// [EN] No best travel time yet. / [RU] Лучшее время ещё не найдено.
	bestTravelTime = 0;
	// [EN] No best area yet. / [RU] Лучшая область ещё не найдена.
	bestAreaNum = 0;

	// while there are updates in the list
	// [EN] Existing comment "while there are updates in the list" translated: expand all reachable areas. / [RU] Перевод комментария «while there are updates in the list»: обойти все достижимые области.
	while ( updateListStart ) {

		// [EN] Pop head update. / [RU] Извлечь головной элемент.
		curUpdate = updateListStart;
		// [EN] Queue has next item? / [RU] В очереди есть следующий элемент?
		if ( curUpdate->next ) {
			// [EN] New head has no prev. / [RU] У новой головы нет prev.
			curUpdate->next->prev = NULL;
		}
		// [EN] Item was last in queue. / [RU] Элемент был последним в очереди.
		else {
			// [EN] Clear queue tail. / [RU] Очистить хвост очереди.
			updateListEnd = NULL;
		}
		// [EN] Advance queue head. / [RU] Сдвинуть голову очереди.
		updateListStart = curUpdate->next;

		// [EN] Current item removed from queue. / [RU] Текущий элемент извлечён из очереди.
		curUpdate->isInList = false;

		// if we already found a closer location
		// [EN] Existing comment "if we already found a closer location" translated: no need to expand update slower than best goal time. / [RU] Перевод комментария «if we already found a closer location»: не раскрывать элемент медленнее лучшего времени цели.
		if ( bestTravelTime && curUpdate->tmpTravelTime >= bestTravelTime ) {
			// [EN] Skip worse update. / [RU] Пропустить худший элемент.
			continue;
		}

		// [EN] Loop over outgoing reachabilities of current area with index i. / [RU] Цикл по исходящим связям текущей области с индексом i.
		for ( i = 0, reach = file->GetArea( curUpdate->areaNum ).reach; reach; reach = reach->next, i++ ) {

			// if the reachability uses an undesired travel type
			// [EN] Existing comment "if the reachability uses an undesired travel type" translated: skip forbidden links. / [RU] Перевод комментария «if the reachability uses an undesired travel type»: пропустить запрещённые связи.
			if ( reach->travelType & badTravelFlags ) {
				// [EN] Continue with next link. / [RU] Перейти к следующей связи.
				continue;
			}

			// next area the reversed reachability leads to
			// [EN] Existing comment above translated: area number the outgoing reachability leads to (comment mentions reversed, actual code reads toAreaNum). / [RU] Перевод комментария выше: номер области, куда ведёт исходящая связь (в комментарии сказано reversed, код читает toAreaNum).
			nextAreaNum = reach->toAreaNum;
			// [EN] Fetch next area record. / [RU] Получить запись следующей области.
			nextArea = &file->GetArea( nextAreaNum );

			// if traveling through the next area requires an undesired travel flag
			// [EN] Existing comment "if traveling through the next area requires an undesired travel flag" translated: skip next area with forbidden flags. / [RU] Перевод комментария «if traveling through the next area requires an undesired travel flag»: пропустить область с запрещёнными флагами.
			if ( nextArea->travelFlags & badTravelFlags ) {
				// [EN] Skip forbidden area. / [RU] Пропустить запрещённую область.
				continue;
			}

			// [EN] Candidate time: accumulated up to area start, plus intra-area travel to reach start, plus reach duration. / [RU] Кандидат времени: накопленное до входа в область + проход области до start связи + длительность связи.
			t = curUpdate->tmpTravelTime +
					// [EN] Continuation: travel time from current start to reach start inside current area. / [RU] Продолжение: время прохода по текущей области от start до начала связи.
					AreaTravelTime( curUpdate->areaNum, curUpdate->start, reach->start ) +
						// [EN] Continuation: reachability base travel time. / [RU] Продолжение: базовое время связи.
						reach->travelTime;

			// project target origin onto movement vector through the area
			// [EN] Existing comment "project target origin onto movement vector through the area" translated: segment vector from current point to reach end. / [RU] Перевод комментария «project target origin onto movement vector through the area»: вектор отрезка от текущей точки до конца связи.
			v1 = reach->end - curUpdate->start;
			// [EN] Normalize movement direction. / [RU] Нормализовать направление движения.
			v1.Normalize();
			// [EN] Vector from current point to target. / [RU] Вектор от текущей точки к цели target.
			v2 = target - curUpdate->start;
			// [EN] Projection of target onto movement line. / [RU] Проекция target на линию движения.
			p = curUpdate->start + (v2 * v1) * v1;

			// get the point on the path closest to the target
			// [EN] Existing comment "get the point on the path closest to the target" translated: check projected point lies within segment bounds on all 3 axes. / [RU] Перевод комментария «get the point on the path closest to the target»: проверить, что проекция лежит в границах отрезка по всем 3 осям.
			for ( j = 0; j < 3; j++ ) {
				// [EN] Projection beyond segment in positive direction on axis j? / [RU] Проекция вышла за отрезок в положительном направлении по оси j?
				if ( (p[j] > curUpdate->start[j] + 0.1f && p[j] > reach->end[j] + 0.1f) ||
					// [EN] Or beyond segment in negative direction? / [RU] Или вышла в отрицательном направлении?
					(p[j] < curUpdate->start[j] - 0.1f && p[j] < reach->end[j] - 0.1f) ) {
					// [EN] Projection outside segment on this axis. / [RU] Проекция вне отрезка по этой оси.
					break;
				}
			}
			// [EN] Projection stayed inside segment on all axes? / [RU] Проекция осталась внутри отрезка по всем осям?
			if ( j >= 3 ) {
				// [EN] Distance from target to projected point. / [RU] Расстояние от target до проекции.
				dist = (target - p).Length();
			// [EN] Projection outside segment: use reach end point. / [RU] Проекция вне отрезка: использовать конец связи.
			} else {
				// [EN] Distance from target to reach end. / [RU] Расстояние от target до конца связи.
				dist = (target - reach->end).Length();
			}

			// avoid moving closer to the target
			// [EN] Existing comment "avoid moving closer to the target" translated: penalize points closer to target than origin by (targetDist-dist)*10. / [RU] Перевод комментария «avoid moving closer to the target»: штрафовать точки ближе к target, чем origin, на (targetDist-dist)*10.
			if ( dist < targetDist ) {
				// [EN] Add proximity penalty to candidate time. / [RU] Добавить штраф близости к цели ко времени-кандидату.
				t += ( targetDist - dist ) * 10;
			}

			// if we already found a closer location
			// [EN] Existing comment "if we already found a closer location" translated: skip candidate no better than best goal time. / [RU] Перевод комментария «if we already found a closer location»: пропустить кандидата не лучше лучшего времени.
			if ( bestTravelTime && t >= bestTravelTime ) {
				// [EN] Skip worse path. / [RU] Пропустить худший путь.
				continue;
			}

			// if this is not the best path towards the next area
			// [EN] Existing comment "if this is not the best path towards the next area" translated: another expansion of next area already has <= time. / [RU] Перевод комментария «if this is not the best path towards the next area»: другое раскрытие следующей области уже имеет время <=.
			if ( goalAreaTravelTimes[nextAreaNum] && t >= goalAreaTravelTimes[nextAreaNum] ) {
				// [EN] Skip non-improving expansion. / [RU] Пропустить нелучшее раскрытие.
				continue;
			}

			// path may not go through any obstacles
			// [EN] Existing comment "path may not go through any obstacles" translated: test segment against all expanded obstacle bounds. / [RU] Перевод комментария «path may not go through any obstacles»: проверить отрезок по всем расширенным препятствиям.
			for ( k = 0; k < numObstacles; k++ ) {
				// if the movement vector intersects the expanded obstacle bounds
				// [EN] Existing comment "if the movement vector intersects the expanded obstacle bounds" translated: segment start->reach end intersects obstacle box? / [RU] Перевод комментария «if the movement vector intersects the expanded obstacle bounds»: отрезок start->end связи пересекает бокс препятствия?
				if ( obstacles[k].expAbsBounds.LineIntersection( curUpdate->start, reach->end ) ) {
					// [EN] Stop obstacle loop on first intersection. / [RU] Прекратить цикл препятствий при первом пересечении.
					break;
				}
			}
			// [EN] Segment intersects some obstacle? / [RU] Отрезок пересекает какое-то препятствие?
			if ( k < numObstacles ) {
				// [EN] Skip path through obstacle. / [RU] Пропустить путь через препятствие.
				continue;
			}

			// [EN] Store best known travel time to next area. / [RU] Сохранить лучшее время до следующей области.
			goalAreaTravelTimes[nextAreaNum] = t;
			// [EN] Get reusable update slot for next area. / [RU] Взять слот обновления для следующей области.
			nextUpdate = &areaUpdate[nextAreaNum];
			// [EN] Set update area number. / [RU] Задать область обновления.
			nextUpdate->areaNum = nextAreaNum;
			// [EN] Store accumulated time t. / [RU] Сохранить накопленное время t.
			nextUpdate->tmpTravelTime = t;
			// [EN] Continue exploration from reach end point. / [RU] Продолжить обход из конца связи.
			nextUpdate->start = reach->end;

			// if we are not allowed to fly
			// [EN] Existing comment "if we are not allowed to fly" translated: apply ground ledge penalty if flying forbidden. / [RU] Перевод комментария «if we are not allowed to fly»: штраф обрывов, если полёт запрещён.
			if ( badTravelFlags & TFL_FLY ) {
				// avoid areas near ledges
				// [EN] Existing comment "avoid areas near ledges" translated: next area has AREA_LEDGE? / [RU] Перевод комментария «avoid areas near ledges»: у следующей области флаг AREA_LEDGE?
				if ( file->GetArea( nextAreaNum ).flags & AREA_LEDGE ) {
					// [EN] Add ledge penalty to next update's time. / [RU] Добавить штраф обрыва к времени следующего обновления.
					nextUpdate->tmpTravelTime += LEDGE_TRAVELTIME_PANALTY;
				}
			}

			// [EN] Update not already queued? / [RU] Элемент ещё не в очереди?
			if ( !nextUpdate->isInList ) {
				// [EN] No next node (append). / [RU] Следующего узла нет (в хвост).
				nextUpdate->next = NULL;
				// [EN] Previous is queue tail. / [RU] Предыдущий — хвост очереди.
				nextUpdate->prev = updateListEnd;
				// [EN] Non-empty queue? / [RU] Очередь непуста?
				if ( updateListEnd ) {
					// [EN] Tail links to nextUpdate. / [RU] Хвост ссылается на nextUpdate.
					updateListEnd->next = nextUpdate;
				// [EN] Queue was empty. / [RU] Очередь была пуста.
				} else {
					// [EN] nextUpdate becomes head. / [RU] nextUpdate становится головой.
					updateListStart = nextUpdate;
				}
				// [EN] nextUpdate becomes tail. / [RU] nextUpdate становится хвостом.
				updateListEnd = nextUpdate;
				// [EN] Mark queued. / [RU] Пометить в очереди.
				nextUpdate->isInList = true;
			}

			// don't put goal near a ledge
			// [EN] Existing comment "don't put goal near a ledge" translated: only consider goal areas without AREA_LEDGE flag. / [RU] Перевод комментария «don't put goal near a ledge»: рассматривать как цель только области без флага AREA_LEDGE.
			if ( !( nextArea->flags & AREA_LEDGE ) ) {

				// add travel time through the area
				// [EN] Existing comment "add travel time through the area" translated: add time from reach end to next area center. / [RU] Перевод комментария «add travel time through the area»: добавить время от конца связи до центра следующей области.
				t += AreaTravelTime( reach->toAreaNum, reach->end, nextArea->center );

				// [EN] First candidate or better total time than current best? / [RU] Первый кандидат или лучшее суммарное время?
				if ( !bestTravelTime || t < bestTravelTime ) {
					// if the area is not visible to the target
					// [EN] Existing comment "if the area is not visible to the target" translated: actual check is callback.TestArea filter on destination area. / [RU] Перевод комментария «if the area is not visible to the target»: фактически проверяется фильтр callback.TestArea для области назначения.
					if ( callback.TestArea( this, reach->toAreaNum ) ) {
						// [EN] Record best goal travel time. / [RU] Запомнить лучшее время до цели.
						bestTravelTime = t;
						// [EN] Record best goal area number. / [RU] Запомнить номер лучшей области-цели.
						bestAreaNum = reach->toAreaNum;
					}
				}
			}
		}
	}

	// [EN] Any acceptable goal area found? / [RU] Найдена подходящая область-цель?
	if ( bestAreaNum ) {
		// [EN] Output best area number. / [RU] Выдать номер лучшей области.
		goal.areaNum = bestAreaNum;
		// [EN] Output goal world position = area center. / [RU] Выдать мировую позицию цели = центр области.
		goal.origin = AreaCenter( bestAreaNum );
		// [EN] Goal successfully found. / [RU] Цель успешно найдена.
		return true;
	}

	// [EN] No acceptable reachable area found. / [RU] Подходящая достижимая область не найдена.
	return false;
}
