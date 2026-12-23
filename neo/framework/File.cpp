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

#include "Unzip.h"


/*
===============================================================================

	[EN] File overview: implementations of the idFile streams declared in File.h.
	     The base idFile class provides the portable typed helpers (ReadInt, WriteVec3,
	     Printf...) on top of virtual Read()/Write(); the four subclasses implement
	     the actual storage:
	       idFile_Memory    - data in RAM (grows while writing, or a read-only view);
	       idFile_BitMsg    - data in a network bit message;
	       idFile_Permanent - a real file on disk via stdio (FILE *);
	       idFile_InZip     - a read-only entry inside a .pk4 zip archive.
	[RU] Обзор файла: реализации потоков idFile, объявленных в File.h.
	     Базовый класс idFile даёт переносимые типизированные помощники (ReadInt,
	     WriteVec3, Printf...) поверх виртуальных Read()/Write(); четыре подкласса
	     реализуют само хранилище:
	       idFile_Memory    — данные в оперативной памяти (растут при записи) или read-only вид;
	       idFile_BitMsg    — данные в сетевом битовом сообщении;
	       idFile_Permanent — настоящий файл на диске через stdio (FILE *);
	       idFile_InZip     — запись только для чтения внутри zip-архива .pk4.

	[EN] Endianness: typed helpers store integers and floats in little-endian order
	     using LittleShort/LittleLong/LittleFloat/LittleRevBytes. On x86 (already
	     little-endian) these macros return the value unchanged, so files written by
	     the game can be read on any platform.
	[RU] Порядок байт: типизированные помощники хранят целые и дробные в порядке
	     little-endian через LittleShort/LittleLong/LittleFloat/LittleRevBytes. На x86
	     (там уже little-endian) макросы возвращают значение без изменений, поэтому
	     файлы, записанные игрой, читаются на любой платформе.

===============================================================================
*/
// [EN] MAX_PRINT_MSG: size of the temporary text buffer used by idFile::Printf,
//      VPrintf and WriteFloatString (4096 bytes; longer text is truncated).
// [RU] MAX_PRINT_MSG: размер временного текстового буфера для idFile::Printf,
//      VPrintf и WriteFloatString (4096 байт; более длинный текст обрезается).
#define	MAX_PRINT_MSG			4096

/*
=================
FS_WriteFloatString
=================
*/
/*
====================
[EN] FS_WriteFloatString: a small printf-like formatter used by idFile::WriteFloatString
     for text resource files. It supports the usual conversions (f e E g G d i u o x X c s %)
     and the escapes \t, \v, \n, \\.
     Special behavior: a float conversion without any flags/width/precision (format length
     <= 2, i.e. just "%f"-like) is printed as "%1.10f" and then trailing zeros and a
     trailing dot are stripped, so 1.500000 becomes 1.5. With explicit flags the collected
     format string is passed to sprintf as is.
     The caller must provide a buffer large enough; there is no bounds check.
[RU] FS_WriteFloatString: небольшой форматтер в стиле printf для текстовых файлов
     ресурсов (используется idFile::WriteFloatString). Поддерживает обычные преобразования
     (f e E g G d i u o x X c s %) и экранирование \t, \v, \n, \\.
     Особенность: преобразование дробного без флагов/ширины/точности (длина формата
     <= 2, то есть что-то вроде "%f") печатается как "%1.10f", а затем у результата
     убираются нули и точка в конце, поэтому 1.500000 превращается в 1.5. При явных
     флагах собранная строка формата передаётся в sprintf как есть.
     Буфер должен быть достаточно большим; проверки границ нет.
@param buf [EN] Destination text buffer. [RU] Буфер назначения.
@param fmt [EN] Format string. [RU] Строка формата.
@param argPtr [EN] Variable argument list matching fmt. [RU] Список переменных аргументов к fmt.
@return [EN] Number of characters written (without the terminating NUL). [RU] Число записанных символов (без завершающего NUL).
====================
*/
int FS_WriteFloatString( char *buf, const char *fmt, va_list argPtr ) {
	// [EN] i/u/f/str: values pulled from the varargs; index: output position; tmp/format: temporary strings.
	// [RU] i/u/f/str: значения из varargs; index: позиция вывода; tmp/format: временные строки.
	long i;
	unsigned long u;
	double f;
	char *str;
	int index;
	idStr tmp, format;

	index = 0;

	while( *fmt ) {
		switch( *fmt ) {
			// [EN] Collect '%' + flags/width/precision + conversion character into format.
			// [RU] Собираем '%' + флаги/ширину/точность + символ преобразования в format.
			case '%':
				format = "";
				format += *fmt++;
				while ( (*fmt >= '0' && *fmt <= '9') ||
						*fmt == '.' || *fmt == '-' || *fmt == '+' || *fmt == '#') {
					format += *fmt++;
				}
				format += *fmt;
				switch( *fmt ) {
				// [EN] Float formats: "%f"-style without flags -> 10 decimals, then strip trailing zeros/dot.
				// [RU] Дробные форматы: «%f» без флагов -> 10 знаков, затем убираем нули и точку в конце.
					case 'f':
					case 'e':
					case 'E':
					case 'g':
					case 'G':
						f = va_arg( argPtr, double );
						if ( format.Length() <= 2 ) {
							// high precision floating point number without trailing zeros
							sprintf( tmp, "%1.10f", f );
							tmp.StripTrailing( '0' );
							tmp.StripTrailing( '.' );
							index += sprintf( buf+index, "%s", tmp.c_str() );
						}
						else {
							index += sprintf( buf+index, format.c_str(), f );
						}
						break;
					case 'd':
					case 'i':
						i = va_arg( argPtr, long );
						index += sprintf( buf+index, format.c_str(), i );
						break;
					case 'u':
						u = va_arg( argPtr, unsigned long );
						index += sprintf( buf+index, format.c_str(), u );
						break;
					case 'o':
						u = va_arg( argPtr, unsigned long );
						index += sprintf( buf+index, format.c_str(), u );
						break;
					case 'x':
						u = va_arg( argPtr, unsigned long );
						index += sprintf( buf+index, format.c_str(), u );
						break;
					case 'X':
						u = va_arg( argPtr, unsigned long );
						index += sprintf( buf+index, format.c_str(), u );
						break;
					case 'c':
						i = va_arg( argPtr, long );
						index += sprintf( buf+index, format.c_str(), (char) i );
						break;
					case 's':
						str = va_arg( argPtr, char * );
						index += sprintf( buf+index, format.c_str(), str );
						break;
					case '%':
						index += sprintf( buf+index, format.c_str() );
						break;
					default:
						common->Error( "FS_WriteFloatString: invalid format %s", format.c_str() );
						break;
				}
				fmt++;
				break;
			// [EN] Escape sequences: \t tab, \v vertical tab, \n newline, \\ backslash.
			// [RU] Управляющие последовательности: \t табуляция, \v вертикальная табуляция, \n перевод строки, \\ обратный слэш.
			case '\\':
				fmt++;
				switch( *fmt ) {
					case 't':
						index += sprintf( buf+index, "\t" );
						break;
					case 'v':
						index += sprintf( buf+index, "\v" );
						break;
					case 'n':
						index += sprintf( buf+index, "\n" );
						break;
					case '\\':
						index += sprintf( buf+index, "\\" );
						break;
					default:
						common->Error( "FS_WriteFloatString: unknown escape character \'%c\'", *fmt );
						break;
				}
				fmt++;
				break;
			default:
				index += sprintf( buf+index, "%c", *fmt );
				fmt++;
				break;
		}
	}

	return index;
}

/*
=================================================================================

idFile

=================================================================================
*/

/*
=================
idFile::GetName
=================
*/
/*
===============================================================================

	[EN] idFile base implementations. Only Rewind(), Printf/VPrintf,
	     WriteFloatString and the typed Read* and Write* helpers do real work here;
	     the rest are safe defaults that subclasses override.
	[RU] Базовые реализации idFile. Реальную работу здесь делают только Rewind(),
	     Printf/VPrintf, WriteFloatString и типизированные помощники Read* и Write*;
	     остальные — безопасные значения по умолчанию, переопределяемые подклассами.

===============================================================================
*/
/*
====================
[EN] idFile::GetName: base implementation returns an empty string; storage subclasses
     override it to return their file name.
[RU] idFile::GetName: базовая реализация возвращает пустую строку; подклассы хранилищ
     переопределяют метод и возвращают имя файла.
@return [EN] Always "" in the base class. [RU] Всегда "" в базовом классе.
====================
*/
const char *idFile::GetName( void ) {
	return "";
}

/*
=================
idFile::GetFullPath
=================
*/
/*
====================
[EN] idFile::GetFullPath: base implementation returns an empty string; subclasses
     return the real path (disk path or archive path).
[RU] idFile::GetFullPath: базовая реализация возвращает пустую строку; подклассы
     возвращают настоящий путь (на диске или внутри архива).
@return [EN] Always "" in the base class. [RU] Всегда "" в базовом классе.
====================
*/
const char *idFile::GetFullPath( void ) {
	return "";
}

/*
=================
idFile::Read
=================
*/
/*
====================
[EN] idFile::Read: the base class has no data source, so calling it is a programming
     error; common->FatalError prints the message and terminates the program. Subclasses
     with reading support override this method.
[RU] idFile::Read: у базового класса нет источника данных, поэтому вызов — ошибка
     программиста; common->FatalError печатает сообщение и завершает программу. Подклассы
     с поддержкой чтения переопределяют этот метод.
@param buffer [EN] Destination buffer. [RU] Буфер назначения.
@param len [EN] Bytes requested. [RU] Сколько байт запрошено.
@return [EN] Never returns normally (0 after FatalError for the compiler). [RU] Штатно не возвращает управление (0 после FatalError для компилятора).
====================
*/
int idFile::Read( void *buffer, int len ) {
	common->FatalError( "idFile::Read: cannot read from idFile" );
	return 0;
}

/*
=================
idFile::Write
=================
*/
/*
====================
[EN] idFile::Write: the base class has no storage, so calling it is a programming
     error (FatalError). Subclasses with write support override this method.
[RU] idFile::Write: у базового класса нет хранилища, поэтому вызов — ошибка
     программиста (FatalError). Подклассы с поддержкой записи переопределяют этот метод.
@param buffer [EN] Source data. [RU] Исходные данные.
@param len [EN] Bytes to write. [RU] Сколько байт записать.
@return [EN] Never returns normally (0 after FatalError for the compiler). [RU] Штатно не возвращает управление (0 после FatalError для компилятора).
====================
*/
int idFile::Write( const void *buffer, int len ) {
	common->FatalError( "idFile::Write: cannot write to idFile" );
	return 0;
}

/*
=================
idFile::Length
=================
*/
/*
====================
[EN] idFile::Length: base default is 0 bytes; subclasses return the real size.
[RU] idFile::Length: базовое значение — 0 байт; подклассы возвращают реальный размер.
@return [EN] 0. [RU] 0.
====================
*/
int idFile::Length( void ) {
	return 0;
}

