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
[EN] File overview (Window.h): idWindow — base class of every GUI widget and
     container (buttons, images, choice/slider windows, HUD/menu windows). Owns
     layout/flags/colors/materials, child windows, focus/capture/hover, named
     scripts/events, expression registers, transitions/timers and save/demo/
     dictionary serialization. It defines how menus/HUD look and react to input;
     affects gameplay only through commands/cvars/GUI values passed to the game.
[RU] Обзор файла (Window.h): idWindow — базовый класс всех виджетов и контейнеров
     GUI (кнопки, изображения, окна выбора/ползунки, HUD/меню). Владеет раскладкой/
     флагами/цветами/материалами, дочерними окнами, фокусом/захватом/hover, скриптами/
     событиями, регистрами выражений, переходами/таймерами и сериализацией. Определяет
     вид/реакцию меню и HUD; на геймплей влияет только через команды/cvars/GUI.
=============================================================================
*/
#ifndef __WINDOW_H__
#define __WINDOW_H__

// [EN] Include idRectangle geometry used for layout/hit tests. / [RU] Подключение геометрии idRectangle для раскладки/попаданий.
#include "Rectangle.h"
// [EN] Include idDeviceContext (2D drawing/fonts) used by windows. / [RU] Подключение idDeviceContext (2D-отрисовка/шрифты).
#include "DeviceContext.h"
// [EN] Include GUI register expression classes. / [RU] Подключение классов регистров выражений GUI.
#include "RegExp.h"
// [EN] Include idWinVar (GUI variable) definitions. / [RU] Подключение описаний idWinVar (переменных GUI).
#include "Winvar.h"
// [EN] Include GUI script/event system classes. / [RU] Подключение классов скриптов/событий GUI.
#include "GuiScript.h"
// [EN] Include simple drawable window state class. / [RU] Подключение класса отрисовываемого состояния простого окна.
#include "SimpleWindow.h"

/* [EN] Window flags bitfield: WIN_CHILD (child window), WIN_CAPTION, WIN_BORDER, WIN_SIZABLE, WIN_MOVABLE, WIN_FOCUS (has focus), WIN_CAPTURE (mouse capture), WIN_HCENTER/WIN_VCENTER, WIN_MODAL (blocks input to others), WIN_INTRANSITION (animating), WIN_CANFOCUS, WIN_SELECTED, WIN_TRANSFORM, WIN_HOLDCAPTURE, WIN_NOWRAP (no text wrap), WIN_NOCLIP, WIN_INVERTRECT, WIN_NATURALMAT (fit material to image), WIN_NOCURSOR, WIN_MENUGUI, WIN_ACTIVE, WIN_SHOWCOORDS, WIN_SHOWTIME, WIN_WANTENTER. They control layout/input/drawing behavior of widgets. [RU] Битовые флаги окна: дочернее, заголовок, рамка, изменяемый размер, перемещение, фокус, захват мыши, центрирование, модальность, переход, фокусируемость, выбранность, трансформация, удержание захвата, без переноса, без обрезки, инверсия rect, натуральный материал, скрытый курсор, меню GUI, активно, показ координат/времени, ожидание Enter. Управляют поведением виджетов. */
const int WIN_CHILD			= 0x00000001;
const int WIN_CAPTION		= 0x00000002;
const int WIN_BORDER		= 0x00000004;
const int WIN_SIZABLE		= 0x00000008;
const int WIN_MOVABLE		= 0x00000010;
const int WIN_FOCUS			= 0x00000020;
const int WIN_CAPTURE		= 0x00000040;
const int WIN_HCENTER		= 0x00000080;
const int WIN_VCENTER		= 0x00000100;
const int WIN_MODAL			= 0x00000200;
const int WIN_INTRANSITION	= 0x00000400;
const int WIN_CANFOCUS		= 0x00000800;
const int WIN_SELECTED		= 0x00001000;
const int WIN_TRANSFORM		= 0x00002000;
const int WIN_HOLDCAPTURE	= 0x00004000;
const int WIN_NOWRAP		= 0x00008000;
const int WIN_NOCLIP		= 0x00010000;
const int WIN_INVERTRECT	= 0x00020000;
const int WIN_NATURALMAT	= 0x00040000;
const int WIN_NOCURSOR		= 0x00080000;
const int WIN_MENUGUI		= 0x00100000;
const int WIN_ACTIVE		= 0x00200000;
const int WIN_SHOWCOORDS	= 0x00400000;
const int WIN_SHOWTIME		= 0x00800000;
const int WIN_WANTENTER		= 0x01000000;

// [EN] Special flag marking the desktop/root window (WIN_DESKTOP) distinguishing it from normal children. / [RU] Специальный флаг корневого desktop-окна (WIN_DESKTOP).
const int WIN_DESKTOP		= 0x10000000;

// [EN] Default caption height as a string value (16.0) used when parsing .gui windows. / [RU] Высота заголовка по умолчанию строкой (16.0) для разбора .gui.
const char CAPTION_HEIGHT[] = "16.0";
// [EN] Default scroller size as a string value (16.0) used in GUI sizing. / [RU] Размер полосы прокрутки по умолчанию строкой (16.0).
const char SCROLLER_SIZE[] = "16.0";
// [EN] Integer scrollbar size in pixels (16) for layout/scroll widgets. / [RU] Целочисленный размер полосы прокрутки в пикселях (16).
const int SCROLLBAR_SIZE = 16;

// [EN] Maximum window name length (32) for parsing/validation. / [RU] Максимальная длина имени окна (32).
const int MAX_WINDOW_NAME = 32;
// [EN] Maximum list items count (1024) for list widgets/GUI data. / [RU] Максимум элементов списка (1024) для виджетов/данных GUI.
const int MAX_LIST_ITEMS = 1024;

// [EN] Default background color string (white "1 1 1 1") used when property omitted. / [RU] Цвет фона по умолчанию строкой (белый "1 1 1 1").
const char DEFAULT_BACKCOLOR[] = "1 1 1 1";
// [EN] Default foreground/text color string (black "0 0 0 1"). / [RU] Цвет текста по умолчанию строкой (чёрный "0 0 0 1").
const char DEFAULT_FORECOLOR[] = "0 0 0 1";
// [EN] Default border color string (black "0 0 0 1"). / [RU] Цвет рамки по умолчанию строкой (чёрный "0 0 0 1").
const char DEFAULT_BORDERCOLOR[] = "0 0 0 1";
// [EN] Default text scale string (0.4) used if .gui omits textscale. / [RU] Масштаб текста по умолчанию строкой (0.4).
const char DEFAULT_TEXTSCALE[] = "0.4";

/* [EN] wexpOpType_t: GUI expression operation types — arithmetic (ADD, SUBTRACT, MULTIPLY, DIVIDE, MOD), TABLE lookup, comparisons (GT, GE, LT, LE, EQ, NE), logical (AND, OR), variable loads (VAR, VARS, VARF, VARI, VARB), and COND conditional. Used by compiled GUI expressions. [RU] wexpOpType_t: типы операций выражений GUI — арифметика (ADD, SUBTRACT, MULTIPLY, DIVIDE, MOD), TABLE, сравнения (GT/GE/LT/LE/EQ/NE), логика (AND/OR), загрузка переменных (VAR/VARS/VARF/VARI/VARB) и COND. Для скомпилированных выражений GUI. */
typedef enum {
	WOP_TYPE_ADD,
	WOP_TYPE_SUBTRACT,
	WOP_TYPE_MULTIPLY,
	WOP_TYPE_DIVIDE,
	WOP_TYPE_MOD,
	WOP_TYPE_TABLE,
	WOP_TYPE_GT,
	WOP_TYPE_GE,
	WOP_TYPE_LT,
	WOP_TYPE_LE,
	WOP_TYPE_EQ,
	WOP_TYPE_NE,
	WOP_TYPE_AND,
	WOP_TYPE_OR,
	WOP_TYPE_VAR,
	WOP_TYPE_VARS,
	WOP_TYPE_VARF,
	WOP_TYPE_VARI,
	WOP_TYPE_VARB,
	WOP_TYPE_COND
} wexpOpType_t;

/* [EN] wexpRegister_t: predefined expression registers — WEXP_REG_TIME (current GUI time); NUM_PREDEFINED is count. [RU] wexpRegister_t: предопределённые регистры выражений — WEXP_REG_TIME (время GUI); NUM_PREDEFINED — число. */
typedef enum {
	WEXP_REG_TIME,
	WEXP_REG_NUM_PREDEFINED
} wexpRegister_t;

/* [EN] wexpOp_t: one compiled expression opcode (opType and up to four integer operands a,b,c,d referencing registers/temporaries). [RU] wexpOp_t: один скомпилированный опкод выражения (opType и до четырёх целых операндов a,b,c,d — ссылки на регистры/временные). */
typedef struct {
	wexpOpType_t opType;
	int	a, b, c, d;
} wexpOp_t;

/* [EN] idRegEntry: mapping entry for a predefined GUI register variable: name, REGTYPE and register index; used to register expression variables. [RU] idRegEntry: запись соответствия предопределённой переменной-регистра GUI: имя, REGTYPE и индекс; для регистрации переменных выражений. */
struct idRegEntry {
	const char *name;
	idRegister::REGTYPE type;
	int index;
};

class rvGEWindowWrapper;
class idWindow;

