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

	[EN] File overview: implementation of the pull-down console (opened with the
	     console key, usually ~). The console keeps a ring buffer of text lines
	     (characters + color), an input edit field with command history, draws
	     itself as a transparent notification overlay or a solid panel, and
	     forwards typed commands to the command system.
	[RU] Обзор файла: реализация выезжающей консоли (открывается консольной
	     клавишей, обычно ~). Консоль хранит кольцевой буфер текстовых строк
	     (символы + цвет), поле ввода с историей команд, рисуется как прозрачная
	     подсказка поверх игры или как сплошная панель и передаёт введённые
	     команды в систему команд.

	[EN] Key idea: a console cell is a `short` where the low byte is the ASCII
	     character and the high byte is the color index (color << 8). Lines are
	     stored modulo TOTAL_LINES, so old lines are overwritten automatically.
	[RU] Главная идея: ячейка консоли — `short`, где младший байт — ASCII-символ,
	     а старший — индекс цвета (color << 8). Строки хранятся по модулю
	     TOTAL_LINES, поэтому старые строки затираются автоматически.

===============================================================================
*/
void SCR_DrawTextLeftAlign( float &y, const char *text, ... ) id_attribute((format(printf,2,3)));
void SCR_DrawTextRightAlign( float &y, const char *text, ... ) id_attribute((format(printf,2,3)));

// [EN] LINE_WIDTH: characters per console line (78).
// [RU] LINE_WIDTH: символов в строке консоли (78).
#define	LINE_WIDTH				78
// [EN] NUM_CON_TIMES: how many recent lines keep a timestamp for the transparent
//      notification overlay (the last 4 printed lines can fade out on screen).
// [RU] NUM_CON_TIMES: сколько последних строк хранят метку времени для прозрачной
//      подсказки (последние 4 напечатанные строки могут показываться поверх игры).
#define	NUM_CON_TIMES			4
// [EN] CON_TEXTSIZE: number of character cells in the ring buffer (0x30000 = 196608).
// [RU] CON_TEXTSIZE: число ячеек в кольцевом буфере (0x30000 = 196608).
#define	CON_TEXTSIZE			0x30000
// [EN] TOTAL_LINES: how many text lines fit in the ring buffer (CON_TEXTSIZE / 78 = 2520).
// [RU] TOTAL_LINES: сколько текстовых строк помещается в кольцевой буфер (196608 / 78 = 2520).
#define	TOTAL_LINES				(CON_TEXTSIZE / LINE_WIDTH)
// [EN] CONSOLE_FIRSTREPEAT: delay in milliseconds before PgUp/PgDn start repeating.
// [RU] CONSOLE_FIRSTREPEAT: задержка в миллисекундах перед началом повтора PgUp/PgDn.
#define CONSOLE_FIRSTREPEAT		200
// [EN] CONSOLE_REPEAT: repeat interval in milliseconds recorded after a scroll step
//      (stored in nextKeyEvent; see Scroll() for how repetition actually works).
// [RU] CONSOLE_REPEAT: интервал повтора в миллисекундах после шага прокрутки
//      (пишется в nextKeyEvent; как на самом деле работает повтор — см. Scroll()).
#define CONSOLE_REPEAT			100

// [EN] COMMAND_HISTORY: size of the console command history ring (64 entries).
// [RU] COMMAND_HISTORY: размер кольца истории команд консоли (64 записи).
#define	COMMAND_HISTORY			64

// the console will query the cvar and command systems for
// command completion information

/*
====================
[EN] idConsoleLocal: the real console object (localConsole), published through the
     global pointer `console`. Public methods implement the idConsole interface
     (from Console.h); private methods handle input, scrolling, printing and drawing.
[RU] idConsoleLocal: настоящий объект консоли (localConsole), доступный через
     глобальный указатель `console`. Публичные методы реализуют интерфейс idConsole
     (из Console.h); приватные методы отвечают за ввод, прокрутку, печать и отрисовку.
====================
*/
class idConsoleLocal : public idConsole {
public:
	virtual	void		Init( void );
	virtual void		Shutdown( void );
	virtual	void		LoadGraphics( void );
	virtual	bool		ProcessEvent( const sysEvent_t *event, bool forceAccept );
	virtual	bool		Active( void );
	virtual	void		ClearNotifyLines( void );
	virtual	void		Close( void );
	virtual	void		Print( const char *text );
	virtual	void		Draw( bool forceFullScreen );

	void				Dump( const char *toFile );
	void				Clear();

	//============================

	// [EN] charSetShader: material "textures/bigchars" used to draw console characters.
	// [RU] charSetShader: материал "textures/bigchars" для отрисовки символов консоли.
	const idMaterial *	charSetShader;

private:
	// [EN] KeyDownEvent: handles a key press while the console is open (history, scrolling, Tab, Enter).
	// [RU] KeyDownEvent: обрабатывает нажатие клавиши при открытой консоли (история, прокрутка, Tab, Enter).
	void				KeyDownEvent( int key );

	// [EN] Linefeed: moves the print cursor to the start of the next line and clears it.
	// [RU] Linefeed: переводит курсор печати на начало следующей строки и очищает её.
	void				Linefeed();

	// [EN] PageUp: scrolls the view two lines up (into older output).
	// [RU] PageUp: прокручивает вывод на две строки вверх (к более старым строкам).
	void				PageUp();
	// [EN] PageDown: scrolls the view two lines down (towards the newest line).
	// [RU] PageDown: прокручивает вывод на две строки вниз (к самой свежей строке).
	void				PageDown();
	// [EN] Top: jumps to the oldest stored line (display = 0).
	// [RU] Top: переходит к самой старой сохранённой строке (display = 0).
	void				Top();
	// [EN] Bottom: jumps to the newest line (display = current).
	// [RU] Bottom: переходит к самой свежей строке (display = current).
	void				Bottom();

	// [EN] DrawInput: draws the "]" prompt, the edit field and the autocomplete highlight.
	// [RU] DrawInput: рисует приглашение "]", поле ввода и подсветку автодополнения.
	void				DrawInput();
	// [EN] DrawNotify: draws the last few lines as a transparent overlay over the game.
	// [RU] DrawNotify: рисует последние строки прозрачной подсказкой поверх игры.
	void				DrawNotify();
	// [EN] DrawSolidConsole: draws the solid console panel occupying `frac` of the screen height.
	// [RU] DrawSolidConsole: рисует сплошную панель консоли высотой в `frac` экрана.
	void				DrawSolidConsole( float frac );

	// [EN] Scroll: emulates PgUp/PgDn key repeat while the buttons are held down.
	// [RU] Scroll: эмулирует повтор PgUp/PgDn, пока клавиши удерживают.
	void				Scroll();
	// [EN] SetDisplayFraction: sets the target open fraction and remembers the time for smooth animation.
	// [RU] SetDisplayFraction: задаёт целевую долю раскрытия и запоминает время для плавной анимации.
	void				SetDisplayFraction( float frac );
	// [EN] UpdateDisplayFraction: moves displayFrac towards finalFrac at con_speed per second.
	// [RU] UpdateDisplayFraction: двигает displayFrac к finalFrac со скоростью con_speed в секунду.
	void				UpdateDisplayFraction( void );

	//============================

	// [EN] keyCatching: true while the console is open and receives keyboard input.
	// [RU] keyCatching: true, пока консоль открыта и принимает ввод с клавиатуры.
	bool				keyCatching;

	// [EN] text: ring buffer of console cells; each short = (colorIndex << 8) | asciiChar.
	// [RU] text: кольцевой буфер ячеек консоли; каждый short = (индексЦвета << 8) | asciiСимвол.
	short				text[CON_TEXTSIZE];
	// [EN] current: number of the line being printed (grows forever; use current % TOTAL_LINES).
	// [RU] current: номер строки, куда идёт печать (растёт всегда; индекс в буфере — current % TOTAL_LINES).
	int					current;		// line where next message will be printed
	// [EN] x: column (0..LINE_WIDTH-1) of the next character in the current line.
	// [RU] x: колонка (0..LINE_WIDTH-1) следующего символа в текущей строке.
	int					x;				// offset in current line for next print
	// [EN] display: line number shown at the bottom of the console view (scrolled back when < current).
	// [RU] display: номер строки внизу экрана консоли (при прокрутке вверх меньше current).
	int					display;		// bottom of console displays this line
	// [EN] lastKeyEvent: time (ms) of the last PgUp/PgDn press, -1 if never; used by Scroll().
	// [RU] lastKeyEvent: время (мс) последнего нажатия PgUp/PgDn, -1 если не было; используется в Scroll().
	int					lastKeyEvent;	// time of last key event for scroll delay
	// [EN] nextKeyEvent: repeat delay recorded on scroll keys (largely informational in this source).
	// [RU] nextKeyEvent: задержка повтора, записываемая при прокрутке (в этих исходниках фактически справочная).
	int					nextKeyEvent;	// keyboard repeat rate

	// [EN] displayFrac: current visible fraction of the screen (0 = hidden, 1 = full screen).
	// [RU] displayFrac: текущая видимая доля экрана (0 — скрыта, 1 — весь экран).
	float				displayFrac;	// approaches finalFrac at scr_conspeed
	// [EN] finalFrac: target fraction the console is animating towards (0.2 with Shift, 0.5 normally).
	// [RU] finalFrac: целевая доля, к которой анимируется консоль (0.2 с Shift, обычно 0.5).
	float				finalFrac;		// 0.0 to 1.0 lines of console to display
	// [EN] fracTime: com_frameTime of the last animation step (used to compute delta time).
	// [RU] fracTime: com_frameTime последнего шага анимации (для вычисления разницы времени).
	int					fracTime;		// time of last displayFrac update

