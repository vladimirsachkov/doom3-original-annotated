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
[EN] File overview (UserInterface.cpp): implementation of the local GUI manager
     (idUserInterfaceManagerLocal) and one live GUI screen (idUserInterfaceLocal).
     The manager owns the shared 2D device context, keeps lists of loaded GUIs
     (guis) and GUIs reconstructed for demo playback (demoGuis), allocates and
     frees interfaces and list models, finds cached screens by .gui path,
     hot-reloads changed files, prints memory diagnostics and purges unreferenced
     non-menu GUIs around level loads. Sharing depends on interactive/unique flags
     and a reference count: FindGui reuses a cached screen and calls AddRef unless
     a separate unique/interactive copy is requested. A screen loads a .gui file
     in InitFromFile (the parser builds the desktop window tree idWindow), owns
     state variables (idDict) and cursor coordinates, routes input events
     (including single-key capture for rebinding through bindHandler), draws via
     Redraw/DrawCursor, activates/triggers/updates UI scripts, tracks interactive
     status, and serializes state into savegames and demo recordings. A missing
     .gui file does not fail: a black 640x480 desktop with white
     "Invalid GUI: <path>" text is built and registered. Everything here controls
     HUD/menus/PDA display, input and commands queued/returned by GUI scripts; it
     does not modify the 3D world directly, except when game code executes those
     returned UI commands.
[RU] Обзор файла (UserInterface.cpp): реализация локального менеджера GUI
     (idUserInterfaceManagerLocal) и одного живого экрана интерфейса
     (idUserInterfaceLocal). Менеджер владеет общим 2D-контекстом устройства,
     хранит списки загруженных GUI (guis) и GUI для воспроизведения демо
     (demoGuis), выделяет и освобождает интерфейсы и модели списков, ищет
     кэшированные экраны по пути .gui, перезагружает изменённые файлы, печатает
     диагностику памяти и удаляет неиспользуемые не-менюшные GUI при загрузке
     уровней. Совместное использование зависит от флагов interactive/unique и
     счётчика ссылок: FindGui переиспользует кэшированный экран и вызывает
     AddRef, если только не запрошена отдельная уникальная/интерактивная копия.
     Экран загружает .gui-файл в InitFromFile (парсер строит дерево окон desktop
     типа idWindow), хранит переменные состояния (idDict) и координаты курсора,
     направляет события ввода (включая захват одной клавиши для переназначения
     через bindHandler), рисует через Redraw/DrawCursor, активирует/запускает/
     обновляет скрипты UI, отслеживает интерактивность и сериализует состояние в
     сейвы и записи демо. Отсутствующий .gui-файл не приводит к отказу: строится
     чёрный desktop 640x480 с белой надписью "Invalid GUI: <путь>", который
     регистрируется в менеджере. Всё здесь управляет показом HUD/меню/PDA, вводом
     и командами GUI-скриптов; на 3D-мир напрямую не влияет, кроме случая, когда
     игровой код выполняет возвращённые команды UI.
=============================================================================
*/
// [EN] Include the engine's precompiled header (common engine types and declarations). / [RU] Подключение предкомпилированного заголовка движка (общие типы и объявления движка).
#include "../idlib/precompiled.h"
// [EN] Stop precompiled-header inclusion for this translation unit; following includes are processed normally. / [RU] Остановка включения предкомпилированного заголовка в этом модуле; последующие include обрабатываются обычно.
#pragma hdrstop

// [EN] Include the concrete GUI list model idListGUILocal, created by AllocListGUI(); it mirrors list items into GUI state. / [RU] Подключение конкретной модели списка idListGUILocal, создаваемой AllocListGUI(); она записывает элементы списка в состояние GUI.
#include "ListGUILocal.h"
// [EN] Include idDeviceContext and the virtual GUI constants (640x480), used for drawing, fonts, clipping and cursor rendering. / [RU] Подключение idDeviceContext и виртуальных констант GUI (640x480), используемых для рисования, шрифтов, обрезки и отрисовки курсора.
#include "DeviceContext.h"
// [EN] Include the base GUI window class idWindow (root desktop tree, scripts, flags such as WIN_MENUGUI/WIN_DESKTOP). / [RU] Подключение базового класса GUI-окна idWindow (корневое дерево desktop, скрипты, флаги WIN_MENUGUI/WIN_DESKTOP).
#include "Window.h"
// [EN] Include declarations of idUserInterfaceLocal and idUserInterfaceManagerLocal implemented in this file. / [RU] Подключение объявлений idUserInterfaceLocal и idUserInterfaceManagerLocal, реализуемых в этом файле.
#include "UserInterfaceLocal.h"

// [EN] Existing comment translation: r_skipGuiShaders debug cvar: 1 = don't render any gui elements on surfaces.
//      This file only reads it in Redraw() and returns early when the integer value is > 5. The renderer registers the
//      cvar with range 0..3 (1 = skip all GUI elements on surfaces, 2 = skip drawing but still handle events,
//      3 = draw but skip events), so values 1..3 are handled inside idWindow code rather than by this > 5 check.
// [RU] Перевод существующего комментария: отладочная cvar r_skipGuiShaders: 1 = не рисовать GUI-элементы на поверхностях.
//      Этот файл читает её только в Redraw() и выходит досрочно, если целое значение > 5. Рендерер регистрирует
//      cvar с диапазоном 0..3 (1 = пропустить все GUI-элементы на поверхностях, 2 = не рисовать, но обрабатывать
//      события, 3 = рисовать, но пропускать события), поэтому значения 1..3 обрабатываются внутри кода idWindow,
//      а не этой проверкой > 5.
extern idCVar r_skipGuiShaders;		// 1 = don't render any gui elements on surfaces

// [EN] uiManagerLocal: the single global concrete GUI manager object. It owns the shared idDeviceContext (dc),
//      the virtual screen rectangle (screenRect) and the guis/demoGuis lists; it is constructed at program
//      startup, initialized by Init() and released by Shutdown(). Game code usually reaches it via uiManager.
// [RU] uiManagerLocal: единственный глобальный конкретный объект менеджера GUI. Владеет общим idDeviceContext (dc),
//      прямоугольником виртуального экрана (screenRect) и списками guis/demoGuis; создаётся при старте программы,
//      инициализируется Init() и освобождается Shutdown(). Игровой код обычно обращается к нему через uiManager.
idUserInterfaceManagerLocal	uiManagerLocal;
// [EN] uiManager: public global pointer declared in UserInterface.h, pointing at uiManagerLocal for the whole
//      process lifetime. Game code, materials and tools call GUI allocation/finding through it; no ownership
//      is transferred and the pointer is never re-pointed here.
// [RU] uiManager: публичный глобальный указатель из UserInterface.h, указывающий на uiManagerLocal всё время
//      работы процесса. Через него игровой код, материалы и инструменты вызывают выделение/поиск GUI; владение
//      не передаётся, и в этом файле указатель никогда не переназначается.
idUserInterfaceManager *	uiManager = &uiManagerLocal;

// [EN] Section: implementation of idUserInterfaceManagerLocal, declared in UserInterfaceLocal.h. It is a friend
//      of idUserInterfaceLocal, so it can read private fields such as interactive in ListGuis(); conversely
//      idUserInterfaceLocal is a friend of the manager and accesses guis, demoGuis and dc directly.
// [RU] Раздел: реализация idUserInterfaceManagerLocal из UserInterfaceLocal.h. Он является другом
//      idUserInterfaceLocal, поэтому может читать закрытые поля вроде interactive в ListGuis(); обратно
//      idUserInterfaceLocal — друг менеджера и напрямую обращается к guis, demoGuis и dc.
/*
===============================================================================

	idUserInterfaceManagerLocal

===============================================================================
*/

/*
====================
[EN] idUserInterfaceManagerLocal::Init
     Initializes the GUI manager once at UI startup: sets the virtual screen
     rectangle to fixed coordinates (0,0,640,480) and initializes the shared
     device context (fonts, cursor/scrollbar materials, default colors).
[RU] idUserInterfaceManagerLocal::Init
     Инициализирует менеджер GUI один раз при запуске интерфейса: задаёт
     прямоугольник виртуального экрана (0,0,640,480) и инициализирует общий
     контекст устройства (шрифты, материалы курсора/полос прокрутки, цвета).
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: without this HUD/menu text, cursors and GUI materials cannot
     be drawn; it only prepares shared resources and does not touch gameplay.
[RU] В игре: без этого не будут рисоваться текст HUD/меню, курсоры и
     GUI-материалы; метод только готовит общие ресурсы и не меняет геймплей.
====================
*/
void idUserInterfaceManagerLocal::Init() {
	// [EN] Virtual screen rectangle (0,0)-(640,480): all GUI coordinates are clamped relative to this area. / [RU] Прямоугольник виртуального экрана (0,0)-(640,480): относительно него ограничиваются все координаты GUI.
	screenRect = idRectangle(0, 0, 640, 480);
	// [EN] Initialize the shared 2D device context: loads fonts, white material, cursor/scrollbar images and colors. / [RU] Инициализировать общий 2D-контекст: загрузить шрифты, белый материал, изображения курсора/полос прокрутки и цвета.
	dc.Init();
}

/*
====================
[EN] idUserInterfaceManagerLocal::Shutdown
     Releases all manager-owned GUI resources at engine shutdown: deletes every
     idUserInterfaceLocal in guis and demoGuis (their destructors free desktop
     window trees) and shuts down the shared device context.
[RU] idUserInterfaceManagerLocal::Shutdown
     Освобождает все ресурсы GUI при завершении движка: удаляет каждый
     idUserInterfaceLocal из guis и demoGuis (их деструкторы освобождают деревья
     окон desktop) и закрывает общий контекст устройства.
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: called on exit/restart; prevents resource leaks between
     sessions/restarts, has no direct effect on gameplay or the 3D world.
[RU] В игре: вызывается при выходе/перезапуске; предотвращает утечки ресурсов
     между сессиями/перезапусками, напрямую на геймплей и 3D-мир не влияет.
====================
*/
void idUserInterfaceManagerLocal::Shutdown() {
	// [EN] Delete every loaded GUI object and clear the guis list; DeleteContents(true) calls delete on each pointer. / [RU] Удалить все загруженные объекты GUI и очистить список guis; DeleteContents(true) вызывает delete для каждого указателя.
	guis.DeleteContents( true );
	// [EN] Delete every demo-playback GUI object and clear demoGuis as well. / [RU] Удалить все объекты GUI демо-воспроизведения и очистить demoGuis.
	demoGuis.DeleteContents( true );
	// [EN] Shut down the shared device context (frees font/clip lists and marks it uninitialized). / [RU] Закрыть общий контекст устройства (освобождает списки шрифтов/обрезки и помечает его неинициализированным).
	dc.Shutdown();
}

/*
====================
[EN] idUserInterfaceManagerLocal::Touch
     Warms the GUI cache for one .gui file: allocates a new interface, loads it
     with InitFromFile(name) (which registers it in uiManagerLocal.guis), and
     intentionally leaves it allocated because the original `delete gui;` line
     is commented out. Later FindGui() calls can reuse this loaded instance.
[RU] idUserInterfaceManagerLocal::Touch
     Прогревает кэш GUI для одного .gui-файла: выделяет новый интерфейс,
     загружает его через InitFromFile(name) (регистрируя в uiManagerLocal.guis)
     и намеренно оставляет выделенным, т.к. исходная строка `delete gui;`
     закомментирована. Последующие вызовы FindGui() смогут переиспользовать
     этот загруженный экземпляр.
@param name [EN] Virtual path of the .gui file to load / [RU] Виртуальный путь загружаемого .gui-файла
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: called from precache commands (touchGui) so opening a menu/HUD
     does not hitch on first use. It only loads UI resources; if name is empty
     InitFromFile returns false without registering and the new object is leaked.
[RU] В игре: вызывается из команд предзагрузки (touchGui), чтобы первое
     открытие меню/HUD не вызывало рывка. Только загружает ресурсы UI; при пустом
     name InitFromFile вернёт false без регистрации, и новый объект потеряется.
====================
*/
void idUserInterfaceManagerLocal::Touch( const char *name ) {
	// [EN] Allocate a fresh empty interface (refcount starts at 1); no .gui is loaded yet. / [RU] Выделить новый пустой интерфейс (счётчик ссылок начинается с 1); .gui ещё не загружен.
	idUserInterface *gui = Alloc();
	// [EN] Load/parse the .gui file into the new object; return value is ignored (missing file builds the error desktop). / [RU] Загрузить/разобрать .gui-файл в новый объект; результат игнорируется (отсутствующий файл создаёт ошибочный desktop).
	gui->InitFromFile( name );
// [EN] Existing commented-out line translation: `delete gui;` is disabled on purpose. Deleting here would leave the
//      pointer in uiManagerLocal.guis dangling (InitFromFile registered it) and discard the warmed cache.
// [RU] Перевод существующей закомментированной строки: `delete gui;` отключён намеренно. Удаление здесь оставило
//      бы висячий указатель в uiManagerLocal.guis (InitFromFile уже зарегистрировал объект) и выбросило прогрев кэша.
//	delete gui;
}

/*
====================
[EN] idUserInterfaceManagerLocal::WritePrecacheCommands
     Writes one console command `touchGui <path>` per currently loaded GUI into
     the given file, and also echoes each command to the console log. The
     precache system stores these commands so a later startup/level can preload
     the same interface files.
[RU] idUserInterfaceManagerLocal::WritePrecacheCommands
     Записывает по одной консольной команде `touchGui <путь>` для каждого
     загруженного GUI в указанный файл и дублирует каждую команду в консольный
     лог. Система предзагрузки сохраняет команды, чтобы следующий запуск/уровень
     заранее загрузил те же файлы интерфейса.
@param f [EN] Output command file (idFile, must be writable/non-NULL) / [RU] Выходной файл команд (idFile, должен быть доступен для записи и не NULL)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: improves loading smoothness by pre-warming GUI files; does not
     alter any player, HUD, menu or world state by itself.
[RU] В игре: ускоряет загрузку за счёт прогрева GUI-файлов; сам по себе не меняет
     состояние игрока, HUD, меню или мира.
====================
*/
void idUserInterfaceManagerLocal::WritePrecacheCommands( idFile *f ) {

	// [EN] Number of currently loaded GUI instances in the manager list. / [RU] Число текущих загруженных экземпляров GUI в списке менеджера.
	int c = guis.Num();
	// [EN] Iterate over every loaded GUI and emit its touch command. / [RU] Пройти по всем загруженным GUI и вывести команду прогрева для каждого.
	for( int i = 0; i < c; i++ ) {
		// [EN] Local buffer for one command line; fixed 1024 bytes, no explicit bounds check on sprintf below. / [RU] Локальный буфер для одной строки команды; фиксированные 1024 байта, явной проверки границ в sprintf ниже нет.
		char	str[1024];
		// [EN] Format `touchGui <source path>` followed by newline; Name() returns the GUI's source path. / [RU] Сформировать `touchGui <путь источника>` с переводом строки; Name() возвращает путь источника GUI.
		sprintf( str, "touchGui %s\n", guis[i]->Name() );
		// [EN] Echo the generated command to the engine console/log (useful to see precache output). / [RU] Продублировать сформированную команду в консоль/лог движка (удобно видеть результат предзагрузки).
		common->Printf( "%s", str );
		// [EN] Write the command into the requested precache file (no error check on the Printf result). / [RU] Записать команду в указанный файл предзагрузки (результат Printf не проверяется).
		f->Printf( "%s", str );
	}
}

/*
====================
[EN] idUserInterfaceManagerLocal::SetSize
     Forwards the real screen width/height to the shared device context. The
     context keeps virtual size 640x480 and computes xScale = 640/width,
     yScale = 480/height so virtual GUI coordinates scale to the current
     resolution (zero width or height makes both scales zero).
[RU] idUserInterfaceManagerLocal::SetSize
     Передаёт реальные ширину/высоту экрана в общий контекст устройства.
     Контекст хранит виртуальный размер 640x480 и вычисляет xScale = 640/width,
     yScale = 480/height, чтобы виртуальные координаты GUI масштабировались под
     текущее разрешение (нулевые ширина или высота обнуляют оба масштаба).
@param width [EN] Real screen width in pixels / [RU] Реальная ширина экрана в пикселях
@param height [EN] Real screen height in pixels / [RU] Реальная высота экрана в пикселях
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: changes visual scale/position of HUD, menus and PDA after a
     resolution change; does not affect gameplay logic.
[RU] В игре: меняет визуальный масштаб/положение HUD, меню и PDA после смены
     разрешения; на игровую логику не влияет.
====================
*/
void idUserInterfaceManagerLocal::SetSize( float width, float height ) {
	// [EN] Pass the screen dimensions to the shared device context to recompute virtual-to-screen scales. / [RU] Передать размеры экрана общему контексту устройства для пересчёта масштабов «виртуальный экран -> экран».
	dc.SetSize( width, height );
}

/*
====================
[EN] idUserInterfaceManagerLocal::BeginLevelLoad
     First half of GUI cleanup around a level load: for every loaded GUI whose
     desktop does NOT have the WIN_MENUGUI flag, resets its reference count to 0
     via ClearRefs(), marking it as purgeable. Main-menu GUIs (WIN_MENUGUI) keep
     their references and remain cached across levels. The original immediate
     delete/RemoveIndex block inside is commented out; actual deletion happens in
     EndLevelLoad() after checking material references.
[RU] idUserInterfaceManagerLocal::BeginLevelLoad
     Первая половина очистки GUI при загрузке уровня: для каждого загруженного
     GUI, чей desktop НЕ имеет флаг WIN_MENUGUI, сбрасывает счётчик ссылок в 0
     через ClearRefs(), помечая его на удаление. GUI главного меню (WIN_MENUGUI)
     сохраняют ссылки и остаются в кэше между уровнями. Исходный блок
     немедленного delete/RemoveIndex закомментирован; реальное удаление идёт в
     EndLevelLoad() после проверки ссылок материалов.
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: frees HUD/PDA/etc. screens from the previous level and keeps
     the main menu loaded; affects UI memory and reload behavior between maps, not
     the 3D world directly.
[RU] В игре: освобождает экраны HUD/PDA и т.п. прошлого уровня, сохраняя
     загруженное главное меню; влияет на память UI и перезагрузку между картами,
     а не на 3D-мир напрямую.
====================
*/
void idUserInterfaceManagerLocal::BeginLevelLoad() {
	// [EN] Snapshot of the current number of loaded GUIs. / [RU] Снимок текущего числа загруженных GUI.
	int c = guis.Num();
	// [EN] Visit each GUI in the manager list. / [RU] Пройти по каждому GUI в списке менеджера.
	for ( int i = 0; i < c; i++ ) {
		// [EN] If the desktop does not carry WIN_MENUGUI (not a main-menu GUI), it is eligible for purging. / [RU] Если desktop не имеет флага WIN_MENUGUI (не GUI главного меню), он подлежит очистке.
		if ( (guis[ i ]->GetDesktop()->GetFlags() & WIN_MENUGUI) == 0 ) {
			// [EN] Zero the reference count so EndLevelLoad() will consider deleting this GUI; refs may be raised again by FindGui(). / [RU] Обнулить счётчик ссылок, чтобы EndLevelLoad() мог удалить этот GUI; FindGui() может снова увеличить refs.
			guis[ i ]->ClearRefs();
			// [EN] Original commented-out block (lines below until */): immediate `delete guis[i]`, `RemoveIndex(i)`,
			//      `i--; c--;` are disabled. Deleting during BeginLevelLoad could invalidate GUI pointers still used by
			//      materials/callers, so the code defers removal to EndLevelLoad() and its material-reference scan.
			// [RU] Исходный закомментированный блок (строки ниже до */): немедленные `delete guis[i]`, `RemoveIndex(i)`,
			//      `i--; c--;` отключены. Удаление в BeginLevelLoad могло бы сделать недействительными указатели GUI, ещё
			//      используемые материалами/вызывающими, поэтому удаление отложено до EndLevelLoad() с проверкой материалов.
			/*
			delete guis[ i ];
			guis.RemoveIndex( i );
			i--; c--;
			*/
		}
	}
}

