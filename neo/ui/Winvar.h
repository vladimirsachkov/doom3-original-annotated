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
[EN] File overview (Winvar.h): GUI window variables ("winvars") used by the
     Doom 3 GUI system and declared in .gui files. A winvar holds a typed
     value used by window drawing/layout/expressions and can optionally be
     bound to a GUI state dictionary entry (idDict) so it is re-read each
     frame (Update) and written back on assignment/Set. The header defines:
       - idWinVar: base class (name, optional guiDict pointer, eval flag,
         virtual Init/Set/Update/c_str/Size/save-read/x);
       - typed subclasses idWinBool, idWinStr, idWinInt, idWinFloat,
         idWinRectangle, idWinVec2, idWinVec3, idWinVec4 - each with inline
         conversion operators, string Set() parsers, dictionary sync, savegame
         serialization and numeric x() for GUI expression evaluation;
       - idWinBackground: string winvar that also resolves a material pointer
         (background/skin name -> idMaterial via declManager);
       - idMultiWinVar: list of idWinVar* multiplexing Set/Update/SetGuiInfo.
     In the game: every dynamic value in menus/HUD/PDA (health, ammo, selected
     item, colors, rects, text, cvar mirrors, visibility flags) is backed by
     these objects; scripts and C++ change them and drawing/layout reads them.
[RU] Обзор файла (Winvar.h): переменные окон GUI ("winvars"), используемые
     GUI-системой Doom 3 и объявляемые в .gui-файлах. Winvar хранит типизированное
     значение для отрисовки/раскладки/выражений окна и может быть привязана к
     элементу словаря состояния GUI (idDict), чтобы перечитываться каждый кадр
     (Update) и записываться обратно при присваивании/Set. Заголовок определяет:
       - idWinVar: базовый класс (имя, необязательный указатель guiDict, флаг
         eval, виртуальные Init/Set/Update/c_str/Size/сохранение/x);
       - типизированные наследники idWinBool, idWinStr, idWinInt, idWinFloat,
         idWinRectangle, idWinVec2, idWinVec3, idWinVec4 — с inline-операторами
         преобразования, строковыми парсерами Set(), синхронизацией со словарём,
         сериализацией в сохранения и числовым x() для вычисления выражений GUI;
       - idWinBackground: строковая переменная, дополнительно разрешающая
         указатель материала (имя фона/скина -> idMaterial через declManager);
       - idMultiWinVar: список idWinVar*, мультиплексирующий Set/Update/SetGuiInfo.
     В игре: каждое динамическое значение в меню/HUD/PDA (здоровье, патроны,
     выбранный элемент, цвета, прямоугольники, текст, зеркала cvar, флаги
     видимости) хранится в таких объектах; скрипты и C++ меняют их, а отрисовка/
     раскладка читают.
=============================================================================
*/
// [EN] Include guard for Winvar.h. / [RU] Защита включения Winvar.h.
#ifndef __WINVAR_H__
// [EN] Define the Winvar.h include guard macro. / [RU] Определить макрос защиты заголовка Winvar.h.
#define __WINVAR_H__

// [EN] Include idRectangle (x/y/w/h helpers and ToVec4 conversion) used by idWinRectangle. / [RU] Подключение idRectangle (x/y/w/h и ToVec4) для idWinRectangle.
#include "Rectangle.h"

// [EN] VAR_GUIPREFIX: static string "gui::" - prefix in GUI variable names that marks a reference to the GUI state dictionary. / [RU] VAR_GUIPREFIX: статическая строка "gui::" — префикс имён переменных GUI, обозначающий ссылку на словарь состояния GUI.
static const char *VAR_GUIPREFIX = "gui::";
// [EN] VAR_GUIPREFIX_LEN: length of VAR_GUIPREFIX (5, because strlen("gui::") includes both colons); used when stripping the prefix in idWinVar::Init. / [RU] VAR_GUIPREFIX_LEN: длина VAR_GUIPREFIX (5, т.к. strlen("gui::") учитывает оба двоеточия); используется при отрезании префикса в idWinVar::Init.
static const int VAR_GUIPREFIX_LEN = strlen(VAR_GUIPREFIX);

// [EN] Forward declaration of idWindow (owning window passed to Init for state dict/update registration). / [RU] Предварительное объявление idWindow (окно-владелец, передаётся в Init для словаря состояния/регистрации обновления).
class idWindow;
/*
====================
[EN] idWinVar: abstract base class for all GUI window variables.
     Stores a variable name (char*) and an optional guiDict pointer. When
     guiDict is set, the variable mirrors the dictionary entry named by
     GetName(): NeedsUpdate() returns true, Update() reads the dict value,
     Set()/assignment write it back. A leading '*' in the stored name means
     "indirect name": GetName() looks up the dictionary string under name+1
     and uses its value as the actual variable name. eval controls whether GUI
     expression evaluation may modify/consider the variable. Derived classes
     provide typed storage and implement all pure virtual methods.
[RU] idWinVar: абстрактный базовый класс всех переменных окон GUI.
     Хранит имя переменной (char*) и необязательный указатель guiDict. Когда
     guiDict задан, переменная зеркалирует запись словаря с именем из
     GetName(): NeedsUpdate() возвращает true, Update() читает значение из
     словаря, Set()/присваивание пишут обратно. Ведущий '*' в сохранённом имени
     означает «косвенное имя»: GetName() берёт из словаря строку по name+1 и
     использует её значение как фактическое имя переменной. eval управляет
     тем, может ли вычисление выражений GUI учитывать/менять переменную.
     Наследники дают типизированное хранилище и реализуют все чисто
     виртуальные методы.
====================
*/
class idWinVar {
public:
	// [EN] idWinVar constructor: implemented in Winvar.cpp - guiDict=NULL, name=NULL, eval=true. / [RU] Конструктор idWinVar (в Winvar.cpp): guiDict=NULL, name=NULL, eval=true.
	idWinVar();
	// [EN] Virtual destructor: frees name storage (implemented in Winvar.cpp; note original scalar delete mismatch). / [RU] Виртуальный деструктор: освобождает name (в Winvar.cpp; в оригинале несогласованный скалярный delete).
	virtual ~idWinVar();

	// [EN] SetGuiInfo: binds this variable to guiDict and sets its lookup name (implemented in Winvar.cpp). / [RU] SetGuiInfo: привязывает переменную к guiDict и задаёт имя поиска (в Winvar.cpp).
	void SetGuiInfo(idDict *gd, const char *_name);
	// [EN] GetName: returns the effective variable name (literal name, indirect '*' dictionary lookup, or ""). / [RU] GetName: возвращает действующее имя переменной (литеральное имя, косвенный поиск '*' в словаре или "").
	const char *GetName() const {
		// [EN] Have a stored name? / [RU] Есть сохранённое имя?
		if (name) {
			// [EN] Indirect name: stored name starts with '*' and a GUI dictionary exists. / [RU] Косвенное имя: имя начинается с '*' и есть словарь GUI.
			if (guiDict && *name == '*') {
				// [EN] Look up dictionary string value under name+1 and use it as the actual variable name. / [RU] Взять строковое значение словаря по name+1 и использовать его как фактическое имя переменной.
				return guiDict->GetString(&name[1]);
			}
			// [EN] Normal literal name. / [RU] Обычное литеральное имя.
			return name;
		}
		// [EN] No name stored: return empty string (never NULL). / [RU] Имя не задано: вернуть пустую строку (никогда NULL).
		return "";
	}
	// [EN] SetName: frees old name, allocates/copies new string (NULL -> name=NULL). / [RU] SetName: освобождает старое имя, выделяет/копирует новую строку (NULL -> name=NULL).
	void SetName(const char *_name) {
		// [EN] Free previous name allocation. / [RU] Освободить прошлое выделение имени.
		delete []name;
		// [EN] Reset pointer before reallocation. / [RU] Сбросить указатель перед новым выделением.
		name = NULL;
		// [EN] Only allocate when a non-NULL name was supplied. / [RU] Выделять только если имя не NULL.
		if (_name) {
			// [EN] Allocate exact-length buffer (chars + NUL). / [RU] Выделить буфер точной длины (символы + NUL).
			name = new char[strlen(_name)+1];
			// [EN] Copy the name text. / [RU] Скопировать текст имени.
			strcpy(name, _name);
		}
	}

	// [EN] Copy-assignment idWinVar -> idWinVar: copies guiDict pointer and name string (eval not copied). / [RU] Присваивание idWinVar -> idWinVar: копирует указатель guiDict и строку имени (eval не копируется).
	idWinVar &operator=( const idWinVar &other ) {
		// [EN] Share the source GUI state dictionary binding. / [RU] Скопировать привязку к словарю состояния GUI.
		guiDict = other.guiDict;
		// [EN] Copy the variable name text (using other.name, not GetName()). / [RU] Копировать текст имени (other.name, а не GetName()).
		SetName(other.name);
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}

	// [EN] GetDict: inline returns bound GUI state dictionary or NULL. / [RU] GetDict: inline возвращает привязанный словарь состояния или NULL.
	idDict *GetDict() const { return guiDict; }
	// [EN] NeedsUpdate: true when the variable is bound to a GUI state dictionary (should be refreshed each frame). / [RU] NeedsUpdate: true когда переменная привязана к словарю состояния GUI (нужно обновлять каждый кадр).
	bool NeedsUpdate() { return (guiDict != NULL); }

	// [EN] Init: pure virtual; parses the GUI script name, binds to dictionary for "gui::" or calls Set(name) for locals. / [RU] Init: чисто виртуальный; разбирает имя из GUI-скрипта, привязывает к словарю для "gui::" или вызывает Set(name) для локальных.
	virtual void Init(const char *_name, idWindow* win) = 0;
	// [EN] Set: pure virtual; sets typed value from text and writes dictionary if bound. / [RU] Set: чисто виртуальный; задаёт типизированное значение из текста и пишет в словарь при привязке.
	virtual void Set(const char *val) = 0;
	// [EN] Update: pure virtual; re-reads value from guiDict when bound and name non-empty. / [RU] Update: чисто виртуальный; перечитывает значение из guiDict при привязке и непустом имени.
	virtual void Update() = 0;
	// [EN] c_str: pure virtual; returns value formatted as a C string for scripts/GUI. / [RU] c_str: чисто виртуальный; возвращает значение в виде C-строки для скриптов/GUI.
	virtual const char *c_str() const = 0;
	// [EN] Size: rough memory size estimate: name length + sizeof(*this); string-backed subclasses add their data.Allocated(). / [RU] Size: приблизительная оценка памяти: длина имени + sizeof(*this); строковые наследники добавляют data.Allocated().
	virtual size_t Size() {	size_t sz = (name) ? strlen(name) : 0; return sz + sizeof(*this); }

	// [EN] WriteToSaveGame: pure virtual; serializes eval flag and typed data to a savegame file. / [RU] WriteToSaveGame: чисто виртуальный; сериализует eval и данные в файл сохранения.
	virtual void WriteToSaveGame( idFile *savefile ) = 0;
	// [EN] ReadFromSaveGame: pure virtual; restores eval flag and typed data. / [RU] ReadFromSaveGame: чисто виртуальный; восстанавливает eval и данные.
	virtual void ReadFromSaveGame( idFile *savefile ) = 0;

	// [EN] x: pure virtual; numeric value used by GUI expressions (bool->0/1, str->non-empty 0/1, numbers directly, rectangle unsupported). / [RU] x: чисто виртуальный; числовое значение для выражений GUI (bool->0/1, str->непустая 0/1, числа напрямую, прямоугольник не поддерживается).
	virtual float x( void ) const = 0;

