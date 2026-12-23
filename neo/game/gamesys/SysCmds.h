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

// [EN] __SYS_CMDS_H__: include guard for the system-commands header.
// [RU] __SYS_CMDS_H__: страж включения заголовка системных команд.
/*
 * ===============================================================================
 * [EN] File overview (SysCmds.h): declares the small subset of system command helpers shared across the game
 *      module. Here it only exposes D_DrawDebugLines(), which flushes accumulated per-frame debug lines (debugLines
 *      list) into the renderer. The actual console commands are registered/implemented in SysCmds.cpp; this header is
 *      internal glue, not for mod scripting.
 *
 * [RU] Обзор файла (SysCmds.h): объявляет небольшое подмножество системных командных помощников, общих для
 *      игрового модуля. Здесь экспортируется только D_DrawDebugLines(), который выводит накопленные за кадр
 *      отладочные линии (список debugLines) в рендерер. Сами консольные команды регистрируются/реализуются в
 *      SysCmds.cpp; этот заголовок — внутренняя связка, не для скриптов модов.
 * ===============================================================================
 */
#ifndef __SYS_CMDS_H__
#define __SYS_CMDS_H__

/*
 * ====================
 * [EN] D_DrawDebugLines: called once per rendered game frame to draw every active debug line queued via
 *      gameRenderWorld->DebugLine (or DebugArrow). Each queued line is drawn with its color, start/end points and
 *      lifetime; lines blink using bit 9 of gameLocal.time and may draw arrowheads. No parameters or return value;
 *      has rendering side effects and consumes/ages expired debug lines.
 * [RU] D_DrawDebugLines: вызывается раз за отрисовываемый игровой кадр, чтобы нарисовать все активные отладочные
 *      линии, поставленные через gameRenderWorld->DebugLine (или DebugArrow). Каждая линия рисуется своим цветом,
 *      начальной/конечной точками и временем жизни; мигание использует бит 9 gameLocal.time, возможна отрисовка
 *      наконечников стрел. Без параметров и возврата; имеет побочный эффект отрисовки и обрабатывает/удаляет истёкшие
 *      отладочные линии.
 * ====================
 */
void	D_DrawDebugLines( void );

#endif /* !__SYS_CMDS_H__ */
