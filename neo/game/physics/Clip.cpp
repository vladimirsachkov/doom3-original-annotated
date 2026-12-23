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

	[EN] File overview (Clip.cpp): implementation of idClipModel (a collision
	     shape: cached trace model, map collision model or render model) and idClip
	     (the collision world: BSP sector tree + trace/contact/contents queries).
	     This file contains:
	       - the global trace-model cache (traceModelCache/traceModelHash) and its
	         hash/refcount bookkeeping and savegame serialisation;
	       - idClipModel lifecycle: constructors, LoadModel overloads, Link/Unlink
	         into the sector tree, save/restore, Handle() and GetMassProperties();
	       - idClip: sector-tree construction (CreateClipSectors_r), broad-phase
	         queries over the tree, Translation/Rotation/Motion sweeps against world
	         + entities + render models, Contacts, Contents, single-model wrappers,
	         contact-feature extraction and debug drawing/stats.
	     Terms / Термины:
	       * clip model (idClipModel): a collision shape with pose, bounds and
	         content flags, registered in the clip sector tree.
	         [RU] клип-модель: форма столкновений с позой, границами и флагами
	         contents, зарегистрированная в дереве клип-секторов.
	       * trace model (idTraceModel): convex polygonal shape built in code;
	         stored once per unique shape in the ref-counted trace-model cache.
	         [RU] trace-модель: выпуклая полигональная форма из кода; хранится по
	         одной записи на уникальную форму в кэше со счётчиком ссылок.
	       * collision model (cmHandle_t): brush/BSP geometry owned by
	         collisionModelManager (neo/cm); handle 0 is the world model, -1 invalid.
	         [RU] collision-модель: геометрия брашей/BSP в collisionModelManager
	         (neo/cm); хендл 0 — модель мира, -1 — неверный.
	       * render model: visual mesh in gameRenderWorld identified by
	         renderModelHandle; traced exactly with gameRenderWorld->ModelTrace.
	         [RU] render-модель: визуальная сетка в gameRenderWorld с хендлом
	         renderModelHandle; трассируется точно через gameRenderWorld->ModelTrace.
	       * contents / contentMask: bit flags like CONTENTS_SOLID, CONTENTS_BODY,
	         CONTENTS_TRIGGER, CONTENTS_RENDERMODEL (see Material.h contentsFlags_t).
	         [RU] contents / contentMask: битовые флаги CONTENTS_SOLID, CONTENTS_BODY,
	         CONTENTS_TRIGGER, CONTENTS_RENDERMODEL (см. contentsFlags_t в Material.h).
	       * trace_t / contactInfo_t: result of a sweep / one contact point with
	         point, normal, dist, contents, material, entityNum and clip-model id.
	         [RU] trace_t / contactInfo_t: результат свипа / одна точка контакта с
	         point, normal, dist, contents, material, entityNum и id клип-модели.
	       * sector tree: binary BSP over worldBounds (MAX_SECTORS nodes, depth
	         MAX_SECTOR_DEPTH); leaves store doubly linked lists of clipLink_t.
	         [RU] дерево секторов: двоичное BSP над worldBounds (MAX_SECTORS узлов,
	         глубина MAX_SECTOR_DEPTH); листья хранят двусвязные списки clipLink_t.
	       * passEntity: entity ignored by a query together with projectiles whose
	         clip model owner field points to it or to its passOwner.
	         [RU] passEntity: сущность, игнорируемая запросом вместе со снарядами,
	         чьё поле owner указывает на неё или на её passOwner.
	       * MAX_GENTITIES = 1<<GENTITYNUM_BITS = 2048 (Game_local.h): capacity of
	         temporary candidate arrays; ENTITYNUM_WORLD / ENTITYNUM_NONE special
	         entity numbers.
	         [RU] MAX_GENTITIES = 1<<GENTITYNUM_BITS = 2048 (Game_local.h): ёмкость
	         временных массивов кандидатов; ENTITYNUM_WORLD / ENTITYNUM_NONE —
	         специальные номера сущностей.

===============================================================================
*/
#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

// [EN] MAX_SECTOR_DEPTH: depth of the clip-sector BSP tree (root depth 0, leaves
//      at depth 12). Deeper = tighter leaf bounds (fewer candidates per leaf) but
//      more nodes/memory and longer traversal; 12 is fixed in original Doom 3.
// [RU] MAX_SECTOR_DEPTH: глубина BSP-дерева клип-секторов (корень — 0, листья —
//      12). Глубже — точнее границы листьев (меньше кандидатов в листе), но
//      больше узлов/памяти и длиннее обход; 12 зафиксировано в оригинале Doom 3.
#define	MAX_SECTOR_DEPTH				12
// [EN] MAX_SECTORS: total nodes in a complete binary tree of depth MAX_SECTOR_DEPTH
//      = 2^(MAX_SECTOR_DEPTH+1)-1 = 2^13-1 = 8191. The clipSectors array is
//      allocated once with exactly this many nodes.
// [RU] MAX_SECTORS: общее число узлов полного двоичного дерева глубины
//      MAX_SECTOR_DEPTH = 2^(MAX_SECTOR_DEPTH+1)-1 = 2^13-1 = 8191. Массив
//      clipSectors один раз выделяется ровно на столько узлов.
#define MAX_SECTORS						((1<<(MAX_SECTOR_DEPTH+1))-1)

// [EN] clipSector_t: one node of the clip-sector BSP tree stored in
//      idClip::clipSectors. Internal nodes split space along one axis at dist;
//      leaves have axis == -1 and carry the list of linked clip models.
//      Fields: axis (0/1/2 split axis, -1 = leaf), dist (split coordinate along
//      that axis, world units), children[2] (child[0] = positive side >= dist,
//      child[1] = negative side < dist; both NULL in leaves), clipLinks (head of
//      the doubly linked list of clipLink_t records in this leaf).
// [RU] clipSector_t: узел BSP-дерева клип-секторов в idClip::clipSectors.
//      Внутренние узлы делят пространство по одной оси в координате dist; у
//      листьев axis == -1 и есть список привязанных клип-моделей. Поля: axis
//      (ось раздела 0/1/2, -1 = лист), dist (координата раздела по оси, юниты
//      мира), children[2] (child[0] — положительная сторона >= dist, child[1] —
//      отрицательная < dist; у листьев NULL), clipLinks (голова двусвязного
//      списка записей clipLink_t этого листа).
typedef struct clipSector_s {
	int						axis;		// -1 = leaf node
	float					dist;
	struct clipSector_s *	children[2];
	struct clipLink_s *		clipLinks;
} clipSector_t;

// [EN] clipLink_t: registration record connecting one clip model to one leaf
//      sector. Allocated from the global clipLinkAllocator (block allocator, 1024
//      per block) on Link() and returned to it on Unlink(). Fields: clipModel
//      (model registered in the sector), sector (leaf that owns the list),
//      prevInSector/nextInSector (doubly linked list of the sector; prevInSector
//      == NULL means this link is the head sector->clipLinks), nextLink (singly
//      linked list of all links of the same clip model, head = clipModel->clipLinks).
// [RU] clipLink_t: запись регистрации, связывающая одну клип-модель с одним
//      листом-сектором. Выделяется из глобального clipLinkAllocator (блочный
//      аллокатор по 1024 штуки) в Link() и возвращается в Unlink(). Поля:
//      clipModel (модель в секторе), sector (лист-владелец списка),
//      prevInSector/nextInSector (двусвязный список сектора; prevInSector == NULL
//      означает, что это голова sector->clipLinks), nextLink (односвязный список
//      всех ссылок одной клип-модели, голова = clipModel->clipLinks).
typedef struct clipLink_s {
	idClipModel *			clipModel;
	struct clipSector_s *	sector;
	struct clipLink_s *		prevInSector;
	struct clipLink_s *		nextInSector;
	struct clipLink_s *		nextLink;
} clipLink_t;

// [EN] trmCache_t: one entry of the global trace-model cache. Created by
//      idClipModel::AllocTraceModel(), deleted by ClearTraceModelCache()
//      (DeleteContents(true)) or when the game shuts down. Fields: trm (the unique
//      idTraceModel shape), refCount (number of clip models referencing it; 0
//      after savegame restore until clip models are restored), volume (volume of
//      the shape at density 1), centerOfMass (local-space center of mass),
//      inertiaTensor (3x3 inertia tensor at density 1). Mass properties are
//      precomputed once in AllocTraceModel so GetMassProperties is cheap.
// [RU] trmCache_t: запись глобального кэша trace-моделей. Создаётся в
//      idClipModel::AllocTraceModel(), удаляется в ClearTraceModelCache()
//      (DeleteContents(true)) или при завершении игры. Поля: trm (уникальная
//      idTraceModel), refCount (число ссылающихся клип-моделей; после загрузки
//      сохранения 0, пока клип-модели не восстановлены), volume (объём при
//      плотности 1), centerOfMass (центр масс в локальных координатах),
//      inertiaTensor (тензор инерции 3x3 при плотности 1). Массовые свойства
//      считаются один раз в AllocTraceModel, чтобы GetMassProperties был дешёвым.
typedef struct trmCache_s {
	idTraceModel			trm;
	int						refCount;
	float					volume;
	idVec3					centerOfMass;
	idMat3					inertiaTensor;
} trmCache_t;

// [EN] vec3_boxEpsilon: global expansion vector (CM_BOX_EPSILON, CM_BOX_EPSILON,
//      CM_BOX_EPSILON), where CM_BOX_EPSILON = 1.0 world unit and is documented in
//      cm/CollisionModel.h as "should always be larger than clip epsilon". Used
//      to inflate stored absBounds in Link() and query bounds in
//      ClipModelsTouchingBounds()/ClipModelsTouchingBounds_r() so shapes separated
//      by less than the clip epsilon are not missed.
// [RU] vec3_boxEpsilon: глобальный вектор расширения (CM_BOX_EPSILON,
//      CM_BOX_EPSILON, CM_BOX_EPSILON), где CM_BOX_EPSILON = 1.0 мирового юнита
//      («должен быть больше clip epsilon», cm/CollisionModel.h). Используется для
//      увеличения сохраняемых absBounds в Link() и границ запроса в
//      ClipModelsTouchingBounds()/ClipModelsTouchingBounds_r(), чтобы не терять
//      формы, разделённые расстоянием меньше clip epsilon.
idVec3 vec3_boxEpsilon( CM_BOX_EPSILON, CM_BOX_EPSILON, CM_BOX_EPSILON );

// [EN] clipLinkAllocator: global pool/block allocator for clipLink_t records with
//      block size 1024 elements (idBlockAlloc, idlib/Heap.h). Avoids one heap
//      allocation per sector link when models are linked/unlinked every frame.
//      Shutdown() (in idClip::Shutdown) frees all blocks at once.
// [RU] clipLinkAllocator: глобальный блочный аллокатор записей clipLink_t
//      (размер блока 1024 элемента, idBlockAlloc, idlib/Heap.h). Избегает
//      отдельных выделений в куче на каждую связь при частых Link/Unlink.
//      Shutdown() (в idClip::Shutdown) освобождает все блоки разом.
idBlockAlloc<clipLink_t, 1024>	clipLinkAllocator;


/*
===============================================================

	idClipModel trace model cache

===============================================================
*/

// [EN] traceModelCache: global list of all cached trace models; the index in this
//      list is the traceModelIndex stored in clip models and savegames. Entries
//      are heap-allocated trmCache_t objects owned by this list; DeleteContents(true)
//      deletes them. Shared by all maps/objects for the process lifetime.
//      [RU] traceModelCache: глобальный список всех кэшированных trace-моделей;
//      его индекс — это traceModelIndex в клип-моделях и сохранениях. Записи —
//      объекты trmCache_t в куче, принадлежащие списку; DeleteContents(true) их
//      удаляет. Общий для всех карт/объектов на время жизни процесса.
static idList<trmCache_s*>		traceModelCache;
// [EN] traceModelHash: hash index mapping GetTraceModelHashKey() values to indices
//      in traceModelCache, so AllocTraceModel() finds an equal cached shape without
//      scanning the whole list. Rebuilt together with traceModelCache (Restore)
//      and freed in ClearTraceModelCache().
// [RU] traceModelHash: хеш-индекс, сопоставляющий значения
//      GetTraceModelHashKey() индексам traceModelCache, чтобы AllocTraceModel()
//      находил равную форму без полного перебора. Перестраивается вместе с
//      traceModelCache (Restore) и освобождается в ClearTraceModelCache().
static idHashIndex				traceModelHash;
	
/*
===============
idClipModel::ClearTraceModelCache
===============
*/
/*
====================
[EN] ClearTraceModelCache: static function that deletes every trmCache_t entry
     (DeleteContents(true) deletes the pointed objects) and frees the hash index.
     Used during shutdown/restore. After it returns, any traceModelIndex still
     held by a live clip model is invalid; callers must be sure no clip model uses
     the cache (RestoreTraceModels immediately rebuilds it).
[RU] ClearTraceModelCache: статическая функция, удаляющая все записи trmCache_t
     (DeleteContents(true) удаляет сами объекты по указателям) и освобождающая
     хеш-индекс. Используется при завершении работы/восстановлении. После неё
     любой traceModelIndex в живой клип-модели невалиден; вызывающий должен
     гарантировать, что кэш никем не используется (RestoreTraceModels сразу
     пересобирает его заново).
====================
*/
void idClipModel::ClearTraceModelCache( void ) {
	traceModelCache.DeleteContents( true );
	traceModelHash.Free();
}

/*
===============
idClipModel::TraceModelCacheSize
===============
*/
/*
====================
[EN] TraceModelCacheSize: returns traceModelCache.Num() * sizeof(idTraceModel) as
     an approximate cache memory size in bytes. Quirk: this counts only the bare
     idTraceModel bodies and ignores the rest of trmCache_t (refCount, volume,
     centerOfMass, inertiaTensor), the list array and the hash index, so the real
     memory use is larger.
     @return [EN] approximate cached trace-model bytes; [RU] примерный объём памяти кэша trace-моделей в байтах.
[RU] TraceModelCacheSize: возвращает traceModelCache.Num() * sizeof(idTraceModel)
     как приближённый размер кэша в байтах. Особенность: учитываются только сами
     idTraceModel, без остальных полей trmCache_t (refCount, volume, centerOfMass,
     inertiaTensor), массива списка и хеш-индекса, поэтому реальная память больше.
====================
*/
int idClipModel::TraceModelCacheSize( void ) {
	return traceModelCache.Num() * sizeof( idTraceModel );
}

/*
===============
idClipModel::AllocTraceModel
===============
*/
/*
====================
[EN] AllocTraceModel: static function returning a cache index for trm. First scans
     the hash chain for an identical trace model (operator==); if found, increments
     its refCount and returns that index. Otherwise allocates a new trmCache_t,
     copies trm, precomputes mass properties at density 1.0f (volume, center of
     mass, inertia tensor), sets refCount = 1, appends it to traceModelCache, adds
     the index to traceModelHash and returns the new index. Cache entries are never
     moved or deleted here (until ClearTraceModelCache).
     @param trm [EN] trace model to cache (copied by value into the entry);
                [RU] trace-модель для кэширования (копируется в запись по значению).
     @return [EN] index of the cached shape in traceModelCache;
             [RU] индекс формы в traceModelCache.
[RU] AllocTraceModel: статическая функция, возвращающая индекс в кэше для trm.
     Сначала ищет в цепочке хеша идентичную trace-модель (operator==); при находке
     увеличивает refCount и возвращает индекс. Иначе выделяет новую trmCache_t,
     копирует trm, заранее считает массовые свойства при плотности 1.0f (объём,
     центр масс, тензор инерции), ставит refCount = 1, добавляет в
     traceModelCache, регистрирует индекс в traceModelHash и возвращает новый
     индекс. Записи кэша здесь не перемещаются и не удаляются (до
     ClearTraceModelCache).
====================
*/
int idClipModel::AllocTraceModel( const idTraceModel &trm ) {
	// [EN] i: scan index over the hash chain; hashKey: hash key of trm used to pick
	//      the bucket; traceModelIndex: cache index returned to the caller (existing
	//      entry or newly appended one). [RU] i: индекс перебора цепочки хеша;
	//      hashKey: хеш-ключ trm для выбора корзины; traceModelIndex: индекс в кэше,
	//      возвращаемый вызывающему (найденная или новая запись).
	int i, hashKey, traceModelIndex;
	// [EN] entry: pointer to a newly allocated cache record when no equal trace
	//      model was found. [RU] entry: указатель на новую запись кэша, если равная
	//      trace-модель не найдена.
	trmCache_t *entry;

	hashKey = GetTraceModelHashKey( trm );
	for ( i = traceModelHash.First( hashKey ); i >= 0; i = traceModelHash.Next( i ) ) {
		if ( traceModelCache[i]->trm == trm ) {
			traceModelCache[i]->refCount++;
			return i;
		}
	}

	entry = new trmCache_t;
	entry->trm = trm;
	entry->trm.GetMassProperties( 1.0f, entry->volume, entry->centerOfMass, entry->inertiaTensor );
	entry->refCount = 1;

	traceModelIndex = traceModelCache.Append( entry );
	traceModelHash.Add( hashKey, traceModelIndex );
	return traceModelIndex;
}

/*
===============
idClipModel::FreeTraceModel
===============
*/
/*
====================
[EN] FreeTraceModel: static function releasing one logical reference to a cached
     trace model (refCount--). If the index is out of range or refCount <= 0 it
     logs a gameLocal.Warning ("tried to free uncached trace model") and returns
     without changing anything. The entry itself stays in the cache forever (until
     ClearTraceModelCache) so indices remain stable; releasing only decrements the
     count.
     @param traceModelIndex [EN] index previously returned by AllocTraceModel;
                            [RU] индекс, ранее возвращённый AllocTraceModel.
[RU] FreeTraceModel: статическая функция, освобождающая одну логическую ссылку
     на trace-модель в кэше (refCount--). При индексе вне диапазона или
     refCount <= 0 пишет предупреждение gameLocal.Warning ("tried to free uncached
     trace model") и выходит ничего не меняя. Сама запись остаётся в кэше навсегда
     (до ClearTraceModelCache), чтобы индексы были стабильны; освобождение лишь
     уменьшает счётчик.
====================
*/
void idClipModel::FreeTraceModel( int traceModelIndex ) {
	if ( traceModelIndex < 0 || traceModelIndex >= traceModelCache.Num() || traceModelCache[traceModelIndex]->refCount <= 0 ) {
		gameLocal.Warning( "idClipModel::FreeTraceModel: tried to free uncached trace model" );
		return;
	}
	traceModelCache[traceModelIndex]->refCount--;
}

/*
===============
idClipModel::GetCachedTraceModel
===============
*/
/*
====================
[EN] GetCachedTraceModel: static function returning a pointer to the idTraceModel
     stored in cache entry traceModelIndex (&traceModelCache[index]->trm). No bounds
     checking is performed: callers must pass a valid index from AllocTraceModel or
     a decoded savegame.
     @param traceModelIndex [EN] valid cache index; [RU] корректный индекс кэша.
     @return [EN] mutable pointer to the cached trace model; [RU] изменяемый указатель на кэшированную trace-модель.
[RU] GetCachedTraceModel: статическая функция, возвращающая указатель на
     idTraceModel из записи кэша traceModelIndex (&traceModelCache[index]->trm).
     Проверки границ нет: вызывающий обязан передать корректный индекс из
     AllocTraceModel или сохранения.
====================
*/
idTraceModel *idClipModel::GetCachedTraceModel( int traceModelIndex ) {
	return &traceModelCache[traceModelIndex]->trm;
}

/*
===============
idClipModel::GetTraceModelHashKey
===============
*/
/*
====================
[EN] GetTraceModelHashKey: computes a hash bucket key for trm by XOR-ing shifted
     counters (type << 8, numVerts << 4, numEdges << 2, numPolys) with
     idMath::FloatHash of the bounds[0] floats (x, y, z). Because it is only a
     hash, different shapes may share a key; AllocTraceModel resolves collisions by
     comparing the full trace models with operator==.
     @param trm [EN] trace model to hash; [RU] trace-модель для хеширования.
     @return [EN] hash key; [RU] хеш-ключ.
[RU] GetTraceModelHashKey: вычисляет ключ корзины для trm, складывая по XOR
     сдвинутые счётчики (type << 8, numVerts << 4, numEdges << 2, numPolys) с
     idMath::FloatHash от float-координат bounds[0] (x, y, z). Это только хеш,
     поэтому разные формы могут получить один ключ; AllocTraceModel разрешает
     коллизии полным сравнением trace-моделей через operator==.
====================
*/
int idClipModel::GetTraceModelHashKey( const idTraceModel &trm ) {
	// [EN] v: reference to the minimum corner of trm's bounding box; its floats are
	//      hashed to distinguish shapes with equal type/counts. [RU] v: ссылка на
	//      минимальный угол bounds trace-модели; его float-координаты хешируются,
	//      чтобы различать формы с одинаковыми типом/количествами.
	const idVec3 &v = trm.bounds[0];
	return ( trm.type << 8 ) ^ ( trm.numVerts << 4 ) ^ ( trm.numEdges << 2 ) ^ ( trm.numPolys << 0 ) ^ idMath::FloatHash( v.ToFloatPtr(), v.GetDimension() );
}

/*
===============
idClipModel::SaveTraceModels
===============
*/
/*
====================
[EN] SaveTraceModels: static function writing the whole trace-model cache to the
     savegame: first the entry count, then for each entry its idTraceModel (with
     WriteTraceModel), volume, centerOfMass and inertiaTensor. refCount values are
     not written; on restore they start at 0 and are incremented by each
     idClipModel::Restore for the clip models that use the entry.
     @param savefile [EN] savegame writer; [RU] объект записи сохранения.
[RU] SaveTraceModels: статическая функция, записывающая весь кэш trace-моделей в
     сохранение: сначала количество записей, затем для каждой — idTraceModel
     (WriteTraceModel), volume, centerOfMass и inertiaTensor. Счётчики refCount не
     пишутся; при восстановлении они начинаются с 0 и увеличиваются в каждом
     idClipModel::Restore для использующих запись клип-моделей.
====================
*/
void idClipModel::SaveTraceModels( idSaveGame *savefile ) {
	// [EN] i: loop index over traceModelCache while saving; [RU] i: индекс перебора
	//      traceModelCache при сохранении.
	int i;

	savefile->WriteInt( traceModelCache.Num() );
	for ( i = 0; i < traceModelCache.Num(); i++ ) {
		// [EN] entry: cache record being serialised (its trm and derived mass
		//      properties; refCount is intentionally not saved). [RU] entry:
		//      сохраняемая запись кэша (её trm и производные массовые свойства;
		//      refCount намеренно не сохраняется).
		trmCache_t *entry = traceModelCache[i];
		
		savefile->WriteTraceModel( entry->trm );
		savefile->WriteFloat( entry->volume );
		savefile->WriteVec3( entry->centerOfMass );
		savefile->WriteMat3( entry->inertiaTensor );
	}
}