	// [EN] SetEval: marks whether GUI expressions may evaluate/overwrite this variable (false after explicit script assignment). / [RU] SetEval: помечает, можно ли выражениям GUI вычислять/перезаписывать переменную (false после явного присваивания скриптом).
	void SetEval(bool b) {
		// [EN] Store new eval flag. / [RU] Сохранить новый флаг eval.
		eval = b;
	}
	// [EN] GetEval: returns current eval flag. / [RU] GetEval: возвращает текущий флаг eval.
	bool GetEval() {
		// [EN] Return eval. / [RU] Вернуть eval.
		return eval;
	}

// [EN] Protected state shared by all typed winvars. / [RU] Защищённое состояние, общее для всех типизированных winvars.
protected:
	// [EN] guiDict: bound GUI state dictionary (NULL = pure local variable; non-NULL = mirrored state entry). / [RU] guiDict: привязанный словарь состояния GUI (NULL — локальная переменная; не NULL — зеркальная запись состояния).
	idDict *guiDict;
	// [EN] name: heap-allocated stored name (may start with '*' for indirect dictionary name); NULL until SetName/SetGuiInfo. / [RU] name: строка имени в куче (может начинаться с '*' для косвенного имени); NULL до SetName/SetGuiInfo.
	char *name;
	// [EN] eval: true if GUI expression evaluation is allowed to handle this variable (excluded after explicit assignment). / [RU] eval: true если вычисление выражений GUI может обрабатывать переменную (исключается после явного присваивания).
	bool eval;
};

/*
====================
[EN] idWinBool: boolean GUI variable (e.g. visible, notext, disabled flags).
     Stores bool data; if bound to guiDict it reads/writes bool via
     GetBool/SetBool. Implicit conversion to bool, assignment from bool or
     another idWinBool, Set("...") uses atoi(val)!=0, c_str gives "0"/"1" and
     x() gives 0.0f/1.0f for GUI expressions.
[RU] idWinBool: булева переменная GUI (например visible, notext, disabled).
     Хранит bool data; при привязке к guiDict читает/пишет bool через
     GetBool/SetBool. Неявное преобразование в bool, присваивание из bool или
     другой idWinBool, Set("...") использует atoi(val)!=0, c_str даёт "0"/"1",
     x() даёт 0.0f/1.0f для выражений GUI.
====================
*/
class idWinBool : public idWinVar {
public:
	// [EN] Constructor: default idWinVar initialization (data is left uninitialized until Init/Set in original). / [RU] Конструктор: базовое idWinVar (в оригинале data не инициализируется до Init/Set).
	idWinBool() : idWinVar() {};
	// [EN] Destructor: trivial (data is POD bool). / [RU] Деструктор: тривиальный (data — POD bool).
	~idWinBool() {};
	// [EN] Init: base idWinVar::Init parses name/prefix; if bound to guiDict reads initial bool from the state dictionary. / [RU] Init: базовый idWinVar::Init разбирает имя/префикс; при привязке к guiDict читает начальный bool из словаря состояния.
	virtual void Init(const char *_name, idWindow *win) { idWinVar::Init(_name, win);
		// [EN] Only read dictionary when variable is bound. / [RU] Читать словарь только при наличии привязки.
		if (guiDict) {
			// [EN] Load bool value from GUI state by effective name. / [RU] Загрузить bool из состояния GUI по действующему имени.
			data = guiDict->GetBool(GetName());
		}
	}
	// [EN] operator==(bool): compares current bool data with another bool. / [RU] operator==(bool): сравнивает data с другим bool.
	int	operator==(	const bool &other ) { return (other == data); }
	// [EN] operator=(bool): assigns data and mirrors it into guiDict via SetBool when bound. / [RU] operator=(bool): присваивает data и зеркалит в guiDict через SetBool при привязке.
	bool &operator=(	const bool &other ) {
		// [EN] Store new boolean. / [RU] Сохранить новое логическое значение.
		data = other;
		// [EN] Sync to dictionary when bound. / [RU] Синхронизировать со словарём при привязке.
		if (guiDict) {
			// [EN] Write bool under GetName(). / [RU] Записать bool под GetName().
			guiDict->SetBool(GetName(), data);
		}
		// [EN] Return reference to stored bool (allows chained numeric-like use). / [RU] Вернуть ссылку на data (для цепочечного использования).
		return data;
	}
	// [EN] Copy-assignment from another idWinBool: copies binding/name/eval indep. base then data. / [RU] Присваивание из другой idWinBool: копирует привязку/имя(base), затем data.
	idWinBool &operator=( const idWinBool &other ) {
		// [EN] Copy base guiDict/name. / [RU] Копировать базовые guiDict/name.
		idWinVar::operator=(other);
		// [EN] Copy bool value. / [RU] Копировать значение bool.
		data = other.data;
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}

	// [EN] Implicit conversion to bool: returns data (for if/while/window logic). / [RU] Неявное преобразование в bool: возвращает data (для if/while/логики окна).
	operator bool() const { return data; }

	// [EN] Set: parses text via atoi(val)!=0 into data and writes guiDict when bound. / [RU] Set: разбирает текст через atoi(val)!=0 в data и пишет guiDict при привязке.
	virtual void Set(const char *val) {
		// [EN] Nonzero text -> true, zero/other -> false. / [RU] Ненулевой текст -> true, ноль/иное -> false.
		data = ( atoi( val ) != 0 );
		// [EN] Sync parsed bool to dictionary if bound. / [RU] Синхронизировать bool со словарём при привязке.
		if (guiDict) {
			// [EN] Write bool into guiDict. / [RU] Записать bool в guiDict.
			guiDict->SetBool(GetName(), data);
		}
	}

	// [EN] Update: refreshes data from guiDict if bound and name is non-empty. / [RU] Update: обновляет data из guiDict при привязке и непустом имени.
	virtual void Update() {
		// [EN] Effective name string (may be indirect). / [RU] Действующая строка имени (может быть косвенной).
		const char *s = GetName();
		// [EN] Bound and named? / [RU] Есть привязка и имя?
		if ( guiDict && s[0] != '\0' ) {
			// [EN] Read current bool from GUI state. / [RU] Прочитать текущий bool из состояния GUI.
			data = guiDict->GetBool( s );
		}
	}

	// [EN] c_str: formats bool as "0"/"1" using static va buffer. / [RU] c_str: форматирует bool как "0"/"1" во временном буфере va.
	virtual const char *c_str() const {return va("%i", data); }

	// [EN] Existing comment translation: "SaveGames" - WriteToSaveGame/ReadFromSaveGame below. / [RU] Перевод существующего комментария: «SaveGames» — методы WriteToSaveGame/ReadFromSaveGame ниже.
	// SaveGames
	// [EN] WriteToSaveGame: writes eval flag and bool data bytes to savegame. / [RU] WriteToSaveGame: записывает eval и байты data в сохранение.
	virtual void WriteToSaveGame( idFile *savefile ) {
		// [EN] Save eval flag. / [RU] Сохранить флаг eval.
		savefile->Write( &eval, sizeof( eval ) );
		// [EN] Save bool data raw bytes. / [RU] Сохранить сырые байты bool data.
		savefile->Write( &data, sizeof( data ) );
	}
	// [EN] ReadFromSaveGame: restores eval flag and bool data from savegame. / [RU] ReadFromSaveGame: восстанавливает eval и bool data из сохранения.
	virtual void ReadFromSaveGame( idFile *savefile ) {
		// [EN] Restore eval flag. / [RU] Восстановить eval.
		savefile->Read( &eval, sizeof( eval ) );
		// [EN] Restore bool data. / [RU] Восстановить bool data.
		savefile->Read( &data, sizeof( data ) );
	}

	// [EN] x(): numeric value for GUI expressions: 1.0f if true, 0.0f if false. / [RU] x(): числовое значение для выражений GUI: 1.0f при true, 0.0f при false.
	virtual float x( void ) const { return data ? 1.0f : 0.0f; };

protected:
	// [EN] data: underlying boolean value. / [RU] data: хранимое логическое значение.
	bool data;
};

/*
====================
[EN] idWinStr: string GUI variable backed by idStr data (text labels, names,
     console-style strings, GUI state strings, cvar values). If bound to
     guiDict, assignment/Set writes Set(name, data); Init/Update/Length/
     LengthWithoutColors/RemoveColors refresh data from GetString(name) when
     bound and named. Converts implicitly to const char* and const idStr&;
     x() returns 1.0f for non-empty strings else 0.0f; savegames store eval,
     int length and raw bytes (no NUL); Size adds data.Allocated().
[RU] idWinStr: строковая переменная GUI на базе idStr data (текстовые метки,
     имена, строки, значения состояния GUI/cvar). При привязке к guiDict
     присваивание/Set пишет Set(name, data); Init/Update/Length/
     LengthWithoutColors/RemoveColors перечитывают data из GetString(name).
     Неявно преобразуется в const char* и const idStr&; x() даёт 1.0f для
     непустой строки иначе 0.0f; сохранение хранит eval, int длину и сырые
     байты (без NUL); Size добавляет data.Allocated().
====================
*/
class idWinStr : public idWinVar {
public:
	// [EN] Constructor: base idWinVar defaults (data empty idStr). / [RU] Конструктор: базовые значения idWinVar (data — пустая idStr).
	idWinStr() : idWinVar() {};
	// [EN] Destructor: trivial (idStr frees its own buffer). / [RU] Деструктор: тривиальный (idStr освобождает свой буфер).
	~idWinStr() {};
	// [EN] Init: base Init parses name/prefix; if bound reads initial string from guiDict. / [RU] Init: базовый Init разбирает имя/префикс; при привязке читает начальную строку из guiDict.
	virtual void Init(const char *_name, idWindow *win) {
		// [EN] Delegate base name/prefix/binding setup. / [RU] Выполнить базовую настройку имени/префикса/привязки.
		idWinVar::Init(_name, win);
		// [EN] If bound to a dictionary, load string value. / [RU] Если есть привязка к словарю, загрузить строку.
		if (guiDict) {
			// [EN] Read string under effective name. / [RU] Прочитать строку по действующему имени.
			data = guiDict->GetString(GetName());
		}
	}
	// [EN] operator==(idStr): compares data with another idStr. / [RU] operator==(idStr): сравнивает data с другой idStr.
	int	operator==(	const idStr &other ) const {
		// [EN] Return comparison result. / [RU] Вернуть результат сравнения.
		return (other == data);
	}
	// [EN] operator==(const char*): compares data with C string. / [RU] operator==(const char*): сравнивает data с C-строкой.
	int	operator==(	const char *other ) const {
		// [EN] Return comparison result. / [RU] Вернуть результат сравнения.
		return (data == other);
	}
	// [EN] operator=(const idStr&): assigns data and writes it to guiDict when bound; returns updated data. / [RU] operator=(const idStr&): присваивает data и пишет в guiDict при привязке; возвращает data.
	idStr &operator=(	const idStr &other ) {
		// [EN] Copy string value. / [RU] Скопировать строковое значение.
		data = other;
		// [EN] Mirror to GUI state if bound. / [RU] Зеркалить в состояние GUI при привязке.
		if (guiDict) {
			// [EN] Write string under GetName(). / [RU] Записать строку под GetName().
			guiDict->Set(GetName(), data);
		}
		// [EN] Return reference to stored idStr. / [RU] Вернуть ссылку на data.
		return data;
	}
	// [EN] Copy-assignment idWinStr -> idWinStr: copies base binding/name and data. / [RU] Присваивание idWinStr -> idWinStr: копирует базу и data.
	idWinStr &operator=( const idWinStr &other ) {
		// [EN] Copy base guiDict/name. / [RU] Копировать базовые guiDict/name.
		idWinVar::operator=(other);
		// [EN] Copy string value. / [RU] Копировать строку.
		data = other.data;
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}
	// [EN] Implicit conversion to const char* (c_str()). / [RU] Неявное преобразование в const char* (c_str()).
	operator const char *() const {
		// [EN] Return C-string pointer to data. / [RU] Вернуть указатель C-строки data.
		return data.c_str();
	}
	// [EN] Implicit conversion to const idStr& (for idStr operators/methods). / [RU] Неявное преобразование в const idStr&.
	operator const idStr &() const {
		// [EN] Return data by reference. / [RU] Вернуть data по ссылке.
		return data;
	}
	// [EN] LengthWithoutColors: refreshes data from guiDict if bound/named, then returns string length ignoring color escape sequences. / [RU] LengthWithoutColors: обновляет data из guiDict при привязке/имени и возвращает длину без цветовых кодов.
	int LengthWithoutColors() {
		// [EN] Bound and non-empty stored name? / [RU] Есть привязка и непустое сохранённое имя?
		if (guiDict && name && *name) {
			// [EN] Re-read current string from GUI state. / [RU] Перечитать текущую строку из состояния GUI.
			data = guiDict->GetString(GetName());
		}
		// [EN] Return length excluding color codes. / [RU] Вернуть длину без цветовых кодов.
		return data.LengthWithoutColors();
	}
	// [EN] Length: refreshes data from guiDict if bound/named, then returns full byte length. / [RU] Length: обновляет data и возвращает полную длину в байтах.
	int Length() {
		// [EN] Bound and non-empty stored name? / [RU] Есть привязка и непустое сохранённое имя?
		if (guiDict && name && *name) {
			// [EN] Re-read current string from GUI state. / [RU] Перечитать текущую строку из состояния GUI.
			data = guiDict->GetString(GetName());
		}
		// [EN] Return string length. / [RU] Вернуть длину строки.
		return data.Length();
	}
	// [EN] RemoveColors: refreshes data from guiDict if bound, then strips color escape codes from data in place. / [RU] RemoveColors: обновляет data из guiDict и удаляет цветовые коды из data на месте.
	void RemoveColors() {
		// [EN] Bound/named? / [RU] Есть привязка/имя?
		if (guiDict && name && *name) {
			// [EN] Re-read current string. / [RU] Перечитать строку.
			data = guiDict->GetString(GetName());
		}
		// [EN] Strip color codes from data. / [RU] Удалить цветовые коды из data.
		data.RemoveColors();
	}
	// [EN] c_str: returns C string of data without refreshing dict. / [RU] c_str: возвращает C-строку data без обновления из словаря.
	virtual const char *c_str() const {
		// [EN] Return data.c_str(). / [RU] Вернуть data.c_str().
		return data.c_str();
	}

