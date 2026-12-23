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
[EN] File overview (SliderWindow.cpp): implementation of idSliderWindow, the GUI
     slider/scrollbar widget. It draws a draggable thumb inside a track, handles
     arrows/mouse dragging and delegates value changes to a cvar, GUI state
     variable or buddy window. Sliders control game settings, volume, sensitivity
     and scroll areas in menus/HUD; they affect gameplay only through the cvar/GUI
     values the game reads.
[RU] Обзор файла (SliderWindow.cpp): реализация idSliderWindow — виджета ползунка/
     полосы прокрутки GUI. Рисует перетаскиваемый бегунок на дорожке, обрабатывает
     стрелки/мышь и передаёт изменения значения в cvar, переменную состояния GUI или
     buddy-окно. Ползунки управляют настройками игры, громкостью, чувствительностью и
     областями прокрутки в меню/HUD; влияют на геймплей только через значения cvar/GUI.
=============================================================================
*/
// [EN] Include precompiled engine headers. / [RU] Подключение предкомпилированных заголовков движка.
#include "../idlib/precompiled.h"
#pragma hdrstop

// [EN] Include device context for drawing materials/rectangles/text. / [RU] Подключение контекста устройства для отрисовки материалов/прямоугольников/текста.
#include "DeviceContext.h"
// [EN] Include base idWindow declarations/behavior. / [RU] Подключение базового idWindow.
#include "Window.h"
// [EN] Include local user interface definitions (cursors/state). / [RU] Подключение локального интерфейса (курсор/состояние).
#include "UserInterfaceLocal.h"
// [EN] Include this class declaration/members. / [RU] Подключение объявления класса/полей.
#include "SliderWindow.h"

/*
====================
idSliderWindow::CommonInit
[EN] CommonInit: sets slider defaults — value=0, range low=0/high=100, step=1,
     default thumb material, no buddy/cvar, liveUpdate=true, horizontal non-scrollbar
     and no vertical flip. Prepares the widget before .gui properties are parsed.
[RU] CommonInit: задаёт значения ползунка по умолчанию — value=0, диапазон 0..100,
     шаг 1, стандартный материал бегунка, нет buddy/cvar, liveUpdate=true, горизонтальный
     не-scrollbar без переворота. Готовит виджет до разбора свойств .gui.
====================
*/
/*
============
idSliderWindow::CommonInit
============
*/
	// [EN] Entry: reset slider widget fields to defaults. / [RU] Вход: сброс полей ползунка.
void idSliderWindow::CommonInit() {
	// [EN] Current slider value starts at zero. / [RU] Текущее значение ползунка стартует с нуля.
	value = 0.0;
	// [EN] Minimum allowed value (low end of range). / [RU] Минимальное значение диапазона.
	low = 0.0;
	// [EN] Maximum allowed value (high end of range, default 100). / [RU] Максимальное значение диапазона (по умолчанию 100).
	high = 100.0;
	// [EN] Step size for keyboard/arrow changes (default 1.0). / [RU] Шаг изменения стрелками (по умолчанию 1.0).
	stepSize = 1.0;
	// [EN] Initial thumb material (default engine material until thumbshader parsed). / [RU] Начальный материал бегунка (стандартный до разбора thumbshader).
	thumbMat = declManager->FindMaterial("_default");
	// [EN] Optional buddy window that handles thumb updates instead of cvar/GUI; NULL by default. / [RU] Необязательное buddy-окно, обрабатывающее бегунок вместо cvar/GUI; NULL по умолчанию.
	buddyWin = NULL;

	// [EN] Bound cvar pointer (resolved in InitCvar); NULL until then. / [RU] Указатель на привязанный cvar (ищем в InitCvar); NULL до этого.
	cvar = NULL;
	// [EN] True once cvar initialization was attempted (success or failure). / [RU] true после попытки инициализации cvar (успех или ошибка).
	cvar_init = false;
	// [EN] Enable immediate value/cvar synchronization by default. / [RU] Включить немедленную синхронизацию значения/cvar по умолчанию.
	liveUpdate = true;

	// [EN] Orientation flag: false horizontal, true vertical slider. / [RU] Ориентация: false горизонтальный, true вертикальный.
	vertical = false;
	// [EN] True when slider is used as a scrollbar (background/track drawn full length). / [RU] true когда ползунок используется как полоса прокрутки (фон на всю длину).
	scrollbar = false;

	// [EN] True to flip vertical slider direction (low at top/high at bottom or vice versa). / [RU] true для переворота вертикального направления ползунка.
	verticalFlip = false;
}

	// [EN] Constructor with device context and GUI: stores dc/gui and calls CommonInit. / [RU] Конструктор с контекстом устройства и GUI: сохраняет dc/gui и вызывает CommonInit.