/* [EN] idTimeLineEvent: scheduled GUI script event at a timeline time, creates/deletes idGuiScriptList; pending flag tracks whether it should run. [RU] idTimeLineEvent: запланированное скриптовое событие GUI на время таймлайна, владеет idGuiScriptList; флаг pending показывает, нужно ли выполнить. */
struct idTimeLineEvent {
	idTimeLineEvent() {
		event = new idGuiScriptList;
	}
	~idTimeLineEvent() {
		delete event;
	}
	// [EN] Timeline time in ms when event script should run. / [RU] Время таймлайна в мс, когда выполнить скрипт события.
	int time;
	// [EN] Owned script command list executed by this timeline event. / [RU] Принадлежащий событию список скриптовых команд.
	idGuiScriptList *event;
	// [EN] True while the event is still pending execution. / [RU] true, пока событие ожидает выполнения.
	bool pending;
	// [EN] Size: estimates memory of this timeline event plus its script list; memory diagnostics. / [RU] Size: оценивает память события и его скриптов; диагностика памяти.
	size_t Size() {
		return sizeof(*this) + event->Size();
	}
};

/* [EN] rvNamedEvent: named GUI event with its own script list (used by windows/scripts to trigger custom actions); owns mEvent. [RU] rvNamedEvent: именованное событие GUI со списком скриптов (пользовательские действия); владеет mEvent. */
class rvNamedEvent
{
public:

	/* [EN] Constructor: allocates empty script list for named event and stores name. [RU] Конструктор: выделяет пустой список скриптов события и сохраняет имя. @param name [EN] Event name / [RU] Имя события */
	rvNamedEvent(const char* name)
	{
		mEvent = new idGuiScriptList;
		mName  = name;
	}
	// [EN] Destructor: deletes owned script list. / [RU] Деструктор: удаляет принадлежащий список скриптов.
	~rvNamedEvent(void)
	{
		delete mEvent;
	}
	// [EN] Size: estimates memory of named event plus its scripts; diagnostics. / [RU] Size: оценивает память события и скриптов; диагностика.
	size_t Size()
	{
		return sizeof(*this) + mEvent->Size();
	}

	// [EN] Event name string. / [RU] Строка имени события.
	idStr				mName;
	// [EN] Owned list of GUI scripts executed by this named event. / [RU] Принадлежащий список скриптов события.
	idGuiScriptList*	mEvent;
};

/* [EN] idTransitionData: one GUI transition animation — target idWinVar, byte offset and accel/decel linear interpolation of vec4 values (fade/slide effects). [RU] idTransitionData: одна анимация перехода GUI — целевая idWinVar, смещение и линейная интерполяция с ускорением/замедлением vec4 (затухание/сдвиг). */
struct idTransitionData {
	// [EN] Target GUI variable animated by this transition. / [RU] Целевая переменная GUI, анимируемая переходом.
	idWinVar *data;
	// [EN] Offset of animated component/member inside the variable. / [RU] Смещение анимируемого компонента/поля переменной.
	int	offset;
	// [EN] Interpolator producing vec4 values over accel/decel time. / [RU] Интерполятор vec4-значений с временем ускорения/замедления.
	idInterpolateAccelDecelLinear<idVec4> interp;
};


// [EN] Forward declaration: idUserInterfaceLocal is the owning GUI instance of every window. / [RU] Предварительное объявление: idUserInterfaceLocal — владеющий GUI для окна.
class idUserInterfaceLocal;
/*
====================
idWindow
[EN] Base GUI window/widget: layout, flags/colors/materials, parent/children,
     focus/capture/hover routing, animated transitions/timeline events, named
     events, script lists, expression compiler/evaluator/registers, save/demo/
     dictionary serialization and input/event handling. It is the foundation of
     all menus, HUD and PDA widgets; scripts/commands it emits change UI/game state.
[RU] Базовое окно/виджет GUI: раскладка, флаги/цвета/материалы, родитель/дети,
     маршрутизация фокуса/захвата/hover, переходы/события таймлайна, именованные
     события, скрипты, компилятор/вычислитель выражений/регистры, сохранение/демо/
     словари и обработка событий. Основа меню, HUD и PDA; испускаемые скрипты/команды
     меняют состояние интерфейса/игры.
====================
*/
class idWindow {
public:
	/* [EN] Constructor with GUI pointer: initializes an empty window before parsing; sets defaults/links. [RU] Конструктор с GUI: инициализирует пустое окно до разбора; задаёт значения/связи. @param gui [EN] Owning local user interface / [RU] Локальный интерфейс-владелец */
	idWindow(idUserInterfaceLocal *gui);
	/* [EN] Constructor with device context and GUI: stores both and initializes window state. [RU] Конструктор с контекстом устройства и GUI: сохраняет оба и инициализирует состояние. @param d [EN] Device context / [RU] Контекст устройства @param gui [EN] Owning GUI / [RU] GUI-владелец */
	idWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
	// [EN] Virtual destructor: frees children/scripts/vars/transitions/expressions and window resources; children may be deleted. / [RU] Виртуальный деструктор: освобождает детей/скрипты/переменные/переходы/выражения и ресурсы окна.
	virtual ~idWindow();

/* [EN] Script event IDs: ON_MOUSEENTER, ON_MOUSEEXIT, ON_ACTION, ON_ACTIVATE, ON_DEACTIVATE, ON_ESC, ON_FRAME, ON_TRIGGER, ON_ACTIONRELEASE, ON_ENTER, ON_ENTERRELEASE; SCRIPT_COUNT is the count. They index the scripts[] list executed for window events. [RU] ID скриптовых событий: ON_MOUSEENTER, ON_MOUSEEXIT, ON_ACTION, ON_ACTIVATE, ON_DEACTIVATE, ON_ESC, ON_FRAME, ON_TRIGGER, ON_ACTIONRELEASE, ON_ENTER, ON_ENTERRELEASE; SCRIPT_COUNT — число. Индексируют scripts[] для событий окна. */
	enum {
		ON_MOUSEENTER = 0,
		ON_MOUSEEXIT,
		ON_ACTION,
		ON_ACTIVATE,
		ON_DEACTIVATE,
		ON_ESC,
		ON_FRAME,
		ON_TRIGGER,
		ON_ACTIONRELEASE,
		ON_ENTER,
		ON_ENTERRELEASE,
		SCRIPT_COUNT
	};

/* [EN] Resize/adjust modes used by Adjust/SetAdjustMode: ADJUST_MOVE, ADJUST_TOP/RIGHT/BOTTOM/LEFT and corners TOPLEFT/BOTTOMRIGHT/TOPRIGHT/BOTTOMLEFT. [RU] Режимы изменения/подгонки (Adjust/SetAdjustMode): MOVE, стороны TOP/RIGHT/BOTTOM/LEFT и углы TOPLEFT/BOTTOMRIGHT/TOPRIGHT/BOTTOMLEFT. */
	enum {
		ADJUST_MOVE = 0,
		ADJUST_TOP,
		ADJUST_RIGHT,
		ADJUST_BOTTOM,
		ADJUST_LEFT,
		ADJUST_TOPLEFT,
		ADJUST_BOTTOMRIGHT,
		ADJUST_TOPRIGHT,
		ADJUST_BOTTOMLEFT
	};

	// [EN] Static array of names for Script event IDs (used to parse/register ON_* scripts). / [RU] Статический массив имён скриптовых событий (для разбора/регистрации ON_*).
	static const char *ScriptNames[SCRIPT_COUNT];

	// [EN] Static table mapping predefined GUI register variable names to types/indices. / [RU] Статическая таблица предопределённых переменных-регистров GUI (имя→тип/индекс).
	static const idRegEntry RegisterVars[];
	// [EN] Number of entries in RegisterVars table. / [RU] Число записей в таблице RegisterVars.
	static const int		NumRegisterVars;

	/* [EN] SetDC: assigns the device context used for drawing; updates dc pointer. [RU] SetDC: задаёт контекст устройства для отрисовки. @param d [EN] Device context / [RU] Контекст устройства */
	void SetDC(idDeviceContext *d);

	// [EN] GetDC: returns current device context pointer used by the window. / [RU] GetDC: возвращает текущий контекст устройства окна. / @return [EN] Device context pointer / [RU] Указатель контекста
	idDeviceContext*	GetDC ( void ) { return dc; }

	/* [EN] SetFocus: routes keyboard focus to child w (optionally firing focus scripts) and returns previous focus; changes which widget receives keys. [RU] SetFocus: передаёт фокус клавиатуры дочернему w (с запуском скриптов) и возвращает прежний фокус; меняет активный виджет. @param w [EN] Window to focus / [RU] Окно-получатель @param scripts [EN] Run focus scripts / [RU] Запускать скрипты @return [EN] Previous focused window / [RU] Прежний фокус */
	idWindow *SetFocus(idWindow *w, bool scripts = true);

