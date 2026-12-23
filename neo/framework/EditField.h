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

#ifndef __EDITFIELD_H__
#define __EDITFIELD_H__

/*
===============================================================================

	[EN] File overview: idEditField is the reusable one-line text input widget.
	     It stores the typed text in a fixed char buffer, keeps cursor and scroll
	     (horizontal view offset) and an autocomplete state. The console uses it
	     for the command line and for the history, and GUI text fields can use
	     the same class. The implementation is in EditField.cpp.
	[RU] Обзор файла: idEditField — переиспользуемый виджет ввода одной строки.
	     Хранит набранный текст в фиксированном буфере символов, курсор, прокрутку
	     (горизонтальное смещение видимой части) и состояние автодополнения. Консоль
	     использует его для командной строки и истории, а текстовые поля GUI могут
	     использовать тот же класс. Реализация — в EditField.cpp.

	[EN] Terms:
	       buffer   - the whole edited line, NUL-terminated, max MAX_EDIT_LINE-1 chars;
	       cursor   - index inside buffer where the next character is inserted (0..len);
	       scroll   - index of the first visible character when the line is wider
	                  than the field (widthInChars);
	       overstrike - global mode from idKeyInput: false = insert characters,
	                  true = overwrite the character under the cursor (Insert key toggles).
	[RU] Термины:
	       buffer   - вся редактируемая строка, завершённая NUL, максимум MAX_EDIT_LINE-1 символов;
	       cursor   - индекс в buffer, куда вставляется следующий символ (0..len);
	       scroll   - индекс первого видимого символа, когда строка шире поля (widthInChars);
	       overstrike - глобальный режим из idKeyInput: false — вставка символов,
                  true — замена символа под курсором (переключается клавишей Insert).

===============================================================================
*/

/*
===============================================================================

	Edit field

===============================================================================
*/

// [EN] MAX_EDIT_LINE: size of the edit buffer in bytes, including the terminating NUL
//      (so at most 255 characters can be typed).
// [RU] MAX_EDIT_LINE: размер буфера редактирования в байтах вместе с завершающим NUL
//      (то есть максимум 255 символов).
const int MAX_EDIT_LINE = 256;

/*
====================
[EN] autoComplete_t: saved state of Tab completion for an edit field.
[RU] autoComplete_t: сохранённое состояние автодополнения по Tab для поля ввода.
====================
*/
typedef struct autoComplete_s {
	// [EN] valid: true when completion has already been run and Tab cycles through candidates.
	// [RU] valid: true, когда дополнение уже выполнялось и Tab перебирает варианты.
	bool			valid;
	// [EN] length: number of characters of buffer that remain the user's typed prefix; the rest was added by Tab.
	// [RU] length: число символов buffer, оставшихся набранным пользователем префиксом; остальное дописано по Tab.
	int				length;
	// [EN] completionString: the command/argument string being completed (also used as the prefix filter).
	// [RU] completionString: дополняемая строка команды/аргумента (одновременно фильтр по префиксу).
	char			completionString[MAX_EDIT_LINE];
	// [EN] currentMatch: current best candidate (longest common prefix of matches, or one selected candidate).
	// [RU] currentMatch: текущий лучший кандидат (общий префикс совпадений или выбранный вариант).
	char			currentMatch[MAX_EDIT_LINE];
	// [EN] matchCount: how many candidates matched the completionString prefix.
	// [RU] matchCount: сколько вариантов совпало с префиксом completionString.
	int				matchCount;
	// [EN] matchIndex: index of the candidate currently shown while cycling with repeated Tab (0..matchCount-1).
	// [RU] matchIndex: индекс показываемого варианта при переборе повторным Tab (0..matchCount-1).
	int				matchIndex;
	// [EN] findMatchIndex: running counter used by FindIndexMatch() to pick the matchIndex-th candidate.
	// [RU] findMatchIndex: счётчик в FindIndexMatch() для выбора кандидата с номером matchIndex.
	int				findMatchIndex;
} autoComplete_t;