idSliderWindow::idSliderWindow(idDeviceContext *d, idUserInterfaceLocal *g) : idWindow(d, g) {
	// [EN] Store drawing context. / [RU] Сохранить контекст отрисовки.
	dc = d;
	// [EN] Store owning GUI instance. / [RU] Сохранить интерфейс-владелец.
	gui = g;
	// [EN] Initialize slider defaults. / [RU] Инициализировать значения ползунка по умолчанию.
	CommonInit();
}

	// [EN] GUI-only constructor: stores gui and calls CommonInit. / [RU] Конструктор только с GUI: сохраняет gui и вызывает CommonInit.
idSliderWindow::idSliderWindow(idUserInterfaceLocal *g) : idWindow(g) {
	gui = g;
	CommonInit();
}

	// [EN] Destructor: inline empty; members clean up themselves. / [RU] Деструктор: пустой; поля очищаются сами.
idSliderWindow::~idSliderWindow() {

}

	// [EN] Entry: parse slider properties or delegate. / [RU] Вход: разбор свойств ползунка или делегирование.
bool idSliderWindow::ParseInternalVar(const char *_name, idParser *src) {
	// [EN] stepsize/step: float increment used for arrow/step changes. / [RU] stepsize/step: шаг изменения значения стрелками.
	if (idStr::Icmp(_name, "stepsize") == 0 || idStr::Icmp(_name, "step") == 0) {
		stepSize = src->ParseFloat();
		return true;
	}
	// [EN] low: minimum range value. / [RU] low: минимальное значение диапазона.
	if (idStr::Icmp(_name, "low") == 0) {
		low = src->ParseFloat();
		return true;
	}
	// [EN] high: maximum range value. / [RU] high: максимальное значение диапазона.
	if (idStr::Icmp(_name, "high") == 0) {
		high = src->ParseFloat();
		return true;
	}
	// [EN] vertical: bool selects vertical (true) or horizontal slider. / [RU] vertical: bool выбирает вертикальный (true) или горизонтальный ползунок.
	if (idStr::Icmp(_name, "vertical") == 0) {
		vertical = src->ParseBool();
		return true;
	}
	// [EN] verticalflip: reverses vertical direction mapping. / [RU] verticalflip: переворачивает вертикальное направление.
	if (idStr::Icmp(_name, "verticalflip") == 0) {
		verticalFlip = src->ParseBool();
		return true;
	}
	// [EN] scrollbar: true draws slider as scrollbar (full-length background). / [RU] scrollbar: true рисует как полосу прокрутки.
	if (idStr::Icmp(_name, "scrollbar") == 0) {
		scrollbar = src->ParseBool();
		return true;
	}
	// [EN] thumbshader: material name for thumb; precaches material and stores name. / [RU] thumbshader: имя материала бегунка; предзагружает материал и сохраняет имя.
	if (idStr::Icmp(_name, "thumbshader") == 0) {
		ParseString(src, thumbShader);
		declManager->FindMaterial(thumbShader);
		return true;
	}
	// [EN] Unknown property: delegate to base window parser. / [RU] Неизвестное свойство: передать базовому окну.
	return idWindow::ParseInternalVar(_name, src);
}

	// [EN] Entry: map known slider variable names. / [RU] Вход: сопоставление имён переменных ползунка.
