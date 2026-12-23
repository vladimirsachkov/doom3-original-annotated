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
[EN] File overview (ChoiceWindow.cpp): implementation of idChoiceWindow, the GUI
     widget that lets the player cycle through a list of choices (settings,
     resolutions, yes/no options, map/game options) with arrows/keys/mouse and
     stores the selection in a cvar or GUI variable. It updates menus/settings
     values and scripts; does not directly change the 3D game world except through
     the cvar/GUI values the game reads.
[RU] Обзор файла (ChoiceWindow.cpp): реализация idChoiceWindow — виджета GUI,
     позволяющего игроку перебирать список вариантов (настройки, разрешения,
     да/нет, параметры карты/игры) стрелками/клавишами/мышью и сохраняющего выбор
     в cvar или переменной GUI. Обновляет значения меню/настроек и скрипты; на
     3D-мир напрямую не влияет, кроме значений cvar/GUI, которые читает игра.
=============================================================================
*/
// [EN] Include precompiled engine headers. / [RU] Подключение предкомпилированных заголовков движка.
#include "../idlib/precompiled.h"
#pragma hdrstop

// [EN] Include device context for drawing text/rectangles. / [RU] Подключение контекста устройства для отрисовки текста/прямоугольников.
#include "DeviceContext.h"
// [EN] Include base idWindow declaration/behavior. / [RU] Подключение базового idWindow (поведение/поля).
#include "Window.h"
// [EN] Include local user interface definitions (state/cursors/actions). / [RU] Подключение локального интерфейса (состояние/курсор/действия).
#include "UserInterfaceLocal.h"
// [EN] Include this class declaration/members. / [RU] Подключение объявления класса/полей.
#include "ChoiceWindow.h"

/*
====================
idChoiceWindow::InitVars
[EN] InitVars: resolves the cvar referenced by cvarStr (warns/returns if missing),
     registers cvar/gui strings in updateStr and initializes update state from the
     GUI dictionary. Prepares choice value synchronization with settings.
[RU] InitVars: находит cvar из cvarStr (предупреждает/выходит если нет),
     регистрирует строки cvar/gui в updateStr и инициализирует состояние обновления
     из словаря GUI. Готовит синхронизацию выбора с настройками.
====================
*/
/*
============
idChoiceWindow::InitVars
============
*/
	// [EN] Entry: bind cvar/gui variables for this choice widget. / [RU] Вход: привязка переменных cvar/gui для виджета выбора.
void idChoiceWindow::InitVars( ) {
	// [EN] If a cvar name is configured, look it up for reading/writing the choice. / [RU] Если задано имя cvar, найти его для чтения/записи выбора.
	if ( cvarStr.Length() ) {
	// [EN] Find cvar by name in cvar system. / [RU] Найти cvar по имени в системе cvar.
		cvar = cvarSystem->Find( cvarStr );
	// [EN] Missing cvar: warn about invalid GUI reference and abort init. / [RU] Нет cvar: предупредить о неверной ссылке в GUI и прервать init.
		if ( !cvar ) {
			common->Warning( "idChoiceWindow::InitVars: gui '%s' window '%s' references undefined cvar '%s'", gui->GetSourceFile(), name.c_str(), cvarStr.c_str() );
			return;
		}
	// [EN] Add cvar string variable to updateStr so changes are tracked/synced. / [RU] Добавить строковую переменную cvar в updateStr для отслеживания/синхронизации.
		updateStr.Append( &cvarStr );
	}
	// [EN] If a GUI state variable name is configured, add it to updateStr too. / [RU] Если задано имя GUI-переменной, также добавить её в updateStr.
	if ( guiStr.Length() ) {
		updateStr.Append( &guiStr );
	}
	// [EN] Give updateStr the GUI state dictionary to resolve GUI variables. / [RU] Передать updateStr словарь состояния GUI для доступа к GUI-переменным.
	updateStr.SetGuiInfo( gui->GetStateDict() );
	// [EN] Initial update of choice/cvar/gui values from current source. / [RU] Начальное обновление значений выбора/cvar/gui из текущего источника.
	updateStr.Update();
}

