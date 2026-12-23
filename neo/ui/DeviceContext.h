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
[EN] File overview (DeviceContext.h): 2D drawing context used by all GUI
     windows: fonts, text wrapping/measuring, materials/rectangles, rotated
     sprites, cursors, scrollbar images, clipping and coordinate scaling between
     virtual 640x480 GUI space and the real screen. It only draws the interface
     (HUD, menus, PDA, mini-games) and never changes 3D gameplay state.
[RU] Обзор файла (DeviceContext.h): 2D-контекст отрисовки для всех окон GUI:
     шрифты, перенос/измерение текста, материалы/прямоугольники, повёрнутые спрайты,
     курсоры, картинки полос прокрутки, обрезка и масштабирование координат между
     виртуальным экраном 640x480 и реальным экраном. Он только рисует интерфейс
     (HUD, меню, PDA, мини-игры) и не меняет 3D-состояние игры.
=============================================================================
*/
#ifndef __DEVICECONTEXT_H__
#define __DEVICECONTEXT_H__

// device context support for gui stuff
//

// [EN] Include idRectangle (GUI rectangles) used as parameters and clip regions. / [RU] Подключение idRectangle (прямоугольники GUI) для параметров и областей обрезки.
#include "Rectangle.h"

// [EN] Virtual GUI width (640): all .gui layouts are designed for this width and scaled to the real resolution. / [RU] Виртуальная ширина GUI (640): все .gui-раскладки рассчитаны на неё и масштабируются под реальное разрешение.
const int VIRTUAL_WIDTH = 640;
// [EN] Virtual GUI height (480): layouts are designed for 640x480 and scaled up/down on screen. / [RU] Виртуальная высота GUI (480): раскладки рассчитаны на 640x480 и масштабируются на экране.
const int VIRTUAL_HEIGHT = 480;
// [EN] Legacy blink divisor (200) from older UI code; currently not referenced in this tree, so it has no runtime effect. / [RU] Наследие: делитель мигания (200) из старого кода UI; в этом дереве сейчас не используется и на выполнение не влияет.
const int BLINK_DIVISOR = 200;

/*
====================
idDeviceContext
[EN] Drawing helper shared by GUI windows: loads fonts/cursors/scrollbars,
     converts virtual coordinates to screen pixels, draws text/rectangles/
     materials/sprites, manages clip rectangles and text-insert cursors. All
     effects are visual UI changes (menus, HUD, PDA, mini-games).
[RU] Помощник отрисовки для окон GUI: загружает шрифты/курсоры/полосы прокрутки,
     переводит виртуальные координаты в пиксели экрана, рисует текст/прямоугольники/
     материалы/спрайты, управляет областями обрезки и текстовым курсором. Все
     эффекты — визуальные изменения UI (меню, HUD, PDA, мини-игры).
====================
*/
class idDeviceContext {
public:
	// [EN] Constructor: zeroes drawing state; fonts/materials are initialized later by Init(). / [RU] Конструктор: обнуляет состояние отрисовки; шрифты/материалы инициализируются позже в Init().
	idDeviceContext();
	// [EN] Destructor: inline empty; resources are released explicitly by Shutdown(). / [RU] Деструктор: inline-пустой; ресурсы освобождаются явно в Shutdown().
	~idDeviceContext() { }

	// [EN] Init: sets up default font, cursor/scrollbar images, white image, scale and clipping; must be called before any GUI drawing. / [RU] Init: настраивает шрифт по умолчанию, картинки курсора/полос прокрутки, белое изображение, масштаб и обрезку; вызывается до любой отрисовки GUI.
	void				Init();
	// [EN] Shutdown: frees fonts/materials/resources owned by the context; called when the UI manager shuts down. / [RU] Shutdown: освобождает шрифты/материалы/ресурсы контекста; вызывается при завершении UI-менеджера.
	void				Shutdown();
	// [EN] Initialized: returns true after successful Init(); callers use it to avoid drawing with an uninitialized context. / [RU] Initialized: возвращает true после успешного Init(); проверка, чтобы не рисовать неинициализированным контекстом.
	bool				Initialized() { return initialized; }
	// [EN] EnableLocalization: enables localized font/text handling for the current language; affects how translated UI text is rendered. / [RU] EnableLocalization: включает локализованный шрифт/обработку текста для текущего языка; влияет на отрисовку переведённого текста UI.
	void				EnableLocalization();