idWinVar *idSliderWindow::GetWinVarByName(const char *_name, bool fixup, drawWin_t** owner) {

	// [EN] value: current slider float value. / [RU] value: текущее значение ползунка.
	if (idStr::Icmp(_name, "value") == 0) {
		return &value;
	}
	// [EN] cvar: bound cvar name string. / [RU] cvar: имя привязанного cvar.
	if (idStr::Icmp(_name, "cvar") == 0) {
		return &cvarStr;
	}
	// [EN] liveUpdate: flag enabling real-time updates. / [RU] liveUpdate: флаг обновлений в реальном времени.
	if ( idStr::Icmp( _name, "liveUpdate" ) == 0 ) {
		return &liveUpdate;
	}
	// [EN] cvarGroup: cvar group name for named cvar read/write events. / [RU] cvarGroup: имя группы cvar для событий cvar read/write.
	if ( idStr::Icmp( _name, "cvarGroup" ) == 0 ) {
		return &cvarGroup;
	}

	// [EN] Unknown variable: fallback to base window lookup. / [RU] Неизвестная переменная: поиск в базовом окне.
	return idWindow::GetWinVarByName(_name, fixup, owner);
}

	// [EN] Entry: handle only key/button press events; ignore others. / [RU] Вход: обрабатывать только нажатия клавиш/кнопок; остальные игнорировать.
const char *idSliderWindow::HandleEvent(const sysEvent_t *event, bool *updateVisuals) {

	// [EN] If not a key press event, ignore and return empty command. / [RU] Если не нажатие клавиши, игнорировать и вернуть пустую строку.
	if (!(event->evType == SE_KEY && event->evValue2)) {
		return "";
	}

	// [EN] Extract key/button code. / [RU] Извлечь код клавиши/кнопки.
	int key = event->evValue;

	// [EN] Left mouse button: capture mouse and route coordinates to start dragging thumb. / [RU] Левая кнопка мыши: захватить мышь и передать координаты для перетаскивания бегунка.
	if ( event->evValue2 && key == K_MOUSE1 ) {
		SetCapture(this);
		RouteMouseCoords(0.0f, 0.0f);
		return "";
	}

	// [EN] Right arrow/keypad-right or right mouse above thumb: increase value by stepSize. / [RU] Стрелка вправо/keypad или правая мышь выше бегунка: увеличить значение на stepSize.
	if ( key == K_RIGHTARROW || key == K_KP_RIGHTARROW || ( key == K_MOUSE2 && gui->CursorY() > thumbRect.y ) )  {
		value = value + stepSize;
	}

	// [EN] Left arrow/keypad-left or right mouse below thumb: decrease value by stepSize. / [RU] Стрелка влево/keypad или правая мышь ниже бегунка: уменьшить значение на stepSize.
	if ( key == K_LEFTARROW || key == K_KP_LEFTARROW || ( key == K_MOUSE2 && gui->CursorY() < thumbRect.y ) ) {
		value = value - stepSize;
	}

	// [EN] If buddy window exists, notify it of slider update; otherwise write value to GUI state and update cvar (write). / [RU] Если есть buddy-окно, уведомить его; иначе записать значение в состояние GUI и обновить cvar (запись).
	if (buddyWin) {
		buddyWin->HandleBuddyUpdate(this);
	} else {
		gui->SetStateFloat( cvarStr, value );
		UpdateCvar( false );
	}

	// [EN] Return empty command (event consumed). / [RU] Вернуть пустую строку (событие обработано).
	return "";
}


	// [EN] Store buddy window pointer. / [RU] Сохранить указатель buddy-окна.
void idSliderWindow::SetBuddy(idWindow *buddy) {
	buddyWin = buddy;
}

	// [EN] Entry: post-parse slider setup. / [RU] Вход: настройка ползунка после разбора.
