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
[EN] File overview (SimpleWindow.cpp): implementation of idSimpleWindow, the
     renderable copy of an idWindow's visual state (rects, colors, material,
     text, rotation/shear, font, borders, shadow). It draws the widget and its
     background/border/text, computes client/text rectangles, handles cinematic
     backgrounds and saves/restores all fields. It renders menus/HUD widgets and
     does not affect gameplay logic except through what the player sees/reads.
[RU] Обзор файла (SimpleWindow.cpp): реализация idSimpleWindow — отрисовываемой
     копии визуального состояния idWindow (прямоугольники, цвета, материал, текст,
     поворот/сдвиг, шрифт, рамки, тень). Рисует виджет, фон/рамку/текст, считает
     клиентский/текстовый прямоугольники, ведёт кинематографический фон и сохраняет
     поля. Рисует виджеты меню/HUD и не влияет на игровую логику, кроме восприятия.
=============================================================================
*/
// [EN] Include precompiled engine headers. / [RU] Подключение предкомпилированных заголовков движка.
#include "../idlib/precompiled.h"
#pragma hdrstop

// [EN] Include device context for drawing primitives/text/materials. / [RU] Подключение контекста устройства для отрисовки примитивов/текста/материалов.
#include "DeviceContext.h"
// [EN] Include idWindow declaration (source of copied fields). / [RU] Подключение объявления idWindow (источник копируемых полей).
#include "Window.h"
// [EN] Include local user interface for GUI time/state. / [RU] Подключение локального интерфейса для времени/состояния GUI.
#include "UserInterfaceLocal.h"
// [EN] Include this class declaration. / [RU] Подключение объявления этого класса.
#include "SimpleWindow.h"


