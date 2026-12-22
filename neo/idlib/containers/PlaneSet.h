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

// [EN] Include guard: prevents this header from being included more than once.
// [RU] Защита от повторного включения: не даёт подключить заголовок более одного раза.
#ifndef __PLANESET_H__
#define __PLANESET_H__

/*
===============================================================================

	Plane Set

===============================================================================
*/

/*
[EN] idPlaneSet is an idList<idPlane> paired with an idHashIndex. Each time a new plane
     is inserted via FindPlane, the plane and its opposite (-plane) are appended together
     and both are registered in the hash under a coarse key derived from the plane distance.
     This lets callers look up a plane with a normal/distance tolerance and get its index in
     the list, while the flipped plane is always stored as a paired entry.
     Invariant: entries are added only through FindPlane and removed only through Clear;
     direct use of inherited idList mutation methods would leave `hash` out of sync.

[RU] idPlaneSet — это idList<idPlane> вместе с idHashIndex. При каждом добавлении новой
     плоскости через FindPlane плоскость и противоположная ей (-plane) добавляются парой,
     и обе регистрируются в хеше под грубым ключом, вычисленным по расстоянию плоскости.
     Это позволяет искать плоскость с допусками по нормали и расстоянию и получать её индекс
     в списке, а противоположная плоскость всегда хранится как парная запись.
     Инвариант: записи добавляются только через FindPlane и удаляются только через Clear;
     прямое использование унаследованных методов изменения idList рассинхронизирует `hash`.
*/
class idPlaneSet : public idList<idPlane> {
public:

	// [EN] Removes all planes and frees the hash index storage.
	// [RU] Удаляет все плоскости и освобождает память хеш-индекса.
	// [EN] Parameters: none.
	// [RU] Параметры: нет.
	// [EN] @return Nothing (void).
	// [RU] @return Ничего (void).
	void					Clear( void ) { idList<idPlane>::Clear(); hash.Free(); }

	// [EN] Searches for an existing plane matching `plane` within `normalEps` and `distEps`.
	//      If found, returns its list index; otherwise appends the plane together with its
	//      opposite (-plane), registers both in the hash, and returns the index of `plane`.
	// [RU] Ищет существующую плоскость, совпадающую с `plane` в пределах `normalEps` и `distEps`.
	//      Если найдена — возвращает её индекс в списке; иначе добавляет плоскость вместе с
	//      противоположной (-plane), регистрирует обе в хеше и возвращает индекс `plane`.
	// [EN] @param plane Plane to find or insert.
	// [RU] @param plane Плоскость для поиска или добавления.
	// [EN] @param normalEps Maximum allowed difference between plane normals passed to idPlane::Compare.
	// [RU] @param normalEps Максимально допустимое различие нормалей, передаваемое в idPlane::Compare.
	// [EN] @param distEps Maximum allowed distance difference; must be <= 0.125f (asserted).
	// [RU] @param distEps Максимально допустимое различие расстояний; должно быть <= 0.125f (проверяется assert).
	// [EN] @return Index of the existing matching plane or of the newly inserted `plane`.
	// [RU] @return Индекс существующей подходящей плоскости или только что добавленной `plane`.
	int						FindPlane( const idPlane &plane, const float normalEps, const float distEps );

private:
	// [EN] Hash index mapping coarse distance buckets to indices in this plane list.
	// [RU] Хеш-индекс, сопоставляющий грубые корзины расстояния индексам в этом списке плоскостей.
	idHashIndex				hash;
};

