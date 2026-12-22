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
// [EN] Precompiled header: idlib, framework globals and standard headers.
// [RU] Предкомпилированный заголовок: idlib, глобальные объекты framework и стандартные заголовки.
#include "../idlib/precompiled.h"
// [EN] Stop the precompiled header at this point (MSVC).
// [RU] Останавливает предкомпилированный заголовок в этом месте (MSVC).
#pragma hdrstop

// [EN] Declarations of the metadata structures and idTypeInfoGen.
// [RU] Объявления структур метаданных и idTypeInfoGen.
#include "TypeInfoGen.h"

/*
[EN] Version string of the generator; printed in the console banner and embedded
     in the banner comment of every generated type-info header.
[RU] Строка версии генератора; выводится в консольном баннере и встраивается
     в комментарий-баннер каждого сгенерированного заголовка типов.
*/
#define TYPE_INFO_GEN_VERSION		"1.0"

/*
[EN] TypeInfoGen.cpp - implementation of the Type Info Generator.
[RU] TypeInfoGen.cpp - реализация генератора информации о типах.

[EN] The generator is a lightweight C++ declaration scanner built on idParser:
     - idParser performs preprocessing (#include, #define, comments, conditionals)
       using the defines added through AddDefine(); LEXFL_NOBASEINCLUDES skips
       <...> system includes.
     - ParseScope() walks the token stream of the translation unit and class
       bodies, collecting constants, enums, classes/structs/unions and their
       non-static data members into the owning lists.
     - Type names and constant expressions are resolved through the collected
       constants list (EvaluateIntegerString uses the $evalint parser directive).
     - WriteTypeInfo() serializes the collected metadata into a C++ header with
       static tables of constants, enums, class variables and classes.
[RU] Генератор представляет собой облегчённый сканер объявлений C++ на базе idParser:
     - idParser выполняет препроцессинг (#include, #define, комментарии, условные
       ветви), используя определения из AddDefine(); LEXFL_NOBASEINCLUDES пропускает
       системные включения <...>.
     - ParseScope() обходит поток токенов файла трансляции и тел классов, собирая
       константы, перечисления, классы/структуры/объединения и их нестатические
       поля данных в списки-владельцы.
     - Имена типов и константные выражения разрешаются через список собранных
       констант (EvaluateIntegerString использует директиву парсера $evalint).
     - WriteTypeInfo() сериализует собранные метаданные в заголовок C++ со
       статическими таблицами констант, перечислений, полей и классов.
*/

/*
================
idTypeInfoGen::idTypeInfoGen
================
*/
/*
[EN] Constructor: member lists are default-constructed empty, nothing else to do.
[RU] Конструктор: списки членов по умолчанию пусты, дополнительных действий нет.
*/
idTypeInfoGen::idTypeInfoGen( void ) {
}

/*
================
idTypeInfoGen::~idTypeInfoGen
================
*/
/*
[EN] Destructor: frees every heap-allocated record owned by the lists; the lists
     themselves are idList objects destroyed automatically.
[RU] Деструктор: освобождает каждую запись в куче, принадлежащую спискам; сами
     списки являются объектами idList и уничтожаются автоматически.
*/
idTypeInfoGen::~idTypeInfoGen( void ) {
	// [EN] DeleteContents(true) deletes pointed objects and clears the lists. [RU] DeleteContents(true) удаляет объекты по указателям и очищает списки.
	constants.DeleteContents( true );
	enums.DeleteContents( true );
	classes.DeleteContents( true );
}

/*
================
idTypeInfoGen::GetInheritance
================
*/
/*
[EN] Recursively computes the inheritance depth of a recorded class: it finds
     the class by exact typeName in `classes`, and if it has a non-empty single
     superType, returns 1 + depth(superType). Returns 0 when the class is not
     recorded or has no base class. There is no cycle detection (C++ class
     hierarchies are acyclic).
[RU] Рекурсивно вычисляет глубину наследования записанного класса: находит класс
     по точному typeName в `classes` и, если у него есть непустой единственный
     superType, возвращает 1 + глубину(superType). Возвращает 0, если класс не
     записан или не имеет базового класса. Защиты от циклов нет (иерархии классов
     C++ ацикличны).

@param typeName [EN] Class name to look up (unqualified, exact case-sensitive match). [RU] Имя класса для поиска (неквалифицированное, точное регистрозависимое совпадение).
@return [EN] Number of base classes in the chain, or 0 if not found / no base. [RU] Количество базовых классов в цепочке или 0, если класс не найден / базы нет.
*/
int idTypeInfoGen::GetInheritance( const char *typeName ) const {
	int i;	// [EN] Index over the recorded classes list. [RU] Индекс по списку записанных классов.

	// [EN] Find the class by exact name; follow its single superType recursively. [RU] Находит класс по точному имени; рекурсивно идёт по его единственному superType.
	for ( i = 0; i < classes.Num(); i++ ) {
		if ( classes[i]->typeName.Cmp( typeName ) == 0 ) {
			if ( classes[i]->superType[0] != '\0' ) {
				return 1 + GetInheritance( classes[i]->superType );
			}
			break;
		}
	}
	return 0;
}

/*
================
idTypeInfoGen::EvaluateIntegerString
================
*/
/*
[EN] Evaluates an integer constant expression by loading "$evalint(<string>)"
     into a temporary idParser and reading one integer token. Strings containing
     "::" are rejected immediately (return 0) because scoped identifiers cannot
     be evaluated by the standalone parser without prior substitution.
[RU] Вычисляет целочисленное константное выражение: загружает "$evalint(<string>)"
     во временный idParser и читает один целочисленный токен. Строки, содержащие
     "::", сразу отклоняются (возврат 0), так как квалифицированные идентификаторы
     не могут быть вычислены автономным парсером без предварительной подстановки.

@param string [EN] Expression text to evaluate (constants should already be substituted). [RU] Текст выражения для вычисления (константы должны быть уже подставлены).
@return [EN] Evaluated integer value, or 0 for "::" strings / evaluation failures. [RU] Вычисленное целое значение или 0 для строк с "::" / при ошибке вычисления.
*/
int idTypeInfoGen::EvaluateIntegerString( const idStr &string ) {
	idParser src;	// [EN] Temporary parser used only to evaluate this expression. [RU] Временный парсер, используемый только для вычисления этого выражения.
	idStr evalString;	// [EN] Wrapped expression text "$evalint(<string>)". [RU] Обёрнутый текст выражения "$evalint(<string>)".

	// [EN] Scoped names (A::B) are not supported by direct evaluation. [RU] Квалифицированные имена (A::B) не поддерживаются прямым вычислением.
	if ( string.Find( "::" ) != -1 ) {
		return 0;
	}
	evalString = "$evalint(" + string + ")";	// [EN] Build the parser dollar-directive. [RU] Формирует доллар-директиву парсера.
	src.LoadMemory( evalString, evalString.Length(), "eval integer" );	// [EN] Load the expression as in-memory source named "eval integer". [RU] Загружает выражение как источник в памяти с именем "eval integer".
	return src.ParseInt();	// [EN] Parse and return the evaluated integer. [RU] Разбирает и возвращает вычисленное целое.
}

/*
================
idTypeInfoGen::EvaluateFloatString
================
*/
/*
[EN] Floating-point analogue of EvaluateIntegerString: wraps the string into
     "$evalfloat(<string>)", loads it into a temporary idParser and parses a
     float. Strings containing "::" return 0.0f. Not called in this generator
     (only GetFloatConstant uses it, and GetFloatConstant itself is unused).
[RU] Вещественный аналог EvaluateIntegerString: оборачивает строку в
     "$evalfloat(<string>)", загружает во временный idParser и разбирает число
     с плавающей точкой. Строки с "::" возвращают 0.0f. В этом генераторе не
     вызывается (используется только GetFloatConstant, который сам не вызывается).

@param string [EN] Expression text to evaluate. [RU] Текст выражения для вычисления.
@return [EN] Evaluated float value, or 0.0f for "::" strings / evaluation failures. [RU] Вычисленное вещественное значение или 0.0f для строк с "::" / при ошибке вычисления.
*/
float idTypeInfoGen::EvaluateFloatString( const idStr &string ) {
	idParser src;	// [EN] Temporary parser used only to evaluate this expression. [RU] Временный парсер, используемый только для вычисления этого выражения.
	idStr evalString;	// [EN] Wrapped expression text "$evalfloat(<string>)". [RU] Обёрнутый текст выражения "$evalfloat(<string>)".

	// [EN] Scoped names (A::B) are not supported by direct evaluation. [RU] Квалифицированные имена (A::B) не поддерживаются прямым вычислением.
	if ( string.Find( "::" ) != -1 ) {
		return 0.0f;
	}
	evalString = "$evalfloat(" + string + ")";	// [EN] Build the parser dollar-directive. [RU] Формирует доллар-директиву парсера.
	src.LoadMemory( evalString, evalString.Length(), "eval float" );	// [EN] Load the expression as in-memory source named "eval float". [RU] Загружает выражение как источник в памяти с именем "eval float".
	return src.ParseFloat();	// [EN] Parse and return the evaluated float. [RU] Разбирает и возвращает вычисленное вещественное число.
}

/*
================
idTypeInfoGen::FindConstant
================
*/
/*
[EN] Linear search through all collected constants by exact full name
     (case-sensitive Cmp). Returns the record pointer or NULL.
[RU] Линейный поиск по всем собранным константам по точному полному имени
     (регистрозависимое сравнение Cmp). Возвращает указатель на запись или NULL.

@param name [EN] Full constant name to find (e.g. "idFoo::BAR" or "MAX_ITEMS"). [RU] Полное имя константы для поиска (например, "idFoo::BAR" или "MAX_ITEMS").
@return [EN] Matching constant record, or NULL if not found. [RU] Найденная запись константы или NULL, если не найдена.
*/
idConstantInfo *idTypeInfoGen::FindConstant( const char *name ) {
	int i;	// [EN] Index over the collected constants list. [RU] Индекс по списку собранных констант.

	for ( i = 0; i < constants.Num(); i++ ) {
		if ( constants[i]->name.Cmp( name ) == 0 ) {
			return constants[i];
		}
	}
	return NULL;
}

