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

	[EN] File overview: implementation of idPhysics_Actor. The class is the
	common base for the player physics (idPhysics_Player) and monster physics
	(idPhysics_Monster). It owns a single gravity-aligned clip model and
	implements the generic idPhysics queries (mass, contents, bounds, traces)
	on top of gameLocal.clip — the global collision system. A "clip model" is
	a simple convex shape placed in the collision world; a "trace" sweeps such
	a shape through the world and reports what it hits.

	[RU] Обзор файла: реализация idPhysics_Actor. Класс — общая база физики
	игрока (idPhysics_Player) и физики монстров (idPhysics_Monster). Владеет
	одной выровненной по гравитации clip model и реализует общие запросы
	интерфейса idPhysics (масса, содержимое, границы, трассировки) поверх
	gameLocal.clip — глобальной системы коллизий. «Clip model» — простая
	выпуклая форма, размещённая в мире коллизий; «трассировка» (trace)
	протягивает такую форму через мир и сообщает, обо что она ударилась.

===============================================================================
*/
#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

// [EN] Registers idPhysics_Actor as a subclass of idPhysics_Base in the Doom 3
//      class system (reflection/savegame type information).
// [RU] Регистрирует idPhysics_Actor как подкласс idPhysics_Base в системе
//      классов Doom 3 (рефлексия/типовая информация для сохранений).
CLASS_DECLARATION( idPhysics_Base, idPhysics_Actor )
END_CLASS

/*
====================
[EN] idPhysics_Actor: constructor. Starts with no clip model (NULL) but
     already builds clipModelAxis for the current gravity direction; sets the
     default mass to 100 (invMass = 1/100) and clears master/ground state.
[RU] idPhysics_Actor: конструктор. Начинает без clip model (NULL), но сразу
     строит clipModelAxis под текущее направление гравитации; задаёт массу по
     умолчанию 100 (invMass = 1/100) и очищает состояние мастера и земли.
====================
*/
/*
================
idPhysics_Actor::idPhysics_Actor
================
*/
idPhysics_Actor::idPhysics_Actor( void ) {
	clipModel = NULL;
	SetClipModelAxis();
	mass = 100.0f;
	invMass = 1.0f / mass;
	masterEntity = NULL;
	masterYaw = 0.0f;
	masterDeltaYaw = 0.0f;
	groundEntityPtr = NULL;
}

/*
====================
[EN] ~idPhysics_Actor: destructor. Deletes the owned clip model (if any) and
     clears the pointer. The rest of the state is plain values.
[RU] ~idPhysics_Actor: деструктор. Удаляет принадлежащую объекту clip model
     (если она есть) и обнуляет указатель. Остальное состояние — простые
     значения.
====================
*/
/*
================
idPhysics_Actor::~idPhysics_Actor
================
*/
idPhysics_Actor::~idPhysics_Actor( void ) {
	if ( clipModel ) {
		delete clipModel;
		clipModel = NULL;
	}
}

/*
====================
[EN] Save: writes the actor physics state to a savegame in a fixed order:
     clip model (via the savegame collision helper), clipModelAxis, mass,
     invMass, master entity, masterYaw, masterDeltaYaw and the safe ground
     entity pointer.
[RU] Save: записывает состояние физики актёра в сохранение в фиксированном
     порядке: clip model (через помощник сохранений для коллизий),
     clipModelAxis, mass, invMass, сущность-мастер, masterYaw, masterDeltaYaw
     и безопасный указатель на сущность под ногами.
@param savefile [EN] Savegame writer owned by the engine.
                [RU] Объект записи сохранения, принадлежит движку.
====================
*/
/*
================
idPhysics_Actor::Save
================
*/
void idPhysics_Actor::Save( idSaveGame *savefile ) const {

	savefile->WriteClipModel( clipModel );
	savefile->WriteMat3( clipModelAxis );

	savefile->WriteFloat( mass );
	savefile->WriteFloat( invMass );

	savefile->WriteObject( masterEntity );
	savefile->WriteFloat( masterYaw );
	savefile->WriteFloat( masterDeltaYaw );

	groundEntityPtr.Save( savefile );
}