/*
====================
[EN] idUserInterfaceManagerLocal::EndLevelLoad
     Second half of GUI cleanup after a level has loaded. Scans loaded GUIs; for
     each with GetRefs() == 0 it checks every material declaration (via
     declManager->DeclByIndex(DECL_MATERIAL, j, false), i.e. without forcing
     parsing) for material->GlobalGui() == guis[i]. If any material still uses
     that GUI, it is kept; otherwise the GUI is deleted and removed from guis
     (indices i and c are adjusted to keep scanning correctly).
[RU] idUserInterfaceManagerLocal::EndLevelLoad
     Вторая половина очистки GUI после загрузки уровня. Проходит по загруженным
     GUI; для каждого с GetRefs() == 0 проверяет все объявления материалов (через
     declManager->DeclByIndex(DECL_MATERIAL, j, false), т.е. без принудительного
     разбора), не равен ли material->GlobalGui() == guis[i]. Если материал ещё
     использует этот GUI, он сохраняется; иначе GUI удаляется и убирается из guis
     (i и c корректируются, чтобы не пропустить элементы).
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: frees stale HUD/PDA/menu screens after a map loads while keeping
     any screen referenced by materials (e.g. GUI surfaces) alive; prevents both
     memory growth and dangling material pointers, does not alter level logic.
[RU] В игре: освобождает устаревшие экраны HUD/PDA/меню после загрузки карты,
     сохраняя экраны, на которые ссылаются материалы (например, GUI-поверхности);
     предотвращает рост памяти и висячие указатели материалов, логику уровня не меняет.
====================
*/
void idUserInterfaceManagerLocal::EndLevelLoad() {
	// [EN] Snapshot of the list length; both c and i are adjusted below when an element is removed. / [RU] Снимок длины списка; при удалении элемента ниже корректируются и c, и i.
	int c = guis.Num();
	// [EN] Scan each loaded GUI. / [RU] Пройти по каждому загруженному GUI.
	for ( int i = 0; i < c; i++ ) {
		// [EN] Only GUIs with zero references (marked by BeginLevelLoad or genuinely unused) are candidates for deletion. / [RU] Удалять можно только GUI с нулевыми ссылками (помеченные BeginLevelLoad или реально неиспользуемые).
		if ( guis[i]->GetRefs() == 0 ) {
			// [EN] Existing commented-out debug print translation: `common->Printf( "purging %s.\n", ... )` would report each purged GUI path. / [RU] Перевод существующего закомментированного отладочного вывода: `common->Printf( "purging %s.\n", ... )` печатал бы путь каждого удаляемого GUI.
			//common->Printf( "purging %s.\n", guis[i]->GetSourceFile() );

			// [EN] Existing comment translation: "use this to make sure no materials still reference this gui" - start optimistic
			//      and set remove=false if any material's GlobalGui() equals this GUI.
			// [RU] Перевод существующего комментария: «используем это, чтобы убедиться, что материалы ещё не ссылаются на этот GUI» —
			//      начинаем с remove=true и ставим remove=false, если GlobalGui() какого-либо материала равен этому GUI.
			// use this to make sure no materials still reference this gui
			// [EN] Candidate flag: true means no material references this GUI, so it may be deleted. / [RU] Флаг-кандидат: true означает, что ни один материал не ссылается на GUI, и его можно удалить.
			bool remove = true;
			// [EN] Iterate over all known material declarations (index 0..count-1). / [RU] Перебрать все известные объявления материалов (индекс 0..count-1).
			for ( int j = 0; j < declManager->GetNumDecls( DECL_MATERIAL ); j++ ) {
				// [EN] Fetch material declaration j without forcing it to parse (forceParse=false); cast to const idMaterial. / [RU] Получить объявление материала j без принудительного разбора (forceParse=false); привести к const idMaterial.
				const idMaterial *material = static_cast<const idMaterial *>(declManager->DeclByIndex( DECL_MATERIAL, j, false ));
				// [EN] If this material has this GUI as its global GUI surface, keep the GUI alive and stop scanning materials. / [RU] Если у материала глобальной GUI-поверхностью является этот GUI, оставить GUI живым и прекратить перебор материалов.
				if ( material->GlobalGui() == guis[i] ) {
					// [EN] Mark as referenced (not removable); the GUI stays in the manager list. / [RU] Помечаем как используемый (не удаляемый); GUI остаётся в списке менеджера.
					remove = false;
					// [EN] One material reference is enough; no need to inspect the remaining materials. / [RU] Одной ссылки материала достаточно; остальные материалы можно не проверять.
					break;
				}
			}
			// [EN] No material references this zero-ref GUI: delete the object. / [RU] Ни один материал не ссылается на GUI с нулевыми ссылками: удалить объект.
			if ( remove ) {
				// [EN] Destroy the GUI and its desktop window tree. / [RU] Уничтожить GUI и его дерево окон desktop.
				delete guis[ i ];
				// [EN] Remove the deleted pointer from the manager list (shifts later elements left). / [RU] Убрать удалённый указатель из списка менеджера (сдвигает следующие элементы влево).
				guis.RemoveIndex( i );
				// [EN] Compensate for the left shift: decrement i (so loop i++ rechecks the new element at i) and c (list got shorter). / [RU] Компенсировать сдвиг: уменьшить i (чтобы i++ проверил новый элемент на позиции i) и c (список стал короче).
				i--; c--;
			}
		}
	}
}

/*
====================
[EN] idUserInterfaceManagerLocal::Reload
     Hot-reloads loaded GUIs from their .gui source files. If all is false, asks
     the file system for each source file's timestamp without reading its bytes
     (ReadFile with NULL buffer) and skips the GUI when the timestamp is not newer
     than the stored timeStamp. Otherwise calls InitFromFile on the same GUI object
     (default rebuild=true, cache=true), which destroys/recreates its desktop tree,
     and prints `reloading <path>.`
[RU] idUserInterfaceManagerLocal::Reload
     Горячая перезагрузка загруженных GUI из их .gui-файлов. Если all == false,
     запрашивает у файловой системы метку времени каждого исходника без чтения
     байтов (ReadFile с буфером NULL) и пропускает GUI, если метка не новее
     сохранённого timeStamp. Иначе вызывает InitFromFile для того же объекта GUI
     (по умолчанию rebuild=true, cache=true), что уничтожает и заново строит
     дерево desktop, и печатает `reloading <путь>.`
@param all [EN] True to reload every loaded GUI regardless of timestamps; false to reload only changed files / [RU] true — перезагрузить все GUI независимо от времени; false — только изменённые файлы
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: a developer/editor feature for tweaking .gui layouts live; it
     changes what menus/HUD display on the next redraw and can reset their parsed
     state, but does not change game logic or the 3D world directly.
[RU] В игре: инструмент разработчика/редактора для правки .gui-разметки на лету;
     меняет отображение меню/HUD при следующей перерисовке и может сбросить их
     разобранное состояние, но напрямую не меняет игровую логику или 3D-мир.
====================
*/
void idUserInterfaceManagerLocal::Reload( bool all ) {
	// [EN] Timestamp returned by the file system for the current source file. / [RU] Метка времени, возвращённая файловой системой для текущего исходного файла.
	ID_TIME_T ts;

	// [EN] Number of loaded GUI entries to inspect. / [RU] Число загруженных записей GUI для проверки.
	int c = guis.Num();
	// [EN] Iterate over all loaded GUIs. / [RU] Пройти по всем загруженным GUI.
	for ( int i = 0; i < c; i++ ) {
		// [EN] In incremental mode (all == false), check whether the source file is newer. / [RU] В инкрементальном режиме (all == false) проверить, новее ли исходный файл.
		if ( !all ) {
			// [EN] Read only the timestamp of the .gui source (NULL buffer means no content load); missing file yields FILE_NOT_FOUND_TIMESTAMP. / [RU] Прочитать только метку времени .gui-исходника (буфер NULL — содержимое не загружается); отсутствующий файл даёт FILE_NOT_FOUND_TIMESTAMP.
			fileSystem->ReadFile( guis[i]->GetSourceFile(), NULL, &ts );
			// [EN] Skip reload when the file is not newer than the timestamp recorded when this GUI was last loaded. / [RU] Пропустить перезагрузку, если файл не новее метки времени, записанной при последней загрузке этого GUI.
			if ( ts <= guis[i]->GetTimeStamp() ) {
				// [EN] Continue with the next GUI (unchanged file). / [RU] Перейти к следующему GUI (файл не изменился).
				continue;
			}
		}

		// [EN] Reparse the same GUI object from its source path; defaults rebuild the desktop tree and reuse caching path. / [RU] Заново разобрать тот же объект GUI из его пути источника; значения по умолчанию пересобирают дерево desktop.
		guis[i]->InitFromFile( guis[i]->GetSourceFile() );
		// [EN] Log the reloaded file path to the console. / [RU] Вывести в консоль путь перезагруженного файла.
		common->Printf( "reloading %s.\n", guis[i]->GetSourceFile() );
	}
}

/*
====================
[EN] idUserInterfaceManagerLocal::ListGuis
     Diagnostic dump of all loaded GUIs to the console: prints a header, then for
     every GUI its estimated size in KiB (Size()/1024), reference count, whether
     it is interactive/unique or a shared copy (reads private field `interactive`
     through friend access), source path, desktop transition count, and a final
     summary with total count, copies, unique count and total MiB.
[RU] idUserInterfaceManagerLocal::ListGuis
     Диагностический вывод всех загруженных GUI в консоль: печатает заголовок,
     затем для каждого GUI его оценку размера в КиБ (Size()/1024), счётчик ссылок,
     признак интерактивного/уникального или общей копии (читает закрытое поле
     `interactive` через friend-доступ), путь источника, число переходов desktop и
     итоговую сводку: всего, копий, уникальных, суммарные МиБ.
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: only developer/diagnostic output (memory/refcount debugging of
     UI screens); no effect on gameplay, input, rendering or the 3D world.
[RU] В игре: только вывод для разработчика/диагностики (память и ссылки
     UI-экранов); на геймплей, ввод, отрисовку и 3D-мир не влияет.
====================
*/
void idUserInterfaceManagerLocal::ListGuis() const {
	// [EN] Number of loaded GUI entries to print. / [RU] Число загруженных записей GUI для вывода.
	int c = guis.Num();
	// [EN] Print table header columns: estimated size, reference count, GUI name/path. / [RU] Напечатать заголовок таблицы: оценка размера, число ссылок, имя/путь GUI.
	common->Printf( "\n   size   refs   name\n" );
	// [EN] Accumulator for total estimated GUI memory in bytes. / [RU] Накопитель суммарной оценки памяти GUI в байтах.
	size_t total = 0;
	// [EN] Counter of shared/non-interactive ("copy") GUIs. / [RU] Счётчик общих/неинтерактивных («copy») GUI.
	int copies = 0;
	// [EN] Counter of interactive/unique GUIs. / [RU] Счётчик интерактивных/уникальных GUI.
	int unique = 0;
	// [EN] Loop over all loaded GUIs. / [RU] Перебор всех загруженных GUI.
	for ( int i = 0; i < c; i++ ) {
		// [EN] Typed alias for the current GUI element (friend access to idUserInterfaceLocal). / [RU] Типизированный псевдоним текущего элемента GUI (friend-доступ к idUserInterfaceLocal).
		idUserInterfaceLocal *gui = guis[i];
		// [EN] Estimated memory footprint of this GUI in bytes from its Size() method. / [RU] Оценка занимаемой этим GUI памяти в байтах из его метода Size().
		size_t sz = gui->Size();
		// [EN] Mark as unique when the GUI is interactive; shared HUD-like GUIs count as copies. / [RU] Считать уникальным, если GUI интерактивен; общие HUD-подобные GUI считаются копиями.
		bool isUnique = guis[i]->interactive;
		// [EN] Update the unique counter for interactive GUIs. / [RU] Увеличить счётчик уникальных для интерактивных GUI.
		if ( isUnique ) {
			// [EN] One more unique GUI. / [RU] Ещё один уникальный GUI.
			unique++;
		} else {
			// [EN] Otherwise this GUI shares its loaded definition/instance like a copy. / [RU] Иначе этот GUI разделяет загруженное определение/экземпляр как копия.
			copies++;
		}
		// [EN] Print one row: size in KiB, refs, unique/copy label, source path, number of desktop transitions. / [RU] Напечатать строку: размер в КиБ, ссылки, метка unique/copy, путь источника, число переходов desktop.
		common->Printf( "%6.1fk %4i (%s) %s ( %i transitions )\n", sz / 1024.0f, guis[i]->GetRefs(), isUnique ? "unique" : "copy", guis[i]->GetSourceFile(), guis[i]->desktop->NumTransitions() );
		// [EN] Add this GUI's estimated size to the total bytes accumulator. / [RU] Прибавить оценку размера этого GUI к сумме байтов.
		total += sz;
	}
	// [EN] Print final totals: GUI count, copies, unique count and total memory in MiB. / [RU] Напечатать итоги: число GUI, копий, уникальных и суммарную память в МиБ.
	common->Printf( "===========\n  %i total Guis ( %i copies, %i unique ), %.2f total Mbytes", c, copies, unique, total / ( 1024.0f * 1024.0f ) );
}

/*
====================
[EN] idUserInterfaceManagerLocal::CheckGui
     Checks whether a .gui file exists and can be opened for reading: opens it
     read-only with fileSystem->OpenFileRead(qpath), closes it and returns true
     if non-NULL, otherwise returns false. It does not parse or validate syntax.
[RU] idUserInterfaceManagerLocal::CheckGui
     Проверяет, существует ли .gui-файл и открывается ли он на чтение: открывает
     его через fileSystem->OpenFileRead(qpath), закрывает и возвращает true при
     успехе, иначе false. Синтаксис и содержимое не разбираются.
@param qpath [EN] Virtual path of the .gui file to check / [RU] Виртуальный путь проверяемого .gui-файла
@return [EN] True if the file exists and opens, false otherwise / [RU] true, если файл существует и открывается, иначе false
[EN] In the game: used to validate that a menu/HUD GUI file is available
     before/while loading; only file-existence check, no direct gameplay effect.
[RU] В игре: используется для проверки наличия файла меню/HUD перед загрузкой
     или при загрузке; только проверка существования файла, прямого влияния на
     геймплей нет.
====================
*/
bool idUserInterfaceManagerLocal::CheckGui( const char *qpath ) const {
	// [EN] Try to open the .gui file for reading; NULL means missing/unreadable. / [RU] Попытаться открыть .gui-файл на чтение; NULL означает отсутствие/недоступность.
	idFile *file = fileSystem->OpenFileRead( qpath );
	// [EN] If the file opened successfully, close it and report success. / [RU] Если файл открылся успешно, закрыть его и сообщить об успехе.
	if ( file ) {
		// [EN] Release the temporary idFile handle. / [RU] Освободить временный дескриптор idFile.
		fileSystem->CloseFile( file );
		// [EN] File exists and was readable. / [RU] Файл существует и был доступен для чтения.
		return true;
	}
	// [EN] Open failed (missing file/archive entry); report unavailable. / [RU] Открытие не удалось (нет файла/записи в архиве); сообщить о недоступности.
	return false;
}

/*
====================
[EN] idUserInterfaceManagerLocal::Alloc
     Allocates a fresh empty idUserInterfaceLocal object with refs = 1, no
     desktop and no loaded .gui yet. The caller is responsible for calling
     InitFromFile() and for releasing it (directly or through management lists).
[RU] idUserInterfaceManagerLocal::Alloc
     Выделяет новый пустой объект idUserInterfaceLocal с refs = 1, без desktop и
     без загруженного .gui. Вызывающий должен вызвать InitFromFile() и затем
     освободить объект (напрямую или через списки менеджера).
@return [EN] Newly allocated GUI interface (never NULL except out-of-memory) / [RU] Новый выделенный интерфейс GUI (NULL только при нехватке памяти)
[EN] In the game: creates a screen object before opening a menu/HUD/PDA; it has
     no visible or gameplay effect until a file is loaded and the screen is used.
[RU] В игре: создаёт объект экрана перед открытием меню/HUD/PDA; никакого
     видимого или игрового эффекта нет, пока файл не загружен и экран не используется.
====================
*/
idUserInterface *idUserInterfaceManagerLocal::Alloc( void ) const {
	// [EN] Construct and return a new empty local interface; ownership passes to the caller/manager list. / [RU] Создать и вернуть новый пустой локальный интерфейс; владение переходит вызывающему/списку менеджера.
	return new idUserInterfaceLocal();
}

/*
====================
[EN] idUserInterfaceManagerLocal::DeAlloc
     Deallocates a GUI by searching for its pointer in the manager's `guis`
     list: if found, deletes the object and removes its entry; if not found (or
     gui is NULL), does nothing at all (it does not delete untracked objects and
     does not touch demoGuis). Intended mainly for one-off precached GUIs.
[RU] idUserInterfaceManagerLocal::DeAlloc
     Освобождает GUI, ища его указатель в списке `guis` менеджера: если найден,
     удаляет объект и убирает запись; если не найден (или gui == NULL), ничего не
     делает (не удаляет неотслеживаемые объекты и не трогает demoGuis).
     Предназначен в основном для разовых предзагруженных GUI.
@param gui [EN] Interface pointer to free (may be NULL; must be registered to actually delete) / [RU] Указатель интерфейса для освобождения (может быть NULL; для реального удаления должен быть зарегистрирован)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: frees an unused menu/HUD screen object from memory; no direct
     gameplay effect. If the pointer was not in `guis`, the call is silently ignored.
[RU] В игре: освобождает неиспользуемый объект экрана меню/HUD из памяти; прямого
     влияния на геймплей нет. Если указателя не было в `guis`, вызов молча игнорируется.
====================
*/
void idUserInterfaceManagerLocal::DeAlloc( idUserInterface *gui ) {
	// [EN] NULL is allowed and simply means nothing to free. / [RU] NULL допустим и означает, что освобождать нечего.
	if ( gui ) {
		// [EN] Number of entries in the manager's loaded-GUI list. / [RU] Число записей в списке загруженных GUI менеджера.
		int c = guis.Num();
		// [EN] Linear search for the pointer in the list. / [RU] Линейный поиск указателя в списке.
		for ( int i = 0; i < c; i++ ) {
			// [EN] Pointer match: this entry is the tracked object to free. / [RU] Совпадение указателя: эта запись — отслеживаемый объект для освобождения.
			if ( guis[i] == gui ) {
				// [EN] Delete the GUI object (its destructor frees the desktop tree). / [RU] Удалить объект GUI (деструктор освобождает дерево desktop).
				delete guis[i];
				// [EN] Remove its now-dangling entry from the manager list. / [RU] Убрать его теперь висячую запись из списка менеджера.
				guis.RemoveIndex( i );
				// [EN] Done after the first match (pointers are expected to be unique in guis). / [RU] Готово после первого совпадения (указатели в guis предполагаются уникальными).
				return;
			}
		}
	}
}

