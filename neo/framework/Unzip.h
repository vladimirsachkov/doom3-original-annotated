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

#ifndef __UNZIP_H__
#define __UNZIP_H__

/*
===============================================================================

	[EN] File overview: the public API of the bundled unzip library (minizip-like
	     code in Unzip.cpp, adapted by id Software). It reads standard ZIP archives;
	     in Doom 3 every .pk4 file is a ZIP archive, so this is the layer that lets
	     the game open files packed inside base/*.pk4 and mod archives.
	[RU] Обзор файла: публичный API встроенной библиотеки распаковки (код в духе
	     minizip в Unzip.cpp, адаптированный id Software). Читает стандартные
	     ZIP-архивы; в Doom 3 каждый .pk4 — это ZIP-архив, поэтому именно этот слой
	     позволяет игре открывать файлы, упакованные в base/*.pk4 и архивы модов.

	[EN] Typical usage (see FileSystem.cpp and File.cpp):
	       1. unzOpen(path) opens a .pk4 archive and returns an unzFile handle;
	       2. unzGoToFirstFile / unzGoToNextFile / unzLocateFile pick an entry
	          (the "current file") inside the archive;
	       3. unzGetCurrentFileInfo reads the entry's name, sizes, CRC and date;
	       4. unzOpenCurrentFile prepares decompression, unzReadCurrentFile reads
	          uncompressed bytes chunk by chunk, unztell reports the position;
	       5. unzCloseCurrentFile checks the CRC and finishes the entry;
	       6. unzClose closes the archive.
	     Errors are returned as negative UNZ_* codes; unzReadCurrentFile returns the
	     number of bytes copied, 0 at end of file, and a negative code on error.
	[RU] Типичное использование (см. FileSystem.cpp и File.cpp):
	       1. unzOpen(path) открывает архив .pk4 и возвращает handle unzFile;
	       2. unzGoToFirstFile / unzGoToNextFile / unzLocateFile выбирают запись
	          (текущий файл) внутри архива;
	       3. unzGetCurrentFileInfo читает имя записи, размеры, CRC и дату;
	       4. unzOpenCurrentFile готовит распаковку, unzReadCurrentFile читает
	          распакованные байты порциями, unztell сообщает позицию;
	       5. unzCloseCurrentFile проверяет CRC и завершает запись;
	       6. unzClose закрывает архив.
	     Ошибки возвращаются отрицательными кодами UNZ_*; unzReadCurrentFile возвращает
	     число скопированных байт, 0 в конце файла и отрицательный код при ошибке.

	[EN] Note: this is third-party code kept close to its original form (hence the
	     C-style structs and the "unsigned char" wording of the old comments).
	[RU] Примечание: это сторонний код, сохранённый близко к оригиналу (отсюда
	     структуры в стиле C и формулировки «unsigned char» в старых комментариях).

===============================================================================
*/


// [EN] unzFile: opaque handle of an opened ZIP archive. Normally void*, but with
//      STRICTUNZIP / STRICTZIPUNZIP it becomes a distinct pointer type so the compiler
//      does not allow mixing it with other void* pointers.
// [RU] unzFile: непрозрачный handle открытого ZIP-архива. Обычно void*, но при
//      STRICTUNZIP / STRICTZIPUNZIP это отдельный тип указателя, чтобы компилятор не
//      позволял путать его с другими void*.
#if defined(STRICTUNZIP) || defined(STRICTZIPUNZIP)
/* like the STRICT of WIN32, we define a pointer that cannot be converted
    from (void*) without cast */
typedef struct TagunzFile__ { int unused; } unzFile__; 
typedef unzFile__ *unzFile;
#else
typedef void* unzFile;
#endif

/* tm_unz contain date/time info */
/*
====================
[EN] tm_unz: broken-down date and time of a ZIP entry (DOS date/time fields of the
     archive, UTC/local as stored in the zip).
[RU] tm_unz: разобранные дата и время записи ZIP (поля даты/времени DOS из архива,
     как они хранятся в zip).
@param tm_sec [EN] Seconds 0..59. [RU] Секунды 0..59.
@param tm_min [EN] Minutes 0..59. [RU] Минуты 0..59.
@param tm_hour [EN] Hours 0..23. [RU] Часы 0..23.
@param tm_mday [EN] Day of month 1..31. [RU] День месяца 1..31.
@param tm_mon [EN] Month since January 0..11 (0 = January!). [RU] Месяц с января 0..11 (0 = январь!).
@param tm_year [EN] Year (stored as full year in this port, see Unzip.cpp). [RU] Год (в этом порте хранится полный год, см. Unzip.cpp).
====================
*/
typedef struct tm_unz_s 
{
	unsigned int tm_sec;            /* seconds after the minute - [0,59] */
	unsigned int tm_min;            /* minutes after the hour - [0,59] */
	unsigned int tm_hour;           /* hours since midnight - [0,23] */
	unsigned int tm_mday;           /* day of the month - [1,31] */
	unsigned int tm_mon;            /* months since January - [0,11] */
	unsigned int tm_year;           /* years - [1980..2044] */
} tm_unz;

/* unz_global_info structure contain global data about the ZIPfile
   These data comes from the end of central dir */
