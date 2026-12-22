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

#include "../idlib/precompiled.h"
#pragma hdrstop

// included for image uploading for player stat graph
#include "../renderer/Image.h"

#include "DeviceContext.h"
#include "Window.h"
#include "UserInterfaceLocal.h"
#include "MarkerWindow.h"

class idImage;

/*
====================
idMarkerWindow::CommonInit

[EN] Resets marker-window state: no stats, no cursor/marker time, no
     materials or graph buffer yet.
[RU] Сбрасывает состояние окна меток: статистики нет, времени курсора/метки
     нет, материалы и буфер графика ещё не созданы.
====================
*/
void idMarkerWindow::CommonInit() {
	numStats = 0;			// [EN] no loaded stat samples / [RU] загруженных отсчётов нет
	currentTime = -1;		// [EN] mouse is not over timeline / [RU] курсор не над таймлайном
	currentMarker = -1;		// [EN] no selected marker / [RU] выбранной метки нет
	stopTime = -1;			// [EN] no stop marker / [RU] метки остановки нет
	imageBuff = NULL;		// [EN] graph buffer allocated in Activate() / [RU] буфер графика выделяется в Activate()
	markerMat = NULL;		// [EN] marker icon material (from GUI) / [RU] материал значка метки (из GUI)
	markerStop = NULL;		// [EN] selected marker material / [RU] материал выбранной метки
}

/*
 * [EN] Constructor with explicit device context; stores pointers, resets state.
 * [RU] Конструктор с явным контекстом вывода; сохраняет указатели, сбрасывает состояние.
 * @param d [EN] device context / [RU] контекст вывода
 * @param g [EN] owning GUI / [RU] владеющий GUI
 */
idMarkerWindow::idMarkerWindow(idDeviceContext *d, idUserInterfaceLocal *g) : idWindow(d, g) {
	dc = d;		// [EN] context used for drawing / [RU] контекст для отрисовки
	gui = g;	// [EN] owning GUI / [RU] владеющий GUI
	CommonInit();
}

/*
 * [EN] Constructor without explicit context.
 * [RU] Конструктор без явного контекста.
 * @param g [EN] owning GUI / [RU] владеющий GUI
 */
idMarkerWindow::idMarkerWindow(idUserInterfaceLocal *g) : idWindow(g) {
	gui = g;	// [EN] owning GUI / [RU] владеющий GUI
	CommonInit();
}

/* [EN] Destructor: runtime buffer is freed at the end of Activate(). / [RU] Деструктор: временный буфер освобождается в конце Activate(). */
idMarkerWindow::~idMarkerWindow() {
}

/*
====================
idMarkerWindow::ParseInternalVar

[EN] Parses marker-specific GUI variables: "markerMat" and "markerStop"
     are material names (sorted as GUI), "markerColor" is an RGBA vector.
[RU] Разбирает собственные переменные GUI: "markerMat" и "markerStop" —
     имена материалов (сортировка GUI), "markerColor" — вектор RGBA.
@param _name [EN] property name / [RU] имя свойства
@param src   [EN] parser at the value / [RU] парсер на значении
@return      [EN] true if handled, else base idWindow parser result / [RU] true если обработано, иначе результат базового idWindow
====================
*/
bool idMarkerWindow::ParseInternalVar(const char *_name, idParser *src) {
	if (idStr::Icmp(_name, "markerMat") == 0) {
		idStr str;	// [EN] temporary material name / [RU] временное имя материала
		ParseString(src, str);
		markerMat = declManager->FindMaterial(str);	// [EN] resolve material by name / [RU] находим материал по имени
		markerMat->SetSort( SS_GUI );	// [EN] draw in GUI pass / [RU] рисуем в проходе GUI
		return true;
	}
	if (idStr::Icmp(_name, "markerStop") == 0) {
		idStr str;	// [EN] temporary material name / [RU] временное имя материала
		ParseString(src, str);
		markerStop = declManager->FindMaterial(str);	// [EN] material for selected marker / [RU] материал выбранной метки
		markerStop->SetSort( SS_GUI );
		return true;
	}
	if (idStr::Icmp(_name, "markerColor") == 0) {
		ParseVec4(src, markerColor);	// [EN] RGBA icon tint / [RU] оттенок RGBA значка
		return true;
	}
	return idWindow::ParseInternalVar(_name, src);
}

