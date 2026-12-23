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

#ifndef __GAME_PVS_H__
#define __GAME_PVS_H__

/*
===================================================================================

[EN] File overview (Pvs.h): declares idPVS, the Potentially Visible Set calculator
     for the current map. The world is split into areas connected by portals; for
     every area the engine precomputes a bit string (one bit per area) telling
     which other areas can be seen through the portals. Game code allocates
     temporary 'current PVS' handles to test whether a target point, bounds or
     area is potentially visible from a source (entity culling, AI checks,
     security cameras, network relevancy). Terms: PVS = Potentially Visible Set,
     a conservative precomputed visibility bit set; area = convex region of the
     world collision model; portal = boundary surface/opening linking two areas;
     handle = {slot index i, stamp h} pair identifying one of the MAX_CURRENT_PVS
     mutable scratch slots.

[RU] Обзор файла (Pvs.h): объявляет idPVS — вычислитель потенциально видимого
     множества (PVS) для текущей карты. Мир разбит на области (area),
     соединённые порталами; для каждой области заранее считается битовая строка
     (один бит на область), какие другие области можно увидеть через порталы.
     Игровой код берёт временные дескрипторы «текущего PVS» и проверяет, потенциально
     видима ли цель (точка, габариты или область) из источника (отсечение
     сущностей, проверки ИИ, камеры слежения, сетевая релевантность). Термины:
     PVS — потенциально видимое множество, консервативный заранее посчитанный
     набор бит видимости; область — выпуклый участок коллизионной модели мира;
     портал — поверхность/проём между двумя областями; дескриптор (handle) —
     пара {индекс слота i, метка h}, задающая один из MAX_CURRENT_PVS временных
     слотов.

===================================================================================
*/
// [EN] (translation of the existing comment) Original note: "PVS. Note: mirrors and other special view portals are not taken into account"
// [RU] (перевод существующего комментария) Исходная заметка: «PVS. Примечание: зеркала и другие специальные порталы вида не учитываются».
/*
===================================================================================

	PVS

	Note: mirrors and other special view portals are not taken into account

===================================================================================
*/


/*
====================
[EN] pvsHandle_t: lightweight handle identifying one allocated 'current PVS' slot
     inside idPVS. Slots live in the mutable currentPVS[MAX_CURRENT_PVS] array;
     the handle is returned by SetupCurrentPVS()/MergeCurrentPVS() and passed to
     InCurrentPVS()/FreeCurrentPVS(). The pair (i, h) also guards against using a
     stale handle after its slot was freed and reallocated.
[RU] pvsHandle_t: лёгкий дескриптор одного выделенного слота «текущего PVS»
     внутри idPVS. Слоты находятся в изменяемом массиве currentPVS[MAX_CURRENT_PVS];
     дескриптор возвращают SetupCurrentPVS()/MergeCurrentPVS(), а принимают
     InCurrentPVS()/FreeCurrentPVS(). Пара (i, h) также защищает от использования
     устаревшего дескриптора после освобождения и повторного занятия слота.
====================
*/
typedef struct pvsHandle_s {
// [EN] i: index (0..MAX_CURRENT_PVS-1) into idPVS::currentPVS selecting the slot that stores this PVS; -1 marks a free slot. Original inline note: "index to current pvs".
// [RU] i: индекс (0..MAX_CURRENT_PVS-1) в idPVS::currentPVS, выбирающий слот с этим PVS; -1 означает свободный слот. Исходная пометка: «индекс к текущему pvs».
	int					i;			// index to current pvs
// [EN] h: unsigned generation/hash stamp paired with the slot (derived from the source area or XOR of merged area/keys); copied into the slot on allocation and compared on every use so stale handles are rejected. Original inline note: "handle for current pvs".
// [RU] h: беззнаковая метка поколения/хэш в паре со слотом (берётся из области-источника или XOR ключей при слиянии); копируется в слот при выделении и сверяется при каждом обращении, чтобы отвергать устаревшие дескрипторы. Исходная пометка: «дескриптор для текущего pvs».
	unsigned int		h;			// handle for current pvs
} pvsHandle_t;


/*
====================
[EN] pvsCurrent_t: one slot of the mutable current-PVS pool. Combines the slot's own handle (i = slot index or -1, h = stamp) with the bit string of visible areas currently stored in that slot.
[RU] pvsCurrent_t: один слот изменяемого пула текущих PVS. Хранит собственный дескриптор слота (i = индекс слота или -1, h = метка) и битовую строку видимых областей, currently записанную в этот слот.
====================
*/
typedef struct pvsCurrent_s {
// [EN] handle: the slot's own identifier; handle.i is the slot index or -1 when the slot is free, handle.h is the generation stamp that callers must present. Original inline note: "current pvs handle".
// [RU] handle: собственный идентификатор слота; handle.i — индекс слота или -1, если слот свободен, handle.h — метка поколения, которую должны предъявлять вызывающие. Исходная пометка: «дескриптор текущего pvs».
	pvsHandle_t			handle;		// current pvs handle
// [EN] pvs: pointer to a byte array of areaVisBytes bytes forming a bit set over all numAreas areas (bit a set => area a is in the PVS). Allocated per slot in idPVS::Init() and freed in Shutdown(). Original inline note: "current pvs bit string".
// [RU] pvs: указатель на массив байтов размером areaVisBytes — битовое множество по всем numAreas областям (бит a установлен => область a входит в PVS). Выделяется на слот в idPVS::Init() и освобождается в Shutdown(). Исходная пометка: «битовая строка текущего pvs».
	byte *				pvs;		// current pvs bit string
} pvsCurrent_t;

// [EN] MAX_CURRENT_PVS: capacity (8) of the per-idPVS pool of simultaneously allocated current-PVS handles. Original inline note: "must be a power of 2". If all slots are busy, AllocCurrentPVS() raises gameLocal.Error("no free PVS left").
// [RU] MAX_CURRENT_PVS: ёмкость (8) пула одновременно выделенных дескрипторов текущего PVS в одном idPVS. Исходная пометка: «должно быть степенью двойки». Если все слоты заняты, AllocCurrentPVS() вызывает gameLocal.Error("no free PVS left").
#define MAX_CURRENT_PVS		8		// must be a power of 2

