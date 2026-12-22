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
#ifndef __FIELDWINDOW_H
#define __FIELDWINDOW_H

#include "Window.h"

/*
 * [EN] Text input field window: shows editable text, scrolls it horizontally
 *      when it does not fit and draws an optional caret at cursorPos.
 * [RU] Окно поля ввода: показывает редактируемый текст, прокручивает его по
 *      горизонтали, если он не помещается, и рисует курсор в позиции cursorPos.
 */
class idFieldWindow : public idWindow {
public:
	/*
	 * [EN] Constructor without an explicit device context (inherits one from idWindow(gui)).
	 * [RU] Конструктор без явного контекста вывода (берётся из idWindow(gui)).
	 * @param gui [EN] owning GUI instance / [RU] владеющий экземпляр интерфейса
	 */
	idFieldWindow(idUserInterfaceLocal *gui);
	/*
	 * [EN] Constructor with explicit device context and GUI.
	 * [RU] Конструктор с явным контекстом вывода и GUI.
	 * @param d   [EN] device context used for text drawing/measuring / [RU] контекст вывода для рисования/измерения текста
	 * @param gui [EN] owning GUI instance / [RU] владеющий экземпляр интерфейса
	 */
	idFieldWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
	virtual ~idFieldWindow();

	/*
	 * [EN] Draws the visible part of the text (and caret if focused/shown).
	 * [RU] Рисует видимую часть текста (и курсор, если поле в фокусе или включён показ курсора).
	 * @param time [EN] current GUI time in ms / [RU] текущее время GUI в мс
	 * @param x    [EN] horizontal position hint / [RU] подсказка по X
	 * @param y    [EN] vertical position hint / [RU] подсказка по Y
	 */
	virtual void Draw(int time, float x, float y);
	
private:
	/*
	 * [EN] Parses field-specific GUI properties ("cursorvar", "showcursor").
	 * [RU] Разбирает собственные свойства поля ("cursorvar", "showcursor").
	 * @param name [EN] property name from the .gui file / [RU] имя свойства из .gui-файла
	 * @param src  [EN] parser positioned at the value / [RU] парсер, стоящий на значении
	 * @return     [EN] true if consumed, false to let idWindow handle it / [RU] true если свойство обработано, false — пусть обработает idWindow
	 */
	virtual bool ParseInternalVar(const char *name, idParser *src);
	/* [EN] Resets all per-field state to defaults. / [RU] Сбрасывает всё состояние поля в значения по умолчанию. */
	void CommonInit();
	/*
	 * [EN] Recomputes how many leading characters must be hidden so the rest fits.
	 * [RU] Пересчитывает, сколько первых символов нужно скрыть, чтобы остаток влез.
	 * @param len [EN] total text length in characters / [RU] полная длина текста в символах
	 */
	void CalcPaintOffset(int len);
	int cursorPos;			// [EN] caret index in the full text / [RU] позиция курсора в полном тексте
	int lastTextLength;		// [EN] text length at last scroll recalculation / [RU] длина текста при последнем пересчёте прокрутки
	int lastCursorPos;		// [EN] caret index at last scroll recalculation / [RU] позиция курсора при последнем пересчёте
	int paintOffset;		// [EN] number of leading characters scrolled out / [RU] число скрытых слева символов
	bool showCursor;		// [EN] show caret even without focus ("showcursor") / [RU] показывать курсор даже без фокуса ("showcursor")
	idStr cursorVar;		// [EN] GUI variable holding the caret index ("cursorvar") / [RU] переменная GUI с позицией курсора ("cursorvar")
};

#endif // __FIELDWINDOW_H