void idSliderWindow::PostParse() {
	// [EN] Run base post-parse first. / [RU] Сначала выполнить базовый PostParse.
	idWindow::PostParse();
	// [EN] Reset current slider value to 0. / [RU] Сбросить текущее значение в 0.
	value = 0.0;
	// [EN] Resolve thumb material by parsed thumbShader name. / [RU] Найти материал бегунка по thumbShader.
	thumbMat = declManager->FindMaterial(thumbShader);
	// [EN] Sort thumb material as GUI so it draws above other world/UI layers. / [RU] Сортировать материал бегунка как GUI, чтобы рисовался поверх.
	thumbMat->SetSort( SS_GUI );
	// [EN] Read thumb image width in pixels for positioning/size. / [RU] Прочитать ширину изображения бегунка.
	thumbWidth = thumbMat->GetImageWidth();
	// [EN] Read thumb image height in pixels for positioning/size. / [RU] Прочитать высоту изображения бегунка.
	thumbHeight = thumbMat->GetImageHeight();
	//vertical = state.GetBool("vertical");
	//scrollbar = state.GetBool("scrollbar");
	// [EN] Mark window as holding capture while dragging and keyboard-focusable. / [RU] Пометить окно как удерживающее захват при перетаскивании и фокусируемое.
	flags |= (WIN_HOLDCAPTURE | WIN_CANFOCUS);
	// [EN] Resolve bound cvar from cvarStr. / [RU] Найти привязанный cvar по cvarStr.
	InitCvar();
}

	// [EN] Entry: programmatic slider initialization. / [RU] Вход: программная инициализация ползунка.
void idSliderWindow::InitWithDefaults(const char *_name, const idRectangle &_rect, const idVec4 &_foreColor, const idVec4 &_matColor, const char *_background, const char *thumbShader, bool _vertical, bool _scrollbar) {
	// [EN] Set widget name from parameter. / [RU] Задать имя виджета.
	SetInitialState(_name);
	// [EN] Store layout rectangle. / [RU] Сохранить прямоугольник раскладки.
	rect = _rect;
	// [EN] Store foreground text/thumb color. / [RU] Сохранить цвет переднего плана.
	foreColor = _foreColor;
	// [EN] Store material color. / [RU] Сохранить цвет материала.
	matColor = _matColor;
	// [EN] Resolve thumb material and sort as GUI. / [RU] Найти материал бегунка и отсортировать как GUI.
	thumbMat = declManager->FindMaterial(thumbShader);
	// [EN] Set thumb material GUI sort order. / [RU] Задать GUI-сортировку материала бегунка.
	thumbMat->SetSort( SS_GUI );
	// [EN] Read thumb width in pixels. / [RU] Прочитать ширину бегунка.
	thumbWidth = thumbMat->GetImageWidth();
	// [EN] Read thumb height in pixels. / [RU] Прочитать высоту бегунка.
	thumbHeight = thumbMat->GetImageHeight();
	// [EN] Resolve background material by name and sort as GUI. / [RU] Найти фоновый материал и отсортировать как GUI.
	background = declManager->FindMaterial(_background);
	background->SetSort( SS_GUI );
	// [EN] Store orientation flag. / [RU] Сохранить флаг ориентации.
	vertical = _vertical;
	// [EN] Store scrollbar mode flag. / [RU] Сохранить флаг полосы прокрутки.
	scrollbar = _scrollbar;
	// [EN] Enable hold-capture while dragging. / [RU] Включить удержание захвата при перетаскивании.
	flags |= WIN_HOLDCAPTURE;
}

/* [EN] SetRange: sets slider low/high/step values (used by engine-created sliders); controls value mapping and granularity. [RU] SetRange: задаёт low/high/step ползунка (для созданных кодом); управляет диапазоном и шагом. @param _low [EN] Minimum value / [RU] Минимум @param _high [EN] Maximum value / [RU] Максимум @param _step [EN] Step size / [RU] Шаг */
void idSliderWindow::SetRange(float _low, float _high, float _step) {
	low = _low;
	high = _high;
	stepSize = _step;
}