// [EN] pvsType_t: selects which precomputed visibility variant SetupCurrentPVS() puts into the handle.
// [RU] pvsType_t: выбирает вариант заранее посчитанной видимости, который SetupCurrentPVS() кладёт в дескриптор.
typedef enum {
// [EN] PVS_NORMAL (= 0): normal PVS computed through portals (idPVS::Init areaPVS), further filtered so only areas topologically connected to the source via portals that do not block view (PS_BLOCK_VIEW) remain. Original inline note: "PVS through portals taking portal states into account".
// [RU] PVS_NORMAL (= 0): обычный PVS, посчитанный через порталы (таблица areaPVS из idPVS::Init), дополнительно отфильтрованный: остаются только области, топологически связанные с источником через порталы, не блокирующие вид (PS_BLOCK_VIEW). Исходная пометка: «PVS через порталы с учётом состояний порталов».
	PVS_NORMAL				= 0,	// PVS through portals taking portal states into account
// [EN] PVS_ALL_PORTALS_OPEN (= 1): uses the raw precomputed areaPVS without the connected-area filtering, i.e. treats every portal as open/visible. Original inline note: "PVS through portals assuming all portals are open".
// [RU] PVS_ALL_PORTALS_OPEN (= 1): использует исходную таблицу areaPVS без фильтрации по связности, то есть считает все порталы открытыми/видимыми. Исходная пометка: «PVS через порталы в предположении, что все порталы открыты».
	PVS_ALL_PORTALS_OPEN	= 1,	// PVS through portals assuming all portals are open
// [EN] PVS_CONNECTED_AREAS (= 2): ignores thin-line visibility and instead returns all areas in the same topologically connected component as the source (starts from all bits set, then clears areas not reachable through non-view-blocking portals). Original inline note: "PVS considering all topologically connected areas visible".
// [RU] PVS_CONNECTED_AREAS (= 2): игнорирует точную видимость через проёмы и возвращает все области одной топологически связной компоненты с источником (сначала все биты установлены, затем сбрасываются области, недостижимые через порталы, не блокирующие вид). Исходная пометка: «PVS, где видимыми считаются все топологически связные области».
	PVS_CONNECTED_AREAS		= 2		// PVS considering all topologically connected areas visible
} pvsType_t;