/*
====================
[EN] idUserInterfaceManagerLocal::FindGui
     Finds or creates a GUI for a .gui source path.
     1) Searches `guis` case-insensitively by GetSourceFile().
     2) If an entry matches: when forceNOTUnique is false and either needUnique is
        true or the cached GUI IsInteractive(), the loop breaks to create a fresh
        instance instead of sharing it; otherwise AddRef() is called and the
        cached pointer is returned.
     3) If no reusable GUI was found and autoLoad is true, Alloc() creates a new
        object, InitFromFile(qpath) loads it (missing files still succeed as an
        "Invalid GUI" placeholder), SetUniqued(!forceNOTUnique && needUnique) is
        applied and the object is returned. If InitFromFile returns false, the new
        object is deleted. With autoLoad false, NULL is returned when nothing
        suitable was cached.
[RU] idUserInterfaceManagerLocal::FindGui
     Находит или создаёт GUI по пути исходника .gui.
     1) Ищет в `guis` без учёта регистра по GetSourceFile().
     2) Если запись совпала: когда forceNOTUnique == false и при этом needUnique ==
        true или кэшированный GUI IsInteractive(), цикл прерывается, чтобы создать
        новый экземпляр вместо общего; иначе вызывается AddRef() и возвращается
        кэшированный указатель.
     3) Если подходящий GUI не найден и autoLoad == true, Alloc() создаёт новый
        объект, InitFromFile(qpath) загружает его (отсутствующий файл всё равно
        даёт заглушку "Invalid GUI"), выставляется SetUniqued(!forceNOTUnique &&
        needUnique), и объект возвращается. Если InitFromFile вернул false, новый
        объект удаляется. При autoLoad == false и отсутствии подходящего кэша
        возвращается NULL.
@param qpath [EN] Virtual path of the .gui file / [RU] Виртуальный путь .gui-файла
@param autoLoad [EN] True to allocate/load a new GUI if no reusable cached one exists / [RU] true — выделить/загрузить новый GUI, если подходящего кэша нет
@param needUnique [EN] Caller needs a separate non-shared GUI instance / [RU] Вызывающему нужен отдельный, не общий экземпляр GUI
@param forceNOTUnique [EN] If true, ignore needUnique and reuse any matching cached GUI (even interactive), suppressing unique-copy creation / [RU] Если true, игнорировать needUnique и переиспользовать любой совпавший кэшированный GUI (даже интерактивный), не создавая уникальную копию
@return [EN] GUI interface pointer, or NULL if not found and not auto-loaded / [RU] Указатель интерфейса GUI или NULL, если не найден и авто-загрузка выключена
[EN] In the game: this is how game code obtains menus, HUD overlays, PDA and
     mini-game screens. Interactive/menu screens get their own stateful instance,
     while passive HUD GUIs can be shared and reference-counted; returned commands
     later drive game/UI transitions. Refcounts also decide which screens are
     purged between levels.
[RU] В игре: так игровой код получает экраны меню, HUD, PDA и мини-игр.
     Интерактивные/менюшные экраны получают собственный экземпляр с состоянием,
     а пассивные HUD-GUI могут разделяться и учитываться счётчиком ссылок;
     возвращённые команды затем управляют переходами игры/UI. Счётчики ссылок также
     определяют, какие экраны будут удалены между уровнями.
====================
*/
idUserInterface *idUserInterfaceManagerLocal::FindGui( const char *qpath, bool autoLoad, bool needUnique, bool forceNOTUnique ) {
	// [EN] Number of entries currently in the loaded GUI cache list. / [RU] Число записей в текущем списке кэша загруженных GUI.
	int c = guis.Num();

	// [EN] Look for an existing GUI with the same source path. / [RU] Поиск существующего GUI с тем же путём источника.
	for ( int i = 0; i < c; i++ ) {
		// [EN] Typed local alias of the current cache entry (manager has friend access). / [RU] Типизированный локальный псевдоним текущей записи кэша (менеджер имеет friend-доступ).
		idUserInterfaceLocal *gui = guis[i];
		// [EN] Case-insensitive path match against this GUI's saved source file path. / [RU] Совпадение пути без учёта регистра с сохранённым путём источника этого GUI.
		if ( !idStr::Icmp( guis[i]->GetSourceFile(), qpath ) ) {
			// [EN] Do not reuse this cached entry if a unique copy was requested (and not forbidden), or if it is interactive; break to create a fresh one. / [RU] Не переиспользовать запись, если запрошена уникальная копия (и это не запрещено) или если GUI интерактивен; прервать цикл, чтобы создать новый.
			if ( !forceNOTUnique && ( needUnique || guis[i]->IsInteractive() ) ) {
				// [EN] Leave the search loop without returning so a new instance can be allocated below. / [RU] Выйти из цикла поиска без возврата, чтобы ниже выделить новый экземпляр.
				break;
			}
			// [EN] Reuse the cached GUI: increment its reference count so it stays alive for this caller too. / [RU] Переиспользовать кэшированный GUI: увеличить счётчик ссылок, чтобы он оставался жив и для этого вызывающего.
			guis[i]->AddRef();
			// [EN] Return the shared cached interface pointer. / [RU] Вернуть указатель общего кэшированного интерфейса.
			return guis[i];
		}
	}

	// [EN] No reusable cached GUI found; only load a fresh one when autoLoad is requested. / [RU] Подходящего кэшированного GUI нет; новый загружается только при autoLoad.
	if ( autoLoad ) {
		// [EN] Allocate a fresh empty interface object (refs = 1). / [RU] Выделить новый пустой объект интерфейса (refs = 1).
		idUserInterface *gui = Alloc();
		// [EN] Load/parse qpath into the new object; false only for empty/NULL path (missing files produce placeholder and true). / [RU] Загрузить/разобрать qpath в новый объект; false только для пустого/NULL пути (отсутствующий файл даёт заглушку и true).
		if ( gui->InitFromFile( qpath ) ) {
			// [EN] Mark uniqueness as requested: forceNOTUnique forces false, otherwise needUnique is stored. / [RU] Выставить уникальность по запросу: forceNOTUnique принудительно даёт false, иначе сохраняется needUnique.
			gui->SetUniqued( forceNOTUnique ? false : needUnique );
			// [EN] Return the newly loaded GUI to the caller. / [RU] Вернуть вызывающему только что загруженный GUI.
			return gui;
		} else {
			// [EN] Loading failed (empty path): free the untracked new object to avoid a leak. / [RU] Загрузка не удалась (пустой путь): освободить неотслеживаемый новый объект, чтобы не было утечки.
			delete gui;
		}
	}
	// [EN] Nothing reusable cached and autoLoad was false (or load failed): report absence. / [RU] Ничего подходящего в кэше нет, а autoLoad == false (или загрузка не удалась): сообщить об отсутствии.
	return NULL;
}

/*
====================
[EN] idUserInterfaceManagerLocal::FindDemoGui
     Finds a GUI previously restored/created during demo playback by matching
     qpath case-insensitively against each demoGuis entry's source file. Unlike
     FindGui(), it does NOT call AddRef() and does not use or modify `guis`.
[RU] idUserInterfaceManagerLocal::FindDemoGui
     Находит GUI, ранее восстановленный/созданный при воспроизведении демо,
     сравнивая qpath без учёта регистра с исходным файлом каждой записи demoGuis.
     В отличие от FindGui(), НЕ вызывает AddRef() и не использует/не меняет `guis`.
@param qpath [EN] Virtual path of the .gui file / [RU] Виртуальный путь .gui-файла
@return [EN] Matching demo GUI pointer or NULL if not found / [RU] Указатель демо-GUI или NULL, если не найден
[EN] In the game: used by the demo reader during playback to reuse GUI screens
     already recreated from the stream; normal single-player rendering does not
     call it. No direct effect on the 3D world.
[RU] В игре: используется читателем демо при воспроизведении для переиспользования
     экранов GUI, уже восстановленных из потока; при обычной игре/рендере не
     вызывается. На 3D-мир напрямую не влияет.
====================
*/
idUserInterface *idUserInterfaceManagerLocal::FindDemoGui( const char *qpath ) {
	// [EN] Number of GUI instances registered for demo playback. / [RU] Число экземпляров GUI, зарегистрированных для воспроизведения демо.
	int c = demoGuis.Num();
	// [EN] Scan the demo GUI list. / [RU] Пройти по списку демо-GUI.
	for ( int i = 0; i < c; i++ ) {
		// [EN] Case-insensitive source path match; return pointer without increasing refs. / [RU] Совпадение пути источника без учёта регистра; вернуть указатель без увеличения refs.
		if ( !idStr::Icmp( demoGuis[i]->GetSourceFile(), qpath ) ) {
			// [EN] Found: return the existing demo GUI. / [RU] Найдено: вернуть существующий демо-GUI.
			return demoGuis[i];
		}
	}
	// [EN] No demo GUI with this source path exists. / [RU] Демо-GUI с таким путём источника не существует.
	return NULL;
}

/*
====================
[EN] idUserInterfaceManagerLocal::AllocListGUI
     Allocates a concrete GUI list model (idListGUILocal, derived from idListGUI)
     used to feed items into a listDef widget; the caller fills it and frees it
     with FreeListGUI(). It does not touch loaded GUIs or the 3D world.
[RU] idUserInterfaceManagerLocal::AllocListGUI
     Выделяет конкретную модель списка GUI (idListGUILocal, наследник idListGUI),
     через которую элементы передаются виджету listDef; вызывающий заполняет её
     и освобождает через FreeListGUI(). Не трогает загруженные GUI и 3D-мир.
@return [EN] New GUI list model / [RU] Новая модель списка GUI
[EN] In the game: used to populate menus such as save/load slots or server
     lists; affects UI list display/selection, not gameplay directly.
[RU] В игре: используется для наполнения меню вроде слотов сохранения/загрузки
     или списков серверов; влияет на отображение/выбор в UI-списках, а не на
     геймплей напрямую.
====================
*/
idListGUI *	idUserInterfaceManagerLocal::AllocListGUI( void ) const {
	// [EN] Construct and return the concrete local list model. / [RU] Создать и вернуть конкретную локальную модель списка.
	return new idListGUILocal();
}

/*
====================
[EN] idUserInterfaceManagerLocal::FreeListGUI
     Deletes a list model previously allocated by AllocListGUI(), freeing its
     stored item strings/ids and releasing heap memory. Passing NULL is safe
     because C++ delete of NULL does nothing.
[RU] idUserInterfaceManagerLocal::FreeListGUI
     Удаляет модель списка, ранее выделенную AllocListGUI(), освобождая строки и
     id элементов и кучную память. Передача NULL безопасна: delete NULL в C++
     ничего не делает.
@param listgui [EN] List model to free (may be NULL) / [RU] Освобождаемая модель списка (может быть NULL)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: frees memory after a menu list (save slots, server list, etc.)
     is done; no direct gameplay, input or rendering effect.
[RU] В игре: освобождает память после того, как меню со списком (слоты
     сохранения, список серверов и т.п.) больше не нужно; на геймплей, ввод и
     отрисовку напрямую не влияет.
====================
*/
void idUserInterfaceManagerLocal::FreeListGUI( idListGUI *listgui ) {
	// [EN] Destroy the list model (virtual destructor releases derived idListGUILocal data). / [RU] Уничтожить модель списка (виртуальный деструктор освобождает данные наследника idListGUILocal).
	delete listgui;
}

// [EN] Section: implementation of idUserInterfaceLocal, one live GUI screen object. It wraps a state dictionary
//      (idDict), a desktop window tree (idWindow*), cursor coordinates, flags (active/loading/interactive/uniqued),
//      reference count, and optional key-binding capture handler. Each instance represents a loaded .gui screen.
// [RU] Раздел: реализация idUserInterfaceLocal — одного живого экрана GUI. Он объединяет словарь состояния
//      (idDict), дерево окон desktop (idWindow*), координаты курсора, флаги (active/loading/interactive/uniqued),
//      счётчик ссылок и необязательный обработчик захвата клавиш для переназначения. Каждый экземпляр — это
//      загруженный .gui-экран.
/*
===============================================================================

	idUserInterfaceLocal

===============================================================================
*/

/*
====================
[EN] idUserInterfaceLocal::idUserInterfaceLocal
     Constructs an empty, inert GUI screen: cursor at (0,0), no desktop window
     tree, loading/active/interactive/uniqued all false, no bind handler, GUI time
     zeroed, and reference count set to 1 (the creator/manager holds one
     reference). Nothing is loaded or drawn until InitFromFile() is called.
[RU] idUserInterfaceLocal::idUserInterfaceLocal
     Создаёт пустой, неактивный экран GUI: курсор в (0,0), дерева окон desktop
     нет, флаги loading/active/interactive/uniqued сброшены, обработчика захвата
     клавиш нет, время GUI ноль, счётчик ссылок равен 1 (одна ссылка у
     создателя/менеджера). Ничего не загружается и не рисуется до InitFromFile().
@return [EN] Nothing (constructor) / [RU] Ничего (конструктор)
[EN] In the game: creates the object behind a future HUD/menu/PDA screen; by
     itself it is invisible and has no effect on gameplay or the 3D world.
[RU] В игре: создаёт объект будущего экрана HUD/меню/PDA; сам по себе он невидим
     и не влияет на геймплей или 3D-мир.
====================
*/
idUserInterfaceLocal::idUserInterfaceLocal() {
	// [EN] Start the virtual cursor at the top-left origin (x = 0, y = 0); no screen-space conversion yet. / [RU] Начальная позиция виртуального курсора в левом верхнем углу (x = 0, y = 0); пересчёта в экранные координаты ещё нет.
	cursorX = cursorY = 0.0;
	// [EN] No root desktop window yet; InitFromFile() allocates it. / [RU] Корневого окна desktop ещё нет; его создаёт InitFromFile().
	desktop = NULL;
	// [EN] Not currently loading/parsing a .gui file, so Redraw() may draw once a desktop exists. / [RU] Загрузка/разбор .gui-файла сейчас не идёт, поэтому Redraw() может рисовать, как только появится desktop.
	loading = false;
	// [EN] GUI starts inactive (not opened/activated by Activate(true,...)); Active() returns false initially. / [RU] GUI стартует неактивным (не открыт через Activate(true,...)); Active() изначально возвращает false.
	active = false;
	// [EN] GUI starts non-interactive; InitFromFile()/StateChanged() recompute this from the desktop tree and "noninteractive" state. / [RU] GUI стартует неинтерактивным; InitFromFile()/StateChanged() пересчитывают флаг по дереву desktop и состоянию "noninteractive".
	interactive = false;
	// [EN] Not marked unique yet; FindGui()/SetUniqued() updates this when creating unique copies. / [RU] Пока не помечен уникальным; FindGui()/SetUniqued() обновляют флаг при создании уникальных копий.
	uniqued = false;
	// [EN] No window is capturing the next key for rebinding (BindWindow sets this via SetBindHandler). / [RU] Ни одно окно не захватывает следующую клавишу для переназначения (BindWindow ставит это через SetBindHandler).
	bindHandler = NULL;
	// [EN] Existing comment translation: "so the reg eval in gui parsing doesn't get bogus values" - GUI time starts at
	//      0 ms so expression/register evaluation during .gui parsing sees a deterministic time value.
	// [RU] Перевод существующего комментария: «чтобы вычисление регистров при разборе GUI не получило мусорных значений» —
	//      время GUI начинается с 0 мс, чтобы вычисление выражений/регистров при разборе .gui видело предсказуемое время.
	//so the reg eval in gui parsing doesn't get bogus values
	// [EN] GUI clock in milliseconds initialized to zero; updated by HandleEvent/Redraw/StateChanged/Activate/Trigger. / [RU] Часы GUI в миллисекундах изначально равны нулю; обновляются в HandleEvent/Redraw/StateChanged/Activate/Trigger.
	time = 0;
	// [EN] Initial reference count is 1 for the creator; shared FindGui() lookups call AddRef(), ClearRefs() resets to 0. / [RU] Начальный счётчик ссылок равен 1 для создателя; общие вызовы FindGui() вызывают AddRef(), ClearRefs() сбрасывает его в 0.
	refs = 1;
}

/*
====================
[EN] idUserInterfaceLocal::~idUserInterfaceLocal
     Destroys the GUI's root desktop window tree (`delete desktop`) and clears
     the pointer. Other members (state dictionary, strings) release themselves
     automatically. It does NOT unregister `this` from uiManagerLocal.guis or
     demoGuis: the manager removes list entries before/while deleting (Shutdown,
     DeAlloc, EndLevelLoad); directly deleting a still-listed GUI would leave a
     dangling pointer.
[RU] idUserInterfaceLocal::~idUserInterfaceLocal
     Уничтожает корневое дерево окон desktop (`delete desktop`) и обнуляет
     указатель. Остальные поля (словарь состояния, строки) освобождаются
     автоматически. Деструктор НЕ удаляет `this` из uiManagerLocal.guis или
     demoGuis: менеджер убирает записи списков перед/во время удаления (Shutdown,
     DeAlloc, EndLevelLoad); прямое удаление ещё числящегося в списке GUI оставило
     бы висячий указатель.
@return [EN] Nothing (destructor) / [RU] Ничего (деструктор)
[EN] In the game: frees a HUD/menu/PDA screen's windows, scripts and variables when
     it is unloaded/purged; prevents memory leaks. It does not directly alter
     gameplay or the 3D world.
[RU] В игре: освобождает окна, скрипты и переменные экрана HUD/меню/PDA при его
     выгрузке/очистке; предотвращает утечки памяти. Напрямую не меняет геймплей
     или 3D-мир.
====================
*/
idUserInterfaceLocal::~idUserInterfaceLocal() {
	// [EN] Destroy the whole root window tree owned by this interface (its idWindow destructor cleans children/scripts/vars). / [RU] Уничтожить всё корневое дерево окон, принадлежащее интерфейсу (деструктор idWindow очищает детей/скрипты/переменные).
	delete desktop;
	// [EN] Null the pointer so accidental later use reveals NULL instead of a freed object. / [RU] Обнулить указатель, чтобы случайное обращение позже дало NULL, а не освобождённый объект.
	desktop = NULL;
}