	/* [EN] SetCapture: routes mouse capture to child w (dragging/held mouse hidden from others) and returns previous capture; controls drag/scroll widgets. [RU] SetCapture: передаёт захват мыши дочернему w (перетаскивание) и возвращает прежний захват; для ползунков/драга. @param w [EN] Window to capture mouse / [RU] Окно-захватчик @return [EN] Previous capture window / [RU] Прежний захват */
	idWindow *SetCapture(idWindow *w);
	/* [EN] SetParent: sets parent window pointer for layout/child hierarchy. [RU] SetParent: задаёт родителя для раскладки/иерархии. @param w [EN] Parent window / [RU] Родительское окно */
	void SetParent(idWindow *w);
	/* [EN] SetFlag: adds one or more WIN_* flag bits to window flags; enables behavior (border/focus/capture etc.). [RU] SetFlag: добавляет биты WIN_* флагов окна; включает поведение. @param f [EN] Flag bits / [RU] Биты флагов */
	void SetFlag(unsigned int f);
	/* [EN] ClearFlag: removes WIN_* flag bits from window flags; disables behavior. [RU] ClearFlag: снимает биты WIN_*; отключает поведение. @param f [EN] Flag bits / [RU] Биты флагов */
	void ClearFlag(unsigned int f);
	// [EN] GetFlags: returns current window flag bitmask (WIN_*); used by drawing/event logic. / [RU] GetFlags: возвращает текущую маску флагов окна; используется отрисовкой/событиями. / @return [EN] Flags bitmask / [RU] Маска флагов
	unsigned GetFlags() {return flags;};
	/* [EN] Move: moves window by (x,y) and updates position/children layout; affects where widget is drawn/clicked. [RU] Move: сдвигает окно на (x,y) и обновляет раскладку; влияет на отрисовку/клики. @param x [EN] Delta X / [RU] Смещение X @param y [EN] Delta Y / [RU] Смещение Y */
	void Move(float x, float y);
	/* [EN] BringToTop: moves child w to end of children/draw order so it is drawn/hit-tested above siblings (menus overlapping windows). [RU] BringToTop: перемещает дочернее w в конец порядка детей/отрисовки, чтобы оно было поверх соседей. @param w [EN] Child window / [RU] Дочернее окно */
	void BringToTop(idWindow *w);
	/* [EN] Adjust: resizes/moves window according to current adjust mode during parent resize (delta xd/yd); keeps UI layout responsive. [RU] Adjust: изменяет размер/позицию окна по режиму подгонки при изменении родителя; сохраняет адаптивную раскладку. @param xd [EN] Delta X / [RU] Дельта X @param yd [EN] Delta Y / [RU] Дельта Y */
	void Adjust(float xd, float yd);
	/* [EN] SetAdjustMode: determines resize behavior mode for child window based on its flags/anchors; affects how it moves/resizes with parent. [RU] SetAdjustMode: задаёт режим изменения размера/позиции дочернего окна по флагам; влияет на поведение при ресайзе. @param child [EN] Child window / [RU] Дочернее окно */
	void SetAdjustMode(idWindow *child);
	/* [EN] Size: sets window rectangle x,y,w,h and recalculates layout/transitions; changes widget size/position. [RU] Size: задаёт прямоугольник окна x,y,w,h и пересчитывает раскладку; меняет размер/позицию. @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @param w [EN] Width / [RU] Ширина @param h [EN] Height / [RU] Высота */
	void Size(float x, float y, float w, float h);
	// [EN] SetupFromState: initializes window properties/rect/flags from current GUI state dictionary; applies saved values to widget. / [RU] SetupFromState: настраивает свойства/rect/флаги окна из словаря состояния GUI; применяет сохранённые значения.
	void SetupFromState();
	// [EN] SetupBackground: resolves background material from backGroundName and configures GUI sort; draws configured background. / [RU] SetupBackground: находит фоновый материал по backGroundName и настраивает сортировку; готовит фон.
	void SetupBackground();
	/* [EN] FindChildByName: searches child windows recursively for a named window and returns drawWin_t (win/simp); NULL if not found. [RU] FindChildByName: рекурсивно ищет дочернее окно по имени и возвращает drawWin_t (win/simp); NULL если нет. @param name [EN] Window name / [RU] Имя окна @return [EN] drawWin_t pointer or NULL / [RU] Указатель drawWin_t или NULL */
	drawWin_t *FindChildByName(const char *name);
	/* [EN] FindSimpleWinByName: finds idSimpleWindow (drawable state) by name among children; used for script lookups. [RU] FindSimpleWinByName: находит idSimpleWindow (отрисовываемое состояние) по имени среди детей; для скриптов. @param _name [EN] Window name / [RU] Имя окна @return [EN] Simple window pointer or NULL / [RU] Указатель или NULL */
	idSimpleWindow *FindSimpleWinByName(const char *_name);
	// [EN] GetParent: returns parent window pointer or NULL for desktop. / [RU] GetParent: возвращает родителя или NULL для desktop. / @return [EN] Parent window / [RU] Родитель
	idWindow *GetParent() { return parent; }
	// [EN] GetGui: returns owning local user interface pointer. / [RU] GetGui: возвращает локальный интерфейс-владелец. / @return [EN] GUI pointer / [RU] Указатель GUI
	idUserInterfaceLocal *GetGui() {return gui;};
	/* [EN] Contains: returns true if point (x,y) lies inside this window's rectangle; hit-testing for hover/click. [RU] Contains: true, если точка (x,y) внутри прямоугольника окна; проверка попадания для hover/клика. @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @return [EN] True if inside / [RU] true если внутри */
	bool Contains(float x, float y);
	// [EN] Size: estimates memory used by this window and its data (scripts/children/vars); GUI memory diagnostics. / [RU] Size: оценивает память окна и его данных; диагностика памяти GUI. / @return [EN] Size in bytes / [RU] Размер в байтах
	size_t Size();
	// [EN] Allocated: virtual memory estimate for this window class (base size; subclasses may override); memory accounting. / [RU] Allocated: виртуальная оценка памяти класса окна; учёт памяти. / @return [EN] Allocated bytes / [RU] Занятые байты
	virtual size_t Allocated();
	/* [EN] GetStrPtrByName: returns pointer to an idStr member by property name (e.g. text/name) or NULL; used by scripts. [RU] GetStrPtrByName: возвращает указатель на строковое поле по имени свойства или NULL; для скриптов. @param _name [EN] Property name / [RU] Имя свойства @return [EN] idStr pointer or NULL / [RU] Указатель idStr или NULL */
	idStr* GetStrPtrByName(const char *_name);

	/* [EN] GetWinVarByName: finds a GUI variable (idWinVar) by name, optionally searching windows and returning owner drawWin_t; subclasses extend this. [RU] GetWinVarByName: находит переменную GUI (idWinVar) по имени, при необходимости с поиском по окнам и владельцем; наследники расширяют. @param _name [EN] Variable name / [RU] Имя переменной @param winLookup [EN] Lookup mode / [RU] Режим поиска @param owner [EN] Optional output owner / [RU] Необязательный владелец @return [EN] idWinVar pointer or NULL / [RU] Указатель idWinVar или NULL */
	virtual idWinVar *GetWinVarByName	(const char *_name, bool winLookup = false, drawWin_t** owner = NULL);

	/* [EN] GetWinVarOffset: returns byte offset of fast draw variable inside simple window and owner, or -1; used by expression registers. [RU] GetWinVarOffset: возвращает смещение быстрой draw-переменной в простом окне и владельца или -1; для регистров выражений. @param wv [EN] Variable / [RU] Переменная @param dw [EN] Output owner / [RU] Выходной владелец @return [EN] Offset or -1 / [RU] Смещение или -1 */
	int  GetWinVarOffset( idWinVar *wv, drawWin_t *dw );
	// [EN] GetMaxCharHeight: returns maximum glyph height for current font/text scale; used for layout/caret. / [RU] GetMaxCharHeight: максимальная высота символа текущего шрифта/масштаба; для раскладки/курсора. / @return [EN] Height in pixels / [RU] Высота в пикселях
	float GetMaxCharHeight();
	// [EN] GetMaxCharWidth: returns maximum glyph width for current font/text scale; used for text layout. / [RU] GetMaxCharWidth: максимальная ширина символа текущего шрифта; для раскладки текста. / @return [EN] Width in pixels / [RU] Ширина в пикселях
	float GetMaxCharWidth();
	// [EN] SetFont: applies window fontNum to device context and computes font metrics; affects how this window's text draws. / [RU] SetFont: применяет fontNum окна к контексту и вычисляет метрики шрифта; влияет на отрисовку текста окна.
	void SetFont();
	/* [EN] SetInitialState: initializes named window properties/defaults by name (used for programmatic/prototype widgets). [RU] SetInitialState: инициализирует именованные свойства/значения окна по имени. @param _name [EN] Window name / [RU] Имя окна */
	void SetInitialState(const char *_name);
	/* [EN] AddChild: appends child window to children list and sets its parent; establishes widget hierarchy/ownership. [RU] AddChild: добавляет дочернее окно в список и задаёт родителя; иерархия виджетов. @param win [EN] Child window / [RU] Дочернее окно */
	void AddChild(idWindow *win);
	/* [EN] DebugDraw: draws window debug outline/info at time/position (developer overlay); visual diagnostics only. [RU] DebugDraw: рисует отладочный контур/информацию окна (оверлей разработчика); только диагностика. @param time [EN] GUI time / [RU] Время GUI @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y */
	void DebugDraw(int time, float x, float y);
	/* [EN] CalcClientRect: computes draw/client/text rectangles from base rect and parent offsets; layout used by drawing. [RU] CalcClientRect: вычисляет draw/client/text-прямоугольники по базовому rect и смещениям; раскладка отрисовки. @param xofs [EN] X offset / [RU] Смещение X @param yofs [EN] Y offset / [RU] Смещение Y */
	void CalcClientRect(float xofs, float yofs);
	// [EN] CommonInit: initializes common window defaults (flags/colors/rect/scripts/vars) during construction. / [RU] CommonInit: инициализирует общие значения окна при создании.
	void CommonInit();
	// [EN] CleanUp: frees/detaches window resources (scripts/vars/children/transitions) before destruction/reset. / [RU] CleanUp: освобождает/отвязывает ресурсы окна перед уничтожением/сбросом.
	void CleanUp();
	/* [EN] DrawBorderAndCaption: draws window border/caption based on WIN_BORDER/WIN_CAPTION; visual framing. [RU] DrawBorderAndCaption: рисует рамку/заголовок окна по WIN_BORDER/WIN_CAPTION; визуальное обрамление. @param drawRect [EN] Rectangle / [RU] Прямоугольник */
	void DrawBorderAndCaption(const idRectangle &drawRect);
	/* [EN] DrawCaption: draws window caption text/bar at time/position (title of floating windows); affects visible title. [RU] DrawCaption: рисует заголовок окна (панель/текст) на время/позицию; видимый заголовок. @param time [EN] GUI time / [RU] Время @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y */
	void DrawCaption(int time, float x, float y);
	/* [EN] SetupTransforms: applies rotation/shear transform from window properties to device context for drawing; rotates/skews widget. [RU] SetupTransforms: применяет поворот/сдвиг окна к контексту для отрисовки; поворачивает/наклоняет виджет. @param x [EN] X offset / [RU] Смещение X @param y [EN] Y offset / [RU] Смещение Y */
	void SetupTransforms(float x, float y);
	/* [EN] Contains(sr,x,y): returns true if point (x,y) lies within given rectangle sr; hit-testing helper. [RU] Contains(sr,x,y): true, если точка внутри прямоугольника sr; помощник попаданий. @param sr [EN] Rectangle / [RU] Прямоугольник @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @return [EN] True if inside / [RU] true если внутри */
	bool Contains(const idRectangle &sr, float x, float y);
	// [EN] GetName: returns window name C-string; used for lookup/selection/debug. / [RU] GetName: возвращает C-строку имени окна; для поиска/выбора/отладки. / @return [EN] Name / [RU] Имя
	const char *GetName() { return name; };

