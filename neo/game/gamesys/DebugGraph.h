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
 * ====================
 * [EN] idDebugGraph: fixed-window history plotter for one float value. Lifecycle: the owner creates it as a
 *      normal member/local, calls SetNumSamples(N) once to allocate the window, then AddValue(v) once per update and
 *      Draw() during its debug display. It does not own any engine resources beyond its idList buffer.
 * [RU] idDebugGraph: построитель графика фиксированного окна для одного значения float. Жизненный цикл: владелец
 *      создаёт объект как обычное поле/локальную переменную, один раз вызывает SetNumSamples(N) для выделения окна,
 *      затем AddValue(v) на каждое обновление и Draw() при отладочном выводе. Кроме буфера idList движковых ресурсов
 *      не владеет.
 * ====================
 */
/*
 * ===============================================================================
 * [EN] File overview (DebugGraph.h): declares idDebugGraph, a tiny ring-buffer graph widget. It stores the last
 *      N float samples of any debug value (frame time, camera speed, network timing, etc.) and draws them as a
 *      connected 3D debug-line polyline in front of the local player's view. Terms: ring buffer = fixed-size array
 *      where new samples overwrite the oldest; DebugLine = immediate-mode debug line submitted to the render world
 *      each frame.
 *
 * [RU] Обзор файла (DebugGraph.h): объявляет idDebugGraph — крошечный виджет графика на кольцевом буфере. Он
 *      хранит последние N значений float любого отладочного показателя (время кадра, скорость камеры, сетевое время и
 *      т.п.) и рисует их как связную 3D-ломаную отладочными линиями перед видом локального игрока. Термины: кольцевой
 *      буфер — массив фиксированного размера, где новые значения перезаписывают старые; DebugLine — отладочная линия
 *      немедленного вывода, посылаемая в мир рендера каждый кадр.
 * ===============================================================================
 */
class idDebugGraph {
public:
					/*
					 * ====================
					 * [EN] idDebugGraph: default constructor. Sets the write cursor index to 0; samples is an empty list until
					 *      SetNumSamples is called.
					 * [RU] idDebugGraph: конструктор по умолчанию. Ставит курсор записи index в 0; список samples пуст, пока не
					 *      вызван SetNumSamples.
					 * ====================
					 */
					idDebugGraph();
	/*
	 * ====================
	 * [EN] SetNumSamples: (re)allocates the ring buffer for num samples, zero-fills it and rewinds the cursor.
	 *      Discards all previous history. Must be called before AddValue/Draw with a positive count.
	 * [RU] SetNumSamples: (пере)выделяет кольцевой буфер на num отсчётов, заполняет его нулями и сбрасывает курсор.
	 *      Вся предыдущая история теряется. Должен вызываться до AddValue/Draw с положительным числом.
	 * @param num [EN] number of float samples kept in the history window (count, not bytes). [RU] число отсчётов
	 *      float, хранимых в окне истории (количество, не байты).
	 * ====================
	 */
	void			SetNumSamples( int num );
	/*
	 * ====================
	 * [EN] AddValue: stores one new sample at the write cursor and advances the cursor, wrapping back to 0 after the
	 *      last slot. Once the buffer is full this overwrites the oldest sample. Original code performs no bounds check:
	 *      samples must have been sized first.
	 * [RU] AddValue: записывает один новый отсчёт в позицию курсора и сдвигает курсор, заворачивая его в 0 после
	 *      последнего слота. Когда буфер заполнен, перезаписывается самый старый отсчёт. В оригинальном коде нет проверки
	 *      границ: буфер должен быть заранее выделен.
	 * @param value [EN] new sample value in whatever units the graph displays (for example milliseconds or world
	 *      units); not scaled here. [RU] новое значение отсчёта в тех единицах, в которых строится
	 *      график (например, миллисекунды или мировые юниты); здесь не масштабируется.
	 * ====================
	 */
	void			AddValue( float value );
	/*
	 * ====================
	 * [EN] Draw: submits debug line segments connecting the stored samples, oldest to newest, as a polyline floating
	 *      in front of the local player's view. The graph lies in the plane spanned by the player's view axes: each step
	 *      moves along -axis[1] and the sample height is along axis[2], pushed forward by axis[0] * samples.Num(). It
	 *      does not modify the graph.
	 * [RU] Draw: отправляет отладочные отрезки, соединяющие сохранённые отсчёты от старых к новым, в виде ломаной,
	 *      парящей перед видом локального игрока. График лежит в плоскости осей вида игрока: каждый шаг идёт вдоль
	 *      -axis[1], высота отсчёта — вдоль axis[2], а вся ломаная вынесена вперёд на axis[0] * samples.Num(). Сам объект
	 *      графика не изменяется.
	 * @param color [EN] line color (RGBA idVec4, typically alpha 1). [RU] цвет линий (RGBA idVec4, обычно alpha
	 *      1).
	 * @param scale [EN] multiplier converting one sample unit into world units of height along axis[2]. [RU]
	 *      множитель, переводящий единицу отсчёта в мировые юниты высоты вдоль axis[2].
	 * ====================
	 */
	void			Draw( const idVec4 &color, float scale ) const;

private:
	// [EN] samples: ring buffer of stored float values; samples.Num() is the horizontal length of the graph in world
	//      units before scaling; index selects the next write slot and, once full, the oldest sample.
	// [RU] samples: кольцевой буфер сохранённых значений float; samples.Num() задаёт горизонтальную длину графика в
	//      мировых юнитах без масштаба; index указывает следующий слот записи, а после заполнения — самый старый отсчёт.
	idList<float>	samples;
	// [EN] index: next write position in samples (0 .. samples.Num()-1); starts at 0, increments in AddValue and
	//      wraps to 0. Draw interprets it as the oldest sample position.
	// [RU] index: позиция следующей записи в samples (0 .. samples.Num()-1); начинается с 0, увеличивается в
	//      AddValue и заворачивается в 0. Draw трактует её как позицию самого старого отсчёта.
	int				index;
};