/*
====================
idChoiceWindow::CommonInit
[EN] CommonInit: initializes default choice widget state — currentChoice=0,
     choiceType=0, cvar=NULL, liveUpdate=true, empty choices list.
[RU] CommonInit: задаёт исходное состояние виджета выбора — currentChoice=0,
     choiceType=0, cvar=NULL, liveUpdate=true, пустой список choices.
====================
*/
/*
============
idChoiceWindow::CommonInit
============
*/
	// [EN] Entry: reset choice widget fields to defaults. / [RU] Вход: сброс полей виджета выбора к значениям по умолчанию.
void idChoiceWindow::CommonInit() {
	// [EN] Start on first choice index. / [RU] Начать с первого индекса выбора.
	currentChoice = 0;
	// [EN] Default choice type 0 (stores integer index) vs 1 (stores string value). / [RU] Тип выбора по умолчанию 0 (хранит индекс) или 1 (хранит строку).
	choiceType = 0;
	// [EN] No bound cvar until InitVars finds cvarStr. / [RU] Нет привязанного cvar до поиска в InitVars.
	cvar = NULL;
	// [EN] Enable immediate cvar/gui live updates by default. / [RU] Включить немедленное live-обновление cvar/gui по умолчанию.
	liveUpdate = true;
	// [EN] Clear parsed choice strings. / [RU] Очистить разобранные строки выбора.
	choices.Clear();
}

	// [EN] Constructor with device context and GUI: stores dc/gui and calls CommonInit. / [RU] Конструктор с контекстом устройства и GUI: сохраняет dc/gui и вызывает CommonInit.
idChoiceWindow::idChoiceWindow(idDeviceContext *d, idUserInterfaceLocal *g) : idWindow(d, g) {
	// [EN] Store drawing device context. / [RU] Сохранить контекст отрисовки.
	dc = d;
	// [EN] Store owning GUI instance. / [RU] Сохранить интерфейс-владелец.
	gui = g;
	// [EN] Initialize default fields. / [RU] Инициализировать поля по умолчанию.
	CommonInit();
}

	// [EN] GUI-only constructor: stores gui and calls CommonInit. / [RU] Конструктор только с GUI: сохраняет gui и вызывает CommonInit.
idChoiceWindow::idChoiceWindow(idUserInterfaceLocal *g) : idWindow(g) {
	gui = g;
	CommonInit();
}

	// [EN] Destructor: inline empty; owned GUI/strings clean up themselves. / [RU] Деструктор: пустой; строки/GUI очищаются сами.
idChoiceWindow::~idChoiceWindow() {

}

	// [EN] Event entry point. / [RU] Точка входа события.
void idChoiceWindow::RunNamedEvent( const char* eventName ) {
	// [EN] Local event name copy and extracted group name. / [RU] Локальная копия имени события и извлечённое имя группы.
	idStr event, group;

	// [EN] cvar read event: refresh choice from cvar/gui state (force) if group matches. / [RU] Событие cvar read: обновить выбор из cvar/gui (принудительно), если группа совпадает.
	if ( !idStr::Cmpn( eventName, "cvar read ", 10 ) ) {
		event = eventName;
		group = event.Mid( 10, event.Length() - 10 );
		if ( !group.Cmp( updateGroup ) ) {
			UpdateVars( true, true );
		}
	// [EN] cvar write event: write current choice back to cvar/gui (force) if group matches. / [RU] Событие cvar write: записать текущий выбор обратно в cvar/gui, если группа совпадает.
	} else if ( !idStr::Cmpn( eventName, "cvar write ", 11 ) ) {
		event = eventName;
		group = event.Mid( 11, event.Length() - 11 );
		if ( !group.Cmp( updateGroup ) ) {
			UpdateVars( false, true );
		}
	}
}

	// [EN] Skip synchronization unless forced or live updates enabled. / [RU] Пропустить синхронизацию, если не force и liveUpdate выключен.
