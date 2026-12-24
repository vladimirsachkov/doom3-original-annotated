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
[EN] File overview (GuiScript.cpp): interpreter for the tiny GUI scripting
     language used by .gui files (menus, HUD, PDA, in-game consoles). It defines
     ten built-in commands (set, setFocus, endGame, resetTime, showCursor,
     resetCinematics, transition, localSound, runScript, evalRegs), the dispatch
     table, and the idGuiScript/idGuiScriptList classes: Parse() reads a command
     and its parameters from text, FixupParms() binds them to real GUI variables
     and precaches materials/sounds, Execute() runs handlers on window events
     (if/else conditions included), and save/load functions persist script state.
     It drives all menu/HUD interaction: changing settings, starting or leaving
     the game, moving focus, showing/hiding the cursor, playing UI sounds and
     animating widget values. The 3D world changes only through commands the
     script queues ("set cmd"), such as map start or quit.
[RU] Обзор файла (GuiScript.cpp): интерпретатор маленького скриптового языка GUI,
     используемого .gui-файлами (меню, HUD, PDA, внутриигровые консоли). Здесь
     определены десять встроенных команд (set, setFocus, endGame, resetTime,
     showCursor, resetCinematics, transition, localSound, runScript, evalRegs),
     таблица диспетчеризации и классы idGuiScript/idGuiScriptList: Parse() читает
     команду и параметры из текста, FixupParms() привязывает их к настоящим
     переменным GUI и заранее загружает материалы/звуки, Execute() запускает
     обработчики по событиям окна (включая условия if/else), а функции
     сохранения/загрузки сохраняют состояние скриптов. Это основа всего
     взаимодействия с меню/HUD: смена настроек, запуск или выход из игры,
     перемещение фокуса, показ/скрытие курсора, звуки интерфейса и анимация
     виджетов. 3D-мир меняется только через команды, которые скрипт ставит в
     очередь ("set cmd"), например запуск карты или выход.
=============================================================================
*/
// [EN] Include precompiled engine headers for faster compilation. / [RU] Подключение предкомпилированных заголовков движка для ускорения сборки.
#include "../idlib/precompiled.h"
// [EN] Stop precompiled header inclusion: the remaining includes are parsed normally. / [RU] Остановка включения предкомпилированного заголовка: остальные include разбираются обычно.
#pragma hdrstop

// [EN] Include GUI window declarations (idWindow, drawWin_t, idWindow event/script hooks). / [RU] Подключение объявлений окна GUI (idWindow, drawWin_t, скриптовые хуки idWindow).
#include "Window.h"
// [EN] Include GUI variable classes used by script parameters (idWinVar, idWinStr, idWinVec4, idWinRectangle, idWinFloat...). / [RU] Подключение классов переменных GUI, используемых параметрами скриптов (idWinVar, idWinStr, idWinVec4, idWinRectangle, idWinFloat...).
#include "Winvar.h"
// [EN] Include declarations of idGuiScript and idGuiScriptList implemented in this file. / [RU] Подключение объявлений idGuiScript и idGuiScriptList, реализуемых в этом файле.
#include "GuiScript.h"
// [EN] Include local user interface class: GUI desktop, time and global session used below. / [RU] Подключение класса локального интерфейса: рабочий стол GUI, время и глобальная сессия, используемые ниже.
#include "UserInterfaceLocal.h"


/*
====================
Script_Set
[EN] GUI script command "set": assigns the value of the second parameter to
     the GUI variable named by the first parameter. Special case: when the
     target name is "cmd", the second parameter is treated as a command line
     and appended to the window's pending command buffer; extra parameters
     (from the third on) are appended to it as quoted arguments. Menus use
     "set" to change GUI variables and to queue console/game commands (start
     map, change settings, quit, play sounds), so this handler is the main
     bridge from interface clicks to game actions. Ordinary assignments only
     affect what the player sees in the menu/HUD.
[RU] Команда скрипта GUI "set": присваивает значение второго параметра
     переменной GUI, имя которой задано первым параметром. Особый случай: если
     имя цели — "cmd", второй параметр считается строкой команды и добавляется
     в буфер отложенных команд окна; дополнительные параметры (начиная с
     третьего) дописываются к ней как аргументы в кавычках. Через "set" меню
     меняют переменные GUI и ставят консольные/игровые команды (запуск карты,
     смена настроек, выход, звуки), поэтому это главный мост от кликов по
     интерфейсу к действиям игры. Обычное присваивание влияет только на то, что
     игрок видит в меню/HUD.
@param window [EN] Window whose script event triggered the command / [RU] Окно, чьё событие скрипта вызвало команду
@param src [EN] Parameter slots: [0] target variable name or "cmd", [1] value or command text, [2..] extra command arguments / [RU] Слоты параметров: [0] имя целевой переменной или "cmd", [1] значение или текст команды, [2..] доп. аргументы команды
====================
*/
/*
=========================
Script_Set
=========================
*/
void Script_Set(idWindow *window, idList<idGSWinVar> *src) {
	// [EN] key is declared by the original code but never used; val accumulates the command line in the "cmd" case. / [RU] key объявлен в оригинале, но не используется; val накапливает строку команды в случае "cmd".
	idStr key, val;
	// [EN] First parameter viewed as a string GUI variable (potential assignment target). / [RU] Первый параметр как строковая переменная GUI (потенциальная цель присваивания).
	idWinStr *dest = dynamic_cast<idWinStr*>((*src)[0].var);
	// [EN] The special "cmd" handling below applies only when the target is a string variable. / [RU] Особый разбор "cmd" ниже применяется, только если цель — строковая переменная.
	if (dest) {
		// [EN] Case-insensitive check for the special pseudo-variable name "cmd". / [RU] Проверка без учёта регистра особого имени псевдопеременной "cmd".
		if (idStr::Icmp(*dest, "cmd") == 0) {
			// [EN] Second parameter holds the command text itself. / [RU] Второй параметр содержит сам текст команды.
			dest = dynamic_cast<idWinStr*>((*src)[1].var);
			// [EN] Total number of parameters in this script statement. / [RU] Общее число параметров в этом операторе скрипта.
			int parmCount = src->Num();
			// [EN] More than two parameters: build 'command "arg1" "arg2"...'; otherwise pass the command text unchanged. / [RU] Больше двух параметров: собрать 'команда "арг1" "арг2"...'; иначе передать текст команды без изменений.
			if (parmCount > 2) {
				// [EN] Start the assembled command line with the command text from parameter 1. / [RU] Начать собранную строку команды с текста команды из параметра 1.
				val = dest->c_str();
				// [EN] Extra arguments start at parameter index 2 (the third parameter). / [RU] Дополнительные аргументы начинаются с индекса 2 (третий параметр).
				int i = 2;
				// [EN] Append every remaining parameter as a quoted argument. / [RU] Добавить каждый оставшийся параметр как аргумент в кавычках.
				while (i < parmCount) {
					// [EN] Append a separating space and the opening quote. / [RU] Добавить разделяющий пробел и открывающую кавычку.
					val += " \"";
					// [EN] Append the argument value as text. / [RU] Добавить значение аргумента как текст.
					val += (*src)[i].var->c_str();
					// [EN] Close the quoted argument. / [RU] Закрыть кавычку аргумента.
					val += "\"";
					// [EN] Move to the next extra parameter. / [RU] Перейти к следующему дополнительному параметру.
					i++;
				}
				// [EN] Queue the assembled command line into the window's pending command buffer. / [RU] Поставить собранную строку команды в буфер отложенных команд окна.
				window->AddCommand(val);
			} else {
				// [EN] Single-text command: queue it without extra quoted arguments. / [RU] Команда без доп. аргументов: поставить её без дополнительных кавычек.
				window->AddCommand(*dest);
			}
			// [EN] The "cmd" case is fully handled: do not perform a normal assignment. / [RU] Случай "cmd" полностью обработан: обычное присваивание не выполняется.
			return;
		}
	}
	// [EN] Ordinary assignment: copy the second parameter's text into the target GUI variable (the variable parses it into its own type). / [RU] Обычное присваивание: скопировать текст второго параметра в целевую переменную GUI (переменная сама разбирает его под свой тип).
	(*src)[0].var->Set((*src)[1].var->c_str());
	// [EN] Exclude the variable from GUI expression-register evaluation so the assigned value is not overwritten by expressions. / [RU] Исключить переменную из вычисления регистров выражений GUI, чтобы присвоенное значение не перезаписывалось выражениями.
	(*src)[0].var->SetEval(false);
}

