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

#include "Session_local.h"


/*
===============================================================================

	[EN] File overview: the default usercmd generator. Doom 3 samples input at a
	     fixed rate (USERCMD_HZ in UsercmdGen.h) in the asynchronous thread:
	     UsercmdInterrupt() reads keyboard/mouse/joystick, builds one usercmd_t
	     for the next tic and stores it in a 64-entry ring buffer. The game DLL
	     later asks for TicCmd(ticNumber) and applies movement, view angles,
	     buttons and impulses to the player.
	[RU] Обзор файла: стандартный генератор команд игрока (usercmd). Doom 3
	     опрашивает ввод с фиксированной частотой (USERCMD_HZ в UsercmdGen.h) в
	     асинхронном потоке: UsercmdInterrupt() читает клавиатуру/мышь/джойстик,
	     собирает один usercmd_t для следующего тика и кладёт его в кольцевой буфер
	     на 64 записи. Игровая DLL позже берёт TicCmd(номерТика) и применяет
	     движение, углы обзора, кнопки и импульсы к игроку.

	[EN] Glossary:
	       usercmd_t       - one tick of player input: angles, forward/right/up
	                         movement (-127..127), button bitmask, impulse 0..63;
	       tic             - a fixed 1/USERCMD_HZ step; com_ticNumber is the current
	                         tic counter incremented by the async thread;
	       impulse         - a one-shot numbered command (0..63) used to select
	                         weapons, use items, etc.;
	       buttonState[]   - for every UB_* action, how many keys bound to it are
	                         held now (>0 means pressed);
	       inhibit         - temporary ban on producing commands (console/menu open).
	[RU] Словарик:
	       usercmd_t       - один тик ввода игрока: углы, движение вперёд/вбок/вверх
	                         (-127..127), битовая маска кнопок, импульс 0..63;
	       тик             - фиксированный шаг 1/USERCMD_HZ; com_ticNumber — счётчик
	                         текущего тика, который увеличивает асинхронный поток;
	       импульс         - одноразовая номерная команда (0..63): выбор оружия,
	                         использование предметов и т. п.;
	       buttonState[]   - для каждого действия UB_* хранит, сколько привязанных
	                         к нему клавиш сейчас зажато (>0 — нажато);
	       inhibit         - временный запрет на генерацию команд (открыта консоль/меню).

===============================================================================
*/
/*
================
usercmd_t::ByteSwap
================
*/
/*
====================
[EN] usercmd_t::ByteSwap: converts the multi-byte fields (three angles and the
     sequence number) between little-endian network order and the host byte order.
     LittleShort/LittleLong swap bytes only on big-endian machines, so on x86 the
     calls do nothing. Needed when commands travel between different architectures.
[RU] usercmd_t::ByteSwap: переводит многобайтовые поля (три угла и номер sequence)
     между сетевым порядком little-endian и порядком байт машины. LittleShort/LittleLong
     меняют байты местами только на big-endian машинах, поэтому на x86 вызовы ничего
     не делают. Нужно при передаче команд между разными архитектурами.
====================
*/
void usercmd_t::ByteSwap( void ) {
	angles[0] = LittleShort( angles[0] );
	angles[1] = LittleShort( angles[1] );
	angles[2] = LittleShort( angles[2] );
	sequence = LittleLong( sequence );
}

/*
================
usercmd_t::operator==
================
*/
/*
====================
[EN] usercmd_t::operator==: compares two commands by the fields that affect
     gameplay: buttons, forward/right/up movement, three angles, impulse, flags,
     mouse deltas mx/my. Bookkeeping fields (sequence, gameFrame, gameTime,
     duplicateCount) are deliberately ignored, so two commands with the same input
     are considered equal for prediction/duplicate checks.
[RU] usercmd_t::operator==: сравнивает две команды по полям, влияющим на игру:
     кнопки, движение вперёд/вбок/вверх, три угла, импульс, флаги, мышиные дельты
     mx/my. Служебные поля (sequence, gameFrame, gameTime, duplicateCount) намеренно
     игнорируются, поэтому две команды с одинаковым вводом считаются равными для
     проверок предсказания/дубликатов.
@param rhs [EN] Command to compare with. [RU] Команда, с которой сравниваем.
@return [EN] True if all gameplay-relevant fields are equal. [RU] true, если все игровые поля равны.
====================
*/
bool usercmd_t::operator==( const usercmd_t &rhs ) const { 
	return ( buttons == rhs.buttons &&
			forwardmove == rhs.forwardmove &&
			rightmove == rhs.rightmove &&
			upmove == rhs.upmove &&
			angles[0] == rhs.angles[0] &&
			angles[1] == rhs.angles[1] &&
			angles[2] == rhs.angles[2] &&
			impulse == rhs.impulse &&
			flags == rhs.flags &&
			mx == rhs.mx &&
			my == rhs.my );
}


// [EN] KEY_MOVESPEED: movement amount for a fully pressed key (127 = maximum positive
//      value of a signed char, the range used by forwardmove/rightmove/upmove).
// [RU] KEY_MOVESPEED: величина движения при полностью нажатой клавише (127 = максимум
//      знакового char, диапазон полей forwardmove/rightmove/upmove).
const int KEY_MOVESPEED	= 127;

/*
====================
[EN] usercmdButton_t: internal action numbers. The input layer maps key bindings
     ("_forward", "_attack", "_impulse5"...) to these numbers, buttonState[] is
     indexed by them, and CmdButtons() converts them into the BUTTON_* bits of
     usercmd_t. Impulses UB_IMPULSE0..63 are not bits: Key() turns them into the
     numeric cmd.impulse.
[RU] usercmdButton_t: внутренние номера действий. Слой ввода сопоставляет привязки
     клавиш ("_forward", "_attack", "_impulse5"...) с этими номерами, по ним
     индексируется buttonState[], а CmdButtons() переводит их в биты BUTTON_*
     команды usercmd_t. Импульсы UB_IMPULSE0..63 — не биты: Key() превращает их
     в числовое поле cmd.impulse.
====================
*/
typedef enum {
	UB_NONE,

	UB_UP,
	UB_DOWN,
	UB_LEFT,
	UB_RIGHT,
	UB_FORWARD,
	UB_BACK,
	UB_LOOKUP,
	UB_LOOKDOWN,
	UB_STRAFE,
	UB_MOVELEFT,
	UB_MOVERIGHT,

	UB_BUTTON0,
	UB_BUTTON1,
	UB_BUTTON2,
	UB_BUTTON3,
	UB_BUTTON4,
	UB_BUTTON5,
	UB_BUTTON6,
	UB_BUTTON7,

	UB_ATTACK,
	UB_SPEED,
	UB_ZOOM,
	UB_SHOWSCORES,
	UB_MLOOK,

	UB_IMPULSE0,
	UB_IMPULSE1,
	UB_IMPULSE2,
	UB_IMPULSE3,
	UB_IMPULSE4,
	UB_IMPULSE5,
	UB_IMPULSE6,
	UB_IMPULSE7,
	UB_IMPULSE8,
	UB_IMPULSE9,
	UB_IMPULSE10,
	UB_IMPULSE11,
	UB_IMPULSE12,
	UB_IMPULSE13,
	UB_IMPULSE14,
	UB_IMPULSE15,
	UB_IMPULSE16,
	UB_IMPULSE17,
	UB_IMPULSE18,
	UB_IMPULSE19,
	UB_IMPULSE20,
	UB_IMPULSE21,
	UB_IMPULSE22,
	UB_IMPULSE23,
	UB_IMPULSE24,
	UB_IMPULSE25,
	UB_IMPULSE26,
	UB_IMPULSE27,
	UB_IMPULSE28,
	UB_IMPULSE29,
	UB_IMPULSE30,
	UB_IMPULSE31,
	UB_IMPULSE32,
	UB_IMPULSE33,
	UB_IMPULSE34,
	UB_IMPULSE35,
	UB_IMPULSE36,
	UB_IMPULSE37,
	UB_IMPULSE38,
	UB_IMPULSE39,
	UB_IMPULSE40,
	UB_IMPULSE41,
	UB_IMPULSE42,
	UB_IMPULSE43,
	UB_IMPULSE44,
	UB_IMPULSE45,
	UB_IMPULSE46,
	UB_IMPULSE47,
	UB_IMPULSE48,
	UB_IMPULSE49,
	UB_IMPULSE50,
	UB_IMPULSE51,
	UB_IMPULSE52,
	UB_IMPULSE53,
	UB_IMPULSE54,
	UB_IMPULSE55,
	UB_IMPULSE56,
	UB_IMPULSE57,
	UB_IMPULSE58,
	UB_IMPULSE59,
	UB_IMPULSE60,
	UB_IMPULSE61,
	UB_IMPULSE62,
	UB_IMPULSE63,

	UB_MAX_BUTTONS
} usercmdButton_t;

