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

// [EN] Original note: this is "evil" but lets the code inspect private/protected class members from the outside.
// [RU] Примечание оригинала: это «зло», но оно позволяет коду снаружи разглядывать private/protected члены классов.
// This is real evil but allows the code to inspect arbitrary class variables.
// [EN] Trick: turn `private` into `public` before headers are included, so the reflection code can read every field.
// [RU] Хитрость: заменить `private` на `public` до включения заголовков, чтобы код рефлексии мог читать любые поля.
#define private		public
// [EN] Same trick for `protected`.
// [RU] То же для `protected`.
#define protected	public

// [EN] Precompiled header (must be first).
// [RU] Предкомпилированный заголовок (должен идти первым).
#include "../../idlib/precompiled.h"
// [EN] Marks the end of the precompiled part.
// [RU] Отмечает конец части с предкомпилированным заголовком.
#pragma hdrstop

// [EN] Game header: all game classes and gameLocal.
// [RU] Заголовок игры: все игровые классы и gameLocal.
#include "../Game_local.h"

// [EN] With ID_DEBUG_MEMORY the full generated type table is used, otherwise a stub.
// [RU] При ID_DEBUG_MEMORY используется полная сгенерированная таблица типов, иначе заглушка.
#ifdef ID_DEBUG_MEMORY
// [EN] GameTypeInfo.h: generated description of every game class (members, offsets, types); it is produced by the build.
// [RU] GameTypeInfo.h: сгенерированное описание всех игровых классов (поля, смещения, типы); создаётся при сборке.
#include "GameTypeInfo.h"				// Make sure this is up to date!
// [EN] Normal (non-debug-memory) build:
// [RU] Обычная сборка (без отладки памяти):
#else
// [EN] NoGameTypeInfo.h: empty stand-ins for classTypeInfo/classVariableInfo, so the same code compiles.
// [RU] NoGameTypeInfo.h: пустые заглушки classTypeInfo/classVariableInfo, чтобы тот же код компилировался.
#include "NoGameTypeInfo.h"
// [EN] End of the ID_DEBUG_MEMORY switch.
// [RU] Конец выбора по ID_DEBUG_MEMORY.
#endif

// [EN] Original comment: dumping gameLocal is disabled because it adds ~64 MB to state dumps and is very slow.
// [RU] Комментарий оригинала: дамп gameLocal отключён, потому что добавляет ~64 МБ к дампу состояния и работает очень долго.
// disabled because it's adds about 64MB to state dumps and takes a really long time
// [EN] DUMP_GAMELOCAL: define to also dump/compare gameLocal itself (disabled).
// [RU] DUMP_GAMELOCAL: если определить, gameLocal тоже дампится и сравнивается (отключено).
//#define DUMP_GAMELOCAL


// [EN] WriteVariableType_t: function type of the callbacks below (print, write, init, verify). Receives a variable's name, type, scope, prefix/postfix decoration, a textual value, a raw pointer and its size.
// [RU] WriteVariableType_t: тип функций-колбэков ниже (печать, запись, инициализация, проверка). Получает имя переменной, тип, область, префикс/постфикс, текстовое значение, сырой указатель и размер.
typedef void (*WriteVariableType_t)( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize );


// [EN] idTypeInfoTools: reflection helpers that walk game objects member by member using the generated type tables.
// [RU] idTypeInfoTools: помощники рефлексии, которые обходят игровые объекты поле за полем, используя сгенерированные таблицы типов.
class idTypeInfoTools {
public:
// [EN] FindClassInfo: looks up the type description of a class.
// [RU] FindClassInfo: ищет описание типа класса.
// @param typeName [EN] class name / [RU] имя класса
// @return [EN] descriptor or NULL / [RU] описание или NULL
	static const classTypeInfo_t *	FindClassInfo( const char *typeName );
// [EN] FindEnumInfo: looks up the description of an enum type.
// [RU] FindEnumInfo: ищет описание перечислимого типа.
// @param typeName [EN] enum name / [RU] имя enum
// @return [EN] descriptor or NULL / [RU] описание или NULL
	static const enumTypeInfo_t *	FindEnumInfo( const char *typeName );
// [EN] IsSubclassOf: true if typeName is superType or derives from it.
// [RU] IsSubclassOf: true, если typeName совпадает с superType или наследуется от него.
// @param typeName [EN] type to test / [RU] проверяемый тип
// @param superType [EN] possible base type / [RU] возможный базовый тип
// @return [EN] true if derived / [RU] true, если наследуется
	static bool						IsSubclassOf( const char *typeName, const char *superType );
// [EN] PrintType: prints all members of an object to the console.
// [RU] PrintType: печатает все поля объекта в консоль.
// @param typePtr [EN] object address / [RU] адрес объекта
// @param typeName [EN] its class name / [RU] имя его класса
	static void						PrintType( const void *typePtr, const char *typeName );
// [EN] WriteTypeToFile: writes all members of an object to a file.
// [RU] WriteTypeToFile: записывает все поля объекта в файл.
// @param fp [EN] open output file / [RU] открытый файл для записи
// @param typePtr [EN] object address / [RU] адрес объекта
// @param typeName [EN] its class name / [RU] имя его класса
	static void						WriteTypeToFile( idFile *fp, const void *typePtr, const char *typeName );
// [EN] InitTypeVariables: fills all members of an object with a byte value (e.g. 0xcd to find uninitialized fields).
// [RU] InitTypeVariables: заполняет все поля объекта байтовым значением (например, 0xcd, чтобы найти неинициализированные поля).
// @param typePtr [EN] object address / [RU] адрес объекта
// @param typeName [EN] its class name / [RU] имя его класса
// @param value [EN] byte value to fill with / [RU] байтовое значение для заполнения
	static void						InitTypeVariables( const void *typePtr, const char *typeName, int value );
// [EN] WriteGameState: dumps the state of all entities to a text file.
// [RU] WriteGameState: выгружает состояние всех сущностей в текстовый файл.
// @param fileName [EN] output file / [RU] выходной файл
	static void						WriteGameState( const char *fileName );
// [EN] CompareGameState: compares a previously dumped state file with the current state and reports differences.
// [RU] CompareGameState: сравнивает ранее выгруженный файл состояния с текущим состоянием и сообщает отличия.
// @param fileName [EN] file to compare with / [RU] файл для сравнения
	static void						CompareGameState( const char *fileName );

// [EN] private: internal state shared by the callbacks.
// [RU] private: внутреннее состояние, общее для колбэков.
private:
// [EN] fp: output file for the write mode (NULL otherwise).
// [RU] fp: выходной файл для режима записи (иначе NULL).
	static idFile *					fp;
// [EN] initValue: byte value used by InitVariable.
// [RU] initValue: байтовое значение, используемое InitVariable.
	static int						initValue;
// [EN] Write: current callback (PrintVariable, WriteVariable, InitVariable or VerifyVariable).
// [RU] Write: текущий колбэк (PrintVariable, WriteVariable, InitVariable или VerifyVariable).
	static WriteVariableType_t		Write;
// [EN] src: lexer over the state file in compare mode.
// [RU] src: лексер файла состояния в режиме сравнения.
	static idLexer *				src;
// [EN] typeError: set when a difference was found, stops further checks.
// [RU] typeError: выставляется при найденном отличии, останавливает дальнейшие проверки.
	static bool						typeError;

// [EN] OutputString: escapes a string and returns it in one of four rotating static buffers.
// [RU] OutputString: экранирует строку и возвращает её в одном из четырёх циклически используемых статических буферов.
// @param string [EN] input string / [RU] входная строка
// @return [EN] escaped string (or NULL for NULL) / [RU] экранированная строка (или NULL для NULL)
	static const char *				OutputString( const char *string );
// [EN] ParseTemplateArguments: reads a `<...>` template argument list from a type lexer.
// [RU] ParseTemplateArguments: читает список шаблонных аргументов `<...>` из лексера типа.
// @param src [EN] lexer positioned at '<' / [RU] лексер на позиции '<'
// @param arguments [EN] receives the arguments / [RU] сюда записываются аргументы
// @return [EN] false if no '<' follows / [RU] false, если '<' не идёт следом
	static bool						ParseTemplateArguments( idLexer &src, idStr &arguments );
// [EN] PrintVariable: callback that prints one variable to the console.
// [RU] PrintVariable: колбэк, печатающий одну переменную в консоль.
	static void						PrintVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize );
// [EN] WriteVariable: callback that writes one variable to fp.
// [RU] WriteVariable: колбэк, записывающий одну переменную в fp.
	static void						WriteVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize );
// [EN] WriteGameStateVariable: like WriteVariable, but skips renderer handles and values that legitimately change on load.
// [RU] WriteGameStateVariable: как WriteVariable, но пропускает дескрипторы рендера и значения, которые законно меняются при загрузке.
	static void						WriteGameStateVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize );
// [EN] InitVariable: callback that overwrites one variable with initValue.
// [RU] InitVariable: колбэк, заполняющий переменную значением initValue.
	static void						InitVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize );
// [EN] VerifyVariable: callback that compares one variable with the value in the state file.
// [RU] VerifyVariable: колбэк, сравнивающий переменную со значением в файле состояния.
	static void						VerifyVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize );
// [EN] WriteVariable_r: recursive worker; decodes a type string and dispatches on the concrete C++ type.
// [RU] WriteVariable_r: рекурсивный обработчик; разбирает строку типа и выбирает ветку по конкретному типу C++.
// @param varPtr [EN] address of the variable / [RU] адрес переменной
// @param varName [EN] variable name / [RU] имя переменной
// @param varType [EN] declared type / [RU] объявленный тип
// @param scope [EN] class the variable belongs to / [RU] класс, которому принадлежит переменная
// @param prefix [EN] path prefix / [RU] префикс пути
// @param pointerDepth [EN] how many pointers were already dereferenced / [RU] сколько указателей уже разыменовано
// @return [EN] size of the value in bytes, or -1 if the type is unknown / [RU] размер значения в байтах или -1 для неизвестного типа
	static int						WriteVariable_r( const void *varPtr, const char *varName, const char *varType, const char *scope, const char *prefix, const int pointerDepth );
// [EN] WriteClass_r: recursively writes all members of an object, base classes first.
// [RU] WriteClass_r: рекурсивно записывает все поля объекта, сначала базовые классы.
// @param classPtr [EN] object address / [RU] адрес объекта
// @param className [EN] member name / [RU] имя поля
// @param classType [EN] class name / [RU] имя класса
// @param scope [EN] scope name / [RU] имя области
// @param prefix [EN] path prefix / [RU] префикс пути
// @param pointerDepth [EN] pointer depth / [RU] глубина указателя
	static void						WriteClass_r( const void *classPtr, const char *className, const char *classType, const char *scope, const char *prefix, const int pointerDepth );
};

// [EN] Static state of the tool class, defined once here.
// [RU] Статическое состояние класса-инструмента, определённое здесь.
idFile *							idTypeInfoTools::fp			= NULL;
int									idTypeInfoTools::initValue	= 0;
WriteVariableType_t					idTypeInfoTools::Write		= NULL;
idLexer *							idTypeInfoTools::src		= NULL;
bool								idTypeInfoTools::typeError	= false;


