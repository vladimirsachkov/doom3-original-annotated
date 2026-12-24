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
=============================================================================
[EN] File overview (SaveGame.cpp): implementation of Doom 3 savegame
     serialization. idSaveGame writes a save file: registers objects with
     AddObject, writes primitive/value types/strings/vectors/bounds/matrices/
     dicts/decl references/render entities/lights/sounds/views/usercmds/
     traces/trace and clip models/sound commands/build number, and recursively
     calls each class's Save method in superclass-first order via CallSave_r.
     idRestoreGame reads the file back: creates instances of all saved classes,
     restores their fields via CallRestore_r (superclass first), rebuilds
     render entity/light state, re-emits sound commands and (under debug)
     compares dumped game states. Changes how saved games are written/read and
     thus resume/fixup of the whole game world; must remain compatible with
     saves (build number checks, safe defaults).
[RU] Обзор файла (SaveGame.cpp): реализация сериализации сохранений Doom 3.
     idSaveGame пишет файл сохранения: регистрирует объекты через AddObject,
     пишет примитивы/строки/векторы/рамки/матрицы/словари/ссылки на декларации/
     render entity/свет/звуки/виды/usercmd/трассировки/модели трассировки и
     клипы/звуковые команды/номер сборки, рекурсивно вызывает Save каждого
     класса в порядке «сначала предок» через CallSave_r. idRestoreGame читает
     файл обратно: создаёт экземпляры всех сохранённых классов, восстанавливает
     поля через CallRestore_r (сначала предок), пересобирает render entity/
     свет, заново шлёт звуковые команды и (в отладке) сравнивает дампы
     состояния. Меняет запись/чтение сохранений и, значит, возобновление и
     достройку всего игрового мира; должна сохранять совместимость (проверка
     номера сборки, безопасные значения по умолчанию).
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления).
#include "../../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: all game classes whose Save/Restore are called through class type info. / [RU] Главный заголовок игры: игровые классы, чьи Save/Restore вызываются через информацию о типе.
#include "../Game_local.h"

// [EN] Runtime type info header (idTypeInfo, super chain, Save/Restore method pointers). / [RU] Заголовок информации о типах (idTypeInfo, цепочка предков, указатели методов Save/Restore).
#include "TypeInfo.h"

/*
=============================================================================
[EN] Existing overview comment translated: Save games are implemented in two
     classes, idSaveGame and idRestoreGame, with write/read functions for
     common types. They are passed to each entity/object to archive itself;
     each class implements save/restore for its own data. When restoring, all
     objects are instantiated, then restore is called on each, superclass
     first, then subclasses.
     Pointers are restored by saving an object index for each unique object
     pointer and adding them to a list; restore instantiates all objects in the
     list before calling Restore so returned pointers are valid. No object's
     Restore should rely on another object being fully instantiated until the
     restore process completes; post-restore fixup should post 0-delay events.
     The savegame header has Game Name, Version, Map Name and Player
     Persistent Info. Version changes make saves incompatible and the game
     restarts the level from the beginning with persistent info. Changes not
     breaking compatibility can use the build number as savegame version;
     later versions restore old saves by ignoring unused data and initializing
     new variables safely. The head of the save has enough info to restart the
     player at the level beginning if the file is unloadable (e.g. script
     changes).
[RU] Перевод существующего комментария обзора: сохранения реализованы двумя
     классами idSaveGame и idRestoreGame с функциями записи/чтения общих типов.
     Они передаются каждой сущности/объекту для архивации; каждый класс
     реализует save/restore собственных данных. При восстановлении все объекты
     создаются, затем у каждого вызывается Restore: сначала предок, затем
     наследники.
     Указатели восстанавливаются по индексу объекта для каждого уникального
     указателя в списке; restore создаёт все объекты списка до вызова Restore,
     чтобы указатели были валидны. Ни один Restore не должен полагаться на
     полную готовность других объектов до конца восстановления; пост-фиксацию
     делать событиями с задержкой 0.
     Заголовок сохранения содержит имя игры, версию, имя карты и постоянные
     данные игрока. Смена версии делает сохранения несовместимыми — игра
     начинает уровень с начала с постоянными данными игрока. Изменения без
     разрыва совместимости могут использовать номер сборки как версию:
     новые версии восстанавливают старые, игнорируя лишние данные и безопасно
     инициализируя новые переменные. В начале сохранения достаточно данных для
     перезапуска игрока с начала уровня, если файл не загрузился (например,
     из-за изменений скриптов).
=============================================================================
*/
/*
Save game related helper classes.

Save games are implemented in two classes, idSaveGame and idRestoreGame, that implement write/read functions for
common types.  They're passed in to each entity and object for them to archive themselves.  Each class
implements save/restore functions for it's own data.  When restoring, all the objects are instantiated,
then the restore function is called on each, superclass first, then subclasses.

Pointers are restored by saving out an object index for each unique object pointer and adding them to a list of
objects that are to be saved.  Restore instantiates all the objects in the list before calling the Restore function
on each object so that the pointers returned are valid.  No object's restore function should rely on any other objects
being fully instantiated until after the restore process is complete.  Post restore fixup should be done by posting
events with 0 delay.

The savegame header will have the Game Name, Version, Map Name, and Player Persistent Info.

Changes in version make savegames incompatible, and the game will start from the beginning of the level with
the player's persistent info.

Changes to classes that don't need to break compatibilty can use the build number as the savegame version.
Later versions are responsible for restoring from previous versions by ignoring any unused data and initializing
variables that weren't in previous versions with safe information.

At the head of the save game is enough information to restore the player to the beginning of the level should the
file be unloadable in some way (for example, due to script changes).
*/

/*
================
idSaveGame::idSaveGame()
================
*/
/*
================
[EN] idSaveGame::idSaveGame: constructor stores the already opened save file
     pointer and clears the object list, then appends NULL at index 0 so index
     0 represents a NULL object reference (skipped in iteration loops starting
     at 1). Does not write anything yet.
[RU] idSaveGame::idSaveGame: конструктор сохраняет указатель уже открытого файла
     сохранения и очищает список объектов, затем добавляет NULL по индексу 0,
     чтобы индекс 0 означал пустую ссылку (пропускается в циклах с 1). Пока
     ничего не пишет.
@param savefile [EN] Open file for writing save data / [RU] Открытый файл для записи сохранения
================
*/
idSaveGame::idSaveGame( idFile *savefile ) {

	// [EN] Store save file pointer. / [RU] Сохранить указатель файла сохранения.
	file = savefile;

	// Put NULL at the start of the list so we can skip over it.
	// [EN] Existing comment "Put NULL at the start of the list so we can skip over it." translated: clear object list before adding NULL sentinel. / [RU] Перевод комментария «Put NULL at the start of the list so we can skip over it.»: очистить список объектов перед добавлением NULL-маркера.
	objects.Clear();
	// [EN] Index 0 = NULL object reference. / [RU] Индекс 0 = NULL-ссылка на объект.
	objects.Append( NULL );
}

/*
================
idSaveGame::~idSaveGame()
================
*/
/*
================
[EN] idSaveGame::~idSaveGame: destructor. If object list still non-empty (Close
     was not called yet), calls Close() to flush sound commands/trace models
     and save all registered objects. After Close clears objects, destructor
     does nothing. Note stock Close() does not itself close the idFile (caller
     owns/closes it).
[RU] idSaveGame::~idSaveGame: деструктор. Если список объектов ещё не пуст
     (Close не вызывался), вызывает Close() для записи звуковых команд/моделей
     трассировки и Save всех объектов. После очистки списка в Close деструктор
     ничего не делает. Примечание: Close() сам не закрывает idFile (им владеет
     и закрывает вызывающий).
================
*/
idSaveGame::~idSaveGame() {
	// [EN] Objects remain registered (Close not finished)? / [RU] Объекты ещё зарегистрированы (Close не выполнен)?
	if ( objects.Num() ) {
		// [EN] Complete save and clear object list. / [RU] Завершить сохранение и очистить список.
		Close();
	}
}

/*
================
idSaveGame::Close
================
*/
/*
================
[EN] idSaveGame::Close: completes writing the save. First writes pending sound
     commands (gameSoundWorld->WriteToSaveGame), then saves trace models via
     idClipModel::SaveTraceModels(this), then for every registered object from
     index 1 calls CallSave_r(type, object) so each class saves its own state
     (superclass first), and clears object list. In ID_DEBUG_MEMORY builds also
     runs WriteGameState_f("test <save>_save") dump. Does not close file.
[RU] idSaveGame::Close: завершает запись сохранения. Сначала пишет отложенные
     звуковые команды (gameSoundWorld->WriteToSaveGame), затем модели
     трассировки через idClipModel::SaveTraceModels(this), затем для каждого
     объекта с индекса 1 вызывает CallSave_r(тип, объект), чтобы каждый класс
     сохранил своё состояние (сначала предок), и очищает список. В сборках
     ID_DEBUG_MEMORY дополнительно запускает WriteGameState_f("test <save>_save").
     Файл не закрывает.
================
*/
void idSaveGame::Close( void ) {
	// [EN] Local int: registered object loop index. / [RU] Локальный int: индекс объекта.
	int i;

	// [EN] Write pending sound world commands into save file. / [RU] Записать отложенные звуковые команды в файл.
	WriteSoundCommands();

	// read trace models
	// [EN] Existing comment "read trace models" translated (actually saves them): idClipModel::SaveTraceModels writes clip trace model cache. / [RU] Перевод комментария «read trace models» (фактически сохраняет): idClipModel::SaveTraceModels пишет кэш trace-моделей.
	idClipModel::SaveTraceModels( this );

	// [EN] Save each registered object from index 1 (skip NULL sentinel). / [RU] Сохранить каждый объект с индекса 1 (без NULL-маркера).
	for( i = 1; i < objects.Num(); i++ ) {
		// [EN] Recursively call Save methods from base to derived class. / [RU] Рекурсивно вызвать Save от базового класса к наследнику.
		CallSave_r( objects[ i ]->GetType(), objects[ i ] );
	}

	// [EN] Clear object list after saving. / [RU] Очистить список объектов после сохранения.
	objects.Clear();

// [EN] Debug-memory build guard: only compile state dump code when ID_DEBUG_MEMORY defined. / [RU] Условие отладочной сборки: код дампа компилируется только при ID_DEBUG_MEMORY.
#ifdef ID_DEBUG_MEMORY
	// [EN] Debug-memory build: build state dump path. / [RU] Отладочная сборка: путь дампа состояния.
	idStr gameState = file->GetName();
	// [EN] Strip file extension from save path. / [RU] Убрать расширение файла сохранения.
	gameState.StripFileExtension();
	// [EN] Dump game state to "<save>_save" test file (debug only). / [RU] Сделать дамп состояния в "<save>_save" (только отладка).
	WriteGameState_f( idCmdArgs( va( "test %s_save", gameState.c_str() ), false ) );
// [EN] End of ID_DEBUG_MEMORY guarded state dump. / [RU] Конец блока дампа под ID_DEBUG_MEMORY.
#endif
}

/*
================
idSaveGame::WriteObjectList
================
*/
/*
================
[EN] idSaveGame::WriteObjectList: writes the registered object class list to
     the save: first integer count = objects.Num()-1 (number of real objects
     excluding NULL sentinel), then for each object from index 1 writes its
     classname string. idRestoreGame::CreateObjects reads this list and
     instantiates each class in order; indices match AddObject order.
[RU] idSaveGame::WriteObjectList: записывает в сохранение список классов
     зарегистрированных объектов: сначала целое count = objects.Num()-1 (без
     NULL-маркера), затем для каждого объекта с индекса 1 строку classname.
     idRestoreGame::CreateObjects читает этот список и создаёт каждый класс по
     порядку; индексы соответствуют порядку AddObject.
================
*/
void idSaveGame::WriteObjectList( void ) {
	// [EN] Local int: object loop index. / [RU] Локальный int: индекс объекта.
	int i;

	// [EN] Write number of objects excluding NULL sentinel. / [RU] Записать число объектов без NULL-маркера.
	WriteInt( objects.Num() - 1 );
	// [EN] Loop over registered objects (skip index 0). / [RU] Цикл по объектам (без индекса 0).
	for( i = 1; i < objects.Num(); i++ ) {
		// [EN] Write object's class name string. / [RU] Записать строку имени класса объекта.
		WriteString( objects[ i ]->GetClassname() );
	}
}

/*
================
idSaveGame::CallSave_r
================
*/
/*
================
[EN] idSaveGame::CallSave_r: recursively invokes the Save method chain for an
     object. If cls has superclass: recursively CallSave_r(super, obj) first;
     if superclass Save method pointer equals cls Save pointer (class did not
     override Save), returns immediately to avoid calling the same function
     twice. Otherwise calls (obj->*cls->Save)(this). Existing inline comment
     above translated: don't call save on this inheritance level since it was
     called in super class. Ensures base state written before derived state.
[RU] idSaveGame::CallSave_r: рекурсивно вызывает цепочку Save для объекта. Если
     у cls есть предок: сначала CallSave_r(super, obj); если указатель Save
     предка совпадает с Save cls (класс не переопределял Save) — выход, чтобы не
     вызвать одну функцию дважды. Иначе (obj->*cls->Save)(this). Перевод
     встроенного комментария выше: не вызывать save на этом уровне, раз он уже
     вызван в классе-предке. Гарантирует запись базы до наследника.
@param cls [EN] Runtime type info of current class / [RU] Информация о типе текущего класса
@param obj [EN] Object being saved / [RU] Сохраняемый объект
================
*/
void idSaveGame::CallSave_r( const idTypeInfo *cls, const idClass *obj ) {
	// [EN] Has superclass? / [RU] Есть предок?
	if ( cls->super ) {
		// [EN] Save superclass portion first. / [RU] Сначала сохранить часть предка.
		CallSave_r( cls->super, obj );
		// [EN] Same Save function inherited (not overridden at this level)? / [RU] Функция Save унаследована (не переопределена на этом уровне)?
		if ( cls->super->Save == cls->Save ) {
			// don't call save on this inheritance level since the function was called in the super class
			// [EN] Existing comment above translated: skip duplicate call of inherited Save. / [RU] Перевод комментария выше: пропустить повторный вызов унаследованного Save.
			return;
		}
	}

	// [EN] Invoke class-specific Save method via member pointer. / [RU] Вызвать Save класса через указатель на метод.
	( obj->*cls->Save )( this );
}

/*
================
idSaveGame::AddObject
================
*/
/*
================
[EN] idSaveGame::AddObject: registers an object pointer in objects list
     (AddUnique; index 0 is reserved for NULL). Later WriteObject writes index
     of this pointer; actual class names written by WriteObjectList and data by
     Close/CallSave_r. Objects should call this from Save before writing
     references to them.
[RU] idSaveGame::AddObject: регистрирует указатель объекта в списке objects
     (AddUnique; индекс 0 зарезервирован под NULL). Позже WriteObject пишет
     индекс этого указателя; имена классов пишет WriteObjectList, данные —
     Close/CallSave_r. Объекты должны вызывать это из Save до записи ссылок.
@param obj [EN] Object to register / [RU] Регистрируемый объект
================
*/
void idSaveGame::AddObject( const idClass *obj ) {
	// [EN] Append object if not already present. / [RU] Добавить объект, если его ещё нет.
	objects.AddUnique( obj );
}

/*
================
idSaveGame::Write
================
*/
/*
================
[EN] idSaveGame::Write: writes raw memory block of `len` bytes from `buffer`
     to save file via file->Write. Primitive helper used by all custom Save
     methods; affects exact binary save format.
[RU] idSaveGame::Write: записывает сырой блок памяти `len` байт из `buffer` в
     файл сохранения через file->Write. Примитивный помощник для Save; влияет
     на точный бинарный формат сохранения.
@param buffer [EN] Data pointer / [RU] Указатель на данные
@param len [EN] Byte count / [RU] Число байт
================
*/
void idSaveGame::Write( const void *buffer, int len ) {
	// [EN] Delegate raw write to save file. / [RU] Передать запись файлу.
	file->Write( buffer, len );
}

/*
================
idSaveGame::WriteInt
================
*/
/*
================
[EN] idSaveGame::WriteInt: writes one 32-bit integer value to save file via
     file->WriteInt. Used for counts, indices, flags and enums.
[RU] idSaveGame::WriteInt: записывает одно 32-битное целое в файл через
     file->WriteInt. Для счётчиков, индексов, флагов и enum.
@param value [EN] Integer value / [RU] Целое значение
================
*/
void idSaveGame::WriteInt( const int value ) {
	// [EN] Write integer to file. / [RU] Записать целое в файл.
	file->WriteInt( value );
}

/*
================
idSaveGame::WriteJoint
================
*/
/*
================
[EN] idSaveGame::WriteJoint: writes jointHandle_t (joint index in skeletal
     model) as 32-bit integer via type-punned int reference to file->WriteInt.
[RU] idSaveGame::WriteJoint: записывает jointHandle_t (индекс сустава скелетной
     модели) как 32-битное int через приведение ссылки для file->WriteInt.
@param value [EN] Joint handle to save / [RU] Дескриптор сустава
================
*/
void idSaveGame::WriteJoint( const jointHandle_t value ) {
	// [EN] Write joint handle as int. / [RU] Записать дескриптор сустава как int.
	file->WriteInt( (int&)value );
}

/*
================
idSaveGame::WriteShort
================
*/
/*
================
[EN] idSaveGame::WriteShort: writes one 16-bit short value via
     file->WriteShort. Used by savegame readers/writers compatibility.
[RU] idSaveGame::WriteShort: записывает 16-битное short через file->WriteShort.
@param value [EN] Short value / [RU] Значение short
================
*/
void idSaveGame::WriteShort( const short value ) {
	// [EN] Write short to file. / [RU] Записать short в файл.
	file->WriteShort( value );
}

/*
================
idSaveGame::WriteByte
================
*/
/*
================
[EN] idSaveGame::WriteByte: writes one unsigned byte directly by address.
[RU] idSaveGame::WriteByte: записывает один беззнаковый байт по адресу.
@param value [EN] Byte to write / [RU] Записываемый байт
================
*/
void idSaveGame::WriteByte( const byte value ) {
	// [EN] Write raw byte value. / [RU] Записать сырой байт.
	file->Write( &value, sizeof( value ) );
}

