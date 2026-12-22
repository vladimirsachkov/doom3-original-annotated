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
#ifndef __BINDWINDOW_H
#define __BINDWINDOW_H

class idUserInterfaceLocal;
/*
 * [EN] Key-binding settings window. Shows the action name; after LMB click
 *      it captures the next key and emits a "bind <key> <action>" command.
 * [RU] Окно настройки привязки клавиш. Показывает имя действия; после клика
 *      ЛКМ ловит следующую клавишу и выдаёт команду "bind <клавиша> <действие>".
 */
class idBindWindow : public idWindow {
public:
	/*
	 * [EN] Constructor that takes the device context from idWindow(gui).
	 * [RU] Конструктор, берущий контекст вывода из idWindow(gui).
	 * @param gui [EN] owning GUI / [RU] владеющий GUI
	 */
	idBindWindow(idUserInterfaceLocal *gui);
	/*
	 * [EN] Constructor with explicit device context and GUI.
	 * [RU] Конструктор с явным контекстом вывода и GUI.
	 * @param d   [EN] device context / [RU] контекст вывода
	 * @param gui [EN] owning GUI / [RU] владеющий GUI
	 */
	idBindWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
	virtual ~idBindWindow();

	/*
	 * [EN] Handles mouse/keyboard while the user is binding a key.
	 * [RU] Обрабатывает мышь/клавиатуру, пока пользователь назначает клавишу.
	 * @param event         [EN] system input event / [RU] системное событие ввода
	 * @param updateVisuals [EN] set to true if UI must redraw / [RU] выставить true, если нужна перерисовка
	 * @return              [EN] console command to execute, or "" / [RU] консольная команда для выполнения или ""
	 */
	virtual const char *HandleEvent(const sysEvent_t *event, bool *updateVisuals);
	/* [EN] Finishes setup: binds "bind" variable, enables focus/capture flags. / [RU] Завершает настройку: привязывает переменную "bind", включает флаги фокуса/захвата. */
	virtual void PostParse();
	/*
	 * [EN] Draws "press key" hint, the bound action name, or "unbound" text.
	 * [RU] Рисует подсказку «нажмите клавишу», имя действия или «не назначено».
	 * @param time [EN] current GUI time in ms / [RU] текущее время GUI в мс
	 * @param x    [EN] horizontal hint / [RU] подсказка по X
	 * @param y    [EN] vertical hint / [RU] подсказка по Y
	 */
	virtual void Draw(int time, float x, float y);
	/* [EN] Memory usage of the window (delegates to idWindow). / [RU] Объём памяти окна (делегирует idWindow). */
	virtual size_t Allocated(){return idWindow::Allocated();};
	/*
	 * [EN] Finds a window variable by name; adds "bind" to the base lookup.
	 * [RU] Ищет переменную окна по имени; добавляет "bind" к базовому поиску.
	 * @param _name    [EN] variable name / [RU] имя переменной
	 * @param winLookup [EN] whether to search other windows / [RU] искать ли в других окнах
	 * @param owner    [EN] optional output: found window and variable / [RU] необязательный выход: найденное окно и переменная
	 * @return         [EN] pointer to variable or NULL / [RU] указатель на переменную или NULL
	 */
	virtual idWinVar *GetWinVarByName(const char *_name, bool winLookup = false, drawWin_t** owner = NULL );
	/*
	 * [EN] Called when the window becomes active/inactive; refreshes bind name.
	 * [RU] Вызывается при активации/деактивации окна; обновляет имя привязки.
	 * @param activate [EN] true when activating / [RU] true при активации
	 * @param act      [EN] activation command string / [RU] строка команды активации
	 */
	virtual void Activate( bool activate, idStr &act );
	
private:
	/* [EN] Resets bind name and waiting flag. / [RU] Сбрасывает имя привязки и флаг ожидания клавиши. */
	void CommonInit();
	idWinStr bindName;		// [EN] GUI variable "bind": action name being configured / [RU] GUI-переменная "bind": имя настраиваемого действия
	bool waitingOnKey;		// [EN] true while capturing the next key / [RU] true, пока ловим следующую клавишу
};

#endif // __BINDWINDOW_H