/*
====================
[EN] Restore: reads the fields written by Save() back from a savegame in the
     same order. masterEntity is cast to idClass* for the generic object
     reader; groundEntityPtr restores the safe entity reference.
[RU] Restore: читает поля, записанные Save(), из сохранения в том же порядке.
     masterEntity приводится к idClass* для обобщённого читателя объектов;
     groundEntityPtr восстанавливает безопасную ссылку на сущность.
@param savefile [EN] Savegame reader owned by the engine.
                [RU] Объект чтения сохранения, принадлежит движку.
====================
*/
/*
================
idPhysics_Actor::Restore
================
*/
void idPhysics_Actor::Restore( idRestoreGame *savefile ) {

	savefile->ReadClipModel( clipModel );
	savefile->ReadMat3( clipModelAxis );

	savefile->ReadFloat( mass );
	savefile->ReadFloat( invMass );

	savefile->ReadObject( reinterpret_cast<idClass *&>( masterEntity ) );
	savefile->ReadFloat( masterYaw );
	savefile->ReadFloat( masterDeltaYaw );

	groundEntityPtr.Restore( savefile );
}

/*
====================
[EN] SetClipModelAxis: computes clipModelAxis from the inherited gravityNormal
     (unit vector pointing in the gravity direction).
     - Normal gravity straight down (gravityNormal[2] == -1) or zero gravity:
       use the identity matrix (local axes = world axes).
     - Any other gravity direction: local Z is set opposite to gravity (up);
       NormalVectors() produces two perpendicular tangent vectors for X and Y;
       the original code negates Y afterwards to keep its expected orientation.
     Finally, if a clip model exists, it is relinked at its current origin
     with the new axis so collision queries use the upright box.
[RU] SetClipModelAxis: вычисляет clipModelAxis из унаследованного gravityNormal
     (единичный вектор в направлении гравитации).
     - Обычная гравитация строго вниз (gravityNormal[2] == -1) или нулевая
       гравитация: используется единичная матрица (локальные оси = мировые).
     - Любое другое направление гравитации: локальная Z ставится против
       гравитации (вверх); NormalVectors() даёт два перпендикулярных касательных
       вектора для X и Y; затем оригинал инвертирует Y, чтобы сохранить нужную
       ему ориентацию.
     В конце, если clip model существует, она перепривязывается в своей
     текущей позиции с новой осью, чтобы столкновения считались по вертикальному
     боксу.
====================
*/
/*
================
idPhysics_Actor::SetClipModelAxis
================
*/
void idPhysics_Actor::SetClipModelAxis( void ) {
	// [EN] Original comment above, translated: align the clip model to the
	//      gravity direction (identity for straight-down or zero gravity).
	// [RU] Перевод комментария выше: выровнять clip model по направлению
	//      гравитации (единичная матрица для строго вертикальной или нулевой
	//      гравитации).
	// align clip model to gravity direction
	if ( ( gravityNormal[2] == -1.0f ) || ( gravityNormal == vec3_zero ) ) {
		clipModelAxis.Identity();
	}
	else {
		clipModelAxis[2] = -gravityNormal;
		clipModelAxis[2].NormalVectors( clipModelAxis[0], clipModelAxis[1] );
		clipModelAxis[1] = -clipModelAxis[1];
	}

	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, clipModel->GetOrigin(), clipModelAxis );
	}
}

/*
====================
[EN] GetGravityAxis: returns clipModelAxis, the gravity-aligned basis (local Z
     points up), computed by SetClipModelAxis(). This is the orientation used
     for movement/collision math, not gravityVector itself.
[RU] GetGravityAxis: возвращает clipModelAxis — базис, выровненный по
     гравитации (локальная Z смотрит вверх), вычисленный SetClipModelAxis().
     Это ориентация для расчётов движения/столкновений, а не сам gravityVector.
@return [EN] Const reference to clipModelAxis. [RU] Const-ссылка на clipModelAxis.
====================
*/
/*
================
idPhysics_Actor::GetGravityAxis
================
*/
const idMat3 &idPhysics_Actor::GetGravityAxis( void ) const {
	return clipModelAxis;
}

