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

// [EN] Include guard for the event loop header. / [RU] Защита от повторного включения заголовка цикла событий.
#ifndef __EVENTLOOP_H__
// [EN] Defines the include guard macro. / [RU] Определяет макрос защиты от повторного включения.
#define __EVENTLOOP_H__

/*
===============================================================================

	The event loop receives events from the system and dispatches them to
	the various parts of the engine. The event loop also handles journaling.
	The file system copies .cfg files to the journaled file.

===============================================================================
*/

// [EN] Maximum number of events stored in the pushed-event ring buffer.
// [RU] Максимальное число событий в кольцевом буфере отложенных событий.
const int MAX_PUSHED_EVENTS =	64;

/*
[EN] idEventLoop: receives events from the system and dispatches them to the various parts of the engine; also handles journaling.
[RU] idEventLoop: принимает события от системы и распределяет их по различным частям движка; также отвечает за журналирование.

[EN] The event loop also handles journaling. The file system copies .cfg files to the journaled file.
[RU] Цикл событий также отвечает за журналирование. Файловая система копирует .cfg-файлы в журналируемый файл.
*/
class idEventLoop {
public:
					/*
					===================
					[EN] idEventLoop::idEventLoop: Constructs the event loop with null journal file pointers and zero initial time offset.
					[RU] idEventLoop::idEventLoop: Создаёт цикл событий с нулевыми указателями файлов журнала и нулевым начальным смещением времени.
					===================
					*/
					idEventLoop( void );
					/*
					===================
					[EN] idEventLoop::~idEventLoop: Destructor (empty implementation).
					[RU] idEventLoop::~idEventLoop: Деструктор (пустая реализация).
					===================
					*/
					~idEventLoop( void );

	/*
	===================
	[EN] idEventLoop::Init: Initializes the event loop: stores the initial time offset, processes the startup 'journal' variable, and opens journal files for recording (level 1) or playback (level 2).
	[RU] idEventLoop::Init: Инициализирует цикл событий: запоминает начальное смещение времени, обрабатывает стартовую переменную 'journal' и открывает файлы журнала для записи (уровень 1) или воспроизведения (уровень 2).
	===================
	*/
	void			Init( void );

					// Closes the journal file if needed.
	/*
	===================
	[EN] idEventLoop::Shutdown: Closes the journal file(s) if they are open and resets their pointers.
	[RU] idEventLoop::Shutdown: Закрывает файл(ы) журнала, если они открыты, и сбрасывает указатели на них.
	===================
	*/
	void			Shutdown( void );

					// It is possible to get an event at the beginning of a frame that
					// has a time stamp lower than the last event from the previous frame.
	/*
	===================
	[EN] idEventLoop::GetEvent: Returns the next event: a pushed event if available, otherwise an event from the journal or system. An event at the beginning of a frame may have a timestamp lower than the last event of the previous frame.
	[RU] idEventLoop::GetEvent: Возвращает следующее событие: отложенное событие, если оно есть, иначе событие из журнала или системы. В начале кадра событие может иметь метку времени меньше, чем у последнего события предыдущего кадра.
	@return [EN] Next event. [RU] Следующее событие.
	===================
	*/
	sysEvent_t		GetEvent( void );

					// Dispatches all pending events and returns the current time.
	/*
	===================
	[EN] idEventLoop::RunEventLoop: Dispatches all pending events until none remain. When commandExecution is true, buffered console commands are executed before processing each event.
	[RU] idEventLoop::RunEventLoop: Обрабатывает все ожидающие события, пока они не закончатся. Если commandExecution == true, буферизованные консольные команды выполняются перед обработкой каждого события.
	@param commandExecution [EN] Execute buffered console commands before each event (default true). [RU] Выполнять буферизованные консольные команды перед каждым событием (по умолчанию true).
	@return [EN] Result code; the implementation returns 0 when the event queue is empty. [RU] Код результата; реализация возвращает 0, когда очередь событий пуста.
	===================
	*/
	int				RunEventLoop( bool commandExecution = true );

					// Gets the current time in a way that will be journaled properly,
					// as opposed to Sys_Milliseconds(), which always reads a real timer.
	/*
	===================
	[EN] idEventLoop::Milliseconds: Returns a journal-friendly current time in milliseconds. The current implementation (#if 1) returns Sys_Milliseconds() minus initialTimeOffset.
	[RU] idEventLoop::Milliseconds: Возвращает текущее время в миллисекундах, пригодное для журналирования. Текущая реализация (#if 1) возвращает Sys_Milliseconds() минус initialTimeOffset.
	@return [EN] Current time in milliseconds. [RU] Текущее время в миллисекундах.
	===================
	*/
	int				Milliseconds( void );

