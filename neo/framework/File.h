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

#ifndef __FILE_H__
#define __FILE_H__

/*
===============================================================================

	[EN] File overview: abstract file streams used by the engine. Game code never
	     calls fopen() directly; it asks the file system (idFileSystem) for an idFile
	     and reads/writes through this interface. The concrete subclasses below read
	     from a memory buffer, from a network bit message, from a real OS file, or
	     from inside a zip/pk4 archive. Most helpers (ReadInt, WriteString, Printf,
	     ...) are implemented once in File.cpp in terms of Read() and Write(), and
	     use a fixed little-endian byte layout so files are portable between machines.
	[RU] Обзор файла: абстрактные файловые потоки движка. Игровой код никогда не
	     вызывает fopen() напрямую; он просит у файловой системы (idFileSystem) объект
	     idFile и читает/пишет через этот интерфейс. Конкретные подклассы ниже читают
	     из буфера памяти, из сетевого битового сообщения, из настоящего файла ОС или
	     из zip/pk4-архива. Большинство помощников (ReadInt, WriteString, Printf, ...)
	     один раз реализованы в File.cpp через Read() и Write() и используют
	     фиксированный little-endian порядок байт, чтобы файлы были переносимы.

	[EN] Why an interface: a modder should not care whether "def/foo.def" lives as a
	     loose file in a folder or inside a .pk4 zip; idFileSystem returns the right
	     idFile subclass and the rest of the engine works the same.
	[RU] Зачем интерфейс: моддеру не важно, лежит ли "def/foo.def" обычным файлом в
	     папке или внутри zip-архива .pk4; idFileSystem вернёт нужный подкласс idFile,
	     и остальной движок работает одинаково.

===============================================================================
*/

/*
==============================================================

  File Streams.

==============================================================
*/

// mode parm for Seek
/*
====================
[EN] fsOrigin_t: starting point for idFile::Seek(offset, origin).
       FS_SEEK_CUR - offset is relative to the current position;
       FS_SEEK_END - offset is relative to the end of the file;
       FS_SEEK_SET - offset is an absolute position from the start of the file.
     (Note the non-standard order: CUR, END, SET.)
[RU] fsOrigin_t: точка отсчёта для idFile::Seek(offset, origin).
       FS_SEEK_CUR — offset относительно текущей позиции;
       FS_SEEK_END — offset относительно конца файла;
       FS_SEEK_SET — offset — абсолютная позиция от начала файла.
     (Порядок нестандартный: CUR, END, SET.)
====================
*/
typedef enum {
	FS_SEEK_CUR,
	FS_SEEK_END,
	FS_SEEK_SET
} fsOrigin_t;

class idFileSystemLocal;


