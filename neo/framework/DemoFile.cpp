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
===============================================================================

	[EN] File overview: implementation of idDemoFile — recording and playback
	     of Doom 3 demos. A demo file starts with the magic text GAME_NAME
	     " RDEMO" and a 32-bit compression scheme number, then follows the
	     compressed stream written by the engine. Strings are deduplicated
	     through the demoStrings table (WriteHashString/ReadHashString), and
	     whole idDict dictionaries are serialized with WriteDict/ReadDict.
	     Three cvars below control logging, compression and preloading.
	     This file is the "plumbing" used by the session layer when the player
	     records a demo or the game plays one back (e.g. for time demos).

	[RU] Обзор файла: реализация idDemoFile — запись и воспроизведение демок
	     Doom 3. Файл демки начинается с магического текста GAME_NAME " RDEMO"
	     и 32-битного номера схемы сжатия, далее идёт сжатый поток, который
	     пишет движок. Строки убираются из повторов через таблицу demoStrings
	     (WriteHashString/ReadHashString), а целые словари idDict
	     сериализуются через WriteDict/ReadDict. Три cvar ниже управляют
	     логированием, сжатием и предзагрузкой. Этот файл — «сантехника»,
	     которую использует слой сессий, когда игрок записывает демку или игра
	     её воспроизводит (например, в time demo).

===============================================================================
*/
#include "../idlib/precompiled.h"
#pragma hdrstop

// [EN] com_logDemos: when 1, idDemoFile opens demoread.log / demowrite.log and writes debug lines there (see OpenForReading/OpenForWriting and ReadHashString/WriteHashString).
// [RU] com_logDemos: при 1 idDemoFile открывает demoread.log / demowrite.log и пишет туда отладочные строки (см. OpenForReading/OpenForWriting и ReadHashString/WriteHashString).
idCVar idDemoFile::com_logDemos( "com_logDemos", "0", CVAR_SYSTEM | CVAR_BOOL, "Write demo.log with debug information in it" );
// [EN] com_compressDemos: compression scheme for newly recorded demos (archived in the config): 0 = none, 1 = LZW, 2 = LZSS, 3 = Huffman. Stored in the demo header and passed to AllocCompressor().
// [RU] com_compressDemos: схема сжатия для новых записываемых демок (сохраняется в конфиг): 0 — без сжатия, 1 — LZW, 2 — LZSS, 3 — Huffman. Пишется в заголовок демки и передаётся в AllocCompressor().
idCVar idDemoFile::com_compressDemos( "com_compressDemos", "1", CVAR_SYSTEM | CVAR_INTEGER | CVAR_ARCHIVE, "Compression scheme for demo files\n0: None    (Fast, large files)\n1: LZW     (Fast to compress, Fast to decompress, medium/small files)\n2: LZSS    (Slow to compress, Fast to decompress, small files)\n3: Huffman (Fast to compress, Slow to decompress, medium files)\nSee also: The 'CompressDemo' command" );
// [EN] com_preloadDemos: when 1 (archived), OpenForReading loads the whole demo file into RAM first so playback does not touch the disk/zip while running.
// [RU] com_preloadDemos: при 1 (сохраняется в конфиг) OpenForReading сначала загружает весь файл демки в память, чтобы при воспроизведении не обращаться к диску/zip.
idCVar idDemoFile::com_preloadDemos( "com_preloadDemos", "0", CVAR_SYSTEM | CVAR_BOOL | CVAR_ARCHIVE, "Load the whole demo in to RAM before running it" );

// [EN] DEMO_MAGIC: file signature at the start of a demo: GAME_NAME followed by " RDEMO".
// [RU] DEMO_MAGIC: сигнатура в начале файла демки: GAME_NAME, затем " RDEMO".
// [EN] Because it is a string literal, GAME_NAME " RDEMO" is concatenated by the compiler. sizeof(DEMO_MAGIC) includes the terminating NUL, so the NUL is written to the file too.
// [RU] Так как это строковый литерал, GAME_NAME " RDEMO" склеивается компилятором. sizeof(DEMO_MAGIC) включает завершающий NUL, поэтому этот NUL тоже попадает в файл.
#define DEMO_MAGIC GAME_NAME " RDEMO"