	// [EN] vislines: height of the drawn console area in scanlines (set in DrawSolidConsole).
	// [RU] vislines: высота нарисованной области консоли в строках развёртки (задаётся в DrawSolidConsole).
	int					vislines;		// in scanlines

	// [EN] times: timestamps (com_frameTime) of the last NUM_CON_TIMES lines for the fade-out overlay.
	// [RU] times: метки времени (com_frameTime) последних NUM_CON_TIMES строк для исчезающей подсказки.
	int					times[NUM_CON_TIMES];	// cls.realtime time the line was generated
									// for transparent notify lines
	// [EN] color: a 4-component RGBA color value (declared here; drawing code mostly uses colorCyan/colorWhite).
	// [RU] color: цвет RGBA из 4 компонент (объявлен здесь; код отрисовки в основном использует colorCyan/colorWhite).
	idVec4				color;

	// [EN] historyEditLines: ring of the last COMMAND_HISTORY entered command lines.
	// [RU] historyEditLines: кольцо последних COMMAND_HISTORY введённых строк команд.
	idEditField			historyEditLines[COMMAND_HISTORY];

	// [EN] nextHistoryLine: total number of entered lines (never masked; the slot is index % COMMAND_HISTORY).
	// [RU] nextHistoryLine: общее число введённых строк (не маскируется; слот — индекс % COMMAND_HISTORY).
	int					nextHistoryLine;// the last line in the history buffer, not masked
	// [EN] historyLine: history index currently shown in the edit field (<= nextHistoryLine).
	// [RU] historyLine: индекс истории, который сейчас показан в поле ввода (<= nextHistoryLine).
	int					historyLine;	// the line being displayed from history buffer
									// will be <= nextHistoryLine

	// [EN] consoleField: the line currently being edited at the bottom of the console.
	// [RU] consoleField: строка, которую сейчас редактируют внизу консоли.
	idEditField			consoleField;

	// [EN] con_speed: cvar "con_speed" - console open/close speed (screen fractions per second).
	// [RU] con_speed: cvar "con_speed" — скорость открытия/закрытия консоли (доли экрана в секунду).
	static idCVar		con_speed;
	// [EN] con_notifyTime: cvar "con_notifyTime" - seconds a notification line stays on screen.
	// [RU] con_notifyTime: cvar "con_notifyTime" — сколько секунд строка-подсказка держится на экране.
	static idCVar		con_notifyTime;
	// [EN] con_noPrint: cvar "con_noPrint" - 1 hides the transparent overlay (default 1 in release, 0 in DEBUG).
	// [RU] con_noPrint: cvar "con_noPrint" — 1 скрывает прозрачную подсказку (по умолчанию 1 в release, 0 в DEBUG).
	static idCVar		con_noPrint;

	// [EN] whiteShader: material "_white", used for solid bars and the autocomplete rectangle.
	// [RU] whiteShader: материал "_white" для сплошных полос и прямоугольника автодополнения.
	const idMaterial *	whiteShader;
	// [EN] consoleShader: material "console", the tiled background of the solid console panel.
	// [RU] consoleShader: материал "console" — фон сплошной панели консоли.
	const idMaterial *	consoleShader;
};

static idConsoleLocal localConsole;
idConsole	*console = &localConsole;
// [EN] localConsole: the single console object; console: the global pointer from Console.h
//      used by the rest of the engine (common->Printf, Session, ...).
// [RU] localConsole: единственный объект консоли; console: глобальный указатель из Console.h,
//      которым пользуется остальной движок (common->Printf, Session, ...).

// [EN] con_speed: how fast the console slides, in screen fractions per second
//      (3 means a full screen in about 1/3 of a second; 0.5 opens in ~0.17 s).
// [RU] con_speed: скорость выезда консоли в долях экрана за секунду
//      (3 — весь экран примерно за 1/3 секунды).
idCVar idConsoleLocal::con_speed( "con_speed", "3", CVAR_SYSTEM, "speed at which the console moves up and down" );
// [EN] con_notifyTime: lifetime of the transparent notification lines in seconds.
// [RU] con_notifyTime: время жизни строк прозрачной подсказки в секундах.
idCVar idConsoleLocal::con_notifyTime( "con_notifyTime", "3", CVAR_SYSTEM, "time messages are displayed onscreen when console is pulled up" );
// [EN] con_noPrint: when true, Print() output goes only to the full console and not
//      to the transparent overlay. DEBUG builds default to 0 (show overlay), release to 1.
// [RU] con_noPrint: если true, вывод Print() идёт только в полную консоль, а не в
//      прозрачную подсказку. В DEBUG по умолчанию 0 (показывать), в release — 1.
#ifdef DEBUG
idCVar idConsoleLocal::con_noPrint( "con_noPrint", "0", CVAR_BOOL|CVAR_SYSTEM|CVAR_NOCHEAT, "print on the console but not onscreen when console is pulled up" );
#else
idCVar idConsoleLocal::con_noPrint( "con_noPrint", "1", CVAR_BOOL|CVAR_SYSTEM|CVAR_NOCHEAT, "print on the console but not onscreen when console is pulled up" );
#endif



/*
=============================================================================

	Misc stats

=============================================================================
*/

/*
==================
SCR_DrawTextLeftAlign
==================
*/
/*
====================
[EN] SCR_DrawTextLeftAlign: printf-style helper that draws small text at the left
     screen edge at height y and advances y by one text row plus 4 pixels.
     (Declared above without a comment; format-checked by the compiler attribute.)
[RU] SCR_DrawTextLeftAlign: помощник в стиле printf, рисует мелкий текст у левого края
     экрана на высоте y и сдвигает y на высоту строки плюс 4 пикселя.
     (Объявлен выше без комментария; формат проверяет атрибут компилятора.)
@param y [EN] Current vertical position in pixels; updated to the next row. [RU] Текущая вертикальная позиция в пикселях; сдвигается на следующую строку.
@param text [EN] printf format string. [RU] Строка формата printf.
@param ... [EN] Format arguments. [RU] Аргументы формата.
====================
*/
void SCR_DrawTextLeftAlign( float &y, const char *text, ... ) {
	char string[MAX_STRING_CHARS];
	va_list argptr;
	va_start( argptr, text );
	idStr::vsnPrintf( string, sizeof( string ), text, argptr );
	va_end( argptr );
	renderSystem->DrawSmallStringExt( 0, y + 2, string, colorWhite, true, localConsole.charSetShader );
	y += SMALLCHAR_HEIGHT + 4;
}

/*
==================
SCR_DrawTextRightAlign
==================
*/
/*
====================
[EN] SCR_DrawTextRightAlign: like SCR_DrawTextLeftAlign, but right-aligns the text.
     The right edge is the original magic constant 635 (640-pixel-wide virtual screen
     minus a small margin), so x = 635 - length * SMALLCHAR_WIDTH.
[RU] SCR_DrawTextRightAlign: как SCR_DrawTextLeftAlign, но выравнивает текст по правому
     краю. Правая граница — оригинальная константа 635 (виртуальный экран шириной 640
     минус небольшой отступ), поэтому x = 635 - длина * SMALLCHAR_WIDTH.
@param y [EN] Current vertical position in pixels; updated to the next row. [RU] Текущая вертикальная позиция в пикселях; сдвигается на следующую строку.
@param text [EN] printf format string. [RU] Строка формата printf.
@param ... [EN] Format arguments. [RU] Аргументы формата.
====================
*/
void SCR_DrawTextRightAlign( float &y, const char *text, ... ) {
	char string[MAX_STRING_CHARS];
	va_list argptr;
	va_start( argptr, text );
	// [EN] i: number of characters produced by vsnPrintf; used to compute the left x for right alignment.
	// [RU] i: число символов, полученное от vsnPrintf; по нему вычисляется x для выравнивания вправо.
	int i = idStr::vsnPrintf( string, sizeof( string ), text, argptr );
	va_end( argptr );
	renderSystem->DrawSmallStringExt( 635 - i * SMALLCHAR_WIDTH, y + 2, string, colorWhite, true, localConsole.charSetShader );
	y += SMALLCHAR_HEIGHT + 4;
}