	/* [EN] Parse: parses window definition (.gui block) from parser src, creating children/properties/scripts; rebuild controls reuse. Core GUI loader step. [RU] Parse: разбирает описание окна (.gui-блок) из парсера src, создавая детей/свойства/скрипты; rebuild управляет переиспользованием. Основной шаг загрузки GUI. @param src [EN] Parser / [RU] Парсер @param rebuild [EN] Rebuild existing / [RU] Пересобрать @return [EN] True on success / [RU] true при успехе */
	virtual bool Parse(idParser *src, bool rebuild = true);
	/* [EN] HandleEvent: handles an input event for this window/children: focus, mouse clicks/hover, scripts, returns command/action string; drives all UI interaction. [RU] HandleEvent: обрабатывает событие ввода окна/детей: фокус, клики/hover, скрипты, возвращает команду; управляет взаимодействием UI. @param event [EN] Input event / [RU] Событие ввода @param updateVisuals [EN] Output redraw flag / [RU] Флаг перерисовки @return [EN] Command/action string or NULL / [RU] Строка команды или NULL */
	virtual const char *HandleEvent(const sysEvent_t *event, bool *updateVisuals);
	/* [EN] CalcRects: calculates screen rectangles for window at parent x/y; used before drawing/input tests. [RU] CalcRects: вычисляет экранные прямоугольники окна при родительских x/y; перед отрисовкой/попаданиями. @param x [EN] Parent X / [RU] X родителя @param y [EN] Parent Y / [RU] Y родителя */
	void	CalcRects(float x, float y);
	/* [EN] Redraw: draws the window and its children at x/y (update animations/transitions then render); main per-frame UI drawing entry. [RU] Redraw: рисует окно и детей в x/y (обновляет анимации/переходы затем рендер); основная отрисовка UI. @param x [EN] Parent X / [RU] X родителя @param y [EN] Parent Y / [RU] Y родителя */
	virtual void Redraw(float x, float y);

	/* [EN] ArchiveToDictionary: writes window properties/state into idDict (optionally by names) for save/copy/editor; serializes widget state. [RU] ArchiveToDictionary: записывает свойства/состояние окна в idDict (по именам) для сохранения/копии/редактора; сериализация виджета. @param dict [EN] Target dictionary / [RU] Целевой словарь @param useNames [EN] Use property names / [RU] Использовать имена */
	virtual void ArchiveToDictionary(idDict *dict, bool useNames = true);
	/* [EN] InitFromDictionary: loads window properties/state from idDict (by name or order); restores widget from saved/editor data. [RU] InitFromDictionary: загружает свойства/состояние окна из idDict (по имени/порядку); восстановление виджета. @param dict [EN] Source dictionary / [RU] Словарь @param byName [EN] Resolve by property names / [RU] По именам */
	virtual void InitFromDictionary(idDict *dict, bool byName = true);
	// [EN] PostParse: finalizes parsing after .gui load (computes layout, resolves materials/scripts/cvars); prepares window for use. / [RU] PostParse: завершает разбор после загрузки .gui (раскладка, материалы/скрипты/cvars); готовит окно.
	virtual void PostParse();
	/* [EN] Activate: called when window is shown/hidden or parent activates; runs activate/deactivate scripts and appends commands to act. Changes UI state/actions. [RU] Activate: вызывается при показе/скрытии или активации родителя; запускает activate/deactivate скрипты и добавляет команды в act. Меняет состояние/действия UI. @param activate [EN] True on opening / [RU] true при открытии @param act [EN] Command string output / [RU] Выходная строка команд */
	virtual void Activate( bool activate, idStr &act );
	// [EN] Trigger: runs onTrigger scripts/events for this window (e.g. auto actions); triggers UI logic without direct input. / [RU] Trigger: запускает onTrigger-скрипты/события окна (авто-действия); запускает логику UI без ввода.
	virtual void Trigger();
	// [EN] GainFocus: called when window receives keyboard focus; runs focus-gain scripts/visual feedback. / [RU] GainFocus: вызывается при получении фокуса клавиатуры; скрипты/подсветка.
	virtual void GainFocus();
	// [EN] LoseFocus: called when window loses keyboard focus; runs focus-lost scripts/reset visuals. / [RU] LoseFocus: вызывается при потере фокуса; скрипты потери/сброс вида.
	virtual void LoseFocus();
	// [EN] GainCapture: called when window gains mouse capture (drag starts); runs capture scripts and visual state. / [RU] GainCapture: вызывается при захвате мыши (начало перетаскивания); скрипты/состояние захвата.
	virtual void GainCapture();
	// [EN] LoseCapture: called when window loses mouse capture (drag ends); runs release scripts and stops drag state. / [RU] LoseCapture: вызывается при потере захвата мыши (конец драга); завершение захвата.
	virtual void LoseCapture();
	// [EN] Sized: called when window size changes; updates layout/children/transitions; lets widgets adapt to resize. / [RU] Sized: вызывается при изменении размера; обновляет раскладку/детей/переходы; адаптация виджета.
	virtual void Sized();
	// [EN] Moved: called when window moves; updates layout/anchors; keeps children positioned relative to parent. / [RU] Moved: вызывается при перемещении; обновляет раскладку/якоря; дети следуют за родителем.
	virtual void Moved();
	/* [EN] Draw: draws the window at time/offset (background/border/text/caption/custom); overridden by subclasses for custom rendering. [RU] Draw: рисует окно на время/смещение (фон/рамку/текст/заголовок/своё); наследники переопределяют. @param time [EN] GUI time / [RU] Время @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y */
	virtual void Draw(int time, float x, float y);
	// [EN] MouseExit: called when cursor leaves window/hot area; runs ON_MOUSEEXIT scripts and resets hover. / [RU] MouseExit: вызывается при уходе курсора; ON_MOUSEEXIT и сброс hover.
	virtual void MouseExit();
	// [EN] MouseEnter: called when cursor enters window; runs ON_MOUSEENTER scripts and enables hover. / [RU] MouseEnter: вызывается при входе курсора; ON_MOUSEENTER и hover.
	virtual void MouseEnter();
	/* [EN] DrawBackground: draws window background (material/color) in drawRect; can be overridden by widgets. [RU] DrawBackground: рисует фон окна в drawRect; переопределяется. @param drawRect [EN] Rectangle / [RU] Прямоугольник */
	virtual void DrawBackground(const idRectangle &drawRect);
	/* [EN] RouteMouseCoords: dispatches/translates mouse coordinates to focused/captured child windows; returns command string; drives dragging/scroll widgets. [RU] RouteMouseCoords: передаёт/переводит координаты мыши дочерним окнам; возвращает команду; ведёт перетаскивание/скролл. @param xd [EN] Delta X / [RU] Дельта X @param yd [EN] Delta Y / [RU] Дельта Y @return [EN] Command string / [RU] Строка команды */
	virtual const char *RouteMouseCoords(float xd, float yd);
	/* [EN] SetBuddy: hook for scroll/container parent-child relationship (e.g. slider tells list to scroll); default no-op. [RU] SetBuddy: хук связи контейнер/ребёнок (например, ползунок сообщает списку); по умолчанию пусто. @param buddy [EN] Buddy window / [RU] Buddy-окно */
	virtual void SetBuddy(idWindow *buddy) {};
	/* [EN] HandleBuddyUpdate: hook called by buddy widget when it wants parent/container to update; default no-op. [RU] HandleBuddyUpdate: хук вызова родителя/контейнера от buddy-виджета; по умолчанию пусто. @param buddy [EN] Buddy window / [RU] Buddy-окно */
	virtual void HandleBuddyUpdate(idWindow *buddy) {};
	/* [EN] StateChanged: called when GUI state changed; redraw triggers redraw/updates (e.g. cinematic background) in widgets. [RU] StateChanged: вызывается при изменении состояния GUI; redraw обновляет виджет (кинематографический фон и т.п.). @param redraw [EN] Redraw requested / [RU] Запрос перерисовки */
	virtual void StateChanged( bool redraw );
	/* [EN] ReadFromDemoFile: reconstructs window/children/scripts/properties from demo recording so playback shows the same UI. [RU] ReadFromDemoFile: восстанавливает окно/детей/скрипты/свойства из записи демо для одинакового UI. @param f [EN] Demo file / [RU] Файл демо @param rebuild [EN] Rebuild existing / [RU] Пересобрать */
	virtual void ReadFromDemoFile( class idDemoFile *f, bool rebuild = true );
	/* [EN] WriteToDemoFile: saves window/children/scripts/properties into demo recording for later playback. [RU] WriteToDemoFile: сохраняет окно/детей/скрипты/свойства в запись демо. @param f [EN] Demo file / [RU] Файл демо */
	virtual void WriteToDemoFile( class idDemoFile *f );

