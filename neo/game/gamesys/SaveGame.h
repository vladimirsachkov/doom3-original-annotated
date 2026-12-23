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

// [EN] Include guard: this header is included only once per translation unit.
// [RU] Защита от повторного включения: заголовок подключается один раз на единицу трансляции.
#ifndef __SAVEGAME_H__
#define __SAVEGAME_H__

// [EN] Save game helper classes: idSaveGame serializes the game state to a file, idRestoreGame reads it back.
// [RU] Вспомогательные классы сохранений: idSaveGame пишет состояние игры в файл, idRestoreGame читает его обратно.
/*

Save game related helper classes.

*/

// [EN] INITIAL_RELEASE_BUILD_NUMBER: build number of the first release; save files from older builds are rejected.
// [RU] INITIAL_RELEASE_BUILD_NUMBER: номер сборки первого релиза; сохранения более старых сборок отвергаются.
const int INITIAL_RELEASE_BUILD_NUMBER = 1262;

// [EN] idSaveGame: writer side of the save system. Each game class implements Save(idSaveGame *savefile) and calls the Write* helpers below.
// [RU] idSaveGame: «пишущая» половина системы сохранений. Каждый игровой класс реализует Save(idSaveGame *savefile) и вызывает методы Write* ниже.
class idSaveGame {
public:
// [EN] Constructor: stores the already opened save file.
// [RU] Конструктор: запоминает уже открытый файл сохранения.
// @param savefile [EN] open file to write the save into / [RU] открытый файл, в который пишется сохранение
							idSaveGame( idFile *savefile );
// [EN] Destructor: frees resources owned by the writer (does not close the file).
// [RU] Деструктор: освобождает ресурсы писателя (файл не закрывает).
							~idSaveGame();

// [EN] Close: finishes writing and closes the save file.
// [RU] Close: завершает запись и закрывает файл сохранения.
	void					Close( void );

// [EN] AddObject: registers an object so that its references can be written later.
// [RU] AddObject: регистрирует объект, чтобы позже можно было записывать ссылки на него.
// @param obj [EN] object to register / [RU] регистрируемый объект
	void					AddObject( const idClass *obj );
// [EN] WriteObjectList: writes the list of registered objects (called once, near the end of the save).
// [RU] WriteObjectList: записывает список зарегистрированных объектов (вызывается один раз ближе к концу сохранения).
	void					WriteObjectList( void );

// [EN] Write: writes a raw block of memory.
// [RU] Write: записывает сырой блок памяти.
// @param buffer [EN] pointer to the data / [RU] указатель на данные
// @param len [EN] number of bytes / [RU] число байт
	void					Write( const void *buffer, int len );
// [EN] WriteInt: writes one integer.
// [RU] WriteInt: записывает одно целое число.
// @param value [EN] integer to write / [RU] записываемое целое
	void					WriteInt( const int value );
// [EN] WriteJoint: writes a joint handle (index of a joint in a skeletal model).
// [RU] WriteJoint: записывает дескриптор сустава (индекс сустава в скелетной модели).
// @param value [EN] joint handle / [RU] дескриптор сустава
	void					WriteJoint( const jointHandle_t value );
// [EN] WriteShort: writes a 16-bit integer.
// [RU] WriteShort: записывает 16-битное целое.
// @param value [EN] short to write / [RU] записываемое short-значение
	void					WriteShort( const short value );
// [EN] WriteByte: writes one byte.
// [RU] WriteByte: записывает один байт.
// @param value [EN] byte to write / [RU] записываемый байт
	void					WriteByte( const byte value );
// [EN] WriteSignedChar: writes one signed byte.
// [RU] WriteSignedChar: записывает один знаковый байт.
// @param value [EN] signed char to write / [RU] записываемый signed char
	void					WriteSignedChar( const signed char value );
// [EN] WriteFloat: writes one float.
// [RU] WriteFloat: записывает одно число с плавающей точкой.
// @param value [EN] float to write / [RU] записываемое float-значение
	void					WriteFloat( const float value );
// [EN] WriteBool: writes one boolean.
// [RU] WriteBool: записывает одно логическое значение.
// @param value [EN] bool to write / [RU] записываемое bool-значение
	void					WriteBool( const bool value );
// [EN] WriteString: writes a null-terminated string.
// [RU] WriteString: записывает строку, завершённую нулём.
// @param string [EN] C string to write / [RU] C-строка для записи
	void					WriteString( const char *string );
// [EN] WriteVec2: writes a 2D vector.
// [RU] WriteVec2: записывает двумерный вектор.
// @param vec [EN] idVec2 to write / [RU] idVec2 для записи
	void					WriteVec2( const idVec2 &vec );
// [EN] WriteVec3: writes a 3D vector.
// [RU] WriteVec3: записывает трёхмерный вектор.
// @param vec [EN] idVec3 to write / [RU] idVec3 для записи
	void					WriteVec3( const idVec3 &vec );
// [EN] WriteVec4: writes a 4D vector.
// [RU] WriteVec4: записывает четырёхмерный вектор.
// @param vec [EN] idVec4 to write / [RU] idVec4 для записи
	void					WriteVec4( const idVec4 &vec );
// [EN] WriteVec6: writes a 6D vector (pluecker/plane coordinates).
// [RU] WriteVec6: записывает шестимерный вектор (координаты Плюккера/плоскости).
// @param vec [EN] idVec6 to write / [RU] idVec6 для записи
	void					WriteVec6( const idVec6 &vec );
// [EN] WriteWinding: writes a winding (convex polygon as a list of points).
// [RU] WriteWinding: записывает winding (выпуклый полигон как список точек).
// @param winding [EN] winding to write / [RU] winding для записи
	void					WriteWinding( const idWinding &winding );
// [EN] WriteBounds: writes an axis-aligned bounding box.
// [RU] WriteBounds: записывает осевую ограничивающую рамку.
// @param bounds [EN] bounds to write / [RU] рамка для записи
	void					WriteBounds( const idBounds &bounds );
// [EN] WriteMat3: writes a 3x3 matrix.
// [RU] WriteMat3: записывает матрицу 3x3.
// @param mat [EN] matrix to write / [RU] матрица для записи
	void					WriteMat3( const idMat3 &mat );
// [EN] WriteAngles: writes Euler angles (pitch, yaw, roll).
// [RU] WriteAngles: записывает углы Эйлера (pitch, yaw, roll).
// @param angles [EN] angles to write / [RU] углы для записи
	void					WriteAngles( const idAngles &angles );
// [EN] WriteObject: writes a reference to an object created with AddObject.
// [RU] WriteObject: записывает ссылку на объект, зарегистрированный через AddObject.
// @param obj [EN] object pointer; may be NULL / [RU] указатель на объект; может быть NULL
	void					WriteObject( const idClass *obj );
// [EN] WriteStaticObject: writes a reference to a static object (not tracked in the object list).
// [RU] WriteStaticObject: записывает ссылку на статический объект (не входящий в список объектов).
// @param obj [EN] object to write / [RU] записываемый объект
	void					WriteStaticObject( const idClass &obj );
// [EN] WriteDict: writes a key/value dictionary.
// [RU] WriteDict: записывает словарь ключ/значение.
// @param dict [EN] dictionary; may be NULL / [RU] словарь; может быть NULL
	void					WriteDict( const idDict *dict );
// [EN] WriteMaterial: writes a material declaration reference.
// [RU] WriteMaterial: записывает ссылку на объявление материала.
// @param material [EN] material; may be NULL / [RU] материал; может быть NULL
	void					WriteMaterial( const idMaterial *material );
// [EN] WriteSkin: writes a skin declaration reference.
// [RU] WriteSkin: записывает ссылку на объявление скина.
// @param skin [EN] skin; may be NULL / [RU] скин; может быть NULL
	void					WriteSkin( const idDeclSkin *skin );
// [EN] WriteParticle: writes a particle declaration reference.
// [RU] WriteParticle: записывает ссылку на объявление системы частиц.
// @param particle [EN] particle system; may be NULL / [RU] система частиц; может быть NULL
	void					WriteParticle( const idDeclParticle *particle );
// [EN] WriteFX: writes an FX declaration reference.
// [RU] WriteFX: записывает ссылку на объявление FX.
// @param fx [EN] FX declaration; may be NULL / [RU] объявление FX; может быть NULL
	void					WriteFX( const idDeclFX *fx );
// [EN] WriteSoundShader: writes a sound shader reference.
// [RU] WriteSoundShader: записывает ссылку на звуковой шейдер.
// @param shader [EN] sound shader; may be NULL / [RU] звуковой шейдер; может быть NULL
	void					WriteSoundShader( const idSoundShader *shader );
// [EN] WriteModelDef: writes a model definition reference.
// [RU] WriteModelDef: записывает ссылку на определение модели.
// @param modelDef [EN] model definition; may be NULL / [RU] определение модели; может быть NULL
	void					WriteModelDef( const class idDeclModelDef *modelDef );
// [EN] WriteModel: writes a render model reference.
// [RU] WriteModel: записывает ссылку на модель рендера.
// @param model [EN] render model; may be NULL / [RU] модель рендера; может быть NULL
	void					WriteModel( const idRenderModel *model );
// [EN] WriteUserInterface: writes a GUI/user interface.
// [RU] WriteUserInterface: записывает GUI (пользовательский интерфейс).
// @param ui [EN] user interface; may be NULL / [RU] интерфейс; может быть NULL
// @param unique [EN] true to write the full state even if the GUI is shared / [RU] true — писать полное состояние, даже если GUI общий
	void					WriteUserInterface( const idUserInterface *ui, bool unique );
// [EN] WriteRenderEntity: writes a render entity (visible object in the render world).
// [RU] WriteRenderEntity: записывает render entity (видимый объект в мире рендера).
// @param renderEntity [EN] render entity to write / [RU] render entity для записи
	void					WriteRenderEntity( const renderEntity_t &renderEntity );
// [EN] WriteRenderLight: writes a render light.
// [RU] WriteRenderLight: записывает источник света рендера.
// @param renderLight [EN] render light to write / [RU] свет рендера для записи
	void					WriteRenderLight( const renderLight_t &renderLight );
// [EN] WriteRefSound: writes a reference sound (sound attached to an entity).
// [RU] WriteRefSound: записывает ссылку на звук (звук, привязанный к сущности).
// @param refSound [EN] reference sound to write / [RU] звук для записи
	void					WriteRefSound( const refSound_t &refSound );
// [EN] WriteRenderView: writes a render view (camera parameters).
// [RU] WriteRenderView: записывает вид рендера (параметры камеры).
// @param view [EN] render view to write / [RU] вид рендера для записи
	void					WriteRenderView( const renderView_t &view );
// [EN] WriteUsercmd: writes a user command (one client input sample).
// [RU] WriteUsercmd: записывает пользовательскую команду (один сэмпл ввода клиента).
// @param usercmd [EN] user command to write / [RU] команда пользователя для записи
	void					WriteUsercmd( const usercmd_t &usercmd );
// [EN] WriteContactInfo: writes contact information (collision contact point).
// [RU] WriteContactInfo: записывает информацию о контакте (точка столкновения).
// @param contactInfo [EN] contact info to write / [RU] информация о контакте для записи
	void					WriteContactInfo( const contactInfo_t &contactInfo );
// [EN] WriteTrace: writes a trace result.
// [RU] WriteTrace: записывает результат трассировки.
// @param trace [EN] trace result to write / [RU] результат трассировки для записи
	void					WriteTrace( const trace_t &trace );
// [EN] WriteTraceModel: writes a trace model (collision shape).
// [RU] WriteTraceModel: записывает модель трассировки (форму столкновений).
// @param trace [EN] trace model to write / [RU] модель трассировки для записи
	void					WriteTraceModel( const idTraceModel &trace );
// [EN] WriteClipModel: writes a clip model reference.
// [RU] WriteClipModel: записывает ссылку на clip-модель.
// @param clipModel [EN] clip model; may be NULL / [RU] clip-модель; может быть NULL
	void					WriteClipModel( const class idClipModel *clipModel );
// [EN] WriteSoundCommands: writes the pending sound commands (they are queued, not played immediately).
// [RU] WriteSoundCommands: записывает отложенные звуковые команды (они ставятся в очередь, а не играют сразу).
	void					WriteSoundCommands( void );

// [EN] WriteBuildNumber: writes the engine build number into the save, so that incompatible saves are rejected.
// [RU] WriteBuildNumber: записывает номер сборки движка в сохранение, чтобы несовместимые сохранения отвергались.
// @param value [EN] build number / [RU] номер сборки
	void					WriteBuildNumber( const int value );

// [EN] private: implementation details of the writer.
// [RU] private: внутренние детали писателя.
private:
// [EN] file: the save file all data is written to.
// [RU] file: файл сохранения, в который пишутся все данные.
	idFile *				file;

// [EN] objects: objects registered with AddObject, in registration order; their indices are written instead of pointers.
// [RU] objects: объекты, зарегистрированные через AddObject, в порядке регистрации; вместо указателей пишутся их индексы.
	idList<const idClass *>	objects;

// [EN] CallSave_r: recursively calls Save() on an object and on all objects referenced by it.
// [RU] CallSave_r: рекурсивно вызывает Save() у объекта и у всех объектов, на которые он ссылается.
// @param cls [EN] type info of the object / [RU] информация о типе объекта
// @param obj [EN] object to save / [RU] сохраняемый объект
	void					CallSave_r( const idTypeInfo *cls, const idClass *obj );
};

