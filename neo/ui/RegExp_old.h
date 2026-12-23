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
[EN] File overview (RegExp_old.h): legacy GUI register system. A GUI script
     declares named registers (variables) of several types; their values are
     stored in float slots and used by window scripts/HUD/menus to control what
     the player sees. This older header keeps the register logic local to GUI.
[RU] Обзор файла (RegExp_old.h): старая система регистров GUI. Скрипт
     интерфейса объявляет именованные регистры (переменные) разных типов;
     значения хранятся в float-слотах и используются скриптами окон/HUD/меню,
     чтобы управлять тем, что видит игрок. Этот старый заголовок держит логику
     регистров внутри GUI.
=============================================================================
*/
#ifndef REGEXP_H_
#define REGEXP_H_

// [EN] Forward declaration: idWindow is the GUI window that uses registers and evaluates expressions.
// [RU] Предварительное объявление: idWindow — окно GUI, которое использует регистры и вычисляет выражения.
class idWindow;

/*
====================
idRegister
[EN] One named GUI register: holds a value in up to four float slots, knows
     its type, whether scripts may use it, and how to copy values to/from the
     GUI register array. Affects menus/HUD and GUI scripts, not the 3D world.
[RU] Один именованный регистр GUI: хранит значение в до четырёх float-слотах,
     знает свой тип, разрешён ли он скриптам и как копировать значения в
     массив регистров GUI и обратно. Влияет на меню/HUD и скрипты GUI, но не
     на 3D-мир напрямую.
====================
*/
class idRegister {
public:
	// [EN] Default constructor: leaves fields uninitialized; used when the caller fills them later.
	// [RU] Конструктор по умолчанию: поля не инициализирует; применяется, когда вызывающий заполнит их позже.
	idRegister() {};
	/*
	[EN] Creates a register named p of type t, copies the float-slot count for t
	     into regCount and enables it (STRING registers start disabled). An assert
	     checks that t is inside REGTYPE; a wrong type aborts in debug builds.
	[RU] Создаёт регистр с именем p и типом t, копирует число float-слотов для t
	     в regCount и включает регистр (STRING-регистры стартуют отключёнными).
	     assert проверяет, что t внутри REGTYPE; при ошибке в debug-сборке будет
	     остановка.
	@param p [EN] Register name as written in a GUI script / [RU] Имя регистра, как в скрипте GUI
	@param t [EN] Type index from REGTYPE (0..NUMTYPES-1) / [RU] Индекс типа из REGTYPE (0..NUMTYPES-1)
	*/
	idRegister(const char *p, int t) {
		name = p;
		type = t;
		assert(t >= 0 && t < NUMTYPES);
		regCount = REGCOUNT[t];
		enabled = (type == STRING) ? false : true;
	};
	// [EN] Whether this register is active and copied to/from the GUI register array; STRING registers start false.
	// [RU] Активен ли регистр и участвует ли он в копировании в массив регистров GUI и обратно; STRING-регистры начинаются с false.
	bool enabled;
	// [EN] Value kind from REGTYPE; defines how regs[] is interpreted (vectors, scalar, bool, int, string).
	// [RU] Вид значения из REGTYPE; определяет, как трактовать regs[] (векторы, число, bool, int, строка).
	int type;
	// [EN] Number of float slots this register occupies in the global GUI register array (REGCOUNT[type]).
	// [RU] Сколько float-слотов занимает регистр в глобальном массиве регистров GUI (REGCOUNT[type]).
	int regCount;
	/* [EN] Register value types: VEC4 (4 floats), FLOAT, BOOL, INT, STRING (stored in a string variable, outside the float array), VEC2 (2), VEC3 (3); NUMTYPES is the count and must stay last. [RU] Типы значений регистров: VEC4 (4 float), FLOAT, BOOL, INT, STRING (хранится в строковой переменной, вне массива float), VEC2 (2), VEC3 (3); NUMTYPES — количество и должен оставаться последним. */
	enum REGTYPE { VEC4 = 0, FLOAT, BOOL, INT, STRING, VEC2, VEC3, NUMTYPES } ;
	// [EN] Static table with the number of float slots for each REGTYPE, indexed by type.
	// [RU] Статическая таблица числа float-слотов для каждого REGTYPE, индекс — тип.
	static int REGCOUNT[NUMTYPES];
	// [EN] Register name as written in GUI scripts; used for lookups and error messages.
	// [RU] Имя регистра, как оно записано в скриптах GUI; используется для поиска и сообщений об ошибках.
	idStr name;
	// [EN] Indices of this register's float slots in the global GUI register array; only regCount entries are used.
	// [RU] Индексы float-слотов регистра в глобальном массиве регистров GUI; используются только первые regCount элементов.
	int regs[4];
	/*
	[EN] Copies the current value of the bound GUI variable into the global float
	     register array so GUI expressions/scripts see the fresh value. Affects
	     HUD and menus (health, ammo, text, positions), not the 3D world directly.
	[RU] Копирует текущее значение связанной переменной GUI в глобальный массив
	     float-регистров, чтобы выражения/скрипты GUI видели свежее значение.
	     Влияет на HUD и меню (здоровье, патроны, текст, позиции), а не на 3D-мир
	     напрямую.
	@param registers [EN] Global array of GUI expression registers / [RU] Глобальный массив регистров выражений GUI
	@param state [EN] Optional typed dictionary holding persistent variable state / [RU] Необязательный типизированный словарь с сохранённым состоянием переменной
	*/
	void SetToRegs(float *registers, idTypedDict *state);
	/*
	[EN] Same as SetToRegs but fills a list of float registers instead of a raw
	     array; used when a window evaluates its own register list. Affects HUD/menu
	     values during GUI script execution.
	[RU] То же, что SetToRegs, но заполняет список float-регистров вместо сырого
	     массива; используется, когда окно вычисляет собственный список регистров.
	     Влияет на значения HUD/меню во время выполнения скрипта GUI.
	@param registers [EN] List of float registers to fill / [RU] Список float-регистров для заполнения
	@param state [EN] Optional typed dictionary holding persistent variable state / [RU] Необязательный типизированный словарь с состоянием переменной
	*/
	void SetToRegList(idList<float> *registers, idTypedDict *state);
	/*
	[EN] Reads float values from the global register array back into the bound GUI
	     variable; this is what changes a menu/HUD widget after expression or script
	     evaluation. The 3D world is not affected directly.
	[RU] Читает float-значения из глобального массива регистров обратно в связанную
	     переменную GUI; именно это меняет виджет меню/HUD после вычисления
	     выражения или скрипта. На 3D-мир напрямую не влияет.
	@param registers [EN] Global float register array to read / [RU] Глобальный массив float-регистров для чтения
	@param state [EN] Optional typed dictionary holding persistent variable state / [RU] Необязательный типизированный словарь с состоянием переменной
	*/
	void GetFromRegs(float *registers, idTypedDict *state);
	/*
	[EN] Copies the slot indices (regs[]) from another register so both registers
	     reference the same GUI value slots. Affects which GUI variables share data.
	[RU] Копирует индексы слотов (regs[]) из другого регистра, чтобы оба регистра
	     ссылались на одни и те же слоты GUI. Влияет на то, какие переменные GUI
	     делят данные.
	@param src [EN] Source register whose slot indices are copied / [RU] Исходный регистр, чьи индексы слотов копируются
	*/
	void CopyRegs(idRegister *src) {
		regs[0] = src->regs[0];
		regs[1] = src->regs[1];
		regs[2] = src->regs[2];
		regs[3] = src->regs[3];
	}
	/*
	[EN] Enables or disables synchronization of this register; disabled registers
	     are skipped by SetToRegs/GetFromRegs and effectively frozen from scripts.
	[RU] Включает или отключает синхронизацию этого регистра; отключённые регистры
	     пропускаются в SetToRegs/GetFromRegs и фактически заморожены для скриптов.
	@param b [EN] True to enable, false to disable / [RU] true — включить, false — отключить
	*/
	void Enable(bool b) {
		enabled = b;
	}
	/*
	[EN] Restores register type, name and values while playing a recorded demo so
	     menus/HUD look the same as during recording.
	[RU] Восстанавливает тип, имя и значения регистра при проигрывании записи демо,
	     чтобы меню/HUD выглядели так же, как при записи.
	@param f [EN] Demo file being read / [RU] Файл демо, из которого читаем
	*/
	void ReadFromDemoFile(idDemoFile *f);
	/*
	[EN] Saves register type, name and values into a demo recording so later
	     playback reproduces the same GUI changes.
	[RU] Сохраняет тип, имя и значения регистра в запись демо, чтобы при
	     проигрывании воспроизвести те же изменения GUI.
	@param f [EN] Demo file being written / [RU] Файл демо, в который пишем
	*/
	void WriteToDemoFile(idDemoFile *f);

};