/* [EN] SetValue: directly sets current slider value (programmatic/initial); changes displayed thumb position and next state write. [RU] SetValue: напрямую задаёт текущее значение ползунка; меняет позицию бегунка и следующую запись состояния. @param _value [EN] New value / [RU] Новое значение */
void idSliderWindow::SetValue(float _value) {
	value = _value;
}

	// [EN] Entry: draw slider widget. / [RU] Вход: отрисовка ползунка.
void idSliderWindow::Draw(int time, float x, float y) {
	// [EN] Start with foreground color for thumb. / [RU] Начать с цвета переднего плана.
	idVec4 color = foreColor;

	// [EN] If neither cvar nor buddy is bound, slider has nothing to control: skip drawing. / [RU] Если не привязаны cvar/buddy, рисовать нечего: пропустить.
	if ( !cvar && !buddyWin ) {
		return;
	}

	// [EN] Lazily fetch thumb image dimensions if not yet known. / [RU] Лениво получить размеры изображения бегунка, если ещё неизвестны.
	if ( !thumbWidth || !thumbHeight ) {
		thumbWidth = thumbMat->GetImageWidth();
		thumbHeight = thumbMat->GetImageHeight();
	}

	// [EN] Read latest value from cvar/GUI before positioning thumb. / [RU] Прочитать последнее значение из cvar/GUI перед позиционированием.
	UpdateCvar( true );
	// [EN] Clamp value to high/low bounds. / [RU] Ограничить значение high/low.
	if ( value > high ) {
		value = high;
	} else if ( value < low ) {
		value = low;
	}

	// [EN] Compute range length high-low; zero/negative range hides slider. / [RU] Вычислить длину диапазона high-low; нулевой/отрицательный скрывает ползунок.
	float range = high - low;

	if ( range <= 0.0f ) {
		return;
	}

	// [EN] Normalized thumb fraction 0..1 within range (safe divide). / [RU] Нормированная доля бегунка 0..1 в диапазоне (безопасное деление).
	float thumbPos = (range) ? (value - low) / range : 0.0;
	// [EN] Vertical mapping: optional flip, then scale to track height minus thumb, offset to drawRect.y. / [RU] Вертикальное отображение: переворот, масштаб на высоту дорожки минус бегунок, смещение к drawRect.y.
	if (vertical) {
		if ( verticalFlip ) {
			thumbPos = 1.f - thumbPos;
		}
		thumbPos *= drawRect.h - thumbHeight;
		thumbPos += drawRect.y;
		thumbRect.y = thumbPos;
		thumbRect.x = drawRect.x;
	// [EN] Horizontal mapping: scale fraction to track width minus thumb, offset to drawRect.x. / [RU] Горизонтальное отображение: масштаб на ширину дорожки минус бегунок, смещение к drawRect.x.
	} else {
		thumbPos *= drawRect.w - thumbWidth;
		thumbPos += drawRect.x;
		thumbRect.x = thumbPos;
		thumbRect.y = drawRect.y;
	}
	// [EN] Set thumb rectangle size to thumb image dimensions. / [RU] Задать размер прямоугольника бегунка по изображению.
	thumbRect.w = thumbWidth;
	thumbRect.h = thumbHeight;

	// [EN] Hover detection: if cursor inside and events enabled, use hover color; else clear hover. / [RU] Проверка наведения: курсор внутри и события разрешены — цвет hover, иначе сброс.
	if ( hover && !noEvents && Contains(gui->CursorX(), gui->CursorY()) ) {
		color = hoverColor;
	} else {
		hover = false;
	}
	// [EN] While capturing (dragging), keep hover color and hover=true. / [RU] Во время захвата (перетаскивания) держать цвет hover и hover=true.
	if ( flags & WIN_CAPTURE ) {
		color = hoverColor;
		hover = true;
	}

	// [EN] Draw thumb material at computed thumbRect with selected color. / [RU] Нарисовать материал бегунка в thumbRect выбранным цветом.
	dc->DrawMaterial(thumbRect.x, thumbRect.y, thumbRect.w, thumbRect.h, thumbMat, color);
	// [EN] If focused, draw thin focus outline around thumb. / [RU] Если в фокусе, нарисовать тонкую рамку вокруг бегунка.
	if ( flags & WIN_FOCUS ) {
		dc->DrawRect(thumbRect.x+1.0f, thumbRect.y+1.0f, thumbRect.w-2.0f, thumbRect.h-2.0f, 1.0f, color);
	}
}


	// [EN] Entry: draw slider track background. / [RU] Вход: отрисовка фона дорожки.