/*
=================
idFile::Timestamp
=================
*/
/*
====================
[EN] idFile::Timestamp: base default is 0 ("no timestamp"); disk files return the
     real modification time.
[RU] idFile::Timestamp: базовое значение — 0 («нет метки времени»); файлы на диске
     возвращают настоящее время изменения.
@return [EN] 0. [RU] 0.
====================
*/
ID_TIME_T idFile::Timestamp( void ) {
	return 0;
}

/*
=================
idFile::Tell
=================
*/
/*
====================
[EN] idFile::Tell: base default is 0; subclasses return the real position.
[RU] idFile::Tell: базовое значение — 0; подклассы возвращают реальную позицию.
@return [EN] 0. [RU] 0.
====================
*/
int idFile::Tell( void ) {
	return 0;
}

/*
=================
idFile::ForceFlush
=================
*/
/*
====================
[EN] idFile::ForceFlush: does nothing in the base class; writable files override it.
[RU] idFile::ForceFlush: в базовом классе ничего не делает; записываемые файлы переопределяют.
====================
*/
void idFile::ForceFlush( void ) {
}

/*
=================
idFile::Flush
=================
*/
/*
====================
[EN] idFile::Flush: does nothing in the base class; writable files override it.
[RU] idFile::Flush: в базовом классе ничего не делает; записываемые файлы переопределяют.
====================
*/
void idFile::Flush( void ) {
}

/*
=================
idFile::Seek
=================
*/
/*
====================
[EN] idFile::Seek: base implementation always fails with -1 (not seekable).
[RU] idFile::Seek: базовая реализация всегда возвращает -1 (перемещение не поддерживается).
@param offset [EN] Offset in bytes, meaning depends on origin. [RU] Смещение в байтах, смысл зависит от origin.
@param origin [EN] Start point (FS_SEEK_*). [RU] Точка отсчёта (FS_SEEK_*).
@return [EN] -1. [RU] -1.
====================
*/
int idFile::Seek( long offset, fsOrigin_t origin ) {
	return -1;
}

/*
=================
idFile::Rewind
=================
*/
/*
====================
[EN] idFile::Rewind: seeks to absolute position 0 using Seek(0, FS_SEEK_SET).
[RU] idFile::Rewind: переходит в абсолютную позицию 0 через Seek(0, FS_SEEK_SET).
====================
*/
void idFile::Rewind( void ) {
	Seek( 0, FS_SEEK_SET );
}

/*
=================
idFile::Printf
=================
*/
/*
====================
[EN] idFile::Printf: formats text with vsnPrintf into a local buffer (size
     MAX_PRINT_MSG, text is truncated to fit), then converts every "\n" into "\r\n"
     so the file opens correctly in Windows Notepad (original comment), and writes
     the result via Write(). Returns the value returned by Write().
     Beware: Printf writes text with CRLF line endings, VPrintf does not convert.
[RU] idFile::Printf: форматирует текст через vsnPrintf в локальный буфер (размер
     MAX_PRINT_MSG, лишний текст обрезается), затем заменяет каждый "\n" на "\r\n",
     чтобы файл корректно открывался в Блокноте Windows (комментарий оригинала), и пишет
     результат через Write(). Возвращает то, что вернул Write().
     Важно: Printf пишет текст с CRLF-переносами, VPrintf не преобразует переносы.
@param fmt [EN] printf format string. [RU] Строка формата printf.
@param ... [EN] Format arguments. [RU] Аргументы формата.
@return [EN] Bytes written (result of Write). [RU] Записанные байты (результат Write).
====================
*/
int idFile::Printf( const char *fmt, ... ) {
	char buf[MAX_PRINT_MSG];
	int length;
	va_list argptr;

	va_start( argptr, fmt );
	length = idStr::vsnPrintf( buf, MAX_PRINT_MSG-1, fmt, argptr );
	va_end( argptr );

	// so notepad formats the lines correctly
  	idStr	work( buf );
 	work.Replace( "\n", "\r\n" );
  
  	return Write( work.c_str(), work.Length() );
}

/*
=================
idFile::VPrintf
=================
*/
/*
====================
[EN] idFile::VPrintf: va_list version of Printf without the CRLF conversion: it
     formats into a MAX_PRINT_MSG buffer and writes exactly `length` bytes.
[RU] idFile::VPrintf: версия Printf с va_list без преобразования переносов в CRLF:
     форматирует в буфер MAX_PRINT_MSG и пишет ровно `length` байт.
@param fmt [EN] printf format string. [RU] Строка формата printf.
@param args [EN] Prepared variable argument list. [RU] Подготовленный список аргументов.
@return [EN] Bytes written (result of Write). [RU] Записанные байты (результат Write).
====================
*/
int idFile::VPrintf( const char *fmt, va_list args ) {
	char buf[MAX_PRINT_MSG];
	int length;

	length = idStr::vsnPrintf( buf, MAX_PRINT_MSG-1, fmt, args );
	return Write( buf, length );
}

/*
=================
idFile::WriteFloatString
=================
*/
/*
====================
[EN] idFile::WriteFloatString: formats text with FS_WriteFloatString (compact floats
     such as 1.5 instead of 1.500000) into a MAX_PRINT_MSG buffer and writes it with Write().
[RU] idFile::WriteFloatString: форматирует текст через FS_WriteFloatString (компактные
     дробные вроде 1.5 вместо 1.500000) в буфер MAX_PRINT_MSG и пишет через Write().
@param fmt [EN] Format string for FS_WriteFloatString. [RU] Строка формата для FS_WriteFloatString.
@param ... [EN] Format arguments. [RU] Аргументы формата.
@return [EN] Bytes written (result of Write). [RU] Записанные байты (результат Write).
====================
*/
int idFile::WriteFloatString( const char *fmt, ... ) {
	char buf[MAX_PRINT_MSG];
	int len;
	va_list argPtr;

	va_start( argPtr, fmt );
	len = FS_WriteFloatString( buf, fmt, argPtr );
	va_end( argPtr );

	return Write( buf, len );
}

/*
 =================
 idFile::ReadInt
 =================
 */
/*
====================
[EN] idFile::ReadInt: reads a 32-bit signed integer (4 bytes, little-endian).
     Calls Read(&value, sizeof(value)) and converts the result from little-endian to
     host order with LittleLong(value). Returns the result of Read() (bytes read).
[RU] idFile::ReadInt: читает 32-bit signed integer (4 bytes, little-endian).
     Вызывает Read(&value, sizeof(value)) и переводит результат из little-endian в
     порядок машины через LittleLong(value). Возвращает результат Read() (число прочитанных байт).
@param value [EN] Output: the value read from the file. [RU] Выход: значение, прочитанное из файла.
@return [EN] Bytes read (sizeof(value) on success; 0 on failure - check it). [RU] Прочитанные байты (sizeof(value) при успехе; 0 при ошибке — проверяйте).
====================
*/
int idFile::ReadInt( int &value ) {
	int result = Read( &value, sizeof( value ) );
	value = LittleLong(value);
	return result;
}

/*
 =================
 idFile::ReadUnsignedInt
 =================
 */
/*
====================
[EN] idFile::ReadUnsignedInt: reads a 32-bit unsigned integer (4 bytes, little-endian).
     Calls Read(&value, sizeof(value)) and converts the result from little-endian to
     host order with LittleLong(value). Returns the result of Read() (bytes read).
[RU] idFile::ReadUnsignedInt: читает 32-bit unsigned integer (4 bytes, little-endian).
     Вызывает Read(&value, sizeof(value)) и переводит результат из little-endian в
     порядок машины через LittleLong(value). Возвращает результат Read() (число прочитанных байт).
@param value [EN] Output: the value read from the file. [RU] Выход: значение, прочитанное из файла.
@return [EN] Bytes read (sizeof(value) on success; 0 on failure - check it). [RU] Прочитанные байты (sizeof(value) при успехе; 0 при ошибке — проверяйте).
====================
*/
int idFile::ReadUnsignedInt( unsigned int &value ) {
	int result = Read( &value, sizeof( value ) );
	value = LittleLong(value);
	return result;
}

/*
 =================
 idFile::ReadShort
 =================
 */
/*
====================
[EN] idFile::ReadShort: reads a 16-bit signed integer (2 bytes, little-endian).
     Calls Read(&value, sizeof(value)) and converts the result from little-endian to
     host order with LittleShort(value). Returns the result of Read() (bytes read).
[RU] idFile::ReadShort: читает 16-bit signed integer (2 bytes, little-endian).
     Вызывает Read(&value, sizeof(value)) и переводит результат из little-endian в
     порядок машины через LittleShort(value). Возвращает результат Read() (число прочитанных байт).
@param value [EN] Output: the value read from the file. [RU] Выход: значение, прочитанное из файла.
@return [EN] Bytes read (sizeof(value) on success; 0 on failure - check it). [RU] Прочитанные байты (sizeof(value) при успехе; 0 при ошибке — проверяйте).
====================
*/
int idFile::ReadShort( short &value ) {
	int result = Read( &value, sizeof( value ) );
	value = LittleShort(value);
	return result;
}

/*
 =================
 idFile::ReadUnsignedShort
 =================
 */
/*
====================
[EN] idFile::ReadUnsignedShort: reads a 16-bit unsigned integer (2 bytes, little-endian).
     Calls Read(&value, sizeof(value)) and converts the result from little-endian to
     host order with LittleShort(value). Returns the result of Read() (bytes read).
[RU] idFile::ReadUnsignedShort: читает 16-bit unsigned integer (2 bytes, little-endian).
     Вызывает Read(&value, sizeof(value)) и переводит результат из little-endian в
     порядок машины через LittleShort(value). Возвращает результат Read() (число прочитанных байт).
@param value [EN] Output: the value read from the file. [RU] Выход: значение, прочитанное из файла.
@return [EN] Bytes read (sizeof(value) on success; 0 on failure - check it). [RU] Прочитанные байты (sizeof(value) при успехе; 0 при ошибке — проверяйте).
====================
*/
int idFile::ReadUnsignedShort( unsigned short &value ) {
	int result = Read( &value, sizeof( value ) );
	value = LittleShort(value);
	return result;
}

/*
 =================
 idFile::ReadChar
 =================
 */
/*
====================
[EN] idFile::ReadChar: reads one signed byte into value. No byte swapping is needed
     for a single byte. Returns bytes read (1 or 0).
[RU] idFile::ReadChar: читает один знаковый байт в value. Для одного байта перестановка
     не нужна. Возвращает число прочитанных байт (1 или 0).
@param value [EN] Output: the byte read. [RU] Выход: прочитанный байт.
@return [EN] Bytes read (1 on success, 0 on failure). [RU] Прочитанные байты (1 при успехе, 0 при ошибке).
====================
*/
int idFile::ReadChar( char &value ) {
	return Read( &value, sizeof( value ) );
}

