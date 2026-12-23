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

	[EN] File overview: GUI text-edit window (single-line or word-wrapped text
	     input box, used for console-like fields, password boxes, name entry).
	     It stores the editable text, edits it key by key in HandleEvent(),
	     scrolls horizontally with paintOffset or vertically with a child
	     idSliderWindow (scrollbar) when wrapping is on, and can mirror its text
	     to an engine cvar (console variable).

	[RU] Обзор файла: GUI-окно редактирования текста (однострочное поле ввода или
	     многострочное с переносом слов; используется для полей ввода, паролей,
	     ввода имени). Хранит редактируемый текст, изменяет его посимвольно в
	     HandleEvent(), прокручивается по горизонтали через paintOffset или по
	     вертикали дочерним idSliderWindow (полосой прокрутки) при включённом
	     переносе и может зеркалировать текст в cvar движка (консольную переменную).

===============================================================================
*/
#ifndef __EDITWINDOW_H__
#define __EDITWINDOW_H__

#include "Window.h"

// [EN] MAX_EDITFIELD: maximum size in bytes of the static edit buffer used in
//      EditWindow::HandleEvent (includes the terminating NUL, so at most 4095 chars).
// [RU] MAX_EDITFIELD: максимальный размер в байтах статического буфера редактирования
//      в EditWindow::HandleEvent (включая завершающий NUL, т.е. не более 4095 символов).
const int MAX_EDITFIELD = 4096;

// [EN] Forward declaration of the local user interface class (owner GUI object).
// [RU] Предварительное объявление класса локального пользовательского интерфейса (владеющий GUI-объект).
class idUserInterfaceLocal;
// [EN] Forward declaration of the slider window used as the vertical scrollbar.
// [RU] Предварительное объявление окна-ползунка, используемого как вертикальная полоса прокрутки.
class idSliderWindow;