/*
====================
[EN] idUserInterfaceLocal::Name
     Returns the GUI's current `source` string (virtual path of its .gui file).
     Used by WritePrecacheCommands() to emit `touchGui <name>` and as the public
     name accessor (GetSourceFile() returns the same data).
[RU] idUserInterfaceLocal::Name
     Возвращает текущую строку `source` (виртуальный путь .gui-файла). Нужен
     WritePrecacheCommands() для команды `touchGui <имя>`, а также как публичный
     доступ к имени (GetSourceFile() возвращает те же данные).
@return [EN] Pointer to the source path string (owned by this object; empty before loading) / [RU] Указатель на строку пути источника (принадлежит объекту; пуста до загрузки)
[EN] In the game: identifies which interface file a menu/HUD screen came from
     for caching/precaching; does not affect gameplay or rendering by itself.
[RU] В игре: определяет, из какого файла интерфейса создан экран меню/HUD, для
     кэширования/предзагрузки; сам по себе не влияет на геймплей или отрисовку.
====================
*/
const char *idUserInterfaceLocal::Name() const {
	// [EN] Return the source path as a const char*; source is an idStr and converts implicitly. / [RU] Вернуть путь источника как const char*; source — это idStr с неявным преобразованием.
	return source;
}

/*
====================
[EN] idUserInterfaceLocal::Comment
     Returns the desktop window's comment string (parsed from the GUI's
     `comment` property via idWindow::GetComment) for tools/debugging; if there
     is no desktop yet, returns an empty string literal instead.
[RU] idUserInterfaceLocal::Comment
     Возвращает строку комментария корневого окна desktop (разбирается из
     свойства `comment` через idWindow::GetComment) для инструментов/отладки;
     если desktop ещё нет, возвращает пустую строковую константу.
@return [EN] Comment text or "" when no desktop exists / [RU] Текст комментария или "", если desktop отсутствует
[EN] In the game: editor/diagnostic metadata only; no effect on player, enemies,
     input, UI appearance or the 3D world.
[RU] В игре: только метаданные для редактора/диагностики; на игрока, врагов,
     ввод, вид UI или 3D-мир не влияет.
====================
*/
const char *idUserInterfaceLocal::Comment() const {
	// [EN] Only dereference the desktop pointer when it exists. / [RU] Обращаться к указателю desktop только если он существует.
	if ( desktop ) {
		// [EN] Delegate to the root window's stored comment string (owned by the window; valid while the window lives). / [RU] Делегировать корневому окну: оно хранит строку комментария (принадлежит окну; действительна, пока окно живо).
		return desktop->GetComment();
	}
	// [EN] No desktop loaded: fall back to an empty string. / [RU] Desktop не загружен: вернуть пустую строку.
	return "";
}

/*
====================
[EN] idUserInterfaceLocal::IsInteractive
     Returns the cached `interactive` flag. It is recomputed after loading in
     InitFromFile() as desktop->Interactive() and in StateChanged() (forced false
     when state variable "noninteractive" is true, otherwise desktop->Interactive()
     or false without a desktop). desktop->Interactive() is true when the window
     tree contains an ON_ACTION script (buttons/menus).
[RU] idUserInterfaceLocal::IsInteractive
     Возвращает кэшированный флаг `interactive`. Он пересчитывается после
     загрузки в InitFromFile() как desktop->Interactive() и в StateChanged()
     (принудительно false при истинной переменной состояния "noninteractive",
     иначе desktop->Interactive() либо false без desktop). desktop->Interactive()
     истинен, когда в дереве окон есть скрипт ON_ACTION (кнопки/меню).
@return [EN] True if this GUI is currently classified as interactive / [RU] true, если GUI сейчас классифицирован как интерактивный
[EN] In the game: FindGui() avoids sharing an interactive cached GUI and
     ListGuis() labels it "unique"; this flag classifies the screen but does not
     itself filter input events (HandleEvent processes events regardless).
[RU] В игре: FindGui() не переиспользует интерактивный кэшированный GUI, а
     ListGuis() помечает его "unique"; флаг классифицирует экран, но сам поток
     событий не фильтрует (HandleEvent обрабатывает события в любом случае).
====================
*/
bool idUserInterfaceLocal::IsInteractive() const {
	// [EN] Return the cached boolean flag. / [RU] Вернуть кэшированный булев флаг.
	return interactive;
}

/*
====================
[EN] idUserInterfaceLocal::InitFromFile
     Loads and parses a .gui file into this interface. Validates qpath (NULL/empty
     returns false and leaves the object's desktop untouched; the original FIXME
     notes a possible leak), sets loading=true, and either rebuilds a fresh
     desktop root (rebuild=true: deletes old desktop first) or reuses the existing
     desktop (rebuild=false). If none exists it allocates `new idWindow(this)`.
     Stores source=qpath, seeds state["text"]="Test Text!", creates an idParser
     with tolerant lexer flags, records the file timestamp with
     fileSystem->ReadFile(qpath,NULL,&timeStamp), and loads tokens with
     src.LoadFile(qpath). If loaded, scans tokens for "windowDef", assigning the
     shared device context, calling desktop->Parse(&src,rebuild), then setting
     WIN_DESKTOP and calling FixupParms() when parsing succeeds; after the scan
     sets state["name"]=qpath. If the file could not be loaded, it builds an
     error desktop: WIN_DESKTOP, name "Desktop", text "Invalid GUI: <qpath>",
     rect/drawRect (0,0,640,480), white foreColor, black backColor,
     SetupFromState(), and logs common->Warning("Couldn't load gui: '%s'").
     Finally refreshes interactive=desktop->Interactive(), appends `this` to
     uiManagerLocal.guis if not already present, clears loading, and returns true.
     The `cache` parameter is not referenced anywhere in the body.
[RU] idUserInterfaceLocal::InitFromFile
     Загружает и разбирает .gui-файл в этот интерфейс. Проверяет qpath
     (NULL/пустая строка возвращает false и не трогает desktop объекта; исходный
     FIXME отмечает возможную утечку), ставит loading=true и либо пересоздаёт
     корень desktop (rebuild=true: сначала удаляет старый desktop), либо
     переиспользует существующий (rebuild=false). Если desktop нет, выделяет
     `new idWindow(this)`. Сохраняет source=qpath, кладёт
     state["text"]="Test Text!", создаёт idParser с мягкими флагами лексера,
     записывает метку времени файла через fileSystem->ReadFile(qpath,NULL,&timeStamp)
     и загружает токены через src.LoadFile(qpath). Если файл загружен, ищет среди
     токенов "windowDef": назначает общий контекст устройства, вызывает
     desktop->Parse(&src,rebuild), а при успехе разбора ставит WIN_DESKTOP и
     FixupParms(); после сканирования задаёт state["name"]=qpath. Если файл не
     загрузился, строится ошибочный desktop: WIN_DESKTOP, имя "Desktop", текст
     "Invalid GUI: <qpath>", rect/drawRect (0,0,640,480), белый foreColor, чёрный
     backColor, SetupFromState() и предупреждение
     common->Warning("Couldn't load gui: '%s'"). В конце обновляет
     interactive=desktop->Interactive(), добавляет `this` в uiManagerLocal.guis
     при отсутствии там, сбрасывает loading и возвращает true. Параметр `cache`
     в теле нигде не используется.
@param qpath [EN] Virtual path of the .gui file to load (non-NULL, non-empty) / [RU] Виртуальный путь загружаемого .gui-файла (не NULL и не пустой)
@param rebuild [EN] True to delete and recreate the desktop tree; false to keep an existing tree and parse into it / [RU] true — удалить и пересоздать дерево desktop; false — сохранить существующее дерево и разбирать в него
@param cache [EN] Legacy cache-reuse flag; currently ignored by this implementation / [RU] Устаревший флаг кэширования; в данной реализации игнорируется
@return [EN] True for any non-empty qpath (even if the file is missing and an error desktop is built); false only for NULL/empty qpath / [RU] true для любого непустого qpath (даже если файл отсутствует и построен ошибочный desktop); false только для NULL/пустого qpath
[EN] In the game: this is how every HUD, PDA, menu and arcade mini-game screen is
     built from its .gui definition. Successful parsing defines all widgets and
     scripts the player sees/uses; a missing file shows the white-on-black
     "Invalid GUI" message instead of the intended interface. It does not change
     the 3D world, but returned script commands can later.
[RU] В игре: так из .gui-определения строится каждый экран HUD, PDA, меню и
     аркадной мини-игры. Успешный разбор задаёт все виджеты и скрипты, которые
     видит и использует игрок; отсутствующий файл показывает белое на чёрном
     сообщение "Invalid GUI" вместо нужного интерфейса. Сам метод не меняет
     3D-мир, но возвращённые команды скриптов могут позже.
====================
*/
bool idUserInterfaceLocal::InitFromFile( const char *qpath, bool rebuild, bool cache ) {

	// [EN] Validate that a non-NULL, non-empty path was supplied; otherwise refuse to load. / [RU] Проверить, что передан не NULL и не пустой путь; иначе отказаться от загрузки.
	if ( !( qpath && *qpath ) ) {
		// [EN] Existing comment translation: "FIXME: Memory leak!!" - the early return below skips cleanup/registration;
		//      the original authors flagged this path as a possible leak. Callers such as FindGui() delete a fresh object
		//      when false is returned, but a reused GUI with an existing desktop is simply left unchanged here.
		// [RU] Перевод существующего комментария: «FIXME: утечка памяти!!» — ранний возврат ниже пропускает очистку/
		//      регистрацию; авторы оригинала отметили этот путь как возможную утечку. Вызывающие вроде FindGui() удаляют
		//      новый объект при false, но уже существующий GUI с desktop здесь просто остаётся без изменений.
		// FIXME: Memory leak!!
		// [EN] Invalid path: report failure; no desktop was created/modified. / [RU] Неверный путь: сообщить об ошибке; desktop не создавался и не изменялся.
		return false;
	}

	// [EN] Legacy local `sz` initialized to sizeof(idWindow); never read before being overwritten or used (only diagnostics leftover). / [RU] Устаревшая локальная `sz` инициализируется sizeof(idWindow); не читается до перезаписи и вообще не используется (остаток диагностики).
	int sz = sizeof( idWindow );
	// [EN] Legacy local `sz` reassigned to sizeof(idSimpleWindow); still unused, so it has no runtime effect (may warn about unused variable). / [RU] Устаревшая локальная `sz` перезаписывается sizeof(idSimpleWindow); всё равно не используется, поэтому на выполнение не влияет (возможно предупреждение о неиспользуемой переменной).
	sz = sizeof( idSimpleWindow );
	// [EN] Enter loading state: blocks Redraw() from drawing while the desktop tree is being rebuilt/parsed. / [RU] Войти в состояние загрузки: блокирует отрисовку в Redraw(), пока дерево desktop пересоздаётся/разбирается.
	loading = true;

	// [EN] If a full rebuild was requested, discard any previous desktop tree first. / [RU] Если запрошена полная пересборка, сначала выбросить прежнее дерево desktop.
	if ( rebuild ) {
		// [EN] Delete the old root window and all its children/scripts/variables. / [RU] Удалить старое корневое окно со всеми дочерними окнами, скриптами и переменными.
		delete desktop;
		// [EN] Allocate a fresh root desktop window owned by this GUI interface. / [RU] Выделить новое корневое окно desktop, принадлежащее этому интерфейсу GUI.
		desktop = new idWindow( this );
	// [EN] No rebuild requested: only allocate a desktop if none exists yet (reuse an existing tree when present). / [RU] Пересборка не запрошена: выделить desktop только если его ещё нет (существующее дерево переиспользуется).
	} else if ( desktop == NULL ) {
		// [EN] First-time initialization with rebuild=false: create the root desktop window. / [RU] Первая инициализация при rebuild=false: создать корневое окно desktop.
		desktop = new idWindow( this );
	}

	// [EN] Record the virtual source path; used by Name(), GetSourceFile(), FindGui() matching, Reload() and error display. / [RU] Записать виртуальный путь источника; используется Name(), GetSourceFile(), сопоставлением FindGui(), Reload() и выводом ошибок.
	source = qpath;
	// [EN] Seed the state dictionary with placeholder text "Test Text!" so expressions/registers evaluated during parsing have a valid text value. / [RU] Положить в словарь состояния заготовку "Test Text!", чтобы выражения/регистры при разборе имели корректное значение текста.
	state.Set( "text", "Test Text!" );

	// [EN] Create a GUI parser configured with tolerant flags: NOFATALERRORS (report parse problems instead of aborting),
	//      NOSTRINGCONCAT and ALLOWBACKSLASHSTRINGCONCAT (control whether adjacent/backslash-continued strings are joined),
	//      ALLOWMULTICHARLITERALS (permit multi-character literals in scripts). It parses the .gui source text below.
	// [RU] Создать парсер GUI с мягкими флагами: NOFATALERRORS (сообщать об ошибках разбора вместо аварийного останова),
	//      NOSTRINGCONCAT и ALLOWBACKSLASHSTRINGCONCAT (управляют склейкой соседних/продолженных обратной косой строк),
	//      ALLOWMULTICHARLITERALS (разрешить многосимвольные литералы в скриптах). Им разбирается текст .gui ниже.
	idParser src( LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_ALLOWMULTICHARLITERALS | LEXFL_ALLOWBACKSLASHSTRINGCONCAT );

	// [EN] Existing comment translation: "Load the timestamp so reload guis will work correctly" - ReadFile with a NULL
	//      buffer only fetches file metadata/time without loading contents; the value is stored in member timeStamp
	//      (FILE_NOT_FOUND_TIMESTAMP if missing) and later compared by Reload() to detect changed .gui files.
	// [RU] Перевод существующего комментария: «Загрузить метку времени, чтобы корректно работала перезагрузка GUI» —
	//      ReadFile с буфером NULL получает только метаданные/время файла без загрузки содержимого; значение пишется в
	//      поле timeStamp (FILE_NOT_FOUND_TIMESTAMP при отсутствии) и позже сравнивается в Reload() для поиска изменений.
	//Load the timestamp so reload guis will work correctly
	// [EN] Query the file timestamp without reading bytes; result stored in timeStamp member (return value ignored). / [RU] Запросить метку времени файла без чтения байтов; результат пишется в поле timeStamp (возврат игнорируется).
	fileSystem->ReadFile(qpath, NULL, &timeStamp);

	// [EN] Load the .gui text into the parser; IsLoaded() becomes true only on success. / [RU] Загрузить текст .gui в парсер; IsLoaded() становится true только при успехе.
	src.LoadFile( qpath );

	// [EN] Branch: file loaded -> parse its window definitions; otherwise build the error-placeholder desktop. / [RU] Ветвление: файл загружен -> разбирать определения окон; иначе построить ошибочный desktop-заглушку.
	if ( src.IsLoaded() ) {
		// [EN] Token buffer reused by the parser for each scanned token. / [RU] Буфер токена, переиспользуемый парсером для каждого читаемого токена.
		idToken token;
		// [EN] Scan tokens until end of file; only top-level "windowDef" triggers parsing of a desktop definition. / [RU] Читать токены до конца файла; только "windowDef" верхнего уровня запускает разбор определения desktop.
		while( src.ReadToken( &token ) ) {
			// [EN] Case-insensitive check for the "windowDef" keyword introducing the desktop window block. / [RU] Проверка без учёта регистра ключевого слова "windowDef", открывающего блок окна desktop.
			if ( idStr::Icmp( token, "windowDef" ) == 0 ) {
				// [EN] Assign the manager's shared device context to desktop before parsing so drawing/font calls have a valid context. / [RU] Назначить корневому desktop общий контекст устройства менеджера до разбора, чтобы вызовы отрисовки/шрифтов имели валидный контекст.
				desktop->SetDC( &uiManagerLocal.dc );
				// [EN] Parse the following window definition from the parser into desktop (rebuild passed through); returns success. / [RU] Разобрать следующее определение окна из парсера в desktop (rebuild передаётся дальше); возвращает успех.
				if ( desktop->Parse( &src, rebuild ) ) {
					// [EN] Mark the root window as the desktop so Redraw/HandleEvent apply root behavior (time events, rect calc, return command). / [RU] Пометить корневое окно как desktop, чтобы Redraw/HandleEvent применяли корневое поведение (события времени, расчёт rect, возврат команды).
					desktop->SetFlag( WIN_DESKTOP );
					// [EN] Resolve deferred parameter references in scripts/ops, fix up child links and calculate rectangles (desktop CalcRects). / [RU] Разрешить отложенные ссылки на параметры в скриптах/операциях, исправить связи детей и рассчитать прямоугольники (CalcRects для desktop).
					desktop->FixupParms();
				}
				// [EN] Continue scanning tokens after the parsed windowDef (Parse consumed its block). / [RU] Продолжить чтение токенов после разобранного windowDef (Parse поглотил его блок).
				continue;
			}
		}

		// [EN] Store the source path in GUI state under "name" (debug/WIN_SHOWTIME/demo restore rely on state["name"]). / [RU] Сохранить путь источника в состоянии GUI под ключом "name" (отладка/WIN_SHOWTIME/восстановление демо используют state["name"]).
		state.Set( "name", qpath );
	// [EN] File could not be loaded: build a visible error screen instead of failing. / [RU] Файл не удалось загрузить: построить видимый экран ошибки вместо отказа.
	} else {
		// [EN] Give the fallback desktop the shared device context so its text can be rendered. / [RU] Назначить резервному desktop общий контекст устройства, чтобы можно было нарисовать текст.
		desktop->SetDC( &uiManagerLocal.dc );
		// [EN] Mark the fallback window as desktop root. / [RU] Пометить резервное окно как корень desktop.
		desktop->SetFlag( WIN_DESKTOP );
		// [EN] Default window name "Desktop" for the error placeholder. / [RU] Имя окна "Desktop" по умолчанию для ошибочной заглушки.
		desktop->name = "Desktop";
		// [EN] Display text shows "Invalid GUI: <qpath>" using formatted temporary string va(). / [RU] Отображаемый текст "Invalid GUI: <qpath>" через форматированную временную строку va().
		desktop->text = va( "Invalid GUI: %s", qpath );
		// [EN] Fill the virtual 640x480 area starting at origin (0,0,640,480) so the message covers a full-screen canvas. / [RU] Заполнить виртуальную область 640x480 от начала координат (0,0,640,480), чтобы сообщение занимало полноэкранный холст.
		desktop->rect = idRectangle( 0.0f, 0.0f, 640.0f, 480.0f );
		// [EN] Set the drawing rectangle equal to the layout rect before computing client geometry. / [RU] Приравнять прямоугольник отрисовки к layout-прямоугольнику до расчёта клиентской геометрии.
		desktop->drawRect = desktop->rect;
		// [EN] White text color (R,G,B,A = 1,1,1,1) for the error message. / [RU] Белый цвет текста (R,G,B,A = 1,1,1,1) для сообщения об ошибке.
		desktop->foreColor = idVec4( 1.0f, 1.0f, 1.0f, 1.0f );
		// [EN] Black opaque background color (0,0,0,1) behind the error text. / [RU] Чёрный непрозрачный цвет фона (0,0,0,1) под текстом ошибки.
		desktop->backColor = idVec4( 0.0f, 0.0f, 0.0f, 1.0f );
		// [EN] Apply colors/text/rect/flags from state to the window's derived setup (background, borders, client rect, cursor). / [RU] Применить цвета/текст/rect/флаги из состояния к окну (фон, рамки, клиентский прямоугольник, курсор).
		desktop->SetupFromState();
		// [EN] Log a warning about the missing/unreadable .gui file (path included) for developers. / [RU] Записать предупреждение об отсутствующем/нечитаемом .gui-файле (с путём) для разработчиков.
		common->Warning( "Couldn't load gui: '%s'", qpath );
	}

	// [EN] Update cached interactive flag from the loaded/fallback desktop tree (ON_ACTION script presence in it or children). / [RU] Обновить кэшированный флаг интерактивности по загруженному/резервному дереву desktop (наличие скрипта ON_ACTION в нём или детях).
	interactive = desktop->Interactive();

	// [EN] Register this GUI in the manager list only if not already present (reload/re-init must not create duplicate entries). / [RU] Зарегистрировать GUI в списке менеджера, только если его там ещё нет (перезагрузка/повторная инициализация не должны создавать дубликаты).
	if ( uiManagerLocal.guis.Find( this ) == NULL ) {
		// [EN] Append the pointer so manager ownership (FindGui/DeAlloc/Shutdown/level purge/precache) tracks it. / [RU] Добавить указатель, чтобы менеджер отслеживал объект (FindGui/DeAlloc/Shutdown/очистка уровней/предзагрузка).
		uiManagerLocal.guis.Append( this );
	}

	// [EN] Parsing/fallback setup finished: allow Redraw() to draw again. / [RU] Разбор/настройка заглушки завершены: снова разрешить отрисовку в Redraw().
	loading = false;

	// [EN] Non-empty path always reports success here, including fallback error GUI for a missing file. / [RU] Непустой путь здесь всегда завершается успехом, включая резервный экран ошибки при отсутствии файла.
	return true;
}