/*
==================
SCR_DrawFPS
==================
*/
// [EN] FPS_FRAMES: how many recent frames are averaged to show a stable FPS counter.
// [RU] FPS_FRAMES: сколько последних кадров усредняется для стабильного счётчика FPS.
#define	FPS_FRAMES	4
/*
====================
[EN] SCR_DrawFPS: draws a smoothed frames-per-second counter at the top right of the
     screen and returns the next y. It measures real frame time with Sys_Milliseconds()
     (not game time, which can be scaled, paused or lag-compensated), averages the last
     FPS_FRAMES frame times and prints the rounded integer result.
[RU] SCR_DrawFPS: рисует сглаженный счётчик кадров в секунду в правом верхнем углу
     экрана и возвращает следующую позицию y. Измеряет реальное время кадра через
     Sys_Milliseconds() (не игровое время, которое может масштабироваться, стоять на паузе
     или компенсировать лаг), усредняет последние FPS_FRAMES кадров и печатает округлённое целое.
@param y [EN] Vertical position for the FPS line in pixels. [RU] Вертикальная позиция строки FPS в пикселях.
@return [EN] y advanced below the FPS line. [RU] y, сдвинутый ниже строки FPS.
====================
*/
float SCR_DrawFPS( float y ) {
	char		*s;
	int			w;
	static int	previousTimes[FPS_FRAMES];
	static int	index;
	// [EN] previousTimes: ring of recent frame durations (ms); index: next slot; previous: timestamp of the previous frame.
	// [RU] previousTimes: кольцо последних длительностей кадров (мс); index: следующий слот; previous: время предыдущего кадра.
	int		i, total;
	int		fps;
	static	int	previous;
	int		t, frameTime;

	// don't use serverTime, because that will be drifting to
	// correct for internet lag changes, timescales, timedemos, etc
	// [EN] frameTime: milliseconds elapsed since the previous call (the previous frame).
	// [RU] frameTime: миллисекунды с предыдущего вызова (длина предыдущего кадра).
	t = Sys_Milliseconds();
	frameTime = t - previous;
	previous = t;

	previousTimes[index % FPS_FRAMES] = frameTime;
	index++;
	// [EN] Once the ring has FPS_FRAMES samples, average them. 10000 * FPS_FRAMES / total gives
	//      ten times the FPS; (fps + 5) / 10 rounds it back to whole frames per second.
	// [RU] Когда в кольце FPS_FRAMES замеров, усредняем их. 10000 * FPS_FRAMES / total даёт
	//      усятерённое FPS; (fps + 5) / 10 округляет обратно до целых кадров в секунду.
	if ( index > FPS_FRAMES ) {
		// average multiple frames together to smooth changes out a bit
		total = 0;
		for ( i = 0 ; i < FPS_FRAMES ; i++ ) {
			total += previousTimes[i];
		}
		// [EN] Guard against division by zero on very fast frames (total == 0 ms).
		// [RU] Защита от деления на ноль на очень быстрых кадрах (total == 0 мс).
		if ( !total ) {
			total = 1;
		}
		fps = 10000 * FPS_FRAMES / total;
		fps = (fps + 5)/10;

		s = va( "%ifps", fps );
		w = strlen( s ) * BIGCHAR_WIDTH;

		renderSystem->DrawBigStringExt( 635 - w, idMath::FtoiFast( y ) + 2, s, colorWhite, true, localConsole.charSetShader);
	}

	return y + BIGCHAR_HEIGHT + 4;
}

/*
==================
SCR_DrawMemoryUsage
==================
*/
/*
====================
[EN] SCR_DrawMemoryUsage: draws two right-aligned lines with memory allocator statistics:
     total allocated blocks/kilobytes and per-frame allocations/frees. The frame statistics
     are cleared after printing so the next frame starts counting from zero.
[RU] SCR_DrawMemoryUsage: рисует две строки у правого края со статистикой аллокатора:
     всего выделено блоков/килобайт и выделения/освобождения за кадр. Статистика кадра
     очищается после печати, чтобы следующий кадр считался с нуля.
@param y [EN] Top y for the block. [RU] Верхняя координата блока.
@return [EN] y after the last line. [RU] y после последней строки.
====================
*/
float SCR_DrawMemoryUsage( float y ) {
	// [EN] allocs: current/total counters; frees: per-frame free counters; >> 10 converts bytes to kilobytes.
	// [RU] allocs: счётчики текущих/общих значений; frees: счётчики освобождений за кадр; >> 10 переводит байты в килобайты.
	memoryStats_t allocs, frees;
	
	Mem_GetStats( allocs );
	SCR_DrawTextRightAlign( y, "total allocated memory: %4d, %4dkB", allocs.num, allocs.totalSize>>10 );

	Mem_GetFrameStats( allocs, frees );
	SCR_DrawTextRightAlign( y, "frame alloc: %4d, %4dkB  frame free: %4d, %4dkB", allocs.num, allocs.totalSize>>10, frees.num, frees.totalSize>>10 );

	Mem_ClearFrameStats();

	return y;
}

/*
==================
SCR_DrawAsyncStats
==================
*/
/*
====================
[EN] SCR_DrawAsyncStats: draws network statistics when an async server or client is
     active: delays and transfer rates per second, compression percentages per client,
     packet loss, prediction and predicted frames. Does nothing when offline.
[RU] SCR_DrawAsyncStats: рисует сетевую статистику, когда активен асинхронный сервер или
     клиент: задержки и скорости передачи, проценты сжатия по клиентам, потери пакетов,
     предсказание и число предсказанных кадров. В оффлайне ничего не выводит.
@param y [EN] Top y for the block. [RU] Верхняя координата блока.
@return [EN] y (unchanged; the right-aligned helper updates its own reference). [RU] y (не меняется; выравниваемый вправо помощник обновляет свою ссылку).
====================
*/
float SCR_DrawAsyncStats( float y ) {
	// [EN] Rates are in bytes per second; compression is a percentage saved by the packet compressor (-1 = not available).
	// [RU] Скорости в байтах в секунду; сжатие — процент экономии компрессора пакетов (-1 = нет данных).
	int i, outgoingRate, incomingRate;
	float outgoingCompression, incomingCompression;

	if ( idAsyncNetwork::server.IsActive() ) {

		SCR_DrawTextRightAlign( y, "server delay = %d msec", idAsyncNetwork::server.GetDelay() );
		SCR_DrawTextRightAlign( y, "total outgoing rate = %d KB/s", idAsyncNetwork::server.GetOutgoingRate() >> 10 );
		SCR_DrawTextRightAlign( y, "total incoming rate = %d KB/s", idAsyncNetwork::server.GetIncomingRate() >> 10 );

		for ( i = 0; i < MAX_ASYNC_CLIENTS; i++ ) {

			outgoingRate = idAsyncNetwork::server.GetClientOutgoingRate( i );
			incomingRate = idAsyncNetwork::server.GetClientIncomingRate( i );
			outgoingCompression = idAsyncNetwork::server.GetClientOutgoingCompression( i );
			incomingCompression = idAsyncNetwork::server.GetClientIncomingCompression( i );

			if ( outgoingRate != -1 && incomingRate != -1 ) {
				SCR_DrawTextRightAlign( y, "client %d: out rate = %d B/s (% -2.1f%%), in rate = %d B/s (% -2.1f%%)",
											i, outgoingRate, outgoingCompression, incomingRate, incomingCompression );
			}
		}

		idStr msg;
		idAsyncNetwork::server.GetAsyncStatsAvgMsg( msg );
		SCR_DrawTextRightAlign( y, msg.c_str() );

	} else if ( idAsyncNetwork::client.IsActive() ) {

		outgoingRate = idAsyncNetwork::client.GetOutgoingRate();
		incomingRate = idAsyncNetwork::client.GetIncomingRate();
		outgoingCompression = idAsyncNetwork::client.GetOutgoingCompression();
		incomingCompression = idAsyncNetwork::client.GetIncomingCompression();

		if ( outgoingRate != -1 && incomingRate != -1 ) {
			SCR_DrawTextRightAlign( y, "out rate = %d B/s (% -2.1f%%), in rate = %d B/s (% -2.1f%%)",
										outgoingRate, outgoingCompression, incomingRate, incomingCompression );
		}

		SCR_DrawTextRightAlign( y, "packet loss = %d%%, client prediction = %d",
									(int)idAsyncNetwork::client.GetIncomingPacketLoss(), idAsyncNetwork::client.GetPrediction() );

		SCR_DrawTextRightAlign( y, "predicted frames: %d", idAsyncNetwork::client.GetPredictedFrames() );

	}

	return y;
}

/*
==================
SCR_DrawSoundDecoders
==================
*/
/*
====================
[EN] SCR_DrawSoundDecoders: lists active sound decoders (playing/streaming sounds) with
     their playback progress in percent, last volume, format, name and size in kB.
     Progress is computed from the decoder's 44 kHz sample counters; a looping sound
     wraps its progress modulo the sample length, a finished one shows 100%.
[RU] SCR_DrawSoundDecoders: перечисляет активные звуковые декодеры (играющие/потоковые
     звуки) с прогрессом в процентах, последней громкостью, форматом, именем и размером в кБ.
     Прогресс считается по счётчикам сэмплов 44 кГц; зацикленный звук считает прогресс по
     модулю длины, завершённый показывает 100%.
@param y [EN] Top y for the list. [RU] Верхняя координата списка.
@return [EN] y below the last decoder line. [RU] y ниже последней строки декодера.
====================
*/
float SCR_DrawSoundDecoders( float y ) {
	int index, numActiveDecoders;
	soundDecoderInfo_t decoderInfo;

	// [EN] GetSoundDecoderInfo fills decoderInfo for the next index; it returns -1 when there are no more decoders.
	// [RU] GetSoundDecoderInfo заполняет decoderInfo для следующего индекса; возвращает -1, когда декодеры кончились.
	index = -1;
	numActiveDecoders = 0;
	while( ( index = soundSystem->GetSoundDecoderInfo( index, decoderInfo ) ) != -1 ) {
		// [EN] localTime: samples played since the decoder started; sampleTime: samples per channel in the sound.
	// [RU] localTime: сэмплов проиграно с запуска декодера; sampleTime: сэмплов на канал в звуке.
		int localTime = decoderInfo.current44kHzTime - decoderInfo.start44kHzTime;
		int sampleTime = decoderInfo.num44kHzSamples / decoderInfo.numChannels;
		int percent;
		if ( localTime > sampleTime ) {
			if ( decoderInfo.looping ) {
				percent = ( localTime % sampleTime ) * 100 / sampleTime;
			} else {
				percent = 100;
			}
		} else {
			percent = localTime * 100 / sampleTime;
		}
		SCR_DrawTextLeftAlign( y, "%3d: %3d%% (%1.2f) %s: %s (%dkB)", numActiveDecoders, percent, decoderInfo.lastVolume, decoderInfo.format.c_str(), decoderInfo.name.c_str(), decoderInfo.numBytes >> 10 );
		numActiveDecoders++;
	}
	return y;
}

