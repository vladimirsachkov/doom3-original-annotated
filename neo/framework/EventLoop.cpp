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
===============================================================================

	[EN] File overview: implementation of idEventLoop, the object that pumps
	     operating-system events (keyboard, mouse, console, window messages)
	     into the engine. It can also record every received event into a
	     "journal" file and play them back later (com_journal = 1 records,
	     com_journal = 2 replays). The interface is declared in EventLoop.h.

	[RU] Обзор файла: реализация idEventLoop — объекта, который «прокачивает»
	     события операционной системы (клавиатура, мышь, консоль, сообщения
	     окна) в движок. Он также умеет записывать все полученные события в
	     файл-журнал и воспроизводить их позже (com_journal = 1 — запись,
	     com_journal = 2 — воспроизведение). Интерфейс объявлен в EventLoop.h.

	[EN] Glossary for beginners:
	     - event (sysEvent_t): one small "news item" from the OS (a key was
	       pressed, the window moved, a character was typed, ...);
	     - journal (журнал): a recording of events and file data that can be
	       replayed to reproduce an engine run deterministically;
	     - pushed event: an event created inside the engine itself (for
	       example text sent through the console) and put into a small
	       ring buffer by PushEvent().

	[RU] Словарик для новичка:
	     - событие (sysEvent_t) — одна «новость» от ОС (нажата клавиша,
	       окно сдвинулось, введён символ и т. п.);
	     - журнал (journal) — запись событий и файловых данных, которую можно
	       воспроизвести, чтобы детерминированно повторить работу движка;
	     - отложенное событие (pushed event) — событие, созданное внутри
	       самого движка (например, текст из консоли) и положенное в
	       небольшой кольцевой буфер методом PushEvent().

===============================================================================
*/
#include "../idlib/precompiled.h"
#pragma hdrstop

// [EN] com_journal: startup-only console variable (CVAR_INIT) selecting the journal mode:
// [RU] com_journal: консольная переменная, задаваемая только при запуске (CVAR_INIT), выбирает режим журнала:
// [EN] 0 = normal operation, 1 = record all events to journal.dat, 2 = replay events from journal.dat.
// [RU] 0 — обычная работа, 1 — записывать все события в journal.dat, 2 — воспроизводить события из journal.dat.
idCVar idEventLoop::com_journal( "com_journal", "0", CVAR_INIT|CVAR_SYSTEM, "1 = record journal, 2 = play back journal", 0, 2, idCmdSystem::ArgCompletion_Integer<0,2> );

// [EN] eventLoopLocal: the single global instance of the event loop (static storage; constructed before main starts).
// [RU] eventLoopLocal: единственный глобальный экземпляр цикла событий (статическая память; создаётся до входа в main).
// [EN] eventLoop: public pointer through which the rest of the engine uses that instance.
// [RU] eventLoop: публичный указатель, через который остальной движок обращается к этому экземпляру.
idEventLoop eventLoopLocal;
idEventLoop *eventLoop = &eventLoopLocal;


/*
=================
idEventLoop::idEventLoop
=================
*/
/*
===================
[EN] idEventLoop::idEventLoop: constructor. Starts with no journal file and a zero time offset, so until Init() is called the loop is in normal (non-journaling) mode.
[RU] idEventLoop::idEventLoop: конструктор. Начинает работу без файла журнала и с нулевым смещением времени, поэтому до вызова Init() цикл находится в обычном режиме (без журналирования).
===================
*/
idEventLoop::idEventLoop( void ) {
	// [EN] No journal file is open yet (journaling is off).
	// [RU] Файл журнала ещё не открыт (журналирование выключено).
	com_journalFile = NULL;
	// [EN] No journal data file is open yet (used later by the file system to journal file reads/writes).
	// [RU] Файл данных журнала ещё не открыт (позже файловая система использует его для журналирования чтения/записи файлов).
	com_journalDataFile = NULL;
	// [EN] Time offset subtracted from the raw system clock; Init() stores the start time here.
	// [RU] Смещение времени, вычитаемое из системных часов; Init() записывает сюда время старта.
	initialTimeOffset = 0;
}

