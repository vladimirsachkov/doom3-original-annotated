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
#ifndef __GUISCRIPT_H
/*
=============================================================================
[EN] File overview (GuiScript.h): GUI script statements attached to windows in
     .gui files. When a button/menu event fires, the game executes these small
     scripts to change GUI variables, focus, cursor visibility, sounds or to
     queue console commands. They drive menus and HUD interactions; the 3D
     game world changes only through commands the script explicitly issues.
[RU] Обзор файла (GuiScript.h): операторы скриптов GUI, прикреплённые к окнам в
     .gui-файлах. При событии кнопки/меню игра выполняет эти маленькие скрипты,
     чтобы менять переменные GUI, фокус, курсор, звуки или ставить в очередь
     консольные команды. Они управляют меню и HUD; 3D-мир меняется только через
     команды, которые скрипт явно вызывает.
=============================================================================
*/
#define __GUISCRIPT_H

// [EN] Include GUI window declarations: scripts execute in the context of an idWindow.
// [RU] Подключение объявлений окна GUI: скрипты выполняются в контексте idWindow.
#include "Window.h"
// [EN] Include GUI variable declarations: script parameters reference idWinVar values.
// [RU] Подключение объявлений переменных GUI: параметры скриптов ссылаются на значения idWinVar.
#include "Winvar.h"

/*
====================
idGSWinVar
[EN] One parameter slot of a GUI script: points to a GUI variable or owns a
     temporary variable created while parsing/fixing the script. Used by
     script handlers to read and change menu/HUD values.
[RU] Один слот параметра скрипта GUI: указывает на переменную GUI или владеет
     временной переменной, созданной при разборе/привязке скрипта. Обработчики
     скриптов читают и меняют через него значения меню/HUD.
====================
*/
struct idGSWinVar {
	// [EN] Default constructor: parameter is unbound (var = NULL) and not owned. / [RU] Конструктор по умолчанию: параметр не привязан (var = NULL) и не принадлежит слоту.
	idGSWinVar() {
		var = NULL;
		own = false;
	}
	// [EN] Pointer to the GUI variable that supplies/accepts this parameter value; NULL until FixupParms resolves it. / [RU] Указатель на переменную GUI, которая даёт/принимает значение параметра; NULL до разрешения в FixupParms.
	idWinVar* var;
	// [EN] True if this slot owns var and must delete it in ~idGuiScript (temporary parsed variables). / [RU] true, если слот владеет var и должен удалить его в ~idGuiScript (временные переменные при разборе).
	bool own;
};

// [EN] Forward declaration: idGuiScriptList is the container that executes a sequence of GUI scripts.
// [RU] Предварительное объявление: idGuiScriptList — контейнер, выполняющий последовательность скриптов GUI.
class idGuiScriptList;

/*
====================
idGuiScript
[EN] One parsed GUI script statement: a command handler plus its parameters and
     optional if/else sub-lists, executed when a window event (click, focus,
     visibility, etc.) fires. It changes how menus/HUD respond to the player and
     can queue game console commands (e.g. start/quit/play sound).
[RU] Один разобранный оператор скрипта GUI: обработчик команды с параметрами и
     необязательными вложенными списками if/else, выполняемый при событии окна
     (клик, фокус, видимость и т.п.). Он меняет реакцию меню/HUD на действия
     игрока и может ставить в очередь консольные команды игры.
====================
*/
class idGuiScript {
	friend class idGuiScriptList;
	friend class idWindow;

public:
	// [EN] Constructor: creates an empty script (no if/else lists, condition -1, no handler); parameters are added by Parse. / [RU] Конструктор: создаёт пустой скрипт (нет списков if/else, условие -1, обработчика нет); параметры добавляются в Parse.
	idGuiScript();
	// [EN] Destructor: frees if/else sub-lists and owned parameter variables so menu scripts do not leak memory. / [RU] Деструктор: освобождает вложенные списки if/else и принадлежащие параметры, чтобы скрипты меню не теряли память.
	~idGuiScript();

