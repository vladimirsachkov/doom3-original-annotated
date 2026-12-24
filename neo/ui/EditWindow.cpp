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
[EN] File overview (EditWindow.cpp): implementation of the idEditWindow GUI
     window declared in EditWindow.h - an editable text-input field used by
     menus, console-like fields, name/password entry and cvar-bound option
     fields. The field keeps its text in the inherited idWinStr text, a caret
     position (cursorPos/cursorLine/paintOffset), editing flags (maxChars,
     numeric, wrap, readonly, forceScroll, password), an optional text file
     source (sourceFile), a child idSliderWindow vertical scrollbar (scroller)
     and an optional mirror of an engine cvar (cvarStr/cvar/cvarMax/
     liveUpdate/cvarGroup). Draw() renders the text (password chars become
     '*') with the caret and horizontal/vertical scroll offsets; HandleEvent()
     edits the text character by character in a static 4096-byte buffer, moves
     the caret, runs ON_ACTION/ON_ENTER/ON_ESC/ON_ACTIONRELEASE/
     ON_ENTERRELEASE GUI scripts and returns their queued command string;
     EnsureCursorVisible() keeps the caret inside the text rectangle and updates
     the scrollbar; PostParse() loads the optional source file, resolves the
     cvar, creates the scrollbar child and makes the window focusable;
     RunNamedEvent() handles "cvar read/write <group>" events. It changes what
     the player sees and types in the UI; the 3D world is affected only when
     the bound cvar or a returned UI command is applied by engine/game code.
[RU] Обзор файла (EditWindow.cpp): реализация GUI-окна idEditWindow из
     EditWindow.h - редактируемого текстового поля для меню, полей ввода,
     ввода имени/пароля и настроек, привязанных к cvar. Поле хранит текст в
     унаследованном idWinStr text, позицию каретки (cursorPos/cursorLine/
     paintOffset), флаги редактирования (maxChars, numeric, wrap, readonly,
     forceScroll, password), необязательный текстовый файл-источник
     (sourceFile), дочернюю вертикальную полосу прокрутки idSliderWindow
     (scroller) и необязательную копию cvar движка (cvarStr/cvar/cvarMax/
     liveUpdate/cvarGroup). Draw() рисует текст (символы пароля заменяются на
     '*') с кареткой и сдвигами прокрутки; HandleEvent() редактирует текст
     посимвольно в статическом буфере 4096 байт, двигает каретку, запускает
     GUI-скрипты ON_ACTION/ON_ENTER/ON_ESC/ON_ACTIONRELEASE/ON_ENTERRELEASE и
     возвращает их строку команд; EnsureCursorVisible() держит каретку внутри
     прямоугольника текста и обновляет полосу прокрутки; PostParse() загружает
     файл-источник, находит cvar, создаёт дочернюю полосу прокрутки и делает
     окно фокусируемым; RunNamedEvent() обрабатывает события
     "cvar read/write <группа>". Окно меняет то, что игрок видит и набирает в
     UI; на 3D-мир влияет только через привязанный cvar или возвращённую
     команду UI, применяемые движком/игровым кодом.
=============================================================================
*/
// [EN] Include the engine's precompiled header (common engine types and declarations). / [RU] Подключение предкомпилированного заголовка движка (общие типы и объявления движка).
#include "../idlib/precompiled.h"
// [EN] Stop precompiled-header inclusion for this translation unit; following includes are processed normally. / [RU] Остановка включения предкомпилированного заголовка в этом модуле; последующие include обрабатываются обычно.
#pragma hdrstop

// [EN] Include idDeviceContext: shared 2D drawing context/font metrics (DrawText, CharWidth, overstrike mode, clipping). / [RU] Подключение idDeviceContext: общий 2D-контекст рисования/метрик шрифта (DrawText, CharWidth, режим замены, обрезка).
#include "DeviceContext.h"
// [EN] Include idWindow: base GUI window (text/textRect/colors, scripts, flags, Desktop/focus routing). / [RU] Подключение idWindow: базовое GUI-окно (текст/текстовый прямоугольник/цвета, скрипты, флаги, маршрутизация фокуса/desktop).
#include "Window.h"
// [EN] Include idUserInterfaceLocal: owner GUI (state dict, source path, cursor, time) referenced through gui. / [RU] Подключение idUserInterfaceLocal: владеющий GUI (словарь состояния, путь источника, курсор, время), на который ссылается gui.
#include "UserInterfaceLocal.h"
// [EN] Include idSliderWindow: the child slider used as the vertical scrollbar (scroller). / [RU] Подключение idSliderWindow: дочерний ползунок, используемый как вертикальная полоса прокрутки (scroller).
#include "SliderWindow.h"
// [EN] Include this window's own declaration (idEditWindow, MAX_EDITFIELD). / [RU] Подключение собственного объявления этого окна (idEditWindow, MAX_EDITFIELD).
#include "EditWindow.h"


/*
====================
[EN] idEditWindow::ParseInternalVar
     Called by the GUI loader while parsing a windowDef block to read
     edit-field-specific properties before falling back to idWindow. Names are
     compared case-insensitively:
       maxchars    -> maxChars = ParseInt()   (limit of characters typed; 0 -> 10 in PostParse)
       numeric     -> numeric = ParseBool()   (only '0'..'9' and '.' may be typed)
       wrap        -> wrap = ParseBool()      (word wrap + vertical scrollbar mode)
       readonly    -> readonly = ParseBool()  (blocks all text modification)
       forceScroll -> forceScroll = ParseBool() (wrap mode: force scroller to bottom)
       source      -> sourceFile = ParseString() (file whose contents become the initial text)
       password    -> password = ParseBool()  (displays every char as '*')
       cvarMax     -> cvarMax = ParseInt()    (upper clamp for written integer cvar; 0 = none)
     Unknown names are passed to idWindow::ParseInternalVar, which handles
     generic window properties. Returns true when the property was consumed.
[RU] idEditWindow::ParseInternalVar
     Вызывается загрузчиком GUI при разборе блока windowDef, чтобы прочитать
     свойства поля ввода до обращения к idWindow. Имена сравниваются без учёта
     регистра:
       maxchars    -> maxChars = ParseInt()   (лимит вводимых символов; 0 -> 10 в PostParse)
       numeric     -> numeric = ParseBool()   (разрешены только '0'..'9' и '.')
       wrap        -> wrap = ParseBool()      (режим переноса слов + вертикальной прокрутки)
       readonly    -> readonly = ParseBool()  (запрещает любое изменение текста)
       forceScroll -> forceScroll = ParseBool() (в режиме переноса: держать полосу внизу)
       source      -> sourceFile = ParseString() (файл, содержимое которого станет начальным текстом)
       password    -> password = ParseBool()  (показывает каждый символ как '*')
       cvarMax     -> cvarMax = ParseInt()    (верхний предел для записи целого cvar; 0 — нет)
     Неизвестные имена передаются в idWindow::ParseInternalVar, который
     обрабатывает общие свойства окна. Возвращает true, если свойство
     распознано и прочитано.
@param _name [EN] Property name from the .gui file / [RU] Имя свойства из .gui-файла
@param src [EN] Parser positioned at the property value / [RU] Парсер, стоящий на значении свойства
@return [EN] true if consumed, false if unknown (let another parser handle it) / [RU] true если свойство обработано, false если неизвестно (пусть обработает другой парсер)
[EN] In the game: defines how each input box works - e.g. numeric-only password
     fields, limited-length name entry, wrapped scrolling log fields, fields
     pre-filled from a text file, or settings bound to a cvar. It only configures
     the widget; gameplay changes happen later through text/cvar actions.
[RU] В игре: определяет поведение каждого поля ввода — например, числовое поле
     пароля, ввод имени с ограничением длины, многострочное поле с прокруткой,
     текст из файла или настройку, привязанную к cvar. Здесь только настройка
     виджета; на геймплей изменения идут позже через текст/cvar.
====================
*/
bool idEditWindow::ParseInternalVar( const char *_name, idParser *src ) {
	// [EN] Property "maxchars": maximum number of characters allowed in the field. / [RU] Свойство "maxchars": максимальное число символов в поле.
	if ( idStr::Icmp( _name, "maxchars" ) == 0) {
		// [EN] Read the integer limit; 0 is replaced by 10 in PostParse(). / [RU] Прочитать целый лимит; 0 заменяется на 10 в PostParse().
		maxChars = src->ParseInt();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}
	// [EN] Property "numeric": restrict input to digits and decimal point. / [RU] Свойство "numeric": ограничить ввод цифрами и точкой.
	if ( idStr::Icmp( _name, "numeric" ) == 0) {
		// [EN] Parse the boolean flag. / [RU] Разобрать булев флаг.
		numeric = src->ParseBool();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}
	// [EN] Property "wrap": enable word wrapping and vertical scrolling. / [RU] Свойство "wrap": включить перенос слов и вертикальную прокрутку.
	if ( idStr::Icmp( _name, "wrap" ) == 0) {
		// [EN] Parse wrap flag. / [RU] Разобрать флаг переноса.
		wrap = src->ParseBool();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}
	// [EN] Property "readonly": forbid editing by the player. / [RU] Свойство "readonly": запретить редактирование игроком.
	if ( idStr::Icmp( _name, "readonly" ) == 0) {
		// [EN] Parse readonly flag. / [RU] Разобрать флаг только-чтения.
		readonly = src->ParseBool();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}
	// [EN] Property "forceScroll": in wrap mode keep the scroller forced to the last line. / [RU] Свойство "forceScroll": в режиме переноса удерживать полосу на последней строке.
	if ( idStr::Icmp( _name, "forceScroll" ) == 0) {
		// [EN] Parse forceScroll flag. / [RU] Разобрать флаг forceScroll.
		forceScroll = src->ParseBool();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}
	// [EN] Property "source": path of a text file used as initial content in PostParse(). / [RU] Свойство "source": путь к текстовому файлу, чьё содержимое станет начальным текстом в PostParse().
	if ( idStr::Icmp( _name, "source" ) == 0) {
		// [EN] Parse one token/string into sourceFile (via idWindow::ParseString helper). / [RU] Прочитать один токен/строку в sourceFile (через помощник idWindow::ParseString).
		ParseString( src, sourceFile );
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}
	// [EN] Property "password": show typed characters as asterisks. / [RU] Свойство "password": показывать введённые символы звёздочками.
	if ( idStr::Icmp( _name, "password" ) == 0 ) {
		// [EN] Parse password flag into the GUI variable idWinBool. / [RU] Разобрать флаг пароля в GUI-переменную idWinBool.
		password = src->ParseBool();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}
	// [EN] Property "cvarMax": optional upper limit applied after writing an integer cvar. / [RU] Свойство "cvarMax": необязательный верхний предел после записи целого cvar.
	if ( idStr::Icmp( _name, "cvarMax" ) == 0) {
		// [EN] Read the integer clamp value. / [RU] Прочитать целое значение ограничения.
		cvarMax = src->ParseInt();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}

	// [EN] Not an edit-specific property: let the base window parse common properties. / [RU] Это не свойство поля ввода: пусть базовое окно разбирает общие свойства.
	return idWindow::ParseInternalVar( _name, src );
}

/*
====================
[EN] idEditWindow::GetWinVarByName
     Maps GUI script variable names to this window's edit-specific variables:
       "cvar"       -> &cvarStr  (idWinStr holding the cvar name)
       "password"   -> &password (idWinBool flag)
       "liveUpdate" -> &liveUpdate (idWinBool flag)
       "cvarGroup"  -> &cvarGroup (idWinStr group name)
     All other names are resolved by idWindow::GetWinVarByName (which searches
     common window variables and, depending on winLookup/fixup, windows).
[RU] idEditWindow::GetWinVarByName
     Сопоставляет имена переменных GUI-скриптов с переменными этого поля:
       "cvar"       -> &cvarStr  (idWinStr с именем cvar)
       "password"   -> &password (флаг idWinBool)
       "liveUpdate" -> &liveUpdate (флаг idWinBool)
       "cvarGroup"  -> &cvarGroup (idWinStr с именем группы)
     Остальные имена разрешает idWindow::GetWinVarByName (общие переменные
     окна и, в зависимости от winLookup/fixup, поиск по окнам).
@param _name [EN] Variable name (case-insensitive) / [RU] Имя переменной (без учёта регистра)
@param fixup [EN] Forwarded lookup/fixup flag to the base class / [RU] Флаг поиска/исправления, передаваемый базовому классу
@param owner [EN] Optional output: window that owns the variable / [RU] Необязательный выход: окно-владелец переменной
@return [EN] Pointer to the variable or NULL / [RU] Указатель на переменную или NULL
[EN] In the game: lets .gui scripts read/write an edit field's cvar binding,
     password/liveUpdate flags and group; used for interface logic, not 3D.
[RU] В игре: позволяет скриптам .gui читать/писать привязку поля к cvar, флаги
     password/liveUpdate и группу; служит логике интерфейса, не 3D-миру.
====================
*/
idWinVar *idEditWindow::GetWinVarByName( const char *_name, bool fixup, drawWin_t** owner ) {
	// [EN] Name "cvar": return the string variable holding the bound cvar name. / [RU] Имя "cvar": вернуть строковую переменную с именем привязанного cvar.
	if ( idStr::Icmp( _name, "cvar" ) == 0 ) {
		// [EN] Address of cvarStr. / [RU] Адрес cvarStr.
		return &cvarStr;
	}
	// [EN] Name "password": return the password mask flag. / [RU] Имя "password": вернуть флаг маскировки пароля.
	if ( idStr::Icmp( _name, "password" ) == 0 ) {
		// [EN] Address of password. / [RU] Адрес password.
		return &password;
	}
	// [EN] Name "liveUpdate": return the live cvar sync flag. / [RU] Имя "liveUpdate": вернуть флаг живой синхронизации с cvar.
	if ( idStr::Icmp( _name, "liveUpdate" ) == 0 ) {
		// [EN] Address of liveUpdate. / [RU] Адрес liveUpdate.
		return &liveUpdate;
	}
	// [EN] Name "cvarGroup": return the event group string. / [RU] Имя "cvarGroup": вернуть строку группы событий.
	if ( idStr::Icmp( _name, "cvarGroup" ) == 0 ) {
		// [EN] Address of cvarGroup. / [RU] Адрес cvarGroup.
		return &cvarGroup;
	}
	// [EN] Unknown to the edit window: delegate to the base window lookup. / [RU] Неизвестно полю ввода: делегировать поиску базового окна.
	return idWindow::GetWinVarByName( _name, fixup, owner );
}