	/* [EN] GetTransformInfo: returns the current 2D transform origin and matrix (translation/rotation/scale) applied to subsequent drawing; used by nested/transformed windows. [RU] GetTransformInfo: возвращает текущие origin и матрицу 2D-преобразования (перенос/поворот/масштаб) для последующей отрисовки; используется вложенными/преобразованными окнами. @param origin [EN] Output translation / [RU] Выходной перенос @param mat [EN] Output transform matrix / [RU] Выходная матрица преобразования */
	void				GetTransformInfo(idVec3& origin, idMat3& mat );

	/* [EN] SetTransformInfo: sets the 2D transform origin/matrix used to draw following GUI elements; affects position/rotation/scale of interface content. [RU] SetTransformInfo: задаёт origin/матрицу 2D-преобразования для следующих элементов GUI; влияет на позицию/поворот/масштаб интерфейса. @param origin [EN] Translation / [RU] Перенос @param mat [EN] Transform matrix / [RU] Матрица преобразования */
	void				SetTransformInfo(const idVec3 &origin, const idMat3 &mat);
	/* [EN] DrawMaterial: draws a material/texture rectangle at (x,y,w,h) with color tint and optional x/y scale; used for GUI images and backgrounds. [RU] DrawMaterial: рисует прямоугольник материала/текстуры в (x,y,w,h) с цветом и масштабом x/y; для картинок и фонов GUI. @param x [EN] Left X / [RU] X @param y [EN] Top Y / [RU] Y @param w [EN] Width / [RU] Ширина @param h [EN] Height / [RU] Высота @param mat [EN] Material / [RU] Материал @param color [EN] RGBA tint / [RU] RGBA-цвет @param scalex [EN] Horizontal UV scale / [RU] Масштаб по X @param scaley [EN] Vertical UV scale / [RU] Масштаб по Y */
	void				DrawMaterial(float x, float y, float w, float h, const idMaterial *mat, const idVec4 &color, float scalex = 1.0, float scaley = 1.0);
	/* [EN] DrawRect: draws a rectangle outline of given border thickness and color; used for frames, focus outlines and separators. [RU] DrawRect: рисует контур прямоугольника заданной толщины и цвета; рамки, фокус и разделители. @param x [EN] Left X / [RU] X @param y [EN] Top Y / [RU] Y @param width [EN] Width / [RU] Ширина @param height [EN] Height / [RU] Высота @param size [EN] Border thickness / [RU] Толщина рамки @param color [EN] RGBA color / [RU] RGBA-цвет */
	void				DrawRect(float x, float y, float width, float height, float size, const idVec4 &color);
	/* [EN] DrawFilledRect: draws a solid filled rectangle (background panels, highlights, bars). [RU] DrawFilledRect: рисует залитый прямоугольник (фоны панелей, подсветка, полосы). @param x [EN] Left X / [RU] X @param y [EN] Top Y / [RU] Y @param width [EN] Width / [RU] Ширина @param height [EN] Height / [RU] Высота @param color [EN] RGBA color / [RU] RGBA-цвет */
	void				DrawFilledRect(float x, float y, float width, float height, const idVec4 &color);
	/*
	[EN] DrawText: lays out and draws (or measures when calcOnly) text inside
	     rectDraw with alignment, wrapping, optional breaks list, character limit and
	     edit cursor; returns number of characters processed/drawn. Drives all UI
	     labels, menus, HUD numbers and descriptions.
	[RU] DrawText: размещает и рисует (или измеряет при calcOnly) текст в rectDraw
	     с выравниванием, переносом, списком переносов, лимитом символов и курсором;
	     возвращает число обработанных/нарисованных символов. Отвечает за подписи,
	     меню, числа HUD и описания.
	@param text [EN] String to draw / [RU] Строка для отрисовки
	@param textScale [EN] Font scale / [RU] Масштаб шрифта
	@param textAlign [EN] ALIGN_LEFT/CENTER/RIGHT / [RU] ALIGN_LEFT/CENTER/RIGHT
	@param color [EN] RGBA text color / [RU] RGBA-цвет текста
	@param rectDraw [EN] Layout rectangle / [RU] Прямоугольник раскладки
	@param wrap [EN] True to wrap lines / [RU] true — переносить строки
	@param cursor [EN] Edit cursor index or -1 / [RU] Индекс текстового курсора или -1
	@param calcOnly [EN] True to measure without drawing / [RU] true — только измерить
	@param breaks [EN] Optional output line break positions / [RU] Необязательный список позиций переносов
	@param limit [EN] Max characters/lines limit, 0 = none / [RU] Лимит символов/строк, 0 — нет
	@return [EN] Number of characters processed / [RU] Число обработанных символов
	*/
	int					DrawText(const char *text, float textScale, int textAlign, idVec4 color, idRectangle rectDraw, bool wrap, int cursor = -1, bool calcOnly = false, idList<int> *breaks = NULL, int limit = 0 );
	/* [EN] DrawMaterialRect: draws a sized material rectangle with border/rect thickness size; used for panels/buttons with material background. [RU] DrawMaterialRect: рисует материал в прямоугольнике с толщиной рамки size; панели/кнопки с фоновым материалом. @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @param w [EN] Width / [RU] Ширина @param h [EN] Height / [RU] Высота @param size [EN] Border/rect size / [RU] Размер рамки @param mat [EN] Material / [RU] Материал @param color [EN] Tint / [RU] Цвет */
	void				DrawMaterialRect( float x, float y, float w, float h, float size, const idMaterial *mat, const idVec4 &color);
	/* [EN] DrawStretchPic: draws a texture sub-rectangle (s0,t0)-(s1,t1) stretched into (x,y,w,h); used for GUI images with UV cropping. [RU] DrawStretchPic: рисует часть текстуры (s0,t0)-(s1,t1), растянутую в (x,y,w,h); картинки GUI с обрезкой UV. @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @param w [EN] Width / [RU] Ширина @param h [EN] Height / [RU] Высота @param s0 [EN] Left U / [RU] Левая U @param t0 [EN] Top V / [RU] Верхняя V @param s1 [EN] Right U / [RU] Правая U @param t1 [EN] Bottom V / [RU] Нижняя V @param mat [EN] Material / [RU] Материал */
	void				DrawStretchPic(float x, float y, float w, float h, float s0, float t0, float s1, float t1, const idMaterial *mat);

