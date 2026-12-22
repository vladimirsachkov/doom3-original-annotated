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
#include "BindWindow.h"


/* [EN] Initializes the bind window: empty action name, not waiting for a key yet. / [RU] Инициализирует окно: пустое имя действия, клавиша ещё не ожидается. */
void idBindWindow::CommonInit() {
	bindName = "";			// [EN] no action bound yet / [RU] действие пока не задано
	waitingOnKey = false;	// [EN] not capturing input / [RU] ввод пока не перехватывается
}

/*
 * [EN] Constructor with device context: stores context/GUI and resets state.
 * [RU] Конструктор с контекстом вывода: сохраняет контекст/GUI и сбрасывает состояние.
 * @param d [EN] device context / [RU] контекст вывода
 * @param g [EN] owning GUI / [RU] владеющий GUI
 */
idBindWindow::idBindWindow(idDeviceContext *d, idUserInterfaceLocal *g) : idWindow(d, g) {
	dc = d;		// [EN] drawing context / [RU] контекст отрисовки
	gui = g;	// [EN] owning GUI / [RU] владеющий GUI
	CommonInit();
}

/*
 * [EN] Constructor without explicit context; stores GUI and initializes state.
 * [RU] Конструктор без явного контекста; сохраняет GUI и инициализирует состояние.
 * @param g [EN] owning GUI / [RU] владеющий GUI
 */
idBindWindow::idBindWindow(idUserInterfaceLocal *g) : idWindow(g) {
	gui = g;	// [EN] owning GUI / [RU] владеющий GUI
	CommonInit();
}

/* [EN] Destructor: no owned resources. / [RU] Деструктор: собственных ресурсов нет. */
idBindWindow::~idBindWindow() {

}

/*
====================
idBindWindow::HandleEvent

[EN] Only key-down events matter. First LMB starts capture ("waitingOnKey"):
     the GUI routes all subsequent keys here via SetBindHandler(). The next
     key produces "bind <keycode> \"<action>\""; ESC produces "clearbind".
     Other events are ignored.
[RU] Важны только события нажатия клавиш. Первый ЛКМ включает захват
     ("waitingOnKey"): GUI направляет сюда все следующие клавиши через
     SetBindHandler(). Следующая клавиша даёт "bind <код> \"<действие>\"",
     ESC даёт "clearbind". Остальные события игнорируются.
@param event         [EN] system event / [RU] системное событие
@param updateVisuals [EN] redraw flag (not modified here) / [RU] флаг перерисовки (здесь не меняется)
@return              [EN] static buffer with command, or "" / [RU] статический буфер с командой или ""
====================
*/
const char *idBindWindow::HandleEvent(const sysEvent_t *event, bool *updateVisuals) {
	static char ret[ 256 ];	// [EN] reusable command buffer / [RU] переиспользуемый буфер команды
	
	// [EN] Ignore everything except key-down events (evValue2 != 0). / [RU] Игнорируем всё, кроме нажатия клавиши (evValue2 != 0).
	if (!(event->evType == SE_KEY && event->evValue2)) {
		return "";
	}

	int key = event->evValue;	// [EN] key code (K_*) of the event / [RU] код клавиши (K_*) события

	if (waitingOnKey) {
		waitingOnKey = false;	// [EN] capture finished / [RU] захват завершён
		if (key == K_ESCAPE) {
			// [EN] ESC cancels the assignment for this action. / [RU] ESC отменяет назначение для этого действия.
			idStr::snPrintf( ret, sizeof( ret ), "clearbind \"%s\"", bindName.GetName());
		} else {
			// [EN] Save the pressed key code as the new binding. / [RU] Сохраняем код нажатой клавиши как новую привязку.
			idStr::snPrintf( ret, sizeof( ret ), "bind %i \"%s\"", key, bindName.GetName());
		}
		return ret;
	} else {
		if (key == K_MOUSE1) {
			// [EN] LMB on the bind row starts waiting for the new key. / [RU] ЛКМ по строке привязки начинает ожидание новой клавиши.
			waitingOnKey = true;
			gui->SetBindHandler(this);	// [EN] GUI will route keys to this window / [RU] GUI будет направлять клавиши в это окно
			return "";
		}
	}

	return "";
}