/*
================
idTypeInfoGen::GetIntegerConstant
================
*/
/*
[EN] Resolves an integer constant referenced from a constant expression.
     Lookup order: fully qualified "scope + name" first, then bare "name"
     (which may itself contain "::"). If found, its stored expression text is
     evaluated with EvaluateIntegerString. If not found, a warning is emitted
     through the parser `src` and 0 is returned.
[RU] Разрешает целочисленную константу, на которую ссылается константное выражение.
     Порядок поиска: сначала полное имя "scope + name", затем просто "name"
     (которое само может содержать "::"). Если константа найдена, её сохранённый
     текст выражения вычисляется через EvaluateIntegerString. Если не найдена,
     через парсер `src` выводится предупреждение и возвращается 0.

@param scope [EN] Current scope prefix, usually ending with "::" inside a class (empty at global scope). [RU] Префикс текущей области видимости, обычно заканчивается на "::" внутри класса (пуст в глобальной области).
@param name [EN] Constant identifier, possibly qualified with "::". [RU] Идентификатор константы, возможно квалифицированный через "::".
@param src [EN] Parser used to report an unknown-value warning with line information. [RU] Парсер, используемый для вывода предупреждения о неизвестном значении с номером строки.
@return [EN] Evaluated integer value, or 0 if the constant is unknown. [RU] Вычисленное целое значение или 0, если константа неизвестна.
*/
int idTypeInfoGen::GetIntegerConstant( const char *scope, const char *name, idParser &src ) {
	// [EN] Try the scoped name first, then the raw (possibly already qualified) name. [RU] Сначала пробует имя с областью видимости, затем исходное (возможно, уже квалифицированное) имя.
	idConstantInfo *constant = FindConstant( idStr( scope ) + name );
	if ( constant == NULL ) {
		constant = FindConstant( name );
	}
	if ( constant ) {
		return EvaluateIntegerString( constant->value );
	}
	// [EN] Unknown identifier in a constant expression: warn at the current parse position and use 0. [RU] Неизвестный идентификатор в константном выражении: предупреждение в текущей позиции разбора и значение 0.
	src.Warning( "unknown value '%s' in constant expression", name );
	return 0;
}

/*
================
idTypeInfoGen::GetFloatConstant
================
*/
/*
[EN] Floating-point counterpart of GetIntegerConstant: lookup order is
     "scope + name", then "name"; the stored value is evaluated with
     EvaluateFloatString. Warns via `src` and returns 0 if the constant is
     unknown. Defined for completeness; not called anywhere in this generator.
[RU] Вещественный аналог GetIntegerConstant: порядок поиска — "scope + name",
     затем "name"; сохранённое значение вычисляется через EvaluateFloatString.
     При неизвестной константе предупреждает через `src` и возвращает 0.
     Определён для полноты; нигде в этом генераторе не вызывается.

@param scope [EN] Current scope prefix, usually ending with "::" inside a class. [RU] Префикс текущей области видимости, обычно заканчивается на "::" внутри класса.
@param name [EN] Constant identifier, possibly qualified with "::". [RU] Идентификатор константы, возможно квалифицированный через "::".
@param src [EN] Parser used to report an unknown-value warning. [RU] Парсер, используемый для вывода предупреждения о неизвестном значении.
@return [EN] Evaluated float value, or 0 (as float) if the constant is unknown. [RU] Вычисленное вещественное значение или 0 (как float), если константа неизвестна.
*/
float idTypeInfoGen::GetFloatConstant( const char *scope, const char *name, idParser &src ) {
	// [EN] Try the scoped name first, then the raw name. [RU] Сначала пробует имя с областью видимости, затем исходное имя.
	idConstantInfo *constant = FindConstant( idStr( scope ) + name );
	if ( constant == NULL ) {
		constant = FindConstant( name );
	}
	if ( constant ) {
		return EvaluateFloatString( constant->value );
	}
	// [EN] Unknown identifier: warn via parser and return zero value. [RU] Неизвестный идентификатор: предупреждение через парсер и нулевое значение.
	src.Warning( "unknown value '%s' in constant expression", name );
	return 0;
}

/*
================
idTypeInfoGen::ParseArraySize
================
*/
/*
[EN] Parses zero or more array dimensions ("[expr][expr]...") starting at the
     current parser position and returns the product of the evaluated sizes.
     Each dimension expression is accumulated into a string, with named
     constants replaced by their integer values, then evaluated by
     EvaluateIntegerString. Empty brackets contribute nothing and a dimension
     that evaluates to 0 is skipped (totalSize is not multiplied by 0).
     Returns 0 immediately when the next token is not "[".
[RU] Разбирает ноль или более размерностей массива ("[expr][expr]...") с текущей
     позиции парсера и возвращает произведение вычисленных размеров.
     Выражение каждой размерности накапливается в строке, где именованные
     константы заменяются целыми значениями, а затем вычисляется через
     EvaluateIntegerString. Пустые скобки ничего не добавляют, а размерность,
     вычислившаяся в 0, пропускается (totalSize не умножается на 0).
     Немедленно возвращает 0, если следующий токен — не "[".

@param scope [EN] Current scope prefix used to resolve named constants in dimension expressions. [RU] Префикс текущей области видимости для разрешения именованных констант в выражениях размерностей.
@param src [EN] Parser positioned at a possible array suffix. [RU] Парсер, установленный на возможный суффикс массива.
@return [EN] Product of evaluated dimension sizes, or 0 if there is no "[" suffix. [RU] Произведение вычисленных размеров размерностей или 0, если суффикса "[" нет.
*/
int idTypeInfoGen::ParseArraySize( const char *scope, idParser &src ) {
	idToken token;			// [EN] Current token read from the parser. [RU] Текущий токен, прочитанный из парсера.
	idStr sizeString, constantString;	// [EN] sizeString: expression text of the current dimension; constantString: qualified name of a constant being substituted. [RU] sizeString: текст выражения текущей размерности; constantString: квалифицированное имя подставляемой константы.
	int size, totalSize;	// [EN] size: evaluated value of one dimension; totalSize: running product of dimensions. [RU] size: вычисленное значение одной размерности; totalSize: накопленное произведение размерностей.

	// [EN] No array suffix at all: caller treats this as a scalar member. [RU] Суффикса массива нет: вызывающий код считает поле скалярным.
	if ( !src.CheckTokenString( "[" ) ) {
		return 0;
	}

	totalSize = 1;	// [EN] Multiplicative identity for the dimension product. [RU] Нейтральный элемент для произведения размерностей.
	sizeString = "";
	// [EN] Read tokens of all consecutive "[...]" groups until a non-'[' follows or EOF. [RU] Читает токены всех подряд идущих групп "[...]" до следующего не-'[' или EOF.
	while( src.ReadToken( &token ) ) {
		if ( token == "]" ) {
			// [EN] End of a dimension: evaluate it if an expression was accumulated. [RU] Конец размерности: вычисляет её, если выражение было накоплено.
			if ( sizeString.Length() ) {
				size = EvaluateIntegerString( sizeString );
				// [EN] Zero dimensions are intentionally ignored (no multiplication by zero). [RU] Нулевые размерности намеренно игнорируются (умножения на ноль нет).
				if ( size ) {
					totalSize *= size;
				}
				sizeString = "";
			}
			// [EN] Another '[' starts the next dimension; otherwise the array suffix is complete. [RU] Следующий '[' начинает новую размерность; иначе суффикс массива завершён.
			if ( !src.CheckTokenString( "[" ) ) {
				break;
			}
		} else if ( token.type == TT_NAME ) {
			// [EN] Identifier: build its possibly qualified name A::B::C... and substitute its integer value. [RU] Идентификатор: строит возможное квалифицированное имя A::B::C... и подставляет его целое значение.
			constantString = token;
			while( src.CheckTokenString( "::" ) ) {
				src.ExpectTokenType( TT_NAME, 0, &token );
				constantString += "::" + token;
			}
			sizeString += va( "%d", GetIntegerConstant( scope, constantString, src ) );
		} else {
			// [EN] Numbers and operators are appended verbatim to the dimension expression. [RU] Числа и операторы добавляются в выражение размерности как есть.
			sizeString += token;
		}
	}

	return totalSize;
}

/*
================
idTypeInfoGen::ParseConstantValue
================
*/
/*
[EN] Reads a constant expression up to the first top-level ';', ',' or '}'.
     Parenthesis nesting is tracked so terminators inside "(...)" do not stop
     the expression. The terminating token is pushed back for the caller.
     Identifiers (including "A::B" chains) are looked up as integer constants
     via GetIntegerConstant and replaced by their decimal values; all other
     tokens are appended as-is to `value`, forming an integer expression that
     can later be evaluated by EvaluateIntegerString.
[RU] Читает константное выражение до первого ';', ',' или '}' верхнего уровня.
     Учитывается вложенность круглых скобок, поэтому терминаторы внутри "(...)"
     не завершают выражение. Завершающий токен возвращается в поток для вызывающего.
     Идентификаторы (включая цепочки "A::B") ищутся как целочисленные константы
     через GetIntegerConstant и заменяются их десятичными значениями; остальные
     токены дописываются в `value` как есть, образуя целочисленное выражение,
     которое затем можно вычислить через EvaluateIntegerString.

@param scope [EN] Current scope prefix passed to constant lookup. [RU] Префикс текущей области видимости, передаваемый при поиске констант.
@param src [EN] Parser positioned at the beginning of the expression. [RU] Парсер, установленный на начало выражения.
@param value [EN] Output string; substituted expression text is appended to it. [RU] Выходная строка; в неё дописывается текст выражения с подставленными константами.
*/
void idTypeInfoGen::ParseConstantValue( const char *scope, idParser &src, idStr &value ) {
	idToken token;	// [EN] Current token read from the expression. [RU] Текущий токен, прочитанный из выражения.
	idStr constantString;	// [EN] Qualified identifier text (A::B) being replaced by its value. [RU] Текст квалифицированного идентификатора (A::B), заменяемого значением.

	int indent = 0;	// [EN] Nesting depth of '(' parentheses; only depth 0 terminators end the expression. [RU] Глубина вложенности скобок '('; выражение завершают только терминаторы на глубине 0.
	while( src.ReadToken( &token ) ) {
		if ( token == "(" ) {
			indent++;
		} else if ( token == ")" ) {
			indent--;
		} else if ( indent == 0 && ( token == ";" || token == "," || token == "}" ) ) {
			// [EN] Top-level terminator belongs to the caller: push it back and stop. [RU] Терминатор верхнего уровня принадлежит вызывающему: возвращаем его в поток и останавливаемся.
			src.UnreadToken( &token );
			break;
		} else if ( token.type == TT_NAME ) {
			// [EN] Identifier: assemble "A::B::..." and substitute the constant's integer value. [RU] Идентификатор: собираем "A::B::..." и подставляем целое значение константы.
			constantString = token;
			while( src.CheckTokenString( "::" ) ) {
				src.ExpectTokenType( TT_NAME, 0, &token );
				constantString += "::" + token;
			}
			value += va( "%d", GetIntegerConstant( scope, constantString, src ) );
			continue;	// [EN] Identifier already emitted as a number; skip the raw token append below. [RU] Идентификатор уже выведен числом; пропускаем добавление исходного токена ниже.
		}
		// [EN] Numbers, parens and operators are appended verbatim. [RU] Числа, скобки и операторы дописываются как есть.
		value += token;
	}
}