/*
 =================
 idFile::ReadUnsignedChar
 =================
 */
/*
====================
[EN] idFile::ReadUnsignedChar: reads one unsigned byte (0..255) into value.
[RU] idFile::ReadUnsignedChar: читает один беззнаковый байт (0..255) в value.
@param value [EN] Output: the byte read. [RU] Выход: прочитанный байт.
@return [EN] Bytes read (1 on success, 0 on failure). [RU] Прочитанные байты (1 при успехе, 0 при ошибке).
====================
*/
int idFile::ReadUnsignedChar( unsigned char &value ) {
	return Read( &value, sizeof( value ) );
}

/*
 =================
 idFile::ReadFloat
 =================
 */
/*
====================
[EN] idFile::ReadFloat: reads a 4-byte float in little-endian order and converts it
     to host float format with LittleFloat. Returns bytes read.
[RU] idFile::ReadFloat: читает 4-байтовое дробное в little-endian и переводит в формат
     машины через LittleFloat. Возвращает число прочитанных байт.
@param value [EN] Output: the float read. [RU] Выход: прочитанное дробное.
@return [EN] Bytes read (4 on success, 0 on failure). [RU] Прочитанные байты (4 при успехе, 0 при ошибке).
====================
*/
int idFile::ReadFloat( float &value ) {
	int result = Read( &value, sizeof( value ) );
	value = LittleFloat(value);
	return result;
}

/*
 =================
 idFile::ReadBool
 =================
 */
/*
====================
[EN] idFile::ReadBool: reads one byte and stores true if it is non-zero, false if it
     is zero. Returns the number of bytes read (1 or 0).
[RU] idFile::ReadBool: читает один байт и записывает true, если он не ноль, и false, если
     ноль. Возвращает число прочитанных байт (1 или 0).
@param value [EN] Output: the boolean read. [RU] Выход: прочитанное логическое значение.
@return [EN] Bytes read (1 on success, 0 on failure). [RU] Прочитанные байты (1 при успехе, 0 при ошибке).
====================
*/
int idFile::ReadBool( bool &value ) {
	unsigned char c;
	int result = ReadUnsignedChar( c );
	value = c ? true : false;
	return result;
}

/*
 =================
 idFile::ReadString
 =================
 */
/*
====================
[EN] idFile::ReadString: reads a length-prefixed string written by WriteString().
     First ReadInt(len) reads the byte count (its return value is not checked in the
     original), then, if len >= 0, the string is filled with len spaces and len raw
     bytes are read into its buffer. Returns the number of string bytes read.
     The string is not given a NUL-terminated C pointer here; idStr keeps its own
     terminator. If the file is corrupt, a huge len can be requested - the original
     trusts the stored length.
[RU] idFile::ReadString: читает строку с префиксом длины, записанную WriteString().
     Сначала ReadInt(len) читает число байт (результат в оригинале не проверяется),
     затем при len >= 0 строка заполняется len пробелами и в её буфер читаются len сырых
     байт. Возвращает число прочитанных байт строки.
     C-указатель с NUL здесь не выдаётся; idStr хранит свой терминатор. При повреждённом
     файле len может оказаться огромным — оригинал доверяет сохранённой длине.
@param string [EN] Output: idStr that receives the characters. [RU] Выход: idStr, получающая символы.
@return [EN] Number of string bytes read (0 on failure). [RU] Число прочитанных байт строки (0 при ошибке).
====================
*/
int idFile::ReadString( idStr &string ) {
	int len;
	int result = 0;
	
	ReadInt( len );
	if ( len >= 0 ) {
		string.Fill( ' ', len );
		result = Read( &string[ 0 ], len );
	}
	return result;
}

/*
 =================
 idFile::ReadVec2
 =================
 */
/*
====================
[EN] idFile::ReadVec2: reads the raw bytes of a idVec2 (%d floats) and converts every float
     component from little-endian to host order with LittleRevBytes(&value, sizeof(float), count).
     Returns the result of Read() (bytes read).
[RU] idFile::ReadVec2: читает сырые байты idVec2 (несколько float) и переводит каждую
     компоненту из little-endian в порядок машины через LittleRevBytes(&value, sizeof(float), count).
     Возвращает результат Read() (число прочитанных байт).
@param vec [EN] Output: the vector read. [RU] Выход: прочитанная вектор.
@return [EN] Bytes read (sizeof on success, 0 on failure). [RU] Прочитанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::ReadVec2( idVec2 &vec ) {
	int result = Read( &vec, sizeof( vec ) );
	LittleRevBytes( &vec, sizeof(float), sizeof(vec)/sizeof(float) );
	return result;
}

/*
 =================
 idFile::ReadVec3
 =================
 */
/*
====================
[EN] idFile::ReadVec3: reads the raw bytes of a idVec3 (%d floats) and converts every float
     component from little-endian to host order with LittleRevBytes(&value, sizeof(float), count).
     Returns the result of Read() (bytes read).
[RU] idFile::ReadVec3: читает сырые байты idVec3 (несколько float) и переводит каждую
     компоненту из little-endian в порядок машины через LittleRevBytes(&value, sizeof(float), count).
     Возвращает результат Read() (число прочитанных байт).
@param vec [EN] Output: the vector read. [RU] Выход: прочитанная вектор.
@return [EN] Bytes read (sizeof on success, 0 on failure). [RU] Прочитанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::ReadVec3( idVec3 &vec ) {
	int result = Read( &vec, sizeof( vec ) );
	LittleRevBytes( &vec, sizeof(float), sizeof(vec)/sizeof(float) );
	return result;
}

/*
 =================
 idFile::ReadVec4
 =================
 */
/*
====================
[EN] idFile::ReadVec4: reads the raw bytes of a idVec4 (%d floats) and converts every float
     component from little-endian to host order with LittleRevBytes(&value, sizeof(float), count).
     Returns the result of Read() (bytes read).
[RU] idFile::ReadVec4: читает сырые байты idVec4 (несколько float) и переводит каждую
     компоненту из little-endian в порядок машины через LittleRevBytes(&value, sizeof(float), count).
     Возвращает результат Read() (число прочитанных байт).
@param vec [EN] Output: the vector read. [RU] Выход: прочитанная вектор.
@return [EN] Bytes read (sizeof on success, 0 on failure). [RU] Прочитанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::ReadVec4( idVec4 &vec ) {
	int result = Read( &vec, sizeof( vec ) );
	LittleRevBytes( &vec, sizeof(float), sizeof(vec)/sizeof(float) );
	return result;
}

/*
 =================
 idFile::ReadVec6
 =================
 */
/*
====================
[EN] idFile::ReadVec6: reads the raw bytes of a idVec6 (%d floats) and converts every float
     component from little-endian to host order with LittleRevBytes(&value, sizeof(float), count).
     Returns the result of Read() (bytes read).
[RU] idFile::ReadVec6: читает сырые байты idVec6 (несколько float) и переводит каждую
     компоненту из little-endian в порядок машины через LittleRevBytes(&value, sizeof(float), count).
     Возвращает результат Read() (число прочитанных байт).
@param vec [EN] Output: the vector read. [RU] Выход: прочитанная вектор.
@return [EN] Bytes read (sizeof on success, 0 on failure). [RU] Прочитанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::ReadVec6( idVec6 &vec ) {
	int result = Read( &vec, sizeof( vec ) );
	LittleRevBytes( &vec, sizeof(float), sizeof(vec)/sizeof(float) );
	return result;
}

/*
 =================
 idFile::ReadMat3
 =================
 */
/*
====================
[EN] idFile::ReadMat3: reads the raw bytes of a idMat3 (%d floats) and converts every float
     component from little-endian to host order with LittleRevBytes(&value, sizeof(float), count).
     Returns the result of Read() (bytes read).
[RU] idFile::ReadMat3: читает сырые байты idMat3 (несколько float) и переводит каждую
     компоненту из little-endian в порядок машины через LittleRevBytes(&value, sizeof(float), count).
     Возвращает результат Read() (число прочитанных байт).
@param mat [EN] Output: the matrix read. [RU] Выход: прочитанная матрица.
@return [EN] Bytes read (sizeof on success, 0 on failure). [RU] Прочитанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::ReadMat3( idMat3 &mat ) {
	int result = Read( &mat, sizeof( mat ) );
	LittleRevBytes( &mat, sizeof(float), sizeof(mat)/sizeof(float) );
	return result;
}

/*
 =================
 idFile::WriteInt
 =================
 */
/*
====================
[EN] idFile::WriteInt: converts the value to little-endian with LittleLong(value),
     stores it in a temporary v and writes sizeof(v) bytes with Write().
[RU] idFile::WriteInt: переводит значение в little-endian через LittleLong(value),
     сохраняет во временную v и пишет sizeof(v) байт через Write().
@param value [EN] Value to write. [RU] Записываемое значение.
@return [EN] Bytes written (sizeof on success; 0 if the file is not writable). [RU] Записанные байты (sizeof при успехе; 0, если файл не для записи).
====================
*/
int idFile::WriteInt( const int value ) {
	int v = LittleLong(value);
	return Write( &v, sizeof( v ) );
}

/*
 =================
 idFile::WriteUnsignedInt
 =================
 */
/*
====================
[EN] idFile::WriteUnsignedInt: converts the value to little-endian with LittleLong(value),
     stores it in a temporary v and writes sizeof(v) bytes with Write().
[RU] idFile::WriteUnsignedInt: переводит значение в little-endian через LittleLong(value),
     сохраняет во временную v и пишет sizeof(v) байт через Write().
@param value [EN] Value to write. [RU] Записываемое значение.
@return [EN] Bytes written (sizeof on success; 0 if the file is not writable). [RU] Записанные байты (sizeof при успехе; 0, если файл не для записи).
====================
*/
int idFile::WriteUnsignedInt( const unsigned int value ) {
	unsigned int v = LittleLong(value);
	return Write( &v, sizeof( v ) );
}

/*
 =================
 idFile::WriteShort
 =================
 */
/*
====================
[EN] idFile::WriteShort: converts the value to little-endian with LittleShort(value),
     stores it in a temporary v and writes sizeof(v) bytes with Write().
[RU] idFile::WriteShort: переводит значение в little-endian через LittleShort(value),
     сохраняет во временную v и пишет sizeof(v) байт через Write().
@param value [EN] Value to write. [RU] Записываемое значение.
@return [EN] Bytes written (sizeof on success; 0 if the file is not writable). [RU] Записанные байты (sizeof при успехе; 0, если файл не для записи).
====================
*/
int idFile::WriteShort( const short value ) {
	short v = LittleShort(value);
	return Write( &v, sizeof( v ) );
}

/*
 =================
 idFile::WriteUnsignedShort
 =================
 */
