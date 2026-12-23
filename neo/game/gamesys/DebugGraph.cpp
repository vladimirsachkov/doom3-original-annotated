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
 * ===============================================================================
 * [EN] File overview (DebugGraph.cpp): implementation of the idDebugGraph ring-buffer debug plot. SetNumSamples
 *      zero-fills a fixed float array, AddValue advances a circular cursor, and Draw walks the buffer from the cursor
 *      (oldest sample) emitting DebugLine segments anchored to the local player's view. Notes on original code:
 *      AddValue/Draw assume a non-empty buffer (no guard), SetNumSamples clears MemoryUsed() bytes (capacity, at
 *      least Num()*sizeof(float)), and Draw passes gameLocal.msec as the DebugLine lifetime parameter.
 *
 * [RU] Обзор файла (DebugGraph.cpp): реализация отладочного графика idDebugGraph на кольцевом буфере.
 *      SetNumSamples обнуляет массив float фиксированного размера, AddValue двигает круговой курсор, а Draw обходит
 *      буфер от курсора (самый старый отсчёт) и испускает отрезки DebugLine, привязанные к виду локального игрока.
 *      Замечания об оригинале: AddValue/Draw предполагают непустой буфер (проверки нет), SetNumSamples обнуляет
 *      MemoryUsed() байт (ёмкость, не меньше Num()*sizeof(float)), а Draw передаёт gameLocal.msec как параметр
 *      времени жизни DebugLine.
 * ===============================================================================
 */
#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

/*
================
idDebugGraph::idDebugGraph
================
*/
/*
 * ====================
 * [EN] idDebugGraph: constructor. Only resets the ring cursor to 0; the sample list stays empty until
 *      SetNumSamples().
 * [RU] idDebugGraph: конструктор. Только сбрасывает курсор кольца в 0; список отсчётов остаётся пустым до
 *      SetNumSamples().
 * ====================
 */
idDebugGraph::idDebugGraph() {
	index = 0;
}

/*
================
idDebugGraph::SetNumSamples
================
*/
/*
 * ====================
 * [EN] SetNumSamples: resizes the sample buffer to num floats, resets the cursor to 0 and zero-fills the
 *      storage. SetNum allocates at least num elements (possibly more due to list granularity); memset over
 *      samples.MemoryUsed() zeroes all allocated bytes, which is safe but wider than num * sizeof(float).
 * [RU] SetNumSamples: меняет размер буфера отсчётов на num float, сбрасывает курсор в 0 и заполняет память
 *      нулями. SetNum выделяет не меньше num элементов (возможно, больше из-за гранулярности списка); memset по
 *      samples.MemoryUsed() обнуляет всю выделенную память — безопасно, но шире, чем num * sizeof(float).
 * @param num [EN] requested number of samples in the ring buffer. [RU] запрошенное число отсчётов в кольцевом
 *      буфере.
 * ====================
 */
void idDebugGraph::SetNumSamples( int num ) {
	index = 0;
	samples.Clear();
	samples.SetNum( num );
	memset( samples.Ptr(), 0, samples.MemoryUsed() );
}

/*
================
idDebugGraph::AddValue
================
*/
/*
 * ====================
 * [EN] AddValue: writes value into samples[index], then increments index and wraps it to 0 when it reaches
 *      samples.Num(). This overwrites the oldest value after a full cycle. No check is made for an empty buffer
 *      (original behavior: caller must call SetNumSamples first, otherwise samples[index] is an invalid access).
 * [RU] AddValue: записывает value в samples[index], затем увеличивает index и заворачивает его в 0 при
 *      достижении samples.Num(). После полного круга перезаписывается самый старый отсчёт. Проверки пустого буфера
 *      нет (так в оригинале: вызывающий обязан сначала вызвать SetNumSamples, иначе samples[index] — некорректный
 *      доступ).
 * @param value [EN] new sample value; stored as-is, scaling happens only in Draw. [RU] новое значение
 *      отсчёта; хранится как есть, масштабирование выполняется только в Draw.
 * ====================
 */
void idDebugGraph::AddValue( float value ) {
	samples[ index ] = value;
	index++;
	if ( index >= samples.Num() ) {
		index = 0;
	}
}

