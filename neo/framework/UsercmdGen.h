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

// [EN] Include guard for the user command generator header. / [RU] Защита от повторного включения заголовка генератора пользовательских команд.
#ifndef __USERCMDGEN_H__
// [EN] Defines the include guard macro. / [RU] Определяет макрос защиты от повторного включения.
#define __USERCMDGEN_H__

/*
===============================================================================

	Samples a set of user commands from player input.

===============================================================================
*/

/*
[EN] User command generation interface and shared usercmd data types.
[RU] Интерфейс генерации пользовательских команд и общие типы данных usercmd.

[EN] License header above is preserved unchanged.
[RU] Лицензионный заголовок выше сохранён без изменений.

[EN] Samples a set of user commands from player input.
[RU] Формирует набор пользовательских команд из ввода игрока.
*/
// [EN] User command rate in hertz: 60 commands per second. / [RU] Частота пользовательских команд в герцах: 60 команд в секунду.
const int USERCMD_HZ			= 60;			// 60 frames per second
// [EN] Duration of one user command in milliseconds (1000 / USERCMD_HZ). / [RU] Длительность одной пользовательской команды в миллисекундах (1000 / USERCMD_HZ).
const int USERCMD_MSEC			= 1000 / USERCMD_HZ;

// usercmd_t->button bits
// [RU] Биты поля usercmd_t->button.
// [EN] Attack/fire button bit (BIT(0)). / [RU] Бит кнопки атаки/стрельбы (BIT(0)).
const int BUTTON_ATTACK			= BIT(0);
// [EN] Run/speed button bit (BIT(1)). / [RU] Бит кнопки бега/скорости (BIT(1)).
const int BUTTON_RUN			= BIT(1);
// [EN] Zoom button bit (BIT(2)). / [RU] Бит кнопки приближения (zoom, BIT(2)).
const int BUTTON_ZOOM			= BIT(2);
// [EN] Show-scores button bit (BIT(3)). / [RU] Бит кнопки показа счёта (BIT(3)).
const int BUTTON_SCORES			= BIT(3);
// [EN] Mouse-look button bit (BIT(4)). / [RU] Бит кнопки обзора мышью (mlook, BIT(4)).
const int BUTTON_MLOOK			= BIT(4);
// [EN] Extra button bit 5 (BIT(5)). / [RU] Дополнительный бит кнопки 5 (BIT(5)).
const int BUTTON_5				= BIT(5);
// [EN] Extra button bit 6 (BIT(6)). / [RU] Дополнительный бит кнопки 6 (BIT(6)).
const int BUTTON_6				= BIT(6);
// [EN] Extra button bit 7 (BIT(7)). / [RU] Дополнительный бит кнопки 7 (BIT(7)).
const int BUTTON_7				= BIT(7);