/*
====================
Script_SetFocus
[EN] GUI script command "setFocus": finds the window named by the first
     parameter (searching from the GUI desktop) and gives it keyboard focus.
     Menus/HUD use it so the player can immediately type into an edit box or
     navigate a list after an event. Only affects interface input routing, not
     the 3D world.
[RU] Команда скрипта GUI "setFocus": находит окно с именем из первого
     параметра (поиск от рабочего стола GUI) и передаёт ему фокус клавиатуры.
     Меню/HUD используют её, чтобы игрок сразу мог печатать в поле ввода или
     управлять списком после события. Влияет только на маршрутизацию ввода в
     интерфейсе, не на 3D-мир.
@param window [EN] Window whose script triggered the command / [RU] Окно, чей скрипт вызвал команду
@param src [EN] Parameter slots: [0] name of the window to focus / [RU] Слоты параметров: [0] имя окна, получающего фокус
====================
*/
/*
=========================
Script_SetFocus
=========================
*/
void Script_SetFocus(idWindow *window, idList<idGSWinVar> *src) {
	// [EN] First parameter as text: target window name. / [RU] Первый параметр как текст: имя целевого окна.
	idWinStr *parm = dynamic_cast<idWinStr*>((*src)[0].var);
	if (parm) {
		// [EN] Look up the child window by name in the GUI desktop hierarchy. / [RU] Найти дочернее окно по имени в иерархии рабочего стола GUI.
		drawWin_t *win = window->GetGui()->GetDesktop()->FindChildByName(*parm);
		// [EN] Only full idWindow objects can take focus (not simple draw-only windows). / [RU] Фокус можно передать только полноценным idWindow (не простым рисуемым окнам).
		if (win && win->win) {
			// [EN] Transfer keyboard focus to the found window. / [RU] Передать фокус клавиатуры найденному окну.
			window->SetFocus(win->win);
		}
	}
}

/*
====================
Script_ShowCursor
[EN] GUI script command "showCursor": parses the first parameter with atoi;
     a non-zero value clears the desktop's WIN_NOCURSOR flag so the mouse
     pointer is drawn, zero sets the flag to hide it. Controls whether the
     player sees the pointer in menus/HUD and therefore how menus are operated.
[RU] Команда скрипта GUI "showCursor": разбирает первый параметр через atoi;
     ненулевое значение снимает флаг WIN_NOCURSOR рабочего стола, и указатель
     мыши рисуется; ноль устанавливает флаг и прячет указатель. Определяет,
     видит ли игрок курсор в меню/HUD, и как меню управляются мышью.
@param window [EN] Window whose script triggered the command / [RU] Окно, чей скрипт вызвал команду
@param src [EN] Parameter slots: [0] numeric/text cursor visibility ("1"/"0") / [RU] Слоты параметров: [0] числовая/текстовая видимость курсора ("1"/"0")
====================
*/
/*
=========================
Script_ShowCursor
=========================
*/
void Script_ShowCursor(idWindow *window, idList<idGSWinVar> *src) {
	// [EN] Cursor visibility value supplied as text. / [RU] Значение видимости курсора, переданное текстом.
	idWinStr *parm = dynamic_cast<idWinStr*>((*src)[0].var);
	if ( parm ) {
		// [EN] Non-zero text value means show the cursor. / [RU] Ненулевое текстовое значение означает показать курсор.
		if ( atoi( *parm ) ) {
			// [EN] Clear "no cursor" on the desktop so the mouse pointer is drawn. / [RU] Снять «нет курсора» с рабочего стола, чтобы указатель мыши рисовался.
			window->GetGui()->GetDesktop()->ClearFlag( WIN_NOCURSOR );
		} else {
			// [EN] Set "no cursor" on the desktop to hide the mouse pointer. / [RU] Установить «нет курсора» на рабочем столе, чтобы скрыть указатель мыши.
			window->GetGui()->GetDesktop()->SetFlag( WIN_NOCURSOR );
		}
	}
}

/*
====================
Script_RunScript

[EN] GUI script command "runScript": appends " ; runScript <name>" to the
     window's pending command string, so the named GUI script list is queued
     after the commands already collected. Order matters: as the original
     comment notes, run scripts must come after all "set cmd" assignments so
     target variables/commands are ready. Used for chained menu/HUD actions.
[RU] Команда скрипта GUI "runScript": дописывает " ; runScript <имя>" в строку
     отложенных команд окна, ставя именованный список скриптов GUI в очередь
     после уже собранных команд. Порядок важен: как отмечает оригинальный
     комментарий, runScript должен идти после всех "set cmd", чтобы целевые
     переменные/команды уже были готовы. Служит для цепочек действий меню/HUD.
@param window [EN] Window whose script triggered the command / [RU] Окно, чей скрипт вызвал команду
@param src [EN] Parameter slots: [0] name of the GUI script list to run / [RU] Слоты параметров: [0] имя списка скриптов GUI для запуска
====================
*/
/*
=========================
Script_RunScript

 run scripts must come after any set cmd set's in the script
=========================
*/
void Script_RunScript(idWindow *window, idList<idGSWinVar> *src) {
	// [EN] Target script name from the first parameter. / [RU] Имя целевого скрипта из первого параметра.
	idWinStr *parm = dynamic_cast<idWinStr*>((*src)[0].var);
	if (parm) {
	// [EN] Start from the window's already queued command string. / [RU] Начать с уже накопленной строки команд окна.
		idStr str = window->cmd;
	// [EN] Append a command separator and the runScript command name. / [RU] Дописать разделитель команд и имя команды runScript.
		str += " ; runScript ";
	// [EN] Append the name of the script list to run. / [RU] Дописать имя запускаемого списка скриптов.
		str += parm->c_str();
	// [EN] Store the updated command sequence back into the window. / [RU] Сохранить обновлённую последовательность команд обратно в окно.
		window->cmd = str;
	}
}

/*
====================
Script_LocalSound
[EN] GUI script command "localSound": immediately plays the sound shader named
     by the first parameter as a non-positional UI sound through the global
     sound system. Gives menus, HUD and PDA audible feedback (clicks, beeps,
     alerts) to the player without creating 3D world sound sources.
[RU] Команда скрипта GUI "localSound": сразу проигрывает звуковой шейдер из
     первого параметра как непозиционный звук интерфейса через глобальную
     звуковую систему. Даёт меню, HUD и PDA звуковую обратную связь (клики,
     писк, оповещения) игроку, не создавая 3D-источников в мире.
@param window [EN] Window whose script triggered the command / [RU] Окно, чей скрипт вызвал команду
@param src [EN] Parameter slots: [0] sound shader name / [RU] Слоты параметров: [0] имя звукового шейдера
====================
*/
/*
=========================
Script_LocalSound
=========================
*/
void Script_LocalSound(idWindow *window, idList<idGSWinVar> *src) {
	// [EN] Sound shader name from the first parameter. / [RU] Имя звукового шейдера из первого параметра.
	idWinStr *parm = dynamic_cast<idWinStr*>((*src)[0].var);
	if (parm) {
		// [EN] Play the sound directly through the sound world (local/UI playback, not positioned in 3D). / [RU] Проиграть звук напрямую через звуковой мир (локальное/UI воспроизведение, без позиции в 3D).
		session->sw->PlayShaderDirectly(*parm);
	}
}

/*
====================
Script_EvalRegs
[EN] GUI script command "evalRegs": forces the window to evaluate all of its
     expression registers right now (EvalRegs(-1, true) with force=true),
     updating values computed by GUI expressions (showif, visible, transitions
     etc.) so the interface reacts within the same script run. Affects only
     what the player sees in the GUI.
[RU] Команда скрипта GUI "evalRegs": принудительно пересчитывает все регистры
     выражений окна прямо сейчас (EvalRegs(-1, true), force=true), обновляя
     значения выражений GUI (showif, visible, переходы и т.п.), чтобы интерфейс
     отреагировал в рамках того же запуска скрипта. Влияет только на то, что
     игрок видит в GUI.
@param window [EN] Window whose script triggered the command / [RU] Окно, чей скрипт вызвал команду
@param src [EN] Parameter slots (unused) / [RU] Слоты параметров (не используются)
====================
*/
/*
=========================
Script_EvalRegs
=========================
*/
void Script_EvalRegs(idWindow *window, idList<idGSWinVar> *src) {
	// [EN] Evaluate every expression register of the window and force recalculation (test = -1, force = true). / [RU] Вычислить все регистры выражений окна с принудительным пересчётом (test = -1, force = true).
	window->EvalRegs(-1, true);
}

/*
====================
Script_EndGame
[EN] GUI script command "endGame": marks the campaign as finished by setting
     the "g_nightmare" cvar to true and queues the console command "disconnect"
     at the end of the current command buffer, which tears down the running
     game and returns to the main menu. This is the end-of-game action invoked
     by the final GUI/cinematic; assigning g_nightmare is an original quirk of
     the handler.
[RU] Команда скрипта GUI "endGame": помечает кампанию как завершённую, выставляя
     cvar "g_nightmare" в true, и ставит в конец буфера команду "disconnect",
     которая завершает текущую игру и возвращает в главное меню. Это действие
     конца игры, вызываемое финальным GUI/роликом; присваивание g_nightmare —
     оригинальная особенность обработчика.
@param window [EN] Window whose script triggered the command (unused) / [RU] Окно, чей скрипт вызвал команду (не используется)
@param src [EN] Parameter slots (unused) / [RU] Слоты параметров (не используются)
====================
*/
/*
=========================
Script_EndGame
=========================
*/
void Script_EndGame( idWindow *window, idList<idGSWinVar> *src ) {
	// [EN] Original side effect: enable the g_nightmare cvar. / [RU] Оригинальный побочный эффект: включить cvar g_nightmare.
	cvarSystem->SetCVarBool( "g_nightmare", true );
	// [EN] Queue "disconnect" after already buffered commands to leave the game session. / [RU] Поставить "disconnect" после уже буферизованных команд, чтобы выйти из игровой сессии.
	cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "disconnect\n" );
}