void idChoiceWindow::UpdateVars( bool read, bool force ) {
	if ( force || liveUpdate ) {
	// [EN] If cvar bound and needs update, copy value from or into cvar depending on read flag. / [RU] Если cvar привязан и требует обновления, скопировать значение из/в cvar по флагу read.
		if ( cvar && cvarStr.NeedsUpdate() ) {
			if ( read ) {
		// [EN] Read direction: take cvar's current string into cvarStr. / [RU] Чтение: взять строку cvar в cvarStr.
				cvarStr.Set( cvar->GetString() );
			} else {
		// [EN] Write direction: set cvar from cvarStr (choice index/value). / [RU] Запись: задать cvar из cvarStr (индекс/значение выбора).
				cvar->SetString( cvarStr.c_str() );
			}
		}
	// [EN] In write mode also store current choice index in bound GUI string variable if needed. / [RU] В режиме записи также сохранить индекс выбора в GUI-строку при необходимости.
		if ( !read && guiStr.NeedsUpdate() ) {
		// [EN] Format currentChoice as decimal string and assign to guiStr. / [RU] Отформатировать currentChoice в десятичную строку и присвоить guiStr.
			guiStr.Set( va( "%i", currentChoice ) );
		}
	}
}

	// [EN] Entry: local key code and action flags. / [RU] Вход: локальный код клавиши и флаги действий.