// usercmd_t->impulse commands
// [RU] Импульсные команды usercmd_t->impulse.
// [EN] Impulse 0: weapon slot 0 (weap 0). / [RU] Импульс 0: ячейка оружия 0 (weap 0).
const int IMPULSE_0				= 0;			// weap 0
// [EN] Impulse 1: weapon slot 1 (weap 1). / [RU] Импульс 1: ячейка оружия 1 (weap 1).
const int IMPULSE_1				= 1;			// weap 1
// [EN] Impulse 2: weapon slot 2 (weap 2). / [RU] Импульс 2: ячейка оружия 2 (weap 2).
const int IMPULSE_2				= 2;			// weap 2
// [EN] Impulse 3: weapon slot 3 (weap 3). / [RU] Импульс 3: ячейка оружия 3 (weap 3).
const int IMPULSE_3				= 3;			// weap 3
// [EN] Impulse 4: weapon slot 4 (weap 4). / [RU] Импульс 4: ячейка оружия 4 (weap 4).
const int IMPULSE_4				= 4;			// weap 4
// [EN] Impulse 5: weapon slot 5 (weap 5). / [RU] Импульс 5: ячейка оружия 5 (weap 5).
const int IMPULSE_5				= 5;			// weap 5
// [EN] Impulse 6: weapon slot 6 (weap 6). / [RU] Импульс 6: ячейка оружия 6 (weap 6).
const int IMPULSE_6				= 6;			// weap 6
// [EN] Impulse 7: weapon slot 7 (weap 7). / [RU] Импульс 7: ячейка оружия 7 (weap 7).
const int IMPULSE_7				= 7;			// weap 7
// [EN] Impulse 8: weapon slot 8 (weap 8). / [RU] Импульс 8: ячейка оружия 8 (weap 8).
const int IMPULSE_8				= 8;			// weap 8
// [EN] Impulse 9: weapon slot 9 (weap 9). / [RU] Импульс 9: ячейка оружия 9 (weap 9).
const int IMPULSE_9				= 9;			// weap 9
// [EN] Impulse 10: weapon slot 10 (weap 10). / [RU] Импульс 10: ячейка оружия 10 (weap 10).
const int IMPULSE_10			= 10;			// weap 10
// [EN] Impulse 11: weapon slot 11 (weap 11). / [RU] Импульс 11: ячейка оружия 11 (weap 11).
const int IMPULSE_11			= 11;			// weap 11
// [EN] Impulse 12: weapon slot 12 (weap 12). / [RU] Импульс 12: ячейка оружия 12 (weap 12).
const int IMPULSE_12			= 12;			// weap 12
// [EN] Impulse 13: reload weapon. / [RU] Импульс 13: перезарядка оружия.
const int IMPULSE_13			= 13;			// weap reload
// [EN] Impulse 14: next weapon. / [RU] Импульс 14: следующее оружие.
const int IMPULSE_14			= 14;			// weap next
// [EN] Impulse 15: previous weapon. / [RU] Импульс 15: предыдущее оружие.
const int IMPULSE_15			= 15;			// weap prev
// [EN] Impulse 16: unused. / [RU] Импульс 16: не используется.
const int IMPULSE_16			= 16;			// <unused>
// [EN] Impulse 17: ready to play (toggles ui_ready). / [RU] Импульс 17: готовность к игре (переключает ui_ready).
const int IMPULSE_17			= 17;			// ready to play ( toggles ui_ready )
// [EN] Impulse 18: center view. / [RU] Импульс 18: центрирование обзора.
const int IMPULSE_18			= 18;			// center view
// [EN] Impulse 19: show PDA / inventory / map. / [RU] Импульс 19: показать PDA / инвентарь / карту.
const int IMPULSE_19			= 19;			// show PDA/INV/MAP
// [EN] Impulse 20: toggle team (toggles ui_team). / [RU] Импульс 20: переключение команды (переключает ui_team).
const int IMPULSE_20			= 20;			// toggle team ( toggles ui_team )
// [EN] Impulse 21: unused. / [RU] Импульс 21: не используется.
const int IMPULSE_21			= 21;			// <unused>
// [EN] Impulse 22: spectate. / [RU] Импульс 22: режим наблюдателя.
const int IMPULSE_22			= 22;			// spectate
// [EN] Impulse 23: unused. / [RU] Импульс 23: не используется.
const int IMPULSE_23			= 23;			// <unused>
// [EN] Impulse 24: unused. / [RU] Импульс 24: не используется.
const int IMPULSE_24			= 24;			// <unused>
// [EN] Impulse 25: unused. / [RU] Импульс 25: не используется.
const int IMPULSE_25			= 25;			// <unused>
// [EN] Impulse 26: unused. / [RU] Импульс 26: не используется.
const int IMPULSE_26			= 26;			// <unused>
// [EN] Impulse 27: unused. / [RU] Импульс 27: не используется.
const int IMPULSE_27			= 27;			// <unused>
// [EN] Impulse 28: vote yes. / [RU] Импульс 28: голос «за».
const int IMPULSE_28			= 28;			// vote yes
// [EN] Impulse 29: vote no. / [RU] Импульс 29: голос «против».
const int IMPULSE_29			= 29;			// vote no
// [EN] Impulse 40: use vehicle. / [RU] Импульс 40: использовать транспорт.
const int IMPULSE_40			= 40;			// use vehicle

