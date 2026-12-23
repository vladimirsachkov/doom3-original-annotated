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

// [EN] __SYS_TYPEINFO_H__: include guard for the type-info header.
// [RU] __SYS_TYPEINFO_H__: страж включения заголовка информации о типах.
/*
 * ===============================================================================
 * [EN] File overview (TypeInfo.h): public interface of the runtime type-information/reflection debug tools
 *      implemented in TypeInfo.cpp. The functions let developers find a field name by byte offset, print/dump/inject
 *      object fields using generated class metadata, and list classes or save/compare/dump game state from the
 *      console. They are diagnostics for debugging object memory, not normal gameplay APIs.
 *
 * [RU] Обзор файла (TypeInfo.h): публичный интерфейс отладочных инструментов рефлексии/информации о типах,
 *      реализованных в TypeInfo.cpp. Функции позволяют найти имя поля по байтовому смещению,
 *      печатать/выгружать/заполнять поля объекта по сгенерированным метаданным классов, а также из консоли
 *      перечислять классы и сохранять/сравнивать/дамплить состояние игры. Это диагностика памяти объектов, а не
 *      обычный игровой API.
 * ===============================================================================
 */
#ifndef __SYS_TYPEINFO_H__
#define __SYS_TYPEINFO_H__

/*
 * ====================
 * [EN] Original section banner: Game Type Info. [RU] Original English banner preserved below; Russian
 *      translation follows after it.
 * [RU] Оригинальный баннер раздела: Game Type Info. [EN] Оригинальный английский баннер сохранён ниже; перевод
 *      следует после него.
 * ====================
 */
/*
===================================================================================

	Game Type Info

===================================================================================
*/
// [EN] Translation of the preserved banner above: Game Type Info (runtime metadata about game classes).
// [RU] Перевод сохранённого выше баннера: информация о типах игры (метаданные классов во время выполнения).

/*
 * ====================
 * [EN] GetTypeVariableName: returns a human-readable "Class::field" name for the class member containing byte
 *      offset offset. Walks classTypeInfo (and superclasses when the offset is below the class's first variable) and
 *      uses a static 1024-byte result buffer. Original limitations: walks to first variable with offset >= requested
 *      and reports the previous entry as field name (so offsets in gaps/padding may be attributed to the previous
 *      field); returns <unknown>/<unknown type> when metadata is missing.
 * [RU] GetTypeVariableName: возвращает читаемое имя "Class::field" для поля класса, содержащего байтовое
 *      смещение offset. Ищет по classTypeInfo (и суперклассам, если смещение меньше первого поля класса), использует
 *      статический буфер результата на 1024 байта. Оригинальные ограничения: берёт первое поле с offset >=
 *      запрошенного и сообщает предыдущую запись как имя поля (смещения в промежутках/выравнивании могут приписаться
 *      предыдущему полю); при отсутствии метаданных возвращает <unknown>/<unknown type>.
 * @param typeName [EN] name of the class/struct to inspect, e.g. idEntity; compared case-insensitively
 *      against classTypeInfo[].typeName. [RU] имя класса/структуры для анализа, например
 *      idEntity; сравнивается без учёта регистра с classTypeInfo[].typeName.
 * @param offset [EN] byte offset inside the object for which to identify the containing member. [RU] байтовое
 *      смещение внутри объекта, для которого нужно определить поле.
 * @return [EN] pointer to a static string buffer containing "Type::member" or "Type::<unknown>"; overwritten
 *      by the next call and not thread-safe. [RU] указатель на статический строковый буфер с
 *      "Type::member" или "Type::<unknown>"; перезаписывается следующим вызовом, не потокобезопасно.
 * ====================
 */
const char *	GetTypeVariableName( const char *typeName, int offset );

/*
 * ====================
 * [EN] PrintType: prints every reflected member of the object at typePtr to the common console using
 *      PrintVariable, recursing into base classes and nested class/struct members. Does not modify the object;
 *      silently does nothing if typeName is not present in classTypeInfo.
 * [RU] PrintType: печатает все отражённые поля объекта по адресу typePtr в консоль через PrintVariable,
 *      рекурсивно обходя базовые классы и вложенные классы/структуры. Не изменяет объект; молча ничего не делает,
 *      если typeName отсутствует в classTypeInfo.
 * @param typePtr [EN] pointer to the object whose fields should be printed; must match typeName's layout.
 *      [RU] указатель на объект, поля которого нужно напечатать; должен соответствовать
 *      раскладке typeName.
 * @param typeName [EN] reflected class/struct type name to look up and describe (for example idVec3 or
 *      idEntity). [RU] имя отражённого класса/структуры для поиска и описания (например
 *      idVec3 или idEntity).
 * ====================
 */
void			PrintType( const void *typePtr, const char *typeName );
/*
 * ====================
 * [EN] WriteTypeToFile: writes all reflected fields of typePtr in "scope::name = value" text form to an open
 *      idFile. Unlike WriteGameState it writes every field (no render-handle/savegame filtering) and warns on
 *      #INF/#IND/#NAN-like values.
 * [RU] WriteTypeToFile: записывает все отражённые поля typePtr в текстовом виде "scope::name = value" в открытый
 *      idFile. В отличие от WriteGameState пишет все поля (без фильтрации render-дескрипторов/сохраняемых полей) и
 *      предупреждает о значениях вида #INF/#IND/#NAN.
 * @param fp [EN] already-open output file; must not be NULL (dereferenced for each written line). [RU] уже
 *      открытый выходной файл; не должен быть NULL (разыменовывается при каждой записи).
 * @param typePtr [EN] pointer to the object to dump. [RU] указатель на объект для выгрузки.
 * @param typeName [EN] reflected class/struct name of typePtr. [RU] имя отражённого класса/структуры объекта
 *      typePtr.
 * ====================
 */