const char *idChoiceWindow::HandleEvent(const sysEvent_t *event, bool *updateVisuals) {
	// [EN] Key code being processed (keyboard/character). / [RU] Код обрабатываемой клавиши (клавиатура/символ).
	int key;
	// [EN] True when action movement happened and ON_ACTION should run. / [RU] true когда выбор изменился и нужно выполнить ON_ACTION.
	bool runAction = false;
	// [EN] True when release script should also run after character selection. / [RU] true когда после выбора символом нужно выполнить ON_ACTIONRELEASE.
	bool runAction2 = false;

	// [EN] Keyboard/mouse button event handling. / [RU] Обработка события клавиши/кнопки.
	if ( event->evType == SE_KEY ) {
	// [EN] Extract key/button code. / [RU] Извлечь код клавиши/кнопки.
		key = event->evValue;

	// [EN] Right arrow / keypad-right / left mouse click: move to next choice (wrapping to 0). / [RU] Стрелка вправо / keypad / левая кнопка мыши: следующий выбор (по кругу к 0).
		if ( key == K_RIGHTARROW || key == K_KP_RIGHTARROW || key == K_MOUSE1)  {
			// never affects the state, but we want to execute script handlers anyway
		// [EN] Key release: run release script only, don't change state; return cmd. / [RU] Отпускание: только release-скрипт, состояние не менять; вернуть cmd.
			if ( !event->evValue2 ) {
				RunScript( ON_ACTIONRELEASE );
				return cmd;
			}
	// [EN] Advance current choice by one. / [RU] Увеличить текущий выбор на 1.
			currentChoice++;
	// [EN] Wrap from last choice back to first. / [RU] Переход с последнего выбора на первый.
			if (currentChoice >= choices.Num()) {
				currentChoice = 0;
			}
	// [EN] Mark that ON_ACTION script should run. / [RU] Отметить запуск ON_ACTION.
			runAction = true;
		}

	// [EN] Left arrow / keypad-left / right mouse: move to previous choice (wrapping to last). / [RU] Стрелка влево / keypad / правая кнопка: предыдущий выбор (по кругу к последнему).
		if ( key == K_LEFTARROW || key == K_KP_LEFTARROW || key == K_MOUSE2) {
			// never affects the state, but we want to execute script handlers anyway
		// [EN] Release event: run release script and return command. / [RU] Отпускание: release-скрипт и вернуть команду.
			if ( !event->evValue2 ) {
				RunScript( ON_ACTIONRELEASE );
				return cmd;
			}
	// [EN] Decrement current choice by one. / [RU] Уменьшить текущий выбор на 1.
			currentChoice--;
	// [EN] Wrap below 0 to last choice index. / [RU] Переход ниже 0 к последнему индексу.
			if (currentChoice < 0) {
				currentChoice = choices.Num() - 1;
			}
	// [EN] Mark ON_ACTION for left movement. / [RU] Отметить ON_ACTION для левого переключения.
			runAction = true;
		}

	// [EN] Other key releases with no handled action: ignore and return empty. / [RU] Прочие отпускания без действия: игнорировать, вернуть пустую строку.
		if ( !event->evValue2 ) {
			// is a key release with no action catch
			return "";
		}

	// [EN] Character event handling: choose matching choice by first letter. / [RU] Обработка символьного события: выбрать вариант по первой букве.
	} else if ( event->evType == SE_CHAR ) {

	// [EN] Character code → key for comparison. / [RU] Код символа для сравнения.
		key = event->evValue;

	// [EN] Candidate wrapped choice index if matching letter is before currentChoice (starts -1 = none). / [RU] Кандидат закольцованного выбора, если буква раньше текущего (-1 = нет).
		int potentialChoice = -1;
	// [EN] Loop over all choices to find match (wrapping search). / [RU] Цикл по всем choices для поиска совпадения (с закольцовкой).
		for ( int i = 0; i < choices.Num(); i++ ) {
	// [EN] Case-insensitive compare of first character of choice with key. / [RU] Сравнение первого символа варианта с клавишей без учёта регистра.
			if ( toupper(key) == toupper(choices[i][0]) ) {
	// [EN] If match is before current choice and no candidate yet, remember it for wrap-around. / [RU] Если совпадение раньше текущего и кандидата нет, запомнить для перехода по кругу.
				if ( i < currentChoice && potentialChoice < 0 ) {
					potentialChoice = i;
	// [EN] If match is after current choice, select it immediately and stop search. / [RU] Если совпадение позже текущего, выбрать сразу и остановить поиск.
				} else if ( i > currentChoice ) {
					potentialChoice = -1;
					currentChoice = i;
					break;
				}
			}
		}
	// [EN] If only wrapped candidate found, choose it. / [RU] Если найден только закольцованный кандидат, выбрать его.
		if ( potentialChoice >= 0 ) {
			currentChoice = potentialChoice;
		}

	// [EN] Character selection triggers action and later release script. / [RU] Выбор символом запускает action и затем release-скрипт.
		runAction = true;
		runAction2 = true;

	// [EN] Other event types: ignore and return empty command. / [RU] Другие типы событий: игнорировать и вернуть пустую строку.
	} else {
		return "";
	}

	// [EN] Run ON_ACTION script if selection changed. / [RU] Запустить ON_ACTION при изменении выбора.
	if ( runAction ) {
		RunScript( ON_ACTION );
	}

	// [EN] Store choice in cvarStr: type 0 stores integer index, type 1 stores mapped value/string. / [RU] Сохранить выбор в cvarStr: тип 0 — индекс, тип 1 — значение/строка.
	if ( choiceType == 0 ) {
	// [EN] Type 0: cvar value is current choice index as text. / [RU] Тип 0: значение cvar — индекс выбора текстом.
		cvarStr.Set( va( "%i", currentChoice ) );
	// [EN] Type 1: if explicit values exist, use values[currentChoice]. / [RU] Тип 1: если есть values, использовать values[currentChoice].
	} else if ( values.Num() ) {
		cvarStr.Set( values[ currentChoice ] );
	// [EN] Otherwise type 1 uses the display choice string itself. / [RU] Иначе тип 1 использует саму строку выбора.
	} else {
		cvarStr.Set( choices[ currentChoice ] );
	}

	// [EN] Push new choice to cvar/GUI via UpdateVars(write). / [RU] Записать новый выбор в cvar/GUI через UpdateVars(write).
	UpdateVars( false );

	// [EN] Run release script for character selection. / [RU] Запустить release-скрипт после выбора символом.
	if ( runAction2 ) {
		RunScript( ON_ACTIONRELEASE );
	}

	// [EN] Return command string gathered from scripts (or empty). / [RU] Вернуть строку команды из скриптов (или пустую).
	return cmd;
}

	// [EN] Entry: validate choice list/index. / [RU] Вход: проверка списка/индекса выбора.
