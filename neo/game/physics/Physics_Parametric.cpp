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

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

/*
===============================================================================
[EN] File overview: implementation of idPhysics_Parametric, the parametric
     (kinematic) physics model declared in Physics_Parametric.h. The object
     follows time-based curves instead of simulating forces; the two state
     helpers (SavePState/RestorePState) serialize a parametricPState_t and are
     shared by Save/Restore and the in-memory SaveState/RestoreState snapshot.
[RU] Обзор файла: реализация idPhysics_Parametric — параметрической
     (кинематической) физической модели из Physics_Parametric.h. Объект
     следует кривым от времени вместо симуляции сил; два вспомогательных
     метода (SavePState/RestorePState) сериализуют parametricPState_t и
     используются в Save/Restore и в снимке SaveState/RestoreState.
===============================================================================
*/
// [EN] Registers the class in the Doom 3 class system: base class is idPhysics_Base, this class is idPhysics_Parametric (macro untouched).
// [RU] Регистрирует класс в системе классов Doom 3: базовый класс idPhysics_Base, этот класс idPhysics_Parametric (макрос не изменён).
CLASS_DECLARATION( idPhysics_Base, idPhysics_Parametric )
END_CLASS


/*
================
idPhysics_Parametric::Activate
================
*/
/*
================
[EN] Wakes the physics object: clears the rest marker so the object counts as moving and asks the owning entity to become active for physics thinking.
[RU] Будит физический объект: сбрасывает отметку покоя, так что объект снова считается движущимся, и просит сущность-владельца активировать физический тик.
================
*/
void idPhysics_Parametric::Activate( void ) {
// [EN] atRest = -1 marks the object as not sleeping.
// [RU] atRest = -1 помечает объект как не спящий.
	current.atRest = -1;
// [EN] TH_PHYSICS is the entity think flag that makes the entity run physics evaluation every frame.
// [RU] TH_PHYSICS — флаг размышления сущности, заставляющий её каждый кадр выполнять физику.
	self->BecomeActive( TH_PHYSICS );
}

/*
================
idPhysics_Parametric::TestIfAtRest
================
*/
/*
================
[EN] Checks whether every motion source (position and angle extrapolation/interpolation, spline) has finished; when all are done the object should go to rest.
[RU] Проверяет, завершены ли все источники движения (экстраполяция/интерполяция положения и углов, сплайн); когда всё завершено, объект должен уснуть.
@return [EN] True when no curve can move the object any more. [RU] True, когда ни одна кривая больше не может двигать объект.
================
*/
bool idPhysics_Parametric::TestIfAtRest( void ) const {

// [EN] Fast path: both extrapolations are EXTRAPOLATION_NONE (ignoring the NOSTOP bit),
// [EN] both interpolations have zero duration and there is no spline - so there is
// [EN] nothing configured that could move the object and it is immediately 'at rest'.
// [RU] Быстрый путь: обе экстраполяции имеют тип EXTRAPOLATION_NONE (бит NOSTOP игнорируется),
// [RU] у обеих интерполяций нулевая длительность и сплайна нет — значит, ничего, что могло бы
// [RU] двигать объект, не настроено, и он сразу считается «в покое».
	if ( ( current.linearExtrapolation.GetExtrapolationType() & ~EXTRAPOLATION_NOSTOP ) == EXTRAPOLATION_NONE &&
			( current.angularExtrapolation.GetExtrapolationType() & ~EXTRAPOLATION_NOSTOP ) == EXTRAPOLATION_NONE &&
				current.linearInterpolation.GetDuration() == 0 &&
					current.angularInterpolation.GetDuration() == 0 &&
						current.spline == NULL ) {
		return true;
	}

// [EN] Otherwise every curve is asked at the current physics time whether it is done;
// [EN] the first one still running means the object keeps moving (return false).
// [EN] Note: a spline is checked only when it exists.
// [RU] Иначе каждая кривая опрашивается на текущем физическом времени, завершена ли она;
// [RU] первая ещё работающая кривая означает, что объект продолжает двигаться (return false).
// [RU] Примечание: сплайн проверяется только если он задан.
	if ( !current.linearExtrapolation.IsDone( current.time ) ) {
		return false;
	}

// [EN] Angular extrapolation still running -> not at rest.
// [RU] Угловая экстраполяция ещё работает -> не в покое.
	if ( !current.angularExtrapolation.IsDone( current.time ) ) {
		return false;
	}

// [EN] Linear interpolation still running -> not at rest.
// [RU] Линейная интерполяция ещё работает -> не в покое.
	if ( !current.linearInterpolation.IsDone( current.time ) ) {
		return false;
	}

// [EN] Angular interpolation still running -> not at rest.
// [RU] Угловая интерполяция ещё работает -> не в покое.
	if ( !current.angularInterpolation.IsDone( current.time ) ) {
		return false;
	}

// [EN] Spline path still running -> not at rest (closed splines never finish and keep the object moving).
// [RU] Сплайн-путь ещё работает -> не в покое (замкнутые сплайны никогда не заканчиваются и объект продолжает двигаться).
	if ( current.spline != NULL && !current.spline->IsDone( current.time ) ) {
		return false;
	}

	return true;
}

/*
================
idPhysics_Parametric::Rest
================
*/
/*
================
[EN] Puts the object to sleep: stores the current game time as the rest start time and lets the entity become inactive for physics.
[RU] Усыпляет объект: сохраняет текущее игровое время как время начала покоя и позволяет сущности перестать тикать физику.
================
*/
void idPhysics_Parametric::Rest( void ) {
// [EN] Note: uses gameLocal.time (global game clock), not the endTimeMSec passed to Evaluate.
// [RU] Примечание: используется gameLocal.time (глобальные игровые часы), а не endTimeMSec из Evaluate.
	current.atRest = gameLocal.time;
// [EN] Removes the physics think flag until something calls Activate() again.
// [RU] Снимает флаг физического размышления, пока что-нибудь снова не вызовет Activate().
	self->BecomeInactive( TH_PHYSICS );
}

/*
================
idPhysics_Parametric::idPhysics_Parametric
================
*/
/*
================
[EN] Constructor: initializes the current state to the identity pose with all curves disabled (EXTRAPOLATION_NONE), copies it to saved, clears pusher/master data and zeroes the push trace.
[RU] Конструктор: инициализирует текущее состояние единичным положением с отключёнными кривыми (EXTRAPOLATION_NONE), копирует его в saved, сбрасывает данные pusher/мастера и обнуляет trace толчка.
================
*/
idPhysics_Parametric::idPhysics_Parametric( void ) {

// [EN] State initialization: current time, 'not at rest' marker and default orientation flags.
// [RU] Инициализация состояния: текущее время, отметка «не в покое» и флаги ориентации по умолчанию.
	current.time = gameLocal.time;
	current.atRest = -1;
	current.useSplineAngles = false;
// [EN] Identity pose: zero origin/angles, identity axis, zero local origin/angles.
// [RU] Единичное положение: нулевые origin/angles, единичная ось, нулевые локальные origin/angles.
	current.origin.Zero();
	current.angles.Zero();
	current.axis.Identity();
	current.localOrigin.Zero();
	current.localAngles.Zero();
// [EN] All four motion curves are initialized in their inactive form: extrapolations use
// [EN] EXTRAPOLATION_NONE and interpolations have zero times/zero vectors, so nothing moves.
// [RU] Все четыре кривые движения инициализируются в неактивной форме: экстраполяции с
// [RU] EXTRAPOLATION_NONE, интерполяции с нулевыми временами и векторами, так что ничего не движется.
	current.linearExtrapolation.Init( 0, 0, vec3_zero, vec3_zero, vec3_zero, EXTRAPOLATION_NONE );
	current.angularExtrapolation.Init( 0, 0, ang_zero, ang_zero, ang_zero, EXTRAPOLATION_NONE );
	current.linearInterpolation.Init( 0, 0, 0, 0, vec3_zero, vec3_zero );
	current.angularInterpolation.Init( 0, 0, 0, 0, ang_zero, ang_zero );
// [EN] No spline yet; splineInterpolate gets dummy non-zero values (0,1,1,2, 0..0) that are unused while spline is NULL.
// [RU] Сплайна пока нет; splineInterpolate получает фиктивные ненулевые значения (0,1,1,2, 0..0), которые не используются, пока spline == NULL.
	current.spline = NULL;
	current.splineInterpolate.Init( 0, 1, 1, 2, 0, 0 );

// [EN] saved is a full struct copy of current (the spline pointer is copied too, but is NULL here).
// [RU] saved — полная копия структуры current (указатель на сплайн тоже копируется, но здесь он NULL).
	saved = current;

// [EN] Runtime flags: pusher disabled, no push flags, no clip model, not blocked; pushResults is cleared.
// [RU] Рабочие флаги: pusher выключен, флагов толчка нет, clip-модели нет, блокировки нет; pushResults обнуляется.
	isPusher = false;
	pushFlags = 0;
	clipModel = NULL;
	isBlocked = false;
	memset( &pushResults, 0, sizeof( pushResults ) );

// [EN] Master attachment starts disabled; isOrientated is false as well.
// [RU] Привязка к мастеру изначально выключена; isOrientated тоже false.
	hasMaster = false;
	isOrientated = false;
}

/*
================
idPhysics_Parametric::~idPhysics_Parametric
================
*/
/*
================
[EN] Destructor: frees the resources owned by this physics object - the clip model and the current spline. The saved state only aliases the spline pointer, so it must not be deleted separately.
[RU] Деструктор: освобождает ресурсы, принадлежащие физическому объекту — clip-модель и текущий сплайн. Состояние saved лишь повторяет указатель на сплайн, поэтому отдельно его удалять нельзя.
================
*/
idPhysics_Parametric::~idPhysics_Parametric( void ) {
// [EN] Delete the clip model if SetClipModel provided one.
// [RU] Удаляет clip-модель, если она была задана через SetClipModel.
	if ( clipModel != NULL ) {
		delete clipModel;
		clipModel = NULL;
	}
// [EN] Delete the spline path if SetSpline provided one (ownership is transferred to physics).
// [RU] Удаляет сплайн-путь, если он был задан через SetSpline (владение передаётся физике).
	if ( current.spline != NULL ) {
		delete current.spline;
		current.spline = NULL;
	}
}