/*
================
idDemoFile::idDemoFile
================
*/
/*
===================
[EN] idDemoFile::idDemoFile: constructor. Puts the object into the closed, non-writing state: no file, no log file, logging off, no preloaded image, no compressor.
[RU] idDemoFile::idDemoFile: конструктор. Переводит объект в закрытое состояние без записи: нет файла, нет лог-файла, логирование выключено, нет предзагруженного образа и компрессора.
===================
*/
idDemoFile::idDemoFile() {
	// [EN] f: underlying file (set by OpenForReading/OpenForWriting).
	// [RU] f: нижележащий файл (задаётся в OpenForReading/OpenForWriting).
	f = NULL;
	// [EN] fLog: optional debug log file.
	// [RU] fLog: необязательный отладочный лог-файл.
	fLog = NULL;
	// [EN] log: extra verbose logging switch (set via SetLog).
	// [RU] log: переключатель подробного логирования (задаётся через SetLog).
	log = false;
	// [EN] fileImage: memory buffer holding a preloaded demo.
	// [RU] fileImage: буфер в памяти с предзагруженной демкой.
	fileImage = NULL;
	// [EN] compressor: (de)compressor attached while the demo is open.
	// [RU] compressor: компрессор/декомпрессор, подключённый пока демка открыта.
	compressor = NULL;
	// [EN] writing: direction flag; false = reading (or closed).
	// [RU] writing: флаг направления; false — чтение (или закрыто).
	writing = false;
}

/*
================
idDemoFile::~idDemoFile
================
*/
/*
===================
[EN] idDemoFile::~idDemoFile: destructor. Calls Close() so files, compressor, preloaded image and the string table are released even if the caller forgot to close the demo.
[RU] idDemoFile::~idDemoFile: деструктор. Вызывает Close(), чтобы файлы, компрессор, предзагруженный образ и таблица строк были освобождены, даже если вызывающий код забыл закрыть демку.
===================
*/
idDemoFile::~idDemoFile() {
	Close();
}

/*
================
idDemoFile::AllocCompressor
================
*/
/*
===================
[EN] idDemoFile::AllocCompressor: creates the compressor object for the given scheme number. Scheme 0 returns the pass-through "no compression" compressor, 1 = LZW, 2 = LZSS, 3 = Huffman. In the original switch, a negative number or any value other than 0 falls into the "default" label placed right above case 1, so unknown schemes silently become LZW.
[RU] idDemoFile::AllocCompressor: создаёт объект-компрессор для заданного номера схемы. Схема 0 возвращает сквозной компрессор «без сжатия», 1 — LZW, 2 — LZSS, 3 — Huffman. В оригинальном switch отрицательное число или любое значение, кроме 0, попадает в метку default прямо над case 1, поэтому неизвестные схемы молча становятся LZW.
@param type [EN] Compression scheme number: 0 none, 1 LZW, 2 LZSS, 3 Huffman.
            [RU] Номер схемы сжатия: 0 — нет, 1 — LZW, 2 — LZSS, 3 — Huffman.
@return [EN] Newly allocated compressor; the caller owns it and deletes it in Close().
        [RU] Новый выделенный компрессор; вызывающий код владеет им и удаляет его в Close().
===================
*/
idCompressor *idDemoFile::AllocCompressor( int type ) {
	switch ( type ) {
	case 0: return idCompressor::AllocNoCompression();
	default:
	case 1: return idCompressor::AllocLZW();
	case 2: return idCompressor::AllocLZSS();
	case 3: return idCompressor::AllocHuffman();
	}
}