/*
====================
[EN] idFile::WriteUnsignedShort: converts the value to little-endian with LittleShort(value),
     stores it in a temporary v and writes sizeof(v) bytes with Write().
[RU] idFile::WriteUnsignedShort: переводит значение в little-endian через LittleShort(value),
     сохраняет во временную v и пишет sizeof(v) байт через Write().
@param value [EN] Value to write. [RU] Записываемое значение.
@return [EN] Bytes written (sizeof on success; 0 if the file is not writable). [RU] Записанные байты (sizeof при успехе; 0, если файл не для записи).
====================
*/
int idFile::WriteUnsignedShort( const unsigned short value ) {
	unsigned short v = LittleShort(value);
	return Write( &v, sizeof( v ) );
}

/*
 =================
 idFile::WriteChar
 =================
 */
/*
====================
[EN] idFile::WriteChar: writes one signed byte as is (no byte swapping needed).
[RU] idFile::WriteChar: пишет один знаковый байт как есть (перестановка не нужна).
@param value [EN] Byte value to write. [RU] Записываемый байт.
@return [EN] Bytes written (1 on success, 0 on failure). [RU] Записанные байты (1 при успехе, 0 при ошибке).
====================
*/
int idFile::WriteChar( const char value ) {
	return Write( &value, sizeof( value ) );
}

/*
 =================
 idFile::WriteUnsignedChar
 =================
 */
/*
====================
[EN] idFile::WriteUnsignedChar: writes one unsigned byte as is.
[RU] idFile::WriteUnsignedChar: пишет один беззнаковый байт как есть.
@param value [EN] Byte value to write. [RU] Записываемый байт.
@return [EN] Bytes written (1 on success, 0 on failure). [RU] Записанные байты (1 при успехе, 0 при ошибке).
====================
*/
int idFile::WriteUnsignedChar( const unsigned char value ) {
	return Write( &value, sizeof( value ) );
}

/*
 =================
 idFile::WriteFloat
 =================
 */
/*
====================
[EN] idFile::WriteFloat: converts the float to little-endian (LittleFloat), stores it
     in v and writes 4 bytes.
[RU] idFile::WriteFloat: переводит float в little-endian (LittleFloat), сохраняет в v
     и пишет 4 байта.
@param value [EN] Float value to write. [RU] Записываемое дробное значение.
@return [EN] Bytes written (4 on success, 0 on failure). [RU] Записанные байты (4 при успехе, 0 при ошибке).
====================
*/
int idFile::WriteFloat( const float value ) {
	float v = LittleFloat(value);
	return Write( &v, sizeof( v ) );
}

/*
 =================
 idFile::WriteBool
 =================
 */
/*
====================
[EN] idFile::WriteBool: stores the bool as one byte (1 for true, 0 for false) by
     casting to unsigned char and calling WriteUnsignedChar().
[RU] idFile::WriteBool: сохраняет bool одним байтом (1 для true, 0 для false), приводя
     к unsigned char и вызывая WriteUnsignedChar().
@param value [EN] Boolean to write. [RU] Записываемое логическое значение.
@return [EN] Bytes written (1 on success, 0 on failure). [RU] Записанные байты (1 при успехе, 0 при ошибке).
====================
*/
int idFile::WriteBool( const bool value ) {
	unsigned char c = value;
	return WriteUnsignedChar( c );
}

/*
 =================
 idFile::WriteString
 =================
 */
/*
====================
[EN] idFile::WriteString: writes a string as a 4-byte length (WriteInt, return value
     ignored) followed by the raw characters without a terminating NUL. Returns only
     the number of text bytes written by the second Write() call, not counting the
     length prefix. This is the exact counterpart of ReadString().
[RU] idFile::WriteString: пишет строку как 4-байтовую длину (WriteInt, результат
     игнорируется) и следом сырые символы без завершающего NUL. Возвращает только число
     байт текста, записанных вторым вызовом Write(), без учёта префикса длины. Это точная
     пара к ReadString().
@param value [EN] Null-terminated string to write. [RU] Строка для записи, завершённая нулём.
@return [EN] Number of character bytes written (0 on failure). [RU] Число записанных байт символов (0 при ошибке).
====================
*/
int idFile::WriteString( const char *value ) {
	int len;
	
	len = strlen( value );
	WriteInt( len );
    return Write( value, len );
}

/*
 =================
 idFile::WriteVec2
 =================
 */
/*
====================
[EN] idFile::WriteVec2: copies the idVec2 into a local v, converts each float component
     to little-endian with LittleRevBytes, then writes the raw bytes with Write().
     The caller's object is not modified.
[RU] idFile::WriteVec2: копирует idVec2 в локальную v, переводит каждую компоненту float
     в little-endian через LittleRevBytes и пишет сырые байты через Write().
     Объект вызывающего не изменяется.
@param vec [EN] Vector to write. [RU] Записываемый вектор.
@return [EN] Bytes written (sizeof on success, 0 on failure). [RU] Записанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::WriteVec2( const idVec2 &vec ) {
	idVec2 v = vec;
	LittleRevBytes( &v, sizeof(float), sizeof(v)/sizeof(float) );
	return Write( &v, sizeof( v ) );
}

/*
 =================
 idFile::WriteVec3
 =================
 */
/*
====================
[EN] idFile::WriteVec3: copies the idVec3 into a local v, converts each float component
     to little-endian with LittleRevBytes, then writes the raw bytes with Write().
     The caller's object is not modified.
[RU] idFile::WriteVec3: копирует idVec3 в локальную v, переводит каждую компоненту float
     в little-endian через LittleRevBytes и пишет сырые байты через Write().
     Объект вызывающего не изменяется.
@param vec [EN] Vector to write. [RU] Записываемый вектор.
@return [EN] Bytes written (sizeof on success, 0 on failure). [RU] Записанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::WriteVec3( const idVec3 &vec ) {
	idVec3 v = vec;
	LittleRevBytes( &v, sizeof(float), sizeof(v)/sizeof(float) );
	return Write( &v, sizeof( v ) );
}

/*
 =================
 idFile::WriteVec4
 =================
 */
/*
====================
[EN] idFile::WriteVec4: copies the idVec4 into a local v, converts each float component
     to little-endian with LittleRevBytes, then writes the raw bytes with Write().
     The caller's object is not modified.
[RU] idFile::WriteVec4: копирует idVec4 в локальную v, переводит каждую компоненту float
     в little-endian через LittleRevBytes и пишет сырые байты через Write().
     Объект вызывающего не изменяется.
@param vec [EN] Vector to write. [RU] Записываемый вектор.
@return [EN] Bytes written (sizeof on success, 0 on failure). [RU] Записанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::WriteVec4( const idVec4 &vec ) {
	idVec4 v = vec;
	LittleRevBytes( &v, sizeof(float), sizeof(v)/sizeof(float) );
	return Write( &v, sizeof( v ) );
}

/*
 =================
 idFile::WriteVec6
 =================
 */
/*
====================
[EN] idFile::WriteVec6: copies the idVec6 into a local v, converts each float component
     to little-endian with LittleRevBytes, then writes the raw bytes with Write().
     The caller's object is not modified.
[RU] idFile::WriteVec6: копирует idVec6 в локальную v, переводит каждую компоненту float
     в little-endian через LittleRevBytes и пишет сырые байты через Write().
     Объект вызывающего не изменяется.
@param vec [EN] Vector to write. [RU] Записываемый вектор.
@return [EN] Bytes written (sizeof on success, 0 on failure). [RU] Записанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::WriteVec6( const idVec6 &vec ) {
	idVec6 v = vec;
	LittleRevBytes( &v, sizeof(float), sizeof(v)/sizeof(float) );
	return Write( &v, sizeof( v ) );
}

/*
 =================
 idFile::WriteMat3
 =================
 */
/*
====================
[EN] idFile::WriteMat3: copies the idMat3 into a local v, converts each float component
     to little-endian with LittleRevBytes, then writes the raw bytes with Write().
     The caller's object is not modified.
[RU] idFile::WriteMat3: копирует idMat3 в локальную v, переводит каждую компоненту float
     в little-endian через LittleRevBytes и пишет сырые байты через Write().
     Объект вызывающего не изменяется.
@param mat [EN] Matrix to write. [RU] Записываемый матрица.
@return [EN] Bytes written (sizeof on success, 0 on failure). [RU] Записанные байты (sizeof при успехе, 0 при ошибке).
====================
*/
int idFile::WriteMat3( const idMat3 &mat ) {
	idMat3 v = mat;
	LittleRevBytes(&v, sizeof(float), sizeof(v)/sizeof(float) );
	return Write( &v, sizeof( v ) );
}

/*
=================================================================================

idFile_Memory

=================================================================================
*/


/*
=================
idFile_Memory::idFile_Memory
=================
*/
/*
====================
[EN] idFile_Memory: creates an empty unnamed writable memory file.
     name = "*unknown*", maxSize = 0 (no limit), fileSize = 0, allocated = 0,
     granularity = 16384 bytes (initial growth step), mode = 1 << FS_WRITE (write-only),
     filePtr/curPtr = NULL (the buffer is allocated on the first Write).
[RU] idFile_Memory: создаёт пустой безымянный записываемый файл в памяти.
     name = "*unknown*", maxSize = 0 (без предела), fileSize = 0, allocated = 0,
     granularity = 16384 байта (начальный шаг роста), mode = 1 << FS_WRITE (только запись),
     filePtr/curPtr = NULL (буфер выделяется при первом Write).
====================
*/
idFile_Memory::idFile_Memory( void ) {
	name = "*unknown*";
	maxSize = 0;
	fileSize = 0;
	allocated = 0;
	granularity = 16384;

	mode = ( 1 << FS_WRITE );
	filePtr = NULL;
	curPtr = NULL;
}

/*
=================
idFile_Memory::idFile_Memory
=================
*/
/*
====================
[EN] idFile_Memory: same as the default constructor, but with the given diagnostic name.
[RU] idFile_Memory: то же, что конструктор по умолчанию, но с заданным именем для диагностики.
@param name [EN] File name reported by GetName(). [RU] Имя файла, возвращаемое GetName().
====================
*/
idFile_Memory::idFile_Memory( const char *name ) {
	this->name = name;
	maxSize = 0;
	fileSize = 0;
	allocated = 0;
	granularity = 16384;

	mode = ( 1 << FS_WRITE );
	filePtr = NULL;
	curPtr = NULL;
}

/*
=================
idFile_Memory::idFile_Memory
=================
*/
/*
====================
[EN] idFile_Memory: writable view over a caller-owned buffer.
     fileSize starts at 0 (nothing written yet), maxSize = length (writes that do not
     fit are rejected), allocated = length and the buffer is the caller's `data`, so
     the destructor will not free it (maxSize != 0). mode = write-only.
[RU] idFile_Memory: записываемое представление поверх буфера вызывающего.
     fileSize начинается с 0 (ещё ничего не записано), maxSize = length (запись, не
     помещающаяся в буфер, отклоняется), allocated = length, а буфер — это `data`
     вызывающего, поэтому деструктор его не освобождает (maxSize != 0). mode — только запись.
@param name [EN] Diagnostic file name. [RU] Имя файла для диагностики.
@param data [EN] Caller-owned writable buffer. [RU] Изменяемый буфер вызывающего.
@param length [EN] Capacity of the buffer in bytes. [RU] Ёмкость буфера в байтах.
====================
*/
idFile_Memory::idFile_Memory( const char *name, char *data, int length ) {
	this->name = name;
	maxSize = length;
	fileSize = 0;
	allocated = length;
	granularity = 16384;

	mode = ( 1 << FS_WRITE );
	filePtr = data;
	curPtr = data;
}