/*
=================
idEventLoop::~idEventLoop
=================
*/
/*
===================
[EN] idEventLoop::~idEventLoop: destructor. It does not close journal files itself — the owner must call Shutdown() first (idCommonLocal::Shutdown does this in the normal engine flow).
[RU] idEventLoop::~idEventLoop: деструктор. Сам не закрывает файлы журнала — владелец должен сначала вызвать Shutdown() (в обычном сценарии это делает idCommonLocal::Shutdown).
===================
*/
idEventLoop::~idEventLoop( void ) {
}

/*
=================
idEventLoop::GetRealEvent
=================
*/
/*
===================
[EN] idEventLoop::GetRealEvent: returns the next raw event, either from the operating system (normal/record mode) or from the journal file (replay mode). In record mode every event read from the OS is also written to journal.dat together with its optional payload block (evPtr / evPtrLength). In replay mode the event and its payload are read back from journal.dat; a short read is a fatal error because the journal is expected to be complete.
[RU] idEventLoop::GetRealEvent: возвращает следующее «сырое» событие — либо от операционной системы (обычный режим/запись), либо из файла журнала (режим воспроизведения). В режиме записи каждое событие, прочитанное у ОС, дополнительно пишется в journal.dat вместе с необязательным блоком данных (evPtr / evPtrLength). В режиме воспроизведения событие и его данные читаются обратно из journal.dat; короткое чтение считается фатальной ошибкой, потому что журнал должен быть полным.
@return [EN] The next event. If the event carries a data block (evPtr != NULL), the caller becomes responsible for freeing it with Mem_Free().
        [RU] Следующее событие. Если у события есть блок данных (evPtr != NULL), вызывающий код обязан освободить его через Mem_Free().
===================
*/
sysEvent_t	idEventLoop::GetRealEvent( void ) {
	// [EN] Number of bytes actually read or written; compared with the requested size to detect I/O errors.
	// [RU] Число реально прочитанных или записанных байт; сравнивается с ожидаемым размером для обнаружения ошибок ввода-вывода.
	int			r;
	// [EN] The event being read or produced; returned to the caller at the end.
	// [RU] Событие, которое читается или формируется; в конце возвращается вызывающему коду.
	sysEvent_t	ev;

	// either get an event from the system or the journal file
	// [RU] Берём событие либо у системы, либо из файла журнала.
	// [EN] Replay mode: read the fixed-size event header and then its payload block from journal.dat.
	// [RU] Режим воспроизведения: читаем из journal.dat заголовок события фиксированного размера, а затем его блок данных.
	if ( com_journal.GetInteger() == 2 ) {
		r = com_journalFile->Read( &ev, sizeof(ev) );
		if ( r != sizeof(ev) ) {
			common->FatalError( "Error reading from journal file" );
		}
		// [EN] Payload length was saved with the event; allocate a fresh block and read the payload into it.
		// [RU] Длина блока данных была сохранена вместе с событием; выделяем новый блок и читаем в него данные.
		if ( ev.evPtrLength ) {
			ev.evPtr = Mem_ClearedAlloc( ev.evPtrLength );
			r = com_journalFile->Read( ev.evPtr, ev.evPtrLength );
			if ( r != ev.evPtrLength ) {
				common->FatalError( "Error reading from journal file" );
			}
		}
	// [EN] Normal or record mode: ask the operating system for the next event.
	// [RU] Обычный режим или режим записи: запрашиваем у операционной системы следующее событие.
	} else {
		ev = Sys_GetEvent();

		// write the journal value out if needed
		// [RU] Записываем событие в журнал, если включён режим записи.
		// [EN] Record mode: save the event header and, when present, its payload block to journal.dat.
		// [RU] Режим записи: сохраняем в journal.dat заголовок события и, если он есть, его блок данных.
		if ( com_journal.GetInteger() == 1 ) {
			r = com_journalFile->Write( &ev, sizeof(ev) );
			if ( r != sizeof(ev) ) {
				common->FatalError( "Error writing to journal file" );
			}
			if ( ev.evPtrLength ) {
				r = com_journalFile->Write( ev.evPtr, ev.evPtrLength );
				if ( r != ev.evPtrLength ) {
					common->FatalError( "Error writing to journal file" );
				}
			}
		}
	}

	// [EN] Return the event by value; ownership of ev.evPtr (if non-NULL) is handed to the caller.
	// [RU] Возвращаем событие по значению; владение ev.evPtr (если он не NULL) переходит к вызывающему коду.
	return ev;
}