/*
====================
Script_ResetTime
[EN] GUI script command "resetTime": restarts the window timeline (time is
     given in milliseconds) and re-arms timeline events at or after that time.
     With one parameter the time applies to the calling window; with two, the
     first parameter is the name of another window found on the desktop and
     the second is the time. After resetting it forces expression register
     evaluation. Menus/HUD use it to replay scripted animations/timed events.
[RU] Команда скрипта GUI "resetTime": перезапускает таймлайн окна (время задаётся
     в миллисекундах) и заново включает события таймлайна с этого времени.
     С одним параметром время применяется к вызывающему окну; с двумя — первый
     параметр это имя другого окна на рабочем столе, второй — время. После
     сброса принудительно пересчитываются регистры выражений. Меню/HUD используют
     её для повтора анимаций и событий по таймлайну.
@param window [EN] Window whose script triggered the command / [RU] Окно, чей скрипт вызвал команду
@param src [EN] Parameter slots: [0] time in ms, or [0] target window name + [1] time in ms / [RU] Слоты параметров: [0] время в мс, либо [0] имя целевого окна + [1] время в мс
====================
*/
/*
=========================
Script_ResetTime
=========================
*/
void Script_ResetTime(idWindow *window, idList<idGSWinVar> *src) {
	// [EN] First parameter: either the time value or the target window name. / [RU] Первый параметр: либо значение времени, либо имя целевого окна.
	idWinStr *parm = dynamic_cast<idWinStr*>((*src)[0].var);
	// [EN] Optional target window found on the desktop; NULL means reset the calling window itself. / [RU] Необязательное целевое окно с рабочего стола; NULL — сбросить само вызывающее окно.
	drawWin_t *win = NULL;
	// [EN] Two parameters: parameter 0 is the window name, parameter 1 becomes the time text. / [RU] Два параметра: параметр 0 — имя окна, параметр 1 становится текстом времени.
	if (parm && src->Num() > 1) {
		win = window->GetGui()->GetDesktop()->FindChildByName(*parm);
		parm = dynamic_cast<idWinStr*>((*src)[1].var);
	}
	if (win && win->win) {
		// [EN] Reset the found window's timeline to the given time in ms. / [RU] Сбросить таймлайн найденного окна на заданное время в мс.
		win->win->ResetTime(atoi(*parm));
		// [EN] Recompute all expression registers of that window. / [RU] Пересчитать все регистры выражений того окна.
		win->win->EvalRegs(-1, true);
	// [EN] Single-parameter form (or window not found): reset the calling window. / [RU] Форма с одним параметром (или окно не найдено): сбросить вызывающее окно.
	} else {
		// [EN] Reset the calling window's timeline to the given time in ms. / [RU] Сбросить таймлайн вызывающего окна на заданное время в мс.
		window->ResetTime(atoi(*parm));
		// [EN] Recompute the calling window's expression registers. / [RU] Пересчитать регистры выражений вызывающего окна.
		window->EvalRegs(-1, true);
	}
}

/*
====================
Script_ResetCinematics
[EN] GUI script command "resetCinematics": resets the cinematic playback time
     of the window's background material (if any) to the current GUI time,
     restarting background video/roq animations. Affects what the player sees
     in menu/HUD backgrounds.
[RU] Команда скрипта GUI "resetCinematics": сбрасывает время кинематографического
     воспроизведения фонового материала окна (если он есть) на текущее время
     GUI, перезапуская фоновые видео/roq-анимации. Влияет на то, что игрок видит
     в фонах меню/HUD.
@param window [EN] Window whose script triggered the command / [RU] Окно, чей скрипт вызвал команду
@param src [EN] Parameter slots (unused) / [RU] Слоты параметров (не используются)
====================
*/
/*
=========================
Script_ResetCinematics
=========================
*/
void Script_ResetCinematics(idWindow *window, idList<idGSWinVar> *src) {
	// [EN] Restart the cinematic background of this window at the current GUI time. / [RU] Перезапустить кинематографический фон этого окна с текущего времени GUI.
	window->ResetCinematics();
}

/*
====================
Script_Transition
[EN] GUI script command "transition": registers and starts an animated
     interpolation of a GUI variable (vec4, rectangle or float) from one value
     to another over a number of milliseconds, optionally with acceleration and
     deceleration time factors. Fade/slide/scale effects the player sees in
     menus and HUD are driven by this command; the destination variable is
     switched to non-eval mode so expressions do not fight the animation.
[RU] Команда скрипта GUI "transition": регистрирует и запускает анимационную
     интерполяцию переменной GUI (vec4, прямоугольник или float) от одного
     значения к другому за заданное число миллисекунд, при желании с
     коэффициентами времени ускорения и торможения. Эффекты затухания/сдвига/
     масштаба, которые игрок видит в меню и HUD, управляются этой командой;
     целевая переменная переводится в режим без eval, чтобы выражения не мешали
     анимации.
@param window [EN] Window whose script triggered the command / [RU] Окно, чей скрипт вызвал команду
@param src [EN] Parameters: [0] target var, [1] from vec4, [2] to vec4, [3] time in ms, optional [4] accel, [5] decel / [RU] Параметры: [0] целевая переменная, [1] откуда vec4, [2] куда vec4, [3] время в мс, необязательно [4] ускорение, [5] торможение
====================
*/
/*
=========================
Script_Transition
=========================
*/
void Script_Transition(idWindow *window, idList<idGSWinVar> *src) {
	// transitions always affect rect or vec4 vars
	// [EN] Need at least target, from, to and time parameters. / [RU] Нужны как минимум цель, откуда, куда и время.
	if (src->Num() >= 4) {
		// [EN] Target may be a rectangle variable (x, y, width, height). / [RU] Цель может быть переменной-прямоугольником (x, y, ширина, высота).
		idWinRectangle *rect = NULL;
		// [EN] Target may be a vec4 variable (color, vector, etc.). / [RU] Цель может быть переменной vec4 (цвет, вектор и т.п.).
		idWinVec4 *vec4 = dynamic_cast<idWinVec4*>((*src)[0].var);
		//
		// [EN] Added float target: allows animating single scalar GUI variables. / [RU] Добавлена цель типа float: позволяет анимировать одиночные скалярные переменные GUI.
		//  added float variable
		idWinFloat* val = NULL;
		//
		// [EN] If the target is not a vec4, try the rectangle type. / [RU] Если цель не vec4, пробуем тип прямоугольника.
		if (vec4 == NULL) {
			rect = dynamic_cast<idWinRectangle*>((*src)[0].var);
			//
			//  added float variable
			// [EN] If not a rectangle either, try the float type. / [RU] Если и не прямоугольник, пробуем тип float.
			if ( NULL == rect ) {
				val = dynamic_cast<idWinFloat*>((*src)[0].var);
			}
			//
		}
		// [EN] Second parameter: starting vec4 value. / [RU] Второй параметр: начальное значение vec4.
		idWinVec4 *from = dynamic_cast<idWinVec4*>((*src)[1].var);
		// [EN] Third parameter: ending vec4 value. / [RU] Третий параметр: конечное значение vec4.
		idWinVec4 *to = dynamic_cast<idWinVec4*>((*src)[2].var);
		// [EN] Fourth parameter: transition duration as text (ms). / [RU] Четвёртый параметр: длительность перехода текстом (мс).
		idWinStr *timeStr = dynamic_cast<idWinStr*>((*src)[3].var);
		//
		//  added float variable
		// [EN] Reject the command if any required parameter has the wrong type. / [RU] Отклонить команду, если обязательный параметр имеет неверный тип.
		if (!((vec4 || rect || val) && from && to && timeStr)) {
			//
			// [EN] Report the malformed transition with GUI source file and window name. / [RU] Сообщить о некорректном переходе с именем файла GUI и окна.
			common->Warning("Bad transition in gui %s in window %s\n", window->GetGui()->GetSourceFile(), window->GetName());
			return;
		}
		// [EN] Convert time text to milliseconds. / [RU] Преобразовать текст времени в миллисекунды.
		int time = atoi(*timeStr);
		// [EN] Acceleration time factor (fraction of the total duration); 0 by default. / [RU] Коэффициент времени ускорения (доля общей длительности); по умолчанию 0.
		float ac = 0.0f;
		// [EN] Deceleration time factor (fraction of the total duration); 0 by default. / [RU] Коэффициент времени торможения (доля общей длительности); по умолчанию 0.
		float dc = 0.0f;
		// [EN] Optional acceleration/deceleration parameters are present. / [RU] Присутствуют необязательные параметры ускорения/торможения.
		if (src->Num() > 4) {
			// [EN] Parameter 4 as text: acceleration factor. / [RU] Параметр 4 как текст: коэффициент ускорения.
			idWinStr *acv = dynamic_cast<idWinStr*>((*src)[4].var);
			// [EN] Parameter 5 as text: deceleration factor. Note: the original reads slot 5 whenever Num() > 4, so with exactly 5 parameters it reads past the list; kept as-is. / [RU] Параметр 5 как текст: коэффициент торможения. Примечание: оригинал читает слот 5 при Num() > 4, поэтому при ровно 5 параметрах обращается за границу списка; оставлено как есть.
			idWinStr *dcv = dynamic_cast<idWinStr*>((*src)[5].var);
			// [EN] Both factors must be non-NULL in debug builds. / [RU] В debug-сборках оба коэффициента должны быть не NULL.
			assert(acv && dcv);
			// [EN] Parse acceleration factor from text. / [RU] Разобрать коэффициент ускорения из текста.
			ac = atof(*acv);
			// [EN] Parse deceleration factor from text. / [RU] Разобрать коэффициент торможения из текста.
			dc = atof(*dcv);
		}

		// [EN] vec4 target: register the transition on the vec4 variable. / [RU] Цель vec4: зарегистрировать переход на переменной vec4.
		if (vec4) {
			// [EN] Exclude the animated variable from expression evaluation while it changes. / [RU] Исключить анимируемую переменную из вычисления выражений, пока она меняется.
			vec4->SetEval(false);
			// [EN] Add interpolation from 'from' to 'to' over time with accel/decel factors. / [RU] Добавить интерполяцию из 'from' в 'to' за time с коэффициентами ускорения/торможения.
			window->AddTransition(vec4, *from, *to, time, ac, dc);
			//
			//  added float variable
		// [EN] float target: added scalar variant. / [RU] Цель float: добавленный скалярный вариант.
		} else if ( val ) {
			// [EN] Disable expression eval for the float variable. / [RU] Отключить eval выражения для float-переменной.
			val->SetEval ( false );
			// [EN] Register the scalar transition (values are passed as vec4). / [RU] Зарегистрировать скалярный переход (значения передаются как vec4).
			window->AddTransition(val, *from, *to, time, ac, dc);
			//
		// [EN] Otherwise animate the rectangle variable. / [RU] Иначе анимировать переменную-прямоугольник.
		} else {
			// [EN] Disable expression eval for the rectangle variable. / [RU] Отключить eval выражения для прямоугольника.
			rect->SetEval(false);
			// [EN] Register the rectangle transition. / [RU] Зарегистрировать переход прямоугольника.
			window->AddTransition(rect, *from, *to, time, ac, dc);
		}
		// [EN] Mark the window as being in transition so it interpolates every frame. / [RU] Пометить окно как находящееся в переходе, чтобы оно интерполировалось каждый кадр.
		window->StartTransition();
	}
}

