/*
=============================================================================

  MD4 checksum header.

=============================================================================
*/
// [EN] MD4 checksum header and license block.
// [RU] Заголовок и лицензийный блок алгоритма MD4.

#ifndef __MD4_H__
#define __MD4_H__

/*
=============================================================================

  Calculates a checksum for a block of data
  using the MD4 message-digest algorithm.

=============================================================================
*/
// [EN] Calculates a checksum for a block of data using the MD4 message-digest algorithm.
// [RU] Вычисляет контрольную сумму для блока данных с использованием алгоритма mensaje-digest MD4.

/*
=============================================================================

=============================================================================
*/

// [EN] MD4 block checksum function.
// [RU] Функция вычисления контрольной суммы MD4 для блока данных.
unsigned long MD4_BlockChecksum( const void *data, int length );

#endif /* !__MD4_H__ */