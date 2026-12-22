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

// [EN] Include guard for the compressor header. / [RU] Защита от повторного включения заголовка компрессора.
#ifndef __COMPRESSOR_H__
// [EN] Defines the include guard macro. / [RU] Определяет макрос защиты от повторного включения.
#define __COMPRESSOR_H__

/*
===============================================================================

	idCompressor is a layer ontop of idFile which provides lossless data
	compression. The compressor can be used as a regular file and multiple
	compressors can be stacked ontop of each other.

===============================================================================
*/

/*
[EN] idCompressor: a layer on top of idFile that provides lossless data compression. It can be used as a regular file, and multiple compressors can be stacked on top of each other.
[RU] idCompressor: слой поверх idFile, обеспечивающий сжатие данных без потерь. Его можно использовать как обычный файл, а несколько компрессоров могут быть вложены друг в друга.
*/
class idCompressor : public idFile {
public:
							// compressor allocation
	        // [RU] Выделение (создание) компрессора.
	        /*
	===================
	[EN] idCompressor::AllocNoCompression: Creates a pass-through compressor (idCompressor_None) that stores data without compression.
	[RU] idCompressor::AllocNoCompression: Создаёт сквозной компрессор (idCompressor_None), сохраняющий данные без сжатия.
	@return [EN] Newly allocated compressor. [RU] Новый выделенный компрессор.
	===================
	*/
	static idCompressor *	AllocNoCompression( void );
	/*
	===================
	[EN] idCompressor::AllocBitStream: Creates a bit-stream compression base (idCompressor_BitStream) that packs and unpacks words of a configurable bit length.
	[RU] idCompressor::AllocBitStream: Создаёт базовый побитовый компрессор (idCompressor_BitStream), упаковывающий и распаковывающий слова настраиваемой битовой длины.
	@return [EN] Newly allocated compressor. [RU] Новый выделенный компрессор.
	===================
	*/
	static idCompressor *	AllocBitStream( void );
	/*
	===================
	[EN] idCompressor::AllocRunLength: Creates a run-length compressor (idCompressor_RunLength) operating on words of the configured bit length.
	[RU] idCompressor::AllocRunLength: Создаёт компрессор серий (idCompressor_RunLength), работающий со словами заданной битовой длины.
	@return [EN] Newly allocated compressor. [RU] Новый выделенный компрессор.
	===================
	*/
	static idCompressor *	AllocRunLength( void );
	/*
	===================
	[EN] idCompressor::AllocRunLength_ZeroBased: Creates a run-length compressor for data with many zero bits with arbitrary word size (idCompressor_RunLength_ZeroBased).
	[RU] idCompressor::AllocRunLength_ZeroBased: Создаёт компрессор серий для данных с большим количеством нулевых битов и произвольным размером слова (idCompressor_RunLength_ZeroBased).
	@return [EN] Newly allocated compressor. [RU] Новый выделенный компрессор.
	===================
	*/
	static idCompressor *	AllocRunLength_ZeroBased( void );
	/*
	===================
	[EN] idCompressor::AllocHuffman: Creates a Huffman compressor (idCompressor_Huffman).
	[RU] idCompressor::AllocHuffman: Создаёт компрессор Хаффмана (idCompressor_Huffman).
	@return [EN] Newly allocated compressor. [RU] Новый выделенный компрессор.
	===================
	*/
	static idCompressor *	AllocHuffman( void );
	/*
	===================
	[EN] idCompressor::AllocArithmetic: Creates an arithmetic-coder compressor (idCompressor_Arithmetic).
	[RU] idCompressor::AllocArithmetic: Создаёт арифметический компрессор (idCompressor_Arithmetic).
	@return [EN] Newly allocated compressor. [RU] Новый выделенный компрессор.
	===================
	*/
	static idCompressor *	AllocArithmetic( void );
	/*
	===================
	[EN] idCompressor::AllocLZSS: Creates an LZSS compressor (idCompressor_LZSS).
	[RU] idCompressor::AllocLZSS: Создаёт LZSS-компрессор (idCompressor_LZSS).
	@return [EN] Newly allocated compressor. [RU] Новый выделенный компрессор.
	===================
	*/
	static idCompressor *	AllocLZSS( void );
	/*
	===================
	[EN] idCompressor::AllocLZSS_WordAligned: Creates an LZSS compressor with word-aligned offset/length encoding (idCompressor_LZSS_WordAligned).
	[RU] idCompressor::AllocLZSS_WordAligned: Создаёт LZSS-компрессор с выравниванием полей смещения/длины по словам (idCompressor_LZSS_WordAligned).
	@return [EN] Newly allocated compressor. [RU] Новый выделенный компрессор.
	===================
	*/
	static idCompressor *	AllocLZSS_WordAligned( void );
	/*
	===================
	[EN] idCompressor::AllocLZW: Creates an LZW compressor (idCompressor_LZW).
	[RU] idCompressor::AllocLZW: Создаёт LZW-компрессор (idCompressor_LZW).
	@return [EN] Newly allocated compressor. [RU] Новый выделенный компрессор.
	===================
	*/
	static idCompressor *	AllocLZW( void );