/*
====================
guiCommandDef_t
[EN] Table entry describing one GUI script command: its textual name, the C++
     handler function that implements it, and how many parameters it accepts.
     The parser uses these limits to validate .gui scripts; a wrong parameter
     count is reported as a GUI parse error. Changing the table changes which
     commands menus and HUD can run.
[RU] Запись таблицы, описывающая одну команду скрипта GUI: текстовое имя,
     C++-обработчик, который её реализует, и допустимое число параметров. Парсер
     проверяет по этим границам .gui-скрипты; неверное количество параметров
     считается ошибкой разбора GUI. Изменение таблицы меняет набор команд,
     доступных меню и HUD.
====================
*/
typedef struct {
	// [EN] Command name as written in .gui files (matched case-insensitively). / [RU] Имя команды, как оно пишется в .gui-файлах (сравнение без учёта регистра).
	const char *name;
	// [EN] Handler function called when the command executes. / [RU] Функция-обработчик, вызываемая при выполнении команды.
	void (*handler) (idWindow *window, idList<idGSWinVar> *src);
	// [EN] Minimum allowed number of parameters. / [RU] Минимально допустимое число параметров.
	int mMinParms;
	// [EN] Maximum allowed number of parameters. / [RU] Максимально допустимое число параметров.
	int mMaxParms;
} guiCommandDef_t;

/*
====================
commandList
[EN] Global registry of all built-in GUI script commands. Every ".gui" script
     call is matched against this table by name; the entry also enforces the
     allowed parameter count. Adding or removing an entry changes which
     commands menus and HUD can execute.
[RU] Глобальный реестр всех встроенных команд скриптов GUI. Каждый вызов в
     ".gui"-скрипте сопоставляется с этой таблицей по имени; запись также
     задаёт допустимое число параметров. Добавление или удаление записи меняет
     набор команд, доступных меню и HUD.
====================
*/
guiCommandDef_t commandList[] = {
	// [EN] "set" (2..999 params): assign a GUI variable; "set cmd ..." queues a window command. / [RU] "set" (2..999 параметров): присвоить переменную GUI; "set cmd ..." ставит команду окна в очередь.
	{ "set", Script_Set, 2, 999 },
	// [EN] "setFocus" (1 param): give keyboard focus to the named window. / [RU] "setFocus" (1 параметр): передать фокус клавиатуры окну с указанным именем.
	{ "setFocus", Script_SetFocus, 1, 1 },
	// [EN] "endGame" (no params): set g_nightmare and queue "disconnect" to leave the game. / [RU] "endGame" (без параметров): выставить g_nightmare и поставить "disconnect" для выхода из игры.
	{ "endGame", Script_EndGame, 0, 0 },
	// [EN] "resetTime" (0..2 params): reset window timeline to time in ms (optionally another window). / [RU] "resetTime" (0..2 параметра): сбросить таймлайн окна на время в мс (при желании другого окна).
	{ "resetTime", Script_ResetTime, 0, 2 },
	// [EN] "showCursor" (1 param): show (non-zero) or hide (zero) the GUI mouse cursor. / [RU] "showCursor" (1 параметр): показать (не ноль) или скрыть (ноль) курсор мыши GUI.
	{ "showCursor", Script_ShowCursor, 1, 1 },
	// [EN] "resetCinematics" (0..2 params; handler ignores them): restart the window's cinematic background. / [RU] "resetCinematics" (0..2 параметра; обработчик их игнорирует): перезапустить кинематографический фон окна.
	{ "resetCinematics", Script_ResetCinematics, 0, 2 },
	// [EN] "transition" (4..6 params): animate a GUI variable from one value to another. / [RU] "transition" (4..6 параметров): анимировать переменную GUI от одного значения к другому.
	{ "transition", Script_Transition, 4, 6 },
	// [EN] "localSound" (1 param): play a UI sound shader immediately. / [RU] "localSound" (1 параметр): сразу проиграть звуковой шейдер интерфейса.
	{ "localSound", Script_LocalSound, 1, 1 },
	// [EN] "runScript" (1 param): queue another named GUI script list after current commands. / [RU] "runScript" (1 параметр): поставить в очередь другой именованный список скриптов GUI после текущих команд.
	{ "runScript", Script_RunScript, 1, 1 },
	// [EN] "evalRegs" (no params): force evaluation of all expression registers of the window. / [RU] "evalRegs" (без параметров): принудительно пересчитать все регистры выражений окна.
	{ "evalRegs", Script_EvalRegs, 0, 0 }
};

// [EN] Total number of commands in commandList (computed at compile time from the array size). / [RU] Общее число команд в commandList (вычисляется при компиляции из размера массива).
int	scriptCommandCount = sizeof(commandList) / sizeof(guiCommandDef_t);


/*
====================
idGuiScript::idGuiScript
[EN] Constructs an empty GUI script statement: no if/else sub-lists, no
     condition register (-1 means "always run"), no handler and an empty
     parameter list whose storage grows in steps of 2. Parse() fills the
     handler and parameters later; until executed the statement does not affect
     menus/HUD.
[RU] Создаёт пустой оператор скрипта GUI: нет вложенных списков if/else, нет
     регистра-условия (-1 значит «выполнять всегда»), нет обработчика и пустой
     список параметров с шагом роста 2. Parse() позже заполняет обработчик и
     параметры; до выполнения оператор никак не влияет на меню/HUD.
====================
*/
/*
=========================
idGuiScript::idGuiScript
=========================
*/
idGuiScript::idGuiScript() {
	// [EN] No then-branch yet. / [RU] Ветки then пока нет.
	ifList = NULL;
	// [EN] No else-branch yet. / [RU] Ветки else пока нет.
	elseList = NULL;
	// [EN] -1 = no condition: the statement always runs. / [RU] -1 = условия нет: оператор выполняется всегда.
	conditionReg = -1;
	// [EN] Handler is resolved later by Parse from the command table. / [RU] Обработчик определяется позже в Parse по таблице команд.
	handler = NULL;
	// [EN] Parameter list grows two slots at a time (minimal allocation for short commands). / [RU] Список параметров растёт по два слота (минимум выделений для коротких команд).
	parms.SetGranularity( 2 );
}