void			WriteTypeToFile( idFile *fp, const void *typePtr, const char *typeName );
/*
 * ====================
 * [EN] InitTypeVariables: fills every reflected field of the object with the same repeated byte value (memset),
 *      skipping renderer handle fields. Useful to make uninitialized/debug patterns visible; the object is modified
 *      in place.
 * [RU] InitTypeVariables: заполняет все отражённые поля объекта одним повторяющимся байтом (memset), пропуская
 *      поля render-дескрипторов. Помогает делать неинициализированные/отладочные шаблоны видимыми; объект изменяется
 *      на месте.
 * @param typePtr [EN] pointer to the object to fill; NULL is ignored by InitVariable. [RU] указатель на
 *      заполняемый объект; NULL игнорируется InitVariable.
 * @param typeName [EN] reflected class/struct type name used to walk fields. [RU] имя отражённого
 *      класса/структуры для обхода полей.
 * @param value [EN] byte value passed to memset (for example 0xcd); only low 8 bits are used. [RU] байтовое
 *      значение для memset (например 0xcd); используется только младшие 8 бит.
 * ====================
 */
void			InitTypeVariables( const void *typePtr, const char *typeName, int value );

/*
 * ====================
 * [EN] ListTypeInfo_f: console command callback (`listTypeInfo`) that prints reflected class/struct names,
 *      superclass names and sizes. With argument "size" sorts by size ascending, otherwise sorts alphabetically by
 *      type name.
 * [RU] ListTypeInfo_f: обработчик консольной команды (`listTypeInfo`), печатает имена отражённых
 *      классов/структур, имена суперклассов и размеры. С аргументом "size" сортирует по возрастанию размера, иначе —
 *      по алфавиту имён типов.
 * @param args [EN] console command arguments; args[1] == "size" selects size sorting. [RU] аргументы
 *      консольной команды; args[1] == "size" включает сортировку по размеру.
 * ====================
 */
void			ListTypeInfo_f( const idCmdArgs &args );

/*
 * ====================
 * [EN] WriteGameState_f: console callback (`writeGameState`) that dumps reflected fields of every spawned entity
 *      to a text file (default GameState.txt; args[1] selects name, extension forced to .gameState.txt). Read-only on
 *      game objects; creates/overwrites the dump file.
 * [RU] WriteGameState_f: консольный обработчик (`writeGameState`), выгружающий отражённые поля всех заспавненных
 *      сущностей в текстовый файл (по умолчанию GameState.txt; args[1] задаёт имя, расширение принудительно
 *      .gameState.txt). Объекты игры не меняет; создаёт/перезаписывает файл дампа.
 * @param args [EN] console arguments; optional args[1] base filename before extension normalization. [RU]
 *      аргументы консоли; необязательный args[1] — базовое имя файла до нормализации расширения.
 * ====================
 */
void			WriteGameState_f( const idCmdArgs &args );
/*
 * ====================
 * [EN] CompareGameState_f: console callback (`compareGameState`) that re-reads a state dump and warns when any
 *      entity field differs from the current live value, ignoring render handles and fields allowed to change.
 *      Original layout requires entities still present and same class/order; read-only on game.
 * [RU] CompareGameState_f: консольный обработчик (`compareGameState`), перечитывающий дамп состояния и
 *      предупреждающий об отличии любого поля сущности от текущего значения, игнорируя render-дескрипторы и поля,
 *      которым разрешено меняться. Оригинал требует наличия сущностей и совпадения класса/порядка; игру не изменяет.
 * @param args [EN] console arguments; optional args[1] base filename, extension forced to .gameState.txt.
 *      [RU] аргументы консоли; необязательный args[1] — базовое имя, расширение принудительно
 *      .gameState.txt.
 * ====================
 */
void			CompareGameState_f( const idCmdArgs &args );
/*
 * ====================
 * [EN] TestSaveGame_f: developer console helper (`testSaveGame <mapName>`) that queues for immediate execution:
 *      map <name>, saveGame test_<sanitized name>, loadGame test_<sanitized name>, then quit. Used to smoke-test
 *      save/load round trips; throws away any unsaved session and exits the game. Catches idException ERR_DROP around
 *      queued commands.
 * [RU] TestSaveGame_f: вспомогательная консольная команда разработчика (`testSaveGame <mapName>`), ставящая на
 *      немедленное выполнение: map <имя>, saveGame test_<очищенное имя>, loadGame test_<очищенное имя>, затем quit.
 *      Нужна для быстрой проверки цикла сохранения/загрузки; несохранённая сессия теряется, игра завершается. Ловит
 *      idException ERR_DROP вокруг постановки команд.
 * @param args [EN] console arguments; args[1] is the map name to load and use in save name (must be given,
 *      otherwise prints usage). [RU] аргументы консоли; args[1] — имя карты для загрузки и
 *      формирования имени сохранения (обязательно, иначе печатает подсказку).
 * ====================
 */
void			TestSaveGame_f( const idCmdArgs &args );

#endif /* !__SYS_TYPEINFO_H__ */
