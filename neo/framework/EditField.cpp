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

#include "../idlib/precompiled.h"
#pragma hdrstop


/*
===============================================================================

	[EN] File overview: implementation of idEditField (declared in EditField.h), the
	     one-line text input used by the console command line and GUI text fields.
	     It handles character input, cursor movement, clipboard paste, Tab
	     autocompletion of commands/cvars and drawing with a blinking cursor.
	[RU] Обзор файла: реализация idEditField (объявлен в EditField.h) — однострочного
	     поля ввода, используемого командной строкой консоли и текстовыми полями GUI.
	     Обрабатывает ввод символов, движение курсора, вставку из буфера обмена,
	     автодополнение команд/cvar по Tab и отрисовку с мигающим курсором.

	[EN] How autocompletion works: AutoComplete() copies its state into the global
	     variable globalAutoComplete, then asks cmdSystem and cvarSystem to call a
	     callback (FindMatches / FindIndexMatch / PrintMatches) for every registered
	     command and cvar. The callbacks are plain C functions without a context
	     pointer, hence the file-level global. After the enumeration the state is
	     copied back into the field's autoComplete member.
	[RU] Как работает автодополнение: AutoComplete() копирует своё состояние в
	     глобальную переменную globalAutoComplete, затем просит cmdSystem и cvarSystem
	     вызвать callback (FindMatches / FindIndexMatch / PrintMatches) для каждой
	     зарегистрированной команды и каждого cvar. Callback — обычные C-функции без
	     указателя на контекст, поэтому состояние вынесено в глобальную переменную
	     файла. После перебора состояние копируется обратно в член autoComplete поля.

===============================================================================
*/
// [EN] globalAutoComplete: working copy of the completion state shared with the
//      static completion callbacks below (the engine is single-threaded here).
// [RU] globalAutoComplete: рабочая копия состояния автодополнения, разделяемая со
//      статическими callback ниже (движок здесь однопоточный).
static autoComplete_t	globalAutoComplete;

/*
===============
FindMatches
===============
*/
/*
====================
[EN] FindMatches: callback passed to CommandCompletion/ArgCompletion. For every
     candidate s it checks whether s starts with globalAutoComplete.completionString
     (case-insensitive). Matching candidates are counted in matchCount; the first one
     is copied into currentMatch, and every next one shortens currentMatch to the
     longest common prefix (so after the enumeration currentMatch is the common
     prefix of all matches, or the only match).
[RU] FindMatches: callback для CommandCompletion/ArgCompletion. Для каждого варианта s
     проверяет, начинается ли s с globalAutoComplete.completionString (без учёта регистра).
     Подходящие варианты считаются в matchCount; первый копируется в currentMatch, а
     каждый следующий укорачивает currentMatch до общего префикса (после перебора
     currentMatch — общий префикс всех совпадений или единственное совпадение).
@param s [EN] Candidate command or cvar name. [RU] Вариант имени команды или cvar.
====================
*/
static void FindMatches( const char *s ) {
	int		i;

	if ( idStr::Icmpn( s, globalAutoComplete.completionString, strlen( globalAutoComplete.completionString ) ) != 0 ) {
		return;
	}
	globalAutoComplete.matchCount++;
	if ( globalAutoComplete.matchCount == 1 ) {
		idStr::Copynz( globalAutoComplete.currentMatch, s, sizeof( globalAutoComplete.currentMatch ) );
		return;
	}

	// [EN] Keep only the characters that currentMatch and s still share (case-insensitive).
	// [RU] Оставляем только символы, которые ещё совпадают у currentMatch и s (без учёта регистра).
	// cut currentMatch to the amount common with s
	for ( i = 0; s[i]; i++ ) {
		if ( tolower( globalAutoComplete.currentMatch[i] ) != tolower( s[i] ) ) {
			globalAutoComplete.currentMatch[i] = 0;
			break;
		}
	}
	globalAutoComplete.currentMatch[i] = 0;
}

/*
===============
FindIndexMatch
===============
*/
/*
====================
[EN] FindIndexMatch: callback that selects the candidate with the number
     autoComplete.matchIndex. It counts every candidate starting with completionString
     in findMatchIndex; when the counter equals matchIndex, that candidate is copied
     into currentMatch. Used when the user presses Tab repeatedly to cycle matches.
[RU] FindIndexMatch: callback, выбирающий вариант с номером autoComplete.matchIndex.
     Считает каждый вариант, начинающийся с completionString, в findMatchIndex; когда
     счётчик совпал с matchIndex, вариант копируется в currentMatch. Используется при
     повторном нажатии Tab для перебора совпадений.
@param s [EN] Candidate command or cvar name. [RU] Вариант имени команды или cvar.
====================
*/
static void FindIndexMatch( const char *s ) {

	if ( idStr::Icmpn( s, globalAutoComplete.completionString, strlen( globalAutoComplete.completionString ) ) != 0 ) {
		return;
	}

	if( globalAutoComplete.findMatchIndex == globalAutoComplete.matchIndex ) {
		idStr::Copynz( globalAutoComplete.currentMatch, s, sizeof( globalAutoComplete.currentMatch ) );
	}

	globalAutoComplete.findMatchIndex++;
}