/*
================
idPhysics_Parametric_SavePState
================
*/
/*
================
[EN] Free helper (global namespace, original design): writes one parametricPState_t (kinematic clock, pose and all curve parameters) into the savegame. The spline pointer itself is not saved - the owning entity saves the spline.
[RU] Свободная функция (глобальное пространство имён, так в оригинале): записывает один parametricPState_t (физические часы, положение и параметры всех кривых) в сохранение игры. Сам указатель на сплайн не сохраняется — сплайн сохраняет сущность-владелец.
@param savefile [EN] Savegame writer to append the state fields to. [RU] Файл сохранения, в который дописываются поля состояния.
@param state [EN] State structure to serialize (current or saved). [RU] Сериализуемая структура состояния (current или saved).
================
*/
void idPhysics_Parametric_SavePState( idSaveGame *savefile, const parametricPState_t &state ) {
// [EN] Fixed state part: physics time, rest marker, spline-angle flag and the local/world pose.
// [RU] Фиксированная часть состояния: время физики, отметка покоя, флаг углов сплайна и локальное/мировое положение.
	savefile->WriteInt( state.time );
	savefile->WriteInt( state.atRest );
	savefile->WriteBool( state.useSplineAngles );
	savefile->WriteVec3( state.origin );
	savefile->WriteAngles( state.angles );
	savefile->WriteMat3( state.axis );
	savefile->WriteVec3( state.localOrigin );
	savefile->WriteAngles( state.localAngles );

// [EN] Linear extrapolation: type, start time, duration, start value, base speed and speed.
// [RU] Линейная экстраполяция: тип, время старта, длительность, начальное значение, базовая скорость и скорость.
	savefile->WriteInt( (int)state.linearExtrapolation.GetExtrapolationType() );
	savefile->WriteFloat( state.linearExtrapolation.GetStartTime() );
	savefile->WriteFloat( state.linearExtrapolation.GetDuration() );
	savefile->WriteVec3( state.linearExtrapolation.GetStartValue() );
	savefile->WriteVec3( state.linearExtrapolation.GetBaseSpeed() );
	savefile->WriteVec3( state.linearExtrapolation.GetSpeed() );

// [EN] Angular extrapolation: same set of parameters but as angles (degrees).
// [RU] Угловая экстраполяция: тот же набор параметров, но в углах (градусах).
	savefile->WriteInt( (int)state.angularExtrapolation.GetExtrapolationType() );
	savefile->WriteFloat( state.angularExtrapolation.GetStartTime() );
	savefile->WriteFloat( state.angularExtrapolation.GetDuration() );
	savefile->WriteAngles( state.angularExtrapolation.GetStartValue() );
	savefile->WriteAngles( state.angularExtrapolation.GetBaseSpeed() );
	savefile->WriteAngles( state.angularExtrapolation.GetSpeed() );

// [EN] Linear interpolation: start time, accel, decel, duration and start/end positions (note the order accel before decel).
// [RU] Линейная интерполяция: время старта, разгон, торможение, длительность и начальная/конечная позиции (порядок: разгон перед торможением).
	savefile->WriteFloat( state.linearInterpolation.GetStartTime() );
	savefile->WriteFloat( state.linearInterpolation.GetAcceleration() );
	savefile->WriteFloat( state.linearInterpolation.GetDeceleration() );
	savefile->WriteFloat( state.linearInterpolation.GetDuration() );
	savefile->WriteVec3( state.linearInterpolation.GetStartValue() );
	savefile->WriteVec3( state.linearInterpolation.GetEndValue() );

// [EN] Angular interpolation: start time, accel, decel, duration and start/end angles.
// [RU] Угловая интерполяция: время старта, разгон, торможение, длительность и начальные/конечные углы.
	savefile->WriteFloat( state.angularInterpolation.GetStartTime() );
	savefile->WriteFloat( state.angularInterpolation.GetAcceleration() );
	savefile->WriteFloat( state.angularInterpolation.GetDeceleration() );
	savefile->WriteFloat( state.angularInterpolation.GetDuration() );
	savefile->WriteAngles( state.angularInterpolation.GetStartValue() );
	savefile->WriteAngles( state.angularInterpolation.GetEndValue() );

// [EN] Existing remark translated: the spline itself is handled (saved/restored) by the owner entity, not here.
// [RU] Перевод исходного комментария: сам сплайн сохраняет/восстанавливает сущность-владелец, а не этот код.
	// spline is handled by owner

// [EN] Spline distance interpolation: start time, accel, duration and decel, then scalar start/end values (0 and spline length). Order here differs from the other curves: duration is written before deceleration, and RestorePState reads the same order.
// [RU] Интерполяция расстояния по сплайну: время старта, разгон, длительность и торможение, затем скалярные начальное/конечное значения (0 и длина сплайна). Порядок здесь отличается от других кривых: длительность пишется перед торможением, и RestorePState читает в том же порядке.
	savefile->WriteFloat( state.splineInterpolate.GetStartTime() );
	savefile->WriteFloat( state.splineInterpolate.GetAcceleration() );
	savefile->WriteFloat( state.splineInterpolate.GetDuration() );
	savefile->WriteFloat( state.splineInterpolate.GetDeceleration() );
	savefile->WriteFloat( state.splineInterpolate.GetStartValue() );
	savefile->WriteFloat( state.splineInterpolate.GetEndValue() );
}

/*
================
idPhysics_Parametric_RestorePState
================
*/
/*
================
[EN] Free helper (global namespace, original design): reads one parametricPState_t exactly in the order written by idPhysics_Parametric_SavePState and re-initializes all curves through Init().
[RU] Свободная функция (глобальное пространство имён, так в оригинале): читает один parametricPState_t точно в порядке записи idPhysics_Parametric_SavePState и заново инициализирует все кривые через Init().
@param savefile [EN] Savegame reader positioned at the start of the state data. [RU] Читатель сохранения, установленный на начало данных состояния.
@param state [EN] State structure to fill (current or saved). [RU] Заполняемая структура состояния (current или saved).
================
*/
void idPhysics_Parametric_RestorePState( idRestoreGame *savefile, parametricPState_t &state ) {
// [EN] etype: temporary extrapolation type read from the file and passed to Init().
// [RU] etype: временный тип экстраполяции, читаемый из файла и передаваемый в Init().
	extrapolation_t etype;
// [EN] startTime, duration, accelTime, decelTime: time parameters in milliseconds; startValue, endValue: scalar values for splineInterpolate (distance along spline).
// [RU] startTime, duration, accelTime, decelTime: временные параметры в миллисекундах; startValue, endValue: скалярные значения для splineInterpolate (расстояние вдоль сплайна).
	float startTime, duration, accelTime, decelTime, startValue, endValue;
// [EN] linearStartValue, linearBaseSpeed, linearSpeed: vectors for the linear extrapolation; startPos, endPos: interpolation endpoints (world units).
// [RU] linearStartValue, linearBaseSpeed, linearSpeed: векторы линейной экстраполяции; startPos, endPos: концы интерполяции (мировые юниты).
	idVec3 linearStartValue, linearBaseSpeed, linearSpeed, startPos, endPos;
// [EN] angularStartValue, angularBaseSpeed, angularSpeed: angles/speeds for the angular extrapolation; startAng, endAng: interpolation endpoints (degrees).
// [RU] angularStartValue, angularBaseSpeed, angularSpeed: углы/скорости угловой экстраполяции; startAng, endAng: концы интерполяции (градусы).
	idAngles angularStartValue, angularBaseSpeed, angularSpeed, startAng, endAng;

// [EN] Fixed state part, mirroring the first writes in SavePState.
// [RU] Фиксированная часть состояния, зеркально первым записям SavePState.
	savefile->ReadInt( state.time );
	savefile->ReadInt( state.atRest );
	savefile->ReadBool( state.useSplineAngles );
	savefile->ReadVec3( state.origin );
	savefile->ReadAngles( state.angles );
	savefile->ReadMat3( state.axis );
	savefile->ReadVec3( state.localOrigin );
	savefile->ReadAngles( state.localAngles );

// [EN] Linear extrapolation block: read type/time/value fields and rebuild the curve with Init().
// [RU] Блок линейной экстраполяции: читаем тип/время/значения и пересобираем кривую через Init().
	savefile->ReadInt( (int &)etype );
	savefile->ReadFloat( startTime );
	savefile->ReadFloat( duration );
	savefile->ReadVec3( linearStartValue );
	savefile->ReadVec3( linearBaseSpeed );
	savefile->ReadVec3( linearSpeed );

	state.linearExtrapolation.Init( startTime, duration, linearStartValue, linearBaseSpeed, linearSpeed, etype );

// [EN] Angular extrapolation block: same fields as angles, then Init().
// [RU] Блок угловой экстраполяции: те же поля в виде углов, затем Init().
	savefile->ReadInt( (int &)etype );
	savefile->ReadFloat( startTime );
	savefile->ReadFloat( duration );
	savefile->ReadAngles( angularStartValue );
	savefile->ReadAngles( angularBaseSpeed );
	savefile->ReadAngles( angularSpeed );

	state.angularExtrapolation.Init( startTime, duration, angularStartValue, angularBaseSpeed, angularSpeed, etype );

// [EN] Linear interpolation block: start/accel/decel/duration and two positions, then Init().
// [RU] Блок линейной интерполяции: старт/разгон/торможение/длительность и две позиции, затем Init().
	savefile->ReadFloat( startTime );
	savefile->ReadFloat( accelTime );
	savefile->ReadFloat( decelTime );
	savefile->ReadFloat( duration );
	savefile->ReadVec3( startPos );
	savefile->ReadVec3( endPos );

	state.linearInterpolation.Init( startTime, accelTime, decelTime, duration, startPos, endPos );

// [EN] Angular interpolation block: same times and two orientations, then Init().
// [RU] Блок угловой интерполяции: те же времена и две ориентации, затем Init().
	savefile->ReadFloat( startTime );
	savefile->ReadFloat( accelTime );
	savefile->ReadFloat( decelTime );
	savefile->ReadFloat( duration );
	savefile->ReadAngles( startAng );
	savefile->ReadAngles( endAng );

	state.angularInterpolation.Init( startTime, accelTime, decelTime, duration, startAng, endAng );

// [EN] Existing remark translated: the spline is handled by the owner entity.
// [RU] Перевод исходного комментария: сплайн обрабатывается сущностью-владельцем.
	// spline is handled by owner

// [EN] Spline distance interpolation block: start, accel, duration, decel and scalar start/end values (matching SavePState's order).
// [RU] Блок интерполяции расстояния по сплайну: старт, разгон, длительность, торможение и скалярные начальное/конечное значения (порядок совпадает с SavePState).
	savefile->ReadFloat( startTime );
	savefile->ReadFloat( accelTime );
	savefile->ReadFloat( duration );
	savefile->ReadFloat( decelTime );
	savefile->ReadFloat( startValue );
	savefile->ReadFloat( endValue );

	state.splineInterpolate.Init( startTime, accelTime, decelTime, duration, startValue, endValue );
}

/*
================
idPhysics_Parametric::Save
================
*/
/*
================
[EN] Saves the whole physics object into a savegame: current and saved parametric states, pusher settings, clip model reference, last push trace and master flags.
[RU] Сохраняет весь физический объект в сохранение игры: состояния current и saved, настройки pusher, ссылку на clip-модель, последний trace толчка и флаги мастера.
@param savefile [EN] Savegame writer. [RU] Писатель файла сохранения.
================
*/
void idPhysics_Parametric::Save( idSaveGame *savefile ) const {

// [EN] Both the live state and the rollback snapshot are serialized with the same helper.
// [RU] И текущее состояние, и снимок отката сериализуются одним и тем же помощником.
	idPhysics_Parametric_SavePState( savefile, current );
	idPhysics_Parametric_SavePState( savefile, saved );

// [EN] Pusher state and the clip model itself (WriteClipModel stores an index/reference handled by the save system).
// [RU] Состояние pusher и сама clip-модель (WriteClipModel сохраняет индекс/ссылку, обрабатываемую системой сохранений).
	savefile->WriteBool( isPusher );
	savefile->WriteClipModel( clipModel );
	savefile->WriteInt( pushFlags );

// [EN] Result of the last pusher move and the blocked flag.
// [RU] Результат последнего толчка и флаг блокировки.
	savefile->WriteTrace( pushResults );
	savefile->WriteBool( isBlocked );

// [EN] Master attachment flags.
// [RU] Флаги привязки к мастеру.
	savefile->WriteBool( hasMaster );
	savefile->WriteBool( isOrientated );
}

/*
================
idPhysics_Parametric::Restore
================
*/
/*
================
[EN] Restores everything written by Save(): both parametric states, clip model reference, pusher/blocked state, push trace and master flags.
[RU] Восстанавливает всё, что записал Save(): оба параметрических состояния, ссылку на clip-модель, состояние pusher/blocked, trace толчка и флаги мастера.
@param savefile [EN] Savegame reader. [RU] Читатель файла сохранения.
================
*/
void idPhysics_Parametric::Restore( idRestoreGame *savefile ) {

// [EN] Read back the live state and the saved snapshot in the same order as Save().
// [RU] Читаем текущее состояние и снимок saved в том же порядке, что и Save().
	idPhysics_Parametric_RestorePState( savefile, current );
	idPhysics_Parametric_RestorePState( savefile, saved );

// [EN] Pusher flags, clip model reference and push flags.
// [RU] Флаги pusher, ссылка на clip-модель и флаги толчка.
	savefile->ReadBool( isPusher );
	savefile->ReadClipModel( clipModel );
	savefile->ReadInt( pushFlags );

// [EN] Last push trace and blocked flag.
// [RU] Последний trace толчка и флаг блокировки.
	savefile->ReadTrace( pushResults );
	savefile->ReadBool( isBlocked );

// [EN] Master attachment flags.
// [RU] Флаги привязки к мастеру.
	savefile->ReadBool( hasMaster );
	savefile->ReadBool( isOrientated );
}