/*
====================
[EN] unz_global_info: archive-wide information taken from the ZIP end-of-central-directory
     record.
[RU] unz_global_info: общая информация об архиве из записи конца центрального
     каталога ZIP.
@param number_entry [EN] Total number of entries (files and folders) in the archive. [RU] Общее число записей (файлов и папок) в архиве.
@param size_comment [EN] Length in bytes of the archive's global comment. [RU] Длина общего комментария архива в байтах.
====================
*/
typedef struct unz_global_info_s
{
	unsigned long number_entry;         /* total number of entries in the central dir on this disk */
	unsigned long size_comment;         /* size of the global comment of the zipfile */
} unz_global_info;


/* unz_file_info contain information about a file in the zipfile */
/*
====================
[EN] unz_file_info: metadata of one entry in the ZIP central directory (name, sizes,
     CRC, compression method, date, attributes).
[RU] unz_file_info: метаданные одной записи в центральном каталоге ZIP (имя, размеры,
     CRC, метод сжатия, дата, атрибуты).
@param version [EN] Version of the tool that created the entry. [RU] Версия программы, создавшей запись.
@param version_needed [EN] Minimum ZIP version needed to extract. [RU] Минимальная версия ZIP для распаковки.
@param flag [EN] General purpose bit flags (bit 0 = encrypted, bit 3 = data descriptor, bit 11 = UTF-8 names). [RU] Общие битовые флаги (бит 0 — шифрование, бит 3 — data descriptor, бит 11 — имена UTF-8).
@param compression_method [EN] 0 = stored without compression, 8 = deflate. [RU] 0 — без сжатия, 8 — deflate.
@param dosDate [EN] Last modification date/time in DOS packed format. [RU] Дата/время изменения в упакованном формате DOS.
@param crc [EN] CRC-32 of the uncompressed data. [RU] CRC-32 распакованных данных.
@param compressed_size [EN] Size of the data as stored in the archive, in bytes. [RU] Размер данных в архиве в байтах.
@param uncompressed_size [EN] Size of the data after decompression, in bytes. [RU] Размер данных после распаковки в байтах.
@param size_filename [EN] Length of the entry's file name. [RU] Длина имени файла записи.
@param size_file_extra [EN] Length of the extra field. [RU] Длина дополнительного поля.
@param size_file_comment [EN] Length of the per-file comment. [RU] Длина комментария к файлу.
@param disk_num_start [EN] Number of the disk where the entry starts (multi-volume archives). [RU] Номер диска, где начинается запись (многотомные архивы).
@param internal_fa [EN] Internal file attributes. [RU] Внутренние атрибуты файла.
@param external_fa [EN] External file attributes (OS-specific). [RU] Внешние атрибуты файла (зависят от ОС).
@param tmu_date [EN] Broken-down modification date/time (see tm_unz). [RU] Разобранные дата/время изменения (см. tm_unz).
====================
*/
typedef struct unz_file_info_s
{
    unsigned long version;              /* version made by                 2 unsigned chars */
    unsigned long version_needed;       /* version needed to extract       2 unsigned chars */
    unsigned long flag;                 /* general purpose bit flag        2 unsigned chars */
    unsigned long compression_method;   /* compression method              2 unsigned chars */
    unsigned long dosDate;              /* last mod file date in Dos fmt   4 unsigned chars */
    unsigned long crc;                  /* crc-32                          4 unsigned chars */
    unsigned long compressed_size;      /* compressed size                 4 unsigned chars */ 
    unsigned long uncompressed_size;    /* uncompressed size               4 unsigned chars */ 
    unsigned long size_filename;        /* filename length                 2 unsigned chars */
    unsigned long size_file_extra;      /* extra field length              2 unsigned chars */
    unsigned long size_file_comment;    /* file comment length             2 unsigned chars */

    unsigned long disk_num_start;       /* disk number start               2 unsigned chars */
    unsigned long internal_fa;          /* internal file attributes        2 unsigned chars */
    unsigned long external_fa;          /* external file attributes        4 unsigned chars */

    tm_unz tmu_date;
} unz_file_info;

/* unz_file_info_interntal contain internal info about a file in zipfile*/
/*
====================
[EN] unz_file_info_internal: data not shown to the user - currently only the offset of
     this entry's local header in the archive. Used by File::idFile_InZip to remember
     where an entry lives (zipFilePos in idFile_InZip).
[RU] unz_file_info_internal: служебные данные — сейчас только смещение локального
     заголовка этой записи в архиве. Используется idFile_InZip, чтобы помнить, где
     лежит запись (zipFilePos в idFile_InZip).
@param offset_curfile [EN] Byte offset of the entry's local header from the archive start. [RU] Смещение в байтах локального заголовка записи от начала архива.
====================
*/
typedef struct unz_file_info_internal_s
{
    unsigned long offset_curfile;/* relative offset of static header 4 unsigned chars */
} unz_file_info_internal;