	/* [EN] DrawMaterialRotated: draws a material rectangle rotated by angle (radians) around its center (used by arcade mini-game sprites/turret/air planes). [RU] DrawMaterialRotated: рисует материал с поворотом на angle (радианы) вокруг центра (спрайты мини-игр/турель/самолёты). @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @param w [EN] Width / [RU] Ширина @param h [EN] Height / [RU] Высота @param mat [EN] Material / [RU] Материал @param color [EN] Tint / [RU] Цвет @param scalex [EN] X UV scale / [RU] Масштаб X @param scaley [EN] Y UV scale / [RU] Масштаб Y @param angle [EN] Rotation in radians / [RU] Поворот в радианах */
	void				DrawMaterialRotated(float x, float y, float w, float h, const idMaterial *mat, const idVec4 &color, float scalex = 1.0, float scaley = 1.0, float angle = 0.0f);
	/* [EN] DrawStretchPicRotated: like DrawStretchPic but rotates the stretched texture region by angle; used for rotated images/sprites. [RU] DrawStretchPicRotated: как DrawStretchPic, но с поворотом области текстуры на angle; повёрнутые картинки/спрайты. @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @param w [EN] Width / [RU] Ширина @param h [EN] Height / [RU] Высота @param s0 [EN] U0 / [RU] U0 @param t0 [EN] V0 / [RU] V0 @param s1 [EN] U1 / [RU] U1 @param t1 [EN] V1 / [RU] V1 @param mat [EN] Material / [RU] Материал @param angle [EN] Rotation radians / [RU] Поворот в радианах */
	void				DrawStretchPicRotated(float x, float y, float w, float h, float s0, float t0, float s1, float t1, const idMaterial *mat, float angle = 0.0f);