/*
 * [EN] Base variable lookup; the marker window adds no variables of its own.
 * [RU] Базовый поиск переменных; своих переменных окно меток не добавляет.
 * @param _name    [EN] variable name / [RU] имя переменной
 * @param fixup    [EN] search other windows / [RU] искать в других окнах
 * @return         [EN] found variable or NULL / [RU] найденная переменная или NULL
 */
idWinVar *idMarkerWindow::GetWinVarByName(const char *_name, bool fixup) {
	return idWindow::GetWinVarByName(_name, fixup);
}

/*
====================
idMarkerWindow::HandleEvent

[EN] Input while the stats/demo screen is open:
     - LMB: find a marker under the cursor; if found select it, otherwise use
       currentTime; set GUI vars and markerText label; if the chosen time is
       past the current playback position return "cmdDemoGotoMarker";
     - RMB: clear marker and seek to none ("cmdDemoGotoMarker" with -1);
     - SPACE: toggle frame pause ("cmdDemoPauseFrame").
[RU] Ввод на экране статистики/демки:
     - ЛКМ: ищем метку под курсором; если есть — выбираем, иначе берём
       currentTime; выставляем GUI-переменные и подпись markerText; если
       выбранное время дальше текущей позиции — возвращаем "cmdDemoGotoMarker";
     - ПКМ: снимаем метку и переходим в «без метки» ("cmdDemoGotoMarker" с -1);
     - ПРОБЕЛ: пауза/продолжить ("cmdDemoPauseFrame").
@param event         [EN] system input event / [RU] системное событие ввода
@param updateVisuals [EN] redraw flag / [RU] флаг перерисовки
@return              [EN] command for the game/session or "" / [RU] команда игре/сессии или ""
====================
*/
const char *idMarkerWindow::HandleEvent(const sysEvent_t *event, bool *updateVisuals) {

	// [EN] React only to key-down/key-press events. / [RU] Реагируем только на нажатие клавиши/кнопки.
	if (!(event->evType == SE_KEY && event->evValue2)) {
		return "";
	}

	int key = event->evValue;	// [EN] key code / [RU] код клавиши
	if (event->evValue2 && key == K_MOUSE1) {
		// [EN] Clear the old "Marker set at ..." label first. / [RU] Сначала очищаем старую подпись «Marker set at ...».
		gui->GetDesktop()->SetChildWinVarVal("markerText", "text", "");
		idRectangle r;
		int c = markerTimes.Num();	// [EN] number of markers / [RU] число меток
		int i;
		for (i = 0; i < c; i++) {
			markerData_t &md = markerTimes[i];	// [EN] current marker entry / [RU] текущая запись метки
			if (md.rect.Contains(gui->CursorX(), gui->CursorY())) {
				// [EN] Cursor is over marker i: select it. / [RU] Курсор над меткой i: выбираем её.
				currentMarker = i;
				gui->SetStateInt( "currentMarker", md.time );	// [EN] publish time to GUI state / [RU] публикуем время в состояние GUI
				stopTime = md.time;
				gui->GetDesktop()->SetChildWinVarVal("markerText", "text", va("Marker set at %.2i:%.2i", md.time / 60 / 60, (md.time / 60) % 60));
				gui->GetDesktop()->SetChildWinVarVal("markerText", "visible", "1");
				gui->GetDesktop()->SetChildWinVarVal("markerBackground", "matcolor", "1 1 1 1");
				gui->GetDesktop()->SetChildWinVarVal("markerBackground", "text", "");
				gui->GetDesktop()->SetChildWinVarVal("markerBackground", "background", md.mat->GetName());
				break;
			}
		}
		if ( i == c ) {
			// [EN] No marker hit: create a temporary marker at mouse time. / [RU] В метку не попали: создаём временную метку на времени курсора.
			currentMarker = -1;
			gui->SetStateInt( "currentMarker", currentTime );
			stopTime = currentTime;
			gui->GetDesktop()->SetChildWinVarVal("markerText", "text", va("Marker set at %.2i:%.2i", currentTime / 60 / 60, (currentTime / 60) % 60));
			gui->GetDesktop()->SetChildWinVarVal("markerText", "visible", "1");
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "matcolor", "0 0 0 0");
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "text", "No Preview");
		}
		float pct = gui->State().GetFloat( "loadPct" );	// [EN] playback progress 0..1 / [RU] прогресс воспроизведения 0..1
		int len = gui->State().GetInt( "loadLength" );	// [EN] total demo length in ms / [RU] полная длина демки в мс
		if (stopTime > len * pct) {
			// [EN] Marker lies ahead of current frame: ask demo player to seek. / [RU] Метка впереди текущего кадра: просим плеер перейти к ней.
			return "cmdDemoGotoMarker";
		}
	} else if (key == K_MOUSE2) {
		// [EN] RMB removes the active marker. / [RU] ПКМ снимает активную метку.
		stopTime = -1;
		gui->GetDesktop()->SetChildWinVarVal("markerText", "text", "");
		gui->SetStateInt( "currentMarker", -1 );
		return "cmdDemoGotoMarker";
	} else if (key == K_SPACE) {
		// [EN] Space toggles frame-by-frame pause. / [RU] Пробел переключает покадровую паузу.
		return "cmdDemoPauseFrame";
	}

	return "";
}

