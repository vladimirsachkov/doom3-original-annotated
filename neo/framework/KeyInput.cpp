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

	[EN] File overview: implementation of the key input layer. Every physical key,
	     mouse button and joystick button has a key number (0..255). For each number
	     the console keeps a binding string (a console command such as "toggle
	     console" or "_forward") and the cached usercmd action of that binding.
	     The header KeyInput.h declares the static idKeyInput interface; this file
	     contains its tables, cheat detection and the bind/unbind commands.
	[RU] Обзор файла: реализация слоя ввода с клавиатуры. У каждой физической
	     клавиши, кнопки мыши и джойстика есть номер (0..255). Для каждого номера
	     консоль хранит строку привязки (консольную команду вроде "toggle console"
	     или "_forward") и кэшированное действие usercmd этой привязки.
	     Заголовок KeyInput.h объявляет статический интерфейс idKeyInput; этот файл
	     содержит таблицы, детектор читов и команды bind/unbind.

	[EN] Two kinds of bindings:
	       - normal commands ("toggle console", "god"): executed as console text
	         when the key is pressed in game;
	       - usercmd actions ("_forward", "_attack"): read directly by the
	         asynchronous usercmd generator (UsercmdGen.cpp) for smooth movement.
	[RU] Два вида привязок:
	       - обычные команды ("toggle console", "god"): выполняются как текст
	         консоли при нажатии клавиши в игре;
	       - действия usercmd ("_forward", "_attack"): напрямую читаются асинхронным
	         генератором команд игрока (UsercmdGen.cpp) для плавного движения.

===============================================================================
*/
/*
====================
[EN] keyname_t: one row of the key-name table. It links the name used in console
     commands (e.g. "TAB") to the numeric key code (K_TAB) and to a localized
     string id (#str_07018) shown in menus.
[RU] keyname_t: одна строка таблицы имён клавиш. Связывает имя из консольных
     команд (например, "TAB") с числовым кодом клавиши (K_TAB) и с id
     локализованной строки (#str_07018), показываемой в меню.
====================
*/
typedef struct {
	// [EN] name: text name used in bind/unbind commands ("TAB", "MOUSE1", ...).
	// [RU] name: текстовое имя для команд bind/unbind ("TAB", "MOUSE1", ...).
	char	*name;
	// [EN] keynum: numeric key code (K_* constant or character code).
	// [RU] keynum: числовой код клавиши (константа K_* или код символа).
	int		keynum;
	// [EN] strId: language-dictionary key (#str_XXXXX) for the localized key name.
	// [RU] strId: ключ словаря локализации (#str_XXXXX) для переведённого имени клавиши.
	char	*strId;	// localized string id
} keyname_t;

// keys that can be set without a special name
// [EN] unnamedkeys: single characters that act as keys without a special name in
//      commands. For example, "bind f god" or "bind 1 weapon_shotgun" work because
//      such a character is converted to its ASCII code (see StringToKeyNum).
// [RU] unnamedkeys: одиночные символы, которые работают как клавиши без особого имени
//      в командах. Например, "bind f god" или "bind 1 weapon_shotgun" работают, потому
//      что такой символ превращается в свой ASCII-код (см. StringToKeyNum).
static const char unnamedkeys[] = "*,-=./[\\]1234567890abcdefghijklmnopqrstuvwxyz";

#if MACOS_X
const char* OSX_GetLocalizedString( const char* );
#endif

// [EN] keynames: table that translates special key names (TAB, ESCAPE, F1, MOUSE1,
//      JOY1, KP_ENTER...) to key codes and localized strings. It is terminated by a
//      row with name == NULL, so loops are written as "for (kn = keynames; kn->name; kn++)".
//      Semicolon and apostrophe get names because they would otherwise break command parsing.
// [RU] keynames: таблица, переводящая особые имена клавиш (TAB, ESCAPE, F1, MOUSE1,
//      JOY1, KP_ENTER...) в коды клавиш и строки локализации. Завершается строкой с
//      name == NULL, поэтому циклы пишут как "for (kn = keynames; kn->name; kn++)".
//      Точка с запятой и апостроф получили имена, иначе они ломали бы разбор команд.
// names not in this list can either be lowercase ascii, or '0xnn' hex sequences
keyname_t keynames[] =
{
	// [EN] Columns: name in commands, key code, localization string id.
	// [RU] Колонки: имя в командах, код клавиши, id строки локализации.
	{"TAB",				K_TAB,				"#str_07018"},
	{"ENTER",			K_ENTER,			"#str_07019"},
	{"ESCAPE",			K_ESCAPE,			"#str_07020"},
	{"SPACE",			K_SPACE,			"#str_07021"},
	{"BACKSPACE",		K_BACKSPACE,		"#str_07022"},
	{"UPARROW",			K_UPARROW,			"#str_07023"},
	{"DOWNARROW",		K_DOWNARROW,		"#str_07024"},
	{"LEFTARROW",		K_LEFTARROW,		"#str_07025"},
	{"RIGHTARROW",		K_RIGHTARROW,		"#str_07026"},

	{"ALT",				K_ALT,				"#str_07027"},
	{"RIGHTALT",		K_RIGHT_ALT,		"#str_07027"},
	{"CTRL",			K_CTRL,				"#str_07028"},
	{"SHIFT",			K_SHIFT,			"#str_07029"},

	{"LWIN", 			K_LWIN, 			"#str_07030"},
	{"RWIN", 			K_RWIN, 			"#str_07031"},
	{"MENU", 			K_MENU, 			"#str_07032"},

	{"COMMAND",			K_COMMAND,			"#str_07033"},

	{"CAPSLOCK",		K_CAPSLOCK,			"#str_07034"},
	{"SCROLL",			K_SCROLL,			"#str_07035"},
	{"PRINTSCREEN",		K_PRINT_SCR,		"#str_07179"},
	
	{"F1", 				K_F1, 				"#str_07036"},
	{"F2", 				K_F2, 				"#str_07037"},
	{"F3", 				K_F3, 				"#str_07038"},
	{"F4", 				K_F4, 				"#str_07039"},
	{"F5", 				K_F5, 				"#str_07040"},
	{"F6", 				K_F6, 				"#str_07041"},
	{"F7", 				K_F7, 				"#str_07042"},
	{"F8", 				K_F8, 				"#str_07043"},
	{"F9", 				K_F9, 				"#str_07044"},
	{"F10", 			K_F10, 				"#str_07045"},
	{"F11", 			K_F11, 				"#str_07046"},
	{"F12", 			K_F12, 				"#str_07047"},

	{"INS", 			K_INS, 				"#str_07048"},
	{"DEL", 			K_DEL, 				"#str_07049"},
	{"PGDN", 			K_PGDN, 			"#str_07050"},
	{"PGUP", 			K_PGUP, 			"#str_07051"},
	{"HOME", 			K_HOME, 			"#str_07052"},
	{"END",				K_END,				"#str_07053"},

	{"MOUSE1", 			K_MOUSE1, 			"#str_07054"},
	{"MOUSE2", 			K_MOUSE2, 			"#str_07055"},
	{"MOUSE3", 			K_MOUSE3, 			"#str_07056"},
	{"MOUSE4", 			K_MOUSE4, 			"#str_07057"},
	{"MOUSE5", 			K_MOUSE5, 			"#str_07058"},
	{"MOUSE6", 			K_MOUSE6, 			"#str_07059"},
	{"MOUSE7", 			K_MOUSE7, 			"#str_07060"},
	{"MOUSE8", 			K_MOUSE8, 			"#str_07061"},

	{"MWHEELUP",		K_MWHEELUP,			"#str_07131"},
	{"MWHEELDOWN",		K_MWHEELDOWN,		"#str_07132"},

	{"JOY1", 			K_JOY1, 			"#str_07062"},
	{"JOY2", 			K_JOY2, 			"#str_07063"},
	{"JOY3", 			K_JOY3, 			"#str_07064"},
	{"JOY4", 			K_JOY4, 			"#str_07065"},
	{"JOY5", 			K_JOY5, 			"#str_07066"},
	{"JOY6", 			K_JOY6, 			"#str_07067"},
	{"JOY7", 			K_JOY7, 			"#str_07068"},
	{"JOY8", 			K_JOY8, 			"#str_07069"},
	{"JOY9", 			K_JOY9, 			"#str_07070"},
	{"JOY10", 			K_JOY10, 			"#str_07071"},
	{"JOY11", 			K_JOY11, 			"#str_07072"},
	{"JOY12", 			K_JOY12, 			"#str_07073"},
	{"JOY13", 			K_JOY13, 			"#str_07074"},
	{"JOY14", 			K_JOY14, 			"#str_07075"},
	{"JOY15", 			K_JOY15, 			"#str_07076"},
	{"JOY16", 			K_JOY16, 			"#str_07077"},
	{"JOY17", 			K_JOY17, 			"#str_07078"},
	{"JOY18", 			K_JOY18, 			"#str_07079"},
	{"JOY19", 			K_JOY19, 			"#str_07080"},
	{"JOY20", 			K_JOY20, 			"#str_07081"},
	{"JOY21", 			K_JOY21, 			"#str_07082"},
	{"JOY22", 			K_JOY22, 			"#str_07083"},
	{"JOY23", 			K_JOY23, 			"#str_07084"},
	{"JOY24", 			K_JOY24, 			"#str_07085"},
	{"JOY25", 			K_JOY25, 			"#str_07086"},
	{"JOY26", 			K_JOY26, 			"#str_07087"},
	{"JOY27", 			K_JOY27, 			"#str_07088"},
	{"JOY28", 			K_JOY28, 			"#str_07089"},
	{"JOY29", 			K_JOY29, 			"#str_07090"},
	{"JOY30", 			K_JOY30, 			"#str_07091"},
	{"JOY31", 			K_JOY31, 			"#str_07092"},
	{"JOY32", 			K_JOY32, 			"#str_07093"},

	{"AUX1", 			K_AUX1, 			"#str_07094"},
	{"AUX2", 			K_AUX2, 			"#str_07095"},
	{"AUX3", 			K_AUX3, 			"#str_07096"},
	{"AUX4", 			K_AUX4, 			"#str_07097"},
	{"AUX5", 			K_AUX5, 			"#str_07098"},
	{"AUX6", 			K_AUX6, 			"#str_07099"},
	{"AUX7", 			K_AUX7, 			"#str_07100"},
	{"AUX8", 			K_AUX8, 			"#str_07101"},
	{"AUX9", 			K_AUX9, 			"#str_07102"},
	{"AUX10", 			K_AUX10, 			"#str_07103"},
	{"AUX11", 			K_AUX11, 			"#str_07104"},
	{"AUX12", 			K_AUX12, 			"#str_07105"},
	{"AUX13", 			K_AUX13, 			"#str_07106"},
	{"AUX14", 			K_AUX14, 			"#str_07107"},
	{"AUX15", 			K_AUX15, 			"#str_07108"},
	{"AUX16", 			K_AUX16, 			"#str_07109"},

	{"KP_HOME",			K_KP_HOME,			"#str_07110"},
	{"KP_UPARROW",		K_KP_UPARROW,		"#str_07111"},
	{"KP_PGUP",			K_KP_PGUP,			"#str_07112"},
	{"KP_LEFTARROW",	K_KP_LEFTARROW, 	"#str_07113"},
	{"KP_5",			K_KP_5,				"#str_07114"},
	{"KP_RIGHTARROW",	K_KP_RIGHTARROW,	"#str_07115"},
	{"KP_END",			K_KP_END,			"#str_07116"},
	{"KP_DOWNARROW",	K_KP_DOWNARROW,		"#str_07117"},
	{"KP_PGDN",			K_KP_PGDN,			"#str_07118"},
	{"KP_ENTER",		K_KP_ENTER,			"#str_07119"},
	{"KP_INS",			K_KP_INS, 			"#str_07120"},
	{"KP_DEL",			K_KP_DEL, 			"#str_07121"},
	{"KP_SLASH",		K_KP_SLASH, 		"#str_07122"},
	{"KP_MINUS",		K_KP_MINUS, 		"#str_07123"},
	{"KP_PLUS",			K_KP_PLUS,			"#str_07124"},
	{"KP_NUMLOCK",		K_KP_NUMLOCK,		"#str_07125"},
	{"KP_STAR",			K_KP_STAR,			"#str_07126"},
	{"KP_EQUALS",		K_KP_EQUALS,		"#str_07127"},

	{"PAUSE",			K_PAUSE,			"#str_07128"},
	
	{"SEMICOLON",		';',				"#str_07129"},	// because a raw semicolon separates commands
	{"APOSTROPHE",		'\'',				"#str_07130"},	// because a raw apostrophe messes with parsing

	{NULL,				0,					NULL}
};



// [EN] MAX_KEYS: size of the key tables. Key numbers must be 0..255 because each key
//      is an index into keys[] (K_LAST_KEY in KeyInput.h is kept below 256).
// [RU] MAX_KEYS: размер таблиц клавиш. Номера клавиш должны быть 0..255, потому что
//      каждая клавиша — индекс в keys[] (K_LAST_KEY в KeyInput.h держится меньше 256).
static const int	MAX_KEYS = 256;

/*
====================
[EN] idKey: state and binding of one key number.
[RU] idKey: состояние и привязка одной клавиши (одного номера).
====================
*/
class idKey {
public:
	// [EN] Constructor: key is released, not repeating and has no usercmd action; binding is an empty string.
	// [RU] Конструктор: клавиша отпущена, не повторяется и не имеет действия usercmd; привязка — пустая строка.
					idKey( void ) { down = false; repeats = 0; usercmdAction = 0; }
	// [EN] down: true while the key is physically held down (updated by PreliminaryKeyEvent).
	// [RU] down: true, пока клавиша физически удерживается (обновляется в PreliminaryKeyEvent).
	bool			down;
	// [EN] repeats: legacy auto-repeat counter (kept for compatibility, not updated in this file).
	// [RU] repeats: устаревший счётчик автоповтора (оставлен для совместимости, в этом файле не обновляется).
	int				repeats;		// if > 1, it is autorepeating
	// [EN] binding: command text executed when the key is pressed (empty = not bound).
	// [RU] binding: текст команды, выполняемой при нажатии клавиши (пусто = не привязана).
	idStr			binding;
	// [EN] usercmdAction: cached UB_* action (from UsercmdGen.cpp) if the binding is a usercmd action, else 0.
	// [RU] usercmdAction: кэшированное действие UB_* (из UsercmdGen.cpp), если привязка — действие usercmd, иначе 0.
	int				usercmdAction;	// for testing by the asyncronous usercmd generation
};

// [EN] key_overstrikeMode: when true, typing in edit fields overwrites existing
//      characters instead of inserting new ones (toggle with the Insert key in EditField).
// [RU] key_overstrikeMode: когда true, набор в полях ввода заменяет существующие
//      символы, а не вставляет новые (переключается клавишей Insert в EditField).
bool		key_overstrikeMode = false;
// [EN] keys: array of MAX_KEYS key states/bindings, allocated in idKeyInput::Init()
//      and freed in Shutdown(). Index = key number.
// [RU] keys: массив из MAX_KEYS состояний/привязок клавиш, выделяется в idKeyInput::Init()
//      и освобождается в Shutdown(). Индекс = номер клавиши.
idKey *		keys = NULL;

// [EN] ID_DOOM_LEGACY: enables the classic Doom cheat-code detector below (it only
//      prints a message when a code is typed; gameplay cheats are separate commands).
// [RU] ID_DOOM_LEGACY: включает детектор классических читов Doom ниже (он лишь печатает
//      сообщение при наборе кода; игровые читы — это отдельные команды).
#define ID_DOOM_LEGACY

#ifdef ID_DOOM_LEGACY

// [EN] cheatCodes: NULL-terminated list of legacy cheat strings to recognise while
//      the player types on the keyboard (iddqd, idkfa, idfa, ...). The commented-out
//      codes are disabled in the original source.
// [RU] cheatCodes: список классических читов (iddqd, idkfa, idfa, ...), завершённый NULL,
//      которые распознаются при наборе на клавиатуре. Закомментированные коды выключены
//      в оригинальном исходнике.
char *		cheatCodes[] = {
	"iddqd",		// Invincibility
	"idkfa",		// All weapons, keys, ammo, and 200% armor
	"idfa",			// Reset ammunition
	"idspispopd",	// Walk through walls
	"idclip",		// Walk through walls
	"idchoppers",	// Chainsaw
/*
	"idbeholds",	// Berserker strength
	"idbeholdv",	// Temporary invincibility
	"idbeholdi",	// Temporary invisibility
	"idbeholda",	// Full automap
	"idbeholdr",	// Anti-radiation suit
	"idbeholdl",	// Light amplification visor
	"idclev",		// Level select
	"iddt",			// Toggle full map; full map and objects; normal map
	"idmypos",		// Display coordinates and heading
	"idmus",		// Change music to indicated level
	"fhhall",		// Kill all enemies in level
	"fhshh",		// Invisible to enemies until attack
*/
	NULL
};
// [EN] lastKeys: ring of the 16 most recent key presses, duplicated in two halves
//      (0..15 and 16..31) so a cheat word can be compared even when it wraps around
//      the end of the ring. Only printable keys are stored (key code is the character).
// [RU] lastKeys: кольцо из 16 последних нажатий, продублированное в двух половинах
//      (0..15 и 16..31), чтобы слово чита можно было сравнить даже при переходе через
//      конец кольца. Хранятся только печатные клавиши (код клавиши = символ).
char		lastKeys[32];
// [EN] lastKeyIndex: next ring slot (0..15) where a key press will be written.
// [RU] lastKeyIndex: следующий слот кольца (0..15), куда будет записано нажатие.
int			lastKeyIndex;

#endif

/*
===================
idKeyInput::ArgCompletion_KeyName
===================
*/
/*
====================
[EN] ArgCompletion_KeyName: Tab-completion for key names. First every character from
     unnamedkeys is offered, then every named key from keynames; each suggestion is
     "command name" (args[0] plus the key name).
[RU] ArgCompletion_KeyName: автодополнение имён клавиш. Сначала предлагается каждый
     символ из unnamedkeys, затем каждое именованное имя из keynames; каждая подсказка —
     "команда имя" (args[0] плюс имя клавиши).
@param args [EN] Current command arguments (args[0] is bind/unbind). [RU] Текущие аргументы (args[0] — bind/unbind).
@param callback [EN] Receives each suggested completion string. [RU] Получает каждую строку-подсказку.
====================
*/
void idKeyInput::ArgCompletion_KeyName( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	keyname_t *kn;
	int i;

	for( i = 0; i < sizeof( unnamedkeys ) - 1; i++ ) {
		callback( va( "%s %c", args.Argv( 0 ), unnamedkeys[ i ] ) );
	}

	for ( kn = keynames; kn->name; kn++ ) {
		callback( va( "%s %s", args.Argv( 0 ), kn->name ) );
	}
}

/*
===================
idKeyInput::GetOverstrikeMode
===================
*/
/*
====================
[EN] GetOverstrikeMode: returns the global overstrike flag used by text edit fields.
[RU] GetOverstrikeMode: возвращает глобальный флаг замены (overstrike) для полей ввода.
@return [EN] Current value of key_overstrikeMode. [RU] Текущее значение key_overstrikeMode.
====================
*/
bool idKeyInput::GetOverstrikeMode( void ) {
	return key_overstrikeMode;
}

/*
===================
idKeyInput::SetOverstrikeMode
===================
*/
/*
====================
[EN] SetOverstrikeMode: changes the global overstrike flag (true = overwrite, false = insert).
[RU] SetOverstrikeMode: меняет глобальный флаг замены (true — замена, false — вставка).
@param state [EN] New overstrike mode. [RU] Новый режим замены.
====================
*/
void idKeyInput::SetOverstrikeMode( bool state ) {
	key_overstrikeMode = state;
}

/*
===================
idKeyInput::IsDown
===================
*/
/*
====================
[EN] IsDown: tells whether a key is currently held down. Key number -1 ("no key")
     always returns false. Original code does not range-check other values.
[RU] IsDown: сообщает, удерживается ли клавиша сейчас. Номер -1 («нет клавиши»)
     всегда даёт false. В оригинале диапазон для остальных значений не проверяется.
@param keynum [EN] Key number (0..255) or -1. [RU] Номер клавиши (0..255) или -1.
@return [EN] True if the key is down. [RU] true, если клавиша удерживается.
====================
*/
bool idKeyInput::IsDown( int keynum ) {
	if ( keynum == -1 ) {
		return false;
	}

	return keys[keynum].down;
}

/*
===================
idKeyInput::StringToKeyNum

Returns a key number to be used to index keys[] by looking at
the given string.  Single ascii characters return themselves, while
the K_* names are matched up.

0x11 will be interpreted as raw hex, which will allow new controlers
to be configured even if they don't have defined names.
===================
*/
/*
====================
[EN] StringToKeyNum: converts a key name from a console command to a key number.
     Accepted forms:
       - a single character: its ASCII/byte code ("f" -> 'f', "1" -> '1');
       - a 4-character hex code "0xNN": raw key number for unnamed keys/buttons;
       - a name from keynames ("TAB", "MOUSE1", ...), case-insensitive.
     Returns -1 for an empty string or an unknown name.
[RU] StringToKeyNum: переводит имя клавиши из консольной команды в номер клавиши.
     Допустимые формы:
       - одиночный символ: его ASCII/байтовый код ("f" -> 'f', "1" -> '1');
       - четырёхсимвольный hex-код "0xNN": «сырой» номер для клавиш без имени;
       - имя из keynames ("TAB", "MOUSE1", ...), без учёта регистра.
     Возвращает -1 для пустой строки или неизвестного имени.
@param str [EN] Key name text. [RU] Текст имени клавиши.
@return [EN] Key number 0..255, or -1 if not recognised. [RU] Номер клавиши 0..255 или -1, если не распознано.
====================
*/
int idKeyInput::StringToKeyNum( const char *str ) {
	keyname_t	*kn;
	
	if ( !str || !str[0] ) {
		return -1;
	}
	if ( !str[1] ) {
		return (unsigned char)(str[0]);
	}

	// [EN] Hex form "0xNN": n1 is the high nibble, n2 the low nibble; invalid digits count as 0.
	// [RU] Hex-форма "0xNN": n1 — старший полубайт, n2 — младший; неверные цифры считаются нулём.
	// check for hex code
	if ( str[0] == '0' && str[1] == 'x' && strlen( str ) == 4 ) {
		int		n1, n2;
		
		n1 = str[2];
		if ( n1 >= '0' && n1 <= '9' ) {
			n1 -= '0';
		} else if ( n1 >= 'a' && n1 <= 'f' ) {
			n1 = n1 - 'a' + 10;
		} else {
			n1 = 0;
		}

		n2 = str[3];
		if ( n2 >= '0' && n2 <= '9' ) {
			n2 -= '0';
		} else if ( n2 >= 'a' && n2 <= 'f' ) {
			n2 = n2 - 'a' + 10;
		} else {
			n2 = 0;
		}

		return n1 * 16 + n2;
	}

	// scan for a text match
	for ( kn = keynames; kn->name; kn++ ) {
		if ( !idStr::Icmp( str, kn->name ) ) {
			return kn->keynum;
		}
	}

	return -1;
}

/*
===================
idKeyInput::KeyNumToString

Returns a string (either a single ascii char, a K_* name, or a 0x11 hex string) for the
given keynum.
===================
*/
/*
====================
[EN] KeyNumToString: converts a key number back to text.
       1. -1 -> "<KEY NOT FOUND>"; values outside 0..255 -> "<OUT OF RANGE>".
       2. Printable ASCII (33..126 except quote, semicolon and apostrophe) -> the
          character produced on this keyboard layout (Sys_MapCharForKey).
       3. A known name from keynames -> either the short command name (localized == false
          or no localization id) or the language-dictionary string (localized == true).
          On macOS a few keys use OSX_GetLocalizedString instead.
       4. With localized == true, high-ASCII characters 161..255 are returned as is.
       5. Everything else becomes a 4-character hex string "0xNN".
     The result is stored in a function-static buffer tinystr, so the returned pointer
     is overwritten by the next call and must not be kept.
[RU] KeyNumToString: переводит номер клавиши обратно в текст.
       1. -1 -> "<KEY NOT FOUND>"; значения вне 0..255 -> "<OUT OF RANGE>".
       2. Печатный ASCII (33..126 кроме кавычки, точки с запятой и апострофа) -> символ,
          который даёт текущая раскладка (Sys_MapCharForKey).
       3. Известное имя из keynames -> либо короткое имя для команд (localized == false
          или нет id локализации), либо строка из словаря языка (localized == true).
          На macOS несколько клавиш используют OSX_GetLocalizedString.
       4. При localized == true символы старого ASCII 161..255 возвращаются как есть.
       5. Всё остальное превращается в 4-символьную hex-строку "0xNN".
     Результат лежит в статическом буфере tinystr, поэтому возвращённый указатель
     затирается следующим вызовом и сохранять его нельзя.
@param keynum [EN] Key number. [RU] Номер клавиши.
@param localized [EN] True to return the localized key name for UI, false for console command names. [RU] true — локализованное имя для интерфейса, false — имя для консольных команд.
@return [EN] Pointer to a static string. [RU] Указатель на статическую строку.
====================
*/
const char *idKeyInput::KeyNumToString( int keynum, bool localized ) {
	keyname_t	*kn;	
	static	char	tinystr[5];
	int			i, j;

	if ( keynum == -1 ) {
		return "<KEY NOT FOUND>";
	}

	if ( keynum < 0 || keynum > 255 ) {
		return "<OUT OF RANGE>";
	}

	// [EN] Printable ASCII: rely on the OS keyboard layout mapping (e.g. AZERTY, QWERTZ).
	// [RU] Печатный ASCII: используем раскладку ОС (например, AZERTY, QWERTZ).
	// check for printable ascii (don't use quote)
	if ( keynum > 32 && keynum < 127 && keynum != '"' && keynum != ';' && keynum != '\'' ) {
		tinystr[0] = Sys_MapCharForKey( keynum );
		tinystr[1] = 0;
		return tinystr;
	}

	// [EN] Table lookup: localized UI names come from the language dictionary ("#str_...").
	// [RU] Поиск по таблице: локализованные имена для интерфейса берутся из словаря ("#str_...").
	// check for a key string
	for ( kn = keynames; kn->name; kn++ ) {
		if ( keynum == kn->keynum ) {
			if ( !localized || kn->strId[0] != '#' ) {
				return kn->name;
			} else {
#if MACOS_X
				
				switch ( kn->keynum ) {
					case K_ENTER:		
					case K_BACKSPACE:	
					case K_ALT:			
					case K_INS:
					case K_PRINT_SCR:
						return OSX_GetLocalizedString( kn->name );
						break;
					default :
						return common->GetLanguageDict()->GetString( kn->strId ); break;
				}
#else
				return common->GetLanguageDict()->GetString( kn->strId );
#endif
			}
		}
	}

	// [EN] High-ASCII letters (161..255) are valid localized characters on European keyboards.
	// [RU] Буквы старого ASCII (161..255) — допустимые локализованные символы европейских раскладок.
	// check for European high-ASCII characters
	if ( localized && keynum >= 161 && keynum <= 255 ) {
		tinystr[0] = keynum;
		tinystr[1] = 0;
		return tinystr;
	}

	// [EN] Fallback: format the key number as "0xNN" (two lowercase hex digits).
	// [RU] Запасной вариант: форматируем номер как "0xNN" (две hex-цифры в нижнем регистре).
	// make a hex string
	i = keynum >> 4;
	j = keynum & 15;

	tinystr[0] = '0';
	tinystr[1] = 'x';
	tinystr[2] = i > 9 ? i - 10 + 'a' : i + '0';
	tinystr[3] = j > 9 ? j - 10 + 'a' : j + '0';
	tinystr[4] = 0;

	return tinystr;
}

/*
===================
idKeyInput::SetBinding
===================
*/
/*
====================
[EN] SetBinding: assigns a command string to a key. Steps:
       1. keynum == -1 (no key) is ignored;
       2. usercmdGen->Clear() drops all pressed-button states so a key held during
          rebinding is not stuck forever;
       3. the binding text is stored in keys[keynum].binding;
       4. CommandStringUsercmdData(binding) caches whether the binding is a usercmd
          action (_forward, _attack, ...) and which one;
       5. CVAR_ARCHIVE is marked modified so the config file with new binds is saved
          at the next opportunity.
[RU] SetBinding: назначает строку команды клавише. Шаги:
       1. keynum == -1 («нет клавиши») игнорируется;
       2. usercmdGen->Clear() сбрасывает состояния кнопок, чтобы клавиша, зажатая при
          переназначении, не «залипла» навсегда;
       3. текст привязки сохраняется в keys[keynum].binding;
       4. CommandStringUsercmdData(binding) кэширует, является ли привязка действием
          usercmd (_forward, _attack, ...) и каким именно;
       5. CVAR_ARCHIVE помечается изменённым, чтобы конфиг с новыми привязками был
          сохранён при первой возможности.
@param keynum [EN] Key number (0..255) or -1. [RU] Номер клавиши (0..255) или -1.
@param binding [EN] Command text; empty string removes the binding. [RU] Текст команды; пустая строка убирает привязку.
====================
*/
void idKeyInput::SetBinding( int keynum, const char *binding ) {
	if ( keynum == -1 ) {
		return;
	}

	// Clear out all button states so we aren't stuck forever thinking this key is held down
	usercmdGen->Clear();

	// allocate memory for new binding
	keys[keynum].binding = binding;

	// find the action for the async command generation
	keys[keynum].usercmdAction = usercmdGen->CommandStringUsercmdData( binding );

	// consider this like modifying an archived cvar, so the
	// file write will be triggered at the next oportunity
	cvarSystem->SetModifiedFlags( CVAR_ARCHIVE );
}


/*
===================
idKeyInput::GetBinding
===================
*/
/*
====================
[EN] GetBinding: returns the command text bound to a key; key -1 gives "".
     The returned pointer refers to the idStr inside keys[keynum] and stays valid
     until that binding is changed.
[RU] GetBinding: возвращает текст команды, привязанной к клавише; для -1 — "".
     Возвращённый указатель ссылается на idStr внутри keys[keynum] и действителен,
     пока привязка не изменена.
@param keynum [EN] Key number or -1. [RU] Номер клавиши или -1.
@return [EN] Binding text (never NULL). [RU] Текст привязки (никогда не NULL).
====================
*/
const char *idKeyInput::GetBinding( int keynum ) {
	if ( keynum == -1 ) {
		return "";
	}

	return keys[ keynum ].binding;
}

/*
===================
idKeyInput::GetUsercmdAction
===================
*/
/*
====================
[EN] GetUsercmdAction: returns the cached usercmd action of the key's binding
     (a UB_* value from UsercmdGen.cpp) or 0 when the binding is a plain console command.
[RU] GetUsercmdAction: возвращает кэшированное действие usercmd для привязки клавиши
     (значение UB_* из UsercmdGen.cpp) или 0, если привязка — обычная консольная команда.
@param keynum [EN] Key number. [RU] Номер клавиши.
@return [EN] UB_* action or 0. [RU] Действие UB_* или 0.
====================
*/
int idKeyInput::GetUsercmdAction( int keynum ) {
	return keys[ keynum ].usercmdAction;
}

/*
===================
Key_Unbind_f
===================
*/
/*
====================
[EN] Key_Unbind_f: console command "unbind <key|command>".
     If the argument is a key name, that key's binding is cleared. If it is not a key,
     it is treated as a command string and every key bound to that command is unbound
     (UnbindBinding). If neither worked, an error is printed.
[RU] Key_Unbind_f: консольная команда "unbind <клавиша|команда>".
     Если аргумент — имя клавиши, привязка этой клавиши очищается. Если это не клавиша,
     аргумент считается строкой команды и от неё отвязываются все клавиши (UnbindBinding).
     Если не сработало ни то ни другое, печатается сообщение об ошибке.
@param args [EN] Tokenized command line (needs exactly one argument). [RU] Разобранная строка (нужен ровно один аргумент).
====================
*/
void Key_Unbind_f( const idCmdArgs &args ) {
	int		b;

	if ( args.Argc() != 2 ) {
		common->Printf( "unbind <key> : remove commands from a key\n" );
		return;
	}
	
	b = idKeyInput::StringToKeyNum( args.Argv(1) );
	if ( b == -1 ) {
		// If it wasn't a key, it could be a command
		if ( !idKeyInput::UnbindBinding( args.Argv(1) ) ) {
			common->Printf( "\"%s\" isn't a valid key\n", args.Argv(1) );
		}
	} else {
		idKeyInput::SetBinding( b, "" );
	}
}

/*
===================
Key_Unbindall_f
===================
*/
/*
====================
[EN] Key_Unbindall_f: console command "unbindall" - clears the binding of every key
     from 0 to MAX_KEYS-1 by calling SetBinding(i, "") for each.
[RU] Key_Unbindall_f: консольная команда "unbindall" — очищает привязку каждой клавиши
     от 0 до MAX_KEYS-1, вызывая SetBinding(i, "") для каждой.
@param args [EN] Tokenized command line (unused). [RU] Разобранная строка команды (не используется).
====================
*/
void Key_Unbindall_f( const idCmdArgs &args ) {
	int		i;
	
	for ( i = 0; i < MAX_KEYS; i++ ) {
		idKeyInput::SetBinding( i, "" );
	}
}

/*
===================
Key_Bind_f
===================
*/
/*
====================
[EN] Key_Bind_f: console command "bind <key> [command...]".
       bind <key>            - prints the current binding of the key or says it is not bound;
       bind <key> <command>  - binds the key to the command. All words after the key
                               are joined with single spaces into cmd (buffer MAX_STRING_CHARS).
     An invalid key name prints an error. Unknown commands are allowed: the binding is
     just text and will be executed in the console when the key is pressed.
[RU] Key_Bind_f: консольная команда "bind <клавиша> [команда...]".
       bind <клавиша>            — печатает текущую привязку клавиши или сообщает, что её нет;
       bind <клавиша> <команда>  — привязывает клавишу к команде. Все слова после клавиши
                                   склеиваются через пробел в cmd (буфер MAX_STRING_CHARS).
     Неверное имя клавиши печатает ошибку. Неизвестные команды разрешены: привязка —
     просто текст, который выполнится в консоли при нажатии клавиши.
@param args [EN] Tokenized command line. [RU] Разобранная строка команды.
====================
*/
void Key_Bind_f( const idCmdArgs &args ) {
	int			i, c, b;
	char		cmd[MAX_STRING_CHARS];
	
	c = args.Argc();

	if ( c < 2 ) {
		common->Printf( "bind <key> [command] : attach a command to a key\n" );
		return;
	}
	b = idKeyInput::StringToKeyNum( args.Argv(1) );
	if ( b == -1 ) {
		common->Printf( "\"%s\" isn't a valid key\n", args.Argv(1) );
		return;
	}

	if ( c == 2 ) {
		if ( keys[b].binding.Length() ) {
			common->Printf( "\"%s\" = \"%s\"\n", args.Argv(1), keys[b].binding.c_str() );
		}
		else {
			common->Printf( "\"%s\" is not bound\n", args.Argv(1) );
		}
		return;
	}
	
	// [EN] Join words 2..c-1 into cmd; original code uses strcat without a bounds check.
	// [RU] Склеиваем слова 2..c-1 в cmd; в оригинале используется strcat без проверки длины.
	// copy the rest of the command line
	cmd[0] = 0;		// start out with a null string
	for ( i = 2; i < c; i++ ) {
		strcat( cmd, args.Argv( i ) );
		if ( i != (c-1) ) {
			strcat( cmd, " " );
		}
	}

	idKeyInput::SetBinding( b, cmd );
}

/*
============
Key_BindUnBindTwo_f

binds keynum to bindcommand and unbinds if there are already two binds on the key
============
*/
/*
====================
[EN] Key_BindUnBindTwo_f: console command "bindunbindtwo <keynum> <command>" used by the
     controls menu. It keeps at most two keys bound to the same command: if the command is
     already bound to two or more keys and the new key is not one of them, all existing
     bindings of that command are removed before binding the new key. Unlike "bind",
     the key is a raw number (atoi) and the command is only args[2] (one word).
[RU] Key_BindUnBindTwo_f: консольная команда "bindunbindtwo <номер> <команда>" для меню
     управления. Держит не больше двух клавиш на одну команду: если команда уже привязана
     к двум или более клавишам и новая клавиша не входит в их число, все старые привязки
     этой команды снимаются, затем привязывается новая. В отличие от "bind", клавиша —
     это число (atoi), а команда — только args[2] (одно слово).
@param args [EN] Tokenized command line: args[1]=key number, args[2]=command. [RU] Разобранная строка: args[1]=номер клавиши, args[2]=команда.
====================
*/
void Key_BindUnBindTwo_f( const idCmdArgs &args ) {
	int c = args.Argc();
	if ( c < 3 ) {
		common->Printf( "bindunbindtwo <keynum> [command]\n" );
		return;
	}
	int key = atoi( args.Argv( 1 ) );
	idStr bind = args.Argv( 2 );
	if ( idKeyInput::NumBinds( bind ) >= 2 && !idKeyInput::KeyIsBoundTo( key, bind ) ) {
		idKeyInput::UnbindBinding( bind );
	}
	idKeyInput::SetBinding( key, bind );
}



/*
============
idKeyInput::WriteBindings

Writes lines containing "bind key value"
============
*/
/*
====================
[EN] WriteBindings: saves all key bindings to a config file. It first writes
     "unbindall\n" so stale binds from older configs are removed on load, then for
     every non-empty binding writes: bind "key" "command". A backslash key needs
     special quoting: bind "\\" "command" so the backslash reaches the parser.
[RU] WriteBindings: сохраняет все привязки клавиш в конфиг. Сначала пишет
     "unbindall\n", чтобы при загрузке убрать старые привязки из прежних конфигов,
     затем для каждой непустой привязки пишет: bind "клавиша" "команда". Для клавиши
     обратный слэш требует особого экранирования: bind "\\" "команда".
@param f [EN] Open text file (config) receiving the lines. [RU] Открытый текстовый файл (конфиг) для записи.
====================
*/
void idKeyInput::WriteBindings( idFile *f ) {
	int		i;

	f->Printf( "unbindall\n" );

	for ( i = 0; i < MAX_KEYS; i++ ) {
		if ( keys[i].binding.Length() ) {
			const char *name = KeyNumToString( i, false );

			// handle the escape character nicely
			if ( !strcmp( name, "\\" ) ) {
				f->Printf( "bind \"\\\" \"%s\"\n", keys[i].binding.c_str() );
			} else {
				f->Printf( "bind \"%s\" \"%s\"\n", KeyNumToString( i, false ), keys[i].binding.c_str() );
			}
		}
	}
}

/*
============
Key_ListBinds_f
============
*/
/*
====================
[EN] Key_ListBinds_f: console command "listBinds" - prints every bound key as
     `KEY "command"` using the non-localized key names.
[RU] Key_ListBinds_f: консольная команда "listBinds" — печатает каждую привязанную
     клавишу как `KEY "команда"` с нелокализованными именами.
@param args [EN] Tokenized command line (unused). [RU] Разобранная строка команды (не используется).
====================
*/
void Key_ListBinds_f( const idCmdArgs &args ) {
	int		i;

	for ( i = 0; i < MAX_KEYS; i++ ) {
		if ( keys[i].binding.Length() ) {
			common->Printf( "%s \"%s\"\n", idKeyInput::KeyNumToString( i, false ), keys[i].binding.c_str() );
		}
	}
}

/*
============
idKeyInput::KeysFromBinding
returns the localized name of the key for the binding
============
*/
/*
====================
[EN] KeysFromBinding: returns a lowercase, localized list of the keys bound to a
     command (for example "w, uparrow"). Multiple key names are separated by the
     localized string #str_07183. If nothing is bound, the localized "not bound"
     text (#str_07133) is returned. The result lives in a function-static buffer
     keyName[MAX_STRING_CHARS] that is overwritten on the next call.
[RU] KeysFromBinding: возвращает строчный локализованный список клавиш, привязанных
     к команде (например, "w, uparrow"). Несколько имён разделяются локализованной
     строкой #str_07183. Если привязок нет, возвращается локализованный текст
     «не назначено» (#str_07133). Результат лежит в статическом буфере
     keyName[MAX_STRING_CHARS] и затирается следующим вызовом.
@param bind [EN] Binding command text (e.g. "_forward"). [RU] Текст команды (например, "_forward").
@return [EN] Pointer to the static result string. [RU] Указатель на статическую строку результата.
====================
*/
const char *idKeyInput::KeysFromBinding( const char *bind ) {
	int i;
	static char keyName[MAX_STRING_CHARS];

	keyName[0] = '\0';
	if ( bind && *bind ) {
		for ( i = 0; i < MAX_KEYS; i++ ) {
			if ( keys[i].binding.Icmp( bind ) == 0 ) {
				if ( keyName[0] != '\0' ) {
					idStr::Append( keyName, sizeof( keyName ), common->GetLanguageDict()->GetString( "#str_07183" ) );
				} 
				idStr::Append( keyName, sizeof( keyName ), KeyNumToString( i, true ) );
			}
		}
	}
	if ( keyName[0] == '\0' ) {
		idStr::Copynz( keyName, common->GetLanguageDict()->GetString( "#str_07133" ), sizeof( keyName ) );
	}
	idStr::ToLower( keyName );
	return keyName;
}

/*
============
idKeyInput::BindingFromKey
returns the binding for the localized name of the key
============
*/
/*
====================
[EN] BindingFromKey: returns the command bound to a key given by name or hex code.
     Returns NULL when the key name is unknown or the number is out of range.
[RU] BindingFromKey: возвращает команду, привязанную к клавише, заданной именем или
     hex-кодом. Возвращает NULL, если имя неизвестно или номер вне диапазона.
@param key [EN] Key name ("TAB", "f", "0x40"). [RU] Имя клавиши ("TAB", "f", "0x40").
@return [EN] Binding text or NULL. [RU] Текст привязки или NULL.
====================
*/
const char *idKeyInput::BindingFromKey( const char *key ) {
	const int keyNum = idKeyInput::StringToKeyNum( key );
	if ( keyNum<0 || keyNum >= MAX_KEYS ) {
		return NULL;
	}
	return keys[keyNum].binding.c_str();
}

/*
============
idKeyInput::UnbindBinding
============
*/
/*
====================
[EN] UnbindBinding: removes every key binding whose command matches `binding`
     (case-insensitive). Used by "unbind <command>" and bindunbindtwo.
[RU] UnbindBinding: снимает все привязки клавиш, чья команда совпадает с `binding`
     (без учёта регистра). Используется в "unbind <команда>" и bindunbindtwo.
@param binding [EN] Command string to remove. [RU] Строка команды для удаления.
@return [EN] True if at least one key was unbound. [RU] true, если была снята хотя бы одна привязка.
====================
*/
bool idKeyInput::UnbindBinding( const char *binding ) {
	bool unbound = false;
	int i;

	if ( binding && *binding ) {
		for ( i = 0; i < MAX_KEYS; i++ ) {
			if ( keys[i].binding.Icmp( binding ) == 0 ) {
				SetBinding( i, "" );
				unbound = true;
			}
		}
	}
	return unbound;
}

/*
============
idKeyInput::NumBinds
============
*/
/*
====================
[EN] NumBinds: counts how many keys are currently bound to the given command.
[RU] NumBinds: считает, сколько клавиш сейчас привязано к указанной команде.
@param binding [EN] Command string to count. [RU] Строка команды для подсчёта.
@return [EN] Number of keys with that binding. [RU] Количество клавиш с такой привязкой.
====================
*/
int idKeyInput::NumBinds( const char *binding ) {
	int i, count = 0;

	if ( binding && *binding ) {
		for ( i = 0; i < MAX_KEYS; i++ ) {
			if ( keys[i].binding.Icmp( binding ) == 0 ) {
				count++;
			}
		}
	}
	return count;
}

/*
============
idKeyInput::KeyIsBountTo
============
*/
/*
====================
[EN] KeyIsBoundTo: checks whether a specific key is bound to the given command.
     (The comment above the definition in the original contains a typo "KeyIsBountTo".)
[RU] KeyIsBoundTo: проверяет, привязана ли конкретная клавиша к указанной команде.
     (В комментарии над определением в оригинале опечатка "KeyIsBountTo".)
@param keynum [EN] Key number. [RU] Номер клавиши.
@param binding [EN] Command string. [RU] Строка команды.
@return [EN] True if keynum is in range and bound to binding. [RU] true, если номер в диапазоне и клавиша привязана к binding.
====================
*/
bool idKeyInput::KeyIsBoundTo( int keynum, const char *binding ) {
	if ( keynum >= 0 && keynum < MAX_KEYS ) {
		return ( keys[keynum].binding.Icmp( binding ) == 0 );
	}
	return false;
}

/*
===================
idKeyInput::PreliminaryKeyEvent

Tracks global key up/down state
Called by the system for both key up and key down events
===================
*/
/*
====================
[EN] PreliminaryKeyEvent: called for every raw key event before it is dispatched, so
     idKeyInput::IsDown() is already correct while handling the same event.
       - updates keys[keynum].down;
       - on a key press (down == true) feeds the ID_DOOM_LEGACY cheat detector:
         the key code is written to both halves of lastKeys, lastKeyIndex advances
         modulo 16, and each cheat code is compared with the last l characters before
         the write position; on a match "your memory serves you well!" is printed.
     Cheat keys must be printable characters, because only the character code is stored.
[RU] PreliminaryKeyEvent: вызывается для каждого сырого события клавиши до его обработки,
     поэтому idKeyInput::IsDown() уже корректен при обработке этого же события.
       - обновляет keys[keynum].down;
       - при нажатии (down == true) кормит детектор читов ID_DOOM_LEGACY:
         код клавиши пишется в обе половины lastKeys, lastKeyIndex сдвигается по модулю 16,
         и каждый чит сравнивается с последними l символами перед позицией записи; при
         совпадении печатается "your memory serves you well!".
     Клавиши читов должны быть печатными символами, потому что хранится только код символа.
@param keynum [EN] Key number that changed state. [RU] Номер клавиши, изменившей состояние.
@param down [EN] True for press, false for release. [RU] true — нажатие, false — отпускание.
====================
*/
void idKeyInput::PreliminaryKeyEvent( int keynum, bool down ) {
	keys[keynum].down = down;

#ifdef ID_DOOM_LEGACY
	if ( down ) {
		// [EN] Store the key in both mirrored halves and advance the ring index (0..15).
		// [RU] Пишем клавишу в обе зеркальные половины и сдвигаем индекс кольца (0..15).
		lastKeys[ 0 + ( lastKeyIndex & 15 )] = keynum;
		lastKeys[16 + ( lastKeyIndex & 15 )] = keynum;
		lastKeyIndex = ( lastKeyIndex + 1 ) & 15;
		for ( int i = 0; cheatCodes[i] != NULL; i++ ) {
			int l = strlen( cheatCodes[i] );
			assert( l <= 16 );
			// [EN] Compare the l keys typed just before the current ring position with the cheat word (case-insensitive).
			// [RU] Сравниваем l клавиш, набранных прямо перед текущей позицией кольца, со словом чита (без учёта регистра).
			if ( idStr::Icmpn( lastKeys + 16 + ( lastKeyIndex & 15 ) - l, cheatCodes[i], l ) == 0 ) {
				common->Printf( "your memory serves you well!\n" );
				break;
			}
		}
	}
#endif
}

/*
=================
idKeyInput::ExecKeyBinding
=================
*/
/*
====================
[EN] ExecKeyBinding: runs the command bound to a key when it is pressed in game.
     If the binding is an async usercmd action (_forward, _attack, ...), nothing is
     queued and false is returned: those actions are already read directly by the
     usercmd generator. Otherwise the binding text plus a newline is appended to the
     command buffer and true is returned.
[RU] ExecKeyBinding: выполняет команду, привязанную к клавише, при нажатии в игре.
     Если привязка — асинхронное действие usercmd (_forward, _attack, ...), в очередь
     ничего не ставится и возвращается false: такие действия уже читает напрямую
     генератор команд. Иначе текст привязки с переводом строки дописывается в буфер
     команд и возвращается true.
@param keynum [EN] Key number that was pressed. [RU] Номер нажатой клавиши.
@return [EN] False if the binding is a usercmd action, true otherwise. [RU] false, если привязка — действие usercmd, иначе true.
====================
*/
bool idKeyInput::ExecKeyBinding( int keynum ) {
	// commands that are used by the async thread
	// don't add text
	if ( keys[keynum].usercmdAction ) {
		return false;
	}

	// send the bound action
	if ( keys[keynum].binding.Length() ) {
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, keys[keynum].binding.c_str() );
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "\n" );
	}
	return true;
}

