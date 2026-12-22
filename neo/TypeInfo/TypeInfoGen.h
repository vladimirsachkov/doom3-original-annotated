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

// [EN] Include guard: prevents this header from being included more than once.
// [RU] Защита от повторного включения этого заголовка.
#ifndef __TYPEINFOGEN_H__
#define __TYPEINFOGEN_H__

/*
===================================================================================

	Type Info Generator

	- template classes are commented out (different instantiations are not identified)
	- bit fields are commented out (cannot get the address of bit fields)
	- multiple inheritance is not supported (only tracks a single super type)

===================================================================================
*/

/*
===================================================================================
[RU] Перевод ограничений, перечисленных выше:
[EN] Russian translation of the limitations listed above:

[RU] - шаблонные классы закомментированы в выводе (различные инстанцирования не различаются)
[EN] - template classes are commented out (different instantiations are not identified)
[RU] - битовые поля закомментированы в выводе (нельзя взять адрес битового поля)
[EN] - bit fields are commented out (cannot get the address of bit fields)
[RU] - множественное наследование не поддерживается (отслеживается только один базовый тип)
[EN] - multiple inheritance is not supported (only tracks a single super type)
===================================================================================
*/

/*
[EN] TypeInfoGen.h - data structures and parser interface of the Type Info Generator.
[RU] TypeInfoGen.h - структуры данных и интерфейс парсера генератора информации о типах.

[EN] The generator parses C++ sources with idParser (normally one translation unit
     that includes all needed headers), collects constants, enums, classes,
     structs and unions with their non-static data members, and writes a C++
     header with static reflection tables (constantInfo_t, enumTypeInfo_t,
     classTypeInfo_t) consumed by idTypeInfoTools in the game code.
[RU] Генератор разбирает исходники C++ с помощью idParser (обычно один файл
     трансляции, включающий все нужные заголовки), собирает константы,
     перечисления, классы, структуры и объединения с их нестатическими полями
     данных и записывает заголовок C++ со статическими таблицами отражения
     (constantInfo_t, enumTypeInfo_t, classTypeInfo_t), которые использует
     idTypeInfoTools в коде игры.
*/

/*
[EN] idConstantInfo - one named constant collected by the generator.
     Created for const/static class members initialized with '=' and for every
     enumerator of a parsed enum (enumerators are stored with type "int").
[RU] idConstantInfo - одна именованная константа, собранная генератором.
     Создаётся для членов класса с const/static и инициализатором '=', а также
     для каждого элемента разобранного перечисления (элементы сохраняются
     с типом "int").
*/
class idConstantInfo {
public:
	idStr						name;	// [EN] Qualified constant name as "scope + name" (scope ends with "::" inside classes). [RU] Квалифицированное имя константы "scope + name" (scope заканчивается на "::" внутри классов).
	idStr						type;	// [EN] Declared C++ type text; "int" for enumerators. [RU] Текст объявленного типа C++; "int" для элементов перечислений.
	idStr						value;	// [EN] Expression text with known constants substituted by decimal integers; for enumerators a decimal integer. [RU] Текст выражения, где известные константы заменены десятичными целыми; для элементов перечислений — десятичное целое.
};

/*
[EN] idEnumValueInfo - a single enumerator: its name and integer value.
[RU] idEnumValueInfo - один элемент перечисления: имя и целочисленное значение.
*/
class idEnumValueInfo {
public:
	idStr						name;	// [EN] Enumerator identifier as written in the source. [RU] Идентификатор элемента перечисления, как он записан в исходнике.
	int							value;	// [EN] Value assigned to the enumerator (explicit or incremented from the previous one). [RU] Значение элемента перечисления (заданное явно или увеличенное относительно предыдущего).
};

/*
[EN] idEnumTypeInfo - metadata of one parsed enum: name, scope, flags and values.
[RU] idEnumTypeInfo - метаданные одного разобранного перечисления: имя, область видимости, флаги и значения.
*/
class idEnumTypeInfo {
public:
	idStr						typeName;	// [EN] Enum name; "enum_<index>" when unnamed, or the typedef alias for "typedef enum". [RU] Имя перечисления; "enum_<index>" для безымянного или псевдоним из "typedef enum".
	idStr						scope;		// [EN] Enclosing scope prefix (ends with "::" inside a class/namespace, empty at global scope). [RU] Префикс охватывающей области видимости (заканчивается на "::" внутри класса/пространства имён, пуст в глобальной области).
	bool						unnamed;	// [EN] True if the enum had no name of its own. [RU] Истина, если у перечисления не было собственного имени.
	bool						isTemplate;	// [EN] True if declared inside a template class; emitted enum lines are commented out (instantiations are not distinguished). [RU] Истина, если объявлено внутри шаблонного класса; строки перечисления в выводе закомментированы (инстанцирования не различаются).
	idList<idEnumValueInfo>		values;		// [EN] Enumerators in declaration order. [RU] Элементы перечисления в порядке объявления.
};