/*
===============
idClipModel::RestoreTraceModels
===============
*/
/*
====================
[EN] RestoreTraceModels: static function rebuilding the trace-model cache from a
     savegame. Clears the existing cache first, reads the entry count, resizes
     traceModelCache, then for each entry allocates a new trmCache_t, reads trm and
     its volume/centerOfMass/inertiaTensor, sets refCount = 0 and registers the
     entry in traceModelHash. The cache must be restored before any
     idClipModel::Restore so traceModelIndex values resolve and refCounts get
     incremented.
     @param savefile [EN] savegame reader; [RU] объект чтения сохранения.
[RU] RestoreTraceModels: статическая функция, пересобирающая кэш trace-моделей из
     сохранения. Сначала очищает кэш, читает количество записей, меняет размер
     traceModelCache, затем для каждой записи выделяет новую trmCache_t, читает
     trm и volume/centerOfMass/inertiaTensor, ставит refCount = 0 и регистрирует
     запись в traceModelHash. Кэш должен быть восстановлен до любого
     idClipModel::Restore, чтобы индексы traceModelIndex были корректны и
     refCount увеличились.
====================
*/
void idClipModel::RestoreTraceModels( idRestoreGame *savefile ) {
	// [EN] i: loop index over restored entries; num: number of cached trace models
	//      read from the savegame. [RU] i: индекс восстановленных записей; num:
	//      количество trace-моделей, прочитанное из сохранения.
	int i, num;

	ClearTraceModelCache();

	savefile->ReadInt( num );
	traceModelCache.SetNum( num );

	for ( i = 0; i < num; i++ ) {
		// [EN] entry: newly allocated cache record being filled from the savegame;
		//      refCount is set to 0 because clip models will take references when
		//      they are restored afterwards. [RU] entry: новая запись кэша,
		//      заполняемая из сохранения; refCount = 0, так как клип-модели возьмут
		//      ссылки при своём восстановлении позже.
		trmCache_t *entry = new trmCache_t;
		
		savefile->ReadTraceModel( entry->trm );

		savefile->ReadFloat( entry->volume );
		savefile->ReadVec3( entry->centerOfMass );
		savefile->ReadMat3( entry->inertiaTensor );
		entry->refCount = 0;

		traceModelCache[i] = entry;
		traceModelHash.Add( GetTraceModelHashKey( entry->trm ), i );
	}
}


/*
===============================================================================

	[EN] idClipModel implementation. Main flows:
	     - constructors call Init() then (optionally) LoadModel to attach one shape;
	     - Link() computes absBounds, expands it by vec3_boxEpsilon and inserts
	       clipLink_t records into every leaf of the clipSectors tree overlapped by
	       the model; Unlink() removes those records;
	     - Handle() converts a trace model into a temporary collision-manager handle
	       when needed; render models use TraceRenderModel in idClip instead;
	     - Save/Restore persist the clip model into savegames; collision models are
	       saved by name, trace models by cache index, render handles are recreated
	       on the next Link.
	     Note: moving functions (SetPosition/Translate/Rotate) unlink the model and
	     leave it unlinked; the owning physics object is responsible for linking it
	     again after moving.

	[RU] Реализация idClipModel. Основные сценарии:
	     - конструкторы вызывают Init(), затем (при необходимости) LoadModel для
	       установки одной формы;
	     - Link() считает absBounds, расширяет их на vec3_boxEpsilon и вставляет
	       записи clipLink_t в каждый лист дерева clipSectors, перекрытый моделью;
	       Unlink() удаляет эти записи;
	     - Handle() при необходимости превращает trace-модель во временный хендл
	       менеджера столкновений; render-модели обрабатываются через
	       TraceRenderModel в idClip;
	     - Save/Restore сохраняют клип-модель в сохранение; collision-модели
	       пишутся по имени, trace-модели — по индексу кэша, render-хендлы
	       создаются заново при следующем Link.
	     Примечание: функции движения (SetPosition/Translate/Rotate) отвязывают
	     модель и оставляют её отвязанной; физический объект-владелец обязан
	     привязать её снова после перемещения.

===============================================================================
*/
/*
===============================================================

	idClipModel

===============================================================
*/

/*
================
idClipModel::LoadModel
================
*/
/*
====================
[EN] LoadModel(const char*): loads a collision model by name. Clears
     renderModelHandle (-1), releases any cached trace model (FreeTraceModel +
     traceModelIndex = -1), then calls collisionModelManager->LoadModel(name, false).
     If a non-zero handle is returned, copies the model's bounds and contents from
     the collision manager and returns true; otherwise zeroes bounds and returns
     false (contents keeps its previous value). Original separator title above is
     "idClipModel::LoadModel".
     @param name [EN] collision model name (map model, "worldMap", etc.);
                 [RU] имя collision-модели (модель карты, "worldMap" и т.п.).
     @return [EN] true if loaded; [RU] true, если модель загружена.
[RU] LoadModel(const char*): загружает collision-модель по имени. Сбрасывает
     renderModelHandle (-1), освобождает trace-модель из кэша (FreeTraceModel +
     traceModelIndex = -1), затем вызывает collisionModelManager->LoadModel(name,
     false). При ненулевом хендле копирует bounds и contents модели из менеджера
     и возвращает true; иначе обнуляет bounds и возвращает false (contents
     сохраняет прежнее значение). Заголовок-разделитель выше: "idClipModel::LoadModel".
====================
*/
bool idClipModel::LoadModel( const char *name ) {
	renderModelHandle = -1;
	// [EN] Drop the old trace-model cache reference before switching shape kind.
	// [RU] Освобождаем старую ссылку на trace-модель в кэше перед сменой вида формы.
	if ( traceModelIndex != -1 ) {
		FreeTraceModel( traceModelIndex );
		traceModelIndex = -1;
	}
	collisionModelHandle = collisionModelManager->LoadModel( name, false );
	// [EN] Handle 0 means "load failed / no model"; a non-zero handle means success.
	// [RU] Хендл 0 означает «не загружено / нет модели»; ненулевой — успех.
	if ( collisionModelHandle ) {
		collisionModelManager->GetModelBounds( collisionModelHandle, bounds );
		collisionModelManager->GetModelContents( collisionModelHandle, contents );
		return true;
	} else {
		bounds.Zero();
		return false;
	}
}

/*
================
idClipModel::LoadModel
================
*/
/*
====================
[EN] LoadModel(const idTraceModel&): switches the clip model to a trace model.
     Clears collisionModelHandle and renderModelHandle, releases the previous
     cached trace model if any, allocates/gets a cache entry for trm via
     AllocTraceModel and copies trm.bounds into bounds. Quirk: contents is left
     untouched (constructors got CONTENTS_BODY from Init(); calling this on an
     existing render model does not reset CONTENTS_RENDERMODEL / previous contents).
     @param trm [EN] trace model to install; [RU] trace-модель для установки.
[RU] LoadModel(const idTraceModel&): переключает клип-модель на trace-модель.
     Обнуляет collisionModelHandle и renderModelHandle, освобождает предыдущую
     trace-модель из кэша, получает/создаёт запись кэша для trm через
     AllocTraceModel и копирует trm.bounds в bounds. Особенность: contents не
     трогается (конструкторы получили CONTENTS_BODY в Init(); вызов на
     существующей render-модели не сбрасывает CONTENTS_RENDERMODEL/прежние contents).
====================
*/
void idClipModel::LoadModel( const idTraceModel &trm ) {
	collisionModelHandle = 0;
	renderModelHandle = -1;
	if ( traceModelIndex != -1 ) {
		FreeTraceModel( traceModelIndex );
	}
	traceModelIndex = AllocTraceModel( trm );
	bounds = trm.bounds;
}

/*
================
idClipModel::LoadModel
================
*/
/*
====================
[EN] LoadModel(int renderModelHandle): switches the clip model to a render model.
     Clears collisionModelHandle, stores renderModelHandle, and if it is not -1
     looks up the render entity via gameRenderWorld->GetRenderEntity() and copies
     renderEntity->bounds into bounds when found. Releases any cached trace model.
     Quirks: if GetRenderEntity returns NULL, bounds is left unchanged; contents is
     not set here (the int constructor set CONTENTS_RENDERMODEL before calling).
     @param renderModelHandle [EN] render entity qhandle_t, or -1;
                              [RU] qhandle_t render-сущности или -1.
[RU] LoadModel(int renderModelHandle): переключает клип-модель на render-модель.
     Обнуляет collisionModelHandle, сохраняет renderModelHandle и при != -1 ищет
     render-сущность через gameRenderWorld->GetRenderEntity(), копируя её bounds
     при находке. Освобождает trace-модель из кэша. Особенности: если
     GetRenderEntity вернул NULL, bounds не меняется; contents здесь не задаётся
     (конструктор с int поставил CONTENTS_RENDERMODEL заранее).
====================
*/
void idClipModel::LoadModel( const int renderModelHandle ) {
	collisionModelHandle = 0;
	this->renderModelHandle = renderModelHandle;
	if ( renderModelHandle != -1 ) {
		// [EN] renderEntity: render-world description of this handle; its bounds
		//      become the clip model's broad-phase bounds. [RU] renderEntity:
		//      описание render-сущности по хендлу; её bounds становятся границами
		//      широкой фазы клип-модели.
		const renderEntity_t *renderEntity = gameRenderWorld->GetRenderEntity( renderModelHandle );
		if ( renderEntity ) {
			bounds = renderEntity->bounds;
		}
	}
	if ( traceModelIndex != -1 ) {
		FreeTraceModel( traceModelIndex );
		traceModelIndex = -1;
	}
}

/*
================
idClipModel::Init
================
*/
/*
====================
[EN] Init: resets the clip model to empty defaults used by the default/name/trace-
     model/render-model constructors: enabled = true (participates in queries),
     entity = NULL, id = 0, owner = NULL, origin = (0,0,0), axis = identity, local
     bounds = zero, absBounds = zero, material = NULL, contents = CONTENTS_BODY (it
     is a solid body by default), collisionModelHandle = 0 (none), renderModelHandle
     = -1 (none), traceModelIndex = -1 (none), clipLinks = NULL (not linked),
     touchCount = -1 (never stamped by a broad-phase query).
[RU] Init: сбрасывает клип-модель в пустые значения по умолчанию для
     конструкторов по умолчанию/по имени/trace-модели/render-модели: enabled =
     true (участвует в запросах), entity = NULL, id = 0, owner = NULL, origin =
     (0,0,0), axis = единичная, локальные bounds = нули, absBounds = нули,
     material = NULL, contents = CONTENTS_BODY (по умолчанию твёрдое тело),
     collisionModelHandle = 0 (нет), renderModelHandle = -1 (нет),
     traceModelIndex = -1 (нет), clipLinks = NULL (не привязана), touchCount = -1
     (ещё не помечена широкофазным запросом).
====================
*/
void idClipModel::Init( void ) {
	enabled = true;
	entity = NULL;
	id = 0;
	owner = NULL;
	origin.Zero();
	axis.Identity();
	bounds.Zero();
	absBounds.Zero();
	material = NULL;
	contents = CONTENTS_BODY;
	collisionModelHandle = 0;
	renderModelHandle = -1;
	traceModelIndex = -1;
	clipLinks = NULL;
	touchCount = -1;
}

/*
================
idClipModel::idClipModel
================
*/
/*
====================
[EN] idClipModel(): default constructor. Calls Init() only; the model is empty,
     enabled, has CONTENTS_BODY and zero bounds, and is not linked. Attach a shape
     later with LoadModel() (or construct with name/trace model/render handle).
[RU] idClipModel(): конструктор по умолчанию. Вызывает только Init(); модель
     пустая, включённая, с CONTENTS_BODY и нулевыми границами, не привязана.
     Форму задают позже через LoadModel() (или создают с именем/trace-моделью/
     render-хендлом).
====================
*/
idClipModel::idClipModel( void ) {
	Init();
}

/*
================
idClipModel::idClipModel
================
*/
/*
====================
[EN] idClipModel(const char* name): creates an empty clip model (Init()) and loads
     the named collision model via LoadModel(name). If loading fails the model
     stays empty with zero bounds and CONTENTS_BODY.
     @param name [EN] collision model name; [RU] имя collision-модели.
[RU] idClipModel(const char* name): создаёт пустую клип-модель (Init()) и
     загружает collision-модель по имени через LoadModel(name). При неудаче модель
     остаётся пустой с нулевыми границами и CONTENTS_BODY.
====================
*/
idClipModel::idClipModel( const char *name ) {
	Init();
	LoadModel( name );
}

/*
================
idClipModel::idClipModel
================
*/
/*
====================
[EN] idClipModel(const idTraceModel&): creates a clip model (Init()) and installs
     the given trace model via LoadModel(trm) (allocating a cache reference).
     contents remains CONTENTS_BODY from Init().
     @param trm [EN] trace model shape; [RU] форма trace-модели.
[RU] idClipModel(const idTraceModel&): создаёт клип-модель (Init()) и
     устанавливает заданную trace-модель через LoadModel(trm) (берёт ссылку в
     кэше). contents остаётся CONTENTS_BODY из Init().
====================
*/
idClipModel::idClipModel( const idTraceModel &trm ) {
	Init();
	LoadModel( trm );
}

/*
================
idClipModel::idClipModel
================
*/
/*
====================
[EN] idClipModel(int renderModelHandle): creates a clip model marked with
     contents = CONTENTS_RENDERMODEL (set before LoadModel because LoadModel(int)
     does not touch contents) and installs the render entity handle via
     LoadModel(renderModelHandle).
     @param renderModelHandle [EN] render entity handle, or -1;
                              [RU] хендл render-сущности или -1.
[RU] idClipModel(int renderModelHandle): создаёт клип-модель с contents =
     CONTENTS_RENDERMODEL (выставляется до LoadModel, т.к. LoadModel(int) не
     меняет contents) и устанавливает хендл render-сущности через
     LoadModel(renderModelHandle).
====================
*/
idClipModel::idClipModel( const int renderModelHandle ) {
	Init();
	contents = CONTENTS_RENDERMODEL;
	LoadModel( renderModelHandle );
}

/*
================
idClipModel::idClipModel
================
*/
/*
====================
[EN] idClipModel(const idClipModel *model): copy constructor. Copies enabled,
     entity, id, owner, origin, axis, bounds, absBounds, material, contents,
     collisionModelHandle and renderModelHandle from *model. Sets traceModelIndex
     = -1 and, if the source has a cached trace model, calls LoadModel on a copy of
     that cached trace model (taking its own cache reference). Resets clipLinks =
     NULL and touchCount = -1, so the copy is unlinked. Quirks: does not call
     Init(); inside the trace-model branch LoadModel(trm) overwrites
     collisionModelHandle = 0 and renderModelHandle = -1, then renderModelHandle is
     copied again from the source afterwards.
     @param model [EN] source clip model, must be non-NULL; [RU] исходная клип-модель (не NULL).
[RU] idClipModel(const idClipModel *model): конструктор копирования. Копирует
     enabled, entity, id, owner, origin, axis, bounds, absBounds, material,
     contents, collisionModelHandle и renderModelHandle из *model. Ставит
     traceModelIndex = -1 и, если у источника есть trace-модель в кэше, вызывает
     LoadModel с копией этой trace-модели (берёт собственную ссылку в кэше).
     Сбрасывает clipLinks = NULL и touchCount = -1, поэтому копия не привязана.
     Особенности: Init() не вызывается; внутри ветки trace-модели LoadModel(trm)
     перезаписывает collisionModelHandle = 0 и renderModelHandle = -1, а затем
     renderModelHandle ещё раз копируется из источника.
====================
*/
idClipModel::idClipModel( const idClipModel *model ) {
	enabled = model->enabled;
	entity = model->entity;
	id = model->id;
	owner = model->owner;
	origin = model->origin;
	axis = model->axis;
	bounds = model->bounds;
	absBounds = model->absBounds;
	material = model->material;
	contents = model->contents;
	collisionModelHandle = model->collisionModelHandle;
	traceModelIndex = -1;
	if ( model->traceModelIndex != -1 ) {
		LoadModel( *GetCachedTraceModel( model->traceModelIndex ) );
	}
	renderModelHandle = model->renderModelHandle;
	clipLinks = NULL;
	touchCount = -1;
}

/*
================
idClipModel::~idClipModel
================
*/
/*
====================
[EN] ~idClipModel: destructor. Unlink() removes all sector registrations and
     returns the clipLink_t records to clipLinkAllocator. If a cached trace model
     is referenced (traceModelIndex != -1), FreeTraceModel releases the reference;
     the entry stays in the global cache. Collision models belong to
     collisionModelManager and render entities to the render world, so they are not
     freed here. Original inline comment: "make sure the clip model is no longer
     linked" -> [RU] убедиться, что клип-модель больше не привязана к секторам.
[RU] ~idClipModel: деструктор. Unlink() удаляет все регистрации в секторах и
     возвращает записи clipLink_t в clipLinkAllocator. При наличии trace-модели
     (traceModelIndex != -1) FreeTraceModel освобождает ссылку; сама запись
     остаётся в глобальном кэше. Collision-модели принадлежат collisionModelManager,
     render-сущности — render-миру, поэтому здесь не освобождаются. Оригинальный
     комментарий: «убедиться, что клип-модель больше не привязана».
====================
*/
idClipModel::~idClipModel( void ) {
	// make sure the clip model is no longer linked
	// [RU] Убедиться, что клип-модель больше не привязана к секторам.
	Unlink();
	if ( traceModelIndex != -1 ) {
		FreeTraceModel( traceModelIndex );
	}
}

/*
================
idClipModel::Save
================
*/
/*
====================
[EN] Save: serialises this clip model into the savegame in a fixed order:
     enabled, entity (object reference), id, owner (object reference), origin,
     axis, bounds, absBounds, material (object reference), contents, collision
     model name (empty string if collisionModelHandle < 0, otherwise
     collisionModelManager->GetModelName; quirk: handle 0 is treated as valid and
     saved by name), traceModelIndex (cache index, cache itself saved by
     SaveTraceModels), renderModelHandle, bool "linked" (clipLinks != NULL) and
     touchCount. Restore() reads the same order.
     @param savefile [EN] savegame writer; [RU] объект записи сохранения.
[RU] Save: сохраняет клип-модель в сохранение в фиксированном порядке: enabled,
     entity (ссылка на объект), id, owner (ссылка на объект), origin, axis,
     bounds, absBounds, material (ссылка на объект), contents, имя collision-
     модели (пустая строка если collisionModelHandle < 0, иначе
     collisionModelManager->GetModelName; особенность: хендл 0 считается валидным
     и сохраняется по имени), traceModelIndex (индекс кэша; сам кэш сохраняет
     SaveTraceModels), renderModelHandle, bool "linked" (clipLinks != NULL) и
     touchCount. Restore() читает в том же порядке.
====================
*/
void idClipModel::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( enabled );
	savefile->WriteObject( entity );
	savefile->WriteInt( id );
	savefile->WriteObject( owner );
	savefile->WriteVec3( origin );
	savefile->WriteMat3( axis );
	savefile->WriteBounds( bounds );
	savefile->WriteBounds( absBounds );
	savefile->WriteMaterial( material );
	savefile->WriteInt( contents );
	// [EN] Collision models are not serialised as raw handles; only their names
	//      are written, and Restore() asks collisionModelManager to load them again.
	//      Note the check is >= 0, so handle 0 (world model) also gets a name.
	// [RU] Collision-модели не пишутся сырыми хендлами; сохраняются только их
	//      имена, а Restore() просит collisionModelManager загрузить их заново.
	//      Проверка >= 0, поэтому хендл 0 (модель мира) тоже получает имя.
	if ( collisionModelHandle >= 0 ) {
		savefile->WriteString( collisionModelManager->GetModelName( collisionModelHandle ) );
	} else {
		savefile->WriteString( "" );
	}
	savefile->WriteInt( traceModelIndex );
	savefile->WriteInt( renderModelHandle );
	// [EN] Only the fact of being linked is saved; sectors are rebuilt on restore.
	// [RU] Сохраняется только факт привязки; секторы пересобираются при загрузке.
	savefile->WriteBool( clipLinks != NULL );
	savefile->WriteInt( touchCount );
}

/*
================
idClipModel::Restore
================
*/
/*
====================
[EN] Restore: reads the clip model written by Save() back into this object.
     Restores enabled/entity/id/owner/origin/axis/bounds/absBounds/material/contents,
     then loads the collision model by its saved name (or sets
     collisionModelHandle = -1 for an empty name). Reads traceModelIndex and, when
     >= 0, increments the refCount of that cache entry (the trace-model cache must
     already have been restored by RestoreTraceModels). Reads renderModelHandle,
     linked and touchCount, then deliberately overwrites renderModelHandle = -1,
     clipLinks = NULL and touchCount = -1: the render handle is set when the model
     is linked later, and touchCount is per-query scratch anyway. If linked was
     true, calls Link(gameLocal.clip, entity, id, origin, axis, renderModelHandle)
     immediately so the model re-enters the sector tree at its restored pose.
     Original comment: "the render model will be set when the clip model is linked".
     @param savefile [EN] savegame reader; [RU] объект чтения сохранения.
[RU] Restore: читает клип-модель, записанную Save(), обратно в объект.
     Восстанавливает enabled/entity/id/owner/origin/axis/bounds/absBounds/material/
     contents, затем загружает collision-модель по сохранённому имени (или ставит
     collisionModelHandle = -1 для пустого имени). Читает traceModelIndex и при
     >= 0 увеличивает refCount этой записи кэша (кэш trace-моделей уже должен быть
     восстановлен в RestoreTraceModels). Читает renderModelHandle, linked и
     touchCount, затем намеренно перезаписывает renderModelHandle = -1, clipLinks =
     NULL и touchCount = -1: render-хендл задаётся при следующей привязке, а
     touchCount — временный штамп запроса. Если linked был true, сразу вызывает
     Link(gameLocal.clip, entity, id, origin, axis, renderModelHandle), возвращая
     модель в дерево секторов на восстановленной позе. Оригинальный комментарий:
     «render-модель будет задана, когда клип-модель будет привязана».
====================
*/
void idClipModel::Restore( idRestoreGame *savefile ) {
	// [EN] collisionModelName: temporary string receiving the saved collision-model
	//      name (empty when there was none). [RU] collisionModelName: временная
	//      строка с сохранённым именем collision-модели (пустая, если её не было).
	idStr collisionModelName;
	// [EN] linked: saved flag telling whether the model must be linked again after
	//      restoring (clipLinks != NULL at save time). [RU] linked: сохранённый флаг
	//      необходимости привязать модель заново после восстановления
	//      (clipLinks != NULL на момент сохранения).
	bool linked;

	savefile->ReadBool( enabled );
	savefile->ReadObject( reinterpret_cast<idClass *&>( entity ) );
	savefile->ReadInt( id );
	savefile->ReadObject( reinterpret_cast<idClass *&>( owner ) );
	savefile->ReadVec3( origin );
	savefile->ReadMat3( axis );
	savefile->ReadBounds( bounds );
	savefile->ReadBounds( absBounds );
	savefile->ReadMaterial( material );
	savefile->ReadInt( contents );
	savefile->ReadString( collisionModelName );
	if ( collisionModelName.Length() ) {
		collisionModelHandle = collisionModelManager->LoadModel( collisionModelName, false );
	} else {
		collisionModelHandle = -1;
	}
	savefile->ReadInt( traceModelIndex );
	if ( traceModelIndex >= 0 ) {
		traceModelCache[traceModelIndex]->refCount++;
	}
	savefile->ReadInt( renderModelHandle );
	savefile->ReadBool( linked );
	savefile->ReadInt( touchCount );

	// the render model will be set when the clip model is linked
	// [RU] Render-модель будет задана, когда клип-модель будет привязана.
	renderModelHandle = -1;
	clipLinks = NULL;
	touchCount = -1;

	if ( linked ) {
		Link( gameLocal.clip, entity, id, origin, axis, renderModelHandle );
	}
}