/*
===============
PrintMatches
===============
*/
/*
====================
[EN] PrintMatches: callback that prints a candidate if it starts with currentMatch,
     formatted with four leading spaces. So the list shows only the candidates still
     compatible with the chosen prefix.
[RU] PrintMatches: callback, печатающий вариант, если он начинается с currentMatch,
     с четырьмя пробелами в начале. Так в списке остаются только варианты, совместимые
     с выбранным префиксом.
@param s [EN] Candidate string. [RU] Строка-вариант.
====================
*/
static void PrintMatches( const char *s ) {
	if ( idStr::Icmpn( s, globalAutoComplete.currentMatch, strlen( globalAutoComplete.currentMatch ) ) == 0 ) {
		common->Printf( "    %s\n", s );
	}
}

/*
===============
PrintCvarMatches
===============
*/
/*
====================
[EN] PrintCvarMatches: same as PrintMatches but for cvars: it also prints the current
     value as `name = "value"` (the color is reset to white before the equals sign).
[RU] PrintCvarMatches: то же, что PrintMatches, но для cvar: дополнительно печатает
     текущее значение как `имя = "значение"` (цвет сбрасывается в белый перед знаком равенства).
@param s [EN] Cvar name. [RU] Имя cvar.
====================
*/
static void PrintCvarMatches( const char *s ) {
	if ( idStr::Icmpn( s, globalAutoComplete.currentMatch, strlen( globalAutoComplete.currentMatch ) ) == 0 ) {
		common->Printf( "    %s" S_COLOR_WHITE " = \"%s\"\n", s, cvarSystem->GetCVarString( s ) );
	}
}

/*
===============
idEditField::idEditField
===============
*/
/*
====================
[EN] idEditField: constructor. Sets widthInChars = 0 and calls Clear(), so the field
     starts empty with cursor and scroll at zero and no autocomplete state.
[RU] idEditField: конструктор. Ставит widthInChars = 0 и вызывает Clear(), поэтому поле
     начинается пустым, курсор и прокрутка на нуле, состояния автодополнения нет.
====================
*/
idEditField::idEditField() {
	widthInChars = 0;
	Clear();
}

/*
===============
idEditField::~idEditField
===============
*/
/*
====================
[EN] idEditField: destructor. Nothing to free: buffer is a fixed-size array.
[RU] idEditField: деструктор. Освобождать нечего: buffer — массив фиксированного размера.
====================
*/
idEditField::~idEditField() {
}

/*
===============
idEditField::Clear
===============
*/
/*
====================
[EN] idEditField::Clear: empties the text (buffer[0] = 0), resets cursor and scroll
     to 0 and clears the autocomplete state (length = 0, valid = false).
[RU] idEditField::Clear: очищает текст (buffer[0] = 0), сбрасывает курсор и прокрутку
     в 0 и очищает состояние автодополнения (length = 0, valid = false).
====================
*/
void idEditField::Clear( void ) {
	buffer[0] = 0;
	cursor = 0;
	scroll = 0;
	autoComplete.length = 0;
	autoComplete.valid = false;
}

/*
===============
idEditField::SetWidthInChars
===============
*/
/*
====================
[EN] idEditField::SetWidthInChars: sets the visible width of the field in characters.
     The width must not exceed MAX_EDIT_LINE (checked by assert in debug builds).
[RU] idEditField::SetWidthInChars: задаёт видимую ширину поля в символах.
     Ширина не должна превышать MAX_EDIT_LINE (проверяется assert в отладочной сборке).
@param w [EN] Visible width in characters. [RU] Видимая ширина в символах.
====================
*/
void idEditField::SetWidthInChars( int w ) {
	assert( w <= MAX_EDIT_LINE );
	widthInChars = w;
}

/*
===============
idEditField::SetCursor
===============
*/
/*
====================
[EN] idEditField::SetCursor: places the text cursor at character index c.
     The value must not exceed MAX_EDIT_LINE (assert in debug builds).
[RU] idEditField::SetCursor: ставит текстовый курсор на индекс символа c.
     Значение не должно превышать MAX_EDIT_LINE (assert в отладочной сборке).
@param c [EN] New cursor index (0 = before the first character). [RU] Новый индекс курсора (0 — перед первым символом).
====================
*/
void idEditField::SetCursor( int c ) {
	assert( c <= MAX_EDIT_LINE );
	cursor = c;
}

/*
===============
idEditField::GetCursor
===============
*/
/*
====================
[EN] idEditField::GetCursor: returns the current cursor index.
[RU] idEditField::GetCursor: возвращает текущий индекс курсора.
@return [EN] Cursor position in characters. [RU] Позиция курсора в символах.
====================
*/
int idEditField::GetCursor( void ) const {
	return cursor;
}