/*
================
idDemoFile::OpenForReading
================
*/
/*
===================
[EN] idDemoFile::OpenForReading: opens an existing demo for playback. Steps: close any previous file; open the file through the virtual file system; optionally load it completely into RAM (com_preloadDemos) and replace the file with an in-memory file; optionally open demoread.log; read the magic header — if it does not match, assume an old uncompressed demo without header and rewind; finally create the compressor for the recorded scheme and initialize it in decompression mode.
[RU] idDemoFile::OpenForReading: открывает существующую демку для воспроизведения. Шаги: закрыть предыдущий файл; открыть файл через виртуальную файловую систему; при желании загрузить его целиком в память (com_preloadDemos) и заменить файл файлом в памяти; при желании открыть demoread.log; прочитать магический заголовок — если он не совпал, считаем это старой несжатой демкой без заголовка и возвращаем указатель в начало; наконец создать компрессор для записанной схемы и инициализировать его в режиме распаковки.
@param fileName [EN] Name/path of the demo to read (resolved by the file system).
                [RU] Имя/путь демки для чтения (разрешается файловой системой).
@return [EN] true if the file was opened and the compressor is ready; false if the file could not be opened.
        [RU] true, если файл открыт и компрессор готов; false, если файл открыть не удалось.
===================
*/
bool idDemoFile::OpenForReading( const char *fileName ) {
	// [EN] magicLen: length of the magic signature in characters INCLUDING the terminating NUL (sizeof of a string literal counts the NUL).
	// [RU] magicLen: длина магической сигнатуры в символах ВКЛЮЧАЯ завершающий NUL (sizeof строкового литерала учитывает NUL).
	static const int magicLen = sizeof(DEMO_MAGIC) / sizeof(DEMO_MAGIC[0]);
	// [EN] magicBuffer: temporary buffer where the signature read from the file is stored for comparison.
	// [RU] magicBuffer: временный буфер, куда читается сигнатура файла для сравнения.
	char magicBuffer[magicLen];
	// [EN] compression: compression scheme number stored in the demo header (0 = uncompressed).
	// [RU] compression: номер схемы сжатия из заголовка демки (0 — без сжатия).
	int compression;
	// [EN] fileLength: size of the demo file in bytes, needed when preloading it into RAM.
	// [RU] fileLength: размер файла демки в байтах, нужен при предзагрузке в память.
	int fileLength;

	Close();

	f = fileSystem->OpenFileRead( fileName );
	if ( !f ) {
		return false;
	}

	// [EN] Remember the file size before possibly replacing the file object with an in-memory one.
	// [RU] Запоминаем размер файла до возможной замены файлового объекта на объект в памяти.
	fileLength = f->Length();

	// [EN] Preload the whole demo into a block of memory and close the real file. idFile_Memory then serves reads from RAM.
	// [RU] Загружаем всю демку в блок памяти и закрываем настоящий файл. Дальше чтение из памяти обслуживает idFile_Memory.
	if ( com_preloadDemos.GetBool() ) {
		fileImage = (byte *)Mem_Alloc( fileLength );
		f->Read( fileImage, fileLength );
		fileSystem->CloseFile( f );
		f = new idFile_Memory( va( "preloaded(%s)", fileName ), (const char *)fileImage, fileLength );
	}

	// [EN] When demo logging is enabled, all read-side debug messages go to demoread.log.
	// [RU] Когда включено логирование демок, все отладочные сообщения чтения идут в demoread.log.
	if ( com_logDemos.GetBool() ) {
		fLog = fileSystem->OpenFileWrite( "demoread.log" );
	}

	writing = false;

	// [EN] Read the signature (magicLen bytes, including the trailing NUL that OpenForWriting stored).
	// [RU] Читаем сигнатуру (magicLen байт, включая завершающий NUL, который записал OpenForWriting).
	f->Read(magicBuffer, magicLen);
	if ( memcmp(magicBuffer, DEMO_MAGIC, magicLen) == 0 ) {
		f->ReadInt( compression );
	// [EN] Signature not found: the file is presumably an old uncompressed demo without a header, so scheme 0 is used and the file is rewound to the beginning.
	// [RU] Сигнатура не найдена: вероятно, это старая несжатая демка без заголовка, поэтому используется схема 0 и указатель файла возвращается в начало.
	} else {
		// Ideally we would error out if the magic string isn't there,
		// but for backwards compatibility we are going to assume it's just an uncompressed demo file
		// [RU] В идеале при отсутствии магической строки нужно было бы выдать ошибку, но для обратной совместимости мы считаем, что это просто несжатый файл демки.
		compression = 0;
		f->Rewind();
	}

	// [EN] The second Init argument false = decompression (reading); 8 is the compressor's dictionary/buffer size parameter.
	// [RU] Второй аргумент Init false = распаковка (чтение); 8 — параметр размера словаря/буфера компрессора.
	compressor = AllocCompressor( compression );
	compressor->Init( f, false, 8 );

	return true;
}

