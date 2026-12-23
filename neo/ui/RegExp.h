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
=============================================================================
[EN] File overview (RegExp.h): GUI expression registers. Each register binds a
     named GUI variable (idWinVar) to up to four float slots used by expressions
     and GUI scripts. Menus and HUD use them to display health, ammo, text and
     other values; the 3D game world is not modified directly.
[RU] Обзор файла (RegExp.h): регистры выражений GUI. Каждый регистр привязывает
     именованную переменную GUI (idWinVar) к до четырём float-слотам, которые
     используют выражения и скрипты GUI. Меню и HUD показывают через них
     здоровье, патроны, текст и другое; 3D-мир игры напрямую не меняется.
=============================================================================
*/
#ifndef __REGEXP_H__
#define __REGEXP_H__

// [EN] Forward declaration: idWindow is the GUI window whose variables are bound to registers.
// [RU] Предварительное объявление: idWindow — окно GUI, чьи переменные привязываются к регистрам.
class idWindow;
// [EN] Forward declaration: idWinVar is the GUI variable object stored inside a register.
// [RU] Предварительное объявление: idWinVar — объект переменной GUI, хранимый в регистре.
class idWinVar;

/*
====================
idRegister
[EN] One named GUI register: binds a widget variable (var) to float slots in
     the global GUI expression array, converts values according to REGTYPE, and
     can be saved to demo/save files. Controls menus/HUD, not the 3D world.
[RU] Один именованный регистр GUI: привязывает переменную виджета (var) к
     float-слотам глобального массива выражений GUI, преобразует значения по
     REGTYPE и умеет сохраняться в демо/сохранения. Управляет меню/HUD, а не
     3D-миром.
====================
*/
class idRegister {
public:
	// [EN] Default constructor: empty body; fields must be set later before use. / [RU] Конструктор по умолчанию: пустое тело; поля нужно задать позже до использования.
						idRegister();
	/*
	[EN] Creates a register with name p and type t, copies the slot count into
	     regCount, disables STRING registers initially and clears the variable pointer.
	[RU] Создаёт регистр с именем p и типом t, копирует число слотов в regCount,
	     изначально отключает STRING-регистры и обнуляет указатель на переменную.
	@param p [EN] Register name used by GUI scripts / [RU] Имя регистра для скриптов GUI
	@param t [EN] Type index from REGTYPE (checked by assert) / [RU] Индекс типа из REGTYPE (проверяется assert)
	*/
						idRegister( const char *p, int t );

	/* [EN] Register value types: VEC4 (4 floats), FLOAT, BOOL, INT, STRING (bound to a string variable; 0 float slots), VEC2 (2), VEC3 (3), RECTANGLE (x,y,w,h in 4 floats); NUMTYPES is the number of types and must stay last. [RU] Типы значений регистров: VEC4 (4 float), FLOAT, BOOL, INT, STRING (привязан к строковой переменной; 0 float-слотов), VEC2 (2), VEC3 (3), RECTANGLE (x,y,w,h в 4 float); NUMTYPES — число типов, должен оставаться последним. */
	enum REGTYPE { VEC4 = 0, FLOAT, BOOL, INT, STRING, VEC2, VEC3, RECTANGLE, NUMTYPES } ;
	// [EN] Static table with the number of float slots for each REGTYPE; e.g. VEC4 uses 4 slots, STRING uses 0.
	// [RU] Статическая таблица числа float-слотов для каждого REGTYPE; например VEC4 занимает 4 слота, STRING — 0.
	static int REGCOUNT[NUMTYPES];