	/* [EN] CharWidth: returns pixel advance width of one character at scale; used for cursor positions, wrapping and layout. [RU] CharWidth: возвращает ширину одного символа в пикселях при масштабе; для курсора, переносов и раскладки. @param c [EN] Character / [RU] Символ @param scale [EN] Font scale / [RU] Масштаб шрифта @return [EN] Width in pixels / [RU] Ширина в пикселях */
	int					CharWidth( const char c, float scale );
	/* [EN] TextWidth: returns pixel width of a string up to limit at scale; used to align/center labels and fit text into widgets. [RU] TextWidth: возвращает ширину строки до limit в пикселях при масштабе; выравнивание/центрирование и вписывание текста. @param text [EN] String / [RU] Строка @param scale [EN] Font scale / [RU] Масштаб @param limit [EN] Max characters, 0 = all / [RU] Лимит символов, 0 — все @return [EN] Width in pixels / [RU] Ширина в пикселях */
	int					TextWidth(const char *text, float scale, int limit);
	/* [EN] TextHeight: returns pixel height needed for a string up to limit at scale (including line breaks); used to size multiline fields. [RU] TextHeight: возвращает высоту строки до limit в пикселях при масштабе (с переносами); размер многострочных полей. @param text [EN] String / [RU] Строка @param scale [EN] Font scale / [RU] Масштаб @param limit [EN] Max characters, 0 = all / [RU] Лимит символов, 0 — все @return [EN] Height in pixels / [RU] Высота в пикселях */
	int					TextHeight(const char *text, float scale, int limit);
	/* [EN] MaxCharHeight: returns the tallest glyph height at scale; determines line height/wrapping in text widgets. [RU] MaxCharHeight: максимальная высота символа при масштабе; задаёт высоту строки/переносов в текстовых виджетах. @param scale [EN] Font scale / [RU] Масштаб @return [EN] Height in pixels / [RU] Высота в пикселях */
	int					MaxCharHeight(float scale);
	/* [EN] MaxCharWidth: returns the widest glyph width at scale; used for text layout and caret spacing. [RU] MaxCharWidth: максимальная ширина символа при масштабе; раскладка текста и шаг курсора. @param scale [EN] Font scale / [RU] Масштаб @return [EN] Width in pixels / [RU] Ширина в пикселях */
	int					MaxCharWidth(float scale);

	/* [EN] FindFont: looks up a font by name and returns its index or -1; allows GUI to switch fonts for text styles/localization. [RU] FindFont: ищет шрифт по имени и возвращает индекс или -1; позволяет GUI менять шрифт для стилей/локализации. @param name [EN] Font name / [RU] Имя шрифта @return [EN] Font index or -1 / [RU] Индекс шрифта или -1 */
	int					FindFont( const char *name );
	// [EN] SetupFonts: initializes the shared font list (fontInfoEx_t) and loads font metrics; called during UI init/reload; affects which fonts can be displayed. / [RU] SetupFonts: инициализирует общий список шрифтов (fontInfoEx_t) и загружает метрики; вызывается при init/перезагрузке UI; определяет доступные шрифты.
	void				SetupFonts();

	/* [EN] GetTextRegion: builds an idRegion describing the text layout rectangle/content for the given text/scale/start point; used for text widgets/scroll regions. Caller gets a new region describing visible text. [RU] GetTextRegion: строит idRegion с раскладкой/содержимым текста для текста/масштаба/начальной точки; используется текстовыми виджетами/областями прокрутки. Возвращает регион видимого текста. @param text [EN] Text / [RU] Текст @param textScale [EN] Scale / [RU] Масштаб @param rectDraw [EN] Layout rect / [RU] Rect раскладки @param xStart [EN] Start X / [RU] Начальный X @param yStart [EN] Start Y / [RU] Начальный Y @return [EN] Allocated text region / [RU] Выделенный регион текста */
	idRegion			*GetTextRegion(const char *text, float textScale, idRectangle rectDraw, float xStart, float yStart);

	/* [EN] SetSize: sets actual screen dimensions and updates xScale/yScale used to convert virtual 640x480 GUI coordinates to pixels; changes how large/positioned menus and HUD are on screen. [RU] SetSize: задаёт реальные размеры экрана и обновляет xScale/yScale для перевода виртуальных 640x480 в пиксели; меняет размер/положение меню и HUD на экране. @param width [EN] Screen width in pixels / [RU] Ширина экрана в пикселях @param height [EN] Screen height in pixels / [RU] Высота экрана в пикселях */
	void				SetSize(float width, float height);