// [EN] alloc_func / free_func: custom memory allocation callbacks for zlib buffers
//      (opaque is the user pointer, items * size bytes to allocate/free).
// [RU] alloc_func / free_func: пользовательские функции выделения/освобождения памяти
//      для буферов zlib (opaque — пользовательский указатель, выделяется items * size байт).
typedef void* (*alloc_func) (void* opaque, unsigned int items, unsigned int size);
// [EN] free_func: releases memory allocated by alloc_func (address is the pointer to free).
// [RU] free_func: освобождает память, выделенную alloc_func (address — указатель для освобождения).
typedef void   (*free_func) (void* opaque, void* address);

struct internal_state;

/*
====================
[EN] z_stream: state of a zlib/deflate decompression stream (classic zlib struct).
     next_in/avail_in/total_in describe input compressed bytes, next_out/avail_out/total_out
     describe the output buffer, msg holds the last error text, state is zlib's private
     state, zalloc/zfree/opaque are the allocator callbacks. Used internally by the unzip
     reader; normal Doom 3 code does not touch it directly.
[RU] z_stream: состояние потока распаковки zlib/deflate (классическая структура zlib).
     next_in/avail_in/total_in описывают входные сжатые байты, next_out/avail_out/total_out —
     выходной буфер, msg хранит текст последней ошибки, state — внутреннее состояние zlib,
     zalloc/zfree/opaque — функции аллокатора. Используется внутри распаковщика; обычный
     код Doom 3 её напрямую не трогает.
====================
*/
typedef struct z_stream_s {
    unsigned char    *next_in;  /* next input unsigned char */
    unsigned int     avail_in;  /* number of unsigned chars available at next_in */
    unsigned long    total_in;  /* total nb of input unsigned chars read so */

    unsigned char    *next_out; /* next output unsigned char should be put there */
    unsigned int     avail_out; /* remaining free space at next_out */
    unsigned long    total_out; /* total nb of unsigned chars output so */

    char     *msg;      /* last error message, NULL if no error */
    struct internal_state *state; /* not visible by applications */

    alloc_func zalloc;  /* used to allocate the internal state */
    free_func  zfree;   /* used to free the internal state */
    unsigned char*     opaque;  /* private data object passed to zalloc and zfree */

    int     data_type;  /* best guess about the data type: ascii or binary */
    unsigned long   adler;      /* adler32 value of the uncompressed data */
    unsigned long   reserved;   /* reserved for future use */
} z_stream;

typedef z_stream *z_streamp;


/* file_in_zip_read_info_s contain internal information about a file in zipfile,
    when reading and decompress it */
/*
====================
[EN] file_in_zip_read_info_s (internal): decompression state of the entry currently
     being read: read buffer for compressed chunks, zlib stream, position in the archive,
     CRC accumulator, remaining compressed/uncompressed bytes, source FILE*, compression
     method and the offset before the zip data (for self-extracting archives).
[RU] file_in_zip_read_info_s (внутренняя): состояние распаковки записи, которую сейчас
     читают: буфер для сжатых кусков, поток zlib, позицию в архиве, накопитель CRC,
     остаток сжатых/распакованных байт, исходный FILE*, метод сжатия и смещение перед
     данными zip (для самораспаковывающихся архивов).
@param read_buffer [EN] Buffer for compressed data read from the archive. [RU] Буфер для сжатых данных из архива.
@param stream [EN] zlib inflate stream. [RU] Поток распаковки zlib.
@param pos_in_zipfile [EN] Current position in the archive file. [RU] Текущая позиция в файле архива.
@param stream_initialised [EN] Non-zero once the zlib stream was initialised. [RU] Ненулевое значение, когда поток zlib инициализирован.
@param offset_local_extrafield [EN] Offset of the local extra field. [RU] Смещение локального дополнительного поля.
@param size_local_extrafield [EN] Size of the local extra field. [RU] Размер локального дополнительного поля.
@param pos_local_extrafield [EN] Current read position inside the local extra field. [RU] Текущая позиция чтения локального дополнительного поля.
@param crc32 [EN] CRC-32 accumulated over decompressed bytes. [RU] CRC-32, накопленный по распакованным байтам.
@param crc32_wait [EN] CRC-32 stored in the archive that must be matched. [RU] CRC-32 из архива, с которым нужно совпасть.
@param rest_read_compressed [EN] Compressed bytes still to read. [RU] Сколько сжатых байт осталось прочитать.
@param rest_read_uncompressed [EN] Uncompressed bytes still to produce. [RU] Сколько распакованных байт осталось выдать.
@param file [EN] stdio stream of the archive. [RU] Поток stdio файла архива.
@param compression_method [EN] ZIP compression method (0 = stored, 8 = deflate). [RU] Метод сжатия ZIP (0 — без сжатия, 8 — deflate).
@param byte_before_the_zipfile [EN] Bytes before the zip data (non-zero for self-extracting archives). [RU] Байты перед данными zip (не ноль для самораспаковывающихся архивов).
====================
*/
typedef struct
{
	char  *read_buffer;         /* internal buffer for compressed data */
	z_stream stream;            /* zLib stream structure for inflate */

	unsigned long pos_in_zipfile;       /* position in unsigned char on the zipfile, for fseek*/
	unsigned long stream_initialised;   /* flag set if stream structure is initialised*/

	unsigned long offset_local_extrafield;/* offset of the static extra field */
	unsigned int  size_local_extrafield;/* size of the static extra field */
	unsigned long pos_local_extrafield;   /* position in the static extra field in read*/

	unsigned long crc32;                /* crc32 of all data uncompressed */
	unsigned long crc32_wait;           /* crc32 we must obtain after decompress all */
	unsigned long rest_read_compressed; /* number of unsigned char to be decompressed */
	unsigned long rest_read_uncompressed;/*number of unsigned char to be obtained after decomp*/
	FILE* file;                 /* io structore of the zipfile */
	unsigned long compression_method;   /* compression method (0==store) */
	unsigned long byte_before_the_zipfile;/* unsigned char before the zipfile, (>0 for sfx)*/
} file_in_zip_read_info_s;