/*
===============
idEditField::ClearAutoComplete
===============
*/
/*
====================
[EN] idEditField::ClearAutoComplete: removes the text that was appended by Tab.
     If autoComplete.length > 0 and not beyond the buffer length, the string is cut at
     that position (buffer[length] = 0) and the cursor is moved back if it was inside
     the completed tail. Then the autocomplete state is reset, so the next Tab starts
     a fresh completion.
[RU] idEditField::ClearAutoComplete: убирает текст, дописанный по Tab.
     Если autoComplete.length > 0 и не выходит за длину буфера, строка обрезается в этой
     позиции (buffer[length] = 0), а курсор сдвигается назад, если стоял в дописанном
     хвосте. Затем состояние автодополнения сбрасывается, и следующий Tab начинает
     дополнение заново.
====================
*/
void idEditField::ClearAutoComplete( void ) {
	if ( autoComplete.length > 0 && autoComplete.length <= (int) strlen( buffer ) ) {
		buffer[autoComplete.length] = '\0';
		if ( cursor > autoComplete.length ) {
			cursor = autoComplete.length;
		}
	}
	autoComplete.length = 0;
	autoComplete.valid = false;
}

/*
===============
idEditField::GetAutoCompleteLength
===============
*/
/*
====================
[EN] idEditField::GetAutoCompleteLength: returns autoComplete.length - the number of
     characters that were typed by the user (the typed prefix). DrawInput() uses it to
     highlight the auto-completed tail: strlen(buffer) - length characters.
[RU] idEditField::GetAutoCompleteLength: возвращает autoComplete.length — число
     символов, набранных пользователем (набранный префикс). DrawInput() использует это,
     чтобы подсветить дописанный по Tab хвост: strlen(buffer) - length символов.
@return [EN] Length of the typed prefix. [RU] Длина набранного префикса.
====================
*/
int idEditField::GetAutoCompleteLength( void ) const {
	return autoComplete.length;
}

