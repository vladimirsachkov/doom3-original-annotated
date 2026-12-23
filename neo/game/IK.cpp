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

// [EN] Precompiled header (must be first).
// [RU] Предкомпилированный заголовок (должен идти первым).
#include "../idlib/precompiled.h"
// [EN] End of the precompiled part.
// [RU] Конец части с предкомпилированным заголовком.
#pragma hdrstop

// [EN] Game header: gameLocal, idEntity, idAnimator and the IK classes.
// [RU] Заголовок игры: gameLocal, idEntity, idAnimator и классы IK.
#include "Game_local.h"

// [EN] Section marker: idIK base class.
// [RU] Маркер секции: базовый класс idIK.
/*
===============================================================================

  idIK

===============================================================================
*/

/*
================
idIK::idIK
================
*/
// [EN] idIK constructor: everything disabled until Init succeeds.
// [RU] Конструктор idIK: всё выключено, пока Init не завершится успешно.
idIK::idIK( void ) {
// [EN] ik_activate: true while joint modifications are applied.
// [RU] ik_activate: true, пока к суставам применены изменения.
	ik_activate = false;
// [EN] initialized: true when the animation and joints were found.
// [RU] initialized: true, когда анимация и суставы найдены.
	initialized = false;
// [EN] self: entity using the model.
// [RU] self: сущность, использующая модель.
	self = NULL;
// [EN] animator: its animator.
// [RU] animator: её аниматор.
	animator = NULL;
// [EN] modifiedAnim: animation index being modified.
// [RU] modifiedAnim: индекс изменяемой анимации.
	modifiedAnim = 0;
// [EN] modelOffset: model offset from the entity origin.
// [RU] modelOffset: смещение модели от начала координат сущности.
	modelOffset.Zero();
}

/*
================
idIK::~idIK
================
*/
// [EN] idIK destructor: nothing to free here.
// [RU] Деструктор idIK: освобождать нечего.
idIK::~idIK( void ) {
}

/*
================
idIK::Save
================
*/
// [EN] Save: writes the IK state; the animation is stored by name, not index.
// [RU] Save: записывает состояние IK; анимация сохраняется по имени, а не по индексу.
// @param savefile [EN] save writer / [RU] писатель сохранения
void idIK::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( initialized );
	savefile->WriteBool( ik_activate );
	savefile->WriteObject( self );
// [EN] Empty string when there is no animation (index 0 means "none").
// [RU] Пустая строка, если анимации нет (индекс 0 означает «нет»).
	savefile->WriteString( animator != NULL && animator->GetAnim( modifiedAnim ) ? animator->GetAnim( modifiedAnim )->Name() : "" );
	savefile->WriteVec3( modelOffset );
}

/*
================
idIK::Restore
================
*/
// [EN] Restore: reads the state and re-resolves the animator and animation from the entity.
// [RU] Restore: читает состояние и заново находит аниматор и анимацию по сущности.
// @param savefile [EN] save reader / [RU] читатель сохранения
void idIK::Restore( idRestoreGame *savefile ) {
// [EN] anim: name of the modified animation.
// [RU] anim: имя изменяемой анимации.
	idStr anim;

	savefile->ReadBool( initialized );
	savefile->ReadBool( ik_activate );
// [EN] Object references are read through a cast because ReadObject takes idClass *&.
// [RU] Ссылки на объекты читаются через приведение, потому что ReadObject принимает idClass *&.
	savefile->ReadObject( reinterpret_cast<idClass *&>( self ) );
	savefile->ReadString( anim );
	savefile->ReadVec3( modelOffset );

// [EN] Re-resolve everything from the entity when it exists.
// [RU] Заново найти всё по сущности, если она есть.
	if ( self ) {
		animator = self->GetAnimator();
// [EN] No animator or model: warn but keep going (the IK will simply not be used).
// [RU] Нет аниматора или модели: предупредить, но продолжить (IK просто не будет использоваться).
		if ( animator == NULL || animator->ModelDef() == NULL ) {
			gameLocal.Warning( "idIK::Restore: IK for entity '%s' at (%s) has no model set.",
								self->name.c_str(), self->GetPhysics()->GetOrigin().ToString(0) );
		}
// [EN] Look the animation up by name.
// [RU] Найти анимацию по имени.
		modifiedAnim = animator->GetAnim( anim );
// [EN] Index 0 = "no animation": warn as well.
// [RU] Индекс 0 = «нет анимации»: тоже предупредить.
		if ( modifiedAnim == 0 ) {
			gameLocal.Warning( "idIK::Restore: IK for entity '%s' at (%s) has no modified animation.",
									self->name.c_str(), self->GetPhysics()->GetOrigin().ToString(0) );
		}
// [EN] No entity: drop the references.
// [RU] Сущности нет: сбросить ссылки.
	} else {
		animator = NULL;
		modifiedAnim = 0;
	}
}

/*
================
idIK::IsInitialized
================
*/
// [EN] IsInitialized: ready only if Init succeeded AND the ik_enable cvar is on.
// [RU] IsInitialized: готово, только если Init удался И включён cvar ik_enable.
// @return [EN] true if the IK may be evaluated / [RU] true, если IK можно применять
bool idIK::IsInitialized( void ) const {
	return initialized && ik_enable.GetBool();
}

/*
================
idIK::Init
================
*/
// [EN] Init: stores the entity and resolves the animator, the model and the animation.
// [RU] Init: запоминает сущность и находит аниматор, модель и анимацию.
// @param self [EN] entity owning the model / [RU] сущность-владелец модели
// @param anim [EN] animation to modify / [RU] изменяемая анимация
// @param modelOffset [EN] model offset / [RU] смещение модели
// @return [EN] true on success / [RU] true при успехе
bool idIK::Init( idEntity *self, const char *anim, const idVec3 &modelOffset ) {
// [EN] model: render model of the entity.
// [RU] model: модель рендера сущности.
	idRenderModel *model;

// [EN] No entity: nothing to bind to.
// [RU] Нет сущности: не к чему привязываться.
	if ( self == NULL ) {
		return false;
	}

// [EN] this-> distinguishes the member from the parameter.
// [RU] this-> отличает поле от параметра.
	this->self = self;

// [EN] The animator of the entity.
// [RU] Аниматор сущности.
	animator = self->GetAnimator();
// [EN] It must exist and have a model definition.
// [RU] Он должен существовать и иметь определение модели.
	if ( animator == NULL || animator->ModelDef() == NULL ) {
		gameLocal.Warning( "idIK::Init: IK for entity '%s' at (%s) has no model set.",
							self->name.c_str(), self->GetPhysics()->GetOrigin().ToString(0) );
		return false;
	}
// [EN] A default model has no joints to work with.
// [RU] У модели по умолчанию нет суставов для работы.
	if ( animator->ModelDef()->ModelHandle() == NULL ) {
		gameLocal.Warning( "idIK::Init: IK for entity '%s' at (%s) uses default model.",
							self->name.c_str(), self->GetPhysics()->GetOrigin().ToString(0) );
		return false;
	}
// [EN] The actual render model.
// [RU] Собственно модель рендера.
	model = animator->ModelHandle();
	if ( model == NULL ) {
		gameLocal.Warning( "idIK::Init: IK for entity '%s' at (%s) has no model set.",
							self->name.c_str(), self->GetPhysics()->GetOrigin().ToString(0) );
		return false;
	}
// [EN] Find the animation by name (0 = not found).
// [RU] Найти анимацию по имени (0 = не найдена).
	modifiedAnim = animator->GetAnim( anim );
	if ( modifiedAnim == 0 ) {
		gameLocal.Warning( "idIK::Init: IK for entity '%s' at (%s) has no modified animation.",
								self->name.c_str(), self->GetPhysics()->GetOrigin().ToString(0) );
		return false;
	}
	
// [EN] Remember the offset (parameter shadows the member, hence this->).
// [RU] Запомнить смещение (параметр затеняет поле, поэтому this->).
	this->modelOffset = modelOffset;

	return true;
}

/*
================
idIK::Evaluate
================
*/
// [EN] Evaluate: empty in the base class; subclasses implement it.
// [RU] Evaluate: в базовом классе пусто; реализуется в подклассах.
void idIK::Evaluate( void ) {
}

/*
================
idIK::ClearJointMods
================
*/
// [EN] ClearJointMods: base version only resets the activation flag.
// [RU] ClearJointMods: базовая версия только сбрасывает флаг активации.
void idIK::ClearJointMods( void ) {
	ik_activate = false;
}