/*
[EN] idPlaneSet::FindPlane
     Looks for a plane equal to `plane` within the given tolerances, or inserts `plane` and its
     opposite. The hash key is (int)(fabs(plane.Dist()) * 0.125f). Because `distEps` is asserted
     to be <= 0.125f, a matching plane can lie in the same or an adjacent bucket, so buckets
     hashKey-1, hashKey and hashKey+1 are scanned. On a miss, two planes are appended and
     inserted into the hash under hashKey:
       - If plane.Type() is in [PLANETYPE_NEGX, PLANETYPE_TRUEAXIAL) (negative axial planes
         -X, -Y, -Z), -plane is appended first and plane second; the returned index is Num()-1.
       - Otherwise plane is appended first and -plane second; the returned index is Num()-2.
     Thus the returned index always addresses the slot holding the requested `plane`
     orientation, and the positive axial orientation is stored before its negative counterpart.
[RU] idPlaneSet::FindPlane
     Ищет плоскость, совпадающую с `plane` в заданных допусках, либо добавляет `plane` и
     противоположную ей плоскость. Хеш-ключ равен (int)(fabs(plane.Dist()) * 0.125f). Так как
     по assert distEps <= 0.125f, подходящая плоскость может оказаться в той же или соседней
     корзине, поэтому просматриваются корзины hashKey-1, hashKey и hashKey+1. При промахе
     добавляются две плоскости, и обе регистрируются в хеше под ключом hashKey:
       - Если plane.Type() входит в [PLANETYPE_NEGX, PLANETYPE_TRUEAXIAL) (отрицательные осевые
         плоскости -X, -Y, -Z), сначала добавляется -plane, затем plane; возвращаемый индекс
         равен Num()-1.
       - Иначе сначала добавляется plane, затем -plane; возвращаемый индекс равен Num()-2.
     Таким образом, возвращаемый индекс всегда указывает на слот с запрошенной ориентацией
     `plane`, а положительная осевая ориентация хранится перед отрицательной.
[EN] @param plane Plane to search for or insert; its opposite is stored as a paired entry.
[RU] @param plane Плоскость для поиска или добавления; противоположная хранится как парная запись.
[EN] @param normalEps Tolerance on the normal components (passed to idPlane::Compare).
[RU] @param normalEps Допуск по компонентам нормали (передаётся в idPlane::Compare).
[EN] @param distEps Tolerance on the plane distance; assert requires distEps <= 0.125f.
[RU] @param distEps Допуск по расстоянию плоскости; assert требует distEps <= 0.125f.
[EN] @return Index in this list of the found or newly inserted plane.
[RU] @return Индекс найденной или только что добавленной плоскости в этом списке.
[EN] Complexity: average O(1 + entries checked in the three buckets); worst case O(n) if
     hash chains are long. A cache miss appends two entries and grows the list and hash.
[RU] Сложность: в среднем O(1 + число проверяемых записей в трёх корзинах); в худшем случае
     O(n) при длинных цепочках хеша. При промахе добавляются две записи и растут список и хеш.
*/
ID_INLINE int idPlaneSet::FindPlane( const idPlane &plane, const float normalEps, const float distEps ) {
	// [EN] i — current plane-list index in a hash chain; border — bucket offset (-1, 0, +1);
	//      hashKey — base hash bucket computed from the absolute plane distance.
	// [RU] i — текущий индекс плоскости в списке из цепочки хеша; border — смещение корзины (-1, 0, +1);
	//      hashKey — базовый хеш-ключ, вычисленный по абсолютному расстоянию плоскости.
	int i, border, hashKey;

	// [EN] The ±1 bucket search only guarantees coverage when distEps <= 0.125f.
	// [RU] Поиск по соседним корзинам ±1 гарантирует попадание только при distEps <= 0.125f.
	assert( distEps <= 0.125f );

	// [EN] Coarse bucket key: absolute distance scaled by 0.125f (buckets of 8 units).
	// [RU] Грубый ключ корзины: абсолютное расстояние, умноженное на 0.125f (корзины по 8 единиц).
	hashKey = (int)( idMath::Fabs( plane.Dist() ) * 0.125f );
	// [EN] Check the bucket itself and its two neighbors.
	// [RU] Проверяем саму корзину и двух её соседей.
	for ( border = -1; border <= 1; border++ ) {
		// [EN] Walk all plane indices registered in bucket (hashKey + border).
		// [RU] Проходим по всем индексам плоскостей, зарегистрированным в корзине (hashKey + border).
		for ( i = hash.First( hashKey + border ); i >= 0; i = hash.Next( i ) ) {
			// [EN] Found a plane equal within tolerances: return its existing index.
			// [RU] Найдена плоскость, равная в пределах допусков: возвращаем её существующий индекс.
			if ( (*this)[i].Compare( plane, normalEps, distEps ) ) {
				return i;
			}
		}
	}

	// [EN] Negative axial plane types (PLANETYPE_NEGX, NEGY, NEGZ): store the positive opposite first.
	// [RU] Отрицательные осевые типы плоскости (PLANETYPE_NEGX, NEGY, NEGZ): сначала сохраняем положительную противоположность.
	if ( plane.Type() >= PLANETYPE_NEGX && plane.Type() < PLANETYPE_TRUEAXIAL ) {
		// [EN] Append -plane, register its index under hashKey.
		// [RU] Добавляем -plane и регистрируем её индекс под hashKey.
		Append( -plane );
		hash.Add( hashKey, Num()-1 );
		// [EN] Append plane, register its index under hashKey.
		// [RU] Добавляем plane и регистрируем её индекс под hashKey.
		Append( plane );
		hash.Add( hashKey, Num()-1 );
		// [EN] Return the index of the requested plane (the second entry just appended).
		// [RU] Возвращаем индекс запрошенной плоскости (последней добавленной записи).
		return ( Num() - 1 );
	}
	else {
		// [EN] All other plane types: append the requested plane first.
		// [RU] Все остальные типы плоскостей: сначала добавляем запрошенную плоскость.
		Append( plane );
		hash.Add( hashKey, Num()-1 );
		// [EN] Then append its opposite (-plane).
		// [RU] Затем добавляем противоположную ей плоскость (-plane).
		Append( -plane );
		hash.Add( hashKey, Num()-1 );
		// [EN] Return the index of the requested plane (the first entry of the appended pair).
		// [RU] Возвращаем индекс запрошенной плоскости (первую запись добавленной пары).
		return ( Num() - 2 );
	}
}

#endif /* !__PLANESET_H__ */