/*
====================
idSimpleWindow::idSimpleWindow
[EN] Copy constructor from idWindow: snapshots the window's layout, colors,
     material/background name, text, flags, font/alignment, rotation/shear,
     cursor flag and parent pointer; resolves background material and registers
     animated idWinVars with the parent. Builds the drawable state for the widget.
[RU] Копирующий конструктор из idWindow: снимает копию компоновки, цветов,
     материала/фона, текста, флагов, шрифта/выравнивания, поворота/сдвига, флага
     курсора и родителя; находит фоновый материал и регистрирует обновляемые
     idWinVar у родителя. Создаёт отрисовываемое состояние виджета.
@param win [EN] Source idWindow / [RU] Исходное окно idWindow
====================
*/
idSimpleWindow::idSimpleWindow(idWindow *win) {
	// [EN] Copy owning GUI pointer from source window. / [RU] Скопировать указатель GUI-владельца.
	gui = win->GetGui();
	// [EN] Copy device context used for drawing. / [RU] Скопировать контекст устройства для отрисовки.
	dc = win->dc;
	// [EN] Copy overall draw rectangle. / [RU] Скопировать общий прямоугольник отрисовки.
	drawRect = win->drawRect;
	// [EN] Copy client area rectangle. / [RU] Скопировать клиентский прямоугольник.
	clientRect = win->clientRect;
	// [EN] Copy text layout rectangle. / [RU] Скопировать прямоугольник текста.
	textRect = win->textRect;
	// [EN] Copy window origin (used for rotation around center). / [RU] Скопировать origin окна (центр вращения).
	origin = win->origin;
	// [EN] Copy font index. / [RU] Скопировать номер шрифта.
	fontNum = win->fontNum;
	// [EN] Copy window name string. / [RU] Скопировать имя окна.
	name = win->name;
	// [EN] Copy material horizontal/vertical scale factors. / [RU] Скопировать масштабы материала по X/Y.
	matScalex = win->matScalex;
	matScaley = win->matScaley;
	// [EN] Copy border thickness. / [RU] Скопировать толщину рамки.
	borderSize = win->borderSize;
	// [EN] Copy text alignment mode. / [RU] Скопировать выравнивание текста.
	textAlign = win->textAlign;
	// [EN] Copy text X/Y offsets. / [RU] Скопировать текстовые смещения X/Y.
	textAlignx = win->textAlignx;
	textAligny = win->textAligny;
	// [EN] Copy background material pointer. / [RU] Скопировать указатель фонового материала.
	background = win->background;
	// [EN] Copy window flags (border/clip/rotate/etc.). / [RU] Скопировать флаги окна (рамка/обрезка/поворот и т.п.).
	flags = win->flags;
	// [EN] Copy text shadow offset. / [RU] Скопировать смещение тени текста.
	textShadow = win->textShadow;

	// [EN] Copy visible flag (whether widget is drawn). / [RU] Скопировать флаг видимости.
	visible = win->visible;
	// [EN] Copy text string variable. / [RU] Скопировать переменную текста.
	text = win->text;
	// [EN] Copy display rectangle variable. / [RU] Скопировать переменную прямоугольника.
	rect = win->rect;
	// [EN] Copy background color variable. / [RU] Скопировать переменную цвета фона.
	backColor = win->backColor;
	// [EN] Copy material color variable. / [RU] Скопировать переменную цвета материала.
	matColor = win->matColor;
	// [EN] Copy foreground/text color variable. / [RU] Скопировать переменную цвета текста.
	foreColor = win->foreColor;
	// [EN] Copy border color variable. / [RU] Скопировать переменную цвета рамки.
	borderColor = win->borderColor;
	// [EN] Copy text scale variable. / [RU] Скопировать переменную масштаба текста.
	textScale = win->textScale;
	// [EN] Copy rotation angle variable. / [RU] Скопировать переменную угла поворота.
	rotate = win->rotate;
	// [EN] Copy shear vector variable. / [RU] Скопировать переменную сдвига.
	shear = win->shear;
	// [EN] Copy background material name variable. / [RU] Скопировать переменную имени фона.
	backGroundName = win->backGroundName;
	// [EN] If background name is set, resolve material and configure GUI sort/resource tracking. / [RU] Если имя фона задано, найти материал и настроить GUI-сортировку/учёт ресурсов.
	if (backGroundName.Length()) {
		// [EN] Find background material by name in material manager. / [RU] Найти фоновый материал по имени.
		background = declManager->FindMaterial(backGroundName);
		// [EN] Sort background material as GUI so it draws above world layers. / [RU] Отсортировать фон как GUI (поверх мировых слоёв).
		background->SetSort( SS_GUI );
		// [EN] Mark material classification for resource tracking. / [RU] Пометить классификацию материала для учёта ресурсов.
		background->SetImageClassifications( 1 );	// just for resource tracking
	}
	// [EN] Link background variable to resolved material pointer. / [RU] Связать переменную фона с указателем материала.
	backGroundName.SetMaterialPtr(&background);

	// [EN] Existing section comment: added parent pointer copy below. / [RU] Существующий комментарий: ниже копируется указатель на родителя.
//
//  added parent
	// [EN] Store parent window pointer for relative positioning/updates. / [RU] Сохранить указатель родительского окна для позиционирования/обновлений.
	mParent = win->GetParent();
//

	// [EN] Copy hide-cursor flag (whether cursor hidden over widget). / [RU] Скопировать флаг скрытия курсора над виджетом.
	hideCursor = win->hideCursor;

	// [EN] Local parent pointer used to register animated variables. / [RU] Локальный указатель родителя для регистрации анимируемых переменных.
	idWindow *parent = win->GetParent();
	// [EN] If a parent exists, add all variables needing dynamic updates to its update list. / [RU] Если есть родитель, добавить все обновляемые переменные в его список.
	if (parent) {
	// [EN] Register text variable with parent if it needs updates. / [RU] Зарегистрировать переменную текста у родителя при необходимости обновления.
		if (text.NeedsUpdate()) {
			parent->AddUpdateVar(&text);
		}
	// [EN] Register visibility variable with parent if dynamic. / [RU] Зарегистрировать переменную видимости у родителя.
		if (visible.NeedsUpdate()) {
			parent->AddUpdateVar(&visible);
		}
	// [EN] Register rect variable with parent if dynamic. / [RU] Зарегистрировать переменную rect у родителя.
		if (rect.NeedsUpdate()) {
			parent->AddUpdateVar(&rect);
		}
	// [EN] Register background color variable if dynamic. / [RU] Зарегистрировать цвет фона.
		if (backColor.NeedsUpdate()) {
			parent->AddUpdateVar(&backColor);
		}
	// [EN] Register material color variable if dynamic. / [RU] Зарегистрировать цвет материала.
		if (matColor.NeedsUpdate()) {
			parent->AddUpdateVar(&matColor);
		}
	// [EN] Register foreground color variable if dynamic. / [RU] Зарегистрировать цвет текста.
		if (foreColor.NeedsUpdate()) {
			parent->AddUpdateVar(&foreColor);
		}
	// [EN] Register border color variable if dynamic. / [RU] Зарегистрировать цвет рамки.
		if (borderColor.NeedsUpdate()) {
			parent->AddUpdateVar(&borderColor);
		}
	// [EN] Register text scale variable if dynamic. / [RU] Зарегистрировать масштаб текста.
		if (textScale.NeedsUpdate()) {
			parent->AddUpdateVar(&textScale);
		}
	// [EN] Register rotation angle variable if dynamic. / [RU] Зарегистрировать угол поворота.
		if (rotate.NeedsUpdate()) {
			parent->AddUpdateVar(&rotate);
		}
	// [EN] Register shear variable if dynamic. / [RU] Зарегистрировать сдвиг.
		if (shear.NeedsUpdate()) {
			parent->AddUpdateVar(&shear);
		}
	// [EN] Register background name/material variable if dynamic. / [RU] Зарегистрировать имя/материал фона.
		if (backGroundName.NeedsUpdate()) {
			parent->AddUpdateVar(&backGroundName);
		}
	}
}