/*
 * [EN] Post-parse hook: only base processing is required.
 * [RU] Хук после разбора: достаточно базовой обработки.
 */
void idMarkerWindow::PostParse() {
	idWindow::PostParse();
}

// [EN] Normalisation constants for the four graphed stats. / [RU] Константы нормализации для четырёх графиков.
static const int HEALTH_MAX = 100;	// [EN] health 0..100 / [RU] здоровье 0..100
static const int COMBAT_MAX = 100;	// [EN] combat intensity 0..100 / [RU] интенсивность боя 0..100
static const int RATE_MAX = 125;	// [EN] heart rate max / [RU] максимум пульса
static const int STAMINA_MAX = 12;	// [EN] stamina max / [RU] максимум выносливости

/*
====================
idMarkerWindow::Draw

[EN] Draws:
     1) marker icons positioned along the timeline (when graph exists);
     2) a time tooltip following the mouse inside the timeline;
     3) a larger selected-marker icon at stopTime.
     Lazy marker rectangles are computed on first draw.
[RU] Рисует:
     1) значки меток вдоль таймлайна (если график построен);
     2) подсказку со временем под курсором внутри таймлайна;
     3) увеличенный значок выбранной метки в позиции stopTime.
     Прямоугольники меток вычисляются лениво при первой отрисовке.
@param time [EN] current GUI time in ms / [RU] текущее время GUI в мс
@param x    [EN] horizontal hint / [RU] подсказка по X
@param y    [EN] vertical hint / [RU] подсказка по Y
====================
*/
void idMarkerWindow::Draw(int time, float x, float y) {
	float pct;						// [EN] normalized position/time 0..1 / [RU] нормализованная позиция/время 0..1
	idRectangle r = clientRect;		// [EN] work rectangle, changed for tooltip/marker / [RU] рабочий прямоугольник, меняется для подсказки/метки
	int len = gui->State().GetInt( "loadLength" );	// [EN] total timeline length in ms / [RU] полная длина таймлайна в мс
	if (len == 0) {
		len = 1;	// [EN] avoid division by zero / [RU] защита от деления на ноль
	}
	if (numStats > 1) {
		int c = markerTimes.Num();	// [EN] number of markers / [RU] число меток
		if (c > 0) {
			for (int i = 0; i < c; i++) {
				markerData_t &md = markerTimes[i];	// [EN] marker being positioned / [RU] текущая метка
				if (md.rect.w == 0) {
					// [EN] First draw: compute clickable 16x16 icon rectangle at marker time. / [RU] Первая отрисовка: вычисляем кликабельный прямоугольник 16x16 на времени метки.
					md.rect.x = (r.x + r.w * ((float)md.time / len)) - 8;
					md.rect.y = r.y + r.h - 20;
					md.rect.w = 16;
					md.rect.h = 16;
				}
				dc->DrawMaterial(md.rect.x, md.rect.y, md.rect.w, md.rect.h, markerMat, markerColor);
			}
		}
	}

	r.y += 10;	// [EN] tooltip area is slightly below the top edge / [RU] область подсказки чуть ниже верхнего края
	if (r.w > 0 && r.Contains(gui->CursorX(), gui->CursorY())) {
		pct = (gui->CursorX() - r.x) / r.w;	// [EN] cursor position along timeline / [RU] положение курсора вдоль таймлайна
		currentTime = len * pct;			// [EN] corresponding time in ms / [RU] соответствующее время в мс
		// [EN] Keep the 40x20 tooltip inside the right edge / [RU] Удерживаем подсказку 40x20 у правого края
		r.x = (gui->CursorX() > r.x + r.w - 40) ? gui->CursorX() - 40 : gui->CursorX();
		r.y = gui->CursorY() - 15;
		r.w = 40;
		r.h = 20;
		dc->DrawText(va("%.2i:%.2i", currentTime / 60 / 60, (currentTime / 60) % 60), 0.25, 0, idDeviceContext::colorWhite, r, false);
	}

	if (stopTime >= 0 && markerStop) {
		// [EN] Draw the large selected-marker icon centered vertically. / [RU] Рисуем большой значок выбранной метки по центру по вертикали.
		r = clientRect;
		r.y += (r.h - 32) / 2;
		pct = (float)stopTime / len;	// [EN] selected marker position / [RU] позиция выбранной метки
		r.x += (r.w * pct) - 16;
		idVec4 color(1, 1, 1, 0.65f);	// [EN] semi-transparent white tint / [RU] полупрозрачный белый оттенок
		dc->DrawMaterial(r.x, r.y, 32, 32, markerStop, color);
	}

}