/*
================
idTypeInfoGen::ParseEnumType
================
*/
/*
[EN] Parses an enum definition. Optional name: if TT_NAME follows, it becomes
     typeName (unnamed = false), otherwise "enum_<enums.Num()>" is generated and
     unnamed = true. Requires a '{' body; if it is missing the current token is
     pushed back, typeInfo is deleted and NULL is returned.
     Each enumerator is read as TT_NAME; "= expression" is parsed with
     ParseConstantValue and evaluated, otherwise the value is the previous value
     incremented by one (starting from -1, so the first implicit value is 0).
     Every enumerator is also registered as an "int" constant named
     scope + enumerator, making it usable in later constant expressions.
     For typedef enums (typeDef == true) the alias after '}' becomes typeName
     and the trailing ';' is consumed.
[RU] Разбирает определение enum. Необязательное имя: если далее идёт TT_NAME,
     оно становится typeName (unnamed = false), иначе генерируется
     "enum_<enums.Num()>" и unnamed = true. Требуется тело '{'; если его нет,
     текущий токен возвращается в поток, typeInfo удаляется и возвращается NULL.
     Каждый элемент читается как TT_NAME; "= выражение" разбирается через
     ParseConstantValue и вычисляется, иначе значение равно предыдущему,
     увеличенному на единицу (старт с -1, поэтому первое неявное значение — 0).
     Каждый элемент также регистрируется как константа типа "int" с именем
     scope + элемент, что позволяет использовать её в последующих выражениях.
     Для typedef-перечислений (typeDef == true) псевдоним после '}' становится
     typeName, а завершающая ';' поглощается.

@param scope [EN] Enclosing scope prefix (ends with "::" inside a class/namespace, empty at global scope). [RU] Префикс охватывающей области видимости (заканчивается на "::" внутри класса/пространства имён, пуст в глобальной области).
@param isTemplate [EN] True if declared inside a template class; stored for output commenting. [RU] Истина, если объявлено внутри шаблонного класса; сохраняется для комментирования в выводе.
@param typeDef [EN] True for "typedef enum [name] { ... } Alias;": reads the alias and expects ';'. [RU] Истина для "typedef enum [name] { ... } Alias;": читает псевдоним и ожидает ';'.
@param src [EN] Parser positioned immediately after the "enum" keyword. [RU] Парсер, установленный сразу после ключевого слова "enum".
@return [EN] Newly allocated enum metadata, or NULL if the '{' body is missing. [RU] Новые метаданные перечисления или NULL, если отсутствует тело '{'.
*/
idEnumTypeInfo *idTypeInfoGen::ParseEnumType( const char *scope, bool isTemplate, bool typeDef, idParser &src ) {
	int value;					// [EN] Running enumerator value; starts at -1 so the first implicit enumerator becomes 0. [RU] Текущее значение элемента; старт с -1, чтобы первый неявный элемент стал 0.
	idToken token;				// [EN] Scratch token for the enum name, enumerator names and typedef alias. [RU] Рабочий токен для имени перечисления, имён элементов и псевдонима typedef.
	idEnumTypeInfo *typeInfo;	// [EN] Enum metadata being built and returned on success. [RU] Метаданные перечисления, заполняемые и возвращаемые при успехе.
	idEnumValueInfo enumValue;	// [EN] Temporary enumerator record copied into typeInfo->values. [RU] Временная запись элемента, копируемая в typeInfo->values.
	idStr valueString;			// [EN] Unused outer local (shadowed by the inner valueString in the '=' branch). [RU] Неиспользуемая внешняя переменная (перекрыта внутренней valueString в ветке '=').

	typeInfo = new idEnumTypeInfo;
	typeInfo->scope = scope;
	typeInfo->isTemplate = isTemplate;

	// [EN] Read the optional enum name; generate "enum_<index>" for anonymous enums. [RU] Читает необязательное имя перечисления; для безымянных генерирует "enum_<index>".
	if ( src.CheckTokenType( TT_NAME, 0, &token ) ) {
		typeInfo->typeName = token;
		typeInfo->unnamed = false;
	} else {
		sprintf( typeInfo->typeName, "enum_%d", enums.Num() );
		typeInfo->unnamed = true;
	}

	// [EN] An enum without a '{' body is not a definition (e.g. a macro artefact): roll back. [RU] Перечисление без тела '{' не является определением (например, артефакт макроса): откат.
	if ( !src.CheckTokenString( "{" ) ) {
		src.UnreadToken( &token );
		delete typeInfo;
		return NULL;
	}

	value = -1;	// [EN] First implicit enumerator becomes 0 after increment. [RU] Первый неявный элемент после инкремента станет 0.
	// [EN] Enumerator loop: name [ "=" expression ] followed by optional ',' or terminating '}'. [RU] Цикл элементов: имя [ "=" выражение ], затем необязательная ',' или завершающая '}'.
	while( src.ExpectTokenType( TT_NAME, 0, &token ) ) {

		enumValue.name = token;

		if ( src.CheckTokenString( "=" ) ) {
			// [EN] Explicit value: inner valueString shadows the outer unused variable. [RU] Явное значение: внутренняя valueString перекрывает внешнюю неиспользуемую переменную.
			idStr valueString;	// [EN] Text of the explicit enumerator expression accumulated by ParseConstantValue. [RU] Текст явного выражения элемента, накопленный ParseConstantValue.
			ParseConstantValue( scope, src, valueString );
			// [EN] Only replace the running value if an expression was actually produced. [RU] Заменяет текущее значение, только если выражение действительно непустое.
			if ( valueString.Length() ) {
				value = EvaluateIntegerString( valueString );
			}
		} else {
			// [EN] No initializer: next enumerator is previous value + 1. [RU] Без инициализатора: следующий элемент равен предыдущему значению + 1.
			value++;
		}

		enumValue.value = value;
		typeInfo->values.Append( enumValue );

		// add a constant for the enum value
		// [RU] добавляем константу для значения перечисления
		idConstantInfo *constantInfo = new idConstantInfo;	// [EN] Global constant record mirroring this enumerator for later constant lookups. [RU] Глобальная запись константы, дублирующая элемент для последующего поиска констант.
		constantInfo->name = scope + enumValue.name;
		constantInfo->type = "int";
		constantInfo->value = va( "%d", value );
		constants.Append( constantInfo );

		// [EN] Comma between enumerators is optional (accepted and ignored). [RU] Запятая между элементами необязательна (принимается и игнорируется).
		src.CheckTokenString( "," );

		// [EN] Closing brace ends the enumerator list. [RU] Закрывающая скобка завершает список элементов.
		if ( src.CheckTokenString( "}" ) ) {
			break;
		}
	}

	// [EN] typedef enum { ... } Alias; - read alias name and consume the trailing semicolon. [RU] typedef enum { ... } Alias; - читаем имя псевдонима и поглощаем завершающую ';'.
	if ( typeDef ) {
		if ( src.CheckTokenType( TT_NAME, 0, &token ) ) {
			typeInfo->typeName = token;
			typeInfo->unnamed = false;
		}
		src.ExpectTokenString( ";" );
	}

	// [EN] Disabled debug output of the parsed enum name. [RU] Отключённый отладочный вывод имени разобранного перечисления.
	//common->Printf( "enum %s%s\n", typeInfo->scope.c_str(), typeInfo->typeName.c_str() );

	return typeInfo;
}