					// Returns the journal level, 1 = record, 2 = play back.
	/*
	===================
	[EN] idEventLoop::JournalLevel: Returns the current journal level: 0 = off, 1 = record, 2 = play back.
	[RU] idEventLoop::JournalLevel: Возвращает текущий уровень журналирования: 0 = выкл., 1 = запись, 2 = воспроизведение.
	@return [EN] Journal level value. [RU] Значение уровня журналирования.
	===================
	*/
	int				JournalLevel( void ) const;

					// Journal file.
	// [RU] Файл журнала.
	// [EN] com_journalFile: file used to record/read the main event journal (journal.dat), or NULL when journaling is off.
	// [RU] com_journalFile: файл для записи/чтения основного журнала событий (journal.dat) или NULL, если журналирование выключено.
	idFile *		com_journalFile;
	// [EN] com_journalDataFile: file used for journaled event payload data blocks (journaldata.dat), or NULL when journaling is off.
	// [RU] com_journalDataFile: файл для блоков данных событий журнала (journaldata.dat) или NULL, если журналирование выключено.
	idFile *		com_journalDataFile;

private:
					// all events will have this subtracted from their time
	// [RU] Значение, вычитаемое из времени всех событий.
	// [EN] initialTimeOffset: timestamp captured at Init and subtracted from event times (also used by Milliseconds()).
	// [RU] initialTimeOffset: отметка времени, снятая в Init и вычитаемая из времени событий (также используется в Milliseconds()).
	int				initialTimeOffset;

	// [EN] com_pushedEventsHead: write counter/head index of the pushed-event ring buffer.
	// [RU] com_pushedEventsHead: счётчик записи/индекс головы кольцевого буфера отложенных событий.
	// [EN] com_pushedEventsTail: read counter/tail index of the pushed-event ring buffer.
	// [RU] com_pushedEventsTail: счётчик чтения/индекс хвоста кольцевого буфера отложенных событий.
	int				com_pushedEventsHead, com_pushedEventsTail;
	// [EN] Ring buffer of pushed sysEvent_t entries; indexed with (counter & (MAX_PUSHED_EVENTS - 1)).
	// [RU] Кольцевой буфер отложенных событий sysEvent_t; индексируется как (счётчик & (MAX_PUSHED_EVENTS - 1)).
	sysEvent_t		com_pushedEvents[MAX_PUSHED_EVENTS];

	// [EN] Cvar com_journal: 0 = journaling off, 1 = record, 2 = play back.
	// [RU] Cvar com_journal: 0 = журналирование выключено, 1 = запись, 2 = воспроизведение.
	static idCVar	com_journal;

	/*
	===================
	[EN] idEventLoop::GetRealEvent: Reads the next event from the journal file when playing back (com_journal == 2) or from Sys_GetEvent() otherwise; while recording (com_journal == 1) writes the event and its data payload to the journal files.
	[RU] idEventLoop::GetRealEvent: Читает следующее событие из файла журнала при воспроизведении (com_journal == 2) или из Sys_GetEvent() в остальных случаях; при записи (com_journal == 1) записывает событие и его данные в файлы журнала.
	@return [EN] Event from the system or journal. [RU] Событие из системы или журнала.
	===================
	*/
	sysEvent_t		GetRealEvent( void );
	/*
	===================
	[EN] idEventLoop::ProcessEvent: Dispatches one event: updates key state for SE_KEY, buffers console text for SE_CONSOLE, otherwise forwards it to session->ProcessEvent(), then frees any event payload memory.
	[RU] idEventLoop::ProcessEvent: Обрабатывает одно событие: обновляет состояние клавиш для SE_KEY, буферизует текст консоли для SE_CONSOLE, иначе передаёт событие в session->ProcessEvent(), затем освобождает память данных события.
	@param ev [EN] Event to dispatch (passed by value; its payload is freed). [RU] Событие для обработки (передаётся по значению; его данные освобождаются).
	===================
	*/
	void			ProcessEvent( sysEvent_t ev );
	/*
	===================
	[EN] idEventLoop::PushEvent: Pushes a copy of the pointed event into the ring buffer. On overflow it drops the oldest event, frees its payload, and prints a one-time warning.
	[RU] idEventLoop::PushEvent: Помещает копию события в кольцевой буфер. При переполнении удаляет самое старое событие, освобождает его данные и печатает однократное предупреждение.
	@param event [EN] Pointer to the event to copy into the buffer. [RU] Указатель на событие для копирования в буфер.
	===================
	*/
	void			PushEvent( sysEvent_t *event );
};

// [EN] Global event loop instance pointer (statically initialized to eventLoopLocal).
// [RU] Глобальный указатель на экземпляр цикла событий (статически инициализирован объектом eventLoopLocal).
extern	idEventLoop	*eventLoop;

#endif /* !__EVENTLOOP_H__ */