/*
================
idSaveGame::WriteSignedChar
================
*/
/*
================
[EN] idSaveGame::WriteSignedChar: writes one signed char byte directly.
[RU] idSaveGame::WriteSignedChar: записывает один знаковый байт напрямую.
@param value [EN] Signed char to write / [RU] Записываемый signed char
================
*/
void idSaveGame::WriteSignedChar( const signed char value ) {
	// [EN] Write raw signed byte. / [RU] Записать сырой знаковый байт.
	file->Write( &value, sizeof( value ) );
}

/*
================
idSaveGame::WriteFloat
================
*/
/*
================
[EN] idSaveGame::WriteFloat: writes one float value via file->WriteFloat.
[RU] idSaveGame::WriteFloat: записывает одно float-значение через file->WriteFloat.
@param value [EN] Float value / [RU] Значение float
================
*/
void idSaveGame::WriteFloat( const float value ) {
	// [EN] Write float to file. / [RU] Записать float в файл.
	file->WriteFloat( value );
}

/*
================
idSaveGame::WriteBool
================
*/
/*
================
[EN] idSaveGame::WriteBool: writes one bool value via file->WriteBool.
[RU] idSaveGame::WriteBool: записывает одно bool-значение через file->WriteBool.
@param value [EN] Boolean value / [RU] Логическое значение
================
*/
void idSaveGame::WriteBool( const bool value ) {
	// [EN] Write bool to file. / [RU] Записать bool в файл.
	file->WriteBool( value );
}

/*
================
idSaveGame::WriteString
================
*/
/*
================
[EN] idSaveGame::WriteString: writes a C string as 32-bit length = strlen(string)
     followed by exactly len raw characters (no terminating NUL written).
     ReadString mirrors length+bytes. Assumes non-NULL string pointer.
[RU] idSaveGame::WriteString: записывает C-строку как 32-битную длину
     strlen(string) и ровно len сырых символов (без завершающего NUL).
     ReadString читает длину+байты. Предполагает ненулевой указатель.
@param string [EN] C string to write / [RU] Записываемая C-строка
================
*/
void idSaveGame::WriteString( const char *string ) {
	// [EN] Local int: string length. / [RU] Локальный int: длина строки.
	int len;

	// [EN] Compute string length in bytes. / [RU] Вычислить длину строки в байтах.
	len = strlen( string );
	// [EN] Write length integer first. / [RU] Сначала записать длину.
	WriteInt( len );
	// [EN] Write string characters without NUL terminator. / [RU] Записать символы строки без NUL.
    file->Write( string, len );
}

/*
================
idSaveGame::WriteVec2
================
*/
/*
================
[EN] idSaveGame::WriteVec2: writes 2D vector via file->WriteVec2.
[RU] idSaveGame::WriteVec2: записывает 2D-вектор через file->WriteVec2.
@param vec [EN] Vector to write / [RU] Вектор для записи
================
*/
void idSaveGame::WriteVec2( const idVec2 &vec ) {
	// [EN] Write vec2 to file. / [RU] Записать vec2 в файл.
	file->WriteVec2( vec );
}

/*
================
idSaveGame::WriteVec3
================
*/
/*
================
[EN] idSaveGame::WriteVec3: writes 3D vector via file->WriteVec3.
[RU] idSaveGame::WriteVec3: записывает 3D-вектор через file->WriteVec3.
@param vec [EN] Vector to write / [RU] Вектор для записи
================
*/
void idSaveGame::WriteVec3( const idVec3 &vec ) {
	// [EN] Write vec3 to file. / [RU] Записать vec3 в файл.
	file->WriteVec3( vec );
}

/*
================
idSaveGame::WriteVec4
================
*/
/*
================
[EN] idSaveGame::WriteVec4: writes 4D vector via file->WriteVec4.
[RU] idSaveGame::WriteVec4: записывает 4D-вектор через file->WriteVec4.
@param vec [EN] Vector to write / [RU] Вектор для записи
================
*/
void idSaveGame::WriteVec4( const idVec4 &vec ) {
	// [EN] Write vec4 to file. / [RU] Записать vec4 в файл.
	file->WriteVec4( vec );
}

/*
================
idSaveGame::WriteVec6
================
*/
/*
================
[EN] idSaveGame::WriteVec6: writes 6D vector via file->WriteVec6.
[RU] idSaveGame::WriteVec6: записывает 6D-вектор через file->WriteVec6.
@param vec [EN] Vector to write / [RU] Вектор для записи
================
*/
void idSaveGame::WriteVec6( const idVec6 &vec ) {
	// [EN] Write vec6 to file. / [RU] Записать vec6 в файл.
	file->WriteVec6( vec );
}

/*
================
idSaveGame::WriteBounds
================
*/
/*
================
[EN] idSaveGame::WriteBounds: writes idBounds (6 floats: mins/maxs) in
     endian-reversed float order. Copies bounds to local b, calls LittleRevBytes
     with element size sizeof(float) and count 6, writes raw 24 bytes. Reader
     ReadBounds reverses each float back.
[RU] idSaveGame::WriteBounds: записывает idBounds (6 float: mins/maxs) с
     обратным порядком байт float. Копирует bounds в b, вызывает LittleRevBytes
     (элемент sizeof(float), количество 6) и пишет сырые 24 байта. ReadBounds
     разворачивает float обратно.
@param bounds [EN] Bounding box to write / [RU] Рамка для записи
================
*/
void idSaveGame::WriteBounds( const idBounds &bounds ) {
	// [EN] Copy bounds for byte reversal. / [RU] Копия bounds для разворота байт.
	idBounds b = bounds;
	// [EN] Reverse bytes within each float of 6-float bounds. / [RU] Развернуть байты каждого float в 6-float рамке.
	LittleRevBytes( &b, sizeof(float), sizeof(b)/sizeof(float) );
	// [EN] Write raw 6-float bounds. / [RU] Записать сырые 6 float рамки.
	file->Write( &b, sizeof( b ) );
}

/*
================
idSaveGame::WriteBounds
================
*/
/*
================
[EN] idSaveGame::WriteWinding: writes polygon winding as int point count,
     then each idVec5 point (xyz+s,t) with LittleRevBytes per float and raw
     write. Existing banner above typo says WriteBounds; this is WriteWinding.
     ReadWinding mirrors count/points and byte reversal.
[RU] idSaveGame::WriteWinding: записывает контур полигона как int количество
     точек, затем каждую точку idVec5 (xyz+s,t) с LittleRevBytes по float и
     сырой записью. Баннер выше ошибочно подписан WriteBounds; это WriteWinding.
     ReadWinding читает количество/точки и разворачивает байты обратно.
@param w [EN] Winding to write / [RU] Контур для записи
================
*/
void idSaveGame::WriteWinding( const idWinding &w )
{
	// [EN] Local ints: loop index and point count. / [RU] Локальные int: индекс и число точек.
	int i, num;
	// [EN] Get winding point count. / [RU] Получить число точек контура.
	num = w.GetNumPoints();
	// [EN] Write point count integer. / [RU] Записать число точек.
	file->WriteInt( num );
	// [EN] Loop over winding points. / [RU] Цикл по точкам контура.
	for ( i = 0; i < num; i++ ) {
		// [EN] Local idVec5 copy of point i. / [RU] Локальная копия idVec5 точки i.
		idVec5 v = w[i];
		// [EN] Reverse bytes of point's float components. / [RU] Развернуть байты float-компонент точки.
		LittleRevBytes(&v, sizeof(float), sizeof(v)/sizeof(float) );
		// [EN] Write raw point (idVec5). / [RU] Записать сырую точку (idVec5).
		file->Write( &v, sizeof(v) );
	}
}


/*
================
idSaveGame::WriteMat3
================
*/
/*
================
[EN] idSaveGame::WriteMat3: writes 3x3 matrix via file->WriteMat3.
[RU] idSaveGame::WriteMat3: записывает матрицу 3x3 через file->WriteMat3.
@param mat [EN] Matrix to write / [RU] Матрица для записи
================
*/
void idSaveGame::WriteMat3( const idMat3 &mat ) {
	// [EN] Write mat3 to file. / [RU] Записать mat3 в файл.
	file->WriteMat3( mat );
}

/*
================
idSaveGame::WriteAngles
================
*/
/*
================
[EN] idSaveGame::WriteAngles: writes Euler angles (pitch/yaw/roll) as 3 floats
     with LittleRevBytes per float and raw write. ReadAngles reverses back.
[RU] idSaveGame::WriteAngles: записывает углы Эйлера (pitch/yaw/roll) как 3
     float с LittleRevBytes и сырой записью. ReadAngles разворачивает обратно.
@param angles [EN] Euler angles / [RU] Углы Эйлера
================
*/
void idSaveGame::WriteAngles( const idAngles &angles ) {
	// [EN] Copy angles for byte reversal. / [RU] Копия углов для разворота байт.
	idAngles v = angles;
	// [EN] Reverse bytes of the 3 angle floats. / [RU] Развернуть байты 3 float углов.
	LittleRevBytes(&v, sizeof(float), sizeof(v)/sizeof(float) );
	// [EN] Write raw 3-float angles. / [RU] Записать сырые 3 float углов.
	file->Write( &v, sizeof( v ) );
}

/*
================
idSaveGame::WriteObject
================
*/
/*
================
[EN] idSaveGame::WriteObject: writes a reference to an object registered via
     AddObject: looks up pointer index in objects list and writes int index.
     If pointer not found (index<0), debug prints "FindIndex failed" and writes
     index 0 (NULL sentinel). Thus unregistered pointers silently become NULL in
     saves; callers must AddObject before WriteObject.
[RU] idSaveGame::WriteObject: записывает ссылку на объект, зарегистрированный
     через AddObject: ищет индекс указателя в objects и пишет int-индекс. Если
     указатель не найден (index<0), печатает в отладку "FindIndex failed" и
     пишет индекс 0 (NULL-маркер). Незарегистрированные указатели молча
     становятся NULL в сохранении; вызывающие должны делать AddObject до
     WriteObject.
@param obj [EN] Registered object pointer (may be NULL) / [RU] Указатель объекта (может быть NULL)
================
*/
void idSaveGame::WriteObject( const idClass *obj ) {
	// [EN] Local int: object index in list. / [RU] Локальный int: индекс объекта в списке.
	int index;

	// [EN] Find index of object pointer in objects list. / [RU] Найти индекс указателя в objects.
	index = objects.FindIndex( obj );
	// [EN] Pointer not registered? / [RU] Указатель не зарегистрирован?
	if ( index < 0 ) {
		// [EN] Debug diagnostic for missing object registration. / [RU] Отладочная диагностика отсутствия регистрации.
		gameLocal.DPrintf( "idSaveGame::WriteObject - WriteObject FindIndex failed\n" );

		// Use the NULL index
		// [EN] Existing comment "Use the NULL index" translated: fallback index 0 = NULL. / [RU] Перевод комментария «Use the NULL index»: запасной индекс 0 = NULL.
		index = 0;
	}

	// [EN] Write object index integer. / [RU] Записать индекс объекта.
	WriteInt( index );
}

/*
================
idSaveGame::WriteStaticObject
================
*/
/*
================
[EN] idSaveGame::WriteStaticObject: saves a static/embedded object directly
     (not registered in object list) by calling CallSave_r on its type and
     address. Used for physics objects, clip models, etc. stored by value.
     Unlike WriteObject it writes full data inline, not an index reference.
[RU] idSaveGame::WriteStaticObject: сохраняет статический/встроенный объект
     напрямую (не в списке объектов), вызывая CallSave_r по его типу и адресу.
     Для физики, клип-моделей и т.п., хранимых по значению. В отличие от
     WriteObject пишет полные данные, а не индекс.
@param obj [EN] Static object to serialize / [RU] Статический объект для записи
================
*/
void idSaveGame::WriteStaticObject( const idClass &obj ) {
	// [EN] Recursively call Save chain on object address. / [RU] Рекурсивно вызвать цепочку Save по адресу объекта.
	CallSave_r( obj.GetType(), &obj );
}

/*
================
idSaveGame::WriteDict
================
*/
/*
================
[EN] idSaveGame::WriteDict: saves an idDict key/value dictionary. If dict is
     NULL writes count -1 marker; otherwise writes integer number of pairs,
     then for each pair writes key string and value string via WriteString.
     ReadDict mirrors this and can restore NULL marker.
[RU] idSaveGame::WriteDict: сохраняет словарь idDict ключ/значение. При NULL
     пишет маркер -1; иначе пишет целое число пар, затем для каждой пары строки
     ключа и значения через WriteString. ReadDict повторяет формат и умеет
     читать маркер NULL.
@param dict [EN] Dictionary to write or NULL / [RU] Словарь для записи или NULL
================
*/
void idSaveGame::WriteDict( const idDict *dict ) {
	// [EN] Local int: number of key/value pairs. / [RU] Локальный int: число пар ключ/значение.
	int num;
	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;
	// [EN] Local pointer: iterated key/value pair. / [RU] Локальный указатель: перебираемая пара ключ/значение.
	const idKeyValue *kv;

	// [EN] NULL dictionary? / [RU] Словарь NULL?
	if ( !dict ) {
		// [EN] Write -1 NULL marker. / [RU] Записать маркер NULL -1.
		WriteInt( -1 );
	// [EN] Non-null dictionary branch. / [RU] Ветка ненулевого словаря.
	} else {
		// [EN] Get number of dictionary pairs. / [RU] Получить число пар словаря.
		num = dict->GetNumKeyVals();
		// [EN] Write pair count. / [RU] Записать число пар.
		WriteInt( num );
		// [EN] Loop over dictionary pairs. / [RU] Цикл по парам словаря.
		for( i = 0; i < num; i++ ) {
			// [EN] Get pair i. / [RU] Получить пару i.
			kv = dict->GetKeyVal( i );
			// [EN] Write key string. / [RU] Записать строку ключа.
			WriteString( kv->GetKey() );
			// [EN] Write value string. / [RU] Записать строку значения.
			WriteString( kv->GetValue() );
		}
	}
}

/*
================
idSaveGame::WriteMaterial
================
*/
/*
================
[EN] idSaveGame::WriteMaterial: saves material declaration reference as its
     name string, or empty string when material is NULL. ReadMaterial resolves
     name via declManager. Affects custom shaders/surface materials after load.
[RU] idSaveGame::WriteMaterial: сохраняет ссылку на материал строкой имени либо
     пустой строкой при NULL. ReadMaterial ищет имя через declManager. Влияет на
     шейдеры/материалы после загрузки.
@param material [EN] Material declaration or NULL / [RU] Материал или NULL
================
*/
void idSaveGame::WriteMaterial( const idMaterial *material ) {
	// [EN] NULL material? / [RU] Материал NULL?
	if ( !material ) {
		// [EN] Write empty name marker. / [RU] Записать пустое имя.
		WriteString( "" );
	// [EN] Material exists. / [RU] Материал существует.
	} else {
		// [EN] Write material name. / [RU] Записать имя материала.
		WriteString( material->GetName() );
	}
}

/*
================
idSaveGame::WriteSkin
================
*/
/*
================
[EN] idSaveGame::WriteSkin: saves skin declaration reference as name string or
     empty string for NULL. ReadSkin resolves via declManager->FindSkin.
[RU] idSaveGame::WriteSkin: сохраняет ссылку на скин строкой имени или пустой
     строкой при NULL. ReadSkin ищет через declManager->FindSkin.
@param skin [EN] Skin declaration or NULL / [RU] Скин или NULL
================
*/
void idSaveGame::WriteSkin( const idDeclSkin *skin ) {
	// [EN] NULL skin? / [RU] Скин NULL?
	if ( !skin ) {
		// [EN] Empty name marker. / [RU] Маркер пустого имени.
		WriteString( "" );
	// [EN] Skin exists. / [RU] Скин существует.
	} else {
		// [EN] Write skin name. / [RU] Записать имя скина.
		WriteString( skin->GetName() );
	}
}

/*
================
idSaveGame::WriteParticle
================
*/
/*
================
[EN] idSaveGame::WriteParticle: saves particle system declaration reference as
     name string or empty for NULL. ReadParticle resolves DECL_PARTICLE by name.
[RU] idSaveGame::WriteParticle: сохраняет ссылку на систему частиц строкой
     имени или пустой при NULL. ReadParticle ищет DECL_PARTICLE по имени.
@param particle [EN] Particle declaration or NULL / [RU] Система частиц или NULL
================
*/
void idSaveGame::WriteParticle( const idDeclParticle *particle ) {
	// [EN] NULL particle? / [RU] Частицы NULL?
	if ( !particle ) {
		// [EN] Empty name marker. / [RU] Маркер пустого имени.
		WriteString( "" );
	// [EN] Particle declaration exists. / [RU] Декларация частиц есть.
	} else {
		// [EN] Write particle declaration name. / [RU] Записать имя декларации частиц.
		WriteString( particle->GetName() );
	}
}

/*
================
idSaveGame::WriteFX
================
*/
/*
================
[EN] idSaveGame::WriteFX: saves FX declaration reference as name string or
     empty for NULL. ReadFX resolves DECL_FX by name.
[RU] idSaveGame::WriteFX: сохраняет ссылку на FX строкой имени или пустой при
     NULL. ReadFX ищет DECL_FX по имени.
@param fx [EN] FX declaration or NULL / [RU] Объявление FX или NULL
================
*/
void idSaveGame::WriteFX( const idDeclFX *fx ) {
	// [EN] NULL FX? / [RU] FX NULL?
	if ( !fx ) {
		// [EN] Empty name marker. / [RU] Маркер пустого имени.
		WriteString( "" );
	// [EN] FX declaration exists. / [RU] Декларация FX есть.
	} else {
		// [EN] Write FX name. / [RU] Записать имя FX.
		WriteString( fx->GetName() );
	}
}