/*
================
idPhysics_Parametric::SetPusher
================
*/
/*
================
[EN] Enables pusher mode: from now on Evaluate() calls ClipPush to move entities out of the way and blocks the motion if something cannot be pushed.
[RU] Включает режим pusher: с этого момента Evaluate() вызывает ClipPush, чтобы расталкивать сущности на пути, и блокирует движение, если что-то не удаётся сдвинуть.
@param flags [EN] PUSHFL_* bitmask forwarded to gameLocal.push.ClipPush. [RU] Битовая маска PUSHFL_*, передаваемая в gameLocal.push.ClipPush.
================
*/
void idPhysics_Parametric::SetPusher( int flags ) {
// [EN] A clip model is required to push: the original asserts and does not create one automatically.
// [RU] Для толчка нужна clip-модель: оригинал проверяет assert и сам её не создаёт.
	assert( clipModel );
	isPusher = true;
	pushFlags = flags;
}

/*
================
idPhysics_Parametric::IsPusher
================
*/
/*
================
[EN] Returns true when pusher mode was enabled by SetPusher().
[RU] Возвращает true, когда режим pusher включён через SetPusher().
@return [EN] isPusher flag. [RU] Флаг isPusher.
================
*/
bool idPhysics_Parametric::IsPusher( void ) const {
	return isPusher;
}

/*
================
idPhysics_Parametric::SetLinearExtrapolation
================
*/
/*
================
[EN] Configures the position motion from an idExtrapolate formula; resets the physics clock to gameLocal.time, places localOrigin at base and wakes the object. Angular motion and interpolation are left untouched.
[RU] Настраивает движение положения формулой idExtrapolate; сбрасывает физические часы в gameLocal.time, ставит localOrigin в base и будит объект. Угловое движение и интерполяция не затрагиваются.
@param type [EN] Extrapolation formula flags (EXTRAPOLATION_*), optionally with NOSTOP. [RU] Флаги формулы экстраполяции (EXTRAPOLATION_*), при необходимости с NOSTOP.
@param time [EN] Motion start time in milliseconds. [RU] Время старта движения в миллисекундах.
@param duration [EN] Motion duration in milliseconds (0 with NOSTOP for endless linear motion). [RU] Длительность движения в миллисекундах (0 с NOSTOP для бесконечного линейного движения).
@param base [EN] Start local origin in world units. [RU] Начальное локальное положение в мировых юнитах.
@param speed [EN] Speed vector in units per second. [RU] Вектор скорости в юнитах в секунду.
@param baseSpeed [EN] Base speed vector in units per second. [RU] Базовый вектор скорости в юнитах в секунду.
================
*/
void idPhysics_Parametric::SetLinearExtrapolation( extrapolation_t type, int time, int duration, const idVec3 &base, const idVec3 &speed, const idVec3 &baseSpeed ) {
// [EN] Keep current.time on the global game clock before re-initializing the curve.
// [RU] Синхронизируем current.time с глобальными игровыми часами перед переинициализацией кривой.
	current.time = gameLocal.time;
// [EN] Parameter order of Init is (startTime, duration, startValue, baseSpeed, speed, type).
// [RU] Порядок параметров Init: (startTime, duration, startValue, baseSpeed, speed, type).
	current.linearExtrapolation.Init( time, duration, base, baseSpeed, speed, type );
	current.localOrigin = base;
	Activate();
}

/*
================
idPhysics_Parametric::SetAngularExtrapolation
================
*/
/*
================
[EN] Configures the orientation motion from an idExtrapolate formula; resets current.time to gameLocal.time, sets localAngles to base and wakes the object. Position and interpolation are left untouched.
[RU] Настраивает движение ориентации формулой idExtrapolate; сбрасывает current.time в gameLocal.time, ставит localAngles в base и будит объект. Положение и интерполяция не затрагиваются.
@param type [EN] Extrapolation formula flags for angles, optionally with NOSTOP. [RU] Флаги формулы экстраполяции для углов, при необходимости с NOSTOP.
@param time [EN] Rotation start time in milliseconds. [RU] Время старта вращения в миллисекундах.
@param duration [EN] Rotation duration in milliseconds. [RU] Длительность вращения в миллисекундах.
@param base [EN] Start local angles in degrees. [RU] Начальные локальные углы в градусах.
@param speed [EN] Angular speed in degrees per second. [RU] Угловая скорость в градусах в секунду.
@param baseSpeed [EN] Base angular speed in degrees per second. [RU] Базовая угловая скорость в градусах в секунду.
================
*/
void idPhysics_Parametric::SetAngularExtrapolation( extrapolation_t type, int time, int duration, const idAngles &base, const idAngles &speed, const idAngles &baseSpeed ) {
	current.time = gameLocal.time;
	current.angularExtrapolation.Init( time, duration, base, baseSpeed, speed, type );
	current.localAngles = base;
	Activate();
}

/*
================
idPhysics_Parametric::GetLinearExtrapolationType
================
*/
/*
================
[EN] Returns the extrapolation type flags of the linear (position) curve.
[RU] Возвращает флаги типа линейной (позиционной) кривой.
@return [EN] Current EXTRAPOLATION_* flags of linearExtrapolation. [RU] Текущие флаги EXTRAPOLATION_* у linearExtrapolation.
================
*/
extrapolation_t idPhysics_Parametric::GetLinearExtrapolationType( void ) const {
	return current.linearExtrapolation.GetExtrapolationType();
}

/*
================
idPhysics_Parametric::GetAngularExtrapolationType
================
*/
/*
================
[EN] Returns the extrapolation type flags of the angular (orientation) curve.
[RU] Возвращает флаги типа угловой (ориентационной) кривой.
@return [EN] Current EXTRAPOLATION_* flags of angularExtrapolation. [RU] Текущие флаги EXTRAPOLATION_* у angularExtrapolation.
================
*/
extrapolation_t idPhysics_Parametric::GetAngularExtrapolationType( void ) const {
	return current.angularExtrapolation.GetExtrapolationType();
}

/*
================
idPhysics_Parametric::SetLinearInterpolation
================
*/
/*
================
[EN] Starts an accel/decel linear move from startPos to endPos over duration; while duration != 0 this interpolation is used instead of linearExtrapolation (unless a spline is set). Sets localOrigin to startPos, wakes the object.
[RU] Запускает линейное перемещение от startPos к endPos за duration с разгоном/торможением; пока duration != 0, используется эта интерполяция вместо linearExtrapolation (если не задан сплайн). Ставит localOrigin в startPos и будит объект.
@param time [EN] Start time in milliseconds. [RU] Время старта в миллисекундах.
@param accelTime [EN] Acceleration ramp in milliseconds. [RU] Разгон в миллисекундах.
@param decelTime [EN] Deceleration ramp in milliseconds. [RU] Торможение в миллисекундах.
@param duration [EN] Total duration in milliseconds (0 disables the interpolation). [RU] Полная длительность в миллисекундах (0 отключает интерполяцию).
@param startPos [EN] Starting local origin in world units. [RU] Начальное локальное положение в мировых юнитах.
@param endPos [EN] Ending local origin in world units. [RU] Конечное локальное положение в мировых юнитах.
================
*/
void idPhysics_Parametric::SetLinearInterpolation( int time, int accelTime, int decelTime, int duration, const idVec3 &startPos, const idVec3 &endPos ) {
	current.time = gameLocal.time;
	current.linearInterpolation.Init( time, accelTime, decelTime, duration, startPos, endPos );
	current.localOrigin = startPos;
	Activate();
}

/*
================
idPhysics_Parametric::SetAngularInterpolation
================
*/
/*
================
[EN] Starts an accel/decel angular interpolation from startAng to endAng over duration; while duration != 0 it replaces angularExtrapolation in Evaluate. Sets localAngles to startAng and wakes the object.
[RU] Запускает угловую интерполяцию от startAng к endAng за duration с разгоном/торможением; пока duration != 0, она заменяет angularExtrapolation в Evaluate. Ставит localAngles в startAng и будит объект.
@param time [EN] Start time in milliseconds. [RU] Время старта в миллисекундах.
@param accelTime [EN] Acceleration ramp in milliseconds. [RU] Разгон в миллисекундах.
@param decelTime [EN] Deceleration ramp in milliseconds. [RU] Торможение в миллисекундах.
@param duration [EN] Total duration in milliseconds (0 disables the interpolation). [RU] Полная длительность в миллисекундах (0 отключает интерполяцию).
@param startAng [EN] Starting local angles in degrees. [RU] Начальные локальные углы в градусах.
@param endAng [EN] Ending local angles in degrees. [RU] Конечные локальные углы в градусах.
================
*/
void idPhysics_Parametric::SetAngularInterpolation( int time, int accelTime, int decelTime, int duration, const idAngles &startAng, const idAngles &endAng ) {
	current.time = gameLocal.time;
	current.angularInterpolation.Init( time, accelTime, decelTime, duration, startAng, endAng );
	current.localAngles = startAng;
	Activate();
}

/*
================
idPhysics_Parametric::SetSpline
================
*/
/*
================
[EN] Installs a spline path (taking ownership and deleting any previous spline), initializes the distance interpolation over the spline's time span and length, stores the spline-angles option and wakes the object. NULL removes the current spline.
[RU] Устанавливает сплайн-путь (забирая владение и удаляя предыдущий сплайн), инициализирует интерполяцию расстояния по диапазону времени и длине сплайна, сохраняет флаг углов сплайна и будит объект. NULL убирает текущий сплайн.
@param spline [EN] New spline (ownership transferred; may be NULL). [RU] Новый сплайн (владение передаётся; может быть NULL).
@param accelTime [EN] Acceleration ramp along the spline in milliseconds. [RU] Разгон при движении по сплайну в миллисекундах.
@param decelTime [EN] Deceleration ramp along the spline in milliseconds. [RU] Торможение при движении по сплайну в миллисекундах.
@param useSplineAngles [EN] If true, orient the object along the spline tangent. [RU] Если true, ориентировать объект по касательной сплайна.
================
*/
void idPhysics_Parametric::SetSpline( idCurve_Spline<idVec3> *spline, int accelTime, int decelTime, bool useSplineAngles ) {
// [EN] Delete the previous spline; the physics object owns it.
// [RU] Удаляет предыдущий сплайн; физический объект им владеет.
	if ( current.spline != NULL ) {
		delete current.spline;
		current.spline = NULL;
	}
	current.spline = spline;
// [EN] Derive the time span and total length of the spline and initialize splineInterpolate (time -> distance 0..length with accel/decel ramps).
// [RU] Определяет диапазон времени и полную длину сплайна и инициализирует splineInterpolate (время -> расстояние 0..длина с разгоном/торможением).
	if ( current.spline != NULL ) {
// [EN] startTime: spline time of its first control value (ms).
// [RU] startTime: время сплайна для первого узла (мс).
		float startTime = current.spline->GetTime( 0 );
// [EN] endTime: spline time of its last control value (ms).
// [RU] endTime: время сплайна для последнего узла (мс).
		float endTime = current.spline->GetTime( current.spline->GetNumValues() - 1 );
// [EN] length: total arc length of the spline up to endTime (world units), used as interpolation end value.
// [RU] length: полная длина дуги сплайна до endTime (мировые юниты), используется как конечное значение интерполяции.
		float length = current.spline->GetLengthForTime( endTime );
		current.splineInterpolate.Init( startTime, accelTime, decelTime, endTime - startTime, 0.0f, length );
	}
// [EN] Store the orientation mode and wake the object so Evaluate starts following the new path.
// [RU] Сохраняет режим ориентации и будит объект, чтобы Evaluate начал следовать новому пути.
	current.useSplineAngles = useSplineAngles;
	Activate();
}