/*
===============
idEditField::AutoComplete
===============
*/
/*
====================
[EN] idEditField::AutoComplete: handles the Tab key.
     First press (autoComplete.valid == false):
       1. The buffer is tokenized: args[0] becomes completionString (the command name
          to complete) and the remaining arguments become completionArgString.
       2. cmdSystem->CommandCompletion and cvarSystem->CommandCompletion enumerate all
          commands and cvars; FindMatches counts matches and builds the common prefix
          in currentMatch.
       3. If there is no match, nothing changes. If there is exactly one command match,
          or the user is already typing an argument, the function appends " " plus the
          arguments to completionString and runs ArgCompletion callbacks, so argument
          completion also works (for example "map <Tab>"). In that case the buffer
          becomes the completed argument text; if no argument matched, the buffer keeps
          "<command> <typed args>".
       4. With several command matches and no arguments, the buffer is set to the
          shortest common prefix. completionString is re-tokenized right before the
          argument attempt, so it holds the command plus the typed arguments.
     After a match was applied: autoComplete.length = strlen(buffer), autoComplete.valid
     is set to (matchCount != 1) - a unique match needs no cycling; the cursor moves to
     the end, the resulting line is printed as "]...", and all candidates compatible with
     currentMatch are printed (PrintMatches / PrintCvarMatches).
     Repeated Tab (valid == true and several matches): matchIndex advances (wrapping to
     0), FindIndexMatch selects that candidate, and the buffer shows it; the typed prefix
     length is clamped to the new buffer length.
     Original quirk: snPrintf(buffer, sizeof(buffer), autoComplete.currentMatch) passes
     currentMatch as the printf format string (a candidate containing '%' could be
     misread); kept as in the original source.
[RU] idEditField::AutoComplete: обработка клавиши Tab.
     Первое нажатие (autoComplete.valid == false):
       1. Буфер разбирается на токены: args[0] становится completionString (имя команды
          для дополнения), остальные аргументы — completionArgString.
       2. cmdSystem->CommandCompletion и cvarSystem->CommandCompletion перечисляют все
          команды и cvar; FindMatches считает совпадения и строит общий префикс в currentMatch.
       3. Если совпадений нет — ничего не меняется. Если совпала ровно одна команда или
          пользователь уже набирает аргумент, к completionString дописывается " " и
          аргументы, после чего вызываются ArgCompletion — так работает и дополнение
          аргументов (например, "map <Tab>"). Тогда buffer становится дополненным
          текстом аргумента; если ни один аргумент не совпал, buffer сохраняет
          "<команда> <набранные аргументы>".
       4. При нескольких совпадениях команд без аргументов buffer получает самый короткий
          общий префикс. Перед попыткой дополнения аргументов completionString заново
          разбирается, поэтому содержит команду и набранные аргументы.
     После применения совпадения: autoComplete.length = strlen(buffer), autoComplete.valid
     = (matchCount != 1) — единственное совпадение не нужно перебирать; курсор встаёт в
     конец, получившаяся строка печатается как "]...", а все варианты, совместимые с
     currentMatch, выводятся (PrintMatches / PrintCvarMatches).
     Повторный Tab (valid == true и совпадений несколько): matchIndex увеличивается (с
     переходом к 0), FindIndexMatch выбирает этот вариант, buffer показывает его; длина
     набранного префикса ограничивается новой длиной буфера.
     Особенность оригинала: snPrintf(buffer, sizeof(buffer), autoComplete.currentMatch)
     передаёт currentMatch как строку формата printf (вариант с '%' может быть прочитан
     неверно); оставлено как в оригинальном исходнике.
====================
*/
void idEditField::AutoComplete( void ) {
	char completionArgString[MAX_EDIT_LINE];
	idCmdArgs args;

			// [EN] First Tab on this text: args[0]=command name, rest of the line=arguments so far.
		// [RU] Первый Tab для этого текста: args[0]=имя команды, остаток строки=уже набранные аргументы.
	if ( !autoComplete.valid ) {
		args.TokenizeString( buffer, false );
		idStr::Copynz( autoComplete.completionString, args.Argv( 0 ), sizeof( autoComplete.completionString ) );
		idStr::Copynz( completionArgString, args.Args(), sizeof( completionArgString ) );
		autoComplete.matchCount = 0;
		autoComplete.matchIndex = 0;
		autoComplete.currentMatch[0] = 0;

		if ( strlen( autoComplete.completionString ) == 0 ) {
			return;
		}

		globalAutoComplete = autoComplete;

		cmdSystem->CommandCompletion( FindMatches );
		cvarSystem->CommandCompletion( FindMatches );

		autoComplete = globalAutoComplete;

		if ( autoComplete.matchCount == 0 ) {
			return;	// no matches
		}

		// [EN] Either a unique command or the user is typing arguments: try completing the argument part.
		// [RU] Либо команда единственная, либо пользователь набирает аргументы: пробуем дополнить аргументы.
		// when there's only one match or there's an argument
		if ( autoComplete.matchCount == 1 || completionArgString[0] != '\0' ) {

			/// try completing arguments
			idStr::Append( autoComplete.completionString, sizeof( autoComplete.completionString ), " " );
			idStr::Append( autoComplete.completionString, sizeof( autoComplete.completionString ), completionArgString );
			autoComplete.matchCount = 0;

			globalAutoComplete = autoComplete;

			cmdSystem->ArgCompletion( autoComplete.completionString, FindMatches );
			cvarSystem->ArgCompletion( autoComplete.completionString, FindMatches );

			autoComplete = globalAutoComplete;

			idStr::snPrintf( buffer, sizeof( buffer ), "%s", autoComplete.currentMatch );
		// [EN] No argument completion found: keep the command and the arguments the user typed.
		// [RU] Дополнений аргумента нет: оставляем команду и набранные пользователем аргументы.
			if ( autoComplete.matchCount == 0 ) {
			// no argument matches
				idStr::Append( buffer, sizeof( buffer ), " " );
				idStr::Append( buffer, sizeof( buffer ), completionArgString );
				SetCursor( strlen( buffer ) );
				return;
			}
		// [EN] Several commands match: buffer gets the common prefix (shortest unambiguous text).
		// [RU] Совпало несколько команд: buffer получает общий префикс (самый короткий однозначный текст).
		} else {

			// multiple matches, complete to shortest
			idStr::snPrintf( buffer, sizeof( buffer ), "%s", autoComplete.currentMatch );
			if ( strlen( completionArgString ) ) {
				idStr::Append( buffer, sizeof( buffer ), " " );
				idStr::Append( buffer, sizeof( buffer ), completionArgString );
			}
		}

		autoComplete.length = strlen( buffer );
		autoComplete.valid = ( autoComplete.matchCount != 1 );
		SetCursor( autoComplete.length );

		common->Printf( "]%s\n", buffer );
	// [EN] Enumerate candidates again, this time printing them (commands and cvars separately).
	// [RU] Перечисляем варианты ещё раз, теперь с печатью (команды и cvar отдельно).
	// run through again, printing matches
		globalAutoComplete = autoComplete;

		cmdSystem->CommandCompletion( PrintMatches );
		cmdSystem->ArgCompletion( autoComplete.completionString, PrintMatches );
		cvarSystem->CommandCompletion( PrintCvarMatches );
		cvarSystem->ArgCompletion( autoComplete.completionString, PrintMatches );

	// [EN] Completion is already active and there are several candidates: Tab cycles to the next one.
	// [RU] Дополнение уже активно и вариантов несколько: Tab переключает на следующий.
	} else if ( autoComplete.matchCount != 1 ) {

		// get the next match and show instead
		autoComplete.matchIndex++;
		if ( autoComplete.matchIndex == autoComplete.matchCount ) {
			autoComplete.matchIndex = 0;
		}
		autoComplete.findMatchIndex = 0;

		globalAutoComplete = autoComplete;

		cmdSystem->CommandCompletion( FindIndexMatch );
		cmdSystem->ArgCompletion( autoComplete.completionString, FindIndexMatch );
		cvarSystem->CommandCompletion( FindIndexMatch );
		cvarSystem->ArgCompletion( autoComplete.completionString, FindIndexMatch );

		autoComplete = globalAutoComplete;

		// and print it
		idStr::snPrintf( buffer, sizeof( buffer ), autoComplete.currentMatch );
		if ( autoComplete.length > (int)strlen( buffer ) ) {
			autoComplete.length = strlen( buffer );
		}
		SetCursor( autoComplete.length );
	}
}