	// [EN] Set: assigns text to data and writes to guiDict when bound. / [RU] Set: присваивает текст в data и пишет в guiDict при привязке.
	virtual void Set(const char *val) {
		// [EN] Copy text into data. / [RU] Скопировать текст в data.
		data = val;
		// [EN] Mirror into GUI state if bound. / [RU] Зеркалить в состояние GUI при привязке.
		if ( guiDict ) {
			// [EN] Write string to guiDict. / [RU] Записать строку в guiDict.
			guiDict->Set(GetName(), data);
		}
	}

	// [EN] Update: re-reads data from guiDict when bound and name is non-empty. / [RU] Update: перечитывает data из guiDict при привязке и непустом имени.
	virtual void Update() {
		// [EN] Effective name. / [RU] Действующее имя.
		const char *s = GetName();
		// [EN] Bound and named? / [RU] Есть привязка и имя?
		if ( guiDict && s[0] != '\0' ) {
			// [EN] Read string from state. / [RU] Прочитать строку из состояния.
			data = guiDict->GetString( s );
		}
	}

	// [EN] Size: base estimate plus allocated string buffer bytes. / [RU] Size: базовая оценка плюс выделенный буфер строки.
	virtual size_t Size() {
		// [EN] Start from idWinVar::Size (name + object). / [RU] Начать с idWinVar::Size (имя + объект).
		size_t sz = idWinVar::Size();
		// [EN] Add idStr allocated capacity. / [RU] Добавить выделенную ёмкость idStr.
		return sz +data.Allocated();
	}

	// [EN] Existing comment translation: "SaveGames" - WriteToSaveGame/ReadFromSaveGame below. / [RU] Перевод существующего комментария: «SaveGames» — методы сохранения ниже.
	// SaveGames
	// [EN] WriteToSaveGame: writes eval, length int and raw string bytes (no NUL) if non-empty. / [RU] WriteToSaveGame: записывает eval, int длину и сырые байты строки (без NUL), если не пусто.
	virtual void WriteToSaveGame( idFile *savefile ) {
		// [EN] Save eval. / [RU] Сохранить eval.
		savefile->Write( &eval, sizeof( eval ) );

		// [EN] String length in bytes. / [RU] Длина строки в байтах.
		int len = data.Length();
		// [EN] Write length as int. / [RU] Записать длину как int.
		savefile->Write( &len, sizeof( len ) );
		// [EN] Only write payload when non-empty. / [RU] Писать содержимое только если не пусто.
		if ( len > 0 ) {
			// [EN] Write len raw chars. / [RU] Записать len сырых символов.
			savefile->Write( data.c_str(), len );
		}
	}
	// [EN] ReadFromSaveGame: reads eval, length and raw bytes into data (no length validation; negatives skip fill). / [RU] ReadFromSaveGame: читает eval, длину и сырые байты в data (без проверки длины; отрицательная пропускает заполнение).
	virtual void ReadFromSaveGame( idFile *savefile ) {
		// [EN] Restore eval. / [RU] Восстановить eval.
		savefile->Read( &eval, sizeof( eval ) );

		// [EN] Length read buffer. / [RU] Переменная длины из потока.
		int len;
		// [EN] Read length int. / [RU] Прочитать int длины.
		savefile->Read( &len, sizeof( len ) );
		// [EN] Only read payload if len > 0 (len == 0 leaves data unchanged! original quirk). / [RU] Читать содержимое только при len > 0 (при len == 0 data не меняется! особенность оригинала).
		if ( len > 0 ) {
			// [EN] Resize data to len spaces with NUL terminator so buffer can receive bytes. / [RU] Подготовить data из len пробелов с NUL, чтобы принять байты.
			data.Fill( ' ', len );
			// [EN] Read len bytes into data buffer (overwrites spaces; trailing NUL preserved at [len]). / [RU] Прочитать len байт в буфер data (поверх пробелов; NUL в [len] сохраняется).
			savefile->Read( &data[0], len );
		}
	}

	// [EN] Existing comment translation: "return wether string is emtpy" (typos in original) - x() checks whether the string is empty (non-empty=1, empty=0). / [RU] Перевод существующего комментария: «вернуть, пуста ли строка» (опечатки в оригинале) — x() проверяет пустоту строки (непустая=1, пустая=0).
	// return wether string is emtpy
	// [EN] x(): 1.0f if data has any character (data[0] != 0), else 0.0f, for GUI expressions/conditions. / [RU] x(): 1.0f если data непуста (data[0] != 0), иначе 0.0f, для выражений/условий GUI.
	virtual float x( void ) const { return data[0] ? 1.0f : 0.0f; };

// [EN] Protected state: stored string value. / [RU] Защищённое состояние: строковое значение.
protected:
	// [EN] Protected state: stored string value. / [RU] Защищённое состояние: строковое значение.
	idStr data;
};

/*
====================
[EN] idWinInt: integer GUI variable (bindings, counts, selected index, slider
     values, positions). Stores int data; bound dictionary sync uses GetInt/
     SetInt; converts implicitly to int; Set uses atoi; c_str formats with
     "%i"; x() unsupported (assert(false), returns 0.0f); savegame stores eval
     and raw int; assignment/Set writes back to guiDict when bound.
[RU] idWinInt: целочисленная переменная GUI (привязки, счётчики, выбранный
     индекс, значения ползунков, позиции). Хранит int data; синхронизация со
     словарём через GetInt/SetInt; неявное преобразование в int; Set использует
     atoi; c_str форматирует "%i"; x() не поддерживается (assert(false),
     возвращает 0.0f); сохранение пишет eval и сырой int; присваивание/Set
     пишут обратно в guiDict при привязке.
====================
*/
class idWinInt : public idWinVar {
public:
	// [EN] Constructor: base defaults (data uninitialized in original until Init/Set). / [RU] Конструктор: базовые значения (data в оригинале не инициализируется до Init/Set).
	idWinInt() : idWinVar() {};
	// [EN] Destructor: trivial. / [RU] Деструктор: тривиальный.
	~idWinInt() {};
	// [EN] Init: base Init then if bound reads initial int from guiDict. / [RU] Init: базовый Init, затем при привязке читает начальный int из guiDict.
	virtual void Init(const char *_name, idWindow *win) {
		// [EN] Delegate base name/prefix/binding setup. / [RU] Базовая настройка имени/префикса/привязки.
		idWinVar::Init(_name,  win);
		// [EN] Bound to dictionary? / [RU] Есть привязка к словарю?
		if (guiDict) {
			// [EN] Read int value under effective name. / [RU] Прочитать int по действующему имени.
			data = guiDict->GetInt(GetName());
		}
	}
	// [EN] operator=(int): stores integer data and writes SetInt to guiDict if bound; returns data reference. / [RU] operator=(int): сохраняет int data и пишет SetInt в guiDict при привязке; возвращает ссылку data.
	int &operator=(	const int &other ) {
		// [EN] Store new integer. / [RU] Сохранить новый int.
		data = other;
		// [EN] Mirror into GUI state if bound. / [RU] Зеркалить в состояние GUI при привязке.
		if (guiDict) {
			// [EN] Write int under GetName(). / [RU] Записать int под GetName().
			guiDict->SetInt(GetName(), data);
		}
		// [EN] Return reference to data. / [RU] Вернуть ссылку на data.
		return data;
	}
	// [EN] Copy-assignment idWinInt -> idWinInt: copies base binding/name then data. / [RU] Присваивание idWinInt -> idWinInt: копирует базу, затем data.
	idWinInt &operator=( const idWinInt &other ) {
		// [EN] Copy base guiDict/name. / [RU] Копировать базовые guiDict/name.
		idWinVar::operator=(other);
		// [EN] Copy int value. / [RU] Копировать int.
		data = other.data;
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}
	// [EN] Implicit conversion to int: returns data. / [RU] Неявное преобразование в int: возвращает data.
	operator int () const {
		// [EN] Return stored integer. / [RU] Вернуть хранимый int.
		return data;
	}
	// [EN] Set: parses text via atoi into data and writes SetInt when bound. / [RU] Set: разбирает текст через atoi в data и пишет SetInt при привязке.
	virtual void Set(const char *val) {
		// [EN] Convert string to int (note double semicolon in original). / [RU] Преобразовать строку в int (двойная точка с запятой в оригинале).
		data = atoi(val);;
		// [EN] Mirror to guiDict if bound. / [RU] Зеркалить в guiDict при привязке.
		if (guiDict) {
			// [EN] Write int to guiDict. / [RU] Записать int в guiDict.
			guiDict->SetInt(GetName(), data);
		}
	}

