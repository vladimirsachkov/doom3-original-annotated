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

// [EN] Include guard: prevents this header from being included twice in one translation unit.
// [RU] Защита от повторного включения заголовка в одной единице трансляции.
#ifndef __PHYSICS_PARAMETRIC_H__
#define __PHYSICS_PARAMETRIC_H__

// [EN] Existing header remark translated: "Parametric physics".
// [EN] It is used for predefined or scripted motion: the motion of an object is
// [EN] completely parametrized, and by adjusting the parameters the object is forced
// [EN] to follow a predefined path. Typical uses are doors, bridges, rotating fans etc.
// [RU] Перевод исходного комментария: «Параметрическая физика».
// [RU] Используется для заранее заданного или скриптового движения: движение объекта
// [RU] полностью параметризовано, и, изменяя параметры, объект заставляют следовать
// [RU] по заранее заданному пути. Типичные применения — двери, мосты, вращающиеся
// [RU] вентиляторы и т.п.
/*
===================================================================================

	Parametric physics

	Used for predefined or scripted motion. The motion of an object is completely
	parametrized. By adjusting the parameters an object is forced to follow a
	predefined path. The parametric physics is typically used for doors, bridges,
	rotating fans etc.

===================================================================================
*/

/*
===============================================================================
[EN] parametricPState_t (struct parametricPState_s): one complete kinematic
     state snapshot of a parametric physics object. Two copies live inside
     idPhysics_Parametric: 'current' (live state) and 'saved' (in-memory
     snapshot used by SaveState/RestoreState for prediction or rollback).
     Units: times are milliseconds of game time (gameLocal.time / endTimeMSec),
     angles are degrees, positions are world units.
[RU] parametricPState_t (struct parametricPState_s): полный снимок
     кинематического состояния параметрического физического объекта. Внутри
     idPhysics_Parametric хранятся две копии: 'current' (текущее состояние) и
     'saved' (снимок в памяти для SaveState/RestoreState — предсказание/откат).
     Единицы: время — миллисекунды игрового времени (gameLocal.time /
     endTimeMSec), углы — градусы, позиции — мировые юниты.
===============================================================================
*/
typedef struct parametricPState_s {
// [EN] time: game time in milliseconds at which this state was last evaluated (physics clock).
// [RU] time: игровое время в миллисекундах, когда состояние последний раз вычислялось (часы физики).
	int										time;					// physics time
// [EN] atRest: -1 while the object is moving/active; otherwise the game time (ms) when it went to sleep (>= 0).
// [RU] atRest: -1 пока объект движется/активен; иначе игровое время (мс), когда он остановился (>= 0).
	int										atRest;					// set when simulation is suspended
// [EN] origin: final world-space origin (world units), after local trajectory and master transform are applied.
// [RU] origin: итоговое мировое положение (origin) в мировых юнитах после применения локальной траектории и мастера.
	idVec3									origin;					// world origin
// [EN] angles: final world-space orientation as Euler angles in degrees (pitch, yaw, roll).
// [RU] angles: итоговая мировая ориентация в виде углов Эйлера в градусах (pitch, yaw, roll).
	idAngles								angles;					// world angles
// [EN] axis: final world-space orientation as a 3x3 rotation matrix derived from 'angles' (and master axis).
// [RU] axis: итоговая мировая ориентация в виде матрицы вращения 3x3, полученной из 'angles' (и оси мастера).
	idMat3									axis;					// world axis
// [EN] localOrigin: origin in the object's own (un-mastered) space produced by the active trajectory curve or spline.
// [RU] localOrigin: положение в собственном (без учёта мастера) пространстве, вычисленное активной кривой или сплайном.
	idVec3									localOrigin;			// local origin
// [EN] localAngles: local orientation in degrees produced by the active angular curve (or spline tangent).
// [RU] localAngles: локальная ориентация в градусах, вычисленная активной угловой кривой (или касательной сплайна).
	idAngles								localAngles;			// local angles
// [EN] linearExtrapolation: idExtrapolate curve giving position over time from a start value and speeds (time-based formula).
// [RU] linearExtrapolation: кривая idExtrapolate, задающая положение от времени по стартовому значению и скоростям.
	idExtrapolate<idVec3>					linearExtrapolation;	// extrapolation based description of the position over time
// [EN] angularExtrapolation: idExtrapolate curve giving orientation in degrees over time from a start angle and angular speeds.
// [RU] angularExtrapolation: кривая idExtrapolate, задающая ориентацию в градусах от времени по стартовому углу и угловым скоростям.
	idExtrapolate<idAngles>					angularExtrapolation;	// extrapolation based description of the orientation over time
// [EN] linearInterpolation: accel/decel linear interpolation between two positions; when its duration != 0 it overrides linearExtrapolation.
// [RU] linearInterpolation: линейная интерполяция между двумя позициями с разгоном/торможением; при duration != 0 заменяет linearExtrapolation.
	idInterpolateAccelDecelLinear<idVec3>	linearInterpolation;	// interpolation based description of the position over time
// [EN] angularInterpolation: accel/decel linear interpolation between two orientations in degrees; overrides angularExtrapolation when duration != 0.
// [RU] angularInterpolation: линейная интерполяция между двумя ориентациями в градусах с разгоном/торможением; при duration != 0 заменяет angularExtrapolation.
	idInterpolateAccelDecelLinear<idAngles>	angularInterpolation;	// interpolation based description of the orientation over time
// [EN] spline: optional spline path for position (owned by this state; deleted by ~idPhysics_Parametric and SetSpline; NULL = no spline).
// [RU] spline: необязательный сплайн-путь положения (принадлежит состоянию; удаляется в ~idPhysics_Parametric и SetSpline; NULL = сплайна нет).
	idCurve_Spline<idVec3> *				spline;					// spline based description of the position over time
// [EN] splineInterpolate: accel/decel interpolation of distance along the spline (from 0 to spline length) used as time -> length mapping.
// [RU] splineInterpolate: интерполяция пройденного расстояния вдоль сплайна (от 0 до длины) с разгоном/торможением; отображает время в длину.
	idInterpolateAccelDecelLinear<float>	splineInterpolate;		// position along the spline over time
// [EN] useSplineAngles: if true, localAngles are taken from the spline's first derivative (tangent) so the object faces along the path.
// [RU] useSplineAngles: если true, localAngles берутся из первой производной сплайна (касательной), чтобы объект смотрел вдоль пути.
	bool									useSplineAngles;		// set the orientation using the spline
} parametricPState_t;