/*
================
idClipModel::SetPosition
================
*/
/*
====================
[EN] SetPosition: changes the world origin and orientation of the clip model
     (newOrigin in world units, newAxis orientation matrix). If currently linked
     (clipLinks non-NULL) it unlinks first, because sector links and absBounds are
     only valid for the old pose. It does NOT link again or recompute absBounds:
     the caller (physics code) must call Link() after moving.
     @param newOrigin [EN] new world-space origin; [RU] новые мировые координаты origin.
     @param newAxis [EN] new world-space orientation; [RU] новая мировая ориентация.
[RU] SetPosition: меняет мировые origin и ориентацию клип-модели (newOrigin в
     юнитах мира, newAxis — матрица ориентации). Если модель привязана (clipLinks
     != NULL), сначала отвязывает её, т.к. связи с секторами и absBounds верны
     только для старой позы. Повторно НЕ привязывает и absBounds не пересчитывает:
     вызывающий код (физика) должен вызвать Link() после перемещения.
====================
*/
void idClipModel::SetPosition( const idVec3 &newOrigin, const idMat3 &newAxis ) {
	if ( clipLinks ) {
		// [RU] Отвязать от старой позиции (перевод оригинального комментария).
		Unlink();	// unlink from old position
	}
	origin = newOrigin;
	axis = newAxis;
}

/*
================
idClipModel::Handle
================
*/
/*
====================
[EN] Handle: returns the collision-manager handle used to collide against this
     clip model. Asserts that this is not a render model (renderModelHandle == -1;
     render models are traced through TraceRenderModel instead). Priority: if
     collisionModelHandle != 0 return it; else if traceModelIndex != -1, ask
     collisionModelManager->SetupTrmModel(cached trace model, material) for a
     temporary trace-model collision handle; else log a gameLocal.Warning (original
     note: this happens in multiplayer on combat models) with the clip-model id,
     entity name and hex entityNumber, and return 0.
     @return [EN] cmHandle_t (0 if no shape); [RU] cmHandle_t (0, если формы нет).
[RU] Handle: возвращает хендл менеджера столкновений для этой клип-модели.
     Проверяет, что это не render-модель (renderModelHandle == -1; render-модели
     трассируются через TraceRenderModel). Приоритет: если collisionModelHandle
     != 0 — вернуть его; иначе если traceModelIndex != -1 — запросить у
     collisionModelManager->SetupTrmModel(кэшированная trace-модель, material)
     временный хендл trace-модели; иначе предупреждение gameLocal.Warning
     (оригинальная заметка: так бывает в мультиплеере на боевых моделях) с id
     клип-модели, именем сущности и entityNumber в hex, и вернуть 0.
====================
*/
cmHandle_t idClipModel::Handle( void ) const {
	assert( renderModelHandle == -1 );
	if ( collisionModelHandle ) {
		return collisionModelHandle;
	} else if ( traceModelIndex != -1 ) {
		return collisionModelManager->SetupTrmModel( *GetCachedTraceModel( traceModelIndex ), material );
	} else {
		// this happens in multiplayer on the combat models
		// [RU] Такое случается в мультиплеере на боевых моделях (оригинальная
		// заметка); предупреждение использует entity->name/entityNumber.
		gameLocal.Warning( "idClipModel::Handle: clip model %d on '%s' (%x) is not a collision or trace model", id, entity->name.c_str(), entity->entityNumber );
		return 0;
	}
}

/*
================
idClipModel::GetMassProperties
================
*/
/*
====================
[EN] GetMassProperties: computes mass, local center of mass and inertia tensor of
     a trace model from its cache entry. Calls gameLocal.Error (fatal) if this is
     not a trace model. The cache stores volume, centerOfMass and inertiaTensor
     computed for density 1.0f; here mass = volume * density, centerOfMass is
     copied, inertiaTensor = density * cached tensor. All outputs are in the trace
     model's local coordinate system (not rotated/translated by origin/axis).
     @param density [EN] mass per cubic world unit; [RU] масса на кубический юнит мира.
     @param mass [EN] output mass = volume * density; [RU] выходная масса = объём * плотность.
     @param centerOfMass [EN] output local center of mass; [RU] выходной локальный центр масс.
     @param inertiaTensor [EN] output inertia tensor scaled by density; [RU] выходной тензор инерции, умноженный на плотность.
[RU] GetMassProperties: вычисляет массу, локальный центр масс и тензор инерции
     trace-модели по записи кэша. При не-trace-модели вызывает фатальную
     gameLocal.Error. В кэше volume, centerOfMass и inertiaTensor посчитаны для
     плотности 1.0f; здесь mass = volume * density, centerOfMass копируется,
     inertiaTensor = density * кэшированный тензор. Все выходы — в локальной
     системе trace-модели (без поворота/сдвига origin/axis).
====================
*/
void idClipModel::GetMassProperties( const float density, float &mass, idVec3 &centerOfMass, idMat3 &inertiaTensor ) const {
	if ( traceModelIndex == -1 ) {
		gameLocal.Error( "idClipModel::GetMassProperties: clip model %d on '%s' is not a trace model\n", id, entity->name.c_str() );
	}

	// [EN] entry: cache record holding the precomputed mass properties of this
	//      trace model (density-1 values). [RU] entry: запись кэша с заранее
	//      посчитанными массовыми свойствами trace-модели (значения для плотности 1).
	trmCache_t *entry = traceModelCache[traceModelIndex];
	mass = entry->volume * density;
	centerOfMass = entry->centerOfMass;
	inertiaTensor = density * entry->inertiaTensor;
}

/*
===============
idClipModel::Unlink
===============
*/
/*
====================
[EN] Unlink: removes every sector link of this clip model. Walks the clipLinks
     list; for each link advances clipLinks = link->nextLink, removes the link from
     its sector's doubly linked list (if it was the head, prevInSector == NULL,
     updates sector->clipLinks to nextInSector; otherwise patches
     prevInSector->nextInSector; and if there is a next link patches its
     prevInSector) and returns the record to clipLinkAllocator. After the loop
     clipLinks is NULL; the shape and pose are unchanged.
[RU] Unlink: удаляет все связи модели с секторами. Идёт по списку clipLinks; для
     каждой записи сдвигает clipLinks = link->nextLink, исключает запись из
     двусвязного списка её сектора (если она была головой, prevInSector == NULL,
     переставляет sector->clipLinks на nextInSector; иначе правит
     prevInSector->nextInSector; при наличии следующей записи правит её
     prevInSector) и возвращает запись в clipLinkAllocator. После цикла clipLinks
     равен NULL; форма и поза не меняются.
====================
*/
void idClipModel::Unlink( void ) {
	// [EN] link: cursor over this clip model's linked list of clipLink_t records
	//      (clipLinks -> nextLink -> ...). [RU] link: курсор по списку записей
	//      clipLink_t этой клип-модели (clipLinks -> nextLink -> ...).
	clipLink_t *link;

	for ( link = clipLinks; link; link = clipLinks ) {
		clipLinks = link->nextLink;
		if ( link->prevInSector ) {
			link->prevInSector->nextInSector = link->nextInSector;
		} else {
			link->sector->clipLinks = link->nextInSector;
		}
		if ( link->nextInSector ) {
			link->nextInSector->prevInSector = link->prevInSector;
		}
		clipLinkAllocator.Free( link );
	}
}

/*
===============
idClipModel::Link_r
===============
*/
/*
====================
[EN] Link_r: recursive sector-tree insertion for this clip model. Uses absBounds
     (already expanded by vec3_boxEpsilon) and starts at the root node.
     While the current node is not a leaf (axis != -1):
       * absBounds[0][axis] > node->dist: the whole box is on the positive side,
         descend into children[0];
       * else absBounds[1][axis] < node->dist: whole box on negative side,
         descend into children[1];
       * else the box straddles the splitting plane: recurse into children[0] and
         continue the loop with children[1], so the model is registered in leaves
         of both subtrees.
     At a leaf (axis == -1) allocates a clipLink_t from clipLinkAllocator, fills
     clipModel = this, sector = node, prepends it to node->clipLinks (fixing the
     old head's prevInSector; new link's prevInSector = NULL) and prepends it to
     this model's clipLinks list via nextLink.
     @param node [EN] current sector node (root = clp.clipSectors, then children);
                 [RU] текущий узел секторов (корень = clp.clipSectors, затем дети).
[RU] Link_r: рекурсивная вставка в дерево секторов. Использует absBounds (уже
     расширенные на vec3_boxEpsilon), начиная с корня. Пока узел не лист (axis !=
     -1): если absBounds[0][axis] > node->dist — весь бокс на положительной
     стороне, идём в children[0]; иначе если absBounds[1][axis] < node->dist —
     весь бокс на отрицательной стороне, идём в children[1]; иначе бокс пересекает
     плоскость раздела — рекурсивно обрабатываем children[0] и продолжаем цикл с
     children[1], регистрируя модель в листьях обоих поддеревьев. В листе (axis ==
     -1) выделяет clipLink_t из clipLinkAllocator, заполняет clipModel = this,
     sector = node, вставляет в начало node->clipLinks (правя prevInSector старой
     головы; у новой prevInSector = NULL) и в начало clipLinks модели через
     nextLink.
====================
*/
void idClipModel::Link_r( struct clipSector_s *node ) {
	// [EN] link: new clipLink_t allocated at each leaf reached (links this model
	//      into that sector's list and into the model's clipLinks list).
	// [RU] link: новая запись clipLink_t на каждом достигнутом листе (связывает
	//      модель со списком сектора и со списком clipLinks модели).
	clipLink_t *link;

	while( node->axis != -1 ) {
		if ( absBounds[0][node->axis] > node->dist ) {
			node = node->children[0];
		} else if ( absBounds[1][node->axis] < node->dist ) {
			node = node->children[1];
		} else {
			// [EN] Straddling case: fully process the positive subtree here, then let
			//      the while loop continue into the negative child.
			// [RU] Случай пересечения: полностью обрабатываем положительное
			//      поддерево здесь, затем цикл while идёт в отрицательного ребёнка.
			Link_r( node->children[0] );
			node = node->children[1];
		}
	}

	link = clipLinkAllocator.Alloc();
	link->clipModel = this;
	link->sector = node;
	link->nextInSector = node->clipLinks;
	link->prevInSector = NULL;
	if ( node->clipLinks ) {
		node->clipLinks->prevInSector = link;
	}
	node->clipLinks = link;
	link->nextLink = clipLinks;
	clipLinks = link;
}

/*
===============
idClipModel::Link
===============
*/
/*
====================
[EN] Link(idClip&): registers the clip model in clp's sector tree. Asserts and
     returns if entity is NULL (a clip model must belong to an entity before it is
     linked). If already linked, Unlink() first. If bounds.IsCleared() (inside-out
     bounds, i.e. bounds[0][0] > bounds[1][0]) it returns without linking. Computes
     absBounds: if axis.IsRotated() (axis != mat3_identity), transforms bounds by
     origin and axis (AABB of the rotated box); otherwise simply adds origin to
     both corners. Expands both corners by vec3_boxEpsilon so shapes within the
     clip epsilon still collide (original comment). Finally calls
     Link_r(clp.clipSectors) to insert the model into all overlapping leaves.
     @param clp [EN] clip world whose clipSectors tree receives the model (usually
                 gameLocal.clip). [RU] мир столкновений, в дерево секторов которого
                 добавляется модель (обычно gameLocal.clip).
[RU] Link(idClip&): регистрирует клип-модель в дереве секторов clp. Проверяет
     assert и выходит, если entity == NULL (клип-модель должна принадлежать
     сущности до привязки). Если уже привязана — сначала Unlink(). Если
     bounds.IsCleared() (вывернутые границы, т.е. bounds[0][0] > bounds[1][0]) —
     выходит без привязки. Считает absBounds: если axis.IsRotated() (axis !=
     mat3_identity), преобразует bounds через origin/axis (AABB повёрнутой
     коробки); иначе просто прибавляет origin к обоим углам. Расширяет оба угла
     на vec3_boxEpsilon, чтобы формы в пределах clip epsilon всё ещё
     сталкивались (оригинальный комментарий). Затем вызывает Link_r(clp.clipSectors).
====================
*/
void idClipModel::Link( idClip &clp ) {

	assert( idClipModel::entity );
	if ( !idClipModel::entity ) {
		return;
	}

	if ( clipLinks ) {
		// [RU] Отвязать от старой позиции (оригинальный комментарий).
		Unlink();	// unlink from old position
	}

	if ( bounds.IsCleared() ) {
		return;
	}

		// [RU] Задать абсолютный (мировой) ограничивающий бокс.
	// set the abs box
	// [EN] Rotated boxes need the AABB of the transformed corners; axis-aligned
	//      boxes only need a translation of their local bounds.
	// [RU] Повёрнутой коробке нужен AABB преобразованных углов; осевой коробке
	//      достаточно сдвига локальных границ.
	if ( axis.IsRotated() ) {
				// [RU] Расширить границы для поворота (взять AABB повёрнутой коробки).
		// expand for rotation
		absBounds.FromTransformedBounds( bounds, origin, axis );
	} else {
				// [RU] Обычный случай (без поворота): сдвиг углов локальных границ на origin.
		// normal
		absBounds[0] = bounds[0] + origin;
		absBounds[1] = bounds[1] + origin;
	}

	// because movement is clipped an epsilon away from an actual edge,
	// we must fully check even when bounding boxes don't quite touch
	// [EN] Original comment: movement is clipped an epsilon away from an actual
	//      edge, so boxes must be fully checked even when they barely touch;
	//      therefore absBounds is inflated by vec3_boxEpsilon on both sides.
	// [RU] Оригинальный комментарий: движение обрезается на эпсилон от реального
	//      края, поэтому коробки нужно проверять полностью, даже если они едва
	//      касаются; поэтому absBounds расширяется на vec3_boxEpsilon с обеих сторон.
	absBounds[0] -= vec3_boxEpsilon;
	absBounds[1] += vec3_boxEpsilon;

	Link_r( clp.clipSectors );
}

/*
===============
idClipModel::Link
===============
*/
/*
====================
[EN] Link overload: stores this->entity = ent, id = newId, origin = newOrigin,
     axis = newAxis. If renderModelHandle != -1 it also stores renderModelHandle
     and, if gameRenderWorld->GetRenderEntity returns a render entity, copies its
     bounds (if the entity is NULL bounds stay as they were). Then calls Link(clp)
     which unlinks any old position and recomputes absBounds/registers sectors.
     Quirk: does not set contents to CONTENTS_RENDERMODEL when attaching a render
     model here; the caller must have set contents appropriately.
     @param clp [EN] clip world to link into; [RU] мир столкновений для привязки.
     @param ent [EN] entity using the clip model; [RU] сущность-пользователь клип-модели.
     @param newId [EN] clip model id (0.. for multiple models per entity); [RU] id клип-модели.
     @param newOrigin [EN] world-space position; [RU] позиция в мире.
     @param newAxis [EN] world-space orientation; [RU] ориентация в мире.
     @param renderModelHandle [EN] render entity handle or -1; [RU] хендл render-сущности или -1.
[RU] Перегрузка Link: сохраняет this->entity = ent, id = newId, origin =
     newOrigin, axis = newAxis. При renderModelHandle != -1 также сохраняет
     renderModelHandle и, если gameRenderWorld->GetRenderEntity вернул
     render-сущность, копирует её bounds (если сущности нет — bounds остаются
     прежними). Затем вызывает Link(clp), который отвязывает старую позицию,
     пересчитывает absBounds и регистрирует секторы. Особенность: не ставит
     contents = CONTENTS_RENDERMODEL при привязке render-модели; contents должен
     выставить вызывающий.
====================
*/
void idClipModel::Link( idClip &clp, idEntity *ent, int newId, const idVec3 &newOrigin, const idMat3 &newAxis, int renderModelHandle ) {

	this->entity = ent;
	this->id = newId;
	this->origin = newOrigin;
	this->axis = newAxis;
	if ( renderModelHandle != -1 ) {
		this->renderModelHandle = renderModelHandle;
		const renderEntity_t *renderEntity = gameRenderWorld->GetRenderEntity( renderModelHandle );
		if ( renderEntity ) {
			this->bounds = renderEntity->bounds;
		}
	}
	this->Link( clp );
}

/*
============
idClipModel::CheckModel
============
*/
/*
====================
[EN] CheckModel: static helper asking collisionModelManager->LoadModel(name, false)
     whether a collision model with this name can be loaded, and returning its
     handle (0 when loading failed). It does not attach anything to a clip model.
     @param name [EN] collision model name; [RU] имя collision-модели.
     @return [EN] collision model handle (0 on failure); [RU] хендл collision-модели (0 при неудаче).
[RU] CheckModel: статический помощник, который спрашивает
     collisionModelManager->LoadModel(name, false), можно ли загрузить
     collision-модель с таким именем, и возвращает её хендл (0 при неудаче). Ничего
     к клип-модели не привязывает.
====================
*/
cmHandle_t idClipModel::CheckModel( const char *name ) {
	return collisionModelManager->LoadModel( name, false );
}


/*
===============================================================================

	[EN] idClip implementation: the collision world. Construction builds a sector
	     BSP over worldBounds loaded from the "worldMap" collision model; every
	     clip model linked to the world is registered in the leaves it overlaps.
	     A query first does a broad-phase walk of that tree to collect candidate
	     clip models (ClipModelsTouchingBounds_r), then tests the moving trace model
	     against each candidate either through collisionModelManager (collision
	     models and temporary trace models) or through gameRenderWorld->ModelTrace
	     (render models). The world model (collision handle 0, identity pose, origin
	     0) is always tested first unless the caller passes the world entity as
	     passEntity (which means "skip the world"). Statistic counters count each
	     low-level test and are printed/reset by PrintStatistics().

	[RU] Реализация idClip: мир столкновений. При инициализации строится BSP
	     секторов над worldBounds из collision-модели "worldMap"; каждая
	     привязанная клип-модель регистрируется в перекрытых листьях. Запрос
	     сначала широкофазно обходит дерево и собирает клип-модели-кандидаты
	     (ClipModelsTouchingBounds_r), затем проверяет движущуюся trace-модель
	     против каждого кандидата либо через collisionModelManager (collision-
	     модели и временные trace-модели), либо через gameRenderWorld->ModelTrace
	     (render-модели). Модель мира (collision-хендл 0, единичная поза, origin 0)
	     проверяется первой, если только вызывающий не передал сущность мира как
	     passEntity (это значит «пропустить мир»). Счётчики статистики считают
	     каждую низкоуровневую проверку; PrintStatistics() печатает и сбрасывает их.

===============================================================================
*/
/*
===============================================================

	idClip

===============================================================
*/

/*
===============
idClip::idClip
===============
*/
/*
====================
[EN] idClip: constructor. Sets numClipSectors = 0, clipSectors = NULL,
     worldBounds to zero and clears the six statistics counters. The embedded
     temporaryClipModel and defaultClipModel are default-constructed before this
     body runs (each Init()'d empty). Quirk: touchCount is not initialized here; it
     only becomes -1 in Init(), so no query may run before Init().
[RU] idClip: конструктор. Ставит numClipSectors = 0, clipSectors = NULL,
     worldBounds в ноль и обнуляет шесть счётчиков статистики. Встроенные
     temporaryClipModel и defaultClipModel конструируются по умолчанию до входа в
     тело (каждая инициализируется пустой в Init()). Особенность: touchCount здесь
     не инициализируется; он становится -1 только в Init(), поэтому до Init()
     запросы выполнять нельзя.
====================
*/
idClip::idClip( void ) {
	numClipSectors = 0;
	clipSectors = NULL;
	worldBounds.Zero();
	numRotations = numTranslations = numMotions = numRenderModelTraces = numContents = numContacts = 0;
}

/*
===============
idClip::CreateClipSectors_r

Builds a uniformly subdivided tree for the given world size
===============
*/
/*
====================
[EN] CreateClipSectors_r: recursively builds the clip-sector BSP inside the
     preallocated clipSectors array. Claims the next node (anode =
     &clipSectors[numClipSectors++]). If depth == MAX_SECTOR_DEPTH it becomes a leaf:
     axis = -1, children = NULL, and maxSector[i] is updated with the leaf extent
     (bounds[1][i] - bounds[0][i]) if larger (diagnostic). Otherwise chooses axis 0,
     1 or 2 with the largest extent, sets dist = midpoint of bounds on that axis,
     copies bounds into front/back, sets front[0][axis] = dist (positive side goes
     to children[0]) and back[1][axis] = dist (negative side goes to children[1]),
     recurses for both children and returns anode. Preorder allocation fills all
     2^(MAX_SECTOR_DEPTH+1)-1 = MAX_SECTORS nodes for a full tree.
     @param depth [EN] current recursion depth (0 = root, MAX_SECTOR_DEPTH = leaf);
                  [RU] текущая глубина рекурсии (0 = корень, MAX_SECTOR_DEPTH = лист).
     @param bounds [EN] region covered by this node; [RU] область, покрываемая узлом.
     @param maxSector [EN] in/out per-axis maximum leaf size for diagnostics;
                       [RU] входной/выходной максимум размера листа по осям для диагностики.
     @return [EN] pointer to the created node; [RU] указатель на созданный узел.
[RU] CreateClipSectors_r: рекурсивно строит BSP клип-секторов в заранее
     выделенном массиве clipSectors. Берёт очередной узел (anode =
     &clipSectors[numClipSectors++]). При depth == MAX_SECTOR_DEPTH узел становится
     листом: axis = -1, children = NULL, а maxSector[i] обновляется размером листа
     (bounds[1][i] - bounds[0][i]), если больше (диагностика). Иначе выбирается ось
     0, 1 или 2 с наибольшим размером, dist = середина bounds по этой оси,
     bounds копируются в front/back, front[0][axis] = dist (положительная сторона
     идёт в children[0]), back[1][axis] = dist (отрицательная — в children[1]),
     рекурсия для обоих детей и возврат anode. Обход в прямом порядке заполняет все
     2^(MAX_SECTOR_DEPTH+1)-1 = MAX_SECTORS узлов полного дерева.
====================
*/
clipSector_t *idClip::CreateClipSectors_r( const int depth, const idBounds &bounds, idVec3 &maxSector ) {
	// [EN] i: axis loop index 0..2; anode: node claimed in the preallocated
	//      clipSectors array; size: bounds dimensions (x,y,z) used to pick the
	//      longest split axis; front/back: bounds of the two child regions (front =
	//      positive side >= dist, back = negative side < dist). [RU] i: индекс оси
	//      0..2; anode: узел, взятый из заранее выделенного массива clipSectors;
	//      size: размеры bounds (x,y,z) для выбора самой длинной оси раздела;
	//      front/back: границы двух дочерних областей (front — положительная
	//      сторона >= dist, back — отрицательная < dist).
	int				i;
	clipSector_t	*anode;
	idVec3			size;
	idBounds		front, back;

	anode = &clipSectors[idClip::numClipSectors];
	idClip::numClipSectors++;

	if ( depth == MAX_SECTOR_DEPTH ) {
		anode->axis = -1;
		anode->children[0] = anode->children[1] = NULL;

		for ( i = 0; i < 3; i++ ) {
			if ( bounds[1][i] - bounds[0][i] > maxSector[i] ) {
				maxSector[i] = bounds[1][i] - bounds[0][i];
			}
		}
		return anode;
	}

	size = bounds[1] - bounds[0];
	if ( size[0] >= size[1] && size[0] >= size[2] ) {
		anode->axis = 0;
	} else if ( size[1] >= size[0] && size[1] >= size[2] ) {
		anode->axis = 1;
	} else {
		anode->axis = 2;
	}

	anode->dist = 0.5f * ( bounds[1][anode->axis] + bounds[0][anode->axis] );

	front = bounds;
	back = bounds;
	
	front[0][anode->axis] = back[1][anode->axis] = anode->dist;
	
	anode->children[0] = CreateClipSectors_r( depth+1, front, maxSector );
	anode->children[1] = CreateClipSectors_r( depth+1, back, maxSector );

	return anode;
}