/*
================
idDemoFile::SetLog
================
*/
/*
===================
[EN] idDemoFile::SetLog: enables or disables verbose (log flag) demo messages and optionally replaces the log prefix. The prefix is prepended to "Reading/Writing hash string" messages.
[RU] idDemoFile::SetLog: включает или выключает подробные сообщения демки (флаг log) и при желании заменяет префикс лога. Префикс подставляется перед сообщениями "Reading/Writing hash string".
@param b [EN] New value of the logging flag. [RU] Новое значение флага логирования.
@param p [EN] New prefix string, or NULL to keep the old prefix. [RU] Новая строка-префикс или NULL, чтобы оставить старый префикс.
===================
*/
void idDemoFile::SetLog(bool b, const char *p) {
	// [EN] Set log flag.
	// [RU] Устанавливаем флаг логирования.
	log = b;
	// [EN] Only replace the prefix when a non-NULL pointer was passed.
	// [RU] Меняем префикс только если передан не NULL.
	if (p) {
		logStr = p;
	}
}

/*
================
idDemoFile::Log
================
*/
/*
===================
[EN] idDemoFile::Log: appends a raw text message to the demo log file (no newline or prefix is added). Nothing happens when the log file is not open or the text is NULL/empty.
[RU] idDemoFile::Log: дописывает «сырое» текстовое сообщение в лог-файл демки (перевод строки и префикс не добавляются). Ничего не делает, если лог-файл не открыт или текст NULL/пустой.
@param p [EN] Text to write (NUL-terminated). [RU] Текст для записи (NUL-терминированный).
===================
*/
void idDemoFile::Log(const char *p) {
	if ( fLog && p && *p ) {
		fLog->Write( p, strlen(p) );
	}
}

/*
================
idDemoFile::OpenForWriting
================
*/
/*
===================
[EN] idDemoFile::OpenForWriting: creates a new demo for recording. Writes the magic signature and the chosen compression scheme number (com_compressDemos), flushes the file, then creates and initializes the compressor in compression mode. From this moment every Write() goes through the compressor.
[RU] idDemoFile::OpenForWriting: создаёт новую демку для записи. Пишет магическую сигнатуру и номер выбранной схемы сжатия (com_compressDemos), сбрасывает буфер файла, затем создаёт и инициализирует компрессор в режиме сжатия. С этого момента каждый Write() идёт через компрессор.
@param fileName [EN] Name/path of the demo file to create. [RU] Имя/путь создаваемого файла демки.
@return [EN] true on success; false if the file could not be created.
        [RU] true при успехе; false, если файл создать не удалось.
===================
*/
bool idDemoFile::OpenForWriting( const char *fileName ) {
	Close();

	f = fileSystem->OpenFileWrite( fileName );
	if ( f == NULL ) {
		return false;
	}

	// [EN] Write-side demo debug log (demowrite.log) is opened only when com_logDemos is enabled.
	// [RU] Отладочный лог записи демки (demowrite.log) открывается только при включённом com_logDemos.
	if ( com_logDemos.GetBool() ) {
		fLog = fileSystem->OpenFileWrite( "demowrite.log" );
	}

	writing = true;

	// [EN] Write the magic signature including its terminating NUL, then the 32-bit scheme number as raw bytes.
	// [RU] Пишем магическую сигнатуру вместе с завершающим NUL, затем 32-битный номер схемы сырыми байтами.
	f->Write(DEMO_MAGIC, sizeof(DEMO_MAGIC));
	f->WriteInt( com_compressDemos.GetInteger() );
	f->Flush();

	// [EN] true = compression (writing) mode; 8 is the compressor buffer/dictionary parameter, same as on reading.
	// [RU] true = режим сжатия (запись); 8 — параметр буфера/словаря компрессора, как и при чтении.
	compressor = AllocCompressor( com_compressDemos.GetInteger() );
	compressor->Init( f, true, 8 );

	return true;
}

