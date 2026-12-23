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
===============================================================================

	[EN] File overview: GUI choice window (a cycle/selector widget, e.g. the
	     video quality option in the menus). It shows one text from a list of
	     choices and lets the player step through the list with Left/Right,
	     mouse buttons or by typing the first letter. The selected index or the
	     selected value is mirrored into an engine cvar (console variable) and/or
	     a GUI state variable so game scripts and menus stay in sync.

	[RU] Обзор файла: GUI-окно выбора (виджет-переключатель, например пункт
	     «Качество видео» в меню). Показывает одну строку из списка вариантов и
	     позволяет листать список стрелками Влево/Вправо, кнопками мыши или
	     вводом первой буквы. Выбранный индекс или значение дублируется в cvar
	     движка (консольную переменную) и/или переменную состояния GUI, чтобы
	     скрипты и меню оставались синхронизированными.

===============================================================================
*/
// [EN] Forward declaration: the GUI object that owns this window (defined in UserInterfaceLocal.h).
// [RU] Предварительное объявление: GUI-объект, которому принадлежит окно (определён в UserInterfaceLocal.h).
// [EN] Definition of idChoiceWindow is below (forward declaration only for pointers).
// [RU] Определение idChoiceWindow находится ниже (предварительное объявление нужно только для указателей).
#ifndef __CHOICEWINDOW_H
#define __CHOICEWINDOW_H

#include "Window.h"