	// [EN] Whether this register is enabled for synchronization; disabled registers are ignored by SetToRegs/GetFromRegs.
	// [RU] Включён ли регистр для синхронизации; отключённые регистры игнорируются в SetToRegs/GetFromRegs.
	bool				enabled;
	// [EN] Value type from REGTYPE; stored as short to save space, selects how the bound variable is converted.
	// [RU] Тип значения из REGTYPE; хранится как short для экономии памяти и выбирает способ преобразования переменной.
	short				type;
	// [EN] Register name as declared in a GUI script; used for lookup and debugging.
	// [RU] Имя регистра из скрипта GUI; используется для поиска и отладки.
	idStr				name;
	// [EN] Number of float slots occupied in the global GUI register array (copied from REGCOUNT[type]).
	// [RU] Число float-слотов, занимаемых в глобальном массиве регистров GUI (копия REGCOUNT[type]).
	int					regCount;
	// [EN] Indices of the float slots in the global GUI register array; unsigned short keeps the structure small.
	// [RU] Индексы float-слотов в глобальном массиве регистров GUI; unsigned short уменьшает размер структуры.
	unsigned short		regs[4];
	// [EN] GUI variable bound to this register; its value is copied to/from the slots (NULL until fixed up).
	// [RU] Переменная GUI, привязанная к регистру; её значение копируется в слоты и обратно (NULL до привязки).
	idWinVar *			var;

	/*
	[EN] Copies the bound GUI variable value into the global float register array
	     (health, ammo, text position, color, etc.) so expressions/scripts can use it.
	     This changes what menus and HUD can display, not gameplay logic itself.
	[RU] Копирует значение привязанной переменной GUI в глобальный массив float-
	     регистров (здоровье, патроны, позицию текста, цвет и т.п.), чтобы выражения
	     и скрипты могли его использовать. Меняет то, что показывают меню и HUD, а не
	     игровую логику.
	@param registers [EN] Global float register array to fill / [RU] Глобальный массив float-регистров для заполнения
	*/
	void				SetToRegs( float *registers );
	/*
	[EN] Reads values from the global float register array back into the bound GUI
	     variable, updating the on-screen menu/HUD widget after script evaluation.
	[RU] Читает значения из глобального массива float-регистров обратно в связанную
	     переменную GUI, обновляя виджет меню/HUD на экране после вычисления скрипта.
	@param registers [EN] Source float register array / [RU] Исходный массив float-регистров
	*/
	void				GetFromRegs( float *registers );
	/*
	[EN] Copies the register's slot indices from another register so both point to
	     the same GUI value slots; used when GUI variables are aliased.
	[RU] Копирует индексы слотов из другого регистра, чтобы оба указывали на одни
	     и те же слоты GUI; используется при создании псевдонимов переменных GUI.
	@param src [EN] Source register / [RU] Исходный регистр
	*/
	void				CopyRegs( idRegister *src );
	/* [EN] Changes whether the register is synchronized; disabled registers do not update the HUD/menu. [RU] Меняет, синхронизируется ли регистр; отключённые не обновляют HUD/меню. @param b [EN] New state / [RU] Новое состояние */
	void				Enable( bool b ) { enabled = b; }
	// [EN] Reads this register (name, type, value) from a recorded demo so playback reproduces HUD/menu values. / [RU] Читает регистр (имя, тип, значение) из записи демо, чтобы проигрывание воспроизвело значения HUD/меню. / @param f [EN] Demo file / [RU] Файл демо
	void				ReadFromDemoFile( idDemoFile *f );
	// [EN] Writes this register (name, type, value) into a demo recording for later playback. / [RU] Записывает регистр (имя, тип, значение) в запись демо для последующего проигрывания. / @param f [EN] Demo file / [RU] Файл демо
	void				WriteToDemoFile( idDemoFile *f );
	// [EN] Saves this register's state into a savegame so a loaded game restores the same GUI/menu values. / [RU] Сохраняет состояние регистра в сохранение, чтобы загруженная игра восстановила те же значения GUI/меню. / @param savefile [EN] Save file / [RU] Файл сохранения
	void				WriteToSaveGame( idFile *savefile );
	// [EN] Restores this register's state from a savegame, reapplying the saved GUI/menu values. / [RU] Восстанавливает состояние регистра из сохранения, возвращая сохранённые значения GUI/меню. / @param savefile [EN] Save file / [RU] Файл сохранения
	void				ReadFromSaveGame( idFile *savefile );
};