/*
===============
idEditField::CharEvent
===============
*/
/*
====================
[EN] idEditField::CharEvent: processes one typed character code.
       Ctrl+V (1..26 code 'v'-'a'+1) - paste from clipboard;
       Ctrl+C                         - clear the field;
       Ctrl+H / Backspace             - delete the character before the cursor;
       Ctrl+A                         - move cursor to the start;
       Ctrl+E                         - move cursor to the end;
       ch < 32                        - any other control character is ignored;
       printable character            - in overstrike mode writes over buffer[cursor] and
                                        advances; in insert mode shifts the tail right
                                        with memmove and inserts the character.
     The buffer is limited to MAX_EDIT_LINE-1 characters. If the cursor reaches the
     visible width, scroll is advanced. When the cursor is just past the old end, the
     NUL terminator is written again so the string stays terminated.
[RU] idEditField::CharEvent: обрабатывает один код набранного символа.
       Ctrl+V ('v'-'a'+1) — вставить из буфера обмена;
       Ctrl+C             — очистить поле;
       Ctrl+H / Backspace — удалить символ перед курсором;
       Ctrl+A             — курсор в начало;
       Ctrl+E             — курсор в конец;
       ch < 32            — любой другой управляющий символ игнорируется;
       печатный символ    — в режиме замены пишется поверх buffer[cursor] со сдвигом
                            курсора; в режиме вставки хвост сдвигается вправо через
                            memmove и символ вставляется.
     Буфер ограничен MAX_EDIT_LINE-1 символами. Если курсор дошёл до видимой ширины,
     прокрутка увеличивается. Когда курсор оказывается сразу за старым концом, снова
     записывается завершающий NUL, чтобы строка осталась завершённой.
@param ch [EN] Character code (ASCII; control characters 1..26 are handled). [RU] Код символа (ASCII; управляющие 1..26 обрабатываются).
====================
*/
void idEditField::CharEvent( int ch ) {
	int		len;

	if ( ch == 'v' - 'a' + 1 ) {	// ctrl-v is paste
		Paste();
		return;
	}

	if ( ch == 'c' - 'a' + 1 ) {	// ctrl-c clears the field
		Clear();
		return;
	}

	len = strlen( buffer );

	if ( ch == 'h' - 'a' + 1 || ch == K_BACKSPACE ) {	// ctrl-h is backspace
		if ( cursor > 0 ) {
			memmove( buffer + cursor - 1, buffer + cursor, len + 1 - cursor );
			cursor--;
			if ( cursor < scroll ) {
				scroll--;
			}
		}
		return;
	}

	if ( ch == 'a' - 'a' + 1 ) {	// ctrl-a is home
		cursor = 0;
		scroll = 0;
		return;
	}

	if ( ch == 'e' - 'a' + 1 ) {	// ctrl-e is end
		cursor = len;
		scroll = cursor - widthInChars;
		return;
	}

	//
	// ignore any other non printable chars
	//
	if ( ch < 32 ) {
		return;
	}

	// [EN] Overstrike mode: replace the character under the cursor (if the cursor is at the end, the NUL is replaced).
	// [RU] Режим замены: заменяем символ под курсором (если курсор в конце, заменяется NUL).
	if ( idKeyInput::GetOverstrikeMode() ) {	
		if ( cursor == MAX_EDIT_LINE - 1 ) {
			return;
		}
		buffer[cursor] = ch;
		cursor++;
	// [EN] Insert mode: shift the tail (including the terminating NUL) one byte to the right, then insert.
	// [RU] Режим вставки: сдвигаем хвост (включая завершающий NUL) на байт вправо, затем вставляем.
	} else {	// insert mode
		if ( len == MAX_EDIT_LINE - 1 ) {
			return; // all full
		}
		memmove( buffer + cursor + 1, buffer + cursor, len + 1 - cursor );
		buffer[cursor] = ch;
		cursor++;
	}


	if ( cursor >= widthInChars ) {
		scroll++;
	}

	if ( cursor == len + 1 ) {
		buffer[cursor] = 0;
	}
}

