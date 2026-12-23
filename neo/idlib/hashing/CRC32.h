/*
=============================================================================

  CRC32 checksum header.

=============================================================================
*/
// [EN] CRC32 checksum header and license block.
// [RU] Заголовок и лицензийный блок алгоритма CRC-32.

#ifndef __CRC32_H__
#define __CRC32_H__

/*
=============================================================================

  Calculates a checksum for a block of data
  using the CRC-32 algorithm.

=============================================================================
*/
// [EN] Calculates a checksum for a block of data using the CRC-32 algorithm.
// [RU] Вычисляет контрольную сумму для блока данных с использованием алгоритма CRC-32.

/*
=============================================================================

=============================================================================
*/

// [EN] Initialize CRC-32 checksum.
// [RU] Инициализация контрольной суммы CRC-32.
void CRC32_InitChecksum( unsigned long &crcvalue);
// [EN] Update CRC-32 checksum with new data.
// [RU] Обновление контрольной суммы CRC-32 новыми данными.
void CRC32_UpdateChecksum( unsigned long &crcvalue, const void *data, int length);
// [EN] Finish CRC-32 checksum computation and return the value.
// [RU] Завершение вычисления контрольной суммы CRC-32 и возврат значения.
void CRC32_FinishChecksum( unsigned long &crcvalue);
// [EN] Calculate CRC-32 block checksum.
// [RU] Вычисление контрольной суммы CRC-32 для блока данных.
unsigned long CRC32_BlockChecksum( const void *data, int length );

#endif /* !__CRC32_H__ */