// [EN] Inline definitions of idRegister methods follow; see the class comment above for their roles. / [RU] Далее идут inline-определения методов idRegister; их назначение описано в комментарии к классу выше.
ID_INLINE idRegister::idRegister( void ) {
}
// [EN] Default constructor body: intentionally empty; the caller must initialize the register fields. / [RU] Тело конструктора по умолчанию: намеренно пустое; вызывающий должен сам заполнить поля регистра.

// [EN] Parameterized constructor: decodes the name/type, asserts the type range and disables STRING bindings until a string variable is attached. / [RU] Параметризованный конструктор: принимает имя/тип, проверяет диапазон типа через assert и отключает STRING-привязку до подключения строковой переменной.
ID_INLINE idRegister::idRegister( const char *p, int t ) {
	name = p;
	type = t;
	assert( t >= 0 && t < NUMTYPES );
	regCount = REGCOUNT[t];
	enabled = ( type == STRING ) ? false : true;
	var = NULL;
};

// [EN] Copies all four slot indices from another register; keeps both registers synchronized to the same GUI values. / [RU] Копирует все четыре индекса слотов из другого регистра; оба регистра синхронизируются с одними и теми же значениями GUI.
ID_INLINE void idRegister::CopyRegs( idRegister *src ) {
	regs[0] = src->regs[0];
	regs[1] = src->regs[1];
	regs[2] = src->regs[2];
	regs[3] = src->regs[3];
}

/*
====================
idRegisterList
[EN] Owns all GUI expression registers of a window/interface. It adds
     registers from parsed .gui declarations or code, finds them and
     synchronizes them with the global float register array, demo files and
     savegames. Affects menus/HUD state only, not the 3D game world.
[RU] Владеет всеми регистрами выражений GUI окна/интерфейса. Добавляет
     регистры из разобранных .gui-объявлений или кода, ищет их и синхронизирует
     с глобальным массивом float-регистров, демо-файлами и сохранениями. Влияет
     только на состояние меню/HUD, а не на 3D-мир игры.
====================
*/
class idRegisterList {
public:

	// [EN] Constructor: sets up small growth step (4) for the register list and hash index used for fast name lookup. / [RU] Конструктор: задаёт шаг роста (4) для списка регистров и хэш-индекс для быстрого поиска по имени.
						idRegisterList();
	// [EN] Destructor: does not delete pointers here; Reset or owner cleanup releases registers. / [RU] Деструктор: сам указатели не удаляет; регистры освобождаются через Reset или при очистке владельцем.
						~idRegisterList();

	/*
	[EN] Adds or updates a register parsed from a .gui script: reads the name,
	     type, initial expression or string and binds the window variable. Makes a
	     menu/HUD value available to GUI scripts.
	[RU] Добавляет или обновляет регистр, разобранный из .gui-скрипта: читает имя,
	     тип, начальное выражение или строку и привязывает переменную окна. Делает
	     значение меню/HUD доступным скриптам GUI.
	@param name [EN] Register name / [RU] Имя регистра
	@param type [EN] REGTYPE value / [RU] Тип из REGTYPE
	@param src [EN] Parser at the initial value/expression / [RU] Парсер на начальном значении/выражении
	@param win [EN] Owning GUI window / [RU] Окно GUI-владелец
	@param var [EN] Widget variable to bind to this register / [RU] Переменная виджета для привязки
	*/
	void				AddReg( const char *name, int type, idParser *src, idWindow *win, idWinVar *var );
	/*
	[EN] Adds a register with explicit initial idVec4 values and binds it to a GUI
	     variable; used for registers created by engine code instead of .gui files.
	[RU] Добавляет регистр с явными начальными значениями idVec4 и привязывает его
	     к переменной GUI; используется для регистров, созданных кодом движка, а не
	     .gui-файлами.
	@param name [EN] Register name / [RU] Имя регистра
	@param type [EN] REGTYPE value / [RU] Тип из REGTYPE
	@param data [EN] Initial vector components / [RU] Начальные компоненты вектора
	@param win [EN] Owning GUI window / [RU] Окно GUI-владелец
	@param var [EN] Widget variable to bind / [RU] Переменная виджета для привязки
	*/
	void				AddReg( const char *name, int type, idVec4 data, idWindow *win, idWinVar *var );