/* [EN] idSimpleWindow::~idSimpleWindow: empty destructor; all members are values/ids and owned by source window or GUI. [RU] idSimpleWindow::~idSimpleWindow: пустой деструктор; поля — значения/ссылки, принадлежащие окну/GUI. */
idSimpleWindow::~idSimpleWindow() {

}

	// [EN] Entry: optional background cinematic update. / [RU] Вход: необязательное обновление кинематографического фона.
void idSimpleWindow::StateChanged( bool redraw ) {
	// [EN] If redraw requested and background has cinematic length, update its playback time. / [RU] Если нужен redraw и у фона есть кинематографическая длина, обновить время.
	if ( redraw && background && background->CinematicLength() ) {
		background->UpdateCinematic( gui->GetTime() );
	}
}

	// [EN] Entry: compute and apply rotation/shear transform. / [RU] Вход: вычисление/применение поворота/сдвига.
void idSimpleWindow::SetupTransforms(float x, float y) {
	// [EN] Static reusable matrix/vector temporaries to avoid reallocation each frame. / [RU] Статические временные матрица/вектор для избежания переаллокаций.
	static idMat3 trans;
	static idVec3 org;

	// [EN] Start with identity matrix (no transform). / [RU] Начать с единичной матрицы (без преобразования).
	trans.Identity();
	// [EN] Set origin offset by origin position plus extra x/y. / [RU] Задать начало в позиции origin с доп. x/y.
	org.Set( origin.x + x, origin.y + y, 0 );
	// [EN] If rotation angle nonzero, build rotation around Z axis at origin. / [RU] Если угол поворота ненулевой, построить поворот вокруг оси Z в origin.
	if ( rotate ) {
	// [EN] Static rotation/axis temporaries for rotation matrix. / [RU] Статические временные rotation/axis для матрицы поворота.
		static idRotation rot;
		static idVec3 vec( 0, 0, 1 );
		rot.Set( org, vec, rotate );
	// [EN] Convert rotation to 3x3 matrix. / [RU] Преобразовать поворот в матрицу 3×3.
		trans = rot.ToMat3();
	}

	// [EN] Static shear matrix; start from identity. / [RU] Статическая матрица сдвига; начать с единичной.
	static idMat3 smat;
	smat.Identity();
	// [EN] If shear x/y is set, apply shear components to matrix and multiply into transform. / [RU] Если задан сдвиг x/y, внести компоненты и умножить на преобразование.
	if (shear.x() || shear.y()) {
		smat[0][1] = shear.x();
		smat[1][0] = shear.y();
		trans *= smat;
	}

	// [EN] Only push transform to device context if it is non-identity (save overhead for normal widgets). / [RU] Передавать преобразование контексту только если оно не единичное.
	if ( !trans.IsIdentity() ) {
		dc->SetTransformInfo( org, trans );
	}
}

	// [EN] Entry: draw solid background and material. / [RU] Вход: отрисовка заливки и материала.