/*
================
idTypeInfoGen::ParseClassType
================
*/
/*
[EN] Parses a class/struct/union definition (and, when called for "namespace",
     a namespace body that is later discarded by the caller).
     Optional name: if TT_NAME follows, typeName = name + templateArgs
     (unnamed = false), otherwise "class_<classes.Num()>" + templateArgs is
     generated (unnamed = true).
     Optional base clause after ':': expects an access specifier
     (public/protected/private) and a base name, reads optional "<...>"
     template arguments into superType, and on ',' warns that multiple
     inheritance is not supported and continues - the next base overwrites
     superType, so only the last parsed base is kept. A base without an access
     specifier is consumed but not recorded.
     Requires a '{' body; otherwise the token is pushed back, typeInfo is freed
     and NULL is returned. ParseScope() then parses the body with
     scope + typeName + "::" and the same isTemplate flag. For typedef
     declarations the alias after '}' replaces typeName (plus templateArgs) and
     the trailing ';' is consumed.
[RU] Разбирает определение class/struct/union (а при вызове для "namespace" —
     тело пространства имён, которое затем отбрасывается вызывающим).
     Необязательное имя: если далее идёт TT_NAME, typeName = имя + templateArgs
     (unnamed = false), иначе генерируется "class_<classes.Num()>" + templateArgs
     (unnamed = true).
     Необязательная секция баз после ':': ожидает спецификатор доступа
     (public/protected/private) и имя базы, читает необязательные аргументы
     шаблона "<...>" в superType, а при ',' предупреждает, что множественное
     наследование не поддерживается, и продолжает — следующая база перезаписывает
     superType, поэтому сохраняется только последняя разобранная база. База без
     спецификатора доступа поглощается, но не записывается.
     Требуется тело '{'; иначе токен возвращается в поток, typeInfo освобождается
     и возвращается NULL. Затем ParseScope() разбирает тело с префиксом
     scope + typeName + "::" и тем же флагом isTemplate. Для typedef-объявлений
     псевдоним после '}' заменяет typeName (с добавлением templateArgs), а
     завершающая ';' поглощается.

@param scope [EN] Enclosing scope prefix (ends with "::" inside a class/namespace, empty at global scope). [RU] Префикс охватывающей области видимости (заканчивается на "::" внутри класса/пространства имён, пуст в глобальной области).
@param templateArgs [EN] Formatted template argument text "< ... >" for template classes, or "" otherwise. [RU] Отформатированный текст аргументов шаблона "< ... >" для шаблонных классов или "" в остальных случаях.
@param isTemplate [EN] True when parsing a template class (propagated to members). [RU] Истина при разборе шаблонного класса (передаётся членам).
@param typeDef [EN] True for typedef class/struct/union: reads the alias and expects ';'. [RU] Истина для typedef class/struct/union: читает псевдоним и ожидает ';'.
@param src [EN] Parser positioned immediately after the "class"/"struct"/"union" keyword. [RU] Парсер, установленный сразу после ключевого слова "class"/"struct"/"union".
@return [EN] Newly allocated class metadata, or NULL if the base clause/body is malformed or '{' is missing. [RU] Новые метаданные класса или NULL, если секция баз/тело некорректны или отсутствует '{'.
*/
idClassTypeInfo *idTypeInfoGen::ParseClassType( const char *scope, const char *templateArgs, bool isTemplate, bool typeDef, idParser &src ) {
	idToken token;				// [EN] Scratch token for the type name, base clause tokens, template args and typedef alias. [RU] Рабочий токен для имени типа, токенов баз, аргументов шаблона и псевдонима typedef.
	idClassTypeInfo *typeInfo;	// [EN] Class metadata being built and returned on success. [RU] Метаданные класса, заполняемые и возвращаемые при успехе.

	typeInfo = new idClassTypeInfo;
	typeInfo->scope = scope;
	typeInfo->isTemplate = isTemplate;

	// [EN] Optional type name; append template arguments so template classes get distinct names. [RU] Необязательное имя типа; добавляем аргументы шаблона, чтобы шаблонные классы имели различимые имена.
	if ( src.CheckTokenType( TT_NAME, 0, &token ) ) {
		typeInfo->typeName = token + templateArgs;
		typeInfo->unnamed = false;
	} else {
		sprintf( typeInfo->typeName, "class_%d%s", classes.Num(), templateArgs );
		typeInfo->unnamed = true;
	}

	// [EN] Inheritance clause: "class Derived : public Base" (only one base is tracked). [RU] Секция наследования: "class Derived : public Base" (отслеживается только одна база).
	if ( src.CheckTokenString( ":" ) ) {
		if ( !src.ExpectTokenType( TT_NAME, 0, &token ) ) {
			delete typeInfo;
			return NULL;
		}
		// [EN] Loop over access specifiers; a base without public/protected/private is consumed above but not recorded. [RU] Цикл по спецификаторам доступа; база без public/protected/private поглощается выше, но не записывается.
		while(	token == "public" ||
				token == "protected" ||
				token == "private" ) {

			if ( !src.ExpectTokenType( TT_NAME, 0, &token ) ) {
				delete typeInfo;
				return NULL;
			}

			typeInfo->superType = token;

			// read template arguments
			// [RU] читаем аргументы шаблона базового класса
			if ( src.CheckTokenString( "<" ) ) {

				int indent = 1;	// [EN] Angle-bracket nesting depth inside the base's template arguments (starts after consumed '<'). [RU] Глубина вложенности угловых скобок в аргументах шаблона базы (старт после поглощённой '<').
				typeInfo->superType += "< ";
				// [EN] Copy tokens of "<...>" into superType, separating tokens with spaces and stopping at the matching '>'. [RU] Копирует токены "<...>" в superType, разделяя их пробелами, и останавливается на парной '>'.
				while( src.ReadToken( &token ) ) {
					if ( token == "<" ) {
						indent++;
					} else if ( token == ">" ) {
						indent--;
						if ( indent == 0 ) {
							break;
						}
					}
					typeInfo->superType += token + " ";
				}
				typeInfo->superType += ">";
			}

			// check for multiple inheritance
			// [RU] проверяем множественное наследование
			if ( !src.CheckTokenString( "," ) ) {
				break;
			}

			if ( !src.ExpectTokenType( TT_NAME, 0, &token ) ) {
				delete typeInfo;
				return NULL;
			}

			// [EN] Warn and continue: the next loop iteration overwrites superType with the following base. [RU] Предупреждаем и продолжаем: следующая итерация перезаписывает superType очередной базой.
			src.Warning( "multiple inheritance not supported for '%s%s'", typeInfo->scope.c_str(), typeInfo->typeName.c_str() );
		}
	}

	// [EN] A class without a '{' body is not a definition: roll back and return NULL. [RU] Класс без тела '{' не является определением: откат и возврат NULL.
	if ( !src.CheckTokenString( "{" ) ) {
		src.UnreadToken( &token );
		delete typeInfo;
		return NULL;
	}

	// [EN] Parse members inside "<enclosing scope><typeName>::"; nested types/constants go to global lists, data members to typeInfo->variables. [RU] Разбор членов внутри "<охватывающая область><typeName>::"; вложенные типы/константы идут в глобальные списки, поля данных — в typeInfo->variables.
	ParseScope( typeInfo->scope + typeInfo->typeName + "::", typeInfo->isTemplate, src, typeInfo );

	// [EN] typedef class/struct/union { ... } Alias; - alias replaces the generated/internal name and ';' is consumed. [RU] typedef class/struct/union { ... } Alias; - псевдоним заменяет сгенерированное/внутреннее имя, ';' поглощается.
	if ( typeDef ) {
		if ( src.CheckTokenType( TT_NAME, 0, &token ) ) {
			typeInfo->typeName = token + templateArgs;
			typeInfo->unnamed = false;
		}
		src.ExpectTokenString( ";" );
	}

	// [EN] Disabled debug output of the parsed class, its base and scope. [RU] Отключённый отладочный вывод разобранного класса, его базы и области видимости.
	//common->Printf( "class %s%s : %s\n", typeInfo->scope.c_str(), typeInfo->typeName.c_str(), typeInfo->superType.c_str() );

	return typeInfo;
}