/*
====================
[EN] idPVS: owns the precomputed visibility data for the current map and the
     mutable pool of temporary current-PVS handles. Lifecycle: one instance lives
     in idGameLocal (gameLocal.pvs); Init() is called after the map/render world
     exists, Shutdown() frees all arrays (also called from ~idPVS). Queries are
     const but use mutable scratch slots; always pair SetupCurrentPVS()/
     MergeCurrentPVS() with FreeCurrentPVS() to avoid running out of the 8 slots.
[RU] idPVS: владеет заранее посчитанными данными видимости текущей карты и
     изменяемым пулом временных дескрипторов текущего PVS. Жизненный цикл: один
     экземпляр живёт в idGameLocal (gameLocal.pvs); Init() вызывается после
     создания карты/мира рендера, Shutdown() освобождает все массивы (также
     вызывается из ~idPVS). Запросы const, но используют изменяемые слоты;
     всегда освобождайте SetupCurrentPVS()/MergeCurrentPVS() через FreeCurrentPVS(),
     иначе кончатся 8 слотов.
====================
*/
class idPVS {
public:
/*
====================
[EN] idPVS: constructor. Zeroes numAreas/numPortals, sets connectedAreas/areaQueue/areaPVS to NULL, pvsAreas/pvsPortals to NULL and marks all currentPVS slots free (handle.i = -1, handle.h = 0, pvs = NULL). Nothing is allocated until Init().
[RU] idPVS: конструктор. Обнуляет numAreas/numPortals, задаёт connectedAreas/areaQueue/areaPVS в NULL, pvsAreas/pvsPortals в NULL и помечает все слоты currentPVS свободными (handle.i = -1, handle.h = 0, pvs = NULL). Ничего не выделяется до Init().
====================
*/
						idPVS( void );
/*
====================
[EN] ~idPVS: destructor. Calls Shutdown() to free all dynamic PVS data and scratch arrays.
[RU] ~idPVS: деструктор. Вызывает Shutdown(), освобождая все динамические данные PVS и временные массивы.
====================
*/
						~idPVS( void );
						// setup for the current map
/*
====================
[EN] Init: (re)builds PVS data for the current map. Calls Shutdown(), reads numAreas from gameRenderWorld (returns if <= 0), allocates connectedAreas/areaQueue/areaPVS, counts portals, allocates the currentPVS bit strings, then runs CreatePVSData -> FrontPortalPVS -> CopyPortalPVSToMightSee -> PassagePVS -> AreaPVSFromPortalPVS -> DestroyPVSData and prints timing/area/portal/data-size statistics.
[RU] Init: (пере)строит данные PVS для текущей карты. Вызывает Shutdown(), берёт numAreas из gameRenderWorld (выходит, если <= 0), выделяет connectedAreas/areaQueue/areaPVS, считает порталы, выделяет битовые строки currentPVS, затем выполняет CreatePVSData -> FrontPortalPVS -> CopyPortalPVSToMightSee -> PassagePVS -> AreaPVSFromPortalPVS -> DestroyPVSData и печатает статистику времени/областей/порталов/объёма данных.
====================
*/
	void				Init( void );
/*
====================
[EN] Shutdown: frees all arrays owned by idPVS (connectedAreas, areaQueue, areaPVS and every currentPVS[i].pvs bit string) and sets pointers to NULL. Safe to call repeatedly; numAreas/numPortals are left as values.
[RU] Shutdown: освобождает все массивы idPVS (connectedAreas, areaQueue, areaPVS и битовую строку currentPVS[i].pvs каждого слота) и обнуляет указатели. Можно вызывать повторно; значения numAreas/numPortals остаются.
====================
*/
	void				Shutdown( void );
						// get the area(s) the source is in
/*
====================
[EN] GetPVSArea: returns the area index containing a world-space point (queries the render world's PointInArea).
     @param point [EN] world-space point to locate (world units).
     @param point [RU] точка мирового пространства (мировые юниты).
     @return [EN] area index 0..numAreas-1, or -1 when the point is outside the map/areas.
     @return [RU] индекс области 0..numAreas-1 или -1, если точка вне карты/областей.
[RU] GetPVSArea: возвращает индекс области, содержащей точку мирового пространства (через PointInArea мира рендера).
====================
*/
	int					GetPVSArea( const idVec3 &point ) const;		// returns the area number
/*
====================
[EN] GetPVSAreas: finds all areas overlapped by a world-space bounding box (render world's BoundsInAreas) and writes their indices into the caller's array.
     @param bounds [EN] world-space bounding box to test (world units).
     @param bounds [RU] мировой ограничивающий бокс для проверки (мировые юниты).
     @param areas [EN] output array receiving up to maxAreas area indices.
     @param areas [RU] выходной массив для до maxAreas индексов областей.
     @param maxAreas [EN] capacity of the areas array.
     @param maxAreas [RU] ёмкость массива areas.
     @return [EN] number of area indices written to areas (0 when none).
     @return [RU] количество записанных в areas индексов областей (0, если нет).
[RU] GetPVSAreas: находит все области, пересекаемые мировым боксом (BoundsInAreas мира рендера), и записывает их индексы в массив вызывающего.
====================
*/
	int					GetPVSAreas( const idBounds &bounds, int *areas, int maxAreas ) const;	// returns number of areas
						// setup current PVS for the source
/*
====================
[EN] SetupCurrentPVS (point overload): finds the area containing the world-space source point and sets up a current-PVS handle for it with the requested visibility type. If the point is outside all areas the resulting bit set is all zero.
     @param source [EN] world-space source point (world units).
     @param source [RU] точка-источник в мировом пространстве (мировые юниты).
     @param type [EN] visibility variant to compute (defaults to PVS_NORMAL).
     @param type [RU] вариант видимости (по умолчанию PVS_NORMAL).
     @return [EN] handle to a newly allocated currentPVS slot; release it with FreeCurrentPVS().
     @return [RU] дескриптор только что занятого слота currentPVS; освободите его через FreeCurrentPVS().
[RU] SetupCurrentPVS (перегрузка точкой): находит область, содержащую точку-источник в мировом пространстве, и создаёт дескриптор текущего PVS для неё с указанным типом видимости. Если точка вне всех областей, набор бит будет нулевым.
====================
*/
	pvsHandle_t			SetupCurrentPVS( const idVec3 &source, const pvsType_t type = PVS_NORMAL ) const;
/*
====================
[EN] SetupCurrentPVS (bounds overload): collects all areas overlapped by the world-space bounds (up to MAX_BOUNDS_AREAS internally) and merges their PVS into one handle (see the areas-array overload).
     @param source [EN] world-space bounding box acting as the visibility source.
     @param source [RU] мировой бокс, выступающий источником видимости.
     @param type [EN] visibility variant to compute (defaults to PVS_NORMAL).
     @param type [RU] вариант видимости (по умолчанию PVS_NORMAL).
     @return [EN] handle to a newly allocated currentPVS slot; release it with FreeCurrentPVS().
     @return [RU] дескриптор только что занятого слота currentPVS; освободите его через FreeCurrentPVS().
[RU] SetupCurrentPVS (перегрузка боксом): собирает все области, пересекаемые мировым боксом (внутри до MAX_BOUNDS_AREAS), и объединяет их PVS в один дескриптор (см. перегрузку массивом областей).
====================
*/
	pvsHandle_t			SetupCurrentPVS( const idBounds &source, const pvsType_t type = PVS_NORMAL ) const;
/*
====================
[EN] SetupCurrentPVS (single-area overload): fills a current-PVS handle for one source area. Computes the bit set according to type: PVS_NORMAL uses the precomputed areaPVS filtered by GetConnectedAreas(), PVS_ALL_PORTALS_OPEN returns the unfiltered precomputed areaPVS, PVS_CONNECTED_AREAS starts with all bits set and clears unconnected areas. An invalid area index yields an all-zero set.
     @param sourceArea [EN] source area index (0..numAreas-1), or invalid for an empty set.
     @param sourceArea [RU] индекс области-источника (0..numAreas-1) или некорректный для пустого набора.
     @param type [EN] visibility variant to compute (defaults to PVS_NORMAL).
     @param type [RU] вариант видимости (по умолчанию PVS_NORMAL).
     @return [EN] handle to a newly allocated currentPVS slot; release it with FreeCurrentPVS().
     @return [RU] дескриптор только что занятого слота currentPVS; освободите его через FreeCurrentPVS().
[RU] SetupCurrentPVS (перегрузка одной областью): заполняет дескриптор текущего PVS для одной области-источника. Набор бит зависит от type: PVS_NORMAL берёт заранее посчитанный areaPVS и фильтрует по GetConnectedAreas(); PVS_ALL_PORTALS_OPEN возвращает areaPVS без фильтра; PVS_CONNECTED_AREAS начинает со всех единиц и сбрасывает несвязанные области. Некорректный индекс области даёт нулевой набор.
====================
*/
	pvsHandle_t			SetupCurrentPVS( const int sourceArea, const pvsType_t type = PVS_NORMAL ) const;
/*
====================
[EN] SetupCurrentPVS (multiple-areas overload): builds the combined PVS for a source entity occupying several areas. XORs the area indices into the handle stamp, merges the precomputed PVS rows (or starts all-ones for PVS_CONNECTED_AREAS), then for PVS_NORMAL/connected mode collects GetConnectedAreas() from every source area and clears bits of unconnected areas. The all-portals-open type returns right after the merge; empty/invalid input yields an all-zero set.
     @param sourceAreas [EN] array of source area indices (numSourceAreas entries).
     @param sourceAreas [RU] массив индексов исходных областей (numSourceAreas элементов).
     @param numSourceAreas [EN] number of entries in sourceAreas; 0 yields an empty set.
     @param numSourceAreas [RU] число элементов в sourceAreas; 0 даёт пустое множество.
     @param type [EN] visibility variant to compute (defaults to PVS_NORMAL).
     @param type [RU] вариант видимости (по умолчанию PVS_NORMAL).
     @return [EN] handle to a newly allocated currentPVS slot; release it with FreeCurrentPVS().
     @return [RU] дескриптор только что занятого слота currentPVS; освободите его через FreeCurrentPVS().
[RU] SetupCurrentPVS (перегрузка несколькими областями): строит общий PVS для источника, занимающего несколько областей. XOR-ит индексы областей в метку дескриптора, объединяет строки заранее посчитанного PVS (или начинает со всех единиц для PVS_CONNECTED_AREAS), затем для PVS_NORMAL/связного режима собирает GetConnectedAreas() от каждой исходной области и сбрасывает биты несвязанных. Режим «все порталы открыты» выходит сразу после объединения; пустой/некорректный вход даёт нулевой набор.
====================
*/
	pvsHandle_t			SetupCurrentPVS( const int *sourceAreas, const int numSourceAreas, const pvsType_t type = PVS_NORMAL ) const;
/*
====================
[EN] MergeCurrentPVS: allocates a new current-PVS slot whose bit set is the bitwise OR of pvs1 and pvs2 (visible areas of either source). Both input handles must be valid; they are not freed by this call. The new slot's stamp is pvs1.h ^ pvs2.h. Raises gameLocal.Error() on invalid handles or when no free slot remains.
     @param pvs1 [EN] first valid current-PVS handle.
     @param pvs1 [RU] первый валидный дескриптор текущего PVS.
     @param pvs2 [EN] second valid current-PVS handle.
     @param pvs2 [RU] второй валидный дескриптор текущего PVS.
     @return [EN] handle to the newly allocated merged PVS slot; free it with FreeCurrentPVS().
     @return [RU] дескриптор нового объединённого слота PVS; освободите его через FreeCurrentPVS().
[RU] MergeCurrentPVS: занимает новый слот currentPVS, битовый набор которого — побитовое ИЛИ pvs1 и pvs2 (видимые области любого из источников). Оба входных дескриптора должны быть валидны и не освобождаются этим вызовом. Метка нового слота = pvs1.h ^ pvs2.h. При неверных дескрипторах или нехватке слотов вызывает gameLocal.Error().
====================
*/
	pvsHandle_t			MergeCurrentPVS( pvsHandle_t pvs1, pvsHandle_t pvs2 ) const;
/*
====================
[EN] FreeCurrentPVS: releases the currentPVS slot referenced by handle (sets its internal handle.i to -1 so it can be reused). Validates i range and stamp h; raises gameLocal.Error() for an invalid handle.
     @param handle [EN] handle returned earlier by SetupCurrentPVS()/MergeCurrentPVS().
     @param handle [RU] дескриптор, ранее возвращённый SetupCurrentPVS()/MergeCurrentPVS().
[RU] FreeCurrentPVS: освобождает слот currentPVS, на который указывает handle (ставит внутренний handle.i в -1, чтобы слот можно было занять снова). Проверяет диапазон i и метку h; при неверном дескрипторе вызывает gameLocal.Error().
====================
*/
	void				FreeCurrentPVS( pvsHandle_t handle ) const;
						// returns true if the target is within the current PVS
/*
====================
[EN] InCurrentPVS (point overload): tests whether the world-space target point lies in an area visible in the given PVS. Converts the point to its area via gameRenderWorld->PointInArea() (outside map => false). Raises gameLocal.Error() for an invalid handle.
     @param handle [EN] valid current-PVS handle representing the source visibility.
     @param handle [RU] валидный дескриптор текущего PVS с видимостью источника.
     @param target [EN] world-space target point to test (world units).
     @param target [RU] целевая точка мирового пространства для проверки (мировые юниты).
     @return [EN] true if the area containing target is marked visible in the PVS; false otherwise.
     @return [RU] true, если область, содержащая target, отмечена видимой в PVS; иначе false.
[RU] InCurrentPVS (перегрузка точкой): проверяет, лежит ли целевая точка мирового пространства в области, видимой в данном PVS. Переводит точку в область через gameRenderWorld->PointInArea() (вне карты => false). При неверном дескрипторе вызывает gameLocal.Error().
====================
*/
	bool				InCurrentPVS( const pvsHandle_t handle, const idVec3 &target ) const;
/*
====================
[EN] InCurrentPVS (bounds overload): tests whether any area overlapped by the world-space target bounds is marked visible in the given PVS (BoundsInAreas then bit lookup). Raises gameLocal.Error() for an invalid handle.
     @param handle [EN] valid current-PVS handle representing the source visibility.
     @param handle [RU] валидный дескриптор текущего PVS с видимостью источника.
     @param target [EN] world-space target bounds to test (world units).
     @param target [RU] целевой мировой бокс для проверки (мировые юниты).
     @return [EN] true if at least one area touched by the bounds is visible in the PVS.
     @return [RU] true, если хотя бы одна затронутая боксом область видима в PVS.
[RU] InCurrentPVS (перегрузка боксом): проверяет, отмечена ли видимой в данном PVS хотя бы одна область, пересекаемая мировым боксом цели (BoundsInAreas, затем проверка бита). При неверном дескрипторе вызывает gameLocal.Error().
====================
*/
	bool				InCurrentPVS( const pvsHandle_t handle, const idBounds &target ) const;
/*
====================
[EN] InCurrentPVS (area overload): tests one target area index against the PVS bit set. Out-of-range area indices (negative or >= numAreas) return false instead of erroring; invalid handle still raises gameLocal.Error().
     @param handle [EN] valid current-PVS handle representing the source visibility.
     @param handle [RU] валидный дескриптор текущего PVS с видимостью источника.
     @param targetArea [EN] target area index to look up.
     @param targetArea [RU] индекс целевой области для проверки.
     @return [EN] true if targetArea is 0..numAreas-1 and its bit is set in the PVS.
     @return [RU] true, если targetArea в 0..numAreas-1 и её бит установлен в PVS.
[RU] InCurrentPVS (перегрузка областью): проверяет один индекс целевой области по битовому набору PVS. Индексы вне диапазона (отрицательные или >= numAreas) дают false без ошибки; неверный дескриптор по-прежнему вызывает gameLocal.Error().
====================
*/
	bool				InCurrentPVS( const pvsHandle_t handle, const int targetArea ) const;
/*
====================
[EN] InCurrentPVS (array overload): returns true if any area in targetAreas is marked visible. Out-of-range area indices are skipped. Raises gameLocal.Error() for an invalid handle.
     @param handle [EN] valid current-PVS handle representing the source visibility.
     @param handle [RU] валидный дескриптор текущего PVS с видимостью источника.
     @param targetAreas [EN] array of target area indices (e.g. from GetPVSAreas()).
     @param targetAreas [RU] массив индексов целевых областей (например, из GetPVSAreas()).
     @param numTargetAreas [EN] number of entries in targetAreas.
     @param numTargetAreas [RU] число элементов в targetAreas.
     @return [EN] true if at least one valid target area is visible; false otherwise.
     @return [RU] true, если видима хотя бы одна корректная целевая область; иначе false.
[RU] InCurrentPVS (перегрузка массивом): возвращает true, если хотя бы одна область из targetAreas отмечена видимой. Индексы вне диапазона пропускаются. При неверном дескрипторе вызывает gameLocal.Error().
====================
*/
	bool				InCurrentPVS( const pvsHandle_t handle, const int *targetAreas, int numTargetAreas ) const;
						// draw all portals that are within the PVS of the source
/*
====================
[EN] DrawPVS (point overload): debug visualization. Builds a temporary current PVS from the source point, then draws the edges of all portals belonging to visible areas using gameRenderWorld->DebugLine (red for the source area, cyan for other visible areas). Frees the temporary handle before returning.
     @param source [EN] world-space source point (world units).
     @param source [RU] точка-источник в мировом пространстве (мировые юниты).
     @param type [EN] visibility variant to visualize (defaults to PVS_NORMAL).
     @param type [RU] вариант видимости для отображения (по умолчанию PVS_NORMAL).
[RU] DrawPVS (перегрузка точкой): отладочная визуализация. Строит временный текущий PVS от точки-источника и рисует рёбра всех порталов видимых областей через gameRenderWorld->DebugLine (красный для области-источника, голубой для остальных видимых). Перед выходом освобождает временный дескриптор.
====================
*/
	void				DrawPVS( const idVec3 &source, const pvsType_t type = PVS_NORMAL ) const;
/*
====================
[EN] DrawPVS (bounds overload): debug visualization for a multi-area source; finds the source areas with BoundsInAreas (up to MAX_BOUNDS_AREAS), builds the current PVS and draws portal edges of visible areas (red if the area is one of the source areas, cyan otherwise). Frees its temporary handle.
     @param source [EN] world-space source bounds (world units).
     @param source [RU] исходный мировой бокс (мировые юниты).
     @param type [EN] visibility variant to visualize (defaults to PVS_NORMAL).
     @param type [RU] вариант видимости для отображения (по умолчанию PVS_NORMAL).
[RU] DrawPVS (перегрузка боксом): отладочная визуализация для источника из нескольких областей; находит исходные области через BoundsInAreas (до MAX_BOUNDS_AREAS), строит текущий PVS и рисует рёбра порталов видимых областей (красный для исходных областей, голубой для остальных). Освобождает временный дескриптор.
====================
*/
	void				DrawPVS( const idBounds &source, const pvsType_t type = PVS_NORMAL ) const;
						// visualize the PVS the handle points to
/*
====================
[EN] DrawCurrentPVS: debug visualization of an already computed PVS handle: draws portal edges of every visible area (red for the source's own area, cyan for other visible areas). Raises gameLocal.Error() if the handle is invalid; returns silently if source is outside all areas.
     @param handle [EN] valid current-PVS handle whose visible areas should be drawn.
     @param handle [RU] валидный дескриптор текущего PVS, видимые области которого нужно нарисовать.
     @param source [EN] world-space source point used only to highlight its own area red.
     @param source [RU] точка-источник в мировом пространстве, нужна только для красной подсветки её области.
[RU] DrawCurrentPVS: отладочная визуализация уже вычисленного дескриптора PVS: рисует рёбра порталов каждой видимой области (красный для области самого источника, голубой для остальных видимых). При неверном дескрипторе вызывает gameLocal.Error(); если source вне всех областей, молча выходит.
====================
*/
	void				DrawCurrentPVS( const pvsHandle_t handle, const idVec3 &source ) const;

// [EN] ASYNC_WRITE_PVS: compile-time debug switch (defined in Game_local.h, default 0). The WritePVS/ReadPVS declarations below exist only when it is non-zero, enabling extra PVS consistency checks over the network.
// [RU] ASYNC_WRITE_PVS: отладочный переключатель времени компиляции (определён в Game_local.h, по умолчанию 0). Объявления WritePVS/ReadPVS ниже существуют только при ненулевом значении и включают дополнительную сетевую сверку PVS.
#if ASYNC_WRITE_PVS
/*
====================
[EN] WritePVS (only when ASYNC_WRITE_PVS is enabled): writes this handle's raw area PVS bit string (areaVisBytes bytes) into an idBitMsg for debug comparison on the remote side.
     @param handle [EN] current-PVS handle whose bit string is sent.
     @param handle [RU] дескриптор текущего PVS, чья битовая строка отправляется.
     @param msg [EN] bit message that receives currentPVS[handle.i].pvs bytes.
     @param msg [RU] битовое сообщение, в которое пишутся байты currentPVS[handle.i].pvs.
[RU] WritePVS (только при включённом ASYNC_WRITE_PVS): записывает сырую битовую строку PVS областей этого дескриптора (areaVisBytes байт) в idBitMsg для отладочного сравнения на удалённой стороне.
====================
*/
	void				WritePVS( const pvsHandle_t handle, idBitMsg &msg );
/*
====================
[EN] ReadPVS (only when ASYNC_WRITE_PVS is enabled): reads areaVisBytes bytes from a bit message (asserting areaVisBytes <= 256), compares them with the local handle's PVS and prints a diagnostic (with both PVSs) if they differ. Used for debugging client/server PVS mismatches.
     @param handle [EN] local current-PVS handle to compare against the received bytes.
     @param handle [RU] локальный дескриптор текущего PVS для сравнения с принятыми байтами.
     @param msg [EN] bit message containing the remote PVS bytes.
     @param msg [RU] битовое сообщение с байтами удалённого PVS.
[RU] ReadPVS (только при включённом ASYNC_WRITE_PVS): читает areaVisBytes байт из битового сообщения (проверяя areaVisBytes <= 256), сравнивает с локальным PVS дескриптора и при различии печатает диагностику (оба PVS). Используется для отладки расхождений PVS клиента и сервера.
====================
*/
	void				ReadPVS( const pvsHandle_t handle, const idBitMsg &msg );
#endif

private:
// [EN] numAreas: number of areas in the current map, read from gameRenderWorld->NumAreas() in Init(); sizes areaPVS, connectedAreas and areaQueue and the valid range for area indices. 0 when there is no map.
// [RU] numAreas: число областей текущей карты из gameRenderWorld->NumAreas(), читается в Init(); задаёт размеры areaPVS, connectedAreas, areaQueue и допустимый диапазон индексов областей. 0, если карты нет.
	int					numAreas;
// [EN] numPortals: total number of portals in the map (sum of NumPortalsInArea over all areas, see GetPortalCount()); determines the portal PVS bit string sizes and the length of the pvsPortals array.
// [RU] numPortals: общее число порталов карты (сумма NumPortalsInArea по всем областям, см. GetPortalCount()); задаёт размеры битовых строк PVS порталов и длину массива pvsPortals.
	int					numPortals;
// [EN] connectedAreas: dynamically allocated bool[numAreas] scratch array used by GetConnectedAreas() and SetupCurrentPVS() to mark areas reachable from a source without crossing view-blocking portals; zeroed before each use. Owned by idPVS, freed in Shutdown().
// [RU] connectedAreas: динамический временный массив bool[numAreas], используется GetConnectedAreas() и SetupCurrentPVS() для отметки областей, достижимых из источника без пересечения блокирующих вид порталов; обнуляется перед использованием. Принадлежит idPVS, освобождается в Shutdown().
	bool *				connectedAreas;
// [EN] areaQueue: dynamically allocated int[numAreas] BFS queue buffer filled by GetConnectedAreas() while flooding connected areas. Owned by idPVS, freed in Shutdown().
// [RU] areaQueue: динамический буфер очереди BFS int[numAreas], заполняется GetConnectedAreas() при обходе связных областей. Принадлежит idPVS, освобождается в Shutdown().
	int *				areaQueue;
// [EN] areaPVS: dynamically allocated table of numAreas rows, each areaVisBytes bytes: row a is the precomputed PVS bit set of area a (bit b set => area b can be seen from area a). Produced during Init() by AreaPVSFromPortalPVS() and used as the fast lookup source for SetupCurrentPVS(). Owned by idPVS, freed in Shutdown().
// [RU] areaPVS: динамическая таблица из numAreas строк по areaVisBytes байт: строка a — заранее посчитанный PVS области a (бит b установлен => область b видна из a). Строится в Init() функцией AreaPVSFromPortalPVS() и служит быстрым источником для SetupCurrentPVS(). Принадлежит idPVS, освобождается в Shutdown().
	byte *				areaPVS;
// [EN] (translation of the existing comment) Original note: current PVS for a specific source possibly taking portal states (open/closed) into account.
// [RU] (перевод существующего комментария) Исходная заметка: текущий PVS для конкретного источника, возможно с учётом состояний порталов (открыт/закрыт).
						// current PVS for a specific source possibly taking portal states (open/closed) into account
// [EN] currentPVS: mutable pool of MAX_CURRENT_PVS (8) temporary PVS slots. Each slot is either free (handle.i == -1) or stores a caller's PVS: a stamp handle.h and a pvs bit string allocated in Init(). Marked mutable because const query methods allocate/fill/free slots. Owned by idPVS (pvs buffers freed in Shutdown()).
// [RU] currentPVS: изменяемый пул из MAX_CURRENT_PVS (8) временных слотов PVS. Слот либо свободен (handle.i == -1), либо хранит PVS вызывающего: метку handle.h и битовую строку pvs, выделенную в Init(). Помечен mutable, так как const-методы запросов занимают/заполняют/освобождают слоты. Принадлежит idPVS (буферы pvs освобождаются в Shutdown()).
	mutable pvsCurrent_t currentPVS[MAX_CURRENT_PVS];
// [EN] (translation of the existing comment) Original note: used to create PVS.
// [RU] (перевод существующего комментария) Исходная заметка: используется для построения PVS.
						// used to create PVS
// [EN] portalVisBytes: size in bytes of one portal PVS bit string, aligned up to 32 bits: (((numPortals + 31) & ~31) >> 3). Computed in Init().
// [RU] portalVisBytes: размер в байтах одной битовой строки PVS порталов, выровненный до 32 бит: (((numPortals + 31) & ~31) >> 3). Вычисляется в Init().
	int					portalVisBytes;
// [EN] portalVisLongs: same portal PVS size expressed in long words (portalVisBytes / sizeof(long)) for fast OR loops in the recursion and merge code.
// [RU] portalVisLongs: тот же размер PVS порталов в словах long (portalVisBytes / sizeof(long)) для быстрых циклов побитового ИЛИ в рекурсии и объединении.
	int					portalVisLongs;
// [EN] areaVisBytes: size in bytes of one area PVS bit string, aligned up to 32 bits: (((numAreas + 31) & ~31) >> 3). Size of every currentPVS[i].pvs buffer and one row of areaPVS; computed in Init().
// [RU] areaVisBytes: размер в байтах одной битовой строки PVS областей, выровненный до 32 бит: (((numAreas + 31) & ~31) >> 3). Размер каждого буфера currentPVS[i].pvs и одной строки areaPVS; вычисляется в Init().
	int					areaVisBytes;
// [EN] areaVisLongs: area PVS size in long words (areaVisBytes / sizeof(long)) used for word-wise OR/merge loops over area rows.
// [RU] areaVisLongs: размер PVS областей в словах long (areaVisBytes / sizeof(long)) для пословных циклов ИЛИ/объединения строк областей.
	int					areaVisLongs;
// [EN] pvsPortals: temporary array of numPortals pvsPortal_t records built by CreatePVSData() from the render world's portals (destination area, winding, plane, bounds, passages, vis/mightSee bit strings) for the portal-to-portal visibility computation; freed by DestroyPVSData().
// [RU] pvsPortals: временный массив из numPortals записей pvsPortal_t, строится CreatePVSData() по порталам мира рендера (область назначения, контур, плоскость, габариты, проходы, битовые строки vis/mightSee) для расчёта видимости портал-портал; освобождается DestroyPVSData().
	struct pvsPortal_s *pvsPortals;
// [EN] pvsAreas: temporary array of numAreas pvsArea_t records holding each area's portal list, bounds and portal count, built together with pvsPortals by CreatePVSData() and freed by DestroyPVSData().
// [RU] pvsAreas: временный массив из numAreas записей pvsArea_t со списком порталов, габаритами и числом порталов каждой области, строится вместе с pvsPortals в CreatePVSData() и освобождается DestroyPVSData().
	struct pvsArea_s *	pvsAreas;

private:
/*
====================
[EN] GetPortalCount: helper that sums gameRenderWorld->NumPortalsInArea(i) over all render-world areas and returns the total number of portals (0 if no areas).
     @return [EN] total number of portals in the map.
     @return [RU] общее число порталов карты.
[RU] GetPortalCount: вспомогательный метод, суммирующий gameRenderWorld->NumPortalsInArea(i) по всем областям мира рендера и возвращающий общее число порталов (0, если областей нет).
====================
*/
	int					GetPortalCount( void ) const;
/*
====================
[EN] CreatePVSData: allocates and initializes the temporary pvsAreas/pvsPortals arrays from the render world: for every area and portal creates windings, bounds, planes, allocates vis and mightSee bit strings (portalVisBytes) and links each portal into its source area's list. Returns early when numPortals == 0.
[RU] CreatePVSData: выделяет и инициализирует временные массивы pvsAreas/pvsPortals по миру рендера: для каждой области и портала создаёт контуры, габариты, плоскости, выделяет битовые строки vis и mightSee (portalVisBytes) и привязывает портал к списку исходной области. При numPortals == 0 выходит сразу.
====================
*/
	void				CreatePVSData( void );
/*
====================
[EN] DestroyPVSData: frees everything allocated by CreatePVSData(): portal windings and vis/mightSee buffers, per-area portal lists, and the pvsAreas/pvsPortals arrays; nulls pointers.
[RU] DestroyPVSData: освобождает всё, что выделил CreatePVSData(): контуры порталов и буферы vis/mightSee, списки порталов областей и массивы pvsAreas/pvsPortals; обнуляет указатели.
====================
*/
	void				DestroyPVSData( void );
/*
====================
[EN] CopyPortalPVSToMightSee: copies each portal's computed vis bit string into its mightSee buffer, preparing the 'might see' sets used by the passage visibility pass.
[RU] CopyPortalPVSToMightSee: копирует посчитанную битовую строку vis каждого портала в его буфер mightSee, подготавливая множества «возможно видимых» для этапа видимости через проходы.
====================
*/
	void				CopyPortalPVSToMightSee( void ) const;
/*
====================
[EN] FloodFrontPortalPVS_r: recursive flood over the portals of areaNum starting from the given portal, propagating the set of portals visible from it through connected areas without crossing the source portal back; marks portal->mightSee (front portal PVS).
     @param portal [EN] starting portal whose mightSee set is being computed/filled.
     @param portal [RU] начальный портал, для которого вычисляется/заполняется mightSee.
     @param areaNum [EN] index of the area whose portals are traversed in this recursion step.
     @param areaNum [RU] индекс области, порталы которой обходятся на этом шаге рекурсии.
[RU] FloodFrontPortalPVS_r: рекурсивный обход порталов области areaNum от данного портала, распространяющий множество порталов, видимых из него, через связанные области без возврата через исходный портал; заполняет portal->mightSee (PVS «передних» порталов).
====================
*/
	void				FloodFrontPortalPVS_r( struct pvsPortal_s *portal, int areaNum ) const;
/*
====================
[EN] FrontPortalPVS: driver for the first visibility stage; calls FloodFrontPortalPVS_r() for every portal so each portal's mightSee contains all portals directly visible through the areas around it.
[RU] FrontPortalPVS: запускает первый этап видимости; вызывает FloodFrontPortalPVS_r() для каждого портала, чтобы mightSee каждого содержал все порталы, напрямую видимые через соседние области.
====================
*/
	void				FrontPortalPVS( void ) const;
/*
====================
[EN] FloodPassagePVS_r: recursive visibility flood through portals (source portal and current portal) using passage boundary planes and a stack of mightSee sets; returns a newly stacked pvsStack_s (or an existing one with updated bits) representing what is still potentially visible further along this passage stack.
     @param source [EN] portal where the visibility passage started.
     @param source [RU] портал, в котором начался проход видимости.
     @param portal [EN] current portal being visited in the recursion.
     @param portal [RU] текущий посещаемый портал рекурсии.
     @param prevStack [EN] previous passage stack entry whose mightSee is refined (NULL at the start).
     @param prevStack [RU] предыдущий элемент стека проходов, чей mightSee уточняется (NULL в начале).
     @return [EN] pointer to the stack entry carrying the refined mightSee set, or NULL when the passage sees nothing.
     @return [RU] указатель на элемент стека с уточнённым mightSee или NULL, если проход ничего не видит.
[RU] FloodPassagePVS_r: рекурсивный обход видимости через порталы (исходный портал и текущий портал) с использованием ограничивающих плоскостей прохода и стека множеств mightSee; возвращает новый элемент стека pvsStack_s (или обновлённый существующий), представляющий, что ещё потенциально видно дальше по этому стеку проходов.
====================
*/
	struct pvsStack_s *	FloodPassagePVS_r( struct pvsPortal_s *source, const struct pvsPortal_s *portal, struct pvsStack_s *prevStack ) const;
/*
====================
[EN] PassagePVS: driver for the full passage visibility pass; creates the passage bit sets (CreatePassages) and floods from every portal via FloodPassagePVS_r() to accumulate the final portal-to-portal vis bit strings, then frees temporary passages.
[RU] PassagePVS: запускает полный проход видимости через проходы; создаёт битовые наборы проходов (CreatePassages) и выполняет обход от каждого портала через FloodPassagePVS_r(), накапливая итоговые битовые строки vis портал-портал, затем освобождает временные проходы.
====================
*/
	void				PassagePVS( void ) const;
/*
====================
[EN] AddPassageBoundaries: computes the separating boundary planes between two portal windings (source and pass) that restrict the passage frustum. For each edge of source and vertex of pass it builds a separating plane keeping pass on the front side and source on the back; optionally flips clipping side; deduplicates planes already in bounds[] and appends new ones until maxBounds is reached (then warns "max passage boundaries.").
     @param source [EN] source portal winding (its edges define candidate separating planes).
     @param source [RU] контур исходного портала (его рёбра задают кандидаты разделяющих плоскостей).
     @param pass [EN] destination/target portal winding that must stay in front of each plane.
     @param pass [RU] контур целевого портала, который должен оставаться спереди каждой плоскости.
     @param flipClip [EN] if true, the generated plane normals/distances are negated to clip the opposite side.
     @param flipClip [RU] если true, нормали/расстояния сгенерированных плоскостей инвертируются для отсечения противоположной стороны.
     @param bounds [EN] in/out array of planes holding the current passage boundaries; new planes are appended.
     @param bounds [RU] входной/выходной массив плоскостей с текущими границами прохода; новые плоскости дописываются.
     @param numBounds [EN] in/out number of planes currently stored in bounds; incremented per new plane.
     @param numBounds [RU] входное/выходное число плоскостей в bounds; увеличивается на каждую новую.
     @param maxBounds [EN] capacity of the bounds array (MAX_PASSAGE_BOUNDS, 128); when full a warning is printed and no more planes are added.
     @param maxBounds [RU] ёмкость массива bounds (MAX_PASSAGE_BOUNDS, 128); при заполнении печатается предупреждение и новые плоскости не добавляются.
[RU] AddPassageBoundaries: вычисляет разделяющие ограничивающие плоскости между двумя контурами порталов (source и pass), сужающие «коридор» видимости. Для каждого ребра source и вершины pass строит разделяющую плоскость, оставляя pass спереди, а source сзади; при необходимости меняет сторону отсечения; отбрасывает уже имеющиеся в bounds[] плоскости и добавляет новые, пока не достигнут maxBounds (тогда предупреждает "max passage boundaries.").
====================
*/
	void				AddPassageBoundaries( const idWinding &source, const idWinding &pass, bool flipClip, idPlane *bounds, int &numBounds, int maxBounds ) const;
/*
====================
[EN] CreatePassages: for every portal allocates a pvsPassage_t array (one entry per portal of its destination area) so each portal-to-portal pair can cache whether it is a valid open passage, and fills the canSee bit sets by clipping the source and target portal windings against passage boundaries. (Large temporary allocation; used by PassagePVS and destroyed afterwards.)
[RU] CreatePassages: для каждого портала выделяет массив pvsPassage_t (по элементу на портал области назначения), чтобы для каждой пары порталов хранить, является ли она допустимым открытым проходом, и заполняет наборы бит canSee, отсекая контуры исходного и целевого порталов границами прохода. (Большая временная аллокация; используется PassagePVS и затем уничтожается.)
====================
*/
	void				CreatePassages( void ) const;
/*
====================
[EN] DestroyPassages: frees the pvsPassage_t arrays allocated per portal by CreatePassages().
[RU] DestroyPassages: освобождает массивы pvsPassage_t, выделенные для каждого портала в CreatePassages().
====================
*/
	void				DestroyPassages( void ) const;
/*
====================
[EN] AreaPVSFromPortalPVS: converts final portal visibility into the areaPVS table. For each area it ORs the vis sets of all its portals into the first portal, adds the area's own portals, marks every area reachable through a visible portal (via that portal's destination areaNum), and counts all visible (area,area) pairs.
     @return [EN] total number of visible area pairs counted (used for the average visibility statistic printed by Init()); 0 when there are no portals.
     @return [RU] общее число посчитанных видимых пар областей (для статистики средней видимости, печатаемой Init()); 0, если порталов нет.
[RU] AreaPVSFromPortalPVS: переводит итоговую видимость порталов в таблицу areaPVS. Для каждой области объединяет через ИЛИ множества vis всех её порталов в первый портал, добавляет собственные порталы области, отмечает все области, достижимые через видимый портал (по areaNum назначения портала), и считает все видимые пары (область, область).
====================
*/
	int					AreaPVSFromPortalPVS( void ) const;
/*
====================
[EN] GetConnectedAreas: BFS flood over portals starting at srcArea, marking in areas[] every area reachable without crossing a portal whose blockingBits include PS_BLOCK_VIEW (portals that block the view). Uses the scratch queue areaQueue and the caller's bool array, which is assumed to be initialized to false (sets areas[srcArea] = true itself).
     @param srcArea [EN] starting area index.
     @param srcArea [RU] индекс начальной области.
     @param connectedAreas [EN] in/out bool array of numAreas flags; must be initialized to false on entry, reachable areas become true.
     @param connectedAreas [RU] входной/выходной массив флагов bool на numAreas; на входе должен быть обнулён, достижимые области становятся true.
[RU] GetConnectedAreas: обход в ширину по порталам от srcArea, отмечает в areas[] все области, достижимые без пересечения портала, у которого blockingBits содержат PS_BLOCK_VIEW (порталы, блокирующие вид). Использует временную очередь areaQueue и массив вызывающего, который должен быть заранее обнулён (сам ставит areas[srcArea] = true).
====================
*/
	void				GetConnectedAreas( int srcArea, bool *connectedAreas ) const;
/*
====================
[EN] AllocCurrentPVS: finds the first free currentPVS slot (handle.i == -1), stores the slot index in handle.i and the given stamp h in handle.h, and returns the handle. If all MAX_CURRENT_PVS slots are busy, calls gameLocal.Error("no free PVS left") and returns an invalid handle {-1, 0}.
     @param h [EN] generation/hash stamp to store in the allocated slot (compared later to validate handles).
     @param h [RU] метка поколения/хэш для записи в занятый слот (сверяется позже при проверке дескрипторов).
     @return [EN] handle with i = slot index and h = given stamp; {-1, 0} only after an error.
     @return [RU] дескриптор с i = индекс слота и h = переданная метка; {-1, 0} — только после ошибки.
[RU] AllocCurrentPVS: находит первый свободный слот currentPVS (handle.i == -1), записывает индекс слота в handle.i и переданную метку h в handle.h и возвращает дескриптор. Если все MAX_CURRENT_PVS слотов заняты, вызывает gameLocal.Error("no free PVS left") и возвращает невалидный дескриптор {-1, 0}.
====================
*/
	pvsHandle_t			AllocCurrentPVS( unsigned int h ) const;
};

#endif /* !__GAME_PVS_H__ */