/*
===============
idClip::Init
===============
*/
/*
====================
[EN] Init: builds the collision world for the current map. Allocates and zeroes
     clipSectors[MAX_SECTORS], sets numClipSectors = 0 and touchCount = -1. Loads
     the "worldMap" collision model via collisionModelManager->LoadModel and reads
     worldBounds with GetModelBounds. Calls CreateClipSectors_r(0, worldBounds,
     maxSector) to build the BSP tree, prints map bounds and max sector size.
     Creates defaultClipModel as an idTraceModel of the box
     idBounds(idVec3(0,0,0)).Expand(8), i.e. [-8,8]^3 = 16x16x16 units. Resets all
     six statistics counters. Quirks: never frees an existing clipSectors array if
     called twice; assumes "worldMap" exists; temporaryClipModel is not touched.
[RU] Init: строит мир столкновений для текущей карты. Выделяет и зануляет
     clipSectors[MAX_SECTORS], ставит numClipSectors = 0 и touchCount = -1.
     Загружает collision-модель "worldMap" через collisionModelManager->LoadModel и
     читает worldBounds через GetModelBounds. Вызывает CreateClipSectors_r(0,
     worldBounds, maxSector) для построения BSP-дерева, печатает размеры карты и
     максимальный сектор. Создаёт defaultClipModel как idTraceModel коробки
     idBounds(idVec3(0,0,0)).Expand(8), т.е. [-8,8]^3 = 16x16x16 юнитов. Сбрасывает
     шесть счётчиков статистики. Особенности: не освобождает старый clipSectors
     при повторном вызове; предполагает наличие "worldMap"; temporaryClipModel не
     трогает.
====================
*/
void idClip::Init( void ) {
	// [EN] h: handle returned by loading the "worldMap" collision model (only used
	//      to query its bounds); size: world extents printed as "map bounds";
	//      maxSector: per-axis largest leaf extent filled by CreateClipSectors_r
	//      and printed as "max clip sector". [RU] h: хендл загруженной
	//      collision-модели "worldMap" (нужен только для получения bounds); size:
	//      размеры мира для печати "map bounds"; maxSector: максимальный размер
	//      листа по осям, заполняется CreateClipSectors_r и печатается как
	//      "max clip sector".
	cmHandle_t h;
	idVec3 size, maxSector = vec3_origin;

		// [RU] Очистить секторы клиппинга (выделить и занулить массив).
	// clear clip sectors
	// [EN] Allocate the whole tree storage once, zero it (all leaves/children
	//      start NULL), reset node count and query stamp (touchCount = -1).
	//      Quirk: a second Init() without Shutdown leaks the previous array.
	// [RU] Выделяем всё хранилище дерева разом, зануляем (дети/листья изначально
	//      NULL), сбрасываем счётчик узлов и штамп запросов (touchCount = -1).
	//      Особенность: повторный Init() без Shutdown утекает предыдущий массив.
	clipSectors = new clipSector_t[MAX_SECTORS];
	memset( clipSectors, 0, MAX_SECTORS * sizeof( clipSector_t ) );
	numClipSectors = 0;
	touchCount = -1;
		// [RU] Получить границы мира (загрузив модель "worldMap").
	// get world map bounds
	h = collisionModelManager->LoadModel( "worldMap", false );
	collisionModelManager->GetModelBounds( h, worldBounds );
		// [RU] Создать секторы мира (построить дерево над worldBounds).
	// create world sectors
	CreateClipSectors_r( 0, worldBounds, maxSector );

	size = worldBounds[1] - worldBounds[0];
	gameLocal.Printf( "map bounds are (%1.1f, %1.1f, %1.1f)\n", size[0], size[1], size[2] );
	gameLocal.Printf( "max clip sector is (%1.1f, %1.1f, %1.1f)\n", maxSector[0], maxSector[1], maxSector[2] );

		// [RU] Инициализировать стандартную клип-модель (куб 16x16x16 юнитов).
	// initialize a default clip model
	defaultClipModel.LoadModel( idTraceModel( idBounds( idVec3( 0, 0, 0 ) ).Expand( 8 ) ) );

		// [RU] Обнулить счётчики статистики.
	// set counters to zero
	numRotations = numTranslations = numMotions = numRenderModelTraces = numContents = numContacts = 0;
}

/*
===============
idClip::Shutdown
===============
*/
/*
====================
[EN] Shutdown: called when the map/world is torn down. Deletes the clipSectors
     array and sets it to NULL; releases the cached trace models referenced by
     temporaryClipModel and defaultClipModel (FreeTraceModel + traceModelIndex = -1)
     and shuts down clipLinkAllocator (frees all clipLink_t blocks). Quirks: does
     not reset numClipSectors, worldBounds or the statistic counters; does not
     unlink other live clip models (they must already be destroyed/unlinked), and
     FreeTraceModel relies on the trace-model cache still existing at this point.
[RU] Shutdown: вызывается при разрушении карты/мира. Удаляет массив
     clipSectors и ставит его в NULL; освобождает trace-модели temporaryClipModel
     и defaultClipModel (FreeTraceModel + traceModelIndex = -1) и вызывает
     clipLinkAllocator.Shutdown() (освобождает все блоки clipLink_t). Особенности:
     не сбрасывает numClipSectors, worldBounds и счётчики статистики; не отвязывает
     остальные живые клип-модели (они уже должны быть удалены/отвязаны), а
     FreeTraceModel рассчитывает, что кэш trace-моделей ещё существует.
====================
*/
void idClip::Shutdown( void ) {
	delete[] clipSectors;
	clipSectors = NULL;

		// [RU] Освободить trace-модель, используемую temporaryClipModel.
	// free the trace model used for the temporaryClipModel
	if ( temporaryClipModel.traceModelIndex != -1 ) {
		idClipModel::FreeTraceModel( temporaryClipModel.traceModelIndex );
		temporaryClipModel.traceModelIndex = -1;
	}

		// [RU] Освободить trace-модель, используемую defaultClipModel.
	// free the trace model used for the defaultClipModel
	if ( defaultClipModel.traceModelIndex != -1 ) {
		idClipModel::FreeTraceModel( defaultClipModel.traceModelIndex );
		defaultClipModel.traceModelIndex = -1;
	}

	clipLinkAllocator.Shutdown();
}

/*
====================
idClip::ClipModelsTouchingBounds_r
====================
*/
// [EN] listParms_t: parameter block passed by reference through the recursive
//      broad-phase query ClipModelsTouchingBounds_r. Fields: bounds (world-space
//      query AABB already expanded by vec3_boxEpsilon), contentMask (required
//      CONTENTS_* bits; -1 matches everything), list (caller-provided output array
//      of clip model pointers), count (number of entries written so far, also the
//      next write index), maxCount (capacity of list; if count reaches it a warning
//      is logged and the traversal branch stops).
// [RU] listParms_t: блок параметров, передаваемый по ссылке в рекурсивный
//      широкофазный запрос ClipModelsTouchingBounds_r. Поля: bounds (мировой AABB
//      запроса, уже расширенный на vec3_boxEpsilon), contentMask (нужные биты
//      CONTENTS_*; -1 совпадает со всем), list (выходной массив указателей на
//      клип-модели от вызывающего), count (сколько записей уже записано, он же
//      индекс следующей), maxCount (ёмкость list; при достижении пишется
//      предупреждение и ветка обхода останавливается).
typedef struct listParms_s {
	idBounds		bounds;
	int				contentMask;
	idClipModel	**	list;
	int				count;
	int				maxCount;
} listParms_t;

/*
====================
[EN] ClipModelsTouchingBounds_r: recursive (but tail-iterative for the second
     child) broad-phase collection. Descends the sector tree using parms.bounds:
     if the whole query box is on the positive side of node->dist go to
     children[0]; if on the negative side go to children[1]; if it straddles the
     plane recursively process children[0] and continue the loop with children[1].
     At a leaf, iterates node->clipLinks (via nextInSector). For each model it:
     skips disabled models (!enabled); skips models already stamped with the current
     idClip::touchCount (dedupe across multiple overlapping sectors); skips models
     whose contents share no bit with parms.contentMask; skips models whose
     absBounds do not really overlap parms.bounds (strict > / < checks on all 3
     axes, touching faces count as overlap). If parms.count >= parms.maxCount it
     logs a gameLocal.Warning and returns (aborts this branch); otherwise stamps
     check->touchCount = touchCount, stores the pointer and increments parms.count.
     @param node [EN] current sector tree node (root = clipSectors);
                 [RU] текущий узел дерева секторов (корень = clipSectors).
     @param parms [EN] in/out query parameters and output list;
                  [RU] входные/выходные параметры запроса и выходной список.
[RU] ClipModelsTouchingBounds_r: рекурсивный (но со второй веткой через цикл)
     широкофазный сбор. Спускается по дереву с parms.bounds: если коробка запроса
     целиком на положительной стороне node->dist — в children[0]; целиком на
     отрицательной — в children[1]; пересекает плоскость — рекурсивно обрабатывает
     children[0] и продолжает цикл с children[1]. В листе перебирает
     node->clipLinks (по nextInSector). Для каждой модели: пропускает отключённые
     (!enabled); пропускает уже помеченные текущим idClip::touchCount (дубли из
     нескольких секторов); пропускает модели, чьи contents не пересекаются с
     parms.contentMask; пропускает модели, чьи absBounds реально не пересекают
     parms.bounds (строгие проверки > / < по 3 осям; касание гранями считается
     пересечением). Если parms.count >= parms.maxCount — предупреждение
     gameLocal.Warning и выход (обрывает ветку); иначе ставит check->touchCount =
     touchCount, пишет указатель и увеличивает parms.count.
====================
*/
void idClip::ClipModelsTouchingBounds_r( const struct clipSector_s *node, listParms_t &parms ) const {

	// [EN] Iterative descent: the straddling case recurses into child[0] and keeps
	//      descending into child[1] in this loop. [RU] Итеративный спуск: при
	//      пересечении плоскости рекурсивно обрабатывается child[0], а цикл идёт в
	//      child[1].
	while( node->axis != -1 ) {
		if ( parms.bounds[0][node->axis] > node->dist ) {
			node = node->children[0];
		} else if ( parms.bounds[1][node->axis] < node->dist ) {
			node = node->children[1];
		} else {
			ClipModelsTouchingBounds_r( node->children[0], parms );
			node = node->children[1];
		}
	}

	// [EN] link: cursor over the leaf's doubly linked list of clipLink_t; check: clip
	//      model referenced by that link. [RU] link: курсор по двусвязному списку
	//      clipLink_t листа; check: клип-модель, на которую ссылается запись.
	for ( clipLink_t *link = node->clipLinks; link; link = link->nextInSector ) {
		idClipModel	*check = link->clipModel;

		// if the clip model is enabled
					// [EN] Skip disabled clip models. Original comment ("if the clip model is
					//      enabled"): [RU] если клип-модель выключена (enabled == false) —
					//      пропустить.
		if ( !check->enabled ) {
			continue;
		}

		// avoid duplicates in the list
					// [EN] Skip duplicates already added by this query. Original comment
					//      ("avoid duplicates in the list"): [RU] избежать дублей в списке.
		if ( check->touchCount == touchCount ) {
			continue;
		}

		// if the clip model does not have any contents we are looking for
					// [EN] Skip models without any wanted contents. Original comment ("if the
					//      clip model does not have any contents we are looking for"):
					//      [RU] если у клип-модели нет искомых contents — пропустить.
		if ( !( check->contents & parms.contentMask ) ) {
			continue;
		}

		// if the bounds really do overlap
					// [EN] Exact AABB overlap test. Original comment ("if the bounds really do
					//      overlap"): [RU] если границы реально не перекрываются — пропустить
					//      (проверяются все три оси; равенство на границе считается касанием).
		if (	check->absBounds[0][0] > parms.bounds[1][0] ||
				check->absBounds[1][0] < parms.bounds[0][0] ||
				check->absBounds[0][1] > parms.bounds[1][1] ||
				check->absBounds[1][1] < parms.bounds[0][1] ||
				check->absBounds[0][2] > parms.bounds[1][2] ||
				check->absBounds[1][2] < parms.bounds[0][2] ) {
			continue;
		}

		if ( parms.count >= parms.maxCount ) {
			// [EN] Buffer full: warn and abandon this branch; other branches may warn
			//      again. [RU] Буфер заполнен: предупреждение и выход из ветки; другие
			//      ветки могут предупредить ещё раз.
			gameLocal.Warning( "idClip::ClipModelsTouchingBounds_r: max count" );
			return;
		}

		check->touchCount = touchCount;
		parms.list[parms.count] = check;
		parms.count++;
	}
}

/*
================
idClip::ClipModelsTouchingBounds
================
*/
/*
====================
[EN] ClipModelsTouchingBounds: public broad-phase query. Rejects inside-out bounds
     (any axis with bounds[0] > bounds[1]): assert(false) in debug and returns 0.
     Fills parms with bounds expanded by vec3_boxEpsilon (same epsilon used in
     Link so near-touching boxes are found), contentMask, output list, count = 0,
     maxCount. Increments touchCount (new unique query stamp; first stamp after Init
     is 0), runs ClipModelsTouchingBounds_r from clipSectors, returns parms.count.
     @param bounds [EN] world-space AABB to search; [RU] мировой AABB поиска.
     @param contentMask [EN] required CONTENTS_* bits (-1 = any); [RU] нужные биты CONTENTS_* (-1 = любые).
     @param clipModelList [EN] output array for up to maxCount pointers;
                           [RU] выходной массив до maxCount указателей.
     @param maxCount [EN] capacity of clipModelList; [RU] ёмкость clipModelList.
     @return [EN] number of clip models stored; [RU] число записанных клип-моделей.
[RU] ClipModelsTouchingBounds: публичный широкофазный запрос. Отвергает
     вывернутые bounds (если по любой оси bounds[0] > bounds[1]): assert(false) в
     отладке и возврат 0. Заполняет parms: bounds расширены на vec3_boxEpsilon (тот
     же эпсилон, что в Link, чтобы находить почти касающиеся коробки), contentMask,
     выходной список, count = 0, maxCount. Увеличивает touchCount (новый уникальный
     штамп запроса; первый штамп после Init равен 0), запускает
     ClipModelsTouchingBounds_r от clipSectors и возвращает parms.count.
====================
*/
int idClip::ClipModelsTouchingBounds( const idBounds &bounds, int contentMask, idClipModel **clipModelList, int maxCount ) const {
	// [EN] parms: local query state filled below and passed to the recursive worker.
	// [RU] parms: локальное состояние запроса, заполняется ниже и передаётся в
	//      рекурсивный обход.
	listParms_t parms;

	if (	bounds[0][0] > bounds[1][0] ||
			bounds[0][1] > bounds[1][1] ||
			bounds[0][2] > bounds[1][2] ) {
		// [RU] По вырожденным или вывернутым bounds не следует идти по дереву.
		// we should not go through the tree for degenerate or backwards bounds
		assert( false );
		return 0;
	}

	parms.bounds[0] = bounds[0] - vec3_boxEpsilon;
	parms.bounds[1] = bounds[1] + vec3_boxEpsilon;
	parms.contentMask = contentMask;
	parms.list = clipModelList;
	parms.count = 0;
	parms.maxCount = maxCount;

	touchCount++;
	ClipModelsTouchingBounds_r( clipSectors, parms );

	return parms.count;
}

/*
================
idClip::EntitiesTouchingBounds
================
*/
/*
====================
[EN] EntitiesTouchingBounds: returns the distinct entities whose clip models overlap
     or touch `bounds` and match contentMask. Calls ClipModelsTouchingBounds to get
     up to MAX_GENTITIES clip models into a local array, then for each clip model
     scans entityList[0..entCount) to see whether its entity is already listed (an
     entity may own several clip models). New entities are appended; if entCount
     reaches maxCount it logs a warning and returns the partially filled count.
     @param bounds [EN] world-space query AABB; [RU] мировой AABB запроса.
     @param contentMask [EN] required CONTENTS_* bits; [RU] нужные биты CONTENTS_*.
     @param entityList [EN] output array of entity pointers; [RU] выходной массив указателей на сущности.
     @param maxCount [EN] capacity of entityList; [RU] ёмкость entityList.
     @return [EN] number of distinct entities written; [RU] число записанных различных сущностей.
[RU] EntitiesTouchingBounds: возвращает различные сущности, чьи клип-модели
     перекрывают или касаются `bounds` и подходят под contentMask. Вызывает
     ClipModelsTouchingBounds для до MAX_GENTITIES клип-моделей во временный
     массив, затем для каждой клип-модели ищет её сущность в entityList[0..entCount)
     (у одной сущности может быть несколько клип-моделей). Новые сущности
     дописываются; при достижении maxCount пишется предупреждение и возвращается
     частично заполненное количество.
====================
*/
int idClip::EntitiesTouchingBounds( const idBounds &bounds, int contentMask, idEntity **entityList, int maxCount ) const {
	// [EN] clipModelList: temporary candidate array (MAX_GENTITIES = 2048 entries);
	//      i: loop over candidate clip models; j: loop over already collected
	//      entities for dedupe; count: number of candidate clip models; entCount:
	//      number of distinct entities written to entityList. [RU] clipModelList:
	//      временный массив кандидатов (MAX_GENTITIES = 2048); i: индекс кандидатов;
	//      j: перебор уже собранных сущностей для устранения дублей; count: число
	//      кандидатов-клип-моделей; entCount: число различных сущностей в entityList.
	idClipModel *clipModelList[MAX_GENTITIES];
	int i, j, count, entCount;

	count = idClip::ClipModelsTouchingBounds( bounds, contentMask, clipModelList, MAX_GENTITIES );
	entCount = 0;
	for ( i = 0; i < count; i++ ) {
		// [RU] Сущность может уже быть в списке, так как одна сущность может
		// использовать несколько клип-моделей.
		// entity could already be in the list because an entity can use multiple clip models
		for ( j = 0; j < entCount; j++ ) {
			if ( entityList[j] == clipModelList[i]->entity ) {
				break;
			}
		}
		if ( j >= entCount ) {
			if ( entCount >= maxCount ) {
				gameLocal.Warning( "idClip::EntitiesTouchingBounds: max count" );
				return entCount;
			}
			entityList[entCount] = clipModelList[i]->entity;
			// [EN] Entity not seen yet: append it and bump the distinct count.
			// [RU] Сущность ещё не встречалась: добавляем и увеличиваем счётчик.
			entCount++;
		}
	}

	return entCount;
}

/*
====================
idClip::GetTraceClipModels

  an ent will be excluded from testing if:
  cm->entity == passEntity ( don't clip against the pass entity )
  cm->entity == passOwner ( missiles don't clip with owner )
  cm->owner == passEntity ( don't interact with your own missiles )
  cm->owner == passOwner ( don't interact with other missiles from same owner )
====================
*/
/*
====================
[EN] GetTraceClipModels: broad-phase candidate gathering plus pass-entity
     filtering. First collects clip models touching `bounds` with contentMask via
     ClipModelsTouchingBounds (up to MAX_GENTITIES). If passEntity is NULL returns
     immediately. Otherwise computes passOwner = owner of passEntity's physics first
     clip model when passEntity has at least one clip model (NULL otherwise), then
     for each candidate sets the slot to NULL when it must be ignored:
       cm->entity == passEntity  -> don't clip against the pass entity itself;
       cm->entity == passOwner   -> missiles don't clip with their owner;
       cm->owner  == passEntity  -> don't collide with projectiles passEntity owns;
       cm->owner  == passOwner   -> don't collide with other projectiles of the same owner.
     The original English rule block above the function is translated in the [RU]
     paragraph below. The function still returns the original `num`; filtered slots
     remain NULL in the array and every caller skips NULL entries.
     @param bounds [EN] world-space query AABB; [RU] мировой AABB запроса.
     @param contentMask [EN] required CONTENTS_* bits; [RU] нужные биты CONTENTS_*.
     @param passEntity [EN] entity to exclude with its projectiles, may be NULL;
                        [RU] исключаемая сущность с её снарядами или NULL.
     @param clipModelList [EN] output array with at least MAX_GENTITIES slots;
                          [RU] выходной массив минимум на MAX_GENTITIES слотов.
     @return [EN] array length including NULL slots; [RU] длина массива вместе с NULL-слотами.
[RU] GetTraceClipModels: сбор кандидатов широкой фазы и фильтрация pass-сущности.
     Сначала собирает клип-модели, касающиеся `bounds` с contentMask, через
     ClipModelsTouchingBounds (до MAX_GENTITIES). Если passEntity == NULL, сразу
     возвращает результат. Иначе вычисляет passOwner = владелец первой клип-модели
     физики passEntity, если у passEntity есть хотя бы одна клип-модель (иначе
     NULL), и для каждого кандидата ставит слот в NULL, если его надо игнорировать:
       cm->entity == passEntity  -> не сталкиваться с самой pass-сущностью;
       cm->entity == passOwner   -> снаряды не сталкиваются со своим владельцем;
       cm->owner  == passEntity  -> не сталкиваться со снарядами passEntity;
       cm->owner  == passOwner   -> не сталкиваться с другими снарядами того же владельца.
     Функция возвращает исходное `num`; отфильтрованные слоты остаются NULL, и все
     вызывающие пропускают NULL.
====================
*/
int idClip::GetTraceClipModels( const idBounds &bounds, int contentMask, const idEntity *passEntity, idClipModel **clipModelList ) const {
	// [EN] i: loop index; num: number of candidate clip models (array length, may
	//      include NULL slots after filtering); cm: current candidate clip model;
	//      passOwner: owner entity of passEntity's first clip model (e.g. the player
	//      owning a missile), or NULL when passEntity has no clip model.
	//      [RU] i: индекс цикла; num: число кандидатов (длина массива, может
	//      содержать NULL после фильтрации); cm: текущая клип-модель-кандидат;
	//      passOwner: сущность-владелец первой клип-модели passEntity (например,
	//      игрок, владеющий снарядом), или NULL, если у passEntity нет клип-модели.
	int i, num;
	idClipModel	*cm;
	idEntity *passOwner;

	num = ClipModelsTouchingBounds( bounds, contentMask, clipModelList, MAX_GENTITIES );

	if ( !passEntity ) {
		return num;
	}

	if ( passEntity->GetPhysics()->GetNumClipModels() > 0 ) {
		passOwner = passEntity->GetPhysics()->GetClipModel()->GetOwner();
	} else {
		passOwner = NULL;
	}

	for ( i = 0; i < num; i++ ) {

		cm = clipModelList[i];

				// [RU] Проверить, нужно ли игнорировать эту сущность (фильтрация passEntity/passOwner).
		// check if we should ignore this entity
		if ( cm->entity == passEntity ) {
						// [RU] Не сталкиваться с самой pass-сущностью.
			clipModelList[i] = NULL;			// don't clip against the pass entity
		} else if ( cm->entity == passOwner ) {
						// [RU] Снаряды не сталкиваются со своим владельцем.
			clipModelList[i] = NULL;			// missiles don't clip with their owner
		} else if ( cm->owner ) {
			if ( cm->owner == passEntity ) {
								// [RU] Не сталкиваться с собственными снарядами (чьё поле owner == passEntity).
				clipModelList[i] = NULL;		// don't clip against own missiles
			} else if ( cm->owner == passOwner ) {
								// [RU] Не сталкиваться с другими снарядами того же владельца.
				clipModelList[i] = NULL;		// don't clip against other missiles from same owner
			}
		}
	}

	return num;
}