/*
====================
[EN] idUserInterfaceLocal::HandleEvent
     Routes one input event to this GUI and returns a command string. Updates
     the GUI clock (`time = _time`). Key capture for rebinding has priority: if
     bindHandler is set and a key-down event arrives (SE_KEY with evValue2 == 1),
     the event goes only to bindHandler->HandleEvent(), the handler is cleared
     (one key captured), and its result is returned. Mouse movement (SE_MOUSE)
     adds relative deltas evValue/evValue2 to cursorX/cursorY and clamps only
     negative values to 0; the upper bound is applied later in DrawCursor().
     Then the event is passed to desktop->HandleEvent() (if a desktop exists),
     whose returned command string is forwarded; with no desktop returns "".
     event is dereferenced immediately and updateVisuals may be NULL.
[RU] idUserInterfaceLocal::HandleEvent
     Направляет одно событие ввода этому GUI и возвращает строку команды.
     Обновляет часы GUI (`time = _time`). Захват клавиши для переназначения
     имеет приоритет: если задан bindHandler и пришло нажатие клавиши (SE_KEY
     с evValue2 == 1), событие уходит только в bindHandler->HandleEvent(),
     обработчик сбрасывается (захватывается одна клавиша), а результат
     возвращается. Движение мыши (SE_MOUSE) прибавляет относительные дельты
     evValue/evValue2 к cursorX/cursorY и ограничивает снизу только нулём;
     верхняя граница применяется позже в DrawCursor(). Затем событие
     передаётся в desktop->HandleEvent() (если desktop есть), а его команда
     возвращается; без desktop возвращается "". event сразу разыменовывается,
     updateVisuals может быть NULL.
@param event [EN] System input event (key/mouse/char) / [RU] Системное событие ввода (клавиша/мышь/символ)
@param _time [EN] Current GUI time in milliseconds / [RU] Текущее время GUI в миллисекундах
@param updateVisuals [EN] Optional output flag set when drawing state may change / [RU] Необязательный выходной флаг: состояние отрисовки могло измениться
@return [EN] Command string produced by the focused window/bind capture, or "" / [RU] Строка команды от активного окна/захвата привязки или ""
[EN] In the game: this is what moves the cursor in menus/PDA, clicks buttons,
     drags sliders/lists, types in fields and captures the next key in controls
     settings. Returned commands can play sounds or invoke console/game actions.
[RU] В игре: именно это двигает курсор в меню/PDA, нажимает кнопки, тянет
     ползунки/списки, вводит текст в поля и захватывает следующую клавишу в
     настройках управления. Возвращённые команды могут проигрывать звуки или
     вызывать консольные/игровые действия.
====================
*/
const char *idUserInterfaceLocal::HandleEvent( const sysEvent_t *event, int _time, bool *updateVisuals ) {

	// [EN] Update the GUI's millisecond clock for time-based scripts/registers used by this event. / [RU] Обновить миллисекундные часы GUI для зависящих от времени скриптов/регистров этого события.
	time = _time;

	// [EN] Rebinding capture: if a bind window is waiting and a key is pressed (evValue2 == 1, key-down), intercept the event. / [RU] Захват переназначения: если окно привязки ждёт и нажата клавиша (evValue2 == 1, нажатие), перехватить событие.
	if ( bindHandler && event->evType == SE_KEY && event->evValue2 == 1 ) {
		// [EN] Let the bind window produce the `bind <key> "<action>"` / `clearbind` command (or "") for this single key. / [RU] Дать окну привязки сформировать команду `bind <клавиша> "<действие>"` / `clearbind` (или "") для этой одной клавиши.
		const char *ret = bindHandler->HandleEvent( event, updateVisuals );
		// [EN] Capture only one key: clear the handler so subsequent input returns to the normal desktop path. / [RU] Захватывается только одна клавиша: сбросить обработчик, чтобы следующий ввод пошёл обычным путём через desktop.
		bindHandler = NULL;
		// [EN] Return the bind command straight to the caller without passing this event to desktop. / [RU] Вернуть команду привязки вызывающему, не передавая это событие в desktop.
		return ret;
	}

	// [EN] Mouse-motion event: apply relative movement to the GUI cursor. / [RU] Событие движения мыши: применить относительное смещение к курсору GUI.
	if ( event->evType == SE_MOUSE ) {
		// [EN] Move cursor horizontally by evValue (dx) in virtual 640x480 units. / [RU] Сдвинуть курсор по горизонтали на evValue (dx) в виртуальных единицах 640x480.
		cursorX += event->evValue;
		// [EN] Move cursor vertically by evValue2 (dy) in virtual units. / [RU] Сдвинуть курсор по вертикали на evValue2 (dy) в виртуальных единицах.
		cursorY += event->evValue2;

		// [EN] Clamp left edge: negative X is forced back to the left border (0). / [RU] Ограничить левый край: отрицательный X возвращается на левую границу (0).
		if (cursorX < 0) {
			// [EN] Cursor X cannot go left of the virtual screen. / [RU] Курсор X не может уйти левее виртуального экрана.
			cursorX = 0;
		}
		// [EN] Clamp top edge: negative Y is forced back to the top border (0). / [RU] Ограничить верхний край: отрицательный Y возвращается на верхнюю границу (0).
		if (cursorY < 0) {
			// [EN] Cursor Y cannot go above the virtual screen. / [RU] Курсор Y не может уйти выше виртуального экрана.
			cursorY = 0;
		}
	}

	// [EN] A desktop window tree exists: let it route the event to focused/hovered/captured child windows. / [RU] Дерево desktop существует: передать событие его дочерним окнам (фокус/наведение/захват).
	if ( desktop ) {
		// [EN] Forward the event and return the resulting command string (desktop clears/combines its window commands). / [RU] Передать событие и вернуть итоговую строку команды (desktop очищает/объединяет команды окон).
		return desktop->HandleEvent( event, updateVisuals );
	}

	// [EN] No desktop loaded: event cannot be handled, return an empty command string. / [RU] Desktop не загружен: обработать событие нечем, вернуть пустую строку команды.
	return "";
}

/*
====================
[EN] idUserInterfaceLocal::HandleNamedEvent
     Fires a named GUI event by calling desktop->RunNamedEvent(eventName):
     idWindow walks the desktop tree, finds a namedEvents entry matching the
     name case-insensitively, updates window vars, evaluates registers and runs
     that event's script, then recurses into all children so matching events in
     descendants fire too. There is no NULL check on desktop: calling this on an
     uninitialized GUI would crash. It returns nothing.
[RU] idUserInterfaceLocal::HandleNamedEvent
     Запускает именованное событие GUI через desktop->RunNamedEvent(eventName):
     idWindow обходит дерево desktop, без учёта регистра находит запись
     namedEvents с таким именем, обновляет winvars, вычисляет регистры и
     выполняет скрипт события, затем рекурсивно обходит детей, чтобы события с
     тем же именем сработали и в потомках. Проверки desktop на NULL нет: вызов
     у незагруженного GUI приведёт к падению. Ничего не возвращает.
@param eventName [EN] Name of the named event to run / [RU] Имя запускаемого именованного события
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: used by menus/HUD scripts to trigger animations, refresh
     panels or run commands when the game enters a state (e.g. show a hint or
     start a mini-game event). Effects come from those scripts, not from this
     thin forwarding method.
[RU] В игре: используется скриптами меню/HUD для запуска анимаций, обновления
     панелей или команд при входе игры в состояние (например, показать
     подсказку или событие мини-игры). Эффекты дают сами скрипты, а не этот
     тонкий перенаправляющий метод.
====================
*/
void idUserInterfaceLocal::HandleNamedEvent ( const char* eventName ) {
	// [EN] Delegate to the desktop tree; runs the first matching named event per window and recurses into children. / [RU] Делегировать дереву desktop; выполняет первое подходящее именованное событие в каждом окне и рекурсивно обходит детей.
	desktop->RunNamedEvent( eventName );
}

/*
====================
[EN] idUserInterfaceLocal::Redraw
     Draws the GUI's desktop window tree if it is allowed: returns immediately
     when r_skipGuiShaders.GetInteger() > 5 (the cvar is normally registered
     with range 0..3, so this emergency guard is normally unreachable; routine
     skip modes 1..3 are handled inside idWindow rendering). If not loading and
     a desktop exists, stores _time in `time`, pushes the virtual screen
     rectangle (0,0,640,480) onto the shared device context's clip stack, lets
     desktop->Redraw(0,0) draw the whole tree, then pops the clip rectangle.
     It returns nothing and only draws when the caller invokes it (the GUI is
     not automatically redrawn while loading/parsing).
[RU] idUserInterfaceLocal::Redraw
     Рисует дерево desktop, если это разрешено: сразу выходит при
     r_skipGuiShaders.GetInteger() > 5 (cvar обычно зарегистрирована с
     диапазоном 0..3, поэтому этот аварийный предохранитель в норме
     недостижим; штатные режимы пропуска 1..3 обрабатываются внутри отрисовки
     idWindow). Если загрузка не идёт и desktop существует, сохраняет _time в
     `time`, кладёт прямоугольник виртуального экрана (0,0,640,480) в стек
     обрезки общего контекста устройства, позволяет desktop->Redraw(0,0)
     нарисовать всё дерево и снимает прямоугольник обрезки. Ничего не
     возвращает и рисует только по вызову (во время загрузки/разбора GUI
     автоматически не перерисовывается).
@param _time [EN] Current GUI time in milliseconds / [RU] Текущее время GUI в миллисекундах
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: draws all visible menus, HUD overlays, PDA and cinematics.
     Skipping it or wrong clipping affects what the player sees, not the 3D
     world or gameplay rules.
[RU] В игре: рисует все видимые меню, HUD-оверлеи, PDA и катсцены. Пропуск
     или неверная обрезка влияют на то, что видит игрок, а не на 3D-мир или
     правила геймплея.
====================
*/
void idUserInterfaceLocal::Redraw( int _time ) {
	// [EN] Unreachable-with-default-range guard: skip GUI drawing entirely for absurdly high r_skipGuiShaders values (> 5). / [RU] Предохранитель, недостижимый при штатном диапазоне: полностью пропустить отрисовку GUI при огромных значениях r_skipGuiShaders (> 5).
	if ( r_skipGuiShaders.GetInteger() > 5 ) {
		// [EN] Early out: nothing is drawn and time is not updated. / [RU] Досрочный выход: ничего не рисуется, время не обновляется.
		return;
	}
	// [EN] Draw only when not parsing/loading a GUI and a desktop tree exists. / [RU] Рисовать только когда GUI не загружается/разбирается и дерево desktop существует.
	if ( !loading && desktop ) {
		// [EN] Store the frame time so time-driven scripts/registers evaluate against this frame. / [RU] Сохранить время кадра, чтобы зависящие от времени скрипты/регистры считались по этому кадру.
		time = _time;
		// [EN] Clip the whole GUI tree to the virtual screen rectangle (0,0,640,480) on the shared context. / [RU] Обрезать всё дерево GUI по прямоугольнику виртуального экрана (0,0,640,480) в общем контексте.
		uiManagerLocal.dc.PushClipRect( uiManagerLocal.screenRect );
		// [EN] Draw the root desktop at origin (0,0); idWindow recurses into children, backgrounds, texts and cinematics. / [RU] Нарисовать корневой desktop в начале координат (0,0); idWindow рекурсивно рисует детей, фоны, тексты и катсцены.
		desktop->Redraw( 0, 0 );
		// [EN] Remove the screen clip rectangle pushed above, restoring the previous clip stack. / [RU] Снять прямоугольник обрезки экрана, добавленный выше, восстановив прежний стек обрезки.
		uiManagerLocal.dc.PopClipRect();
	}
}

/*
====================
[EN] idUserInterfaceLocal::DrawCursor
     Draws this GUI's cursor by asking the shared device context to render the
     cursor material at (cursorX, cursorY). Uses virtual sprite size 32.0 for
     menu GUIs (or if no desktop exists) and 64.0 for other GUIs (HUD/in-game
     screens). idDeviceContext::DrawCursor clamps x to 0..vidWidth (640) and y
     to 0..vidHeight (480), scales coordinates and size by current screen
     scales, and draws cursorImages[current cursor type] white. It does not
     change cursor coordinates or gameplay state.
[RU] idUserInterfaceLocal::DrawCursor
     Рисует курсор этого GUI, поручая общему контексту устройства вывести
     материал курсора в точке (cursorX, cursorY). Виртуальный размер спрайта
     32.0 для менюшных GUI (или если desktop отсутствует) и 64.0 для остальных
     GUI (HUD/игровые экраны). idDeviceContext::DrawCursor ограничивает x
     диапазоном 0..vidWidth (640), y — 0..vidHeight (480), масштабирует
     координаты и размер текущими масштабами экрана и рисует
     cursorImages[текущий тип курсора] белым. Координаты курсора и игровое
     состояние не меняет.
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: makes the mouse pointer visible in menus, PDA and HUD
     screens, with a smaller cursor in menus and a larger one in game screens.
     It only affects cursor appearance; clicks are handled in HandleEvent().
[RU] В игре: показывает указатель мыши в меню, PDA и экранах HUD, меньший в
     меню и больший в игровых экранах. Влияет только на вид курсора; клики
     обрабатываются в HandleEvent().
====================
*/
void idUserInterfaceLocal::DrawCursor() {
	// [EN] No desktop or a main-menu GUI: use the smaller 32-unit cursor sprite. / [RU] Desktop отсутствует или это GUI главного меню: использовать меньший спрайт курсора 32 единицы.
	if ( !desktop || desktop->GetFlags() & WIN_MENUGUI ) {
		// [EN] Draw with size 32.0; the device context clamps coordinates and applies screen scaling. / [RU] Нарисовать с размером 32.0; контекст устройства ограничивает координаты и применяет масштаб экрана.
		uiManagerLocal.dc.DrawCursor(&cursorX, &cursorY, 32.0f );
	} else {
		// [EN] Other GUI (HUD/in-game): draw the larger 64-unit cursor sprite. / [RU] Другой GUI (HUD/в игре): нарисовать больший спрайт курсора 64 единицы.
		uiManagerLocal.dc.DrawCursor(&cursorX, &cursorY, 64.0f );
	}
}

/*
====================
[EN] idUserInterfaceLocal::State
     Returns a const reference to the GUI's live state dictionary (key/value
     text variables used by GUI scripts, expressions, bindings and save/demo
     serialization). The reference aliases internal storage and stays valid
     only while this object is alive and not reassigned; callers must not
     modify it through this const accessor.
[RU] idUserInterfaceLocal::State
     Возвращает const-ссылку на живой словарь состояния GUI (текстовые
     переменные ключ/значение для скриптов GUI, выражений, привязок и
     сохранения/демо). Ссылка ссылается на внутреннее хранилище и действительна,
     пока объект жив и не переприсвоен; изменять словарь через этот const-метод
     нельзя.
@return [EN] Const reference to the internal idDict state / [RU] Const-ссылка на внутренний idDict состояния
[EN] In the game: game code reads HUD/PDA/menu variables from it (scores,
     selected items, text fields, etc.). It exposes data only and does not
     change gameplay or rendering by itself.
[RU] В игре: игровой код читает из него переменные HUD/PDA/меню (счёт, выбранные
     пункты, текстовые поля и т.п.). Метод только предоставляет данные и сам
     не меняет геймплей или отрисовку.
====================
*/
const idDict &idUserInterfaceLocal::State() const {
	// [EN] Return the state dictionary by const reference (no copy; never NULL). / [RU] Вернуть словарь состояния по const-ссылке (без копирования; не NULL).
	return state;
}

/*
====================
[EN] idUserInterfaceLocal::DeleteStateVar
     Removes the key named varName from the GUI state dictionary via
     state.Delete(). If the key is absent this does nothing. Scripts and
     expressions reading the variable will afterwards see a missing key and
     fall back to defaults/"".
[RU] idUserInterfaceLocal::DeleteStateVar
     Удаляет ключ varName из словаря состояния GUI через state.Delete(). Если
     ключа нет, ничего не происходит. Скрипты и выражения, читающие эту
     переменную, после удаления увидят отсутствие ключа и будут использовать
     значения по умолчанию/"".
@param varName [EN] State variable name to remove / [RU] Имя удаляемой переменной состояния
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: clears stale HUD/menu data (e.g. an old message or selection)
     so UI scripts show defaults/empty instead. Changes only UI-visible data.
[RU] В игре: очищает устаревшие данные HUD/меню (например, старое сообщение или
     выбор), чтобы скрипты UI показали значения по умолчанию/пустоту. Меняет
     только видимые в UI данные.
====================
*/
void idUserInterfaceLocal::DeleteStateVar( const char *varName ) {
	// [EN] Delete the key from the state dictionary (no-op if not present). / [RU] Удалить ключ из словаря состояния (no-op, если его нет).
	state.Delete( varName );
}