/*
====================
[EN] userCmdString_t: row of the userCmdStrings table - binding command text
     (e.g. "_forward") and the action it means.
[RU] userCmdString_t: строка таблицы userCmdStrings — текст команды привязки
     (например, "_forward") и действие, которое она означает.
====================
*/
typedef struct {
	const char *string;
	usercmdButton_t	button;
} userCmdString_t;

// [EN] userCmdStrings: table that maps binding names used in configs and menus to
//      their usercmdButton_t actions. Terminated by { NULL, UB_NONE }. Anything not
//      found here is treated as a plain console command (see CommandStringUsercmdData).
// [RU] userCmdStrings: таблица, сопоставляющая имена привязок из конфигов и меню с
//      действиями usercmdButton_t. Завершается строкой { NULL, UB_NONE }. Всё, чего
//      здесь нет, считается обычной консольной командой (см. CommandStringUsercmdData).
userCmdString_t	userCmdStrings[] = {
	{ "_moveUp",		UB_UP },
	{ "_moveDown",		UB_DOWN },
	{ "_left",			UB_LEFT },
	{ "_right",			UB_RIGHT },
	{ "_forward",		UB_FORWARD },
	{ "_back",			UB_BACK },
	{ "_lookUp",		UB_LOOKUP },
	{ "_lookDown",		UB_LOOKDOWN },
	{ "_strafe",		UB_STRAFE },
	{ "_moveLeft",		UB_MOVELEFT },
	{ "_moveRight",		UB_MOVERIGHT },

	{ "_attack",		UB_ATTACK },
	{ "_speed",			UB_SPEED },
	{ "_zoom",			UB_ZOOM },
	{ "_showScores",	UB_SHOWSCORES },
	{ "_mlook",			UB_MLOOK },

	{ "_button0",		UB_BUTTON0 },
	{ "_button1",		UB_BUTTON1 },
	{ "_button2",		UB_BUTTON2 },
	{ "_button3",		UB_BUTTON3 },
	{ "_button4",		UB_BUTTON4 },
	{ "_button5",		UB_BUTTON5 },
	{ "_button6",		UB_BUTTON6 },
	{ "_button7",		UB_BUTTON7 },

	{ "_impulse0",		UB_IMPULSE0 },
	{ "_impulse1",		UB_IMPULSE1 },
	{ "_impulse2",		UB_IMPULSE2 },
	{ "_impulse3",		UB_IMPULSE3 },
	{ "_impulse4",		UB_IMPULSE4 },
	{ "_impulse5",		UB_IMPULSE5 },
	{ "_impulse6",		UB_IMPULSE6 },
	{ "_impulse7",		UB_IMPULSE7 },
	{ "_impulse8",		UB_IMPULSE8 },
	{ "_impulse9",		UB_IMPULSE9 },
	{ "_impulse10",		UB_IMPULSE10 },
	{ "_impulse11",		UB_IMPULSE11 },
	{ "_impulse12",		UB_IMPULSE12 },
	{ "_impulse13",		UB_IMPULSE13 },
	{ "_impulse14",		UB_IMPULSE14 },
	{ "_impulse15",		UB_IMPULSE15 },
	{ "_impulse16",		UB_IMPULSE16 },
	{ "_impulse17",		UB_IMPULSE17 },
	{ "_impulse18",		UB_IMPULSE18 },
	{ "_impulse19",		UB_IMPULSE19 },
	{ "_impulse20",		UB_IMPULSE20 },
	{ "_impulse21",		UB_IMPULSE21 },
	{ "_impulse22",		UB_IMPULSE22 },
	{ "_impulse23",		UB_IMPULSE23 },
	{ "_impulse24",		UB_IMPULSE24 },
	{ "_impulse25",		UB_IMPULSE25 },
	{ "_impulse26",		UB_IMPULSE26 },
	{ "_impulse27",		UB_IMPULSE27 },
	{ "_impulse28",		UB_IMPULSE28 },
	{ "_impulse29",		UB_IMPULSE29 },
	{ "_impulse30",		UB_IMPULSE30 },
	{ "_impulse31",		UB_IMPULSE31 },
	{ "_impulse32",		UB_IMPULSE32 },
	{ "_impulse33",		UB_IMPULSE33 },
	{ "_impulse34",		UB_IMPULSE34 },
	{ "_impulse35",		UB_IMPULSE35 },
	{ "_impulse36",		UB_IMPULSE36 },
	{ "_impulse37",		UB_IMPULSE37 },
	{ "_impulse38",		UB_IMPULSE38 },
	{ "_impulse39",		UB_IMPULSE39 },
	{ "_impulse40",		UB_IMPULSE40 },
	{ "_impulse41",		UB_IMPULSE41 },
	{ "_impulse42",		UB_IMPULSE42 },
	{ "_impulse43",		UB_IMPULSE43 },
	{ "_impulse44",		UB_IMPULSE44 },
	{ "_impulse45",		UB_IMPULSE45 },
	{ "_impulse46",		UB_IMPULSE46 },
	{ "_impulse47",		UB_IMPULSE47 },
	{ "_impulse48",		UB_IMPULSE48 },
	{ "_impulse49",		UB_IMPULSE49 },
	{ "_impulse50",		UB_IMPULSE50 },
	{ "_impulse51",		UB_IMPULSE51 },
	{ "_impulse52",		UB_IMPULSE52 },
	{ "_impulse53",		UB_IMPULSE53 },
	{ "_impulse54",		UB_IMPULSE54 },
	{ "_impulse55",		UB_IMPULSE55 },
	{ "_impulse56",		UB_IMPULSE56 },
	{ "_impulse57",		UB_IMPULSE57 },
	{ "_impulse58",		UB_IMPULSE58 },
	{ "_impulse59",		UB_IMPULSE59 },
	{ "_impulse60",		UB_IMPULSE60 },
	{ "_impulse61",		UB_IMPULSE61 },
	{ "_impulse62",		UB_IMPULSE62 },
	{ "_impulse63",		UB_IMPULSE63 },

	{ NULL,				UB_NONE },
};

/*
====================
[EN] buttonState_t: state of a toggle-capable button (run, crouch, zoom).
       on   - current logical state of the button (0 or 1);
       held - true while the key is physically held, used to detect the press edge
              in toggle mode.
[RU] buttonState_t: состояние кнопки с переключаемым режимом (бег, приседание, зум).
       on   - текущее логическое состояние кнопки (0 или 1);
       held - true, пока клавиша физически удерживается; нужно для определения
              момента нажатия в режиме переключения.
====================
*/
 class buttonState_t {
 public:
	// [EN] on: logical button state (1 = active).
	// [RU] on: логическое состояние кнопки (1 = активно).
	int		on;
	// [EN] held: true between press and release in toggle mode (edge detector).
	// [RU] held: true между нажатием и отпусканием в режиме переключения (детектор фронта).
	bool	held;

	// [EN] Constructor: starts released and inactive.
	// [RU] Конструктор: начинает в состоянии «отпущено, неактивно».
			buttonState_t() { Clear(); };
	void	Clear( void );
	void	SetKeyState( int keystate, bool toggle );
};

/*
================
buttonState_t::Clear
================
*/
/*
====================
[EN] buttonState_t::Clear: releases the button and sets its logical state to 0.
[RU] buttonState_t::Clear: отпускает кнопку и сбрасывает логическое состояние в 0.
====================
*/
void buttonState_t::Clear( void ) {
	held = false;
	on = 0;
}

/*
================
buttonState_t::SetKeyState
================
*/
/*
====================
[EN] buttonState_t::SetKeyState: updates the button from the current key state.
     Normal mode (toggle == false): on mirrors the key (pressed = 1) and held is cleared.
     Toggle mode (toggle == true): on flips only on a fresh press (held false -> true),
     so releasing the key does not undo it; a release just clears held.
[RU] buttonState_t::SetKeyState: обновляет кнопку по текущему состоянию клавиши.
     Обычный режим (toggle == false): on повторяет клавишу (нажата = 1), held сбрасывается.
     Режим переключения (toggle == true): on меняется только при новом нажатии
     (held false -> true), поэтому отпускание не отменяет эффект; отпускание лишь сбрасывает held.
@param keystate [EN] 0/1 - is the key currently held. [RU] 0/1 — зажата ли клавиша сейчас.
@param toggle [EN] True for toggle behavior instead of hold-to-act. [RU] true — режим переключения вместо «держать».
====================
*/
void buttonState_t::SetKeyState( int keystate, bool toggle ) {
	if ( !toggle ) {
		held = false;
		on = keystate;
	} else if ( !keystate ) {
		held = false;
	} else if ( !held ) {
		held = true;
		on ^= 1;
	}
}