/*
============
idClip::TraceRenderModel
============
*/
/*
====================
[EN] TraceRenderModel: exact collision against one render model's triangle mesh.
     Sets trace.fraction = 1.0f. If the segment start-end intersects
     touch->absBounds expanded by `radius`, calls
     gameRenderWorld->ModelTrace(modelTrace, touch->renderModelHandle, start, end,
     radius). On a hit fills: fraction = modelTrace.fraction; endAxis = axis
     (unchanged); endpos = modelTrace.point (original behavior: hit point, not
     sphere center); contact normal = triangle normal; dist = point dot normal;
     point = hit point; type = CONTACT_TRMVERTEX; modelFeature = 0; trmFeature = 0;
     contents = modelTrace.material->GetContentFlags(); material =
     modelTrace.material. Also stores the hit joint number into the clip model:
     touch->id = JOINT_HANDLE_TO_CLIPMODEL_ID(modelTrace.jointNumber) = -1-joint,
     which is a negative id; original NOTE says trace.c.id will then be the joint
     number (caller copies touch->id into contact c.id). Side effect: overwrites
     that render-model clip model's id field until it is linked/restored again.
     @param trace [EN] output trace, fraction initialized to 1; [RU] выходная трассировка (fraction = 1).
     @param start [EN] start of the swept sphere center; [RU] начало центра движущейся сферы.
     @param end [EN] end of the swept sphere center; [RU] конец центра движущейся сферы.
     @param radius [EN] sphere radius (0 for point traces); [RU] радиус сферы (0 для точки).
     @param axis [EN] orientation written to trace.endAxis; [RU] ориентация для trace.endAxis.
     @param touch [EN] non-const render-model clip model that owns the mesh;
                  [RU] render-клип-модель, владеющая сеткой (не const, т.к. правится id).
[RU] TraceRenderModel: точное столкновение с треугольной сеткой одной render-модели.
     Ставит trace.fraction = 1.0f. Если отрезок start-end пересекает
     touch->absBounds, расширенный на `radius`, вызывает
     gameRenderWorld->ModelTrace(modelTrace, touch->renderModelHandle, start, end,
     radius). При попадании заполняет: fraction = modelTrace.fraction; endAxis =
     axis (без изменений); endpos = modelTrace.point (особенность оригинала: точка
     попадания, а не центр сферы); normal контакта = нормаль треугольника; dist =
     скалярное произведение(point, normal); point = точка попадания; type =
     CONTACT_TRMVERTEX; modelFeature = 0; trmFeature = 0; contents =
     modelTrace.material->GetContentFlags(); material = modelTrace.material. Также
     пишет номер сустава в клип-модель: touch->id =
     JOINT_HANDLE_TO_CLIPMODEL_ID(modelTrace.jointNumber) = -1-joint (отрицательный
     id); оригинальное ПРИМЕЧАНИЕ говорит, что trace.c.id затем станет номером
     сустава (вызывающий копирует touch->id в c.id). Побочный эффект: поле id этой
     render-клип-модели перезаписывается до следующей привязки/восстановления.
====================
*/
void idClip::TraceRenderModel( trace_t &trace, const idVec3 &start, const idVec3 &end, const float radius, const idMat3 &axis, idClipModel *touch ) const {
	// [EN] Default: full movement (no hit). The exact test below can lower it.
	// [RU] По умолчанию: движение полностью (нет попадания). Точная проверка ниже
	// может его уменьшить.
	trace.fraction = 1.0f;

	// if the trace is passing through the bounds
	// [EN] Original comment: "if the trace is passing through the bounds" -> quick
	//      reject: only run the exact render-mesh test when the segment start-end
	//      intersects the render model's AABB expanded by the swept sphere radius.
	// [RU] Оригинальный комментарий: «если трассировка проходит через границы» ->
	//      быстрое отсечение: точная проверка по сетке выполняется только если
	//      отрезок start-end пересекает AABB render-модели, расширенный на радиус
	//      движущейся сферы.
	if ( touch->absBounds.Expand( radius ).LineIntersection( start, end ) ) {
		// [EN] modelTrace: result of gameRenderWorld->ModelTrace: fraction, hit point,
		//      triangle normal, material, render entity and nearest md5 joint number.
		//      [RU] modelTrace: результат gameRenderWorld->ModelTrace: fraction, точка
		//      попадания, нормаль треугольника, материал, render-сущность и номер
		//      ближайшего сустава md5.
		modelTrace_t modelTrace;

		// test with exact render model and modify trace_t structure accordingly
		// [EN] Original comment: "test with exact render model and modify trace_t
		//      structure accordingly" (below in the hit branch). ModelTrace sweeps a
		//      sphere of `radius` from start to end against the render mesh.
		// [RU] Оригинальный комментарий: «проверить точной render-моделью и
		//      соответственно изменить структуру trace_t» (ниже в ветке попадания).
		//      ModelTrace двигает сферу радиуса `radius` из start в end по сетке.
		if ( gameRenderWorld->ModelTrace( modelTrace, touch->renderModelHandle, start, end, radius ) ) {
			trace.fraction = modelTrace.fraction;
			// [EN] Note original behavior: endpos is set to the hit point rather than
			//      the swept sphere center, and endAxis is left equal to the input axis.
			// [RU] Особенность оригинала: endpos ставится в точку попадания, а не в
			//      центр движущейся сферы, а endAxis остаётся равным входной оси.
			trace.endAxis = axis;
			trace.endpos = modelTrace.point;
			trace.c.normal = modelTrace.normal;
			// [EN] Plane distance = dot(hit point, normal) since the normal is a unit
			//      vector and the plane passes through the hit point.
			// [RU] Расстояние до плоскости = скалярное произведение(точка попадания,
			//      нормаль), так как нормаль единичная, а плоскость проходит через
			//      точку попадания.
			trace.c.dist = modelTrace.point * modelTrace.normal;
			trace.c.point = modelTrace.point;
			trace.c.type = CONTACT_TRMVERTEX;
			trace.c.modelFeature = 0;
			trace.c.trmFeature = 0;
			trace.c.contents = modelTrace.material->GetContentFlags();
			trace.c.material = modelTrace.material;
			// [RU] Примечание: trace.c.id будет номером сустава (оригинальный
			// комментарий). Ниже номер сустава кодируется в поле id клип-модели как
			// отрицательное значение; вызывающий код скопирует touch->id в
			// trace.c.id. Побочный эффект: id самой render-клип-модели перезаписывается.
			// NOTE: trace.c.id will be the joint number
			touch->id = JOINT_HANDLE_TO_CLIPMODEL_ID( modelTrace.jointNumber );
		}
	}
}

/*
============
idClip::TraceModelForClipModel
============
*/
/*
====================
[EN] TraceModelForClipModel: returns the cached trace model for mdl when mdl !=
     NULL, or NULL for a point trace. If mdl is non-NULL but not a trace model,
     calls fatal gameLocal.Error with different messages depending on whether the
     clip model has an entity (prints model id and entity name) or not (prints only
     the model id); then returns the cached trace model pointer via the private
     friend access to traceModelIndex. Quirk: gameLocal.Error is fatal and normally
     does not return; the return statement after it exists only to satisfy the type.
     @param mdl [EN] clip model used as moving shape, or NULL for point;
                [RU] клип-модель движущейся формы или NULL для точки.
     @return [EN] cached trace model or NULL; [RU] кэшированная trace-модель или NULL.
[RU] TraceModelForClipModel: возвращает кэшированную trace-модель для mdl при mdl
     != NULL или NULL для трассировки точки. Если mdl не NULL, но не trace-модель —
     фатальная gameLocal.Error с разными сообщениями: с сущностью (id модели и имя
     сущности) или без неё (только id модели); затем возвращает указатель из кэша
     через доступ друга к traceModelIndex. Особенность: gameLocal.Error фатальна и
     обычно не возвращает управление; return после неё нужен лишь для типов.
====================
*/
const idTraceModel *idClip::TraceModelForClipModel( const idClipModel *mdl ) const {
	if ( !mdl ) {
		return NULL;
	} else {
		if ( !mdl->IsTraceModel() ) {
			if ( mdl->GetEntity() ) {
				gameLocal.Error( "TraceModelForClipModel: clip model %d on '%s' is not a trace model\n", mdl->GetId(), mdl->GetEntity()->name.c_str() );
			} else {
				gameLocal.Error( "TraceModelForClipModel: clip model %d is not a trace model\n", mdl->GetId() );
			}
		}
		return idClipModel::GetCachedTraceModel( mdl->traceModelIndex );
	}
}

/*
============
idClip::TestHugeTranslation
============
*/
/*
====================
[EN] TestHugeTranslation: file-local ID_INLINE sanity guard (not a member of idClip).
     If mdl != NULL and the squared distance from start to end exceeds
     Square(CM_MAX_TRACE_DIST) (CM_MAX_TRACE_DIST = 4096 world units; point traces
     with mdl == NULL are unlimited per CollisionModel.h), it triggers assert(0) in
     debug, fills results with an immediate blocking hit: fraction = 0, endpos =
     start, endAxis = trmAxis, zeroed contact, contact point = start,
     c.entityNum = ENTITYNUM_WORLD; logs diagnostics (clip model id and entity
     name/number when mdl has an entity) and returns true so the caller treats the
     move as blocked. Otherwise returns false. In release builds without assertions
     execution continues into the synthetic blocked result (original behavior).
     @param results [EN] trace result filled with the synthetic blocked hit on failure;
                    [RU] результат трассировки, заполняемый фиктивной блокировкой при срабатывании.
     @param mdl [EN] clip model being moved, or NULL for a point trace;
                [RU] движимая клип-модель или NULL для трассировки точки.
     @param start [EN] start position in world space; [RU] начальная позиция в мире.
     @param end [EN] requested end position in world space; [RU] желаемая конечная позиция в мире.
     @param trmAxis [EN] orientation used for endAxis in the synthetic result;
                     [RU] ориентация для endAxis в фиктивном результате.
     @return [EN] true if the translation was huge and results was filled;
             [RU] true, если перемещение огромно и results заполнен.
[RU] TestHugeTranslation: локальная для файла ID_INLINE проверка-предохранитель
     (не метод idClip). Если mdl != NULL и квадрат расстояния start->end больше
     Square(CM_MAX_TRACE_DIST) (CM_MAX_TRACE_DIST = 4096 мировых юнитов;
     трассировки точек при mdl == NULL не ограничены, см. CollisionModel.h), то в
     отладке срабатывает assert(0), results заполняется мгновенной блокировкой:
     fraction = 0, endpos = start, endAxis = trmAxis, контакт обнулён, точка
     контакта = start, c.entityNum = ENTITYNUM_WORLD; печатается диагностика (id
     клип-модели и имя/номер сущности, если есть) и возвращается true, чтобы
     вызывающий считал движение заблокированным. Иначе возвращается false. В
     релизе без assert выполнение продолжается с фиктивной блокировкой (оригинал).
====================
*/
ID_INLINE bool TestHugeTranslation( trace_t &results, const idClipModel *mdl, const idVec3 &start, const idVec3 &end, const idMat3 &trmAxis ) {
	if ( mdl != NULL && ( end - start ).LengthSqr() > Square( CM_MAX_TRACE_DIST ) ) {
		assert( 0 );

		results.fraction = 0.0f;
		results.endpos = start;
		results.endAxis = trmAxis;
		memset( &results.c, 0, sizeof( results.c ) );
		results.c.point = start;
		results.c.entityNum = ENTITYNUM_WORLD;

		if ( mdl->GetEntity() ) {
			gameLocal.Printf( "huge translation for clip model %d on entity %d '%s'\n", mdl->GetId(), mdl->GetEntity()->entityNumber, mdl->GetEntity()->GetName() );
		} else {
			gameLocal.Printf( "huge translation for clip model %d\n", mdl->GetId() );
		}
		return true;
	}
	return false;
}

/*
============
idClip::TranslationEntities
============
*/
/*
====================
[EN] TranslationEntities: sweeps the clip model/point from start to end against
     all clip models in the sector tree except the world (the world is not tested
     here at all; callers test it separately) and except those filtered by
     passEntity/passOwner. If TestHugeTranslation reports an absurd sweep it fills
     results and returns. Initializes results to no-hit (fraction 1, endpos = end,
     endAxis = trmAxis). Broad-phase bounds: for a point, the AABB of the segment
     start..end with radius 0; for a trace model, the swept AABB of trm->bounds
     along end-start with radius = bounding sphere radius of trm->bounds. For each
     candidate: render models are traced with TraceRenderModel (bumps
     numRenderModelTraces); others with collisionModelManager->Translation
     (bumps numTranslations). Keeps the candidate with the strictly smallest
     fraction (strict '<' means earlier candidates win ties); copies candidate
     trace into results, sets c.entityNum = touch->entity->entityNumber and
     c.id = touch->id; stops early at fraction 0. Returns nothing.
     @param results [EN] output trace; [RU] выходная трассировка.
     @param start [EN] start position in world space; [RU] начальная позиция в мире.
     @param end [EN] end position in world space; [RU] конечная позиция в мире.
     @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] orientation of the moved trace model; [RU] ориентация движимой trace-модели.
     @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
     @param passEntity [EN] entity to exclude with its projectiles, may be NULL;
                        [RU] исключаемая сущность с её снарядами или NULL.
[RU] TranslationEntities: свип клип-модели/точки из start в end по всем
     клип-моделям дерева секторов, кроме мира (мир здесь вообще не проверяется;
     вызывающий проверяет его отдельно) и кроме отфильтрованных passEntity/
     passOwner. Если TestHugeTranslation обнаруживает абсурдный свип, он заполняет
     results и функция возвращается. Изначально results без попадания (fraction 1,
     endpos = end, endAxis = trmAxis). Границы широкой фазы: для точки — AABB
     отрезка start..end с радиусом 0; для trace-модели — заметаемый AABB
     trm->bounds вдоль end-start с радиусом = радиус описанной сферы trm->bounds.
     Для каждого кандидата: render-модели трассируются TraceRenderModel
     (numRenderModelTraces++); остальные — collisionModelManager->Translation
     (numTranslations++). Оставляется кандидат со строго наименьшим fraction
     (строгое '<' — при равенстве побеждает более ранний); трассировка копируется
     в results, ставятся c.entityNum = touch->entity->entityNumber и c.id =
     touch->id; при fraction 0 цикл прерывается. Ничего не возвращает.
====================
*/
void idClip::TranslationEntities( trace_t &results, const idVec3 &start, const idVec3 &end,
						const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity ) {
	// [EN] i: candidate loop index; num: number of candidate slots returned by
	//      GetTraceClipModels (may include NULL slots); touch: current candidate clip
	//      model; clipModelList: candidate array (MAX_GENTITIES); traceBounds: swept
	//      world AABB of the point/box path used for broad-phase; radius: bounding
	//      sphere radius of the trace model (0 for a point), passed to
	//      TraceRenderModel; trace: scratch trace for the current candidate; trm:
	//      cached trace model of mdl (NULL for a point trace). [RU] i: индекс
	//      кандидата; num: число слотов от GetTraceClipModels (могут быть NULL);
	//      touch: текущая клип-модель-кандидат; clipModelList: массив кандидатов
	//      (MAX_GENTITIES); traceBounds: заметаемый мировой AABB пути точки/коробки
	//      для широкой фазы; radius: радиус описанной сферы trace-модели (0 для
	//      точки), передаётся в TraceRenderModel; trace: временная трассировка
	//      текущего кандидата; trm: кэшированная trace-модель mdl (NULL для точки).
	int i, num;
	idClipModel *touch, *clipModelList[MAX_GENTITIES];
	idBounds traceBounds;
	float radius;
	trace_t trace;
	const idTraceModel *trm;

	if ( TestHugeTranslation( results, mdl, start, end, trmAxis ) ) {
		return;
	}

	trm = TraceModelForClipModel( mdl );

	results.fraction = 1.0f;
	results.endpos = end;
	results.endAxis = trmAxis;

	// [EN] Point trace (no trace model): swept AABB is the segment itself, radius 0;
	//      otherwise swept bounds of the convex shape and its bounding sphere radius.
	// [RU] Трассировка точки (нет trace-модели): заметаемый AABB — сам отрезок,
	//      радиус 0; иначе заметаемые границы выпуклой формы и радиус её описанной сферы.
	if ( !trm ) {
		traceBounds.FromPointTranslation( start, end - start );
		radius = 0.0f;
	} else {
		traceBounds.FromBoundsTranslation( trm->bounds, start, trmAxis, end - start );
		radius = trm->bounds.GetRadius();
	}

	num = GetTraceClipModels( traceBounds, contentMask, passEntity, clipModelList );

	for ( i = 0; i < num; i++ ) {
		touch = clipModelList[i];

		if ( !touch ) {
			continue;
		}

		// [EN] Render models use exact mesh tracing with a sphere of `radius`;
		//      everything else uses the collision manager with the candidate's handle,
		//      origin and axis.
		// [RU] Render-модели используют точную трассировку по сетке сферой радиуса
		// `radius`; остальные — менеджер столкновений с хендлом, origin и axis кандидата.
		if ( touch->renderModelHandle != -1 ) {
			idClip::numRenderModelTraces++;
			TraceRenderModel( trace, start, end, radius, trmAxis, touch );
		} else {
			idClip::numTranslations++;
			collisionModelManager->Translation( &trace, start, end, trm, trmAxis, contentMask,
									touch->Handle(), touch->origin, touch->axis );
		}

		// [EN] Closer hit wins; on fraction 0 (immediate block) stop testing further
		//      candidates. [RU] Побеждает более близкое попадание; при fraction 0
		//      (мгновенная блокировка) остальные кандидаты не проверяются.
		if ( trace.fraction < results.fraction ) {
			results = trace;
			results.c.entityNum = touch->entity->entityNumber;
			results.c.id = touch->id;
			if ( results.fraction == 0.0f ) {
				break;
			}
		}
	}
}

/*
============
idClip::Translation
============
*/
/*
====================
[EN] Translation: main sweep query (shape or point) from start to end against the
     world and all non-pass entities. If TestHugeTranslation rejects the distance
     it fills results and returns true. trm = TraceModelForClipModel(mdl) (NULL for
     point, fatal error if mdl is a non-trace model). World test runs unless
     passEntity is the world entity (ENTITYNUM_WORLD): increments numTranslations,
     calls collisionModelManager->Translation with world handle 0, origin 0 and
     identity axis; sets results.c.entityNum to ENTITYNUM_WORLD on hit or
     ENTITYNUM_NONE otherwise; returns true immediately if fraction == 0 (blocked
     by world at once). When the world test is skipped, results is zeroed and set to
     fraction 1, endpos = end, endAxis = trmAxis. Then broad-phase bounds: for point
     the segment AABB radius 0; for trace model the swept bounds of trm->bounds and
     radius = bounding sphere radius. Candidate list via GetTraceClipModels.
     For each non-NULL candidate: render model -> numRenderModelTraces++ and
     TraceRenderModel; else numTranslations++ and collisionModelManager->Translation
     with candidate Handle()/origin/axis. If candidate fraction is strictly smaller
     than results.fraction, copy trace to results, set c.entityNum/c.id from the
     candidate and break at fraction 0. Returns results.fraction < 1.0f.
     @param results [EN] output trace; [RU] выходная трассировка.
     @param start [EN] start position in world space; [RU] начальная позиция в мире.
     @param end [EN] requested end position in world space; [RU] желаемая конечная позиция в мире.
     @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] orientation of the moved trace model; [RU] ориентация движимой trace-модели.
     @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
     @param passEntity [EN] entity to exclude (use world entity to skip world test);
                        [RU] исключаемая сущность (сущность мира отключает проверку мира).
     @return [EN] true if blocked before end (fraction < 1.0); [RU] true, если движение прервано до end (fraction < 1.0).
[RU] Translation: основной свип формы или точки из start в end против мира и всех
     сущностей кроме passEntity. Если TestHugeTranslation отвергает дистанцию, он
     заполняет results и функция возвращает true. trm = TraceModelForClipModel(mdl)
     (NULL для точки; фатальная ошибка, если mdl — не trace-модель). Проверка мира
     выполняется, если passEntity не сущность мира (ENTITYNUM_WORLD):
     numTranslations++, collisionModelManager->Translation с хендлом мира 0,
     origin 0 и единичной осью; results.c.entityNum = ENTITYNUM_WORLD при
     попадании или ENTITYNUM_NONE иначе; при fraction == 0 сразу возврат true
     (блокировка миром). Если проверка мира пропущена, results обнуляется и
     ставится fraction 1, endpos = end, endAxis = trmAxis. Затем границы широкой
     фазы: для точки AABB отрезка и радиус 0; для trace-модели заметаемые границы
     trm->bounds и radius = радиус описанной сферы. Кандидаты через
     GetTraceClipModels. Для каждого не-NULL кандидата: render-модель ->
     numRenderModelTraces++ и TraceRenderModel; иначе numTranslations++ и
     collisionModelManager->Translation с Handle()/origin/axis кандидата. Если
     fraction кандидата строго меньше results.fraction, трассировка копируется в
     results, ставятся c.entityNum/c.id кандидата, при fraction 0 цикл рвётся.
     Возвращает results.fraction < 1.0f.
====================
*/
bool idClip::Translation( trace_t &results, const idVec3 &start, const idVec3 &end,
						const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity ) {
	// [EN] i: candidate loop index; num: number of candidate slots (may include
	//      NULLs); touch: current candidate clip model; clipModelList: candidate
	//      array (MAX_GENTITIES); traceBounds: swept world AABB of the path;
	//      radius: bounding sphere radius of trm (0 for point); trace: scratch trace
	//      per candidate; trm: cached trace model of mdl or NULL for point trace.
	//      [RU] i: индекс кандидата; num: число слотов (могут быть NULL); touch:
	//      текущая клип-модель-кандидат; clipModelList: массив кандидатов
	//      (MAX_GENTITIES); traceBounds: заметаемый мировой AABB пути; radius:
	//      радиус описанной сферы trm (0 для точки); trace: временная трассировка
	//      кандидата; trm: кэшированная trace-модель mdl или NULL для точки.
	int i, num;
	idClipModel *touch, *clipModelList[MAX_GENTITIES];
	idBounds traceBounds;
	float radius;
	trace_t trace;
	const idTraceModel *trm;

	if ( TestHugeTranslation( results, mdl, start, end, trmAxis ) ) {
		return true;
	}

	trm = TraceModelForClipModel( mdl );

	if ( !passEntity || passEntity->entityNumber != ENTITYNUM_WORLD ) {
		// [RU] Проверить мир (модель мира, хендл 0).
		// test world
		idClip::numTranslations++;
		collisionModelManager->Translation( &results, start, end, trm, trmAxis, contentMask, 0, vec3_origin, mat3_default );
		results.c.entityNum = results.fraction != 1.0f ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
		if ( results.fraction == 0.0f ) {
			// [RU] Сразу заблокировано миром (fraction == 0) — вернуть true.
			return true;		// blocked immediately by the world
		}
	} else {
		memset( &results, 0, sizeof( results ) );
		results.fraction = 1.0f;
		results.endpos = end;
		results.endAxis = trmAxis;
	}

	// [EN] Choose broad-phase bounds/radius depending on point vs trace model.
	// [RU] Выбор границ широкой фазы и радиуса: точка или trace-модель.
	if ( !trm ) {
		traceBounds.FromPointTranslation( start, results.endpos - start );
		radius = 0.0f;
	} else {
		traceBounds.FromBoundsTranslation( trm->bounds, start, trmAxis, results.endpos - start );
		radius = trm->bounds.GetRadius();
	}

	num = GetTraceClipModels( traceBounds, contentMask, passEntity, clipModelList );

	for ( i = 0; i < num; i++ ) {
		touch = clipModelList[i];

		if ( !touch ) {
			continue;
		}

		// [EN] Exact render-mesh test vs collision-manager test for the candidate.
		// [RU] Точная проверка по сетке render-модели либо проверка через менеджер
		// столкновений для кандидата.
		if ( touch->renderModelHandle != -1 ) {
			idClip::numRenderModelTraces++;
			TraceRenderModel( trace, start, end, radius, trmAxis, touch );
		} else {
			idClip::numTranslations++;
			collisionModelManager->Translation( &trace, start, end, trm, trmAxis, contentMask,
									touch->Handle(), touch->origin, touch->axis );
		}

		// [EN] Keep the closest hit; on fraction 0 stop searching candidates.
		// [RU] Оставляем ближайшее попадание; при fraction 0 поиск кандидатов
		// прекращается.
		if ( trace.fraction < results.fraction ) {
			results = trace;
			results.c.entityNum = touch->entity->entityNumber;
			results.c.id = touch->id;
			if ( results.fraction == 0.0f ) {
				break;
			}
		}
	}

	return ( results.fraction < 1.0f );
}