							// initialization
	        // [RU] Инициализация.
	        /*
	===================
	[EN] idCompressor::Init: Attaches the compressor to the underlying file f and selects compression or decompression mode with the given word length.
	[RU] idCompressor::Init: Подключает компрессор к нижележащему файлу f и выбирает режим сжатия или распаковки с заданной длиной слова.
	@param f [EN] Underlying idFile to wrap. [RU] Обёртываемый файл idFile.
	@param compress [EN] True for compression/write mode, false for decompression/read mode. [RU] true — режим сжатия/записи, false — режим распаковки/чтения.
	@param wordLength [EN] Word size in bits used by the compressor (range depends on implementation; BitStream asserts 1..32). [RU] Размер слова в битах, используемый компрессором (диапазон зависит от реализации; BitStream проверяет 1..32).
	===================
	*/
	virtual void			Init( idFile *f, bool compress, int wordLength ) = 0;
	/*
	===================
	[EN] idCompressor::FinishCompress: Finalizes compression, flushing any remaining compressed block or data to the underlying file.
	[RU] idCompressor::FinishCompress: Завершает сжатие, сбрасывая оставшийся сжатый блок или данные в нижележащий файл.
	===================
	*/
	virtual void			FinishCompress( void ) = 0;
	/*
	===================
	[EN] idCompressor::GetCompressionRatio: Returns the achieved compression ratio as a percentage of saved bytes (0 when no compression is performed).
	[RU] idCompressor::GetCompressionRatio: Возвращает достигнутую степень сжатия в процентах сэкономленных байт (0, если сжатие не выполняется).
	@return [EN] Compression ratio percentage. [RU] Процент сжатия.
	===================
	*/
	virtual float			GetCompressionRatio( void ) const = 0;

							// common idFile interface
	        // [RU] Общий интерфейс idFile.
	        /*
	===================
	[EN] idCompressor::GetName: Returns the name of the underlying file, or an empty string if no file is attached.
	[RU] idCompressor::GetName: Возвращает имя нижележащего файла или пустую строку, если файл не подключён.
	@return [EN] File name string. [RU] Строка имени файла.
	===================
	*/
	virtual const char *	GetName( void ) = 0;
	/*
	===================
	[EN] idCompressor::GetFullPath: Returns the full path of the underlying file, or an empty string if unavailable.
	[RU] idCompressor::GetFullPath: Возвращает полный путь нижележащего файла или пустую строку, если он недоступен.
	@return [EN] Full path string. [RU] Строка полного пути.
	===================
	*/
	virtual const char *	GetFullPath( void ) = 0;
	/*
	===================
	[EN] idCompressor::Read: Reads up to outLength bytes into outData, decompressing data as needed.
	[RU] idCompressor::Read: Читает до outLength байт в outData, при необходимости распаковывая данные.
	@param outData [EN] Destination buffer for read bytes. [RU] Буфер назначения для прочитанных байт.
	@param outLength [EN] Maximum number of bytes to read. [RU] Максимальное число читаемых байт.
	@return [EN] Number of bytes actually read, or 0 if not in read mode or no data is available. [RU] Число фактически прочитанных байт или 0, если не в режиме чтения или данные отсутствуют.
	===================
	*/
	virtual int				Read( void *outData, int outLength ) = 0;
	/*
	===================
	[EN] idCompressor::Write: Compresses and writes inLength bytes from inData to the underlying file.
	[RU] idCompressor::Write: Сжимает и записывает inLength байт из inData в нижележащий файл.
	@param inData [EN] Buffer containing bytes to compress and write. [RU] Буфер с байтами для сжатия и записи.
	@param inLength [EN] Number of bytes to write. [RU] Число записываемых байт.
	@return [EN] Number of bytes written (implementations may return 0 when not compressing or input is empty). [RU] Число записанных байт (реализации могут вернуть 0, если сжатие не выполняется или вход пуст).
	===================
	*/
	virtual int				Write( const void *inData, int inLength ) = 0;
	/*
	===================
	[EN] idCompressor::Length: Returns the current length of the represented file/stream as reported by the underlying file.
	[RU] idCompressor::Length: Возвращает текущую длину представляемого файла/потока по данным нижележащего файла.
	@return [EN] File length. [RU] Длина файла.
	===================
	*/
	virtual int				Length( void ) = 0;
	/*
	===================
	[EN] idCompressor::Timestamp: Returns the modification timestamp from the underlying file.
	[RU] idCompressor::Timestamp: Возвращает временную метку изменения нижележащего файла.
	@return [EN] File modification timestamp. [RU] Временная метка изменения файла.
	===================
	*/
	virtual ID_TIME_T			Timestamp( void ) = 0;
	/*
	===================
	[EN] idCompressor::Tell: Returns the current read/write position in the underlying file.
	[RU] idCompressor::Tell: Возвращает текущую позицию чтения/записи в нижележащем файле.
	@return [EN] Current file position. [RU] Текущая позиция в файле.
	===================
	*/
	virtual int				Tell( void ) = 0;
	/*
	===================
	[EN] idCompressor::ForceFlush: Forces all buffered data to be written directly to the underlying file.
	[RU] idCompressor::ForceFlush: Принудительно записывает все буферизованные данные непосредственно в нижележащий файл.
	===================
	*/
	virtual void			ForceFlush( void ) = 0;
	/*
	===================
	[EN] idCompressor::Flush: Flushes buffered output to the underlying file.
	[RU] idCompressor::Flush: Сбрасывает буферизованный вывод в нижележащий файл.
	===================
	*/
	virtual void			Flush( void ) = 0;
	/*
	===================
	[EN] idCompressor::Seek: Seeks in the file to the given offset relative to origin.
	[RU] idCompressor::Seek: Перемещает позицию в файле на заданное смещение относительно origin.
	@param offset [EN] Byte offset to seek by. [RU] Смещение в байтах.
	@param origin [EN] Seek origin (fsOrigin_t: set/current/end). [RU] Начало отсчёта (fsOrigin_t: начало/текущая позиция/конец).
	@return [EN] Zero on success (fseek-style result). [RU] 0 при успехе (результат в стиле fseek).
	===================
	*/
	virtual int				Seek( long offset, fsOrigin_t origin ) = 0;
};

#endif /* !__COMPRESSOR_H__ */