/*
================
idDemoFile::Close
================
*/
/*
===================
[EN] idDemoFile::Close: closes the demo and returns the object to the initial closed state. If the demo was being written, the compressor is told to flush its final bytes (FinishCompress). Closes the data and log files, frees the preloaded image, deletes the compressor and frees the string table (DeleteContents(true) deletes each idStr).
[RU] idDemoFile::Close: закрывает демку и возвращает объект в исходное закрытое состояние. Если демка записывалась, компрессору даётся команда дописать финальные байты (FinishCompress). Закрывает файлы данных и лога, освобождает предзагруженный образ, удаляет компрессор и освобождает таблицу строк (DeleteContents(true) удаляет каждый idStr).
===================
*/
void idDemoFile::Close() {
	// [EN] Only a compressor in writing mode needs a final flush to produce a complete stream.
	// [RU] Только компрессору в режиме записи нужен финальный сброс, чтобы получился полный поток.
	if ( writing && compressor ) {
		compressor->FinishCompress();
	}

	if ( f ) {
		fileSystem->CloseFile( f );
		f = NULL;
	}
	if ( fLog ) {
		fileSystem->CloseFile( fLog );
		fLog = NULL;
	}
	// [EN] Free the RAM copy of the preloaded demo, if any.
	// [RU] Освобождаем копию предзагруженной демки в памяти, если она была.
	if ( fileImage ) {
		Mem_Free( fileImage );
		fileImage = NULL;
	}
	if ( compressor ) {
		delete compressor;
		compressor = NULL;
	}

	// [EN] true = also delete the idStr objects pointed to by the list (not just clear the pointers).
	// [RU] true = также удалить объекты idStr, на которые указывает список (а не только очистить указатели).
	demoStrings.DeleteContents( true );
}

/*
================
idDemoFile::ReadHashString
================
*/
/*
===================
[EN] idDemoFile::ReadHashString: reads one string from the demo stream using the string table. The stream stores an index into demoStrings; the special value -1 means "a new string follows", so the full string is read and appended to the table. The returned pointer belongs to the idStr stored inside demoStrings, so it stays valid until Close() or until the list is changed.
[RU] idDemoFile::ReadHashString: читает одну строку из потока демки через таблицу строк. В потоке хранится индекс в demoStrings; особое значение -1 означает «дальше идёт новая строка», поэтому читается полная строка и добавляется в таблицу. Возвращаемый указатель принадлежит idStr внутри demoStrings, поэтому он действителен до Close() или изменения списка.
@return [EN] Pointer to the string (do not free it); out-of-range indices raise a fatal error after closing the demo.
        [RU] Указатель на строку (не освобождать); индекс вне диапазона вызывает фатальную ошибку после закрытия демки.
===================
*/
const char *idDemoFile::ReadHashString() {
	// [EN] index: table index read from the stream, or -1 when a new string follows.
	// [RU] index: индекс в таблице из потока или -1, если дальше идёт новая строка.
	int		index;

	if ( log && fLog ) {
		const char *text = va( "%s > Reading hash string\n", logStr.c_str() );
		fLog->Write( text, strlen( text ) );
	} 

	ReadInt( index );

	// [EN] -1 marks a new string: read it fully, copy it into a heap-allocated idStr, add to the table and return it.
	// [RU] -1 отмечает новую строку: читаем её целиком, копируем в выделенный в куче idStr, добавляем в таблицу и возвращаем.
	if ( index == -1 ) {
		// read a new string for the table
		// [RU] Читаем новую строку для таблицы.
		idStr	*str = new idStr;
		
		idStr data;
		ReadString( data );
		*str = data;
		
		demoStrings.Append( str );

		return *str;
	}

	// [EN] Any other negative value or an index past the end means the demo is corrupted: report an error (common->Error does not return).
	// [RU] Любое другое отрицательное значение или индекс за концом списка означают повреждённую демку: сообщаем об ошибке (common->Error не возвращает управление).
	if ( index < -1 || index >= demoStrings.Num() ) {
		Close();
		common->Error( "demo hash index out of range" );
	}

	return demoStrings[index]->c_str();
}