/*
====================
[EN] GetMasterDeltaYaw: returns masterDeltaYaw — how much the master's yaw
     changed during the last physics evaluation, in degrees.
[RU] GetMasterDeltaYaw: возвращает masterDeltaYaw — на сколько изменился yaw
     мастера за последний пересчёт физики, в градусах.
@return [EN] Yaw delta in degrees. [RU] Разница yaw в градусах.
====================
*/
/*
================
idPhysics_Actor::GetMasterDeltaYaw
================
*/
float idPhysics_Actor::GetMasterDeltaYaw( void ) const {
	return masterDeltaYaw;
}

/*
====================
[EN] GetGroundEntity: returns the entity stored in groundEntityPtr (under the
     actor's feet from the last ground check), or NULL if none or removed.
[RU] GetGroundEntity: возвращает сущность из groundEntityPtr (под ногами актёра
     по последней проверке земли) или NULL, если её нет либо она удалена.
@return [EN] Ground entity pointer or NULL. [RU] Указатель на сущность под ногами или NULL.
====================
*/
/*
================
idPhysics_Actor::GetGroundEntity
================
*/
idEntity *idPhysics_Actor::GetGroundEntity( void ) const {
	return groundEntityPtr.GetEntity();
}

/*
====================
[EN] SetClipModel: installs the actor's single collision model and links it
     into the collision world.
     - Asserts that an owning entity (self) and a non-NULL trace model exist
       and that density > 0.
     - If an old model is stored, it differs from the new one and freeOld is
       true, the old model is deleted.
     - Stores the new model and links it at the model's own origin with
       clipModelAxis (gravity-aligned). The id argument is ignored and density
       is not stored (mass is separate, see SetMass).
[RU] SetClipModel: устанавливает единственную модель столкновений актёра и
     привязывает её к миру коллизий.
     - Проверяет assert'ами наличие владеющей сущности (self), ненулевой trace
       model и density > 0.
     - Если сохранена старая модель, она отличается от новой и freeOld == true,
       старая модель удаляется.
     - Новая модель сохраняется и привязывается в своей позиции с осью
       clipModelAxis (выровненной по гравитации). Аргумент id игнорируется,
       density не хранится (масса отдельно, см. SetMass).
@param model [EN] New clip model; ownership passes to this object.
             [RU] Новая clip model; владение переходит объекту.
@param density [EN] Asserted > 0; not stored or used otherwise.
               [RU] Проверяется assert'ом > 0; иначе не хранится и не используется.
@param id [EN] Clip model slot index, ignored (only slot 0 exists).
          [RU] Номер слота clip model, игнорируется (есть только слот 0).
@param freeOld [EN] Delete the old clip model when it differs from the new one.
               [RU] Удалить старую clip model, если она отличается от новой.
====================
*/
/*
================
idPhysics_Actor::SetClipModel
================
*/
void idPhysics_Actor::SetClipModel( idClipModel *model, const float density, int id, bool freeOld ) {
	assert( self );
	assert( model );					// a clip model is required
	assert( model->IsTraceModel() );	// and it should be a trace model
	assert( density > 0.0f );			// density should be valid

	if ( clipModel && clipModel != model && freeOld ) {
		delete clipModel;
	}
	clipModel = model;
	clipModel->Link( gameLocal.clip, self, 0, clipModel->GetOrigin(), clipModelAxis );
}