	/*
	[EN] Parses one script statement from a .gui file: reads the command token,
	     finds its handler and reads parameters until ';'. Returns false and reports
	     an error for unknown commands or unexpected end of file. Determines what
	     the menu/HUD will do when the event fires.
	[RU] Разбирает один оператор скрипта из .gui-файла: читает токен команды, находит
	     её обработчик и читает параметры до ';'. Возвращает false и сообщает об
	     ошибке при неизвестной команде или неожиданном конце файла. Определяет, что
	     меню/HUD сделает при срабатывании события.
	@param src [EN] Parser positioned at the script text / [RU] Парсер на тексте скрипта
	@return [EN] True if parsed successfully / [RU] true при успешном разборе
	*/
	bool Parse(idParser *src);
	/*
	[EN] Executes the script action now: if a handler was resolved in Parse, calls
	     it with the current window and parameters. This is what actually changes
	     GUI state, plays UI sounds, moves focus or queues commands when the player
	     clicks/uses a menu.
	[RU] Выполняет действие скрипта: если обработчик найден в Parse, вызывает его с
	     текущим окном и параметрами. Именно это меняет состояние GUI, проигрывает
	     звуки интерфейса, переносит фокус или ставит команды в очередь при клике
	     игрока по меню.
	@param win [EN] Window whose event triggered this script / [RU] Окно, чьё событие вызвало скрипт
	*/
	void Execute(idWindow *win) {
		if (handler) {
			handler(win, &parms);
		}
	}
	/*
	[EN] After the window is fully parsed, replaces raw string parameters with
	     typed GUI variables/expressions so handlers read real menu/HUD values
	     (and can modify them).
	[RU] После полного разбора окна заменяет сырые строковые параметры на типизированные
	     переменные/выражения GUI, чтобы обработчики читали реальные значения меню/HUD
	     и могли их менять.
	@param win [EN] Owning window used to resolve names/expressions / [RU] Окно-владелец для разрешения имён/выражений
	*/
	void FixupParms(idWindow *win);
	/*
	[EN] Estimates memory used by this script and its parameters in bytes; used for
	     GUI memory accounting/debugging, does not affect gameplay.
	[RU] Оценивает память, занятую скриптом и его параметрами, в байтах; используется
	     для учёта/отладки памяти GUI, на геймплей не влияет.
	@return [EN] Approximate size in bytes / [RU] Примерный размер в байтах
	*/
	size_t Size() {
		int sz = sizeof(*this);
		for (int i = 0; i < parms.Num(); i++) {
			sz += parms[i].var->Size();
		}
		return sz;
	}

	// [EN] Saves runtime state of the script (condition, nested lists, owned parameters) into a savegame so loading restores the same GUI behavior. / [RU] Сохраняет состояние скрипта (условие, вложенные списки, принадлежащие параметры) в сохранение, чтобы загрузка восстановила поведение GUI.
	// @param savefile [EN] Save file being written / [RU] Файл сохранения для записи
	void WriteToSaveGame( idFile *savefile );
	// [EN] Restores runtime state of the script from a savegame, re-enabling saved menu/HUD script behavior. / [RU] Восстанавливает состояние скрипта из сохранения, возвращая сохранённое поведение скриптов меню/HUD.
	// @param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
	void ReadFromSaveGame( idFile *savefile );

protected:
	// [EN] Register index used as an if-condition; -1 means no condition (script always runs). Evaluated when the script list executes. / [RU] Индекс регистра-условия; -1 значит «без условия» (скрипт выполняется всегда). Проверяется при выполнении списка скриптов.
	int conditionReg;
	// [EN] Nested scripts executed when the condition is true; NULL if no then-branch. / [RU] Вложенные скрипты, выполняемые при истинном условии; NULL, если ветки then нет.
	idGuiScriptList *ifList;
	// [EN] Nested scripts executed when the condition is false; NULL if no else-branch. / [RU] Вложенные скрипты, выполняемые при ложном условии; NULL, если ветки else нет.
	idGuiScriptList *elseList;
	// [EN] Parameter slots for the handler; each points to a GUI variable or owns a temporary variable. / [RU] Слоты параметров обработчика; каждый указывает на переменную GUI или владеет временной переменной.
	idList<idGSWinVar> parms;
	// [EN] Function pointer to the command handler resolved by command name in Parse; NULL until parsed. / [RU] Указатель на функцию-обработчик команды, найденный по имени в Parse; NULL до разбора.
	void (*handler) (idWindow *window, idList<idGSWinVar> *src);

};