// usercmd_t->flags
// [RU] Флаги usercmd_t->flags.
// [EN] Flag bit toggled every time an impulse command is sent. / [RU] Бит флага, переключаемый при каждой отправке импульсной команды.
const int UCF_IMPULSE_SEQUENCE	= 0x0001;		// toggled every time an impulse command is sent

/*
[EN] usercmd_t: one player command sampled from input and passed to the game simulation (movement, view angles, buttons, impulse and flags).
[RU] usercmd_t: одна пользовательская команда, снятая с ввода и переданная игровой симуляции (движение, углы обзора, кнопки, импульс и флаги).
*/
class usercmd_t {
public:
	// [EN] gameFrame: game frame number this command belongs to. / [RU] gameFrame: номер игрового кадра, к которому относится команда.
	int			gameFrame;						// frame number
	// [EN] gameTime: game time in milliseconds associated with the command. / [RU] gameTime: игровое время в миллисекундах, связанное с командой.
	int			gameTime;						// game time
	// [EN] duplicateCount: number of times this command was duplicated for networking. / [RU] duplicateCount: количество дублирований команды для сетевого обмена.
	int			duplicateCount;					// duplication count for networking
	// [EN] buttons: bitmask of held BUTTON_* button flags. / [RU] buttons: битовая маска удерживаемых кнопок BUTTON_*.
	byte		buttons;						// buttons
	// [EN] forwardmove: signed forward/backward movement input. / [RU] forwardmove: знаковое значение движения вперёд/назад.
	signed char	forwardmove;					// forward/backward movement
	// [EN] rightmove: signed right/left movement input. / [RU] rightmove: знаковое значение движения вправо/влево.
	signed char	rightmove;						// left/right movement
	// [EN] upmove: signed up/down movement input (jump/crouch). / [RU] upmove: знаковое значение движения вверх/вниз (прыжок/приседание).
	signed char	upmove;							// up/down movement
	// [EN] angles[3]: packed view angles (3 shorts) for the command. / [RU] angles[3]: упакованные углы обзора (3 short) для команды.
	short		angles[3];						// view angles
	// [EN] mx: accumulated mouse delta X. / [RU] mx: накопленная дельта мыши по X.
	short		mx;								// mouse delta x
	// [EN] my: accumulated mouse delta Y. / [RU] my: накопленная дельта мыши по Y.
	short		my;								// mouse delta y
	// [EN] impulse: impulse command number (IMPULSE_*). / [RU] impulse: номер импульсной команды (IMPULSE_*).
	signed char impulse;						// impulse command
	// [EN] flags: additional command flags (UCF_*). / [RU] flags: дополнительные флаги команды (UCF_*).
	byte		flags;							// additional flags
	// [EN] sequence: command sequence number, kept for debugging. / [RU] sequence: порядковый номер команды, используемый для отладки.
	int			sequence;						// just for debugging

public:
	/*
	===================
	[EN] usercmd_t::ByteSwap: Byte-swaps multi-byte fields (angles and sequence) between little-endian and host byte order; on big-endian systems this converts the network representation to host order.
	[RU] usercmd_t::ByteSwap: Меняет порядок байт в многобайтовых полях (angles и sequence) между little-endian и порядком хоста; на big-endian системах преобразует сетевое представление в порядок хоста.
	===================
	*/
	void		ByteSwap();						// on big endian systems, byte swap the shorts and ints
	/*
	===================
	[EN] usercmd_t::operator==: Compares gameplay-relevant fields of two commands: buttons, movement, angles, impulse, flags, mx and my; gameFrame, gameTime, duplicateCount and sequence are ignored.
	[RU] usercmd_t::operator==: Сравнивает игровые поля двух команд: buttons, movement, angles, impulse, flags, mx и my; gameFrame, gameTime, duplicateCount и sequence игнорируются.
	@param rhs [EN] Command to compare against. [RU] Команда для сравнения.
	@return [EN] True if all gameplay-relevant fields are equal. [RU] true, если все игровые поля совпадают.
	===================
	*/
	bool		operator==( const usercmd_t &rhs ) const;
};