/*
====================
[EN] idFile: the abstract file interface. Every method is virtual; the base
     implementations in File.cpp return failure values (0, -1, "", NULL) or do
     nothing, so subclasses override only what they support (for example,
     reading from a pk4 zip overrides Read but Write fails).
[RU] idFile: абстрактный интерфейс файла. Все методы виртуальные; базовые
     реализации в File.cpp возвращают признаки неудачи (0, -1, "", NULL) или
     ничего не делают, поэтому подклассы переопределяют только поддерживаемое
     (например, чтение из pk4 переопределяет Read, а Write не работает).
====================
*/
class idFile {
public:
	// [EN] Virtual destructor: files are deleted through an idFile pointer (CloseFile).
	// [RU] Виртуальный деструктор: файлы удаляются через указатель idFile (CloseFile).
	virtual					~idFile( void ) {};
							// Get the name of the file.
	// [EN] GetName: relative virtual path of the file, e.g. "def/player.def" (empty string in base).
	// [RU] GetName: относительный виртуальный путь файла, например "def/player.def" (в базе — пустая строка).
	virtual const char *	GetName( void );
							// Get the full file path.
	// [EN] GetFullPath: real path on disk (or path inside the pk4) for diagnostics; base returns "".
	// [RU] GetFullPath: реальный путь на диске (или путь внутри pk4) для диагностики; база возвращает "".
	virtual const char *	GetFullPath( void );
								// [EN] Read: copies up to len bytes into buffer; returns bytes actually read (0 at EOF or on error).
	// [RU] Read: копирует до len байт в buffer; возвращает число реально прочитанных байт (0 в конце файла или при ошибке).
// Read data from the file to the buffer.
	virtual int				Read( void *buffer, int len );
								// [EN] Write: writes len bytes from buffer; returns bytes actually written (0 if the file is read-only).
	// [RU] Write: пишет len байт из buffer; возвращает число реально записанных байт (0, если файл только для чтения).
// Write data from the buffer to the file.
	virtual int				Write( const void *buffer, int len );
								// [EN] Length: total size of the file in bytes (-1 in the base class).
	// [RU] Length: полный размер файла в байтах (-1 в базовом классе).
// Returns the length of the file.
	virtual int				Length( void );
								// [EN] Timestamp: file modification time (ID_TIME_T), used to reload changed resources; 0 in base.
	// [RU] Timestamp: время изменения файла (ID_TIME_T), нужно для перезагрузки изменённых ресурсов; в базе 0.
// Return a time value for reload operations.
	virtual ID_TIME_T			Timestamp( void );
								// [EN] Tell: current position in bytes from the start (-1 in base).
	// [RU] Tell: текущая позиция в байтах от начала (-1 в базе).
// Returns offset in file.
	virtual int				Tell( void );
								// [EN] ForceFlush: forces buffered write data to be flushed (and synced for handle-synced files).
	// [RU] ForceFlush: принудительно сбрасывает буферизованные данные записи (и синхронизирует для handleSync-файлов).
// Forces flush on files being writting to.
	virtual void			ForceFlush( void );
								// [EN] Flush: lets buffered data be written to disk (no-op in base and read-only files).
	// [RU] Flush: разрешает записать буферизованные данные на диск (в базе и read-only файлах ничего не делает).
// Causes any buffered data to be written to the file.
	virtual void			Flush( void );
								// [EN] Seek: moves the file position; the return value is the new absolute position (subclasses define failure values).
	// [RU] Seek: перемещает позицию в файле; возвращает новую абсолютную позицию (признак ошибки определяется подклассом).
// Seek on a file.
	virtual int				Seek( long offset, fsOrigin_t origin );
								// [EN] Rewind: seeks back to the beginning (Seek(0, FS_SEEK_SET)).
	// [RU] Rewind: возвращает позицию в начало файла (Seek(0, FS_SEEK_SET)).
// Go back to the beginning of the file.
	virtual void			Rewind( void );
								// [EN] Printf: printf-style text write; the attribute makes the compiler check format arguments.
	// [RU] Printf: запись текста в стиле printf; атрибут заставляет компилятор проверять аргументы формата.
// Like fprintf.
	virtual int				Printf( const char *fmt, ... ) id_attribute((format(printf,2,3)));
								// [EN] VPrintf: same as Printf but takes a va_list (for wrappers).
	// [RU] VPrintf: то же, что Printf, но принимает va_list (для обёрток).
// Like fprintf but with argument pointer
	virtual int				VPrintf( const char *fmt, va_list arg );
								// [EN] WriteFloatString: printf-style write that prints floats with high precision (see File.cpp).
	// [RU] WriteFloatString: запись в стиле printf, печатающая дробные числа с высокой точностью (см. File.cpp).
// Write a string with high precision floating point numbers to the file.
	virtual int				WriteFloatString( const char *fmt, ... ) id_attribute((format(printf,2,3)));
	
	// [EN] Endian-portable typed readers: each reads a fixed number of bytes and
	//      fills value; returns the number of bytes read (0 on failure / end of file).
	// [RU] Типизированные читатели с фиксированным порядком байт: каждый читает
	//      заданное число байт и заполняет value; возвращает число прочитанных байт
	//      (0 при ошибке / конце файла).
	// Endian portable alternatives to Read(...)
	virtual int				ReadInt( int &value );
	virtual int				ReadUnsignedInt( unsigned int &value );
	virtual int				ReadShort( short &value );
	virtual int				ReadUnsignedShort( unsigned short &value );
	virtual int				ReadChar( char &value );
	virtual int				ReadUnsignedChar( unsigned char &value );
	virtual int				ReadFloat( float &value );
	virtual int				ReadBool( bool &value );
	virtual int				ReadString( idStr &string );
	virtual int				ReadVec2( idVec2 &vec );
	virtual int				ReadVec3( idVec3 &vec );
	virtual int				ReadVec4( idVec4 &vec );
	virtual int				ReadVec6( idVec6 &vec );
	virtual int				ReadMat3( idMat3 &mat );
	