/*
================
idPhysics_Parametric::GetSpline
================
*/
/*
================
[EN] Returns the current spline path pointer (owned by this object) or NULL.
[RU] Возвращает указатель на текущий сплайн-путь (принадлежит объекту) или NULL.
@return [EN] current.spline pointer. [RU] Указатель current.spline.
================
*/
idCurve_Spline<idVec3> *idPhysics_Parametric::GetSpline( void ) const {
	return current.spline;
}

/*
================
idPhysics_Parametric::GetSplineAcceleration
================
*/
/*
================
[EN] Returns the spline acceleration ramp in milliseconds (float getter truncated to int).
[RU] Возвращает разгон по сплайну в миллисекундах (float-геттер усекается до int).
@return [EN] Acceleration time in ms. [RU] Время разгона в мс.
================
*/
int idPhysics_Parametric::GetSplineAcceleration( void ) const {
	return current.splineInterpolate.GetAcceleration();
}

/*
================
idPhysics_Parametric::GetSplineDeceleration
================
*/
/*
================
[EN] Returns the spline deceleration ramp in milliseconds (float getter truncated to int).
[RU] Возвращает торможение по сплайну в миллисекундах (float-геттер усекается до int).
@return [EN] Deceleration time in ms. [RU] Время торможения в мс.
================
*/
int idPhysics_Parametric::GetSplineDeceleration( void ) const {
	return current.splineInterpolate.GetDeceleration();
}

/*
================
idPhysics_Parametric::UsingSplineAngles
================
*/
/*
================
[EN] Returns true if orientation follows the spline tangent.
[RU] Возвращает true, если ориентация следует касательной сплайна.
@return [EN] current.useSplineAngles. [RU] current.useSplineAngles.
================
*/
bool idPhysics_Parametric::UsingSplineAngles( void ) const {
	return current.useSplineAngles;
}

/*
================
idPhysics_Parametric::GetLocalOrigin
================
*/
/*
================
[EN] Copies the current local (un-mastered) origin into curOrigin.
[RU] Копирует текущее локальное (без мастера) положение в curOrigin.
@param curOrigin [EN] Output: local origin in world units. [RU] Выход: локальное положение в мировых юнитах.
================
*/
void idPhysics_Parametric::GetLocalOrigin( idVec3 &curOrigin ) const {
	curOrigin = current.localOrigin;
}

/*
================
idPhysics_Parametric::GetLocalAngles
================
*/
/*
================
[EN] Copies the current local (un-mastered) angles into curAngles.
[RU] Копирует текущие локальные (без мастера) углы в curAngles.
@param curAngles [EN] Output: local angles in degrees. [RU] Выход: локальные углы в градусах.
================
*/
void idPhysics_Parametric::GetLocalAngles( idAngles &curAngles ) const {
	curAngles = current.localAngles;
}

/*
================
idPhysics_Parametric::SetClipModel
================
*/
/*
================
[EN] Assigns the collision clip model, takes ownership, optionally deletes the old one and links it to the clip world at the current origin/axis. density and id are ignored (kinematic object).
[RU] Назначает коллизионную clip-модель, забирает владение, при необходимости удаляет старую и привязывает её к миру коллизий в текущих origin/axis. density и id игнорируются (кинематический объект).
@param model [EN] Clip model to use; must not be NULL and is now owned by this object. [RU] Используемая clip-модель; не NULL и теперь принадлежит объекту.
@param density [EN] Ignored: no mass simulation. [RU] Игнорируется: симуляции массы нет.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@param freeOld [EN] If true, delete the previous clip model when it differs from model. [RU] Если true, удалить предыдущую clip-модель, если она отличается от model.
================
*/
void idPhysics_Parametric::SetClipModel( idClipModel *model, float density, int id, bool freeOld ) {

// [EN] The physics object must belong to an entity (self) and receive a real model.
// [RU] Физический объект должен принадлежать сущности (self) и получить реальную модель.
	assert( self );
	assert( model );

// [EN] Delete the old model only if it is a different object and the caller allows freeing it.
// [RU] Удаляет старую модель, только если это другой объект и вызывающий разрешил её освободить.
	if ( clipModel && clipModel != model && freeOld ) {
		delete clipModel;
	}
	clipModel = model;
// [EN] Insert the new model into the collision world (gameLocal.clip) at the current pose.
// [RU] Вставляет новую модель в мир коллизий (gameLocal.clip) в текущем положении.
	clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
}

/*
================
idPhysics_Parametric::GetClipModel
================
*/
/*
================
[EN] Returns the clip model pointer or NULL; id is ignored.
[RU] Возвращает указатель на clip-модель или NULL; id игнорируется.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] clipModel pointer. [RU] Указатель clipModel.
================
*/
idClipModel *idPhysics_Parametric::GetClipModel( int id ) const {
	return clipModel;
}

/*
================
idPhysics_Parametric::GetNumClipModels
================
*/
/*
================
[EN] Returns 1 when a clip model is set, 0 otherwise (bool converted to int).
[RU] Возвращает 1, если clip-модель задана, иначе 0 (bool преобразуется в int).
@return [EN] 0 or 1. [RU] 0 или 1.
================
*/
int idPhysics_Parametric::GetNumClipModels( void ) const {
	return ( clipModel != NULL );
}

/*
================
idPhysics_Parametric::SetMass
================
*/
/*
================
[EN] Empty stub: parametric bodies are kinematic and have no simulated mass, so the request is silently ignored.
[RU] Пустая заглушка: параметрические тела кинематичны и не имеют симулируемой массы, поэтому запрос молча игнорируется.
@param mass [EN] Ignored mass value. [RU] Игнорируемое значение массы.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
void idPhysics_Parametric::SetMass( float mass, int id ) {
}

/*
================
idPhysics_Parametric::GetMass
================
*/
/*
================
[EN] Always returns 0.0f because parametric bodies have no mass.
[RU] Всегда возвращает 0.0f, так как у параметрических тел нет массы.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Always 0.0f. [RU] Всегда 0.0f.
================
*/
float idPhysics_Parametric::GetMass( int id ) const {
	return 0.0f;
}

/*
================
idPhysics_Parametric::SetClipMask
================
*/
/*
================
[EN] Forwards the collision contents mask to the clip model if one exists.
[RU] Передаёт маску collision contents в clip-модель, если она есть.
@param contents [EN] CONTENTS_* bitmask. [RU] Битовая маска CONTENTS_*.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
void idPhysics_Parametric::SetContents( int contents, int id ) {
	if ( clipModel ) {
		clipModel->SetContents( contents );
	}
}

/*
================
idPhysics_Parametric::SetClipMask
================
*/
/*
================
[EN] Returns the clip model's contents mask, or 0 when there is no clip model.
[RU] Возвращает маску contents clip-модели или 0, если clip-модели нет.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Contents bitmask or 0. [RU] Маска contents или 0.
================
*/
int idPhysics_Parametric::GetContents( int id ) const {
	if ( clipModel ) {
		return clipModel->GetContents();
	}
	return 0;
}

/*
================
idPhysics_Parametric::GetBounds
================
*/
/*
================
[EN] Returns the local bounds of the clip model, or the base class zero bounds when no clip model is set.
[RU] Возвращает локальные границы clip-модели или нулевые границы базового класса, если clip-модели нет.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to bounds. [RU] Ссылка на bounds.
================
*/
const idBounds &idPhysics_Parametric::GetBounds( int id ) const {
	if ( clipModel ) {
		return clipModel->GetBounds();
	}
	return idPhysics_Base::GetBounds();
}

/*
================
idPhysics_Parametric::GetAbsBounds
================
*/
/*
================
[EN] Returns the absolute world-space bounds of the clip model, or the base class absolute bounds when no clip model is set.
[RU] Возвращает абсолютные мировые границы clip-модели или абсолютные границы базового класса, если clip-модели нет.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to absolute bounds. [RU] Ссылка на абсолютные bounds.
================
*/
const idBounds &idPhysics_Parametric::GetAbsBounds( int id ) const {
	if ( clipModel ) {
		return clipModel->GetAbsBounds();
	}
	return idPhysics_Base::GetAbsBounds();
}