/*
=================
idFile_Memory::idFile_Memory
=================
*/
/*
====================
[EN] idFile_Memory: read-only view over a caller-owned const buffer (no copy is made).
     mode = read-only, fileSize = length, allocated = 0 and maxSize = 0, so the
     destructor does not free the caller's memory. The const cast is only a formality:
     the file can never be written (mode has no write bit).
[RU] idFile_Memory: представление только для чтения поверх const-буфера вызывающего
     (копирования нет). mode — только чтение, fileSize = length, allocated = 0,
     maxSize = 0, поэтому деструктор не освобождает память вызывающего. const_cast —
     формальность: запись в такой файл невозможна (в mode нет бита записи).
@param name [EN] Diagnostic file name. [RU] Имя файла для диагностики.
@param data [EN] Data to expose for reading. [RU] Данные для чтения.
@param length [EN] Number of readable bytes. [RU] Число доступных для чтения байт.
====================
*/
idFile_Memory::idFile_Memory( const char *name, const char *data, int length ) {
	this->name = name;
	maxSize = 0;
	fileSize = length;
	allocated = 0;
	granularity = 16384;

	mode = ( 1 << FS_READ );
	filePtr = const_cast<char *>(data);
	curPtr = const_cast<char *>(data);
}

/*
=================
idFile_Memory::~idFile_Memory
=================
*/
/*
====================
[EN] idFile_Memory: destructor. Frees the buffer only if it was allocated internally
     (filePtr != NULL, allocated > 0) and is not a fixed-size caller buffer (maxSize == 0).
     So files created empty/with a name free their grown buffer, while read-only views
     and caller-buffer views leave the caller's memory alone.
[RU] idFile_Memory: деструктор. Освобождает буфер, только если он выделен самим файлом
     (filePtr != NULL, allocated > 0) и не является буфером вызывающего (maxSize == 0).
     Поэтому пустые/именованные файлы освобождают свой выросший буфер, а read-only
     представления и представления над буфером вызывающего его не трогают.
====================
*/
idFile_Memory::~idFile_Memory( void ) {
	if ( filePtr && allocated > 0 && maxSize == 0 ) {
		Mem_Free( filePtr );
	}
}

/*
=================
idFile_Memory::Read
=================
*/
/*
====================
[EN] idFile_Memory::Read: copies up to len bytes from curPtr into buffer.
     If the file is not opened for reading (bit 1 << FS_READ is not set in mode),
     FatalError is called. If fewer than len bytes remain before the end, len is
     reduced to the remaining count. Returns the number of bytes copied.
[RU] idFile_Memory::Read: копирует до len байт из curPtr в buffer.
     Если файл не открыт для чтения (в mode нет бита 1 << FS_READ), вызывается
     FatalError. Если до конца осталось меньше len байт, len уменьшается до остатка.
     Возвращает число скопированных байт.
@param buffer [EN] Destination buffer. [RU] Буфер назначения.
@param len [EN] Maximum bytes to read. [RU] Сколько байт максимум прочитать.
@return [EN] Bytes actually copied (0 at end of file). [RU] Реально скопированные байты (0 в конце файла).
====================
*/
int idFile_Memory::Read( void *buffer, int len ) {

	if ( !( mode & ( 1 << FS_READ ) ) ) {
		common->FatalError( "idFile_Memory::Read: %s not opened in read mode", name.c_str() );
		return 0;
	}

	if ( curPtr + len > filePtr + fileSize ) {
		len = filePtr + fileSize - curPtr;
	}
	memcpy( buffer, curPtr, len );
	curPtr += len;
	return len;
}

/*
=================
idFile_Memory::Write
=================
*/
/*
====================
[EN] idFile_Memory::Write: writes len bytes at curPtr. If the buffer is full
     (checked as curPtr + len + 1 > filePtr + allocated, the +1 is space for the
     terminating NUL):
       - a file with maxSize != 0 (fixed caller buffer) reports an error and returns 0;
       - a growing file allocates extra = granularity * (1 + need / granularity) bytes,
         copies the old data, updates the curPtr offset, frees the old buffer.
     Then the bytes are copied, curPtr and fileSize grow by len, and a NUL is written
     after the data. Returns len. Original behavior: writes go to curPtr, while
     fileSize is always incremented by len (the class is meant for append-style use).
[RU] idFile_Memory::Write: пишет len байт в curPtr. Если буфер заполнен
     (проверка curPtr + len + 1 > filePtr + allocated; +1 — место для завершающего NUL):
       - файл с maxSize != 0 (фиксированный буфер вызывающего) сообщает об ошибке и возвращает 0;
       - растущий файл выделяет extra = granularity * (1 + need / granularity) байт,
         копирует старые данные, сохраняет смещение curPtr, освобождает старый буфер.
     Затем байты копируются, curPtr и fileSize растут на len, после данных пишется NUL.
     Возвращает len. Особенность оригинала: запись идёт в curPtr, а fileSize всегда
     увеличивается на len (класс рассчитан на запись в конец).
@param buffer [EN] Source data. [RU] Исходные данные.
@param len [EN] Bytes to write. [RU] Сколько байт записать.
@return [EN] len on success, 0 on error. [RU] len при успехе, 0 при ошибке.
====================
*/
int idFile_Memory::Write( const void *buffer, int len ) {

	if ( !( mode & ( 1 << FS_WRITE ) ) ) {
		common->FatalError( "idFile_Memory::Write: %s not opened in write mode", name.c_str() );
		return 0;
	}

	// [EN] alloc: how many extra bytes are needed besides the already allocated capacity (plus 1 for NUL).
	// [RU] alloc: сколько дополнительных байт нужно сверх выделенной ёмкости (плюс 1 под NUL).
	int alloc = curPtr + len + 1 - filePtr - allocated; // need room for len+1
	if ( alloc > 0 ) {
		if ( maxSize != 0 ) {
			common->Error( "idFile_Memory::Write: exceeded maximum size %d", maxSize );
			return 0;
		}
		// [EN] extra: round the needed growth up to a whole number of granularity steps.
		// [RU] extra: округляем нужный прирост вверх до целого числа шагов granularity.
		int extra = granularity * ( 1 + alloc / granularity );
		char *newPtr = (char *) Mem_Alloc( allocated + extra );
		if ( allocated ) {
			memcpy( newPtr, filePtr, allocated );
		}
		allocated += extra;
		curPtr = newPtr + ( curPtr - filePtr );		
		if ( filePtr ) {
			Mem_Free( filePtr );
		}
		filePtr = newPtr;
	}
	memcpy( curPtr, buffer, len );
	curPtr += len;
	fileSize += len;
	filePtr[ fileSize ] = 0; // len + 1
	return len;
}

/*
=================
idFile_Memory::Length
=================
*/
/*
====================
[EN] idFile_Memory::Length: returns the logical size of the memory data in bytes.
[RU] idFile_Memory::Length: возвращает логический размер данных в памяти в байтах.
@return [EN] fileSize. [RU] fileSize.
====================
*/
int idFile_Memory::Length( void ) {
	return fileSize;
}

/*
=================
idFile_Memory::Timestamp
=================
*/
/*
====================
[EN] idFile_Memory::Timestamp: memory files have no modification time, always 0.
[RU] idFile_Memory::Timestamp: у файла в памяти нет времени изменения, всегда 0.
@return [EN] 0. [RU] 0.
====================
*/
ID_TIME_T idFile_Memory::Timestamp( void ) {
	return 0;
}

/*
=================
idFile_Memory::Tell
=================
*/
/*
====================
[EN] idFile_Memory::Tell: returns the current position as the difference between
     curPtr (read/write pointer) and filePtr (start of the buffer), in bytes.
[RU] idFile_Memory::Tell: возвращает текущую позицию как разницу между curPtr
     (указатель чтения/записи) и filePtr (начало буфера) в байтах.
@return [EN] Current offset in bytes. [RU] Текущее смещение в байтах.
====================
*/
int idFile_Memory::Tell( void ) {
	return ( curPtr - filePtr );
}

/*
=================
idFile_Memory::ForceFlush
=================
*/
/*
====================
[EN] idFile_Memory::ForceFlush: nothing to flush - the data is already in memory.
[RU] idFile_Memory::ForceFlush: сбрасывать нечего — данные уже в памяти.
====================
*/
void idFile_Memory::ForceFlush( void ) {
}

/*
=================
idFile_Memory::Flush
=================
*/
/*
====================
[EN] idFile_Memory::Flush: nothing to flush - the data is already in memory.
[RU] idFile_Memory::Flush: сбрасывать нечего — данные уже в памяти.
====================
*/
void idFile_Memory::Flush( void ) {
}

/*
=================
idFile_Memory::Seek

  returns zero on success and -1 on failure
=================
*/
/*
====================
[EN] idFile_Memory::Seek: moves curPtr and returns 0 on success, -1 on failure.
       FS_SEEK_CUR - curPtr += offset;
       FS_SEEK_SET - curPtr = filePtr + offset (absolute position);
       FS_SEEK_END - curPtr = filePtr + fileSize - offset. Original convention: the
                     offset is measured BACKWARDS from the end (0 = end of file,
                     positive = a few bytes before the end); note that this differs
                     from stdio fseek(SEEK_END), which idFile_Permanent uses.
     Any other origin is a FatalError. If the resulting position falls before the
     start or after the end, curPtr is clamped to that border and -1 is returned.
[RU] idFile_Memory::Seek: перемещает curPtr и возвращает 0 при успехе, -1 при ошибке.
       FS_SEEK_CUR — curPtr += offset;
       FS_SEEK_SET — curPtr = filePtr + offset (абсолютная позиция);
       FS_SEEK_END — curPtr = filePtr + fileSize - offset. Соглашение оригинала: offset
                     отсчитывается НАЗАД от конца (0 — конец файла, положительное —
                     на несколько байт раньше конца); это отличается от stdio
                     fseek(SEEK_END), который использует idFile_Permanent.
     Другой origin — FatalError. Если позиция выходит за начало или конец, curPtr
     прижимается к границе и возвращается -1.
@param offset [EN] Offset in bytes (meaning depends on origin). [RU] Смещение в байтах (смысл зависит от origin).
@param origin [EN] FS_SEEK_CUR, FS_SEEK_END or FS_SEEK_SET. [RU] FS_SEEK_CUR, FS_SEEK_END или FS_SEEK_SET.
@return [EN] 0 on success, -1 on failure. [RU] 0 при успехе, -1 при ошибке.
====================
*/
int idFile_Memory::Seek( long offset, fsOrigin_t origin ) {

	switch( origin ) {
		case FS_SEEK_CUR: {
			curPtr += offset;
			break;
		}
			// [EN] Original quirk: offset is subtracted from the end, i.e. positive offset moves backwards.
			// [RU] Особенность оригинала: offset вычитается из конца, т. е. положительный сдвиг идёт назад.
		case FS_SEEK_END: {
			curPtr = filePtr + fileSize - offset;
			break;
		}
		case FS_SEEK_SET: {
			curPtr = filePtr + offset;
			break;
		}
		default: {
			common->FatalError( "idFile_Memory::Seek: bad origin for %s\n", name.c_str() );
			return -1;
		}
	}
	if ( curPtr < filePtr ) {
		curPtr = filePtr;
		return -1;
	}
	if ( curPtr > filePtr + fileSize ) {
		curPtr = filePtr + fileSize;
		return -1;
	}
	return 0;
}