// [EN] NUM_USER_COMMANDS: number of rows in userCmdStrings (computed as array bytes /
//      element bytes). The terminating { NULL, UB_NONE } row is counted too, as in the
//      original code.
// [RU] NUM_USER_COMMANDS: число строк в userCmdStrings (размер массива / размер элемента).
//      Завершающая строка { NULL, UB_NONE } тоже учитывается, как в оригинале.
const int NUM_USER_COMMANDS = sizeof(userCmdStrings) / sizeof(userCmdString_t);

// [EN] MAX_CHAT_BUFFER: declared in the original but not used in this file.
// [RU] MAX_CHAT_BUFFER: объявлена в оригинале, но в этом файле не используется.
const int MAX_CHAT_BUFFER = 127;

/*
====================
[EN] idUsercmdGenLocal: the default idUsercmdGen implementation. The single object
     is localUsercmdGen, published through the global pointer usercmdGen.
[RU] idUsercmdGenLocal: стандартная реализация idUsercmdGen. Единственный объект —
     localUsercmdGen, доступный через глобальный указатель usercmdGen.
====================
*/
class idUsercmdGenLocal : public idUsercmdGen {
public:
					idUsercmdGenLocal( void );
	
	void			Init( void );

	void			InitForNewMap( void );

	void			Shutdown( void );

	void			Clear( void );

	void			ClearAngles( void );

	usercmd_t		TicCmd( int ticNumber );

	void			InhibitUsercmd( inhibit_t subsystem, bool inhibit );

	void			UsercmdInterrupt( void );

	int				CommandStringUsercmdData( const char *cmdString );

	int				GetNumUserCommands( void );

	const char *	GetUserCommandName( int index );

	void			MouseState( int *x, int *y, int *button, bool *down );

	int				ButtonState( int key );
	int				KeyState( int key );

	usercmd_t		GetDirectUsercmd( void );

private:
	void			MakeCurrent( void );
	void			InitCurrent( void );

	bool			Inhibited( void );
	void			AdjustAngles( void );
	void			KeyMove( void );
	void			JoystickMove( void );
	void			MouseMove( void );
	void			CmdButtons( void );

	void			Mouse( void );
	void			Keyboard( void );
	void			Joystick( void );

	void			Key( int keyNum, bool down );

	// [EN] viewangles: locally accumulated view angles in degrees (pitch, yaw, roll).
	// [RU] viewangles: локально накопленные углы обзора в градусах (pitch, yaw, roll).
	idVec3			viewangles;
	// [EN] flags: UCF_* command flags kept between frames.
	// [RU] flags: флаги команды UCF_*, переносимые между кадрами.
	int				flags;
	// [EN] impulse: pending impulse number 0..63 kept between frames.
	// [RU] impulse: ожидающий номер импульса 0..63, переносимый между кадрами.
	int				impulse;

	// [EN] toggled_crouch: crouch button state (hold or toggle by in_toggleCrouch).
	// [RU] toggled_crouch: состояние приседания (удержание или переключение по in_toggleCrouch).
	buttonState_t	toggled_crouch;
	// [EN] toggled_run: run button state (hold or toggle by in_toggleRun in multiplayer).
	// [RU] toggled_run: состояние бега (удержание или переключение по in_toggleRun в мультиплеере).
	buttonState_t	toggled_run;
	// [EN] toggled_zoom: zoom button state (hold or toggle by in_toggleZoom).
	// [RU] toggled_zoom: состояние зума (удержание или переключение по in_toggleZoom).
	buttonState_t	toggled_zoom;

	// [EN] buttonState: how many keys bound to each UB_* action are currently held (0 = not pressed).
	// [RU] buttonState: сколько привязанных к каждому действию UB_* клавиш зажато (0 = не нажато).
	int				buttonState[UB_MAX_BUTTONS];
	// [EN] keyState: last known up/down state of every raw key, to ignore duplicate events.
	// [RU] keyState: последнее состояние каждой клавиши (нажата/нет) для отсева дублей событий.
	bool			keyState[K_LAST_KEY];

	// [EN] inhibitCommands: bitmask of inhibit_t subsystems; non-zero blocks usercmd generation (console/menu).
	// [RU] inhibitCommands: битовая маска подсистем inhibit_t; не ноль — генерация usercmd заблокирована (консоль/меню).
	int				inhibitCommands;	// true when in console or menu locally
	// [EN] lastCommandTime: timestamp stored in the original; not otherwise used in this file.
	// [RU] lastCommandTime: метка времени из оригинала; больше в этом файле не используется.
	int				lastCommandTime;

	// [EN] initialized: true after Init(); dedicated servers never generate usercmds.
	// [RU] initialized: true после Init(); выделенные серверы не генерируют usercmd.
	bool			initialized;

	// [EN] cmd: the usercmd currently being assembled (angles/moves/buttons/impulse).
	// [RU] cmd: команда usercmd, собираемая в данный момент (углы/движение/кнопки/импульс).
	usercmd_t		cmd;		// the current cmd being built
	// [EN] buffered: ring of finished commands; slot = ticNumber & (MAX_BUFFERED_USERCMD-1).
	// [RU] buffered: кольцо готовых команд; слот = ticNumber & (MAX_BUFFERED_USERCMD-1).
	usercmd_t		buffered[MAX_BUFFERED_USERCMD];

	// [EN] continuousMouseX/Y: total accumulated mouse movement never reset; copied into cmd.mx/cmd.my and exposed to the GUI.
	// [RU] continuousMouseX/Y: накопленное движение мыши без сброса; копируется в cmd.mx/cmd.my и отдаётся GUI.
	int				continuousMouseX, continuousMouseY;	// for gui event generatioin, never zerod
	// [EN] mouseButton: last mouse button key number that changed, for GUI events.
	// [RU] mouseButton: номер последней изменившейся кнопки мыши для событий GUI.
	int				mouseButton;						// for gui event generatioin
	// [EN] mouseDown: true if the last mouse button change was a press.
	// [RU] mouseDown: true, если последнее изменение кнопки мыши — нажатие.
	bool			mouseDown;

	// [EN] mouseDx/mouseDy: mouse movement accumulated since the last MouseMove() call, then zeroed.
	// [RU] mouseDx/mouseDy: движение мыши, накопленное с прошлого MouseMove(), затем обнуляется.
	int				mouseDx, mouseDy;	// added to by mouse events
	// [EN] joystickAxis: axis values from joystick events; Joystick() currently just clears them.
	// [RU] joystickAxis: значения осей джойстика; Joystick() сейчас просто обнуляет их.
	int				joystickAxis[MAX_JOYSTICK_AXIS];	// set by joystick events

	// [EN] in_yawSpeed: cvar "in_yawspeed" (deg/s) - yaw speed for _left/_right keys.
	static idCVar	in_yawSpeed;
	// [EN] in_pitchSpeed: cvar "in_pitchspeed" (deg/s) - pitch speed for _lookUp/_lookDown keys.
	static idCVar	in_pitchSpeed;
	// [EN] in_angleSpeedKey: cvar "in_anglespeedkey" - multiplier for turn speed while the speed key is active.
	static idCVar	in_angleSpeedKey;
	// [EN] in_freeLook: cvar "in_freeLook" - use the mouse to look (inverts the _mlook button).
	static idCVar	in_freeLook;
	// [EN] in_alwaysRun: cvar "in_alwaysRun" - always run (inverts _speed), multiplayer only.
	static idCVar	in_alwaysRun;
	// [EN] in_toggleRun: cvar "in_toggleRun" - _speed toggles run instead of holding, multiplayer only.
	static idCVar	in_toggleRun;
	// [EN] in_toggleCrouch: cvar "in_toggleCrouch" - _moveDown toggles crouch instead of holding.
	static idCVar	in_toggleCrouch;
	// [EN] in_toggleZoom: cvar "in_toggleZoom" - _zoom toggles zoom instead of holding.
	static idCVar	in_toggleZoom;
	// [EN] sensitivity: cvar "sensitivity" - mouse view sensitivity multiplier.
	static idCVar	sensitivity;
	// [EN] m_pitch: cvar "m_pitch" (deg per mouse count) - vertical mouse look scale.
	static idCVar	m_pitch;
	// [EN] m_yaw: cvar "m_yaw" (deg per mouse count) - horizontal mouse turn scale.
	static idCVar	m_yaw;
	// [EN] m_strafeScale: cvar "m_strafeScale" - converts smoothed mouse delta into strafe movement.
	static idCVar	m_strafeScale;
	// [EN] m_smooth: cvar "m_smooth" (1..8) - how many recent mouse samples are averaged for looking.
	static idCVar	m_smooth;
	// [EN] m_strafeSmooth: cvar "m_strafeSmooth" (1..8) - number of averaged samples for strafing.
	static idCVar	m_strafeSmooth;
	// [EN] m_showMouseRate: cvar "m_showMouseRate" - debug print of mouse delta values.
	static idCVar	m_showMouseRate;
};