/*
================
idPhysics_Parametric::Evaluate
================
*/
/*
================
[EN] Advances the parametric object to endTimeMSec: evaluates the spline/interpolation/extrapolation curves, applies the master transform, runs pusher clipping (reverting everything if blocked), links the clip model, updates current.time, puts the object to rest when all motion is done and reports whether the world pose changed.
[RU] Продвигает параметрический объект на время endTimeMSec: вычисляет кривые сплайна/интерполяции/экстраполяции, применяет преобразование мастера, выполняет pusher-проверку (откатывая всё при блокировке), привязывает clip-модель, обновляет current.time, усыпляет объект по завершении движения и сообщает, изменилось ли мировое положение.
@param timeStepMSec [EN] Frame time step in ms; unused here (curves are evaluated by absolute endTimeMSec). [RU] Шаг кадра в мс; не используется (кривые вычисляются по абсолютному endTimeMSec).
@param endTimeMSec [EN] Game time in ms to evaluate the motion at. [RU] Игровое время в мс, на которое вычисляется движение.
@return [EN] True if origin or axis changed compared with the previous state. [RU] True, если origin или axis изменились по сравнению с предыдущим состоянием.
================
*/
bool idPhysics_Parametric::Evaluate( int timeStepMSec, int endTimeMSec ) {
// [EN] oldLocalOrigin/oldOrigin: pose before this evaluation (used for push trace and rollback); masterOrigin: filled by GetMasterPosition when a master exists.
// [RU] oldLocalOrigin/oldOrigin: положение до вычисления (для trace толчка и отката); masterOrigin: заполняется GetMasterPosition при наличии мастера.
	idVec3 oldLocalOrigin, oldOrigin, masterOrigin;
// [EN] oldLocalAngles/oldAngles: local and world angles before this evaluation, used to restore the pose if the pusher is blocked.
// [RU] oldLocalAngles/oldAngles: локальные и мировые углы до вычисления, нужны для отката при блокировке pusher.
	idAngles oldLocalAngles, oldAngles;
// [EN] oldAxis: world rotation matrix before evaluation; masterAxis: master's rotation filled by GetMasterPosition.
// [RU] oldAxis: мировая матрица вращения до вычисления; masterAxis: поворот мастера, заполняется GetMasterPosition.
	idMat3 oldAxis, masterAxis;

// [EN] Clear the blocked flag and remember the previous pose.
// [RU] Сбрасываем флаг блокировки и запоминаем предыдущее положение.
	isBlocked = false;
	oldLocalOrigin = current.localOrigin;
	oldOrigin = current.origin;
	oldLocalAngles = current.localAngles;
	oldAngles = current.angles;
	oldAxis = current.axis;

// [EN] Local pose is recomputed from scratch every frame.
// [RU] Локальное положение каждый кадр вычисляется заново с нуля.
	current.localOrigin.Zero();
	current.localAngles.Zero();

// [EN] Position source priority in the original: 1) spline, 2) linear interpolation
// [EN] if its duration is nonzero, 3) linear extrapolation otherwise.
// [RU] Приоритет источника положения в оригинале: 1) сплайн, 2) линейная интерполяция
// [RU] при ненулевой длительности, 3) иначе линейная экстраполяция.
	if ( current.spline != NULL ) {
// [EN] length: distance along the spline (0..total length) at endTimeMSec from the accel/decel interpolation.
// [RU] length: пройденное расстояние вдоль сплайна (0..полная длина) на endTimeMSec из интерполяции с разгоном/торможением.
		float length = current.splineInterpolate.GetCurrentValue( endTimeMSec );
// [EN] t: spline parameter time corresponding to that distance (tolerance 0.01).
// [RU] t: время-параметр сплайна, соответствующее этому расстоянию (допуск 0.01).
		float t = current.spline->GetTimeForLength( length, 0.01f );
// [EN] Position on the spline at parameter time t.
// [RU] Позиция на сплайне в параметрическом времени t.
		current.localOrigin = current.spline->GetCurrentValue( t );
// [EN] Optional: use the first derivative (tangent vector) of the spline as orientation.
// [RU] Опционально: использовать первую производную (касательный вектор) сплайна как ориентацию.
		if ( current.useSplineAngles ) {
			current.localAngles = current.spline->GetCurrentFirstDerivative( t ).ToAngles();
		}
// [EN] No spline: a nonzero interpolation duration selects interpolation; otherwise extrapolation is used.
// [RU] Сплайна нет: ненулевая длительность интерполяции выбирает интерполяцию, иначе используется экстраполяция.
	} else if ( current.linearInterpolation.GetDuration() != 0 ) {
		current.localOrigin += current.linearInterpolation.GetCurrentValue( endTimeMSec );
	} else {
		current.localOrigin += current.linearExtrapolation.GetCurrentValue( endTimeMSec );
	}

// [EN] Angles are independent from position: angular interpolation wins when its duration is nonzero, else angular extrapolation (spline tangent only if useSplineAngles was requested).
// [RU] Углы независимы от положения: угловая интерполяция важнее при ненулевой длительности, иначе угловая экстраполяция (касательная сплайна — только если включён useSplineAngles).
	if ( current.angularInterpolation.GetDuration() != 0 ) {
		current.localAngles += current.angularInterpolation.GetCurrentValue( endTimeMSec );
	} else {
		current.localAngles += current.angularExtrapolation.GetCurrentValue( endTimeMSec );
	}

// [EN] Keep local angles in [0, 360) degrees, then compute local world pose and rotation matrix.
// [RU] Приводим локальные углы к диапазону [0, 360) градусов, затем вычисляем локальные мировые положение и матрицу вращения.
	current.localAngles.Normalize360();
	current.origin = current.localOrigin;
	current.angles = current.localAngles;
	current.axis = current.localAngles.ToMat3();

// [EN] Master transform: convert local pose into world space using the master's current origin and axis.
// [RU] Преобразование мастера: переводим локальное положение в мировое, используя текущие origin и axis мастера.
	if ( hasMaster ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
// [EN] If the master is rotated, rotate the local origin by masterAxis (row-vector convention) and add masterOrigin; if orientated, also rotate this object's axis by masterAxis. Non-rotated masters just add masterOrigin.
// [RU] Если мастер повёрнут, поворачиваем локальное положение на masterAxis (соглашение вектор-строка) и прибавляем masterOrigin; если isOrientated, поворачиваем и ось объекта на masterAxis. Неповёрнутый мастер только прибавляет masterOrigin.
		if ( masterAxis.IsRotated() ) {
			current.origin = current.origin * masterAxis + masterOrigin;
			if ( isOrientated ) {
				current.axis *= masterAxis;
				current.angles = current.axis.ToAngles();
			}
		}
		else {
			current.origin += masterOrigin;
		}
	}

	if ( isPusher ) {

// [EN] Pusher mode: try to move other entities out of the way from the old pose to the new pose; pushResults receives the trace.
// [RU] Режим pusher: пытаемся сдвинуть другие сущности с пути из старого положения в новое; pushResults получает trace.
		gameLocal.push.ClipPush( pushResults, self, pushFlags, oldOrigin, oldAxis, current.origin, current.axis );
// [EN] Push blocked (fraction < 1): put the clip model and all state back to the old pose, mark isBlocked and return false. Note: current.time is NOT updated and the at-rest test is skipped in this path.
// [RU] Толчок заблокирован (fraction < 1): возвращаем clip-модель и всё состояние в старое положение, ставим isBlocked и возвращаем false. Примечание: current.time здесь НЕ обновляется, проверка покоя пропускается.
		if ( pushResults.fraction < 1.0f ) {
			clipModel->Link( gameLocal.clip, self, 0, oldOrigin, oldAxis );
			current.localOrigin = oldLocalOrigin;
			current.origin = oldOrigin;
			current.localAngles = oldLocalAngles;
			current.angles = oldAngles;
			current.axis = oldAxis;
			isBlocked = true;
			return false;
		}

// [EN] After a successful push, re-derive Euler angles from the final axis (relevant when the master rotates the object).
// [RU] После успешного толчка заново получаем углы Эйлера из итоговой оси (важно, когда мастер поворачивает объект).
		current.angles = current.axis.ToAngles();
	}

// [EN] Move the collision model to the final evaluated pose.
// [RU] Перемещаем коллизионную модель в итоговое вычисленное положение.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}

// [EN] Remember the physics time we just evaluated.
// [RU] Запоминаем физическое время, на которое только что выполнено вычисление.
	current.time = endTimeMSec;

// [EN] When every curve is finished, put the object to rest (Rest) so the entity can stop thinking physics.
// [RU] Когда все кривые завершены, усыпляем объект (Rest), чтобы сущность могла перестать тикать физику.
	if ( TestIfAtRest() ) {
		Rest();
	}

// [EN] Report whether the world pose changed this frame (used by the physics system to update the entity).
// [RU] Сообщаем, изменилось ли мировое положение за кадр (используется физикой для обновления сущности).
	return ( current.origin != oldOrigin || current.axis != oldAxis );
}

/*
================
idPhysics_Parametric::UpdateTime
================
*/
/*
================
[EN] Shifts every curve's start time by the same delta when physics time is changed externally, so the motion continues from the same phase at the new clock value.
[RU] Сдвигает время старта всех кривых на одну и ту же дельту при внешнем изменении физического времени, чтобы движение продолжилось с той же фазы на новых часах.
@param endTimeMSec [EN] New game time in milliseconds. [RU] Новое игровое время в миллисекундах.
================
*/
void idPhysics_Parametric::UpdateTime( int endTimeMSec ) {
// [EN] timeLeap: jump in milliseconds between the old and new physics time.
// [RU] timeLeap: скачок в миллисекундах между старым и новым физическим временем.
	int timeLeap = endTimeMSec - current.time;

	current.time = endTimeMSec;
	// move the trajectory start times to sync the trajectory with the current endTime
// [EN] Shift the start time of every linear/angular extrapolation and interpolation by timeLeap.
// [RU] Сдвигаем время старта всех линейных/угловых экстраполяций и интерполяций на timeLeap.
	current.linearExtrapolation.SetStartTime( current.linearExtrapolation.GetStartTime() + timeLeap );
	current.angularExtrapolation.SetStartTime( current.angularExtrapolation.GetStartTime() + timeLeap );
	current.linearInterpolation.SetStartTime( current.linearInterpolation.GetStartTime() + timeLeap );
	current.angularInterpolation.SetStartTime( current.angularInterpolation.GetStartTime() + timeLeap );
// [EN] The spline and its distance interpolation are shifted too, keeping the same relative phase.
// [RU] Сплайн и интерполяция расстояния сдвигаются так же, сохраняя ту же относительную фазу.
	if ( current.spline != NULL ) {
		current.spline->ShiftTime( timeLeap );
		current.splineInterpolate.SetStartTime( current.splineInterpolate.GetStartTime() + timeLeap );
	}
}

/*
================
idPhysics_Parametric::GetTime
================
*/
/*
================
[EN] Returns the last evaluated physics time in milliseconds.
[RU] Возвращает последнее вычисленное физическое время в миллисекундах.
@return [EN] current.time in ms. [RU] current.time в мс.
================
*/
int idPhysics_Parametric::GetTime( void ) const {
	return current.time;
}

/*
================
idPhysics_Parametric::IsAtRest
================
*/
/*
================
[EN] Returns true when the object is sleeping (atRest >= 0).
[RU] Возвращает true, когда объект спит (atRest >= 0).
@return [EN] True if at rest. [RU] True, если объект в покое.
================
*/
bool idPhysics_Parametric::IsAtRest( void ) const {
	return current.atRest >= 0;
}

/*
================
idPhysics_Parametric::GetRestStartTime
================
*/
/*
================
[EN] Returns the game time when the object went to rest, or -1 if it is active.
[RU] Возвращает игровое время, когда объект остановился, или -1, если он активен.
@return [EN] Rest timestamp in ms or -1. [RU] Время начала покоя в мс или -1.
================
*/
int idPhysics_Parametric::GetRestStartTime( void ) const {
	return current.atRest;
}

/*
================
idPhysics_Parametric::IsPushable
================
*/
/*
================
[EN] Parametric objects are never pushed by other objects; always returns false.
[RU] Параметрические объекты никогда не толкаются другими объектами; всегда false.
@return [EN] Always false. [RU] Всегда false.
================
*/
bool idPhysics_Parametric::IsPushable( void ) const {
	return false;
}

/*
================
idPhysics_Parametric::SaveState
================
*/
/*
================
[EN] Takes an in-memory snapshot of the current state (saved = current) for later rollback with RestoreState; the spline pointer is shared by the shallow copy.
[RU] Делает снимок текущего состояния в памяти (saved = current) для последующего отката через RestoreState; указатель на сплайн разделяется поверхностной копией.
================
*/
void idPhysics_Parametric::SaveState( void ) {
// [EN] Struct assignment copies all fields including the spline pointer (no deep copy).
// [RU] Присваивание структуры копирует все поля, включая указатель на сплайн (без глубокого копирования).
	saved = current;
}

/*
================
idPhysics_Parametric::RestoreState
================
*/
/*
================
[EN] Restores the in-memory snapshot saved by SaveState (current = saved) and re-links the clip model to the restored pose.
[RU] Восстанавливает снимок из памяти, сохранённый SaveState (current = saved), и перепривязывает clip-модель к восстановленному положению.
================
*/
void idPhysics_Parametric::RestoreState( void ) {

// [EN] Copy the whole saved state back (the spline pointer is shared, not duplicated).
// [RU] Копируем всё сохранённое состояние обратно (указатель на сплайн общий, не дублируется).
	current = saved;

// [EN] The collision model must be moved to the restored origin/axis.
// [RU] Коллизионную модель нужно переместить в восстановленные origin/axis.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
}