	// [EN] Update: re-reads data from guiDict when bound and name non-empty. / [RU] Update: перечитывает data из guiDict при привязке и непустом имени.
	virtual void Update() {
		// [EN] Effective name. / [RU] Действующее имя.
		const char *s = GetName();
		// [EN] Bound and named? / [RU] Есть привязка и имя?
		if ( guiDict && s[0] != '\0' ) {
			// [EN] Read current int from GUI state. / [RU] Прочитать текущий int из состояния GUI.
			data = guiDict->GetInt( s );
		}
	}
	// [EN] c_str: formats int as decimal string via va("%i", data). / [RU] c_str: форматирует int в десятичную строку через va("%i", data).
	virtual const char *c_str() const {
		// [EN] Return formatted int string. / [RU] Вернуть строку с int.
		return va("%i", data);
	}

	// [EN] Existing comment translation: "SaveGames" - save/load methods below. / [RU] Перевод существующего комментария: «SaveGames» — методы сохранения ниже.
	// SaveGames
	// [EN] WriteToSaveGame: writes eval flag and raw int bytes to savegame. / [RU] WriteToSaveGame: записывает eval и сырые байты int в сохранение.
	virtual void WriteToSaveGame( idFile *savefile ) {
		// [EN] Save eval. / [RU] Сохранить eval.
		savefile->Write( &eval, sizeof( eval ) );
		// [EN] Save data. / [RU] Сохранить data.
		savefile->Write( &data, sizeof( data ) );
	}
	// [EN] ReadFromSaveGame: restores eval flag and int data from savegame. / [RU] ReadFromSaveGame: восстанавливает eval и int data из сохранения.
	virtual void ReadFromSaveGame( idFile *savefile ) {
		// [EN] Restore eval. / [RU] Восстановить eval.
		savefile->Read( &eval, sizeof( eval ) );
		// [EN] Restore int data. / [RU] Восстановить int data.
		savefile->Read( &data, sizeof( data ) );
	}

	// [EN] Existing comment translation: "no suitable conversion" - x()/float conversion is not defined for integers; asserts in debug and returns 0.0f. / [RU] Перевод существующего комментария: «нет подходящего преобразования» — x()/float для int не определён; assert в отладке и 0.0f.
	// no suitable conversion
	// [EN] x(): unsupported for int winvars; asserts in debug builds and returns 0.0f. / [RU] x(): не поддерживается для int-переменных; assert в отладке и возврат 0.0f.
	virtual float x( void ) const { assert( false ); return 0.0f; };

protected:
	// [EN] Protected state: stored integer. / [RU] Защищённое состояние: хранимый int.
	int data;
};

/*
====================
[EN] idWinFloat: floating-point GUI variable (scales, alpha, positions, FOV,
     time values, cvar-like floats). Stores float data; bound sync uses
     GetFloat/SetFloat; converts implicitly to float; Set uses atof; c_str
     formats "%f"; x() returns data directly; savegame stores eval + raw float.
[RU] idWinFloat: дробная переменная GUI (масштабы, альфа, позиции, FOV,
     время, float-значения вроде cvar). Хранит float data; синхронизация со
     словарём через GetFloat/SetFloat; неявное преобразование в float; Set
     использует atof; c_str форматирует "%f"; x() возвращает data напрямую;
     сохранение пишет eval + сырой float.
====================
*/
class idWinFloat : public idWinVar {
public:
	// [EN] Constructor: base defaults (data uninitialized until Init/Set). / [RU] Конструктор: базовые значения (data не инициализируется до Init/Set).
	idWinFloat() : idWinVar() {};
	// [EN] Destructor: trivial. / [RU] Деструктор: тривиальный.
	~idWinFloat() {};
	// [EN] Init: base Init then if bound reads initial float from guiDict. / [RU] Init: базовый Init, затем при привязке читает начальный float из guiDict.
	virtual void Init(const char *_name, idWindow *win) {
		// [EN] Delegate base setup. / [RU] Базовая настройка.
		idWinVar::Init(_name, win);
		// [EN] Bound? / [RU] Есть привязка?
		if (guiDict) {
			// [EN] Read float value under effective name. / [RU] Прочитать float по действующему имени.
			data = guiDict->GetFloat(GetName());
		}
	}
	// [EN] Copy-assignment idWinFloat -> idWinFloat: copies base binding/name and data. / [RU] Присваивание idWinFloat -> idWinFloat: копирует базу и data.
	idWinFloat &operator=( const idWinFloat &other ) {
		// [EN] Copy base guiDict/name. / [RU] Копировать базовые guiDict/name.
		idWinVar::operator=(other);
		// [EN] Copy float value. / [RU] Копировать float.
		data = other.data;
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}
	// [EN] operator=(float): stores float data and mirrors SetFloat to guiDict if bound. / [RU] operator=(float): сохраняет data и пишет SetFloat в guiDict при привязке.
	float &operator=(	const float &other ) {
		// [EN] Store new float. / [RU] Сохранить новый float.
		data = other;
		// [EN] Sync to dictionary when bound. / [RU] Синхронизировать со словарём при привязке.
		if (guiDict) {
			// [EN] Write float under GetName(). / [RU] Записать float под GetName().
			guiDict->SetFloat(GetName(), data);
		}
		// [EN] Return data reference. / [RU] Вернуть ссылку на data.
		return data;
	}
	// [EN] Implicit conversion to float: returns data. / [RU] Неявное преобразование во float: возвращает data.
	operator float() const {
		// [EN] Return stored float. / [RU] Вернуть float.
		return data;
	}
	// [EN] Set: parses text via atof into data and writes SetFloat if bound. / [RU] Set: разбирает текст через atof в data и пишет SetFloat при привязке.
	virtual void Set(const char *val) {
		// [EN] Convert string to float. / [RU] Преобразовать строку во float.
		data = atof(val);
		// [EN] Mirror to guiDict if bound. / [RU] Зеркалить в guiDict при привязке.
		if (guiDict) {
			// [EN] Write float to guiDict. / [RU] Записать float в guiDict.
			guiDict->SetFloat(GetName(), data);
		}
	}
	// [EN] Update: re-reads data from guiDict when bound and name non-empty. / [RU] Update: перечитывает data из guiDict при привязке и непустом имени.
	virtual void Update() {
		// [EN] Effective name. / [RU] Действующее имя.
		const char *s = GetName();
		// [EN] Bound and named? / [RU] Есть привязка и имя?
		if ( guiDict && s[0] != '\0' ) {
			// [EN] Read current float from state. / [RU] Прочитать текущий float из состояния.
			data = guiDict->GetFloat( s );
		}
	}
	// [EN] c_str: formats float using va("%f", data). / [RU] c_str: форматирует float через va("%f", data).
	virtual const char *c_str() const {
		// [EN] Return formatted float string. / [RU] Вернуть строку с float.
		return va("%f", data);
	}

	// [EN] WriteToSaveGame: writes eval and raw float bytes. / [RU] WriteToSaveGame: записывает eval и сырые байты float.
	virtual void WriteToSaveGame( idFile *savefile ) {
		// [EN] Save eval. / [RU] Сохранить eval.
		savefile->Write( &eval, sizeof( eval ) );
		// [EN] Save data. / [RU] Сохранить data.
		savefile->Write( &data, sizeof( data ) );
	}
	// [EN] ReadFromSaveGame: restores eval and float data. / [RU] ReadFromSaveGame: восстанавливает eval и float data.
	virtual void ReadFromSaveGame( idFile *savefile ) {
		// [EN] Restore eval. / [RU] Восстановить eval.
		savefile->Read( &eval, sizeof( eval ) );
		// [EN] Restore float data. / [RU] Восстановить float data.
		savefile->Read( &data, sizeof( data ) );
	}

	// [EN] x(): float value itself for GUI expressions. / [RU] x(): само значение float для выражений GUI.
	virtual float x( void ) const { return data; };
protected:
	// [EN] Protected state: stored float. / [RU] Защищённое состояние: хранимый float.
	float data;
};

/*
====================
[EN] idWinRectangle: GUI rectangle variable stored as idRectangle data
     (x, y, width, height). Bound dictionary form stores/loads an idVec4
     (x=v.x, y=v.y, w=v.z, h=v.w). Supports assignment from idVec4/idRectangle,
     conversion to const idRectangle&, coordinate accessors, parsing "x,y,w,h"
     or "x y w h" in Set(), c_str with ToVec4().ToString(), savegame
     serialization, update from dictionary. ToVec4() returns a shared static
     idVec4 buffer (not reentrant).
[RU] idWinRectangle: переменная-прямоугольник GUI на базе idRectangle (x, y,
     ширина, высота). В словаре хранится/читается idVec4 (x=v.x, y=v.y, w=v.z,
     h=v.w). Поддерживает присваивание из idVec4/idRectangle, преобразование к
     const idRectangle&, доступ к координатам, разбор "x,y,w,h" или "x y w h" в
     Set(), c_str через ToVec4().ToString(), сохранение и обновление из
     словаря. ToVec4() возвращает общий статический буфер idVec4 (не
     реентерабельно).
====================
*/
class idWinRectangle : public idWinVar {
public:
	// [EN] Constructor: base defaults (data zero/uninitialized until Init/Set). / [RU] Конструктор: базовые значения (data до Init/Set).
	idWinRectangle() : idWinVar() {};
	// [EN] Destructor: trivial. / [RU] Деструктор: тривиальный.
	~idWinRectangle() {};
	// [EN] Init: base Init; if bound, reads idVec4 from guiDict and maps components to x,y,w,h. / [RU] Init: базовый Init; при привязке читает idVec4 из guiDict и раскладывает в x,y,w,h.
	virtual void Init(const char *_name, idWindow *win) {
		// [EN] Base name/binding setup. / [RU] Базовая настройка имени/привязки.
		idWinVar::Init(_name, win);
		// [EN] Bound to dictionary? / [RU] Есть привязка к словарю?
		if (guiDict) {
			// [EN] Read vec4 (x,y,w,h packed). / [RU] Прочитать vec4 (x,y,w,h).
			idVec4 v = guiDict->GetVec4(GetName());
			// [EN] data.x = v.x. / [RU] data.x = v.x.
			data.x = v.x;
			// [EN] data.y = v.y. / [RU] data.y = v.y.
			data.y = v.y;
			// [EN] data.w = v.z. / [RU] data.w = v.z.
			data.w = v.z;
			// [EN] data.h = v.w. / [RU] data.h = v.w.
			data.h = v.w;
		}
	}

	// [EN] operator==(idRectangle): compares data with another rectangle. / [RU] operator==(idRectangle): сравнивает data с другим прямоугольником.
	int	operator==(	const idRectangle &other ) const {
		// [EN] Return comparison result. / [RU] Вернуть результат сравнения.
		return (other == data);
	}