void idSliderWindow::DrawBackground(const idRectangle &_drawRect) {
	// [EN] Skip if neither cvar nor buddy is bound. / [RU] Пропустить, если нет cvar и buddy.
	if ( !cvar && !buddyWin ) {
		return;
	}

	// [EN] Skip if range is empty/invalid. / [RU] Пропустить при пустом/неверном диапазоне.
	if ( high - low <= 0.0f ) {
		return;
	}

	// [EN] Copy draw rectangle to adjust for non-scrollbar mode. / [RU] Копия прямоугольника для корректировки.
	idRectangle r = _drawRect;
	// [EN] Non-scrollbar: shrink track by half thumb so thumb stays within track ends. / [RU] Не-scrollbar: уменьшить дорожку на половину бегунка.
	if (!scrollbar) {
	// [EN] Vertical: offset/shorten by thumbHeight/2. / [RU] Вертикальный: сдвиг/укорачивание на thumbHeight/2.
		if ( vertical ) {
			r.y += thumbHeight / 2.f;
			r.h -= thumbHeight;
	// [EN] Horizontal: offset/shorten by thumbWidth/2. / [RU] Горизонтальный: сдвиг/укорачивание на thumbWidth/2.
		} else {
			r.x += thumbWidth / 2.0;
			r.w -= thumbWidth;
		}
	}
	// [EN] Let base window draw background material in adjusted rectangle. / [RU] Рисовать фоновый материал базовым окном в скорректированном прямоугольнике.
	idWindow::DrawBackground(r);
}

	// [EN] Entry: handle dragging coordinates. / [RU] Вход: обработка координат перетаскивания.