/* unz_s contain internal information about the zipfile
*/
/*
====================
[EN] unz_s (internal): the opened archive handle behind unzFile. Holds the stdio FILE*,
     global info, current entry number and info, position in the central directory and
     the active decompression state (pfile_in_zip_read).
[RU] unz_s (внутренняя): handle открытого архива, скрытый за unzFile. Хранит stdio FILE*,
     общую информацию, номер и информацию текущей записи, позицию в центральном каталоге
     и состояние активной распаковки (pfile_in_zip_read).
@param file [EN] stdio stream of the archive. [RU] Поток stdio файла архива.
@param gi [EN] Global archive information (entry count, comment size). [RU] Общая информация об архиве (число записей, размер комментария).
@param byte_before_the_zipfile [EN] Bytes before zip data (self-extracting archives). [RU] Байты перед данными zip (самораспаковывающиеся архивы).
@param num_file [EN] Index of the current entry in the archive. [RU] Индекс текущей записи в архиве.
@param pos_in_central_dir [EN] Offset of the current entry inside the central directory. [RU] Смещение текущей записи внутри центрального каталога.
@param current_file_ok [EN] Non-zero if the current entry is usable. [RU] Не ноль, если текущая запись пригодна.
@param central_pos [EN] File offset where the central directory starts. [RU] Смещение в файле, где начинается центральный каталог.
@param size_central_dir [EN] Size of the central directory in bytes. [RU] Размер центрального каталога в байтах.
@param offset_central_dir [EN] Offset of the central directory relative to its disk start. [RU] Смещение центрального каталога относительно начала его диска.
@param cur_file_info [EN] Public info of the current entry. [RU] Публичная информация о текущей записи.
@param cur_file_info_internal [EN] Private info of the current entry (local header offset). [RU] Служебная информация о текущей записи (смещение локального заголовка).
@param pfile_in_zip_read [EN] Active decompression state or NULL. [RU] Состояние активной распаковки или NULL.
====================
*/
typedef struct
{
	FILE* file;                 /* io structore of the zipfile */
	unz_global_info gi;       /* public global information */
	unsigned long byte_before_the_zipfile;/* unsigned char before the zipfile, (>0 for sfx)*/
	unsigned long num_file;             /* number of the current file in the zipfile*/
	unsigned long pos_in_central_dir;   /* pos of the current file in the central dir*/
	unsigned long current_file_ok;      /* flag about the usability of the current file*/
	unsigned long central_pos;          /* position of the beginning of the central dir*/

	unsigned long size_central_dir;     /* size of the central directory  */
	unsigned long offset_central_dir;   /* offset of start of central directory with
								   respect to the starting disk number */

	unz_file_info cur_file_info; /* public info about the current file in zip*/
	unz_file_info_internal cur_file_info_internal; /* private info about it*/
    file_in_zip_read_info_s* pfile_in_zip_read; /* structure about the current
	                                    file if we are decompressing it */
} unz_s;

// [EN] UNZ_* result codes. UNZ_OK (0) means success; errors are negative.
//      UNZ_END_OF_LIST_OF_FILE (-100) - no more entries (end of central directory walk);
//      UNZ_ERRNO - error from stdio (see errno);
//      UNZ_EOF (0) - end of file for unzReadCurrentFile (same value as UNZ_OK, as in
//      original minizip - always check the context of use);
//      UNZ_PARAMERROR (-102) - NULL/invalid argument;
//      UNZ_BADZIPFILE (-103) - the file is not a valid zip;
//      UNZ_INTERNALERROR (-104) - internal zlib/unzip error;
//      UNZ_CRCERROR (-105) - CRC-32 mismatch (corrupted archive).
// [RU] Коды результата UNZ_*. UNZ_OK (0) — успех; ошибки отрицательные.
//      UNZ_END_OF_LIST_OF_FILE (-100) — записей больше нет (конец обхода каталога);
//      UNZ_ERRNO — ошибка stdio (см. errno);
//      UNZ_EOF (0) — конец файла для unzReadCurrentFile (то же значение, что UNZ_OK, как
//      в оригинальном minizip — всегда смотрите контекст использования);
//      UNZ_PARAMERROR (-102) — NULL/неверный аргумент;
//      UNZ_BADZIPFILE (-103) — файл не является корректным zip;
//      UNZ_INTERNALERROR (-104) — внутренняя ошибка zlib/unzip;
//      UNZ_CRCERROR (-105) — несовпадение CRC-32 (повреждённый архив).
#define UNZ_OK                                  (0)
#define UNZ_END_OF_LIST_OF_FILE (-100)
#define UNZ_ERRNO               (Z_ERRNO)
#define UNZ_EOF                 (0)
#define UNZ_PARAMERROR                  (-102)
#define UNZ_BADZIPFILE                  (-103)
#define UNZ_INTERNALERROR               (-104)
#define UNZ_CRCERROR                    (-105)

