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

	[EN] File overview: declaration of idDemoFile, the file wrapper used to
	     record and play back a demo — a recording of a game session (player
	     commands, entity snapshots, sound and dictionary data). A demo file is
	     compressed on the fly with idCompressor and often repeats the same
	     strings (class names, keys), so it keeps a table of seen strings
	     ("hash strings") and writes small integer indices instead of full text.
	     The interface is declared here; the implementation is in DemoFile.cpp.

	[RU] Обзор файла: объявление idDemoFile — обёртки над файлом, которая
	     записывает и воспроизводит демку (demo) — запись игровой сессии
	     (команды игрока, снимки сущностей, звук и словари). Файл демки на лету
	     сжимается через idCompressor и часто повторяет одни и те же строки
	     (имена классов, ключи), поэтому он хранит таблицу встреченных строк
	     («hash strings») и пишет вместо полного текста маленькие целые индексы.
	     Интерфейс объявлен здесь, реализация — в DemoFile.cpp.

	[EN] Glossary: demo = saved input/output stream of a game session that can
	     be replayed; hash string = string stored once in a table and referred
	     to by its index afterwards; compressor = object that packs bytes.

	[RU] Словарик: демка (demo) — сохранённый поток ввода/вывода игровой
	     сессии, который можно воспроизвести; hash string — строка, один раз
	     сохранённая в таблице и далее упоминаемая по индексу; компрессор —
	     объект, который упаковывает байты.

===============================================================================
*/
// [EN] Include guard: the header can be included many times but its contents are compiled only once.
// [RU] Защита от повторного включения: заголовок можно подключать многократно, но его содержимое компилируется один раз.
#ifndef __DEMOFILE_H__
#define __DEMOFILE_H__

/*
===============================================================================

	Demo file

===============================================================================
*/

/*
===================
[EN] demoSystem_t: markers written into the demo stream to tell the reader what kind of data follows. DS_FINISHED has value 0 and is used by idDemoFile::Read() when the compressed stream ends (the reader sees 0 where it expects the next marker).
[RU] demoSystem_t: метки в потоке демки, сообщающие читателю, какие данные идут дальше. У DS_FINISHED значение 0: idDemoFile::Read() подставляет его, когда сжатый поток закончился (читатель видит 0 там, где ожидает следующую метку).
===================
*/
typedef enum {
	// [EN] DS_FINISHED (0): the demo stream has ended. / [RU] DS_FINISHED (0): поток демки закончился.
	DS_FINISHED,
	// [EN] DS_RENDER: a rendering-related record (renderer state/snapshot data stored in the demo). / [RU] DS_RENDER: запись, связанная с рендерингом (состояние/данные рендерера, сохранённые в демке).
	DS_RENDER,
	// [EN] DS_SOUND: a sound-related record (sound data stored in the demo). / [RU] DS_SOUND: запись, связанная со звуком (звуковые данные, сохранённые в демке).
	DS_SOUND,
	// [EN] DS_VERSION: version record written near the start of newer demo files. / [RU] DS_VERSION: запись версии, пишется в начале новых файлов демок.
	DS_VERSION
} demoSystem_t;

/*
===================
[EN] idDemoFile: an idFile that can write and read a demo stream. It behaves like a normal file (Read/Write) but transparently compresses the bytes and deduplicates strings. While writing, strings are added to demoStrings and only new ones are written in full; while reading, the same table is rebuilt from the stream.
[RU] idDemoFile: файл (idFile), умеющий писать и читать поток демки. Он ведёт себя как обычный файл (Read/Write), но прозрачно сжимает байты и убирает повторы строк. При записи строки добавляются в demoStrings и целиком пишутся только новые; при чтении та же таблица восстанавливается из потока.
===================
*/
class idDemoFile : public idFile {
public:
						// [EN] idDemoFile: constructor. Creates a closed demo file with no compressor and empty string table.
						// [RU] idDemoFile: конструктор. Создаёт закрытую демку без компрессора и с пустой таблицей строк.
					idDemoFile();
						// [EN] ~idDemoFile: destructor. Closes the file and frees all demo resources (calls Close()).
						// [RU] ~idDemoFile: деструктор. Закрывает файл и освобождает все ресурсы демки (вызывает Close()).
					~idDemoFile();