	// SaveGame support
	/* [EN] WriteSaveGameString: writes length-prefixed string to savegame (helper for window serialization). [RU] WriteSaveGameString: записывает строку с длиной в сохранение (помощник сериализации окна). @param string [EN] String / [RU] Строка @param savefile [EN] Save file / [RU] Файл сохранения */
	void			WriteSaveGameString( const char *string, idFile *savefile );
	/* [EN] WriteSaveGameTransition: saves transition animation state (target/offset/interpolator) to savegame. [RU] WriteSaveGameTransition: сохраняет состояние перехода (цель/смещение/интерполятор) в сохранение. @param trans [EN] Transition data / [RU] Данные перехода @param savefile [EN] Save file / [RU] Файл сохранения */
	void			WriteSaveGameTransition( idTransitionData &trans, idFile *savefile );
	/* [EN] WriteToSaveGame: virtual serialization of window state/children/scripts/vars/transitions to savegame. [RU] WriteToSaveGame: виртуальная сериализация окна/детей/скриптов/переменных/переходов в сохранение. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	WriteToSaveGame( idFile *savefile );
	/* [EN] ReadSaveGameString: reads length-prefixed string from savegame into idStr. [RU] ReadSaveGameString: читает строку с длиной из сохранения в idStr. @param string [EN] Output string / [RU] Выходная строка @param savefile [EN] Save file / [RU] Файл сохранения */
	void			ReadSaveGameString( idStr &string, idFile *savefile );
	/* [EN] ReadSaveGameTransition: restores transition animation state from savegame. [RU] ReadSaveGameTransition: восстанавливает состояние перехода из сохранения. @param trans [EN] Transition data / [RU] Данные перехода @param savefile [EN] Save file / [RU] Файл сохранения */
	void			ReadSaveGameTransition( idTransitionData & trans, idFile *savefile );
	/* [EN] ReadFromSaveGame: virtual restoration of window state/children/scripts/vars/transitions from savegame. [RU] ReadFromSaveGame: виртуальное восстановление окна/детей/скриптов/переменных/переходов из сохранения. @param savefile [EN] Save file / [RU] Файл сохранения */
	virtual void	ReadFromSaveGame( idFile *savefile );
	// [EN] FixupTransitions: rebuilds transition offsets/pointers after window/dictionary load so animations target correct vars. / [RU] FixupTransitions: пересобирает смещения/указатели переходов после загрузки окна/словаря.
	void			FixupTransitions();
	// [EN] HasAction: virtual hook called when window has an action script (default no-op); subclasses may react. / [RU] HasAction: виртуальный хук наличия action-скрипта (пусто); наследники могут реагировать.
	virtual void HasAction(){};
	// [EN] HasScripts: virtual hook called when window has scripts (default no-op); subclasses may react. / [RU] HasScripts: виртуальный хук наличия скриптов окна (пусто); наследники могут реагировать.
	virtual void HasScripts(){};

	// [EN] FixupParms: resolves script command parameter variables after window/children created (name lookups to actual vars). / [RU] FixupParms: разрешает переменные параметров скриптов после создания окна/детей (имена → реальные переменные).
	void FixupParms();
	/* [EN] GetScriptString: reads a named script command string (e.g. action) into out; used by tools/editor. [RU] GetScriptString: читает строку именованной скриптовой команды в out; для инструментов/редактора. @param name [EN] Script name / [RU] Имя скрипта @param out [EN] Output string / [RU] Выходная строка */
	void GetScriptString(const char *name, idStr &out);
	// [EN] SetScriptParams: prepares script parameter lists/variables for execution after parse. / [RU] SetScriptParams: готовит списки/переменные параметров скриптов к выполнению после разбора.
	void SetScriptParams();
	// [EN] HasOps: returns true if this window has compiled expression ops (EvalRegs needed). / [RU] HasOps: true если у окна есть скомпилированные операции выражений (нужен EvalRegs). / @return [EN] True if ops exist / [RU] true если есть ops
	bool HasOps() {	return (ops.Num() > 0); };
	/* [EN] EvalRegs: evaluates compiled GUI expressions into/from register array, optionally testing one register or forcing evaluation; updates widget variables driven by scripts. [RU] EvalRegs: вычисляет выражения GUI в/из массива регистров, при необходимости проверяя один регистр; обновляет переменные виджета. @param test [EN] Register index to test or -1 / [RU] Индекс регистра для проверки или -1 @param force [EN] Force evaluation / [RU] Принудительно вычислить @return [EN] Test register value / [RU] Значение тестового регистра */
	float EvalRegs(int test = -1, bool force = false);
	// [EN] StartTransition: begins transition animations for window properties (fade/slide); changes visual state smoothly over time. / [RU] StartTransition: запускает анимации переходов свойств окна (затухание/сдвиг); плавно меняет вид.
	void StartTransition();
	/* [EN] AddTransition: registers a new transition for dest variable from from→to values over time with accel/decel; animates widget property. [RU] AddTransition: добавляет переход для переменной dest из from→to за время с ускорением/замедлением; анимирует свойство. @param dest [EN] Target var / [RU] Целевая переменная @param from [EN] Start vec4 / [RU] Начальный vec4 @param to [EN] End vec4 / [RU] Конечный vec4 @param time [EN] Duration ms / [RU] Длительность мс @param accelTime [EN] Accel ms / [RU] Ускорение @param decelTime [EN] Decel ms / [RU] Замедление */
	void AddTransition(idWinVar *dest, idVec4 from, idVec4 to, int time, float accelTime, float decelTime);
	/* [EN] ResetTime: resets window animation time/timeline to given time (used when opened/restarted). [RU] ResetTime: сбрасывает время анимации/таймлайн окна на указанное время. @param time [EN] New time ms / [RU] Новое время мс */
	void ResetTime(int time);
	// [EN] ResetCinematics: resets cinematic backgrounds/materials to start; replays animated UI backgrounds. / [RU] ResetCinematics: сбрасывает кинематографические фоны/материалы к началу; повторяет анимацию фона.
	void ResetCinematics();

	// [EN] NumTransitions: returns number of active transitions in this window/children; used for optimization/status. / [RU] NumTransitions: возвращает число активных переходов окна/детей; для оптимизации/статуса. / @return [EN] Transition count / [RU] Число переходов
	int NumTransitions();

	/* [EN] ParseScript: parses one script list/entry from GUI source with optional time parm and if support; fills idGuiScriptList for later execution. [RU] ParseScript: разбирает скрипт/список из GUI с опциональным временем и if; заполняет idGuiScriptList для выполнения. @param src [EN] Parser / [RU] Парсер @param list [EN] Target list / [RU] Целевой список @param timeParm [EN] Optional time / [RU] Необязательное время @param allowIf [EN] Allow if/else / [RU] Разрешить if/else @return [EN] True on success / [RU] true при успехе */
	bool ParseScript(idParser *src, idGuiScriptList &list, int *timeParm = NULL, bool allowIf = false);
	/* [EN] RunScript: executes the script list for ON_* event index n (mouse/action/enter/etc.); returns true if a command was produced/run. [RU] RunScript: выполняет список скриптов для индекса события ON_* n; true если команда выполнена. @param n [EN] Script event index / [RU] Индекс события @return [EN] True if ran / [RU] true если выполнен */
	bool RunScript(int n);
	/* [EN] RunScriptList: executes a GUI script command list (actions/commands) and merges resulting command strings; affects UI/game commands. [RU] RunScriptList: выполняет список скриптовых команд GUI и объединяет строки команд; влияет на команды UI/игры. @param src [EN] Script list / [RU] Список скриптов @return [EN] True if executed / [RU] true если выполнен */
	bool RunScriptList(idGuiScriptList *src);
	/* [EN] SetRegs: sets a named GUI register variable to given value string (used by properties/state); changes expression value. [RU] SetRegs: задаёт именованный регистр GUI значением-строкой; меняет значение выражения. @param key [EN] Register name / [RU] Имя регистра @param val [EN] Value string / [RU] Строка значения */
	void SetRegs(const char *key, const char *val);
	/* [EN] ParseExpression: compiles a GUI expression from parser into expression ops/registers for a variable/component; returns register index; drives dynamic UI properties. [RU] ParseExpression: компилирует выражение GUI из парсера в ops/регистры для переменной/компонента; возвращает индекс регистра; динамические свойства UI. @param src [EN] Parser / [RU] Парсер @param var [EN] Optional target var / [RU] Необязательная переменная @param component [EN] Component index / [RU] Индекс компонента @return [EN] Register index / [RU] Индекс регистра */
	int ParseExpression( idParser *src, idWinVar *var = NULL, int component = 0 );
	/* [EN] ExpressionConstant: adds a float constant to expression registers and returns its register index; used by compiled expressions. [RU] ExpressionConstant: добавляет float-константу в регистры выражений и возвращает индекс; для скомпилированных выражений. @param f [EN] Constant value / [RU] Значение константы @return [EN] Register index / [RU] Индекс регистра */
	int ExpressionConstant(float f);
	// [EN] RegList: returns pointer to window's register list (GUI expression registers); used by script/parser code. / [RU] RegList: возвращает указатель на список регистров окна; для скриптов/парсера. / @return [EN] Register list pointer / [RU] Указатель списка регистров
	idRegisterList *RegList() { return &regList; }
	/* [EN] AddCommand: appends a console/script command string to window cmd queue; commands run by game/UI after events. [RU] AddCommand: добавляет строку команды в очередь cmd окна; команды выполняются игрой/UI после событий. @param cmd [EN] Command text / [RU] Текст команды */
	void AddCommand(const char *cmd);
	/* [EN] AddUpdateVar: registers a GUI variable for per-frame/live updates (expression evaluation); ensures dynamic widgets refresh. [RU] AddUpdateVar: регистрирует переменную GUI для обновления (вычисление выражений); динамические виджеты обновляются. @param var [EN] Variable / [RU] Переменная */
	void AddUpdateVar(idWinVar *var);
	// [EN] Interactive: returns true if window/widget responds to player input (not just display); controls event routing. / [RU] Interactive: true если окно реагирует на ввод игрока (не только отображение); управляет маршрутизацией событий. / @return [EN] True if interactive / [RU] true если интерактивно
	bool Interactive();
	// [EN] ContainsStateVars: returns true if this window or children reference GUI state variables; affects state syncing/updates. / [RU] ContainsStateVars: true если окно/дети используют переменные состояния GUI; влияет на синхронизацию. / @return [EN] True if state vars present / [RU] true если есть state-переменные
	bool ContainsStateVars();
	/* [EN] SetChildWinVarVal: sets a named variable value on a child window (by child name/var/val); scripts/GUI update child state. [RU] SetChildWinVarVal: задаёт значение переменной дочернего окна (по имени/переменной/значению); скрипты/GUI меняют состояние ребёнка. @param name [EN] Child name / [RU] Имя ребёнка @param var [EN] Variable name / [RU] Имя переменной @param val [EN] Value / [RU] Значение */
	void SetChildWinVarVal(const char *name, const char *var, const char *val);
	// [EN] GetFocusedChild: returns child window that currently has keyboard focus (or NULL); affects key routing. / [RU] GetFocusedChild: возвращает дочернее окно с фокусом (или NULL); маршрутизация клавиш. / @return [EN] Focused child / [RU] Фокусный ребёнок
	idWindow *GetFocusedChild();
	// [EN] GetCaptureChild: returns child window that currently captures mouse (or NULL); affects drag routing. / [RU] GetCaptureChild: возвращает дочернее окно с захватом мыши (или NULL); маршрутизация перетаскивания. / @return [EN] Capture child / [RU] Ребёнок с захватом
	idWindow *GetCaptureChild();
	// [EN] GetComment: returns window comment string for tools/debug. / [RU] GetComment: возвращает строку комментария окна для инструментов/отладки. / @return [EN] Comment string / [RU] Строка комментария
	const char *GetComment() { return comment;  }
	/* [EN] SetComment: sets window comment string (editor/debug metadata). [RU] SetComment: задаёт строку комментария окна (метаданные редактора/отладки). @param p [EN] Comment text / [RU] Текст комментария */
	void SetComment( const char * p) { comment = p; }