/*
=================
idEventLoop::PushEvent
=================
*/
/*
===================
[EN] idEventLoop::PushEvent: puts an event into the fixed-size ring buffer of "pushed" events (events generated inside the engine, for example console text). If the buffer is full, the oldest event is dropped (its data block is freed if it had one) and a warning is printed once. A ring buffer means new events overwrite old slots instead of stopping the engine.
[RU] idEventLoop::PushEvent: кладёт событие в кольцевой буфер «отложенных» событий фиксированного размера (события, созданные внутри движка, например текст из консоли). Если буфер переполнен, самое старое событие теряется (его блок данных освобождается, если он был), а предупреждение печатается один раз. Кольцевой буфер означает, что новые события перезаписывают старые ячейки, а не останавливают движок.
@param event [EN] Event to copy into the buffer. The small event structure is copied; ownership of event->evPtr (if non-NULL) is transferred to the queue and the memory is freed by ProcessEvent() later.
       [RU] Событие, копируемое в буфер. Копируется небольшая структура события; владение event->evPtr (если не NULL) переходит к очереди, а память освобождается позже в ProcessEvent().
===================
*/
void idEventLoop::PushEvent( sysEvent_t *event ) {
	// [EN] Pointer to the ring-buffer slot where the new event will be stored.
	// [RU] Указатель на ячейку кольцевого буфера, в которую будет записано новое событие.
	sysEvent_t		*ev;
	// [EN] Static flag so the "overflow" warning is printed only once in a row (and not every frame).
	// [RU] Статический флаг, чтобы предупреждение о переполнении печаталось только один раз подряд, а не каждый кадр.
	static			bool printedWarning;

	// [EN] Pick the next ring slot: MAX_PUSHED_EVENTS is a power of two (64), so "& (N-1)" is a fast modulo N.
	// [RU] Выбираем следующую ячейку кольца: MAX_PUSHED_EVENTS — степень двойки (64), поэтому "& (N-1)" заменяет взятие остатка по модулю N.
	ev = &com_pushedEvents[ com_pushedEventsHead & (MAX_PUSHED_EVENTS-1) ];

	// [EN] Head minus tail is the number of stored events. If it reached the capacity, the buffer is full.
	// [RU] Разница между head и tail — число событий в буфере. Если она достигла ёмкости, буфер переполнен.
	if ( com_pushedEventsHead - com_pushedEventsTail >= MAX_PUSHED_EVENTS ) {

		// don't print the warning constantly, or it can give time for more...
		// [RU] Не печатаем предупреждение постоянно, иначе вывод предупреждений сам может дать время на новые события...
		if ( !printedWarning ) {
			printedWarning = true;
			common->Printf( "WARNING: Com_PushEvent overflow\n" );
		}

		// [EN] The slot about to be overwritten is the oldest event; free its payload if it had one.
		// [RU] Перезаписываемая ячейка принадлежит самому старому событию; освобождаем его блок данных, если он был.
		if ( ev->evPtr ) {
			Mem_Free( ev->evPtr );
		}
		// [EN] Drop the oldest event by moving the tail forward.
		// [RU] Отбрасываем самое старое событие, сдвигая хвост очереди вперёд.
		com_pushedEventsTail++;
	} else {
		// [EN] There is free space again, so the next overflow will print the warning again.
		// [RU] Место снова появилось, поэтому при следующем переполнении предупреждение напечатается снова.
		printedWarning = false;
	}

	// [EN] Copy the event header into the slot and advance the head. The evPtr pointer is copied as-is (ownership moves to the queue).
	// [RU] Копируем структуру события в ячейку и сдвигаем head. Указатель evPtr копируется как есть (владение переходит к очереди).
	*ev = *event;
	com_pushedEventsHead++;
}