/*
=================
idFile_Memory::MakeReadOnly
=================
*/
/*
====================
[EN] idFile_Memory::MakeReadOnly: switches the file to read-only mode (mode = 1 << FS_READ)
     and rewinds it to the beginning so the written data can be read from the start.
[RU] idFile_Memory::MakeReadOnly: переводит файл в режим только для чтения (mode = 1 << FS_READ)
     и перематывает в начало, чтобы записанные данные можно было читать с начала.
====================
*/
void idFile_Memory::MakeReadOnly( void ) {
	mode = ( 1 << FS_READ );
	Rewind();
}

/*
=================
idFile_Memory::Clear
=================
*/
/*
====================
[EN] idFile_Memory::Clear: empties the file (fileSize = 0) and resets granularity to 16384.
     With freeMemory == true the buffer is freed and pointers are nulled; with false
     the allocation is kept for reuse and only curPtr is moved back to the start.
[RU] idFile_Memory::Clear: очищает файл (fileSize = 0) и сбрасывает granularity в 16384.
     При freeMemory == true буфер освобождается, указатели обнуляются; при false
     выделенная память сохраняется для повторного использования, а curPtr возвращается
     в начало.
@param freeMemory [EN] True to free the buffer, false to keep it allocated. [RU] true — освободить буфер, false — оставить выделенным.
====================
*/
void idFile_Memory::Clear( bool freeMemory ) {
	fileSize = 0;
	granularity = 16384;
	if ( freeMemory ) {
		allocated = 0;
		Mem_Free( filePtr );
		filePtr = NULL;
		curPtr = NULL;
	} else {
		curPtr = filePtr;
	}
}

/*
=================
idFile_Memory::SetData
=================
*/
/*
====================
[EN] idFile_Memory::SetData: makes this object a read-only view over external data
     without copying it: maxSize = 0, fileSize = length, allocated = 0, granularity
     is reset, mode = read-only and both pointers point at `data`. The destructor will
     not free the external memory because allocated == 0.
[RU] idFile_Memory::SetData: превращает объект в read-only представление над внешними
     данными без копирования: maxSize = 0, fileSize = length, allocated = 0, granularity
     сбрасывается, mode — только чтение, оба указателя смотрят на `data`. Деструктор не
     освободит внешнюю память, потому что allocated == 0.
@param data [EN] External data buffer (must outlive this object). [RU] Внешний буфер данных (должен жить дольше объекта).
@param length [EN] Number of bytes in data. [RU] Число байт в data.
====================
*/
void idFile_Memory::SetData( const char *data, int length ) {
	maxSize = 0;
	fileSize = length;
	allocated = 0;
	granularity = 16384;

	mode = ( 1 << FS_READ );
	filePtr = const_cast<char *>(data);
	curPtr = const_cast<char *>(data);
}


/*
=================================================================================

idFile_BitMsg

=================================================================================
*/

/*
=================
idFile_BitMsg::idFile_BitMsg
=================
*/
/*
====================
[EN] idFile_BitMsg: creates a writable file view over a network bit message.
     name = "*unknown*", mode = 1 << FS_WRITE, msg = &msg (the message is not copied).
[RU] idFile_BitMsg: создаёт записываемое файловое представление поверх сетевого
     битового сообщения. name = "*unknown*", mode = 1 << FS_WRITE, msg = &msg
     (сообщение не копируется).
@param msg [EN] Message to write into. [RU] Сообщение, в которое идёт запись.
====================
*/
idFile_BitMsg::idFile_BitMsg( idBitMsg &msg ) {
	name = "*unknown*";
	mode = ( 1 << FS_WRITE );
	this->msg = &msg;
}

/*
=================
idFile_BitMsg::idFile_BitMsg
=================
*/
/*
====================
[EN] idFile_BitMsg: creates a read-only file view over a const bit message.
     mode = 1 << FS_READ; const_cast is used only to store the pointer in the same field.
[RU] idFile_BitMsg: создаёт файловое представление только для чтения поверх const-сообщения.
     mode = 1 << FS_READ; const_cast нужен лишь чтобы положить указатель в то же поле.
@param msg [EN] Message to read from. [RU] Сообщение, из которого идёт чтение.
====================
*/
idFile_BitMsg::idFile_BitMsg( const idBitMsg &msg ) {
	name = "*unknown*";
	mode = ( 1 << FS_READ );
	this->msg = const_cast<idBitMsg *>(&msg);
}

/*
=================
idFile_BitMsg::~idFile_BitMsg
=================
*/
/*
====================
[EN] idFile_BitMsg: destructor. Does nothing: the wrapped idBitMsg belongs to the caller.
[RU] idFile_BitMsg: деструктор. Ничего не делает: обёрнутое idBitMsg принадлежит вызывающему.
====================
*/
idFile_BitMsg::~idFile_BitMsg( void ) {
}

/*
=================
idFile_BitMsg::Read
=================
*/
/*
====================
[EN] idFile_BitMsg::Read: if the file is not in read mode, FatalError; otherwise
     reads len bytes from the message with idBitMsg::ReadData() and returns how many
     bytes were actually available.
[RU] idFile_BitMsg::Read: если файл не в режиме чтения — FatalError; иначе читает len
     байт из сообщения через idBitMsg::ReadData() и возвращает, сколько байт реально было.
@param buffer [EN] Destination buffer. [RU] Буфер назначения.
@param len [EN] Bytes requested. [RU] Сколько байт запрошено.
@return [EN] Bytes read as returned by ReadData. [RU] Прочитанные байты (результат ReadData).
====================
*/
int idFile_BitMsg::Read( void *buffer, int len ) {

	if ( !( mode & ( 1 << FS_READ ) ) ) {
		common->FatalError( "idFile_BitMsg::Read: %s not opened in read mode", name.c_str() );
		return 0;
	}

	return msg->ReadData( buffer, len );
}

/*
=================
idFile_BitMsg::Write
=================
*/
/*
====================
[EN] idFile_BitMsg::Write: if the file is not in write mode, FatalError (the message
     text in the original mistakenly says "idFile_Memory::Write"). Otherwise writes len
     bytes into the message with idBitMsg::WriteData() and returns len. Notice that
     WriteData() return value is ignored, so a message overflow is not detected here.
[RU] idFile_BitMsg::Write: если файл не в режиме записи — FatalError (в тексте сообщения
     оригинала по ошибке написано "idFile_Memory::Write"). Иначе пишет len байт в сообщение
     через idBitMsg::WriteData() и возвращает len. Результат WriteData() игнорируется,
     поэтому переполнение сообщения здесь не обнаруживается.
@param buffer [EN] Source data. [RU] Исходные данные.
@param len [EN] Bytes to write. [RU] Сколько байт записать.
@return [EN] len. [RU] len.
====================
*/
int idFile_BitMsg::Write( const void *buffer, int len ) {

	if ( !( mode & ( 1 << FS_WRITE ) ) ) {
		common->FatalError( "idFile_Memory::Write: %s not opened in write mode", name.c_str() );
		return 0;
	}

	msg->WriteData( buffer, len );
	return len;
}

/*
=================
idFile_BitMsg::Length
=================
*/
/*
====================
[EN] idFile_BitMsg::Length: returns the current size of the wrapped message
     (bytes written or bytes received, as idBitMsg::GetSize reports).
[RU] idFile_BitMsg::Length: возвращает текущий размер обёрнутого сообщения
     (сколько байт записано или получено — как сообщает idBitMsg::GetSize).
@return [EN] Message size in bytes. [RU] Размер сообщения в байтах.
====================
*/
int idFile_BitMsg::Length( void ) {
	return msg->GetSize();
}

/*
=================
idFile_BitMsg::Timestamp
=================
*/
ID_TIME_T idFile_BitMsg::Timestamp( void ) {
	return 0;
}

/*
=================
idFile_BitMsg::Tell
=================
*/
/*
====================
[EN] idFile_BitMsg::Tell: intended to return GetReadCount() in read mode and
     GetSize() otherwise. Original quirk: the condition is `mode & FS_READ`, but
     FS_READ == 0 and mode is a bitmask (1 << FS_READ == 1), so `mode & 0` is always
     0 and the function always returns GetSize(). Kept as in the original source.
[RU] idFile_BitMsg::Tell: задумано возвращать GetReadCount() в режиме чтения и
     GetSize() иначе. Особенность оригинала: условие `mode & FS_READ`, но FS_READ == 0,
     а mode — битовая маска (1 << FS_READ == 1), поэтому `mode & 0` всегда 0, и функция
     всегда возвращает GetSize(). Оставлено как в оригинальном исходнике.
@return [EN] Message size in bytes. [RU] Размер сообщения в байтах.
====================
*/
int idFile_BitMsg::Tell( void ) {
	if ( mode & FS_READ ) {
		return msg->GetReadCount();
	} else {
		return msg->GetSize();
	}
}

/*
=================
idFile_BitMsg::ForceFlush
=================
*/
/*
====================
[EN] idFile_BitMsg::ForceFlush: nothing to flush for an in-memory message.
[RU] idFile_BitMsg::ForceFlush: для сообщения в памяти сбрасывать нечего.
====================
*/
void idFile_BitMsg::ForceFlush( void ) {
}

/*
=================
idFile_BitMsg::Flush
=================
*/
/*
====================
[EN] idFile_BitMsg::Flush: nothing to flush for an in-memory message.
[RU] idFile_BitMsg::Flush: для сообщения в памяти сбрасывать нечего.
====================
*/
void idFile_BitMsg::Flush( void ) {
}

/*
=================
idFile_BitMsg::Seek

  returns zero on success and -1 on failure
=================
*/
/*
====================
[EN] idFile_BitMsg::Seek: seeking is not supported for bit messages; always -1.
[RU] idFile_BitMsg::Seek: перемещение по битовому сообщению не поддерживается; всегда -1.
@param offset [EN] Unused. [RU] Не используется.
@param origin [EN] Unused. [RU] Не используется.
@return [EN] -1. [RU] -1.
====================
*/
int idFile_BitMsg::Seek( long offset, fsOrigin_t origin ) {
	return -1;
}