	// [EN] Copy-assignment idWinRectangle -> idWinRectangle: copies base binding/name and data. / [RU] Присваивание idWinRectangle -> idWinRectangle: копирует базу и data.
	idWinRectangle &operator=( const idWinRectangle &other ) {
		// [EN] Copy base guiDict/name. / [RU] Копировать базовые guiDict/name.
		idWinVar::operator=(other);
		// [EN] Copy rectangle data. / [RU] Копировать прямоугольник data.
		data = other.data;
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}
	// [EN] operator=(const idVec4&): stores rectangle from vec4 (implicit conversion) and writes SetVec4 to guiDict if bound. / [RU] operator=(const idVec4&): сохраняет прямоугольник из vec4 и пишет SetVec4 в guiDict при привязке.
	idRectangle &operator=(	const idVec4 &other ) {
		// [EN] Convert vec4 to idRectangle. / [RU] Преобразовать vec4 в idRectangle.
		data = other;
		// [EN] Sync to dictionary if bound. / [RU] Синхронизировать со словарём при привязке.
		if (guiDict) {
			// [EN] Write vec4 form under GetName(). / [RU] Записать vec4-форму под GetName().
			guiDict->SetVec4(GetName(), other);
		}
		// [EN] Return data reference. / [RU] Вернуть ссылку на data.
		return data;
	}

	// [EN] operator=(const idRectangle&): stores new rectangle and writes its ToVec4() form to guiDict if bound. / [RU] operator=(const idRectangle&): сохраняет прямоугольник и пишет его ToVec4() в guiDict при привязке.
	idRectangle &operator=(	const idRectangle &other ) {
		// [EN] Store rectangle data. / [RU] Сохранить прямоугольник.
		data = other;
		// [EN] Sync when bound. / [RU] Синхронизировать при привязке.
		if (guiDict) {
			// [EN] Pack current rectangle as vec4. / [RU] Упаковать прямоугольник как vec4.
			idVec4 v = data.ToVec4();
			// [EN] Write packed vec4 to dictionary. / [RU] Записать vec4 в словарь.
			guiDict->SetVec4(GetName(), v);
		}
		// [EN] Return data reference. / [RU] Вернуть ссылку на data.
		return data;
	}

	// [EN] Implicit conversion to const idRectangle&. / [RU] Неявное преобразование в const idRectangle&.
	operator const idRectangle&() const {
		// [EN] Return data by const reference. / [RU] Вернуть data по const-ссылке.
		return data;
	}

	// [EN] x(): left coordinate accessor. / [RU] x(): доступ к координате left.
	float x() const {
		// [EN] Return data.x. / [RU] Вернуть data.x.
		return data.x;
	}
	// [EN] y(): top coordinate accessor. / [RU] y(): доступ к координате top.
	float y() const {
		// [EN] Return data.y. / [RU] Вернуть data.y.
		return data.y;
	}
	// [EN] w(): width accessor. / [RU] w(): доступ к ширине.
	float w() const {
		// [EN] Return data.w. / [RU] Вернуть data.w.
		return data.w;
	}
	// [EN] h(): height accessor. / [RU] h(): доступ к высоте.
	float h() const {
		// [EN] Return data.h. / [RU] Вернуть data.h.
		return data.h;
	}
	// [EN] Right(): right edge (x + w). / [RU] Right(): правая граница (x + w).
	float Right() const {
		// [EN] Return data.Right(). / [RU] Вернуть data.Right().
		return data.Right();
	}
	// [EN] Bottom(): bottom edge (y + h). / [RU] Bottom(): нижняя граница (y + h).
	float Bottom() const {
		// [EN] Return data.Bottom(). / [RU] Вернуть data.Bottom().
		return data.Bottom();
	}
	// [EN] ToVec4: converts current rectangle to idVec4 in a shared static buffer (non-reentrant). / [RU] ToVec4: преобразует прямоугольник в idVec4 в общем статическом буфере (не реентерабельно).
	idVec4 &ToVec4() {
		// [EN] Single shared static result vector. / [RU] Единственный общий статический вектор результата.
		static idVec4 ret;
		// [EN] Fill with current rectangle vec4. / [RU] Заполнить vec4 текущего прямоугольника.
		ret = data.ToVec4();
		// [EN] Return reference to shared vector. / [RU] Вернуть ссылку на общий вектор.
		return ret;
	}
	// [EN] Set: parses "x,y,w,h" (comma format) or "x y w h" (space format) from text and writes SetVec4 to guiDict if bound. / [RU] Set: разбирает "x,y,w,h" (запятые) или "x y w h" (пробелы) из текста и пишет SetVec4 в guiDict при привязке.
	virtual void Set(const char *val) {
		// [EN] Comma-separated input? / [RU] Ввод через запятые?
		if ( strchr ( val, ',' ) ) {
			// [EN] Parse four comma-separated floats into data.x, y, w, h. / [RU] Разобрать четыре float через запятую в data.x, y, w, h.
			sscanf( val, "%f,%f,%f,%f", &data.x, &data.y, &data.w, &data.h );
		// [EN] Otherwise space-separated format. / [RU] Иначе формат через пробелы.
		} else {
			// [EN] Parse four space-separated floats into rectangle fields. / [RU] Разобрать четыре float через пробелы в поля прямоугольника.
			sscanf( val, "%f %f %f %f", &data.x, &data.y, &data.w, &data.h );
		}
		// [EN] Mirror parsed rectangle to guiDict if bound. / [RU] Зеркалить прямоугольник в guiDict при привязке.
		if (guiDict) {
			// [EN] Pack as vec4. / [RU] Упаковать как vec4.
			idVec4 v = data.ToVec4();
			// [EN] Write vec4 to dictionary. / [RU] Записать vec4 в словарь.
			guiDict->SetVec4(GetName(), v);
		}
	}
	// [EN] Update: re-reads rectangle from guiDict idVec4 when bound and named. / [RU] Update: перечитывает прямоугольник из idVec4 guiDict при привязке и имени.
	virtual void Update() {
		// [EN] Effective name. / [RU] Действующее имя.
		const char *s = GetName();
		// [EN] Bound and named? / [RU] Есть привязка и имя?
		if ( guiDict && s[0] != '\0' ) {
			// [EN] Read packed vec4 from state. / [RU] Прочитать vec4 из состояния.
			idVec4 v = guiDict->GetVec4( s );
			// [EN] data.x = v.x. / [RU] data.x = v.x.
			data.x = v.x;
			// [EN] data.y = v.y. / [RU] data.y = v.y.
			data.y = v.y;
			// [EN] data.w = v.z. / [RU] data.w = v.z.
			data.w = v.z;
			// [EN] data.h = v.w. / [RU] data.h = v.w.
			data.h = v.w;
		}
	}

	// [EN] c_str: formats rectangle as "x y w h" via data.ToVec4().ToString(). / [RU] c_str: форматирует прямоугольник как "x y w h" через data.ToVec4().ToString().
	virtual const char *c_str() const {
		// [EN] Return formatted vec4 string. / [RU] Вернуть строку vec4.
		return data.ToVec4().ToString();
	}

	// [EN] WriteToSaveGame: writes eval and raw idRectangle data. / [RU] WriteToSaveGame: записывает eval и сырые данные idRectangle.
	virtual void WriteToSaveGame( idFile *savefile ) {
		// [EN] Save eval. / [RU] Сохранить eval.
		savefile->Write( &eval, sizeof( eval ) );
		// [EN] Save data. / [RU] Сохранить data.
		savefile->Write( &data, sizeof( data ) );
	}
	// [EN] ReadFromSaveGame: restores eval and raw idRectangle data. / [RU] ReadFromSaveGame: восстанавливает eval и сырые данные idRectangle.
	virtual void ReadFromSaveGame( idFile *savefile ) {
		// [EN] Restore eval. / [RU] Восстановить eval.
		savefile->Read( &eval, sizeof( eval ) );
		// [EN] Restore data. / [RU] Восстановить data.
		savefile->Read( &data, sizeof( data ) );
	}

protected:
	// [EN] Protected state: rectangle data. / [RU] Защищённое состояние: прямоугольник data.
	idRectangle data;
};

/*
====================
[EN] idWinVec2: 2D vector GUI variable stored as idVec2 (x,y) - used for
     positions, sizes, offsets. Bound dictionary sync uses GetVec2/SetVec2;
     converts implicitly to const idVec2&; Set parses "x,y" or "x y"; c_str
     formats ToString(); Zero() zeroes data only and does NOT write back to
     guiDict (original quirk); savegame stores eval + raw idVec2.
[RU] idWinVec2: 2D-векторная переменная GUI на базе idVec2 (x,y) — позиции,
     размеры, смещения. Синхронизация со словарём через GetVec2/SetVec2;
     неявное преобразование в const idVec2&; Set разбирает "x,y" или "x y";
     c_str форматирует ToString(); Zero() обнуляет только data и НЕ пишет в
     guiDict (особенность оригинала); сохранение пишет eval + сырой idVec2.
====================
*/
class idWinVec2 : public idWinVar {
public:
	// [EN] Constructor: base defaults. / [RU] Конструктор: базовые значения.
	idWinVec2() : idWinVar() {};
	// [EN] Destructor: trivial. / [RU] Деструктор: тривиальный.
	~idWinVec2() {};
	// [EN] Init: base Init; if bound loads initial idVec2 from guiDict. / [RU] Init: базовый Init; при привязке загружает idVec2 из guiDict.
	virtual void Init(const char *_name, idWindow *win) {
		// [EN] Base setup. / [RU] Базовая настройка.
		idWinVar::Init(_name, win);
		// [EN] Bound? / [RU] Есть привязка?
		if (guiDict) {
			// [EN] Read vec2 value. / [RU] Прочитать vec2.
			data = guiDict->GetVec2(GetName());
		}
	}
	// [EN] operator==(idVec2): compares data to another vector. / [RU] operator==(idVec2): сравнивает data с другим вектором.
	int	operator==(	const idVec2 &other ) const {
		// [EN] Return comparison result. / [RU] Вернуть результат сравнения.
		return (other == data);
	}
	// [EN] Copy-assignment idWinVec2 -> idWinVec2: copies base binding/name and data. / [RU] Присваивание idWinVec2 -> idWinVec2: копирует базу и data.
	idWinVec2 &operator=( const idWinVec2 &other ) {
		// [EN] Copy base guiDict/name. / [RU] Копировать базовые guiDict/name.
		idWinVar::operator=(other);
		// [EN] Copy vector data. / [RU] Копировать данные вектора.
		data = other.data;
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}