// [EN] GetTypeVariableName: converts a byte offset inside an object into a "Class::variable" name (used by uninitialized-memory reports).
// [RU] GetTypeVariableName: превращает байтовое смещение внутри объекта в имя "Класс::переменная" (для сообщений о неинициализированной памяти).
// @param typeName [EN] class name / [RU] имя класса
// @param offset [EN] byte offset / [RU] байтовое смещение
// @return [EN] name of the variable (or Class::<unknown>) / [RU] имя переменной (или Класс::<unknown>)
/*
================
GetTypeVariableName
================
*/
const char *GetTypeVariableName( const char *typeName, int offset ) {
// [EN] varName: static buffer for the result.
// [RU] varName: статический буфер результата.
	static char varName[1024];
// [EN] i: loop index.
// [RU] i: индекс цикла.
	int i;

// [EN] Find the class descriptor by name.
// [RU] Найти описание класса по имени.
	for ( i = 0; classTypeInfo[i].typeName != NULL; i++ ) {
		if ( idStr::Cmp( typeName, classTypeInfo[i].typeName ) == 0 ) {
// [EN] If the first member's offset is beyond the requested offset, the offset belongs to a base class.
// [RU] Если смещение первого поля больше искомого, смещение относится к базовому классу.
			if ( classTypeInfo[i].variables[0].name != NULL && offset >= classTypeInfo[i].variables[0].offset ) {
				break;
			}
// [EN] Move to the base class and search again.
// [RU] Перейти к базовому классу и искать снова.
			typeName = classTypeInfo[i].superType;
// [EN] No base class left: the offset is unknown.
// [RU] Базового класса больше нет: смещение неизвестно.
			if ( *typeName == '\0' ) {
				return "<unknown>";
			}
// [EN] Restart the loop from the base class (i++ makes it 0).
// [RU] Начать цикл заново с базового класса (i++ делает его равным 0).
			i = -1;
		}
	}

// [EN] classInfo: descriptor found above.
// [RU] classInfo: найденное выше описание.
	const classTypeInfo_t &classInfo = classTypeInfo[i];

// [EN] Find the first member at or after the offset.
// [RU] Найти первое поле на смещении не меньше искомого.
	for ( i = 0; classInfo.variables[i].name != NULL; i++ ) {
		if ( offset <= classInfo.variables[i].offset ) {
			break;
		}
	}
// [EN] Offset before the first member: no name.
// [RU] Смещение до первого поля: имени нет.
	if ( i == 0 ) {
		idStr::snPrintf( varName, sizeof( varName ), "%s::<unknown>", classInfo.typeName );
// [EN] Otherwise the previous member is the one containing the offset.
// [RU] Иначе искомое смещение принадлежит предыдущему полю.
	} else {
		idStr::snPrintf( varName, sizeof( varName ), "%s::%s", classInfo.typeName, classInfo.variables[i-1].name );
	}
	return varName;
}

// [EN] FindClassInfo: linear search through the generated class table.
// [RU] FindClassInfo: линейный поиск по сгенерированной таблице классов.
/*
================
idTypeInfoTools::FindClassInfo
================
*/
const classTypeInfo_t *idTypeInfoTools::FindClassInfo( const char *typeName ) {
// [EN] i: table index.
// [RU] i: индекс таблицы.
	int i;

	for ( i = 0; classTypeInfo[i].typeName != NULL; i++ ) {
		if ( idStr::Cmp( typeName, classTypeInfo[i].typeName ) == 0 ) {
			return &classTypeInfo[i];
		}
	}
	return NULL;
}

// [EN] FindEnumInfo: linear search through the generated enum table.
// [RU] FindEnumInfo: линейный поиск по сгенерированной таблице перечислений.
/*
================
idTypeInfoTools::FindEnumInfo
================
*/
const enumTypeInfo_t *idTypeInfoTools::FindEnumInfo( const char *typeName ) {
	int i;

	for ( i = 0; enumTypeInfo[i].typeName != NULL; i++ ) {
		if ( idStr::Cmp( typeName, enumTypeInfo[i].typeName ) == 0 ) {
			return &enumTypeInfo[i];
		}
	}
	return NULL;
}

// [EN] IsSubclassOf: walks up the superclass chain looking for superType.
// [RU] IsSubclassOf: идёт вверх по цепочке базовых классов в поисках superType.
/*
================
idTypeInfoTools::IsSubclassOf
================
*/
bool idTypeInfoTools::IsSubclassOf( const char *typeName, const char *superType ) {
	int i;

// [EN] Stop when the root (empty name) is reached.
// [RU] Остановиться, когда достигнут корень (пустое имя).
	while( *typeName != '\0' ) {
		if ( idStr::Cmp( typeName, superType ) == 0 ) {
			return true;
		}
// [EN] Find the descriptor of the current type.
// [RU] Найти описание текущего типа.
		for ( i = 0; classTypeInfo[i].typeName != NULL; i++ ) {
			if ( idStr::Cmp( typeName, classTypeInfo[i].typeName ) == 0 ) {
				typeName = classTypeInfo[i].superType;
				break;
			}
		}
// [EN] Unknown class: warn and give up.
// [RU] Неизвестный класс: предупредить и сдаться.
		if ( classTypeInfo[i].typeName == NULL ) {
			common->Warning( "super class %s not found", typeName );
			break;
		}
	}
	return false;
}

/*
================
idTypeInfoTools::OutputString
================
*/
// [EN] OutputString: escapes backslashes and control characters so the output file stays line-oriented.
// [RU] OutputString: экранирует обратные слэши и управляющие символы, чтобы выходной файл оставался построчным.
const char *idTypeInfoTools::OutputString( const char *string ) {
// [EN] index: rotates through the four buffers.
// [RU] index: переключает четыре буфера.
	static int index = 0;
// [EN] buffers: four static output buffers (the result stays valid until four more calls).
// [RU] buffers: четыре статических буфера вывода (результат жив, пока не сделано ещё четыре вызова).
	static char buffers[4][16384];
// [EN] out: the buffer used by this call.
// [RU] out: буфер, используемый в этом вызове.
	char *out;
// [EN] i, c: output position and current character.
// [RU] i, c: позиция вывода и текущий символ.
	int i, c;

// [EN] Take the next buffer in rotation.
// [RU] Взять следующий буфер по кругу.
	out = buffers[index];
	index = ( index + 1 ) & 3;

// [EN] NULL stays NULL.
// [RU] NULL остаётся NULL.
	if ( string == NULL ) {
		return NULL;
	}

// @param string [EN] input string / [RU] входная строка
// [EN] Copy at most the buffer size minus 2 characters, escaping as we go.
// [RU] Копировать максимум размер буфера минус 2 символа, экранируя по ходу.
	for ( i = 0; i < sizeof( buffers[0] ) - 2; i++ ) {
		c = *string++;
// [EN] One case per character that must be escaped.
// [RU] По одной ветке на символ, который нужно экранировать.
		switch( c ) {
// [EN] End of string: terminate and return.
// [RU] Конец строки: завершить и вернуть.
			case '\0': out[i] = '\0'; return out;
			case '\\': out[i++] = '\\'; out[i] = '\\'; break;
			case '\n': out[i++] = '\\'; out[i] = 'n'; break;
			case '\r': out[i++] = '\\'; out[i] = 'r'; break;
			case '\t': out[i++] = '\\'; out[i] = 't'; break;
			case '\v': out[i++] = '\\'; out[i] = 'v'; break;
			default: out[i] = c; break;
		}
	}
	out[i] = '\0';
	return out;
}

// [EN] ParseTemplateArguments: collects tokens between matching '<' and '>'.
// [RU] ParseTemplateArguments: собирает токены между парными '<' и '>'.
/*
================
idTypeInfoTools::ParseTemplateArguments
================
*/
bool idTypeInfoTools::ParseTemplateArguments( idLexer &src, idStr &arguments ) {
// [EN] indent: nesting depth of the template brackets.
// [RU] indent: глубина вложенности шаблонных скобок.
	int indent;
// [EN] token: current token.
// [RU] token: текущий токен.
	idToken token;

	arguments = "";

// [EN] The type must have template arguments.
// [RU] У типа должны быть шаблонные аргументы.
	if ( !src.ExpectTokenString( "<" ) ) {
		return false;
	}

	indent = 1;
// [EN] Read until the matching '>'.
// [RU] Читать до парной '>'.
	while( indent ) {
		if ( !src.ReadToken( &token ) ) {
			break;
		}
		if ( token == "<" ) {
			indent++;
		} else if ( token == ">" ) {
			indent--;
		} else {
			if ( arguments.Length() ) {
				arguments += " ";
			}
			arguments += token;
		}
	}
	return true;
}

// [EN] PrintType: configures the tool to print to the console and walks the object.
// [RU] PrintType: настраивает инструмент на печать в консоль и обходит объект.
/*
================
idTypeInfoTools::PrintType
================
*/
void idTypeInfoTools::PrintType( const void *typePtr, const char *typeName ) {
// [EN] No output file in print mode.
// [RU] В режиме печати файла нет.
	idTypeInfoTools::fp = NULL;
	idTypeInfoTools::initValue = 0;
// [EN] Select the console callback.
// [RU] Выбрать колбэк печати.
	idTypeInfoTools::Write = PrintVariable;
	WriteClass_r( typePtr, "", typeName, "", "", 0 );
}

// [EN] WriteTypeToFile: configures the tool for writing to a file.
// [RU] WriteTypeToFile: настраивает инструмент на запись в файл.
/*
================
idTypeInfoTools::WriteTypeToFile
================
*/
void idTypeInfoTools::WriteTypeToFile( idFile *fp, const void *typePtr, const char *typeName ) {
	idTypeInfoTools::fp = fp;
	idTypeInfoTools::initValue = 0;
	idTypeInfoTools::Write = WriteVariable;
	WriteClass_r( typePtr, "", typeName, "", "", 0 );
}

// [EN] InitTypeVariables: configures the tool for filling memory.
// [RU] InitTypeVariables: настраивает инструмент на заполнение памяти.
/*
================
idTypeInfoTools::InitTypeVariables
================
*/
void idTypeInfoTools::InitTypeVariables( const void *typePtr, const char *typeName, int value ) {
	idTypeInfoTools::fp = NULL;
	idTypeInfoTools::initValue = value;
	idTypeInfoTools::Write = InitVariable;
	WriteClass_r( typePtr, "", typeName, "", "", 0 );
}