// [EN] idRestoreGame: reader side of the save system. Each game class implements Restore(idRestoreGame *savefile) and calls the Read* helpers below.
// [RU] idRestoreGame: «читающая» половина системы сохранений. Каждый игровой класс реализует Restore(idRestoreGame *savefile) и вызывает методы Read* ниже.
class idRestoreGame {
public:
// [EN] Constructor: stores the already opened save file and reads the build number.
// [RU] Конструктор: запоминает уже открытый файл сохранения и читает номер сборки.
// @param savefile [EN] open save file to read from / [RU] открытый файл сохранения для чтения
							idRestoreGame( idFile *savefile );
// [EN] Destructor: frees resources owned by the reader.
// [RU] Деструктор: освобождает ресурсы читателя.
							~idRestoreGame();

// [EN] CreateObjects: creates all saved objects (instances) before their data is restored.
// [RU] CreateObjects: создаёт все сохранённые объекты (экземпляры) до восстановления их данных.
	void					CreateObjects( void );
// [EN] RestoreObjects: restores the data of all created objects.
// [RU] RestoreObjects: восстанавливает данные всех созданных объектов.
	void					RestoreObjects( void );
// [EN] DeleteObjects: deletes the objects created by CreateObjects.
// [RU] DeleteObjects: удаляет объекты, созданные CreateObjects.
	void					DeleteObjects( void );

// [EN] Error: reports a fatal error while reading a save (bad file, wrong version, ...).
// [RU] Error: сообщает о фатальной ошибке чтения сохранения (битый файл, неверная версия, ...).
// @param fmt [EN] printf-style format string / [RU] строка формата в стиле printf
// @param ... [EN] format arguments / [RU] аргументы формата
	void					Error( const char *fmt, ... ) id_attribute((format(printf,2,3)));

// [EN] Read: reads a raw block of memory.
// [RU] Read: читает сырой блок памяти.
// @param buffer [EN] destination buffer / [RU] буфер-приёмник
// @param len [EN] number of bytes / [RU] число байт
	void					Read( void *buffer, int len );
// [EN] ReadInt: reads an integer written by the matching Write method.
// [RU] ReadInt: читает целое число, записанное парным методом Write.
// @param value [EN] receives the value / [RU] сюда читается значение
	void					ReadInt( int &value );
// [EN] ReadJoint: reads a joint handle written by the matching Write method.
// [RU] ReadJoint: читает дескриптор сустава, записанное парным методом Write.
// @param value [EN] receives the value / [RU] сюда читается значение
	void					ReadJoint( jointHandle_t &value );
// [EN] ReadShort: reads a 16-bit integer written by the matching Write method.
// [RU] ReadShort: читает 16-битное целое, записанное парным методом Write.
// @param value [EN] receives the value / [RU] сюда читается значение
	void					ReadShort( short &value );
// [EN] ReadByte: reads one byte written by the matching Write method.
// [RU] ReadByte: читает один байт, записанное парным методом Write.
// @param value [EN] receives the value / [RU] сюда читается значение
	void					ReadByte( byte &value );
// [EN] ReadSignedChar: reads one signed byte written by the matching Write method.
// [RU] ReadSignedChar: читает один знаковый байт, записанное парным методом Write.
// @param value [EN] receives the value / [RU] сюда читается значение
	void					ReadSignedChar( signed char &value );
// [EN] ReadFloat: reads a float written by the matching Write method.
// [RU] ReadFloat: читает число с плавающей точкой, записанное парным методом Write.
// @param value [EN] receives the value / [RU] сюда читается значение
	void					ReadFloat( float &value );
// [EN] ReadBool: reads a boolean written by the matching Write method.
// [RU] ReadBool: читает логическое значение, записанное парным методом Write.
// @param value [EN] receives the value / [RU] сюда читается значение
	void					ReadBool( bool &value );
// [EN] ReadString: reads a string written by the matching Write method.
// [RU] ReadString: читает строку, записанное парным методом Write.
// @param value [EN] receives the value / [RU] сюда читается значение
	void					ReadString( idStr &string );
// [EN] ReadVec2: reads a 2D vector.
// [RU] ReadVec2: читает двумерный вектор.
// @param vec [EN] receives the vector / [RU] сюда читается вектор
	void					ReadVec2( idVec2 &vec );
// [EN] ReadVec3: reads a 3D vector.
// [RU] ReadVec3: читает трёхмерный вектор.
// @param vec [EN] receives the vector / [RU] сюда читается вектор
	void					ReadVec3( idVec3 &vec );
// [EN] ReadVec4: reads a 4D vector.
// [RU] ReadVec4: читает четырёхмерный вектор.
// @param vec [EN] receives the vector / [RU] сюда читается вектор
	void					ReadVec4( idVec4 &vec );
// [EN] ReadVec6: reads a 6D vector.
// [RU] ReadVec6: читает шестимерный вектор.
// @param vec [EN] receives the vector / [RU] сюда читается вектор
	void					ReadVec6( idVec6 &vec );
// [EN] ReadWinding: reads a winding (convex polygon).
// [RU] ReadWinding: читает winding (выпуклый полигон).
// @param winding [EN] receives the winding / [RU] сюда читается winding
	void					ReadWinding( idWinding &winding );
// [EN] ReadBounds: reads a bounding box.
// [RU] ReadBounds: читает ограничивающую рамку.
// @param bounds [EN] receives the bounds / [RU] сюда читается рамка
	void					ReadBounds( idBounds &bounds );
// [EN] ReadMat3: reads a 3x3 matrix.
// [RU] ReadMat3: читает матрицу 3x3.
// @param mat [EN] receives the matrix / [RU] сюда читается матрица
	void					ReadMat3( idMat3 &mat );
// [EN] ReadAngles: reads Euler angles.
// [RU] ReadAngles: читает углы Эйлера.
// @param angles [EN] receives the angles / [RU] сюда читаются углы
	void					ReadAngles( idAngles &angles );
// [EN] ReadObject: reads a reference to an object and resolves it to a pointer.
// [RU] ReadObject: читает ссылку на объект и превращает её в указатель.
// @param obj [EN] receives the object pointer / [RU] сюда читается указатель на объект
	void					ReadObject( idClass *&obj );
// [EN] ReadStaticObject: reads a reference to a static object.
// [RU] ReadStaticObject: читает ссылку на статический объект.
// @param obj [EN] object to fill with the restored data / [RU] объект, в который восстанавливаются данные
	void					ReadStaticObject( idClass &obj );
// [EN] ReadDict: reads a key/value dictionary.
// [RU] ReadDict: читает словарь ключ/значение.
// @param dict [EN] dictionary to fill / [RU] словарь для заполнения
	void					ReadDict( idDict *dict );
// [EN] ReadMaterial: reads a material declaration.
// [RU] ReadMaterial: читает объявление материала.
// @param material [EN] receives the reference / [RU] сюда читается ссылка
	void					ReadMaterial( const idMaterial *&material );
// [EN] ReadSkin: reads a skin declaration.
// [RU] ReadSkin: читает объявление скина.
// @param skin [EN] receives the reference / [RU] сюда читается ссылка
	void					ReadSkin( const idDeclSkin *&skin );
// [EN] ReadParticle: reads a particle declaration.
// [RU] ReadParticle: читает объявление системы частиц.
// @param particle [EN] receives the reference / [RU] сюда читается ссылка
	void					ReadParticle( const idDeclParticle *&particle );
// [EN] ReadFX: reads an FX declaration.
// [RU] ReadFX: читает объявление FX.
// @param fx [EN] receives the reference / [RU] сюда читается ссылка
	void					ReadFX( const idDeclFX *&fx );
// [EN] ReadSoundShader: reads a sound shader.
// [RU] ReadSoundShader: читает звуковой шейдер.
// @param shader [EN] receives the reference / [RU] сюда читается ссылка
	void					ReadSoundShader( const idSoundShader *&shader );
// [EN] ReadModelDef: reads a model definition.
// [RU] ReadModelDef: читает определение модели.
// @param modelDef [EN] receives the reference / [RU] сюда читается ссылка
	void					ReadModelDef( const idDeclModelDef *&modelDef );
// [EN] ReadModel: reads a render model reference.
// [RU] ReadModel: читает ссылку на модель рендера.
// @param model [EN] receives the model pointer / [RU] сюда читается указатель на модель
	void					ReadModel( idRenderModel *&model );
// [EN] ReadUserInterface: reads a GUI/user interface.
// [RU] ReadUserInterface: читает GUI (пользовательский интерфейс).
// @param ui [EN] receives the interface pointer / [RU] сюда читается указатель на интерфейс
	void					ReadUserInterface( idUserInterface *&ui );
// [EN] ReadRenderEntity: reads a render entity.
// [RU] ReadRenderEntity: читает render entity.
// @param renderEntity [EN] receives the restored render entity / [RU] сюда восстанавливается render entity
	void					ReadRenderEntity( renderEntity_t &renderEntity );
// [EN] ReadRenderLight: reads a render light.
// [RU] ReadRenderLight: читает источник света рендера.
// @param renderLight [EN] receives the restored render light / [RU] сюда восстанавливается свет рендера
	void					ReadRenderLight( renderLight_t &renderLight );
// [EN] ReadRefSound: reads a reference sound.
// [RU] ReadRefSound: читает звук, привязанный к сущности.
// @param refSound [EN] receives the restored sound / [RU] сюда восстанавливается звук
	void					ReadRefSound( refSound_t &refSound );
// [EN] ReadRenderView: reads a render view (camera parameters).
// [RU] ReadRenderView: читает вид рендера (параметры камеры).
// @param view [EN] receives the restored view / [RU] сюда восстанавливается вид
	void					ReadRenderView( renderView_t &view );
// [EN] ReadUsercmd: reads a user command.
// [RU] ReadUsercmd: читает пользовательскую команду.
// @param usercmd [EN] receives the restored command / [RU] сюда восстанавливается команда
	void					ReadUsercmd( usercmd_t &usercmd );
// [EN] ReadContactInfo: reads contact information.
// [RU] ReadContactInfo: читает информацию о контакте.
// @param contactInfo [EN] receives the restored contact info / [RU] сюда восстанавливается информация о контакте
	void					ReadContactInfo( contactInfo_t &contactInfo );
// [EN] ReadTrace: reads a trace result.
// [RU] ReadTrace: читает результат трассировки.
// @param trace [EN] receives the restored trace / [RU] сюда восстанавливается трассировка
	void					ReadTrace( trace_t &trace );
// [EN] ReadTraceModel: reads a trace model (collision shape).
// [RU] ReadTraceModel: читает модель трассировки (форму столкновений).
// @param trace [EN] receives the restored trace model / [RU] сюда восстанавливается модель трассировки
	void					ReadTraceModel( idTraceModel &trace );
// [EN] ReadClipModel: reads a clip model reference.
// [RU] ReadClipModel: читает ссылку на clip-модель.
// @param clipModel [EN] receives the clip model pointer / [RU] сюда читается указатель на clip-модель
	void					ReadClipModel( idClipModel *&clipModel );
// [EN] ReadSoundCommands: reads and re-issues the queued sound commands.
// [RU] ReadSoundCommands: читает и заново ставит в очередь отложенные звуковые команды.
	void					ReadSoundCommands( void );

// [EN] ReadBuildNumber: reads the engine build number from the save and checks compatibility.
// [RU] ReadBuildNumber: читает номер сборки движка из сохранения и проверяет совместимость.
	void					ReadBuildNumber( void );

// [EN] Existing comment kept as is: GetBuildNumber is used inside Restore methods to adapt data to the build that wrote the save.
// [RU] Существующий комментарий сохранён: GetBuildNumber используется внутри методов Restore, чтобы учесть сборку, записавшую сохранение.
	//						Used to retrieve the saved game buildNumber from within class Restore methods
// [EN] GetBuildNumber: returns the build number stored in the save file.
// [RU] GetBuildNumber: возвращает номер сборки, записанный в файле сохранения.
// @return [EN] build number of the save / [RU] номер сборки сохранения
	int						GetBuildNumber( void );

// [EN] private: implementation details of the reader.
// [RU] private: внутренние детали читателя.
private:
// [EN] buildNumber: build number read from the save file.
// [RU] buildNumber: номер сборки, прочитанный из файла сохранения.
	int						buildNumber;

// [EN] file: the save file all data is read from.
// [RU] file: файл сохранения, из которого читаются данные.
	idFile *				file;

// [EN] objects: all objects created for this save, in file order.
// [RU] objects: все объекты, созданные для этого сохранения, в порядке файла.
	idList<idClass *>		objects;

// [EN] CallRestore_r: recursively calls Restore() on an object and on all objects it references.
// [RU] CallRestore_r: рекурсивно вызывает Restore() у объекта и у всех объектов, на которые он ссылается.
// @param cls [EN] type info of the object / [RU] информация о типе объекта
// @param obj [EN] object to restore / [RU] восстанавливаемый объект
	void					CallRestore_r( const idTypeInfo *cls, idClass *obj );
};

// [EN] End of the include guard.
// [RU] Конец защиты от повторного включения.
#endif /* !__SAVEGAME_H__*/