/*
================
idDemoFile::WriteHashString
================
*/
/*
===================
[EN] idDemoFile::WriteHashString: writes a string through the deduplication table. First a linear scan checks whether the exact same string is already in demoStrings; if yes, only its index is written. Otherwise the string is appended to the table, the marker -1 is written and then the full string. Both sides (writer and reader) rebuild the same table, so indices always match.
[RU] idDemoFile::WriteHashString: записывает строку через таблицу дедупликации. Сначала линейный перебор проверяет, есть ли уже точно такая же строка в demoStrings; если да, пишется только её индекс. Иначе строка добавляется в таблицу, пишется маркер -1, а затем полная строка. Обе стороны (запись и чтение) восстанавливают одну и ту же таблицу, поэтому индексы всегда совпадают.
@param str [EN] NUL-terminated string to write. [RU] NUL-терминированная строка для записи.
===================
*/
void idDemoFile::WriteHashString( const char *str ) {
	if ( log && fLog ) {
		const char *text = va( "%s > Writing hash string\n", logStr.c_str() );
		fLog->Write( text, strlen( text ) );
	}
	// [RU] Проверяем, нет ли строки уже в хеш-таблице (на самом деле это линейный поиск по demoStrings).
	// see if it is already in the has table
	for ( int i = 0 ; i < demoStrings.Num() ; i++ ) {
		if ( !strcmp( demoStrings[i]->c_str(), str ) ) {
			WriteInt( i );
			return;
		}
	}

	// [RU] Добавляем строку в нашу таблицу и в поток демки: маркер -1, затем полный текст.
	// add it to our table and the demo table
	idStr	*copy = new idStr( str );
//common->Printf( "hash:%i = %s\n", demoStrings.Num(), str );
	demoStrings.Append( copy );
	// [EN] cmd is only a local name for the marker -1 written before a new string; the reader checks for -1 in ReadHashString().
	// [RU] cmd — просто локальное имя для маркера -1, который пишется перед новой строкой; читатель проверяет -1 в ReadHashString().
	int cmd = -1;	
	WriteInt( cmd );
	WriteString( str );
}

/*
================
idDemoFile::ReadDict
================
*/
/*
===================
[EN] idDemoFile::ReadDict: reads an idDict from the demo: clears the destination, reads the number of key/value pairs and then each pair as two hash strings. Counterpart of WriteDict().
[RU] idDemoFile::ReadDict: читает idDict из демки: очищает словарь-приёмник, читает число пар «ключ/значение», а затем каждую пару как две hash-строки. Парная функция к WriteDict().
@param dict [EN] Dictionary that receives the data (its previous contents are discarded). [RU] Словарь-приёмник данных (прежнее содержимое отбрасывается).
===================
*/
void idDemoFile::ReadDict( idDict &dict ) {
	// [EN] i = loop counter; c = number of key/value pairs read from the stream.
	// [RU] i — счётчик цикла; c — число пар «ключ/значение», прочитанное из потока.
	int i, c;
	// [EN] key, val: temporary strings for the current dictionary entry.
	// [RU] key, val — временные строки для текущей записи словаря.
	idStr key, val;

	dict.Clear();
	// [EN] First integer in the stream is the number of entries.
	// [RU] Первое целое в потоке — количество записей.
	ReadInt( c );
	for ( i = 0; i < c; i++ ) {
		key = ReadHashString();
		val = ReadHashString();
		dict.Set( key, val );
	}
}