void idChoiceWindow::ValidateChoice() {
	// [EN] Out-of-range index: reset to first choice. / [RU] Индекс вне диапазона: сбросить на первый.
	if ( currentChoice < 0 || currentChoice >= choices.Num() ) {
		currentChoice = 0;
	}
	// [EN] Empty choices list: add fallback text so widget has something to draw. / [RU] Пустой список: добавить текст-заглушку для отрисовки.
	if ( choices.Num() == 0 ) {
		choices.Append( "No Choices Defined" );
	}
}

	// [EN] Entry: reconcile currentChoice with cvar/gui variables. / [RU] Вход: согласовать currentChoice с cvar/gui.
void idChoiceWindow::UpdateChoice() {
	// [EN] No update variables configured (no cvar/gui): nothing to sync. / [RU] Нет update-переменных (cvar/gui): синхронизировать нечего.
	if ( !updateStr.Num() ) {
		return;
	}
	// [EN] Read latest cvar/GUI values into widget variables. / [RU] Прочитать актуальные cvar/GUI в переменные виджета.
	UpdateVars( true );
	// [EN] Refresh updateStr sources from GUI state. / [RU] Обновить источники updateStr из состояния GUI.
	updateStr.Update();
	// [EN] Type 0: current choice stored as integer index. / [RU] Тип 0: текущий выбор хранится как целочисленный индекс.
	if ( choiceType == 0 ) {
		// ChoiceType 0 stores current as an integer in either cvar or gui
		// If both cvar and gui are defined then cvar wins, but they are both updated
	// [EN] If first update variable changed, parse its string as integer index. / [RU] Если первая переменная обновилась, разобрать её как индекс.
		if ( updateStr[ 0 ]->NeedsUpdate() ) {
			currentChoice = atoi( updateStr[ 0 ]->c_str() );
		}
	// [EN] Validate parsed index. / [RU] Проверить разобранный индекс.
		ValidateChoice();
	} else {
		// ChoiceType 1 stores current as a cvar string
	// [EN] Type 1: choice stored as string; c = number of entries to search. / [RU] Тип 1: выбор строкой; c — число искомых элементов.
		int c = ( values.Num() ) ? values.Num() : choices.Num();
	// [EN] Search index i. / [RU] Индекс поиска i.
		int i;
	// [EN] Scan choices/values for case-insensitive match with cvarStr. / [RU] Просканировать choices/values на совпадение с cvarStr без учёта регистра.
		for ( i = 0; i < c; i++ ) {
			if ( idStr::Icmp( cvarStr.c_str(), ( values.Num() ) ? values[i] : choices[i] ) == 0 ) {
				break;
			}
		}
	// [EN] No match: fall back to first choice (i=0). / [RU] Нет совпадения: выбрать первый (i=0).
		if (i == c) {
			i = 0;
		}
	// [EN] Assign matching index and validate. / [RU] Присвоить найденный индекс и проверить.
		currentChoice = i;
		ValidateChoice();
	}
}

	// [EN] Entry: parse custom properties or delegate. / [RU] Вход: разбор своих свойств или делегирование.
bool idChoiceWindow::ParseInternalVar(const char *_name, idParser *src) {
	// [EN] choicetype property: integer selects how choice is stored. / [RU] Свойство choicetype: целое задаёт способ хранения выбора.
	if (idStr::Icmp(_name, "choicetype") == 0) {
		choiceType = src->ParseInt();
		return true;
	}
	// [EN] currentchoice property: initial selected index. / [RU] Свойство currentchoice: начальный выбранный индекс.
	if (idStr::Icmp(_name, "currentchoice") == 0) {
		currentChoice = src->ParseInt();
		return true;
	}
	// [EN] Unknown property: let base window parse it. / [RU] Неизвестное свойство: передать базовому окну.
	return idWindow::ParseInternalVar(_name, src);
}


	// [EN] Entry: map known property names to member idWinVar objects. / [RU] Вход: сопоставить имена свойств членам-переменным idWinVar.