/*
====================
[EN] idEditWindow::CommonInit
     Shared initialization called by both constructors. Sets defaults:
     maxChars=128, numeric=false, paintOffset=0, cursorPos=0, cursorLine=0,
     cvarMax=0, wrap=false, sourceFile="", scroller=NULL, sizeBias=0,
     lastTextLength=0, forceScroll=false, password=false, cvar=NULL,
     liveUpdate=true, readonly=false. Finally allocates the scrollbar object
     `scroller = new idSliderWindow(dc, gui)`; it is configured and inserted as
     a child later in InitScroller() (PostParse). Note: it is always allocated,
     even if wrap is false; cvarStr/cvarGroup keep default empty idWinStr data
     and textIndex (declared in EditWindow.h) is never initialised here.
[RU] idEditWindow::CommonInit
     Общая инициализация, вызываемая обоими конструкторами. Задаёт значения
     по умолчанию: maxChars=128, numeric=false, paintOffset=0, cursorPos=0,
     cursorLine=0, cvarMax=0, wrap=false, sourceFile="", scroller=NULL,
     sizeBias=0, lastTextLength=0, forceScroll=false, password=false, cvar=NULL,
     liveUpdate=true, readonly=false. В конце создаёт объект полосы прокрутки
     `scroller = new idSliderWindow(dc, gui)`; настраивается и вставляется
     дочерним окном он позже в InitScroller() (PostParse). Полоса выделяется
     всегда, даже если wrap=false; cvarStr/cvarGroup остаются пустыми
     idWinStr, а textIndex (объявлен в EditWindow.h) здесь не инициализируется.
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: prepares every editable field created from .gui files; the
     per-field overrides come from ParseInternalVar/PostParse. No gameplay
     effect by itself.
[RU] В игре: подготавливает каждое редактируемое поле из .gui-файлов;
     индивидуальные настройки приходят из ParseInternalVar/PostParse. Само по
     себе на геймплей не влияет.
====================
*/
void idEditWindow::CommonInit() {
	// [EN] Default character limit: 128 (0 in a .gui becomes 10 in PostParse). / [RU] Лимит символов по умолчанию: 128 (0 в .gui превращается в 10 в PostParse).
	maxChars = 128;
	// [EN] Allow all characters by default (numeric mode off). / [RU] По умолчанию разрешены все символы (числовой режим выключен).
	numeric = false;
	// [EN] No horizontal scroll shift yet. / [RU] Горизонтального сдвига прокрутки пока нет.
	paintOffset = 0;
	// [EN] Caret starts at character index 0. / [RU] Каретка начинает с индекса символа 0.
	cursorPos = 0;
	// [EN] Caret is on wrapped line 0. / [RU] Каретка находится на строке переноса 0.
	cursorLine = 0;
	// [EN] No cvar upper clamp. / [RU] Верхнего ограничения cvar нет.
	cvarMax = 0;
	// [EN] Single-line mode by default. / [RU] По умолчанию однострочный режим.
	wrap = false;
	// [EN] No source text file. / [RU] Файл-источник текста не задан.
	sourceFile = "";
	// [EN] Scrollbar pointer starts NULL (unused yet). / [RU] Указатель полосы прокрутки пока NULL.
	scroller = NULL;
	// [EN] Scrollbar thickness bias starts 0 (computed in InitScroller). / [RU] Смещение толщины полосы прокрутки пока 0 (вычисляется в InitScroller).
	sizeBias = 0;
	// [EN] Last drawn text length starts 0; mismatch resets scroll in Draw. / [RU] Длина прошлого нарисованного текста пока 0; несовпадение сбрасывает прокрутку в Draw.
	lastTextLength = 0;
	// [EN] Do not force scrolling to the bottom by default. / [RU] По умолчанию не удерживать прокрутку внизу.
	forceScroll = false;
	// [EN] Password masking off by default. / [RU] Маскировка пароля по умолчанию выключена.
	password = false;
	// [EN] No cvar bound yet (resolved later by InitCvar). / [RU] Cvar ещё не привязан (находится позже в InitCvar).
	cvar = NULL;
	// [EN] Live cvar sync enabled by default. / [RU] Живая синхронизация с cvar по умолчанию включена.
	liveUpdate = true;
	// [EN] Editing allowed by default. / [RU] Редактирование по умолчанию разрешено.
	readonly = false;

	// [EN] Allocate the child slider that will become the vertical scrollbar in InitScroller(). / [RU] Выделить дочерний ползунок, который станет вертикальной полосой прокрутки в InitScroller().
	scroller = new idSliderWindow(dc, gui);
}


/*
====================
[EN] idEditWindow::idEditWindow (with device context)
     Constructor used by the GUI loader: initializes the base idWindow with
     the device context `d` and owner GUI `g`, redundantly re-stores dc and gui
     and calls CommonInit() (defaults + scrollbar allocation). The window is not
     parsed or focusable until Parse()/PostParse() run.
[RU] idEditWindow::idEditWindow (с контекстом устройства)
     Конструктор для загрузчика GUI: инициализирует базовый idWindow контекстом
     устройства `d` и владеющим GUI `g`, повторно сохраняет dc и gui и вызывает
     CommonInit() (значения по умолчанию + создание полосы прокрутки). Окно не
     разобрано и не фокусируемо, пока не выполнится Parse()/PostParse().
@param d [EN] Device context for drawing text/caret / [RU] Контекст устройства для рисования текста/каретки
@param g [EN] Owning local user interface / [RU] Владеющий локальный интерфейс
[EN] In the game: creates edit boxes while loading .gui screens (console-like
     fields, password prompts, name entry). No direct gameplay effect.
[RU] В игре: создаёт поля ввода при загрузке .gui-экранов (поля ввода, запрос
     пароля, ввод имени). Прямого влияния на геймплей нет.
====================
*/
idEditWindow::idEditWindow( idDeviceContext *d, idUserInterfaceLocal *g ) : idWindow(d, g) {
	// [EN] Store the drawing device context (already stored by base constructor). / [RU] Сохранить контекст устройства для рисования (уже сохранён базовым конструктором).
	dc = d;
	// [EN] Store the owning GUI pointer. / [RU] Сохранить указатель владеющего GUI.
	gui = g;
	// [EN] Apply edit-window defaults and create the scrollbar object. / [RU] Применить умолчания поля ввода и создать объект полосы прокрутки.
	CommonInit();
}

/*
====================
[EN] idEditWindow::idEditWindow (GUI-only form)
     Constructor that initializes idWindow with just the owner GUI `g`: the
     base class sets dc = NULL in that form, then gui = g is stored and
     CommonInit() runs. Consequently the scroller is created with a NULL device
     context until SetDC() supplies one; drawn through dc->DrawText the window
     requires a dc assigned later.
[RU] idEditWindow::idEditWindow (форма только с GUI)
     Конструктор, инициализирующий idWindow только владеющим GUI `g`: в этой
     форме базовый класс ставит dc = NULL, затем сохраняется gui = g и
     вызывается CommonInit(). Поэтому ползунок создаётся с NULL-контекстом до
     вызова SetDC(); для рисования через dc->DrawText окну нужен назначенный
     позже dc.
@param g [EN] Owning local user interface / [RU] Владеющий локальный интерфейс
[EN] In the game: alternate construction form (GUI editor/embedded use); the
     field behaves like a normal edit box once a device context is set.
[RU] В игре: альтернативная форма создания (редактор GUI/встроенное
     использование); поле ведёт себя как обычное после назначения контекста.
====================
*/
idEditWindow::idEditWindow( idUserInterfaceLocal *g ) : idWindow(g) {
	// [EN] Store owning GUI (dc stays NULL until SetDC). / [RU] Сохранить владеющий GUI (dc остаётся NULL до SetDC).
	gui = g;
	// [EN] Apply defaults and allocate the scroller. / [RU] Применить умолчания и выделить полосу прокрутки.
	CommonInit();
}

/*
====================
[EN] idEditWindow::~idEditWindow
     Destructor is empty in the original code. The scrollbar `scroller` is
     inserted as a child of this window in InitScroller() (called from
     PostParse), so in the normal parsed-window path idWindow's destructor
     (CleanUp -> children.DeleteContents(true)) deletes it. If PostParse never
     ran (e.g. parse failed before it), the scroller allocated in CommonInit
     would leak because it was never added to children.
[RU] idEditWindow::~idEditWindow
     В оригинале деструктор пуст. Полоса прокрутки `scroller` вставляется
     дочерним окном в InitScroller() (вызывается из PostParse), поэтому в
     обычном пути idWindow::~idWindow (CleanUp -> children.DeleteContents(true))
     удаляет её. Если PostParse не выполнялся (например, разбор упал раньше),
     полоса, выделенная в CommonInit, утекла бы, так как не попала в children.
[EN] In the game: frees an edit field when its GUI screen is unloaded; no
     direct gameplay effect.
[RU] В игре: освобождает поле ввода при выгрузке GUI-экрана; прямого влияния
     на геймплей нет.
====================
*/
idEditWindow::~idEditWindow() {

}

/*
====================
[EN] idEditWindow::GainFocus
     Overrides the empty idWindow::GainFocus(). When this field receives
     keyboard focus, it puts the caret at the end of the current text
     (cursorPos = text.Length()) and calls EnsureCursorVisible() so the end of
     the text is scrolled into view. The base implementation is not called.
[RU] idEditWindow::GainFocus
     Переопределяет пустой idWindow::GainFocus(). При получении фокуса ввода
     поле ставит каретку в конец текущего текста (cursorPos = text.Length()) и
     вызывает EnsureCursorVisible(), чтобы конец текста был прокручен в
     видимую область. Базовая реализация не вызывается.
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: when a player clicks/tabs into an input box or settings
     field, the caret jumps to the end so typing appends to existing text;
     affects only UI text entry, not the 3D world.
[RU] В игре: когда игрок кликает/переходит в поле ввода или настройку, каретка
     прыгает в конец, чтобы ввод дописывался к существующему тексту; влияет
     только на ввод в UI, не на 3D-мир.
====================
*/
void idEditWindow::GainFocus() {
	// [EN] Place the caret after the last character of the text. / [RU] Поставить каретку после последнего символа текста.
	cursorPos = text.Length();
	// [EN] Recalculate scroll offsets so the caret is visible. / [RU] Пересчитать сдвиги прокрутки, чтобы каретка была видна.
	EnsureCursorVisible();
}

/*
====================
[EN] idEditWindow::Draw
     Renders the edit field every frame (called from idWindow::Redraw through
     the desktop tree):
       1) starts with color = foreColor;
       2) calls UpdateCvar(true) so a live cvar's current text is read into
          `text` before drawing;
       3) if text length changed since the last Draw (lastTextLength), resets
          scroller value to 0, calls EnsureCursorVisible() and remembers the
          new length;
       4) if password is true, builds `pass` with one '*' per byte of text so
          the same caret index works, and draws that; otherwise draws text;
       5) clamps cursorPos to text length;
       6) copies textRect into rect, shifts rect.x left by paintOffset and
          widens rect.w by paintOffset (horizontal scroll of non-wrapped text);
       7) in wrap mode when scroller->GetHigh() > 0 (more lines than fit):
          computes lineHeight = GetMaxCharHeight() + 5, shifts rect.y up by
          scroller->GetValue() * lineHeight, subtracts sizeBias from rect.w
          (space for the scrollbar) and sets rect.h to total wrapped height;
       8) if hover, events enabled and the pointer is inside this window, uses
          hoverColor; otherwise clears hover; when the window has WIN_FOCUS it
          uses hoverColor regardless;
       9) calls the 7-argument idDeviceContext::DrawText with align 0
          (ALIGN_LEFT), color, rect, wrap and caret index (cursorPos when
          focused, -1 when not focused so no caret is drawn).
     The override does not call idWindow::Draw (so textShadow and the gui_edit
     coordinate overlay of the base are not used) and dereferences dc without
     a NULL check (dc is normally assigned by PostParse/SetDC).
[RU] idEditWindow::Draw
     Рисует поле ввода каждый кадр (вызывается из idWindow::Redraw по дереву
     desktop):
       1) начальный цвет color = foreColor;
       2) вызывает UpdateCvar(true), чтобы актуальный текст живого cvar был
          прочитан в `text` перед отрисовкой;
       3) если длина текста изменилась с прошлого Draw (lastTextLength):
          сбрасывает значение scroller в 0, вызывает EnsureCursorVisible() и
          запоминает новую длину;
       4) если password истинно, строит `pass` из одного '*' на каждый байт
          текста (индекс каретки сохраняется) и рисует его; иначе рисует text;
       5) ограничивает cursorPos длиной текста;
       6) копирует textRect в rect, сдвигает rect.x влево на paintOffset и
          увеличивает rect.w на paintOffset (горизонтальная прокрутка текста);
       7) в режиме wrap при scroller->GetHigh() > 0 (строк больше, чем влезает):
          lineHeight = GetMaxCharHeight() + 5, rect.y сдвигается вверх на
          scroller->GetValue() * lineHeight, rect.w уменьшается на sizeBias
          (место под полосу прокрутки), rect.h = полная высота всех строк
          переноса;
       8) при наведении, включённых событиях и курсоре внутри окна берётся
          hoverColor; иначе hover сбрасывается; при флаге WIN_FOCUS цвет
          hoverColor используется всегда;
       9) вызывает 7-аргументный idDeviceContext::DrawText с выравниванием 0
          (ALIGN_LEFT), цветом, rect, wrap и индексом каретки (cursorPos при
          фокусе, -1 без фокуса — тогда каретка не рисуется).
     Переопределение не вызывает idWindow::Draw (поэтому textShadow и
     отладочная отрисовка координат gui_edit базового класса не работают) и
     разыменовывает dc без проверки на NULL (dc обычно назначается в
     PostParse/SetDC).
@param time [EN] Current GUI time in milliseconds (unused; DrawEditCursor uses com_ticNumber for blinking) / [RU] Текущее время GUI в миллисекундах (не используется; мерцание каретки в DrawEditCursor идёт от com_ticNumber)
@param x [EN] Parent-relative x offset (unused; textRect is used) / [RU] Смещение x относительно родителя (не используется; берётся textRect)
@param y [EN] Parent-relative y offset (unused; textRect is used) / [RU] Смещение y относительно родителя (не используется; берётся textRect)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: displays the current text in input boxes, settings fields,
     password prompts and wrapped fields, with a blinking caret (glyph '_' in
     overstrike mode or '|' in insert mode) when focused; purely visual UI, it
     does not change text or the 3D world (except the cvar read in step 2,
     which copies a cvar value into the field's text).
[RU] В игре: показывает текущий текст в полях ввода, настройках, запросах пароля
     и многострочных полях, с мигающей кареткой (символ '_' в режиме замены или
     '|' в режиме вставки) при фокусе; чисто визуальный UI, текст и 3D-мир не
     меняет (кроме чтения cvar в шаге 2, которое копирует значение cvar в текст
     поля).
====================
*/
void idEditWindow::Draw( int time, float x, float y ) {
	// [EN] Start with the window's foreground color for the text. / [RU] Начать с цвета текста окна (foreColor).
	idVec4 color = foreColor;

	// [EN] Read the bound cvar into `text` if liveUpdate is enabled (non-forced). / [RU] Прочитать привязанный cvar в `text`, если включён liveUpdate (без форсирования).
	UpdateCvar( true );

	// [EN] Current text length in bytes/characters. / [RU] Текущая длина текста в байтах/символах.
	int len = text.Length();
	// [EN] Text length changed since the previous Draw call? / [RU] Длина текста изменилась с прошлого вызова Draw?
	if ( len != lastTextLength ) {
		// [EN] Reset vertical scrollbar to the top when the text length changes. / [RU] Сбросить вертикальную прокрутку в начало при изменении длины текста.
		scroller->SetValue( 0.0f );
		// [EN] Recompute horizontal offset/line breaks/scroll range for the new text. / [RU] Пересчитать горизонтальный сдвиг/разбиение на строки/диапазон прокрутки для нового текста.
		EnsureCursorVisible();
		// [EN] Remember this text length for future change detection. / [RU] Запомнить эту длину текста для будущего определения изменений.
		lastTextLength = len;
	}
	// [EN] Text scale factor used for drawing and metric calculations. / [RU] Масштаб текста для отрисовки и расчёта метрик.
	float scale = textScale;

	// [EN] Temporary masked string used when password mode is on. / [RU] Временная маскированная строка для режима пароля.
	idStr		pass;
	// [EN] Pointer to the characters actually drawn (pass or text). / [RU] Указатель на реально рисуемые символы (pass или text).
	const char* buffer;
	// [EN] Password mode: hide the real characters. / [RU] Режим пароля: скрыть настоящие символы.
	if ( password ) {
		// [EN] Walk the original text as a C string. / [RU] Пройти исходный текст как C-строку.
		const char* temp = text;
		// [EN] Iterate over every non-NUL byte of text. / [RU] Идти по каждому ненулевому байту текста.
		for ( ; *temp; temp++ )	{
			// [EN] Add one '*' per original character (same length, so cursorPos stays aligned). / [RU] Добавить один '*' на каждый исходный символ (длина та же, cursorPos остаётся согласован).
			pass += "*";
		}
		// [EN] Draw the asterisk mask instead of the real text. / [RU] Рисовать маску из звёздочек вместо настоящего текста.
		buffer = pass;
	} else {
		// [EN] Normal mode: draw the real text. / [RU] Обычный режим: рисовать настоящий текст.
		buffer = text;
	}

	// [EN] If the text shrank below the caret, pull the caret back. / [RU] Если текст стал короче каретки, вернуть каретку назад.
	if ( cursorPos > len ) {
		// [EN] Clamp caret index to the text end (drawing only; does not call EnsureCursorVisible here). / [RU] Ограничить индекс каретки концом текста (только для отрисовки; EnsureCursorVisible здесь не вызывается).
		cursorPos = len;
	}

	// [EN] Working copy of the text rectangle for drawing. / [RU] Рабочая копия прямоугольника текста для отрисовки.
	idRectangle rect = textRect;

	// [EN] Shift drawing left by paintOffset (horizontal scroll for single-line mode). / [RU] Сдвинуть отрисовку влево на paintOffset (горизонтальная прокрутка однострочного режима).
	rect.x -= paintOffset;
	// [EN] Widen rect by the same amount so its right boundary stays at textRect's right edge. / [RU] Увеличить ширину на ту же величину, чтобы правая граница осталась на правом краю textRect.
	rect.w += paintOffset;

	// [EN] Wrap mode with more lines than fit: apply vertical scroll and reserve space for the scrollbar. / [RU] Режим переноса и строк больше, чем влезает: применить вертикальную прокрутку и оставить место под полосу прокрутки.
	if ( wrap && scroller->GetHigh() > 0.0f ) {
		// [EN] Height of one wrapped line including the 5px inter-line gap; GetMaxCharHeight() also applies the font. / [RU] Высота одной строки переноса с учётом 5px межстрочного промежутка; GetMaxCharHeight() также применяет шрифт.
		float lineHeight = GetMaxCharHeight( ) + 5;
		// [EN] Scroll text upward by scroller value (top visible line index) times line height. / [RU] Сдвинуть текст вверх на значение ползунка (индекс верхней видимой строки) на высоту строки.
		rect.y -= scroller->GetValue() * lineHeight;
		// [EN] Subtract scrollbar thickness so text does not draw over the vertical scrollbar. / [RU] Вычесть толщину полосы прокрутки, чтобы текст не рисовался поверх неё.
		rect.w -= sizeBias;
		// [EN] Height of all wrapped lines combined (breaks.Num() break indices => breaks.Num()+1 lines). / [RU] Высота всех строк переноса вместе (breaks.Num() индексов переносов => breaks.Num()+1 строк).
		rect.h = ( breaks.Num() + 1 ) * lineHeight;
	}

	// [EN] Mouse-hover highlight only if hover is active, events are enabled and the pointer is inside the window. / [RU] Подсветка наведения только если hover активен, события включены и курсор внутри окна.
	if ( hover && !noEvents && Contains(gui->CursorX(), gui->CursorY()) ) {
		// [EN] Use the hover highlight color. / [RU] Использовать цвет подсветки при наведении.
		color = hoverColor;
	} else {
		// [EN] Not hovered anymore (pointer left, events disabled or hover flag cleared). / [RU] Наведение завершено (курсор ушёл, события отключены или флаг hover сброшен).
		hover = false;
	}
	// [EN] Focused field is always highlighted so the player sees where typing goes. / [RU] Поле в фокусе всегда подсвечивается, чтобы игрок видел, куда идёт ввод.
	if ( flags & WIN_FOCUS ) {
		// [EN] Focused color is the same highlight color. / [RU] Цвет в фокусе — тот же цвет подсветки.
		color = hoverColor;
	}

	// [EN] Draw text (or '*' mask) left-aligned inside rect; in wrap mode DrawText wraps and handles caret line breaks, and draws the blinking caret at cursorPos only when focused (-1 hides it). / [RU] Нарисовать текст (или маску '*') по левому краю rect; в режиме wrap DrawText переносит строки и обрабатывает каретку на переносах, рисуя мигающую каретку в cursorPos только при фокусе (-1 скрывает её).
	dc->DrawText( buffer, scale, 0, color, rect, wrap, (flags & WIN_FOCUS) ? cursorPos : -1);
}