/*
=================
idEventLoop::GetEvent
=================
*/
/*
===================
[EN] idEventLoop::GetEvent: returns the next event. Pushed (engine-generated) events are returned first, in FIFO order; when the ring buffer is empty the event is taken from GetRealEvent() (journal or operating system). This is how text sent to the engine console jumps ahead of hardware input.
[RU] idEventLoop::GetEvent: возвращает следующее событие. Сначала отдаются отложенные события, созданные движком (в порядке очереди); когда кольцевой буфер пуст, событие берётся из GetRealEvent() (журнал или операционная система). Так текст, отправленный в консоль движка, проходит раньше аппаратного ввода.
@return [EN] Next event. If evType is SE_NONE, there are no more events right now (RunEventLoop stops).
        [RU] Следующее событие. Если evType равен SE_NONE, событий больше нет (RunEventLoop останавливается).
===================
*/
sysEvent_t idEventLoop::GetEvent( void ) {
	// [EN] There is at least one pushed event: take the one at the tail (oldest) and move the tail.
	// [RU] В очереди есть хотя бы одно отложенное событие: берём самое старое (хвост) и сдвигаем хвост.
	if ( com_pushedEventsHead > com_pushedEventsTail ) {
		com_pushedEventsTail++;
		// [EN] Same power-of-two mask as in PushEvent: converts the counter to a ring-buffer slot index.
		// [RU] Та же маска степени двойки, что и в PushEvent: превращает счётчик в индекс ячейки кольцевого буфера.
		return com_pushedEvents[ (com_pushedEventsTail-1) & (MAX_PUSHED_EVENTS-1) ];
	}
	return GetRealEvent();
}

/*
=================
idEventLoop::ProcessEvent
=================
*/
/*
===================
[EN] idEventLoop::ProcessEvent: dispatches one event to the right receiver. Keyboard events first update the preliminary key state (so key up/down tracking works even if a later subsystem consumes the event). SE_CONSOLE text (typed in an external text console) is buffered as a console command. All other events go to session->ProcessEvent() (menus, game input, etc.). Finally, the optional payload block ev.evPtr is freed.
[RU] idEventLoop::ProcessEvent: передаёт одно событие нужному получателю. Сначала события клавиатуры обновляют предварительное состояние клавиш (чтобы отслеживание нажатий/отпусканий работало, даже если событие потом поглотит подсистема). Текст SE_CONSOLE (введённый во внешней текстовой консоли) помещается в буфер как консольная команда. Все остальные события уходят в session->ProcessEvent() (меню, игровой ввод и т. д.). В конце освобождается необязательный блок данных ev.evPtr.
@param ev [EN] Event to process, passed by value so its fields can be inspected and its payload freed here.
       [RU] Обрабатываемое событие, передано по значению, чтобы можно было прочитать поля и освободить его данные здесь.
===================
*/
void idEventLoop::ProcessEvent( sysEvent_t ev ) {
	// track key up / down states
	// [RU] Отслеживаем состояние нажатых/отпущенных клавиш.
	if ( ev.evType == SE_KEY ) {
		idKeyInput::PreliminaryKeyEvent( ev.evValue, ( ev.evValue2 != 0 ) );
	}

	// [EN] SE_CONSOLE: a line of text came from a text console outside the game window; it is treated like a console command.
	// [RU] SE_CONSOLE: строка текста пришла из текстовой консоли вне окна игры; она обрабатывается как консольная команда.
	if ( ev.evType == SE_CONSOLE ) {
		// from a text console outside the game window
		// [RU] Из текстовой консоли вне окна игры.
		// [EN] CMD_EXEC_APPEND queues the text to be executed later (not immediately), so it is safe to call from the event loop.
		// [RU] CMD_EXEC_APPEND ставит текст в очередь на более позднее выполнение (не немедленно), поэтому вызов безопасен из цикла событий.
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, (char *)ev.evPtr );
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "\n" );
	// [EN] Every other event type is forwarded to the session (front end menus, game, editors).
	// [RU] Все остальные типы событий передаются сессии (меню, игра, редакторы).
	} else {
		session->ProcessEvent( &ev );
	}

	// free any block data
	// [RU] Освобождаем блок данных события, если он есть.
	// [EN] Payload blocks are always allocated with Mem_Alloc/Mem_ClearedAlloc, so they are released with Mem_Free.
	// [RU] Блоки данных всегда выделяются через Mem_Alloc/Mem_ClearedAlloc, поэтому освобождаются через Mem_Free.
	if ( ev.evPtr ) {
		Mem_Free( ev.evPtr );
	}
}