void idSimpleWindow::DrawBackground(const idRectangle &drawRect) {
	// [EN] Filled background rectangle if alpha > 0. / [RU] Заливка фона при alpha > 0.
	if (backColor.w() > 0) {
		dc->DrawFilledRect(drawRect.x, drawRect.y, drawRect.w, drawRect.h, backColor);
	}

	// [EN] If background material exists and tint alpha > 0, draw it scaled. / [RU] Если есть фоновый материал и alpha > 0, нарисовать с масштабом.
	if (background) {
		if (matColor.w() > 0) {
	// [EN] Local material UV scale factors for drawing. / [RU] Локальные коэффициенты масштаба UV материала.
			float scalex, scaley;
	// [EN] WIN_NATURALMAT: scale material to fit its image size in rectangle; else use matScalex/y. / [RU] WIN_NATURALMAT: масштаб под размер картинки; иначе matScalex/y.
			if ( flags & WIN_NATURALMAT ) {
				scalex = drawRect.w / background->GetImageWidth();
				scaley = drawRect.h / background->GetImageHeight();
			} else {
				scalex = matScalex;
				scaley = matScaley;
			}
	// [EN] Draw background material with tint and scale. / [RU] Нарисовать фоновый материал с цветом и масштабом.
			dc->DrawMaterial(drawRect.x, drawRect.y, drawRect.w, drawRect.h, background, matColor, scalex, scaley);
		}
	}
}

	// [EN] Entry: draw border if enabled. / [RU] Вход: отрисовка рамки при включении.
void idSimpleWindow::DrawBorderAndCaption(const idRectangle &drawRect) {
	// [EN] Check border flag. / [RU] Проверить флаг рамки.
	if (flags & WIN_BORDER) {
	// [EN] If border thickness nonzero, draw rectangle outline. / [RU] При ненулевой толщине нарисовать контур.
		if (borderSize) {
			dc->DrawRect(drawRect.x, drawRect.y, drawRect.w, drawRect.h, borderSize, borderColor);
		}
	}
}

	// [EN] Entry: calculate all rectangles and origin. / [RU] Вход: расчёт прямоугольников и origin.
void idSimpleWindow::CalcClientRect(float xofs, float yofs) {

	// [EN] Start drawRect from base rect. / [RU] Начать drawRect с базового rect.
	drawRect = rect;

	// [EN] WIN_INVERTRECT: invert rectangle position relative to width/height (original quirk). / [RU] WIN_INVERTRECT: инвертировать позицию относительно ширины/высоты (особенность оригинала).
	if ( flags & WIN_INVERTRECT ) {
		drawRect.x = rect.x() - rect.w();
		drawRect.y = rect.y() - rect.h();
	}

	// [EN] Apply parent X/Y offsets. / [RU] Применить смещения родителя X/Y.
	drawRect.x += xofs;
	drawRect.y += yofs;

	// [EN] Client rect initially equals drawRect; if rect has positive size, inset for border/text. / [RU] clientRect изначально = drawRect; при положительном размере учесть рамку/текст.
	clientRect = drawRect;
	if (rect.h() > 0.0 && rect.w() > 0.0) {

	// [EN] If bordered, shrink client rect by borderSize on each side. / [RU] При рамке уменьшить клиентский rect на borderSize.
		if (flags & WIN_BORDER && borderSize != 0.0) {
			clientRect.x += borderSize;
			clientRect.y += borderSize;
			clientRect.w -= borderSize;
			clientRect.h -= borderSize;
		}

	// [EN] Start text rect from client rect. / [RU] Начать текстовый rect с клиентского.
		textRect = clientRect;
	// [EN] Inset text rect by 2px padding on all sides and apply text alignment offsets. / [RU] Отступить textRect на 2px и применить смещения выравнивания.
		textRect.x += 2.0;
	 	textRect.w -= 2.0;
		textRect.y += 2.0;
		textRect.h -= 2.0;
		textRect.x += textAlignx;
		textRect.y += textAligny;

	}
	// [EN] Origin is center of base rect; used as rotation pivot in SetupTransforms. / [RU] Origin — центр rect; используется как центр вращения в SetupTransforms.
	origin.Set( rect.x() + ( rect.w() / 2 ), rect.y() + ( rect.h() / 2 ) );

}


	// [EN] Entry: draw widget. / [RU] Вход: отрисовка виджета.