	// [EN] Endian-portable typed writers (fixed little-endian layout): each returns
	//      the number of bytes written, or 0 if the file is not writable.
	// [RU] Типизированные писатели с фиксированным порядком байт (little-endian): каждый
	//      возвращает число записанных байт или 0, если файл недоступен для записи.
	// Endian portable alternatives to Write(...)
	virtual int				WriteInt( const int value );
	virtual int				WriteUnsignedInt( const unsigned int value );
	virtual int				WriteShort( const short value );
	virtual int				WriteUnsignedShort( unsigned short value );
	virtual int				WriteChar( const char value );
	virtual int				WriteUnsignedChar( const unsigned char value );
	virtual int				WriteFloat( const float value );
	virtual int				WriteBool( const bool value );
	virtual int				WriteString( const char *string );
	virtual int				WriteVec2( const idVec2 &vec );
	virtual int				WriteVec3( const idVec3 &vec );
	virtual int				WriteVec4( const idVec4 &vec );
	virtual int				WriteVec6( const idVec6 &vec );
	virtual int				WriteMat3( const idMat3 &mat );
};


/*
====================
[EN] idFile_Memory: a file that lives entirely in RAM. Used for building text in
     memory, for parsing data that was already read, and as a "write file" target
     that can grow. It has a maxSize limit and a granularity step by which the
     buffer is enlarged.
[RU] idFile_Memory: файл, целиком живущий в оперативной памяти. Используется для сборки
     текста в памяти, разбора уже прочитанных данных и как цель записи, которая может
     расти. Есть предел maxSize и шаг granularity, на который увеличивается буфер.
====================
*/
class idFile_Memory : public idFile {
	friend class			idFileSystemLocal;

public:
	// [EN] Constructor: writable memory file without a name, empty, grows as data is written.
	// [RU] Конструктор: записываемый файл без имени, пустой, растёт по мере записи.
							idFile_Memory( void );	// file for writing without name
	// [EN] Constructor: writable memory file with a diagnostic name.
	// [RU] Конструктор: записываемый файл с именем для диагностики.
							idFile_Memory( const char *name );	// file for writing
	// [EN] Constructor: memory file over a caller-owned mutable buffer (writable; the caller keeps the memory alive).
	// [RU] Конструктор: файл поверх изменяемого буфера вызывающего (запись; память остаётся у вызывающего).
							idFile_Memory( const char *name, char *data, int length );	// file for writing
	// [EN] Constructor: read-only memory file over a caller-owned const buffer (used to parse already loaded data).
	// [RU] Конструктор: read-only файл поверх const-буфера вызывающего (для разбора уже загруженных данных).
							idFile_Memory( const char *name, const char *data, int length );	// file for reading
	// [EN] Destructor: frees the internal buffer if the file owns it (read-only views do not own data).
	// [RU] Деструктор: освобождает внутренний буфер, если он принадлежит файлу (read-only представления данные не владеют).
	virtual					~idFile_Memory( void );

	virtual const char *	GetName( void ) { return name.c_str(); }
	virtual const char *	GetFullPath( void ) { return name.c_str(); }
	virtual int				Read( void *buffer, int len );
	virtual int				Write( const void *buffer, int len );
	virtual int				Length( void );
	virtual ID_TIME_T			Timestamp( void );
	virtual int				Tell( void );
	virtual void			ForceFlush( void );
	virtual void			Flush( void );
	virtual int				Seek( long offset, fsOrigin_t origin );