	// [EN] operator=(const idVec2&): stores vector and writes SetVec2 to guiDict if bound. / [RU] operator=(const idVec2&): сохраняет вектор и пишет SetVec2 в guiDict при привязке.
	idVec2 &operator=(	const idVec2 &other ) {
		// [EN] Store vector. / [RU] Сохранить вектор.
		data = other;
		// [EN] Sync to dictionary when bound. / [RU] Синхронизировать со словарём при привязке.
		if (guiDict) {
			// [EN] Write vec2 under GetName(). / [RU] Записать vec2 под GetName().
			guiDict->SetVec2(GetName(), data);
		}
		// [EN] Return data reference. / [RU] Вернуть ссылку на data.
		return data;
	}
	// [EN] x(): horizontal component accessor. / [RU] x(): доступ к горизонтальной компоненте.
	float x() const {
		// [EN] Return data.x. / [RU] Вернуть data.x.
		return data.x;
	}
	// [EN] y(): vertical component accessor. / [RU] y(): доступ к вертикальной компоненте.
	float y() const {
		// [EN] Return data.y. / [RU] Вернуть data.y.
		return data.y;
	}
	// [EN] Set: parses "x,y" (comma) or "x y" (space) into data and writes SetVec2 if bound. / [RU] Set: разбирает "x,y" (запятая) или "x y" (пробел) в data и пишет SetVec2 при привязке.
	virtual void Set(const char *val) {
		// [EN] Comma-separated input? / [RU] Ввод через запятую?
		if ( strchr ( val, ',' ) ) {
			// [EN] Parse two comma-separated floats. / [RU] Разобрать два float через запятую.
			sscanf( val, "%f,%f", &data.x, &data.y );
		// [EN] Space-separated fallback. / [RU] Иначе через пробел.
		} else {
		// [EN] Parse two space-separated floats. / [RU] Разобрать два float через пробел.
		sscanf( val, "%f %f", &data.x, &data.y);
		}
		// [EN] Mirror to guiDict when bound. / [RU] Зеркалить в guiDict при привязке.
		if (guiDict) {
			// [EN] Write parsed vec2 to dictionary. / [RU] Записать vec2 в словарь.
			guiDict->SetVec2(GetName(), data);
		}
	}
	// [EN] Implicit conversion to const idVec2&. / [RU] Неявное преобразование в const idVec2&.
	operator const idVec2&() const {
		// [EN] Return data by const reference. / [RU] Вернуть data по const-ссылке.
		return data;
	}
	// [EN] Update: rereads vec2 from guiDict when bound and named. / [RU] Update: перечитывает vec2 из guiDict при привязке и имени.
	virtual void Update() {
		// [EN] Effective name. / [RU] Действующее имя.
		const char *s = GetName();
		// [EN] Bound and named? / [RU] Есть привязка и имя?
		if ( guiDict && s[0] != '\0' ) {
			// [EN] Read vec2 from state. / [RU] Прочитать vec2 из состояния.
			data = guiDict->GetVec2( s );
		}
	}
	// [EN] c_str: formats vector via data.ToString(). / [RU] c_str: форматирует вектор через data.ToString().
	virtual const char *c_str() const {
		// [EN] Return formatted vec2 string. / [RU] Вернуть строку vec2.
		return data.ToString();
	}
	// [EN] Zero: zeroes data in memory only (does not mirror to guiDict, unlike Vec3/Vec4 Zero). / [RU] Zero: обнуляет data только в памяти (не пишет в guiDict, в отличие от Vec3/Vec4).
	void Zero() {
		// [EN] Set vector components to 0. / [RU] Обнулить компоненты вектора.
		data.Zero();
	}

	// [EN] WriteToSaveGame: writes eval and raw idVec2 data. / [RU] WriteToSaveGame: записывает eval и сырые данные idVec2.
	virtual void WriteToSaveGame( idFile *savefile ) {
		// [EN] Save eval. / [RU] Сохранить eval.
		savefile->Write( &eval, sizeof( eval ) );
		// [EN] Save data. / [RU] Сохранить data.
		savefile->Write( &data, sizeof( data ) );
	}
	// [EN] ReadFromSaveGame: restores eval and idVec2 data. / [RU] ReadFromSaveGame: восстанавливает eval и idVec2 data.
	virtual void ReadFromSaveGame( idFile *savefile ) {
		// [EN] Restore eval. / [RU] Восстановить eval.
		savefile->Read( &eval, sizeof( eval ) );
		// [EN] Restore data. / [RU] Восстановить data.
		savefile->Read( &data, sizeof( data ) );
	}

protected:
	// [EN] Protected state: 2D vector data. / [RU] Защищённое состояние: 2D-вектор data.
	idVec2 data;
};

/*
====================
[EN] idWinVec4: 4-component vector/color GUI variable (colours RGBA, rects,
     material colours, shader params). Stored as idVec4; bound dictionary sync
     uses GetVec4/SetVec4; converts to const idVec4&; Set parses comma or space
     four floats; Zero() zeroes data AND writes back to guiDict; ToVec3()
     returns the xyz sub-vector via idVec4::ToVec3(); savegame stores eval +
     raw idVec4; x/y/z/w accessors return individual components.
[RU] idWinVec4: 4-компонентная векторная/цветовая переменная GUI (цвета RGBA,
     прямоугольники, цвета материалов, параметры шейдеров). Хранится как
     idVec4; синхронизация со словарём через GetVec4/SetVec4; преобразование в
     const idVec4&; Set разбирает четыре float через запятую или пробел; Zero()
     обнуляет data И пишет в guiDict; ToVec3() возвращает xyz-подвектор через
     idVec4::ToVec3(); сохранение пишет eval + сырой idVec4; аксессоры x/y/z/w
     возвращают компоненты.
====================
*/
class idWinVec4 : public idWinVar {
public:
	// [EN] Constructor: base defaults. / [RU] Конструктор: базовые значения.
	idWinVec4() : idWinVar() {};
	// [EN] Destructor: trivial. / [RU] Деструктор: тривиальный.
	~idWinVec4() {};
	// [EN] Init: base Init; if bound loads initial idVec4 from guiDict. / [RU] Init: базовый Init; при привязке загружает idVec4 из guiDict.
	virtual void Init(const char *_name, idWindow *win) {
		// [EN] Base name/binding setup. / [RU] Базовая настройка имени/привязки.
		idWinVar::Init(_name, win);
		// [EN] Bound? / [RU] Есть привязка?
		if (guiDict) {
			// [EN] Read vec4 value. / [RU] Прочитать vec4.
			data = guiDict->GetVec4(GetName());
		}
	}
	// [EN] operator==(idVec4): compares data to another vec4. / [RU] operator==(idVec4): сравнивает data с другим vec4.
	int	operator==(	const idVec4 &other ) const {
		// [EN] Return comparison result. / [RU] Вернуть результат сравнения.
		return (other == data);
	}
	// [EN] Copy-assignment idWinVec4 -> idWinVec4: copies base binding/name and data. / [RU] Присваивание idWinVec4 -> idWinVec4: копирует базу и data.
	idWinVec4 &operator=( const idWinVec4 &other ) {
		// [EN] Copy base guiDict/name. / [RU] Копировать базовые guiDict/name.
		idWinVar::operator=(other);
		// [EN] Copy vec4 data. / [RU] Копировать vec4 data.
		data = other.data;
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}
	// [EN] operator=(const idVec4&): stores vector and writes SetVec4 to guiDict if bound. / [RU] operator=(const idVec4&): сохраняет вектор и пишет SetVec4 в guiDict при привязке.
	idVec4 &operator=(	const idVec4 &other ) {
		// [EN] Store vec4. / [RU] Сохранить vec4.
		data = other;
		// [EN] Sync when bound. / [RU] Синхронизировать при привязке.
		if (guiDict) {
			// [EN] Write vec4 under GetName(). / [RU] Записать vec4 под GetName().
			guiDict->SetVec4(GetName(), data);
		}
		// [EN] Return data reference. / [RU] Вернуть ссылку на data.
		return data;
	}
	// [EN] Implicit conversion to const idVec4&. / [RU] Неявное преобразование в const idVec4&.
	operator const idVec4&() const {
		// [EN] Return data by const reference. / [RU] Вернуть data по const-ссылке.
		return data;
	}

	// [EN] x(): first component accessor (red/x). / [RU] x(): доступ к первой компоненте (red/x).
	float x() const {
		// [EN] Return data.x. / [RU] Вернуть data.x.
		return data.x;
	}

	// [EN] y(): second component accessor (green/y). / [RU] y(): доступ ко второй компоненте (green/y).
	float y() const {
		// [EN] Return data.y. / [RU] Вернуть data.y.
		return data.y;
	}

	// [EN] z(): third component accessor (blue/z). / [RU] z(): доступ к третьей компоненте (blue/z).
	float z() const {
		// [EN] Return data.z. / [RU] Вернуть data.z.
		return data.z;
	}

	// [EN] w(): fourth component accessor (alpha/w). / [RU] w(): доступ к четвёртой компоненте (alpha/w).
	float w() const {
		// [EN] Return data.w. / [RU] Вернуть data.w.
		return data.w;
	}
	// [EN] Set: parses comma-separated or space-separated four floats into data, then writes SetVec4 to guiDict if bound. / [RU] Set: разбирает четыре float через запятую или пробел в data, затем пишет SetVec4 в guiDict при привязке.
	virtual void Set(const char *val) {
		// [EN] Comma-separated input? / [RU] Ввод через запятую?
		if ( strchr ( val, ',' ) ) {
			// [EN] Parse "x,y,z,w" floats. / [RU] Разобрать float "x,y,z,w".
			sscanf( val, "%f,%f,%f,%f", &data.x, &data.y, &data.z, &data.w );
		// [EN] Otherwise space-separated format. / [RU] Иначе через пробелы.
		} else {
			// [EN] Parse "x y z w" floats. / [RU] Разобрать float "x y z w".
			sscanf( val, "%f %f %f %f", &data.x, &data.y, &data.z, &data.w);
		}
		// [EN] Mirror parsed vec4 to guiDict if bound. / [RU] Зеркалить vec4 в guiDict при привязке.
		if ( guiDict ) {
			// [EN] Write vec4 to dictionary. / [RU] Записать vec4 в словарь.
			guiDict->SetVec4( GetName(), data );
		}
	}
	// [EN] Update: re-reads vec4 from guiDict when bound and named. / [RU] Update: перечитывает vec4 из guiDict при привязке и имени.
	virtual void Update() {
		// [EN] Effective name. / [RU] Действующее имя.
		const char *s = GetName();
		// [EN] Bound and named? / [RU] Есть привязка и имя?
		if ( guiDict && s[0] != '\0' ) {
			// [EN] Read vec4 from state. / [RU] Прочитать vec4 из состояния.
			data = guiDict->GetVec4( s );
		}
	}
	// [EN] c_str: formats vector via data.ToString(). / [RU] c_str: форматирует вектор через data.ToString().
	virtual const char *c_str() const {
		// [EN] Return formatted vec4 string. / [RU] Вернуть строку vec4.
		return data.ToString();
	}

	// [EN] Zero: zeroes data and writes zero vec4 back to guiDict when bound. / [RU] Zero: обнуляет data и пишет нулевой vec4 в guiDict при привязке.
	void Zero() {
		// [EN] Zero all four components. / [RU] Обнулить все четыре компоненты.
		data.Zero();
		// [EN] Sync zero to dictionary if bound. / [RU] Синхронизировать ноль со словарём при привязке.
		if ( guiDict ) {
			// [EN] Write zero vec4. / [RU] Записать нулевой vec4.
			guiDict->SetVec4(GetName(), data);
		}
	}

	// [EN] ToVec3: returns xyz sub-vector of the vec4 (first three components). / [RU] ToVec3: возвращает xyz-подвектор vec4 (первые три компоненты).
	const idVec3 &ToVec3() const {
		// [EN] Return idVec4::ToVec3() reference. / [RU] Вернуть ссылку idVec4::ToVec3().
		return data.ToVec3();
	}

	// [EN] WriteToSaveGame: writes eval and raw idVec4 data. / [RU] WriteToSaveGame: записывает eval и сырые данные idVec4.
	virtual void WriteToSaveGame( idFile *savefile ) {
		// [EN] Save eval. / [RU] Сохранить eval.
		savefile->Write( &eval, sizeof( eval ) );
		// [EN] Save data. / [RU] Сохранить data.
		savefile->Write( &data, sizeof( data ) );
	}
	// [EN] ReadFromSaveGame: restores eval and idVec4 data. / [RU] ReadFromSaveGame: восстанавливает eval и idVec4 data.
	virtual void ReadFromSaveGame( idFile *savefile ) {
		// [EN] Restore eval. / [RU] Восстановить eval.
		savefile->Read( &eval, sizeof( eval ) );
		// [EN] Restore data. / [RU] Восстановить data.
		savefile->Read( &data, sizeof( data ) );
	}

protected:
	// [EN] Protected state: 4D vector/color data. / [RU] Защищённое состояние: 4D-вектор/цвет data.
	idVec4 data;
};