/*
================
idSaveGame::WriteModelDef
================
*/
/*
================
[EN] idSaveGame::WriteModelDef: saves model definition declaration reference
     as name string or empty for NULL. ReadModelDef resolves DECL_MODELDEF.
[RU] idSaveGame::WriteModelDef: сохраняет ссылку на модель-декларацию строкой
     имени или пустой при NULL. ReadModelDef ищет DECL_MODELDEF.
@param modelDef [EN] Model definition or NULL / [RU] Определение модели или NULL
================
*/
void idSaveGame::WriteModelDef( const idDeclModelDef *modelDef ) {
	// [EN] NULL modelDef? / [RU] modelDef NULL?
	if ( !modelDef ) {
		// [EN] Empty name marker. / [RU] Маркер пустого имени.
		WriteString( "" );
	// [EN] Model definition exists. / [RU] Определение модели есть.
	} else {
		// [EN] Write model def name. / [RU] Записать имя определения модели.
		WriteString( modelDef->GetName() );
	}
}

/*
================
idSaveGame::WriteSoundShader
================
*/
/*
================
[EN] idSaveGame::WriteSoundShader: saves sound shader reference as name string
     or empty for NULL. ReadSoundShader resolves via declManager->FindSound.
[RU] idSaveGame::WriteSoundShader: сохраняет звуковой шейдер строкой имени или
     пустой при NULL. ReadSoundShader ищет через declManager->FindSound.
@param shader [EN] Sound shader or NULL / [RU] Звуковой шейдер или NULL
================
*/
void idSaveGame::WriteSoundShader( const idSoundShader *shader ) {
	// [EN] Local string: shader name. / [RU] Локальная строка: имя шейдера.
	const char *name;

	// [EN] NULL shader? / [RU] Шейдер NULL?
	if ( !shader ) {
		// [EN] Empty name marker. / [RU] Маркер пустого имени.
		WriteString( "" );
	// [EN] Shader exists. / [RU] Шейдер есть.
	} else {
		// [EN] Get shader name. / [RU] Получить имя шейдера.
		name = shader->GetName();
		// [EN] Write shader name. / [RU] Записать имя шейдера.
		WriteString( name );
	}
}

/*
================
idSaveGame::WriteModel
================
*/
/*
================
[EN] idSaveGame::WriteModel: saves render model reference by model->Name()
     string or empty for NULL. ReadModel resolves via renderModelManager.
[RU] idSaveGame::WriteModel: сохраняет модель рендера строкой model->Name()
     или пустой при NULL. ReadModel ищет через renderModelManager.
@param model [EN] Render model or NULL / [RU] Модель рендера или NULL
================
*/
void idSaveGame::WriteModel( const idRenderModel *model ) {
	// [EN] Local string: model name. / [RU] Локальная строка: имя модели.
	const char *name;

	// [EN] NULL model? / [RU] Модель NULL?
	if ( !model ) {
		// [EN] Empty name marker. / [RU] Маркер пустого имени.
		WriteString( "" );
	// [EN] Model exists. / [RU] Модель есть.
	} else {
		// [EN] Get model name. / [RU] Получить имя модели.
		name = model->Name();
		// [EN] Write model name. / [RU] Записать имя модели.
		WriteString( name );
	}
}

/*
================
idSaveGame::WriteUserInterface
================
*/
/*
================
[EN] idSaveGame::WriteUserInterface: saves GUI/user interface reference. If
     NULL writes empty name string only. Otherwise writes ui->Name(), writes
     bool `unique` flag (full state even if GUI shared), then calls
     ui->WriteToSaveGame(file); if that returns false raises fatal error
     "ui failed to write properly". ReadUserInterface mirrors and calls
     ui->StateChanged.
[RU] idSaveGame::WriteUserInterface: сохраняет ссылку на GUI. При NULL пишет
     только пустую строку имени. Иначе пишет ui->Name(), bool `unique` (полное
     состояние даже для общего GUI), затем вызывает ui->WriteToSaveGame(file);
     при false — фатальная ошибка "ui failed to write properly".
     ReadUserInterface читает обратное и вызывает ui->StateChanged.
@param ui [EN] User interface or NULL / [RU] Интерфейс или NULL
@param unique [EN] True to save full GUI state / [RU] true — сохранять полное состояние GUI
================
*/
void idSaveGame::WriteUserInterface( const idUserInterface *ui, bool unique ) {
	// [EN] Local string: UI name. / [RU] Локальная строка: имя UI.
	const char *name;

	// [EN] NULL user interface? / [RU] Интерфейс NULL?
	if ( !ui ) {
		// [EN] Empty name marker. / [RU] Маркер пустого имени.
		WriteString( "" );
	// [EN] UI exists. / [RU] UI существует.
	} else {
		// [EN] Get UI name. / [RU] Получить имя UI.
		name = ui->Name();
		// [EN] Write UI name. / [RU] Записать имя UI.
		WriteString( name );
		// [EN] Write unique flag. / [RU] Записать флаг unique.
		WriteBool( unique );
		// [EN] Ask UI to serialize its state into save file. / [RU] Попросить UI записать своё состояние в файл.
		if ( ui->WriteToSaveGame( file ) == false ) {
			// [EN] Fatal error if UI serialization failed. / [RU] Фатальная ошибка при сбое записи UI.
			gameLocal.Error( "idSaveGame::WriteUserInterface: ui failed to write properly\n" );
		}
	}
}

/*
================
idSaveGame::WriteRenderEntity
================
*/
/*
================
[EN] idSaveGame::WriteRenderEntity: saves a render entity description used by
     the renderer: model reference (hModel), entityNum, bodyId, bounds; callback
     and callbackData are not saved (class Restore installs them); view/surface
     suppression IDs; origin and axis; customShader, referenceShader, customSkin;
     referenceSound emitter index or 0; MAX_ENTITY_SHADER_PARMS shaderParms;
     MAX_RENDERENTITY_GUI GUI references (with IsUniqued flag); modelDepthHack;
     noSelfShadow/noShadow/noDynamicInteractions/weaponDepthHack; forceUpdate.
     ReadRenderEntity mirrors and clears callback/remoteRenderView/joints.
[RU] idSaveGame::WriteRenderEntity: сохраняет описание сущности рендера для
     рендерера: ссылку на модель hModel, entityNum, bodyId, bounds; callback и
     callbackData не пишутся (их ставит Restore класса); ID подавления
     поверхностей/вида; origin и axis; customShader, referenceShader,
     customSkin; индекс звукового эмиттера или 0; MAX_ENTITY_SHADER_PARMS
     shaderParms; MAX_RENDERENTITY_GUI ссылок GUI (с флагом IsUniqued);
     modelDepthHack; noSelfShadow/noShadow/noDynamicInteractions/
     weaponDepthHack; forceUpdate. ReadRenderEntity повторяет и обнуляет
     callback/remoteRenderView/joints.
@param renderEntity [EN] Render entity description to save / [RU] Описание сущности рендера для записи
================
*/
void idSaveGame::WriteRenderEntity( const renderEntity_t &renderEntity ) {
	// [EN] Local int loop index for shader params/GUI arrays. / [RU] Локальный int-индекс для массивов параметров шейдера/GUI.
	int i;

	// [EN] Write render model reference first. / [RU] Сначала записать ссылку на модель рендера.
	WriteModel( renderEntity.hModel );

	// [EN] Write owning entity number. / [RU] Записать номер сущности-владельца.
	WriteInt( renderEntity.entityNum );
	// [EN] Write physics body id. / [RU] Записать id физического тела.
	WriteInt( renderEntity.bodyId );

	// [EN] Write render bounds. / [RU] Записать границы рендера.
	WriteBounds( renderEntity.bounds );

	// callback is set by class's Restore function

	// [EN] Existing comment above translated: callback/callbackData are not saved because class Restore sets them; write suppressSurfaceInViewID. / [RU] Перевод комментария выше: callback/callbackData не пишутся, их ставит Restore класса; записать suppressSurfaceInViewID.
	WriteInt( renderEntity.suppressSurfaceInViewID );
	// [EN] Write suppressShadowInViewID. / [RU] Записать suppressShadowInViewID.
	WriteInt( renderEntity.suppressShadowInViewID );
	// [EN] Write suppressShadowInLightID. / [RU] Записать suppressShadowInLightID.
	WriteInt( renderEntity.suppressShadowInLightID );
	// [EN] Write allowSurfaceInViewID. / [RU] Записать allowSurfaceInViewID.
	WriteInt( renderEntity.allowSurfaceInViewID );

	// [EN] Write render origin. / [RU] Записать origin рендера.
	WriteVec3( renderEntity.origin );
	// [EN] Write render orientation matrix. / [RU] Записать матрицу ориентации.
	WriteMat3( renderEntity.axis );

	// [EN] Write custom shader material. / [RU] Записать customShader.
	WriteMaterial( renderEntity.customShader );
	// [EN] Write reference shader material. / [RU] Записать referenceShader.
	WriteMaterial( renderEntity.referenceShader );
	// [EN] Write custom skin. / [RU] Записать customSkin.
	WriteSkin( renderEntity.customSkin );

	// [EN] Reference sound exists? / [RU] Звук-эмиттер есть?
	if ( renderEntity.referenceSound != NULL ) {
		// [EN] Write sound emitter index. / [RU] Записать индекс звукового эмиттера.
		WriteInt( renderEntity.referenceSound->Index() );
	// [EN] No reference sound. / [RU] Звука нет.
	} else {
		// [EN] Write index 0 as no sound. / [RU] Записать индекс 0 (нет звука).
		WriteInt( 0 );
	}

	// [EN] Loop over all entity shader parameters. / [RU] Цикл по параметрам шейдера сущности.
	for( i = 0; i < MAX_ENTITY_SHADER_PARMS; i++ ) {
		// [EN] Write shader parameter i. / [RU] Записать параметр шейдера i.
		WriteFloat( renderEntity.shaderParms[ i ] );
	}

	// [EN] Loop over render entity GUI slots. / [RU] Цикл по слотам GUI сущности рендера.
	for( i = 0; i < MAX_RENDERENTITY_GUI; i++ ) {
		// [EN] Write GUI i and its unique flag if present. / [RU] Записать GUI i и флаг unique, если есть.
		WriteUserInterface( renderEntity.gui[ i ], renderEntity.gui[ i ] ? renderEntity.gui[ i ]->IsUniqued() : false );
	}

	// [EN] Write model depth hack factor. / [RU] Записать modelDepthHack.
	WriteFloat( renderEntity.modelDepthHack );

	// [EN] Write noSelfShadow flag. / [RU] Записать noSelfShadow.
	WriteBool( renderEntity.noSelfShadow );
	// [EN] Write noShadow flag. / [RU] Записать noShadow.
	WriteBool( renderEntity.noShadow );
	// [EN] Write noDynamicInteractions flag. / [RU] Записать noDynamicInteractions.
	WriteBool( renderEntity.noDynamicInteractions );
	// [EN] Write weaponDepthHack flag. / [RU] Записать weaponDepthHack.
	WriteBool( renderEntity.weaponDepthHack );

	// [EN] Write forceUpdate flag. / [RU] Записать forceUpdate.
	WriteInt( renderEntity.forceUpdate );
}

/*
================
idSaveGame::WriteRenderLight
================
*/
/*
================
[EN] idSaveGame::WriteRenderLight: saves a render light definition: axis,
     origin, suppress/allow view IDs, noShadows/noSpecular/pointLight/parallel
     flags, lightRadius/lightCenter, target/right/up/start/end vectors,
     prelightModel omitted (restored by idLight from entity name), lightId,
     shader material, all MAX_ENTITY_SHADER_PARMS shaderParms, and reference
     sound emitter index (0 if NULL). ReadRenderLight mirrors this.
[RU] idSaveGame::WriteRenderLight: сохраняет описание света рендера: axis,
     origin, suppress/allow view ID, флаги noShadows/noSpecular/pointLight/
     parallel, lightRadius/lightCenter, векторы target/right/up/start/end,
     prelightModel не пишется (восстанавливается idLight по имени сущности),
     lightId, shader, все MAX_ENTITY_SHADER_PARMS shaderParms и индекс звукового
     эмиттера (0 при NULL). ReadRenderLight повторяет формат.
@param renderLight [EN] Render light to save / [RU] Свет рендера для записи
================
*/
void idSaveGame::WriteRenderLight( const renderLight_t &renderLight ) {
	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;

	// [EN] Write light orientation matrix. / [RU] Записать матрицу ориентации света.
	WriteMat3( renderLight.axis );
	// [EN] Write light origin. / [RU] Записать origin света.
	WriteVec3( renderLight.origin );

	// [EN] Write suppressLightInViewID. / [RU] Записать suppressLightInViewID.
	WriteInt( renderLight.suppressLightInViewID );
	// [EN] Write allowLightInViewID. / [RU] Записать allowLightInViewID.
	WriteInt( renderLight.allowLightInViewID );
	// [EN] Write noShadows flag. / [RU] Записать noShadows.
	WriteBool( renderLight.noShadows );
	// [EN] Write noSpecular flag. / [RU] Записать noSpecular.
	WriteBool( renderLight.noSpecular );
	// [EN] Write pointLight flag. / [RU] Записать pointLight.
	WriteBool( renderLight.pointLight );
	// [EN] Write parallel flag. / [RU] Записать parallel.
	WriteBool( renderLight.parallel );

	// [EN] Write light radius vector. / [RU] Записать вектор lightRadius.
	WriteVec3( renderLight.lightRadius );
	// [EN] Write light center offset. / [RU] Записать lightCenter.
	WriteVec3( renderLight.lightCenter );

	// [EN] Write target vector. / [RU] Записать target.
	WriteVec3( renderLight.target );
	// [EN] Write right vector. / [RU] Записать right.
	WriteVec3( renderLight.right );
	// [EN] Write up vector. / [RU] Записать up.
	WriteVec3( renderLight.up );
	// [EN] Write start vector. / [RU] Записать start.
	WriteVec3( renderLight.start );
	// [EN] Write end vector. / [RU] Записать end.
	WriteVec3( renderLight.end );

	// only idLight has a prelightModel and it's always based on the entityname, so we'll restore it there
	// WriteModel( renderLight.prelightModel );

	// [EN] Existing comments above translated: prelightModel is not saved (only idLight has it and derives it from entity name, restored there); write lightId. / [RU] Перевод комментариев выше: prelightModel не сохраняется (он только у idLight и строится по имени сущности, восстанавливается там); записать lightId.
	WriteInt( renderLight.lightId );

	// [EN] Write light shader material. / [RU] Записать материал шейдера света.
	WriteMaterial( renderLight.shader );

	// [EN] Loop over entity shader parameters. / [RU] Цикл по параметрам шейдера.
	for( i = 0; i < MAX_ENTITY_SHADER_PARMS; i++ ) {
		// [EN] Write shader parameter i. / [RU] Записать параметр шейдера i.
		WriteFloat( renderLight.shaderParms[ i ] );
	}

	// [EN] Reference sound exists? / [RU] Звук-эмиттер есть?
	if ( renderLight.referenceSound != NULL ) {
		// [EN] Write emitter index. / [RU] Записать индекс эмиттера.
		WriteInt( renderLight.referenceSound->Index() );
	// [EN] No reference sound. / [RU] Звука нет.
	} else {
		// [EN] Write 0 index. / [RU] Записать индекс 0.
		WriteInt( 0 );
	}
}

/*
================
idSaveGame::WriteRefSound
================
*/
/*
================
[EN] idSaveGame::WriteRefSound: saves attached reference sound: emitter index
     (0 if none), world origin, listenerId, sound shader, diversity,
     waitfortrigger flag and parms (minDistance, maxDistance, volume, shakes,
     soundShaderFlags, soundClass). ReadRefSound mirrors using
     gameSoundWorld->EmitterForIndex.
[RU] idSaveGame::WriteRefSound: сохраняет привязанный звук: индекс эмиттера (0
     если нет), мировой origin, listenerId, звуковой шейдер, diversity, флаг
     waitfortrigger и parms (minDistance, maxDistance, volume, shakes,
     soundShaderFlags, soundClass). ReadRefSound повторяет формат через
     EmitterForIndex.
@param refSound [EN] Reference sound to save / [RU] Звук для записи
================
*/
void idSaveGame::WriteRefSound( const refSound_t &refSound ) {
	// [EN] Reference sound emitter exists? / [RU] Эмиттер звука есть?
	if ( refSound.referenceSound ) {
		// [EN] Write emitter index. / [RU] Записать индекс эмиттера.
		WriteInt( refSound.referenceSound->Index() );
	// [EN] No emitter. / [RU] Эмиттера нет.
	} else {
		// [EN] Write 0 index. / [RU] Записать индекс 0.
		WriteInt( 0 );
	}
	// [EN] Write sound origin. / [RU] Записать origin звука.
	WriteVec3( refSound.origin );
	// [EN] Write listener id. / [RU] Записать listenerId.
	WriteInt( refSound.listenerId );
	// [EN] Write sound shader reference. / [RU] Записать звуковой шейдер.
	WriteSoundShader( refSound.shader );
	// [EN] Write diversity random factor. / [RU] Записать diversity.
	WriteFloat( refSound.diversity );
	// [EN] Write waitfortrigger flag. / [RU] Записать waitfortrigger.
	WriteBool( refSound.waitfortrigger );

	// [EN] Write minDistance sound parameter. / [RU] Записать minDistance.
	WriteFloat( refSound.parms.minDistance );
	// [EN] Write maxDistance sound parameter. / [RU] Записать maxDistance.
	WriteFloat( refSound.parms.maxDistance );
	// [EN] Write volume sound parameter. / [RU] Записать volume.
	WriteFloat( refSound.parms.volume );
	// [EN] Write shakes sound parameter. / [RU] Записать shakes.
	WriteFloat( refSound.parms.shakes );
	// [EN] Write soundShaderFlags parameter. / [RU] Записать soundShaderFlags.
	WriteInt( refSound.parms.soundShaderFlags );
	// [EN] Write soundClass parameter. / [RU] Записать soundClass.
	WriteInt( refSound.parms.soundClass );
}