// [EN] IsAllowedToChangedFromSaveGames: whitelist of variables that may differ between two states because the save/load code legitimately changes them.
// [RU] IsAllowedToChangedFromSaveGames: белый список переменных, которым разрешено отличаться между состояниями, потому что код сохранения/загрузки законно их меняет.
// @param varName [EN] variable name / [RU] имя переменной
// @param varType [EN] variable type / [RU] тип переменной
// @param scope [EN] class name / [RU] имя класса
// @param prefix [EN] path prefix / [RU] префикс пути
// @param postfix [EN] path postfix / [RU] постфикс пути
// @param value [EN] textual value / [RU] текстовое значение
// @return [EN] true if a difference is allowed / [RU] true, если отличие допустимо
/*
================
IsAllowedToChangedFromSaveGames
================
*/
bool IsAllowedToChangedFromSaveGames( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value ) {
// [EN] Animator fields recomputed every frame after loading.
// [RU] Поля аниматора, пересчитываемые каждый кадр после загрузки.
	if ( idStr::Icmp( scope, "idAnimator" ) == 0 ) {
		if ( idStr::Icmp( varName, "forceUpdate" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "lastTransformTime" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "AFPoseTime" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "frameBounds" ) == 0 ) {
			return true;
		}
// [EN] Clip model bookkeeping.
// [RU] Служебные поля clip-модели.
	} else if ( idStr::Icmp( scope, "idClipModel" ) == 0 ) {
		if ( idStr::Icmp( varName, "touchCount" ) == 0 ) {
			return true;
		}
// [EN] Entity fields rebuilt after restoring.
// [RU] Поля сущности, перестраиваемые после восстановления.
	} else if ( idStr::Icmp( scope, "idEntity" ) == 0 ) {
		if ( idStr::Icmp( varName, "numPVSAreas" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "renderView" ) == 0 ) {
			return true;
		}
// [EN] Brittle fracture state.
// [RU] Состояние хрупкого разрушения.
	} else if ( idStr::Icmp( scope, "idBrittleFracture" ) == 0 ) {
		if ( idStr::Icmp( varName, "changed" ) == 0 ) {
			return true;
		}
// [EN] Whole AF physics may differ (it is reconstructed from the saved state).
// [RU] Вся физика AF может отличаться (она пересобирается из сохранённого состояния).
	} else if ( idStr::Icmp( scope, "idPhysics_AF" ) == 0 ) {
		return true;
// [EN] Render entity fields fixed up by UpdateVisuals.
// [RU] Поля render entity, исправляемые в UpdateVisuals.
	} else if ( idStr::Icmp( scope, "renderEntity_t" ) == 0 ) {
// [EN] Original comment: these get fixed up when UpdateVisuals is called.
// [RU] Комментарий оригинала: эти поля исправляются при вызове UpdateVisuals.
		// These get fixed up when UpdateVisuals is called
		if ( idStr::Icmp( varName, "origin" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "axis" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "bounds" ) == 0 ) {
			return true;
		}
	}

// [EN] Any AF body of an AF entity is allowed to differ.
// [RU] Любое тело AF у AF-сущности может отличаться.
	if ( idStr::Icmpn( prefix, "idAFEntity_Base::af.idAF::physicsObj.idPhysics_AF", 49) == 0 ) {
		return true;
	}

	return false;
}