		// [EN] GetName: name of the underlying file, or an empty string when no file is open.
		// [RU] GetName: имя нижележащего файла или пустая строка, если файл не открыт.
		// [EN] @return Name string (never NULL). / [RU] @return Строка имени (никогда не NULL).
	const char *	GetName( void ) { return (f?f->GetName():""); }
		// [EN] GetFullPath: full path of the underlying file, or an empty string when no file is open.
		// [RU] GetFullPath: полный путь нижележащего файла или пустая строка, если файл не открыт.
		// [EN] @return Full path string (never NULL). / [RU] @return Строка полного пути (никогда не NULL).
	const char *	GetFullPath( void ) { return (f?f->GetFullPath():""); }

		/*
		===================
		[EN] SetLog: switches demo debug logging on/off (log messages are written to the log file opened when com_logDemos is 1) and, if p is not NULL, remembers a prefix for those messages.
		[RU] SetLog: включает/выключает отладочное логирование демки (сообщения пишутся в лог-файл, открытый при com_logDemos = 1) и, если p не NULL, запоминает префикс для этих сообщений.
		@param b [EN] true to enable logging, false to disable. [RU] true — включить логирование, false — выключить.
		@param p [EN] Prefix string for subsequent log lines, or NULL to keep the current prefix. [RU] Строка-префикс для следующих строк лога или NULL, чтобы оставить текущий префикс.
		===================
		*/
	void			SetLog( bool b, const char *p );
		/*
		===================
		[EN] Log: writes one text message to the demo log file if logging is active and a log file is open. Does nothing otherwise.
		[RU] Log: пишет одно текстовое сообщение в лог-файл демки, если логирование включено и лог-файл открыт. Иначе ничего не делает.
		@param p [EN] Text to append to the log (NULL or empty text is ignored). [RU] Текст для добавления в лог (NULL или пустой текст игнорируются).
		===================
		*/
	void			Log( const char *p );
		/*
		===================
		[EN] OpenForReading: opens an existing demo file for playback. Reads the magic header and compression type, optionally preloads the whole file into memory, creates the matching compressor and rebuilds the string table lazily as strings are read.
		[RU] OpenForReading: открывает существующий файл демки для воспроизведения. Читает магический заголовок и тип сжатия, при желании загружает весь файл в память, создаёт нужный компрессор и восстанавливает таблицу строк по мере чтения.
		@param fileName [EN] Path of the demo file (relative to the game directory or in a pk4). [RU] Путь к файлу демки (относительно игрового каталога или внутри pk4).
		@return [EN] true if the file was opened and the compressor was initialized, false if the file could not be opened. [RU] true, если файл открыт и компрессор инициализирован; false, если файл открыть не удалось.
		===================
		*/
	bool			OpenForReading( const char *fileName );
		/*
		===================
		[EN] OpenForWriting: creates a new demo file for recording. Writes the magic header and the chosen compression scheme (com_compressDemos), then attaches a compressor so all subsequent Write() calls are compressed.
		[RU] OpenForWriting: создаёт новый файл демки для записи. Пишет магический заголовок и выбранную схему сжатия (com_compressDemos), затем подключает компрессор, поэтому все последующие вызовы Write() сжимаются.
		@param fileName [EN] Path of the demo file to create. [RU] Путь к создаваемому файлу демки.
		@return [EN] true on success, false if the file could not be created. [RU] true при успехе, false если файл создать не удалось.
		===================
		*/
	bool			OpenForWriting( const char *fileName );
		// [EN] Close: finishes compression (when writing), closes the demo and log files, frees the preloaded image, the compressor and the string table, and resets the object to the closed state. Safe to call on an already closed object.
		// [RU] Close: завершает сжатие (при записи), закрывает файлы демки и лога, освобождает предзагруженный образ, компрессор и таблицу строк и возвращает объект в закрытое состояние. Безопасно вызывать для уже закрытого объекта.
	void			Close();