/*
====================
[EN] GetClipModel: returns the single stored clip model pointer; "id" is
     ignored. May be NULL before SetClipModel() is called.
[RU] GetClipModel: возвращает единственный сохранённый указатель clip model;
     id игнорируется. До вызова SetClipModel() может быть NULL.
@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
@return [EN] Clip model pointer (possibly NULL). [RU] Указатель на clip model (возможно NULL).
====================
*/
/*
================
idPhysics_Actor::GetClipModel
================
*/
idClipModel *idPhysics_Actor::GetClipModel( int id ) const {
	return clipModel;
}

/*
====================
[EN] GetNumClipModels: always returns 1, even if no clip model was set yet
     (original behavior).
[RU] GetNumClipModels: всегда возвращает 1, даже если clip model ещё не задана
     (так в оригинале).
@return [EN] Always 1. [RU] Всегда 1.
====================
*/
/*
================
idPhysics_Actor::GetNumClipModels
================
*/
int idPhysics_Actor::GetNumClipModels( void ) const {
	return 1;
}

/*
====================
[EN] SetMass: sets mass (arbitrary game units, must be > 0) and updates the
     cached inverse mass invMass = 1 / mass. The id argument is ignored.
[RU] SetMass: задаёт массу (условные игровые единицы, должна быть > 0) и
     обновляет кэш обратной массы invMass = 1 / mass. Аргумент id игнорируется.
@param _mass [EN] New mass value, asserted > 0. [RU] Новое значение массы, проверяется > 0.
@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
====================
*/
/*
================
idPhysics_Actor::SetMass
================
*/
void idPhysics_Actor::SetMass( float _mass, int id ) {
	assert( _mass > 0.0f );
	mass = _mass;
	invMass = 1.0f / _mass;
}

/*
====================
[EN] GetMass: returns the current mass in game units. The id argument is
     ignored.
[RU] GetMass: возвращает текущую массу в игровых единицах. Аргумент id
     игнорируется.
@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
@return [EN] Current mass. [RU] Текущая масса.
====================
*/
/*
================
idPhysics_Actor::GetMass
================
*/
float idPhysics_Actor::GetMass( int id ) const {
	return mass;
}

/*
====================
[EN] SetContents (the original banner above incorrectly says "SetClipMask"):
     forwards the contents bitmask to the clip model, defining what this actor
     looks like to other collision queries (e.g. CONTENTS_SOLID,
     CONTENTS_BODY). No NULL check on clipModel in the original code.
[RU] SetContents (оригинальная шапка выше ошибочно говорит "SetClipMask"):
     передаёт битовую маску содержимого в clip model, определяя, чем этот
     актёр выглядит для чужих запросов столкновений (например, CONTENTS_SOLID,
     CONTENTS_BODY). В оригинале нет проверки clipModel на NULL.
@param contents [EN] New contents bitmask. [RU] Новая битовая маска содержимого.
@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
====================
*/
/*
================
idPhysics_Actor::SetClipMask
================
*/
void idPhysics_Actor::SetContents( int contents, int id ) {
	clipModel->SetContents( contents );
}

/*
====================
[EN] GetContents (the original banner above incorrectly says "SetClipMask"):
     returns the contents bitmask stored in the clip model.
[RU] GetContents (оригинальная шапка выше ошибочно говорит "SetClipMask"):
     возвращает битовую маску содержимого, хранящуюся в clip model.
@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
@return [EN] Current contents bitmask. [RU] Текущая битовая маска содержимого.
====================
*/
/*
================
idPhysics_Actor::SetClipMask
================
*/
int idPhysics_Actor::GetContents( int id ) const {
	return clipModel->GetContents();
}

/*
====================
[EN] GetBounds: returns a reference to the clip model's local-space bounds
     (world units). No NULL check on clipModel; id is ignored.
[RU] GetBounds: возвращает ссылку на локальные границы clip model (мировые
     юниты). Проверки clipModel на NULL нет; id игнорируется.
@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
@return [EN] Const reference to local bounds. [RU] Const-ссылка на локальные границы.
====================
*/
/*
================
idPhysics_Actor::GetBounds
================
*/
const idBounds &idPhysics_Actor::GetBounds( int id ) const {
	return clipModel->GetBounds();
}