/*
[EN] idClassVariableInfo - one non-static data member of a class/struct/union.
[RU] idClassVariableInfo - одно нестатическое поле данных класса/структуры/объединения.
*/
class idClassVariableInfo {
public:
	idStr						name;	// [EN] Data member name. [RU] Имя поля данных.
	idStr						type;	// [EN] Member type text (including pointer stars); arrays get an "[N]" suffix with N = product of dimensions. [RU] Текст типа поля (включая звёздочки указателя); массивам добавляется суффикс "[N]", где N — произведение размерностей.
	int							bits;	// [EN] Bit-field width, or 0 for a regular member; bit-field lines are commented out in the output. [RU] Ширина битового поля или 0 для обычного поля; строки битовых полей в выводе закомментированы.
};

/*
[EN] idClassTypeInfo - metadata of one parsed class, struct, union or namespace body holder.
[RU] idClassTypeInfo - метаданные одного разобранного класса, структуры, объединения или контейнера тела пространства имён.
*/
class idClassTypeInfo {
public:
	idStr						typeName;	// [EN] Type name; "class_<index>" when unnamed; template arguments are appended for template classes. [RU] Имя типа; "class_<index>" для безымянного; для шаблонных классов добавляются аргументы шаблона.
	idStr						superType;	// [EN] Single tracked base class name (with template arguments if any); with several bases only the last parsed one remains and a warning is printed. [RU] Единственный отслеживаемый базовый класс (с аргументами шаблона, если они есть); при нескольких базах остаётся только последняя разобранная и выводится предупреждение.
	idStr						scope;		// [EN] Enclosing scope prefix (ends with "::" inside a class/namespace, empty at global scope). [RU] Префикс охватывающей области видимости (заканчивается на "::" внутри класса/пространства имён, пуст в глобальной области).
	bool						unnamed;	// [EN] True if the class/struct/union had no name; its generated lines are commented out. [RU] Истина, если у класса/структуры/объединения не было имени; его строки в выводе закомментированы.
	bool						isTemplate;	// [EN] True if this is a template class; its generated lines are commented out. [RU] Истина, если это шаблонный класс; его строки в выводе закомментированы.
	idList<idClassVariableInfo>	variables;	// [EN] Collected non-static data members in declaration order. [RU] Собранные нестатические поля данных в порядке объявления.
};

/*
[EN] idTypeInfoGen - Type Info Generator: parses C++ text into metadata lists and
     writes the generated reflection header.
[RU] idTypeInfoGen - генератор информации о типах: разбирает текст C++ в списки
     метаданных и записывает сгенерированный заголовок отражения.
*/
class idTypeInfoGen {
public:
	/*
	[EN] Constructor. All member lists start empty; no parsing happens here.
	[RU] Конструктор. Все списки членов изначально пусты; разбор здесь не выполняется.
	*/
								idTypeInfoGen( void );
	/*
	[EN] Destructor. Frees all heap-allocated constants, enums and classes.
	[RU] Деструктор. Освобождает все размещённые в куче константы, перечисления и классы.
	*/
								~idTypeInfoGen( void );