/*
=================================================================================

idFile_Permanent

=================================================================================
*/

/*
=================
idFile_Permanent::idFile_Permanent
=================
*/
/*
====================
[EN] idFile_Permanent: creates an unopened disk file object. name = "invalid",
     o = NULL, mode = 0 (no access yet), fileSize = 0, handleSync = false. The file
     system sets the real fields when it opens the file.
[RU] idFile_Permanent: создаёт ещё не открытый объект файла на диске. name = "invalid",
     o = NULL, mode = 0 (доступа пока нет), fileSize = 0, handleSync = false. Настоящие
     поля заполняет файловая система при открытии файла.
====================
*/
idFile_Permanent::idFile_Permanent( void ) {
	name = "invalid";
	o = NULL;
	mode = 0;
	fileSize = 0;
	handleSync = false;
}

/*
=================
idFile_Permanent::~idFile_Permanent
=================
*/
/*
====================
[EN] idFile_Permanent: destructor. Closes the stdio handle if it is open.
[RU] idFile_Permanent: деструктор. Закрывает handle stdio, если файл открыт.
====================
*/
idFile_Permanent::~idFile_Permanent( void ) {
	if ( o ) {
		fclose( o );
	}
}

/*
=================
idFile_Permanent::Read

Properly handles partial reads
=================
*/
/*
====================
[EN] idFile_Permanent::Read: reads len bytes from the OS file, handling partial reads.
     FatalError if the object is not in read mode; returns 0 if the handle is NULL.
     The loop keeps calling fread() until all bytes are read. A zero-byte read is
     retried once (the original comment: CD drives on Windows sometimes return 0),
     and if it repeats the function returns how many bytes were read so far.
     Every byte read is reported to fileSystem->AddToReadCount() for statistics.
     Returns len on full success or the partial count at end of file/error.
[RU] idFile_Permanent::Read: читает len байт из файла ОС, корректно обрабатывая частичное
     чтение. FatalError, если объект не в режиме чтения; 0, если handle == NULL.
     Цикл вызывает fread(), пока не будут прочитаны все байты. Нулевое чтение повторяется
     один раз (в оригинальном комментарии: CD-приводы Windows иногда возвращают 0),
     а если повторилось — функция возвращает, сколько уже прочитано.
     Каждый прочитанный байт учитывается в fileSystem->AddToReadCount() для статистики.
     Возвращает len при полном успехе или частичное число в конце файла/при ошибке.
@param buffer [EN] Destination buffer. [RU] Буфер назначения.
@param len [EN] Bytes requested. [RU] Сколько байт запрошено.
@return [EN] Bytes read (len, partial count, or 0). [RU] Прочитанные байты (len, частичное число или 0).
====================
*/
int idFile_Permanent::Read( void *buffer, int len ) {
	int		block, remaining;
	int		read;
	byte *	buf;
	int		tries;

	if ( !(mode & ( 1 << FS_READ ) ) ) {
		common->FatalError( "idFile_Permanent::Read: %s not opened in read mode", name.c_str() );
		return 0;
	}

	if ( !o ) {
		return 0;
	}

	buf = (byte *)buffer;

	remaining = len;
	tries = 0;
	while( remaining ) {
		block = remaining;
		read = fread( buf, 1, block, o );
		// [EN] read == 0: first time retry once (CD quirk), second time return the partial count.
		// [RU] read == 0: первый раз повторяем (особенность CD), второй — возвращаем частичное число.
		if ( read == 0 ) {
			// we might have been trying to read from a CD, which
			// sometimes returns a 0 read on windows
			if ( !tries ) {
				tries = 1;
			}
			else {
				fileSystem->AddToReadCount( len - remaining );
				return len-remaining;
			}
		}

		// [EN] Original check: fread() returns an unsigned count, so -1 is never produced in practice.
		// [RU] Проверка из оригинала: fread() возвращает беззнаковое число, поэтому -1 на практике не бывает.
		if ( read == -1 ) {
			common->FatalError( "idFile_Permanent::Read: -1 bytes read from %s", name.c_str() );
		}

		remaining -= read;
		buf += read;
	}
	fileSystem->AddToReadCount( len );
	return len;
}

/*
=================
idFile_Permanent::Write

Properly handles partial writes
=================
*/
/*
====================
[EN] idFile_Permanent::Write: writes len bytes to the OS file, handling partial writes.
     FatalError if not in write mode; returns 0 if the handle is NULL. The loop calls
     fwrite() until everything is written. A zero-byte write is retried once and then
     reported with a message and return 0; a "-1" result is reported too (fwrite
     actually returns an unsigned count, kept from the original). fileSize is increased
     by every chunk written. If handleSync is set, fflush() is called after the write so
     the data reaches the disk immediately.
[RU] idFile_Permanent::Write: пишет len байт в файл ОС, корректно обрабатывая частичную
     запись. FatalError, если не в режиме записи; 0, если handle == NULL. Цикл вызывает
     fwrite(), пока всё не запишется. Нулевая запись повторяется один раз, затем выдаётся
     сообщение и возврат 0; результат "-1" тоже обрабатывается (fwrite на самом деле
     возвращает беззнаковое число — проверка осталась из оригинала). fileSize растёт на
     каждый записанный кусок. При handleSync вызывается fflush(), чтобы данные сразу
     дошли до диска.
@param buffer [EN] Source data. [RU] Исходные данные.
@param len [EN] Bytes to write. [RU] Сколько байт записать.
@return [EN] len on success, 0 on error. [RU] len при успехе, 0 при ошибке.
====================
*/
int idFile_Permanent::Write( const void *buffer, int len ) {
	int		block, remaining;
	int		written;
	byte *	buf;
	int		tries;

	if ( !( mode & ( 1 << FS_WRITE ) ) ) {
		common->FatalError( "idFile_Permanent::Write: %s not opened in write mode", name.c_str() );
		return 0;
	}

	if ( !o ) {
		return 0;
	}

	buf = (byte *)buffer;

	remaining = len;
	tries = 0;
	while( remaining ) {
		block = remaining;
		written = fwrite( buf, 1, block, o );
		if ( written == 0 ) {
			if ( !tries ) {
				tries = 1;
			}
			else {
				common->Printf( "idFile_Permanent::Write: 0 bytes written to %s\n", name.c_str() );
				return 0;
			}
		}

		if ( written == -1 ) {
			common->Printf( "idFile_Permanent::Write: -1 bytes written to %s\n", name.c_str() );
			return 0;
		}

		remaining -= written;
		buf += written;
		fileSize += written;
	}
	// [EN] handleSync (set by the file system for config/save files): flush after every write.
	// [RU] handleSync (ставит файловая система для конфигов/сохранений): сброс после каждой записи.
	if ( handleSync ) {
		fflush( o );
	}
	return len;
}

/*
=================
idFile_Permanent::ForceFlush
=================
*/
/*
====================
[EN] idFile_Permanent::ForceFlush: disables stdio buffering for this stream with
     setvbuf(o, NULL, _IONBF, 0), so every subsequent write goes straight to the OS.
[RU] idFile_Permanent::ForceFlush: отключает буферизацию stdio для этого потока через
     setvbuf(o, NULL, _IONBF, 0), поэтому каждая последующая запись идёт сразу в ОС.
====================
*/
void idFile_Permanent::ForceFlush( void ) {
	setvbuf( o, NULL, _IONBF, 0 );
}

/*
=================
idFile_Permanent::Flush
=================
*/
/*
====================
[EN] idFile_Permanent::Flush: flushes stdio buffers of the file with fflush(o).
[RU] idFile_Permanent::Flush: сбрасывает буферы stdio файла через fflush(o).
====================
*/
void idFile_Permanent::Flush( void ) {
	fflush( o );
}

/*
=================
idFile_Permanent::Tell
=================
*/
/*
====================
[EN] idFile_Permanent::Tell: returns the current OS file position with ftell(o).
[RU] idFile_Permanent::Tell: возвращает текущую позицию файла ОС через ftell(o).
@return [EN] Position in bytes, or -1 on error. [RU] Позиция в байтах или -1 при ошибке.
====================
*/
int idFile_Permanent::Tell( void ) {
	return ftell( o );
}

/*
================
idFile_Permanent::Length
================
*/
/*
====================
[EN] idFile_Permanent::Length: returns the cached file size (fileSize), which the
     file system determined when the file was opened.
[RU] idFile_Permanent::Length: возвращает кэшированный размер файла (fileSize),
     который файловая система определила при открытии файла.
@return [EN] Size in bytes. [RU] Размер в байтах.
====================
*/
int idFile_Permanent::Length( void ) {
	return fileSize;
}

/*
================
idFile_Permanent::Timestamp
================
*/
/*
====================
[EN] idFile_Permanent::Timestamp: asks the OS for the modification time of the
     opened file via Sys_FileTimeStamp(o).
[RU] idFile_Permanent::Timestamp: запрашивает у ОС время изменения открытого файла
     через Sys_FileTimeStamp(o).
@return [EN] Modification timestamp. [RU] Метка времени изменения.
====================
*/
ID_TIME_T idFile_Permanent::Timestamp( void ) {
	return Sys_FileTimeStamp( o );
}

/*
=================
idFile_Permanent::Seek

  returns zero on success and -1 on failure
=================
*/
/*
====================
[EN] idFile_Permanent::Seek: translates fsOrigin_t into the stdio constants
     (FS_SEEK_CUR -> SEEK_CUR, FS_SEEK_END -> SEEK_END, FS_SEEK_SET -> SEEK_SET) and
     calls fseek(). An unknown origin triggers FatalError and defaults to SEEK_CUR.
     Note: unlike idFile_Memory, FS_SEEK_END here follows stdio rules (positive offset
     moves past the end). Returns 0 on success, non-zero on failure (fseek result).
[RU] idFile_Permanent::Seek: переводит fsOrigin_t в константы stdio
     (FS_SEEK_CUR -> SEEK_CUR, FS_SEEK_END -> SEEK_END, FS_SEEK_SET -> SEEK_SET) и
     вызывает fseek(). Неизвестный origin вызывает FatalError и подменяется на SEEK_CUR.
     Важно: в отличие от idFile_Memory, FS_SEEK_END здесь подчиняется правилам stdio
     (положительный сдвиг уходит за конец файла). Возвращает 0 при успехе, не ноль при ошибке (результат fseek).
@param offset [EN] Offset in bytes. [RU] Смещение в байтах.
@param origin [EN] FS_SEEK_CUR, FS_SEEK_END or FS_SEEK_SET. [RU] FS_SEEK_CUR, FS_SEEK_END или FS_SEEK_SET.
@return [EN] 0 on success, non-zero on failure. [RU] 0 при успехе, не ноль при ошибке.
====================
*/
int idFile_Permanent::Seek( long offset, fsOrigin_t origin ) {
	int _origin;

	switch( origin ) {
		case FS_SEEK_CUR: {
			_origin = SEEK_CUR;
			break;
		}
		case FS_SEEK_END: {
			_origin = SEEK_END;
			break;
		}
		case FS_SEEK_SET: {
			_origin = SEEK_SET;
			break;
		}
		default: {
			_origin = SEEK_CUR;
			common->FatalError( "idFile_Permanent::Seek: bad origin for %s\n", name.c_str() );
			break;
		}
	}

	return fseek( o, offset, _origin );
}