/*
====================
[EN] idEditWindow::HandleEvent
     Processes one input event for this text field and returns a command
     string for the game/UI to execute (the window's `cmd` member, which GUI
     scripts fill via `set cmd ...` / `runScript`, or an empty string).
     Behaviour:
       - `buffer` is a function-static char[MAX_EDITFIELD] (4096 bytes) SHARED
         by all edit windows and calls (not reentrant); the current text is
         copied into it with idStr::Copynz (up to 4095 chars + NUL).
       - In wrap mode idWindow::HandleEvent(event, updateVisuals) is called
         first for proper focus/capture handling on embedded children; if it
         returns a non-empty command, that is returned immediately. (The base
         call also resets this window's cmd to "", runs desktop/time events
         and routes to children.)
       - Events other than SE_CHAR and SE_KEY are ignored (returns ret = "").
       - SE_CHAR (typed character, evValue = character code, evValue2 = 0 on
         Win32 WM_CHAR):
           * ignores the console-key characters (Sys_GetConsoleKey false/true);
           * sets *updateVisuals = true if non-NULL (even if the char is later
             rejected as readonly/non-printable/numeric-limited);
           * caps the working `len` at maxChars if the text is longer;
           * if (key == K_ENTER || key == K_KP_ENTER) && event->evValue2: runs
             ON_ACTION then ON_ENTER and returns cmd (normally not taken for
             WM_CHAR events because evValue2 is 0; Enter is handled as SE_KEY);
           * if key == K_ESCAPE: runs ON_ESC and returns cmd (no evValue2 test);
           * readonly: stop here, return "";
           * key == 8 (Ctrl-H, 'h'-'a'+1) or K_BACKSPACE (127): if cursorPos>0,
             deletes at cursorPos-1 (at/after end: truncates buffer[len-1]=0 and
             moves cursor to len-1; otherwise memmove left), updates text from
             buffer, writes text to cvar via UpdateCvar(false), runs ON_ACTION,
             returns "" (cursorPos==0 changes nothing);
           * ignores non-printable characters, except that when wrap is true
             Enter/KP_ENTER is allowed through and inserted like a character
             (CR/LF acts as a line break in wrapped text);
           * numeric: rejects anything except '0'..'9' and '.';
           * overstrike mode (dc->GetOverStrike()): if maxChars && cursorPos >=
             maxChars returns ""; otherwise overwrites buffer[cursorPos];
           * insert mode: rejects if len == MAX_EDITFIELD-1 or
             (maxChars && len >= maxChars); otherwise memmove shifts the tail
             (including NUL) one byte right;
           * writes buffer[cursorPos] = key, copies buffer into text, calls
             UpdateCvar(false) (writes cvar when liveUpdate is on), runs
             ON_ACTION, advances cursorPos while cursorPos < len+1 and calls
             EnsureCursorVisible(). Returns "" even if ON_ACTION queued
             commands into cmd.
       - SE_KEY with evValue2 != 0 (key down, evValue = K_* key code):
           * sets *updateVisuals = true;
           * K_DEL deletes the char at cursorPos (not when readonly), Shift-left
             memmove, updates text/cvar, runs ON_ACTION, returns "" (ret);
           * K_RIGHTARROW / K_LEFTARROW move the caret one char, or with Ctrl
             (idKeyInput::IsDown(K_CTRL)) jump over the next/previous word
             (spaces then word / word start); returns ret;
           * K_HOME: with Ctrl, cursorLine <= 0 or cursorLine >= breaks.Num()
             goes to 0, otherwise to breaks[cursorLine];
           * K_END: with Ctrl, cursorLine < -1 or cursorLine >=
             breaks.Num()-1 goes to len, otherwise to breaks[cursorLine+1]-1;
           * K_INS toggles the device context's shared overstrike mode unless
             readonly;
           * K_DOWNARROW / K_UPARROW: with Ctrl change scroller value by +/-1;
             otherwise move between wrapped lines keeping the column offset
             (breaks[cursorLine +/- 1] + offset) and call EnsureCursorVisible();
           * K_ENTER / K_KP_ENTER: runs ON_ACTION then ON_ENTER, returns cmd;
           * K_ESCAPE: runs ON_ESC, returns cmd;
           * applies even to readonly fields for Enter/Esc/navigation/Ins? Ins is
             blocked, edits are blocked; returns cmd/ret accordingly.
       - SE_KEY with evValue2 == 0 (key release):
           * Enter/KP_ENTER release: runs ON_ENTERRELEASE, returns cmd;
           * any other release: runs ON_ACTIONRELEASE, returns "" (ret);
           * updateVisuals is not set here.
     Quirks of the original: `event` is dereferenced without a NULL check;
     updateVisuals may be NULL; when wrap is false this override never calls
     idWindow::HandleEvent, which is the only place that resets cmd for this
     window to "", so cmd can carry over between events and repeated returns
     (scripts append with " ; " through AddCommand); Enter in the SE_CHAR
     branch requires evValue2, which WM_CHAR SE_CHAR events leave at 0.
[RU] idEditWindow::HandleEvent
     Обрабатывает одно событие ввода для текстового поля и возвращает строку
     команд для игры/UI (член окна `cmd`, заполняемый GUI-скриптами через
     `set cmd ...` / `runScript`, либо пустую строку). Поведение:
       - `buffer` — статический на функцию char[MAX_EDITFIELD] (4096 байт),
         ОБЩИЙ для всех полей ввода и вызовов (не реентерабельный); текущий
         текст копируется в него через idStr::Copynz (до 4095 символов + NUL).
       - В режиме wrap сначала вызывается idWindow::HandleEvent(event,
         updateVisuals) для корректного фокуса/захвата дочерних детей; если он
         вернул непустую команду — она сразу возвращается. (Базовый вызов также
         сбрасывает cmd окна в "", обрабатывает события desktop/времени и
         маршрутизирует детям.)
       - События кроме SE_CHAR и SE_KEY игнорируются (возвращается ret = "").
       - SE_CHAR (введённый символ, evValue = код символа, evValue2 = 0 в
         WM_CHAR на Win32):
           * игнорирует символы клавиши консоли (Sys_GetConsoleKey false/true);
           * ставит *updateVisuals = true, если указатель не NULL (даже если
             символ затем отбракован readonly/непечатным/лимитом numeric);
           * ограничивает рабочую `len` значением maxChars, если текст длиннее;
           * если (key == K_ENTER || key == K_KP_ENTER) && event->evValue2:
             запускает ON_ACTION, затем ON_ENTER и возвращает cmd (для WM_CHAR
             обычно не срабатывает, т.к. evValue2 = 0; Enter обрабатывается как
             SE_KEY);
           * если key == K_ESCAPE: запускает ON_ESC и возвращает cmd (без
             проверки evValue2);
           * readonly: дальше не идёт, возвращает "";
           * key == 8 (Ctrl-H, 'h'-'a'+1) или K_BACKSPACE (127): при cursorPos>0
             удаляет символ в cursorPos-1 (в конце/за концом: обрезает
             buffer[len-1]=0 и ставит курсор в len-1; иначе memmove влево),
             обновляет text из buffer, пишет текст в cvar через
             UpdateCvar(false), запускает ON_ACTION и возвращает "" (при
             cursorPos==0 ничего не меняет);
           * отбрасывает непечатные символы, кроме случая wrap == true, где
             Enter/KP_ENTER пропускается и вставляется как обычный символ (CR/LF
             работает как перенос строки в тексте с переносом);
           * numeric: запрещает всё, кроме '0'..'9' и '.';
           * режим замены (dc->GetOverStrike()): если maxChars && cursorPos >=
             maxChars — возвращает ""; иначе перезаписывает buffer[cursorPos];
           * режим вставки: отказ, если len == MAX_EDITFIELD-1 или
             (maxChars && len >= maxChars); иначе memmove сдвигает хвост
             (включая NUL) на байт вправо;
           * записывает buffer[cursorPos] = key, копирует buffer в text,
             вызывает UpdateCvar(false) (пишет cvar при живом liveUpdate),
             запускает ON_ACTION, увеличивает cursorPos пока cursorPos < len+1
             и вызывает EnsureCursorVisible(). Возвращает "", даже если
             ON_ACTION добавил команды в cmd.
       - SE_KEY с evValue2 != 0 (нажатие, evValue = код клавиши K_*):
           * ставит *updateVisuals = true;
           * K_DEL удаляет символ в cursorPos (если не readonly), сдвигает хвост
             memmove влево, обновляет text/cvar, запускает ON_ACTION, возвращает
             "" (ret);
           * K_RIGHTARROW / K_LEFTARROW двигают каретку на символ либо с Ctrl
             (idKeyInput::IsDown(K_CTRL)) перепрыгивают следующее/предыдущее
             слово (пробелы затем слово / начало слова); возвращают ret;
           * K_HOME: с Ctrl, при cursorLine <= 0 или cursorLine >= breaks.Num()
             ставит 0, иначе breaks[cursorLine];
           * K_END: с Ctrl, при cursorLine < -1 или cursorLine >=
             breaks.Num()-1 ставит len, иначе breaks[cursorLine+1]-1;
           * K_INS переключает общий режим замены контекста устройства, если не
             readonly;
           * K_DOWNARROW / K_UPARROW: с Ctrl меняют значение полосы на +/-1;
             иначе переходят между строками переноса, сохраняя смещение колонки
             (breaks[cursorLine +/- 1] + offset), и вызывают EnsureCursorVisible();
           * K_ENTER / K_KP_ENTER: запускает ON_ACTION, затем ON_ENTER, возвращает
             cmd;
           * K_ESCAPE: запускает ON_ESC, возвращает cmd;
           * для readonly поля Enter/Esc и навигация всё равно работают, Ins
             заблокирован; возвращается cmd/ret.
       - SE_KEY с evValue2 == 0 (отпускание):
           * отпускание Enter/KP_ENTER: запускает ON_ENTERRELEASE, возвращает cmd;
           * любое другое отпускание: запускает ON_ACTIONRELEASE, возвращает ""
             (ret);
           * updateVisuals здесь не выставляется.
     Особенности оригинала: `event` разыменовывается без проверки на NULL;
     updateVisuals может быть NULL; при wrap == false переопределение никогда не
     вызывает idWindow::HandleEvent — единственное место, сбрасывающее cmd этого
     окна в "", поэтому cmd может переходить между событиями и возвращаться
     повторно (скрипты дописывают через " ; " в AddCommand); Enter в ветке
     SE_CHAR требует evValue2, а у SE_CHAR из WM_CHAR он равен 0.
@param event [EN] Input event (must be non-NULL; SE_CHAR or SE_KEY are handled) / [RU] Событие ввода (не NULL; обрабатываются SE_CHAR или SE_KEY)
@param updateVisuals [EN] Optional output flag set when text/caret/state changed / [RU] Необязательный выходной флаг: текст/каретка/состояние изменились
@return [EN] Command string (cmd) or "" / ret (never NULL; points to a static member/string) / [RU] Строка команд (cmd) либо "" / ret (никогда NULL; указывает на член окна/строковый литерал)
[EN] In the game: makes every input field work - typing names/numbers/passwords
     (characters inserted in the static buffer, '*' masking happens only on
     screen), Backspace/Delete, arrows/word navigation, Home/End, Ins
     insert/overwrite, wrapped multi-line editing with scrolling, and
     Enter/Esc actions through ON_ACTION/ON_ENTER/ON_ESC/ON_ACTIONRELEASE/
     ON_ENTERRELEASE scripts. Every edit calls UpdateCvar(false), so a field
     bound to a cvar (liveUpdate on) immediately changes engine settings such
     as render/sound options; returned cmd strings are executed by game/UI code
     (menu commands, sounds, map start, etc.), which is how UI input affects
     gameplay. It does not move the player or edit the 3D world directly.
[RU] В игре: заставляет работать любое поле ввода — набор имён/чисел/паролей
     (символы вставляются в статический буфер, маскировка '*' только на
     экране), Backspace/Delete, стрелки/переход по словам, Home/End, Ins
     вставка/замена, многострочный текст с прокруткой и действия Enter/Esc через
     скрипты ON_ACTION/ON_ENTER/ON_ESC/ON_ACTIONRELEASE/ON_ENTERRELEASE. Каждое
     изменение вызывает UpdateCvar(false), поэтому поле, привязанное к cvar
     (при включённом liveUpdate), сразу меняет настройки движка вроде графики/
     звука; возвращённые строки cmd исполняются кодом игры/UI (команды меню,
     звуки, запуск карты и т.п.) — так ввод в UI влияет на геймплей. Игрока не
     двигает и 3D-мир напрямую не редактирует.
====================
*/
/*
=============
idEditWindow::HandleEvent
=============
*/
const char *idEditWindow::HandleEvent(const sysEvent_t *event, bool *updateVisuals) {
	// [EN] Function-static input buffer shared by all edit windows: holds the working copy of the text for this event (4096 bytes incl. NUL). / [RU] Статический на функцию буфер ввода, общий для всех полей: рабочая копия текста на это событие (4096 байт с NUL).
	static char buffer[ MAX_EDITFIELD ];
	// [EN] Default return value: empty command string. / [RU] Возвращаемое значение по умолчанию: пустая строка команд.
	const char *ret = "";

	// [EN] Wrap mode: call the base window first so focus/capture and embedded children work normally. / [RU] Режим переноса: сначала вызвать базовое окно, чтобы корректно работали фокус/захват и вложенные дети.
	if ( wrap ) {
		// [EN] Existing comment translation: "need to call this to allow proper focus and capturing on embedded children" - the base call routes focus/capture/children and clears cmd before our wrap processing. / [RU] Перевод существующего комментария: «нужно вызвать это, чтобы обеспечить правильный фокус и захват на вложенных детях» — базовый вызов обрабатывает фокус/захват/детей и сбрасывает cmd перед нашей обработкой wrap.
		// need to call this to allow proper focus and capturing on embedded children
		// [EN] Let idWindow process the event (it also clears this window's cmd and handles desktop/time/child routing). / [RU] Позволить idWindow обработать событие (он также сбрасывает cmd окна и обрабатывает desktop/время/маршрутизацию детям).
		ret = idWindow::HandleEvent( event, updateVisuals );
		// [EN] Base produced a non-empty command? / [RU] Базовый класс вернул непустую команду?
		if ( ret && *ret ) {
			// [EN] Forward it immediately without further editing; otherwise wrap processing continues. / [RU] Сразу вернуть её без дальнейшего редактирования; иначе обработка wrap продолжается.
			return ret;
		}
	}

	// [EN] Only character and key events interest an edit field; mouse etc. are ignored. / [RU] Полю ввода интересны только символьные события и события клавиш; мышь и прочие игнорируются.
	if ( ( event->evType != SE_CHAR && event->evType != SE_KEY ) ) {
		// [EN] Ignore the event and return the empty ret string. / [RU] Игнорировать событие и вернуть пустую строку ret.
		return ret;
	}

	// [EN] Copy current text into the static working buffer (bounded by buffer size, NUL-terminated). / [RU] Скопировать текущий текст в статический рабочий буфер (с ограничением размера и завершающим NUL).
	idStr::Copynz( buffer, text.c_str(), sizeof( buffer ) );
	// [EN] evValue: character code for SE_CHAR or key code (K_*) for SE_KEY. / [RU] evValue: код символа для SE_CHAR или код клавиши (K_*) для SE_KEY.
	int key = event->evValue;
	// [EN] Current text length in bytes/characters. / [RU] Текущая длина текста в байтах/символах.
	int len = text.Length();

	// [EN] Branch 1: SE_CHAR - a typed character (or numeric keypad character). / [RU] Ветка 1: SE_CHAR — введённый символ (или символ цифровой клавиатуры).
	if ( event->evType == SE_CHAR ) {
		// [EN] Ignore the console toggle key characters (normal or shifted) so they never appear in the field. / [RU] Игнорировать символы клавиши открытия консоли (обычной или со сдвигом), чтобы они не попадали в поле.
		if ( event->evValue == Sys_GetConsoleKey( false ) || event->evValue == Sys_GetConsoleKey( true ) ) {
			// [EN] Console key char: leave text untouched and return "". / [RU] Символ клавиши консоли: не менять текст и вернуть "".
			return "";
		}

		// [EN] Ask callers to update visuals if they passed an output flag. / [RU] Попросить вызывающих обновить картинку, если передан выходной флаг.
		if ( updateVisuals ) {
			// [EN] Mark visuals as changed (set before later rejection checks, so may stay true even when char is ignored). / [RU] Пометить картинку изменённой (ставится до проверок отказа, поэтому может остаться true даже для отброшенного символа).
			*updateVisuals = true;
		}

		// [EN] Defensive cap: if text already exceeds maxChars, limit the effective working length. / [RU] Защитное ограничение: если текст уже длиннее maxChars, ограничить рабочую длину.
		if ( maxChars && len > maxChars ) {
			// [EN] Clamp effective len to maxChars (note: buffer itself still contains the full original string). / [RU] Ограничить рабочую len значением maxChars (сам buffer по-прежнему содержит полную исходную строку).
			len = maxChars;
		}

		// [EN] Enter/KP Enter on a character event: only if evValue2 != 0 (WM_CHAR SE_CHAR events carry evValue2=0, so normally not taken here; SE_KEY handles Enter). / [RU] Enter/KP Enter в символьном событии: только при evValue2 != 0 (у SE_CHAR из WM_CHAR evValue2=0, поэтому здесь обычно не срабатывает; Enter обрабатывает SE_KEY).
		if ( ( key == K_ENTER || key == K_KP_ENTER ) && event->evValue2 ) {
			// [EN] Run the field's ON_ACTION script list before Enter handling. / [RU] Запустить список скриптов ON_ACTION поля перед обработкой Enter.
			RunScript( ON_ACTION );
			// [EN] Run the field's ON_ENTER script list. / [RU] Запустить список скриптов ON_ENTER поля.
			RunScript( ON_ENTER );
			// [EN] Return command string accumulated by scripts in cmd. / [RU] Вернуть строку команд, накопленную скриптами в cmd.
			return cmd;
		}

		// [EN] Escape character: run ON_ESC and return its command (works even for readonly fields). / [RU] Символ Escape: запустить ON_ESC и вернуть его команду (работает даже для readonly полей).
		if ( key == K_ESCAPE ) {
			// [EN] Run the ON_ESC script list (e.g. cancel/back action in menus). / [RU] Запустить список скриптов ON_ESC (например, отмена/назад в меню).
			RunScript( ON_ESC );
			// [EN] Return commands queued in cmd. / [RU] Вернуть команды, поставленные в cmd.
			return cmd;
		}

		// [EN] Readonly field: reject all text modifications after Enter/Esc handling. / [RU] Поле только для чтения: отклонить любые изменения текста после обработки Enter/Esc.
		if ( readonly ) {
			// [EN] Return empty command. / [RU] Вернуть пустую команду.
			return "";
		}

		// [EN] Existing inline comment translation: "ctrl-h is backspace" - Ctrl-H (ASCII 8) or K_BACKSPACE (127) triggers backspace deletion. / [RU] Перевод существующего комментария в строке: «ctrl-h — это backspace» — Ctrl-H (ASCII 8) или K_BACKSPACE (127) запускает удаление как Backspace.
		if ( key == 'h' - 'a' + 1 || key == K_BACKSPACE ) {	// ctrl-h is backspace
			// [EN] Only delete when the caret is not at the very beginning. / [RU] Удалять только когда каретка не в самом начале.
			if ( cursorPos > 0 ) {
				// [EN] Caret at or beyond the effective text end: remove the last character. / [RU] Каретка в конце или за концом рабочего текста: удалить последний символ.
				if ( cursorPos >= len ) {
					// [EN] Truncate the buffer by placing NUL at len-1 (works because buffer[len] is already NUL). / [RU] Обрезать буфер, поставив NUL в len-1 (работает, т.к. buffer[len] уже NUL).
					buffer[len - 1] = 0;
					// [EN] Move caret back to the new last character position (len-1). / [RU] Сдвинуть каретку к новой позиции последнего символа (len-1).
					cursorPos = len - 1;
				// [EN] Caret is in the middle/end of text: remove character before caret by shifting. / [RU] Каретка в середине/конце текста: удалить символ перед кареткой сдвигом.
				} else {
					// [EN] Shift bytes from cursorPos..NUL one position left over the deleted char at cursorPos-1. / [RU] Сдвинуть байты от cursorPos..NUL на позицию влево поверх удаляемого символа в cursorPos-1.
					memmove( &buffer[ cursorPos - 1 ], &buffer[ cursorPos ], len + 1 - cursorPos);
					// [EN] Caret follows the deletion one position left. / [RU] Каретка сдвигается на позицию влево вслед за удалением.
					cursorPos--;
				}

				// [EN] Store the edited buffer back into the idWinStr text (implicit const char* / idStr assignment). / [RU] Записать отредактированный буфер обратно в idWinStr text (неявное присваивание через const char*/idStr).
				text = buffer;
				// [EN] Push the new text to the bound cvar (if liveUpdate and cvar exist). / [RU] Отправить новый текст в привязанный cvar (если есть cvar и liveUpdate).
				UpdateCvar( false );
				// [EN] Notify scripts that the field content changed (ON_ACTION). / [RU] Уведомить скрипты об изменении содержимого поля (ON_ACTION).
				RunScript( ON_ACTION );
			}

			// [EN] Backspace always returns empty command (even if ON_ACTION queued something in cmd). / [RU] Backspace всегда возвращает пустую команду (даже если ON_ACTION что-то добавил в cmd).
			return "";
		}

		// [EN] Existing comment translation: "ignore any non printable chars (except enter when wrap is enabled)". / [RU] Перевод существующего комментария: «игнорировать любые непечатные символы (кроме Enter, когда включён перенос)».
		//
		// [EN] Existing comment translation (English line preserved below): non-printable characters are ignored; in wrap mode Enter is allowed to insert a line break. / [RU] Перевод существующего комментария (английская строка ниже сохранена): непечатные символы игнорируются; в режиме переноса Enter допускается для вставки переноса строки.
		// ignore any non printable chars (except enter when wrap is enabled)
		//
		// [EN] Wrap mode allows Enter/KP Enter through (empty branch -> inserted as CR/LF line break); other non-printable chars are rejected next. / [RU] Режим переноса пропускает Enter/KP Enter (пустая ветка -> вставляется как перенос CR/LF); остальные непечатные символы отбрасываются следующей проверкой.
		if ( wrap && (key == K_ENTER || key == K_KP_ENTER) ) {
		// [EN] Not allowed above: drop control/non-printable characters (CharIsPrintable allows 0x20..0x7E and 0xA1..0xFF). / [RU] Не разрешено выше: отбросить управляющие/непечатные символы (CharIsPrintable допускает 0x20..0x7E и 0xA1..0xFF).
		} else if ( !idStr::CharIsPrintable( key ) ) {
			// [EN] Reject non-printable char. / [RU] Отклонить непечатный символ.
			return "";
		}

		// [EN] Numeric-only field? / [RU] Числовое поле?
		if ( numeric ) {
			// [EN] Allow only digits '0'..'9' and decimal point '.' (no sign, exponent, etc.). / [RU] Разрешить только цифры '0'..'9' и точку '.' (без знака, экспоненты и т.п.).
			if ( ( key < '0' || key > '9' ) && key != '.' ) {
				// [EN] Reject other characters in numeric mode. / [RU] Отклонить прочие символы в числовом режиме.
				return "";
			}
		}

		// [EN] Overstrike (replace) mode vs insert mode: both use the shared device context's overStrikeMode flag toggled by Ins. / [RU] Режим замены vs режим вставки: оба смотрят общий флаг overStrikeMode контекста устройства, переключаемый Ins.
		if ( dc->GetOverStrike() ) {
			// [EN] Overstrike mode with maxChars limit: reject if the caret is already at/after the character limit. / [RU] Режим замены с лимитом maxChars: отказ, если каретка уже на/за лимитом символов.
			if ( maxChars && cursorPos >= maxChars ) {
				// [EN] No room to replace within the limit. / [RU] Нет места для замены в пределах лимита.
				return "";
			}
		// [EN] Insert mode: need to shift the tail one byte right first. / [RU] Режим вставки: сначала нужно сдвинуть хвост на байт вправо.
		} else {
			// [EN] Reject if buffer is full (len == MAX_EDITFIELD-1) or maxChars reached. / [RU] Отказ, если буфер полон (len == MAX_EDITFIELD-1) или достигнут maxChars.
			if ( ( len == MAX_EDITFIELD - 1 ) || ( maxChars && len >= maxChars ) ) {
				// [EN] No space for insertion. / [RU] Нет места для вставки.
				return "";
			}
			// [EN] Shift bytes from cursorPos..NUL (len+1-cursorPos bytes) one position right to open a slot at cursorPos. / [RU] Сдвинуть байты от cursorPos..NUL (len+1-cursorPos байт) на позицию вправо, освобождая место в cursorPos.
			memmove( &buffer[ cursorPos + 1 ], &buffer[ cursorPos ], len + 1 - cursorPos );
		}

		// [EN] Place the typed character at the caret (overwriting in overstrike mode or into the freed slot in insert mode). / [RU] Поместить введённый символ в позицию каретки (замена в overstrike или в освобождённый слот при вставке).
		buffer[ cursorPos ] = key;

		// [EN] Copy edited buffer into text. / [RU] Скопировать отредактированный буфер в text.
		text = buffer;
		// [EN] Write the new text into the bound cvar (when liveUpdate). / [RU] Записать новый текст в привязанный cvar (при liveUpdate).
		UpdateCvar( false );
		// [EN] Run ON_ACTION scripts after the character change. / [RU] Запустить скрипты ON_ACTION после изменения символа.
		RunScript( ON_ACTION );

		// [EN] Advance caret after the inserted char while still within len+1 positions. / [RU] Сдвинуть каретку после вставленного символа, пока она в пределах len+1 позиций.
		if ( cursorPos < len + 1 ) {
			// [EN] Move caret one character right. / [RU] Сдвинуть каретку на один символ вправо.
			cursorPos++;
		}
		// [EN] Recompute horizontal/vertical scroll so the caret stays visible after editing. / [RU] Пересчитать горизонтальную/вертикальную прокрутку, чтобы каретка осталась видимой после правки.
		EnsureCursorVisible();

	// [EN] Branch 2: SE_KEY with evValue2 != 0 - a key is pressed (evValue is K_* key code). Handles Delete, navigation, Ins and Enter/Esc. / [RU] Ветка 2: SE_KEY с evValue2 != 0 — клавиша нажата (evValue — код K_*). Обрабатывает Delete, навигацию, Ins и Enter/Esc.
	} else if ( event->evType == SE_KEY && event->evValue2 ) {

		// [EN] Only update callers' visual flag if provided. / [RU] Обновлять выходной флаг вызывающего только если он передан.
		if ( updateVisuals ) {
			// [EN] Key press may move the caret or change mode: request visual update. / [RU] Нажатие может сдвинуть каретку или сменить режим: запросить обновление картинки.
			*updateVisuals = true;
		}

		// [EN] Delete key: remove the character under the caret (forward delete). / [RU] Клавиша Delete: удалить символ под кареткой (удаление вперёд).
		if ( key == K_DEL ) {
			// [EN] Readonly fields cannot be deleted. / [RU] В readonly-полях удалять нельзя.
			if ( readonly ) {
				// [EN] Return empty ret. / [RU] Вернуть пустую строку ret.
				return ret;
			}
			// [EN] Delete only if the caret is before the end of the text (there is a character to its right). / [RU] Удалять только если каретка до конца текста (справа есть символ).
			if ( cursorPos < len ) {
				// [EN] Shift bytes from cursorPos+1..NUL left by one over the deleted char (len-cursorPos bytes include NUL). / [RU] Сдвинуть байты от cursorPos+1..NUL влево на один поверх удаляемого символа (len-cursorPos байт включают NUL).
				memmove( &buffer[cursorPos], &buffer[cursorPos + 1], len - cursorPos);
				// [EN] Copy edited buffer back into text. / [RU] Скопировать отредактированный буфер обратно в text.
				text = buffer;
				// [EN] Write updated text to bound cvar if liveUpdate. / [RU] Записать обновлённый текст в привязанный cvar при liveUpdate.
				UpdateCvar( false );
				// [EN] Run ON_ACTION scripts after deletion. / [RU] Запустить скрипты ON_ACTION после удаления.
				RunScript( ON_ACTION );
			}
			// [EN] Delete returns empty ret (not cmd), even if ON_ACTION queued commands. / [RU] Delete возвращает пустую строку ret (не cmd), даже если ON_ACTION добавил команды.
			return ret;
		}

		// [EN] Right arrow: move caret right by one char, or Ctrl+Right jumps to the next word. / [RU] Стрелка вправо: сдвиг каретки на символ вправо либо Ctrl+вправо — к следующему слову.
		if ( key == K_RIGHTARROW )  {
			// [EN] Only move if the caret is not past the last character. / [RU] Двигать только если каретка не за последним символом.
			if ( cursorPos < len ) {
				// [EN] Ctrl held: perform word-wise navigation. / [RU] Удерживается Ctrl: переход по словам.
				if ( idKeyInput::IsDown( K_CTRL ) ) {
					// [EN] Existing comment translation: "skip to next word" - first run to the end of the current word. / [RU] Перевод существующего комментария: «перейти к следующему слову» — сначала добежать до конца текущего слова.
					// skip to next word
					// [EN] Advance while the current buffer character is not a space. / [RU] Продвигаться, пока текущий символ буфера не пробел.
					while( ( cursorPos < len ) && ( buffer[ cursorPos ] != ' ' ) ) {
						// [EN] Step right. / [RU] Шаг вправо.
						cursorPos++;
					}

					// [EN] Then skip all spaces to land on the first char of the next word. / [RU] Затем пропустить все пробелы, чтобы встать на первый символ следующего слова.
					while( ( cursorPos < len ) && ( buffer[ cursorPos ] == ' ' ) ) {
						// [EN] Step right over a space. / [RU] Шаг вправо через пробел.
						cursorPos++;
					}
				// [EN] Without Ctrl: move by one character. / [RU] Без Ctrl: сдвиг на один символ.
				} else {
					// [EN] Re-check caret bounds before moving one char right. / [RU] Повторная проверка границы каретки перед шагом на символ вправо.
					if ( cursorPos < len ) {
						// [EN] Move caret one char right. / [RU] Сдвинуть каретку на символ вправо.
						cursorPos++;
					}
				}
			}

			// [EN] Ensure the (possibly moved) caret is scrolled into view. / [RU] Обеспечить видимость (возможно перемещённой) каретки.
			EnsureCursorVisible();

			// [EN] Right arrow returns empty ret. / [RU] Стрелка вправо возвращает пустую строку ret.
			return ret;
		}

		// [EN] Left arrow: move caret left by one char, or Ctrl+Left jumps to the previous word. / [RU] Стрелка влево: сдвиг каретки на символ влево либо Ctrl+влево — к предыдущему слову.
		if ( key == K_LEFTARROW ) {
			// [EN] Ctrl held: word-wise backward navigation. / [RU] Удерживается Ctrl: переход по словам назад.
			if ( idKeyInput::IsDown( K_CTRL ) ) {
				// [EN] Existing comment translation: "skip to previous word" - first skip spaces before the caret, then skip the previous word's characters. / [RU] Перевод существующего комментария: «перейти к предыдущему слову» — сначала пропустить пробелы перед кареткой, затем символы предыдущего слова.
				// skip to previous word
				// [EN] Skip spaces immediately before the caret. / [RU] Пропустить пробелы непосредственно перед кареткой.
				while( ( cursorPos > 0 ) && ( buffer[ cursorPos - 1 ] == ' ' ) ) {
					// [EN] Step left over a space. / [RU] Шаг влево через пробел.
					cursorPos--;
				}

				// [EN] Then move left over non-space characters of the previous word to its start. / [RU] Затем идти влево по непробельным символам предыдущего слова до его начала.
				while( ( cursorPos > 0 ) && ( buffer[ cursorPos - 1 ] != ' ' ) ) {
					// [EN] Step left over a word character. / [RU] Шаг влево через символ слова.
					cursorPos--;
				}
			// [EN] Without Ctrl: move by one character. / [RU] Без Ctrl: сдвиг на один символ.
			} else {
				// [EN] Only move if not at the start of the text. / [RU] Двигать только если каретка не в начале текста.
				if ( cursorPos > 0 ) {
					// [EN] Move caret one char left. / [RU] Сдвинуть каретку на символ влево.
					cursorPos--;
				}
			}

			// [EN] Ensure the moved caret is visible. / [RU] Обеспечить видимость перемещённой каретки.
			EnsureCursorVisible();

			// [EN] Left arrow returns empty ret. / [RU] Стрелка влево возвращает пустую строку ret.
			return ret;
		}

		// [EN] Home key: go to start of the wrapped line (with Ctrl or out-of-range: start of all text). / [RU] Клавиша Home: в начало строки переноса (с Ctrl или вне диапазона: в начало всего текста).
		if ( key == K_HOME ) {
			// [EN] Ctrl+Home, first line, or no wrapped lines (breaks empty in non-wrap mode): target is position 0. / [RU] Ctrl+Home, первая строка или нет строк переноса (breaks пуст в режиме без переноса): цель — позиция 0.
			if ( idKeyInput::IsDown( K_CTRL ) || cursorLine <= 0 || ( cursorLine >= breaks.Num() ) ) {
				// [EN] Jump to the very beginning of the text. / [RU] Перейти в самое начало текста.
                cursorPos = 0;
			// [EN] Otherwise jump to the first character index of the current wrapped line (breaks[cursorLine]). / [RU] Иначе перейти к индексу первого символа текущей строки переноса (breaks[cursorLine]).
			} else {
				// [EN] Start index of the caret's wrapped line. / [RU] Начальный индекс строки переноса каретки.
				cursorPos = breaks[cursorLine];
			}
			// [EN] Scroll so the new caret position is visible. / [RU] Прокрутить, чтобы новая позиция каретки была видна.
			EnsureCursorVisible();
			// [EN] Home returns empty ret. / [RU] Home возвращает пустую строку ret.
			return ret;
		}

		// [EN] End key: go to the end of the wrapped line (with Ctrl or last line: end of all text). / [RU] Клавиша End: в конец строки переноса (с Ctrl или последняя строка: конец всего текста).
		if ( key == K_END )  {
			// [EN] Ctrl+End, invalid cursorLine, or last wrapped line (breaks.Num() empty in non-wrap): target is text end (len). / [RU] Ctrl+End, некорректный cursorLine или последняя строка переноса (breaks.Num() пуст без переноса): цель — конец текста (len).
			if ( idKeyInput::IsDown( K_CTRL ) || (cursorLine < -1) || ( cursorLine >= breaks.Num() - 1 ) ) {
				// [EN] Jump after the last character of text. / [RU] Перейти за последний символ текста.
				cursorPos = len;
			// [EN] Otherwise jump to the character just before the next wrapped line's start. / [RU] Иначе перейти к символу перед началом следующей строки переноса.
			} else {
				// [EN] Last character index of the current wrapped line (before breaks[cursorLine+1]). / [RU] Индекс последнего символа текущей строки переноса (перед breaks[cursorLine+1]).
				cursorPos = breaks[cursorLine + 1] - 1;
			}
			// [EN] Update scroll offsets for the new caret position. / [RU] Обновить сдвиги прокрутки под новую позицию каретки.
			EnsureCursorVisible();
			// [EN] End returns empty ret. / [RU] End возвращает пустую строку ret.
			return ret;
		}

		// [EN] Insert key: toggle insert/overwrite mode of the shared device context. / [RU] Клавиша Insert: переключить режим вставки/замены общего контекста устройства.
		if ( key == K_INS ) {
			// [EN] Readonly fields cannot change typing mode. / [RU] В readonly-полях нельзя менять режим ввода.
			if ( !readonly ) {
				// [EN] Flip overStrikeMode (true = '_' caret and overwrite next char; false = '|' caret and insert). All windows on this dc share the flag. / [RU] Перевернуть overStrikeMode (true = каретка '_' и замена символа; false = каретка '|' и вставка). Все окна на этом dc используют общий флаг.
				dc->SetOverStrike( !dc->GetOverStrike() );
			}
			// [EN] Ins returns empty ret. / [RU] Ins возвращает пустую строку ret.
			return ret;
		}

		// [EN] Down arrow: Ctrl+Down scrolls one line; otherwise moves caret down one wrapped line keeping the column offset. / [RU] Стрелка вниз: Ctrl+вниз прокручивает на строку; иначе переносит каретку на строку переноса вниз с сохранением смещения колонки.
		if ( key == K_DOWNARROW ) {
			// [EN] Ctrl held: scroll viewport instead of moving the caret. / [RU] Удерживается Ctrl: прокручивать вид, а не двигать каретку.
			if ( idKeyInput::IsDown( K_CTRL ) ) {
				// [EN] Scroll scroller value down by one wrapped line. / [RU] Увеличить значение полосы прокрутки на одну строку переноса.
				scroller->SetValue( scroller->GetValue() + 1.0f );
			// [EN] Plain Down arrow: move caret to the same column on the next wrapped line. / [RU] Обычная стрелка вниз: переместить каретку в ту же колонку следующей строки переноса.
			} else {
				// [EN] Only if there is a next wrapped line (breaks is empty in non-wrap mode, so this is false there). / [RU] Только если есть следующая строка переноса (без wrap breaks пуст, поэтому здесь false).
				if ( cursorLine < breaks.Num() - 1 ) {
					// [EN] Column offset of the caret within its current wrapped line. / [RU] Смещение колонки каретки внутри текущей строки переноса.
					int offset = cursorPos - breaks[cursorLine];
					// [EN] Apply the same column offset on the next line (may overshoot line end; next Draw clamps cursorPos to len). / [RU] Применить то же смещение колонки на следующей строке (может выйти за конец строки; следующий Draw ограничит cursorPos длиной len).
					cursorPos = breaks[cursorLine + 1] + offset;
					// [EN] Recompute cursorLine/scroll for the new caret line. / [RU] Пересчитать cursorLine/прокрутку для новой строки каретки.
					EnsureCursorVisible();
				}
			}
		}

		// [EN] Up arrow: Ctrl+Up scrolls one line up; otherwise moves caret up one wrapped line keeping the column offset. / [RU] Стрелка вверх: Ctrl+вверх прокручивает на строку вверх; иначе переносит каретку на строку переноса вверх с сохранением смещения колонки.
		if (key == K_UPARROW ) {
			// [EN] Ctrl held: scroll viewport up. / [RU] Удерживается Ctrl: прокручивать вид вверх.
			if ( idKeyInput::IsDown( K_CTRL ) ) {
				// [EN] Decrease scroller value by one wrapped line. / [RU] Уменьшить значение полосы прокрутки на одну строку переноса.
				scroller->SetValue( scroller->GetValue() - 1.0f );
			// [EN] Plain Up arrow: move caret to the previous wrapped line at the same column. / [RU] Обычная стрелка вверх: переместить каретку на предыдущую строку переноса в ту же колонку.
			} else {
				// [EN] Only if there is a previous wrapped line. / [RU] Только если есть предыдущая строка переноса.
				if ( cursorLine > 0 ) {
					// [EN] Column offset within the current wrapped line. / [RU] Смещение колонки внутри текущей строки переноса.
					int offset = cursorPos - breaks[cursorLine];
					// [EN] Apply the same column offset on the previous line. / [RU] Применить то же смещение колонки на предыдущей строке.
					cursorPos = breaks[cursorLine - 1] + offset;
					// [EN] Update cursorLine/scroll for the new position. / [RU] Обновить cursorLine/прокрутку для новой позиции.
					EnsureCursorVisible();
				}
			}
		}

		// [EN] Enter / keypad Enter key-down: submit the field. / [RU] Нажатие Enter / Enter на цифровой клавиатуре: отправить поле.
		if ( key == K_ENTER || key == K_KP_ENTER ) {
			// [EN] Run ON_ACTION before the submit script. / [RU] Запустить ON_ACTION перед скриптом отправки.
			RunScript( ON_ACTION );
			// [EN] Run ON_ENTER script list (menu confirm/command). / [RU] Запустить список скриптов ON_ENTER (подтверждение/команда меню).
			RunScript( ON_ENTER );
			// [EN] Return the command string queued by scripts. / [RU] Вернуть строку команд, поставленных скриптами.
			return cmd;
		}

		// [EN] Escape key-down: cancel/back action. / [RU] Нажатие Escape: действие отмены/назад.
		if ( key == K_ESCAPE ) {
			// [EN] Run ON_ESC script list. / [RU] Запустить список скриптов ON_ESC.
			RunScript( ON_ESC );
			// [EN] Return the queued command string. / [RU] Вернуть строку команд из cmd.
			return cmd;
		}

	// [EN] Branch 3: SE_KEY with evValue2 == 0 - a key was released. / [RU] Ветка 3: SE_KEY с evValue2 == 0 — клавиша отпущена.
	} else if ( event->evType == SE_KEY && !event->evValue2 ) {
		// [EN] Enter/KP Enter release triggers its own script and returns cmd. / [RU] Отпускание Enter/KP Enter запускает отдельный скрипт и возвращает cmd.
		if ( key == K_ENTER || key == K_KP_ENTER ) {
			// [EN] Run ON_ENTERRELEASE script list. / [RU] Запустить список скриптов ON_ENTERRELEASE.
			RunScript( ON_ENTERRELEASE );
			// [EN] Return queued commands. / [RU] Вернуть поставленные команды.
			return cmd;
		// [EN] Any other key release: run the generic release script only (returns empty ret). / [RU] Любое другое отпускание: запустить только общий release-скрипт (возвращается пустой ret).
		} else {
			// [EN] Run ON_ACTIONRELEASE script list. / [RU] Запустить список скриптов ON_ACTIONRELEASE.
			RunScript( ON_ACTIONRELEASE );
		}
	}

	// [EN] Fallback return: empty command string (or base ret in wrap mode). / [RU] Возврат по умолчанию: пустая строка команд (или ret базового класса в режиме wrap).
	return ret;
}