// [EN] Case sensitivity modes for name comparison:
//      UNZ_CASESENSITIVE (1) - names compared like strcmp (case matters);
//      UNZ_NOTCASESENSITIVE (2) - names compared case-insensitively (strcmpi);
//      UNZ_OSDEFAULTCASE (0) - choose per OS (case-sensitive on Unix, insensitive on Windows).
// [RU] Режимы учёта регистра при сравнении имён:
//      UNZ_CASESENSITIVE (1) — сравнение как strcmp (регистр важен);
//      UNZ_NOTCASESENSITIVE (2) — сравнение без учёта регистра (strcmpi);
//      UNZ_OSDEFAULTCASE (0) — по ОС (чувствительно на Unix, нечувствительно в Windows).
#define UNZ_CASESENSITIVE		1
#define UNZ_NOTCASESENSITIVE	2
#define UNZ_OSDEFAULTCASE		0

/*
====================
[EN] unzStringFileNameCompare: compares two entry names using the case sensitivity mode.
[RU] unzStringFileNameCompare: сравнивает два имени записей с учётом режима регистра.
@param fileName1 [EN] First name. [RU] Первое имя.
@param fileName2 [EN] Second name. [RU] Второе имя.
@param iCaseSensitivity [EN] UNZ_CASESENSITIVE, UNZ_NOTCASESENSITIVE or UNZ_OSDEFAULTCASE. [RU] UNZ_CASESENSITIVE, UNZ_NOTCASESENSITIVE или UNZ_OSDEFAULTCASE.
@return [EN] Negative, zero or positive (like strcmp). [RU] Отрицательное, ноль или положительное (как у strcmp).
====================
*/
extern int unzStringFileNameCompare (const char* fileName1, const char* fileName2, int iCaseSensitivity);

/*
   Compare two filename (fileName1,fileName2).
   If iCaseSenisivity = 1, comparision is case sensitivity (like strcmp)
   If iCaseSenisivity = 2, comparision is not case sensitivity (like strcmpi
								or strcasecmp)
   If iCaseSenisivity = 0, case sensitivity is defaut of your operating system
	(like 1 on Unix, 2 on Windows)
*/

/*
====================
[EN] unzOpen: opens a ZIP/.pk4 archive by OS path. Returns a handle or NULL when the
     file cannot be opened or is not a valid zip archive. The handle is used by all
     other unz* functions and must be released with unzClose().
[RU] unzOpen: открывает ZIP/.pk4-архив по пути ОС. Возвращает handle или NULL, если
     файл не открывается или не является корректным zip-архивом. Handle используется
     всеми остальными функциями unz* и должен быть освобождён через unzClose().
@param path [EN] Real file system path of the archive. [RU] Настоящий путь архива в файловой системе.
@return [EN] Archive handle or NULL. [RU] Handle архива или NULL.
====================
*/
extern unzFile unzOpen (const char *path);
/*
====================
[EN] unzReOpen: reopens the archive file at path using the metadata of an existing handle
     file (duplicates the handle so the same archive can be read independently). Used
     internally by FileSystem / parallel file readers. Returns NULL on failure.
[RU] unzReOpen: заново открывает файл архива по path, используя метаданные существующего
     handle file (создаёт копию handle, чтобы тот же архив можно было читать независимо).
     Используется внутри FileSystem и параллельных читателей. При ошибке возвращает NULL.
@param path [EN] Path of the archive file. [RU] Путь файла архива.
@param file [EN] Existing handle to copy archive metadata from. [RU] Существующий handle, из которого берутся метаданные архива.
@return [EN] New independent handle or NULL. [RU] Новый независимый handle или NULL.
====================
*/
extern unzFile unzReOpen (const char* path, unzFile file);

/*
  Open a Zip file. path contain the full pathname (by example,
     on a Windows NT computer "c:\\zlib\\zlib111.zip" or on an Unix computer
	 "zlib/zlib111.zip".
	 If the zipfile cannot be opened (file don't exist or in not valid), the
	   return value is NULL.
     Else, the return value is a unzFile Handle, usable with other function
	   of this unzip package.
*/

/*
====================
[EN] unzClose: closes the archive handle and its stdio FILE. Any entry opened with
     unzOpenCurrentFile must be closed first with unzCloseCurrentFile.
[RU] unzClose: закрывает handle архива и его stdio FILE. Любая запись, открытая через
     unzOpenCurrentFile, должна быть сначала закрыта через unzCloseCurrentFile.
@param file [EN] Archive handle. [RU] Handle архива.
@return [EN] UNZ_OK on success, negative error code otherwise. [RU] UNZ_OK при успехе, иначе отрицательный код ошибки.
====================
*/
extern int unzClose (unzFile file);