/*
====================
[EN] GetAbsBounds: returns a reference to the clip model's world-space bounds.
     No NULL check on clipModel; id is ignored.
[RU] GetAbsBounds: возвращает ссылку на границы clip model в мировых
     координатах. Проверки clipModel на NULL нет; id игнорируется.
@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
@return [EN] Const reference to world-space bounds. [RU] Const-ссылка на мировые границы.
====================
*/
/*
================
idPhysics_Actor::GetAbsBounds
================
*/
const idBounds &idPhysics_Actor::GetAbsBounds( int id ) const {
	return clipModel->GetAbsBounds();
}

/*
====================
[EN] IsPushable: returns true only when the actor is not bound to a master
     (masterEntity == NULL). Bound actors move with their master and are not
     pushed by other objects.
[RU] IsPushable: возвращает true, только когда актёр не привязан к мастеру
     (masterEntity == NULL). Привязанные актёры движутся вместе с мастером и не
     толкаются другими объектами.
@return [EN] True if not bound to a master. [RU] True, если нет привязки к мастеру.
====================
*/
/*
================
idPhysics_Actor::IsPushable
================
*/
bool idPhysics_Actor::IsPushable( void ) const {
	return ( masterEntity == NULL );
}

/*
====================
[EN] GetOrigin: returns the clip model's world-space origin (usually the bottom
     center of an actor's box). id is ignored.
[RU] GetOrigin: возвращает позицию clip model в мире (обычно центр нижней грани
     бокса актёра). id игнорируется.
@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
@return [EN] Const reference to the origin. [RU] Const-ссылка на позицию.
====================
*/
/*
================
idPhysics_Actor::GetOrigin
================
*/
const idVec3 &idPhysics_Actor::GetOrigin( int id ) const {
	return clipModel->GetOrigin();
}

/*
====================
[EN] GetAxis (the original banner above incorrectly says
     "idPhysics_Player::GetAxis"): returns the clip model's current orientation
     matrix. id is ignored.
[RU] GetAxis (оригинальная шапка выше ошибочно говорит
     "idPhysics_Player::GetAxis"): возвращает текущую матрицу ориентации
     clip model. id игнорируется.
@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
@return [EN] Const reference to the axis matrix. [RU] Const-ссылка на матрицу ориентации.
====================
*/
/*
================
idPhysics_Player::GetAxis
================
*/
const idMat3 &idPhysics_Actor::GetAxis( int id ) const {
	return clipModel->GetAxis();
}

/*
====================
[EN] SetGravity: if newGravity differs from the currently stored
     gravityVector, passes it to idPhysics_Base::SetGravity (which recomputes
     gravityNormal) and calls SetClipModelAxis() so the clip model is rotated
     to the new gravity direction. Equal gravity is ignored.
[RU] SetGravity: если newGravity отличается от текущего gravityVector,
     передаёт его в idPhysics_Base::SetGravity (там пересчитывается
     gravityNormal) и вызывает SetClipModelAxis(), чтобы повернуть clip model
     под новое направление гравитации. Совпадающая гравитация игнорируется.
@param newGravity [EN] New gravity vector (direction = down, magnitude = units/s^2).
                   [RU] Новый вектор гравитации (направление = вниз, длина = юниты/с^2).
====================
*/
/*
================
idPhysics_Actor::SetGravity
================
*/
void idPhysics_Actor::SetGravity( const idVec3 &newGravity ) {
	if ( newGravity != gravityVector ) {
		idPhysics_Base::SetGravity( newGravity );
		SetClipModelAxis();
	}
}