/*
====================
[EN] idEditWindow::PostParse
     Called once after the window's properties/scripts were parsed:
       1) idWindow::PostParse() finishes base window setup;
       2) if maxChars == 0 it becomes 10 (a .gui "maxchars 0" means a 10-char field);
       3) if sourceFile is non-empty, local `void *buffer` receives the whole
          file via fileSystem->ReadFile(sourceFile, &buffer); the returned
          bytes are assigned to text with `text = (char *)buffer`, then the
          buffer is freed with fileSystem->FreeFile(buffer). The file is read as
          a NUL-terminated text. IMPORTANT original quirk: ReadFile sets buffer
          to NULL and returns -1 when the file is missing, and FreeFile(NULL)
          calls common->FatalError("idFileSystemLocal::FreeFile( NULL )"), so a
          nonexistent `source` file aborts the game during GUI load;
       4) InitCvar() resolves cvarStr into the engine cvar pointer (warns if
          the name is undefined);
       5) InitScroller(false) configures and inserts the vertical scrollbar
          child (scroller) even when wrap is false;
       6) EnsureCursorVisible() computes initial paintOffset/breaks/scroll range
          and the caret line;
       7) sets WIN_CANFOCUS so desktop focus can move into this field.
[RU] idEditWindow::PostParse
     Вызывается один раз после разбора свойств/скриптов окна:
       1) idWindow::PostParse() завершает базовую настройку окна;
       2) если maxChars == 0, он становится 10 ("maxchars 0" в .gui означает
          поле на 10 символов);
       3) если sourceFile непуст, локальный `void *buffer` получает весь файл
          через fileSystem->ReadFile(sourceFile, &buffer); прочитанные байты
          присваиваются тексту `text = (char *)buffer`, затем буфер
          освобождается fileSystem->FreeFile(buffer). Файл читается как
          NUL-терминированный текст. ВАЖНАЯ особенность оригинала: при
          отсутствующем файле ReadFile ставит buffer = NULL и возвращает -1, а
          FreeFile(NULL) вызывает common->FatalError("idFileSystemLocal::
          FreeFile( NULL )"), то есть несуществующий файл `source` обрывает
          игру при загрузке GUI;
       4) InitCvar() находит движковый cvar по cvarStr (предупреждает, если имя
          не определено);
       5) InitScroller(false) настраивает и вставляет дочернюю вертикальную
          полосу прокрутки (scroller) даже при wrap == false;
       6) EnsureCursorVisible() вычисляет начальные paintOffset/breaks/диапазон
          прокрутки и строку каретки;
       7) ставит WIN_CANFOCUS, чтобы фокус desktop мог перейти в это поле.
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: finalizes every edit box when a .gui screen loads - restores
     prefilled text from a file (e.g. saved config/notes/credits), binds cvar
     options, creates the scrollbar and enables focus. It does not change the
     3D world; a missing source file can abort loading instead of warning.
[RU] В игре: финализирует каждое поле ввода при загрузке .gui-экрана —
     восстанавливает заранее заданный текст из файла (например, сохранённый
     конфиг/заметки/титры), привязывает настройки-cvar, создаёт полосу
     прокрутки и включает фокус. 3D-мир не меняет; отсутствующий файл source
     может оборвать загрузку вместо предупреждения.
====================
*/
void idEditWindow::PostParse() {
	// [EN] Finish base window post-parse (registers/rects/scripts/state hooks of idWindow). / [RU] Завершить базовый пост-разбор окна (регистры/прямоугольники/скрипты/привязки состояния idWindow).
	idWindow::PostParse();

	// [EN] A zero character limit has the special meaning 10 in this widget. / [RU] Нулевой лимит символов в этом виджете означает 10.
	if ( maxChars == 0 ) {
		// [EN] Replace 0 with the effective default limit of 10 characters. / [RU] Заменить 0 на фактический лимит по умолчанию — 10 символов.
		maxChars = 10;
	}
	// [EN] Optional initial text is loaded from a file when `source` was specified. / [RU] Необязательный начальный текст загружается из файла, если задан `source`.
	if ( sourceFile.Length() ) {
		// [EN] Raw file buffer pointer (filled by ReadFile; set NULL by ReadFile on failure). / [RU] Указатель на сырой буфер файла (заполняется ReadFile; при ошибке ReadFile ставит NULL).
		void *buffer;
		// [EN] Read the whole source file into a newly allocated, NUL-terminated buffer (return value/error not checked). / [RU] Прочитать весь файл-источник в новый выделенный NUL-терминированный буфер (результат/ошибка не проверяются).
		fileSystem->ReadFile( sourceFile, &buffer );
		// [EN] Copy file text into the GUI text variable (if ReadFile failed buffer is NULL -> empty string, but FreeFile below would abort). / [RU] Скопировать текст файла в переменную текста GUI (при ошибке ReadFile buffer == NULL -> пустая строка, но FreeFile ниже всё равно оборвёт игру).
		text = (char *) buffer;
		// [EN] Release the file buffer; on a missing file buffer==NULL and FreeFile triggers a fatal error. / [RU] Освободить буфер файла; при отсутствующем файле buffer==NULL и FreeFile вызывает фатальную ошибку.
		fileSystem->FreeFile( buffer );
	}

	// [EN] Resolve the bound engine cvar (from cvarStr) before the field is used. / [RU] Найти привязанный cvar движка (по cvarStr) до начала использования поля.
	InitCvar();
	// [EN] Build and attach the vertical scrollbar child (horizontal=false). / [RU] Создать и подключить дочернюю вертикальную полосу прокрутки (horizontal=false).
	InitScroller(false);

	// [EN] Compute initial caret visibility/scroll offsets and wrapped line breaks for the loaded text. / [RU] Вычислить начальную видимость каретки/сдвиги прокрутки и разбиение на строки для загруженного текста.
	EnsureCursorVisible();

	// [EN] Make the field focusable so clicking/tabbing into it gives it keyboard input. / [RU] Сделать поле фокусируемым, чтобы клик/переход в него давал ввод с клавиатуры.
	flags |= WIN_CANFOCUS;
}

