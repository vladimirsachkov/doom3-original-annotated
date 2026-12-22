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

// [EN] Include guard for the key input header. / [RU] Защита от повторного включения заголовка ввода клавиш.
#ifndef __KEYINPUT_H__
// [EN] Defines the include guard macro for the key input header. / [RU] Определяет макрос защиты от повторного включения заголовка ввода клавиш.
#define __KEYINPUT_H__

/*
===============================================================================

	Key Input

===============================================================================
*/

// these are the key numbers that are used by the key system
// normal keys should be passed as lowercased ascii
// Some high ascii (> 127) characters that are mapped directly to keys on
// western european keyboards are inserted in this table so that those keys
// are bindable (otherwise they get bound as one of the special keys in this
// table)
/*
[EN] keyNum_t: key numbers used by the key system. Normal keys are passed as lowercase ASCII codes; some high-ASCII characters (> 127) mapped directly on Western European keyboards are included so they can be bound. K_LAST_KEY must remain below 256.
[RU] keyNum_t: номера клавиш, используемые системой ввода. Обычные клавиши передаются как строчные ASCII-коды; некоторые символы с кодом > 127, напрямую отображаемые на западноевропейских клавиатурах, включены, чтобы их можно было назначить. K_LAST_KEY должен оставаться меньше 256.
*/
typedef enum {
	// [EN] Tab key. / [RU] Клавиша Tab.
	K_TAB = 9,
	// [EN] Enter (Return) key. / [RU] Клавиша Enter (Return).
	K_ENTER = 13,
	// [EN] Escape key. / [RU] Клавиша Escape.
	K_ESCAPE = 27,
	// [EN] Space bar. / [RU] Пробел.
	K_SPACE = 32,

	// [EN] Backspace key. / [RU] Клавиша Backspace (возврат).
	K_BACKSPACE = 127,

	// [EN] Command (Apple) key on Mac keyboards. / [RU] Клавиша Command (Apple) на клавиатурах Mac.
	K_COMMAND = 128,
	// [EN] Caps Lock key. / [RU] Клавиша Caps Lock.
	K_CAPSLOCK,
	// [EN] Scroll Lock key. / [RU] Клавиша Scroll Lock.
	K_SCROLL,
	// [EN] Power key. / [RU] Клавиша питания.
	K_POWER,
	// [EN] Pause/Break key. / [RU] Клавиша Pause/Break.
	K_PAUSE,

	// [EN] Up arrow key. / [RU] Стрелка вверх.
	K_UPARROW = 133,
	// [EN] Down arrow key. / [RU] Стрелка вниз.
	K_DOWNARROW,
	// [EN] Left arrow key. / [RU] Стрелка влево.
	K_LEFTARROW,
	// [EN] Right arrow key. / [RU] Стрелка вправо.
	K_RIGHTARROW,

	// The 3 windows keys
	// [EN] Left Windows key. / [RU] Левая клавиша Windows.
	K_LWIN = 137,
	// [EN] Right Windows key. / [RU] Правая клавиша Windows.
	K_RWIN,
	// [EN] Menu (context menu) key. / [RU] Клавиша Menu (контекстное меню).
	K_MENU,

	// [EN] Alt key. / [RU] Клавиша Alt.
	K_ALT = 140,
	// [EN] Ctrl key. / [RU] Клавиша Ctrl.
	K_CTRL,
	// [EN] Shift key. / [RU] Клавиша Shift.
	K_SHIFT,
	// [EN] Insert key. / [RU] Клавиша Insert.
	K_INS,
	// [EN] Delete key. / [RU] Клавиша Delete.
	K_DEL,
	// [EN] Page Down key. / [RU] Клавиша Page Down.
	K_PGDN,
	// [EN] Page Up key. / [RU] Клавиша Page Up.
	K_PGUP,
	// [EN] Home key. / [RU] Клавиша Home.
	K_HOME,
	// [EN] End key. / [RU] Клавиша End.
	K_END,

	// [EN] Function key F1. / [RU] Функциональная клавиша F1.
	K_F1 = 149,
	// [EN] Function key F2. / [RU] Функциональная клавиша F2.
	K_F2,
	// [EN] Function key F3. / [RU] Функциональная клавиша F3.
	K_F3,
	// [EN] Function key F4. / [RU] Функциональная клавиша F4.
	K_F4,
	// [EN] Function key F5. / [RU] Функциональная клавиша F5.
	K_F5,
	// [EN] Function key F6. / [RU] Функциональная клавиша F6.
	K_F6,
	// [EN] Function key F7. / [RU] Функциональная клавиша F7.
	K_F7,
	// [EN] Function key F8. / [RU] Функциональная клавиша F8.
	K_F8,
	// [EN] Function key F9. / [RU] Функциональная клавиша F9.
	K_F9,
	// [EN] Function key F10. / [RU] Функциональная клавиша F10.
	K_F10,
	// [EN] Function key F11. / [RU] Функциональная клавиша F11.
	K_F11,
	// [EN] Function key F12. / [RU] Функциональная клавиша F12.
	K_F12,
	// [EN] Inverted exclamation mark (¡). / [RU] Перевёрнутый восклицательный знак (¡).
	K_INVERTED_EXCLAMATION = 161,	// upside down !
	// [EN] Function key F13. / [RU] Функциональная клавиша F13.
	K_F13,
	// [EN] Function key F14. / [RU] Функциональная клавиша F14.
	K_F14,
	// [EN] Function key F15. / [RU] Функциональная клавиша F15.
	K_F15,

	// [EN] Keypad Home (7). / [RU] Home на цифровой клавиатуре (7).
	K_KP_HOME = 165,
	// [EN] Keypad up arrow (8). / [RU] Стрелка вверх на цифровой клавиатуре (8).
	K_KP_UPARROW,
	// [EN] Keypad Page Up (9). / [RU] Page Up на цифровой клавиатуре (9).
	K_KP_PGUP,
	// [EN] Keypad left arrow (4). / [RU] Стрелка влево на цифровой клавиатуре (4).
	K_KP_LEFTARROW,
	// [EN] Keypad digit 5. / [RU] Цифра 5 на цифровой клавиатуре.
	K_KP_5,
	// [EN] Keypad right arrow (6). / [RU] Стрелка вправо на цифровой клавиатуре (6).
	K_KP_RIGHTARROW,
	// [EN] Keypad End (1). / [RU] End на цифровой клавиатуре (1).
	K_KP_END,
	// [EN] Keypad down arrow (2). / [RU] Стрелка вниз на цифровой клавиатуре (2).
	K_KP_DOWNARROW,
	// [EN] Keypad Page Down (3). / [RU] Page Down на цифровой клавиатуре (3).
	K_KP_PGDN,
	// [EN] Keypad Enter key. / [RU] Клавиша Enter на цифровой клавиатуре.
	K_KP_ENTER,
	// [EN] Keypad Insert (0). / [RU] Insert на цифровой клавиатуре (0).
	K_KP_INS,
	// [EN] Keypad Delete (.). / [RU] Delete (точка) на цифровой клавиатуре.
	K_KP_DEL,
	// [EN] Keypad slash (/). / [RU] Косая черта (/) на цифровой клавиатуре.
	K_KP_SLASH,
	// [EN] Superscript two (²). / [RU] Верхний индекс 2 (²).
	K_SUPERSCRIPT_TWO = 178,		// superscript 2
	// [EN] Keypad minus (-). / [RU] Минус (-) на цифровой клавиатуре.
	K_KP_MINUS,
	// [EN] Acute accent (´). / [RU] Знак ударения (´).
	K_ACUTE_ACCENT = 180,			// accute accent
	// [EN] Keypad plus (+). / [RU] Плюс (+) на цифровой клавиатуре.
	K_KP_PLUS,
	// [EN] Keypad Num Lock. / [RU] Num Lock на цифровой клавиатуре.
	K_KP_NUMLOCK,
	// [EN] Keypad asterisk (*). / [RU] Звёздочка (*) на цифровой клавиатуре.
	K_KP_STAR,
	// [EN] Keypad equals (=). / [RU] Знак равенства (=) на цифровой клавиатуре.
	K_KP_EQUALS,

	// [EN] Masculine ordinal indicator (º). / [RU] Мужской порядковый индикатор (º).
	K_MASCULINE_ORDINATOR = 186,	
	// [RU] Перечисления K_MOUSE должны идти подряд (никаких символьных кодов между ними).
	// K_MOUSE enums must be contiguous (no char codes in the middle)
	// [EN] Mouse button 1. / [RU] Кнопка мыши 1.
	K_MOUSE1 = 187,
	// [EN] Mouse button 2. / [RU] Кнопка мыши 2.
	K_MOUSE2,
	// [EN] Mouse button 3. / [RU] Кнопка мыши 3.
	K_MOUSE3,
	// [EN] Mouse button 4. / [RU] Кнопка мыши 4.
	K_MOUSE4,
	// [EN] Mouse button 5. / [RU] Кнопка мыши 5.
	K_MOUSE5,
	// [EN] Mouse button 6. / [RU] Кнопка мыши 6.
	K_MOUSE6,
	// [EN] Mouse button 7. / [RU] Кнопка мыши 7.
	K_MOUSE7,
	// [EN] Mouse button 8. / [RU] Кнопка мыши 8.
	K_MOUSE8,

	// [EN] Mouse wheel scrolled down. / [RU] Колесо мыши прокручено вниз.
	K_MWHEELDOWN = 195,
	// [EN] Mouse wheel scrolled up. / [RU] Колесо мыши прокручено вверх.
	K_MWHEELUP,

	// [EN] Joystick button 1. / [RU] Кнопка джойстика 1.
	K_JOY1 = 197,
	// [EN] Joystick button 2. / [RU] Кнопка джойстика 2.
	K_JOY2,
	// [EN] Joystick button 3. / [RU] Кнопка джойстика 3.
	K_JOY3,
	// [EN] Joystick button 4. / [RU] Кнопка джойстика 4.
	K_JOY4,
	// [EN] Joystick button 5. / [RU] Кнопка джойстика 5.
	K_JOY5,
	// [EN] Joystick button 6. / [RU] Кнопка джойстика 6.
	K_JOY6,
	// [EN] Joystick button 7. / [RU] Кнопка джойстика 7.
	K_JOY7,
	// [EN] Joystick button 8. / [RU] Кнопка джойстика 8.
	K_JOY8,
	// [EN] Joystick button 9. / [RU] Кнопка джойстика 9.
	K_JOY9,
	// [EN] Joystick button 10. / [RU] Кнопка джойстика 10.
	K_JOY10,
	// [EN] Joystick button 11. / [RU] Кнопка джойстика 11.
	K_JOY11,
	// [EN] Joystick button 12. / [RU] Кнопка джойстика 12.
	K_JOY12,
	// [EN] Joystick button 13. / [RU] Кнопка джойстика 13.
	K_JOY13,
	// [EN] Joystick button 14. / [RU] Кнопка джойстика 14.
	K_JOY14,
	// [EN] Joystick button 15. / [RU] Кнопка джойстика 15.
	K_JOY15,
	// [EN] Joystick button 16. / [RU] Кнопка джойстика 16.
	K_JOY16,
	// [EN] Joystick button 17. / [RU] Кнопка джойстика 17.
	K_JOY17,
	// [EN] Joystick button 18. / [RU] Кнопка джойстика 18.
	K_JOY18,
	// [EN] Joystick button 19. / [RU] Кнопка джойстика 19.
	K_JOY19,
	// [EN] Joystick button 20. / [RU] Кнопка джойстика 20.
	K_JOY20,
	// [EN] Joystick button 21. / [RU] Кнопка джойстика 21.
	K_JOY21,
	// [EN] Joystick button 22. / [RU] Кнопка джойстика 22.
	K_JOY22,
	// [EN] Joystick button 23. / [RU] Кнопка джойстика 23.
	K_JOY23,
	// [EN] Joystick button 24. / [RU] Кнопка джойстика 24.
	K_JOY24,
	// [EN] Joystick button 25. / [RU] Кнопка джойстика 25.
	K_JOY25,
	// [EN] Joystick button 26. / [RU] Кнопка джойстика 26.
	K_JOY26,
	// [EN] Joystick button 27. / [RU] Кнопка джойстика 27.
	K_JOY27,
	// [EN] Lowercase a with grave accent (à). / [RU] Строчная «a» с грависом (à).
	K_GRAVE_A = 224,	// lowercase a with grave accent
	// [EN] Joystick button 28. / [RU] Кнопка джойстика 28.
	K_JOY28,
	// [EN] Joystick button 29. / [RU] Кнопка джойстика 29.
	K_JOY29,
	// [EN] Joystick button 30. / [RU] Кнопка джойстика 30.
	K_JOY30,
	// [EN] Joystick button 31. / [RU] Кнопка джойстика 31.
	K_JOY31,
	// [EN] Joystick button 32. / [RU] Кнопка джойстика 32.
	K_JOY32,

	// [EN] Auxiliary key 1. / [RU] Вспомогательная клавиша 1.
	K_AUX1 = 230,
	// [EN] Lowercase c with cedilla (ç). / [RU] Строчная «c» с седилью (ç).
	K_CEDILLA_C = 231,	// lowercase c with Cedilla
	// [EN] Lowercase e with grave accent (è). / [RU] Строчная «e» с грависом (è).
	K_GRAVE_E = 232,	// lowercase e with grave accent
	// [EN] Auxiliary key 2. / [RU] Вспомогательная клавиша 2.
	K_AUX2,
	// [EN] Auxiliary key 3. / [RU] Вспомогательная клавиша 3.
	K_AUX3,
	// [EN] Auxiliary key 4. / [RU] Вспомогательная клавиша 4.
	K_AUX4,
	// [EN] Lowercase i with grave accent (ì). / [RU] Строчная «i» с грависом (ì).
	K_GRAVE_I = 236,	// lowercase i with grave accent
	// [EN] Auxiliary key 5. / [RU] Вспомогательная клавиша 5.
	K_AUX5,
	// [EN] Auxiliary key 6. / [RU] Вспомогательная клавиша 6.
	K_AUX6,
	// [EN] Auxiliary key 7. / [RU] Вспомогательная клавиша 7.
	K_AUX7,
	// [EN] Auxiliary key 8. / [RU] Вспомогательная клавиша 8.
	K_AUX8,
	// [EN] Lowercase n with tilde (ñ). / [RU] Строчная «n» с тильдой (ñ).
	K_TILDE_N = 241,	// lowercase n with tilde
	// [EN] Lowercase o with grave accent (ò). / [RU] Строчная «o» с грависом (ò).
	K_GRAVE_O = 242,	// lowercase o with grave accent
	// [EN] Auxiliary key 9. / [RU] Вспомогательная клавиша 9.
	K_AUX9,
	// [EN] Auxiliary key 10. / [RU] Вспомогательная клавиша 10.
	K_AUX10,
	// [EN] Auxiliary key 11. / [RU] Вспомогательная клавиша 11.
	K_AUX11,
	// [EN] Auxiliary key 12. / [RU] Вспомогательная клавиша 12.
	K_AUX12,
	// [EN] Auxiliary key 13. / [RU] Вспомогательная клавиша 13.
	K_AUX13,
	// [EN] Auxiliary key 14. / [RU] Вспомогательная клавиша 14.
	K_AUX14,
	// [EN] Lowercase u with grave accent (ù). / [RU] Строчная «u» с грависом (ù).
	K_GRAVE_U = 249,	// lowercase u with grave accent
	// [EN] Auxiliary key 15. / [RU] Вспомогательная клавиша 15.
	K_AUX15,
	// [EN] Auxiliary key 16. / [RU] Вспомогательная клавиша 16.
	K_AUX16,

	// [EN] Print Screen / SysRq key. / [RU] Клавиша Print Screen / SysRq.
	K_PRINT_SCR	= 252,	// SysRq / PrintScr
	// [EN] Right Alt key (AltGr on some layouts). / [RU] Правая клавиша Alt (AltGr в некоторых раскладках).
	K_RIGHT_ALT = 253,	// used by some languages as "Alt-Gr"
	// [EN] Sentinel for the last key number; must remain below 256. / [RU] Маркер последнего номера клавиши; должен оставаться меньше 256.
	K_LAST_KEY  = 254	// this better be < 256!
} keyNum_t;