/*
================
idSaveGame::WriteRenderView
================
*/
/*
================
[EN] idSaveGame::WriteRenderView: saves camera/render view: viewID and
     rectangle x,y,width,height, fov_x/fov_y, vieworg, viewaxis, cramZNear,
     time and all MAX_GLOBAL_SHADER_PARMS shaderParms. ReadRenderView mirrors.
[RU] idSaveGame::WriteRenderView: сохраняет вид камеры/рендера: viewID и
     прямоугольник x,y,width,height, fov_x/fov_y, vieworg, viewaxis, cramZNear,
     time и все MAX_GLOBAL_SHADER_PARMS shaderParms. ReadRenderView повторяет.
@param view [EN] Render view to save / [RU] Вид рендера для записи
================
*/
void idSaveGame::WriteRenderView( const renderView_t &view ) {
	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;

	// [EN] Write view ID. / [RU] Записать viewID.
	WriteInt( view.viewID );
	// [EN] Write viewport X. / [RU] Записать x.
	WriteInt( view.x );
	// [EN] Write viewport Y. / [RU] Записать y.
	WriteInt( view.y );
	// [EN] Write viewport width. / [RU] Записать width.
	WriteInt( view.width );
	// [EN] Write viewport height. / [RU] Записать height.
	WriteInt( view.height );

	// [EN] Write horizontal FOV. / [RU] Записать fov_x.
	WriteFloat( view.fov_x );
	// [EN] Write vertical FOV. / [RU] Записать fov_y.
	WriteFloat( view.fov_y );
	// [EN] Write camera origin vector. / [RU] Записать vieworg.
	WriteVec3( view.vieworg );
	// [EN] Write camera orientation matrix. / [RU] Записать viewaxis.
	WriteMat3( view.viewaxis );

	// [EN] Write cramZNear bool. / [RU] Записать cramZNear.
	WriteBool( view.cramZNear );

	// [EN] Write view time. / [RU] Записать time.
	WriteInt( view.time );

	// [EN] Loop over global shader parameters. / [RU] Цикл по глобальным параметрам шейдера.
	for( i = 0; i < MAX_GLOBAL_SHADER_PARMS; i++ ) {
		// [EN] Write global shader parameter i. / [RU] Записать глобальный параметр шейдера i.
		WriteFloat( view.shaderParms[ i ] );
	}
}

/*
===================
idSaveGame::WriteUsercmd
===================
*/
/*
================
[EN] idSaveGame::WriteUsercmd: serializes one usercmd_t input sample:
     gameFrame, gameTime, duplicateCount (ints), buttons (byte), forwardmove/
     rightmove/upmove (signed chars), view angles[0..2], mouse deltas mx/my
     (shorts), impulse (signed char), flags (byte), sequence (int). Mirrored by
     idRestoreGame::ReadUsercmd; used for player input state in saves/demos.
[RU] idSaveGame::WriteUsercmd: записывает один сэмпл ввода usercmd_t:
     gameFrame, gameTime, duplicateCount (int), buttons (byte), forwardmove/
     rightmove/upmove (signed char), углы obzora angles[0..2], мышь mx/my
     (short), impulse (signed char), flags (byte), sequence (int). Зеркально
     читает idRestoreGame::ReadUsercmd; состояние ввода игрока в сохранениях.
@param usercmd [EN] User command to save / [RU] Команда пользователя для записи
================
*/
void idSaveGame::WriteUsercmd( const usercmd_t &usercmd ) {
	// [EN] Write game frame number. / [RU] Записать gameFrame.
	WriteInt( usercmd.gameFrame );
	// [EN] Write game time ms. / [RU] Записать gameTime.
	WriteInt( usercmd.gameTime );
	// [EN] Write duplicate count. / [RU] Записать duplicateCount.
	WriteInt( usercmd.duplicateCount );
	// [EN] Write button bitmask byte. / [RU] Записать байт кнопок buttons.
	WriteByte( usercmd.buttons );
	// [EN] Write forward movement signed char. / [RU] Записать forwardmove.
	WriteSignedChar( usercmd.forwardmove );
	// [EN] Write right movement signed char. / [RU] Записать rightmove.
	WriteSignedChar( usercmd.rightmove );
	// [EN] Write up movement signed char. / [RU] Записать upmove.
	WriteSignedChar( usercmd.upmove );
	// [EN] Write pitch angle short. / [RU] Записать угол angles[0] (pitch).
	WriteShort( usercmd.angles[0] );
	// [EN] Write yaw angle short. / [RU] Записать угол angles[1] (yaw).
	WriteShort( usercmd.angles[1] );
	// [EN] Write roll angle short. / [RU] Записать угол angles[2] (roll).
	WriteShort( usercmd.angles[2] );
	// [EN] Write mouse delta X short. / [RU] Записать mx.
	WriteShort( usercmd.mx );
	// [EN] Write mouse delta Y short. / [RU] Записать my.
	WriteShort( usercmd.my );
	// [EN] Write impulse command signed char. / [RU] Записать impulse.
	WriteSignedChar( usercmd.impulse );
	// [EN] Write flags byte. / [RU] Записать flags.
	WriteByte( usercmd.flags );
	// [EN] Write command sequence number. / [RU] Записать sequence.
	WriteInt( usercmd.sequence );
}

/*
===================
idSaveGame::WriteContactInfo
===================
*/
/*
================
[EN] idSaveGame::WriteContactInfo: serializes collision contact info:
     type cast to int, point, normal, dist, contents, material reference,
     modelFeature, trmFeature, entityNum, id. Mirrored by ReadContactInfo.
[RU] idSaveGame::WriteContactInfo: записывает контакт столкновения: type как
     int, point, normal, dist, contents, материал, modelFeature, trmFeature,
     entityNum, id. Зеркально читает ReadContactInfo.
@param contactInfo [EN] Contact info to save / [RU] Информация о контакте
================
*/
void idSaveGame::WriteContactInfo( const contactInfo_t &contactInfo ) {
	// [EN] Write contact type enum as int. / [RU] Записать тип контакта как int.
	WriteInt( (int)contactInfo.type );
	// [EN] Write contact point vector. / [RU] Записать точку контакта.
	WriteVec3( contactInfo.point );
	// [EN] Write contact normal vector. / [RU] Записать нормаль контакта.
	WriteVec3( contactInfo.normal );
	// [EN] Write contact distance float. / [RU] Записать dist.
	WriteFloat( contactInfo.dist );
	// [EN] Write contents flags int. / [RU] Записать contents.
	WriteInt( contactInfo.contents );
	// [EN] Write hit material reference. / [RU] Записать материал.
	WriteMaterial( contactInfo.material );
	// [EN] Write model feature index. / [RU] Записать modelFeature.
	WriteInt( contactInfo.modelFeature );
	// [EN] Write trace model feature index. / [RU] Записать trmFeature.
	WriteInt( contactInfo.trmFeature );
	// [EN] Write hit entity number. / [RU] Записать entityNum.
	WriteInt( contactInfo.entityNum );
	// [EN] Write contact id. / [RU] Записать id.
	WriteInt( contactInfo.id );
}

/*
===================
idSaveGame::WriteTrace
===================
*/
/*
================
[EN] idSaveGame::WriteTrace: saves trace_t result: fraction, endpos, endAxis
     and nested contact info. ReadTrace mirrors. Used for saved trace results.
[RU] idSaveGame::WriteTrace: сохраняет trace_t: fraction, endpos, endAxis и
     вложенный контакт c. ReadTrace повторяет. Для сохранённых трассировок.
@param trace [EN] Trace result to save / [RU] Результат трассировки
================
*/
void idSaveGame::WriteTrace( const trace_t &trace ) {
	// [EN] Write hit fraction. / [RU] Записать fraction.
	WriteFloat( trace.fraction );
	// [EN] Write end position. / [RU] Записать endpos.
	WriteVec3( trace.endpos );
	// [EN] Write end axis matrix. / [RU] Записать endAxis.
	WriteMat3( trace.endAxis );
	// [EN] Write nested contact info. / [RU] Записать контакт trace.c.
	WriteContactInfo( trace.c );
}

/*
 ===================
 idRestoreGame::WriteTraceModel
 ===================
 */
/*
================
[EN] idSaveGame::WriteTraceModel: serializes idTraceModel collision shape:
     type, numVerts + all MAX_TRACEMODEL_VERTS verts, numEdges + all
     MAX_TRACEMODEL_EDGES+1 edges (two vertex indices v[0]/v[1] + normal),
     numPolys + all MAX_TRACEMODEL_POLYS polys (normal, dist, bounds, numEdges,
     MAX_TRACEMODEL_POLYEDGES edge indices), offset, bounds, isConvex, plus 3
     zero padding bytes ("padding win32 native structs" comment translated).
     Banner above typo says idRestoreGame::WriteTraceModel; actually writer.
     ReadTraceModel mirrors exactly.
[RU] idSaveGame::WriteTraceModel: сериализует модель столкновений
     idTraceModel: type, numVerts и все MAX_TRACEMODEL_VERTS вершин, numEdges и
     все MAX_TRACEMODEL_EDGES+1 рёбер (индексы вершин v[0]/v[1] + нормаль),
     numPolys и все MAX_TRACEMODEL_POLYS полигоны (нормаль, dist, bounds,
     numEdges, MAX_TRACEMODEL_POLYEDGES индексов рёбер), offset, bounds,
     isConvex и 3 нулевых байта выравнивания (перевод комментария «padding win32
     native structs»). Баннер выше ошибочно говорит idRestoreGame::WriteTraceModel;
     это писатель. ReadTraceModel повторяет формат.
@param trace [EN] Trace model to save / [RU] Модель трассировки для записи
================
*/
void idSaveGame::WriteTraceModel( const idTraceModel &trace ) {
	// [EN] Local ints: vertex/edge/poly and inner edge loops. / [RU] Локальные int: циклы вершин/рёбер/полигонов и рёбер полигона.
	int j, k;

	// [EN] Write trace model shape type via int reference. / [RU] Записать тип формы trace-модели через int-ссылку.
	WriteInt( (int&)trace.type );
	// [EN] Write vertex count. / [RU] Записать numVerts.
	WriteInt( trace.numVerts );
	// [EN] Loop over fixed vertex array. / [RU] Цикл по фиксированному массиву вершин.
	for ( j = 0; j < MAX_TRACEMODEL_VERTS; j++ ) {
		// [EN] Write vertex j position. / [RU] Записать позицию вершины j.
		WriteVec3( trace.verts[j] );
	}
	// [EN] Write edge count. / [RU] Записать numEdges.
	WriteInt( trace.numEdges );
	// [EN] Loop over fixed edge array (MAX+1). / [RU] Цикл по массиву рёбер (MAX+1).
	for ( j = 0; j < (MAX_TRACEMODEL_EDGES+1); j++ ) {
		// [EN] Write edge j first vertex index. / [RU] Записать первый индекс вершины ребра j.
		WriteInt( trace.edges[j].v[0] );
		// [EN] Write edge j second vertex index. / [RU] Записать второй индекс вершины ребра j.
		WriteInt( trace.edges[j].v[1] );
		// [EN] Write edge j normal vector. / [RU] Записать нормаль ребра j.
		WriteVec3( trace.edges[j].normal );
	}
	// [EN] Write polygon count. / [RU] Записать numPolys.
	WriteInt( trace.numPolys );
	// [EN] Loop over fixed polygon array. / [RU] Цикл по фиксированному массиву полигонов.
	for ( j = 0; j < MAX_TRACEMODEL_POLYS; j++ ) {
		// [EN] Write polygon j normal. / [RU] Записать нормаль полигона j.
		WriteVec3( trace.polys[j].normal );
		// [EN] Write polygon j plane distance. / [RU] Записать dist полигона j.
		WriteFloat( trace.polys[j].dist );
		// [EN] Write polygon j bounds. / [RU] Записать bounds полигона j.
		WriteBounds( trace.polys[j].bounds );
		// [EN] Write polygon j edge count. / [RU] Записать numEdges полигона j.
		WriteInt( trace.polys[j].numEdges );
		// [EN] Loop over fixed polygon edge slots. / [RU] Цикл по слотам рёбер полигона.
		for ( k = 0; k < MAX_TRACEMODEL_POLYEDGES; k++ ) {
			// [EN] Write polygon edge index k. / [RU] Записать индекс ребра k полигона.
			WriteInt( trace.polys[j].edges[k] );
		}
	}
	// [EN] Write trace model offset vector. / [RU] Записать offset модели.
	WriteVec3( trace.offset );
	// [EN] Write trace model bounds. / [RU] Записать bounds модели.
	WriteBounds( trace.bounds );
	// [EN] Write convexity flag. / [RU] Записать флаг isConvex.
	WriteBool( trace.isConvex );
	// padding win32 native structs
	// [EN] Existing comment "padding win32 native structs" translated: local 3-byte zero pad. / [RU] Перевод комментария «padding win32 native structs»: локальные 3 нулевых байта выравнивания.
	char tmp[3];
	// [EN] Zero padding buffer. / [RU] Обнулить буфер выравнивания.
	memset( tmp, 0, sizeof( tmp ) );
	// [EN] Write 3 padding bytes to save file. / [RU] Записать 3 байта выравнивания.
	file->Write( tmp, 3 );
}

/*
===================
idSaveGame::WriteClipModel
===================
*/
/*
================
[EN] idSaveGame::WriteClipModel: saves optional clip model pointer. If
     non-NULL writes bool true then calls clipModel->Save(this) (clip model
     serializes its trace model/reference); if NULL writes bool false. Reader
     ReadClipModel mirrors. Affects collision shapes after load.
[RU] idSaveGame::WriteClipModel: сохраняет необязательный указатель клип-модели.
     При non-NULL пишет bool true и вызывает clipModel->Save(this) (модель
     сохраняет trace-модель/ссылку); при NULL пишет bool false. ReadClipModel
     повторяет чтение. Влияет на формы столкновений после загрузки.
@param clipModel [EN] Clip model pointer or NULL / [RU] Указатель клип-модели или NULL
================
*/
void idSaveGame::WriteClipModel( const idClipModel *clipModel ) {
	// [EN] Non-null clip model? / [RU] Клип-модель не NULL?
	if ( clipModel != NULL ) {
		// [EN] Write presence marker true. / [RU] Записать маркер наличия true.
		WriteBool( true );
		// [EN] Let clip model save its own data. / [RU] Попросить клип-модель сохранить свои данные.
		clipModel->Save( this );
	// [EN] NULL clip model. / [RU] Клип-модель NULL.
	} else {
		// [EN] Write presence marker false. / [RU] Записать маркер отсутствия false.
		WriteBool( false );
	}
}

/*
===================
idSaveGame::WriteSoundCommands
===================
*/
/*
================
[EN] idSaveGame::WriteSoundCommands: asks the active sound world to write its
     pending sound commands/state into the save file via
     gameSoundWorld->WriteToSaveGame(file). ReadSoundCommands stops all sounds
     and reads them back so sound queues resume after load.
[RU] idSaveGame::WriteSoundCommands: просит активный звуковой мир записать
     отложенные звуковые команды/состояние в файл через
     gameSoundWorld->WriteToSaveGame(file). ReadSoundCommands останавливает все
     звуки и читает их обратно, чтобы очередь звуков продолжилась после загрузки.
================
*/
void idSaveGame::WriteSoundCommands( void ) {
	// [EN] Serialize sound world save state to file. / [RU] Записать состояние звукового мира в файл.
	gameSoundWorld->WriteToSaveGame( file );
}

/*
======================
idSaveGame::WriteBuildNumber
======================
*/
/*
================
[EN] idSaveGame::WriteBuildNumber: writes engine BUILD_NUMBER constant as
     integer into save file. Stock quirk: parameter `value` is ignored; the
     compiled-in BUILD_NUMBER is always written, not the passed argument.
     Reader ReadBuildNumber reads buildNumber for compatibility checks.
[RU] idSaveGame::WriteBuildNumber: записывает константу BUILD_NUMBER движка
     как int в сохранение. Особенность оригинала: параметр `value` игнорируется;
     всегда пишется скомпилированная константа BUILD_NUMBER, а не аргумент.
     ReadBuildNumber читает buildNumber для проверки совместимости.
@param value [EN] Ignored in stock code / [RU] Игнорируется в оригинале
================
*/
void idSaveGame::WriteBuildNumber( const int value ) {
	// [EN] Write compiled BUILD_NUMBER (parameter value unused). / [RU] Записать скомпилированную BUILD_NUMBER (параметр value не используется).
	file->WriteInt( BUILD_NUMBER );
}

/***********************************************************************
[EN] Existing banner translated: idRestoreGame - reader half of save system.
     Creates object instances from saved class list, restores each class via
     superclass-first CallRestore_r, rebuilds visuals and primitives.
[RU] Перевод баннера: idRestoreGame - читающая половина системы сохранений.
     Создаёт экземпляры объектов по списку классов, восстанавливает каждый класс
     через CallRestore_r (сначала предок), пересобирает визуалы и примитивы.
***********************************************************************/
/***********************************************************************

	idRestoreGame

***********************************************************************/

/*
================
idRestoreGame::RestoreGame
================
*/
/*
================
[EN] idRestoreGame::idRestoreGame: constructor stores the opened save file
     pointer in `file`. Note header says it reads build number, but stock body
     only assigns file; ReadBuildNumber/GetBuildNumber are separate methods
     called by the restore pipeline. object list stays empty until
     CreateObjects.
[RU] idRestoreGame::idRestoreGame: конструктор сохраняет указатель открытого
     файла сохранения в `file`. Заголовок упоминает чтение build number, но в
     оригинале тело только присваивает file; ReadBuildNumber/GetBuildNumber —
     отдельные методы, вызываемые конвейером загрузки. Список объектов пуст до
     CreateObjects.
@param savefile [EN] Open save file to read / [RU] Открытый файл сохранения для чтения
================
*/
idRestoreGame::idRestoreGame( idFile *savefile ) {
	// [EN] Store save file pointer. / [RU] Сохранить указатель файла сохранения.
	file = savefile;
}