/*
================
idPhysics_Parametric::SetOrigin
================
*/
/*
================
[EN] Teleports the object to newOrigin: writes it as the start value of the linear extrapolation and interpolation, recomputes localOrigin from the extrapolation at current.time, converts to world space if mastered, re-links the clip model and wakes the object. Note: spline and active interpolation are not evaluated here (original behavior).
[RU] Телепортирует объект в newOrigin: записывает его как стартовое значение линейной экстраполяции и интерполяции, пересчитывает localOrigin по экстраполяции на current.time, переводит в мировое пространство при мастере, перепривязывает clip-модель и будит объект. Примечание: сплайн и активная интерполяция здесь не учитываются (поведение оригинала).
@param newOrigin [EN] New local origin in world units. [RU] Новое локальное положение в мировых юнитах.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
void idPhysics_Parametric::SetOrigin( const idVec3 &newOrigin, int id ) {
// [EN] masterOrigin: world origin of the master entity, filled only when hasMaster is true.
// [RU] masterOrigin: мировое положение мастера, заполняется только при hasMaster.
	idVec3 masterOrigin;
// [EN] masterAxis: rotation matrix of the master entity.
// [RU] masterAxis: матрица вращения мастера.
	idMat3 masterAxis;

// [EN] Both linear curves get newOrigin as their start value, but only the extrapolation is sampled below to set localOrigin.
// [RU] Обе линейные кривые получают newOrigin как стартовое значение, но ниже для localOrigin берётся только экстраполяция.
	current.linearExtrapolation.SetStartValue( newOrigin );
	current.linearInterpolation.SetStartValue( newOrigin );

	current.localOrigin = current.linearExtrapolation.GetCurrentValue( current.time );
// [EN] With a master the world origin is masterOrigin + localOrigin * masterAxis (always multiplied, unlike Evaluate which checks IsRotated first, but the result is equivalent for identity axis).
// [RU] При мастере мировое положение = masterOrigin + localOrigin * masterAxis (умножение всегда, в отличие от Evaluate с проверкой IsRotated, но для единичной оси результат тот же).
	if ( hasMaster ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.origin = masterOrigin + current.localOrigin * masterAxis;
	}
	else {
		current.origin = current.localOrigin;
	}
// [EN] Sync the collision model and wake the object (calling Activate keeps the rest marker cleared).
// [RU] Синхронизируем коллизионную модель и будим объект (Activate сбрасывает отметку покоя).
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
	Activate();
}

/*
================
idPhysics_Parametric::SetAxis
================
*/
/*
================
[EN] Teleports the object's orientation: converts newAxis to angles, stores them as the start value of the angular extrapolation and interpolation, recomputes localAngles from the extrapolation at current.time, applies the master rotation when hasMaster && isOrientated, re-links the clip model and wakes the object. id is ignored; spline and interpolation are not evaluated here (original behavior).
[RU] Телепортирует ориентацию объекта: переводит newAxis в углы, записывает их как стартовое значение угловой экстраполяции и интерполяции, пересчитывает localAngles по экстраполяции на current.time, применяет поворот мастера при hasMaster && isOrientated, перепривязывает clip-модель и будит объект. id игнорируется; сплайн и интерполяция здесь не учитываются (поведение оригинала).
@param newAxis [EN] New orientation matrix (3x3). [RU] Новая матрица ориентации (3x3).
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
void idPhysics_Parametric::SetAxis( const idMat3 &newAxis, int id ) {
// [EN] masterOrigin: world origin of the master (received from GetMasterPosition, unused for angles here).
// [RU] masterOrigin: мировое положение мастера (из GetMasterPosition, для углов здесь не используется).
	idVec3 masterOrigin;
// [EN] masterAxis: rotation matrix of the master.
// [RU] masterAxis: матрица вращения мастера.
	idMat3 masterAxis;

// [EN] Convert the matrix into Euler angles; these become start values for both angular curves.
// [RU] Переводим матрицу в углы Эйлера; они становятся стартовыми значениями обеих угловых кривых.
	current.localAngles = newAxis.ToAngles();

	current.angularExtrapolation.SetStartValue( current.localAngles );
	current.angularInterpolation.SetStartValue( current.localAngles );

// [EN] Only the angular extrapolation is sampled here (same quirk as SetOrigin).
// [RU] Здесь берётся только угловая экстраполяция (та же особенность, что и в SetOrigin).
	current.localAngles = current.angularExtrapolation.GetCurrentValue( current.time );
// [EN] When mastered and orientated, multiply the local axis by masterAxis; otherwise use the local orientation unchanged.
// [RU] Если есть мастер и isOrientated, умножаем локальную ось на masterAxis; иначе оставляем локальную ориентацию как есть.
	if ( hasMaster && isOrientated ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.axis = current.localAngles.ToMat3() * masterAxis;
		current.angles = current.axis.ToAngles();
	}
	else {
		current.axis = current.localAngles.ToMat3();
		current.angles = current.localAngles;
	}
// [EN] Re-link the collision model at the new pose and wake the object.
// [RU] Перепривязываем коллизионную модель в новом положении и будим объект.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
	Activate();
}

/*
================
idPhysics_Parametric::Move
================
*/
/*
================
[EN] Empty no-op in the original: parametric bodies ignore external translations because their motion is fully defined by curves/splines.
[RU] В оригинале пустая заглушка: параметрические тела игнорируют внешние сдвиги, так как движение полностью задано кривыми/сплайнами.
@param translation [EN] Ignored translation vector. [RU] Игнорируемый вектор сдвига.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
void idPhysics_Parametric::Translate( const idVec3 &translation, int id ) {
}

/*
================
idPhysics_Parametric::Rotate
================
*/
/*
================
[EN] Empty no-op in the original: external rotations are ignored, orientation comes only from angular curves or a spline tangent.
[RU] В оригинале пустая заглушка: внешние повороты игнорируются, ориентация берётся только из угловых кривых или касательной сплайна.
@param rotation [EN] Ignored rotation. [RU] Игнорируемый поворот.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
void idPhysics_Parametric::Rotate( const idRotation &rotation, int id ) {
}

/*
================
idPhysics_Parametric::GetOrigin
================
*/
/*
================
[EN] Returns the current world-space origin; id is ignored.
[RU] Возвращает текущее мировое положение; id игнорируется.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to current.origin. [RU] Ссылка на current.origin.
================
*/
const idVec3 &idPhysics_Parametric::GetOrigin( int id ) const {
	return current.origin;
}

/*
================
idPhysics_Parametric::GetAxis
================
*/
/*
================
[EN] Returns the current world-space rotation matrix; id is ignored.
[RU] Возвращает текущую мировую матрицу вращения; id игнорируется.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to current.axis. [RU] Ссылка на current.axis.
================
*/
const idMat3 &idPhysics_Parametric::GetAxis( int id ) const {
	return current.axis;
}

/*
================
idPhysics_Parametric::GetAngles
================
*/
/*
================
[EN] Copies the current world-space Euler angles into curAngles.
[RU] Копирует текущие мировые углы Эйлера в curAngles.
@param curAngles [EN] Output: world angles in degrees. [RU] Выход: мировые углы в градусах.
================
*/
void idPhysics_Parametric::GetAngles( idAngles &curAngles ) const {
	curAngles = current.angles;
}

/*
================
idPhysics_Parametric::SetLinearVelocity
================
*/
/*
================
[EN] Switches to constant-velocity linear motion: sets linearExtrapolation to EXTRAPOLATION_LINEAR|NOSTOP starting at gameLocal.time from current.origin with speed newLinearVelocity, clears linearInterpolation and wakes the object. Note: an active spline is not cleared and still overrides this in Evaluate; the base is current.origin instead of localOrigin (original behavior).
[RU] Переключает на линейное движение с постоянной скоростью: ставит linearExtrapolation в EXTRAPOLATION_LINEAR|NOSTOP со стартом в gameLocal.time от current.origin со скоростью newLinearVelocity, очищает linearInterpolation и будит объект. Примечание: активный сплайн не очищается и всё равно перекрывает это в Evaluate; базой служит current.origin, а не localOrigin (поведение оригинала).
@param newLinearVelocity [EN] Velocity vector in world units per second. [RU] Вектор скорости в мировых юнитах в секунду.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
void idPhysics_Parametric::SetLinearVelocity( const idVec3 &newLinearVelocity, int id ) {
// [EN] Original quirk: the extrapolation base is current.origin (world space), not current.localOrigin, and zero base speed is used. current.linearExtrapolation.Init keeps the curve running forever (NOSTOP).
// [RU] Особенность оригинала: базой экстраполяции служит current.origin (мировое пространство), а не current.localOrigin, базовая скорость нулевая. current.linearExtrapolation.Init оставляет кривую работающей бесконечно (NOSTOP).
	SetLinearExtrapolation( extrapolation_t(EXTRAPOLATION_LINEAR|EXTRAPOLATION_NOSTOP), gameLocal.time, 0, current.origin, newLinearVelocity, vec3_origin );
	current.linearInterpolation.Init( 0, 0, 0, 0, vec3_zero, vec3_zero );
	Activate();
}

/*
================
idPhysics_Parametric::SetAngularVelocity
================
*/
/*
================
[EN] Switches to constant angular velocity: turns the vector into a rotation (normalized vector = axis, magnitude converted via RAD2DEG = per-second angle), starts EXTRAPOLATION_LINEAR|NOSTOP angular extrapolation from current.angles with base speed ang_zero, clears angularInterpolation and wakes the object.
[RU] Переключает на постоянную угловую скорость: превращает вектор в поворот (нормализованный вектор = ось, длина через RAD2DEG = угол в секунду), запускает угловую экстраполяцию EXTRAPOLATION_LINEAR|NOSTOP от current.angles с базовой скоростью ang_zero, очищает angularInterpolation и будит объект.
@param newAngularVelocity [EN] Axis*rate vector: direction is the rotation axis, length is the angular speed. [RU] Вектор ось*скорость: направление — ось вращения, длина — угловая скорость.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
void idPhysics_Parametric::SetAngularVelocity( const idVec3 &newAngularVelocity, int id ) {
// [EN] rotation: temporary rotation built from the velocity vector to obtain its Euler angles.
// [RU] rotation: временный поворот из вектора скорости для получения его углов Эйлера.
	idRotation rotation;
// [EN] vec: copy of the velocity vector normalized in place to get axis and magnitude.
// [RU] vec: копия вектора скорости, нормализуемая на месте для получения оси и длины.
	idVec3 vec;
// [EN] angle: magnitude of the velocity vector (normalize returns the original length).
// [RU] angle: длина вектора скорости (Normalize возвращает исходную длину).
	float angle;

// [EN] The original converts the normalized magnitude with RAD2DEG (degrees = radians * 180/pi)
// [EN] and uses it as the per-second angular speed of a constant linear extrapolation; callers pass
// [EN] newAngularVelocity as an angular velocity vector, so this conversion is kept as original behavior.
// [RU] Оригинал переводит длину вектора через RAD2DEG (градусы = радианы * 180/pi)
// [RU] и использует её как угловую скорость в секунду линейной экстраполяции; вызывающие передают
// [RU] newAngularVelocity как вектор угловой скорости, поэтому это преобразование сохранено как поведение оригинала.
	vec = newAngularVelocity;
	angle = vec.Normalize();
	rotation.Set( vec3_origin, vec, (float) RAD2DEG( angle ) );

	SetAngularExtrapolation( extrapolation_t(EXTRAPOLATION_LINEAR|EXTRAPOLATION_NOSTOP), gameLocal.time, 0, current.angles, rotation.ToAngles(), ang_zero );
// [EN] Clear the angular interpolation so it no longer overrides the new angular extrapolation.
// [RU] Очищаем угловую интерполяцию, чтобы она больше не перекрывала новую угловую экстраполяцию.
	current.angularInterpolation.Init( 0, 0, 0, 0, ang_zero, ang_zero );
	Activate();
}

/*
================
idPhysics_Parametric::GetLinearVelocity
================
*/
/*
================
[EN] Returns a reference to a function-local static vector with linearExtrapolation.GetCurrentSpeed(gameLocal.time). Original behavior: interpolation and spline are ignored, gameLocal.time is used instead of current.time, and the shared static buffer is overwritten by every call (including for other physics objects).
[RU] Возвращает ссылку на локальный статический вектор со значением linearExtrapolation.GetCurrentSpeed(gameLocal.time). Поведение оригинала: интерполяция и сплайн игнорируются, используется gameLocal.time вместо current.time, а общий статический буфер перезаписывается каждым вызовом (в том числе для других объектов).
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to a shared static velocity vector. [RU] Ссылка на общий статический вектор скорости.
================
*/
const idVec3 &idPhysics_Parametric::GetLinearVelocity( int id ) const {
// [EN] curLinearVelocity: function-local static buffer shared by all instances and calls (original quirk; not reentrant/thread-safe).
// [RU] curLinearVelocity: локальный статический буфер функции, общий для всех экземпляров и вызовов (особенность оригинала; не потокобезопасно).
	static idVec3 curLinearVelocity;

// [EN] Note: speed is sampled from the extrapolation at gameLocal.time even when interpolation/spline drive the object.
// [RU] Примечание: скорость берётся из экстраполяции на gameLocal.time, даже если объект движется интерполяцией/сплайном.
	curLinearVelocity = current.linearExtrapolation.GetCurrentSpeed( gameLocal.time );
	return curLinearVelocity;
}