/*
[EN] idKeyInput: static helper class that owns the per-key state table and key-to-command bindings. All methods operate on process-wide static data.
[RU] idKeyInput: статический вспомогательный класс, хранящий таблицу состояний клавиш и привязки клавиш к командам. Все методы работают с глобальными статическими данными.
*/
class idKeyInput {
public:
	/*
	===================
	[EN] idKeyInput::Init: Allocates the per-key state table (keys[]) and registers the bind/unbind console commands.
	[RU] idKeyInput::Init: Выделяет таблицу состояний клавиш (keys[]) и регистрирует консольные команды bind/unbind.
	===================
	*/
	static void			Init( void );
	/*
	===================
	[EN] idKeyInput::Shutdown: Destroys the key state table and sets the keys pointer to NULL.
	[RU] idKeyInput::Shutdown: Уничтожает таблицу состояний клавиш и сбрасывает указатель keys в NULL.
	===================
	*/
	static void			Shutdown( void );

	/*
	===================
	[EN] idKeyInput::ArgCompletion_KeyName: Console argument-completion callback that reports all valid key names (single unnamed characters and named keys) for the command being completed.
	[RU] idKeyInput::ArgCompletion_KeyName: Колбэк автодополнения аргументов консольной команды, перечисляющий все допустимые имена клавиш (одиночные безымянные символы и именованные клавиши) для дополняемой команды.
	@param args [EN] Command arguments supplied by the command system. [RU] Аргументы команды, переданные системой команд.
	@param callback [EN] Function called with each candidate string; its parameter `s` receives the generated candidate text. [RU] Функция, вызываемая для каждой строки-кандидата; её параметр `s` получает сформированный текст кандидата.
	===================
	*/
	static void			ArgCompletion_KeyName( const idCmdArgs &args, void(*callback)( const char *s ) );
	/*
	===================
	[EN] idKeyInput::PreliminaryKeyEvent: Records the global up/down state for a key before normal event processing; on key press it also feeds the legacy cheat-code detector.
	[RU] idKeyInput::PreliminaryKeyEvent: Запоминает глобальное состояние нажатия/отпускания клавиши до обычной обработки события; при нажатии также передаёт клавишу в устаревший детектор чит-кодов.
	@param keyNum [EN] Key number (index into keys[]). [RU] Номер клавиши (индекс в keys[]).
	@param down [EN] True when the key was pressed, false when released. [RU] true при нажатии клавиши, false при отпускании.
	===================
	*/
	static void			PreliminaryKeyEvent( int keyNum, bool down );
	/*
	===================
	[EN] idKeyInput::IsDown: Returns true while the given key is held down; returns false for keyNum == -1.
	[RU] idKeyInput::IsDown: Возвращает true, пока указанная клавиша удерживается; возвращает false для keyNum == -1.
	@param keyNum [EN] Key number to test. [RU] Номер проверяемой клавиши.
	@return [EN] True if the key is down. [RU] true, если клавиша нажата.
	===================
	*/
	static bool			IsDown( int keyNum );
	/*
	===================
	[EN] idKeyInput::GetUsercmdAction: Returns the cached async usercmd action identifier of the key's current binding, or 0 if the binding is not used by async usercmd generation.
	[RU] idKeyInput::GetUsercmdAction: Возвращает кэшированный идентификатор действия асинхронного usercmd для текущей привязки клавиши или 0, если привязка не используется асинхронным генератором.
	@param keyNum [EN] Key number whose action is queried. [RU] Номер клавиши, для которой запрашивается действие.
	@return [EN] Action identifier stored for the key. [RU] Идентификатор действия, сохранённый для клавиши.
	===================
	*/
	static int			GetUsercmdAction( int keyNum );
	/*
	===================
	[EN] idKeyInput::GetOverstrikeMode: Returns the global overstrike (replace) mode flag used while typing.
	[RU] idKeyInput::GetOverstrikeMode: Возвращает глобальный флаг режима замены (overstrike), используемый при вводе текста.
	@return [EN] True when overstrike mode is enabled. [RU] true, если режим замены включён.
	===================
	*/
	static bool			GetOverstrikeMode( void );
	/*
	===================
	[EN] idKeyInput::SetOverstrikeMode: Sets the global overstrike (replace) mode flag.
	[RU] idKeyInput::SetOverstrikeMode: Устанавливает глобальный флаг режима замены (overstrike).
	@param state [EN] New overstrike mode value. [RU] Новое значение режима замены.
	===================
	*/
	static void			SetOverstrikeMode( bool state );
	/*
	===================
	[EN] idKeyInput::ClearStates: Releases all keys in the state table and calls usercmdGen->Clear() to reset command state.
	[RU] idKeyInput::ClearStates: Сбрасывает нажатие всех клавиш в таблице состояний и вызывает usercmdGen->Clear() для сброса состояния команд.
	===================
	*/
	static void			ClearStates( void );
	/*
	===================
	[EN] idKeyInput::StringToKeyNum: Converts a key name, a single character, or a 0xNN hex code into a key number.
	[RU] idKeyInput::StringToKeyNum: Преобразует имя клавиши, одиночный символ или hex-код 0xNN в номер клавиши.
	@param str [EN] Key name, single character, or hex string to parse. [RU] Имя клавиши, одиночный символ или hex-строка для разбора.
	@return [EN] Key number, or -1 if str is NULL, empty, or unrecognized. [RU] Номер клавиши или -1, если строка NULL, пуста или не распознана.
	===================
	*/
	static int			StringToKeyNum( const char *str );
	/*
	===================
	[EN] idKeyInput::KeyNumToString: Converts a key number to a string: a literal character, a named key (optionally localized via the language dictionary), or a 0xNN hex code. Uses an internal static buffer.
	[RU] idKeyInput::KeyNumToString: Преобразует номер клавиши в строку: буквенный символ, именованную клавишу (при необходимости локализованную через словарь языка) или hex-код 0xNN. Использует внутренний статический буфер.
	@param keyNum [EN] Key number to convert. [RU] Номер клавиши для преобразования.
	@param localized [EN] When true, named keys are returned as localized strings where available and high-ASCII characters are returned literally. [RU] Если true, именованные клавиши возвращаются локализованными строками при наличии перевода, а символы high-ASCII возвращаются как есть.
	@return [EN] Pointer to a static string, or an error marker for invalid key numbers. [RU] Указатель на статическую строку или маркер ошибки для недопустимых номеров.
	===================
	*/
	static const char *	KeyNumToString( int keyNum, bool localized );