/*
===============
idEventLoop::RunEventLoop
===============
*/
/*
===================
[EN] idEventLoop::RunEventLoop: the inner event pump. It fetches events one by one and processes them until GetEvent() reports SE_NONE (no events left). idCommonLocal::Frame() calls it once per frame. When commandExecution is true, buffered console commands are executed before processing each event, so a command that changes input bindings or state takes effect immediately.
[RU] idEventLoop::RunEventLoop: внутренний «насос» событий. Берёт события по одному и обрабатывает их, пока GetEvent() не вернёт SE_NONE (событий больше нет). idCommonLocal::Frame() вызывает его раз в кадр. Если commandExecution равно true, перед обработкой каждого события выполняются буферизованные консольные команды, поэтому команда, меняющая привязки или состояние ввода, действует немедленно.
@param commandExecution [EN] Execute pending console commands before each event (default true).
                          [RU] Выполнять ожидающие консольные команды перед каждым событием (по умолчанию true).
@return [EN] Always 0 when the event queue has been drained (the second return after the loop is unreachable in the original code).
        [RU] Всегда 0 после опустошения очереди событий (второй return после цикла в оригинальном коде недостижим).
===================
*/
int idEventLoop::RunEventLoop( bool commandExecution ) {
	// [EN] Event fetched on each iteration of the loop.
	// [RU] Событие, получаемое на каждой итерации цикла.
	sysEvent_t	ev;

	while ( 1 ) {

		// [EN] Run queued console commands first; a command may push new events or change the game state.
		// [RU] Сначала выполняем поставленные в очередь консольные команды; команда может добавить новые события или изменить состояние игры.
		if ( commandExecution ) {
			// execute any bound commands before processing another event
			// [RU] Выполняем привязанные команды перед обработкой следующего события.
			cmdSystem->ExecuteCommandBuffer();
		}

		ev = GetEvent();

		// [RU] Если событий больше нет — выходим из цикла.
		// if no more events are available
		if ( ev.evType == SE_NONE ) {
			return 0;
		}
		ProcessEvent( ev );
	}

	// [EN] Unreachable in the original: the only exit from the loop is the "return 0" inside it.
	// [RU] Недостижимая строка в оригинале: единственный выход из цикла — "return 0" внутри него.
	return 0;	// never reached
}

/*
=============
idEventLoop::Init
=============
*/
/*
===================
[EN] idEventLoop::Init: prepares the event loop at engine startup. Stores the current system time in initialTimeOffset (so Milliseconds() starts from 0) and opens the journal files when com_journal is 1 (record: journal.dat + journaldata.dat are opened for writing) or 2 (replay: opened for reading). If the files cannot be opened, journaling is switched off (com_journal = 0) and a message is printed. Note: the StartupVariable("journal") call scans startup "set journal ..." commands; the actual cvar in this release is named com_journal, so this call is a legacy quirk kept as-is.
[RU] idEventLoop::Init: подготавливает цикл событий при старте движка. Запоминает текущее системное время в initialTimeOffset (чтобы Milliseconds() начинался с 0) и открывает файлы журнала, когда com_journal равен 1 (запись: journal.dat и journaldata.dat открываются на запись) или 2 (воспроизведение: открываются на чтение). Если файлы открыть не удалось, журналирование выключается (com_journal = 0) и печатается сообщение. Примечание: вызов StartupVariable("journal") ищет стартовые команды "set journal ..."; в этом релизе сама переменная называется com_journal, так что вызов выглядит как унаследованная странность оригинала и оставлен без изменений.
===================
*/
void idEventLoop::Init( void ) {

	// [EN] Remember the start time; Milliseconds() subtracts it so game time begins near zero.
	// [RU] Запоминаем время старта; Milliseconds() вычитает его, чтобы игровое время начиналось почти с нуля.
	initialTimeOffset = Sys_Milliseconds();

	// [EN] Legacy call: scans command-line "set journal ..." entries (see the function note above).
	// [RU] Унаследованный вызов: ищет в командной строке команды "set journal ..." (см. примечание к функции выше).
	common->StartupVariable( "journal", false );

	// [EN] Start recording: create both journal files in the game directory (path is resolved by the file system).
	// [RU] Начинаем запись: создаём оба файла журнала в игровом каталоге (путь разрешает файловая система).
	if ( com_journal.GetInteger() == 1 ) {
		common->Printf( "Journaling events\n" );
		com_journalFile = fileSystem->OpenFileWrite( "journal.dat" );
		com_journalDataFile = fileSystem->OpenFileWrite( "journaldata.dat" );
	// [EN] Start replaying: open previously recorded journal files for reading.
	// [RU] Начинаем воспроизведение: открываем ранее записанные файлы журнала на чтение.
	} else if ( com_journal.GetInteger() == 2 ) {
		common->Printf( "Replaying journaled events\n" );
		com_journalFile = fileSystem->OpenFileRead( "journal.dat" );
		com_journalDataFile = fileSystem->OpenFileRead( "journaldata.dat" );
	}

	// [EN] Either journaling was off (0) or opening failed. In both cases turn journaling off and clear the pointers.
	// [RU] Либо журналирование выключено (0), либо открыть файлы не удалось. В обоих случаях выключаем журналирование и обнуляем указатели.
	if ( !com_journalFile || !com_journalDataFile ) {
		com_journal.SetInteger( 0 );
		com_journalFile = 0;
		com_journalDataFile = 0;
		common->Printf( "Couldn't open journal files\n" );
	}
}