/*
====================
[EN] idUserInterfaceLocal::SetStateString
     Stores a string value under varName in the GUI state dictionary, adding
     the key or overwriting its previous value via state.Set(). This is the
     common way game code feeds text to HUD/menu widgets.
[RU] idUserInterfaceLocal::SetStateString
     Записывает строковое значение под ключом varName в словарь состояния GUI,
     добавляя ключ или перезаписывая прежнее значение через state.Set(). Так
     игровой код обычно передаёт текст виджетам HUD/меню.
@param varName [EN] State variable name / [RU] Имя переменной состояния
@param value [EN] Text value to store (copied as string) / [RU] Строковое значение для записи (копируется)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: updates displayed names, objectives, PDA text, console text
     in menus; affects UI presentation and script conditions, not the 3D world.
[RU] В игре: обновляет отображаемые имена, цели, текст PDA, текст в меню;
     влияет на вид UI и условия скриптов, а не на 3D-мир.
====================
*/
void idUserInterfaceLocal::SetStateString( const char *varName, const char *value ) {
	// [EN] Set/overwrite the string key in the state dictionary. / [RU] Записать/перезаписать строковый ключ в словаре состояния.
	state.Set( varName, value );
}

/*
====================
[EN] idUserInterfaceLocal::SetStateBool
     Stores a boolean as text ("1"/"0") under varName via state.SetBool().
     GUI scripts/expressions and typed getters (GetBool/GetInt/GetFloat) read
     it back by parsing the stored text.
[RU] idUserInterfaceLocal::SetStateBool
     Записывает булево значение текстом ("1"/"0") под ключом varName через
     state.SetBool(). Скрипты/выражения GUI и типизированные геттеры
     (GetBool/GetInt/GetFloat) читают его обратно разбором текста.
@param varName [EN] State variable name / [RU] Имя переменной состояния
@param value [EN] Boolean value to store / [RU] Булево значение для записи
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: toggles HUD/menu flags (visibility, checked options, modes);
     affects what UI scripts draw/react to, not gameplay directly.
[RU] В игре: переключает флаги HUD/меню (видимость, отмеченные опции, режимы);
     влияет на то, что рисуют/обрабатывают скрипты UI, а не на геймплей напрямую.
====================
*/
void idUserInterfaceLocal::SetStateBool( const char *varName, const bool value ) {
	// [EN] Store the boolean in the state dictionary as text. / [RU] Записать булево в словарь состояния как текст.
	state.SetBool( varName, value );
}

/*
====================
[EN] idUserInterfaceLocal::SetStateInt
     Stores an integer (converted to decimal text) under varName via
     state.SetInt(). Read back by GetInt()/GetFloat()/GetBool() and GUI
     expressions. Used for counters, indices, selected item numbers, etc.
[RU] idUserInterfaceLocal::SetStateInt
     Записывает целое число (в виде десятичного текста) под ключом varName
     через state.SetInt(). Читается обратно GetInt()/GetFloat()/GetBool() и
     выражениями GUI. Используется для счётчиков, индексов, номеров выбранных
     элементов и т.п.
@param varName [EN] State variable name / [RU] Имя переменной состояния
@param value [EN] Integer value to store / [RU] Целое значение для записи
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: updates counters/selection indexes shown in HUD/menus (ammo
     display, list position, difficulty option); UI-visible state only.
[RU] В игре: обновляет счётчики/индексы выбора, показываемые в HUD/меню
     (патроны, позиция в списке, уровень сложности); только состояние, видимое в UI.
====================
*/
void idUserInterfaceLocal::SetStateInt( const char *varName, const int value ) {
	// [EN] Store the integer as decimal text in the state dictionary. / [RU] Записать целое как десятичный текст в словарь состояния.
	state.SetInt( varName, value );
}

/*
====================
[EN] idUserInterfaceLocal::SetStateFloat
     Stores a floating-point value as text under varName via state.SetFloat().
     Used for fractional GUI values such as slider positions, scales, volumes
     and timers; typed getters parse the text back.
[RU] idUserInterfaceLocal::SetStateFloat
     Записывает число с плавающей точкой текстом под ключом varName через
     state.SetFloat(). Используется для дробных значений GUI: позиций ползунков,
     масштабов, громкости, таймеров; типизированные геттеры разбирают текст обратно.
@param varName [EN] State variable name / [RU] Имя переменной состояния
@param value [EN] Floating-point value to store / [RU] Значение с плавающей точкой для записи
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: moves sliders/scroll offsets and drives smooth HUD/menu
     effects; affects UI rendering/script values, not the 3D world directly.
[RU] В игре: двигает ползунки/смещения прокрутки и управляет плавными эффектами
     HUD/меню; влияет на отрисовку/значения скриптов UI, а не на 3D-мир напрямую.
====================
*/
void idUserInterfaceLocal::SetStateFloat( const char *varName, const float value ) {
	// [EN] Store the float value as text in the state dictionary. / [RU] Записать значение float текстом в словарь состояния.
	state.SetFloat( varName, value );
}

/*
====================
[EN] idUserInterfaceLocal::GetStateString
     Reads the string stored under varName from the GUI state dictionary;
     returns defaultString when the key is absent (passing NULL is forwarded to
     idDict::GetString). The returned pointer belongs to the dictionary and may
     be invalidated by later state modifications.
[RU] idUserInterfaceLocal::GetStateString
     Читает строку под ключом varName из словаря состояния GUI; возвращает
     defaultString, если ключа нет (NULL передаётся дальше в idDict::GetString).
     Возвращённый указатель принадлежит словарю и может стать недействительным
     после изменения состояния.
@param varName [EN] State variable name / [RU] Имя переменной состояния
@param defaultString [EN] Value returned when the key is missing / [RU] Значение, возвращаемое при отсутствии ключа
@return [EN] Pointer to stored/default text / [RU] Указатель на сохранённый/резервный текст
[EN] In the game: reads HUD/PDA/menu text variables (messages, names, modes)
     for scripts/game code; no direct effect on gameplay or rendering.
[RU] В игре: читает текстовые переменные HUD/PDA/меню (сообщения, имена,
     режимы) для скриптов/игрового кода; прямого влияния на геймплей/отрисовку нет.
====================
*/
const char* idUserInterfaceLocal::GetStateString( const char *varName, const char* defaultString ) const {
	// [EN] Delegate to the dictionary; returns the stored/default string pointer. / [RU] Делегировать словарю; вернуть указатель на сохранённую/резервную строку.
	return state.GetString(varName, defaultString);
}

/*
====================
[EN] idUserInterfaceLocal::GetStateBool
     Reads varName from the state dictionary as a boolean via idDict::GetBool(),
     which converts the stored text with atoi and tests != 0; a default string
     is used when the key is missing.
[RU] idUserInterfaceLocal::GetStateBool
     Читает varName из словаря состояния как булево через idDict::GetBool():
     сохранённый текст преобразуется atoi и сравнивается с != 0; при отсутствии
     ключа используется строка по умолчанию.
@param varName [EN] State variable name / [RU] Имя переменной состояния
@param defaultString [EN] Default text when key missing / [RU] Текст по умолчанию при отсутствии ключа
@return [EN] True if parsed integer is non-zero / [RU] true, если разобранное целое не равно нулю
[EN] In the game: tests HUD/menu toggle states in game code; only reads UI
     state, does not alter gameplay or the world.
[RU] В игре: проверяет переключатели HUD/меню в игровом коде; только читает
     состояние UI и не меняет геймплей или мир.
====================
*/
bool idUserInterfaceLocal::GetStateBool( const char *varName, const char* defaultString ) const {
	// [EN] Read the key as bool (non-zero atoi of stored text), or parse defaultString if missing. / [RU] Прочитать ключ как bool (atoi сохранённого текста != 0) или разобрать defaultString при отсутствии.
	return state.GetBool(varName, defaultString);
}

/*
====================
[EN] idUserInterfaceLocal::GetStateInt
     Reads varName from the state dictionary as an integer via
     idDict::GetInt() (atoi of the stored text), falling back to parsing
     defaultString when the key is absent.
[RU] idUserInterfaceLocal::GetStateInt
     Читает varName из словаря состояния как целое через idDict::GetInt()
     (atoi сохранённого текста), при отсутствии ключа разбирает defaultString.
@param varName [EN] State variable name / [RU] Имя переменной состояния
@param defaultString [EN] Default text when key missing / [RU] Текст по умолчанию при отсутствии ключа
@return [EN] Parsed integer value / [RU] Разобранное целое значение
[EN] In the game: reads counters/selection indexes from HUD/menu state in game
     logic or UI scripts; read-only, no direct world effect.
[RU] В игре: читает счётчики/индексы выбора из состояния HUD/меню в игровой
     логике или скриптах UI; только чтение, прямого влияния на мир нет.
====================
*/
int idUserInterfaceLocal::GetStateInt( const char *varName, const char* defaultString ) const {
	// [EN] Read the key as int (atoi), or parse defaultString when missing. / [RU] Прочитать ключ как int (atoi) или разобрать defaultString при отсутствии.
	return state.GetInt(varName, defaultString);
}

/*
====================
[EN] idUserInterfaceLocal::GetStateFloat
     Reads varName from the state dictionary as a float via
     idDict::GetFloat() (atof of stored text), using defaultString when the key
     is missing.
[RU] idUserInterfaceLocal::GetStateFloat
     Читает varName из словаря состояния как float через idDict::GetFloat()
     (atof сохранённого текста), используя defaultString при отсутствии ключа.
@param varName [EN] State variable name / [RU] Имя переменной состояния
@param defaultString [EN] Default text when key missing / [RU] Текст по умолчанию при отсутствии ключа
@return [EN] Parsed floating-point value / [RU] Разобранное значение с плавающей точкой
[EN] In the game: reads slider positions/volumes/offsets from UI state; only
     affects UI-related logic that consumes the value, not the 3D world by itself.
[RU] В игре: читает позиции ползунков/громкость/смещения из состояния UI; влияет
     лишь на логику UI, использующую значение, а не на 3D-мир сам по себе.
====================
*/
float idUserInterfaceLocal::GetStateFloat( const char *varName, const char* defaultString ) const {
	// [EN] Read the key as float (atof), or parse defaultString when missing. / [RU] Прочитать ключ как float (atof) или разобрать defaultString при отсутствии.
	return state.GetFloat(varName, defaultString);
}

/*
====================
[EN] idUserInterfaceLocal::StateChanged
     Notifies the GUI that its state/values changed and refreshes derived data.
     Stores _time, then if desktop exists calls desktop->StateChanged(redraw):
     that updates window variables, evaluates expression registers when present,
     recursively refreshes draw windows, and (when redraw is true) redraws the
     desktop and updates cinematic backgrounds. Afterwards recomputes the
     cached `interactive` flag: forced false if state bool "noninteractive" is
     true, otherwise desktop->Interactive() when a desktop exists, else false.
[RU] idUserInterfaceLocal::StateChanged
     Уведомляет GUI об изменении состояния/значений и обновляет производные
     данные. Сохраняет _time, затем при наличии desktop вызывает
     desktop->StateChanged(redraw): тот обновляет переменные окон, вычисляет
     регистры выражений при их наличии, рекурсивно обновляет рисуемые окна и
     (при redraw == true) перерисовывает desktop и обновляет кинематический
     фон. После этого пересчитывается кэшированный флаг `interactive`: false,
     если булево состояние "noninteractive" истинно, иначе
     desktop->Interactive() при наличии desktop, иначе false.
@param _time [EN] Current GUI time in milliseconds / [RU] Текущее время GUI в миллисекундах
@param redraw [EN] True to force desktop redraw and cinematic update / [RU] true — принудительно перерисовать desktop и обновить катсцену
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: called after game code changes HUD/menu variables so widgets
     pick up new text/values and interactive classification stays right (this
     flag controls later FindGui sharing and ListGuis reporting). With redraw
     true it repaints the UI immediately; direct world effect is none.
[RU] В игре: вызывается после изменения переменных HUD/меню игровым кодом,
     чтобы виджеты подхватили новый текст/значения, а классификация
     интерактивности оставалась верной (флаг влияет на совместное использование в
     FindGui и отчёт ListGuis). При redraw == true сразу перерисовывает UI;
     прямого влияния на мир нет.
====================
*/
void idUserInterfaceLocal::StateChanged( int _time, bool redraw ) {
	// [EN] Store the supplied GUI time. / [RU] Сохранить переданное время GUI.
	time = _time;
	// [EN] Refresh the window tree only if a desktop exists. / [RU] Обновлять дерево окон только если desktop существует.
	if (desktop) {
		// [EN] Update winvars/registers recursively; optionally repaint desktop and advance cinematic background. / [RU] Рекурсивно обновить winvars/регистры; при необходимости перерисовать desktop и продвинуть кинематический фон.
		desktop->StateChanged( redraw );
	}
	// [EN] State flag "noninteractive" explicitly opts this GUI out of interactive classification. / [RU] Флаг состояния "noninteractive" явно выводит GUI из категории интерактивных.
	if ( state.GetBool( "noninteractive" ) ) {
		// [EN] Force cached interactive status false. / [RU] Принудительно сбросить кэшированный статус интерактивности в false.
		interactive = false;
	}
	else {
		// [EN] Otherwise derive interactivity from the desktop tree if it exists. / [RU] Иначе определить интерактивность по дереву desktop, если оно есть.
		if (desktop) {
			// [EN] Interactive when desktop contains ON_ACTION scripts anywhere in its tree. / [RU] Интерактивен, если в дереве desktop есть скрипты ON_ACTION.
			interactive = desktop->Interactive();
		// [EN] No desktop -> not interactive. / [RU] Desktop отсутствует -> не интерактивен.
		} else {
			// [EN] Fallback cached status false for an unprepared GUI. / [RU] Резервный кэшированный статус false для неподготовленного GUI.
			interactive = false;
		}
	}
}

/*
====================
[EN] idUserInterfaceLocal::Activate
     Sets the GUI active/inactive at time _time (active = activate) and runs the
     activation callback on the desktop tree. When desktop exists it clears
     activateStr, calls desktop->Activate(activate, activateStr) and returns
     activateStr; without desktop returns "". idWindow::Activate updates window
     variables, runs ON_ACTIVATE (activate true) or ON_DEACTIVATE (false)
     scripts on the desktop and recursively children, and derived widgets
     refresh their cached values (sliders, choices, lists, bindings). Note: the
     base idWindow::Activate only appends a " ; " separator to an already
     non-empty `act` string and does not itself append command text, so this
     method normally returns an empty string; activation scripts still execute
     and may queue window commands separately.
[RU] idUserInterfaceLocal::Activate
     Помечает GUI активным/неактивным на время _time (active = activate) и
     запускает активационный обратный вызов по дереву desktop. При наличии
     desktop очищает activateStr, вызывает desktop->Activate(activate,
     activateStr) и возвращает activateStr; без desktop возвращает "".
     idWindow::Activate обновляет переменные окон, выполняет скрипты
     ON_ACTIVATE (activate true) или ON_DEACTIVATE (false) на desktop и
     рекурсивно на детях, а производные виджеты обновляют кэш значений
     (ползунки, выбор, списки, привязки). Примечание: базовый
     idWindow::Activate лишь дописывает разделитель " ; " к уже непустой строке
     `act` и сам текст команд не добавляет, поэтому метод обычно возвращает
     пустую строку; скрипты активации всё равно выполняются и могут отдельно
     ставить команды окна в очередь.
@param activate [EN] True to activate/open the GUI, false to deactivate/close it / [RU] true — активировать/открыть GUI, false — деактивировать/закрыть
@param _time [EN] Current GUI time in milliseconds / [RU] Текущее время GUI в миллисекундах
@return [EN] activateStr content (usually empty in base implementation) / [RU] Содержимое activateStr (в базовой реализации обычно пустое)
[EN] In the game: called when a menu/PDA/HUD screen is opened or closed; sets
     Active() and runs activation scripts that can change widgets, play sounds
     or queue commands. Closing a menu stops its active logic; 3D world changes
     only happen if returned/queued commands are later executed.
[RU] В игре: вызывается при открытии/закрытии экрана меню/PDA/HUD; задаёт
     Active() и выполняет скрипты активации, которые могут менять виджеты,
     проигрывать звуки или ставить команды в очередь. Закрытие меню
     останавливает его активную логику; 3D-мир меняется только если
     возвращённые/поставленные команды позже выполнятся.
====================
*/
const char *idUserInterfaceLocal::Activate(bool activate, int _time) {
	// [EN] Update GUI time to the activation timestamp. / [RU] Обновить время GUI меткой времени активации.
	time = _time;
	// [EN] Set the active flag; Active() returns it from now on. / [RU] Установить флаг активности; Active() с этого момента возвращает его.
	active = activate;
	// [EN] Propagate activation only if a desktop tree is loaded. / [RU] Распространять активацию только если дерево desktop загружено.
	if ( desktop ) {
		// [EN] Reset the command accumulation string before desktop activation callbacks. / [RU] Очистить строку накопления команд перед вызовами активации desktop.
		activateStr = "";
		// [EN] Run ON_ACTIVATE/ON_DEACTIVATE scripts and refresh widget state recursively; output text goes to activateStr. / [RU] Выполнить скрипты ON_ACTIVATE/ON_DEACTIVATE и рекурсивно обновить виджеты; выходной текст пишется в activateStr.
		desktop->Activate( activate, activateStr );
		// [EN] Return whatever activation produced (normally empty; see doc note). / [RU] Вернуть результат активации (обычно пустой; см. примечание в doc-блоке).
		return activateStr;
	}
	// [EN] No desktop: cannot run activation callbacks, return empty command. / [RU] Desktop отсутствует: активационные вызовы не выполнить, вернуть пустую команду.
	return "";
}

/*
====================
[EN] idUserInterfaceLocal::Trigger
     Fires the GUI trigger event: stores _time and, if a desktop exists, calls
     desktop->Trigger(), which runs ON_TRIGGER scripts on the desktop and
     recursively on all children and then calls StateChanged(true) to refresh
     state and redraw. If no desktop exists nothing happens. Returns nothing.
[RU] idUserInterfaceLocal::Trigger
     Запускает триггерное событие GUI: сохраняет _time и, если desktop
     существует, вызывает desktop->Trigger(), который выполняет скрипты
     ON_TRIGGER на desktop и рекурсивно на всех детях, затем вызывает
     StateChanged(true) для обновления состояния и перерисовки. Без desktop
     ничего не происходит. Ничего не возвращает.
@param _time [EN] Current GUI time in milliseconds / [RU] Текущее время GUI в миллисекундах
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: lets game/session code force a UI refresh/trigger action
     (e.g. after loading a save or entering a screen) so trigger scripts update
     HUD/menu widgets; world effects only if those scripts queue commands.
[RU] В игре: позволяет коду игры/сессии принудительно запустить триггер
     обновления UI (например, после загрузки сохранения или входа на экран),
     чтобы триггерные скрипты обновили виджеты HUD/меню; влияние на мир только
     если эти скрипты поставят команды.
====================
*/
void idUserInterfaceLocal::Trigger(int _time) {
	// [EN] Update GUI time before running trigger scripts. / [RU] Обновить время GUI перед запуском триггерных скриптов.
	time = _time;
	// [EN] Only a loaded desktop can fire ON_TRIGGER recursively and refresh. / [RU] Только загруженный desktop может рекурсивно запустить ON_TRIGGER и обновиться.
	if ( desktop ) {
		// [EN] Run desktop ON_TRIGGER + child triggers, then StateChanged(true) (refresh + redraw). / [RU] Выполнить ON_TRIGGER desktop + триггеры детей, затем StateChanged(true) (обновление + перерисовка).
		desktop->Trigger();
	}
}