/*
================
idTypeInfoGen::ParseScope
================
*/
/*
[EN] Main token-level parser of the generator. It processes one scope body:
     a class/struct/union body (called from ParseClassType) or the whole
     top-level translation unit (called from CreateTypeInfo with a temporary
     typeInfo and an empty scope) until the matching '}' at depth 1 decrements
     indent to 0, or until EOF.
     State:
       varType  - accumulated declaration text (qualifiers, type names, '*', ...);
       isConst  - 'const' was seen in the current declaration;
       isStatic - 'static' was seen in the current declaration.
     Handled constructs: brace blocks and angle-bracket groups (collected into
     varType), access specifiers, friend declarations, templates (template
     classes are parsed recursively with isTemplate = true; template methods
     are skipped), namespaces (parsed via ParseClassType, result discarded, but
     their members stay in global lists under the namespace scope),
     class/struct/union/enum definitions, typedefs, 'const'/'static'
     qualifiers, and TT_NAME tokens: operators, methods (skipped), initialized
     const/static members (recorded in `constants`), static variables (ignored
     as instance members) and regular data members with arrays, bit-fields and
     comma-separated declarator lists (recorded in typeInfo->variables).
[RU] Основной токенный парсер генератора. Обрабатывает одну область видимости:
     тело класса/структуры/объединения (вызов из ParseClassType) или весь файл
     трансляции верхнего уровня (вызов из CreateTypeInfo с временным typeInfo и
     пустым scope) до парной '}' на глубине 1, уменьшающей indent до 0, либо до EOF.
     Состояние:
       varType  - накопленный текст объявления (квалификаторы, имена типов, '*', ...);
       isConst  - в текущем объявлении встретилось 'const';
       isStatic - в текущем объявлении встретилось 'static'.
     Обрабатываемые конструкции: блоки в фигурных скобках и группы угловых скобок
     (собираются в varType), спецификаторы доступа, friend-объявления, шаблоны
     (шаблонные классы рекурсивно разбираются с isTemplate = true; шаблонные методы
     пропускаются), пространства имён (разбираются через ParseClassType, результат
     отбрасывается, но их члены остаются в глобальных списках с областью имён),
     определения class/struct/union/enum, typedef, квалификаторы 'const'/'static'
     и токены TT_NAME: операторы, методы (пропускаются), инициализированные члены
     const/static (пишутся в `constants`), статические переменные (игнорируются как
     поля экземпляра) и обычные поля данных с массивами, битовыми полями и списками
     объявителей через запятую (пишутся в typeInfo->variables).

@param scope [EN] Scope prefix for names of nested definitions/constants (ends with "::" inside classes/namespaces, empty at top level). [RU] Префикс области видимости для имён вложенных определений/констант (заканчивается на "::" внутри классов/пространств имён, пуст на верхнем уровне).
@param isTemplate [EN] True if this scope belongs to a template class; propagated to nested classes and enums. [RU] Истина, если эта область принадлежит шаблонному классу; передаётся вложенным классам и перечислениям.
@param src [EN] Parser positioned at the first token of the scope body (right after '{' or at file start). [RU] Парсер, установленный на первом токене тела области видимости (сразу после '{' или в начале файла).
@param typeInfo [EN] Class metadata receiving data members; at top level a temporary object whose collected variables are discarded. [RU] Метаданные класса, принимающие поля данных; на верхнем уровне — временный объект, чьи собранные переменные отбрасываются.
*/
void idTypeInfoGen::ParseScope( const char *scope, bool isTemplate, idParser &src, idClassTypeInfo *typeInfo ) {
	int indent;	// [EN] Brace nesting depth of the current scope; starts at 1 and becomes 0 after the scope's closing '}'. [RU] Глубина вложенности фигурных скобок текущей области; начинается с 1 и становится 0 после закрывающей '}' области.
	idToken token;	// [EN] Current token read from the parser (reused for lookahead inside sub-parsers). [RU] Текущий токен из парсера (переиспользуется для просмотра вперёд во вложенных разборах).
	idClassTypeInfo *classInfo;	// [EN] Temporary result of ParseClassType for class/struct/union/namespace/template class. [RU] Временный результат ParseClassType для class/struct/union/пространства имён/шаблонного класса.
	idEnumTypeInfo *enumInfo;	// [EN] Temporary result of ParseEnumType for enum / typedef enum. [RU] Временный результат ParseEnumType для enum / typedef enum.
	idStr varType;	// [EN] Accumulated declaration text before the current declarator (qualifiers, type names, stars, skipped blocks). [RU] Накопленный текст объявления перед текущим объявителем (квалификаторы, имена типов, звёздочки, пропущенные блоки).
	bool isConst = false;	// [EN] True when 'const' was seen in the current declaration. [RU] Истина, если в текущем объявлении встретилось 'const'.
	bool isStatic = false;	// [EN] True when 'static' was seen in the current declaration. [RU] Истина, если в текущем объявлении встретилось 'static'.

	indent = 1;	// [EN] Depth 1 represents the body of the scope being parsed. [RU] Глубина 1 соответствует телу разбираемой области.
	while( indent ) {
		if ( !src.ReadToken( &token ) ) {
			break;
		}

		// [EN] Braced block outside recognized definitions (initializer, macro body, etc.): consume balanced braces and append all tokens to varType; contents are not parsed as declarations. [RU] Блок в фигурных скобках вне распознанных определений (инициализатор, тело макроса и т.п.): поглощает сбалансированные скобки и добавляет все токены в varType; содержимое не разбирается как объявления.
		if ( token == "{" ) {

			do {
				if ( token == "{" ) {
					indent++;
				} else if ( token == "}" ) {
					indent--;
				}
				varType += token + " ";
			} while( indent > 1 && src.ReadToken( &token ) );

		// [EN] Closing brace of the current scope: must be at depth 1; indent drops to 0 and the main loop ends. [RU] Закрывающая скобка текущей области: должна быть на глубине 1; indent становится 0, и основной цикл завершается.
		} else if ( token == "}" ) {

			assert( indent == 1 );
			indent--;

		// [EN] Angle-bracket group (e.g. template arguments in a declaration): consume balanced '<...>' and append tokens to varType. [RU] Группа угловых скобок (например, аргументы шаблона в объявлении): поглощает сбалансированные '<...>' и добавляет токены в varType.
		} else if ( token == "<" ) {

			do {
				if ( token == "<" ) {
					indent++;
				} else if ( token == ">" ) {
					indent--;
				}
				varType += token + " ";
			} while( indent > 1 && src.ReadToken( &token ) );

		// [EN] Semicolon ends the current declaration: reset accumulated type text and qualifier flags. [RU] Точка с запятой завершает текущее объявление: сбрасывает накопленный текст типа и флаги квалификаторов.
		} else if ( token == ";" ) {

			varType = "";
			isConst = false;
			isStatic = false;

		// [EN] Access specifier (public:/protected:/private:): expect ':', then reset declaration state; member visibility is not recorded. [RU] Спецификатор доступа (public:/protected:/private:): ожидает ':', затем сбрасывает состояние объявления; видимость членов не записывается.
		} else if ( token == "public" || token == "protected" || token == "private" ) {

			if ( !src.ExpectTokenString( ":" ) ) {
				break;
			}
			varType = "";
			isConst = false;
			isStatic = false;

		// [EN] 'friend' declaration or inline friend definition: skipped completely (not recorded). [RU] Объявление 'friend' или встроенное определение друга: полностью пропускается (не записывается).
		} else if ( token == "friend" ) {

			// skip friend classes/methods
			// [RU] пропускаем friend-классы/методы
			while( src.ReadToken( &token ) ) {
				if ( token == "{" ) {
					indent++;
				} else if ( token == "}" ) {
					indent--;
					if ( indent == 1 ) {
						break;
					}
				} else if ( token == ";" && indent == 1 ) {
					break;
				}
			}

			varType = "";
			isConst = false;
			isStatic = false;

		// [EN] 'template' prefix: read the "<...>" parameter list into varType; then 'class' starts a template class (parsed and appended with isTemplate = true), otherwise a template function/method is skipped. [RU] Префикс 'template': читает список параметров "<...>" в varType; затем 'class' начинает шаблонный класс (разбирается и добавляется с isTemplate = true), иначе шаблонная функция/метод пропускается.
		} else if ( token == "template" ) {

			varType = "";

			if ( src.CheckTokenString( "<" ) ) {

				// [EN] Local angle-bracket depth; it shadows the outer brace-depth `indent` only inside this if-block, so outer indentation state is preserved. [RU] Локальная глубина угловых скобок; перекрывает внешний `indent` только внутри этого if-блока, поэтому внешнее состояние вложенности сохраняется.
				int indent = 1;
				varType += "< ";
				while( src.ReadToken( &token ) ) {
					if ( token == "<" ) {
						indent++;
					} else if ( token == ">" ) {
						indent--;
						if ( indent == 0 ) {
							break;
						}
					}
					varType += token + " ";
				}
				varType += ">";
			}

			if ( src.CheckTokenString( "class" ) ) {

				// parse template class
				// [RU] разбираем шаблонный класс
				classInfo = ParseClassType( scope, varType, true, false, src );
				if ( classInfo ) {
					classes.Append( classInfo );
				}

			} else {

				// skip template methods
				// [RU] пропускаем шаблонные методы
				while( src.ReadToken( &token ) ) {
					if ( token == "{" ) {
						indent++;
					} else if ( token == "}" ) {
						indent--;
						if ( indent == 1 ) {
							break;
						}
					} else if ( token == ";" && indent == 1 ) {
						break;
					}
				}
			}

			varType = "";
			isConst = false;
			isStatic = false;

		// [EN] Namespace: parse its body like a class; the returned namespace record itself is discarded, while nested definitions/constants remain in the global lists with the namespace scope prefix. [RU] Пространство имён: тело разбирается как класс; возвращённая запись самого пространства имён отбрасывается, а вложенные определения/константы остаются в глобальных списках с префиксом области имён.
		} else if ( token == "namespace" ) {

			// parse namespace
			// [RU] разбираем пространство имён
			classInfo = ParseClassType( scope, "", isTemplate, false, src );
			delete classInfo;

		// [EN] Class definition: parse and append to `classes`; varType is not changed (unlike struct). [RU] Определение класса: разбирается и добавляется в `classes`; varType не изменяется (в отличие от struct).
		} else if ( token == "class" ) {

			// parse class
			// [RU] разбираем класс
			classInfo = ParseClassType( scope, "", isTemplate, false, src );
			if ( classInfo ) {
				classes.Append( classInfo );
			}

		// [EN] Struct definition: parse and append to `classes`; varType is set to the struct type so declarators like "struct S {...} s;" get the right type. [RU] Определение структуры: разбирается и добавляется в `classes`; varType получает тип структуры, чтобы объявители вида "struct S {...} s;" имели правильный тип.
		} else if ( token == "struct" ) {

			// parse struct
			// [RU] разбираем структуру
			classInfo = ParseClassType( scope, "", isTemplate, false, src );
			if ( classInfo ) {
				classes.Append( classInfo );
				varType = classInfo->scope + classInfo->typeName;
			}

		// [EN] Union definition: parse and append to `classes` (varType is not set). [RU] Определение объединения: разбирается и добавляется в `classes` (varType не задаётся).
		} else if ( token == "union" ) {

			// parse union
			// [RU] разбираем объединение
			classInfo = ParseClassType( scope, "", isTemplate, false, src );
			if ( classInfo ) {
				classes.Append( classInfo );
			}

		// [EN] Enum definition: parse and append to `enums` (enumerators also go to `constants`); varType is set to the enum type for trailing declarators. [RU] Определение перечисления: разбирается и добавляется в `enums` (элементы также попадают в `constants`); varType получает тип перечисления для последующих объявителей.
		} else if ( token == "enum" ) {

			// parse enum
			// [RU] разбираем перечисление
			enumInfo = ParseEnumType( scope, isTemplate, false, src );
			if ( enumInfo ) {
				enums.Append( enumInfo );
				varType = enumInfo->scope + enumInfo->typeName;
			}

		// [EN] typedef: checks the token after "typedef" for struct/union/enum and parses those definitions with typeDef = true; all other typedefs are skipped. Note: the first "if ( token == \"class\" )" tests "typedef", so it is always false. [RU] typedef: проверяет токен после "typedef" на struct/union/enum и разбирает такие определения с typeDef = true; остальные typedef пропускаются. Примечание: первое "if ( token == \"class\" )" проверяет "typedef", поэтому условие всегда ложно.
		} else if ( token == "typedef" ) {

			if ( token == "class" ) {

				// parse typedef class
				// [RU] разбираем typedef-класс (ветка недостижима: token здесь равен "typedef")
				classInfo = ParseClassType( scope, "", isTemplate, true, src );
				if ( classInfo ) {
					classes.Append( classInfo );
				}

			} else if ( src.CheckTokenString( "struct" ) ) {

				// parse typedef struct
				// [RU] разбираем typedef-структуру
				classInfo = ParseClassType( scope, "", isTemplate, true, src );
				if ( classInfo ) {
					classes.Append( classInfo );
				}

			} else if ( src.CheckTokenString( "union" ) ) {

				// parse typedef union
				// [RU] разбираем typedef-объединение
				classInfo = ParseClassType( scope, "", isTemplate, true, src );
				if ( classInfo ) {
					classes.Append( classInfo );
				}

			} else if ( src.CheckTokenString( "enum" ) ) {

				// parse typedef enum
				// [RU] разбираем typedef-перечисление
				enumInfo = ParseEnumType( scope, isTemplate, true, src );
				if ( enumInfo ) {
					enums.Append( enumInfo );
				}

			} else {

				// skip other typedefs
				// [RU] пропускаем остальные typedef
				while( src.ReadToken( &token ) ) {
					if ( token == "{" ) {
						indent++;
					} else if ( token == "}" ) {
						indent--;
					} else if ( token == ";" && indent == 1 ) {
						break;
					}
				}
			}

			varType = "";
			isConst = false;
			isStatic = false;

		// [EN] 'const' qualifier: append to varType and mark the declaration as const (used to recognize constant members). [RU] Квалификатор 'const': добавляется в varType и помечает объявление как const (используется для распознавания константных членов).
		} else if ( token == "const" ) {

			varType += token + " ";
			isConst = true;

		// [EN] 'static' qualifier: append to varType and mark the declaration as static (used to recognize static constants and static variables). [RU] Квалификатор 'static': добавляется в varType и помечает объявление как static (используется для распознавания статических констант и переменных).
		} else if ( token == "static" ) {

			varType += token + " ";
			isStatic = true;

		// [EN] Name token: could start an operator/method, an initialized static/const constant, a static variable, a data member or be part of a type prefix. [RU] Токен-имя: может начинать оператор/метод, инициализированную static/const константу, статическую переменную, поле данных или быть частью префикса типа.
		} else if ( token.type == TT_NAME ) {
	
			assert( indent == 1 );

			// if this is a class operator
			// [RU] если это оператор класса
			// [EN] Skip operator symbol tokens up to '(' and push '(' back, so the method test below recognizes the declaration as a method. [RU] Пропускает токены символа оператора до '(' и возвращает '(' в поток, чтобы проверка метода ниже распознала объявление как метод.
			if ( token == "operator" ) {
				while( src.ReadToken( &token ) ) {
					if ( token == "(" ) {
						src.UnreadToken( &token );
						break;
					}
				}
			}

			// if this is a class method
			// [RU] если это метод класса
			// [EN] Method declaration/definition (name followed by '('): skip parameter list, optional second parenthesized group, optional 'const', '= 0' (pure virtual) or '{...}' body; then reset declaration state. Methods are not recorded. [RU] Объявление/определение метода (имя и '('): пропускает список параметров, необязательную вторую группу в скобках, необязательный 'const', '= 0' (чисто виртуальный) или тело '{...}'; затем сбрасывает состояние объявления. Методы не записываются.
			if ( src.CheckTokenString( "(" ) ) {

				// [EN] Consume the balanced parameter list "(...)". [RU] Поглощает сбалансированный список параметров "(...)".
				indent++;
				while( indent > 1 && src.ReadToken( &token ) ) {
					if ( token == "(" ) {
						indent++;
					} else if ( token == ")" ) {
						indent--;
					}
				}

				// [EN] Consume an optional second balanced "(...)" group immediately after the first. [RU] Поглощает необязательную вторую сбалансированную группу "(...)" сразу после первой.
				if ( src.CheckTokenString( "(" ) ) {
					indent++;
					while( indent > 1 && src.ReadToken( &token ) ) {
						if ( token == "(" ) {
							indent++;
						} else if ( token == ")" ) {
							indent--;
						}
					}
				}

				// [EN] Optional trailing 'const' of a const member function. [RU] Необязательный завершающий 'const' константного метода.
				if ( src.CheckTokenString( "const" ) ) {
				}

				// [EN] Pure virtual "= 0" or inline method body "{...}". [RU] Чисто виртуальный "= 0" или встроенное тело метода "{...}".
				if ( src.CheckTokenString( "=" ) ) {

					src.ExpectTokenString( "0" );

				} else if ( src.CheckTokenString( "{" ) ) {
					indent++;
					while( indent > 1 && src.ReadToken( &token ) ) {
						if ( token == "{" ) {
							indent++;
						} else if ( token == "}" ) {
							indent--;
						}
					}
				}

				varType = "";
				isConst = false;
				isStatic = false;

			// [EN] Initialized const or static member: record as a constant. Name = scope + token, type = accumulated varType without trailing spaces, value = expression text from ParseConstantValue (terminator remains in the stream). [RU] Инициализированный член const/static: записывается как константа. Имя = scope + token, тип = накопленный varType без завершающих пробелов, значение = текст выражения из ParseConstantValue (терминатор остаётся в потоке).
			} else if ( ( isStatic || isConst ) && src.CheckTokenString( "=" ) ) {

				// constant
				// [RU] константа
				idConstantInfo *constantInfo = new idConstantInfo;	// [EN] Constant record appended to the global `constants` list. [RU] Запись константы, добавляемая в глобальный список `constants`.
				constantInfo->name = scope + token;
				constantInfo->type = varType;
				constantInfo->type.StripTrailing( ' ' );
				ParseConstantValue( scope, src, constantInfo->value );
				constants.Append( constantInfo );

			// [EN] Static data member without '=': its name is appended to varType and dropped at ';', so static variables are not included in the instance variable table. [RU] Статическое поле данных без '=': его имя добавляется в varType и теряется на ';', поэтому статические переменные не попадают в таблицу полей экземпляра.
			} else if ( isStatic ) {

				// static class variable
				// [RU] статическая переменная класса
				varType += token + " ";

			} else {

				// check for class variables
				// [RU] проверяем поля данных класса
				// [EN] Declarator loop: handles one or more comma-separated members sharing the base type in varType. [RU] Цикл объявителей: обрабатывает одно или несколько полей через запятую с общим базовым типом в varType.
				while( 1 ) {

					int arraySize = ParseArraySize( scope, src );	// [EN] Product of array dimensions if an array suffix follows, or 0 for a non-array declarator. [RU] Произведение размерностей массива при наличии суффикса массива или 0 для обычного объявителя.

					// [EN] Array member: record type as "<varType>[N]" and bits = 0. [RU] Поле-массив: тип записывается как "<varType>[N]", bits = 0.
					if ( arraySize ) {
						idClassVariableInfo var;	// [EN] Variable record for this array member. [RU] Запись переменной для этого поля-массива.

						var.name = token;
						var.type = varType;
						var.type.StripTrailing( ' ' );
						var.type += va( "[%d]", arraySize );
						var.bits = 0;
						typeInfo->variables.Append( var );
						// [EN] No comma: this declaration ends here; reset state and leave the loop. [RU] Запятой нет: объявление завершено; сбрасываем состояние и выходим из цикла.
						if ( !src.CheckTokenString( "," ) ) {
                            varType = "";
							isConst = false;
							isStatic = false;
							break;
						}
						// [EN] Comma: remove previous pointer suffix "* " from varType so the next declarator gets its own pointer stars. [RU] Запятая: убираем предыдущий суффикс указателя "* " из varType, чтобы следующий объявитель получил собственные звёздочки.
						varType.StripTrailing( "* " );

					} else {

						int bits = 0;	// [EN] Bit-field width read after ':' (0 for a normal member). [RU] Ширина битового поля, прочитанная после ':' (0 для обычного поля).

						// [EN] Optional bit-field width ": <integer>". [RU] Необязательная ширина битового поля ": <целое>".
						if ( src.CheckTokenString( ":" ) ) {
							idToken bitSize;	// [EN] Token holding the integer bit-field width. [RU] Токен с целочисленной шириной битового поля.
							src.ExpectTokenType( TT_NUMBER, TT_INTEGER, &bitSize );
							bits = bitSize.GetIntValue();
						}

						// [EN] Comma: record this member and continue with the next declarator. [RU] Запятая: записываем это поле и переходим к следующему объявителю.
						if ( src.CheckTokenString( "," ) ) {
							idClassVariableInfo var;	// [EN] Variable record for a comma-separated member. [RU] Запись переменной для поля из списка через запятую.

							var.name = token;
							var.type = varType;
							var.type.StripTrailing( ' ' );
							var.bits = bits;
							typeInfo->variables.Append( var );
							varType.StripTrailing( "* " );

						// [EN] Semicolon: record this member, reset state and finish the declarator loop. [RU] Точка с запятой: записываем это поле, сбрасываем состояние и завершаем цикл объявителей.
						} else if ( src.CheckTokenString( ";" ) ) {
							idClassVariableInfo var;	// [EN] Variable record for the final member of the declaration. [RU] Запись переменной для последнего поля объявления.

							var.name = token;
							var.type = varType;
							var.type.StripTrailing( ' ' );
							var.bits = bits;
							typeInfo->variables.Append( var );
							varType = "";
							isConst = false;
							isStatic = false;
							break;

						} else {

							// [EN] Neither ',' nor ';' followed: token is part of a type/declaration prefix (e.g. multi-word type), so append it to varType and return to the outer scope loop. [RU] Далее нет ни ',', ни ';': токен является частью префикса типа/объявления (например, многословный тип), добавляем его в varType и возвращаемся во внешний цикл области видимости.
							varType += token + " ";
							break;
						}
					}

					// [EN] Collect pointer stars of the next declarator and read its name; stop if no name follows. [RU] Собирает звёздочки указателя следующего объявителя и читает его имя; останавливается, если имени нет.
					while( src.CheckTokenString( "*" ) ) {
						varType += "* ";
					}

					if ( !src.ExpectTokenType( TT_NAME, 0, &token ) ) {
						break;
					}
				}
			}
		// [EN] Any other token (punctuation such as '*', '&', numbers, string literals, etc.): append to varType as part of the declaration. [RU] Любой другой токен (пунктуация вроде '*', '&', числа, строковые литералы и т.п.): добавляется в varType как часть объявления.
		} else {
			varType += token + " ";
		}
	}
}