/*
=================================================================================

idFile_InZip

=================================================================================
*/

/*
=================
idFile_InZip::idFile_InZip
=================
*/
/*
====================
[EN] idFile_InZip: creates an empty archive file object. name = "invalid",
     zipFilePos = 0, fileSize = 0, and the void *z pointer is zeroed with memset
     (z later points to an Unzip::fileInfo_t copy). The file system fills these fields
     when it finds the entry inside a .pk4 archive.
[RU] idFile_InZip: создаёт пустой объект файла из архива. name = "invalid",
     zipFilePos = 0, fileSize = 0, указатель void *z обнуляется через memset
     (позже z указывает на копию Unzip::fileInfo_t). Файловая система заполняет эти поля,
     когда находит запись внутри архива .pk4.
====================
*/
idFile_InZip::idFile_InZip( void ) {
	name = "invalid";
	zipFilePos = 0;
	fileSize = 0;
	memset( &z, 0, sizeof( z ) );
}

/*
=================
idFile_InZip::~idFile_InZip
=================
*/
/*
====================
[EN] idFile_InZip: destructor. Closes the current entry inside the archive (unzCloseCurrentFile)
     and then closes the archive handle (unzClose). Both belong to this file object,
     created by the file system when the zipped file was opened.
[RU] idFile_InZip: деструктор. Закрывает текущую запись в архиве (unzCloseCurrentFile),
     затем закрывает handle архива (unzClose). Оба принадлежат этому объекту и были
     созданы файловой системой при открытии файла из архива.
====================
*/
idFile_InZip::~idFile_InZip( void ) {
	unzCloseCurrentFile( z );
	unzClose( z );
}

/*
=================
idFile_InZip::Read

Properly handles partial reads
=================
*/
/*
====================
[EN] idFile_InZip::Read: reads up to len uncompressed bytes from the current zip
     entry via unzReadCurrentFile(), adds the count to the global read statistics
     and returns it. The unzip layer supports partial reads by itself.
[RU] idFile_InZip::Read: читает до len распакованных байт текущей записи zip через
     unzReadCurrentFile(), добавляет количество в глобальную статистику чтения и
     возвращает его. Слой unzip сам корректно обрабатывает частичное чтение.
@param buffer [EN] Destination buffer. [RU] Буфер назначения.
@param len [EN] Bytes requested. [RU] Сколько байт запрошено.
@return [EN] Bytes read (0 at the end of the entry). [RU] Прочитанные байты (0 в конце записи).
====================
*/
int idFile_InZip::Read( void *buffer, int len ) {
	int l = unzReadCurrentFile( z, buffer, len );
	fileSystem->AddToReadCount( l );
	return l;
}

/*
=================
idFile_InZip::Write
=================
*/
/*
====================
[EN] idFile_InZip::Write: writing into a pk4 archive is impossible: FatalError.
[RU] idFile_InZip::Write: запись в архив pk4 невозможна: FatalError.
@param buffer [EN] Unused. [RU] Не используется.
@param len [EN] Unused. [RU] Не используется.
@return [EN] Never returns. [RU] Не возвращает управление.
====================
*/
int idFile_InZip::Write( const void *buffer, int len ) {
	common->FatalError( "idFile_InZip::Write: cannot write to the zipped file %s", name.c_str() );
	return 0;
}

/*
=================
idFile_InZip::ForceFlush
=================
*/
/*
====================
[EN] idFile_InZip::ForceFlush: flushing a zipped file is impossible: FatalError.
[RU] idFile_InZip::ForceFlush: сброс буферов для файла из архива невозможен: FatalError.
====================
*/
void idFile_InZip::ForceFlush( void ) {
	common->FatalError( "idFile_InZip::ForceFlush: cannot flush the zipped file %s", name.c_str() );
}

/*
=================
idFile_InZip::Flush
=================
*/
/*
====================
[EN] idFile_InZip::Flush: flushing a zipped file is impossible: FatalError.
[RU] idFile_InZip::Flush: сброс буферов для файла из архива невозможен: FatalError.
====================
*/
void idFile_InZip::Flush( void ) {
	common->FatalError( "idFile_InZip::Flush: cannot flush the zipped file %s", name.c_str() );
}

/*
=================
idFile_InZip::Tell
=================
*/
/*
====================
[EN] idFile_InZip::Tell: returns the current read offset inside the uncompressed
     entry via unztell(z).
[RU] idFile_InZip::Tell: возвращает текущее смещение чтения внутри распакованной
     записи через unztell(z).
@return [EN] Offset in uncompressed bytes. [RU] Смещение в распакованных байтах.
====================
*/
int idFile_InZip::Tell( void ) {
	return unztell( z );
}

/*
================
idFile_InZip::Length
================
*/
/*
====================
[EN] idFile_InZip::Length: returns the uncompressed size of the entry (cached in
     fileSize by the file system when the zip file was opened).
[RU] idFile_InZip::Length: возвращает размер записи после распаковки (кэшируется в
     fileSize файловой системой при открытии файла из архива).
@return [EN] Uncompressed size in bytes. [RU] Размер после распаковки в байтах.
====================
*/
int idFile_InZip::Length( void ) {
	return fileSize;
}

/*
================
idFile_InZip::Timestamp
================
*/
/*
====================
[EN] idFile_InZip::Timestamp: zip entries have no timestamp exposed here; always 0.
[RU] idFile_InZip::Timestamp: метка времени записи zip здесь не отдаётся; всегда 0.
@return [EN] 0. [RU] 0.
====================
*/
ID_TIME_T idFile_InZip::Timestamp( void ) {
	return 0;
}

/*
=================
idFile_InZip::Seek

  returns zero on success and -1 on failure
=================
*/
// [EN] ZIP_SEEK_BUF_SIZE: size of the temporary read buffer (1 << 15 = 32768 bytes)
//      used to skip forward inside a zip entry during Seek.
// [RU] ZIP_SEEK_BUF_SIZE: размер временного буфера чтения (1 << 15 = 32768 байт)
//      для пропуска вперёд внутри записи zip при Seek.
#define ZIP_SEEK_BUF_SIZE	(1<<15)

/*
====================
[EN] idFile_InZip::Seek: imitates seeking inside a compressed entry by reopening it
     and reading forward. Because zip data is compressed, the archive cannot jump
     backwards directly; only moving forward from the start/current position works.
       FS_SEEK_END: offset = fileSize - offset (offset counts backwards from the end),
                    then falls through to FS_SEEK_SET;
       FS_SEEK_SET: repositions the unzip reader at this entry and reopens it from the
                    beginning; offset <= 0 succeeds immediately (start of file),
                    otherwise falls through to skip `offset` bytes;
       FS_SEEK_CUR: reads and discards `offset` bytes from the CURRENT position using
                    a stack buffer allocated with _alloca16(ZIP_SEEK_BUF_SIZE); every
                    full chunk must be read completely, the tail is read with one more
                    call and the result is compared with offset.
     Returns 0 on success and -1 on failure (bad origin, unexpected end of data, or a
     negative target).
[RU] idFile_InZip::Seek: имитирует перемещение внутри сжатой записи: заново открывает
     её и читает вперёд. Так как данные zip сжаты, прыгнуть назад напрямую нельзя;
     работает только движение вперёд от начала/текущей позиции.
       FS_SEEK_END: offset = fileSize - offset (offset отсчитывается назад от конца),
                    затем проваливается в FS_SEEK_SET;
       FS_SEEK_SET: ставит читалку unzip на эту запись и открывает её с начала;
                    при offset <= 0 успех сразу (начало файла), иначе проваливается
                    в пропуск `offset` байт;
       FS_SEEK_CUR: читает и выбрасывает `offset` байт с ТЕКУЩЕЙ позиции, используя
                    стековый буфер _alloca16(ZIP_SEEK_BUF_SIZE); каждый полный кусок
                    должен прочитаться целиком, хвост читается ещё одним вызовом,
                    и результат сравнивается с offset.
     Возвращает 0 при успехе и -1 при ошибке (неверный origin, неожиданный конец
     данных или отрицательная цель).
@param offset [EN] Number of bytes to move, meaning depends on origin. [RU] Сколько байт пройти, смысл зависит от origin.
@param origin [EN] FS_SEEK_CUR, FS_SEEK_END or FS_SEEK_SET. [RU] FS_SEEK_CUR, FS_SEEK_END или FS_SEEK_SET.
@return [EN] 0 on success, -1 on failure. [RU] 0 при успехе, -1 при ошибке.
====================
*/
int idFile_InZip::Seek( long offset, fsOrigin_t origin ) {
	int res, i;
	char *buf;

	switch( origin ) {
		// [EN] No break here: FS_SEEK_END converts to an absolute offset and falls through into FS_SEEK_SET.
		// [RU] Здесь нет break: FS_SEEK_END превращается в абсолютное смещение и проваливается в FS_SEEK_SET.
		case FS_SEEK_END: {
			offset = fileSize - offset;
		}
		// [EN] Reopen the entry from its start; after this the reader is positioned at offset 0.
		// [RU] Заново открываем запись с начала; после этого читалка стоит на смещении 0.
		case FS_SEEK_SET: {
			// set the file position in the zip file (also sets the current file info)
			unzSetCurrentFileInfoPosition( z, zipFilePos );
			unzOpenCurrentFile( z );
			if ( offset <= 0 ) {
				return 0;
			}
		}
		// [EN] FS_SEEK_CUR (and the fall-through from SET): discard `offset` bytes by reading them.
		// [RU] FS_SEEK_CUR (и провал из SET): пропускаем `offset` байт, вычитывая их.
		case FS_SEEK_CUR: {
			buf = (char *) _alloca16( ZIP_SEEK_BUF_SIZE );
			for ( i = 0; i < ( offset - ZIP_SEEK_BUF_SIZE ); i += ZIP_SEEK_BUF_SIZE ) {
				res = unzReadCurrentFile( z, buf, ZIP_SEEK_BUF_SIZE );
				if ( res < ZIP_SEEK_BUF_SIZE ) {
					return -1;
				}
			}
			res = i + unzReadCurrentFile( z, buf, offset - i );
			return ( res == offset ) ? 0 : -1;
		}
		default: {
			common->FatalError( "idFile_InZip::Seek: bad origin for %s\n", name.c_str() );
			break;
		}
	}
	return -1;
}