	/*
	[EN] Adds a preprocessor define that will be applied to the parsed source.
	[RU] Добавляет макроопределение препроцессора, которое будет применено к разбираемому исходнику.

	@param define [EN] Define text in idParser::AddDefine format (e.g. "GAME_DLL"). [RU] Текст определения в формате idParser::AddDefine (например, "GAME_DLL").
	*/
	void						AddDefine( const char *define );
	/*
	[EN] Lists ".cpp" files under path, parses the first loadable one and fills
	     the constants/enums/classes lists. Prints a summary to the console.
	[RU] Перечисляет файлы ".cpp" в path, разбирает первый успешно загруженный
	     и заполняет списки constants/enums/classes. Выводит сводку в консоль.

	@param path [EN] Relative directory path searched recursively for ".cpp" files (e.g. "game"). [RU] Относительный путь к каталогу, рекурсивно просматриваемому в поисках файлов ".cpp" (например, "game").
	*/
	void						CreateTypeInfo( const char *path );
	/*
	[EN] Writes the collected metadata as a generated C++ header with static
	     *_typeInfo tables.
	[RU] Записывает собранные метаданные в виде сгенерированного заголовка C++
	     со статическими таблицами *_typeInfo.

	@param fileName [EN] Relative output file name/path resolved through the file system. [RU] Относительное имя/путь выходного файла, преобразуемый файловой системой.
	*/
	void						WriteTypeInfo( const char *fileName ) const;

private:
	idStrList					defines;	// [EN] Preprocessor defines added via AddDefine; applied to the parser in CreateTypeInfo. [RU] Макроопределения, добавленные через AddDefine; применяются к парсеру в CreateTypeInfo.

	// [EN] Owning lists of metadata records; pointed objects are deleted in the destructor. [RU] Владеющие списки записей метаданных; объекты по указателям удаляются в деструкторе.
	idList<idConstantInfo *>	constants;	// [EN] All collected constants and enumerators. [RU] Все собранные константы и элементы перечислений.
	idList<idEnumTypeInfo *>	enums;		// [EN] All collected enum types. [RU] Все собранные типы перечислений.
	idList<idClassTypeInfo *>	classes;	// [EN] All collected classes, structs and unions (including template classes). [RU] Все собранные классы, структуры и объединения (включая шаблонные классы).

	// [EN] Statistics computed in CreateTypeInfo for the console summary and generated banner. [RU] Статистика, вычисляемая в CreateTypeInfo для сводки в консоли и баннера сгенерированного файла.
	int							numTemplates;		// [EN] Number of recorded classes with isTemplate == true. [RU] Количество записанных классов с isTemplate == true.
	int							maxInheritance;		// [EN] Maximum inheritance depth among recorded classes. [RU] Максимальная глубина наследования среди записанных классов.
	idStr						maxInheritanceClass;	// [EN] typeName of the class with maxInheritance; empty if there are no classes. [RU] typeName класса с maxInheritance; пусто, если классов нет.