const char *idSliderWindow::RouteMouseCoords(float xd, float yd) {
	// [EN] Normalized fraction along track for current cursor position. / [RU] Нормированная доля вдоль дорожки для позиции курсора.
	float pct;

	// [EN] Only process if slider captured the mouse. / [RU] Обрабатывать только если ползунок захватил мышь.
	if (!(flags & WIN_CAPTURE)) {
		return "";
	}

	// [EN] Start from drawRect and apply actual widget position. / [RU] Начать с drawRect и учесть фактическую позицию виджета.
	idRectangle r = drawRect;
	// [EN] Apply computed actual X offset. / [RU] Применить фактическое смещение X.
	r.x = actualX;
	// [EN] Apply computed actual Y offset. / [RU] Применить фактическое смещение Y.
	r.y = actualY;
	// [EN] Horizontal track inset: half thumb on each side so thumb center moves 0..1. / [RU] Горизонтальный отступ дорожки: половина бегунка с каждой стороны.
	r.x += thumbWidth / 2.0;
	r.w -= thumbWidth;
	// [EN] Vertical track: inset/shorten by half thumb height. / [RU] Вертикальная дорожка: отступ/укорачивание на половину бегунка.
	if (vertical) {
		r.y += thumbHeight / 2;
		r.h -= thumbHeight;
	// [EN] Cursor inside vertical track: compute fraction (optionally flipped) and map to low..high. / [RU] Курсор внутри вертикальной дорожки: доля (с переворотом) → low..high.
		if (gui->CursorY() >= r.y && gui->CursorY() <= r.Bottom()) {
			pct = (gui->CursorY() - r.y) / r.h;
			if ( verticalFlip ) {
				pct = 1.f - pct;
			}
			value = low + (high - low) * pct;
	// [EN] Cursor above vertical track: clamp to low/high depending on verticalFlip. / [RU] Курсор выше дорожки: край low/high с учётом verticalFlip.
		} else if (gui->CursorY() < r.y) {
			if ( verticalFlip ) {
				value = high;
			} else {
				value = low;
			}
	// [EN] Cursor below vertical track: clamp to opposite end. / [RU] Курсор ниже дорожки: противоположный край.
		} else {
			if ( verticalFlip ) {
				value = low;
			} else {
				value = high;
			}
		}
	// [EN] Horizontal track handling. / [RU] Обработка горизонтальной дорожки.
	} else {
	// [EN] Further inset horizontal track by half thumb width. / [RU] Дополнительный отступ горизонтальной дорожки на половину бегунка.
		r.x += thumbWidth / 2;
		r.w -= thumbWidth;
	// [EN] Cursor inside horizontal track: compute fraction and map to low..high. / [RU] Курсор внутри дорожки: доля → low..high.
		if (gui->CursorX() >= r.x && gui->CursorX() <= r.Right()) {
			pct = (gui->CursorX() - r.x) / r.w;
			value = low + (high - low) * pct;
	// [EN] Cursor left of track: value=low. / [RU] Курсор левее дорожки: value=low.
		} else if (gui->CursorX() < r.x) {
			value = low;
	// [EN] Cursor right of track: value=high. / [RU] Курсор правее дорожки: value=high.
		} else {
			value = high;
		}
	}

	// [EN] Notify buddy or push value into GUI state. / [RU] Уведомить buddy или записать значение в состояние GUI.
	if (buddyWin) {
		buddyWin->HandleBuddyUpdate(this);
	} else {
		gui->SetStateFloat( cvarStr, value );
	}
	// [EN] Write value to cvar (no read). / [RU] Записать значение в cvar (без чтения).
	UpdateCvar( false );

	// [EN] Return empty command (event handled). / [RU] Вернуть пустую строку.
	return "";
}


	// [EN] Entry: base activate then refresh cvar on activation. / [RU] Вход: базовый Activate, затем обновление cvar при активации.
void idSliderWindow::Activate(bool activate, idStr &act) {
	idWindow::Activate(activate, act);
	if ( activate ) {
	// [EN] On activation, read/force value from cvar. / [RU] При активации прочитать значение из cvar.
		UpdateCvar( true, true );
	}
}

/*
====================
idSliderWindow::InitCvar
[EN] InitCvar: resolves cvarStr to a cvar pointer. Warns for empty cvar name (unless
     buddy window handles value) or undefined cvar; marks cvar_init=true in all paths.
[RU] InitCvar: находит cvar по cvarStr. Предупреждает о пустом имени (если нет buddy)
     или неизвестном cvar; в любом случае ставит cvar_init=true.
====================
*/
/*
============
idSliderWindow::InitCvar
============
*/
	// [EN] Entry: resolve cvar binding from cvarStr. / [RU] Вход: поиск привязки cvar по cvarStr.
void idSliderWindow::InitCvar( ) {
	// [EN] Empty cvar name: warn unless a buddy window will handle updates; mark initialized and clear cvar. / [RU] Пустое имя cvar: предупредить, если нет buddy; пометить инициализацию и обнулить cvar.
	if ( cvarStr[0] == '\0' ) {
		if ( !buddyWin ) {
			common->Warning( "idSliderWindow::InitCvar: gui '%s' window '%s' has an empty cvar string", gui->GetSourceFile(), name.c_str() );
		}
		cvar_init = true;
		cvar = NULL;
		return;
	}

	// [EN] Look up cvar by name. / [RU] Найти cvar по имени.
	cvar = cvarSystem->Find( cvarStr );
	if ( !cvar ) {
	// [EN] Undefined cvar: warn and mark init attempted. / [RU] Неизвестный cvar: предупредить и пометить попытку инициализации.
		common->Warning( "idSliderWindow::InitCvar: gui '%s' window '%s' references undefined cvar '%s'", gui->GetSourceFile(), name.c_str(), cvarStr.c_str() );
		cvar_init = true;
		return;
	}
}