/*
====================
[EN] idWinVec3: 3D vector GUI variable stored as idVec3 (x,y,z) - positions,
     offsets, angles-like triples. Bound sync via GetVector/SetVector (note
     dictionary accessors are GetVector/SetVector, not GetVec3); converts to
     const idVec3&; Set parses space-separated "%f %f %f" only (no comma form);
     Zero() zeroes data and writes back to guiDict; c_str uses ToString();
     savegame stores eval + raw idVec3.
[RU] idWinVec3: 3D-векторная переменная GUI на базе idVec3 (x,y,z) — позиции,
     смещения, тройки углов. Синхронизация через GetVector/SetVector (в словаре
     именно GetVector/SetVector, не GetVec3); преобразование в const idVec3&;
     Set разбирает только пробельный формат "%f %f %f" (без запятых); Zero()
     обнуляет data и пишет в guiDict; c_str использует ToString(); сохранение
     пишет eval + сырой idVec3.
====================
*/
class idWinVec3 : public idWinVar {
public:
	// [EN] Constructor: base defaults. / [RU] Конструктор: базовые значения.
	idWinVec3() : idWinVar() {};
	// [EN] Destructor: trivial. / [RU] Деструктор: тривиальный.
	~idWinVec3() {};
	// [EN] Init: base Init; if bound loads initial idVec3 from guiDict via GetVector. / [RU] Init: базовый Init; при привязке загружает idVec3 из guiDict через GetVector.
	virtual void Init(const char *_name, idWindow *win) {
		// [EN] Base setup. / [RU] Базовая настройка.
		idWinVar::Init(_name, win);
		// [EN] Bound? / [RU] Есть привязка?
		if (guiDict) {
			// [EN] Read vec3 value. / [RU] Прочитать vec3.
			data = guiDict->GetVector(GetName());
		}
	}
	// [EN] operator==(idVec3): compares data to another vec3. / [RU] operator==(idVec3): сравнивает data с другим vec3.
	int	operator==(	const idVec3 &other ) const {
		// [EN] Return comparison result. / [RU] Вернуть результат сравнения.
		return (other == data);
	}
	// [EN] Copy-assignment idWinVec3 -> idWinVec3: copies base binding/name and data. / [RU] Присваивание idWinVec3 -> idWinVec3: копирует базу и data.
	idWinVec3 &operator=( const idWinVec3 &other ) {
		// [EN] Copy base guiDict/name. / [RU] Копировать базовые guiDict/name.
		idWinVar::operator=(other);
		// [EN] Copy vec3 data. / [RU] Копировать vec3 data.
		data = other.data;
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}
	// [EN] operator=(const idVec3&): stores vector and writes SetVector to guiDict if bound. / [RU] operator=(const idVec3&): сохраняет вектор и пишет SetVector в guiDict при привязке.
	idVec3 &operator=(	const idVec3 &other ) {
		// [EN] Store vec3. / [RU] Сохранить vec3.
		data = other;
		// [EN] Sync when bound. / [RU] Синхронизировать при привязке.
		if (guiDict) {
			// [EN] Write vector under GetName(). / [RU] Записать вектор под GetName().
			guiDict->SetVector(GetName(), data);
		}
		// [EN] Return data reference. / [RU] Вернуть ссылку на data.
		return data;
	}
	// [EN] Implicit conversion to const idVec3&. / [RU] Неявное преобразование в const idVec3&.
	operator const idVec3&() const {
		// [EN] Return data by const reference. / [RU] Вернуть data по const-ссылке.
		return data;
	}

	// [EN] x(): first component accessor. / [RU] x(): доступ к первой компоненте.
	float x() const {
		// [EN] Return data.x. / [RU] Вернуть data.x.
		return data.x;
	}

	// [EN] y(): second component accessor. / [RU] y(): доступ ко второй компоненте.
	float y() const {
		// [EN] Return data.y. / [RU] Вернуть data.y.
		return data.y;
	}

	// [EN] z(): third component accessor. / [RU] z(): доступ к третьей компоненте.
	float z() const {
		// [EN] Return data.z. / [RU] Вернуть data.z.
		return data.z;
	}

	// [EN] Set: parses space-separated "%f %f %f" only into data and writes SetVector to guiDict if bound. / [RU] Set: разбирает только пробельный "%f %f %f" в data и пишет SetVector в guiDict при привязке.
	virtual void Set(const char *val) {
		// [EN] Parse three floats; comma-separated input is not handled here (original behavior). / [RU] Разобрать три float; формат с запятыми здесь не обрабатывается (поведение оригинала).
		sscanf( val, "%f %f %f", &data.x, &data.y, &data.z);
		// [EN] Mirror to dictionary if bound. / [RU] Зеркалить в словарь при привязке.
		if (guiDict) {
			// [EN] Write vec3 to guiDict. / [RU] Записать vec3 в guiDict.
			guiDict->SetVector(GetName(), data);
		}
	}
	// [EN] Update: re-reads vec3 from guiDict via GetVector when bound and named. / [RU] Update: перечитывает vec3 из guiDict через GetVector при привязке и имени.
	virtual void Update() {
		// [EN] Effective name. / [RU] Действующее имя.
		const char *s = GetName();
		// [EN] Bound and named? / [RU] Есть привязка и имя?
		if ( guiDict && s[0] != '\0' ) {
			// [EN] Read vector from state. / [RU] Прочитать вектор из состояния.
			data = guiDict->GetVector( s );
		}
	}
	// [EN] c_str: formats vector via data.ToString(). / [RU] c_str: форматирует вектор через data.ToString().
	virtual const char *c_str() const {
		// [EN] Return formatted vec3 string. / [RU] Вернуть строку vec3.
		return data.ToString();
	}

	// [EN] Zero: zeroes data and writes zero vec3 back to guiDict when bound. / [RU] Zero: обнуляет data и пишет нулевой vec3 в guiDict при привязке.
	void Zero() {
		// [EN] Zero components. / [RU] Обнулить компоненты.
		data.Zero();
		// [EN] Sync zero if bound. / [RU] Синхронизировать ноль при привязке.
		if (guiDict) {
			// [EN] Write zero vector. / [RU] Записать нулевой вектор.
			guiDict->SetVector(GetName(), data);
		}
	}

	// [EN] WriteToSaveGame: writes eval and raw idVec3 data. / [RU] WriteToSaveGame: записывает eval и сырые данные idVec3.
	virtual void WriteToSaveGame( idFile *savefile ) {
		// [EN] Save eval. / [RU] Сохранить eval.
		savefile->Write( &eval, sizeof( eval ) );
		// [EN] Save data. / [RU] Сохранить data.
		savefile->Write( &data, sizeof( data ) );
	}
	// [EN] ReadFromSaveGame: restores eval and idVec3 data. / [RU] ReadFromSaveGame: восстанавливает eval и idVec3 data.
	virtual void ReadFromSaveGame( idFile *savefile ) {
		// [EN] Restore eval. / [RU] Восстановить eval.
		savefile->Read( &eval, sizeof( eval ) );
		// [EN] Restore data. / [RU] Восстановить data.
		savefile->Read( &data, sizeof( data ) );
	}

protected:
	// [EN] Protected state: 3D vector data. / [RU] Защищённое состояние: 3D-вектор data.
	idVec3 data;
};

/*
====================
[EN] idWinBackground: string variable subclass that additionally resolves a
     material name into an idMaterial pointer (background/skin/decalfx). It
     reads/writes the string in guiDict like idWinStr, and whenever the string
     changes (assignment, Set, Update, ReadFromSaveGame) updates *mat:
     empty string -> NULL, otherwise declManager->FindMaterial(data). The
     target pointer is supplied via SetMaterialPtr(&materialField).
     Original quirk: this class redeclares its own `idStr data` and `mat`,
     shadowing idWinStr::data, and does not override inherited methods such as
     LengthWithoutColors/RemoveColors (they still use the base idWinStr::data).
[RU] idWinBackground: строковая переменная, дополнительно превращающая имя
     материала в указатель idMaterial (фон/скин/декаль). Читает/пишет строку в
     guiDict как idWinStr и при каждом изменении строки (присваивание, Set,
     Update, ReadFromSaveGame) обновляет *mat: пустая строка -> NULL, иначе
     declManager->FindMaterial(data). Целевой указатель задаётся через
     SetMaterialPtr(&полеМатериала).
     Особенность оригинала: класс объявляет собственные `idStr data` и `mat`,
     затеняя idWinStr::data, и не переопределяет унаследованные
     LengthWithoutColors/RemoveColors (они продолжают использовать базовый
     idWinStr::data).
====================
*/
class idWinBackground : public idWinStr {
public:
	// [EN] Constructor: base idWinStr defaults and mat = NULL (no target material pointer yet). / [RU] Конструктор: базовые значения idWinStr и mat = NULL (целевой указатель материала ещё не задан).
	idWinBackground() : idWinStr() {
		// [EN] Initial material pointer target is NULL. / [RU] Целевой указатель материала изначально NULL.
		mat = NULL;
	};
	// [EN] Destructor: trivial (does not own target material pointer). / [RU] Деструктор: тривиальный (не владеет целевым указателем материала).
	~idWinBackground() {};
	// [EN] Init: base idWinStr::Init (name/binding) then if bound re-reads string data from guiDict. / [RU] Init: базовый idWinStr::Init (имя/привязка), затем при привязке перечитывает строку data из guiDict.
	virtual void Init(const char *_name, idWindow *win) {
		// [EN] Run base idWinStr initialization. / [RU] Выполнить базовую инициализацию idWinStr.
		idWinStr::Init(_name, win);
		// [EN] Bound to dictionary? / [RU] Есть привязка к словарю?
		if (guiDict) {
			// [EN] Read string from GUI state (note: reads into own shadowing data). / [RU] Прочитать строку из состояния GUI (в собственное затеняющее data).
			data = guiDict->GetString(GetName());
		}
	}
	// [EN] operator==(idStr): compares own data string with idStr. / [RU] operator==(idStr): сравнивает собственную строку data с idStr.
	int	operator==(	const idStr &other ) const {
		// [EN] Return comparison result. / [RU] Вернуть результат сравнения.
		return (other == data);
	}
	// [EN] operator==(const char*): compares own data with C string. / [RU] operator==(const char*): сравнивает data с C-строкой.
	int	operator==(	const char *other ) const {
		// [EN] Return comparison result. / [RU] Вернуть результат сравнения.
		return (data == other);
	}
	// [EN] operator=(const idStr&): stores string, mirrors to guiDict, and if mat target set resolves material (empty->NULL else FindMaterial(data)); returns own data. / [RU] operator=(const idStr&): сохраняет строку, зеркалит в guiDict и при заданном mat обновляет материал (пусто->NULL иначе FindMaterial(data)); возвращает data.
	idStr &operator=(	const idStr &other ) {
		// [EN] Copy string. / [RU] Скопировать строку.
		data = other;
		// [EN] Mirror to GUI state if bound. / [RU] Зеркалить в состояние GUI при привязке.
		if (guiDict) {
			// [EN] Write string to guiDict. / [RU] Записать строку в guiDict.
			guiDict->Set(GetName(), data);
		}
		// [EN] Update material pointer if one was registered via SetMaterialPtr. / [RU] Обновить указатель материала, если он зарегистрирован через SetMaterialPtr.
		if (mat) {
			// [EN] Empty material name clears the target material pointer. / [RU] Пустое имя материала сбрасывает целевой указатель в NULL.
			if ( data == "" ) {
				// [EN] Set *mat = NULL. / [RU] Установить *mat = NULL.
				(*mat) = NULL;
			// [EN] Non-empty name: resolve via declaration manager. / [RU] Непустое имя: найти через менеджер деклараций.
			} else {
				// [EN] Resolve material by name into *mat. / [RU] Найти материал по имени в *mat.
				(*mat) = declManager->FindMaterial(data);
			}
		}
		// [EN] Return reference to own string data. / [RU] Вернуть ссылку на собственную строку data.
		return data;
	}
	// [EN] Copy-assignment idWinBackground -> idWinBackground: copies base binding/name, own data and target mat pointer, then re-resolves *mat material. / [RU] Присваивание idWinBackground -> idWinBackground: копирует базу, data и указатель mat, затем заново находит материал в *mat.
	idWinBackground &operator=( const idWinBackground &other ) {
		// [EN] Copy base guiDict/name/eval. / [RU] Копировать базовые guiDict/name/eval.
		idWinVar::operator=(other);
		// [EN] Copy own string data. / [RU] Копировать собственную строку data.
		data = other.data;
		// [EN] Share the same target material pointer. / [RU] Использовать тот же целевой указатель материала.
		mat = other.mat;
		// [EN] Re-resolve material into shared target if present. / [RU] Заново найти материал в общем указателе при наличии.
		if (mat) {
			// [EN] Empty string -> clear material. / [RU] Пустая строка -> сбросить материал.
			if ( data == "" ) {
				// [EN] *mat = NULL. / [RU] *mat = NULL.
				(*mat) = NULL;
			// [EN] Else resolve material by copied name. / [RU] Иначе найти материал по имени.
			} else {
				// [EN] Find material into *mat. / [RU] Найти материал в *mat.
				(*mat) = declManager->FindMaterial(data);
			}
		}
		// [EN] Return *this. / [RU] Вернуть *this.
		return *this;
	}
	// [EN] Implicit conversion to const char* (data.c_str()). / [RU] Неявное преобразование в const char* (data.c_str()).
	operator const char *() const {
		// [EN] Return C string of own data. / [RU] Вернуть C-строку data.
		return data.c_str();
	}
	// [EN] Implicit conversion to const idStr&. / [RU] Неявное преобразование в const idStr&.
	operator const idStr &() const {
		// [EN] Return own data by reference. / [RU] Вернуть data по ссылке.
		return data;
	}
	// [EN] Length: refreshes own data from guiDict whenever bound (even if name empty? GetString("")), returns string length. / [RU] Length: обновляет собственное data из guiDict при любой привязке (даже с пустым именем), возвращает длину.
	int Length() {
		// [EN] Bound? / [RU] Есть привязка?
		if (guiDict) {
			// [EN] Re-read current string. / [RU] Перечитать текущую строку.
			data = guiDict->GetString(GetName());
		}
		// [EN] Return data length. / [RU] Вернуть длину data.
		return data.Length();
	}
	// [EN] c_str: returns C string of own data without refreshing dictionary. / [RU] c_str: возвращает C-строку data без обновления из словаря.
	virtual const char *c_str() const {
		// [EN] Return data.c_str(). / [RU] Вернуть data.c_str().
		return data.c_str();
	}