/*
[EN] inhibit_t: subsystem identifiers used as bit indices for InhibitUsercmd requests.
[RU] inhibit_t: идентификаторы подсистем, используемые как номера битов для запросов InhibitUsercmd.
*/
typedef enum {
	// [EN] INHIBIT_SESSION = 0: inhibit request from the session subsystem (bit 0); set while menus or console block gameplay input. / [RU] INHIBIT_SESSION = 0: запрос блокировки от подсистемы сессии (бит 0); устанавливается, пока меню или консоль блокируют игровой ввод.
	INHIBIT_SESSION = 0,
	// [EN] INHIBIT_ASYNC: inhibit request from the async subsystem (bit 1). / [RU] INHIBIT_ASYNC: запрос блокировки от асинхронной подсистемы (бит 1).
	INHIBIT_ASYNC
} inhibit_t;

// [EN] MAX_BUFFERED_USERCMD: maximum number of buffered user commands stored for tic-indexed retrieval. / [RU] MAX_BUFFERED_USERCMD: максимальное число буферизованных пользовательских команд, хранимых для выборки по номеру тика.
const int MAX_BUFFERED_USERCMD = 64;

/*
[EN] idUsercmdGen: abstract interface to the user command generator that samples input, buffers usercmds per tic and exposes direct input queries.
[RU] idUsercmdGen: абстрактный интерфейс генератора пользовательских команд, который снимает ввод, буферизует usercmd по тикам и предоставляет прямой опрос ввода.
*/
class idUsercmdGen {
public:
	/*
	===================
	[EN] idUsercmdGen::~idUsercmdGen: Virtual destructor (empty inline implementation).
	[RU] idUsercmdGen::~idUsercmdGen: Виртуальный деструктор (пустая встроенная реализация).
	===================
	*/
	virtual				~idUsercmdGen( void ) {}

	// Sets up all the cvars and console commands.
	/*
	===================
	[EN] idUsercmdGen::Init: Sets up all the cvars and console commands used by the user command generator.
	[RU] idUsercmdGen::Init: Создаёт все cvar и консольные команды, используемые генератором пользовательских команд.
	===================
	*/
	virtual	void		Init( void ) = 0;

	// Prepares for a new map.
	/*
	===================
	[EN] idUsercmdGen::InitForNewMap: Prepares the generator for a new map: resets flags, impulse, button toggles, buffered commands and view angles.
	[RU] idUsercmdGen::InitForNewMap: Подготавливает генератор к новой карте: сбрасывает флаги, импульс, переключатели кнопок, буфер команд и углы обзора.
	===================
	*/
	virtual void		InitForNewMap( void ) = 0;

	// Shut down.
	/*
	===================
	[EN] idUsercmdGen::Shutdown: Shuts down the user command generator.
	[RU] idUsercmdGen::Shutdown: Завершает работу генератора пользовательских команд.
	===================
	*/
	virtual void		Shutdown( void ) = 0;

	// Clears all key states and face straight.
	/*
	===================
	[EN] idUsercmdGen::Clear: Clears all sampled key/button states and resets the current user command to a neutral state.
	[RU] idUsercmdGen::Clear: Сбрасывает все состояния клавиш/кнопок и возвращает текущую пользовательскую команду в нейтральное состояние.
	===================
	*/
	virtual	void		Clear( void ) = 0;

	// Clears view angles.
	/*
	===================
	[EN] idUsercmdGen::ClearAngles: Clears the view angles used when building user commands.
	[RU] idUsercmdGen::ClearAngles: Сбрасывает углы обзора, используемые при формировании пользовательских команд.
	===================
	*/
	virtual void		ClearAngles( void ) = 0;

