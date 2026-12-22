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

#include "DeviceContext.h"
#include "Window.h"
#include "UserInterfaceLocal.h"
#include "FieldWindow.h"


/*
====================
idFieldWindow::CommonInit

[EN] Initializes all field state: caret at 0, no scrolling, caret hidden.
[RU] Инициализирует состояние поля: курсор в 0, прокрутки нет, курсор скрыт.
====================
*/
void idFieldWindow::CommonInit() {
	cursorPos = 0;			// [EN] caret at the beginning / [RU] курсор в начале
	lastTextLength = 0;		// [EN] no previous text length / [RU] прошлой длины текста нет
	lastCursorPos = 0;		// [EN] previous caret position / [RU] прошлая позиция курсора
	paintOffset = 0;		// [EN] show text from the first character / [RU] показываем текст с первого символа
	showCursor = false;		// [EN] caret hidden unless focused / [RU] курсор скрыт, пока нет фокуса
}

/*
====================
idFieldWindow::idFieldWindow (with device context)

[EN] Stores the device context and GUI and initializes field state.
[RU] Сохраняет контекст вывода и GUI и инициализирует состояние поля.
@param d [EN] device context / [RU] контекст вывода
@param g [EN] owning GUI / [RU] владеющий GUI
====================
*/
idFieldWindow::idFieldWindow(idDeviceContext *d, idUserInterfaceLocal *g) : idWindow(d, g) {
	dc = d;		// [EN] context used to measure/draw text / [RU] контекст для измерения/рисования текста
	gui = g;	// [EN] owning GUI / [RU] владеющий GUI
	CommonInit();
}

/*
====================
idFieldWindow::idFieldWindow (GUI only)

[EN] Alternative constructor that lets idWindow(gui) find the device context.
[RU] Альтернативный конструктор: контекст вывода берётся из idWindow(gui).
@param g [EN] owning GUI / [RU] владеющий GUI
====================
*/
idFieldWindow::idFieldWindow(idUserInterfaceLocal *g) : idWindow(g) {
	gui = g;	// [EN] owning GUI / [RU] владеющий GUI
	CommonInit();
}

/* [EN] Destructor: nothing to free (all members are values). / [RU] Деструктор: освобождать нечего (все поля — значения). */
idFieldWindow::~idFieldWindow() {

}

/*
====================
idFieldWindow::ParseInternalVar

[EN] Reads field-specific variables from the .gui description:
     "cursorvar" (name of GUI variable with caret position) and "showcursor".
[RU] Читает собственные переменные из .gui-описания:
     "cursorvar" (имя переменной GUI с позицией курсора) и "showcursor".
@param _name [EN] variable name / [RU] имя переменной
@param src   [EN] parser at the value / [RU] парсер на значении
@return      [EN] true if handled here, otherwise base class result / [RU] true если обработано здесь, иначе результат базового класса
====================
*/
bool idFieldWindow::ParseInternalVar(const char *_name, idParser *src) {
	if (idStr::Icmp(_name, "cursorvar") == 0) {
		ParseString(src, cursorVar);	// [EN] remember GUI var name for caret / [RU] запоминаем имя GUI-переменной курсора
		return true;
	}
	if (idStr::Icmp(_name, "showcursor") == 0) {
		showCursor = src->ParseBool();	// [EN] always draw caret if true / [RU] всегда рисовать курсор, если true
		return true;
	}
	return idWindow::ParseInternalVar(_name, src);
}

/*
====================
idFieldWindow::CalcPaintOffset

[EN] Horizontal scrolling: measures the text, and while it is wider than the
     text rectangle hides leading characters one by one (paintOffset++).
     Saves the current length/caret so Draw() knows when to recompute.
[RU] Горизонтальная прокрутка: измеряет текст и, пока он шире поля, скрывает
     первые символы по одному (paintOffset++). Сохраняет длину/курсор, чтобы
     Draw() знал, когда пересчитывать снова.
@param len [EN] total text length / [RU] полная длина текста
====================
*/
void idFieldWindow::CalcPaintOffset(int len) {
	lastCursorPos = cursorPos;		// [EN] remember caret for change detection / [RU] запоминаем курсор для отслеживания изменений
	lastTextLength = len;			// [EN] remember text length / [RU] запоминаем длину текста
	paintOffset = 0;				// [EN] start from the first character / [RU] начинаем с первого символа
	int tw = dc->TextWidth(text, textScale, -1);	// tw [EN] full text width in pixels / [RU] полная ширина текста в пикселях
	if (tw < textRect.w) {
		return;	// [EN] fits completely, no scrolling needed / [RU] помещается целиком, прокрутка не нужна
	}
	while (tw > textRect.w && len > 0) {
		tw = dc->TextWidth(text, textScale, --len);	// [EN] width of text prefix of 'len' chars / [RU] ширина префикса из 'len' символов
		paintOffset++;	// [EN] hide one more leading character / [RU] скрываем ещё один первый символ
	}
}

/*
====================
idFieldWindow::Draw

[EN] Draws the text starting at paintOffset. If the text or caret changed
     since the last frame, recalculates scrolling. The caret is shown only
     when the window has focus or "showcursor" is set; caret position passed
     to DrawText is relative to the scrolled text.
[RU] Рисует текст начиная с paintOffset. Если текст или курсор изменились с
     прошлого кадра — пересчитывает прокрутку. Курсор показывается только при
     фокусе или включённом "showcursor"; позиция курсора для DrawText задаётся
     относительно прокрученного текста.
@param time [EN] current GUI time in ms / [RU] текущее время GUI в мс
@param x    [EN] horizontal position hint / [RU] подсказка по X
@param y    [EN] vertical position hint / [RU] подсказка по Y
====================
*/
void idFieldWindow::Draw(int time, float x, float y) {
	float scale = textScale;		// [EN] text scale from window/style / [RU] масштаб текста из окна/стиля
	int len = text.Length();		// [EN] current text length / [RU] текущая длина текста
	cursorPos = gui->State().GetInt( cursorVar );	// [EN] read caret position from GUI variable / [RU] читаем позицию курсора из переменной GUI
	if (len != lastTextLength || cursorPos != lastCursorPos) {
		CalcPaintOffset(len);		// [EN] text/caret changed -> recompute scroll / [RU] текст/курсор изменились -> пересчитать прокрутку
	}
	idRectangle rect = textRect;	// [EN] copy rectangle (DrawText may modify it) / [RU] копия прямоугольника (DrawText может его менять)
	if (paintOffset >= len) {
		paintOffset = 0;	// [EN] guard against stale scroll offset / [RU] защита от устаревшего смещения
	}
	if (cursorPos > len) {
		cursorPos = len;	// [EN] clamp caret to text end / [RU] ограничиваем курсор концом текста
	}
	// [EN] Draw visible suffix; caret index is -1 (hidden) unless focused or showCursor.
	// [RU] Рисуем видимый хвост; индекс курсора -1 (скрыт), если нет фокуса и showCursor выключен.
	dc->DrawText(&text[paintOffset], scale, 0, foreColor, rect, false, ((flags & WIN_FOCUS) || showCursor) ? cursorPos - paintOffset : -1);
}