//=========================================================================

/*
==============
Con_Clear_f
==============
*/
/*
====================
[EN] Con_Clear_f: console command "clear" - wipes all console text.
[RU] Con_Clear_f: консольная команда "clear" — очищает весь текст консоли.
@param args [EN] Tokenized command line (unused). [RU] Разобранная строка команды (не используется).
====================
*/
static void Con_Clear_f( const idCmdArgs &args ) {
	localConsole.Clear();
}

/*
==============
Con_Dump_f
==============
*/
/*
====================
[EN] Con_Dump_f: console command "conDump <filename>" - writes the console
     contents to a text file. If the name has no extension, ".txt" is appended.
[RU] Con_Dump_f: консольная команда "conDump <имя_файла>" — записывает содержимое
     консоли в текстовый файл. Если у имени нет расширения, добавляется ".txt".
@param args [EN] Tokenized command line: args[1] is the file name. [RU] Разобранная строка: args[1] — имя файла.
====================
*/
static void Con_Dump_f( const idCmdArgs &args ) {
	if ( args.Argc() != 2 ) {
		common->Printf( "usage: conDump <filename>\n" );
		return;
	}

	idStr fileName = args.Argv(1);
	fileName.DefaultFileExtension(".txt");

	common->Printf( "Dumped console text to %s.\n", fileName.c_str() );

	localConsole.Dump( fileName.c_str() );
}

/*
==============
idConsoleLocal::Init
==============
*/
/*
====================
[EN] Init: prepares the console before graphics exist: clears the input field and all
     history fields, sets their edit width to LINE_WIDTH, resets key-repeat timers and
     registers the console commands "clear" and "conDump".
[RU] Init: готовит консоль до появления графики: очищает поле ввода и все поля истории,
     задаёт им ширину редактирования LINE_WIDTH, сбрасывает таймеры повтора клавиш и
     регистрирует консольные команды "clear" и "conDump".
====================
*/
void idConsoleLocal::Init( void ) {
	int		i;

	keyCatching = false;

	lastKeyEvent = -1;
	nextKeyEvent = CONSOLE_FIRSTREPEAT;

	consoleField.Clear();

	consoleField.SetWidthInChars( LINE_WIDTH );

	for ( i = 0 ; i < COMMAND_HISTORY ; i++ ) {
		historyEditLines[i].Clear();
		historyEditLines[i].SetWidthInChars( LINE_WIDTH );
	}

	cmdSystem->AddCommand( "clear", Con_Clear_f, CMD_FL_SYSTEM, "clears the console" );
	cmdSystem->AddCommand( "conDump", Con_Dump_f, CMD_FL_SYSTEM, "dumps the console text to a file" );
}

/*
==============
idConsoleLocal::Shutdown
==============
*/
/*
====================
[EN] Shutdown: unregisters the commands added by Init(). Other console state (text
     buffer, shader pointers) is left as is, because the engine is shutting down.
[RU] Shutdown: снимает регистрацию команд, добавленных в Init(). Остальное состояние
     консоли (текстовый буфер, указатели на материалы) не трогается — движок завершается.
====================
*/
void idConsoleLocal::Shutdown( void ) {
	cmdSystem->RemoveCommand( "clear" );
	cmdSystem->RemoveCommand( "conDump" );
}

/*
==============
LoadGraphics

Can't be combined with init, because init happens before
the renderSystem is initialized
==============
*/
/*
====================
[EN] LoadGraphics: looks up the three materials used for drawing (called after the render
     system and declaration manager exist, unlike Init). charSetShader is the character
     font sheet; "_white" is a 1x1 white texture for colored rectangles; "console" is the
     solid console background.
[RU] LoadGraphics: находит три материала для отрисовки (вызывается после создания
     рендера и менеджера деклараций, в отличие от Init). charSetShader — таблица символов
     шрифта; "_white" — белая текстура 1x1 для цветных прямоугольников; "console" — фон
     сплошной консоли.
====================
*/
void idConsoleLocal::LoadGraphics() {
	charSetShader = declManager->FindMaterial( "textures/bigchars" );
	whiteShader = declManager->FindMaterial( "_white" );
	consoleShader = declManager->FindMaterial( "console" );
}

/*
================
idConsoleLocal::Active
================
*/
/*
====================
[EN] Active: returns true while the console is open (keyCatching).
[RU] Active: возвращает true, пока консоль открыта (keyCatching).
@return [EN] Value of keyCatching. [RU] Значение keyCatching.
====================
*/
bool	idConsoleLocal::Active( void ) {
	return keyCatching;
}

/*
================
idConsoleLocal::ClearNotifyLines
================
*/
/*
====================
[EN] ClearNotifyLines: resets the timestamps of the last notification lines so the
     transparent overlay shows nothing until new text is printed.
[RU] ClearNotifyLines: сбрасывает метки времени последних строк, чтобы прозрачная
     подсказка ничего не показывала до печати нового текста.
====================
*/
void	idConsoleLocal::ClearNotifyLines() {
	int		i;

	for ( i = 0 ; i < NUM_CON_TIMES ; i++ ) {
		times[i] = 0;
	}
}

/*
================
idConsoleLocal::Close
================
*/
/*
====================
[EN] Close: closes the console instantly: stops catching keys, sets both target and
     current display fraction to 0 (so it does not animate), and hides notification lines.
[RU] Close: мгновенно закрывает консоль: перестаёт ловить клавиши, обнуляет целевую и
     текущую доли раскрытия (поэтому без анимации) и скрывает строки-подсказки.
====================
*/
void	idConsoleLocal::Close() {
	keyCatching = false;
	SetDisplayFraction( 0 );
	displayFrac = 0;	// don't scroll to that point, go immediately
	ClearNotifyLines();
}

/*
================
idConsoleLocal::Clear
================
*/
/*
====================
[EN] Clear: fills every cell of the ring buffer with a cyan space, which erases all
     stored text, and scrolls the view to the bottom.
[RU] Clear: заполняет каждую ячейку кольцевого буфера голубым пробелом, стирая весь
     текст, и прокручивает вид к низу.
====================
*/
void idConsoleLocal::Clear() {
	int		i;

	// [EN] A cell is (color index in the high byte) | (character in the low byte).
	// [RU] Ячейка — это (индекс цвета в старшем байте) | (символ в младшем байте).
	for ( i = 0 ; i < CON_TEXTSIZE ; i++ ) {
		text[i] = (idStr::ColorIndex(C_COLOR_CYAN)<<8) | ' ';
	}

	Bottom();		// go to end
}

/*
================
idConsoleLocal::Dump

Save the console contents out to a file
================
*/
/*
====================
[EN] Dump: writes stored console lines to a text file. Because lines live in a ring,
     the first possible line is current - TOTAL_LINES + 1 (clamped to 0). Leading empty
     lines are skipped by finding the first line that has a visible character. For each
     remaining line up to and including `current` it copies the low bytes (characters),
     trims trailing spaces/control characters, appends CRLF and writes the line.
[RU] Dump: записывает сохранённые строки консоли в текстовый файл. Строки лежат в кольце,
     поэтому первая возможная строка — current - TOTAL_LINES + 1 (не меньше 0). Пустые
     строки в начале пропускаются: ищется первая строка с видимым символом. Для каждой
     оставшейся строки до `current` включительно копируются младшие байты (символы),
     убираются пробелы/управляющие символы в конце, добавляется CRLF, строка пишется в файл.
@param fileName [EN] Destination file name (already with extension). [RU] Имя файла назначения (уже с расширением).
====================
*/
void idConsoleLocal::Dump( const char *fileName ) {
	int		l, x, i;
	short *	line;
	idFile *f;
	char	buffer[LINE_WIDTH + 3];

	f = fileSystem->OpenFileWrite( fileName );
	if ( !f ) {
		common->Warning( "couldn't open %s", fileName );
		return;
	}

	// [EN] l: index of the oldest line still present in the ring buffer.
	// [RU] l: индекс самой старой строки, ещё живой в кольцевом буфере.
	// skip empty lines
	l = current - TOTAL_LINES + 1;
	if ( l < 0 ) {
		l = 0;
	}
	for ( ; l <= current ; l++ )
	{
		line = text + ( l % TOTAL_LINES ) * LINE_WIDTH;
		// [EN] Scan the line for any character greater than a space (i.e. visible text).
		// [RU] Ищем в строке любой символ больше пробела (то есть видимый текст).
		for ( x = 0; x < LINE_WIDTH; x++ )
			if ( ( line[x] & 0xff ) > ' ' )
				break;
		if ( x != LINE_WIDTH )
			break;
	}

	// write the remaining lines
	for ( ; l <= current; l++ ) {
		line = text + ( l % TOTAL_LINES ) * LINE_WIDTH;
		for( i = 0; i < LINE_WIDTH; i++ ) {
			buffer[i] = line[i] & 0xff;
		}
		// [EN] Trim trailing spaces/control characters; after the loop x is the last visible position (-1 if none).
		// [RU] Убираем пробелы/управляющие символы в конце; после цикла x — последняя видимая позиция (-1 если нет).
		for ( x = LINE_WIDTH-1; x >= 0; x-- ) {
			if ( buffer[x] <= ' ' ) {
				buffer[x] = 0;
			} else {
				break;
			}
		}
		buffer[x+1] = '\r';
		buffer[x+2] = '\n';
		buffer[x+3] = 0;
		f->Write( buffer, strlen( buffer ) );
	}

	fileSystem->CloseFile( f );
}