/*
====================
idSliderWindow::UpdateCvar
[EN] Synchronizes slider value with bound cvar/GUI state: skipped for buddy or
     missing cvar; when forced/liveUpdate, reads cvar float and either pushes it
     into GUI state (read mode) or pulls GUI value and sets cvar (write mode).
[RU] Синхронизирует значение ползунка с cvar/GUI: пропускается для buddy или без
     cvar; при force/liveUpdate читает cvar и либо пишет в состояние GUI (чтение),
     либо берёт значение GUI и задаёт cvar (запись).
@param read [EN] True to cvar->GUI, false to GUI->cvar / [RU] true — cvar->GUI, false — GUI->cvar
@param force [EN] True to ignore liveUpdate flag / [RU] true — игнорировать liveUpdate
====================
*/
/*
============
idSliderWindow::UpdateCvar
============
*/
	// [EN] Entry: sync only if cvar exists and no buddy handles value. / [RU] Вход: синхронизировать только при наличии cvar и отсутствии buddy.
void idSliderWindow::UpdateCvar( bool read, bool force ) {
	if ( buddyWin || !cvar ) {
		return;
	}
	// [EN] Read cvar value first; if GUI state differs, resolve direction based on read flag. / [RU] Прочитать cvar; если GUI отличается, направить по флагу read.
	if ( force || liveUpdate ) {
		value = cvar->GetFloat();
	// [EN] Compare cvar float with current GUI state float for bound cvar name. / [RU] Сравнить float cvar с текущим состоянием GUI.
		if ( value != gui->State().GetFloat( cvarStr ) ) {
		// [EN] Read mode: copy cvar value into GUI state. / [RU] Чтение: скопировать значение cvar в состояние GUI.
			if ( read ) {
				gui->SetStateFloat( cvarStr, value );
		// [EN] Write mode: take GUI state value and assign to cvar. / [RU] Запись: взять значение GUI и присвоить cvar.
			} else {
				value = gui->State().GetFloat( cvarStr );
				cvar->SetFloat( value );
			}
		}
	}
}

/*
====================
idSliderWindow::RunNamedEvent
[EN] Handles named GUI events "cvar read <group>" and "cvar write <group>": if group
     matches cvarGroup, forces UpdateCvar in read or write direction. Synchronizes
     slider with setting changes broadcast by GUI scripts.
[RU] Обрабатывает события GUI "cvar read <group>" и "cvar write <group>": если группа
     совпадает с cvarGroup, принудительно вызывает UpdateCvar на чтение/запись.
     Синхронизирует ползунок с изменениями настроек из скриптов GUI.
@param eventName [EN] Named event string / [RU] Строка события
====================
*/
/*
============
idSliderWindow::RunNamedEvent
============
*/
	// [EN] Entry: parse named event prefix and group. / [RU] Вход: разбор префикса/группы события.
void idSliderWindow::RunNamedEvent( const char* eventName ) {
	// [EN] Local event string copy and extracted group name. / [RU] Локальная копия события и имя группы.
	idStr event, group;

	// [EN] cvar read <group>: if group matches cvarGroup, force read from cvar. / [RU] cvar read <group>: при совпадении cvarGroup принудительно читать cvar.
	if ( !idStr::Cmpn( eventName, "cvar read ", 10 ) ) {
		event = eventName;
		group = event.Mid( 10, event.Length() - 10 );
		if ( !group.Cmp( cvarGroup ) ) {
			UpdateCvar( true, true );
		}
	// [EN] cvar write <group>: if group matches cvarGroup, force write to cvar. / [RU] cvar write <group>: при совпадении cvarGroup принудительно писать в cvar.
	} else if ( !idStr::Cmpn( eventName, "cvar write ", 11 ) ) {
		event = eventName;
		group = event.Mid( 11, event.Length() - 11 );
		if ( !group.Cmp( cvarGroup ) ) {
			UpdateCvar( false, true );
		}
	}
}