/*
================
idRestoreGame::~idRestoreGame()
================
*/
/*
================
[EN] idRestoreGame::~idRestoreGame: empty destructor in stock code. Owned
     objects are expected to be deleted explicitly via DeleteObjects (or on
     Error cleanup); the file itself is owned/closed by caller.
[RU] idRestoreGame::~idRestoreGame: пустой деструктор в оригинале. Объекты
     должны удаляться явно через DeleteObjects (или при Error); файлом владеет
     и закрывает его вызывающий.
================
*/
idRestoreGame::~idRestoreGame() {
}

/*
================
void idRestoreGame::CreateObjects
================
*/
/*
================
[EN] idRestoreGame::CreateObjects: first phase of loading: reads object count
     num from save (written by WriteObjectList), resizes objects list to
     num+1 and zeroes it (index 0 stays NULL sentinel). For i=1..num: reads
     classname string, looks up class type by idClass::GetClass; if unknown
     raises fatal Error; instantiates objects[i] = type->CreateInstance().
     In ID_DEBUG_MEMORY fills new object memory with 0xce pattern via
     InitTypeVariables for leak/uninit diagnostics. Does not restore fields
     yet; RestoreObjects does that.
[RU] idRestoreGame::CreateObjects: первая фаза загрузки: читает из сохранения
     число объектов num (записанное WriteObjectList), задаёт размер objects
     num+1 и обнуляет его (индекс 0 — NULL-маркер). Для i=1..num: читает строку
     classname, ищет тип класса через idClass::GetClass; при неизвестном классе
     фатальный Error; создаёт objects[i] = type->CreateInstance(). В
     ID_DEBUG_MEMORY заполняет память нового объекта шаблоном 0xce через
     InitTypeVariables для диагностики незаинициализированных полей. Поля ещё
     не восстанавливаются; это делает RestoreObjects.
================
*/
void idRestoreGame::CreateObjects( void ) {
	// [EN] Local ints: loop index and object count. / [RU] Локальные int: индекс и число объектов.
	int i, num;
	// [EN] Local string: class name read for object i. / [RU] Локальная строка: имя класса объекта i.
	idStr classname;
	// [EN] Local pointer: resolved type info / class factory. / [RU] Локальный указатель: информация о типе/фабрика класса.
	idTypeInfo *type;

	// [EN] Read number of saved objects. / [RU] Прочитать число сохранённых объектов.
	ReadInt( num );

	// create all the objects
	// [EN] Existing comment "create all the objects" translated: allocate list for num objects plus NULL at 0. / [RU] Перевод комментария «create all the objects»: выделить список на num объектов плюс NULL по индексу 0.
	objects.SetNum( num + 1 );
	// [EN] Zero all object pointers (index 0 remains NULL). / [RU] Обнулить все указатели объектов (индекс 0 — NULL).
	memset( objects.Ptr(), 0, sizeof( objects[ 0 ] ) * objects.Num() );

	// [EN] Loop over real saved objects starting at 1. / [RU] Цикл по объектам с индекса 1.
	for( i = 1; i < objects.Num(); i++ ) {
		// [EN] Read class name of object i. / [RU] Прочитать имя класса объекта i.
		ReadString( classname );
		// [EN] Resolve runtime type info by class name. / [RU] Найти информацию о типе по имени класса.
		type = idClass::GetClass( classname );
		// [EN] Unknown class name? / [RU] Неизвестное имя класса?
		if ( !type ) {
			// [EN] Fatal error for unknown class in save. / [RU] Фатальная ошибка неизвестного класса в сохранении.
			Error( "idRestoreGame::CreateObjects: Unknown class '%s'", classname.c_str() );
		}
		// [EN] Instantiate class via type factory. / [RU] Создать экземпляр класса через фабрику типа.
		objects[ i ] = type->CreateInstance();

// [EN] Debug-memory guard: initialize allocated object memory with pattern in debug builds. / [RU] Условие отладочной памяти: заполнить память объекта шаблоном в отладочной сборке.
#ifdef ID_DEBUG_MEMORY
		// [EN] Debug memory: fill new object with 0xce pattern to detect uninitialized fields. / [RU] Отладка памяти: заполнить объект шаблоном 0xce для поиска незаинициализированных полей.
		InitTypeVariables( objects[i], type->classname, 0xce );
// [EN] End debug-memory object initialization guard. / [RU] Конец блока отладочной инициализации объекта.
#endif
	}
}

/*
================
void idRestoreGame::RestoreObjects
================
*/
/*
================
[EN] idRestoreGame::RestoreObjects: second phase of loading. Reads sound
     commands (stops old sounds then restores queue), restores clip trace
     model cache, then for each object from index 1 calls CallRestore_r(type,
     object) (superclass first) to restore all fields. Afterwards regenerates
     render entities and lights (they are not saved as live objects): for each
     idEntity object calls UpdateVisuals() and Present(). In ID_DEBUG_MEMORY
     dumps restored game state and raises "dumped game states" error.
[RU] idRestoreGame::RestoreObjects: вторая фаза загрузки. Читает звуковые
     команды (останавливает старые звуки и восстанавливает очередь), кэш
     trace-моделей клипов, затем для каждого объекта с индекса 1 вызывает
     CallRestore_r(type, object) (сначала предок) для восстановления полей.
     Затем пересоздаёт render entity и свет (они не сохраняются как живые
     объекты): для каждого idEntity вызывает UpdateVisuals() и Present(). В
     ID_DEBUG_MEMORY делает дамп состояния и ошибку "dumped game states".
================
*/
void idRestoreGame::RestoreObjects( void ) {
	// [EN] Local int: object loop index. / [RU] Локальный int: индекс объекта.
	int i;

	// [EN] Restore pending sound commands/state from file. / [RU] Восстановить звуковые команды/состояние из файла.
	ReadSoundCommands();

	// read trace models
	// [EN] Existing comment "read trace models" translated: restore clip trace model cache. / [RU] Перевод комментария «read trace models»: восстановить кэш trace-моделей клипов.
	idClipModel::RestoreTraceModels( this );

	// restore all the objects
	// [EN] Existing comment "restore all the objects" translated: loop objects and restore their fields. / [RU] Перевод комментария «restore all the objects»: цикл по объектам и восстановление полей.
	for( i = 1; i < objects.Num(); i++ ) {
		// [EN] Recursively call Restore methods from base to derived. / [RU] Рекурсивно вызвать Restore от базы к наследнику.
		CallRestore_r( objects[ i ]->GetType(), objects[ i ] );
	}

	// regenerate render entities and render lights because are not saved
	// [EN] Existing comment above translated: regenerate render entities and render lights because they are not saved; loop all objects. / [RU] Перевод комментария выше: пересоздать render entity и свет, т.к. они не сохраняются; цикл по объектам.
	for( i = 1; i < objects.Num(); i++ ) {
		// [EN] Is restored object an entity? / [RU] Восстановленный объект — сущность?
		if ( objects[ i ]->IsType( idEntity::Type ) ) {
			// [EN] Cast object to idEntity. / [RU] Привести объект к idEntity.
			idEntity *ent = static_cast<idEntity *>( objects[ i ] );
			// [EN] Recompute entity visual state. / [RU] Пересчитать визуальное состояние сущности.
			ent->UpdateVisuals();
			// [EN] Submit entity to render world (recreates render entity/light). / [RU] Отправить сущность в мир рендера (пересоздаёт render entity/свет).
			ent->Present();
		}
	}

// [EN] Debug-memory guard for state dump after restore. / [RU] Условие отладочного дампа состояния после восстановления.
#ifdef ID_DEBUG_MEMORY
	// [EN] Debug memory: save file path base. / [RU] Отладка памяти: база пути сохранения.
	idStr gameState = file->GetName();
	// [EN] Strip extension. / [RU] Убрать расширение.
	gameState.StripFileExtension();
	// [EN] Dump restored state to "<save>_restore" test file. / [RU] Сделать дамп восстановленного состояния в "<save>_restore".
	WriteGameState_f( idCmdArgs( va( "test %s_restore", gameState.c_str() ), false ) );
	// [EN] Disabled comparison of saved/restored game state dumps. / [RU] Отключённое сравнение дампов сохранённого/восстановленного состояния.
	//CompareGameState_f( idCmdArgs( va( "test %s_save", gameState.c_str() ) ) );
	// [EN] Debug build stops after dumping states. / [RU] Отладочная сборка останавливает игру после дампа состояний.
	gameLocal.Error( "dumped game states" );
// [EN] End debug-memory restore state dump guard. / [RU] Конец блока отладочного дампа состояния.
#endif
}

/*
====================
void idRestoreGame::DeleteObjects
====================
*/
/*
================
[EN] idRestoreGame::DeleteObjects: deletes all objects created by
     CreateObjects after restore failure/cancel: removes NULL sentinel at
     index 0 then DeleteContents(true) deletes every object pointer. Prepared
     for cleanup before raising load errors or aborting old game state.
[RU] idRestoreGame::DeleteObjects: удаляет все объекты, созданные CreateObjects,
     при отмене/ошибке загрузки: убирает NULL-маркер по индексу 0, затем
     DeleteContents(true) удаляет все указатели. Очистка перед ошибкой загрузки
     или сбросом старого состояния.
================
*/
void idRestoreGame::DeleteObjects( void ) {

	// Remove the NULL object before deleting
	// [EN] Existing comment "Remove the NULL object before deleting" translated: drop index 0 sentinel so DeleteContents only sees real objects. / [RU] Перевод комментария «Remove the NULL object before deleting»: убрать NULL-маркер индекса 0, чтобы DeleteContents видел только объекты.
	objects.RemoveIndex( 0 );

	// [EN] Delete all instantiated objects and clear list. / [RU] Удалить все созданные объекты и очистить список.
	objects.DeleteContents( true );
}

/*
================
idRestoreGame::Error
================
*/
/*
================
[EN] idRestoreGame::Error: fatal save-load error reporter with printf-style
     variadic format. Formats message into local text[1024] via vsprintf
     (unbounded stock formatting), deletes all partially created objects
     (DeleteContents(true)) to avoid leaks, then calls gameLocal.Error("%s",
     text) which terminates loading. Note: does not remove NULL sentinel before
     DeleteContents (deleting NULL is harmless).
[RU] idRestoreGame::Error: фатальная ошибка чтения сохранения с форматом
     printf. Форматирует сообщение в text[1024] через vsprintf (без ограничения
     длины в оригинале), удаляет все частично созданные объекты
     (DeleteContents(true)) во избежание утечек, затем вызывает
     gameLocal.Error("%s", text), прерывая загрузку. Примечание: NULL-маркер
     перед DeleteContents не удаляется (delete NULL безопасен).
@param fmt [EN] printf-style format string / [RU] Строка формата printf
@param ... [EN] Format arguments / [RU] Аргументы формата
================
*/
void idRestoreGame::Error( const char *fmt, ... ) {
	// [EN] Local varargs cursor. / [RU] Локальный курсор varargs.
	va_list	argptr;
	// [EN] Local formatted error text buffer (1024 chars). / [RU] Локальный буфер текста ошибки (1024 символа).
	char	text[ 1024 ];

	// [EN] Initialize varargs reading after fmt. / [RU] Инициализировать чтение varargs после fmt.
	va_start( argptr, fmt );
	// [EN] Format message into text buffer. / [RU] Отформатировать сообщение в буфер.
	vsprintf( text, fmt, argptr );
	// [EN] End varargs processing. / [RU] Завершить обработку varargs.
	va_end( argptr );

	// [EN] Free any objects created during restore attempt. / [RU] Освободить объекты, созданные в попытке загрузки.
	objects.DeleteContents( true );

	// [EN] Raise fatal game load error with formatted text. / [RU] Вызвать фатальную ошибку загрузки с текстом.
	gameLocal.Error( "%s", text );
}

/*
================
idRestoreGame::CallRestore_r
================
*/
/*
================
[EN] idRestoreGame::CallRestore_r: recursively invokes Restore method chain
     for an object. If cls has superclass: recursively restore superclass
     first; if superclass Restore pointer equals cls Restore pointer (inherited,
     not overridden at this level), return to avoid duplicate call. Otherwise
     invoke (obj->*cls->Restore)(this). Existing inline comment (copy-paste
     says "don't call save...") translated below. Restores base fields before
     derived fields.
[RU] idRestoreGame::CallRestore_r: рекурсивно вызывает цепочку Restore для
     объекта. Если у cls есть предок: сначала восстановить предка; если
     указатель Restore предка равен Restore cls (унаследован, не переопределён)
     — выйти, избегая дубля. Иначе (obj->*cls->Restore)(this). Встроенный
     комментарий (по ошибке говорит «don't call save...») переведён ниже.
     Восстанавливает поля базы до полей наследника.
@param cls [EN] Runtime type info of current class / [RU] Информация о типе класса
@param obj [EN] Object being restored / [RU] Восстанавливаемый объект
================
*/
void idRestoreGame::CallRestore_r( const idTypeInfo *cls, idClass *obj ) {
	// [EN] Has superclass? / [RU] Есть предок?
	if ( cls->super ) {
		// [EN] Restore superclass fields first. / [RU] Сначала восстановить поля предка.
		CallRestore_r( cls->super, obj );
		// [EN] Same Restore function inherited? / [RU] Функция Restore унаследована?
		if ( cls->super->Restore == cls->Restore ) {
			// don't call save on this inheritance level since the function was called in the super class
			// [EN] Existing comment above translated: skip duplicate call of inherited Restore (comment mistakenly says save). / [RU] Перевод комментария выше: пропустить повторный вызов унаследованного Restore (в комментарии ошибочно save).
			return;
		}
	}

	// [EN] Invoke class-specific Restore method. / [RU] Вызвать Restore класса.
	( obj->*cls->Restore )( this );
}

/*
================
idRestoreGame::Read
================
*/
/*
================
[EN] idRestoreGame::Read: reads raw `len` bytes from save file into `buffer`
     via file->Read. Base primitive used by all Read* helpers and custom
     Restore methods; mirrors idSaveGame::Write.
[RU] idRestoreGame::Read: читает `len` сырых байт из файла сохранения в
     `buffer` через file->Read. Базовый примитив для Read*-помощников и
     Restore; зеркало idSaveGame::Write.
@param buffer [EN] Destination buffer / [RU] Буфер-приёмник
@param len [EN] Byte count / [RU] Число байт
================
*/
void idRestoreGame::Read( void *buffer, int len ) {
	// [EN] Read bytes from save file. / [RU] Прочитать байты из файла.
	file->Read( buffer, len );
}

/*
================
idRestoreGame::ReadInt
================
*/
/*
================
[EN] idRestoreGame::ReadInt: reads 32-bit integer from save file into `value`.
[RU] idRestoreGame::ReadInt: читает 32-битное целое из файла в `value`.
@param value [EN] Output integer / [RU] Выходное целое
================
*/
void idRestoreGame::ReadInt( int &value ) {
	// [EN] Read integer from file. / [RU] Прочитать целое из файла.
	file->ReadInt( value );
}

/*
================
idRestoreGame::ReadJoint
================
*/
/*
================
[EN] idRestoreGame::ReadJoint: reads joint handle as 32-bit int via type cast
     reference from file->ReadInt.
[RU] idRestoreGame::ReadJoint: читает дескриптор сустава как int через ссылку
     из file->ReadInt.
@param value [EN] Output joint handle / [RU] Выходной дескриптор сустава
================
*/
void idRestoreGame::ReadJoint( jointHandle_t &value ) {
	// [EN] Read joint handle int. / [RU] Прочитать int дескриптора сустава.
	file->ReadInt( (int&)value );
}

/*
================
idRestoreGame::ReadShort
================
*/
/*
================
[EN] idRestoreGame::ReadShort: reads 16-bit short from save file.
[RU] idRestoreGame::ReadShort: читает 16-битный short из сохранения.
@param value [EN] Output short / [RU] Выходной short
================
*/
void idRestoreGame::ReadShort( short &value ) {
	// [EN] Read short value. / [RU] Прочитать short.
	file->ReadShort( value );
}

/*
================
idRestoreGame::ReadByte
================
*/
/*
================
[EN] idRestoreGame::ReadByte: reads one raw unsigned byte from save file.
[RU] idRestoreGame::ReadByte: читает один беззнаковый байт из сохранения.
@param value [EN] Output byte / [RU] Выходной байт
================
*/
void idRestoreGame::ReadByte( byte &value ) {
	// [EN] Read raw byte. / [RU] Прочитать сырой байт.
	file->Read( &value, sizeof( value ) );
}

/*
================
idRestoreGame::ReadSignedChar
================
*/
/*
================
[EN] idRestoreGame::ReadSignedChar: reads one raw signed char byte.
[RU] idRestoreGame::ReadSignedChar: читает один знаковый байт.
@param value [EN] Output signed char / [RU] Выходной signed char
================
*/
void idRestoreGame::ReadSignedChar( signed char &value ) {
	// [EN] Read raw signed byte. / [RU] Прочитать сырой знаковый байт.
	file->Read( &value, sizeof( value ) );
}

/*
================
idRestoreGame::ReadFloat
================
*/
/*
================
[EN] idRestoreGame::ReadFloat: reads one float from save file.
[RU] idRestoreGame::ReadFloat: читает одно float-значение из сохранения.
@param value [EN] Output float / [RU] Выходной float
================
*/
void idRestoreGame::ReadFloat( float &value ) {
	// [EN] Read float value. / [RU] Прочитать float.
	file->ReadFloat( value );
}

/*
================
idRestoreGame::ReadBool
================
*/
/*
================
[EN] idRestoreGame::ReadBool: reads one boolean from save file.
[RU] idRestoreGame::ReadBool: читает одно bool-значение из сохранения.
@param value [EN] Output bool / [RU] Выходной bool
================
*/
void idRestoreGame::ReadBool( bool &value ) {
	// [EN] Read bool value. / [RU] Прочитать bool.
	file->ReadBool( value );
}

