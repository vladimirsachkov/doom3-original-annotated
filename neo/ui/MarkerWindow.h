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
#ifndef __MARKERWINDOW_H
#define __MARKERWINDOW_H

class idUserInterfaceLocal;

/*
 * [EN] One saved demo/stat marker: game time, preview material and clickable
 *      rectangle (filled in lazily during Draw()).
 * [RU] Одна сохранённая метка демки/статистики: игровое время, материал
 *      превью и кликабельный прямоугольник (заполняется лениво в Draw()).
 */
typedef struct {
	int time;				// [EN] marker time in ms / [RU] время метки в миллисекундах
	const idMaterial *mat;	// [EN] preview image material for tooltips / [RU] материал картинки-превью для подсказок
	idRectangle rect;		// [EN] clickable rectangle, w=0 until laid out / [RU] кликабельный прямоугольник, w=0 до раскладки
} markerData_t;

/*
 * [EN] Marker/timeline window used by the demo/statistics playback screen:
 *      draws a graph of logged player stats and allows setting/removing
 *      markers, jumping to them and pausing.
 * [RU] Окно меток/таймлайна для экрана статистики/демок: рисует график
 *      записанных параметров игрока и позволяет ставить/снимать метки,
 *      переходить к ним и ставить паузу.
 */
class idMarkerWindow : public idWindow {
public:
	/*
	 * [EN] Constructor without explicit context.
	 * [RU] Конструктор без явного контекста вывода.
	 * @param gui [EN] owning GUI / [RU] владеющий GUI
	 */
	idMarkerWindow(idUserInterfaceLocal *gui);
	/*
	 * [EN] Constructor with explicit device context.
	 * [RU] Конструктор с явным контекстом вывода.
	 * @param d   [EN] device context / [RU] контекст вывода
	 * @param gui [EN] owning GUI / [RU] владеющий GUI
	 */
	idMarkerWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
	virtual ~idMarkerWindow();
	/* [EN] Memory usage (delegates to idWindow). / [RU] Использование памяти (делегирует idWindow). */
	virtual size_t Allocated(){return idWindow::Allocated();};
	/*
	 * [EN] Base variable lookup (currently no extra variables).
	 * [RU] Поиск переменной (своих дополнительных переменных сейчас нет).
	 * @param _name    [EN] variable name / [RU] имя переменной
	 * @param winLookup [EN] search in other windows / [RU] искать в других окнах
	 * @return         [EN] variable or NULL / [RU] переменная или NULL
	 */
	virtual idWinVar *GetWinVarByName(const char *_name, bool winLookup = false);