	// [EN] cmd: command string accumulated by this window from scripts/GUI events; executed by game/UI later. / [RU] cmd: строка команд, накопленная окном из скриптов/GUI; выполняется игрой/UI позже.
	idStr cmd;

	/* [EN] RunNamedEvent: virtual hook handling custom named events (cvar read/write, GUI notifications); subclasses/windows respond. [RU] RunNamedEvent: виртуальный хук обработки именованных событий (cvar read/write, уведомления); окна/наследники реагируют. @param eventName [EN] Event name / [RU] Имя события */
	virtual void RunNamedEvent		( const char* eventName );

	/* [EN] AddDefinedVar: records a variable defined in this window (unique list) so cleanup/expressions know all owned vars. [RU] AddDefinedVar: записывает переменную, определённую в окне (уникальный список) для очистки/выражений. @param var [EN] Variable / [RU] Переменная */
	void		AddDefinedVar		( idWinVar* var );

	/* [EN] FindChildByPoint: returns deepest child window containing point (x,y), optionally starting below a window; hit-testing/topmost window selection. [RU] FindChildByPoint: находит самого глубокого ребёнка, содержащего точку (x,y), при необходимости ниже окна; выбор верхнего окна. @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @param below [EN] Optional start below window / [RU] Необязательное начало ниже @return [EN] Child pointer or NULL / [RU] Ребёнок или NULL */
	idWindow*	FindChildByPoint	( float x, float y, idWindow* below = NULL );
	/* [EN] GetChildIndex: returns index of child window in children list or -1 if not a child; child order management. [RU] GetChildIndex: возвращает индекс ребёнка в списке или -1; управление порядком детей. @param window [EN] Child window / [RU] Дочернее окно @return [EN] Index or -1 / [RU] Индекс или -1 */
	int			GetChildIndex		( idWindow* window );
	// [EN] GetChildCount: returns number of direct child windows; used for iteration/drawing. / [RU] GetChildCount: возвращает число прямых дочерних окон; для обхода/отрисовки. / @return [EN] Child count / [RU] Число детей
	int			GetChildCount		( void );
	/* [EN] GetChild: returns child window at index (or NULL); iteration helper. [RU] GetChild: возвращает дочернее окно по индексу (или NULL); помощник обхода. @param index [EN] Child index / [RU] Индекс ребёнка @return [EN] Child pointer or NULL / [RU] Ребёнок или NULL */
	idWindow*	GetChild			( int index );
	/* [EN] RemoveChild: removes child window from children list/detaches parent; widget hierarchy change. [RU] RemoveChild: удаляет дочернее окно из списка/отвязывает родителя; изменение иерархии. @param win [EN] Child window / [RU] Дочернее окно */
	void		RemoveChild			( idWindow *win );
	/* [EN] InsertChild: inserts child window before another child (or appends); controls draw/hit-test order. [RU] InsertChild: вставляет дочернее окно перед другим (или в конец); управляет порядком отрисовки/попаданий. @param win [EN] Child to insert / [RU] Вставляемый ребёнок @param before [EN] Reference child / [RU] Опорный ребёнок @return [EN] True if inserted / [RU] true если вставлено */
	bool		InsertChild			( idWindow *win, idWindow* before );

	/* [EN] ScreenToClient: converts rectangle from screen/parent coordinates to this window's client coordinates (in place); layout/input math. [RU] ScreenToClient: переводит прямоугольник из экранных/родительских координат в клиентские окна (на месте); раскладка/ввод. @param rect [EN] Rectangle / [RU] Прямоугольник */
	void		ScreenToClient		( idRectangle* rect );
	/* [EN] ClientToScreen: converts rectangle from this window's client coordinates to screen/parent coordinates; layout/input math. [RU] ClientToScreen: переводит прямоугольник из клиентских координат окна в экранные/родительские; раскладка/ввод. @param rect [EN] Rectangle / [RU] Прямоугольник */
	void		ClientToScreen		( idRectangle* rect );

	/* [EN] UpdateFromDictionary: applies changed properties from idDict to window/children; refreshes GUI from state; true if updated. [RU] UpdateFromDictionary: применяет изменённые свойства из idDict к окну/детям; обновляет GUI из состояния; true при изменениях. @param dict [EN] Dictionary / [RU] Словарь @return [EN] True if updated / [RU] true если обновлено */
	bool		UpdateFromDictionary ( idDict& dict );

protected:

	// [EN] Friend rvGEWindowWrapper: editor wrapper may access window internals. / [RU] Дружественный rvGEWindowWrapper: обёртка редактора имеет доступ к внутренностям окна.
	friend		class rvGEWindowWrapper;

	/* [EN] FindChildByPoint (protected overload): hit-test recursively and also outputs the found child pointer via below**; used internally. [RU] FindChildByPoint (защищённая перегрузка): рекурсивный поиск попадания с выходом найденного ребёнка через below**; внутреннее. @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @param below [EN] Output window / [RU] Выходное окно @return [EN] Found window or NULL / [RU] Найденное окно или NULL */
	idWindow*	FindChildByPoint	( float x, float y, idWindow** below );
	// [EN] SetDefaults: initializes default window properties/flags/colors/rect before parsing/code setup. / [RU] SetDefaults: инициализирует свойства/флаги/цвета/rect окна по умолчанию до разбора/настройки.
	void		SetDefaults			( void );

	// [EN] Friend idSimpleWindow: drawable simple copy may access window state for rendering. / [RU] Дружественный idSimpleWindow: отрисовываемая копия имеет доступ к состоянию окна.
	friend class idSimpleWindow;
	// [EN] Friend idUserInterfaceLocal: owning GUI may access window internals (state/cursors). / [RU] Дружественный idUserInterfaceLocal: GUI-владелец имеет доступ к внутренностям окна.
	friend class idUserInterfaceLocal;
	// [EN] IsSimple: returns true if this window has no complex children/scripts and can use simple draw path; optimization. / [RU] IsSimple: true если окно простое и может использовать простой путь отрисовки; оптимизация. / @return [EN] True if simple / [RU] true если простое
	bool IsSimple();
	// [EN] UpdateWinVars: refreshes all registered update variables for this window before drawing/state evaluation. / [RU] UpdateWinVars: обновляет все зарегистрированные переменные окна перед отрисовкой/вычислением.
	void UpdateWinVars();
	/* [EN] DisableRegister: disables a named expression register (stops its contribution to HUD/menu expressions). [RU] DisableRegister: отключает именованный регистр выражений. @param _name [EN] Register name / [RU] Имя регистра */
	void DisableRegister(const char *_name);
	// [EN] Transition: advances all active transitions/animations for this window by elapsed time and applies values. / [RU] Transition: продвигает активные переходы/анимации окна по времени и применяет значения.
	void Transition();
	// [EN] Time: updates window timeline/time-dependent state (events/cinematics) for current GUI time. / [RU] Time: обновляет таймлайн/зависимое от времени состояние окна для текущего времени GUI.
	void Time();
	/* [EN] RunTimeEvents: executes pending timeline events whose time has arrived; true if events ran. [RU] RunTimeEvents: выполняет ожидающие события таймлайна, время которых наступило; true если выполнены. @param time [EN] Current time / [RU] Текущее время @return [EN] True if events ran / [RU] true если выполнены */
	bool RunTimeEvents(int time);
	// [EN] Dump: prints window/children/properties/scripts debug dump to console; developer diagnostic only. / [RU] Dump: печатает отладочный дамп окна/детей/свойств/скриптов в консоль; только диагностика.
	void Dump();