/*
================
idConsoleLocal::PageUp
================
*/
/*
====================
[EN] PageUp: moves the view two lines towards older output, but not further back than
     the oldest line still stored in the ring buffer.
[RU] PageUp: сдвигает вид на две строки к более старому выводу, но не дальше самой
     старой строки, ещё хранящейся в кольцевом буфере.
====================
*/
void idConsoleLocal::PageUp( void ) {
	display -= 2;
	if ( current - display >= TOTAL_LINES ) {
		display = current - TOTAL_LINES + 1;
	}
}

/*
================
idConsoleLocal::PageDown
================
*/
/*
====================
[EN] PageDown: moves the view two lines towards newer output, stopping at `current`
     (the line being printed).
[RU] PageDown: сдвигает вид на две строки к более новому выводу, останавливаясь на
     `current` (строке, куда идёт печать).
====================
*/
void idConsoleLocal::PageDown( void ) {
	display += 2;
	if ( display > current ) {
		display = current;
	}
}

/*
================
idConsoleLocal::Top
================
*/
/*
====================
[EN] Top: jumps the view to the first line number (0), the oldest possible position.
[RU] Top: переводит вид к строке с номером 0, самой старой возможной позиции.
====================
*/
void idConsoleLocal::Top( void ) {
	display = 0;
}

/*
================
idConsoleLocal::Bottom
================
*/
/*
====================
[EN] Bottom: jumps the view to `current`, the newest line (normal, non-scrolled state).
[RU] Bottom: переводит вид к `current`, самой свежей строке (обычное состояние без прокрутки).
====================
*/
void idConsoleLocal::Bottom( void ) {
	display = current;
}


/*
=============================================================================

CONSOLE LINE EDITING

==============================================================================
*/

/*
====================
KeyDownEvent

Handles history and console scrollback
====================
*/
/*
====================
[EN] KeyDownEvent: processes a key pressed while the console is open.
       F1..F12            - run the key's binding (so developer keys work in the console);
       Ctrl+L             - clear the console;
       Enter / KeypadEnter- print "]line", queue the line as a command, add it to history,
                            clear the edit field and force a screen update;
       Tab                - autocomplete the command or its argument;
       Up / Ctrl+P        - older history entry; Down / Ctrl+N - newer history entry;
       PgUp/PgDn, wheel   - scroll the output; Ctrl+Home/End - jump to top/bottom;
       anything else      - passed to the edit field (typing, cursor movement, etc.).
[RU] KeyDownEvent: обрабатывает нажатие клавиши при открытой консоли.
       F1..F12            - выполнить привязку клавиши (чтобы рабочие клавиши работали в консоли);
       Ctrl+L             - очистить консоль;
       Enter / KeypadEnter- напечатать "]строка", поставить строку в очередь как команду, добавить
                            её в историю, очистить поле ввода и принудительно обновить экран;
       Tab                - автодополнение команды или её аргумента;
       Up / Ctrl+P        - более старая запись истории; Down / Ctrl+N — более новая;
       PgUp/PgDn, колесо  - прокрутка вывода; Ctrl+Home/End — в начало/конец;
       остальное          - передаётся полю ввода (набор, перемещение курсора и т. п.).
@param key [EN] Key code (K_* or character) of the press. [RU] Код клавиши (K_* или символ) нажатия.
====================
*/
void idConsoleLocal::KeyDownEvent( int key ) {
	
	// Execute F key bindings
	if ( key >= K_F1 && key <= K_F12 ) {
		idKeyInput::ExecKeyBinding( key );
		return;
	}

	// ctrl-L clears screen
	if ( key == 'l' && idKeyInput::IsDown( K_CTRL ) ) {
		Clear();
		return;
	}

	// enter finishes the line
	if ( key == K_ENTER || key == K_KP_ENTER ) {

		common->Printf ( "]%s\n", consoleField.GetBuffer() );

		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, consoleField.GetBuffer() );	// valid command
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "\n" );

		// [EN] History is a ring: slot = nextHistoryLine % COMMAND_HISTORY; nextHistoryLine keeps growing.
		// [RU] История — кольцо: слот = nextHistoryLine % COMMAND_HISTORY; nextHistoryLine растёт без маски.
		// copy line to history buffer
		historyEditLines[nextHistoryLine % COMMAND_HISTORY] = consoleField;
		nextHistoryLine++;
		historyLine = nextHistoryLine;

		consoleField.Clear();
		consoleField.SetWidthInChars( LINE_WIDTH );

		// [EN] Commands are normally executed at the start of the next frame; redraw now so the
		//      typed line appears immediately even if the command takes a while.
		// [RU] Команды обычно выполняются в начале следующего кадра; перерисовываем сейчас, чтобы
		//      набранная строка появилась сразу, даже если команда выполняется долго.
		session->UpdateScreen();// force an update, because the command
								// may take some time
		return;
	}

	// command completion

	if ( key == K_TAB ) {
		consoleField.AutoComplete();
		return;
	}

	// command history (ctrl-p ctrl-n for unix style)

	// [EN] History browsing: historyLine points between the oldest kept line and nextHistoryLine ("new line").
	// [RU] Листание истории: historyLine ходит между самой старой хранимой строкой и nextHistoryLine ("новая строка").
	if ( ( key == K_UPARROW ) ||
		 ( ( tolower(key) == 'p' ) && idKeyInput::IsDown( K_CTRL ) ) ) {
		if ( nextHistoryLine - historyLine < COMMAND_HISTORY && historyLine > 0 ) {
			historyLine--;
		}
		consoleField = historyEditLines[ historyLine % COMMAND_HISTORY ];
		return;
	}

	if ( ( key == K_DOWNARROW ) ||
		 ( ( tolower( key ) == 'n' ) && idKeyInput::IsDown( K_CTRL ) ) ) {
		if ( historyLine == nextHistoryLine ) {
			return;
		}
		historyLine++;
		consoleField = historyEditLines[ historyLine % COMMAND_HISTORY ];
		return;
	}

	// [EN] PgUp/PgDn also remember the press time so Scroll() can repeat them while held.
	// [RU] PgUp/PgDn также запоминают время нажатия, чтобы Scroll() мог их повторять при удержании.
	// console scrolling
	if ( key == K_PGUP ) {
		PageUp();
		lastKeyEvent = eventLoop->Milliseconds();
		nextKeyEvent = CONSOLE_FIRSTREPEAT;
		return;
	}

	if ( key == K_PGDN ) {
		PageDown();
		lastKeyEvent = eventLoop->Milliseconds();
		nextKeyEvent = CONSOLE_FIRSTREPEAT;
		return;
	}

	if ( key == K_MWHEELUP ) {
		PageUp();
		return;
	}

	if ( key == K_MWHEELDOWN ) {
		PageDown();
		return;
	}

	// ctrl-home = top of console
	if ( key == K_HOME && idKeyInput::IsDown( K_CTRL ) ) {
		Top();
		return;
	}

	// ctrl-end = bottom of console
	if ( key == K_END && idKeyInput::IsDown( K_CTRL ) ) {
		Bottom();
		return;
	}

	// pass to the normal editline routine
	consoleField.KeyDownEvent( key );
}

/*
==============
Scroll
deals with scrolling text because we don't have key repeat
==============
*/
/*
====================
[EN] Scroll: called every frame from Draw() to emulate key repeat for PgUp/PgDn.
     It does nothing until 200 ms (CONSOLE_FIRSTREPEAT) have passed since lastKeyEvent.
     After that, while PgUp or PgDn is held down, the view scrolls by two lines each
     frame. Original quirk: nextKeyEvent is assigned here and in KeyDownEvent but never
     actually checked in this function - the 200 ms initial delay is a fixed constant.
[RU] Scroll: вызывается каждый кадр из Draw() для эмуляции повтора PgUp/PgDn.
     Ничего не делает, пока с lastKeyEvent не прошло 200 мс (CONSOLE_FIRSTREPEAT).
     После этого, пока PgUp или PgDn удерживается, вид прокручивается на две строки за
     кадр. Особенность оригинала: nextKeyEvent присваивается здесь и в KeyDownEvent, но
     в этой функции не проверяется — начальная задержка 200 мс задана константой.
====================
*/
/* [EN] The 200 here is the initial delay before a held scroll key starts repeating. */
/* [RU] 200 здесь — начальная задержка перед началом повтора удерживаемой клавиши прокрутки. */
void idConsoleLocal::Scroll( ) {
	if (lastKeyEvent == -1 || (lastKeyEvent+200) > eventLoop->Milliseconds()) {
		return;
	}
	// console scrolling
	if ( idKeyInput::IsDown( K_PGUP ) ) {
		PageUp();
		nextKeyEvent = CONSOLE_REPEAT;
		return;
	}

	if ( idKeyInput::IsDown( K_PGDN ) ) {
		PageDown();
		nextKeyEvent = CONSOLE_REPEAT;
		return;
	}
}