idWinVar *idChoiceWindow::GetWinVarByName(const char *_name, bool fixup, drawWin_t** owner) {
	// [EN] "choices": semicolon-separated display choices string variable. / [RU] "choices": строка вариантов через точку с запятой.
	if ( idStr::Icmp( _name, "choices" ) == 0 ) {
		return &choicesStr;
	}
	// [EN] "values": semicolon-separated actual values corresponding to choices. / [RU] "values": строка значений, соответствующих вариантам.
	if ( idStr::Icmp( _name, "values" ) == 0 ) {
		return &choiceVals;
	}
	// [EN] "cvar": bound console variable name/value string. / [RU] "cvar": имя/значение привязанного cvar.
	if ( idStr::Icmp( _name, "cvar" ) == 0 ) {
		return &cvarStr;
	}
	// [EN] "gui": bound GUI state variable string. / [RU] "gui": привязанная строка состояния GUI.
	if ( idStr::Icmp( _name, "gui" ) == 0 ) {
		return &guiStr;
	}
	// [EN] "liveUpdate": flag enabling immediate cvar/gui updates. / [RU] "liveUpdate": флаг немедленного обновления cvar/gui.
	if ( idStr::Icmp( _name, "liveUpdate" ) == 0 ) {
		return &liveUpdate;
	}
	// [EN] "updateGroup": group name for cvar read/write named events. / [RU] "updateGroup": имя группы для событий cvar read/write.
	if ( idStr::Icmp( _name, "updateGroup" ) == 0 ) {
		return &updateGroup;
	}

	// [EN] Unknown variable: fallback to base window lookup. / [RU] Неизвестная переменная: поиск в базовом окне.
	return idWindow::GetWinVarByName(_name, fixup, owner);
}

	// [EN] Entry: rebuild choice/value lists if source strings changed. / [RU] Вход: перестроить списки вариантов/значений при изменении строк.
// update the lists whenever the WinVar have changed
	// [EN] Entry function implementation. / [RU] Реализация функции.