	/* [EN] GetScrollBarImage: returns material for a scrollbar piece index (SCROLLBAR_HBACK/VBACK/THUMB/RIGHT/LEFT/UP/DOWN); used to draw list/slider scrollbars. [RU] GetScrollBarImage: возвращает материал части полосы прокрутки (SCROLLBAR_HBACK/VBACK/THUMB/RIGHT/LEFT/UP/DOWN); для отрисовки прокрутки списков/слайдеров. @param index [EN] Scrollbar part index / [RU] Индекс части прокрутки @return [EN] Material pointer / [RU] Указатель на материал */
	const idMaterial	*GetScrollBarImage(int index);

	/* [EN] DrawCursor: draws the mouse cursor image at the coordinates pointed to by x/y using size; visual cursor only. [RU] DrawCursor: рисует изображение курсора мыши по координатам x/y с размером size; только визуальный курсор. @param x [EN] Pointer to cursor X / [RU] Указатель на X курсора @param y [EN] Pointer to cursor Y / [RU] Указатель на Y курсора @param size [EN] Cursor size / [RU] Размер курсора */
	void				DrawCursor(float *x, float *y, float size);
	/* [EN] SetCursor: selects cursor shape by index (CURSOR_ARROW or CURSOR_HAND); changes pointer appearance over clickable UI. [RU] SetCursor: выбирает форму курсора по индексу (CURSOR_ARROW/CURSOR_HAND); меняет вид указателя над кликабельными элементами. @param n [EN] Cursor index / [RU] Индекс курсора */
	void				SetCursor(int n);

	/* [EN] AdjustCoords: converts virtual GUI coordinates x,y,w,h in place to real screen pixels using current scale; affects placement/size on different resolutions. [RU] AdjustCoords: переводит виртуальные координаты x,y,w,h на месте в реальные пиксели экрана по масштабу; положение/размер при разных разрешениях. @param x [EN] Pointer to X / [RU] Указатель на X @param y [EN] Pointer to Y / [RU] Указатель на Y @param w [EN] Pointer to width / [RU] Указатель на ширину @param h [EN] Pointer to height / [RU] Указатель на высоту */
	void				AdjustCoords(float *x, float *y, float *w, float *h);
	/* [EN] ClippedCoords: clips x,y,w,h against active clip rectangles and returns true if the rectangle is completely clipped away; prevents drawing off-screen UI parts. [RU] ClippedCoords: обрезает x,y,w,h активными областями обрезки и возвращает true, если прямоугольник полностью скрыт; не даёт рисовать за пределами видимой области UI. @param x [EN] X pointer / [RU] Указатель X @param y [EN] Y pointer / [RU] Указатель Y @param w [EN] Width pointer / [RU] Указатель ширины @param h [EN] Height pointer / [RU] Указатель высоты @return [EN] True if fully clipped (nothing to draw) / [RU] true, если полностью обрезан (рисовать нечего) */
	bool				ClippedCoords(float *x, float *y, float *w, float *h);
	/* [EN] ClippedCoords: same as above but also adjusts texture coordinates s1,t1,s2,t2 for the clipped part of a stretched image; used when drawing partially visible textured widgets. [RU] ClippedCoords: то же, но дополнительно корректирует текстурные координаты s1,t1,s2,t2 для обрезанной части растянутого изображения; частично видимые текстурные виджеты. @param x [EN] X pointer / [RU] Указатель X @param y [EN] Y pointer / [RU] Указатель Y @param w [EN] Width pointer / [RU] Указатель ширины @param h [EN] Height pointer / [RU] Указатель высоты @param s1 [EN] Left U pointer / [RU] Указатель U0 @param t1 [EN] Top V pointer / [RU] Указатель V0 @param s2 [EN] Right U pointer / [RU] Указатель U1 @param t2 [EN] Bottom V pointer / [RU] Указатель V1 @return [EN] True if fully clipped / [RU] true, если полностью обрезан */
	bool				ClippedCoords(float *x, float *y, float *w, float *h, float *s1, float *t1, float *s2, float *t2);

