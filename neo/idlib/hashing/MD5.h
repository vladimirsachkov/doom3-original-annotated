/*
=============================================================================

  MD5 checksum header.

=============================================================================
*/
// [EN] MD5 checksum header and license block.
// [RU] Заголовок и лицензийный блок алгоритма MD5.

#ifndef __MD5_H__
#define __MD5_H__

/*
=============================================================================

  Calculates a checksum for a block of data
  using the MD5 message-digest algorithm.

=============================================================================
*/
// [EN] Calculates a checksum for a block of data using the MD5 message-digest algorithm.
// [RU] Вычисляет контрольную сумму для блока данных с использованием алгоритма message-digest MD5.

/*
=============================================================================

=============================================================================
*/

// [EN] MD5 block checksum function.
// [RU] Функция вычисления контрольной суммы MD5 для блока данных.
unsigned long MD5_BlockChecksum( const void *data, int length );

#endif /* !__MD5_H__ */