void idChoiceWindow::UpdateChoicesAndVals( void ) {
	// [EN] Local token for lexer parsing. / [RU] Локальный токен лексера.
	idToken token;
	// [EN] Temporary strings accumulating one choice/value and spare buffer. / [RU] Временные строки для накопления варианта/значения и запасной буфер.
	idStr str2, str3;
	// [EN] Lexer used to parse semicolon-separated choices/values. / [RU] Лексер для разбора вариантов/значений через точку с запятой.
	idLexer src;

	// [EN] If choices string changed since last parse, rebuild choices list. / [RU] Если строка choices изменилась, перестроить список вариантов.
	if ( latchedChoices.Icmp( choicesStr ) ) {
	// [EN] Clear old choices before reparse. / [RU] Очистить старые варианты перед разбором.
		choices.Clear();
	// [EN] Reset lexer source before loading new choices text. / [RU] Сбросить источник лексера перед загрузкой текста choices.
		src.FreeSource();
	// [EN] Lexer flags: no fatal errors, allow path names/multichar/backslash concatenation. / [RU] Флаги лексера: без фатальных ошибок, пути/многосимвольные/обратные слэши.
		src.SetFlags( LEXFL_NOFATALERRORS | LEXFL_ALLOWPATHNAMES | LEXFL_ALLOWMULTICHARLITERALS | LEXFL_ALLOWBACKSLASHSTRINGCONCAT );
	// [EN] Load choices string as memory source named <ChoiceList>. / [RU] Загрузить строку choices как источник <ChoiceList>.
		src.LoadMemory( choicesStr, choicesStr.Length(), "<ChoiceList>" );
	// [EN] Only parse if lexer loaded successfully. / [RU] Разбирать только при успешной загрузке лексера.
		if ( src.IsLoaded() ) {
	// [EN] Read tokens until end; build each choice up to ';'. / [RU] Читать токены до конца; собирать вариант до ';'.
			while( src.ReadToken( &token ) ) {
	// [EN] Semicolon terminates current choice entry. / [RU] Точка с запятой завершает текущий вариант.
				if ( token == ";" ) {
	// [EN] If accumulated choice nonempty, trim/localize and append; reset accumulator. / [RU] Если накоплен вариант, обрезать/локализовать, добавить и сбросить буфер.
					if ( str2.Length() ) {
						str2.StripTrailingWhitespace();
						str2 = common->GetLanguageDict()->GetString( str2 );
						choices.Append(str2);
						str2 = "";
					}
					continue;
				}
	// [EN] Append token and space to current choice accumulator. / [RU] Добавить токен и пробел в накопитель варианта.
				str2 += token;
				str2 += " ";
			}
	// [EN] After loop, flush last accumulated choice (no trailing semicolon). / [RU] После цикла сохранить последний вариант (без завершающей ';').
			if ( str2.Length() ) {
				str2.StripTrailingWhitespace();
				choices.Append( str2 );
			}
		}
	// [EN] Remember parsed choices string to avoid reparsing unchanged text. / [RU] Запомнить разобранную строку choices, чтобы не парсить заново.
		latchedChoices = choicesStr.c_str();
	}
	// [EN] If values string exists and changed, rebuild values list. / [RU] Если строка values есть и изменилась, перестроить список значений.
	if ( choiceVals.Length() && latchedVals.Icmp( choiceVals ) ) {
	// [EN] Clear old values before reparse. / [RU] Очистить старые значения перед разбором.
		values.Clear();
	// [EN] Reset lexer source before loading values text. / [RU] Сбросить источник лексера перед загрузкой values.
		src.FreeSource();
	// [EN] Lexer flags for values parsing. / [RU] Флаги лексера для значений.
		src.SetFlags( LEXFL_ALLOWPATHNAMES | LEXFL_ALLOWMULTICHARLITERALS | LEXFL_ALLOWBACKSLASHSTRINGCONCAT );
	// [EN] Load values text as <ChoiceVals> memory source. / [RU] Загрузить текст values как <ChoiceVals>.
		src.LoadMemory( choiceVals, choiceVals.Length(), "<ChoiceVals>" );
	// [EN] Clear value accumulator. / [RU] Очистить накопитель значения.
		str2 = "";
	// [EN] Flag tracking a leading minus sign for negative value. / [RU] Флаг ведущего минуса для отрицательного значения.
		bool negNum = false;
	// [EN] Parse value tokens if lexer loaded. / [RU] Разбирать значения, если лексер загружен.
		if ( src.IsLoaded() ) {
	// [EN] Read tokens; handle leading '-', ';' terminators and token accumulation. / [RU] Читать токены; обрабатывать ведущий '-', ';' и накопление.
			while( src.ReadToken( &token ) ) {
	// [EN] Minus token marks next collected token as negative. / [RU] Токен минуса делает следующий токен отрицательным.
				if (token == "-") {
					negNum = true;
					continue;
				}
	// [EN] Semicolon ends current value; append trimmed value and reset buffer. / [RU] Точка с запятой завершает значение; добавить обрезанное и сбросить буфер.
				if (token == ";") {
					if (str2.Length()) {
						str2.StripTrailingWhitespace();
						values.Append( str2 );
						str2 = "";
					}
					continue;
				}
	// [EN] If a minus was seen, prepend '-' to current value buffer. / [RU] Если был минус, добавить '-' в начало буфера значения.
				if ( negNum ) {
					str2 += "-";
					negNum = false;
				}
	// [EN] Append value token and space to accumulator. / [RU] Добавить токен значения и пробел в накопитель.
				str2 += token;
				str2 += " ";
			}
	// [EN] Flush last value after loop. / [RU] Сохранить последнее значение после цикла.
			if ( str2.Length() ) {
				str2.StripTrailingWhitespace();
				values.Append( str2 );
			}
		}
	// [EN] Warn if number of values doesn't match number of choices (misconfigured GUI). / [RU] Предупредить, если число значений не совпадает с числом вариантов (ошибка GUI).
		if ( choices.Num() != values.Num() ) {
			common->Warning( "idChoiceWindow:: gui '%s' window '%s' has value count unequal to choices count", gui->GetSourceFile(), name.c_str());
		}
	// [EN] Remember parsed values string. / [RU] Запомнить разобранную строку values.
		latchedVals = choiceVals.c_str();
	}
}

	// [EN] Entry: finalize parsing of choice window. / [RU] Вход: завершение разбора окна выбора.