	/* [EN] PushClipRect(x,y,w,h): pushes a new clipping rectangle (in virtual coords) onto the clip stack so subsequent drawing is limited to it; used by scroll areas/lists. [RU] PushClipRect(x,y,w,h): добавляет новую область обрезки в стек, ограничивая последующую отрисовку; области прокрутки/списки. @param x [EN] Left X / [RU] X @param y [EN] Top Y / [RU] Y @param w [EN] Width / [RU] Ширина @param h [EN] Height / [RU] Высота */
	void				PushClipRect(float x, float y, float w, float h);
	/* [EN] PushClipRect(rect): pushes a clipping rectangle given as idRectangle onto the clip stack; same effect as coordinate overload. [RU] PushClipRect(rect): добавляет прямоугольник обрезки idRectangle в стек; тот же эффект, что у перегрузки с координатами. @param r [EN] Clip rectangle / [RU] Прямоугольник обрезки */
	void				PushClipRect(idRectangle r);
	// [EN] PopClipRect: removes the most recent clipping rectangle from the stack, restoring the previous clip area; affects visible widget regions. / [RU] PopClipRect: убирает последний прямоугольник обрезки из стека, возвращая предыдущую область; влияет на видимые области виджетов.
	void				PopClipRect();

	/* [EN] EnableClipping: turns clipping rectangles on/off; disabling draws outside clip areas (used for debugging/global UI). [RU] EnableClipping: включает/выключает обрезку; при выключении рисуется и вне областей обрезки (отладка/глобальный UI). @param b [EN] True to enable clipping / [RU] true — включить обрезку */
	void				EnableClipping(bool b) { enableClipping = b; };
	/* [EN] SetFont: selects the font index used by subsequent text drawing; changes appearance/readability of UI text. [RU] SetFont: выбирает индекс шрифта для последующей отрисовки; меняет вид/читаемость текста UI. @param num [EN] Font index / [RU] Индекс шрифта */
	void				SetFont( int num );

	/* [EN] SetOverStrike: sets insert/overwrite mode for text fields (caret overwrites next char instead of inserting); affects how players type in edit/console fields. [RU] SetOverStrike: задаёт режим вставки/замены для текстовых полей (курсор заменяет символ, а не вставляет); влияет на ввод в поля/консоль. @param b [EN] True for overstrike mode / [RU] true — режим замены */
	void				SetOverStrike(bool b) { overStrikeMode = b; }

	// [EN] GetOverStrike: returns current insert/overwrite mode of text fields; used by edit boxes while typing. / [RU] GetOverStrike: возвращает текущий режим замены/вставки текстовых полей; используется полями ввода при наборе.
	bool				GetOverStrike() { return overStrikeMode; }

	/* [EN] DrawEditCursor: draws the blinking caret at (x,y) for the given font scale inside an edit field; shows where the player types. [RU] DrawEditCursor: рисует мигающий текстовый курсор в (x,y) для масштаба шрифта в поле ввода; показывает место набора. @param x [EN] Caret X / [RU] X курсора @param y [EN] Caret Y / [RU] Y курсора @param scale [EN] Font scale / [RU] Масштаб шрифта */
	void				DrawEditCursor(float x, float y, float scale);

	// [EN] Cursor shape IDs: ARROW (default pointer), HAND (clickable link/button), COUNT (number of shapes). / [RU] Идентификаторы формы курсора: ARROW (обычный указатель), HAND (кликабельная ссылка/кнопка), COUNT (число форм).
	enum {
		CURSOR_ARROW,
		CURSOR_HAND,
		CURSOR_COUNT
	};

	// [EN] Text alignment IDs for DrawText: LEFT, CENTER, RIGHT within the draw rectangle. / [RU] Выравнивание текста для DrawText: LEFT, CENTER, RIGHT внутри прямоугольника.
	enum {
		ALIGN_LEFT,
		ALIGN_CENTER,
		ALIGN_RIGHT
	};

	// [EN] Scrollbar image IDs: horizontal/vertical background, thumb, right/left/up/down buttons, COUNT; select pieces drawn by scrollbar widgets. / [RU] Идентификаторы картинок полос прокрутки: горизонтальный/вертикальный фон, бегунок, кнопки вправо/влево/вверх/вниз, COUNT; выбирают части для отрисовки прокрутки.
	enum {
		SCROLLBAR_HBACK,
		SCROLLBAR_VBACK,
		SCROLLBAR_THUMB,
		SCROLLBAR_RIGHT,
		SCROLLBAR_LEFT,
		SCROLLBAR_UP,
		SCROLLBAR_DOWN,
		SCROLLBAR_COUNT
	};