/*
====================
[EN] idEditWindow::InitScroller
     Existing original comment: "This is the same as in idListWindow" (the
     scrollbar construction below repeats idListWindow::InitScroller).
     Configures the `scroller` slider allocated in CommonInit() and inserts it
     as a child window:
       * defaults are vertical assets: thumbImage =
         "guis/assets/scrollbar_thumb.tga", barImage =
         "guis/assets/scrollbarv.tga", scrollerName = "_scrollerWinV";
       * horizontal=true switches barImage to "guis/assets/scrollbarh.tga" and
         name to "_scrollerWinH";
       * FindMaterial(barImage) is sorted to SS_GUI; sizeBias becomes the bar
         image width (vertical) or height (horizontal), i.e. bar thickness;
       * scrollRect is placed along the right edge (vertical: x =
         clientRect.w - sizeBias, y = 0, w = sizeBias, h = clientRect.h) or
         bottom edge (horizontal: x = 0, y = clientRect.h - sizeBias,
         w = clientRect.w, h = sizeBias);
       * scroller->InitWithDefaults(name, scrollRect, foreColor, matColor,
         mat->GetName(), thumbImage, !horizontal, true) sets the slider's
         rectangle, colors, background material, thumb shader, vertical
         orientation and scrollbar mode;
       * InsertChild(scroller, NULL) appends it to the window's child list
         (ownership passes to idWindow);
       * scroller->SetBuddy(this) makes the slider report value changes to
         this window via HandleBuddyUpdate() (which is empty here).
     EditWindow always calls it with horizontal=false from PostParse, so the
     field's scrollbar is vertical; the horizontal branch exists for reuse.
[RU] idEditWindow::InitScroller
     Существующий оригинальный комментарий: «То же самое, что в idListWindow»
     (построение полосы ниже повторяет idListWindow::InitScroller).
     Настраивает ползунок `scroller`, выделенный в CommonInit(), и вставляет
     его дочерним окном:
       * по умолчанию вертикальные ресурсы: thumbImage =
         "guis/assets/scrollbar_thumb.tga", barImage =
         "guis/assets/scrollbarv.tga", scrollerName = "_scrollerWinV";
       * horizontal=true переключает barImage на "guis/assets/scrollbarh.tga" и
         имя на "_scrollerWinH";
       * FindMaterial(barImage) сортируется как SS_GUI; sizeBias становится
         шириной (вертикальная) или высотой (горизонтальная) картинки полосы,
         т.е. её толщиной;
       * scrollRect располагается вдоль правого края (вертикальная: x =
         clientRect.w - sizeBias, y = 0, w = sizeBias, h = clientRect.h) или
         нижнего края (горизонтальная: x = 0, y = clientRect.h - sizeBias,
         w = clientRect.w, h = sizeBias);
       * scroller->InitWithDefaults(name, scrollRect, foreColor, matColor,
         mat->GetName(), thumbImage, !horizontal, true) задаёт прямоугольник
         ползунка, цвета, материал фона, шейдер бегунка, ориентацию и режим
         полосы прокрутки;
       * InsertChild(scroller, NULL) добавляет его в список детей окна
         (владение переходит к idWindow);
       * scroller->SetBuddy(this) заставляет ползунок сообщать об изменениях
         значения этому окну через HandleBuddyUpdate() (здесь пустой).
     EditWindow всегда вызывает метод с horizontal=false из PostParse, поэтому
     полоса поля вертикальная; горизонтальная ветка оставлена для повторного
     использования.
@param horizontal [EN] true = horizontal scrollbar at the bottom; false = vertical scrollbar on the right / [RU] true — горизонтальная полоса внизу; false — вертикальная полоса справа
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: gives wrapped edit fields/console-like boxes their scrollbar
     (dragged by the player to scroll text); for single-line fields it still
     creates a zero-range slider child. Only UI layout/input; no direct 3D
     effect.
[RU] В игре: даёт полям с переносом/многострочным полям их полосу прокрутки
     (игрок тянет её для прокрутки текста); для однострочных полей всё равно
     создаётся дочерний ползунок с нулевым диапазоном. Только вёрстка/ввод UI;
     прямого влияния на 3D нет.
====================
*/
/*
================
idEditWindow::InitScroller

This is the same as in idListWindow
================
*/
void idEditWindow::InitScroller( bool horizontal )
{
	// [EN] Default scrollbar thumb image (the draggable handle). / [RU] Картинка бегунка полосы прокрутки по умолчанию (перетаскиваемая ручка).
	const char *thumbImage = "guis/assets/scrollbar_thumb.tga";
	// [EN] Default vertical bar material image. / [RU] Картинка материала вертикальной полосы по умолчанию.
	const char *barImage = "guis/assets/scrollbarv.tga";
	// [EN] Default widget name for the vertical scrollbar. / [RU] Имя виджета вертикальной полосы по умолчанию.
	const char *scrollerName = "_scrollerWinV";

	// [EN] Horizontal orientation requested? / [RU] Запрошена горизонтальная ориентация?
	if (horizontal) {
		// [EN] Use the horizontal bar material. / [RU] Использовать материал горизонтальной полосы.
		barImage = "guis/assets/scrollbarh.tga";
		// [EN] Use the horizontal scrollbar widget name. / [RU] Использовать имя горизонтальной полосы прокрутки.
		scrollerName = "_scrollerWinH";
	}

	// [EN] Find the bar material (its image size gives thickness) and cache it. / [RU] Найти материал полосы (по размеру картинки определяется толщина) и закешировать.
	const idMaterial *mat = declManager->FindMaterial( barImage );
	// [EN] Draw the scrollbar in the GUI render sort order. / [RU] Рисовать полосу в порядке сортировки GUI.
	mat->SetSort( SS_GUI );
	// [EN] Initial sizeBias = vertical bar width in pixels (horizontal is overwritten below). / [RU] Начальный sizeBias = ширина вертикальной полосы в пикселях (для горизонтальной перезапишется ниже).
	sizeBias = mat->GetImageWidth();

	// [EN] Rectangle that will hold the scrollbar child, in clientRect coordinates. / [RU] Прямоугольник будущей полосы прокрутки в координатах clientRect.
	idRectangle scrollRect;
	// [EN] Horizontal orientation: lay the bar along the bottom edge. / [RU] Горизонтальная ориентация: полоса вдоль нижнего края.
	if (horizontal) {
		// [EN] Horizontal bar thickness is the material's image height. / [RU] Толщина горизонтальной полосы — высота картинки материала.
		sizeBias = mat->GetImageHeight();
		// [EN] Bar starts at the left edge of the client rectangle. / [RU] Полоса начинается у левого края клиентского прямоугольника.
		scrollRect.x = 0;
		// [EN] Bar sits at the bottom: client height minus bar thickness. / [RU] Полоса у нижнего края: высота клиента минус толщина полосы.
		scrollRect.y = (clientRect.h - sizeBias);
		// [EN] Span the whole client width. / [RU] Занять всю ширину клиентской области.
		scrollRect.w = clientRect.w;
		// [EN] Bar height equals its thickness. / [RU] Высота полосы равна её толщине.
		scrollRect.h = sizeBias;
	// [EN] Vertical orientation: lay the bar along the right edge. / [RU] Вертикальная ориентация: полоса вдоль правого края.
	} else {
		// [EN] Bar sits at the right: client width minus bar thickness. / [RU] Полоса справа: ширина клиента минус толщина полосы.
		scrollRect.x = (clientRect.w - sizeBias);
		// [EN] Bar starts at the top of the client rectangle. / [RU] Полоса начинается у верхнего края клиентского прямоугольника.
		scrollRect.y = 0;
		// [EN] Bar width equals its thickness. / [RU] Ширина полосы равна её толщине.
		scrollRect.w = sizeBias;
		// [EN] Span the whole client height. / [RU] Занять всю высоту клиентской области.
		scrollRect.h = clientRect.h;
	}

	// [EN] Configure the slider: name, rect, colors, background material name, thumb image, vertical=!horizontal, scrollbar mode=true. / [RU] Настроить ползунок: имя, прямоугольник, цвета, имя материала фона, картинка бегунка, vertical=!horizontal, режим полосы=true.
	scroller->InitWithDefaults(scrollerName, scrollRect, foreColor, matColor, mat->GetName(), thumbImage, !horizontal, true);
	// [EN] Insert the scrollbar as a child of this edit window (NULL before = append at end; ownership transfers to idWindow). / [RU] Вставить полосу дочерним окном этого поля (NULL before = добавить в конец; владение переходит к idWindow).
	InsertChild(scroller, NULL);
	// [EN] Set this edit window as the slider's buddy so the slider reports drag/value changes to it. / [RU] Назначить это поле «напарником» ползунка, чтобы он сообщал ему об изменениях/перетаскивании.
	scroller->SetBuddy(this);
}