		/*
		===================
		[EN] ReadHashString: reads one string from the demo stream. The stream stores either a table index (already seen string) or -1 followed by the full string, which is then appended to the table.
		[RU] ReadHashString: читает одну строку из потока демки. В потоке хранится либо индекс в таблице (уже встречавшаяся строка), либо -1 и полная строка, которая затем добавляется в таблицу.
		@return [EN] Pointer to the string owned by the demo's table (valid until Close()), or a fatal error is raised for an out-of-range index. [RU] Указатель на строку, принадлежащую таблице демки (действителен до Close()); при индексе вне диапазона — фатальная ошибка.
		===================
		*/
	const char *	ReadHashString();
		/*
		===================
		[EN] WriteHashString: writes a string using the table: if the string was already written, only its index is stored; otherwise the index -1 and the full string are written and the string is added to the table. Lookup is a linear scan of demoStrings (original implementation).
		[RU] WriteHashString: записывает строку через таблицу: если строка уже записывалась, сохраняется только её индекс; иначе пишутся индекс -1 и полная строка, а строка добавляется в таблицу. Поиск — линейный перебор demoStrings (так в оригинале).
		@param str [EN] NUL-terminated string to store. [RU] NUL-терминированная строка для сохранения.
		===================
		*/
	void			WriteHashString( const char *str );

		/*
		===================
		[EN] ReadDict: reads a whole idDict (key/value dictionary) from the demo stream: first the number of pairs, then each key and value as hash strings.
		[RU] ReadDict: читает целиком idDict (словарь «ключ-значение») из потока демки: сначала число пар, затем каждый ключ и значение как hash strings.
		@param dict [EN] Dictionary to fill; it is cleared first. [RU] Словарь для заполнения; сначала он очищается.
		===================
		*/
	void			ReadDict( idDict &dict );
		/*
		===================
		[EN] WriteDict: writes an idDict to the demo stream as a pair count followed by each key and value written with WriteHashString().
		[RU] WriteDict: записывает idDict в поток демки как число пар, а затем каждый ключ и значение через WriteHashString().
		@param dict [EN] Dictionary to write. [RU] Записываемый словарь.
		===================
		*/
	void			WriteDict( const idDict &dict );

		/*
		===================
		[EN] Read: idFile interface — reads len bytes from the decompressed demo stream into buffer. When the stream is finished and at least 4 bytes were requested, buffer starts with DS_FINISHED (0) so the caller can detect the end of the demo.
		[RU] Read: интерфейс idFile — читает len байт из распакованного потока демки в buffer. Когда поток закончился и запрошено не менее 4 байт, в начало buffer записывается DS_FINISHED (0), чтобы вызывающий код мог определить конец демки.
		@param buffer [EN] Destination memory block. [RU] Буфер назначения в памяти.
		@param len [EN] Number of bytes requested. [RU] Сколько байт запрошено.
		@return [EN] Number of bytes actually read (0 at end of stream). [RU] Число реально прочитанных байт (0 в конце потока).
		===================
		*/
	int				Read( void *buffer, int len );
		/*
		===================
		[EN] Write: idFile interface — compresses and writes len bytes from buffer into the demo file.
		[RU] Write: интерфейс idFile — сжимает и записывает len байт из buffer в файл демки.
		@param buffer [EN] Source data. [RU] Исходные данные.
		@param len [EN] Number of bytes to write. [RU] Число записываемых байт.
		@return [EN] Result of the compressor's Write() (bytes consumed). [RU] Результат Write() компрессора (сколько байт принято).
		===================
		*/
	int				Write( const void *buffer, int len );

private:
		/*
		===================
		[EN] AllocCompressor: factory that creates the compressor for a demo compression scheme number: 0 = none, 1 = LZW (default), 2 = LZSS, 3 = Huffman. Unknown numbers fall through to LZW in the original switch.
		[RU] AllocCompressor: фабрика, создающая компрессор по номеру схемы сжатия демки: 0 — без сжатия, 1 — LZW (по умолчанию), 2 — LZSS, 3 — Huffman. Неизвестные номера в оригинальном switch попадают в LZW.
		@param type [EN] Compression scheme number (usually com_compressDemos). [RU] Номер схемы сжатия (обычно com_compressDemos).
		@return [EN] Newly allocated compressor; the caller (Close) deletes it. [RU] Новый выделенный компрессор; вызывающий код (Close) удаляет его.
		===================
		*/
	static idCompressor *AllocCompressor( int type );