	/*
	[EN] Finds a register by name using the hash index; NULL means the GUI script
	     references a register that does not exist (the operation has no effect).
	[RU] Находит регистр по имени через хэш-индекс; NULL означает, что скрипт GUI
	     ссылается на несуществующий регистр (операция не даст эффекта).
	@param name [EN] Register name (case-insensitive) / [RU] Имя регистра (без учёта регистра)
	@return [EN] Register pointer or NULL / [RU] Указатель на регистр или NULL
	*/
	idRegister *		FindReg( const char *name );
	// [EN] Copies every enabled register's variable value into the global float register array before GUI evaluation; affects HUD/menu contents. / [RU] Копирует значения всех включённых регистров в глобальный массив float-регистров перед вычислением GUI; влияет на содержимое HUD/меню. / @param registers [EN] Global GUI register array / [RU] Глобальный массив регистров GUI
	void				SetToRegs( float *registers );
	// [EN] Reads every register from the global float register array back into its GUI variable after evaluation; updates widgets shown in menus/HUD. / [RU] Читает все регистры из глобального массива float-регистров обратно в переменные GUI после вычисления; обновляет виджеты меню/HUD. / @param registers [EN] Global GUI register array / [RU] Глобальный массив регистров GUI
	void				GetFromRegs( float *registers );
	// [EN] Deletes all registers and clears the hash index; used when a GUI is reloaded, resetting menu/HUD script bindings. / [RU] Удаляет все регистры и очищает хэш-индекс; вызывается при перезагрузке GUI, сбрасывая привязки скриптов меню/HUD.
	void				Reset();
	// [EN] Reads the whole register list from a demo recording so demo playback reproduces GUI/menu values. / [RU] Читает весь список регистров из записи демо, чтобы проигрывание воспроизвело значения GUI/меню. / @param f [EN] Demo file being read / [RU] Файл демо для чтения
	void				ReadFromDemoFile( idDemoFile *f );
	// [EN] Writes all registers to a demo recording for later playback. / [RU] Записывает все регистры в запись демо для последующего проигрывания. / @param f [EN] Demo file being written / [RU] Файл демо для записи
	void				WriteToDemoFile( idDemoFile *f );
	// [EN] Saves all registers to a savegame so loading restores the same menu/HUD values. / [RU] Сохраняет все регистры в сохранение, чтобы загрузка вернула те же значения меню/HUD. / @param savefile [EN] Save file / [RU] Файл сохранения
	void				WriteToSaveGame( idFile *savefile );
	// [EN] Restores all registers from a savegame, returning the saved menu/HUD state. / [RU] Восстанавливает все регистры из сохранения, возвращая сохранённое состояние меню/HUD. / @param savefile [EN] Save file / [RU] Файл сохранения
	void				ReadFromSaveGame( idFile *savefile );

private:
	// [EN] Owned pointers to registers; each pointer is deleted in Reset. / [RU] Принадлежащие списку указатели на регистры; каждый удаляется в Reset.
	idList<idRegister*>	regs;
	// [EN] Hash index from register name to its position in regs[] for fast lookups. / [RU] Хэш-индекс от имени регистра к позиции в regs[] для быстрого поиска.
	idHashIndex			regHash;
};

// [EN] Inline constructor: configures list and hash granularity and pre-clears the hash table for 32-register/4-bucket sizing. / [RU] Inline-конструктор: настраивает шаг списка и хэша и заранее очищает хэш-таблицу под размер 32 регистра/4 корзины.
ID_INLINE idRegisterList::idRegisterList() {
	regs.SetGranularity( 4 );
	regHash.SetGranularity( 4 );
	regHash.Clear( 32, 4 );
}

// [EN] Inline destructor: intentionally empty; call Reset to delete owned register objects. / [RU] Inline-деструктор: намеренно пустой; для удаления объектов регистров вызовите Reset.
ID_INLINE idRegisterList::~idRegisterList() {
}

// [EN] End of GUI register header include guard. / [RU] Конец стража включения заголовка регистров GUI.
#endif /* !__REGEXP_H__ */