/*
====================
idMarkerWindow::RouteMouseCoords

[EN] Called as the mouse moves. Lets the base window route coordinates, then
     shows the preview of the marker under the cursor; if none is hovered,
     restores the preview of the selected marker (or "No Preview").
[RU] Вызывается при движении мыши. Сначала базовое окно обрабатывает
     координаты, затем показываем превью метки под курсором; если ни одна не
     наведена — возвращаем превью выбранной метки (или "No Preview").
@param xd [EN] mouse delta X / [RU] смещение мыши по X
@param yd [EN] mouse delta Y / [RU] смещение мыши по Y
@return   [EN] command string returned by idWindow / [RU] строка команды от idWindow
====================
*/
const char *idMarkerWindow::RouteMouseCoords(float xd, float yd) {
	const char * ret = idWindow::RouteMouseCoords(xd, yd);	// [EN] let base window update hover state / [RU] базовое окно обновляет наведение
	idRectangle r;
	int i, c = markerTimes.Num();	// [EN] marker count / [RU] число меток
	int len = gui->State().GetInt( "loadLength" );	// [EN] timeline length in ms / [RU] длина таймлайна в мс
	if (len == 0) {
		len = 1;	// [EN] avoid division by zero / [RU] защита от деления на ноль
	}
	for (i = 0; i < c; i++) {
		markerData_t &md = markerTimes[i];	// [EN] current marker / [RU] текущая метка
		// [EN] Note: original code checks swapped coordinates (Y as X). Kept as-is. / [RU] Примечание: оригинал проверяет перепутанные координаты (Y как X). Оставлено как есть.
		if (md.rect.Contains(gui->CursorY(), gui->CursorX())) {
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "background", md.mat->GetName());
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "matcolor", "1 1 1 1");
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "text", "");
			break;
		}
	}

	if (i >= c) {
		if (currentMarker == -1) {
			// [EN] Nothing selected and nothing hovered. / [RU] Ничего не выбрано и не наведено.
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "matcolor", "0 0 0 0");
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "text", "No Preview");
		} else {
			// [EN] Restore preview of the selected marker. / [RU] Возвращаем превью выбранной метки.
			markerData_t &md = markerTimes[currentMarker];
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "background", md.mat->GetName());
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "matcolor", "1 1 1 1");
			gui->GetDesktop()->SetChildWinVarVal("markerBackground", "text", "");
		}
	}
	return ret;
}