void idChoiceWindow::PostParse() {
	// [EN] Run base window post-parse first. / [RU] Сначала выполнить базовый PostParse.
	idWindow::PostParse();
	// [EN] Parse choice/value lists from strings. / [RU] Разобрать списки choices/values.
	UpdateChoicesAndVals();

	// [EN] Bind cvar/gui and initialize update tracking. / [RU] Привязать cvar/gui и инициализировать отслеживание.
	InitVars();
	// [EN] Load current choice from bound cvar/gui. / [RU] Загрузить текущий выбор из cvar/gui.
	UpdateChoice();
	// [EN] Push initial choice into cvar/gui if needed. / [RU] Записать начальный выбор в cvar/gui при необходимости.
	UpdateVars(false);

	// [EN] Mark window focusable (keyboard arrows can operate it). / [RU] Пометить окно фокусируемым (стрелки могут управлять им).
	flags |= WIN_CANFOCUS;
}

	// [EN] Entry: draw choice widget at time/position. / [RU] Вход: отрисовка виджета выбора.
void idChoiceWindow::Draw(int time, float x, float y) {
	// [EN] Start with foreground text color. / [RU] Начать с цвета текста переднего плана.
	idVec4 color = foreColor;

	// [EN] Refresh parsed choices/values if strings changed. / [RU] Обновить разобранные списки при изменении строк.
	UpdateChoicesAndVals();
	// [EN] Refresh current choice from cvar/gui before drawing. / [RU] Обновить текущий выбор из cvar/gui перед отрисовкой.
	UpdateChoice();

	// [EN] Original note: force left alignment because many .gui files set textAlign incorrectly historically. / [RU] Примечание оригинала: принудительно выравнивание влево, т.к. многие .gui задают textAlign неверно.
	// FIXME: It'd be really cool if textAlign worked, but a lot of the guis have it set wrong because it used to not work
	// [EN] Force left text alignment. / [RU] Принудительно выставить выравнивание влево.
	textAlign = 0;

	// [EN] Optional shadow pass: draw the same choice text offset in black behind main text. / [RU] Необязательная тень: нарисовать тот же текст со смещением чёрным позади основного.
	if ( textShadow ) {
	// [EN] Copy display text of current choice for shadow. / [RU] Копия текста текущего выбора для тени.
		idStr shadowText = choices[currentChoice];
	// [EN] Copy text rectangle for shadow drawing. / [RU] Копия прямоугольника текста для тени.
		idRectangle shadowRect = textRect;

	// [EN] Strip color escape codes from shadow text. / [RU] Убрать цветовые коды из текста тени.
		shadowText.RemoveColors();
	// [EN] Offset shadow rectangle right/down by textShadow pixels. / [RU] Сместить прямоугольник тени на textShadow.
		shadowRect.x += textShadow;
		shadowRect.y += textShadow;

	// [EN] Draw black shadow text without wrapping and without caret. / [RU] Нарисовать чёрную тень без переноса и курсора.
		dc->DrawText( shadowText, textScale, textAlign, colorBlack, shadowRect, false, -1 );
	}

	// [EN] If hover enabled and cursor is inside window, use hover color; otherwise clear hover. / [RU] Если hover включён и курсор внутри окна — цвет hover, иначе сбросить hover.
	if ( hover && !noEvents && Contains(gui->CursorX(), gui->CursorY()) ) {
		color = hoverColor;
	} else {
		hover = false;
	}
	// [EN] If widget has keyboard focus, use hover/highlight color too. / [RU] Если у виджета фокус, также использовать цвет подсветки.
	if ( flags & WIN_FOCUS ) {
		color = hoverColor;
	}

	// [EN] Draw main current-choice text in textRect with chosen color. / [RU] Нарисовать основной текст текущего выбора в textRect выбранным цветом.
	dc->DrawText( choices[currentChoice], textScale, textAlign, color, textRect, false, -1 );
}

	// [EN] Entry: handle activate with base window first. / [RU] Вход: обработка активации с базовым окном.
void idChoiceWindow::Activate( bool activate, idStr &act ) {
	idWindow::Activate( activate, act );
	// [EN] On activation, refresh choice from cvar/gui state. / [RU] При активации обновить выбор из cvar/gui.
	if ( activate ) {
		// sets the gui state based on the current choice the window contains
		UpdateChoice();
	}
}