idCVar idUsercmdGenLocal::in_yawSpeed( "in_yawspeed", "140", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_FLOAT, "yaw change speed when holding down _left or _right button" );
idCVar idUsercmdGenLocal::in_pitchSpeed( "in_pitchspeed", "140", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_FLOAT, "pitch change speed when holding down look _lookUp or _lookDown button" );
idCVar idUsercmdGenLocal::in_angleSpeedKey( "in_anglespeedkey", "1.5", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_FLOAT, "angle change scale when holding down _speed button" );
idCVar idUsercmdGenLocal::in_freeLook( "in_freeLook", "1", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_BOOL, "look around with mouse (reverse _mlook button)" );
idCVar idUsercmdGenLocal::in_alwaysRun( "in_alwaysRun", "0", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_BOOL, "always run (reverse _speed button) - only in MP" );
idCVar idUsercmdGenLocal::in_toggleRun( "in_toggleRun", "0", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_BOOL, "pressing _speed button toggles run on/off - only in MP" );
idCVar idUsercmdGenLocal::in_toggleCrouch( "in_toggleCrouch", "0", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_BOOL, "pressing _movedown button toggles player crouching/standing" );
idCVar idUsercmdGenLocal::in_toggleZoom( "in_toggleZoom", "0", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_BOOL, "pressing _zoom button toggles zoom on/off" );
idCVar idUsercmdGenLocal::sensitivity( "sensitivity", "5", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_FLOAT, "mouse view sensitivity" );
idCVar idUsercmdGenLocal::m_pitch( "m_pitch", "0.022", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_FLOAT, "mouse pitch scale" );
idCVar idUsercmdGenLocal::m_yaw( "m_yaw", "0.022", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_FLOAT, "mouse yaw scale" );
idCVar idUsercmdGenLocal::m_strafeScale( "m_strafeScale", "6.25", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_FLOAT, "mouse strafe movement scale" );
idCVar idUsercmdGenLocal::m_smooth( "m_smooth", "1", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_INTEGER, "number of samples blended for mouse viewing", 1, 8, idCmdSystem::ArgCompletion_Integer<1,8> );
idCVar idUsercmdGenLocal::m_strafeSmooth( "m_strafeSmooth", "4", CVAR_SYSTEM | CVAR_ARCHIVE | CVAR_INTEGER, "number of samples blended for mouse moving", 1, 8, idCmdSystem::ArgCompletion_Integer<1,8> );
idCVar idUsercmdGenLocal::m_showMouseRate( "m_showMouseRate", "0", CVAR_SYSTEM | CVAR_BOOL, "shows mouse movement" );

static idUsercmdGenLocal localUsercmdGen;
idUsercmdGen	*usercmdGen = &localUsercmdGen;
// [EN] localUsercmdGen: the single generator object; usercmdGen: the global pointer
//      declared in UsercmdGen.h. cvars below belong to idUsercmdGenLocal.
// [RU] localUsercmdGen: единственный объект генератора; usercmdGen: глобальный указатель
//      из UsercmdGen.h. Cvar ниже принадлежат idUsercmdGenLocal.

/*
================
idUsercmdGenLocal::idUsercmdGenLocal
================
*/
/*
====================
[EN] idUsercmdGenLocal: constructor. Zeroes timers/flags/impulse, clears the toggle
     buttons (run starts active if in_alwaysRun is set), zeroes view angles and input
     states via ClearAngles() and Clear().
[RU] idUsercmdGenLocal: конструктор. Обнуляет таймеры/флаги/импульс, сбрасывает
     переключаемые кнопки (бег включается сразу, если задан in_alwaysRun), обнуляет
     углы обзора и состояния ввода через ClearAngles() и Clear().
====================
*/
idUsercmdGenLocal::idUsercmdGenLocal( void ) {
	lastCommandTime = 0;
	initialized = false;

	flags = 0;
	impulse = 0;

	toggled_crouch.Clear();
	toggled_run.Clear();
	toggled_zoom.Clear();
	toggled_run.on = in_alwaysRun.GetBool();

	ClearAngles();
	Clear();
}

/*
================
idUsercmdGenLocal::InhibitUsercmd
================
*/
/*
====================
[EN] InhibitUsercmd: temporarily blocks or unblocks usercmd generation for one
     subsystem (console, menu, ...). Each subsystem owns one bit (1 << subsystem)
     in inhibitCommands; While any bit is set, MakeCurrent() skips input processing
     and Key() ignores impulses.
[RU] InhibitUsercmd: временно блокирует или разблокирует генерацию usercmd для одной
     подсистемы (консоль, меню, ...). Каждая подсистема владеет одним битом
     (1 << subsystem) в inhibitCommands; пока стоит любой бит, MakeCurrent() пропускает
     обработку ввода, а Key() игнорирует импульсы.
@param subsystem [EN] Subsystem identifier (inhibit_t index). [RU] Идентификатор подсистемы (индекс inhibit_t).
@param inhibit [EN] True to block, false to unblock. [RU] true — заблокировать, false — разблокировать.
====================
*/
void idUsercmdGenLocal::InhibitUsercmd( inhibit_t subsystem, bool inhibit ) {
	if ( inhibit ) {
		inhibitCommands |= 1 << subsystem;
	} else {
		inhibitCommands &= ( 0xffffffff ^ ( 1 << subsystem ) );
	}
}

/*
===============
idUsercmdGenLocal::ButtonState

Returns (the fraction of the frame) that the key was down
===============
*/
/*
====================
[EN] ButtonState: returns 1 if the UB_* action is currently pressed (at least one
     key bound to it is down), 0 if not, and -1 for an out-of-range action number.
     (The old comment mentions "fraction of the frame", but the code returns 0/1.)
[RU] ButtonState: возвращает 1, если действие UB_* сейчас нажато (зажата хотя бы одна
     привязанная клавиша), 0 — если нет, и -1 для номера вне диапазона.
     (Старый комментарий говорит о «доле кадра», но код возвращает 0/1.)
@param key [EN] UB_* action number. [RU] Номер действия UB_*.
@return [EN] 1 pressed, 0 released, -1 invalid. [RU] 1 нажато, 0 отпущено, -1 неверный номер.
====================
*/
int	idUsercmdGenLocal::ButtonState( int key ) {
	if ( key<0 || key>=UB_MAX_BUTTONS ) {
		return -1;
	}
	return ( buttonState[key] > 0 ) ? 1 : 0;
}

/*
===============
idUsercmdGenLocal::KeyState

Returns (the fraction of the frame) that the key was down
bk20060111
===============
*/
/*
====================
[EN] KeyState: returns 1 if the raw key number is currently held, 0 if not, and -1
     when the key number is outside 0..K_LAST_KEY-1.
[RU] KeyState: возвращает 1, если сырая клавиша с этим номером удерживается, 0 — если
     нет, и -1, если номер вне 0..K_LAST_KEY-1.
@param key [EN] Key number (K_* or character). [RU] Номер клавиши (K_* или символ).
@return [EN] 1 down, 0 up, -1 invalid. [RU] 1 нажата, 0 отпущена, -1 неверный номер.
====================
*/
int	idUsercmdGenLocal::KeyState( int key ) {
	if ( key<0 || key>=K_LAST_KEY ) {
		return -1;
	}
	return ( keyState[key] ) ? 1 : 0;
}


//=====================================================================


/*
================
idUsercmdGenLocal::GetNumUserCommands
================
*/
/*
====================
[EN] GetNumUserCommands: returns NUM_USER_COMMANDS, the number of rows in userCmdStrings
     (including the terminating NULL row, as in the original).
[RU] GetNumUserCommands: возвращает NUM_USER_COMMANDS — число строк в userCmdStrings
     (включая завершающую NULL-строку, как в оригинале).
@return [EN] Number of table rows. [RU] Количество строк таблицы.
====================
*/
int idUsercmdGenLocal::GetNumUserCommands( void ) {
	return NUM_USER_COMMANDS;
}

/*
====================
[EN] Note: the banner above this function repeats the previous function's name
     ("GetNumUserCommands") - a copy-paste slip in the original source; the function
     below is GetUserCommandName.
[RU] Примечание: баннер над этой функцией повторяет имя предыдущей функции
     ("GetNumUserCommands") — опечатка копированием в оригинале; ниже находится
     GetUserCommandName.
====================
*/
/*
================
idUsercmdGenLocal::GetNumUserCommands
================
*/
/*
====================
[EN] GetUserCommandName: returns the binding command string (e.g. "_forward") stored
     at the given table row, or "" when index is out of range.
[RU] GetUserCommandName: возвращает строку команды привязки (например, "_forward")
     из указанной строки таблицы или "", если индекс вне диапазона.
@param index [EN] Row index 0..NUM_USER_COMMANDS-1. [RU] Индекс строки 0..NUM_USER_COMMANDS-1.
@return [EN] Command string or "". [RU] Строка команды или "".
====================
*/
const char *idUsercmdGenLocal::GetUserCommandName( int index ) {
	if (index >= 0 && index < NUM_USER_COMMANDS) {
		return userCmdStrings[index].string;
	}
	return "";
}