/*
===============================================================================
[EN] idPhysics_Parametric: parametric (kinematic, scripted) physics model.
     Instead of simulating forces and mass, every frame Evaluate() computes
     the object's origin/axis from curves chosen by the owner:
       - linear/angular extrapolation (SetLinearExtrapolation / SetAngularExtrapolation),
       - accel/decel interpolation (SetLinearInterpolation / SetAngularInterpolation),
       - or a spline path with optional tangent orientation (SetSpline).
     It lives inside an entity (usually idEntity/idMover-derived classes such as
     doors, platforms, rotating fans); the entity creates it, owns it and calls
     the Set* methods from script/Spawn or mover code. The physics object itself
     owns the clipModel passed to SetClipModel and the spline passed to SetSpline.
     Extra modes: pusher (ClipPush moves other entities out of the way, can block
     the motion) and master (motion is expressed relative to another entity).
[RU] idPhysics_Parametric: параметрическая (кинематическая, сценарная) физика.
     Вместо симуляции сил и массы каждый кадр Evaluate() вычисляет origin/axis
     объекта по кривым, заданным владельцем:
       - линейная/угловая экстраполяция (SetLinearExtrapolation / SetAngularExtrapolation),
       - интерполяция с разгоном/торможением (SetLinearInterpolation / SetAngularInterpolation),
       - либо сплайн-путь с необязательной ориентацией по касательной (SetSpline).
     Объект живёт внутри сущности (обычно наследники idEntity/idMover: двери,
     платформы, вентиляторы); сущность создаёт его, владеет им и вызывает Set*
     из скрипта/Spawn или кода движимых объектов. Сама физика владеет clipModel,
     переданной в SetClipModel, и сплайном, переданным в SetSpline.
     Дополнительные режимы: pusher (ClipPush расталкивает сущности и может
     заблокировать движение) и master (движение задаётся относительно другой
     сущности).
===============================================================================
*/
class idPhysics_Parametric : public idPhysics_Base {

public:
// [EN] Registers the class with the Doom 3 class/reflection system (macro is untouched).
// [RU] Регистрирует класс в системе классов/рефлексии Doom 3 (макрос не изменён).
	CLASS_PROTOTYPE( idPhysics_Parametric );

/*
================
[EN] Constructor: creates an object at the origin with identity axis, all motion curves empty (EXTRAPOLATION_NONE) and no clip model/spline.
[RU] Конструктор: создаёт объект в начале координат с единичной осью, пустыми кривыми движения (EXTRAPOLATION_NONE) и без clip-модели/сплайна.
================
*/
							idPhysics_Parametric( void );
/*
================
[EN] Destructor: deletes the clip model and the current spline (owned resources).
[RU] Деструктор: удаляет clip-модель и текущий сплайн (ресурсы, которыми владеет объект).
================
*/
							~idPhysics_Parametric( void );

/*
================
[EN] Serializes the whole physics object (both current and saved states, clip model, pusher flags, last push trace, master flags) into a savegame; the spline itself is saved by the owning entity.
[RU] Сериализует весь физический объект (состояния current и saved, clip-модель, флаги pusher, последний trace толчка, флаги мастера) в сохранение игры; сам сплайн сохраняет сущность-владелец.
@param savefile [EN] Savegame file writer to append data to. [RU] Файл сохранения, в который дописываются данные.
================
*/
	void					Save( idSaveGame *savefile ) const;
/*
================
[EN] Reads back everything written by Save(), recreating the clip model link and both parametric states; the spline is restored separately by the owning entity.
[RU] Читает всё, что записал Save(), восстанавливая привязку clip-модели и оба параметрических состояния; сплайн восстанавливается отдельно сущностью-владельцем.
@param savefile [EN] Savegame file reader positioned after the data written by Save(). [RU] Файл сохранения, позиция чтения сразу после данных Save().
================
*/
	void					Restore( idRestoreGame *savefile );

/*
================
[EN] Turns on pusher mode: during Evaluate the object pushes entities in its way and stops (isBlocked) if the push is blocked. Requires a clip model.
[RU] Включает режим pusher: при Evaluate объект расталкивает сущности на пути и останавливается (isBlocked), если толчок заблокирован. Требует clip-модель.
@param flags [EN] Bitmask of PUSHFL_* flags passed to idPush::ClipPush (ONLYMOVEABLE, NOGROUNDENTITIES, CLIP, CRUSH, APPLYIMPULSE). [RU] Битовая маска флагов PUSHFL_* для idPush::ClipPush (ONLYMOVEABLE, NOGROUNDENTITIES, CLIP, CRUSH, APPLYIMPULSE).
================
*/
	void					SetPusher( int flags );
/*
================
[EN] Returns true if pusher mode was enabled with SetPusher.
[RU] Возвращает true, если режим pusher включён через SetPusher.
@return [EN] True when this physics object pushes other entities while moving. [RU] True, если объект расталкивает другие сущности при движении.
================
*/
	bool					IsPusher( void ) const;

/*
================
[EN] Sets the position by an extrapolation formula (no stop, linear, accel/decel linear or sine). Resets current.time to gameLocal.time, sets localOrigin = base and activates the object. Does not touch angular motion or interpolation.
[RU] Задаёт положение формулой экстраполяции (без остановки, линейная, с разгоном/торможением или синус). Сбрасывает current.time в gameLocal.time, ставит localOrigin = base и активирует объект. Угловое движение и интерполяцию не трогает.
@param type [EN] extrapolation_t flags: formula (NONE, LINEAR, ACCELLINEAR, DECELLINEAR, ACCELSINE, DECELSINE) optionally OR-ed with NOSTOP. [RU] Флаги extrapolation_t: формула (NONE, LINEAR, ACCELLINEAR, DECELLINEAR, ACCELSINE, DECELSINE) и, при необходимости, NOSTOP.
@param time [EN] Start time of the motion in milliseconds (game time). [RU] Время начала движения в миллисекундах (игровое время).
@param duration [EN] Length of the motion in milliseconds (used by decaying modes and for stopping). [RU] Длительность движения в миллисекундах (для затухающих режимов и остановки).
@param base [EN] Starting local origin in world units. [RU] Начальное локальное положение в мировых юнитах.
@param speed [EN] Additional speed vector in units per second. [RU] Дополнительный вектор скорости в юнитах в секунду.
@param baseSpeed [EN] Base speed vector in units per second (constant component of the formula). [RU] Базовый вектор скорости в юнитах в секунду (постоянная составляющая формулы).
================
*/
	void					SetLinearExtrapolation( extrapolation_t type, int time, int duration, const idVec3 &base, const idVec3 &speed, const idVec3 &baseSpeed );
/*
================
[EN] Sets the orientation by an extrapolation formula. Resets current.time to gameLocal.time, sets localAngles = base and activates the object. Does not touch position or interpolation.
[RU] Задаёт ориентацию формулой экстраполяции. Сбрасывает current.time в gameLocal.time, ставит localAngles = base и активирует объект. Положение и интерполяцию не трогает.
@param type [EN] extrapolation_t flags selecting the angle formula, optionally OR-ed with NOSTOP. [RU] Флаги extrapolation_t, задающие формулу угла, при необходимости с NOSTOP.
@param time [EN] Start time of the rotation in milliseconds (game time). [RU] Время начала вращения в миллисекундах (игровое время).
@param duration [EN] Length of the rotation in milliseconds. [RU] Длительность вращения в миллисекундах.
@param base [EN] Starting local angles in degrees. [RU] Начальные локальные углы в градусах.
@param speed [EN] Additional angular speed in degrees per second. [RU] Дополнительная угловая скорость в градусах в секунду.
@param baseSpeed [EN] Base angular speed in degrees per second (constant component). [RU] Базовая угловая скорость в градусах в секунду (постоянная составляющая).
================
*/
	void					SetAngularExtrapolation( extrapolation_t type, int time, int duration, const idAngles &base, const idAngles &speed, const idAngles &baseSpeed );
/*
================
[EN] Returns the extrapolation_t flags currently used for the linear (position) motion.
[RU] Возвращает флаги extrapolation_t, используемые сейчас для линейного движения (положения).
@return [EN] Current linear extrapolation type flags. [RU] Текущие флаги типа линейной экстраполяции.
================
*/
	extrapolation_t			GetLinearExtrapolationType( void ) const;
/*
================
[EN] Returns the extrapolation_t flags currently used for the angular (orientation) motion.
[RU] Возвращает флаги extrapolation_t, используемые сейчас для углового движения (ориентации).
@return [EN] Current angular extrapolation type flags. [RU] Текущие флаги типа угловой экстраполяции.
================
*/
	extrapolation_t			GetAngularExtrapolationType( void ) const;

/*
================
[EN] Moves the object from startPos to endPos over duration with acceleration/deceleration ramps. While duration != 0 this interpolation overrides linearExtrapolation in Evaluate (unless a spline is set).
[RU] Двигает объект от startPos к endPos за duration с разгоном и торможением. Пока duration != 0, эта интерполяция заменяет linearExtrapolation в Evaluate (если не задан сплайн).
@param time [EN] Start time in milliseconds (game time). [RU] Время начала в миллисекундах (игровое время).
@param accelTime [EN] Acceleration ramp length in milliseconds. [RU] Длительность разгона в миллисекундах.
@param decelTime [EN] Deceleration ramp length in milliseconds. [RU] Длительность торможения в миллисекундах.
@param duration [EN] Total motion duration in milliseconds; 0 disables this interpolation. [RU] Полная длительность движения в миллисекундах; 0 отключает интерполяцию.
@param startPos [EN] Starting local origin in world units. [RU] Начальное локальное положение в мировых юнитах.
@param endPos [EN] Ending local origin in world units. [RU] Конечное локальное положение в мировых юнитах.
================
*/
	void					SetLinearInterpolation( int time, int accelTime, int decelTime, int duration, const idVec3 &startPos, const idVec3 &endPos );
/*
================
[EN] Rotates the object from startAng to endAng over duration with acceleration/deceleration ramps. While duration != 0 this interpolation overrides angularExtrapolation in Evaluate.
[RU] Поворачивает объект от startAng к endAng за duration с разгоном и торможением. Пока duration != 0, эта интерполяция заменяет angularExtrapolation в Evaluate.
@param time [EN] Start time in milliseconds (game time). [RU] Время начала в миллисекундах (игровое время).
@param accelTime [EN] Acceleration ramp length in milliseconds. [RU] Длительность разгона в миллисекундах.
@param decelTime [EN] Deceleration ramp length in milliseconds. [RU] Длительность торможения в миллисекундах.
@param duration [EN] Total rotation duration in milliseconds; 0 disables this interpolation. [RU] Полная длительность вращения в миллисекундах; 0 отключает интерполяцию.
@param startAng [EN] Starting local angles in degrees. [RU] Начальные локальные углы в градусах.
@param endAng [EN] Ending local angles in degrees. [RU] Конечные локальные углы в градусах.
================
*/
	void					SetAngularInterpolation( int time, int accelTime, int decelTime, int duration, const idAngles &startAng, const idAngles &endAng );

/*
================
[EN] Gives the object a spline path. The physics object takes ownership of spline (any previous spline is deleted) and computes the spline's time span and length for splineInterpolate. A spline takes priority over the linear extrapolation/interpolation in Evaluate. Pass NULL to remove the spline.
[RU] Задаёт объекту сплайн-путь. Физика забирает spline в собственность (старый сплайн удаляется) и вычисляет диапазон времени и длину сплайна для splineInterpolate. В Evaluate сплайн имеет приоритет над линейной экстраполяцией/интерполяцией. Передайте NULL, чтобы убрать сплайн.
@param spline [EN] New spline path (ownership transferred, may be NULL); deleted by SetSpline/destructor. [RU] Новый сплайн-путь (владение передаётся, может быть NULL); удаляется в SetSpline/деструкторе.
@param accelTime [EN] Acceleration ramp in milliseconds for travelling along the spline. [RU] Разгон в миллисекундах при движении вдоль сплайна.
@param decelTime [EN] Deceleration ramp in milliseconds for travelling along the spline. [RU] Торможение в миллисекундах при движении вдоль сплайна.
@param useSplineAngles [EN] If true, orientation follows the spline tangent instead of angular curves. [RU] Если true, ориентация следует касательной сплайна вместо угловых кривых.
================
*/
	void					SetSpline( idCurve_Spline<idVec3> *spline, int accelTime, int decelTime, bool useSplineAngles );
/*
================
[EN] Returns the current spline path (owned by this object) or NULL.
[RU] Возвращает текущий сплайн-путь (принадлежит объекту) или NULL.
@return [EN] Spline pointer or NULL. [RU] Указатель на сплайн или NULL.
================
*/
	idCurve_Spline<idVec3> *GetSpline( void ) const;
/*
================
[EN] Returns the spline acceleration ramp in milliseconds (stored as float, returned as int).
[RU] Возвращает длительность разгона по сплайну в миллисекундах (хранится как float, возвращается как int).
@return [EN] Acceleration time in milliseconds. [RU] Время разгона в миллисекундах.
================
*/
	int						GetSplineAcceleration( void ) const;
/*
================
[EN] Returns the spline deceleration ramp in milliseconds (stored as float, returned as int).
[RU] Возвращает длительность торможения по сплайну в миллисекундах (хранится как float, возвращается как int).
@return [EN] Deceleration time in milliseconds. [RU] Время торможения в миллисекундах.
================
*/
	int						GetSplineDeceleration( void ) const;
/*
================
[EN] Returns true if orientation is taken from the spline tangent (useSplineAngles).
[RU] Возвращает true, если ориентация берётся из касательной сплайна (useSplineAngles).
@return [EN] True when spline angles are used. [RU] True, когда используются углы сплайна.
================
*/
	bool					UsingSplineAngles( void ) const;

/*
================
[EN] Outputs the current local (un-mastered) origin of the object.
[RU] Выводит текущее локальное (без учёта мастера) положение объекта.
@param curOrigin [EN] Receives the local origin in world units. [RU] Получает локальное положение в мировых юнитах.
================
*/
	void					GetLocalOrigin( idVec3 &curOrigin ) const;
/*
================
[EN] Outputs the current local (un-mastered) orientation in degrees.
[RU] Выводит текущую локальную (без учёта мастера) ориентацию в градусах.
@param curAngles [EN] Receives the local Euler angles in degrees. [RU] Получает локальные углы Эйлера в градусах.
================
*/
	void					GetLocalAngles( idAngles &curAngles ) const;

/*
================
[EN] Outputs the current world-space orientation in degrees (current.angles).
[RU] Выводит текущую мировую ориентацию в градусах (current.angles).
@param curAngles [EN] Receives the world Euler angles in degrees. [RU] Получает мировые углы Эйлера в градусах.
================
*/
	void					GetAngles( idAngles &curAngles ) const;

// [EN] Existing remark translated: common physics interface implemented for idPhysics;
// [EN] most methods are simple stubs because parametric motion ignores forces, mass and external pushes.
// [RU] Перевод исходного комментария: общий интерфейс физики из idPhysics;
// [RU] большинство методов — простые заглушки, так как параметрическое движение игнорирует силы, массу и внешние толчки.
public:	// common physics interface
/*
================
[EN] Gives the object its collision clip model; takes ownership of model, deletes the previous one when freeOld is true and links the model at the current origin/axis.
[RU] Задаёт объекту его коллизионную clip-модель; забирает model в собственность, удаляет предыдущую при freeOld == true и привязывает модель в текущих origin/axis.
@param model [EN] Clip model to use (must not be NULL); ownership passes to this physics object. [RU] Clip-модель (не NULL); владение переходит к этой физике.
@param density [EN] Unused: parametric objects have no mass/density simulation. [RU] Не используется: у параметрического объекта нет симуляции массы/плотности.
@param id [EN] Unused clip model index (only one model is supported). [RU] Неиспользуемый индекс clip-модели (поддерживается только одна модель).
@param freeOld [EN] If true, delete the previous clip model when it differs from model. [RU] Если true, удалить предыдущую clip-модель, если она отличается от model.
================
*/
	void					SetClipModel( idClipModel *model, float density, int id = 0, bool freeOld = true );
/*
================
[EN] Returns the object's clip model (or NULL if none was set); id is ignored.
[RU] Возвращает clip-модель объекта (или NULL, если она не задана); id игнорируется.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] The clip model pointer or NULL. [RU] Указатель на clip-модель или NULL.
================
*/
	idClipModel *			GetClipModel( int id = 0 ) const;
/*
================
[EN] Returns 1 if a clip model is set, otherwise 0.
[RU] Возвращает 1, если clip-модель задана, иначе 0.
@return [EN] Number of clip models (0 or 1). [RU] Количество clip-моделей (0 или 1).
================
*/
	int						GetNumClipModels( void ) const;

/*
================
[EN] No-op stub: parametric objects are kinematic, so mass is ignored. Exists only to satisfy idPhysics.
[RU] Пустая заглушка: параметрические объекты кинематичны, масса игнорируется. Нужна только для интерфейса idPhysics.
@param mass [EN] Ignored mass value. [RU] Игнорируемое значение массы.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
	void					SetMass( float mass, int id = -1 );
/*
================
[EN] Returns 0.0f always: parametric objects have no simulated mass.
[RU] Всегда возвращает 0.0f: у параметрических объектов нет симулируемой массы.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Always 0.0f. [RU] Всегда 0.0f.
================
*/
	float					GetMass( int id = -1 ) const;

/*
================
[EN] Sets the collision contents mask of the clip model (if present); controls what the object collides with.
[RU] Задаёт маску collision contents у clip-модели (если она есть); определяет, с чем объект сталкивается.
@param contents [EN] Collision contents bitmask (CONTENTS_* flags). [RU] Битовая маска содержимого для коллизий (флаги CONTENTS_*).
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
	void					SetContents( int contents, int id = -1 );
/*
================
[EN] Returns the clip model's collision contents mask, or 0 when there is no clip model.
[RU] Возвращает маску collision contents clip-модели или 0, если clip-модели нет.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Contents bitmask or 0. [RU] Маска содержимого или 0.
================
*/
	int						GetContents( int id = -1 ) const;

/*
================
[EN] Returns the clip model bounds in local space, or the empty base-class bounds when no clip model is set.
[RU] Возвращает локальные границы clip-модели или пустые границы базового класса, если clip-модели нет.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to the bounds. [RU] Ссылка на границы (bounds).
================
*/
	const idBounds &		GetBounds( int id = -1 ) const;
/*
================
[EN] Returns the clip model bounds in absolute world space, or the base-class absolute bounds when no clip model is set.
[RU] Возвращает абсолютные мировые границы clip-модели или абсолютные границы базового класса, если clip-модели нет.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to the absolute bounds. [RU] Ссылка на абсолютные границы.
================
*/
	const idBounds &		GetAbsBounds( int id = -1 ) const;

/*
================
[EN] Called every physics frame: computes localOrigin/localAngles from the active curves (or spline), applies the master transform, performs the pusher ClipPush (reverting and returning false if blocked), links the clip model, updates current.time and puts the object to rest when all curves are done. Returns true if origin or axis changed.
[RU] Вызывается каждый физический кадр: вычисляет localOrigin/localAngles по активным кривым (или сплайну), применяет преобразование мастера, выполняет pusher ClipPush (откатывает движение и возвращает false при блокировке), привязывает clip-модель, обновляет current.time и усыпляет объект, когда все кривые завершены. Возвращает true, если origin или axis изменились.
@param timeStepMSec [EN] Frame delta in milliseconds; unused by this implementation. [RU] Шаг кадра в миллисекундах; в этой реализации не используется.
@param endTimeMSec [EN] Target game time in milliseconds for which the motion is evaluated. [RU] Целевое игровое время в миллисекундах, на которое вычисляется движение.
@return [EN] True if the world origin or axis changed during this evaluation. [RU] True, если мировые origin или axis изменились при этом вычислении.
================
*/
	bool					Evaluate( int timeStepMSec, int endTimeMSec );
/*
================
[EN] Re-synchronizes the motion when physics time jumps: shifts all curve start times by (endTimeMSec - current.time) and sets current.time = endTimeMSec so the trajectory continues from the same phase.
[RU] Синхронизирует движение при скачке времени: сдвигает стартовые времена всех кривых на (endTimeMSec - current.time) и ставит current.time = endTimeMSec, чтобы траектория продолжилась с той же фазы.
@param endTimeMSec [EN] New game time in milliseconds. [RU] Новое игровое время в миллисекундах.
================
*/
	void					UpdateTime( int endTimeMSec );
/*
================
[EN] Returns the physics time (ms) at which the object was last evaluated.
[RU] Возвращает время физики (мс), на которое объект вычислялся последний раз.
@return [EN] current.time in milliseconds. [RU] current.time в миллисекундах.
================
*/
	int						GetTime( void ) const;

/*
================
[EN] Wakes the object: clears the rest timestamp (atRest = -1) and tells the entity to become active for physics thinking.
[RU] Будит объект: сбрасывает отметку покоя (atRest = -1) и просит сущность снова думать в физическом тике.
================
*/
	void					Activate( void );
/*
================
[EN] Returns true if the object is sleeping (atRest >= 0).
[RU] Возвращает true, если объект спит (atRest >= 0).
@return [EN] True when the object is at rest. [RU] True, когда объект в покое.
================
*/
	bool					IsAtRest( void ) const;
/*
================
[EN] Returns the game time (ms) when the object went to rest, or -1 if it is not at rest.
[RU] Возвращает игровое время (мс), когда объект остановился, или -1, если он не в покое.
@return [EN] Rest start time in milliseconds, or -1. [RU] Время начала покоя в миллисекундах или -1.
================
*/
	int						GetRestStartTime( void ) const;
/*
================
[EN] Always false: parametric objects cannot be pushed by other physics objects, only they can push others.
[RU] Всегда false: параметрические объекты нельзя толкать другими объектами, толкать могут только они сами.
@return [EN] Always false. [RU] Всегда false.
================
*/
	bool					IsPushable( void ) const;

/*
================
[EN] Saves an in-memory copy of the current state (saved = current) for later RestoreState (e.g. prediction/rollback). Shallow copy: saved.spline points to the same spline.
[RU] Сохраняет копию текущего состояния в памяти (saved = current) для последующего RestoreState (например, предсказание/откат). Копия поверхностная: saved.spline указывает на тот же сплайн.
================
*/
	void					SaveState( void );
/*
================
[EN] Restores the state saved by SaveState (current = saved) and re-links the clip model at the restored transform.
[RU] Восстанавливает состояние, сохранённое SaveState (current = saved), и заново привязывает clip-модель в восстановленном положении.
================
*/
	void					RestoreState( void );

/*
================
[EN] Teleports the object's local origin: writes newOrigin into the linear extrapolation and linear interpolation start values, recomputes localOrigin from the extrapolation at current.time, applies the master transform, re-links the clip model and activates the object. id is ignored.
[RU] Телепортирует локальное положение объекта: записывает newOrigin в стартовые значения линейной экстраполяции и интерполяции, пересчитывает localOrigin по экстраполяции на current.time, применяет мастера, перепривязывает clip-модель и активирует объект. id игнорируется.
@param newOrigin [EN] New local origin in world units. [RU] Новое локальное положение в мировых юнитах.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
	void					SetOrigin( const idVec3 &newOrigin, int id = -1 );
/*
================
[EN] Teleports the object's orientation: converts newAxis to angles, stores them as the angular extrapolation/interpolation start values, recomputes localAngles from the angular extrapolation at current.time, applies the master rotation when mastered and orientated, re-links the clip model and activates the object. id is ignored.
[RU] Телепортирует ориентацию объекта: переводит newAxis в углы, записывает их в стартовые значения угловой экстраполяции/интерполяции, пересчитывает localAngles по угловой экстраполяции на current.time, применяет поворот мастера (если есть мастер и isOrientated), перепривязывает clip-модель и активирует объект. id игнорируется.
@param newAxis [EN] New orientation as a 3x3 rotation matrix (usually world space when not mastered). [RU] Новая ориентация в виде матрицы вращения 3x3 (обычно мировая, если нет мастера).
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
	void					SetAxis( const idMat3 &newAxis, int id = -1 );

/*
================
[EN] Empty no-op in the original: parametric objects ignore external translations because their motion is fully parametrized.
[RU] В оригинале пустая заглушка: параметрические объекты игнорируют внешние сдвиги, так как их движение полностью задано параметрами.
@param translation [EN] Ignored translation vector. [RU] Игнорируемый вектор сдвига.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
	void					Translate( const idVec3 &translation, int id = -1 );
/*
================
[EN] Empty no-op in the original: external rotations are ignored, orientation comes only from the configured curves/spline.
[RU] В оригинале пустая заглушка: внешние повороты игнорируются, ориентация берётся только из заданных кривых/сплайна.
@param rotation [EN] Ignored rotation. [RU] Игнорируемый поворот.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
	void					Rotate( const idRotation &rotation, int id = -1 );

/*
================
[EN] Returns the current world-space origin (current.origin). id is ignored.
[RU] Возвращает текущее мировое положение (current.origin). id игнорируется.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to the world origin. [RU] Ссылка на мировое положение.
================
*/
	const idVec3 &			GetOrigin( int id = 0 ) const;
/*
================
[EN] Returns the current world-space rotation matrix (current.axis). id is ignored.
[RU] Возвращает текущую мировую матрицу вращения (current.axis). id игнорируется.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to the world axis matrix. [RU] Ссылка на мировую матрицу оси.
================
*/
	const idMat3 &			GetAxis( int id = 0 ) const;

/*
================
[EN] Switches the object to constant linear velocity: sets linear extrapolation to LINEAR|NOSTOP from current.origin with the given velocity, clears linear interpolation and activates. Note: an active spline is not cleared and still wins in Evaluate; also the base is current.origin, not localOrigin (original behavior).
[RU] Переключает объект на постоянную линейную скорость: задаёт линейную экстраполяцию LINEAR|NOSTOP от current.origin с указанной скоростью, очищает линейную интерполяцию и активирует объект. Примечание: активный сплайн не очищается и всё равно имеет приоритет в Evaluate; базой служит current.origin, а не localOrigin (поведение оригинала).
@param newLinearVelocity [EN] Velocity vector in world units per second. [RU] Вектор скорости в мировых юнитах в секунду.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
	void					SetLinearVelocity( const idVec3 &newLinearVelocity, int id = 0 );
/*
================
[EN] Switches the object to constant angular velocity: converts the vector into a rotation (axis = normalized vector, angle = magnitude converted with RAD2DEG) and starts LINEAR|NOSTOP angular extrapolation from current.angles; clears angular interpolation and activates. Note: an active spline with useSplineAngles is not cleared (original behavior).
[RU] Переключает объект на постоянную угловую скорость: превращает вектор в поворот (ось = нормализованный вектор, угол = длина, переведённая через RAD2DEG) и запускает угловую экстраполяцию LINEAR|NOSTOP от current.angles; очищает угловую интерполяцию и активирует объект. Примечание: активный сплайн с useSplineAngles не очищается (поведение оригинала).
@param newAngularVelocity [EN] Angular velocity vector: direction is the rotation axis, length is the speed (degrees per second in the original callers). [RU] Вектор угловой скорости: направление — ось вращения, длина — скорость (в оригинальных вызовах в градусах в секунду).
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
================
*/
	void					SetAngularVelocity( const idVec3 &newAngularVelocity, int id = 0 );

/*
================
[EN] Returns a reference to a shared static vector containing the current linear speed of linearExtrapolation at gameLocal.time. Original behavior: ignores interpolation and spline, and the returned reference is overwritten by the next call (not thread-safe).
[RU] Возвращает ссылку на общий статический вектор с текущей линейной скоростью linearExtrapolation на gameLocal.time. Поведение оригинала: интерполяция и сплайн игнорируются, а возвращённая ссылка перезаписывается следующим вызовом (не потокобезопасно).
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to a static velocity vector (units per second). [RU] Ссылка на статический вектор скорости (юниты в секунду).
================
*/
	const idVec3 &			GetLinearVelocity( int id = 0 ) const;
/*
================
[EN] Returns a reference to a shared static vector containing the current angular speed of angularExtrapolation at gameLocal.time converted to an axis*rate vector. Original behavior: ignores interpolation/spline and the static buffer is shared by all calls.
[RU] Возвращает ссылку на общий статический вектор с текущей угловой скоростью angularExtrapolation на gameLocal.time, преобразованной в вектор ось*скорость. Поведение оригинала: интерполяция/сплайн игнорируются, статический буфер общий для всех вызовов.
@param id [EN] Ignored clip model index. [RU] Игнорируемый индекс clip-модели.
@return [EN] Reference to a static angular velocity vector. [RU] Ссылка на статический вектор угловой скорости.
================
*/
	const idVec3 &			GetAngularVelocity( int id = 0 ) const;

/*
================
[EN] Disables collision detection for the clip model without unlinking it from the clip world.
[RU] Отключает обнаружение столкновений для clip-модели, не отвязывая её от clip-мира.
================
*/
	void					DisableClip( void );
/*
================
[EN] Re-enables collision detection for a previously disabled clip model.
[RU] Снова включает обнаружение столкновений для ранее отключённой clip-модели.
================
*/
	void					EnableClip( void );

/*
================
[EN] Removes the clip model from the collision world (it stops colliding until LinkClip is called).
[RU] Убирает clip-модель из мира коллизий (она не сталкивается, пока не вызван LinkClip).
================
*/
	void					UnlinkClip( void );
/*
================
[EN] Inserts (or re-inserts) the clip model into the collision world at the current origin and axis.
[RU] Вставляет (или перевставляет) clip-модель в мир коллизий в текущих origin и axis.
================
*/
	void					LinkClip( void );

/*
================
[EN] Attaches the physics object to a master entity (e.g. a moving door/platform): the current world pose is converted to master-local space and future motion is evaluated relative to the master. Passing NULL detaches and bakes the current world pose as the new local pose. Calling it with a new master while already mastered does nothing in the original.
[RU] Привязывает физический объект к сущности-мастеру (например, к движущейся двери/платформе): текущее мировое положение переводится в локальное пространство мастера, и дальнейшее движение считается относительно мастера. Передача NULL отвязывает объект, фиксируя текущее мировое положение как новое локальное. Повторный вызов с новым мастером, когда объект уже привязан, в оригинале ничего не делает.
@param master [EN] Master entity to follow, or NULL to detach. [RU] Сущность-мастер, за которой следовать, или NULL для отвязки.
@param orientated [EN] If true, the master's rotation also rotates this object's orientation. [RU] Если true, поворот мастера также поворачивает ориентацию этого объекта.
================
*/
	void					SetMaster( idEntity *master, const bool orientated = true );

/*
================
[EN] Returns the push trace from the last Evaluate that blocked the object (when isBlocked), or NULL otherwise.
[RU] Возвращает trace последнего Evaluate, заблокировавшего объект (когда isBlocked), иначе NULL.
@return [EN] Pointer to trace_t with the blocking hit, or NULL. [RU] Указатель на trace_t с препятствием или NULL.
================
*/
	const trace_t *			GetBlockingInfo( void ) const;
/*
================
[EN] Returns the entity that blocked the last pusher move, or NULL if the object is not blocked.
[RU] Возвращает сущность, заблокировавшую последний толчок, или NULL, если объект не заблокирован.
@return [EN] Blocking entity pointer or NULL. [RU] Указатель на блокирующую сущность или NULL.
================
*/
	idEntity *				GetBlockingEntity( void ) const;

/*
================
[EN] Returns the game time (ms) when linear motion ends: last spline time (or 0 for closed/loping splines), interpolation end time, or extrapolation end time (0 if the extrapolation never stops).
[RU] Возвращает игровое время (мс), когда заканчивается линейное движение: время последней точки сплайна (или 0 для замкнутого/зацикленного сплайна), конец интерполяции или конец экстраполяции (0, если экстраполяция не останавливается).
@return [EN] End time in milliseconds or 0. [RU] Время окончания в миллисекундах или 0.
================
*/
	int						GetLinearEndTime( void ) const;
/*
================
[EN] Returns the game time (ms) when angular motion ends: angular interpolation end time if its duration is nonzero, otherwise angular extrapolation end time.
[RU] Возвращает игровое время (мс), когда заканчивается угловое движение: конец угловой интерполяции при ненулевой длительности, иначе конец угловой экстраполяции.
@return [EN] End time in milliseconds or 0. [RU] Время окончания в миллисекундах или 0.
================
*/
	int						GetAngularEndTime( void ) const;

/*
================
[EN] Writes the current kinematic state into a network snapshot delta (time, atRest, world origin/angles, local deltas, extrapolation and interpolation parameters, delta-encoded against zero). The spline and pusher/blocked state are not included.
[RU] Пишет текущее кинематическое состояние в дельту сетевого снапшота (время, atRest, мировые origin/углы, локальные дельты, параметры экстраполяции и интерполяции, сжатые относительно нуля). Сплайн и состояние pusher/blocked не включаются.
@param msg [EN] Snapshot bit message writer. [RU] Писатель битового сообщения снапшота.
================
*/
	void					WriteToSnapshot( idBitMsgDelta &msg ) const;
/*
================
[EN] Reads the state written by WriteToSnapshot, re-initializes the extrapolation/interpolation curves, rebuilds axis from angles and re-links the clip model.
[RU] Читает состояние, записанное WriteToSnapshot, заново инициализирует кривые экстраполяции/интерполяции, восстанавливает axis из angles и перепривязывает clip-модель.
@param msg [EN] Snapshot bit message reader. [RU] Читатель битового сообщения снапшота.
================
*/
	void					ReadFromSnapshot( const idBitMsgDelta &msg );

private:
// [EN] Existing remark translated: parametric physics state.
// [RU] Перевод исходного комментария: параметрическое состояние физики.
	// parametric physics state
// [EN] current: live parametric state (trajectory curves, spline and final world/local transforms) updated by Evaluate.
// [RU] current: текущее параметрическое состояние (кривые траектории, сплайн и итоговые мировые/локальные преобразования), обновляется в Evaluate.
	parametricPState_t		current;
// [EN] saved: copy of current taken by SaveState and restored by RestoreState (in-memory rollback snapshot; spline pointer is shared).
// [RU] saved: копия current, сохраняемая SaveState и восстанавливаемая RestoreState (снимок для отката в памяти; указатель на сплайн общий).
	parametricPState_t		saved;

// [EN] Existing remark translated: pusher settings.
// [RU] Перевод исходного комментария: настройки режима pusher (расталкивания).
	// pusher
// [EN] isPusher: true after SetPusher; makes Evaluate call gameLocal.push.ClipPush to push entities in the way.
// [RU] isPusher: true после SetPusher; заставляет Evaluate вызывать gameLocal.push.ClipPush для расталкивания сущностей на пути.
	bool					isPusher;
// [EN] clipModel: owned collision model linked into gameLocal.clip at the object's pose (deleted in destructor and when replaced); may be NULL.
// [RU] clipModel: принадлежащая объекту коллизионная модель, привязанная к gameLocal.clip в его положении (удаляется в деструкторе и при замене); может быть NULL.
	idClipModel *			clipModel;
// [EN] pushFlags: PUSHFL_* bitmask stored by SetPusher and passed to ClipPush during Evaluate.
// [RU] pushFlags: битовая маска PUSHFL_*, сохранённая SetPusher и передаваемая в ClipPush во время Evaluate.
	int						pushFlags;

// [EN] Existing remark translated: results of the last Evaluate call.
// [RU] Перевод исходного комментария: результаты последнего вызова Evaluate.
	// results of last evaluate
// [EN] pushResults: trace_t filled by ClipPush on the last pusher move; fraction < 1 means the move was blocked and holds the hit information.
// [RU] pushResults: trace_t, заполняемый ClipPush при последнем толчке; fraction < 1 означает, что движение заблокировано, и хранит информацию о столкновении.
	trace_t					pushResults;
// [EN] isBlocked: set by Evaluate when a pusher move was blocked; cleared at the start of every Evaluate.
// [RU] isBlocked: выставляется Evaluate, когда толчок заблокирован; сбрасывается в начале каждого Evaluate.
	bool					isBlocked;

// [EN] Existing remark translated: master entity attachment state.
// [RU] Перевод исходного комментария: состояние привязки к сущности-мастеру.
	// master
// [EN] hasMaster: true when motion is evaluated relative to a master entity set by SetMaster.
// [RU] hasMaster: true, когда движение вычисляется относительно сущности-мастера, заданной SetMaster.
	bool					hasMaster;
// [EN] isOrientated: true when the master's rotation should also rotate this object's orientation.
// [RU] isOrientated: true, когда поворот мастера должен также поворачивать ориентацию этого объекта.
	bool					isOrientated;

private:
/*
================
[EN] Private helper: returns true when all active motion sources are done or disabled (no extrapolation/interpolation/spline left to move the object).
[RU] Приватный помощник: возвращает true, когда все активные источники движения завершены или отключены (ни экстраполяция, ни интерполяция, ни сплайн больше не двигают объект).
@return [EN] True if the object has no remaining motion. [RU] True, если у объекта не осталось движения.
================
*/
	bool					TestIfAtRest( void ) const;
/*
================
[EN] Private helper: marks the object as at rest (atRest = gameLocal.time) and tells the entity it may become inactive for physics.
[RU] Приватный помощник: помечает объект как остановившийся (atRest = gameLocal.time) и сообщает сущности, что она может перестать тикать физику.
================
*/
	void					Rest( void );
};

#endif /* !__PHYSICS_PARAMETRIC_H__ */