	// [EN] MakeReadOnly: switches the file to read-only mode (further Write calls fail).
	// [RU] MakeReadOnly: переводит файл в режим только для чтения (последующие Write не работают).
							// changes memory file to read only
	virtual void			MakeReadOnly( void );
	// [EN] Clear: empties the file; freeMemory == false keeps the allocated buffer for reuse.
	// [RU] Clear: очищает файл; freeMemory == false оставляет выделенный буфер для повторного использования.
							// clear the file
	virtual void			Clear( bool freeMemory = true );
							// set data for reading
	// [EN] SetData: makes the file a read-only view over the given data (no copy).
	// [RU] SetData: делает файл read-only представлением над data (без копирования).
	void					SetData( const char *data, int length );
							// returns const pointer to the memory buffer
	// [EN] GetDataPtr: returns the raw buffer pointer (start of the data, not the current position).
	// [RU] GetDataPtr: возвращает указатель на сырой буфер (начало данных, а не текущую позицию).
	const char *			GetDataPtr( void ) const { return filePtr; }
							// set the file granularity
	// [EN] SetGranularity: sets the growth step (bytes) when Write needs more space.
	// [RU] SetGranularity: задаёт шаг роста (в байтах), когда Write нужно больше места.
	void					SetGranularity( int g ) { assert( g > 0 ); granularity = g; }

private:
	// [EN] name: diagnostic file name returned by GetName()/GetFullPath().
	// [RU] name: имя файла для диагностики, его возвращают GetName()/GetFullPath().
	idStr					name;			// name of the file
	// [EN] mode: access mode flags (read / write / append), see File.cpp constants.
	// [RU] mode: флаги режима доступа (чтение / запись / дозапись), см. константы в File.cpp.
	int						mode;			// open mode
	// [EN] maxSize: upper limit for fileSize while writing.
	// [RU] maxSize: верхний предел для fileSize при записи.
	int						maxSize;		// maximum size of file
	// [EN] fileSize: current logical size of the data in bytes.
	// [RU] fileSize: текущий логический размер данных в байтах.
	int						fileSize;		// size of the file
	// [EN] allocated: actual capacity of the buffer in bytes.
	// [RU] allocated: фактическая ёмкость буфера в байтах.
	int						allocated;		// allocated size
	// [EN] granularity: growth step in bytes when the buffer must be enlarged.
	// [RU] granularity: шаг увеличения буфера в байтах.
	int						granularity;	// file granularity
	// [EN] filePtr: start of the data buffer.
	// [RU] filePtr: начало буфера данных.
	char *					filePtr;		// buffer holding the file data
	// [EN] curPtr: current position pointer inside the buffer.
	// [RU] curPtr: указатель текущей позиции внутри буфера.
	char *					curPtr;			// current read/write pointer
};


/*
====================
[EN] idFile_BitMsg: adapts an idBitMsg (the bit-packed network message buffer) to
     the idFile interface, so ordinary file helpers can read/write fields straight
     from network packets. The message object is owned by the caller.
[RU] idFile_BitMsg: адаптер idBitMsg (буфера сетевого сообщения с побитовой упаковкой)
     под интерфейс idFile, чтобы обычные файловые помощники могли читать/писать поля
     прямо в сетевых пакетах. Объект сообщения принадлежит вызывающему.
====================
*/
class idFile_BitMsg : public idFile {
	friend class			idFileSystemLocal;

public:
	// [EN] Constructor: read/write view over msg.
	// [RU] Конструктор: представление для чтения/записи поверх msg.
							idFile_BitMsg( idBitMsg &msg );
	// [EN] Constructor: read-only view over a const message.
	// [RU] Конструктор: представление только для чтения поверх const-сообщения.
							idFile_BitMsg( const idBitMsg &msg );
	virtual					~idFile_BitMsg( void );

	virtual const char *	GetName( void ) { return name.c_str(); }
	virtual const char *	GetFullPath( void ) { return name.c_str(); }
	virtual int				Read( void *buffer, int len );
	virtual int				Write( const void *buffer, int len );
	virtual int				Length( void );
	virtual ID_TIME_T			Timestamp( void );
	virtual int				Tell( void );
	virtual void			ForceFlush( void );
	virtual void			Flush( void );
	virtual int				Seek( long offset, fsOrigin_t origin );

private:
	// [EN] name: diagnostic file name.
	// [RU] name: имя файла для диагностики.
	idStr					name;			// name of the file
	// [EN] mode: access mode flags (read / write).
	// [RU] mode: флаги режима доступа (чтение / запись).
	int						mode;			// open mode
	// [EN] msg: pointer to the wrapped network message (not owned).
	// [RU] msg: указатель на обёрнутое сетевое сообщение (не владеет им).
	idBitMsg *				msg;
};


/*
====================
[EN] idFile_Permanent: a real file on the OS file system accessed through stdio
     (FILE *). Created by the file system for loose files in the game folders
     (base/, mod folder, writable save/config files).
[RU] idFile_Permanent: настоящий файл в файловой системе ОС, доступный через stdio
     (FILE *). Создаётся файловой системой для обычных файлов в папках игры
     (base/, папка мода, записываемые сохранения/конфиги).
====================
*/
class idFile_Permanent : public idFile {
	friend class			idFileSystemLocal;

public:
	// [EN] Constructor: creates an unopened file object (the file system fills the fields).
	// [RU] Конструктор: создаёт ещё не открытый файл (поля заполняет файловая система).
							idFile_Permanent( void );
	virtual					~idFile_Permanent( void );