/*
=============
idEventLoop::Shutdown
=============
*/
/*
===================
[EN] idEventLoop::Shutdown: closes the journal files if they are open and clears the pointers. Safe to call when journaling was never enabled (all pointers are NULL).
[RU] idEventLoop::Shutdown: закрывает файлы журнала, если они открыты, и обнуляет указатели. Безопасно вызывать, даже если журналирование не включалось (все указатели NULL).
===================
*/
void idEventLoop::Shutdown( void ) {
	if ( com_journalFile ) {
		fileSystem->CloseFile( com_journalFile );
		com_journalFile = NULL;
	}
	if ( com_journalDataFile ) {
		fileSystem->CloseFile( com_journalDataFile );
		com_journalDataFile = NULL;
	}
}

/*
================
idEventLoop::Milliseconds

Can be used for profiling, but will be journaled accurately
================
*/
/*
===================
[EN] idEventLoop::Milliseconds: returns the current time in milliseconds counted from Init(). The original comment says the time is "journaled accurately", but in this release the active #if 1 branch simply returns Sys_Milliseconds() minus initialTimeOffset and does not consult the journal. The disabled #else branch shows the old journal-aware idea (it calls Com_GetRealEvent/Com_PushEvent, old global-function names). We describe the code as is and do not change it.
[RU] idEventLoop::Milliseconds: возвращает текущее время в миллисекундах, отсчитанное от Init(). Оригинальный комментарий говорит, что время «точно журналируется», но в этом релизе активная ветка #if 1 просто возвращает Sys_Milliseconds() минус initialTimeOffset и к журналу не обращается. Отключённая ветка #else показывает старую идею с учётом журнала (там вызываются Com_GetRealEvent/Com_PushEvent — старые имена глобальных функций). Описываем код как есть и не меняем его.
@return [EN] Milliseconds elapsed since Init().
        [RU] Миллисекунды, прошедшие с момента Init().
===================
*/
int idEventLoop::Milliseconds( void ) {
#if 1	// FIXME!
	return Sys_Milliseconds() - initialTimeOffset;
#else
	sysEvent_t	ev;

	// get events and push them until we get a null event with the current time
	// [RU] Берём события и складываем их в очередь, пока не получим пустое событие с текущим временем.
	do {

		ev = Com_GetRealEvent();
		if ( ev.evType != SE_NONE ) {
			Com_PushEvent( &ev );
		}
	} while ( ev.evType != SE_NONE );
	
	return ev.evTime;
#endif
}

/*
================
idEventLoop::JournalLevel
================
*/
/*
===================
[EN] idEventLoop::JournalLevel: returns the current journal mode from com_journal: 0 = off, 1 = recording, 2 = replaying.
[RU] idEventLoop::JournalLevel: возвращает текущий режим журнала из com_journal: 0 — выключен, 1 — запись, 2 — воспроизведение.
@return [EN] com_journal integer value (0, 1 or 2).
        [RU] Целое значение com_journal (0, 1 или 2).
===================
*/
int idEventLoop::JournalLevel( void ) const {
	return com_journal.GetInteger();
}