/*
================
idUsercmdGenLocal::Inhibited

is user cmd generation inhibited
================
*/
/*
====================
[EN] Inhibited: returns true when at least one subsystem has inhibited usercmds
     (inhibitCommands != 0).
[RU] Inhibited: возвращает true, когда хотя бы одна подсистема запретила генерацию
     usercmd (inhibitCommands != 0).
@return [EN] True if command generation is paused. [RU] true, если генерация команд приостановлена.
====================
*/
bool idUsercmdGenLocal::Inhibited( void ) {
	return ( inhibitCommands != 0);
}

/*
================
idUsercmdGenLocal::AdjustAngles

Moves the local angle positions
================
*/
/*
====================
[EN] AdjustAngles: turns the view with the keyboard. speed is the duration of one
     usercmd tick in seconds (M_MS2SEC * USERCMD_MSEC = 16 ms * 0.001); while the run
     state is active it is multiplied by in_angleSpeedKey (1.5). Run is active when
     toggled_run.on differs (XOR) from "in_alwaysRun && async network is active".
     When not strafing, _left/_right change YAW (+left, -right) and _lookUp/_lookDown
     change PITCH (-up, +down, because positive pitch looks down in idAngles).
====================
*/
void idUsercmdGenLocal::AdjustAngles( void ) {
	float	speed;
	
	// [EN] speed: seconds per tic (0.016 s), scaled by in_angleSpeedKey while running.
	// [RU] speed: секунд на тик (0.016 с), умноженное на in_angleSpeedKey при беге.
	if ( toggled_run.on ^ ( in_alwaysRun.GetBool() && idAsyncNetwork::IsActive() ) ) {
		speed = idMath::M_MS2SEC * USERCMD_MSEC * in_angleSpeedKey.GetFloat();
	} else {
		speed = idMath::M_MS2SEC * USERCMD_MSEC;
	}

	if ( !ButtonState( UB_STRAFE ) ) {
		viewangles[YAW] -= speed * in_yawSpeed.GetFloat() * ButtonState( UB_RIGHT );
		viewangles[YAW] += speed * in_yawSpeed.GetFloat() * ButtonState( UB_LEFT );
	}

	viewangles[PITCH] -= speed * in_pitchSpeed.GetFloat() * ButtonState( UB_LOOKUP );
	viewangles[PITCH] += speed * in_pitchSpeed.GetFloat() * ButtonState( UB_LOOKDOWN );
}

/*
================
idUsercmdGenLocal::KeyMove

Sets the usercmd_t based on key states
================
*/
/*
====================
[EN] KeyMove: builds forward/right/up movement values from the held movement keys.
     While _strafe is held, _left/_right become sidestep instead of turning; _moveLeft/
     _moveRight always sidestep. up is negative while crouching (toggled_crouch.on) and
     positive with _moveUp. Each value is KEY_MOVESPEED (127) per pressed action and is
     clamped by ClampChar to the signed byte range -127..127.
====================
*/
void idUsercmdGenLocal::KeyMove( void ) {
	int		forward, side, up;

	// [EN] forward/side/up: raw movement in "key units"; later clamped into the command.
	// [RU] forward/side/up: «сырое» движение в единицах клавиши; потом обрезается в команду.
	forward = 0;
	side = 0;
	up = 0;
	if ( ButtonState( UB_STRAFE ) ) {
		side += KEY_MOVESPEED * ButtonState( UB_RIGHT );
		side -= KEY_MOVESPEED * ButtonState( UB_LEFT );
	}

	side += KEY_MOVESPEED * ButtonState( UB_MOVERIGHT );
	side -= KEY_MOVESPEED * ButtonState( UB_MOVELEFT );

	up -= KEY_MOVESPEED * toggled_crouch.on;
	up += KEY_MOVESPEED * ButtonState( UB_UP );

	forward += KEY_MOVESPEED * ButtonState( UB_FORWARD );
	forward -= KEY_MOVESPEED * ButtonState( UB_BACK );

	cmd.forwardmove = idMath::ClampChar( forward );
	cmd.rightmove = idMath::ClampChar( side );
	cmd.upmove = idMath::ClampChar( up );
}

/*
=================
idUsercmdGenLocal::MouseMove
=================
*/
/*
====================
[EN] MouseMove: converts accumulated mouse deltas (mouseDx/mouseDy) into view angles
     or movement. Recent deltas are kept in a static 8-slot history and averaged over
     m_smooth samples for looking and m_strafeSmooth samples for strafing. Deltas whose
     average exceeds 1000 counts are discarded as "ridiculous", then both averages are
     multiplied by sensitivity. mouseDx/mouseDy are zeroed afterwards.
     Modes:
       - strafe held, or mouse look is not active (_mlook off): the strafe averages
         (scaled by m_strafeScale, limited to vector length 127) become rightmove /
         forwardmove movement instead of turning;
       - otherwise horizontal movement turns the view: YAW -= m_yaw * mx (mouse right
         turns right) and, if BUTTON_MLOOK is set, vertical movement looks up/down:
         PITCH += m_pitch * my (positive pitch = look down).
     Without a mouse-look button, vertical mouse movement moves forward/back.
====================
*/
void idUsercmdGenLocal::MouseMove( void ) {
	float		mx, my, strafeMx, strafeMy;
	// [EN] history: last 8 raw mouse deltas (kept across calls); historyCounter: total samples taken (slot = counter & 7).
	// [RU] history: последние 8 сырых дельт мыши (живут между вызовами); historyCounter: всего замеров (слот = counter & 7).
	static int	history[8][2];
	static int	historyCounter;
	int			i;

	// [EN] Store this frame's delta in the ring, then compute smoothed look averages (m_smooth samples, clamped 1..8).
	// [RU] Кладём дельту кадра в кольцо, затем считаем сглаженные средние для обзора (m_smooth замеров, 1..8).
	history[historyCounter&7][0] = mouseDx;
	history[historyCounter&7][1] = mouseDy;
	
	// allow mouse movement to be smoothed together
	int smooth = m_smooth.GetInteger();
	if ( smooth < 1 ) {
		smooth = 1;
	}
	if ( smooth > 8 ) {
		smooth = 8;
	}
	mx = 0;
	my = 0;
	for ( i = 0 ; i < smooth ; i++ ) {
		mx += history[ ( historyCounter - i + 8 ) & 7 ][0];
		my += history[ ( historyCounter - i + 8 ) & 7 ][1];
	}
	mx /= smooth;
	my /= smooth;

	// [EN] Strafing uses its own smoothing count (m_strafeSmooth) over the same history.
	// [RU] Для стрейфа своё число сглаживания (m_strafeSmooth) по той же истории.
	// use a larger smoothing for strafing
	smooth = m_strafeSmooth.GetInteger();
	if ( smooth < 1 ) {
		smooth = 1;
	}
	if ( smooth > 8 ) {
		smooth = 8;
	}
	strafeMx = 0;
	strafeMy = 0;
	for ( i = 0 ; i < smooth ; i++ ) {
		strafeMx += history[ ( historyCounter - i + 8 ) & 7 ][0];
		strafeMy += history[ ( historyCounter - i + 8 ) & 7 ][1];
	}
	strafeMx /= smooth;
	strafeMy /= smooth;

	historyCounter++;

	// [EN] Guard against bogus huge deltas (driver glitches, window switches): drop the sample.
	// [RU] Защита от абсурдно больших дельт (сбои драйвера, переключение окна): сбрасываем замер.
	if ( idMath::Fabs( mx ) > 1000 || idMath::Fabs( my ) > 1000 ) {
		Sys_DebugPrintf( "idUsercmdGenLocal::MouseMove: Ignoring ridiculous mouse delta.\n" );
		mx = my = 0;
	}

	mx *= sensitivity.GetFloat();
	my *= sensitivity.GetFloat();

	if ( m_showMouseRate.GetBool() ) {
		Sys_DebugPrintf( "[%3i %3i  = %5.1f %5.1f = %5.1f %5.1f] ", mouseDx, mouseDy, mx, my, strafeMx, strafeMy );
	}

	mouseDx = 0;
	mouseDy = 0;

	if ( !strafeMx && !strafeMy ) {
		return;
	}

	// [EN] No mouse look (or strafing): clamp strafe vector length to 127 so diagonal movement is not faster.
	// [RU] Без обзора мышью (или при стрейфе): ограничиваем длину вектора стрейфа 127, чтобы диагональ не была быстрее.
	if ( ButtonState( UB_STRAFE ) || !( cmd.buttons & BUTTON_MLOOK ) ) {
		// add mouse X/Y movement to cmd
		strafeMx *= m_strafeScale.GetFloat();
		strafeMy *= m_strafeScale.GetFloat();
		// clamp as a vector, instead of separate floats
		float len = sqrt( strafeMx * strafeMx + strafeMy * strafeMy );
		if ( len > 127 ) {
			strafeMx = strafeMx * 127 / len;
			strafeMy = strafeMy * 127 / len;
		}
	}

	if ( !ButtonState( UB_STRAFE ) ) {
		viewangles[YAW] -= m_yaw.GetFloat() * mx;
	} else {
		cmd.rightmove = idMath::ClampChar( (int)(cmd.rightmove + strafeMx) );
	}

	if ( !ButtonState( UB_STRAFE ) && ( cmd.buttons & BUTTON_MLOOK ) ) {
		viewangles[PITCH] += m_pitch.GetFloat() * my;
	} else {
		cmd.forwardmove = idMath::ClampChar( (int)(cmd.forwardmove - strafeMy) );
	}
}