	virtual const char *	GetName( void ) { return name.c_str(); }
	virtual const char *	GetFullPath( void ) { return fullPath.c_str(); }
	virtual int				Read( void *buffer, int len );
	virtual int				Write( const void *buffer, int len );
	virtual int				Length( void );
	virtual ID_TIME_T			Timestamp( void );
	virtual int				Tell( void );
	virtual void			ForceFlush( void );
	virtual void			Flush( void );
	virtual int				Seek( long offset, fsOrigin_t origin );

	// [EN] GetFilePtr: exposes the underlying stdio FILE handle (used by Unzip and special loaders).
	// [RU] GetFilePtr: отдаёт нижележащий handle stdio FILE (используется Unzip и особыми загрузчиками).
	// returns file pointer
	FILE *					GetFilePtr( void ) { return o; }

private:
	// [EN] name: virtual path relative to the game folders ("def/foo.def").
	// [RU] name: виртуальный путь относительно папок игры ("def/foo.def").
	idStr					name;			// relative path of the file - relative path
	// [EN] fullPath: actual OS path to the file on disk.
	// [RU] fullPath: настоящий путь к файлу на диске.
	idStr					fullPath;		// full file path - OS path
	// [EN] mode: open mode flags (read/write/append).
	// [RU] mode: флаги режима открытия (чтение/запись/дозапись).
	int						mode;			// open mode
	// [EN] fileSize: cached size of the file in bytes.
	// [RU] fileSize: кэшированный размер файла в байтах.
	int						fileSize;		// size of the file
	// [EN] o: stdio file handle, NULL when not open.
	// [RU] o: handle stdio, NULL если файл не открыт.
	FILE *					o;				// file handle
	// [EN] handleSync: true for files that must flush every write immediately (configs/saves survive a crash).
	// [RU] handleSync: true для файлов, сбрасывающих каждую запись сразу (конфиги/сохранения переживают падение).
	bool					handleSync;		// true if written data is immediately flushed
};


/*
====================
[EN] idFile_InZip: a read-only file inside a zip archive (in Doom 3 these are .pk4
     files). It keeps a copy of the unzip entry and a position inside the
     uncompressed data; writing is not supported.
[RU] idFile_InZip: файл только для чтения внутри zip-архива (в Doom 3 это .pk4).
     Хранит копию записи unzip и позицию внутри распакованных данных; запись не
     поддерживается.
====================
*/
class idFile_InZip : public idFile {
	friend class			idFileSystemLocal;

public:
	// [EN] Constructor: creates an empty zip file object (filled by the file system after opening).
	// [RU] Конструктор: создаёт пустой объект файла из архива (заполняется файловой системой при открытии).
							idFile_InZip( void );
	virtual					~idFile_InZip( void );

	virtual const char *	GetName( void ) { return name.c_str(); }
	virtual const char *	GetFullPath( void ) { return fullPath.c_str(); }
	virtual int				Read( void *buffer, int len );
	virtual int				Write( const void *buffer, int len );
	virtual int				Length( void );
	virtual ID_TIME_T			Timestamp( void );
	virtual int				Tell( void );
	virtual void			ForceFlush( void );
	virtual void			Flush( void );
	virtual int				Seek( long offset, fsOrigin_t origin );

private:
	// [EN] name: path of the file inside the archive.
	// [RU] name: путь файла внутри архива.
	idStr					name;			// name of the file in the pak
	// [EN] fullPath: archive path plus the inner path, for diagnostics.
	// [RU] fullPath: путь архива плюс внутренний путь, для диагностики.
	idStr					fullPath;		// full file path including pak file name
	// [EN] zipFilePos: offset of the file-info record in the zip archive.
	// [RU] zipFilePos: смещение записи с информацией о файле в zip-архиве.
	int						zipFilePos;		// zip file info position in pak
	// [EN] fileSize: uncompressed size of the file in bytes.
	// [RU] fileSize: размер файла после распаковки в байтах.
	int						fileSize;		// size of the file
	// [EN] z: pointer to the Unzip::fileInfo_t describing the entry (see Unzip.h).
	// [RU] z: указатель на Unzip::fileInfo_t с описанием записи (см. Unzip.h).
	void *					z;				// unzip info
};

#endif /* !__FILE_H__ */