/*
================
idDemoFile::WriteDict
================
*/
/*
===================
[EN] idDemoFile::WriteDict: writes an idDict to the demo stream: first the number of key/value pairs, then every key and value through WriteHashString(). Counterpart of ReadDict().
[RU] idDemoFile::WriteDict: записывает idDict в поток демки: сначала число пар «ключ/значение», затем каждый ключ и значение через WriteHashString(). Парная функция к ReadDict().
@param dict [EN] Dictionary to serialize. [RU] Словарь для сериализации.
===================
*/
void idDemoFile::WriteDict( const idDict &dict ) {
	// [EN] i = loop counter; c = number of entries in the dictionary.
	// [RU] i — счётчик цикла; c — число записей в словаре.
	int i, c;

	// [EN] Store the entry count first so the reader knows how many pairs to read.
	// [RU] Сначала пишем количество записей, чтобы читатель знал, сколько пар читать.
	c = dict.GetNumKeyVals();
	WriteInt( c );
	for ( i = 0; i < c; i++ ) {
		WriteHashString( dict.GetKeyVal( i )->GetKey() );
		WriteHashString( dict.GetKeyVal( i )->GetValue() );
	}
}

/*
 ================
 idDemoFile::Read
 ================
 */
/*
===================
[EN] idDemoFile::Read: idFile::Read implementation. Reads decompressed bytes from the compressor. When the stream has ended (compressor returns 0) and the caller asked for at least 4 bytes, the first 4 bytes of buffer are overwritten with the integer DS_FINISHED (0), which equals an enum marker of "finished" for the reader. This is an original quirk: it writes the marker into the caller's buffer even though 0 bytes were reported as read.
[RU] idDemoFile::Read: реализация idFile::Read. Читает распакованные байты у компрессора. Когда поток закончился (компрессор вернул 0) и запрошено не менее 4 байт, первые 4 байта buffer перезаписываются целым DS_FINISHED (0) — меткой «конец» для читателя. Это особенность оригинала: маркер пишется в буфер вызывающего кода, хотя прочитанными считается 0 байт.
@param buffer [EN] Destination buffer for the decompressed bytes. [RU] Буфер-приёмник для распакованных байт.
@param len [EN] Number of bytes requested. [RU] Сколько байт запрошено.
@return [EN] Number of bytes read; 0 means end of stream. [RU] Число прочитанных байт; 0 означает конец потока.
===================
*/
int idDemoFile::Read( void *buffer, int len ) {
	// [EN] read: how many decompressed bytes were actually produced.
	// [RU] read: сколько распакованных байт реально получено.
	int read = compressor->Read( buffer, len );
	// [EN] End of stream: stamp DS_FINISHED into the first 4 bytes of the buffer (possible only if the buffer is at least 4 bytes long).
	// [RU] Конец потока: записываем DS_FINISHED в первые 4 байта буфера (возможно, только если буфер не короче 4 байт).
	if ( read == 0 && len >= 4 ) {
		*(demoSystem_t *)buffer = DS_FINISHED;
	}
	return read;
}

/*
 ================
 idDemoFile::Write
 ================
 */
/*
===================
[EN] idDemoFile::Write: idFile::Write implementation. Passes the bytes directly to the compressor, which compresses them into the demo file.
[RU] idDemoFile::Write: реализация idFile::Write. Передаёт байты напрямую компрессору, который сжимает их в файл демки.
@param buffer [EN] Data to write. [RU] Данные для записи.
@param len [EN] Number of bytes to write. [RU] Число записываемых байт.
@return [EN] Value returned by the compressor's Write() (bytes accepted). [RU] Значение, возвращённое Write() компрессора (сколько байт принято).
===================
*/
int idDemoFile::Write( const void *buffer, int len ) {
	return compressor->Write( buffer, len );
}