/*
====================
[EN] ClipTranslation: sweeps the actor's clip model from its origin to
     origin + translation.
     - model != NULL: TranslationModel — test only against that other clip
       model (using its handle, origin and axis).
     - model == NULL: Translation — test against the world and entities,
       ignoring self.
     Uses the inherited clipMask (what contents the actor collides with);
     the result goes to "results".
[RU] ClipTranslation: трассирует clip model актёра из её позиции в
     позиция + translation.
     - model != NULL: TranslationModel — проверка только против указанной
       чужой clip model (её handle, позиция и ось).
     - model == NULL: Translation — проверка против мира и сущностей, без self.
     Используется унаследованная clipMask (с каким содержимым сталкивается
     актёр); результат пишется в results.
@param results [EN] Output trace (fraction, endpos, normal, hit entity...).
               [RU] Выходная трассировка (fraction, endpos, нормаль, сущность...).
@param translation [EN] Displacement to sweep, world units.
                   [RU] Смещение для трассировки, мировые юниты.
@param model [EN] Optional other clip model, or NULL for the whole world.
             [RU] Необязательная чужая clip model или NULL для всего мира.
====================
*/
/*
================
idPhysics_Actor::ClipTranslation
================
*/
void idPhysics_Actor::ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const {
	if ( model ) {
		gameLocal.clip.TranslationModel( results, clipModel->GetOrigin(), clipModel->GetOrigin() + translation,
								clipModel, clipModel->GetAxis(), clipMask,
								model->Handle(), model->GetOrigin(), model->GetAxis() );
	}
	else {
		gameLocal.clip.Translation( results, clipModel->GetOrigin(), clipModel->GetOrigin() + translation,
								clipModel, clipModel->GetAxis(), clipMask, self );
	}
}

/*
====================
[EN] ClipRotation: sweeps the actor's clip model through the given rotation.
     - model != NULL: RotationModel against that single clip model.
     - model == NULL: Rotation against the world/entities, ignoring self.
     Result goes to "results"; uses the inherited clipMask.
[RU] ClipRotation: трассирует clip model актёра при заданном повороте.
     - model != NULL: RotationModel против одной этой clip model.
     - model == NULL: Rotation против мира/сущностей, без self.
     Результат пишется в results; используется унаследованная clipMask.
@param results [EN] Output trace result. [RU] Выходной результат трассировки.
@param rotation [EN] Rotation to sweep (axis, angle, origin).
                 [RU] Поворот для трассировки (ось, угол, центр).
@param model [EN] Optional other clip model, or NULL for the world.
             [RU] Необязательная чужая clip model или NULL для мира.
====================
*/
/*
================
idPhysics_Actor::ClipRotation
================
*/
void idPhysics_Actor::ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const {
	if ( model ) {
		gameLocal.clip.RotationModel( results, clipModel->GetOrigin(), rotation,
								clipModel, clipModel->GetAxis(), clipMask,
								model->Handle(), model->GetOrigin(), model->GetAxis() );
	}
	else {
		gameLocal.clip.Rotation( results, clipModel->GetOrigin(), rotation,
								clipModel, clipModel->GetAxis(), clipMask, self );
	}
}

/*
====================
[EN] ClipContents: checks what the actor's clip model currently overlaps.
     - model != NULL: ContentsModel at the clip model's origin/axis with the
       given model, passing mask -1 (all contents).
     - model == NULL: Contents against the world (NULL entity, mask -1).
     Returns the bitwise OR of overlapped contents, or 0 if nothing overlaps.
[RU] ClipContents: проверяет, с чем сейчас пересекается clip model актёра.
     - model != NULL: ContentsModel в позиции/оси clip model с указанной
       моделью и маской -1 (всё содержимое).
     - model == NULL: Contents против мира (сущность NULL, маска -1).
     Возвращает побитовое ИЛИ содержимого пересечённых объектов или 0, если
     пересечений нет.
@param model [EN] Optional other clip model, or NULL for the world.
             [RU] Необязательная чужая clip model или NULL для мира.
@return [EN] Contents bitmask of overlapped objects, 0 if none.
         [RU] Битовая маска содержимого пересечённых объектов, 0 если нет.
====================
*/
/*
================
idPhysics_Actor::ClipContents
================
*/
int idPhysics_Actor::ClipContents( const idClipModel *model ) const {
	if ( model ) {
		return gameLocal.clip.ContentsModel( clipModel->GetOrigin(), clipModel, clipModel->GetAxis(), -1,
									model->Handle(), model->GetOrigin(), model->GetAxis() );
	}
	else {
		return gameLocal.clip.Contents( clipModel->GetOrigin(), clipModel, clipModel->GetAxis(), -1, NULL );
	}
}