/*
====================
idGuiScript::~idGuiScript
[EN] Destroys the script statement: deletes nested if/else lists and every
     parameter variable owned by its slot (temporary idWinStr/idWinVec4 created
     during parsing/fixup). Shared window variables (own == false) are not
     freed here. Prevents memory leaks when GUI/menu state is reloaded.
[RU] Уничтожает оператор скрипта: удаляет вложенные списки if/else и каждую
     переменную-параметр, принадлежащую слоту (временные idWinStr/idWinVec4,
     созданные при разборе/привязке). Общие переменные окна (own == false) здесь
     не освобождаются. Предотвращает утечки памяти при перезагрузке GUI/меню.
====================
*/
/*
=========================
idGuiScript::~idGuiScript
=========================
*/
idGuiScript::~idGuiScript() {
	// [EN] Free the nested then-branch list (if any). / [RU] Освободить вложенный список ветки then (если есть).
	delete ifList;
	// [EN] Free the nested else-branch list (if any). / [RU] Освободить вложенный список ветки else (если есть).
	delete elseList;
	// [EN] Number of parameter slots. / [RU] Число слотов параметров.
	int c = parms.Num();
	// [EN] Walk every slot and release only variables owned by it. / [RU] Пройти по слотам и освободить только принадлежащие им переменные.
	for ( int i = 0; i < c; i++ ) {
		// [EN] Owned variables were created by the parser/fixup and are not shared with the window. / [RU] Принадлежащие слоту переменные созданы парсером/привязкой и не являются общими с окном.
		if ( parms[i].own ) {
			delete parms[i].var;
		}
	}
}

/*
====================
idGuiScript::WriteToSaveGame
[EN] Serializes the mutable runtime part of the script statement into a
     savegame: nested if/else lists, the condition register index and values
     of owned parameter variables. Window-shared variables are saved by the
     window itself, so they are skipped here. Keeps saved GUI/HUD scripts
     behaving the same after loading.
[RU] Записывает изменяемую часть состояния оператора скрипта в сохранение:
     вложенные списки if/else, индекс регистра-условия и значения
     принадлежащих слоту переменных. Общие переменные окна сохраняет само окно,
     поэтому здесь они пропускаются. Благодаря этому сохранённые скрипты
     GUI/HUD работают после загрузки так же.
@param savefile [EN] Open save file for writing / [RU] Открытый файл сохранения для записи
====================
*/
/*
=========================
idGuiScript::WriteToSaveGame
=========================
*/
void idGuiScript::WriteToSaveGame( idFile *savefile ) {
	// [EN] Loop counter over parameter slots. / [RU] Счётчик цикла по слотам параметров.
	int i;

	// [EN] Save the nested then-branch if present. / [RU] Сохранить вложенную ветку then, если она есть.
	if ( ifList ) {
		ifList->WriteToSaveGame( savefile );
	}
	// [EN] Save the nested else-branch if present. / [RU] Сохранить вложенную ветку else, если она есть.
	if ( elseList ) {
		elseList->WriteToSaveGame( savefile );
	}

	// [EN] Save the condition register index (-1 = unconditional statement). / [RU] Сохранить индекс регистра-условия (-1 = безусловный оператор).
	savefile->Write( &conditionReg, sizeof( conditionReg ) );

	// [EN] Save values of owned (non-shared) parameter variables. / [RU] Сохранить значения принадлежащих слоту (не общих) переменных.
	for ( i = 0; i < parms.Num(); i++ ) {
		// [EN] Shared window variables are serialized by their owning window, not here. / [RU] Общие переменные окна сериализуются их окном-владельцем, а не здесь.
		if ( parms[i].own ) {
			parms[i].var->WriteToSaveGame( savefile );
		}
	}
}

/*
====================
idGuiScript::ReadFromSaveGame
[EN] Restores the runtime state written by WriteToSaveGame in the same order:
     nested if/else lists, condition register and owned parameter values. After
     loading, menu/HUD events use the saved script state instead of defaults.
[RU] Восстанавливает состояние, записанное WriteToSaveGame, в том же порядке:
     вложенные списки if/else, регистр-условие и значения принадлежащих слоту
     параметров. После загрузки события меню/HUD используют сохранённое
     состояние скриптов, а не значения по умолчанию.
@param savefile [EN] Open save file for reading / [RU] Открытый файл сохранения для чтения
====================
*/
/*
=========================
idGuiScript::ReadFromSaveGame
=========================
*/
void idGuiScript::ReadFromSaveGame( idFile *savefile ) {
	// [EN] Loop counter over parameter slots. / [RU] Счётчик цикла по слотам параметров.
	int i;

	// [EN] Restore nested then-branch state if present. / [RU] Восстановить состояние ветки then, если она есть.
	if ( ifList ) {
		ifList->ReadFromSaveGame( savefile );
	}
	// [EN] Restore nested else-branch state if present. / [RU] Восстановить состояние ветки else, если она есть.
	if ( elseList ) {
		elseList->ReadFromSaveGame( savefile );
	}

	// [EN] Restore the condition register index. / [RU] Восстановить индекс регистра-условия.
	savefile->Read( &conditionReg, sizeof( conditionReg ) );

	// [EN] Restore owned parameter variable values. / [RU] Восстановить значения принадлежащих слоту переменных.
	for ( i = 0; i < parms.Num(); i++ ) {
		// [EN] Shared variables are restored by their window. / [RU] Общие переменные восстанавливаются их окном.
		if ( parms[i].own ) {
			parms[i].var->ReadFromSaveGame( savefile );
		}
	}
}

/*
====================
idGuiScript::Parse
[EN] Parses one GUI script command statement from a .gui file: reads the
     command name, looks it up in commandList to choose the handler, then reads
     all tokens until ';' (or stops before '}' and pushes that token back so
     the caller can close the block). Every parameter is initially stored as a
     temporary idWinStr and converted to real GUI variables later by
     FixupParms. Verifies the parameter count against the command definition
     and reports parse errors. Defines what a menu/HUD event will actually do.
[RU] Разбирает один оператор-команду скрипта GUI из .gui-файла: читает имя
     команды, ищет его в commandList для выбора обработчика, затем читает все
     токены до ';' (или останавливается перед '}' и возвращает этот токен
     обратно, чтобы вызывающий закрыл блок). Каждый параметр сначала хранится
     как временная idWinStr и позже превращается в настоящие переменные GUI в
     FixupParms. Проверяет число параметров по описанию команды и сообщает об
     ошибках разбора. Определяет, что именно сделает событие меню/HUD.
@param src [EN] Parser positioned at the script text / [RU] Парсер, установленный на тексте скрипта
@return [EN] true if the statement was parsed (errors reported via src->Error); false on unexpected EOF / [RU] true, если оператор разобран (ошибки сообщаются через src->Error); false при неожиданном конце файла
====================
*/
/*
=========================
idGuiScript::Parse
=========================
*/
bool idGuiScript::Parse(idParser *src) {
	// [EN] Index of the matched command in commandList (function-scope so it can be reused below). / [RU] Индекс найденной команды в commandList (на уровне функции, чтобы использовать ниже).
	int i;

	// first token should be function call
	// then a potentially variable set of parms
	// ended with a ;
	// [EN] Token buffer for the command name and parameter tokens. / [RU] Буфер токена для имени команды и токенов параметров.
	idToken token;
	// [EN] Read the first token: it must be the command name. / [RU] Прочитать первый токен: это должно быть имя команды.
	if ( !src->ReadToken(&token) ) {
		// [EN] File ended before a command: report error and fail. / [RU] Файл закончился до команды: сообщить об ошибке и вернуть false.
		src->Error( "Unexpected end of file" );
		return false;
	}

	// [EN] Start with no handler until the command name is matched. / [RU] Сначала обработчика нет, пока имя команды не сопоставлено.
	handler	= NULL;

	// [EN] Linear search through the command table. / [RU] Линейный поиск по таблице команд.
	for ( i = 0; i < scriptCommandCount ; i++ ) {
		// [EN] Match the token against a known command name (case-insensitive). / [RU] Сравнить токен с известным именем команды (без учёта регистра).
		if ( idStr::Icmp(token, commandList[i].name) == 0 ) {
			// [EN] Remember the handler of the matched command. / [RU] Запомнить обработчик найденной команды.
			handler = commandList[i].handler;
			// [EN] Stop searching on the first match; i remains the command index. / [RU] Остановить поиск на первом совпадении; i остаётся индексом команды.
			break;
		}
	}

	// [EN] Unknown command: report an error (the typo "Uknown" is in the original code). / [RU] Неизвестная команда: сообщить об ошибке (опечатка "Uknown" — в оригинале).
	if (handler == NULL) {
		src->Error("Uknown script call %s", token.c_str());
	}
	// now read parms til ;
	// all parms are read as idWinStr's but will be fixed up later
	// to be proper types
	// [EN] Read parameter tokens until ';' (or stop before '}' and push it back). / [RU] Читать токены параметров до ';' (или остановиться перед '}' и вернуть его назад).
	while (1) {
		// [EN] Unexpected end of file inside the parameter list. / [RU] Неожиданный конец файла внутри списка параметров.
		if ( !src->ReadToken(&token) ) {
			src->Error( "Unexpected end of file" );
			return false;
		}

		// [EN] Semicolon terminates this script statement. / [RU] Точка с запятой завершает этот оператор скрипта.
		if (idStr::Icmp(token, ";") == 0) {
			break;
		}

		// [EN] A closing brace also ends the parameter list; put it back for the block parser. / [RU] Закрывающая скобка тоже завершает список параметров; вернуть её парсеру блока.
		if (idStr::Icmp(token, "}") == 0) {
			src->UnreadToken(&token);
			break;
		}

		// [EN] Create a temporary string variable holding the raw parameter token. / [RU] Создать временную строковую переменную с сырым токеном параметра.
		idWinStr *str = new idWinStr();
		// [EN] Copy the token text into the temporary variable. / [RU] Скопировать текст токена во временную переменную.
		*str = token;
		// [EN] Wrap it into a parameter slot that will own the variable. / [RU] Обернуть её в слот параметра, который будет владеть переменной.
		idGSWinVar wv;
		// [EN] The slot takes ownership and will delete the variable later. / [RU] Слот забирает владение и позже удалит переменную.
		wv.own = true;
		// [EN] Store the variable pointer in the slot. / [RU] Сохранить указатель переменной в слоте.
		wv.var = str;
		// [EN] Append the slot to the script's parameter list. / [RU] Добавить слот в список параметров скрипта.
		parms.Append( wv );
	}

	//
	//  verify min/max params
	// [EN] Check parameter count against the matched command's min/max limits (i still holds the command index). / [RU] Проверить число параметров по границам найденной команды (i всё ещё индекс команды).
	if ( handler && (parms.Num() < commandList[i].mMinParms || parms.Num() > commandList[i].mMaxParms ) ) {
		// [EN] Wrong parameter count: report a GUI parse error naming the command. / [RU] Неверное число параметров: сообщить ошибку разбора GUI с именем команды.
		src->Error("incorrect number of parameters for script %s", commandList[i].name );
	}
	//

	// [EN] Statement parsed successfully. / [RU] Оператор успешно разобран.
	return true;
}