/*
====================
[EN] idEditField: one-line editable text field with cursor movement, clipboard
     paste, command/cvar autocompletion and drawing. All editing works in-place on
     the fixed buffer, so the class does not allocate memory.
[RU] idEditField: однострочное редактируемое поле с перемещением курсора, вставкой
     из буфера обмена, автодополнением команд/cvar и отрисовкой. Редактирование идёт
     прямо в фиксированном буфере, поэтому класс не выделяет память.
====================
*/
class idEditField {
public:
/*
====================
[EN] idEditField: constructor. Sets the field width to 0 and clears the text, cursor, scroll and autocomplete state.
[RU] idEditField: конструктор. Ставит ширину поля 0 и очищает текст, курсор, прокрутку и состояние автодополнения.
====================
*/
					idEditField();
/*
====================
[EN] ~idEditField: destructor (nothing to free: the buffer is a fixed array).
[RU] ~idEditField: деструктор (освобождать нечего: буфер — фиксированный массив).
====================
*/
					~idEditField();

/*
====================
[EN] Clear: empties the buffer, resets cursor and scroll to 0 and forgets autocompletion.
[RU] Clear: очищает буфер, сбрасывает курсор и прокрутку в 0 и забывает автодополнение.
====================
*/
	void			Clear( void );
/*
====================
[EN] SetWidthInChars: sets how many characters fit into the visible field (used for scrolling and drawing).
[RU] SetWidthInChars: задаёт, сколько символов помещается в видимую часть поля (для прокрутки и отрисовки).
@param w [EN] Visible width in characters (asserts w <= MAX_EDIT_LINE). [RU] Видимая ширина в символах (проверяет w <= MAX_EDIT_LINE).
====================
*/
	void			SetWidthInChars( int w );
/*
====================
[EN] SetCursor: moves the text cursor to character index c (asserts c <= MAX_EDIT_LINE).
[RU] SetCursor: переносит курсор на индекс символа c (проверяет c <= MAX_EDIT_LINE).
@param c [EN] New cursor position (0 = before the first character). [RU] Новая позиция курсора (0 — перед первым символом).
====================
*/
	void			SetCursor( int c );
/*
====================
[EN] GetCursor: returns the current cursor position in characters.
[RU] GetCursor: возвращает текущую позицию курсора в символах.
@return [EN] Cursor index. [RU] Индекс курсора.
====================
*/
	int				GetCursor( void ) const;
/*
====================
[EN] ClearAutoComplete: cancels autocompletion. If Tab had appended text (length > 0), the buffer is cut back to that length and the cursor is clamped, so pressing any normal key removes the ghost completion.
[RU] ClearAutoComplete: отменяет автодополнение. Если Tab дописал текст (length > 0), буфер обрезается до этой длины, а курсор ограничивается — так нажатие обычной клавиши убирает «призрачное» дополнение.
====================
*/
	void			ClearAutoComplete( void );
/*
====================
[EN] GetAutoCompleteLength: returns how many leading characters of buffer are the user's typed prefix (the rest was filled by Tab; DrawInput highlights that tail).
[RU] GetAutoCompleteLength: возвращает, сколько начальных символов buffer — набранный пользователем префикс (остальное дописано по Tab; DrawInput подсвечивает этот хвост).
@return [EN] autoComplete.length in characters. [RU] autoComplete.length в символах.
====================
*/
	int				GetAutoCompleteLength( void ) const;
/*
====================
[EN] AutoComplete: implements the Tab key. First Tab tokenizes the buffer, asks cmdSystem and cvarSystem for commands/cvars matching the prefix, fills buffer with the common prefix (or completes arguments for a single command) and prints all candidates. When completion is already active and there are several candidates, further Tabs cycle through them one by one.
[RU] AutoComplete: реализует клавишу Tab. Первый Tab разбирает буфер, спрашивает cmdSystem и cvarSystem о командах/cvar с подходящим префиксом, записывает в buffer общий префикс (или дополняет аргументы единственной команды) и печатает все варианты. Когда дополнение уже активно и вариантов несколько, следующие Tab перебирают их по кругу.
====================
*/
	void			AutoComplete( void );
/*
====================
[EN] CharEvent: processes one typed character: Ctrl+V pastes, Ctrl+C clears, Ctrl+H/Backspace deletes left, Ctrl+A/Ctrl+E move to start/end, characters below 32 are ignored; a printable character is inserted (or overwrites in overstrike mode) at the cursor and scroll is adjusted.
[RU] CharEvent: обрабатывает один набранный символ: Ctrl+V вставляет, Ctrl+C очищает, Ctrl+H/Backspace удаляет слева, Ctrl+A/Ctrl+E переводят в начало/конец, символы ниже 32 игнорируются; печатный символ вставляется (или заменяет при overstrike) в позиции курсора, прокрутка корректируется.
@param c [EN] Character code (ASCII, control codes 1..26 are handled). [RU] Код символа (ASCII, управляющие 1..26 обрабатываются).
====================
*/
	void			CharEvent( int c );
/*
====================
[EN] KeyDownEvent: processes special keys: Shift+Insert pastes, Delete removes right (or clears completion), Left/Right move by character, Ctrl+Left/Right move by word, Home/End (Ctrl+A/E) jump to the ends, Insert toggles overstrike mode; other keys clear an active autocompletion.
[RU] KeyDownEvent: обрабатывает особые клавиши: Shift+Insert вставляет, Delete удаляет справа (или сбрасывает дополнение), Left/Right двигают по символам, Ctrl+Left/Right — по словам, Home/End (Ctrl+A/E) переводят к краям, Insert переключает режим замены; остальные клавиши сбрасывают активное автодополнение.
@param key [EN] Key code (K_* or character). [RU] Код клавиши (K_* или символ).
====================
*/
	void			KeyDownEvent( int key );
/*
====================
[EN] Paste: takes text from the OS clipboard (Sys_GetClipboardData) and feeds each character through CharEvent, so insert/overstrike and max-length rules work exactly as if typed.
[RU] Paste: берёт текст из буфера обмена ОС (Sys_GetClipboardData) и передаёт каждый символ через CharEvent, поэтому вставка/замена и ограничение длины работают так же, как при наборе.
====================
*/
	void			Paste( void );
/*
====================
[EN] GetBuffer: returns the raw NUL-terminated buffer for reading or changing the text directly.
[RU] GetBuffer: возвращает сырой буфер, завершённый NUL, для чтения или прямой правки текста.
@return [EN] Pointer to the internal buffer. [RU] Указатель на внутренний буфер.
====================
*/
	char *			GetBuffer( void );
/*
====================
[EN] Draw: draws the visible part of the line at (x, y) and, if showCursor is true, a blinking cursor (the blink phase comes from com_ticNumber). `width` is kept for interface compatibility; the number of visible characters is widthInChars.
[RU] Draw: рисует видимую часть строки в (x, y) и, если showCursor истинно, мигающий курсор (фаза мигания берётся из com_ticNumber). `width` оставлен для совместимости интерфейса; число видимых символов — widthInChars.
@param x [EN] Left pixel position. [RU] Левая позиция в пикселях.
@param y [EN] Top pixel position. [RU] Верхняя позиция в пикселях.
@param width [EN] Available width (unused in the implementation). [RU] Доступная ширина (в реализации не используется).
@param showCursor [EN] True to draw the cursor. [RU] true — рисовать курсор.
@param material [EN] Font material (charSetShader). [RU] Материал шрифта (charSetShader).
====================
*/
	void			Draw( int x, int y, int width, bool showCursor, const idMaterial *material );
/*
====================
[EN] SetBuffer: replaces the whole line with the given text (clears first, copies safely with truncation by MAX_EDIT_LINE) and puts the cursor at the end.
[RU] SetBuffer: заменяет строку заданным текстом (сначала очищает, копирует безопасно с обрезкой по MAX_EDIT_LINE) и ставит курсор в конец.
@param buffer [EN] New NUL-terminated text. [RU] Новый текст, завершённый NUL.
====================
*/
	void			SetBuffer( const char *buffer );

private:
	// [EN] cursor: insertion point index in buffer (0..strlen(buffer)).
	// [RU] cursor: индекс точки вставки в buffer (0..strlen(buffer)).
	int				cursor;
	// [EN] scroll: index of the first visible character (horizontal scroll when the text is wider than the field).
	// [RU] scroll: индекс первого видимого символа (горизонтальная прокрутка, если текст шире поля).
	int				scroll;
	// [EN] widthInChars: visible field width in characters.
	// [RU] widthInChars: видимая ширина поля в символах.
	int				widthInChars;
	// [EN] buffer: the editable text, NUL-terminated, at most MAX_EDIT_LINE-1 characters.
	// [RU] buffer: редактируемый текст, завершённый NUL, не длиннее MAX_EDIT_LINE-1 символов.
	char			buffer[MAX_EDIT_LINE];
	// [EN] autoComplete: state of the Tab completion (candidates, current match, typed prefix length).
	// [RU] autoComplete: состояние автодополнения по Tab (варианты, текущее совпадение, длина набранного префикса).
	autoComplete_t	autoComplete;
};

#endif /* !__EDITFIELD_H__ */