/*
====================
idRegisterList
[EN] Collection of GUI registers for one interface/window: parses declarations
     from .gui files, finds them by name and synchronizes all of them with the
     global float register array. Controls menu/HUD values only.
[RU] Набор регистров GUI одного интерфейса/окна: разбирает объявления из
     .gui-файлов, ищет их по имени и синхронизирует все с глобальным массивом
     float-регистров. Управляет только значениями меню/HUD.
====================
*/
class idRegisterList {
	// [EN] Owned registers in declaration order; their index is used by FindRegIndex and demo/save code.
	// [RU] Принадлежащие списку регистры в порядке объявления; индекс используется в FindRegIndex и коде демо/сохранений.
	idList<idRegister> regs;
public:

	//
	/*
	[EN] Removes a register by name and frees it; after this its GUI variable is
	     no longer driven by scripts, so the corresponding HUD/menu value stops updating.
	[RU] Удаляет регистр по имени и освобождает его; после этого его переменная GUI
	     больше не управляется скриптами, поэтому соответствующее значение HUD/меню
	     перестаёт обновляться.
	@param name [EN] Name of the register to remove / [RU] Имя удаляемого регистра
	*/
	void RemoveReg ( const char* name );
	//

	/*
	[EN] Parses a register declaration from a .gui script: creates the register if
	     needed, binds it to the window variable, reads its initial expression/value
	     and indexes it for lookup. Determines which HUD/menu values scripts can use.
	[RU] Разбирает объявление регистра из .gui-скрипта: при необходимости создаёт
	     регистр, привязывает к переменной окна, читает начальное выражение/значение
	     и индексирует для поиска. Определяет, какими значениями HUD/меню могут
	     управлять скрипты.
	@param name [EN] Register name from the GUI script / [RU] Имя регистра из скрипта GUI
	@param type [EN] Type index from REGTYPE / [RU] Индекс типа из REGTYPE
	@param src [EN] Parser positioned at the initial value/expression / [RU] Парсер на начальном значении/выражении
	@param win [EN] Window that owns/parses the expression / [RU] Окно, которому принадлежит выражение
	*/
	void AddReg(const char *name, int type, idParser *src, idWindow *win);
	/*
	[EN] Adds a register with explicit initial values (code-created GUI variables rather
	     than script-parsed declarations).
	[RU] Добавляет регистр с явными начальными значениями (переменные GUI, созданные
	     кодом, а не разобранные из скрипта).
	@param name [EN] Register name / [RU] Имя регистра
	@param type [EN] Type index from REGTYPE / [RU] Индекс типа из REGTYPE
	@param data [EN] Initial idVec4 components; only the first slots of the type are used / [RU] Начальные компоненты idVec4; используются только первые слоты типа
	@param win [EN] Window used to allocate expression constants / [RU] Окно для выделения констант выражений
	*/
	void AddReg(const char *name, int type, idVec4 data, idWindow *win);
	/*
	[EN] Finds a register by name (case-insensitive); returns NULL if the GUI has no
	     such register, so scripts referencing it would do nothing.
	[RU] Находит регистр по имени (без учёта регистра); возвращает NULL, если в GUI
	     нет такого регистра, поэтому обращение из скрипта ничего не изменит.
	@param name [EN] Register name to search / [RU] Имя искомого регистра
	@return [EN] Register pointer or NULL / [RU] Указатель на регистр или NULL
	*/
	idRegister *FindReg(const char *name);
	/*
	[EN] Returns the zero-based index of a register in this list or -1 if absent;
	     used when scripts refer to registers by name and need a fast index.
	[RU] Возвращает индекс регистра с нуля в этом списке или -1, если его нет;
	     используется, когда скриптам нужно быстрое обращение к регистру по имени.
	@param name [EN] Register name to search / [RU] Имя искомого регистра
	@return [EN] Register index or -1 / [RU] Индекс регистра или -1
	*/
	int			FindRegIndex ( const char* name );
	/*
	[EN] Copies every active register's GUI variable value into the global float
	     array before evaluating scripts; ensures HUD/menu scripts read current
	     health, ammo, text and other values.
	[RU] Копирует значения переменных всех активных регистров в глобальный массив
	     float перед вычислением скриптов; гарантирует, что скрипты HUD/меню читают
	     актуальные здоровье, патроны, текст и другие значения.
	@param registers [EN] Global GUI register array to fill / [RU] Глобальный массив регистров GUI для заполнения
	@param state [EN] Optional typed dictionary holding persistent state / [RU] Необязательный типизированный словарь с состоянием
	*/
	void SetToRegs(float *registers, idTypedDict *state);
	/*
	[EN] Copies all registers back from the global float array into their GUI
	     variables after evaluation; this updates menu/HUD widgets on screen.
	[RU] Копирует все регистры из глобального массива float обратно в их переменные
	     GUI после вычисления; это обновляет виджеты меню/HUD на экране.
	@param registers [EN] Global GUI register array to read / [RU] Глобальный массив регистров GUI для чтения
	@param state [EN] Optional typed dictionary holding persistent state / [RU] Необязательный типизированный словарь с состоянием
	*/
	void GetFromRegs(float *registers, idTypedDict *state);
	// [EN] Removes all registers and clears lookup data; called when a GUI/window is reloaded or destroyed, so old menu/HUD bindings are released. / [RU] Удаляет все регистры и очищает данные поиска; вызывается при перезагрузке/уничтожении GUI или окна, освобождая старые привязки меню/HUD.
	void Reset();
	// [EN] Reads the complete register set from a demo recording so playback reproduces the original HUD/menu state. / [RU] Читает весь набор регистров из записи демо, чтобы проигрывание воспроизвело исходное состояние HUD/меню.
	// @param f [EN] Demo file being read / [RU] Файл демо для чтения
	void ReadFromDemoFile(idDemoFile *f);
	// [EN] Writes all registers to a demo recording so later playback restores the same GUI values. / [RU] Записывает все регистры в демо-файл, чтобы при проигрывании восстановить те же значения GUI.
	// @param f [EN] Demo file being written / [RU] Файл демо для записи
	void WriteToDemoFile(idDemoFile *f);

};

// [EN] End of the legacy GUI register include guard. / [RU] Конец стража включения старого заголовка регистров GUI.
#endif