/*
============
idClip::Rotation
============
*/
/*
====================
[EN] Rotation: rotational sweep of the trace model/point starting at `start`
     (rotation.GetOrigin() defines pivot) through the world and non-pass entities.
     trm = TraceModelForClipModel(mdl). World test runs unless passEntity is the
     world entity: increments numRotations, calls collisionModelManager->Rotation
     with world handle 0/origin 0/identity axis; sets results.c.entityNum to
     ENTITYNUM_WORLD on hit else ENTITYNUM_NONE; returns true immediately if
     fraction == 0. If world is skipped: zero results, fraction 1, endpos = start,
     endAxis = trmAxis * rotation.ToMat3() (final orientation after the rotation).
     Broad-phase bounds: for a point FromPointRotation(start, rotation); otherwise
     FromBoundsRotation(trm->bounds, start, trmAxis, rotation). For each candidate:
     NULL skipped; render models are skipped because rotational collision with
     render models is not supported (original comment); else numRotations++ and
     collisionModelManager->Rotation with candidate Handle()/origin/axis. Strictly
     smaller fraction replaces results and sets entityNum/id; break on fraction 0.
     Returns results.fraction < 1.0f. Quirk: there is no huge-translation guard here
     (rotational motion is bounded by the shape and axis anyway).
     @param results [EN] output trace; [RU] выходная трассировка.
     @param start [EN] rotation start/pivot position in world space; [RU] начальная позиция/центр вращения в мире.
     @param rotation [EN] rotation (axis, angle, origin) to apply; [RU] применяемое вращение (ось, угол, origin).
     @param mdl [EN] clip model or NULL for a point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] orientation of the trace model before rotation; [RU] ориентация trace-модели до вращения.
     @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
     @param passEntity [EN] entity to exclude (world entity skips the world test);
                        [RU] исключаемая сущность (сущность мира отключает проверку мира).
     @return [EN] true if blocked before completing the rotation; [RU] true, если вращение не завершено.
[RU] Rotation: вращательный свип trace-модели/точки из позиции `start` (центр
     вращения задаёт rotation.GetOrigin()) по миру и сущностям кроме passEntity.
     trm = TraceModelForClipModel(mdl). Проверка мира идёт, если passEntity не
     сущность мира: numRotations++, collisionModelManager->Rotation с хендлом мира
     0/origin 0/единичной осью; results.c.entityNum = ENTITYNUM_WORLD при
     попадании, иначе ENTITYNUM_NONE; при fraction == 0 сразу возврат true. Если
     мир пропущен: results обнуляется, fraction 1, endpos = start, endAxis = trmAxis
     * rotation.ToMat3() (итоговая ориентация после вращения). Границы широкой
     фазы: для точки FromPointRotation(start, rotation); иначе
     FromBoundsRotation(trm->bounds, start, trmAxis, rotation). Для каждого
     кандидата: NULL пропускается; render-модели пропускаются, т.к. вращательные
     столкновения с render-моделями не поддерживаются (оригинальный комментарий);
     иначе numRotations++ и collisionModelManager->Rotation с Handle()/origin/axis
     кандидата. Строго меньший fraction заменяет results и ставит entityNum/id;
     при fraction 0 цикл рвётся. Возвращает results.fraction < 1.0f. Особенность:
     защиты от огромного перемещения здесь нет (вращение ограничено размером формы).
====================
*/
bool idClip::Rotation( trace_t &results, const idVec3 &start, const idRotation &rotation,
					const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity ) {
	// [EN] i: candidate loop index; num: number of candidate slots (may contain
	//      NULL); touch: current candidate; clipModelList: candidate array
	//      (MAX_GENTITIES); traceBounds: rotational sweep AABB; trace: scratch trace
	//      per candidate; trm: cached trace model of mdl or NULL for point. [RU] i:
	//      индекс кандидата; num: число слотов (могут быть NULL); touch: текущий
	//      кандидат; clipModelList: массив кандидатов (MAX_GENTITIES); traceBounds:
	//      AABB вращательного свипа; trace: временная трассировка кандидата; trm:
	//      кэшированная trace-модель mdl или NULL для точки.
	int i, num;
	idClipModel *touch, *clipModelList[MAX_GENTITIES];
	idBounds traceBounds;
	trace_t trace;
	const idTraceModel *trm;

	trm = TraceModelForClipModel( mdl );

	if ( !passEntity || passEntity->entityNumber != ENTITYNUM_WORLD ) {
		// [RU] Проверить мир (хендл 0).
		// test world
		idClip::numRotations++;
		collisionModelManager->Rotation( &results, start, rotation, trm, trmAxis, contentMask, 0, vec3_origin, mat3_default );
		results.c.entityNum = results.fraction != 1.0f ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
		if ( results.fraction == 0.0f ) {
			// [RU] Сразу заблокировано миром (fraction == 0) — вернуть true.
			return true;		// blocked immediately by the world
		}
	} else {
		memset( &results, 0, sizeof( results ) );
		results.fraction = 1.0f;
		results.endpos = start;
		// [EN] When the world test is skipped, still compute the final orientation
		//      that a completed rotation would produce.
		// [RU] Если проверка мира пропущена, всё равно вычисляем итоговую ориентацию,
		//      которую дало бы завершённое вращение.
		results.endAxis = trmAxis * rotation.ToMat3();
	}

	// [EN] Broad-phase bounds: rotational sweep of point or trace-model bounds.
	// [RU] Границы широкой фазы: вращательный свип точки или bounds trace-модели.
	if ( !trm ) {
		traceBounds.FromPointRotation( start, rotation );
	} else {
		traceBounds.FromBoundsRotation( trm->bounds, start, trmAxis, rotation );
	}

	num = GetTraceClipModels( traceBounds, contentMask, passEntity, clipModelList );

	for ( i = 0; i < num; i++ ) {
		touch = clipModelList[i];

		if ( !touch ) {
			continue;
		}

		// no rotational collision with render models
		// [RU] Вращательные столкновения с render-моделями не поддерживаются —
		// пропустить.
		if ( touch->renderModelHandle != -1 ) {
			continue;
		}

		idClip::numRotations++;
		collisionModelManager->Rotation( &trace, start, rotation, trm, trmAxis, contentMask,
							touch->Handle(), touch->origin, touch->axis );

		// [EN] Closer rotation hit wins; fraction 0 stops the candidate loop.
		// [RU] Побеждает более близкое вращательное попадание; fraction 0
		// прекращает перебор кандидатов.
		if ( trace.fraction < results.fraction ) {
			results = trace;
			results.c.entityNum = touch->entity->entityNumber;
			results.c.id = touch->id;
			if ( results.fraction == 0.0f ) {
				break;
			}
		}
	}

	return ( results.fraction < 1.0f );
}

/*
============
idClip::Motion
============
*/
/*
====================
[EN] Motion: combined motion = translate the shape from start to end, then rotate
     it with the same rotation around the reached end position. Sequence:
      1. assert rotation pivot == start; TestHugeTranslation returns true with a
         blocked result if the translation is absurdly long.
      2. Degenerate dispatch above: pure Rotation for shape + non-trivial rotation
         with start == end; pure Translation when start != end and either no shape
         or trivial rotation; otherwise "no motion" result (fraction 1, endpos =
         start, endAxis = trmAxis) and false.
      3. trm = trace model of mdl (safe: mdl == NULL returned above); radius =
         trm->bounds.GetRadius().
      4. World translational test unless passEntity is world entity: fills
         translationalTrace via collisionModelManager->Translation(world handle 0);
         sets c.entityNum = WORLD on hit else NONE. If world skipped: zero
         translationalTrace, fraction 1, endpos = end, endAxis = trmAxis.
      5. If translationalTrace.fraction != 0 (translation was not blocked at once):
         build traceBounds from rotational sweep bounds at start, expand it by the
         actual translation dir = translationalTrace.endpos - start (negative
         component lowers traceBounds[0], positive raises traceBounds[1]); collect
         candidates with GetTraceClipModels and sweep each (render model via
         TraceRenderModel, otherwise collisionModelManager->Translation) updating
         translationalTrace on strictly smaller fraction, stopping at fraction 0.
         Else (world blocked translation immediately) num = -1 sentinel: no
         translation candidate list is built.
      6. endPosition = translationalTrace.endpos; endRotation = rotation moved to
         endPosition (SetOrigin).
      7. World rotational test at endPosition unless passEntity is world entity:
         fills rotationalTrace via collisionModelManager->Rotation; c.entityNum =
         WORLD on hit else NONE. If skipped: zero rotationalTrace, fraction 1,
         endpos = endPosition, endAxis = trmAxis * rotation.ToMat3().
      8. If rotationalTrace.fraction != 0: when num == -1 (translation was blocked
         at once) compute traceBounds via FromBoundsRotation(trm->bounds,
         endPosition, trmAxis, endRotation) and call GetTraceClipModels; otherwise
         reuse the candidate list gathered in step 5. Test each non-NULL, non-render
         candidate with collisionModelManager->Rotation at endPosition/endRotation,
         update rotationalTrace on smaller fraction, stop at 0.
      9. Combine: if rotationalTrace.fraction < 1 results = rotationalTrace, else
         results = translationalTrace and results.endAxis = rotationalTrace.endAxis.
         Then results.fraction = Max(translationalTrace.fraction,
         rotationalTrace.fraction) and return true if either phase fraction < 1.
     Original quirks preserved: (a) the final fraction is the MAX of the two phase
     fractions even when results was copied from a trace with a smaller fraction
     (e.g. translation hit at 0.5 and rotation completed at 1.0 copies the 0.5 trace
     but overwrites fraction to 1.0 while still returning true); (b) when
     translation had a candidate list, the rotation phase reuses that list instead
     of recomputing bounds at endPosition; (c) rotation is never tested against
     render models (they are skipped in step 8).
     @param results [EN] output combined trace; [RU] выходная совмещённая трассировка.
     @param start [EN] start position; must equal rotation.GetOrigin(); [RU] начальная позиция (= origin ротации).
     @param end [EN] desired end position of the translation phase; [RU] желаемая конечная позиция перемещения.
     @param rotation [EN] rotation applied after translating; [RU] вращение после перемещения.
     @param mdl [EN] clip model or NULL for point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] initial orientation of the shape; [RU] начальная ориентация формы.
     @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
     @param passEntity [EN] entity excluded from both phases, may be NULL; [RU] сущность, исключаемая в обеих фазах, или NULL.
     @return [EN] true if translation or rotation was blocked; [RU] true, если перемещение или вращение заблокировано.
[RU] Motion: совместное движение = перемещение формы из start в end, затем
     вращение тем же rotation вокруг достигнутой конечной позиции. Порядок:
       1. assert: центр rotation совпадает со start; TestHugeTranslation возвращает
          true с заблокированным результатом при абсурдно длинном перемещении.
       2. Вырожденные случаи выше: чистое Rotation для формы с ненулевым вращением
          при start == end; чистый Translation при start != end без формы или с
          нулевым вращением; иначе «нет движения» (fraction 1, endpos = start,
          endAxis = trmAxis) и false.
       3. trm = trace-модель mdl (безопасно: mdl == NULL уже обработан выше);
          radius = trm->bounds.GetRadius().
       4. Проверка мира для перемещения, если passEntity не сущность мира:
          заполняет translationalTrace через collisionModelManager->Translation
          (хендл мира 0); c.entityNum = WORLD при попадании, иначе NONE. Если мир
          пропущен: translationalTrace обнуляется, fraction 1, endpos = end,
          endAxis = trmAxis.
       5. Если translationalTrace.fraction != 0 (перемещение не заблокировано
          сразу): строим traceBounds по вращательному свипу из start, расширяем его
          на фактическое перемещение dir = translationalTrace.endpos - start
          (отрицательная компонента уменьшает traceBounds[0], положительная
          увеличивает traceBounds[1]); собираем кандидатов GetTraceClipModels и
          свипим каждого (render-модель через TraceRenderModel, иначе
          collisionModelManager->Translation), обновляя translationalTrace при
          строго меньшем fraction и останавливаясь на fraction 0. Иначе (мир сразу
          заблокировал перемещение) num = -1 — список кандидатов для перемещения не
          строится.
       6. endPosition = translationalTrace.endpos; endRotation = rotation с
          перенесённым в endPosition центром (SetOrigin).
       7. Проверка мира для вращения в endPosition, если passEntity не сущность мира:
          заполняет rotationalTrace через collisionModelManager->Rotation;
          c.entityNum = WORLD при попадании, иначе NONE. Если пропущено:
          rotationalTrace обнуляется, fraction 1, endpos = endPosition, endAxis =
          trmAxis * rotation.ToMat3().
       8. Если rotationalTrace.fraction != 0: при num == -1 (перемещение сразу
          заблокировано) считаем traceBounds через FromBoundsRotation(trm->bounds,
          endPosition, trmAxis, endRotation) и вызываем GetTraceClipModels; иначе
          переиспользуем список кандидатов из шага 5. Каждого не-NULL и не-render
          кандидата проверяем collisionModelManager->Rotation в
          endPosition/endRotation, обновляем rotationalTrace при меньшем fraction,
          останавливаемся на 0.
       9. Объединение: если rotationalTrace.fraction < 1, results = rotationalTrace;
          иначе results = translationalTrace и results.endAxis =
          rotationalTrace.endAxis. Затем results.fraction =
          Max(translationalTrace.fraction, rotationalTrace.fraction) и возврат true,
          если fraction любой фазы < 1.
     Особенности оригинала сохранены: (a) итоговый fraction — МАКСИМУМ fraction
     двух фаз, даже если results скопирован из трассировки с меньшим fraction
     (например, перемещение попало на 0.5, вращение завершилось на 1.0: копируется
     трассировка 0.5, но fraction перезаписывается в 1.0, а функция возвращает
     true); (b) если у фазы перемещения был список кандидатов, фаза вращения
     переиспользует его вместо пересчёта границ в endPosition; (c) вращение никогда
     не проверяется против render-моделей (они пропускаются на шаге 8).
====================
*/
bool idClip::Motion( trace_t &results, const idVec3 &start, const idVec3 &end, const idRotation &rotation,
					const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity ) {
	// [EN] i, num: candidate loop index and candidate count; touch: current
	//      candidate clip model; clipModelList: candidate array (MAX_GENTITIES);
	//      dir: effective translation of the translation phase
	//      (translationalTrace.endpos - start); endPosition: position reached after
	//      the translation phase where the rotation phase starts; traceBounds:
	//      broad-phase AABB for each phase; radius: bounding sphere radius of trm;
	//      translationalTrace, rotationalTrace: results of the two sequential phases;
	//      trace: scratch trace per candidate; endRotation: the requested rotation
	//      re-centred at endPosition; trm: cached trace model of mdl. [RU] i, num:
	//      индекс и число кандидатов; touch: текущая клип-модель-кандидат;
	//      clipModelList: массив кандидатов (MAX_GENTITIES); dir: фактическое
	//      перемещение фазы перемещения (translationalTrace.endpos - start);
	//      endPosition: позиция после фазы перемещения, с которой начинается
	//      вращение; traceBounds: AABB широкой фазы для каждой фазы; radius: радиус
	//      описанной сферы trm; translationalTrace, rotationalTrace: результаты двух
	//      последовательных фаз; trace: временная трассировка кандидата; endRotation:
	//      исходное вращение с центром в endPosition; trm: кэшированная
	//      trace-модель mdl.
	int i, num;
	idClipModel *touch, *clipModelList[MAX_GENTITIES];
	idVec3 dir, endPosition;
	idBounds traceBounds;
	float radius;
	trace_t translationalTrace, rotationalTrace, trace;
	idRotation endRotation;
	const idTraceModel *trm;

	// [EN] The rotation must be specified around the starting position.
	// [RU] Вращение должно быть задано вокруг начальной позиции.
	assert( rotation.GetOrigin() == start );

	if ( TestHugeTranslation( results, mdl, start, end, trmAxis ) ) {
		return true;
	}

	// [EN] Dispatch: a real shape with a non-zero rotation (angle != 0 and non-zero
	//      axis) is either a pure rotation (start == end, handled by Rotation) or a
	//      combined translation+rotation below. Without a shape (point trace, mdl ==
	//      NULL) rotation is ignored: start != end becomes a pure Translation, and
	//      start == end means no motion. A shape with trivial rotation and start !=
	//      end also becomes a pure Translation; if start == end nothing moves.
	// [RU] Ветвление: настоящая форма с ненулевым вращением (угол != 0 и ненулевая
	//      ось) — либо чистое вращение (start == end, вызывается Rotation), либо
	//      совместное перемещение+вращение ниже. Без формы (точка, mdl == NULL)
	//      вращение игнорируется: при start != end выполняется чистый Translation, а
	//      при start == end движения нет. Форма с нулевым вращением и start != end
	//      тоже даёт чистый Translation; при start == end ничего не движется.
	if ( mdl != NULL && rotation.GetAngle() != 0.0f && rotation.GetVec() != vec3_origin ) {
				// [RU] Если перемещения нет (start == end).
		// if no translation
		// [EN] Pure rotation: translation is zero, delegate to Rotation().
		// [RU] Чистое вращение: перемещения нет, делегируем в Rotation().
		if ( start == end ) {
						// [RU] Чистое вращение (делегируется в Rotation()).
			// pure rotation
			return Rotation( results, start, rotation, mdl, trmAxis, contentMask, passEntity );
		}
		// [EN] Pure translation (no shape-dependent rotation): delegate to Translation().
		// [RU] Чистое перемещение (вращение не учитывается): делегируем в Translation().
	} else if ( start != end ) {
			// [RU] Чистое перемещение (делегируется в Translation()).
		// pure translation
		return Translation( results, start, end, mdl, trmAxis, contentMask, passEntity );
		// [EN] No translation and no effective rotation: report "no hit" at start.
		// [RU] Нет ни перемещения, ни действующего вращения: сообщаем «нет
		// попадания» в start.
	} else {
			// [RU] Движения нет (ни перемещения, ни вращения).
		// no motion
		results.fraction = 1.0f;
		results.endpos = start;
		results.endAxis = trmAxis;
		return false;
	}

	trm = TraceModelForClipModel( mdl );

	radius = trm->bounds.GetRadius();

	// [EN] Translational world test (handle 0, identity pose). If passEntity is the
	//      world entity the world test is skipped and a neutral no-hit trace is set.
	// [RU] Проверка мира для перемещения (хендл 0, единичная поза). Если passEntity —
	// сущность мира, проверка мира пропускается и задаётся нейтральная трассировка
	// без попадания.
	if ( !passEntity || passEntity->entityNumber != ENTITYNUM_WORLD ) {
				// [RU] Поступательное столкновение с миром (хендл мира 0).
		// translational collision with world
		idClip::numTranslations++;
		collisionModelManager->Translation( &translationalTrace, start, end, trm, trmAxis, contentMask, 0, vec3_origin, mat3_default );
		translationalTrace.c.entityNum = translationalTrace.fraction != 1.0f ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
	} else {
		memset( &translationalTrace, 0, sizeof( translationalTrace ) );
		translationalTrace.fraction = 1.0f;
		translationalTrace.endpos = end;
		translationalTrace.endAxis = trmAxis;
	}

	// [EN] Only search entity candidates for translation if the world did not block
	//      the translation immediately (fraction == 0). Candidate bounds are the
	//      rotational sweep at start expanded by the actually travelled delta.
	// [RU] Ищем кандидатов-сущностей для перемещения только если мир не
	// заблокировал его сразу (fraction == 0). Границы кандидатов — вращательный
	// свип из start, расширенный на фактически пройденную дельту.
	if ( translationalTrace.fraction != 0.0f ) {

		// [EN] Start from the bounds needed for the rotation phase at start.
		// [RU] Берём границы, нужные для фазы вращения в start.
		traceBounds.FromBoundsRotation( trm->bounds, start, trmAxis, rotation );
		// [EN] dir = actual translation covered before any world hit. Expand
		//      traceBounds on the side the shape moves towards (lower bound if the
		//      component is negative, upper bound if positive).
		// [RU] dir = фактическое перемещение до возможного попадания в мир.
		// Расширяем traceBounds в сторону движения (нижнюю границу при отрицательной
		// компоненте, верхнюю — при положительной).
		dir = translationalTrace.endpos - start;
		for ( i = 0; i < 3; i++ ) {
			if ( dir[i] < 0.0f ) {
				traceBounds[0][i] += dir[i];
			}
			else {
				traceBounds[1][i] += dir[i];
			}
		}

		// [EN] Collect candidate clip models for the translation sweep.
		// [RU] Собираем клип-модели-кандидаты для свипа перемещения.
		num = GetTraceClipModels( traceBounds, contentMask, passEntity, clipModelList );

		for ( i = 0; i < num; i++ ) {
			touch = clipModelList[i];

			if ( !touch ) {
				continue;
			}

			// [EN] Render model -> exact mesh trace; other models -> collision manager.
			// [RU] Render-модель -> точная трассировка по сетке; остальные -> менеджер
			// столкновений.
			if ( touch->renderModelHandle != -1 ) {
				idClip::numRenderModelTraces++;
				TraceRenderModel( trace, start, end, radius, trmAxis, touch );
			} else {
				idClip::numTranslations++;
				collisionModelManager->Translation( &trace, start, end, trm, trmAxis, contentMask,
										touch->Handle(), touch->origin, touch->axis );
			}

			if ( trace.fraction < translationalTrace.fraction ) {
				translationalTrace = trace;
				translationalTrace.c.entityNum = touch->entity->entityNumber;
				translationalTrace.c.id = touch->id;
				// [EN] Immediate entity hit stops the candidate loop.
				// [RU] Мгновенное попадание в сущность прерывает перебор кандидатов.
				if ( translationalTrace.fraction == 0.0f ) {
					break;
				}
			}
		}
	// [EN] World blocked translation at fraction 0: mark candidate list as not built
	//      (num = -1) so the rotation phase builds its own bounds/list if needed.
	// [RU] Мир заблокировал перемещение на fraction 0: помечаем список кандидатов
	// как несобранный (num = -1), чтобы фаза вращения при необходимости построила
	// свои границы/список.
	} else {
		num = -1;
	}

	// [EN] The rotation phase starts where the translation phase ended (the end
	//      position or the world hit point) and rotates around that new position.
	// [RU] Фаза вращения начинается там, где закончилось перемещение (конечная
	// позиция или точка удара о мир), и вращается вокруг этой новой позиции.
	endPosition = translationalTrace.endpos;
	endRotation = rotation;
	endRotation.SetOrigin( endPosition );

	// [EN] Rotational world test at endPosition with endRotation (world handle 0).
	// [RU] Проверка мира для вращения в endPosition с endRotation (хендл мира 0).
	if ( !passEntity || passEntity->entityNumber != ENTITYNUM_WORLD ) {
				// [RU] Вращательное столкновение с миром (хендл мира 0).
		// rotational collision with world
		idClip::numRotations++;
		collisionModelManager->Rotation( &rotationalTrace, endPosition, endRotation, trm, trmAxis, contentMask, 0, vec3_origin, mat3_default );
		rotationalTrace.c.entityNum = rotationalTrace.fraction != 1.0f ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
	} else {
		memset( &rotationalTrace, 0, sizeof( rotationalTrace ) );
		rotationalTrace.fraction = 1.0f;
		rotationalTrace.endpos = endPosition;
		rotationalTrace.endAxis = trmAxis * rotation.ToMat3();
	}

	// [EN] Entity candidates are tested for rotation only if not already blocked at
	//      fraction 0 by the world. Reuse the previous candidate list unless it was
	//      never built (num == -1), in which case recompute bounds at endPosition.
	// [RU] Кандидаты-сущности проверяются на вращение, только если мир не
	// заблокировал его на fraction 0. Переиспользуем прежний список кандидатов,
	// если он вообще строился (num != -1); при num == -1 пересчитываем границы в
	// endPosition.
	if ( rotationalTrace.fraction != 0.0f ) {

		// [EN] Translation was blocked immediately, so build rotation-phase candidate
		//      bounds/list now.
		// [RU] Перемещение было заблокировано сразу — строим границы/список
		// кандидатов для фазы вращения сейчас.
		if ( num == -1 ) {
			traceBounds.FromBoundsRotation( trm->bounds, endPosition, trmAxis, endRotation );
			num = GetTraceClipModels( traceBounds, contentMask, passEntity, clipModelList );
		}

		for ( i = 0; i < num; i++ ) {
			touch = clipModelList[i];

			if ( !touch ) {
				continue;
			}

			// no rotational collision detection with render models
				// [RU] Вращательные столкновения с render-моделями не поддерживаются.
			if ( touch->renderModelHandle != -1 ) {
				continue;
			}

			idClip::numRotations++;
			collisionModelManager->Rotation( &trace, endPosition, endRotation, trm, trmAxis, contentMask,
								touch->Handle(), touch->origin, touch->axis );

			// [EN] Keep the closest rotation hit; stop at fraction 0.
			// [RU] Оставляем ближайшее вращательное попадание; при fraction 0 стоп.
			if ( trace.fraction < rotationalTrace.fraction ) {
				rotationalTrace = trace;
				rotationalTrace.c.entityNum = touch->entity->entityNumber;
				rotationalTrace.c.id = touch->id;
				if ( rotationalTrace.fraction == 0.0f ) {
					break;
				}
			}
		}
	}

	// [EN] Choose which phase trace is copied into results, then (original quirk)
	//      overwrite results.fraction with Max(translation fraction, rotation
	//      fraction) below. See detailed note in the function block above.
	// [RU] Выбираем, какая трассировка фазы копируется в results, затем
	// (особенность оригинала) перезаписываем results.fraction значением
	// Max(fraction перемещения, fraction вращения) ниже. Подробнее — в блоке функции.
	if ( rotationalTrace.fraction < 1.0f ) {
		results = rotationalTrace;
	} else {
		results = translationalTrace;
		results.endAxis = rotationalTrace.endAxis;
	}

	// [EN] ORIGINAL QUIRK: fraction is set to the maximum of the two phase
	//      fractions, even if results was copied from a trace with a smaller fraction
	//      (e.g. translation hit at 0.5, rotation fine at 1.0 -> results keeps the
	//      translational trace but fraction becomes 1.0 while return below is true).
	//      Preserved as-is, only commented.
	// [RU] ОСОБЕННОСТЬ ОРИГИНАЛА: fraction ставится в максимум fraction двух фаз,
	// даже если results скопирован из трассировки с меньшим fraction (например,
	// перемещение попало на 0.5, вращение прошло на 1.0 -> в results остаётся
	// трассировка перемещения, но fraction становится 1.0, а возврат ниже — true).
	// Оставлено как есть, только закомментировано.
	results.fraction = Max( translationalTrace.fraction, rotationalTrace.fraction );

	// [EN] True when either the translation or the rotation phase hit something
	//      (even though results.fraction may have been overwritten to 1.0 above).
	// [RU] True, если попадание было в фазе перемещения или вращения (хотя
	// results.fraction выше мог быть перезаписан в 1.0).
	return ( translationalTrace.fraction < 1.0f || rotationalTrace.fraction < 1.0f );
}