/*
  Close a ZipFile opened with unzipOpen.
  If there is files inside the .Zip opened with unzOpenCurrentFile (see later),
    these files MUST be closed with unzipCloseCurrentFile before call unzipClose.
  return UNZ_OK if there is no problem. */

/*
====================
[EN] unzGetGlobalInfo: fills *pglobal_info with archive-wide information (number of
     entries and comment size).
[RU] unzGetGlobalInfo: заполняет *pglobal_info общей информацией об архиве (число
     записей и размер комментария).
@param file [EN] Archive handle. [RU] Handle архива.
@param pglobal_info [EN] Output structure (no preparation needed). [RU] Выходная структура (готовить заранее не нужно).
@return [EN] UNZ_OK on success. [RU] UNZ_OK при успехе.
====================
*/
extern int unzGetGlobalInfo (unzFile file, unz_global_info *pglobal_info);

/*
  Write info about the ZipFile in the *pglobal_info structure.
  No preparation of the structure is needed
  return UNZ_OK if there is no problem. */


/*
====================
[EN] unzGetGlobalComment: copies the archive's global comment into szComment.
[RU] unzGetGlobalComment: копирует общий комментарий архива в szComment.
@param file [EN] Archive handle. [RU] Handle архива.
@param szComment [EN] Destination buffer. [RU] Буфер назначения.
@param uSizeBuf [EN] Size of the destination buffer in bytes. [RU] Размер буфера назначения в байтах.
@return [EN] Number of bytes copied, or a negative error code. [RU] Число скопированных байт или отрицательный код ошибки.
====================
*/
extern int unzGetGlobalComment (unzFile file, char *szComment, unsigned long uSizeBuf);

/*
  Get the global comment string of the ZipFile, in the szComment buffer.
  uSizeBuf is the size of the szComment buffer.
  return the number of unsigned char copied or an error code <0
*/


/***************************************************************************/
/* Unzip package allow you browse the directory of the zipfile */

/*
====================
[EN] unzGoToFirstFile: makes the first entry of the archive the current file (start of
     directory browsing).
[RU] unzGoToFirstFile: делает первую запись архива текущей (начало обхода каталога).
@param file [EN] Archive handle. [RU] Handle архива.
@return [EN] UNZ_OK on success. [RU] UNZ_OK при успехе.
====================
*/
extern int unzGoToFirstFile (unzFile file);

/*
  Set the current file of the zipfile to the first file.
  return UNZ_OK if there is no problem
*/

/*
====================
[EN] unzGoToNextFile: advances the current entry to the next one in the central
     directory.
[RU] unzGoToNextFile: переводит текущую запись на следующую в центральном каталоге.
@param file [EN] Archive handle. [RU] Handle архива.
@return [EN] UNZ_OK on success, UNZ_END_OF_LIST_OF_FILE when the last entry was current. [RU] UNZ_OK при успехе, UNZ_END_OF_LIST_OF_FILE, если текущей была последняя запись.
====================
*/
extern int unzGoToNextFile (unzFile file);

/*
  Set the current file of the zipfile to the next file.
  return UNZ_OK if there is no problem
  return UNZ_END_OF_LIST_OF_FILE if the actual file was the latest.
*/

/*
====================
[EN] unzGetCurrentFileInfoPosition: stores the position of the current entry's central
     directory record into *pos. The pair with unzSetCurrentFileInfoPosition allows
     saving an entry location and returning to it later without searching again.
[RU] unzGetCurrentFileInfoPosition: записывает позицию записи текущего файла в
     центральном каталоге в *pos. В паре с unzSetCurrentFileInfoPosition позволяет
     запомнить расположение записи и вернуться к ней позже без нового поиска.
@param file [EN] Archive handle. [RU] Handle архива.
@param pos [EN] Output: saved position value. [RU] Выход: сохранённое значение позиции.
@return [EN] UNZ_OK on success. [RU] UNZ_OK при успехе.
====================
*/
extern int unzGetCurrentFileInfoPosition (unzFile file, unsigned long *pos );

/*
  Get the position of the info of the current file in the zip.
  return UNZ_OK if there is no problem
*/

/*
====================
[EN] unzSetCurrentFileInfoPosition: restores the current entry from a position saved by
     unzGetCurrentFileInfoPosition. idFile_InZip uses it in Seek() before reopening
     the entry with unzOpenCurrentFile().
[RU] unzSetCurrentFileInfoPosition: восстанавливает текущую запись по позиции,
     сохранённой unzGetCurrentFileInfoPosition. idFile_InZip использует её в Seek()
     перед повторным открытием записи через unzOpenCurrentFile().
@param file [EN] Archive handle. [RU] Handle архива.
@param pos [EN] Position previously returned by unzGetCurrentFileInfoPosition. [RU] Позиция, ранее полученная от unzGetCurrentFileInfoPosition.
@return [EN] UNZ_OK on success. [RU] UNZ_OK при успехе.
====================
*/
extern int unzSetCurrentFileInfoPosition (unzFile file, unsigned long pos );

/*
  Set the position of the info of the current file in the zip.
  return UNZ_OK if there is no problem
*/