/*
====================
[EN] idEditWindow::HandleBuddyUpdate
     Buddy callback invoked by the child scrollbar (idSliderWindow) when its
     value changes (e.g. thumb dragged or wheel/arrow step). The original
     implementation is empty: this edit window does not react per callback;
     Draw() and EnsureCursorVisible() read scroller->GetValue() directly.
[RU] idEditWindow::HandleBuddyUpdate
     Обратный вызов «напарника», который вызывает дочерняя полоса прокрутки
     (idSliderWindow) при изменении своего значения (перетаскивание бегунка,
     шаг колесом/стрелками). В оригинале метод пуст: поле ввода не реагирует на
     каждое изменение; Draw() и EnsureCursorVisible() читают scroller->GetValue()
     напрямую.
@param buddy [EN] The buddy window that changed (the scroller); unused / [RU] Изменившееся окно-напарник (полоса прокрутки); не используется
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: would let the edit field react to scrollbar dragging, but
     here scrolling simply takes effect on the next Draw/EnsureCursorVisible;
     only UI scrolling, no gameplay effect.
[RU] В игре: должен был бы уведомлять поле о перетаскивании полосы, но здесь
     прокрутка просто применяется при следующем Draw/EnsureCursorVisible;
     только прокрутка UI, на геймплей не влияет.
====================
*/
void idEditWindow::HandleBuddyUpdate( idWindow *buddy ) {
}