/*
================
idTypeInfoGen::AddDefine
================
*/
/*
[EN] Registers a preprocessor define to be applied to the parsed source.
     The string is only stored here; CreateTypeInfo() passes each entry to
     idParser::AddDefine() before parsing.
[RU] Регистрирует макроопределение препроцессора для разбираемого исходника.
     Строка только сохраняется здесь; CreateTypeInfo() передаёт каждую запись
     в idParser::AddDefine() перед разбором.

@param define [EN] Define text accepted by idParser::AddDefine (e.g. "GAME_DLL", "__cplusplus"). [RU] Текст определения, принимаемый idParser::AddDefine (например, "GAME_DLL", "__cplusplus").
*/
void idTypeInfoGen::AddDefine( const char *define ) {
	defines.Append( define );
}

/*
================
idTypeInfoGen::CreateTypeInfo
================
*/
/*
[EN] Collects type metadata from source files found under `path`:
       1. Recursively lists all ".cpp" files under `path`.
       2. Tries to load each candidate as an OS path; unreadable files are
          skipped with a warning. The first successfully loaded file is parsed
          and the loop then breaks, so only ONE translation unit is processed
          (the expected input is a .cpp file that includes all relevant headers).
       3. Sets LEXFL_NOBASEINCLUDES (ignores "#include <...>") and registers all
          defines from AddDefine().
       4. Runs ParseScope("", false, ...) with a temporary class record: nested
          classes/enums/constants go to the global lists, top-level variables
          are collected into the temporary record and discarded.
       5. Counts template classes, finds the maximum inheritance depth (first
          class wins on ties), and prints a summary.
[RU] Собирает метаданные типов из исходников в `path`:
       1. Рекурсивно перечисляет все файлы ".cpp" в `path`.
       2. Пытается загрузить каждый кандидат как OS-путь; нечитаемые файлы
          пропускаются с предупреждением. Первый успешно загруженный файл
          разбирается, после чего цикл прерывается, поэтому обрабатывается
          ТОЛЬКО ОДИН файл трансляции (ожидается .cpp, включающий все нужные заголовки).
       3. Устанавливает LEXFL_NOBASEINCLUDES (игнорировать "#include <...>") и
          регистрирует все определения из AddDefine().
       4. Запускает ParseScope("", false, ...) с временной записью класса:
          вложенные классы/перечисления/константы попадают в глобальные списки,
          переменные верхнего уровня собираются во временную запись и отбрасываются.
       5. Считает шаблонные классы, находит максимальную глубину наследования
          (при равенстве остаётся первый класс) и печатает сводку.

@param path [EN] Relative directory path passed to fileSystem->ListFilesTree(path, ".cpp"). [RU] Относительный путь к каталогу, передаваемый в fileSystem->ListFilesTree(path, ".cpp").
*/
void idTypeInfoGen::CreateTypeInfo( const char *path ) {
	int i, j, inheritance;	// [EN] i: file/class loop index; j: defines loop index; inheritance: depth of the current class for the max calculation. [RU] i: индекс в циклах по файлам/классам; j: индекс в цикле по определениям; inheritance: глубина текущего класса для поиска максимума.
	idStr fileName;	// [EN] OS path of the source file currently being processed. [RU] OS-путь текущего обрабатываемого исходного файла.
	idFileList *files;	// [EN] Recursive list of ".cpp" files under path; released by FreeFileList. [RU] Рекурсивный список файлов ".cpp" в path; освобождается через FreeFileList.
	idParser src;	// [EN] Parser/preprocessor used to load and tokenize the source file. [RU] Парсер/препроцессор, используемый для загрузки и токенизации исходного файла.

	// [EN] Console banner with the generator version and the scanned path. [RU] Консольный баннер с версией генератора и сканируемым путём.
	common->Printf( "Type Info Generator v"TYPE_INFO_GEN_VERSION" (c) 2004 id Software\n" );
	common->Printf( "%s\n", path );

	// [EN] Recursively list all ".cpp" files under the given relative directory. [RU] Рекурсивно перечисляет все файлы ".cpp" в указанном относительном каталоге.
	files = fileSystem->ListFilesTree( path, ".cpp" );

	// [EN] Try candidates in list order until one loads successfully; the first parsed file ends the loop (break at the end of the iteration). [RU] Перебирает кандидатов по порядку, пока один не загрузится; первый разобранный файл завершает цикл (break в конце итерации).
	for ( i = 0; i < files->GetNumFiles(); i++ ) {

		// [EN] Convert the relative virtual path to an OS path usable by LoadFile(..., true). [RU] Преобразует относительный виртуальный путь в OS-путь для LoadFile(..., true).
		fileName = fileSystem->RelativePathToOSPath( files->GetFile( i ) );

		common->Printf( "processing '%s' for type info...\n", fileName.c_str() );

		// [EN] Load failure: warn and try the next candidate. [RU] Ошибка загрузки: предупреждение и переход к следующему кандидату.
		if ( !src.LoadFile( fileName, true ) ) {
			common->Warning( "couldn't load %s", fileName.c_str() );
			continue;
		}

		// [EN] Ignore system/base includes written as "#include <...>"; quoted includes are still processed. [RU] Игнорирует системные/базовые включения вида "#include <...>"; включения в кавычках по-прежнему обрабатываются.
		src.SetFlags( LEXFL_NOBASEINCLUDES );

		// [EN] Register every define collected through AddDefine(). [RU] Регистрирует каждое определение, собранное через AddDefine().
		for ( j = 0; j < defines.Num(); j++ ) {
			src.AddDefine( defines[j] );
		}

		// [EN] Temporary typeInfo only receives top-level variables (discarded); nested definitions/constants are appended to the global lists during ParseScope. [RU] Временный typeInfo получает только переменные верхнего уровня (отбрасываются); вложенные определения/константы добавляются в глобальные списки во время ParseScope.
		idClassTypeInfo *typeInfo = new idClassTypeInfo;
		ParseScope( "", false, src, typeInfo );
		delete typeInfo;

		src.FreeSource();

		// [EN] Only the first successfully loaded file is parsed; stop scanning the file list. [RU] Разбирается только первый успешно загруженный файл; сканирование списка файлов прекращается.
		break;
	}

	fileSystem->FreeFileList( files );

	// [EN] Count classes marked as templates (they will be commented out in the output). [RU] Считает классы, помеченные как шаблонные (в выводе они будут закомментированы).
	numTemplates = 0;
	for ( i = 0; i < classes.Num(); i++ ) {
		if ( classes[i]->isTemplate ) {
			numTemplates++;
		}
	}

	// [EN] Find the maximum inheritance depth; strict '>' keeps the first class in case of a tie, class name stays empty if no classes exist. [RU] Находит максимальную глубину наследования; строгое '>' оставляет первый класс при равенстве, имя класса остаётся пустым, если классов нет.
	maxInheritance = 0;
	maxInheritanceClass = "";
	for ( i = 0; i < classes.Num(); i++ ) {
		inheritance = GetInheritance( classes[i]->typeName );
		if ( inheritance > maxInheritance ) {
			maxInheritance = inheritance;
			maxInheritanceClass = classes[i]->typeName;
		}
	}

	// [EN] Print summary statistics of the parsing pass. [RU] Выводит сводную статистику прохода разбора.
	common->Printf( "%d constants\n", constants.Num() );
	common->Printf( "%d enums\n", enums.Num() );
	common->Printf( "%d classes/structs/unions\n", classes.Num() );
	common->Printf( "%d templates\n", numTemplates );
	common->Printf( "%d max inheritance level for '%s'\n", maxInheritance, maxInheritanceClass.c_str() );
}