/*
====================
idBindWindow::GetWinVarByName

[EN] Resolves the GUI variable with the special name "bind"; other names
     fall back to idWindow::GetWinVarByName().
[RU] Находит GUI-переменную с именем "bind"; остальные имена обрабатывает
     базовый idWindow::GetWinVarByName().
@param _name    [EN] variable name / [RU] имя переменной
@param fixup    [EN] whether to run fixup/lookup on other windows / [RU] выполнять ли поиск в других окнах
@param owner    [EN] optional output for owner window/variable / [RU] необязательный выход: окно-владелец/переменная
@return         [EN] variable pointer or NULL / [RU] указатель на переменную или NULL
====================
*/
idWinVar *idBindWindow::GetWinVarByName(const char *_name, bool fixup, drawWin_t** owner) {

	if (idStr::Icmp(_name, "bind") == 0) {
		return &bindName;	// [EN] the action name variable / [RU] переменная с именем действия
	}

	return idWindow::GetWinVarByName(_name, fixup,owner);
}

/*
====================
idBindWindow::PostParse

[EN] After parsing, links "bind" to the GUI state dictionary, updates its
     value, and marks the window as focusable and capturing held keys.
[RU] После разбора связывает "bind" со словарём состояния GUI, обновляет
     значение и помечает окно как фокусируемое и захватывающее удержание клавиш.
====================
*/
void idBindWindow::PostParse() {
	idWindow::PostParse();
	bindName.SetGuiInfo( gui->GetStateDict(), bindName );	// [EN] bind to GUI state for auto-update / [RU] привязка к состоянию GUI для автообновления
	bindName.Update();
	//bindName = state.GetString("bind");
	flags |= (WIN_HOLDCAPTURE | WIN_CANFOCUS);	// [EN] can take focus and keep key capture / [RU] может брать фокус и удерживать захват клавиш
}

/*
====================
idBindWindow::Draw

[EN] Draws the current text: "press key" while waiting, the bound action
     name if present, otherwise "not bound" localized string. Hover/waiting
     highlights the row with hoverColor.
[RU] Рисует текущий текст: «нажмите клавишу» при ожидании, имя действия,
     если оно есть, иначе локализованное «не назначено». Наведение/ожидание
     подсвечивают строку цветом hoverColor.
@param time [EN] current GUI time in ms / [RU] текущее время GUI в мс
@param x    [EN] horizontal position hint / [RU] подсказка по X
@param y    [EN] vertical position hint / [RU] подсказка по Y
====================
*/
void idBindWindow::Draw(int time, float x, float y) {
	idVec4 color = foreColor;	// [EN] normal text color / [RU] обычный цвет текста

	idStr str;	// [EN] text to display / [RU] текст для показа
	if ( waitingOnKey ) {
		// [EN] "#str_07000" = prompt like "press a key..." / [RU] "#str_07000" = подсказка вроде «нажмите клавишу...»
		str = common->GetLanguageDict()->GetString( "#str_07000" );
	} else if ( bindName.Length() ) {
		str = bindName.c_str();	// [EN] show bound action name / [RU] показываем имя действия
	} else {
		// [EN] "#str_07001" = "not bound" / [RU] "#str_07001" = «не назначено»
		str = common->GetLanguageDict()->GetString( "#str_07001" );
	}

	if ( waitingOnKey || ( hover && !noEvents && Contains(gui->CursorX(), gui->CursorY()) ) ) {
		color = hoverColor;	// [EN] highlight while waiting or hovered / [RU] подсветка при ожидании или наведении
	} else {
		hover = false;
	}

	dc->DrawText(str, textScale, textAlign, color, textRect, false, -1);	// [EN] caret disabled (-1) / [RU] курсор отключён (-1)
}

/*
====================
idBindWindow::Activate

[EN] Activation callback: refreshes the bind variable from GUI state.
[RU] Обработчик активации: обновляет переменную привязки из состояния GUI.
@param activate [EN] true when activating / [RU] true при активации
@param act      [EN] activation string / [RU] строка активации
====================
*/
void idBindWindow::Activate( bool activate, idStr &act ) {
	idWindow::Activate( activate, act );
	bindName.Update();	// [EN] re-read action name / [RU] перечитываем имя действия
}