/*
====================
[EN] idEditWindow: editable text field window. Lifecycle: created by the GUI
     loader or GUI editor, owned as a child by its parent window, properties
     parsed in ParseInternalVar(), then PostParse() sets up the cvar and creates
     the scrollbar child; Draw() renders text and cursor, HandleEvent() edits it;
     destroyed with the GUI.
[RU] idEditWindow: окно редактируемого текстового поля. Жизненный цикл: создаётся
     загрузчиком GUI или редактором GUI, принадлежит родительскому окну как
     дочернее; свойства разбираются в ParseInternalVar(), затем PostParse()
     настраивает cvar и создаёт дочернюю полосу прокрутки; Draw() рисует текст и
     курсор, HandleEvent() редактирует текст; уничтожается вместе с GUI.
====================
*/
class idEditWindow : public idWindow {
public:
/*
====================
[EN] Constructor (GUI-only form): stores the GUI pointer and calls CommonInit().
     @param gui [EN] owning local user interface.
                [RU] владеющий локальный интерфейс.
[RU] Конструктор (без контекста устройства): запоминает указатель GUI и вызывает CommonInit().
====================
*/
						idEditWindow(idUserInterfaceLocal *gui);
/*
====================
[EN] Constructor with an explicit device context for drawing text/primitives.
     @param d [EN] device context used for drawing.
              [RU] контекст устройства для рисования.
     @param gui [EN] owning local user interface.
                [RU] владеющий локальный интерфейс.
[RU] Конструктор с явным контекстом устройства для рисования текста/примитивов.
====================
*/
						idEditWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
/*
====================
[EN] Virtual destructor. Original implementation is empty; the scrollbar was
     inserted as a child window in PostParse(), so idWindow's destructor owns it
     in the normal path (a scroller created by CommonInit() but never inserted
     into the child list would leak - original behavior).
[RU] Виртуальный деструктор. В оригинале пуст; полоса прокрутки была добавлена
     дочерним окном в PostParse(), поэтому ею владеет деструктор idWindow в обычном
     случае (scroller, созданный CommonInit(), но так и не добавленный в список
     детей, утёк бы — так в оригинале).
====================
*/
	virtual 			~idEditWindow();

/*
====================
[EN] Draw: reads the cvar if needed, handles password masking (prints '*' per
     character), clamps the cursor, applies horizontal paintOffset or vertical
     scroll offset (word wrap), then draws the text and (when focused) the cursor.
     @param time [EN] current GUI time in milliseconds (unused).
                  [RU] текущее время GUI в миллисекундах (не используется).
     @param x [EN] parent-relative x offset (unused; textRect is used).
              [RU] смещение по x относительно родителя (не используется; берётся textRect).
     @param y [EN] parent-relative y offset (unused).
              [RU] смещение по y относительно родителя (не используется).
[RU] Draw: при необходимости читает cvar, маскирует пароль (печатает '*' на
     каждый символ), ограничивает курсор, применяет горизонтальный paintOffset
     или вертикальный сдвиг прокрутки (перенос слов), затем рисует текст и (при
     фокусе) курсор.
====================
*/
	virtual void		Draw( int time, float x, float y );
/*
====================
[EN] HandleEvent: edits the text buffer in response to a character or key event:
     printable chars insert/overwrite, Backspace/Ctrl-H and Delete erase, arrows
     move the cursor (Ctrl skips words), Home/End, Ins toggles overstrike, Up/Down
     move by wrapped lines (Ctrl scrolls the scroller), Enter/Esc run scripts.
     @param event [EN] input event (sysEvent_t) with type, key code and pressed flag.
                  [RU] событие ввода (sysEvent_t): тип, код клавиши и признак нажатия.
     @param updateVisuals [EN] optional output flag set to true when text/cursor changed.
                          [RU] необязательный выходной флаг: true, если текст/курсор изменились.
     @return [EN] script command string (cmd) or "" / ret.
             [RU] строка команды скрипта (cmd) либо "" / ret.
[RU] HandleEvent: редактирует буфер текста по символу или нажатию клавиши:
     печатные символы вставляются/заменяют, Backspace/Ctrl-H и Delete удаляют,
     стрелки двигают курсор (Ctrl — по словам), Home/End, Ins переключает
     режим замены, Up/Down двигают по строкам переноса (Ctrl прокручивает
     полосу), Enter/Esc запускают скрипты.
====================
*/
	virtual const char *HandleEvent( const sysEvent_t *event, bool *updateVisuals );
/*
====================
[EN] PostParse: called after properties are parsed. Fixes maxChars (0 -> 10),
     optionally loads text from sourceFile, resolves the cvar, builds the vertical
     scroller and marks the window focusable (WIN_CANFOCUS).
[RU] PostParse: вызывается после разбора свойств. Исправляет maxChars (0 -> 10),
     при наличии sourceFile загружает из него текст, находит cvar, создаёт
     вертикальную полосу прокрутки и помечает окно как фокусируемое (WIN_CANFOCUS).
====================
*/
	virtual void		PostParse();
/*
====================
[EN] GainFocus: called when the window receives keyboard focus; puts the cursor
     at the end of the text and scrolls so the cursor is visible.
[RU] GainFocus: вызывается при получении фокуса ввода; ставит курсор в конец
     текста и прокручивает, чтобы курсор был виден.
====================
*/
	virtual void		GainFocus();
// [EN] Allocated: memory usage query; original returns only the base idWindow size
//      and ignores the extra members of idEditWindow (under-reporting, original behavior).
// [RU] Allocated: запрос занятой памяти; в оригинале возвращается только размер базового
//      idWindow без дополнительных полей idEditWindow (заниженная оценка, так в оригинале).
	virtual size_t		Allocated(){return idWindow::Allocated();};
	
/*
====================
[EN] GetWinVarByName: resolves GUI script names "cvar", "password",
     "liveUpdate", "cvarGroup" to member variables; others go to idWindow.
     @param _name [EN] variable name to look up (case-insensitive).
                  [RU] имя переменной для поиска (без учёта регистра).
     @param winLookup [EN] forwarded to the base class lookup.
                      [RU] передаётся в поиск базового класса.
     @param owner [EN] optional output: window owning the variable.
                  [RU] необязательный выход: окно-владелец переменной.
     @return [EN] pointer to the variable or NULL.
             [RU] указатель на переменную или NULL.
[RU] GetWinVarByName: сопоставляет имена "cvar", "password", "liveUpdate",
     "cvarGroup" с полями окна; остальные передаёт в idWindow.
====================
*/
	virtual idWinVar *	GetWinVarByName(const char *_name, bool winLookup = false, drawWin_t** owner = NULL );
	
/*
====================
[EN] HandleBuddyUpdate: callback from the buddy window (the scrollbar) when its
     value changes. Empty in the original: edit window reads scroller->GetValue()
     directly during Draw/EnsureCursorVisible instead of reacting here.
     @param buddy [EN] the buddy window that changed (the scroller).
                  [RU] окно-«напарник», изменившее значение (полоса прокрутки).
[RU] HandleBuddyUpdate: обратный вызов от окна-«напарника» (полосы прокрутки) при
     изменении значения. В оригинале пуст: окно редактирования читает
     scroller->GetValue() напрямую в Draw/EnsureCursorVisible.
====================
*/
	virtual void 		HandleBuddyUpdate(idWindow *buddy);
/*
====================
[EN] Activate: on activation forces a cvar read (UpdateCvar(true, true)) and
     ensures the cursor is visible; on deactivation only forwards to idWindow.
     @param activate [EN] true = window becomes active, false = becomes inactive.
                     [RU] true — окно активируется, false — деактивируется.
     @param act [EN] action/command string passed through to idWindow::Activate.
                [RU] строка действия/команды, передаётся в idWindow::Activate.
[RU] Activate: при активации принудительно читает cvar (UpdateCvar(true, true)) и
     обеспечивает видимость курсора; при деактивации только передаёт вызов в idWindow.
====================
*/
	virtual void		Activate(bool activate, idStr &act);
	
/*
====================
[EN] RunNamedEvent: handles "cvar read <group>" / "cvar write <group>" events;
     when the group equals cvarGroup it forces UpdateCvar in the given direction.
     @param eventName [EN] full event name with prefix and group.
                      [RU] полное имя события с префиксом и группой.
[RU] RunNamedEvent: обрабатывает события "cvar read <group>" / "cvar write <group>";
     если группа равна cvarGroup, принудительно вызывает UpdateCvar в нужную сторону.
====================
*/
	void				RunNamedEvent( const char* eventName );
	
private:

/*
====================
[EN] ParseInternalVar: parses edit-window properties: maxChars, numeric, wrap,
     readonly, forceScroll, source, password, cvarMax; other names go to idWindow.
     @param name [EN] property name.
                [RU] имя свойства.
     @param src [EN] parser positioned at the value.
               [RU] парсер на значении свойства.
     @return [EN] true if recognised and consumed, false otherwise.
             [RU] true, если свойство распознано и прочитано, иначе false.
[RU] ParseInternalVar: разбирает свойства окна редактирования: maxChars, numeric,
     wrap, readonly, forceScroll, source, password, cvarMax; остальные передаёт в idWindow.
====================
*/
	virtual bool		ParseInternalVar(const char *name, idParser *src);

/*
====================
[EN] InitCvar: finds the cvar named by cvarStr (warns if the name is empty and
     the text has no variable name, or if the cvar is undefined) and stores it in cvar.
[RU] InitCvar: находит cvar с именем из cvarStr (предупреждает, если имя пустое и у
     текста нет имени переменной, либо если cvar не определён) и сохраняет его в cvar.
====================
*/
	void				InitCvar();
// [EN] Existing comment translation: `read` selects direction: true reads the updated cvar
//      from the cvar system into the text; false writes text back to the cvar system;
//      `force` overrides liveUpdate=0; when writing and cvarMax is set, integer cvar
//      values above cvarMax are clamped to cvarMax.
// [RU] Перевод существующего комментария: `read` задаёт направление: true — прочитать
//      обновлённый cvar из системы cvar в текст; false — записать текст обратно в систему
//      cvar; `force` перекрывает liveUpdate=0; при записи и заданном cvarMax целые
//      значения cvar выше cvarMax ограничиваются значением cvarMax.
						// true: read the updated cvar from cvar system
						// false: write to the cvar system
						// force == true overrides liveUpdate 0
/*
====================
[EN] UpdateCvar: copies text <-> cvar when force or liveUpdate is set; writing
     also clamps an integer cvar to cvarMax when cvarMax != 0.
     @param read [EN] true = cvar -> text (read), false = text -> cvar (write).
                [RU] true — cvar -> текст (чтение), false — текст -> cvar (запись).
     @param force [EN] bypass liveUpdate (default false).
                 [RU] обойти liveUpdate (по умолчанию false).
[RU] UpdateCvar: копирует текст <-> cvar, когда задан force или liveUpdate; при
     записи также ограничивает целый cvar значением cvarMax, если cvarMax != 0.
====================
*/
	void				UpdateCvar( bool read, bool force = false );
	
/*
====================
[EN] CommonInit: sets defaults (maxChars=128, numeric=false, paintOffset=0,
     cursorPos=0, cursorLine=0, cvarMax=0, wrap=false, liveUpdate=true,
     readonly=false, password=false, cvar=NULL) and allocates the scroller object.
[RU] CommonInit: задаёт значения по умолчанию (maxChars=128, numeric=false,
     paintOffset=0, cursorPos=0, cursorLine=0, cvarMax=0, wrap=false,
     liveUpdate=true, readonly=false, password=false, cvar=NULL) и создаёт объект
     полосы прокрутки.
====================
*/
	void				CommonInit();
/*
====================
[EN] EnsureCursorVisible: adjusts horizontal paintOffset (single-line mode) or
     recomputes word-wrap line breaks and scrollbar range/value (wrap mode) so the
     text cursor stays inside textRect. Also forces cursorPos=-1 when readonly
     and 0 when maxChars==1.
[RU] EnsureCursorVisible: корректирует горизонтальный paintOffset (однострочный
     режим) либо пересчитывает разбиение на строки и диапазон/значение полосы
     прокрутки (режим переноса), чтобы курсор оставался внутри textRect. Также
     ставит cursorPos=-1 при readonly и 0 при maxChars==1.
====================
*/
	void				EnsureCursorVisible();
/*
====================
[EN] InitScroller: creates and inserts the child slider window as a vertical
     (or horizontal) scrollbar using the standard scrollbar materials, and sets
     this window as its buddy so the scrollbar reports value changes back to it.
     @param horizontal [EN] true = horizontal scrollbar at the bottom; false = vertical on the right.
                        [RU] true — горизонтальная полоса внизу; false — вертикальная справа.
[RU] InitScroller: создаёт и добавляет дочернее окно-ползунок как вертикальную
     (или горизонтальную) полосу прокрутки со стандартными материалами и назначает
     это окно её «напарником» (buddy), чтобы полоса сообщала ему об изменениях.
====================
*/
	void				InitScroller( bool horizontal );
	
// [EN] maxChars: maximum number of characters the user may type (0 in the script means 10);
//      in readonly mode it is not enforced because input is blocked anyway.
// [RU] maxChars: максимальное число символов, которое можно ввести (0 в скрипте означает 10);
//      в режиме readonly не проверяется, т.к. ввод всё равно заблокирован.
	int					maxChars;
// [EN] paintOffset: horizontal pixel shift applied when drawing non-wrapped text
//      (how far the text is scrolled left so the cursor stays visible).
// [RU] paintOffset: горизонтальный сдвиг в пикселях при рисовании текста без переноса
//      (на сколько текст сдвинут влево, чтобы курсор оставался виден).
	int					paintOffset;
// [EN] cursorPos: cursor position in characters (index into the text); -1 hides the cursor (readonly).
// [RU] cursorPos: позиция курсора в символах (индекс в тексте); -1 скрывает курсор (readonly).
	int					cursorPos;
// [EN] cursorLine: index of the wrapped line (entry in breaks) containing the cursor;
//      used by Home/End/Up/Down in wrap mode.
// [RU] cursorLine: индекс строки переноса (элемент breaks), в которой находится курсор;
//      используется Home/End/Up/Down в режиме переноса.
	int					cursorLine;
// [EN] cvarMax: optional upper limit for an integer cvar when writing (0 = no limit).
// [RU] cvarMax: необязательный верхний предел целого значения cvar при записи (0 — без ограничения).
	int					cvarMax;
// [EN] wrap: if true, text is word-wrapped inside the rectangle and scrolled vertically.
// [RU] wrap: если true, текст переносится по словам внутри прямоугольника и прокручивается вертикально.
	bool				wrap;
// [EN] readonly: if true, the user cannot modify the text (input keys and Ins are ignored).
// [RU] readonly: если true, пользователь не может менять текст (клавиши ввода и Ins игнорируются).
	bool				readonly;
// [EN] numeric: if true, only digits '0'..'9' and '.' may be typed.
// [RU] numeric: если true, разрешено вводить только цифры '0'..'9' и '.'.
	bool				numeric;
// [EN] sourceFile: optional path of a text file whose contents are loaded as the initial text in PostParse().
// [RU] sourceFile: необязательный путь к текстовому файлу, содержимое которого загружается как начальный текст в PostParse().
	idStr				sourceFile;
// [EN] scroller: child slider window used as the vertical scrollbar (created in CommonInit(),
//      configured and inserted as a child in InitScroller()); not owned by a raw delete here.
// [RU] scroller: дочернее окно-ползунок для вертикальной полосы прокрутки (создаётся в CommonInit(),
//      настраивается и добавляется как дочернее в InitScroller()); вручную здесь не удаляется.
	idSliderWindow *	scroller;
// [EN] breaks: indices of the first character of each wrapped line (filled in wrap mode by
//      DrawText through EnsureCursorVisible); breaks.Num()+1 is the number of lines.
// [RU] breaks: индексы первого символа каждой строки переноса (заполняются в режиме переноса
//      через DrawText в EnsureCursorVisible); breaks.Num()+1 — число строк.
	idList<int>			breaks;
// [EN] sizeBias: thickness in pixels of the scrollbar material; subtracted from the text
//      width when the vertical scrollbar is shown (set in InitScroller()).
// [RU] sizeBias: толщина в пикселях материала полосы прокрутки; вычитается из ширины
//      текста, когда показана вертикальная полоса (задаётся в InitScroller()).
	float				sizeBias;
// [EN] textIndex: declared but never initialised or used anywhere in EditWindow.cpp (dead field, original behavior).
// [RU] textIndex: объявлено, но нигде в EditWindow.cpp не инициализируется и не используется (мёртвое поле, так в оригинале).
	int					textIndex;
// [EN] lastTextLength: text length on the previous Draw(); when it changes, the scroll
//      position is reset to 0 and the cursor visibility is recalculated.
// [RU] lastTextLength: длина текста при прошлом Draw(); при изменении сброс прокрутки
//      в 0 и пересчёт видимости курсора.
	int					lastTextLength;
// [EN] forceScroll: if true in wrap mode, the scroller is forced to the bottom whenever
//      the cursor is ensured visible (auto-scroll for log/output windows).
// [RU] forceScroll: если true в режиме переноса, полоса принудительно уводится вниз при
//      каждом EnsureCursorVisible (автопрокрутка для окон логов/вывода).
	bool				forceScroll;	
// [EN] password: GUI variable; if true, typed characters are displayed as '*' and
//      cursor width is computed with the '*' glyph.
// [RU] password: GUI-переменная; если true, введённые символы показываются как '*', а
//      ширина курсора считается по символу '*'.
	idWinBool			password;

// [EN] cvarStr: GUI variable holding the name of the cvar bound to this edit field.
// [RU] cvarStr: GUI-переменная с именем cvar, привязанного к этому полю ввода.
	idWinStr			cvarStr;
// [EN] cvar: pointer to the bound engine cvar (owned by the cvar system, may be NULL).
// [RU] cvar: указатель на привязанный cvar движка (им владеет система cvar, может быть NULL).
	idCVar *			cvar;

// [EN] liveUpdate: if true (default), text and cvar are synced on every read/write;
//      RunNamedEvent and Activate can force sync regardless of this flag.
// [RU] liveUpdate: если true (по умолчанию), текст и cvar синхронизируются при каждом
//      чтении/записи; RunNamedEvent и Activate могут форсировать синхронизацию.
	idWinBool			liveUpdate;
// [EN] cvarGroup: group name compared against the group in "cvar read/write <group>" events.
// [RU] cvarGroup: имя группы, сравниваемое с группой в событиях "cvar read/write <group>".
	idWinStr			cvarGroup;
};

#endif /* !__EDITWINDOW_H__ */