/*
================
idDebugGraph::Draw
================
*/
/*
 * ====================
 * [EN] Draw: draws the history as a DebugLine polyline in the world in front of the local player's eyes. The
 *      segment for i connects the previous sample and sample[(i+index) % N], both scaled and placed at offsets
 *      -axis[1]*(i-1) and -axis[1]*i from the anchor pos. The first vertex uses samples[index] (oldest sample) and
 *      then each computed value2 becomes the next value1. Lines are emitted with depth test disabled and time
 *      argument gameLocal.msec.
 * [RU] Draw: рисует историю как ломаную DebugLine в мире перед глазами локального игрока. Отрезок для i
 *      соединяет предыдущий отсчёт и sample[(i+index) % N], оба масштабированы и смещены на -axis[1]*(i-1) и
 *      -axis[1]*i от опорной точки pos. Первая вершина берёт samples[index] (самый старый отсчёт), затем каждое
 *      вычисленное value2 становится следующим value1. Линии выводятся с отключённым тестом глубины и аргументом
 *      времени gameLocal.msec.
 * @param color [EN] RGBA color passed to every DebugLine segment. [RU] цвет RGBA, передаваемый каждому
 *      отрезку DebugLine.
 * @param scale [EN] height scale applied to each sample value (value * scale = world units along axis[2]).
 *      [RU] масштаб высоты для каждого отсчёта (value * scale = мировые юниты вдоль axis[2]).
 * ====================
 */
void idDebugGraph::Draw( const idVec4 &color, float scale ) const {
	// [EN] i: loop index over graph vertices/samples, from 1 to samples.Num()-1 (0 is the starting vertex held in
	//      value1).
	// [RU] i: индекс цикла по вершинам/отсчётам графика, от 1 до samples.Num()-1 (0 — стартовая вершина в value1).
	int i;
	// [EN] value1: scaled height of the previous vertex (world units); initialised from samples[index] * scale, then
	//      shifted from value2 each iteration.
	// [RU] value1: масштабированная высота предыдущей вершины (мировые юниты); инициализируется samples[index] *
	//      scale, затем на каждой итерации заменяется на value2.
	float value1;
	// [EN] value2: scaled height of the current vertex computed from samples[(i + index) % samples.Num()] * scale.
	// [RU] value2: масштабированная высота текущей вершины из samples[(i + index) % samples.Num()] * scale.
	float value2;
	// [EN] vec1: world-space start point of the current debug segment (pos + height along axis[2] - previous row
	//      offset along axis[1] + forward offset along axis[0]).
	// [RU] vec1: мировая начальная точка текущего отладочного отрезка (pos + высота вдоль axis[2] - смещение
	//      предыдущей строки вдоль axis[1] + вынос вперёд вдоль axis[0]).
	idVec3 vec1;
	// [EN] vec2: world-space end point of the current debug segment, same formula using the current row i and
	//      value2.
	// [RU] vec2: мировая конечная точка текущего отладочного отрезка, та же формула с текущей строкой i и value2.
	idVec3 vec2;

	// [EN] axis: reference to the local player's view orientation matrix (columns/rows used as view basis: [0]
	//      forward, [1] side, [2] up in the player's view convention). Graph orientation follows where the player looks.
	// [RU] axis: ссылка на матрицу ориентации вида локального игрока (базис вида: [0] вперёд, [1] в сторону, [2]
	//      вверх в соглашении вида игрока). Ориентация графика следует за взглядом игрока.
	const idMat3 &axis = gameLocal.GetLocalPlayer()->viewAxis;
	// [EN] pos: anchor point in world space: the player's physics origin shifted along axis[1] by half the graph
	//      length, so the polyline is centred horizontally around the player when drawn along -axis[1].
	// [RU] pos: опорная точка в мировом пространстве: физический origin игрока, сдвинутый вдоль axis[1] на половину
	//      длины графика, чтобы ломаная, рисуемая вдоль -axis[1], была визуально отцентрирована по игроку.
	const idVec3 pos = gameLocal.GetLocalPlayer()->GetPhysics()->GetOrigin() + axis[ 1 ] * samples.Num() * 0.5f;

	value1 = samples[ index ] * scale;
	for( i = 1; i < samples.Num(); i++ ) {
		value2 = samples[ ( i + index ) % samples.Num() ] * scale;

		vec1 = pos + axis[ 2 ] * value1 - axis[ 1 ] * ( i - 1 ) + axis[ 0 ] * samples.Num();
		vec2 = pos + axis[ 2 ] * value2 - axis[ 1 ] * i + axis[ 0 ] * samples.Num();

		gameRenderWorld->DebugLine( color, vec1, vec2, gameLocal.msec, false );
		value1 = value2;
	}
}