/*
=================
idUsercmdGenLocal::JoystickMove
=================
*/
/*
====================
[EN] JoystickMove: applies joystick axes to angles or movement, similar to KeyMove
     and MouseMove. anglespeed is the tick duration scaled by in_angleSpeedKey while
     running. Without _strafe the side/forward axes turn the view (yaw from AXIS_SIDE,
     pitch from AXIS_FORWARD); with _strafe they add to rightmove/forwardmove, and
     AXIS_UP adds to upmove. Note: Joystick() currently zeroes all axes, so this method
     has no visible effect in this source.
====================
*/
void idUsercmdGenLocal::JoystickMove( void ) {
	float	anglespeed;

	if ( toggled_run.on ^ ( in_alwaysRun.GetBool() && idAsyncNetwork::IsActive() ) ) {
		anglespeed = idMath::M_MS2SEC * USERCMD_MSEC * in_angleSpeedKey.GetFloat();
	} else {
		anglespeed = idMath::M_MS2SEC * USERCMD_MSEC;
	}

	if ( !ButtonState( UB_STRAFE ) ) {
		viewangles[YAW] += anglespeed * in_yawSpeed.GetFloat() * joystickAxis[AXIS_SIDE];
		viewangles[PITCH] += anglespeed * in_pitchSpeed.GetFloat() * joystickAxis[AXIS_FORWARD];
	} else {
		cmd.rightmove = idMath::ClampChar( cmd.rightmove + joystickAxis[AXIS_SIDE] );
		cmd.forwardmove = idMath::ClampChar( cmd.forwardmove + joystickAxis[AXIS_FORWARD] );
	}

	cmd.upmove = idMath::ClampChar( cmd.upmove + joystickAxis[AXIS_UP] );
}

/*
==============
idUsercmdGenLocal::CmdButtons
==============
*/
/*
====================
[EN] CmdButtons: fills cmd.buttons for this tick:
       - _button0.._button7 -> bits 0..7 of the button mask;
       - _attack -> BUTTON_ATTACK;
       - run active (same XOR rule as AdjustAngles) -> BUTTON_RUN;
       - toggled_zoom.on -> BUTTON_ZOOM;
       - _showScores or _impulse19 -> BUTTON_SCORES (scoreboard);
       - _mlook XOR in_freeLook -> BUTTON_MLOOK.
     The XOR with in_freeLook inverts the meaning of the mouse-look key.
====================
*/
void idUsercmdGenLocal::CmdButtons( void ) {
	int		i;

	cmd.buttons = 0;

	// figure button bits
	for (i = 0 ; i <= 7 ; i++) {
		if ( ButtonState( (usercmdButton_t)( UB_BUTTON0 + i ) ) ) {
			cmd.buttons |= 1 << i;
		}
	}

	// check the attack button
	if ( ButtonState( UB_ATTACK ) ) {
		cmd.buttons |= BUTTON_ATTACK;
	}

	// check the run button
	if ( toggled_run.on ^ ( in_alwaysRun.GetBool() && idAsyncNetwork::IsActive() ) ) {
		cmd.buttons |= BUTTON_RUN;
	}

	// check the zoom button
	if ( toggled_zoom.on ) {
		cmd.buttons |= BUTTON_ZOOM;
	}

	// check the scoreboard button
	if ( ButtonState( UB_SHOWSCORES ) || ButtonState( UB_IMPULSE19 ) ) {
		// the button is toggled in SP mode as well but without effect
		cmd.buttons |= BUTTON_SCORES;
	}

	// check the mouse look button
	if ( ButtonState( UB_MLOOK ) ^ in_freeLook.GetInteger() ) {
		cmd.buttons |= BUTTON_MLOOK;
	}
}

/*
================
idUsercmdGenLocal::InitCurrent

inits the current command for this frame
================
*/
/*
====================
[EN] InitCurrent: starts a new command for the next tic. Clears the whole cmd
     structure, restores persistent flags and impulse from the previous tic, and sets
     the default button bits that depend only on cvars: run if in_alwaysRun is set
     in an active network game, and mouse look if in_freeLook is set.
====================
*/
void idUsercmdGenLocal::InitCurrent( void ) {
	// [EN] flags/impulse carry over from the previous tick until Key() or MakeCurrent() overwrite them.
	// [RU] flags/impulse переносятся с предыдущего тика, пока Key() или MakeCurrent() их не перезапишут.
	memset( &cmd, 0, sizeof( cmd ) );
	cmd.flags = flags;
	cmd.impulse = impulse;
	cmd.buttons |= ( in_alwaysRun.GetBool() && idAsyncNetwork::IsActive() ) ? BUTTON_RUN : 0;
	cmd.buttons |= in_freeLook.GetBool() ? BUTTON_MLOOK : 0;
}

/*
================
idUsercmdGenLocal::MakeCurrent

creates the current command for this frame
================
*/
/*
====================
[EN] MakeCurrent: assembles the final command for this tic from all input sources.
     If not inhibited: update toggle buttons (crouch on _moveDown, run on _speed in
     multiplayer, zoom on _zoom), adjust angles from the keyboard, fill button bits,
     apply keyboard/mouse/joystick movement. The pitch change is clamped to +-90
     degrees relative to the previous angles so wrapping yaw/pitch cannot produce a
     huge jump. If inhibited, mouse deltas are just dropped.
     Then the view angles are packed with ANGLE2SHORT into cmd.angles (short degree
     units for compact network transfer), mouse counters are copied to cmd.mx/my,
     and flags/impulse are saved back into members for the next tic.
====================
*/
void idUsercmdGenLocal::MakeCurrent( void ) {
	idVec3		oldAngles;
	int		i;

	oldAngles = viewangles;
	
	if ( !Inhibited() ) {
		// update toggled key states
		toggled_crouch.SetKeyState( ButtonState( UB_DOWN ), in_toggleCrouch.GetBool() );
		toggled_run.SetKeyState( ButtonState( UB_SPEED ), in_toggleRun.GetBool() && idAsyncNetwork::IsActive() );
		toggled_zoom.SetKeyState( ButtonState( UB_ZOOM ), in_toggleZoom.GetBool() );

		// keyboard angle adjustment
		AdjustAngles();

		// set button bits
		CmdButtons();

		// get basic movement from keyboard
		KeyMove();

		// get basic movement from mouse
		MouseMove();

		// get basic movement from joystick
		JoystickMove();

		// [EN] Limit one-tick pitch change to 90 degrees: prevents a wrap-around jump after a large mouse move.
		// [RU] Ограничиваем изменение pitch за тик 90 градусами: защита от скачка при переходе через границу угла.
		// check to make sure the angles haven't wrapped
		if ( viewangles[PITCH] - oldAngles[PITCH] > 90 ) {
			viewangles[PITCH] = oldAngles[PITCH] + 90;
		} else if ( oldAngles[PITCH] - viewangles[PITCH] > 90 ) {
			viewangles[PITCH] = oldAngles[PITCH] - 90;
		} 
	} else {
		mouseDx = 0;
		mouseDy = 0;
	}

	// [EN] ANGLE2SHORT: degrees -> short fixed-point angle (degrees * 65536 / 360), compact for the network.
	// [RU] ANGLE2SHORT: градусы -> short с фиксированной точкой (градусы * 65536 / 360), компактно для сети.
	for ( i = 0; i < 3; i++ ) {
		cmd.angles[i] = ANGLE2SHORT( viewangles[i] );
	}

	cmd.mx = continuousMouseX;
	cmd.my = continuousMouseY;

	// [EN] Persist impulse/flags for InitCurrent() of the next tick (so an impulse is not lost).
	// [RU] Сохраняем impulse/flags для InitCurrent() следующего тика (чтобы импульс не потерялся).
	flags = cmd.flags;
	impulse = cmd.impulse;

}