	/*
	[EN] Recursively counts recorded base classes above typeName using superType links.
	     Exact case-sensitive lookup in `classes`; returns 0 if not found or no base.
	     No cycle protection is present (C++ hierarchies are assumed acyclic).
	[RU] Рекурсивно считает записанные базовые классы выше typeName по ссылкам superType.
	     Точный регистрозависимый поиск в `classes`; возвращает 0, если класс не найден
	     или базовый тип не записан. Защиты от циклов нет (предполагается ацикличность иерархии C++).

	@param typeName [EN] Unqualified class name to start from. [RU] Неквалифицированное имя класса, с которого начинается поиск.
	@return [EN] Number of inheritance levels (0 if not found or no base). [RU] Количество уровней наследования (0, если класс не найден или базового типа нет).
	*/
	int							GetInheritance( const char *typeName ) const;
	/*
	[EN] Evaluates an integer constant expression by wrapping it into the parser's
	     $evalint(...) directive; expressions containing "::" are not evaluated.
	[RU] Вычисляет целочисленное константное выражение, оборачивая его в директиву
	     парсера $evalint(...); выражения, содержащие "::", не вычисляются.

	@param string [EN] Expression text (constants already substituted or parsed by the expression evaluator). [RU] Текст выражения (константы уже подставлены или вычисляются вычислителем выражений).
	@return [EN] Evaluated integer; 0 if the string contains "::" or cannot be evaluated. [RU] Вычисленное целое; 0, если строка содержит "::" или не может быть вычислена.
	*/
	int							EvaluateIntegerString( const idStr &string );
	/*
	[EN] Evaluates a floating-point constant expression via $evalfloat(...).
	[RU] Вычисляет вещественное константное выражение через $evalfloat(...).

	@param string [EN] Expression text to evaluate. [RU] Текст выражения для вычисления.
	@return [EN] Evaluated float; 0.0f if the string contains "::" or cannot be evaluated. [RU] Вычисленное число; 0.0f, если строка содержит "::" или не может быть вычислена.
	*/
	float						EvaluateFloatString( const idStr &string );
	/*
	[EN] Finds a previously collected constant by its exact full name.
	[RU] Находит ранее собранную константу по её точному полному имени.

	@param name [EN] Constant name to match (exact, case-sensitive). [RU] Имя константы для сравнения (точное, регистрозависимое).
	@return [EN] Pointer to the constant record, or NULL if not found. [RU] Указатель на запись константы или NULL, если не найдено.
	*/
	idConstantInfo *			FindConstant( const char *name );
	/*
	[EN] Resolves an integer constant used in a constant expression: first tries
	     scope + name, then the unqualified name. Warns via src and returns 0 if unknown.
	[RU] Разрешает целочисленную константу из константного выражения: сначала ищет
	     scope + name, затем неквалифицированное имя. При отсутствии предупреждает через src и возвращает 0.

	@param scope [EN] Current scope prefix (usually ends with "::"). [RU] Префикс текущей области видимости (обычно заканчивается на "::").
	@param name [EN] Constant identifier, possibly qualified with "::". [RU] Идентификатор константы, возможно квалифицированный через "::".
	@param src [EN] Parser used to report an unknown-value warning. [RU] Парсер, используемый для вывода предупреждения о неизвестном значении.
	@return [EN] Integer value of the constant, or 0 if unknown. [RU] Целочисленное значение константы или 0, если константа неизвестна.
	*/
	int							GetIntegerConstant( const char *scope, const char *name, idParser &src );
	/*
	[EN] Floating-point counterpart of GetIntegerConstant: looks up the constant
	     in scope + name, then in name, and evaluates it with EvaluateFloatString.
	     Defined for completeness but not called anywhere in this generator.
	[RU] Вещественный аналог GetIntegerConstant: ищет константу в scope + name,
	     затем в name, и вычисляет её через EvaluateFloatString.
	     Определён для полноты, но нигде в этом генераторе не вызывается.

	@param scope [EN] Current scope prefix (usually ends with "::"). [RU] Префикс текущей области видимости (обычно заканчивается на "::").
	@param name [EN] Constant identifier, possibly qualified with "::". [RU] Идентификатор константы, возможно квалифицированный через "::".
	@param src [EN] Parser used to report an unknown-value warning. [RU] Парсер, используемый для вывода предупреждения о неизвестном значении.
	@return [EN] Floating-point value of the constant, or 0.0f if unknown. [RU] Вещественное значение константы или 0.0f, если константа неизвестна.
	*/
	float						GetFloatConstant( const char *scope, const char *name, idParser &src );
	/*
	[EN] Parses one or more "[...]" array dimensions starting at the current parser
	     position and returns the product of the evaluated sizes. Named constants
	     inside dimensions are resolved through GetIntegerConstant. Empty brackets
	     and zero-valued dimensions leave the product unchanged.
	[RU] Разбирает одну или несколько размерностей массива "[...]" с текущей позиции
	     парсера и возвращает произведение вычисленных размеров. Именованные константы
	     внутри размерностей разрешаются через GetIntegerConstant. Пустые скобки
	     и нулевые размерности не меняют произведение.

	@param scope [EN] Current scope prefix for resolving named constants. [RU] Префикс текущей области видимости для разрешения именованных констант.
	@param src [EN] Parser positioned at a possible array suffix. [RU] Парсер, установленный на возможный суффикс массива.
	@return [EN] Product of array sizes, or 0 if the next token is not "[". [RU] Произведение размеров массива или 0, если следующий токен не "[".
	*/
	int							ParseArraySize( const char *scope, idParser &src );
	/*
	[EN] Reads a constant expression up to a top-level ';', ',' or '}' (parentheses
	     are tracked), pushes the terminator back, substitutes known constant names
	     with their decimal integer values and appends the resulting text to value.
	[RU] Читает константное выражение до ';', ',' или '}' верхнего уровня (с учётом
	     вложенности круглых скобок), возвращает терминатор в поток, заменяет известные
	     имена констант их десятичными значениями и дописывает результат в value.

	@param scope [EN] Current scope prefix for constant lookup. [RU] Префикс текущей области видимости для поиска констант.
	@param src [EN] Parser positioned at the start of the expression. [RU] Парсер, установленный на начало выражения.
	@param value [EN] Output string; the substituted expression text is appended to it. [RU] Выходная строка; в неё дописывается текст выражения с подставленными константами.
	*/
	void						ParseConstantValue( const char *scope, idParser &src, idStr &value );
	/*
	[EN] Parses an enum declaration (optionally typedef'd), records its values,
	     registers each enumerator as an integer constant in the global list, and
	     returns the new enum metadata (or NULL if the body '{' is missing).
	[RU] Разбирает объявление enum (в том числе typedef), сохраняет его значения,
	     регистрирует каждый элемент как целочисленную константу в глобальном списке
	     и возвращает метаданные перечисления (или NULL, если нет тела '{').

	@param scope [EN] Enclosing scope prefix used for the enum and its constants. [RU] Префикс охватывающей области видимости для перечисления и его констант.
	@param isTemplate [EN] True if the enum is declared inside a template class. [RU] Истина, если перечисление объявлено внутри шаблонного класса.
	@param typeDef [EN] True for "typedef enum { ... } Name;": reads the alias after '}'. [RU] Истина для "typedef enum { ... } Name;": читает псевдоним после '}'.
	@param src [EN] Parser positioned after the "enum" keyword. [RU] Парсер, установленный после ключевого слова "enum".
	@return [EN] New idEnumTypeInfo, or NULL if the enum has no '{' body. [RU] Новый idEnumTypeInfo или NULL, если у перечисления нет тела '{'.
	*/
	idEnumTypeInfo *			ParseEnumType( const char *scope, bool isTemplate, bool typeDef, idParser &src );
	/*
	[EN] Parses a class/struct/union (optionally typedef'd) including its single
	     inheritance base and body, appends nested definitions/constants to the
	     global lists via ParseScope, and returns the new class metadata (or NULL
	     if no '{' body is present).
	[RU] Разбирает class/struct/union (в том числе typedef), включая один базовый
	     класс и тело, добавляет вложенные определения/константы в глобальные списки
	     через ParseScope и возвращает метаданные класса (или NULL, если нет тела '{').

	@param scope [EN] Enclosing scope prefix for the class and its members. [RU] Префикс охватывающей области видимости для класса и его членов.
	@param templateArgs [EN] Template argument text already formatted as "< ... >" (or ""). [RU] Текст аргументов шаблона, отформатированный как "< ... >" (или "").
	@param isTemplate [EN] True for template classes ("template<...> class"). [RU] Истина для шаблонных классов ("template<...> class").
	@param typeDef [EN] True for typedef class/struct/union: reads the alias after '}'. [RU] Истина для typedef class/struct/union: читает псевдоним после '}'.
	@param src [EN] Parser positioned after the "class"/"struct"/"union" keyword. [RU] Парсер, установленный после ключевого слова "class"/"struct"/"union".
	@return [EN] New idClassTypeInfo, or NULL if the class body '{' is missing. [RU] Новый idClassTypeInfo или NULL, если отсутствует тело класса '{'.
	*/
	idClassTypeInfo *			ParseClassType( const char *scope, const char *templateArgs, bool isTemplate, bool typeDef, idParser &src );
	/*
	[EN] Token-level state machine that parses a scope body (class/struct/union
	     body or a whole top-level source file) until its closing '}' (or EOF).
	     Records non-static data members into typeInfo->variables, adds constants
	     to the global list, recurses into nested classes/enums/namespaces, and
	     skips methods, friends, template functions and unknown typedefs.
	[RU] Токенный автомат, разбирающий тело области видимости (тело класса/структуры/
	     объединения или весь исходный файл верхнего уровня) до закрывающей '}' (или EOF).
	     Записывает нестатические поля данных в typeInfo->variables, добавляет константы
	     в глобальный список, рекурсивно разбирает вложенные классы/перечисления/
	     пространства имён и пропускает методы, friend-объявления, шаблонные функции
	     и прочие typedef.

	@param scope [EN] Scope prefix ("...::") used for nested definitions and constant names. [RU] Префикс области видимости ("...::") для вложенных определений и имён констант.
	@param isTemplate [EN] True if the enclosing scope is a template class; propagated to nested types. [RU] Истина, если охватывающая область — шаблонный класс; передаётся вложенным типам.
	@param src [EN] Parser positioned just after the opening '{' (or at file start). [RU] Парсер, установленный сразу после открывающей '{' (или в начале файла).
	@param typeInfo [EN] Class metadata receiving data members; at top level a temporary object whose collected variables are discarded. [RU] Метаданные класса, принимающие поля данных; на верхнем уровне — временный объект, чьи переменные отбрасываются.
	*/
	void						ParseScope( const char *scope, bool isTemplate, idParser &src, idClassTypeInfo *typeInfo );
};

// [EN] End of the include guard.
// [RU] Конец защиты от повторного включения.
#endif /* !__TYPEINFOGEN_H__ */