/*
================
idIK::SolveTwoBones
================
*/
// [EN] SolveTwoBones: analytic IK for a two-bone chain. Geometry: the middle joint lies on a circle around the start-end line; its distance from the start line is y and its projection on the line is x.
// [RU] SolveTwoBones: аналитическая IK для цепочки из двух костей. Геометрия: средний сустав лежит на окружности вокруг линии начало-конец; его расстояние от линии y, проекция на линию x.
// @param startPos [EN] first bone origin / [RU] начало первой кости
// @param endPos [EN] desired end / [RU] желаемый конец
// @param dir [EN] bend direction / [RU] направление изгиба
// @param len0 [EN] first bone length / [RU] длина первой кости
// @param len1 [EN] second bone length / [RU] длина второй кости
// @param jointPos [EN] receives the middle joint / [RU] сюда записывается средний сустав
// @return [EN] true if the target is reachable / [RU] true, если цель достижима
bool idIK::SolveTwoBones( const idVec3 &startPos, const idVec3 &endPos, const idVec3 &dir, float len0, float len1, idVec3 &jointPos ) {
// [EN] length: distance start-end / lengthSqr: its square / lengthInv: 1/length / x,y: joint coordinates along and away from the line.
// [RU] length: расстояние начало-конец / lengthSqr: его квадрат / lengthInv: 1/length / x,y: координаты сустава вдоль линии и от неё.
	float length, lengthSqr, lengthInv, x, y;
// [EN] vec0: start->end direction / vec1: perpendicular bend direction.
// [RU] vec0: направление начало->конец / vec1: перпендикулярное направление изгиба.
	idVec3 vec0, vec1;

// [EN] Vector between the ends.
// [RU] Вектор между концами.
	vec0 = endPos - startPos;
// [EN] Squared distance.
// [RU] Квадрат расстояния.
	lengthSqr = vec0.LengthSqr();
// [EN] Fast inverse square root.
// [RU] Быстрый обратный квадратный корень.
	lengthInv = idMath::InvSqrt( lengthSqr );
// [EN] Distance = lengthSqr * (1/length).
// [RU] Расстояние = lengthSqr * (1/length).
	length = lengthInv * lengthSqr;

// [EN] Original comment: if the start and end position are too far out or too close to each other.
// [RU] Комментарий оригинала: если концы слишком далеко или слишком близко друг к другу.
	// if the start and end position are too far out or too close to each other
// [EN] Unreachable (longer than both bones together or shorter than their difference): no exact solution.
// [RU] Недостижимо (дальше суммы костей или ближе их разности): точного решения нет.
	if ( length > len0 + len1 || length < idMath::Fabs( len0 - len1 ) ) {
// [EN] Put the joint in the middle as a best effort.
// [RU] Поставить сустав посередине как лучшее приближение.
		jointPos = startPos + 0.5f * vec0;
		return false;
	}

// [EN] Unit direction start->end.
// [RU] Единичное направление начало->конец.
	vec0 *= lengthInv;
// [EN] Remove from dir its component along vec0, leaving the perpendicular part.
// [RU] Убрать из dir составляющую вдоль vec0, оставив перпендикулярную часть.
	vec1 = dir - vec0 * dir * vec0;
// [EN] Normalize the bend direction.
// [RU] Нормировать направление изгиба.
	vec1.Normalize();

// [EN] x: distance from the start to the joint's projection (law of cosines).
// [RU] x: расстояние от начала до проекции сустава (теорема косинусов).
	x = ( length * length + len0 * len0 - len1 * len1 ) * ( 0.5f * lengthInv );
// [EN] y: height of the joint above that line (Pythagoras).
// [RU] y: высота сустава над этой линией (Пифагор).
	y = idMath::Sqrt( len0 * len0 - x * x );

// [EN] Joint = start + x along the line + y perpendicular.
// [RU] Сустав = начало + x вдоль линии + y перпендикулярно.
	jointPos = startPos + x * vec0 + y * vec1;

	return true;
}

/*
================
idIK::GetBoneAxis
================
*/
// [EN] GetBoneAxis: builds an orthonormal axis where [0] is the bone direction, [1] is the bend direction and [2] is their cross product.
// [RU] GetBoneAxis: строит ортонормированную ось, где [0] — направление кости, [1] — направление изгиба, [2] — их векторное произведение.
// @param startPos [EN] bone start / [RU] начало кости
// @param endPos [EN] bone end / [RU] конец кости
// @param dir [EN] forward direction / [RU] направление вперёд
// @param axis [EN] receives the orientation / [RU] сюда записывается ориентация
// @return [EN] bone length / [RU] длина кости
float idIK::GetBoneAxis( const idVec3 &startPos, const idVec3 &endPos, const idVec3 &dir, idMat3 &axis ) {
// [EN] length: bone length.
// [RU] length: длина кости.
	float length;
// [EN] axis[0]: bone direction.
// [RU] axis[0]: направление кости.
	axis[0] = endPos - startPos;
// [EN] Normalize it and remember the length.
// [RU] Нормировать и запомнить длину.
	length = axis[0].Normalize();
// [EN] axis[1]: dir made perpendicular to axis[0].
// [RU] axis[1]: dir, сделанный перпендикулярным axis[0].
	axis[1] = dir - axis[0] * dir * axis[0];
// [EN] Normalize it.
// [RU] Нормировать.
	axis[1].Normalize();
// [EN] axis[2]: completes the right-handed basis.
// [RU] axis[2]: дополняет правую тройку.
	axis[2].Cross( axis[1], axis[0] );
// [EN] Return the bone length.
// [RU] Вернуть длину кости.
	return length;
}


// [EN] Section marker: idIK_Walk.
// [RU] Маркер секции: idIK_Walk.
/*
===============================================================================

  idIK_Walk

===============================================================================
*/

/*
================
idIK_Walk::idIK_Walk
================
*/
// [EN] idIK_Walk constructor: clears all leg data.
// [RU] Конструктор idIK_Walk: очищает все данные ног.
idIK_Walk::idIK_Walk() {
// [EN] i: leg index.
// [RU] i: индекс ноги.
	int i;

// [EN] Start disabled.
// [RU] Начать выключенным.
	initialized = false;
// [EN] No foot clip model yet.
// [RU] Клип-модели ступни пока нет.
	footModel = NULL;
// [EN] No legs and none enabled.
// [RU] Ног нет, ни одна не включена.
	numLegs = 0;
	enabledLegs = 0;
// [EN] Reset every per-leg array.
// [RU] Сбросить все массивы по ногам.
	for ( i = 0; i < MAX_LEGS; i++ ) {
// [EN] Joint handles: invalid until Init.
// [RU] Дескрипторы суставов: недействительны до Init.
		footJoints[i] = INVALID_JOINT;
		ankleJoints[i] = INVALID_JOINT;
		kneeJoints[i] = INVALID_JOINT;
		hipJoints[i] = INVALID_JOINT;
		dirJoints[i] = INVALID_JOINT;
// [EN] Directions and lengths to zero...
// [RU] Направления и длины в ноль...
		hipForward[i].Zero();
		kneeForward[i].Zero();
		upperLegLength[i] = 0.0f;
		lowerLegLength[i] = 0.0f;
// [EN] ...and conversions to identity.
// [RU] ...и преобразования в единичные.
		upperLegToHipJoint[i].Identity();
		lowerLegToKneeJoint[i].Identity();
		oldAnkleHeights[i] = 0.0f;
	}
// [EN] Waist joint invalid until Init.
// [RU] Сустав пояса недействителен до Init.
	waistJoint = INVALID_JOINT;

// [EN] Default smoothing and shifts.
// [RU] Сглаживание и поправки по умолчанию.
	smoothing = 0.75f;
// [EN] Waist smoothing (note: Init reads "ik_waistSmoothing" with default 0.75, overriding this 0.5).
// [RU] Сглаживание пояса (заметьте: Init читает "ik_waistSmoothing" с умолчанием 0.75, перекрывая эти 0.5).
	waistSmoothing = 0.5f;
	footShift = 0.0f;
	waistShift = 0.0f;
	minWaistFloorDist = 0.0f;
	minWaistAnkleDist = 0.0f;
// [EN] Feet are traced 32 units up and down by default.
// [RU] Ступни трассируются на 32 юнита вверх и вниз по умолчанию.
	footUpTrace = 32.0f;
	footDownTrace = 32.0f;
// [EN] Optional behaviors off.
// [RU] Необязательные режимы выключены.
	tiltWaist = false;
	usePivot = false;

// [EN] No pivot foot yet.
// [RU] Опорной ноги пока нет.
	pivotFoot = -1;
	pivotYaw = 0.0f;
	pivotPos.Zero();

// [EN] No cached heights.
// [RU] Закэшированных высот нет.
	oldHeightsValid = false;
	oldWaistHeight = 0.0f;
	waistOffset.Zero();
}

/*
================
idIK_Walk::~idIK_Walk
================
*/
// [EN] idIK_Walk destructor.
// [RU] Деструктор idIK_Walk.
idIK_Walk::~idIK_Walk() {
// [EN] Free the foot clip model if it was created.
// [RU] Освободить клип-модель ступни, если она создана.
	if ( footModel ) {
		delete footModel;
	}
}