/*
============
idClip::Contacts
============
*/
/*
====================
[EN] Contacts: collects contact points while moving the trace model/point along dir
     for distance depth. trm = TraceModelForClipModel(mdl). World contacts: unless
     passEntity is the world entity, increments numContacts and calls
     collisionModelManager->Contacts(contacts, maxContacts, start, dir, depth, trm,
     trmAxis, contentMask, world handle 0, origin 0, identity axis); else 0. Marks
     each world contact with entityNum = ENTITYNUM_WORLD and id = 0. If the buffer is
     full (numContacts >= maxContacts) returns immediately. Broad-phase bounds:
     point -> idBounds(start).Expand(depth); trace model ->
     FromTransformedBounds(trm->bounds, start, trmAxis) then ExpandSelf(depth).
     Note bounds do not account for dir direction separately, only depth around the
     start pose (original behavior). Candidates via GetTraceClipModels(traceBounds,
     contentMask, passEntity). Each candidate: NULL skipped; render models skipped
     (original: no contacts with render models); increments numContacts statistic;
     asks collisionModelManager->Contacts(contacts + numContacts, maxContacts -
     numContacts, ..., candidate Handle()/origin/axis) for n contacts; for each of
     those sets contacts[numContacts].entityNum = touch->entity->entityNumber and
     .id = touch->id, increments numContacts; breaks when maxContacts reached.
     Returns total contacts written.
     @param contacts [EN] output array of contactInfo_t; [RU] выходной массив contactInfo_t.
     @param maxContacts [EN] capacity of contacts; [RU] ёмкость массива contacts.
     @param start [EN] starting position in world space; [RU] начальная позиция в мире.
     @param dir [EN] idVec6 direction: SubVec3(0) = translation direction, SubVec3(1)
                 reserved for rotation (unimplemented); [RU] idVec6 направление:
                 SubVec3(0) — направление перемещения, SubVec3(1) зарезервирован под
                 вращение (не реализовано).
     @param depth [EN] translation distance along dir.SubVec3(0); [RU] длина перемещения вдоль dir.SubVec3(0).
     @param mdl [EN] clip model or NULL for point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] orientation of the trace model; [RU] ориентация trace-модели.
     @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
     @param passEntity [EN] entity excluded with its projectiles, may be NULL; [RU] исключаемая сущность с её снарядами или NULL.
     @return [EN] number of contacts written (0..maxContacts); [RU] число записанных контактов (0..maxContacts).
[RU] Contacts: собирает точки контакта при движении trace-модели/точки по dir на
     расстояние depth. trm = TraceModelForClipModel(mdl). Контакты мира: если
     passEntity не сущность мира, numContacts++ и вызов
     collisionModelManager->Contacts(contacts, maxContacts, start, dir, depth, trm,
     trmAxis, contentMask, хендл мира 0, origin 0, единичная ось); иначе 0. Каждому
     контакту мира ставятся entityNum = ENTITYNUM_WORLD и id = 0. Если буфер полон
     (numContacts >= maxContacts) — сразу возврат. Границы широкой фазы: точка ->
     idBounds(start).Expand(depth); trace-модель -> FromTransformedBounds(trm->bounds,
     start, trmAxis), затем ExpandSelf(depth). Направление dir отдельно в границах не
     учитывается, только depth вокруг стартовой позы (поведение оригинала).
     Кандидаты через GetTraceClipModels(traceBounds, contentMask, passEntity).
     Каждый кандидат: NULL пропускается; render-модели пропускаются (оригинал: без
     контактов с render-моделями); numContacts++ (статистика); запрос
     collisionModelManager->Contacts(contacts + numContacts, maxContacts -
     numContacts, ..., Handle()/origin/axis кандидата) даёт n контактов; для каждого
     ставятся contacts[numContacts].entityNum = touch->entity->entityNumber и .id =
     touch->id, numContacts++; при заполнении maxContacts цикл рвётся. Возвращает
     общее число записанных контактов.
====================
*/
int idClip::Contacts( contactInfo_t *contacts, const int maxContacts, const idVec3 &start, const idVec6 &dir, const float depth,
					 const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity ) {
	// [EN] i: candidate index; j: contact index inside a candidate batch; num:
	//      number of broad-phase candidate slots; n: contacts added by the current
	//      candidate; numContacts: total contacts written (world + entities, also
	//      next write offset); touch: current candidate clip model; clipModelList:
	//      candidate array (MAX_GENTITIES); traceBounds: broad-phase AABB expanded by
	//      depth; trm: cached trace model of mdl (NULL for point). [RU] i: индекс
	//      кандидата; j: индекс контакта в пачке кандидата; num: число слотов
	//      широкой фазы; n: число контактов текущего кандидата; numContacts: всего
	//      записано контактов (мир + сущности, он же смещение записи); touch:
	//      текущая клип-модель-кандидат; clipModelList: массив кандидатов
	//      (MAX_GENTITIES); traceBounds: AABB широкой фазы, расширенный на depth;
	//      trm: кэшированная trace-модель mdl (NULL для точки).
	int i, j, num, n, numContacts;
	idClipModel *touch, *clipModelList[MAX_GENTITIES];
	idBounds traceBounds;
	const idTraceModel *trm;

	trm = TraceModelForClipModel( mdl );

	if ( !passEntity || passEntity->entityNumber != ENTITYNUM_WORLD ) {
		// [RU] Проверить мир (хендл 0); если passEntity — сущность мира, мир
		// пропускается.
		// test world
		idClip::numContacts++;
		numContacts = collisionModelManager->Contacts( contacts, maxContacts, start, dir, depth, trm, trmAxis, contentMask, 0, vec3_origin, mat3_default );
	} else {
		numContacts = 0;
	}

	// [EN] World contacts get the special world entity number and clip model id 0.
	// [RU] Контактам мира ставятся специальный номер сущности мира и id клип-модели 0.
	for ( i = 0; i < numContacts; i++ ) {
		contacts[i].entityNum = ENTITYNUM_WORLD;
		contacts[i].id = 0;
	}

	if ( numContacts >= maxContacts ) {
		return numContacts;
	}

	// [EN] Broad-phase box around the start pose expanded by depth (point case uses
	//      a zero-size box at start).
	// [RU] Широкофазная коробка вокруг стартовой позы, расширенная на depth (для
	// точки — коробка нулевого размера в start).
	if ( !trm ) {
		traceBounds = idBounds( start ).Expand( depth );
	} else {
		traceBounds.FromTransformedBounds( trm->bounds, start, trmAxis );
		traceBounds.ExpandSelf( depth );
	}

	// [EN] Candidate clip models overlapping the broad-phase box.
	// [RU] Клип-модели-кандидаты, перекрывающие коробку широкой фазы.
	num = GetTraceClipModels( traceBounds, contentMask, passEntity, clipModelList );

	for ( i = 0; i < num; i++ ) {
		touch = clipModelList[i];

		if ( !touch ) {
			continue;
		}

		// [RU] Контакты с render-моделями не собираются — пропустить.
		// no contacts with render models
		if ( touch->renderModelHandle != -1 ) {
			continue;
		}

		// [EN] Statistics counter increments per collision-manager Contacts call.
		// [RU] Счётчик статистики увеличивается на каждый вызов Contacts менеджера.
		idClip::numContacts++;
		// [EN] Append this candidate's contacts into the remaining space of the output
		//      array (capacity = maxContacts - numContacts already written).
		// [RU] Дописываем контакты кандидата в оставшееся место массива (ёмкость =
		// maxContacts - уже записанное numContacts).
		n = collisionModelManager->Contacts( contacts + numContacts, maxContacts - numContacts,
								start, dir, depth, trm, trmAxis, contentMask,
									touch->Handle(), touch->origin, touch->axis );

		// [EN] Tag each newly written contact with the candidate's entity number and
		//      clip-model id.
		// [RU] Помечаем каждый новый контакт номером сущности и id клип-модели кандидата.
		for ( j = 0; j < n; j++ ) {
			contacts[numContacts].entityNum = touch->entity->entityNumber;
			contacts[numContacts].id = touch->id;
			numContacts++;
		}

		if ( numContacts >= maxContacts ) {
			break;
		}
	}

	return numContacts;
}

/*
============
idClip::Contents
============
*/
/*
====================
[EN] Contents: returns the OR of all CONTENTS_* flags (restricted to contentMask)
     overlapping the given point/trace model at `start`. trm =
     TraceModelForClipModel(mdl). World: unless passEntity is the world entity,
     increments numContents and calls collisionModelManager->Contents(start, trm,
     trmAxis, contentMask, world handle 0, origin 0, identity axis); otherwise 0.
     Broad-phase bounds: point -> zero-size box [start, start]; rotated trace model ->
     FromTransformedBounds(trm->bounds, start, trmAxis); unrotated -> local bounds
     shifted by start. Candidates via GetTraceClipModels(traceBounds, -1, passEntity)
     (mask -1 picks every content type; per-entity filtering happens here). For each
     non-NULL candidate: render models skipped (no contents test with render models);
     if (touch->contents & contentMask) == 0 skip (entity has no wanted contents); if
     (touch->contents & contents) == touch->contents skip (all wanted contents of
     this entity are already present in the result); numContents++; run exact
     collisionModelManager->Contents(start, trm, trmAxis, contentMask, touch->Handle(),
     touch->origin, touch->axis); on non-zero result OR in (touch->contents &
     contentMask). Returns accumulated contents (0 = free space).
     @param start [EN] world-space position to test; [RU] проверяемая позиция в мире.
     @param mdl [EN] clip model or NULL for point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] orientation of the trace model; [RU] ориентация trace-модели.
     @param contentMask [EN] contents bits of interest; [RU] интересующие биты contents.
     @param passEntity [EN] entity excluded with its projectiles, may be NULL; [RU] исключаемая сущность с её снарядами или NULL.
     @return [EN] bitwise OR of matching contents flags (0 = free); [RU] побитовое ИЛИ подходящих флагов contents (0 = пусто).
[RU] Contents: возвращает ИЛИ всех флагов CONTENTS_* (ограниченных contentMask),
     перекрывающих точку/trace-модель в `start`. trm = TraceModelForClipModel(mdl).
     Мир: если passEntity не сущность мира, numContents++ и вызов
     collisionModelManager->Contents(start, trm, trmAxis, contentMask, хендл мира 0,
     origin 0, единичная ось); иначе 0. Границы широкой фазы: точка -> коробка
     нулевого размера [start, start]; повёрнутая trace-модель ->
     FromTransformedBounds(trm->bounds, start, trmAxis); неповёрнутая -> локальные
     bounds, сдвинутые на start. Кандидаты через GetTraceClipModels(traceBounds, -1,
     passEntity) (маска -1 берёт все типы contents; фильтрация по сущностям идёт
     здесь). Для каждого не-NULL кандидата: render-модели пропускаются (без проверки
     contents); если (touch->contents & contentMask) == 0 — пропустить (у сущности
     нет нужных contents); если (touch->contents & contents) == touch->contents —
     пропустить (все нужные contents этой сущности уже есть в результате);
     numContents++; точная проверка collisionModelManager->Contents(start, trm,
     trmAxis, contentMask, touch->Handle(), touch->origin, touch->axis); при
     ненулевом результате добавляем (touch->contents & contentMask). Возвращает
     накопленные contents (0 = свободное пространство).
====================
*/
int idClip::Contents( const idVec3 &start, const idClipModel *mdl, const idMat3 &trmAxis, int contentMask, const idEntity *passEntity ) {
	// [EN] i: candidate index; num: number of candidate slots; contents: accumulated
	//      bitwise OR of matching contents flags (initially world, then entities);
	//      touch: current candidate clip model; clipModelList: candidate array
	//      (MAX_GENTITIES); traceBounds: broad-phase AABB of the shape/point;
	//      trm: cached trace model of mdl (NULL for point). [RU] i: индекс
	//      кандидата; num: число слотов; contents: накопленное побитовое ИЛИ
	//      подходящих флагов contents (сначала мир, затем сущности); touch: текущая
	//      клип-модель-кандидат; clipModelList: массив кандидатов (MAX_GENTITIES);
	//      traceBounds: AABB широкой фазы формы/точки; trm: кэшированная
	//      trace-модель mdl (NULL для точки).
	int i, num, contents;
	idClipModel *touch, *clipModelList[MAX_GENTITIES];
	idBounds traceBounds;
	const idTraceModel *trm;

	trm = TraceModelForClipModel( mdl );

	if ( !passEntity || passEntity->entityNumber != ENTITYNUM_WORLD ) {
		// [RU] Проверить мир (хендл 0); если passEntity — сущность мира, мир
		// пропускается.
		// test world
		idClip::numContents++;
		contents = collisionModelManager->Contents( start, trm, trmAxis, contentMask, 0, vec3_origin, mat3_default );
	} else {
		contents = 0;
	}

	// [EN] Broad-phase bounds: point box, rotated trace-model bounds, or fast
	//      translation-only bounds when the axis is identity.
	// [RU] Границы широкой фазы: коробка точки, bounds повёрнутой trace-модели или
	// быстрый сдвиг bounds без поворота при единичной оси.
	if ( !trm ) {
		traceBounds[0] = start;
		traceBounds[1] = start;
	} else if ( trmAxis.IsRotated() ) {
		traceBounds.FromTransformedBounds( trm->bounds, start, trmAxis );
	} else {
		traceBounds[0] = trm->bounds[0] + start;
		traceBounds[1] = trm->bounds[1] + start;
	}

	// [EN] Gather all candidates regardless of contents (-1 matches every bit); the
	//      per-entity content filtering is done in the loop below.
	// [RU] Собираем всех кандидатов независимо от contents (-1 совпадает со всеми
	// битами); фильтрация по contents сущностей — в цикле ниже.
	num = GetTraceClipModels( traceBounds, -1, passEntity, clipModelList );

	for ( i = 0; i < num; i++ ) {
		touch = clipModelList[i];

		if ( !touch ) {
			continue;
		}

		// [RU] Проверка contents с render-моделями не выполняется — пропустить.
		// no contents test with render models
		if ( touch->renderModelHandle != -1 ) {
			continue;
		}

		// [RU] Если у сущности нет ни одних искомых contents — пропустить.
		// if the entity does not have any contents we are looking for
		if ( ( touch->contents & contentMask ) == 0 ) {
			continue;
		}

		// [RU] Если у сущности нет новых флагов contents (все её искомые флаги уже
		// есть в результате) — пропустить.
		// if the entity has no new contents flags
		if ( ( touch->contents & contents ) == touch->contents ) {
			continue;
		}

		idClip::numContents++;
		// [EN] Exact overlap test against this candidate; if it overlaps, OR in only
		//      the requested bits of its contents.
		// [RU] Точная проверка перекрытия с кандидатом; при перекрытии добавляем в
		// результат только запрошенные биты его contents.
		if ( collisionModelManager->Contents( start, trm, trmAxis, contentMask, touch->Handle(), touch->origin, touch->axis ) ) {
			contents |= ( touch->contents & contentMask );
		}
	}

	return contents;
}