/*
================
CleanName
================
*/
/*
[EN] Converts a qualified C++ type name (scope + typeName, possibly containing
     template arguments with spaces) into a string usable inside a C identifier
     for generated array names: replaces "::", " , ", "< ", " >" and remaining
     spaces with '_'. The transformation is done in place.
[RU] Преобразует квалифицированное имя типа C++ (scope + typeName, возможно с
     аргументами шаблона и пробелами) в строку, пригодную для идентификатора C
     в именах сгенерированных массивов: заменяет "::", " , ", "< ", " >" и
     оставшиеся пробелы на '_'. Преобразование выполняется на месте.

@param name [EN] Type name to sanitize; modified in place. [RU] Имя типа для очистки; изменяется на месте.
*/
void CleanName( idStr &name ) {
	name.Replace( "::", "_" );	// [EN] Scope separator -> underscore. [RU] Разделитель области видимости -> подчёркивание.
	name.Replace( " , ", "_" );	// [EN] Spaced comma from template argument lists -> underscore. [RU] Запятая с пробелами из списков аргументов шаблона -> подчёркивание.
	name.Replace( "< ", "_" );	// [EN] Opening angle bracket with trailing space -> underscore. [RU] Открывающая угловая скобка с пробелом -> подчёркивание.
	name.Replace( " >", "_" );	// [EN] Closing angle bracket with leading space -> underscore. [RU] Закрывающая угловая скобка с пробелом -> подчёркивание.
	name.Replace( " ", "_" );	// [EN] Remaining spaces -> underscore. [RU] Оставшиеся пробелы -> подчёркивание.
}