void idSimpleWindow::Redraw(float x, float y) {

	// [EN] Invisible widgets draw nothing. / [RU] Невидимые виджеты ничего не рисуют.
	if (!visible) {
		return;
	}

	// [EN] Recalculate rectangles before drawing (at local 0,0). / [RU] Пересчитать прямоугольники (при 0,0).
	CalcClientRect(0, 0);
	// [EN] Select widget font in device context. / [RU] Выбрать шрифт виджета в контексте.
	dc->SetFont(fontNum);
	// [EN] Offset layout rectangles by parent x/y for transformed rendering. / [RU] Сместить прямоугольники на x/y родителя.
	drawRect.Offset(x, y);
	clientRect.Offset(x, y);
	textRect.Offset(x, y);
	// [EN] Apply rotation/shear transform for this offset. / [RU] Применить поворот/сдвиг для смещения.
	SetupTransforms(x, y);
	// [EN] WIN_NOCLIP: disable clipping for this widget (draw outside clip rects). / [RU] WIN_NOCLIP: отключить обрезку для виджета.
	if ( flags & WIN_NOCLIP ) {
		dc->EnableClipping( false );
	}
	// [EN] Draw background fill/material and border. / [RU] Нарисовать фон и рамку.
	DrawBackground(drawRect);
	DrawBorderAndCaption(drawRect);
	// [EN] Optional text shadow pass: draw black shadow offset by textShadow behind main text. / [RU] Необязательная тень: чёрный текст со смещением под основным.
	if ( textShadow ) {
		// [EN] Copy display text for shadow and remove color escape codes. / [RU] Копия текста для тени с удалением цветовых кодов.
		idStr shadowText = text;
		// [EN] Copy text rectangle for shadow layout. / [RU] Копия текстового прямоугольника для тени.
		idRectangle shadowRect = textRect;

		shadowText.RemoveColors();
		// [EN] Offset shadow rectangle by textShadow pixels in X/Y. / [RU] Сместить прямоугольник тени на textShadow.
		shadowRect.x += textShadow;
		shadowRect.y += textShadow;

		// [EN] Draw shadow text in black; wrap unless WIN_NOWRAP is set. / [RU] Нарисовать чёрную тень; переносить, если не WIN_NOWRAP.
		dc->DrawText( shadowText, textScale, textAlign, colorBlack, shadowRect, !( flags & WIN_NOWRAP ), -1 );
	}
	// [EN] Draw main widget text with foreground color, scale/alignment and wrapping flag. / [RU] Нарисовать основной текст виджета с цветом/масштабом/выравниванием и переносом.
	dc->DrawText(text, textScale, textAlign, foreColor, textRect, !( flags & WIN_NOWRAP ), -1);
	// [EN] Restore identity transform in device context. / [RU] Вернуть единичное преобразование контексту.
	dc->SetTransformInfo(vec3_origin, mat3_identity);
	// [EN] Re-enable clipping if it was disabled by WIN_NOCLIP. / [RU] Вернуть обрезку, если отключали из-за WIN_NOCLIP.
	if ( flags & WIN_NOCLIP ) {
		dc->EnableClipping( true );
	}
	// [EN] Undo parent x/y offsets on all rectangles after drawing. / [RU] Снять смещения x/y со всех прямоугольников после отрисовки.
	drawRect.Offset(-x, -y);
	clientRect.Offset(-x, -y);
	textRect.Offset(-x, -y);
}

	// [EN] Entry: map idWinVar pointer to member offset. / [RU] Вход: сопоставление указателя idWinVar со смещением поля.
