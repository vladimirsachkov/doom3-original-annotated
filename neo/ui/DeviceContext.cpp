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
[EN] File overview (DeviceContext.cpp): implementation of idDeviceContext, the
     2D drawing helper used by every Doom 3 GUI window/menu/HUD/PDA and arcade
     mini-game. It owns the virtual 640x480 coordinate scaling, font registry
     and glyph info, GUI color palette, cursor/scrollbar material images, clip
     rectangle stack, 2D transform (origin + matrix), quad/rect/material drawing
     primitives, text measuring and text layout/drawing, and idRectangle::String
     helper at the end. Everything here affects how the 2D interface looks
     (positions, clipping, fonts, colors, cursors, text wrapping, rotation) and
     not the 3D game world, except where GUI/HUD displays gameplay information.
[RU] Обзор файла (DeviceContext.cpp): реализация idDeviceContext — помощника
     2D-отрисовки для всех окон/меню/HUD/PDA Doom 3 и аркадных мини-игр. Владеет
     масштабированием виртуальных координат 640x480, реестром шрифтов и глифов,
     палитрой цветов GUI, материалами курсоров/полос прокрутки, стеком
     отсекающих прямоугольников, 2D-трансформацией (origin + матрица),
     примитивами квадов/рамок/материалов, измерением и вёрсткой/отрисовкой
     текста, а в конце — помощником idRectangle::String. Всё здесь влияет на
     внешний вид 2D-интерфейса (позиции, отсечение, шрифты, цвета, курсоры,
     переносы текста, поворот), а не на 3D-мир, кроме отображения игровой
     информации в HUD/GUI.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, render/decl system declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления render/decl system).
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Own header: declares idDeviceContext, font info structs, color/cursor enums and GUI draw API. / [RU] Собственный заголовок: объявляет idDeviceContext, структуры шрифтов, перечисления цветов/курсоров и API отрисовки GUI.
#include "DeviceContext.h"

// [EN] Static GUI color purple; assigned RGBA (1,0,1,1) in Init(). Shared by all contexts. / [RU] Статический цвет GUI purple; в Init() получает RGBA (1,0,1,1). Общий для всех контекстов.
idVec4 idDeviceContext::colorPurple;
// [EN] Static GUI color orange; assigned RGBA (1,1,0,1) in Init() (original palette). / [RU] Статический цвет GUI orange; в Init() получает RGBA (1,1,0,1) (оригинальная палитра).
idVec4 idDeviceContext::colorOrange;
// [EN] Static GUI color yellow; assigned RGBA (0,1,1,1) in Init() (original palette). / [RU] Статический цвет GUI yellow; в Init() получает RGBA (0,1,1,1) (оригинальная палитра).
idVec4 idDeviceContext::colorYellow;
// [EN] Static GUI color green; assigned RGBA (0,1,0,1) in Init(). / [RU] Статический цвет GUI green; в Init() получает RGBA (0,1,0,1).
idVec4 idDeviceContext::colorGreen;
// [EN] Static GUI color blue; assigned RGBA (0,0,1,1) in Init(). / [RU] Статический цвет GUI blue; в Init() получает RGBA (0,0,1,1).
idVec4 idDeviceContext::colorBlue;
// [EN] Static GUI color red; assigned RGBA (1,0,0,1) in Init(). / [RU] Статический цвет GUI red; в Init() получает RGBA (1,0,0,1).
idVec4 idDeviceContext::colorRed;
// [EN] Static GUI color black; assigned RGBA (0,0,0,1) in Init(). / [RU] Статический цвет GUI black; в Init() получает RGBA (0,0,0,1).
idVec4 idDeviceContext::colorBlack;
// [EN] Static GUI color white; assigned RGBA (1,1,1,1) in Init(). / [RU] Статический цвет GUI white; в Init() получает RGBA (1,1,1,1).
idVec4 idDeviceContext::colorWhite;
// [EN] Static transparent colorNone; assigned RGBA (0,0,0,0) in Init(). / [RU] Статический прозрачный colorNone; в Init() получает RGBA (0,0,0,0).
idVec4 idDeviceContext::colorNone;


// [EN] GUI cvar threshold gui_smallFontLimit (default 0.30, GUI+archive): scales <= this choose the small font glyph set in SetFontByScale. / [RU] GUI-cvar порог gui_smallFontLimit (по умолчанию 0.30, GUI+archive): масштабы <= него выбирают мелкий набор глифов в SetFontByScale.
idCVar gui_smallFontLimit( "gui_smallFontLimit", "0.30", CVAR_GUI | CVAR_ARCHIVE, "" );
// [EN] GUI cvar threshold gui_mediumFontLimit (default 0.60, GUI+archive): scales <= this choose medium font set, larger choose large set. / [RU] GUI-cvar порог gui_mediumFontLimit (по умолчанию 0.60, GUI+archive): масштабы <= него выбирают средний набор глифов, больше — крупный.
idCVar gui_mediumFontLimit( "gui_mediumFontLimit", "0.60", CVAR_GUI | CVAR_ARCHIVE, "" );


// [EN] Static global list of registered font sets (idList<fontInfoEx_t>) shared by all idDeviceContext instances and windows; index 0 is the default "fonts" font. / [RU] Статический глобальный список зарегистрированных наборов шрифтов (idList<fontInfoEx_t>), общий для всех idDeviceContext и окон; индекс 0 — стандартный шрифт "fonts".
idList<fontInfoEx_t> idDeviceContext::fonts;

/*
================
[EN] idDeviceContext::FindFont: returns index of a registered font set by name
     from the static fonts list (case-insensitive idStr::Icmp match), otherwise
     tries to register it through renderSystem->RegisterFont. For registration
     it derives fileName by replacing "fonts" in name with
     "fonts/<fontLang>" (e.g. language subfolder), appends a fontInfoEx_t entry,
     calls RegisterFont(fileName, fonts[index]); on success copies the original
     name into fonts[index].name and returns index, on failure logs an error
     and returns -1. Original quirk: the appended entry is not removed on
     failure. Affects all GUI font selection/text rendering (font 0 is default).
[RU] idDeviceContext::FindFont: возвращает индекс зарегистрированного набора
     шрифтов по имени из статического списка fonts (регистронезависимо через
     idStr::Icmp), иначе пытается зарегистрировать его через
     renderSystem->RegisterFont. Для регистрации получает fileName заменой
     "fonts" в имени на "fonts/<fontLang>" (подпапка языка), добавляет запись
     fontInfoEx_t, вызывает RegisterFont(fileName, fonts[index]); при успехе
     копирует исходное имя в fonts[index].name и возвращает индекс, при ошибке
     печатает ошибку и возвращает -1. Особенность оригинала: добавленная запись
     при ошибке не удаляется. Влияет на выбор шрифтов/отрисовку текста всего GUI
     (шрифт 0 — стандартный).
@param name [EN] Font name/path template (e.g. "fonts") / [RU] Имя/шаблон пути шрифта (например, "fonts")
@return [EN] Font index or -1 on registration failure / [RU] Индекс шрифта или -1 при ошибке регистрации
================
*/
int idDeviceContext::FindFont( const char *name ) {
	// [EN] Local variable c: current count of registered font sets. / [RU] Локальная переменная c: текущее число зарегистрированных наборов шрифтов.
	int c = fonts.Num();
	// [EN] Linear search through all registered fonts for the requested name. / [RU] Линейный поиск по всем зарегистрированным шрифтам запрошенного имени.
	for (int i = 0; i < c; i++) {
		// [EN] Case-insensitive compare stored font name with requested name. / [RU] Регистронезависимое сравнение сохранённого имени шрифта с запрошенным.
		if (idStr::Icmp(name, fonts[i].name) == 0) {
			// [EN] Font found: return its index. / [RU] Шрифт найден: вернуть его индекс.
			return i;
		}
	}

	// If the font was not found, try to register it
	// [EN] Existing comment "If the font was not found, try to register it" above translated: copy requested name into local fileName before path rewrite. / [RU] Перевод комментария «If the font was not found, try to register it» выше: скопировать запрошенное имя в локальный fileName перед заменой пути.
	idStr fileName = name;
	// [EN] Replace substring "fonts" with "fonts/<fontLang>" (language-specific font folder) using va formatting. / [RU] Заменить подстроку "fonts" на "fonts/<fontLang>" (папка шрифта языка) через форматирование va.
	fileName.Replace("fonts", va("fonts/%s", fontLang.c_str()) );

	// [EN] Local fontInfoEx_t: temporary descriptor passed to renderSystem::RegisterFont to fill. / [RU] Локальный fontInfoEx_t: временный дескриптор, заполняемый renderSystem::RegisterFont.
	fontInfoEx_t fontInfo;
		// [EN] Append new font slot to static fonts list; index receives its list index. / [RU] Добавить новый слот шрифта в статический список fonts; index получает его индекс.
		int index = fonts.Append( fontInfo );
		// [EN] Ask renderSystem to load glyph metrics in fileName into fonts[index]; true on success. / [RU] Попросить renderSystem загрузить метрики глифов из fileName в fonts[index]; true при успехе.
		if ( renderSystem->RegisterFont( fileName, fonts[index] ) ){
		// [EN] Store the original short font name inside the registered descriptor. / [RU] Сохранить исходное короткое имя шрифта внутри зарегистрированного дескриптора.
		idStr::Copynz( fonts[index].name, name, sizeof( fonts[index].name ) );
		// [EN] Return new registered font index. / [RU] Вернуть индекс нового зарегистрированного шрифта.
		return index;
		// [EN] Registration failed: log error and signal failure (entry stays in fonts list in original). / [RU] Регистрация не удалась: вывести ошибку и вернуть признак неудачи (запись в списке fonts в оригинале остаётся).
		} else {
		// [EN] Print error with requested name and rewritten file path. / [RU] Вывести ошибку с запрошенным именем и переписанным путём файла.
		common->Printf( "Could not register font %s [%s]\n", name, fileName.c_str() );
		// [EN] Signal failure to caller (no font loaded). / [RU] Сообщить вызывающему о неудаче (шрифт не загружен).
		return -1;
}
}

/*
================
[EN] idDeviceContext::SetupFonts: prepares the global font registry for this
     context. Sets fonts list granularity to 1; reads language cvar sys_lang
     into fontLang; Western European languages french/german/spanish/italian
     are redirected to the English font folder (fontLang = "english"); then
     calls FindFont("fonts") to register/load the default font first so index 0
     exists as fallback for all GUI text. Affects font availability and which
     language-specific font folder is chosen; developer-visible UI text only.
[RU] idDeviceContext::SetupFonts: подготавливает глобальный реестр шрифтов для
     контекста. Ставит шаг списка fonts 1; читает языковой cvar sys_lang в
     fontLang; западноевропейские языки french/german/spanish/italian
     перенаправляются на английскую папку шрифтов (fontLang = "english"); затем
     вызывает FindFont("fonts"), чтобы первым зарегистрировать/загрузить
     стандартный шрифт (индекс 0) как запасной для всего текста GUI. Влияет на
     доступность шрифтов и выбор языковой папки; только видимый текст GUI.
================
*/
void idDeviceContext::SetupFonts() {
	// [EN] Set fonts list allocation granularity to 1 entry. / [RU] Задать шаг выделения списка fonts в 1 запись.
	fonts.SetGranularity( 1 );

	// [EN] Read current interface language from console variable sys_lang. / [RU] Прочитать текущий язык интерфейса из консольной переменной sys_lang.
	fontLang = cvarSystem->GetCVarString( "sys_lang" );

	// western european languages can use the english font
	// [EN] Existing comment above translated: Western European languages (French, German, Spanish, Italian) use the English font resource folder. / [RU] Перевод комментария выше: западноевропейские языки (французский, немецкий, испанский, итальянский) используют английскую папку шрифтов.
	if ( fontLang == "french" || fontLang == "german" || fontLang == "spanish" || fontLang == "italian" ) {
		// [EN] Existing comment above translated: Western European languages use the "english" font folder. / [RU] Перевод комментария выше: западноевропейские языки используют папку шрифтов "english".
		fontLang = "english";
	}

	// Default font has to be added first
	// [EN] Existing comment "Default font has to be added first" above translated: register/load the default "fonts" set at index 0. / [RU] Перевод комментария «Default font has to be added first» выше: зарегистрировать/загрузить стандартный набор "fonts" под индексом 0.
	FindFont( "fonts" );
}

/*
================
[EN] idDeviceContext::SetFont: selects the active font set by index from the
     static fonts registry. If num is within 0..fonts.Num()-1 sets activeFont to
     &fonts[num]; otherwise falls back to fonts[0] (default font registered by
     SetupFonts). Determines which font glyphs are used when no per-call scale
     override changes it; affects GUI text appearance only.
[RU] idDeviceContext::SetFont: выбирает активный набор шрифтов по индексу из
     статического реестра fonts. Если num в 0..fonts.Num()-1, ставит activeFont
     на &fonts[num]; иначе откат к fonts[0] (стандартный шрифт из SetupFonts).
     Определяет, чьи глифы используются, пока переопределение по масштабу не
     сменит набор; влияет только на внешний вид текста GUI.
@param num [EN] Font index / [RU] Индекс шрифта
================
*/
void idDeviceContext::SetFont( int num ) {
	// [EN] Valid font index? / [RU] Корректный индекс шрифта?
	if ( num >= 0 && num < fonts.Num() ) {
		// [EN] Select requested font set. / [RU] Выбрать запрошенный набор шрифтов.
		activeFont = &fonts[num];
	// [EN] Invalid index: fallback to default font 0. / [RU] Неверный индекс: откат к стандартному шрифту 0.
	} else {
		// [EN] Use first registered font as safe default. / [RU] Использовать первый зарегистрированный шрифт как безопасный стандарт.
		activeFont = &fonts[0];
	}
}