/*
================
idTypeInfoGen::WriteTypeInfo
================
*/
/*
[EN] Writes the collected metadata as a generated C++ header:
       - include guard "__<FILE>__" derived from the output file name;
       - banner comment with generator version and statistics;
       - typedef structs describing the runtime tables (constantInfo_t,
         enumValueInfo_t, enumTypeInfo_t, classVariableInfo_t, classTypeInfo_t);
       - constantInfo[]: all constants as { type, name, value };
       - per-enum <name>_typeInfo[] arrays of enumValueInfo_t and the
         enumTypeInfo[] table;
       - per-class <name>_typeInfo[] arrays of classVariableInfo_t and the
         classTypeInfo[] table.
     Entries that cannot be used are emitted commented out with a leading
     "//": template enums (values and table row), and unnamed/template classes
     (table row and all their variable rows), and bit-field members.
     On failure to open the output file a warning is printed and the method
     returns without writing anything.
[RU] Записывает собранные метаданные в сгенерированный заголовок C++:
       - защита включения "__<FILE>__" из имени выходного файла;
       - баннер-комментарий с версией генератора и статистикой;
       - typedef-структуры, описывающие таблицы времени выполнения (constantInfo_t,
         enumValueInfo_t, enumTypeInfo_t, classVariableInfo_t, classTypeInfo_t);
       - constantInfo[]: все константы в виде { type, name, value };
       - массивы <name>_typeInfo[] из enumValueInfo_t для каждого перечисления и
         таблицу enumTypeInfo[];
       - массивы <name>_typeInfo[] из classVariableInfo_t для каждого класса и
         таблицу classTypeInfo[].
     Непригодные записи выводятся закомментированными с ведущим "//":
     шаблонные перечисления (значения и строка таблицы), безымянные/шаблонные
     классы (строка таблицы и все строки их переменных) и битовые поля.
     При ошибке открытия выходного файла выводится предупреждение, и метод
     завершается, ничего не записав.

@param fileName [EN] Relative output path, converted with fileSystem->RelativePathToOSPath(). [RU] Относительный путь выходного файла, преобразуемый через fileSystem->RelativePathToOSPath().
*/
void idTypeInfoGen::WriteTypeInfo( const char *fileName ) const {
	int i, j;			// [EN] i: loop index over constants/enums/classes; j: nested loop index over enum values/class variables. [RU] i: индекс в циклах по константам/перечислениям/классам; j: вложенный индекс по значениям перечислений/переменным классов.
	idStr path, define;	// [EN] path: resolved OS output path; define: include-guard macro name derived from the file name. [RU] path: итоговый OS-путь вывода; define: имя макроса защиты включения из имени файла.
	idFile *file;		// [EN] Output file handle returned by OpenExplicitFileWrite. [RU] Дескриптор выходного файла из OpenExplicitFileWrite.

	// [EN] Resolve the relative output path to an OS path and open it for binary writing (creating directories as needed). [RU] Преобразует относительный путь вывода в OS-путь и открывает его на запись (создавая каталоги при необходимости).
	path = fileSystem->RelativePathToOSPath( fileName );

	file = fileSystem->OpenExplicitFileWrite( path );
	// [EN] Cannot create/open output: warn and abort generation. [RU] Не удалось создать/открыть файл: предупреждение и отказ от генерации.
	if ( !file ) {
		common->Warning( "couldn't open %s", path.c_str() );
		return;
	}

	common->Printf( "writing %s...\n", path.c_str() );

	// [EN] Build the include-guard token from the file name: "GameTypeInfo.h" -> "GAMETYPEINFO_H", emitted as "__GAMETYPEINFO_H__". [RU] Формирует токен защиты включения из имени файла: "GameTypeInfo.h" -> "GAMETYPEINFO_H", в выводе "__GAMETYPEINFO_H__".
	path.ExtractFileName( define );
	define.Replace( ".", "_" );
	define.ToUpper();

	// [EN] Emit the include guard and banner comment; format arguments: guard (twice), constants count, enums count, classes count, templates count, max inheritance depth, class name with that depth. [RU] Выводит защиту включения и баннер-комментарий; аргументы формата: guard (дважды), число констант, перечислений, классов, шаблонов, максимальная глубина наследования, имя класса с этой глубиной.
	file->WriteFloatString(
		"\n"
		"#ifndef __%s__\n"
		"#define __%s__\n"
		"\n"
		"/*\n"
		"===================================================================================\n"
		"\n"
		"\tThis file has been generated with the Type Info Generator v"TYPE_INFO_GEN_VERSION" (c) 2004 id Software\n"
		"\n"
		"\t%d constants\n"
		"\t%d enums\n"
		"\t%d classes/structs/unions\n"
		"\t%d templates\n"
		"\t%d max inheritance level for '%s'\n"
		"\n"
		"===================================================================================\n"
		"*/\n"
		"\n", define.c_str(), define.c_str(), constants.Num(), enums.Num(), classes.Num(),
				numTemplates, maxInheritance, maxInheritanceClass.c_str() );

	// [EN] Emit the metadata structure definitions of the generated header: constantInfo_t {name,type,value}, enumValueInfo_t {name,value}, enumTypeInfo_t {typeName,values}, classVariableInfo_t {type,name,offset,size}, classTypeInfo_t {typeName,superType,size,variables}. [RU] Выводит определения структур метаданных генерируемого заголовка: constantInfo_t {name,type,value}, enumValueInfo_t {name,value}, enumTypeInfo_t {typeName,values}, classVariableInfo_t {type,name,offset,size}, classTypeInfo_t {typeName,superType,size,variables}.
	file->WriteFloatString(
		"typedef struct {\n"
		"\t"	"const char * name;\n"
		"\t"	"const char * type;\n"
		"\t"	"const char * value;\n"
		"} constantInfo_t;\n"
		"\n"
		"typedef struct {\n"
		"\t"	"const char * name;\n"
		"\t"	"int value;\n"
		"} enumValueInfo_t;\n"
		"\n"
		"typedef struct {\n"
		"\t"	"const char * typeName;\n"
		"\t"	"const enumValueInfo_t * values;\n"
		"} enumTypeInfo_t;\n"
		"\n"
		"typedef struct {\n"
		"\t"	"const char * type;\n"
		"\t"	"const char * name;\n"
		"\t"	"int offset;\n"
		"\t"	"int size;\n"
		"} classVariableInfo_t;\n"
		"\n"
		"typedef struct {\n"
		"\t"	"const char * typeName;\n"
		"\t"	"const char * superType;\n"
		"\t"	"int size;\n"
		"\t"	"const classVariableInfo_t * variables;\n"
		"} classTypeInfo_t;\n"
		"\n" );

	// constants
	// [RU] константы
	// [EN] Emit the global constantInfo[] table; each row is { type, name, value } and the table is NULL-terminated. [RU] Выводит глобальную таблицу constantInfo[]; каждая строка — { type, name, value }, таблица завершается NULL-строкой.
	file->WriteFloatString( "static constantInfo_t constantInfo[] = {\n" );

	for ( i = 0; i < constants.Num(); i++ ) {
		idConstantInfo *info = constants[i];	// [EN] Current constant metadata record. [RU] Текущая запись метаданных константы.
		// [EN] Format arguments: type, name, value (note: type is written first). [RU] Аргументы формата: type, name, value (первым выводится type).
		file->WriteFloatString( "\t{ \"%s\", \"%s\", \"%s\" },\n", info->type.c_str(), info->name.c_str(), info->value.c_str() );
	}

	file->WriteFloatString( "\t{ NULL, NULL, NULL }\n" );
	file->WriteFloatString( "};\n\n" );

	// enum values
	// [RU] значения перечислений
	// [EN] For every enum emit its own enumValueInfo_t array; rows of template enums are commented out with "//". [RU] Для каждого перечисления выводит собственный массив enumValueInfo_t; строки шаблонных перечислений комментируются через "//".
	for ( i = 0; i < enums.Num(); i++ ) {
		idEnumTypeInfo *info = enums[i];	// [EN] Current enum metadata record. [RU] Текущая запись метаданных перечисления.

		idStr typeInfoName = info->scope + info->typeName;	// [EN] Fully qualified enum name; becomes the array-name prefix after CleanName. [RU] Полное имя перечисления; после CleanName становится префиксом имени массива.
		CleanName( typeInfoName );

		file->WriteFloatString( "static enumValueInfo_t %s_typeInfo[] = {\n", typeInfoName.c_str() );

		for ( j = 0; j < info->values.Num(); j++ ) {
			// [EN] Template enum values cannot be uniquely instantiated: comment the row out. [RU] Значения шаблонного перечисления нельзя однозначно инстанцировать: комментируем строку.
			if ( info->isTemplate ) {
				file->WriteFloatString( "//" );
			}
			file->WriteFloatString( "\t{ \"%s\", %d },\n", info->values[j].name.c_str(), info->values[j].value );
		}

		file->WriteFloatString( "\t{ NULL, 0 }\n" );
		file->WriteFloatString( "};\n\n" );
	}

	// enums
	// [RU] перечисления
	// [EN] Emit the enumTypeInfo[] table (typeName + pointer to its value array); template enum rows are commented out. [RU] Выводит таблицу enumTypeInfo[] (typeName + указатель на массив значений); строки шаблонных перечислений закомментированы.
	file->WriteFloatString( "static enumTypeInfo_t enumTypeInfo[] = {\n" );

	for ( i = 0; i < enums.Num(); i++ ) {
		idEnumTypeInfo *info = enums[i];	// [EN] Current enum metadata record. [RU] Текущая запись метаданных перечисления.

		idStr typeName = info->scope + info->typeName;	// [EN] Fully qualified enum name as written into the table. [RU] Полное имя перечисления, записываемое в таблицу.
		idStr typeInfoName = typeName;	// [EN] Cleaned identifier used for the companion value array name. [RU] Очищенный идентификатор для имени массива значений.
		CleanName( typeInfoName );

		// [EN] Template enum entries are disabled (commented out). [RU] Записи шаблонных перечислений отключены (закомментированы).
		if ( info->isTemplate ) {
			file->WriteFloatString( "//" );
		}
		file->WriteFloatString( "\t{ \"%s\", %s_typeInfo },\n", typeName.c_str(), typeInfoName.c_str() );
	}

	file->WriteFloatString( "\t{ NULL, NULL }\n" );
	file->WriteFloatString( "};\n\n" );

	// class variables
	// [RU] переменные классов
	// [EN] For every class emit a classVariableInfo_t array: { type, name, offset, size }, where offset is computed with the null-pointer member idiom &((Type *)0)->member and size with sizeof(((Type *)0)->member). Rows are commented out for unnamed/template classes and for bit-fields (their address cannot be taken). [RU] Для каждого класса выводит массив classVariableInfo_t: { type, name, offset, size }, где смещение вычисляется идиомой &((Type *)0)->member, а размер — через sizeof(((Type *)0)->member). Строки закомментированы для безымянных/шаблонных классов и битовых полей (нельзя взять их адрес).
	for ( i = 0; i < classes.Num(); i++ ) {
		idClassTypeInfo *info = classes[i];	// [EN] Current class metadata record. [RU] Текущая запись метаданных класса.

		idStr typeName = info->scope + info->typeName;	// [EN] Fully qualified class name used in the offset/size expressions and table. [RU] Полное имя класса для выражений смещения/размера и таблицы.
		idStr typeInfoName = typeName;	// [EN] Cleaned identifier used for the variable array name. [RU] Очищенный идентификатор для имени массива переменных.
		CleanName( typeInfoName );

		file->WriteFloatString( "static classVariableInfo_t %s_typeInfo[] = {\n", typeInfoName.c_str() );

		for ( j = 0; j < info->variables.Num(); j++ ) {
			const char *varName = info->variables[j].name.c_str();	// [EN] C string with the member name (used as initializer string and member accessor). [RU] C-строка с именем поля (используется как строка инициализатора и обращение к полю).
			const char *varType = info->variables[j].type.c_str();	// [EN] C string with the member type text. [RU] C-строка с текстом типа поля.

			// [EN] Comment out rows that cannot be used: unnamed classes, template classes, and bit-fields (bits != 0, no address). [RU] Комментирует непригодные строки: безымянные классы, шаблонные классы и битовые поля (bits != 0, адрес взять нельзя).
			if ( info->unnamed || info->isTemplate || info->variables[j].bits != 0 ) {
				file->WriteFloatString( "//" );
			}
			// [EN] Format arguments: varType, varName, typeName, varName, typeName, varName. [RU] Аргументы формата: varType, varName, typeName, varName, typeName, varName.
			file->WriteFloatString( "\t{ \"%s\", \"%s\", (int)(&((%s *)0)->%s), sizeof( ((%s *)0)->%s ) },\n",
									varType, varName, typeName.c_str(), varName, typeName.c_str(), varName );
		}

		file->WriteFloatString( "\t{ NULL, 0 }\n" );
		file->WriteFloatString( "};\n\n" );
	}

	// classes
	// [RU] классы
	// [EN] Emit the classTypeInfo[] table: { typeName, superType, sizeof(typeName), variables-array }; rows of unnamed/template classes are commented out. [RU] Выводит таблицу classTypeInfo[]: { typeName, superType, sizeof(typeName), массив переменных }; строки безымянных/шаблонных классов закомментированы.
	file->WriteFloatString( "static classTypeInfo_t classTypeInfo[] = {\n" );

	for ( i = 0; i < classes.Num(); i++ ) {
		idClassTypeInfo *info = classes[i];	// [EN] Current class metadata record. [RU] Текущая запись метаданных класса.

		idStr typeName = info->scope + info->typeName;	// [EN] Fully qualified class name as written into the table and sizeof(). [RU] Полное имя класса, записываемое в таблицу и sizeof().
		idStr typeInfoName = typeName;	// [EN] Cleaned identifier used for the companion variables array name. [RU] Очищенный идентификатор для имени массива переменных.
		CleanName( typeInfoName );

		// [EN] Unnamed and template classes are disabled (commented out). [RU] Безымянные и шаблонные классы отключены (закомментированы).
		if ( info->unnamed || info->isTemplate ) {
			file->WriteFloatString( "//" );
		}
		// [EN] Format arguments: typeName, superType, typeName (for sizeof), typeInfoName (variables array). [RU] Аргументы формата: typeName, superType, typeName (для sizeof), typeInfoName (массив переменных).
		file->WriteFloatString( "\t{ \"%s\", \"%s\", sizeof(%s), %s_typeInfo },\n",
								typeName.c_str(), info->superType.c_str(), typeName.c_str(), typeInfoName.c_str() );
	}

	file->WriteFloatString( "\t{ NULL, NULL, 0, NULL }\n" );
	file->WriteFloatString( "};\n\n" );

	file->WriteFloatString( "#endif /* !__%s__ */\n", define.c_str() );

	// [EN] Close and release the output file handle. [RU] Закрывает и освобождает дескриптор выходного файла.
	fileSystem->CloseFile( file );
}