/*
====================
idMarkerWindow::Point

[EN] Writes one pixel into the 512x64 software graph buffer. Y is flipped:
     y=0 is the bottom row, y=63 is the top row. Out-of-range writes are
     reported with a warning instead of corrupting memory.
[RU] Записывает один пиксель в программный буфер графика 512x64. Y
     перевёрнут: y=0 — нижняя строка, y=63 — верхняя. Выход за границы
     сопровождается предупреждением, а не порчей памяти.
@param x     [EN] pixel column 0..511 / [RU] столбец пикселя 0..511
@param y     [EN] pixel row 0..63 (0 = bottom) / [RU] строка пикселя 0..63 (0 = низ)
@param out   [EN] RGBA dword buffer of 512*64 elements / [RU] буфер dword RGBA из 512*64 элементов
@param color [EN] pixel value / [RU] значение цвета пикселя
====================
*/
void idMarkerWindow::Point(int x, int y, dword *out, dword color) {
	int index = (63-y) * 512 + x;	// [EN] buffer index with bottom-up Y flipped to top-down / [RU] индекс буфера с переворотом Y снизу вверх вниз
	if (index >= 0 && index < 512 * 64) {
		out[index] = color;
	} else {
		common->Warning("Out of bounds on point %i : %i", x, y);	// [EN] invalid coordinate / [RU] недопустимая координата
	}
}

/*
====================
idMarkerWindow::Line

[EN] Integer line drawing (Bresenham variant) from (x1,y1) to (x2,y2) into
     the software graph buffer via Point().
[RU] Целочисленная отрисовка линии (вариант Брезенхема) из (x1,y1) в (x2,y2)
     в программный буфер графика через Point().
@param x1,y1 [EN] line start (pixels) / [RU] начало линии (пиксели)
@param x2,y2 [EN] line end (pixels) / [RU] конец линии (пиксели)
@param out   [EN] RGBA destination buffer / [RU] буфер назначения RGBA
@param color [EN] line color / [RU] цвет линии
====================
*/
void idMarkerWindow::Line(int x1, int y1, int x2, int y2, dword* out, dword color) {
	int deltax = abs(x2 - x1);	// [EN] horizontal span / [RU] горизонтальный размах
	int deltay = abs(y2 - y1);	// [EN] vertical span / [RU] вертикальный размах
	int incx = (x1 > x2) ? -1 : 1;	// [EN] X step direction / [RU] направление шага по X
	int incy = (y1 > y2) ? -1 : 1;	// [EN] Y step direction / [RU] направление шага по Y
	int right, up, dir;	// [EN] Bresenham error terms / [RU] ошибки алгоритма Брезенхема
	if (deltax > deltay) {
		// [EN] Shallow line: step X every iteration, Y conditionally. / [RU] Пологий случай: X шагает всегда, Y — по условию.
		right = deltay * 2;
		up = right - deltax * 2;
		dir = right - deltax;
		while (deltax-- >= 0) {
			Point(x1, y1, out, color);
			x1 += incx;
			y1 += (dir > 0) ? incy : 0;
			dir += (dir > 0) ? up : right;
		}
	} else {
		// [EN] Steep line: step Y every iteration, X conditionally. / [RU] Крутой случай: Y шагает всегда, X — по условию.
		right = deltax * 2;
		up = right - deltay * 2;
		dir = right - deltay;
		while ( deltay-- >= 0) {
			Point(x1, y1, out, color);
			x1 += (dir > 0) ? incx : 0;
			y1 += incy;
			dir += (dir > 0) ? up : right;
		}
	}
}