	// When the console is down or the menu is up, only emit default usercmd, so the player isn't moving around.
	// Each subsystem (session and game) may want an inhibit will OR the requests.
	/*
	===================
	[EN] idUsercmdGen::InhibitUsercmd: Enables or disables user command inhibition requested by the given subsystem. While any subsystem inhibits (for example console or menu), only default/neutral commands are emitted so the player does not move; each subsystem's request is combined with a bitwise OR.
	[RU] idUsercmdGen::InhibitUsercmd: Включает или снимает блокировку пользовательских команд, запрошенную указанной подсистемой. Пока хотя бы одна подсистема блокирует ввод (например, консоль или меню), выдаются только стандартные/нейтральные команды, чтобы игрок не двигался; запросы подсистем объединяются побитовым ИЛИ.
	@param subsystem [EN] Subsystem identifier used as bit index in the inhibit mask. [RU] Идентификатор подсистемы, используемый как номер бита в маске блокировки.
	@param inhibit [EN] True to inhibit commands, false to release this subsystem's inhibit. [RU] true — заблокировать команды, false — снять блокировку этой подсистемы.
	===================
	*/
	virtual void		InhibitUsercmd( inhibit_t subsystem, bool inhibit ) = 0;

	// Returns a buffered command for the given game tic.
	/*
	===================
	[EN] idUsercmdGen::TicCmd: Returns the buffered user command corresponding to the given game tic number.
	[RU] idUsercmdGen::TicCmd: Возвращает буферизованную пользовательскую команду, соответствующую заданному номеру игрового тика.
	@param ticNumber [EN] Game tic number to look up. [RU] Номер игрового тика для поиска.
	@return [EN] Buffered user command for the tic. [RU] Буферизованная пользовательская команда для тика.
	===================
	*/
	virtual usercmd_t	TicCmd( int ticNumber ) = 0;

	// Called async at regular intervals.
	/*
	===================
	[EN] idUsercmdGen::UsercmdInterrupt: Called asynchronously at regular intervals (every USERCMD_MSEC) to sample input and generate/buffer new user commands.
	[RU] idUsercmdGen::UsercmdInterrupt: Вызывается асинхронно через регулярные интервалы (каждые USERCMD_MSEC) для снятия ввода и генерации/буферизации новых пользовательских команд.
	===================
	*/
	virtual	void		UsercmdInterrupt( void ) = 0;

	// Set a value that can safely be referenced by UsercmdInterrupt() for each key binding.
	/*
	===================
	[EN] idUsercmdGen::CommandStringUsercmdData: Returns the internal button/action identifier if cmdString is a command string used by the async usercmd generator, otherwise returns 0 (not an async input command).
	[RU] idUsercmdGen::CommandStringUsercmdData: Возвращает внутренний идентификатор кнопки/действия, если cmdString — строка команды, используемая асинхронным генератором usercmd, иначе возвращает 0 (не команда асинхронного ввода).
	@param cmdString [EN] Command string to look up (compared case-insensitively). [RU] Строка команды для поиска (сравнение без учёта регистра).
	@return [EN] Button identifier or 0 if the string is not an async usercmd command. [RU] Идентификатор кнопки или 0, если строка не является командой асинхронного usercmd.
	===================
	*/
	virtual	int			CommandStringUsercmdData( const char *cmdString ) = 0;

	// Returns the number of user commands.
	/*
	===================
	[EN] idUsercmdGen::GetNumUserCommands: Returns the number of entries in the built-in user command name table.
	[RU] idUsercmdGen::GetNumUserCommands: Возвращает количество записей во встроенной таблице имён пользовательских команд.
	@return [EN] Number of user commands. [RU] Количество пользовательских команд.
	===================
	*/
	virtual int			GetNumUserCommands( void ) = 0;