//=====================================================================


/*
================
idUsercmdGenLocal::CommandStringUsercmdData

Returns the button if the command string is used by the async usercmd generator.
================
*/
/*
====================
[EN] CommandStringUsercmdData: checks whether a binding string is a usercmd action
     listed in userCmdStrings (case-insensitive) and returns its UB_* number, or
     UB_NONE (0) for ordinary console commands. The result is cached per key in
     idKey.usercmdAction by idKeyInput::SetBinding().
[RU] CommandStringUsercmdData: проверяет, является ли строка привязки действием usercmd
     из userCmdStrings (без учёта регистра), и возвращает его номер UB_*, либо
     UB_NONE (0) для обычных консольных команд. Результат кэшируется для клавиши в
     idKey.usercmdAction в idKeyInput::SetBinding().
@param cmdString [EN] Binding text (e.g. "_forward"). [RU] Текст привязки (например, "_forward").
@return [EN] Matching UB_* action or UB_NONE. [RU] Найденное действие UB_* или UB_NONE.
====================
*/
int	idUsercmdGenLocal::CommandStringUsercmdData( const char *cmdString ) {
	for ( userCmdString_t *ucs = userCmdStrings ; ucs->string ; ucs++ ) {
		if ( idStr::Icmp( cmdString, ucs->string ) == 0 ) {
			return ucs->button;
		}
	}
	return UB_NONE;
}

/*
================
idUsercmdGenLocal::Init
================
*/
/*
====================
[EN] Init: marks the generator as active. Input is not polled here - polling happens
     in UsercmdInterrupt() called from the async thread. Dedicated servers never call
     Init(), which keeps the generator disabled (see UsercmdInterrupt).
[RU] Init: помечает генератор активным. Ввод здесь не опрашивается — опрос идёт в
     UsercmdInterrupt() из асинхронного потока. Выделенные серверы Init() не вызывают,
     поэтому генератор остаётся выключенным (см. UsercmdInterrupt).
====================
*/
void idUsercmdGenLocal::Init( void ) {
	initialized = true;
}

/*
================
idUsercmdGenLocal::InitForNewMap
================
*/
/*
====================
[EN] InitForNewMap: resets input state for a new map/level: flags and impulse are
     zeroed, toggle buttons are cleared (run is re-initialised from in_alwaysRun),
     held keys/mouse are cleared with Clear() and the view angles are zeroed.
[RU] InitForNewMap: сбрасывает состояние ввода для новой карты/уровня: flags и impulse
     обнуляются, переключаемые кнопки очищаются (бег заново берётся из in_alwaysRun),
     зажатые клавиши/мышь сбрасываются через Clear(), углы обзора обнуляются.
====================
*/
void idUsercmdGenLocal::InitForNewMap( void ) {
	flags = 0;
	impulse = 0;

	toggled_crouch.Clear();
	toggled_run.Clear();
	toggled_zoom.Clear();
	toggled_run.on = in_alwaysRun.GetBool();

	Clear();
	ClearAngles();
}

/*
================
idUsercmdGenLocal::Shutdown
================
*/
/*
====================
[EN] Shutdown: marks the generator as inactive so future UsercmdInterrupt() calls
     return immediately.
[RU] Shutdown: помечает генератор неактивным, чтобы последующие вызовы
     UsercmdInterrupt() сразу выходили.
====================
*/
void idUsercmdGenLocal::Shutdown( void ) {
	initialized = false;
}

/*
================
idUsercmdGenLocal::Clear
================
*/
/*
====================
[EN] Clear: drops all input state: every button counter, raw key state, inhibit mask,
     pending mouse deltas and mouse button/down flags are reset. Called on init, new map,
     focus loss and after key rebinding so nothing remains stuck.
====================
*/
void idUsercmdGenLocal::Clear( void ) {
	// clears all key states 
	memset( buttonState, 0, sizeof( buttonState ) );
	memset( keyState, false, sizeof( keyState ) );

	inhibitCommands = false;

	mouseDx = mouseDy = 0;
	mouseButton = 0;
	mouseDown = false;
}

/*
================
idUsercmdGenLocal::ClearAngles
================
*/
/*
====================
[EN] ClearAngles: sets the locally accumulated view angles to zero (0, 0, 0 degrees).
[RU] ClearAngles: обнуляет локально накопленные углы обзора (0, 0, 0 градусов).
====================
*/
void idUsercmdGenLocal::ClearAngles( void ) {
	viewangles.Zero();
}

/*
================
idUsercmdGenLocal::TicCmd

Returns a buffered usercmd
================
*/
/*
====================
[EN] TicCmd: returns the buffered usercmd that was generated for the given tic.
     The packet client code runs in the async thread and may legally ask for
     com_ticNumber + 1 before com_ticNumber has been incremented; any other tic number
     larger than that is an error. When the requested tic is older than the 64-entry
     buffer (the game hitched badly), the original only had a commented-out warning.
     The returned command is a copy from slot ticNumber & (MAX_BUFFERED_USERCMD-1).
[RU] TicCmd: возвращает буферизованную команду usercmd, сгенерированную для указанного тика.
     Клиентский сетевой код работает в асинхронном потоке и может законно запросить
     com_ticNumber + 1 до увеличения com_ticNumber; любой другой номер больше этого —
     ошибка. Если запрошенный тик старше буфера на 64 записи (игра сильно подвисла),
     в оригинале оставалось только закомментированное предупреждение.
     Возвращается копия команды из слота ticNumber & (MAX_BUFFERED_USERCMD-1).
@param ticNumber [EN] Tic number whose command is requested. [RU] Номер тика, для которого запрошена команда.
@return [EN] Copy of the buffered usercmd_t. [RU] Копия буферизованного usercmd_t.
====================
*/
usercmd_t idUsercmdGenLocal::TicCmd( int ticNumber ) {

	// [EN] com_ticNumber is the current async tic counter (incremented in Common.cpp after UsercmdInterrupt).
	// [RU] com_ticNumber — счётчик текущего тика (увеличивается в Common.cpp после UsercmdInterrupt).
	// the packetClient code can legally ask for com_ticNumber+1, because
	// it is in the async code and com_ticNumber hasn't been updated yet,
	// but all other code should never ask for anything > com_ticNumber
	if ( ticNumber > com_ticNumber+1 ) {
		common->Error( "idUsercmdGenLocal::TicCmd ticNumber > com_ticNumber" );
	}

	if ( ticNumber <= com_ticNumber - MAX_BUFFERED_USERCMD ) {
		// this can happen when something in the game code hitches badly, allowing the
		// async code to overflow the buffers
		//common->Printf( "warning: idUsercmdGenLocal::TicCmd ticNumber <= com_ticNumber - MAX_BUFFERED_USERCMD\n" );
	}

	return buffered[ ticNumber & (MAX_BUFFERED_USERCMD-1) ];
}

//======================================================================