		// [EN] writing: true while the demo is open for recording, false when reading or closed. Used by Close() to call FinishCompress().
		// [RU] writing: true, пока демка открыта на запись; false при чтении или в закрытом состоянии. Используется в Close() для вызова FinishCompress().
	bool			writing;
		// [EN] fileImage: RAM copy of the whole demo file when com_preloadDemos is enabled, otherwise NULL. Freed in Close().
		// [RU] fileImage: копия всего файла демки в памяти при включённом com_preloadDemos, иначе NULL. Освобождается в Close().
	byte *			fileImage;
		// [EN] f: the real file (or the in-memory file created for preloading) that the compressor reads from or writes to. NULL when closed.
		// [RU] f: настоящий файл (или файл в памяти, созданный при предзагрузке), из которого читает или в который пишет компрессор. NULL в закрытом состоянии.
	idFile *		f;
		// [EN] compressor: object doing on-the-fly (de)compression between the demo stream and file f. NULL when closed.
		// [RU] compressor: объект, выполняющий (рас)паковку между потоком демки и файлом f. NULL в закрытом состоянии.
	idCompressor *	compressor;

		// [EN] demoStrings: table of strings already seen in the demo (each idStr is heap-allocated); string indices in the stream point into this list. Cleared and freed in Close().
		// [RU] demoStrings: таблица уже встречавшихся в демке строк (каждый idStr выделен в куче); индексы строк в потоке указывают в этот список. Очищается и освобождается в Close().
	idList<idStr*>	demoStrings;
		// [EN] fLog: optional debug log file (demoread.log / demowrite.log) opened when com_logDemos is 1, or NULL.
		// [RU] fLog: необязательный отладочный лог-файл (demoread.log / demowrite.log), открывается при com_logDemos = 1, иначе NULL.
	idFile *		fLog;
		// [EN] log: logging switch set by SetLog(); log lines are also written only when fLog is open.
		// [RU] log: переключатель логирования из SetLog(); строки лога пишутся только если ещё и открыт fLog.
	bool			log;
		// [EN] logStr: current log prefix (set by SetLog) printed before messages in ReadHashString/WriteHashString.
		// [RU] logStr: текущий префикс лога (задаётся SetLog), печатается перед сообщениями в ReadHashString/WriteHashString.
	idStr			logStr;

		// [EN] com_logDemos: cvar — when 1, demoread.log/demowrite.log with debug info is created (defined in DemoFile.cpp). / [RU] com_logDemos: cvar — при 1 создаётся demoread.log/demowrite.log с отладочной информацией (определён в DemoFile.cpp).
	static idCVar	com_logDemos;
		// [EN] com_compressDemos: cvar — compression scheme number for newly recorded demos (0 none, 1 LZW, 2 LZSS, 3 Huffman). / [RU] com_compressDemos: cvar — номер схемы сжатия для новых демок (0 — нет, 1 — LZW, 2 — LZSS, 3 — Huffman).
	static idCVar	com_compressDemos;
		// [EN] com_preloadDemos: cvar — when 1, the whole demo is loaded into RAM before playback. / [RU] com_preloadDemos: cvar — при 1 вся демка загружается в память перед воспроизведением.
	static idCVar	com_preloadDemos;
};

#endif /* !__DEMOFILE_H__ */