/*
====================
[EN] DisableClip: disables the clip model (clipModel->Disable()), so it stops
     colliding until EnableClip() is called.
[RU] DisableClip: отключает clip model (clipModel->Disable()), она перестаёт
     участвовать в столкновениях до вызова EnableClip().
====================
*/
/*
================
idPhysics_Actor::DisableClip
================
*/
void idPhysics_Actor::DisableClip( void ) {
	clipModel->Disable();
}

/*
====================
[EN] EnableClip: re-enables the clip model (clipModel->Enable()) after
     DisableClip().
[RU] EnableClip: снова включает clip model (clipModel->Enable()) после
     DisableClip().
====================
*/
/*
================
idPhysics_Actor::EnableClip
================
*/
void idPhysics_Actor::EnableClip( void ) {
	clipModel->Enable();
}

/*
====================
[EN] UnlinkClip: removes the clip model from the collision world
     (clipModel->Unlink()). The model stays allocated and can be relinked.
[RU] UnlinkClip: убирает clip model из мира коллизий (clipModel->Unlink()).
     Модель остаётся выделенной, её можно привязать снова.
====================
*/
/*
================
idPhysics_Actor::UnlinkClip
================
*/
void idPhysics_Actor::UnlinkClip( void ) {
	clipModel->Unlink();
}

/*
====================
[EN] LinkClip: links the clip model into the collision world at its current
     origin and with its own current axis (clipModel->GetAxis()). Original
     quirk: SetClipModel()/SetClipModelAxis() link with the gravity-aligned
     clipModelAxis, while this method uses the clip model's axis instead.
[RU] LinkClip: привязывает clip model к миру коллизий в её текущей позиции и
     с её собственной текущей осью (clipModel->GetAxis()). Особенность
     оригинала: SetClipModel()/SetClipModelAxis() привязывают с выровненной по
     гравитации clipModelAxis, а этот метод использует ось самой clip model.
====================
*/
/*
================
idPhysics_Actor::LinkClip
================
*/
void idPhysics_Actor::LinkClip( void ) {
	clipModel->Link( gameLocal.clip, self, 0, clipModel->GetOrigin(), clipModel->GetAxis() );
}

/*
====================
[EN] EvaluateContacts: refreshes ground contacts from scratch: clears the old
     contact list (ClearContacts from idPhysics_Base), asks the collision
     system for ground contacts of the clip model (AddGroundContacts), and
     links the touching entities (AddContactEntitiesForContacts).
[RU] EvaluateContacts: заново обновляет контакты с землёй: очищает старый
     список контактов (ClearContacts из idPhysics_Base), запрашивает у системы
     коллизий контакты земли для clip model (AddGroundContacts) и связывает
     касающиеся сущности (AddContactEntitiesForContacts).
@return [EN] True if at least one contact was found (contacts.Num() != 0).
         [RU] True, если найден хотя бы один контакт (contacts.Num() != 0).
====================
*/
/*
================
idPhysics_Actor::EvaluateContacts
================
*/
bool idPhysics_Actor::EvaluateContacts( void ) {

	// [EN] Original comment above, translated: collect all ground contacts
	//      again (contacts are stored in the idPhysics_Base::contacts list).
	// [RU] Перевод комментария выше: заново собрать все контакты с землёй
	//      (контакты хранятся в списке idPhysics_Base::contacts).
	// get all the ground contacts
	ClearContacts();
	AddGroundContacts( clipModel );
	AddContactEntitiesForContacts();

	return ( contacts.Num() != 0 );
}