/*
===================
idKeyInput::ClearStates
===================
*/
/*
====================
[EN] ClearStates: releases all keys in the table. Keys marked as down are passed
     through PreliminaryKeyEvent(i, false) so any state kept there is updated too;
     then usercmdGen->Clear() resets button/key states in the command generator.
     Called when focus is lost or menus open, so no key stays "stuck".
[RU] ClearStates: отпускает все клавиши в таблице. Для клавиш, помеченных как нажатые,
     вызывается PreliminaryKeyEvent(i, false), чтобы обновить и связанное состояние;
     затем usercmdGen->Clear() сбрасывает состояния кнопок/клавиш в генераторе команд.
     Вызывается при потере фокуса или открытии меню, чтобы клавиши не «залипали».
====================
*/
void idKeyInput::ClearStates( void ) {
	int i;

	for ( i = 0; i < MAX_KEYS; i++ ) {
		if ( keys[i].down ) {
			PreliminaryKeyEvent( i, false );
		}
		keys[i].down = false;
	}

	// clear the usercommand states
	usercmdGen->Clear();
}

/*
===================
idKeyInput::Init
===================
*/
/*
====================
[EN] Init: allocates keys[] (MAX_KEYS idKey objects, each constructor clears its
     fields) and registers the console commands:
       bind, bindunbindtwo, unbind, unbindall, listBinds.
     bind and unbind get ArgCompletion_KeyName for Tab completion of key names.
[RU] Init: выделяет keys[] (MAX_KEYS объектов idKey, конструктор каждого очищает поля)
     и регистрирует консольные команды:
       bind, bindunbindtwo, unbind, unbindall, listBinds.
     Для bind и unbind подключается ArgCompletion_KeyName для автодополнения имён клавиш.
====================
*/
void idKeyInput::Init( void ) {

	keys = new idKey[MAX_KEYS];

	// register our functions
	cmdSystem->AddCommand( "bind", Key_Bind_f, CMD_FL_SYSTEM, "binds a command to a key", idKeyInput::ArgCompletion_KeyName );
	cmdSystem->AddCommand( "bindunbindtwo", Key_BindUnBindTwo_f, CMD_FL_SYSTEM, "binds a key but unbinds it first if there are more than two binds" );
	cmdSystem->AddCommand( "unbind", Key_Unbind_f, CMD_FL_SYSTEM, "unbinds any command from a key", idKeyInput::ArgCompletion_KeyName );
	cmdSystem->AddCommand( "unbindall", Key_Unbindall_f, CMD_FL_SYSTEM, "unbinds any commands from all keys" );
	cmdSystem->AddCommand( "listBinds", Key_ListBinds_f, CMD_FL_SYSTEM, "lists key bindings" );
}

/*
===================
idKeyInput::Shutdown
===================
*/
/*
====================
[EN] Shutdown: frees the keys[] array and sets the pointer to NULL.
[RU] Shutdown: освобождает массив keys[] и обнуляет указатель.
====================
*/
void idKeyInput::Shutdown( void ) {
	delete [] keys;
	keys = NULL;
}