	// Returns the name of a user command via index.
	/*
	===================
	[EN] idUsercmdGen::GetUserCommandName: Returns the name string of the user command at the given index, or an empty string when the index is out of range.
	[RU] idUsercmdGen::GetUserCommandName: Возвращает строку имени пользовательской команды по заданному индексу или пустую строку, если индекс вне диапазона.
	@param index [EN] Zero-based user command index. [RU] Индекс пользовательской команды, начиная с нуля.
	@return [EN] Command name string. [RU] Строка имени команды.
	===================
	*/
	virtual const char *GetUserCommandName( int index ) = 0;

	// Continuously modified, never reset. For full screen guis.
	/*
	===================
	[EN] idUsercmdGen::MouseState: Retrieves the continuously accumulated mouse state for full-screen GUIs; values are modified continuously and never reset.
	[RU] idUsercmdGen::MouseState: Получает непрерывно накапливаемое состояние мыши для полноэкранных GUI; значения изменяются постоянно и никогда не сбрасываются.
	@param x [EN] Output pointer receiving accumulated mouse X coordinate/delta. [RU] Выходной указатель для накопленной координаты/дельты мыши по X.
	@param y [EN] Output pointer receiving accumulated mouse Y coordinate/delta. [RU] Выходной указатель для накопленной координаты/дельты мыши по Y.
	@param button [EN] Output pointer receiving the current mouse button state. [RU] Выходной указатель для текущего состояния кнопки мыши.
	@param down [EN] Output pointer receiving whether the mouse button is held down. [RU] Выходной указатель для признака удержания кнопки мыши.
	===================
	*/
	virtual void		MouseState( int *x, int *y, int *button, bool *down ) = 0;

	// Directly sample a button.
	/*
	===================
	[EN] idUsercmdGen::ButtonState: Directly samples a button state from the user command generator.
	[RU] idUsercmdGen::ButtonState: Напрямую опрашивает состояние кнопки в генераторе пользовательских команд.
	@param key [EN] Button index to sample. [RU] Индекс опрашиваемой кнопки.
	@return [EN] 1 if pressed, 0 if not, -1 if the key index is invalid. [RU] 1 если нажата, 0 если нет, -1 если индекс кнопки недопустим.
	===================
	*/
	virtual int			ButtonState( int key ) = 0;

	// Directly sample a keystate.
	/*
	===================
	[EN] idUsercmdGen::KeyState: Directly samples a key state from the user command generator.
	[RU] idUsercmdGen::KeyState: Напрямую опрашивает состояние клавиши в генераторе пользовательских команд.
	@param key [EN] Key number to sample. [RU] Номер опрашиваемой клавиши.
	@return [EN] 1 if down, 0 if up, -1 if the key number is invalid. [RU] 1 если нажата, 0 если отпущена, -1 если номер клавиши недопустим.
	===================
	*/
	virtual int			KeyState( int key ) = 0;

	// Directly sample a usercmd.
	/*
	===================
	[EN] idUsercmdGen::GetDirectUsercmd: Samples mouse, keyboard and joystick input immediately and returns a freshly built user command without buffering it (duplicateCount is zeroed).
	[RU] idUsercmdGen::GetDirectUsercmd: Немедленно снимает ввод мыши, клавиатуры и джойстика и возвращает только что сформированную пользовательскую команду без буферизации (duplicateCount обнуляется).
	@return [EN] Freshly sampled user command. [RU] Только что снятая пользовательская команда.
	===================
	*/
	virtual usercmd_t	GetDirectUsercmd( void ) = 0;
};

// [EN] Global user command generator instance pointer (statically initialized to a local implementation).
// [RU] Глобальный указатель на экземпляр генератора пользовательских команд (статически инициализирован локальной реализацией).
extern idUsercmdGen	*usercmdGen;

// [EN] End of the user command generator header include guard. / [RU] Конец защиты от повторного включения заголовка генератора пользовательских команд.
#endif /* !__USERCMDGEN_H__ */