/*
================
idPhysics_Parametric::GetAngularVelocity
================
*/
/*
================
[EN] Returns a reference to a function-local static vector with the angular extrapolation speed converted to an axis*rate vector. Original behavior: interpolation/spline are ignored, speed is sampled at gameLocal.time and the static buffer is shared across all calls.
[RU] Возвращает ссылку на локальный статический вектор с угловой скоростью экстраполяции, преобразованной в вектор ось*скорость. Поведение оригинала: интерполяция/сплайн игнорируются, скорость берётся на gameLocal.time, статический буфер общий для всех вызовов.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to a shared static angular velocity vector. [RU] Ссылка на общий статический вектор угловой скорости.
================
*/
const idVec3 &idPhysics_Parametric::GetAngularVelocity( int id ) const {
// [EN] curAngularVelocity: function-local static buffer shared by all instances and calls (original quirk).
// [RU] curAngularVelocity: локальный статический буфер функции, общий для всех экземпляров и вызовов (особенность оригинала).
	static idVec3 curAngularVelocity;
// [EN] angles: temporary angular speed represented as Euler angles (degrees per second).
// [RU] angles: временная угловая скорость в виде углов Эйлера (градусы в секунду).
	idAngles angles;

// [EN] GetCurrentSpeed returns an idAngles; ToAngularVelocity converts the angle rates into an axis*rate vector.
// [RU] GetCurrentSpeed возвращает idAngles; ToAngularVelocity переводит скорости углов в вектор ось*скорость.
	angles = current.angularExtrapolation.GetCurrentSpeed( gameLocal.time );
	curAngularVelocity = angles.ToAngularVelocity();
	return curAngularVelocity;
}

/*
================
idPhysics_Parametric::DisableClip
================
*/
/*
================
[EN] Disables the clip model (collision checks ignore it) without removing it from the clip world; no-op when there is no clip model.
[RU] Отключает clip-модель (проверки коллизий её игнорируют), не удаляя из мира коллизий; ничего не делает, если clip-модели нет.
================
*/
void idPhysics_Parametric::DisableClip( void ) {
	if ( clipModel ) {
		clipModel->Disable();
	}
}

/*
================
idPhysics_Parametric::EnableClip
================
*/
/*
================
[EN] Re-enables the clip model after DisableClip; no-op when there is no clip model.
[RU] Снова включает clip-модель после DisableClip; ничего не делает, если clip-модели нет.
================
*/
void idPhysics_Parametric::EnableClip( void ) {
	if ( clipModel ) {
		clipModel->Enable();
	}
}

/*
================
idPhysics_Parametric::UnlinkClip
================
*/
/*
================
[EN] Removes the clip model from the collision world; it will not collide until LinkClip is called.
[RU] Убирает clip-модель из мира коллизий; она не сталкивается, пока не вызван LinkClip.
================
*/
void idPhysics_Parametric::UnlinkClip( void ) {
	if ( clipModel ) {
		clipModel->Unlink();
	}
}

/*
================
idPhysics_Parametric::LinkClip
================
*/
/*
================
[EN] Links (or re-links) the clip model into the collision world at the current origin and axis.
[RU] Привязывает (или перепривязывает) clip-модель к миру коллизий в текущих origin и axis.
================
*/
void idPhysics_Parametric::LinkClip( void ) {
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
}

/*
================
idPhysics_Parametric::GetBlockingInfo
================
*/
/*
================
[EN] Returns the trace of the last blocked pusher move, or NULL when the object is not blocked.
[RU] Возвращает trace последнего заблокированного толчка или NULL, если объект не заблокирован.
@return [EN] Pointer to pushResults when isBlocked, otherwise NULL. [RU] Указатель на pushResults при isBlocked, иначе NULL.
================
*/
const trace_t *idPhysics_Parametric::GetBlockingInfo( void ) const {
	return ( isBlocked ? &pushResults : NULL );
}

/*
================
idPhysics_Parametric::GetBlockingEntity
================
*/
/*
================
[EN] Returns the entity named in the blocking push trace (gameLocal.entities[trace.c.entityNum]), or NULL if not blocked.
[RU] Возвращает сущность из trace блокирующего толчка (gameLocal.entities[trace.c.entityNum]) или NULL, если блокировки нет.
@return [EN] Blocking entity or NULL. [RU] Блокирующая сущность или NULL.
================
*/
idEntity *idPhysics_Parametric::GetBlockingEntity( void ) const {
	if ( isBlocked ) {
		return gameLocal.entities[ pushResults.c.entityNum ];
	}
	return NULL;
}

/*
================
idPhysics_Parametric::SetMaster
================
*/
/*
================
[EN] Attaches this physics object to a master entity or detaches it. On attach the current world pose is converted into master-local space and the extrapolation start values are updated; on detach (master == NULL) the current pose is baked into local space and extrapolations are reset to EXTRAPOLATION_NONE. Calling with a new master while already mastered does nothing (original behavior).
[RU] Привязывает физический объект к сущности-мастеру или отвязывает его. При привязке текущее мировое положение переводится в локальное пространство мастера и обновляются стартовые значения экстраполяций; при отвязке (master == NULL) текущее положение фиксируется как локальное, а экстраполяции сбрасываются в EXTRAPOLATION_NONE. Повторный вызов с новым мастером при уже установленном мастере ничего не делает (поведение оригинала).
@param master [EN] Master entity to follow, or NULL to detach. [RU] Сущность-мастер, за которой следовать, или NULL для отвязки.
@param orientated [EN] If true, the master's rotation also rotates this object. [RU] Если true, поворот мастера также поворачивает объект.
================
*/
void idPhysics_Parametric::SetMaster( idEntity *master, const bool orientated ) {
// [EN] masterOrigin: world origin of the master entity filled by self->GetMasterPosition.
// [RU] masterOrigin: мировое положение мастера, заполняется self->GetMasterPosition.
	idVec3 masterOrigin;
// [EN] masterAxis: world rotation matrix of the master entity.
// [RU] masterAxis: мировая матрица вращения мастера.
	idMat3 masterAxis;

// [EN] Attach only if not already mastered; a second SetMaster with another entity is ignored in the original.
// [RU] Привязка выполняется только если мастер ещё не задан; повторный SetMaster с другой сущностью в оригинале игнорируется.
	if ( master ) {
		if ( !hasMaster ) {

// [EN] Existing remark translated: transform the current pose from world space into the master's local space.
// [RU] Перевод исходного комментария: переводим текущее положение из мирового пространства в локальное пространство мастера.
			// transform from world space to master space
			self->GetMasterPosition( masterOrigin, masterAxis );
			current.localOrigin = ( current.origin - masterOrigin ) * masterAxis.Transpose();
// [EN] If orientated, keep only the orientation relative to the master axis; otherwise keep world angles as local angles.
// [RU] Если orientated, сохраняем только ориентацию относительно оси мастера; иначе оставляем мировые углы как локальные.
			if ( orientated ) {
				current.localAngles = ( current.axis * masterAxis.Transpose() ).ToAngles();
			}
			else {
				current.localAngles = current.axis.ToAngles();
			}

// [EN] Curve start values are set to the new local pose so the trajectory continues from here; hasMaster/isOrientated are stored.
// [RU] Стартовые значения кривых ставятся в новое локальное положение, чтобы траектория продолжилась отсюда; сохраняются hasMaster/isOrientated.
			current.linearExtrapolation.SetStartValue( current.localOrigin );
			current.angularExtrapolation.SetStartValue( current.localAngles );
			hasMaster = true;
			isOrientated = orientated;
		}
	}
// [EN] Detach path (master == NULL and hasMaster): bake current world pose into local pose.
// [RU] Ветка отвязки (master == NULL и hasMaster): фиксируем текущее мировое положение как локальное.
	else {
		if ( hasMaster ) {
// [EN] Existing remark translated: transform back from master-local space to world space (bake the world transform into local values).
// [RU] Перевод исходного комментария: переводим обратно из локального пространства мастера в мировое (фиксируем мировое преобразование в локальных значениях).
			// transform from master space to world space
			current.localOrigin = current.origin;
			current.localAngles = current.angles;
// [EN] Reset both extrapolations to EXTRAPOLATION_NONE at time 0 using the baked pose; these calls also Activate() the object. hasMaster is cleared, but isOrientated is left as it was (original behavior). Angular/linear interpolation and the spline are not reset here.
// [RU] Сбрасываем обе экстраполяции в EXTRAPOLATION_NONE на время 0 с зафиксированным положением; эти вызовы также будят объект. hasMaster очищается, но isOrientated остаётся прежним (поведение оригинала). Угловая/линейная интерполяция и сплайн здесь не сбрасываются.
			SetLinearExtrapolation( EXTRAPOLATION_NONE, 0, 0, current.origin, vec3_origin, vec3_origin );
			SetAngularExtrapolation( EXTRAPOLATION_NONE, 0, 0, current.angles, ang_zero, ang_zero );
			hasMaster = false;
		}
	}
}

/*
================
idPhysics_Parametric::GetLinearEndTime
================
*/
/*
================
[EN] Returns the time when linear motion ends: for a spline its last control time (0 if the spline is closed/looping), otherwise the interpolation end time when its duration is nonzero, otherwise the extrapolation end time (0 if it never stops).
[RU] Возвращает время окончания линейного движения: для сплайна время последнего узла (0, если сплайн замкнут/зациклен), иначе конец интерполяции при ненулевой длительности, иначе конец экстраполяции (0, если она не останавливается).
@return [EN] End time in milliseconds, or 0. [RU] Время окончания в миллисекундах или 0.
================
*/
int idPhysics_Parametric::GetLinearEndTime( void ) const {
// [EN] Spline is active: only the last point gives an end time; a closed spline loops forever, so 0 is returned as 'no end'.
// [RU] Активен сплайн: время конца задаёт только последний узел; замкнутый сплайн повторяется вечно, поэтому возвращается 0 как «нет конца».
	if ( current.spline != NULL ) {
		if ( current.spline->GetBoundaryType() != idCurve_Spline<idVec3>::BT_CLOSED ) {
			return current.spline->GetTime( current.spline->GetNumValues() - 1 );
		} else {
			return 0;
		}
// [EN] Nonzero interpolation duration means interpolation drives the position; otherwise the extrapolation does.
// [RU] Ненулевая длительность интерполяции означает, что позицией управляет интерполяция, иначе — экстраполяция.
	} else if ( current.linearInterpolation.GetDuration() != 0 ) {
		return current.linearInterpolation.GetEndTime();
	} else {
		return current.linearExtrapolation.GetEndTime();
	}
}

/*
================
idPhysics_Parametric::GetAngularEndTime
================
*/
/*
================
[EN] Returns the angular motion end time: interpolation end time if its duration is nonzero, otherwise angular extrapolation end time. Spline angles are not considered.
[RU] Возвращает время окончания углового движения: конец интерполяции при ненулевой длительности, иначе конец угловой экстраполяции. Углы сплайна не учитываются.
@return [EN] End time in milliseconds, or 0. [RU] Время окончания в миллисекундах или 0.
================
*/
int idPhysics_Parametric::GetAngularEndTime( void ) const {
	if ( current.angularInterpolation.GetDuration() != 0 ) {
		return current.angularInterpolation.GetEndTime();
	} else {
		return current.angularExtrapolation.GetEndTime();
	}
}