	/*
	===================
	[EN] idKeyInput::SetBinding: Assigns a command string to a key, clears current usercmd state, resolves the async usercmd action for the new binding, and marks archive cvars modified. Does nothing for keyNum == -1.
	[RU] idKeyInput::SetBinding: Назначает командную строку клавише, сбрасывает текущее состояние usercmd, определяет действие асинхронного usercmd для новой привязки и помечает архивные cvar изменёнными. Ничего не делает при keyNum == -1.
	@param keyNum [EN] Key number whose binding is changed. [RU] Номер клавиши, чья привязка изменяется.
	@param binding [EN] New binding text (empty string removes the binding). [RU] Новый текст привязки (пустая строка удаляет привязку).
	===================
	*/
	static void			SetBinding( int keyNum, const char *binding );
	/*
	===================
	[EN] idKeyInput::GetBinding: Returns the binding text assigned to a key, or an empty string for keyNum == -1.
	[RU] idKeyInput::GetBinding: Возвращает текст привязки, назначенный клавише, или пустую строку при keyNum == -1.
	@param keyNum [EN] Key number to query. [RU] Номер клавиши для запроса.
	@return [EN] Binding string. [RU] Строка привязки.
	===================
	*/
	static const char *	GetBinding( int keyNum );
	/*
	===================
	[EN] idKeyInput::UnbindBinding: Removes all key bindings whose command matches bind (case-insensitive).
	[RU] idKeyInput::UnbindBinding: Удаляет все привязки клавиш, команда которых совпадает с bind (без учёта регистра).
	@param bind [EN] Binding command string to remove. [RU] Строка команды привязки для удаления.
	@return [EN] True if at least one binding was removed. [RU] true, если была удалена хотя бы одна привязка.
	===================
	*/
	static bool			UnbindBinding( const char *bind );
	/*
	===================
	[EN] idKeyInput::NumBinds: Counts how many keys are bound to the given command string (case-insensitive).
	[RU] idKeyInput::NumBinds: Считает, сколько клавиш привязано к заданной командной строке (без учёта регистра).
	@param binding [EN] Binding command string to count. [RU] Строка команды привязки для подсчёта.
	@return [EN] Number of bound keys. [RU] Количество привязанных клавиш.
	===================
	*/
	static int			NumBinds( const char *binding );
	/*
	===================
	[EN] idKeyInput::ExecKeyBinding: Queues the command bound to a key for execution via cmdSystem; returns false without queueing if the binding is an async usercmd action.
	[RU] idKeyInput::ExecKeyBinding: Ставит в очередь на выполнение через cmdSystem команду, привязанную к клавише; возвращает false без постановки в очередь, если привязка является действием асинхронного usercmd.
	@param keyNum [EN] Key number whose binding should be executed. [RU] Номер клавиши, чью привязку нужно выполнить.
	@return [EN] False if the binding is an async usercmd action; true otherwise. [RU] false, если привязка — действие асинхронного usercmd; иначе true.
	===================
	*/
	static bool			ExecKeyBinding( int keyNum );
	/*
	===================
	[EN] idKeyInput::KeysFromBinding: Returns a lowercase localized list of key names bound to the given command, separated by the localized separator, or the localized 'not bound' string when none match. Uses an internal static buffer.
	[RU] idKeyInput::KeysFromBinding: Возвращает строчный локализованный список имён клавиш, привязанных к заданной команде, разделённых локализованным разделителем, или локализованную строку «не назначено», если совпадений нет. Использует внутренний статический буфер.
	@param bind [EN] Binding command string to look up. [RU] Строка команды привязки для поиска.
	@return [EN] Localized key name list string. [RU] Строка локализованного списка имён клавиш.
	===================
	*/
	static const char *	KeysFromBinding( const char *bind );
	/*
	===================
	[EN] idKeyInput::BindingFromKey: Returns the binding string attached to the key identified by its name; returns NULL if key is not a valid key name.
	[RU] idKeyInput::BindingFromKey: Возвращает строку привязки клавиши, заданной её именем; возвращает NULL, если имя клавиши недопустимо.
	@param key [EN] Key name string. [RU] Строка имени клавиши.
	@return [EN] Binding text or NULL for an invalid key name. [RU] Текст привязки или NULL для недопустимого имени клавиши.
	===================
	*/
	static const char *	BindingFromKey( const char *key );
	/*
	===================
	[EN] idKeyInput::KeyIsBoundTo: Returns true if the given key is bound to binding (case-insensitive); returns false for out-of-range key numbers.
	[RU] idKeyInput::KeyIsBoundTo: Возвращает true, если указанная клавиша привязана к binding (без учёта регистра); возвращает false для номеров вне диапазона.
	@param keyNum [EN] Key number to check. [RU] Номер проверяемой клавиши.
	@param binding [EN] Binding command string to compare. [RU] Строка команды привязки для сравнения.
	@return [EN] True if the key is bound to the command. [RU] true, если клавиша привязана к команде.
	===================
	*/
	static bool			KeyIsBoundTo( int keyNum, const char *binding );
	/*
	===================
	[EN] idKeyInput::WriteBindings: Writes unbindall followed by bind commands for every bound key to the given file, quoting/escaping keys and commands.
	[RU] idKeyInput::WriteBindings: Записывает unbindall, а затем команды bind для каждой назначенной клавиши в указанный файл с корректным экранированием ключей и команд.
	@param f [EN] Destination file to write bindings to. [RU] Файл назначения для записи привязок.
	===================
	*/
	static void			WriteBindings( idFile *f );
};

// [EN] End of the key input header include guard. / [RU] Конец защиты от повторного включения заголовка ввода клавиш.
#endif /* !__KEYINPUT_H__ */