	// [EN] Set: assigns text to own data, writes guiDict if bound, and updates *mat if registered. / [RU] Set: присваивает текст в data, пишет в guiDict при привязке и обновляет *mat при регистрации.
	virtual void Set(const char *val) {
		// [EN] Copy text to data. / [RU] Скопировать текст в data.
		data = val;
		// [EN] Mirror to GUI state if bound. / [RU] Зеркалить в состояние GUI при привязке.
		if (guiDict) {
			// [EN] Write string to guiDict. / [RU] Записать строку в guiDict.
			guiDict->Set(GetName(), data);
		}
		// [EN] Update material pointer if registered. / [RU] Обновить материал при регистрации.
		if (mat) {
			// [EN] Empty name clears material. / [RU] Пустое имя сбрасывает материал.
			if ( data == "" ) {
				// [EN] *mat = NULL. / [RU] *mat = NULL.
				(*mat) = NULL;
			// [EN] Non-empty name resolves material. / [RU] Непустое имя находит материал.
			} else {
				// [EN] Find material by name. / [RU] Найти материал по имени.
				(*mat) = declManager->FindMaterial(data);
			}
		}
	}

	// [EN] Update: if bound and named, re-reads string and updates material pointer when registered. / [RU] Update: при привязке и имени перечитывает строку и обновляет материал при регистрации.
	virtual void Update() {
		// [EN] Effective name. / [RU] Действующее имя.
		const char *s = GetName();
		// [EN] Bound and named? / [RU] Есть привязка и имя?
		if ( guiDict && s[0] != '\0' ) {
			// [EN] Re-read string. / [RU] Перечитать строку.
			data = guiDict->GetString( s );
			// [EN] Update material pointer if registered. / [RU] Обновить материал при регистрации.
			if (mat) {
				// [EN] Empty string clears material. / [RU] Пустая строка сбрасывает материал.
				if ( data == "" ) {
					// [EN] *mat = NULL. / [RU] *mat = NULL.
					(*mat) = NULL;
				// [EN] Else resolve material. / [RU] Иначе найти материал.
				} else {
					// [EN] Find material into *mat. / [RU] Найти материал в *mat.
					(*mat) = declManager->FindMaterial(data);
				}
			}
		}
	}

	// [EN] Size: base idWinVar::Size plus own data allocated capacity. / [RU] Size: базовый idWinVar::Size плюс выделенная ёмкость data.
	virtual size_t Size() {
		// [EN] Base estimate. / [RU] Базовая оценка.
		size_t sz = idWinVar::Size();
		// [EN] Add string buffer. / [RU] Добавить буфер строки.
		return sz +data.Allocated();
	}

	// [EN] SetMaterialPtr: registers a target idMaterial* slot that this variable updates when its string changes. / [RU] SetMaterialPtr: регистрирует целевой слот idMaterial*, обновляемый при изменении строки.
	void SetMaterialPtr( const idMaterial **m ) {
		// [EN] Store pointer to the material field. / [RU] Сохранить указатель на поле материала.
		mat = m;
	}

	// [EN] WriteToSaveGame: writes eval, string length int and raw bytes (no NUL) like idWinStr. / [RU] WriteToSaveGame: записывает eval, int длины и сырые байты строки (без NUL), как idWinStr.
	virtual void WriteToSaveGame( idFile *savefile ) {
		// [EN] Save eval. / [RU] Сохранить eval.
		savefile->Write( &eval, sizeof( eval ) );

		// [EN] String length in bytes. / [RU] Длина строки в байтах.
		int len = data.Length();
		// [EN] Write length int. / [RU] Записать int длины.
		savefile->Write( &len, sizeof( len ) );
		// [EN] Write bytes only when non-empty. / [RU] Писать байты только при непустой строке.
		if ( len > 0 ) {
			// [EN] Write raw chars. / [RU] Записать сырые символы.
			savefile->Write( data.c_str(), len );
		}
	}
	// [EN] ReadFromSaveGame: reads eval, len, string bytes into data and resolves material pointer (len>0 -> FindMaterial(data), else NULL). / [RU] ReadFromSaveGame: читает eval, len, байты строки в data и обновляет материал (len>0 -> FindMaterial(data), иначе NULL).
	virtual void ReadFromSaveGame( idFile *savefile ) {
		// [EN] Restore eval. / [RU] Восстановить eval.
		savefile->Read( &eval, sizeof( eval ) );

		// [EN] Length buffer. / [RU] Переменная длины.
		int len;
		// [EN] Read length int. / [RU] Прочитать int длины.
		savefile->Read( &len, sizeof( len ) );
		// [EN] Read payload when len > 0 (len 0 leaves old data intact). / [RU] Читать содержимое при len > 0 (при 0 старые data остаются).
		if ( len > 0 ) {
			// [EN] Prepare data buffer of len spaces/NUL. / [RU] Подготовить буфер data из len пробелов/NUL.
			data.Fill( ' ', len );
			// [EN] Read len raw bytes. / [RU] Прочитать len сырых байт.
			savefile->Read( &data[0], len );
		}
		// [EN] Update material target if registered. / [RU] Обновить материал при регистрации.
		if ( mat ) {
			// [EN] Non-empty saved length -> resolve material. / [RU] Непустая длина -> найти материал.
			if ( len > 0 ) {
				// [EN] Resolve material into *mat. / [RU] Найти материал в *mat.
				(*mat) = declManager->FindMaterial( data );
			// [EN] Empty saved length -> clear material. / [RU] Пустая длина -> сбросить материал.
			} else {
				// [EN] *mat = NULL. / [RU] *mat = NULL.
				(*mat) = NULL;
			}
		}
	}

protected:
	// [EN] Protected state: own string data (shadows idWinStr::data). / [RU] Защищённое состояние: собственная строка data (затеняет idWinStr::data).
	idStr data;
	// [EN] mat: optional pointer to external idMaterial* field updated on changes (pointed field set to NULL or FindMaterial result). / [RU] mat: необязательный указатель на внешнее поле idMaterial*, обновляемое при изменениях (поле получает NULL или результат FindMaterial).
	const idMaterial **mat;
};

/*
====================
[EN] Existing comment translation: "idMultiWinVar multiplexes access to a list
     of idWinVar*" - it inherits idList<idWinVar*> and forwards Set/Update/
     SetGuiInfo to every variable in the list (raw pointers, no ownership).
[RU] Перевод существующего комментария: «idMultiWinVar мультиплексирует доступ
     к списку idWinVar*» — наследует idList<idWinVar*> и передаёт Set/Update/
     SetGuiInfo каждой переменной списка (сырые указатели, без владения).
====================
*/
/*
================
idMultiWinVar
multiplexes access to a list if idWinVar*
================
*/
// [EN] idMultiWinVar: list of winvar pointers sharing one Set/Update/SetGuiInfo call (e.g. a window property split across several variables). / [RU] idMultiWinVar: список указателей winvar с общим вызовом Set/Update/SetGuiInfo (свойство окна, объединённое из нескольких переменных).
class idMultiWinVar : public idList< idWinVar * > {
public:
	// [EN] Set: assigns text val to every variable in the list (implemented in Winvar.cpp). / [RU] Set: присваивает текст val каждой переменной списка (в Winvar.cpp).
	void Set( const char *val );
	// [EN] Update: calls Update() on every variable in the list to refresh from GUI state (implemented in Winvar.cpp). / [RU] Update: вызывает Update() у каждой переменной списка для обновления из состояния GUI (в Winvar.cpp).
	void Update( void );
	// [EN] SetGuiInfo: binds every variable to dict using its current c_str() text as lookup key (implemented in Winvar.cpp). / [RU] SetGuiInfo: привязывает каждую переменную к dict, используя её текущий текст c_str() как ключ (в Winvar.cpp).
	void SetGuiInfo( idDict *dict );
};

// [EN] End of Winvar.h include guard (closes __WINVAR_H__). / [RU] Конец защиты включения Winvar.h (закрывает __WINVAR_H__).
#endif /* !__WINVAR_H__ */