/*
===============
idEditField::KeyDownEvent
===============
*/
/*
====================
[EN] idEditField::KeyDownEvent: handles non-character keys.
       Shift+Insert (K_INS / K_KP_INS) - paste from clipboard (clears autocomplete first);
       K_DEL        - if an autocompletion is active, cancel it; otherwise delete the
                      character under the cursor (memmove includes the NUL terminator);
       K_RIGHTARROW - move right one character, or with Ctrl skip to the next word
                      (skip non-spaces, then skip spaces); scroll follows the cursor;
                      an active autocomplete prefix length is set to the new cursor;
       K_LEFTARROW  - mirror of Right: one character or, with Ctrl, to the previous word;
       K_HOME / Ctrl+A - cursor and scroll to 0; an active autocomplete is cancelled;
       K_END / Ctrl+E  - cursor to the end, scroll adjusted; autocomplete cancelled;
       K_INS        - toggles the global overstrike mode (Insert key);
       any other key except CapsLock/Alt/Ctrl/Shift - cancels an active autocompletion
                      (so typing or pressing an unmatched key removes the Tab ghost text).
[RU] idEditField::KeyDownEvent: обрабатывает клавиши, не являющиеся символами.
       Shift+Insert (K_INS / K_KP_INS) — вставка из буфера обмена (сначала сброс автодополнения);
       K_DEL        — если автодополнение активно, отменяет его; иначе удаляет символ под
                      курсором (memmove захватывает и завершающий NUL);
       K_RIGHTARROW — вправо на символ или с Ctrl к следующему слову (пропуск не-пробелов,
                      затем пробелов); прокрутка следует за курсором; длина активного
                      автодополнения становится равной новому курсору;
       K_LEFTARROW  — зеркально Right: на символ или с Ctrl к предыдущему слову;
       K_HOME / Ctrl+A — курсор и прокрутка в 0; активное автодополнение отменяется;
       K_END / Ctrl+E  — курсор в конец, прокрутка корректируется; автодополнение отменяется;
       K_INS        — переключает глобальный режим замены (клавиша Insert);
       любая другая клавиша кроме CapsLock/Alt/Ctrl/Shift — отменяет активное
                      автодополнение (набор или несовпавшая клавиша убирает «призрак» Tab).
@param key [EN] Key code (K_* constant or character). [RU] Код клавиши (константа K_* или символ).
====================
*/
void idEditField::KeyDownEvent( int key ) {
	int		len;

	// shift-insert is paste
	if ( ( ( key == K_INS ) || ( key == K_KP_INS ) ) && idKeyInput::IsDown( K_SHIFT ) ) {
		ClearAutoComplete();
		Paste();
		return;
	}

	len = strlen( buffer );

	if ( key == K_DEL ) {
		if ( autoComplete.length ) {
			ClearAutoComplete();
		} else if ( cursor < len ) {
			memmove( buffer + cursor, buffer + cursor + 1, len - cursor );
		}
		return;
	}

	// [EN] Ctrl+Right: first skip the rest of the current word, then the spaces up to the next word.
	// [RU] Ctrl+Right: сначала пропускаем остаток текущего слова, затем пробелы до следующего слова.
	if ( key == K_RIGHTARROW ) {
		if ( idKeyInput::IsDown( K_CTRL ) ) {
			// skip to next word
			while( ( cursor < len ) && ( buffer[ cursor ] != ' ' ) ) {
				cursor++;
			}

			while( ( cursor < len ) && ( buffer[ cursor ] == ' ' ) ) {
				cursor++;
			}
		} else {
			cursor++;
		}

		if ( cursor > len ) {
			cursor = len;
		}

		if ( cursor >= scroll + widthInChars ) {
			scroll = cursor - widthInChars + 1;
		}

		if ( autoComplete.length > 0 ) {
			autoComplete.length = cursor;
		}
		return;
	}

	// [EN] Ctrl+Left: first skip spaces backwards, then the word before them.
	// [RU] Ctrl+Left: сначала пропускаем пробелы назад, затем слово перед ними.
	if ( key == K_LEFTARROW ) {
		if ( idKeyInput::IsDown( K_CTRL ) ) {
			// skip to previous word
			while( ( cursor > 0 ) && ( buffer[ cursor - 1 ] == ' ' ) ) {
				cursor--;
			}

			while( ( cursor > 0 ) && ( buffer[ cursor - 1 ] != ' ' ) ) {
				cursor--;
			}
		} else {
			cursor--;
		}

		if ( cursor < 0 ) {
			cursor = 0;
		}
		if ( cursor < scroll ) {
			scroll = cursor;
		}

		if ( autoComplete.length ) {
			autoComplete.length = cursor;
		}
		return;
	}

	if ( key == K_HOME || ( tolower( key ) == 'a' && idKeyInput::IsDown( K_CTRL ) ) ) {
		cursor = 0;
		scroll = 0;
		if ( autoComplete.length ) {
			autoComplete.length = cursor;
			autoComplete.valid = false;
		}
		return;
	}

	if ( key == K_END || ( tolower( key ) == 'e' && idKeyInput::IsDown( K_CTRL ) ) ) {
		cursor = len;
		if ( cursor >= scroll + widthInChars ) {
			scroll = cursor - widthInChars + 1;
		}
		if ( autoComplete.length ) {
			autoComplete.length = cursor;
			autoComplete.valid = false;
		}
		return;
	}

	if ( key == K_INS ) {
		idKeyInput::SetOverstrikeMode( !idKeyInput::GetOverstrikeMode() );
		return;
	}

	// [EN] Modifier keys alone must not destroy an active Tab completion; any other key does.
	// [RU] Одни модификаторы не должны сбрасывать активное дополнение по Tab; любая другая клавиша сбрасывает.
	// clear autocompletion buffer on normal key input
	if ( key != K_CAPSLOCK && key != K_ALT && key != K_CTRL && key != K_SHIFT ) {
		ClearAutoComplete();
	}
}