/*
====================
idGuiScriptList
[EN] Ordered list of GUI script statements executed as a block (for example, all
     actions of a button when clicked). Controls interactive menus/HUD and any
     commands they trigger.
[RU] Упорядоченный список операторов скриптов GUI, выполняемых как блок
     (например, все действия кнопки при клике). Управляет интерактивными
     меню/HUD и командами, которые они вызывают.
====================
*/
class idGuiScriptList {
	// [EN] Owned script statements in execution order; destroyed in ~idGuiScriptList. / [RU] Принадлежащие списку операторы скриптов в порядке выполнения; уничтожаются в ~idGuiScriptList.
	idList<idGuiScript*> list;
public:
	// [EN] Constructor: creates an empty script list with growth granularity 4 for low-overhead appends. / [RU] Конструктор: создаёт пустой список скриптов с шагом роста 4 для недорогого добавления.
	idGuiScriptList() { list.SetGranularity( 4 ); };
	// [EN] Destructor: deletes all script statements (and their nested lists/parameters). / [RU] Деструктор: удаляет все операторы скриптов (и их вложенные списки/параметры).
	~idGuiScriptList() { list.DeleteContents(true); };
	/*
	[EN] Executes every statement in order; before running a statement checks its
	     condition register (if set) via the window's register evaluator. This is
	     where menu buttons apply their effects and HUD scripts react to events.
	[RU] Выполняет все операторы по порядку; перед запуском оператора проверяет его
	     регистр-условие (если задан) через вычислитель регистров окна. Здесь кнопки
	     меню применяют эффекты, а скрипты HUD реагируют на события.
	@param win [EN] Window that owns the event / [RU] Окно-владелец события
	*/
	void Execute(idWindow *win);
	/*
	[EN] Appends one parsed script statement to the end of the list; affects order
	     in which menu/HUD actions run.
	[RU] Добавляет один разобранный оператор в конец списка; влияет на порядок
	     выполнения действий меню/HUD.
	@param gs [EN] Statement to append (ownership transfers to the list) / [RU] Добавляемый оператор (владение переходит списку)
	*/
	void Append(idGuiScript* gs) {
		list.Append(gs);
	}
	/*
	[EN] Estimates total memory used by all statements in this list in bytes; for
	     memory accounting/debugging only, no gameplay effect.
	[RU] Оценивает суммарную память всех операторов списка в байтах; только для
	     учёта/отладки памяти, на геймплей не влияет.
	@return [EN] Approximate size in bytes / [RU] Примерный размер в байтах
	*/
	size_t Size() {
		int sz = sizeof(*this);
		for (int i = 0; i < list.Num(); i++) {
			sz += list[i]->Size();
		}
		return sz;
	}
	/*
	[EN] Resolves parameters of all statements and their nested if/else lists after
	     the window is parsed, turning script names into real GUI variables.
	[RU] Разрешает параметры всех операторов и их вложенных списков if/else после
	     разбора окна, превращая имена в реальные переменные GUI.
	@param win [EN] Owning window / [RU] Окно-владелец
	*/
	void FixupParms(idWindow *win);
	// [EN] Empty stub: GUI scripts are parsed from .gui files and are not stored in demo recordings. / [RU] Пустая заглушка: скрипты GUI разбираются из .gui-файлов и не хранятся в записях демо.
	// @param f [EN] Demo file (unused) / [RU] Файл демо (не используется)
	void ReadFromDemoFile( class idDemoFile *f ) {};
	// [EN] Empty stub: GUI scripts are parsed from .gui files and are not written to demo recordings. / [RU] Пустая заглушка: скрипты GUI разбираются из .gui-файлов и не пишутся в записи демо.
	// @param f [EN] Demo file (unused) / [RU] Файл демо (не используется)
	void WriteToDemoFile( class idDemoFile *f ) {};

	// [EN] Writes the list of GUI scripts to a savegame so menu/HUD event handlers survive save/load. / [RU] Записывает список скриптов GUI в сохранение, чтобы обработчики событий меню/HUD пережили сохранение/загрузку.
	// @param savefile [EN] Save file being written / [RU] Файл сохранения для записи
	void WriteToSaveGame( idFile *savefile );
	// [EN] Reads the list of GUI scripts from a savegame, restoring menu/HUD event handlers. / [RU] Читает список скриптов GUI из сохранения, восстанавливая обработчики событий меню/HUD.
	// @param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
	void ReadFromSaveGame( idFile *savefile );
};

// [EN] End of GUI script header include guard. / [RU] Конец стража включения заголовка скриптов GUI.
#endif // __GUISCRIPT_H