/*
==============
SetDisplayFraction

Causes the console to start opening the desired amount.
==============
*/
/*
====================
[EN] SetDisplayFraction: sets the target (final) fraction of the screen the console
     should open to and remembers the current frame time so UpdateDisplayFraction()
     can animate from the current position.
[RU] SetDisplayFraction: задаёт целевую долю экрана, которую должна открыть консоль, и
     запоминает время кадра, чтобы UpdateDisplayFraction() анимировал переход из текущего положения.
@param frac [EN] Target fraction, 0.0 (hidden) .. 1.0 (full screen). [RU] Целевая доля, 0.0 (скрыта) .. 1.0 (весь экран).
====================
*/
void idConsoleLocal::SetDisplayFraction( float frac ) {
	finalFrac = frac;
	fracTime = com_frameTime;
}

/*
==============
UpdateDisplayFraction

Scrolls the console up or down based on conspeed
==============
*/
/*
====================
[EN] UpdateDisplayFraction: animates the console open/closed. With con_speed <= 0.1
     the console jumps straight to finalFrac. Otherwise displayFrac moves towards
     finalFrac by con_speed * elapsedSeconds, where elapsedSeconds is measured from
     fracTime in milliseconds (com_frameTime - fracTime) * 0.001, and stops exactly at
     the target. fracTime advances only when a move happened.
[RU] UpdateDisplayFraction: анимирует открытие/закрытие консоли. При con_speed <= 0.1
     консоль перескакивает сразу к finalFrac. Иначе displayFrac движется к finalFrac на
     con_speed * прошедшиеСекунды, где секунды считаются от fracTime в миллисекундах
     (com_frameTime - fracTime) * 0.001, и останавливается точно на цели. fracTime
     сдвигается, только когда движение произошло.
====================
*/
void idConsoleLocal::UpdateDisplayFraction( void ) {
	if ( con_speed.GetFloat() <= 0.1f ) {
		fracTime = com_frameTime;
		displayFrac = finalFrac;
		return;
	}

	// scroll towards the destination height
	if ( finalFrac < displayFrac ) {
		displayFrac -= con_speed.GetFloat() * ( com_frameTime - fracTime ) * 0.001f;
		if ( finalFrac > displayFrac ) {
			displayFrac = finalFrac;
		}
		fracTime = com_frameTime;
	} else if ( finalFrac > displayFrac ) {
		displayFrac += con_speed.GetFloat() * ( com_frameTime - fracTime ) * 0.001f;
		if ( finalFrac < displayFrac ) {
			displayFrac = finalFrac;
		}
		fracTime = com_frameTime;
	}
}

/*
==============
ProcessEvent
==============
*/
/*
====================
[EN] ProcessEvent: lets the console intercept input events before the game sees them.
     Returns true when the event was consumed. Logic:
       1. consoleKey is true for key events of the console toggle key (either the
          primary or the alternate key reported by Sys_GetConsoleKey); with
          ID_CONSOLE_LOCK and com_allowConsole == 0 the key only works with Ctrl+Alt held.
       2. Unless forceAccept, a console key press toggles the console (key up is ignored):
          opening clears the input, sets keyCatching, opens to 0.2 with Shift held or
          0.5 normally, and sets ui_chat = true; closing calls Close(), releases the
          mouse cursor and sets ui_chat = false.
       3. If not forced and the console is closed, all other events go to the game (false).
       4. SE_CHAR: typed characters go to consoleField.CharEvent (console keys excluded).
       5. SE_KEY: key-down events call KeyDownEvent(); key-up events are swallowed.
       6. Other event types (mouse, joystick, ...) are not handled by the console.
[RU] ProcessEvent: позволяет консоли перехватывать ввод раньше игры. Возвращает true,
     если событие поглощено. Логика:
       1. consoleKey истинно для событий клавиши-переключателя консоли (основной или
          альтернативной, из Sys_GetConsoleKey); при ID_CONSOLE_LOCK и com_allowConsole == 0
          клавиша работает только с зажатыми Ctrl+Alt.
       2. Если не forceAccept, нажатие клавиши консоли переключает её (отпускание игнорируется):
          открытие очищает ввод, ставит keyCatching, раскрывает на 0.2 при зажатом Shift или
          на 0.5 обычно и ставит ui_chat = true; закрытие вызывает Close(), освобождает
          курсор мыши и ставит ui_chat = false.
       3. Если не форсировано и консоль закрыта, остальные события уходят игре (false).
       4. SE_CHAR: набранные символы идут в consoleField.CharEvent (кроме клавиш консоли).
       5. SE_KEY: нажатия вызывают KeyDownEvent(); отпускания поглощаются.
       6. Остальные типы событий (мышь, джойстик, ...) консоль не обрабатывает.
@param event [EN] System event (key, char, mouse, ...). [RU] Системное событие (клавиша, символ, мышь, ...).
@param forceAccept [EN] True to ignore the toggle logic and feed the event to the console regardless. [RU] true, чтобы игнорировать логику переключения и скормить событие консоли в любом случае.
@return [EN] True if the console handled the event. [RU] true, если консоль обработала событие.
====================
*/
bool	idConsoleLocal::ProcessEvent( const sysEvent_t *event, bool forceAccept ) {
	bool consoleKey;
	// [EN] consoleKey: key-down/up of the console toggle key (~ / ` or the alternate key).
	// [RU] consoleKey: нажатие/отпускание клавиши консоли (~ / ` или альтернативной).
	consoleKey = event->evType == SE_KEY && ( event->evValue == Sys_GetConsoleKey( false ) || event->evValue == Sys_GetConsoleKey( true ) );

#if ID_CONSOLE_LOCK
	// If the console's not already down, and we have it turned off, check for ctrl+alt
	if ( !keyCatching && !com_allowConsole.GetBool() ) {
		if ( !idKeyInput::IsDown( K_CTRL ) || !idKeyInput::IsDown( K_ALT ) ) {
			consoleKey = false;
		}
	}
#endif

	// [EN] The toggle key is consumed even when the console is closed: key up is ignored, key down toggles.
	// [RU] Клавиша-переключатель поглощается даже при закрытой консоли: отпускание игнорируется, нажатие переключает.
	// we always catch the console key event
	if ( !forceAccept && consoleKey ) {
		// ignore up events
		if ( event->evValue2 == 0 ) {
			return true;
		}

		consoleField.ClearAutoComplete();

		// a down event will toggle the destination lines
		if ( keyCatching ) {
			Close();
			Sys_GrabMouseCursor( true );
			cvarSystem->SetCVarBool( "ui_chat", false );
		} else {
			consoleField.Clear();
			keyCatching = true;
			// [EN] Shift opens the console only 20% of the screen instead of 50%.
			// [RU] С зажатым Shift консоль раскрывается только на 20% экрана вместо 50%.
			if ( idKeyInput::IsDown( K_SHIFT ) ) {
				// if the shift key is down, don't open the console as much
				SetDisplayFraction( 0.2f );
			} else {
				SetDisplayFraction( 0.5f );
			}
			cvarSystem->SetCVarBool( "ui_chat", true );
		}
		return true;
	}

	// if we aren't key catching, dump all the other events
	if ( !forceAccept && !keyCatching ) {
		return false;
	}

	// handle key and character events
	if ( event->evType == SE_CHAR ) {
		// never send the console key as a character
		if ( event->evValue != Sys_GetConsoleKey( false ) && event->evValue != Sys_GetConsoleKey( true ) ) {
			consoleField.CharEvent( event->evValue );
		}
		return true;
	}

	if ( event->evType == SE_KEY ) {
		// ignore up key events
		if ( event->evValue2 == 0 ) {
			return true;
		}

		KeyDownEvent( event->evValue );
		return true;
	}

	// we don't handle things like mouse, joystick, and network packets
	return false;
}

/*
==============================================================================

PRINTING

==============================================================================
*/

/*
===============
Linefeed
===============
*/
/*
====================
[EN] Linefeed: finishes the current line by moving to the next one. It first stamps
     the finished line with com_frameTime (times[current % NUM_CON_TIMES]) so the
     transparent overlay knows how long to show it. x is reset to 0; if the view was at
     the bottom (display == current) it follows the new line; current increments; the
     new line's cells are filled with cyan spaces so old text does not flash through.
====================
*/
void idConsoleLocal::Linefeed() {
	int		i;

	// mark time for transparent overlay
	if ( current >= 0 ) {
		times[current % NUM_CON_TIMES] = com_frameTime;
	}

	x = 0;
	if ( display == current ) {
		display++;
	}
	current++;
	for ( i = 0; i < LINE_WIDTH; i++ ) {
		text[(current%TOTAL_LINES)*LINE_WIDTH+i] = (idStr::ColorIndex(C_COLOR_CYAN)<<8) | ' ';
	}
}