/*
====================
[EN] unzLocateFile: searches the archive for an entry with the given name and makes it
     the current file. The whole central directory is scanned, so this is a linear search.
[RU] unzLocateFile: ищет в архиве запись с указанным именем и делает её текущей.
     Просматривается весь центральный каталог, то есть поиск линейный.
@param file [EN] Archive handle. [RU] Handle архива.
@param szFileName [EN] Entry name (path inside the archive, '/'-separated). [RU] Имя записи (путь внутри архива, с разделителями '/').
@param iCaseSensitivity [EN] Case comparison mode (see unzStringFileNameCompare). [RU] Режим сравнения регистра (см. unzStringFileNameCompare).
@return [EN] UNZ_OK if found (entry becomes current), UNZ_END_OF_LIST_OF_FILE if not. [RU] UNZ_OK, если найдено (запись становится текущей), UNZ_END_OF_LIST_OF_FILE, если нет.
====================
*/
extern int unzLocateFile (unzFile file, const char *szFileName, int iCaseSensitivity);

/*
  Try locate the file szFileName in the zipfile.
  For the iCaseSensitivity signification, see unzStringFileNameCompare

  return value :
  UNZ_OK if the file is found. It becomes the current file.
  UNZ_END_OF_LIST_OF_FILE if the file is not found
*/


/*
====================
[EN] unzGetCurrentFileInfo: returns information about the current entry. Any output
     pointer may be NULL to skip that piece of data. The name is copied into szFileName
     and truncated to fileNameBufferSize; extraField (central-directory version) and
     szComment are handled the same way.
[RU] unzGetCurrentFileInfo: возвращает информацию о текущей записи. Любой выходной
     указатель может быть NULL, чтобы пропустить соответствующие данные. Имя копируется
     в szFileName с обрезкой по fileNameBufferSize; extraField (версия из центрального
     каталога) и szComment обрабатываются так же.
@param file [EN] Archive handle. [RU] Handle архива.
@param pfile_info [EN] Output metadata structure, or NULL. [RU] Выходная структура метаданных или NULL.
@param szFileName [EN] Output buffer for the entry name, or NULL. [RU] Выходной буфер для имени записи или NULL.
@param fileNameBufferSize [EN] Size of szFileName in bytes. [RU] Размер szFileName в байтах.
@param extraField [EN] Optional output buffer for the extra field, or NULL. [RU] Необязательный буфер для дополнительного поля или NULL.
@param extraFieldBufferSize [EN] Size of extraField in bytes. [RU] Размер extraField в байтах.
@param szComment [EN] Optional output buffer for the file comment, or NULL. [RU] Необязательный буфер для комментария к файлу или NULL.
@param commentBufferSize [EN] Size of szComment in bytes. [RU] Размер szComment в байтах.
@return [EN] UNZ_OK on success, negative error code otherwise. [RU] UNZ_OK при успехе, иначе отрицательный код ошибки.
====================
*/
extern int unzGetCurrentFileInfo (unzFile file, unz_file_info *pfile_info, char *szFileName, unsigned long fileNameBufferSize, void *extraField, unsigned long extraFieldBufferSize, char *szComment, unsigned long commentBufferSize);

/*
  Get Info about the current file
  if pfile_info!=NULL, the *pfile_info structure will contain somes info about
	    the current file
  if szFileName!=NULL, the filemane string will be copied in szFileName
			(fileNameBufferSize is the size of the buffer)
  if extraField!=NULL, the extra field information will be copied in extraField
			(extraFieldBufferSize is the size of the buffer).
			This is the Central-header version of the extra field
  if szComment!=NULL, the comment string of the file will be copied in szComment
			(commentBufferSize is the size of the buffer)
*/

/***************************************************************************/
/* for reading the content of the current zipfile, you can open it, read data
   from it, and close it (you can close it before reading all the file)
   */

/*
====================
[EN] unzOpenCurrentFile: prepares decompression of the current entry: allocates the
     read buffer and initialises zlib if the entry is compressed. Must be called before
     unzReadCurrentFile / unztell and closed with unzCloseCurrentFile.
[RU] unzOpenCurrentFile: готовит распаковку текущей записи: выделяет буфер чтения и
     инициализирует zlib, если запись сжата. Нужно вызвать перед unzReadCurrentFile /
     unztell и закрыть через unzCloseCurrentFile.
@param file [EN] Archive handle with a selected current entry. [RU] Handle архива с выбранной текущей записью.
@return [EN] UNZ_OK on success, negative error code otherwise. [RU] UNZ_OK при успехе, иначе отрицательный код ошибки.
====================
*/
extern int unzOpenCurrentFile (unzFile file);

/*
  Open for reading data the current file in the zipfile.
  If there is no error, the return value is UNZ_OK.
*/