/*
================
idRestoreGame::ReadString
================
*/
/*
================
[EN] idRestoreGame::ReadString: reads string written by WriteString: reads
     int length, validates len >= 0 (otherwise fatal Error "invalid length"),
     resizes idStr to len chars (Fill ' '), then reads len raw bytes into
     string[0]. Note no NUL is read; idStr maintains termination.
[RU] idRestoreGame::ReadString: читает строку формата WriteString: читает int
     длину, проверяет len >= 0 (иначе фатальный Error "invalid length"), задаёт
     длину idStr через Fill(' ') и читает len сырых байт в string[0]. NUL не
     читается; idStr сам хранит завершение.
@param string [EN] Output idStr / [RU] Выходная строка idStr
================
*/
void idRestoreGame::ReadString( idStr &string ) {
	// [EN] Local int: string length from save. / [RU] Локальный int: длина строки из сохранения.
	int len;

	// [EN] Read string length integer. / [RU] Прочитать длину строки.
	ReadInt( len );
	// [EN] Negative length corrupted? / [RU] Отрицательная длина повреждена?
	if ( len < 0 ) {
		// [EN] Fatal error for invalid string length. / [RU] Фатальная ошибка неверной длины строки.
		Error( "idRestoreGame::ReadString: invalid length" );
	}

	// [EN] Allocate len chars in idStr filled with spaces. / [RU] Выделить len символов в idStr, заполненных пробелами.
	string.Fill( ' ', len );
	// [EN] Read raw characters into string buffer. / [RU] Прочитать сырые символы в буфер строки.
	file->Read( &string[ 0 ], len );
}

/*
================
idRestoreGame::ReadVec2
================
*/
/*
================
[EN] idRestoreGame::ReadVec2: reads 2D vector via file->ReadVec2.
[RU] idRestoreGame::ReadVec2: читает 2D-вектор через file->ReadVec2.
@param vec [EN] Output vector / [RU] Выходной вектор
================
*/
void idRestoreGame::ReadVec2( idVec2 &vec ) {
	// [EN] Read vec2. / [RU] Прочитать vec2.
	file->ReadVec2( vec );
}

/*
================
idRestoreGame::ReadVec3
================
*/
/*
================
[EN] idRestoreGame::ReadVec3: reads 3D vector via file->ReadVec3.
[RU] idRestoreGame::ReadVec3: читает 3D-вектор через file->ReadVec3.
@param vec [EN] Output vector / [RU] Выходной вектор
================
*/
void idRestoreGame::ReadVec3( idVec3 &vec ) {
	// [EN] Read vec3. / [RU] Прочитать vec3.
	file->ReadVec3( vec );
}

/*
================
idRestoreGame::ReadVec4
================
*/
/*
================
[EN] idRestoreGame::ReadVec4: reads 4D vector via file->ReadVec4.
[RU] idRestoreGame::ReadVec4: читает 4D-вектор через file->ReadVec4.
@param vec [EN] Output vector / [RU] Выходной вектор
================
*/
void idRestoreGame::ReadVec4( idVec4 &vec ) {
	// [EN] Read vec4. / [RU] Прочитать vec4.
	file->ReadVec4( vec );
}

/*
================
idRestoreGame::ReadVec6
================
*/
/*
================
[EN] idRestoreGame::ReadVec6: reads 6D vector via file->ReadVec6.
[RU] idRestoreGame::ReadVec6: читает 6D-вектор через file->ReadVec6.
@param vec [EN] Output vector / [RU] Выходной вектор
================
*/
void idRestoreGame::ReadVec6( idVec6 &vec ) {
	// [EN] Read vec6. / [RU] Прочитать vec6.
	file->ReadVec6( vec );
}

/*
================
idRestoreGame::ReadBounds
================
*/
/*
================
[EN] idRestoreGame::ReadBounds: reads raw 6-float idBounds into bounds then
     reverses bytes within each float (LittleRevBytes) to undo WriteBounds.
[RU] idRestoreGame::ReadBounds: читает сырые 6 float idBounds в bounds и
     разворачивает байты каждого float (LittleRevBytes), отменяя WriteBounds.
@param bounds [EN] Output bounds / [RU] Выходные границы
================
*/
void idRestoreGame::ReadBounds( idBounds &bounds ) {
	// [EN] Read raw bounds bytes. / [RU] Прочитать сырые байты границ.
	file->Read( &bounds, sizeof( bounds ) );
	// [EN] Restore float byte order for all 6 floats. / [RU] Восстановить порядок байт для всех 6 float.
	LittleRevBytes( &bounds, sizeof(float), sizeof(bounds)/sizeof(float) );
}

/*
================
idRestoreGame::ReadWinding
================
*/
/*
================
[EN] idRestoreGame::ReadWinding: reads int point count, resizes winding with
     SetNumPoints(num), then for each point reads raw sizeof(idVec5) bytes and
     reverses float bytes via LittleRevBytes. Mirrors WriteWinding.
[RU] idRestoreGame::ReadWinding: читает int число точек, задаёт размер контура
     SetNumPoints(num), затем для каждой точки читает сырые sizeof(idVec5) байт
     и разворачивает байты float через LittleRevBytes. Зеркало WriteWinding.
@param w [EN] Output winding / [RU] Выходной контур
================
*/
void idRestoreGame::ReadWinding( idWinding &w )
{
	// [EN] Local ints: point loop and count. / [RU] Локальные int: цикл точек и число.
	int i, num;
	// [EN] Read point count. / [RU] Прочитать число точек.
	file->ReadInt( num );
	// [EN] Allocate num winding points. / [RU] Выделить num точек контура.
	w.SetNumPoints( num );
	// [EN] Loop over winding points. / [RU] Цикл по точкам контура.
	for ( i = 0; i < num; i++ ) {
		// [EN] Read raw idVec5 point bytes. / [RU] Прочитать сырые байты точки idVec5.
		file->Read( &w[i], sizeof(idVec5) );
		// [EN] Reverse float bytes of point i. / [RU] Развернуть байты float точки i.
		LittleRevBytes(&w[i], sizeof(float), sizeof(idVec5)/sizeof(float) );
	}
}

/*
================
idRestoreGame::ReadMat3
================
*/
/*
================
[EN] idRestoreGame::ReadMat3: reads 3x3 matrix via file->ReadMat3.
[RU] idRestoreGame::ReadMat3: читает матрицу 3x3 через file->ReadMat3.
@param mat [EN] Output matrix / [RU] Выходная матрица
================
*/
void idRestoreGame::ReadMat3( idMat3 &mat ) {
	// [EN] Read mat3. / [RU] Прочитать mat3.
	file->ReadMat3( mat );
}

/*
================
idRestoreGame::ReadAngles
================
*/
/*
================
[EN] idRestoreGame::ReadAngles: reads 3 raw floats into idAngles and reverses
     their bytes via LittleRevBytes (count sizeof(idAngles)/sizeof(float)).
[RU] idRestoreGame::ReadAngles: читает 3 сырых float в idAngles и разворачивает
     байты через LittleRevBytes (количество sizeof(idAngles)/sizeof(float)).
@param angles [EN] Output Euler angles / [RU] Выходные углы Эйлера
================
*/
void idRestoreGame::ReadAngles( idAngles &angles ) {
	// [EN] Read raw angles bytes. / [RU] Прочитать сырые байты углов.
	file->Read( &angles, sizeof( angles ) );
	// [EN] Reverse float byte order for angles. / [RU] Восстановить порядок байт float углов.
	LittleRevBytes(&angles, sizeof(float), sizeof(idAngles)/sizeof(float) );
}

/*
================
idRestoreGame::ReadObject
================
*/
/*
================
[EN] idRestoreGame::ReadObject: reads object index written by WriteObject,
     validates it is within [0, objects.Num()) (fatal Error "invalid object
     index" otherwise), and assigns obj = objects[index]. Index 0 returns NULL
     sentinel, restoring null pointers.
[RU] idRestoreGame::ReadObject: читает индекс объекта из WriteObject,
     проверяет диапазон [0, objects.Num()) (иначе фатальная ошибка "invalid
     object index") и присваивает obj = objects[index]. Индекс 0 возвращает
     NULL-маркер, восстанавливая пустые указатели.
@param obj [EN] Output object pointer / [RU] Выходной указатель объекта
================
*/
void idRestoreGame::ReadObject( idClass *&obj ) {
	// [EN] Local int: index read from save. / [RU] Локальный int: индекс из сохранения.
	int index;

	// [EN] Read saved object index. / [RU] Прочитать сохранённый индекс объекта.
	ReadInt( index );
	// [EN] Index outside valid objects list? / [RU] Индекс вне списка объектов?
	if ( ( index < 0 ) || ( index >= objects.Num() ) ) {
		// [EN] Fatal error for corrupt object index. / [RU] Фатальная ошибка неверного индекса.
		Error( "idRestoreGame::ReadObject: invalid object index" );
	}
	// [EN] Resolve index to object pointer (0 -> NULL). / [RU] Преобразовать индекс в указатель (0 -> NULL).
	obj = objects[ index ];
}

/*
================
idRestoreGame::ReadStaticObject
================
*/
/*
================
[EN] idRestoreGame::ReadStaticObject: restores a static/embedded object's
     fields inline by calling CallRestore_r(obj.GetType(), &obj); mirror of
     WriteStaticObject.
[RU] idRestoreGame::ReadStaticObject: восстанавливает поля статического/
     встроенного объекта вызовом CallRestore_r(obj.GetType(), &obj); зеркало
     WriteStaticObject.
@param obj [EN] Object to restore / [RU] Восстанавливаемый объект
================
*/
void idRestoreGame::ReadStaticObject( idClass &obj ) {
	// [EN] Recursively call Restore chain on object. / [RU] Рекурсивно вызвать цепочку Restore объекта.
	CallRestore_r( obj.GetType(), &obj );
}

/*
================
idRestoreGame::ReadDict
================
*/
/*
================
[EN] idRestoreGame::ReadDict: reads dictionary saved by WriteDict. Reads
     integer count num; if num<0 sets local pointer dict=NULL (stock quirk:
     only local parameter reassigned, caller's pointer/dict contents are not
     cleared or nulled), otherwise clears dict->Clear() and reads num pairs of
     key/value strings, inserting with dict->Set(key,value). Assumes dict
     pointer valid for num>=0.
[RU] idRestoreGame::ReadDict: читает словарь из WriteDict. Читает int num; при
     num<0 присваивает локальному параметру dict=NULL (особенность: меняется
     только локальная копия указателя, словарь/указатель вызывающего не
     очищаются), иначе dict->Clear() и читает num пар строк ключ/значение через
     dict->Set(key,value). Для num>=0 предполагается валидный указатель dict.
@param dict [EN] Dictionary to fill / [RU] Словарь для заполнения
================
*/
void idRestoreGame::ReadDict( idDict *dict ) {
	// [EN] Local int: pair count from save. / [RU] Локальный int: число пар из сохранения.
	int num;
	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;
	// [EN] Local string: temporary key. / [RU] Локальная строка: временный ключ.
	idStr key;
	// [EN] Local string: temporary value. / [RU] Локальная строка: временное значение.
	idStr value;

	// [EN] Read pair count or -1 marker. / [RU] Прочитать число пар или маркер -1.
	ReadInt( num );

	// [EN] Negative count means saved NULL dict? / [RU] Отрицательное число = сохранён NULL-словарь?
	if ( num < 0 ) {
		// [EN] Stock quirk: assigns local pointer dict=NULL (no effect on caller). / [RU] Особенность: локальный указатель dict=NULL (на вызывающего не влияет).
		dict = NULL;
	// [EN] Non-null dictionary data follows. / [RU] Далее данные ненулевого словаря.
	} else {
		// [EN] Clear existing dictionary pairs. / [RU] Очистить существующие пары словаря.
		dict->Clear();
		// [EN] Loop over saved pairs. / [RU] Цикл по сохранённым парам.
		for( i = 0; i < num; i++ ) {
			// [EN] Read key string. / [RU] Прочитать строку ключа.
			ReadString( key );
			// [EN] Read value string. / [RU] Прочитать строку значения.
			ReadString( value );
			// [EN] Insert key/value into dictionary. / [RU] Вставить ключ/значение в словарь.
			dict->Set( key, value );
		}
	}
}

/*
================
idRestoreGame::ReadMaterial
================
*/
/*
================
[EN] idRestoreGame::ReadMaterial: reads material name string; empty string
     yields NULL, otherwise resolves via declManager->FindMaterial(name).
     Mirror of WriteMaterial; preserves NULL material references.
[RU] idRestoreGame::ReadMaterial: читает строку имени материала; пустая строка
     даёт NULL, иначе ищет через declManager->FindMaterial(name). Зеркало
     WriteMaterial; сохраняет пустые ссылки на материалы.
@param material [EN] Output material reference / [RU] Выходная ссылка на материал
================
*/
void idRestoreGame::ReadMaterial( const idMaterial *&material ) {
	// [EN] Local string: material name from save. / [RU] Локальная строка: имя материала.
	idStr name;

	// [EN] Read saved material name. / [RU] Прочитать имя материала.
	ReadString( name );
	// [EN] Empty name means NULL material? / [RU] Пустое имя = NULL материал?
	if ( !name.Length() ) {
		// [EN] Restore NULL material. / [RU] Восстановить NULL.
		material = NULL;
	// [EN] Material name non-empty. / [RU] Имя материала непустое.
	} else {
		// [EN] Resolve material declaration by name. / [RU] Найти материал по имени.
		material = declManager->FindMaterial( name );
	}
}

/*
================
idRestoreGame::ReadSkin
================
*/
/*
================
[EN] idRestoreGame::ReadSkin: reads skin name; empty -> NULL, otherwise
     declManager->FindSkin(name). Mirror of WriteSkin.
[RU] idRestoreGame::ReadSkin: читает имя скина; пусто -> NULL, иначе
     declManager->FindSkin(name). Зеркало WriteSkin.
@param skin [EN] Output skin reference / [RU] Выходная ссылка на скин
================
*/
void idRestoreGame::ReadSkin( const idDeclSkin *&skin ) {
	// [EN] Local string: skin name. / [RU] Локальная строка: имя скина.
	idStr name;

	// [EN] Read saved skin name. / [RU] Прочитать имя скина.
	ReadString( name );
	// [EN] Empty name -> NULL skin? / [RU] Пустое имя -> NULL скин?
	if ( !name.Length() ) {
		// [EN] Restore NULL skin. / [RU] Восстановить NULL скин.
		skin = NULL;
	// [EN] Non-empty skin name. / [RU] Непустое имя скина.
	} else {
		// [EN] Resolve skin declaration. / [RU] Найти декларацию скина.
		skin = declManager->FindSkin( name );
	}
}

/*
================
idRestoreGame::ReadParticle
================
*/
/*
================
[EN] idRestoreGame::ReadParticle: reads particle declaration name; empty ->
     NULL, otherwise declManager->FindType(DECL_PARTICLE,name) cast to
     idDeclParticle. Mirror of WriteParticle.
[RU] idRestoreGame::ReadParticle: читает имя декларации частиц; пусто -> NULL,
     иначе FindType(DECL_PARTICLE,name) с приведением к idDeclParticle. Зеркало
     WriteParticle.
@param particle [EN] Output particle declaration / [RU] Выходная декларация частиц
================
*/
void idRestoreGame::ReadParticle( const idDeclParticle *&particle ) {
	// [EN] Local string: particle declaration name. / [RU] Локальная строка: имя декларации частиц.
	idStr name;

	// [EN] Read saved particle name. / [RU] Прочитать имя частиц.
	ReadString( name );
	// [EN] Empty name -> NULL particle? / [RU] Пустое имя -> NULL частицы?
	if ( !name.Length() ) {
		// [EN] Restore NULL particle. / [RU] Восстановить NULL.
		particle = NULL;
	// [EN] Non-empty particle name. / [RU] Непустое имя частиц.
	} else {
		// [EN] Resolve DECL_PARTICLE and cast to idDeclParticle. / [RU] Найти DECL_PARTICLE и привести к idDeclParticle.
		particle = static_cast<const idDeclParticle *>( declManager->FindType( DECL_PARTICLE, name ) );
	}
}

/*
================
idRestoreGame::ReadFX
================
*/
/*
================
[EN] idRestoreGame::ReadFX: reads FX declaration name; empty -> NULL,
     otherwise declManager->FindType(DECL_FX,name) cast to idDeclFX. Mirror of
     WriteFX.
[RU] idRestoreGame::ReadFX: читает имя FX; пусто -> NULL, иначе
     FindType(DECL_FX,name) с приведением к idDeclFX. Зеркало WriteFX.
@param fx [EN] Output FX declaration / [RU] Выходная декларация FX
================
*/
void idRestoreGame::ReadFX( const idDeclFX *&fx ) {
	// [EN] Local string: FX declaration name. / [RU] Локальная строка: имя FX.
	idStr name;

	// [EN] Read saved FX name. / [RU] Прочитать имя FX.
	ReadString( name );
	// [EN] Empty name -> NULL FX? / [RU] Пустое имя -> NULL FX?
	if ( !name.Length() ) {
		// [EN] Restore NULL FX. / [RU] Восстановить NULL.
		fx = NULL;
	// [EN] Non-empty FX name. / [RU] Непустое имя FX.
	} else {
		// [EN] Resolve DECL_FX and cast to idDeclFX. / [RU] Найти DECL_FX и привести к idDeclFX.
		fx = static_cast<const idDeclFX *>( declManager->FindType( DECL_FX, name ) );
	}
}

/*
================
idRestoreGame::ReadSoundShader
================
*/
/*
================
[EN] idRestoreGame::ReadSoundShader: reads sound shader name; empty -> NULL,
     otherwise declManager->FindSound(name). Mirror of WriteSoundShader.
[RU] idRestoreGame::ReadSoundShader: читает имя звукового шейдера; пусто -> NULL,
     иначе declManager->FindSound(name). Зеркало WriteSoundShader.
@param shader [EN] Output sound shader / [RU] Выходной звуковой шейдер
================
*/
void idRestoreGame::ReadSoundShader( const idSoundShader *&shader ) {
	// [EN] Local string: sound shader name. / [RU] Локальная строка: имя звукового шейдера.
	idStr name;

	// [EN] Read saved shader name. / [RU] Прочитать имя шейдера.
	ReadString( name );
	// [EN] Empty name -> NULL shader? / [RU] Пустое имя -> NULL шейдер?
	if ( !name.Length() ) {
		// [EN] Restore NULL sound shader. / [RU] Восстановить NULL шейдер.
		shader = NULL;
	// [EN] Non-empty sound shader name. / [RU] Непустое имя шейдера.
	} else {
		// [EN] Resolve sound shader by name. / [RU] Найти звуковой шейдер по имени.
		shader = declManager->FindSound( name );
	}
}