int idSimpleWindow::GetWinVarOffset( idWinVar *wv, drawWin_t* owner) {
	// [EN] Return offset (-1 if variable not owned by simple window). / [RU] Вернуть смещение (-1 если переменная не принадлежит окну).
	int ret = -1;

	if ( wv == &rect ) {
		ret = (int)&( ( idSimpleWindow * ) 0 )->rect;
	}

	if ( wv == &backColor ) {
		ret = (int)&( ( idSimpleWindow * ) 0 )->backColor;
	}

	if ( wv == &matColor ) {
		ret = (int)&( ( idSimpleWindow * ) 0 )->matColor;
	}

	if ( wv == &foreColor ) {
		ret = (int)&( ( idSimpleWindow * ) 0 )->foreColor;
	}

	if ( wv == &borderColor ) {
		ret = (int)&( ( idSimpleWindow * ) 0 )->borderColor;
	}

	if ( wv == &textScale ) {
		ret = (int)&( ( idSimpleWindow * ) 0 )->textScale;
	}

	if ( wv == &rotate ) {
		ret = (int)&( ( idSimpleWindow * ) 0 )->rotate;
	}

	// [EN] If variable matched, record this simple window as owner and return offset. / [RU] Если переменная найдена, записать владельца и вернуть смещение.
	if ( ret != -1 ) {
		owner->simp = this;
	}
	return ret;
}

	// [EN] Entry: find variable member by case-insensitive name. / [RU] Вход: поиск переменной по имени без учёта регистра.
idWinVar *idSimpleWindow::GetWinVarByName(const char *_name) {
	// [EN] Result variable pointer, NULL if unknown. / [RU] Результирующий указатель переменной, NULL если неизвестна.
	idWinVar *retVar = NULL;
	// [EN] "background": background material name variable. / [RU] "background": имя фонового материала.
	if (idStr::Icmp(_name, "background") == 0) {
		retVar = &backGroundName;
	}
	// [EN] "visible": visibility flag variable. / [RU] "visible": флаг видимости.
	if (idStr::Icmp(_name, "visible") == 0) {
		retVar = &visible;
	}
	// [EN] "rect": rectangle variable. / [RU] "rect": переменная прямоугольника.
	if (idStr::Icmp(_name, "rect") == 0) {
		retVar = &rect;
	}
	// [EN] "backColor": background RGBA color. / [RU] "backColor": цвет фона.
	if (idStr::Icmp(_name, "backColor") == 0) {
		retVar = &backColor;
	}
	// [EN] "matColor": material tint color. / [RU] "matColor": цвет материала.
	if (idStr::Icmp(_name, "matColor") == 0) {
		retVar = &matColor;
	}
	// [EN] "foreColor": text/foreground color. / [RU] "foreColor": цвет текста.
	if (idStr::Icmp(_name, "foreColor") == 0) {
		retVar = &foreColor;
	}
	// [EN] "borderColor": border color. / [RU] "borderColor": цвет рамки.
	if (idStr::Icmp(_name, "borderColor") == 0) {
		retVar = &borderColor;
	}
	// [EN] "textScale": text scale factor. / [RU] "textScale": масштаб текста.
	if (idStr::Icmp(_name, "textScale") == 0) {
		retVar = &textScale;
	}
	// [EN] "rotate": rotation angle. / [RU] "rotate": угол поворота.
	if (idStr::Icmp(_name, "rotate") == 0) {
		retVar = &rotate;
	}
	// [EN] "shear": shear vector. / [RU] "shear": вектор сдвига.
	if (idStr::Icmp(_name, "shear") == 0) {
		retVar = &shear;
	}
	// [EN] "text": displayed text string. / [RU] "text": отображаемая строка.
	if (idStr::Icmp(_name, "text") == 0) {
		retVar = &text;
	}
	return retVar;
}

/*
========================
idSimpleWindow::WriteToSaveGame
========================
*/
	// [EN] Entry: serialize simple window state. / [RU] Вход: сериализация состояния окна.