/*
====================
idGuiScriptList::Execute
[EN] Runs every statement in the list in order. For an "if" statement
     (conditionReg >= 0) it evaluates the window's expression register and runs
     the nested then-list when the result is non-zero, or the else-list when it
     is zero; this happens only if the window has expression operations
     (HasOps). After that the statement's own handler runs (if any). This is
     the dispatcher that applies button/menu/HUD actions when an event or
     timeline fires.
[RU] Выполняет все операторы списка по порядку. Для оператора "if"
     (conditionReg >= 0) вычисляет регистр выражений окна и запускает вложенный
     список then при ненулевом результате либо список else при нуле; это
     делается, только если у окна есть выражения (HasOps). После этого
     вызывается собственный обработчик оператора (если он есть). Это диспетчер,
     применяющий действия кнопок/меню/HUD при срабатывании события или
     таймлайна.
@param win [EN] Window that owns the event and provides registers / [RU] Окно-владелец события, предоставляющее регистры
====================
*/
/*
=========================
idGuiScriptList::Execute
=========================
*/
void idGuiScriptList::Execute(idWindow *win) {
	// [EN] Number of statements in the list. / [RU] Число операторов в списке.
	int c = list.Num();
	// [EN] Execute statements in their stored order. / [RU] Выполнять операторы в сохранённом порядке.
	for (int i = 0; i < c; i++) {
		// [EN] Current statement. / [RU] Текущий оператор.
		idGuiScript *gs = list[i];
		// [EN] Statements must never be NULL in the list. / [RU] Операторы в списке никогда не должны быть NULL.
		assert(gs);
		// [EN] Non-negative conditionReg marks an "if" statement. / [RU] Неотрицательный conditionReg помечает оператор "if".
		if (gs->conditionReg >= 0) {
			// [EN] The condition can be evaluated only if the window has expression operations. / [RU] Условие можно вычислить, только если у окна есть операции выражений.
			if (win->HasOps()) {
				// [EN] Evaluate only the register holding the if-condition. / [RU] Вычислить только регистр, хранящий условие if.
				float f = win->EvalRegs(gs->conditionReg);
				// [EN] Non-zero result: run the then-branch. / [RU] Ненулевой результат: выполнить ветку then.
				if (f) {
					// [EN] Run the nested then-list if present. / [RU] Запустить вложенный список then, если он есть.
					if (gs->ifList) {
						// [EN] Execute nested statements through the window (RunScriptList handles NULL). / [RU] Выполнить вложенные операторы через окно (RunScriptList безопасно обрабатывает NULL).
						win->RunScriptList(gs->ifList);
					}
				// [EN] Zero result: run the else-branch if present. / [RU] Нулевой результат: выполнить ветку else, если она есть.
				} else if (gs->elseList) {
					// [EN] Execute the nested else statements. / [RU] Выполнить вложенные операторы else.
					win->RunScriptList(gs->elseList);
				}
			}
		}
		// [EN] Run the statement handler (no-op for if-statements, whose handler is NULL). / [RU] Запустить обработчик оператора (для if-операторов это no-op, их handler равен NULL).
		gs->Execute(win);
	}
}