/*
====================
[EN] idUserInterfaceLocal::ReadFromDemoFile
     Restores this GUI's runtime state from a demo playback stream.
     - local `work` is unused;
     - f->ReadDict(state) replaces the state dictionary from the stream and
       source is set from state.GetString("name");
     - if desktop is NULL, logs "creating new gui", creates idWindow(this), sets
       WIN_DESKTOP and the shared device context, then calls
       desktop->ReadFromDemoFile(f) (rebuild defaults to true); otherwise logs
       "re-using gui" and calls desktop->ReadFromDemoFile(f, false) to update
       the existing tree;
     - reads cursorX and cursorY floats;
     - appends `this` to uiManagerLocal.demoGuis if not already present (it
       does not add it to uiManagerLocal.guis, and does not AddRef).
     No validation of f or stream contents is performed. IMPORTANT: in this
     source tree idWindow::ReadFromDemoFile/WriteToDemoFile compile to
     assert(false) under #ifndef WRITE_GUIS (WRITE_GUIS is not defined), so in
     the default build the desktop call is disabled and would assert if this
     path were actually used.
[RU] idUserInterfaceLocal::ReadFromDemoFile
     Восстанавливает рабочее состояние GUI из потока воспроизведения демо.
     - локальная `work` не используется;
     - f->ReadDict(state) заменяет словарь состояния данными потока, а source
       берётся из state.GetString("name");
     - если desktop == NULL, пишется лог "creating new gui", создаётся
       idWindow(this), ставятся WIN_DESKTOP и общий контекст устройства, затем
       вызывается desktop->ReadFromDemoFile(f) (rebuild по умолчанию true);
       иначе пишется "re-using gui" и вызывается
       desktop->ReadFromDemoFile(f, false) для обновления существующего дерева;
     - читаются float-координаты cursorX и cursorY;
     - `this` добавляется в uiManagerLocal.demoGuis, если его там ещё нет (в
       uiManagerLocal.guis не добавляется, AddRef не вызывается).
     Проверки f и содержимого потока нет. ВАЖНО: в этом дереве исходников
     idWindow::ReadFromDemoFile/WriteToDemoFile при #ifndef WRITE_GUIS
     компилируются в assert(false) (WRITE_GUIS нигде не определён), поэтому в
     стандартной сборке вызов desktop отключён и при реальном использовании
     этого пути сработал бы assert.
@param f [EN] Demo file/stream to read from (must be non-NULL, readable) / [RU] Файл/поток демо для чтения (не NULL, доступен для чтения)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: would restore HUD/menu/PDA state during demo playback, but
     GUI recording/playback is effectively disabled in the default build (see
     WRITE_GUIS note); it never changes the 3D world directly.
[RU] В игре: должно было бы восстановить состояние HUD/меню/PDA при
     воспроизведении демо, но запись/воспроизведение GUI в стандартной сборке
     фактически отключены (см. примечание WRITE_GUIS); напрямую 3D-мир не меняет.
====================
*/
void idUserInterfaceLocal::ReadFromDemoFile( class idDemoFile *f ) {
	// [EN] Unused legacy local idStr (no reads or writes; likely warning suppression/leftover). / [RU] Неиспользуемая устаревшая локальная idStr (не читается и не пишется; вероятно, остаток/подавление предупреждения).
	idStr work;
	// [EN] Replace GUI state dictionary with its serialized copy from the demo stream. / [RU] Заменить словарь состояния GUI его сериализованной копией из потока демо.
	f->ReadDict( state );
	// [EN] Restore source path from the state key "name" (saved earlier by InitFromFile/demo). / [RU] Восстановить путь источника из ключа состояния "name" (сохранённого ранее InitFromFile/демо).
	source = state.GetString("name");

	// [EN] First restore of this GUI in demo playback: no desktop tree exists yet. / [RU] Первое восстановление этого GUI при воспроизведении демо: дерева desktop ещё нет.
	if (desktop == NULL) {
		// [EN] Diagnostic log message in the demo stream (original text "creating new gui"). / [RU] Диагностическое сообщение в потоке демо (исходный текст "creating new gui").
		f->Log("creating new gui\n");
		// [EN] Allocate a fresh root desktop window owned by this GUI. / [RU] Выделить новое корневое окно desktop, принадлежащее этому GUI.
		desktop = new idWindow(this);
		// [EN] Mark the new root window as the desktop. / [RU] Пометить новое корневое окно как desktop.
		desktop->SetFlag( WIN_DESKTOP );
		// [EN] Give the desktop the manager's shared device context for fonts/drawing. / [RU] Назначить desktop общий контекст устройства менеджера для шрифтов/отрисовки.
		desktop->SetDC( &uiManagerLocal.dc );
		// [EN] Read the whole window tree from the demo stream (rebuild defaults true; asserts in default build without WRITE_GUIS). / [RU] Прочитать всё дерево окон из потока демо (rebuild по умолчанию true; в стандартной сборке без WRITE_GUIS сработает assert).
		desktop->ReadFromDemoFile(f);
	// [EN] Desktop already exists: update the existing tree instead of recreating it. / [RU] Desktop уже есть: обновить существующее дерево вместо пересоздания.
	} else {
		// [EN] Diagnostic log message for reusing a desktop (original text "re-using gui"). / [RU] Диагностическое сообщение о переиспользовании desktop (исходный текст "re-using gui").
		f->Log("re-using gui\n");
		// [EN] Read desktop contents with rebuild=false (same WRITE_GUIS/assert caveat). / [RU] Прочитать содержимое desktop с rebuild=false (та же оговорка про WRITE_GUIS/assert).
		desktop->ReadFromDemoFile(f, false);
	}

	// [EN] Restore horizontal cursor position (float) from the demo stream. / [RU] Восстановить горизонтальную позицию курсора (float) из потока демо.
	f->ReadFloat( cursorX );
	// [EN] Restore vertical cursor position (float) from the demo stream. / [RU] Восстановить вертикальную позицию курсора (float) из потока демо.
	f->ReadFloat( cursorY );

	// [EN] Flag for whether this GUI still needs to be registered in demoGuis. / [RU] Флаг: нужно ли ещё регистрировать этот GUI в demoGuis.
	bool add = true;
	// [EN] Number of GUI entries already registered for demo playback. / [RU] Число записей GUI, уже зарегистрированных для воспроизведения демо.
	int c = uiManagerLocal.demoGuis.Num();
	// [EN] Scan demoGuis to avoid duplicate registration of the same GUI pointer. / [RU] Пройти demoGuis, чтобы не зарегистрировать один и тот же указатель GUI дважды.
	for ( int i = 0; i < c; i++ ) {
		// [EN] Pointer already in demoGuis? / [RU] Указатель уже есть в demoGuis?
		if ( uiManagerLocal.demoGuis[i] == this ) {
			// [EN] Mark as already registered. / [RU] Пометить как уже зарегистрированный.
			add = false;
			// [EN] Stop scanning; it is registered only once. / [RU] Прекратить поиск; регистрация нужна только одна.
			break;
		}
	}

	// [EN] Not registered yet: add to manager's demo-only GUI list (not to guis). / [RU] Ещё не зарегистрирован: добавить в демо-список менеджера (не в guis).
	if (add) {
		// [EN] Register `this` so FindDemoGui() can reuse it later during playback. / [RU] Зарегистрировать `this`, чтобы FindDemoGui() мог позже переиспользовать его при воспроизведении.
		uiManagerLocal.demoGuis.Append(this);
	}
}

/*
====================
[EN] idUserInterfaceLocal::WriteToDemoFile
     Serializes this GUI's runtime state into a demo recording stream:
     local `work` is unused; f->WriteDict(state) writes the state dictionary;
     if desktop exists, desktop->WriteToDemoFile(f) writes the window tree;
     then cursorX and cursorY floats are written. It does not modify the GUI,
     does not register it anywhere, and performs no error checks. Same WRITE_GUIS
     caveat as ReadFromDemoFile: idWindow::WriteToDemoFile compiles to
     assert(false) in the default tree, so desktop serialization is effectively
     disabled unless that macro is defined.
[RU] idUserInterfaceLocal::WriteToDemoFile
     Сериализует рабочее состояние GUI в поток записи демо: локальная `work` не
     используется; f->WriteDict(state) пишет словарь состояния; если desktop
     существует, desktop->WriteToDemoFile(f) пишет дерево окон; затем пишутся
     float cursorX и cursorY. GUI не изменяется, нигде не регистрируется, ошибки
     не проверяются. Та же оговорка WRITE_GUIS, что и в ReadFromDemoFile:
     idWindow::WriteToDemoFile в стандартном дереве компилируется в
     assert(false), поэтому сериализация desktop фактически отключена без этого
     макроса.
@param f [EN] Demo file/stream to write to (must be non-NULL/writable) / [RU] Файл/поток демо для записи (не NULL, доступен для записи)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: would save HUD/menu/PDA state into a demo recording for later
     playback; in the default build the GUI portion is disabled. It does not
     affect live gameplay or the 3D world.
[RU] В игре: должно было бы сохранять состояние HUD/меню/PDA в запись демо для
     последующего воспроизведения; в стандартной сборке часть GUI отключена. На
     текущий геймплей и 3D-мир не влияет.
====================
*/
void idUserInterfaceLocal::WriteToDemoFile( class idDemoFile *f ) {
	// [EN] Unused legacy local idStr (no reads or writes). / [RU] Неиспользуемая устаревшая локальная idStr (не читается и не пишется).
	idStr work;
	// [EN] Write the complete GUI state dictionary (all keys/values) into the demo stream. / [RU] Записать весь словарь состояния GUI (все ключи/значения) в поток демо.
	f->WriteDict( state );
	// [EN] Serialize the desktop tree only when it exists. / [RU] Сериализовать дерево desktop только если оно существует.
	if (desktop) {
		// [EN] Write root window and all children/scripts state (asserts in default build without WRITE_GUIS). / [RU] Записать корневое окно и состояние всех детей/скриптов (assert в стандартной сборке без WRITE_GUIS).
		desktop->WriteToDemoFile(f);
	}

	// [EN] Write horizontal cursor position as a float. / [RU] Записать горизонтальную позицию курсора как float.
	f->WriteFloat( cursorX );
	// [EN] Write vertical cursor position as a float. / [RU] Записать вертикальную позицию курсора как float.
	f->WriteFloat( cursorY );
}

/*
====================
[EN] idUserInterfaceLocal::WriteToSaveGame
     Serializes this GUI's runtime state into the binary savegame stream in a
     fixed order:
       1) number of state key/value pairs (int), then for each pair: key length
          (int) + key bytes, value length (int) + value bytes (no NUL);
       2) raw bytes of bools active, interactive, uniqued and int time;
       3) length-prefixed bytes (no NUL) of activateStr, pendingCmd, returnCmd;
       4) raw floats cursorX, cursorY;
       5) desktop->WriteToSaveGame(savefile) for the whole window tree.
     NOT stored: source, refs, timeStamp, loading, bindHandler. desktop is
     dereferenced without a NULL check, every Write() result is ignored, and
     the function always returns true. This method does not mutate the GUI.
[RU] idUserInterfaceLocal::WriteToSaveGame
     Сериализует рабочее состояние GUI в бинарный поток сохранения в фиксированном
     порядке:
       1) число пар ключ/значение состояния (int), затем для каждой пары: длина
          ключа (int) + байты ключа, длина значения (int) + байты значения (без
          завершающего NUL);
       2) сырые байты bool active, interactive, uniqued и int time;
       3) строки с префиксом длины (без NUL): activateStr, pendingCmd, returnCmd;
       4) сырые float cursorX, cursorY;
       5) desktop->WriteToSaveGame(savefile) для всего дерева окон.
     НЕ сохраняются: source, refs, timeStamp, loading, bindHandler. desktop
     разыменовывается без проверки на NULL, результаты всех Write()
     игнорируются, функция всегда возвращает true. Состояние GUI не меняет.
@param savefile [EN] Open binary savegame file to write into (must be non-NULL/writable) / [RU] Открытый бинарный файл сохранения для записи (не NULL, доступен для записи)
@return [EN] Always true (write errors are not checked) / [RU] Всегда true (ошибки записи не проверяются)
[EN] In the game: preserves HUD/menu/PDA variables, active/interactive/unique
     flags, GUI clock, queued/returned script commands, cursor position and
     the desktop window tree across save/load. Without it, loading a save would
     lose UI state (menus/PDA/objectives/selection) even though world state is
     restored elsewhere. It does not modify the 3D world itself.
[RU] В игре: сохраняет переменные HUD/меню/PDA, флаги активности/
     интерактивности/уникальности, часы GUI, поставленные/возвращённые команды
     скриптов, позицию курсора и дерево окон desktop между сохранением и
     загрузкой. Без этого загрузка сохранения потеряла бы состояние UI
     (меню/PDA/цели/выбор), хотя состояние мира восстанавливается в другом месте.
     Сам 3D-мир не меняет.
====================
*/
bool idUserInterfaceLocal::WriteToSaveGame( idFile *savefile ) const {
	// [EN] Reusable length variable for key/value byte counts and the three command strings. / [RU] Переиспользуемая переменная длины для размеров ключей/значений и трёх строк команд.
	int len;
	// [EN] Pointer to the current state dictionary key/value pair during iteration. / [RU] Указатель на текущую пару ключ/значение словаря состояния при переборе.
	const idKeyValue *kv;
	// [EN] Temporary pointer to the characters of the current key or value. / [RU] Временный указатель на символы текущего ключа или значения.
	const char *string;

	// [EN] Number of key/value pairs in the GUI state dictionary; written first so the reader knows how many follow. / [RU] Число пар ключ/значение в словаре состояния GUI; пишется первым, чтобы читатель знал, сколько прочитать.
	int num = state.GetNumKeyVals();
	// [EN] Write the pair count as int bytes (binary, platform-native layout; no byte-order conversion). / [RU] Записать число пар как int-байты (бинарно, в машинном формате платформы; без преобразования порядка байтов).
	savefile->Write( &num, sizeof( num ) );

	// [EN] Serialize every state variable as length-prefixed key and value strings. / [RU] Сериализовать каждую переменную состояния как строки ключа и значения с префиксом длины.
	for( int i = 0; i < num; i++ ) {
		// [EN] Get pair i from the state dictionary (index assumed valid while state is unchanged). / [RU] Получить пару i из словаря состояния (индекс предполагается корректным, пока словарь не изменяется).
		kv = state.GetKeyVal( i );
		// [EN] Length of the key string in bytes (excluding terminating NUL). / [RU] Длина строки ключа в байтах (без завершающего NUL).
		len = kv->GetKey().Length();
		// [EN] Pointer to the key's character bytes. / [RU] Указатель на байты символов ключа.
		string = kv->GetKey().c_str();
		// [EN] Write the key length as int so the reader can allocate exactly that many bytes. / [RU] Записать длину ключа как int, чтобы читатель выделил ровно столько байтов.
		savefile->Write( &len, sizeof( len ) );
		// [EN] Write the raw key characters (no NUL terminator). / [RU] Записать сырые символы ключа (без завершающего NUL).
		savefile->Write( string, len );

		// [EN] Length of the value string in bytes (excluding terminating NUL). / [RU] Длина строки значения в байтах (без завершающего NUL).
		len = kv->GetValue().Length();
		// [EN] Pointer to the value's character bytes. / [RU] Указатель на байты символов значения.
		string = kv->GetValue().c_str();
		// [EN] Write the value length as int. / [RU] Записать длину значения как int.
		savefile->Write( &len, sizeof( len ) );
		// [EN] Write the raw value characters (no NUL terminator). / [RU] Записать сырые символы значения (без завершающего NUL).
		savefile->Write( string, len );
	}

	// [EN] Save the active flag (whether Activate() marked this GUI as open/active). / [RU] Сохранить флаг active (помечен ли GUI методом Activate() как открытый/активный).
	savefile->Write( &active, sizeof( active ) );
	// [EN] Save the cached interactive flag (recomputed by StateChanged/InitFromFile). / [RU] Сохранить кэшированный флаг interactive (пересчитывается в StateChanged/InitFromFile).
	savefile->Write( &interactive, sizeof( interactive ) );
	// [EN] Save the uniqued marker (whether this instance was created as a unique copy). / [RU] Сохранить признак uniqued (создан ли экземпляр как уникальная копия).
	savefile->Write( &uniqued, sizeof( uniqued ) );
	// [EN] Save the GUI clock (milliseconds) as raw int bytes. / [RU] Сохранить часы GUI (миллисекунды) как сырые байты int.
	savefile->Write( &time, sizeof( time ) );
	// [EN] Length of activateStr (usually empty, but serialized for completeness). / [RU] Длина activateStr (обычно пустая, но сериализуется для полноты).
	len = activateStr.Length();
	// [EN] Write activateStr's length as int. / [RU] Записать длину activateStr как int.
	savefile->Write( &len, sizeof( len ) );
	// [EN] Write activateStr's raw characters (no NUL). / [RU] Записать сырые символы activateStr (без NUL).
	savefile->Write( activateStr.c_str(), len );
	// [EN] Length of pendingCmd (commands queued by UI scripts/time events and not yet consumed). / [RU] Длина pendingCmd (команды, поставленные скриптами/событиями UI и ещё не обработанные).
	len = pendingCmd.Length();
	// [EN] Write pendingCmd length as int. / [RU] Записать длину pendingCmd как int.
	savefile->Write( &len, sizeof( len ) );
	// [EN] Write pendingCmd raw characters, preserving queued UI commands across save/load. / [RU] Записать сырые символы pendingCmd, сохраняя очередь команд UI между сохранением и загрузкой.
	savefile->Write( pendingCmd.c_str(), len );
	// [EN] Length of returnCmd (last command string returned by desktop handling). / [RU] Длина returnCmd (последняя строка команды, возвращённая обработкой desktop).
	len = returnCmd.Length();
	// [EN] Write returnCmd length as int. / [RU] Записать длину returnCmd как int.
	savefile->Write( &len, sizeof( len ) );
	// [EN] Write returnCmd raw characters (no NUL). / [RU] Записать сырые символы returnCmd (без NUL).
	savefile->Write( returnCmd.c_str(), len );

	// [EN] Save virtual cursor X coordinate as raw float bytes. / [RU] Сохранить виртуальную координату курсора X как сырые байты float.
	savefile->Write( &cursorX, sizeof( cursorX ) );
	// [EN] Save virtual cursor Y coordinate as raw float bytes. / [RU] Сохранить виртуальную координату курсора Y как сырые байты float.
	savefile->Write( &cursorY, sizeof( cursorY ) );

	// [EN] Save the desktop window tree (widgets/vars/grabbed state); no NULL check — desktop must exist. / [RU] Сохранить дерево окон desktop (виджеты/переменные/состояние); проверки на NULL нет — desktop должен существовать.
	desktop->WriteToSaveGame( savefile );

	// [EN] Report success unconditionally; individual Write() failures are never inspected. / [RU] Безусловно сообщить об успехе; ошибки отдельных Write() не проверяются.
	return true;
}