/*
===================
idUsercmdGenLocal::Key

Handles async mouse/keyboard button actions
===================
*/
/*
====================
[EN] Key: processes one raw key/button state change from Mouse() or Keyboard().
     Duplicate events (same state as last time) are ignored. The key's binding action
     (cached UB_* number from idKeyInput) is looked up:
       - on press: buttonState[action] increments (several keys may share one action);
         if not inhibited and the action is an impulse (UB_IMPULSE0..61), cmd.impulse
         is set to the impulse number and UCF_IMPULSE_SEQUENCE is toggled so two
         identical impulses in a row are still distinguishable;
       - on release: buttonState[action] decrements, clamped at 0 (a key can be held
         across an application focus change).
     Note: keys bound to plain console commands have action UB_NONE (0), so they only
     increment/decrement buttonState[0], which no game action reads.
[RU] Key: обрабатывает одно изменение состояния сырой клавиши/кнопки из Mouse() или Keyboard().
     Повторные события (состояние не изменилось) игнорируются. Ищется действие привязки
     клавиши (кэшированный номер UB_* из idKeyInput):
       - при нажатии: buttonState[action] увеличивается (несколько клавиш могут делить одно
         действие); если генерация не подавлена и действие — импульс (UB_IMPULSE0..61),
         cmd.impulse получает номер импульса, а UCF_IMPULSE_SEQUENCE переключается, чтобы
         два одинаковых импульса подряд всё равно различались;
       - при отпускании: buttonState[action] уменьшается, не ниже 0 (клавиша могла быть
         зажата при смене фокуса приложения).
     Примечание: клавиши с обычными консольными командами имеют действие UB_NONE (0),
     поэтому они лишь увеличивают/уменьшают buttonState[0], который игра не читает.
@param keyNum [EN] Raw key number (K_* or character). [RU] Номер сырой клавиши (K_* или символ).
@param down [EN] True for press, false for release. [RU] true — нажатие, false — отпускание.
====================
*/
void idUsercmdGenLocal::Key( int keyNum, bool down ) {

	// Sanity check, sometimes we get double message :(
	if ( keyState[ keyNum ] == down ) {
		return;
	}
	keyState[ keyNum ] = down;

	// [EN] action: UB_* action of the binding (0 = UB_NONE for a non-usercmd binding).
	// [RU] action: действие UB_* для привязки (0 = UB_NONE для привязки-не-usercmd).
	int action = idKeyInput::GetUsercmdAction( keyNum );

	if ( down ) {

		buttonState[ action ]++;

		// [EN] Impulse keys (0..61) are one-shot: store the number and flip UCF_IMPULSE_SEQUENCE.
		// [RU] Клавиши-импульсы (0..61) одноразовые: записываем номер и переключаем UCF_IMPULSE_SEQUENCE.
		if ( !Inhibited()  ) {
			if ( action >= UB_IMPULSE0 && action <= UB_IMPULSE61 ) {
				cmd.impulse = action - UB_IMPULSE0;
				cmd.flags ^= UCF_IMPULSE_SEQUENCE;
			}
		}
	} else {
		buttonState[ action ]--;
		// we might have one held down across an app active transition
		if ( buttonState[ action ] < 0 ) {
			buttonState[ action ] = 0;
		}
	}
}

/*
===================
idUsercmdGenLocal::Mouse
===================
*/
/*
====================
[EN] Mouse: drains the OS mouse input queue. For each event:
       - M_ACTION1..M_ACTION8 (buttons): mapped to key numbers K_MOUSE1..K_MOUSE8 and
         passed to Key(); the last button/down state is stored for GUI events;
       - M_DELTAX / M_DELTAY: added both to the per-frame mouseDx/mouseDy and to the
         never-cleared continuousMouseX/continuousMouseY;
       - M_DELTAZ (wheel): each notch is a press+release of K_MWHEELUP or K_MWHEELDOWN.
     After the loop Sys_EndMouseInputEvents() releases the OS event buffer.
====================
*/
void idUsercmdGenLocal::Mouse( void ) {
	int i, numEvents;

	numEvents = Sys_PollMouseInputEvents();

	if ( numEvents ) {
		//
	    // Study each of the buffer elements and process them.
		//
		for( i = 0; i < numEvents; i++ ) {
			int action, value;
			if ( Sys_ReturnMouseInputEvent( i, action, value ) ) {
				if ( action >= M_ACTION1 && action <= M_ACTION8 ) {
					mouseButton = K_MOUSE1 + ( action - M_ACTION1 );
					mouseDown = ( value != 0 );
					Key( mouseButton, mouseDown );
				} else {
					switch ( action ) {
						case M_DELTAX:
							mouseDx += value;
							continuousMouseX += value;
							break;
						case M_DELTAY:
							mouseDy += value;
							continuousMouseY += value;
							break;
						case M_DELTAZ:
							int key = value < 0 ? K_MWHEELDOWN : K_MWHEELUP;
							value = abs( value );
							while( value-- > 0 ) {
								Key( key, true );
								Key( key, false );
								mouseButton = key;
								mouseDown = true;
							}
							break;
					}
				}
			}
		}
	}

	Sys_EndMouseInputEvents();
}

/*
===============
idUsercmdGenLocal::Keyboard
===============
*/
/*
====================
[EN] Keyboard: drains the OS keyboard input queue. Each event (key code + pressed
     state) goes to Key(), which updates buttonState[] and impulses. Finished with
     Sys_EndKeyboardInputEvents().
====================
*/
void idUsercmdGenLocal::Keyboard( void ) {

	int numEvents = Sys_PollKeyboardInputEvents();

	if ( numEvents ) {
		//
	    // Study each of the buffer elements and process them.
		//
		int key;
		bool state;
		for( int i = 0; i < numEvents; i++ ) {
			if (Sys_ReturnKeyboardInputEvent( i, key, state )) {
				Key ( key, state );
			}
		}
	}

	Sys_EndKeyboardInputEvents();
}

/*
===============
idUsercmdGenLocal::Joystick
===============
*/
/*
====================
[EN] Joystick: would read joystick axes into joystickAxis[]. In this source it only
     zeroes all axis values, so joystick input is effectively disabled.
====================
*/
void idUsercmdGenLocal::Joystick( void ) {
	memset( joystickAxis, 0, sizeof( joystickAxis ) );
}

/*
================
idUsercmdGenLocal::UsercmdInterrupt

Called asyncronously
================
*/
/*
====================
[EN] UsercmdInterrupt: called asynchronously once per tic (from the async thread,
     see Common.cpp SingleAsyncTic) when com_asyncInput is enabled. Sequence:
       1. do nothing if the generator is not initialized (dedicated server);
       2. InitCurrent() - start a fresh command with default flags/buttons;
       3. Mouse(), Keyboard(), Joystick() - read input events into states;
       4. MakeCurrent() - convert states into angles/movement/buttons/impulse;
       5. stamp cmd.sequence = com_ticNumber + 1 and store the command in the ring
          slot (com_ticNumber + 1) & (MAX_BUFFERED_USERCMD-1).
     The game later reads this command with TicCmd().
====================
*/
void idUsercmdGenLocal::UsercmdInterrupt( void ) {
	// dedicated servers won't create usercmds
	if ( !initialized ) {
		return;
	}

	// init the usercmd for com_ticNumber+1
	InitCurrent();

	// process the system mouse events
	Mouse();

	// process the system keyboard events
	Keyboard();

	// process the system joystick events
	Joystick();

	// create the usercmd for com_ticNumber+1
	MakeCurrent();

	// [EN] sequence: tic number the command belongs to (used by demos and packet duplication checks).
	// [RU] sequence: номер тика, к которому относится команда (для демок и проверки дубликатов пакетов).
	// save a number for debugging cmdDemos and networking
	cmd.sequence = com_ticNumber+1;

	buffered[(com_ticNumber+1) & (MAX_BUFFERED_USERCMD-1)] = cmd;
}

/*
================
idUsercmdGenLocal::MouseState
================
*/
/*
====================
[EN] MouseState: reports the continuous mouse counters for GUI/menu processing:
     total mouse X/Y movement and the last mouse button that changed. Unlike the
     command deltas, continuousMouseX/Y are never reset.
[RU] MouseState: сообщает непрерывные счётчики мыши для обработки GUI/меню:
     общее движение мыши по X/Y и последнюю изменившуюся кнопку мыши. В отличие от
     дельт команды, continuousMouseX/Y никогда не сбрасываются.
@param x [EN] Output: accumulated X movement. [RU] Выход: накопленное движение по X.
@param y [EN] Output: accumulated Y movement. [RU] Выход: накопленное движение по Y.
@param button [EN] Output: last mouse button key number. [RU] Выход: номер последней кнопки мыши.
@param down [EN] Output: true if that button was pressed. [RU] Выход: true, если эта кнопка была нажата.
====================
*/
void idUsercmdGenLocal::MouseState( int *x, int *y, int *button, bool *down ) {
	*x = continuousMouseX;
	*y = continuousMouseY;
	*button = mouseButton;
	*down = mouseDown;
}

/*
================
idUsercmdGenLocal::GetDirectUsercmd
================
*/
/*
====================
[EN] GetDirectUsercmd: builds a usercmd synchronously right now, without buffering
     and without waiting for the async tick: InitCurrent(), Mouse(), Keyboard(),
     Joystick(), MakeCurrent(), then duplicateCount is zeroed and the command is
     returned. Used when input for the current frame must be sampled immediately
     (for example demos/network code paths).
[RU] GetDirectUsercmd: собирает usercmd синхронно прямо сейчас, без буферизации и без
     ожидания асинхронного тика: InitCurrent(), Mouse(), Keyboard(), Joystick(),
     MakeCurrent(), затем duplicateCount обнуляется и команда возвращается. Нужен, когда
     ввод для текущего кадра надо получить немедленно (например, демки/сетевые пути).
@return [EN] Freshly sampled command for this moment. [RU] Только что собранная команда на текущий момент.
====================
*/
usercmd_t idUsercmdGenLocal::GetDirectUsercmd( void ) {

	// initialize current usercmd
	InitCurrent();

	// process the system mouse events
	Mouse();

	// process the system keyboard events
	Keyboard();

	// process the system joystick events
	Joystick();

	// create the usercmd
	MakeCurrent();

	cmd.duplicateCount = 0;

	return cmd;
}
