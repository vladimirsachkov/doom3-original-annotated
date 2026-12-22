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

// [EN] Include guard for the console interface header. / [RU] Защита от повторного включения заголовка интерфейса консоли.
#ifndef __CONSOLE_H__
// [EN] Defines the include guard macro. / [RU] Определяет макрос защиты от повторного включения.
#define __CONSOLE_H__

/*
===============================================================================

	The console is strictly for development and advanced users. It should
	never be used to convey actual game information to the user, which should
	always be done through a GUI.

	The force options are for the editor console display window, which
	doesn't respond to pull up / pull down

===============================================================================
*/

/*
[EN] idConsole: abstract interface to the developer console.
[RU] idConsole: абстрактный интерфейс консоли разработчика.

[EN] The console is strictly for development and advanced users. It should never be used to convey actual game information to the user, which should always be done through a GUI.
[RU] Консоль предназначена строго для разработчиков и продвинутых пользователей. Её нельзя использовать для передачи игровой информации пользователю — для этого всегда должно использоваться GUI.

[EN] The force options are for the editor console display window, which doesn't respond to pull up / pull down.
[RU] Параметры force предназначены для окна отображения консоли редактора, которое не реагирует на выдвижение/сворачивание.
*/
class idConsole {
public:
	/*
	===================
	[EN] idConsole::~idConsole: Virtual destructor (empty inline implementation).
	[RU] idConsole::~idConsole: Виртуальный деструктор (пустая встроенная реализация).
	===================
	*/
	virtual			~idConsole( void ) {}

	/*
	===================
	[EN] idConsole::Init: Initializes console state, input field, command history and console commands.
	[RU] idConsole::Init: Инициализирует состояние консоли, поле ввода, историю команд и консольные команды.
	===================
	*/
	virtual void	Init( void ) = 0;
	/*
	===================
	[EN] idConsole::Shutdown: Shuts down the console and removes console commands registered by Init.
	[RU] idConsole::Shutdown: Завершает работу консоли и удаляет консольные команды, зарегистрированные в Init.
	===================
	*/
	virtual void	Shutdown( void ) = 0;

	// can't be combined with Init, because Init happens before renderer is started
	/*
	===================
	[EN] idConsole::LoadGraphics: Loads console graphics resources (fonts/materials) after the renderer and declaration manager are available. Cannot be combined with Init because Init happens before the renderer is started.
	[RU] idConsole::LoadGraphics: Загружает графические ресурсы консоли (шрифты/материалы) после инициализации рендерера и менеджера деклараций. Нельзя объединить с Init, так как Init выполняется до запуска рендерера.
	===================
	*/
	virtual void	LoadGraphics() = 0;

	/*
	===================
	[EN] idConsole::ProcessEvent: Processes a system input event for the console. Returns true if the console consumed the event; when forceAccept is false only key-catching console state handles events, while forceAccept forces handling.
	[RU] idConsole::ProcessEvent: Обрабатывает системное событие ввода для консоли. Возвращает true, если событие поглощено консолью; при forceAccept == false события обрабатываются только когда консоль перехватывает клавиатуру, а forceAccept принудительно включает обработку.
	@param event [EN] System event to process. [RU] Системное событие для обработки.
	@param forceAccept [EN] When true, process the event even if the console is not currently active. [RU] Если true, обрабатывать событие даже если консоль сейчас неактивна.
	@return [EN] True if the console consumed the event. [RU] true, если консоль поглотила событие.
	===================
	*/
	virtual bool	ProcessEvent( const struct sysEvent_s *event, bool forceAccept ) = 0;

	// the system code can release the mouse pointer when the console is active
	/*
	===================
	[EN] idConsole::Active: Returns true while the console is active (key-catching); system code can use this to release the mouse pointer.
	[RU] idConsole::Active: Возвращает true, пока консоль активна (перехватывает клавиатуру); системный код может использовать это для освобождения указателя мыши.
	@return [EN] True if the console is active. [RU] true, если консоль активна.
	===================
	*/
	virtual bool	Active( void ) = 0;

	// clear the timers on any recent prints that are displayed in the notify lines
	/*
	===================
	[EN] idConsole::ClearNotifyLines: Clears timers for recently printed messages shown on the notify lines.
	[RU] idConsole::ClearNotifyLines: Сбрасывает таймеры недавно напечатанных сообщений, показываемых в строках уведомлений.
	===================
	*/
	virtual void	ClearNotifyLines( void ) = 0;

	// some console commands, like timeDemo, will force the console closed before they start
	/*
	===================
	[EN] idConsole::Close: Closes the console immediately, resetting the display fraction and notify lines; used by commands such as timeDemo.
	[RU] idConsole::Close: Немедленно закрывает консоль, сбрасывая долю отображения и строки уведомлений; используется командами вроде timeDemo.
	===================
	*/
	virtual void	Close( void ) = 0;

	/*
	===================
	[EN] idConsole::Draw: Draws the console. When forceFullScreen is true, forces full-screen display and key catching (used by the editor/disconnect display).
	[RU] idConsole::Draw: Рисует консоль. Если forceFullScreen == true, принудительно включает полноэкранное отображение и перехват клавиатуры (используется редактором/экраном разрыва соединения).
	@param forceFullScreen [EN] Force full-screen console rendering. [RU] Принудительно рисовать консоль на весь экран.
	===================
	*/
	virtual void	Draw( bool forceFullScreen ) = 0;
	/*
	===================
	[EN] idConsole::Print: Prints a NUL-terminated text string into the console buffer, handling color codes and line wrapping.
	[RU] idConsole::Print: Выводит NUL-терминированную строку в буфер консоли с обработкой цветовых кодов и переносов строк.
	@param text [EN] NUL-terminated text to print. [RU] NUL-терминированный текст для вывода.
	===================
	*/
	virtual void	Print( const char *text ) = 0;
};

// [EN] Global console instance pointer (statically initialized to an idConsoleLocal object).
// [RU] Глобальный указатель на экземпляр консоли (статически инициализирован объектом idConsoleLocal).
extern idConsole *	console;	// statically initialized to an idConsoleLocal

#endif /* !__CONSOLE_H__ */