void idSimpleWindow::WriteToSaveGame( idFile *savefile ) {

	savefile->Write( &flags, sizeof( flags ) );
	savefile->Write( &drawRect, sizeof( drawRect ) );
	savefile->Write( &clientRect, sizeof( clientRect ) );
	savefile->Write( &textRect, sizeof( textRect ) );
	savefile->Write( &origin, sizeof( origin ) );
	savefile->Write( &fontNum, sizeof( fontNum ) );
	savefile->Write( &matScalex, sizeof( matScalex ) );
	savefile->Write( &matScaley, sizeof( matScaley ) );
	savefile->Write( &borderSize, sizeof( borderSize ) );
	savefile->Write( &textAlign, sizeof( textAlign ) );
	savefile->Write( &textAlignx, sizeof( textAlignx ) );
	savefile->Write( &textAligny, sizeof( textAligny ) );
	savefile->Write( &textShadow, sizeof( textShadow ) );

	text.WriteToSaveGame( savefile );
	visible.WriteToSaveGame( savefile );
	rect.WriteToSaveGame( savefile );
	backColor.WriteToSaveGame( savefile );
	matColor.WriteToSaveGame( savefile );
	foreColor.WriteToSaveGame( savefile );
	borderColor.WriteToSaveGame( savefile );
	textScale.WriteToSaveGame( savefile );
	rotate.WriteToSaveGame( savefile );
	shear.WriteToSaveGame( savefile );
	backGroundName.WriteToSaveGame( savefile );

	// [EN] Local length of background material name string for serialization. / [RU] Локальная длина имени фонового материала для сериализации.
	int stringLen;

	// [EN] If background exists, write its material name length and bytes; else write length 0. / [RU] Если фон есть, записать длину и символы имени материала; иначе длину 0.
	if ( background ) {
		stringLen = strlen( background->GetName() );
		savefile->Write( &stringLen, sizeof( stringLen ) );
		savefile->Write( background->GetName(), stringLen );
	} else {
		stringLen = 0;
		savefile->Write( &stringLen, sizeof( stringLen ) );
	}

}

/*
========================
idSimpleWindow::ReadFromSaveGame
========================
*/
	// [EN] Entry: deserialize simple window state. / [RU] Вход: восстановление состояния окна.
void idSimpleWindow::ReadFromSaveGame( idFile *savefile ) {

	savefile->Read( &flags, sizeof( flags ) );
	savefile->Read( &drawRect, sizeof( drawRect ) );
	savefile->Read( &clientRect, sizeof( clientRect ) );
	savefile->Read( &textRect, sizeof( textRect ) );
	savefile->Read( &origin, sizeof( origin ) );
	savefile->Read( &fontNum, sizeof( fontNum ) );
	savefile->Read( &matScalex, sizeof( matScalex ) );
	savefile->Read( &matScaley, sizeof( matScaley ) );
	savefile->Read( &borderSize, sizeof( borderSize ) );
	savefile->Read( &textAlign, sizeof( textAlign ) );
	savefile->Read( &textAlignx, sizeof( textAlignx ) );
	savefile->Read( &textAligny, sizeof( textAligny ) );
	savefile->Read( &textShadow, sizeof( textShadow ) );

	text.ReadFromSaveGame( savefile );
	visible.ReadFromSaveGame( savefile );
	rect.ReadFromSaveGame( savefile );
	backColor.ReadFromSaveGame( savefile );
	matColor.ReadFromSaveGame( savefile );
	foreColor.ReadFromSaveGame( savefile );
	borderColor.ReadFromSaveGame( savefile );
	textScale.ReadFromSaveGame( savefile );
	rotate.ReadFromSaveGame( savefile );
	shear.ReadFromSaveGame( savefile );
	backGroundName.ReadFromSaveGame( savefile );

	// [EN] Local background name length read from savegame. / [RU] Локальная длина имени фона из сохранения.
	int stringLen;

	savefile->Read( &stringLen, sizeof( stringLen ) );
	if ( stringLen > 0 ) {
		// [EN] Local buffer/string holding restored background material name. / [RU] Локальная строка с восстановленным именем фона.
		idStr backName;

		// [EN] Prepare fixed-length string buffer and read name characters. / [RU] Подготовить буфер длиной stringLen и прочитать имя.
		backName.Fill( ' ', stringLen );
		savefile->Read( &(backName)[0], stringLen );

		// [EN] Resolve background material by name and mark GUI-sorted. / [RU] Найти фоновый материал по имени и пометить GUI-сортировкой.
		background = declManager->FindMaterial( backName );
		background->SetSort( SS_GUI );
	} else {
		// [EN] No background name: clear background pointer. / [RU] Пустое имя фона: обнулить указатель.
		background = NULL;
	}

}


/*
===============================
*/

	// [EN] Start with sizeof object and add dynamically allocated string sizes. / [RU] Начать с sizeof объекта и прибавить размеры строк.
size_t idSimpleWindow::Size() {
	size_t sz = sizeof(*this);
	sz += name.Size();
	sz += text.Size();
	sz += backGroundName.Size();
	return sz;
}