/*
================
idRestoreGame::ReadModelDef
================
*/
/*
================
[EN] idRestoreGame::ReadModelDef: reads model definition name; empty -> NULL,
     otherwise declManager->FindType(DECL_MODELDEF,name,false) cast to
     idDeclModelDef. Mirror of WriteModelDef.
[RU] idRestoreGame::ReadModelDef: читает имя модели; пусто -> NULL, иначе
     FindType(DECL_MODELDEF,name,false) с приведением к idDeclModelDef. Зеркало
     WriteModelDef.
@param modelDef [EN] Output model definition / [RU] Выходное определение модели
================
*/
void idRestoreGame::ReadModelDef( const idDeclModelDef *&modelDef ) {
	// [EN] Local string: model definition name. / [RU] Локальная строка: имя определения модели.
	idStr name;

	// [EN] Read saved model def name. / [RU] Прочитать имя модели.
	ReadString( name );
	// [EN] Empty name -> NULL modelDef? / [RU] Пустое имя -> NULL modelDef?
	if ( !name.Length() ) {
		// [EN] Restore NULL model definition. / [RU] Восстановить NULL.
		modelDef = NULL;
	// [EN] Non-empty model def name. / [RU] Непустое имя модели.
	} else {
		// [EN] Resolve DECL_MODELDEF without error on missing. / [RU] Найти DECL_MODELDEF без ошибки при отсутствии.
		modelDef = static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, name, false ) );
	}
}

/*
================
idRestoreGame::ReadModel
================
*/
/*
================
[EN] idRestoreGame::ReadModel: reads render model name; empty -> NULL,
     otherwise renderModelManager->FindModel(name). Mirror of WriteModel.
[RU] idRestoreGame::ReadModel: читает имя модели рендера; пусто -> NULL, иначе
     renderModelManager->FindModel(name). Зеркало WriteModel.
@param model [EN] Output render model pointer / [RU] Выходной указатель модели
================
*/
void idRestoreGame::ReadModel( idRenderModel *&model ) {
	// [EN] Local string: render model name. / [RU] Локальная строка: имя модели рендера.
	idStr name;

	// [EN] Read saved model name. / [RU] Прочитать имя модели.
	ReadString( name );
	// [EN] Empty name -> NULL model? / [RU] Пустое имя -> NULL модель?
	if ( !name.Length() ) {
		// [EN] Restore NULL model. / [RU] Восстановить NULL модель.
		model = NULL;
	// [EN] Non-empty model name. / [RU] Непустое имя модели.
	} else {
		// [EN] Resolve render model by name. / [RU] Найти модель рендера по имени.
		model = renderModelManager->FindModel( name );
	}
}

/*
================
idRestoreGame::ReadUserInterface
================
*/
/*
================
[EN] idRestoreGame::ReadUserInterface: reads UI reference. Reads name string;
     empty -> ui=NULL (no unique flag stored). Otherwise reads bool unique,
     finds GUI via uiManager->FindGui(name, true, unique); if found calls
     ui->ReadFromSaveGame(file); on false raises fatal Error (original message
     mentions idSaveGame::ReadUserInterface typo), else calls
     ui->StateChanged(gameLocal.time) to refresh GUI state. Mirrors
     WriteUserInterface.
[RU] idRestoreGame::ReadUserInterface: читает ссылку на UI. Читает имя; пусто ->
     ui=NULL (флаг unique не писался). Иначе читает bool unique, находит GUI
     через uiManager->FindGui(name,true,unique); если найден, вызывает
     ui->ReadFromSaveGame(file); при false — фатальная ошибка (в тексте
     оригинала опечатка idSaveGame::ReadUserInterface), иначе
     ui->StateChanged(gameLocal.time) для обновления состояния. Зеркало
     WriteUserInterface.
@param ui [EN] Output user interface pointer / [RU] Выходной указатель UI
================
*/
void idRestoreGame::ReadUserInterface( idUserInterface *&ui ) {
	// [EN] Local string: UI name from save. / [RU] Локальная строка: имя UI.
	idStr name;

	// [EN] Read saved UI name. / [RU] Прочитать имя UI.
	ReadString( name );
	// [EN] Empty name -> NULL UI? / [RU] Пустое имя -> NULL UI?
	if ( !name.Length() ) {
		// [EN] Restore NULL UI. / [RU] Восстановить NULL UI.
		ui = NULL;
	// [EN] UI name non-empty. / [RU] Имя UI непустое.
	} else {
		// [EN] Local bool: unique GUI state flag. / [RU] Локальный bool: флаг уникального GUI.
		bool unique;
		// [EN] Read unique flag. / [RU] Прочитать флаг unique.
		ReadBool( unique );
		// [EN] Find/create GUI by name with unique flag. / [RU] Найти/создать GUI по имени с флагом unique.
		ui = uiManager->FindGui( name, true, unique );
		// [EN] GUI resolved? / [RU] GUI найден?
		if ( ui ) {
			// [EN] Ask GUI to restore state; failure is fatal. / [RU] Попросить GUI восстановить состояние; сбой фатален.
			if ( ui->ReadFromSaveGame( file ) == false ) {
				// [EN] Fatal error (original message says idSaveGame::ReadUserInterface). / [RU] Фатальная ошибка (в тексте оригинала idSaveGame::ReadUserInterface).
				Error( "idSaveGame::ReadUserInterface: ui failed to read properly\n" );
			// [EN] GUI restored successfully. / [RU] GUI успешно восстановлен.
			} else {
				// [EN] Notify GUI state changed at current game time. / [RU] Уведомить GUI об изменении состояния на текущее время.
				ui->StateChanged( gameLocal.time );
			}
		}
	}
}

/*
================
idRestoreGame::ReadRenderEntity
================
*/
/*
================
[EN] idRestoreGame::ReadRenderEntity: restores renderEntity_t from save.
     Reads hModel, entityNum, bodyId, bounds; clears callback/callbackData
     (existing comment: callback set by class Restore), reads suppress IDs,
     origin/axis, customShader/referenceShader/customSkin, reads sound emitter
     index -> referenceSound = gameSoundWorld->EmitterForIndex(index),
     shaderParms, GUI slots via ReadUserInterface. Existing comment above
     translated: idEntity will restore cameraTarget, used in Present to restore
     remoteRenderView; sets remoteRenderView=NULL, joints=NULL, numJoints=0.
     Reads modelDepthHack, noSelfShadow/noShadow/noDynamicInteractions/
     weaponDepthHack, forceUpdate. Mirrors WriteRenderEntity.
[RU] idRestoreGame::ReadRenderEntity: восстанавливает renderEntity_t. Читает
     hModel, entityNum, bodyId, bounds; очищает callback/callbackData
     (комментарий: callback ставит Restore класса), читает suppress ID,
     origin/axis, customShader/referenceShader/customSkin, индекс звукового
     эмиттера -> referenceSound=EmitterForIndex(index), shaderParms, слоты GUI
     через ReadUserInterface. Перевод комментария выше: idEntity восстановит
     cameraTarget, используемый в Present для remoteRenderView; ставит
     remoteRenderView=NULL, joints=NULL, numJoints=0. Читает modelDepthHack,
     noSelfShadow/noShadow/noDynamicInteractions/weaponDepthHack, forceUpdate.
     Зеркало WriteRenderEntity.
@param renderEntity [EN] Render entity to fill / [RU] Заполняемая сущность рендера
================
*/
void idRestoreGame::ReadRenderEntity( renderEntity_t &renderEntity ) {
	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;
	// [EN] Local int: sound emitter index. / [RU] Локальный int: индекс звукового эмиттера.
	int index;

	// [EN] Restore render model reference. / [RU] Восстановить модель рендера.
	ReadModel( renderEntity.hModel );

	// [EN] Restore owning entity number. / [RU] Восстановить entityNum.
	ReadInt( renderEntity.entityNum );
	// [EN] Restore bodyId. / [RU] Восстановить bodyId.
	ReadInt( renderEntity.bodyId );

	// [EN] Restore render bounds. / [RU] Восстановить bounds.
	ReadBounds( renderEntity.bounds );

	// callback is set by class's Restore function
	// [EN] Existing comment above translated: class Restore installs callback and callbackData itself; clear them here. / [RU] Перевод комментария выше: callback и callbackData ставит Restore класса; здесь обнулить.
	renderEntity.callback = NULL;
	// [EN] Clear callbackData pointer. / [RU] Обнулить callbackData.
	renderEntity.callbackData = NULL;

	// [EN] Restore suppressSurfaceInViewID. / [RU] Восстановить suppressSurfaceInViewID.
	ReadInt( renderEntity.suppressSurfaceInViewID );
	// [EN] Restore suppressShadowInViewID. / [RU] Восстановить suppressShadowInViewID.
	ReadInt( renderEntity.suppressShadowInViewID );
	// [EN] Restore suppressShadowInLightID. / [RU] Восстановить suppressShadowInLightID.
	ReadInt( renderEntity.suppressShadowInLightID );
	// [EN] Restore allowSurfaceInViewID. / [RU] Восстановить allowSurfaceInViewID.
	ReadInt( renderEntity.allowSurfaceInViewID );

	// [EN] Restore render origin. / [RU] Восстановить origin.
	ReadVec3( renderEntity.origin );
	// [EN] Restore render axis. / [RU] Восстановить axis.
	ReadMat3( renderEntity.axis );

	// [EN] Restore customShader material. / [RU] Восстановить customShader.
	ReadMaterial( renderEntity.customShader );
	// [EN] Restore referenceShader material. / [RU] Восстановить referenceShader.
	ReadMaterial( renderEntity.referenceShader );
	// [EN] Restore customSkin. / [RU] Восстановить customSkin.
	ReadSkin( renderEntity.customSkin );

	// [EN] Read sound emitter index. / [RU] Прочитать индекс звукового эмиттера.
	ReadInt( index );
	// [EN] Resolve sound emitter by index. / [RU] Найти эмиттер звука по индексу.
	renderEntity.referenceSound = gameSoundWorld->EmitterForIndex( index );

	// [EN] Loop over shader parameter array. / [RU] Цикл по параметрам шейдера.
	for( i = 0; i < MAX_ENTITY_SHADER_PARMS; i++ ) {
		// [EN] Restore shader parameter i. / [RU] Восстановить параметр шейдера i.
		ReadFloat( renderEntity.shaderParms[ i ] );
	}

	// [EN] Loop over render entity GUI slots. / [RU] Цикл по слотам GUI.
	for( i = 0; i < MAX_RENDERENTITY_GUI; i++ ) {
		// [EN] Restore GUI slot i. / [RU] Восстановить GUI i.
		ReadUserInterface( renderEntity.gui[ i ] );
	}

	// idEntity will restore "cameraTarget", which will be used in idEntity::Present to restore the remoteRenderView
	// [EN] Existing comment above translated: idEntity will restore cameraTarget, used in idEntity::Present to restore remoteRenderView; clear it here. / [RU] Перевод комментария выше: idEntity восстановит cameraTarget, используемый в Present для remoteRenderView; обнулить здесь.
	renderEntity.remoteRenderView = NULL;

	// [EN] No restored joint cache pointer yet. / [RU] Указателя кэша суставов пока нет.
	renderEntity.joints = NULL;
	// [EN] Zero joint count (rebuilt by entity). / [RU] Ноль суставов (пересоберёт сущность).
	renderEntity.numJoints = 0;

	// [EN] Restore modelDepthHack. / [RU] Восстановить modelDepthHack.
	ReadFloat( renderEntity.modelDepthHack );

	// [EN] Restore noSelfShadow flag. / [RU] Восстановить noSelfShadow.
	ReadBool( renderEntity.noSelfShadow );
	// [EN] Restore noShadow flag. / [RU] Восстановить noShadow.
	ReadBool( renderEntity.noShadow );
	// [EN] Restore noDynamicInteractions flag. / [RU] Восстановить noDynamicInteractions.
	ReadBool( renderEntity.noDynamicInteractions );
	// [EN] Restore weaponDepthHack flag. / [RU] Восстановить weaponDepthHack.
	ReadBool( renderEntity.weaponDepthHack );

	// [EN] Restore forceUpdate int. / [RU] Восстановить forceUpdate.
	ReadInt( renderEntity.forceUpdate );
}

/*
================
idRestoreGame::ReadRenderLight
================
*/
/*
================
[EN] idRestoreGame::ReadRenderLight: restores renderLight_t from save.
     Reads axis, origin, suppress/allow light view IDs, noShadows/noSpecular/
     pointLight/parallel flags, lightRadius/lightCenter, target/right/up/start/
     end, comment above translated: prelightModel is restored by idLight from
     entity name, so set NULL; reads lightId, shader material, shaderParms,
     sound emitter index -> referenceSound=EmitterForIndex. Mirrors
     WriteRenderLight.
[RU] idRestoreGame::ReadRenderLight: восстанавливает renderLight_t. Читает axis,
     origin, suppress/allow light view ID, флаги noShadows/noSpecular/
     pointLight/parallel, lightRadius/lightCenter, target/right/up/start/end;
     перевод комментария выше: prelightModel восстанавливает idLight по имени
     сущности, поэтому NULL; читает lightId, shader, shaderParms, индекс
     эмиттера -> referenceSound=EmitterForIndex. Зеркало WriteRenderLight.
@param renderLight [EN] Render light to fill / [RU] Заполняемый свет рендера
================
*/
void idRestoreGame::ReadRenderLight( renderLight_t &renderLight ) {
	// [EN] Local int: sound emitter index. / [RU] Локальный int: индекс звукового эмиттера.
	int index;
	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;

	// [EN] Restore light orientation axis. / [RU] Восстановить ось света.
	ReadMat3( renderLight.axis );
	// [EN] Restore light origin. / [RU] Восстановить origin света.
	ReadVec3( renderLight.origin );

	// [EN] Restore suppressLightInViewID. / [RU] Восстановить suppressLightInViewID.
	ReadInt( renderLight.suppressLightInViewID );
	// [EN] Restore allowLightInViewID. / [RU] Восстановить allowLightInViewID.
	ReadInt( renderLight.allowLightInViewID );
	// [EN] Restore noShadows flag. / [RU] Восстановить noShadows.
	ReadBool( renderLight.noShadows );
	// [EN] Restore noSpecular flag. / [RU] Восстановить noSpecular.
	ReadBool( renderLight.noSpecular );
	// [EN] Restore pointLight flag. / [RU] Восстановить pointLight.
	ReadBool( renderLight.pointLight );
	// [EN] Restore parallel flag. / [RU] Восстановить parallel.
	ReadBool( renderLight.parallel );

	// [EN] Restore lightRadius vector. / [RU] Восстановить lightRadius.
	ReadVec3( renderLight.lightRadius );
	// [EN] Restore lightCenter vector. / [RU] Восстановить lightCenter.
	ReadVec3( renderLight.lightCenter );

	// [EN] Restore target vector. / [RU] Восстановить target.
	ReadVec3( renderLight.target );
	// [EN] Restore right vector. / [RU] Восстановить right.
	ReadVec3( renderLight.right );
	// [EN] Restore up vector. / [RU] Восстановить up.
	ReadVec3( renderLight.up );
	// [EN] Restore start vector. / [RU] Восстановить start.
	ReadVec3( renderLight.start );
	// [EN] Restore end vector. / [RU] Восстановить end.
	ReadVec3( renderLight.end );

	// only idLight has a prelightModel and it's always based on the entityname, so we'll restore it there
	// ReadModel( renderLight.prelightModel );
	// [EN] Existing comments above translated: prelightModel not saved (idLight restores it from entityname); clear pointer. / [RU] Перевод комментариев выше: prelightModel не сохраняется (idLight восстановит по имени); обнулить указатель.
	renderLight.prelightModel = NULL;

	// [EN] Restore lightId. / [RU] Восстановить lightId.
	ReadInt( renderLight.lightId );

	// [EN] Restore shader material. / [RU] Восстановить shader.
	ReadMaterial( renderLight.shader );

	// [EN] Loop over shader parameters. / [RU] Цикл по параметрам шейдера.
	for( i = 0; i < MAX_ENTITY_SHADER_PARMS; i++ ) {
		// [EN] Restore shader parameter i. / [RU] Восстановить параметр шейдера i.
		ReadFloat( renderLight.shaderParms[ i ] );
	}

	// [EN] Read reference sound emitter index. / [RU] Прочитать индекс эмиттера.
	ReadInt( index );
	// [EN] Resolve sound emitter by index. / [RU] Найти эмиттер по индексу.
	renderLight.referenceSound = gameSoundWorld->EmitterForIndex( index );
}