/*
====================
idGuiScript::FixupParms
[EN] Note: the original header above says idGuiScriptList::FixupParms, but
     this method belongs to idGuiScript.
[RU] Примечание: оригинальный заголовок выше подписан idGuiScriptList::FixupParms,
     но этот метод принадлежит idGuiScript.

[EN] Second pass after GUI parsing: resolves raw string parameters into real
     GUI variables and prepares resources for specific commands.
     - For "set": binds parameter 0 to a window variable (or recognizes "cmd"),
       resolves gui:: definitions, $desktop variables and localized strings,
       precaches background materials and "play" sounds so menu actions do not
       hitch when they run.
     - For "transition": binds the destination variable and converts from/to
       parameters into vec4 values (supporting $ variables and parent-relative
       rect conversions).
     - For other commands: initializes each parameter variable in the window
       context so it reads the right GUI value.
     Without this pass menu/HUD scripts would only see literal text instead of
     live values, so buttons would not change settings or start maps correctly.
[RU] Второй проход после разбора GUI: превращает сырые строковые параметры в
     настоящие переменные GUI и готовит ресурсы для конкретных команд.
     - Для "set": привязывает параметр 0 к переменной окна (или распознаёт "cmd"),
       разрешает определения gui::, переменные $ рабочего стола, локализованные
       строки; заранее загружает фоновые материалы и звуки "play", чтобы действие
       меню не вызывало рывка при выполнении.
     - Для "transition": привязывает целевую переменную и превращает параметры
       from/to в значения vec4 (с поддержкой переменных $ и пересчётом
       прямоугольников относительно родителя).
     - Для остальных команд: инициализирует переменные параметров в контексте
       окна, чтобы они читали нужное значение GUI.
     Без этого прохода скрипты меню/HUD видели бы только текст, а не живые
     значения, и кнопки не меняли бы настройки и не запускали карты правильно.
@param win [EN] Window that owns the script and resolves its variables / [RU] Окно-владелец скрипта, разрешающее его переменные
====================
*/
/*
=========================
idGuiScriptList::FixupParms
=========================
*/
void idGuiScript::FixupParms(idWindow *win) {
	// [EN] Special handling only for the "set" command. / [RU] Особая обработка только для команды "set".
	if (handler == &Script_Set) {
		// [EN] Flag: the destination is a background variable, so its material must be precached. / [RU] Флаг: цель — фоновая переменная, поэтому её материал нужно загрузить заранее.
		bool precacheBackground = false;
		// [EN] Flag: the destination is "cmd", so sounds mentioned in the command should be precached. / [RU] Флаг: цель — "cmd", поэтому звуки из команды нужно загрузить заранее.
		bool precacheSounds = false;
		// [EN] First parameter token: name of the destination variable (or "cmd"). / [RU] Токен первого параметра: имя целевой переменной (или "cmd").
		idWinStr *str = dynamic_cast<idWinStr*>(parms[0].var);
		// [EN] Parse-time parameters are raw idWinStr objects. / [RU] Параметры на этапе разбора — сырые объекты idWinStr.
		assert(str);
		// [EN] Look up a variable of the owning window by name (search enabled). / [RU] Найти переменную окна-владельца по имени (поиск включён).
		idWinVar *dest = win->GetWinVarByName(*str, true);
		// [EN] Destination variable found: replace the temporary token with it. / [RU] Целевая переменная найдена: заменить временный токен ею.
		if (dest) {
			// [EN] Drop the temporary string that held the name. / [RU] Удалить временную строку, хранившую имя.
			delete parms[0].var;
			// [EN] Point the slot at the real window variable. / [RU] Направить слот на настоящую переменную окна.
			parms[0].var = dest;
			// [EN] The slot no longer owns the variable (the window owns it). / [RU] Слот больше не владеет переменной (ею владеет окно).
			parms[0].own = false;

			// [EN] A background destination means the material assigned by this command should be precached. / [RU] Если цель — фон, назначенный этой командой материал стоит загрузить заранее.
			if ( dynamic_cast<idWinBackground *>(dest) != NULL ) {
				// [EN] Enable background material precaching. / [RU] Включить предзагрузку фонового материала.
				precacheBackground = true;
			}
		// [EN] Destination is the special "cmd" pseudo-variable: the value is a console/UI command. / [RU] Цель — специальная псевдопеременная "cmd": значение является консольной/UI-командой.
		} else if ( idStr::Icmp( str->c_str(), "cmd" ) == 0 ) {
			// [EN] Remember to precache sounds referenced by "play" in the command. / [RU] Запомнить, что нужно заранее загрузить звуки из "play" в команде.
			precacheSounds = true;
		}
		// [EN] Number of parameters to scan (slots after 0). / [RU] Число параметров для проверки (слоты после 0).
		int parmCount = parms.Num();
		// [EN] Resolve every value parameter starting from slot 1. / [RU] Разрешить каждый параметр-значение начиная со слота 1.
		for (int i = 1; i < parmCount; i++) {
			// [EN] Current parameter token as raw string. / [RU] Текущий токен параметра как сырая строка.
			idWinStr *str = dynamic_cast<idWinStr*>(parms[i].var);
			// [EN] Values starting with "gui::" are GUI dictionary variables. / [RU] Значения, начинающиеся с "gui::", — переменные словаря GUI.
			if (idStr::Icmpn(*str, "gui::", 5) == 0) {

				//  always use a string here, no point using a float if it is one
				//  FIXME: This creates duplicate variables, while not technically a problem since they
				//  are all bound to the same guiDict, it does consume extra memory and is generally a bad thing
				// [EN] Create a dedicated idWinStr bound to the GUI dictionary (the FIXME above notes duplicates: all bind to the same guiDict, but consume extra memory). / [RU] Создать отдельную idWinStr, привязанную к словарю GUI (FIXME выше отмечает дубликаты: все привязаны к одному guiDict, но тратят лишнюю память).
				idWinStr* defvar = new idWinStr();
				// [EN] Initialize the variable from its text and window context. / [RU] Инициализировать переменную по её тексту и контексту окна.
				defvar->Init ( *str, win );
				// [EN] Register the variable on the window so it is updated/saved with the GUI. / [RU] Зарегистрировать переменную в окне, чтобы она обновлялась/сохранялась вместе с GUI.
				win->AddDefinedVar ( defvar );
				// [EN] Remove the old raw token. / [RU] Удалить старый сырой токен.
				delete parms[i].var;
				// [EN] Use the initialized variable in the parameter slot. / [RU] Использовать инициализированную переменную в слоте параметра.
				parms[i].var = defvar;
				// [EN] The window owns the registered variable, the slot does not. / [RU] Переменной владеет окно, а не слот.
				parms[i].own = false;

				// [EN] Disabled original code kept for reference: it tried to reuse an existing window variable for gui:: names. / [RU] Отключённый оригинальный код для справки: он пытался переиспользовать существующую переменную окна для имён gui::.
				//dest = win->GetWinVarByName(*str, true);
				//if (dest) {
				//	delete parms[i].var;
				//	parms[i].var = dest;
				//	parms[i].own = false;
				//}
				//
			// [EN] Values starting with '$' reference a variable on the GUI desktop (e.g. $window::var). / [RU] Значения, начинающиеся с '$', ссылаются на переменную рабочего стола GUI (например, $window::var).
			} else if ((*str[0]) == '$') {
				//
				// [EN] Skip the '$' when asking the desktop for the variable. / [RU] Пропустить '$' при запросе переменной у рабочего стола.
				//  dont include the $ when asking for variable
				// [EN] Look up the referenced desktop variable. / [RU] Найти указанную переменную рабочего стола.
				dest = win->GetGui()->GetDesktop()->GetWinVarByName((const char*)(*str) + 1, true);
				//
				// [EN] Found: replace the token with the shared variable. / [RU] Найдено: заменить токен общей переменной.
				if (dest) {
					// [EN] Free the temporary token string. / [RU] Освободить временную строку токена.
					delete parms[i].var;
					// [EN] Bind the slot to the desktop variable. / [RU] Привязать слот к переменной рабочего стола.
					parms[i].var = dest;
					// [EN] The desktop object owns that variable, not this slot. / [RU] Переменной владеет объект рабочего стола, а не слот.
					parms[i].own = false;
				}
			// [EN] Localized string id (STRTABLE_ID prefix): translate it through the language dictionary. / [RU] Идентификатор локализованной строки (префикс STRTABLE_ID): перевести её через словарь языка.
			} else if ( idStr::Cmpn( str->c_str(), STRTABLE_ID, STRTABLE_ID_LENGTH ) == 0 ) {
				// [EN] Replace the token text with the localized string for the current language. / [RU] Заменить текст токена локализованной строкой текущего языка.
				str->Set( common->GetLanguageDict()->GetString( str->c_str() ) );
			// [EN] Destination is a background: load the assigned material now and sort it as GUI. / [RU] Цель — фон: сразу загрузить назначенный материал и отсортировать его как GUI.
			} else if ( precacheBackground ) {
				// [EN] Find the background material by name. / [RU] Найти фоновый материал по имени.
				const idMaterial *mat = declManager->FindMaterial( str->c_str() );
				// [EN] Draw the background in the GUI sort stage. / [RU] Рисовать фон на этапе сортировки GUI.
				mat->SetSort( SS_GUI );
			// [EN] Destination is "cmd": scan the command text for "play <sound>" and precache each sound. / [RU] Цель — "cmd": просканировать текст команды на "play <звук>" и заранее загрузить каждый звук.
			} else if ( precacheSounds ) {
				// Search for "play <...>"
				// [EN] Token buffer for scanning the command line. / [RU] Буфер токена для разбора строки команды.
				idToken token;
				// [EN] Parser configured for command text (no string concatenation, allows multichar literals and backslash concat). / [RU] Парсер для текста команды (без склейки строк, разрешает многознаковые литералы и склейку через обратную косую черту).
				idParser parser( LEXFL_NOSTRINGCONCAT | LEXFL_ALLOWMULTICHARLITERALS | LEXFL_ALLOWBACKSLASHSTRINGCONCAT );
				// [EN] Load the parameter text into the parser as a memory buffer named "command". / [RU] Загрузить текст параметра в парсер как буфер памяти с именем "command".
				parser.LoadMemory(str->c_str(), str->Length(), "command");

				// [EN] Walk all tokens of the command string. / [RU] Пройти по всем токенам строки команды.
				while ( parser.ReadToken(&token) ) {
					// [EN] Found the "play" command (case-insensitive). / [RU] Найдена команда "play" (без учёта регистра).
					if ( token.Icmp("play") == 0 ) {
						// [EN] Read the next token: the sound shader name. / [RU] Прочитать следующий токен: имя звукового шейдера.
						if ( parser.ReadToken(&token) && ( token != "" ) ) {
							// [EN] Precache the sound so it is ready when the command executes. / [RU] Загрузить звук заранее, чтобы он был готов к выполнению команды.
							declManager->FindSound( token.c_str() );
						}
					}
				}
			}
		}
	// [EN] Special handling for the "transition" command. / [RU] Особая обработка для команды "transition".
	} else if (handler == &Script_Transition) {
		// [EN] Transition needs at least target, from, to and time. / [RU] Для перехода нужны минимум цель, откуда, куда и время.
		if (parms.Num() < 4) {
			// [EN] Warn about a malformed transition but keep parsing. / [RU] Предупредить о некорректном переходе, но продолжить разбор.
			common->Warning("Window %s in gui %s has a bad transition definition", win->GetName(), win->GetGui()->GetSourceFile());
		}
		// [EN] First parameter: name of the animated destination variable. / [RU] Первый параметр: имя анимируемой целевой переменной.
		idWinStr *str = dynamic_cast<idWinStr*>(parms[0].var);
		// [EN] Raw token is always a string here. / [RU] Здесь сырой токен всегда строка.
		assert(str);

		//
		// [EN] Output: the window that owns the destination variable (needed for coordinate conversion). / [RU] Выходной параметр: окно-владелец целевой переменной (нужно для пересчёта координат).
		drawWin_t *destowner;
		// [EN] Resolve the destination variable in the window hierarchy and remember its owner. / [RU] Найти целевую переменную в иерархии окон и запомнить её владельца.
		idWinVar *dest = win->GetWinVarByName(*str, true, &destowner );
		//

		// [EN] Found: replace the token with the real destination variable. / [RU] Найдено: заменить токен настоящей целевой переменной.
		if (dest) {
			// [EN] Delete the temporary name string. / [RU] Удалить временную строку имени.
			delete parms[0].var;
			// [EN] Bind slot 0 to the variable. / [RU] Привязать слот 0 к переменной.
			parms[0].var = dest;
			// [EN] The window owns it, not the slot. / [RU] Ею владеет окно, а не слот.
			parms[0].own = false;
		} else {
			// [EN] Warn if the transition destination does not exist. / [RU] Предупредить, если целевой переменной перехода не существует.
			common->Warning("Window %s in gui %s: a transition does not have a valid destination var %s", win->GetName(), win->GetGui()->GetSourceFile(),str->c_str());
		}

		//
		// [EN] Support GUI variables as from/to parameters. / [RU] Поддержка переменных GUI в параметрах from/to.
		//  support variables as parameters
		// [EN] Loop counter for from (c = 1) and to (c = 2). / [RU] Счётчик цикла для from (c = 1) и to (c = 2).
		int c;
		// [EN] Parameters 1 and 2: from/to values. / [RU] Параметры 1 и 2: значения from/to.
		for ( c = 1; c < 3; c ++ ) {
			// [EN] Current parameter token. / [RU] Текущий токен параметра.
			str = dynamic_cast<idWinStr*>(parms[c].var);

			// [EN] Replace the parameter with a new vec4 variable (supports expressions/values). / [RU] Заменить параметр новой переменной vec4 (поддерживает выражения/значения).
			idWinVec4 *v4 = new idWinVec4;
			// [EN] Store the new vec4 in the parameter slot. / [RU] Сохранить новый vec4 в слоте параметра.
			parms[c].var = v4;
			// [EN] The slot owns the new vec4 and must delete it. / [RU] Слот владеет новым vec4 и должен его удалить.
			parms[c].own = true;

			// [EN] Owner of the referenced variable (if it is a '$' reference). / [RU] Владелец указанной переменной (если это ссылка '$').
			drawWin_t* owner;

			// [EN] Only '$' references are resolved to desktop variables; other text is a literal vec4. / [RU] Только ссылки '$' разрешаются в переменные рабочего стола; остальной текст — литерал vec4.
			if ( (*str[0]) == '$' ) {
				// [EN] Look up the referenced variable and its owner window. / [RU] Найти указанную переменную и окно-владелец.
				dest = win->GetWinVarByName ( (const char*)(*str) + 1, true, &owner );
			} else {
				// [EN] Not a '$' reference: no variable lookup. / [RU] Не ссылка '$': поиск переменной не выполняется.
				dest = NULL;
			}

			// [EN] Referenced variable exists: convert its value into the vec4. / [RU] Указанная переменная существует: преобразовать её значение в vec4.
			if ( dest ) {
				// [EN] Parent windows of the source owner and of the destination variable. / [RU] Родительские окна владельца источника и целевой переменной.
				idWindow* ownerparent;
				idWindow* destparent;
				// [EN] Owner window info is available. / [RU] Информация об окне-владельце доступна.
				if ( owner ) {
					// [EN] Parent of the owner window (or of its simple drawable copy). / [RU] Родитель окна-владельца (или его простой рисуемой копии).
					ownerparent = owner->simp?owner->simp->GetParent():owner->win->GetParent();
					// [EN] Parent of the destination variable's window. / [RU] Родитель окна целевой переменной.
					destparent  = destowner->simp?destowner->simp->GetParent():destowner->win->GetParent();

					// [EN] Special case: referencing a "rect" variable - convert coordinates between parent spaces. / [RU] Особый случай: ссылка на переменную "rect" — пересчитать координаты между системами родителей.
					// If its the rectangle they are referencing then adjust it
					// [EN] Both parents exist and the source variable is the owner's "rect". / [RU] Оба родителя существуют, а исходная переменная — "rect" владельца.
					if ( ownerparent && destparent &&
						(dest == (owner->simp?owner->simp->GetWinVarByName ( "rect" ):owner->win->GetWinVarByName ( "rect" ) ) ) )
					{
						// [EN] Copy the rectangle from the referenced window. / [RU] Скопировать прямоугольник указанного окна.
						idRectangle rect;
						// [EN] Read the rectangle value through the GUI variable. / [RU] Прочитать значение прямоугольника через переменную GUI.
						rect = *(dynamic_cast<idWinRectangle*>(dest));
						// [EN] Convert from the owner parent's client space to screen coordinates. / [RU] Перевести из клиентских координат родителя владельца в экранные.
						ownerparent->ClientToScreen ( &rect );
						// [EN] Convert from screen coordinates into the destination parent's client space. / [RU] Перевести из экранных координат в клиентские координаты родителя цели.
						destparent->ScreenToClient ( &rect );
						// [EN] Store the adjusted rectangle as vec4 (x, y, width, height). / [RU] Сохранить скорректированный прямоугольник как vec4 (x, y, ширина, высота).
						*v4 = rect.ToVec4 ( );
					} else {
						// [EN] Other variable types: copy their text representation. / [RU] Другие типы переменных: скопировать их текстовое представление.
						v4->Set ( dest->c_str ( ) );
					}
				} else {
					// [EN] No owner info: copy the variable's text representation. / [RU] Нет данных о владельце: скопировать текстовое представление переменной.
					v4->Set ( dest->c_str ( ) );
				}
			} else {
				// [EN] Literal value: let the vec4 parse the text (e.g. "0 0 1 1"). / [RU] Литеральное значение: позволить vec4 разобрать текст (например, "0 0 1 1").
				v4->Set(*str);
			}

			// [EN] Release the temporary string token replaced by v4. / [RU] Освободить временный строковый токен, заменённый на v4.
			delete str;
		}
		//

	// [EN] Other commands: only initialize every parameter variable in the window context. / [RU] Остальные команды: только инициализировать каждую переменную параметра в контексте окна.
	} else {
		// [EN] Number of parameters. / [RU] Число параметров.
		int c = parms.Num();
		// [EN] Initialize each parameter so it resolves against the window/GUI dictionary. / [RU] Инициализировать каждый параметр, чтобы он разрешался через окно/словарь GUI.
		for (int i = 0; i < c; i++) {
			// [EN] Bind the raw text variable to the window (reads language strings/dictionary values). / [RU] Привязать сырую текстовую переменную к окну (читает строки локализации/значения словаря).
			parms[i].var->Init(parms[i].var->c_str(), win);
		}
	}
}