/*
====================
[EN] idEditWindow::EnsureCursorVisible
     Keeps the caret inside the visible text rectangle and updates the
     scrollbar range/value/line tracking:
       - If readonly: cursorPos = -1 (hides the caret in Draw); else if
         maxChars == 1: cursorPos = 0 (single-char field).
       - If dc is NULL: returns without doing any layout.
       - SetFont() applies the window's fontNum and metrics.
       - Non-wrap (single-line) mode:
           * Computes the caret's pixel x position `cursorX`: in password mode
             cursorPos * CharWidth('*', textScale); otherwise walks text[0..
             cursorPos), skipping two-byte color escape codes (idStr::IsColor)
             and adding dc->CharWidth(text[i], textScale) per character.
           * maxWidth = GetMaxCharWidth(); left = cursorX - maxWidth;
             right = (cursorX - textRect.w) + maxWidth.
           * If paintOffset > left, the text has scrolled past the left side:
             paintOffset = left - maxWidth * 6 (jump back by six characters,
             per original comment).
           * If paintOffset < right, the caret would be beyond the right edge:
             paintOffset = right so the caret lands one max-char inside the
             right edge.
           * paintOffset is clamped to >= 0.
           * scroller->SetRange(0, 0, 1): vertical scrolling disabled.
       - Wrap mode:
           * breaks.Clear(); rect = textRect with rect.w -= sizeBias (reserve
             the scrollbar column).
           * Calls dc->DrawText(text, textScale, textAlign, colorWhite, rect,
             true, focused?cursorPos:-1, true (calcOnly), &breaks) to measure
             wrapping only and fill breaks with the start index of every wrapped
             line (first entry 0); nothing is drawn.
           * fit = textRect.h / (GetMaxCharHeight()+5) truncated to int lines
             fitting the box.
           * If fit < breaks.Num()+1 (more lines than fit):
             scroller->SetRange(0, breaks.Num()+1-fit, 1); else
             scroller->SetRange(0, 0, 1) (all text fits).
           * If forceScroll: scroller->SetValue(breaks.Num() - fit) jumps to
             the bottom (may be negative when everything fits, but GetHigh()==0
             then and Draw ignores the offset). Else if readonly: no automatic
             scroll. Else: compute cursorLine as the last wrapped line whose
             start break <= cursorPos; topLine = FtoiFast(scroller->GetValue());
             if cursorLine < topLine -> SetValue(cursorLine) (scroll up to caret);
             else if cursorLine >= topLine + fit -> SetValue((cursorLine - fit)
             + 1) (scroll down so the caret line is the last visible one).
[RU] idEditWindow::EnsureCursorVisible
     Держит каретку в видимой области текста и обновляет диапазон/значение
     полосы прокрутки и номер строки каретки:
       - Если readonly: cursorPos = -1 (каретка скрыта в Draw); иначе если
         maxChars == 1: cursorPos = 0 (поле на один символ).
       - Если dc == NULL: выходит без расчётов.
       - SetFont() применяет fontNum окна и метрики шрифта.
       - Режим без переноса (однострочный):
           * Вычисляет пиксельную x-позицию каретки `cursorX`: в режиме пароля
             cursorPos * CharWidth('*', textScale); иначе идёт по text[0..
             cursorPos), пропуская двухбайтные цветовые коды (idStr::IsColor) и
             прибавляя dc->CharWidth(text[i], textScale) на символ.
           * maxWidth = GetMaxCharWidth(); left = cursorX - maxWidth;
             right = (cursorX - textRect.w) + maxWidth.
           * Если paintOffset > left, текст ушёл за левый край:
             paintOffset = left - maxWidth * 6 (прыжок назад на шесть символов,
             как в оригинальном комментарии).
           * Если paintOffset < right, каретка оказалась бы за правым краем:
             paintOffset = right, чтобы каретка встала на один максимальный
             символ внутри правой границы.
           * paintOffset ограничивается >= 0.
           * scroller->SetRange(0, 0, 1): вертикальная прокрутка отключена.
       - Режим переноса:
           * breaks.Clear(); rect = textRect с rect.w -= sizeBias (место под
             полосу прокрутки).
           * Вызывает dc->DrawText(text, textScale, textAlign, colorWhite,
             rect, true, focused?cursorPos:-1, true (режим только расчёта), &breaks),
             чтобы только измерить переносы и заполнить breaks индексами начала
             каждой строки переноса (первый элемент 0); ничего не рисуется.
           * fit = textRect.h / (GetMaxCharHeight()+5), усечение до int — сколько
             строк влезает в поле.
           * Если fit < breaks.Num()+1 (строк больше, чем влезает):
             scroller->SetRange(0, breaks.Num()+1-fit, 1); иначе
             scroller->SetRange(0, 0, 1) (весь текст влезает).
           * Если forceScroll: scroller->SetValue(breaks.Num() - fit) уводит
             вниз (значение может быть отрицательным, если всё влезло, но тогда
             GetHigh()==0 и Draw игнорирует сдвиг). Иначе если readonly:
             автопрокрутки нет. Иначе: cursorLine — последняя строка переноса,
             чей break <= cursorPos; topLine = FtoiFast(scroller->GetValue());
             если cursorLine < topLine -> SetValue(cursorLine) (прокрутить вверх к
             каретке); иначе если cursorLine >= topLine + fit ->
             SetValue((cursorLine - fit) + 1) (прокрутить вниз, чтобы строка
             каретки стала последней видимой).
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: makes typing in single-line fields follow the caret
     horizontally (jumping six chars when scrolling back) and keeps multi-line
     wrapped fields scrolled to the caret line; also hides the caret in
     read-only fields. Purely UI display/scroll behavior, no 3D effect.
[RU] В игре: заставляет набор в однострочном поле следовать за кареткой по
     горизонтали (прыжок на 6 символов при возврате влево) и удерживает
     многострочные поля с переносом на строке каретки; также скрывает каретку в
     readonly-полях. Чисто отображение/прокрутка UI, на 3D не влияет.
====================
*/
void idEditWindow::EnsureCursorVisible()
{
	// [EN] Read-only field: hide the caret completely. / [RU] Поле только для чтения: полностью скрыть каретку.
	if ( readonly ) {
		// [EN] -1 means no caret drawn (DrawText cursor < 0). / [RU] -1 означает, что каретка не рисуется (cursor < 0 в DrawText).
		cursorPos = -1;
	// [EN] Single-character field: keep caret at index 0 (or the only char). / [RU] Поле на один символ: держать каретку в индексе 0 (или на единственном символе).
	} else if ( maxChars == 1 ) {
		// [EN] Caret always starts at the single character position. / [RU] Каретка всегда стоит на позиции единственного символа.
		cursorPos = 0;
	}

	// [EN] Without a device context no font metrics/layout can be computed. / [RU] Без контекста устройства невозможно вычислить метрики шрифта/раскладку.
	if ( !dc ) {
		// [EN] Skip all layout calculations. / [RU] Пропустить все расчёты раскладки.
		return;
	}

	// [EN] Apply the window's font number to the device context before measuring. / [RU] Применить номер шрифта окна к контексту устройства перед измерениями.
	SetFont();
	// [EN] Single-line (no word wrap) mode. / [RU] Однострочный режим (без переноса слов).
	if ( !wrap ) {
		// [EN] Pixel x coordinate of the caret relative to the start of the text. / [RU] Пиксельная x-координата каретки относительно начала текста.
		int cursorX = 0;
		// [EN] Password mode measures widths using the '*' glyph (the displayed chars). / [RU] В режиме пароля ширины считаются по символу '*' (отображаемые символы).
		if ( password ) {
			// [EN] Each masked char is '*': caret pixel x = cursorPos * width of '*' at textScale. / [RU] Каждый скрытый символ — '*': x каретки = cursorPos * ширина '*' при textScale.
			cursorX = cursorPos * dc->CharWidth( '*', textScale );
		// [EN] Normal mode: sum character widths up to the caret. / [RU] Обычный режим: суммировать ширины символов до каретки.
		} else {
			// [EN] Character index walking through the text from 0 toward cursorPos. / [RU] Индекс символа при проходе по тексту от 0 к cursorPos.
			int i = 0;
			// [EN] Stop at the end of text or at the caret position. / [RU] Остановиться на конце текста или на позиции каретки.
			while ( i < text.Length() && i < cursorPos ) {
				// [EN] Color escape prefix (e.g. '^' + code) occupies two bytes but draws no advance. / [RU] Префикс цветового кода (например, '^' + код) занимает два байта, но не даёт ширины.
				if ( idStr::IsColor( &text[i] ) ) {
					// [EN] Skip both bytes of the color escape. / [RU] Пропустить оба байта цветового кода.
					i += 2;
				// [EN] Regular visible character: add its glyph advance width. / [RU] Обычный видимый символ: прибавить ширину его глифа.
				} else {
					// [EN] Advance pixel x by the width of text[i] at textScale. / [RU] Увеличить пиксельную x на ширину text[i] при textScale.
					cursorX += dc->CharWidth( text[i], textScale );
					// [EN] Move to the next character. / [RU] Перейти к следующему символу.
					i++;
				}
			}
		}
		// [EN] Widest character width for the current font/scale (margin size). / [RU] Ширина самого широкого символа текущего шрифта/масштаба (размер поля-отступа).
		int maxWidth = GetMaxCharWidth( );
		// [EN] Left threshold: scrolling this far (paintOffset > left) hides the caret on the left. / [RU] Левый порог: при таком сдвиге (paintOffset > left) каретка слева становится не видна.
		int left = cursorX - maxWidth;
		// [EN] Right threshold: paintOffset below this means the caret is past the right edge (textRect.w wide). / [RU] Правый порог: paintOffset меньше него означает, что каретка за правым краем (ширина textRect.w).
		int right = ( cursorX - textRect.w ) + maxWidth;

		// [EN] Scrolled too far left: caret would be off the left side of the box. / [RU] Прокручено слишком далеко влево: каретка ушла бы за левый край поля.
		if ( paintOffset > left ) {
			// [EN] Existing comment translation: "When we go past the left side, we want the text to jump 6 characters" - scrolling back jumps six max-width chars at once. / [RU] Перевод существующего комментария: «Когда мы уходим за левую сторону, текст должен прыгнуть на 6 символов» — возврат прокрутки делает прыжок на шесть максимальных символов разом.
			// When we go past the left side, we want the text to jump 6 characters
			// [EN] Move the text window back left by six max-width characters before `left`. / [RU] Сдвинуть окно текста влево на шесть максимальных символов до `left`.
			paintOffset = left - maxWidth * 6;
		}
		// [EN] Caret is past the right edge (paintOffset too small): scroll right so the caret is one char from the edge. / [RU] Каретка за правым краем (paintOffset слишком мал): прокрутить вправо, чтобы каретка была в одном символе от края.
		if ( paintOffset <  right) {
			// [EN] Bring paintOffset up to the exact right-edge scroll amount. / [RU] Поднять paintOffset до точного значения прокрутки по правому краю.
			paintOffset = right;
		}
		// [EN] Never scroll to a negative offset (would show empty space before the text). / [RU] Никогда не прокручивать в отрицательный сдвиг (показало бы пустоту перед текстом).
		if ( paintOffset < 0 ) {
			// [EN] Clamp horizontal scroll to 0. / [RU] Ограничить горизонтальную прокрутку нулём.
			paintOffset = 0;
		}
		// [EN] Disable vertical scrolling in single-line mode (low=high=0, step=1). / [RU] Отключить вертикальную прокрутку в однострочном режиме (low=high=0, шаг=1).
		scroller->SetRange(0.0f, 0.0f, 1.0f);

	// [EN] Word-wrap (multi-line) mode. / [RU] Режим переноса слов (многострочный).
	} else {
		// [EN] Existing comment translation: "Word wrap". / [RU] Перевод существующего комментария: «Перенос слов».
		// Word wrap

		// [EN] Recompute wrapped line start indices from scratch. / [RU] Пересчитать индексы начала строк переноса с нуля.
		breaks.Clear();
		// [EN] Copy of the text rectangle for wrap measurement. / [RU] Копия прямоугольника текста для измерения переносов.
		idRectangle rect = textRect;
		// [EN] Reserve the scrollbar width (sizeBias) inside the rectangle. / [RU] Зарезервировать ширину полосы прокрутки (sizeBias) внутри прямоугольника.
		rect.w -= sizeBias;
		// [EN] Measure-only DrawText (calcOnly=true) with wrap=true: fills breaks with line start indices; colorWhite, textAlign and caret passed only for word-break cursor rules. / [RU] DrawText только для измерения (calcOnly=true) с wrap=true: заполняет breaks индексами начал строк; colorWhite, textAlign и каретка переданы лишь для правил каретки на переносе слова.
		dc->DrawText(text, textScale, textAlign, colorWhite, rect, true, (flags & WIN_FOCUS) ? cursorPos : -1, true, &breaks );

		// [EN] Number of wrapped lines visible in the box height (line height = max char height + 5px gap). / [RU] Сколько строк переноса помещается в высоту поля (высота строки = макс. высота символа + 5px).
		int fit = textRect.h / (GetMaxCharHeight() + 5);
		// [EN] More lines than fit -> vertical scrolling needed. / [RU] Строк больше, чем влезает -> нужна вертикальная прокрутка.
		if ( fit < breaks.Num() + 1 ) {
			// [EN] Slider range: top line from 0 to total lines minus visible lines, step 1 line. / [RU] Диапазон ползунка: верхняя строка от 0 до (всего строк - видимых), шаг 1 строка.
			scroller->SetRange(0, breaks.Num() + 1 - fit, 1);
		// [EN] All lines fit. / [RU] Все строки помещаются.
		} else {
			// [EN] Existing comment translation: "The text fits completely in the box". / [RU] Перевод существующего комментария: «Текст полностью помещается в поле».
			// The text fits completely in the box
			// [EN] Zero scroll range (no vertical scrolling). / [RU] Нулевой диапазон прокрутки (вертикальной прокрутки нет).
			scroller->SetRange(0.0f, 0.0f, 1.0f);
		}

		// [EN] Force-scroll mode (auto-scroll log-like fields): always jump to bottom. / [RU] Режим принудительной прокрутки (автопрокрутка лог-полей): всегда прыгать вниз.
		if ( forceScroll ) {
			// [EN] Set slider value so the last lines are visible (breaks.Num() - fit; GetHigh()==0 makes Draw ignore it if all fits). / [RU] Задать значение ползунка, чтобы были видны последние строки (breaks.Num() - fit; при GetHigh()==0 и полном вмещении Draw игнорирует сдвиг).
			scroller->SetValue( breaks.Num() - fit );
		// [EN] Readonly wrap field: do not auto-scroll to the caret (empty branch). / [RU] Readonly-поле с переносом: не прокручивать автоматически к каретке (пустая ветка).
		} else if ( readonly ) {
		// [EN] Editable wrap field: compute caret line and scroll if needed. / [RU] Редактируемое поле с переносом: вычислить строку каретки и при необходимости прокрутить.
		} else {
			// [EN] Start assuming the caret is on wrapped line 0. / [RU] Начать с предположения, что каретка на строке переноса 0.
			cursorLine = 0;
			// [EN] Walk wrapped lines after the first (breaks[0] is always 0). / [RU] Пройти строки переноса после первой (breaks[0] всегда 0).
			for ( int i = 1; i < breaks.Num(); i++ ) {
				// [EN] Caret at or after this line's start? / [RU] Каретка на этом начале строки или после него?
				if ( cursorPos >= breaks[i] ) {
					// [EN] Then the caret is on line i (keep last matching line). / [RU] Тогда каретка на строке i (запоминаем последнюю подходящую строку).
					cursorLine = i;
				// [EN] Caret is before this line's start: previous line was the right one. / [RU] Каретка до начала этой строки: подходящей была предыдущая строка.
				} else {
					// [EN] Stop scanning. / [RU] Прекратить просмотр.
					break;
				}
			}
			// [EN] Current top visible line from the scrollbar value (float truncated to int). / [RU] Текущая верхняя видимая строка из значения полосы (float усечён до int).
			int topLine = idMath::FtoiFast( scroller->GetValue() );
			// [EN] Caret line above top visible line: scroll up. / [RU] Строка каретки выше верхней видимой: прокрутить вверх.
			if ( cursorLine < topLine ) {
				// [EN] Put caret line at the top of the viewport. / [RU] Поставить строку каретки в верх области просмотра.
				scroller->SetValue( cursorLine );
			// [EN] Caret line below the visible window (topLine + fit): scroll down. / [RU] Строка каретки ниже видимого окна (topLine + fit): прокрутить вниз.
			} else if ( cursorLine >= topLine + fit) {
				// [EN] Put the caret line at the bottom of the viewport. / [RU] Поставить строку каретки в низ области просмотра.
				scroller->SetValue( ( cursorLine - fit ) + 1 );
			}
		}
	}
}