/*
====================
idMarkerWindow::Activate

[EN] Called when the screen opens/closes. On activation it:
     1) clears marker text and allocates the 512x64 RGBA graph buffer;
     2) clears marker list and selections;
     3) reads statData file: sample count + samples, clamping negatives to 0;
     4) if stats exist and the window has a background, finds marker preview
        images next to statData (".tga", file name is the time in ms), builds
        the four stat graphs in imageBuff and uploads it as a scratch texture
        of the background's first shader stage.
[RU] Вызывается при открытии/закрытии экрана. При активации:
     1) очищает подпись метки и выделяет буфер графика 512x64 RGBA;
     2) очищает список меток и выбор;
     3) читает файл statData: число отсчётов + отсчёты, отрицательные
        значения зажимаются в 0;
     4) если статистика есть и у окна есть фон, ищет картинки меток рядом
        со statData (".tga", имя файла — время в мс), строит четыре графика
        статистики в imageBuff и загружает его как временную текстуру
        первого этапа фона.
@param activate [EN] true when the screen becomes active / [RU] true при активации экрана
@param act      [EN] activation command string / [RU] строка команды активации
====================
*/
void idMarkerWindow::Activate(bool activate, idStr &act) {
	idWindow::Activate(activate, act);
	if (activate) {
		int i;	// [EN] loop counter for stats and markers / [RU] счётчик циклов по статистике и меткам
		gui->GetDesktop()->SetChildWinVarVal("markerText", "text", "");
		imageBuff = (dword*)Mem_Alloc(512*64*4);	// [EN] 512x64 RGBA32 temporary graph / [RU] временный график 512x64 RGBA32
		markerTimes.Clear();	// [EN] rebuild markers on activation / [RU] заново собираем метки при активации
		currentMarker = -1;
		currentTime = -1;
		stopTime = -1;
		statData = gui->State().GetString( "statData" );	// [EN] file with recorded stats / [RU] файл с записанной статистикой
		numStats = 0;	// [EN] sample count / [RU] число отсчётов
		if (statData.Length()) {
			idFile *file = fileSystem->OpenFileRead(statData);	// [EN] read stat samples file / [RU] читаем файл отсчётов
			if (file) {
				file->Read(&numStats, sizeof(numStats));	// [EN] first int = sample count / [RU] первый int = число отсчётов
				file->Read(loggedStats, numStats * sizeof(loggedStats[0]));	// [EN] raw sample array / [RU] массив отсчётов
				for (i = 0; i < numStats; i++) {
					// [EN] Negative values mean "unknown" — clamp to zero for graph. / [RU] Отрицательные значения означают «неизвестно» — зажимаем в 0 для графика.
					if (loggedStats[i].health < 0) {
						loggedStats[i].health = 0;
					}
					if (loggedStats[i].stamina < 0) {
						loggedStats[i].stamina = 0;
					}
					if (loggedStats[i].heartRate < 0) {
						loggedStats[i].heartRate = 0;
					}
					if (loggedStats[i].combat < 0) {
						loggedStats[i].combat = 0;
					}
				}
				fileSystem->CloseFile(file);
			}
		}

		if (numStats > 1 && background) {
			// [EN] Marker previews are .tga files in the stat file's folder; base name = ms. / [RU] Превью меток — .tga в папке statData; имя без расширения = мс.
			idStr markerPath = statData;
			markerPath.StripFilename();
			idFileList *markers;	// [EN] list of .tga files in that folder / [RU] список .tga-файлов в этой папке
			markers = fileSystem->ListFiles( markerPath, ".tga", false, true );
			idStr name;	// [EN] current file name / [RU] текущее имя файла
			for ( i = 0; i < markers->GetNumFiles(); i++ ) {
				name = markers->GetFile( i );
				markerData_t md;	// [EN] descriptor of next marker / [RU] описание очередной метки
				md.mat = declManager->FindMaterial( name );	// [EN] preview material / [RU] материал превью
				md.mat->SetSort( SS_GUI );
				name.StripPath();
				name.StripFileExtension();
				md.time = atoi(name);	// [EN] file name encodes time in ms / [RU] имя файла кодирует время в мс
				markerTimes.Append(md);
			}
			fileSystem->FreeFileList( markers );
			memset(imageBuff, 0, 512*64*4);	// [EN] clear graph to transparent black / [RU] очищаем график в прозрачный чёрный
			float step = 511.0f / (numStats - 1);	// [EN] pixels between samples / [RU] пикселей между отсчётами
			float startX = 0;	// [EN] unused legacy variable / [RU] неиспользуемая устаревшая переменная
			float x1, y1, x2, y2;	// [EN] segment endpoints in graph pixels / [RU] концы отрезка в пикселях графика
			x1 = 0 - step;	// [EN] start one step left so first iteration lands at x=0 / [RU] старт на шаг левее, чтобы первая итерация попала в x=0
			for (i = 0; i < numStats-1; i++) {
				x1 += step;
				x2 = x1 + step;
				// [EN] Blue = health, green = heart rate, red = stamina, yellow = combat. / [RU] Синий = здоровье, зелёный = пульс, красный = выносливость, жёлтый = бой.
				y1 = 63 * ((float)loggedStats[i].health / HEALTH_MAX);
				y2 = 63 * ((float)loggedStats[i+1].health / HEALTH_MAX);
				Line(x1, y1, x2, y2, imageBuff, 0xff0000ff);	// [EN] ABGR: blue / [RU] ABGR: синий
				y1 = 63 * ((float)loggedStats[i].heartRate / RATE_MAX);
				y2 = 63 * ((float)loggedStats[i+1].heartRate / RATE_MAX);
				Line(x1, y1, x2, y2, imageBuff, 0xff00ff00);	// [EN] ABGR: green / [RU] ABGR: зелёный
				// [EN] Stamina scaled to 62 px so it does not overlap health at 100%. / [RU] Выносливость в 62 px, чтобы не совпадать с здоровьем на 100%.
				y1 = 62 * ((float)loggedStats[i].stamina / STAMINA_MAX);
				y2 = 62 * ((float)loggedStats[i+1].stamina / STAMINA_MAX);
				Line(x1, y1, x2, y2, imageBuff, 0xffff0000);	// [EN] ABGR: red / [RU] ABGR: красный
				y1 = 63 * ((float)loggedStats[i].combat / COMBAT_MAX);
				y2 = 63 * ((float)loggedStats[i+1].combat / COMBAT_MAX);
				Line(x1, y1, x2, y2, imageBuff, 0xff00ffff);	// [EN] ABGR: yellow/cyan mix / [RU] ABGR: жёлто-бирюзовый
			}
			const shaderStage_t *stage = background->GetStage(0);	// [EN] first background stage / [RU] первый этап фона
			if (stage) {
				// [EN] Upload graph into the background image's scratch texture. / [RU] Загружаем график во временную текстуру картинки фона.
				stage->texture.image->UploadScratch((byte*)imageBuff, 512, 64);			
			}
			Mem_Free(imageBuff);	// [EN] buffer no longer needed / [RU] буфер больше не нужен
		}
	}
}

/* [EN] Mouse exit callback: base behavior only. / [RU] Курсор ушёл: только базовое поведение. */
void idMarkerWindow::MouseExit() {
	idWindow::MouseExit();
}

/* [EN] Mouse enter callback: base behavior only. / [RU] Курсор вошёл: только базовое поведение. */
void idMarkerWindow::MouseEnter() {
	idWindow::MouseEnter();
}