/*
================
Print

Handles cursor positioning, line wrapping, etc
================
*/
/*
====================
[EN] Print: writes text into the console buffer. It understands Quake color codes:
     a '^' followed by a color digit changes the current color (C_COLOR_DEFAULT resets
     it to cyan); the two characters of the code are not printed. For ordinary text:
     at the start of a word it measures the word (up to LINE_WIDTH characters) and
     starts a new line if the word would not fit (word wrap); '\n' calls Linefeed();
     '\t' advances with spaces to the next multiple of 4 columns; '\r' returns to
     column 0; other characters are stored as (color << 8) | c and advance x, wrapping
     when x reaches LINE_WIDTH. At the end the current line gets a fresh timestamp so
     the notification overlay keeps it visible.
[RU] Print: пишет текст в буфер консоли. Понимает цветовые коды Quake: '^' с цифрой
     цвета меняет текущий цвет (C_COLOR_DEFAULT возвращает голубой); два символа кода
     не печатаются. Для обычного текста: в начале слова измеряется длина слова (до
     LINE_WIDTH символов), и если слово не помещается, начинается новая строка (перенос
     по словам); '\n' вызывает Linefeed(); '\t' добивает пробелами до следующей кратности
     4 колонкам; '\r' возвращает курсор в колонку 0; остальные символы пишутся как
     (color << 8) | c и сдвигают x, с переносом при достижении LINE_WIDTH. В конце
     текущей строке ставится свежая метка времени, чтобы подсказка держала её на экране.
@param txt [EN] Null-terminated text to print (may contain color codes and newlines). [RU] Текст для печати, завершённый нулём (может содержать цветовые коды и переводы строк).
====================
*/
void idConsoleLocal::Print( const char *txt ) {
	int		y;
	int		c, l;
	int		color;

#ifdef ID_ALLOW_TOOLS
	RadiantPrint( txt );

	if( com_editors & EDITOR_MATERIAL ) {
		MaterialEditorPrintConsole(txt);
	}
#endif

	// [EN] color: current color index; text starts cyan. c: the current character (unsigned byte).
	// [RU] color: текущий индекс цвета; текст начинается голубым. c: текущий символ (беззнаковый байт).
	color = idStr::ColorIndex( C_COLOR_CYAN );

	while ( (c = *(const unsigned char*)txt) != 0 ) {
			// [EN] IsColor: true when txt starts with '^' + digit; skip both characters and switch color.
		// [RU] IsColor: истинно, когда txt начинается с '^' + цифры; пропускаем оба символа и меняем цвет.
		if ( idStr::IsColor( txt ) ) {
			if ( *(txt+1) == C_COLOR_DEFAULT ) {
				color = idStr::ColorIndex( C_COLOR_CYAN );
			} else {
				color = idStr::ColorIndex( *(txt+1) );
			}
			txt += 2;
			continue;
		}

		y = current % TOTAL_LINES;

		// [EN] Word wrap: only checked at the first character of a word (x == 0 or previous cell is a space).
		// [RU] Перенос по словам: проверяется только на первом символе слова (x == 0 или предыдущая ячейка — пробел).
		// if we are about to print a new word, check to see
		// if we should wrap to the new line
		if ( c > ' ' && ( x == 0 || text[y*LINE_WIDTH+x-1] <= ' ' ) ) {
			// count word length
			for (l=0 ; l< LINE_WIDTH ; l++) {
				if ( txt[l] <= ' ') {
					break;
				}
			}

			// [EN] If the word is shorter than a full line and does not fit in the remaining columns -> new line.
			// [RU] Если слово короче всей строки и не помещается в остаток колонок -> новая строка.
			// word wrap
			if (l != LINE_WIDTH && (x + l >= LINE_WIDTH) ) {
				Linefeed();
			}
		}

		txt++;

		switch( c ) {
			case '\n':
				Linefeed ();
				break;
			// [EN] Tab: pad with spaces until the column is a multiple of 4, wrapping if needed.
			// [RU] Табуляция: добиваем пробелами до колонки, кратной 4, при необходимости переносим строку.
			case '\t':
				do {
					text[y*LINE_WIDTH+x] = (color << 8) | ' ';
					x++;
					if ( x >= LINE_WIDTH ) {
						Linefeed();
						x = 0;
					}
				} while ( x & 3 );
				break;
			case '\r':
				x = 0;
				break;
			default:	// display character and advance
				text[y*LINE_WIDTH+x] = (color << 8) | c;
				x++;
				if ( x >= LINE_WIDTH ) {
					Linefeed();
					x = 0;
				}
				break;
		}
	}
	// [EN] Refresh the timestamp of the current line so the transparent overlay keeps showing it.
	// [RU] Обновляем метку времени текущей строки, чтобы прозрачная подсказка продолжала её показывать.
	// mark time for transparent overlay
	if ( current >= 0 ) {
		times[current % NUM_CON_TIMES] = com_frameTime;
	}
}


/*
==============================================================================

	DRAWING

==============================================================================
*/


/*
================
DrawInput

Draw the editline after a ] prompt
================
*/
/*
====================
[EN] DrawInput: draws the input line at the bottom of the console: the red tinted
     rectangle over the part completed by Tab (from autoComplete.length to the end of
     the buffer), the cyan "]" prompt and then the edit field itself with its cursor.
[RU] DrawInput: рисует строку ввода внизу консоли: красноватый прямоугольник поверх
     части, дописанной по Tab (от autoComplete.length до конца буфера), голубое
     приглашение "]" и само поле ввода с курсором.
     y = vislines - 2 * SMALLCHAR_HEIGHT — строка ввода на две текстовые строки выше низа консоли.
====================
*/
void idConsoleLocal::DrawInput() {
	int y, autoCompleteLength;

	y = vislines - ( SMALLCHAR_HEIGHT * 2 );

	// [EN] GetAutoCompleteLength(): length of the typed prefix; the difference with strlen(buffer) is the
	//      auto-completed suffix, highlighted with a translucent dark red rectangle.
	// [RU] GetAutoCompleteLength(): длина набранной части; разница со strlen(buffer) — дописанный
	//      по Tab хвост, который подсвечивается полупрозрачным тёмно-красным прямоугольником.
	if ( consoleField.GetAutoCompleteLength() != 0 ) {
		autoCompleteLength = strlen( consoleField.GetBuffer() ) - consoleField.GetAutoCompleteLength();

		if ( autoCompleteLength > 0 ) {
			renderSystem->SetColor4( .8f, .2f, .2f, .45f );

			renderSystem->DrawStretchPic( 2 * SMALLCHAR_WIDTH + consoleField.GetAutoCompleteLength() * SMALLCHAR_WIDTH,
							y + 2, autoCompleteLength * SMALLCHAR_WIDTH, SMALLCHAR_HEIGHT - 2, 0, 0, 0, 0, whiteShader );

		}
	}

	renderSystem->SetColor( idStr::ColorForIndex( C_COLOR_CYAN ) );

	renderSystem->DrawSmallChar( 1 * SMALLCHAR_WIDTH, y, ']', localConsole.charSetShader );

	consoleField.Draw(2 * SMALLCHAR_WIDTH, y, SCREEN_WIDTH - 3 * SMALLCHAR_WIDTH, true, charSetShader );
}


/*
================
DrawNotify

Draws the last few lines of output transparently over the game top
================
*/
/*
====================
[EN] DrawNotify: draws the last NUM_CON_TIMES lines as a transparent overlay in the top
     left corner. Returns immediately when con_noPrint is set. A line is shown only if
     its stored timestamp is non-zero and younger than con_notifyTime seconds
     (com_frameTime - time <= con_notifyTime * 1000 ms). Spaces are skipped, colors
     are switched as encoded in the cells. Lines are stacked downwards from y = 0.
====================
*/
void idConsoleLocal::DrawNotify() {
	int		x, v;
	short	*text_p;
	int		i;
	int		time;
	int		currentColor;

	if ( con_noPrint.GetBool() ) {
		return;
	}

	currentColor = idStr::ColorIndex( C_COLOR_WHITE );
	renderSystem->SetColor( idStr::ColorForIndex( currentColor ) );

	v = 0;
	for ( i = current-NUM_CON_TIMES+1; i <= current; i++ ) {
		if ( i < 0 ) {
			continue;
		}
		time = times[i % NUM_CON_TIMES];
		if ( time == 0 ) {
			continue;
		}
		time = com_frameTime - time;
		if ( time > con_notifyTime.GetFloat() * 1000 ) {
			continue;
		}
		text_p = text + (i % TOTAL_LINES)*LINE_WIDTH;
		
		for ( x = 0; x < LINE_WIDTH; x++ ) {
			if ( ( text_p[x] & 0xff ) == ' ' ) {
				continue;
			}
			if ( idStr::ColorIndex(text_p[x]>>8) != currentColor ) {
				currentColor = idStr::ColorIndex(text_p[x]>>8);
				renderSystem->SetColor( idStr::ColorForIndex( currentColor ) );
			}
			renderSystem->DrawSmallChar( (x+1)*SMALLCHAR_WIDTH, v, text_p[x] & 0xff, localConsole.charSetShader );
		}

		v += SMALLCHAR_HEIGHT;
	}

	renderSystem->SetColor( colorCyan );
}