/*
====================
[EN] unzCloseCurrentFile: finishes reading the entry opened by unzOpenCurrentFile,
     frees its decompression state and verifies the CRC-32 of the data read. Returns
     UNZ_CRCERROR if the whole entry was read but the checksum does not match.
[RU] unzCloseCurrentFile: завершает чтение записи, открытой unzOpenCurrentFile,
     освобождает состояние распаковки и проверяет CRC-32 прочитанных данных. Возвращает
     UNZ_CRCERROR, если запись прочитана полностью, но контрольная сумма не совпала.
@param file [EN] Archive handle. [RU] Handle архива.
@return [EN] UNZ_OK, UNZ_CRCERROR or another negative error code. [RU] UNZ_OK, UNZ_CRCERROR или другой отрицательный код ошибки.
====================
*/
extern int unzCloseCurrentFile (unzFile file);

/*
  Close the file in zip opened with unzOpenCurrentFile
  Return UNZ_CRCERROR if all the file was read but the CRC is not good
*/

												
/*
====================
[EN] unzReadCurrentFile: reads up to len uncompressed bytes from the current entry into
     buf (decompressing on the fly). Returns the number of bytes copied (> 0), 0 at end
     of file (UNZ_EOF), or a negative error code (UNZ_ERRNO, zlib error). If the entry
     was opened for reading twice or in an invalid state, UNZ_PARAMERROR /
     UNZ_END_OF_LIST_OF_FILE may be returned.
[RU] unzReadCurrentFile: читает до len распакованных байт текущей записи в buf
     (распаковывая на лету). Возвращает число скопированных байт (> 0), 0 в конце файла
     (UNZ_EOF) или отрицательный код ошибки (UNZ_ERRNO, ошибка zlib). При неверном
     состоянии может вернуть UNZ_PARAMERROR / UNZ_END_OF_LIST_OF_FILE.
@param file [EN] Archive handle. [RU] Handle архива.
@param buf [EN] Destination buffer for uncompressed data. [RU] Буфер назначения для распакованных данных.
@param len [EN] Maximum number of bytes to read (buffer size). [RU] Сколько байт максимум прочитать (размер буфера).
@return [EN] Bytes read (>0), 0 at EOF, or a negative error code. [RU] Прочитанные байты (>0), 0 в конце файла или отрицательный код ошибки.
====================
*/
extern int unzReadCurrentFile (unzFile file, void* buf, unsigned len);

/*
  Read unsigned chars from the current file (opened by unzOpenCurrentFile)
  buf contain buffer where data must be copied
  len the size of buf.

  return the number of unsigned char copied if somes unsigned chars are copied
  return 0 if the end of file was reached
  return <0 with error code if there is an error
    (UNZ_ERRNO for IO error, or zLib error for uncompress error)
*/

/*
====================
[EN] unztell: returns the current position in the uncompressed data of the entry opened
     by unzOpenCurrentFile (number of bytes produced so far).
[RU] unztell: возвращает текущую позицию в распакованных данных записи, открытой
     unzOpenCurrentFile (сколько байт уже выдано).
@param file [EN] Archive handle with an open entry. [RU] Handle архива с открытой записью.
@return [EN] Offset in uncompressed bytes, or -1 if no entry is open. [RU] Смещение в распакованных байтах или -1, если запись не открыта.
====================
*/
extern long unztell(unzFile file);

/*
  Give the current position in uncompressed data
*/

/*
====================
[EN] unzeof: reports whether the end of the current entry's uncompressed data was
     reached.
[RU] unzeof: сообщает, достигнут ли конец распакованных данных текущей записи.
@param file [EN] Archive handle with an open entry. [RU] Handle архива с открытой записью.
@return [EN] 1 at end of file, 0 otherwise. [RU] 1 в конце файла, иначе 0.
====================
*/
extern int unzeof (unzFile file);

/*
  return 1 if the end of file was reached, 0 elsewhere 
*/

/*
====================
[EN] unzGetLocalExtrafield: reads the extra field from the entry's LOCAL header (it can
     differ from the central-directory version). With buf == NULL it returns the size of
     the local extra field; otherwise it copies up to len bytes into buf and returns the
     number copied (or a negative error code).
[RU] unzGetLocalExtrafield: читает дополнительное поле из ЛОКАЛЬНОГО заголовка записи
     (оно может отличаться от версии в центральном каталоге). При buf == NULL возвращает
     размер локального доп. поля; иначе копирует до len байт в buf и возвращает число
     скопированных байт (или отрицательный код ошибки).
@param file [EN] Archive handle with an open entry. [RU] Handle архива с открытой записью.
@param buf [EN] Output buffer or NULL to query the size. [RU] Выходной буфер или NULL, чтобы узнать размер.
@param len [EN] Size of buf in bytes. [RU] Размер buf в байтах.
@return [EN] Bytes copied, field size (if buf == NULL), or negative error code. [RU] Скопированные байты, размер поля (если buf == NULL) или отрицательный код ошибки.
====================
*/
extern int unzGetLocalExtrafield (unzFile file, void* buf, unsigned len);

/*
  Read extra field from the current file (opened by unzOpenCurrentFile)
  This is the local-header version of the extra field (sometimes, there is
    more info in the local-header version than in the central-header)

  if buf==NULL, it return the size of the local extra field

  if buf!=NULL, len is the size of the buffer, the extra header is copied in
	buf.
  the return value is the number of unsigned chars copied in buf, or (if <0) 
	the error code
*/

#endif /* __UNZIP_H__ */