/*
================
idRestoreGame::ReadRefSound
================
*/
/*
================
[EN] idRestoreGame::ReadRefSound: restores refSound_t: reads emitter index ->
     referenceSound=EmitterForIndex, origin, listenerId, shader via
     ReadSoundShader, diversity, waitfortrigger, parms minDistance/
     maxDistance/volume/shakes/soundShaderFlags/soundClass. Mirrors
     WriteRefSound.
[RU] idRestoreGame::ReadRefSound: восстанавливает refSound_t: индекс эмиттера ->
     referenceSound=EmitterForIndex, origin, listenerId, shader через
     ReadSoundShader, diversity, waitfortrigger, parms minDistance/
     maxDistance/volume/shakes/soundShaderFlags/soundClass. Зеркало WriteRefSound.
@param refSound [EN] Reference sound to fill / [RU] Заполняемый звук
================
*/
void idRestoreGame::ReadRefSound( refSound_t &refSound ) {
	// [EN] Local int: sound emitter index. / [RU] Локальный int: индекс эмиттера.
	int		index;
	// [EN] Read emitter index. / [RU] Прочитать индекс эмиттера.
	ReadInt( index );

	// [EN] Resolve sound emitter by index. / [RU] Найти эмиттер по индексу.
	refSound.referenceSound = gameSoundWorld->EmitterForIndex( index );
	// [EN] Restore sound origin. / [RU] Восстановить origin звука.
	ReadVec3( refSound.origin );
	// [EN] Restore listenerId. / [RU] Восстановить listenerId.
	ReadInt( refSound.listenerId );
	// [EN] Restore sound shader. / [RU] Восстановить shader.
	ReadSoundShader( refSound.shader );
	// [EN] Restore diversity. / [RU] Восстановить diversity.
	ReadFloat( refSound.diversity );
	// [EN] Restore waitfortrigger. / [RU] Восстановить waitfortrigger.
	ReadBool( refSound.waitfortrigger );

	// [EN] Restore minDistance. / [RU] Восстановить minDistance.
	ReadFloat( refSound.parms.minDistance );
	// [EN] Restore maxDistance. / [RU] Восстановить maxDistance.
	ReadFloat( refSound.parms.maxDistance );
	// [EN] Restore volume. / [RU] Восстановить volume.
	ReadFloat( refSound.parms.volume );
	// [EN] Restore shakes. / [RU] Восстановить shakes.
	ReadFloat( refSound.parms.shakes );
	// [EN] Restore soundShaderFlags. / [RU] Восстановить soundShaderFlags.
	ReadInt( refSound.parms.soundShaderFlags );
	// [EN] Restore soundClass. / [RU] Восстановить soundClass.
	ReadInt( refSound.parms.soundClass );
}

/*
================
idRestoreGame::ReadRenderView
================
*/
/*
================
[EN] idRestoreGame::ReadRenderView: restores renderView_t: viewID,
     x/y/width/height, fov_x/fov_y, vieworg, viewaxis, cramZNear, time and
     all MAX_GLOBAL_SHADER_PARMS shaderParms. Mirrors WriteRenderView.
[RU] idRestoreGame::ReadRenderView: восстанавливает renderView_t: viewID,
     x/y/width/height, fov_x/fov_y, vieworg, viewaxis, cramZNear, time и все
     MAX_GLOBAL_SHADER_PARMS shaderParms. Зеркало WriteRenderView.
@param view [EN] Render view to fill / [RU] Заполняемый вид рендера
================
*/
void idRestoreGame::ReadRenderView( renderView_t &view ) {
	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;

	// [EN] Restore view ID. / [RU] Восстановить viewID.
	ReadInt( view.viewID );
	// [EN] Restore viewport X. / [RU] Восстановить x.
	ReadInt( view.x );
	// [EN] Restore viewport Y. / [RU] Восстановить y.
	ReadInt( view.y );
	// [EN] Restore viewport width. / [RU] Восстановить width.
	ReadInt( view.width );
	// [EN] Restore viewport height. / [RU] Восстановить height.
	ReadInt( view.height );

	// [EN] Restore fov_x. / [RU] Восстановить fov_x.
	ReadFloat( view.fov_x );
	// [EN] Restore fov_y. / [RU] Восстановить fov_y.
	ReadFloat( view.fov_y );
	// [EN] Restore camera origin. / [RU] Восстановить vieworg.
	ReadVec3( view.vieworg );
	// [EN] Restore camera axis matrix. / [RU] Восстановить viewaxis.
	ReadMat3( view.viewaxis );

	// [EN] Restore cramZNear bool. / [RU] Восстановить cramZNear.
	ReadBool( view.cramZNear );

	// [EN] Restore view time. / [RU] Восстановить time.
	ReadInt( view.time );

	// [EN] Loop over global shader parameters. / [RU] Цикл по глобальным параметрам шейдера.
	for( i = 0; i < MAX_GLOBAL_SHADER_PARMS; i++ ) {
		// [EN] Restore global shader parameter i. / [RU] Восстановить глобальный параметр i.
		ReadFloat( view.shaderParms[ i ] );
	}
}

/*
=================
idRestoreGame::ReadUsercmd
=================
*/
/*
================
[EN] idRestoreGame::ReadUsercmd: restores usercmd_t input sample field by field
     in exact WriteUsercmd order: gameFrame, gameTime, duplicateCount, buttons,
     forward/right/up moves, angles[0..2], mx/my, impulse, flags, sequence.
[RU] idRestoreGame::ReadUsercmd: восстанавливает usercmd_t в точном порядке
     WriteUsercmd: gameFrame, gameTime, duplicateCount, buttons, forward/right/
     upmove, angles[0..2], mx/my, impulse, flags, sequence.
@param usercmd [EN] User command to fill / [RU] Заполняемая команда пользователя
================
*/
void idRestoreGame::ReadUsercmd( usercmd_t &usercmd ) {
	// [EN] Restore gameFrame. / [RU] Восстановить gameFrame.
	ReadInt( usercmd.gameFrame );
	// [EN] Restore gameTime. / [RU] Восстановить gameTime.
	ReadInt( usercmd.gameTime );
	// [EN] Restore duplicateCount. / [RU] Восстановить duplicateCount.
	ReadInt( usercmd.duplicateCount );
	// [EN] Restore buttons byte. / [RU] Восстановить buttons.
	ReadByte( usercmd.buttons );
	// [EN] Restore forwardmove. / [RU] Восстановить forwardmove.
	ReadSignedChar( usercmd.forwardmove );
	// [EN] Restore rightmove. / [RU] Восстановить rightmove.
	ReadSignedChar( usercmd.rightmove );
	// [EN] Restore upmove. / [RU] Восстановить upmove.
	ReadSignedChar( usercmd.upmove );
	// [EN] Restore angles[0] pitch. / [RU] Восстановить angles[0].
	ReadShort( usercmd.angles[0] );
	// [EN] Restore angles[1] yaw. / [RU] Восстановить angles[1].
	ReadShort( usercmd.angles[1] );
	// [EN] Restore angles[2] roll. / [RU] Восстановить angles[2].
	ReadShort( usercmd.angles[2] );
	// [EN] Restore mouse mx. / [RU] Восстановить mx.
	ReadShort( usercmd.mx );
	// [EN] Restore mouse my. / [RU] Восстановить my.
	ReadShort( usercmd.my );
	// [EN] Restore impulse. / [RU] Восстановить impulse.
	ReadSignedChar( usercmd.impulse );
	// [EN] Restore flags byte. / [RU] Восстановить flags.
	ReadByte( usercmd.flags );
	// [EN] Restore sequence. / [RU] Восстановить sequence.
	ReadInt( usercmd.sequence );
}

/*
===================
idRestoreGame::ReadContactInfo
===================
*/
/*
================
[EN] idRestoreGame::ReadContactInfo: restores contactInfo_t: type via int
     reference cast, point, normal, dist, contents, material via ReadMaterial,
     modelFeature, trmFeature, entityNum, id. Mirrors WriteContactInfo.
[RU] idRestoreGame::ReadContactInfo: восстанавливает contactInfo_t: type через
     int-ссылку, point, normal, dist, contents, material через ReadMaterial,
     modelFeature, trmFeature, entityNum, id. Зеркало WriteContactInfo.
@param contactInfo [EN] Contact info to fill / [RU] Заполняемая информация о контакте
================
*/
void idRestoreGame::ReadContactInfo( contactInfo_t &contactInfo ) {
	// [EN] Restore contact type through int reference. / [RU] Восстановить тип контакта через int-ссылку.
	ReadInt( (int &)contactInfo.type );
	// [EN] Restore contact point. / [RU] Восстановить точку контакта.
	ReadVec3( contactInfo.point );
	// [EN] Restore contact normal. / [RU] Восстановить нормаль контакта.
	ReadVec3( contactInfo.normal );
	// [EN] Restore contact distance. / [RU] Восстановить dist.
	ReadFloat( contactInfo.dist );
	// [EN] Restore contents flags. / [RU] Восстановить contents.
	ReadInt( contactInfo.contents );
	// [EN] Restore contact material. / [RU] Восстановить material.
	ReadMaterial( contactInfo.material );
	// [EN] Restore modelFeature. / [RU] Восстановить modelFeature.
	ReadInt( contactInfo.modelFeature );
	// [EN] Restore trmFeature. / [RU] Восстановить trmFeature.
	ReadInt( contactInfo.trmFeature );
	// [EN] Restore entityNum. / [RU] Восстановить entityNum.
	ReadInt( contactInfo.entityNum );
	// [EN] Restore id. / [RU] Восстановить id.
	ReadInt( contactInfo.id );
}

/*
===================
idRestoreGame::ReadTrace
===================
*/
/*
================
[EN] idRestoreGame::ReadTrace: restores trace_t: fraction, endpos, endAxis and
     contact c. Mirrors WriteTrace.
[RU] idRestoreGame::ReadTrace: восстанавливает trace_t: fraction, endpos,
     endAxis и контакт c. Зеркало WriteTrace.
@param trace [EN] Trace result to fill / [RU] Заполняемый результат трассировки
================
*/
void idRestoreGame::ReadTrace( trace_t &trace ) {
	// [EN] Restore fraction. / [RU] Восстановить fraction.
	ReadFloat( trace.fraction );
	// [EN] Restore endpos. / [RU] Восстановить endpos.
	ReadVec3( trace.endpos );
	// [EN] Restore endAxis. / [RU] Восстановить endAxis.
	ReadMat3( trace.endAxis );
	// [EN] Restore contact c. / [RU] Восстановить контакт c.
	ReadContactInfo( trace.c );
}

/*
 ===================
 idRestoreGame::ReadTraceModel
 ===================
 */
/*
================
[EN] idRestoreGame::ReadTraceModel: restores idTraceModel written by
     WriteTraceModel in exact field/array order: type, numVerts + fixed verts,
     numEdges + fixed edges (v[0]/v[1]/normal), numPolys + fixed polys (normal,
     dist, bounds, numEdges, fixed edges), offset, bounds, isConvex and 3
     padding bytes ("padding win32 native structs" comment translated) read into
     tmp. Used to recreate collision shapes after load.
[RU] idRestoreGame::ReadTraceModel: восстанавливает idTraceModel из
     WriteTraceModel в точном порядке: type, numVerts + фиксированные вершины,
     numEdges + фиксированные рёбра (v[0]/v[1]/normal), numPolys + фиксированные
     полигоны (normal, dist, bounds, numEdges, фиксированные рёбра), offset,
     bounds, isConvex и 3 байта выравнивания (перевод комментария «padding win32
     native structs») в tmp. Пересоздаёт формы столкновений после загрузки.
@param trace [EN] Trace model to fill / [RU] Заполняемая модель трассировки
================
*/
void idRestoreGame::ReadTraceModel( idTraceModel &trace ) {
	// [EN] Local ints: vertex/edge/poly and polygon-edge loops. / [RU] Локальные int: циклы вершин/рёбер/полигонов и рёбер полигона.
	int j, k;

	// [EN] Restore trace model shape type. / [RU] Восстановить тип формы.
	ReadInt( (int&)trace.type );
	// [EN] Restore vertex count. / [RU] Восстановить numVerts.
	ReadInt( trace.numVerts );
	// [EN] Loop over fixed vertex array. / [RU] Цикл по фиксированному массиву вершин.
	for ( j = 0; j < MAX_TRACEMODEL_VERTS; j++ ) {
		// [EN] Restore vertex j. / [RU] Восстановить вершину j.
		ReadVec3( trace.verts[j] );
	}
	// [EN] Restore edge count. / [RU] Восстановить numEdges.
	ReadInt( trace.numEdges );
	// [EN] Loop over fixed edge array (MAX+1). / [RU] Цикл по массиву рёбер (MAX+1).
	for ( j = 0; j < (MAX_TRACEMODEL_EDGES+1); j++ ) {
		// [EN] Restore edge j first vertex index. / [RU] Восстановить v[0] ребра j.
		ReadInt( trace.edges[j].v[0] );
		// [EN] Restore edge j second vertex index. / [RU] Восстановить v[1] ребра j.
		ReadInt( trace.edges[j].v[1] );
		// [EN] Restore edge j normal. / [RU] Восстановить нормаль ребра j.
		ReadVec3( trace.edges[j].normal );
	}
	// [EN] Restore polygon count. / [RU] Восстановить numPolys.
	ReadInt( trace.numPolys );
	// [EN] Loop over fixed polygon array. / [RU] Цикл по массиву полигонов.
	for ( j = 0; j < MAX_TRACEMODEL_POLYS; j++ ) {
		// [EN] Restore polygon j normal. / [RU] Восстановить нормаль полигона j.
		ReadVec3( trace.polys[j].normal );
		// [EN] Restore polygon j dist. / [RU] Восстановить dist полигона j.
		ReadFloat( trace.polys[j].dist );
		// [EN] Restore polygon j bounds. / [RU] Восстановить bounds полигона j.
		ReadBounds( trace.polys[j].bounds );
		// [EN] Restore polygon j edge count. / [RU] Восстановить numEdges полигона j.
		ReadInt( trace.polys[j].numEdges );
		// [EN] Loop over polygon edge slots. / [RU] Цикл по слотам рёбер полигона.
		for ( k = 0; k < MAX_TRACEMODEL_POLYEDGES; k++ ) {
			// [EN] Restore polygon edge index k. / [RU] Восстановить индекс ребра k.
			ReadInt( trace.polys[j].edges[k] );
		}
	}
	// [EN] Restore offset. / [RU] Восстановить offset.
	ReadVec3( trace.offset );
	// [EN] Restore trace model bounds. / [RU] Восстановить bounds.
	ReadBounds( trace.bounds );
	// [EN] Restore isConvex bool. / [RU] Восстановить isConvex.
	ReadBool( trace.isConvex );
	// padding win32 native structs
	// [EN] Existing comment "padding win32 native structs" translated: local 3-byte buffer to consume padding. / [RU] Перевод комментария «padding win32 native structs»: локальный буфер на 3 байта для чтения выравнивания.
	char tmp[3];
	// [EN] Consume 3 padding bytes from save file. / [RU] Прочитать 3 байта выравнивания.
	file->Read( tmp, 3 );
}

/*
=====================
idRestoreGame::ReadClipModel
=====================
*/
/*
================
[EN] idRestoreGame::ReadClipModel: reads clip model presence bool. If true
     allocates new idClipModel and restores its contents via
     clipModel->Restore(this); otherwise sets clipModel=NULL. Mirrors
     WriteClipModel; recreates collision clip geometry/reference for entities.
[RU] idRestoreGame::ReadClipModel: читает bool наличия клип-модели. При true
     создаёт new idClipModel и восстанавливает содержимое через
     clipModel->Restore(this); иначе clipModel=NULL. Зеркало WriteClipModel;
     пересоздаёт геометрию/ссылку клипа столкновений.
@param clipModel [EN] Output clip model pointer / [RU] Выходной указатель клип-модели
================
*/
void idRestoreGame::ReadClipModel( idClipModel *&clipModel ) {
	// [EN] Local bool: whether saved clip model exists. / [RU] Локальный bool: была ли клип-модель в сохранении.
	bool restoreClipModel;

	// [EN] Read clip model presence flag. / [RU] Прочитать флаг наличия.
	ReadBool( restoreClipModel );
	// [EN] Clip model present? / [RU] Клип-модель присутствует?
	if ( restoreClipModel ) {
		// [EN] Allocate new empty clip model. / [RU] Создать новую пустую клип-модель.
		clipModel = new idClipModel();
		// [EN] Restore its trace model/reference data from save. / [RU] Восстановить её данные из сохранения.
		clipModel->Restore( this );
	// [EN] No saved clip model. / [RU] Сохранённой клип-модели нет.
	} else {
		// [EN] Set output clip model to NULL. / [RU] Задать выходной указатель NULL.
		clipModel = NULL;
	}
}

/*
=====================
idRestoreGame::ReadSoundCommands
=====================
*/
/*
================
[EN] idRestoreGame::ReadSoundCommands: stops all currently playing sounds
     (gameSoundWorld->StopAllSounds()), then reads saved sound state/commands
     from file via gameSoundWorld->ReadFromSaveGame(file). Prevents old
     level/menu sounds leaking into restored game; sound queues resume.
[RU] idRestoreGame::ReadSoundCommands: останавливает все играющие звуки
     (gameSoundWorld->StopAllSounds()), затем читает сохранённое состояние/
     команды звука через gameSoundWorld->ReadFromSaveGame(file). Не даёт старым
     звукам уровня/меню остаться после загрузки; очередь звуков продолжается.
================
*/
void idRestoreGame::ReadSoundCommands( void ) {
	// [EN] Stop all active sounds before restoring. / [RU] Остановить все активные звуки перед восстановлением.
	gameSoundWorld->StopAllSounds();
	// [EN] Read saved sound state from save file. / [RU] Прочитать состояние звука из файла.
	gameSoundWorld->ReadFromSaveGame( file );
}

/*
=====================
idRestoreGame::ReadBuildNumber
=====================
*/
/*
================
[EN] idRestoreGame::ReadBuildNumber: reads saved build number integer into
     buildNumber field from save file. Used later by GetBuildNumber and
     compatibility branches in Restore methods.
[RU] idRestoreGame::ReadBuildNumber: читает целое buildNumber из файла
     сохранения в поле buildNumber. Используется GetBuildNumber и ветвлениями
     совместимости в Restore.
================
*/
void idRestoreGame::ReadBuildNumber( void ) {
	// [EN] Read build number integer from save file. / [RU] Прочитать номер сборки из файла.
	file->ReadInt( buildNumber );
}

/*
=====================
idRestoreGame::GetBuildNumber
=====================
*/
/*
================
[EN] idRestoreGame::GetBuildNumber: returns buildNumber read from save file;
     class Restore methods query it to handle old save formats safely.
[RU] idRestoreGame::GetBuildNumber: возвращает buildNumber, прочитанный из
     сохранения; методы Restore классов используют его для совместимости старых
     форматов.
@return [EN] Build number stored in save / [RU] Номер сборки из сохранения
================
*/
int idRestoreGame::GetBuildNumber( void ) {
	// [EN] Return stored build number. / [RU] Вернуть сохранённый номер сборки.
	return buildNumber;
}