/*
============
idClip::TranslationModel
============
*/
/*
====================
[EN] TranslationModel: sweeps the trace model/point from start to end only against
     the single collision model `model` positioned at modelOrigin/modelAxis. Thin
     wrapper: increments idClip::numTranslations and forwards directly to
     collisionModelManager->Translation. No world/entity broad phase, no
     passEntity filtering, no render-model support.
     @param results [EN] output trace; [RU] выходная трассировка.
     @param start [EN] start position in world space; [RU] начальная позиция в мире.
     @param end [EN] end position in world space; [RU] конечная позиция в мире.
     @param mdl [EN] clip model or NULL for point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] orientation of the moved trace model; [RU] ориентация движимой trace-модели.
     @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
     @param model [EN] collision model handle to test against; [RU] хендл collision-модели для проверки.
     @param modelOrigin [EN] world position of that model; [RU] мировая позиция этой модели.
     @param modelAxis [EN] world orientation of that model; [RU] мировая ориентация этой модели.
[RU] TranslationModel: свип trace-модели/точки из start в end только против одной
     collision-модели `model`, размещённой в modelOrigin/modelAxis. Обёртка:
     увеличивает idClip::numTranslations и напрямую вызывает
     collisionModelManager->Translation. Без широкой фазы мира/сущностей, без
     фильтрации passEntity и без поддержки render-моделей.
====================
*/
void idClip::TranslationModel( trace_t &results, const idVec3 &start, const idVec3 &end,
					const idClipModel *mdl, const idMat3 &trmAxis, int contentMask,
					cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) {
	// [EN] trm: trace model of mdl (NULL for a point trace); local `trm` variable
	//      used for the collision-model trace. [RU] trm: trace-модель mdl (NULL для
	//      точки); локальная переменная `trm` для трассировки в менеджере.
	const idTraceModel *trm = TraceModelForClipModel( mdl );
	idClip::numTranslations++;
	collisionModelManager->Translation( &results, start, end, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
}

/*
============
idClip::RotationModel
============
*/
/*
====================
[EN] RotationModel: rotates the trace model/point against the single collision
     model `model` at modelOrigin/modelAxis. Increments idClip::numRotations and
     forwards to collisionModelManager->Rotation.
     @param results [EN] output trace; [RU] выходная трассировка.
     @param start [EN] start/pivot position in world space; [RU] начальная позиция/центр вращения в мире.
     @param rotation [EN] rotation to apply; [RU] применяемое вращение.
     @param mdl [EN] clip model or NULL for point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] orientation of the rotated trace model; [RU] ориентация вращаемой trace-модели.
     @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
     @param model [EN] collision model handle; [RU] хендл collision-модели.
     @param modelOrigin [EN] model world position; [RU] мировая позиция модели.
     @param modelAxis [EN] model world orientation; [RU] мировая ориентация модели.
[RU] RotationModel: вращает trace-модель/точку против одной collision-модели
     `model` в modelOrigin/modelAxis. Увеличивает idClip::numRotations и вызывает
     collisionModelManager->Rotation.
====================
*/
void idClip::RotationModel( trace_t &results, const idVec3 &start, const idRotation &rotation,
					const idClipModel *mdl, const idMat3 &trmAxis, int contentMask,
					cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) {
	// [EN] trm: trace model of mdl (NULL for a point trace). [RU] trm: trace-модель
	//      mdl (NULL для точки).
	const idTraceModel *trm = TraceModelForClipModel( mdl );
	idClip::numRotations++;
	collisionModelManager->Rotation( &results, start, rotation, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
}

/*
============
idClip::ContactsModel
============
*/
/*
====================
[EN] ContactsModel: collects contacts between the trace model/point and the single
     collision model `model` at modelOrigin/modelAxis. Increments
     idClip::numContacts and returns the result of collisionModelManager->Contacts.
     @param contacts [EN] output contact array; [RU] выходной массив контактов.
     @param maxContacts [EN] capacity of contacts; [RU] ёмкость массива contacts.
     @param start [EN] starting position in world space; [RU] начальная позиция в мире.
     @param dir [EN] idVec6 direction: SubVec3(0) translation, SubVec3(1) reserved;
                 [RU] idVec6 направление: SubVec3(0) — перемещение, SubVec3(1) резерв.
     @param depth [EN] translation distance along dir; [RU] длина перемещения вдоль dir.
     @param mdl [EN] clip model or NULL for point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] orientation of the trace model; [RU] ориентация trace-модели.
     @param contentMask [EN] contents bit mask to collide with; [RU] маска contents.
     @param model [EN] collision model handle; [RU] хендл collision-модели.
     @param modelOrigin [EN] model world position; [RU] мировая позиция модели.
     @param modelAxis [EN] model world orientation; [RU] мировая ориентация модели.
     @return [EN] number of contacts written; [RU] число записанных контактов.
[RU] ContactsModel: собирает контакты trace-модели/точки с одной collision-моделью
     `model` в modelOrigin/modelAxis. Увеличивает idClip::numContacts и возвращает
     результат collisionModelManager->Contacts.
====================
*/
int idClip::ContactsModel( contactInfo_t *contacts, const int maxContacts, const idVec3 &start, const idVec6 &dir, const float depth,
					const idClipModel *mdl, const idMat3 &trmAxis, int contentMask,
					cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) {
	// [EN] trm: trace model of mdl (NULL for a point trace). [RU] trm: trace-модель
	//      mdl (NULL для точки).
	const idTraceModel *trm = TraceModelForClipModel( mdl );
	idClip::numContacts++;
	return collisionModelManager->Contacts( contacts, maxContacts, start, dir, depth, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
}

/*
============
idClip::ContentsModel
============
*/
/*
====================
[EN] ContentsModel: returns the contents flags matching contentMask at the
     trace model/point position against the single collision model `model` at
     modelOrigin/modelAxis. Increments idClip::numContents and returns
     collisionModelManager->Contents.
     @param start [EN] world-space position to test; [RU] проверяемая позиция в мире.
     @param mdl [EN] clip model or NULL for point; [RU] клип-модель или NULL для точки.
     @param trmAxis [EN] orientation of the trace model; [RU] ориентация trace-модели.
     @param contentMask [EN] contents bits of interest; [RU] интересующие биты contents.
     @param model [EN] collision model handle; [RU] хендл collision-модели.
     @param modelOrigin [EN] model world position; [RU] мировая позиция модели.
     @param modelAxis [EN] model world orientation; [RU] мировая ориентация модели.
     @return [EN] matching contents flags (0 = free); [RU] подходящие флаги contents (0 = пусто).
[RU] ContentsModel: возвращает флаги contents по маске contentMask в позиции
     trace-модели/точки против одной collision-модели `model` в
     modelOrigin/modelAxis. Увеличивает idClip::numContents и возвращает результат
     collisionModelManager->Contents.
====================
*/
int idClip::ContentsModel( const idVec3 &start,
					const idClipModel *mdl, const idMat3 &trmAxis, int contentMask,
					cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) {
	// [EN] trm: trace model of mdl (NULL for a point trace). [RU] trm: trace-модель
	//      mdl (NULL для точки).
	const idTraceModel *trm = TraceModelForClipModel( mdl );
	idClip::numContents++;
	return collisionModelManager->Contents( start, trm, trmAxis, contentMask, model, modelOrigin, modelAxis );
}

/*
============
idClip::GetModelContactFeature
============
*/
/*
====================
[EN] GetModelContactFeature: reconstructs the geometry of a contact feature into
     `winding` (an idFixedWinding, fixed-capacity polygon/point list). Starts with
     winding.Clear() and handle = -1. Determines the collision handle:
       * clipModel == NULL -> handle = 0 (the world model);
       * clipModel is a render model (renderModelHandle != -1) -> winding gets the
         single world-space contact.point and the function returns true early (no
         edge/vertex/polygon feature exists for render meshes);
       * clipModel is a trace model -> handle = SetupTrmModel(cached trace model,
         clipModel->material) (temporary collision handle for the trace shape);
       * otherwise handle = clipModel->collisionModelHandle.
     If handle != -1, switches on contact.type and asks the collision manager for
     geometry in the model's LOCAL space:
       CONTACT_EDGE: GetModelEdge(handle, contact.modelFeature, start, end) ->
         winding += start; winding += end (a segment);
       CONTACT_MODELVERTEX: GetModelVertex(handle, contact.modelFeature, start) ->
         winding += start (one point);
       CONTACT_TRMVERTEX: GetModelPolygon(handle, contact.modelFeature, winding)
         (the model polygon that a trace-model vertex hit);
       other/unknown types: no case, winding stays empty.
     Then, if clipModel != NULL, every winding point p is transformed from model
     local to world space as p *= clipModel->axis then p += clipModel->origin.
     For clipModel == NULL the world geometry is already in world space. Finally
     returns true (original implementation has no failure path despite bool return;
     if handle == -1 or an unknown contact type is passed it still returns true with
     an empty winding).
     @param contact [EN] contact whose modelFeature/type identify the geometry;
                    [RU] контакт, чьи modelFeature/type задают геометрию.
     @param clipModel [EN] clip model the contact belongs to, or NULL for the world;
                      [RU] клип-модель контакта или NULL для мира.
     @param winding [EN] output polygon/points in world space; [RU] выходной полигон/точки в мировых координатах.
     @return [EN] true (always in original implementation); [RU] true (в оригинале всегда).
[RU] GetModelContactFeature: восстанавливает геометрию признака контакта в
     `winding` (idFixedWinding — список точек/полигон фиксированной ёмкости).
     Начинает с winding.Clear() и handle = -1. Определяет хендл collision-модели:
       * clipModel == NULL -> handle = 0 (модель мира);
       * clipModel — render-модель (renderModelHandle != -1) -> в winding кладётся
         одна точка contact.point (уже в мире) и ранний возврат true (у render-сеток
         нет рёбер/вершин/полигонов collision-модели);
       * clipModel — trace-модель -> handle = SetupTrmModel(кэшированная
         trace-модель, clipModel->material) (временный хендл для формы);
       * иначе handle = clipModel->collisionModelHandle.
     Если handle != -1, по contact.type запрашивается геометрия в ЛОКАЛЬНОМ
     пространстве модели:
       CONTACT_EDGE: GetModelEdge(handle, contact.modelFeature, start, end) ->
         winding += start; winding += end (отрезок);
       CONTACT_MODELVERTEX: GetModelVertex(handle, contact.modelFeature, start) ->
         winding += start (одна точка);
       CONTACT_TRMVERTEX: GetModelPolygon(handle, contact.modelFeature, winding)
         (полигон модели, в который попала вершина trace-модели);
       другие/неизвестные типы: ветки нет, winding остаётся пустым.
     Затем, если clipModel != NULL, каждая точка p контура переводится из
     локальных координат модели в мировые: p *= clipModel->axis, затем p +=
     clipModel->origin. При clipModel == NULL геометрия мира уже в мировых
     координатах. В конце возвращается true (в оригинале нет пути ошибки несмотря
     на bool; при handle == -1 или неизвестном типе контакта тоже вернётся true с
     пустым winding).
====================
*/
bool idClip::GetModelContactFeature( const contactInfo_t &contact, const idClipModel *clipModel, idFixedWinding &winding ) const {
	// [EN] i: winding vertex loop index during world transform; handle: collision
	//      model handle used to query geometry (0 = world, temporary trace-model
	//      handle, or loaded collision handle); start, end: temporary edge/vertex
	//      endpoints returned by GetModelEdge/GetModelVertex in model-local space.
	//      [RU] i: индекс вершины контура при преобразовании в мир; handle: хендл
	//      collision-модели для запроса геометрии (0 = мир, временный хендл
	//      trace-модели или загруженный collision-хендл); start, end: временные
	//      концы ребра/вершины из GetModelEdge/GetModelVertex в локальных
	//      координатах модели.
	int i;
	cmHandle_t handle;
	idVec3 start, end;

	handle = -1;
	winding.Clear();

	if ( clipModel == NULL ) {
		handle = 0;
	} else {
		if ( clipModel->renderModelHandle != -1 ) {
			winding += contact.point;
			return true;
		} else if ( clipModel->traceModelIndex != -1 ) {
			handle = collisionModelManager->SetupTrmModel( *idClipModel::GetCachedTraceModel( clipModel->traceModelIndex ), clipModel->material );
		} else {
			handle = clipModel->collisionModelHandle;
		}
	}

	// [RU] Если контакт с collision-моделью (handle != -1) — извлечь её признак.
	// if contact with a collision model
	if ( handle != -1 ) {
		switch( contact.type ) {
			case CONTACT_EDGE: {
				// [RU] Признак контакта на модели — ребро collision-модели.
				// the model contact feature is a collision model edge
				collisionModelManager->GetModelEdge( handle, contact.modelFeature, start, end );
				winding += start;
				winding += end;
				break;
			}
			case CONTACT_MODELVERTEX: {
				// [RU] Признак контакта на модели — вершина collision-модели.
				// the model contact feature is a collision model vertex
				collisionModelManager->GetModelVertex( handle, contact.modelFeature, start );
				winding += start;
				break;
			}
			case CONTACT_TRMVERTEX: {
				// [RU] Признак контакта на модели — полигон collision-модели.
				// the model contact feature is a collision model polygon
				collisionModelManager->GetModelPolygon( handle, contact.modelFeature, winding );
				break;
			}
		}
	}

	// [RU] Преобразовать контур в мировые координаты (локальные точки ->
	// умножить на axis -> прибавить origin).
	// transform the winding to world space
	if ( clipModel ) {
		for ( i = 0; i < winding.GetNumPoints(); i++ ) {
			winding[i].ToVec3() *= clipModel->axis;
			winding[i].ToVec3() += clipModel->origin;
		}
	}

	return true;
}

/*
============
idClip::PrintStatistics
============
*/
/*
====================
[EN] PrintStatistics: debug output. Prints one line via gameLocal.Printf with
     "t = %-3d, r = %-3d, m = %-3d, render = %-3d, contents = %-3d, contacts = %-3d"
     for numTranslations, numRotations, numMotions, numRenderModelTraces,
     numContents, numContacts, then resets all six counters (including numMotions)
     to zero. Quirk: numMotions is never incremented anywhere, so "m" is always 0.
[RU] PrintStatistics: отладочный вывод. Печатает через gameLocal.Printf строку
     "t = %-3d, r = %-3d, m = %-3d, render = %-3d, contents = %-3d, contacts = %-3d"
     для numTranslations, numRotations, numMotions, numRenderModelTraces,
     numContents, numContacts, затем обнуляет все шесть счётчиков (включая
     numMotions). Особенность: numMotions нигде не увеличивается, поэтому "m"
     всегда 0.
====================
*/
void idClip::PrintStatistics( void ) {
	gameLocal.Printf( "t = %-3d, r = %-3d, m = %-3d, render = %-3d, contents = %-3d, contacts = %-3d\n",
					numTranslations, numRotations, numMotions, numRenderModelTraces, numContents, numContacts );
	numRotations = numTranslations = numMotions = numRenderModelTraces = numContents = numContacts = 0;
}

/*
============
idClip::DrawClipModels
============
*/
/*
====================
[EN] DrawClipModels: debug visualization of everything near `eye`. Builds
     bounds = idBounds(eye).Expand(radius) (AABB of a cube around the view point),
     asks ClipModelsTouchingBounds(bounds, -1, clipModelList, MAX_GENTITIES) for all
     clip models regardless of contents, then for each model skips the one owned by
     passEntity (typically the local player view entity), and draws:
       * render model (renderModelHandle != -1): cyan DebugBounds of its absBounds;
       * any other: collisionModelManager->DrawModel(Handle(), origin, axis, eye,
         radius) which renders collision polygons/edges within radius around eye.
     Debug only; no effect on gameplay.
     @param eye [EN] world-space viewpoint/center of the search; [RU] точка обзора/центр поиска в мире.
     @param radius [EN] search/draw radius in world units; [RU] радиус поиска/отрисовки в юнитах мира.
     @param passEntity [EN] entity to skip (may be NULL); [RU] пропускаемая сущность (может быть NULL).
[RU] DrawClipModels: отладочная визуализация всего рядом с `eye`. Строит bounds =
     idBounds(eye).Expand(radius) (AABB куба вокруг точки обзора), запрашивает
     ClipModelsTouchingBounds(bounds, -1, clipModelList, MAX_GENTITIES) для всех
     клип-моделей независимо от contents, затем для каждой модели пропускает
     принадлежащую passEntity (обычно сущность вида локального игрока) и рисует:
       * render-модель (renderModelHandle != -1): голубой DebugBounds по absBounds;
       * остальные: collisionModelManager->DrawModel(Handle(), origin, axis, eye,
         radius) — каркас полигонов/рёбер в радиусе вокруг eye.
     Только отладка, на геймплей не влияет.
====================
*/
void idClip::DrawClipModels( const idVec3 &eye, const float radius, const idEntity *passEntity ) {
	// [EN] i: loop index over drawn models; num: number of clip models found;
	//      bounds: cube centered at eye expanded by radius (broad-phase search box);
	//      clipModelList: candidate array (MAX_GENTITIES); clipModel: current model
	//      being drawn. [RU] i: индекс отрисовываемых моделей; num: число найденных
	//      клип-моделей; bounds: куб вокруг eye, расширенный на radius (коробка
	//      поиска); clipModelList: массив кандидатов (MAX_GENTITIES); clipModel:
	//      текущая отрисовываемая модель.
	int				i, num;
	idBounds		bounds;
	idClipModel		*clipModelList[MAX_GENTITIES];
	idClipModel		*clipModel;

	bounds = idBounds( eye ).Expand( radius );

	num = idClip::ClipModelsTouchingBounds( bounds, -1, clipModelList, MAX_GENTITIES );

	for ( i = 0; i < num; i++ ) {
		clipModel = clipModelList[i];
		if ( clipModel->GetEntity() == passEntity ) {
			continue;
		}
		if ( clipModel->renderModelHandle != -1 ) {
			gameRenderWorld->DebugBounds( colorCyan, clipModel->GetAbsBounds() );
		} else {
			collisionModelManager->DrawModel( clipModel->Handle(), clipModel->GetOrigin(), clipModel->GetAxis(), eye, radius );
		}
	}
}

/*
============
idClip::DrawModelContactFeature
============
*/
/*
====================
[EN] DrawModelContactFeature: debug-draws a contact feature and labels its material.
     Calls GetModelContactFeature(contact, clipModel, winding); if it returns false
     returns false (currently unreachable because GetModelContactFeature always
     returns true). axis = contact.normal.ToMat3() gives an orthonormal basis with
     axis[0] along the normal and axis[1], axis[2] in the contact plane.
     If winding has exactly one point (vertex/point contact): draws via
     gameRenderWorld->DebugLine:
       - cyan line from point to point + 2.0*axis[0] (normal arrow of length 2),
       - white tangent segment along axis[1] from -1 to +1,
       - white tangent segment along axis[2] from -1 to +1 (a cross marker).
     Otherwise (edge with 2 points or polygon with 3+): draws cyan outline segments
     from winding[i] to winding[(i+1) % numPoints], wrapping around.
     Then negates axis[0] and axis[2] (so text is readable from the other side) and
     draws the material name with gameRenderWorld->DrawText(material->GetName(),
     winding.GetCenter() - 4.0f * axis[2], scale 0.1f, white, axis, align 1,
     lifetime 5000 ms). All lines use the `lifetime` argument (debug clock ms).
     Returns true. Debug only; note contact.material is assumed non-NULL.
     @param contact [EN] contact to visualize; [RU] визуализируемый контакт.
     @param clipModel [EN] clip model of the contact, or NULL for world; [RU] клип-модель контакта или NULL для мира.
     @param lifetime [EN] lifetime of debug lines in milliseconds (0 = default/one cleanup);
                    [RU] время жизни отладочных линий в миллисекундах (0 = до очистки).
     @return [EN] true if drawn, false if feature extraction failed; [RU] true при отрисовке, false при ошибке извлечения.
[RU] DrawModelContactFeature: отладочно рисует признак контакта и подписывает его
     материал. Вызывает GetModelContactFeature(contact, clipModel, winding); при
     false возвращает false (сейчас недостижимо, т.к. GetModelContactFeature всегда
     возвращает true). axis = contact.normal.ToMat3() даёт ортонормированный базис:
     axis[0] вдоль нормали, axis[1], axis[2] в плоскости контакта.
     Если в winding ровно одна точка (контакт-вершина/точка), через
     gameRenderWorld->DebugLine рисуются:
       - голубая линия от point до point + 2.0*axis[0] (стрелка нормали длины 2);
       - белый отрезок касательной по axis[1] от -1 до +1;
       - белый отрезок касательной по axis[2] от -1 до +1 (крест).
     Иначе (ребро из 2 точек или полигон из 3+): голубые отрезки контура от
     winding[i] до winding[(i+1) % numPoints] с замыканием.
     Затем axis[0] и axis[2] инвертируются (чтобы текст читался с другой стороны)
     и через gameRenderWorld->DrawText рисуется имя материала
     (material->GetName(), центр winding минус 4.0f*axis[2], масштаб 0.1f, белый,
     axis, выравнивание 1, время жизни 5000 мс). Линии используют аргумент
     `lifetime` (миллисекунды отладочных часов). Возвращает true. Только отладка;
     предполагается contact.material != NULL.
====================
*/
bool idClip::DrawModelContactFeature( const contactInfo_t &contact, const idClipModel *clipModel, int lifetime ) const {
	// [EN] i: winding vertex index when drawing an outline; axis: orthonormal basis
	//      built from contact.normal (axis[0] = normal, axis[1]/axis[2] tangent to
	//      the surface, per idVec3::ToMat3); winding: polygon/point(s) of the contact
	//      feature returned by GetModelContactFeature in world space. [RU] i: индекс
	//      вершины контура при отрисовке; axis: ортонормированный базис из
	//      contact.normal (axis[0] = нормаль, axis[1]/axis[2] касательные к
	//      поверхности, см. idVec3::ToMat3); winding: полигон/точки признака контакта
	//      из GetModelContactFeature в мировых координатах.
	int i;
	idMat3 axis;
	idFixedWinding winding;

	if ( !GetModelContactFeature( contact, clipModel, winding ) ) {
		return false;
	}

	axis = contact.normal.ToMat3();

	// [EN] Single point (vertex/point contact): draw normal arrow plus tangent cross.
	// [RU] Одна точка (контакт-вершина/точка): рисуем стрелку нормали и крест касательных.
	if ( winding.GetNumPoints() == 1 ) {
		gameRenderWorld->DebugLine( colorCyan, winding[0].ToVec3(), winding[0].ToVec3() + 2.0f * axis[0], lifetime );
		gameRenderWorld->DebugLine( colorWhite, winding[0].ToVec3() - 1.0f * axis[1], winding[0].ToVec3() + 1.0f * axis[1], lifetime );
		gameRenderWorld->DebugLine( colorWhite, winding[0].ToVec3() - 1.0f * axis[2], winding[0].ToVec3() + 1.0f * axis[2], lifetime );
	// [EN] Edge/polygon contact: draw a closed cyan outline through all winding points.
	// [RU] Контакт-ребро/полигон: рисуем замкнутый голубой контур по всем точкам winding.
	} else {
		for ( i = 0; i < winding.GetNumPoints(); i++ ) {
			gameRenderWorld->DebugLine( colorCyan, winding[i].ToVec3(), winding[(i+1)%winding.GetNumPoints()].ToVec3(), lifetime );
		}
	}

	// [EN] Flip the normal and one tangent so the debug text is readable from the
	//      opposite side (original behavior); text is placed 4 units behind center.
	// [RU] Инвертируем нормаль и одну касательную, чтобы отладочный текст читался с
	//      обратной стороны (оригинал); текст ставится на 4 юнита позади центра.
	axis[0] = -axis[0];
	axis[2] = -axis[2];
	gameRenderWorld->DrawText( contact.material->GetName(), winding.GetCenter() - 4.0f * axis[2], 0.1f, colorWhite, axis, 1, 5000 );

	return true;
}