	// [EN] ExpressionTemporary: allocates a temporary expression register slot (index) during parsing; returns register index. / [RU] ExpressionTemporary: выделяет временный слот регистра выражений при разборе; возвращает индекс. / @return [EN] Temporary register index / [RU] Индекс временного регистра
	int ExpressionTemporary();
	// [EN] ExpressionOp: returns pointer to a newly appended expression opcode in ops list; used by parser/emitters. / [RU] ExpressionOp: возвращает указатель на новый опкод в списке ops; для парсера/эмиттера. / @return [EN] Opcode pointer / [RU] Указатель опкода
	wexpOp_t *ExpressionOp();
	/* [EN] EmitOp: emits an expression opcode with operands a/b into ops, optionally outputs pointer; returns register index of result. [RU] EmitOp: добавляет опкод выражения с операндами a/b в ops; возвращает индекс регистра результата. @param a [EN] Operand A / [RU] Операнд A @param b [EN] Operand B / [RU] Операнд B @param opType [EN] Operation type / [RU] Тип операции @param opp [EN] Optional output op pointer / [RU] Необязательный выход опкода @return [EN] Result register index / [RU] Индекс регистра */
	int EmitOp( int a, int b, wexpOpType_t opType, wexpOp_t **opp = NULL );
	/* [EN] ParseEmitOp: parses/emits a binary operator with precedence priority into expression ops; returns result register. [RU] ParseEmitOp: разбирает/добавляет бинарный оператор с приоритетом в ops; возвращает регистр результата. @param src [EN] Parser / [RU] Парсер @param a [EN] Left register / [RU] Левый регистр @param opType [EN] Operation type / [RU] Операция @param priority [EN] Precedence / [RU] Приоритет @param opp [EN] Optional output op pointer / [RU] Необязательный выход @return [EN] Result register / [RU] Регистр результата */
	int ParseEmitOp( idParser *src, int a, wexpOpType_t opType, int priority, wexpOp_t **opp = NULL );
	/* [EN] ParseTerm: parses a primary expression term (variable/literal/parentheses/function/register) for var/component; returns register index. [RU] ParseTerm: разбирает первичный терм выражения (переменную/литерал/скобки/функцию/регистр) для var/component; возвращает индекс регистра. @param src [EN] Parser / [RU] Парсер @param var [EN] Optional target var / [RU] Необязательная переменная @param component [EN] Component index / [RU] Индекс компонента @return [EN] Register index / [RU] Индекс регистра */
	int ParseTerm( idParser *src, idWinVar *var = NULL, int component = 0 );
	/* [EN] ParseExpressionPriority: parses expression with given minimum operator priority (precedence climbing); emits ops and returns result register. [RU] ParseExpressionPriority: разбирает выражение с минимальным приоритетом операторов; генерирует ops и возвращает регистр результата. @param src [EN] Parser / [RU] Парсер @param priority [EN] Min priority / [RU] Мин. приоритет @param var [EN] Optional var / [RU] Необязательная переменная @param component [EN] Component / [RU] Компонент @return [EN] Result register / [RU] Регистр результата */
	int ParseExpressionPriority( idParser *src, int priority, idWinVar *var = NULL, int component = 0 );
	/* [EN] EvaluateRegisters: executes compiled expression ops over expressionRegisters array (arithmetic/comparisons/logic/vars) for current widget state. [RU] EvaluateRegisters: выполняет скомпилированные опкоды выражений над expressionRegisters (арифметика/сравнения/логика/переменные) для состояния виджета. @param registers [EN] Register array pointer / [RU] Указатель массива регистров */
	void EvaluateRegisters(float *registers);
	// [EN] SaveExpressionParseState: pushes current parser/op/register state before parsing a branch/nested expression (for conditional/ternary). / [RU] SaveExpressionParseState: сохраняет состояние парсера/ops/регистров перед разбором вложенного выражения.
	void SaveExpressionParseState();
	// [EN] RestoreExpressionParseState: restores previously saved expression parse state after branch parsing. / [RU] RestoreExpressionParseState: восстанавливает сохранённое состояние разбора выражений.
	void RestoreExpressionParseState();
	/* [EN] ParseBracedExpression: parses a brace-enclosed expression block from parser and emits its ops; convenience for scripts/conditions. [RU] ParseBracedExpression: разбирает выражение в фигурных скобках и добавляет его ops; удобно для условий. @param src [EN] Parser / [RU] Парсер */
	void ParseBracedExpression(idParser *src);
	/* [EN] ParseScriptEntry: parses one named script entry (ON_MOUSEENTER/ON_ACTION/etc.) into scripts[]; sets UI behavior for event. [RU] ParseScriptEntry: разбирает именованный скрипт (ON_MOUSEENTER/ON_ACTION и т.п.) в scripts[]; задаёт реакцию UI. @param name [EN] Script name / [RU] Имя скрипта @param src [EN] Parser / [RU] Парсер @return [EN] True if parsed / [RU] true если разобран */
	bool ParseScriptEntry(const char *name, idParser *src);
	/* [EN] ParseRegEntry: parses a register declaration entry (name/type/value) from GUI source; adds to regList; affects expression variables. [RU] ParseRegEntry: разбирает объявление регистра (имя/тип/значение) из GUI; добавляет в regList; переменные выражений. @param name [EN] Register name / [RU] Имя регистра @param src [EN] Parser / [RU] Парсер @return [EN] True if parsed / [RU] true если разобран */
	bool ParseRegEntry(const char *name, idParser *src);
	/* [EN] ParseInternalVar: virtual parser hook for window-specific properties; base handles common props, subclasses extend; unknown false. [RU] ParseInternalVar: виртуальный хук разбора свойств окна; база обрабатывает общие, наследники расширяют; неизвестное false. @param name [EN] Property name / [RU] Имя свойства @param src [EN] Parser / [RU] Парсер @return [EN] True if handled / [RU] true если обработано */
	virtual bool ParseInternalVar(const char *name, idParser *src);
	/* [EN] ParseString: reads a string token/value from parser into out idStr (quoted/concatenated); helper for .gui parsing. [RU] ParseString: читает строковый токен/значение в out idStr; помощник разбора .gui. @param src [EN] Parser / [RU] Парсер @param out [EN] Output string / [RU] Выходная строка */
	void ParseString(idParser *src, idStr &out);
	/* [EN] ParseVec4: reads four float components into out idVec4 from parser; helper for .gui vector properties. [RU] ParseVec4: читает четыре float в out idVec4 из парсера; помощник свойств .gui. @param src [EN] Parser / [RU] Парсер @param out [EN] Output vector / [RU] Выходной вектор */
	void ParseVec4(idParser *src, idVec4 &out);
	/* [EN] ConvertRegEntry: converts a named register/property entry value via parser into out string (with tab indentation); used by editor/script conversion. [RU] ConvertRegEntry: преобразует значение именованной записи регистра/свойства через парсер в out (с табами); для редактора/конвертации. @param name [EN] Entry name / [RU] Имя записи @param src [EN] Parser / [RU] Парсер @param out [EN] Output string / [RU] Выходная строка @param tabs [EN] Indentation tabs / [RU] Отступы */
	void ConvertRegEntry(const char *name, idParser *src, idStr &out, int tabs);

	// [EN] Physical X coordinate of window (screen/parent actual position); used for input/transform calculations. / [RU] Физическая X-координата окна; для ввода/преобразований.
	float actualX;					// physical coords
	// [EN] Physical Y coordinate of window. / [RU] Физическая Y-координата окна.
	float actualY;					// ''
	// [EN] Unique child ID number of window (used in GUI hierarchy). / [RU] Числовой ID ребёнка окна (иерархия GUI).
	int	  childID;					// this childs id
	// [EN] Window flag bitmask (WIN_*): visibility, focus, capture, border, modal, clip, transform etc. / [RU] Маска флагов окна (WIN_*): видимость, фокус, захват, рамка, модальность, обрезка, трансформация и т.п.
	unsigned int flags;             // visible, focus, mouseover, cursor, border, etc..
	// [EN] GUI time (ms) when window was last processed/run; used for timing/animation. / [RU] Время GUI (мс) последней обработки окна; для тайминга/анимации.
	int lastTimeRun;				//
	// [EN] Overall draw rectangle of window in parent/own coordinates (updated by CalcClientRect). / [RU] Общий прямоугольник отрисовки окна (обновляется CalcClientRect).
	idRectangle drawRect;			// overall rect
	// [EN] Client area rectangle (inside border/padding). / [RU] Клиентский прямоугольник (внутри рамки/отступов).
	idRectangle clientRect;			// client area
	// [EN] Window origin point (center used as transform pivot). / [RU] Точка origin окна (центр для pivot преобразований).
	idVec2	origin;