/*
================
idPhysics_Parametric::WriteToSnapshot
================
*/
/*
================
[EN] Writes the current kinematic state into a network snapshot delta: clock, rest marker, world pose, local deltas relative to world pose and all curve parameters encoded as delta-floats from 0. Spline, useSplineAngles and pusher/blocker data are not part of the snapshot (original behavior).
[RU] Пишет текущее кинематическое состояние в дельту сетевого снапшота: часы, отметку покоя, мировое положение, локальные дельты относительно него и параметры всех кривых как delta-float от 0. Сплайн, useSplineAngles и данные pusher/блокировки в снапшот не входят (поведение оригинала).
@param msg [EN] Snapshot delta writer. [RU] Писатель дельты снапшота.
================
*/
void idPhysics_Parametric::WriteToSnapshot( idBitMsgDelta &msg ) const {
// [EN] Physics time and rest marker.
// [RU] Физическое время и отметка покоя.
	msg.WriteLong( current.time );
	msg.WriteLong( current.atRest );
// [EN] World origin (3 floats) and world angles (3 floats in degrees).
// [RU] Мировое положение (3 float) и мировые углы (3 float в градусах).
	msg.WriteFloat( current.origin[0] );
	msg.WriteFloat( current.origin[1] );
	msg.WriteFloat( current.origin[2] );
	msg.WriteFloat( current.angles[0] );
	msg.WriteFloat( current.angles[1] );
	msg.WriteFloat( current.angles[2] );
// [EN] Local origin stored as a delta against the world origin, and local angles as a delta against world angles (saves bits when mastered).
// [RU] Локальное положение хранится дельтой относительно мирового origin, а локальные углы — дельтой относительно мировых (экономит биты при мастере).
	msg.WriteDeltaFloat( current.origin[0], current.localOrigin[0] );
	msg.WriteDeltaFloat( current.origin[1], current.localOrigin[1] );
	msg.WriteDeltaFloat( current.origin[2], current.localOrigin[2] );
	msg.WriteDeltaFloat( current.angles[0], current.localAngles[0] );
	msg.WriteDeltaFloat( current.angles[1], current.localAngles[1] );
	msg.WriteDeltaFloat( current.angles[2], current.localAngles[2] );

// [EN] Linear extrapolation: 8-bit type plus start time, duration, start value, speed and base speed (3 components each).
// [RU] Линейная экстраполяция: 8-битный тип, время старта, длительность, начальное значение, скорость и базовая скорость (по 3 компоненты).
	msg.WriteBits( current.linearExtrapolation.GetExtrapolationType(), 8 );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetStartTime() );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetDuration() );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetStartValue()[0] );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetStartValue()[1] );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetStartValue()[2] );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetSpeed()[0] );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetSpeed()[1] );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetSpeed()[2] );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetBaseSpeed()[0] );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetBaseSpeed()[1] );
	msg.WriteDeltaFloat( 0.0f, current.linearExtrapolation.GetBaseSpeed()[2] );

// [EN] Angular extrapolation stored the same way (angles in degrees).
// [RU] Угловая экстраполяция хранится так же (углы в градусах).
	msg.WriteBits( current.angularExtrapolation.GetExtrapolationType(), 8 );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetStartTime() );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetDuration() );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetStartValue()[0] );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetStartValue()[1] );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetStartValue()[2] );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetSpeed()[0] );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetSpeed()[1] );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetSpeed()[2] );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetBaseSpeed()[0] );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetBaseSpeed()[1] );
	msg.WriteDeltaFloat( 0.0f, current.angularExtrapolation.GetBaseSpeed()[2] );

// [EN] Linear interpolation: start time, accel, decel, duration and 3+3 components of start/end positions.
// [RU] Линейная интерполяция: старт, разгон, торможение, длительность и 3+3 компоненты начальной/конечной позиций.
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetStartTime() );
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetAcceleration() );
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetDeceleration() );
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetDuration() );
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetStartValue()[0] );
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetStartValue()[1] );
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetStartValue()[2] );
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetEndValue()[0] );
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetEndValue()[1] );
	msg.WriteDeltaFloat( 0.0f, current.linearInterpolation.GetEndValue()[2] );

// [EN] Angular interpolation: same fields for start/end angles.
// [RU] Угловая интерполяция: те же поля для начальных/конечных углов.
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetStartTime() );
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetAcceleration() );
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetDeceleration() );
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetDuration() );
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetStartValue()[0] );
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetStartValue()[1] );
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetStartValue()[2] );
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetEndValue()[0] );
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetEndValue()[1] );
	msg.WriteDeltaFloat( 0.0f, current.angularInterpolation.GetEndValue()[2] );
}

/*
================
idPhysics_Parametric::ReadFromSnapshot
================
*/
/*
================
[EN] Reads the state written by WriteToSnapshot, re-initializes all curves with Init(), rebuilds current.axis from current.angles and re-links the clip model if present.
[RU] Читает состояние, записанное WriteToSnapshot, заново инициализирует все кривые через Init(), восстанавливает current.axis из current.angles и перепривязывает clip-модель при наличии.
@param msg [EN] Snapshot delta reader. [RU] Читатель дельты снапшота.
================
*/
void idPhysics_Parametric::ReadFromSnapshot( const idBitMsgDelta &msg ) {
// [EN] linearType, angularType: extrapolation type flags read as 8-bit values and cast to extrapolation_t.
// [RU] linearType, angularType: флаги типа экстраполяции, читаемые как 8-битные значения и приводимые к extrapolation_t.
	extrapolation_t linearType, angularType;
// [EN] startTime, duration, accelTime, decelTime: temporary time values in milliseconds for the curve initializers.
// [RU] startTime, duration, accelTime, decelTime: временные значения в миллисекундах для инициализации кривых.
	float startTime, duration, accelTime, decelTime;
// [EN] linearStartValue, linearSpeed, linearBaseSpeed: linear extrapolation parameters; startPos, endPos: linear interpolation endpoints.
// [RU] linearStartValue, linearSpeed, linearBaseSpeed: параметры линейной экстраполяции; startPos, endPos: концы линейной интерполяции.
	idVec3 linearStartValue, linearSpeed, linearBaseSpeed, startPos, endPos;
// [EN] angularStartValue, angularSpeed, angularBaseSpeed: angular extrapolation parameters; startAng, endAng: angular interpolation endpoints (degrees).
// [RU] angularStartValue, angularSpeed, angularBaseSpeed: параметры угловой экстраполяции; startAng, endAng: концы угловой интерполяции (градусы).
	idAngles angularStartValue, angularSpeed, angularBaseSpeed, startAng, endAng;

// [EN] Read clock, rest marker, world origin and world angles.
// [RU] Читаем часы, отметку покоя, мировое положение и мировые углы.
	current.time = msg.ReadLong();
	current.atRest = msg.ReadLong();
	current.origin[0] = msg.ReadFloat();
	current.origin[1] = msg.ReadFloat();
	current.origin[2] = msg.ReadFloat();
	current.angles[0] = msg.ReadFloat();
	current.angles[1] = msg.ReadFloat();
	current.angles[2] = msg.ReadFloat();
// [EN] Reconstruct local origin/angles from their deltas relative to the world values.
// [RU] Восстанавливаем локальные origin/углы из их дельт относительно мировых значений.
	current.localOrigin[0] = msg.ReadDeltaFloat( current.origin[0] );
	current.localOrigin[1] = msg.ReadDeltaFloat( current.origin[1] );
	current.localOrigin[2] = msg.ReadDeltaFloat( current.origin[2] );
	current.localAngles[0] = msg.ReadDeltaFloat( current.angles[0] );
	current.localAngles[1] = msg.ReadDeltaFloat( current.angles[1] );
	current.localAngles[2] = msg.ReadDeltaFloat( current.angles[2] );

// [EN] Linear extrapolation block: read type, times and vectors (all deltas from 0) and rebuild the curve.
// [RU] Блок линейной экстраполяции: читаем тип, времена и векторы (все дельты от 0) и пересобираем кривую.
	linearType = (extrapolation_t) msg.ReadBits( 8 );
	startTime = msg.ReadDeltaFloat( 0.0f );
	duration = msg.ReadDeltaFloat( 0.0f );
	linearStartValue[0] = msg.ReadDeltaFloat( 0.0f );
	linearStartValue[1] = msg.ReadDeltaFloat( 0.0f );
	linearStartValue[2] = msg.ReadDeltaFloat( 0.0f );
	linearSpeed[0] = msg.ReadDeltaFloat( 0.0f );
	linearSpeed[1] = msg.ReadDeltaFloat( 0.0f );
	linearSpeed[2] = msg.ReadDeltaFloat( 0.0f );
	linearBaseSpeed[0] = msg.ReadDeltaFloat( 0.0f );
	linearBaseSpeed[1] = msg.ReadDeltaFloat( 0.0f );
	linearBaseSpeed[2] = msg.ReadDeltaFloat( 0.0f );
	current.linearExtrapolation.Init( startTime, duration, linearStartValue, linearBaseSpeed, linearSpeed, linearType );

// [EN] Angular extrapolation block: same layout as linear.
// [RU] Блок угловой экстраполяции: та же раскладка, что и линейная.
	angularType = (extrapolation_t) msg.ReadBits( 8 );
	startTime = msg.ReadDeltaFloat( 0.0f );
	duration = msg.ReadDeltaFloat( 0.0f );
	angularStartValue[0] = msg.ReadDeltaFloat( 0.0f );
	angularStartValue[1] = msg.ReadDeltaFloat( 0.0f );
	angularStartValue[2] = msg.ReadDeltaFloat( 0.0f );
	angularSpeed[0] = msg.ReadDeltaFloat( 0.0f );
	angularSpeed[1] = msg.ReadDeltaFloat( 0.0f );
	angularSpeed[2] = msg.ReadDeltaFloat( 0.0f );
	angularBaseSpeed[0] = msg.ReadDeltaFloat( 0.0f );
	angularBaseSpeed[1] = msg.ReadDeltaFloat( 0.0f );
	angularBaseSpeed[2] = msg.ReadDeltaFloat( 0.0f );
	current.angularExtrapolation.Init( startTime, duration, angularStartValue, angularBaseSpeed, angularSpeed, angularType );

// [EN] Linear interpolation block: start time, accel, decel, duration and two vectors.
// [RU] Блок линейной интерполяции: время старта, разгон, торможение, длительность и два вектора.
	startTime = msg.ReadDeltaFloat( 0.0f );
	accelTime = msg.ReadDeltaFloat( 0.0f );
	decelTime = msg.ReadDeltaFloat( 0.0f );
	duration = msg.ReadDeltaFloat( 0.0f );
	startPos[0] = msg.ReadDeltaFloat( 0.0f );
	startPos[1] = msg.ReadDeltaFloat( 0.0f );
	startPos[2] = msg.ReadDeltaFloat( 0.0f );
	endPos[0] = msg.ReadDeltaFloat( 0.0f );
	endPos[1] = msg.ReadDeltaFloat( 0.0f );
	endPos[2] = msg.ReadDeltaFloat( 0.0f );
	current.linearInterpolation.Init( startTime, accelTime, decelTime, duration, startPos, endPos );

// [EN] Angular interpolation block: same times and two angle vectors.
// [RU] Блок угловой интерполяции: те же времена и два вектора углов.
	startTime = msg.ReadDeltaFloat( 0.0f );
	accelTime = msg.ReadDeltaFloat( 0.0f );
	decelTime = msg.ReadDeltaFloat( 0.0f );
	duration = msg.ReadDeltaFloat( 0.0f );
	startAng[0] = msg.ReadDeltaFloat( 0.0f );
	startAng[1] = msg.ReadDeltaFloat( 0.0f );
	startAng[2] = msg.ReadDeltaFloat( 0.0f );
	endAng[0] = msg.ReadDeltaFloat( 0.0f );
	endAng[1] = msg.ReadDeltaFloat( 0.0f );
	endAng[2] = msg.ReadDeltaFloat( 0.0f );
	current.angularInterpolation.Init( startTime, accelTime, decelTime, duration, startAng, endAng );

// [EN] World axis is rebuilt from the restored world angles (the snapshot stores only angles).
// [RU] Мировая ось восстанавливается из восстановленных мировых углов (в снапшоте хранятся только углы).
	current.axis = current.angles.ToMat3();

// [EN] Place the collision model at the restored pose. Note: localOrigin/localAngles may not exactly match origin/angles because axis is derived from angles only, and spline/pusher state is not restored from snapshots.
// [RU] Ставим коллизионную модель в восстановленное положение. Примечание: localOrigin/localAngles могут не совпадать точно с origin/angles, так как axis выводится только из углов, а состояние сплайна/pusher из снапшотов не восстанавливается.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
}