	// [EN] Shared RGBA color constants for UI (purple/orange/yellow/green/blue/red/white/black and transparent none); widgets reuse them for tints/text. / [RU] Общие константы RGBA-цветов UI (фиолетовый/оранжевый/жёлтый/зелёный/синий/красный/белый/чёрный и прозрачный none); виджеты используют их для текста/подсветки.
	static idVec4 colorPurple;
	static idVec4 colorOrange;
	static idVec4 colorYellow;
	static idVec4 colorGreen;
	static idVec4 colorBlue;
	static idVec4 colorRed;
	static idVec4 colorWhite;
	static idVec4 colorBlack;
	static idVec4 colorNone;

private:
	/* [EN] Low-level single-line text renderer: draws a string at (x,y) with scale/color, adjust/limit/style and optional edit cursor; returns characters drawn. Used internally by public DrawText. [RU] Низкоуровневый рендер одной строки: рисует строку в (x,y) с масштабом/цветом, adjust/limit/style и курсором; возвращает число нарисованных символов. Внутренний для публичного DrawText. @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @param scale [EN] Scale / [RU] Масштаб @param color [EN] Color / [RU] Цвет @param text [EN] Text / [RU] Текст @param adjust [EN] Extra spacing adjustment / [RU] Доп. поправка шага @param limit [EN] Char limit / [RU] Лимит символов @param style [EN] Style flags / [RU] Флаги стиля @param cursor [EN] Cursor index / [RU] Индекс курсора @return [EN] Characters drawn / [RU] Число нарисованных символов */
	int					DrawText(float x, float y, float scale, idVec4 color, const char *text, float adjust, int limit, int style, int cursor = -1);
	/* [EN] PaintChar: draws one glyph quad from the font atlas at (x,y,width,height) with UV and material; lowest-level text pixel rendering. [RU] PaintChar: рисует один глиф из атласа шрифта в (x,y,width,height) с UV и материалом; самый низкий уровень отрисовки текста. @param x [EN] X / [RU] X @param y [EN] Y / [RU] Y @param width [EN] Width / [RU] Ширина @param height [EN] Height / [RU] Высота @param scale [EN] Scale / [RU] Масштаб @param s [EN] U0 / [RU] U0 @param t [EN] V0 / [RU] V0 @param s2 [EN] U1 / [RU] U1 @param t2 [EN] V1 / [RU] V1 @param hShader [EN] Font material / [RU] Материал шрифта */
	void				PaintChar(float x,float y,float width,float height,float scale,float	s,float	t,float	s2,float t2,const idMaterial *hShader);
	/* [EN] SetFontByScale: picks activeFont/useFont and glyph metrics for a text scale; ensures correct font resolution and readable text. [RU] SetFontByScale: выбирает activeFont/useFont и метрики глифов под масштаб; обеспечивает правильное разрешение шрифта и читаемый текст. @param scale [EN] Text scale / [RU] Масштаб текста */
	void				SetFontByScale( float scale );
	// [EN] Clear: internal reset of font/scale/clip state; called from Init/Shutdown to start from a clean drawing context. / [RU] Clear: внутренний сброс шрифта/масштаба/обрезки; вызывается в Init/Shutdown для чистого контекста.
	void				Clear( void );

	// [EN] Material pointers for cursor shapes (arrow/hand), loaded by Init; drawn by DrawCursor. / [RU] Указатели материалов форм курсора (стрелка/рука), загружаются в Init и рисуются в DrawCursor.
	const idMaterial	*cursorImages[CURSOR_COUNT];
	// [EN] Material pointers for scrollbar pieces (horizontal/vertical background, thumb, arrows), loaded by Init; used in scrollbars. / [RU] Указатели материалов частей полос прокрутки (фон, бегунок, стрелки), загружаются в Init и используются в скроллбарах.
	const idMaterial	*scrollBarImages[SCROLLBAR_COUNT];
	// [EN] 1x1 white material used to draw solid color rectangles (DrawFilledRect/DrawRect) without separate texture assets. / [RU] Белый материал 1x1 для рисования залитых прямоугольников (DrawFilledRect/DrawRect) без отдельных текстур.
	const idMaterial	*whiteImage;
	// [EN] Currently active font set (all glyphs/sizes for the selected font); selected by SetFontByScale and SetupFonts. / [RU] Текущий активный набор шрифта (глифы/размеры выбранного шрифта); выбирается в SetFontByScale/SetupFonts.
	fontInfoEx_t		*activeFont;
	// [EN] Pointer to the exact font size/metrics being used for the current text scale; drives glyph widths/heights. / [RU] Указатель на конкретный размер/метрики шрифта для текущего масштаба; от него зависят ширина/высота глифов.
	fontInfo_t			*useFont;
	// [EN] Name of the loaded font family; used for font selection/reload and localization. / [RU] Имя загруженного семейства шрифтов; для выбора/перезагрузки шрифта и локализации.
	idStr				fontName;
	// [EN] Horizontal scale factor from virtual 640-wide GUI coordinates to actual screen pixels; affects all UI width/position. / [RU] Горизонтальный коэффициент из виртуальных 640 координат GUI в реальные пиксели; влияет на ширину/позицию всего UI.
	float				xScale;
	// [EN] Vertical scale factor from virtual 480-high GUI coordinates to actual screen pixels; affects all UI height/position. / [RU] Вертикальный коэффициент из виртуальных 480 координат GUI в реальные пиксели; влияет на высоту/позицию всего UI.
	float				yScale;