/*
================
idIK_Walk::Save
================
*/
// [EN] Save: writes all walker members (the base class first).
// [RU] Save: записывает все поля ходьбы (сначала базовый класс).
// @param savefile [EN] save writer / [RU] писатель сохранения
void idIK_Walk::Save( idSaveGame *savefile ) const {
// [EN] i: leg index.
// [RU] i: индекс ноги.
	int i;
	
// [EN] Base class state.
// [RU] Состояние базового класса.
	idIK::Save( savefile );

// [EN] Foot clip model, then each per-leg array in full MAX_LEGS length.
// [RU] Клип-модель ступни, затем каждый массив по ногам полной длины MAX_LEGS.
	savefile->WriteClipModel( footModel );

	savefile->WriteInt( numLegs );
	savefile->WriteInt( enabledLegs );
	for ( i = 0; i < MAX_LEGS; i++ ) 
		savefile->WriteInt( footJoints[i] );
	for ( i = 0; i < MAX_LEGS; i++ ) 
		savefile->WriteInt( ankleJoints[i] );
	for ( i = 0; i < MAX_LEGS; i++ ) 
		savefile->WriteInt( kneeJoints[i] );
	for ( i = 0; i < MAX_LEGS; i++ ) 
		savefile->WriteInt( hipJoints[i] );
	for ( i = 0; i < MAX_LEGS; i++ ) 
		savefile->WriteInt( dirJoints[i] );
	savefile->WriteInt( waistJoint );
	
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->WriteVec3( hipForward[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->WriteVec3( kneeForward[i] );
	
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->WriteFloat( upperLegLength[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->WriteFloat( lowerLegLength[i] );
	
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->WriteMat3( upperLegToHipJoint[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->WriteMat3( lowerLegToKneeJoint[i] );
	
// [EN] Tuning values.
// [RU] Настроечные значения.
	savefile->WriteFloat( smoothing );
	savefile->WriteFloat( waistSmoothing );
	savefile->WriteFloat( footShift );
	savefile->WriteFloat( waistShift );
	savefile->WriteFloat( minWaistFloorDist );
	savefile->WriteFloat( minWaistAnkleDist );
	savefile->WriteFloat( footUpTrace );
	savefile->WriteFloat( footDownTrace );
	savefile->WriteBool( tiltWaist );
	savefile->WriteBool( usePivot );

// [EN] Cached state.
// [RU] Закэшированное состояние.
	savefile->WriteInt( pivotFoot );
	savefile->WriteFloat( pivotYaw );
	savefile->WriteVec3( pivotPos );
	savefile->WriteBool( oldHeightsValid );
	savefile->WriteFloat( oldWaistHeight );
	for ( i = 0; i < MAX_LEGS; i++ ) {
		savefile->WriteFloat( oldAnkleHeights[i] );
	}
	savefile->WriteVec3( waistOffset );
}

/*
================
idIK_Walk::Restore
================
*/
// [EN] Restore: reads what Save wrote, in the same order.
// [RU] Restore: читает то, что записал Save, в том же порядке.
// @param savefile [EN] save reader / [RU] читатель сохранения
void idIK_Walk::Restore( idRestoreGame *savefile ) {
// [EN] i: leg index.
// [RU] i: индекс ноги.
	int i;
	
// [EN] Base class state.
// [RU] Состояние базового класса.
	idIK::Restore( savefile );

	savefile->ReadClipModel( footModel );

	savefile->ReadInt( numLegs );
	savefile->ReadInt( enabledLegs );
	for ( i = 0; i < MAX_LEGS; i++ )
// [EN] Joint handles are read as int through a cast (jointHandle_t is an integer type).
// [RU] Дескрипторы суставов читаются как int через приведение (jointHandle_t — целочисленный тип).
		savefile->ReadInt( (int&)footJoints[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadInt( (int&)ankleJoints[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadInt( (int&)kneeJoints[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadInt( (int&)hipJoints[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadInt( (int&)dirJoints[i] );
	savefile->ReadInt( (int&)waistJoint );
	
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadVec3( hipForward[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadVec3( kneeForward[i] );
	
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadFloat( upperLegLength[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadFloat( lowerLegLength[i] );
	
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadMat3( upperLegToHipJoint[i] );
	for ( i = 0; i < MAX_LEGS; i++ )
		savefile->ReadMat3( lowerLegToKneeJoint[i] );
	
	savefile->ReadFloat( smoothing );
	savefile->ReadFloat( waistSmoothing );
	savefile->ReadFloat( footShift );
	savefile->ReadFloat( waistShift );
	savefile->ReadFloat( minWaistFloorDist );
	savefile->ReadFloat( minWaistAnkleDist );
	savefile->ReadFloat( footUpTrace );
	savefile->ReadFloat( footDownTrace );
	savefile->ReadBool( tiltWaist );
	savefile->ReadBool( usePivot );

	savefile->ReadInt( pivotFoot );
	savefile->ReadFloat( pivotYaw );
	savefile->ReadVec3( pivotPos );
	savefile->ReadBool( oldHeightsValid );
	savefile->ReadFloat( oldWaistHeight );
	for ( i = 0; i < MAX_LEGS; i++ ) {
		savefile->ReadFloat( oldAnkleHeights[i] );
	}
	savefile->ReadVec3( waistOffset );
}

/*
================
idIK_Walk::Init
================
*/
// [EN] Init: reads the leg joints and geometry from the entity's spawn args and the animation.
// [RU] Init: читает суставы ног и геометрию из spawnargs сущности и анимации.
// @param self [EN] entity / [RU] сущность
// @param anim [EN] animation name / [RU] имя анимации
// @param modelOffset [EN] model offset / [RU] смещение модели
// @return [EN] true on success / [RU] true при успехе
bool idIK_Walk::Init( idEntity *self, const char *anim, const idVec3 &modelOffset ) {
// [EN] i: leg index / footSize: half size of the foot.
// [RU] i: индекс ноги / footSize: половина размера ступни.
	int i;
// [EN] footSize: half extent of the foot clip model.
// [RU] footSize: половина размера клип-модели ступни.
	float footSize;
// [EN] verts: corners of the foot polygon.
// [RU] verts: углы полигона ступни.
	idVec3 verts[4];
// [EN] trm: trace model built from those corners.
// [RU] trm: модель трассировки из этих углов.
	idTraceModel trm;
// [EN] jointName: name of the joint being looked up.
// [RU] jointName: имя искомого сустава.
	const char *jointName;
// [EN] dir: IK bend direction / ankleOrigin, kneeOrigin, hipOrigin, dirOrigin: joint positions.
// [RU] dir: направление изгиба IK / ankleOrigin, kneeOrigin, hipOrigin, dirOrigin: позиции суставов.
	idVec3 dir, ankleOrigin, kneeOrigin, hipOrigin, dirOrigin;
// [EN] axis: scratch orientation / ankleAxis, kneeAxis, hipAxis: joint orientations.
// [RU] axis: временная ориентация / ankleAxis, kneeAxis, hipAxis: ориентации суставов.
	idMat3 axis, ankleAxis, kneeAxis, hipAxis;

// [EN] footWinding: unit square used as the foot shape (scaled by footSize).
// [RU] footWinding: единичный квадрат как форма ступни (масштабируется footSize).
	static idVec3 footWinding[4] = {
		idVec3(  1.0f,  1.0f, 0.0f ),
		idVec3( -1.0f,  1.0f, 0.0f ),
		idVec3( -1.0f, -1.0f, 0.0f ),
		idVec3(  1.0f, -1.0f, 0.0f )
	};

// [EN] No entity: fail.
// [RU] Нет сущности: неудача.
	if ( !self ) {
		return false;
	}

// [EN] How many legs: from "ik_numLegs", capped at MAX_LEGS.
// [RU] Сколько ног: из "ik_numLegs", не больше MAX_LEGS.
	numLegs = Min( self->spawnArgs.GetInt( "ik_numLegs", "0" ), MAX_LEGS );
// [EN] Zero legs is valid: the walker simply does nothing.
// [RU] Ноль ног допустим: контроллер просто ничего не делает.
	if ( numLegs == 0 ) {
		return true;
	}

// @return [EN] false if the base Init failed / [RU] false, если базовый Init не удался
// [EN] Resolve the animation and animator in the base class.
// [RU] Найти анимацию и аниматор в базовом классе.
	if ( !idIK::Init( self, anim, modelOffset ) ) {
		return false;
	}

// @param numJoints [EN] number of joints of the model / [RU] число суставов модели
// [EN] Number of joints and a stack buffer for the pose.
// [RU] Число суставов и буфер в стеке для позы.
	int numJoints = animator->NumJoints();
// [EN] _alloca16 allocates aligned memory on the stack (freed automatically on return).
// [RU] _alloca16 выделяет выровненную память в стеке (освобождается автоматически при выходе).
	idJointMat *joints = ( idJointMat * )_alloca16( numJoints * sizeof( joints[0] ) );

// [EN] Original comment: create the animation frame used to set up the IK.
// [RU] Комментарий оригинала: создать кадр анимации для настройки IK.
	// create the animation frame used to setup the IK
// [EN] The editor API evaluates the first frame of the animation into `joints` with the visual offset applied.
// [RU] API редактора вычисляет первый кадр анимации в `joints` с учётом визуального смещения.
	gameEdit->ANIM_CreateAnimFrame( animator->ModelHandle(), animator->GetAnim( modifiedAnim )->MD5Anim( 0 ), numJoints, joints, 1, animator->ModelDef()->GetVisualOffset() + modelOffset, animator->RemoveOrigin() );

// [EN] No legs enabled yet.
// [RU] Пока ни одна нога не включена.
	enabledLegs = 0;

// [EN] Original comment: get all the joints.
// [RU] Комментарий оригинала: получить все суставы.
	// get all the joints
// [EN] For each leg, read the joint names (1-based keys "ik_foot1", ...).
// [RU] Для каждой ноги прочитать имена суставов (ключи с нумерацией от 1: "ik_foot1", ...).
	for ( i = 0; i < numLegs; i++ ) {

// [EN] Foot joint.
// [RU] Сустав ступни.
		jointName = self->spawnArgs.GetString( va( "ik_foot%d", i+1 ) );
		footJoints[i] = animator->GetJointHandle( jointName );
// [EN] A missing joint is a fatal map error.
// [RU] Отсутствующий сустав — фатальная ошибка карты.
		if ( footJoints[i] == INVALID_JOINT ) {
			gameLocal.Error( "idIK_Walk::Init: invalid foot joint '%s'", jointName );
		}

// [EN] Ankle joint.
// [RU] Сустав лодыжки.
		jointName = self->spawnArgs.GetString( va( "ik_ankle%d", i+1 ) );
		ankleJoints[i] = animator->GetJointHandle( jointName );
		if ( ankleJoints[i] == INVALID_JOINT ) {
			gameLocal.Error( "idIK_Walk::Init: invalid ankle joint '%s'", jointName );
		}

// [EN] Knee joint.
// [RU] Сустав колена.
		jointName = self->spawnArgs.GetString( va( "ik_knee%d", i+1 ) );
		kneeJoints[i] = animator->GetJointHandle( jointName );
		if ( kneeJoints[i] == INVALID_JOINT ) {
			gameLocal.Error( "idIK_Walk::Init: invalid knee joint '%s'\n", jointName );
		}

// [EN] Hip joint.
// [RU] Сустав бедра.
		jointName = self->spawnArgs.GetString( va( "ik_hip%d", i+1 ) );
		hipJoints[i] = animator->GetJointHandle( jointName );
		if ( hipJoints[i] == INVALID_JOINT ) {
			gameLocal.Error( "idIK_Walk::Init: invalid hip joint '%s'\n", jointName );
		}

// [EN] Optional direction joint (no error if missing).
// [RU] Необязательный направляющий сустав (без ошибки, если его нет).
		jointName = self->spawnArgs.GetString( va( "ik_dir%d", i+1 ) );
		dirJoints[i] = animator->GetJointHandle( jointName );

// [EN] Enable this leg (bit i).
// [RU] Включить эту ногу (бит i).
		enabledLegs |= 1 << i;
	}

// [EN] Waist joint.
// [RU] Сустав пояса.
	jointName = self->spawnArgs.GetString( "ik_waist" );
	waistJoint = animator->GetJointHandle( jointName );
	if ( waistJoint == INVALID_JOINT ) {
		gameLocal.Error( "idIK_Walk::Init: invalid waist joint '%s'\n", jointName );
	}

// [EN] Original comment: get the leg bone lengths and rotation matrices.
// [RU] Комментарий оригинала: получить длины костей ног и матрицы поворота.
	// get the leg bone lengths and rotation matrices
// [EN] For each leg: read the joint transforms from the pose.
// [RU] Для каждой ноги: взять трансформации суставов из позы.
	for ( i = 0; i < numLegs; i++ ) {
		oldAnkleHeights[i] = 0.0f;

// [EN] Ankle transform.
// [RU] Трансформация лодыжки.
		ankleAxis = joints[ ankleJoints[ i ] ].ToMat3();
		ankleOrigin = joints[ ankleJoints[ i ] ].ToVec3();

// [EN] Knee transform.
// [RU] Трансформация колена.
		kneeAxis = joints[ kneeJoints[ i ] ].ToMat3();
		kneeOrigin = joints[ kneeJoints[ i ] ].ToVec3();

// [EN] Hip transform.
// [RU] Трансформация бедра.
		hipAxis = joints[ hipJoints[ i ] ].ToMat3();
		hipOrigin = joints[ hipJoints[ i ] ].ToVec3();

// [EN] Original comment: get the IK direction.
// [RU] Комментарий оригинала: получить направление IK.
		// get the IK direction
// [EN] If a direction joint exists, the direction is knee -> dir joint.
// [RU] Если направляющий сустав есть, направление — от колена к нему.
		if ( dirJoints[i] != INVALID_JOINT ) {
			dirOrigin = joints[ dirJoints[ i ] ].ToVec3();
			dir = dirOrigin - kneeOrigin;
// [EN] Otherwise a default direction along +X.
// [RU] Иначе направление по умолчанию вдоль +X.
		} else {
			dir.Set( 1.0f, 0.0f, 0.0f );
		}

// [EN] Express the direction in hip and knee local space.
// [RU] Выразить направление в локальном пространстве бедра и колена.
		hipForward[i] = dir * hipAxis.Transpose();
		kneeForward[i] = dir * kneeAxis.Transpose();

// [EN] Original comment: conversion from upper leg bone axis to hip joint axis.
// [RU] Комментарий оригинала: преобразование от оси кости бедра к оси сустава бедра.
		// conversion from upper leg bone axis to hip joint axis
// [EN] Bone length and orientation of the upper leg.
// [RU] Длина и ориентация кости бедра.
		upperLegLength[i] = GetBoneAxis( hipOrigin, kneeOrigin, dir, axis );
// [EN] Difference between the joint orientation and the solved bone orientation.
// [RU] Разница между ориентацией сустава и решённой ориентацией кости.
		upperLegToHipJoint[i] = hipAxis * axis.Transpose();

// [EN] Original comment: conversion from lower leg bone axis to knee joint axis.
// [RU] Комментарий оригинала: преобразование от оси кости голени к оси сустава колена.
		// conversion from lower leg bone axis to knee joint axis
// [EN] Same for the lower leg.
// [RU] То же для голени.
		lowerLegLength[i] = GetBoneAxis( kneeOrigin, ankleOrigin, dir, axis );
		lowerLegToKneeJoint[i] = kneeAxis * axis.Transpose();
	}

// [EN] Tuning from spawn args (defaults in the second string).
// [RU] Настройки из spawnargs (значения по умолчанию во второй строке).
	smoothing = self->spawnArgs.GetFloat( "ik_smoothing", "0.75" );
	waistSmoothing = self->spawnArgs.GetFloat( "ik_waistSmoothing", "0.75" );
	footShift = self->spawnArgs.GetFloat( "ik_footShift", "0" );
	waistShift = self->spawnArgs.GetFloat( "ik_waistShift", "0" );
	minWaistFloorDist = self->spawnArgs.GetFloat( "ik_minWaistFloorDist", "0" );
	minWaistAnkleDist = self->spawnArgs.GetFloat( "ik_minWaistAnkleDist", "0" );
	footUpTrace = self->spawnArgs.GetFloat( "ik_footUpTrace", "32" );
	footDownTrace = self->spawnArgs.GetFloat( "ik_footDownTrace", "32" );
	tiltWaist = self->spawnArgs.GetBool( "ik_tiltWaist", "0" );
	usePivot = self->spawnArgs.GetBool( "ik_usePivot", "0" );

// [EN] Original comment: set up a clip model for the feet.
// [RU] Комментарий оригинала: создать клип-модель для ступней.
	// setup a clip model for the feet
// [EN] Half size of the foot: "ik_footSize" / 2 (default 2).
// [RU] Половина размера ступни: "ik_footSize" / 2 (по умолчанию 2).
	footSize = self->spawnArgs.GetFloat( "ik_footSize", "4" ) * 0.5f;
// [EN] Only create it for a positive size.
// [RU] Создавать только при положительном размере.
	if ( footSize > 0.0f ) {
// [EN] Scale the unit square by the size.
// [RU] Масштабировать единичный квадрат размером.
		for ( i = 0; i < 4; i++ ) {
			verts[i] = footWinding[i] * footSize;
		}
// [EN] Build a polygon trace model from the four corners.
// [RU] Построить полигональную модель трассировки из четырёх углов.
		trm.SetupPolygon( verts, 4 );
// [EN] And a clip model from it.
// [RU] И клип-модель из неё.
		footModel = new idClipModel( trm );
	}

// [EN] Ready to evaluate.
// [RU] Готово к работе.
	initialized = true;

	return true;
}

// [EN] Evaluate: the per-frame walker update.
// [RU] Evaluate: обновление ходьбы каждый кадр.
/*
================
idIK_Walk::Evaluate
================
*/
// [EN] Evaluate: adjusts ankle height to the floor, moves the waist and solves the leg IK, then writes joint modifications.
// [RU] Evaluate: подгоняет высоту лодыжек под пол, двигает пояс и решает IK ног, затем записывает изменения суставов.
void idIK_Walk::Evaluate( void ) {
// [EN] i: leg index / newPivotFoot: leg chosen as pivot.
// [RU] i: индекс ноги / newPivotFoot: нога, выбранная опорной.
	int i, newPivotFoot;
// [EN] Various heights (model, joint, lowest foot, per-leg floor).
// [RU] Разные высоты (модели, сустава, самой низкой ступни, пола под каждой ногой).
	float modelHeight, jointHeight, lowestHeight, floorHeights[MAX_LEGS];
// [EN] shift: foot correction / smallestShift: minimal one / newHeight: temporary / step: frame delta / newPivotYaw: yaw of the pivot / height: temporary / largestAnkleHeight: highest ankle.
// [RU] shift: поправка ступни / smallestShift: минимальная / newHeight: временная / step: изменение за кадр / newPivotYaw: yaw опорной ноги / height: временная / largestAnkleHeight: самая высокая лодыжка.
	float shift, smallestShift, newHeight, step, newPivotYaw, height, largestAnkleHeight;
// [EN] modelOrigin/normal: body frame / hipDir, kneeDir: bend directions / start, end: trace segment / jointOrigins: world positions of the feet.
// [RU] modelOrigin/normal: система тела / hipDir, kneeDir: направления изгиба / start, end: отрезок трассировки / jointOrigins: мировые позиции ступней.
	idVec3 modelOrigin, normal, hipDir, kneeDir, start, end, jointOrigins[MAX_LEGS];
// [EN] World positions and axes of the foot, ankle, knee, hip and waist.
// [RU] Мировые позиции и оси ступни, лодыжки, колена, бедра и пояса.
	idVec3 footOrigin, ankleOrigin, kneeOrigin, hipOrigin, waistOrigin;
// [EN] modelAxis: orientation of the model / waistAxis: orientation of the waist / axis: temporary.
// [RU] modelAxis: ориентация модели / waistAxis: ориентация пояса / axis: временная.
	idMat3 modelAxis, waistAxis, axis;
// [EN] Per-leg joint orientations.
// [RU] Ориентации суставов по ногам.
	idMat3 hipAxis[MAX_LEGS], kneeAxis[MAX_LEGS], ankleAxis[MAX_LEGS];
// [EN] results: result of the foot traces.
// [RU] results: результат трассировки ступней.
	trace_t results;

// [EN] No entity or not a new frame: nothing to do.
// [RU] Нет сущности или это не новый кадр: делать нечего.
	if ( !self || !gameLocal.isNewFrame ) {
		return;
	}

// [EN] Original comment: if no IK enabled on any legs.
// [RU] Комментарий оригинала: если IK не включён ни на одной ноге.
	// if no IK enabled on any legs
	if ( !enabledLegs ) {
		return;
	}

// [EN] "Up" direction = opposite of gravity.
// [RU] «Вверх» = против гравитации.
	normal = - self->GetPhysics()->GetGravityNormal();
// [EN] Model origin and orientation in the world.
// [RU] Позиция и ориентация модели в мире.
	modelOrigin = self->GetPhysics()->GetOrigin();
	modelAxis = self->GetRenderEntity()->axis;
// [EN] Height of the model origin along the up axis.
// [RU] Высота начала модели вдоль оси «вверх».
	modelHeight = modelOrigin * normal;

// [EN] Move the origin by the model offset.
// [RU] Сдвинуть начало на смещение модели.
	modelOrigin += modelOffset * modelAxis;

// [EN] Original comment: create frame without joint mods.
// [RU] Комментарий оригинала: создать кадр без изменений суставов.
	// create frame without joint mods
// [EN] false = do not apply the IK modifications from the previous frame.
// [RU] false = не применять IK-изменения предыдущего кадра.
	animator->CreateFrame( gameLocal.time, false );

// [EN] Original comment: get the joint positions for the feet.
// [RU] Комментарий оригинала: получить позиции суставов ступней.
	// get the joint positions for the feet
// [EN] Start with the highest possible value so the first foot is always lower.
// [RU] Начать с максимального значения, чтобы первая ступня всегда была ниже.
	lowestHeight = idMath::INFINITY;
// [EN] For every leg.
// [RU] Для каждой ноги.
	for ( i = 0; i < numLegs; i++ ) {
// [EN] Local foot transform of the current animation.
// [RU] Локальная трансформация ступни текущей анимации.
		animator->GetJointTransform( footJoints[i], gameLocal.time, footOrigin, axis );
// [EN] Convert it to world space.
// [RU] Перевести её в мир.
		jointOrigins[i] = modelOrigin + footOrigin * modelAxis;
// [EN] Its height along the up axis.
// [RU] Её высота вдоль оси «вверх».
		jointHeight = jointOrigins[i] * normal;
// [EN] Track the lowest foot: it becomes the pivot candidate.
// [RU] Отследить самую низкую ступню: она станет кандидатом в опорные.
		if ( jointHeight < lowestHeight ) {
			lowestHeight = jointHeight;
			newPivotFoot = i;
		}
	}

// [EN] Optional pivot logic (usePivot): keep the supporting foot from sliding.
// [RU] Необязательная логика опоры (usePivot): не давать опорной ступне скользить.
	if ( usePivot ) {

// [EN] Yaw of the model.
// [RU] Yaw модели.
		newPivotYaw = modelAxis[0].ToYaw();

// [EN] Original comment: change pivot foot.
// [RU] Комментарий оригинала: сменить опорную ступню.
		// change pivot foot
// [EN] Change when the lowest foot changes or the body turned more than 30 degrees.
// [RU] Менять, когда сменилась самая низкая ступня или тело повернулось больше чем на 30 градусов.
		if ( newPivotFoot != pivotFoot || idMath::Fabs( idMath::AngleNormalize180( newPivotYaw - pivotYaw ) ) > 30.0f ) {
// [EN] Store the new pivot...
// [RU] Запомнить новую опору...
			pivotFoot = newPivotFoot;
			pivotYaw = newPivotYaw;
// [EN] ...and its world position.
// [RU] ...и её мировую позицию.
			animator->GetJointTransform( footJoints[pivotFoot], gameLocal.time, footOrigin, axis );
			pivotPos = modelOrigin + footOrigin * modelAxis;
		}

// [EN] Original comment: keep pivot foot in place.
// [RU] Комментарий оригинала: удержать опорную ступню на месте.
		// keep pivot foot in place
// [EN] Override the animated position with the stored one.
// [RU] Перекрыть анимированную позицию сохранённой.
		jointOrigins[pivotFoot] = pivotPos;
	}

// [EN] Original comment: get the floor heights for the feet.
// [RU] Комментарий оригинала: получить высоты пола под ступнями.
	// get the floor heights for the feet
// [EN] For every leg.
// [RU] Для каждой ноги.
	for ( i = 0; i < numLegs; i++ ) {

// [EN] Skip disabled legs.
// [RU] Пропустить выключенные ноги.
		if ( !( enabledLegs & ( 1 << i ) ) ) {
			continue;
		}

// [EN] Trace from above the foot down to below it.
// [RU] Трассировать сверху ступни вниз.
		start = jointOrigins[i] + normal * footUpTrace;
		end = jointOrigins[i] - normal * footDownTrace;
// [EN] Move the foot clip model along the segment; CONTENTS_IKCLIP lets IK-only brushes participate.
// [RU] Двигать клип-модель ступни по отрезку; CONTENTS_IKCLIP позволяет учитывать IK-браши.
		gameLocal.clip.Translation( results, start, end, footModel, mat3_identity, CONTENTS_SOLID|CONTENTS_IKCLIP, self );
// [EN] Height of the floor under this foot.
// [RU] Высота пола под этой ступней.
		floorHeights[i] = results.endpos * normal;

// [EN] Optional debug drawing of the foot.
// [RU] Необязательная отладочная отрисовка ступни.
		if ( ik_debug.GetBool() && footModel ) {
// [EN] w: winding of the foot trace model.
// [RU] w: контур модели трассировки ступни.
			idFixedWinding w;
			for ( int j = 0; j < footModel->GetTraceModel()->numVerts; j++ ) {
				w += footModel->GetTraceModel()->verts[j];
			}
// [EN] Draw it at the trace end position.
// [RU] Нарисовать его в конце трассировки.
			gameRenderWorld->DebugWinding( colorRed, w, results.endpos, results.endAxis );
		}
	}

// [EN] The physics object of the entity (const pointer: nothing is changed through it).
// [RU] Физический объект сущности (const-указатель: через него ничего не меняется).
	const idPhysics *phys = self->GetPhysics();

// [EN] Original comment: test whether or not the character is standing on the ground.
// [RU] Комментарий оригинала: проверить, стоит ли персонаж на земле.
	// test whether or not the character standing on the ground
	bool onGround = phys->HasGroundContacts();

// [EN] Original comment: test whether or not the character is standing on a plat.
// [RU] Комментарий оригинала: проверить, стоит ли персонаж на платформе.
	// test whether or not the character is standing on a plat
	bool onPlat = false;
// [EN] Inspect all contacts.
// [RU] Просмотреть все контакты.
	for ( i = 0; i < phys->GetNumContacts(); i++ ) {
// [EN] The contacted entity.
// [RU] Сущность, с которой контакт.
		idEntity *ent = gameLocal.entities[ phys->GetContact( i ).entityNum ];
// [EN] A platform means heights change under us, so smoothing must be skipped.
// [RU] Платформа означает, что высоты меняются под нами, поэтому сглаживание пропускается.
		if ( ent != NULL && ent->IsType( idPlat::Type ) ) {
			onPlat = true;
			break;
		}
	}

// [EN] Original comment: adjust heights of the ankles.
// [RU] Комментарий оригинала: подогнать высоты лодыжек.
	// adjust heights of the ankles
// [EN] smallestShift: smallest correction / largestAnkleHeight: highest ankle after correction.
// [RU] smallestShift: минимальная поправка / largestAnkleHeight: самая высокая лодыжка после поправки.
	smallestShift = idMath::INFINITY;
	largestAnkleHeight = -idMath::INFINITY;
// [EN] For every leg.
// [RU] Для каждой ноги.
	for ( i = 0; i < numLegs; i++ ) {

// [EN] If on the ground and enabled, the shift is the floor height minus the model height (plus the configured foot shift).
// [RU] Если на земле и нога включена, поправка = высота пола минус высота модели (плюс настроечный сдвиг ступни).
		if ( onGround && ( enabledLegs & ( 1 << i ) ) ) {
			shift = floorHeights[i] - modelHeight + footShift;
// [EN] Otherwise no correction.
// [RU] Иначе без поправки.
		} else {
			shift = 0.0f;
		}

// [EN] Track the smallest correction (the waist will use it).
// [RU] Отследить минимальную поправку (пояс использует её).
		if ( shift < smallestShift ) {
			smallestShift = shift;
		}

// [EN] Ankle transform from the animator.
// [RU] Трансформация лодыжки из аниматора.
		animator->GetJointTransform( ankleJoints[i], gameLocal.time, ankleOrigin, ankleAxis[i] );
// [EN] Its world position.
// [RU] Её мировая позиция.
		jointOrigins[i] = modelOrigin + ankleOrigin * modelAxis;

// [EN] Current height.
// [RU] Текущая высота.
		height = jointOrigins[i] * normal;

// [EN] Smooth the correction over frames, but not on a platform.
// [RU] Сгладить поправку по кадрам, но не на платформе.
		if ( oldHeightsValid && !onPlat ) {
// [EN] Difference between the wanted height and the cached one.
// [RU] Разница между желаемой и закэшированной высотой.
			step = height + shift - oldAnkleHeights[i];
			shift -= smoothing * step;
		}

// [EN] Apply (smoothed) correction.
// [RU] Применить (сглаженную) поправку.
		newHeight = height + shift;
// [EN] Remember the highest ankle.
// [RU] Запомнить самую высокую лодыжку.
		if ( newHeight > largestAnkleHeight ) {
			largestAnkleHeight = newHeight;
		}

// [EN] Cache for the next frame.
// [RU] Закэшировать для следующего кадра.
		oldAnkleHeights[i] = newHeight;

// [EN] Move the ankle by the correction.
// [RU] Сдвинуть лодыжку на поправку.
		jointOrigins[i] += shift * normal;
	}

// [EN] Waist transform.
// [RU] Трансформация пояса.
	animator->GetJointTransform( waistJoint, gameLocal.time, waistOrigin, waistAxis );
// [EN] To world space.
// [RU] В мировое пространство.
	waistOrigin = modelOrigin + waistOrigin * modelAxis;

// [EN] Original comment: adjust position of the waist.
// [RU] Комментарий оригинала: подогнать позицию пояса.
	// adjust position of the waist
// [EN] Offset the waist by the smallest foot correction plus the configured waist shift.
// [RU] Сместить пояс на минимальную поправку ступней плюс настроечный сдвиг пояса.
	waistOffset = ( smallestShift + waistShift ) * normal;

// [EN] Original comment: if the waist should be at least a certain distance above the floor.
// [RU] Комментарий оригинала: если пояс должен быть минимум на заданном расстоянии над полом.
	// if the waist should be at least a certain distance above the floor
// [EN] Only when going down and the option is enabled.
// [RU] Только при движении вниз и включённой опции.
	if ( minWaistFloorDist > 0.0f && waistOffset * normal < 0.0f ) {
// [EN] Trace from the waist down to the floor.
// [RU] Трассировать от пояса вниз до пола.
		start = waistOrigin;
		end = waistOrigin + waistOffset - normal * minWaistFloorDist;
// [EN] The trace uses the foot model as a small probe.
// [RU] Трассировка использует модель ступни как маленький щуп.
		gameLocal.clip.Translation( results, start, end, footModel, modelAxis, CONTENTS_SOLID|CONTENTS_IKCLIP, self );
// [EN] Distance from the waist to the floor.
// [RU] Расстояние от пояса до пола.
		height = ( waistOrigin + waistOffset - results.endpos ) * normal;
// [EN] Too close: push the waist up.
// [RU] Слишком близко: поднять пояс.
		if ( height < minWaistFloorDist ) {
			waistOffset += ( minWaistFloorDist - height ) * normal;
		}
	}

// [EN] Original comment: if the waist should be at least a certain distance above the ankles.
// [RU] Комментарий оригинала: если пояс должен быть минимум на заданном расстоянии над лодыжками.
	// if the waist should be at least a certain distance above the ankles
// [EN] Same idea, directly from the highest ankle.
// [RU] Та же идея, но прямо от самой высокой лодыжки.
	if ( minWaistAnkleDist > 0.0f ) {
		height = ( waistOrigin + waistOffset ) * normal;
// [EN] Too close: lift the waist.
// [RU] Слишком близко: приподнять пояс.
		if ( height - largestAnkleHeight < minWaistAnkleDist ) {
			waistOffset += ( minWaistAnkleDist - ( height - largestAnkleHeight ) ) * normal;
		}
	}

// [EN] Smooth the waist height change as well.
// [RU] Сгладить изменение высоты пояса.
	if ( oldHeightsValid ) {
// [EN] Original comment: smoothly adjust height of waist.
// [RU] Комментарий оригинала: плавно подогнать высоту пояса.
		// smoothly adjust height of waist
		newHeight = ( waistOrigin + waistOffset ) * normal;
		step = newHeight - oldWaistHeight;
// [EN] Subtract a smoothed part of the step.
// [RU] Вычесть сглаженную часть шага.
		waistOffset -= waistSmoothing * step * normal;
	}

// [EN] Original comment: save height of waist for smoothing.
// [RU] Комментарий оригинала: сохранить высоту пояса для сглаживания.
	// save height of waist for smoothing
	oldWaistHeight = ( waistOrigin + waistOffset ) * normal;

// [EN] First frame: only record the heights, do not move joints yet.
// [RU] Первый кадр: только запомнить высоты, пока не двигать суставы.
	if ( !oldHeightsValid ) {
		oldHeightsValid = true;
		return;
	}

// [EN] Original comment: solve IK.
// [RU] Комментарий оригинала: решить IK.
	// solve IK
// [EN] For every leg.
// [RU] Для каждой ноги.
	for ( i = 0; i < numLegs; i++ ) {

// [EN] Original comment (below): get the position of the hip in world space.
// [RU] Комментарий оригинала (ниже): получить позицию бедра в мировом пространстве.
		// get the position of the hip in world space
		animator->GetJointTransform( hipJoints[i], gameLocal.time, hipOrigin, axis );
// [EN] Hip position includes the waist offset.
// [RU] Позиция бедра включает смещение пояса.
		hipOrigin = modelOrigin + waistOffset + hipOrigin * modelAxis;
// [EN] Hip bend direction in world space.
// [RU] Направление изгиба бедра в мире.
		hipDir = hipForward[i] * axis * modelAxis;

// [EN] Original comment: get the IK bend direction.
// [RU] Комментарий оригинала: получить направление изгиба IK.
		// get the IK bend direction
		animator->GetJointTransform( kneeJoints[i], gameLocal.time, kneeOrigin, axis );
// [EN] Knee bend direction in world space.
// [RU] Направление изгиба колена в мире.
		kneeDir = kneeForward[i] * axis * modelAxis;

// [EN] Original comment: solve IK and calculate knee position.
// [RU] Комментарий оригинала: решить IK и вычислить позицию колена.
		// solve IK and calculate knee position
// [EN] Note: kneeOrigin is both an input (via animator transform above) and the output here; the solver overwrites it.
// [RU] Заметьте: kneeOrigin и вход (из трансформации выше), и выход; решатель перезаписывает его.
		SolveTwoBones( hipOrigin, jointOrigins[i], kneeDir, upperLegLength[i], lowerLegLength[i], kneeOrigin );

// [EN] Debug lines: hip-knee, knee-ankle, and both bend directions.
// [RU] Отладочные линии: бедро-колено, колено-лодыжка и оба направления изгиба.
		if ( ik_debug.GetBool() ) {
			gameRenderWorld->DebugLine( colorCyan, hipOrigin, kneeOrigin );
			gameRenderWorld->DebugLine( colorRed, kneeOrigin, jointOrigins[i] );
			gameRenderWorld->DebugLine( colorYellow, kneeOrigin, kneeOrigin + hipDir );
			gameRenderWorld->DebugLine( colorGreen, kneeOrigin, kneeOrigin + kneeDir );
		}

// [EN] Original comment: get the axis for the hip joint.
// [RU] Комментарий оригинала: получить ось для сустава бедра.
		// get the axis for the hip joint
// [EN] Orientation of the solved upper leg.
// [RU] Ориентация решённой кости бедра.
		GetBoneAxis( hipOrigin, kneeOrigin, hipDir, axis );
// [EN] Convert it back to the joint's local space.
// [RU] Перевести обратно в локальное пространство сустава.
		hipAxis[i] = upperLegToHipJoint[i] * ( axis * modelAxis.Transpose() );

// [EN] Original comment: get the axis for the knee joint.
// [RU] Комментарий оригинала: получить ось для сустава колена.
		// get the axis for the knee joint
// [EN] Same for the lower leg.
// [RU] То же для голени.
		GetBoneAxis( kneeOrigin, jointOrigins[i], kneeDir, axis );
		kneeAxis[i] = lowerLegToKneeJoint[i] * ( axis * modelAxis.Transpose() );
	}

// [EN] Original comment: set the joint mods.
// [RU] Комментарий оригинала: задать изменения суставов.
	// set the joint mods
// [EN] The waist keeps its animated orientation...
// [RU] Пояс сохраняет анимированную ориентацию...
	animator->SetJointAxis( waistJoint, JOINTMOD_WORLD_OVERRIDE, waistAxis );
// [EN] ...but its position is moved by the computed offset.
// [RU] ...но его позиция сдвигается на вычисленное смещение.
	animator->SetJointPos( waistJoint, JOINTMOD_WORLD_OVERRIDE, ( waistOrigin + waistOffset - modelOrigin ) * modelAxis.Transpose() );
// [EN] For each leg apply the solved hip/knee orientations and the animated ankle one.
// [RU] Для каждой ноги применить решённые ориентации бедра и колена и анимированную лодыжку.
	for ( i = 0; i < numLegs; i++ ) {
		animator->SetJointAxis( hipJoints[i], JOINTMOD_WORLD_OVERRIDE, hipAxis[i] );
		animator->SetJointAxis( kneeJoints[i], JOINTMOD_WORLD_OVERRIDE, kneeAxis[i] );
		animator->SetJointAxis( ankleJoints[i], JOINTMOD_WORLD_OVERRIDE, ankleAxis[i] );
	}

// [EN] Modifications are now active.
// [RU] Изменения теперь активны.
	ik_activate = true;
}

/*
================
idIK_Walk::ClearJointMods
================
*/
// [EN] ClearJointMods: removes all walker joint modifications.
// [RU] ClearJointMods: снимает все изменения суставов ходьбы.
void idIK_Walk::ClearJointMods( void ) {
// [EN] i: leg index.
// [RU] i: индекс ноги.
	int i;

// [EN] Nothing to clear if not active.
// [RU] Нечего снимать, если не активно.
	if ( !self || !ik_activate ) {
		return;
	}

// [EN] Reset the waist position and orientation.
// [RU] Сбросить позицию и ориентацию пояса.
	animator->SetJointAxis( waistJoint, JOINTMOD_NONE, mat3_identity );
	animator->SetJointPos( waistJoint, JOINTMOD_NONE, vec3_origin );
// [EN] And each leg.
// [RU] И каждую ногу.
	for ( i = 0; i < numLegs; i++ ) {
		animator->SetJointAxis( hipJoints[i], JOINTMOD_NONE, mat3_identity );
		animator->SetJointAxis( kneeJoints[i], JOINTMOD_NONE, mat3_identity );
		animator->SetJointAxis( ankleJoints[i], JOINTMOD_NONE, mat3_identity );
	}

// [EN] Mark inactive.
// [RU] Пометить неактивным.
	ik_activate = false;
}

/*
================
idIK_Walk::EnableAll
================
*/
// [EN] EnableAll: enable all legs and forget the cached heights.
// [RU] EnableAll: включить все ноги и забыть закэшированные высоты.
void idIK_Walk::EnableAll( void ) {
// [EN] (1 << numLegs) - 1 sets the first numLegs bits.
// [RU] (1 << numLegs) - 1 выставляет первые numLegs бит.
	enabledLegs = ( 1 << numLegs ) - 1;
	oldHeightsValid = false;
}

/*
================
idIK_Walk::DisableAll
================
*/
// [EN] DisableAll: disable all legs and forget the cached heights.
// [RU] DisableAll: отключить все ноги и забыть закэшированные высоты.
void idIK_Walk::DisableAll( void ) {
	enabledLegs = 0;
	oldHeightsValid = false;
}

/*
================
idIK_Walk::EnableLeg
================
*/
// [EN] EnableLeg: enable one leg.
// [RU] EnableLeg: включить одну ногу.
// @param num [EN] leg index / [RU] индекс ноги
void idIK_Walk::EnableLeg( int num ) {
// [EN] Set bit num.
// [RU] Выставить бит num.
	enabledLegs |= 1 << num;
}

/*
================
idIK_Walk::DisableLeg
================
*/
// [EN] DisableLeg: disable one leg.
// [RU] DisableLeg: отключить одну ногу.
// @param num [EN] leg index / [RU] индекс ноги
void idIK_Walk::DisableLeg( int num ) {
// [EN] Clear bit num.
// [RU] Снять бит num.
	enabledLegs &= ~( 1 << num );
}


// [EN] Section marker: idIK_Reach.
// [RU] Маркер секции: idIK_Reach.
/*
===============================================================================

  idIK_Reach

===============================================================================
*/

/*
================
idIK_Reach::idIK_Reach
================
*/
// [EN] idIK_Reach constructor: clears all arm data.
// [RU] Конструктор idIK_Reach: очищает все данные рук.
idIK_Reach::idIK_Reach() {
// [EN] i: arm index.
// [RU] i: индекс руки.
	int i;

// [EN] Start disabled.
// [RU] Начать выключенным.
	initialized = false;
// [EN] No arms and none enabled.
// [RU] Рук нет, ни одна не включена.
	numArms = 0;
	enabledArms = 0;
// [EN] Reset every per-arm value.
// [RU] Сбросить все значения по рукам.
	for ( i = 0; i < MAX_ARMS; i++ ) {
// [EN] Joint handles invalid until Init.
// [RU] Дескрипторы суставов недействительны до Init.
		handJoints[i] = INVALID_JOINT;
		elbowJoints[i] = INVALID_JOINT;
		shoulderJoints[i] = INVALID_JOINT;
		dirJoints[i] = INVALID_JOINT;
// [EN] Directions zero, lengths zero, conversions identity.
// [RU] Направления в ноль, длины в ноль, преобразования единичные.
		shoulderForward[i].Zero();
		elbowForward[i].Zero();
		upperArmLength[i] = 0.0f;
		lowerArmLength[i] = 0.0f;
		upperArmToShoulderJoint[i].Identity();
		lowerArmToElbowJoint[i].Identity();
	}
}

/*
================
idIK_Reach::~idIK_Reach
================
*/
// [EN] idIK_Reach destructor: nothing to free.
// [RU] Деструктор idIK_Reach: освобождать нечего.
idIK_Reach::~idIK_Reach() {
}

/*
================
idIK_Reach::Save
================
*/
// [EN] Save: writes the base state and all arm members.
// [RU] Save: записывает состояние базы и все поля рук.
// @param savefile [EN] save writer / [RU] писатель сохранения
void idIK_Reach::Save( idSaveGame *savefile ) const {
// [EN] i: arm index.
// [RU] i: индекс руки.
	int i;
// [EN] Base class state.
// [RU] Состояние базового класса.
	idIK::Save( savefile );

// [EN] Counter and per-arm arrays (full MAX_ARMS length).
// [RU] Счётчики и массивы по рукам (полная длина MAX_ARMS).
	savefile->WriteInt( numArms );
	savefile->WriteInt( enabledArms );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteInt( handJoints[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteInt( elbowJoints[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteInt( shoulderJoints[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteInt( dirJoints[i] );
		
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteVec3( shoulderForward[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteVec3( elbowForward[i] );
		
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteFloat( upperArmLength[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteFloat( lowerArmLength[i] );
		
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteMat3( upperArmToShoulderJoint[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->WriteMat3( lowerArmToElbowJoint[i] );
}

/*
================
idIK_Reach::Restore
================
*/
// [EN] Restore: reads what Save wrote.
// [RU] Restore: читает то, что записал Save.
// @param savefile [EN] save reader / [RU] читатель сохранения
void idIK_Reach::Restore( idRestoreGame *savefile ) {
// [EN] i: arm index.
// [RU] i: индекс руки.
	int i;
// [EN] Base class state.
// [RU] Состояние базового класса.
	idIK::Restore( savefile );

// [EN] Counters and arrays.
// [RU] Счётчики и массивы.
	savefile->ReadInt( numArms );
	savefile->ReadInt( enabledArms );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadInt( (int&)handJoints[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadInt( (int&)elbowJoints[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadInt( (int&)shoulderJoints[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadInt( (int&)dirJoints[i] );
		
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadVec3( shoulderForward[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadVec3( elbowForward[i] );
		
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadFloat( upperArmLength[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadFloat( lowerArmLength[i] );
		
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadMat3( upperArmToShoulderJoint[i] );
	for ( i = 0; i <  MAX_ARMS; i++ )
		savefile->ReadMat3( lowerArmToElbowJoint[i] );
}

/*
================
idIK_Reach::Init
================
*/
// [EN] Init: reads arm joints and geometry.
// [RU] Init: читает суставы рук и геометрию.
// @param self [EN] entity / [RU] сущность
// @param anim [EN] animation name / [RU] имя анимации
// @param modelOffset [EN] model offset / [RU] смещение модели
// @return [EN] true on success / [RU] true при успехе
bool idIK_Reach::Init( idEntity *self, const char *anim, const idVec3 &modelOffset ) {
// [EN] i: arm index.
// [RU] i: индекс руки.
	int i;
// [EN] jointName: joint being looked up.
// [RU] jointName: искомый сустав.
	const char *jointName;
// [EN] trm: unused trace model (a leftover of the original).
// [RU] trm: неиспользуемая модель трассировки (остаток оригинала).
	idTraceModel trm;
// [EN] dir: IK direction / handOrigin, elbowOrigin, shoulderOrigin, dirOrigin: joint positions.
// [RU] dir: направление IK / handOrigin, elbowOrigin, shoulderOrigin, dirOrigin: позиции суставов.
	idVec3 dir, handOrigin, elbowOrigin, shoulderOrigin, dirOrigin;
// [EN] axis: scratch / handAxis, elbowAxis, shoulderAxis: joint orientations.
// [RU] axis: временная / handAxis, elbowAxis, shoulderAxis: ориентации суставов.
	idMat3 axis, handAxis, elbowAxis, shoulderAxis;

// [EN] No entity: fail.
// [RU] Нет сущности: неудача.
	if ( !self ) {
		return false;
	}

// [EN] Number of arms, capped at MAX_ARMS.
// [RU] Число рук, не больше MAX_ARMS.
	numArms = Min( self->spawnArgs.GetInt( "ik_numArms", "0" ), MAX_ARMS );
// [EN] Zero arms is valid.
// [RU] Ноль рук допустим.
	if ( numArms == 0 ) {
		return true;
	}

// [EN] Resolve animation and animator.
// [RU] Найти анимацию и аниматор.
	if ( !idIK::Init( self, anim, modelOffset ) ) {
		return false;
	}

// [EN] Pose buffer like in the walker.
// [RU] Буфер позы, как у ходьбы.
	int numJoints = animator->NumJoints();
	idJointMat *joints = ( idJointMat * )_alloca16( numJoints * sizeof( joints[0] ) );

// [EN] Original comment: create the animation frame used to set up the IK.
// [RU] Комментарий оригинала: создать кадр анимации для настройки IK.
	// create the animation frame used to setup the IK
	gameEdit->ANIM_CreateAnimFrame( animator->ModelHandle(), animator->GetAnim( modifiedAnim )->MD5Anim( 0 ), numJoints, joints, 1, animator->ModelDef()->GetVisualOffset() + modelOffset, animator->RemoveOrigin() );

// [EN] No arms enabled yet.
// [RU] Пока ни одна рука не включена.
	enabledArms = 0;

// [EN] Original comment: get all the joints.
// [RU] Комментарий оригинала: получить все суставы.
	// get all the joints
// [EN] For each arm read "ik_hand1", "ik_elbow1", "ik_shoulder1", "ik_elbowDir1", ...
// [RU] Для каждой руки прочитать "ik_hand1", "ik_elbow1", "ik_shoulder1", "ik_elbowDir1", ...
	for ( i = 0; i < numArms; i++ ) {

// [EN] Hand joint (fatal if missing).
// [RU] Сустав кисти (фатально, если нет).
		jointName = self->spawnArgs.GetString( va( "ik_hand%d", i+1 ) );
		handJoints[i] = animator->GetJointHandle( jointName );
		if ( handJoints[i] == INVALID_JOINT ) {
			gameLocal.Error( "idIK_Reach::Init: invalid hand joint '%s'", jointName );
		}

// [EN] Elbow joint.
// [RU] Сустав локтя.
		jointName = self->spawnArgs.GetString( va( "ik_elbow%d", i+1 ) );
		elbowJoints[i] = animator->GetJointHandle( jointName );
		if ( elbowJoints[i] == INVALID_JOINT ) {
			gameLocal.Error( "idIK_Reach::Init: invalid elbow joint '%s'\n", jointName );
		}

// [EN] Shoulder joint.
// [RU] Сустав плеча.
		jointName = self->spawnArgs.GetString( va( "ik_shoulder%d", i+1 ) );
		shoulderJoints[i] = animator->GetJointHandle( jointName );
		if ( shoulderJoints[i] == INVALID_JOINT ) {
			gameLocal.Error( "idIK_Reach::Init: invalid shoulder joint '%s'\n", jointName );
		}

// [EN] Optional direction joint.
// [RU] Необязательный направляющий сустав.
		jointName = self->spawnArgs.GetString( va( "ik_elbowDir%d", i+1 ) );
		dirJoints[i] = animator->GetJointHandle( jointName );

// [EN] Enable the arm.
// [RU] Включить руку.
		enabledArms |= 1 << i;
	}

// [EN] Original comment: get the arm bone lengths and rotation matrices.
// [RU] Комментарий оригинала: получить длины костей рук и матрицы поворота.
	// get the arm bone lengths and rotation matrices
// [EN] For each arm read the transforms from the pose.
// [RU] Для каждой руки взять трансформации из позы.
	for ( i = 0; i < numArms; i++ ) {

// [EN] Hand transform.
// [RU] Трансформация кисти.
		handAxis = joints[ handJoints[ i ] ].ToMat3();
		handOrigin = joints[ handJoints[ i ] ].ToVec3();

// [EN] Elbow transform.
// [RU] Трансформация локтя.
		elbowAxis = joints[ elbowJoints[ i ] ].ToMat3();
		elbowOrigin = joints[ elbowJoints[ i ] ].ToVec3();

// [EN] Shoulder transform.
// [RU] Трансформация плеча.
		shoulderAxis = joints[ shoulderJoints[ i ] ].ToMat3();
		shoulderOrigin = joints[ shoulderJoints[ i ] ].ToVec3();

// [EN] Original comment: get the IK direction.
// [RU] Комментарий оригинала: получить направление IK.
		// get the IK direction
// [EN] Direction from elbow to the dir joint, or -X by default.
// [RU] Направление от локтя к направляющему суставу, или -X по умолчанию.
		if ( dirJoints[i] != INVALID_JOINT ) {
			dirOrigin = joints[ dirJoints[ i ] ].ToVec3();
			dir = dirOrigin - elbowOrigin;
		} else {
			dir.Set( -1.0f, 0.0f, 0.0f );
		}

// [EN] Direction in shoulder/elbow local space.
// [RU] Направление в локальном пространстве плеча/локтя.
		shoulderForward[i] = dir * shoulderAxis.Transpose();
		elbowForward[i] = dir * elbowAxis.Transpose();

// [EN] Original comment (with the original typo "should"): conversion from upper arm bone axis to shoulder joint axis.
// [RU] Комментарий оригинала (с опечаткой "should"): преобразование от оси кости плеча к оси сустава плеча.
		// conversion from upper arm bone axis to should joint axis
// [EN] Upper arm length and orientation.
// [RU] Длина и ориентация плеча.
		upperArmLength[i] = GetBoneAxis( shoulderOrigin, elbowOrigin, dir, axis );
// [EN] Joint-to-bone conversion.
// [RU] Преобразование сустав-кость.
		upperArmToShoulderJoint[i] = shoulderAxis * axis.Transpose();

// [EN] Original comment: conversion from lower arm bone axis to elbow joint axis.
// [RU] Комментарий оригинала: преобразование от оси кости предплечья к оси сустава локтя.
		// conversion from lower arm bone axis to elbow joint axis
// [EN] Same for the lower arm.
// [RU] То же для предплечья.
		lowerArmLength[i] = GetBoneAxis( elbowOrigin, handOrigin, dir, axis );
		lowerArmToElbowJoint[i] = elbowAxis * axis.Transpose();
	}

// [EN] Ready.
// [RU] Готово.
	initialized = true;

	return true;
}

// [EN] Evaluate: per-frame reach update.
// [RU] Evaluate: обновление дотягивания каждый кадр.
/*
================
idIK_Reach::Evaluate
================
*/
// [EN] Evaluate: traces shoulder->hand against the world, solves the arm IK and applies the joint axes.
// [RU] Evaluate: трассирует плечо->кисть по миру, решает IK руки и применяет оси суставов.
void idIK_Reach::Evaluate( void ) {
// [EN] i: arm index.
// [RU] i: индекс руки.
	int i;
// [EN] World-space origins and bend directions.
// [RU] Мировые позиции и направления изгиба.
	idVec3 modelOrigin, shoulderOrigin, elbowOrigin, handOrigin, shoulderDir, elbowDir;
// [EN] modelAxis: model orientation / axis: temporary.
// [RU] modelAxis: ориентация модели / axis: временная.
	idMat3 modelAxis, axis;
// [EN] Per-arm joint orientations.
// [RU] Ориентации суставов по рукам.
	idMat3 shoulderAxis[MAX_ARMS], elbowAxis[MAX_ARMS];
// [EN] trace: shoulder-to-hand collision.
// [RU] trace: столкновение плечо-кисть.
	trace_t trace;

// [EN] Model frame from the render entity.
// [RU] Система модели из render entity.
	modelOrigin = self->GetRenderEntity()->origin;
	modelAxis = self->GetRenderEntity()->axis;

// [EN] Original comment: solve IK.
// [RU] Комментарий оригинала: решить IK.
	// solve IK
// [EN] For every arm.
// [RU] Для каждой руки.
	for ( i = 0; i < numArms; i++ ) {

// [EN] Original comment: get the position of the shoulder in world space.
// [RU] Комментарий оригинала: получить позицию плеча в мире.
		// get the position of the shoulder in world space
// [EN] Shoulder transform from the animator.
// [RU] Трансформация плеча из аниматора.
		animator->GetJointTransform( shoulderJoints[i], gameLocal.time, shoulderOrigin, axis );
// [EN] To world space.
// [RU] В мировое пространство.
		shoulderOrigin = modelOrigin + shoulderOrigin * modelAxis;
// [EN] Bend direction in world space.
// [RU] Направление изгиба в мире.
		shoulderDir = shoulderForward[i] * axis * modelAxis;

// [EN] Original comment: get the position of the hand in world space.
// [RU] Комментарий оригинала: получить позицию кисти в мире.
		// get the position of the hand in world space
// [EN] Hand transform...
// [RU] Трансформация кисти...
		animator->GetJointTransform( handJoints[i], gameLocal.time, handOrigin, axis );
// [EN] ...to world space.
// [RU] ...в мировое пространство.
		handOrigin = modelOrigin + handOrigin * modelAxis;

// [EN] Original comment: get first collision going from shoulder to hand.
// [RU] Комментарий оригинала: найти первое столкновение на пути плечо-кисть.
		// get first collision going from shoulder to hand
// [EN] Clamp the hand to the first wall.
// [RU] Ограничить кисть первой стеной.
		gameLocal.clip.TracePoint( trace, shoulderOrigin, handOrigin, CONTENTS_SOLID, self );
// [EN] Use the collision point as the new target.
// [RU] Использовать точку столкновения как новую цель.
		handOrigin = trace.endpos;

// [EN] Original comment: get the IK bend direction.
// [RU] Комментарий оригинала: получить направление изгиба IK.
		// get the IK bend direction
// [EN] Elbow transform and bend direction.
// [RU] Трансформация локтя и направление изгиба.
		animator->GetJointTransform( elbowJoints[i], gameLocal.time, elbowOrigin, axis );
		elbowDir = elbowForward[i] * axis * modelAxis;

// [EN] Original comment: solve IK and calculate elbow position.
// [RU] Комментарий оригинала: решить IK и вычислить позицию локтя.
		// solve IK and calculate elbow position
// [EN] elbowOrigin is overwritten with the solved position.
// [RU] elbowOrigin перезаписывается решённой позицией.
		SolveTwoBones( shoulderOrigin, handOrigin, elbowDir, upperArmLength[i], lowerArmLength[i], elbowOrigin );

// [EN] Debug lines.
// [RU] Отладочные линии.
		if ( ik_debug.GetBool() ) {
			gameRenderWorld->DebugLine( colorCyan, shoulderOrigin, elbowOrigin );
			gameRenderWorld->DebugLine( colorRed, elbowOrigin, handOrigin );
			gameRenderWorld->DebugLine( colorYellow, elbowOrigin, elbowOrigin + elbowDir );
			gameRenderWorld->DebugLine( colorGreen, elbowOrigin, elbowOrigin + shoulderDir );
		}

// [EN] Original comment: get the axis for the shoulder joint.
// [RU] Комментарий оригинала: получить ось сустава плеча.
		// get the axis for the shoulder joint
// [EN] Orientation of the solved upper arm.
// [RU] Ориентация решённого плеча.
		GetBoneAxis( shoulderOrigin, elbowOrigin, shoulderDir, axis );
// [EN] Convert to joint local space.
// [RU] Перевести в локальное пространство сустава.
		shoulderAxis[i] = upperArmToShoulderJoint[i] * ( axis * modelAxis.Transpose() );

// [EN] Original comment: get the axis for the elbow joint.
// [RU] Комментарий оригинала: получить ось сустава локтя.
		// get the axis for the elbow joint
// [EN] Same for the lower arm.
// [RU] То же для предплечья.
		GetBoneAxis( elbowOrigin, handOrigin, elbowDir, axis );
		elbowAxis[i] = lowerArmToElbowJoint[i] * ( axis * modelAxis.Transpose() );
	}

// [EN] Apply the solved orientations to the joints.
// [RU] Применить решённые ориентации к суставам.
	for ( i = 0; i < numArms; i++ ) {
		animator->SetJointAxis( shoulderJoints[i], JOINTMOD_WORLD_OVERRIDE, shoulderAxis[i] );
		animator->SetJointAxis( elbowJoints[i], JOINTMOD_WORLD_OVERRIDE, elbowAxis[i] );
	}

// [EN] Active now.
// [RU] Теперь активно.
	ik_activate = true;
}

/*
================
idIK_Reach::ClearJointMods
================
*/
// [EN] ClearJointMods: removes the arm modifications.
// [RU] ClearJointMods: снимает изменения рук.
void idIK_Reach::ClearJointMods( void ) {
// [EN] i: arm index.
// [RU] i: индекс руки.
	int i;

// [EN] Nothing to do if inactive.
// [RU] Нечего делать, если неактивно.
	if ( !self || !ik_activate ) {
		return;
	}

// [EN] Reset shoulder, elbow and hand.
// [RU] Сбросить плечо, локоть и кисть.
	for ( i = 0; i < numArms; i++ ) {
		animator->SetJointAxis( shoulderJoints[i], JOINTMOD_NONE, mat3_identity );
		animator->SetJointAxis( elbowJoints[i], JOINTMOD_NONE, mat3_identity );
		animator->SetJointAxis( handJoints[i], JOINTMOD_NONE, mat3_identity );
	}

// [EN] Inactive.
// [RU] Неактивно.
	ik_activate = false;
}