/*
====================
[EN] idEditWindow::Activate
     Called when this window is activated or deactivated (e.g. desktop focus
     change / menu opening or closing). First forwards to
     idWindow::Activate(activate, act) (updates window vars, runs
     ON_ACTIVATE/ON_DEACTIVATE scripts, appends commands to act). When
     activating (activate true) it additionally forces a cvar-to-text read
     with UpdateCvar(true, true) (ignoring liveUpdate) so the field shows the
     cvar's current value, then calls EnsureCursorVisible() to place/scroll the
     caret for that text. Deactivation does nothing extra beyond the base.
[RU] idEditWindow::Activate
     Вызывается при активации/деактивации окна (например, смена фокуса
     desktop / открытие или закрытие меню). Сначала передаёт управление
     idWindow::Activate(activate, act) (обновляет переменные окна, запускает
     скрипты ON_ACTIVATE/ON_DEACTIVATE, дописывает команды в act). При
     активации (activate == true) дополнительно принудительно читает cvar в
     текст через UpdateCvar(true, true) (игнорируя liveUpdate), чтобы поле
     показало актуальное значение cvar, затем вызывает EnsureCursorVisible()
     для установки/прокрутки каретки под этот текст. Деактивация ничего
     сверх базового класса не делает.
@param activate [EN] true = window becomes active, false = becomes inactive / [RU] true — окно активируется, false — деактивируется
@param act [EN] Command/action string forwarded to idWindow::Activate (base may append to it) / [RU] Строка команд/действий, передаваемая в idWindow::Activate (база может её дописывать)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: when a settings screen or input prompt opens and the field
     becomes active, it refreshes its displayed text from the bound cvar (e.g.
     current render/sound option) and positions the caret; read-only/general
     UI behavior, no direct 3D world change.
[RU] В игре: когда открывается экран настроек или запрос ввода и поле
     становится активным, оно обновляет показываемый текст из привязанного cvar
     (например, текущей опции графики/звука) и ставит каретку; поведение UI,
     прямого изменения 3D-мира нет.
====================
*/
void idEditWindow::Activate(bool activate, idStr &act) {
	// [EN] Let the base window handle activation scripts/vars and action accumulation. / [RU] Позволить базовому окну обработать скрипты/переменные активации и накопление действий.
	idWindow::Activate(activate, act);
	// [EN] Only extra work when the window becomes active (not on deactivation). / [RU] Дополнительная работа только при активации окна (не при деактивации).
	if ( activate ) {
		// [EN] Force-read the bound cvar into text even when liveUpdate is false. / [RU] Принудительно прочитать привязанный cvar в текст даже при liveUpdate == false.
		UpdateCvar( true, true );
		// [EN] Recompute caret position/scroll for the refreshed text. / [RU] Пересчитать позицию каретки/прокрутку для обновлённого текста.
		EnsureCursorVisible();
	}
}

/*
====================
[EN] idEditWindow::InitCvar
     Resolves the engine cvar named by the GUI string variable cvarStr and
     stores the non-owning pointer in `cvar` (called from PostParse):
       - If cvarStr is empty (cvarStr[0] == '\0'): optionally warns
         "has an empty cvar string" only when text.GetName() == NULL, then sets
         cvar = NULL and returns. Original quirk: idWinStr::GetName() never
         returns NULL (it returns "" when unnamed), so that warning condition
         is always false and the warning is effectively dead code; the field
         simply stays unbound.
       - Otherwise cvar = cvarSystem->Find(cvarStr); if not found, prints
         common->Warning() with GUI source, window name and the undefined cvar
         name, returns leaving cvar NULL (from CommonInit), so the field works
         as a plain text box.
[RU] idEditWindow::InitCvar
     Находит движковый cvar по GUI-переменной cvarStr и сохраняет
     невладеющий указатель в `cvar` (вызывается из PostParse):
       - Если cvarStr пуст (cvarStr[0] == '\0'): предупреждение
         "has an empty cvar string" выводится только при
         text.GetName() == NULL, затем cvar = NULL и выход. Особенность
         оригинала: idWinStr::GetName() никогда не возвращает NULL (для
         безымянной переменной возвращается ""), поэтому условие всегда ложно
         и предупреждение фактически мёртвое; поле просто остаётся без cvar.
       - Иначе cvar = cvarSystem->Find(cvarStr); если не найден, печатается
         common->Warning() с источником GUI, именем окна и именем
         неопределённого cvar, затем выход с cvar == NULL (из CommonInit),
         так что поле работает как обычное текстовое.
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: wires option fields in menus to engine cvars (render,
     sound, gameplay settings) and reports typos in .gui cvar names to the
     console; the 3D world changes only indirectly when the cvar is later
     written/read.
[RU] В игре: связывает поля настроек в меню с cvar движка (графика, звук,
     геймплей) и сообщает об опечатках в именах cvar из .gui в консоль; на
     3D-мир влияет лишь косвенно, когда cvar позже читается/пишется.
====================
*/
/*
============
idEditWindow::InitCvar
============
*/
void idEditWindow::InitCvar( ) {
	// [EN] Empty cvar name: field is not bound to any cvar. / [RU] Пустое имя cvar: поле не привязано ни к какому cvar.
	if ( cvarStr[0] == '\0' ) {
		// [EN] Original check for an unnamed text variable (always false: GetName() returns "" not NULL) guarding a warning. / [RU] Оригинальная проверка безымянной текстовой переменной (всегда false: GetName() возвращает "", а не NULL), под которой предупреждение.
		if ( text.GetName() == NULL ) {
			// [EN] Warning for an empty cvar string in the .gui window (unreachable because the condition above is never true). / [RU] Предупреждение о пустой строке cvar в окне .gui (недостижимо, т.к. условие выше всегда ложно).
			common->Warning( "idEditWindow::InitCvar: gui '%s' window '%s' has an empty cvar string", gui->GetSourceFile(), name.c_str() );
		}
		// [EN] Ensure no stale cvar pointer remains. / [RU] Убедиться, что не осталось старого указателя на cvar.
		cvar = NULL;
		// [EN] Done with an unbound field. / [RU] Для непривязанного поля всё.
		return;
	}

	// [EN] Look up the engine cvar by its name (case-insensitive registry lookup); may return NULL. / [RU] Найти движковый cvar по имени (поиск в реестре без учёта регистра); может вернуть NULL.
	cvar = cvarSystem->Find( cvarStr );
	// [EN] Undefined cvar: report it instead of binding. / [RU] Cvar не определён: сообщить вместо привязки.
	if ( !cvar ) {
		// [EN] Warning with GUI path, window name and missing cvar name. / [RU] Предупреждение с путём GUI, именем окна и отсутствующим именем cvar.
		common->Warning( "idEditWindow::InitCvar: gui '%s' window '%s' references undefined cvar '%s'", gui->GetSourceFile(), name.c_str(), cvarStr.c_str() );
		// [EN] Leave cvar NULL and return (field remains plain text). / [RU] Оставить cvar == NULL и выйти (поле остаётся обычным текстом).
		return;
	}
}

/*
====================
[EN] idEditWindow::UpdateCvar
     Synchronizes the field's `text` with the bound engine cvar `cvar`:
       - Only runs if `force` is true or the GUI variable liveUpdate is true
         (so a liveUpdate=false field syncs only on forced calls from
         Activate()/RunNamedEvent()).
       - Does nothing if cvar is NULL (unbound field).
       - read == true: copies cvar->GetString() into text (and into the GUI
         state dict if text is bound to guiDict).
       - read == false: writes text into cvar via cvar->SetString(text)
         (InternalSetString with force=true: skips CVAR_ROM/CVAR_INIT write
         protection but still honors multiplayer CVAR_NETWORKSYNC/CVAR_CHEAT
         client restrictions); then if cvarMax != 0 and cvar->GetInteger() >
         cvarMax, sets cvar->SetInteger(cvarMax) to clamp an integer value
         from above (only downward, and only when the integer interpretation
         exceeds cvarMax).
[RU] idEditWindow::UpdateCvar
     Синхронизирует `text` поля с привязанным движковым cvar `cvar`:
       - Работает только если `force` истинно или GUI-переменная liveUpdate
         истинна (т.е. поле с liveUpdate=false синхронизируется лишь при
         принудительных вызовах из Activate()/RunNamedEvent()).
       - Ничего не делает, если cvar == NULL (поле без привязки).
       - read == true: копирует cvar->GetString() в text (и в словарь состояния
         GUI, если text привязан к guiDict).
       - read == false: пишет text в cvar через cvar->SetString(text)
         (InternalSetString с force=true: обходит защиту записи CVAR_ROM/
         CVAR_INIT, но сохраняет мультиплеерные клиентские ограничения
         CVAR_NETWORKSYNC/CVAR_CHEAT); затем если cvarMax != 0 и
         cvar->GetInteger() > cvarMax, вызывает cvar->SetInteger(cvarMax) —
         ограничение целого значения сверху (только вниз и только когда
         целочисленная интерпретация больше cvarMax).
@param read [EN] true = read cvar -> text; false = write text -> cvar / [RU] true — читать cvar -> text; false — писать text -> cvar
@param force [EN] true bypasses the liveUpdate flag / [RU] true обходит флаг liveUpdate
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: keeps cvar-bound fields in sync in both directions -
     Draw()/Activate() display current cvar values (e.g. render/sound options),
     and typing in the field immediately changes the engine cvar when
     liveUpdate is enabled (with optional cvarMax clamp); changing cvars can
     change rendering, audio or gameplay settings, but this function itself
     only copies strings between the field and the cvar system.
[RU] В игре: синхронизирует поля, привязанные к cvar, в обе стороны —
     Draw()/Activate() показывают текущие значения cvar (например, опции
     графики/звука), а набор в поле сразу меняет cvar движка при включённом
     liveUpdate (с необязательным ограничением cvarMax); изменение cvar может
     менять графику, звук или настройки геймплея, но сама функция лишь копирует
     строки между полем и системой cvar.
====================
*/
/*
============
idEditWindow::UpdateCvar
============
*/
void idEditWindow::UpdateCvar( bool read, bool force ) {
	// [EN] Sync only when forced or when liveUpdate is enabled. / [RU] Синхронизировать только при force или включённом liveUpdate.
	if ( force || liveUpdate ) {
		// [EN] Unbound field: nothing to sync. / [RU] Поле без привязки: синхронизировать нечего.
		if ( cvar ) {
			// [EN] Direction: read from cvar into text? / [RU] Направление: читать из cvar в text?
			if ( read ) {
				// [EN] Copy the cvar's current string value into text. / [RU] Скопировать текущее строковое значение cvar в text.
				text = cvar->GetString();
			// [EN] Otherwise write the field's text back into the cvar. / [RU] Иначе записать текст поля обратно в cvar.
			} else {
				// [EN] Push text into the cvar system (forced; MP client restrictions still apply). / [RU] Отправить text в систему cvar (принудительно; клиентские ограничения MP всё равно действуют).
				cvar->SetString( text );
				// [EN] Optional upper clamp: if cvarMax is set and the cvar's integer value exceeds it. / [RU] Необязательное ограничение сверху: если задан cvarMax и целое значение cvar его превышает.
				if ( cvarMax && ( cvar->GetInteger() > cvarMax ) ) {
					// [EN] Force the integer value down to cvarMax (e.g. cvarMax 3 for machineSpec). / [RU] Принудительно снизить целое значение до cvarMax (например, cvarMax 3 для machineSpec).
					cvar->SetInteger( cvarMax );
				}
			}
		}
	}
}

/*
====================
[EN] idEditWindow::RunNamedEvent
     Overrides idWindow::RunNamedEvent to react to named cvar group events:
       - "cvar read <group>" (prefix length 10): copy eventName into local
         `event`, extract `group` = event.Mid(10, length-10); if group equals
         this window's cvarGroup string (case-sensitive Cmp == 0), call
         UpdateCvar(true, true) to force-read the cvar into the field's text;
       - else "cvar write <group>" (prefix length 11): extract group after
         index 11; if it matches cvarGroup, call UpdateCvar(false, true) to
         force-write text into the cvar;
       - any other event name is ignored.
     It does NOT call idWindow::RunNamedEvent and does not iterate children,
     so namedEvents scripts on the edit window and named events for its
     scrollbar child are not processed by this override; eventName is
     dereferenced without a NULL check.
[RU] idEditWindow::RunNamedEvent
     Переопределяет idWindow::RunNamedEvent для именованных событий групп
     cvar:
       - "cvar read <группа>" (длина префикса 10): скопировать eventName в
         локальную `event`, выделить `group` = event.Mid(10, length-10); если
         group совпадает со строкой cvarGroup этого окна (Cmp == 0, с учётом
         регистра), вызвать UpdateCvar(true, true) для принудительного чтения
         cvar в текст поля;
       - иначе "cvar write <группа>" (длина префикса 11): выделить группу с
         индекса 11; при совпадении cvarGroup вызвать UpdateCvar(false, true)
         для принудительной записи текста в cvar;
       - любое другое имя события игнорируется.
     Метод НЕ вызывает idWindow::RunNamedEvent и не обходит детей, поэтому
     скрипты namedEvents самого поля и именованные события его полосы
     прокрутки через это переопределение не обрабатываются; eventName
     разыменовывается без проверки на NULL.
@param eventName [EN] Full named event string, e.g. "cvar read render" (must be non-NULL) / [RU] Полное имя события, например "cvar read render" (не NULL)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: lets option screens refresh or apply cvar-bound edit fields
     when Session_menu.cpp broadcasts "cvar write render" (after applying the
     machine spec) or "cvar read render"/"cvar read sound" (when the menu
     opens); only matching cvarGroup fields react. Affects UI/cvar settings,
     not the 3D world directly.
[RU] В игре: позволяет экранам настроек обновлять или применять поля ввода,
     привязанные к cvar, когда Session_menu.cpp рассылает "cvar write render"
     (после применения machine spec) или "cvar read render"/"cvar read sound"
     (при открытии меню); реагируют только поля с совпадающим cvarGroup.
     Влияет на UI/настройки-cvar, не на 3D-мир напрямую.
====================
*/
/*
============
idEditWindow::RunNamedEvent
============
*/
void idEditWindow::RunNamedEvent( const char* eventName ) {
	// [EN] Temporary event copy and extracted group name. / [RU] Временная копия события и выделенное имя группы.
	idStr event, group;

	// [EN] Event with prefix "cvar read " (10 chars)? Cmpn returns 0 on prefix match. / [RU] Событие с префиксом "cvar read " (10 символов)? Cmpn возвращает 0 при совпадении префикса.
	if ( !idStr::Cmpn( eventName, "cvar read ", 10 ) ) {
		// [EN] Copy the event string for Mid() extraction. / [RU] Скопировать строку события для выделения через Mid().
		event = eventName;
		// [EN] Extract the group name after the 10-char prefix. / [RU] Выделить имя группы после 10-символьного префикса.
		group = event.Mid( 10, event.Length() - 10 );
		// [EN] Group matches this field's cvarGroup? (Cmp is case-sensitive; 0 = equal.) / [RU] Группа совпадает с cvarGroup поля? (Cmp чувствителен к регистру; 0 = равно.)
		if ( !group.Cmp( cvarGroup ) ) {
			// [EN] Force-read: copy the cvar's current value into the field text regardless of liveUpdate. / [RU] Принудительное чтение: скопировать текущее значение cvar в текст поля независимо от liveUpdate.
			UpdateCvar( true, true );
		}
	// [EN] Event with prefix "cvar write " (11 chars)? / [RU] Событие с префиксом "cvar write " (11 символов)?
	} else if ( !idStr::Cmpn( eventName, "cvar write ", 11 ) ) {
		// [EN] Copy the event string. / [RU] Скопировать строку события.
		event = eventName;
		// [EN] Extract the group name after the 11-char prefix. / [RU] Выделить имя группы после 11-символьного префикса.
		group = event.Mid( 11, event.Length() - 11 );
		// [EN] Group matches this field's cvarGroup? / [RU] Группа совпадает с cvarGroup поля?
		if ( !group.Cmp( cvarGroup ) ) {
			// [EN] Force-write: push the field's text into the bound cvar regardless of liveUpdate. / [RU] Принудительная запись: отправить текст поля в привязанный cvar независимо от liveUpdate.
			UpdateCvar( false, true );
		}
	}
}