/*
====================
[EN] idUserInterfaceLocal::ReadFromSaveGame
     Restores GUI runtime state from a binary savegame written by
     WriteToSaveGame, in the same order:
       1) reads int num, clears the state dictionary, then for each pair reads
          int key length, fills `key` with spaces and reads key bytes into its
          buffer, reads int value length, fills `value` and reads value bytes,
          then stores state.Set(key, value);
       2) reads raw bools active, interactive, uniqued and int time;
       3) for each of activateStr, pendingCmd, returnCmd: reads int length,
          fills the idStr with that many spaces and reads raw bytes into it;
       4) reads raw float cursorX and cursorY;
       5) calls desktop->ReadFromSaveGame(savefile) to restore the window tree.
     NOT restored: source (keeps the .gui path loaded by game code), refs,
     timeStamp, loading, bindHandler. Lengths and Read() results are not
     validated (negative/huge len or truncated file can corrupt memory/read
     state), desktop is dereferenced without a NULL check, and the function
     always returns true.
[RU] idUserInterfaceLocal::ReadFromSaveGame
     Восстанавливает рабочее состояние GUI из бинарного сохранения, записанного
     WriteToSaveGame, в том же порядке:
       1) читает int num, очищает словарь состояния, затем для каждой пары
          читает int длину ключа, заполняет `key` пробелами и читает байты
          ключа в его буфер, читает int длину значения, заполняет `value`,
          читает байты значения и сохраняет state.Set(key, value);
       2) читает сырые bool active, interactive, uniqued и int time;
       3) для activateStr, pendingCmd, returnCmd: читает int длину, заполняет
          idStr этим числом пробелов и читает сырые байты внутрь;
       4) читает сырые float cursorX и cursorY;
       5) вызывает desktop->ReadFromSaveGame(savefile) для восстановления дерева
          окон.
     НЕ восстанавливаются: source (остаётся путь .gui, загруженный игровым
     кодом), refs, timeStamp, loading, bindHandler. Длины и результаты Read()
     не проверяются (отрицательный/огромный len или обрезанный файл могут
     повредить память/прочитать мусор), desktop разыменовывается без проверки на
     NULL, функция всегда возвращает true.
@param savefile [EN] Open binary savegame file to read from (must be non-NULL/readable) / [RU] Открытый бинарный файл сохранения для чтения (не NULL, доступен для чтения)
@return [EN] Always true (read errors are not checked) / [RU] Всегда true (ошибки чтения не проверяются)
[EN] In the game: restores HUD/menu/PDA variables, flags, queued GUI commands,
     cursor position and window tree after loading a save so the interface
     returns to the saved state. Directly affects only UI; restored scripts/
     queued commands may later act on gameplay. No corruption checks are done.
[RU] В игре: после загрузки сохранения возвращает переменные HUD/меню/PDA,
     флаги, очередь команд GUI, позицию курсора и дерево окон, чтобы интерфейс
     вернулся в сохранённое состояние. Напрямую влияет только на UI;
     восстановленные скрипты/команды могут позже воздействовать на геймплей.
     Проверок целостности данных нет.
====================
*/
bool idUserInterfaceLocal::ReadFromSaveGame( idFile *savefile ) {
	// [EN] Number of state key/value pairs to read from the stream. / [RU] Число пар ключ/значение состояния для чтения из потока.
	int num;
	// [EN] Loop index and reusable length variable for keys/values/command strings. / [RU] Индекс цикла и переиспользуемая переменная длины для ключей/значений/строк команд.
	int i, len;
	// [EN] Temporary key string filled to the stored byte length before reading key bytes. / [RU] Временная строка ключа, заполняемая до сохранённой длины перед чтением байтов ключа.
	idStr key;
	// [EN] Temporary value string filled to the stored byte length before reading value bytes. / [RU] Временная строка значения, заполняемая до сохранённой длины перед чтением байтов значения.
	idStr value;

	// [EN] Read the state pair count as int bytes (assumes stream matches WriteToSaveGame order). / [RU] Прочитать число пар состояния как int-байты (предполагается порядок WriteToSaveGame).
	savefile->Read( &num, sizeof( num ) );

	// [EN] Drop all current state variables before repopulating from the save stream. / [RU] Удалить все текущие переменные состояния перед заполнением из потока сохранения.
	state.Clear();
	// [EN] Read all key/value pairs into the state dictionary. / [RU] Прочитать все пары ключ/значение в словарь состояния.
	for( i = 0; i < num; i++ ) {
		// [EN] Read key byte length as int (not validated for negative/huge values). / [RU] Прочитать длину ключа в байтах как int (без проверки на отрицательные/огромные значения).
		savefile->Read( &len, sizeof( len ) );
		// [EN] Make `key` exactly len chars long (allocates len+1, fills spaces, NUL-terminates) so its buffer can receive bytes. / [RU] Сделать `key` длиной ровно len символов (выделяет len+1, заполняет пробелами, завершает NUL), чтобы буфер принял байты.
		key.Fill( ' ', len );
		// [EN] Read raw key bytes overwriting the spaces in the key buffer (no NUL is read; Fill's NUL remains at index len). / [RU] Прочитать сырые байты ключа поверх пробелов в буфере (NUL не читается; нулевой байт от Fill остаётся по индексу len).
		savefile->Read( &key[0], len );

		// [EN] Read value byte length as int (not validated). / [RU] Прочитать длину значения в байтах как int (без проверки).
		savefile->Read( &len, sizeof( len ) );
		// [EN] Resize `value` to len chars filled with spaces/NUL, preparing a buffer for the value bytes. / [RU] Подготовить `value` длиной len из пробелов/NUL, чтобы принять байты значения.
		value.Fill( ' ', len );
		// [EN] Read raw value bytes into the value buffer. / [RU] Прочитать сырые байты значения в буфер значения.
		savefile->Read( &value[0], len );

		// [EN] Store the restored key/value pair in the state dictionary (adds or overwrites). / [RU] Сохранить восстановленную пару ключ/значение в словаре состояния (добавляет или перезаписывает).
		state.Set( key, value );
	}

	// [EN] Restore active flag (whether the GUI was open/active in the saved game). / [RU] Восстановить флаг active (был ли GUI открыт/активен в сохранённой игре).
	savefile->Read( &active, sizeof( active ) );
	// [EN] Restore cached interactive flag. / [RU] Восстановить кэшированный флаг interactive.
	savefile->Read( &interactive, sizeof( interactive ) );
	// [EN] Restore uniqued marker. / [RU] Восстановить признак uniqued.
	savefile->Read( &uniqued, sizeof( uniqued ) );
	// [EN] Restore GUI clock (milliseconds). / [RU] Восстановить часы GUI (миллисекунды).
	savefile->Read( &time, sizeof( time ) );

	// [EN] Read activateStr byte length into len (unvalidated). / [RU] Прочитать длину activateStr в байтах в len (без проверки).
	savefile->Read( &len, sizeof( len ) );
	// [EN] Prepare activateStr buffer of len spaces (len+1 allocation, NUL-terminated). / [RU] Подготовить буфер activateStr из len пробелов (выделение len+1, завершение NUL).
	activateStr.Fill( ' ', len );
	// [EN] Read activateStr raw bytes into its buffer. / [RU] Прочитать сырые байты activateStr в её буфер.
	savefile->Read( &activateStr[0], len );
	// [EN] Read pendingCmd byte length into len (unvalidated). / [RU] Прочитать длину pendingCmd в байтах в len (без проверки).
	savefile->Read( &len, sizeof( len ) );
	// [EN] Prepare pendingCmd buffer of len spaces/NUL for restoration. / [RU] Подготовить буфер pendingCmd из len пробелов/NUL для восстановления.
	pendingCmd.Fill( ' ', len );
	// [EN] Read pendingCmd raw bytes, restoring queued UI commands. / [RU] Прочитать сырые байты pendingCmd, восстанавливая очередь команд UI.
	savefile->Read( &pendingCmd[0], len );
	// [EN] Read returnCmd byte length into len (unvalidated). / [RU] Прочитать длину returnCmd в байтах в len (без проверки).
	savefile->Read( &len, sizeof( len ) );
	// [EN] Prepare returnCmd buffer of len spaces/NUL for restoration. / [RU] Подготовить буфер returnCmd из len пробелов/NUL для восстановления.
	returnCmd.Fill( ' ', len );
	// [EN] Read returnCmd raw bytes into its buffer. / [RU] Прочитать сырые байты returnCmd в её буфер.
	savefile->Read( &returnCmd[0], len );

	// [EN] Restore virtual cursor X as raw float. / [RU] Восстановить виртуальную координату курсора X как сырой float.
	savefile->Read( &cursorX, sizeof( cursorX ) );
	// [EN] Restore virtual cursor Y as raw float. / [RU] Восстановить виртуальную координату курсора Y как сырой float.
	savefile->Read( &cursorY, sizeof( cursorY ) );

	// [EN] Restore the desktop window tree from the save stream; no NULL check — desktop must exist. / [RU] Восстановить дерево окон desktop из потока сохранения; проверки на NULL нет — desktop должен существовать.
	desktop->ReadFromSaveGame( savefile );

	// [EN] Report success unconditionally; stream/read errors are not checked. / [RU] Безусловно сообщить об успехе; ошибки потока/чтения не проверяются.
	return true;
}

/*
====================
[EN] idUserInterfaceLocal::Size
     Returns an estimated memory footprint in bytes: sizeof(*this) + state.Size()
     + source.Allocated(), plus desktop->Size() when a desktop tree exists
     (includes all window objects/children/allocated strings recursively). This
     is only a heuristic for ListGuis(): state.Size() already includes
     sizeof(idDict) while the same idDict member is inside sizeof(*this), and
     dynamic buffers of activateStr/pendingCmd/returnCmd are not added.
[RU] idUserInterfaceLocal::Size
     Возвращает оценочный объём памяти в байтах: sizeof(*this) + state.Size()
     + source.Allocated(), плюс desktop->Size() при наличии дерева desktop
     (рекурсивно включает все окна/детей/выделенные строки). Это лишь
     эвристика для ListGuis(): state.Size() уже включает sizeof(idDict), хотя
     этот же член idDict входит в sizeof(*this), а динамические буферы
     activateStr/pendingCmd/returnCmd не добавляются.
@return [EN] Approximate size in bytes / [RU] Примерный размер в байтах
[EN] In the game: used only by diagnostic memory reporting (ListGuis) to show
     how much memory UI screens take; no effect on gameplay, rendering or the
     3D world.
[RU] В игре: используется только диагностикой памяти (ListGuis), чтобы показать,
     сколько памяти занимают экраны UI; на геймплей, отрисовку и 3D-мир не
     влияет.
====================
*/
size_t idUserInterfaceLocal::Size() {
	// [EN] Base estimate: the object itself, state dictionary (object+contents), and allocated source path buffer. / [RU] Базовая оценка: сам объект, словарь состояния (объект+содержимое) и выделенный буфер пути source.
	size_t sz = sizeof(*this) + state.Size() + source.Allocated();
	// [EN] Add the desktop window tree only if it has been created. / [RU] Добавить дерево окон desktop, только если оно создано.
	if ( desktop ) {
		// [EN] Recursively estimate the root window and all children/allocated data. / [RU] Рекурсивно оценить корневое окно и всех детей/выделенные данные.
		sz += desktop->Size();
	}
	// [EN] Return the approximate byte footprint. / [RU] Вернуть примерный объём в байтах.
	return sz;
}

/*
====================
[EN] idUserInterfaceLocal::RecurseSetKeyBindingNames
     Recursively walks the window subtree rooted at `window` and refreshes
     key-binding labels. For each window it calls GetWinVarByName("bind")
     (idBindWindow returns its bindName variable, whose GetName() is the bound
     action name); if found, it writes to the GUI state dictionary under that
     name the string returned by idKeyInput::KeysFromBinding(name) — a
     lowercase, localized list of keys currently bound to the action, or the
     localized unbound text (#str_07133). Then iterates child indices
     0..GetChildCount()-1 and recurses into each non-NULL child. `window` must
     be non-NULL; there is no cycle detection.
[RU] idUserInterfaceLocal::RecurseSetKeyBindingNames
     Рекурсивно обходит поддерево окон от `window` и обновляет подписи привязок
     клавиш. Для каждого окна вызывается GetWinVarByName("bind") (idBindWindow
     возвращает свою переменную bindName, у которой GetName() — имя
     привязанного действия); если переменная найдена, в словарь состояния GUI
     под этим именем пишется строка из idKeyInput::KeysFromBinding(name) —
     локализованный список клавиш в нижнем регистре, сейчас привязанных к
     действию, либо локализованный текст «не назначено» (#str_07133). Затем
     перебираются индексы детей 0..GetChildCount()-1 и для каждого не-NULL
     ребёнка выполняется рекурсия. `window` должен быть не NULL; защиты от
     циклов нет.
@param window [EN] Root of the subtree to scan (must be non-NULL) / [RU] Корень обходимого поддерева (не NULL)
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: makes controls/settings menus show the current keys for each
     action after (re)binding or language changes; it only refreshes displayed
     label state, actual input bindings live in idKeyInput and are not changed.
[RU] В игре: заставляет меню управления/настроек показывать текущие клавиши для
     каждого действия после (пере)назначения или смены языка; обновляется только
     отображаемое состояние подписей, сами привязки ввода хранятся в idKeyInput
     и не меняются.
====================
*/
void idUserInterfaceLocal::RecurseSetKeyBindingNames( idWindow *window ) {
	// [EN] Child index for the recursive traversal loop. / [RU] Индекс ребёнка для цикла рекурсивного обхода.
	int i;
	// [EN] Ask this window for the special "bind" variable (idBindWindow returns bindName; other windows use base lookup). / [RU] Запросить у окна особую переменную "bind" (idBindWindow возвращает bindName; остальные окна используют базовый поиск).
	idWinVar *v = window->GetWinVarByName( "bind" );
	// [EN] Only windows having a bind variable need their state label refreshed. / [RU] Обновлять подпись в состоянии нужно только окнам, у которых есть переменная bind.
	if ( v ) {
		// [EN] Write the current localized key list (or unbound text) into GUI state under the action/variable name. / [RU] Записать текущий локализованный список клавиш (или текст «не назначено») в состояние GUI под именем действия/переменной.
		SetStateString( v->GetName(), idKeyInput::KeysFromBinding( v->GetName() ) );
	}
	// [EN] Start child iteration at index 0. / [RU] Начать перебор детей с индекса 0.
	i = 0;
	// [EN] Visit every child window of the current window. / [RU] Обойти каждое дочернее окно текущего окна.
	while ( i < window->GetChildCount() ) {
		// [EN] Current child pointer at index i (may be NULL defensively). / [RU] Указатель на текущего ребёнка с индексом i (может быть NULL — проверяется ниже).
		idWindow *next = window->GetChild( i );
		// [EN] Recurse only into existing child windows. / [RU] Рекурсивно обходить только существующие дочерние окна.
		if ( next ) {
			// [EN] Refresh bindings in the child's subtree (including nested bind windows). / [RU] Обновить привязки в поддереве ребёнка (включая вложенные окна привязок).
			RecurseSetKeyBindingNames( next );
		}
		// [EN] Advance to the next child index. / [RU] Перейти к следующему индексу ребёнка.
		i++;
	}
}

/*
====================
[EN] idUserInterfaceLocal::SetKeyBindingNames
     Entry point for refreshing displayed key-binding labels: if no desktop
     tree exists it returns immediately, otherwise calls
     RecurseSetKeyBindingNames(desktop) to walk the whole GUI tree and update
     state variables for every bind window. No direct binding changes.
[RU] idUserInterfaceLocal::SetKeyBindingNames
     Точка входа для обновления отображаемых подписей привязок клавиш: если
     дерева desktop нет, сразу выходит, иначе вызывает
     RecurseSetKeyBindingNames(desktop), обходя всё дерево GUI и обновляя
     переменные состояния каждого окна привязки. Сами привязки не меняются.
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: called after controls are changed or localization is
     reloaded so settings/help screens display the new keys; affects only UI
     labels, not how keys actually control the player.
[RU] В игре: вызывается после изменения управления или перезагрузки локализации,
     чтобы экраны настроек/помощи показали новые клавиши; влияет только на
     подписи UI, а не на фактическое управление игроком.
====================
*/
/*
==============
idUserInterfaceLocal::SetKeyBindingNames
==============
*/
void idUserInterfaceLocal::SetKeyBindingNames( void ) {
	// [EN] No desktop -> nothing to walk; leave state unchanged. / [RU] Desktop отсутствует -> обходить нечего; состояние не меняется.
	if ( !desktop ) {
		// [EN] Early return for an unloaded GUI. / [RU] Досрочный выход для незагруженного GUI.
		return;
	}
	// [EN] Existing comment translation: "walk the windows" - start the recursive state refresh at the desktop root. / [RU] Перевод существующего комментария: «обойти окна» — запустить рекурсивное обновление состояния с корня desktop.
	// walk the windows
	// [EN] Recursively refresh bind labels for desktop and all descendants. / [RU] Рекурсивно обновить подписи привязок для desktop и всех потомков.
	RecurseSetKeyBindingNames( desktop );
}

/*
====================
[EN] idUserInterfaceLocal::SetCursor
     Directly assigns the virtual cursor position (cursorX = x, cursorY = y).
     No clamping, scaling or screen conversion is done here: negative/oversized
     values are stored as-is, and whatever calls DrawCursor() later clamps them
     to 0..vidWidth(640) / 0..vidHeight(480) and scales to real screen pixels.
     Mouse events subsequently add relative deltas to these values.
[RU] idUserInterfaceLocal::SetCursor
     Напрямую задаёт позицию виртуального курсора (cursorX = x, cursorY = y).
     Ограничения, масштабирования и пересчёта в экранные координаты здесь нет:
     отрицательные/слишком большие значения сохраняются как есть, а следующий
     вызов DrawCursor() ограничит их 0..vidWidth(640) / 0..vidHeight(480) и
     отмасштабирует в реальные пиксели экрана. Последующие события мыши
     прибавляют к этим значениям относительные дельты.
@param x [EN] New horizontal virtual cursor coordinate / [RU] Новая горизонтальная виртуальная координата курсора
@param y [EN] New vertical virtual cursor coordinate / [RU] Новая вертикальная виртуальная координата курсора
@return [EN] Nothing (void) / [RU] Ничего (void)
[EN] In the game: used by UI/game code to place the pointer at a chosen spot
     (e.g. initial menu cursor position or scripted cursor movement). It changes
     where subsequent clicks land; it does not move the player or affect the 3D
     world directly.
[RU] В игре: используется кодом UI/игры для установки указателя в нужную точку
     (например, начальная позиция курсора в меню или сценарий движения
     курсора). Меняет место попадания последующих кликов; игрока не двигает и
     на 3D-мир напрямую не влияет.
====================
*/
/*
==============
idUserInterfaceLocal::SetCursor
==============
*/
void idUserInterfaceLocal::SetCursor( float x, float y ) {
	// [EN] Assign horizontal virtual cursor coordinate without clamping. / [RU] Задать горизонтальную виртуальную координату курсора без ограничения.
	cursorX = x;
	// [EN] Assign vertical virtual cursor coordinate without clamping. / [RU] Задать вертикальную виртуальную координату курсора без ограничения.
	cursorY = y;
}