/*
===============
idEditField::Paste
===============
*/
/*
====================
[EN] idEditField::Paste: reads the OS clipboard as text, then sends every character
     through CharEvent(), so the text is inserted (or overwritten in overstrike mode)
     with the usual cursor, scroll and maximum-length logic. The clipboard buffer
     returned by Sys_GetClipboardData() is freed with Mem_Free().
[RU] idEditField::Paste: читает текстовый буфер обмена ОС и передаёт каждый символ через
     CharEvent(), поэтому текст вставляется (или заменяется в режиме overstrike) с обычной
     логикой курсора, прокрутки и максимальной длины. Буфер, возвращённый
     Sys_GetClipboardData(), освобождается через Mem_Free().
====================
*/
void idEditField::Paste( void ) {
	char	*cbd;
	int		pasteLen, i;

	cbd = Sys_GetClipboardData();

	if ( !cbd ) {
		return;
	}

	// send as if typed, so insert / overstrike works properly
	pasteLen = strlen( cbd );
	for ( i = 0; i < pasteLen; i++ ) {
		CharEvent( cbd[i] );
	}

	Mem_Free( cbd );
}

/*
===============
idEditField::GetBuffer
===============
*/
/*
====================
[EN] idEditField::GetBuffer: returns the internal NUL-terminated character buffer so
     callers (the console) can read the typed command or modify the text directly.
[RU] idEditField::GetBuffer: возвращает внутренний буфер символов, завершённый NUL, чтобы
     вызывающие (консоль) могли прочитать набранную команду или изменить текст напрямую.
@return [EN] Pointer to buffer. [RU] Указатель на buffer.
====================
*/
char *idEditField::GetBuffer( void ) {
	return buffer;
}

/*
===============
idEditField::SetBuffer
===============
*/
/*
====================
[EN] idEditField::SetBuffer: replaces the field contents with the given string.
     Clear() resets all state first, idStr::Copynz() copies safely (truncating to the
     buffer size) and SetCursor(strlen(buffer)) puts the cursor at the end.
[RU] idEditField::SetBuffer: заменяет содержимое поля заданной строкой.
     Clear() сначала сбрасывает всё состояние, idStr::Copynz() копирует безопасно
     (с обрезкой по размеру буфера), а SetCursor(strlen(buffer)) ставит курсор в конец.
@param buf [EN] New text (NUL-terminated). [RU] Новый текст (завершённый NUL).
====================
*/
void idEditField::SetBuffer( const char *buf ) {
	Clear();
	idStr::Copynz( buffer, buf, sizeof( buffer ) );
	SetCursor( strlen( buffer ) );
}

