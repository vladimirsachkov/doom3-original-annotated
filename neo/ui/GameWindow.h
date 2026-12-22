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

#ifndef __GAMEWINDOW_H__
#define __GAMEWINDOW_H__

/*
 * [EN] Placeholder window type ("gamewindow" in GUI files). In this original
 *      source it is only a stub: it draws nothing and prints a TODO when drawn.
 * [RU] Заглушка окна (тип "gamewindow" в .gui-файлах). В оригинале это только
 *      каркас: ничего не рисует и печатает TODO при попытке отрисовки.
 */
class idGameWindowProxy : public idWindow {
public:
				/*
				 * [EN] Creates the stub window bound to a device context and GUI.
				 * [RU] Создаёт окно-заглушку, привязанное к контексту вывода и GUI.
				 * @param d   [EN] device context used for drawing / [RU] контекст вывода для рисования
				 * @param gui [EN] owning GUI instance / [RU] владеющий экземпляр интерфейса
				 */
				idGameWindowProxy( idDeviceContext *d, idUserInterfaceLocal *gui );
	/*
	 * [EN] Draw callback (stub: logs TODO, draws nothing).
	 * [RU] Обработчик отрисовки (заглушка: пишет TODO, ничего не рисует).
	 * @param time [EN] current GUI time in ms / [RU] текущее время GUI в мс
	 * @param x    [EN] horizontal position hint / [RU] подсказка по X
	 * @param y    [EN] vertical position hint / [RU] подсказка по Y
	 */
	void		Draw( int time, float x, float y );
};

#endif