// [EN] IsRenderHandleVariable: renderer handles are invalid after a save/load (the render world is rebuilt), so they are skipped.
// [RU] IsRenderHandleVariable: дескрипторы рендера недействительны после сохранения/загрузки (мир рендера пересобирается), поэтому они пропускаются.
// @param varName [EN] variable name / [RU] имя переменной
// @param varType [EN] variable type / [RU] тип переменной
// @param scope [EN] class name / [RU] имя класса
// @param prefix [EN] path prefix / [RU] префикс пути
// @param postfix [EN] path postfix / [RU] постфикс пути
// @param value [EN] textual value / [RU] текстовое значение
// @return [EN] true if this is a renderer handle / [RU] true, если это дескриптор рендера
/*
================
IsRenderHandleVariable
================
*/
bool IsRenderHandleVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value ) {
	if ( idStr::Icmp( scope, "idClipModel" ) == 0 ) {
		if ( idStr::Icmp( varName, "renderModelHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idFXLocalAction" ) == 0 ) {
		if ( idStr::Icmp( varName, "lightDefHandle" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "modelDefHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idEntity" ) == 0 ) {
		if ( idStr::Icmp( varName, "modelDefHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idLight" ) == 0 ) {
		if ( idStr::Icmp( varName, "lightDefHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idAFEntity_Gibbable" ) == 0 ) {
		if ( idStr::Icmp( varName, "skeletonModelDefHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idAFEntity_SteamPipe" ) == 0 ) {
		if ( idStr::Icmp( varName, "steamModelHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idItem" ) == 0 ) {
		if ( idStr::Icmp( varName, "itemShellHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idExplodingBarrel" ) == 0 ) {
		if ( idStr::Icmp( varName, "particleModelDefHandle" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "lightDefHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idProjectile" ) == 0 ) {
		if ( idStr::Icmp( varName, "lightDefHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idBFGProjectile" ) == 0 ) {
		if ( idStr::Icmp( varName, "secondModelDefHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idSmokeParticles" ) == 0 ) {
		if ( idStr::Icmp( varName, "renderEntityHandle" ) == 0 ) {
			return true;
		}
	} else if ( idStr::Icmp( scope, "idWeapon" ) == 0 ) {
		if ( idStr::Icmp( varName, "muzzleFlashHandle" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "worldMuzzleFlashHandle" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "guiLightHandle" ) == 0 ) {
			return true;
		}
		if ( idStr::Icmp( varName, "nozzleGlowHandle" ) == 0 ) {
			return true;
		}
	}
	return false;
}

// [EN] PrintVariable: callback that prints "prefix scope::name postfix = value".
// [RU] PrintVariable: колбэк, печатающий "prefix scope::name postfix = value".
/*
================
idTypeInfoTools::PrintVariable
================
*/
// @param varName [EN] variable name / [RU] имя переменной
// @param varType [EN] declared type / [RU] объявленный тип
// @param scope [EN] class name / [RU] имя класса
// @param prefix [EN] path prefix / [RU] префикс пути
// @param postfix [EN] path postfix / [RU] постфикс пути
// @param value [EN] textual value / [RU] текстовое значение
// @param varPtr [EN] variable address / [RU] адрес переменной
// @param varSize [EN] size in bytes / [RU] размер в байтах
void idTypeInfoTools::PrintVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize ) {
	common->Printf( "%s%s::%s%s = \"%s\"\n", prefix, scope, varName, postfix, value );
}

// [EN] WriteVariable: callback used when dumping state; warns about NaN/Inf values and writes the line.
// [RU] WriteVariable: колбэк дампа состояния; предупреждает о NaN/Inf и пишет строку.
/*
================
idTypeInfoTools::WriteVariable
================
*/
// @param varName [EN] variable name / [RU] имя переменной
// @param varType [EN] declared type / [RU] объявленный тип
// @param scope [EN] class name / [RU] имя класса
// @param prefix [EN] path prefix / [RU] префикс пути
// @param postfix [EN] path postfix / [RU] постфикс пути
// @param value [EN] textual value / [RU] текстовое значение
// @param varPtr [EN] variable address / [RU] адрес переменной
// @param varSize [EN] size in bytes / [RU] размер в байтах
void idTypeInfoTools::WriteVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize ) {

// [EN] Scan for '#' markers: the engine prints floats as #INF/#IND/#NAN/#QNAN/#SNAN, which would break a later parse.
// [RU] Искать маркеры '#': движок печатает float как #INF/#IND/#NAN/#QNAN/#SNAN, что сломает последующий разбор.
	for ( int i = idStr::FindChar( value, '#', 0 ); i >= 0; i = idStr::FindChar( value, '#', i+1 ) ) {
		if (	idStr::Icmpn( value+i+1, "INF", 3 ) == 0 ||
				idStr::Icmpn( value+i+1, "IND", 3 ) == 0 ||
				idStr::Icmpn( value+i+1, "NAN", 3 ) == 0 ||
				idStr::Icmpn( value+i+1, "QNAN", 4 ) == 0 ||
				idStr::Icmpn( value+i+1, "SNAN", 4 ) == 0 ) {
// [EN] Warn once per value, then still write it.
// [RU] Один раз предупредить о значении, но всё равно его записать.
			common->Warning( "%s%s::%s%s = \"%s\"", prefix, scope, varName, postfix, value );
			break;
		}
	}
	fp->WriteFloatString( "%s%s::%s%s = \"%s\"\n", prefix, scope, varName, postfix, value );
}

// [EN] WriteGameStateVariable: state-dump callback that silently skips variables handled by IsRenderHandleVariable/IsAllowedToChangedFromSaveGames.
// [RU] WriteGameStateVariable: колбэк дампа, молча пропускающий переменные из IsRenderHandleVariable/IsAllowedToChangedFromSaveGames.
/*
================
idTypeInfoTools::WriteGameStateVariable
================
*/
// @param varName [EN] variable name / [RU] имя переменной
// @param varType [EN] declared type / [RU] объявленный тип
// @param scope [EN] class name / [RU] имя класса
// @param prefix [EN] path prefix / [RU] префикс пути
// @param postfix [EN] path postfix / [RU] постфикс пути
// @param value [EN] textual value / [RU] текстовое значение
// @param varPtr [EN] variable address / [RU] адрес переменной
// @param varSize [EN] size in bytes / [RU] размер в байтах
void idTypeInfoTools::WriteGameStateVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize ) {

	for ( int i = idStr::FindChar( value, '#', 0 ); i >= 0; i = idStr::FindChar( value, '#', i+1 ) ) {
		if (	idStr::Icmpn( value+i+1, "INF", 3 ) == 0 ||
				idStr::Icmpn( value+i+1, "IND", 3 ) == 0 ||
				idStr::Icmpn( value+i+1, "NAN", 3 ) == 0 ||
				idStr::Icmpn( value+i+1, "QNAN", 4 ) == 0 ||
				idStr::Icmpn( value+i+1, "SNAN", 4 ) == 0 ) {
			common->Warning( "%s%s::%s%s = \"%s\"", prefix, scope, varName, postfix, value );
			break;
		}
	}

// [EN] Renderer handles are meaningless after reload.
// [RU] Дескрипторы рендера бессмысленны после перезагрузки.
	if ( IsRenderHandleVariable( varName, varType, scope, prefix, postfix, value ) ) {
		return;
	}

// [EN] Values that are known to change on load.
// [RU] Значения, которые заведомо меняются при загрузке.
	if ( IsAllowedToChangedFromSaveGames( varName, varType, scope, prefix, postfix, value ) ) {
		return;
	}

	fp->WriteFloatString( "%s%s::%s%s = \"%s\"\n", prefix, scope, varName, postfix, value );
}

// [EN] InitVariable: callback that fills the variable's memory with initValue (skipping renderer handles).
// [RU] InitVariable: колбэк, заполняющий память переменной значением initValue (дескрипторы рендера пропускаются).
/*
================
idTypeInfoTools::InitVariable
================
*/
// @param varName [EN] variable name / [RU] имя переменной
// @param varType [EN] declared type / [RU] объявленный тип
// @param scope [EN] class name / [RU] имя класса
// @param prefix [EN] path prefix / [RU] префикс пути
// @param postfix [EN] path postfix / [RU] постфикс пути
// @param value [EN] textual value / [RU] текстовое значение
// @param varPtr [EN] variable address / [RU] адрес переменной
// @param varSize [EN] size in bytes / [RU] размер в байтах
void idTypeInfoTools::InitVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize ) {
	if ( varPtr != NULL && varSize > 0 ) {
// [EN] Original note: skip renderer handles.
// [RU] Примечание оригинала: пропустить дескрипторы рендера.
		// NOTE: skip renderer handles
		if ( IsRenderHandleVariable( varName, varType, scope, prefix, postfix, value ) ) {
			return;
		}
// [EN] const_cast is needed because the callback receives a const pointer, but this mode intentionally writes.
// [RU] const_cast нужен, потому что колбэк получает const-указатель, а этот режим намеренно пишет.
		memset( const_cast<void*>(varPtr), initValue, varSize );
	}
}

// [EN] VerifyVariable: callback that reads the matching line from the state file and compares its value.
// [RU] VerifyVariable: колбэк, читающий соответствующую строку из файла состояния и сравнивающий значение.
/*
================
idTypeInfoTools::VerifyVariable
================
*/
// @param varName [EN] variable name / [RU] имя переменной
// @param varType [EN] declared type / [RU] объявленный тип
// @param scope [EN] class name / [RU] имя класса
// @param prefix [EN] path prefix / [RU] префикс пути
// @param postfix [EN] path postfix / [RU] постфикс пути
// @param value [EN] current textual value / [RU] текущее текстовое значение
// @param varPtr [EN] variable address / [RU] адрес переменной
// @param varSize [EN] size in bytes / [RU] размер в байтах
void idTypeInfoTools::VerifyVariable( const char *varName, const char *varType, const char *scope, const char *prefix, const char *postfix, const char *value, const void *varPtr, int varSize ) {
// [EN] token: the value read from the file.
// [RU] token: значение, прочитанное из файла.
	idToken token;

// [EN] Stop after the first difference.
// [RU] Остановиться после первого отличия.
	if ( typeError ) {
		return;
	}

// [EN] Skip the "name = " part and read the quoted value.
// [RU] Пропустить часть "name = " и прочитать значение в кавычках.
	src->SkipUntilString( "=" );
	src->ExpectTokenType( TT_STRING, 0, &token );
// [EN] Values equal: nothing to report.
// [RU] Значения совпали: сообщать нечего.
	if ( token.Cmp( value ) != 0 ) {

// [EN] Original note: skip several known-to-change variables.
// [RU] Примечание оригинала: пропустить несколько заведомо меняющихся переменных.
		// NOTE: skip several things

		if ( IsRenderHandleVariable( varName, varType, scope, prefix, postfix, value ) ) {
			return;
		}

		if ( IsAllowedToChangedFromSaveGames( varName, varType, scope, prefix, postfix, value ) ) {
			return;
		}

// [EN] Report the difference and stop.
// [RU] Сообщить отличие и остановиться.
		src->Warning( "state diff for %s%s::%s%s\n%s\n%s", prefix, scope, varName, postfix, token.c_str(), value );
		typeError = true;
	}
}

// [EN] WriteVariable_r: the big type dispatcher. It first normalizes the type string, handles arrays and pointers, then matches base types and engine classes.
// [RU] WriteVariable_r: большой диспетчер типов. Сначала нормализует строку типа, обрабатывает массивы и указатели, затем сопоставляет базовые типы и классы движка.
/*
================
idTypeInfoTools::WriteVariable_r
================
*/
int idTypeInfoTools::WriteVariable_r( const void *varPtr, const char *varName, const char *varType, const char *scope, const char *prefix, const int pointerDepth ) {
// [EN] i: loop index / typeSize: size of the value / isPointer: number of dereferences.
// [RU] i: индекс цикла / typeSize: размер значения / isPointer: число разыменований.
	int i, isPointer, typeSize;
// [EN] typeSrc: lexer over the type string / token: current token.
// [RU] typeSrc: лексер строки типа / token: текущий токен.
	idLexer typeSrc;
	idToken token;
// [EN] typeString: cleaned type name / templateArgs: arguments of a template type.
// [RU] typeString: очищенное имя типа / templateArgs: аргументы шаблонного типа.
	idStr typeString, templateArgs;

	isPointer = 0;
	typeSize = -1;

// [EN] Original comment: build a type string without 'const', 'mutable', 'class', 'struct', 'union'.
// [RU] Комментарий оригинала: собрать строку типа без 'const', 'mutable', 'class', 'struct', 'union'.
	// create a type string without 'const', 'mutable', 'class', 'struct', 'union'
	typeSrc.LoadMemory( varType, idStr::Length( varType ), varName );
	while( typeSrc.ReadToken( &token ) ) {
		if ( token != "const" && token != "mutable" && token != "class" && token != "struct" && token != "union" ) {
			typeString += token + " ";
		}
	}
	typeString.StripTrailing( ' ' );
	typeSrc.FreeSource();

// [EN] Original comment: if this is an array.
// [RU] Комментарий оригинала: если это массив.
	// if this is an array
// [EN] Array branch: parse the size from "type[N]", recurse for every element and advance the pointer by each element size.
// [RU] Ветка массива: разобрать размер из "type[N]", рекурсивно обработать каждый элемент и сдвигать указатель на размер элемента.
	if ( typeString[typeString.Length() - 1] == ']' ) {
		for ( i = typeString.Length(); i > 0 && typeString[i - 1] != '['; i-- ) {
		}
// [EN] num: number of elements.
// [RU] num: число элементов.
		int num = atoi( &typeString[i] );
// [EN] listVarType: element type without the "[N]" suffix.
// [RU] listVarType: тип элемента без суффикса "[N]".
		idStr listVarType = typeString;
		listVarType.CapLength( i - 1 );
		typeSize = 0;
		for ( i = 0; i < num; i++ ) {
// [EN] listVarName: name of element i, e.g. "foo[3]".
// [RU] listVarName: имя элемента i, например "foo[3]".
			idStr listVarName = va( "%s[%d]", varName, i );
// [EN] Recurse on the element; size is its byte size (or -1 for unknown).
// [RU] Рекурсия по элементу; size — его размер в байтах (или -1 для неизвестного).
			int size = WriteVariable_r( varPtr, listVarName, listVarType, scope, prefix, pointerDepth );
			typeSize += size;
			if ( size == -1 ) {
				break;
			}
			varPtr = (void *)( ( (byte *) varPtr ) + size );
		}
		return typeSize;
	}

// [EN] Original comment: if this is a pointer (each '*' dereferences once).
// [RU] Комментарий оригинала: если это указатель (каждая '*' разыменовывает один раз).
	// if this is a pointer
	isPointer = 0;
	for ( i = typeString.Length(); i > 0 && typeString[i - 1] == '*'; i -= 2 ) {
// [EN] 0xcdcdcdcd is the marker of uninitialized heap memory (debug builds): do not dereference it.
// [RU] 0xcdcdcdcd — маркер неинициализированной кучи (отладочные сборки): разыменовывать его нельзя.
		if ( varPtr == (void *)0xcdcdcdcd || ( varPtr != NULL && *((unsigned long *)varPtr) == 0xcdcdcdcd ) ) {
			common->Warning( "%s%s::%s%s references uninitialized memory", prefix, scope, varName, "" );
			return typeSize;
		}
// [EN] Dereference one level.
// [RU] Разыменовать один уровень.
		if ( varPtr != NULL  ) {
			varPtr = *((void **)varPtr);
		}
		isPointer++;
	}

// [EN] NULL pointer: record it and report the size of a pointer.
// [RU] Нулевой указатель: зафиксировать и вернуть размер указателя.
	if ( varPtr == NULL ) {
		Write( varName, varType, scope, prefix, "", "<NULL>", varPtr, 0 );
		return sizeof( void * );
	}

// [EN] Re-lex the cleaned type string.
// [RU] Заново разобрать очищенную строку типа.
	typeSrc.LoadMemory( typeString, typeString.Length(), varName );

// [EN] Empty type: report an unknown type.
// [RU] Пустой тип: сообщить о неизвестном типе.
	if ( !typeSrc.ReadToken( &token ) ) {
		Write( varName, varType, scope, prefix, "", va( "<unknown type '%s'>", varType ), varPtr, 0 );
		return -1;
	}

// [EN] Original comment: get the full type (resolve "id::Str"-style qualified names).
// [RU] Комментарий оригинала: получить полный тип (разрешить имена вида "id::Str").
	// get full type
	while( typeSrc.CheckTokenString( "::" ) ) {
		idToken newToken;
		typeSrc.ExpectTokenType( TT_NAME, 0, &newToken );
		token += "::" + newToken;
	}

// [EN] From here on each branch matches one base type or engine class and writes its textual value with the current callback; this one handles "signed" followed by char/short/int/long.
// [RU] Далее каждая ветка сопоставляет один базовый тип или класс движка и пишет его текстовое значение текущим колбэком; эта обрабатывает "signed" и затем char/short/int/long.
	if ( token == "signed" ) {

		if ( !typeSrc.ReadToken( &token ) ) {
			Write( varName, varType, scope, prefix, "", va( "<unknown type '%s'>", varType ), varPtr, 0 );
			return -1;
		}
		if ( token == "char" ) {

			typeSize = sizeof( signed char );
			Write( varName, varType, scope, prefix, "", va( "%d", *((signed char *)varPtr) ), varPtr, typeSize );

		} else if ( token == "short" ) {

			typeSize = sizeof( signed short );
			Write( varName, varType, scope, prefix, "", va( "%d", *((signed short *)varPtr) ), varPtr, typeSize );

		} else if ( token == "int" ) {

			typeSize = sizeof( signed int );
			Write( varName, varType, scope, prefix, "", va( "%d", *((signed int *)varPtr) ), varPtr, typeSize );

		} else if ( token == "long" ) {

			typeSize = sizeof( signed long );
			Write( varName, varType, scope, prefix, "", va( "%ld", *((signed long *)varPtr) ), varPtr, typeSize );

		} else {

			Write( varName, varType, scope, prefix, "", va( "<unknown type '%s'>", varType ), varPtr, 0 );
			return -1;
		}

// [EN] "unsigned" followed by char/short/int/long.
// [RU] "unsigned" и затем char/short/int/long.
	} else if ( token == "unsigned" ) {

		if ( !typeSrc.ReadToken( &token ) ) {
			Write( varName, varType, scope, prefix, "", va( "<unknown type '%s'>", varType ), varPtr, 0 );
			return -1;
		}
		if ( token == "char" ) {

			typeSize = sizeof( unsigned char );
			Write( varName, varType, scope, prefix, "", va( "%d", *((unsigned char *)varPtr) ), varPtr, typeSize );

		} else if ( token == "short" ) {

			typeSize = sizeof( unsigned short );
			Write( varName, varType, scope, prefix, "", va( "%d", *((unsigned short *)varPtr) ), varPtr, typeSize );

		} else if ( token == "int" ) {

			typeSize = sizeof( unsigned int );
			Write( varName, varType, scope, prefix, "", va( "%d", *((unsigned int *)varPtr) ), varPtr, typeSize );

		} else if ( token == "long" ) {

			typeSize = sizeof( unsigned long );
			Write( varName, varType, scope, prefix, "", va( "%lu", *((unsigned long *)varPtr) ), varPtr, typeSize );

		} else {

			Write( varName, varType, scope, prefix, "", va( "<unknown type '%s'>", varType ), varPtr, 0 );
			return -1;
		}

// [EN] Fixed-size integer aliases.
// [RU] Псевдонимы целых фиксированного размера.
	} else if ( token == "byte" ) {

		typeSize = sizeof( byte );
		Write( varName, varType, scope, prefix, "", va( "%d", *((byte *)varPtr) ), varPtr, typeSize );

	} else if ( token == "word" ) {

		typeSize = sizeof( word );
		Write( varName, varType, scope, prefix, "", va( "%d", *((word *)varPtr) ), varPtr, typeSize );

	} else if ( token == "dword" ) {

		typeSize = sizeof( dword );
		Write( varName, varType, scope, prefix, "", va( "%d", *((dword *)varPtr) ), varPtr, typeSize );

// [EN] bool and plain char.
// [RU] bool и обычный char.
	} else if ( token == "bool" ) {

		typeSize = sizeof( bool );
		Write( varName, varType, scope, prefix, "", va( "%d", *((bool *)varPtr) ), varPtr, typeSize );

	} else if ( token == "char" ) {

		typeSize = sizeof( char );
		Write( varName, varType, scope, prefix, "", va( "%d", *((char *)varPtr) ), varPtr, typeSize );

// [EN] short, int, long.
// [RU] short, int, long.
	} else if ( token == "short" ) {

		typeSize = sizeof( short );
		Write( varName, varType, scope, prefix, "", va( "%d", *((short *)varPtr) ), varPtr, typeSize );

	} else if ( token == "int" ) {

		typeSize = sizeof( int );
		Write( varName, varType, scope, prefix, "", va( "%d", *((int *)varPtr) ), varPtr, typeSize );

	} else if ( token == "long" ) {

		typeSize = sizeof( long );
		Write( varName, varType, scope, prefix, "", va( "%ld", *((long *)varPtr) ), varPtr, typeSize );

// [EN] Floating point.
// [RU] Плавающая точка.
	} else if ( token == "float" ) {

		typeSize = sizeof( float );
		Write( varName, varType, scope, prefix, "", idStr( *((float *)varPtr) ).c_str(), varPtr, typeSize );

// [EN] double is printed as a float.
// [RU] double печатается как float.
	} else if ( token == "double" ) {

		typeSize = sizeof( double );
		Write( varName, varType, scope, prefix, "", idStr( (float)*((double *)varPtr) ).c_str(), varPtr, typeSize );

// [EN] Vector and matrix types: each branch prints the value with ToString(8).
// [RU] Векторы и матрицы: каждая ветка печатает значение через ToString(8).
	} else if ( token == "idVec2" ) {

		typeSize = sizeof( idVec2 );
		Write( varName, varType, scope, prefix, "", ((idVec2 *)varPtr)->ToString( 8 ), varPtr, typeSize );

	} else if ( token == "idVec3" ) {

		typeSize = sizeof( idVec3 );
		Write( varName, varType, scope, prefix, "", ((idVec3 *)varPtr)->ToString( 8 ), varPtr, typeSize );

	} else if ( token == "idVec4" ) {

		typeSize = sizeof( idVec4 );
		Write( varName, varType, scope, prefix, "", ((idVec4 *)varPtr)->ToString( 8 ), varPtr, typeSize );

	} else if ( token == "idVec5" ) {

		typeSize = sizeof( idVec5 );
		Write( varName, varType, scope, prefix, "", ((idVec5 *)varPtr)->ToString( 8 ), varPtr, typeSize );

	} else if ( token == "idVec6" ) {

		typeSize = sizeof( idVec6 );
		Write( varName, varType, scope, prefix, "", ((idVec6 *)varPtr)->ToString( 8 ), varPtr, typeSize );

// [EN] idVecX: a dynamic-size vector; only its float array is dumped.
// [RU] idVecX: вектор динамического размера; выгружается только его массив float.
	} else if ( token == "idVecX" ) {

		const idVecX *vec = ((idVecX *)varPtr);
		if ( vec->ToFloatPtr() != NULL ) {
			Write( varName, varType, scope, prefix, "", vec->ToString( 8 ), vec->ToFloatPtr(), vec->GetSize() * sizeof( float ) );
		} else {
			Write( varName, varType, scope, prefix, "", "<NULL>", varPtr, 0 );
		}
		typeSize = sizeof( idVecX );

	} else if ( token == "idMat2" ) {

		typeSize = sizeof( idMat2 );
		Write( varName, varType, scope, prefix, "", ((idMat2 *)varPtr)->ToString( 8 ), varPtr, typeSize );

	} else if ( token == "idMat3" ) {

		typeSize = sizeof( idMat3 );
		Write( varName, varType, scope, prefix, "", ((idMat3 *)varPtr)->ToString( 8 ), varPtr, typeSize );

	} else if ( token == "idMat4" ) {

		typeSize = sizeof( idMat4 );
		Write( varName, varType, scope, prefix, "", ((idMat4 *)varPtr)->ToString( 8 ), varPtr, typeSize );

	} else if ( token == "idMat5" ) {

		typeSize = sizeof( idMat5 );
		Write( varName, varType, scope, prefix, "", ((idMat5 *)varPtr)->ToString( 8 ), varPtr, typeSize );

	} else if ( token == "idMat6" ) {

		typeSize = sizeof( idMat6 );
		Write( varName, varType, scope, prefix, "", ((idMat6 *)varPtr)->ToString( 8 ), varPtr, typeSize );

// [EN] idMatX: a dynamic-size matrix; only its float array is dumped.
// [RU] idMatX: матрица динамического размера; выгружается только её массив float.
	} else if ( token == "idMatX" ) {

		typeSize = sizeof( idMatX );
		const idMatX *mat = ((idMatX *)varPtr);
		if ( mat->ToFloatPtr() != NULL ) {
			Write( varName, varType, scope, prefix, "", mat->ToString( 8 ), mat->ToFloatPtr(), mat->GetNumColumns() * mat->GetNumRows() * sizeof( float ) );
		} else {
			Write( varName, varType, scope, prefix, "", "<NULL>", NULL, 0 );
		}

	} else if ( token == "idAngles" ) {

		typeSize = sizeof( idAngles );
		Write( varName, varType, scope, prefix, "", ((idAngles *)varPtr)->ToString( 8 ), varPtr, typeSize );

	} else if ( token == "idQuat" ) {

		typeSize = sizeof( idQuat );
		Write( varName, varType, scope, prefix, "", ((idQuat *)varPtr)->ToString( 8 ), varPtr, typeSize );

// [EN] idBounds: special text for the cleared bounds, otherwise "(min)-(max)".
// [RU] idBounds: особый текст для очищенной рамки, иначе "(min)-(max)".
	} else if ( token == "idBounds" ) {

		typeSize = sizeof( idBounds );
		const idBounds *bounds = ((idBounds *)varPtr);
		if ( bounds->IsCleared() ) {
			Write( varName, varType, scope, prefix, "", "<cleared>", varPtr, typeSize );
		} else {
			Write( varName, varType, scope, prefix, "", va( "(%s)-(%s)", (*bounds)[0].ToString( 8 ), (*bounds)[1].ToString( 8 ) ), varPtr, typeSize );
		}

// [EN] idList<T>: writes the header fields, parses "<T>" and recurses into every element.
// [RU] idList<T>: пишет служебные поля, разбирает "<T>" и рекурсивно обходит каждый элемент.
	} else if ( token == "idList" ) {

		idList<int> *list = ((idList<int> *)varPtr);
		Write( varName, varType, scope, prefix, ".num", va( "%d", list->Num() ), NULL, 0 );
// [EN] Original note: the amount of allocated memory is not interesting.
// [RU] Примечание оригинала: объём выделенной памяти неинтересен.
		// NOTE: we don't care about the amount of memory allocated
		//Write( varName, varType, scope, prefix, ".size", va( "%d", list->Size() ), NULL, 0 );
		Write( varName, varType, scope, prefix, ".granularity", va( "%d", list->GetGranularity() ), NULL, 0 );

		if ( list->Num() && ParseTemplateArguments( typeSrc, templateArgs ) ) {
			void *listVarPtr = list->Ptr();
			for ( i = 0; i < list->Num(); i++ ) {
				idStr listVarName = va( "%s[%d]", varName, i );
				int size = WriteVariable_r( listVarPtr, listVarName, templateArgs, scope, prefix, pointerDepth );
				if ( size == -1 ) {
					break;
				}
				listVarPtr = (void *)( ( (byte *) listVarPtr ) + size );
			}
		}

		typeSize = sizeof( idList<int> );

// [EN] idStaticList<T,N>: fixed-capacity list; same idea as idList.
// [RU] idStaticList<T,N>: список фиксированной ёмкости; идея та же, что у idList.
	} else if ( token == "idStaticList" ) {

		idStaticList<int, 1> *list = ((idStaticList<int, 1> *)varPtr);
		Write( varName, varType, scope, prefix, ".num", va( "%d", list->Num() ), NULL, 0 );

		int totalSize = 0;
		if ( list->Num() && ParseTemplateArguments( typeSrc, templateArgs ) ) {
			void *listVarPtr = list->Ptr();
			for ( i = 0; i < list->Num(); i++ ) {
				idStr listVarName = va( "%s[%d]", varName, i );
				int size = WriteVariable_r( listVarPtr, listVarName, templateArgs, scope, prefix, pointerDepth );
				if ( size == -1 ) {
					break;
				}
				totalSize += size;
				listVarPtr = (void *)( ( (byte *) listVarPtr ) + size );
			}
		}

		typeSize = sizeof( int ) + totalSize;

// [EN] idLinkList: not implemented yet.
// [RU] idLinkList: пока не реализовано.
	} else if ( token == "idLinkList" ) {

// [EN] Original FIXME: implement.
// [RU] FIXME оригинала: реализовать.
		// FIXME: implement
		typeSize = sizeof( idLinkList<idEntity> );
		Write( varName, varType, scope, prefix, "", va( "<unknown type '%s'>", varType ), NULL, 0 );

// [EN] idStr: a string; escaped and written with its length.
// [RU] idStr: строка; экранируется и пишется вместе с длиной.
	} else if ( token == "idStr" ) {

		typeSize = sizeof( idStr );

		const idStr *str = ((idStr *)varPtr);
		Write( varName, varType, scope, prefix, "", OutputString( str->c_str() ), str->c_str(), str->Length() );

// [EN] idStrList: a list of strings, one line per element.
// [RU] idStrList: список строк, по строке на элемент.
	} else if ( token == "idStrList" ) {

		typeSize = sizeof( idStrList );

		const idStrList *list = ((idStrList *)varPtr);
		if ( list->Num() ) {
			for ( i = 0; i < list->Num(); i++ ) {
				Write( varName, varType, scope, prefix, va("[%d]", i ), OutputString( (*list)[i].c_str() ), (*list)[i].c_str(), (*list)[i].Length() );
			}
		} else {
			Write( varName, varType, scope, prefix, "", "<empty>", NULL, 0 );
		}

// [EN] idDict: a key/value dictionary, one line per pair.
// [RU] idDict: словарь ключ/значение, по строке на пару.
	} else if ( token == "idDict" ) {

		typeSize = sizeof( idDict );

		const idDict *dict = ((idDict *)varPtr);
		if ( dict->GetNumKeyVals() ) {
			for ( i = 0; i < dict->GetNumKeyVals(); i++ ) {
				const idKeyValue *kv = dict->GetKeyVal( i );
				Write( varName, varType, scope, prefix, va("[%d]", i ), va( "\'%s\'  \'%s\'", OutputString( kv->GetKey().c_str() ), OutputString( kv->GetValue().c_str() ) ), NULL, 0 );
			}
		} else {
			Write( varName, varType, scope, prefix, "", "<empty>", NULL, 0 );
		}

// [EN] idExtrapolate<T>: writes the common fields, then the fields of the int/float/idVec3/idAngles specialization.
// [RU] idExtrapolate<T>: пишет общие поля, затем поля специализации int/float/idVec3/idAngles.
	} else if ( token == "idExtrapolate" ) {

		const idExtrapolate<float> *interpolate = ((idExtrapolate<float> *)varPtr);
		Write( varName, varType, scope, prefix, ".extrapolationType", idStr( interpolate->GetExtrapolationType() ).c_str(), &interpolate->extrapolationType, sizeof( interpolate->extrapolationType ) );
		Write( varName, varType, scope, prefix, ".startTime", idStr( interpolate->GetStartTime() ).c_str(), &interpolate->startTime, sizeof( interpolate->startTime ) );
		Write( varName, varType, scope, prefix, ".duration", idStr( interpolate->GetDuration() ).c_str(), &interpolate->duration, sizeof( interpolate->duration ) );

		if ( ParseTemplateArguments( typeSrc, templateArgs ) ) {
			if ( templateArgs == "int" ) {
				const idExtrapolate<int> *interpolate = ((idExtrapolate<int> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", idStr( interpolate->GetStartValue() ).c_str(), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".baseSpeed", idStr( interpolate->GetBaseSpeed() ).c_str(), &interpolate->baseSpeed, sizeof( interpolate->baseSpeed ) );
				Write( varName, varType, scope, prefix, ".speed", idStr( interpolate->GetSpeed() ).c_str(), &interpolate->speed, sizeof( interpolate->speed ) );
				typeSize = sizeof( idExtrapolate<int> );
			} else if ( templateArgs == "float" ) {
				const idExtrapolate<float> *interpolate = ((idExtrapolate<float> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", idStr( interpolate->GetStartValue() ).c_str(), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".baseSpeed", idStr( interpolate->GetBaseSpeed() ).c_str(), &interpolate->baseSpeed, sizeof( interpolate->baseSpeed ) );
				Write( varName, varType, scope, prefix, ".speed", idStr( interpolate->GetSpeed() ).c_str(), &interpolate->speed, sizeof( interpolate->speed ) );
				typeSize = sizeof( idExtrapolate<float> );
			} else if ( templateArgs == "idVec3" ) {
				const idExtrapolate<idVec3> *interpolate = ((idExtrapolate<idVec3> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", interpolate->GetStartValue().ToString( 8 ), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".baseSpeed", interpolate->GetBaseSpeed().ToString( 8 ), &interpolate->baseSpeed, sizeof( interpolate->baseSpeed ) );
				Write( varName, varType, scope, prefix, ".speed", interpolate->GetSpeed().ToString( 8 ), &interpolate->speed, sizeof( interpolate->speed ) );
				typeSize = sizeof( idExtrapolate<idVec3> );
			} else if ( templateArgs == "idAngles" ) {
				const idExtrapolate<idAngles> *interpolate = ((idExtrapolate<idAngles> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", interpolate->GetStartValue().ToString( 8 ), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".baseSpeed", interpolate->GetBaseSpeed().ToString( 8 ), &interpolate->baseSpeed, sizeof( interpolate->baseSpeed ) );
				Write( varName, varType, scope, prefix, ".speed", interpolate->GetSpeed().ToString( 8 ), &interpolate->speed, sizeof( interpolate->speed ) );
				typeSize = sizeof( idExtrapolate<idAngles> );
			} else {
				Write( varName, varType, scope, prefix, "", va( "<unknown template argument type '%s' for idExtrapolate>", templateArgs.c_str() ), NULL, 0 );
			}
		}

// [EN] idInterpolate<T>: start time and duration, then the start/end value of the specialization.
// [RU] idInterpolate<T>: время начала и длительность, затем начальное/конечное значение специализации.
	} else if ( token == "idInterpolate" ) {

		const idInterpolate<float> *interpolate = ((idInterpolate<float> *)varPtr);
		Write( varName, varType, scope, prefix, ".startTime", idStr( interpolate->GetStartTime() ).c_str(), &interpolate->startTime, sizeof( interpolate->startTime ) );
		Write( varName, varType, scope, prefix, ".duration", idStr( interpolate->GetDuration() ).c_str(), &interpolate->duration, sizeof( interpolate->duration ) );

		if ( ParseTemplateArguments( typeSrc, templateArgs ) ) {
			if ( templateArgs == "int" ) {
				const idInterpolate<int> *interpolate = ((idInterpolate<int> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", idStr( interpolate->GetStartValue() ).c_str(), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".endValue", idStr( interpolate->GetEndValue() ).c_str(), &interpolate->endValue, sizeof( interpolate->endValue ) );
				typeSize = sizeof( idInterpolate<int> );
			} else if ( templateArgs == "float" ) {
				const idInterpolate<float> *interpolate = ((idInterpolate<float> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", idStr( interpolate->GetStartValue() ).c_str(), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".endValue", idStr( interpolate->GetEndValue() ).c_str(), &interpolate->endValue, sizeof( interpolate->endValue ) );
				typeSize = sizeof( idInterpolate<float> );
			} else {
				Write( varName, varType, scope, prefix, "", va( "<unknown template argument type '%s' for idInterpolate>", templateArgs.c_str() ), NULL, 0 );
			}
		}

// [EN] idInterpolateAccelDecelLinear<T>: acceleration/linear/deceleration times and values.
// [RU] idInterpolateAccelDecelLinear<T>: времена ускорения/линейного движения/замедления и значения.
	} else if ( token == "idInterpolateAccelDecelLinear" ) {

		const idInterpolateAccelDecelLinear<float> *interpolate = ((idInterpolateAccelDecelLinear<float> *)varPtr);
		Write( varName, varType, scope, prefix, ".startTime", idStr( interpolate->GetStartTime() ).c_str(), &interpolate->startTime, sizeof( interpolate->startTime ) );
		Write( varName, varType, scope, prefix, ".accelTime", idStr( interpolate->GetAcceleration() ).c_str(), &interpolate->accelTime, sizeof( interpolate->accelTime ) );
		Write( varName, varType, scope, prefix, ".linearTime", idStr( interpolate->linearTime ).c_str(), &interpolate->linearTime, sizeof( interpolate->linearTime ) );
		Write( varName, varType, scope, prefix, ".decelTime", idStr( interpolate->GetDeceleration() ).c_str(), &interpolate->decelTime, sizeof( interpolate->decelTime ) );

		if ( ParseTemplateArguments( typeSrc, templateArgs ) ) {
			if ( templateArgs == "int" ) {
				const idInterpolateAccelDecelLinear<int> *interpolate = ((idInterpolateAccelDecelLinear<int> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", idStr( interpolate->GetStartValue() ).c_str(), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".endValue", idStr( interpolate->GetEndValue() ).c_str(), &interpolate->endValue, sizeof( interpolate->endValue ) );
				typeSize = sizeof( idInterpolateAccelDecelLinear<int> );
			} else if ( templateArgs == "float" ) {
				const idInterpolateAccelDecelLinear<float> *interpolate = ((idInterpolateAccelDecelLinear<float> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", idStr( interpolate->GetStartValue() ).c_str(), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".endValue", idStr( interpolate->GetEndValue() ).c_str(), &interpolate->endValue, sizeof( interpolate->endValue ) );
				typeSize = sizeof( idInterpolateAccelDecelLinear<float> );
			} else {
				Write( varName, varType, scope, prefix, "", va( "<unknown template argument type '%s' for idInterpolateAccelDecelLinear>", templateArgs.c_str() ), NULL, 0 );
			}
		}

// [EN] idInterpolateAccelDecelSine<T>: same, with sine easing.
// [RU] idInterpolateAccelDecelSine<T>: то же, но с синусоидальным сглаживанием.
	} else if ( token == "idInterpolateAccelDecelSine" ) {

		const idInterpolateAccelDecelSine<float> *interpolate = ((idInterpolateAccelDecelSine<float> *)varPtr);
		Write( varName, varType, scope, prefix, ".startTime", idStr( interpolate->GetStartTime() ).c_str(), &interpolate->startTime, sizeof( interpolate->startTime ) );
		Write( varName, varType, scope, prefix, ".accelTime", idStr( interpolate->GetAcceleration() ).c_str(), &interpolate->accelTime, sizeof( interpolate->accelTime ) );
		Write( varName, varType, scope, prefix, ".linearTime", idStr( interpolate->linearTime ).c_str(), &interpolate->linearTime, sizeof( interpolate->linearTime ) );
		Write( varName, varType, scope, prefix, ".decelTime", idStr( interpolate->GetDeceleration() ).c_str(), &interpolate->decelTime, sizeof( interpolate->decelTime ) );

		if ( ParseTemplateArguments( typeSrc, templateArgs ) ) {
			if ( templateArgs == "int" ) {
				const idInterpolateAccelDecelSine<int> *interpolate = ((idInterpolateAccelDecelSine<int> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", idStr( interpolate->GetStartValue() ).c_str(), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".endValue", idStr( interpolate->GetEndValue() ).c_str(), &interpolate->endValue, sizeof( interpolate->endValue ) );
				typeSize = sizeof( idInterpolateAccelDecelSine<int> );
			} else if ( templateArgs == "float" ) {
				const idInterpolateAccelDecelSine<float> *interpolate = ((idInterpolateAccelDecelSine<float> *)varPtr);
				Write( varName, varType, scope, prefix, ".startValue", idStr( interpolate->GetStartValue() ).c_str(), &interpolate->startValue, sizeof( interpolate->startValue ) );
				Write( varName, varType, scope, prefix, ".endValue", idStr( interpolate->GetEndValue() ).c_str(), &interpolate->endValue, sizeof( interpolate->endValue ) );
				typeSize = sizeof( idInterpolateAccelDecelSine<float> );
			} else {
				Write( varName, varType, scope, prefix, "", va( "<unknown template argument type '%s' for idInterpolateAccelDecelSine>", templateArgs.c_str() ), NULL, 0 );
			}
		}

// [EN] Engine object types: only their names are written.
// [RU] Типы объектов движка: пишутся только их имена.
	} else if ( token == "idUserInterface" ) {

		typeSize = sizeof( idUserInterface );
		const idUserInterface *gui = ((idUserInterface *)varPtr);
		Write( varName, varType, scope, prefix, "", gui->Name(), varPtr, sizeof( varPtr ) );

	} else if ( token == "idRenderModel" ) {

		typeSize = sizeof( idRenderModel );
		const idRenderModel *model = ((idRenderModel *)varPtr);
		Write( varName, varType, scope, prefix, "", model->Name(), varPtr, sizeof( varPtr ) );

// [EN] Renderer/collision handles are plain integers.
// [RU] Дескрипторы рендера/коллизий — обычные целые.
	} else if ( token == "qhandle_t" ) {

		typeSize = sizeof( int );
		Write( varName, varType, scope, prefix, "", va( "%d", *((int *)varPtr) ), varPtr, typeSize );

	} else if ( token == "cmHandle_t" ) {

		typeSize = sizeof( int );
		Write( varName, varType, scope, prefix, "", va( "%d", *((int *)varPtr) ), varPtr, typeSize );

// [EN] idEntityPtr: a safe entity reference; text is "entity N: 'name'" or <NULL>.
// [RU] idEntityPtr: безопасная ссылка на сущность; текст "entity N: 'name'" или <NULL>.
	} else if ( token == "idEntityPtr" ) {

		typeSize = sizeof( idEntityPtr<idEntity> );

		const idEntityPtr<idEntity> *entPtr = ((idEntityPtr<idEntity> *)varPtr);
		if ( entPtr->GetEntity() ) {
			idEntity *entity = entPtr->GetEntity();
			Write( varName, varType, scope, prefix, ".", va( "entity %d: \'%s\'", entity->entityNumber, entity->name.c_str() ), varPtr, typeSize );
		} else {
			Write( varName, varType, scope, prefix, "", "<NULL>", varPtr, typeSize );
		}

// [EN] entityFlags_s: one line per flag.
// [RU] entityFlags_s: по строке на каждый флаг.
	} else if ( token == "idEntity::entityFlags_s" ) {

		const idEntity::entityFlags_s *flags = ((idEntity::entityFlags_s *)varPtr);
		Write( varName, varType, scope, prefix, ".notarget", flags->notarget ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".noknockback", flags->noknockback ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".takedamage", flags->takedamage ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".hidden", flags->hidden ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".bindOrientated", flags->bindOrientated ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".solidForTeam", flags->solidForTeam ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".forcePhysicsUpdate", flags->forcePhysicsUpdate ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".selected", flags->selected ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".neverDormant", flags->neverDormant ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".isDormant", flags->isDormant ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".hasAwakened", flags->hasAwakened ? "true" : "false", NULL, 0 );
		Write( varName, varType, scope, prefix, ".networkSync", flags->networkSync ? "true" : "false", NULL, 0 );
		typeSize = sizeof( idEntity::entityFlags_s );

// [EN] idScriptBool: a script boolean; only readable while linked to a script variable.
// [RU] idScriptBool: скриптовый bool; читаем, только пока связан со скриптовой переменной.
	} else if ( token == "idScriptBool" ) {

		typeSize = sizeof( idScriptBool );

		const idScriptBool *scriptBool = ((idScriptBool *)varPtr);
		if ( scriptBool->IsLinked() ) {
			Write( varName, varType, scope, prefix, "", ( *scriptBool != 0 ) ? "true" : "false", varPtr, typeSize );
		} else {
			Write( varName, varType, scope, prefix, "", "<not linked>", varPtr, typeSize );
		}

// [EN] Otherwise: maybe a class or enum from the generated tables.
// [RU] Иначе: возможно, класс или enum из сгенерированных таблиц.
	} else {

// [EN] Look for the class by qualified name first, then by bare name.
// [RU] Искать класс сначала по полному имени, затем по простому.
		const classTypeInfo_t *classTypeInfo = FindClassInfo( scope + ( "::" + token ) );
		if ( classTypeInfo == NULL ) {
			classTypeInfo = FindClassInfo( token );
		}
		if ( classTypeInfo != NULL ) {

			typeSize = classTypeInfo->size;

// [EN] Non-pointer class: recurse into all its members.
// [RU] Класс не по указателю: рекурсия по всем его полям.
			if ( !isPointer ) {

				char newPrefix[1024];
// [EN] newPrefix: path of the nested object, e.g. "entity::member.".
// [RU] newPrefix: путь вложенного объекта, например "entity::member.".
				idStr::snPrintf( newPrefix, sizeof( newPrefix ), "%s%s::%s.", prefix, scope, varName );
				WriteClass_r( varPtr, "", token, token, newPrefix, pointerDepth );

// [EN] Pointer cases: only a few well-known types are followed.
// [RU] Случаи указателей: отслеживаются лишь несколько известных типов.
			} else if ( token == "idAnim" ) {

				const idAnim *anim = ((idAnim*)varPtr);
				Write( varName, varType, scope, prefix, "", anim->Name(), NULL, 0 );

			} else if ( token == "idPhysics" ) {

				const idPhysics *physics = ((idPhysics*)varPtr);
				Write( varName, varType, scope, prefix, "", physics->GetType()->classname, NULL, 0 );

// [EN] Entity pointer: print number and name, do not recurse into the whole entity.
// [RU] Указатель на сущность: печатать номер и имя, не уходить рекурсией во всю сущность.
			} else if ( IsSubclassOf( token, "idEntity" ) ) {

				const idEntity *entity = ((idEntity*)varPtr);
				Write( varName, varType, scope, prefix, "", va( "entity %d: \'%s\'", entity->entityNumber, entity->name.c_str() ), NULL, 0 );

// [EN] Declaration pointer: print its name.
// [RU] Указатель на объявление: печатать его имя.
			} else if ( IsSubclassOf( token, "idDecl" ) ) {

				const idDecl *decl = ((idDecl *)varPtr);
				Write( varName, varType, scope, prefix, "", decl->GetName(), NULL, 0 );

// [EN] A few physics types are worth recursing into (only at the first pointer level).
// [RU] Несколько физических типов стоит обходить рекурсивно (только на первом уровне указателя).
			} else if ( pointerDepth == 0 && (
						token == "idAFBody" ||
						token == "idAFTree" ||
						token == "idClipModel" ||
						IsSubclassOf( token, "idAFConstraint" )
						) ) {

				char newPrefix[1024];
				idStr::snPrintf( newPrefix, sizeof( newPrefix ), "%s%s::%s->", prefix, scope, varName );
				WriteClass_r( varPtr, "", token, token, newPrefix, pointerDepth + 1 );

// [EN] Other pointer types are not followed: record the type and stop.
// [RU] Прочие указатели не раскрываются: записать тип и остановиться.
			} else {

				Write( varName, varType, scope, prefix, "", va( "<pointer type '%s' not listed>", varType ), NULL, 0 );
				return -1;
			}
		} else {
// [EN] No class: try the enum table (qualified name first).
// [RU] Класса нет: искать в таблице перечислений (сначала полное имя).
			const enumTypeInfo_t *enumTypeInfo = FindEnumInfo( scope + ( "::" + token ) );
			if ( enumTypeInfo == NULL ) {
				enumTypeInfo = FindEnumInfo( token );
			}
			if ( enumTypeInfo != NULL ) {

// [EN] Original note: assuming sizeof(enum) == sizeof(int).
// [RU] Примечание оригинала: предполагается sizeof(enum) == sizeof(int).
				typeSize = sizeof( int );	// NOTE: assuming sizeof( enum ) is sizeof( int )

// [EN] Find the enum value with the same integer.
// [RU] Найти значение enum с тем же целым.
				for ( i = 0; enumTypeInfo->values[i].name != NULL; i++ ) {
					if ( *((int *)varPtr) == enumTypeInfo->values[i].value ) {
						break;
					}
				}
// [EN] Known value: print its name, otherwise the raw number.
// [RU] Известное значение: печатать имя, иначе сырое число.
				if ( enumTypeInfo->values[i].name != NULL ) {
					Write( varName, varType, scope, prefix, "", enumTypeInfo->values[i].name, NULL, 0 );
				} else {
					Write( varName, varType, scope, prefix, "", va( "%d", *((int *)varPtr) ), NULL, 0 );
				}

			} else {
// [EN] Unknown type.
// [RU] Неизвестный тип.
				Write( varName, varType, scope, prefix, "", va( "<unknown type '%s'>", varType ), NULL, 0 );
				return -1;
			}
		}
	}

// [EN] Final check: scan the value for 0xcdcdcdcd, the marker of uninitialized memory.
// [RU] Финальная проверка: искать в значении 0xcdcdcdcd — маркер неинициализированной памяти.
	i = 0;
	do {
		if ( *((unsigned long *)varPtr) == 0xcdcdcdcd ) {
			common->Warning( "%s%s::%s%s uses uninitialized memory", prefix, scope, varName, "" );
			break;
		}
	} while( ++i < typeSize );

// [EN] For pointers the value size is always the pointer size.
// [RU] Для указателей размер значения всегда равен размеру указателя.
	if ( isPointer ) {
		return sizeof( void * );
	}
	return typeSize;
}

// [EN] WriteClass_r: writes the base class first (so inherited members appear), then every member at its byte offset.
// [RU] WriteClass_r: сначала пишет базовый класс (поэтому видны унаследованные поля), затем каждое поле по его смещению.
/*
================
idTypeInfoTools::WriteClass_r
================
*/
void idTypeInfoTools::WriteClass_r( const void *classPtr, const char *className, const char *classType, const char *scope, const char *prefix, const int pointerDepth ) {
// [EN] i: member index.
// [RU] i: индекс поля.
	int i;

// [EN] classInfo: descriptor of the class; unknown classes are silently ignored.
// [RU] classInfo: описание класса; неизвестные классы молча игнорируются.
	const classTypeInfo_t *classInfo = FindClassInfo( classType );
	if ( !classInfo ) {
		return;
	}
// [EN] Recurse into the base class when there is one.
// [RU] Рекурсия в базовый класс, если он есть.
	if ( *classInfo->superType != '\0' ) {
		WriteClass_r( classPtr, className, classInfo->superType, scope, prefix, pointerDepth );
	}

// [EN] For every member: compute its address from the object pointer and the offset.
// [RU] Для каждого поля: вычислить адрес из указателя на объект и смещения.
	for ( i = 0; classInfo->variables[i].name != NULL; i++ ) {
		const classVariableInfo_t &classVar = classInfo->variables[i];

// [EN] varPtr: address of the member inside the object.
// [RU] varPtr: адрес поля внутри объекта.
		void *varPtr = (void *) (((byte *)classPtr) + classVar.offset);

// [EN] Write the member with its type.
// [RU] Записать поле с его типом.
		WriteVariable_r( varPtr, classVar.name, classVar.type, classType, prefix, pointerDepth );
	}
}

// [EN] WriteGameState: dumps every spawned entity to a text file for later comparison.
// [RU] WriteGameState: выгружает каждую заспавненную сущность в текстовый файл для последующего сравнения.
/*
================
idTypeInfoTools::WriteGameState
================
*/
void idTypeInfoTools::WriteGameState( const char *fileName ) {
// [EN] i: entity index / num: number of written entities.
// [RU] i: индекс сущности / num: число записанных сущностей.
	int i, num;
// [EN] file: output file.
// [RU] file: выходной файл.
	idFile *file;

// [EN] Open (or create) the file.
// [RU] Открыть (или создать) файл.
	file = fileSystem->OpenFileWrite( fileName );
// [EN] Failure to open is only a warning.
// [RU] Неудача открытия — только предупреждение.
	if ( !file ) {
		common->Warning( "couldn't open %s", fileName );
		return;
	}

// [EN] Switch the callbacks to file writing.
// [RU] Переключить колбэки на запись в файл.
	fp = file;
	Write = WriteGameStateVariable; //WriteVariable;

// [EN] Optional dump of gameLocal itself (disabled by default).
// [RU] Необязательный дамп самого gameLocal (по умолчанию отключён).
#ifdef DUMP_GAMELOCAL

	file->WriteFloatString( "\ngameLocal {\n" );
	WriteClass_r( (void *)&gameLocal, "", "idGameLocal", "idGameLocal", "", 0 );
	file->WriteFloatString( "}\n" );

#endif

// [EN] num: count of non-NULL entities / i: index in the entity array.
// [RU] num: число непустых сущностей / i: индекс в массиве сущностей.
	for ( num = i = 0; i < gameLocal.num_entities; i++ ) {
// [EN] ent: current entity.
// [RU] ent: текущая сущность.
		idEntity *ent = gameLocal.entities[i];
// [EN] Skip empty slots.
// [RU] Пропустить пустые слоты.
		if ( ent == NULL ) {
			continue;
		}
// [EN] Section "entity <number> <class> {" so the reader can check entity identity.
// [RU] Секция "entity <номер> <класс> {" чтобы читатель мог проверить идентичность сущности.
		file->WriteFloatString( "\nentity %d %s {\n", i, ent->GetType()->classname );
		WriteClass_r( (void *)ent, "", ent->GetType()->classname, ent->GetType()->classname, "", 0 );
		file->WriteFloatString( "}\n" );
		num++;
	}

// [EN] Flush and close.
// [RU] Сбросить и закрыть.
	fileSystem->CloseFile( file );

	common->Printf( "%d entities written\n", num );
}

// [EN] CompareGameState: reads the dump back and verifies each entity field against the live object.
// [RU] CompareGameState: читает дамп обратно и сверяет каждое поле сущности с живым объектом.
/*
================
idTypeInfoTools::CompareGameState
================
*/
void idTypeInfoTools::CompareGameState( const char *fileName ) {
// [EN] entityNum: entity being compared.
// [RU] entityNum: сравниваемая сущность.
	int entityNum;
// [EN] token: current token of the file.
// [RU] token: текущий токен файла.
	idToken token;

// [EN] Lexer over the dump; string escapes are disabled because the dump already escaped them.
// [RU] Лексер дампа; экранирование строк отключено, потому что дамп уже экранировал их.
	src = new idLexer();
	src->SetFlags( LEXFL_NOSTRINGESCAPECHARS );

// [EN] If the file cannot be loaded, warn and clean up.
// [RU] Если файл не загрузился, предупредить и прибраться.
	if ( !src->LoadFile( fileName ) ) {
		common->Warning( "couldn't load %s", fileName );
		delete src;
		src = NULL;
		return;
	}

// [EN] Compare mode: the verify callback reads from the lexer instead of writing.
// [RU] Режим сравнения: колбэк проверки читает из лексера вместо записи.
	fp = NULL;
	Write = VerifyVariable;

// [EN] Optional gameLocal comparison (must mirror WriteGameState).
// [RU] Необязательное сравнение gameLocal (должно повторять WriteGameState).
#ifdef DUMP_GAMELOCAL

	if ( !src->ExpectTokenString( "gameLocal" ) || !src->ExpectTokenString( "{" ) ) {
		delete src;
		src = NULL;
		return;
	}

	WriteClass_r( (void *)&gameLocal, "", "idGameLocal", "idGameLocal", "", 0 );

	if ( !src->ExpectTokenString( "}" ) ) {
		delete src;
		src = NULL;
		return;
	}

#endif

// [EN] Read entity sections until the file ends.
// [RU] Читать секции сущностей до конца файла.
	while( src->ReadToken( &token ) ) {
		if ( token != "entity" ) {
			break;
		}
		if ( !src->ExpectTokenType( TT_NUMBER, TT_INTEGER, &token ) ) {
			break;
		}

// [EN] Entity number from the file.
// [RU] Номер сущности из файла.
		entityNum = token.GetIntValue();

// [EN] Check the number before indexing entities[].
// [RU] Проверить номер перед индексацией entities[].
		if ( entityNum < 0 || entityNum >= gameLocal.num_entities ) {
			src->Warning( "entity number %d out of range", entityNum );
			break;
		}

// [EN] Reset the error flag for this entity.
// [RU] Сбросить флаг ошибки для этой сущности.
		typeError = false;

// [EN] Look up the live entity.
// [RU] Найти живую сущность.
		idEntity *ent = gameLocal.entities[entityNum];
// [EN] Entity no longer exists: warn, skip its section and continue.
// [RU] Сущности больше нет: предупредить, пропустить её секцию и продолжить.
		if ( !ent ) {
			src->Warning( "entity %d is not spawned", entityNum );
			src->SkipBracedSection( true );
			continue;
		}

// [EN] Class name token.
// [RU] Токен имени класса.
		if ( !src->ExpectTokenType( TT_NAME, 0, &token ) ) {
			break;
		}

// [EN] Different class at this number: warn, skip and continue.
// [RU] По этому номеру другой класс: предупредить, пропустить и продолжить.
		if ( token.Cmp( ent->GetType()->classname ) != 0 ) {
			src->Warning( "entity %d has wrong type", entityNum );
			src->SkipBracedSection( true );
			continue;
		}

// [EN] Expect the opening brace.
// [RU] Ожидать открывающую скобку.
		if ( !src->ExpectTokenString( "{" ) ) {
			src->Warning( "entity %d missing leading {", entityNum );
			break;
		}

// [EN] Verify every field of the entity.
// [RU] Проверить каждое поле сущности.
		WriteClass_r( (void *)ent, "", ent->GetType()->classname, ent->GetType()->classname, "", 0 );

// [EN] And the closing brace.
// [RU] И закрывающую скобку.
		if ( !src->SkipBracedSection( false ) ) {
			src->Warning( "entity %d missing trailing }", entityNum );
			break;
		}
	}

// [EN] Release the lexer.
// [RU] Освободить лексер.
	delete src;
	src = NULL;
}

// [EN] WriteGameState_f: console command "writeGameState [file]" that dumps the state of all entities.
// [RU] WriteGameState_f: консольная команда "writeGameState [файл]", выгружающая состояние всех сущностей.
// @param args [EN] command arguments / [RU] аргументы команды
/*
================
WriteGameState_f
================
*/
void WriteGameState_f( const idCmdArgs &args ) {
// [EN] fileName: output name, default "GameState.txt".
// [RU] fileName: имя файла вывода, по умолчанию "GameState.txt".
	idStr fileName;

	if ( args.Argc() > 1 ) {
		fileName = args.Argv(1);
	} else {
		fileName = "GameState.txt";
	}
	fileName.SetFileExtension( "gameState.txt" );

	idTypeInfoTools::WriteGameState( fileName );
}

// [EN] CompareGameState_f: console command "compareGameState [file]" that compares the current state with a dump.
// [RU] CompareGameState_f: консольная команда "compareGameState [файл]", сравнивающая текущее состояние с дампом.
// @param args [EN] command arguments / [RU] аргументы команды
/*
================
CompareGameState_f
================
*/
void CompareGameState_f( const idCmdArgs &args ) {
// [EN] fileName: file to compare with, default "GameState.txt".
// [RU] fileName: файл для сравнения, по умолчанию "GameState.txt".
	idStr fileName;

	if ( args.Argc() > 1 ) {
		fileName = args.Argv(1);
	} else {
		fileName = "GameState.txt";
	}
	fileName.SetFileExtension( "gameState.txt" );

	idTypeInfoTools::CompareGameState( fileName );
}

// [EN] TestSaveGame_f: console command "testSaveGame <map>" that loads a map, saves, loads the save and quits (automated save/load test).
// [RU] TestSaveGame_f: консольная команда "testSaveGame <карта>", загружающая карту, сохраняющаяся, загружающая сохранение и выходящая (автотест сохранений).
// @param args [EN] command arguments / [RU] аргументы команды
/*
================
TestSaveGame_f
================
*/
void TestSaveGame_f( const idCmdArgs &args ) {
// [EN] name: map name.
// [RU] name: имя карты.
	idStr name;

// [EN] Print usage if no map was given.
// [RU] Напечатать справку, если карта не указана.
	if ( args.Argc() <= 1 ) {
		gameLocal.Printf( "testSaveGame <mapName>\n" );
		return;
	}

	name = args.Argv( 1 );

// [EN] Any error (ERR_DROP) is caught so the game can still quit cleanly.
// [RU] Любая ошибка (ERR_DROP) перехватывается, чтобы игра всё равно завершилась штатно.
	try {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "map %s", name.c_str() ) );
// [EN] Turn the map path into a valid file name.
// [RU] Превратить путь карты в допустимое имя файла.
		name.Replace( "\\", "_" );
		name.Replace( "/", "_" );
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "saveGame test_%s", name.c_str() ) );
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "loadGame test_%s", name.c_str() ) );
	}
// [EN] Catch the exception thrown by a fatal error during the test.
// [RU] Перехватить исключение фатальной ошибки во время теста.
	catch( idException & ) {
// [EN] Original note: an ERR_DROP was thrown.
// [RU] Примечание оригинала: было брошено ERR_DROP.
		// an ERR_DROP was thrown
	}
	cmdSystem->BufferCommandText( CMD_EXEC_NOW, "quit" );
}

// [EN] WriteTypeToFile: public wrapper used by the decl system.
// [RU] WriteTypeToFile: публичная обёртка, используемая системой объявлений.
// @param fp [EN] output file / [RU] выходной файл
// @param typePtr [EN] object / [RU] объект
// @param typeName [EN] class name / [RU] имя класса
/*
================
WriteTypeToFile
================
*/
void WriteTypeToFile( idFile *fp, const void *typePtr, const char *typeName ) {
	idTypeInfoTools::WriteTypeToFile( fp, typePtr, typeName );
}

// [EN] PrintType: public wrapper.
// [RU] PrintType: публичная обёртка.
// @param typePtr [EN] object / [RU] объект
// @param typeName [EN] class name / [RU] имя класса
/*
================
PrintType
================
*/
void PrintType( const void *typePtr, const char *typeName ) {
	idTypeInfoTools::PrintType( typePtr, typeName );
}

// [EN] InitTypeVariables: public wrapper.
// [RU] InitTypeVariables: публичная обёртка.
// @param typePtr [EN] object / [RU] объект
// @param typeName [EN] class name / [RU] имя класса
// @param value [EN] byte value / [RU] байтовое значение
/*
================
InitTypeVariables
================
*/
void InitTypeVariables( const void *typePtr, const char *typeName, int value ) {
	idTypeInfoTools::InitTypeVariables( typePtr, typeName, value );
}

// [EN] ListTypeInfo_f: console command "listTypeInfo [size]" that prints all known types (sorted by name or by size).
// [RU] ListTypeInfo_f: консольная команда "listTypeInfo [size]", печатающая все известные типы (сортировка по имени или размеру).
/*
================
ListTypeInfo_f
================
*/
// [EN] SortTypeInfoByName: qsort-style comparator on table indices, compares type names case-insensitively.
// [RU] SortTypeInfoByName: компаратор в стиле qsort по индексам таблицы, сравнивает имена типов без учёта регистра.
// @param a [EN] index of the first type / [RU] индекс первого типа
// @param b [EN] index of the second type / [RU] индекс второго типа
// @return [EN] <0, 0 or >0 like strcmp / [RU] <0, 0 или >0 как у strcmp
int SortTypeInfoByName( const int *a, const int *b ) {
	return idStr::Icmp( classTypeInfo[*a].typeName, classTypeInfo[*b].typeName );
}

// [EN] SortTypeInfoBySize: comparator ordering types by their byte size.
// [RU] SortTypeInfoBySize: компаратор, упорядочивающий типы по размеру в байтах.
// @param a [EN] index of the first type / [RU] индекс первого типа
// @param b [EN] index of the second type / [RU] индекс второго типа
// @return [EN] -1, 0 or 1 / [RU] -1, 0 или 1
int SortTypeInfoBySize( const int *a, const int *b ) {
	if ( classTypeInfo[*a].size < classTypeInfo[*b].size ) {
		return -1;
	}
	if ( classTypeInfo[*a].size > classTypeInfo[*b].size ) {
		return 1;
	}
	return 0;
}

// [EN] ListTypeInfo_f: prints type name, super type and size, optionally sorted by size.
// [RU] ListTypeInfo_f: печатает имя типа, надкласс и размер, при желании отсортированные по размеру.
// @param args [EN] command arguments / [RU] аргументы команды
void ListTypeInfo_f( const idCmdArgs &args ) {
	int i, j;
// [EN] i, j: loop indices / index: table indices in display order.
// [RU] i, j: индексы циклов / index: индексы таблицы в порядке вывода.
	idList<int> index;

// [EN] Table header.
// [RU] Заголовок таблицы.
	common->Printf( "%-32s : %-32s size (B)\n", "type name", "super type name" );
// [EN] Collect all valid entries.
// [RU] Собрать все допустимые записи.
	for ( i = 0; classTypeInfo[i].typeName != NULL; i++ ) {
		index.Append( i );
	}

// [EN] Optional "size" argument selects the sort order.
// [RU] Необязательный аргумент "size" выбирает порядок сортировки.
	if ( args.Argc() > 1 && idStr::Icmp( args.Argv( 1 ), "size" ) == 0 ) {
		index.Sort( SortTypeInfoBySize );
	} else {
		index.Sort( SortTypeInfoByName );
	}

// [EN] Print in the sorted order (index maps display position to table entry).
// [RU] Печать в отсортированном порядке (index отображает позицию вывода на запись таблицы).
	for ( i = 0; classTypeInfo[i].typeName != NULL; i++ ) {
		j = index[i];
		common->Printf( "%-32s : %-32s %d\n", classTypeInfo[j].typeName, classTypeInfo[j].superType, classTypeInfo[j].size );
	}
}