/*
================
[EN] idDeviceContext::Init: initializes the GUI drawing context. Resets
     xScale=0 then SetSize(640,480) computes virtual scaling; loads the white
     GUI material (guis/assets/white.tga, GUI-sorted for solid fills); disables
     MBCS; calls SetupFonts() and selects default font fonts[0]; initializes all
     static GUI palette colors (purple/orange/yellow/green/blue/red/white/black/
     none); loads cursor materials (arrow, hand) and scrollbar piece materials
     (horizontal/vertical back, thumb, right, left, up, down); marks every
     cursor/scrollbar material SS_GUI so it draws over the 3D world; sets
     cursor=CURSOR_ARROW, enableClipping=true, overStrikeMode=true, identity
     2D transform matrix and zero origin; marks initialized=true. Affects the
     entire GUI/HUD/menu drawing only; does not change gameplay state.
[RU] idDeviceContext::Init: инициализирует контекст отрисовки GUI. Сбрасывает
     xScale=0, затем SetSize(640,480) задаёт виртуальное масштабирование;
     загружает белый материал GUI (guis/assets/white.tga с сортировкой GUI для
     сплошных заливок); отключает MBCS; вызывает SetupFonts() и выбирает
     стандартный шрифт fonts[0]; задаёт статические цвета палитры GUI
     (purple/orange/yellow/green/blue/red/white/black/none); загружает материалы
     курсоров (arrow, hand) и частей полос прокрутки (гориз./верт. фон, бегунок,
     right/left/up/down); помечает все материалы курсоров/полос сортировкой
     SS_GUI, чтобы они рисовались поверх 3D-мира; ставит cursor=CURSOR_ARROW,
     enableClipping=true, overStrikeMode=true, единичную 2D-матрицу и нулевой
     origin; выставляет initialized=true. Влияет на всю отрисовку GUI/HUD/меню;
     игровое состояние не меняет.
================
*/
void idDeviceContext::Init() {
	// [EN] Reset horizontal scale to 0 before SetSize computes it. / [RU] Сбросить горизонтальный масштаб в 0 перед вычислением в SetSize.
	xScale = 0.0;
	// [EN] Configure virtual 640x480 drawing scale via SetSize. / [RU] Настроить виртуальный масштаб отрисовки 640x480 через SetSize.
	SetSize(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
	// [EN] Load white GUI material used for solid-color filled/outlined rectangles. / [RU] Загрузить белый материал GUI для сплошных заливок/рамок.
	whiteImage = declManager->FindMaterial("guis/assets/white.tga");
	// [EN] Sort whiteImage in GUI pass so GUI primitives draw above the 3D scene. / [RU] Сортировать whiteImage в проходе GUI, чтобы примитивы GUI рисовались поверх 3D-сцены.
	whiteImage->SetSort( SS_GUI );
	// [EN] Disable multi-byte character set mode by default. / [RU] Отключить режим многобайтовых кодировок по умолчанию.
	mbcs = false;
	// [EN] Initialize/load font registry and default font. / [RU] Инициализировать/загрузить реестр шрифтов и стандартный шрифт.
	SetupFonts();
	// [EN] Set active font to the first registered default font. / [RU] Выбрать активным первый зарегистрированный стандартный шрифт.
	activeFont = &fonts[0];
	// [EN] GUI palette: purple = RGBA (1,0,1,1). / [RU] Палитра GUI: purple = RGBA (1,0,1,1).
	colorPurple = idVec4(1, 0, 1, 1);
	// [EN] GUI palette: orange = RGBA (1,1,0,1). / [RU] Палитра GUI: orange = RGBA (1,1,0,1).
	colorOrange = idVec4(1, 1, 0, 1);
	// [EN] GUI palette: yellow = RGBA (0,1,1,1). / [RU] Палитра GUI: yellow = RGBA (0,1,1,1).
	colorYellow = idVec4(0, 1, 1, 1);
	// [EN] GUI palette: green = RGBA (0,1,0,1). / [RU] Палитра GUI: green = RGBA (0,1,0,1).
	colorGreen = idVec4(0, 1, 0, 1);
	// [EN] GUI palette: blue = RGBA (0,0,1,1). / [RU] Палитра GUI: blue = RGBA (0,0,1,1).
	colorBlue = idVec4(0, 0, 1, 1);
	// [EN] GUI palette: red = RGBA (1,0,0,1). / [RU] Палитра GUI: red = RGBA (1,0,0,1).
	colorRed = idVec4(1, 0, 0, 1);
	// [EN] GUI palette: white = RGBA (1,1,1,1). / [RU] Палитра GUI: white = RGBA (1,1,1,1).
	colorWhite = idVec4(1, 1, 1, 1);
	// [EN] GUI palette: black = RGBA (0,0,0,1). / [RU] Палитра GUI: black = RGBA (0,0,0,1).
	colorBlack = idVec4(0, 0, 0, 1);
	// [EN] GUI palette: none/transparent = RGBA (0,0,0,0). / [RU] Палитра GUI: none/прозрачный = RGBA (0,0,0,0).
	colorNone = idVec4(0, 0, 0, 0);
	// [EN] Load arrow cursor material ui/assets/guicursor_arrow.tga. / [RU] Загрузить материал стрелки курсора ui/assets/guicursor_arrow.tga.
	cursorImages[CURSOR_ARROW] = declManager->FindMaterial("ui/assets/guicursor_arrow.tga");
	// [EN] Load hand cursor material ui/assets/guicursor_hand.tga (clickable/hand cursor). / [RU] Загрузить материал курсора-руки ui/assets/guicursor_hand.tga (указатель на кликабельное).
	cursorImages[CURSOR_HAND] = declManager->FindMaterial("ui/assets/guicursor_hand.tga");
	// [EN] Load horizontal scrollbar background material ui/assets/scrollbarh.tga. / [RU] Загрузить материал фона горизонтальной полосы прокрутки ui/assets/scrollbarh.tga.
	scrollBarImages[SCROLLBAR_HBACK] = declManager->FindMaterial("ui/assets/scrollbarh.tga");
	// [EN] Load vertical scrollbar background material ui/assets/scrollbarv.tga. / [RU] Загрузить материал фона вертикальной полосы прокрутки ui/assets/scrollbarv.tga.
	scrollBarImages[SCROLLBAR_VBACK] = declManager->FindMaterial("ui/assets/scrollbarv.tga");
	// [EN] Load scrollbar thumb material ui/assets/scrollbar_thumb.tga. / [RU] Загрузить материал бегунка полосы прокрутки ui/assets/scrollbar_thumb.tga.
	scrollBarImages[SCROLLBAR_THUMB] = declManager->FindMaterial("ui/assets/scrollbar_thumb.tga");
	// [EN] Load scrollbar right-arrow piece material ui/assets/scrollbar_right.tga. / [RU] Загрузить материал стрелки вправо полосы прокрутки ui/assets/scrollbar_right.tga.
	scrollBarImages[SCROLLBAR_RIGHT] = declManager->FindMaterial("ui/assets/scrollbar_right.tga");
	// [EN] Load scrollbar left-arrow piece material ui/assets/scrollbar_left.tga. / [RU] Загрузить материал стрелки влево полосы прокрутки ui/assets/scrollbar_left.tga.
	scrollBarImages[SCROLLBAR_LEFT] = declManager->FindMaterial("ui/assets/scrollbar_left.tga");
	// [EN] Load scrollbar up-arrow piece material ui/assets/scrollbar_up.tga. / [RU] Загрузить материал стрелки вверх полосы прокрутки ui/assets/scrollbar_up.tga.
	scrollBarImages[SCROLLBAR_UP] = declManager->FindMaterial("ui/assets/scrollbar_up.tga");
	// [EN] Load scrollbar down-arrow piece material ui/assets/scrollbar_down.tga. / [RU] Загрузить материал стрелки вниз полосы прокрутки ui/assets/scrollbar_down.tga.
	scrollBarImages[SCROLLBAR_DOWN] = declManager->FindMaterial("ui/assets/scrollbar_down.tga");
	// [EN] Draw arrow cursor material in GUI pass (above 3D scene). / [RU] Рисовать материал стрелки курсора в проходе GUI (поверх 3D-сцены).
	cursorImages[CURSOR_ARROW]->SetSort( SS_GUI );
	// [EN] Draw hand cursor material in GUI pass. / [RU] Рисовать материал курсора-руки в проходе GUI.
	cursorImages[CURSOR_HAND]->SetSort( SS_GUI );
	// [EN] Draw horizontal scrollbar background in GUI pass. / [RU] Рисовать фон горизонтальной полосы прокрутки в проходе GUI.
	scrollBarImages[SCROLLBAR_HBACK]->SetSort( SS_GUI );
	// [EN] Draw vertical scrollbar background in GUI pass. / [RU] Рисовать фон вертикальной полосы прокрутки в проходе GUI.
	scrollBarImages[SCROLLBAR_VBACK]->SetSort( SS_GUI );
	// [EN] Draw scrollbar thumb in GUI pass. / [RU] Рисовать бегунок полосы прокрутки в проходе GUI.
	scrollBarImages[SCROLLBAR_THUMB]->SetSort( SS_GUI );
	// [EN] Draw scrollbar right arrow in GUI pass. / [RU] Рисовать правую стрелку полосы прокрутки в проходе GUI.
	scrollBarImages[SCROLLBAR_RIGHT]->SetSort( SS_GUI );
	// [EN] Draw scrollbar left arrow in GUI pass. / [RU] Рисовать левую стрелку полосы прокрутки в проходе GUI.
	scrollBarImages[SCROLLBAR_LEFT]->SetSort( SS_GUI );
	// [EN] Draw scrollbar up arrow in GUI pass. / [RU] Рисовать верхнюю стрелку полосы прокрутки в проходе GUI.
	scrollBarImages[SCROLLBAR_UP]->SetSort( SS_GUI );
	// [EN] Draw scrollbar down arrow in GUI pass. / [RU] Рисовать нижнюю стрелку полосы прокрутки в проходе GUI.
	scrollBarImages[SCROLLBAR_DOWN]->SetSort( SS_GUI );
	// [EN] Default cursor is arrow. / [RU] Курсор по умолчанию — стрелка.
	cursor = CURSOR_ARROW;
	// [EN] Enable clip-rectangle stack processing for 2D primitives. / [RU] Включить обработку стека отсекающих прямоугольников для 2D-примитивов.
	enableClipping = true;
	// [EN] Default edit cursor uses overstrike '_' glyph when true (vs '|' when false); controlled by windows. / [RU] Курсор редактирования по умолчанию в режиме замены '_' при true (иначе '|'); управляется окнами.
	overStrikeMode = true;
	// [EN] Identity 2D GUI transform matrix (no translation/rotation/scale). / [RU] Единичная 2D-матрица GUI (без сдвига/поворота/масштаба).
	mat.Identity();
	// [EN] Zero transform origin. / [RU] Нулевой origin трансформации.
	origin.Zero();
	// [EN] Mark device context initialized (SetupFonts/images/colors done). / [RU] Пометить контекст инициализированным (шрифты/изображения/цвета готовы).
	initialized = true;
}

/*
================
[EN] idDeviceContext::Shutdown: releases GUI context resources: clears the
     selected font name, clip rectangle stack and the global fonts registry
     (fonts.Clear until SetupFonts), then Clear() resets active font pointers
     and initialized flag. Does not delete materials (whiteImage/cursor/
     scrollbar owned by declManager). Affects GUI teardown/restart only.
[RU] idDeviceContext::Shutdown: освобождает ресурсы контекста GUI: очищает
     выбранное имя шрифта, стек отсекающих прямоугольников и глобальный реестр
     шрифтов (fonts.Clear до SetupFonts), затем Clear() сбрасывает указатели
     активного шрифта и флаг initialized. Не удаляет материалы (whiteImage/
     курсоры/полосы принадлежат declManager). Влияет только на завершение/
     перезапуск GUI.
================
*/
void idDeviceContext::Shutdown() {
	// [EN] Clear stored font name string. / [RU] Очистить сохранённую строку имени шрифта.
	fontName.Clear();
	// [EN] Clear all pending clipping rectangles. / [RU] Очистить все отсекающие прямоугольники.
	clipRects.Clear();
	// [EN] Clear static font registry (fontInfoEx_t entries). / [RU] Очистить статический реестр шрифтов (записи fontInfoEx_t).
	fonts.Clear();
	// [EN] Reset active font pointers/initialized flag. / [RU] Сбросить указатели активного шрифта/флаг инициализации.
	Clear();
}

/*
================
[EN] idDeviceContext::Clear: resets the context to uninitialized state:
     initialized=false, useFont=NULL, activeFont=NULL, mbcs=false. Called by
     the constructor and Shutdown; does not touch fonts/screen size/clip stack
     (those are handled by Shutdown/Init). Affects only context state flags.
[RU] idDeviceContext::Clear: сбрасывает контекст в неинициализированное
     состояние: initialized=false, useFont=NULL, activeFont=NULL, mbcs=false.
     Вызывается конструктором и Shutdown; не трогает шрифты/размер экрана/стек
     отсечения (ими занимаются Shutdown/Init). Влияет только на флаги контекста.
================
*/
void idDeviceContext::Clear() {
	// [EN] Mark context uninitialized. / [RU] Пометить контекст неинициализированным.
	initialized = false;
	// [EN] Clear current glyph font pointer. / [RU] Сбросить указатель текущего шрифта глифов.
	useFont = NULL;
	// [EN] Clear active font descriptor pointer. / [RU] Сбросить указатель активного дескриптора шрифта.
	activeFont = NULL;
	// [EN] Disable multi-byte character mode. / [RU] Отключить режим многобайтовых символов.
	mbcs = false;
}

/*
================
[EN] idDeviceContext::idDeviceContext: constructor of the 2D GUI drawing
     context; simply calls Clear() to reset initialized/active font pointers/
     mbcs. Full setup (scaling, fonts, materials, colors) happens later in
     Init(). No gameplay state is created here.
[RU] idDeviceContext::idDeviceContext: конструктор контекста 2D-отрисовки GUI;
     просто вызывает Clear() для сброса initialized/указателей шрифтов/mbcs.
     Полная настройка (масштаб, шрифты, материалы, цвета) выполняется позже в
     Init(). Игровое состояние здесь не создаётся.
================
*/
idDeviceContext::idDeviceContext() {
	// [EN] Initialize fields to uninitialized state. / [RU] Привести поля к неинициализированному состоянию.
	Clear();
}

/*
================
[EN] idDeviceContext::SetTransformInfo: stores a 2D GUI transform (origin
     vector + 3x3 matrix) used by DrawStretchPic/DrawStretchPicRotated to
     rotate/translate/scale drawn quads (e.g. rotated GUI windows). Affects
     visible placement/orientation of GUI elements; no gameplay data changed.
[RU] idDeviceContext::SetTransformInfo: сохраняет 2D-трансформацию GUI (вектор
     origin + матрица 3x3), используемую DrawStretchPic/DrawStretchPicRotated
     для поворота/сдвига/масштаба рисуемых квадов (например, повёрнутых окон
     GUI). Влияет на видимое положение/ориентацию элементов GUI; игровые данные
     не меняет.
@param org [EN] Transform origin offset / [RU] Смещение origin трансформации
@param m [EN] 2D rotation/scale matrix / [RU] Матрица поворота/масштаба 2D
================
*/
void idDeviceContext::SetTransformInfo(const idVec3 &org, const idMat3 &m) {
	// [EN] Store transform origin. / [RU] Сохранить origin трансформации.
	origin = org;
	// [EN] Store transform matrix. / [RU] Сохранить матрицу трансформации.
	mat = m;
}

//
//  added method
/*
================
[EN] idDeviceContext::GetTransformInfo: returns copies of the current 2D GUI
     transform origin and matrix (original comment "added method" refers to this
     accessor being an added helper). Writes matrix to `m` and origin to `org`
     (note argument order). Used by window drawing/state code; no gameplay side
     effect.
[RU] idDeviceContext::GetTransformInfo: возвращает копии текущих origin и
     матрицы 2D-трансформации GUI (оригинальный комментарий «added method»
     относится к этому добавленному помощнику). Записывает матрицу в `m`, а
     origin в `org` (обратите внимание на порядок аргументов). Используется
     отрисовкой/состоянием окон; игровых побочных эффектов нет.
@param org [EN] Output origin offset / [RU] Выходное смещение origin
@param m [EN] Output 2D matrix / [RU] Выходная 2D-матрица
================
*/
void idDeviceContext::GetTransformInfo(idVec3& org, idMat3& m )
{
	// [EN] Copy stored matrix to output m. / [RU] Скопировать сохранённую матрицу в выходной m.
	m = mat;
	// [EN] Copy stored origin to output org. / [RU] Скопировать сохранённый origin в выходной org.
	org = origin;
}
//

/*
================
[EN] idDeviceContext::PopClipRect: removes the most recently pushed clipping
     rectangle from clipRects stack (if any), restoring the previous clipping
     region for subsequent GUI drawing. Only stack/list bookkeeping; visible
     effect is that GUI elements are no longer cut by the popped rectangle.
[RU] idDeviceContext::PopClipRect: удаляет последний добавленный отсекающий
     прямоугольник из стека clipRects (если есть), возвращая предыдущую область
     отсечения для следующей отрисовки GUI. Только работа со стеком/списком;
     видимый эффект — элементы GUI больше не обрезаются снятым прямоугольником.
================
*/
void idDeviceContext::PopClipRect() {
	// [EN] Is the clip stack non-empty? / [RU] Стек отсечения не пуст?
	if (clipRects.Num()) {
		// [EN] Remove last clip rectangle (top of stack). / [RU] Удалить последний отсекающий прямоугольник (вершину стека).
		clipRects.RemoveIndex(clipRects.Num()-1);
	}
}

/*
================
[EN] idDeviceContext::PushClipRect(idRectangle): pushes a copy of the given
     clip rectangle onto clipRects stack. While clipping is enabled and later
     Draw* calls run ClippedCoords, drawing coordinates/UVs are cropped to clip
     rectangles in the stack (loop skips index 0 as base full-screen rect).
     Affects which parts of GUI elements are visible (scroll areas, lists);
     no gameplay state.
[RU] idDeviceContext::PushClipRect(idRectangle): добавляет копию заданного
     отсекающего прямоугольника в стек clipRects. Пока отсечение включено и
     последующие Draw* вызывают ClippedCoords, координаты/UV обрезаются по
     прямоугольникам стека (цикл пропускает индекс 0 как базовый полноэкранный
     прямоугольник). Влияет на видимые части элементов GUI (области прокрутки,
     списки); игровое состояние не меняет.
@param r [EN] Clip rectangle / [RU] Отсекающий прямоугольник
================
*/
void idDeviceContext::PushClipRect(idRectangle r) {
	// [EN] Append rectangle copy to clip stack. / [RU] Добавить копию прямоугольника в стек отсечения.
	clipRects.Append(r);
}

/*
================
[EN] idDeviceContext::PushClipRect(x,y,w,h): convenience overload creating an
     idRectangle from coordinates and pushing it onto clipRects stack. Same
     effect as rectangle overload: restricts subsequent GUI drawing to this
     region; used by scrollable lists/windows. No gameplay logic changed.
[RU] idDeviceContext::PushClipRect(x,y,w,h): удобная перегрузка, создающая
     idRectangle из координат и добавляющая его в стек clipRects. Эффект тот же,
     что у перегрузки с прямоугольником: ограничивает последующую отрисовку GUI
     этой областью; используется прокручиваемыми списками/окнами. Игровая логика
     не меняется.
@param x [EN] Left coordinate / [RU] Левая координата
@param y [EN] Top coordinate / [RU] Верхняя координата
@param w [EN] Width / [RU] Ширина
@param h [EN] Height / [RU] Высота
================
*/
void idDeviceContext::PushClipRect(float x, float y, float w, float h) {
	// [EN] Construct rectangle (x,y,w,h) and append to clip stack. / [RU] Создать прямоугольник (x,y,w,h) и добавить в стек отсечения.
	clipRects.Append(idRectangle(x, y, w, h));
}

/*
================
[EN] idDeviceContext::ClippedCoords: clips a GUI rectangle (x,y,w,h) against
     the clipRects stack and optionally remaps texture coordinates
     s1,t1..s2,t2 to stay aligned with the clipped part. Returns false
     immediately if clipping is disabled (enableClipping==false) or stack is
     empty. Otherwise walks clip rectangles from last pushed down to index 1
     (loop while(--c>0) intentionally skips clipRects[0], which UserInterface
     pushes as the full-screen base rect). For each rect: if width/height <=0
     stop; clip left/right edges adjusting x/w (zero rect if entirely beyond
     right edge), clip top/bottom adjusting y/h (zero if beyond bottom); then
     cap w/h to rect width/height and right/bottom edges. If source and
     destination texture coords pointers are all non-NULL and original width
     ow>0, linearly remap s/t values to the new clipped edges relative to
     original rect (s1/s2 across x, t1/t2 across y). Finally returns true when
     w or h became 0 (rectangle completely clipped, caller should skip draw).
     Affects visible clipping/cropping of GUI elements and their textures;
     no gameplay state.
[RU] idDeviceContext::ClippedCoords: обрезает прямоугольник GUI (x,y,w,h) по
     стеку clipRects и при необходимости переназначает текстурные координаты
     s1,t1..s2,t2, чтобы они соответствовали обрезанной части. Сразу возвращает
     false, если отсечение выключено (enableClipping==false) или стек пуст.
     Иначе проходит прямоугольники от последнего к индексу 1 (цикл while(--c>0)
     намеренно пропускает clipRects[0], который UserInterface добавляет как
     базовый полноэкранный). Для каждого прямоугольника: при ширине/высоте <=0
     останов; обрезает левый/правый края, меняя x/w (обнуляет прямоугольник при
     выходе за правый край), верхний/нижний края, меняя y/h (обнуление при выходе
     за нижний); затем ограничивает w/h шириной/высотой и правым/нижним краем. При
     наличии всех указателей текстурных координат и исходной ширине ow>0 линейно
     пересчитывает s/t под новые обрезанные края относительно исходного
     прямоугольника (s1/s2 по x, t1/t2 по y). Возвращает true, если w или h
     стали 0 (полностью обрезано, вызывающий пропускает отрисовку). Влияет на
     видимое отсечение/обрезку элементов GUI и их текстур; игровое состояние не
     меняет.
@param x [EN] In/out rectangle left coordinate / [RU] Вход/выход левой координаты
@param y [EN] In/out rectangle top coordinate / [RU] Вход/выход верхней координаты
@param w [EN] In/out rectangle width (set to 0 if fully clipped) / [RU] Вход/выход ширины (0 если полностью обрезано)
@param h [EN] In/out rectangle height (set to 0 if fully clipped) / [RU] Вход/выход высоты (0 если полностью обрезано)
@param s1 [EN] Optional in/out left U coordinate / [RU] Необязательная вход/выход левая U
@param t1 [EN] Optional in/out top V coordinate / [RU] Необязательная вход/выход верхняя V
@param s2 [EN] Optional in/out right U coordinate / [RU] Необязательная вход/выход правая U
@param t2 [EN] Optional in/out bottom V coordinate / [RU] Необязательная вход/выход нижняя V
@return [EN] true if rectangle is fully clipped (zero width or height) / [RU] true если прямоугольник полностью обрезан (ширина или высота ноль)
================
*/
bool idDeviceContext::ClippedCoords(float *x, float *y, float *w, float *h, float *s1, float *t1, float *s2, float *t2) {

	// [EN] Clipping disabled or no clip rectangles pushed: rectangle unchanged, report not fully clipped. / [RU] Отсечение выключено или стек пуст: прямоугольник не меняется, вернуть «не обрезано полностью».
	if ( enableClipping == false || clipRects.Num() == 0 ) {
		// [EN] Return false (not clipped away). / [RU] Вернуть false (не обрезано в ноль).
		return false;
	}

	// [EN] Local variable c: number of clip rectangles; loop index walks from top (last) down to 1. / [RU] Локальная переменная c: число прямоугольников; индекс идёт от вершины (последнего) вниз до 1.
	int c = clipRects.Num();
	// [EN] Loop over clip rectangles excluding index 0 (base full-screen rect): decrement c first, process from last to 1. / [RU] Цикл по прямоугольникам кроме индекса 0 (базовый полноэкранный): сначала уменьшить c, обрабатывать от последнего к 1.
	while( --c > 0 ) {
		// [EN] Local pointer to current clip rectangle c. / [RU] Локальный указатель на текущий отсекающий прямоугольник c.
		idRectangle *clipRect = &clipRects[c];

		// [EN] Local variable: save original rectangle x before clipping (for UV remap). / [RU] Локальная переменная: сохранить исходный x до обрезки (для пересчёта UV).
		float ox = *x;
		// [EN] Save original rectangle y. / [RU] Сохранить исходный y прямоугольника.
		float oy = *y;
		// [EN] Save original rectangle width. / [RU] Сохранить исходную ширину прямоугольника.
		float ow = *w;
		// [EN] Save original rectangle height. / [RU] Сохранить исходную высоту прямоугольника.
		float oh = *h;

		// [EN] Degenerate rectangle (non-positive width/height): stop clipping loop. / [RU] Вырожденный прямоугольник (ширина/высота <=0): прекратить цикл отсечения.
		if ( ow <= 0.0f || oh <= 0.0f ) {
			// [EN] Break out of clip-rect loop (rectangle remains empty/degenerate). / [RU] Выйти из цикла отсечения (прямоугольник остаётся пустым).
			break;
		}

		// [EN] Rectangle starts left of clip rect? / [RU] Прямоугольник начинается левее отсекающего?
		if (*x < clipRect->x) {
			// [EN] Trim width by the part left of clip rect. / [RU] Уменьшить ширину на часть левее отсекающего прямоугольника.
			*w -= clipRect->x - *x;
			// [EN] Move left edge to clip rectangle x. / [RU] Сдвинуть левый край к x отсекающего прямоугольника.
			*x = clipRect->x;
		// [EN] Rectangle starts completely to the right of clip rect? / [RU] Прямоугольник начинается полностью правее отсекающего?
		} else if (*x > clipRect->x + clipRect->w) {
			// [EN] Collapse rectangle to zero (x=y=w=h=0) when fully outside on right. / [RU] Обнулить прямоугольник (x=y=w=h=0) при полном выходе вправо.
			*x = *w = *y = *h = 0;
		}
		// [EN] Rectangle starts above clip rect? / [RU] Прямоугольник начинается выше отсекающего?
		if (*y < clipRect->y) {
			// [EN] Trim height by the part above clip rect. / [RU] Уменьшить высоту на часть выше отсекающего прямоугольника.
			*h -= clipRect->y - *y;
			// [EN] Move top edge down to clip rectangle y. / [RU] Сдвинуть верхний край к y отсекающего прямоугольника.
			*y = clipRect->y;
		// [EN] Rectangle starts completely below clip rect? / [RU] Прямоугольник начинается полностью ниже отсекающего?
		} else if (*y > clipRect->y + clipRect->h) {
			// [EN] Collapse rectangle to zero when fully outside below. / [RU] Обнулить прямоугольник при полном выходе вниз.
			*x = *w = *y = *h = 0;
		}
		// [EN] Is remaining width larger than clip rect width? / [RU] Оставшаяся ширина больше ширины отсекающего?
		if (*w > clipRect->w) {
			// [EN] Limit width to clip rect width measured from new x (parenthesized original expression). / [RU] Ограничить ширину шириной отсекающего от нового x (выражение в скобках как в оригинале).
			*w = clipRect->w - *x + clipRect->x;
		// [EN] Otherwise does rectangle extend past clip rect's right edge? / [RU] Иначе прямоугольник выходит за правый край отсекающего?
		} else if (*x + *w > clipRect->x + clipRect->w) {
			// [EN] Clip width to clipRect right edge minus current x. / [RU] Обрезать ширину до правого края clipRect минус текущий x.
			*w = clipRect->Right() - *x;
		}
		// [EN] Is remaining height larger than clip rect height? / [RU] Оставшаяся высота больше высоты отсекающего?
		if (*h > clipRect->h) {
			// [EN] Limit height to clip rect height measured from new y. / [RU] Ограничить высоту высотой отсекающего от нового y.
			*h = clipRect->h - *y + clipRect->y;
		// [EN] Otherwise does rectangle extend past clip rect's bottom edge? / [RU] Иначе прямоугольник выходит за нижний край отсекающего?
		} else if (*y + *h > clipRect->y + clipRect->h) {
			// [EN] Clip height to clipRect bottom minus current y. / [RU] Обрезать высоту до низа clipRect минус текущий y.
			*h = clipRect->Bottom() - *y;
		}

		// [EN] Texture coordinate pointers provided and original width > 0? / [RU] Указатели текстурных координат заданы и исходная ширина > 0?
		if ( s1 && s2 && t1 && t2 && ow > 0.0f ) {
			// [EN] Local variables: newly computed texture coordinates after clipping. / [RU] Локальные переменные: новые текстурные координаты после обрезки.
			float ns1, ns2, nt1, nt2;
			// upper left
			// [EN] Existing comment "upper left" above translated: relative horizontal clip offset u for new left edge -> interpolate left U ns1. / [RU] Перевод комментария «upper left» выше: относительное смещение u для нового левого края -> интерполировать левую U ns1.
			float u = ( *x - ox ) / ow;
			// [EN] Linearly interpolate left texture coordinate between original s1 (u=0) and s2 (u=1). / [RU] Линейно интерполировать левую текстурную координату между s1 (u=0) и s2 (u=1).
			ns1 = *s1 * ( 1.0f - u ) + *s2 * ( u );

			// upper right
			// [EN] Existing comment "upper right" above translated: relative offset of clipped right edge -> interpolate right U ns2. / [RU] Перевод комментария «upper right» выше: относительное смещение обрезанного правого края -> интерполировать правую U ns2.
			u = ( *x + *w - ox ) / ow;
			// [EN] Compute right texture coordinate for clipped right edge. / [RU] Вычислить правую текстурную координату для обрезанного правого края.
			ns2 = *s1 * ( 1.0f - u ) + *s2 * ( u );

			// lower left
			// [EN] Existing comment "lower left" above translated: relative vertical clip offset u -> interpolate top V nt1. / [RU] Перевод комментария «lower left» выше: относительное вертикальное смещение u -> интерполировать верхнюю V nt1.
			u = ( *y - oy ) / oh;
			// [EN] Interpolate top texture coordinate between original t1 and t2. / [RU] Интерполировать верхнюю текстурную координату между исходными t1 и t2.
			nt1 = *t1 * ( 1.0f - u ) + *t2 * ( u );

			// lower right
			// [EN] Existing comment "lower right" above translated: relative offset of clipped bottom edge -> interpolate bottom V nt2. / [RU] Перевод комментария «lower right» выше: относительное смещение обрезанного низа -> интерполировать нижнюю V nt2.
			u = ( *y + *h - oy ) / oh;
			// [EN] Compute bottom texture coordinate for clipped bottom edge. / [RU] Вычислить нижнюю текстурную координату для обрезанного нижнего края.
			nt2 = *t1 * ( 1.0f - u ) + *t2 * ( u );

			// set values
			// [EN] Existing comment "set values" above translated: write remapped left U back. / [RU] Перевод комментария «set values» выше: записать переназначенную левую U.
			*s1 = ns1;
			// [EN] Write remapped right U. / [RU] Записать переназначенную правую U.
			*s2 = ns2;
			// [EN] Write remapped top V. / [RU] Записать переназначенную верхнюю V.
			*t1 = nt1;
			// [EN] Write remapped bottom V. / [RU] Записать переназначенную нижнюю V.
			*t2 = nt2;
		}
	}

	// [EN] Return true if clipping collapsed width or height to zero (fully clipped). / [RU] Вернуть true, если обрезка обнулила ширину или высоту (полностью обрезано).
	return (*w == 0 || *h == 0) ? true : false;
}


/*
================
[EN] idDeviceContext::AdjustCoords: converts virtual GUI coordinates/sizes to
     screen-space pixels by multiplying x and w by xScale, y and h by yScale
     (each pointer checked for NULL). xScale/yScale set by SetSize. Applied
     before every Draw* primitive; affects final placement/size of all GUI
     elements on screen. Only coordinate math.
[RU] idDeviceContext::AdjustCoords: переводит виртуальные координаты/размеры GUI
     в пиксели экрана, умножая x и w на xScale, y и h на yScale (каждый указатель
     проверяется на NULL). xScale/yScale задаются SetSize. Применяется перед
     каждым Draw* примитивом; влияет на итоговое положение/размер всех элементов
     GUI на экране. Только математика координат.
@param x [EN] Optional X coordinate pointer / [RU] Необязательный указатель X
@param y [EN] Optional Y coordinate pointer / [RU] Необязательный указатель Y
@param w [EN] Optional width pointer / [RU] Необязательный указатель ширины
@param h [EN] Optional height pointer / [RU] Необязательный указатель высоты
================
*/
void idDeviceContext::AdjustCoords(float *x, float *y, float *w, float *h) {
	// [EN] x pointer provided? / [RU] Указатель x задан?
	if (x) {
		// [EN] Scale X coordinate by xScale. / [RU] Масштабировать координату X на xScale.
		*x *= xScale;
	}
	// [EN] y pointer provided? / [RU] Указатель y задан?
	if (y) {
		// [EN] Scale Y coordinate by yScale. / [RU] Масштабировать координату Y на yScale.
		*y *= yScale;
	}
	// [EN] width pointer provided? / [RU] Указатель ширины задан?
	if (w) {
		// [EN] Scale width by xScale. / [RU] Масштабировать ширину на xScale.
		*w *= xScale;
	}
	// [EN] height pointer provided? / [RU] Указатель высоты задан?
	if (h) {
		// [EN] Scale height by yScale. / [RU] Масштабировать высоту на yScale.
		*h *= yScale;
	}
}

/*
================
[EN] idDeviceContext::DrawStretchPic: low-level textured-quad renderer. Builds
     4 vertices and 6 indices for two triangles (indices 3,0,2 / 2,0,1):
     vertex 0=(x,y) uv(s1,t1), vertex 1=(x+w,y) uv(s2,t1),
     vertex 2=(x+w,y+h) uv(s2,t2), vertex 3=(x,y+h) uv(s1,t2); z=0, normal
     (0,0,1), tangent0=(1,0,0), tangent1=(0,1,0) so gui material shaders render
     flat. Checks GUI transform: local bool `ident = !mat.IsIdentity()` (true
     when transform is NOT identity; misleading name in original); if true,
     transforms every vertex position around `origin` by `mat` (subtract origin,
     multiply, add origin). Calls renderSystem->DrawStretchPic with 4 verts,
     6 indices, shader and passes `ident` as the final `clip` parameter
     (original quirk: clip=false for identity transform, clip=true for
     transformed quads). All GUI images/backgrounds/fonts go through this quad
     path (directly or via DrawMaterial/PaintChar); affects UI rendering only.
[RU] idDeviceContext::DrawStretchPic: низкоуровневая отрисовка текстурированного
     квада. Строит 4 вершины и 6 индексов двух треугольников (3,0,2 / 2,0,1):
     вершина 0=(x,y) uv(s1,t1), 1=(x+w,y) uv(s2,t1), 2=(x+w,y+h) uv(s2,t2),
     3=(x,y+h) uv(s1,t2); z=0, нормаль (0,0,1), tangent0=(1,0,0),
     tangent1=(0,1,0), чтобы шейдеры материалов GUI рисовали плоско. Проверяет
     трансформацию GUI: локальный bool `ident = !mat.IsIdentity()` (true, когда
     трансформация НЕ единичная; имя в оригинале вводит в заблуждение); при true
     преобразует позиции всех вершин вокруг `origin` матрицей `mat` (вычесть
     origin, умножить, прибавить origin). Вызывает
     renderSystem->DrawStretchPic с 4 вершинами, 6 индексами, shader и передаёт
     `ident` последним параметром `clip` (особенность оригинала: clip=false для
     единичной трансформации, clip=true для преобразованных квадов). Через этот
     путь идут все изображения/фоны/шрифты GUI (напрямую или через
     DrawMaterial/PaintChar); влияет только на отрисовку UI.
@param x [EN] Left position in virtual coords / [RU] Левый край в виртуальных координатах
@param y [EN] Top position / [RU] Верхняя позиция
@param w [EN] Quad width / [RU] Ширина квада
@param h [EN] Quad height / [RU] Высота квада
@param s1 [EN] Left texture U / [RU] Левая текстурная U
@param t1 [EN] Top texture V / [RU] Верхняя текстурная V
@param s2 [EN] Right texture U / [RU] Правая текстурная U
@param t2 [EN] Bottom texture V / [RU] Нижняя текстурная V
@param shader [EN] Material to draw / [RU] Материал для отрисовки
================
*/
void idDeviceContext::DrawStretchPic(float x, float y, float w, float h, float s1, float t1, float s2, float t2, const idMaterial *shader) {
	// [EN] Local array of 4 vertices for the stretched quad. / [RU] Локальный массив из 4 вершин растянутого квада.
	idDrawVert verts[4];
	// [EN] Local array of 6 triangle indices (two triangles). / [RU] Локальный массив из 6 индексов треугольников (два треугольника).
	glIndex_t indexes[6];
	// [EN] Index 0: vertex 3 (bottom-left) starts first triangle. / [RU] Индекс 0: вершина 3 (низ-лево) начинает первый треугольник.
	indexes[0] = 3;
	// [EN] Index 1: vertex 0 (top-left). / [RU] Индекс 1: вершина 0 (верх-лево).
	indexes[1] = 0;
	// [EN] Index 2: vertex 2 (bottom-right). / [RU] Индекс 2: вершина 2 (низ-право).
	indexes[2] = 2;
	// [EN] Index 3: vertex 2 (bottom-right) starts second triangle. / [RU] Индекс 3: вершина 2 (низ-право) начинает второй треугольник.
	indexes[3] = 2;
	// [EN] Index 4: vertex 0 (top-left). / [RU] Индекс 4: вершина 0 (верх-лево).
	indexes[4] = 0;
	// [EN] Index 5: vertex 1 (top-right). / [RU] Индекс 5: вершина 1 (верх-право).
	indexes[5] = 1;
	// [EN] Set vertex 0 position X to x. / [RU] Задать позицию X вершины 0 = x.
	verts[0].xyz[0] = x;
	// [EN] Set vertex 0 position Y to y. / [RU] Задать позицию Y вершины 0 = y.
	verts[0].xyz[1] = y;
	// [EN] Set vertex 0 position Z to 0. / [RU] Задать позицию Z вершины 0 = 0.
	verts[0].xyz[2] = 0;
	// [EN] Set vertex 0 texture coordinate S (U) to s1. / [RU] Задать текстурную координату S (U) вершины 0 = s1.
	verts[0].st[0] = s1;
	// [EN] Set vertex 0 texture coordinate T (V) to t1. / [RU] Задать текстурную координату T (V) вершины 0 = t1.
	verts[0].st[1] = t1;
	// [EN] Set vertex 0 normal component X to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали X вершины 0 = 0 (плоская нормаль GUI 0,0,1).
	verts[0].normal[0] = 0;
	// [EN] Set vertex 0 normal component Y to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Y вершины 0 = 0 (плоская нормаль GUI 0,0,1).
	verts[0].normal[1] = 0;
	// [EN] Set vertex 0 normal component Z to 1 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Z вершины 0 = 1 (плоская нормаль GUI 0,0,1).
	verts[0].normal[2] = 1;
	// [EN] Set vertex 0 tangent X component X to 1 (GUI quad basis). / [RU] Задать компоненту X тангента X вершины 0 = 1 (базис квада GUI).
	verts[0].tangents[0][0] = 1;
	// [EN] Set vertex 0 tangent X component Y to 0 (GUI quad basis). / [RU] Задать компоненту Y тангента X вершины 0 = 0 (базис квада GUI).
	verts[0].tangents[0][1] = 0;
	// [EN] Set vertex 0 tangent X component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента X вершины 0 = 0 (базис квада GUI).
	verts[0].tangents[0][2] = 0;
	// [EN] Set vertex 0 tangent Y component X to 0 (GUI quad basis). / [RU] Задать компоненту X тангента Y вершины 0 = 0 (базис квада GUI).
	verts[0].tangents[1][0] = 0;
	// [EN] Set vertex 0 tangent Y component Y to 1 (GUI quad basis). / [RU] Задать компоненту Y тангента Y вершины 0 = 1 (базис квада GUI).
	verts[0].tangents[1][1] = 1;
	// [EN] Set vertex 0 tangent Y component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента Y вершины 0 = 0 (базис квада GUI).
	verts[0].tangents[1][2] = 0;
	// [EN] Set vertex 1 position X to x + w. / [RU] Задать позицию X вершины 1 = x + w.
	verts[1].xyz[0] = x + w;
	// [EN] Set vertex 1 position Y to y. / [RU] Задать позицию Y вершины 1 = y.
	verts[1].xyz[1] = y;
	// [EN] Set vertex 1 position Z to 0. / [RU] Задать позицию Z вершины 1 = 0.
	verts[1].xyz[2] = 0;
	// [EN] Set vertex 1 texture coordinate S (U) to s2. / [RU] Задать текстурную координату S (U) вершины 1 = s2.
	verts[1].st[0] = s2;
	// [EN] Set vertex 1 texture coordinate T (V) to t1. / [RU] Задать текстурную координату T (V) вершины 1 = t1.
	verts[1].st[1] = t1;
	// [EN] Set vertex 1 normal component X to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали X вершины 1 = 0 (плоская нормаль GUI 0,0,1).
	verts[1].normal[0] = 0;
	// [EN] Set vertex 1 normal component Y to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Y вершины 1 = 0 (плоская нормаль GUI 0,0,1).
	verts[1].normal[1] = 0;
	// [EN] Set vertex 1 normal component Z to 1 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Z вершины 1 = 1 (плоская нормаль GUI 0,0,1).
	verts[1].normal[2] = 1;
	// [EN] Set vertex 1 tangent X component X to 1 (GUI quad basis). / [RU] Задать компоненту X тангента X вершины 1 = 1 (базис квада GUI).
	verts[1].tangents[0][0] = 1;
	// [EN] Set vertex 1 tangent X component Y to 0 (GUI quad basis). / [RU] Задать компоненту Y тангента X вершины 1 = 0 (базис квада GUI).
	verts[1].tangents[0][1] = 0;
	// [EN] Set vertex 1 tangent X component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента X вершины 1 = 0 (базис квада GUI).
	verts[1].tangents[0][2] = 0;
	// [EN] Set vertex 1 tangent Y component X to 0 (GUI quad basis). / [RU] Задать компоненту X тангента Y вершины 1 = 0 (базис квада GUI).
	verts[1].tangents[1][0] = 0;
	// [EN] Set vertex 1 tangent Y component Y to 1 (GUI quad basis). / [RU] Задать компоненту Y тангента Y вершины 1 = 1 (базис квада GUI).
	verts[1].tangents[1][1] = 1;
	// [EN] Set vertex 1 tangent Y component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента Y вершины 1 = 0 (базис квада GUI).
	verts[1].tangents[1][2] = 0;
	// [EN] Set vertex 2 position X to x + w. / [RU] Задать позицию X вершины 2 = x + w.
	verts[2].xyz[0] = x + w;
	// [EN] Set vertex 2 position Y to y + h. / [RU] Задать позицию Y вершины 2 = y + h.
	verts[2].xyz[1] = y + h;
	// [EN] Set vertex 2 position Z to 0. / [RU] Задать позицию Z вершины 2 = 0.
	verts[2].xyz[2] = 0;
	// [EN] Set vertex 2 texture coordinate S (U) to s2. / [RU] Задать текстурную координату S (U) вершины 2 = s2.
	verts[2].st[0] = s2;
	// [EN] Set vertex 2 texture coordinate T (V) to t2. / [RU] Задать текстурную координату T (V) вершины 2 = t2.
	verts[2].st[1] = t2;
	// [EN] Set vertex 2 normal component X to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали X вершины 2 = 0 (плоская нормаль GUI 0,0,1).
	verts[2].normal[0] = 0;
	// [EN] Set vertex 2 normal component Y to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Y вершины 2 = 0 (плоская нормаль GUI 0,0,1).
	verts[2].normal[1] = 0;
	// [EN] Set vertex 2 normal component Z to 1 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Z вершины 2 = 1 (плоская нормаль GUI 0,0,1).
	verts[2].normal[2] = 1;
	// [EN] Set vertex 2 tangent X component X to 1 (GUI quad basis). / [RU] Задать компоненту X тангента X вершины 2 = 1 (базис квада GUI).
	verts[2].tangents[0][0] = 1;
	// [EN] Set vertex 2 tangent X component Y to 0 (GUI quad basis). / [RU] Задать компоненту Y тангента X вершины 2 = 0 (базис квада GUI).
	verts[2].tangents[0][1] = 0;
	// [EN] Set vertex 2 tangent X component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента X вершины 2 = 0 (базис квада GUI).
	verts[2].tangents[0][2] = 0;
	// [EN] Set vertex 2 tangent Y component X to 0 (GUI quad basis). / [RU] Задать компоненту X тангента Y вершины 2 = 0 (базис квада GUI).
	verts[2].tangents[1][0] = 0;
	// [EN] Set vertex 2 tangent Y component Y to 1 (GUI quad basis). / [RU] Задать компоненту Y тангента Y вершины 2 = 1 (базис квада GUI).
	verts[2].tangents[1][1] = 1;
	// [EN] Set vertex 2 tangent Y component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента Y вершины 2 = 0 (базис квада GUI).
	verts[2].tangents[1][2] = 0;
	// [EN] Set vertex 3 position X to x. / [RU] Задать позицию X вершины 3 = x.
	verts[3].xyz[0] = x;
	// [EN] Set vertex 3 position Y to y + h. / [RU] Задать позицию Y вершины 3 = y + h.
	verts[3].xyz[1] = y + h;
	// [EN] Set vertex 3 position Z to 0. / [RU] Задать позицию Z вершины 3 = 0.
	verts[3].xyz[2] = 0;
	// [EN] Set vertex 3 texture coordinate S (U) to s1. / [RU] Задать текстурную координату S (U) вершины 3 = s1.
	verts[3].st[0] = s1;
	// [EN] Set vertex 3 texture coordinate T (V) to t2. / [RU] Задать текстурную координату T (V) вершины 3 = t2.
	verts[3].st[1] = t2;
	// [EN] Set vertex 3 normal component X to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали X вершины 3 = 0 (плоская нормаль GUI 0,0,1).
	verts[3].normal[0] = 0;
	// [EN] Set vertex 3 normal component Y to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Y вершины 3 = 0 (плоская нормаль GUI 0,0,1).
	verts[3].normal[1] = 0;
	// [EN] Set vertex 3 normal component Z to 1 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Z вершины 3 = 1 (плоская нормаль GUI 0,0,1).
	verts[3].normal[2] = 1;
	// [EN] Set vertex 3 tangent X component X to 1 (GUI quad basis). / [RU] Задать компоненту X тангента X вершины 3 = 1 (базис квада GUI).
	verts[3].tangents[0][0] = 1;
	// [EN] Set vertex 3 tangent X component Y to 0 (GUI quad basis). / [RU] Задать компоненту Y тангента X вершины 3 = 0 (базис квада GUI).
	verts[3].tangents[0][1] = 0;
	// [EN] Set vertex 3 tangent X component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента X вершины 3 = 0 (базис квада GUI).
	verts[3].tangents[0][2] = 0;
	// [EN] Set vertex 3 tangent Y component X to 0 (GUI quad basis). / [RU] Задать компоненту X тангента Y вершины 3 = 0 (базис квада GUI).
	verts[3].tangents[1][0] = 0;
	// [EN] Set vertex 3 tangent Y component Y to 1 (GUI quad basis). / [RU] Задать компоненту Y тангента Y вершины 3 = 1 (базис квада GUI).
	verts[3].tangents[1][1] = 1;
	// [EN] Set vertex 3 tangent Y component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента Y вершины 3 = 0 (базис квада GUI).
	verts[3].tangents[1][2] = 0;

	// [EN] Local bool ident (misnamed): true when GUI transform matrix mat is NOT identity (vertices need transform). / [RU] Локальный bool ident (неудачное имя): true, если матрица трансформации GUI mat НЕ единичная (вершины надо преобразовать).
	bool ident = !mat.IsIdentity();
	// [EN] If transform active, transform all four vertex positions below. / [RU] Если трансформация активна, преобразовать позиции всех четырёх вершин ниже.
	if ( ident ) {
		// [EN] Transform vertex 0: subtract GUI transform origin before matrix multiply. / [RU] Преобразовать вершину 0: вычесть origin трансформации GUI перед умножением на матрицу.
		verts[0].xyz -= origin;
		// [EN] Transform vertex 0: rotate/scale position by GUI matrix mat. / [RU] Преобразовать вершину 0: повернуть/масштабировать позицию матрицей GUI mat.
		verts[0].xyz *= mat;
		// [EN] Transform vertex 0: add GUI transform origin back after matrix multiply. / [RU] Преобразовать вершину 0: прибавить origin трансформации GUI после умножения на матрицу.
		verts[0].xyz += origin;
		// [EN] Transform vertex 1: subtract GUI transform origin before matrix multiply. / [RU] Преобразовать вершину 1: вычесть origin трансформации GUI перед умножением на матрицу.
		verts[1].xyz -= origin;
		// [EN] Transform vertex 1: rotate/scale position by GUI matrix mat. / [RU] Преобразовать вершину 1: повернуть/масштабировать позицию матрицей GUI mat.
		verts[1].xyz *= mat;
		// [EN] Transform vertex 1: add GUI transform origin back after matrix multiply. / [RU] Преобразовать вершину 1: прибавить origin трансформации GUI после умножения на матрицу.
		verts[1].xyz += origin;
		// [EN] Transform vertex 2: subtract GUI transform origin before matrix multiply. / [RU] Преобразовать вершину 2: вычесть origin трансформации GUI перед умножением на матрицу.
		verts[2].xyz -= origin;
		// [EN] Transform vertex 2: rotate/scale position by GUI matrix mat. / [RU] Преобразовать вершину 2: повернуть/масштабировать позицию матрицей GUI mat.
		verts[2].xyz *= mat;
		// [EN] Transform vertex 2: add GUI transform origin back after matrix multiply. / [RU] Преобразовать вершину 2: прибавить origin трансформации GUI после умножения на матрицу.
		verts[2].xyz += origin;
		// [EN] Transform vertex 3: subtract GUI transform origin before matrix multiply. / [RU] Преобразовать вершину 3: вычесть origin трансформации GUI перед умножением на матрицу.
		verts[3].xyz -= origin;
		// [EN] Transform vertex 3: rotate/scale position by GUI matrix mat. / [RU] Преобразовать вершину 3: повернуть/масштабировать позицию матрицей GUI mat.
		verts[3].xyz *= mat;
		// [EN] Transform vertex 3: add GUI transform origin back after matrix multiply. / [RU] Преобразовать вершину 3: прибавить origin трансформации GUI после умножения на матрицу.
		verts[3].xyz += origin;
	}

	// [EN] Submit quad to renderSystem: 4 verts, 6 indices, material shader; last arg `ident` is passed as RenderSystem clip flag (original quirk). / [RU] Отправить квад в renderSystem: 4 вершины, 6 индексов, материал shader; последний аргумент `ident` передаётся как флаг clip рендерера (особенность оригинала).
	renderSystem->DrawStretchPic( &verts[0], &indexes[0], 4, 6, shader, ident );

}


/*
================
[EN] idDeviceContext::DrawMaterial: draws a material/texture rectangle with
     RGBA tint and UV scale factors. Calls renderSystem->SetColor(color);
     handles negative scalex/scaley by flipping w/h sign and making scale
     positive; then if w<0 mirrors U coordinates (s0=scalex,s1=0) and flips w
     positive, otherwise s0=0,s1=scalex; same for h with V (t0/t1) using scaley.
     Calls ClippedCoords(x,y,w,h,s0,t0,s1,t1): if fully clipped returns early;
     AdjustCoords converts virtual->screen; finally calls DrawStretchPic quad.
     Used for GUI images/backgrounds/material rectangles; affects only UI.
[RU] idDeviceContext::DrawMaterial: рисует прямоугольник материала/текстуры с
     цветом RGBA и масштабом UV. Вызывает renderSystem->SetColor(color);
     обрабатывает отрицательные scalex/scaley, меняя знак w/h и делая масштаб
     положительным; затем при w<0 зеркалит U (s0=scalex,s1=0) и делает w
     положительным, иначе s0=0,s1=scalex; аналогично h с V (t0/t1) и scaley.
     Вызывает ClippedCoords(x,y,w,h,s0,t0,s1,t1): при полной обрезке ранний
     выход; AdjustCoords переводит виртуальные координаты в экранные; наконец
     DrawStretchPic. Используется для изображений/фонов GUI; влияет только на UI.
@param x [EN] Left virtual X / [RU] Левый виртуальный X
@param y [EN] Top virtual Y / [RU] Верхний виртуальный Y
@param w [EN] Width (negative mirrors horizontally) / [RU] Ширина (отрицательная зеркалит по горизонтали)
@param h [EN] Height (negative mirrors vertically) / [RU] Высота (отрицательная зеркалит по вертикали)
@param mat [EN] Material to draw / [RU] Материал для отрисовки
@param color [EN] RGBA tint / [RU] Оттенок RGBA
@param scalex [EN] Horizontal UV scale (default 1) / [RU] Масштаб U (по умолчанию 1)
@param scaley [EN] Vertical UV scale (default 1) / [RU] Масштаб V (по умолчанию 1)
================
*/
void idDeviceContext::DrawMaterial(float x, float y, float w, float h, const idMaterial *mat, const idVec4 &color, float scalex, float scaley) {

	// [EN] Set current render color/tint for the draw. / [RU] Задать текущий цвет/оттенок рендера для отрисовки.
	renderSystem->SetColor(color);

	// [EN] Local variables: texture coordinates corners s0,t0 (top-left) and s1,t1 (bottom-right) after UV scaling/mirroring. / [RU] Локальные переменные: углы текстурных координат s0,t0 (верх-лево) и s1,t1 (низ-право) после масштаба/зеркалирования UV.
	float	s0, s1, t0, t1;
//
//  handle negative scales as well
	// [EN] Existing comments "handle negative scales as well" / "flip about vertical" nearby translated: negative X UV scale mirrors width; make w and scalex positive. / [RU] Перевод соседних комментариев «handle negative scales as well» / «flip about vertical»: отрицательный масштаб X зеркалит ширину; сделать w и scalex положительными.
	if ( scalex < 0 )
	{
		// [EN] Flip width sign for mirrored texture. / [RU] Сменить знак ширины для зеркальной текстуры.
		w *= -1;
		// [EN] Flip X scale sign to positive magnitude. / [RU] Сменить знак масштаба X на положительный.
		scalex *= -1;
	}
	// [EN] Negative Y UV scale mirrors height; make h and scaley positive. / [RU] Отрицательный масштаб Y зеркалит высоту; сделать h и scaley положительными.
	if ( scaley < 0 )
	{
		// [EN] Flip height sign for mirrored texture. / [RU] Сменить знак высоты для зеркальной текстуры.
		h *= -1;
		// [EN] Flip Y scale sign to positive magnitude. / [RU] Сменить знак масштаба Y на положительный.
		scaley *= -1;
	}
//
	// [EN] Existing comment "flip about vertical": if width still negative (original request mirrored horizontally), make positive and swap U range (s0=1*scalex..s1=0). / [RU] Существующий комментарий «flip about vertical»: если ширина всё ещё отрицательна (исходный запрос зеркален по горизонтали), сделать положительной и развернуть диапазон U (s0=1*scalex..s1=0).
	if( w < 0 ) {	// flip about vertical
		// [EN] Make width positive. / [RU] Сделать ширину положительной.
		w  = -w;
		// [EN] Mirrored right-to-left U: s0 at full scaled U. / [RU] Зеркальная U справа налево: s0 на полном масштабированном U.
		s0 = 1 * scalex;
		// [EN] Left U = 0. / [RU] Левая U = 0.
		s1 = 0;
	}
	// [EN] Non-mirrored horizontal U range 0..scalex. / [RU] Обычный горизонтальный диапазон U 0..scalex.
	else {
		// [EN] Left U = 0. / [RU] Левая U = 0.
		s0 = 0;
		// [EN] Right U = 1 * scalex. / [RU] Правая U = 1 * scalex.
		s1 = 1 * scalex;
	}

	// [EN] Existing comment "flip about horizontal": if height negative, make positive and invert V range (t0=scaley..t1=0). / [RU] Существующий комментарий «flip about horizontal»: если высота отрицательна, сделать положительной и инвертировать диапазон V (t0=scaley..t1=0).
	if( h < 0 ) {	// flip about horizontal
		// [EN] Make height positive. / [RU] Сделать высоту положительной.
		h  = -h;
		// [EN] Mirrored top V at full scaled V. / [RU] Зеркальная верхняя V на полном масштабированном V.
		t0 = 1 * scaley;
		// [EN] Bottom V = 0. / [RU] Нижняя V = 0.
		t1 = 0;
	}
	// [EN] Normal vertical V range 0..scaley. / [RU] Обычный вертикальный диапазон V 0..scaley.
	else {
		// [EN] Top V = 0. / [RU] Верхняя V = 0.
		t0 = 0;
		// [EN] Bottom V = scaley. / [RU] Нижняя V = scaley.
		t1 = 1 * scaley;
	}

	// [EN] Clip rectangle and remap texture UVs; if fully clipped (true) skip drawing. / [RU] Обрезать прямоугольник и переназначить UV; если полностью обрезано (true), пропустить отрисовку.
	if ( ClippedCoords( &x, &y, &w, &h, &s0, &t0, &s1, &t1 ) ) {
		// [EN] Fully clipped: render nothing. / [RU] Полностью обрезано: ничего не рисовать.
		return;
	}

	// [EN] Convert virtual coords/sizes to screen pixels via xScale/yScale. / [RU] Перевести виртуальные координаты/размеры в пиксели через xScale/yScale.
	AdjustCoords(&x, &y, &w, &h);

	// [EN] Submit textured quad with computed screen rect, UVs and material. / [RU] Отправить текстурированный квад с вычисленными экранными координатами, UV и материалом.
	DrawStretchPic( x, y, w, h, s0, t0, s1, t1, mat);
}

/*
================
[EN] idDeviceContext::DrawMaterialRotated: rotated variant of DrawMaterial
     used for sprites/rotated images (e.g. BearShoot sprites, turrets). Same
     logic: SetColor; handle negative scalex/scaley signs; mirror U/V ranges
     via w/h sign; NOTE clipping (`ClippedCoords`) is applied only when angle
     == 0.0f (axis-aligned); for nonzero angle clipping is skipped in original.
     Then AdjustCoords and calls DrawStretchPicRotated with computed UVs and
     angle in radians. Affects visible rotated GUI graphics only.
[RU] idDeviceContext::DrawMaterialRotated: повёрнутый вариант DrawMaterial для
     спрайтов/повёрнутых изображений (например, спрайты BearShoot, турели). Та же
     логика: SetColor; обработка отрицательных scalex/scaley; зеркалирование
     U/V через знак w/h; ПРИМЕЧАНИЕ: отсечение (`ClippedCoords`) применяется
     только при angle == 0.0f (осевое); при ненулевом угле в оригинале отсечение
     пропускается. Затем AdjustCoords и вызов DrawStretchPicRotated с UV и углом
     в радианах. Влияет только на видимую повёрнутую графику GUI.
@param x [EN] Left virtual X / [RU] Левый виртуальный X
@param y [EN] Top virtual Y / [RU] Верхний виртуальный Y
@param w [EN] Width (negative mirrors horizontally) / [RU] Ширина (отрицательная зеркалит)
@param h [EN] Height (negative mirrors vertically) / [RU] Высота (отрицательная зеркалит)
@param mat [EN] Material / [RU] Материал
@param color [EN] RGBA tint / [RU] Оттенок RGBA
@param scalex [EN] Horizontal UV scale / [RU] Масштаб U
@param scaley [EN] Vertical UV scale / [RU] Масштаб V
@param angle [EN] Rotation around center in radians / [RU] Поворот вокруг центра в радианах
================
*/
void idDeviceContext::DrawMaterialRotated(float x, float y, float w, float h, const idMaterial *mat, const idVec4 &color, float scalex, float scaley, float angle) {

	// [EN] Set render tint color. / [RU] Задать цвет/оттенок рендера.
	renderSystem->SetColor(color);

	// [EN] Local texture corner coordinates s0,t0,s1,t1. / [RU] Локальные углы текстуры s0,t0,s1,t1.
	float	s0, s1, t0, t1;
	//
	//  handle negative scales as well
	// [EN] Existing comments "handle negative scales" nearby: negative X scale mirrors width; flip w and scalex signs. / [RU] Соседние комментарии «handle negative scales»: отрицательный масштаб X зеркалит ширину; сменить знаки w и scalex.
	if ( scalex < 0 )
	{
		// [EN] Flip width sign. / [RU] Сменить знак ширины.
		w *= -1;
		// [EN] Make scalex positive. / [RU] Сделать scalex положительным.
		scalex *= -1;
	}
	// [EN] Negative Y scale mirrors height; flip h/scaley signs. / [RU] Отрицательный масштаб Y зеркалит высоту; сменить знаки h/scaley.
	if ( scaley < 0 )
	{
		// [EN] Flip height sign. / [RU] Сменить знак высоты.
		h *= -1;
		// [EN] Make scaley positive. / [RU] Сделать scaley положительным.
		scaley *= -1;
	}
	//
	// [EN] Mirrored horizontal U range when width negative; make width positive. / [RU] Зеркальный горизонтальный диапазон U при отрицательной ширине; ширина становится положительной.
	if( w < 0 ) {	// flip about vertical
		// [EN] Make w positive. / [RU] Сделать w положительной.
		w  = -w;
		// [EN] Mirrored left U = scalex. / [RU] Зеркальная левая U = scalex.
		s0 = 1 * scalex;
		// [EN] Mirrored right U = 0. / [RU] Зеркальная правая U = 0.
		s1 = 0;
	}
	// [EN] Normal U range 0..scalex. / [RU] Обычный диапазон U 0..scalex.
	else {
		// [EN] Left U = 0. / [RU] Левая U = 0.
		s0 = 0;
		// [EN] Right U = scalex. / [RU] Правая U = scalex.
		s1 = 1 * scalex;
	}

	// [EN] Mirrored vertical V range when height negative; make height positive. / [RU] Зеркальный вертикальный диапазон V при отрицательной высоте; высота положительна.
	if( h < 0 ) {	// flip about horizontal
		// [EN] Make h positive. / [RU] Сделать h положительной.
		h  = -h;
		// [EN] Mirrored top V = scaley. / [RU] Зеркальная верхняя V = scaley.
		t0 = 1 * scaley;
		// [EN] Mirrored bottom V = 0. / [RU] Зеркальная нижняя V = 0.
		t1 = 0;
	}
	// [EN] Normal V range 0..scaley. / [RU] Обычный диапазон V 0..scaley.
	else {
		// [EN] Top V = 0. / [RU] Верхняя V = 0.
		t0 = 0;
		// [EN] Bottom V = scaley. / [RU] Нижняя V = scaley.
		t1 = 1 * scaley;
	}

	// [EN] Clip/remap UVs only when angle is exactly 0; rotated quads skip clipping in original (clipping disabled for rotated calls). / [RU] Обрезать/переназначить UV только при angle == 0; повёрнутые квады в оригинале пропускают отсечение (отсечение отключено для повёрнутых вызовов).
	if ( angle == 0.0f && ClippedCoords( &x, &y, &w, &h, &s0, &t0, &s1, &t1 ) ) {
		// [EN] Fully clipped axis-aligned rect: skip drawing. / [RU] Полностью обрезанный осевой прямоугольник: пропустить отрисовку.
		return;
	}

	// [EN] Convert virtual coords to screen pixels. / [RU] Перевести виртуальные координаты в пиксели.
	AdjustCoords(&x, &y, &w, &h);

	// [EN] Draw rotated textured quad via DrawStretchPicRotated with computed UVs/radians angle. / [RU] Нарисовать повёрнутый текстурированный квад через DrawStretchPicRotated с UV и углом в радианах.
	DrawStretchPicRotated( x, y, w, h, s0, t0, s1, t1, mat, angle);
}

/*
================
[EN] idDeviceContext::DrawStretchPicRotated: builds a textured quad like
     DrawStretchPic (4 vertices/6 indices, UVs s1,t1..s2,t2, flat normal,
     tangents) and optionally applies the GUI transform mat/origin (ident =
     !mat.IsIdentity). Then rotates the quad around its own center: computes
     origTrans = (x+w/2, y+h/2, 0), builds identity 4x4 rotz with 2D rotation
     entries [0][0]=cos(angle), [0][1]=sin(angle), [1][0]=-sin(angle),
     [1][1]=cos(angle) using idMath::Sin/Cos, and for each of 4 vertices:
     subtract origTrans, transform by rotz, add origTrans back. Finishes with
     renderSystem->DrawStretchPic(..., shader, (angle==0.0f)?false:true) where
     the last bool is the renderer `clip` flag (original quirk: no clip for
     angle 0, clip for rotated). Used by DrawMaterialRotated / BearShoot
     turret/bear/arrow sprites etc.; affects rotated GUI images only.
[RU] idDeviceContext::DrawStretchPicRotated: строит текстурированный квад как
     DrawStretchPic (4 вершины/6 индексов, UV s1,t1..s2,t2, плоская нормаль,
     тангенты) и при необходимости применяет трансформацию GUI mat/origin
     (ident = !mat.IsIdentity). Затем вращает квад вокруг собственного центра:
     origTrans = (x+w/2, y+h/2, 0), создаёт единичную 4x4 rotz с элементами
     2D-поворота [0][0]=cos(angle), [0][1]=sin(angle), [1][0]=-sin(angle),
     [1][1]=cos(angle) через idMath::Sin/Cos, и для каждой из 4 вершин:
     вычитает origTrans, умножает на rotz, прибавляет origTrans. В конце
     renderSystem->DrawStretchPic(..., shader, (angle==0.0f)?false:true), где
     последний bool — флаг `clip` рендерера (особенность оригинала: нет clip при
     угле 0, clip при повороте). Используется DrawMaterialRotated / спрайтами
     турели/медведя/ветра BearShoot; влияет только на повёрнутые изображения GUI.
@param x [EN] Left virtual X / [RU] Левый виртуальный X
@param y [EN] Top virtual Y / [RU] Верхний виртуальный Y
@param w [EN] Quad width / [RU] Ширина квада
@param h [EN] Quad height / [RU] Высота квада
@param s1 [EN] Left texture U / [RU] Левая U
@param t1 [EN] Top texture V / [RU] Верхняя V
@param s2 [EN] Right texture U / [RU] Правая U
@param t2 [EN] Bottom texture V / [RU] Нижняя V
@param shader [EN] Material to draw / [RU] Материал для отрисовки
@param angle [EN] Rotation around center in radians / [RU] Поворот вокруг центра в радианах
================
*/
void idDeviceContext::DrawStretchPicRotated(float x, float y, float w, float h, float s1, float t1, float s2, float t2, const idMaterial *shader, float angle) {

	// [EN] Local array of 4 textured quad vertices. / [RU] Локальный массив из 4 вершин текстурированного квада.
	idDrawVert verts[4];
	// [EN] Local array of 6 triangle indices. / [RU] Локальный массив из 6 индексов треугольников.
	glIndex_t indexes[6];
	// [EN] First triangle index start: vertex 3 (bottom-left). / [RU] Начало первого треугольника: вершина 3 (низ-лево).
	indexes[0] = 3;
	// [EN] First triangle vertex 0 (top-left). / [RU] Первый треугольник вершина 0 (верх-лево).
	indexes[1] = 0;
	// [EN] First triangle vertex 2 (bottom-right). / [RU] Первый треугольник вершина 2 (низ-право).
	indexes[2] = 2;
	// [EN] Second triangle: vertex 2 (bottom-right). / [RU] Второй треугольник: вершина 2 (низ-право).
	indexes[3] = 2;
	// [EN] Second triangle: vertex 0 (top-left). / [RU] Второй треугольник: вершина 0 (верх-лево).
	indexes[4] = 0;
	// [EN] Second triangle: vertex 1 (top-right). / [RU] Второй треугольник: вершина 1 (верх-право).
	indexes[5] = 1;
	// [EN] Set vertex 0 position X to x. / [RU] Задать позицию X вершины 0 = x.
	verts[0].xyz[0] = x;
	// [EN] Set vertex 0 position Y to y. / [RU] Задать позицию Y вершины 0 = y.
	verts[0].xyz[1] = y;
	// [EN] Set vertex 0 position Z to 0. / [RU] Задать позицию Z вершины 0 = 0.
	verts[0].xyz[2] = 0;
	// [EN] Set vertex 0 texture coordinate S (U) to s1. / [RU] Задать текстурную координату S (U) вершины 0 = s1.
	verts[0].st[0] = s1;
	// [EN] Set vertex 0 texture coordinate T (V) to t1. / [RU] Задать текстурную координату T (V) вершины 0 = t1.
	verts[0].st[1] = t1;
	// [EN] Set vertex 0 normal component X to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали X вершины 0 = 0 (плоская нормаль GUI 0,0,1).
	verts[0].normal[0] = 0;
	// [EN] Set vertex 0 normal component Y to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Y вершины 0 = 0 (плоская нормаль GUI 0,0,1).
	verts[0].normal[1] = 0;
	// [EN] Set vertex 0 normal component Z to 1 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Z вершины 0 = 1 (плоская нормаль GUI 0,0,1).
	verts[0].normal[2] = 1;
	// [EN] Set vertex 0 tangent X component X to 1 (GUI quad basis). / [RU] Задать компоненту X тангента X вершины 0 = 1 (базис квада GUI).
	verts[0].tangents[0][0] = 1;
	// [EN] Set vertex 0 tangent X component Y to 0 (GUI quad basis). / [RU] Задать компоненту Y тангента X вершины 0 = 0 (базис квада GUI).
	verts[0].tangents[0][1] = 0;
	// [EN] Set vertex 0 tangent X component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента X вершины 0 = 0 (базис квада GUI).
	verts[0].tangents[0][2] = 0;
	// [EN] Set vertex 0 tangent Y component X to 0 (GUI quad basis). / [RU] Задать компоненту X тангента Y вершины 0 = 0 (базис квада GUI).
	verts[0].tangents[1][0] = 0;
	// [EN] Set vertex 0 tangent Y component Y to 1 (GUI quad basis). / [RU] Задать компоненту Y тангента Y вершины 0 = 1 (базис квада GUI).
	verts[0].tangents[1][1] = 1;
	// [EN] Set vertex 0 tangent Y component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента Y вершины 0 = 0 (базис квада GUI).
	verts[0].tangents[1][2] = 0;
	// [EN] Set vertex 1 position X to x + w. / [RU] Задать позицию X вершины 1 = x + w.
	verts[1].xyz[0] = x + w;
	// [EN] Set vertex 1 position Y to y. / [RU] Задать позицию Y вершины 1 = y.
	verts[1].xyz[1] = y;
	// [EN] Set vertex 1 position Z to 0. / [RU] Задать позицию Z вершины 1 = 0.
	verts[1].xyz[2] = 0;
	// [EN] Set vertex 1 texture coordinate S (U) to s2. / [RU] Задать текстурную координату S (U) вершины 1 = s2.
	verts[1].st[0] = s2;
	// [EN] Set vertex 1 texture coordinate T (V) to t1. / [RU] Задать текстурную координату T (V) вершины 1 = t1.
	verts[1].st[1] = t1;
	// [EN] Set vertex 1 normal component X to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали X вершины 1 = 0 (плоская нормаль GUI 0,0,1).
	verts[1].normal[0] = 0;
	// [EN] Set vertex 1 normal component Y to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Y вершины 1 = 0 (плоская нормаль GUI 0,0,1).
	verts[1].normal[1] = 0;
	// [EN] Set vertex 1 normal component Z to 1 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Z вершины 1 = 1 (плоская нормаль GUI 0,0,1).
	verts[1].normal[2] = 1;
	// [EN] Set vertex 1 tangent X component X to 1 (GUI quad basis). / [RU] Задать компоненту X тангента X вершины 1 = 1 (базис квада GUI).
	verts[1].tangents[0][0] = 1;
	// [EN] Set vertex 1 tangent X component Y to 0 (GUI quad basis). / [RU] Задать компоненту Y тангента X вершины 1 = 0 (базис квада GUI).
	verts[1].tangents[0][1] = 0;
	// [EN] Set vertex 1 tangent X component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента X вершины 1 = 0 (базис квада GUI).
	verts[1].tangents[0][2] = 0;
	// [EN] Set vertex 1 tangent Y component X to 0 (GUI quad basis). / [RU] Задать компоненту X тангента Y вершины 1 = 0 (базис квада GUI).
	verts[1].tangents[1][0] = 0;
	// [EN] Set vertex 1 tangent Y component Y to 1 (GUI quad basis). / [RU] Задать компоненту Y тангента Y вершины 1 = 1 (базис квада GUI).
	verts[1].tangents[1][1] = 1;
	// [EN] Set vertex 1 tangent Y component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента Y вершины 1 = 0 (базис квада GUI).
	verts[1].tangents[1][2] = 0;
	// [EN] Set vertex 2 position X to x + w. / [RU] Задать позицию X вершины 2 = x + w.
	verts[2].xyz[0] = x + w;
	// [EN] Set vertex 2 position Y to y + h. / [RU] Задать позицию Y вершины 2 = y + h.
	verts[2].xyz[1] = y + h;
	// [EN] Set vertex 2 position Z to 0. / [RU] Задать позицию Z вершины 2 = 0.
	verts[2].xyz[2] = 0;
	// [EN] Set vertex 2 texture coordinate S (U) to s2. / [RU] Задать текстурную координату S (U) вершины 2 = s2.
	verts[2].st[0] = s2;
	// [EN] Set vertex 2 texture coordinate T (V) to t2. / [RU] Задать текстурную координату T (V) вершины 2 = t2.
	verts[2].st[1] = t2;
	// [EN] Set vertex 2 normal component X to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали X вершины 2 = 0 (плоская нормаль GUI 0,0,1).
	verts[2].normal[0] = 0;
	// [EN] Set vertex 2 normal component Y to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Y вершины 2 = 0 (плоская нормаль GUI 0,0,1).
	verts[2].normal[1] = 0;
	// [EN] Set vertex 2 normal component Z to 1 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Z вершины 2 = 1 (плоская нормаль GUI 0,0,1).
	verts[2].normal[2] = 1;
	// [EN] Set vertex 2 tangent X component X to 1 (GUI quad basis). / [RU] Задать компоненту X тангента X вершины 2 = 1 (базис квада GUI).
	verts[2].tangents[0][0] = 1;
	// [EN] Set vertex 2 tangent X component Y to 0 (GUI quad basis). / [RU] Задать компоненту Y тангента X вершины 2 = 0 (базис квада GUI).
	verts[2].tangents[0][1] = 0;
	// [EN] Set vertex 2 tangent X component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента X вершины 2 = 0 (базис квада GUI).
	verts[2].tangents[0][2] = 0;
	// [EN] Set vertex 2 tangent Y component X to 0 (GUI quad basis). / [RU] Задать компоненту X тангента Y вершины 2 = 0 (базис квада GUI).
	verts[2].tangents[1][0] = 0;
	// [EN] Set vertex 2 tangent Y component Y to 1 (GUI quad basis). / [RU] Задать компоненту Y тангента Y вершины 2 = 1 (базис квада GUI).
	verts[2].tangents[1][1] = 1;
	// [EN] Set vertex 2 tangent Y component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента Y вершины 2 = 0 (базис квада GUI).
	verts[2].tangents[1][2] = 0;
	// [EN] Set vertex 3 position X to x. / [RU] Задать позицию X вершины 3 = x.
	verts[3].xyz[0] = x;
	// [EN] Set vertex 3 position Y to y + h. / [RU] Задать позицию Y вершины 3 = y + h.
	verts[3].xyz[1] = y + h;
	// [EN] Set vertex 3 position Z to 0. / [RU] Задать позицию Z вершины 3 = 0.
	verts[3].xyz[2] = 0;
	// [EN] Set vertex 3 texture coordinate S (U) to s1. / [RU] Задать текстурную координату S (U) вершины 3 = s1.
	verts[3].st[0] = s1;
	// [EN] Set vertex 3 texture coordinate T (V) to t2. / [RU] Задать текстурную координату T (V) вершины 3 = t2.
	verts[3].st[1] = t2;
	// [EN] Set vertex 3 normal component X to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали X вершины 3 = 0 (плоская нормаль GUI 0,0,1).
	verts[3].normal[0] = 0;
	// [EN] Set vertex 3 normal component Y to 0 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Y вершины 3 = 0 (плоская нормаль GUI 0,0,1).
	verts[3].normal[1] = 0;
	// [EN] Set vertex 3 normal component Z to 1 (flat GUI normal is 0,0,1). / [RU] Задать компоненту нормали Z вершины 3 = 1 (плоская нормаль GUI 0,0,1).
	verts[3].normal[2] = 1;
	// [EN] Set vertex 3 tangent X component X to 1 (GUI quad basis). / [RU] Задать компоненту X тангента X вершины 3 = 1 (базис квада GUI).
	verts[3].tangents[0][0] = 1;
	// [EN] Set vertex 3 tangent X component Y to 0 (GUI quad basis). / [RU] Задать компоненту Y тангента X вершины 3 = 0 (базис квада GUI).
	verts[3].tangents[0][1] = 0;
	// [EN] Set vertex 3 tangent X component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента X вершины 3 = 0 (базис квада GUI).
	verts[3].tangents[0][2] = 0;
	// [EN] Set vertex 3 tangent Y component X to 0 (GUI quad basis). / [RU] Задать компоненту X тангента Y вершины 3 = 0 (базис квада GUI).
	verts[3].tangents[1][0] = 0;
	// [EN] Set vertex 3 tangent Y component Y to 1 (GUI quad basis). / [RU] Задать компоненту Y тангента Y вершины 3 = 1 (базис квада GUI).
	verts[3].tangents[1][1] = 1;
	// [EN] Set vertex 3 tangent Y component Z to 0 (GUI quad basis). / [RU] Задать компоненту Z тангента Y вершины 3 = 0 (базис квада GUI).
	verts[3].tangents[1][2] = 0;

	// [EN] Local bool ident (misnamed): true when GUI transform matrix mat is NOT identity. / [RU] Локальный bool ident (неудачное имя): true, если матрица трансформации GUI mat НЕ единичная.
	bool ident = !mat.IsIdentity();
	// [EN] If transformed, apply mat around origin to all quad verts before rotation. / [RU] Если трансформация задана, применить mat вокруг origin ко всем вершинам до поворота.
	if ( ident ) {
		// [EN] Transform vertex 0: subtract GUI transform origin before matrix multiply. / [RU] Преобразовать вершину 0: вычесть origin трансформации GUI перед умножением на матрицу.
		verts[0].xyz -= origin;
		// [EN] Transform vertex 0: rotate/scale position by GUI matrix mat. / [RU] Преобразовать вершину 0: повернуть/масштабировать позицию матрицей GUI mat.
		verts[0].xyz *= mat;
		// [EN] Transform vertex 0: add GUI transform origin back after matrix multiply. / [RU] Преобразовать вершину 0: прибавить origin трансформации GUI после умножения на матрицу.
		verts[0].xyz += origin;
		// [EN] Transform vertex 1: subtract GUI transform origin before matrix multiply. / [RU] Преобразовать вершину 1: вычесть origin трансформации GUI перед умножением на матрицу.
		verts[1].xyz -= origin;
		// [EN] Transform vertex 1: rotate/scale position by GUI matrix mat. / [RU] Преобразовать вершину 1: повернуть/масштабировать позицию матрицей GUI mat.
		verts[1].xyz *= mat;
		// [EN] Transform vertex 1: add GUI transform origin back after matrix multiply. / [RU] Преобразовать вершину 1: прибавить origin трансформации GUI после умножения на матрицу.
		verts[1].xyz += origin;
		// [EN] Transform vertex 2: subtract GUI transform origin before matrix multiply. / [RU] Преобразовать вершину 2: вычесть origin трансформации GUI перед умножением на матрицу.
		verts[2].xyz -= origin;
		// [EN] Transform vertex 2: rotate/scale position by GUI matrix mat. / [RU] Преобразовать вершину 2: повернуть/масштабировать позицию матрицей GUI mat.
		verts[2].xyz *= mat;
		// [EN] Transform vertex 2: add GUI transform origin back after matrix multiply. / [RU] Преобразовать вершину 2: прибавить origin трансформации GUI после умножения на матрицу.
		verts[2].xyz += origin;
		// [EN] Transform vertex 3: subtract GUI transform origin before matrix multiply. / [RU] Преобразовать вершину 3: вычесть origin трансформации GUI перед умножением на матрицу.
		verts[3].xyz -= origin;
		// [EN] Transform vertex 3: rotate/scale position by GUI matrix mat. / [RU] Преобразовать вершину 3: повернуть/масштабировать позицию матрицей GUI mat.
		verts[3].xyz *= mat;
		// [EN] Transform vertex 3: add GUI transform origin back after matrix multiply. / [RU] Преобразовать вершину 3: прибавить origin трансформации GUI после умножения на матрицу.
		verts[3].xyz += origin;
	}

	//Generate a translation so we can translate to the center of the image rotate and draw
	// [EN] Existing comment "Generate a translation so we can translate to the center of the image rotate and draw" above translated: local translation vector to quad center. / [RU] Перевод существующего комментария «Generate a translation...» выше: локальный вектор сдвига к центру квада.
	idVec3 origTrans;
	// [EN] Center X = left + half width. / [RU] Центр X = левый край + половина ширины.
	origTrans.x = x+(w/2);
	// [EN] Center Y = top + half height. / [RU] Центр Y = верх + половина высоты.
	origTrans.y = y+(h/2);
	// [EN] Center Z = 0 (2D plane). / [RU] Центр Z = 0 (2D-плоскость).
	origTrans.z = 0;


	//Rotate the verts about the z axis before drawing them
	// [EN] Existing comment "Rotate the verts about the z axis before drawing them" above translated: local 4x4 rotation matrix. / [RU] Перевод комментария «Rotate the verts about the z axis...» выше: локальная матрица поворота 4x4.
	idMat4 rotz;
	// [EN] Start from identity matrix. / [RU] Начать с единичной матрицы.
	rotz.Identity();
	// [EN] Sine of rotation angle (radians). / [RU] Синус угла поворота (радианы).
	float sinAng = idMath::Sin(angle);
	// [EN] Cosine of rotation angle (radians). / [RU] Косинус угла поворота (радианы).
	float cosAng = idMath::Cos(angle);
	// [EN] 2D rotation matrix entry row0 col0 = cos. / [RU] Элемент матрицы поворота [0][0] = cos.
	rotz[0][0] = cosAng;
	// [EN] Entry row0 col1 = sin. / [RU] Элемент [0][1] = sin.
	rotz[0][1] = sinAng;
	// [EN] Entry row1 col0 = -sin. / [RU] Элемент [1][0] = -sin.
	rotz[1][0] = -sinAng;
	// [EN] Entry row1 col1 = cos (row-vector multiplication convention). / [RU] Элемент [1][1] = cos (соглашение умножения вектор-строка).
	rotz[1][1] = cosAng;
	// [EN] Rotate every quad vertex around its center using origTrans. / [RU] Повернуть каждую вершину квада вокруг центра через origTrans.
	for(int i = 0; i < 4; i++) {
		//Translate to origin
		// [EN] Translate vertex i to rotation center (subtract origTrans). / [RU] Сместить вершину i к центру поворота (вычесть origTrans).
		verts[i].xyz -= origTrans;

		//Rotate
		// [EN] Rotate vertex i position around Z by matrix rotz. / [RU] Повернуть позицию вершины i вокруг Z матрицей rotz.
		verts[i].xyz = rotz * verts[i].xyz;

		//Translate back
		// [EN] Translate vertex i back from rotation center (add origTrans). / [RU] Сместить вершину i обратно от центра поворота (прибавить origTrans).
		verts[i].xyz += origTrans;
	}


	// [EN] Submit rotated quad; last argument (clip flag) is false when angle==0, true otherwise (original behavior). / [RU] Отправить повёрнутый квад; последний аргумент (флаг clip) false при angle==0, иначе true (поведение оригинала).
	renderSystem->DrawStretchPic( &verts[0], &indexes[0], 4, 6, shader, (angle == 0.0) ? false : true );
}

/*
================
[EN] idDeviceContext::DrawFilledRect: draws a solid-colored rectangle. Returns
     immediately if color alpha w==0 (invisible); sets render color; clips
     rectangle via ClippedCoords(x,y,w,h, NULL UVs) and returns if fully
     clipped; AdjustCoords scales to pixels; DrawStretchPic with UV 0,0..0,0
     and whiteImage material tinted by color. Used for panels, highlights,
     bars, mini-game surfaces; affects GUI visuals only.
[RU] idDeviceContext::DrawFilledRect: рисует сплошной цветной прямоугольник.
     Сразу выходит при альфе w==0 (невидим); задаёт цвет рендера; обрезает
     прямоугольник через ClippedCoords(x,y,w,h без UV) и выходит при полной
     обрезке; AdjustCoords масштабирует в пиксели; DrawStretchPic с UV
     0,0..0,0 и материалом whiteImage, окрашенным цветом. Используется для
     панелей, подсветки, полос, поверхностей мини-игр; только визуал GUI.
@param x [EN] Left virtual X / [RU] Левый виртуальный X
@param y [EN] Top virtual Y / [RU] Верхний виртуальный Y
@param w [EN] Width / [RU] Ширина
@param h [EN] Height / [RU] Высота
@param color [EN] RGBA fill color / [RU] Цвет заливки RGBA
================
*/
void idDeviceContext::DrawFilledRect( float x, float y, float w, float h, const idVec4 &color) {

	// [EN] Fully transparent fill? / [RU] Полностью прозрачная заливка?
	if ( color.w == 0.0f ) {
		// [EN] Skip invisible rectangle. / [RU] Пропустить невидимый прямоугольник.
		return;
	}

	// [EN] Set render color/tint to fill color. / [RU] Задать цвет/оттенок рендера для заливки.
	renderSystem->SetColor(color);

	// [EN] Clip rectangle (UV pointers NULL); if fully clipped return. / [RU] Обрезать прямоугольник (указатели UV NULL); если полностью обрезан — выйти.
	if (ClippedCoords(&x, &y, &w, &h, NULL, NULL, NULL, NULL)) {
		// [EN] Fully clipped: draw nothing. / [RU] Полностью обрезано: ничего не рисовать.
		return;
	}

	// [EN] Convert virtual rectangle to screen pixels. / [RU] Перевести виртуальный прямоугольник в пиксели.
	AdjustCoords(&x, &y, &w, &h);
	// [EN] Draw solid rectangle using whiteImage tinted by current color and zero UVs. / [RU] Нарисовать сплошной прямоугольник whiteImage с текущим цветом и нулевыми UV.
	DrawStretchPic( x, y, w, h, 0, 0, 0, 0, whiteImage);
}


/*
================
[EN] idDeviceContext::DrawRect: draws a rectangle outline of border thickness
     `size` using four filled strips: left vertical (x,y,size,h), right
     vertical (x+w-size,y,size,h), top horizontal (x,y,w,size), bottom
     horizontal (x,y+h-size,w,size). Returns early for transparent color, sets
     color, clips/remaps rectangle as a whole via ClippedCoords(x,y,w,h,NULL)
     (note strips use unclipped original w/h after clipping but x/y/w/h are
     trimmed to clip rect), adjusts coords, draws four whiteImage quads. Used
     for frames/focus outlines/separators in menus; GUI visual only.
[RU] idDeviceContext::DrawRect: рисует контур прямоугольника толщиной `size`
     четырьмя сплошными полосами: левая вертикальная (x,y,size,h), правая
     (x+w-size,y,size,h), верхняя горизонтальная (x,y,w,size), нижняя
     (x,y+h-size,w,size). При прозрачном цвете ранний выход, задаёт цвет, режет
     весь прямоугольник через ClippedCoords(x,y,w,h,NULL) (после чего полосы
     строятся из обрезанных x/y/w/h), масштабирует и рисует четыре квада
     whiteImage. Используется для рамок/фокуса/разделителей в меню; только
     визуал GUI.
@param x [EN] Left virtual X / [RU] Левый виртуальный X
@param y [EN] Top virtual Y / [RU] Верхний виртуальный Y
@param w [EN] Width / [RU] Ширина
@param h [EN] Height / [RU] Высота
@param size [EN] Border thickness / [RU] Толщина рамки
@param color [EN] RGBA outline color / [RU] Цвет контура RGBA
================
*/
void idDeviceContext::DrawRect( float x, float y, float w, float h, float size, const idVec4 &color) {

	// [EN] Transparent outline? / [RU] Прозрачный контур?
	if ( color.w == 0.0f ) {
		// [EN] Skip invisible outline. / [RU] Пропустить невидимый контур.
		return;
	}

	// [EN] Set outline render color. / [RU] Задать цвет контура.
	renderSystem->SetColor(color);

	// [EN] Clip rectangle (no UV remap) and return if fully clipped. / [RU] Обрезать прямоугольник (без UV) и выйти при полной обрезке.
	if (ClippedCoords(&x, &y, &w, &h, NULL, NULL, NULL, NULL)) {
		// [EN] Fully clipped: skip. / [RU] Полностью обрезано: пропустить.
		return;
	}

	// [EN] Convert virtual rectangle to screen pixels. / [RU] Перевести виртуальный прямоугольник в пиксели.
	AdjustCoords(&x, &y, &w, &h);
	// [EN] Draw left vertical border strip. / [RU] Нарисовать левую вертикальную полосу рамки.
	DrawStretchPic( x, y, size, h, 0, 0, 0, 0, whiteImage );
	// [EN] Draw right vertical border strip. / [RU] Нарисовать правую вертикальную полосу рамки.
	DrawStretchPic( x + w - size, y, size, h, 0, 0, 0, 0, whiteImage );
	// [EN] Draw top horizontal border strip. / [RU] Нарисовать верхнюю горизонтальную полосу рамки.
	DrawStretchPic( x, y, w, size, 0, 0, 0, 0, whiteImage );
	// [EN] Draw bottom horizontal border strip. / [RU] Нарисовать нижнюю горизонтальную полосу рамки.
	DrawStretchPic( x, y + h - size, w, size, 0, 0, 0, 0, whiteImage );
}

/*
================
[EN] idDeviceContext::DrawMaterialRect: draws a rectangular frame of border
     thickness `size` textured with material `mat` and tint `color`, by
     calling DrawMaterial four times for left, right, top and bottom strips.
     Returns early when alpha==0; sets color once; unlike DrawRect it does not
     clip/scale the whole rect first because each DrawMaterial call does its
     own clipping/AdjustCoords. Used for material-bordered panels/buttons;
     affects GUI appearance only.
[RU] idDeviceContext::DrawMaterialRect: рисует рамку толщиной `size` с текстурой
     материала `mat` и оттенком `color`, вызывая DrawMaterial четыре раза для
     левой, правой, верхней и нижней полос. Выходит при альфе==0; цвет задаётся
     один раз; в отличие от DrawRect не режет/масштабирует весь прямоугольник
     заранее, т.к. каждый DrawMaterial сам вызывает отсечение/AdjustCoords.
     Используется для панелей/кнопок с материалом-рамкой; только внешний вид GUI.
@param x [EN] Left virtual X / [RU] Левый виртуальный X
@param y [EN] Top virtual Y / [RU] Верхний виртуальный Y
@param w [EN] Width / [RU] Ширина
@param h [EN] Height / [RU] Высота
@param size [EN] Border thickness / [RU] Толщина рамки
@param mat [EN] Frame material / [RU] Материал рамки
@param color [EN] RGBA tint / [RU] Оттенок RGBA
================
*/
void idDeviceContext::DrawMaterialRect( float x, float y, float w, float h, float size, const idMaterial *mat, const idVec4 &color) {

	// [EN] Transparent material frame? / [RU] Прозрачная материал-рамка?
	if ( color.w == 0.0f ) {
		// [EN] Skip invisible frame. / [RU] Пропустить невидимую рамку.
		return;
	}

	// [EN] Set render color for all strips. / [RU] Задать цвет рендера для всех полос.
	renderSystem->SetColor(color);
	// [EN] Draw left vertical strip using material mat. / [RU] Нарисовать левую вертикальную полосу материалом mat.
	DrawMaterial( x, y, size, h, mat, color );
	// [EN] Draw right vertical strip. / [RU] Нарисовать правую вертикальную полосу.
	DrawMaterial( x + w - size, y, size, h, mat, color );
	// [EN] Draw top horizontal strip. / [RU] Нарисовать верхнюю горизонтальную полосу.
	DrawMaterial( x, y, w, size, mat, color );
	// [EN] Draw bottom horizontal strip. / [RU] Нарисовать нижнюю горизонтальную полосу.
	DrawMaterial( x, y + h - size, w, size, mat, color );
}


/*
================
[EN] idDeviceContext::SetCursor: sets current GUI cursor shape index, clamped
     to valid enum range CURSOR_ARROW..CURSOR_COUNT-1; invalid values fall back
     to CURSOR_ARROW. Cursor is drawn by DrawCursor using cursorImages[cursor];
     affects visible pointer shape over menus/buttons, not gameplay logic.
[RU] idDeviceContext::SetCursor: задаёт индекс формы курсора GUI, ограничивая
     допустимым диапазоном CURSOR_ARROW..CURSOR_COUNT-1; неверные значения
     становятся CURSOR_ARROW. Курсор рисуется DrawCursor через
     cursorImages[cursor]; влияет на видимую форму указателя в меню/кнопках, не
     на игровую логику.
@param n [EN] Requested cursor enum value / [RU] Запрошенное значение enum курсора
================
*/
void idDeviceContext::SetCursor(int n) {
	// [EN] Validate cursor index; out-of-range clamps to arrow cursor. / [RU] Проверить индекс курсора; вне диапазона — стрелка.
	cursor = (n < CURSOR_ARROW || n >= CURSOR_COUNT) ? CURSOR_ARROW : n;
}

/*
================
[EN] idDeviceContext::DrawCursor: draws the current software GUI cursor.
     Clamps *x to 0..vidWidth and *y to 0..vidHeight; sets white color; scales
     cursor size via AdjustCoords(x,y,&size,&size) (size scaled by both xScale
     and yScale); DrawStretchPic with UV 0,0..1,1 and material
     cursorImages[cursor]. Affects visible mouse pointer inside GUI; does not
     move OS hardware cursor.
[RU] idDeviceContext::DrawCursor: рисует текущий программный курсор GUI.
     Ограничивает *x диапазоном 0..vidWidth и *y 0..vidHeight; ставит белый
     цвет; масштабирует размер курсора через AdjustCoords(x,y,&size,&size)
     (размер умножается на xScale и yScale); DrawStretchPic с UV 0,0..1,1 и
     материалом cursorImages[cursor]. Влияет на видимый указатель мыши внутри
     GUI; аппаратный курсор ОС не двигает.
@param x [EN] In/out cursor X coordinate (clamped) / [RU] Вход/выход X курсора (ограничивается)
@param y [EN] In/out cursor Y coordinate (clamped) / [RU] Вход/выход Y курсора (ограничивается)
@param size [EN] Cursor draw size in virtual units / [RU] Размер курсора в виртуальных единицах
================
*/
void idDeviceContext::DrawCursor(float *x, float *y, float size) {
	// [EN] Clamp cursor X below 0 to left edge. / [RU] Прижать X курсора к левому краю при <0.
	if (*x < 0) {
		// [EN] Left clamp. / [RU] Левый предел.
		*x = 0;
	}

	// [EN] Clamp cursor X at/above virtual width to right bound vidWidth. / [RU] Прижать X курсора к правой границе vidWidth при >= ширины.
	if (*x >= vidWidth) {
		// [EN] Right clamp to vidWidth. / [RU] Правый предел vidWidth.
		*x = vidWidth;
	}

	// [EN] Clamp cursor Y below 0 to top edge. / [RU] Прижать Y курсора к верхнему краю при <0.
	if (*y < 0) {
		// [EN] Top clamp. / [RU] Верхний предел.
		*y = 0;
	}

	// [EN] Clamp cursor Y at/above virtual height to bottom bound vidHeight. / [RU] Прижать Y курсора к нижней границе vidHeight при >= высоты.
	if (*y >= vidHeight) {
		// [EN] Bottom clamp to vidHeight. / [RU] Нижний предел vidHeight.
		*y = vidHeight;
	}

	// [EN] Draw cursor texture untinted (white). / [RU] Рисовать текстуру курсора без оттенка (белый).
	renderSystem->SetColor(colorWhite);
	// [EN] Scale cursor position/size via xScale/yScale. / [RU] Масштабировать позицию/размер курсора через xScale/yScale.
	AdjustCoords(x, y, &size, &size);
	// [EN] Draw full cursor material texture (UV 0..1) at clamped position. / [RU] Нарисовать всю текстуру курсора (UV 0..1) в ограниченной позиции.
	DrawStretchPic( *x, *y, size, size, 0, 0, 1, 1, cursorImages[cursor]);
}
/*
 =======================================================================================================================
 =======================================================================================================================
 */

/*
================
[EN] idDeviceContext::PaintChar: draws one text glyph quad. Computes pixel
     width = width*scale and height = height*scale; calls ClippedCoords with
     glyph texture coords (s,t,s2,t2); if fully clipped returns; AdjustCoords
     converts virtual x,y,w,h to screen; DrawStretchPic renders the glyph
     material quad. Called for every drawn glyph in DrawText; affects all GUI
     text rendering and cursor glyphs only.
[RU] idDeviceContext::PaintChar: рисует квад одного глифа текста. Вычисляет
     ширину = width*scale и высоту = height*scale; вызывает ClippedCoords с
     текстурными координатами глифа (s,t,s2,t2); при полной обрезке выходит;
     AdjustCoords переводит виртуальные x,y,w,h в экран; DrawStretchPic рисует
     квад материала глифа. Вызывается для каждого нарисованного глифа в
     DrawText; влияет на всю отрисовку текста GUI и глифов курсора.
@param x [EN] Left virtual X / [RU] Левый виртуальный X
@param y [EN] Top virtual Y / [RU] Верхний виртуальный Y
@param width [EN] Unscaled glyph width / [RU] Ширина глифа без масштаба
@param height [EN] Unscaled glyph height / [RU] Высота глифа без масштаба
@param scale [EN] Glyph scale / [RU] Масштаб глифа
@param s [EN] Left glyph U / [RU] Левая U глифа
@param t [EN] Top glyph V / [RU] Верхняя V глифа
@param s2 [EN] Right glyph U / [RU] Правая U глифа
@param t2 [EN] Bottom glyph V / [RU] Нижняя V глифа
@param hShader [EN] Glyph material / [RU] Материал глифа
================
*/
void idDeviceContext::PaintChar(float x,float y,float width,float height,float scale,float	s,float	t,float	s2,float t2,const idMaterial *hShader) {
	// [EN] Local variables w,h: scaled glyph rectangle dimensions. / [RU] Локальные переменные w,h: масштабированные размеры глифа.
	float	w, h;
	// [EN] Scaled glyph width = base width * scale. / [RU] Масштабированная ширина глифа = базовая ширина * scale.
	w = width * scale;
	// [EN] Scaled glyph height = base height * scale. / [RU] Масштабированная высота глифа = базовая высота * scale.
	h = height * scale;

	// [EN] Clip glyph quad and remap UVs; if fully clipped return. / [RU] Обрезать квад глифа и переназначить UV; при полной обрезке выйти.
	if (ClippedCoords(&x, &y, &w, &h, &s, &t, &s2, &t2)) {
		// [EN] Fully clipped glyph: skip drawing. / [RU] Глиф полностью обрезан: пропустить отрисовку.
		return;
	}

	// [EN] Scale virtual glyph rectangle to screen pixels. / [RU] Масштабировать виртуальный прямоугольник глифа в пиксели.
	AdjustCoords(&x, &y, &w, &h);
	// [EN] Draw glyph textured quad with clipped UVs. / [RU] Нарисовать текстурированный квад глифа с обрезанными UV.
	DrawStretchPic(x, y, w, h, s, t, s2, t2, hShader);
}


/*
================
[EN] idDeviceContext::SetFontByScale: picks which glyph set of the active font
     is used for a given text scale and updates useFont plus the active font's
     maxWidth/maxHeight. Thresholds from archived GUI cvars:
       scale <= gui_smallFontLimit (default 0.30) -> fontInfoSmall, max*Small;
       else scale <= gui_mediumFontLimit (default 0.60) -> fontInfoMedium,
         max*Medium;
       else -> fontInfoLarge, max*Large.
     Mutates activeFont->maxHeight/maxWidth each call (shared descriptor), and
     useFont points to the chosen glyph set. Called by all text draw/measure
     methods; affects text crispness, spacing and perceived font size in GUI.
[RU] idDeviceContext::SetFontByScale: выбирает набор глифов активного шрифта для
     заданного масштаба текста и обновляет useFont и maxWidth/maxHeight
     активного шрифта. Пороги из архивных GUI-cvar:
       scale <= gui_smallFontLimit (0.30) -> fontInfoSmall, max*Small;
       иначе scale <= gui_mediumFontLimit (0.60) -> fontInfoMedium,
         max*Medium;
       иначе -> fontInfoLarge, max*Large.
     Каждый вызов меняет activeFont->maxHeight/maxWidth (общий дескриптор), а
     useFont указывает на выбранный набор глифов. Вызывается всеми методами
     отрисовки/измерения текста; влияет на чёткость, интервалы и видимый размер
     шрифта в GUI.
@param scale [EN] Text scale factor / [RU] Коэффициент масштаба текста
================
*/
void idDeviceContext::SetFontByScale(float scale) {
	// [EN] Small scale threshold? / [RU] Масштаб не больше порога мелкого шрифта?
	if (scale <= gui_smallFontLimit.GetFloat()) {
		// [EN] Use small glyph set of active font. / [RU] Использовать мелкий набор глифов активного шрифта.
		useFont = &activeFont->fontInfoSmall;
		// [EN] Update active font's displayed max height for small set. / [RU] Обновить видимую макс. высоту активного шрифта для мелкого набора.
		activeFont->maxHeight = activeFont->maxHeightSmall;
		// [EN] Update active font's displayed max width for small set. / [RU] Обновить видимую макс. ширину активного шрифта для мелкого набора.
		activeFont->maxWidth = activeFont->maxWidthSmall;
	// [EN] Medium threshold? / [RU] Порог среднего шрифта?
	} else if (scale <= gui_mediumFontLimit.GetFloat()) {
		// [EN] Use medium glyph set. / [RU] Использовать средний набор глифов.
		useFont = &activeFont->fontInfoMedium;
		// [EN] Update active font maxHeight for medium set. / [RU] Обновить maxHeight активного шрифта для среднего набора.
		activeFont->maxHeight = activeFont->maxHeightMedium;
		// [EN] Update active font maxWidth for medium set. / [RU] Обновить maxWidth активного шрифта для среднего набора.
		activeFont->maxWidth = activeFont->maxWidthMedium;
	// [EN] Large scale range: use large glyph set. / [RU] Крупный масштаб: использовать крупный набор глифов.
	} else {
		// [EN] Use large glyph set. / [RU] Использовать крупный набор глифов.
		useFont = &activeFont->fontInfoLarge;
		// [EN] Update active font maxHeight for large set. / [RU] Обновить maxHeight активного шрифта для крупного набора.
		activeFont->maxHeight = activeFont->maxHeightLarge;
		// [EN] Update active font maxWidth for large set. / [RU] Обновить maxWidth активного шрифта для крупного набора.
		activeFont->maxWidth = activeFont->maxWidthLarge;
	}
}

/*
================
[EN] idDeviceContext::DrawText(float overload): draws a single line of styled
     text at (x,y) with scale, color, optional per-character `adjust` spacing,
     `limit` max bytes, and optional cursor position for edit fields. Chooses
     font set via SetFontByScale(scale), computes useScale=scale*glyphScale;
     count starts 0; only works if text non-NULL and color alpha != 0. Saves
     base color into newColor, computes len=strlen(text) limited by limit>0.
     Iterates bytes s while *s && count<len: skips characters outside
     GLYPH_START..GLYPH_END without advancing count; takes glyph from
     useFont->glyphs[*s]; existing commented-out old yadj lines remain.
     If idStr::IsColor(s): color escape consumes 2 bytes (s+=2, count+=2):
       '^' + C_COLOR_DEFAULT resets newColor to base color, otherwise
       newColor = idStr::ColorForIndex(next char) with alpha copied from base
       color; if cursor is at this code (count or count+1) computes partialSkip
       from '^' glyph width/5 (doubled when cursor==count) and draws edit cursor
       shifted left, restores newColor; continues loop.
     Else normal glyph: yadj=useScale*glyph->top; PaintChar draws glyph quad
     (x, y-yadj, imageWidth/Height, useScale, glyph UVs, material);
     if cursor==count draws edit cursor at current x; advances x by
     glyph->xSkip*useScale + adjust; s++, count++.
     After loop if cursor==len draws edit cursor at final x. Returns count of
     counted characters/glyph units (color escapes count 2). `style` parameter
     is unused here. Affects all single-line GUI text rendering including menu
     labels/HUD/edit fields; no gameplay state.
[RU] idDeviceContext::DrawText (перегрузка float): рисует одну строку
     стилизованного текста в (x,y) с масштабом, цветом, необязательным
     межсимвольным `adjust`, лимитом байт `limit` и позицией курсора для полей
     ввода. Выбирает набор шрифта через SetFontByScale(scale), считает
     useScale=scale*glyphScale; count=0; работает только если text не NULL и
     альфа цвета !=0. Сохраняет базовый цвет в newColor, len=strlen(text) с
     ограничением limit>0. Перебирает байты s пока *s && count<len: символы вне
     GLYPH_START..GLYPH_END пропускает без увеличения count; берёт глиф из
     useFont->glyphs[*s]; старые закомментированные строки yadj сохранены.
     Если idStr::IsColor(s): цветовой код занимает 2 байта (s+=2, count+=2):
       '^' + C_COLOR_DEFAULT сбрасывает newColor к базовому цвету, иначе
       newColor = idStr::ColorForIndex(следующий символ) с альфой из базового
       цвета; если курсор на этом коде (count или count+1), считается
       partialSkip от ширины глифа '^'/5 (удваивается при cursor==count) и
       рисуется курсор редактирования со сдвигом влево, затем восстанавливается
       newColor; continue.
     Иначе обычный глиф: yadj=useScale*glyph->top; PaintChar рисует квад глифа
     (x, y-yadj, imageWidth/Height, useScale, UV глифа, материал); если
     cursor==count рисует курсор в текущем x; сдвигает x на
     glyph->xSkip*useScale + adjust; s++, count++.
     После цикла при cursor==len рисует курсор в конечной позиции x. Возвращает
     count учтённых символов/единиц (цветовой код = 2). Параметр `style` здесь
     не используется. Влияет на отрисовку всего однострочного текста GUI,
     включая метки меню/HUD/поля ввода; игровое состояние не меняет.
@param x [EN] Start virtual X / [RU] Начальный виртуальный X
@param y [EN] Baseline/top virtual Y (text drawn with per-glyph top adjustment) / [RU] Виртуальный Y (текст рисуется с поправкой top глифа)
@param scale [EN] Font scale / [RU] Масштаб шрифта
@param color [EN] RGBA text color (alpha 0 skips) / [RU] Цвет текста RGBA (альфа 0 — пропуск)
@param text [EN] Text C-string / [RU] C-строка текста
@param adjust [EN] Extra horizontal advance per glyph / [RU] Дополнительный сдвиг по X на глиф
@param limit [EN] Max bytes to process (0 = all) / [RU] Максимум байт (0 = все)
@param style [EN] Unused style parameter / [RU] Неиспользуемый параметр стиля
@param cursor [EN] Character index for edit cursor or -1 / [RU] Индекс символа для курсора или -1
@return [EN] Count of glyph/color units processed / [RU] Число обработанных единиц глифов/цветовых кодов
================
*/
int idDeviceContext::DrawText(float x, float y, float scale, idVec4 color, const char *text, float adjust, int limit, int style, int cursor) {
	// [EN] Local variables: len = max byte count to process, count = processed glyph/color units. / [RU] Локальные переменные: len — лимит байт, count — обработанные единицы глифов/кодов.
	int			len, count;
	// [EN] Local color: current text color including color escape changes. / [RU] Локальный цвет: текущий цвет текста с учётом цветовых кодов.
	idVec4		newColor;
	// [EN] Local pointer: glyph info for current character. / [RU] Локальный указатель: информация глифа текущего символа.
	const glyphInfo_t *glyph;
	// [EN] Local variable: effective glyph scale = text scale * font glyphScale. / [RU] Локальная переменная: эффективный масштаб глифа = масштаб текста * glyphScale шрифта.
	float		useScale;
	// [EN] Select appropriate font glyph set for requested scale. / [RU] Выбрать подходящий набор глифов под масштаб.
	SetFontByScale(scale);
	// [EN] Compute effective glyph scale multiplying by selected font's glyphScale. / [RU] Вычислить эффективный масштаб глифа через glyphScale выбранного шрифта.
	useScale = scale * useFont->glyphScale;
	// [EN] Initialize processed glyph/color count to 0. / [RU] Обнулить счётчик обработанных глифов/кодов.
	count = 0;
	// [EN] Draw only if string pointer exists and color is not fully transparent. / [RU] Рисовать только если строка задана и цвет не полностью прозрачен.
	if ( text && color.w != 0.0f ) {
		// [EN] Local pointer s: byte cursor over text (unsigned for glyph indexing). / [RU] Локальный указатель s: побайтовый курсор по тексту (unsigned для индекса глифа).
		const unsigned char	*s = (const unsigned char*)text;
		// [EN] Set render color to base text color before glyph draws. / [RU] Задать базовый цвет рендера перед отрисовкой глифов.
		renderSystem->SetColor(color);
		// [EN] Copy base color to newColor working color for color escape handling. / [RU] Скопировать базовый цвет в рабочий newColor для цветовых кодов.
		memcpy(&newColor[0], &color[0], sizeof(idVec4));
		// [EN] Byte length of full text string. / [RU] Длина полной строки в байтах.
		len = strlen(text);
		// [EN] Optional positive byte limit? / [RU] Задан положительный лимит байт?
		if (limit > 0 && len > limit) {
			// [EN] Clamp processed length to limit. / [RU] Ограничить обрабатываемую длину лимитом.
			len = limit;
		}

		// [EN] Process bytes until NUL or count limit reached. / [RU] Обрабатывать байты до NUL или лимита count.
		while (s && *s && count < len) {
			// [EN] Character outside printable glyph range (control/whitespace not in glyph table)? / [RU] Символ вне диапазона печатных глифов (управляющий/пробел не в таблице)?
			if ( *s < GLYPH_START || *s > GLYPH_END ) {
				// [EN] Skip non-glyph byte without advancing processed count. / [RU] Пропустить байт вне глифов без увеличения count.
				s++;
				// [EN] Continue to next byte. / [RU] Перейти к следующему байту.
				continue;
			}
			// [EN] Fetch glyph metrics/texture info for current byte value. / [RU] Взять метрики/текстуру глифа для текущего байта.
			glyph = &useFont->glyphs[*s];

			//
			// int yadj = Assets.textFont.glyphs[text[i]].bottom +
			// Assets.textFont.glyphs[text[i]].top; float yadj = scale *
			// (Assets.textFont.glyphs[text[i]].imageHeight -
			// Assets.textFont.glyphs[text[i]].height);
			//
			// [EN] Original commented-out yadj code above (Assets.textFont...) kept as historical note; current code computes yadj later only for normal glyphs. Is this a two-byte color escape sequence ("^x")? / [RU] Оригинальный закомментированный код yadj выше (Assets.textFont...) оставлен как заметка; актуальный yadj считается ниже только для обычных глифов. Это двухбайтовый цветовой код ("^x")?
			if ( idStr::IsColor((const char*)s) ) {
				// [EN] Color escape to default color C_COLOR_DEFAULT? / [RU] Цветовой код сброса к стандартному C_COLOR_DEFAULT?
				if ( *(s+1) == C_COLOR_DEFAULT ) {
					// [EN] Reset working color to original base color. / [RU] Сбросить рабочий цвет к исходному базовому.
					newColor = color;
				// [EN] Named palette color escape. / [RU] Именованный цветовой код палитры.
				} else {
					// [EN] Resolve palette color for the index byte after '^'. / [RU] Получить цвет палитры по байту индекса после '^'.
					newColor = idStr::ColorForIndex( *(s+1) );
					// [EN] Preserve the base color's alpha on the palette color. / [RU] Сохранить альфу базового цвета у цвета палитры.
					newColor[3] = color[3];
				}
				// [EN] Should edit cursor be drawn around this 2-char color code? / [RU] Рисовать ли курсор редактирования у этого 2-символьного кода?
				if (cursor == count || cursor == count+1) {
					// [EN] Approximate partial horizontal offset for cursor using current glyph skip width/5. / [RU] Приблизительный сдвиг курсора из ширины текущего глифа/5.
					float partialSkip = ((glyph->xSkip * useScale) + adjust) / 5.0f;
					// [EN] Cursor exactly at first character of color code? / [RU] Курсор ровно на первом символе цветового кода?
					if ( cursor == count ) {
						// [EN] Double partial skip when cursor at start of escape. / [RU] Удвоить сдвиг при курсоре в начале кода.
						partialSkip *= 2.0f;
					// [EN] Cursor after first char: ensure cursor uses new color. / [RU] Курсор после первого символа: курсор использует новый цвет.
					} else {
						// [EN] Set render color to new palette base color before cursor. / [RU] Задать новый базовый цвет перед курсором.
						renderSystem->SetColor(newColor);
					}
					// [EN] Draw edit cursor shifted left near the color escape start. / [RU] Нарисовать курсор редактирования левее у начала цветового кода.
					DrawEditCursor(x - partialSkip, y, scale);
				}
				// [EN] Restore render color to chosen text color for following glyphs. / [RU] Восстановить цвет текста для следующих глифов.
				renderSystem->SetColor(newColor);
				// [EN] Skip '^' and color index byte (2 bytes). / [RU] Пропустить '^' и байт индекса цвета (2 байта).
				s += 2;
				// [EN] Color escape counts as 2 cursor/character units. / [RU] Цветовой код считается за 2 единицы курсора/символов.
				count += 2;
				// [EN] Continue main text loop after color escape. / [RU] Продолжить цикл текста после цветового кода.
				continue;
			// [EN] Normal printable glyph branch. / [RU] Ветка обычного печатного глифа.
			} else {
				// [EN] Vertical offset from glyph top scaled to text scale. / [RU] Вертикальный сдвиг от верха глифа с учётом масштаба.
				float yadj = useScale * glyph->top;
				// [EN] Draw glyph quad at (x, y-yadj) with glyph dimensions/scale/UVs/material. / [RU] Нарисовать квад глифа в (x, y-yadj) с размерами/масштабом/UV/материалом глифа.
				PaintChar(x,y - yadj,glyph->imageWidth,glyph->imageHeight,useScale,glyph->s,glyph->t,glyph->s2,glyph->t2,glyph->glyph);

				// [EN] Cursor positioned at this glyph? / [RU] Курсор находится на этом глифе?
				if (cursor == count) {
					// [EN] Draw edit cursor at current pen x before advancing. / [RU] Нарисовать курсор редактирования в текущем x до сдвига.
					DrawEditCursor(x, y, scale);
				}
				// [EN] Advance pen X by scaled glyph advance + optional adjust spacing. / [RU] Сдвинуть перо X на масштабированный xSkip глифа + adjust.
				x += (glyph->xSkip * useScale) + adjust;
				// [EN] Advance to next byte in text. / [RU] Перейти к следующему байту текста.
				s++;
				// [EN] Increment processed character count. / [RU] Увеличить счётчик обработанных символов.
				count++;
			}
		}
		// [EN] Cursor at end of processed text (len)? / [RU] Курсор в конце обработанного текста (len)?
		if (cursor == len) {
			// [EN] Draw edit cursor at final pen X/Y. / [RU] Нарисовать курсор в конечной позиции X/Y.
			DrawEditCursor(x, y, scale);
		}
	}
	// [EN] Return count of processed glyph/color units. / [RU] Вернуть число обработанных единиц глифов/цветовых кодов.
	return count;
}

/*
================
[EN] idDeviceContext::SetSize: configures virtual-to-screen scaling. Always
     sets vidWidth=VIRTUAL_WIDTH (640), vidHeight=VIRTUAL_HEIGHT (480); resets
     xScale=yScale=0; if width and height are both nonzero computes
     xScale=vidWidth/width, yScale=vidHeight/height so coordinates in input
     design units map to virtual pixels. Called by Init and window layout code;
     affects size/position of all GUI elements, no gameplay state.
[RU] idDeviceContext::SetSize: настраивает масштабирование виртуальных координат
     в экранные. Всегда ставит vidWidth=VIRTUAL_WIDTH (640),
     vidHeight=VIRTUAL_HEIGHT (480); сбрасывает xScale=yScale=0; если width и
     height ненулевые, считает xScale=vidWidth/width, yScale=vidHeight/height,
     чтобы единицы дизайна переводились в виртуальные пиксели. Вызывается Init
     и раскладкой окон; влияет на размер/позиции всех элементов GUI, игровое
     состояние не меняет.
@param width [EN] Design width in input units (0 keeps zero scales) / [RU] Ширина дизайна во входных единицах (0 оставляет нулевые масштабы)
@param height [EN] Design height in input units / [RU] Высота дизайна во входных единицах
================
*/
void idDeviceContext::SetSize(float width, float height) {
	// [EN] Virtual GUI width fixed at 640 pixels. / [RU] Виртуальная ширина GUI фиксирована 640 пикселей.
	vidWidth = VIRTUAL_WIDTH;
	// [EN] Virtual GUI height fixed at 480 pixels. / [RU] Виртуальная высота GUI фиксирована 480 пикселей.
	vidHeight = VIRTUAL_HEIGHT;
	// [EN] Start with zero scaling factors (safe for zero design dimensions). / [RU] Начать с нулевых коэффициентов масштаба (безопасно для нулевых размеров дизайна).
	xScale = yScale = 0.0f;
	// [EN] Both design dimensions positive/nonzero? / [RU] Оба размера дизайна ненулевые?
	if ( width != 0.0f && height != 0.0f ) {
		// [EN] Horizontal scale from design width to 640 virtual pixels. / [RU] Горизонтальный масштаб из ширины дизайна в 640 виртуальных пикселей.
		xScale = vidWidth * ( 1.0f / width );
		// [EN] Vertical scale from design height to 480 virtual pixels. / [RU] Вертикальный масштаб из высоты дизайна в 480 виртуальных пикселей.
		yScale = vidHeight * ( 1.0f / height );
	}
}

/*
================
[EN] idDeviceContext::CharWidth: returns pixel advance width of a single
     character at scale. Calls SetFontByScale(scale), picks useFont, computes
     useScale=scale*useFont->glyphScale, indexes glyph by unsigned char c and
     returns FtoiFast(glyph->xSkip * useScale). No color handling. Used for
     wrapping, cursor movement and text measurement in GUI; affects text layout
     only.
[RU] idDeviceContext::CharWidth: возвращает ширину сдвига одного символа в
     пикселях при заданном масштабе. Вызывает SetFontByScale(scale), берёт
     useFont, считает useScale=scale*useFont->glyphScale, индексирует глиф по
     unsigned char c и возвращает FtoiFast(glyph->xSkip * useScale). Цветовые
     коды не обрабатывает. Используется для переносов, позиции курсора и
     измерения текста в GUI; влияет только на раскладку текста.
@param c [EN] Character byte / [RU] Байт символа
@param scale [EN] Text scale / [RU] Масштаб текста
@return [EN] Advance width in pixels / [RU] Ширина сдвига в пикселях
================
*/
int idDeviceContext::CharWidth( const char c, float scale ) {
	// [EN] Local pointer: font glyph info entry. / [RU] Локальный указатель: запись информации глифа шрифта.
	glyphInfo_t *glyph;
	// [EN] Local variable: effective glyph scale. / [RU] Локальная переменная: эффективный масштаб глифа.
	float		useScale;
	// [EN] Select glyph set based on scale and fill useFont. / [RU] Выбрать набор глифов по масштабу и заполнить useFont.
	SetFontByScale(scale);
	// [EN] Local pointer to selected font glyph table. / [RU] Локальный указатель на таблицу глифов выбранного шрифта.
	fontInfo_t	*font = useFont;
	// [EN] Effective scale = requested scale * font glyphScale. / [RU] Эффективный масштаб = scale * glyphScale шрифта.
	useScale = scale * font->glyphScale;
	// [EN] Index glyph table by unsigned byte value of character. / [RU] Индекс в таблице глифов по беззнаковому байту символа.
	glyph = &font->glyphs[(const unsigned char)c];
	// [EN] Return rounded scaled glyph advance width in pixels. / [RU] Вернуть округлённую масштабированную ширину сдвига глифа в пикселях.
	return idMath::FtoiFast( glyph->xSkip * useScale );
}

/*
================
[EN] idDeviceContext::TextWidth: measures pixel width of a C-string at scale up
     to optional byte/character limit (limit>0; 0 means whole string). Calls
     SetFontByScale(scale), takes glyph table; returns 0 for NULL text. Walks
     characters: if idStr::IsColor(text+i), skips next byte (i++ plus loop
     increment) so color codes add no width; otherwise adds glyph xSkip (in font
     design units) to width. Finally returns FtoiFast(scale * glyphScale *
     width). Used for aligning/centering text and fit checks; affects GUI text
     layout only.
[RU] idDeviceContext::TextWidth: измеряет ширину C-строки в пикселях при
     масштабе с необязательным лимитом байт/символов (limit>0; 0 — вся строка).
     Вызывает SetFontByScale(scale), берёт таблицу глифов; для text==NULL
     возвращает 0. Проходит символы: если idStr::IsColor(text+i), пропускает
     следующий байт (i++ плюс инкремент цикла), цветовые коды ширины не дают;
     иначе прибавляет glyph xSkip (в единицах шрифта) к width. Возвращает
     FtoiFast(scale * glyphScale * width). Используется для выравнивания/
     центрирования и подгонки текста; влияет только на раскладку GUI.
@param text [EN] Text C-string or NULL / [RU] C-строка текста или NULL
@param scale [EN] Text scale / [RU] Масштаб текста
@param limit [EN] Max bytes to measure (>0) or 0 for full string / [RU] Максимум байт (>0) или 0 для всей строки
@return [EN] Pixel width rounded to int / [RU] Ширина в пикселях (int)
================
*/
int idDeviceContext::TextWidth( const char *text, float scale, int limit ) {
	// [EN] Local loop index i and accumulated unscaled width. / [RU] Локальный индекс i и накопленная немасштабированная ширина.
	int i, width;

	// [EN] Select font glyph set for requested scale. / [RU] Выбрать набор глифов для масштаба.
	SetFontByScale( scale );
	// [EN] Local pointer to selected glyph array. / [RU] Локальный указатель на выбранный массив глифов.
	const glyphInfo_t *glyphs = useFont->glyphs;

	// [EN] NULL text measures as zero width. / [RU] NULL-текст имеет нулевую ширину.
	if ( text == NULL ) {
		// [EN] Return 0. / [RU] Вернуть 0.
		return 0;
	}

	// [EN] Start width accumulator at 0. / [RU] Начать счётчик ширины с 0.
	width = 0;
	// [EN] Positive measurement limit? / [RU] Задан положительный лимит измерения?
	if ( limit > 0 ) {
		// [EN] Loop while bytes remain, i below limit and not NUL. / [RU] Цикл пока есть байты, i < limit и не NUL.
		for ( i = 0; text[i] != '\0' && i < limit; i++ ) {
			// [EN] Color escape code at text[i]? / [RU] Цветовой код в text[i]?
			if ( idStr::IsColor( text + i ) ) {
				// [EN] Skip second byte of color escape (loop increment skips first). / [RU] Пропустить второй байт цветового кода (инкремент цикла пропустит первый).
				i++;
			// [EN] Normal character adds its unscaled glyph advance. / [RU] Обычный символ добавляет немасштабированный сдвиг глифа.
			} else {
				// [EN] Add glyph xSkip for byte text[i] to accumulated width. / [RU] Прибавить xSkip глифа байта text[i] к ширине.
				width += glyphs[((const unsigned char *)text)[i]].xSkip;
			}
		}
	// [EN] No limit: measure entire string. / [RU] Без лимита: измерить всю строку.
	} else {
		// [EN] Loop until NUL terminator. / [RU] Цикл до NUL-терминатора.
		for ( i = 0; text[i] != '\0'; i++ ) {
			// [EN] Check for color escape code. / [RU] Проверить цветовой код.
			if ( idStr::IsColor( text + i ) ) {
				// [EN] Skip second color code byte. / [RU] Пропустить второй байт кода цвета.
				i++;
			// [EN] Normal printable glyph. / [RU] Обычный печатный глиф.
			} else {
				// [EN] Add glyph advance to width. / [RU] Прибавить сдвиг глифа к ширине.
				width += glyphs[((const unsigned char *)text)[i]].xSkip;
			}
		}
	}
	// [EN] Scale accumulated width by text scale * glyphScale and round to int pixels. / [RU] Умножить накопленную ширину на scale * glyphScale и округлить в пиксели.
	return idMath::FtoiFast( scale * useFont->glyphScale * width );
}

/*
================
[EN] idDeviceContext::TextHeight: computes maximum glyph height in pixels for a
     string at scale up to optional limit. Calls SetFontByScale(scale), sets
     useScale=scale*font->glyphScale, max=0. If text non-NULL: len=strlen(text),
     clamps len to limit if limit>0; iterates s while *s && count<len:
       - color escape (IsColor): skips 2 bytes without incrementing count;
       - normal char: glyph = font->glyphs[(unsigned char)*s], if
         glyph->height > max updates max, then s++, count++.
     Returns FtoiFast(max * useScale). Original quirk: color escapes advance s
     by 2 but do not advance count, so count-based limit can be exceeded in bytes
     when color codes are present. Used for multiline widget heights; affects
     GUI layout only.
[RU] idDeviceContext::TextHeight: вычисляет максимальную высоту глифа в
     пикселях для строки при масштабе с необязательным лимитом. Вызывает
     SetFontByScale(scale), ставит useScale=scale*font->glyphScale, max=0. Если
     text не NULL: len=strlen(text), при limit>0 ограничивает len; идёт по s
     пока *s && count<len:
       - цветовой код (IsColor): пропускает 2 байта без увеличения count;
       - обычный символ: glyph = font->glyphs[(unsigned char)*s], при
         glyph->height > max обновляет max, затем s++, count++.
     Возвращает FtoiFast(max * useScale). Особенность оригинала: цветовые коды
     сдвигают s на 2, но не увеличивают count, поэтому лимит по count может
     превышаться по байтам при наличии кодов цвета. Используется для высоты
     многострочных виджетов; влияет только на раскладку GUI.
@param text [EN] Text C-string or NULL / [RU] C-строка текста или NULL
@param scale [EN] Text scale / [RU] Масштаб текста
@param limit [EN] Max length counted (>0) or 0 for all / [RU] Максимум учитываемых символов (>0) или 0 для всех
@return [EN] Rounded pixel height / [RU] Округлённая высота в пикселях
================
*/
int idDeviceContext::TextHeight(const char *text, float scale, int limit) {
	// [EN] Local variables: len (byte limit), count (processed chars). / [RU] Локальные переменные: len (лимит байт), count (обработанные символы).
	int			len, count;
	// [EN] Local variable: maximum unscaled glyph height seen. / [RU] Локальная переменная: максимальная немасштабированная высота глифа.
	float		max;
	// [EN] Local pointer: current glyph info. / [RU] Локальный указатель: информация текущего глифа.
	glyphInfo_t *glyph;
	// [EN] Local variable: effective glyph scale. / [RU] Локальная переменная: эффективный масштаб глифа.
	float		useScale;
	// [EN] Local pointer s: byte cursor over text. / [RU] Локальный указатель s: побайтовый курсор по тексту.
	const char	*s = text;
	// [EN] Select font glyph set by scale. / [RU] Выбрать набор глифов по масштабу.
	SetFontByScale(scale);
	// [EN] Local pointer to active glyph info structure. / [RU] Локальный указатель на активную структуру глифов.
	fontInfo_t	*font = useFont;

	// [EN] Effective scale = text scale * font glyphScale. / [RU] Эффективный масштаб = масштаб текста * glyphScale шрифта.
	useScale = scale * font->glyphScale;
	// [EN] Initialize maximum height to 0. / [RU] Обнулить максимальную высоту.
	max = 0;
	// [EN] Only measure non-NULL text. / [RU] Измерять только non-NULL текст.
	if (text) {
		// [EN] Full byte length of text. / [RU] Полная длина текста в байтах.
		len = strlen(text);
		// [EN] Apply positive length limit. / [RU] Применить положительный лимит длины.
		if (limit > 0 && len > limit) {
			// [EN] Clamp byte count to limit. / [RU] Ограничить число байт лимитом.
			len = limit;
		}

		// [EN] Initialize processed character counter to 0. / [RU] Обнулить счётчик обработанных символов.
		count = 0;
		// [EN] Scan characters until NUL or count reaches len. / [RU] Сканировать символы до NUL или пока count < len.
		while (s && *s && count < len) {
			// [EN] Color escape at current position? / [RU] Цветовой код в текущей позиции?
			if ( idStr::IsColor(s) ) {
				// [EN] Skip 2 color-code bytes (does not increment count). / [RU] Пропустить 2 байта цветового кода (count не увеличивается).
				s += 2;
				// [EN] Continue without measuring. / [RU] Продолжить без измерения.
				continue;
			}
			// [EN] Normal glyph character. / [RU] Обычный символ-глиф.
			else {
				// [EN] Fetch glyph info for current byte. / [RU] Взять информацию глифа текущего байта.
				glyph = &font->glyphs[*(const unsigned char*)s];
				// [EN] Taller than previous max? / [RU] Выше предыдущего максимума?
				if (max < glyph->height) {
					// [EN] Update maximum unscaled glyph height. / [RU] Обновить максимальную немасштабированную высоту глифа.
					max = glyph->height;
				}

				// [EN] Advance to next byte. / [RU] Перейти к следующему байту.
				s++;
				// [EN] Increment processed char count. / [RU] Увеличить счётчик обработанных символов.
				count++;
			}
		}
	}

	// [EN] Scale max height and return rounded pixels. / [RU] Масштабировать макс. высоту и вернуть округлённые пиксели.
	return idMath::FtoiFast( max * useScale );
}

/*
================
[EN] idDeviceContext::MaxCharWidth: selects glyph set for scale via
     SetFontByScale(scale), computes useScale=scale*useFont->glyphScale and
     returns FtoiFast(activeFont->maxWidth * useScale). SetFontByScale updates
     activeFont->maxWidth from the small/medium/large variant first. Used for
     layout/caret spacing; GUI text metrics only.
[RU] idDeviceContext::MaxCharWidth: выбирает набор глифов для масштаба через
     SetFontByScale(scale), считает useScale=scale*useFont->glyphScale и
     возвращает FtoiFast(activeFont->maxWidth * useScale). SetFontByScale перед
     этим обновляет activeFont->maxWidth из варианта small/medium/large.
     Используется для раскладки/шага курсора; только метрики текста GUI.
@param scale [EN] Text scale / [RU] Масштаб текста
@return [EN] Max character width in pixels / [RU] Макс. ширина символа в пикселях
================
*/
int idDeviceContext::MaxCharWidth(float scale) {
	// [EN] Choose font variant and update activeFont maxWidth for scale. / [RU] Выбрать вариант шрифта и обновить maxWidth активного шрифта под масштаб.
	SetFontByScale(scale);
	// [EN] Effective glyph scale for measurement. / [RU] Эффективный масштаб глифа для измерения.
	float useScale = scale * useFont->glyphScale;
	// [EN] Return scaled max width rounded to int pixels. / [RU] Вернуть масштабированную макс. ширину, округлённую в пиксели.
	return idMath::FtoiFast( activeFont->maxWidth * useScale );
}

/*
================
[EN] idDeviceContext::MaxCharHeight: selects glyph set for scale via
     SetFontByScale(scale), computes useScale=scale*useFont->glyphScale and
     returns FtoiFast(activeFont->maxHeight * useScale). SetFontByScale updates
     activeFont->maxHeight from chosen font variant. Used for line heights and
     wrapping in text widgets; GUI text layout only.
[RU] idDeviceContext::MaxCharHeight: выбирает набор глифов для масштаба через
     SetFontByScale(scale), считает useScale=scale*useFont->glyphScale и
     возвращает FtoiFast(activeFont->maxHeight * useScale). SetFontByScale
     обновляет activeFont->maxHeight из выбранного варианта шрифта.
     Используется для высоты строк и переносов в текстовых виджетах; только
     раскладка текста GUI.
@param scale [EN] Text scale / [RU] Масштаб текста
@return [EN] Max character height in pixels / [RU] Макс. высота символа в пикселях
================
*/
int idDeviceContext::MaxCharHeight(float scale) {
	// [EN] Choose font variant and update activeFont maxHeight for scale. / [RU] Выбрать вариант шрифта и обновить maxHeight активного шрифта под масштаб.
	SetFontByScale(scale);
	// [EN] Effective glyph scale for measurement. / [RU] Эффективный масштаб глифа для измерения.
	float useScale = scale * useFont->glyphScale;
	// [EN] Return scaled max height rounded to int pixels. / [RU] Вернуть масштабированную макс. высоту, округлённую в пиксели.
	return idMath::FtoiFast( activeFont->maxHeight * useScale );
}

/*
================
[EN] idDeviceContext::GetScrollBarImage: returns material used to draw a
     scrollbar piece by enum index. Valid range SCROLLBAR_HBACK..SCROLLBAR_COUNT-1
     returns scrollBarImages[index]; invalid/out-of-range index falls back to
     scrollBarImages[SCROLLBAR_HBACK] (horizontal background). Used by list and
     slider window drawing; affects scrollbar appearance only.
[RU] idDeviceContext::GetScrollBarImage: возвращает материал для отрисовки
     части полосы прокрутки по индексу enum. Допустимый диапазон
     SCROLLBAR_HBACK..SCROLLBAR_COUNT-1 возвращает scrollBarImages[index];
     неверный индекс даёт scrollBarImages[SCROLLBAR_HBACK] (горизонтальный
     фон). Используется отрисовкой списков/ползунков; влияет только на вид
     полос прокрутки.
@param index [EN] Scrollbar part enum index / [RU] Индекс части полосы прокрутки
@return [EN] Material pointer / [RU] Указатель материала
================
*/
const idMaterial *idDeviceContext::GetScrollBarImage(int index) {
	// [EN] Index within valid scrollbar enum range? / [RU] Индекс в допустимом диапазоне enum полосы прокрутки?
	if (index >= SCROLLBAR_HBACK && index < SCROLLBAR_COUNT) {
		// [EN] Return material for requested scrollbar piece. / [RU] Вернуть материал запрошенной части полосы прокрутки.
		return scrollBarImages[index];
	}
	// [EN] Fallback to horizontal background material for invalid index. / [RU] Откат к горизонтальному фону при неверном индексе.
	return scrollBarImages[SCROLLBAR_HBACK];
}

// this only supports left aligned text
/*
================
[EN] idDeviceContext::GetTextRegion: legacy placeholder for computing/wrapping
     text regions (original comment says "this only supports left aligned
     text"). Implementation is disabled: a #if 0 block only declares old local
     variables, then function unconditionally returns NULL; the entire former
     body remains as a large commented-out block below. Callers receive NULL
     and must not rely on a text region; no current GUI behavior depends on it.
[RU] idDeviceContext::GetTextRegion: устаревшая заглушка для вычисления/
     разбиения текстовых областей (оригинальный комментарий: «поддерживает
     только выравнивание по левому краю»). Реализация отключена: блок #if 0
     лишь объявляет старые локальные переменные, затем функция безусловно
     возвращает NULL; всё прежнее тело осталось большим закомментированным
     блоком ниже. Вызывающие получают NULL и не должны полагаться на
     текстовый регион; текущее поведение GUI от этого не зависит.
@param text [EN] Text string (unused) / [RU] Строка текста (не используется)
@param textScale [EN] Text scale (unused) / [RU] Масштаб текста (не используется)
@param rectDraw [EN] Layout rectangle (unused) / [RU] Прямоугольник раскладки (не используется)
@param xStart [EN] Start X (unused) / [RU] Начальный X (не используется)
@param yStart [EN] Start Y (unused) / [RU] Начальный Y (не используется)
@return [EN] Always NULL / [RU] Всегда NULL
================
*/
idRegion *idDeviceContext::GetTextRegion(const char *text, float textScale, idRectangle rectDraw, float xStart, float yStart) {
// [EN] Preprocessor #if 0: legacy GetTextRegion implementation disabled; only declarations below are preprocessed out. / [RU] Препроцессор #if 0: старая реализация GetTextRegion отключена; ниже компилируются только объявления-пустышки.
#if 0
	// [EN] Disabled legacy local pointers for text scanning and line break pointer. / [RU] Отключённые локальные указатели для сканирования текста и указателя переноса строки.
	const char	*p, *textPtr, *newLinePtr;
	// [EN] Disabled legacy line buffer (1024 chars). / [RU] Отключённый буфер строки (1024 символа).
	char		buff[1024];
	// [EN] Disabled legacy ints: byte length, text width, new-line position/width. / [RU] Отключённые int: длина в байтах, ширина текста, позиция/ширина переноса.
	int			len, textWidth, newLine, newLineWidth;
	// [EN] Disabled legacy vertical draw coordinate. / [RU] Отключённая вертикальная координата отрисовки.
	float		y;

	// [EN] Disabled legacy: char advance = max char width at scale + 1. / [RU] Отключено: шаг символа = макс. ширина символа + 1.
	float charSkip = MaxCharWidth(textScale) + 1;
	// [EN] Disabled legacy: line height = max char height at scale. / [RU] Отключено: высота строки = макс. высота символа.
	float lineSkip = MaxCharHeight(textScale);

	// [EN] Disabled legacy initialization of accumulated text width. / [RU] Отключённая инициализация накопленной ширины текста.
	textWidth = 0;
	// [EN] Disabled legacy initialization of new-line pointer. / [RU] Отключённая инициализация указателя новой строки.
	newLinePtr = NULL;
// [EN] End of disabled declaration block. / [RU] Конец отключённого блока объявлений.
#endif
	// [EN] Active function always returns NULL (no text region computed). / [RU] Активная функция всегда возвращает NULL (регион текста не вычисляется).
	return NULL;
/*
	if (text == NULL) {
		return;
	}

	textPtr = text;
	if (*textPtr == '\0') {
		return;
	}

	y = lineSkip + rectDraw.y + yStart;
	len = 0;
	buff[0] = '\0';
	newLine = 0;
	newLineWidth = 0;
	p = textPtr;

	textWidth = 0;
	while (p) {
		if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\0') {
			newLine = len;
			newLinePtr = p + 1;
			newLineWidth = textWidth;
		}

		if ((newLine && textWidth > rectDraw.w) || *p == '\n' || *p == '\0') {
			if (len) {

				float x = rectDraw.x ;

				buff[newLine] = '\0';
				DrawText(x, y, textScale, color, buff, 0, 0, 0);
				if (!wrap) {
					return;
				}
			}

			if (*p == '\0') {
				break;
			}

			y += lineSkip + 5;
			p = newLinePtr;
			len = 0;
			newLine = 0;
			newLineWidth = 0;
			continue;
		}

		buff[len++] = *p++;
		buff[len] = '\0';
		textWidth = TextWidth( buff, textScale, -1 );
	}
*/
}

/*
================
[EN] idDeviceContext::DrawEditCursor: draws the blinking edit text caret when
     visible. Checks `((int)(com_ticNumber >> 4) & 1)` — computed from the
     current console/UI tick counter; if set, returns (half the time cursor is
     hidden, creating blink). Selects ated glyph '_' when overStrikeMode is
     true (overwrite cursor) or '|' when false (insert bar); computes
     yadj=useScale*glyph2->top and draws that glyph via PaintChar at (x,
     y-yadj) using glyph image/UVs/material. Used by text fields and DrawText
     caret calls; affects only visible GUI caret, not text content/gameplay.
[RU] idDeviceContext::DrawEditCursor: рисует мигающий курсор текстового поля,
     когда он видим. Проверяет `((int)(com_ticNumber >> 4) & 1)` по счётчику
     тиков консоли/UI; если бит установлен — выход (половину времени курсор
     скрыт, создавая мигание). Выбирает глиф '_' при overStrikeMode (режим
     замены) или '|' иначе (режим вставки); вычисляет
     yadj=useScale*glyph2->top и рисует этот глиф через PaintChar в (x,
     y-yadj) с размерами/UV/материалом глифа. Используется полями ввода и
     вызовами курсора в DrawText; влияет только на видимый курсор GUI, не на
     текст/геймплей.
@param x [EN] Caret virtual X / [RU] Виртуальный X курсора
@param y [EN] Caret virtual Y / [RU] Виртуальный Y курсора
@param scale [EN] Text scale / [RU] Масштаб текста
================
*/
void idDeviceContext::DrawEditCursor( float x, float y, float scale ) {
	// [EN] Blink phase from tick counter: when odd bit set, hide cursor this frame. / [RU] Фаза мигания по счётчику тиков: при единичном бите скрыть курсор в этом кадре.
	if ( (int)( com_ticNumber >> 4 ) & 1 ) {
		// [EN] Hidden half of blink cycle: do not draw caret. / [RU] Скрытая половина цикла: не рисовать курсор.
		return;
	}
	// [EN] Choose font variant matching text scale. / [RU] Выбрать вариант шрифта под масштаб текста.
	SetFontByScale(scale);
	// [EN] Effective glyph scale = scale * useFont->glyphScale. / [RU] Эффективный масштаб глифа = scale * useFont->glyphScale.
	float useScale = scale * useFont->glyphScale;
	// [EN] Local glyph pointer: overstrike '_' or insert '|' caret glyph. / [RU] Локальный указатель глифа: '_' для замены или '|' для вставки.
	const glyphInfo_t *glyph2 = &useFont->glyphs[(overStrikeMode) ? '_' : '|'];
	// [EN] Vertical adjustment from caret glyph top at effective scale. / [RU] Вертикальная поправка от верха глифа курсора при эффективном масштабе.
	float	yadj = useScale * glyph2->top;
	// [EN] Draw caret glyph quad at (x, y-yadj) with scaled size, UVs and material. / [RU] Нарисовать квад глифа курсора в (x, y-yadj) с масштабированным размером, UV и материалом.
	PaintChar(x, y - yadj,glyph2->imageWidth,glyph2->imageHeight,useScale,glyph2->s,glyph2->t,glyph2->s2,glyph2->t2,glyph2->glyph);
}

/*
================
[EN] idDeviceContext::DrawText(text, textScale, textAlign, color, rectDraw, wrap, cursor, calcOnly, breaks, limit):
     full multi-line GUI text layout/draw routine (all menus, labels, HUD,
     descriptions, lists, edit fields). Sets up font by scale and computes
     charSkip=MaxCharWidth+1 and lineSkip=MaxCharHeight; cursorSkip is charSkip
     if cursor>=0 else 0. Calls SetFontByScale(textScale). For empty text when
     not calcOnly (text NULL or empty): if cursor==0 draws edit cursor at
     rectDraw.x, lineSkip+rectDraw.y; returns FtoiFast(rectDraw.w/charSkip)
     (characters-per-line estimate). Initializes pen y=lineSkip+rectDraw.y,
     line buffer len/newLine/newLineWidth/p, adds offset 0 to breaks if
     provided. Main while(p) loop:
       - If *p is '\n','\r' or NUL sets lineBreak=true; CRLF/LFCR pairs consume
         the second char (p++).
       - nextCharWidth = printable char width or cursorSkip, BUT then
         unconditionally set to 0 due to original "temp hack" FIXME (list/edit
         boxes overflow scrollbars): effectively next char width is ignored for
         overflow checks.
       - If !lineBreak and textWidth+nextCharWidth > rectDraw.w: records a
         mid-word break candidate (newLine=len, newLinePtr=p,
         newLineWidth=textWidth) if len>0 && newLine==0, and sets wordBreak.
       - Else if lineBreak or (wrap && current char is space/tab): stores break
         position newLine=len, newLinePtr=p+1, newLineWidth=textWidth.
       - If lineBreak||wordBreak: calculates aligned x (left/right/center using
         newLineWidth); if wrap||newLine>0 terminates buff at newLine; special
         middle-of-word case increments cursor if wordBreak && cursor>=newLine
         && newLine==len; if !calcOnly draws line via scalar DrawText overload
         accumulating count; removes consumed prefix from cursor (cursor<newLine
         -> -1, else subtract newLine+1); if !wrap returns newLine; stops on
         limit reached (count>limit) or NUL; advances y by lineSkip+5; stops if
         not calcOnly and y>rectDraw.Bottom(); sets p=newLinePtr; records
         p-text in breaks if requested; resets line state (len/newLine/
         newLineWidth/textWidth/bools) and continues.
       - Else appends current byte to buff (NUL-terminated), and updates
         textWidth by glyph advance of last char unless it is C_COLOR_ESCAPE or
         immediately follows C_COLOR_ESCAPE (color codes take no width),
         scaled by textScale*useFont->glyphScale.
     At end returns FtoiFast(rectDraw.w/charSkip) — NOTE original returns
     approximate chars-per-line rather than accumulated drawn count; header
     documentation says number of processed characters, so this is an original
     quirk/ discrepancy. `limit` caps drawn count in wrap path; `calcOnly`
     suppresses drawing; `breaks` records byte offsets. Affects all multi-line
     GUI text layout/wrapping/caret positioning; no gameplay logic.
[RU] idDeviceContext::DrawText(text, textScale, textAlign, color, rectDraw,
     wrap, cursor, calcOnly, breaks, limit): полная многострочная вёрстка/
     отрисовка текста GUI (меню, метки, HUD, описания, списки, поля ввода).
     Настраивает шрифт по масштабу и считает charSkip=MaxCharWidth+1 и
     lineSkip=MaxCharHeight; cursorSkip = charSkip при cursor>=0 иначе 0.
     Вызывает SetFontByScale(textScale). Для пустого текста при !calcOnly
     (text NULL или пустая строка): если cursor==0 рисует курсор в
     rectDraw.x, lineSkip+rectDraw.y; возвращает FtoiFast(rectDraw.w/charSkip)
     (оценка числа символов в строке). Инициализирует перо y=lineSkip+rectDraw.y,
     буфер строки len/newLine/newLineWidth/p, добавляет 0 в breaks если задан.
     Основной цикл while(p):
       - Если *p == '\n','\r' или NUL ставит lineBreak=true; пары CRLF/LFCR
         поглощают второй символ (p++).
       - nextCharWidth = ширина печатного символа или cursorSkip, НО затем
         безусловно обнуляется из-за оригинального «temp hack» FIXME (поля
         списков/ввода выходят за scrollbar): фактически ширина следующего
         символа не влияет на проверку переполнения.
       - Если !lineBreak и textWidth+nextCharWidth > rectDraw.w: запоминает
         кандидата на разрыв внутри слова (newLine=len, newLinePtr=p,
         newLineWidth=textWidth) при len>0 && newLine==0 и ставит wordBreak.
       - Иначе при lineBreak или (wrap && пробел/таб): сохраняет позицию
         разрыва newLine=len, newLinePtr=p+1, newLineWidth=textWidth.
       - Если lineBreak||wordBreak: вычисляет выровненный x (лево/право/центр
         по newLineWidth); при wrap||newLine>0 завершает buff NUL по newLine;
         особый случай разрыва слова увеличивает cursor при wordBreak &&
         cursor>=newLine && newLine==len; если !calcOnly рисует строку через
         скалярную перегрузку DrawText, накапливая count; сдвигает курсор на
         съеденный префикс (cursor<newLine -> -1, иначе вычитает newLine+1);
         если !wrap возвращает newLine; останавливается при достижении лимита
         (count>limit) или NUL; увеличивает y на lineSkip+5; останавливается
         если !calcOnly и y>rectDraw.Bottom(); ставит p=newLinePtr; записывает
         p-text в breaks; сбрасывает состояние строки и продолжает.
       - Иначе добавляет байт в buff (с NUL) и обновляет textWidth на сдвиг
         последнего глифа, если это не C_COLOR_ESCAPE и он не идёт сразу после
         C_COLOR_ESCAPE (цветовые коды ширины не дают), с масштабом
         textScale*useFont->glyphScale.
     В конце возвращает FtoiFast(rectDraw.w/charSkip) — ВНИМАНИЕ: оригинал
     возвращает примерное число символов на строку, а не накопленный count;
     документация в заголовке говорит о числе обработанных символов, это
     особенность/расхождение оригинала. `limit` ограничивает count в режиме
     wrap; `calcOnly` отключает отрисовку; `breaks` пишет смещения байт. Влияет
     на вёрстку/переносы/позицию курсора всего многострочного текста GUI; на
     игровую логику не влияет.
@param text [EN] Text C-string (NULL treated as empty) / [RU] C-строка текста (NULL как пустая)
@param textScale [EN] Text scale / [RU] Масштаб текста
@param textAlign [EN] ALIGN_LEFT/ALIGN_CENTER/ALIGN_RIGHT / [RU] ALIGN_LEFT/ALIGN_CENTER/ALIGN_RIGHT
@param color [EN] RGBA text color / [RU] Цвет текста RGBA
@param rectDraw [EN] Drawing/layout rectangle / [RU] Прямоугольник отрисовки/раскладки
@param wrap [EN] Enable line wrapping / [RU] Включить перенос строк
@param cursor [EN] Edit cursor character index or -1 / [RU] Индекс курсора редактирования или -1
@param calcOnly [EN] True: layout only without drawing / [RU] true: только раскладка без отрисовки
@param breaks [EN] Optional list receiving byte offsets of line starts / [RU] Необязательный список смещений начала строк
@param limit [EN] Max drawn char count for wrap mode (0 = unlimited) / [RU] Лимит нарисованных символов в wrap (0 = без лимита)
@return [EN] In original: approx chars-per-line (or newLine if !wrap early); see doc / [RU] В оригинале: примерное число символов в строке (или newLine при раннем !wrap); см. описание
================
*/
int idDeviceContext::DrawText( const char *text, float textScale, int textAlign, idVec4 color, idRectangle rectDraw, bool wrap, int cursor, bool calcOnly, idList<int> *breaks, int limit ) {
	// [EN] Local pointers: current text cursor p, start textPtr, next line start newLinePtr. / [RU] Локальные указатели: текущий курсор p, начало textPtr, начало следующей строки newLinePtr.
	const char	*p, *textPtr, *newLinePtr;
	// [EN] Local line buffer (up to 1024 bytes, NUL-terminated per wrapped line). / [RU] Локальный буфер строки (до 1024 байт, NUL на каждую строку).
	char		buff[1024];
	// [EN] Local counters: len bytes in buff, newLine break position/width, count drawn glyphs. / [RU] Локальные счётчики: len байт в buff, позиция/ширина переноса newLine, count нарисованных глифов.
	int			len, newLine, newLineWidth, count;
	// [EN] Local vertical pen coordinate y. / [RU] Локальная вертикальная координата пера y.
	float		y;
	// [EN] Local accumulated horizontal text width in current line (in font units scaled later). / [RU] Локальная накопленная ширина текущей строки (в единицах шрифта).
	float		textWidth;

	// [EN] Horizontal character advance = max char width at scale + 1 pixel. / [RU] Горизонтальный шаг символа = макс. ширина символа + 1 пиксель.
	float		charSkip = MaxCharWidth( textScale ) + 1;
	// [EN] Line height = max char height at scale. / [RU] Высота строки = макс. высота символа при масштабе.
	float		lineSkip = MaxCharHeight( textScale );

	// [EN] Width of edit cursor glyph when cursor active (>=0), else 0. / [RU] Ширина глифа курсора при активном курсоре (>=0), иначе 0.
	float		cursorSkip = ( cursor >= 0 ? charSkip : 0 );

	// [EN] Local flags: explicit line break / overflow word break triggered. / [RU] Локальные флаги: явный перенос строки / разрыв из-за переполнения слова.
	bool		lineBreak, wordBreak;

	// [EN] Select font glyph set and update activeFont max sizes for textScale. / [RU] Выбрать набор глифов и обновить макс. размеры activeFont под textScale.
	SetFontByScale( textScale );

	// [EN] Reset measured line width to 0. / [RU] Сбросить измеренную ширину строки в 0.
	textWidth = 0;
	// [EN] No pending new-line pointer initially. / [RU] Указатель следующей строки изначально NULL.
	newLinePtr = NULL;

	// [EN] Empty text (NULL or first byte NUL) and not measurement-only? / [RU] Пустой текст (NULL или первый байт NUL) и не только измерение?
	if (!calcOnly && !(text && *text)) {
		// [EN] Cursor at position 0 in empty field? / [RU] Курсор в позиции 0 в пустом поле?
		if (cursor == 0) {
			// [EN] Set render color for caret. / [RU] Задать цвет рендера для курсора.
			renderSystem->SetColor(color);
			// [EN] Draw edit caret at first line/character position. / [RU] Нарисовать курсор редактирования в начале первой строки.
			DrawEditCursor(rectDraw.x, lineSkip + rectDraw.y, textScale);
		}
		// [EN] Early return for empty text: approximate chars per line based on rect width / charSkip. / [RU] Ранний выход для пустого текста: примерное число символов в строке = ширина / charSkip.
		return idMath::FtoiFast( rectDraw.w / charSkip );
	}

	// [EN] Start text scanning at string start. / [RU] Начать сканирование текста с начала строки.
	textPtr = text;

	// [EN] First line baseline Y = line height + top of drawing rect. / [RU] Y первой строки = высота строки + верх прямоугольника.
	y = lineSkip + rectDraw.y;
	// [EN] Current line buffer length = 0. / [RU] Длина буфера текущей строки = 0.
	len = 0;
	// [EN] Empty the line buffer (NUL-terminated). / [RU] Очистить буфер строки (NUL).
	buff[0] = '\0';
	// [EN] No new-line position recorded. / [RU] Позиция переноса не задана.
	newLine = 0;
	// [EN] New-line width = 0. / [RU] Ширина до переноса = 0.
	newLineWidth = 0;
	// [EN] Scan pointer p starts at text start. / [RU] Указатель сканирования p в начале текста.
	p = textPtr;

	// [EN] Optional breaks output list provided? / [RU] Задан необязательный список breaks?
	if ( breaks ) {
		// [EN] Record byte offset 0 as start of first line. / [RU] Записать смещение 0 — начало первой строки.
		breaks->Append(0);
	}
	// [EN] Reset drawn count accumulator to 0. / [RU] Обнулить счётчик нарисованных глифов.
	count = 0;
	// [EN] Reset accumulated line width. / [RU] Сбросить накопленную ширину строки.
	textWidth = 0;
	// [EN] No line break pending. / [RU] Нет активного переноса.
	lineBreak = false;
	// [EN] No word break pending. / [RU] Нет разрыва слова.
	wordBreak = false;
	// [EN] Main character loop while scan pointer p is valid (set to NULL on break/end). / [RU] Основной цикл по символам пока указатель p действителен (NULL при выходе/конце).
	while (p) {

		// [EN] Newline, carriage return or string NUL triggers a line break. / [RU] Перевод строки, возврат каретки или NUL строки вызывают перенос.
		if ( *p == '\n' || *p == '\r' || *p == '\0' ) {
			// [EN] Mark explicit line break. / [RU] Отметить явный перенос строки.
			lineBreak = true;
			// [EN] CRLF or LFCR pair? detect two-character newline sequence. / [RU] Пара CRLF или LFCR? Проверить двухсимвольный перевод строки.
			if ((*p == '\n' && *(p + 1) == '\r') || (*p == '\r' && *(p + 1) == '\n')) {
				// [EN] Skip second character of newline pair. / [RU] Пропустить второй символ пары перевода строки.
				p++;
			}
		}

		// [EN] Local variable nextCharWidth: width of next printable char at scale, or cursorSkip for non-printable bytes. / [RU] Локальная переменная nextCharWidth: ширина следующего печатного символа или cursorSkip для непредставимых байт.
		int nextCharWidth = ( idStr::CharIsPrintable(*p) ? CharWidth( *p, textScale ) : cursorSkip );
		// FIXME: this is a temp hack until the guis can be fixed not not overflow the bounding rectangles
		//		  the side-effect is that list boxes and edit boxes will draw over their scroll bars
		//	The following line and the !linebreak in the if statement below should be removed
		// [EN] Existing FIXME comments above translated: temporary hack for GUI overflow — forced to 0 below; side effect is list boxes and edit boxes draw over their scroll bars; original says this line and !lineBreak condition eventually should be removed. / [RU] Перевод существующих комментариев FIXME выше: временный хак для переполнения GUI — ниже принудительно 0; побочный эффект: списки и поля ввода рисуются поверх полос прокрутки; оригинал говорит, что эту строку и условие !lineBreak со временем надо убрать.
		nextCharWidth = 0;

		// [EN] Not an explicit line break and accumulated width exceeds rect width? (because nextCharWidth is zeroed, triggers once previous textWidth already overflowed) / [RU] Не явный перенос и накопленная ширина превышает ширину прямоугольника? (т.к. nextCharWidth обнулён, срабатывает когда textWidth уже переполнен)
		if ( !lineBreak && ( textWidth + nextCharWidth ) > rectDraw.w ) {
			// The next character will cause us to overflow, if we haven't yet found a suitable
			// break spot, set it to be this character
			// [EN] Existing comments above translated: overflow occurred and we have text but no earlier suitable break — record this position as a mid-word break candidate. / [RU] Перевод комментариев выше: произошло переполнение, есть текст и не найдена прежняя точка разрыва — запомнить позицию как кандидата на разрыв слова.
			if ( len > 0 && newLine == 0 ) {
				// [EN] Break position = current line length. / [RU] Позиция разрыва = текущая длина строки.
				newLine = len;
				// [EN] Next line starts at current character p. / [RU] Следующая строка начинается с текущего символа p.
				newLinePtr = p;
				// [EN] Line width before break = accumulated textWidth. / [RU] Ширина строки до разрыва = накопленная textWidth.
				newLineWidth = textWidth;
			}
			// [EN] Trigger word break at this overflow position. / [RU] Запустить разрыв слова в позиции переполнения.
			wordBreak = true;
		// [EN] Not overflow: if explicit line break or wrapping at space/tab, this is a valid break point. / [RU] Не переполнение: если явный перенос или перенос по пробелу/табу при wrap — это точка разрыва.
		} else if ( lineBreak || ( wrap && (*p == ' ' || *p == '\t') ) ) {
			// The next character is in view, so if we are a break character, store our position
			// [EN] Existing comment above translated: next character is in view and is break char; record position after it. / [RU] Перевод комментария выше: следующий символ видим и является разделителем; запомнить позицию после него.
			newLine = len;
			// [EN] Next line begins after current character (p+1). / [RU] Следующая строка начинается после текущего символа (p+1).
			newLinePtr = p + 1;
			// [EN] Width of line before break. / [RU] Ширина строки до разрыва.
			newLineWidth = textWidth;
		}

		// [EN] Should current line be flushed/drawn now? / [RU] Пора завершить/нарисовать текущую строку?
		if ( lineBreak || wordBreak ) {
			// [EN] Default aligned line x = rect left. / [RU] Выровненный x строки по умолчанию = левый край прямоугольника.
			float x = rectDraw.x;

			// [EN] Right alignment requested? / [RU] Запрошено выравнивание по правому краю?
			if (textAlign == ALIGN_RIGHT) {
				// [EN] Right-align line using pre-break width newLineWidth. / [RU] Выровнять строку по правому краю по ширине newLineWidth.
				x = rectDraw.x + rectDraw.w - newLineWidth;
			// [EN] Center alignment requested? / [RU] Запрошено выравнивание по центру?
			} else if (textAlign == ALIGN_CENTER) {
				// [EN] Center line horizontally in rectDraw. / [RU] Отцентрировать строку по rectDraw.
				x = rectDraw.x + (rectDraw.w - newLineWidth) / 2;
			}

			// [EN] Wrapping enabled or there is text to draw before newLine? / [RU] Перенос включён или есть текст до newLine?
			if ( wrap || newLine > 0 ) {
				// [EN] Terminate line buffer at break offset newLine. / [RU] Завершить буфер строки NUL по смещению newLine.
				buff[newLine] = '\0';

				// This is a special case to handle breaking in the middle of a word.
				// if we didn't do this, the cursor would appear on the end of this line
				// and the beginning of the next.
				// [EN] Existing comments above translated: special middle-of-word break case — if wordBreak and cursor falls at/after break and break equals line length, move cursor to next line start so caret appears at line start rather than end of current line. / [RU] Перевод комментариев выше: особый случай разрыва слова — если wordBreak и курсор на/после разрыва, а разрыв равен длине строки, сдвинуть курсор на начало следующей строки, чтобы он был в начале, а не в конце строки.
				if ( wordBreak && cursor >= newLine && newLine == len ) {
					// [EN] Shift cursor index forward by one for middle-word break. / [RU] Сдвинуть индекс курсора на 1 при разрыве внутри слова.
					cursor++;
				}
			}

			// [EN] Draw line only when not calculating layout only? / [RU] Рисовать строку, только если не режим только раскладки?
			if (!calcOnly) {
				// [EN] Draw current line buffer with scalar DrawText overload; add its processed glyph count to count. / [RU] Нарисовать буфер строки скалярной перегрузкой DrawText; прибавить число обработанных глифов к count.
				count += DrawText(x, y, textScale, color, buff, 0, 0, 0, cursor);
			}

			// [EN] Cursor lies before this line's break? / [RU] Курсор расположен раньше переноса этой строки?
			if ( cursor < newLine ) {
				// [EN] Caret no longer relevant/visible for subsequent text: disable cursor (-1). / [RU] Курсор больше не относится к последующему тексту: отключить (-1).
				cursor = -1;
			// [EN] Cursor still active (>=0)? adjust by consumed line length + separator. / [RU] Курсор активен (>=0)? Сдвинуть на длину съеденной строки + разделитель.
			} else if ( cursor >= 0 ) {
				// [EN] Rebase cursor index relative to remaining text after current line. / [RU] Пересчитать индекс курсора относительно оставшегося текста после строки.
				cursor -= ( newLine + 1 );
			}

			// [EN] Wrapping disabled? / [RU] Перенос отключён?
			if ( !wrap ) {
				// [EN] Single-line mode: return number of characters processed before break/clip (newLine). / [RU] Однострочный режим: вернуть число символов до переноса/обрезки (newLine).
				return newLine;
			}

			// [EN] Drawn-character limit exceeded or reached string NUL? / [RU] Превышен лимит нарисованных символов или достигнут конец строки NUL?
			if ( ( limit && count > limit ) || *p == '\0' ) {
				// [EN] Stop layout loop. / [RU] Прекратить цикл раскладки.
				break;
			}

			// [EN] Advance vertical pen by line height + 5-pixel line gap. / [RU] Сдвинуть вертикальное перо на высоту строки + 5 пикселей зазора.
			y += lineSkip + 5;

			// [EN] Actual drawing (not calcOnly) and next line lies below rectDraw bottom? / [RU] Реальная отрисовка (не calcOnly) и следующая строка ниже нижней границы rectDraw?
			if ( !calcOnly && y > rectDraw.Bottom() ) {
				// [EN] Stop drawing further lines outside rectangle. / [RU] Прекратить отрисовку строк за пределами прямоугольника.
				break;
			}

			// [EN] Continue scanning at start of next wrapped line. / [RU] Продолжить сканирование с начала следующей перенесённой строки.
			p = newLinePtr;

			// [EN] Record line start offset in breaks list if requested. / [RU] Записать смещение начала строки в breaks, если задан.
			if (breaks) {
				// [EN] Append byte offset p - text as new line start. / [RU] Добавить смещение p - text как начало новой строки.
				breaks->Append(p - text);
			}

			// [EN] Reset line buffer length for next line. / [RU] Сбросить длину буфера для следующей строки.
			len = 0;
			// [EN] Reset new-line break position. / [RU] Сбросить позицию переноса.
			newLine = 0;
			// [EN] Reset new-line width. / [RU] Сбросить ширину до переноса.
			newLineWidth = 0;
			// [EN] Reset measured line width. / [RU] Сбросить измеренную ширину строки.
			textWidth = 0;
			// [EN] Clear line-break flag. / [RU] Сбросить флаг переноса строки.
			lineBreak = false;
			// [EN] Clear word-break flag. / [RU] Сбросить флаг разрыва слова.
			wordBreak = false;
			// [EN] Continue main scanning loop for next line. / [RU] Продолжить основной цикл для следующей строки.
			continue;
		}

		// [EN] Append current text byte to line buffer and advance p. / [RU] Добавить текущий байт текста в буфер строки и сдвинуть p.
		buff[len++] = *p++;
		// [EN] NUL-terminate line buffer after appended byte. / [RU] Завершить буфер строки NUL после добавленного байта.
		buff[len] = '\0';
		// update the width
		// [EN] Existing comment "update the width" above translated: add glyph advance unless last byte is color escape '^' or previous byte was '^' (skip 2-byte color codes). / [RU] Перевод комментария «update the width» выше: прибавить сдвиг глифа, если последний байт не '^' и предыдущий не '^' (пропуск двухбайтовых цветовых кодов).
		if ( *( buff + len - 1 ) != C_COLOR_ESCAPE && (len <= 1 || *( buff + len - 2 ) != C_COLOR_ESCAPE)) {
			// [EN] Accumulate scaled glyph advance for last appended character into textWidth. / [RU] Прибавить масштабированный сдвиг глифа последнего символа к textWidth.
			textWidth += textScale * useFont->glyphScale * useFont->glyphs[ (const unsigned char)*( buff + len - 1 ) ].xSkip;
		}
	}

	// [EN] Final return in original: approximate characters per line (rectDraw.w / charSkip), not accumulated drawn count (quirk/ discrepancy with header docs). / [RU] Итоговый возврат в оригинале: примерное число символов в строке (rectDraw.w / charSkip), а не накопленный count (особенность/расхождение с документацией заголовка).
	return idMath::FtoiFast( rectDraw.w / charSkip );
}

/*
=============
idRectangle::String
=============
*/
/*
================
[EN] idRectangle::String: implementation of idRectangle::String declared in
     Rectangle.h (placed at end of DeviceContext.cpp). Formats this rectangle
     as text "x y w h" with 2 decimal places using a static rotating ring of 8
     char buffers (so multiple calls in one expression/printf don't overwrite
     each other). Not thread-safe; values overwrite after 8 later calls. Used
     for debug/log/GUI string conversion of rectangles; no gameplay logic.
[RU] idRectangle::String: реализация idRectangle::String из Rectangle.h (в
     конце DeviceContext.cpp). Форматирует прямоугольник как строку "x y w h" с
     двумя знаками после запятой, используя статическое кольцо из 8 буферов
     (чтобы несколько вызовов в одном выражении/printf не перезаписывали друг
     друга). Не потокобезопасно; значения перезаписываются после 8 следующих
     вызовов. Используется для отладочного/лог/строкового вывода прямоугольников
     GUI; игровой логики не затрагивает.
@return [EN] Pointer to one of 8 static formatted buffers / [RU] Указатель на один из 8 статических буферов
================
*/
char *idRectangle::String( void ) const {
	// [EN] Local static rotating buffer index (0..7), shared across calls. / [RU] Локальный статический индекс кольцевого буфера (0..7), общий для вызовов.
	static	int		index = 0;
	// [EN] Local static ring of 8 char buffers (48 bytes each) for simultaneous strings. / [RU] Локальное статическое кольцо из 8 буферов (по 48 байт) для одновременных строк.
	static	char	str[ 8 ][ 48 ];
	// [EN] Local pointer to selected output buffer. / [RU] Локальный указатель на выбранный выходной буфер.
	char	*s;

	// use an array so that multiple toString's won't collide
	// [EN] Existing comment "use an array so that multiple toString's won't collide" above translated: select current ring buffer slot. / [RU] Перевод комментария «use an array so that multiple toString's won't collide» выше: выбрать текущий слот кольца.
	s = str[ index ];
	// [EN] Advance shared ring index modulo 8 for next call. / [RU] Сдвинуть общий индекс кольца по модулю 8 для следующего вызова.
	index = (index + 1)&7;

	// [EN] Format rectangle fields x,y,w,h with two decimal digits into selected buffer. / [RU] Отформатировать поля прямоугольника x,y,w,h с двумя знаками после запятой в выбранный буфер.
	sprintf( s, "%.2f %.2f %.2f %.2f", x, y, w, h );

	// [EN] Return formatted buffer pointer. / [RU] Вернуть указатель отформатированного буфера.
	return s;
}