	// [EN] Actual screen/video height in pixels used for scaling and clipping (set by SetSize/Init). / [RU] Реальная высота экрана в пикселях для масштабирования/обрезки (задаётся в SetSize/Init).
	float				vidHeight;
	// [EN] Actual screen/video width in pixels used for scaling and clipping (set by SetSize/Init). / [RU] Реальная ширина экрана в пикселях для масштабирования/обрезки (задаётся в SetSize/Init).
	float				vidWidth;

	// [EN] Current cursor shape index (CURSOR_ARROW=0, CURSOR_HAND=1), set by SetCursor and used by DrawCursor. / [RU] Текущий индекс формы курсора (CURSOR_ARROW=0, CURSOR_HAND=1); задаётся SetCursor и используется DrawCursor.
	int					cursor;

	// [EN] Stack of clip rectangles (in screen/virtual coordinates); PushClipRect adds, PopClipRect removes, drawing is limited to the top rect when clipping enabled. / [RU] Стек прямоугольников обрезки; PushClipRect добавляет, PopClipRect убирает; при включённой обрезке рисование ограничено верхним прямоугольником.
	idList<idRectangle>	clipRects;

	// [EN] Shared static list of loaded font sets; all device contexts use the same font cache to save memory/texture uploads. / [RU] Общий статический список загруженных наборов шрифтов; все контексты используют один кэш шрифтов для экономии памяти/текстур.
	static idList<fontInfoEx_t> fonts;
	// [EN] Current font language/locale string used to choose localized fonts (e.g. Cyrillic glyph sets); affects text appearance for language. / [RU] Текущая строка языка/локали шрифта для выбора локализованных шрифтов (например, кириллицы); влияет на вид текста.
	idStr fontLang;

	// [EN] Global clipping enable flag (toggled by EnableClipping); when false, clipRects are ignored. / [RU] Глобальный флаг обрезки (EnableClipping); при false clipRects игнорируются.
	bool				enableClipping;

	// [EN] True when text fields are in overwrite/overstrike mode instead of insert mode; affects typing in edit boxes/console. / [RU] true, когда текстовые поля в режиме замены, а не вставки; влияет на набор в полях ввода/консоли.
	bool				overStrikeMode;

	// [EN] Current transform matrix (rotation/scale) applied to 2D drawing; set by SetTransformInfo. / [RU] Текущая матрица преобразования (поворот/масштаб) для 2D-отрисовки; задаётся SetTransformInfo.
	idMat3				mat;
	// [EN] Current translation offset paired with mat for 2D drawing transforms; set by SetTransformInfo. / [RU] Текущий перенос, связанный с mat для 2D-преобразований; задаётся SetTransformInfo.
	idVec3				origin;
	// [EN] True after Init() succeeded; callers check it before drawing/using fonts. / [RU] true после успешного Init(); проверяется перед отрисовкой/использованием шрифтов.
	bool				initialized;

	// [EN] True when current font/locale uses a multibyte character set (e.g. Asian languages); affects glyph decoding/advance. / [RU] true, когда текущий шрифт/локаль использует многобайтовую кодировку (например, азиатские языки); влияет на декодирование/шаг глифов.
	bool				mbcs;
};

// [EN] End of device context header include guard. / [RU] Конец стража включения заголовка контекста устройства.
#endif /* !__DEVICECONTEXT_H__ */