class idUserInterfaceLocal;
/*
====================
[EN] idChoiceWindow: window class implementing the "choice" GUI item
     (a listDef-like selector). Lifecycle: created by the GUI loader from a
     windowDef with a choice keyword, owned as a child of idWindow's parent,
     parsed (ParseInternalVar), initialised in PostParse(), drawn every frame
     in Draw(), receives input via HandleEvent() and is destroyed with the GUI.
[RU] idChoiceWindow: класс окна, реализующий GUI-элемент «choice»
     (переключатель вариантов). Жизненный цикл: создаётся загрузчиком GUI из
     windowDef с ключевым словом choice, принадлежит родителю как дочернее окно
     idWindow, разбирается (ParseInternalVar), инициализируется в PostParse(),
     рисуется каждый кадр в Draw(), получает ввод в HandleEvent() и
     уничтожается вместе с GUI.
====================
*/
class idChoiceWindow : public idWindow {
public:
/*
====================
[EN] Constructor (GUI-only form). Stores the GUI pointer and calls CommonInit().
     @param gui [EN] owning user interface (local GUI instance) that this window belongs to.
                [RU] владеющий интерфейс (локальный экземпляр GUI), которому принадлежит окно.
[RU] Конструктор (вариант без контекста устройства). Запоминает указатель GUI и вызывает CommonInit().
====================
*/
						idChoiceWindow(idUserInterfaceLocal *gui);
/*
====================
[EN] Constructor with an explicit device context (the object that draws 2D primitives and text).
     @param d [EN] device context used for drawing.
              [RU] контекст устройства, используемый для рисования.
     @param gui [EN] owning user interface.
                [RU] владеющий интерфейс.
[RU] Конструктор с явным контекстом устройства (объектом, который рисует 2D-примитивы и текст).
====================
*/
						idChoiceWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
/*
====================
[EN] Virtual destructor. In the original code it is empty: the base idWindow
     destructor frees the common window resources; choice window holds no owned
     pointers except cvar (borrowed from the cvar system, must not be deleted).
[RU] Виртуальный деструктор. В оригинале пуст: общие ресурсы окна освобождает
     деструктор idWindow; собственных указателей нет, кроме cvar (заимствован у
     системы cvar, удалять его нельзя).
====================
*/
	virtual				~idChoiceWindow();

/*
====================
[EN] HandleEvent: processes one input event (key press/release or character).
     Left/Right arrows, numpad arrows, mouse button 1 (next) and button 2 (prev)
     cycle currentChoice; a printable character jumps to the next choice that
     starts with that letter. After a change the cvar/gui strings are updated
     and ON_ACTION / ON_ACTIONRELEASE script events run.
     @param event [EN] input event from the OS/engine event queue (sysEvent_t: type, key, pressed/released).
                  [RU] событие ввода из очереди движка (sysEvent_t: тип, клавиша, нажатие/отпускание).
     @param updateVisuals [EN] optional output flag telling the GUI that visuals changed (not written by this implementation).
                          [RU] необязательный выходной флаг «визуал изменился» (в этой реализации не выставляется).
     @return [EN] command string for the GUI script system (cmd, or "" when nothing to do).
             [RU] строка команды для системы скриптов GUI (cmd либо "", если делать нечего).
[RU] HandleEvent: обрабатывает одно событие ввода (нажатие/отпускание клавиши или символ).
     Стрелки Влево/Вправо, стрелки numpad, кнопка мыши 1 (вперёд) и 2 (назад)
     переключают currentChoice; печатный символ переводит к следующему варианту,
     начинающемуся с этой буквы. После изменения обновляются cvar/gui-строки и
     выполняются скриптовые события ON_ACTION / ON_ACTIONRELEASE.
====================
*/
	virtual const char	*HandleEvent(const sysEvent_t *event, bool *updateVisuals);
/*
====================
[EN] PostParse: called by the GUI loader once all properties are parsed. Parses
     the choices/values strings, resolves the cvar, syncs state and marks the
     window as focusable (WIN_CANFOCUS).
[RU] PostParse: вызывается загрузчиком GUI после разбора всех свойств. Разбирает
     строки choices/values, находит cvar, синхронизирует состояние и помечает окно
     как получающее фокус (WIN_CANFOCUS).
====================
*/
	virtual void 		PostParse();
/*
====================
[EN] Draw: refreshes choices and the current selection, then draws the
     currently selected text (with optional shadow, hover/focus colouring).
     @param time [EN] current GUI time in milliseconds (unused by this window).
                  [RU] текущее время GUI в миллисекундах (окном не используется).
     @param x [EN] parent-relative x offset in GUI units (unused here; textRect is used).
              [RU] смещение по x относительно родителя в единицах GUI (здесь не используется; берётся textRect).
     @param y [EN] parent-relative y offset in GUI units (unused here).
              [RU] смещение по y относительно родителя в единицах GUI (здесь не используется).
[RU] Draw: обновляет списки и текущий выбор, затем рисует текст выбранного
     пункта (с необязательной тенью, подсветкой при наведении/фокусе).
====================
*/
	virtual void 		Draw(int time, float x, float y);
/*
====================
[EN] Activate: called when the window becomes active/inactive (e.g. a menu page
     opens). On activation it re-reads the current choice from cvar/gui state.
     @param activate [EN] true when the window is being shown/activated, false when hidden.
                     [RU] true — окно показывается/активируется, false — скрывается.
     @param act [EN] command/action string shared with the base class (passed through to idWindow::Activate).
                [RU] строка команды/действия, общая с базовым классом (передаётся в idWindow::Activate).
[RU] Activate: вызывается при активации/деактивации окна (например, открытии
     страницы меню). При активации заново читает текущий выбор из cvar/состояния GUI.
====================
*/
	virtual void		Activate( bool activate, idStr &act );
// [EN] Allocated: reports memory used by this window; original implementation returns only the base window size,
//      ignoring the members added by idChoiceWindow (under-reporting, original behavior).
// [RU] Allocated: сообщает занятую окном память; в оригинале возвращается только размер базового окна,
//      без полей idChoiceWindow (заниженная оценка, так в оригинале).
	virtual size_t		Allocated(){return idWindow::Allocated();}; 
  
/*
====================
[EN] GetWinVarByName: maps a GUI script variable name ("choices", "values",
     "cvar", "gui", "liveUpdate", "updateGroup") to the matching idWinVar member;
     unknown names are delegated to idWindow.
     @param _name [EN] property/variable name to look up (case-insensitive).
                  [RU] имя свойства/переменной для поиска (без учёта регистра).
     @param winLookup [EN] passed to the base class: whether to look up a variable by window name.
                      [RU] передаётся в базовый класс: искать ли переменную по имени окна.
     @param owner [EN] optional output: receives the window that owns the variable.
                  [RU] необязательный выход: окно-владелец переменной.
     @return [EN] pointer to the found variable or NULL.
             [RU] указатель на найденную переменную или NULL.
[RU] GetWinVarByName: сопоставляет имя переменной GUI-скрипта ("choices",
     "values", "cvar", "gui", "liveUpdate", "updateGroup") с нужным полем idWinVar;
     неизвестные имена передаются в idWindow.
====================
*/
	virtual idWinVar	*GetWinVarByName(const char *_name, bool winLookup = false, drawWin_t** owner = NULL);

/*
====================
[EN] RunNamedEvent: handles named GUI events "cvar read <group>" and
     "cvar write <group>": if the group matches updateGroup, forces cvar/gui sync.
     @param eventName [EN] event name string (prefix + group name).
                      [RU] строка имени события (префикс + имя группы).
[RU] RunNamedEvent: обрабатывает именованные события GUI "cvar read <group>" и
     "cvar write <group>": если группа совпадает с updateGroup, принудительно
     синхронизирует cvar/gui.
====================
*/
	void				RunNamedEvent( const char* eventName );
	
private:
/*
====================
[EN] ParseInternalVar: parses window-specific properties "choiceType" and
     "currentChoice" from the GUI script; other properties go to idWindow.
     @param name [EN] property name being parsed.
                [RU] имя разбираемого свойства.
     @param src [EN] parser positioned at the property value.
               [RU] парсер, стоящий на значении свойства.
     @return [EN] true if the property was recognised and consumed, false otherwise.
             [RU] true, если свойство распознано и прочитано, иначе false.
[RU] ParseInternalVar: разбирает собственные свойства окна "choiceType" и
     "currentChoice" из GUI-скрипта; остальные свойства передаёт в idWindow.
====================
*/
	virtual bool		ParseInternalVar(const char *name, idParser *src);
/*
====================
[EN] CommonInit: initialises default member values (currentChoice=0, choiceType=0,
     cvar=NULL, liveUpdate=true, clears parsed choices). Called from both constructors.
[RU] CommonInit: задаёт начальные значения полей (currentChoice=0, choiceType=0,
     cvar=NULL, liveUpdate=true, очищает разобранные варианты). Вызывается из обоих
     конструкторов.
====================
*/
	void				CommonInit();
/*
====================
[EN] UpdateChoice: reads the current selection from cvar/gui state and validates
     it. For choiceType 0 the stored value is an integer index; for choiceType 1
     it is a string matched against the values (or choices) list.
[RU] UpdateChoice: читает текущий выбор из cvar/состояния GUI и проверяет его.
     Для choiceType 0 хранится целочисленный индекс; для choiceType 1 — строка,
     сравниваемая со списком values (или choices).
====================
*/
	void				UpdateChoice();
/*
====================
[EN] ValidateChoice: clamps currentChoice into [0, choices.Num()-1] and adds a
     placeholder "No Choices Defined" if the list is empty so Draw() never indexes out of bounds.
[RU] ValidateChoice: приводит currentChoice в диапазон [0, choices.Num()-1] и
     добавляет заглушку "No Choices Defined", если список пуст, чтобы Draw() не вышел
     за границы массива.
====================
*/
	void				ValidateChoice();
	
/*
====================
[EN] InitVars: resolves cvarStr into an idCVar pointer (warning if undefined),
     registers cvarStr/guiStr in updateStr and performs the first poll of their values.
[RU] InitVars: находит cvar по строке cvarStr (предупреждение, если не найден),
     добавляет cvarStr/guiStr в updateStr и первый раз опрашивает их значения.
====================
*/
	void				InitVars();
// [EN] Existing comment translation: `read` selects direction: true reads the cvar value from the
//      cvar system into the window (and gui from the state dict); false writes the window's value
//      back to the cvar system and the gui dict; `force` overrides liveUpdate=0.
// [RU] Перевод существующего комментария: `read` задаёт направление: true — прочитать значение
//      cvar из системы cvar в окно (а gui из словаря состояния); false — записать значение окна
//      обратно в систему cvar и словарь gui; `force` перекрывает liveUpdate=0.
						// true: read the updated cvar from cvar system, gui from dict
						// false: write to the cvar system, to the gui dict
						// force == true overrides liveUpdate 0
/*
====================
[EN] UpdateVars: synchronises cvarStr with the engine cvar and (when writing) guiStr
     with the currentChoice number, only when force or liveUpdate is enabled.
     @param read [EN] true = read from cvar system, false = write to cvar system.
                [RU] true — читать из системы cvar, false — писать в систему cvar.
     @param force [EN] true bypasses the liveUpdate flag (default false).
                 [RU] true обходит флаг liveUpdate (по умолчанию false).
[RU] UpdateVars: синхронизирует cvarStr с cvar движка и (при записи) guiStr с
     номером currentChoice; только если force или liveUpdate включены.
====================
*/
	void				UpdateVars( bool read, bool force = false );

/*
====================
[EN] UpdateChoicesAndVals: re-parses choicesStr/choiceVals (semicolon-separated
     lists, localized for choices) whenever their latched copies differ; warns if
     the number of values does not match the number of choices.
[RU] UpdateChoicesAndVals: заново разбирает choicesStr/choiceVals (списки через
     точку с запятой; для choices выполняется локализация), когда они отличаются от
     сохранённых копий; предупреждает, если число values не равно числу choices.
====================
*/
	void				UpdateChoicesAndVals( void );
	
// [EN] currentChoice: index (0-based) of the currently selected entry in choices/values.
// [RU] currentChoice: индекс (с нуля) текущего выбранного пункта в choices/values.
	int					currentChoice;
// [EN] choiceType: storage mode parsed from "choiceType". 0 = store integer index;
//      1 = store the value string (from values, or the choice text if no values).
// [RU] choiceType: режим хранения из свойства "choiceType". 0 — хранить целый индекс;
//      1 — хранить строку значения (из values либо текст choice, если values нет).
	int					choiceType;
// [EN] latchedChoices: copy of the last parsed choicesStr text, used to detect changes
//      and avoid re-lexing the list every frame.
// [RU] latchedChoices: копия последнего разобранного текста choicesStr; нужна, чтобы
//      замечать изменения и не разбирать список заново каждый кадр.
	idStr				latchedChoices;
// [EN] choicesStr: GUI variable holding the semicolon-separated display texts of the choices.
// [RU] choicesStr: GUI-переменная со строками-подписями вариантов, разделёнными точкой с запятой.
	idWinStr			choicesStr;
// [EN] latchedVals: copy of the last parsed choiceVals text (change detection cache).
// [RU] latchedVals: копия последнего разобранного текста choiceVals (кэш для обнаружения изменений).
	idStr				latchedVals;
// [EN] choiceVals: GUI variable holding semicolon-separated values written to cvar when choiceType=1.
// [RU] choiceVals: GUI-переменная со значениями через точку с запятой; пишутся в cvar при choiceType=1.
	idWinStr			choiceVals;
// [EN] choices: parsed display strings (already localized), one per choice.
// [RU] choices: разобранные строки-подписи (уже локализованные), по одной на вариант.
	idStrList			choices;
// [EN] values: parsed value strings corresponding to choices (may be empty).
// [RU] values: разобранные строки-значения, соответствующие choices (могут быть пусты).
	idStrList			values;

// [EN] guiStr: GUI-script variable bound to the "gui" property; receives the
//      currentChoice index as text when writing.
// [RU] guiStr: переменная GUI-скрипта, связанная со свойством "gui"; при записи
//      получает индекс currentChoice в виде текста.
	idWinStr			guiStr;
// [EN] cvarStr: GUI-script variable bound to the "cvar" property; mirrors the cvar value.
// [RU] cvarStr: переменная GUI-скрипта, связанная со свойством "cvar"; зеркалит значение cvar.
	idWinStr			cvarStr;
// [EN] cvar: pointer to the engine cvar (console variable) named by cvarStr, or NULL.
//      Borrowed pointer, owned by the cvar system, never deleted here.
// [RU] cvar: указатель на cvar движка (консольную переменную) с именем из cvarStr либо NULL.
//      Указатель заимствованный, им владеет система cvar, здесь не удаляется.
	idCVar *			cvar;
// [EN] updateStr: ordered list of GUI variables polled for changes ([0] = cvarStr, then guiStr).
// [RU] updateStr: упорядоченный список GUI-переменных для опроса изменений ([0] = cvarStr, затем guiStr).
	idMultiWinVar		updateStr;

// [EN] liveUpdate: if true (default), changes are synced with cvar/gui immediately;
//      can be overridden per call by the `force` argument.
// [RU] liveUpdate: если true (по умолчанию), изменения сразу синхронизируются с cvar/gui;
//      аргумент `force` может перекрыть этот флаг на один вызов.
	idWinBool			liveUpdate;
// [EN] updateGroup: name of the update group; RunNamedEvent("cvar read/write <group>")
//      only reacts when the group matches this string.
// [RU] updateGroup: имя группы обновления; RunNamedEvent("cvar read/write <group>")
//      реагирует только при совпадении группы с этой строкой.
	idWinStr			updateGroup;
};

#endif // __CHOICEWINDOW_H