/*
===============
idEditField::Draw
===============
*/
/*
====================
[EN] idEditField::Draw: draws the visible part of the edited line and the blinking cursor.
     Geometry: len = strlen(buffer) + 1 (the +1 lets the cursor be drawn after the last
     character). drawLen starts as widthInChars (visible characters). If len fits,
     prestep = 0; otherwise, if scroll + drawLen is past the end, scroll is pulled back
     to len - drawLen and prestep = scroll. When the view starts inside a color code
     ("^1" etc.), prestep is moved so the two code characters are not split across the
     left edge. drawLen is clamped to the remaining text, the visible slice is copied to
     str, terminated and drawn with renderSystem->DrawSmallStringExt() in white.
     Cursor: skipped when showCursor is false. It blinks using bit 4 of com_ticNumber
     ((com_ticNumber >> 4) & 1 - "off" phase returns early). The cursor glyph is
     character 11 in overstrike mode and 10 in insert mode. Color codes among the first
     `cursor` visible characters do not occupy screen columns, so prestep is increased by
     2 for each of them; then the cursor glyph is drawn at x + (cursor - prestep) * size.
     `width` is not used in the implementation (the visible width is widthInChars).
[RU] idEditField::Draw: рисует видимую часть редактируемой строки и мигающий курсор.
     Геометрия: len = strlen(buffer) + 1 (+1 нужен, чтобы курсор можно было нарисовать
     после последнего символа). drawLen изначально равен widthInChars (видимых символов).
     Если len помещается, prestep = 0; иначе, если scroll + drawLen выходит за конец,
     scroll подтягивается к len - drawLen, а prestep = scroll. Если вид начинается внутри
     цветового кода ("^1" и т. п.), prestep сдвигается, чтобы два символа кода не
     разрывались на левом краю. drawLen ограничивается остатком текста, видимый кусок
     копируется в str, завершается нулём и рисуется через renderSystem->DrawSmallStringExt()
     белым цветом.
     Курсор: не рисуется при showCursor == false. Мигает по биту 4 com_ticNumber
     ((com_ticNumber >> 4) & 1 — «выключенная» фаза выходит сразу). Глиф курсора —
     символ 11 в режиме замены и 10 в режиме вставки. Цветовые коды среди первых
     `cursor` видимых символов не занимают экранных колонок, поэтому prestep
     увеличивается на 2 для каждого из них; затем глиф курсора рисуется в
     x + (cursor - prestep) * size.
     `width` в реализации не используется (видимая ширина — widthInChars).
@param x [EN] Left pixel position of the field. [RU] Левая позиция поля в пикселях.
@param y [EN] Top pixel position of the field. [RU] Верхняя позиция поля в пикселях.
@param width [EN] Unused (kept for interface compatibility). [RU] Не используется (оставлен для совместимости интерфейса).
@param showCursor [EN] True to draw the blinking cursor. [RU] true — рисовать мигающий курсор.
@param shader [EN] Font material used for characters and cursor. [RU] Материал шрифта для символов и курсора.
====================
*/
void idEditField::Draw( int x, int y, int width, bool showCursor, const idMaterial *shader ) {
	int		len;
	int		drawLen;
	int		prestep;
	int		cursorChar;
	char	str[MAX_EDIT_LINE];
	int		size;

	size = SMALLCHAR_WIDTH;

	drawLen = widthInChars;
	len = strlen( buffer ) + 1;

	// [EN] prestep: index of the first visible character; drawLen: how many characters are visible.
	// [RU] prestep: индекс первого видимого символа; drawLen: сколько символов видно.
	// guarantee that cursor will be visible
	if ( len <= drawLen ) {
		prestep = 0;
	} else {
		if ( scroll + drawLen > len ) {
			scroll = len - drawLen;
			if ( scroll < 0 ) {
				scroll = 0;
			}
		}
		prestep = scroll;

		// [EN] Do not start the visible slice in the middle of a two-character color code ("^1"):
		//      skip the whole code at the start or advance past a code ending at the boundary.
		// [RU] Не начинаем видимый кусок с середины двухсимвольного цветового кода ("^1"):
		//      пропускаем код в начале или выходим за код, попавший на границу.
		// Skip color code
		if ( idStr::IsColor( buffer + prestep ) ) { 
			prestep += 2;
		}
		if ( prestep > 0 && idStr::IsColor( buffer + prestep - 1 ) ) {
			prestep++;
		}
	}

	if ( prestep + drawLen > len ) {
		drawLen = len - prestep;
	}

	// extract <drawLen> characters from the field at <prestep>
	if ( drawLen >= MAX_EDIT_LINE ) {
		common->Error( "drawLen >= MAX_EDIT_LINE" );
	}

	memcpy( str, buffer + prestep, drawLen );
	str[ drawLen ] = 0;

	// draw it
	renderSystem->DrawSmallStringExt( x, y, str, colorWhite, false, shader );

	// draw the cursor
	if ( !showCursor ) {
		return;
	}

	// [EN] Blink phase: bit 4 of the tic counter toggles every 16 tics (about 4 times per second).
	// [RU] Фаза мигания: бит 4 счётчика тиков переключается каждые 16 тиков (около 4 раз в секунду).
	if ( (int)( com_ticNumber >> 4 ) & 1 ) {
		return;		// off blink
	}

	// [EN] The character sheet has two cursor glyphs: 10 = insert cursor, 11 = overstrike (block) cursor.
	// [RU] В таблице символов два глифа курсора: 10 — курсор вставки, 11 — курсор замены (блок).
	if ( idKeyInput::GetOverstrikeMode() ) {
		cursorChar = 11;
	} else {
		cursorChar = 10;
	}

	// [EN] Color codes occupy two chars in the string but zero screen columns, so skip them when computing the cursor x.
	// [RU] Цветовые коды занимают два символа в строке, но ноль экранных колонок — пропускаем их при расчёте x курсора.
	// Move the cursor back to account for color codes
	for ( int i = 0; i<cursor; i++ ) {
		if ( idStr::IsColor( &str[i] ) ) {
			i++;
			prestep += 2;
		}
	}

	renderSystem->DrawSmallChar( x + ( cursor - prestep ) * size, y, cursorChar, shader );
}