/*
====================
idGuiScriptList::FixupParms
[EN] Recursively resolves parameters of every statement in the list and in
     all nested if/else lists after the whole window has been parsed. Converts
     raw text parameters into live GUI variables so menu/HUD events act on real
     values.
[RU] Рекурсивно разрешает параметры каждого оператора списка и всех вложенных
     списков if/else после разбора всего окна. Превращает сырые текстовые
     параметры в живые переменные GUI, чтобы события меню/HUD работали с
     настоящими значениями.
@param win [EN] Window that owns the script list / [RU] Окно-владелец списка скриптов
====================
*/
/*
=========================
idGuiScriptList::FixupParms
=========================
*/
void idGuiScriptList::FixupParms(idWindow *win) {
	// [EN] Number of statements in this list. / [RU] Число операторов в этом списке.
	int c = list.Num();
	// [EN] Walk statements in order. / [RU] Пройти по операторам по порядку.
	for (int i = 0; i < c; i++) {
		// [EN] Current statement. / [RU] Текущий оператор.
		idGuiScript *gs = list[i];
		// [EN] Resolve the statement's own parameters. / [RU] Разрешить собственные параметры оператора.
		gs->FixupParms(win);
		// [EN] Recursively resolve the then-branch if present. / [RU] Рекурсивно разрешить ветку then, если она есть.
		if (gs->ifList) {
			gs->ifList->FixupParms(win);
		}
		// [EN] Recursively resolve the else-branch if present. / [RU] Рекурсивно разрешить ветку else, если она есть.
		if (gs->elseList) {
			gs->elseList->FixupParms(win);
		}
	}
}

/*
====================
idGuiScriptList::WriteToSaveGame
[EN] Writes every statement of this list to the savegame, preserving nested
     if/else state and owned parameter values so scripts in saved menus/HUD
     continue to behave identically after loading.
[RU] Записывает каждый оператор списка в сохранение, сохраняя состояние
     вложенных if/else и значения принадлежащих параметров, чтобы скрипты
     сохранённых меню/HUD после загрузки работали так же.
@param savefile [EN] Open save file for writing / [RU] Открытый файл сохранения для записи
====================
*/
/*
=========================
idGuiScriptList::WriteToSaveGame
=========================
*/
void idGuiScriptList::WriteToSaveGame( idFile *savefile ) {
	// [EN] Loop counter over statements. / [RU] Счётчик цикла по операторам.
	int i;

	// [EN] Serialize statements in list order. / [RU] Сериализовать операторы в порядке списка.
	for ( i = 0; i < list.Num(); i++ ) {
		list[i]->WriteToSaveGame( savefile );
	}
}

/*
====================
idGuiScriptList::ReadFromSaveGame
[EN] Reads back every statement state written by WriteToSaveGame, restoring
     condition, nested lists and parameter values for saved GUI scripts.
[RU] Читает обратно состояние каждого оператора, записанное WriteToSaveGame,
     восстанавливая условие, вложенные списки и значения параметров для
     сохранённых скриптов GUI.
@param savefile [EN] Open save file for reading / [RU] Открытый файл сохранения для чтения
====================
*/
/*
=========================
idGuiScriptList::ReadFromSaveGame
=========================
*/
void idGuiScriptList::ReadFromSaveGame( idFile *savefile ) {
	// [EN] Loop counter over statements. / [RU] Счётчик цикла по операторам.
	int i;

	// [EN] Deserialize statements in the same order as they were written. / [RU] Десериализовать операторы в том же порядке, в каком они были записаны.
	for ( i = 0; i < list.Num(); i++ ) {
		list[i]->ReadFromSaveGame( savefile );
	}
}