	/*
	 * [EN] LMB selects a marker (or current cursor time), RMB clears it and
	 *      emits cmdDemoGotoMarker, SPACE toggles pause (cmdDemoPauseFrame).
	 * [RU] ЛКМ выбирает метку (или текущее время под курсором), ПКМ снимает
	 *      метку и шлёт cmdDemoGotoMarker, ПРОБЕЛ ставит/снимает паузу.
	 * @param event         [EN] system event / [RU] системное событие
	 * @param updateVisuals [EN] redraw flag / [RU] флаг перерисовки
	 * @return              [EN] command string or "" / [RU] строка команды или ""
	 */
	virtual const char *HandleEvent(const sysEvent_t *event, bool *updateVisuals);
	/* [EN] Post-parse hook (base only). / [RU] Хук после разбора (только базовый). */
	virtual void PostParse();
	/*
	 * [EN] Draws graph markers, hover time tooltip and the selected marker line.
	 * [RU] Рисует метки на графике, время под курсором и линию выбранной метки.
	 * @param time [EN] current GUI time in ms / [RU] текущее время GUI в мс
	 * @param x    [EN] horizontal hint / [RU] подсказка по X
	 * @param y    [EN] vertical hint / [RU] подсказка по Y
	 */
	virtual void Draw(int time, float x, float y);
	/*
	 * [EN] Updates preview tooltips while the cursor moves over the timeline.
	 * [RU] Обновляет превью-подсказки при движении курсора по таймлайну.
	 * @param xd [EN] mouse delta X / [RU] смещение мыши по X
	 * @param yd [EN] mouse delta Y / [RU] смещение мыши по Y
	 * @return   [EN] command from base implementation / [RU] команда из базовой реализации
	 */
	virtual const char *RouteMouseCoords(float xd, float yd);
	/*
	 * [EN] On activation loads stat data and demo marker images, builds graph.
	 * [RU] При активации загружает статистику и картинки меток демки, строит график.
	 * @param activate [EN] true when activating / [RU] true при активации
	 * @param act      [EN] activation string / [RU] строка активации
	 */
	virtual void		Activate(bool activate, idStr &act);
	/* [EN] Mouse leave callback (base only). / [RU] Курсор ушёл (только базовый вызов). */
	virtual void MouseExit();
	/* [EN] Mouse enter callback (base only). / [RU] Курсор вошёл (только базовый вызов). */
	virtual void MouseEnter();

	
private:
	/*
	 * [EN] Parses marker-specific variables: markerMat, markerStop, markerColor.
	 * [RU] Разбирает собственные переменные: markerMat, markerStop, markerColor.
	 * @param name [EN] variable name / [RU] имя переменной
	 * @param src  [EN] parser / [RU] парсер
	 * @return     [EN] true if consumed / [RU] true если обработано
	 */
	virtual bool ParseInternalVar(const char *name, idParser *src);
	/* [EN] Resets all fields to defaults. / [RU] Сбрасывает все поля в значения по умолчанию. */
	void CommonInit();
	/*
	 * [EN] Bresenham-style line into the software graph buffer.
	 * [RU] Линия (алгоритм Брезенхема) в программном буфере графика.
	 * @param x1,y1 [EN] start point / [RU] начальная точка
	 * @param x2,y2 [EN] end point / [RU] конечная точка
	 * @param out   [EN] RGBA buffer / [RU] буфер RGBA
	 * @param color [EN] line color / [RU] цвет линии
	 */
	void Line(int x1, int y1, int x2, int y2, dword* out, dword color);
	/*
	 * [EN] Draws a pixel into the 512x64 software graph buffer (clipped).
	 * [RU] Рисует пиксель в программный буфер графика 512x64 (с проверкой границ).
	 * @param x     [EN] pixel X (0..511) / [RU] пиксель X (0..511)
	 * @param y     [EN] pixel Y from bottom (0..63) / [RU] пиксель Y снизу (0..63)
	 * @param out   [EN] RGBA dword buffer / [RU] буфер dword RGBA
	 * @param color [EN] pixel color / [RU] цвет пикселя
	 */
	void Point(int x, int y, dword *out, dword color);
	logStats_t loggedStats[MAX_LOGGED_STATS];	// [EN] loaded stat samples (health, stamina, rate, combat) / [RU] загруженные отсчёты (здоровье, выносливость, пульс, бой)
	idList<markerData_t> markerTimes;	// [EN] markers from screenshots named by time / [RU] метки из скриншотов с временем в имени
	idStr statData;			// [EN] file name from GUI var "statData" / [RU] имя файла из GUI-переменной "statData"
	int numStats;			// [EN] number of loaded samples / [RU] число загруженных отсчётов
	dword *imageBuff;		// [EN] temporary 512x64 RGBA graph buffer / [RU] временный буфер графика 512x64 RGBA
	const idMaterial *markerMat;	// [EN] marker icon material / [RU] материал значка метки
	const idMaterial *markerStop;	// [EN] selected marker material / [RU] материал выбранной метки
	idVec4 markerColor;		// [EN] marker icon color / [RU] цвет значка метки
	int currentMarker;		// [EN] selected marker index or -1 / [RU] индекс выбранной метки или -1
	int currentTime;		// [EN] time under mouse cursor (ms) / [RU] время под курсором мыши (мс)
	int stopTime;			// [EN] time of marker to stop at, -1 none / [RU] время метки остановки, -1 нет
};

#endif // __MARKERWINDOW_H