/*
================
DrawSolidConsole

Draws the console with the solid background
================
*/
/*
====================
[EN] DrawSolidConsole: draws the solid console panel of height `frac` of the screen.
     Steps: compute the panel height in scanlines (clamped to the screen); draw the
     background (consoleShader cropped to the visible part, or nothing when the panel is
     only a couple of pixels high) and a 2-pixel cyan separator; print the engine version
     at the bottom right; then draw stored lines from the bottom row upwards (newest at
     the bottom, older lines above), skipping cells equal to a space and switching colors
     on demand. When the user scrolled back (display != current) a row of '^' arrows is
     drawn first to signal that newer lines exist below. Finally DrawInput() draws the
     input line.
[RU] DrawSolidConsole: рисует сплошную панель консоли высотой `frac` экрана.
     Шаги: вычисляется высота панели в строках развёртки (с ограничением экраном); рисуется
     фон (consoleShader, обрезанный по видимой части, либо ничего, если панель высотой
     всего пара пикселей) и голубая полоска-разделитель 2 пикселя; внизу справа печатается
     версия движка; затем сохранённые строки рисуются снизу вверх (самая свежая внизу,
     старые выше), ячейки-пробелы пропускаются, цвет меняется по необходимости. Если
     пользователь прокрутил вверх (display != current), сначала рисуется строка стрелок '^',
     показывающая, что ниже есть более новые строки. В конце DrawInput() рисует строку ввода.
@param frac [EN] Visible fraction of the screen, 0.0..1.0. [RU] Видимая доля экрана, 0.0..1.0.
====================
*/
void idConsoleLocal::DrawSolidConsole( float frac ) {
	int				i, x;
	float			y;
	int				rows;
	short			*text_p;
	int				row;
	int				lines;
	int				currentColor;

	// [EN] lines: panel height in scanlines; 0 means the console is effectively closed.
	// [RU] lines: высота панели в строках развёртки; 0 — консоль фактически закрыта.
	lines = idMath::FtoiFast( SCREEN_HEIGHT * frac );
	if ( lines <= 0 ) {
		return;
	}

	if ( lines > SCREEN_HEIGHT ) {
		lines = SCREEN_HEIGHT;
	}

	// [EN] y: bottom edge of the background (2 pixels above the panel bottom to leave room for the cyan bar).
	// [RU] y: нижняя граница фона (на 2 пикселя выше низа панели — место для голубой полоски).
	// draw the background
	y = frac * SCREEN_HEIGHT - 2;
	if ( y < 1.0f ) {
		y = 0.0f;
	} else {
		renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, y, 0, 1.0f - displayFrac, 1, 1, consoleShader );
	}

	renderSystem->SetColor( colorCyan );
	renderSystem->DrawStretchPic( 0, y, SCREEN_WIDTH, 2, 0, 0, 0, 0, whiteShader );
	renderSystem->SetColor( colorWhite );

	// [EN] Version string "ENGINE_VERSION.BUILD_NUMBER" drawn at the bottom-right of the panel.
	// [RU] Строка версии "ENGINE_VERSION.BUILD_NUMBER" рисуется внизу справа на панели.
	// draw the version number

	renderSystem->SetColor( idStr::ColorForIndex( C_COLOR_CYAN ) );

	idStr version = va("%s.%i", ENGINE_VERSION, BUILD_NUMBER);
	i = version.Length();

	for ( x = 0; x < i; x++ ) {
		renderSystem->DrawSmallChar( SCREEN_WIDTH - ( i - x ) * SMALLCHAR_WIDTH, 
			(lines-(SMALLCHAR_HEIGHT+SMALLCHAR_HEIGHT/2)), version[x], localConsole.charSetShader );

	}


	// draw the text
	vislines = lines;
	// [EN] rows: how many text rows fit into the panel; y starts 3 character heights above the bottom
	//      (leaving space for two input rows and the version line).
	// [RU] rows: сколько текстовых строк помещается в панель; y начинается на 3 высоты символа
	//      выше низа (место под две строки ввода и строку версии).
	rows = (lines-SMALLCHAR_WIDTH)/SMALLCHAR_WIDTH;		// rows of text to draw

	y = lines - (SMALLCHAR_HEIGHT*3);

	// draw from the bottom up
	// [EN] Scrolled back: draw '^' every 4 characters and spend one text row on it.
	// [RU] Прокручено вверх: рисуем '^' через каждые 4 символа и тратим на это одну текстовую строку.
	if ( display != current ) {
		// draw arrows to show the buffer is backscrolled
		renderSystem->SetColor( idStr::ColorForIndex( C_COLOR_CYAN ) );
		for ( x = 0; x < LINE_WIDTH; x += 4 ) {
			renderSystem->DrawSmallChar( (x+1)*SMALLCHAR_WIDTH, idMath::FtoiFast( y ), '^', localConsole.charSetShader );
		}
		y -= SMALLCHAR_HEIGHT;
		rows--;
	}
	
	// [EN] Original quirk: `x` is only assigned in the scrolled-back branch above, and LINE_WIDTH (78)
	//      is not a multiple of 4, so after that loop x == 80; when not scrolled back x is read
	//      uninitialized. Thus this row-- almost never fires. Left as in the original source.
	// [RU] Особенность оригинала: `x` присваивается только в ветке прокрутки выше, а LINE_WIDTH (78)
	//      не кратно 4, поэтому после цикла x == 80; без прокрутки x читается неинициализированным.
	//      Поэтому row-- почти никогда не срабатывает. Оставлено как в оригинальных исходниках.
	row = display;

	if ( x == 0 ) {
		row--;
	}

	currentColor = idStr::ColorIndex( C_COLOR_WHITE );
	renderSystem->SetColor( idStr::ColorForIndex( currentColor ) );

	for ( i = 0; i < rows; i++, y -= SMALLCHAR_HEIGHT, row-- ) {
		if ( row < 0 ) {
			break;
		}
		// [EN] Line `row` is older than the ring buffer can hold: it was already overwritten.
		// [RU] Строка `row` старше, чем может хранить кольцевой буфер: она уже затёрта.
		if ( current - row >= TOTAL_LINES ) {
			// past scrollback wrap point
			continue;	
		}

		text_p = text + (row % TOTAL_LINES)*LINE_WIDTH;

		// [EN] Skip space cells; high byte >> 8 is the color index, low byte & 0xff is the character.
		// [RU] Ячейки-пробелы пропускаем; старший байт >> 8 — индекс цвета, младший & 0xff — символ.
		for ( x = 0; x < LINE_WIDTH; x++ ) {
			if ( ( text_p[x] & 0xff ) == ' ' ) {
				continue;
			}

			if ( idStr::ColorIndex(text_p[x]>>8) != currentColor ) {
				currentColor = idStr::ColorIndex(text_p[x]>>8);
				renderSystem->SetColor( idStr::ColorForIndex( currentColor ) );
			}
			renderSystem->DrawSmallChar( (x+1)*SMALLCHAR_WIDTH, idMath::FtoiFast( y ), text_p[x] & 0xff, localConsole.charSetShader );
		}
	}

	// draw the input prompt, user text, and cursor if desired
	DrawInput();

	renderSystem->SetColor( colorCyan );
}


/*
==============
Draw

ForceFullScreen is used by the editor
==============
*/
/*
====================
[EN] Draw: draws the console every frame. Does nothing until LoadGraphics() has found
     the character material. With forceFullScreen (used by the editor/disconnect
     screens) the console is reset and drawn fully open while still catching keys.
     Otherwise it calls Scroll() and UpdateDisplayFraction(); draws either the solid
     panel (forceFullScreen or while displayFrac != 0) or the transparent notification
     lines (when con_noPrint is 0). After that it draws optional debug statistics
     enabled by cvars: com_showFPS, com_showMemoryUsage, com_showAsyncStats and
     com_showSoundDecoders, stacking them downwards using the returned y.
[RU] Draw: рисует консоль каждый кадр. Ничего не делает, пока LoadGraphics() не найдёт
     материал символов. При forceFullScreen (экран редактора/отключения) консоль
     сбрасывается и рисуется полностью открытой, продолжая ловить клавиши. Иначе
     вызываются Scroll() и UpdateDisplayFraction(); рисуется либо сплошная панель
     (forceFullScreen или displayFrac != 0), либо прозрачные строки-подсказки (когда
     con_noPrint == 0). Затем рисуется необязательная отладочная статистика по cvar:
     com_showFPS, com_showMemoryUsage, com_showAsyncStats и com_showSoundDecoders,
     укладывая блоки вниз по возвращаемому y.
@param forceFullScreen [EN] True to force the full-screen solid console (editor/disconnect). [RU] true, чтобы принудительно показать полноэкранную консоль (редактор/отключение).
====================
*/
void	idConsoleLocal::Draw( bool forceFullScreen ) {
	float y = 0.0f;

	// [EN] Materials are not loaded yet (very early startup or no renderer): nothing to draw with.
	// [RU] Материалы ещё не загружены (ранний старт или нет рендера): рисовать нечем.
	if ( !charSetShader ) {
		return;
	}

	// [EN] Forced mode: reset the open fraction to 0 (no animation on exit) but keep catching keys.
	// [RU] Принудительный режим: доля раскрытия сбрасывается в 0 (без анимации при выходе), но клавиши продолжают ловиться.
	if ( forceFullScreen ) {
		// if we are forced full screen because of a disconnect, 
		// we want the console closed when we go back to a session state
		Close();
		// we are however catching keyboard input
		keyCatching = true;
	}

	Scroll();

	UpdateDisplayFraction();

	if ( forceFullScreen ) {
		DrawSolidConsole( 1.0f );
	// [EN] displayFrac != 0: the console is open or animating -> solid panel of that fraction.
	// [RU] displayFrac != 0: консоль открыта или анимируется -> сплошная панель этой высоты.
	} else if ( displayFrac ) {
		DrawSolidConsole( displayFrac );
	} else {
		// only draw the notify lines if the developer cvar is set,
		// or we are a debug build
		if ( !con_noPrint.GetBool() ) {
			DrawNotify();
		}
	}

	if ( com_showFPS.GetBool() ) {
		y = SCR_DrawFPS( 0 );
	}

	if ( com_showMemoryUsage.GetBool() ) {
		y = SCR_DrawMemoryUsage( y );
	}

	if ( com_showAsyncStats.GetBool() ) {
		y = SCR_DrawAsyncStats( y );
	}

	if ( com_showSoundDecoders.GetBool() ) {
		y = SCR_DrawSoundDecoders( y );
	}
}