	// [EN] Timeline/time stamp used by window for effects and transitions (ms). / [RU] Временная метка таймлайна окна для эффектов/переходов (мс).
	int timeLine;					// time stamp used for various fx
	// [EN] Horizontal offset applied during layout/transition (e.g. sliding windows). / [RU] Горизонтальное смещение при раскладке/переходе.
	float xOffset;
	// [EN] Vertical offset applied during layout/transition. / [RU] Вертикальное смещение при раскладке/переходе.
	float yOffset;
	// [EN] Forced aspect width for preserving proportions on resize. / [RU] Принудительная ширина аспекта при изменении размера.
	float forceAspectWidth;
	// [EN] Forced aspect height for preserving proportions. / [RU] Принудительная высота аспекта.
	float forceAspectHeight;
	// [EN] Material horizontal UV scale for background drawing. / [RU] Масштаб UV материала по X для фона.
	float matScalex;
	// [EN] Material vertical UV scale for background drawing. / [RU] Масштаб UV материала по Y для фона.
	float matScaley;
	// [EN] Border thickness in pixels for framed windows. / [RU] Толщина рамки в пикселях.
	float borderSize;
	// [EN] Text X alignment offset (nudges text rect). / [RU] Смещение выравнивания текста по X.
	float textAlignx;
	// [EN] Text Y alignment offset. / [RU] Смещение выравнивания текста по Y.
	float textAligny;
	// [EN] Window name string (used in lookups/scripts). / [RU] Строка имени окна (поиск/скрипты).
	idStr	name;
	// [EN] Window comment string (editor/debug metadata). / [RU] Строка комментария окна (редактор/отладка).
	idStr	comment;
	// [EN] Shear vector applied as a 2D skew transform to window drawing. / [RU] Вектор сдвига для 2D-наклона при отрисовке окна.
	idVec2	shear;

	// [EN] Text shadow offset in pixels (0 = no shadow); similar to shadow pass in Draw. / [RU] Смещение тени текста в пикселях (0 — без тени).
	signed char	textShadow;
	// [EN] Font index used for window text (from device context fonts). / [RU] Индекс шрифта окна (из шрифтов контекста).
	unsigned char fontNum;
	// [EN] Mouse cursor shape index (arrow/hand) over this window. / [RU] Индекс формы курсора мыши (стрелка/рука) над окном.
	unsigned char cursor;					//
	// [EN] Text alignment mode (left/center/right). / [RU] Режим выравнивания текста (лево/центр/право).
	signed char	textAlign;

	// [EN] noTime GUI variable: disables timing/animation updates for this window when true. / [RU] Переменная noTime: отключает обновление времени/анимации окна.
	idWinBool	noTime;					//
	// [EN] visible GUI variable: whether window is shown/drawn. / [RU] Переменная visible: показывать/рисовать окно.
	idWinBool	visible;				//
	// [EN] noEvents GUI variable: if true, window ignores mouse/input events (display-only). / [RU] Переменная noEvents: окно игнорирует события ввода (только отображение).
	idWinBool	noEvents;
	// [EN] rect GUI variable: window position/size rectangle. / [RU] Переменная rect: прямоугольник позиции/размера окна.
	idWinRectangle rect;				// overall rect
	// [EN] backColor GUI variable: background RGBA color. / [RU] Переменная backColor: цвет фона.
	idWinVec4	backColor;
	// [EN] matColor GUI variable: material tint RGBA color. / [RU] Переменная matColor: цвет материала.
	idWinVec4	matColor;
	// [EN] foreColor GUI variable: foreground/text RGBA color. / [RU] Переменная foreColor: цвет текста.
	idWinVec4	foreColor;
	// [EN] hoverColor GUI variable: highlight color when hovered/focused. / [RU] Переменная hoverColor: цвет подсветки при наведении/фокусе.
	idWinVec4	hoverColor;
	// [EN] borderColor GUI variable: border RGBA color. / [RU] Переменная borderColor: цвет рамки.
	idWinVec4	borderColor;
	// [EN] textScale GUI variable: text scale factor. / [RU] Переменная textScale: масштаб текста.
	idWinFloat	textScale;
	// [EN] rotate GUI variable: rotation angle in radians/degrees for window transform. / [RU] Переменная rotate: угол поворота окна.
	idWinFloat	rotate;
	// [EN] text GUI variable: displayed text string. / [RU] Переменная text: отображаемая строка.
	idWinStr	text;
	// [EN] backGroundName GUI variable: background material name. / [RU] Переменная backGroundName: имя фонового материала.
	idWinBackground	backGroundName;			//

	// [EN] List of variables defined on this window (owned idWinVar pointers) for cleanup/expression management. / [RU] Список переменных окна (idWinVar) для очистки/выражений.
	idList<idWinVar*> definedVars;
	// [EN] List of variables needing dynamic per-frame/live updates (registered by AddUpdateVar). / [RU] Список переменных для динамических обновлений (AddUpdateVar).
	idList<idWinVar*> updateVars;

	// [EN] Text layout rectangle (client rect adjusted by alignment/padding). / [RU] Прямоугольник раскладки текста.
	idRectangle textRect;			// text extented rect
	// [EN] Resolved background material pointer (from backGroundName). / [RU] Указатель фонового материала (из backGroundName).
	const idMaterial *background;         // background asset

	// [EN] Parent window pointer; NULL for desktop root. / [RU] Указатель родителя; NULL для desktop.
	idWindow *parent;				// parent window
	// [EN] Owned list of direct child windows; drawn/hit-tested in order. / [RU] Список прямых дочерних окон; отрисовка/попадания по порядку.
	idList<idWindow*> children;		// child windows
	// [EN] List of drawWin_t entries pairing idWindow and idSimpleWindow for rendering children. / [RU] Список drawWin_t (окно + простое окно) для отрисовки детей.
	idList<drawWin_t> drawWindows;

	// [EN] Child window that currently has keyboard focus; NULL if none. / [RU] Дочернее окно с фокусом клавиатуры; NULL если нет.
	idWindow *focusedChild;			// if a child window has the focus
	// [EN] Child window that currently captures mouse (drag/scroll); NULL if none. / [RU] Дочернее окно с захватом мыши; NULL если нет.
	idWindow *captureChild;			// if a child window has mouse capture
	// [EN] Child window currently under the mouse cursor (for hover/enter-exit events); NULL if none. / [RU] Дочернее окно под курсором мыши; NULL если нет.
	idWindow *overChild;			// if a child window has mouse capture
	// [EN] True if mouse cursor is currently over this window (hover state). / [RU] true если курсор над окном (hover).
	bool hover;

	// [EN] Device context pointer used to draw this window/children. / [RU] Указатель контекста устройства для отрисовки окна/детей.
	idDeviceContext *dc;

	// [EN] Owning local user interface pointer. / [RU] Указатель локального интерфейса-владельца.
	idUserInterfaceLocal *gui;

	// [EN] Static cvar controlling GUI debug drawing (developer diagnostics). / [RU] Статический cvar отладочной отрисовки GUI.
	static idCVar gui_debug;
	// [EN] Static cvar controlling GUI editor mode (developer tools/editor overlay). / [RU] Статический cvar режима редактора GUI.
	static idCVar gui_edit;

	// [EN] Array of owned script lists indexed by ON_* event id; scripts run on UI events. / [RU] Массив списков скриптов по событиям ON_*; выполняются при событиях UI.
	idGuiScriptList *scripts[SCRIPT_COUNT];
	// [EN] Saved temporary expression/register state pointer used during expression parsing. / [RU] Указатель сохранённого временного состояния выражений/регистров при разборе.
	bool *saveTemps;

	// [EN] Owned list of scheduled timeline events (scripts running at times). / [RU] Список запланированных событий таймлайна (скрипты по времени).
	idList<idTimeLineEvent*> timeLineEvents;
	// [EN] List of active property transition animations (fade/slide). / [RU] Список активных переходов свойств (затухание/сдвиг).
	idList<idTransitionData> transitions;

	// [EN] Static table marking temporary expression registers during parsing; shared by windows. / [RU] Статическая таблица временных регистров выражений при разборе.
	static bool registerIsTemporary[MAX_EXPRESSION_REGISTERS]; // statics to assist during parsing

	// [EN] Compiled expression bytecode/ops evaluated by EvalRegs. / [RU] Скомпилированные операции выражений для EvalRegs.
	idList<wexpOp_t> ops;			   	// evaluate to make expressionRegisters
	// [EN] Float register values used while evaluating expressions. / [RU] Значения float-регистров при вычислении выражений.
	idList<float> expressionRegisters;
	// [EN] Pointer to saved ops list (for nested/conditional expression parsing); restored later. / [RU] Указатель сохранённого списка ops (вложенные/условные выражения).
	idList<wexpOp_t> *saveOps;			   	// evaluate to make expressionRegisters
	// [EN] List of owned named events (rvNamedEvent) callable by scripts/GUI. / [RU] Список именованных событий (rvNamedEvent), вызываемых скриптами/GUI.
	idList<rvNamedEvent*>		namedEvents;		//  added named events
	// [EN] Pointer to saved expression registers list during nested parsing. / [RU] Указатель сохранённого списка регистров выражений при вложенном разборе.
	idList<float> *saveRegs;

	// [EN] List of GUI registers bound to this window, used for expressions/scripts. / [RU] Список регистров GUI окна для выражений/скриптов.
	idRegisterList regList;

	// [EN] hideCursor GUI variable: whether mouse cursor is hidden while over this window. / [RU] Переменная hideCursor: скрывать курсор мыши над окном.
	idWinBool	hideCursor;
};

/* [EN] AddDefinedVar inline: adds variable to definedVars unique list; used during parsing/registration. [RU] AddDefinedVar inline: добавляет переменную в уникальный список definedVars; при разборе/регистрации. @param var [EN] Variable to add / [RU] Добавляемая переменная */
ID_INLINE void idWindow::AddDefinedVar( idWinVar* var ) {
	definedVars.AddUnique( var );
}

// [EN] End of window header include guard. / [RU] Конец стража включения заголовка окна.
#endif /* !__WINDOW_H__ */
