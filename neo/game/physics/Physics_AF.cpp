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

	[EN] File overview (Physics_AF.cpp, part 1): bilingual RU/EN annotation of
	     the Articulated Figure (AF) physics. An AF is a tree of rigid bodies
	     (idAFBody) connected by joints/constraints (idAFConstraint and its
	     subclasses), used for ragdolls, animated machines and monster limbs.
	     This file contains the constraint classes, body/tree helpers and
	     idPhysics_AF, the physics object that steps the simulation.
	     Each constraint builds linear equations every frame:
	       J1 * v1 + J2 * v2 = c1
	     where J1/J2 are Jacobians (rows x 6 spatial DOFs: 3 linear + 3
	     angular), v1/v2 are body spatial velocities and c1 is a velocity-level
	     error correction. Rows and their bounds (lo, hi, e) are passed to an
	     LCP (Linear Complementarity Problem) solver which finds Lagrange
	     multipliers lm; the resulting impulses J^T * lm push the bodies.
	     Terms: AF = articulated figure; constraint/joint = link between two
	     bodies; anchor = connection point stored in body-local space; cone/
	     pyramid limit = angular joint limit; master = body/entity the AF
	     follows; cvar = console variable; ODE = ordinary differential equation
	     (motion integration); snapshot = saved network state; clip model =
	     collision shape registered in the world.
	[RU] Обзор файла (Physics_AF.cpp, часть 1): двуязычная аннотация RU/EN
	     физики сочленённых фигур (Articulated Figure, AF). AF — дерево твёрдых
	     тел (idAFBody), соединённых шарнирами/ограничениями (idAFConstraint и
	     наследники); используется для ragdoll, движущихся механизмов и
	     конечностей монстров. В этом файле — классы ограничений,
	     вспомогательные классы тел/дерева и idPhysics_AF — физический объект,
	     шагающий симуляцию.
	     Каждое ограничение каждый кадр строит линейные уравнения:
	       J1 * v1 + J2 * v2 = c1
	     где J1/J2 — якобианы (строки x 6 пространственных степеней свободы:
	     3 линейные + 3 угловые), v1/v2 — пространственные скорости тел, c1 —
	     поправка ошибки на уровне скорости. Строки и их границы (lo, hi, e)
	     передаются LCP-солверу (задача линейной дополнительности), который
	     находит множители Лагранжа lm; импульсы J^T * lm толкают тела.
	     Термины: AF — сочленённая фигура; ограничение/шарнир — связь двух тел;
	     якорь — точка соединения в локальных координатах тела; лимит-конус/
	     пирамида — угловой лимит шарнира; мастер — тело/сущность, за которой
	     следует AF; cvar — консольная переменная; ОДУ — обыкновенное
	     дифференциальное уравнение (интегрирование движения); снапшот —
	     сохранённое сетевое состояние; клип-модель — форма столкновений,
	     зарегистрированная в мире.

===============================================================================
*/
#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

/*
====================
[EN] CLASS_DECLARATION / END_CLASS: registers idPhysics_AF as a concrete
     subclass of idPhysics_Base in Doom 3's runtime class system (used for
     script/game-class creation and savegames). The class body is in the .h;
     the macro only emits the class-factory glue.
[RU] CLASS_DECLARATION / END_CLASS: регистрирует idPhysics_AF как конкретный
     подкласс idPhysics_Base в системе классов Doom 3 (используется для
     создания из скриптов/игровых классов и сохранений). Тело класса — в .h;
     макрос лишь добавляет служебный код фабрики классов.
====================
*/
CLASS_DECLARATION( idPhysics_Base, idPhysics_AF )
END_CLASS

/*
====================
[EN] Simulation tuning constants (global to Physics_AF.cpp). Positions are in
     Doom world units, angles in degrees unless noted, times in seconds.
[RU] Константы настройки симуляции (глобальные для Physics_AF.cpp). Позиции —
     в юнитах мира Doom, углы — в градусах, если не указано иное, время — в
     секундах.

     ERROR_REDUCTION = 0.5f
     [EN] Fraction of the position/orientation error converted into a
          velocity-level correction per second in ordinary constraint rows.
     [RU] Доля ошибки положения/ориентации, переводимая в поправку скорости за
          секунду в обычных строках ограничений.

     ERROR_REDUCTION_MAX = 256.0f
     [EN] Symmetric clamp on the c1 correction terms (keeps a huge error from
          injecting an explosive velocity).
     [RU] Симметричное ограничение поправок c1 (не даёт большой ошибке влить
          взрывную скорость).

     LIMIT_ERROR_REDUCTION = 0.3f
     [EN] Same error-reduction idea, but used by angular limit constraints
          (limits react more softly than hard joints).
     [RU] Та же идея сглаживания ошибки, но для угловых лимитов (лимиты
          реагируют мягче жёстких шарниров).

     LCP_EPSILON = 1e-7f
     [EN] Default complementarity tolerance for joint rows in the LCP solver.
     [RU] Стандартный допуск дополнительности для строк шарниров в LCP-
          солвере.

     LIMIT_LCP_EPSILON = 1e-4f
     [EN] Looser LCP epsilon for limit rows (stability margin for limits).
     [RU] Более мягкий эпсилон LCP для строк лимитов (запас устойчивости).

     CONTACT_LCP_EPSILON = 1e-6f
     [EN] LCP epsilon for body-environment contact rows.
     [RU] Эпсилон LCP для строк контакта тел с окружением.

     CENTER_OF_MASS_EPSILON = 1e-4f
     [EN] Tolerance used when comparing a body's center of mass with the zero
          vector.
     [RU] Допуск при сравнении центра масс тела с нулевым вектором.

     NO_MOVE_TIME = 1.0f
     [EN] Time in seconds the AF must hardly move before it may fall asleep.
     [RU] Время в секундах, в течение которого AF должна почти не двигаться,
          прежде чем уснуть.

     NO_MOVE_TRANSLATION_TOLERANCE = 10.0f
     [EN] Max body translation (world units) still treated as "no movement".
     [RU] Максимальное смещение тела (юниты мира), всё ещё считающееся
          «отсутствием движения».

     NO_MOVE_ROTATION_TOLERANCE = 10.0f
     [EN] Max body rotation (degrees, compared with idRotation::GetAngle())
          still treated as "no movement".
     [RU] Максимальный поворот тела (градусы, сравнивается с
          idRotation::GetAngle()), всё ещё считающийся «отсутствием движения».

     MIN_MOVE_TIME = -1.0f / MAX_MOVE_TIME = -1.0f
     [EN] Default minimum/maximum awake time limits. Negative values disable the
          limit (the code tests "> 0.0f").
     [RU] Значения по умолчанию для минимального/максимального времени
          бодрствования. Отрицательные значения отключают ограничение (код
          проверяет "> 0.0f").

     IMPULSE_THRESHOLD = 500.0f
     [EN] Impulses smaller than this threshold are ignored to avoid waking the
          AF every frame.
     [RU] Импульсы меньше порога игнорируются, чтобы не будить AF каждый кадр.

     SUSPEND_LINEAR_VELOCITY = 10.0f,
     SUSPEND_ANGULAR_VELOCITY = 15.0f
     [EN] If any body's linear/angular velocity is above these values, the AF
          may not come to rest. Units: world units/s and degrees/s.
     [RU] Если линейная/угловая скорость любого тела выше этих значений, AF не
          может остановиться. Единицы: юниты мира/с и градусы/с.

     SUSPEND_LINEAR_ACCELERATION = 20.0f,
     SUSPEND_ANGULAR_ACCELERATION = 30.0f
     [EN] Same idea for accelerations. Original-code quirk: the constructor sets
          BOTH suspendAcceleration components to SUSPEND_LINEAR_ACCELERATION
          (line ~6614), so SUSPEND_ANGULAR_ACCELERATION is never used in this
          original; preserved as-is.
     [RU] То же для ускорений. Особенность оригинала: конструктор задаёт ОБЕ
          компоненты suspendAcceleration от SUSPEND_LINEAR_ACCELERATION
          (строка ~6614), поэтому SUSPEND_ANGULAR_ACCELERATION в оригинале не
          используется; сохранено как есть.

     vec6_lcp_epsilon (lines 54-55)
     [EN] A 6-component vector whose every component equals LCP_EPSILON; used in
          the base constructor as the default epsilon for 6-row constraints.
     [RU] Шестикомпонентный вектор, все компоненты которого равны LCP_EPSILON;
          используется в базовом конструкторе как эпсилон по умолчанию для
          6-строчных ограничений.
====================
*/
const float ERROR_REDUCTION					= 0.5f;
const float ERROR_REDUCTION_MAX				= 256.0f;
const float LIMIT_ERROR_REDUCTION			= 0.3f;
const float LCP_EPSILON						= 1e-7f;
const float LIMIT_LCP_EPSILON				= 1e-4f;
const float CONTACT_LCP_EPSILON				= 1e-6f;
const float CENTER_OF_MASS_EPSILON			= 1e-4f;
const float NO_MOVE_TIME					= 1.0f;
const float NO_MOVE_TRANSLATION_TOLERANCE	= 10.0f;
const float NO_MOVE_ROTATION_TOLERANCE		= 10.0f;
const float MIN_MOVE_TIME					= -1.0f;
const float MAX_MOVE_TIME					= -1.0f;
const float IMPULSE_THRESHOLD				= 500.0f;
const float SUSPEND_LINEAR_VELOCITY			= 10.0f;
const float SUSPEND_ANGULAR_VELOCITY		= 15.0f;
const float SUSPEND_LINEAR_ACCELERATION		= 20.0f;
const float SUSPEND_ANGULAR_ACCELERATION	= 30.0f;
// [EN] vec6_lcp_epsilon: idVec6 filled with LCP_EPSILON in all 6 components; default LCP epsilon for 6-DOF constraint rows.
// [RU] vec6_lcp_epsilon: idVec6, заполненный LCP_EPSILON во всех 6 компонентах; эпсилон LCP по умолчанию для строк ограничений с 6 степенями свободы.
const idVec6 vec6_lcp_epsilon				= idVec6( LCP_EPSILON, LCP_EPSILON, LCP_EPSILON,
													 LCP_EPSILON, LCP_EPSILON, LCP_EPSILON );

/*
====================
[EN] AF_TIMINGS: compile-time switch that enables the profiling counters and
     timers declared below and the af_showTimings console output inside
     idPhysics_AF::Evaluate(). It is defined unconditionally in this build, so
     the timing code is compiled in; at runtime af_showTimings defaults to 0
     and nothing is printed. Remove/comment the define to compile timers out.
[RU] AF_TIMINGS: переключатель времени компиляции, включающий счётчики и
     таймеры ниже и вывод af_showTimings внутри idPhysics_AF::Evaluate(). В этой
     сборке он определён безусловно, поэтому код замеров компилируется; во
     время работы af_showTimings по умолчанию равен 0 и ничего не печатается.
     Уберите/закомментируйте define, чтобы исключить таймеры из сборки.
====================
*/
#define AF_TIMINGS

/*
====================
[EN] Profiling state for the AF solver (compiled only when AF_TIMINGS is
     defined; these are file-static globals, not per-object fields):
       lastTimerReset        - game time (ms) when timers/counters were last
                               cleared; resets statistics once per period;
       numArticulatedFigures - number of idPhysics_AF::Evaluate() steps
                               accumulated since lastTimerReset (printed with
                               af_showTimings == 2);
       timer_total           - whole idPhysics_AF::Evaluate() step time;
       timer_pc              - time spent solving primary constraints ("pc");
       timer_ac              - time spent solving auxiliary constraints ("ac",
                               includes LCP time; printed as ac - lcp);
       timer_collision       - time spent evaluating contacts and setting up
                               contact constraints;
       timer_lcp             - time spent inside the LCP solver.
     Timer values are measured with idTimer and reported in milliseconds.
[RU] Данные профилирования решателя AF (компилируются только при определённом
     AF_TIMINGS; это статические глобалы файла, а не поля объекта):
       lastTimerReset        - игровое время (мс), когда таймеры/счётчики в
                               последний раз сбрасывались; сброс статистики раз
                               в период;
       numArticulatedFigures - число шагов idPhysics_AF::Evaluate() с
                               последнего сброса (печатается при af_showTimings
                               == 2);
       timer_total           - время всего шага idPhysics_AF::Evaluate();
       timer_pc              - время решения первичных ограничений ("pc");
       timer_ac              - время решения вспомогательных ограничений ("ac",
                               включает LCP; печатается как ac - lcp);
       timer_collision       - время расчёта контактов и настройки контактных
                               ограничений;
       timer_lcp             - время внутри LCP-солвера.
     Значения таймеров измеряются idTimer и выводятся в миллисекундах.
====================
*/
#ifdef AF_TIMINGS
static int lastTimerReset = 0;
static int numArticulatedFigures = 0;
static idTimer timer_total, timer_pc, timer_ac, timer_collision, timer_lcp;
#endif



/*
====================
[EN] idAFConstraint: abstract base for every joint/constraint (fixed, ball and
     socket, universal, hinge, slider, line, plane, spring, contact, friction,
     cone/pyramid limit, suspension). It stores the two constrained bodies
     (body1 and optional body2; body2 == NULL means the constraint is anchored
     to the world or, if present, to the physics master body), the LCP equation
     rows (J1/J2, c1/c2, bounds lo/hi, epsilon e), solver scratch data (invI, J,
     s, lm, firstIndex) and bit flags fl. Derived classes override Evaluate() to
     fill the rows each frame, ApplyFriction() to damp relative motion, and
     Translate()/Rotate()/GetCenter()/DebugDraw()/Save()/Restore().
     constraintType_t (declared in Physics_AF.h) identifies the concrete type:
     this part sets CONSTRAINT_INVALID (base), CONSTRAINT_FIXED,
     CONSTRAINT_BALLANDSOCKETJOINT, CONSTRAINT_UNIVERSALJOINT and
     CONSTRAINT_FRICTION (both friction helpers use CONSTRAINT_FRICTION; the
     saved type is asserted on Restore).
[RU] idAFConstraint: абстрактная база всех шарниров/ограничений (fixed, шар в
     гнезде, универсальный, петля, ползун, линия, плоскость, пружина, контакт,
     трение, лимиты-конус/пирамида, подвеска). Хранит два ограничиваемых тела
     (body1 и необязательный body2; body2 == NULL означает привязку к миру или,
     если есть, к мастер-телу физики), строки LCP-уравнений (J1/J2, c1/c2,
     границы lo/hi, эпсилон e), рабочие данные солвера (invI, J, s, lm,
     firstIndex) и битовые флаги fl. Наследники переопределяют Evaluate() —
     заполнение строк каждый кадр, ApplyFriction() — гашение относительного
     движения, а также Translate()/Rotate()/GetCenter()/DebugDraw()/Save()/
     Restore().
     constraintType_t (объявлен в Physics_AF.h) задаёт конкретный тип: в этой
     части используются CONSTRAINT_INVALID (база), CONSTRAINT_FIXED,
     CONSTRAINT_BALLANDSOCKETJOINT, CONSTRAINT_UNIVERSALJOINT и
     CONSTRAINT_FRICTION (оба помощника трения используют CONSTRAINT_FRICTION;
     сохранённый тип проверяется assert-ом в Restore).
====================
*/
//===============================================================
//
//	idAFConstraint
//
//===============================================================

/*
====================
[EN] idAFConstraint: protected base constructor for all constraints. Sets type
     to CONSTRAINT_INVALID, name to "noname", and body1/body2/physics pointers
     to NULL. Initialises the 6-row LCP data: lo = -infinity and hi = +infinity
     (no bounds), e = vec6_lcp_epsilon (default complementarity epsilon); the
     row-count-dependent arrays (J1, J2, c1, c2, s, lm) are allocated later by
     InitSize(). boxConstraint is NULL and boxIndex[] is -1 (no box-constrained
     rows yet), firstIndex is 0, and the fl bitfield is cleared by memset
     (allowPrimary, frameConstraint, noCollision, isPrimary, isZero all false).
     Derived constructors call InitSize() with their own row count.
[RU] idAFConstraint: защищённый конструктор базы для всех ограничений. Ставит
     type = CONSTRAINT_INVALID, name = "noname", указатели body1/body2/physics =
     NULL. Инициализирует 6-строчные данные LCP: lo = -бесконечность и hi =
     +бесконечность (без границ), e = vec6_lcp_epsilon (эпсилон
     дополнительности по умолчанию); массивы, зависящие от числа строк (J1,
     J2, c1, c2, s, lm), позже выделяются в InitSize(). boxConstraint = NULL,
     boxIndex[] = -1 (специальных box-строк пока нет), firstIndex = 0, битовое
     поле fl обнуляется memset (allowPrimary, frameConstraint, noCollision,
     isPrimary, isZero — все false). Конструкторы наследников вызывают
     InitSize() со своим числом строк.
====================
*/
/*
================
idAFConstraint::idAFConstraint
================
*/
idAFConstraint::idAFConstraint( void ) {
	type				= CONSTRAINT_INVALID;
	name				= "noname";
	body1				= NULL;
	body2				= NULL;
	physics				= NULL;

	lo.Zero( 6 );
	lo.SubVec6(0)		= -vec6_infinity;
	hi.Zero( 6 );
	hi.SubVec6(0)		= vec6_infinity;
	e.SetSize( 6 );
	e.SubVec6(0)		= vec6_lcp_epsilon;

	boxConstraint		= NULL;
	boxIndex[0]			= -1;
	boxIndex[1]			= -1;
	boxIndex[2]			= -1;
	boxIndex[3]			= -1;
	boxIndex[4]			= -1;
	boxIndex[5]			= -1;

	firstIndex			= 0;

	memset( &fl, 0, sizeof( fl ) );
}

/*
====================
[EN] ~idAFConstraint: virtual destructor. The base owns no heap objects, so it
     is empty. Derived classes delete their owned helpers (limits, friction
     constraints, etc.).
[RU] ~idAFConstraint: виртуальный деструктор. База не владеет объектами в
     куче, поэтому он пуст. Наследники удаляют принадлежащие им помощники
     (лимиты, ограничения трения и т.п.).
====================
*/
/*
================
idAFConstraint::~idAFConstraint
================
*/
idAFConstraint::~idAFConstraint( void ) {
}

/*
====================
[EN] SetBody1: assigns the first constrained body. If the pointer actually
     changes and the constraint is already bound to a physics object
     (physics != NULL), marks that physics object as changed so it rebuilds its
     constraint/tree data. The base version does not touch anchors; the Fixed
     derived class recomputes its rest offset.
[RU] SetBody1: назначает первое ограничиваемое тело. Если указатель реально
     изменился и ограничение уже привязано к физическому объекту
     (physics != NULL), помечает физику как изменённую, чтобы она перестроила
     данные ограничений/дерева. Базовая версия не трогает якоря; наследник
     Fixed пересчитывает исходное смещение.

@param body [EN] New first body pointer (stored as-is; the caller keeps it alive).
@param body [RU] Новый указатель первого тела (сохраняется как есть; вызывающий должен сохранять тело живым).
====================
*/
/*
================
idAFConstraint::SetBody1
================
*/
void idAFConstraint::SetBody1( idAFBody *body ) {
	if ( body1 != body) {
		body1 = body;
		if ( physics ) {
			physics->SetChanged();
		}
	}
}

/*
====================
[EN] SetBody2: assigns the second constrained body (NULL is valid and means
     world/master). If the pointer changes and the constraint is already bound
     to a physics object, marks that physics object as changed so it rebuilds
     its constraint/tree data. Base version does not modify anchors.
[RU] SetBody2: назначает второе ограничиваемое тело (NULL допустим и означает
     мир/мастер). Если указатель изменился и ограничение уже привязано к
     физическому объекту, помечает физику как изменённую, чтобы она перестроила
     данные ограничений/дерева. Базовая версия не меняет якоря.

@param body [EN] New second body pointer or NULL for world/master.
@param body [RU] Новый указатель второго тела или NULL для мира/мастера.
====================
*/
/*
================
idAFConstraint::SetBody2
================
*/
void idAFConstraint::SetBody2( idAFBody *body ) {
	if ( body2 != body ) {
		body2 = body;
		if ( physics ) {
			physics->SetChanged();
		}
	}
}

/*
====================
[EN] GetMultiplier: returns the Lagrange multiplier vector lm found by the LCP
     solver for this constraint's rows during the last solved frame (one value
     per constraint row). Read-only access; friction helpers use its length as
     an approximation of the joint force, and GetForce() uses lm to compute
     reaction forces.
[RU] GetMultiplier: возвращает вектор множителей Лагранжа lm, найденный
     LCP-солвером для строк этого ограничения в последнем решённом кадре (по
     одному значению на строку). Доступ только на чтение; помощники трения
     используют его длину как приближение силы в шарнире, а GetForce() — для
     вычисления сил реакции.

@return [EN] Const reference to the multiplier vector lm.
@return [RU] Константная ссылка на вектор множителей lm.
====================
*/
/*
================
idAFConstraint::GetMultiplier
================
*/
const idVecX &idAFConstraint::GetMultiplier( void ) {
	return lm;
}

/*
====================
[EN] Evaluate: virtual stub that fills this constraint's rows (J1, J2, c1 and
     optionally registers a limit sub-constraint) for the current frame. The
     base version just calls assert(0): every concrete constraint class must
     override it. Called by idPhysics_AF during constraint evaluation, before
     the LCP solve.
[RU] Evaluate: виртуальная заглушка, заполняющая строки ограничения (J1, J2,
     c1 и при необходимости регистрирующая под-ограничение-лимит) на текущий
     кадр. Базовая версия только вызывает assert(0): каждый конкретный класс
     ограничения обязан её переопределить. Вызывается idPhysics_AF при
     вычислении ограничений перед решением LCP.

@param invTimeStep [EN] 1 / timeStep in 1/seconds; scales the error correction so it is independent of the time step.
@param invTimeStep [RU] 1 / timeStep в 1/секунду; масштабирует поправку ошибки, чтобы она не зависела от шага времени.
====================
*/
/*
================
idAFConstraint::Evaluate
================
*/
void idAFConstraint::Evaluate( float invTimeStep ) {
	assert( 0 );
}

/*
====================
[EN] ApplyFriction: virtual no-op hook called during the friction phase of the
     physics step. Concrete joints with friction override it to either damp
     relative angular velocity directly (impulse friction cvars) or register a
     friction constraint as a frame constraint. Default does nothing.
[RU] ApplyFriction: виртуальная пустая заглушка, вызываемая на фазе трения шага
     физики. Конкретные шарниры с трением переопределяют её и либо напрямую
     гасят относительную угловую скорость (cvar-ы импульсного трения), либо
     регистрируют ограничение трения как frame-ограничение. По умолчанию
     ничего не делает.

@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused in the base version).
@param invTimeStep [RU] 1 / timeStep в 1/секунду (в базовой версии не используется).
====================
*/
/*
================
idAFConstraint::ApplyFriction
================
*/
void idAFConstraint::ApplyFriction( float invTimeStep ) {
}

/*
====================
[EN] GetForce: computes the spatial force (3 linear components + 3 angular
     torque components in world space) that this constraint's Lagrange
     multipliers exert on the given body. If body == body1 it computes
     J1^T * lm; if body == body2 it computes J2^T * lm; otherwise the result is
     zero. The 6 values are copied into force. A temporary idVecX is allocated
     on the stack via VECX_ALLOCA(6).
[RU] GetForce: вычисляет пространственную силу (3 линейные компоненты + 3
     компоненты момента в мировых координатах), которую множители Лагранжа
     ограничения прикладывают к заданному телу. Для body == body1 считается
     J1^T * lm, для body == body2 — J2^T * lm, иначе результат нулевой. Шесть
     значений копируются в force. Временный idVecX выделяется на стеке через
     VECX_ALLOCA(6).

@param body [EN] Body whose reaction force is queried (body1, body2, or any other body yields zero).
@param body [RU] Тело, для которого запрашивается сила реакции (body1, body2; любое другое даёт ноль).
@param force [EN] Output 6-component spatial force (force[0..2] linear, force[3..5] angular).
@param force [RU] Выходная 6-компонентная пространственная сила (force[0..2] линейная, force[3..5] момент).
====================
*/
/*
================
idAFConstraint::GetForce
================
*/
void idAFConstraint::GetForce( idAFBody *body, idVec6 &force ) {
	// [EN] v: temporary 6-element vector on the stack (VECX_ALLOCA(6) is a macro for alloca-style stack storage) that receives J1^T*lm or J2^T*lm before being copied to force.
	// [RU] v: временный 6-элементный вектор на стеке (VECX_ALLOCA(6) — макрос стекового выделения в стиле alloca), куда пишется J1^T*lm или J2^T*lm перед копированием в force.
	idVecX v;

	v.SetData( 6, VECX_ALLOCA( 6 ) );
	if ( body == body1 ) {
		J1.TransposeMultiply( v, lm );
	}
	else if ( body == body2 ) {
		J2.TransposeMultiply( v, lm );
	}
	else {
		v.Zero();
	}
	force[0] = v[0]; force[1] = v[1]; force[2] = v[2]; force[3] = v[3]; force[4] = v[4]; force[5] = v[5];
}

/*
====================
[EN] Translate: virtual method that moves the constraint's world-space anchor
     when the constraint is attached to the world/master (body2 == NULL). Base
     version calls assert(0); concrete constraints override it.
[RU] Translate: виртуальный метод, сдвигающий мировой якорь ограничения, когда
     ограничение привязано к миру/мастеру (body2 == NULL). Базовая версия
     вызывает assert(0); конкретные ограничения её переопределяют.

@param translation [EN] Translation vector in world space (Doom units).
@param translation [RU] Вектор переноса в мировых координатах (юниты Doom).
====================
*/
/*
================
idAFConstraint::Translate
================
*/
void idAFConstraint::Translate( const idVec3 &translation ) {
	assert( 0 );
}

/*
====================
[EN] Rotate: virtual method that rotates the constraint's world-space anchor and
     reference axes when attached to the world/master (body2 == NULL). Base
     version calls assert(0); concrete constraints override it.
[RU] Rotate: виртуальный метод, поворачивающий мировой якорь и опорные оси
     ограничения при привязке к миру/мастеру (body2 == NULL). Базовая версия
     вызывает assert(0); конкретные ограничения её переопределяют.

@param rotation [EN] World-space rotation (idRotation, angle in degrees).
@param rotation [RU] Поворот в мировых координатах (idRotation, угол в градусах).
====================
*/
/*
================
idAFConstraint::Rotate
================
*/
void idAFConstraint::Rotate( const idRotation &rotation ) {
	assert( 0 );
}

/*
====================
[EN] GetCenter: virtual query returning the constraint's reference point in
     world space (used by debug drawing and game code). The base version just
     zeroes the output; concrete constraints return their anchor position.
[RU] GetCenter: виртуальный запрос опорной точки ограничения в мировых
     координатах (используется отладной отрисовкой и игровым кодом). Базовая
     версия просто обнуляет выход; конкретные ограничения возвращают позицию
     своего якоря.

@param center [EN] Output world-space point (set to zero by the base version).
@param center [RU] Выходная точка в мировых координатах (база записывает ноль).
====================
*/
/*
================
idAFConstraint::GetCenter
================
*/
void idAFConstraint::GetCenter( idVec3 &center ) {
	center.Zero();
}

/*
====================
[EN] DebugDraw: virtual hook for debug visualization of the constraint in the
     game render world (lines/arrows). The base version is empty; concrete
     constraints draw anchors/axes or limits, usually gating limits on the
     af_showLimits cvar.
[RU] DebugDraw: виртуальный хук отладочной визуализации ограничения в игровом
     мире рендера (линии/стрелки). База пуста; конкретные ограничения рисуют
     якоря/оси или лимиты, обычно с проверкой cvar af_showLimits для лимитов.
====================
*/
/*
================
idAFConstraint::DebugDraw
================
*/
void idAFConstraint::DebugDraw( void ) {
}

/*
====================
[EN] InitSize: resizes and zeroes the per-row simulation arrays of the
     constraint to `size` constraint rows: J1 and J2 (size x 6 Jacobians), c1
     and c2 (size right-hand sides), s (temporary solution) and lm (Lagrange
     multipliers). Called from derived constructors with the row count of that
     joint (6 fixed, 3 ball-and-socket, 4 universal, 2/3 friction helpers).
     Note: lo, hi and e are NOT resized here; they keep the 6-row defaults from
     the base constructor (infinite bounds and LCP_EPSILON per row).
[RU] InitSize: изменяет размер и обнуляет построчные массивы симуляции
     ограничения на `size` строк: J1 и J2 (якобианы size x 6), c1 и c2 (правые
     части size), s (временное решение) и lm (множители Лагранжа). Вызывается
     из конструкторов наследников с числом строк для данного шарнира (6 —
     fixed, 3 — шар в гнезде, 4 — универсальный, 2/3 — помощники трения).
     Примечание: lo, hi и e здесь НЕ меняются; остаются 6-строчные значения по
     умолчанию из базового конструктора (бесконечные границы и LCP_EPSILON на
     строку).

@param size [EN] Number of constraint rows for this constraint.
@param size [RU] Число строк ограничения для данного ограничения.
====================
*/
/*
================
idAFConstraint::InitSize
================
*/
void idAFConstraint::InitSize( int size ) {
	J1.Zero( size, 6 );
	J2.Zero( size, 6 );
	c1.Zero( size );
	c2.Zero( size );
	s.Zero( size );
	lm.Zero( size );
}

/*
====================
[EN] Save: serialises the base constraint state. The original only writes the
     constraint type integer (type); derived classes call this first and then
     write their own fields. Names, body pointers and solver scratch data are
     not saved; the game rebuilds them when the AF is recreated.
[RU] Save: сериализует базовое состояние ограничения. Оригинал записывает
     только целое типа ограничения (type); наследники сначала вызывают этот
     метод, затем пишут свои поля. Имена, указатели тел и рабочие данные
     солвера не сохраняются; они восстанавливаются игрой при пересоздании AF.

@param saveFile [EN] Save-game writer.
@param saveFile [RU] Объект записи сохранения.
====================
*/
/*
================
idAFConstraint::Save
================
*/
void idAFConstraint::Save( idSaveGame *saveFile ) const {
	saveFile->WriteInt( type );
}

/*
====================
[EN] Restore: reads the base constraint state. Reads a constraintType_t value
     (via an int cast) and asserts that it equals this object's type, catching
     save-file/class mismatches in debug builds; in release the assert is
     compiled out and the read value is otherwise ignored.
[RU] Restore: читает базовое состояние ограничения. Читает значение
     constraintType_t (через приведение к int) и проверяет assert-ом, что оно
     совпадает с типом этого объекта, ловя несоответствие сейва и класса в
     отладочной сборке; в release assert отключён, а прочитанное значение
     больше нигде не используется.

@param saveFile [EN] Save-game reader.
@param saveFile [RU] Объект чтения сохранения.
====================
*/
/*
================
idAFConstraint::Restore
================
*/
void idAFConstraint::Restore( idRestoreGame *saveFile ) {
	// [EN] t: temporary variable receiving the saved constraintType_t; compared with this->type by assert() to detect loading a constraint into the wrong class.
	// [RU] t: временная переменная для сохранённого constraintType_t; сравнивается с this->type через assert(), чтобы поймать загрузку ограничения в неправильный класс.
	constraintType_t t;
	saveFile->ReadInt( (int &)t );
	assert( t == type );
}


/*
====================
[EN] idAFConstraint_Fixed: rigid joint (locks all 6 degrees of freedom).
     Constrains body1 to keep a fixed position and orientation relative to
     body2 or, if body2 is NULL, relative to the physics master body (or the
     world when there is no master). It owns no helper constraints; its rest
     relative offset (offset) and relative orientation (relAxis) are stored in
     body2/master space and snapped by InitOffset() from the bodies' current
     poses.
[RU] idAFConstraint_Fixed: жёсткий шарнир (блокирует все 6 степеней свободы).
     Удерживает body1 в фиксированном положении и ориентации относительно body2
     или, если body2 == NULL, относительно мастер-тела физики (либо мира, если
     мастера нет). Не владеет вспомогательными ограничениями; исходное
     относительное смещение (offset) и ориентация (relAxis) хранятся в
     пространстве body2/мастера и запоминаются в InitOffset() из текущих
     положений тел.
====================
*/
//===============================================================
//
//	idAFConstraint_Fixed
//
//===============================================================

/*
====================
[EN] idAFConstraint_Fixed: creates a rigid joint between body1 and body2.
     Asserts body1 is valid, sets type CONSTRAINT_FIXED, stores name/bodies,
     allocates 6 constraint rows, sets fl.allowPrimary = true (allowed to be
     solved as a primary constraint) and fl.noCollision = true (the two linked
     bodies do not collide with each other), then calls InitOffset() to record
     the current relative pose as the rest pose.
[RU] idAFConstraint_Fixed: создаёт жёсткий шарнир между body1 и body2.
     Проверяет assert-ом, что body1 задан, ставит type = CONSTRAINT_FIXED,
     сохраняет имя/тела, выделяет 6 строк ограничений, включает
     fl.allowPrimary = true (можно решать как первичное ограничение) и
     fl.noCollision = true (связанные тела не сталкиваются друг с другом),
     затем вызывает InitOffset(), запоминая текущую относительную позу как
     исходную.

@param name [EN] Constraint name (copied into idStr name).
@param name [RU] Имя ограничения (копируется в idStr name).
@param body1 [EN] First constrained body (must not be NULL).
@param body1 [RU] Первое ограничиваемое тело (не NULL).
@param body2 [EN] Second body, or NULL to anchor to the master body/world.
@param body2 [RU] Второе тело или NULL для привязки к мастер-телу/миру.
====================
*/
/*
================
idAFConstraint_Fixed::idAFConstraint_Fixed
================
*/
idAFConstraint_Fixed::idAFConstraint_Fixed( const idStr &name, idAFBody *body1, idAFBody *body2 ) {
	assert( body1 );
	type = CONSTRAINT_FIXED;
	this->name = name;
	this->body1 = body1;
	this->body2 = body2;
	InitSize( 6 );
	fl.allowPrimary = true;
	fl.noCollision = true;

	InitOffset();
}

/*
====================
[EN] InitOffset: snapshots the current relative pose between body1 and body2 as
     the joint's rest configuration. If body2 exists, offset is the vector from
     body2's origin to body1's origin expressed in body2's local space, and
     relAxis is body1's orientation relative to body2 (body1Axis * body2Axis^T).
     If body2 is NULL, offset is body1's current world origin and relAxis its
     current world axis (the target pose in the master/world frame). Called by
     the constructor and whenever SetBody1/SetBody2 replaces a body, so the new
     body pair is held at its current pose.
[RU] InitOffset: запоминает текущую относительную позу body1 и body2 как
     исходную конфигурацию шарнира. Если body2 есть, offset — вектор из начала
     body2 в начало body1 в локальном пространстве body2, а relAxis — ориентация
     body1 относительно body2 (body1Axis * body2Axis^T). Если body2 == NULL,
     offset — текущее мировое начало body1, а relAxis — его текущая мировая ось
     (целевая поза в системе мастера/мира). Вызывается конструктором и при
     замене тела в SetBody1/SetBody2, чтобы новая пара удерживалась в текущей
     позе.
====================
*/
/*
================
idAFConstraint_Fixed::InitOffset
================
*/
void idAFConstraint_Fixed::InitOffset( void ) {
	if ( body2 ) {
		offset = ( body1->GetWorldOrigin() - body2->GetWorldOrigin() ) * body2->GetWorldAxis().Transpose();
		relAxis = body1->GetWorldAxis() * body2->GetWorldAxis().Transpose();
	}
	else {
		offset = body1->GetWorldOrigin();
		relAxis = body1->GetWorldAxis();
	}
}

/*
====================
[EN] SetBody1: replaces body1. If the pointer changes, re-snapshots the rest
     offset/orientation with InitOffset() (so the joint now holds the new body
     in its current pose relative to body2/world) and marks the owning physics
     object changed if bound.
[RU] SetBody1: заменяет body1. Если указатель изменился, заново запоминает
     исходные offset/ориентацию через InitOffset() (шарнир теперь удерживает
     новое тело в его текущей позе относительно body2/мира) и помечает
     физический объект изменённым, если он привязан.

@param body [EN] New first body.
@param body [RU] Новое первое тело.
====================
*/
/*
================
idAFConstraint_Fixed::SetBody1
================
*/
void idAFConstraint_Fixed::SetBody1( idAFBody *body ) {
	if ( body1 != body) {
		body1 = body;
		InitOffset();
		if ( physics ) {
			physics->SetChanged();
		}
	}
}

/*
====================
[EN] SetBody2: replaces body2 (NULL is allowed for world/master). If the
     pointer changes, recomputes the rest offset/orientation with InitOffset()
     and marks the owning physics object changed if bound.
[RU] SetBody2: заменяет body2 (NULL допустим для мира/мастера). При изменении
     указателя пересчитывает исходные offset/ориентацию через InitOffset() и
     помечает физический объект изменённым, если он привязан.

@param body [EN] New second body or NULL.
@param body [RU] Новое второе тело или NULL.
====================
*/
/*
================
idAFConstraint_Fixed::SetBody2
================
*/
void idAFConstraint_Fixed::SetBody2( idAFBody *body ) {
	if ( body2 != body ) {
		body2 = body;
		InitOffset();
		if ( physics ) {
			physics->SetChanged();
		}
	}
}

/*
====================
[EN] Evaluate: builds the 6 constraint rows that lock body1 to the desired
     world pose. Target frame: if body2 exists (or the physics has a master
     body) the stored offset/relAxis are transformed by that master's current
     world axis/origin; otherwise the target is the raw world offset/relAxis.
     J1 is the 6x6 identity (body1 must have zero relative velocity); J2 (when
     body2 exists) is [-I, Skew(a2); 0, -I], coupling body2's linear/angular
     velocity at the anchor. c1 holds the error correction: linear =
     -(invTimeStep*ERROR_REDUCTION)*(targetOrigin - body1Origin), angular =
     -(invTimeStep*ERROR_REDUCTION)*(rotation vector from body1 axis to target
     axis, angle converted from degrees to radians); c1 is then clamped to
     +/-ERROR_REDUCTION_MAX. Note: with body2 == NULL the code dereferences
     physics->GetMasterBody(), so physics must be set in that case.
[RU] Evaluate: строит 6 строк ограничений, жёстко фиксирующих body1 в нужной
     мировой позе. Целевая система: если body2 есть (или у физики есть
     мастер-тело), сохранённые offset/relAxis преобразуются текущими мировой
     осью/началом этого мастера; иначе целью служат сами мировые offset/relAxis.
     J1 — единичная матрица 6x6 (относительная скорость body1 должна быть
     нулевой), J2 (при наличии body2) — [-I, Skew(a2); 0, -I], связывающая
     линейную/угловую скорость body2 в точке якоря. В c1 записывается поправка
     ошибки: линейная = -(invTimeStep*ERROR_REDUCTION)*(целевое начало - начало
     body1), угловая = -(invTimeStep*ERROR_REDUCTION)*(вектор поворота от оси
     body1 к целевой оси, угол переведён из градусов в радианы); затем c1
     зажимается в +/-ERROR_REDUCTION_MAX. Примечание: при body2 == NULL
     разыменовывается physics->GetMasterBody(), поэтому physics должен быть
     задан.

@param invTimeStep [EN] 1 / timeStep in 1/seconds.
@param invTimeStep [RU] 1 / timeStep в 1/секунду.
====================
*/
/*
================
idAFConstraint_Fixed::Evaluate
================
*/
void idAFConstraint_Fixed::Evaluate( float invTimeStep ) {
	// [EN] ofs: world-space target position of body1's origin (offset transformed by master/body2 axis plus its origin, or raw offset when no master).
	// [EN] a2: offset from the master/body2 origin to the target point in world space; used as the moment arm in J2's skew term.
	// [EN] ax: world-space target orientation of body1 (relAxis rotated by master/body2 axis, or raw relAxis when no master).
	// [EN] r: relative rotation from body1's current axis to the target axis, converted to a rotation vector for the angular error.
	// [EN] master: body2 if present, otherwise the physics master body (or NULL if neither exists).
	// [RU] ofs: целевая позиция начала body1 в мировых координатах (offset, повёрнутый осью мастера/body2, плюс его начало; или сам offset без мастера).
	// [RU] a2: смещение от начала мастера/body2 до целевой точки в мировых координатах; плечо в skew-члене J2.
	// [RU] ax: целевая мировая ориентация body1 (relAxis, повёрнутый осью мастера/body2; или сам relAxis без мастера).
	// [RU] r: относительный поворот от текущей оси body1 к целевой, переводимый в вектор поворота для угловой ошибки.
	// [RU] master: body2, если задан, иначе мастер-тело физики (или NULL, если нет ни того, ни другого).
	idVec3 ofs, a2;
	idMat3 ax;
	idRotation r;
	idAFBody *master;

	master = body2 ? body2 : physics->GetMasterBody();

	if ( master ) {
		a2 = offset * master->GetWorldAxis();
		ofs = a2 + master->GetWorldOrigin();
		ax = relAxis * master->GetWorldAxis();
	}
	else {
		a2.Zero();
		ofs = offset;
		ax = relAxis;
	}

	// [EN] J1 = identity 6x6: all six spatial velocity components of body1 (3 linear + 3 angular) are constrained.
	// [RU] J1 = единичная 6x6: все шесть пространственных компонент скорости body1 (3 линейные + 3 угловые) ограничены.
	J1.Set(	mat3_identity, mat3_zero,
				mat3_zero, mat3_identity );

	// [EN] J2: when body2 exists, its linear/angular velocities at the anchor are coupled with negative identity and Skew(a2); with no body2 J2 is zero (constraint is against world/master).
	// [RU] J2: при наличии body2 его линейная/угловая скорость в точке якоря связываются с -I и Skew(a2); без body2 J2 нулевая (ограничение против мира/мастера).
	if ( body2 ) {
		J2.Set(	-mat3_identity, SkewSymmetric( a2 ),
					mat3_zero, -mat3_identity );
	}
	else {
		J2.Zero( 6, 6 );
	}

	// [EN] Linear error: target origin minus body1 origin, multiplied by invTimeStep*ERROR_REDUCTION and negated so the row corrects in the right direction. c1.SubVec3(0) addresses the first 3 rows (linear).
	// [RU] Линейная ошибка: целевое начало минус начало body1, умноженная на invTimeStep*ERROR_REDUCTION и взятая с минусом, чтобы строка корректировала в нужную сторону. c1.SubVec3(0) — первые 3 строки (линейные).
	c1.SubVec3(0) = -( invTimeStep * ERROR_REDUCTION ) * ( ofs - body1->GetWorldOrigin() );
	// [EN] Orientation error: ToRotation() gives axis/angle from body1's axis to the target; multiplying GetVec() (axis) by -DEG2RAD(GetAngle()) converts the angle from degrees to radians into a rotation vector, which is then scaled and negated like the linear error.
	// [RU] Ошибка ориентации: ToRotation() даёт ось/угол от оси body1 к целевой; умножение GetVec() (оси) на -DEG2RAD(GetAngle()) переводит угол из градусов в радианы в вектор поворота, который затем масштабируется и берётся с минусом, как линейная ошибка.
	r = ( body1->GetWorldAxis().Transpose() * ax ).ToRotation();
	c1.SubVec3(1) = -( invTimeStep * ERROR_REDUCTION ) * ( r.GetVec() * -(float) DEG2RAD( r.GetAngle() ) );

	// [EN] Clamp both linear and angular corrections to +/-ERROR_REDUCTION_MAX to keep huge errors from blowing up the solver.
	// [RU] Зажимаем линейную и угловую поправки в +/-ERROR_REDUCTION_MAX, чтобы большие ошибки не взорвали солвер.
	c1.Clamp( -ERROR_REDUCTION_MAX, ERROR_REDUCTION_MAX );
}

/*
====================
[EN] ApplyFriction: no-op override because a fixed joint has no relative
     angular/linear motion left to damp (original comment: "no friction").
[RU] ApplyFriction: пустое переопределение, так как у жёсткого шарнира не
     остаётся относительного движения, которое нужно гасить (исходный
     комментарий: «no friction»).

@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
====================
*/
/*
================
idAFConstraint_Fixed::ApplyFriction
================
*/
void idAFConstraint_Fixed::ApplyFriction( float invTimeStep ) {
	// [EN] Original comment "no friction": a fixed joint is rigid and has no relative motion, so no friction rows are created.
	// [RU] Исходный комментарий «no friction»: жёсткий шарнир не имеет относительного движения, поэтому строки трения не создаются.
	// no friction
}

/*
====================
[EN] Translate: shifts the joint's target position by a world-space translation.
     Only does something when body2 is NULL (the constraint targets the
     master/world frame); when body2 exists the joint follows body2 and the
     stored body2-local offset must not change.
[RU] Translate: сдвигает целевую позицию шарнира на мировой перенос. Работает
     только при body2 == NULL (ограничение задано в системе мастера/мира); при
     наличии body2 шарнир следует за body2, и локальное смещение в пространстве
     body2 менять нельзя.

@param translation [EN] World-space translation (Doom units).
@param translation [RU] Перенос в мировых координатах (юниты Doom).
====================
*/
/*
================
idAFConstraint_Fixed::Translate
================
*/
void idAFConstraint_Fixed::Translate( const idVec3 &translation ) {
	if ( !body2 ) {
		offset += translation;
	}
}

/*
====================
[EN] Rotate: rotates the joint's target offset and target orientation by a
     world-space rotation. Only when body2 is NULL: offset is rotated as a
     vector/point around the rotation origin (offset *= rotation) and relAxis
     is multiplied by the rotation matrix on the right.
[RU] Rotate: поворачивает целевое смещение и целевую ориентацию шарнира на
     мировой поворот. Только при body2 == NULL: offset поворачивается как
     вектор/точка вокруг начала поворота (offset *= rotation), а relAxis
     умножается на матрицу поворота справа.

@param rotation [EN] World-space rotation (idRotation, angle in degrees).
@param rotation [RU] Поворот в мировых координатах (idRotation, угол в градусах).
====================
*/
/*
================
idAFConstraint_Fixed::Rotate
================
*/
void idAFConstraint_Fixed::Rotate( const idRotation &rotation ) {
	if ( !body2 ) {
		offset *= rotation;
		relAxis *= rotation.ToMat3();
	}
}

/*
====================
[EN] GetCenter: returns body1's current world origin as the joint's reference
     point (not the geometric midpoint between the bodies; original behavior).
[RU] GetCenter: возвращает текущее мировое начало body1 как опорную точку
     шарнира (не геометрическую середину между телами; так в оригинале).

@param center [EN] Output world-space point.
@param center [RU] Выходная точка в мировых координатах.
====================
*/
/*
================
idAFConstraint_Fixed::GetCenter
================
*/
void idAFConstraint_Fixed::GetCenter( idVec3 &center ) {
	center = body1->GetWorldOrigin();
}

/*
====================
[EN] DebugDraw: draws a red debug line from body1's world origin to the master
     body's origin (body2, or the physics master body), or to the world origin
     when there is no master. gameRenderWorld is the render-world debug drawer.
[RU] DebugDraw: рисует красную отладочную линию от мирового начала body1 к
     началу мастера (body2 или мастер-тело физики) либо к началу мировых
     координат, если мастера нет. gameRenderWorld — средство отладочной
     отрисовки в мире рендера.
====================
*/
/*
================
idAFConstraint_Fixed::DebugDraw
================
*/
void idAFConstraint_Fixed::DebugDraw( void ) {
	// [EN] master: body2 if present, otherwise the physics master body (may be NULL if the AF has no master).
	// [RU] master: body2, если задан, иначе мастер-тело физики (может быть NULL, если у AF нет мастера).
	idAFBody *master;

	master = body2 ? body2 : physics->GetMasterBody();
	if ( master ) {
		gameRenderWorld->DebugLine( colorRed, body1->GetWorldOrigin(), master->GetWorldOrigin() );
	}
	else {
		gameRenderWorld->DebugLine( colorRed, body1->GetWorldOrigin(), vec3_origin );
	}
}

/*
====================
[EN] Save: writes the base constraint data (type), then the joint's rest
     offset (offset) and relative orientation (relAxis).
[RU] Save: записывает базовые данные ограничения (type), затем исходное
     смещение шарнира (offset) и относительную ориентацию (relAxis).

@param saveFile [EN] Save-game writer.
@param saveFile [RU] Объект записи сохранения.
====================
*/
/*
================
idAFConstraint_Fixed::Save
================
*/
void idAFConstraint_Fixed::Save( idSaveGame *saveFile ) const {
	idAFConstraint::Save( saveFile );
	saveFile->WriteVec3( offset );
	saveFile->WriteMat3( relAxis );
}

/*
====================
[EN] Restore: reads the base constraint data (type) and then offset and
     relAxis back from the save file.
[RU] Restore: читает базовые данные ограничения (type), затем обратно offset и
     relAxis из файла сохранения.

@param saveFile [EN] Save-game reader.
@param saveFile [RU] Объект чтения сохранения.
====================
*/
/*
================
idAFConstraint_Fixed::Restore
================
*/
void idAFConstraint_Fixed::Restore( idRestoreGame *saveFile ) {
	idAFConstraint::Restore( saveFile );
	saveFile->ReadVec3( offset );
	saveFile->ReadMat3( relAxis );
}


/*
====================
[EN] idAFConstraint_BallAndSocketJoint: spherical joint ("ball in socket") that
     keeps the anchor points of body1 and body2 (or world/master) coincident
     while allowing free rotation around the anchor (3 rotational DOF, 3
     constraint rows on the anchor position). Optional angular limits restrict
     how far body1 can rotate: a cone limit or a pyramid limit (mutually
     exclusive). Optional joint friction is solved either as impulse damping
     of angular velocity or with a lazily created BallAndSocketJointFriction
     frame constraint. Joint state (anchor1/anchor2/friction) is stored in body
     local space and saved/restored.
[RU] idAFConstraint_BallAndSocketJoint: сферический шарнир («шар в гнезде»),
     совмещающий якорные точки body1 и body2 (или мира/мастера) и разрешающий
     свободное вращение вокруг якоря (3 вращательные степени свободы, 3 строки
     ограничений на позицию якоря). Опциональные угловые лимиты ограничивают
     поворот body1: конус или пирамида (взаимоисключающие). Опциональное трение
     шарнира решается либо импульсным гашением угловой скорости, либо лениво
     создаваемым frame-ограничением BallAndSocketJointFriction. Состояние
     шарнира (anchor1/anchor2/friction) хранится в локальном пространстве тел и
     сохраняется/восстанавливается.
====================
*/
//===============================================================
//
//	idAFConstraint_BallAndSocketJoint
//
//===============================================================

/*
====================
[EN] idAFConstraint_BallAndSocketJoint: constructor. Asserts body1, sets type
     CONSTRAINT_BALLANDSOCKETJOINT, stores name/bodies, allocates 3 constraint
     rows, initialises coneLimit/pyramidLimit/fc to NULL and friction to 0.0.
     Marks the joint as allowed to be a primary constraint (allowPrimary = true)
     and disables collision between its two bodies (noCollision = true). The
     anchors are normally set afterwards by SetAnchor().
[RU] idAFConstraint_BallAndSocketJoint: конструктор. Проверяет body1, ставит
     type = CONSTRAINT_BALLANDSOCKETJOINT, сохраняет имя/тела, выделяет 3
     строки ограничений, обнуляет указатели coneLimit/pyramidLimit/fc и
     friction = 0.0. Помечает шарнир как допустимый для первичного решения
     (allowPrimary = true) и отключает коллизии между его телами
     (noCollision = true). Якоря обычно задаются позже через SetAnchor().

@param name [EN] Constraint name.
@param name [RU] Имя ограничения.
@param body1 [EN] First constrained body (must not be NULL).
@param body1 [RU] Первое ограничиваемое тело (не NULL).
@param body2 [EN] Second body, or NULL for world/master.
@param body2 [RU] Второе тело или NULL для мира/мастера.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::idAFConstraint_BallAndSocketJoint
================
*/
idAFConstraint_BallAndSocketJoint::idAFConstraint_BallAndSocketJoint( const idStr &name, idAFBody *body1, idAFBody *body2 ) {
	assert( body1 );
	type = CONSTRAINT_BALLANDSOCKETJOINT;
	this->name = name;
	this->body1 = body1;
	this->body2 = body2;
	InitSize( 3 );
	coneLimit = NULL;
	pyramidLimit = NULL;
	friction = 0.0f;
	fc = NULL;
	fl.allowPrimary = true;
	fl.noCollision = true;
}

/*
====================
[EN] ~idAFConstraint_BallAndSocketJoint: deletes the owned cone and pyramid
     limit objects if present. Original-code quirk: the friction helper fc is
     NOT deleted here (unlike ~idAFConstraint_UniversalJoint, which deletes
     fc), so a lazily created BallAndSocketJointFriction is left allocated when
     the joint is destroyed (likely an oversight / memory leak); preserved as
     in the original.
[RU] ~idAFConstraint_BallAndSocketJoint: удаляет принадлежащие объекты лимитов
     cone/pyramid, если они есть. Особенность оригинала: помощник трения fc
     здесь НЕ удаляется (в отличие от ~idAFConstraint_UniversalJoint, где fc
     удаляется), поэтому лениво созданный BallAndSocketJointFriction остаётся
     выделенным при уничтожении шарнира (вероятно, недосмотр / утечка памяти);
     сохранено как в оригинале.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::~idAFConstraint_BallAndSocketJoint
================
*/
idAFConstraint_BallAndSocketJoint::~idAFConstraint_BallAndSocketJoint( void ) {
	if ( coneLimit ) {
		delete coneLimit;
	}
	if ( pyramidLimit ) {
		delete pyramidLimit;
	}
}

/*
====================
[EN] SetAnchor: sets the joint pivot from a world-space point. anchor1 is stored
     in body1's local space ((worldPosition - body1 origin) * body1 axis^T);
     anchor2 is stored in body2's local space if body2 exists, otherwise it is
     simply the world-space pivot. If a cone or pyramid limit is already
     active, its anchor is updated too (anchor2, in body2/world space).
[RU] SetAnchor: задаёт точку шарнира по мировой точке. anchor1 хранится в
     локальном пространстве body1 ((worldPosition - начало body1) * ось
     body1^T); anchor2 хранится в локальном пространстве body2, если body2
     есть, иначе это просто мировая точка шарнира. Если уже активен лимит-конус
     или пирамида, его якорь тоже обновляется (anchor2 в пространстве
     body2/мира).

@param worldPosition [EN] Pivot point in world space (Doom units).
@param worldPosition [RU] Точка шарнира в мировых координатах (юниты Doom).
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::SetAnchor
================
*/
void idAFConstraint_BallAndSocketJoint::SetAnchor( const idVec3 &worldPosition ) {

	// [EN] Original comments: "get anchor relative to center of mass of body1/body2" — convert the world pivot into each body's local space (the body origin is its center of mass).
	// [RU] Перевод исходных комментариев: «получить якорь относительно центра масс body1/body2» — перевод мировой точки шарнира в локальное пространство каждого тела (начало тела совпадает с его центром масс).
	// get anchor relative to center of mass of body1
	anchor1 = ( worldPosition - body1->GetWorldOrigin() ) * body1->GetWorldAxis().Transpose();
	if ( body2 ) {
		// get anchor relative to center of mass of body2
		anchor2 = ( worldPosition - body2->GetWorldOrigin() ) * body2->GetWorldAxis().Transpose();
	}
	else {
		anchor2 = worldPosition;
	}

	if ( coneLimit ) {
		coneLimit->SetAnchor( anchor2 );
	}
	if ( pyramidLimit ) {
		pyramidLimit->SetAnchor( anchor2 );
	}
}

/*
====================
[EN] GetAnchor: returns the pivot point in world space: if body2 exists, anchor2
     is transformed by body2's world origin/axis; otherwise anchor2 is already a
     world-space point.
[RU] GetAnchor: возвращает точку шарнира в мировых координатах: если body2
     есть, anchor2 преобразуется мировыми началом/осью body2; иначе anchor2 уже
     является мировой точкой.

@return [EN] Pivot position in world space.
@return [RU] Позиция шарнира в мировых координатах.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::GetAnchor
================
*/
idVec3 idAFConstraint_BallAndSocketJoint::GetAnchor( void ) const {
	if ( body2 ) {
		return body2->GetWorldOrigin() + body2->GetWorldAxis() * anchor2;
	}
	return anchor2;
}

/*
====================
[EN] SetNoLimit: deletes any active cone or pyramid limit and nulls the pointer,
     leaving the joint free to rotate without angular limits. Does not touch
     friction or fc.
[RU] SetNoLimit: удаляет активный лимит-конус или пирамиду и обнуляет указатель,
     оставляя шарнир свободным от угловых лимитов. Не трогает трение и fc.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::SetNoLimit
================
*/
void idAFConstraint_BallAndSocketJoint::SetNoLimit( void ) {
	if ( coneLimit ) {
		delete coneLimit;
		coneLimit = NULL;
	}
	if ( pyramidLimit ) {
		delete pyramidLimit;
		pyramidLimit = NULL;
	}
}

/*
====================
[EN] SetConeLimit: configures a cone-shaped angular limit. Removes any existing
     pyramid limit (limits are mutually exclusive); creates a ConeLimit object
     on first use and copies the joint's physics pointer to it. coneAxis is
     given in world space at call time; if body2 exists it is converted into
     body2 space (multiplied by body2 world axis^T), else it stays world space.
     body1Axis (the direction on body1 that must stay inside the cone) is
     always converted into body1 local space. coneAngle is in degrees. The
     limit is anchored at the joint's anchor2 and reuses the current physics
     pointer (later changes to the joint's physics pointer are not propagated
     by this code).
[RU] SetConeLimit: настраивает угловой лимит-конус. Удаляет существующий лимит-
     пирамиду (лимиты взаимоисключающие); при первом использовании создаёт
     объект ConeLimit и копирует в него указатель physics шарнира. coneAxis
     задаётся в мировых координатах на момент вызова; при наличии body2
     переводится в пространство body2 (умножением на ось body2^T), иначе
     остаётся мировым. body1Axis (направление на body1, которое должно
     оставаться внутри конуса) всегда переводится в локальное пространство
     body1. coneAngle — в градусах. Лимит привязывается к anchor2 шарнира и
     использует текущий указатель physics (последующая смена physics у шарнира
     в этом коде не передаётся).

@param coneAxis [EN] Cone central axis in world space at call time.
@param coneAxis [RU] Центральная ось конуса в мировых координатах на момент вызова.
@param coneAngle [EN] Cone opening angle in degrees.
@param coneAngle [RU] Угол раствора конуса в градусах.
@param body1Axis [EN] Axis attached to body1 (world vector at call time) that should stay within the cone.
@param body1Axis [RU] Ось на body1 (мировой вектор на момент вызова), которая должна оставаться внутри конуса.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::SetConeLimit
================
*/
void idAFConstraint_BallAndSocketJoint::SetConeLimit( const idVec3 &coneAxis, const float coneAngle, const idVec3 &body1Axis ) {
	if ( pyramidLimit ) {
		delete pyramidLimit;
		pyramidLimit = NULL;
	}
	if ( !coneLimit ) {
		coneLimit = new idAFConstraint_ConeLimit;
		coneLimit->SetPhysics( physics );
	}
	if ( body2 ) {
		coneLimit->Setup( body1, body2, anchor2, coneAxis * body2->GetWorldAxis().Transpose(), coneAngle, body1Axis * body1->GetWorldAxis().Transpose() );
	}
	else {
		coneLimit->Setup( body1, body2, anchor2, coneAxis, coneAngle, body1Axis * body1->GetWorldAxis().Transpose() );
	}
}

/*
====================
[EN] SetPyramidLimit: configures a pyramid-shaped angular limit (four-sided
     cone). Deletes any existing cone limit; creates a PyramidLimit object on
     first use with the joint's physics pointer. Pyramid axis and base axis are
     world-space vectors at call time, converted to body2 space when body2
     exists (otherwise treated as world space); body1Axis is converted to
     body1 local space. angle1/angle2 are opening angles in degrees along the
     two pyramid planes. Anchored at anchor2.
[RU] SetPyramidLimit: настраивает угловой лимит-пирамиду (четырёхгранный конус).
     Удаляет существующий лимит-конус; при первом использовании создаёт объект
     PyramidLimit с указателем physics шарнира. Оси пирамиды и основания
     задаются в мировых координатах на момент вызова и переводятся в
     пространство body2 при его наличии (иначе считаются мировыми); body1Axis
     переводится в локальное пространство body1. angle1/angle2 — углы раствора
     в градусах в двух плоскостях пирамиды. Якорь — anchor2.

@param pyramidAxis [EN] Central pyramid axis in world space at call time.
@param pyramidAxis [RU] Центральная ось пирамиды в мировых координатах на момент вызова.
@param baseAxis [EN] Reference axis perpendicular to pyramidAxis defining the two angle planes, world space at call time.
@param baseAxis [RU] Опорная ось, перпендикулярная pyramidAxis и задающая две плоскости углов, в мировых координатах на момент вызова.
@param angle1 [EN] Opening angle in degrees along the first plane.
@param angle1 [RU] Угол раствора в градусах в первой плоскости.
@param angle2 [EN] Opening angle in degrees along the second plane.
@param angle2 [RU] Угол раствора в градусах во второй плоскости.
@param body1Axis [EN] Axis attached to body1 (world vector at call time) kept inside the pyramid.
@param body1Axis [RU] Ось на body1 (мировой вектор на момент вызова), удерживаемая внутри пирамиды.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::SetPyramidLimit
================
*/
void idAFConstraint_BallAndSocketJoint::SetPyramidLimit( const idVec3 &pyramidAxis, const idVec3 &baseAxis,
														const float angle1, const float angle2, const idVec3 &body1Axis ) {
	if ( coneLimit ) {
		delete coneLimit;
		coneLimit = NULL;
	}
	if ( !pyramidLimit ) {
		pyramidLimit = new idAFConstraint_PyramidLimit;
		pyramidLimit->SetPhysics( physics );
	}
	if ( body2 ) {
		pyramidLimit->Setup( body1, body2, anchor2, pyramidAxis * body2->GetWorldAxis().Transpose(),
									baseAxis * body2->GetWorldAxis().Transpose(), angle1, angle2,
											body1Axis * body1->GetWorldAxis().Transpose() );
	}
	else {
		pyramidLimit->Setup( body1, body2, anchor2, pyramidAxis, baseAxis, angle1, angle2,
											body1Axis * body1->GetWorldAxis().Transpose() );
	}
}

/*
====================
[EN] SetLimitEpsilon: forwards a new LCP epsilon to whichever limit object
     currently exists (coneLimit and/or pyramidLimit). If no limit has been
     created yet the value is not stored on the joint, so it is lost (original
     behavior).
[RU] SetLimitEpsilon: передаёт новый эпсилон LCP существующему сейчас объекту
     лимита (coneLimit и/или pyramidLimit). Если лимит ещё не создан, значение
     не сохраняется в шарнире и теряется (так в оригинале).

@param e [EN] LCP epsilon for the limit constraint rows.
@param e [RU] Эпсилон LCP для строк ограничения-лимита.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::SetLimitEpsilon
================
*/
void idAFConstraint_BallAndSocketJoint::SetLimitEpsilon( const float e ) {
	if ( coneLimit ) {
		coneLimit->SetEpsilon( e );
	}
	if ( pyramidLimit ) {
		pyramidLimit->SetEpsilon( e );
	}
}

/*
====================
[EN] GetFriction: returns the effective joint friction. If the console variable
     af_forceFriction is > 0 its float value overrides everything; otherwise
     returns the stored friction coefficient multiplied by the physics object's
     joint friction scale (physics->GetJointFrictionScale(), which itself
     respects the af_jointFrictionScale cvar). Does not modify stored friction.
[RU] GetFriction: возвращает эффективное трение шарнира. Если консольная
     переменная af_forceFriction > 0, её значение переопределяет всё; иначе
     возвращается сохранённый коэффициент friction, умноженный на масштаб
     трения шарниров физического объекта (physics->GetJointFrictionScale(),
     который сам учитывает cvar af_jointFrictionScale). Сохранённое трение не
     меняется.

@return [EN] Effective friction coefficient (0 if friction is disabled/zero).
@return [RU] Эффективный коэффициент трения (0, если трение отключено/равно нулю).
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::GetFriction
================
*/
float idAFConstraint_BallAndSocketJoint::GetFriction( void ) const {
	if ( af_forceFriction.GetFloat() > 0.0f ) {
		return af_forceFriction.GetFloat();
	}
	return friction * physics->GetJointFrictionScale();
}

/*
====================
[EN] Evaluate: builds the 3 anchor-coincidence rows for the spherical joint.
     master = body2 if present, else physics->GetMasterBody(). a1 = anchor1 in
     world space; a2 = anchor2 in world space (body2/master frame) or the raw
     world anchor2. c1 (3 rows) = -(invTimeStep*ERROR_REDUCTION)*(a2 + masterOrigin
     - (a1 + body1Origin)) or, without master,
     -(invTimeStep*ERROR_REDUCTION)*(anchor2 - (a1 + body1Origin)), then clamped
     to +/-ERROR_REDUCTION_MAX. J1 = [I, -Skew(a1)] (3x6); J2 = [-I, Skew(a2)]
     when body2 exists, else zero. Finally, if a cone or pyramid limit exists,
     its Add() registers the limit rows for this frame (cone and pyramid are
     mutually exclusive, hence if/else).
[RU] Evaluate: строит 3 строки совпадения якорей сферического шарнира.
     master = body2, если задан, иначе physics->GetMasterBody(). a1 = anchor1 в
     мировых координатах; a2 = anchor2 в мировых координатах (система
     body2/мастера) или мировой anchor2. c1 (3 строки) =
     -(invTimeStep*ERROR_REDUCTION)*(a2 + начало мастера - (a1 + начало body1))
     или без мастера -(invTimeStep*ERROR_REDUCTION)*(anchor2 - (a1 + начало
     body1)), затем зажимается в +/-ERROR_REDUCTION_MAX. J1 = [I, -Skew(a1)]
     (3x6), J2 = [-I, Skew(a2)] при наличии body2, иначе ноль. Наконец, при
     наличии лимита-конуса или пирамиды его Add() регистрирует строки лимита на
     этот кадр (лимиты взаимоисключающие, поэтому if/else).

@param invTimeStep [EN] 1 / timeStep in 1/seconds.
@param invTimeStep [RU] 1 / timeStep в 1/секунду.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::Evaluate
================
*/
void idAFConstraint_BallAndSocketJoint::Evaluate( float invTimeStep ) {
	// [EN] a1: world-space vector from body1 origin to its anchor (anchor1 rotated by body1 world axis).
	// [EN] a2: world-space vector from body2/master origin to anchor2 (or raw anchor2 when no master).
	// [EN] master: body2 if present, otherwise the physics master body (NULL means world).
	// [RU] a1: мировой вектор от начала body1 до его якоря (anchor1, повёрнутый мировой осью body1).
	// [RU] a2: мировой вектор от начала body2/мастера до anchor2 (или сам anchor2 без мастера).
	// [RU] master: body2, если задан, иначе мастер-тело физики (NULL означает мир).
	idVec3 a1, a2;
	idAFBody *master;

	master = body2 ? body2 : physics->GetMasterBody();

	a1 = anchor1 * body1->GetWorldAxis();

	// [EN] Two cases: with a master/body2 the anchor error is measured between the two world-space anchor points; without one (world) it is measured against the raw world point anchor2.
	// [RU] Два случая: с мастером/body2 ошибка якоря измеряется между двумя мировыми точками якорей; без него (мир) — относительно сырой мировой точки anchor2.
	if ( master ) {
		a2 = anchor2 * master->GetWorldAxis();
		c1.SubVec3(0) = -( invTimeStep * ERROR_REDUCTION ) * ( a2 + master->GetWorldOrigin() - ( a1 + body1->GetWorldOrigin() ) );
	}
	else {
		c1.SubVec3(0) = -( invTimeStep * ERROR_REDUCTION ) * ( anchor2 - ( a1 + body1->GetWorldOrigin() ) );
	}

	// [EN] Clamp the 3 position-error corrections to +/-ERROR_REDUCTION_MAX.
	// [RU] Зажимаем 3 поправки позиционной ошибки в +/-ERROR_REDUCTION_MAX.
	c1.Clamp( -ERROR_REDUCTION_MAX, ERROR_REDUCTION_MAX );

	// [EN] J1 = [I | -Skew(a1)]: 3 rows, linear columns identity and angular columns the cross-product matrix for the anchor arm a1.
	// [RU] J1 = [I | -Skew(a1)]: 3 строки, линейные столбцы — единичная матрица, угловые — матрица векторного произведения для плеча a1.
	J1.Set( mat3_identity, -SkewSymmetric( a1 ) );

	// [EN] J2 = [-I | Skew(a2)] when body2 exists; otherwise J2 is zero (opposite body is the world/master).
	// [RU] J2 = [-I | Skew(a2)] при наличии body2; иначе J2 нулевая (противоположное тело — мир/мастер).
	if ( body2 ) {
		J2.Set( -mat3_identity, SkewSymmetric( a2 ) );
	}
	else {
		J2.Zero( 3, 6 );
	}

	// [EN] A cone or pyramid limit can be active; they are mutually exclusive, so Evaluate registers only the existing one via Add() (which adds its LCP rows to the physics frame constraints).
	// [RU] Активен может быть лимит-конус или пирамида; они взаимоисключающие, поэтому Evaluate регистрирует только существующий через Add() (добавляет его строки LCP в frame-ограничения физики).
	if ( coneLimit ) {
		coneLimit->Add( physics, invTimeStep );
	}
	else if ( pyramidLimit ) {
		pyramidLimit->Add( physics, invTimeStep );
	}
}

/*
====================
[EN] ApplyFriction: applies joint friction for the spherical joint if the
     effective friction (GetFriction()) is positive. Two code paths:
      - if af_useImpulseFriction or af_useJointImpulseFriction cvar is set,
        relative angular velocity is damped directly in impulse style;
      - otherwise a lazily created BallAndSocketJointFriction helper fc is
        registered via fc->Add(), which builds LCP friction rows for this frame.
     Original-code note: the impulse branch computes angular *= friction /
     sum(inverse mass) and applies it through inverse masses (not inertia
     tensors); this is how the original code is written (same in the universal
     joint).
[RU] ApplyFriction: применяет трение шарнира для сферического шарнира, если
     эффективное трение (GetFriction()) положительно. Два пути:
      - если включён cvar af_useImpulseFriction или af_useJointImpulseFriction,
        относительная угловая скорость гасится напрямую импульсным способом;
      - иначе лениво создаваемый помощник BallAndSocketJointFriction fc
        регистрируется через fc->Add(), который строит строки LCP трения на
        этот кадр.
     Замечание об оригинале: в импульсной ветке вычисляется angular *= friction /
     сумма(обратных масс) и применяется через обратные массы (не тензоры
     инерции); так написано в оригинале (аналогично в универсальном шарнире).

@param invTimeStep [EN] 1 / timeStep in 1/seconds, passed to fc->Add() (and unused in the impulse branch).
@param invTimeStep [RU] 1 / timeStep в 1/секунду, передаётся в fc->Add() (в импульсной ветке не используется).
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::ApplyFriction
================
*/
void idAFConstraint_BallAndSocketJoint::ApplyFriction( float invTimeStep ) {
	// [EN] angular: relative angular velocity of body1 w.r.t. body2 (or body1's own angular velocity for world), used in the impulse branch.
	// [EN] invMass: sum of inverse masses of the two bodies (original code uses inverse mass where inertia would normally appear).
	// [EN] currentFriction: effective friction from GetFriction(); if <= 0 the method returns immediately.
	// [RU] angular: относительная угловая скорость body1 относительно body2 (или собственная угловая скорость body1 для мира), используется в импульсной ветке.
	// [RU] invMass: сумма обратных масс двух тел (в оригинале используется обратная масса там, где обычно нужна инерция).
	// [RU] currentFriction: эффективное трение из GetFriction(); при <= 0 метод сразу выходит.
	idVec3 angular;
	float invMass, currentFriction;

	currentFriction = GetFriction();

	if ( currentFriction <= 0.0f ) {
		return;
	}

	// [EN] Impulse-friction mode: directly subtract part of the relative angular velocity from body1 and add it to body2, weighted by inverse masses. The formula uses invMass (sum of inverse masses) and each body's GetInverseMass() as in the original.
	// [RU] Режим импульсного трения: напрямую вычитаем часть относительной угловой скорости из body1 и добавляем в body2 с весами по обратным массам. Формула использует invMass (сумму обратных масс) и GetInverseMass() каждого тела, как в оригинале.
	if ( af_useImpulseFriction.GetBool() || af_useJointImpulseFriction.GetBool() ) {

		angular = body1->GetAngularVelocity();
		invMass = body1->GetInverseMass();
		if ( body2 ) {
			angular -= body2->GetAngularVelocity();
			invMass += body2->GetInverseMass();
		}

		angular *= currentFriction / invMass;

		body1->SetAngularVelocity( body1->GetAngularVelocity() - angular * body1->GetInverseMass() );
		if ( body2 ) {
			body2->SetAngularVelocity( body2->GetAngularVelocity() + angular * body2->GetInverseMass() );
		}
	}
	else {
	// [EN] LCP-friction mode: lazily allocate the helper constraint once, bind it to this joint (Setup copies the bodies), then register its friction rows for this frame with fc->Add().
	// [RU] Режим LCP-трения: один раз лениво создаём помощник-ограничение, привязываем его к шарниру (Setup копирует тела), затем регистрируем его строки трения на этот кадр через fc->Add().
		if ( !fc ) {
			fc = new idAFConstraint_BallAndSocketJointFriction;
			fc->Setup( this );
		}

		fc->Add( physics, invTimeStep );
	}
}

/*
====================
[EN] GetForce: forwards to idAFConstraint::GetForce() (reaction force from
     J1^T*lm or J2^T*lm). Original code contains a FIXME noting that the limit
     force is not added yet, so the cone/pyramid limit reaction is not included.
[RU] GetForce: переадресует в idAFConstraint::GetForce() (сила реакции из
     J1^T*lm или J2^T*lm). В оригинале стоит FIXME: сила лимита ещё не
     добавлена, поэтому реакция лимита-конуса/пирамиды не учитывается.

@param body [EN] Body whose reaction force is requested.
@param body [RU] Тело, для которого запрашивается сила реакции.
@param force [EN] Output 6-component spatial force.
@param force [RU] Выходная 6-компонентная пространственная сила.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::GetForce
================
*/
void idAFConstraint_BallAndSocketJoint::GetForce( idAFBody *body, idVec6 &force ) {
	idAFConstraint::GetForce( body, force );
	// [EN] Original FIXME: limit force is not added here yet (cone/pyramid reaction is missing from GetForce output).
	// [RU] FIXME оригинала: сила лимита здесь ещё не добавляется (реакция конуса/пирамиды отсутствует в выводе GetForce).
	// FIXME: add limit force
}

/*
====================
[EN] Translate: when body2 is NULL, shifts the world-space anchor2 by the
     translation; then forwards the translation to the active cone/pyramid limit
     (the limit only reacts if it is anchored in world space too).
[RU] Translate: при body2 == NULL сдвигает мировой anchor2 на перенос; затем
     передаёт перенос активному лимиту-конусу/пирамиде (лимит реагирует, только
     если он тоже привязан к мировому пространству).

@param translation [EN] World-space translation (Doom units).
@param translation [RU] Перенос в мировых координатах (юниты Doom).
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::Translate
================
*/
void idAFConstraint_BallAndSocketJoint::Translate( const idVec3 &translation ) {
	if ( !body2 ) {
		anchor2 += translation;
	}
	if ( coneLimit ) {
		coneLimit->Translate( translation );
	}
	else if ( pyramidLimit ) {
		pyramidLimit->Translate( translation );
	}
}

/*
====================
[EN] Rotate: when body2 is NULL, rotates the world-space anchor2 around the
     rotation origin (anchor2 *= rotation); then forwards the rotation to the
     active cone/pyramid limit.
[RU] Rotate: при body2 == NULL поворачивает мировой anchor2 вокруг начала
     поворота (anchor2 *= rotation); затем передаёт поворот активному лимиту-
     конусу/пирамиде.

@param rotation [EN] World-space rotation (idRotation, angle in degrees).
@param rotation [RU] Поворот в мировых координатах (idRotation, угол в градусах).
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::Rotate
================
*/
void idAFConstraint_BallAndSocketJoint::Rotate( const idRotation &rotation ) {
	if ( !body2 ) {
		anchor2 *= rotation;
	}
	if ( coneLimit ) {
		coneLimit->Rotate( rotation );
	}
	else if ( pyramidLimit ) {
		pyramidLimit->Rotate( rotation );
	}
}

/*
====================
[EN] GetCenter: returns the world-space position of the joint's anchor on
     body1: body1 origin + anchor1 transformed by body1's world axis.
[RU] GetCenter: возвращает мировую позицию якоря шарнира на body1: начало
     body1 + anchor1, преобразованный мировой осью body1.

@param center [EN] Output world-space anchor point.
@param center [RU] Выходная точка якоря в мировых координатах.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::GetCenter
================
*/
void idAFConstraint_BallAndSocketJoint::GetCenter( idVec3 &center ) {
	center = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
}

/*
====================
[EN] DebugDraw: computes the world position of the anchor (a1) and draws three
     blue axis-aligned cross lines of total length 10 units (+/-5 along X, Y, Z)
     through it. If the af_showLimits console variable is on, also draws the
     active cone and/or pyramid limit visualization.
[RU] DebugDraw: вычисляет мировую позицию якоря (a1) и рисует через неё три
     синие осевые линии креста общей длиной 10 юнитов (+/-5 по X, Y, Z). Если
     включена консольная переменная af_showLimits, также рисует визуализацию
     активного лимита-конуса и/или пирамиды.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::DebugDraw
================
*/
void idAFConstraint_BallAndSocketJoint::DebugDraw( void ) {
	// [EN] a1: world-space pivot position of the joint on body1 (body1 origin + anchor1 * body1 world axis); the debug cross is centered here.
	// [RU] a1: мировая позиция шарнира на body1 (начало body1 + anchor1 * мировая ось body1); здесь центрируется отладочный крест.
	idVec3 a1 = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
	gameRenderWorld->DebugLine( colorBlue, a1 - idVec3( 5, 0, 0 ), a1 + idVec3( 5, 0, 0 ) );
	gameRenderWorld->DebugLine( colorBlue, a1 - idVec3( 0, 5, 0 ), a1 + idVec3( 0, 5, 0 ) );
	gameRenderWorld->DebugLine( colorBlue, a1 - idVec3( 0, 0, 5 ), a1 + idVec3( 0, 0, 5 ) );

	// [EN] af_showLimits is a console variable (cvar) toggling debug drawing of angular limits; when off, only the anchor cross is drawn.
	// [RU] af_showLimits — консольная переменная (cvar), включающая отладочную отрисовку угловых лимитов; когда выключена, рисуется только крест якоря.
	if ( af_showLimits.GetBool() ) {
		if ( coneLimit ) {
			coneLimit->DebugDraw();
		}
		if ( pyramidLimit ) {
			pyramidLimit->DebugDraw();
		}
	}
}

/*
====================
[EN] Save: writes base constraint data, then anchor1, anchor2 and friction. If
     a cone or pyramid limit object currently exists, its Save() is called too
     (the limit is saved only when the pointer is non-NULL; fc is not saved and
     is recreated lazily).
[RU] Save: записывает базовые данные ограничения, затем anchor1, anchor2 и
     friction. Если объект лимита-конуса или пирамиды сейчас существует,
     вызывается и его Save() (лимит сохраняется только при ненулевом указателе;
     fc не сохраняется и пересоздаётся лениво).

@param saveFile [EN] Save-game writer.
@param saveFile [RU] Объект записи сохранения.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::Save
================
*/
void idAFConstraint_BallAndSocketJoint::Save( idSaveGame *saveFile ) const {
	idAFConstraint::Save( saveFile );
	saveFile->WriteVec3( anchor1 );
	saveFile->WriteVec3( anchor2 );
	saveFile->WriteFloat( friction );
	if ( coneLimit ) {
		coneLimit->Save( saveFile );
	}
	if ( pyramidLimit ) {
		pyramidLimit->Save( saveFile );
	}
}

/*
====================
[EN] Restore: reads base constraint data, then anchor1, anchor2 and friction,
     and calls Restore() on existing cone/pyramid limit objects. Note: the
     original only reads limit data if the corresponding pointer is already
     non-NULL before Restore (i.e. the game must recreate the limit objects
     first); otherwise saved limit bytes are not consumed by this function.
[RU] Restore: читает базовые данные ограничения, затем anchor1, anchor2 и
     friction, и вызывает Restore() у существующих объектов лимита-конуса/
     пирамиды. Примечание: оригинал читает данные лимита, только если
     соответствующий указатель уже не NULL до Restore (т.е. игра должна
     пересоздать объекты лимитов заранее); иначе сохранённые байты лимита этой
     функцией не читаются.

@param saveFile [EN] Save-game reader.
@param saveFile [RU] Объект чтения сохранения.
====================
*/
/*
================
idAFConstraint_BallAndSocketJoint::Restore
================
*/
void idAFConstraint_BallAndSocketJoint::Restore( idRestoreGame *saveFile ) {
	idAFConstraint::Restore( saveFile );
	saveFile->ReadVec3( anchor1 );
	saveFile->ReadVec3( anchor2 );
	saveFile->ReadFloat( friction );
	if ( coneLimit ) {
		coneLimit->Restore( saveFile );
	}
	if ( pyramidLimit ) {
		pyramidLimit->Restore( saveFile );
	}
}


/*
====================
[EN] idAFConstraint_BallAndSocketJointFriction: helper constraint that adds 3
     angular friction rows (world X/Y/Z rotation) for a spherical joint when
     impulse-friction cvars are off. It is not a primary constraint (solved as
     an auxiliary frame constraint) and is owned (lazily created) by its joint.
     Its bounds lo/hi are +/- (joint effective friction * length of the joint's
     multiplier vector), approximating Coulomb friction proportional to the joint
     reaction force.
[RU] idAFConstraint_BallAndSocketJointFriction: вспомогательное ограничение,
     добавляющее 3 строки углового трения (вращение по мировым X/Y/Z) для
     сферического шарнира, когда импульсные cvar-ы трения выключены. Не является
     первичным ограничением (решается как вспомогательное frame-ограничение) и
     принадлежит шарниру (создаётся лениво). Его границы lo/hi равны +/-
     (эффективное трение шарнира * длина вектора множителей шарнира), что
     приближает кулоновское трение, пропорциональное реакции в шарнире.
====================
*/
//===============================================================
//
//	idAFConstraint_BallAndSocketJointFriction
//
//===============================================================

/*
====================
[EN] idAFConstraint_BallAndSocketJointFriction: constructor. Sets type to
     CONSTRAINT_FRICTION, name "ballAndSocketJointFriction", allocates 3 rows,
     clears the joint pointer, sets allowPrimary = false (not solved as a
     primary constraint) and frameConstraint = true (solved as an auxiliary
     frame constraint).
[RU] idAFConstraint_BallAndSocketJointFriction: конструктор. Ставит type =
     CONSTRAINT_FRICTION, имя "ballAndSocketJointFriction", выделяет 3 строки,
     обнуляет указатель joint, включает allowPrimary = false (не решается как
     первичное ограничение) и frameConstraint = true (решается как
     вспомогательное frame-ограничение).
====================
*/
/*
================
idAFConstraint_BallAndSocketJointFriction::idAFConstraint_BallAndSocketJointFriction
================
*/
idAFConstraint_BallAndSocketJointFriction::idAFConstraint_BallAndSocketJointFriction( void ) {
	type = CONSTRAINT_FRICTION;
	name = "ballAndSocketJointFriction";
	InitSize( 3 );
	joint = NULL;
	fl.allowPrimary = false;
	fl.frameConstraint = true;
}

/*
====================
[EN] Setup: remembers the spherical joint this friction helper belongs to and
     copies its body1/body2 pointers (the helper does not own the bodies). The
     joint pointer is used later in Add() to read effective friction and the
     joint reaction multiplier magnitude.
[RU] Setup: запоминает сферический шарнир, которому принадлежит помощник
     трения, и копирует его указатели body1/body2 (помощник не владеет телами).
     Указатель joint используется позже в Add() для чтения эффективного трения
     и длины вектора множителей реакции шарнира.

@param bsj [EN] Ball-and-socket joint to damp.
@param bsj [RU] Шарнир «шар в гнезде», который нужно гасить.
====================
*/
/*
================
idAFConstraint_BallAndSocketJointFriction::Setup
================
*/
void idAFConstraint_BallAndSocketJointFriction::Setup( idAFConstraint_BallAndSocketJoint *bsj ) {
	this->joint = bsj;
	body1 = bsj->GetBody1();
	body2 = bsj->GetBody2();
}

/*
====================
[EN] Evaluate: intentionally does nothing. This helper is not evaluated through
     the normal constraint matrix path; all its work happens in Add(), which is
     called from the joint's ApplyFriction() and registers the rows as a frame
     constraint.
[RU] Evaluate: намеренно ничего не делает. Этот помощник не вычисляется через
     обычный путь матрицы ограничений; вся работа происходит в Add(), который
     вызывается из ApplyFriction() шарнира и регистрирует строки как frame-
     ограничение.

@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
====================
*/
/*
================
idAFConstraint_BallAndSocketJointFriction::Evaluate
================
*/
void idAFConstraint_BallAndSocketJointFriction::Evaluate( float invTimeStep ) {
	// [EN] Original comment "do nothing": Evaluate is intentionally empty for this helper.
	// [RU] Исходный комментарий «do nothing»: Evaluate намеренно пуст у этого помощника.
	// do nothing
}

/*
====================
[EN] ApplyFriction: intentionally does nothing; the actual friction rows are
     LCP rows added in Add() and solved together with other auxiliary
     constraints.
[RU] ApplyFriction: намеренно ничего не делает; реальные строки трения — это
     строки LCP, добавляемые в Add() и решаемые вместе с остальными
     вспомогательными ограничениями.

@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
====================
*/
/*
================
idAFConstraint_BallAndSocketJointFriction::ApplyFriction
================
*/
void idAFConstraint_BallAndSocketJointFriction::ApplyFriction( float invTimeStep ) {
	// [EN] Original comment "do nothing": ApplyFriction is intentionally empty for this helper.
	// [RU] Исходный комментарий «do nothing»: ApplyFriction намеренно пуст у этого помощника.
	// do nothing
}

/*
====================
[EN] Add: builds and registers the 3 angular friction rows for this frame.
     Sets physics = phys, computes f = joint->GetFriction() *
     joint->GetMultiplier().Length() (effective friction times the magnitude of
     the joint's last LCP multiplier vector — a cheap measure of how hard the
     joint is loaded). If f == 0 nothing is added and false is returned.
     Otherwise lo[0..2] = -f, hi[0..2] = +f, J1 is 3x6 with identity columns
     3..5 (body1 angular velocity), and if body2 exists J2 is likewise 3x6
     with identity columns 3..5. Registers itself via
     physics->AddFrameConstraint(this) so the rows are solved this frame, then
     returns true.
     Original-code note: J2 uses the SAME +1 sign as J1 here; physically the
     relative angular velocity row should use -1 for body2 (compare
     UniversalJointFriction::Add which uses -dir for body2). Likely an original
     inconsistency; kept unchanged.
[RU] Add: строит и регистрирует 3 строки углового трения на этот кадр.
     Задаёт physics = phys, вычисляет f = joint->GetFriction() *
     joint->GetMultiplier().Length() (эффективное трение, умноженное на длину
     вектора множителей последнего LCP-решения шарнира — грубая мера нагрузки
     шарнира). При f == 0 ничего не добавляет и возвращает false. Иначе
     lo[0..2] = -f, hi[0..2] = +f, J1 — 3x6 с единичными столбцами 3..5
     (угловая скорость body1), и при наличии body2 J2 — тоже 3x6 с единичными
     столбцами 3..5. Регистрирует себя через physics->AddFrameConstraint(this),
     чтобы строки решались в этом кадре, и возвращает true.
     Замечание об оригинале: в J2 стоит тот же знак +1, что и в J1; физически
     строка относительной угловой скорости должна иметь -1 для body2 (сравните
     UniversalJointFriction::Add, где для body2 стоят -dir). Вероятно,
     несоответствие оригинала; оставлено без изменений.

@param phys [EN] Owning articulated-figure physics object.
@param phys [RU] Владеющий физический объект сочленённой фигуры.
@param invTimeStep [EN] 1 / timeStep in 1/seconds (not used in the row math; kept for the common Add interface).
@param invTimeStep [RU] 1 / timeStep в 1/секунду (в формулах строк не используется; оставлен для общего интерфейса Add).
@return [EN] True if friction rows were registered; false if effective friction * multiplier length is zero.
@return [RU] Истина, если строки трения зарегистрированы; ложь, если произведение эффективного трения на длину множителей равно нулю.
====================
*/
/*
================
idAFConstraint_BallAndSocketJointFriction::Add
================
*/
bool idAFConstraint_BallAndSocketJointFriction::Add( idPhysics_AF *phys, float invTimeStep ) {
	// [EN] f: maximum friction multiplier magnitude for this frame = effective joint friction * length of the joint's Lagrange multiplier vector; bounds are +/-f.
	// [RU] f: максимальная величина множителя трения на этот кадр = эффективное трение шарнира * длина вектора множителей Лагранжа шарнира; границы равны +/-f.
	float f;

	physics = phys;

	f = joint->GetFriction() * joint->GetMultiplier().Length();
	if ( f == 0.0f ) {
		return false;
	}

	// [EN] LCP bounds for the 3 angular friction rows: symmetric +/-f; within these bounds the solver may apply friction torque up to f.
	// [RU] Границы LCP для 3 строк углового трения: симметричные +/-f; в этих пределах солвер может приложить момент трения до f.
	lo[0] = lo[1] = lo[2] = -f;
	hi[0] = hi[1] = hi[2] = f;

	// [EN] J1: 3x6 Jacobian with zero linear part and identity on angular components 3,4,5 (world angular velocity of body1).
	// [RU] J1: якобиан 3x6 с нулевой линейной частью и единицей на угловых компонентах 3,4,5 (мировая угловая скорость body1).
	J1.Zero( 3, 6 );
	J1[0][3] = J1[1][4] = J1[2][5] = 1.0f;

	// [EN] J2: same shape for body2. NOTE: original code writes +1 here (same sign as J1) even though body2 rotates relatively in the opposite direction; preserved quirk.
	// [RU] J2: такой же формы для body2. ПРИМЕЧАНИЕ: в оригинале здесь +1 (тот же знак, что в J1), хотя body2 вращается относительно в противоположную сторону; особенность сохранена.
	if ( body2 ) {

		J2.Zero( 3, 6 );
		J2[0][3] = J2[1][4] = J2[2][5] = 1.0f;
	}

	// [EN] Register this constraint as a frame (auxiliary) constraint so the solver includes its rows in this frame's LCP; AddFrameConstraint also stores physics in the constraint.
	// [RU] Регистрируем ограничение как frame (вспомогательное), чтобы солвер включил его строки в LCP этого кадра; AddFrameConstraint также сохраняет physics в ограничении.
	physics->AddFrameConstraint( this );

	return true;
}

/*
====================
[EN] Translate: empty no-op. The friction rows are rebuilt in world space each
     frame from the joint's current friction and multipliers, so no stored
     world position needs translating.
[RU] Translate: пустая функция. Строки трения перестраиваются в мировом
     пространстве каждый кадр из текущего трения и множителей шарнира, поэтому
     хранимую мировую позицию сдвигать не нужно.

@param translation [EN] World-space translation (ignored).
@param translation [RU] Перенос в мировых координатах (игнорируется).
====================
*/
/*
================
idAFConstraint_BallAndSocketJointFriction::Translate
================
*/
void idAFConstraint_BallAndSocketJointFriction::Translate( const idVec3 &translation ) {
}

/*
====================
[EN] Rotate: empty no-op; friction rows are rebuilt in world space each frame.
[RU] Rotate: пустая функция; строки трения пересобираются в мировом
     пространстве каждый кадр.

@param rotation [EN] World-space rotation (ignored).
@param rotation [RU] Поворот в мировых координатах (игнорируется).
====================
*/
/*
================
idAFConstraint_BallAndSocketJointFriction::Rotate
================
*/
void idAFConstraint_BallAndSocketJointFriction::Rotate( const idRotation &rotation ) {
}


/*
====================
[EN] idAFConstraint_UniversalJoint: universal (Cardan/Hooke) joint with 2
     rotational degrees of freedom. Like a ball-and-socket joint it keeps the
     anchors of body1 and body2 (or world/master) together (3 rows), and adds a
     4th row that constrains the relative rotation about the Cardan shafts so
     the two bodies rotate with the "homokinetic" (constant velocity) coupling
     of a real universal joint. It stores anchors, shaft directions and Cardan
     axis in body-local space, supports optional cone/pyramid angular limits
     and joint friction (impulse damping or a UniversalJointFriction helper).
[RU] idAFConstraint_UniversalJoint: универсальный (карданов/Гука) шарнир с 2
     вращательными степенями свободы. Как и «шар в гнезде», совмещает якоря
     body1 и body2 (или мира/мастера) (3 строки) и добавляет 4-ю строку,
     ограничивающую относительный поворот вокруг осей кардана, чтобы тела
     вращались по гомокинетической (с постоянной скоростью) связи реального
     универсального шарнира. Хранит якоря, направления осей и ось кардана в
     локальном пространстве тел, поддерживает опциональные угловые лимиты-
     конус/пирамиду и трение шарнира (импульсное гашение или помощник
     UniversalJointFriction).
====================
*/
//===============================================================
//
//	idAFConstraint_UniversalJoint
//
//===============================================================

/*
====================
[EN] idAFConstraint_UniversalJoint: constructor. Asserts body1, sets type
     CONSTRAINT_UNIVERSALJOINT, stores name/bodies, allocates 4 constraint rows,
     clears coneLimit/pyramidLimit/fc and friction, sets allowPrimary = true and
     noCollision = true. Anchor/shaft data is normally configured afterwards via
     SetAnchor() and SetShafts().
[RU] idAFConstraint_UniversalJoint: конструктор. Проверяет body1, ставит type =
     CONSTRAINT_UNIVERSALJOINT, сохраняет имя/тела, выделяет 4 строки
     ограничений, обнуляет coneLimit/pyramidLimit/fc и friction, включает
     allowPrimary = true и noCollision = true. Якоря/оси обычно настраиваются
     позже через SetAnchor() и SetShafts().

@param name [EN] Constraint name.
@param name [RU] Имя ограничения.
@param body1 [EN] First constrained body (must not be NULL).
@param body1 [RU] Первое ограничиваемое тело (не NULL).
@param body2 [EN] Second body, or NULL for world/master.
@param body2 [RU] Второе тело или NULL для мира/мастера.
====================
*/
/*
================
idAFConstraint_UniversalJoint::idAFConstraint_UniversalJoint
================
*/
idAFConstraint_UniversalJoint::idAFConstraint_UniversalJoint( const idStr &name, idAFBody *body1, idAFBody *body2 ) {
	assert( body1 );
	type = CONSTRAINT_UNIVERSALJOINT;
	this->name = name;
	this->body1 = body1;
	this->body2 = body2;
	InitSize( 4 );
	coneLimit = NULL;
	pyramidLimit = NULL;
	friction = 0.0f;
	fc = NULL;
	fl.allowPrimary = true;
	fl.noCollision = true;
}

/*
====================
[EN] ~idAFConstraint_UniversalJoint: deletes the owned cone limit, pyramid limit
     and friction helper fc if they exist. (Unlike the spherical joint
     destructor, this one also frees fc.)
[RU] ~idAFConstraint_UniversalJoint: удаляет принадлежащие объекты лимита-
     конуса, пирамиды и помощник трения fc, если они существуют. (В отличие от
     деструктора сферического шарнира, здесь fc тоже освобождается.)
====================
*/
/*
================
idAFConstraint_UniversalJoint::~idAFConstraint_UniversalJoint
================
*/
idAFConstraint_UniversalJoint::~idAFConstraint_UniversalJoint( void ) {
	if ( coneLimit ) {
		delete coneLimit;
	}
	if ( pyramidLimit ) {
		delete pyramidLimit;
	}
	if ( fc ) {
		delete fc;
	}
}

/*
====================
[EN] SetAnchor: sets the joint pivot from a world-space position. anchor1 is
     stored in body1 local space; anchor2 in body2 local space if body2 exists,
     otherwise anchor2 is the world position itself. Existing cone/pyramid
     limits get their anchor updated to anchor2.
[RU] SetAnchor: задаёт точку шарнира по мировой позиции. anchor1 хранится в
     локальном пространстве body1; anchor2 — в локальном пространстве body2
     при его наличии, иначе anchor2 — сама мировая позиция. Существующие
     лимиты-конус/пирамида получают обновлённый якорь anchor2.

@param worldPosition [EN] Pivot point in world space (Doom units).
@param worldPosition [RU] Точка шарнира в мировых координатах (юниты Doom).
====================
*/
/*
================
idAFConstraint_UniversalJoint::SetAnchor
================
*/
void idAFConstraint_UniversalJoint::SetAnchor( const idVec3 &worldPosition ) {

	// [EN] Original comments: "get anchor relative to center of mass of body1/body2" — convert the world pivot into each body's local space (the body origin is its center of mass).
	// [RU] Перевод исходных комментариев: «получить якорь относительно центра масс body1/body2» — перевод мировой точки шарнира в локальное пространство каждого тела (начало тела совпадает с его центром масс).
	// get anchor relative to center of mass of body1
	anchor1 = ( worldPosition - body1->GetWorldOrigin() ) * body1->GetWorldAxis().Transpose();
	if ( body2 ) {
		// get anchor relative to center of mass of body2
		anchor2 = ( worldPosition - body2->GetWorldOrigin() ) * body2->GetWorldAxis().Transpose();
	}
	else {
		anchor2 = worldPosition;
	}

	if ( coneLimit ) {
		coneLimit->SetAnchor( anchor2 );
	}
	if ( pyramidLimit ) {
		pyramidLimit->SetAnchor( anchor2 );
	}
}

/*
====================
[EN] GetAnchor: returns the current pivot position in world space (anchor2
     transformed by body2's world origin/axis when body2 exists; otherwise
     anchor2 is already world space).
[RU] GetAnchor: возвращает текущую позицию шарнира в мировых координатах
     (anchor2, преобразованный мировыми началом/осью body2 при наличии body2;
     иначе anchor2 уже в мировом пространстве).

@return [EN] Pivot position in world space.
@return [RU] Позиция шарнира в мировых координатах.
====================
*/
/*
================
idAFConstraint_UniversalJoint::GetAnchor
================
*/
idVec3 idAFConstraint_UniversalJoint::GetAnchor( void ) const {
	if ( body2 ) {
		return body2->GetWorldOrigin() + body2->GetWorldAxis() * anchor2;
	}
	return anchor2;
}

/*
====================
[EN] SetShafts: defines the Cardan shaft directions from two world-space
     vectors at call time. Stores normalized shaft1/shaft2; computes the Cardan
     axis as the cross product shaft1 x shaft2 (the axis about which the joint
     cannot rotate freely). If the shafts are parallel (cross product zero), it
     falls back to an arbitrary orthogonal basis of shaft1. Then converts
     shaft1/axis1 into body1 local space; if body2 exists converts shaft2/axis2
     into body2 local space, otherwise leaves them in world space. Finally
     updates the body1 axis of any active cone/pyramid limit to shaft1 (local).
     Original-code note: the two stored lengths l are only used by
     assert(l != 0); in release builds they are effectively unused.
[RU] SetShafts: задаёт направления осей кардана двумя мировыми векторами на
     момент вызова. Сохраняет нормализованные shaft1/shaft2; вычисляет ось
     кардана как векторное произведение shaft1 x shaft2 (ось, вокруг которой
     шарнир не может свободно вращаться). Если оси параллельны (произведение
     ноль), берётся произвольный ортогональный базис от shaft1. Затем
     переводит shaft1/axis1 в локальное пространство body1; при наличии body2
     переводит shaft2/axis2 в локальное пространство body2, иначе оставляет их
     в мировом. В конце обновляет ось body1 активных лимитов-конуса/пирамиды на
     shaft1 (локальный). Замечание об оригинале: две сохранённые длины l
     используются только в assert(l != 0); в release-сборке фактически не
     используются.

@param cardanShaft1 [EN] First Cardan shaft direction in world space at call time.
@param cardanShaft1 [RU] Направление первой оси кардана в мировых координатах на момент вызова.
@param cardanShaft2 [EN] Second Cardan shaft direction in world space at call time.
@param cardanShaft2 [RU] Направление второй оси кардана в мировых координатах на момент вызова.
====================
*/
/*
================
idAFConstraint_UniversalJoint::SetShafts
================
*/
void idAFConstraint_UniversalJoint::SetShafts( const idVec3 &cardanShaft1, const idVec3 &cardanShaft2 ) {
	// [EN] cardanAxis: vector orthogonal to both shafts (shaft1 x shaft2), later normalized and converted to body-local space; it is the Cardan axis constrained by the 4th row.
	// [EN] l: temporary length returned by Normalize(); only used by assert(l != 0) to reject zero-length shafts.
	// [RU] cardanAxis: вектор, ортогональный обеим осям (shaft1 x shaft2), затем нормализуется и переводится в локальное пространство тела; это ось кардана, ограничиваемая 4-й строкой.
	// [RU] l: временная длина из Normalize(); используется только в assert(l != 0) для отсева нулевых осей.
	idVec3 cardanAxis;
	float l;

	shaft1 = cardanShaft1;
	l = shaft1.Normalize();
	assert( l != 0.0f );
	shaft2 = cardanShaft2;
	l = shaft2.Normalize();
	assert( l != 0.0f );

	// [EN] Original comment: "the cardan axis is a vector orthogonal to both cardan shafts". The cross product gives it; if it is zero (parallel shafts) the next block builds an arbitrary orthogonal axis instead.
	// [RU] Перевод исходного комментария: «ось кардана — вектор, ортогональный обеим осям кардана». Её даёт векторное произведение; если оно ноль (оси параллельны), следующий блок строит произвольную ортогональную ось.
	// the cardan axis is a vector orthogonal to both cardan shafts
	cardanAxis = shaft1.Cross( shaft2 );
	if ( cardanAxis.Normalize() == 0.0f ) {
		// [EN] vecY: scratch vector for OrthogonalBasis() when the two shafts are parallel; OrthogonalBasis(cardanAxis, vecY) fills cardanAxis with a vector perpendicular to shaft1 and vecY with a second perpendicular vector.
		// [RU] vecY: временный вектор для OrthogonalBasis(), когда две оси параллельны; OrthogonalBasis(cardanAxis, vecY) заполняет cardanAxis вектором, перпендикулярным shaft1, а vecY — вторым перпендикулярным вектором.
		idVec3 vecY;
		shaft1.OrthogonalBasis( cardanAxis, vecY );
		cardanAxis.Normalize();
	}

	// [EN] Convert shaft1 and the Cardan axis from world space into body1 local space (multiply by body1 world axis transposed = inverse rotation).
	// [RU] Переводим shaft1 и ось кардана из мирового пространства в локальное пространство body1 (умножение на транспонированную мировую ось body1 = обратный поворот).
	shaft1 *= body1->GetWorldAxis().Transpose();
	axis1 = cardanAxis * body1->GetWorldAxis().Transpose();
	// [EN] Similarly convert shaft2/axis2 into body2 local space when body2 exists; otherwise they stay in world space (body2 == world).
	// [RU] Аналогично переводим shaft2/axis2 в локальное пространство body2 при его наличии; иначе они остаются в мировом пространстве (body2 == мир).
	if ( body2 ) {
		shaft2 *= body2->GetWorldAxis().Transpose();
		axis2 = cardanAxis * body2->GetWorldAxis().Transpose();
	}
	else {
		axis2 = cardanAxis;
	}

	// [EN] Active limits track shaft1 as the body1 axis that must remain inside the cone/pyramid.
	// [RU] Активные лимиты отслеживают shaft1 как ось body1, которая должна оставаться внутри конуса/пирамиды.
	if ( coneLimit ) {
		coneLimit->SetBody1Axis( shaft1 );
	}
	if ( pyramidLimit ) {
		pyramidLimit->SetBody1Axis( shaft1 );
	}
}

/*
====================
[EN] SetNoLimit: deletes any active cone or pyramid limit and clears the
     pointer, leaving the universal joint without angular limits. Does not
     touch friction/fc.
[RU] SetNoLimit: удаляет активный лимит-конус или пирамиду и обнуляет
     указатель, оставляя универсальный шарнир без угловых лимитов. Не трогает
     трение/fc.
====================
*/
/*
================
idAFConstraint_UniversalJoint::SetNoLimit
================
*/
void idAFConstraint_UniversalJoint::SetNoLimit( void ) {
	if ( coneLimit ) {
		delete coneLimit;
		coneLimit = NULL;
	}
	if ( pyramidLimit ) {
		delete pyramidLimit;
		pyramidLimit = NULL;
	}
}

/*
====================
[EN] SetConeLimit: creates (lazily) or reconfigures a cone angular limit for
     the universal joint, deleting any existing pyramid limit. coneAxis is a
     world-space vector at call time (converted to body2 space if body2 exists,
     else world space). Unlike the spherical joint version there is no separate
     body1Axis parameter: the tracked direction inside the cone is always the
     joint's shaft1 (stored in body1 local space). Setup receives anchor2,
     converted coneAxis, coneAngle in degrees and shaft1. Copies the current
     physics pointer to a newly created limit only.
[RU] SetConeLimit: создаёт (лениво) или перенастраивает угловой лимит-конус для
     универсального шарнира, удаляя существующий лимит-пирамиду. coneAxis —
     мировой вектор на момент вызова (переводится в пространство body2 при его
     наличии, иначе мировое). В отличие от версии сферического шарнира здесь нет
     отдельного параметра body1Axis: отслеживаемое внутри конуса направление —
     всегда shaft1 шарнира (хранится в локальном пространстве body1). В Setup
     передаются anchor2, преобразованная coneAxis, coneAngle в градусах и
     shaft1. Текущий указатель physics копируется только в новый лимит.

@param coneAxis [EN] Cone central axis in world space at call time.
@param coneAxis [RU] Центральная ось конуса в мировых координатах на момент вызова.
@param coneAngle [EN] Cone opening angle in degrees.
@param coneAngle [RU] Угол раствора конуса в градусах.
====================
*/
/*
================
idAFConstraint_UniversalJoint::SetConeLimit
================
*/
void idAFConstraint_UniversalJoint::SetConeLimit( const idVec3 &coneAxis, const float coneAngle ) {
	if ( pyramidLimit ) {
		delete pyramidLimit;
		pyramidLimit = NULL;
	}
	if ( !coneLimit ) {
		coneLimit = new idAFConstraint_ConeLimit;
		coneLimit->SetPhysics( physics );
	}
	if ( body2 ) {
		coneLimit->Setup( body1, body2, anchor2, coneAxis * body2->GetWorldAxis().Transpose(), coneAngle, shaft1 );
	}
	else {
		coneLimit->Setup( body1, body2, anchor2, coneAxis, coneAngle, shaft1 );
	}
}

/*
====================
[EN] SetPyramidLimit: creates (lazily) or reconfigures a pyramid angular limit
     for the universal joint, deleting any existing cone limit. pyramidAxis and
     baseAxis are world-space vectors at call time (converted to body2 space if
     body2 exists); angle1/angle2 are opening angles in degrees. The tracked
     body1 direction is shaft1 (as in SetConeLimit). The physics pointer is
     copied only when the limit object is first created.
[RU] SetPyramidLimit: создаёт (лениво) или перенастраивает угловой лимит-
     пирамиду для универсального шарнира, удаляя существующий лимит-конус.
     pyramidAxis и baseAxis — мировые векторы на момент вызова (переводятся в
     пространство body2 при его наличии); angle1/angle2 — углы раствора в
     градусах. Отслеживаемое направление body1 — shaft1 (как и в SetConeLimit).
     Указатель physics копируется только при первом создании объекта лимита.

@param pyramidAxis [EN] Central pyramid axis in world space at call time.
@param pyramidAxis [RU] Центральная ось пирамиды в мировых координатах на момент вызова.
@param baseAxis [EN] Reference axis perpendicular to pyramidAxis, world space at call time.
@param baseAxis [RU] Опорная ось, перпендикулярная pyramidAxis, в мировых координатах на момент вызова.
@param angle1 [EN] Opening angle in degrees along the first plane.
@param angle1 [RU] Угол раствора в градусах в первой плоскости.
@param angle2 [EN] Opening angle in degrees along the second plane.
@param angle2 [RU] Угол раствора в градусах во второй плоскости.
====================
*/
/*
================
idAFConstraint_UniversalJoint::SetPyramidLimit
================
*/
void idAFConstraint_UniversalJoint::SetPyramidLimit( const idVec3 &pyramidAxis, const idVec3 &baseAxis,
														const float angle1, const float angle2 ) {
	if ( coneLimit ) {
		delete coneLimit;
		coneLimit = NULL;
	}
	if ( !pyramidLimit ) {
		pyramidLimit = new idAFConstraint_PyramidLimit;
		pyramidLimit->SetPhysics( physics );
	}
	if ( body2 ) {
		pyramidLimit->Setup( body1, body2, anchor2, pyramidAxis * body2->GetWorldAxis().Transpose(),
									baseAxis * body2->GetWorldAxis().Transpose(), angle1, angle2, shaft1 );
	}
	else {
		pyramidLimit->Setup( body1, body2, anchor2, pyramidAxis, baseAxis, angle1, angle2, shaft1 );
	}
}

/*
====================
[EN] SetLimitEpsilon: forwards the LCP epsilon to whichever cone/pyramid limit
     currently exists; if no limit exists yet the value is discarded (original
     behavior).
[RU] SetLimitEpsilon: передаёт эпсилон LCP существующему сейчас лимиту-
     конусу/пирамиде; если лимита ещё нет, значение отбрасывается (так в
     оригинале).

@param e [EN] LCP epsilon for limit rows.
@param e [RU] Эпсилон LCP для строк лимита.
====================
*/
/*
================
idAFConstraint_UniversalJoint::SetLimitEpsilon
================
*/
void idAFConstraint_UniversalJoint::SetLimitEpsilon( const float e ) {
	if ( coneLimit ) {
		coneLimit->SetEpsilon( e );
	}
	if ( pyramidLimit ) {
		pyramidLimit->SetEpsilon( e );
	}
}

/*
====================
[EN] GetFriction: returns effective joint friction: af_forceFriction cvar if
     > 0, otherwise stored friction * physics->GetJointFrictionScale().
[RU] GetFriction: возвращает эффективное трение шарнира: cvar af_forceFriction,
     если > 0, иначе сохранённый friction * physics->GetJointFrictionScale().

@return [EN] Effective friction coefficient.
@return [RU] Эффективный коэффициент трения.
====================
*/
/*
================
idAFConstraint_UniversalJoint::GetFriction
================
*/
float idAFConstraint_UniversalJoint::GetFriction( void ) const {
	if ( af_forceFriction.GetFloat() > 0.0f ) {
		return af_forceFriction.GetFloat();
	}
	return friction * physics->GetJointFrictionScale();
}

/*
====================
[EN] Evaluate: builds the 4 constraint rows of the universal joint (homokinetic
     coupling; original banner note: "NOTE: this joint is homokinetic").
     master = body2 or physics master. a1/a2 are world anchor arms, s1/s2 the
     world Cardan shafts, d1 = s1 x (axis1 on body1), d2 = axis2 on body2/master.
     c1[0..2] is the anchor position error correction exactly as in the
     spherical joint (clamped to +/-ERROR_REDUCTION_MAX). J1 (4x6 after
     SetSize) = [I, -Skew(a1); 0, s1-row] (the 4th row constrains angular
     velocity along shaft1); J2 likewise for body2 ([-I, Skew(a2); 0, s2-row])
     or zero.
     For the 4th row: v = s1 x s2; if non-zero, two frames m1 (built from s1
     and v) and m2 (built from -s2 and v) are constructed and d2 is rotated by
     m2^T * m1, aligning the perpendicular reference vectors of both Cardan
     crosses into the same frame. Then c1[3] = -(invTimeStep*ERROR_REDUCTION) *
     (d1 * d2) (the dot product measures how far the cross axes are out of
     alignment), and all 4 rows are clamped. Finally registers an active
     cone/pyramid limit via its Add().
[RU] Evaluate: строит 4 строки ограничений универсального шарнира
     (гомокинетическая связь; примечание оригинала: «NOTE: this joint is
     homokinetic»). master = body2 или мастер физики. a1/a2 — мировые плечи
     якорей, s1/s2 — мировые оси кардана, d1 = s1 x (ось axis1 на body1), d2 =
     ось axis2 на body2/мастере. c1[0..2] — поправка ошибки позиции якорей, как
     в сферическом шарнире (зажимается в +/-ERROR_REDUCTION_MAX). J1 (4x6 после
     SetSize) = [I, -Skew(a1); 0, строка s1] (4-я строка ограничивает угловую
     скорость вдоль shaft1), J2 аналогично для body2 ([-I, Skew(a2); 0, строка
     s2]) или ноль.
     Для 4-й строки: v = s1 x s2; если не ноль, строятся два базиса m1 (из s1
     и v) и m2 (из -s2 и v), и d2 поворачивается на m2^T * m1, приводя
     перпендикулярные опорные векторы обеих крестовин кардана в одну систему.
     Затем c1[3] = -(invTimeStep*ERROR_REDUCTION) * (d1 * d2) (скалярное
     произведение показывает рассогласование осей крестовин), и все 4 строки
     зажимаются. В конце регистрирует активный лимит-конус/пирамиду через его
     Add().

@param invTimeStep [EN] 1 / timeStep in 1/seconds.
@param invTimeStep [RU] 1 / timeStep в 1/секунду.
====================
*/
/*
================
idAFConstraint_UniversalJoint::Evaluate

  NOTE: this joint is homokinetic
================
*/
void idAFConstraint_UniversalJoint::Evaluate( float invTimeStep ) {
	// [EN] a1, a2: world-space anchor arms of body1 and master/body2.
	// [EN] s1, s2: world-space Cardan shaft directions of body1 and master/body2.
	// [EN] d1, d2: world reference vectors perpendicular to shaft/axis on body1 and body2; their dot product gives the 4th-row alignment error.
	// [EN] v: normalized cross product of the two shafts, used as the common basis vector to compare d1/d2.
	// [EN] master: body2 if present, otherwise physics->GetMasterBody() (NULL = world).
	// [RU] a1, a2: мировые плечи якорей body1 и мастера/body2.
	// [RU] s1, s2: мировые направления осей кардана body1 и мастера/body2.
	// [RU] d1, d2: мировые опорные векторы, перпендикулярные оси кардана на body1 и body2; их скалярное произведение даёт ошибку выравнивания 4-й строки.
	// [RU] v: нормализованное векторное произведение осей, общий базисный вектор для сравнения d1/d2.
	// [RU] master: body2, если задан, иначе physics->GetMasterBody() (NULL = мир).
	idVec3 a1, a2, s1, s2, d1, d2, v;
	idAFBody *master;

	master = body2 ? body2 : physics->GetMasterBody();

	// [EN] Compute the world-space anchor arm, shaft direction and perpendicular reference for body1, then the same data for body2 or the master/world.
	// [RU] Вычисляем мировое плечо якоря, направление оси кардана и перпендикулярный опорный вектор для body1, затем те же данные для body2 или мастера/мира.
	a1 = anchor1 * body1->GetWorldAxis();
	s1 = shaft1 * body1->GetWorldAxis();
	d1 = s1.Cross( axis1 * body1->GetWorldAxis() );

	// [EN] With a master/body2 use its transformed world data; without one use the raw world-space stored values (same pattern as other constraints).
	// [RU] При наличии мастера/body2 используем его преобразованные мировые данные; без него — сырые мировые сохранённые значения (тот же приём, что в других ограничениях).
	if ( master ) {
		a2 = anchor2 * master->GetWorldAxis();
		s2 = shaft2 * master->GetWorldAxis();
		d2 = axis2 * master->GetWorldAxis();
		c1.SubVec3(0) = -( invTimeStep * ERROR_REDUCTION ) * ( a2 + master->GetWorldOrigin() - ( a1 + body1->GetWorldOrigin() ) );
	}
	else {
		a2 = anchor2;
		s2 = shaft2;
		d2 = axis2;
		c1.SubVec3(0) = -( invTimeStep * ERROR_REDUCTION ) * ( a2 - ( a1 + body1->GetWorldOrigin() ) );
	}

	// [EN] J1 4x6: top 3 rows are the anchor constraint [I | -Skew(a1)], and the 4th row gets shaft1 components in the angular columns. Set() builds a 6x6 block matrix, then SetSize(4,6) keeps only the first 4 rows.
	// [RU] J1 4x6: верхние 3 строки — ограничение якоря [I | -Skew(a1)], 4-я строка получает компоненты shaft1 в угловых столбцах. Set() строит блочную матрицу 6x6, затем SetSize(4,6) оставляет только первые 4 строки.
	J1.Set(	mat3_identity,	-SkewSymmetric( a1 ),
				mat3_zero,		idMat3( s1[0], s1[1], s1[2],
										0.0f, 0.0f, 0.0f,
										0.0f, 0.0f, 0.0f ) );
	J1.SetSize( 4, 6 );

	// [EN] J2 (only when body2 exists): top 3 rows [-I | Skew(a2)], 4th row shaft2; otherwise J2 is zero 4x6 (opposite side is world/master).
	// [RU] J2 (только при наличии body2): верхние 3 строки [-I | Skew(a2)], 4-я строка shaft2; иначе J2 — нулевая 4x6 (противоположная сторона — мир/мастер).
	if ( body2 ) {
		J2.Set(	-mat3_identity,	SkewSymmetric( a2 ),
					mat3_zero,		idMat3( s2[0], s2[1], s2[2],
											0.0f, 0.0f, 0.0f,
											0.0f, 0.0f, 0.0f ) );
		J2.SetSize( 4, 6 );
	}
	else {
		J2.Zero( 4, 6 );
	}

	// [EN] Homokinetic alignment: v = s1 x s2. If the shafts are not parallel (v normalizes to non-zero), build orthonormal frames m1 for body1 (x=s1, y=v, z=v x s1) and m2 for body2 (x=-s2, y=v, z=v x (-s2)) and rotate d2 by m2^T * m1 so both perpendicular reference vectors are expressed in the same shaft frame. When v is zero the transform is skipped and d2 stays as-is.
	// [RU] Гомокинетическое выравнивание: v = s1 x s2. Если оси не параллельны (нормализация v не ноль), строятся ортонормированные базисы m1 для body1 (x=s1, y=v, z=v x s1) и m2 для body2 (x=-s2, y=v, z=v x (-s2)), и d2 поворачивается на m2^T * m1, чтобы оба перпендикулярных опорных вектора оказались в одной системе осей кардана. При v == 0 преобразование пропускается и d2 остаётся как есть.
	v = s1.Cross( s2 );
	if ( v.Normalize() != 0.0f ) {
		// [EN] m1, m2: temporary orthonormal frames of the two Cardan crosses used to align d2 with body1's shaft frame.
		// [RU] m1, m2: временные ортонормированные базисы двух крестовин кардана для приведения d2 в систему осей body1.
		idMat3 m1, m2;

		m1[0] = s1;
		m1[1] = v;
		m1[2] = v.Cross( m1[0] );

		m2[0] = -s2;
		m2[1] = v;
		m2[2] = v.Cross( m2[0] );

		d2 *= m2.Transpose() * m1;
	}

	// [EN] 4th row RHS: negative scaled dot product of the two perpendicular reference vectors; this is the homokinetic rotation error correction along the Cardan shaft.
	// [RU] Правая часть 4-й строки: отрицательное масштабированное скалярное произведение двух перпендикулярных опорных векторов; это поправка ошибки гомокинетического поворота вдоль оси кардана.
	c1[3] = -( invTimeStep * ERROR_REDUCTION ) * ( d1 * d2 );

	// [EN] Clamp all 4 rows (anchor xyz + cardan row) to +/-ERROR_REDUCTION_MAX.
	// [RU] Зажимаем все 4 строки (якорь xyz + строка кардана) в +/-ERROR_REDUCTION_MAX.
	c1.Clamp( -ERROR_REDUCTION_MAX, ERROR_REDUCTION_MAX );

	// [EN] Register the active limit (cone or pyramid, mutually exclusive) with the physics frame constraints for this frame.
	// [RU] Регистрируем активный лимит (конус или пирамида, взаимоисключающие) в frame-ограничениях физики на этот кадр.
	if ( coneLimit ) {
		coneLimit->Add( physics, invTimeStep );
	}
	else if ( pyramidLimit ) {
		pyramidLimit->Add( physics, invTimeStep );
	}
}

/*
====================
[EN] ApplyFriction: applies universal-joint friction when effective friction
     is positive. With af_useImpulseFriction or af_useJointImpulseFriction cvar
     on, damps relative angular velocity directly (same formula as the
     spherical joint: angular *= friction / sum(inverse mass), applied through
     inverse masses instead of inertia tensors — original behavior). Otherwise
     lazily creates a UniversalJointFriction helper fc, binds it to this joint
     and registers its 2 friction rows via fc->Add() for this frame.
[RU] ApplyFriction: применяет трение универсального шарнира, если эффективное
     трение положительно. При включённом cvar af_useImpulseFriction или
     af_useJointImpulseFriction напрямую гасит относительную угловую скорость (та
     же формула, что у сферического шарнира: angular *= friction / сумма(обратных
     масс), применяется через обратные массы, а не тензоры инерции — так в
     оригинале). Иначе лениво создаёт помощник UniversalJointFriction fc,
     привязывает его к шарниру и регистрирует его 2 строки трения через
     fc->Add() на этот кадр.

@param invTimeStep [EN] 1 / timeStep in 1/seconds, forwarded to fc->Add() (unused in impulse branch).
@param invTimeStep [RU] 1 / timeStep в 1/секунду, передаётся в fc->Add() (в импульсной ветке не используется).
====================
*/
/*
================
idAFConstraint_UniversalJoint::ApplyFriction
================
*/
void idAFConstraint_UniversalJoint::ApplyFriction( float invTimeStep ) {
	// [EN] angular: relative angular velocity (body1 minus body2, or body1 alone for world) damped in impulse mode.
	// [EN] invMass: sum of inverse masses of the two bodies (original formula uses inverse masses, not inertia).
	// [EN] currentFriction: effective friction from GetFriction(); <= 0 returns immediately.
	// [RU] angular: относительная угловая скорость (body1 минус body2, или только body1 для мира), гасимая в импульсном режиме.
	// [RU] invMass: сумма обратных масс двух тел (в формуле оригинала обратные массы, не инерции).
	// [RU] currentFriction: эффективное трение из GetFriction(); при <= 0 сразу выход.
	idVec3 angular;
	float invMass, currentFriction;

	currentFriction = GetFriction();

	if ( currentFriction <= 0.0f ) {
		return;
	}

	// [EN] Impulse-friction branch (same math as BallAndSocketJoint): subtract part of relative angular velocity from body1 and add it to body2 using their inverse masses. Note the original divides friction by invMass (sum of inverse masses) and uses that to scale angular velocity.
	// [RU] Ветка импульсного трения (та же математика, что в BallAndSocketJoint): вычитаем часть относительной угловой скорости из body1 и добавляем в body2 с использованием их обратных масс. В оригинале трение делится на invMass (сумму обратных масс) и так масштабирует угловую скорость.
	if ( af_useImpulseFriction.GetBool() || af_useJointImpulseFriction.GetBool() ) {

		angular = body1->GetAngularVelocity();
		invMass = body1->GetInverseMass();
		if ( body2 ) {
			angular -= body2->GetAngularVelocity();
			invMass += body2->GetInverseMass();
		}

		angular *= currentFriction / invMass;

		body1->SetAngularVelocity( body1->GetAngularVelocity() - angular * body1->GetInverseMass() );
		if ( body2 ) {
			body2->SetAngularVelocity( body2->GetAngularVelocity() + angular * body2->GetInverseMass() );
		}
	}
	// [EN] LCP-friction branch: lazily create the UniversalJointFriction helper once, call Setup(this) to copy bodies and remember the joint, then add its rows for this frame.
	// [RU] Ветка LCP-трения: лениво один раз создаём помощник UniversalJointFriction, вызываем Setup(this) для копирования тел и запоминания шарнира, затем добавляем его строки на этот кадр.
	else {
		if ( !fc ) {
			fc = new idAFConstraint_UniversalJointFriction;
			fc->Setup( this );
		}

		fc->Add( physics, invTimeStep );
	}
}

/*
====================
[EN] GetForce: calls the base implementation (J1^T*lm or J2^T*lm). Original
     FIXME: the limit reaction force is not added yet.
[RU] GetForce: вызывает базовую реализацию (J1^T*lm или J2^T*lm). FIXME
     оригинала: сила реакции лимита ещё не добавляется.

@param body [EN] Body whose reaction force is requested.
@param body [RU] Тело, для которого запрашивается сила реакции.
@param force [EN] Output 6-component spatial force.
@param force [RU] Выходная 6-компонентная пространственная сила.
====================
*/
/*
================
idAFConstraint_UniversalJoint::GetForce
================
*/
void idAFConstraint_UniversalJoint::GetForce( idAFBody *body, idVec6 &force ) {
	idAFConstraint::GetForce( body, force );
	// [EN] Original FIXME: limit force is not added here yet (cone/pyramid reaction is missing from GetForce output).
	// [RU] FIXME оригинала: сила лимита здесь ещё не добавляется (реакция конуса/пирамиды отсутствует в выводе GetForce).
	// FIXME: add limit force
}

/*
====================
[EN] Translate: when body2 is NULL, shifts the world-space anchor2 by the
     translation; then forwards the translation to the active cone/pyramid
     limit.
[RU] Translate: при body2 == NULL сдвигает мировой anchor2 на перенос; затем
     передаёт перенос активному лимиту-конусу/пирамиде.

@param translation [EN] World-space translation (Doom units).
@param translation [RU] Перенос в мировых координатах (юниты Doom).
====================
*/
/*
================
idAFConstraint_UniversalJoint::Translate
================
*/
void idAFConstraint_UniversalJoint::Translate( const idVec3 &translation ) {
	if ( !body2 ) {
		anchor2 += translation;
	}
	if ( coneLimit ) {
		coneLimit->Translate( translation );
	}
	else if ( pyramidLimit ) {
		pyramidLimit->Translate( translation );
	}
}

/*
====================
[EN] Rotate: when body2 is NULL, rotates the world-space anchor2, shaft2 and
     axis2 by the rotation (anchor2 *= rotation; shaft2/axis2 *= rotation's
     matrix), then forwards the rotation to the active cone/pyramid limit.
[RU] Rotate: при body2 == NULL поворачивает мировые anchor2, shaft2 и axis2 на
     поворот (anchor2 *= rotation; shaft2/axis2 *= матрица поворота), затем
     передаёт поворот активному лимиту-конусу/пирамиде.

@param rotation [EN] World-space rotation (idRotation, angle in degrees).
@param rotation [RU] Поворот в мировых координатах (idRotation, угол в градусах).
====================
*/
/*
================
idAFConstraint_UniversalJoint::Rotate
================
*/
void idAFConstraint_UniversalJoint::Rotate( const idRotation &rotation ) {
	if ( !body2 ) {
		anchor2 *= rotation;
		shaft2 *= rotation.ToMat3();
		axis2 *= rotation.ToMat3();
	}
	if ( coneLimit ) {
		coneLimit->Rotate( rotation );
	}
	else if ( pyramidLimit ) {
		pyramidLimit->Rotate( rotation );
	}
}

/*
====================
[EN] GetCenter: returns the world-space anchor point on body1: body1 origin +
     anchor1 rotated by body1's world axis.
[RU] GetCenter: возвращает мировую точку якоря на body1: начало body1 + anchor1,
     повёрнутый мировой осью body1.

@param center [EN] Output world-space anchor point.
@param center [RU] Выходная точка якоря в мировых координатах.
====================
*/
/*
================
idAFConstraint_UniversalJoint::GetCenter
================
*/
void idAFConstraint_UniversalJoint::GetCenter( idVec3 &center ) {
	center = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
}

/*
====================
[EN] DebugDraw: draws the universal joint geometry in the game render world:
     cyan arrow from the body1 anchor along shaft1 (length 5, arrowhead 1),
     blue arrow from the master/body2 anchor along shaft2 (length 5), and
     green lines along the perpendicular reference vectors d1 and d2 (length 5)
     after applying the same frame alignment (m2^T * m1) used in Evaluate().
     If af_showLimits is on, also draws active cone/pyramid limits.
[RU] DebugDraw: рисует геометрию универсального шарнира в игровом мире рендера:
     голубая стрелка от якоря body1 вдоль shaft1 (длина 5, размер наконечника
     1), синяя стрелка от якоря мастера/body2 вдоль shaft2 (длина 5) и зелёные
     линии вдоль перпендикулярных опорных векторов d1 и d2 (длина 5) после
     того же выравнивания (m2^T * m1), что в Evaluate(). При включённом
     af_showLimits также рисуются активные лимиты-конус/пирамида.
====================
*/
/*
================
idAFConstraint_UniversalJoint::DebugDraw
================
*/
void idAFConstraint_UniversalJoint::DebugDraw( void ) {
	// [EN] a1, a2: world-space anchor positions on body1 and master/body2 (not arms: already origin + rotated local anchor).
	// [EN] s1, s2: world-space Cardan shaft directions; d1, d2: world-space perpendicular reference vectors.
	// [EN] v: cross product of s1 and s2 used to align d2 with body1's frame; master: body2 or physics master (NULL = world).
	// [RU] a1, a2: мировые позиции якорей на body1 и мастере/body2 (не плечи: уже начало + повёрнутый локальный якорь).
	// [RU] s1, s2: мировые направления осей кардана; d1, d2: мировые перпендикулярные опорные векторы.
	// [RU] v: векторное произведение s1 и s2 для приведения d2 к системе body1; master: body2 или мастер физики (NULL = мир).
	idVec3 a1, a2, s1, s2, d1, d2, v;
	idAFBody *master;

	// [EN] With a master/body2 transform stored local anchors/shafts/axes by its world pose; otherwise use the raw world-space values.
	// [RU] При наличии мастера/body2 преобразуем локальные якоря/оси его мировой позой; иначе используем сырые мировые значения.
	master = body2 ? body2 : physics->GetMasterBody();

	a1 = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
	s1 = shaft1 * body1->GetWorldAxis();
	d1 = axis1 * body1->GetWorldAxis();

	if ( master ) {
        a2 = master->GetWorldOrigin() + anchor2 * master->GetWorldAxis();
		s2 = shaft2 * master->GetWorldAxis();
		d2 = axis2 * master->GetWorldAxis();
	}
	else {
        a2 = anchor2;
		s2 = shaft2;
		d2 = axis2;
	}

	// [EN] Same homokinetic frame alignment as in Evaluate(): if shafts are not parallel, rotate d2 by m2^T * m1 so the green d2 line is comparable to d1.
	// [RU] То же гомокинетическое выравнивание, что в Evaluate(): если оси не параллельны, поворачиваем d2 на m2^T * m1, чтобы зелёная линия d2 была сопоставима с d1.
	v = s1.Cross( s2 );
	if ( v.Normalize() != 0.0f ) {
		// [EN] m1, m2: temporary orthonormal shaft frames (body1 and body2) used to rotate d2 into body1's frame.
		// [RU] m1, m2: временные ортонормированные системы осей кардана (body1 и body2) для поворота d2 в систему body1.
		idMat3 m1, m2;

		m1[0] = s1;
		m1[1] = v;
		m1[2] = v.Cross( m1[0] );

		m2[0] = -s2;
		m2[1] = v;
		m2[2] = v.Cross( m2[0] );

		d2 *= m2.Transpose() * m1;
	}

	// [EN] Draw cyan shaft1 arrow, blue shaft2 arrow and green d1/d2 reference lines; length 5 world units. gameRenderWorld is the render-world debug drawer.
	// [RU] Рисуем голубую стрелку shaft1, синюю стрелку shaft2 и зелёные опорные линии d1/d2; длина 5 юнитов мира. gameRenderWorld — средство отладочной отрисовки мира рендера.
	gameRenderWorld->DebugArrow( colorCyan, a1, a1 + s1 * 5.0f, 1.0f );
	gameRenderWorld->DebugArrow( colorBlue, a2, a2 + s2 * 5.0f, 1.0f );
	gameRenderWorld->DebugLine( colorGreen, a1, a1 + d1 * 5.0f );
	gameRenderWorld->DebugLine( colorGreen, a2, a2 + d2 * 5.0f );

	// [EN] af_showLimits cvar controls whether angular limit debug shapes are drawn.
	// [RU] cvar af_showLimits управляет отрисовкой отладочных фигур угловых лимитов.
	if ( af_showLimits.GetBool() ) {
		if ( coneLimit ) {
			coneLimit->DebugDraw();
		}
		if ( pyramidLimit ) {
			pyramidLimit->DebugDraw();
		}
	}
}

/*
====================
[EN] Save: writes base constraint data, then anchor1, anchor2, shaft1, shaft2,
     axis1, axis2 and friction; saves existing cone/pyramid limits if their
     pointers are non-NULL. fc is not saved (recreated lazily).
[RU] Save: записывает базовые данные ограничения, затем anchor1, anchor2,
     shaft1, shaft2, axis1, axis2 и friction; сохраняет существующие лимиты-
     конус/пирамиду при ненулевых указателях. fc не сохраняется (пересоздаётся
     лениво).

@param saveFile [EN] Save-game writer.
@param saveFile [RU] Объект записи сохранения.
====================
*/
/*
================
idAFConstraint_UniversalJoint::Save
================
*/
void idAFConstraint_UniversalJoint::Save( idSaveGame *saveFile ) const {
	idAFConstraint::Save( saveFile );
	saveFile->WriteVec3( anchor1 );
	saveFile->WriteVec3( anchor2 );
	saveFile->WriteVec3( shaft1 );
	saveFile->WriteVec3( shaft2 );
	saveFile->WriteVec3( axis1 );
	saveFile->WriteVec3( axis2 );
	saveFile->WriteFloat( friction );
	if ( coneLimit ) {
		coneLimit->Save( saveFile );
	}
	if ( pyramidLimit ) {
		pyramidLimit->Save( saveFile );
	}
}

/*
====================
[EN] Restore: reads base data, anchors, shafts, axes and friction, then calls
     Restore() on cone/pyramid limits that already exist (same original caveat
     as the spherical joint: pointers must be non-NULL for limit data to be
     read).
[RU] Restore: читает базовые данные, якоря, оси и трение, затем вызывает
     Restore() у уже существующих лимитов-конуса/пирамиды (та же оговорка
     оригинала, что у сферического шарнира: указатели должны быть не NULL,
     чтобы данные лимита были прочитаны).

@param saveFile [EN] Save-game reader.
@param saveFile [RU] Объект чтения сохранения.
====================
*/
/*
================
idAFConstraint_UniversalJoint::Restore
================
*/
void idAFConstraint_UniversalJoint::Restore( idRestoreGame *saveFile ) {
	idAFConstraint::Restore( saveFile );
	saveFile->ReadVec3( anchor1 );
	saveFile->ReadVec3( anchor2 );
	saveFile->ReadVec3( shaft1 );
	saveFile->ReadVec3( shaft2 );
	saveFile->ReadVec3( axis1 );
	saveFile->ReadVec3( axis2 );
	saveFile->ReadFloat( friction );
	if ( coneLimit ) {
		coneLimit->Restore( saveFile );
	}
	if ( pyramidLimit ) {
		pyramidLimit->Restore( saveFile );
	}
}


/*
====================
[EN] idAFConstraint_UniversalJointFriction: helper constraint that adds 2
     angular friction rows for a universal joint (directions perpendicular to
     the joint's Cardan shaft1) when impulse-friction cvars are off. Like the
     spherical joint friction helper it is a non-primary frame constraint owned
     (lazily created) by the joint, and its bounds are +/- (joint effective
     friction * magnitude of the joint's LCP multiplier vector).
[RU] idAFConstraint_UniversalJointFriction: вспомогательное ограничение,
     добавляющее 2 строки углового трения для универсального шарнира
     (направления, перпендикулярные оси кардана shaft1) при выключенных
     импульсных cvar-ах трения. Как и помощник трения сферического шарнира, это
     непревичное frame-ограничение, принадлежащее шарниру (создаётся лениво), а
     его границы равны +/- (эффективное трение шарнира * длина вектора
     множителей LCP шарнира).
====================
*/
//===============================================================
//
//	idAFConstraint_UniversalJointFriction
//
//===============================================================

/*
====================
[EN] idAFConstraint_UniversalJointFriction: constructor. Sets type
     CONSTRAINT_FRICTION, name "universalJointFriction", allocates 2 rows,
     clears joint, sets allowPrimary = false and frameConstraint = true.
[RU] idAFConstraint_UniversalJointFriction: конструктор. Ставит type =
     CONSTRAINT_FRICTION, имя "universalJointFriction", выделяет 2 строки,
     обнуляет joint, включает allowPrimary = false и frameConstraint = true.
====================
*/
/*
================
idAFConstraint_UniversalJointFriction::idAFConstraint_UniversalJointFriction
================
*/
idAFConstraint_UniversalJointFriction::idAFConstraint_UniversalJointFriction( void ) {
	type = CONSTRAINT_FRICTION;
	name = "universalJointFriction";
	InitSize( 2 );
	joint = NULL;
	fl.allowPrimary = false;
	fl.frameConstraint = true;
}

/*
====================
[EN] Setup: remembers the universal joint this friction helper belongs to and
     copies its body1/body2 pointers (bodies are not owned by the helper).
[RU] Setup: запоминает универсальный шарнир, которому принадлежит помощник
     трения, и копирует его указатели body1/body2 (тела помощнику не
     принадлежат).

@param uj [EN] Universal joint to damp.
@param uj [RU] Универсальный шарнир, движение которого гасится.
====================
*/
/*
================
idAFConstraint_UniversalJointFriction::Setup
================
*/
void idAFConstraint_UniversalJointFriction::Setup( idAFConstraint_UniversalJoint *uj ) {
	this->joint = uj;
	body1 = uj->GetBody1();
	body2 = uj->GetBody2();
}

/*
====================
[EN] Evaluate: intentionally does nothing; friction rows are built in Add() and
     registered as a frame constraint when the joint's ApplyFriction() calls it.
[RU] Evaluate: намеренно ничего не делает; строки трения строятся в Add() и
     регистрируются как frame-ограничение, когда их вызывает ApplyFriction()
     шарнира.

@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
====================
*/
/*
================
idAFConstraint_UniversalJointFriction::Evaluate
================
*/
void idAFConstraint_UniversalJointFriction::Evaluate( float invTimeStep ) {
	// [EN] Original comment "do nothing": Evaluate is intentionally empty; work happens in Add().
	// [RU] Исходный комментарий «do nothing»: Evaluate намеренно пуст; работа выполняется в Add().
	// do nothing
}

/*
====================
[EN] ApplyFriction: intentionally does nothing; friction is applied as LCP
     rows added in Add().
[RU] ApplyFriction: намеренно ничего не делает; трение применяется как строки
     LCP, добавляемые в Add().

@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
====================
*/
/*
================
idAFConstraint_UniversalJointFriction::ApplyFriction
================
*/
void idAFConstraint_UniversalJointFriction::ApplyFriction( float invTimeStep ) {
	// [EN] Original comment "do nothing": ApplyFriction is intentionally empty for this helper.
	// [RU] Исходный комментарий «do nothing»: ApplyFriction намеренно пуст у этого помощника.
	// do nothing
}

/*
====================
[EN] Add: builds and registers 2 angular friction rows for the universal joint.
     Sets physics = phys; f = joint->GetFriction() *
     joint->GetMultiplier().Length(); if zero returns false. Bounds lo[0..1] =
     -f, hi[0..1] = +f. Gets the joint's shaft directions via GetShafts(s1, s2),
     converts shaft1 into world space with body1's world axis, and builds two
     unit vectors dir1, dir2 perpendicular to s1 (NormalVectors). J1 is 2x6:
     zero linear columns, angular columns = dir1 (row 0) and dir2 (row 1). If
     body2 exists, J2 is 2x6 with angular columns -dir1, -dir2 (opposite sign,
     unlike BallAndSocketJointFriction::Add). Registers the constraint as a
     frame constraint and returns true.
     Original-code note: s2 is fetched but never used (only shaft1's world
     orientation defines the friction plane); invTimeStep is unused.
[RU] Add: строит и регистрирует 2 строки углового трения для универсального
     шарнира. Задаёт physics = phys; f = joint->GetFriction() *
     joint->GetMultiplier().Length(); при нуле возвращает false. Границы
     lo[0..1] = -f, hi[0..1] = +f. Получает направления осей шарнира через
     GetShafts(s1, s2), переводит shaft1 в мировое пространство мировой осью
     body1 и строит два единичных вектора dir1, dir2, перпендикулярные s1
     (NormalVectors). J1 — 2x6: нулевые линейные столбцы, угловые столбцы =
     dir1 (строка 0) и dir2 (строка 1). При наличии body2 J2 — 2x6 с угловыми
     столбцами -dir1, -dir2 (противоположный знак, в отличие от
     BallAndSocketJointFriction::Add). Регистрирует ограничение как frame-
     ограничение и возвращает true.
     Замечание об оригинале: s2 запрашивается, но нигде не используется (плоскость
     трения задаёт только мировая ориентация shaft1); invTimeStep не используется.

@param phys [EN] Owning articulated-figure physics object.
@param phys [RU] Владеющий физический объект сочленённой фигуры.
@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused in the original row math).
@param invTimeStep [RU] 1 / timeStep в 1/секунду (в формулах оригинала не используется).
@return [EN] True if friction rows were registered; false if effective friction * multiplier length is zero.
@return [RU] Истина, если строки трения зарегистрированы; ложь, если произведение эффективного трения на длину множителей равно нулю.
====================
*/
/*
================
idAFConstraint_UniversalJointFriction::Add
================
*/
bool idAFConstraint_UniversalJointFriction::Add( idPhysics_AF *phys, float invTimeStep ) {
	// [EN] s1, s2: local shaft directions read from the joint (s1 in body1 space, s2 in body2 space); only s1 is converted to world and used, s2 is an unused original leftover.
	// [EN] dir1, dir2: two unit vectors perpendicular to world shaft1; they define the 2 angular friction directions.
	// [EN] f: friction bound = effective joint friction * length of the joint's Lagrange multiplier vector.
	// [RU] s1, s2: локальные направления осей из шарнира (s1 в пространстве body1, s2 в пространстве body2); в мир переводится и используется только s1, s2 — неиспользуемый остаток оригинала.
	// [RU] dir1, dir2: два единичных вектора, перпендикулярные мировому shaft1; задают 2 направления углового трения.
	// [RU] f: граница трения = эффективное трение шарнира * длина вектора множителей Лагранжа шарнира.
	idVec3 s1, s2, dir1, dir2;
	float f;

	physics = phys;

	f = joint->GetFriction() * joint->GetMultiplier().Length();
	if ( f == 0.0f ) {
		return false;
	}

	// [EN] Symmetric LCP bounds +/-f for the two friction rows (2 angular DOF perpendicular to shaft1).
	// [RU] Симметричные границы LCP +/-f для двух строк трения (2 угловые степени свободы, перпендикулярные shaft1).
	lo[0] = lo[1] = -f;
	hi[0] = hi[1] = f;

	// [EN] Read shaft1/shaft2 from the joint, rotate shaft1 into world space, then create two perpendicular friction directions dir1/dir2. s2 is not used after this call in the original.
	// [RU] Читаем shaft1/shaft2 из шарнира, поворачиваем shaft1 в мировое пространство, затем строим два перпендикулярных направления трения dir1/dir2. В оригинале s2 после этого вызова не используется.
	joint->GetShafts( s1, s2 );

	s1 *= body1->GetWorldAxis();
	s1.NormalVectors( dir1, dir2 );

	// [EN] J1 rows: zero linear parts; row 0 angular part = dir1, row 1 angular part = dir2 (body1).
	// [RU] Строки J1: нулевые линейные части; угловая часть строки 0 = dir1, строки 1 = dir2 (body1).
	J1.SetSize( 2, 6 );
	J1.SubVec6(0).SubVec3(0).Zero();
	J1.SubVec6(0).SubVec3(1) = dir1;
	J1.SubVec6(1).SubVec3(0).Zero();
	J1.SubVec6(1).SubVec3(1) = dir2;

	// [EN] J2 rows (only if body2 exists): zero linear parts, angular parts -dir1 and -dir2 (opposite of body1, correct relative-velocity sign unlike BallAndSocketJointFriction).
	// [RU] Строки J2 (только при наличии body2): нулевые линейные части, угловые части -dir1 и -dir2 (противоположны body1; правильный знак относительной скорости, в отличие от BallAndSocketJointFriction).
	if ( body2 ) {

		J2.SetSize( 2, 6 );
		J2.SubVec6(0).SubVec3(0).Zero();
		J2.SubVec6(0).SubVec3(1) = -dir1;
		J2.SubVec6(1).SubVec3(0).Zero();
		J2.SubVec6(1).SubVec3(1) = -dir2;
	}

	// [EN] Register as a frame constraint for this frame and store physics.
	// [RU] Регистрируем как frame-ограничение на этот кадр и сохраняем physics.
	physics->AddFrameConstraint( this );

	return true;
}

/*
====================
[EN] Translate: empty no-op; rows are rebuilt in world space each frame from
     the joint's current friction and shaft orientation.
[RU] Translate: пустая функция; строки пересобираются в мировом пространстве
     каждый кадр из текущего трения и ориентации оси шарнира.

@param translation [EN] World-space translation (ignored).
@param translation [RU] Перенос в мировых координатах (игнорируется).
====================
*/
/*
================
idAFConstraint_UniversalJointFriction::Translate
================
*/
void idAFConstraint_UniversalJointFriction::Translate( const idVec3 &translation ) {
}

/*
====================
[EN] Rotate: empty no-op; friction rows are rebuilt in world space each frame.
[RU] Rotate: пустая функция; строки трения пересобираются в мировом
     пространстве каждый кадр.

@param rotation [EN] World-space rotation (ignored).
@param rotation [RU] Поворот в мировых координатах (игнорируется).
====================
*/

/*
================
idAFConstraint_UniversalJointFriction::Rotate
================
*/
void idAFConstraint_UniversalJointFriction::Rotate( const idRotation &rotation ) {
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_CylindricalJoint.
	     A cylindrical joint is a 2-DOF joint: body1 may slide along one axis
	     and rotate about that same axis relative to body2 (like a piston on a
	     shaft). In the original Doom 3 code this joint is declared but NOT
	     implemented: every method is only "assert( 0 ); // FIXME: implement".
	     Glossary used throughout this part of the file:
	     - AF (articulated figure): a set of rigid bodies (idAFBody) connected
	       by constraints and simulated together by idPhysics_AF (ragdolls,
	       animated machinery, vehicles).
	     - body1 / body2: the two constrained bodies; body2 == NULL means the
	       constraint is anchored to the world (or to the AF's master body).
	     - master: idAFBody the whole AF is attached to (kinematic carrier); if
	       body2 is NULL, physics->GetMasterBody() is used as the second side.
	     - constraints are solved as an LCP (linear complementarity problem):
	       each frame Evaluate() fills the Jacobian rows J1 / J2 (6 columns:
	       3 linear + 3 angular) and the right-hand side c1 / c2, bounds lo / hi
	       and epsilon e; the solver returns Lagrange multipliers lm, which
	       become impulses/forces applied to the bodies.
	     - invTimeStep is 1 / dt (inverse of the physics step in seconds), used
	       to turn position/angle errors into target velocities.
	[RU] Обзор раздела: idAFConstraint_CylindricalJoint.
	     Цилиндрический шарнир — сочленение с 2 степенями свободы: body1 может
	     скользить вдоль одной оси и вращаться вокруг неё же относительно body2
	     (как поршень на валу). В оригинальном коде Doom 3 сочленение объявлено,
	     но НЕ реализовано: каждый метод состоит только из
	     "assert( 0 ); // FIXME: implement".
	     Термины, используемые в этой части файла:
	     - AF (articulated figure, «сочленённая фигура»): набор твёрдых тел
	       (idAFBody), связанных ограничениями и симулируемых вместе через
	       idPhysics_AF (рэгдоллы, анимированные механизмы, транспорт).
	     - body1 / body2: два тела, связанные ограничением; body2 == NULL
	       означает привязку к миру (или к мастер-телу AF).
	     - master («мастер»): тело idAFBody, к которому прикреплена вся AF
	       (кинематический носитель); если body2 == NULL, вторым «концом»
	       ограничения считается physics->GetMasterBody().
	     - ограничения решаются как LCP (задача линейной дополнительности):
	       каждый кадр Evaluate() заполняет строки матриц Якоби J1 / J2
	       (6 столбцов: 3 линейных + 3 угловых), правые части c1 / c2, границы
	       lo / hi и эпсилон e; решатель возвращает множители Лагранжа lm,
	       которые превращаются в импульсы/силы, приложенные к телам.
	     - invTimeStep — это 1 / dt (обратная величина шага физики в секундах),
	       нужна, чтобы переводить ошибку позиции/угла в целевую скорость.
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_CylindricalJoint
//
//===============================================================

/*
================
idAFConstraint_CylindricalJoint::idAFConstraint_CylindricalJoint
================
*/
/*
	====================
	[EN] idAFConstraint_CylindricalJoint: constructor. According to the header
	     this should set up a cylindrical joint (2 degrees of freedom: slide
	     along and rotate about one axis). In the original code the constructor
	     is not implemented and simply hits assert( 0 ) in debug builds, so the
	     joint cannot be created at all.
	     @param name [EN] Constraint name used for debugging and error messages.
	                 [RU] Имя ограничения для отладки и сообщений об ошибках.
	     @param body1 [EN] First constrained body (idAFBody); stored nowhere in
	                  the stub because the function aborts.
	                  [RU] Первое ограничиваемое тело (idAFBody); в заглушке
	                  никуда не сохраняется, так как функция прерывается.
	     @param body2 [EN] Second constrained body, or NULL for world/master.
	                  [RU] Второе ограничиваемое тело или NULL для мира/мастера.
	[RU] idAFConstraint_CylindricalJoint: конструктор. По замыслу (см. заголовок)
	     должен настраивать цилиндрический шарнир (2 степени свободы: скольжение
	     вдоль оси и вращение вокруг неё). В оригинале конструктор не реализован
	     и просто срабатывает assert( 0 ) в отладочной сборке, поэтому создать
	     такой шарнир невозможно.
	====================
*/
idAFConstraint_CylindricalJoint::idAFConstraint_CylindricalJoint( const idStr &name, idAFBody *body1, idAFBody *body2 ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_CylindricalJoint::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_CylindricalJoint::Evaluate: should compute the joint
	     constraint rows for the LCP solver. Original code: unimplemented stub
	     (assert( 0 )).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s.
	                        [RU] Обратный шаг физики 1/dt в 1/с.
	[RU] idAFConstraint_CylindricalJoint::Evaluate: должен вычислять строки
	     ограничений шарнира для LCP-решателя. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_CylindricalJoint::Evaluate( float invTimeStep ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_CylindricalJoint::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_CylindricalJoint::ApplyFriction: should add joint
	     friction rows. Original code: unimplemented stub (assert( 0 )).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s.
	                        [RU] Обратный шаг физики 1/dt в 1/с.
	[RU] idAFConstraint_CylindricalJoint::ApplyFriction: должен добавлять строки
	     трения шарнира. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_CylindricalJoint::ApplyFriction( float invTimeStep ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_CylindricalJoint::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_CylindricalJoint::Translate: should move the world-side
	     geometry of the joint when the whole AF is translated. Original code:
	     unimplemented stub (assert( 0 )).
	     @param translation [EN] World-space translation vector in world units.
	                        [RU] Вектор переноса в мировых координатах (мировые
	                        единицы).
	[RU] idAFConstraint_CylindricalJoint::Translate: должен сдвигать мировую
	     часть шарнира при переносе всей AF. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_CylindricalJoint::Translate( const idVec3 &translation ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_CylindricalJoint::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_CylindricalJoint::Rotate: should rotate the world-side
	     geometry of the joint when the whole AF is rotated. Original code:
	     unimplemented stub (assert( 0 )).
	     @param rotation [EN] World-space rotation (idRotation, angle in degrees).
	                     [RU] Поворот в мировых координатах (idRotation, угол в
	                     градусах).
	[RU] idAFConstraint_CylindricalJoint::Rotate: должен поворачивать мировую
	     часть шарнира при повороте всей AF. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_CylindricalJoint::Rotate( const idRotation &rotation ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_CylindricalJoint::DebugDraw
================
*/
/*
	====================
	[EN] idAFConstraint_CylindricalJoint::DebugDraw: should draw the joint in
	     the game render world for debugging. Original code: unimplemented stub
	     (assert( 0 )).
	[RU] idAFConstraint_CylindricalJoint::DebugDraw: должен рисовать шарнир в
	     отладочном рендер-мире игры. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_CylindricalJoint::DebugDraw( void ) {
	assert( 0 );	// FIXME: implement
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_Hinge.
	     A hinge (revolute / pin joint) is a 1-DOF constraint: it holds body1's
	     anchor point on body2's anchor point and aligns the two hinge axes,
	     leaving only rotation about the hinge axis free. It needs 5 constraint
	     rows (3 for position, 2 for axis alignment). Main fields:
	     anchor1/anchor2 — hinge point in body1 / body2 local space (anchor2 is
	     in world space when body2 == NULL); axis1/axis2 — hinge axis in body1 /
	     body2 local space (axis2 in world space when body2 == NULL);
	     initialAxis — reference relative orientation at construction time;
	     friction — joint friction coefficient; coneLimit — optional angular
	     limit (idAFConstraint_ConeLimit); steering — optional motor that drives
	     the hinge to a target angle (idAFConstraint_HingeSteering);
	     fc — optional LCP friction helper (idAFConstraint_HingeFriction).
	     coneLimit and steering are mutually exclusive: Evaluate() activates only
	     one of them per frame.
	[RU] Обзор раздела: idAFConstraint_Hinge.
	     Шарнир (вращательное сочленение, «петля») — ограничение с 1 степенью
	     свободы: оно совмещает якорную точку body1 с якорной точкой body2 и
	     совмещает оси шарнира, оставляя свободным только вращение вокруг оси.
	     Нужно 5 строк ограничений (3 на позицию, 2 на совмещение осей). Поля:
	     anchor1/anchor2 — точка шарнира в локальных координатах body1 / body2
	     (anchor2 в мировых координатах, если body2 == NULL); axis1/axis2 — ось
	     шарнира в локальных координатах body1 / body2 (axis2 в мировых, если
	     body2 == NULL); initialAxis — исходная взаимная ориентация на момент
	     создания; friction — коэффициент трения шарнира; coneLimit —
	     необязательный угловой предел (idAFConstraint_ConeLimit); steering —
	     необязательный мотор, ведущий шарнир к заданному углу
	     (idAFConstraint_HingeSteering); fc — необязательный помощник трения для
	     LCP (idAFConstraint_HingeFriction). coneLimit и steering взаимоисключающи:
	     Evaluate() включает за кадр только один из них.
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_Hinge
//
//===============================================================

/*
================
idAFConstraint_Hinge::idAFConstraint_Hinge
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge: constructor. Creates an unconfigured hinge:
	     - type = CONSTRAINT_HINGE and InitSize(5) (5 constraint rows: 3 position
	       rows + 2 orientation rows; rotation about the hinge axis stays free);
	     - coneLimit, steering, fc are NULL (sub-constraints are allocated lazily
	       by SetLimit(), SetSteerAngle() and ApplyFriction());
	     - friction = 0.0f until SetFriction() is called;
	     - fl.allowPrimary = true (can be part of the primary constraint set) and
	       fl.noCollision = true (body1/body2 linked by this hinge never collide);
	     - initialAxis = body1 world axis relative to body2 world axis (or just
	       body1 world axis if body2 == NULL); this is the reference orientation
	       used later by GetAngle() to measure the hinge angle.
	     The actual anchor and axis are NOT set here; SetAnchor() and SetAxis()
	     must be called afterwards.
	     @param name [EN] Constraint name (for debugging / saves).
	                 [RU] Имя ограничения (для отладки / сохранений).
	     @param body1 [EN] First constrained body (must be non-NULL; asserted).
	                  [RU] Первое тело (не NULL; проверяется assert).
	     @param body2 [EN] Second body, or NULL to attach the hinge to the world
	                  (or to the AF master body at simulation time).
	                  [RU] Второе тело или NULL, чтобы привязать шарнир к миру
	                  (либо к мастер-телу AF во время симуляции).
	[RU] idAFConstraint_Hinge: конструктор. Создаёт ненастроенный шарнир:
	     type = CONSTRAINT_HINGE и InitSize(5) (5 строк ограничений: 3 на позицию
	     + 2 на ориентацию; вращение вокруг оси шарнира остаётся свободным);
	     coneLimit, steering, fc равны NULL (под-ограничения создаются лениво в
	     SetLimit(), SetSteerAngle() и ApplyFriction()); friction = 0.0f до вызова
	     SetFriction(); fl.allowPrimary = true (может быть основным ограничением)
	     и fl.noCollision = true (тела body1 и body2, связанные шарниром, не
	     сталкиваются друг с другом); initialAxis — мировые оси body1
	     относительно мировых осей body2 (или просто мировые оси body1, если
	     body2 == NULL); это исходная ориентация для измерения угла в
	     GetAngle(). Сами якорь и ось здесь НЕ задаются; после конструктора нужно
	     вызвать SetAnchor() и SetAxis().
	====================
*/
idAFConstraint_Hinge::idAFConstraint_Hinge( const idStr &name, idAFBody *body1, idAFBody *body2 ) {
	assert( body1 );
	type = CONSTRAINT_HINGE;
	this->name = name;
	this->body1 = body1;
	this->body2 = body2;
	InitSize( 5 );
	coneLimit = NULL;
	steering = NULL;
	friction = 0.0f;
	fc = NULL;
	fl.allowPrimary = true;
	fl.noCollision = true;
	// [EN] Remember the reference relative orientation at creation time; GetAngle() compares the current relative orientation against it to get the rotation about the hinge axis.
	// [RU] Запоминаем исходную взаимную ориентацию при создании; GetAngle() сравнивает с ней текущую взаимную ориентацию, получая поворот вокруг оси шарнира.
	initialAxis = body1->GetWorldAxis();
	if ( body2 ) {
		initialAxis *= body2->GetWorldAxis().Transpose();
	}
}

/*
================
idAFConstraint_Hinge::~idAFConstraint_Hinge
================
*/
/*
	====================
	[EN] ~idAFConstraint_Hinge: destructor. Deletes the optional helper
	     constraints owned by this hinge: the cone limit (if SetLimit created
	     one), the LCP friction helper fc (if ApplyFriction created one) and the
	     steering motor (if SetSteerAngle created one). Other constraints are
	     NOT owned and not freed here.
	[RU] ~idAFConstraint_Hinge: деструктор. Удаляет необязательные вспомогательные
	     ограничения, принадлежащие шарниру: конусный предел (если его создал
	     SetLimit), помощник трения fc (если его создал ApplyFriction) и мотор
	     руления steering (если его создал SetSteerAngle). Остальные ограничения
	     шарниру не принадлежат и здесь не освобождаются.
	====================
*/
idAFConstraint_Hinge::~idAFConstraint_Hinge( void ) {
	if ( coneLimit ) {
		delete coneLimit;
	}
	if ( fc ) {
		delete fc;
	}
	if ( steering ) {
		delete steering;
	}
}

/*
================
idAFConstraint_Hinge::SetAnchor
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::SetAnchor: sets the hinge pivot point from a
	     world-space position. Converts it into body1-local space (anchor1) and,
	     if body2 exists, into body2-local space (anchor2). Without body2 the
	     anchor is kept directly in world space (anchor2 = worldPosition) and
	     follows world Translate()/Rotate() calls. If a cone limit exists, its
	     anchor is updated too so the limit stays centred on the hinge.
	     @param worldPosition [EN] Hinge pivot in world coordinates (world units).
	                          [RU] Точка шарнира в мировых координатах (мировые
	                          единицы).
	[RU] idAFConstraint_Hinge::SetAnchor: задаёт точку вращения шарнира по её
	     мировому положению. Переводит её в локальные координаты body1
	     (anchor1) и, если есть body2, в локальные координаты body2 (anchor2).
	     Без body2 якорь хранится прямо в мировых координатах и обновляется при
	     вызовах Translate()/Rotate() для мира. Если есть конусный предел, его
	     якорь тоже обновляется, чтобы предел оставался привязан к шарниру.
	====================
*/
void idAFConstraint_Hinge::SetAnchor( const idVec3 &worldPosition ) {
	// [EN] Existing note: express the world position relative to the centre of mass of body1, in body1's local axes (world - origin, rotated by transposed world axis).
	// [RU] Пояснение к существующей заметке: переводим мировую точку в систему координат body1 относительно центра масс (мировая точка минус origin, умноженная на транспонированную мировую ось).
	// get anchor relative to center of mass of body1
	anchor1 = ( worldPosition - body1->GetWorldOrigin() ) * body1->GetWorldAxis().Transpose();
	if ( body2 ) {
		// [EN] Existing note: same conversion for body2 (its own origin and transposed world axis).
		// [RU] Пояснение к существующей заметке: то же преобразование для body2 (его собственный origin и транспонированная мировая ось).
		// get anchor relative to center of mass of body2
		anchor2 = ( worldPosition - body2->GetWorldOrigin() ) * body2->GetWorldAxis().Transpose();
	}
	else {
		// [EN] No body2: the second anchor is the world, so keep the world-space point as-is.
		// [RU] Нет body2: второй стороной является мир, поэтому храним мировую точку как есть.
		anchor2 = worldPosition;
	}

	// [EN] A cone limit has its own anchor copy; move it with the hinge so limit and hinge stay coincident.
	// [RU] У конусного предела своя копия якоря; сдвигаем её вместе с шарниром, чтобы предел и шарнир оставались совмещёнными.
	if ( coneLimit ) {
		coneLimit->SetAnchor( anchor2 );
	}
}

/*
================
idAFConstraint_Hinge::GetAnchor
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::GetAnchor: returns the current hinge pivot in
	     world coordinates. With body2 it transforms the stored body2-local
	     anchor by body2's current world pose; without body2 anchor2 already is
	     a world-space point and is returned unchanged.
	     @return [EN] Hinge pivot position in world space (world units).
	             [RU] Положение точки вращения шарнира в мировых координатах.
	[RU] idAFConstraint_Hinge::GetAnchor: возвращает текущую точку вращения
	     шарнира в мировых координатах. При наличии body2 переводит хранимый
	     локальный якорь body2 через текущее мировое положение body2; без body2
	     anchor2 уже является мировой точкой и возвращается как есть.
	====================
*/
idVec3 idAFConstraint_Hinge::GetAnchor( void ) const {
	if ( body2 ) {
		return body2->GetWorldOrigin() + body2->GetWorldAxis() * anchor2;
	}
	return anchor2;
}

/*
================
idAFConstraint_Hinge::SetAxis
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::SetAxis: sets the hinge rotation axis from a
	     world-space direction. The direction is normalized first, then stored
	     as axis1 in body1-local space and (if body2 exists) as axis2 in
	     body2-local space; without body2 axis2 holds the world direction.
	     Only the direction matters (the length of the passed vector is ignored).
	     @param axis [EN] Hinge axis direction in world space (need not be unit
	                length; it is normalized internally).
	                [RU] Направление оси шарнира в мировых координатах (не обязано
	                быть единичным; нормализуется внутри).
	[RU] idAFConstraint_Hinge::SetAxis: задаёт ось вращения шарнира мировым
	     направлением. Направление сначала нормализуется, затем сохраняется как
	     axis1 в локальных координатах body1 и (если есть body2) как axis2 в
	     локальных координатах body2; без body2 axis2 хранит мировое
	     направление. Важно только направление, длина переданного вектора
	     игнорируется.
	====================
*/
void idAFConstraint_Hinge::SetAxis( const idVec3 &axis ) {
	// [EN] normAxis: temporary normalized copy of the world-space axis direction.
	// [RU] normAxis: временная нормализованная копия направления оси в мировом пространстве.
	idVec3 normAxis;

	normAxis = axis;
	normAxis.Normalize();

	// [EN] Existing note: convert the normalized world axis into body1-local coordinates (multiply by transposed body1 world axis).
	// [RU] Пояснение к существующей заметке: переводим нормализованную мировую ось в локальные координаты body1 (умножение на транспонированную мировую ось body1).
	// get axis relative to body1
	axis1 = normAxis * body1->GetWorldAxis().Transpose();
	if ( body2 ) {
		// [EN] Existing note: convert the normalized world axis into body2-local coordinates.
		// [RU] Пояснение к существующей заметке: переводим нормализованную мировую ось в локальные координаты body2.
		// get axis relative to body2
		axis2 = normAxis * body2->GetWorldAxis().Transpose();
	}
	else {
		axis2 = normAxis;
	}
}

/*
================
idAFConstraint_Hinge::GetAxis
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::GetAxis: returns the hinge axis direction in
	     world space (transforms axis2 by body2's current world axis; without
	     body2 axis2 is already the world-space direction). Note: the two-argument
	     overload GetAxis( idVec3 &a1, idVec3 &a2 ) defined in the header returns
	     the local axes axis1/axis2 instead.
	     @return [EN] Unit hinge axis direction in world space.
	             [RU] Единичное направление оси шарнира в мировых координатах.
	[RU] idAFConstraint_Hinge::GetAxis: возвращает направление оси шарнира в
	     мировых координатах (переводит axis2 текущей мировой осью body2; без
	     body2 axis2 уже является мировым направлением). Примечание: перегрузка
	     GetAxis( idVec3 &a1, idVec3 &a2 ) из заголовка возвращает локальные оси
	     axis1/axis2.
	====================
*/
idVec3 idAFConstraint_Hinge::GetAxis( void ) const {
	if ( body2 ) {
		return axis2 * body2->GetWorldAxis();
	}
	return axis2;
}

/*
================
idAFConstraint_Hinge::SetNoLimit
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::SetNoLimit: removes the angular cone limit, if
	     any, and frees its memory. Original behavior: a steering motor created
	     earlier by SetSteerAngle() is NOT touched here and stays active, so
	     SetNoLimit() only disables a cone limit; and because Evaluate() checks
	     steering before coneLimit, a steering motor takes precedence anyway.
	[RU] idAFConstraint_Hinge::SetNoLimit: убирает угловой конусный предел (если
	     он был) и освобождает его память. Так в оригинале: созданный ранее
	     SetSteerAngle() мотор руления steering здесь не затрагивается и остаётся
	     активным, то есть SetNoLimit() отключает только конусный предел; к тому
	     же Evaluate() проверяет steering раньше coneLimit, поэтому мотор руления
	     в любом случае имеет приоритет.
	====================
*/
void idAFConstraint_Hinge::SetNoLimit( void ) {
	if ( coneLimit ) {
		delete coneLimit;
		coneLimit = NULL;
	}
}

/*
================
idAFConstraint_Hinge::SetLimit
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::SetLimit: enables an angular limit on the hinge,
	     implemented as a cone limit (idAFConstraint_ConeLimit): an axis fixed on
	     body1 (body1Axis) must stay inside a cone attached to body2 (or the
	     world) whose apex is the hinge anchor and whose axis is 'axis'. The cone
	     limit is created lazily and is owned by the hinge (deleted in the
	     destructor / SetNoLimit / SetSteerAngle). Note that steering is not
	     deleted here, but Evaluate() checks steering first, so an existing
	     steering motor takes precedence over this cone limit.
	     @param axis [EN] Cone axis direction (where the cone points to). With
	                body2 it is given in world space and converted to body2-local
	                space; without body2 it is stored directly as a world
	                direction.
	                [RU] Направление оси конуса (куда смотрит конус). При наличии
	                body2 задаётся в мировых координатах и переводится в
	                локальные координаты body2; без body2 хранится прямо как
	                мировое направление.
	     @param angle [EN] Full cone opening angle in degrees. ConeLimit uses
	                 cos(angle / 2) as the limit threshold, so the body1 axis may
	                 deviate from the cone axis by up to angle / 2 degrees.
	                 [RU] Полный угол раствора конуса в градусах. ConeLimit
	                 использует cos(angle / 2) как порог, то есть ось body1 может
	                 отклоняться от оси конуса не более чем на angle / 2 градусов.
	     @param body1Axis [EN] Axis fixed in body1 (given in world space) that
	                     must stay inside the cone; converted to body1-local
	                     coordinates.
	                     [RU] Ось, закреплённая на body1 (задаётся в мировых
	                     координатах), которая должна оставаться внутри конуса;
	                     переводится в локальные координаты body1.
	[RU] idAFConstraint_Hinge::SetLimit: включает угловой предел шарнира в виде
	     конусного предела (idAFConstraint_ConeLimit): ось body1Axis, закреплённая
	     на body1, должна оставаться внутри конуса, привязанного к body2 (или
	     миру), с вершиной в точке шарнира и осью 'axis'. Предел создаётся лениво и
	     принадлежит шарниру (удаляется в деструкторе / SetNoLimit /
	     SetSteerAngle). Здесь steering не удаляется, но Evaluate() проверяет
	     steering раньше, поэтому уже существующий мотор руления имеет приоритет
	     над этим конусным пределом.
	====================
*/
void idAFConstraint_Hinge::SetLimit( const idVec3 &axis, const float angle, const idVec3 &body1Axis ) {
	if ( !coneLimit ) {
		coneLimit = new idAFConstraint_ConeLimit;
		coneLimit->SetPhysics( physics );
	}
	if ( body2 ) {
		coneLimit->Setup( body1, body2, anchor2, axis * body2->GetWorldAxis().Transpose(), angle, body1Axis * body1->GetWorldAxis().Transpose() );
	}
	else {
		coneLimit->Setup( body1, body2, anchor2, axis, angle, body1Axis * body1->GetWorldAxis().Transpose() );
	}
}

/*
================
idAFConstraint_Hinge::SetLimitEpsilon
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::SetLimitEpsilon: forwards a new LCP epsilon to the
	     cone limit. Does nothing if no cone limit exists. The epsilon is the
	     small regularization value added to the LCP diagonal for that constraint.
	     @param e [EN] LCP epsilon (dimensionless, small positive value such as
	             LIMIT_LCP_EPSILON).
	             [RU] Эпсилон LCP (безразмерная малая положительная величина,
	             например LIMIT_LCP_EPSILON).
	[RU] idAFConstraint_Hinge::SetLimitEpsilon: передаёт новый эпсилон LCP
	     конусному пределу. Ничего не делает, если предела нет. Эпсилон — малая
	     регуляризующая добавка к диагонали LCP для этого ограничения.
	====================
*/
void idAFConstraint_Hinge::SetLimitEpsilon( const float e ) {
	if ( coneLimit ) {
		coneLimit->SetEpsilon( e );
	}
}

/*
================
idAFConstraint_Hinge::GetFriction
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::GetFriction: returns the effective hinge friction.
	     If the cvar af_forceFriction is positive it overrides everything and is
	     returned directly (useful for tuning friction in-game). Otherwise it is
	     the hinge's own friction coefficient (set via SetFriction) multiplied by
	     the articulated figure's joint friction scale (physics->GetJointFrictionScale(),
	     which accounts for dent scales and the af_jointFrictionScale cvar).
	     Note: physics is dereferenced without a NULL check; call only after the
	     constraint has been added to an idPhysics_AF.
	     @return [EN] Effective friction coefficient (dimensionless, >= 0;
	             may be 0 meaning frictionless).
	             [RU] Эффективный коэффициент трения (безразмерный, >= 0; может
	             быть 0 — без трения).
	[RU] idAFConstraint_Hinge::GetFriction: возвращает эффективное трение
	     шарнира. Если cvar af_forceFriction положителен, он переопределяет всё
	     и возвращается напрямую (удобно для настройки трения в игре). Иначе это
	     собственный коэффициент трения шарнира (задаётся SetFriction), умноженный
	     на масштаб трения сочленений фигуры (physics->GetJointFrictionScale(),
	     учитывающий dent-масштабы и cvar af_jointFrictionScale).
	     Примечание: physics разыменовывается без проверки на NULL; вызывать
	     только после добавления ограничения в idPhysics_AF.
	====================
*/
float idAFConstraint_Hinge::GetFriction( void ) const {
	if ( af_forceFriction.GetFloat() > 0.0f ) {
		return af_forceFriction.GetFloat();
	}
	return friction * physics->GetJointFrictionScale();
}

/*
================
idAFConstraint_Hinge::GetAngle
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::GetAngle: returns the signed rotation angle of
	     body1 relative to body2 about the hinge axis, in degrees. It builds the
	     relative rotation matrix between the current orientations and the
	     reference initialAxis stored by the constructor, converts it to an
	     axis-angle rotation (idRotation, angle in degrees), takes the angle and
	     chooses its sign by comparing the rotation axis with the stored hinge
	     axis axis1.
	     Note: the original code dereferences body2 without checking for NULL, so
	     this function must only be used on a hinge that has a body2 (calling it
	     on a world-attached hinge would crash).
	     @return [EN] Signed hinge angle in degrees.
	             [RU] Знаковый угол шарнира в градусах.
	[RU] idAFConstraint_Hinge::GetAngle: возвращает знаковый угол поворота body1
	     относительно body2 вокруг оси шарнира в градусах. Строит матрицу
	     относительного поворота между текущими ориентациями и исходной
	     initialAxis из конструктора, переводит её в поворот ось-угол (idRotation,
	     угол в градусах), берёт угол и выбирает знак сравнением оси поворота с
	     сохранённой осью шарнира axis1.
	     Примечание: в оригинале body2 разыменовывается без проверки на NULL,
	     поэтому функция годится только для шарнира с body2 (вызов для шарнира,
	     привязанного к миру, приведёт к падению).
	====================
*/
float idAFConstraint_Hinge::GetAngle( void ) const {
	// [EN] axis: relative rotation matrix (current relative pose combined with the inverse initial pose); rotation: its axis-angle form (angle in degrees); angle: unsigned angle magnitude extracted from the rotation.
	// [RU] axis: матрица относительного поворота (текущая взаимная ориентация с учётом обратной исходной); rotation: её представление ось-угол (угол в градусах); angle: выделенная величина угла без знака.
	idMat3 axis;
	idRotation rotation;
	float angle;

	// [EN] Relative rotation of body1 versus body2 compared to the reference orientation: A1 * A2^T * initialAxis^T. If body1 rotates by +q around the hinge axis relative to body2, this matrix describes exactly that rotation.
	// [RU] Относительный поворот body1 относительно body2 по сравнению с исходной ориентацией: A1 * A2^T * initialAxis^T. Если body1 повернулся на +q вокруг оси шарнира относительно body2, эта матрица описывает именно такой поворот.
	axis = body1->GetWorldAxis() * body2->GetWorldAxis().Transpose() * initialAxis.Transpose();
	rotation = axis.ToRotation();
	angle = rotation.GetAngle();
	// [EN] Axis-angle extraction loses the sign; restore it: if the found rotation axis points opposite to the stored body1 hinge axis (axis1), negate the angle.
	// [RU] Представление ось-угол теряет знак; восстанавливаем его: если найденная ось поворота направлена противоположно сохранённой оси шарнира в теле body1 (axis1), меняем знак угла.
	if ( rotation.GetVec() * axis1 < 0.0f ) {
		return -angle;
	}
	return angle;
}

/*
================
idAFConstraint_Hinge::SetSteerAngle
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::SetSteerAngle: turns the hinge into a driven
	     (steered) joint by setting a target angle in degrees. Deleting any cone
	     limit first means setting a steering angle removes the angular limit
	     (steering and cone limit are mutually exclusive in Evaluate()). The
	     steering helper (idAFConstraint_HingeSteering) is allocated lazily, set
	     up against this hinge, and driven towards 'degrees'. Called by the game
	     (e.g. for wheels / hinged machinery controlled by script or AI).
	     @param degrees [EN] Desired hinge angle relative to the initial
	                    orientation, in degrees (see GetAngle()).
	                    [RU] Желаемый угол шарнира относительно исходной
	                    ориентации в градусах (см. GetAngle()).
	[RU] idAFConstraint_Hinge::SetSteerAngle: превращает шарнир в ведомое
	     сочленение, задавая целевой угол в градусах. Сначала удаляется конусный
	     предел: установка угла руления убирает угловой предел (steering и
	     coneLimit взаимоисключающи в Evaluate()). Помощник
	     idAFConstraint_HingeSteering создаётся лениво, настраивается на этот
	     шарнир и ведёт его к углу 'degrees'. Вызывается из игры (например, для
	     колёс или шарнирных механизмов под управлением скрипта/ИИ).
	====================
*/
void idAFConstraint_Hinge::SetSteerAngle( const float degrees ) {
	// [EN] Steering replaces the cone limit: free the limit so only one angular constraint remains active.
	// [RU] Руление заменяет конусный предел: освобождаем предел, чтобы активным осталось только одно угловое ограничение.
	if ( coneLimit ) {
		delete coneLimit;
		coneLimit = NULL;
	}
	if ( !steering ) {
		steering = new idAFConstraint_HingeSteering();
		steering->Setup( this );
	}
	steering->SetSteerAngle( degrees );
}

/*
================
idAFConstraint_Hinge::SetSteerSpeed
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::SetSteerSpeed: sets the maximum steering rate
	     (limit on how fast the hinge may turn toward steerAngle). Does nothing
	     if no steering motor exists yet (call SetSteerAngle first to create it).
	     @param speed [EN] Maximum steering speed in degrees per second; 0 means
	               unlimited (the steering helper only clamps when speed != 0).
	               [RU] Максимальная скорость руления в градусах в секунду; 0
	               означает отсутствие ограничения (помощник руления ограничивает
	               только при speed != 0).
	[RU] idAFConstraint_Hinge::SetSteerSpeed: задаёт максимальную скорость
	     руления (ограничение на то, как быстро шарнир поворачивается к
	     steerAngle). Ничего не делает, если мотор руления ещё не создан (сначала
	     вызовите SetSteerAngle). Скорость 0 означает отсутствие ограничения.
	====================
*/
void idAFConstraint_Hinge::SetSteerSpeed( const float speed ) {
	if ( steering ) {
		steering->SetSteerSpeed( speed );
	}
}

/*
================
idAFConstraint_Hinge::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::Evaluate: builds the 5 hinge constraint rows for
	     the current physics step. Master side is body2, or physics->GetMasterBody()
	     when body2 == NULL; if neither exists the second side is the static world.
	     Rows 0..2 (position): keep body1's anchor coincident with the master's
	     anchor — J1 rows are [I, -skew(a1)] and J2 rows [-I, skew(a2)].
	     Rows 3..4 (orientation): keep the body1 hinge axis aligned with the
	     master hinge axis — the cross product of the two axes is projected onto
	     two basis vectors vecX, vecY perpendicular to the axis (the component
	     of rotation about the hinge axis is ignored, which is the free DOF).
	     c1 holds the error-correction right-hand side: position error and angular
	     misalignment multiplied by -(invTimeStep * ERROR_REDUCTION), then clamped
	     to +/- ERROR_REDUCTION_MAX. Finally steering or the cone limit is asked
	     to Add() its own extra frame constraint for this step (steering has
	     priority).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s; converts
	                        position/angle errors into target velocities.
	                        [RU] Обратный шаг физики 1/dt в 1/с; переводит ошибки
	                        позиции/угла в целевые скорости.
	[RU] idAFConstraint_Hinge::Evaluate: строит 5 строк ограничений шарнира на
	     текущий шаг физики. Вторая сторона — body2, либо physics->GetMasterBody()
	     при body2 == NULL; если нет ни того, ни другого, вторая сторона —
	     статичный мир. Строки 0..2 (позиция): совмещают якорь body1 с якорем
	     мастера — строки J1 [I, -skew(a1)], J2 [-I, skew(a2)]. Строки 3..4
	     (ориентация): совмещают ось шарнира body1 с осью мастера — векторное
	     произведение осей проецируется на два базисных вектора vecX, vecY,
	     перпендикулярных оси (составляющая поворота вокруг оси шарнира
	     игнорируется — это и есть свободная степень свободы). В c1 записывается
	     правая часть коррекции ошибки: ошибка позиции и угловое рассогласование,
	     умноженные на -(invTimeStep * ERROR_REDUCTION) и ограниченные
	     +/- ERROR_REDUCTION_MAX. В конце steering или конусный предел добавляет
	     своё дополнительное frame-ограничение на этот шаг (приоритет у steering).
	====================
*/
void idAFConstraint_Hinge::Evaluate( float invTimeStep ) {
	// [EN] Locals: a1, a2 — anchor points in body1 / master local space; x1, x2 — hinge axis in body1 / master local space; cross — cross product x1 x x2 (angular misalignment); vecX, vecY — two unit basis vectors perpendicular to the hinge axis; master — body used as the second (fixed/kinematic) side (body2 or AF master, NULL means world).
	// [RU] Локальные переменные: a1, a2 — якоря в локальном пространстве body1 / мастера; x1, x2 — ось шарнира в локальном пространстве body1 / мастера; cross — векторное произведение x1 x x2 (угловое рассогласование); vecX, vecY — два единичных базисных вектора, перпендикулярных оси шарнира; master — тело, используемое как вторая (неподвижная/кинематическая) сторона (body2 или мастер AF, NULL означает мир).
	idVec3 a1, a2;
	idVec3 x1, x2, cross;
	idVec3 vecX, vecY;
	idAFBody *master;

	// [EN] Choose the second side: explicit body2 wins, otherwise the AF's master body; if both are NULL the constraint acts against the static world.
	// [RU] Выбираем вторую сторону: явный body2 имеет приоритет, иначе берётся мастер-тело AF; если оба NULL, ограничение работает против статичного мира.
	master = body2 ? body2 : physics->GetMasterBody();

	// [EN] Existing notes: x1 is the hinge axis in body1's local space; OrthogonalBasis() builds two unit vectors vecX, vecY perpendicular to x1.
	// [RU] Пояснение к существующим заметкам: x1 — ось шарнира в локальном пространстве body1; OrthogonalBasis() строит два единичных вектора vecX, vecY, перпендикулярных x1.
	x1 = axis1 * body1->GetWorldAxis();		// axis in body1 space
	x1.OrthogonalBasis( vecX, vecY );				// basis for axis in body1 space

	// [EN] Existing note: a1 is the hinge anchor in body1's local space (remember * with a world axis transforms a local vector to world space in Doom 3).
	// [RU] Пояснение к существующей заметке: a1 — якорь шарнира в локальном пространстве body1 (напомним: умножение на мировую ось переводит локальный вектор в мировое пространство в Doom 3).
	a1 = anchor1 * body1->GetWorldAxis();	// anchor in body1 space

	if ( master ) {
		// [EN] Existing note: a2 and x2 are the anchor and hinge axis expressed in the master body's local space.
		// [RU] Пояснение к существующей заметке: a2 и x2 — якорь и ось шарнира в локальном пространстве мастер-тела.
		a2 = anchor2 * master->GetWorldAxis();	// anchor in master space
		x2 = axis2 * master->GetWorldAxis();
		// [EN] Position error rows 0..2: target velocity that closes the gap between master anchor (a2 + master origin) and body1 anchor (a1 + body1 origin); factor -(invTimeStep * ERROR_REDUCTION) with ERROR_REDUCTION = 0.5 damps the correction over the step.
		// [RU] Строки позиционной ошибки 0..2: целевая скорость, закрывающая разрыв между якорем мастера (a2 + origin мастера) и якорем body1 (a1 + origin body1); множитель -(invTimeStep * ERROR_REDUCTION) при ERROR_REDUCTION = 0.5 задаёт демпфирование коррекции за шаг.
		c1.SubVec3(0) = -( invTimeStep * ERROR_REDUCTION ) * ( a2 + master->GetWorldOrigin() - ( a1 + body1->GetWorldOrigin() ) );
	}
	else {
		a2 = anchor2;
		x2 = axis2;
		// [EN] Same position error when the second side is the static world: a2 is already a world-space point and the target is fixed.
		// [RU] Та же позиционная ошибка, когда вторая сторона — статичный мир: a2 уже мировая точка и цель неподвижна.
		c1.SubVec3(0) = -( invTimeStep * ERROR_REDUCTION ) * ( a2 - ( a1 + body1->GetWorldOrigin() ) );
	}

	// [EN] J1 layout (5x6): rows 0..2 fix the anchor position (translation identity, rotation coupling -skew(a1) because the anchor is offset from the centre of mass); rows 3..4 constrain axis alignment and only touch angular velocity (same vecX/vecY in both rotation columns, translation columns zero). The 3x3 angular block has a zero third row, which is cut off by SetSize(5, 6).
	// [RU] Структура J1 (5x6): строки 0..2 фиксируют положение якоря (единичный блок по поступательной скорости, связь с вращением -skew(a1), так как якорь смещён от центра масс); строки 3..4 отвечают за совмещение осей и воздействуют только на угловую скорость (vecX/vecY в обоих столбцах вращения, поступательные столбцы нулевые). У углового блока 3x3 третья строка нулевая и отсекается SetSize(5, 6).
	J1.Set(	mat3_identity,	-SkewSymmetric( a1 ),
				mat3_zero,		idMat3(	vecX[0], vecX[1], vecX[2],
										vecY[0], vecY[1], vecY[2],
										0.0f, 0.0f, 0.0f ) );
	J1.SetSize( 5, 6 );

	// [EN] When body2 exists its Jacobian gets opposite signs (-identity, +skew(a2), -vecX / -vecY): equal and opposite impulses are applied to body2 so the constraint conserves momentum. Without body2 J2 is all zeros (reaction goes into the world/master).
	// [RU] Если body2 есть, его матрица Якоби получает противоположные знаки (-identity, +skew(a2), -vecX / -vecY): к body2 прикладываются равные и противоположные импульсы, поэтому ограничение сохраняет импульс. Без body2 J2 полностью нулевая (реакция уходит в мир/мастера).
	if ( body2 ) {
		J2.Set(	-mat3_identity,	SkewSymmetric( a2 ),
					mat3_zero,		idMat3(	-vecX[0], -vecX[1], -vecX[2],
											-vecY[0], -vecY[1], -vecY[2],
											0.0f, 0.0f, 0.0f ) );
		J2.SetSize( 5, 6 );
	}
	else {
		J2.Zero( 5, 6 );
	}

	// [EN] Angular error: cross = x1 x x2; for small angles its projections on vecX and vecY are the two components of misalignment between the hinge axes. The component along the hinge axis is intentionally not constrained (free rotation).
	// [RU] Угловая ошибка: cross = x1 x x2; при малых углах его проекции на vecX и vecY — две составляющие рассогласования осей шарнира. Составляющая вдоль оси шарнира намеренно не ограничивается (свободное вращение).
	cross = x1.Cross( x2 );

	// [EN] Rows 3 and 4 right-hand side: the same error-reduction factor applied to the two components of the angular misalignment.
	// [RU] Правая часть строк 3 и 4: тот же коэффициент коррекции ошибки, применённый к двум составляющим углового рассогласования.
	c1[3] = -( invTimeStep * ERROR_REDUCTION ) * ( cross * vecX );
	c1[4] = -( invTimeStep * ERROR_REDUCTION ) * ( cross * vecY );

	// [EN] Clamp the error-correction right-hand side to +/- ERROR_REDUCTION_MAX (256) so the constraint cannot demand an enormous velocity after teleports or deep penetration. (c1 mixes linear and angular rows in one clamp; original behavior.)
	// [RU] Ограничиваем правую часть коррекции ошибки диапазоном +/- ERROR_REDUCTION_MAX (256), чтобы ограничение не требовало огромной скорости после телепортации или глубокого проникновения. (c1 объединяет линейные и угловые строки под одним ограничением; так в оригинале.)
	c1.Clamp( -ERROR_REDUCTION_MAX, ERROR_REDUCTION_MAX );

	// [EN] Add the optional angular sub-constraint as a frame constraint for this step: steering has priority over the cone limit (else-if), so both are never added together.
	// [RU] Добавляем необязательное угловое под-ограничение как frame-ограничение на этот шаг: steering имеет приоритет над конусным пределом (else-if), поэтому вместе они никогда не добавляются.
	if ( steering ) {
		steering->Add( physics, invTimeStep );
	}
	else if ( coneLimit ) {
		coneLimit->Add( physics, invTimeStep );
	}
}

/*
================
idAFConstraint_Hinge::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::ApplyFriction: applies joint friction to oppose
	     relative rotation of the hinge. First asks GetFriction() (cvar override
	     af_forceFriction, otherwise hinge friction * AF joint friction scale);
	     returns immediately if effective friction <= 0.
	     Two modes depending on cvars:
	     - impulse friction (af_useImpulseFriction or af_useJointImpulseFriction):
	       directly damps the relative angular velocity of body1/body2 by a
	       fraction proportional to the friction coefficient. Fast hack; note it
	       scales the whole angular velocity vector, not only the hinge axis.
	     - LCP friction (default): lazily creates the helper constraint
	       idAFConstraint_HingeFriction (owned by this hinge, deleted in dtor) and
	       calls its Add() to insert a friction row bounded by hinge reaction.
	     Called once per physics step by idPhysics_AF after Evaluate().
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s.
	                        [RU] Обратный шаг физики 1/dt в 1/с.
	[RU] idAFConstraint_Hinge::ApplyFriction: применяет трение шарнира, противодействуя
	     относительному вращению. Сначала берёт GetFriction() (переопределение
	     cvar af_forceFriction, иначе трение шарнира * масштаб трения сочленений
	     AF); если эффективное трение <= 0, сразу выходит.
	     Два режима в зависимости от cvar:
	     - импульсное трение (af_useImpulseFriction или af_useJointImpulseFriction):
	       напрямую гасит относительную угловую скорость body1/body2 на долю,
	       пропорциональную коэффициенту трения. Быстрый хак; масштабируется весь
	       вектор угловой скорости, а не только составляющая вдоль оси шарнира.
	     - LCP-трение (по умолчанию): лениво создаёт помощник
	       idAFConstraint_HingeFriction (принадлежит шарниру, удаляется в
	       деструкторе) и вызывает его Add(), добавляя строку трения, ограниченную
	       реакцией шарнира.
	     Вызывается раз в шаг физики из idPhysics_AF после Evaluate().
	====================
*/
void idAFConstraint_Hinge::ApplyFriction( float invTimeStep ) {
	// [EN] Locals: angular — relative angular velocity (or the correction impulse); invMass — sum of inverse masses of body1 and body2 (used as the distribution denominator); currentFriction — effective friction coefficient from GetFriction().
	// [RU] Локальные переменные: angular — относительная угловая скорость (или поправка импульса); invMass — сумма обратных масс body1 и body2 (знаменатель распределения); currentFriction — эффективный коэффициент трения из GetFriction().
	idVec3 angular;
	float invMass, currentFriction;

	currentFriction = GetFriction();

	if ( currentFriction <= 0.0f ) {
		return;
	}

	// [EN] Impulse-friction mode: a simple velocity-level hack controlled by cvar af_useImpulseFriction or af_useJointImpulseFriction; otherwise the LCP friction constraint (fc) is used below.
	// [RU] Режим импульсного трения: простой хак на уровне скоростей под управлением cvar af_useImpulseFriction или af_useJointImpulseFriction; иначе ниже используется LCP-ограничение трения (fc).
	if ( af_useImpulseFriction.GetBool() || af_useJointImpulseFriction.GetBool() ) {

		// [EN] Relative angular velocity of body1 with respect to body2 (or just body1's angular velocity against the world); invMass starts as body1's inverse mass and adds body2's inverse mass if present.
		// [RU] Относительная угловая скорость body1 относительно body2 (или просто угловая скорость body1 против мира); invMass начинается с обратной массы body1 и при наличии body2 прибавляет его обратную массу.
		angular = body1->GetAngularVelocity();
		invMass = body1->GetInverseMass();
		if ( body2 ) {
			angular -= body2->GetAngularVelocity();
			invMass += body2->GetInverseMass();
		}

		// [EN] Multiply relative angular velocity by friction/invMass, then subtract it weighted by body1's inverse mass and add it weighted by body2's inverse mass: a fraction currentFriction of the relative spin is removed while conserving angular momentum. Original quirk: the whole angular velocity vector is scaled, so this also damps rotation components that the hinge would otherwise leave free; if invMass is 0 (both bodies immovable) this divides by zero.
		// [RU] Умножаем относительную угловую скорость на friction/invMass, затем вычитаем её с весом обратной массы body1 и прибавляем с весом обратной массы body2: убирается доля currentFriction относительного вращения с сохранением момента импульса. Особенность оригинала: масштабируется весь вектор угловой скорости, поэтому гасятся и те составляющие, которые шарнир должен оставлять свободными; при invMass == 0 (оба тела неподвижны) здесь деление на ноль.
		angular *= currentFriction / invMass;

		body1->SetAngularVelocity( body1->GetAngularVelocity() - angular * body1->GetInverseMass() );
		if ( body2 ) {
			body2->SetAngularVelocity( body2->GetAngularVelocity() + angular * body2->GetInverseMass() );
		}
	}
	// [EN] Default LCP friction path: lazily allocate the helper constraint once, then every frame Add() it as a frame constraint with symmetric bounds proportional to the hinge multiplier (see HingeFriction::Add).
	// [RU] Обычный путь LCP-трения: один раз лениво создаём помощник, затем каждый кадр добавляем его через Add() как frame-ограничение с симметричными границами, пропорциональными множителю шарнира (см. HingeFriction::Add).
	else {
		if ( !fc ) {
			fc = new idAFConstraint_HingeFriction;
			fc->Setup( this );
		}

		fc->Add( physics, invTimeStep );
	}
}

/*
================
idAFConstraint_Hinge::GetForce
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::GetForce: reports the constraint force/torque
	     acting on 'body' (3 force + 3 torque components in idVec6) by delegating
	     to the base class idAFConstraint::GetForce (which multiplies the stored
	     Jacobian row transposed by the Lagrange multipliers lm). Original FIXME:
	     the reaction force produced by the cone limit is not added to the result.
	     @param body [EN] Body of interest (body1 or body2); any other body gives
	                  a zero vector in the base implementation.
	                  [RU] Тело, для которого нужна сила (body1 или body2); для
	                  любого другого тела базовый метод вернёт нулевой вектор.
	     @param force [EN] Output 6-component spatial force (linear force in xyz,
	                  torque in the last 3 components); overwritten by this call.
	                  [RU] Выходная 6-компонентная пространственная сила
	                  (линейная сила в xyz, момент в последних 3 компонентах);
	                  перезаписывается вызовом.
	[RU] idAFConstraint_Hinge::GetForce: сообщает силу/момент ограничения,
	     действующие на тело 'body' (3 компоненты силы + 3 момента в idVec6),
	     через базовый idAFConstraint::GetForce (он умножает транспонированную
	     матрицу Якоби на множители Лагранжа lm). Оригинальный FIXME: сила
	     реакции от конусного предела в результат не добавляется.
	====================
*/
void idAFConstraint_Hinge::GetForce( idAFBody *body, idVec6 &force ) {
	idAFConstraint::GetForce( body, force );
	// [EN] Existing FIXME note: the reaction force of the optional cone limit is not included in the reported force.
	// [RU] Пояснение к существующей заметке FIXME: сила реакции необязательного конусного предела не включается в возвращаемую силу.
	// FIXME: add limit force
}

/*
================
idAFConstraint_Hinge::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::Translate: moves the world-side part of the
	     hinge when the whole articulated figure is translated (e.g. teleport).
	     If body2 is NULL the stored world anchor anchor2 is shifted; local
	     anchor1/axis1/axis2 of body1/body2 stay unchanged because bodies move
	     themselves. A cone limit, if present, is translated too.
	     @param translation [EN] World-space translation vector (world units).
	                        [RU] Вектор переноса в мировых координатах (мировые
	                        единицы).
	[RU] idAFConstraint_Hinge::Translate: сдвигает мировую часть шарнира при
	     переносе всей сочленённой фигуры (например, телепорте). Если body2 ==
	     NULL, сдвигается хранимый мировой якорь anchor2; локальные
	     anchor1/axis1/axis2 тел не меняются, так как тела перемещаются сами.
	     Конусный предел, если есть, тоже переносится.
	====================
*/
void idAFConstraint_Hinge::Translate( const idVec3 &translation ) {
	// [EN] Without body2 anchor2 is a world-space point, so it must follow a world translation; with body2 anchor2 is body2-local and moves automatically with body2.
	// [RU] Без body2 anchor2 — мировая точка, поэтому она должна следовать за переносом мира; при наличии body2 anchor2 локальна для body2 и движется вместе с ним автоматически.
	if ( !body2 ) {
		anchor2 += translation;
	}
	// [EN] Keep the cone limit aligned: ConeLimit::Translate only changes its anchor when the limit itself is attached to the world (its body2 is NULL).
	// [RU] Сохраняем согласованность конусного предела: ConeLimit::Translate меняет его якорь только тогда, когда сам предел привязан к миру (его body2 == NULL).
	if ( coneLimit ) {
		coneLimit->Translate( translation );
	}
}

/*
================
idAFConstraint_Hinge::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::Rotate: rotates the world-side part of the hinge
	     when the whole articulated figure is rotated. If body2 is NULL the world
	     anchor anchor2 is rotated about the world origin and the world axis
	     direction axis2 is rotated by the rotation matrix; a cone limit, if
	     present, is rotated as well. Steering needs no update here because it
	     stores no world-space anchor or axis (all in hinge-local/body spaces).
	     @param rotation [EN] World-space rotation (idRotation, angle in degrees).
	                     [RU] Поворот в мировых координатах (idRotation, угол в
	                     градусах).
	[RU] idAFConstraint_Hinge::Rotate: поворачивает мировую часть шарнира при
	     повороте всей сочленённой фигуры. Если body2 == NULL, мировой якорь
	     anchor2 поворачивается вокруг начала мировых координат, а мировое
	     направление оси axis2 — матрицей поворота; конусный предел, если есть,
	     тоже поворачивается. Мотор руления обновлять не нужно: он не хранит
	     мировых якорей и осей (всё в локальных пространствах шарнира/тел).
	====================
*/
void idAFConstraint_Hinge::Rotate( const idRotation &rotation ) {
	// [EN] Without body2, rotate the stored world-space anchor around the world origin and rotate the world-space hinge axis direction.
	// [RU] Без body2 поворачиваем хранимый мировой якорь вокруг начала координат и поворачиваем мировое направление оси шарнира.
	if ( !body2 ) {
		anchor2 *= rotation;
		axis2 *= rotation.ToMat3();
	}
	// [EN] Let the cone limit update its world-space anchor/axis (it ignores this call when attached to body2).
	// [RU] Передаём поворот конусному пределу для обновления его мировых якоря/оси (при привязке к body2 он игнорирует вызов).
	if ( coneLimit ) {
		coneLimit->Rotate( rotation );
	}
}

/*
================
idAFConstraint_Hinge::GetCenter
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::GetCenter: returns the world-space position of
	     the hinge point on body1 (body1 origin + anchor1 transformed by body1's
	     world axis). Used as a reference point (debug camera, dragging, etc.).
	     @param center [EN] Output hinge pivot position in world coordinates
	                   (world units).
	                   [RU] Выходная точка вращения шарнира в мировых
	                   координатах (мировые единицы).
	[RU] idAFConstraint_Hinge::GetCenter: возвращает мировое положение точки
	     шарнира на body1 (origin body1 + anchor1, повёрнутый мировой осью
	     body1). Используется как опорная точка (камера, перетаскивание и т.п.).
	====================
*/
void idAFConstraint_Hinge::GetCenter( idVec3 &center ) {
	center = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
}

/*
================
idAFConstraint_Hinge::DebugDraw
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::DebugDraw: draws the hinge into the game
	     render world when physics debugging is enabled (cheat af_showConstraints
	     and similar; actual drawing goes through gameRenderWorld->Debug*).
	     Blue arrow along the hinge axis (+/-4 units around the anchor) and two
	     blue lines along the perpendicular basis vectors (+/-2 units) form a
	     little cross marking the pivot. If cvar af_showLimits is set and a cone
	     limit exists, the limit is debug-drawn too.
	[RU] idAFConstraint_Hinge::DebugDraw: рисует шарнир в отладочном рендер-мире
	     игры (при отладке физики). Синяя стрелка вдоль оси шарнира (+/-4
	     единицы вокруг якоря) и две синие линии по перпендикулярным базисным
	     векторам (+/-2 единицы) образуют крест, отмечающий точку вращения. Если
	     включён cvar af_showLimits и есть конусный предел, он тоже рисуется.
	====================
*/
void idAFConstraint_Hinge::DebugDraw( void ) {
	// [EN] Locals: vecX, vecY — perpendicular basis vectors of the hinge axis; a1 — hinge anchor in world space (initialized on the next line); x1 — hinge axis direction in world space.
	// [RU] Локальные переменные: vecX, vecY — перпендикулярные базисные векторы оси шарнира; a1 — якорь шарнира в мировом пространстве (инициализируется на следующей строке); x1 — направление оси шарнира в мировом пространстве.
	idVec3 vecX, vecY;
	idVec3 a1 = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
	idVec3 x1 = axis1 * body1->GetWorldAxis();
	x1.OrthogonalBasis( vecX, vecY );

	// [EN] Draw a blue arrow along the axis (+/-4 world units) and two crossing lines (+/-2 units) along the perpendicular basis; DebugArrow's last argument is the arrowhead size.
	// [RU] Рисуем синюю стрелку вдоль оси (+/-4 мировые единицы) и две пересекающиеся линии (+/-2 единицы) по перпендикулярному базису; последний аргумент DebugArrow — размер наконечника.
	gameRenderWorld->DebugArrow( colorBlue, a1 - 4.0f * x1, a1 + 4.0f * x1, 1 );
	gameRenderWorld->DebugLine( colorBlue, a1 - 2.0f * vecX, a1 + 2.0f * vecX );
	gameRenderWorld->DebugLine( colorBlue, a1 - 2.0f * vecY, a1 + 2.0f * vecY );

	// [EN] Cone limits are only drawn when the cvar af_showLimits is enabled (optional visual debugging of angular limits).
	// [RU] Конусные пределы рисуются только при включённом cvar af_showLimits (необязательная визуальная отладка угловых пределов).
	if ( af_showLimits.GetBool() ) {
		if ( coneLimit ) {
			coneLimit->DebugDraw();
		}
	}
}

/*
================
idAFConstraint_Hinge::Save
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::Save: serializes the hinge state into a savegame.
	     Writes the base constraint (type), then anchor1, anchor2, axis1, axis2,
	     initialAxis and friction. Each optional sub-constraint is saved as a
	     boolean presence flag followed by its own Save() data: coneLimit,
	     steering, fc. The reading order must match Restore() exactly.
	     @param saveFile [EN] Savegame writer provided by the save system.
	                     [RU] Объект записи сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_Hinge::Save: сохраняет состояние шарнира в файл сохранения.
	     Пишет базовое ограничение (тип), затем anchor1, anchor2, axis1, axis2,
	     initialAxis и friction. Каждое необязательное под-ограничение пишется
	     как булев флаг наличия и собственные данные Save(): coneLimit, steering,
	     fc. Порядок чтения в Restore() должен точно совпадать.
	====================
*/
void idAFConstraint_Hinge::Save( idSaveGame *saveFile ) const {
	idAFConstraint::Save( saveFile );
	saveFile->WriteVec3( anchor1 );
	saveFile->WriteVec3( anchor2 );
	saveFile->WriteVec3( axis1 );
	saveFile->WriteVec3( axis2 );
	saveFile->WriteMat3( initialAxis );
	saveFile->WriteFloat( friction );
	// [EN] Serialization pattern for optional children: write a bool "exists" flag first; if true, write the child's own state. Restore() reads the same flag and data.
	// [RU] Шаблон сериализации необязательных дочерних объектов: сначала пишется булев флаг «есть», при true — состояние дочернего объекта. Restore() читает тот же флаг и данные.
	if ( coneLimit ) {
		saveFile->WriteBool( true );
		coneLimit->Save( saveFile );
	} else {
		saveFile->WriteBool( false );
	}
	if ( steering ) {
		saveFile->WriteBool( true );
		steering->Save( saveFile );
	} else {
		saveFile->WriteBool( false );
	}
	if ( fc ) {
		saveFile->WriteBool( true );
		fc->Save( saveFile );
	} else {
		saveFile->WriteBool( false );
	}
}

/*
================
idAFConstraint_Hinge::Restore
================
*/
/*
	====================
	[EN] idAFConstraint_Hinge::Restore: restores the hinge state from a
	     savegame, in the exact order used by Save() (base constraint, anchor1,
	     anchor2, axis1, axis2, initialAxis, friction, then optional coneLimit,
	     steering, fc). For each optional child it reads a boolean; when true it
	     allocates the child if missing, re-attaches it (SetPhysics / Setup) and
	     calls its Restore(). Original quirk: when the saved boolean is false an
	     already existing child is left allocated and in place (it is not deleted).
	     @param saveFile [EN] Savegame reader provided by the save system.
	                     [RU] Объект чтения сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_Hinge::Restore: восстанавливает состояние шарнира из
	     сохранения в точном порядке Save() (базовое ограничение, anchor1,
	     anchor2, axis1, axis2, initialAxis, friction, затем необязательные
	     coneLimit, steering, fc). Для каждого необязательного объекта читается
	     булев флаг; при true объект создаётся при отсутствии, заново привязывается
	     (SetPhysics / Setup) и вызывается его Restore(). Особенность оригинала:
	     при false уже существующий объект не удаляется и остаётся на месте.
	====================
*/
void idAFConstraint_Hinge::Restore( idRestoreGame *saveFile ) {
	// [EN] b: temporary boolean reused for the three optional-child presence flags (coneLimit, steering, fc).
	// [RU] b: временный булев флаг для трёх признаков наличия необязательных объектов (coneLimit, steering, fc).
	bool b;
	idAFConstraint::Restore( saveFile );
	saveFile->ReadVec3( anchor1 );
	saveFile->ReadVec3( anchor2 );
	saveFile->ReadVec3( axis1 );
	saveFile->ReadVec3( axis2 );
	saveFile->ReadMat3( initialAxis );
	saveFile->ReadFloat( friction );

	// [EN] First flag: cone limit. If saved as present, allocate it when needed, give it the physics pointer (required before Setup/Add) and restore its own fields. If absent, an existing coneLimit is (in the original code) NOT deleted.
	// [RU] Первый флаг: конусный предел. Если сохранён как присутствующий — создаём при необходимости, задаём указатель physics (нужен до Setup/Add) и восстанавливаем поля. Если отсутствует, существующий coneLimit в оригинале НЕ удаляется.
	saveFile->ReadBool( b );
	if ( b ) {
		if ( !coneLimit ) {
			coneLimit = new idAFConstraint_ConeLimit;
		}
		coneLimit->SetPhysics( physics );
		coneLimit->Restore( saveFile );
	}
	// [EN] Second flag: steering motor. If present, allocate if missing, call Setup(this) to relink hinge/body1/body2, then restore steerAngle/steerSpeed/epsilon.
	// [RU] Второй флаг: мотор руления. Если присутствует — создаём при отсутствии, вызываем Setup(this) для перепривязки hinge/body1/body2, затем восстанавливаем steerAngle/steerSpeed/epsilon.
	saveFile->ReadBool( b );
	if ( b ) {
		if ( !steering ) {
			steering = new idAFConstraint_HingeSteering;
		}
		steering->Setup( this );
		steering->Restore( saveFile );
	}
	// [EN] Third flag: LCP hinge friction helper fc. If present, allocate if missing, call Setup(this) to relink the hinge and restore its state (the base class fields are restored by fc->Restore).
	// [RU] Третий флаг: помощник LCP-трения fc. Если присутствует — создаём при отсутствии, вызываем Setup(this) для перепривязки к шарниру и восстанавливаем состояние (базовые поля восстанавливаются в fc->Restore).
	saveFile->ReadBool( b );
	if ( b ) {
		if ( !fc ) {
			fc = new idAFConstraint_HingeFriction;
		}
		fc->Setup( this );
		fc->Restore( saveFile );
	}
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_HingeFriction.
	     Helper constraint that implements LCP-based hinge friction (used when
	     the impulse-friction cvars are off). It is created lazily by
	     idAFConstraint_Hinge::ApplyFriction, owned by that hinge and re-added as
	     a "frame constraint" every physics step via Add(). It has one row that
	     opposes relative angular velocity about the hinge axis; its symmetric
	     bounds [-f, +f] are proportional to the magnitude of the hinge's
	     Lagrange multipliers (a Coulomb-like approximation: friction grows with
	     the joint reaction impulse). Its own Evaluate()/ApplyFriction() are
	     no-ops because the row is fully built in Add().
	[RU] Обзор раздела: idAFConstraint_HingeFriction.
	     Вспомогательное ограничение, реализующее LCP-трение шарнира
	     (используется, когда cvar импульсного трения выключены). Создаётся
	     лениво в idAFConstraint_Hinge::ApplyFriction, принадлежит этому шарниру и
	     каждый шаг физики заново добавляется через Add() как «frame constraint».
	     У него одна строка, противодействующая относительной угловой скорости
	     вокруг оси шарнира; симметричные границы [-f, +f] пропорциональны
	     величине множителей Лагранжа шарнира (кулоновское приближение: трение
	     растёт с импульсом реакции шарнира). Собственные Evaluate() и
	     ApplyFriction() пусты, так как строка целиком строится в Add().
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_HingeFriction
//
//===============================================================

/*
================
idAFConstraint_HingeFriction::idAFConstraint_HingeFriction
================
*/
/*
	====================
	[EN] idAFConstraint_HingeFriction: constructor. Initializes a single-row
	     (InitSize(1)) friction helper constraint with type CONSTRAINT_FRICTION
	     and name "hingeFriction". hinge is NULL until Setup() is called.
	     flags: allowPrimary = false (never solved in the primary constraint
	     set), frameConstraint = true (it is added per frame by the owning hinge
	     through AddFrameConstraint()).
	[RU] idAFConstraint_HingeFriction: конструктор. Инициализирует
	     вспомогательное ограничение трения с одной строкой (InitSize(1)), типом
	     CONSTRAINT_FRICTION и именем "hingeFriction". hinge == NULL до вызова
	     Setup(). Флаги: allowPrimary = false (никогда не решается в наборе
	     основных ограничений), frameConstraint = true (добавляется каждый кадр
	     владельцем-шарниром через AddFrameConstraint()).
	====================
*/
idAFConstraint_HingeFriction::idAFConstraint_HingeFriction( void ) {
	type = CONSTRAINT_FRICTION;
	name = "hingeFriction";
	InitSize( 1 );
	hinge = NULL;
	fl.allowPrimary = false;
	fl.frameConstraint = true;
}

/*
================
idAFConstraint_HingeFriction::Setup
================
*/
/*
	====================
	[EN] idAFConstraint_HingeFriction::Setup: links this friction helper to the
	     hinge it serves. Stores the hinge pointer (not owned) and copies its
	     body1/body2 pointers so the generic constraint solver knows which bodies
	     the friction row acts on. Safe to call again if the hinge changes bodies.
	     @param h [EN] Hinge whose relative rotation this helper dampens.
	              [RU] Шарнир, относительное вращение которого гасит помощник.
	[RU] idAFConstraint_HingeFriction::Setup: связывает помощник трения с
	     обслуживаемым шарниром. Сохраняет указатель на шарнир (не владеет им) и
	     копирует его указатели body1/body2, чтобы обобщённый решатель знал, на
	     какие тела действует строка трения. Можно вызывать повторно при смене тел.
	====================
*/
void idAFConstraint_HingeFriction::Setup( idAFConstraint_Hinge *h ) {
	this->hinge = h;
	body1 = h->GetBody1();
	body2 = h->GetBody2();
}

/*
================
idAFConstraint_HingeFriction::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_HingeFriction::Evaluate: intentionally does nothing
	     ("do nothing"): this constraint never participates in the normal
	     Evaluate pass; its only row is constructed in Add() each frame.
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_HingeFriction::Evaluate: намеренно ничего не делает: это
	     ограничение не участвует в обычном проходе Evaluate, его единственная
	     строка строится в Add() каждый кадр.
	====================
*/
void idAFConstraint_HingeFriction::Evaluate( float invTimeStep ) {
	// [EN] Existing note "do nothing": no per-step constraint rows are generated here (see Add()).
	// [RU] Пояснение к заметке "do nothing": строки ограничения здесь не генерируются (см. Add()).
	// do nothing
}

/*
================
idAFConstraint_HingeFriction::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_HingeFriction::ApplyFriction: intentionally does nothing
	     (friction is applied through the LCP row produced by Add(), so there is
	     no second velocity-level pass for this helper).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_HingeFriction::ApplyFriction: намеренно ничего не делает
	     (трение применяется через строку LCP из Add(), отдельного прохода по
	     скоростям у этого помощника нет).
	====================
*/
void idAFConstraint_HingeFriction::ApplyFriction( float invTimeStep ) {
	// [EN] Existing note "do nothing": the friction effect comes from the LCP row built in Add().
	// [RU] Пояснение к заметке "do nothing": эффект трения даёт строка LCP, построенная в Add().
	// do nothing
}

/*
================
idAFConstraint_HingeFriction::Add
================
*/
/*
	====================
	[EN] idAFConstraint_HingeFriction::Add: builds and registers the single
	     friction row for the current step. Steps:
	     1) remember the owning physics object;
	     2) compute the friction bound f = hinge->GetFriction() *
	        hinge->GetMultiplier().Length() — the hinge's 5 Lagrange multipliers
	        represent the current joint reaction impulse, so multiplying its
	        length by the friction coefficient approximates Coulomb friction
	        proportional to the normal/reaction load;
	     3) if f == 0 return false (no row added, no frame constraint);
	     4) set symmetric bounds lo[0] = -f, hi[0] = +f;
	     5) read the hinge axis in local spaces, convert to world space and put
	        it only into the angular columns of J1 (+a1) and J2 (-a2): the row
	        constrains relative angular velocity about the hinge axis;
	     6) register this constraint as a frame constraint (AddFrameConstraint).
	     Note: if body2 is NULL, J2 is left untouched (original code); only the
	     body1 row is used in that case.
	     @param phys [EN] Physics object (articulated figure) that will solve this
	                 frame; stored in the physics pointer.
	                 [RU] Физический объект (сочленённая фигура), решающий этот
	                 кадр; сохраняется в указателе physics.
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused
	                        here; kept for the common constraint interface).
	                        [RU] Обратный шаг физики 1/dt в 1/с (здесь не
	                        используется; оставлен для общего интерфейса).
	     @return [EN] true if the friction row was added, false if friction is
	             zero (nothing added).
	             [RU] true, если строка трения добавлена; false, если трение
	             равно нулю (ничего не добавлено).
	[RU] idAFConstraint_HingeFriction::Add: строит и регистрирует единственную
	     строку трения на текущий шаг. Шаги: запоминает physics; вычисляет предел
	     трения f = hinge->GetFriction() * hinge->GetMultiplier().Length() — 5
	     множителей Лагранжа шарнира отражают текущий импульс реакции, поэтому
	     произведение их длины на коэффициент трения приближает трение Кулона,
	     пропорциональное реакции; при f == 0 возвращает false; задаёт
	     симметричные границы lo[0] = -f, hi[0] = +f; берёт ось шарнира в
	     локальных пространствах, переводит в мировое и записывает только в
	     угловые столбцы J1 (+a1) и J2 (-a2); регистрирует ограничение как
	     frame-ограничение. При body2 == NULL матрица J2 не трогается (так в
	     оригинале) — используется только строка body1.
	====================
*/
bool idAFConstraint_HingeFriction::Add( idPhysics_AF *phys, float invTimeStep ) {
	// [EN] Locals: a1, a2 — hinge axis in body1 / body2 local space (returned by hinge->GetAxis(a1, a2)); f — friction bound (same units as the constraint multiplier: impulse-like).
	// [RU] Локальные переменные: a1, a2 — ось шарнира в локальном пространстве body1 / body2 (возвращает hinge->GetAxis(a1, a2)); f — предел трения (в тех же единицах, что и множитель ограничения).
	idVec3 a1, a2;
	float f;

	// [EN] Store the owning physics object so the frame solver and base methods can use it.
	// [RU] Сохраняем владеющий физический объект, чтобы решатель кадровых ограничений и базовые методы могли его использовать.
	physics = phys;

	// [EN] Friction bound proportional to the length of the hinge's multiplier vector lm (the joint reaction impulse of the previous solve); if it is exactly zero, skip adding the constraint entirely.
	// [RU] Предел трения пропорционален длине вектора множителей lm шарнира (импульс реакции шарнира с прошлого решения); если он ровно ноль, ограничение вообще не добавляется.
	f = hinge->GetFriction() * hinge->GetMultiplier().Length();
	if ( f == 0.0f ) {
		return false;
	}

	// [EN] Symmetric bounds: the friction impulse may act in either direction along the hinge axis, up to +/- f.
	// [RU] Симметричные границы: импульс трения может действовать в любую сторону вдоль оси шарнира в пределах +/- f.
	lo[0] = -f;
	hi[0] = f;

	// [EN] Get the hinge axis in local spaces and transform both copies into world space using each body's current world axis; the row only touches angular velocity (SubVec3(0) is linear part, SubVec3(1) is angular part).
	// [RU] Берём ось шарнира в локальных пространствах и переводим обе копии в мировое через текущие мировые оси тел; строка воздействует только на угловую скорость (SubVec3(0) — линейная часть, SubVec3(1) — угловая).
	hinge->GetAxis( a1, a2 );

	a1 *= body1->GetWorldAxis();

	J1.SetSize( 1, 6 );
	J1.SubVec6(0).SubVec3(0).Zero();
	J1.SubVec6(0).SubVec3(1) = a1;

	if ( body2 ) {
		a2 *= body2->GetWorldAxis();

		J2.SetSize( 1, 6 );
		J2.SubVec6(0).SubVec3(0).Zero();
		J2.SubVec6(0).SubVec3(1) = -a2;
	}

	// [EN] Register this helper as a frame constraint of the physics object for the current step; idPhysics_AF collects it into the auxiliary LCP constraints.
	// [RU] Регистрируем помощник как frame-ограничение физического объекта на текущий шаг; idPhysics_AF включает его в вспомогательные ограничения LCP.
	physics->AddFrameConstraint( this );

	return true;
}

/*
================
idAFConstraint_HingeFriction::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_HingeFriction::Translate: empty no-op. The friction row
	     is rebuilt in world space from the hinge axis every frame in Add(), and
	     the helper stores no anchor of its own, so a world translation of the
	     whole AF needs no stored-geometry update here.
	     @param translation [EN] World-space translation vector (unused).
	                        [RU] Вектор переноса в мировых координатах (не
	                        используется).
	[RU] idAFConstraint_HingeFriction::Translate: пустая заглушка. Строка трения
	     каждый кадр заново строится в мировых координатах из оси шарнира в
	     Add(), а собственного якоря у помощника нет, поэтому перенос всей AF не
	     требует обновления хранимой геометрии.
	====================
*/
void idAFConstraint_HingeFriction::Translate( const idVec3 &translation ) {
}

/*
================
idAFConstraint_HingeFriction::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_HingeFriction::Rotate: empty no-op for the same reason as
	     Translate — no stored anchor/axis geometry; the row is recomputed each
	     frame from the hinge's world-space axis.
	     @param rotation [EN] World-space rotation (unused).
	                     [RU] Поворот в мировых координатах (не используется).
	[RU] idAFConstraint_HingeFriction::Rotate: пустая заглушка по той же причине,
	     что и Translate — хранимой геометрии нет, строка каждый кадр
	     пересчитывается из мировой оси шарнира.
	====================
*/
void idAFConstraint_HingeFriction::Rotate( const idRotation &rotation ) {
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_HingeSteering.
	     Helper constraint that turns a hinge into a driven/servo joint: every
	     frame Add() inserts one frame-constraint row that tries to rotate the
	     hinge toward a target angle (steerAngle, degrees) around the hinge axis.
	     It is created lazily by idAFConstraint_Hinge::SetSteerAngle, owned by
	     that hinge (deleted in its destructor), and is mutually exclusive with
	     the hinge's cone limit. Fields: steerAngle — desired angle, steerSpeed —
	     maximum steering rate (0 = unlimited), epsilon — LCP epsilon stored and
	     saved but not actually used in Add() (original quirk). Its own
	     Evaluate()/ApplyFriction() are empty because the row is built in Add().
	[RU] Обзор раздела: idAFConstraint_HingeSteering.
	     Вспомогательное ограничение, превращающее шарнир в ведомое (серво)
	     сочленение: каждый кадр Add() добавляет одну строку frame-ограничения,
	     которая старается повернуть шарнир к целевому углу (steerAngle, градусы)
	     вокруг оси шарнира. Создаётся лениво в
	     idAFConstraint_Hinge::SetSteerAngle, принадлежит шарниру (удаляется в его
	     деструкторе) и взаимоисключающе с конусным пределом шарнира. Поля:
	     steerAngle — желаемый угол, steerSpeed — максимальная скорость руления
	     (0 = без ограничения), epsilon — эпсилон LCP, который хранится и
	     сохраняется, но в Add() не используется (особенность оригинала).
	     Evaluate()/ApplyFriction() пусты, так как строка строится в Add().
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_HingeSteering
//
//===============================================================

/*
================
idAFConstraint_HingeSteering::idAFConstraint_HingeSteering
================
*/
/*
	====================
	[EN] idAFConstraint_HingeSteering: constructor. Single-row (InitSize(1))
	     helper with type CONSTRAINT_HINGESTEERING, hinge = NULL, allowPrimary =
	     false, frameConstraint = true. steerSpeed = 0.0f (no rate limit) and
	     epsilon = LCP_EPSILON (1e-7f). Original quirks: name is set to
	     "hingeFriction" (likely a copy-paste typo; preserved as-is) and
	     steerAngle itself is left uninitialized until SetSteerAngle() is called.
	[RU] idAFConstraint_HingeSteering: конструктор. Помощник с одной строкой
	     (InitSize(1)), типом CONSTRAINT_HINGESTEERING, hinge = NULL,
	     allowPrimary = false, frameConstraint = true. steerSpeed = 0.0f (без
	     ограничения скорости), epsilon = LCP_EPSILON (1e-7f). Особенности
	     оригинала: имя задано как "hingeFriction" (похоже на опечатку
	     копирования; сохранено как есть), а сам steerAngle не инициализируется
	     до вызова SetSteerAngle().
	====================
*/
idAFConstraint_HingeSteering::idAFConstraint_HingeSteering( void ) {
	type = CONSTRAINT_HINGESTEERING;
	name = "hingeFriction";
	InitSize( 1 );
	hinge = NULL;
	fl.allowPrimary = false;
	fl.frameConstraint = true;
	steerSpeed = 0.0f;
	epsilon = LCP_EPSILON;
}

/*
================
idAFConstraint_HingeSteering::Save
================
*/
/*
	====================
	[EN] idAFConstraint_HingeSteering::Save: writes the steering state to the
	     savegame: steerAngle (degrees), steerSpeed and epsilon (floats, in that
	     order). Original code does not call the base class Save() here (so the
	     constraint type is not written for this helper); Restore() matches this.
	     @param saveFile [EN] Savegame writer provided by the save system.
	                     [RU] Объект записи сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_HingeSteering::Save: записывает состояние руления в
	     сохранение: steerAngle (градусы), steerSpeed и epsilon (float, в этом
	     порядке). В оригинале базовый Save() здесь не вызывается (тип
	     ограничения для этого помощника не пишется); Restore() это повторяет.
	====================
*/
void idAFConstraint_HingeSteering::Save( idSaveGame *saveFile ) const {
	saveFile->WriteFloat(steerAngle);
	saveFile->WriteFloat(steerSpeed);
	saveFile->WriteFloat(epsilon);
}

/*
================
idAFConstraint_HingeSteering::Restore
================
*/
/*
	====================
	[EN] idAFConstraint_HingeSteering::Restore: reads steerAngle, steerSpeed and
	     epsilon from the savegame in the same order as Save(). The hinge link
	     itself is re-established by idAFConstraint_Hinge::Restore() via Setup().
	     @param saveFile [EN] Savegame reader provided by the save system.
	                     [RU] Объект чтения сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_HingeSteering::Restore: читает steerAngle, steerSpeed и
	     epsilon из сохранения в том же порядке, что и Save(). Связь с шарниром
	     восстанавливает idAFConstraint_Hinge::Restore() через Setup().
	====================
*/
void idAFConstraint_HingeSteering::Restore( idRestoreGame *saveFile ) {
	saveFile->ReadFloat(steerAngle);
	saveFile->ReadFloat(steerSpeed);
	saveFile->ReadFloat(epsilon);
}

/*
================
idAFConstraint_HingeSteering::Setup
================
*/
/*
	====================
	[EN] idAFConstraint_HingeSteering::Setup: links the steering helper to the
	     hinge it drives: stores the hinge pointer (not owned) and copies its
	     body1/body2 pointers so the solver knows which bodies the steering row
	     constrains.
	     @param h [EN] Hinge to be steered.
	              [RU] Шарнир, которым управляет помощник.
	[RU] idAFConstraint_HingeSteering::Setup: связывает помощник руления с
	     управляемым шарниром: сохраняет указатель на шарнир (не владеет им) и
	     копирует его указатели body1/body2, чтобы решатель знал, какие тела
	     ограничивает строка руления.
	====================
*/
void idAFConstraint_HingeSteering::Setup( idAFConstraint_Hinge *h ) {
	this->hinge = h;
	body1 = h->GetBody1();
	body2 = h->GetBody2();
}

/*
================
idAFConstraint_HingeSteering::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_HingeSteering::Evaluate: intentionally does nothing
	     ("do nothing"); the steering row is produced only in Add().
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_HingeSteering::Evaluate: намеренно ничего не делает;
	     строка руления строится только в Add().
	====================
*/
void idAFConstraint_HingeSteering::Evaluate( float invTimeStep ) {
	// [EN] Existing note "do nothing": no rows here, see Add().
	// [RU] Пояснение к заметке "do nothing": строк здесь нет, см. Add().
	// do nothing
}

/*
================
idAFConstraint_HingeSteering::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_HingeSteering::ApplyFriction: intentionally does
	     nothing; the steering effect is a regular LCP row added by Add().
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_HingeSteering::ApplyFriction: намеренно ничего не делает;
	     эффект руления — обычная строка LCP, добавляемая в Add().
	====================
*/
void idAFConstraint_HingeSteering::ApplyFriction( float invTimeStep ) {
	// [EN] Existing note "do nothing": no separate friction pass for steering.
	// [RU] Пояснение к заметке "do nothing": отдельного прохода трения для руления нет.
	// do nothing
}

/*
================
idAFConstraint_HingeSteering::Add
================
*/
/*
	====================
	[EN] idAFConstraint_HingeSteering::Add: builds and registers one angular
	     steering row for the current frame. The hinge axis is taken in local
	     spaces, transformed to world space and placed only in the angular
	     columns of J1 (+a1 for body1) and J2 (-a2 for body2). Then the angular
	     error is angleError = steerAngle - hinge->GetAngle() (both in degrees);
	     if steerSpeed != 0 it is clamped to [-steerSpeed, +steerSpeed] (this
	     limits how much error may be corrected per step, i.e. the steering
	     speed in degrees per second). The right-hand side is
	     c1[0] = DEG2RAD(angleError) * invTimeStep, i.e. the desired relative
	     angular velocity in radians/second that would close that error during
	     one step (Baumgarte-style correction). Finally the row is added as a
	     frame constraint and the function always returns true.
	     Original quirks: c2[0] is left at its initial zero (never explicitly set)
	     and the epsilon member is not used anywhere in Add().
	     @param phys [EN] Physics object (articulated figure) that will solve this
	                 frame; stored in physics.
	                 [RU] Физический объект (сочленённая фигура), решающий этот
	                 кадр; сохраняется в physics.
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s.
	                        [RU] Обратный шаг физики 1/dt в 1/с.
	     @return [EN] Always true (the steering row is always added).
	             [RU] Всегда true (строка руления добавляется всегда).
	[RU] idAFConstraint_HingeSteering::Add: строит и регистрирует одну угловую
	     строку руления на текущий кадр. Ось шарнира берётся в локальных
	     пространствах, переводится в мировое и записывается только в угловые
	     столбцы J1 (+a1 для body1) и J2 (-a2 для body2). Затем вычисляется
	     угловая ошибка angleError = steerAngle - hinge->GetAngle() (в градусах);
	     при steerSpeed != 0 она ограничивается диапазоном [-steerSpeed,
	     +steerSpeed] (это ограничивает величину исправляемой за шаг ошибки, то
	     есть скорость руления в градусах в секунду). Правая часть
	     c1[0] = DEG2RAD(angleError) * invTimeStep — желаемая относительная угловая
	     скорость в рад/с, закрывающая эту ошибку за один шаг (коррекция в духе
	     Баумгарте). В конце строка добавляется как frame-ограничение, функция
	     всегда возвращает true. Особенности оригинала: c2[0] остаётся нулём
	     (явно не задаётся), а поле epsilon в Add() нигде не используется.
	====================
*/
bool idAFConstraint_HingeSteering::Add( idPhysics_AF *phys, float invTimeStep ) {
	// [EN] Locals: angle — current hinge angle from hinge->GetAngle() in degrees; speed — remaining angle error in degrees (clamped to +/-steerSpeed), reused as the RHS source; a1, a2 — hinge axis in body1 / body2 local space.
	// [RU] Локальные переменные: angle — текущий угол шарнира из hinge->GetAngle() в градусах; speed — оставшаяся угловая ошибка в градусах (ограничивается +/-steerSpeed), затем идёт в правую часть; a1, a2 — ось шарнира в локальном пространстве body1 / body2.
	float angle, speed;
	idVec3 a1, a2;

	physics = phys;

	// [EN] Read the hinge axis in local spaces and the current hinge angle (degrees, signed); the sign convention matches idAFConstraint_Hinge::GetAngle.
	// [RU] Берём ось шарнира в локальных пространствах и текущий угол шарнира (градусы, со знаком); соглашение о знаке совпадает с idAFConstraint_Hinge::GetAngle.
	hinge->GetAxis( a1, a2 );
	angle = hinge->GetAngle();

	a1 *= body1->GetWorldAxis();

	J1.SetSize( 1, 6 );
	J1.SubVec6(0).SubVec3(0).Zero();
	J1.SubVec6(0).SubVec3(1) = a1;

	if ( body2 ) {
		a2 *= body2->GetWorldAxis();

		J2.SetSize( 1, 6 );
		J2.SubVec6(0).SubVec3(0).Zero();
		J2.SubVec6(0).SubVec3(1) = -a2;
	}

	// [EN] Steering error in degrees (target minus current). If a speed limit is set, clamp the error to +/-steerSpeed; 0 means no clamp. Then convert to radians and multiply by invTimeStep so the LCP row asks for the relative angular velocity that closes the error in this step.
	// [RU] Ошибка руления в градусах (цель минус текущее значение). Если задан предел скорости, ограничиваем ошибку диапазоном +/-steerSpeed; 0 означает без ограничения. Затем переводим в радианы и умножаем на invTimeStep, чтобы строка LCP запросила относительную угловую скорость, закрывающую ошибку за этот шаг.
	speed = steerAngle - angle;
	if ( steerSpeed != 0.0f ) {
		if ( speed > steerSpeed ) {
			speed = steerSpeed;
		}
		else if ( speed < -steerSpeed ) {
			speed = -steerSpeed;
		}
	}

	c1[0] = DEG2RAD( speed ) * invTimeStep;

	// [EN] Register the steering row as a frame constraint for this physics step (always added, even when the error is zero).
	// [RU] Регистрируем строку руления как frame-ограничение на этот шаг физики (добавляется всегда, даже при нулевой ошибке).
	physics->AddFrameConstraint( this );

	return true;
}

/*
================
idAFConstraint_HingeSteering::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_HingeSteering::Translate: empty no-op — the steering
	     row is rebuilt every frame in world space from the hinge's current
	     bodies, and no world-space anchor is stored here.
	     @param translation [EN] World-space translation vector (unused).
	                        [RU] Вектор переноса в мировых координатах (не
	                        используется).
	[RU] idAFConstraint_HingeSteering::Translate: пустая заглушка — строка
	     руления каждый кадр строится в мировом пространстве из текущих тел
	     шарнира, собственного мирового якоря у помощника нет.
	====================
*/
void idAFConstraint_HingeSteering::Translate( const idVec3 &translation ) {
}

/*
================
idAFConstraint_HingeSteering::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_HingeSteering::Rotate: empty no-op for the same reason
	     as Translate.
	     @param rotation [EN] World-space rotation (unused).
	                     [RU] Поворот в мировых координатах (не используется).
	[RU] idAFConstraint_HingeSteering::Rotate: пустая заглушка по той же причине,
	     что и Translate.
	====================
*/
void idAFConstraint_HingeSteering::Rotate( const idRotation &rotation ) {
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_Slider.
	     A slider (prismatic / translational joint) is a 1-DOF constraint:
	     body1 may slide along one axis relative to body2 (or the world) but its
	     orientation relative to body2 is fixed, and motion perpendicular to the
	     axis is blocked. It uses 5 constraint rows: 3 rotational rows locking
	     orientation + 2 translational rows blocking motion perpendicular to the
	     slide axis, leaving translation along the axis free. It is a primary
	     constraint (allowPrimary = true) and prevents body1/body2 collisions.
	     Fields: axis — slide axis in body2 space (world space if body2 == NULL);
	     offset — reference position offset; relAxis — reference relative
	     orientation. No joint friction is implemented (ApplyFriction is empty).
	[RU] Обзор раздела: idAFConstraint_Slider.
	     Ползун (призматическое, поступательное сочленение) — ограничение с 1
	     степенью свободы: body1 может скользить вдоль одной оси относительно
	     body2 (или мира), но его ориентация относительно body2 фиксирована, а
	     движение перпендикулярно оси заблокировано. Используется 5 строк
	     ограничений: 3 вращательные, фиксирующие ориентацию, и 2 поступательные,
	     блокирующие движение перпендикулярно оси скольжения; поступательное
	     движение вдоль оси остаётся свободным. Это основное ограничение
	     (allowPrimary = true), и оно запрещает столкновения body1/body2.
	     Поля: axis — ось скольжения в пространстве body2 (мировом, если body2 ==
	     NULL); offset — эталонное смещение; relAxis — эталонная взаимная
	     ориентация. Трение не реализовано (ApplyFriction пуст).
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_Slider
//
//===============================================================

/*
================
idAFConstraint_Slider::idAFConstraint_Slider
================
*/
/*
	====================
	[EN] idAFConstraint_Slider: constructor. Asserts body1 is non-NULL, sets type
	     CONSTRAINT_SLIDER, InitSize(5) (5 rows: 3 orientation + 2 position off
	     the axis), allowPrimary = true and noCollision = true. Then it records
	     the initial relative pose:
	     - with body2: offset = (body1 origin - body2 origin) expressed in
	       body1-local coordinates, relAxis = A1 * A2^T (body1 orientation
	       relative to body2). Note: unlike Fixed::InitOffset, which uses body2's
	       world axis for offset, this original code uses body1's world axis (see
	       also the note in Slider::Evaluate).
	     - without body2: offset = body1 world origin, relAxis = body1 world axis
	       (the reference pose is in world space).
	     SetAxis() must be called afterwards to choose the slide axis.
	     @param name [EN] Constraint name (debug/saves).
	                 [RU] Имя ограничения (отладка/сохранения).
	     @param body1 [EN] Sliding body (asserted non-NULL).
	                  [RU] Скользящее тело (проверяется на не-NULL).
	     @param body2 [EN] Guide body, or NULL for the world/master body.
	                  [RU] Направляющее тело или NULL для мира/мастер-тела.
	[RU] idAFConstraint_Slider: конструктор. Проверяет, что body1 не NULL, задаёт
	     тип CONSTRAINT_SLIDER, InitSize(5) (5 строк: 3 на ориентацию + 2 на
	     позицию поперёк оси), allowPrimary = true и noCollision = true. Затем
	     запоминает исходную взаимную позу: при наличии body2
	     offset = (origin body1 - origin body2) в локальных координатах body1,
	     relAxis = A1 * A2^T (ориентация body1 относительно body2). Примечание: в
	     отличие от Fixed::InitOffset, использующего мировую ось body2, данный
	     оригинальный код использует мировую ось body1 (см. также пояснение в
	     Slider::Evaluate). Без body2 offset = мировой origin body1,
	     relAxis = мировая ось body1 (эталон в мировом пространстве). После
	     конструктора нужно вызвать SetAxis(), чтобы задать ось скольжения.
	====================
*/
idAFConstraint_Slider::idAFConstraint_Slider( const idStr &name, idAFBody *body1, idAFBody *body2 ) {
	assert( body1 );
	type = CONSTRAINT_SLIDER;
	this->name = name;
	this->body1 = body1;
	this->body2 = body2;
	InitSize( 5 );
	fl.allowPrimary = true;
	fl.noCollision = true;

	// [EN] With body2: store the body1->body2 offset in body1-local coordinates (original code uses body1's world axis here, unlike Fixed::InitOffset which uses body2's) and the relative orientation relAxis = A1 * A2^T. Without body2 the same values are stored in world coordinates.
	// [RU] При наличии body2: храним смещение body1 относительно body2 в локальных координатах body1 (в оригинале здесь используется мировая ось body1, в отличие от Fixed::InitOffset с осью body2) и относительную ориентацию relAxis = A1 * A2^T. Без body2 те же величины хранятся в мировых координатах.
	if ( body2 ) {
		offset = ( body1->GetWorldOrigin() - body2->GetWorldOrigin() ) * body1->GetWorldAxis().Transpose();
		relAxis = body1->GetWorldAxis() * body2->GetWorldAxis().Transpose();
	}
	else {
		offset = body1->GetWorldOrigin();
		relAxis = body1->GetWorldAxis();
	}
}

/*
================
idAFConstraint_Slider::SetAxis
================
*/
/*
	====================
	[EN] idAFConstraint_Slider::SetAxis: sets the axis along which body1 may
	     slide. The direction is normalized and, if body2 exists, converted to
	     body2-local space (axis = normalized direction in body2 space); without
	     body2 the direction is stored as a world-space axis.
	     @param ax [EN] Slide axis direction in world space (need not be unit
	               length; normalized internally).
	               [RU] Направление оси скольжения в мировых координатах (не
	               обязано быть единичным; нормализуется внутри).
	[RU] idAFConstraint_Slider::SetAxis: задаёт ось, вдоль которой может скользить
	     body1. Направление нормализуется и при наличии body2 переводится в
	     локальное пространство body2 (axis — нормированное направление в
	     пространстве body2); без body2 направление хранится как мировая ось.
	====================
*/
void idAFConstraint_Slider::SetAxis( const idVec3 &ax ) {
	// [EN] normAxis: temporary normalized copy of the world-space axis direction ax.
	// [RU] normAxis: временная нормализованная копия направления оси ax в мировом пространстве.
	idVec3 normAxis;

	// [EN] Existing comment says "relative to body1", but the code actually transforms the axis by body2's transposed world axis (body2-local space); the header also documents axis as "in body2 space". Text mismatch is preserved as original.
	// [RU] Существующий комментарий говорит «relative to body1», но код фактически переводит ось транспонированной мировой осью body2 (пространство body2); в заголовке axis тоже описана как «in body2 space». Расхождение текста сохранено как в оригинале.
	// get normalized axis relative to body1
	normAxis = ax;
	normAxis.Normalize();
	if ( body2 ) {
		axis = normAxis * body2->GetWorldAxis().Transpose();
	}
	else {
		axis = normAxis;
	}
}

/*
================
idAFConstraint_Slider::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_Slider::Evaluate: builds the 5 slider constraint rows.
	     master = body2, or physics->GetMasterBody() if body2 == NULL; if the
	     master is NULL the guide frame is the static world.
	     - vecX, vecY: two unit vectors perpendicular to the world-space slide
	       axis (OrthogonalBasis), i.e. the directions in which motion is blocked.
	     - ofs: vector from body1's current origin to where body1's origin should
	       be to satisfy the offset relative to the master (or world).
	     - r: rotation that takes the target orientation (relAxis * master axis,
	       or relAxis in world space) to body1's current orientation; converted
	       to axis-angle, its rotation vector gives the orientation error.
	     Jacobians (each 5 rows x 6 columns):
	     - rows 0..2: angular block identity / -identity -> lock relative
	       orientation (3 rows);
	     - rows 3..4: linear block vecX, vecY / -vecX, -vecY -> block motion
	       perpendicular to the slide axis (2 rows); the projection along the
	       axis is absent, so sliding along the axis is free.
	     Right-hand side c1: rows 0..2 get the orientation error in radians
	     (note the double minus: -(invTimeStep*ERROR_REDUCTION) * (vec * -DEG2RAD(angle))
	     equals +factor * rotation vector, the same convention as Fixed::Evaluate);
	     rows 3..4 get the blocked-axis components of ofs. Finally c1 is clamped
	     to +/- ERROR_REDUCTION_MAX.
	     Note (original quirk): offset was computed with body1's axis in the
	     constructor but is transformed here by the master/body2 axis, so unless
	     body1 and body2 start aligned this is inconsistent with a body2-local
	     offset (documented as-is).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s.
	                        [RU] Обратный шаг физики 1/dt в 1/с.
	[RU] idAFConstraint_Slider::Evaluate: строит 5 строк ограничений ползуна.
	     master = body2 либо physics->GetMasterBody() при body2 == NULL; если и
	     мастера нет, направляющая — статичный мир. vecX, vecY — два единичных
	     вектора, перпендикулярных мировой оси скольжения (OrthogonalBasis), то
	     есть направления, в которых движение заблокировано. ofs — вектор от
	     текущего origin body1 к положению, которое origin body1 должен занимать
	     согласно offset относительно мастера (или мира). r — поворот, переводящий
	     целевую ориентацию (relAxis * ось мастера, либо relAxis в мире) в
	     текущую ориентацию body1; в представлении ось-угол его вектор поворота
	     даёт ошибку ориентации. Матрицы Якоби (5 строк x 6 столбцов): строки
	     0..2 — угловой блок identity / -identity (фиксация взаимной ориентации,
	     3 строки); строки 3..4 — линейный блок vecX, vecY / -vecX, -vecY
	     (блокировка движения поперёк оси, 2 строки); проекции вдоль оси нет,
	     поэтому скольжение вдоль оси свободно. Правая часть c1: строки 0..2
	     получают ошибку ориентации в радианах (двойной минус:
	     -(invTimeStep*ERROR_REDUCTION) * (vec * -DEG2RAD(angle)) даёт
	     +коэффициент * вектор поворота, то же соглашение, что в
	     Fixed::Evaluate); строки 3..4 — составляющие ofs вдоль vecX, vecY.
	     В конце c1 ограничивается +/- ERROR_REDUCTION_MAX.
	     Примечание (особенность оригинала): offset в конструкторе вычислен через
	     ось body1, а здесь переводится осью мастера/body2, поэтому при
	     изначально несовпадающих ориентациях body1 и body2 это не согласовано с
	     offset в системе body2 (описано как есть).
	====================
*/
void idAFConstraint_Slider::Evaluate( float invTimeStep ) {
	// [EN] Locals: vecX, vecY — unit directions perpendicular to the slide axis (blocked directions); ofs — position error vector of body1's origin relative to the target position; r — relative rotation between target and current orientation; master — second side (body2 or AF master, NULL = static world).
	// [RU] Локальные переменные: vecX, vecY — единичные направления, перпендикулярные оси скольжения (заблокированные направления); ofs — вектор позиционной ошибки origin body1 относительно целевого положения; r — относительный поворот между целевой и текущей ориентацией; master — вторая сторона (body2 или мастер AF, NULL = статичный мир).
	idVec3 vecX, vecY, ofs;
	idRotation r;
	idAFBody *master;

	// [EN] Determine the guide side: explicit body2, else the AF master body, else the static world (master == NULL).
	// [RU] Определяем направляющую сторону: явный body2, иначе мастер-тело AF, иначе статичный мир (master == NULL).
	master = body2 ? body2 : physics->GetMasterBody();

	// [EN] Master exists: transform the body2-local slide axis into world space and build a perpendicular basis; target origin = master origin + rotated offset; target orientation = relAxis * master world axis. r is the rotation from the target orientation to body1's current orientation (A1^T * target).
	// [RU] Мастер есть: переводим локальную для body2 ось скольжения в мировое пространство и строим перпендикулярный базис; целевой origin = origin мастера + повёрнутый offset; целевая ориентация = relAxis * мировая ось мастера. r — поворот от целевой ориентации к текущей ориентации body1 (A1^T * цель).
	if ( master ) {
		(axis * master->GetWorldAxis()).OrthogonalBasis( vecX, vecY );
		ofs = master->GetWorldOrigin() + master->GetWorldAxis() * offset - body1->GetWorldOrigin();
		r = ( body1->GetWorldAxis().Transpose() * (relAxis * master->GetWorldAxis()) ).ToRotation();
	}
	// [EN] No master: the guide is the static world, so axis, offset and relAxis are already in world coordinates.
	// [RU] Мастера нет: направляющая — статичный мир, поэтому axis, offset и relAxis уже в мировых координатах.
	else {
		axis.OrthogonalBasis( vecX, vecY );
		ofs = offset - body1->GetWorldOrigin();
		r = ( body1->GetWorldAxis().Transpose() * relAxis ).ToRotation();
	}

	// [EN] J1 (5x6) block layout: [0, I] in the first 3 rows locks relative orientation through angular velocity only; [vecX/vecY, 0] in rows 3..4 blocks translation perpendicular to the slide axis through linear velocity only. The third row of both 3x3 blocks is zero and removed by SetSize(5, 6), so only 2 translational rows remain and motion along the axis is unconstrained.
	// [RU] Структура J1 (5x6): блок [0, I] в первых 3 строках фиксирует взаимную ориентацию только через угловую скорость; [vecX/vecY, 0] в строках 3..4 блокирует поступательное движение поперёк оси скольжения только через линейную скорость. Третья строка обоих блоков 3x3 нулевая и отсекается SetSize(5, 6), поэтому остаются 2 поступательные строки, а движение вдоль оси не ограничено.
	J1.Set(	mat3_zero, mat3_identity,
			idMat3( vecX, vecY, vec3_origin ), mat3_zero );
	J1.SetSize( 5, 6 );

	if ( body2 ) {

		J2.Set(	mat3_zero, -mat3_identity,
				idMat3( -vecX, -vecY, vec3_origin ), mat3_zero );
		J2.SetSize( 5, 6 );
	}
	else {
		J2.Zero( 5, 6 );
	}

	// [EN] Orientation error RHS for rows 0..2: r.GetVec() * (-DEG2RAD(r.GetAngle())) is the rotation vector in radians pointing opposite to the error; multiplying by -(invTimeStep * ERROR_REDUCTION) makes c1 a positive correction rate along the error direction (same double-minus convention as Fixed::Evaluate).
	// [RU] Правая часть ошибки ориентации для строк 0..2: r.GetVec() * (-DEG2RAD(r.GetAngle())) — вектор поворота в радианах, направленный против ошибки; умножение на -(invTimeStep * ERROR_REDUCTION) даёт положительную скорость коррекции вдоль направления ошибки (то же соглашение с двойным минусом, что в Fixed::Evaluate).
	c1.SubVec3(0) = -( invTimeStep * ERROR_REDUCTION ) * ( r.GetVec() * - (float) DEG2RAD( r.GetAngle() ) );

	// [EN] Position error RHS for rows 3..4: projections of the offset error ofs onto the two blocked directions vecX, vecY. Components along the slide axis are not constrained at all.
	// [RU] Правая часть позиционной ошибки для строк 3..4: проекции ошибки смещения ofs на два заблокированных направления vecX, vecY. Составляющие вдоль оси скольжения не ограничиваются вовсе.
	c1[3] = -( invTimeStep * ERROR_REDUCTION ) * ( vecX * ofs );
	c1[4] = -( invTimeStep * ERROR_REDUCTION ) * ( vecY * ofs );

	// [EN] Clamp the error-correction RHS to +/- ERROR_REDUCTION_MAX (256).
	// [RU] Ограничиваем правую часть коррекции ошибок диапазоном +/- ERROR_REDUCTION_MAX (256).
	c1.Clamp( -ERROR_REDUCTION_MAX, ERROR_REDUCTION_MAX );
}

/*
================
idAFConstraint_Slider::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_Slider::ApplyFriction: intentionally empty — the
	     original slider joint has no friction model at all ("no friction").
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_Slider::ApplyFriction: намеренно пусто — у ползуна в
	     оригинале вообще нет модели трения.
	====================
*/
void idAFConstraint_Slider::ApplyFriction( float invTimeStep ) {
	// [EN] Existing note "no friction": sliding along the axis is completely frictionless.
	// [RU] Пояснение к заметке "no friction": скольжение вдоль оси полностью без трения.
	// no friction
}

/*
================
idAFConstraint_Slider::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_Slider::Translate: if the slider is attached to the world
	     (body2 == NULL), shift the stored world-space offset by the translation.
	     With body2 the offset is stored relative to body2 and does not change
	     when the world/AF is moved.
	     @param translation [EN] World-space translation vector (world units).
	                        [RU] Вектор переноса в мировых координатах (мировые
	                        единицы).
	[RU] idAFConstraint_Slider::Translate: если ползун привязан к миру (body2 ==
	     NULL), сдвигает хранимый мировой offset на величину переноса. При
	     наличии body2 offset хранится относительно body2 и не меняется при
	     переносе мира/AF.
	====================
*/
void idAFConstraint_Slider::Translate( const idVec3 &translation ) {
	// [EN] Only the world-attached offset is stored in world coordinates and needs shifting; offsets relative to body2 follow body2 automatically.
	// [RU] Только offset при привязке к миру хранится в мировых координатах и требует сдвига; offset относительно body2 следует за body2 автоматически.
	if ( !body2 ) {
		offset += translation;
	}
}

/*
================
idAFConstraint_Slider::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_Slider::Rotate: if the slider is attached to the world
	     (body2 == NULL), rotate the stored world-space offset around the world
	     origin. Original quirk: the world-space slide axis (field axis) is NOT
	     rotated here, so after rotating a world-attached slider its slide
	     direction keeps its old orientation.
	     @param rotation [EN] World-space rotation (idRotation, angle in degrees).
	                     [RU] Поворот в мировых координатах (idRotation, угол в
	                     градусах).
	[RU] idAFConstraint_Slider::Rotate: если ползун привязан к миру (body2 ==
	     NULL), поворачивает хранимый мировой offset вокруг начала координат.
	     Особенность оригинала: мировая ось скольжения (поле axis) здесь НЕ
	     поворачивается, поэтому после поворота привязанного к миру ползуна его
	     направление скольжения сохраняет старую ориентацию.
	====================
*/
void idAFConstraint_Slider::Rotate( const idRotation &rotation ) {
	// [EN] Rotate only the stored world-space offset; field axis (world-space slide direction when body2 == NULL) is intentionally left unchanged in the original code.
	// [RU] Поворачиваем только хранимый мировой offset; поле axis (мировое направление скольжения при body2 == NULL) в оригинале намеренно не меняется.
	if ( !body2 ) {
		offset *= rotation;
	}
}

/*
================
idAFConstraint_Slider::GetCenter
================
*/
/*
	====================
	[EN] idAFConstraint_Slider::GetCenter: returns the same vector computed as
	     'ofs' in Evaluate(): master origin + rotated offset - body1 origin (or
	     offset - body1 origin in world space). This is actually a positional
	     error/offset vector (from body1's origin to its target origin), not an
	     absolute centre point as in other constraints — original behavior,
	     preserved. Used by debug/drag helpers that call GetCenter().
	     @param center [EN] Output positional offset/error vector of body1
	                   (world units, not an absolute position).
	                   [RU] Выходной вектор позиционного смещения/ошибки body1
	                   (мировые единицы, не абсолютная точка).
	[RU] idAFConstraint_Slider::GetCenter: возвращает тот же вектор, что и 'ofs'
	     в Evaluate(): origin мастера + повёрнутый offset - origin body1 (или
	     offset - origin body1 в мире). Фактически это вектор позиционной
	     ошибки/смещения (от origin body1 к его целевому положению), а не
	     абсолютная точка, как в других ограничениях — так в оригинале.
	====================
*/
void idAFConstraint_Slider::GetCenter( idVec3 &center ) {
	// [EN] master: guide body (body2 or AF master body; NULL means static world).
	// [RU] master: направляющее тело (body2 или мастер-тело AF; NULL — статичный мир).
	idAFBody *master;

	master = body2 ? body2 : physics->GetMasterBody();
	// [EN] With a master the result subtracts body1's current origin, so the returned vector is the displacement from actual to target origin (error vector), not an absolute centre.
	// [RU] При наличии мастера из результата вычитается текущий origin body1, поэтому возвращаемый вектор — смещение от фактического origin к целевому (вектор ошибки), а не абсолютный центр.
	if ( master ) {
		center = master->GetWorldOrigin() + master->GetWorldAxis() * offset - body1->GetWorldOrigin();
	}
	else {
		center = offset - body1->GetWorldOrigin();
	}
}

/*
================
idAFConstraint_Slider::DebugDraw
================
*/
/*
	====================
	[EN] idAFConstraint_Slider::DebugDraw: draws the slider's slide direction as
	     a green line. It computes ofs exactly like Evaluate() (target/error
	     offset relative to body1 origin) and draws a line starting at point ofs
	     (interpreted relative to the world origin) in the direction of 'axis'
	     transformed by body1's world axis. Debug only; the line length equals
	     the axis vector's length (1 unit).
	[RU] idAFConstraint_Slider::DebugDraw: рисует направление скольжения ползуна
	     зелёной линией. Вычисляет ofs так же, как Evaluate() (смещение/ошибка
	     относительно origin body1), и рисует линию из точки ofs (относительно
	     начала мировых координат) вдоль 'axis', повёрнутой мировой осью body1.
	     Только отладка; длина линии равна длине вектора оси (1 единица).
	====================
*/
void idAFConstraint_Slider::DebugDraw( void ) {
	// [EN] Locals: ofs — the same target/error offset vector as in Evaluate(); master — guide body (body2 or AF master body, NULL = static world).
	// [RU] Локальные переменные: ofs — тот же вектор целевого смещения/ошибки, что в Evaluate(); master — направляющее тело (body2 или мастер-тело AF, NULL = статичный мир).
	idVec3 ofs;
	idAFBody *master;

	// [EN] Recompute ofs and the master exactly as Evaluate() does, so the debug line shows where the slider currently is relative to its guide.
	// [RU] Заново вычисляем master и ofs точно как в Evaluate(), чтобы отладочная линия показывала текущее положение ползуна относительно направляющей.
	master = body2 ? body2 : physics->GetMasterBody();
	if ( master ) {
		ofs = master->GetWorldOrigin() + master->GetWorldAxis() * offset - body1->GetWorldOrigin();
	}
	else {
		ofs = offset - body1->GetWorldOrigin();
	}
	// [EN] Green line from ofs along the slide axis in world space. Note: ofs is an offset relative to world origin (not added to body1's origin), which is how the original debug code draws it.
	// [RU] Зелёная линия из ofs вдоль оси скольжения в мировом пространстве. Примечание: ofs — смещение относительно начала мировых координат (к нему не прибавляется origin body1), именно так рисует оригинальный отладочный код.
	gameRenderWorld->DebugLine( colorGreen, ofs, ofs + axis * body1->GetWorldAxis() );
}

/*
================
idAFConstraint_Slider::Save
================
*/
/*
	====================
	[EN] idAFConstraint_Slider::Save: writes the base constraint (type) and the
	     three slider-specific fields: axis, offset, relAxis.
	     @param saveFile [EN] Savegame writer provided by the save system.
	                     [RU] Объект записи сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_Slider::Save: записывает базовое ограничение (тип) и три
	     поля ползуна: axis, offset, relAxis.
	====================
*/
void idAFConstraint_Slider::Save( idSaveGame *saveFile ) const {
	idAFConstraint::Save( saveFile );
	saveFile->WriteVec3( axis );
	saveFile->WriteVec3( offset );
	saveFile->WriteMat3( relAxis );
}

/*
================
idAFConstraint_Slider::Restore
================
*/
/*
	====================
	[EN] idAFConstraint_Slider::Restore: reads the base constraint and then
	     axis, offset, relAxis in the same order as Save().
	     @param saveFile [EN] Savegame reader provided by the save system.
	                     [RU] Объект чтения сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_Slider::Restore: читает базовое ограничение, затем axis,
	     offset, relAxis в том же порядке, что и Save().
	====================
*/
void idAFConstraint_Slider::Restore( idRestoreGame *saveFile ) {
	idAFConstraint::Restore( saveFile );
	saveFile->ReadVec3( axis );
	saveFile->ReadVec3( offset );
	saveFile->ReadMat3( relAxis );
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_Line.
	     A line constraint would allow 4 degrees of freedom: body1 stays on a
	     line relative to body2 (2 translational rows) while its orientation is
	     completely free (3 rotational DOF). In the original code it is declared
	     but NOT implemented: every method only executes
	     "assert( 0 ); // FIXME: implement".
	[RU] Обзор раздела: idAFConstraint_Line.
	     Линейное ограничение должно давать 4 степени свободы: body1 остаётся на
	     прямой относительно body2 (2 поступательные строки), а ориентация
	     полностью свободна (3 вращательные степени свободы). В оригинальном коде
	     оно объявлено, но НЕ реализовано: каждый метод содержит только
	     "assert( 0 ); // FIXME: implement".
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_Line
//
//===============================================================

/*
================
idAFConstraint_Line::idAFConstraint_Line
================
*/
/*
	====================
	[EN] idAFConstraint_Line: constructor. Should set up a 4-DOF line constraint
	     (body1 lies on a line relative to body2, orientation free). Original
	     code: unimplemented stub (assert( 0 )).
	     @param name [EN] Constraint name (unused in the stub).
	                 [RU] Имя ограничения (в заглушке не используется).
	     @param body1 [EN] First constrained body (unused in the stub).
	                  [RU] Первое ограничиваемое тело (в заглушке не используется).
	     @param body2 [EN] Second constrained body or NULL for world/master.
	                  [RU] Второе тело или NULL для мира/мастера.
	[RU] idAFConstraint_Line: конструктор. Должен настраивать линейное
	     ограничение с 4 степенями свободы (body1 лежит на прямой относительно
	     body2, ориентация свободна). Оригинал — заглушка (assert( 0 )).
	====================
*/
idAFConstraint_Line::idAFConstraint_Line( const idStr &name, idAFBody *body1, idAFBody *body2 ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_Line::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_Line::Evaluate: should build the line constraint rows.
	     Original code: unimplemented stub (assert( 0 )).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s.
	                        [RU] Обратный шаг физики 1/dt в 1/с.
	[RU] idAFConstraint_Line::Evaluate: должен строить строки линейного
	     ограничения. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_Line::Evaluate( float invTimeStep ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_Line::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_Line::ApplyFriction: should apply friction along the
	     line. Original code: unimplemented stub (assert( 0 )).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s.
	                        [RU] Обратный шаг физики 1/dt в 1/с.
	[RU] idAFConstraint_Line::ApplyFriction: должен применять трение вдоль
	     прямой. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_Line::ApplyFriction( float invTimeStep ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_Line::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_Line::Translate: should translate the world-side line
	     geometry. Original code: unimplemented stub (assert( 0 )).
	     @param translation [EN] World-space translation vector.
	                        [RU] Вектор переноса в мировых координатах.
	[RU] idAFConstraint_Line::Translate: должен переносить мировую геометрию
	     прямой. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_Line::Translate( const idVec3 &translation ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_Line::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_Line::Rotate: should rotate the world-side line geometry.
	     Original code: unimplemented stub (assert( 0 )).
	     @param rotation [EN] World-space rotation.
	                     [RU] Поворот в мировых координатах.
	[RU] idAFConstraint_Line::Rotate: должен поворачивать мировую геометрию
	     прямой. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_Line::Rotate( const idRotation &rotation ) {
	assert( 0 );	// FIXME: implement
}

/*
================
idAFConstraint_Line::DebugDraw
================
*/
/*
	====================
	[EN] idAFConstraint_Line::DebugDraw: should draw the line constraint for
	     debugging. Original code: unimplemented stub (assert( 0 )).
	[RU] idAFConstraint_Line::DebugDraw: должен рисовать линейное ограничение для
	     отладки. Оригинал — заглушка (assert( 0 )).
	====================
*/
void idAFConstraint_Line::DebugDraw( void ) {
	assert( 0 );	// FIXME: implement
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_Plane.
	     A plane constraint is a 5-DOF constraint: it keeps an anchor point of
	     body1 on a plane fixed to body2 (or the world) while leaving body1's
	     orientation completely free and letting it slide anywhere in the plane.
	     It needs only 1 constraint row: the signed distance from body1's anchor
	     to the plane is driven to zero along the plane normal. Fields:
	     anchor1 — plane anchor point in body1 local space; anchor2 — plane
	     anchor point in body2 local space (world space if body2 == NULL);
	     planeNormal — plane normal in body2 local space (world space if body2 ==
	     NULL). Unlike a Contact, the plane constraint is bilateral by default
	     (lo/hi stay at the base-class -inf/+inf), so it can push as well as pull
	     body1 toward the plane. There is no friction. SetPlane() must be called
	     after construction.
	[RU] Обзор раздела: idAFConstraint_Plane.
	     Ограничение плоскости — ограничение с 5 степенями свободы: оно держит
	     якорную точку body1 на плоскости, закреплённой на body2 (или мире),
	     оставляя ориентацию body1 полностью свободной и позволяя скользить по
	     плоскости куда угодно. Нужна всего 1 строка ограничения: знаковое
	     расстояние от якоря body1 до плоскости сводится к нулю вдоль нормали
	     плоскости. Поля: anchor1 — якорная точка плоскости в локальном
	     пространстве body1; anchor2 — якорная точка плоскости в локальном
	     пространстве body2 (мировом, если body2 == NULL); planeNormal — нормаль
	     плоскости в локальном пространстве body2 (мировом, если body2 == NULL).
	     В отличие от Contact, ограничение плоскости по умолчанию двустороннее
	     (lo/hi остаются базовыми -inf/+inf), поэтому оно может и толкать, и
	     тянуть body1 к плоскости. Трения нет. После конструктора обязательно
	     вызвать SetPlane().
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_Plane
//
//===============================================================

/*
================
idAFConstraint_Plane::idAFConstraint_Plane
================
*/
/*
	====================
	[EN] idAFConstraint_Plane: constructor. Asserts body1 is non-NULL, sets type
	     CONSTRAINT_PLANE, InitSize(1) (one constraint row), allowPrimary = true,
	     noCollision = true. Note: anchor1, anchor2 and planeNormal are NOT
	     initialized here in the original code; call SetPlane() before using the
	     constraint.
	     @param name [EN] Constraint name (debug/saves).
	                 [RU] Имя ограничения (отладка/сохранения).
	     @param body1 [EN] Body constrained to the plane (asserted non-NULL).
	                  [RU] Тело, удерживаемое на плоскости (проверяется на
	                  не-NULL).
	     @param body2 [EN] Body owning the plane, or NULL for a world-fixed plane.
	                  [RU] Тело, которому принадлежит плоскость, или NULL для
	                  плоскости, закреплённой в мире.
	[RU] idAFConstraint_Plane: конструктор. Проверяет, что body1 не NULL, задаёт
	     тип CONSTRAINT_PLANE, InitSize(1) (одна строка ограничения),
	     allowPrimary = true, noCollision = true. Примечание: anchor1, anchor2 и
	     planeNormal в оригинале здесь НЕ инициализируются; перед использованием
	     ограничения нужно вызвать SetPlane().
	====================
*/
idAFConstraint_Plane::idAFConstraint_Plane( const idStr &name, idAFBody *body1, idAFBody *body2 ) {
	assert( body1 );
	type = CONSTRAINT_PLANE;
	this->name = name;
	this->body1 = body1;
	this->body2 = body2;
	InitSize( 1 );
	fl.allowPrimary = true;
	fl.noCollision = true;
}

/*
================
idAFConstraint_Plane::SetPlane
================
*/
/*
	====================
	[EN] idAFConstraint_Plane::SetPlane: defines the constraint plane by one
	     world-space point (anchor) and its world-space normal vector. The point
	     is converted to body1-local coordinates (anchor1). If body2 exists, the
	     point and the normal are also converted to body2-local coordinates
	     (anchor2, planeNormal); otherwise anchor2 and planeNormal store the
	     world-space point and normal directly and follow world Translate()/
	     Rotate() calls. The normal is not normalized here in the original code,
	     so pass a unit vector (the constraint row's magnitude scales with it).
	     @param normal [EN] Plane normal direction in world space (expected unit
	                  length; not normalized internally).
	                  [RU] Направление нормали плоскости в мировых координатах
	                  (ожидается единичная длина; внутри не нормализуется).
	     @param anchor [EN] Any point lying on the plane, in world coordinates
	                  (world units).
	                  [RU] Любая точка на плоскости в мировых координатах
	                  (мировые единицы).
	[RU] idAFConstraint_Plane::SetPlane: задаёт плоскость ограничения одной точкой
	     (anchor) и вектором нормали в мировых координатах. Точка переводится в
	     локальные координаты body1 (anchor1). При наличии body2 точка и нормаль
	     также переводятся в локальные координаты body2 (anchor2, planeNormal);
	     иначе anchor2 и planeNormal хранят мировые точку и нормаль напрямую и
	     обновляются при мировых Translate()/Rotate(). Нормаль в оригинале здесь
	     не нормализуется, поэтому передавайте единичный вектор (от его длины
	     зависит масштаб строки ограничения).
	====================
*/
void idAFConstraint_Plane::SetPlane( const idVec3 &normal, const idVec3 &anchor ) {
	// [EN] Existing note: convert the world-space plane anchor into body1-local coordinates (relative to body1's centre of mass and axes).
	// [RU] Пояснение к существующей заметке: переводим мировую точку плоскости в локальные координаты body1 (относительно центра масс и осей body1).
	// get anchor relative to center of mass of body1
	anchor1 = ( anchor - body1->GetWorldOrigin() ) * body1->GetWorldAxis().Transpose();
	if ( body2 ) {
		// [EN] Existing note: convert the plane anchor into body2-local coordinates and the world-space normal into body2-local axes.
		// [RU] Пояснение к существующей заметке: переводим точку плоскости в локальные координаты body2, а мировую нормаль — в оси body2.
		// get anchor relative to center of mass of body2
		anchor2 = ( anchor - body2->GetWorldOrigin() ) * body2->GetWorldAxis().Transpose();
		planeNormal = normal * body2->GetWorldAxis().Transpose();
	}
	else {
		// [EN] No body2: plane anchor and normal are stored directly in world space.
		// [RU] Нет body2: точка плоскости и нормаль хранятся прямо в мировом пространстве.
		anchor2 = anchor;
		planeNormal = normal;
	}
}

/*
================
idAFConstraint_Plane::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_Plane::Evaluate: builds the single plane constraint row
	     for this step. master = body2 or physics->GetMasterBody() (NULL means
	     static world). a1 = body1 anchor in world space; a2 = plane anchor in
	     world space; normal = plane normal in world space. For body1:
	     p = a1 - body1 origin (lever arm from centre of mass to the anchor) and
	     the 6-vector row is [normal, p x normal] (linear + angular coupling).
	     If body2 exists, an opposite row [-normal, (a1 - body2 origin) x -normal]
	     is stored in J2. c1[0] = -(invTimeStep * ERROR_REDUCTION) *
	     (a1 . normal - a2 . normal): the signed distance of body1's anchor from
	     the plane along the normal, turned into a correcting velocity; clamped
	     to +/- ERROR_REDUCTION_MAX.
	     Note: compared to Contact, lo/hi are left at the base defaults
	     (-inf, +inf) so the constraint is bilateral (it may also pull).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s.
	                        [RU] Обратный шаг физики 1/dt в 1/с.
	[RU] idAFConstraint_Plane::Evaluate: строит единственную строку ограничения
	     плоскости на этот шаг. master = body2 или physics->GetMasterBody() (NULL
	     означает статичный мир). a1 — якорь body1 в мировых координатах; a2 —
	     точка плоскости в мировых координатах; normal — нормаль плоскости в
	     мировых координатах. Для body1: p = a1 - origin body1 (плечо от центра
	     масс до якоря), строка 6-вектора [normal, p x normal] (связь линейной и
	     угловой частей). При наличии body2 противоположная строка
	     [-normal, (a1 - origin body2) x -normal] пишется в J2.
	     c1[0] = -(invTimeStep * ERROR_REDUCTION) * (a1 . normal - a2 . normal) —
	     знаковое расстояние якоря body1 до плоскости вдоль нормали, превращённое
	     в корректирующую скорость; ограничивается +/- ERROR_REDUCTION_MAX.
	     Примечание: по сравнению с Contact, lo/hi остаются базовыми (-inf, +inf),
	     поэтому ограничение двустороннее (может и тянуть).
	====================
*/
void idAFConstraint_Plane::Evaluate( float invTimeStep ) {
	// [EN] Locals: a1 — body1 anchor in world space; a2 — plane anchor in world space; normal — plane normal in world space; p — lever arm (point minus body origin) used to build the angular part of the row; v — temporary 6-vector holding one Jacobian row [linear, angular]; master — body2 or AF master (NULL = world).
	// [RU] Локальные переменные: a1 — якорь body1 в мировом пространстве; a2 — точка плоскости в мировом пространстве; normal — нормаль плоскости в мировом пространстве; p — плечо (точка минус origin тела) для угловой части строки; v — временный 6-вектор одной строки Якоби [линейная, угловая части]; master — body2 или мастер AF (NULL = мир).
	idVec3 a1, a2, normal, p;
	idVec6 v;
	idAFBody *master;

	// [EN] Second side: body2 has priority, otherwise the AF master body; NULL means the plane is fixed in the world.
	// [RU] Вторая сторона: приоритет у body2, иначе мастер-тело AF; NULL означает плоскость, закреплённую в мире.
	master = body2 ? body2 : physics->GetMasterBody();

	// [EN] Transform the anchors and the normal into world space: a1 from body1 local, a2/normal from the master body local space if a master exists, otherwise a2/normal are already in world coordinates.
	// [RU] Переводим якоря и нормаль в мировое пространство: a1 из локального пространства body1, a2/normal из локального пространства мастера при его наличии, иначе a2/normal уже в мировых координатах.
	a1 = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
	if ( master ) {
		a2 = master->GetWorldOrigin() + anchor2 * master->GetWorldAxis();
		normal = planeNormal * master->GetWorldAxis();
	}
	else {
		a2 = anchor2;
		normal = planeNormal;
	}

	// [EN] Build the body1 Jacobian row: p is the lever arm from body1's centre of mass to its anchor point in world space; v = [normal, p x normal] couples a normal correction force with the torque it produces about the centre of mass. J1 is 1x6.
	// [RU] Строим строку Якоби для body1: p — плечо от центра масс body1 до его якорной точки в мировом пространстве; v = [normal, p x normal] связывает корректирующую силу вдоль нормали с создаваемым ей моментом относительно центра масс. J1 имеет размер 1x6.
	p = a1 - body1->GetWorldOrigin();
	v.SubVec3(0) = normal;
	v.SubVec3(1) = p.Cross( normal );
	J1.Set( 1, 6, v.ToFloatPtr() );

	// [EN] If body2 exists, build its opposite row from the same world point a1 relative to body2's origin: v = [-normal, p x (-normal)], stored in J2 (1x6). Without body2 J2 stays zero from InitSize.
	// [RU] Если body2 есть, строим его противоположную строку из той же мировой точки a1 относительно origin body2: v = [-normal, p x (-normal)], записывается в J2 (1x6). Без body2 J2 остаётся нулевой после InitSize.
	if ( body2 ) {
		p = a1 - body2->GetWorldOrigin();
		v.SubVec3(0) = -normal;
		v.SubVec3(1) = p.Cross( -normal );
		J2.Set( 1, 6, v.ToFloatPtr() );
	}

	// [EN] Signed distance error: (a1 - a2) . normal is how far body1's anchor is from the plane along the normal; multiplied by -(invTimeStep * ERROR_REDUCTION) it becomes the target relative velocity that closes the gap. Clamped to +/- ERROR_REDUCTION_MAX below. Because bounds remain bilateral (lo=-inf, hi=+inf from the base constructor), the plane can also pull body1 back when it is on the negative side.
	// [RU] Ошибка знакового расстояния: (a1 - a2) . normal — насколько якорь body1 удалён от плоскости вдоль нормали; умножение на -(invTimeStep * ERROR_REDUCTION) даёт целевую относительную скорость, закрывающую разрыв. Ниже ограничивается +/- ERROR_REDUCTION_MAX. Границы остаются двусторонними (lo=-inf, hi=+inf из базового конструктора), поэтому плоскость может и подтягивать body1 с отрицательной стороны.
	c1[0] = -( invTimeStep * ERROR_REDUCTION ) * (a1 * normal - a2 * normal);

	c1.Clamp( -ERROR_REDUCTION_MAX, ERROR_REDUCTION_MAX );
}

/*
================
idAFConstraint_Plane::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_Plane::ApplyFriction: intentionally empty — the plane
	     constraint has no friction model ("no friction"); body1 slides freely
	     in the plane.
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_Plane::ApplyFriction: намеренно пусто — у ограничения
	     плоскости нет модели трения; body1 свободно скользит по плоскости.
	====================
*/
void idAFConstraint_Plane::ApplyFriction( float invTimeStep ) {
	// [EN] Existing note "no friction": no tangential friction is applied to the plane constraint.
	// [RU] Пояснение к заметке "no friction": к ограничению плоскости касательное трение не применяется.
	// no friction
}

/*
================
idAFConstraint_Plane::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_Plane::Translate: when the plane is attached to the world
	     (body2 == NULL), shift the stored world-space plane anchor anchor2 by
	     the translation. The plane normal and the body1-local anchor1 are
	     unaffected. With body2 the plane follows body2 automatically.
	     @param translation [EN] World-space translation vector (world units).
	                        [RU] Вектор переноса в мировых координатах (мировые
	                        единицы).
	[RU] idAFConstraint_Plane::Translate: когда плоскость привязана к миру
	     (body2 == NULL), сдвигает хранимую мировую точку плоскости anchor2 на
	     величину переноса. Нормаль плоскости и локальный для body1 anchor1 не
	     затрагиваются. При наличии body2 плоскость следует за body2 сама.
	====================
*/
void idAFConstraint_Plane::Translate( const idVec3 &translation ) {
	if ( !body2 ) {
		anchor2 += translation;
	}
}

/*
================
idAFConstraint_Plane::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_Plane::Rotate: when the plane is attached to the world
	     (body2 == NULL), rotate the stored world-space anchor anchor2 around the
	     world origin and rotate the stored world-space plane normal planeNormal
	     by the rotation matrix. With body2 the plane is stored in body2-local
	     space and rotates with body2 automatically.
	     @param rotation [EN] World-space rotation (idRotation, angle in degrees).
	                     [RU] Поворот в мировых координатах (idRotation, угол в
	                     градусах).
	[RU] idAFConstraint_Plane::Rotate: когда плоскость привязана к миру (body2 ==
	     NULL), поворачивает хранимую мировую точку anchor2 вокруг начала
	     координат и мировую нормаль planeNormal матрицей поворота. При наличии
	     body2 плоскость хранится в локальном пространстве body2 и вращается
	     вместе с ним автоматически.
	====================
*/
void idAFConstraint_Plane::Rotate( const idRotation &rotation ) {
	if ( !body2 ) {
		anchor2 *= rotation;
		planeNormal *= rotation.ToMat3();
	}
}

/*
================
idAFConstraint_Plane::DebugDraw
================
*/
/*
	====================
	[EN] idAFConstraint_Plane::DebugDraw: visualizes the plane constraint from
	     the body1 anchor: normal.NormalVectors(right, up) yields two orthogonal
	     unit vectors inside the plane; all three vectors are scaled by 4 world
	     units; two cyan lines along +/-right and +/-up draw a cross in the plane
	     and a cyan arrow shows the plane normal. Debug only (gameRenderWorld).
	[RU] idAFConstraint_Plane::DebugDraw: визуализирует ограничение плоскости от
	     якоря body1: normal.NormalVectors(right, up) даёт два ортогональных
	     единичных вектора в плоскости; все три вектора масштабируются на 4
	     мировые единицы; две голубые линии вдоль +/-right и +/-up рисуют крест в
	     плоскости, а голубая стрелка показывает нормаль плоскости. Только
	     отладка (gameRenderWorld).
	====================
*/
void idAFConstraint_Plane::DebugDraw( void ) {
	// [EN] Locals: a1 — plane anchor on body1 in world space; normal — plane normal in world space (later scaled by 4); right, up — two unit vectors lying in the plane, perpendicular to normal and to each other; master — body2 or AF master (NULL = world).
	// [RU] Локальные переменные: a1 — якорь плоскости на body1 в мировом пространстве; normal — нормаль плоскости в мире (позже умножается на 4); right, up — два единичных вектора в плоскости, перпендикулярные нормали и друг другу; master — body2 или мастер AF (NULL = мир).
	idVec3 a1, normal, right, up;
	idAFBody *master;

	master = body2 ? body2 : physics->GetMasterBody();

	a1 = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
	if ( master ) {
		normal = planeNormal * master->GetWorldAxis();
	}
	else {
		normal = planeNormal;
	}
	// [EN] Build two tangent directions in the plane, scale the normal/right/up vectors to 4 world units and draw a cyan cross (two lines) plus a cyan normal arrow at the anchor point.
	// [RU] Строим два касательных направления в плоскости, масштабируем векторы normal/right/up до 4 мировых единиц и рисуем голубой крест (две линии) и голубую стрелку нормали в якорной точке.
	normal.NormalVectors( right, up );
	normal *= 4.0f;
	right *= 4.0f;
	up *= 4.0f;

	gameRenderWorld->DebugLine( colorCyan, a1 - right, a1 + right );
	gameRenderWorld->DebugLine( colorCyan, a1 - up, a1 + up );
	gameRenderWorld->DebugArrow( colorCyan, a1, a1 + normal, 1 );
}

/*
================
idAFConstraint_Plane::Save
================
*/
/*
	====================
	[EN] idAFConstraint_Plane::Save: writes the base constraint (type) followed
	     by anchor1, anchor2 and planeNormal (three idVec3 values).
	     @param saveFile [EN] Savegame writer provided by the save system.
	                     [RU] Объект записи сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_Plane::Save: записывает базовое ограничение (тип), затем
	     anchor1, anchor2 и planeNormal (три idVec3).
	====================
*/
void idAFConstraint_Plane::Save( idSaveGame *saveFile ) const {
	idAFConstraint::Save( saveFile );
	saveFile->WriteVec3( anchor1 );
	saveFile->WriteVec3( anchor2 );
	saveFile->WriteVec3( planeNormal );
}

/*
================
idAFConstraint_Plane::Restore
================
*/
/*
	====================
	[EN] idAFConstraint_Plane::Restore: reads the base constraint, then anchor1,
	     anchor2 and planeNormal in the same order as Save().
	     @param saveFile [EN] Savegame reader provided by the save system.
	                     [RU] Объект чтения сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_Plane::Restore: читает базовое ограничение, затем
	     anchor1, anchor2 и planeNormal в том же порядке, что и Save().
	====================
*/
void idAFConstraint_Plane::Restore( idRestoreGame *saveFile ) {
	idAFConstraint::Restore( saveFile );
	saveFile->ReadVec3( anchor1 );
	saveFile->ReadVec3( anchor2 );
	saveFile->ReadVec3( planeNormal );
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_Spring.
	     A spring connection between an anchor on body1 and an anchor on body2
	     (or the master body / static world). Unlike the rigid joints above, the
	     main spring effect is applied as an EXTERNAL FORCE in Evaluate() via
	     idAFBody::AddForce (equal and opposite on master/body2), with a
	     quadratic force law separately for stretching and compression plus
	     velocity damping. The constraint machinery (one row J1/J2) is used only
	     when the length exceeds the optional min/max limits; without limits the
	     Jacobian matrices are resized to zero rows. It allows 6 DOF (or 5 when
	     a limit is active, as documented in the header) and fl.allowPrimary is
	     false. Fields: anchors in local space, kstretch/kcompress (spring
	     constants for extension/compression), damping, restLength, minLength,
	     maxLength (all lengths in world units). No friction.
	[RU] Обзор раздела: idAFConstraint_Spring.
	     Пружинная связь между якорем на body1 и якорем на body2 (или мастер-теле
	     / статичном мире). В отличие от жёстких шарниров выше, основной эффект
	     пружины прикладывается как ВНЕШНЯЯ СИЛА в Evaluate() через
	     idAFBody::AddForce (равная и противоположная мастеру/body2), с
	     квадратичным законом силы отдельно для растяжения и сжатия и с
	     демпфированием по скорости. Аппарат ограничений (одна строка J1/J2)
	     используется только при выходе длины за необязательные пределы min/max;
	     без пределов матрицы Якоби обнуляются до нуля строк. Даёт 6 степеней
	     свободы (или 5 при активном пределе, как указано в заголовке),
	     fl.allowPrimary = false. Поля: якоря в локальных пространствах,
	     kstretch/kcompress (коэффициенты жёсткости при растяжении/сжатии),
	     damping (демпфирование), restLength, minLength, maxLength (длины в
	     мировых единицах). Трения нет.
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_Spring
//
//===============================================================

/*
================
idAFConstraint_Spring::idAFConstraint_Spring
================
*/
/*
	====================
	[EN] idAFConstraint_Spring: constructor. Asserts body1 is non-NULL; sets
	     type CONSTRAINT_SPRING, InitSize(1), allowPrimary = false (springs are
	     not primary constraints; their limit row is added as an auxiliary/frame
	     constraint), and default parameters: kstretch = kcompress = damping =
	     1.0f, restLength = minLength = maxLength = 0.0f. Game code normally
	     calls SetAnchor(), SetSpring() and optionally SetLimit() after creation.
	     @param name [EN] Constraint name (debug/saves).
	                 [RU] Имя ограничения (отладка/сохранения).
	     @param body1 [EN] Body whose anchor is pulled (asserted non-NULL).
	                  [RU] Тело, якорь которого притягивается (проверяется на
	                  не-NULL).
	     @param body2 [EN] Other body, or NULL for master body / static world.
	                  [RU] Второе тело или NULL для мастер-тела / статичного мира.
	[RU] idAFConstraint_Spring: конструктор. Проверяет, что body1 не NULL; задаёт
	     тип CONSTRAINT_SPRING, InitSize(1), allowPrimary = false (пружины не
	     являются основными ограничениями; их строка предела добавляется как
	     вспомогательное ограничение) и параметры по умолчанию:
	     kstretch = kcompress = damping = 1.0f, restLength = minLength =
	     maxLength = 0.0f. Обычно после создания игра вызывает SetAnchor(),
	     SetSpring() и при необходимости SetLimit().
	====================
*/
idAFConstraint_Spring::idAFConstraint_Spring( const idStr &name, idAFBody *body1, idAFBody *body2 ) {
	assert( body1 );
	type = CONSTRAINT_SPRING;
	this->name = name;
	this->body1 = body1;
	this->body2 = body2;
	InitSize( 1 );
	fl.allowPrimary = false;
	// [EN] Default spring parameters: unit stiffness for both directions and unit damping; all lengths (rest, min, max) start at 0.0 until SetSpring/SetLimit are called. A min/max length of 0 means "disabled" in Evaluate.
	// [RU] Параметры пружины по умолчанию: единичная жёсткость для обоих направлений и единичное демпфирование; все длины (rest, min, max) равны 0.0 до вызовов SetSpring/SetLimit. В Evaluate значения min/max 0 означают «отключено».
	kstretch = kcompress = damping = 1.0f;
	minLength = maxLength = restLength = 0.0f;
}

/*
================
idAFConstraint_Spring::SetAnchor
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::SetAnchor: sets both spring attachment points
	     from world-space positions. worldAnchor1 is converted to body1-local
	     coordinates (anchor1). If body2 exists, worldAnchor2 is converted to
	     body2-local coordinates (anchor2); otherwise anchor2 stores worldAnchor2
	     directly in world space and follows world Translate()/Rotate() calls.
	     @param worldAnchor1 [EN] Spring attachment point on body1 in world
	                        coordinates (world units).
	                        [RU] Точка крепления пружины на body1 в мировых
	                        координатах (мировые единицы).
	     @param worldAnchor2 [EN] Spring attachment point on body2 (or fixed world
	                        point) in world coordinates (world units).
	                        [RU] Точка крепления пружины на body2 (или
	                        неподвижная точка мира) в мировых координатах.
	[RU] idAFConstraint_Spring::SetAnchor: задаёт обе точки крепления пружины
	     по их мировым положениям. worldAnchor1 переводится в локальные
	     координаты body1 (anchor1). При наличии body2 worldAnchor2 переводится в
	     локальные координаты body2 (anchor2); иначе anchor2 хранит worldAnchor2
	     прямо в мировом пространстве и обновляется при мировых
	     Translate()/Rotate().
	====================
*/
void idAFConstraint_Spring::SetAnchor( const idVec3 &worldAnchor1, const idVec3 &worldAnchor2 ) {
	// [EN] Existing note: convert worldAnchor1 into body1-local coordinates relative to body1's centre of mass.
	// [RU] Пояснение к существующей заметке: переводим worldAnchor1 в локальные координаты body1 относительно центра масс body1.
	// get anchor relative to center of mass of body1
	anchor1 = ( worldAnchor1 - body1->GetWorldOrigin() ) * body1->GetWorldAxis().Transpose();
	if ( body2 ) {
		// [EN] Existing note: convert worldAnchor2 into body2-local coordinates relative to body2's centre of mass.
		// [RU] Пояснение к существующей заметке: переводим worldAnchor2 в локальные координаты body2 относительно центра масс body2.
		// get anchor relative to center of mass of body2
		anchor2 = ( worldAnchor2 - body2->GetWorldOrigin() ) * body2->GetWorldAxis().Transpose();
	}
	else {
		anchor2 = worldAnchor2;
	}
}

/*
================
idAFConstraint_Spring::SetSpring
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::SetSpring: configures the spring force law and
	     rest length. The force law in Evaluate() is quadratic, not Hooke's law:
	     when stretched (length > restLength) the force magnitude is
	     (length - restLength)^2 * kstretch - dampingForce; when compressed it is
	     (restLength - length)^2 * kcompress - dampingForce. Passing 0 for
	     kstretch or kcompress disables force generation in that direction
	     (the spring goes slack). Damping is the coefficient of the term
	     proportional to relative speed along the spring axis divided by length.
	     @param stretch [EN] Stiffness coefficient when the spring is longer than
	                    restLength (>= 0; asserted). Units: force / length^2 due
	                    to the squared displacement.
	                    [RU] Коэффициент жёсткости при длине больше restLength
	                    (>= 0; проверяется assert). Единицы: сила / длина^2 из-за
	                    квадрата смещения.
	     @param compress [EN] Stiffness coefficient when the spring is shorter
	                     than restLength (>= 0; asserted), same quadratic units.
	                     [RU] Коэффициент жёсткости при длине меньше restLength
	                     (>= 0; проверяется assert), те же квадратичные единицы.
	     @param damping [EN] Damping coefficient (>= 0 by convention; no assert
	                    here) that removes energy depending on relative velocity
	                    along the spring.
	                    [RU] Коэффициент демпфирования (по соглашению >= 0;
	                    здесь не проверяется) — гасит энергию в зависимости от
	                    относительной скорости вдоль пружины.
	     @param restLength [EN] Rest length of the spring in world units (>= 0;
	                     asserted). No spring force is produced at this length.
	                     [RU] Длина пружины в покое в мировых единицах (>= 0;
	                     проверяется assert). При этой длине сила пружины равна
	                     нулю.
	[RU] idAFConstraint_Spring::SetSpring: задаёт закон силы пружины и длину покоя.
	     Закон силы в Evaluate() квадратичный, а не закон Гука: при растяжении
	     (length > restLength) модуль силы равен
	     (length - restLength)^2 * kstretch - dampingForce; при сжатии —
	     (restLength - length)^2 * kcompress - dampingForce. Передача 0 в
	     kstretch или kcompress отключает силу в этом направлении (пружина
	     «провисает»). Демпфирование — коэффициент члена, пропорционального
	     относительной скорости вдоль оси пружины, делённой на длину.
	====================
*/
void idAFConstraint_Spring::SetSpring( const float stretch, const float compress, const float damping, const float restLength ) {
	assert( stretch >= 0.0f && compress >= 0.0f && restLength >= 0.0f );
	this->kstretch = stretch;
	this->kcompress = compress;
	this->damping = damping;
	this->restLength = restLength;
}

/*
================
idAFConstraint_Spring::SetLimit
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::SetLimit: sets optional minimum and maximum
	     spring lengths. In Evaluate(): a min limit is active when
	     length < minLength (0 disables it for positive lengths, but note the
	     check has no "> 0" guard, so minLength == 0 simply never triggers);
	     a max limit is active only if maxLength > 0.0f and length > maxLength
	     (0 disables the max limit). When a limit is violated a unilateral
	     constraint row (lo[0] = 0) is added to stop further stretching or
	     compression. Asserts non-negative values and maxLength >= minLength.
	     @param minLength [EN] Minimum allowed spring length in world units
	                   (>= 0).
	                   [RU] Минимально допустимая длина пружины в мировых
	                   единицах (>= 0).
	     @param maxLength [EN] Maximum allowed spring length in world units
	                   (>= minLength; 0 disables the maximum limit).
	                   [RU] Максимально допустимая длина пружины в мировых
	                   единицах (>= minLength; 0 отключает верхний предел).
	[RU] idAFConstraint_Spring::SetLimit: задаёт необязательные минимальную и
	     максимальную длины пружины. В Evaluate(): нижний предел активен при
	     length < minLength (0 отключает его для положительных длин, хотя в
	     проверке нет условия "> 0", поэтому minLength == 0 просто никогда не
	     срабатывает); верхний предел активен только если maxLength > 0.0f и
	     length > maxLength (0 отключает верхний предел). При нарушении предела
	     добавляется односторонняя строка ограничения (lo[0] = 0), запрещающая
	     дальнейшее растяжение или сжатие. Проверяет неотрицательность значений и
	     maxLength >= minLength.
	====================
*/
void idAFConstraint_Spring::SetLimit( const float minLength, const float maxLength ) {
	assert( minLength >= 0.0f && maxLength >= 0.0f && maxLength >= minLength );
	this->minLength = minLength;
	this->maxLength = maxLength;
}

/*
================
idAFConstraint_Spring::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::Evaluate: updates the spring every physics step.
	     Steps:
	     1) master = body2 or physics->GetMasterBody(); NULL means the second
	        anchor is fixed in the world.
	     2) a1/a2 are the two anchor points in world space; velocity1/velocity2
	        are the point velocities of the bodies at those anchors (zero for the
	        static world).
	     3) force = a2 - a1 (unnormalized vector from body1 anchor to the other),
	        d = force . force (squared distance). dampingForce =
	        damping * |(velocity2 - velocity1) . force| / d (0 if d == 0): the
	        Fabs() means damping always reduces the spring force magnitude
	        regardless of whether the anchors approach or separate.
	     4) length = force.Normalize(): now length is the distance in world units
	        and force is the unit direction from a1 to a2.
	     5) If length > restLength and kstretch > 0: springForce = force *
	        ((length - restLength)^2 * kstretch - dampingForce), added to body1 at
	        a1 and reversed on the master at a2. If length <= restLength and
	        kcompress > 0: springForce = force * -((restLength - length)^2 *
	        kcompress - dampingForce), pushing body1 away from a2.
	     6) Limits: if length < minLength (min limit) the direction is flipped
	        (force = -force) and error = minLength - length; else if maxLength > 0
	        and length > maxLength (max limit) error = length - maxLength; else no
	        limit. When limited, one unilateral constraint row (lo[0] = 0) is built
	        for body1 (and body2 if present) with c1[0] =
	        -(invTimeStep * ERROR_REDUCTION) * error; otherwise both Jacobians are
	        resized to 0 rows. c1 is clamped to +/- ERROR_REDUCTION_MAX at the end.
	     Note: the main spring force is an external force (affects acceleration);
	     only limits go through the LCP constraint row. Using ERROR_REDUCTION
	     (0.5) rather than LIMIT_ERROR_REDUCTION for limits is original behavior.
	     With body2 == NULL but a master present, the spring force is applied to
	     the master too, while the limit row only constrains body1 (J2 is not set).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s; scales
	                        the limit error correction.
	                        [RU] Обратный шаг физики 1/dt в 1/с; масштабирует
	                        коррекцию ошибки предела.
	[RU] idAFConstraint_Spring::Evaluate: обновляет пружину каждый шаг физики.
	     Шаги: 1) master = body2 или physics->GetMasterBody(); NULL означает, что
	     второй якорь закреплён в мире. 2) a1/a2 — точки якорей в мировом
	     пространстве; velocity1/velocity2 — скорости точек тел в этих якорях
	     (ноль для статичного мира). 3) force = a2 - a1 (ненормированный вектор
	     от якоря body1 ко второму), d = force . force (квадрат расстояния).
	     dampingForce = damping * |(velocity2 - velocity1) . force| / d (0 при
	     d == 0): из-за Fabs() демпфирование всегда уменьшает модуль силы пружины,
	     независимо от того, сближаются якоря или расходятся.
	     4) length = force.Normalize(): теперь length — расстояние в мировых
	     единицах, а force — единичное направление от a1 к a2. 5) Если
	     length > restLength и kstretch > 0: springForce = force * ((length -
	     restLength)^2 * kstretch - dampingForce), прикладывается к body1 в a1 и
	     с обратным знаком к мастеру в a2. Если length <= restLength и
	     kcompress > 0: springForce = force * -((restLength - length)^2 *
	     kcompress - dampingForce), толкает body1 прочь от a2. 6) Пределы: при
	     length < minLength (нижний предел) направление переворачивается
	     (force = -force), error = minLength - length; иначе при maxLength > 0 и
	     length > maxLength (верхний предел) error = length - maxLength; иначе
	     предела нет. При срабатывании предела строится одна односторонняя
	     строка ограничения (lo[0] = 0) для body1 (и body2 при наличии) с
	     c1[0] = -(invTimeStep * ERROR_REDUCTION) * error; иначе обе матрицы Якоби
	     обнуляются до 0 строк. В конце c1 ограничивается +/- ERROR_REDUCTION_MAX.
	     Примечание: основная сила пружины — внешняя сила (влияет на ускорение);
	     через строку LCP идут только пределы. Использование ERROR_REDUCTION (0.5)
	     вместо LIMIT_ERROR_REDUCTION для пределов — особенность оригинала. При
	     body2 == NULL, но наличии мастера сила пружины прикладывается и к
	     мастеру, а строка предела ограничивает только body1 (J2 не задаётся).
	====================
*/
void idAFConstraint_Spring::Evaluate( float invTimeStep ) {
	// [EN] Locals: a1, a2 — world positions of the spring anchors on body1 and body2/master/world; velocity1, velocity2 — point velocities at those anchors; force — first a2 - a1, then normalized to the unit direction a1->a2; v1, v2 — temporary 6-vectors for the limit constraint rows; d — squared distance between anchors; dampingForce — scalar damping term; length — distance between anchors (world units); error — amount by which a min/max limit is violated; limit — true if a limit row must be built; master — second side body (body2 or AF master, NULL = world).
	// [RU] Локальные переменные: a1, a2 — мировые положения якорей пружины на body1 и body2/мастере/мире; velocity1, velocity2 — скорости точек в этих якорях; force — сначала a2 - a1, затем нормируется в единичное направление a1->a2; v1, v2 — временные 6-векторы строк ограничения пределов; d — квадрат расстояния между якорями; dampingForce — скалярный член демпфирования; length — расстояние между якорями (мировые единицы); error — величина нарушения предела min/max; limit — true, если нужно строить строку предела; master — тело второй стороны (body2 или мастер AF, NULL = мир).
	idVec3 a1, a2, velocity1, velocity2, force;
	idVec6 v1, v2;
	float d, dampingForce, length, error;
	bool limit;
	idAFBody *master;

	// [EN] Second side: explicit body2, else the AF master body, else the static world (master == NULL).
	// [RU] Вторая сторона: явный body2, иначе мастер-тело AF, иначе статичный мир (master == NULL).
	master = body2 ? body2 : physics->GetMasterBody();

	// [EN] World position of body1's anchor and the velocity of that point on body1 (linear + angular contribution). The other anchor/velocity is computed in the branch below.
	// [RU] Мировое положение якоря body1 и скорость этой точки на body1 (линейная + угловая составляющие). Второй якорь и его скорость вычисляются в ветке ниже.
	a1 = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
	velocity1 = body1->GetPointVelocity( a1 );

	// [EN] With a master body, transform its local anchor and take its point velocity; without a master the second anchor is a fixed world point (velocity zero).
	// [RU] При наличии мастера переводим его локальный якорь и берём скорость точки; без мастера второй якорь — неподвижная точка мира (скорость ноль).
	if ( master ) {
		a2 = master->GetWorldOrigin() + anchor2 * master->GetWorldAxis();
		velocity2 = master->GetPointVelocity( a2 );
	}
	else {
		a2 = anchor2;
		velocity2.Zero();
	}

	// [EN] Vector from a1 to a2, its squared length d, and the scalar damping term damping * |relative velocity along the spring| / d. Note force is still unnormalized here (it is normalized on line 2773). Fabs() makes damping always oppose the spring force magnitude (original behavior).
	// [RU] Вектор от a1 к a2, квадрат его длины d и скалярный член демпфирования damping * |относительная скорость вдоль пружины| / d. Здесь force ещё не нормирован (нормализация на строке 2773). Fabs() заставляет демпфирование всегда уменьшать модуль силы пружины (так в оригинале).
	force = a2 - a1;
	d = force * force;
	if ( d != 0.0f ) {
		dampingForce = damping * idMath::Fabs( (velocity2 - velocity1) * force ) / d;
	}
	else {
		dampingForce = 0.0f;
	}
	// [EN] Normalize force and capture its old length: length = distance between anchors (world units), force = unit direction from a1 to a2.
	// [RU] Нормируем force и сохраняем его прежнюю длину: length = расстояние между якорями (мировые единицы), force = единичное направление от a1 к a2.
	length = force.Normalize();

	// [EN] Stretched branch (length > restLength): only if kstretch > 0. The spring force magnitude is quadratic in the extension ((length - restLength)^2 * kstretch) minus the damping term; it is applied to body1 at a1 via AddForce (accumulated as external force before the solver). If a master exists, the equal and opposite force is applied to it at a2. If kstretch == 0 the spring is slack when stretched (no force, no damping).
	// [RU] Ветка растяжения (length > restLength): только если kstretch > 0. Модуль силы пружины квадратичен по удлинению ((length - restLength)^2 * kstretch) минус демпфирование; сила прикладывается к body1 в точке a1 через AddForce (накапливается как внешняя сила до решателя). Если мастер есть, равная противоположная сила прикладывается к нему в a2. При kstretch == 0 растянутая пружина «провисает» (нет ни силы, ни демпфирования).
	if ( length > restLength ) {
		if ( kstretch > 0.0f ) {
		// [EN] springForce: force vector for this stretch step, along the unit direction a1->a2, pulled toward a2 when positive. Note it is declared inside the if (kstretch > 0) block.
		// [RU] springForce: вектор силы на этом шаге растяжения вдоль единичного направления a1->a2; при положительном значении тянет к a2. Объявлен внутри блока if (kstretch > 0).
			idVec3 springForce = force * ( Square( length - restLength ) * kstretch - dampingForce );
			body1->AddForce( a1, springForce );
			if ( master ) {
				master->AddForce( a2, -springForce );
			}
		}
	}
	// [EN] Compressed or at-rest branch (length <= restLength): only if kcompress > 0. The force magnitude is (restLength - length)^2 * kcompress minus damping; the leading minus sign inverts the direction so body1 is pushed AWAY from a2 (towards shorter lengths). Equal and opposite force on the master at a2 if present. If kcompress == 0 the spring is slack when compressed.
	// [RU] Ветка сжатия или покоя (length <= restLength): только если kcompress > 0. Модуль силы равен (restLength - length)^2 * kcompress минус демпфирование; ведущий минус меняет направление, поэтому body1 толкается ПРОЧЬ от a2 (в сторону уменьшения длины). Равная противоположная сила на мастера в a2 при его наличии. При kcompress == 0 сжатая пружина «провисает».
	else {
		// [EN] Compression stiffness check: zero disables compression force entirely (and damping with it in this branch).
		// [RU] Проверка жёсткости сжатия: ноль полностью отключает силу сжатия (и демпфирование в этой ветке).
		if ( kcompress > 0.0f ) {
			// [EN] springForce (compressed): points from a1 away from a2 because the whole expression is negated; magnitude is (restLength - length)^2 * kcompress - dampingForce.
			// [RU] springForce (сжатие): направлен из a1 прочь от a2, так как всё выражение взято с минусом; модуль равен (restLength - length)^2 * kcompress - dampingForce.
			idVec3 springForce = force * -( Square( restLength - length ) * kcompress - dampingForce );
			body1->AddForce( a1, springForce );
			if ( master ) {
				master->AddForce( a2, -springForce );
			}
		}
	}

	// [EN] Existing note: check whether the spring length violates the configured min/max limits; if so, a unilateral constraint row is built below. For the min limit the force direction is negated so the row pushes body1 away from a2 (to lengthen the spring); for the max limit it pushes body1 toward a2 (to shorten it).
	// [RU] Пояснение к существующей заметке: проверяем, нарушает ли длина пружины заданные пределы min/max; если да, ниже строится односторонняя строка ограничения. Для нижнего предела направление силы инвертируется, чтобы строка толкала body1 прочь от a2 (увеличивая длину); для верхнего предела — толкает body1 к a2 (уменьшая длину).
	// check for spring limits
	// [EN] Minimum length limit: only possible when length is below minLength; error is the positive shortfall and force is flipped to point from a2 to a1. Note there is no "minLength > 0" guard here — with minLength == 0 and non-negative length the test simply never fires.
	// [RU] Нижний предел длины: срабатывает только при length < minLength; error — положительная нехватка длины, force переворачивается и указывает от a2 к a1. Здесь нет проверки "minLength > 0" — при minLength == 0 и неотрицательной длине условие просто никогда не выполняется.
	if ( length < minLength ) {
		force = -force;
		error = minLength - length;
		limit = true;
	}
	// [EN] Maximum length limit: only active when maxLength > 0 (0 disables it) and length exceeds maxLength; error is the positive excess, force keeps direction a1->a2.
	// [RU] Верхний предел длины: активен только при maxLength > 0 (0 отключает) и превышении length > maxLength; error — положительный избыток, force сохраняет направление a1->a2.
	else if ( maxLength > 0.0f && length > maxLength ) {
		error = length - maxLength;
		limit = true;
	}
	else {
		error = 0.0f;
		limit = false;
	}

	// [EN] Limit violated: build a 1-row unilateral constraint (lo[0] = 0 means the multiplier/impulse may only be non-negative, i.e. it only resists leaving the allowed range). Lever arms a1/a2 are taken relative to each body's centre of mass; J1 = [force, a1 x force], J2 = [-force, a2 x (-force)] if body2 exists; c1[0] is the error-push term -(invTimeStep * ERROR_REDUCTION) * error. Note: if body2 == NULL but a master body exists, J2 is not set (only body1 is constrained by the limit).
	// [RU] Предел нарушен: строим однострочное одностороннее ограничение (lo[0] = 0 — множитель/импульс может быть только неотрицательным, то есть ограничение лишь не даёт выйти за допустимый диапазон). Плечи a1/a2 берутся относительно центров масс тел; J1 = [force, a1 x force], J2 = [-force, a2 x (-force)] при наличии body2; c1[0] — член коррекции ошибки -(invTimeStep * ERROR_REDUCTION) * error. При body2 == NULL, но наличии мастера, J2 не задаётся (предел ограничивает только body1).
	if ( limit ) {
		a1 -= body1->GetWorldOrigin();
		v1.SubVec3(0) = force;
		v1.SubVec3(1) = a1.Cross( force );
		J1.Set( 1, 6, v1.ToFloatPtr() );
		if ( body2 ) {
			a2 -= body2->GetWorldOrigin();
			v2.SubVec3(0) = -force;
			v2.SubVec3(1) = a2.Cross( -force );
			J2.Set( 1, 6, v2.ToFloatPtr() );
		}
		c1[0] = -( invTimeStep * ERROR_REDUCTION ) * error;
		lo[0] = 0.0f;
	}
	// [EN] Inside the allowed length range: no constraint rows are added — both Jacobians are resized to 0 rows (J1.Zero(0, 0), J2.Zero(0, 0)), so the solver ignores this constraint for the step and only the external spring forces act on the bodies.
	// [RU] Длина в допустимом диапазоне: строки ограничения не добавляются — обе матрицы Якоби обнуляются до 0 строк (J1.Zero(0, 0), J2.Zero(0, 0)), поэтому решатель игнорирует ограничение на этом шаге и на тела действуют только внешние силы пружины.
	else {
		J1.Zero( 0, 0 );
		J2.Zero( 0, 0 );
	}

	// [EN] Clamp c1 to +/- ERROR_REDUCTION_MAX (256) — applies to the limit row when active; when no limit row exists c1 is clamped but ignored by the solver because there are zero rows.
	// [RU] Ограничиваем c1 диапазоном +/- ERROR_REDUCTION_MAX (256) — относится к строке предела при её наличии; без строки предела c1 ограничивается, но игнорируется решателем, так как строк ноль.
	c1.Clamp( -ERROR_REDUCTION_MAX, ERROR_REDUCTION_MAX );
}

/*
================
idAFConstraint_Spring::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::ApplyFriction: intentionally empty — springs have
	     no friction ("no friction"); damping is handled inside Evaluate().
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_Spring::ApplyFriction: намеренно пусто — у пружин нет
	     трения; демпфирование учитывается внутри Evaluate().
	====================
*/
void idAFConstraint_Spring::ApplyFriction( float invTimeStep ) {
	// [EN] Existing note "no friction": energy loss is modeled only by the damping term in Evaluate(), not by contact/joint friction.
	// [RU] Пояснение к заметке "no friction": потери энергии моделируются только демпфированием в Evaluate(), а не трением.
	// no friction
}

/*
================
idAFConstraint_Spring::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::Translate: if the spring is attached to the world
	     (body2 == NULL), shift the world-space anchor2 by the translation. With
	     body2 anchor2 is body2-local and follows body2 automatically.
	     @param translation [EN] World-space translation vector (world units).
	                        [RU] Вектор переноса в мировых координатах (мировые
	                        единицы).
	[RU] idAFConstraint_Spring::Translate: если пружина привязана к миру (body2
	     == NULL), сдвигает мировой якорь anchor2 на величину переноса. При
	     наличии body2 anchor2 локальна для body2 и следует за ним автоматически.
	====================
*/
void idAFConstraint_Spring::Translate( const idVec3 &translation ) {
	if ( !body2 ) {
		anchor2 += translation;
	}
}

/*
================
idAFConstraint_Spring::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::Rotate: if the spring is attached to the world
	     (body2 == NULL), rotate the world-space anchor2 around the world origin.
	     With body2 anchor2 is stored in body2-local space and rotates with body2.
	     @param rotation [EN] World-space rotation (idRotation, angle in degrees).
	                     [RU] Поворот в мировых координатах (idRotation, угол в
	                     градусах).
	[RU] idAFConstraint_Spring::Rotate: если пружина привязана к миру (body2 ==
	     NULL), поворачивает мировой якорь anchor2 вокруг начала координат. При
	     наличии body2 anchor2 хранится в локальном пространстве body2 и
	     вращается вместе с ним.
	====================
*/
void idAFConstraint_Spring::Rotate( const idRotation &rotation ) {
	if ( !body2 ) {
		anchor2 *= rotation;
	}
}

/*
================
idAFConstraint_Spring::GetCenter
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::GetCenter: returns the midpoint between the two
	     spring anchor points in world space, (a1 + a2) * 0.5. Useful as a grab /
	     debug reference point (e.g. for dragging the spring or camera focus).
	     @param center [EN] Output midpoint of the two anchors in world
	                   coordinates (world units).
	                   [RU] Выходная середина между двумя якорями в мировых
	                   координатах (мировые единицы).
	[RU] idAFConstraint_Spring::GetCenter: возвращает середину между двумя
	     якорями пружины в мировом пространстве, (a1 + a2) * 0.5. Удобная
	     опорная точка для перетаскивания/отладки.
	====================
*/
void idAFConstraint_Spring::GetCenter( idVec3 &center ) {
	// [EN] Locals: master — second side body (body2 or AF master, NULL = static world); a1, a2 — world-space positions of the spring anchors.
	// [RU] Локальные переменные: master — тело второй стороны (body2 или мастер AF, NULL = статичный мир); a1, a2 — мировые положения якорей пружины.
	idAFBody *master;
	idVec3 a1, a2;

	master = body2 ? body2 : physics->GetMasterBody();
	a1 = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
	if ( master ) {
		a2 = master->GetWorldOrigin() + anchor2 * master->GetWorldAxis();
	}
	else {
		a2 = anchor2;
	}
	// [EN] The "center" is simply the average of the two anchor points (world units).
	// [RU] «Центр» — просто среднее двух якорных точек (мировые единицы).
	center = ( a1 + a2 ) * 0.5f;
}

/*
================
idAFConstraint_Spring::DebugDraw
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::DebugDraw: draws the spring and its configured
	     lengths when physics debugging is active:
	     - green line from a1 to a2 — the spring itself;
	     - white circles (radius 1, 10 segments) at +/-restLength/2 from the
	       midpoint along the spring direction — the rest-length endpoints, plus
	       white lines if the spring is shorter than restLength;
	     - blue circles (radius 2) for minLength if minLength > 0;
	     - red circles (radius 2) for maxLength if maxLength > 0.
	[RU] idAFConstraint_Spring::DebugDraw: рисует пружину и заданные длины при
	     отладке физики: зелёная линия от a1 к a2 — сама пружина; белые окружности
	     (радиус 1, 10 сегментов) в точках +/-restLength/2 от середины вдоль
	     направления пружины — концы длины покоя, плюс белые линии, если пружина
	     короче restLength; синие окружности (радиус 2) для minLength при
	     minLength > 0; красные окружности (радиус 2) для maxLength при
	     maxLength > 0.
	====================
*/
void idAFConstraint_Spring::DebugDraw( void ) {
	// [EN] Locals: master — second side body (body2 or AF master, NULL = world); length — distance between a1 and a2; a1, a2 — world anchor positions; dir — unit direction from a1 to a2; mid — midpoint of the two anchors; p — half-rest-length offset vector along dir.
	// [RU] Локальные переменные: master — тело второй стороны (body2 или мастер AF, NULL = мир); length — расстояние между a1 и a2; a1, a2 — мировые положения якорей; dir — единичное направление от a1 к a2; mid — середина между якорями; p — вектор половинной длины покоя вдоль dir.
	idAFBody *master;
	float length;
	idVec3 a1, a2, dir, mid, p;

	master = body2 ? body2 : physics->GetMasterBody();
	a1 = body1->GetWorldOrigin() + anchor1 * body1->GetWorldAxis();
	if ( master ) {
		a2 = master->GetWorldOrigin() + anchor2 * master->GetWorldAxis();
	}
	else {
		a2 = anchor2;
	}
	// [EN] Compute the spring direction dir = a2 - a1 and the midpoint; Normalize() turns dir into a unit vector and returns the distance between the anchors.
	// [RU] Вычисляем направление пружины dir = a2 - a1 и середину; Normalize() делает dir единичным вектором и возвращает расстояние между якорями.
	dir = a2 - a1;
	mid = a1 + 0.5f * dir;
	length = dir.Normalize();

	// [EN] Existing note: draw the spring body as a green line between the two anchors.
	// [RU] Пояснение к существующей заметке: рисуем саму пружину зелёной линией между двумя якорями.
	// draw spring
	gameRenderWorld->DebugLine( colorGreen, a1, a2 );

	// [EN] Existing note: draw the rest length as two white circles located at +/-restLength/2 from the midpoint along the spring direction (so the circle centres are the rest-length endpoints).
	// [RU] Пояснение к существующей заметке: рисуем длину покоя двумя белыми окружностями в точках +/-restLength/2 от середины вдоль направления пружины (центры окружностей — концы длины покоя).
	// draw rest length
	p = restLength * 0.5f * dir;
	gameRenderWorld->DebugCircle( colorWhite, mid + p, dir, 1.0f, 10 );
	gameRenderWorld->DebugCircle( colorWhite, mid - p, dir, 1.0f, 10 );
	// [EN] If the spring is shorter than its rest length, connect each anchor to the corresponding rest-length circle with white lines to show the gap visually.
	// [RU] Если пружина короче длины покоя, соединяем каждый якорь с соответствующей окружностью длины покоя белыми линиями, чтобы визуально показать зазор.
	if ( restLength > length ) {
		gameRenderWorld->DebugLine( colorWhite, a2, mid + p );
		gameRenderWorld->DebugLine( colorWhite, a1, mid - p );
	}

	// [EN] Draw the minimum-length limit only when minLength > 0 (0 means no minimum): two blue circles (radius 2) at +/-minLength/2 from the midpoint. The original comment "draw min length" is preserved inside the block.
	// [RU] Рисуем нижний предел длины только при minLength > 0 (0 означает отсутствие минимума): две синие окружности (радиус 2) в точках +/-minLength/2 от середины. Оригинальный комментарий "draw min length" сохранён внутри блока.
	if ( minLength > 0.0f ) {
		// draw min length
		gameRenderWorld->DebugCircle( colorBlue, mid + minLength * 0.5f * dir, dir, 2.0f, 10 );
		gameRenderWorld->DebugCircle( colorBlue, mid - minLength * 0.5f * dir, dir, 2.0f, 10 );
	}

	// [EN] Draw the maximum-length limit only when maxLength > 0 (0 means no maximum): two red circles (radius 2) at +/-maxLength/2 from the midpoint. The original comment "draw max length" is preserved inside the block.
	// [RU] Рисуем верхний предел длины только при maxLength > 0 (0 означает отсутствие максимума): две красные окружности (радиус 2) в точках +/-maxLength/2 от середины. Оригинальный комментарий "draw max length" сохранён внутри блока.
	if ( maxLength > 0.0f ) {
		// draw max length
		gameRenderWorld->DebugCircle( colorRed, mid + maxLength * 0.5f * dir, dir, 2.0f, 10 );
		gameRenderWorld->DebugCircle( colorRed, mid - maxLength * 0.5f * dir, dir, 2.0f, 10 );
	}
}

/*
================
idAFConstraint_Spring::Save
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::Save: writes the base constraint (type) followed
	     by anchor1, anchor2, kstretch, kcompress, damping, restLength,
	     minLength and maxLength (two idVec3 values then six floats).
	     @param saveFile [EN] Savegame writer provided by the save system.
	                     [RU] Объект записи сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_Spring::Save: записывает базовое ограничение (тип), затем
	     anchor1, anchor2, kstretch, kcompress, damping, restLength, minLength и
	     maxLength (два idVec3, затем шесть float).
	====================
*/
void idAFConstraint_Spring::Save( idSaveGame *saveFile ) const {
	idAFConstraint::Save( saveFile );
	saveFile->WriteVec3( anchor1 );
	saveFile->WriteVec3( anchor2 );
	saveFile->WriteFloat( kstretch );
	saveFile->WriteFloat( kcompress );
	saveFile->WriteFloat( damping );
	saveFile->WriteFloat( restLength );
	saveFile->WriteFloat( minLength );
	saveFile->WriteFloat( maxLength );
}

/*
================
idAFConstraint_Spring::Restore
================
*/
/*
	====================
	[EN] idAFConstraint_Spring::Restore: reads the base constraint and then
	     anchor1, anchor2, kstretch, kcompress, damping, restLength, minLength,
	     maxLength in the exact order used by Save().
	     @param saveFile [EN] Savegame reader provided by the save system.
	                     [RU] Объект чтения сохранения, переданный системой
	                     сохранений.
	[RU] idAFConstraint_Spring::Restore: читает базовое ограничение, затем
	     anchor1, anchor2, kstretch, kcompress, damping, restLength, minLength,
	     maxLength в точном порядке Save().
	====================
*/
void idAFConstraint_Spring::Restore( idRestoreGame *saveFile ) {
	idAFConstraint::Restore( saveFile );
	saveFile->ReadVec3( anchor1 );
	saveFile->ReadVec3( anchor2 );
	saveFile->ReadFloat( kstretch );
	saveFile->ReadFloat( kcompress );
	saveFile->ReadFloat( damping );
	saveFile->ReadFloat( restLength );
	saveFile->ReadFloat( minLength );
	saveFile->ReadFloat( maxLength );
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_Contact.
	     Represents one contact point between body1 and body2 (or the static
	     world). It is a unilateral (lo[0] = 0, hi[0] = +infinity), one-row
	     constraint along the contact normal: the normal impulse may only push
	     body1 out of body2, never pull. contactInfo_t holds the world-space
	     contact point, normal, distance and surface flags from collision
	     detection. Setup() copies it and computes the row, restitution
	     (bounce) and bounds; Evaluate() is empty. Contact constraints are pooled
	     and re-used by idPhysics_AF for different body pairs every frame, so
	     Setup() is called each time. ApplyFriction() either applies a quick
	     impulse-based friction hack (cvar af_useImpulseFriction) or lazily
	     creates/uses an owned idAFConstraint_ContactFriction helper (fc) that
	     adds LCP friction rows. Contact constraints are added as frame
	     constraints and are never translated or rotated (assert if attempted).
	[RU] Обзор раздела: idAFConstraint_Contact.
	     Представляет одну точку контакта между body1 и body2 (или статичным
	     миром). Это одностороннее (lo[0] = 0, hi[0] = +бесконечность)
	     однострочное ограничение вдоль нормали контакта: импульс нормали может
	     только выталкивать body1 из body2, но не притягивать. contactInfo_t
	     хранит мировую точку контакта, нормаль, расстояние и флаги поверхности
	     от системы столкновений. Setup() копирует её и вычисляет строку,
	     упругость (отскок) и границы; Evaluate() пуст. Контакты
	     переиспользуются idPhysics_AF для разных пар тел каждый кадр, поэтому
	     Setup() вызывается каждый раз. ApplyFriction() либо применяет быстрый
	     импульсный хак трения (cvar af_useImpulseFriction), либо лениво
	     создаёт/использует принадлежащий контакту помощник
	     idAFConstraint_ContactFriction (fc), добавляющий строки LCP-трения.
	     Контакты добавляются как frame-ограничения и никогда не переносятся и не
	     поворачиваются (при попытке — assert).
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_Contact
//
//===============================================================

/*
================
idAFConstraint_Contact::idAFConstraint_Contact
================
*/
/*
	====================
	[EN] idAFConstraint_Contact: constructor. Sets name "contact", type
	     CONSTRAINT_CONTACT, InitSize(1) (one normal row), fc = NULL (friction
	     helper created lazily in ApplyFriction), allowPrimary = false and
	     frameConstraint = true (contacts are auxiliary frame constraints added
	     each step by the collision handling). The contact data itself is not
	     initialized until Setup() is called.
	[RU] idAFConstraint_Contact: конструктор. Задаёт имя "contact", тип
	     CONSTRAINT_CONTACT, InitSize(1) (одна строка нормали), fc = NULL
	     (помощник трения создаётся лениво в ApplyFriction), allowPrimary = false
	     и frameConstraint = true (контакты — вспомогательные frame-ограничения,
	     добавляемые обработкой столкновений каждый шаг). Сами данные контакта не
	     инициализируются до вызова Setup().
	====================
*/
idAFConstraint_Contact::idAFConstraint_Contact( void ) {
	name = "contact";
	type = CONSTRAINT_CONTACT;
	InitSize( 1 );
	fc = NULL;
	fl.allowPrimary = false;
	fl.frameConstraint = true;
}

/*
================
idAFConstraint_Contact::~idAFConstraint_Contact
================
*/
/*
	====================
	[EN] ~idAFConstraint_Contact: destructor. Deletes the lazily allocated
	     contact-friction helper fc (owned by this contact constraint) if it was
	     created.
	[RU] ~idAFConstraint_Contact: деструктор. Удаляет лениво созданный помощник
	     трения fc (принадлежит этому ограничению контакта), если он был создан.
	====================
*/
idAFConstraint_Contact::~idAFConstraint_Contact( void ) {
	if ( fc ) {
		delete fc;
	}
}

/*
================
idAFConstraint_Contact::Setup
================
*/
/*
	====================
	[EN] idAFConstraint_Contact::Setup: (re)initializes this contact constraint
	     from collision data. Called every frame because contact objects are
	     recycled between body pairs. Steps:
	     - copy b1/b2 into body1/body2 and copy contactInfo_t c into 'contact'
	       (world-space point and normal);
	     - build J1 = [normal, p x normal] with p = c.point - body1 origin, and
	       compute vel = J1 . (body1 linear, angular velocity), the normal
	       component of body1's point velocity;
	     - if body2 exists, build J2 = [-normal, p2 x (-normal)] relative to
	       body2 origin, add J2 . (body2 velocities) to vel (now relative normal
	       velocity), and zero c2[0];
	     - restitution: if body1 has bouncyness > 0 and the bodies approach
	       faster than minBounceVelocity = 2.0 world units/s (-vel > 2), set
	       c1[0] = bouncyness * vel (negative RHS asks for outgoing normal
	       velocity); otherwise c1[0] = 0 (inelastic, stops at contact). Only
	       body1's bouncyness is used (body2's is ignored) — original behavior;
	     - LCP parameters: e[0] = CONTACT_LCP_EPSILON (1e-6), lo[0] = 0 (unilateral:
	       only push), hi[0] = +infinity (no upper bound on the push impulse),
	       boxConstraint = NULL and boxIndex[0] = -1 (not a box-Coulomb row).
	     @param b1 [EN] Body being pushed out of the contact (its normal velocity
	               is constrained; must be non-NULL, asserted).
	               [RU] Тело, выталкиваемое из контакта (его нормальная скорость
	               ограничивается; не NULL, проверяется assert).
	     @param b2 [EN] Other body, or NULL if body1 contacts the static world.
	               [RU] Второе тело или NULL, если body1 контактирует со статичным
	               миром.
	     @param c [EN] Collision contact information: world-space point and
	              normal (normal points from body2/obstacle toward body1, i.e.
	              the direction that separates the bodies), plus distance/flags.
	              [RU] Информация о контакте: мировая точка и нормаль (нормаль
	              направлена от body2/препятствия к body1, то есть в сторону
	              разделения тел), а также расстояние/флаги.
	[RU] idAFConstraint_Contact::Setup: (пере)инициализирует ограничение
	     контакта по данным столкновения. Вызывается каждый кадр, так как объекты
	     контактов переиспользуются для разных пар тел. Шаги: копируем b1/b2 в
	     body1/body2 и contactInfo_t c в 'contact' (мировая точка и нормаль);
	     строим J1 = [normal, p x normal], p = c.point - origin body1, и считаем
	     vel = J1 . (линейная, угловая скорости body1) — нормальную составляющую
	     скорости точки body1; при наличии body2 строим J2 = [-normal,
	     p2 x (-normal)] относительно origin body2, добавляем
	     J2 . (скорости body2) к vel (теперь это относительная нормальная
	     скорость) и обнуляем c2[0]; упругость: если bouncyness тела body1 > 0 и
	     тела сближаются быстрее minBounceVelocity = 2.0 мировых единиц/с
	     (-vel > 2), задаём c1[0] = bouncyness * vel (отрицательная правая часть
	     требует исходящей нормальной скорости); иначе c1[0] = 0 (неупругий
	     контакт, гасит скорость до нуля). Используется только bouncyness тела
	     body1 (bouncyness body2 игнорируется) — так в оригинале. Параметры LCP:
	     e[0] = CONTACT_LCP_EPSILON (1e-6), lo[0] = 0 (одностороннее: только
	     толкать), hi[0] = +бесконечность (импульс толчка не ограничен сверху),
	     boxConstraint = NULL, boxIndex[0] = -1 (не box-строка Кулона).
	====================
*/
void idAFConstraint_Contact::Setup( idAFBody *b1, idAFBody *b2, contactInfo_t &c ) {
	// [EN] Locals: p — lever arm from a body's centre of mass to the contact point; v — temporary 6-vector for one Jacobian row [linear, angular]; vel — relative normal velocity of body1 with respect to body2 at the contact point (negative when approaching); minBounceVelocity — local constant 2.0 world units/s: minimum impact speed below which restitution is ignored.
	// [RU] Локальные переменные: p — плечо от центра масс тела до точки контакта; v — временный 6-вектор одной строки Якоби [линейная, угловая части]; vel — относительная нормальная скорость body1 относительно body2 в точке контакта (отрицательна при сближении); minBounceVelocity — локальная константа 2.0 мировые единицы/с: минимальная скорость удара, ниже которой упругость не применяется.
	idVec3 p;
	idVec6 v;
	float vel;
	float minBounceVelocity = 2.0f;

	assert( b1 );

	// [EN] Store the constrained bodies (body2 may be NULL for world) and copy the collision contact info by value (the caller's contactInfo_t may be reused afterwards).
	// [RU] Сохраняем тела ограничения (body2 может быть NULL для мира) и копируем данные контакта по значению (contactInfo_t вызывающего кода может быть переиспользован позже).
	body1 = b1;
	body2 = b2;
	contact = c;

	// [EN] Body1 row: lever arm p = contact point - body1 origin; row = [normal, p x normal] so a normal impulse at the contact point produces both linear and angular velocity change. vel = row . (linear velocity, angular velocity) is the normal component of body1's point velocity at the contact.
	// [RU] Строка body1: плечо p = точка контакта - origin body1; строка = [normal, p x normal], поэтому импульс вдоль нормали в точке контакта даёт и линейное, и угловое изменение скорости. vel = строка . (линейная скорость, угловая скорость) — нормальная составляющая скорости точки body1 в контакте.
	p = c.point - body1->GetWorldOrigin();
	v.SubVec3(0) = c.normal;
	v.SubVec3(1) = p.Cross( c.normal );
	J1.Set( 1, 6, v.ToFloatPtr() );
	vel = v.SubVec3(0) * body1->GetLinearVelocity() + v.SubVec3(1) * body1->GetAngularVelocity();

	// [EN] Body2 row (if present): opposite normal and lever arm relative to body2 origin; its point velocity contribution is added so vel becomes the relative normal velocity (body1 minus body2). c2[0] is zeroed (no restitution/offset term on the body2 side).
	// [RU] Строка body2 (при наличии): противоположная нормаль и плечо относительно origin body2; добавляется вклад скорости точки body2, поэтому vel становится относительной нормальной скоростью (body1 минус body2). c2[0] обнуляется (на стороне body2 нет члена отскока/смещения).
	if ( body2 ) {
		p = c.point - body2->GetWorldOrigin();
		v.SubVec3(0) = -c.normal;
		v.SubVec3(1) = p.Cross( -c.normal );
		J2.Set( 1, 6, v.ToFloatPtr() );
		vel += v.SubVec3(0) * body2->GetLinearVelocity() + v.SubVec3(1) * body2->GetAngularVelocity();
		c2[0] = 0.0f;
	}

	// [EN] Restitution (bounce): only if body1 is bouncy and the approach speed -vel exceeds minBounceVelocity (2.0 units/s). Then c1[0] = bouncyness * vel sets the LCP right-hand side so the contact leaves with a separating speed scaled by bouncyness (0 = perfectly inelastic, 1 = perfectly elastic). Otherwise c1[0] = 0: the normal velocity is simply driven to zero. Original quirk: only body1's bouncyness is considered.
	// [RU] Упругость (отскок): только если у body1 задан bouncyness и скорость сближения -vel превышает minBounceVelocity (2.0 ед/с). Тогда c1[0] = bouncyness * vel задаёт правую часть LCP так, чтобы контакт разошёлся со скоростью, умноженной на bouncyness (0 — абсолютно неупругий, 1 — абсолютно упругий). Иначе c1[0] = 0: нормальная скорость просто гасится до нуля. Особенность оригинала: учитывается только bouncyness тела body1.
	if ( body1->GetBouncyness() > 0.0f && -vel > minBounceVelocity ) {
		c1[0] = body1->GetBouncyness() * vel;
	} else {
		c1[0] = 0.0f;
	}

	// [EN] LCP row settings for the normal impulse: e[0] = CONTACT_LCP_EPSILON (1e-6, small regularization), lo[0] = 0 (unilateral — impulse only pushes), hi[0] = +infinity (no upper bound), boxConstraint = NULL and boxIndex[0] = -1 (this row is not a box-bounded Coulomb row; friction rows will reference this contact's row 0 via boxConstraint).
	// [RU] Настройки строки LCP для нормального импульса: e[0] = CONTACT_LCP_EPSILON (1e-6, малая регуляризация), lo[0] = 0 (односторонняя — импульс только толкает), hi[0] = +бесконечность (нет верхней границы), boxConstraint = NULL, boxIndex[0] = -1 (эта строка не является box-ограниченной строкой Кулона; строки трения будут ссылаться на строку 0 этого контакта через boxConstraint).
	e[0] = CONTACT_LCP_EPSILON;
	lo[0] = 0.0f;
	hi[0] = idMath::INFINITY;
	boxConstraint = NULL;
	boxIndex[0] = -1;
}

/*
================
idAFConstraint_Contact::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_Contact::Evaluate: intentionally does nothing
	     ("do nothing") — everything for a contact is prepared in Setup(), and
	     the collision system calls Setup() each frame for every active contact.
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_Contact::Evaluate: намеренно ничего не делает — всё для
	     контакта подготавливается в Setup(), а система столкновений вызывает
	     Setup() каждый кадр для каждого активного контакта.
	====================
*/
void idAFConstraint_Contact::Evaluate( float invTimeStep ) {
	// [EN] Existing note "do nothing": the contact row was already built in Setup().
	// [RU] Пояснение к заметке "do nothing": строка контакта уже построена в Setup().
	// do nothing
}

/*
================
idAFConstraint_Contact::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_Contact::ApplyFriction: applies friction at this contact
	     point. Effective friction = min(body1 contact friction, body2 contact
	     friction if body2 exists) * physics->GetContactFrictionScale() (which
	     honors dent scale, per-AF scale and cvar af_contactFrictionScale). If the
	     result is <= 0 it returns immediately.
	     Two modes:
	     - af_useImpulseFriction != 0: a fast per-contact impulse hack. It takes
	       body1's velocity at the contact point, removes the normal component,
	       and applies a spatial impulse opposite to the tangential velocity using
	       the effective inverse mass along that direction (see detailed inline
	       notes). Original quirks: only body1 is affected (body2 gets no opposite
	       impulse), the impulse is not clamped by the normal contact impulse, and
	       it is applied per contact independently ("silly but fast and often
	       looks close enough" per the original comment).
	     - default: lazily creates the owned idAFConstraint_ContactFriction helper
	       fc, calls fc->Setup(this) every frame (because the contact object is
	       re-used for different bodies) and fc->Add(physics, invTimeStep) to add
	       LCP friction rows (2 tangential directions, optional motor row).
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (forwarded
	                        to the LCP friction helper).
	                        [RU] Обратный шаг физики 1/dt в 1/с (передаётся
	                        помощнику LCP-трения).
	[RU] idAFConstraint_Contact::ApplyFriction: применяет трение в точке контакта.
	     Эффективное трение = min(трение контакта body1, трение контакта body2 при
	     его наличии) * physics->GetContactFrictionScale() (учитывает dent-масштаб,
	     масштаб конкретной AF и cvar af_contactFrictionScale). Если результат
	     <= 0, сразу выходим. Два режима: при af_useImpulseFriction != 0 —
	     быстрый импульсный хак для каждого контакта: берётся скорость точки
	     контакта на body1, убирается нормальная составляющая и прикладывается
	     пространственный импульс против касательной скорости с использованием
	     эффективной обратной массы вдоль этого направления (подробности в
	     построчных комментариях). Особенности оригинала: затрагивается только
	     body1 (body2 не получает противоположного импульса), импульс не
	     ограничивается нормальным импульсом контакта и применяется по каждому
	     контакту отдельно («глупо, но быстро и часто выглядит достаточно
	     близко» — из оригинального комментария). По умолчанию — лениво создаётся
	     принадлежащий контакту помощник idAFConstraint_ContactFriction fc,
	     каждый кадр вызывается fc->Setup(this) (объект контакта переиспользуется
	     для разных тел) и fc->Add(physics, invTimeStep) для добавления строк LCP
	     трения (2 касательных направления и необязательная строка мотора).
	====================
*/
void idAFConstraint_Contact::ApplyFriction( float invTimeStep ) {
	// [EN] Locals: r — lever arm from body origin to contact point; velocity — contact-point tangential velocity; normal — negative normalized tangential velocity (friction impulse direction); dir1, dir2 — declared but UNUSED in this function (leftover); friction — effective friction coefficient; magnitude — tangential speed; forceNumerator, forceDenominator — parts of the impulse formula; impulse, dv — 6-component spatial impulse and resulting velocity change.
	// [RU] Локальные переменные: r — плечо от origin тела до точки контакта; velocity — касательная скорость точки контакта; normal — отрицательная нормированная касательная скорость (направление импульса трения); dir1, dir2 — объявлены, но НЕ используются в этой функции (остаток); friction — эффективный коэффициент трения; magnitude — модуль касательной скорости; forceNumerator, forceDenominator — части формулы импульса; impulse, dv — 6-компонентный пространственный импульс и вызванное им изменение скорости.
	idVec3 r, velocity, normal, dir1, dir2;
	float friction, magnitude, forceNumerator, forceDenominator;
	idVecX impulse, dv;

	// [EN] Effective contact friction: start with body1's contact friction, take the smaller value if body2 exists (Coulomb-like pair minimum), then scale by the physical object's contact friction scale (dent/per-object/cvar). Return if friction is non-positive.
	// [RU] Эффективное трение контакта: берём трение контакта body1, при наличии body2 выбираем меньшее значение (кулоновский минимум пары), затем умножаем на масштаб трения контакта физического объекта (dent/объект/cvar). Если трение не положительно — выходим.
	friction = body1->GetContactFriction();
	if ( body2 && body2->GetContactFriction() < friction ) {
		friction = body2->GetContactFriction();
	}

	friction *= physics->GetContactFrictionScale();

	if ( friction <= 0.0f ) {
		return;
	}

	// [EN] Existing comment (with original typo "seperate" preserved): solving friction separately for each contact is physically crude, but it is cheap and usually looks good enough. This branch is the impulse-friction approximation controlled by cvar af_useImpulseFriction; below it is the LCP friction-constraint branch.
	// [RU] Пояснение к существующему комментарию (оригинальная опечатка "seperate" сохранена): считать трение для каждого контакта отдельно физически грубо, но дёшево и обычно выглядит достаточно хорошо. Эта ветка — импульсное приближение трения под управлением cvar af_useImpulseFriction; ниже идёт ветка LCP-ограничения трения.
	// seperate friction per contact is silly but it's fast and often looks close enough
	// [EN] Impulse-friction mode: instead of adding LCP rows, directly modify body1's velocity at the contact point using an impulse computed from the tangential slip speed.
	// [RU] Режим импульсного трения: вместо добавления строк LCP напрямую изменяем скорость body1 в точке контакта импульсом, вычисленным по скорости касательного скольжения.
	if ( af_useImpulseFriction.GetBool() ) {

	// [EN] impulse, dv: 6-component vectors (3 linear + 3 angular) allocated on the stack with VECX_ALLOCA(6) (no heap allocation) via idVecX::SetData; they hold the spatial friction impulse and the resulting velocity change.
	// [RU] impulse, dv: 6-компонентные векторы (3 линейные + 3 угловые), выделенные на стеке через VECX_ALLOCA(6) (без выделения в куче) с помощью idVecX::SetData; хранят пространственный импульс трения и результирующее изменение скорости.
		impulse.SetData( 6, VECX_ALLOCA( 6 ) );
		dv.SetData( 6, VECX_ALLOCA( 6 ) );

	// [EN] Existing note: compute body1's velocity at the contact point, v_point = linearVelocity + angularVelocity x r, then project it onto the contact plane: velocity -= normal * (velocity . normal). What remains is purely tangential slip.
	// [RU] Пояснение к существующей заметке: вычисляем скорость body1 в точке контакта, v_point = linearVelocity + angularVelocity x r, затем проецируем её на плоскость контакта: velocity -= normal * (velocity . normal). Остаётся чисто касательное скольжение.
		// calculate velocity in the contact plane
		r = contact.point - body1->GetWorldOrigin();
		velocity = body1->GetLinearVelocity() + body1->GetAngularVelocity().Cross( r );
		velocity -= contact.normal * velocity * contact.normal;

	// [EN] Existing note: normal = -velocity gives the direction opposite to the tangential slip; Normalize() returns the slip speed as magnitude and turns normal into a unit vector (if velocity is zero, magnitude = 0 and the resulting impulse is zero).
	// [RU] Пояснение к существующей заметке: normal = -velocity задаёт направление, противоположное касательному скольжению; Normalize() возвращает модуль скорости скольжения в magnitude и делает normal единичным вектором (при нулевой velocity magnitude = 0 и импульс получается нулевым).
		// get normalized direction of friction and magnitude of velocity
		normal = -velocity;
		magnitude = normal.Normalize();

	// [EN] Impulse magnitude = (friction * magnitude) / effective inverse mass. forceDenominator = body1 inverse mass + ((Iinv * (r x normal)) x r) . normal, which accounts for the rotational inertia contribution at lever arm r (the standard effective mass along 'normal'). Original quirks: only body1's mass/inertia is used (body2 is ignored), there is no clamp against the normal contact impulse, and if invMass and inertia are zero the division is by zero.
	// [RU] Модуль импульса = (friction * magnitude) / эффективная обратная масса. forceDenominator = обратная масса body1 + ((Iinv * (r x normal)) x r) . normal — вклад вращательной инерции при плече r (стандартная эффективная масса вдоль 'normal'). Особенности оригинала: используются только масса/инерция body1 (body2 игнорируется), нет ограничения по нормальному импульсу контакта, а при нулевых обратной массе и инерции здесь деление на ноль.
		forceNumerator = friction * magnitude;
		forceDenominator = body1->GetInverseMass() + ( ( body1->GetInverseWorldInertia() * r.Cross( normal ) ).Cross( r ) * normal );
	// [EN] Build the spatial impulse: linear part = (numerator / denominator) * normal, angular part = r x linear impulse (torque impulse at the contact point). InverseWorldSpatialInertiaMultiply(dv, impulse) multiplies the impulse by the body's inverse spatial inertia to get the velocity change dv; add dv's linear and angular parts to body1's velocities. Note: the sign already opposes the slip because normal = -velocity direction.
	// [RU] Строим пространственный импульс: линейная часть = (numerator / denominator) * normal, угловая часть = r x линейный импульс (момент импульса в точке контакта). InverseWorldSpatialInertiaMultiply(dv, impulse) умножает импульс на обратную пространственную инерцию тела и даёт изменение скорости dv; прибавляем линейную и угловую части dv к скоростям body1. Знак уже направлен против скольжения, так как normal направлен по -velocity.
		impulse.SubVec3(0) = (forceNumerator / forceDenominator) * normal;
		impulse.SubVec3(1) = r.Cross( impulse.SubVec3(0) );
		body1->InverseWorldSpatialInertiaMultiply( dv, impulse.ToFloatPtr() );

	// [EN] Existing note: add the computed velocity change dv to body1's linear and angular velocities.
	// [RU] Пояснение к существующей заметке: прибавляем вычисленное изменение скорости dv к линейной и угловой скоростям body1.
		// modify velocity with friction force
		body1->SetLinearVelocity( body1->GetLinearVelocity() + dv.SubVec3(0) );
		body1->SetAngularVelocity( body1->GetAngularVelocity() + dv.SubVec3(1) );
	}
	// [EN] Default LCP friction path: lazily create the owned ContactFriction helper once, call Setup(this) every frame (contact objects are recycled across body pairs), then Add() it as a frame constraint for this step.
	// [RU] Обычный путь LCP-трения: один раз лениво создаём принадлежащий контакту помощник ContactFriction, каждый кадр вызываем Setup(this) (объекты контактов переиспользуются между парами тел), затем Add() как frame-ограничение на этот шаг.
	else {

		if ( !fc ) {
			fc = new idAFConstraint_ContactFriction;
		}
	// [EN] Existing note: Setup() must be called every frame because a contact constraint object is re-used for different body pairs (so cc/body1/body2 pointers must be refreshed).
	// [RU] Пояснение к существующей заметке: Setup() нужно вызывать каждый кадр, потому что объект ограничения контакта переиспользуется для разных пар тел (указатели cc/body1/body2 нужно обновлять).
		// call setup each frame because contact constraints are re-used for different bodies
		fc->Setup( this );
		fc->Add( physics, invTimeStep );
	}
}

/*
================
idAFConstraint_Contact::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_Contact::Translate: must never be called for a contact —
	     contact constraints are recreated each frame from collision detection,
	     so they have no persistent world geometry. Original code only executes
	     assert( 0 ) with the comment "contact should never be translated"
	     (in release builds without asserts this is a no-op).
	     @param translation [EN] World-space translation vector (unused).
	                        [RU] Вектор переноса в мировых координатах (не
	                        используется).
	[RU] idAFConstraint_Contact::Translate: никогда не должен вызываться для
	     контакта — контакты заново создаются каждый кадр системой столкновений и
	     не имеют постоянной мировой геометрии. В оригинале только assert( 0 ) с
	     комментарием "contact should never be translated" (в release-сборке без
	     assert это пустая операция).
	====================
*/
void idAFConstraint_Contact::Translate( const idVec3 &translation ) {
	assert( 0 );	// contact should never be translated
}

/*
================
idAFConstraint_Contact::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_Contact::Rotate: must never be called for a contact (same
	     reason as Translate). Original code only executes assert( 0 ) with the
	     comment "contact should never be rotated".
	     @param rotation [EN] World-space rotation (unused).
	                     [RU] Поворот в мировых координатах (не используется).
	[RU] idAFConstraint_Contact::Rotate: никогда не должен вызываться для
	     контакта (та же причина, что и у Translate). В оригинале только
	     assert( 0 ) с комментарием "contact should never be rotated".
	====================
*/
void idAFConstraint_Contact::Rotate( const idRotation &rotation ) {
	assert( 0 );	// contact should never be rotated
}

/*
================
idAFConstraint_Contact::GetCenter
================
*/
/*
	====================
	[EN] idAFConstraint_Contact::GetCenter: returns the contact point in world
	     coordinates (contact.point copied from the collision info in Setup()).
	     @param center [EN] Output contact point position in world coordinates
	                   (world units).
	                   [RU] Выходная точка контакта в мировых координатах
	                   (мировые единицы).
	[RU] idAFConstraint_Contact::GetCenter: возвращает точку контакта в мировых
	     координатах (contact.point, скопированная из данных столкновения в
	     Setup()).
	====================
*/
void idAFConstraint_Contact::GetCenter( idVec3 &center ) {
	center = contact.point;
}

/*
================
idAFConstraint_Contact::DebugDraw
================
*/
/*
	====================
	[EN] idAFConstraint_Contact::DebugDraw: draws a white normal line from the
	     contact point 6 units along contact.normal, plus two white tangent lines
	     (+/-2 units along two vectors perpendicular to the normal) forming a
	     cross at the contact point. Uses gameRenderWorld debug drawing.
	[RU] idAFConstraint_Contact::DebugDraw: рисует белую линию нормали из точки
	     контакта длиной 6 единиц вдоль contact.normal, а также две белые
	     касательные линии (+/-2 единицы вдоль двух векторов, перпендикулярных
	     нормали), образующие крест в точке контакта. Использует отладочную
	     отрисовку gameRenderWorld.
	====================
*/
void idAFConstraint_Contact::DebugDraw( void ) {
	// [EN] Locals: x, y — two orthogonal unit vectors perpendicular to contact.normal, obtained by NormalVectors(x, y), used to draw the tangent cross.
	// [RU] Локальные переменные: x, y — два ортогональных единичных вектора, перпендикулярных contact.normal, получаются через NormalVectors(x, y) и используются для креста касательных.
	idVec3 x, y;
	// [EN] Compute a tangent basis (x, y) in the contact plane, then draw the normal as a white 6-unit line and the two tangent lines at +/-2 units; all three share the contact point.
	// [RU] Вычисляем касательный базис (x, y) в плоскости контакта, затем рисуем нормаль белой линией длиной 6 единиц и две касательные линии по +/-2 единицы; все три проходят через точку контакта.
	contact.normal.NormalVectors( x, y );
	gameRenderWorld->DebugLine( colorWhite, contact.point, contact.point + 6.0f * contact.normal );
	gameRenderWorld->DebugLine( colorWhite, contact.point - 2.0f * x, contact.point + 2.0f * x );
	gameRenderWorld->DebugLine( colorWhite, contact.point - 2.0f * y, contact.point + 2.0f * y );
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_ContactFriction.
	     Helper constraint that implements LCP friction for one
	     idAFConstraint_Contact. It is created lazily by
	     idAFConstraint_Contact::ApplyFriction, owned by that contact (deleted in
	     its destructor), re-setup every frame via Setup(cc) because contact
	     objects are recycled, and added each frame via Add() as a frame
	     constraint. Add() builds either:
	     - 1 row along a single body1 friction direction (anisotropic friction,
	       when idAFBody::GetFrictionDirection returns true), or
	     - 2 orthogonal rows in the contact plane (isotropic friction), and
	     - optionally one extra motor row if body1 has a contact motor direction
	       and positive motor force (drives/drag surface velocity at the contact,
	       e.g. conveyor belts or driven wheels).
	     Friction rows set boxConstraint = cc and boxIndex = 0 so the LCP solver
	     scales their [-friction, +friction] bounds by the contact's normal
	     impulse multiplier (Coulomb box friction). Its own Evaluate() and
	     ApplyFriction() are empty no-ops; Translate/Rotate/DebugDraw are empty.
	[RU] Обзор раздела: idAFConstraint_ContactFriction.
	     Вспомогательное ограничение, реализующее LCP-трение для одного
	     idAFConstraint_Contact. Создаётся лениво в
	     idAFConstraint_Contact::ApplyFriction, принадлежит этому контакту
	     (удаляется в его деструкторе), каждый кадр перенастраивается через
	     Setup(cc) (объекты контактов переиспользуются) и добавляется каждый кадр
	     через Add() как frame-ограничение. Add() строит либо 1 строку вдоль
	     единственного направления трения body1 (анизотропное трение, когда
	     idAFBody::GetFrictionDirection возвращает true), либо 2 ортогональные
	     строки в плоскости контакта (изотропное трение), а также (необязательно)
	     дополнительную строку мотора, если у body1 заданы направление контактного
	     мотора и положительная сила мотора (задаёт/тянет поверхностную скорость
	     в контакте — например, конвейерные ленты или ведущие колёса). Строки
	     трения задают boxConstraint = cc и boxIndex = 0, чтобы решатель LCP
	     масштабировал их границы [-friction, +friction] множителем нормального
	     импульса контакта (box-трение Кулона). Собственные Evaluate() и
	     ApplyFriction() — пустые; Translate/Rotate/DebugDraw тоже пустые.
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_ContactFriction
//
//===============================================================

/*
================
idAFConstraint_ContactFriction::idAFConstraint_ContactFriction
================
*/
/*
	====================
	[EN] idAFConstraint_ContactFriction: constructor. Sets type
	     CONSTRAINT_FRICTION, name "contactFriction", InitSize(2) (up to two
	     tangential friction rows; may grow to 3 when a motor row is appended),
	     cc = NULL (linked to a contact in Setup), allowPrimary = false and
	     frameConstraint = true.
	[RU] idAFConstraint_ContactFriction: конструктор. Задаёт тип
	     CONSTRAINT_FRICTION, имя "contactFriction", InitSize(2) (до двух
	     касательных строк трения; может вырасти до 3 при добавлении строки
	     мотора), cc = NULL (связывается с контактом в Setup),
	     allowPrimary = false и frameConstraint = true.
	====================
*/
idAFConstraint_ContactFriction::idAFConstraint_ContactFriction( void ) {
	type = CONSTRAINT_FRICTION;
	name = "contactFriction";
	InitSize( 2 );
	cc = NULL;
	fl.allowPrimary = false;
	fl.frameConstraint = true;
}

/*
================
idAFConstraint_ContactFriction::Setup
================
*/
/*
	====================
	[EN] idAFConstraint_ContactFriction::Setup: links this friction helper to
	     the contact constraint it belongs to. Stores cc (not owned) and copies
	     cc's body1/body2 pointers so the constraint's J1/J2 rows apply to the
	     right bodies. Must be called again every frame because the same contact
	     object may be reused for another body pair.
	     @param cc [EN] Contact constraint whose contact point/normal and bodies
	                define the friction rows.
	                [RU] Ограничение контакта, чьи точка/нормаль контакта и тела
	                определяют строки трения.
	[RU] idAFConstraint_ContactFriction::Setup: связывает помощник трения с
	     ограничением контакта, которому он принадлежит. Сохраняет cc (не
	     владеет им) и копирует указатели body1/body2 из cc, чтобы строки J1/J2
	     применялись к правильным телам. Нужно вызывать каждый кадр заново, так
	     как один и тот же объект контакта может переиспользоваться для другой
	     пары тел.
	====================
*/
void idAFConstraint_ContactFriction::Setup( idAFConstraint_Contact *cc ) {
	this->cc = cc;
	body1 = cc->GetBody1();
	body2 = cc->GetBody2();
}

/*
================
idAFConstraint_ContactFriction::Evaluate
================
*/
/*
	====================
	[EN] idAFConstraint_ContactFriction::Evaluate: intentionally does nothing
	     ("do nothing"); friction rows are built only in Add().
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_ContactFriction::Evaluate: намеренно ничего не делает;
	     строки трения строятся только в Add().
	====================
*/
void idAFConstraint_ContactFriction::Evaluate( float invTimeStep ) {
	// [EN] Existing note "do nothing": no rows are generated in the normal Evaluate pass.
	// [RU] Пояснение к заметке "do nothing": в обычном проходе Evaluate строки не генерируются.
	// do nothing
}

/*
================
idAFConstraint_ContactFriction::ApplyFriction
================
*/
/*
	====================
	[EN] idAFConstraint_ContactFriction::ApplyFriction: intentionally does
	     nothing ("do nothing"); the friction effect comes from the LCP rows
	     returned by Add().
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	[RU] idAFConstraint_ContactFriction::ApplyFriction: намеренно ничего не делает;
	     эффект трения дают строки LCP из Add().
	====================
*/
void idAFConstraint_ContactFriction::ApplyFriction( float invTimeStep ) {
	// [EN] Existing note "do nothing": friction is not applied in a separate velocity pass.
	// [RU] Пояснение к заметке "do nothing": отдельного прохода по скоростям для трения нет.
	// do nothing
}

/*
================
idAFConstraint_ContactFriction::Add
================
*/
/*
	====================
	[EN] idAFConstraint_ContactFriction::Add: builds the LCP friction rows for
	     the associated contact and registers this helper as a frame constraint.
	     Steps:
	     1) physics = phys; friction = body1->GetContactFriction() *
	        physics->GetContactFrictionScale() (note: body2's friction is not
	        combined here yet).
	     2) If body1 has one friction direction (body1->GetFrictionDirection(dir1)
	        returns true): project dir1 into the contact plane, normalize it, and
	        build a single 1x6 row J1 = [dir1, r x dir1] with
	        r = contact point - body1 origin and c1[0] = 0; if body2 exists,
	        J2 = [-dir1, r2 x (-dir1)] and c2[0] = 0. Bounds [-friction, +friction],
	        boxConstraint = cc, boxIndex[0] = 0.
	        Original quirk (likely a bug, preserved): the projection line reads
	        "dir1 -= dir1 * normal * dir1;". Because operator* is left-associative
	        and idVec3 * idVec3 is a dot product, it actually evaluates to
	        dir1 - (dir1 . normal) * dir1 (the last factor is dir1, not normal), so
	        unless dir1 already lies in the contact plane it only rescales dir1 and
	        the following Normalize() restores its original direction; the intended
	        expression was probably "dir1 -= dir1 * normal * normal;".
	        Another quirk: body2's contact friction is NOT compared/min'ed in this
	        one-direction branch (unlike the isotropic branch below).
	     3) Otherwise (isotropic friction): get two unit directions dir1, dir2
	        perpendicular to the contact normal (NormalVectors), build two rows in
	        J1/J2 (each [dir, r x dir] with opposite signs for body2), zero c1/c2.
	        If body2 exists and body2->GetContactFriction() < friction, friction is
	        replaced by body2's contact friction. Original quirk: at this point
	        'friction' already includes physics->GetContactFrictionScale() from
	        step 1, while body2's value is raw, so the comparison mixes a scaled
	        body1 value with an unscaled body2 value and the result may lose the
	        scale factor. Both rows get bounds [-friction, +friction],
	        boxConstraint = cc, boxIndex[0] = boxIndex[1] = 0 (Coulomb bounds
	        proportional to the contact normal impulse).
	     4) Optional contact motor: if body1 has a motor direction
	        (GetContactMotorDirection) and GetContactMotorForce() > 0, project the
	        motor direction into the contact plane, normalize, and append one row
	        at newRow = current row count: J1 row [-dir1, r x (-dir1)],
	        c1[newRow] = body1->GetContactMotorVelocity() (desired tangential
	        velocity); if body2 exists, J2 row [-dir1, r x (-dir1)] — original
	        code uses the SAME sign as body1 here (unlike normal/friction rows) —
	        and c2[newRow] = 0. Motor bounds are
	        [-GetContactMotorForce(), +GetContactMotorForce()] (force-limited,
	        not scaled by the normal impulse) and boxIndex[newRow] = -1.
	     5) physics->AddFrameConstraint(this); return true (always adds the
	        constraint).
	     @param phys [EN] Physics object (articulated figure) that will solve this
	                 frame; stored in physics.
	                 [RU] Физический объект (сочленённая фигура), решающий этот
	                 кадр; сохраняется в physics.
	     @param invTimeStep [EN] Inverse physics time step 1/dt in 1/s (unused).
	                        [RU] Обратный шаг физики 1/dt в 1/с (не используется).
	     @return [EN] Always true (the friction constraint was added).
	             [RU] Всегда true (ограничение трения добавлено).
	[RU] idAFConstraint_ContactFriction::Add: строит строки LCP-трения для
	     связанного контакта и регистрирует помощник как frame-ограничение. Шаги:
	     1) physics = phys; friction = body1->GetContactFriction() *
	     physics->GetContactFrictionScale() (трение body2 здесь пока не
	     учитывается). 2) Если у body1 есть одно направление трения
	     (GetFrictionDirection(dir1)): проецируем dir1 в плоскость контакта,
	     нормируем и строим одну строку 1x6 J1 = [dir1, r x dir1],
	     r = точка контакта - origin body1, c1[0] = 0; при наличии body2 —
	     J2 = [-dir1, r2 x (-dir1)], c2[0] = 0. Границы [-friction, +friction],
	     boxConstraint = cc, boxIndex[0] = 0. Особенность оригинала (похоже на
	     ошибку, сохранено): строка проекции записана как
	     "dir1 -= dir1 * normal * dir1;". Так как operator* левоассоциативен, а
	     idVec3 * idVec3 — скалярное произведение, выражение фактически равно
	     dir1 - (dir1 . normal) * dir1 (последний множитель — dir1, а не normal),
	     поэтому если dir1 изначально не лежит в плоскости контакта, оно лишь
	     масштабируется, а следующий Normalize() возвращает исходное направление;
	     задумывалось, вероятно, "dir1 -= dir1 * normal * normal;". Ещё одна
	     особенность: в этой однонаправленной ветке трение body2 НЕ сравнивается/не
	     берётся минимум (в отличие от изотропной ветки ниже). 3) Иначе
	     (изотропное трение):
	     берём два единичных направления dir1, dir2, перпендикулярных нормали
	     контакта (NormalVectors), строим по строке в J1/J2 (каждая [dir, r x dir]
	     с противоположными знаками для body2), обнуляем c1/c2. Если body2 есть и
	     body2->GetContactFriction() < friction, friction заменяется трением
	     контакта body2. Особенность оригинала: к этому моменту 'friction' уже
	     включает physics->GetContactFrictionScale() из шага 1, а значение body2
	     берётся без масштаба, поэтому сравнение смешивает масштабированное
	     значение body1 с немасштабированным body2, и результат может потерять
	     масштаб. Обе строки получают границы [-friction, +friction],
	     boxConstraint = cc, boxIndex[0] = boxIndex[1] = 0 (границы Кулона,
	     пропорциональные нормальному импульсу контакта). 4) Необязательный
	     контактный мотор: если у body1 задано направление мотора
	     (GetContactMotorDirection) и GetContactMotorForce() > 0, проецируем
	     направление мотора в плоскость контакта, нормируем и добавляем строку
	     newRow = текущее число строк: J1 [-dir1, r x (-dir1)],
	     c1[newRow] = body1->GetContactMotorVelocity() (желаемая касательная
	     скорость); при наличии body2 — J2 [-dir1, r x (-dir1)] (в оригинале знак
	     ТОТ ЖЕ, что у body1, в отличие от строк нормали/трения) и
	     c2[newRow] = 0. Границы мотора
	     [-GetContactMotorForce(), +GetContactMotorForce()] (ограничение по силе,
	     не масштабируется нормальным импульсом), boxIndex[newRow] = -1.
	     5) physics->AddFrameConstraint(this); возврат true (ограничение
	     добавляется всегда).
	====================
*/
bool idAFConstraint_ContactFriction::Add( idPhysics_AF *phys, float invTimeStep ) {
	// [EN] Locals: r — lever arm from a body origin to the contact point; dir1, dir2 — friction/motor directions in the contact plane (dir2 only in the isotropic branch, dir1 overwritten by the motor direction); friction — friction bound for the rows; newRow — index of the appended motor row (current row count).
	// [RU] Локальные переменные: r — плечо от origin тела до точки контакта; dir1, dir2 — направления трения/мотора в плоскости контакта (dir2 только в изотропной ветке, dir1 перезаписывается направлением мотора); friction — предел трения для строк; newRow — индекс добавляемой строки мотора (текущее число строк).
	idVec3 r, dir1, dir2;
	float friction;
	int newRow;

	// [EN] Remember the owning physics object and compute the base friction bound from body1's contact friction times the AF's contact friction scale. Note body2's friction is handled separately (and inconsistently) in the isotropic branch below.
	// [RU] Запоминаем владеющий физический объект и вычисляем базовый предел трения из трения контакта body1, умноженного на масштаб трения контактов AF. Трение body2 обрабатывается отдельно (и несогласованно) в изотропной ветке ниже.
	physics = phys;

	friction = body1->GetContactFriction() * physics->GetContactFrictionScale();

	// [EN] Existing note: if body1 has only one friction direction (anisotropic friction, configured through idAFBody::SetFrictionDirection), only one friction row is generated along that direction; otherwise two orthogonal rows are generated (else branch).
	// [RU] Пояснение к существующей заметке: если у body1 задано только одно направление трения (анизотропное трение через idAFBody::SetFrictionDirection), генерируется одна строка трения вдоль этого направления; иначе генерируются две ортогональные строки (ветка else).
	// if the body only has friction in one direction
	if ( body1->GetFrictionDirection( dir1 ) ) {
		// [EN] Existing note says "project the friction direction into the contact plane", but the original code is "dir1 -= dir1 * normal * dir1;". Because operator* is left-associative and idVec3 * idVec3 is a dot product, this evaluates as dir1 - (dir1 . normal) * dir1 (last factor is dir1, not normal): it does not remove the normal component, only rescales dir1, and the following Normalize() restores its direction unless dir1 already lay in the plane. Likely a typo for "... * normal * normal"; preserved as original behavior. J1/J2 then contain one row each with lever arm r from each body's origin; c1/c2 are zero.
		// [RU] Пояснение к существующей заметке «project the friction direction into the contact plane»: в оригинале код "dir1 -= dir1 * normal * dir1;". Так как operator* левоассоциативен, а idVec3 * idVec3 — скалярное произведение, выражение равно dir1 - (dir1 . normal) * dir1 (последний множитель dir1, а не normal): нормальная составляющая не убирается, dir1 лишь масштабируется, и следующий Normalize() восстанавливает направление, если dir1 изначально не лежал в плоскости. Похоже на опечатку вместо "... * normal * normal"; сохранено как в оригинале. J1/J2 содержат по одной строке с плечом r от origin каждого тела; c1/c2 нулевые.
		// project the friction direction into the contact plane
		dir1 -= dir1 * cc->GetContact().normal * dir1;
		dir1.Normalize();

		r = cc->GetContact().point - body1->GetWorldOrigin();

		J1.SetSize( 1, 6 );
		J1.SubVec6(0).SubVec3(0) = dir1;
		J1.SubVec6(0).SubVec3(1) = r.Cross( dir1 );
		c1.SetSize( 1 );
		c1[0] = 0.0f;

		if ( body2 ) {
			r = cc->GetContact().point - body2->GetWorldOrigin();

			J2.SetSize( 1, 6 );
			J2.SubVec6(0).SubVec3(0) = -dir1;
			J2.SubVec6(0).SubVec3(1) = r.Cross( -dir1 );
			c2.SetSize( 1 );
			c2[0] = 0.0f;
		}

	// [EN] Single friction row bounds: impulse may act in either direction along dir1 within [-friction, +friction]. boxConstraint = cc and boxIndex[0] = 0 tell the LCP solver that these bounds are scaled by the contact's normal multiplier (row 0 of the contact constraint): |friction impulse| <= friction * normal impulse.
	// [RU] Границы единственной строки трения: импульс может действовать в обе стороны вдоль dir1 в пределах [-friction, +friction]. boxConstraint = cc и boxIndex[0] = 0 сообщают решателю LCP, что границы масштабируются нормальным множителем контакта (строка 0 ограничения контакта): |импульс трения| <= friction * нормальный импульс.
		lo[0] = -friction;
		hi[0] = friction;
		boxConstraint = cc;
		boxIndex[0] = 0;
	}
	else {
		// [EN] Existing note: NormalVectors(dir1, dir2) returns two orthonormal unit vectors perpendicular to the contact normal, used as the two isotropic tangential friction directions. Rows are built in J1/J2 with lever arm r from each body's origin (opposite signs for body2); c1/c2 are zero.
		// [RU] Пояснение к существующей заметке: NormalVectors(dir1, dir2) возвращает два ортонормированных единичных вектора, перпендикулярных нормали контакта; они задают два изотропных касательных направления трения. Строки строятся в J1/J2 с плечом r от origin каждого тела (противоположные знаки для body2); c1/c2 нулевые.
		// get two friction directions orthogonal to contact normal
		cc->GetContact().normal.NormalVectors( dir1, dir2 );

		r = cc->GetContact().point - body1->GetWorldOrigin();

		J1.SetSize( 2, 6 );
		J1.SubVec6(0).SubVec3(0) = dir1;
		J1.SubVec6(0).SubVec3(1) = r.Cross( dir1 );
		J1.SubVec6(1).SubVec3(0) = dir2;
		J1.SubVec6(1).SubVec3(1) = r.Cross( dir2 );
		c1.SetSize( 2 );
		c1[0] = c1[1] = 0.0f;

		if ( body2 ) {
			r = cc->GetContact().point - body2->GetWorldOrigin();

			J2.SetSize( 2, 6 );
			J2.SubVec6(0).SubVec3(0) = -dir1;
			J2.SubVec6(0).SubVec3(1) = r.Cross( -dir1 );
			J2.SubVec6(1).SubVec3(0) = -dir2;
			J2.SubVec6(1).SubVec3(1) = r.Cross( -dir2 );
			c2.SetSize( 2 );
			c2[0] = c2[1] = 0.0f;

	// [EN] Original quirk: body2's contact friction is compared with 'friction' (which was already scaled by physics->GetContactFrictionScale() at the top) and, if smaller, replaces it raw — without multiplying body2's value by the scale factor. Also this minimum is applied only in the isotropic two-direction branch, never in the one-direction branch.
	// [RU] Особенность оригинала: трение контакта body2 сравнивается с 'friction' (уже умноженным на physics->GetContactFrictionScale() в начале) и, если оно меньше, заменяет его без умножения на масштаб. Кроме того, этот минимум применяется только в изотропной ветке с двумя направлениями, но не в однонаправленной ветке.
			if ( body2->GetContactFriction() < friction ) {
				friction = body2->GetContactFriction();
			}
		}

	// [EN] Bounds for both tangential rows: [-friction, +friction] each; boxConstraint = cc and boxIndex[0] = boxIndex[1] = 0 scale both bounds by the same contact normal impulse multiplier (isotropic Coulomb friction inside a square box approximation).
	// [RU] Границы обеих касательных строк: по [-friction, +friction]; boxConstraint = cc и boxIndex[0] = boxIndex[1] = 0 масштабируют обе границы одним и тем же нормальным импульсом контакта (изотропное трение Кулона в приближении квадратного бокса).
		lo[0] = -friction;
		hi[0] = friction;
		boxConstraint = cc;
		boxIndex[0] = 0;
		lo[1] = -friction;
		hi[1] = friction;
		boxIndex[1] = 0;
	}

	// [EN] Optional contact motor: active only if body1 has a contact motor direction AND positive motor force. The motor direction is nominally projected into the contact plane and normalized, then ONE extra row is appended to J1/J2 (index newRow = previous row count, 1 or 2): J1 row = [-dir1, r x (-dir1)], c1[newRow] = body1->GetContactMotorVelocity() (desired tangential surface velocity in units/s). Original quirk (same left-associativity issue as in the friction branch): the next line "dir1 -= dir1 * normal * dir1;" evaluates as dir1 - (dir1 . normal) * dir1, so the normal component is not actually removed (likely a bug, preserved). Another quirk: if body2 exists, its motor row is also [-dir1, r x (-dir1)] — the same sign as body1, unlike the normal/friction rows which negate it for body2 (also likely a copy-paste issue). Note dir1 is reused from the friction branch above and overwritten here.
	// [RU] Необязательный контактный мотор: активен, только если у body1 задано направление контактного мотора И положительная сила мотора. Направление мотора номинально проецируется в плоскость контакта и нормируется, затем в J1/J2 добавляется ОДНА строка (индекс newRow = предыдущее число строк, 1 или 2): строка J1 = [-dir1, r x (-dir1)], c1[newRow] = body1->GetContactMotorVelocity() (желаемая касательная скорость поверхности в ед/с). Особенность оригинала (та же левоассоциативность, что и в ветке трения): следующая строка "dir1 -= dir1 * normal * dir1;" равна dir1 - (dir1 . normal) * dir1, то есть нормальная составляющая фактически не убирается (похоже на ошибку, сохранено). Ещё одна особенность: при наличии body2 её строка мотора тоже [-dir1, r x (-dir1)] — тот же знак, что у body1, в отличие от строк нормали/трения, где для body2 знак противоположный (тоже похоже на ошибку копирования). Переменная dir1 переиспользуется из ветки трения выше и здесь перезаписывается.
	if ( body1->GetContactMotorDirection( dir1 ) && body1->GetContactMotorForce() > 0.0f ) {
	// [EN] Existing note "project the motor force direction into the contact plane": the intent is to remove the normal component of the motor direction dir1, but see the note above — the actual expression dir1 -= dir1 * normal * dir1 computes dir1 - (dir1 . normal) * dir1 because of left-to-right associativity, so the projection is effectively only a rescale followed by Normalize(). Preserved as original behavior.
	// [RU] Пояснение к существующей заметке «project the motor force direction into the contact plane»: подразумевалось убрать нормальную составляющую направления мотора dir1, но см. пояснение выше — фактическое выражение dir1 -= dir1 * normal * dir1 из-за левоассоциативности вычисляет dir1 - (dir1 . normal) * dir1, поэтому «проекция» на деле сводится к масштабированию и последующей нормализации. Сохранено как в оригинале.
		// project the motor force direction into the contact plane
		dir1 -= dir1 * cc->GetContact().normal * dir1;
		dir1.Normalize();

		r = cc->GetContact().point - body1->GetWorldOrigin();

		newRow = J1.GetNumRows();
		J1.ChangeSize( newRow+1, J1.GetNumColumns() );
		J1.SubVec6(newRow).SubVec3(0) = -dir1;
		J1.SubVec6(newRow).SubVec3(1) = r.Cross( -dir1 );
		c1.ChangeSize( newRow+1 );
		c1[newRow] = body1->GetContactMotorVelocity();

		// [EN] Motor row for body2: same lever-arm formula relative to body2's origin, but the original code keeps -dir1 (same sign as body1's motor row) instead of negating it; c2[newRow] is set to 0 while c1[newRow] holds the target motor velocity.
		// [RU] Строка мотора для body2: та же формула плеча относительно origin body2, но в оригинале остаётся -dir1 (тот же знак, что у строки мотора body1) без инвертирования; c2[newRow] = 0, тогда как c1[newRow] содержит целевую скорость мотора.
		if ( body2 ) {
			r = cc->GetContact().point - body2->GetWorldOrigin();

			J2.ChangeSize( newRow+1, J2.GetNumColumns() );
			J2.SubVec6(newRow).SubVec3(0) = -dir1;
			J2.SubVec6(newRow).SubVec3(1) = r.Cross( -dir1 );
			c2.ChangeSize( newRow+1 );
			c2[newRow] = 0.0f;
		}

	// [EN] Motor row bounds: [-GetContactMotorForce(), +GetContactMotorForce()] (the motor is limited by force, not Coulomb-scaled by the contact normal impulse); boxIndex[newRow] = -1 marks the row as not box-bounded.
	// [RU] Границы строки мотора: [-GetContactMotorForce(), +GetContactMotorForce()] (мотор ограничен силой, а не масштабируется кулоновски нормальным импульсом контакта); boxIndex[newRow] = -1 помечает строку как не box-ограниченную.
		lo[newRow] = -body1->GetContactMotorForce();
		hi[newRow] = body1->GetContactMotorForce();
		boxIndex[newRow] = -1;
	}

	// [EN] Register this helper as a frame constraint for the current step and report success (always true — the caller Contact::ApplyFriction ignores the return value).
	// [RU] Регистрируем помощник как frame-ограничение на текущий шаг и сообщаем об успехе (всегда true — вызывающий Contact::ApplyFriction игнорирует результат).
	physics->AddFrameConstraint( this );

	return true;
}

/*
================
idAFConstraint_ContactFriction::Translate
================
*/
/*
	====================
	[EN] idAFConstraint_ContactFriction::Translate: empty no-op — contact
	     friction rows are rebuilt from scratch every frame in Setup()/Add() and
	     no persistent world geometry is stored here.
	     @param translation [EN] World-space translation vector (unused).
	                        [RU] Вектор переноса в мировых координатах (не
	                        используется).
	[RU] idAFConstraint_ContactFriction::Translate: пустая заглушка — строки
	     трения контакта каждый кадр строятся заново в Setup()/Add(), постоянной
	     мировой геометрии здесь нет.
	====================
*/
void idAFConstraint_ContactFriction::Translate( const idVec3 &translation ) {
}

/*
================
idAFConstraint_ContactFriction::Rotate
================
*/
/*
	====================
	[EN] idAFConstraint_ContactFriction::Rotate: empty no-op for the same reason
	     as Translate.
	     @param rotation [EN] World-space rotation (unused).
	                     [RU] Поворот в мировых координатах (не используется).
	[RU] idAFConstraint_ContactFriction::Rotate: пустая заглушка по той же
	     причине, что и Translate.
	====================
*/
void idAFConstraint_ContactFriction::Rotate( const idRotation &rotation ) {
}

/*
================
idAFConstraint_ContactFriction::DebugDraw
================
*/
/*
	====================
	[EN] idAFConstraint_ContactFriction::DebugDraw: empty no-op — the original
	     code draws nothing for the friction helper itself (the contact's own
	     DebugDraw shows the contact point and normal).
	[RU] idAFConstraint_ContactFriction::DebugDraw: пустая заглушка — в оригинале
	     помощник трения ничего не рисует (точку и нормаль контакта показывает
	     собственный DebugDraw контакта).
	====================
*/
void idAFConstraint_ContactFriction::DebugDraw( void ) {
}


/*
===============================================================================
	[EN] Section overview: idAFConstraint_ConeLimit.
	     Angular limit that constrains an axis fixed on body1 to stay inside a
	     cone attached to body2 (or the master body / world). It is used by
	     hinges (idAFConstraint_Hinge::SetLimit) and ball-and-socket joints. It
	     has one unilateral constraint row (lo[0] = 0) that activates only when
	     the body1 axis leaves the cone (axis dot product with cone axis drops
	     below cos(coneHalfAngle)). Its coneAnchor, coneAxis, body1Axis,
	     cosAngle, sinHalfAngle/cosHalfAngle and epsilon fields are set by
	     Setup()/SetEpsilon(), not by the constructor. Only the constructor and
	     the original Setup banner notes fall inside this part's line range;
	     the rest of the class continues in the next part.
	[RU] Обзор раздела: idAFConstraint_ConeLimit.
	     Угловой предел, удерживающий ось, закреплённую на body1, внутри конуса,
	     привязанного к body2 (или мастер-телу / миру). Используется шарнирами
	     (idAFConstraint_Hinge::SetLimit) и шарнирами типа шар-гнездо. Имеет одну
	     одностороннюю строку ограничения (lo[0] = 0), которая включается, только
	     когда ось body1 выходит из конуса (скалярное произведение с осью конуса
	     становится меньше cos(половины угла конуса)). Поля coneAnchor, coneAxis,
	     body1Axis, cosAngle, sinHalfAngle/cosHalfAngle и epsilon задаются в
	     Setup()/SetEpsilon(), а не конструктором. В диапазон этой части попадают
	     только конструктор и оригинальные пояснения баннера Setup; остальная
	     часть класса — в следующей части.
===============================================================================
*/
//===============================================================
//
//	idAFConstraint_ConeLimit
//
//===============================================================

/*
================
idAFConstraint_ConeLimit::idAFConstraint_ConeLimit
================
*/
/*
	====================
	[EN] idAFConstraint_ConeLimit: constructor. Sets type CONSTRAINT_CONELIMIT,
	     name "coneLimit", InitSize(1) (one limit row), allowPrimary = false and
	     frameConstraint = true (the limit is added per frame through Add()).
	     Original behavior: the geometry/scalar fields (coneAnchor, coneAxis,
	     body1Axis, cosAngle, sinHalfAngle, cosHalfAngle, epsilon) are NOT
	     initialized here; call Setup() (and optionally SetEpsilon()) before use.
	[RU] idAFConstraint_ConeLimit: конструктор. Задаёт тип CONSTRAINT_CONELIMIT,
	     имя "coneLimit", InitSize(1) (одна строка предела), allowPrimary = false
	     и frameConstraint = true (предел добавляется каждый кадр через Add()).
	     Так в оригинале: поля геометрии и скаляров (coneAnchor, coneAxis,
	     body1Axis, cosAngle, sinHalfAngle, cosHalfAngle, epsilon) здесь НЕ
	     инициализируются; перед использованием нужно вызвать Setup() (и при
	     желании SetEpsilon()).
	====================
*/
idAFConstraint_ConeLimit::idAFConstraint_ConeLimit( void ) {
	type = CONSTRAINT_CONELIMIT;
	name = "coneLimit";
	InitSize( 1 );
	fl.allowPrimary = false;
	fl.frameConstraint = true;
}

/*
===============================================================================
	[EN] Translation of the existing English parameter notes in the banner
	     below (describing idAFConstraint_ConeLimit::Setup):
	     - the coneAnchor is the top (apex) of the cone in body2 space;
	     - the coneAxis is the direction of the cone axis in body2 space;
	     - the coneAngle is the full opening angle of the cone hull at the top
	       (in degrees; Setup stores cos(coneAngle / 2) as the limit threshold);
	     - the body1Axis is the axis in body1 space that must stay inside the
	       cone.
	[RU] Перевод существующих английских пояснений к параметрам в баннере ниже
	     (описывают idAFConstraint_ConeLimit::Setup):
	     - coneAnchor — вершина конуса в пространстве body2;
	     - coneAxis — направление оси конуса в пространстве body2;
	     - coneAngle — полный угол раствора конуса при вершине (в градусах;
	       Setup сохраняет cos(coneAngle / 2) как порог ограничения);
	     - body1Axis — ось в пространстве body1, которая должна оставаться
	       внутри конуса.
===============================================================================
*/

/*
================
idAFConstraint_ConeLimit::Setup

  the coneAnchor is the top of the cone in body2 space
  the coneAxis is the axis of the cone in body2 space
  the coneAngle is the angle the cone hull makes at the top
  the body1Axis is the axis in body1 space that should stay within the cone
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::Setup: configures this cone limit constraint.
     A cone limit keeps an axis fixed on body1 (body1Axis, in body1 local space)
     inside a circular cone whose apex (coneAnchor) and center axis (coneAxis)
     are given in body2 local space (or in world space when body2 is NULL, i.e.
     the limit is relative to the "master" body or to the world). Joints use it
     to restrict bending (for example a hinge limit, or the angular limit of a
     ball-and-socket / universal joint such as a neck or shoulder).
[RU] idAFConstraint_ConeLimit::Setup: настраивает ограничение-конус.
     Ограничение удерживает ось, закреплённую на body1 (body1Axis, в локальных
     координатах body1), внутри кругового конуса, вершина (coneAnchor) и ось
     (coneAxis) которого заданы в локальных координатах body2 (или в мировых,
     если body2 == NULL, то есть конус привязан к «мастеру»-телу либо к миру).
     Ограничение используется суставами для ограничения сгиба (например, лимит
     шарнира или угловой лимит шарнира «шар в гнезде»/универсального — шея,
     плечо и т.п.).
@param b1 [EN] first constrained body whose axis is kept inside the cone [RU] первое тело, чья ось удерживается внутри конуса
@param b2 [EN] second (reference) body that defines the cone, or NULL for the master body / world [RU] второе (опорное) тело, задающее конус, или NULL для мастер-тела / мира
@param coneAnchor [EN] cone apex position in body2 local space [RU] положение вершины конуса в локальном пространстве body2
@param coneAxis [EN] cone center direction in body2 local space (normalized here) [RU] направление оси конуса в локальном пространстве body2 (здесь нормализуется)
@param coneAngle [EN] full cone opening angle in degrees; the axis may deviate from coneAxis by coneAngle/2 [RU] полный угол раскрытия конуса в градусах; ось может отклоняться от coneAxis на coneAngle/2
@param body1Axis [EN] direction on body1 that must stay inside the cone, body1 local space (normalized here) [RU] направление на body1, которое должно оставаться внутри конуса, локальное пространство body1 (здесь нормализуется)
====================
*/
void idAFConstraint_ConeLimit::Setup( idAFBody *b1, idAFBody *b2, const idVec3 &coneAnchor, const idVec3 &coneAxis, const float coneAngle, const idVec3 &body1Axis ) {
	this->body1 = b1;
	this->body2 = b2;
	this->coneAxis = coneAxis;
	this->coneAxis.Normalize();
	this->coneAnchor = coneAnchor;
	this->body1Axis = body1Axis;
	this->body1Axis.Normalize();
	this->cosAngle = (float) cos( DEG2RAD( coneAngle * 0.5f ) );
	this->sinHalfAngle = (float) sin( DEG2RAD( coneAngle * 0.25f ) );
	this->cosHalfAngle = (float) cos( DEG2RAD( coneAngle * 0.25f ) );
}

/*
================
idAFConstraint_ConeLimit::SetAnchor
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::SetAnchor: replaces the cone apex position. The vector is stored as-is in body2 local space (or world space when body2 is NULL).
[RU] idAFConstraint_ConeLimit::SetAnchor: заменяет положение вершины конуса. Вектор сохраняется как есть в локальном пространстве body2 (или в мировом, если body2 == NULL).
@param coneAnchor [EN] new cone apex position in body2 local space [RU] новое положение вершины конуса в локальном пространстве body2
====================
*/
void idAFConstraint_ConeLimit::SetAnchor( const idVec3 &coneAnchor ) {
	this->coneAnchor = coneAnchor;
}

/*
================
idAFConstraint_ConeLimit::SetBody1Axis
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::SetBody1Axis: replaces the axis on body1 that must stay inside the cone. Unlike Setup(), this setter does NOT normalize the vector, so the caller is expected to pass a unit-length direction.
[RU] idAFConstraint_ConeLimit::SetBody1Axis: заменяет ось на body1, которая должна оставаться внутри конуса. В отличие от Setup(), этот сеттер НЕ нормализует вектор, поэтому вызывающий код должен передавать единичное направление.
@param body1Axis [EN] new controlled axis in body1 local space [RU] новая контролируемая ось в локальном пространстве body1
====================
*/
void idAFConstraint_ConeLimit::SetBody1Axis( const idVec3 &body1Axis ) {
	this->body1Axis = body1Axis;
}

/*
================
idAFConstraint_ConeLimit::Evaluate
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::Evaluate: empty override (original comment: "do nothing"). Cone limits are not evaluated like joints; instead the owning joint calls Add() from its own Evaluate() to decide whether the cone is violated and to register the limit as a frame constraint.
[RU] idAFConstraint_ConeLimit::Evaluate: пустая переопределённая функция (исходный комментарий: «do nothing» — ничего не делает). Конус не вычисляется как обычный сустав; вместо этого владеющий сустав вызывает Add() из своего Evaluate(), чтобы проверить нарушение конуса и зарегистрировать ограничение как frame constraint (ограничение кадра).
@param invTimeStep [EN] inverse of the simulation time step, 1/seconds (unused here) [RU] величина, обратная шагу времени симуляции, 1/сек (здесь не используется)
====================
*/
void idAFConstraint_ConeLimit::Evaluate( float invTimeStep ) {
	// do nothing
}

/*
================
idAFConstraint_ConeLimit::ApplyFriction
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::ApplyFriction: empty override, this limit adds no friction of its own (the parent joint applies joint friction).
[RU] idAFConstraint_ConeLimit::ApplyFriction: пустая переопределённая функция; сам лимит трения не добавляет (трение сустава применяет родительский сустав).
@param invTimeStep [EN] inverse of the simulation time step, 1/seconds (unused here) [RU] величина, обратная шагу времени симуляции, 1/сек (здесь не используется)
====================
*/
void idAFConstraint_ConeLimit::ApplyFriction( float invTimeStep ) {
}

/*
================
idAFConstraint_ConeLimit::Add
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::Add: called by the owning joint from its Evaluate() every simulation step. It checks whether the body1 axis has left the allowed cone. If it has, the function builds one LCP (linear complementarity problem) constraint row that pushes the axis back toward the cone surface and registers this object as a frame constraint to be solved with the auxiliary constraints. If the limit is disabled by the cvar af_skipLimits or the axis is inside the cone, it clears the Lagrange multipliers lm and reports "inactive".
[RU] idAFConstraint_ConeLimit::Add: вызывается владеющим суставом из его Evaluate() на каждом шаге симуляции. Проверяет, вышла ли ось body1 за пределы допустимого конуса. Если вышла — формирует одну строку LCP-ограничения (linear complementarity problem, задача линейной дополнительности), которая выталкивает ось обратно к поверхности конуса, и регистрирует объект как frame constraint для решения вместе с вспомогательными ограничениями. Если лимит отключён cvar-ом af_skipLimits или ось внутри конуса — множители Лагранжа lm обнуляются, функция сообщает «неактивно».
@param phys [EN] articulated figure physics object; saved in this->physics so AddFrameConstraint() can register the limit [RU] физический объект сочленённой фигуры; сохраняется в this->physics, чтобы AddFrameConstraint() мог зарегистрировать лимит
@param invTimeStep [EN] inverse of the simulation time step, 1/seconds; scales the position-error correction term c1 [RU] величина, обратная шагу времени симуляции, 1/сек; масштабирует член коррекции позиционной ошибки c1
@return [EN] true if the limit is violated and an active constraint row was registered, false if the limit was skipped or not violated [RU] true, если лимит нарушен и активная строка ограничения зарегистрирована; false, если лимит пропущен или не нарушен
====================
*/
bool idAFConstraint_ConeLimit::Add( idPhysics_AF *phys, float invTimeStep ) {
	// [EN] Locals of Add(): a = cosine of the angle between cone axis and body1 axis; J1row/J2row = temporary 6-component Jacobian rows for body1/body2; ax = world-space cone axis; anchor = world-space cone apex; body1ax = world-space controlled axis; normal = inward cone surface normal; coneVector = cone surface direction closest to the axis; p1/p2 = lever arms from body1/body2 origin to the contact point; q = rotation quaternion; master = reference body owning the cone (body2 or figure master).
	// [RU] Локальные переменные Add(): a — косинус угла между осью конуса и осью body1; J1row/J2row — временные строки якобиана из 6 компонент для body1/body2; ax — ось конуса в мировых координатах; anchor — вершина конуса в мировых координатах; body1ax — контролируемая ось в мировых координатах; normal — внутренняя нормаль поверхности конуса; coneVector — направление на поверхности конуса, ближайшее к оси; p1/p2 — плечи от начала координат body1/body2 до точки контакта; q — кватернион поворота; master — опорное тело-владелец конуса (body2 или мастер фигуры).
	float a;
	idVec6 J1row, J2row;
	idVec3 ax, anchor, body1ax, normal, coneVector, p1, p2;
	idQuat q;
	idAFBody *master;

	// [EN] Global cvar af_skipLimits: debug switch that disables all limit constraints. When set, lm.Zero() clears the accumulated Lagrange multipliers so the limit "exerts no force" (original comment) and the function returns false.
	// [RU] Глобальный cvar af_skipLimits: отладочный переключатель, отключающий все лимиты. Если он включён, lm.Zero() обнуляет накопленные множители Лагранжа, поэтому ограничение «не создаёт силы» (исходный комментарий «constraint exerts no force»), и функция возвращает false.
	if ( af_skipLimits.GetBool() ) {
		lm.Zero();	// constraint exerts no force
		return false;
	}

	physics = phys;

	// [EN] Reference frame of the cone: body2 if set, otherwise the figure's master body (the world-space anchor object the articulated figure is attached to), or world space if there is no master. The cone axis/anchor are transformed from that frame into world space; body1ax is the world-space controlled axis.
	// [RU] Система отсчёта конуса: body2, если задано, иначе мастер-тело фигуры (объект-«мастер» в мировых координатах, к которому привязана сочленённая фигура), либо мир, если мастера нет. Ось и вершина конуса переводятся из этой системы в мировые координаты; body1ax — контролируемая ось в мировых координатах.
	master = body2 ? body2 : physics->GetMasterBody();

	if ( master ) {
		ax = coneAxis * master->GetWorldAxis();
		anchor = master->GetWorldOrigin() + coneAnchor * master->GetWorldAxis();
	}
	else {
		ax = coneAxis;
		anchor = coneAnchor;
	}

	body1ax = body1Axis * body1->GetWorldAxis();

	a = ax * body1ax;

	// [EN] Original comment: "if the body1 axis is inside the cone". a = ax * body1ax is the cosine of the angle between the cone axis and body1's axis; cosAngle = cos(coneAngle/2), so a > cosAngle means the axis lies within the allowed half-angle and the limit is not violated (lm cleared, no force, returns false).
	// [RU] Исходный комментарий: «if the body1 axis is inside the cone» — если ось body1 внутри конуса. a = ax * body1ax — косинус угла между осью конуса и осью body1; cosAngle = cos(coneAngle/2), поэтому a > cosAngle означает, что ось укладывается в допустимый полуугол и ограничение не нарушено (lm обнуляется, силы нет, возврат false).
	// if the body1 axis is inside the cone
	if ( a > cosAngle ) {
		lm.Zero();	// constraint exerts no force
		return false;
	}

	// [EN] Original comment: "calculate the inward cone normal for the position the body1 axis went outside the cone". normal = body1ax x ax is perpendicular to the plane of both axes. The quaternion q (vector part = normal * sinHalfAngle, scalar part = cosHalfAngle, where sin/cos are taken from coneAngle/4) rotates the cone axis by coneAngle/2 (the cone half-angle) toward the violated body1 axis. Note: despite the names, sinHalfAngle/cosHalfAngle store sin/cos of a quarter of the full cone angle. coneVector is the point on the cone surface closest to the violated axis; normal = (coneVector x ax) x coneVector is the inward surface normal at coneVector (it points from the cone surface back toward the cone axis).
	// [RU] Исходный комментарий: «calculate the inward cone normal for the position the body1 axis went outside the cone» — вычисляем внутреннюю нормаль конуса для положения, когда ось body1 вышла за конус. normal = body1ax x ax перпендикулярна плоскости обеих осей. Кватернион q (векторная часть = normal * sinHalfAngle, скалярная = cosHalfAngle, где sin/cos берутся от coneAngle/4) поворачивает ось конуса на coneAngle/2 (полуугол конуса) в сторону нарушившей границу оси body1. Замечание: несмотря на имена, sinHalfAngle/cosHalfAngle хранят sin/cos четверти полного угла конуса. coneVector — точка на поверхности конуса, ближайшая к нарушившей оси; normal = (coneVector x ax) x coneVector — внутренняя нормаль поверхности в coneVector (направлена с поверхности конуса обратно к его оси).
	// calculate the inward cone normal for the position the body1 axis went outside the cone
	normal = body1ax.Cross( ax );
	normal.Normalize();
	q.x = normal.x * sinHalfAngle;
	q.y = normal.y * sinHalfAngle;
	q.z = normal.z * sinHalfAngle;
	q.w = cosHalfAngle;
	coneVector = ax * q.ToMat3();
	normal = coneVector.Cross( ax ).Cross( coneVector );
	normal.Normalize();

	// [EN] Contact point = cone apex + 32 * coneVector, i.e. 32 world units from the apex along the cone surface (32.0f is a fixed magic lever-arm scale used by the limit). p1 is that point relative to body1's origin. J1row = [normal, p1 x normal] is the constraint Jacobian row mapping body1 spatial velocity (linear, angular) to normal velocity at p1. c1[0] = (1/h) * LIMIT_ERROR_REDUCTION * normal·(32*body1ax) is the pressure pushing the axis back inside the cone; the deeper the violation, the larger it is (LIMIT_ERROR_REDUCTION = 0.3).
	// [RU] Точка контакта = вершина конуса + 32 * coneVector, то есть на 32 юнита от вершины вдоль поверхности конуса (32.0f — фиксированный «магический» масштаб плеча). p1 — эта точка относительно начала координат body1. J1row = [normal, p1 x normal] — строка якобиана ограничения, переводящая пространственную скорость body1 (линейную, угловую) в нормальную скорость в точке p1. c1[0] = (1/h) * LIMIT_ERROR_REDUCTION * normal·(32*body1ax) — величина, выталкивающая ось обратно внутрь конуса; чем сильнее нарушение, тем она больше (LIMIT_ERROR_REDUCTION = 0.3).
	p1 = anchor + 32.0f * coneVector - body1->GetWorldOrigin();

	J1row.SubVec3(0) = normal;
	J1row.SubVec3(1) = p1.Cross( normal );
	J1.Set( 1, 6, J1row.ToFloatPtr() );

	c1[0] = (invTimeStep * LIMIT_ERROR_REDUCTION) * ( normal * (32.0f * body1ax) );

	// [EN] When there is a real second body, the reaction is applied to it as well: p2 is the lever arm from body2's origin to the same contact point, J2row = [-normal, p2 x (-normal)] is the opposite Jacobian row, and c2[0] = 0 (no position error on body2's side).
	// [RU] Если есть реальное второе тело, реакция применяется и к нему: p2 — плечо от начала координат body2 до той же точки контакта, J2row = [-normal, p2 x (-normal)] — противоположная строка якобиана, c2[0] = 0 (на стороне body2 позиционной ошибки нет).
	if ( body2 ) {

		p2 = anchor + 32.0f * coneVector - master->GetWorldOrigin();

		J2row.SubVec3(0) = -normal;
		J2row.SubVec3(1) = p2.Cross( -normal );
		J2.Set( 1, 6, J2row.ToFloatPtr() );

		c2[0] = 0.0f;
	}

	// [EN] LCP setup for this single row: the Lagrange multiplier (constraint impulse) is only allowed to be non-negative (lo = 0, no upper bound is set here, so hi keeps the base-class infinity), e[0] = LIMIT_LCP_EPSILON adds numerical regularization, and AddFrameConstraint() queues the limit for this frame's auxiliary solve (active for one frame only). Original quirk: the member "epsilon" (settable through SetEpsilon() and saved/restored) is NOT used here; the hard-coded LIMIT_LCP_EPSILON constant is used instead.
	// [RU] Настройка LCP для единственной строки: множитель Лагранжа (импульс ограничения) может быть только неотрицательным (lo = 0, верхняя граница здесь не задаётся, поэтому hi остаётся бесконечностью из базового класса), e[0] = LIMIT_LCP_EPSILON добавляет численную регуляризацию, а AddFrameConstraint() ставит лимит в очередь вспомогательного решения на этот кадр (активен только один кадр). Особенность оригинала: член класса "epsilon" (задаётся через SetEpsilon() и сохраняется/восстанавливается) здесь НЕ используется — берётся жёстко заданная константа LIMIT_LCP_EPSILON.
	lo[0] = 0.0f;
	e[0] = LIMIT_LCP_EPSILON;

	physics->AddFrameConstraint( this );

	return true;
}

/*
================
idAFConstraint_ConeLimit::Translate
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::Translate: moves the cone by "translation" when the cone is not attached to a second body (body2 == NULL); a cone owned by body2 moves with that body and must not be translated. Note: only the anchor is moved, the cone axis stays unchanged.
[RU] idAFConstraint_ConeLimit::Translate: сдвигает конус на "translation", только если конус не привязан ко второму телу (body2 == NULL); конус на body2 движется вместе с этим телом и сдвигать его нельзя. Замечание: сдвигается только вершина, ось конуса не меняется.
@param translation [EN] world-space offset to add [RU] смещение в мировых координатах, которое нужно прибавить
====================
*/
void idAFConstraint_ConeLimit::Translate( const idVec3 &translation ) {
	if ( !body2 ) {
		coneAnchor += translation;
	}
}

/*
================
idAFConstraint_ConeLimit::Rotate
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::Rotate: rotates the cone anchor (as a point) and the cone axis (as a direction) when the cone is not attached to body2. A cone owned by body2 rotates with body2 and is left untouched here.
[RU] idAFConstraint_ConeLimit::Rotate: поворачивает вершину конуса (как точку) и ось конуса (как направление), только если конус не привязан к body2. Конус, принадлежащий body2, вращается вместе с body2 и здесь не трогается.
@param rotation [EN] world-space rotation to apply [RU] вращение в мировых координатах, которое нужно применить
====================
*/
void idAFConstraint_ConeLimit::Rotate( const idRotation &rotation ) {
	if ( !body2 ) {
		coneAnchor *= rotation;
		coneAxis *= rotation.ToMat3();
	}
}

/*
================
idAFConstraint_ConeLimit::DebugDraw
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::DebugDraw: draws the cone limit for development visualizations (when physics debug drawing is enabled): a green line showing the current world direction of body1's controlled axis and a magenta wireframe cone (apex plus an 8-segment rim) representing the allowed region. Requires physics and body1 to be set; reads the current pose of body2 or the master body.
[RU] idAFConstraint_ConeLimit::DebugDraw: рисует конус для отладочной визуализации (при включённой отладке физики): зелёная линия показывает текущее мировое направление контролируемой оси body1, пурпурный каркасный конус (вершина и обод из 8 сегментов) — допустимую область. Требует, чтобы physics и body1 были заданы; использует текущее положение body2 или мастер-тела.
====================
*/
void idAFConstraint_ConeLimit::DebugDraw( void ) {
	// [EN] Locals of DebugDraw(): ax = world-space cone axis; anchor = world-space apex; x, y = two unit vectors perpendicular to ax (rim plane basis); z = rim center = apex + size*cosAngle along the axis; start/end = consecutive rim points; sinAngle = sin(coneAngle/2) computed from cosAngle; a = rim angle loop counter in degrees; size = cone drawing length in world units (10); master = reference body (body2 or figure master).
	// [RU] Локальные переменные DebugDraw(): ax — ось конуса в мировых координатах; anchor — вершина в мировых координатах; x, y — два единичных вектора, перпендикулярных ax (базис плоскости обода); z — центр обода = вершина + size*cosAngle вдоль оси; start/end — соседние точки обода; sinAngle = sin(coneAngle/2), вычисленный из cosAngle; a — счётчик угла обода в градусах; size — длина отрисовки конуса в юнитах (10); master — опорное тело (body2 или мастер фигуры).
	idVec3 ax, anchor, x, y, z, start, end;
	float sinAngle, a, size = 10.0f;
	idAFBody *master;

	master = body2 ? body2 : physics->GetMasterBody();

	if ( master ) {
		ax = coneAxis * master->GetWorldAxis();
		anchor = master->GetWorldOrigin() + coneAnchor * master->GetWorldAxis();
	}
	else {
		ax = coneAxis;
		anchor = coneAnchor;
	}

	// [EN] Original comment: "draw body1 axis" — green line from the apex along the world direction of body1's controlled axis (length size = 10).
	// [RU] Исходный комментарий: «draw body1 axis» — рисуем ось body1: зелёная линия от вершины вдоль мирового направления контролируемой оси body1 (длина size = 10).
	// draw body1 axis
	gameRenderWorld->DebugLine( colorGreen, anchor, anchor + size * (body1Axis * body1->GetWorldAxis()) );

	// [EN] Original comment: "draw cone" — builds the cone rim at distance size from the apex: sinAngle = sqrt(1 - cosAngle^2) is the sine of the half-angle, x and y are scaled to the rim radius size*sinAngle, the loop walks a = 0..315 degrees in 45-degree steps and draws 8 apex-to-rim lines and 8 rim segments (magenta).
	// [RU] Исходный комментарий: «draw cone» — рисуем конус: sinAngle = sqrt(1 - cosAngle^2) — синус полуугла, x и y масштабируются до радиуса обода size*sinAngle, цикл проходит a = 0..315 градусов с шагом 45 и рисует 8 линий от вершины к ободу и 8 сегментов обода (пурпурным цветом).
	// draw cone
	ax.NormalVectors( x, y );
	sinAngle = idMath::Sqrt( 1.0f - cosAngle * cosAngle );
	x *= size * sinAngle;
	y *= size * sinAngle;
	z = anchor + ax * size * cosAngle;
	start = x + z;
	for ( a = 0.0f; a < 360.0f; a += 45.0f ) {
		end = x * (float) cos( DEG2RAD(a + 45.0f) ) + y * (float) sin( DEG2RAD(a + 45.0f) ) + z;
		gameRenderWorld->DebugLine( colorMagenta, anchor, start );
		gameRenderWorld->DebugLine( colorMagenta, start, end );
		start = end;
	}
}

/*
================
idAFConstraint_ConeLimit::Save
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::Save: serializes the cone limit for a savegame. First saves the base constraint (its type), then anchor, axis, controlled axis, the precomputed cos/sin values and the epsilon member. Original quirk: epsilon is saved/restored but is not used by Add() (see Add()).
[RU] idAFConstraint_ConeLimit::Save: сохраняет лимит-конус в файл сохранения. Сначала сохраняет базовое ограничение (его тип), затем вершину, ось, контролируемую ось, заранее вычисленные cos/sin и член epsilon. Особенность оригинала: epsilon сохраняется/восстанавливается, но в Add() не используется (см. Add()).
@param saveFile [EN] savegame writer owned by the caller [RU] объект записи сохранения, принадлежащий вызывающему коду
@return [EN] none (void) [RU] ничего (void)
====================
*/
void idAFConstraint_ConeLimit::Save( idSaveGame *saveFile ) const {
	idAFConstraint::Save( saveFile );
	saveFile->WriteVec3( coneAnchor );
	saveFile->WriteVec3( coneAxis );
	saveFile->WriteVec3( body1Axis );
	saveFile->WriteFloat( cosAngle );
	saveFile->WriteFloat( sinHalfAngle );
	saveFile->WriteFloat( cosHalfAngle );
	saveFile->WriteFloat( epsilon );
}

/*
================
idAFConstraint_ConeLimit::Restore
================
*/
/*
====================
[EN] idAFConstraint_ConeLimit::Restore: reads back everything written by Save() in the same order: base constraint first, then anchor, axis, controlled axis, cos/sin values and epsilon. The caller must already have restored the constraint object of type CONSTRAINT_CONELIMIT and its bodies.
[RU] idAFConstraint_ConeLimit::Restore: читает обратно всё, что записал Save(), в том же порядке: сначала базовое ограничение, затем вершина, ось, контролируемая ось, значения cos/sin и epsilon. Вызывающий код должен уже восстановить объект ограничения типа CONSTRAINT_CONELIMIT и его тела.
@param saveFile [EN] savegame reader owned by the caller [RU] объект чтения сохранения, принадлежащий вызывающему коду
@return [EN] none (void) [RU] ничего (void)
====================
*/
void idAFConstraint_ConeLimit::Restore( idRestoreGame *saveFile ) {
	idAFConstraint::Restore( saveFile );
	saveFile->ReadVec3( coneAnchor );
	saveFile->ReadVec3( coneAxis );
	saveFile->ReadVec3( body1Axis );
	saveFile->ReadFloat( cosAngle );
	saveFile->ReadFloat( sinHalfAngle );
	saveFile->ReadFloat( cosHalfAngle );
	saveFile->ReadFloat( epsilon );
}


/*
====================
[EN] Class idAFConstraint_PyramidLimit: a pyramid-shaped angular limit. It keeps an axis fixed on body1 inside a four-sided pyramid (two independent angular limits measured in two perpendicular planes) whose apex (pyramidAnchor) and orientation (pyramidBasis) are given in body2 local space, or in world space when body2 is NULL (master body / world). Compared to the circular cone limit it allows different opening angles along two perpendicular directions, which is useful for wrists, shoulders and other joints that bend more in one direction than in the other. Like the cone limit it is created by joints, evaluated through Add() from the joint's Evaluate() and solved as an auxiliary frame constraint.
[RU] Класс idAFConstraint_PyramidLimit: ограничение в форме пирамиды. Удерживает ось, закреплённую на body1, внутри четырёхгранной пирамиды (два независимых угловых предела, измеряемых в двух перпендикулярных плоскостях); вершина (pyramidAnchor) и ориентация (pyramidBasis) заданы в локальном пространстве body2 или в мировом пространстве при body2 == NULL (мастер-тело / мир). В отличие от круглого конуса пирамида позволяет задать разные углы раскрытия по двум перпендикулярным направлениям — удобно для запястий, плеч и других суставов, гнущихся в одном направлении сильнее, чем в другом. Как и конус, создаётся суставами, проверяется через Add() из Evaluate() сустава и решается как вспомогательное ограничение кадра (frame constraint).
====================
*/
//===============================================================
//
//	idAFConstraint_PyramidLimit
//
//===============================================================

/*
================
idAFConstraint_PyramidLimit::idAFConstraint_PyramidLimit
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::idAFConstraint_PyramidLimit: constructor. Sets the constraint type to CONSTRAINT_PYRAMIDLIMIT and the default name "pyramidLimit", reserves one LCP row via InitSize(1) (the pyramid limit produces at most one active row per frame), and marks the constraint as a non-primary frame constraint (allowPrimary = false, frameConstraint = true): the owning joint calls Add() from its Evaluate() and the row is solved only for the current frame. All pyramid geometry (anchor, basis, angles, controlled axis) is filled in later by Setup(); the epsilon member is left as set by the base idAFConstraint constructor and is not used by Add().
[RU] idAFConstraint_PyramidLimit::idAFConstraint_PyramidLimit: конструктор. Задаёт тип ограничения CONSTRAINT_PYRAMIDLIMIT и имя по умолчанию "pyramidLimit", резервирует одну строку LCP через InitSize(1) (пирамидальный лимит даёт не более одной активной строки за кадр) и помечает ограничение как кадровое (frame), не первичное (allowPrimary = false, frameConstraint = true): владеющий сустав вызывает Add() из своего Evaluate(), а строка решается только на текущий кадр. Вся геометрия пирамиды (вершина, базис, углы, контролируемая ось) задаётся позже в Setup(); член epsilon остаётся таким, каким его задал конструктор базового idAFConstraint, и в Add() не используется.
====================
*/
idAFConstraint_PyramidLimit::idAFConstraint_PyramidLimit( void ) {
	type = CONSTRAINT_PYRAMIDLIMIT;
	name = "pyramidLimit";
	InitSize( 1 );
	fl.allowPrimary = false;
	fl.frameConstraint = true;
}

/*
================
idAFConstraint_PyramidLimit::Setup
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::Setup: configures this pyramid limit constraint.
     pyramidAxis is the direction from the apex toward the base center, baseAxis
     defines the "zero rotation" direction of the first limit (it is projected
     onto the plane perpendicular to pyramidAxis to build an orthonormal basis),
     pyramidAngle1/pyramidAngle2 are the full opening angles in degrees around
     the two base axes, and body1Axis is the axis on body1 that must stay inside.
[RU] idAFConstraint_PyramidLimit::Setup: настраивает ограничение-пирамиду.
     pyramidAxis — направление от вершины к центру основания, baseAxis задаёт
     направление «нулевого поворота» первого предела (проецируется на плоскость,
     перпендикулярную pyramidAxis, образуя ортонормированный базис),
     pyramidAngle1/pyramidAngle2 — полные углы раскрытия в градусах вокруг двух
     осей основания, body1Axis — ось на body1, которая должна оставаться внутри.
@param b1 [EN] first constrained body whose axis is kept inside the pyramid [RU] первое тело, чья ось удерживается внутри пирамиды
@param b2 [EN] second (reference) body that defines the pyramid, or NULL for master body / world [RU] второе (опорное) тело, задающее пирамиду, или NULL для мастер-тела / мира
@param pyramidAnchor [EN] pyramid apex position in body2 local space [RU] положение вершины пирамиды в локальном пространстве body2
@param pyramidAxis [EN] direction from apex to base center, body2 local space (normalized here) [RU] направление от вершины к центру основания в локальном пространстве body2 (здесь нормализуется)
@param baseAxis [EN] reference direction for the first opening angle, body2 local space (projected to be orthogonal to pyramidAxis) [RU] опорное направление для первого угла раскрытия в локальном пространстве body2 (проецируется перпендикулярно pyramidAxis)
@param pyramidAngle1 [EN] full opening angle in degrees along the baseAxis direction [RU] полный угол раскрытия в градусах вдоль направления baseAxis
@param pyramidAngle2 [EN] full opening angle in degrees along the perpendicular base direction [RU] полный угол раскрытия в градусах вдоль перпендикулярного направления основания
@param body1Axis [EN] direction on body1 that must stay inside the pyramid, body1 local space; NOT normalized here (original behavior) [RU] направление на body1, которое должно оставаться внутри пирамиды, локальное пространство body1; здесь НЕ нормализуется (поведение оригинала)
====================
*/
void idAFConstraint_PyramidLimit::Setup( idAFBody *b1, idAFBody *b2, const idVec3 &pyramidAnchor,
								const idVec3 &pyramidAxis, const idVec3 &baseAxis,
								const float pyramidAngle1, const float pyramidAngle2, const idVec3 &body1Axis ) {
	body1 = b1;
	body2 = b2;
	// [EN] Original comment: "setup the base and make sure the basis is orthonormal". Gram-Schmidt style orthonormalization: pyramidBasis[2] = normalized pyramidAxis (pyramid height direction); pyramidBasis[0] = baseAxis with its component along [2] removed, normalized; pyramidBasis[1] = pyramidBasis[0] x pyramidBasis[2]. Note: [0] x [2] gives a left-handed basis for a right-handed input (b2 x b0 would be right-handed); the original code writes it this way and the rest of the class relies on this basis, so the behavior is preserved.
	// [RU] Исходный комментарий: «setup the base and make sure the basis is orthonormal» — строим базис и убеждаемся, что он ортонормирован. Ортонормирование в духе Грама–Шмидта: pyramidBasis[2] = нормализованная pyramidAxis (направление высоты пирамиды); pyramidBasis[0] = baseAxis без составляющей вдоль [2], нормализованный; pyramidBasis[1] = pyramidBasis[0] x pyramidBasis[2]. Замечание: [0] x [2] даёт левосторонний базис для правостороннего входа (правосторонним было бы b2 x b0); в оригинале записано именно так, и весь класс опирается на этот базис, поэтому поведение сохранено.
	// setup the base and make sure the basis is orthonormal
	pyramidBasis[2] = pyramidAxis;
	pyramidBasis[2].Normalize();
	pyramidBasis[0] = baseAxis;
	pyramidBasis[0] -= pyramidBasis[2] * baseAxis * pyramidBasis[2];
	pyramidBasis[0].Normalize();
	pyramidBasis[1] = pyramidBasis[0].Cross( pyramidBasis[2] );
	// [EN] Original comment: "pyramid top" — stores the pyramid apex (in body2 local space).
	// [RU] Исходный комментарий: «pyramid top» — сохраняем вершину пирамиды (в локальном пространстве body2).
	// pyramid top
	this->pyramidAnchor = pyramidAnchor;
	// [EN] Original comment: "angles" — precomputes cos of each half-angle (cosAngle[i] = cos(angle/2), used as threshold a[i] > cosAngle[i]) and sin/cos of a quarter of each angle (sinHalfAngle/cosHalfAngle, used later for the quaternion that rotates an axis by angle/2). Naming quirk: "HalfAngle" values actually correspond to a quarter of the full pyramid angle.
	// [RU] Исходный комментарий: «angles» — заранее вычисляем косинус каждого полуугла (cosAngle[i] = cos(угол/2), используется как порог a[i] > cosAngle[i]) и sin/cos четверти каждого угла (sinHalfAngle/cosHalfAngle, позже нужны для кватерниона поворота на угол/2). Особенность имён: значения «HalfAngle» на самом деле соответствуют четверти полного угла пирамиды.
	// angles
	cosAngle[0] = (float) cos( DEG2RAD( pyramidAngle1 * 0.5f ) );
	cosAngle[1] = (float) cos( DEG2RAD( pyramidAngle2 * 0.5f ) );
	sinHalfAngle[0] = (float) sin( DEG2RAD( pyramidAngle1 * 0.25f ) );
	sinHalfAngle[1] = (float) sin( DEG2RAD( pyramidAngle2 * 0.25f ) );
	cosHalfAngle[0] = (float) cos( DEG2RAD( pyramidAngle1 * 0.25f ) );
	cosHalfAngle[1] = (float) cos( DEG2RAD( pyramidAngle2 * 0.25f ) );

	this->body1Axis = body1Axis;
}

/*
================
idAFConstraint_PyramidLimit::SetAnchor
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::SetAnchor: replaces the pyramid apex position in body2 local space (or world space when body2 is NULL).
[RU] idAFConstraint_PyramidLimit::SetAnchor: заменяет положение вершины пирамиды в локальном пространстве body2 (или в мировом, если body2 == NULL).
@param pyramidAnchor [EN] new apex position [RU] новое положение вершины
====================
*/
void idAFConstraint_PyramidLimit::SetAnchor( const idVec3 &pyramidAnchor ) {
	this->pyramidAnchor = pyramidAnchor;
}

/*
================
idAFConstraint_PyramidLimit::SetBody1Axis
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::SetBody1Axis: replaces the controlled axis on body1 without normalizing it (original behavior; Setup() also does not normalize body1Axis for the pyramid).
[RU] idAFConstraint_PyramidLimit::SetBody1Axis: заменяет контролируемую ось на body1 без нормализации (поведение оригинала; Setup() для пирамиды тоже не нормализует body1Axis).
@param body1Axis [EN] new controlled axis in body1 local space [RU] новая контролируемая ось в локальном пространстве body1
====================
*/
void idAFConstraint_PyramidLimit::SetBody1Axis( const idVec3 &body1Axis ) {
	this->body1Axis = body1Axis;
}

/*
================
idAFConstraint_PyramidLimit::Evaluate
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::Evaluate: empty override (original comment: "do nothing"). Like the cone limit, it is driven by the owning joint, which calls Add() during its own Evaluate().
[RU] idAFConstraint_PyramidLimit::Evaluate: пустая переопределённая функция (исходный комментарий: «do nothing» — ничего не делает). Как и конус, лимит приводится в действие владеющим суставом, который вызывает Add() в своём Evaluate().
@param invTimeStep [EN] inverse of the simulation time step, 1/seconds (unused here) [RU] величина, обратная шагу времени симуляции, 1/сек (здесь не используется)
====================
*/
void idAFConstraint_PyramidLimit::Evaluate( float invTimeStep ) {
	// do nothing
}

/*
================
idAFConstraint_PyramidLimit::ApplyFriction
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::ApplyFriction: empty override, this limit adds no friction of its own.
[RU] idAFConstraint_PyramidLimit::ApplyFriction: пустая переопределённая функция; сам лимит трения не добавляет.
@param invTimeStep [EN] inverse of the simulation time step, 1/seconds (unused here) [RU] величина, обратная шагу времени симуляции, 1/сек (здесь не используется)
====================
*/
void idAFConstraint_PyramidLimit::ApplyFriction( float invTimeStep ) {
}

/*
================
idAFConstraint_PyramidLimit::Add
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::Add: called by the owning joint from its Evaluate() every simulation step. It projects the body1 axis onto two planes (perpendicular to each base axis), checks each projection against the corresponding angle limit, and if the axis is outside the pyramid builds one LCP constraint row that pushes it back toward the nearest pyramid face. The row is registered with physics->AddFrameConstraint(this).
[RU] idAFConstraint_PyramidLimit::Add: вызывается владеющим суставом из его Evaluate() на каждом шаге симуляции. Проецирует ось body1 на две плоскости (перпендикулярные осям основания), проверяет каждую проекцию на соответствующий угловой предел и, если ось вне пирамиды, формирует одну строку LCP-ограничения, выталкивающую её обратно к ближайшей грани пирамиды. Строка регистрируется через physics->AddFrameConstraint(this).
@param phys [EN] articulated figure physics object; stored in this->physics [RU] физический объект сочленённой фигуры; сохраняется в this->physics
@param invTimeStep [EN] inverse of the simulation time step, 1/seconds; scales the position-error correction term c1 [RU] величина, обратная шагу времени симуляции, 1/сек; масштабирует член коррекции позиционной ошибки c1
@return [EN] true if the limit is violated and an active constraint row was registered, false if the limit was skipped or not violated [RU] true, если лимит нарушен и активная строка ограничения зарегистрирована; false, если лимит пропущен или не нарушен
====================
*/
bool idAFConstraint_PyramidLimit::Add( idPhysics_AF *phys, float invTimeStep ) {
	// [EN] Locals of Add(): i = plane/limit index 0..1; a[2] = cosines of the angle between the pyramid axis and the projected body1 axis for each plane; J1row/J2row = temporary 6-component Jacobian rows; worldBase = pyramid basis transformed to world space; anchor = world-space pyramid apex; body1ax = world-space controlled axis; ax[2] = body1ax projected onto the two measurement planes; v = rotation axis for the quaternion; normal = inward pyramid face normal; pyramidVector = pyramid surface direction closest to the violated axis; p1/p2 = lever arms to the contact point; q = quaternion rotating by a half-angle; master = reference body (body2 or figure master).
	// [RU] Локальные переменные Add(): i — индекс плоскости/предела 0..1; a[2] — косинусы угла между осью пирамиды и спроецированной осью body1 для каждой плоскости; J1row/J2row — временные строки якобиана из 6 компонент; worldBase — базис пирамиды в мировых координатах; anchor — вершина пирамиды в мире; body1ax — контролируемая ось в мире; ax[2] — проекции body1ax на две измерительные плоскости; v — ось поворота для кватерниона; normal — внутренняя нормаль грани пирамиды; pyramidVector — направление на поверхности пирамиды, ближайшее к нарушившей оси; p1/p2 — плечи до точки контакта; q — кватернион поворота на полуугол; master — опорное тело (body2 или мастер фигуры).
	int i;
	float a[2];
	idVec6 J1row, J2row;
	idMat3 worldBase;
	idVec3 anchor, body1ax, ax[2], v, normal, pyramidVector, p1, p2;
	idQuat q;
	idAFBody *master;

	// [EN] Global cvar af_skipLimits disables all limits: clear lm ("constraint exerts no force" in the original inline comment) and report the row as inactive.
	// [RU] Глобальный cvar af_skipLimits отключает все лимиты: обнуляем lm (исходный комментарий «constraint exerts no force» — ограничение не создаёт силы) и сообщаем, что строка неактивна.
	if ( af_skipLimits.GetBool() ) {
		lm.Zero();	// constraint exerts no force
		return false;
	}

	physics = phys;
	master = body2 ? body2 : physics->GetMasterBody();

	if ( master ) {
		worldBase[0] = pyramidBasis[0] * master->GetWorldAxis();
		worldBase[1] = pyramidBasis[1] * master->GetWorldAxis();
		worldBase[2] = pyramidBasis[2] * master->GetWorldAxis();
		anchor = master->GetWorldOrigin() + pyramidAnchor * master->GetWorldAxis();
	}
	else {
		worldBase = pyramidBasis;
		anchor = pyramidAnchor;
	}

	body1ax = body1Axis * body1->GetWorldAxis();

	// [EN] Two independent angular measurements: for each i, ax[i] is body1ax with its component along worldBase[!i] removed (so for i=0 the projection lies in the plane spanned by base axes 0 and 2, measured against worldBase[1]; for i=1 it lies in the plane of axes 1 and 2, measured against worldBase[0]). a[i] = worldBase[2] * ax[i] is the cosine of the angle between the pyramid axis and that projection.
	// [RU] Два независимых угловых измерения: для каждого i вектор ax[i] — это body1ax без составляющей вдоль worldBase[!i] (то есть при i=0 проекция лежит в плоскости осей основания 0 и 2 и измеряется относительно worldBase[1]; при i=1 — в плоскости осей 1 и 2 относительно worldBase[0]). a[i] = worldBase[2] * ax[i] — косинус угла между осью пирамиды и этой проекцией.
	for ( i = 0; i < 2; i++ ) {
		ax[i] = body1ax - worldBase[!i] * body1ax * worldBase[!i];
		ax[i].Normalize();
		a[i] = worldBase[2] * ax[i];
	}

	// [EN] Original comment: "if the body1 axis is inside the pyramid" — the axis is inside only when BOTH planar checks pass (a[0] > cosAngle[0] && a[1] > cosAngle[1]). Then lm is zeroed and false is returned.
	// [RU] Исходный комментарий: «if the body1 axis is inside the pyramid» — ось внутри пирамиды, только если выполнены ОБА плоскостных условия (a[0] > cosAngle[0] && a[1] > cosAngle[1]). Тогда lm обнуляется и возвращается false.
	// if the body1 axis is inside the pyramid
	if ( a[0] > cosAngle[0] && a[1] > cosAngle[1] ) {
		lm.Zero();	// constraint exerts no force
		return false;
	}

	// [EN] Original comment: "calculate the inward pyramid normal for the position the body1 axis went outside the pyramid". Start from the pyramid axis, then for each limit that is violated rotate the current pyramidVector around v = ax[i] x worldBase[2] (normalized) by angle_i/2 using the quaternion q. If both limits are violated both rotations are applied one after another. normal = (pyramidVector x worldBase[2]) x pyramidVector is the inward face normal at pyramidVector.
	// [RU] Исходный комментарий: «calculate the inward pyramid normal for the position the body1 axis went outside the pyramid» — вычисляем внутреннюю нормаль пирамиды для положения, когда ось body1 вышла за пирамиду. Начинаем с оси пирамиды и для каждого нарушенного предела поворачиваем текущий pyramidVector вокруг v = ax[i] x worldBase[2] (нормализованного) на angle_i/2 кватернионом q. Если нарушены оба предела, оба поворота применяются последовательно. normal = (pyramidVector x worldBase[2]) x pyramidVector — внутренняя нормаль грани в точке pyramidVector.
	// calculate the inward pyramid normal for the position the body1 axis went outside the pyramid
	pyramidVector = worldBase[2];
	for ( i = 0; i < 2; i++ ) {
		if ( a[i] <= cosAngle[i] ) {
			v = ax[i].Cross( worldBase[2] );
			v.Normalize();
			q.x = v.x * sinHalfAngle[i];
			q.y = v.y * sinHalfAngle[i];
			q.z = v.z * sinHalfAngle[i];
			q.w = cosHalfAngle[i];
			pyramidVector *= q.ToMat3();
		}
	}
	normal = pyramidVector.Cross( worldBase[2] ).Cross( pyramidVector );
	normal.Normalize();

	// [EN] Contact point = apex + 32 * pyramidVector (32.0f is the same fixed lever-arm scale as in the cone limit). p1 = contact point relative to body1 origin; J1row = [normal, p1 x normal]; c1[0] = (1/h) * LIMIT_ERROR_REDUCTION * normal·(32*body1ax) pushes the axis back inside. If body2 exists, p2/J2row = [-normal, p2 x (-normal)] apply the opposite reaction to body2 with c2[0] = 0.
	// [RU] Точка контакта = вершина + 32 * pyramidVector (32.0f — тот же фиксированный масштаб плеча, что и в конусе). p1 — точка контакта относительно начала координат body1; J1row = [normal, p1 x normal]; c1[0] = (1/h) * LIMIT_ERROR_REDUCTION * normal·(32*body1ax) выталкивает ось обратно внутрь. Если есть body2, p2/J2row = [-normal, p2 x (-normal)] применяют противоположную реакцию к body2 с c2[0] = 0.
	p1 = anchor + 32.0f * pyramidVector - body1->GetWorldOrigin();

	J1row.SubVec3(0) = normal;
	J1row.SubVec3(1) = p1.Cross( normal );
	J1.Set( 1, 6, J1row.ToFloatPtr() );

	c1[0] = (invTimeStep * LIMIT_ERROR_REDUCTION) * ( normal * (32.0f * body1ax) );

	if ( body2 ) {

		p2 = anchor + 32.0f * pyramidVector - master->GetWorldOrigin();

		J2row.SubVec3(0) = -normal;
		J2row.SubVec3(1) = p2.Cross( -normal );
		J2.Set( 1, 6, J2row.ToFloatPtr() );

		c2[0] = 0.0f;
	}

	// [EN] LCP row bounds and regularization: multiplier >= 0 (lo = 0, hi stays infinite), e[0] = LIMIT_LCP_EPSILON, register the limit as a one-frame frame constraint. Original quirk: the "epsilon" member (SetEpsilon / Save / Restore) is not used by Add(); the hard-coded LIMIT_LCP_EPSILON constant is used instead.
	// [RU] Границы и регуляризация строки LCP: множитель >= 0 (lo = 0, hi остаётся бесконечностью), e[0] = LIMIT_LCP_EPSILON, ограничение регистрируется как frame constraint на один кадр. Особенность оригинала: член "epsilon" (SetEpsilon / Save / Restore) в Add() не используется — берётся жёстко заданная константа LIMIT_LCP_EPSILON.
	lo[0] = 0.0f;
	e[0] = LIMIT_LCP_EPSILON;

	physics->AddFrameConstraint( this );

	return true;
}

/*
================
idAFConstraint_PyramidLimit::Translate
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::Translate: moves the pyramid apex when the pyramid is not owned by a second body (body2 == NULL); otherwise the pyramid moves with body2 automatically.
[RU] idAFConstraint_PyramidLimit::Translate: сдвигает вершину пирамиды, только если пирамида не привязана ко второму телу (body2 == NULL); иначе пирамида движется вместе с body2 автоматически.
@param translation [EN] world-space offset to add [RU] смещение в мировых координатах, которое нужно прибавить
====================
*/
void idAFConstraint_PyramidLimit::Translate( const idVec3 &translation ) {
	if ( !body2 ) {
		pyramidAnchor += translation;
	}
}

/*
================
idAFConstraint_PyramidLimit::Rotate
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::Rotate: rotates the pyramid apex (as a point) and all three basis vectors of pyramidBasis (as directions) when the pyramid is not owned by body2. A pyramid owned by body2 rotates with body2 and is left untouched.
[RU] idAFConstraint_PyramidLimit::Rotate: поворачивает вершину пирамиды (как точку) и все три вектора базиса pyramidBasis (как направления), только если пирамида не привязана к body2. Пирамида на body2 вращается вместе с body2 и здесь не трогается.
@param rotation [EN] world-space rotation to apply [RU] вращение в мировых координатах, которое нужно применить
====================
*/
void idAFConstraint_PyramidLimit::Rotate( const idRotation &rotation ) {
	if ( !body2 ) {
		pyramidAnchor *= rotation;
		pyramidBasis[0] *= rotation.ToMat3();
		pyramidBasis[1] *= rotation.ToMat3();
		pyramidBasis[2] *= rotation.ToMat3();
	}
}

/*
================
idAFConstraint_PyramidLimit::DebugDraw
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::DebugDraw: draws the pyramid limit for physics debug visualization: a green line for body1's controlled axis and a magenta wireframe pyramid (apex + four base corners with connecting edges). Reads the current pose of body2 or the master body.
[RU] idAFConstraint_PyramidLimit::DebugDraw: рисует лимит-пирамиду для отладочной визуализации физики: зелёная линия — контролируемая ось body1, пурпурный каркас пирамиды (вершина и четыре угла основания с рёбрами). Использует текущее положение body2 или мастер-тела.
====================
*/
void idAFConstraint_PyramidLimit::DebugDraw( void ) {
	// [EN] Locals of DebugDraw(): i = loop index; size = pyramid height in world units for drawing (10); anchor = world-space apex; dir = base center offset from apex (worldBase[2] * size); p[4] = four base corners; worldBase = pyramid basis in world space; m[2] = two quaternion rotation matrices built from the quarter-angle sin/cos around worldBase[1] and worldBase[0]; q = helper quaternion; master = reference body (body2 or figure master).
	// [RU] Локальные переменные DebugDraw(): i — индекс цикла; size — высота пирамиды для отрисовки в юнитах (10); anchor — вершина в мире; dir — смещение центра основания от вершины (worldBase[2] * size); p[4] — четыре угла основания; worldBase — базис пирамиды в мире; m[2] — две матрицы поворота из кватернионов (sin/cos четверти углов вокруг worldBase[1] и worldBase[0]); q — вспомогательный кватернион; master — опорное тело (body2 или мастер фигуры).
	int i;
	float size = 10.0f;
	idVec3 anchor, dir, p[4];
	idMat3 worldBase, m[2];
	idQuat q;
	idAFBody *master;

	master = body2 ? body2 : physics->GetMasterBody();

	if ( master ) {
		worldBase[0] = pyramidBasis[0] * master->GetWorldAxis();
		worldBase[1] = pyramidBasis[1] * master->GetWorldAxis();
		worldBase[2] = pyramidBasis[2] * master->GetWorldAxis();
		anchor = master->GetWorldOrigin() + pyramidAnchor * master->GetWorldAxis();
	}
	else {
		worldBase = pyramidBasis;
		anchor = pyramidAnchor;
	}

	// [EN] Original comment: "draw body1 axis" — green line from the pyramid apex along the world-space controlled axis, length size.
	// [RU] Исходный комментарий: «draw body1 axis» — рисуем ось body1: зелёная линия от вершины пирамиды вдоль контролируемой оси в мировых координатах, длина size.
	// draw body1 axis
	gameRenderWorld->DebugLine( colorGreen, anchor, anchor + size * (body1Axis * body1->GetWorldAxis()) );

	// [EN] Original comment: "draw the pyramid" — m[0] and m[1] are rotations by ±(quarter angle) around the two base axes; multiplying dir by combinations of m[0]/m[1] and their transposes yields the four base corners p[0..3] (two tilted half-angles in each direction), which are connected to the apex and to each other in a closed loop using (i+1)&3 (magenta).
	// [RU] Исходный комментарий: «draw the pyramid» — рисуем пирамиду: m[0] и m[1] — повороты на ±(четверть угла) вокруг двух осей основания; умножение dir на комбинации m[0]/m[1] и их транспонированных матриц даёт четыре угла основания p[0..3] (два наклона на полуугол в каждую сторону), которые соединяются с вершиной и друг с другом по замкнутому контуру через (i+1)&3 (пурпурным).
	// draw the pyramid
	for ( i = 0; i < 2; i++ ) {
		q.x = worldBase[!i].x * sinHalfAngle[i];
		q.y = worldBase[!i].y * sinHalfAngle[i];
		q.z = worldBase[!i].z * sinHalfAngle[i];
		q.w = cosHalfAngle[i];
		m[i] = q.ToMat3();
	}

	dir = worldBase[2] * size;
	p[0] = anchor + m[0] * (m[1] * dir);
	p[1] = anchor + m[0] * (m[1].Transpose() * dir);
	p[2] = anchor + m[0].Transpose() * (m[1].Transpose() * dir);
	p[3] = anchor + m[0].Transpose() * (m[1] * dir);

	for ( i = 0; i < 4; i++ ) {
		gameRenderWorld->DebugLine( colorMagenta, anchor, p[i] );
		gameRenderWorld->DebugLine( colorMagenta, p[i], p[(i+1)&3] );
	}
}

/*
================
idAFConstraint_PyramidLimit::Save
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::Save: serializes the base constraint, then apex, basis, controlled axis, both cosAngle values, both sinHalfAngle values, both cosHalfAngle values and the epsilon member. Original quirk: epsilon is written/read but Add() does not use it.
[RU] idAFConstraint_PyramidLimit::Save: сохраняет базовое ограничение, затем вершину, базис, контролируемую ось, оба значения cosAngle, оба значения sinHalfAngle, оба значения cosHalfAngle и член epsilon. Особенность оригинала: epsilon записывается/читается, но Add() его не использует.
@param saveFile [EN] savegame writer owned by the caller [RU] объект записи сохранения, принадлежащий вызывающему коду
@return [EN] none (void) [RU] ничего (void)
====================
*/
void idAFConstraint_PyramidLimit::Save( idSaveGame *saveFile ) const {
	idAFConstraint::Save( saveFile );
	saveFile->WriteVec3( pyramidAnchor );
	saveFile->WriteMat3( pyramidBasis );
	saveFile->WriteVec3( body1Axis );
	saveFile->WriteFloat( cosAngle[0] );
	saveFile->WriteFloat( cosAngle[1] );
	saveFile->WriteFloat( sinHalfAngle[0] );
	saveFile->WriteFloat( sinHalfAngle[1] );
	saveFile->WriteFloat( cosHalfAngle[0] );
	saveFile->WriteFloat( cosHalfAngle[1] );
	saveFile->WriteFloat( epsilon );
}

/*
================
idAFConstraint_PyramidLimit::Restore
================
*/
/*
====================
[EN] idAFConstraint_PyramidLimit::Restore: reads back the data written by Save() in the same order (base constraint, apex, basis, controlled axis, cos/sin arrays, epsilon).
[RU] idAFConstraint_PyramidLimit::Restore: читает обратно данные, записанные Save(), в том же порядке (базовое ограничение, вершина, базис, контролируемая ось, массивы cos/sin, epsilon).
@param saveFile [EN] savegame reader owned by the caller [RU] объект чтения сохранения, принадлежащий вызывающему коду
@return [EN] none (void) [RU] ничего (void)
====================
*/
void idAFConstraint_PyramidLimit::Restore( idRestoreGame *saveFile ) {
	idAFConstraint::Restore( saveFile );
	saveFile->ReadVec3( pyramidAnchor );
	saveFile->ReadMat3( pyramidBasis );
	saveFile->ReadVec3( body1Axis );
	saveFile->ReadFloat( cosAngle[0] );
	saveFile->ReadFloat( cosAngle[1] );
	saveFile->ReadFloat( sinHalfAngle[0] );
	saveFile->ReadFloat( sinHalfAngle[1] );
	saveFile->ReadFloat( cosHalfAngle[0] );
	saveFile->ReadFloat( cosHalfAngle[1] );
	saveFile->ReadFloat( epsilon );
}


/*
====================
[EN] Class idAFConstraint_Suspension: vehicle wheel suspension, implemented as a special constraint attached to the chassis body (body1; body2 is always NULL). Every simulation step Evaluate() sweeps a wheel clip model down along a suspension axis, and if it hits the ground creates up to three LCP rows:
     1) a spring/damper contact row along the ground normal (quadratic spring + damping),
     2) a tire friction row along the lateral axis projected into the contact plane,
     3) an optional drive/brake motor row along the forward axis projected into the contact plane.
     It is not a primary joint (allowPrimary = false, frameConstraint = true), so it is re-evaluated from scratch every frame and solved as an auxiliary/frame constraint. Used by idAFEntity_VehicleSimple in AFEntity.cpp; suspension constants come from the g_vehicleSuspension* / g_vehicleTireFriction cvars. The wheel clip model is only borrowed (the caller keeps ownership), and the class has no Save/Restore methods.
[RU] Класс idAFConstraint_Suspension: подвеска автомобильного колеса, реализованная как специальное ограничение на теле-шасси (body1; body2 всегда NULL). На каждом шаге Evaluate() «протягивает» клип-модель колеса вниз вдоль оси подвески и при контакте с землёй создаёт до трёх строк LCP:
     1) строку контакта «пружина/демпфер» вдоль нормали земли (квадратичная пружина + демпфирование),
     2) строку трения шины вдоль боковой оси, спроецированной в плоскость контакта,
     3) необязательную строку мотора (тяга/торможение) вдоль продольной оси, спроецированной в плоскость контакта.
     Это не первичный сустав (allowPrimary = false, frameConstraint = true), поэтому ограничение пересчитывается каждый кадр заново и решается как вспомогательное/кадровое (auxiliary/frame). Используется idAFEntity_VehicleSimple в AFEntity.cpp; параметры подвески берутся из cvar-ов g_vehicleSuspension* / g_vehicleTireFriction. Клип-модель колеса только заимствуется (владеет и удаляет её вызывающий код); методов Save/Restore у класса нет.
====================
*/
//===============================================================
//
//	idAFConstraint_Suspension
//
//===============================================================

/*
================
idAFConstraint_Suspension::idAFConstraint_Suspension
================
*/
/*
====================
[EN] idAFConstraint_Suspension: constructor. Sets type/name, reserves 3 LCP rows (spring contact, friction, motor) with InitSize(3), and marks the constraint as a non-primary frame constraint. Initialises all settings to neutral values: local attachment at the body origin with identity orientation, zero suspension travel/spring/damping, steerAngle 0, friction 2.0 (overridden by SetSuspension), motor disabled, wheelModel NULL, trace zeroed, epsilon = LCP_EPSILON.
     Original quirks: (1) wheelOffset is NOT initialized here, so GetWheelOrigin() before the first Evaluate() would read an uninitialized vector; (2) the epsilon member is stored and settable via SetEpsilon() but Evaluate() uses a hard-coded 1e-4f instead; (3) the class has no Save/Restore.
[RU] idAFConstraint_Suspension: конструктор. Задаёт тип/имя, резервирует 3 строки LCP (контакт пружины, трение, мотор) через InitSize(3) и помечает ограничение как кадровое (frame), не первичное. Инициализирует настройки нейтральными значениями: локальная точка крепления в начале координат тела с единичной ориентацией, нулевые ход/жёсткость/демпфирование подвески, steerAngle 0, friction 2.0 (переопределяется SetSuspension), мотор выключен, wheelModel NULL, trace обнулён, epsilon = LCP_EPSILON.
     Особенности оригинала: (1) wheelOffset здесь НЕ инициализируется, поэтому GetWheelOrigin() до первого Evaluate() прочитает неинициализированный вектор; (2) член epsilon хранится и задаётся через SetEpsilon(), но Evaluate() использует жёстко заданное 1e-4f; (3) методов Save/Restore у класса нет.
====================
*/
idAFConstraint_Suspension::idAFConstraint_Suspension( void ) {
	type = CONSTRAINT_SUSPENSION;
	name = "suspension";
	InitSize( 3 );
	fl.allowPrimary = false;
	fl.frameConstraint = true;

	localOrigin.Zero();
	localAxis.Identity();
	suspensionUp = 0.0f;
	suspensionDown = 0.0f;
	suspensionKCompress = 0.0f;
	suspensionDamping = 0.0f;
	steerAngle = 0.0f;
	friction = 2.0f;
	motorEnabled = false;
	motorForce = 0.0f;
	motorVelocity = 0.0f;
	wheelModel = NULL;
	memset( &trace, 0, sizeof( trace ) );
	epsilon = LCP_EPSILON;
}

/*
================
idAFConstraint_Suspension::Setup
================
*/
/*
====================
[EN] idAFConstraint_Suspension::Setup: binds the suspension to a chassis body and converts the initial world-space attachment point and orientation into body1 local space. After this call body2 is NULL (the suspension is always relative to body1 and the world). The wheel clip model pointer is only stored (borrowed), not copied and not owned.
[RU] idAFConstraint_Suspension::Setup: привязывает подвеску к телу-шасси и переводит начальные мировую точку крепления и ориентацию в локальное пространство body1. После вызова body2 == NULL (подвеска всегда задаётся относительно body1 и мира). Указатель на клип-модель колеса только сохраняется (заимствуется), не копируется и не принадлежит подвеске.
@param name [EN] constraint name (stored in the base class; shadows the base class member name) [RU] имя ограничения (сохраняется в базовом классе; параметр затеняет член name базового класса)
@param body [EN] chassis body (body1) the suspension is attached to [RU] тело-шасси (body1), к которому крепится подвеска
@param origin [EN] initial world-space position of the suspension attachment point (e.g. wheel joint position) [RU] начальное положение точки крепления подвески в мировых координатах (например, позиция сустава колеса)
@param axis [EN] initial world-space orientation of the suspension: column 2 = suspension "up"/travel axis, column 0 = forward/motor axis, column 1 = lateral friction axis (after steer rotation) [RU] начальная ориентация подвески в мировых координатах: столбец 2 — ось «вверх»/хода подвески, столбец 0 — продольная ось/ось мотора, столбец 1 — боковая ось трения (с учётом поворота руля)
@param clipModel [EN] wheel collision model used for the ground trace (borrowed pointer, may be shared) [RU] клип-модель колеса для трассировки земли (заимствованный указатель, может быть общей)
====================
*/
void idAFConstraint_Suspension::Setup( const char *name, idAFBody *body, const idVec3 &origin, const idMat3 &axis, idClipModel *clipModel ) {
	this->name = name;
	body1 = body;
	body2 = NULL;
	localOrigin = ( origin - body->GetWorldOrigin() ) * body->GetWorldAxis().Transpose();
	localAxis = axis * body->GetWorldAxis().Transpose();
	wheelModel = clipModel;
}

/*
================
idAFConstraint_Suspension::SetSuspension
================
*/
/*
====================
[EN] idAFConstraint_Suspension::SetSuspension: sets the tuning parameters of the suspension. up/down limit how far the wheel can move up (compression) and down (extension) from the attachment point, k is the spring stiffness coefficient (used quadratically: force = k * compression^2), d is damping, f is the tire friction coefficient (multiplied by the figure's contact friction scale later). Called from the vehicle entity with values from the g_vehicleSuspension* and g_vehicleTireFriction cvars.
[RU] idAFConstraint_Suspension::SetSuspension: задаёт параметры настройки подвески. up/down ограничивают ход колеса вверх (сжатие) и вниз (отбой) от точки крепления, k — коэффициент жёсткости пружины (используется квадратично: сила = k * сжатие^2), d — демпфирование, f — коэффициент трения шины (позже умножается на масштаб контактного трения фигуры). Вызывается из сущности машины со значениями cvar-ов g_vehicleSuspension* и g_vehicleTireFriction.
@param up [EN] maximum upward travel in world units (suspension compression length) [RU] максимальный ход вверх в юнитах (длина сжатия подвески)
@param down [EN] maximum downward travel in world units (suspension extension length) [RU] максимальный ход вниз в юнитах (длина отбоя подвески)
@param k [EN] spring compression constant (quadratic spring force coefficient) [RU] константа сжатия пружины (коэффициент квадратичной силы пружины)
@param d [EN] damping coefficient [RU] коэффициент демпфирования
@param f [EN] tire/contact friction coefficient [RU] коэффициент трения шины/контакта
====================
*/
void idAFConstraint_Suspension::SetSuspension( const float up, const float down, const float k, const float d, const float f ) {
	suspensionUp = up;
	suspensionDown = down;
	suspensionKCompress = k;
	suspensionDamping = d;
	friction = f;
}

/*
================
idAFConstraint_Suspension::GetWheelOrigin
================
*/
/*
====================
[EN] idAFConstraint_Suspension::GetWheelOrigin: returns the current world-space position of the wheel reference point: the body1 origin plus wheelOffset converted from body1 local space to world space. wheelOffset is refreshed by Evaluate() from the last ground trace end position, so before the first Evaluate() call the returned value is undefined (wheelOffset is not initialized in the constructor - original quirk). Returns by value even though the return type is written as "const idVec3".
[RU] idAFConstraint_Suspension::GetWheelOrigin: возвращает текущее положение опорной точки колеса в мировых координатах: начало координат body1 плюс wheelOffset, переведённый из локального пространства body1 в мировое. wheelOffset обновляется в Evaluate() по конечной точке последней трассировки земли, поэтому до первого вызова Evaluate() результат не определён (wheelOffset не инициализируется в конструкторе — особенность оригинала). Возврат идёт по значению, хотя тип записан как "const idVec3".
@return [EN] world-space wheel reference position [RU] опорная позиция колеса в мировых координатах
====================
*/
const idVec3 idAFConstraint_Suspension::GetWheelOrigin( void ) const {
	return body1->GetWorldOrigin() + wheelOffset * body1->GetWorldAxis();
}

/*
================
idAFConstraint_Suspension::Evaluate
================
*/
/*
====================
[EN] idAFConstraint_Suspension::Evaluate: main per-step solver setup of the suspension (called every frame from idPhysics_AF::EvaluateConstraints). Steps: (1) place the suspension axis/origin in world space from body1's pose, (2) compute the top (start) and bottom (end) points of the wheel travel, (3) rotate the axis around its up axis by steerAngle, (4) sweep the wheel clip model from start to end against the solid world, (5) if the sweep hits (trace.fraction < 1), build LCP rows for the spring/damper contact along the ground normal, for lateral tire friction and, when motorEnabled, for the drive/brake motor. If the wheel is in the air, J1/J2 are resized to 0 rows and no forces are produced.
[RU] idAFConstraint_Suspension::Evaluate: основная настройка решателя подвески на шаг (вызывается каждый кадр из idPhysics_AF::EvaluateConstraints). Шаги: (1) перевести ось и точку крепления подвески в мировые координаты по положению body1, (2) вычислить верхнюю (start) и нижнюю (end) точки хода колеса, (3) повернуть ось вокруг её оси «вверх» на steerAngle, (4) «протянуть» клип-модель колеса от start к end по твёрдому миру, (5) при попадании (trace.fraction < 1) построить строки LCP для контакта «пружина/демпфер» вдоль нормали земли, для бокового трения шины и, если motorEnabled, для мотора тяги/торможения. Если колесо в воздухе, J1/J2 ужимаются до 0 строк и силы не создаются.
@param invTimeStep [EN] inverse of the simulation time step, 1/seconds (not used inside this function: the rows are built from positions/forces only and are later scaled by the auxiliary LCP solver) [RU] величина, обратная шагу времени симуляции, 1/сек (внутри этой функции не используется: строки строятся только по положениям/силам и позже масштабируются решателем вспомогательных LCP-ограничений)
====================
*/
void idAFConstraint_Suspension::Evaluate( float invTimeStep ) {
	// [EN] Locals of Evaluate(): velocity = relative normal velocity used only by the commented-out damping term (dead computation in the original); suspensionLength = total travel up + down; springLength = part of the travel until the ground; compression = how far the spring is compressed; dampingForce = damper force; springForce = total spring/damper force (upper bound hi[0]); origin = world-space attachment point; start/end = top and bottom sweep points; vel1 = velocity of body1 at start; vel2 = velocity of body2 at the contact point (zero without body2); springDir = endpos - start (downward travel direction, length = springLength); r = lever arm from a body origin to the contact point; frictionDir = lateral axis projected into the contact plane; motorDir = forward axis projected into the contact plane; axis = world-space suspension orientation (steered); rotation = temporary steer rotation.
	// [RU] Локальные переменные Evaluate(): velocity — относительная нормальная скорость, нужная только закомментированному члену демпфирования (в оригинале мёртвое вычисление); suspensionLength — полный ход up + down; springLength — часть хода до земли; compression — величина сжатия пружины; dampingForce — сила демпфера; springForce — суммарная сила пружины/демпфера (верхняя граница hi[0]); origin — точка крепления в мире; start/end — верхняя и нижняя точки «протяжки»; vel1 — скорость body1 в точке start; vel2 — скорость body2 в точке контакта (ноль без body2); springDir = endpos - start (направление хода вниз, длина = springLength); r — плечо от начала координат тела до точки контакта; frictionDir — боковая ось, спроецированная в плоскость контакта; motorDir — продольная ось, спроецированная в плоскость контакта; axis — ориентация подвески в мире (с рулём); rotation — временный поворот руля.
	float velocity, suspensionLength, springLength, compression, dampingForce, springForce;
	idVec3 origin, start, end, vel1, vel2, springDir, r, frictionDir, motorDir;
	idMat3 axis;
	idRotation rotation;

	axis = localAxis * body1->GetWorldAxis();
	origin = body1->GetWorldOrigin() + localOrigin * body1->GetWorldAxis();
	start = origin + suspensionUp * axis[2];
	end = origin - suspensionDown * axis[2];

	rotation.SetVec( axis[2] );
	rotation.SetAngle( steerAngle );

	axis *= rotation.ToMat3();

	// [EN] Sweep (trace) the wheel clip model from start (fully extended) to end (fully compressed) with the steered orientation axis against world geometry; MASK_SOLID selects solid world brush contents, NULL means no pass entity. The result is written into trace: fraction is 0..1 along the sweep (1 = no hit), endpos is where the wheel stopped, c.point/c.normal describe the contact point and surface normal. The trace is stored in the constraint and reused by DebugDraw().
	// [RU] Трассировка («протяжка») клип-модели колеса из start (полностью разжата) в end (полностью сжата) с повёрнутой рулём ориентацией axis по геометрии мира; MASK_SOLID выбирает содержимое твёрдых брашей мира, NULL — без сущности-исключения. Результат пишется в trace: fraction — доля 0..1 вдоль трассы (1 = нет попадания), endpos — где колесо остановилось, c.point/c.normal — точка контакта и нормаль поверхности. Трасса хранится в ограничении и используется затем в DebugDraw().
	gameLocal.clip.Translation( trace, start, end, wheelModel, axis, MASK_SOLID, NULL );

	wheelOffset = ( trace.endpos - body1->GetWorldOrigin() ) * body1->GetWorldAxis().Transpose();

	// [EN] No ground contact (fraction >= 1 means the sweep reached its end without hitting anything): the wheel hangs in the air. J1 is resized to 0 rows (and J2 too if body2 exists), so the constraint contributes no rows/forces this frame, and Evaluate returns early.
	// [RU] Нет контакта с землёй (fraction >= 1 — трасса дошла до конца, ничего не задев): колесо висит в воздухе. J1 ужимается до 0 строк (и J2, если есть body2), поэтому ограничение не даёт строк/сил в этом кадре, и Evaluate завершается досрочно.
	if ( trace.fraction >= 1.0f ) {
		J1.SetSize( 0, 6 );
		if ( body2 ) {
			J2.SetSize( 0, 6 );
		}
		return;
	}

	// [EN] Original comment: "calculate and add spring force". Velocities: vel1 is sampled at the top point start on body1 (original asymmetry: not at the contact point), vel2 at the contact point on body2 or zero. suspensionLength = up + down is the full travel; springDir = trace.endpos - start points down along the strut and has length springLength = fraction * suspensionLength; compression = suspensionLength - springLength is how far the spring is compressed. dampingForce = d * |(vel2 - vel1)·springDir| / (1 + springLength^2): note springDir is NOT normalized (the dot product scales with travel length) and the absolute value makes the damper resist motion in both directions. springForce = compression^2 * k - dampingForce: a quadratic (progressive) spring minus damping; because of the minus, if damping exceeds the spring term the upper bound hi[0] below would become negative while lo[0] = 0 (original behavior).
	// [RU] Исходный комментарий: «calculate and add spring force» — вычисляем и добавляем силу пружины. Скорости: vel1 берётся в верхней точке start на body1 (асимметрия оригинала: не в точке контакта), vel2 — в точке контакта на body2 или ноль. suspensionLength = up + down — полный ход; springDir = trace.endpos - start направлен вниз вдоль стойки и имеет длину springLength = fraction * suspensionLength; compression = suspensionLength - springLength — насколько сжата пружина. dampingForce = d * |(vel2 - vel1)·springDir| / (1 + springLength^2): заметьте, springDir НЕ нормализован (скалярное произведение растёт с длиной хода), а модуль заставляет демпфер сопротивляться движению в обе стороны. springForce = compression^2 * k - dampingForce: квадратичная (прогрессивная) пружина минус демпфирование; из-за минуса, если демпфирование превысит силу пружины, верхняя граница hi[0] ниже станет отрицательной при lo[0] = 0 (поведение оригинала).
	// calculate and add spring force
	vel1 = body1->GetPointVelocity( start );
	if ( body2 ) {
		vel2 = body2->GetPointVelocity( trace.c.point );
	} else {
		vel2.Zero();
	}

	suspensionLength = suspensionUp + suspensionDown;
	springDir = trace.endpos - start;
	springLength = trace.fraction * suspensionLength;
	dampingForce = suspensionDamping * idMath::Fabs( ( vel2 - vel1 ) * springDir ) / ( 1.0f + springLength * springLength );
	compression = suspensionLength - springLength;
	springForce = compression * compression * suspensionKCompress - dampingForce;

	// [EN] Row 0 of the LCP: contact along the ground normal trace.c.normal. r is the lever arm from body1's origin to the contact point; J1 row 0 = [normal, r x normal] maps body1's spatial velocity to normal velocity at the contact. c1[0] is initialised to 0 here (overwritten with -compression below). Then the corresponding velocity "velocity" is computed and, when body2 exists, the opposite row J2 row 0 = [-normal, r x (-normal)] and c2[0] = 0 are built (body2 is always NULL for a suspension set up by Setup(), the code is generic).
	// [RU] Строка 0 LCP: контакт вдоль нормали земли trace.c.normal. r — плечо от начала координат body1 до точки контакта; строка 0 матрицы J1 = [normal, r x normal] переводит пространственную скорость body1 в нормальную скорость в точке контакта. c1[0] здесь инициализируется нулём (ниже перезаписывается на -compression). Затем вычисляется соответствующая скорость "velocity" и, если есть body2, строится противоположная строка 0 матрицы J2 = [-normal, r x (-normal)] и c2[0] = 0 (для подвески из Setup() body2 всегда NULL, код универсальный).
	r = trace.c.point - body1->GetWorldOrigin();
	J1.SetSize( 2, 6 );
	J1.SubVec6(0).SubVec3(0) = trace.c.normal;
	J1.SubVec6(0).SubVec3(1) = r.Cross( trace.c.normal );
	c1.SetSize( 2 );
	c1[0] = 0.0f;
	velocity = J1.SubVec6(0).SubVec3(0) * body1->GetLinearVelocity() + J1.SubVec6(0).SubVec3(1) * body1->GetAngularVelocity();

	if ( body2 ) {
		r = trace.c.point - body2->GetWorldOrigin();
		J2.SetSize( 2, 6 );
		J2.SubVec6(0).SubVec3(0) = -trace.c.normal;
		J2.SubVec6(0).SubVec3(1) = r.Cross( -trace.c.normal );
		c2.SetSize( 2 );
		c2[0] = 0.0f;
		velocity += J2.SubVec6(0).SubVec3(0) * body2->GetLinearVelocity() + J2.SubVec6(0).SubVec3(1) * body2->GetAngularVelocity();
	}

	// [EN] Original line: c1[0] = -compression, with the original trailing comment "+ 0.5f * -velocity;" showing a damping correction term that is commented out. So the row's right-hand side is purely the negative compression (pushing the wheel out of the ground), and the previously computed "velocity" is unused dead code.
	// [RU] Исходная строка: c1[0] = -compression с исходным комментарием "+ 0.5f * -velocity;" — там был закомментированный член коррекции демпфирования. Таким образом, правая часть строки — чисто отрицательное сжатие (выталкивает колесо из земли), а вычисленная выше "velocity" — неиспользуемый мёртвый код.
	c1[0] = -compression;		// + 0.5f * -velocity;

	// [EN] LCP settings for row 0 (spring contact): e[0] = 1e-4f is the regularization epsilon (hard-coded; the member epsilon is not used), lo[0] = 0 (ground can only push, never pull), hi[0] = springForce (maximum pushing impulse is bounded by the spring/damper force), boxConstraint = NULL and boxIndex[0] = -1 initially (row 0 is not box-tied; boxConstraint is set to this later for the friction row which references row 0).
	// [RU] Настройки LCP для строки 0 (контакт пружины): e[0] = 1e-4f — эпсилон регуляризации (жёстко задан; член epsilon не используется), lo[0] = 0 (земля может только толкать, но не тянуть), hi[0] = springForce (максимальный толкающий импульс ограничен силой пружины/демпфера), boxConstraint = NULL и boxIndex[0] = -1 изначально (строка 0 не привязана к «коробке»; boxConstraint станет this позже для строки трения, ссылающейся на строку 0).
	e[0] = 1e-4f;
	lo[0] = 0.0f;
	hi[0] = springForce;
	boxConstraint = NULL;
	boxIndex[0] = -1;

	// [EN] Original comment: "project the friction direction into the contact plane" — lateral axis axis[1] minus its component along the contact normal, normalized, so friction acts along the ground. Row 1: J1 = [frictionDir, r x frictionDir], c1[1] = 0; if body2 exists, J2 = [-frictionDir, r x (-frictionDir)], c2[1] = 0. Bounds lo[1]/hi[1] = -/+ friction * physics->GetContactFrictionScale(): the LCP solver treats them as relative bounds via boxConstraint = this and boxIndex[1] = 0, i.e. the friction impulse is clamped to the tire friction coefficient times the normal (spring) impulse of row 0 (Coulomb-like friction box).
	// [RU] Исходный комментарий: «project the friction direction into the contact plane» — проецируем направление трения в плоскость контакта: боковая ось axis[1] минус её составляющая вдоль нормали контакта, с нормализацией, чтобы трение действовало вдоль земли. Строка 1: J1 = [frictionDir, r x frictionDir], c1[1] = 0; если есть body2, J2 = [-frictionDir, r x (-frictionDir)], c2[1] = 0. Границы lo[1]/hi[1] = -/+ friction * physics->GetContactFrictionScale(): решатель LCP трактует их как относительные через boxConstraint = this и boxIndex[1] = 0, то есть импульс трения ограничивается коэффициентом трения шины, умноженным на нормальный (пружинный) импульс строки 0 (трение в духе Кулона).
	// project the friction direction into the contact plane
	frictionDir = axis[1] - axis[1] * trace.c.normal * axis[1];
	frictionDir.Normalize();

	r = trace.c.point - body1->GetWorldOrigin();

	J1.SubVec6(1).SubVec3(0) = frictionDir;
	J1.SubVec6(1).SubVec3(1) = r.Cross( frictionDir );
	c1[1] = 0.0f;

	if ( body2 ) {
		r = trace.c.point - body2->GetWorldOrigin();

		J2.SubVec6(1).SubVec3(0) = -frictionDir;
		J2.SubVec6(1).SubVec3(1) = r.Cross( -frictionDir );
		c2[1] = 0.0f;
	}

	lo[1] = -friction * physics->GetContactFrictionScale();
	hi[1] = friction * physics->GetContactFrictionScale();

	boxConstraint = this;
	boxIndex[1] = 0;


	// [EN] Optional motor row (row 2), added only if motorEnabled. Original comment: "project the motor force direction into the contact plane" — forward axis axis[0] is projected into the contact plane and normalized (motorDir); J1 is enlarged to 3 rows and row 2 is set to [-motorDir, r x (-motorDir)], c1[2] = motorVelocity (target relative velocity along the motor direction, so the motor drives the wheel toward this velocity). If body2 exists, J2 is enlarged too and its row 2 is set to the SAME [-motorDir, r x (-motorDir)] sign as J1 (unlike rows 0 and 1 where J2 has the opposite sign - original quirk, likely a typo, preserved). Bounds lo[2] = -motorForce, hi[2] = motorForce limit the motor impulse; boxIndex[2] = -1 means the row is not friction-boxed.
	// [RU] Необязательная строка мотора (строка 2), добавляется только при motorEnabled. Исходный комментарий: «project the motor force direction into the contact plane» — продольная ось axis[0] проецируется в плоскость контакта и нормализуется (motorDir); J1 расширяется до 3 строк, строка 2 задаётся как [-motorDir, r x (-motorDir)], c1[2] = motorVelocity (целевая относительная скорость вдоль направления мотора, то есть мотор разгоняет колесо к этой скорости). Если есть body2, J2 тоже расширяется, и его строка 2 получает ТОТ ЖЕ знак [-motorDir, r x (-motorDir)], что и J1 (в отличие от строк 0 и 1, где у J2 противоположный знак — особенность оригинала, вероятно опечатка, сохранена). Границы lo[2] = -motorForce, hi[2] = motorForce ограничивают импульс мотора; boxIndex[2] = -1 означает, что строка не привязана к трению-«коробке».
	if ( motorEnabled ) {
		// project the motor force direction into the contact plane
		motorDir = axis[0] - axis[0] * trace.c.normal * axis[0];
		motorDir.Normalize();

		r = trace.c.point - body1->GetWorldOrigin();

		J1.ChangeSize( 3, J1.GetNumColumns() );
		J1.SubVec6(2).SubVec3(0) = -motorDir;
		J1.SubVec6(2).SubVec3(1) = r.Cross( -motorDir );
		c1.ChangeSize( 3 );
		c1[2] = motorVelocity;

		if ( body2 ) {
			r = trace.c.point - body2->GetWorldOrigin();

			J2.ChangeSize( 3, J2.GetNumColumns() );
			J2.SubVec6(2).SubVec3(0) = -motorDir;
			J2.SubVec6(2).SubVec3(1) = r.Cross( -motorDir );
			c2.ChangeSize( 3 );
			c2[2] = 0.0f;
		}

		lo[2] = -motorForce;
		hi[2] = motorForce;
		boxIndex[2] = -1;
	}
}

/*
================
idAFConstraint_Suspension::ApplyFriction
================
*/
/*
====================
[EN] idAFConstraint_Suspension::ApplyFriction: empty override (original comment: "do nothing"). All suspension forces including tire friction are already built as LCP rows in Evaluate().
[RU] idAFConstraint_Suspension::ApplyFriction: пустая переопределённая функция (исходный комментарий: «do nothing» — ничего не делает). Все силы подвески, включая трение шины, уже сформированы строками LCP в Evaluate().
@param invTimeStep [EN] inverse of the simulation time step, 1/seconds (unused here) [RU] величина, обратная шагу времени симуляции, 1/сек (здесь не используется)
====================
*/
void idAFConstraint_Suspension::ApplyFriction( float invTimeStep ) {
	// do nothing
}

/*
================
idAFConstraint_Suspension::Translate
================
*/
/*
====================
[EN] idAFConstraint_Suspension::Translate: empty override. The suspension is defined entirely in body1 local space, so moving the figure/body1 automatically moves the suspension with it; there is no world-space data to update.
[RU] idAFConstraint_Suspension::Translate: пустая переопределённая функция. Подвеска целиком задана в локальном пространстве body1, поэтому при перемещении фигуры/body1 она движется вместе с ней; мировых данных, которые нужно было бы обновлять, нет.
@param translation [EN] world-space offset (ignored here) [RU] смещение в мировых координатах (здесь игнорируется)
====================
*/
void idAFConstraint_Suspension::Translate( const idVec3 &translation ) {
}

/*
================
idAFConstraint_Suspension::Rotate
================
*/
/*
====================
[EN] idAFConstraint_Suspension::Rotate: empty override. The suspension follows body1's rotation automatically because it is stored relative to body1 (localOrigin/localAxis).
[RU] idAFConstraint_Suspension::Rotate: пустая переопределённая функция. Подвеска автоматически следует за поворотом body1, поскольку хранится относительно body1 (localOrigin/localAxis).
@param rotation [EN] world-space rotation (ignored here) [RU] вращение в мировых координатах (здесь игнорируется)
====================
*/
void idAFConstraint_Suspension::Rotate( const idRotation &rotation ) {
}

/*
================
idAFConstraint_Suspension::DebugDraw
================
*/
/*
====================
[EN] idAFConstraint_Suspension::DebugDraw: draws the last wheel contact when physics debug visualization is on: if the stored trace hit something (fraction < 1), draws a white three-axis cross at the contact point trace.c.point (6 units up along the steered axis[2], 4 units along +/-axis[0], 2 units along +/-axis[1]).
[RU] idAFConstraint_Suspension::DebugDraw: рисует последний контакт колеса при включённой отладочной визуализации физики: если сохранённая трасса во что-то попала (fraction < 1), рисует белый крест из трёх осей в точке контакта trace.c.point (6 юнитов вверх вдоль повёрнутой оси axis[2], 4 юнита вдоль +/-axis[0], 2 юнита вдоль +/-axis[1]).
====================
*/
void idAFConstraint_Suspension::DebugDraw( void ) {
	// [EN] Locals of DebugDraw(): origin = contact point of the stored trace; axis = world-space suspension orientation recomputed from body1; rotation = steer rotation around axis[2] by steerAngle (same steering as in Evaluate()).
	// [RU] Локальные переменные DebugDraw(): origin — точка контакта сохранённой трассы; axis — ориентация подвески в мировых координатах, пересчитанная из body1; rotation — поворот руля вокруг axis[2] на steerAngle (тот же поворот, что и в Evaluate()).
	idVec3 origin;
	idMat3 axis;
	idRotation rotation;

	axis = localAxis * body1->GetWorldAxis();

	rotation.SetVec( axis[2] );
	rotation.SetAngle( steerAngle );

	axis *= rotation.ToMat3();

	// [EN] Draw only if the stored trace actually found a surface (fraction < 1); trace is filled by Evaluate(), so before the first simulation step nothing is drawn.
	// [RU] Рисуем, только если сохранённая трасса действительно нашла поверхность (fraction < 1); trace заполняется в Evaluate(), поэтому до первого шага симуляции ничего не рисуется.
	if ( trace.fraction < 1.0f ) {
		origin = trace.c.point;

		gameRenderWorld->DebugLine( colorWhite, origin, origin + 6.0f * axis[2] );
		gameRenderWorld->DebugLine( colorWhite, origin - 4.0f * axis[0], origin + 4.0f * axis[0] );
		gameRenderWorld->DebugLine( colorWhite, origin - 2.0f * axis[1], origin + 2.0f * axis[1] );
	}
}


/*
====================
[EN] Class idAFBody: one rigid body (link, bone, body part) of an articulated figure (AF). It bundles:
     - a collision shape (idClipModel *clipModel; the body OWNS it and deletes it in the destructor),
     - mass properties (mass, invMass, centerOfMass, inertiaTensor, inverseInertiaTensor),
     - friction / bounce / clip mask / contact-motor settings,
     - two alternating physics states state[2] (pointers current and next) plus a saved snapshot (saved) used to measure how far the body was pushed during a step and by save/restore,
     - solver temporaries used by idAFTree and idPhysics_AF (I, invI, J, s, totalForce, auxForce, acceleration, response buffers).
     Bodies form a tree through parent/children; each non-root body is tied to its parent by primaryConstraint, and idAFTree walks them. idPhysics_AF and idAFTree are declared friends and access the private solver fields directly. A body is created by game code (or an AF entity), configured with SetClipModel/SetDensity, and registered with idPhysics_AF::AddBody(). Units: world units for lengths, mass units for mass, all velocities/forces are idVec6 = (linear xyz, angular xyz or torque xyz).
[RU] Класс idAFBody: одно твёрдое тело (звено, кость, часть тела) сочленённой фигуры (AF, articulated figure). Объединяет:
     - форму столкновений (idClipModel *clipModel; тело ВЛАДЕЕТ ею и удаляет её в деструкторе),
     - массовые свойства (mass, invMass, centerOfMass, inertiaTensor, inverseInertiaTensor),
     - настройки трения / упругости / маски столкновений / контактного мотора,
     - два чередующихся физических состояния state[2] (указатели current и next) плюс сохранённый снимок (saved), по которому оценивается, насколько тело сдвинули за шаг, и который используется при сохранении/восстановлении,
     - временные переменные решателя для idAFTree и idPhysics_AF (I, invI, J, s, totalForce, auxForce, acceleration, буферы откликов).
     Тела образуют дерево через parent/children; каждое тело, кроме корня, связано с родителем первичным ограничением primaryConstraint, а idAFTree обходит это дерево. idPhysics_AF и idAFTree объявлены друзьями (friend) и обращаются к приватным полям решателя напрямую. Тело создаётся игровым кодом (или сущностью AF), настраивается через SetClipModel/SetDensity и регистрируется в idPhysics_AF::AddBody(). Единицы: мировые юниты для длин, единицы массы для массы; все скорости/силы — idVec6 = (линейные xyz, угловые xyz или момент xyz).
====================
*/
//===============================================================
//
//	idAFBody
//
//===============================================================

/*
================
idAFBody::idAFBody
================
*/
/*
====================
[EN] idAFBody::idAFBody (default constructor): creates an empty body by calling Init(). No clip model and no mass properties are set yet; the caller must call SetClipModel() and SetDensity() before the body can be added to a physics object.
[RU] idAFBody::idAFBody (конструктор по умолчанию): создаёт пустое тело вызовом Init(). Клип-модель и массовые свойства ещё не заданы; вызывающий код должен вызвать SetClipModel() и SetDensity(), прежде чем добавлять тело в физический объект.
====================
*/
idAFBody::idAFBody( void ) {
	Init();
}

/*
================
idAFBody::idAFBody
================
*/
/*
====================
[EN] idAFBody::idAFBody( name, clipModel, density ): creates a fully configured body. The assertions require a non-NULL trace model (a convex collision model that supports sweeps and contact queries). Init() sets defaults, then the given name is stored, clipModel ownership is transferred to the body through SetClipModel() (this->clipModel is reset to NULL first, so the freshly passed model is not deleted), SetDensity() computes mass and inertia properties from the model volume, and the model's current world pose is copied into the current state and duplicated into the next state.
[RU] idAFBody::idAFBody( name, clipModel, density ): создаёт полностью настроенное тело. Проверки assert требуют ненулевую trace-модель (выпуклую модель столкновений, поддерживающую «протяжку» и контактные запросы). Init() задаёт значения по умолчанию, затем сохраняется имя, владение clipModel передаётся телу через SetClipModel() (this->clipModel сначала сбрасывается в NULL, чтобы только что переданная модель не была удалена), SetDensity() вычисляет массу и инерцию по объёму модели, а текущее мировое положение модели копируется в состояние current и дублируется в next.
@param name [EN] body name, unique inside the articulated figure [RU] имя тела, уникальное внутри сочленённой фигуры
@param clipModel [EN] collision model to own; must be non-NULL and a trace model [RU] модель столкновений, переходящая во владение; должна быть ненулевой и являться trace-моделью
@param density [EN] mass density in mass units per cubic world unit [RU] плотность в единицах массы на кубический мировой юнит
====================
*/
idAFBody::idAFBody( const idStr &name, idClipModel *clipModel, float density ) {

	assert( clipModel );
	assert( clipModel->IsTraceModel() );

	Init();

	this->name = name;
	this->clipModel = NULL;

	SetClipModel( clipModel );
	SetDensity( density );

	current->worldOrigin = clipModel->GetOrigin();
	current->worldAxis = clipModel->GetAxis();
	*next = *current;

}

/*
================
idAFBody::~idAFBody
================
*/
/*
====================
[EN] idAFBody::~idAFBody: destructor. Deletes the clip model owned by this body. The physics object and other bodies are not informed here, so the owner must detach the body from the articulated figure (and its tree/constraints) before destroying it.
[RU] idAFBody::~idAFBody: деструктор. Удаляет клип-модель, принадлежащую телу. Физический объект и другие тела здесь не уведомляются, поэтому владелец должен отсоединить тело от сочленённой фигуры (её дерева/ограничений) до его уничтожения.
====================
*/
idAFBody::~idAFBody( void ) {
	delete clipModel;
}

/*
================
idAFBody::Init
================
*/
/*
====================
[EN] idAFBody::Init: resets every field of the body to a safe default. Called by both constructors. Sets a placeholder name, clears all pointers (parent, clipModel, primaryConstraint, tree), sets friction/bouncyness to -1 (meaning "not overridden by the body", resolved later in idPhysics_AF::AddBody() from the figure-wide values), clipMask to 0, zeroes vectors/forces, creates a unit-mass identity-inertia body, points current/next at the two state buffers, zeroes solver vectors and response bookkeeping, and clears the flag bitfield except selfCollision = true and isZero = true.
[RU] idAFBody::Init: сбрасывает все поля тела в безопасные значения по умолчанию. Вызывается обоими конструкторами. Задаёт имя-заглушку, обнуляет все указатели (parent, clipModel, primaryConstraint, tree), ставит трение/упругость в -1 (означает «не переопределено телом», позже в idPhysics_AF::AddBody() подставляются значения фигуры), clipMask = 0, обнуляет векторы/силы, создаёт тело единичной массы с единичным тензором инерции, направляет current/next на два буфера состояния, обнуляет векторы решателя и учёт откликов, а также очищает битовое поле флагов, кроме selfCollision = true и isZero = true.
====================
*/
void idAFBody::Init( void ) {
	// [EN] Identifier and structural pointers: name = "noname" placeholder; parent = NULL (root of its tree until attached); clipModel = NULL (no collision shape yet); primaryConstraint = NULL (no parent joint yet); tree = NULL (not yet part of an idAFTree). Note: Init() does NOT clear children, constraints, I, invI, J or inverseWorldSpatialInertia; those are filled in later by idPhysics_AF when the body is added (original behavior).
	// [RU] Идентификатор и структурные указатели: name = "noname" (заглушка); parent = NULL (корень дерева, пока тело не привязано); clipModel = NULL (формы столкновений ещё нет); primaryConstraint = NULL (первичного сустава ещё нет); tree = NULL (ещё не входит в idAFTree). Замечание: Init() НЕ очищает children, constraints, I, invI, J и inverseWorldSpatialInertia — они заполняются позже в idPhysics_AF при добавлении тела (поведение оригинала).
	name						= "noname";
	parent						= NULL;
	clipModel					= NULL;
	primaryConstraint			= NULL;
	tree						= NULL;

	// [EN] Material/interaction settings: linearFriction, angularFriction, contactFriction and bouncyness are all -1 ("not set"): idPhysics_AF::AddBody() checks for a negative linearFriction and copies the figure's default linear/angular/contact friction, and checks for a negative bouncyness and copies the figure's default bounce. clipMask = 0 (collides with nothing until the figure default or SetClipMask() provides a mask; note fl.clipMaskSet is not set here).
	// [RU] Настройки взаимодействия: linearFriction, angularFriction, contactFriction и bouncyness равны -1 («не задано»): idPhysics_AF::AddBody() при отрицательном linearFriction копирует значения трения фигуры (линейное/угловое/контактное), а при отрицательном bouncyness — упругость фигуры. clipMask = 0 (ни с чем не сталкивается, пока маска не задана значением фигуры или SetClipMask(); учтите, что fl.clipMaskSet здесь не выставляется).
	linearFriction				= -1.0f;
	angularFriction				= -1.0f;
	contactFriction				= -1.0f;
	bouncyness					= -1.0f;
	clipMask					= 0;

	// [EN] Contact/override helpers: frictionDir = zero (no fixed friction direction), contactMotorDir = zero, contactMotorVelocity = 0 (target velocity of the contact motor), contactMotorForce = 0 (maximum motor force). All three motor fields are inert while fl.useContactMotorDir / fl.useFrictionDir are false (they are cleared by memset(&fl) below).
	// [RU] Вспомогательные поля контакта/переопределений: frictionDir = ноль (фиксированное направление трения не задано), contactMotorDir = ноль, contactMotorVelocity = 0 (целевая скорость контактного мотора), contactMotorForce = 0 (максимальная сила мотора). Все три поля мотора не работают, пока fl.useContactMotorDir / fl.useFrictionDir ложны (они очищаются memset(&fl) ниже).
	frictionDir					= vec3_zero;
	contactMotorDir				= vec3_zero;
	contactMotorVelocity		= 0.0f;
	contactMotorForce			= 0.0f;

	// [EN] Derived mass properties: mass = 1.0f and invMass = 1.0f (inverse mass, 1/mass), centerOfMass = zero (bodies are assumed to have their reference point at the center of mass), inertiaTensor = identity and inverseInertiaTensor = identity. Real values are computed by SetDensity().
	// [RU] Производные массовые свойства: mass = 1.0f и invMass = 1.0f (обратная масса, 1/mass), centerOfMass = ноль (предполагается, что точка отсчёта тела совпадает с центром масс), inertiaTensor = единичный и inverseInertiaTensor = единичный. Реальные значения вычисляет SetDensity().
	mass						= 1.0f;
	invMass						= 1.0f;
	centerOfMass				= vec3_zero;
	inertiaTensor				= mat3_identity;
	inverseInertiaTensor		= mat3_identity;

	// [EN] Physics state: state[0] and state[1] are two AFBodyPState_t buffers (worldOrigin, worldAxis, spatialVelocity = idVec6(linear, angular), externalForce = idVec6(force, torque)); current points to state[0], next to state[1] so integration can ping-pong between them. current is zeroed (position at origin, identity axis, zero velocity/force), *next = *current copies the same into the second buffer, and saved = *current stores a snapshot of this initial pose, later used by idPhysics_AF::SetPushed() to estimate how far the figure was pushed during a step (and written/read by Save/Restore).
	// [RU] Физическое состояние: state[0] и state[1] — два буфера AFBodyPState_t (worldOrigin, worldAxis, spatialVelocity = idVec6(линейная, угловая скорость), externalForce = idVec6(сила, момент)); current указывает на state[0], next — на state[1], чтобы интегрирование могло «перекидывать» состояние между ними. current обнуляется (позиция в начале координат, единичная ориентация, нулевые скорость/сила), *next = *current копирует то же во второй буфер, а saved = *current сохраняет снимок этой начальной позы, позже используемый в idPhysics_AF::SetPushed() для оценки того, насколько фигуру сдвинули за шаг (а также записываемый/читаемый в Save/Restore).
	current						= &state[0];
	next						= &state[1];
	current->worldOrigin		= vec3_zero;
	current->worldAxis			= mat3_identity;
	current->spatialVelocity	= vec6_zero;
	current->externalForce		= vec6_zero;
	*next						= *current;
	saved						= *current;
	// [EN] Rest pose snapshot: atRestOrigin = zero and atRestAxis = identity; used by idPhysics_AF to track the pose at which the figure was considered at rest (for sleeping/activation logic).
	// [RU] Снимок позы покоя: atRestOrigin = ноль и atRestAxis = единичная матрица; используются idPhysics_AF для запоминания позы, в которой фигура считалась находящейся в покое (логика сна/активации).
	atRestOrigin				= vec3_zero;
	atRestAxis					= mat3_identity;

	// [EN] Per-step solver vectors (all 6-dimensional: linear part in SubVec3(0), angular part in SubVec3(1)): s = temporary solution/right-hand-side vector, totalForce = total force/torque on the body, auxForce = force/torque from auxiliary constraints, acceleration = body acceleration. Zeroed here; resized to 6.
	// [RU] Векторы решателя на шаг (все 6-мерные: линейная часть в SubVec3(0), угловая в SubVec3(1)): s — временный вектор решения/правой части, totalForce — суммарная сила/момент на теле, auxForce — сила/момент от вспомогательных ограничений, acceleration — ускорение тела. Здесь обнуляются и получают размер 6.
	s.Zero( 6 );
	totalForce.Zero( 6 );
	auxForce.Zero( 6 );
	acceleration.Zero( 6 );

	// [EN] Response bookkeeping for the auxiliary-constraint solver (reallocated on every idPhysics_AF::AuxiliaryForces() call): response = NULL pointer to raw float storage for response forces (6 floats per entry with stride 8), responseIndex = NULL array of auxiliary-constraint column indices, numResponses = 0 number of stored responses, maxAuxiliaryIndex = 0 and maxSubTreeAuxiliaryIndex = 0 = largest auxiliary constraint index touching this body / its subtree (used by the af_useSymmetry optimization).
	// [RU] Учёт откликов для решателя вспомогательных ограничений (перевыделяется при каждом вызове idPhysics_AF::AuxiliaryForces()): response = NULL — указатель на сырой массив float для сил отклика (6 float на запись с шагом 8), responseIndex = NULL — массив индексов столбцов вспомогательных ограничений, numResponses = 0 — число сохранённых откликов, maxAuxiliaryIndex = 0 и maxSubTreeAuxiliaryIndex = 0 — наибольший индекс вспомогательного ограничения, затрагивающего это тело / его поддерево (нужны для оптимизации af_useSymmetry).
	response					= NULL;
	responseIndex				= NULL;
	numResponses				= 0;
	maxAuxiliaryIndex			= 0;
	maxSubTreeAuxiliaryIndex	= 0;

	// [EN] Flag bitfield fl is cleared to all-false first, then fl.selfCollision = true (this body may collide with other bodies of the same articulated figure) and fl.isZero = true (its solver vector s is currently zero; recalculated every solve). Other flags (clipMaskSet, spatialInertiaSparse, useFrictionDir, useContactMotorDir) start as false; spatialInertiaSparse is later set by idPhysics_AF::EvaluateBodies() when the center of mass is at the origin.
	// [RU] Битовое поле флагов fl сначала обнуляется, затем fl.selfCollision = true (тело может сталкиваться с другими телами той же сочленённой фигуры) и fl.isZero = true (вектор решателя s сейчас нулевой; пересчитывается на каждом решении). Остальные флаги (clipMaskSet, spatialInertiaSparse, useFrictionDir, useContactMotorDir) изначально ложны; spatialInertiaSparse позже выставляется в idPhysics_AF::EvaluateBodies(), когда центр масс в начале координат.
	memset( &fl, 0, sizeof( fl ) );

	fl.selfCollision			= true;
	fl.isZero					= true;
}

/*
================
idAFBody::SetClipModel
================
*/
/*
====================
[EN] idAFBody::SetClipModel: replaces the body's collision clip model. The body takes ownership of the passed pointer: the previous clip model is deleted first unless the new pointer is NULL or the same object. Passing the same pointer again is a no-op (keeps it).
[RU] idAFBody::SetClipModel: заменяет клип-модель столкновений тела. Тело забирает переданный указатель во владение: старая клип-модель сначала удаляется, если новый указатель не NULL и не совпадает с ней. Повторная передача того же указателя ничего не делает (модель сохраняется).
@param clipModel [EN] new collision model, ownership transferred to this body; may be NULL [RU] новая модель столкновений, владение переходит телу; может быть NULL
====================
*/
void idAFBody::SetClipModel( idClipModel *clipModel ) {
	if ( this->clipModel && this->clipModel != clipModel ) {
		delete this->clipModel;
	}
	this->clipModel = clipModel;
}

/*
================
idAFBody::SetFriction
================
*/
/*
====================
[EN] idAFBody::SetFriction: validates and stores the body's friction coefficients. Allowed ranges: linear and angular friction in [0, 1], contact friction >= 0 (no upper bound is checked; negative contact friction is rejected). On an out-of-range value a gameLocal.Warning is emitted (values printed with one decimal) and ALL three values keep their previous settings. Note the original warning text prints with "%.1f", so small violations may display rounded values.
[RU] idAFBody::SetFriction: проверяет и сохраняет коэффициенты трения тела. Допустимые диапазоны: линейное и угловое трение в [0, 1], контактное трение >= 0 (верхняя граница не проверяется; отрицательное контактное трение отклоняется). При выходе за диапазон выдаётся gameLocal.Warning (значения печатаются с одним знаком после запятой), и ВСЕ три значения остаются прежними. Замечание: исходный текст предупреждения печатает через "%.1f", поэтому малые нарушения могут отображаться округлённо.
@param linear [EN] translational friction coefficient, allowed [0, 1] [RU] коэффициент поступательного трения, допустимо [0, 1]
@param angular [EN] rotational friction coefficient, allowed [0, 1] [RU] коэффициент вращательного трения, допустимо [0, 1]
@param contact [EN] friction with contact surfaces, allowed >= 0 [RU] трение с контактными поверхностями, допустимо >= 0
====================
*/
void idAFBody::SetFriction( float linear, float angular, float contact ) {
	if ( linear < 0.0f || linear > 1.0f ||
			angular < 0.0f || angular > 1.0f ||
				contact < 0.0f ) {
		gameLocal.Warning( "idAFBody::SetFriction: friction out of range, linear = %.1f, angular = %.1f, contact = %.1f", linear, angular, contact );
		return;
	}
	linearFriction = linear;
	angularFriction = angular;
	contactFriction = contact;
}

/*
================
idAFBody::SetBouncyness
================
*/
/*
====================
[EN] idAFBody::SetBouncyness: validates and stores the body's bounciness (restitution-like factor in [0, 1]; the original code spells the name with "y"). Out-of-range values trigger a warning and leave the old value unchanged.
[RU] idAFBody::SetBouncyness: проверяет и сохраняет упругость тела (фактор отскока в [0, 1]; в оригинале имя пишется с «y» — Bouncyness). Выход за диапазон вызывает предупреждение, старое значение не меняется.
@param bounce [EN] new bounciness in [0, 1] [RU] новая упругость в [0, 1]
====================
*/
void idAFBody::SetBouncyness( float bounce ) {
	if ( bounce < 0.0f || bounce > 1.0f ) {
		gameLocal.Warning( "idAFBody::SetBouncyness: bouncyness out of range, bounce = %.1f", bounce );
		return;
	}
	bouncyness = bounce;
}

/*
================
idAFBody::SetDensity
================
*/
/*
====================
[EN] idAFBody::SetDensity: recomputes the body's mass, center of mass and inertia tensor from the collision clip model and the given density (mass per cubic world unit), optionally scaling the inertia tensor by inertiaScale. Requires clipModel to be set. If the computed mass is invalid (<= 0 or NaN), the body falls back to mass = 1, zero center of mass and identity inertia tensor with a warning. The center of mass is always forced to (0,0,0) because the solver assumes the body reference point IS the center of mass (a warning is emitted if the model's COM differs by more than CENTER_OF_MASS_EPSILON = 1e-4). Then invMass = 1/mass and inverseInertiaTensor is computed: for a diagonal tensor (within 1e-3) the off-diagonals are zeroed and the inverse is 1/diagonal entries (no check for zero diagonal entries); otherwise the full matrix is inverted with Inverse().
[RU] idAFBody::SetDensity: пересчитывает массу, центр масс и тензор инерции тела по клип-модели столкновений и заданной плотности (масса на кубический мировой юнит), при необходимости масштабируя тензор инерции матрицей inertiaScale. Требует заданной clipModel. Если вычисленная масса некорректна (<= 0 или NaN), тело с предупреждением переходит на массу 1, нулевой центр масс и единичный тензор инерции. Центр масс всегда принудительно обнуляется, так как решатель считает точку отсчёта тела центром масс (предупреждение выдаётся, если центр масс модели отличается от нуля больше чем на CENTER_OF_MASS_EPSILON = 1e-4). Затем invMass = 1/mass и вычисляется inverseInertiaTensor: для диагонального тензора (в пределах 1e-3) внедиагональные элементы обнуляются, а обратные равны 1/диагональным (нулевые диагональные элементы не проверяются); иначе матрица обращается целиком через Inverse().
@param density [EN] mass density in mass units per cubic world unit [RU] плотность в единицах массы на кубический мировой юнит
@param inertiaScale [EN] optional diagonal/axis scaling matrix for the inertia tensor (default mat3_identity means no scaling) [RU] необязательная матрица масштабирования тензора инерции (по умолчанию mat3_identity — без масштабирования)
====================
*/
void idAFBody::SetDensity( float density, const idMat3 &inertiaScale ) {

	// [EN] Original comment: "get the body mass properties" — asks the clip model for mass, center of mass and inertia tensor for the given density (computed from the model's volume/shape).
	// [RU] Исходный комментарий: «get the body mass properties» — получаем массовые свойства тела: клип-модель вычисляет массу, центр масс и тензор инерции для заданной плотности (по объёму/форме модели).
	// get the body mass properties
	clipModel->GetMassProperties( density, mass, centerOfMass, inertiaTensor );

	// [EN] Original comment: "make sure we have a valid mass" — if mass <= 0 or NaN, warn and fall back to a unit mass at the origin with identity inertia so the solver never divides by zero.
	// [RU] Исходный комментарий: «make sure we have a valid mass» — убеждаемся в корректности массы: если mass <= 0 или NaN, выдаём предупреждение и переходим к единичной массе в начале координат с единичным тензором инерции, чтобы решатель никогда не делил на ноль.
	// make sure we have a valid mass
	if ( mass <= 0.0f || FLOAT_IS_NAN( mass ) ) {
		gameLocal.Warning( "idAFBody::SetDensity: invalid mass for body '%s'", name.c_str() );
		mass = 1.0f;
		centerOfMass.Zero();
		inertiaTensor.Identity();
	}

	// [EN] Original comment: "make sure the center of mass is at the body origin" — if the model's COM is farther than CENTER_OF_MASS_EPSILON from zero, warn and still force centerOfMass to zero. Original quirk: the warning text says "idAFBody::SetDentity" (typo for SetDensity), preserved as-is.
	// [RU] Исходный комментарий: «make sure the center of mass is at the body origin» — убеждаемся, что центр масс в начале координат тела: если центр масс модели дальше CENTER_OF_MASS_EPSILON от нуля, выдаём предупреждение и всё равно обнуляем centerOfMass. Особенность оригинала: текст предупреждения содержит "idAFBody::SetDentity" (опечатка вместо SetDensity), сохранено как есть.
	// make sure the center of mass is at the body origin
	if ( !centerOfMass.Compare( vec3_origin, CENTER_OF_MASS_EPSILON ) ) {
		gameLocal.Warning( "idAFBody::SetDentity: center of mass not at origin for body '%s'", name.c_str() );
	}
	centerOfMass.Zero();

	// [EN] Original comment: "calculate the inverse mass and inverse inertia tensor" — invMass = 1/mass; inertiaScale (if not identity) multiplies the inertia tensor; if the tensor is diagonal (IsDiagonal with tolerance 1e-3) the code explicitly zeroes off-diagonals and sets the inverse diagonal to 1/Ixx, 1/Iyy, 1/Izz; otherwise it calls inertiaTensor.Inverse(). Note that spatialInertiaSparse is NOT set here; it is set per step in idPhysics_AF::EvaluateBodies().
	// [RU] Исходный комментарий: «calculate the inverse mass and inverse inertia tensor» — вычисляем обратную массу и обратный тензор инерции: invMass = 1/mass; inertiaScale (если не единичная) умножает тензор инерции; если тензор диагональный (IsDiagonal с допуском 1e-3), код явно обнуляет внедиагональные элементы и ставит обратные диагональные 1/Ixx, 1/Iyy, 1/Izz; иначе вызывается inertiaTensor.Inverse(). Заметьте: флаг spatialInertiaSparse здесь НЕ выставляется — он определяется на каждом шаге в idPhysics_AF::EvaluateBodies().
	// calculate the inverse mass and inverse inertia tensor
	invMass = 1.0f / mass;
	if ( inertiaScale != mat3_identity ) {
		inertiaTensor *= inertiaScale;
	}
	if ( inertiaTensor.IsDiagonal( 1e-3f ) ) {
		inertiaTensor[0][1] = inertiaTensor[0][2] = 0.0f;
		inertiaTensor[1][0] = inertiaTensor[1][2] = 0.0f;
		inertiaTensor[2][0] = inertiaTensor[2][1] = 0.0f;
		inverseInertiaTensor.Identity();
		inverseInertiaTensor[0][0] = 1.0f / inertiaTensor[0][0];
		inverseInertiaTensor[1][1] = 1.0f / inertiaTensor[1][1];
		inverseInertiaTensor[2][2] = 1.0f / inertiaTensor[2][2];
	}
	else {
		inverseInertiaTensor = inertiaTensor.Inverse();
	}
}

/*
================
idAFBody::SetFrictionDirection
================
*/
/*
====================
[EN] idAFBody::SetFrictionDirection: sets a single fixed friction direction for this body (used instead of two friction axes for things like conveyor belts or sliding-only surfaces). The passed direction is assumed to be in world space and is converted into body-local space (multiplied by the transposed current world axis) so it rotates with the body; the direction is not normalized. Sets fl.useFrictionDir = true.
[RU] idAFBody::SetFrictionDirection: задаёт единственное фиксированное направление трения для тела (используется вместо двух осей трения, например для конвейеров или поверхностей со скольжением только в одном направлении). Переданное направление считается мировым и переводится в локальное пространство тела (умножением на транспонированную текущую мировую ось), чтобы вращаться вместе с телом; направление не нормализуется. Выставляет fl.useFrictionDir = true.
@param dir [EN] friction direction in world space (not normalized here) [RU] направление трения в мировых координатах (здесь не нормализуется)
====================
*/
void idAFBody::SetFrictionDirection( const idVec3 &dir ) {
	frictionDir = dir * current->worldAxis.Transpose();
	fl.useFrictionDir = true;
}

/*
================
idAFBody::GetFrictionDirection
================
*/
/*
====================
[EN] idAFBody::GetFrictionDirection: if a fixed friction direction was set (fl.useFrictionDir), converts the stored body-local direction back to world space and writes it into dir, returning true. Otherwise returns false and leaves dir unchanged.
[RU] idAFBody::GetFrictionDirection: если фиксированное направление трения задано (fl.useFrictionDir), переводит сохранённое локальное направление обратно в мировые координаты, записывает его в dir и возвращает true. Иначе возвращает false, не изменяя dir.
@param dir [EN] output: world-space friction direction when the function returns true [RU] выход: направление трения в мировых координатах, если функция вернула true
@return [EN] true if a fixed friction direction is set, false otherwise [RU] true, если фиксированное направление трения задано, иначе false
====================
*/
bool idAFBody::GetFrictionDirection( idVec3 &dir ) const {
	if ( fl.useFrictionDir ) {
		dir = frictionDir * current->worldAxis;
		return true;
	}
	return false;
}

/*
================
idAFBody::SetContactMotorDirection
================
*/
/*
====================
[EN] idAFBody::SetContactMotorDirection: sets the direction in which the contact motor should push this body while it touches another surface (e.g. a conveyor or a paddle). The direction is world space at call time, converted into body-local space (multiplied by the transposed current world axis), not normalized, and enables the motor direction flag fl.useContactMotorDir.
[RU] idAFBody::SetContactMotorDirection: задаёт направление, в котором контактный мотор должен толкать тело, пока оно касается другой поверхности (например, конвейер или лопатка). Направление задаётся в мировых координатах на момент вызова и переводится в локальное пространство тела (умножением на транспонированную текущую мировую ось), не нормализуется; выставляет флаг fl.useContactMotorDir.
@param dir [EN] motor direction in world space (not normalized here) [RU] направление мотора в мировых координатах (здесь не нормализуется)
====================
*/
void idAFBody::SetContactMotorDirection( const idVec3 &dir ) {
	contactMotorDir = dir * current->worldAxis.Transpose();
	fl.useContactMotorDir = true;
}

/*
================
idAFBody::GetContactMotorDirection
================
*/
/*
====================
[EN] idAFBody::GetContactMotorDirection: if a contact motor direction was set (fl.useContactMotorDir), converts the stored body-local direction to world space, writes it into dir and returns true; otherwise returns false and leaves dir unchanged.
[RU] idAFBody::GetContactMotorDirection: если направление контактного мотора задано (fl.useContactMotorDir), переводит сохранённое локальное направление в мировые координаты, записывает в dir и возвращает true; иначе возвращает false, не изменяя dir.
@param dir [EN] output: world-space motor direction when the function returns true [RU] выход: направление мотора в мировых координатах, если функция вернула true
@return [EN] true if a contact motor direction is set, false otherwise [RU] true, если направление контактного мотора задано, иначе false
====================
*/
bool idAFBody::GetContactMotorDirection( idVec3 &dir ) const {
	if ( fl.useContactMotorDir ) {
		dir = contactMotorDir * current->worldAxis;
		return true;
	}
	return false;
}

/*
================
idAFBody::GetPointVelocity
================
*/
/*
====================
[EN] idAFBody::GetPointVelocity: returns the world-space velocity of a point that is rigidly attached to this body: v_point = linearVelocity + angularVelocity x r, where r = point - bodyWorldOrigin is the lever arm from the body origin to the point. Used for damping, joint/contact velocity computations and other constraint terms.
[RU] idAFBody::GetPointVelocity: возвращает скорость точки, жёстко связанной с телом, в мировых координатах: v_точки = линейнаяСкорость + угловаяСкорость x r, где r = point - мировое начало тела — плечо от начала координат тела до точки. Используется для демпфирования, вычисления скоростей в суставах/контактах и других членов ограничений.
@param point [EN] world-space position of the point [RU] положение точки в мировых координатах
@return [EN] world-space linear velocity of that point [RU] линейная скорость этой точки в мировых координатах
====================
*/
idVec3 idAFBody::GetPointVelocity( const idVec3 &point ) const {
	// [EN] Local r = lever arm from the body's world origin to the queried point; the rotational velocity contribution is angular x r (spatialVelocity SubVec3(1) is angular velocity).
	// [RU] Локальная переменная r — плечо от мирового начала тела до запрошенной точки; вклад вращения равен angular x r (SubVec3(1) у spatialVelocity — это угловая скорость).
	idVec3 r = point - current->worldOrigin;
	return current->spatialVelocity.SubVec3(0) + current->spatialVelocity.SubVec3(1).Cross( r );
}

/*
================
idAFBody::AddForce
================
*/
/*
====================
[EN] idAFBody::AddForce: accumulates an external world-space force applied at a world-space point into the current state's externalForce vector: the linear part receives force, and the angular part (torque about the body origin) receives (point - worldOrigin) x force. The force persists in current->externalForce until cleared by the physics integration step, so calling AddForce multiple times sums the contributions.
[RU] idAFBody::AddForce: накапливает внешнюю силу в мировых координатах, приложенную в точке мировых координат, в векторе externalForce текущего состояния: линейная часть получает force, а угловая (момент относительно начала тела) — (point - worldOrigin) x force. Сила хранится в current->externalForce до очистки шагом интегрирования физики, поэтому многократные вызовы AddForce суммируют вклады.
@param point [EN] world-space point of application [RU] точка приложения в мировых координатах
@param force [EN] world-space force vector (in force units) [RU] вектор силы в мировых координатах (в единицах силы)
====================
*/
void idAFBody::AddForce( const idVec3 &point, const idVec3 &force ) {
	current->externalForce.SubVec3(0) += force;
	current->externalForce.SubVec3(1) += (point - current->worldOrigin).Cross( force );
}

/*
================
idAFBody::InverseWorldSpatialInertiaMultiply

  dst = this->inverseWorldSpatialInertia * v;
================
*/
/*
====================
[EN] idAFBody::InverseWorldSpatialInertiaMultiply: computes dst = inverseWorldSpatialInertia * v, i.e. multiplies the 6x6 inverse spatial inertia matrix (world space) by a 6-component spatial vector v: dst[0..2] = linear part, dst[3..5] = angular part. The matrix is stored row-major (mPtr[row*6 + col]). Fast path for fl.spatialInertiaSparse (set by idPhysics_AF::EvaluateBodies() when the center of mass is at the body origin and the matrix is block-diagonal: diagonal mass block in rows 0..2 and 3x3 inertia block in rows 3..5). Original quirk: if the matrix is not sparse, a warning is logged and dst is left UNCHANGED (no general fallback multiply).
[RU] idAFBody::InverseWorldSpatialInertiaMultiply: вычисляет dst = inverseWorldSpatialInertia * v, то есть умножает матрицу 6x6 обратной пространственной инерции (в мировых координатах) на 6-компонентный пространственный вектор v: dst[0..2] — линейная часть, dst[3..5] — угловая. Матрица хранится построчно (mPtr[row*6 + col]). Быстрый путь для fl.spatialInertiaSparse (выставляется в idPhysics_AF::EvaluateBodies(), когда центр масс в начале координат и матрица блочно-диагональна: диагональный блок массы в строках 0..2 и блок инерции 3x3 в строках 3..5). Особенность оригинала: если матрица не разреженная, пишется предупреждение, а dst остаётся БЕЗ ИЗМЕНЕНИЙ (общего запасного умножения нет).
@param dst [EN] output sparse vector of at least 6 floats; overwritten with the result [RU] выходной вектор минимум из 6 float; перезаписывается результатом
@param v [EN] input array of 6 floats (row of a constraint Jacobian transposed, or total force) [RU] входной массив из 6 float (строка якобиана ограничения или суммарная сила)
@return [EN] none (void); note the original existing doc line "dst = this->inverseWorldSpatialInertia * v;" [RU] ничего (void); исходная строка документации "dst = this->inverseWorldSpatialInertia * v;"
====================
*/
ID_INLINE void idAFBody::InverseWorldSpatialInertiaMultiply( idVecX &dst, const float *v ) const {
	// [EN] Locals: mPtr = raw float pointer to the 6x6 inverseWorldSpatialInertia matrix; vPtr = pointer to the input 6-vector; dstPtr = raw float pointer to the output idVecX.
	// [RU] Локальные переменные: mPtr — указатель на сырые float матрицы 6x6 inverseWorldSpatialInertia; vPtr — указатель на входной вектор из 6 float; dstPtr — указатель на сырые float выходного idVecX.
	const float *mPtr = inverseWorldSpatialInertia.ToFloatPtr();
	const float *vPtr = v;
	float *dstPtr = dst.ToFloatPtr();

	// [EN] Sparse layout: rows 0..2 only use the diagonal (invMass * v[0..2]); rows 3..5 use the full 3x3 inverse world inertia block times v[3..5]. The else branch only warns ("spatial inertia is not sparse for body %s") and does not write dst, so callers get uninitialized/stale dst in that case (original behavior).
	// [RU] Разреженная структура: строки 0..2 используют только диагональ (invMass * v[0..2]); строки 3..5 — полный блок инерции 3x3, умноженный на v[3..5]. Ветка else только предупреждает ("spatial inertia is not sparse for body %s") и не пишет dst, поэтому в этом случае вызывающий получает неинициализированный/старый dst (поведение оригинала).
	if ( fl.spatialInertiaSparse ) {
		dstPtr[0] = mPtr[0*6+0] * vPtr[0];
		dstPtr[1] = mPtr[1*6+1] * vPtr[1];
		dstPtr[2] = mPtr[2*6+2] * vPtr[2];
		dstPtr[3] = mPtr[3*6+3] * vPtr[3] + mPtr[3*6+4] * vPtr[4] + mPtr[3*6+5] * vPtr[5];
		dstPtr[4] = mPtr[4*6+3] * vPtr[3] + mPtr[4*6+4] * vPtr[4] + mPtr[4*6+5] * vPtr[5];
		dstPtr[5] = mPtr[5*6+3] * vPtr[3] + mPtr[5*6+4] * vPtr[4] + mPtr[5*6+5] * vPtr[5];
	} else {
		gameLocal.Warning( "spatial inertia is not sparse for body %s", name.c_str() );
	}
}

/*
================
idAFBody::Save
================
*/
/*
====================
[EN] idAFBody::Save: writes the body's persistent state to a savegame: friction values, bouncyness, clipMask, fixed friction/motor directions, contact motor velocity/force, mass properties, the current pose/velocity/external force (current->...) and the at-rest pose. Not saved (original behavior): name, parent/children/constraints/tree links, the flag bitfield fl, the next state buffer, the saved snapshot, and the solver/response buffers (rebuilt at runtime).
[RU] idAFBody::Save: записывает постоянное состояние тела в сохранение: значения трения, упругость, clipMask, фиксированные направления трения/мотора, скорость/силу контактного мотора, массовые свойства, текущую позу/скорость/внешнюю силу (current->...) и позу покоя. Не сохраняются (поведение оригинала): имя, связи parent/children/constraints/tree, битовое поле флагов fl, буфер next, снимок saved и буферы решателя/откликов (пересоздаются во время работы).
@param saveFile [EN] savegame writer owned by the caller [RU] объект записи сохранения, принадлежащий вызывающему коду
====================
*/
void idAFBody::Save( idSaveGame *saveFile ) {
	saveFile->WriteFloat( linearFriction );
	saveFile->WriteFloat( angularFriction );
	saveFile->WriteFloat( contactFriction );
	saveFile->WriteFloat( bouncyness );
	saveFile->WriteInt( clipMask );
	saveFile->WriteVec3( frictionDir );
	saveFile->WriteVec3( contactMotorDir );
	saveFile->WriteFloat( contactMotorVelocity );
	saveFile->WriteFloat( contactMotorForce );

	saveFile->WriteFloat( mass );
	saveFile->WriteFloat( invMass );
	saveFile->WriteVec3( centerOfMass );
	saveFile->WriteMat3( inertiaTensor );
	saveFile->WriteMat3( inverseInertiaTensor );

	saveFile->WriteVec3( current->worldOrigin );
	saveFile->WriteMat3( current->worldAxis );
	saveFile->WriteVec6( current->spatialVelocity );
	saveFile->WriteVec6( current->externalForce );
	saveFile->WriteVec3( atRestOrigin );
	saveFile->WriteMat3( atRestAxis );
}

/*
================
idAFBody::Restore
================
*/
/*
====================
[EN] idAFBody::Restore: reads back the fields written by Save() in the same order (frictions, bouncyness, clipMask, directions, contact motor values, mass properties, current state pose/velocities/forces, at-rest pose). The caller (idPhysics_AF::Restore) is responsible for re-attaching the body to its tree/constraints; flags in fl are not part of the saved data.
[RU] idAFBody::Restore: читает обратно поля, записанные Save(), в том же порядке (трение, упругость, clipMask, направления, параметры контактного мотора, массовые свойства, позу/скорости/силы текущего состояния, позу покоя). Вызывающий код (idPhysics_AF::Restore) отвечает за повторное подключение тела к дереву/ограничениям; флаги fl в сохранение не входят.
@param saveFile [EN] savegame reader owned by the caller [RU] объект чтения сохранения, принадлежащий вызывающему коду
====================
*/
void idAFBody::Restore( idRestoreGame *saveFile ) {
	saveFile->ReadFloat( linearFriction );
	saveFile->ReadFloat( angularFriction );
	saveFile->ReadFloat( contactFriction );
	saveFile->ReadFloat( bouncyness );
	saveFile->ReadInt( clipMask );
	saveFile->ReadVec3( frictionDir );
	saveFile->ReadVec3( contactMotorDir );
	saveFile->ReadFloat( contactMotorVelocity );
	saveFile->ReadFloat( contactMotorForce );

	saveFile->ReadFloat( mass );
	saveFile->ReadFloat( invMass );
	saveFile->ReadVec3( centerOfMass );
	saveFile->ReadMat3( inertiaTensor );
	saveFile->ReadMat3( inverseInertiaTensor );

	saveFile->ReadVec3( current->worldOrigin );
	saveFile->ReadMat3( current->worldAxis );
	saveFile->ReadVec6( current->spatialVelocity );
	saveFile->ReadVec6( current->externalForce );
	saveFile->ReadVec3( atRestOrigin );
	saveFile->ReadMat3( atRestAxis );
}



/*
====================
[EN] Class idAFTree: one tree of articulated-figure bodies connected by primary constraints (a joint hierarchy, e.g. a ragdoll skeleton: pelvis = root, spine/limbs = children). It implements the O(n) tree solver that keeps the figure's joints rigid without building a huge global matrix:
     - Factor() precomputes, bottom-up (leaves to root), the constraint-space inverse inertias invI and transformed Jacobians J on bodies and primary constraints;
     - CalculateForces() computes the primary constraint impulses (Lagrange multipliers lm) top-down for a simulation step;
     - Solve() is the two-pass propagation routine used by both;
     - Response() propagates the effect of one auxiliary-constraint row through the tree to fill the response columns of the auxiliary LCP matrix (this is what lets contacts, limits, friction and suspension couple to the jointed figure);
     - SortBodies()/SortBodies_r() order bodies so parents precede children; SetMaxSubTreeAuxiliaryIndex() prepares data for the af_useSymmetry optimization.
     Storage: sortedBodies (all bodies of this tree, root at index 0). The solver arrays themselves live in idAFBody (I, invI, J, s, lm, fl.isZero) and idAFConstraint. The methods are declared const but mutate those objects through pointers (logical mutation).
[RU] Класс idAFTree: одно дерево тел сочленённой фигуры, связанных первичными ограничениями (иерархия суставов, например скелет тряпичной куклы: таз — корень, позвоночник/конечности — дети). Реализует древовидный решатель за O(n), который удерживает суставы фигуры жёсткими без построения огромной общей матрицы:
     - Factor() снизу вверх (от листьев к корню) заранее вычисляет обратные инерции в пространстве ограничений invI и преобразованные якобианы J на телах и первичных ограничениях;
     - CalculateForces() вычисляет импульсы первичных ограничений (множители Лагранжа lm) на шаг симуляции;
     - Solve() — двухпроходная процедура распространения, используемая обоими;
     - Response() распространяет эффект одной строки вспомогательного ограничения по дереву, заполняя столбцы откликов вспомогательной матрицы LCP (именно так контакты, лимиты, трение и подвеска связываются с сочленённой фигурой);
     - SortBodies()/SortBodies_r() упорядочивают тела так, чтобы родители шли раньше детей; SetMaxSubTreeAuxiliaryIndex() готовит данные для оптимизации af_useSymmetry.
     Хранение: sortedBodies (все тела этого дерева, корень с индексом 0). Сами массивы решателя живут в idAFBody (I, invI, J, s, lm, fl.isZero) и idAFConstraint. Методы объявлены const, но меняют эти объекты через указатели (логическое изменение).
====================
*/
//===============================================================
//                                                        M
//  idAFTree                                             MrE
//                                                        E
//===============================================================

/*
================
idAFTree::Factor

  factor matrix for the primary constraints in the tree
================
*/
/*
====================
[EN] idAFTree::Factor: computes the tree factorization for the primary constraints (original doc: "factor matrix for the primary constraints in the tree"), walking bodies from the leaves up toward the root (reverse sortedBodies order). For every child body of a body it forms childI = -(J^T * I * J) in the child's joint space (size = number of rows of the child's primary constraint Jacobian), inverts it into child->invI (warning if the inverse fails), scales child->J = child->invI * child->J and subtracts child->J^T * childI * child->J from the parent body's I. After all children are processed, the body's own invI = inverse(body->I) (warning if it fails), and if the body has a primary constraint its J is scaled by body->invI. A leaf with a primary constraint simply gets J = inverseWorldSpatialInertia * J. Called once per physics setup step (idPhysics_AF::PrimaryFactor) before the forces are calculated. Note: the method is const but writes through body/constraint pointers.
[RU] idAFTree::Factor: вычисляет факторизацию дерева для первичных ограничений (исходная документация: «factor matrix for the primary constraints in the tree»), обходя тела от листьев к корню (в обратном порядке sortedBodies). Для каждого дочернего тела body формируется childI = -(J^T * I * J) в пространстве сустава ребёнка (размер = число строк якобиана первичного ограничения ребёнка), обращается в child->invI (предупреждение при неудаче), масштабируется child->J = child->invI * child->J, а из I родительского тела вычитается child->J^T * childI * child->J. После обработки всех детей вычисляется собственный invI = inverse(body->I) (предупреждение при неудаче), и если у тела есть первичное ограничение, его J умножается на body->invI. Лист с первичным ограничением просто получает J = inverseWorldSpatialInertia * J. Вызывается один раз на шаг настройки физики (idPhysics_AF::PrimaryFactor) перед вычислением сил. Замечание: метод const, но пишет через указатели на тела/ограничения.
====================
*/
void idAFTree::Factor( void ) const {
	// [EN] Locals of Factor(): i = index walking sortedBodies from the last (leaves) to 0 (root); j = index over body->children; body = current body; child = primary constraint of the current child body (child->body1 is that child body, child->body2 is the parent); childI = scratch matrix (at most 6x6, allocated below on the stack via MATX_ALLOCA) holding -(J^T * I * J) for the current child.
	// [RU] Локальные переменные Factor(): i — индекс обхода sortedBodies от последнего (листья) к 0 (корень); j — индекс по body->children; body — текущее тело; child — первичное ограничение текущего дочернего тела (child->body1 — это дочернее тело, child->body2 — родитель); childI — временная матрица (не более 6x6, выделяется ниже на стеке через MATX_ALLOCA) для -(J^T * I * J) текущего ребёнка.
	int i, j;
	idAFBody *body;
	idAFConstraint *child;
	idMatX childI;

	// [EN] Allocate the 6x6 scratch matrix on the stack (MATX_ALLOCA = alloca-based temporary matrix, no heap allocation); its actual size is adjusted per child with SetSize( rows, rows ) because a primary constraint may have fewer than 6 rows (e.g. a ball joint).
	// [RU] Выделяем временную матрицу 6x6 на стеке (MATX_ALLOCA — временная матрица на alloca, без выделения в куче); её реальный размер подгоняется под каждого ребёнка через SetSize( rows, rows ), так как у первичного ограничения может быть меньше 6 строк (например, у шарнира «шар в гнезде»).
	childI.SetData( 6, 6, MATX_ALLOCA( 6 * 6 ) );

	// [EN] Original comment: "from the leaves up towards the root" — reverse iteration guarantees children are processed (their J and I are ready) before their parent. A body with children enters the multi-body branch; a leaf uses the simpler branch further below.
	// [RU] Исходный комментарий: «from the leaves up towards the root» — обратный проход гарантирует, что дети обработаны (их J и I готовы) раньше родителя. Тело с детьми попадает в ветку с несколькими телами; лист — в более простую ветку ниже.
	// from the leaves up towards the root
	for ( i = sortedBodies.Num() - 1; i >= 0; i-- ) {
		body = sortedBodies[i];

		if ( body->children.Num() ) {

			for ( j = 0; j < body->children.Num(); j++ ) {

				child = body->children[j]->primaryConstraint;

	// [EN] Original comment: "child->I = - child->body1->J.Transpose() * child->body1->I * child->body1->J;". This is the child's effective inverse inertia in its primary-constraint space: childI = -(J_child^T * I_child * J_child), computed with TransposeMultiply(I).Multiply(childI, J) and Negate(). Then child->invI = inverse(childI) via InverseFastSelf() (warning if it fails), child->J = child->invI * child->J is the transformed constraint matrix, and the parent's I is reduced by the child's contribution: body->I -= (child->J^T * childI) * child->J. This is the tree analogue of eliminating a leaf's degrees of freedom.
	// [RU] Исходный комментарий: «child->I = - child->body1->J.Transpose() * child->body1->I * child->body1->J;». Это эффективная обратная инерция ребёнка в пространстве его первичного ограничения: childI = -(J_ребёнка^T * I_ребёнка * J_ребёнка), вычисляется через TransposeMultiply(I).Multiply(childI, J) и Negate(). Затем child->invI = inverse(childI) через InverseFastSelf() (предупреждение при неудаче), child->J = child->invI * child->J — преобразованная матрица ограничения, а I родителя уменьшается на вклад ребёнка: body->I -= (child->J^T * childI) * child->J. Это древовидный аналог исключения степеней свободы листа.
				// child->I = - child->body1->J.Transpose() * child->body1->I * child->body1->J;
				childI.SetSize( child->J1.GetNumRows(), child->J1.GetNumRows() );
				child->body1->J.TransposeMultiply( child->body1->I ).Multiply( childI, child->body1->J );
				childI.Negate();

				child->invI = childI;
				if ( !child->invI.InverseFastSelf() ) {
					gameLocal.Warning( "idAFTree::Factor: couldn't invert %dx%d matrix for constraint '%s'",
									child->invI.GetNumRows(), child->invI.GetNumColumns(), child->GetName().c_str() );
				}
				child->J = child->invI * child->J;

				body->I -= child->J.TransposeMultiply( childI ) * child->J;
			}

	// [EN] After eliminating all children, the body's own transformed inertia is inverted: body->invI = inverse(body->I) with InverseFastSelf(); on failure a warning is printed. If the body has a primary constraint (it is not the root), its transformed matrix is scaled: body->J = body->invI * body->J. Original quirk: the warning message prints child->invI's dimensions instead of body->invI's (and uses the "child" pointer left over from the loop above), preserved as-is.
	// [RU] После исключения всех детей обращается собственная преобразованная инерция тела: body->invI = inverse(body->I) через InverseFastSelf(); при неудаче печатается предупреждение. Если у тела есть первичное ограничение (это не корень), его преобразованная матрица масштабируется: body->J = body->invI * body->J. Особенность оригинала: в тексте предупреждения печатаются размеры child->invI вместо body->invI (и используется указатель "child", оставшийся от цикла выше), сохранено как есть.
			body->invI = body->I;
			if ( !body->invI.InverseFastSelf() ) {
				gameLocal.Warning( "idAFTree::Factor: couldn't invert %dx%d matrix for body %s",
								child->invI.GetNumRows(), child->invI.GetNumColumns(), body->GetName().c_str() );
			}
			if ( body->primaryConstraint ) {
				body->J = body->invI * body->J;
			}
		}
	// [EN] Leaf body (no children) that has a primary constraint: its effective inertia is just the world-space inverse spatial inertia, so its transformed constraint matrix becomes body->J = inverseWorldSpatialInertia * body->J. The root without primary constraint and without children needs no work here.
	// [RU] Лист (без детей) с первичным ограничением: его эффективная инерция — просто обратная пространственная инерция в мировых координатах, поэтому преобразованная матрица ограничения становится body->J = inverseWorldSpatialInertia * body->J. Корню без первичного ограничения и без детей здесь делать нечего.
		else if ( body->primaryConstraint ) {
			body->J = body->inverseWorldSpatialInertia * body->J;
		}
	}
}

/*
================
idAFTree::Solve

  solve for primary constraints in the tree
================
*/
/*
====================
[EN] idAFTree::Solve: solves for the primary constraint impulses in the tree given the right-hand-side vectors s already placed on bodies and/or primary constraints (original doc: "solve for primary constraints in the tree"). Two passes over sortedBodies: (1) upward, from the leaves to the root: for each child body, subtract child->J^T * child->s from its primaryConstraint->s and mark the constraint non-zero; then subtract primaryConstraint->J^T * primaryConstraint->s from the parent body's s and mark the body non-zero. (2) downward, from the root to the leaves: for each body with a primary constraint, solve constraint s = invI * s if non-zero, apply the reaction to the parent body (body2->s -= J * s), store lm = s, then propagate the body's s into its own primary constraint (constraint->s -= body->J * body->s) and store body->s = invI * body->s when the body has children. Whether a vector is known to be zero is tracked in fl.isZero to skip multiplications. When af_useSymmetry is enabled, subtrees whose maxSubTreeAuxiliaryIndex is less than auxiliaryIndex are skipped because they cannot affect that auxiliary row's response.
[RU] idAFTree::Solve: решает систему для импульсов первичных ограничений в дереве при уже заданных правых частях s на телах и/или первичных ограничениях (исходная документация: «solve for primary constraints in the tree»). Два прохода по sortedBodies: (1) вверх, от листьев к корню: для каждого дочернего тела вычитаем child->J^T * child->s из его primaryConstraint->s и помечаем ограничение ненулевым; затем вычитаем primaryConstraint->J^T * primaryConstraint->s из s родительского тела и помечаем тело ненулевым. (2) вниз, от корня к листьям: для каждого тела с первичным ограничением решаем s ограничения = invI * s (если оно ненулевое), применяем реакцию к родительскому телу (body2->s -= J * s), сохраняем lm = s, затем распространяем s тела в его собственное первичное ограничение (constraint->s -= body->J * body->s) и при наличии детей сохраняем body->s = invI * body->s. Признак того, что вектор заведомо нулевой, хранится в fl.isZero, чтобы пропускать умножения. При включённом af_useSymmetry поддеревья с maxSubTreeAuxiliaryIndex меньше auxiliaryIndex пропускаются, так как не могут повлиять на отклик этой вспомогательной строки.
@param auxiliaryIndex [EN] index of the auxiliary constraint row currently being processed (default 0 when solving ordinary primary forces in CalculateForces(); the row index k when called from Response()). Only used by the af_useSymmetry pruning. [RU] индекс строки вспомогательного ограничения, обрабатываемой сейчас (по умолчанию 0 при решении обычных первичных сил в CalculateForces(); индекс строки k при вызове из Response()). Используется только для отсечения в af_useSymmetry.
====================
*/
void idAFTree::Solve( int auxiliaryIndex ) const {
	// [EN] Locals of Solve(): i = pass index over sortedBodies (upward: last to 0; downward: 0 to last); j = index over body->children; body = current body; child = current child BODY (note: in Factor "child" was a constraint, here it is an idAFBody*); primaryConstraint = body->primaryConstraint (or child->primaryConstraint in the upward pass), the joint tying the body to its parent; useSymmetry is declared later inside the function.
	// [RU] Локальные переменные Solve(): i — индекс прохода по sortedBodies (вверх: от последнего к 0; вниз: от 0 к последнему); j — индекс по body->children; body — текущее тело; child — текущее дочернее ТЕЛО (заметьте: в Factor "child" было ограничением, здесь это idAFBody*); primaryConstraint — body->primaryConstraint (или child->primaryConstraint в проходе вверх), сустав, связывающий тело с родителем; useSymmetry объявляется ниже внутри функции.
	int i, j;
	idAFBody *body, *child;
	idAFConstraint *primaryConstraint;

	// [EN] Original comment: "from the leaves up towards the root" — upward pass. For every child body of body: if child->s is non-zero, primaryConstraint->s -= child->J^T * child->s (TransposeMultiplySub) and the constraint is marked non-zero; if the constraint's s is now non-zero, body->s -= primaryConstraint->J^T * primaryConstraint->s and the parent body is marked non-zero. fl.isZero is a lazy-zero flag: true means "s is known to be zero, skip the matrix product".
	// [RU] Исходный комментарий: «from the leaves up towards the root» — проход вверх. Для каждого дочернего тела body: если child->s ненулевой, primaryConstraint->s -= child->J^T * child->s (TransposeMultiplySub), и ограничение помечается ненулевым; если s ограничения стал ненулевым, body->s -= primaryConstraint->J^T * primaryConstraint->s, и родительское тело помечается ненулевым. fl.isZero — флаг «ленивого нуля»: true означает «s заведомо ноль, умножение матрицы можно пропустить».
	// from the leaves up towards the root
	for ( i = sortedBodies.Num() - 1; i >= 0; i-- ) {
		body = sortedBodies[i];

		for ( j = 0; j < body->children.Num(); j++ ) {
			child = body->children[j];
			primaryConstraint = child->primaryConstraint;

			if ( !child->fl.isZero ) {
				child->J.TransposeMultiplySub( primaryConstraint->s, child->s );
				primaryConstraint->fl.isZero = false;
			}
			if ( !primaryConstraint->fl.isZero ) {
				primaryConstraint->J.TransposeMultiplySub( body->s, primaryConstraint->s );
				body->fl.isZero = false;
			}
		}
	}

	// [EN] Local useSymmetry reads the cvar af_useSymmetry once per Solve() call: when enabled, the solver exploits symmetry of the auxiliary response matrix and skips tree branches that cannot contribute to the auxiliary row with index auxiliaryIndex.
	// [RU] Локальная переменная useSymmetry читает cvar af_useSymmetry один раз за вызов Solve(): при включении решатель использует симметрию матрицы откликов вспомогательных ограничений и пропускает ветви дерева, которые не могут влиять на вспомогательную строку с индексом auxiliaryIndex.
	bool useSymmetry = af_useSymmetry.GetBool();

	// [EN] Original comment: "from the root down towards the leaves" — downward pass. Only bodies that have a primary constraint are processed here (the root normally has none); bodies without one but with children are handled in the else-if branch below.
	// [RU] Исходный комментарий: «from the root down towards the leaves» — проход вниз. Здесь обрабатываются только тела, имеющие первичное ограничение (у корня его обычно нет); тела без первичного ограничения, но с детьми, обрабатываются в ветке else-if ниже.
	// from the root down towards the leaves
	for ( i = 0; i < sortedBodies.Num(); i++ ) {
		body = sortedBodies[i];
		primaryConstraint = body->primaryConstraint;

		if ( primaryConstraint ) {

	// [EN] Symmetry prune (first check): if af_useSymmetry is on and the parent's subtree contains no auxiliary row with index >= auxiliaryIndex, this body's primary constraint cannot influence the current auxiliary row, so skip the whole body. Note: body->parent is dereferenced without a NULL check; this is safe in practice only because a body with a primaryConstraint is never the root (the root has no parent).
	// [RU] Отсечение по симметрии (первая проверка): если af_useSymmetry включён и в поддереве родителя нет вспомогательной строки с индексом >= auxiliaryIndex, первичное ограничение этого тела не может повлиять на текущую вспомогательную строку — пропускаем всё тело. Замечание: body->parent разыменовывается без проверки на NULL; на практике это безопасно только потому, что тело с primaryConstraint никогда не является корнем (у корня нет родителя).
			if ( useSymmetry && body->parent->maxSubTreeAuxiliaryIndex < auxiliaryIndex ) {
				continue;
			}

	// [EN] Solve the primary constraint: if its s is non-zero, multiply by the precomputed inverse constraint inertia: s = invI * s. Then subtract the constraint's contribution from the parent body: body2->s -= J * s (body2 of a primary constraint is the parent body), and copy the result into the constraint's Lagrange multipliers lm = s (this is the impulse used later to apply joint forces to both bodies, and returned by GetMultiplier()).
	// [RU] Решаем первичное ограничение: если его s ненулевой, умножаем на заранее вычисленную обратную инерцию ограничения: s = invI * s. Затем вычитаем вклад ограничения из родительского тела: body2->s -= J * s (body2 первичного ограничения — родительское тело) и копируем результат в множители Лагранжа ограничения lm = s (этот импульс позже применяется как силы сустава к обоим телам и возвращается методом GetMultiplier()).
			if ( !primaryConstraint->fl.isZero ) {
				primaryConstraint->s = primaryConstraint->invI * primaryConstraint->s;
			}
			primaryConstraint->J.MultiplySub( primaryConstraint->s, primaryConstraint->body2->s );

			primaryConstraint->lm = primaryConstraint->s;

	// [EN] Symmetry prune (second check): after lm was stored, skip propagation to the body's children when neither this body nor its subtree is affected by auxiliary rows with index >= auxiliaryIndex.
	// [RU] Отсечение по симметрии (вторая проверка): после сохранения lm пропускаем распространение на детей тела, если ни само тело, ни его поддерево не затрагиваются вспомогательными строками с индексом >= auxiliaryIndex.
			if ( useSymmetry && body->maxSubTreeAuxiliaryIndex < auxiliaryIndex ) {
				continue;
			}

	// [EN] Propagate to the body's own primary constraint when the body has children: if body->s is non-zero, solve body->s = invI * body->s, then subtract body->J * body->s from the primary constraint's s (MultiplySub). This is the downward counterpart of the upward accumulation: the parent body's response is pushed down into its joint impulse.
	// [RU] Распространяем на собственное первичное ограничение тела, когда у тела есть дети: если body->s ненулевой, решаем body->s = invI * body->s, затем вычитаем body->J * body->s из s первичного ограничения (MultiplySub). Это нисходящая пара к восходящему накоплению: отклик родительского тела «продавливается» вниз в импульс его сустава.
			if ( body->children.Num() ) {
				if ( !body->fl.isZero ) {
					body->s = body->invI * body->s;
				}
				body->J.MultiplySub( body->s, primaryConstraint->s );
			}
	// [EN] Body without a primary constraint (normally the root) but with children: there is no joint impulse to store, so only solve the body's own response vector: body->s = invI * body->s. (A leaf without a primary constraint does nothing.)
	// [RU] Тело без первичного ограничения (обычно корень), но с детьми: импульса сустава нет, поэтому только решаем собственный вектор отклика тела: body->s = invI * body->s. (Лист без первичного ограничения ничего не делает.)
		} else if ( body->children.Num() ) {
			body->s = body->invI * body->s;
		}
	}
}

/*
================
idAFTree::Response

  calculate body forces in the tree in response to a constraint force
================
*/
/*
====================
[EN] idAFTree::Response: computes the body forces in this tree caused by one unit constraint impulse applied along row "row" of an auxiliary constraint, after all primary constraints have adjusted (original doc: "calculate body forces in the tree in response to a constraint force"). The resulting 6-component forces are appended to each body's response buffer with index auxiliaryIndex, forming one column of the auxiliary LCP response matrix. Called from idPhysics_AF::AuxiliaryForces once per tree touched by the constraint row. Side effects: modifies body/constraint solver temporaries (s, fl.isZero, lm), Solve() is invoked, and each body's response/responseIndex entries are appended.
[RU] idAFTree::Response: вычисляет силы на телах этого дерева, вызванные единичным импульсом ограничения вдоль строки "row" вспомогательного ограничения, после подстройки всех первичных ограничений (исходная документация: «calculate body forces in the tree in response to a constraint force»). Полученные 6-компонентные силы дописываются в буфер откликов каждого тела с индексом auxiliaryIndex, образуя столбец матрицы откликов вспомогательной LCP-системы. Вызывается из idPhysics_AF::AuxiliaryForces по разу на каждое дерево, затронутое строкой ограничения. Побочные эффекты: меняются временные величины решателя на телах/ограничениях (s, fl.isZero, lm), вызывается Solve(), а записи response/responseIndex каждого тела дополняются.
@param constraint [EN] auxiliary constraint whose Jacobian row is being applied (read-only) [RU] вспомогательное ограничение, чья строка якобиана прикладывается (только чтение)
@param row [EN] zero-based row index inside constraint->J1/J2 to apply [RU] индекс строки (с нуля) в constraint->J1/J2, которую прикладываем
@param auxiliaryIndex [EN] global index of this auxiliary row (column index in the response/LCP matrix); stored in each affected body's responseIndex and used by the af_useSymmetry pruning [RU] глобальный индекс этой вспомогательной строки (индекс столбца в матрице откликов/LCP); записывается в responseIndex затронутых тел и используется для отсечения af_useSymmetry
====================
*/
void idAFTree::Response( const idAFConstraint *constraint, int row, int auxiliaryIndex ) const {
	// [EN] Locals of Response(): i = index over sortedBodies; j = index over body->children; body = current body; child = primary constraint of a child body (idAFConstraint*); primaryConstraint = constraint attached to the current body or child; v = 6-component temporary spatial vector (allocated below with VECX_ALLOCA(6)); force is declared later inside the function.
	// [RU] Локальные переменные Response(): i — индекс по sortedBodies; j — индекс по body->children; body — текущее тело; child — первичное ограничение дочернего тела (idAFConstraint*); primaryConstraint — ограничение, привязанное к текущему телу или ребёнку; v — временный пространственный вектор из 6 компонент (выделяется ниже через VECX_ALLOCA(6)); force объявляется позже внутри функции.
	int i, j;
	idAFBody *body;
	idAFConstraint *child, *primaryConstraint;
	idVecX v;

	// [EN] Original comment: "if a single body don't waste time because there aren't any primary constraints". Fast path for a one-body tree: no joint propagation is needed, so the response force is simply the applied constraint row itself. If constraint->body1 belongs to this tree, its response gets constraint->J1 row "row"; otherwise the code assumes constraint->body2 belongs to this tree (no NULL check on body2 - original behavior) and stores constraint->J2 row "row" instead. In both cases responseIndex[numResponses] = auxiliaryIndex and numResponses is incremented.
	// [RU] Исходный комментарий: «if a single body don't waste time because there aren't any primary constraints» — если тело одно, не тратим время, так как первичных ограничений нет. Быстрый путь для дерева из одного тела: распространение по суставам не нужно, поэтому сила отклика — это сама приложенная строка ограничения. Если constraint->body1 принадлежит этому дереву, в его отклик пишется строка "row" из constraint->J1; иначе считается, что этому дереву принадлежит constraint->body2 (проверки body2 на NULL нет — поведение оригинала), и пишется строка "row" из constraint->J2. В обоих случаях responseIndex[numResponses] = auxiliaryIndex, а numResponses увеличивается.
	// if a single body don't waste time because there aren't any primary constraints
	if ( sortedBodies.Num() == 1 ) {
		body = constraint->body1;
		if ( body->tree == this ) {
			body->GetResponseForce( body->numResponses ) = constraint->J1.SubVec6( row );
			body->responseIndex[body->numResponses++] = auxiliaryIndex;
		}
		else {
			body = constraint->body2;
			body->GetResponseForce( body->numResponses ) = constraint->J2.SubVec6( row );
			body->responseIndex[body->numResponses++] = auxiliaryIndex;
		}
		return;
	}

	// [EN] Allocate a 6-element idVecX "v" on the stack (VECX_ALLOCA(6) = alloca buffer, no heap allocation); v holds the inverse spatial inertia multiplied by a Jacobian row (the body's velocity change per unit impulse), used to build the right-hand sides below.
	// [RU] Выделяем idVecX "v" из 6 элементов на стеке (VECX_ALLOCA(6) — буфер на alloca, без выделения в куче); v хранит величину «обратная пространственная инерция, умноженная на строку якобиана» (изменение скорости тела на единичный импульс), используемую для построения правых частей ниже.
	v.SetData( 6, VECX_ALLOCA( 6 ) );

	// [EN] Original comment: "initialize right hand side to zero" — for every body in the tree: zero the s of its primary constraint (if any) and set that constraint's isZero = true; zero the body's own s and set body->fl.isZero = true; and zero the body's next free response slot GetResponseForce(body->numResponses) (the slot is reserved now and filled later in this call, or remains zero if skipped by symmetry).
	// [RU] Исходный комментарий: «initialize right hand side to zero» — инициализируем правую часть нулём: для каждого тела дерева обнуляем s его первичного ограничения (если оно есть) и ставим у ограничения isZero = true; обнуляем собственный s тела и ставим body->fl.isZero = true; а также обнуляем следующий свободный слот отклика тела GetResponseForce(body->numResponses) (слот резервируется сейчас и заполняется позже в этом же вызове либо остаётся нулевым, если его пропустит оптимизация симметрии).
	// initialize right hand side to zero
	for ( i = 0; i < sortedBodies.Num(); i++ ) {
		body = sortedBodies[i];
		primaryConstraint = body->primaryConstraint;
		if ( primaryConstraint ) {
			primaryConstraint->s.Zero();
			primaryConstraint->fl.isZero = true;
		}
		body->s.Zero();
		body->fl.isZero = true;
		body->GetResponseForce( body->numResponses ).Zero();
	}

	// [EN] Original comment: "set right hand side for first constrained body". If constraint->body1 belongs to this tree: compute v = inverseWorldSpatialInertia * J1[row] (the body's velocity change caused by the unit impulse); if the body has a primary constraint, its s = J1_primary * v (assign, Multiply) and mark it non-zero; for every child body, the child's primary constraint gets s = J2_child * v (assign, Multiply) and is marked non-zero. Store the applied row itself as this body's response force: GetResponseForce(numResponses) = constraint->J1.SubVec6(row).
	// [RU] Исходный комментарий: «set right hand side for first constrained body» — задаём правую часть для первого ограниченного тела. Если constraint->body1 принадлежит этому дереву: вычисляем v = inverseWorldSpatialInertia * J1[row] (изменение скорости тела от единичного импульса); если у тела есть первичное ограничение, его s = J1_primary * v (присваивание, Multiply), помечаем ненулевым; для каждого дочернего тела первичное ограничение ребёнка получает s = J2_child * v (присваивание, Multiply) и помечается ненулевым. Сохраняем саму приложенную строку как силу отклика этого тела: GetResponseForce(numResponses) = constraint->J1.SubVec6(row).
	// set right hand side for first constrained body
	body = constraint->body1;
	if ( body->tree == this ) {
		body->InverseWorldSpatialInertiaMultiply( v, constraint->J1[row] );
		primaryConstraint = body->primaryConstraint;
		if ( primaryConstraint ) {
			primaryConstraint->J1.Multiply( primaryConstraint->s, v );
			primaryConstraint->fl.isZero = false;
		}
		for ( i = 0; i < body->children.Num(); i++ ) {
			child = body->children[i]->primaryConstraint;
			child->J2.Multiply( child->s, v );
			child->fl.isZero = false;
		}
		body->GetResponseForce( body->numResponses ) = constraint->J1.SubVec6( row );
	}

	// [EN] Original comment: "set right hand side for second constrained body". The same construction for constraint->body2, but only if body2 exists and belongs to this tree. Here MultiplyAdd is used instead of Multiply so the contributions are ADDED to the s values already present (body1's subtree in the same tree may have written into the same constraints). The applied row J2[row] is stored as body2's response force. (If body2 is in a different tree, the caller invokes Response() separately for that tree.)
	// [RU] Исходный комментарий: «set right hand side for second constrained body» — задаём правую часть для второго ограниченного тела. Та же конструкция для constraint->body2, но только если body2 существует и принадлежит этому дереву. Здесь используется MultiplyAdd вместо Multiply, чтобы ДОБАВИТЬ вклады к уже имеющимся значениям s (поддерево body1 в том же дереве могло записать в те же ограничения). Приложенная строка J2[row] сохраняется как сила отклика body2. (Если body2 в другом дереве, вызывающий код отдельно вызывает Response() для того дерева.)
	// set right hand side for second constrained body
	body = constraint->body2;
	if ( body && body->tree == this ) {
		body->InverseWorldSpatialInertiaMultiply( v, constraint->J2[row] );
		primaryConstraint = body->primaryConstraint;
		if ( primaryConstraint ) {
			primaryConstraint->J1.MultiplyAdd( primaryConstraint->s, v );
			primaryConstraint->fl.isZero = false;
		}
		for ( i = 0; i < body->children.Num(); i++ ) {
			child = body->children[i]->primaryConstraint;
			child->J2.MultiplyAdd( child->s, v );
			child->fl.isZero = false;
		}
		body->GetResponseForce( body->numResponses ) = constraint->J2.SubVec6( row );
	}


	// [EN] Original comment: "solve for primary constraints" — runs the tree solve with auxiliaryIndex so the propagated body/constraint vectors are resolved into primary constraint impulses lm (and pruned by symmetry when enabled).
	// [RU] Исходный комментарий: «solve for primary constraints» — запускаем решение дерева с auxiliaryIndex, чтобы разнесённые векторы тел/ограничений превратились в импульсы первичных ограничений lm (с отсечением по симметрии, если оно включено).
	// solve for primary constraints
	Solve( auxiliaryIndex );

	// [EN] Local useSymmetry again reads cvar af_useSymmetry; when enabled, bodies with maxAuxiliaryIndex < auxiliaryIndex are skipped while storing response forces (their response entries for this row are zero because the row cannot touch them, and the response matrix is symmetric).
	// [RU] Локальная переменная useSymmetry снова читает cvar af_useSymmetry; при включении тела с maxAuxiliaryIndex < auxiliaryIndex пропускаются при сохранении сил отклика (их отклик на эту строку нулевой, так как строка их не затрагивает, а матрица откликов симметрична).
	bool useSymmetry = af_useSymmetry.GetBool();

	// [EN] Original comment: "store body forces in response to the constraint force" — the loop below fills one response entry per affected body.
	// [RU] Исходный комментарий: «store body forces in response to the constraint force» — цикл ниже заполняет по одной записи отклика на каждое затронутое тело.
	// store body forces in response to the constraint force
	// [EN] Local idVecX force: a lightweight view over the raw response buffer, SetData(6, body->response + body->numResponses * 8). Each response entry occupies 8 floats (6 used components + padding) so entries stay aligned; writing into force writes directly into this body's current response slot.
	// [RU] Локальная переменная idVecX force — легкое представление (view) сырого буфера откликов: SetData(6, body->response + body->numResponses * 8). Каждая запись отклика занимает 8 float (6 используемых компонент + выравнивание), поэтому записи выровнены; запись в force пишет напрямую в текущий слот отклика этого тела.
	idVecX force;
	for ( i = 0; i < sortedBodies.Num(); i++ ) {
		body = sortedBodies[i];

	// [EN] Symmetry skip (af_useSymmetry): if this body is not touched by auxiliary rows with index >= auxiliaryIndex, its pre-zeroed response slot is left as zero and no responseIndex entry is recorded (so AuxiliaryForces will treat its contribution to this column as zero).
	// [RU] Пропуск по симметрии (af_useSymmetry): если тело не затрагивается вспомогательными строками с индексом >= auxiliaryIndex, его заранее обнулённый слот отклика остаётся нулевым, а запись в responseIndex не добавляется (таким образом AuxiliaryForces считает его вклад в этот столбец нулевым).
		if ( useSymmetry && body->maxAuxiliaryIndex < auxiliaryIndex ) {
			continue;
		}

		force.SetData( 6, body->response + body->numResponses * 8 );

	// [EN] Original comment: "add forces of all primary constraints acting on this body". A body is acted on by its own primary constraint (it is body1 there, so add J1^T * lm via TransposeMultiplyAdd) and by the primary constraints of each child (the body is body2 there, so add J2^T * lm for each child). Finally record the column index: responseIndex[numResponses++] = auxiliaryIndex.
	// [RU] Исходный комментарий: «add forces of all primary constraints acting on this body» — складываем силы всех первичных ограничений, действующих на тело. На тело действует его собственное первичное ограничение (там оно body1, поэтому добавляем J1^T * lm через TransposeMultiplyAdd) и первичные ограничения каждого ребёнка (там тело — body2, поэтому добавляем J2^T * lm для каждого ребёнка). В завершение записываем индекс столбца: responseIndex[numResponses++] = auxiliaryIndex.
		// add forces of all primary constraints acting on this body
		primaryConstraint = body->primaryConstraint;
		if ( primaryConstraint ) {
			primaryConstraint->J1.TransposeMultiplyAdd( force, primaryConstraint->lm );
		}
		for ( j = 0; j < body->children.Num(); j++ ) {
			child = body->children[j]->primaryConstraint;
			child->J2.TransposeMultiplyAdd( force, child->lm );
		}

		body->responseIndex[body->numResponses++] = auxiliaryIndex;
	}
}

/*
================
idAFTree::CalculateForces

  calculate forces on the bodies in the tree
================
*/
/*
====================
[EN] idAFTree::CalculateForces: computes the forces on the bodies in the tree for one simulation step (original doc: "calculate forces on the bodies in the tree"). For each body totalForce = current externalForce + auxForce (force and torque). If the tree has a single body it returns immediately (no primary constraints to solve). Otherwise invStep = 1/timeStep, and for each body the acceleration is initialised as inverseWorldSpatialInertia * totalForce plus spatialVelocity * invStep in the linear part; each primary constraint gets its right-hand side s = J1 * acc1 + J2 * acc2 + invStep * (c1 + c2) (original comment: "b = ( J * acc + c )"). Then Solve() computes the joint impulses lm, and finally each body's totalForce is augmented with the impulses of its own primary constraint (J1^T * lm) and of its children's primary constraints (J2^T * lm). Called from idPhysics_AF::PrimaryForces each step.
[RU] idAFTree::CalculateForces: вычисляет силы на телах дерева на один шаг симуляции (исходная документация: «calculate forces on the bodies in the tree»). Для каждого тела totalForce = текущая externalForce + auxForce (сила и момент). Если в дереве одно тело, функция сразу выходит (первичных ограничений нет). Иначе invStep = 1/timeStep, и для каждого тела ускорение инициализируется как inverseWorldSpatialInertia * totalForce плюс spatialVelocity * invStep в линейной части; каждое первичное ограничение получает правую часть s = J1 * acc1 + J2 * acc2 + invStep * (c1 + c2) (исходный комментарий: «b = ( J * acc + c )»). Затем Solve() вычисляет импульсы суставов lm, и в конце totalForce каждого тела дополняется импульсами его собственного первичного ограничения (J1^T * lm) и первичных ограничений его детей (J2^T * lm). Вызывается из idPhysics_AF::PrimaryForces каждый шаг.
@param timeStep [EN] simulation time step in seconds (must be > 0; invStep = 1/timeStep is used) [RU] шаг времени симуляции в секундах (должен быть > 0; используется invStep = 1/timeStep)
====================
*/
void idAFTree::CalculateForces( float timeStep ) const {
	// [EN] Locals of CalculateForces(): i = index over sortedBodies; j = index over body->children; invStep = 1/timeStep (1/seconds); body = current body; child = primary constraint of a child body; c = alias for the current body's primary constraint used while computing its right-hand side; primaryConstraint = current body's primary constraint.
	// [RU] Локальные переменные CalculateForces(): i — индекс по sortedBodies; j — индекс по body->children; invStep = 1/timeStep (1/сек); body — текущее тело; child — первичное ограничение дочернего тела; c — псевдоним первичного ограничения текущего тела при вычислении правой части; primaryConstraint — первичное ограничение текущего тела.
	int i, j;
	float invStep;
	idAFBody *body;
	idAFConstraint *child, *c, *primaryConstraint;

	// [EN] Original comment: "forces on bodies" — the solver's starting force/torque for each body is the sum of external forces (applied by forces/collisions during this step) and auxiliaryConstraint forces accumulated in auxForce. Only the 6-component SubVec6(0) is set.
	// [RU] Исходный комментарий: «forces on bodies» — стартовая сила/момент решателя для каждого тела равна сумме внешних сил (приложенных силами/столкновениями за этот шаг) и сил вспомогательных ограничений, накопленных в auxForce. Задаётся только 6-компонентный SubVec6(0).
	// forces on bodies
	for ( i = 0; i < sortedBodies.Num(); i++ ) {
		body = sortedBodies[i];

		body->totalForce.SubVec6(0) = body->current->externalForce + body->auxForce.SubVec6(0);
	}

	// [EN] Original comment: "if a single body don't waste time because there aren't any primary constraints" — with one body totalForce is already final after adding externalForce and auxForce, so there is nothing to solve and the function returns.
	// [RU] Исходный комментарий: «if a single body don't waste time because there aren't any primary constraints» — для одного тела totalForce уже окончательна после сложения externalForce и auxForce, решать нечего, и функция выходит.
	// if a single body don't waste time because there aren't any primary constraints
	if ( sortedBodies.Num() == 1 ) {
		return;
	}

	invStep = 1.0f / timeStep;

	// [EN] Original comment: "initialize right hand side" — for every body: acceleration = inverseWorldSpatialInertia * totalForce (Newton-Euler: a = M^-1 f), then the linear part gets + spatialVelocity * invStep (implicit velocity term v/h, which makes the step stable and lets constraint impulses change velocity over the step); for the body's primary constraint s = J1 * body1->acc + J2 * body2->acc + invStep * (c1 + c2), marked non-zero; the body's own s is zeroed and fl.isZero set true.
	// [RU] Исходный комментарий: «initialize right hand side» — инициализируем правую часть: для каждого тела acceleration = inverseWorldSpatialInertia * totalForce (Ньютон-Эйлер: a = M^-1 f), затем линейная часть получает + spatialVelocity * invStep (неявный член скорости v/h, повышающий устойчивость шага и позволяющий импульсам ограничений менять скорость за шаг); для первичного ограничения тела s = J1 * body1->acc + J2 * body2->acc + invStep * (c1 + c2), помечается ненулевым; собственный s тела обнуляется, fl.isZero ставится в true.
	// initialize right hand side
	for ( i = 0; i < sortedBodies.Num(); i++ ) {
		body = sortedBodies[i];

		body->InverseWorldSpatialInertiaMultiply( body->acceleration, body->totalForce.ToFloatPtr() );
		body->acceleration.SubVec6(0) += body->current->spatialVelocity * invStep;
		primaryConstraint = body->primaryConstraint;
		if ( primaryConstraint ) {
	// [EN] Original comment: "b = ( J * acc + c )" — the right-hand side of the primary constraint equation: J1 times body1 acceleration plus J2 times body2 acceleration plus invStep times the constraint's position-error terms c1 + c2.
	// [RU] Исходный комментарий: «b = ( J * acc + c )» — правая часть уравнения первичного ограничения: J1 на ускорение body1 плюс J2 на ускорение body2 плюс invStep на позиционные члены ограничения c1 + c2.
			// b = ( J * acc + c )
			c = primaryConstraint;
			c->s = c->J1 * c->body1->acceleration + c->J2 * c->body2->acceleration + invStep * ( c->c1 + c->c2 );
			c->fl.isZero = false;
		}
		body->s.Zero();
		body->fl.isZero = true;
	}

	// [EN] Original comment: "solve for primary constraints" — runs Solve() with the default auxiliaryIndex 0; it resolves constraint impulses lm from the right-hand sides prepared above.
	// [RU] Исходный комментарий: «solve for primary constraints» — запускаем Solve() с auxiliaryIndex по умолчанию 0; он вычисляет импульсы ограничений lm по подготовленным выше правым частям.
	// solve for primary constraints
	Solve();

	// [EN] Original comment: "calculate forces on bodies after applying primary constraints" — second loop adds the joint impulses to every body's totalForce.
	// [RU] Исходный комментарий: «calculate forces on bodies after applying primary constraints» — второй цикл добавляет импульсы суставов в totalForce каждого тела.
	// calculate forces on bodies after applying primary constraints
	for ( i = 0; i < sortedBodies.Num(); i++ ) {
		body = sortedBodies[i];

	// [EN] Original comment: "add forces of all primary constraints acting on this body" — own primary constraint contributes J1^T * lm (body is body1), each child's primary constraint contributes J2^T * lm (body is body2), both added with TransposeMultiplyAdd.
	// [RU] Исходный комментарий: «add forces of all primary constraints acting on this body» — собственное первичное ограничение даёт J1^T * lm (тело — body1), первичное ограничение каждого ребёнка даёт J2^T * lm (тело — body2), оба добавляются через TransposeMultiplyAdd.
		// add forces of all primary constraints acting on this body
		primaryConstraint = body->primaryConstraint;
		if ( primaryConstraint ) {
			primaryConstraint->J1.TransposeMultiplyAdd( body->totalForce, primaryConstraint->lm );
		}
		for ( j = 0; j < body->children.Num(); j++ ) {
			child = body->children[j]->primaryConstraint;
			child->J2.TransposeMultiplyAdd( body->totalForce, child->lm );
		}
	}
}

/*
================
idAFTree::SetMaxSubTreeAuxiliaryIndex
================
*/
/*
====================
[EN] idAFTree::SetMaxSubTreeAuxiliaryIndex: for every body in the tree computes maxSubTreeAuxiliaryIndex = the largest maxAuxiliaryIndex among the body itself and all of its descendants. Walks sortedBodies in reverse (leaves before parents) so children are already final when a parent takes the maximum. Called by idPhysics_AF::AuxiliaryForces() only when af_useSymmetry is enabled; Solve()/Response() use the value to skip subtrees that cannot affect an auxiliary constraint row. Note: it uses each body's maxAuxiliaryIndex computed by AuxiliaryForces() beforehand.
[RU] idAFTree::SetMaxSubTreeAuxiliaryIndex: для каждого тела дерева вычисляет maxSubTreeAuxiliaryIndex — наибольший maxAuxiliaryIndex среди самого тела и всех его потомков. Обходит sortedBodies в обратном порядке (листья раньше родителей), поэтому к моменту обработки родителя значения детей уже окончательны. Вызывается из idPhysics_AF::AuxiliaryForces() только при включённом af_useSymmetry; Solve()/Response() используют это значение, чтобы пропускать поддеревья, не влияющие на строку вспомогательного ограничения. Замечание: опирается на maxAuxiliaryIndex каждого тела, вычисленный ранее в AuxiliaryForces().
====================
*/
void idAFTree::SetMaxSubTreeAuxiliaryIndex( void ) {
	// [EN] Locals of SetMaxSubTreeAuxiliaryIndex(): i = reverse index over sortedBodies; j = index over body->children; body = current body; child = current child body.
	// [RU] Локальные переменные SetMaxSubTreeAuxiliaryIndex(): i — обратный индекс по sortedBodies; j — индекс по body->children; body — текущее тело; child — текущее дочернее тело.
	int i, j;
	idAFBody *body, *child;

	// [EN] Original comment: "from the leaves up towards the root" — reverse order ensures each child's maxSubTreeAuxiliaryIndex is already computed; the body's own maxAuxiliaryIndex initialises the maximum and then every child's subtree maximum can raise it.
	// [RU] Исходный комментарий: «from the leaves up towards the root» — обратный порядок гарантирует, что maxSubTreeAuxiliaryIndex ребёнка уже вычислен; собственный maxAuxiliaryIndex тела задаёт начальный максимум, а максимум поддерева каждого ребёнка может его увеличить.
	// from the leaves up towards the root
	for ( i = sortedBodies.Num() - 1; i >= 0; i-- ) {
		body = sortedBodies[i];

		body->maxSubTreeAuxiliaryIndex = body->maxAuxiliaryIndex;
		for ( j = 0; j < body->children.Num(); j++ ) {
			child = body->children[j];
			if ( child->maxSubTreeAuxiliaryIndex > body->maxSubTreeAuxiliaryIndex ) {
				body->maxSubTreeAuxiliaryIndex = child->maxSubTreeAuxiliaryIndex;
			}
		}
	}
}

/*
================
idAFTree::SortBodies_r
================
*/
/*
====================
[EN] idAFTree::SortBodies_r: recursive helper for SortBodies(). First appends all direct children of "body" to sortedList, then recurses into each child. Because children are appended before descending, the traversal is breadth-first-like (level order): every parent is placed before all of its children, which is exactly what Factor()/Solve()/CalculateForces() rely on. The assumption is that parent/children links already describe the tree and sortedList already contains the root.
[RU] idAFTree::SortBodies_r: рекурсивный вспомогательный метод для SortBodies(). Сначала добавляет всех прямых детей "body" в sortedList, затем рекурсивно обходит каждого ребёнка. Поскольку дети добавляются до рекурсивного спуска, обход похож на поиск в ширину (по уровням): каждый родитель оказывается раньше всех своих детей, что и требуется для Factor()/Solve()/CalculateForces(). Предполагается, что связи parent/children уже описывают дерево, а sortedList уже содержит корень.
@param sortedList [EN] list being rebuilt; the root is already in it, children are appended in place [RU] список, который перестраивается; корень в нём уже есть, дети дописываются в конец
@param body [EN] parent body whose children/subtree are appended in this call [RU] родительское тело, чьи дети/поддерево добавляются в этом вызове
====================
*/
void idAFTree::SortBodies_r( idList<idAFBody*>&sortedList, idAFBody *body ) {
	// [EN] Local i = loop index over body->children; used twice (first to append direct children, then to recurse into each of them).
	// [RU] Локальная переменная i — индекс цикла по body->children; используется дважды (сначала для добавления прямых детей, затем для рекурсивного обхода каждого из них).
	int i;

	for ( i = 0; i < body->children.Num(); i++ ) {
		sortedList.Append( body->children[i] );
	}
	for ( i = 0; i < body->children.Num(); i++ ) {
		SortBodies_r( sortedList, body->children[i] );
	}
}

/*
================
idAFTree::SortBodies

  sort body list to make sure parents come first
================
*/
/*
====================
[EN] idAFTree::SortBodies: rebuilds sortedBodies so that parents always come before children (original doc: "sort body list to make sure parents come first"). Expects sortedBodies to currently contain all bodies of the tree in any order. Finds the body with parent == NULL (the root); if none is found it raises a fatal gameLocal.Error("Articulated figure tree has no root."). Then clears the list, appends the root and calls SortBodies_r() to append the rest in parent-before-child order. Note: if several bodies have parent == NULL (malformed forest), only the first root found and its descendants remain in the list.
[RU] idAFTree::SortBodies: перестраивает sortedBodies так, чтобы родители всегда шли раньше детей (исходная документация: «sort body list to make sure parents come first»). Ожидает, что sortedBodies сейчас содержит все тела дерева в произвольном порядке. Находит тело с parent == NULL (корень); если такого нет — фатальная ошибка gameLocal.Error("Articulated figure tree has no root."). Затем очищает список, добавляет корень и вызывает SortBodies_r() для добавления остальных в порядке «родитель раньше ребёнка». Замечание: если несколько тел имеют parent == NULL (некорректный лес), в списке останутся только первый найденный корень и его потомки.
====================
*/
void idAFTree::SortBodies( void ) {
	// [EN] Locals of SortBodies(): i = search index used to find the root (body with no parent); body = the root body once found.
	// [RU] Локальные переменные SortBodies(): i — индекс поиска корня (тело без родителя); body — найденное корневое тело.
	int i;
	idAFBody *body;

	// [EN] Original comment: "find the root" — scans sortedBodies for the first element whose parent is NULL. If the loop runs past the end, no root exists and the original code aborts with gameLocal.Error (fatal, cannot continue without a root).
	// [RU] Исходный комментарий: «find the root» — ищем корень: сканируем sortedBodies до первого элемента с parent == NULL. Если цикл вышел за конец, корня нет, и оригинальный код прерывает работу через gameLocal.Error (фатально, без корня продолжать нельзя).
	// find the root
	for ( i = 0; i < sortedBodies.Num(); i++ ) {
		if ( !sortedBodies[i]->parent ) {
			break;
		}
	}

	// [EN] Error path: i >= sortedBodies.Num() means no body without a parent was found; gameLocal.Error() logs the message and aborts (in Doom 3 a fatal script/game error) rather than returning.
	// [RU] Ветка ошибки: i >= sortedBodies.Num() означает, что тело без родителя не найдено; gameLocal.Error() пишет сообщение и прерывает работу (в Doom 3 — фатальная ошибка игры/скрипта), а не возвращает управление.
	if ( i >= sortedBodies.Num() ) {
		gameLocal.Error( "Articulated figure tree has no root." );
	}

	body = sortedBodies[i];
	sortedBodies.Clear();
	sortedBodies.Append( body );
	SortBodies_r( sortedBodies, body );
}

/*
================
idAFTree::DebugDraw
================
*/
/*
====================
[EN] idAFTree::DebugDraw: draws the tree structure for physics debug visualization: for every body except the first entry (index 0, the root) draws a debug arrow from its parent's current world origin to its own current world origin, using the given RGBA color and thickness 1. Local variables: i = loop index over sortedBodies starting at 1 (skipping the root), body = current body whose arrow from its parent is drawn; the arrow is drawn with gameRenderWorld->DebugArrow( color, body->parent->current->worldOrigin, body->current->worldOrigin, 1 ). Relies on sortedBodies[0] being the root and every other body having a valid parent.
[RU] idAFTree::DebugDraw: рисует структуру дерева для отладочной визуализации физики: для каждого тела, кроме первого элемента (индекс 0, корень), рисует отладочную стрелку от текущего мирового начала координат родителя к своему текущему мировому началу, заданным цветом RGBA и толщиной 1. Локальные переменные: i — индекс цикла по sortedBodies, начиная с 1 (корень пропускается), body — текущее тело, для которого рисуется стрелка от родителя; стрелка рисуется вызовом gameRenderWorld->DebugArrow( color, body->parent->current->worldOrigin, body->current->worldOrigin, 1 ). Опирается на то, что sortedBodies[0] — корень, а у всех остальных тел есть корректный parent.
@param color [EN] RGBA color for the debug arrows [RU] цвет стрелок отладки в формате RGBA
====================
*/

void idAFTree::DebugDraw( const idVec4 &color ) const {
	// [EN] Locals of the tail of idAFTree::DebugDraw (its definition line 4838 is just above and belongs to the previous part): i is the loop index over sortedBodies; body is the current body whose link to its parent is drawn.
	// [RU] Локальные переменные хвоста idAFTree::DebugDraw (сама функция определена строкой 4838 выше и относится к предыдущей части): i — индекс в sortedBodies; body — текущее тело, связь которого с родителем рисуется.
	int i;
	idAFBody *body;

		// [EN] Draw one debug arrow from the parent body's origin to this body's origin (index 0 is the tree root, it has no parent, so the loop starts at 1). Debug geometry is visible only while debug drawing of the render world is enabled.
		// [RU] Рисуем отладочную стрелку от начала координат родительского тела к началу координат этого тела (индекс 0 — корень дерева, у него нет родителя, поэтому цикл начинается с 1). Отладочная геометрия видна только при включённой отладке рендер-мира.
	for ( i = 1; i < sortedBodies.Num(); i++ ) {
		body = sortedBodies[i];
		gameRenderWorld->DebugArrow( color, body->parent->current->worldOrigin, body->current->worldOrigin, 1 );
	}
}


/*
====================
[EN] Section banner: here begin the methods of idPhysics_AF. An articulated figure (AF) is a set of rigid bodies (idAFBody) connected by joints/constraints (idAFConstraint); idPhysics_AF integrates their motion, solves the constraints and handles collisions. It is used for ragdolls, animated monster bodies, articulated moveables and similar objects. The letters "M / E / r / E" inside the frame are the original decorative signature.
[RU] Заголовок секции: здесь начинаются методы idPhysics_AF. Сочленённая фигура (articulated figure, AF) — это набор твёрдых тел (idAFBody), соединённых шарнирами/ограничениями (idAFConstraint); idPhysics_AF интегрирует их движение, решает ограничения и обрабатывает столкновения. Применяется для рэгдоллов, анимированных тел монстров, сочленённых объектов и т.п. Буквы «M / E / r / E» в рамке — оригинальная декоративная подпись.
====================
*/
//===============================================================
//                                                        M
//  idPhysics_AF                                         MrE
//                                                        E
//===============================================================

/*
================
idPhysics_AF::EvaluateConstraints
================
*/
/*
====================
[EN] EvaluateConstraints: rebuilds the constraint equations for the current poses of the bodies and the given step. For every primary constraint (the constraint that links a body to its parent in the kinematic tree) and every auxiliary constraint it calls constraint->Evaluate(1/timeStep), which recalculates the Jacobians J1/J2, error terms c1/c2 and bounds. Contact constraints created this frame are registered as frame constraints, and each body that has a primary constraint gets body->J = primaryConstraint->J1 transposed for the tree solver.
     @param timeStep [EN] simulation step dt in seconds. Constraints work with invTimeStep = 1/dt because error terms are velocity-level (they are divided by dt).
                     [RU] шаг симуляции dt в секундах. Ограничения работают с invTimeStep = 1/dt, т.к. невязки заданы в скоростной форме (делятся на dt).
[RU] EvaluateConstraints: заново строит уравнения ограничений для текущих положений тел и заданного шага. Для каждого primary-ограничения (связывает тело с родителем в кинематическом дереве) и каждого auxiliary-ограничения вызывается constraint->Evaluate(1/timeStep), пересчитывающий якобианы J1/J2, невязки c1/c2 и границы. Контактные ограничения этого кадра регистрируются как frame-ограничения, а каждое тело с primary-ограничением получает body->J = транспонированный primaryConstraint->J1 для решателя дерева.
     Побочные эффекты: перезаписывает поля ограничений (J, J1, J2, c1, c2, lo, hi, e), добавляет контактные ограничения в frameConstraints (через AddFrameConstraint) и обновляет body->J.
====================
*/
void idPhysics_AF::EvaluateConstraints( float timeStep ) {
	// [EN] Locals: i is a loop index; invTimeStep is 1/timeStep (1/s, "inverse time step"); body is a temporary body pointer; c is a temporary constraint pointer.
	// [RU] Локальные переменные: i — индекс цикла; invTimeStep — 1/timeStep (1/с, «обратный шаг времени»); body — временный указатель на тело; c — временный указатель на ограничение.
	int i;
	float invTimeStep;
	idAFBody *body;
	idAFConstraint *c;

	// [EN] 1/dt: constraints are written in velocity form, so their equations are scaled by the inverse of the step length.
	// [RU] 1/dt: ограничения записаны в скоростной форме, поэтому их уравнения масштабируются на обратную длину шага.
	invTimeStep = 1.0f / timeStep;

	// [EN] Original comment: "setup the constraint equations for the current position and orientation of the bodies".
	// [RU] Перевод оригинального комментария: «строим уравнения ограничений для текущего положения и ориентации тел».
	// setup the constraint equations for the current position and orientation of the bodies
	for ( i = 0; i < primaryConstraints.Num(); i++ ) {
		c = primaryConstraints[i];
		c->Evaluate( invTimeStep );
		// [EN] For a primary (tree) constraint J (used by the tree solver) is just its J2 block, i.e. the parent-side block of the equation.
		// [RU] Для primary-ограничения (дерева) J (используется решателем дерева) — это просто его блок J2, т.е. блок уравнения со стороны родителя.
		c->J = c->J2;
	}
	// [EN] Auxiliary constraints are all constraints that are not primary: closed kinematic loops, joint limits, friction rows, etc. They are solved separately as an LCP in AuxiliaryForces().
	// [RU] Auxiliary-ограничения — все ограничения, не являющиеся primary: замкнутые кинематические петли, лимиты шарниров, строки трения и т.д. Они решаются отдельно как LCP в AuxiliaryForces().
	for ( i = 0; i < auxiliaryConstraints.Num(); i++ ) {
		auxiliaryConstraints[i]->Evaluate( invTimeStep );
	}

	// [EN] Original comment: "add contact constraints to the list with frame constraints".
	// [RU] Перевод оригинального комментария: «добавляем контактные ограничения в список frame-ограничений».
	// add contact constraints to the list with frame constraints
	// [EN] Contact constraints were (re)initialised by SetupContactConstraints(); as frame constraints they live only for this frame and are appended to auxiliaryConstraints by AddFrameConstraints() a bit later in Evaluate().
	// [RU] Контактные ограничения были (пере)инициализированы в SetupContactConstraints(); как frame-ограничения они живут только один кадр и позже в Evaluate() добавляются в auxiliaryConstraints функцией AddFrameConstraints().
	for ( i = 0; i < contactConstraints.Num(); i++ ) {
		AddFrameConstraint( contactConstraints[i] );
	}

	// [EN] Original comment: "setup body primary constraint matrix".
	// [RU] Перевод оригинального комментария: «настраиваем матрицу primary-ограничения тела».
	// setup body primary constraint matrix
	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

		// [EN] body->J becomes the transposed Jacobian J1 of the body's primary constraint ((6 * rows) matrix); idAFTree::Factor()/Solve() use it to propagate forces/motion between parent and child bodies.
		// [RU] body->J становится транспонированным якобианом J1 primary-ограничения тела (матрица 6 x rows); idAFTree::Factor()/Solve() используют её для передачи сил/движения между родительским и дочерним телами.
		if ( body->primaryConstraint ) {
			body->J = body->primaryConstraint->J1.Transpose();
		}
	}
}

/*
================
idPhysics_AF::EvaluateBodies
================
*/
/*
====================
[EN] EvaluateBodies: refreshes the derived inertial quantities of every body for its current pose and clears the accumulated auxiliary force. For each body it computes the 6x6 spatial inertia matrix "I" in world space and its inverse "inverseWorldSpatialInertia" (the latter is what InverseWorldSpatialInertiaMultiply() multiplies vectors by to convert a wrench/impulse into an acceleration/velocity change).
     When the center of mass coincides with the body origin (within CENTER_OF_MASS_EPSILON) the spatial inertia is block-diagonal (sparse): linear part mass * identity, angular part axis * inertiaTensor * axis^T. Otherwise the off-diagonal coupling massMoment = mass * SkewSymmetric(centerOfMass) is inserted and the full 6x6 inverse is computed with InverseFast().
     Called at the start of EvaluateContacts() with current.lastTimeStep.
     @param timeStep [EN] current step length in seconds. Note: this parameter is not actually read in the original function body (only bodies are touched).
                     [RU] текущая длина шага в секундах. Примечание: в оригинальном теле функции параметр фактически не используется.
[RU] EvaluateBodies: обновляет производные инерционные величины каждого тела для его текущей позы и обнуляет накопленную вспомогательную силу. Для каждого тела считаются пространственная матрица инерции 6x6 "I" в мировых координатах и обратная к ней "inverseWorldSpatialInertia" (именно на неё умножает вектор InverseWorldSpatialInertiaMultiply(), превращая силу/импульс в ускорение/изменение скорости).
     Если центр масс совпадает с началом координат тела (в пределах CENTER_OF_MASS_EPSILON), пространственная инерция блочно-диагональна (разреженная): линейная часть mass * identity, угловая axis * inertiaTensor * axis^T. Иначе добавляется недиагональная связь massMoment = mass * SkewSymmetric(centerOfMass) и полная обратная матрица 6x6 считается через InverseFast().
     Вызывается в начале EvaluateContacts() с current.lastTimeStep.
     Побочные эффекты: перезаписывает body->I, body->inverseWorldSpatialInertia, body->fl.spatialInertiaSparse и обнуляет body->auxForce.
     Странность оригинала: неразреженная ветка считает полную обратную матрицу, но idAFBody::InverseWorldSpatialInertiaMultiply() (в этом же файле выше) реализует только разреженный случай и при sparse == false лишь печатает предупреждение "spatial inertia is not sparse", ничего не записывая в результат. То есть тела с центром масс вне начала координат в оригинале фактически не поддерживаются решателем.
====================
*/
void idPhysics_AF::EvaluateBodies( float timeStep ) {
	// [EN] Locals: i is the body loop index; body is the current body; axis is the transposed world axis of the body (inverse rotation used to bring the local inertia tensor into world space).
	// [RU] Локальные переменные: i — индекс цикла по телам; body — текущее тело; axis — транспонированная мировая ось тела (обратный поворот, переводящий локальный тензор инерции в мировые координаты).
	int i;
	idAFBody *body;
	idMat3 axis;

	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

		// [EN] Original comment: "we transpose the axis before using it because idMat3 is column-major".
		// [RU] Перевод оригинального комментария: «мы транспонируем ось перед использованием, потому что idMat3 хранится по столбцам».
		// we transpose the axis before using it because idMat3 is column-major
		axis = body->current->worldAxis.Transpose();

		// [EN] Original comment: "if the center of mass is at the body point of reference".
		// [RU] Перевод оригинального комментария: «если центр масс находится в начале координат тела».
		// if the center of mass is at the body point of reference
		if ( body->centerOfMass.Compare( vec3_origin, CENTER_OF_MASS_EPSILON ) ) {

			// [EN] Original comment: "spatial inertia in world space". 6x6 block matrix: [m*I3, 0; 0, axis * inertiaTensor * axis^T].
			// [RU] Перевод оригинального комментария: «пространственная инерция в мировых координатах». Блочная матрица 6x6: [m*I3, 0; 0, axis * inertiaTensor * axis^T].
			// spatial inertia in world space
			body->I.Set( body->mass * mat3_identity, mat3_zero,
							mat3_zero, axis * body->inertiaTensor * axis.Transpose() );

			// [EN] Original comment: "inverse spatial inertia in world space". With a zero center of mass the inverse is again block-diagonal: [invMass*I3, 0; 0, axis * inverseInertiaTensor * axis^T].
			// [RU] Перевод оригинального комментария: «обратная пространственная инерция в мировых координатах». При нулевом центре масс обратная матрица снова блочно-диагональная: [invMass*I3, 0; 0, axis * inverseInertiaTensor * axis^T].
			// inverse spatial inertia in world space
			body->inverseWorldSpatialInertia.Set( body->invMass * mat3_identity, mat3_zero,
											mat3_zero, axis * body->inverseInertiaTensor * axis.Transpose() );

			// [EN] Mark the spatial inertia as sparse (block-diagonal) so InverseWorldSpatialInertiaMultiply() can use the fast 6-line formula instead of a full 6x6 multiply.
			// [RU] Помечаем пространственную инерцию как разреженную (блочно-диагональную), чтобы InverseWorldSpatialInertiaMultiply() использовала быструю формулу из 6 строк вместо полного умножения 6x6.
			body->fl.spatialInertiaSparse = true;
		}
		// [EN] Center of mass is offset from the body origin: the spatial inertia gets off-diagonal blocks coupling linear and angular motion.
		// [RU] Центр масс смещён от начала координат тела: у пространственной инерции появляются недиагональные блоки, связывающие линейное и угловое движение.
		else {
			// [EN] massMoment = mass * [centerOfMass]_x (skew-symmetric cross-product matrix of the center of mass), the off-diagonal 3x3 block of the spatial inertia.
			// [RU] massMoment = mass * [centerOfMass]_x (кососимметрическая матрица векторного произведения на центр масс) — недиагональный блок 3x3 пространственной инерции.
			idMat3 massMoment = body->mass * SkewSymmetric( body->centerOfMass );

			// [EN] Original comment: "spatial inertia in world space". Full 6x6 matrix [m*I3, massMoment; massMoment^T, axis * inertiaTensor * axis^T].
			// [RU] Перевод оригинального комментария: «пространственная инерция в мировых координатах». Полная матрица 6x6 [m*I3, massMoment; massMoment^T, axis * inertiaTensor * axis^T].
			// spatial inertia in world space
			body->I.Set( body->mass * mat3_identity, massMoment,
								massMoment.Transpose(), axis * body->inertiaTensor * axis.Transpose() );

			// [EN] Original comment: "inverse spatial inertia in world space". Numerically inverted as a full 6x6 matrix (InverseFast).
			// [RU] Перевод оригинального комментария: «обратная пространственная инерция в мировых координатах». Численно обращается как полная матрица 6x6 (InverseFast).
			// inverse spatial inertia in world space
			body->inverseWorldSpatialInertia = body->I.InverseFast();

			// [EN] Not sparse: see the note above that the inverse multiply helper only implements the sparse case in the original code.
			// [RU] Не разреженная: см. примечание выше — помощник умножения на обратную матрицу в оригинале реализует только разреженный случай.
			body->fl.spatialInertiaSparse = false;
		}

		// [EN] Original comment: "initialize auxiliary constraint force to zero". auxForce accumulates J^T * lambda from auxiliary constraints in AuxiliaryForces().
		// [RU] Перевод оригинального комментария: «обнуляем вспомогательную силу ограничений». auxForce накапливает J^T * lambda от auxiliary-ограничений в AuxiliaryForces().
		// initialize auxiliary constraint force to zero
		body->auxForce.Zero();
	}
}

/*
================
idPhysics_AF::AddFrameConstraints
================
*/
/*
====================
[EN] AddFrameConstraints: appends every temporary "frame constraint" (constraints that only live for one frame: contact constraints and LCP friction constraints created during EvaluateConstraints()/ApplyFriction()) to the end of auxiliaryConstraints so that AuxiliaryForces() solves them together with the persistent auxiliary constraints. Must be paired with RemoveFrameConstraints() later in the same frame, which truncates exactly these appended entries.
     No parameters. Side effect: auxiliaryConstraints grows; entries keep the order of frameConstraints.
[RU] AddFrameConstraints: добавляет все временные «покадровые» ограничения (frame constraints — контактные ограничения и LCP-ограничения трения, созданные в EvaluateConstraints()/ApplyFriction()) в конец auxiliaryConstraints, чтобы AuxiliaryForces() решила их вместе с постоянными auxiliary-ограничениями. Должна быть парно дополнена RemoveFrameConstraints() позже в том же кадре, которая отрезает ровно эти добавленные элементы.
     Параметров нет. Побочный эффект: auxiliaryConstraints удлиняется; порядок элементов совпадает с порядком frameConstraints.
====================
*/
void idPhysics_AF::AddFrameConstraints( void ) {
	// [EN] Local: i is the loop index over frameConstraints.
	// [RU] Локальная переменная: i — индекс цикла по frameConstraints.
	int i;

	// [EN] Original comment: "add frame constraints to auxiliary constraints".
	// [RU] Перевод оригинального комментария: «добавляем frame-ограничения к auxiliary-ограничениям».
	// add frame constraints to auxiliary constraints
	for ( i = 0; i < frameConstraints.Num(); i++ ) {
		// [EN] Append at the end, so RemoveFrameConstraints() can later drop them by simply reducing the list size.
		// [RU] Добавляем в конец, чтобы RemoveFrameConstraints() могла позже убрать их простым уменьшением размера списка.
		auxiliaryConstraints.Append( frameConstraints[i] );
	}
}

/*
================
idPhysics_AF::RemoveFrameConstraints
================
*/
/*
====================
[EN] RemoveFrameConstraints: undoes AddFrameConstraints(): truncates auxiliaryConstraints back to (Num - frameConstraints.Num()) entries and empties frameConstraints. SetNum(..., false) only changes the count and keeps the allocated memory for reuse (no shrink/free).
     No parameters. Assumes the frame constraints are still the last entries of auxiliaryConstraints and that frameConstraints.Num() <= auxiliaryConstraints.Num() (guaranteed by the Evaluate() call order; there is no explicit guard in the original code).
[RU] RemoveFrameConstraints: отменяет AddFrameConstraints(): обрезает auxiliaryConstraints до (Num - frameConstraints.Num()) элементов и очищает frameConstraints. SetNum(..., false) меняет только счётчик и сохраняет выделенную память для повторного использования (без освобождения).
     Параметров нет. Предполагается, что frame-ограничения всё ещё являются последними элементами auxiliaryConstraints и что frameConstraints.Num() <= auxiliaryConstraints.Num() (гарантируется порядком вызовов в Evaluate(); явной проверки в оригинале нет).
====================
*/
void idPhysics_AF::RemoveFrameConstraints( void ) {
	// [EN] Original comment: "remove all the frame constraints from the auxiliary constraints".
	// [RU] Перевод оригинального комментария: «удаляем все frame-ограничения из auxiliary-ограничений».
	// remove all the frame constraints from the auxiliary constraints
	// [EN] Cut the tail: resize (not free) the list to the number of persistent constraints; caveat: if the list were shorter, the signed subtraction would become negative — not guarded in the original code.
	// [RU] Отрезаем хвост: размер списка (без освобождения памяти) уменьшается до числа постоянных ограничений; оговорка: если бы список был короче, знаковая разность стала бы отрицательной — в оригинале это не проверяется.
	auxiliaryConstraints.SetNum( auxiliaryConstraints.Num() - frameConstraints.Num(), false );
	// [EN] Empty the frame list as well (capacity is kept).
	// [RU] Очищаем и список frame-ограничений (ёмкость сохраняется).
	frameConstraints.SetNum( 0, false );
}

/*
================
idPhysics_AF::ApplyFriction
================
*/
/*
====================
[EN] ApplyFriction: once per frame, updates the two "friction dent" envelopes (joint and contact) from the current game time and then asks every primary, auxiliary and frame constraint to apply (or add) its friction for this step via constraint->ApplyFriction(1/timeStep).
     A "dent" is a temporary dip of the friction scale configured from script by SetJointFrictionDent()/SetContactFrictionDent(): the scale falls linearly from 1.0 at DentStart to Dent at the middle of the window and rises back to 1.0 at DentEnd. Outside the window the dent scale is set to 0.0, which GetJointFrictionScale()/GetContactFrictionScale() interpret as "no dent active" and fall back to the configured scale / cvar / 1.0.
     Each constraint's ApplyFriction() either directly changes body velocities (impulse-based friction cvars) or adds a friction constraint to the frame constraints list (LCP friction rows).
     @param timeStep [EN] step length in seconds; only used to compute invTimeStep = 1/timeStep passed to the constraints.
                     [RU] длина шага в секундах; используется только для вычисления invTimeStep = 1/timeStep, передаваемого ограничениям.
     @param endTimeMSec [EN] current game time in milliseconds; converted with MS2SEC() and compared with dent start/end times stored in seconds.
                        [RU] текущее игровое время в миллисекундах; переводится через MS2SEC() и сравнивается с началом/концом «вмятин», хранимыми в секундах.
     Side effects / quirks: if cvar af_skipFriction is set (default 0) the function returns immediately, applying no friction and leaving jointFrictionDentScale/contactFrictionDentScale with stale values from the previous frame. The last loop iterates over frameConstraints while the called ApplyFriction() methods may append new friction constraints to that same list; this is safe only because those new friction constraints have a no-op ApplyFriction().
[RU] ApplyFriction: раз в кадр обновляет две огибающие «вмятины» трения (для шарниров и для контактов) по текущему игровому времени, а затем просит каждое primary-, auxiliary- и frame-ограничение применить (или добавить) своё трение на этот шаг через constraint->ApplyFriction(1/timeStep).
     «Вмятина» (dent) — временный провал масштаба трения, задаваемый из скрипта через SetJointFrictionDent()/SetContactFrictionDent(): масштаб линейно падает с 1.0 в DentStart до Dent в середине окна и возвращается к 1.0 в DentEnd. Вне окна dent-масштаб равен 0.0, что GetJointFrictionScale()/GetContactFrictionScale() трактуют как «вмятина не активна» и откатываются к заданному масштабу / cvar / 1.0.
     ApplyFriction() каждого ограничения либо напрямую меняет скорости тел (импульсные cvar-режимы трения), либо добавляет ограничение трения в список frame-ограничений (строки LCP для трения).
     Побочные эффекты/странности: если включён cvar af_skipFriction (по умолчанию 0), функция сразу выходит — трение не применяется, а dent-масштабы остаются устаревшими (от предыдущего кадра). Последний цикл идёт по frameConstraints, пока вызываемые ApplyFriction() могут дописывать в этот же список новые ограничения трения; это безопасно только потому, что у новых ограничений трения ApplyFriction() пустая.
====================
*/
void idPhysics_AF::ApplyFriction( float timeStep, float endTimeMSec ) {
	// [EN] Locals: i is a loop index reused by the three loops; invTimeStep = 1/timeStep (1/s).
	// [RU] Локальные переменные: i — индекс цикла, переиспользуемый тремя циклами; invTimeStep = 1/timeStep (1/с).
	int i;
	float invTimeStep;

	// [EN] Cvar af_skipFriction (default 0, "skip friction"): global debug/mod switch to disable all friction. Early return also means the dent scales below are NOT updated this frame (they keep old values until the cvar is turned off again).
	// [RU] Cvar af_skipFriction (по умолчанию 0, "skip friction"): глобальный отладочный переключатель, отключающий всё трение. Ранний выход означает также, что dent-масштабы ниже в этом кадре НЕ обновляются (остаются старыми до выключения cvar).
	if ( af_skipFriction.GetBool() ) {
		return;
	}

	// [EN] Joint friction dent: active while the current time is strictly inside (jointFrictionDentStart, jointFrictionDentEnd), times in seconds (members) vs endTimeMSec converted with MS2SEC().
	// [RU] «Вмятина» трения шарниров: активна, пока текущее время строго внутри (jointFrictionDentStart, jointFrictionDentEnd); времена в секундах (члены класса) против endTimeMSec, переведённого через MS2SEC().
	if ( jointFrictionDentStart < MS2SEC( endTimeMSec ) && jointFrictionDentEnd > MS2SEC( endTimeMSec ) ) {
		// [EN] Local: halfTime is half the duration of the dent window; the first half ramps down from 1.0 to dent, the second half ramps back up. If DentStart == DentEnd the window test above is false and halfTime is never used as a divisor.
		// [RU] Локальная переменная: halfTime — половина длительности окна «вмятины»; первая половина спускает масштаб с 1.0 до dent, вторая поднимает обратно. При DentStart == DentEnd условие выше ложно, и halfTime не используется как делитель.
		float halfTime = ( jointFrictionDentEnd - jointFrictionDentStart ) * 0.5f;
		// [EN] First half of the window (start .. midpoint): linear interpolation 1.0 -> jointFrictionDent.
		// [RU] Первая половина окна (начало .. середина): линейная интерполяция 1.0 -> jointFrictionDent.
		if ( jointFrictionDentStart + halfTime > MS2SEC( endTimeMSec ) ) {
			jointFrictionDentScale = 1.0f - ( 1.0f - jointFrictionDent ) * ( MS2SEC( endTimeMSec ) - jointFrictionDentStart ) / halfTime;
		// [EN] Second half of the window (midpoint .. end): linear interpolation jointFrictionDent -> 1.0.
		// [RU] Вторая половина окна (середина .. конец): линейная интерполяция jointFrictionDent -> 1.0.
		} else {
			jointFrictionDentScale = jointFrictionDent + ( 1.0f - jointFrictionDent ) * ( MS2SEC( endTimeMSec ) - jointFrictionDentStart - halfTime ) / halfTime;
		}
		// [EN] Outside the window the dent is inactive; 0.0 is the "off" marker for GetJointFrictionScale().
		// [RU] Вне окна «вмятина» неактивна; 0.0 — маркер «выключено» для GetJointFrictionScale().
	} else {
		jointFrictionDentScale = 0.0f;
	}

	// [EN] Contact friction dent: same triangular dip logic as the joint dent above, for surfaces touched by this figure (uses contactFrictionDentStart/End and contactFrictionDent).
	// [RU] «Вмятина» контактного трения: та же треугольная логика, что и для шарниров выше, но для поверхностей, которых касается фигура (contactFrictionDentStart/End и contactFrictionDent).
	if ( contactFrictionDentStart < MS2SEC( endTimeMSec ) && contactFrictionDentEnd > MS2SEC( endTimeMSec ) ) {
		// [EN] Local: halfTime for the contact dent window, same meaning as above.
		// [RU] Локальная переменная: halfTime для окна контактной «вмятины», смысл тот же.
		float halfTime = ( contactFrictionDentEnd - contactFrictionDentStart ) * 0.5f;
		if ( contactFrictionDentStart + halfTime > MS2SEC( endTimeMSec ) ) {
			contactFrictionDentScale = 1.0f - ( 1.0f - contactFrictionDent ) * ( MS2SEC( endTimeMSec ) - contactFrictionDentStart ) / halfTime;
		} else {
			contactFrictionDentScale = contactFrictionDent + ( 1.0f - contactFrictionDent ) * ( MS2SEC( endTimeMSec ) - contactFrictionDentStart - halfTime ) / halfTime;
		}
	} else {
		contactFrictionDentScale = 0.0f;
	}

	// [EN] Constraints expect the inverse time step (1/s), see EvaluateConstraints().
	// [RU] Ограничения ожидают обратный шаг времени (1/с), см. EvaluateConstraints().
	invTimeStep = 1.0f / timeStep;

	// [EN] Apply/add friction for primary constraints (tree joints), then persistent auxiliary constraints, then this frame's constraints (contacts, limits, friction rows created above). Note the third loop's bound is re-read every iteration because the list may grow.
	// [RU] Применяем/добавляем трение для primary-ограничений (шарниров дерева), затем постоянных auxiliary-ограничений, затем ограничений этого кадра (контакты, лимиты, строки трения, созданные выше). Граница третьего цикла перечитывается каждую итерацию, т.к. список может расти.
	for ( i = 0; i < primaryConstraints.Num(); i++ ) {
		primaryConstraints[i]->ApplyFriction( invTimeStep );
	}
	for ( i = 0; i < auxiliaryConstraints.Num(); i++ ) {
		auxiliaryConstraints[i]->ApplyFriction( invTimeStep );
	}
	for ( i = 0; i < frameConstraints.Num(); i++ ) {
		frameConstraints[i]->ApplyFriction( invTimeStep );
	}
}

/*
================
idPhysics_AF::PrimaryFactor
================
*/
/*
====================
[EN] PrimaryFactor: factors (inverts) the coupled inertia and constraint matrices for every kinematic tree by calling idAFTree::Factor(). This is the expensive O(n^3)-style factorization step of the linear-time tree solver; it uses the body->J matrices prepared by EvaluateConstraints() and must run before PrimaryForces()/AuxiliaryForces(). Does nothing if there are no trees.
     No parameters, no return value.
[RU] PrimaryFactor: факторизует (обращает) связанные матрицы инерции и ограничений для каждого кинематического дерева, вызывая idAFTree::Factor(). Это дорогой этап факторизации решателя дерева; использует матрицы body->J, подготовленные EvaluateConstraints(), и должен выполняться до PrimaryForces()/AuxiliaryForces(). Если деревьев нет — ничего не делает.
     Параметров и возвращаемого значения нет.
====================
*/
void idPhysics_AF::PrimaryFactor( void ) {
	// [EN] Local: i is the tree loop index.
	// [RU] Локальная переменная: i — индекс цикла по деревьям.
	int i;

		// [EN] One kinematic tree = a connected set of bodies linked by primary constraints (built by BuildTrees()). Each tree is solved independently.
		// [RU] Одно кинематическое дерево — связный набор тел, соединённых primary-ограничениями (строится в BuildTrees()). Каждое дерево решается независимо.
	for ( i = 0; i < trees.Num(); i++ ) {
		trees[i]->Factor();
	}
}

/*
================
idPhysics_AF::PrimaryForces
================
*/
/*
====================
[EN] PrimaryForces: computes the forces acting on the bodies of every kinematic tree after the primary (tree) constraints are enforced, by calling idAFTree::CalculateForces(timeStep) for each tree. It uses body->totalForce = externalForce + auxForce (accumulated by earlier phases), fills the primary constraint multipliers (lm) and adds their J^T * lm back into body->totalForce. Called in Evaluate() after PrimaryFactor(), and again at the end of AuxiliaryForces() to recompute the primary response to the newly applied auxiliary forces.
     @param timeStep [EN] step length dt in seconds; passed to CalculateForces(), where it is converted to 1/dt for the velocity-level constraint error terms.
                     [RU] длина шага dt в секундах; передаётся в CalculateForces(), где превращается в 1/dt для скоростных невязок ограничений.
[RU] PrimaryForces: вычисляет силы, действующие на тела каждого кинематического дерева после учёта primary-ограничений (дерева), вызывая idAFTree::CalculateForces(timeStep) для каждого дерева. Использует body->totalForce = externalForce + auxForce (накопленные предыдущими фазами), заполняет множители primary-ограничений (lm) и добавляет их J^T * lm обратно в body->totalForce. Вызывается в Evaluate() после PrimaryFactor() и ещё раз в конце AuxiliaryForces(), чтобы пересчитать отклик primary-ограничений на только что применённые вспомогательные силы.
     Побочные эффекты: перезаписывает totalForce, acceleration, lm и s у тел/ограничений дерева.
====================
*/
void idPhysics_AF::PrimaryForces( float timeStep ) {
	// [EN] Local: i is the tree loop index.
	// [RU] Локальная переменная: i — индекс цикла по деревьям.
	int i;

	// [EN] For each tree: CalculateForces() sums external + auxiliary forces, solves primary constraint multipliers from the velocity-level equations and adds the resulting constraint forces to each body's totalForce.
	// [RU] Для каждого дерева: CalculateForces() суммирует внешние и вспомогательные силы, решает множители primary-ограничений из скоростных уравнений и добавляет получившиеся силы ограничений в totalForce каждого тела.
	for ( i = 0; i < trees.Num(); i++ ) {
		trees[i]->CalculateForces( timeStep );
	}
}

/*
================
idPhysics_AF::AuxiliaryForces
================
*/
/*
====================
[EN] AuxiliaryForces: solves all non-primary ("auxiliary") constraints of this frame as one box-constrained Linear Complementarity Problem (LCP) and applies the resulting constraint forces.
     Algorithm in plain words:
       1. Flatten all auxiliary constraint rows into one index space 0..numAuxConstraints-1 (each constraint row is one scalar equation, e.g. one component of a joint).
       2. For every row k (a unit constraint force) compute how the bodies respond through their kinematic trees (idAFTree::Response handles the primary constraints); the response is stored per body as 6-component vectors in stack-allocated arrays.
       3. Assemble the Delassus matrix jmk = J * M^-1 * J^T from those responses. With cvar af_useSymmetry (default 1) only the lower triangle (columns <= k) is filled and then mirrored into the upper triangle.
       4. Compute each body's acceleration a = M^-1 * totalForce + velocity / dt (the velocity/dt term makes J*a + c/dt the time derivative of the constraint velocity) and build the LCP right-hand side rhs = -(J*a + c/dt), the bounds lo/hi from each constraint, box indices for bound-coupled variables, plus a small diagonal regularization e/dt.
       5. Solve jmk * lm = rhs within [lo, hi] with the LCP solver (idLCP::Solve, idLCP::AllocSymmetric()).
       6. Store the multipliers in constraint->lm and accumulate J^T * lm into body->auxForce, then call PrimaryForces() once more because the primary constraints respond to those auxiliary forces.
     All scratch data is allocated on the stack (_alloca16, MATX_ALLOCA, VECX_ALLOCA); this is safe only because nothing outlives a single call and the method does not yield.
     @param timeStep [EN] step length dt in seconds; 1/dt is used in the RHS (c/dt), in the diagonal regularization (e/dt) and in the velocity term of the acceleration.
                     [RU] длина шага dt в секундах; 1/dt используется в правой части (c/dt), в диагональной регуляризации (e/dt) и в слагаемом скорости у ускорения.
     @return [EN] (void) Nothing returned. Side effects: overwrites body->auxForce, body->totalForce, body->acceleration, constraint->lm, constraint->firstIndex; temporarily stores pointers to stack arrays in body->response/responseIndex (cleared to NULL at the end on the normal path).
             Quirks of the original code: (a) if there are no auxiliary rows it returns at once; (b) if the LCP solver fails it returns early WITHOUT applying auxiliary forces, leaving body->response/responseIndex dangling to the stack arrays of this call and (in AF_TIMINGS builds) leaving timer_lcp running; the next call reassigns those pointers before use.
[RU] AuxiliaryForces: решает все не-primary («вспомогательные») ограничения этого кадра как одну задачу линейной дополнительности (LCP) с двусторонними ограничениями на переменные и применяет получившиеся силы ограничений.
     Алгоритм простыми словами:
       1. Все строки auxiliary-ограничений выстраиваются в единое индексное пространство 0..numAuxConstraints-1 (одна строка = одно скалярное уравнение, например одна компонента шарнира).
       2. Для каждой строки k (единичная сила ограничения) считается отклик тел через их кинематические деревья (idAFTree::Response учитывает primary-ограничения); отклик хранится для каждого тела как 6-компонентные векторы в стековых массивах.
       3. Из этих откликов собирается матрица Делассо jmk = J * M^-1 * J^T. При cvar af_useSymmetry (по умолчанию 1) заполняется только нижний треугольник (столбцы <= k), затем зеркально копируемый в верхний.
       4. Считается ускорение каждого тела a = M^-1 * totalForce + velocity / dt (слагаемое velocity/dt делает J*a + c/dt производной по времени от скорости нарушения ограничения), формируются правая часть LCP rhs = -(J*a + c/dt), границы lo/hi из ограничений, индексы box-связей и малая диагональная регуляризация e/dt.
       5. Решается jmk * lm = rhs в пределах [lo, hi] решателем LCP (idLCP::Solve, idLCP::AllocSymmetric()).
       6. Множители сохраняются в constraint->lm, J^T * lm накапливается в body->auxForce, после чего ещё раз вызывается PrimaryForces(), т.к. primary-ограничения реагируют на эти силы.
     Вся временная память выделяется на стеке (_alloca16, MATX_ALLOCA, VECX_ALLOCA); это безопасно только потому, что ничего не переживает один вызов и метод не уступает управление.
     Побочные эффекты: перезаписывает body->auxForce, body->totalForce, body->acceleration, constraint->lm, constraint->firstIndex; временно кладёт в body->response/responseIndex указатели на стековые массивы (на нормальном выходе обнуляются в NULL).
     Странности оригинала: (а) при отсутствии auxiliary-строк функция сразу выходит; (б) при отказе решателя LCP она выходит ДО применения вспомогательных сил, оставляя body->response/responseIndex указывающими на стековые массивы этого вызова, а в сборках с AF_TIMINGS — не останавливая timer_lcp; следующий вызов всё равно перезаписывает эти указатели перед использованием.
====================
*/
void idPhysics_AF::AuxiliaryForces( float timeStep ) {
	// [EN] Locals: i,j,k,l,n,m,s are loop/index temporaries (k = flattened auxiliary row / LCP row index; s = how many columns of matrix row k to compute: k+1 with symmetry, else all); numAuxConstraints = total number of auxiliary constraint rows = LCP dimension; index is a per-body scratch array body->responseIndex (flattened row index for each stored response); boxIndex is the per-row LCP box-coupling index array (-1 = none); ptr, j1, j2, dstPtr, forcePtr are raw float pointers into packed vectors/matrices (j1/j2 = 6 floats of a Jacobian row, ptr = response entry of 8 floats); invStep = 1/timeStep; u = one Lagrange multiplier; body, constraint = temporary pointers; tmp = 6-element scratch vector for M^-1 * J row; jmk = assembled LCP (Delassus) matrix; rhs = LCP right-hand side; lm = LCP solution (Lagrange multipliers); lo, hi = per-row lower/upper bounds. Note: w is declared but never used in this function (original leftover).
	// [RU] Локальные переменные: i,j,k,l,n,m,s — временные индексы (k — номер строки auxiliary-ограничения / строки LCP; s — сколько столбцов строки k считать: k+1 при симметрии, иначе все); numAuxConstraints — общее число строк auxiliary-ограничений = размерность LCP; index — вспомогательный массив body->responseIndex (индекс строки для каждого сохранённого отклика); boxIndex — массив индексов box-связей LCP по строкам (-1 — нет); ptr, j1, j2, dstPtr, forcePtr — сырые указатели на float внутри упакованных векторов/матриц (j1/j2 — 6 float строки якобиана, ptr — запись отклика из 8 float); invStep = 1/timeStep; u — один множитель Лагранжа; body, constraint — временные указатели; tmp — временный 6-вектор для строки M^-1 * J; jmk — собранная матрица LCP (Делассо); rhs — правая часть LCP; lm — решение LCP (множители Лагранжа); lo, hi — нижние/верхние границы по строкам. Примечание: w объявлена, но нигде в функции не используется (наследие оригинала).
	int i, j, k, l, n, m, s, numAuxConstraints, *index, *boxIndex;
	float *ptr, *j1, *j2, *dstPtr, *forcePtr;
	float invStep, u;
	idAFBody *body;
	idAFConstraint *constraint;
	idVecX tmp;
	idMatX jmk;
	idVecX rhs, w, lm, lo, hi;

	// [EN] Original comment: "get the number of one dimensional auxiliary constraints" — count all Jacobian rows (each row is one scalar constraint equation).
	// [RU] Перевод оригинального комментария: «получаем число одномерных вспомогательных ограничений» — считаем все строки якобианов (каждая строка = одно скалярное уравнение).
	// get the number of one dimensional auxiliary constraints
	for ( numAuxConstraints = 0, i = 0; i < auxiliaryConstraints.Num(); i++ ) {
		numAuxConstraints += auxiliaryConstraints[i]->J1.GetNumRows();
	}

	// [EN] Nothing to solve: leave the bodies untouched (auxForce was already zeroed in EvaluateBodies()).
	// [RU] Решать нечего: тела не меняются (auxForce уже обнулён в EvaluateBodies()).
	if ( numAuxConstraints == 0 ) {
		return;
	}

	// [EN] Original comment: "allocate memory to store the body response to auxiliary constraint forces". _alloca16 allocates 16-byte aligned temporary memory on the stack (freed automatically on return).
	// [RU] Перевод оригинального комментария: «выделяем память для отклика тел на силы вспомогательных ограничений». _alloca16 выделяет 16-байтно выровненную временную память на стеке (освобождается автоматически при возврате).
	// allocate memory to store the body response to auxiliary constraint forces
	// [EN] Each body gets numAuxConstraints response entries; one entry occupies 8 floats (a 6-component spatial force padded to 8 floats = 32 bytes for alignment, see idAFBody::GetResponseForce(index) which uses response[index*8]). The parallel int array stores the flattened auxiliary row index that produced each stored response.
	// [RU] Каждому телу выделяется numAuxConstraints записей отклика; одна запись занимает 8 float (6-компонентная пространственная сила, дополненная до 8 float = 32 байта для выравнивания, см. idAFBody::GetResponseForce(index), использующую response[index*8]). Параллельный int-массив хранит номер строки auxiliary-ограничения, породившей каждый отклик.
	forcePtr = (float *) _alloca16( bodies.Num() * numAuxConstraints * 8 * sizeof( float ) );
	index = (int *) _alloca16( bodies.Num() * numAuxConstraints * sizeof( int ) );
	// [EN] Hand each body its slice of the arena and reset its response counters. maxAuxiliaryIndex is only meaningful in symmetry mode (filled in below).
	// [RU] Каждому телу выдаём его срез арены и сбрасываем счётчики откликов. maxAuxiliaryIndex имеет смысл только в режиме симметрии (заполняется ниже).
	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];
		body->response = forcePtr;
		body->responseIndex = index;
		// [EN] numResponses = how many response entries this body currently stores; maxAuxiliaryIndex = largest flattened auxiliary row index that constrains this body (0 until computed below).
		// [RU] numResponses — сколько записей отклика сейчас хранит тело; maxAuxiliaryIndex — наибольший номер строки auxiliary-ограничения, затрагивающей тело (0, пока не вычислено ниже).
		body->numResponses = 0;
		body->maxAuxiliaryIndex = 0;
		forcePtr += numAuxConstraints * 8;
		index += numAuxConstraints;
	}

	// [EN] Original comment: "set on each body the largest index of an auxiliary constraint constraining the body". Needed for the symmetry shortcut: tree operations can skip work for rows above the body's largest index.
	// [RU] Перевод оригинального комментария: «задаём каждому телу наибольший индекс вспомогательного ограничения, которое его связывает». Нужно для оптимизации симметрии: операции дерева могут пропускать строки с индексом больше максимального у тела.
	// set on each body the largest index of an auxiliary constraint constraining the body
	// [EN] Cvar af_useSymmetry (default 1): exploit symmetry of the Delassus matrix and skip tree work for rows that cannot affect a body.
	// [RU] Cvar af_useSymmetry (по умолчанию 1): используем симметрию матрицы Делассо и пропускаем работу дерева для строк, которые не могут повлиять на тело.
	if ( af_useSymmetry.GetBool() ) {
		for ( k = 0, i = 0; i < auxiliaryConstraints.Num(); i++ ) {
			constraint = auxiliaryConstraints[i];
			for ( j = 0; j < constraint->J1.GetNumRows(); j++, k++ ) {
				// [EN] k is the running flattened row index across all auxiliary constraints, so the largest k per body is found directly.
				// [RU] k — сквозной номер строки по всем auxiliary-ограничениям, поэтому максимальный k для тела находится напрямую.
				if ( k > constraint->body1->maxAuxiliaryIndex ) {
					constraint->body1->maxAuxiliaryIndex = k;
				}
				if ( constraint->body2 && k > constraint->body2->maxAuxiliaryIndex ) {
					constraint->body2->maxAuxiliaryIndex = k;
				}
			}
		}
			// [EN] Propagate the index down the subtree (leaves-to-root) so a tree operation can early-out when auxiliaryIndex exceeds maxSubTreeAuxiliaryIndex.
			// [RU] Распространяем индекс по поддереву (от листьев к корню), чтобы операция дерева могла выйти пораньше, когда auxiliaryIndex больше maxSubTreeAuxiliaryIndex.
		for ( i = 0; i < trees.Num(); i++ ) {
			trees[i]->SetMaxSubTreeAuxiliaryIndex();
		}
	}

	// [EN] Original comment: "calculate forces of primary constraints in response to the auxiliary constraint forces". idAFTree::Response() simulates the primary-constraint (tree) reaction to a unit force in auxiliary row k.
	// [RU] Перевод оригинального комментария: «вычисляем силы primary-ограничений в ответ на силы вспомогательных ограничений». idAFTree::Response() моделирует реакцию primary-ограничений (дерева) на единичную силу в строке k.
	// calculate forces of primary constraints in response to the auxiliary constraint forces
	for ( k = 0, i = 0; i < auxiliaryConstraints.Num(); i++ ) {
		constraint = auxiliaryConstraints[i];

		for ( j = 0; j < constraint->J1.GetNumRows(); j++, k++ ) {

			// [EN] Original comment: "calculate body forces in the tree in response to the constraint force" (for body1's tree; the row index inside the constraint is j, the flattened auxiliary index is k).
			// [RU] Перевод оригинального комментария: «вычисляем силы тел в дереве в ответ на силу ограничения» (для дерева тела body1; индекс строки внутри ограничения — j, сквозной индекс — k).
			// calculate body forces in the tree in response to the constraint force
			constraint->body1->tree->Response( constraint, j, k );
			// [EN] Original comment: "if there is a second body which is part of a different tree". If body2 is in the same tree as body1, the single Response() call already handled both bodies; otherwise body2's tree needs its own call.
			// [RU] Перевод оригинального комментария: «если есть второе тело, принадлежащее другому дереву». Если body2 в том же дереве, что и body1, один вызов Response() уже обработал оба тела; иначе дереву body2 нужен отдельный вызов.
			// if there is a second body which is part of a different tree
			if ( constraint->body2 && constraint->body2->tree != constraint->body1->tree ) {
				// [EN] Original comment: "calculate body forces in the second tree in response to the constraint force".
				// [RU] Перевод оригинального комментария: «вычисляем силы тел во втором дереве в ответ на силу ограничения».
				// calculate body forces in the second tree in response to the constraint force
				constraint->body2->tree->Response( constraint, j, k );
			}
		}
	}

	// [EN] Original comment: "NOTE: the rows are 16 byte padded". jmk is a numAuxConstraints x ((numAuxConstraints+3)&~3) matrix: column count rounded up to a multiple of 4 floats (16 bytes) for aligned SIMD row access; the padding columns stay unused.
	// [RU] Перевод оригинального комментария: «строки выровнены до 16 байт». jmk — матрица numAuxConstraints x ((numAuxConstraints+3)&~3): число столбцов округлено вверх до кратного 4 float (16 байт) для выровненного доступ к строкам; столбцы-добавки не используются.
	// NOTE: the rows are 16 byte padded
	// [EN] jmk.SetData(rows, cols, pointer) attaches the matrix to stack memory (MATX_ALLOCA); tmp is a 6-element stack vector (VECX_ALLOCA).
	// [RU] jmk.SetData(rows, cols, pointer) привязывает матрицу к стековой памяти (MATX_ALLOCA); tmp — стековый 6-элементный вектор (VECX_ALLOCA).
	jmk.SetData( numAuxConstraints, ((numAuxConstraints+3)&~3), MATX_ALLOCA( numAuxConstraints * ((numAuxConstraints+3)&~3) ) );
	tmp.SetData( 6, VECX_ALLOCA( 6 ) );

	// [EN] Original comment: "create constraint matrix for auxiliary constraints using a mass matrix adjusted for the primary constraints". The matrix is the Delassus operator J * M_eff^-1 * J^T: entry (k, m) = J_row_k * (response of bodies to unit force m).
	// [RU] Перевод оригинального комментария: «строим матрицу ограничений для вспомогательных ограничений, используя матрицу масс с поправкой на primary-ограничения». Это оператор Делассо J * M_eff^-1 * J^T: элемент (k, m) = J_строки_k * (отклик тел на единичную силу m).
	// create constraint matrix for auxiliary constraints using a mass matrix adjusted for the primary constraints
	for ( k = 0, i = 0; i < auxiliaryConstraints.Num(); i++ ) {
		constraint = auxiliaryConstraints[i];

		// [EN] For each constraint row: first compute M^-1 * J1[j] (6 floats) for body1 into tmp; the response entries store the force each body receives for a unit force in row m, so dotting them with M^-1*J1[j] gives row k of J * M^-1 * J^T.
		// [RU] Для каждой строки ограничения: сначала считаем M^-1 * J1[j] (6 float) для body1 в tmp; записи отклика хранят силу, которую тело получает от единичной силы в строке m, поэтому скалярное произведение с M^-1*J1[j] даёт строку k матрицы J * M^-1 * J^T.
		for ( j = 0; j < constraint->J1.GetNumRows(); j++, k++ ) {
			// [EN] tmp = inverseWorldSpatialInertia * constraint->J1[j].
			// [RU] tmp = inverseWorldSpatialInertia * constraint->J1[j].
			constraint->body1->InverseWorldSpatialInertiaMultiply( tmp, constraint->J1[j] );
			j1 = tmp.ToFloatPtr();
			ptr = constraint->body1->response;
			index = constraint->body1->responseIndex;
			dstPtr = jmk[k];
			// [EN] In symmetry mode only columns 0..k (s = k+1) are needed because the upper triangle is mirrored later; otherwise the whole row (s = numAuxConstraints).
			// [RU] В режиме симметрии нужны только столбцы 0..k (s = k+1), т.к. верхний треугольник потом зеркалируется; иначе вся строка (s = numAuxConstraints).
			s = af_useSymmetry.GetBool() ? k + 1 : numAuxConstraints;
			// [EN] Walk body1's stored responses in increasing auxiliary-row order (m = index[n]); stop once m >= s (nothing further to fill). Gaps (columns with no response) are filled with 0.0f.
			// [RU] Идём по сохранённым откликам body1 в порядке возрастания номеров строк (m = index[n]); останавливаемся, когда m >= s. Пропуски (столбцы без отклика) заполняются 0.0f.
			for ( l = n = 0, m = index[n]; n < constraint->body1->numResponses && m < s; n++, m = index[n] ) {
				while( l < m ) {
					dstPtr[l++] = 0.0f;
				}
				// [EN] jmk[k][m] = dot(j1, response_m) — 6-float dot product; ptr advances by 8 floats per response entry (padded stride).
				// [RU] jmk[k][m] = dot(j1, response_m) — скалярное произведение 6 float; ptr сдвигается на 8 float на запись отклика (дополненный шаг).
				dstPtr[l++] = j1[0] * ptr[0] + j1[1] * ptr[1] + j1[2] * ptr[2] +
								j1[3] * ptr[3] + j1[4] * ptr[4] + j1[5] * ptr[5];
				ptr += 8;
			}

			// [EN] Zero the remaining columns up to s (row tail / padding).
			// [RU] Обнуляем оставшиеся столбцы до s (хвост строки / добавка).
			while( l < s ) {
				dstPtr[l++] = 0.0f;
			}

			// [EN] Same computation for the second body (if any), but accumulated into the existing entries: dot(M^-1 * J2[j], response of body2) added to jmk[k][m].
			// [RU] То же для второго тела (если есть), но с накоплением в существующие элементы: dot(M^-1 * J2[j], отклик body2) прибавляется к jmk[k][m].
			if ( constraint->body2 ) {
				constraint->body2->InverseWorldSpatialInertiaMultiply( tmp, constraint->J2[j] );
				j2 = tmp.ToFloatPtr();
				ptr = constraint->body2->response;
				index = constraint->body2->responseIndex;
				for ( n = 0, m = index[n]; n < constraint->body2->numResponses && m < s; n++, m = index[n] ) {
					dstPtr[m] += j2[0] * ptr[0] + j2[1] * ptr[1] + j2[2] * ptr[2] +
										j2[3] * ptr[3] + j2[4] * ptr[4] + j2[5] * ptr[5];
					ptr += 8;
				}
			}
		}
	}

	// [EN] Symmetry completion: copy the lower triangle into the upper triangle. ptr walks down column i (rows i+1..n-1), dstPtr walks right along row i (columns i+1..n-1): jmk[i][j] = jmk[j][i].
	// [RU] Дозаполнение симметрии: копируем нижний треугольник в верхний. ptr идёт вниз по столбцу i (строки i+1..n-1), dstPtr — вправо по строке i (столбцы i+1..n-1): jmk[i][j] = jmk[j][i].
	if ( af_useSymmetry.GetBool() ) {
		n = jmk.GetNumColumns();
		for ( i = 0; i < numAuxConstraints; i++ ) {
			ptr = jmk.ToFloatPtr() + ( i + 1 ) * n + i;
			dstPtr = jmk.ToFloatPtr() + i * n + i + 1;
			for ( j = i+1; j < numAuxConstraints; j++ ) {
				*dstPtr++ = *ptr;
				ptr += n;
			}
		}
	}

	// [EN] Inverse of the time step: constraint error terms c and regularization e are specified as velocities, hence multiplied by 1/dt.
	// [RU] Обратный шаг времени: невязки ограничений c и регуляризация e заданы как скорости, поэтому умножаются на 1/dt.
	invStep = 1.0f / timeStep;

	// [EN] Original comment: "calculate body acceleration". Note: here acceleration is M^-1 * totalForce + velocity/dt (a velocity-change-per-step-like quantity) — not the plain physical acceleration that Evolve() recomputes later.
	// [RU] Перевод оригинального комментария: «вычисляем ускорение тел». Примечание: здесь acceleration = M^-1 * totalForce + velocity/dt (величина типа «изменение скорости за шаг»), а не обычное физическое ускорение, которое позже пересчитывает Evolve().
	// calculate body acceleration
	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];
		// [EN] a = M^-1 * totalForce (totalForce already includes external + auxiliary forces and primary constraint forces from PrimaryForces()).
		// [RU] a = M^-1 * totalForce (totalForce уже включает внешние + вспомогательные силы и силы primary-ограничений из PrimaryForces()).
		body->InverseWorldSpatialInertiaMultiply( body->acceleration, body->totalForce.ToFloatPtr() );
		// [EN] Add velocity/dt: this makes the constraint rows (J*a + c/dt) equal to the time derivative of the constraint velocity, giving a stable velocity-level (implicit-looking) correction.
		// [RU] Добавляем velocity/dt: тогда строки ограничений (J*a + c/dt) равны производной по времени от скорости нарушения ограничения — устойчивая скоростная поправка.
		body->acceleration.SubVec6(0) += body->current->spatialVelocity * invStep;
	}

	// [EN] Allocate LCP vectors on the stack: rhs (right-hand side), lo/hi (bounds), lm (solution), plus boxIndex (int per row, -1 = row not coupled to another variable's bounds).
	// [RU] Выделяем векторы LCP на стеке: rhs (правая часть), lo/hi (границы), lm (решение), а также boxIndex (int на строку, -1 — строка не связана с границами другой переменной).
	rhs.SetData( numAuxConstraints, VECX_ALLOCA( numAuxConstraints ) );
	lo.SetData( numAuxConstraints, VECX_ALLOCA( numAuxConstraints ) );
	hi.SetData( numAuxConstraints, VECX_ALLOCA( numAuxConstraints ) );
	lm.SetData( numAuxConstraints, VECX_ALLOCA( numAuxConstraints ) );
	// [EN] boxIndex[k] either -1 (independent bounds) or the LCP row index of the variable whose value scales this row's bounds (see idLCP: lo = -|lo * x[boxIndex]|, hi = |hi * x[boxIndex]|; used e.g. by contact friction bounded by the normal impulse).
	// [RU] boxIndex[k] либо -1 (независимые границы), либо номер строки LCP переменной, значением которой масштабируются границы этой строки (см. idLCP: lo = -|lo * x[boxIndex]|, hi = |hi * x[boxIndex]|; применяется, например, для трения контакта, ограниченного нормальным импульсом).
	boxIndex = (int *) _alloca16( numAuxConstraints * sizeof( int ) );

	// [EN] Original comment: "set first index for special box constrained variables". firstIndex is the flattened row index where each constraint starts; needed to translate a constraint-local boxIndex[j] into an absolute LCP row via the referenced constraint's firstIndex.
	// [RU] Перевод оригинального комментария: «задаём первый индекс для специальных box-связанных переменных». firstIndex — номер первой строки каждого ограничения в общем списке; нужен, чтобы перевести локальный boxIndex[j] ограничения в абсолютную строку LCP через firstIndex связанного ограничения.
	// set first index for special box constrained variables
	for ( k = 0, i = 0; i < auxiliaryConstraints.Num(); i++ ) {
		auxiliaryConstraints[i]->firstIndex = k;
		k += auxiliaryConstraints[i]->J1.GetNumRows();
	}

	// [EN] Original comment: "initialize right hand side and low and high bounds for auxiliary constraints". rhs[k] is the negative of the constraint's velocity error (J*a + c/dt), bounds come from each constraint's lo/hi arrays.
	// [RU] Перевод оригинального комментария: «инициализируем правую часть и нижние/верхние границы для вспомогательных ограничений». rhs[k] — минус скоростная невязка ограничения (J*a + c/dt), границы берутся из массивов lo/hi ограничения.
	// initialize right hand side and low and high bounds for auxiliary constraints
	for ( k = 0, i = 0; i < auxiliaryConstraints.Num(); i++ ) {
		constraint = auxiliaryConstraints[i];
		// [EN] n = k is stored here but never read again in the original code (dead assignment / leftover).
		// [RU] n = k сохраняется здесь, но в оригинале больше нигде не читается (мёртвое присваивание / наследие).
		n = k;

		for ( j = 0; j < constraint->J1.GetNumRows(); j++, k++ ) {

			j1 = constraint->J1[j];
			ptr = constraint->body1->acceleration.ToFloatPtr();
			// [EN] rhs[k] = J1[j] * a1 (6-float dot product, i.e. J*a for body1).
			// [RU] rhs[k] = J1[j] * a1 (скалярное произведение 6 float, т.е. J*a для body1).
			rhs[k] = j1[0] * ptr[0] + j1[1] * ptr[1] + j1[2] * ptr[2] + j1[3] * ptr[3] + j1[4] * ptr[4] + j1[5] * ptr[5];
			// [EN] Add the velocity-level error term c1[j] / dt.
			// [RU] Прибавляем скоростную невязку c1[j] / dt.
			rhs[k] += constraint->c1[j] * invStep;

			// [EN] If there is a second body, add its J2[j] * a2 and c2[j] / dt as well.
			// [RU] Если есть второе тело, прибавляем также J2[j] * a2 и c2[j] / dt.
			if ( constraint->body2 ) {
				j2 = constraint->J2[j];
				ptr = constraint->body2->acceleration.ToFloatPtr();
				rhs[k] += j2[0] * ptr[0] + j2[1] * ptr[1] + j2[2] * ptr[2] + j2[3] * ptr[3] + j2[4] * ptr[4] + j2[5] * ptr[5];
				rhs[k] += constraint->c2[j] * invStep;
			}

			// [EN] Negate: the LCP convention is A*x = b + t, so the right-hand side is -(J*a + c/dt).
			// [RU] Меняем знак: соглашение LCP — A*x = b + t, поэтому правая часть равна -(J*a + c/dt).
			rhs[k] = -rhs[k];
			// [EN] Copy this row's lower/upper bounds (for unilateral contacts one side is 0, for friction it is the +-friction limit, for bilateral joints +-infinity unless a limit is active).
			// [RU] Копируем нижнюю/верхнюю границы строки (для односторонних контактов одна сторона 0, для трения — предел ±friction, для двусторонних шарниров ±бесконечность, если лимит не активен).
			lo[k] = constraint->lo[j];
			hi[k] = constraint->hi[j];

			// [EN] If this row's bounds must be scaled by another LCP variable (constraint->boxIndex[j] >= 0), resolve the absolute row index as referencedConstraint->firstIndex + boxIndex[j].
			// [RU] Если границы строки должны масштабироваться другой переменной LCP (constraint->boxIndex[j] >= 0), вычисляем абсолютный номер строки как referencedConstraint->firstIndex + boxIndex[j].
			if ( constraint->boxIndex[j] >= 0 ) {
				// [EN] A primary constraint is solved inside the tree, not in this LCP, so it has no LCP rows/indices: referencing one is a fatal script/AF setup error in the original code.
				// [RU] Primary-ограничение решается внутри дерева, а не в этом LCP, поэтому у него нет строк/индексов LCP: ссылка на него — фатальная ошибка настройки AF в оригинале.
				if ( constraint->boxConstraint->fl.isPrimary ) {
					gameLocal.Error( "cannot reference primary constraints for the box index" );
				}
				boxIndex[k] = constraint->boxConstraint->firstIndex + constraint->boxIndex[j];
			}
			else {
				boxIndex[k] = -1;
			}
			// [EN] Diagonal regularization: add constraint->e[j] / dt to jmk[k][k] (e is the constraint's LCP epsilon, a small number like 1e-7; it softens/conditions the equation so the LCP is solvable).
			// [RU] Диагональная регуляризация: прибавляем constraint->e[j] / dt к jmk[k][k] (e — LCP-эпсилон ограничения, малое число вроде 1e-7; смягчает/обусловливает уравнение, чтобы LCP решалась).
			jmk[k][k] += constraint->e[j] * invStep;
		}
	}

// [EN] AF_TIMINGS is #defined at the top of this file, so the timer_lcp.Start()/Stop() calls around the LCP solve are compiled in by default (profiling counters, see af_showTimings).
// [RU] AF_TIMINGS определён в начале этого файла, поэтому вызовы timer_lcp.Start()/Stop() вокруг решения LCP компилируются по умолчанию (счётчики профилирования, см. af_showTimings).
#ifdef AF_TIMINGS
	timer_lcp.Start();
#endif

	// [EN] Original comment: "calculate lagrange multipliers for auxiliary constraints". idLCP::Solve(A, x, b, lo, hi, boxIndex) solves A*x = b + t with the complementarity/bounds conditions and writes the solution vector into lm.
	// [RU] Перевод оригинального комментария: «вычисляем множители Лагранжа для вспомогательных ограничений». idLCP::Solve(A, x, b, lo, hi, boxIndex) решает A*x = b + t с условиями дополняющей нежёсткости и границами и записывает решение в lm.
	// calculate lagrange multipliers for auxiliary constraints
	// [EN] A false return means the iterative LCP solver did not converge (in practice it always returns true in the original). On false the function returns immediately without applying forces.
	// [RU] Возврат false означает, что итеративный решатель LCP не сошёлся (на практике в оригинале он всегда возвращает true). При false функция сразу выходит, не применив силы.
	if ( !lcp->Solve( jmk, lm, rhs, lo, hi, boxIndex ) ) {
		// [EN] Original inline comment: "bad monkey!" — humorous note for the failure path; note timer_lcp.Stop() below is skipped on this path in AF_TIMINGS builds.
		// [RU] Оригинальный комментарий в строке: «bad monkey!» — шутливая пометка для ветки отказа; обратите внимание, что timer_lcp.Stop() ниже при этом пропускается в сборках с AF_TIMINGS.
		return;		// bad monkey!
	}

#ifdef AF_TIMINGS
	timer_lcp.Stop();
#endif

	// [EN] Original comment: "calculate auxiliary constraint forces": for each row take its multiplier u = lm[k], store it in constraint->lm[j] and add J^T * u to the body auxForce vectors (body1 with J1, body2 with J2 if present).
	// [RU] Перевод оригинального комментария: «вычисляем силы вспомогательных ограничений»: для каждой строки берём множитель u = lm[k], сохраняем в constraint->lm[j] и добавляем J^T * u к векторам auxForce тел (body1 с J1, body2 с J2, если есть).
	// calculate auxiliary constraint forces
	for ( k = 0, i = 0; i < auxiliaryConstraints.Num(); i++ ) {
		constraint = auxiliaryConstraints[i];

		for ( j = 0; j < constraint->J1.GetNumRows(); j++, k++ ) {
			// [EN] u is the Lagrange multiplier (impulse-like magnitude) of this scalar constraint row; forces are raw J rows multiplied by u, not M^-1*J rows.
			// [RU] u — множитель Лагранжа (величина типа импульса) этой скалярной строки; силы — сырые строки J, умноженные на u, а не строки M^-1*J.
			constraint->lm[j] = u = lm[k];

			// [EN] Accumulate J1[j] * u into body1->auxForce (SubVec6(0) is the 6-element spatial force: linear + angular).
			// [RU] Накапливаем J1[j] * u в body1->auxForce (SubVec6(0) — 6-элементная пространственная сила: линейная + угловая).
			j1 = constraint->J1[j];
			ptr = constraint->body1->auxForce.ToFloatPtr();
			ptr[0] += j1[0] * u; ptr[1] += j1[1] * u; ptr[2] += j1[2] * u;
			ptr[3] += j1[3] * u; ptr[4] += j1[4] * u; ptr[5] += j1[5] * u;

			// [EN] Same for the second body if the constraint has one.
			// [RU] То же для второго тела, если оно есть у ограничения.
			if ( constraint->body2 ) {
				j2 = constraint->J2[j];
				ptr = constraint->body2->auxForce.ToFloatPtr();
				ptr[0] += j2[0] * u; ptr[1] += j2[1] * u; ptr[2] += j2[2] * u;
				ptr[3] += j2[3] * u; ptr[4] += j2[4] * u; ptr[5] += j2[5] * u;
			}
		}
	}

	// [EN] Original comment: "recalculate primary constraint forces in response to auxiliary constraint forces": PrimaryForces() rebuilds totalForce = externalForce + auxForce and re-solves the primary (tree) multipliers.
	// [RU] Перевод оригинального комментария: «пересчитываем силы primary-ограничений в ответ на силы вспомогательных ограничений»: PrimaryForces() заново собирает totalForce = externalForce + auxForce и пересчитывает множители primary-ограничений (дерева).
	// recalculate primary constraint forces in response to auxiliary constraint forces
	PrimaryForces( timeStep );

	// [EN] Original comment: "clear pointers pointing to stack space so tools don't get confused" — the response arrays were on this call's stack and are dead after return; clearing avoids dangling pointers and confusing debuggers/static analysis.
	// [RU] Перевод оригинального комментария: «очищаем указатели на стековую память, чтобы не путать инструменты» — массивы откликов были на стеке этого вызова и после возврата мертвы; очистка убирает висячие указатели и не путает отладчики/анализаторы.
	// clear pointers pointing to stack space so tools don't get confused
	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];
		body->response = NULL;
		body->responseIndex = NULL;
	}
}

/*
====================
[EN] VerifyContactConstraints: final velocity-level safety projection applied in Evolve() after the new velocities are computed and before positions are integrated. For every contact constraint it checks the linear velocity of the NEXT state of each involved body against the contact normal:
     - if normal * v <= 0 (the body is not moving away from the surface, i.e. still pressing into it), the normal component is removed with a 1.0001f over-correction: v -= 1.0001 * (normal*v) * normal, leaving a tiny separating velocity;
     - for body2 (if not NULL) the normal is negated first, because the contact normal is defined for body1's side.
     Only the linear part (SubVec3(0)) of the next velocity is touched; angular velocity is left as is.
     The "#if 0" branch at the top is dead original code: an older impulse-based formulation computing a full linear+angular impulse via GetCenterOfMass/GetLinearVelocity/GetAngularVelocity/SetLinearVelocity/SetAngularVelocity; it is never compiled. Its locals (i, impulseNumerator, impulseDenominator, r, velocity, normalVelocity, normal, impulse, body, contact) are therefore also dead.
[RU] VerifyContactConstraints: финальная скоростная страховочная проекция, вызываемая в Evolve() после вычисления новых скоростей и до интегрирования положений. Для каждого контактного ограничения проверяется линейная скорость СЛЕДУЮЩЕГО состояния каждого участника относительно нормали контакта:
     - если normal * v <= 0 (тело не отходит от поверхности, т.е. всё ещё давит в неё), нормальная составляющая убирается с перекоррекцией 1.0001f: v -= 1.0001 * (normal*v) * normal, остаётся крошечная отталкивающая скорость;
     - для body2 (если не NULL) нормаль предварительно инвертируется, т.к. нормаль контакта задана со стороны body1.
     Меняется только линейная часть (SubVec3(0)) следующей скорости; угловая скорость не трогается.
     Ветка «#if 0» в начале — мёртвый оригинальный код: старая импульсная формулировка, считавшая полный линейный+угловой импульс через GetCenterOfMass/GetLinearVelocity/GetAngularVelocity/SetLinearVelocity/SetAngularVelocity; она не компилируется. Её локальные переменные (i, impulseNumerator, impulseDenominator, r, velocity, normalVelocity, normal, impulse, body, contact) тоже мёртвые.
====================
*/
/*
================
idPhysics_AF::VerifyContactConstraints
================
*/
void idPhysics_AF::VerifyContactConstraints( void ) {
#if 0
	// [EN] Dead-code locals (inside "#if 0" above): i loop index; impulseNumerator, impulseDenominator scalar terms of the impulse formula; r lever arm from center of mass to contact; velocity contact-point velocity; normalVelocity its normal part; normal unit contact normal; impulse resulting impulse vector; body current contact constraint body; contact reference to the contact info. None of them exist in the compiled build.
	// [RU] Мёртвые локальные переменные (внутри «#if 0» выше): i — индекс цикла; impulseNumerator, impulseDenominator — скалярные части формулы импульса; r — плечо от центра масс до контакта; velocity — скорость точки контакта; normalVelocity — её нормальная часть; normal — единичная нормаль контакта; impulse — вектор импульса; body — тело контактного ограничения; contact — ссылка на данные контакта. В компилируемой сборке их нет.
	int i;
	float impulseNumerator, impulseDenominator;
	idVec3 r, velocity, normalVelocity, normal, impulse;
	idAFBody *body;

	for ( i = 0; i < contactConstraints.Num(); i++ ) {
		body = contactConstraints[i]->body1;
		const contactInfo_t &contact = contactConstraints[i]->GetContact();

		r = contact.point - body->GetCenterOfMass();

		// calculate velocity at contact point
		velocity = body->GetLinearVelocity() + body->GetAngularVelocity().Cross( r );

		// velocity along normal vector
		normalVelocity = ( velocity * contact.normal ) * contact.normal;

		// if moving towards the surface at the contact point
		if ( normalVelocity * contact.normal < 0.0f ) {
			// calculate impulse
			normal = -normalVelocity;
			impulseNumerator = normal.Normalize();
			impulseDenominator = body->GetInverseMass() + ( ( body->GetInverseWorldInertia() * r.Cross( normal ) ).Cross( r ) * normal );
			impulse = (impulseNumerator / impulseDenominator) * normal * 1.0001f;

			// apply impulse
			body->SetLinearVelocity( body->GetLinearVelocity() + impulse );
			body->SetAngularVelocity( body->GetAngularVelocity() + r.Cross( impulse ) );
		}
	}
#else
	// [EN] Active locals: i is the contact constraint loop index; body is the current body (body1, then optionally body2); normal is the contact normal (negated for body2).
	// [RU] Активные локальные переменные: i — индекс цикла по контактным ограничениям; body — текущее тело (body1, затем при наличии body2); normal — нормаль контакта (инвертируется для body2).
	int i;
	idAFBody *body;
	idVec3 normal;

	// [EN] For each contact constraint from this frame.
	// [RU] Для каждого контактного ограничения этого кадра.
	for ( i = 0; i < contactConstraints.Num(); i++ ) {
		body = contactConstraints[i]->body1;
		// [EN] Contact normal for body1: contact.normal points from the other surface towards body1 (out of the surface).
		// [RU] Нормаль контакта для body1: contact.normal направлена от чужой поверхности к body1 (наружу из поверхности).
		normal = contactConstraints[i]->GetContact().normal;
		// [EN] If the linear velocity of the next state projected on the normal is <= 0, the body is not separating: remove the whole normal component (with a 1.0001 safety factor), so the body cannot sink deeper into the surface during this step's position integration.
		// [RU] Если проекция линейной скорости следующего состояния на нормаль <= 0, тело не отходит: убираем всю нормальную компоненту (с запасом 1.0001), чтобы тело не ушло глубже в поверхность при интегрировании положения на этом шаге.
		if ( normal * body->next->spatialVelocity.SubVec3(0) <= 0.0f ) {
			body->next->spatialVelocity.SubVec3(0) -= 1.0001f * (normal * body->next->spatialVelocity.SubVec3(0)) * normal;
		}
		// [EN] body2: the second body of the contact constraint (its own clip model / body), may be NULL.
		// [RU] body2 — второе тело контактного ограничения (собственная клип-модель/тело), может быть NULL.
		body = contactConstraints[i]->body2;
		// [EN] NULL body2 means the contact is against a non-AF surface (world/foreign entity treated as static), nothing else to project.
		// [RU] NULL в body2 означает контакт с не-AF поверхностью (мир/чужая сущность, считающиеся неподвижными), проектировать больше нечего.
		if ( !body ) {
			continue;
		}
		// [EN] For body2 the normal is flipped: it pushes body2 in the opposite direction.
		// [RU] Для body2 нормаль инвертируется: на body2 она действует в противоположную сторону.
		normal = -normal;
		// [EN] Same projection for body2.
		// [RU] Та же проекция для body2.
		if ( normal * body->next->spatialVelocity.SubVec3(0) <= 0.0f ) {
			body->next->spatialVelocity.SubVec3(0) -= 1.0001f * (normal * body->next->spatialVelocity.SubVec3(0)) * normal;
		}
	}
#endif
}

/*
================
idPhysics_AF::Evolve
================
*/
/*
====================
[EN] Evolve: integrates every body from the "current" state to the "next" state over one step (explicit/semi-implicit Euler step of the AF solver).
     Per body:
       1. Recompute acceleration = M^-1 * totalForce. This OVERWRITES the acceleration computed during constraint solving (which additionally contained velocity/dt); totalForce already includes external, primary and auxiliary constraint forces.
       2. next->spatialVelocity = current->spatialVelocity + timeStep * acceleration (6 components: linear + angular).
       3. Clamp the linear and angular speeds to maxLinearVelocity / maxAngularVelocity if they are > 0; when exceeded, the vector is scaled to v/|v| * max.
       4. After VerifyContactConstraints() removes any inward contact-normal velocity: next worldOrigin = current worldOrigin + timeStep * next linear velocity; next worldAxis = current worldAxis rotated by the rotation given by the next angular velocity: axis = normalize(w), angle = -timeStep * RAD2DEG(|w|) (idRotation takes degrees; the minus sign matches idRotation's rotation direction convention), orthonormalized afterwards.
       5. Linear/angular friction damping: next v -= linearFriction * next v (i.e. v *= 1 - friction), same for angular velocity. Applied AFTER the new origin/axis were computed, so this damping does not affect this step's position; it affects the stored next velocity used by following frames/collisions.
     @param timeStep [EN] step length dt in seconds.
                     [RU] длина шага dt в секундах.
[RU] Evolve: интегрирует каждое тело из состояния «current» в состояние «next» за один шаг (явный/полунеявный метод Эйлера решателя AF).
     Для каждого тела:
       1. Заново считается acceleration = M^-1 * totalForce. Это ПЕРЕЗАПИСЫВАЕТ ускорение, посчитанное при решении ограничений (там в нём было дополнительное слагаемое velocity/dt); totalForce уже включает внешние, primary- и auxiliary-силы.
       2. next->spatialVelocity = current->spatialVelocity + timeStep * acceleration (6 компонент: линейные + угловые).
       3. Линейная и угловая скорости ограничиваются пределами maxLinearVelocity / maxAngularVelocity, если они > 0; при превышении вектор масштабируется к v/|v| * max.
       4. После VerifyContactConstraints(), убирающей скорость в направлении контактной нормали: next worldOrigin = текущее worldOrigin + timeStep * следующая линейная скорость; next worldAxis = текущая worldAxis, повёрнутая на вращение из следующей угловой скорости: axis = normalize(w), angle = -timeStep * RAD2DEG(|w|) (idRotation принимает градусы; знак минус соответствует соглашению о направлении вращения idRotation), затем ортонормировка.
       5. Демпфирование трением: next v -= linearFriction * next v (т.е. v *= 1 - friction), аналогично для угловой скорости. Применяется ПОСЛЕ вычисления новых origin/axis, поэтому на положение этого шага демпфирование не влияет; оно влияет на сохранённую следующую скорость для следующих кадров/столкновений.
     Побочные эффекты: перезаписывает acceleration, next->spatialVelocity, next->worldOrigin, next->worldAxis всех тел. Странности оригинала: локальная переменная "idVec6 force" не используется; cvar af_maxLinearVelocity (128) и af_maxAngularVelocity (1.57) делятся на timeStep, т.е. фактически заданы как предел перемещения/поворота за шаг, переведённый в скорость.
====================
*/
void idPhysics_AF::Evolve( float timeStep ) {
	// [EN] Locals: i body loop index; angle = rotation angle in degrees for this step; vec = angular velocity vector (normalised in place to become the rotation axis); body current body; force = unused leftover variable; rotation temporary rotation object; vSqr = squared length of a velocity (for the cap test); maxLinearVelocity / maxAngularVelocity = velocity caps in units/s and rad/s derived from cvars divided by timeStep.
	// [RU] Локальные переменные: i — индекс цикла по телам; angle — угол поворота за шаг в градусах; vec — вектор угловой скорости (нормируется на месте и становится осью вращения); body — текущее тело; force — неиспользуемая переменная-наследие; rotation — временный объект поворота; vSqr — квадрат длины скорости (для проверки ограничения); maxLinearVelocity / maxAngularVelocity — пределы скорости в юнитах/с и рад/с, полученные делением cvar на timeStep.
	int i;
	float angle;
	idVec3 vec;
	idAFBody *body;
	idVec6 force;
	idRotation rotation;
	float vSqr, maxLinearVelocity, maxAngularVelocity;
	
	// [EN] Velocity caps. Original quirk: the cvars af_maxLinearVelocity (128) and af_maxAngularVelocity (1.57) are divided by timeStep, so they behave as per-step displacement/rotation limits converted to rates (e.g. 128 units per step at 60 Hz becomes 7680 units/s). A non-positive cvar disables the cap.
	// [RU] Пределы скоростей. Странность оригинала: cvar af_maxLinearVelocity (128) и af_maxAngularVelocity (1.57) делятся на timeStep, т.е. работают как лимит перемещения/поворота за шаг, пересчитанный в скорость (128 юнитов за шаг при 60 Гц = 7680 юнитов/с). Неположительный cvar отключает ограничение.
	maxLinearVelocity = af_maxLinearVelocity.GetFloat() / timeStep;
	maxAngularVelocity = af_maxAngularVelocity.GetFloat() / timeStep;

	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

	// [EN] Original comment: "calculate the spatial velocity for the next physics state".
	// [RU] Перевод оригинального комментария: «вычисляем пространственную скорость для следующего физического состояния».
		// calculate the spatial velocity for the next physics state
		// [EN] Plain acceleration for integration: M^-1 * totalForce (overwrites the velocity/dt-augmented value used by the constraint solver).
		// [RU] Обычное ускорение для интегрирования: M^-1 * totalForce (перезаписывает значение с velocity/dt, использованное решателем ограничений).
		body->InverseWorldSpatialInertiaMultiply( body->acceleration, body->totalForce.ToFloatPtr() );
		// [EN] Explicit Euler velocity update for both halves of the spatial velocity (linear + angular).
		// [RU] Явное обновление скорости по Эйлеру для обеих половин пространственной скорости (линейной + угловой).
		body->next->spatialVelocity = body->current->spatialVelocity + timeStep * body->acceleration.SubVec6(0);

	// [EN] Cap the linear speed (SubVec3(0)): if |v|^2 > max^2 rescale v to unit * max via InvSqrt(v^2)*max.
	// [RU] Ограничиваем линейную скорость (SubVec3(0)): если |v|^2 > max^2, масштабируем v в единичный * max через InvSqrt(v^2)*max.
		if ( maxLinearVelocity > 0.0f ) {
			// [EN] Original comment: "cap the linear velocity".
			// [RU] Перевод оригинального комментария: «ограничиваем линейную скорость».
			// cap the linear velocity
			vSqr = body->next->spatialVelocity.SubVec3(0).LengthSqr();
			if ( vSqr > Square( maxLinearVelocity ) ) {
				body->next->spatialVelocity.SubVec3(0) *= idMath::InvSqrt( vSqr ) * maxLinearVelocity;
			}
		}

	// [EN] Cap the angular speed (SubVec3(1)) the same way.
	// [RU] Таким же образом ограничиваем угловую скорость (SubVec3(1)).
		if ( maxAngularVelocity > 0.0f ) {
			// [EN] Original comment: "cap the angular velocity".
			// [RU] Перевод оригинального комментария: «ограничиваем угловую скорость».
			// cap the angular velocity
			vSqr = body->next->spatialVelocity.SubVec3(1).LengthSqr();
			if ( vSqr > Square( maxAngularVelocity ) ) {
				body->next->spatialVelocity.SubVec3(1) *= idMath::InvSqrt( vSqr ) * maxAngularVelocity;
			}
		}
	}

	// [EN] Original comment: "make absolutely sure all contact constraints are satisfied". This modifies body->next->spatialVelocity in place (removes inward normal velocity, see VerifyContactConstraints).
	// [RU] Перевод оригинального комментария: «убеждаемся, что все контактные ограничения выполнены». Функция правит body->next->spatialVelocity на месте (убирает скорость в направлении нормали, см. VerifyContactConstraints).
	// make absolutely sure all contact constraints are satisfied
	VerifyContactConstraints();

	// [EN] Original comment: "calculate the position of the bodies for the next physics state".
	// [RU] Перевод оригинального комментария: «вычисляем положение тел для следующего физического состояния».
	// calculate the position of the bodies for the next physics state
	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

		// [EN] Original comment: "translate world origin" (explicit Euler position update using the next linear velocity).
		// [RU] Перевод оригинального комментария: «переносим мировое начало координат» (явное обновление позиции по Эйлеру следующей линейной скоростью).
		// translate world origin
		body->next->worldOrigin = body->current->worldOrigin + timeStep * body->next->spatialVelocity.SubVec3( 0 );

		// [EN] Original comment: "convert angular velocity to a rotation matrix". vec is normalised in place (axis), |w| becomes the angle: negative, converted from radians to degrees (idRotation uses degrees; RAD2DEG converts radians -> degrees).
		// [RU] Перевод оригинального комментария: «преобразуем угловую скорость в матрицу поворота». vec нормируется на месте (ось), |w| становится углом: отрицательным, переведённым из радиан в градусы (idRotation использует градусы; RAD2DEG переводит радианы -> градусы).
		// convert angular velocity to a rotation matrix
		vec = body->next->spatialVelocity.SubVec3( 1 );
		angle = -timeStep * (float) RAD2DEG( vec.Normalize() );
		rotation = idRotation( vec3_origin, vec, angle );
		// [EN] Normalize180 folds the angle into (-180, 180] degrees to keep the rotation minimal.
		// [RU] Normalize180 приводит угол к диапазону (-180, 180] градусов, чтобы поворот был минимальным.
		rotation.Normalize180();

		// [EN] Original comment: "rotate world axis". Rotation is composed on the right (body-local rotation) and re-orthonormalized to fight floating-point drift of idMat3.
		// [RU] Перевод оригинального комментария: «поворачиваем мировую ось». Поворот применяется справа (локальный поворот тела), результат ортонормируется для борьбы с накоплением погрешности idMat3.
		// rotate world axis
		body->next->worldAxis = body->current->worldAxis * rotation.ToMat3();
		body->next->worldAxis.OrthoNormalizeSelf();

	// [EN] Original comment: "linear and angular friction". Simple multiplicative damping of the NEXT velocities; because positions were already integrated above, it affects subsequent frames, not this one. linearFriction/angularFriction are per-body coefficients (default 0.005), so the factor is (1 - friction).
	// [RU] Перевод оригинального комментария: «линейное и угловое трение». Простое мультипликативное демпфирование СЛЕДУЮЩИХ скоростей; т.к. положения уже проинтегрированы выше, оно влияет на следующие кадры, а не на текущий. linearFriction/angularFriction — коэффициенты тела (по умолчанию 0.005), т.е. множитель (1 - friction).
		// linear and angular friction
		// [EN] Equivalent to v *= (1 - linearFriction), applied to the linear half of the next spatial velocity.
		// [RU] Эквивалентно v *= (1 - linearFriction), применяется к линейной половине следующей пространственной скорости.
		body->next->spatialVelocity.SubVec3(0) -= body->linearFriction * body->next->spatialVelocity.SubVec3(0);
		// [EN] Equivalent to w *= (1 - angularFriction), applied to the angular half.
		// [RU] Эквивалентно w *= (1 - angularFriction), применяется к угловой половине.
		body->next->spatialVelocity.SubVec3(1) -= body->angularFriction * body->next->spatialVelocity.SubVec3(1);
	}
}

/*
================
idPhysics_AF::CollisionImpulse

  apply impulse to the colliding bodies
  the current state of the body should be set to the moment of impact
  this is silly as it doesn't take the AF structure into account
================
*/
/*
====================
[EN] CollisionImpulse: reacts to one collision of one AF body with another entity (an entry collected by CheckForCollisions()). It computes the scalar impulse from the relative velocity at the contact point and the combined inverse mass / inverse inertia of the AF body and the other entity, applies the OPPOSITE impulse to the other entity (ent->ApplyImpulse) and calls the owner entity's Collide() callback.
     Note the original banner above: the impulse is not applied to the AF body itself ("this is silly as it doesn't take the AF structure into account") — the AF body keeps its velocity for this frame; only the other entity is pushed.
     @param timeStep [EN] step length in seconds; unused in the original function body.
                     [RU] длина шага в секундах; в оригинальном теле функции не используется.
     @param body [EN] the AF body that collided (uses its invMass, inverseInertiaTensor, worldAxis, centerOfMass and current velocity).
                 [RU] тело AF, с которым произошло столкновение (используются его invMass, inverseInertiaTensor, worldAxis, centerOfMass и текущая скорость).
     @param collision [EN] trace_t of the collision: c.entityNum = other entity, c.id = clip model id of the other entity, c.point = world contact point, c.normal = contact normal pointing towards the AF body. Not modified.
                      [RU] trace_t столкновения: c.entityNum — другая сущность, c.id — id клип-модели другой сущности, c.point — мировая точка контакта, c.normal — нормаль контакта, направленная к телу AF. Не изменяется.
     @return [EN] the value returned by self->Collide(collision, velocity): true means the entity's callback consumed the hit (e.g. projectile exploded); idEntity::Collide and idAFEntity_Base::Collide return false. Evaluate() uses true to schedule the figure to come to rest.
             [RU] значение, возвращённое self->Collide(collision, velocity): true означает, что колбэк сущности поглотил удар (например, снаряд взорвался); idEntity::Collide и idAFEntity_Base::Collide возвращают false. Evaluate() использует true, чтобы перевести фигуру в покой.
[RU] CollisionImpulse: реакция на одно столкновение тела AF с другой сущностью (запись, собранная CheckForCollisions()). Вычисляет скалярный импульс по относительной скорости в точке контакта и суммарным обратным массе/инерции тела AF и другой сущности, применяет ПРОТИВОПОЛОЖНЫЙ импульс к другой сущности (ent->ApplyImpulse) и вызывает колбэк Collide() у сущности-владельца.
     См. оригинальный баннер выше: самому телу AF импульс не передаётся («this is silly as it doesn't take the AF structure into account») — тело AF сохраняет скорость до следующего кадра; толкается только другая сущность.
====================
*/
bool idPhysics_AF::CollisionImpulse( float timeStep, idAFBody *body, trace_t &collision ) {
	// [EN] Locals: r = vector from the body's center of mass to the contact point; velocity = relative velocity of the contact point (AF body minus other entity); impulse = computed impulse vector on the other entity (negative of it); inverseWorldInertiaTensor = body's inverse inertia tensor rotated into world space; impulseNumerator / impulseDenominator = scalar numerator/denominator of the impulse formula; info = impact information of the other entity (invMass, invInertiaTensor, position, velocity); ent = the other entity.
	// [RU] Локальные переменные: r — вектор от центра масс тела до точки контакта; velocity — относительная скорость точки контакта (тело AF минус другая сущность); impulse — вычисленный вектор импульса (на другую сущность берётся с минусом); inverseWorldInertiaTensor — обратный тензор инерции тела в мировых координатах; impulseNumerator / impulseDenominator — числитель/знаменатель скалярной формулы импульса; info — данные удара другой сущности (invMass, invInertiaTensor, position, velocity); ent — другая сущность.
	idVec3 r, velocity, impulse;
	idMat3 inverseWorldInertiaTensor;
	float impulseNumerator, impulseDenominator;
	impactInfo_t info;
	idEntity *ent;

	// [EN] Other entity from the trace. Entities are indexed by entityNum in gameLocal.entities[].
	// [RU] Другая сущность из трассировки. Сущности индексируются по entityNum в gameLocal.entities[].
	ent = gameLocal.entities[collision.c.entityNum];
	// [EN] Ignore a collision with ourselves (can happen for self-collision contacts): no impulse is exchanged with oneself.
	// [RU] Игнорируем столкновение с самим собой (возможно при самоколлизии): с собой импульсом не обмениваемся.
	if ( ent == self ) {
		return false;
	}

	// [EN] Original comment: "get info from other entity involved". GetImpactInfo fills invMass (0 for immovable/static), invInertiaTensor, position (relative to the body origin) and velocity of the other entity at the contact point.
	// [RU] Перевод оригинального комментария: «получаем данные у другой участвующей сущности». GetImpactInfo заполняет invMass (0 для неподвижных/статических), invInertiaTensor, position (относительно начала координат тела) и velocity другой сущности в точке контакта.
	// get info from other entity involved
	ent->GetImpactInfo( self, collision.c.id, collision.c.point, &info );
	// [EN] Original comment: "collision point relative to the body center of mass": center of mass in world space = worldOrigin + centerOfMass * worldAxis (centerOfMass is stored in body space).
	// [RU] Перевод оригинального комментария: «точка столкновения относительно центра масс тела»: центр масс в мире = worldOrigin + centerOfMass * worldAxis (centerOfMass хранится в координатах тела).
	// collision point relative to the body center of mass
	r = collision.c.point - (body->current->worldOrigin + body->centerOfMass * body->current->worldAxis);
	// [EN] Original comment: "the velocity at the collision point": linear velocity + angular velocity x r.
	// [RU] Перевод оригинального комментария: «скорость в точке столкновения»: линейная скорость + угловая скорость x r.
	// the velocity at the collision point
	velocity = body->current->spatialVelocity.SubVec3(0) + body->current->spatialVelocity.SubVec3(1).Cross(r);
	// [EN] Original comment: "subtract velocity of other entity" — leaves the relative velocity (closing velocity is negative along the normal when moving towards each other).
	// [RU] Перевод оригинального комментария: «вычитаем скорость другой сущности» — остаётся относительная скорость (скорость сближения отрицательна по нормали при движении навстречу).
	// subtract velocity of other entity
	velocity -= info.velocity;
	// [EN] Original comment: "never stick": if the contact-point relative velocity already points along the contact normal (normal * velocity > 0, separating), the velocity vector is replaced by the normal vector itself so the formula below yields a definite non-zero impulse instead of a vanishing/attractive one.
	// [RU] Перевод оригинального комментария: «never stick» («не прилипать»): если относительная скорость точки контакта уже направлена по нормали (normal * velocity > 0, тела расходятся), вектор скорости заменяется самой нормалью, чтобы формула ниже дала определённый ненулевой импульс вместо нулевого/притягивающего.
	// never stick
	if ( velocity * collision.c.normal > 0.0f ) {
		velocity = collision.c.normal;
	}
	// [EN] Inverse inertia of the AF body in world space: axis^T * inverseInertiaTensor * axis (worldAxis is orthonormal, so transpose = inverse rotation).
	// [RU] Обратная инерция тела AF в мировых координатах: axis^T * inverseInertiaTensor * axis (worldAxis ортонормирована, поэтому транспонирование = обратный поворот).
	inverseWorldInertiaTensor = body->current->worldAxis.Transpose() * body->inverseInertiaTensor * body->current->worldAxis;
	// [EN] impulseNumerator = -(1 + bouncyness) * (velocity * normal): restitution (bouncyness, 0..1) times closing speed along the normal.
	// [RU] impulseNumerator = -(1 + bouncyness) * (velocity * normal): упругость (bouncyness, 0..1), умноженная на скорость сближения по нормали.
	impulseNumerator = -( 1.0f + body->bouncyness ) * ( velocity * collision.c.normal );
	// [EN] impulseDenominator = invMass + ((I^-1 * (r x n)) x r) * n: the classic impulse denominator (inverse mass plus inverse inertia term of the AF body).
	// [RU] impulseDenominator = invMass + ((I^-1 * (r x n)) x r) * n: классический знаменатель импульса (обратная масса плюс инерционное слагаемое тела AF).
	impulseDenominator = body->invMass + ( ( inverseWorldInertiaTensor * r.Cross( collision.c.normal ) ).Cross( r ) * collision.c.normal );
	// [EN] If the other entity has finite mass (info.invMass != 0), add its own inverse mass and inverse inertia term at its contact position; for the world/static entities GetImpactInfo leaves invMass = 0 and only the AF body contributes.
	// [RU] Если у другой сущности конечная масса (info.invMass != 0), добавляем её обратную массу и инерционное слагаемое в её точке контакта; для мира/статики GetImpactInfo оставляет invMass = 0, и вклад даёт только тело AF.
	if ( info.invMass ) {
		impulseDenominator += info.invMass + ( ( info.invInertiaTensor * info.position.Cross( collision.c.normal ) ).Cross( info.position ) * collision.c.normal );
	}
	// [EN] Final impulse vector along the contact normal (if the denominator is zero, e.g. both bodies immovable, this would divide by zero — in practice the AF body always has finite mass).
	// [RU] Итоговый вектор импульса вдоль нормали контакта (если знаменатель ноль, например оба тела неподвижны, будет деление на ноль — на практике у тела AF всегда конечная масса).
	impulse = (impulseNumerator / impulseDenominator) * collision.c.normal;

	// [EN] Original comment: "apply impact to other entity" — the other entity receives -impulse (Newton's third law). The AF body's own velocities are NOT changed here.
	// [RU] Перевод оригинального комментария: «применяем удар к другой сущности» — другая сущность получает -impulse (третий закон Ньютона). Скорости самого тела AF здесь НЕ меняются.
	// apply impact to other entity
	// [EN] ApplyImpulse(id = clip model id of the other entity, world contact point, impulse vector). Internally the other entity's physics object decides whether the impulse is accepted (e.g. idPhysics_AF ignores it when noImpact or below impulseThreshold).
	// [RU] ApplyImpulse(id = id клип-модели другой сущности, мировая точка контакта, вектор импульса). Внутри физический объект другой сущности сам решает, принять ли импульс (например, idPhysics_AF игнорирует его при noImpact или ниже impulseThreshold).
	ent->ApplyImpulse( self, collision.c.id, collision.c.point, -impulse );

	// [EN] Original comment: "callback to self to let the entity know about the impact" — idEntity::Collide is a notification hook (e.g. idAFEntity_Base plays a bounce sound); its bool result is passed straight back to Evaluate().
	// [RU] Перевод оригинального комментария: «колбэк к self, чтобы сущность узнала об ударе» — idEntity::Collide это хук уведомления (например, idAFEntity_Base проигрывает звук удара); его bool-результат возвращается прямо в Evaluate().
	// callback to self to let the entity know about the impact
	return self->Collide( collision, velocity );
}

/*
================
idPhysics_AF::ApplyCollisions
================
*/
/*
====================
[EN] ApplyCollisions: iterates over the collisions collected this frame by CheckForCollisions() and calls CollisionImpulse() for each. Stops and returns true as soon as one CollisionImpulse() returns true (the entity's Collide() callback reported the hit was consumed); the remaining collisions of the frame are then skipped.
     @param timeStep [EN] step length in seconds, forwarded to CollisionImpulse() (where it is unused in the original code).
                     [RU] длина шага в секундах, передаётся в CollisionImpulse() (в оригинале там не используется).
     @return [EN] true if any collision's Collide() callback returned true; false otherwise (also false when there were no collisions).
             [RU] true, если для какого-либо столкновения колбэк Collide() вернул true; иначе false (в т.ч. false, если столкновений не было).
[RU] ApplyCollisions: перебирает столкновения, собранные в этом кадре CheckForCollisions(), и вызывает CollisionImpulse() для каждого. Останавливается и возвращает true, как только один из CollisionImpulse() вернул true (колбэк Collide() сущности сообщил, что удар поглощён); оставшиеся столкновения кадра пропускаются.
     Побочные эффекты: применяет импульсы к другим сущностям и вызывает Collide() у владельца.
====================
*/
bool idPhysics_AF::ApplyCollisions( float timeStep ) {
	// [EN] Local: i is the loop index over the collisions list.
	// [RU] Локальная переменная: i — индекс цикла по списку collisions.
	int i;

	// [EN] collisions[i] is an AFCollision_t { trace, body } filled by CheckForCollisions(): body is the AF body that hit something, trace is its collision trace.
	// [RU] collisions[i] — запись AFCollision_t { trace, body }, заполненная CheckForCollisions(): body — тело AF, во что-то попавшее, trace — трассировка его столкновения.
	for ( i = 0; i < collisions.Num(); i++ ) {
		// [EN] If CollisionImpulse() returns true (Collide() consumed the hit), stop immediately and report true to Evaluate().
		// [RU] Если CollisionImpulse() вернул true (Collide() поглотил удар) — сразу останавливаемся и сообщаем true в Evaluate().
		if ( CollisionImpulse( timeStep, collisions[i].body, collisions[i].trace ) ) {
			return true;
		}
	}
	return false;
}

/*
================
idPhysics_AF::SetupCollisionForBody
================
*/
/*
====================
[EN] SetupCollisionForBody: prepares the clip-model enable/disable state of the AF bodies before a collision query for the given body, and returns the entity that the query must ignore (passEntity = gameLocal.world, or NULL).
     Why: every body's clip model is linked into the world collision structures, so without preparation bodies of the same figure would collide with each other. Two modes (original code):
       - self-collision OFF for this body (selfCollision flag of the AF is false, or body->fl.selfCollision is false, or cvar af_skipSelfCollision is set): ALL bodies' clip models are disabled, so the query only hits the world and other entities; if one of the body's noCollision constraints attaches it to the world (body2 == NULL), gameLocal.world is returned so the world clip model is ignored too.
       - self-collision ON: every body with fl.selfCollision is enabled and the rest are disabled; the queried body's own clip model is disabled (a body must not hit itself); then for each noCollision constraint attached to this body either gameLocal.world is ignored (attachment to the world) or the OTHER joined body's clip model is disabled (jointed bodies are allowed to interpenetrate).
     The enabled state is global and temporary: Evaluate() calls DisableClip() after the frame when self-collision is active.
     @param body [EN] AF body whose collision is about to be tested (not modified directly, but clip-model enable flags of all bodies are changed).
                 [RU] тело AF, столкновение которого сейчас проверяется (само тело не меняется, но меняются флаги активности клип-моделей всех тел).
     @return [EN] entity to pass as passEntity to the collision query: gameLocal.world or NULL.
             [RU] сущность, которую надо передать как passEntity в запрос столкновений: gameLocal.world или NULL.
[RU] SetupCollisionForBody: подготавливает состояние клип-моделей тел AF перед проверкой столкновений для заданного тела и возвращает сущность, которую запрос должен игнорировать (passEntity = gameLocal.world или NULL).
     Зачем: клип-модель каждого тела привязана к структурам столкновений мира, поэтому без подготовки тела одной фигуры сталкивались бы друг с другом. Два режима (оригинал):
       - самоколлизия ВЫКЛ для этого тела (флаг selfCollision у AF сброшен, или body->fl.selfCollision == false, или включён cvar af_skipSelfCollision): клип-модели ВСЕХ тел отключаются, и запрос видит только мир и другие сущности; если одно из noCollision-ограничений тела привязывает его к миру (body2 == NULL), возвращается gameLocal.world, чтобы игнорировать и клип-модель мира.
       - самоколлизия ВКЛ: включаются клип-модели тел с fl.selfCollision, остальные выключаются; собственная клип-модель проверяемого тела выключается (тело не должно бить само себя); затем для каждого noCollision-ограничения тела либо игнорируется gameLocal.world (привязка к миру), либо выключается клип-модель ДРУГОГО соединённого тела (сочленённые тела могут взаимно проникать).
     Включённое состояние глобально и временно: Evaluate() вызывает DisableClip() после кадра, если самоколлизия активна.
====================
*/
idEntity *idPhysics_AF::SetupCollisionForBody( idAFBody *body ) const {
	// [EN] Locals: i loop index; b = the other body joined to `body` by a noCollision constraint; passEntity = entity to ignore in the query, initialised to NULL and returned.
	// [RU] Локальные переменные: i — индекс цикла; b — другое тело, соединённое с `body` noCollision-ограничением; passEntity — игнорируемая в запросе сущность, инициализируется NULL и возвращается.
	int i;
	idAFBody *b;
	idEntity *passEntity;

	// [EN] Default: nothing ignored.
	// [RU] По умолчанию: ничего не игнорируем.
	passEntity = NULL;

	// [EN] Branch selection: self-collision is possible only if it is enabled for the whole AF AND for this body, and the cvar af_skipSelfCollision (default 0) is not forcing it off.
	// [RU] Выбор ветки: самоколлизия возможна, только если она включена для всего AF И для этого тела, и cvar af_skipSelfCollision (по умолчанию 0) не отключает её принудительно.
	if ( !selfCollision || !body->fl.selfCollision || af_skipSelfCollision.GetBool() ) {

		// [EN] Original comment: "disable all bodies" — no body can collide with any AF body in this mode.
		// [RU] Перевод оригинального комментария: «отключаем все тела» — в этом режиме ни одно тело не сталкивается с телами AF.
		// disable all bodies
		for ( i = 0; i < bodies.Num(); i++ ) {
			bodies[i]->clipModel->Disable();
		}

		// [EN] Original comment: "don't collide with world collision model if attached to the world".
		// [RU] Перевод оригинального комментария: «не сталкиваемся с клип-моделью мира, если тело прикреплено к миру».
		// don't collide with world collision model if attached to the world
		for ( i = 0; i < body->constraints.Num(); i++ ) {
			// [EN] Only constraints marked noCollision matter here (they state that the two bodies joined by the constraint may overlap / should not collide).
			// [RU] Здесь важны только ограничения с флагом noCollision (они говорят, что два соединённых тела могут пересекаться / не должны сталкиваться).
			if ( !body->constraints[i]->fl.noCollision ) {
				continue;
			}
			// [EN] Original comment: "if this constraint attaches the body to the world" (body2 == NULL means the second side is the world).
			// [RU] Перевод оригинального комментария: «если это ограничение прикрепляет тело к миру» (body2 == NULL означает, что вторая сторона — мир).
			// if this constraint attaches the body to the world
			if ( body->constraints[i]->body2 == NULL ) {
				// [EN] Original comment: "don't collide with the world collision model" — pass the world entity so the query ignores it. No break: later constraints simply assign the same pointer again.
				// [RU] Перевод оригинального комментария: «не сталкиваемся с клип-моделью мира» — передаём сущность мира, чтобы запрос её игнорировал. Без break: следующие ограничения просто ещё раз присвоят тот же указатель.
				// don't collide with the world collision model
				passEntity = gameLocal.world;
			}
		}

	// [EN] Else: self-collision is enabled and allowed for this body.
	// [RU] Иначе: самоколлизия включена и разрешена для этого тела.
	} else {

		// [EN] Original comment: "enable all bodies that have self collision" — only bodies that opted in can take part in self-collision; others are disabled.
		// [RU] Перевод оригинального комментария: «включаем все тела, у которых включена самоколлизия» — участвуют только тела с этим флагом, остальные отключаются.
		// enable all bodies that have self collision
		for ( i = 0; i < bodies.Num(); i++ ) {
			if ( bodies[i]->fl.selfCollision ) {
				bodies[i]->clipModel->Enable();
			} else {
				bodies[i]->clipModel->Disable();
			}
		}

		// [EN] Original comment: "don't let the body collide with itself" — a clip model cannot collide with itself anyway, but disabling it also prevents redundant candidate checks.
		// [RU] Перевод оригинального комментария: «не даём телу столкнуться с самим собой» — клип-модель и так не сталкивается сама с собой, но отключение убирает лишние проверки-кандидаты.
		// don't let the body collide with itself
		body->clipModel->Disable();

		// [EN] Original comment: "disable any bodies attached with constraints" (only those whose constraint has the noCollision flag).
		// [RU] Перевод оригинального комментария: «отключаем тела, прикреплённые ограничениями» (только тех, чьё ограничение помечено noCollision).
		// disable any bodies attached with constraints
		for ( i = 0; i < body->constraints.Num(); i++ ) {
			// [EN] Constraints without noCollision are normal joints: their bodies should still collide with the tested body if self-collision is on.
			// [RU] Ограничения без noCollision — обычные шарниры: их тела должны по-прежнему сталкиваться с проверяемым телом, если самоколлизия включена.
			if ( !body->constraints[i]->fl.noCollision ) {
				continue;
			}
			// [EN] Original comment: "if this constraint attaches the body to the world".
			// [RU] Перевод оригинального комментария: «если это ограничение прикрепляет тело к миру».
			// if this constraint attaches the body to the world
			if ( body->constraints[i]->body2 == NULL ) {
				// [EN] Original comment: "don't collide with the world collision model".
				// [RU] Перевод оригинального комментария: «не сталкиваемся с клип-моделью мира».
				// don't collide with the world collision model
				passEntity = gameLocal.world;
			} else {
				// [EN] Find the other end of the constraint: it may store our body as body1 or as body2; anything else (should not happen) is skipped with continue.
				// [RU] Находим второй конец ограничения: наше тело может быть записано как body1 или как body2; иначе (не должно случаться) пропускаем через continue.
				if ( body->constraints[i]->body1 == body ) {
					b = body->constraints[i]->body2;
				} else if ( body->constraints[i]->body2 == body ) {
					b = body->constraints[i]->body1;
				} else {
					continue;
				}
				// [EN] Original comment: "don't collide with this body" — disable the clip model of the joined body.
				// [RU] Перевод оригинального комментария: «не сталкиваемся с этим телом» — отключаем клип-модель соединённого тела.
				// don't collide with this body
				b->clipModel->Disable();
			}
		}
	}

	// [EN] Return the entity to ignore (or NULL). Note: passEntity only ever gets gameLocal.world or stays NULL.
	// [RU] Возвращаем игнорируемую сущность (или NULL). Примечание: passEntity принимает только gameLocal.world либо остаётся NULL.
	return passEntity;
}

/*
================
idPhysics_AF::CheckForCollisions

  check for collisions between the current and next state
  if there is a collision the next state is set to the state at the moment of impact
  assumes all bodies are linked for collision detection and relinks all bodies after moving them
================
*/
/*
====================
[EN] CheckForCollisions: sweeps every body's clip model from its current pose to its next pose (translation current->next plus the relative rotation between the two orientations) against the world and other entities. If the sweep hits something, the body's NEXT state is pulled back to the trace end (position/axis at the moment of impact) and the collision is appended to the collisions list (later handled by ApplyCollisions()). Finally each body's clip model is relinked at its (possibly corrected) next pose so the world collision structures stay in sync.
     Existing banner above: "check for collisions between the current and next state; if there is a collision the next state is set to the state at the moment of impact; assumes all bodies are linked for collision detection and relinks all bodies after moving them".
     Quirk of the original code: the line "// #define TEST_COLLISION_DETECTION" is a commented-out define; defining it enables the extra #ifdef test blocks in this function (which only debug-check start-solid / end-solid states and are never active by default).
     @param timeStep [EN] step length in seconds; not used inside (motion comes from the already integrated poses and current.lastTimeStep is not read here either).
                     [RU] длина шага в секундах; внутри не используется (движение берётся из уже проинтегрированных положений, current.lastTimeStep здесь тоже не читается).
[RU] CheckForCollisions: «протягивает» клип-модель каждого тела из текущего положения в следующее (перенос current->next плюс относительный поворот между ориентациями) против мира и других сущностей. Если свип во что-то попал, СЛЕДУЮЩЕЕ состояние тела откатывается к концу трассировки (положение/ось на момент удара), а столкновение добавляется в список collisions (позже его обрабатывает ApplyCollisions()). В конце клип-модель каждого тела перепривязывается к его (возможно исправленному) следующему положению, чтобы структуры столкновений мира оставались согласованными.
     Странность оригинала: строка «// #define TEST_COLLISION_DETECTION» — закомментированный define; его включение активирует дополнительные блоки #ifdef в этой функции (они лишь отладочно проверяют старт/конец в solid и по умолчанию не работают).
     Побочные эффекты: перезаписывает next->worldOrigin/worldAxis при ударе, заполняет collisions, перепривязывает клип-модели.
====================
*/
void idPhysics_AF::CheckForCollisions( float timeStep ) {
	// [EN] Commented-out define (not a real macro here): uncommenting it enables the TEST_COLLISION_DETECTION debug blocks below. They add locals: startsolid (bool, true if the body started inside solid) and bah (int, an unused dummy variable in the end-solid test). Left as in the original.
	// [RU] Закомментированный define (не макрос): его раскомментирование включает отладочные блоки TEST_COLLISION_DETECTION ниже. Они добавляют локальные переменные: startsolid (bool, истина если тело стартовало внутри solid) и bah (int, неиспользуемая переменная-заглушка в проверке конца в solid). Оставлено как в оригинале.
//	#define TEST_COLLISION_DETECTION
	// [EN] Locals: i body loop index; index = insertion position in the collisions list; body current body; axis = relative rotation matrix between current and next world axes; rotation = idRotation built from that matrix and the current origin; collision = trace result of the sweep; passEntity = entity to ignore for this body's query.
	// [RU] Локальные переменные: i — индекс цикла по телам; index — позиция вставки в список collisions; body — текущее тело; axis — матрица относительного поворота между текущей и следующей мировыми осями; rotation — idRotation, построенный из этой матрицы и текущего начала координат; collision — результат трассировки свипа; passEntity — игнорируемая сущность для запроса этого тела.
	int i, index;
	idAFBody *body;
	idMat3 axis;
	idRotation rotation;
	trace_t collision;
	idEntity *passEntity;

	// [EN] Original comment: "clear list with collisions" — SetNum(0, false) empties the list but keeps its allocated memory.
	// [RU] Перевод оригинального комментария: «очищаем список столкновений» — SetNum(0, false) опустошает список, сохраняя выделенную память.
	// clear list with collisions
	collisions.SetNum( 0, false );

	// [EN] If collision detection is globally disabled for this AF (enableCollision == false), nothing to do (the list stays empty).
	// [RU] Если проверка столкновений глобально отключена у этого AF (enableCollision == false), делать нечего (список остаётся пустым).
	if ( !enableCollision ) {
		return;
	}

	// [EN] One sweep per body.
	// [RU] Один свип на тело.
	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

	// [EN] clipMask is the contents mask this body collides with; 0 means "no collision for this body" — it skips the query (note: it is still relinked below).
	// [RU] clipMask — маска содержимого, с которой сталкивается тело; 0 означает «нет столкновений у тела» — запрос пропускается (но перепривязка ниже всё равно выполняется).
		if ( body->clipMask != 0 ) {

	// [EN] Prepare clip model enable flags and get the entity to ignore (see SetupCollisionForBody).
	// [RU] Подготавливаем флаги активности клип-моделей и получаем игнорируемую сущность (см. SetupCollisionForBody).
			passEntity = SetupCollisionForBody( body );

	// [EN] Disabled debug block (#ifdef TEST_COLLISION_DETECTION): would test whether the body starts inside solid and remember it in startsolid. Not compiled by default.
	// [RU] Отключённый отладочный блок (#ifdef TEST_COLLISION_DETECTION): проверял бы, стартует ли тело внутри solid, и запоминал бы это в startsolid. По умолчанию не компилируется.
#ifdef TEST_COLLISION_DETECTION
			bool startsolid = false;
			if ( gameLocal.clip.Contents( body->current->worldOrigin, body->clipModel,
															body->current->worldAxis, body->clipMask, passEntity ) ) {
				startsolid = true;
			}
#endif

			// [EN] Relative rotation from current to next orientation expressed in the body's current local frame: current^T * next. ToRotation() converts it to axis+angle; SetOrigin makes it rotate around the current world origin.
			// [RU] Относительный поворот из текущей ориентации в следующую в локальных координатах тела: current^T * next. ToRotation() переводит его в ось+угол; SetOrigin задаёт вращение вокруг текущего мирового начала координат.
			TransposeMultiply( body->current->worldAxis, body->next->worldAxis, axis );
			rotation = axis.ToRotation();
			rotation.SetOrigin( body->current->worldOrigin );

			// [EN] Original comment: "if there was a collision". idClip::Motion sweeps the clip model through translation start->end followed by the rotation and returns true if blocked (trace in collision).
			// [RU] Перевод оригинального комментария: «если было столкновение». idClip::Motion протягивает клип-модель через перенос start->end и затем поворот и возвращает true при блокировке (трассировка в collision).
			// if there was a collision
			// [EN] Motion args: start = current origin, end = next origin, rotation, body clip model, current axis, body clipMask, passEntity. Collision is detected against everything matching clipMask except passEntity.
			// [RU] Аргументы Motion: start — текущее начало координат, end — следующее, rotation, клип-модель тела, текущая ось, clipMask тела, passEntity. Столкновения ищутся со всем, что подходит под clipMask, кроме passEntity.
			if ( gameLocal.clip.Motion( collision, body->current->worldOrigin, body->next->worldOrigin, rotation,
										body->clipModel, body->current->worldAxis, body->clipMask, passEntity ) ) {

				// [EN] Original comment: "set the next state to the state at the moment of impact": collision.endpos/endAxis is the pose where the sweep hit.
				// [RU] Перевод оригинального комментария: «задаём следующее состояние равным состоянию на момент удара»: collision.endpos/endAxis — поза, где свип во что-то попал.
				// set the next state to the state at the moment of impact
				body->next->worldOrigin = collision.endpos;
				body->next->worldAxis = collision.endAxis;

				// [EN] Original comment: "add collision to the list": grow the list by one element (SetNum keeps capacity and default-constructs the entry) and store the trace and the body pointer.
				// [RU] Перевод оригинального комментария: «добавляем столкновение в список»: увеличиваем список на элемент (SetNum сохраняет ёмкость и создаёт запись по умолчанию) и сохраняем трассировку и указатель на тело.
				// add collision to the list
				index = collisions.Num();
				collisions.SetNum( index + 1, false );
				collisions[index].trace = collision;
				collisions[index].body = body;
			}

	// [EN] Disabled debug block (#ifdef TEST_COLLISION_DETECTION): would re-check whether the corrected next pose is still inside solid (local "bah" would be a debugger breakpoint anchor).
	// [RU] Отключённый отладочный блок (#ifdef TEST_COLLISION_DETECTION): перепроверял бы, находится ли исправленная следующая поза всё ещё внутри solid (локальная «bah» — якорь для точки останова в отладчике).
#ifdef TEST_COLLISION_DETECTION
			if ( gameLocal.clip.Contents( body->next->worldOrigin, body->clipModel,
														body->next->worldAxis, body->clipMask, passEntity ) ) {
				if ( !startsolid ) {
					int bah = 1;
				}
			}
#endif
		}

		// [EN] Relink the body's clip model at its next pose (owner = self, id = original clip model id) for EVERY body with a loop iteration, including bodies with clipMask == 0 or without collision. Link() unlinks and re-inserts the model into the world collision grid; this also restores models that SetupCollisionForBody may have disabled/enabled for self-collision.
		// [RU] Перепривязываем клип-модель тела к следующей позе (владелец = self, id = исходный id клип-модели) для КАЖДОГО тела, включая тела с clipMask == 0 и без столкновений. Link() отвязывает и заново вставляет модель в мировую сетку столкновений; заодно это приводит в порядок модели, которые SetupCollisionForBody мог включать/выключать для самоколлизии.
		body->clipModel->Link( gameLocal.clip, self, body->clipModel->GetId(), body->next->worldOrigin, body->next->worldAxis );
	}
}

/*
================
idPhysics_AF::EvaluateContacts
================
*/
/*
====================
[EN] EvaluateContacts: rebuilds the per-frame contact list (idPhysics_Base::contacts) and the parallel contactBodies list (body index for every contacts[] entry) for this frame.
     Steps:
       1. EvaluateBodies(current.lastTimeStep) refreshes each body's world-space spatial inertia and zeroes auxForce.
       2. ClearContacts() unregisters the previous contacts from touched entities and empties contacts; contactBodies is emptied too.
       3. If collision is disabled (enableCollision == false) returns false.
       4. For each body with a non-zero clipMask: SetupCollisionForBody() prepares clip models and returns passEntity; then a search direction is predicted: dir = spatialVelocity + dt * M^-1 * externalForce (how the body would move during this step); its linear and angular halves are normalised in place; idClip::Contacts() finds up to 10 contacts within 2.0 units along that direction.
       5. Duplicate filter (the active "#if 1" branch): a candidate contact is dropped if an existing contact between the same body pair is closer than 2.0 units to it; a candidate is also dropped when the same pair already has 3 contacts with nearly parallel normals (|dot| > 0.9). Purpose (original comment): merge nearby contacts between the same bodies and allow at most three planar contacts per pair, keeping the LCP small and stable. The "#else" branch (append every contact) is dead code.
       6. AddContactEntitiesForContacts() tells the touched entities that they are in contact with this physics object.
     @return [EN] true if at least one contact was found (contacts list non-empty), false otherwise.
             [RU] true, если найден хотя бы один контакт (список contacts не пуст), иначе false.
     Notes: the pair comparison assumes that an AF body's clip model id equals its index in bodies[] (true because clip models are created with the body index as id); contacts with the world have id = 0 and entityNum = ENTITYNUM_WORLD. Contact entries in contacts[] keep the hit entity's clip model id in .id and entityNum in .entityNum.
[RU] EvaluateContacts: заново строит покадровый список контактов (idPhysics_Base::contacts) и параллельный список contactBodies (индекс тела для каждой записи contacts[]) на этот кадр.
     Шаги:
       1. EvaluateBodies(current.lastTimeStep) обновляет пространственную инерцию тел в мировых координатах и обнуляет auxForce.
       2. ClearContacts() снимает регистрацию предыдущих контактов у затронутых сущностей и очищает contacts; contactBodies тоже очищается.
       3. Если столкновения отключены (enableCollision == false) — возвращаем false.
       4. Для каждого тела с ненулевым clipMask: SetupCollisionForBody() готовит клип-модели и возвращает passEntity; затем предсказывается направление поиска: dir = spatialVelocity + dt * M^-1 * externalForce (как тело сдвинулось бы за этот шаг); его линейная и угловая половины нормируются на месте; idClip::Contacts() находит до 10 контактов в пределах 2.0 юнита вдоль этого направления.
       5. Фильтр дубликатов (активная ветка «#if 1»): кандидат отбрасывается, если между той же парой тел уже есть контакт ближе 2.0 юнита к нему; кандидат также отбрасывается, если у пары уже есть 3 контакта с почти параллельными нормалями (|dot| > 0.9). Цель (оригинальный комментарий): объединить близкие контакты одной пары и допустить не более трёх плоских контактов на пару, чтобы LCP оставалась маленькой и устойчивой. Ветка «#else» (добавлять все контакты) — мёртвый код.
       6. AddContactEntitiesForContacts() сообщает затронутым сущностям, что они касаются этого физического объекта.
     Примечания: сравнение пар предполагает, что id клип-модели тела AF равен его индексу в bodies[] (так и есть: клип-модели создаются с id = индекс тела); у контактов с миром id = 0 и entityNum = ENTITYNUM_WORLD. Записи contacts[] хранят id клип-модели задетой сущности в .id и номер сущности в .entityNum.
====================
*/
bool idPhysics_AF::EvaluateContacts( void ) {
	// [EN] Locals: i body loop index; j candidate contact loop index; k existing-contact loop index; numContacts = number of contacts returned by idClip::Contacts for this body (<= 10); numBodyContacts = counter of existing near-parallel contacts between the same body pair; body = current body; contactInfo[10] = stack buffer receiving up to 10 contactInfo_t results; passEntity = entity to ignore; dir = 6-vector (idVecX of size 6 backed by stack memory): SubVec3(0) predicted linear velocity, SubVec3(1) angular velocity (normalised, but idClip::Contacts only uses SubVec3(0)).
	// [RU] Локальные переменные: i — индекс цикла по телам; j — индекс цикла по контактам-кандидатам; k — индекс цикла по уже накопленным контактам; numContacts — число контактов, вернувшихся из idClip::Contacts для этого тела (<= 10); numBodyContacts — счётчик уже накопленных почти параллельных контактов той же пары тел; body — текущее тело; contactInfo[10] — стековый буфер до 10 результатов contactInfo_t; passEntity — игнорируемая сущность; dir — 6-вектор (idVecX размера 6 на стековой памяти): SubVec3(0) — предсказанная линейная скорость, SubVec3(1) — угловая скорость (нормируется, но idClip::Contacts использует только SubVec3(0)).
	int i, j, k, numContacts, numBodyContacts;
	idAFBody *body;
	contactInfo_t contactInfo[10];
	idEntity *passEntity;
	// [EN] dir is an idVecX of 6 floats whose storage comes from the stack (VECX_ALLOCA(6)); used as the direction/distance descriptor of the Contacts query.
	// [RU] dir — idVecX из 6 float, память под который берётся со стека (VECX_ALLOCA(6)); используется как описание направления/дистанции в запросе Contacts.
	idVecX dir( 6, VECX_ALLOCA( 6 ) );

	// [EN] Original comment: "evaluate bodies" — recompute world-space spatial inertia (needed by InverseWorldSpatialInertiaMultiply below) using the step length saved by Evaluate().
	// [RU] Перевод оригинального комментария: «вычисляем данные тел» — пересчитываем пространственную инерцию в мире (нужна для InverseWorldSpatialInertiaMultiply ниже), используя длину шага, сохранённую в Evaluate().
	// evaluate bodies
	EvaluateBodies( current.lastTimeStep );

	// [EN] Original comment: "remove all existing contacts" — unregisters touched entities and clears the idPhysics_Base contact list.
	// [RU] Перевод оригинального комментария: «удаляем все существующие контакты» — снимаем регистрацию с затронутых сущностей и очищаем список контактов idPhysics_Base.
	// remove all existing contacts
	ClearContacts();

	// [EN] Empty the parallel body-index list (capacity kept) so it stays aligned with contacts[].
	// [RU] Очищаем параллельный список индексов тел (ёмкость сохраняется), чтобы он оставался согласован с contacts[].
	contactBodies.SetNum( 0, false );

	// [EN] Collision disabled: return "no contacts" immediately (contacts is already empty at this point).
	// [RU] Столкновения отключены: сразу возвращаем «контактов нет» (contacts к этому моменту уже пуст).
	if ( !enableCollision ) {
		return false;
	}

	// [EN] Original comment: "find all the contacts".
	// [RU] Перевод оригинального комментария: «находим все контакты».
	// find all the contacts
	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

	// [EN] clipMask 0 = this body collides with nothing; skip it.
	// [RU] clipMask 0 = тело ни с чем не сталкивается; пропускаем.
		if ( body->clipMask == 0 ) {
			continue;
		}

	// [EN] Configure clip models for self-collision and get the entity that must be ignored.
	// [RU] Настраиваем клип-модели для самоколлизии и получаем игнорируемую сущность.
		passEntity = SetupCollisionForBody( body );

	// [EN] dir = M^-1 * current->externalForce : accelerations produced by external forces (except gravity, which is added at the end of Evaluate and sits in externalForce too, see AddGravity) acting on the body.
	// [RU] dir = M^-1 * current->externalForce : ускорения от внешних сил (включая гравитацию, которая добавляется в конце Evaluate в externalForce, см. AddGravity), действующих на тело.
		body->InverseWorldSpatialInertiaMultiply( dir, body->current->externalForce.ToFloatPtr() );
	// [EN] dir = spatialVelocity + dt * dir : first-order prediction of the body's velocity this step (used only as search direction/distance for Contacts, depth is fixed 2.0 below).
	// [RU] dir = spatialVelocity + dt * dir : предсказание скорости тела на этот шаг в первом приближении (используется лишь как направление/дистанция поиска Contacts, глубина ниже фиксирована 2.0).
		dir.SubVec6(0) = body->current->spatialVelocity + current.lastTimeStep * dir.SubVec6(0);
	// [EN] Normalize the linear part (SubVec3(0)) to a unit direction; returns the old length but the result is ignored.
	// [RU] Нормируем линейную часть (SubVec3(0)) в единичное направление; старая длина возвращается, но результат игнорируется.
		dir.SubVec3(0).Normalize();
	// [EN] Normalize the angular part too (currently unused by idClip::Contacts, which only reads SubVec3(0) of dir).
	// [RU] Нормируем и угловую часть (сейчас idClip::Contacts её не использует, читая только SubVec3(0) у dir).
		dir.SubVec3(1).Normalize();

	// [EN] idClip::Contacts(contacts, maxContacts=10, start=body origin, dir, depth=2.0f, clipModel, worldAxis, clipMask, passEntity): returns contacts of the trace model shifted up to 2.0 units along dir. The trailing inline comment "//CONTACT_EPSILON" is an original leftover (the old constant name).
	// [RU] idClip::Contacts(contacts, maxContacts=10, start=origin тела, dir, depth=2.0f, clipModel, worldAxis, clipMask, passEntity): возвращает контакты trace-модели, сдвинутой до 2.0 юнита вдоль dir. Оригинальный комментарий в конце строки «//CONTACT_EPSILON» — остаток старого имени константы.
		numContacts = gameLocal.clip.Contacts( contactInfo, 10, body->current->worldOrigin, dir.SubVec6(0), 2.0f, //CONTACT_EPSILON,
						body->clipModel, body->current->worldAxis, body->clipMask, passEntity );

	// [EN] "#if 1": the merging/filtering branch below is the active original code; "#else" branch is dead.
	// [RU] «#if 1»: ветка объединения/фильтрации ниже — активный оригинальный код; ветка «#else» — мёртвая.
#if 1
	// [EN] Original comments: "merge nearby contacts between the same bodies" and "and assure there are at most three planar contacts between any pair of bodies".
	// [RU] Перевод оригинальных комментариев: «объединяем близкие контакты между одними и теми же телами» и «и гарантируем не более трёх плоских контактов между любой парой тел».
		// merge nearby contacts between the same bodies
		// and assure there are at most three planar contacts between any pair of bodies
		// [EN] For each candidate contact j returned for body i.
		// [RU] Для каждого контакта-кандидата j, полученного для тела i.
		for ( j = 0; j < numContacts; j++ ) {

			// [EN] Number of already-accepted contacts of this body pair with a nearly parallel normal (|dot| > 0.9); limited to 3 below.
			// [RU] Число уже принятых контактов этой пары тел с почти параллельной нормалью (|dot| > 0.9); ниже ограничено тремя.
			numBodyContacts = 0;
			// [EN] Walk all accepted contacts so far; k ends == contacts.Num() if the loop completes without a "break" (i.e. the candidate is not a duplicate).
			// [RU] Идём по всем уже принятым контактам; если цикл завершился без «break» (кандидат не дубликат), то k == contacts.Num().
			for ( k = 0; k < contacts.Num(); k++ ) {
				// [EN] Same other entity as the existing contact.
				// [RU] Та же самая другая сущность, что и у существующего контакта.
				if ( contacts[k].entityNum == contactInfo[j].entityNum ) {
				// [EN] Same body pair in either order: existing contact k was generated by AF body contactBodies[k] against clip model contacts[k].id, candidate j is generated by AF body i against clip model contactInfo[j].id. The first alternative is the reversed-order check; it relies on the convention clip model id == body index for AF bodies (kept as in the original).
				// [RU] Одна и та же пара тел в любом порядке: существующий контакт k порождён телом AF contactBodies[k] против клип-модели contacts[k].id, кандидат j — телом i против клип-модели contactInfo[j].id. Первая альтернатива — проверка обратного порядка; опирается на соглашение «id клип-модели == индекс тела» для тел AF (оставлено как в оригинале).
					if ( ( contacts[k].id == i && contactInfo[j].id == contactBodies[k] ) ||
							( contactBodies[k] == i && contacts[k].id == contactInfo[j].id ) ) {

						// [EN] Duplicate (nearby) contact of the same pair: closer than 2.0 units to an already accepted contact point -> break out of the k loop so k < contacts.Num() and the candidate is skipped below.
						// [RU] Дубликат (близкий контакт) той же пары: ближе 2.0 юнита к уже принятой точке контакта -> выходим из цикла по k, так что k < contacts.Num() и кандидат ниже пропускается.
						if ( ( contacts[k].point - contactInfo[j].point ).LengthSqr() < Square( 2.0f ) ) {
							break;
						}
						// [EN] Count contacts of this pair whose normals are nearly parallel (|dot| > 0.9, i.e. same planar face).
						// [RU] Считаем контакты этой пары с почти параллельными нормалями (|dot| > 0.9, т.е. одна плоская грань).
						if ( idMath::Fabs( contacts[k].normal * contactInfo[j].normal ) > 0.9f ) {
							numBodyContacts++;
						}
					}
				}
			}

			// [EN] Accept the candidate only if the loop completed (k >= contacts.Num() — not a duplicate) and fewer than 3 near-parallel contacts already exist for the pair. Accepted contact is appended to contacts[] and body index i to contactBodies[].
			// [RU] Принимаем кандидата, только если цикл завершился (k >= contacts.Num() — не дубликат) и у пары ещё меньше 3 почти параллельных контактов. Принятый контакт дописывается в contacts[], а индекс тела i — в contactBodies[].
			if ( k >= contacts.Num() && numBodyContacts < 3 ) {
				contacts.Append( contactInfo[j] );
				contactBodies.Append( i );
			}
		}

	// [EN] Dead "#else" branch (kept from the original): simply appends every returned contact without any merging/filtering.
	// [RU] Мёртвая ветка «#else» (оставлена из оригинала): просто добавляет все полученные контакты без объединения/фильтрации.
#else

		for ( j = 0; j < numContacts; j++ ) {
			contacts.Append( contactInfo[j] );
			contactBodies.Append( i );
		}
#endif

	}

	// [EN] Register this physics object on every entity present in contacts[] (except self) so those entities know they are touched (see idPhysics_Base::AddContactEntitiesForContacts).
	// [RU] Регистрируем этот физический объект на каждой сущности из contacts[] (кроме себя), чтобы сущности знали, что их касаются (см. idPhysics_Base::AddContactEntitiesForContacts).
	AddContactEntitiesForContacts();

	// [EN] Non-empty contacts list means contacts were found (the function returns true).
	// [RU] Непустой список contacts означает, что контакты найдены (функция возвращает true).
	return ( contacts.Num() != 0 );
}

/*
================
idPhysics_AF::SetupContactConstraints
================
*/
/*
====================
[EN] SetupContactConstraints: makes contactConstraints contain exactly one idAFConstraint_Contact object per entry of contacts[] (in the same order, so entry i corresponds to contacts[i] and contactBodies[i]) and initialises each one for this frame's contact data.
     AssureSizeAlloc(n, allocator) grows the pointer list when needed by allocating new idAFConstraint_Contact objects (they are kept and reused on later frames); SetNum(n, false) then sets the visible count without allocating.
     For each contact i: contactConstraints[i]->physics = this; if the contact is with our own entity (contacts[i].entityNum == self->entityNumber — self-collision inside this AF), the second body is bodies[contacts[i].id] (the hit clip model id is the body index); otherwise body2 = NULL (contact with the world or a foreign entity, which the contact constraint treats as a static, non-moving surface).
[RU] SetupContactConstraints: приводит contactConstraints к ровно одному объекту idAFConstraint_Contact на каждую запись contacts[] (в том же порядке: элемент i соответствует contacts[i] и contactBodies[i]) и инициализирует каждый из них данными контакта этого кадра.
     AssureSizeAlloc(n, allocator) при необходимости расширяет список указателей, выделяя новые объекты idAFConstraint_Contact (они сохраняются и переиспользуются в следующих кадрах); затем SetNum(n, false) задаёт видимое количество без нового выделения.
     Для каждого контакта i: contactConstraints[i]->physics = this; если контакт с нашей же сущностью (contacts[i].entityNum == self->entityNumber — самоколлизия внутри этого AF), вторым телом становится bodies[contacts[i].id] (id задетой клип-модели = индекс тела); иначе body2 = NULL (контакт с миром или чужой сущностью, которую контактное ограничение считает неподвижной поверхностью).
====================
*/
void idPhysics_AF::SetupContactConstraints( void ) {
	// [EN] Local: i is the contact loop index.
	// [RU] Локальная переменная: i — индекс цикла по контактам.
	int i;

	// [EN] Original comment: "make sure enough contact constraints are allocated". idListNewElement<idAFConstraint_Contact> is the element factory used by idList when it must create new entries.
	// [RU] Перевод оригинального комментария: «убеждаемся, что выделено достаточно контактных ограничений». idListNewElement<idAFConstraint_Contact> — фабрика элементов, которую idList использует при создании новых записей.
	// make sure enough contact constraints are allocated
	contactConstraints.AssureSizeAlloc( contacts.Num(), idListNewElement<idAFConstraint_Contact> );
	contactConstraints.SetNum( contacts.Num(), false );

	// [EN] Original comment: "setup contact constraints".
	// [RU] Перевод оригинального комментария: «настраиваем контактные ограничения».
	// setup contact constraints
	for ( i = 0; i < contacts.Num(); i++ ) {
		// [EN] Original comment: "add contact constraint".
		// [RU] Перевод оригинального комментария: «добавляем контактное ограничение».
		// add contact constraint
		contactConstraints[i]->physics = this;
		// [EN] Other entity is the AF's own entity -> self-collision: second body is the hit AF body (contactInfo.id is its clip model id = body index). Note: no bounds check on contacts[i].id is done in the original code.
		// [RU] Другая сущность — это сущность самого AF -> самоколлизия: второе тело — задетое тело AF (id клип-модели = индекс тела). Примечание: проверки диапазона для contacts[i].id в оригинале нет.
		if ( contacts[i].entityNum == self->entityNumber ) {
			contactConstraints[i]->Setup( bodies[contactBodies[i]], bodies[ contacts[i].id ], contacts[i] );
		}
		// [EN] Contact with the world or a foreign entity: body2 = NULL makes the other side immovable from the contact constraint's point of view (its velocity/mass are treated as zero).
		// [RU] Контакт с миром или чужой сущностью: body2 = NULL делает вторую сторону неподвижной с точки зрения контактного ограничения (её скорость/масса считаются нулевыми).
		else {
			contactConstraints[i]->Setup( bodies[contactBodies[i]], NULL, contacts[i] );
		}
	}
}

/*
================
idPhysics_AF::ApplyContactForces
================
*/
/*
====================
[EN] ApplyContactForces: intentionally empty in the original code — the entire body is disabled with "#if 0".
     The disabled block would loop over contactConstraints and, for contacts without a second body (body2 == NULL), look up the other entity and call ent->AddForce(self, contact.id, contact.point, force) with `force` explicitly zeroed — so even if enabled it would apply no force. Real contact forces are transmitted through the contact constraints solved in the LCP (AuxiliaryForces) and, for the other entity, via CollisionImpulse()/Collide().
     No parameters, no return value, no side effects.
[RU] ApplyContactForces: намеренно пустая функция в оригинале — всё тело отключено через «#if 0».
     Отключённый блок перебирал бы contactConstraints и для контактов без второго тела (body2 == NULL) находил бы другую сущность и вызывал ent->AddForce(self, contact.id, contact.point, force) с явно обнулённым `force` — т.е. даже при включении не приложил бы никакой силы. Реальные контактные силы передаются через контактные ограничения, решаемые в LCP (AuxiliaryForces), а другой сущности — через CollisionImpulse()/Collide().
     Параметров и возвращаемого значения нет, побочных эффектов нет.
====================
*/
void idPhysics_AF::ApplyContactForces( void ) {
	// [EN] Disabled original block (#if 0): its locals i (loop index), ent (other entity), force (always zero) and the loop-local reference `contact` (const contactInfo_t& of the constraint) exist only in this dead code.
	// [RU] Отключённый оригинальный блок (#if 0): его локальные переменные i (индекс цикла), ent (другая сущность), force (всегда ноль) и ссылка внутри цикла `contact` (const contactInfo_t& ограничения) существуют только в этом мёртвом коде.
#if 0
	// [EN] Dead locals: i = contact constraint index; ent = entity found from contact.entityNum; force = force vector, zeroed and never filled.
	// [RU] Мёртвые локальные переменные: i — индекс контактного ограничения; ent — сущность из contact.entityNum; force — вектор силы, обнуляется и ничем не заполняется.
	int i;
	idEntity *ent;
	idVec3 force;

	for ( i = 0; i < contactConstraints.Num(); i++ ) {
		if ( contactConstraints[i]->body2 != NULL ) {
			continue;
		}
		// [EN] Dead local reference: the contact info of the current contact constraint.
		// [RU] Мёртвая локальная ссылка: данные контакта текущего контактного ограничения.
		const contactInfo_t &contact = contactConstraints[i]->GetContact();
		ent = gameLocal.entities[contact.entityNum];
		if ( !ent ) {
			continue;
		}
		force.Zero();
		ent->AddForce( self, contact.id, contact.point, force );
	}
#endif
}

/*
================
idPhysics_AF::ClearExternalForce
================
*/
/*
====================
[EN] ClearExternalForce: zeroes the externalForce vector (6 components: linear force in SubVec3(0) + torque in SubVec3(1)) of BOTH the current and the next state of every body. Called in Evaluate() after Evolve(): external forces must be re-applied every frame (script AddForce, AAS/af motors, etc.), and the gravity is re-added at the end of the same Evaluate() by AddGravity(). Without this clear the forces would accumulate forever.
     No parameters, no return value.
[RU] ClearExternalForce: обнуляет вектор externalForce (6 компонент: линейная сила в SubVec3(0) + момент в SubVec3(1)) у ОБОИХ состояний (current и next) каждого тела. Вызывается в Evaluate() после Evolve(): внешние силы должны прикладываться заново каждый кадр (AddForce из скрипта, моторы AAS/af и т.п.), а гравитация заново добавляется в конце того же Evaluate() функцией AddGravity(). Без этой очистки силы накапливались бы бесконечно.
     Параметров и возвращаемого значения нет.
====================
*/
void idPhysics_AF::ClearExternalForce( void ) {
	// [EN] Locals: i body loop index; body current body pointer.
	// [RU] Локальные переменные: i — индекс цикла по телам; body — указатель на текущее тело.
	int i;
	idAFBody *body;

	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

		// [EN] Original comment: "clear external force" — zero both state buffers so the stale next buffer cannot leak a previous force after SwapStates().
		// [RU] Перевод оригинального комментария: «очищаем внешнюю силу» — обнуляем оба буфера состояния, чтобы устаревший буфер next не перенёс старую силу после SwapStates().
		// clear external force
		body->current->externalForce.Zero();
		body->next->externalForce.Zero();
	}
}

/*
================
idPhysics_AF::AddGravity
================
*/
/*
====================
[EN] AddGravity: adds the gravitational force mass * gravityVector to the linear part (SubVec3(0)) of every body's current->externalForce. gravityVector is the world-space gravity acceleration owned by the physics base class (taken from the map's world gravity, in Doom 3 typically (0, 0, -1066) units/s^2); multiplying by the body mass gives a force. No torque is added because gravity acts at the center of mass.
     Only current->externalForce is modified (not next). Called at the end of Evaluate() so gravity is already present for the next frame, and from Activate() when the figure wakes up from rest.
     No parameters, no return value. Quirk: it adds to whatever is already in externalForce (callers rely on ClearExternalForce() having zeroed it before).
[RU] AddGravity: добавляет гравитационную силу mass * gravityVector в линейную часть (SubVec3(0)) поля current->externalForce каждого тела. gravityVector — ускорение свободного падения в мировых координатах из базового класса физики (берётся из гравитации мира карты, в Doom 3 обычно (0, 0, -1066) юнитов/с^2); умножение на массу тела даёт силу. Момент не добавляется, т.к. гравитация действует в центре масс.
     Меняется только current->externalForce (не next). Вызывается в конце Evaluate(), чтобы гравитация уже была на следующий кадр, и из Activate() при пробуждении фигуры из покоя.
     Параметров и возвращаемого значения нет. Странность: прибавляет к тому, что уже лежит в externalForce (вызывающие полагаются на то, что ClearExternalForce() обнулил его заранее).
====================
*/
void idPhysics_AF::AddGravity( void ) {
	// [EN] Locals: i body loop index; body current body pointer.
	// [RU] Локальные переменные: i — индекс цикла по телам; body — указатель на текущее тело.
	int i;
	idAFBody *body;

	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];
		// [EN] Original comment: "add gravitational force".
		// [RU] Перевод оригинального комментария: «добавляем гравитационную силу».
		// add gravitational force
		// [EN] force = m * g added to the linear half of the external spatial force (no torque: gravity is applied at the center of mass, so no lever arm).
		// [RU] force = m * g прибавляется к линейной половине внешней пространственной силы (без момента: гравитация приложена в центре масс, плеча нет).
		body->current->externalForce.SubVec3( 0 ) += body->mass * gravityVector;
	}
}

/*
================
idPhysics_AF::SwapStates
================
*/
/*
====================
[EN] SwapStates: swaps the current and next state pointers of every body (body->current <-> body->next). The AF solver double-buffers each body's state (idAFBody::state[2]): "current" is the state the constraints were evaluated for and that Evolve() integrated from, "next" receives the integrated result. After swapping, the freshly computed state becomes current and the old current buffer becomes next, ready to be overwritten in the following step. Both pointers always point into the body's own state[] array.
     No parameters, no return value. Side effect: after the swap the new "next" buffer holds stale pose/velocity/externalForce data from two steps ago until overwritten.
[RU] SwapStates: меняет местами указатели current и next у каждого тела (body->current <-> body->next). Решатель AF использует двойную буферизацию состояния тела (idAFBody::state[2]): «current» — состояние, для которого строились ограничения и из которого интегрировал Evolve(), «next» принимает проинтегрированный результат. После обмена свежевычисленное состояние становится current, а старый буфер current — next и будет перезаписан на следующем шаге. Оба указателя всегда указывают внутрь собственного массива state[] тела.
     Параметров и возвращаемого значения нет. Побочный эффект: после обмена новый буфер «next» хранит устаревшие позу/скорость/externalForce двухшаговой давности, пока не будет перезаписан.
====================
*/
void idPhysics_AF::SwapStates( void ) {
	// [EN] Locals: i body loop index; body current body; swap temporary pointer used to exchange the two state pointers.
	// [RU] Локальные переменные: i — индекс цикла по телам; body — текущее тело; swap — временный указатель для обмена двух указателей состояния.
	int i;
	idAFBody *body;
	AFBodyPState_t *swap;

	for ( i = 0; i < bodies.Num(); i++ ) {

		body = bodies[i];

		// [EN] Original comment: "swap the current and next state for next simulation step".
		// [RU] Перевод оригинального комментария: «меняем местами текущее и следующее состояния для следующего шага симуляции».
		// swap the current and next state for next simulation step
		swap = body->current;
		body->current = body->next;
		body->next = swap;
	}
}

/*
================
idPhysics_AF::UpdateClipModels
================
*/
/*
====================
[EN] UpdateClipModels: relinks every body's clip model at the body's CURRENT world pose (body->current->worldOrigin / worldAxis) using the model's existing id. Link() re-inserts the model into the world collision grid, so this synchronises the collision world after the bodies were moved/teleported or a state was restored (e.g. after Restore() or SetOrigin/SetAxis on the AF). The function moves nothing itself and does not touch velocities.
     No parameters, no return value.
[RU] UpdateClipModels: перепривязывает клип-модель каждого тела к ТЕКУЩЕЙ мировой позе тела (body->current->worldOrigin / worldAxis), используя существующий id модели. Link() заново вставляет модель в мировую сетку столкновений, синхронизируя мир столкновений после перемещения/телепортации тел или восстановления состояния (например, после Restore() либо SetOrigin/SetAxis у AF). Сама функция ничего не двигает и скорости не меняет.
     Параметров и возвращаемого значения нет.
====================
*/
void idPhysics_AF::UpdateClipModels( void ) {
	// [EN] Locals: i body loop index; body current body pointer.
	// [RU] Локальные переменные: i — индекс цикла по телам; body — указатель на текущее тело.
	int i;
	idAFBody *body;

	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];
		// [EN] Relink at the current pose with owner self; GetId() returns the clip model id assigned at creation (the body index), which contact bookkeeping relies on.
		// [RU] Перепривязываем к текущей позе с владельцем self; GetId() возвращает id клип-модели, назначенный при создании (индекс тела), на который опирается учёт контактов.
		body->clipModel->Link( gameLocal.clip, self, body->clipModel->GetId(), body->current->worldOrigin, body->current->worldAxis );
	}
}

/*
================
idPhysics_AF::SetSuspendSpeed
================
*/
/*
====================
[EN] SetSuspendSpeed: sets the per-body linear/angular velocity limits below which the figure is considered slow enough to fall asleep (checked against the squared lengths in TestIfAtRest()). Values come from script (idAF::SetSuspendSpeed).
     @param velocity [EN] idVec2: velocity[0] = linear speed limit (world units/s), velocity[1] = angular speed limit (rad/s). The test rejects rest while speed^2 > limit^2, so a value of 0 accepts only exactly zero speed. Defaults: SUSPEND_LINEAR_VELOCITY = 10, SUSPEND_ANGULAR_VELOCITY = 15.
                     [RU] idVec2: velocity[0] — предел линейной скорости (мировые юниты/с), velocity[1] — предел угловой скорости (рад/с). Проверка не даёт уснуть, пока speed^2 > limit^2, поэтому 0 допускает только строго нулевую скорость. По умолчанию: SUSPEND_LINEAR_VELOCITY = 10, SUSPEND_ANGULAR_VELOCITY = 15.
     @param acceleration [EN] idVec2: acceleration[0] = linear acceleration limit (units/s^2), acceleration[1] = angular acceleration limit (rad/s^2), compared with body->acceleration left by the last Evolve() step. Defaults come from SUSPEND_LINEAR_ACCELERATION (note: Init() copies the linear constant into both components in the original code).
                        [RU] idVec2: acceleration[0] — предел линейного ускорения (юниты/с^2), acceleration[1] — предел углового ускорения (рад/с^2), сравниваются с body->acceleration, оставшимся от последнего шага Evolve(). Значения по умолчанию берутся из SUSPEND_LINEAR_ACCELERATION (в оригинале Init() копирует линейную константу в обе компоненты).
[RU] SetSuspendSpeed: задаёт предельные линейную/угловую скорости тела, ниже которых фигура считается достаточно медленной для засыпания (проверяются квадраты длин в TestIfAtRest()). Значения приходят из скрипта (idAF::SetSuspendSpeed).
     Побочные эффекты: записывает suspendVelocity и suspendAcceleration (временные пороги для TestIfAtRest()).
====================
*/
void idPhysics_AF::SetSuspendSpeed( const idVec2 &velocity, const idVec2 &acceleration ) {
	this->suspendVelocity = velocity;
	this->suspendAcceleration = acceleration;
}

/*
================
idPhysics_AF::SetSuspendTime
================
*/
/*
====================
[EN] SetSuspendTime: sets the minimum and maximum active-time limits (in seconds) used by TestIfAtRest().
     @param minTime [EN] if > 0, the figure is never put to rest before this many seconds of active simulation time have passed (stored in minMoveTime). Default MIN_MOVE_TIME = -1 (disabled).
                    [RU] если > 0 — фигуру нельзя усыпить раньше, чем пройдёт столько секунд активного времени симуляции (хранится в minMoveTime). По умолчанию MIN_MOVE_TIME = -1 (выключено).
     @param maxTime [EN] if > 0, the figure is forced to rest after this many seconds of active simulation time (stored in maxMoveTime). Default MAX_MOVE_TIME = -1 (disabled).
                    [RU] если > 0 — фигура принудительно усыпляется после стольких секунд активного времени симуляции (хранится в maxMoveTime). По умолчанию MAX_MOVE_TIME = -1 (выключено).
[RU] SetSuspendTime: задаёт минимальный и максимальный пределы активного времени (в секундах), используемые в TestIfAtRest().
     Побочные эффекты: записывает minMoveTime и maxMoveTime.
====================
*/
void idPhysics_AF::SetSuspendTime( const float minTime, const float maxTime ) {
	this->minMoveTime = minTime;
	this->maxMoveTime = maxTime;
}

/*
================
idPhysics_AF::SetSuspendTolerance
================
*/
/*
====================
[EN] SetSuspendTolerance: configures the "hardly moving" test of TestIfAtRest(): the sampling window length and the maximum pose change any body may show during that window and still be considered motionless.
     @param noMoveTime [EN] length of the sampling window in seconds (member noMoveTime; default NO_MOVE_TIME = 1.0).
                       [RU] длительность окна измерения в секундах (член noMoveTime; по умолчанию NO_MOVE_TIME = 1.0).
     @param noMoveTranslation [EN] maximum translation of any body during the window, in world units, still considered "no movement" (default NO_MOVE_TRANSLATION_TOLERANCE = 10.0).
                              [RU] максимальное перемещение любого тела за окно в мировых юнитах, ещё считающееся «нет движения» (по умолчанию NO_MOVE_TRANSLATION_TOLERANCE = 10.0).
     @param noMoveRotation [EN] maximum rotation of any body during the window, in degrees, still considered "no movement" (compared with idRotation::GetAngle(), which returns degrees; default NO_MOVE_ROTATION_TOLERANCE = 10.0).
                           [RU] максимальный поворот любого тела за окно в градусах, ещё считающийся «нет движения» (сравнивается с idRotation::GetAngle(), возвращающим градусы; по умолчанию NO_MOVE_ROTATION_TOLERANCE = 10.0).
[RU] SetSuspendTolerance: настраивает проверку «почти не движется» в TestIfAtRest(): длину окна измерения и максимальное изменение позы любого тела за это окно, при котором фигура ещё считается неподвижной.
     Побочные эффекты: записывает одноимённые члены noMoveTime, noMoveTranslation, noMoveRotation.
====================
*/
void idPhysics_AF::SetSuspendTolerance( const float noMoveTime, const float noMoveTranslation, const float noMoveRotation ) {
	this->noMoveTime = noMoveTime;
	this->noMoveTranslation = noMoveTranslation;
	this->noMoveRotation = noMoveRotation;
}

/*
================
idPhysics_AF::SetTimeScaleRamp
================
*/
/*
====================
[EN] SetTimeScaleRamp: defines a time window [start, end] (game time in seconds, compared with MS2SEC(endTimeMSec) in Evaluate()) during which the simulation step is linearly scaled from 0 (at start) to the full step (at end): timeStep = dt * (now - start) / (end - start). While the window is active it overrides both cvar af_timeScale and the member timeScale. The default (0, 0) makes the window empty and disables the ramp (strict start < now < end test).
     @param start [EN] ramp start time in seconds of game time.
                  [RU] время начала рампы в секундах игрового времени.
     @param end [EN] ramp end time in seconds of game time (must be > start for the ramp to have any effect).
                [RU] время окончания рампы в секундах игрового времени (должно быть > start, иначе рампа не действует).
[RU] SetTimeScaleRamp: задаёт временное окно [start, end] (игровое время в секундах, сравнивается с MS2SEC(endTimeMSec) в Evaluate()), в течение которого шаг симуляции линейно масштабируется от 0 (в start) до полного шага (в end): timeStep = dt * (now - start) / (end - start). Пока окно активно, оно перекрывает и cvar af_timeScale, и член timeScale. По умолчанию (0, 0) окно пустое и рампа выключена (строгая проверка start < now < end).
     Побочные эффекты: записывает timeScaleRampStart и timeScaleRampEnd.
====================
*/
void idPhysics_AF::SetTimeScaleRamp( const float start, const float end ) {
	timeScaleRampStart = start;
	timeScaleRampEnd = end;
}

/*
================
idPhysics_AF::SetJointFrictionDent
================
*/
/*
====================
[EN] SetJointFrictionDent: configures the joint friction "dent" envelope evaluated each frame in ApplyFriction(): the joint friction multiplier dips linearly from 1.0 at time start down to dent at the middle of the window and returns to 1.0 at time end; outside [start, end] the dent scale is 0 (= not active). Scripts use it to briefly reduce joint friction at a chosen moment (e.g. on death/impact).
     @param dent [EN] friction multiplier at the middle of the dent, dimensionless, normally 0..1 (1 = no dip).
                  [RU] множитель трения в середине «вмятины», безразмерный, обычно 0..1 (1 — без провала).
     @param start [EN] dent start time in seconds of game time.
                   [RU] время начала «вмятины» в секундах игрового времени.
     @param end [EN] dent end time in seconds of game time (end > start).
                 [RU] время окончания «вмятины» в секундах игрового времени (end > start).
[RU] SetJointFrictionDent: настраивает огибающую «вмятины» трения шарниров, вычисляемую каждый кадр в ApplyFriction(): множитель трения шарниров линейно падает с 1.0 в момент start до dent в середине окна и возвращается к 1.0 в момент end; вне [start, end] dent-масштаб равен 0 (= не активен). Скрипты используют это для кратковременного снижения трения шарниров в нужный момент (например, при смерти/ударе).
     Побочные эффекты: записывает jointFrictionDent, jointFrictionDentStart, jointFrictionDentEnd.
====================
*/
void idPhysics_AF::SetJointFrictionDent( const float dent, const float start, const float end ) {
	jointFrictionDent = dent;
	jointFrictionDentStart = start;
	jointFrictionDentEnd = end;
}

/*
================
idPhysics_AF::GetJointFrictionScale
================
*/
/*
====================
[EN] GetJointFrictionScale: returns the joint friction multiplier currently in effect, chosen by priority: (1) jointFrictionDentScale if > 0 (an active dent computed in ApplyFriction), (2) jointFrictionScale if > 0 (set from script by idAF::SetJointFrictionScale), (3) cvar af_jointFrictionScale if > 0 (default 0 = unset), (4) 1.0f (neutral). Constraint friction getters (e.g. idAFConstraint_BallAndSocketJoint::GetFriction) multiply the configured joint friction by this scale. Non-positive values of the first three candidates mean "unset".
     @return [EN] friction multiplier (1.0 = friction unchanged; 0 would mean frictionless, which the fallback chain never returns).
             [RU] множитель трения (1.0 — трение без изменений; 0 означал бы отсутствие трения, но цепочка fallback никогда его не возвращает).
[RU] GetJointFrictionScale: возвращает действующий множитель трения шарниров по приоритету: (1) jointFrictionDentScale, если > 0 (активная «вмятина», посчитанная в ApplyFriction), (2) jointFrictionScale, если > 0 (задан из скрипта через idAF::SetJointFrictionScale), (3) cvar af_jointFrictionScale, если > 0 (по умолчанию 0 = не задан), (4) 1.0f (нейтрально). Геттеры трения ограничений (например, idAFConstraint_BallAndSocketJoint::GetFriction) умножают настроенное трение шарнира на этот масштаб. Неположительные значения первых трёх кандидатов означают «не задано».
     Побочные эффекты: нет; значения member-полей меняет ApplyFriction() и сеттеры.
====================
*/
float idPhysics_AF::GetJointFrictionScale( void ) const {
	if ( jointFrictionDentScale > 0.0f ) {
		return jointFrictionDentScale;
	} else if ( jointFrictionScale > 0.0f ) {
		return jointFrictionScale;
	} else if ( af_jointFrictionScale.GetFloat() > 0.0f ) {
		return af_jointFrictionScale.GetFloat();
	}
	return 1.0f;
}

/*
================
idPhysics_AF::SetContactFrictionDent
================
*/
/*
====================
[EN] SetContactFrictionDent: same as SetJointFrictionDent but for the contact (surface) friction scale evaluated in ApplyFriction() and read by GetContactFrictionScale(). The multiplier dips linearly from 1.0 at start to dent at the window middle and back to 1.0 at end; outside [start, end] the dent scale is 0 (inactive).
     @param dent [EN] friction multiplier at the middle of the dent, dimensionless, normally 0..1.
                  [RU] множитель трения в середине «вмятины», безразмерный, обычно 0..1.
     @param start [EN] dent start time in seconds of game time.
                   [RU] время начала «вмятины» в секундах игрового времени.
     @param end [EN] dent end time in seconds of game time.
                 [RU] время окончания «вмятины» в секундах игрового времени.
[RU] SetContactFrictionDent: то же, что SetJointFrictionDent, но для масштаба контактного (поверхностного) трения, вычисляемого в ApplyFriction() и читаемого GetContactFrictionScale(). Множитель линейно падает с 1.0 в start до dent в середине окна и возвращается к 1.0 в end; вне [start, end] dent-масштаб равен 0 (не активен).
     Побочные эффекты: записывает contactFrictionDent, contactFrictionDentStart, contactFrictionDentEnd.
====================
*/
void idPhysics_AF::SetContactFrictionDent( const float dent, const float start, const float end ) {
	contactFrictionDent = dent;
	contactFrictionDentStart = start;
	contactFrictionDentEnd = end;
}

/*
================
idPhysics_AF::GetContactFrictionScale
================
*/
/*
====================
[EN] GetContactFrictionScale: returns the contact friction multiplier currently in effect, by priority: (1) contactFrictionDentScale if > 0 (active dent computed in ApplyFriction), (2) contactFrictionScale if > 0 (set from script), (3) cvar af_contactFrictionScale if > 0 (default 0 = unset), (4) 1.0f (neutral). Contact constraints multiply the surface friction by this scale when they build their friction rows (idAFConstraint_Contact::ApplyFriction / idAFConstraint_ContactFriction::Add).
     @return [EN] friction multiplier (1.0 = friction unchanged).
             [RU] множитель трения (1.0 — трение без изменений).
[RU] GetContactFrictionScale: возвращает действующий множитель контактного трения по приоритету: (1) contactFrictionDentScale, если > 0 (активная «вмятина» из ApplyFriction), (2) contactFrictionScale, если > 0 (задан из скрипта), (3) cvar af_contactFrictionScale, если > 0 (по умолчанию 0 = не задан), (4) 1.0f (нейтрально). Контактные ограничения умножают поверхностное трение на этот масштаб при построении строк трения (idAFConstraint_Contact::ApplyFriction / idAFConstraint_ContactFriction::Add).
     Побочные эффекты: нет.
====================
*/
float idPhysics_AF::GetContactFrictionScale( void ) const {
	if ( contactFrictionDentScale > 0.0f ) {
		return contactFrictionDentScale;
	} else if ( contactFrictionScale > 0.0f ) {
		return contactFrictionScale;
	} else if ( af_contactFrictionScale.GetFloat() > 0.0f ) {
		return af_contactFrictionScale.GetFloat();
	}
	return 1.0f;
}

/*
================
idPhysics_AF::TestIfAtRest
================
*/
/*
====================
[EN] TestIfAtRest: decides whether the simulation of the figure may be suspended (put to sleep) this frame. Returns true when the figure has been slow enough for long enough.
     Logic (in order):
       - already at rest (current.atRest >= 0) -> true at once;
       - current.activateTime += timeStep (seconds of active simulation since Activate());
       - minMoveTime > 0 and activateTime < minMoveTime -> false (not allowed to rest yet);
       - maxMoveTime > 0 and activateTime > maxMoveTime -> true (forced to rest now);
       - "no move" window: while current.noMoveTime == 0 a pose sample (body->atRestOrigin/atRestAxis) is taken for every body and the timer starts counting; after current.noMoveTime > noMoveTime the maximum translation^2 and the maximum rotation angle (degrees) of any body relative to the sample are measured; if both are below the tolerances (noMoveTranslation, noMoveRotation) the figure may rest -> true; otherwise the timer is reset to 0 and sampling restarts; if the window has not elapsed yet the timer keeps accumulating;
       - finally, if any body has linear/angular speed^2 or linear/angular acceleration^2 above suspendVelocity / suspendAcceleration -> false (still active); if none does -> true.
     Note: body->acceleration here is the value left by the last Evolve() step (M^-1 * totalForce).
     @param timeStep [EN] step length dt in seconds; added to current.activateTime and current.noMoveTime for time accounting only.
                     [RU] длина шага dt в секундах; прибавляется к current.activateTime и current.noMoveTime только для учёта времени.
     @return [EN] true if the figure may be put to rest this frame, false if it must keep simulating.
             [RU] true, если фигуру можно усыпить на этом кадре; false, если моделирование должно продолжаться.
     Side effects: updates current.activateTime and current.noMoveTime and refreshes the atRestOrigin/atRestAxis samples. Called from Evaluate() only when the comeToRest flag is set.
[RU] TestIfAtRest: решает, можно ли приостановить (усыпить) моделирование фигуры на этом кадре. Возвращает true, когда фигура достаточно долго была достаточно медленной.
     Логика (по порядку):
       - уже в покое (current.atRest >= 0) -> сразу true;
       - current.activateTime += timeStep (секунды активной симуляции с момента Activate());
       - minMoveTime > 0 и activateTime < minMoveTime -> false (ещё нельзя спать);
       - maxMoveTime > 0 и activateTime > maxMoveTime -> true (принудительно усыпляем);
       - окно «нет движения»: пока current.noMoveTime == 0, для каждого тела запоминается поза (body->atRestOrigin/atRestAxis) и таймер запускается; после current.noMoveTime > noMoveTime измеряются максимальный квадрат перемещения и максимальный угол поворота (в градусах) любого тела относительно снимка; если оба меньше допусков (noMoveTranslation, noMoveRotation) — фигура может уснуть -> true; иначе таймер сбрасывается в 0 и снятие снимка начинается заново; пока окно не истекло — таймер продолжает накапливаться;
       - наконец, если у какого-либо тела квадрат линейной/угловой скорости или линейного/углового ускорения больше suspendVelocity / suspendAcceleration -> false (ещё активно); если ни у одного — true.
     Примечание: body->acceleration здесь — значение, оставшееся от последнего шага Evolve() (M^-1 * totalForce).
     Побочные эффекты: обновляет current.activateTime, current.noMoveTime и снимки atRestOrigin/atRestAxis. Вызывается из Evaluate() только при установленном флаге comeToRest.
====================
*/
bool idPhysics_AF::TestIfAtRest( float timeStep ) {
	// [EN] Locals: i body loop index; translationSqr = squared translation of one body since its rest sample; maxTranslationSqr = maximum of translationSqr over all bodies; rotation = rotation angle of one body since its rest sample in DEGREES; maxRotation = maximum of rotation over all bodies; body = current body pointer.
	// [RU] Локальные переменные: i — индекс цикла по телам; translationSqr — квадрат перемещения одного тела с момента снимка; maxTranslationSqr — максимум translationSqr по телам; rotation — угол поворота одного тела с момента снимка в ГРАДУСАХ; maxRotation — максимум rotation по телам; body — указатель на текущее тело.
	int i;
	float translationSqr, maxTranslationSqr, rotation, maxRotation;
	idAFBody *body;

	// [EN] Already at rest (atRest holds the game time when the figure went to rest, >= 0): nothing to test, stay at rest.
	// [RU] Уже в покое (atRest хранит игровое время, когда фигура уснула, >= 0): проверять нечего, остаёмся в покое.
	if ( current.atRest >= 0 ) {
		return true;
	}

	// [EN] Accumulate the active simulation time since the last Activate() (seconds).
	// [RU] Накапливаем активное время симуляции с последнего Activate() (в секундах).
	current.activateTime += timeStep;

	// [EN] Original comment: "if the simulation should never be suspended before a certaint amount of time passed" (typo "certaint" in original). minMoveTime > 0 enables the minimum active time guard.
	// [RU] Перевод оригинального комментария: «если симуляцию нельзя приостанавливать раньше определённого времени» (в оригинале опечатка "certaint"). minMoveTime > 0 включает защиту минимального активного времени.
	// if the simulation should never be suspended before a certaint amount of time passed
	if ( minMoveTime > 0.0f && current.activateTime < minMoveTime ) {
		return false;
	}

	// [EN] Original comment: "if the simulation should always be suspended after a certain amount time passed". maxMoveTime > 0 enables the forced-sleep timeout.
	// [RU] Перевод оригинального комментария: «если симуляцию нужно всегда приостанавливать после определённого времени». maxMoveTime > 0 включает принудительное усыпление по таймауту.
	// if the simulation should always be suspended after a certain amount time passed
	if ( maxMoveTime > 0.0f && current.activateTime > maxMoveTime ) {
		return true;
	}

	// [EN] Original comment: "test if all bodies hardly moved over a period of time". The "no move" window compares poses sampled noMoveTime seconds apart.
	// [RU] Перевод оригинального комментария: «проверяем, почти ли не двигались все тела за промежуток времени». Окно «нет движения» сравнивает позы, снятые с интервалом noMoveTime секунд.
	// test if all bodies hardly moved over a period of time
	// [EN] "noMoveTime == 0" means no sample is in progress: take a fresh pose sample (per body atRestOrigin/atRestAxis) and start the window timer.
	// [RU] «noMoveTime == 0» означает, что снимок ещё не начат: запоминаем свежую позу (для каждого тела atRestOrigin/atRestAxis) и запускаем таймер окна.
	if ( current.noMoveTime == 0.0f ) {
		for ( i = 0; i < bodies.Num(); i++ ) {
			body = bodies[i];
			// [EN] Store each body's current world pose as the reference "rest" pose for the upcoming comparison.
			// [RU] Сохраняем текущую мировую позу каждого тела как опорную «состояние покоя» для последующего сравнения.
			body->atRestOrigin = body->current->worldOrigin;
			body->atRestAxis = body->current->worldAxis;
		}
		// [EN] Start the sampling window timer (first increment; it will be 0 again next call only if reset).
		// [RU] Запускаем таймер окна измерения (первое приращение; снова 0 он станет только после сброса).
		current.noMoveTime += timeStep;
	}
	// [EN] Window elapsed (strictly greater than noMoveTime): measure how far the bodies moved from the sample and decide.
	// [RU] Окно истекло (строго больше noMoveTime): измеряем, насколько тела ушли от снимка, и решаем.
	else if ( current.noMoveTime > noMoveTime ) {
		// [EN] Reset the window timer to 0 so the next call starts a new sampling window (also acts as a one-frame flag while measuring).
		// [RU] Сбрасываем таймер окна в 0, чтобы следующий вызов начал новое окно (пока идёт измерение, 0 служит и флагом).
		current.noMoveTime = 0.0f;
		maxTranslationSqr = 0.0f;
		maxRotation = 0.0f;
		for ( i = 0; i < bodies.Num(); i++ ) {
			body = bodies[i];

			// [EN] Squared translation distance of this body from its sampled rest origin (world units squared).
			// [RU] Квадрат перемещения этого тела от снятого начала координат (мировые юниты в квадрате).
			translationSqr = ( body->current->worldOrigin - body->atRestOrigin ).LengthSqr();
			if ( translationSqr > maxTranslationSqr ) {
				maxTranslationSqr = translationSqr;
			}
			// [EN] Rotation angle (degrees) between the sampled rest axis and the current axis: atRestAxis^T * currentAxis is the relative rotation matrix; ToRotation().GetAngle() returns degrees.
			// [RU] Угол поворота (в градусах) между снятой осью покоя и текущей осью: atRestAxis^T * currentAxis — матрица относительного поворота; ToRotation().GetAngle() возвращает градусы.
			rotation = ( body->atRestAxis.Transpose() * body->current->worldAxis ).ToRotation().GetAngle();
			if ( rotation > maxRotation ) {
				maxRotation = rotation;
			}
		}

		// [EN] Both the worst translation and the worst rotation are within the configured tolerances -> the figure is hardly moving.
		// [RU] И худшее перемещение, и худший поворот в пределах заданных допусков -> фигура почти не движется.
		if ( maxTranslationSqr < Square( noMoveTranslation ) && maxRotation < noMoveRotation ) {
			// [EN] Original comment: "hardly moved over a period of time so the articulated figure may come to rest".
			// [RU] Перевод оригинального комментария: «почти не двигалась за промежуток времени, поэтому сочленённая фигура может перейти в покой».
			// hardly moved over a period of time so the articulated figure may come to rest
			return true;
		}
	// [EN] Else: the sampling window has not elapsed yet (or was just started) — keep accumulating noMoveTime and fall through to the speed/acceleration test.
	// [RU] Иначе: окно измерения ещё не истекло (или только началось) — продолжаем накапливать noMoveTime и переходим к проверке скоростей/ускорений.
	} else {
		current.noMoveTime += timeStep;
	}

	// [EN] Original comment: "test if the velocity or acceleration of any body is still too large to come to rest". These checks run every call, even while the no-move window is still sampling.
	// [RU] Перевод оригинального комментария: «проверяем, не слишком ли ещё велики скорость или ускорение какого-либо тела, чтобы перейти в покой». Проверки выполняются при каждом вызове, даже пока окно «нет движения» только накапливается.
	// test if the velocity or acceleration of any body is still too large to come to rest
	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

		// [EN] Thresholds: squared linear speed vs suspendVelocity[0]^2, squared angular speed vs suspendVelocity[1]^2, squared linear acceleration vs suspendAcceleration[0]^2, squared angular acceleration vs suspendAcceleration[1]^2. Any excess means "still active" (false).
		// [RU] Пороги: квадрат линейной скорости против suspendVelocity[0]^2, квадрат угловой скорости против suspendVelocity[1]^2, квадрат линейного ускорения против suspendAcceleration[0]^2, квадрат углового ускорения против suspendAcceleration[1]^2. Любое превышение означает «ещё активно» (false).
		if ( body->current->spatialVelocity.SubVec3(0).LengthSqr() > Square( suspendVelocity[0] ) ) {
			return false;
		}
		if ( body->current->spatialVelocity.SubVec3(1).LengthSqr() > Square( suspendVelocity[1] ) ) {
			return false;
		}
		if ( body->acceleration.SubVec3(0).LengthSqr() > Square( suspendAcceleration[0] ) ) {
			return false;
		}
		if ( body->acceleration.SubVec3(1).LengthSqr() > Square( suspendAcceleration[1] ) ) {
			return false;
		}
	}

	// [EN] Original comment: "all bodies have a velocity and acceleration small enough to come to rest" -> return true.
	// [RU] Перевод оригинального комментария: «у всех тел скорость и ускорение достаточно малы, чтобы перейти в покой» -> возвращаем true.
	// all bodies have a velocity and acceleration small enough to come to rest
	return true;
}

/*
================
idPhysics_AF::Rest
================
*/
/*
====================
[EN] Rest: puts the figure to sleep. Sets current.atRest = gameLocal.time (>= 0 is the "at rest" marker read by IsAtRest()/GetRestStartTime() and checked at the start of Evaluate()), zeroes every body's current spatial velocity (all 6 components: linear + angular) and externalForce, and tells the owning entity to become inactive for physics (self->BecomeInactive(TH_PHYSICS)) so its physics Think stops until something calls Activate(). Positions and orientations are left untouched.
     No parameters, no return value. Called by PutToRest(), by Evaluate() when the figure came to rest or left the world, and directly by game code (e.g. idAFEntity_Base).
[RU] Rest: усыпляет фигуру. Устанавливает current.atRest = gameLocal.time (>= 0 — маркер «в покое», читаемый IsAtRest()/GetRestStartTime() и проверяемый в начале Evaluate()), обнуляет текущую пространственную скорость каждого тела (все 6 компонент: линейные + угловые) и externalForce и велит сущности-владельцу стать неактивной для физики (self->BecomeInactive(TH_PHYSICS)), чтобы её физический Think остановился до вызова Activate(). Положения и ориентации не меняются.
     Параметров и возвращаемого значения нет. Вызывается из PutToRest(), из Evaluate() при переходе в покой или выходе за границы мира,а также напрямую из игрового кода (например, idAFEntity_Base).
====================
*/
void idPhysics_AF::Rest( void ) {
	// [EN] Local: i is the body loop index.
	// [RU] Локальная переменная: i — индекс цикла по телам.
	int i;

	current.atRest = gameLocal.time;

	// [EN] Zero the velocities and external forces of the CURRENT state; the next state is overwritten/recomputed when the figure wakes up.
	// [RU] Обнуляем скорости и внешние силы ТЕКУЩЕГО состояния; следующее состояние будет перезаписано/пересчитано при пробуждении фигуры.
	for ( i = 0; i < bodies.Num(); i++ ) {
		bodies[i]->current->spatialVelocity.Zero();
		bodies[i]->current->externalForce.Zero();
	}

	// [EN] TH_PHYSICS is the entity think class for physics; BecomeInactive stops periodic Think callbacks for that class until BecomeActive(TH_PHYSICS) is called (see Activate()).
	// [RU] TH_PHYSICS — класс размышлений (think) сущности для физики; BecomeInactive останавливает периодические вызовы Think этого класса до вызова BecomeActive(TH_PHYSICS) (см. Activate()).
	self->BecomeInactive( TH_PHYSICS );
}

/*
================
idPhysics_AF::Activate
================
*/
/*
====================
[EN] Activate: wakes the figure up (called by AddForce/ApplyImpulse/SetPushed of the AF, when the master entity moves, or by external game code).
     If the figure was at rest (current.atRest >= 0): calls AddGravity() immediately (normally gravity is added at the end of a simulation frame; while asleep Evaluate() returns before that, so gravity is injected here so it is present in the first active step) and resets current.activateTime = 0 (so minMoveTime/maxMoveTime count from now).
     Then sets current.atRest = -1 (active), resets current.noMoveTime = 0 (restarts the no-move sampling window) and calls self->BecomeActive(TH_PHYSICS) to resume physics thinking. Body velocities are NOT modified.
     No parameters, no return value.
[RU] Activate: будит фигуру (вызывается из AddForce/ApplyImpulse/SetPushed у AF, при движении мастер-сущности или из внешнего игрового кода).
     Если фигура была в покое (current.atRest >= 0): сразу вызывается AddGravity() (обычно гравитация добавляется в конце кадра симуляции; во сне Evaluate() выходит раньше этого места, поэтому гравитация вносится здесь, чтобы присутствовать на первом активном шаге) и сбрасывается current.activateTime = 0 (чтобы minMoveTime/maxMoveTime отсчитывались с этого момента).
     Затем ставится current.atRest = -1 (активна), сбрасывается current.noMoveTime = 0 (окно «нет движения» начинается заново) и вызывается self->BecomeActive(TH_PHYSICS) для возобновления физического Think. Скорости тел НЕ меняются.
     Параметров и возвращаемого значения нет.
====================
*/
void idPhysics_AF::Activate( void ) {
	// [EN] Original comment: "if the articulated figure was at rest".
	// [RU] Перевод оригинального комментария: «если сочленённая фигура была в покое».
	// if the articulated figure was at rest
	// [EN] atRest >= 0 means the figure is currently asleep (Rest() stored the game time there).
	// [RU] atRest >= 0 означает, что фигура сейчас спит (Rest() записала туда игровое время).
	if ( current.atRest >= 0 ) {
		// [EN] Original comments: "normally gravity is added at the end of a simulation frame" and "if the figure was at rest add gravity here so it is applied this simulation frame".
		// [RU] Перевод оригинальных комментариев: «обычно гравитация добавляется в конце кадра симуляции» и «если фигура была в покое, добавляем гравитацию здесь, чтобы она применилась на этом кадре симуляции».
		// normally gravity is added at the end of a simulation frame
		// if the figure was at rest add gravity here so it is applied this simulation frame
		AddGravity();
		// [EN] Original comment: "reset the active time for the max move time" — activateTime counts seconds since activation and is compared with minMoveTime/maxMoveTime in TestIfAtRest().
		// [RU] Перевод оригинального комментария: «сбрасываем активное время для максимального времени движения» — activateTime считает секунды с момента активации и сравнивается с minMoveTime/maxMoveTime в TestIfAtRest().
		// reset the active time for the max move time
		current.activateTime = 0.0f;
	}
	// [EN] Mark active (atRest = -1) and restart the no-move sampling timer.
	// [RU] Помечаем как активную (atRest = -1) и заново запускаем таймер окна «нет движения».
	current.atRest = -1;
	current.noMoveTime = 0.0f;
	// [EN] Resume physics thinking for the owning entity (the opposite of the BecomeInactive call in Rest()).
	// [RU] Возобновляем физический Think сущности-владельца (обратное к BecomeInactive в Rest()).
	self->BecomeActive( TH_PHYSICS );
}

/*
================
idPhysics_AF::PutToRest

  put to rest untill something collides with this physics object
================
*/
/*
====================
[EN] PutToRest: idPhysics interface method — puts the object to sleep immediately and keeps it asleep until something collides with it / wakes it. For the AF it is simply Rest() (zero velocities and external forces, mark atRest, BecomeInactive(TH_PHYSICS)). The original banner reads "put to rest untill something collides with this physics object" (typo "untill" in original).
     No parameters, no return value. Called from game code (idMoveable, idAFEntity_Base, idProjectile, scripts) to force a figure to stop simulating.
[RU] PutToRest: метод интерфейса idPhysics — немедленно усыпляет объект и держит его в покое, пока что-нибудь не столкнётся с ним / не разбудит его. Для AF это просто Rest() (обнулить скорости и внешние силы, отметить atRest, BecomeInactive(TH_PHYSICS)). Оригинальный баннер: «put to rest untill something collides with this physics object» (опечатка "untill" в оригинале).
     Параметров и возвращаемого значения нет. Вызывается из игрового кода (idMoveable, idAFEntity_Base, idProjectile, скрипты), чтобы принудительно остановить моделирование фигуры.
====================
*/
void idPhysics_AF::PutToRest( void ) {
	Rest();
}

/*
================
idPhysics_AF::EnableImpact
================
*/
/*
====================
[EN] EnableImpact: clears the noImpact flag (noImpact = false) so the figure can again be pushed by other objects. While noImpact is true, idPhysics_AF::AddForce() and ApplyImpulse() silently ignore external forces/impulses and IsPushable() returns false — used e.g. while a moveable is bound to a master or held by the player.
     No parameters, no return value.
[RU] EnableImpact: сбрасывает флаг noImpact (noImpact = false), возвращая фигуре возможность толкаться другими объектами. Пока noImpact == true, idPhysics_AF::AddForce() и ApplyImpulse() молча игнорируют внешние силы/импульсы, а IsPushable() возвращает false — применяется, например, пока объект привязан к мастеру или удерживается игроком.
     Параметров и возвращаемого значения нет.
====================
*/
void idPhysics_AF::EnableImpact( void ) {
	noImpact = false;
}

/*
================
idPhysics_AF::DisableImpact
================
*/
/*
====================
[EN] DisableImpact: sets the noImpact flag (noImpact = true). From then on AddForce() and ApplyImpulse() are no-ops for this AF (impactThreshold is not even checked) and IsPushable() returns false; collisions still produce CollisionImpulse()/Collide() callbacks (the AF body itself was never pushed there anyway). Opposite of EnableImpact().
     No parameters, no return value.
[RU] DisableImpact: устанавливает флаг noImpact (noImpact = true). С этого момента AddForce() и ApplyImpulse() для этого AF ничего не делают (impulseThreshold даже не проверяется), а IsPushable() возвращает false; столкновения по-прежнему вызывают колбэки CollisionImpulse()/Collide() (само тело AF там всё равно не толкалось). Противоположность EnableImpact().
     Параметров и возвращаемого значения нет.
====================
*/
void idPhysics_AF::DisableImpact( void ) {
	noImpact = true;
}

/*
================
idPhysics_AF::AddPushVelocity
================
*/
/*
====================
[EN] AddPushVelocity: adds the given 6-component spatial velocity (linear in SubVec3(0), angular in SubVec3(1)) to the CURRENT velocity of every body. Used in Evaluate() to work in the reference frame of a moving pusher (platform/master): -current.pushVelocity is added before the simulation and +current.pushVelocity afterwards, then current.pushVelocity is zeroed. No-op if pushVelocity == vec6_origin (checked first).
     @param pushVelocity [EN] spatial velocity to add: world units/s for the linear half, rad/s for the angular half.
                         [RU] пространственная скорость для прибавления: мировые юниты/с для линейной половины, рад/с для угловой.
[RU] AddPushVelocity: прибавляет заданную 6-компонентную пространственную скорость (линейная в SubVec3(0), угловая в SubVec3(1)) к ТЕКУЩЕЙ скорости каждого тела. Используется в Evaluate() для работы в системе отсчёта движущегося толкателя (платформы/мастера): до симуляции прибавляется -current.pushVelocity, после — +current.pushVelocity, затем current.pushVelocity обнуляется. Если pushVelocity == vec6_origin (проверяется сразу) — ничего не делает.
     Побочные эффекты: меняет current->spatialVelocity всех тел.
====================
*/
void idPhysics_AF::AddPushVelocity( const idVec6 &pushVelocity ) {
	// [EN] Local: i is the body loop index.
	// [RU] Локальная переменная: i — индекс цикла по телам.
	int i;

	// [EN] Fast path: zero push velocity changes nothing (comparison of all 6 components).
	// [RU] Быстрый путь: нулевая скорость толкателя ничего не меняет (сравнение всех 6 компонент).
	if ( pushVelocity != vec6_origin ) {
		for ( i = 0; i < bodies.Num(); i++ ) {
		// [EN] idVec6 operator+= adds both halves (linear and angular) to the body's current spatial velocity.
		// [RU] idVec6 operator+= прибавляет обе половины (линейную и угловую) к текущей пространственной скорости тела.
			bodies[i]->current->spatialVelocity += pushVelocity;
		}
	}
}

/*
================
idPhysics_AF::SetClipModel
================
*/
/*
====================
[EN] SetClipModel: intentional empty override of idPhysics::SetClipModel (no-op). An articulated figure has no single figure-level clip model: every body (idAFBody) owns its own clip model, created/edited through the AF script/body API (idAF::AddBody / idAFBody::SetClipModel). Use GetClipModel(id)/GetNumClipModels() to access the per-body models. Calling the generic physics setter does nothing.
     @param model [EN] ignored.
                  [RU] игнорируется.
     @param density [EN] ignored.
                    [RU] игнорируется.
     @param id [EN] ignored.
               [RU] игнорируется.
     @param freeOld [EN] ignored.
                    [RU] игнорируется.
[RU] SetClipModel: намеренно пустое переопределение idPhysics::SetClipModel (заглушка). У сочленённой фигуры нет единой клип-модели уровня фигуры: у каждого тела (idAFBody) своя клип-модель, создаваемая/изменяемая через API тел AF (idAF::AddBody / idAFBody::SetClipModel). Для доступа к моделям тел используйте GetClipModel(id)/GetNumClipModels(). Вызов общего сеттера физики ничего не делает.
====================
*/
void idPhysics_AF::SetClipModel( idClipModel *model, float density, int id, bool freeOld ) {
}

/*
================
idPhysics_AF::GetClipModel
================
*/
/*
====================
[EN] GetClipModel: returns the clip model of body `id` (every AF body has exactly one clip model used for collision detection), or NULL if id is outside [0, bodies.Num()).
     @param id [EN] body index (default 0 in the header). This is the same number as the body's clip model id, because clip models are linked with the body index as their id; it is NOT a generic multi-model clip id beyond the body list.
                [RU] индекс тела (по умолчанию 0 в заголовке). Совпадает с id клип-модели тела, т.к. клип-модели привязаны с id = индекс тела; это НЕ произвольный id клип-модели вне списка тел.
     @return [EN] pointer to the body's clip model, or NULL for an out-of-range id.
             [RU] указатель на клип-модель тела или NULL при id вне диапазона.
[RU] GetClipModel: возвращает клип-модель тела `id` (у каждого тела AF ровно одна клип-модель для обнаружения столкновений) или NULL, если id вне [0, bodies.Num()).
     Побочные эффекты: нет. Особенность оригинала: для неверного id возвращается NULL, а не assert.
====================
*/
idClipModel *idPhysics_AF::GetClipModel( int id ) const {
	if ( id >= 0 && id < bodies.Num() ) {
		return bodies[id]->GetClipModel();
	}
	return NULL;
}

/*
================
idPhysics_AF::GetNumClipModels
================
*/
/*
====================
[EN] GetNumClipModels: returns the number of clip models of this physics object, which for an AF is the number of bodies (bodies.Num()), since every body has exactly one clip model. Note: bodies always have a clip model in normal usage, so this equals the real number of models.
     @return [EN] number of bodies / clip models.
             [RU] число тел / клип-моделей.
[RU] GetNumClipModels: возвращает число клип-моделей этого физического объекта; для AF это число тел (bodies.Num()), т.к. у каждого тела ровно одна клип-модель. Примечание: в обычном использовании у тел всегда есть клип-модель, так что это и есть реальное число моделей.
====================
*/
int idPhysics_AF::GetNumClipModels( void ) const {
	return bodies.Num();
}

/*
================
idPhysics_AF::SetMass
================
*/
/*
====================
[EN] SetMass: sets the TOTAL mass of the articulated figure. In the original code: if `id` is a valid body index the "if" branch is empty (per-body mass cannot be changed through this method — body mass comes from density * clip model volume in idAFBody::SetDensity and is rescaled in BuildTrees()); otherwise (id < 0 or out of range; the default is -1) the value is stored in forceTotalMass. SetChanged() then marks changedAF = true, so the next Evaluate() calls BuildTrees(), and BuildTrees() rescales every body's mass, invMass, inertiaTensor and inverseInertiaTensor proportionally so that totalMass equals forceTotalMass — but only if forceTotalMass > 0.
     @param mass [EN] desired total mass (mass units). A value <= 0 leaves forceTotalMass non-positive, so BuildTrees() skips the rescale (bodies keep their density-derived masses); note no default "reset" value is provided.
                 [RU] желаемая общая масса (единицы массы). Значение <= 0 оставляет forceTotalMass неположительным, и BuildTrees() пропускает пересчёт (тела сохраняют массы из плотности); сброса к значению по умолчанию нет.
     @param id [EN] body index, or -1 (default in the header) for the whole figure. In the original code a valid body index does nothing at all; only the out-of-range path (typically -1) has an effect.
               [RU] индекс тела или -1 (по умолчанию в заголовке) для всей фигуры. В оригинале корректный индекс тела не делает ничего; эффект имеет только ветвь вне диапазона (обычно -1).
[RU] SetMass: задаёт ОБЩУЮ массу сочленённой фигуры. В оригинале: если `id` — корректный индекс тела, ветка «if» пуста (массу отдельного тела через этот метод изменить нельзя — масса тела берётся из плотности * объёма клип-модели в idAFBody::SetDensity и масштабируется в BuildTrees()); иначе (id < 0 или вне диапазона; по умолчанию -1) значение пишется в forceTotalMass. Затем SetChanged() помечает changedAF = true, поэтому следующий Evaluate() вызовет BuildTrees(), а BuildTrees() пропорционально перемасштабирует mass, invMass, inertiaTensor и inverseInertiaTensor всех тел так, чтобы totalMass стала равна forceTotalMass — но только если forceTotalMass > 0.
     Странность оригинала: пустая ветка для корректного id выглядит как незавершённая заготовка установки массы тела.
     Побочные эффекты: меняет forceTotalMass и через SetChanged() — changedAF (перестройка дерева на следующем Evaluate()).
====================
*/
void idPhysics_AF::SetMass( float mass, int id ) {
	if ( id >= 0 && id < bodies.Num() ) {
	}
	else {
		forceTotalMass = mass;
	}
	SetChanged();
}

/*
================
idPhysics_AF::GetMass
================
*/
/*
====================
[EN] GetMass: returns the mass of body `id` when id is a valid body index, otherwise the total mass of the figure (totalMass, recomputed in BuildTrees() as the sum of body masses, or forceTotalMass after rescaling). Body masses may have been rescaled by a previous SetMass(mass, -1).
     @param id [EN] body index (default -1 in the header); values outside [0, bodies.Num()) return the total mass.
                [RU] индекс тела (по умолчанию -1 в заголовке); значения вне [0, bodies.Num()) возвращают общую массу.
     @return [EN] mass of the specified body or total mass of the figure (mass units).
             [RU] масса указанного тела или общая масса фигуры (единицы массы).
[RU] GetMass: возвращает массу тела `id`, если id — корректный индекс тела, иначе общую массу фигуры (totalMass, пересчитываемую в BuildTrees() как сумма масс тел либо равную forceTotalMass после перемасштабирования). Массы тел могли быть пересчитаны предыдущим SetMass(mass, -1).
     Побочные эффекты: нет.
====================
*/
float idPhysics_AF::GetMass( int id ) const {
	if ( id >= 0 && id < bodies.Num() ) {
		return bodies[id]->mass;
	}
	return totalMass;
}

/*
================
idPhysics_AF::SetContents
================
*/
/*
====================
[EN] SetContents: sets the contents bitmask of the clip model of body `id`; if id is outside [0, bodies.Num()) (default -1 = whole figure) sets the same bitmask on ALL bodies' clip models. Contents flags (CONTENTS_SOLID, CONTENTS_BODY, CONTENTS_PLAYER, ...) tell traces/queries what kind of thing they hit; the mask is also used by the collision manager to reject non-matching shapes.
     @param contents [EN] contents bitmask (CONTENTS_* flags).
                    [RU] битовая маска содержимого (флаги CONTENTS_*).
     @param id [EN] body index (default -1 in the header) or -1/out-of-range for all bodies.
               [RU] индекс тела (по умолчанию -1 в заголовке) или -1/вне диапазона для всех тел.
[RU] SetContents: задаёт битовую маску содержимого клип-модели тела `id`; если id вне [0, bodies.Num()) (по умолчанию -1 = вся фигура), та же маска ставится ВСЕМ клип-моделям тел. Флаги содержимого (CONTENTS_SOLID, CONTENTS_BODY, CONTENTS_PLAYER, ...) сообщают трассировкам/запросам, обо что они попали; маска также используется менеджером столкновений для отсева неподходящих форм.
     Побочные эффекты: меняет contents у клип-моделей (и, следовательно, поведение столкновений/трассировок).
====================
*/
void idPhysics_AF::SetContents( int contents, int id ) {
	// [EN] Local: i is the body loop index (used only in the "all bodies" branch).
	// [RU] Локальная переменная: i — индекс цикла по телам (используется только в ветке «все тела»).
	int i;

	// [EN] Valid body index: set the mask on that body's clip model only.
	// [RU] Корректный индекс тела: ставим маску только клип-модели этого тела.
	if ( id >= 0 && id < bodies.Num() ) {
		bodies[id]->GetClipModel()->SetContents( contents );
	}
	// [EN] Out-of-range id (typically -1): apply the same mask to every body's clip model.
	// [RU] id вне диапазона (обычно -1): ставим ту же маску всем клип-моделям тел.
	else {
		for ( i = 0; i < bodies.Num(); i++ ) {
			bodies[i]->GetClipModel()->SetContents( contents );
		}
	}
}

/*
================
idPhysics_AF::GetContents
================
*/
/*
====================
[EN] GetContents: returns the contents bitmask of body `id`'s clip model when id is a valid body index; otherwise returns the bitwise OR of the contents of all bodies' clip models (0 when the figure has no bodies). Note the "else" branch also runs for negative id, which is the default -1 meaning "whole figure".
     @param id [EN] body index (default -1 in the header) or out-of-range for the whole figure.
                [RU] индекс тела (по умолчанию -1 в заголовке) или значение вне диапазона для всей фигуры.
     @return [EN] contents bitmask of one clip model or OR-combined mask of all bodies' models.
             [RU] битовая маска содержимого одной клип-модели или OR-объединение масок всех тел.
[RU] GetContents: возвращает битовую маску содержимого клип-модели тела `id`, если id — корректный индекс тела; иначе возвращает побитовое ИЛИ масок содержимого всех клип-моделей тел (0, если тел нет). Ветка «else» срабатывает и при отрицательном id, а -1 — это значение по умолчанию, означающее «вся фигура».
     Побочные эффекты: нет.
====================
*/
int idPhysics_AF::GetContents( int id ) const {
	// [EN] Locals: i is the body loop index; contents is the accumulated OR of all bodies' clip model contents in the "all bodies" branch.
	// [RU] Локальные переменные: i — индекс цикла по телам; contents — накопленное ИЛИ масок содержимого всех тел в ветке «все тела».
	int i, contents;

	// [EN] Valid body index: return that body's clip model contents directly (note: dereferences GetClipModel() without a NULL check, relying on every body having a clip model).
	// [RU] Корректный индекс тела: сразу возвращаем маску клип-модели этого тела (без проверки на NULL у GetClipModel(), т.к. у каждого тела есть клип-модель).
	if ( id >= 0 && id < bodies.Num() ) {
		return bodies[id]->GetClipModel()->GetContents();
	}
	// [EN] Whole figure: OR together the contents of all bodies' clip models. With zero bodies the loop does not run and 0 is returned.
	// [RU] Вся фигура: объединяем через ИЛИ маски всех клип-моделей. При нуле тел цикл не выполняется и возвращается 0.
	else {
		contents = 0;
		for ( i = 0; i < bodies.Num(); i++ ) {
			contents |= bodies[i]->GetClipModel()->GetContents();
		}
		return contents;
	}
}

/*
================
idPhysics_AF::GetBounds
================
*/
/*
====================
[EN] GetBounds: returns the LOCAL-space bounding box of the figure (relative to body 0's origin/orientation).
     - valid id: returns the clip model bounds of body `id` (that model's local space, idClipModel::GetBounds);
     - no bodies at all: relBounds is set to zero bounds and returned;
     - otherwise (id out of range, e.g. the default -1): relBounds = bounds of body 0; then for every other body i its clip model local bounds are transformed into body 0's frame: origin = (worldOrigin_i - worldOrigin_0) * worldAxis_0^T (position of body i in body 0 local coordinates, vectors are row vectors) and axis = worldAxis_i * worldAxis_0^T (relative orientation), using idBounds::FromTransformedBounds(); the transformed box is unioned into relBounds.
     Lifetime warning: the result lives in a function-local `static idBounds relBounds` shared by all calls and by all idPhysics_AF instances; the returned const reference is valid only until the next call to GetBounds() (from any instance). Copy it if you need to keep it. Not thread-safe.
     @param id [EN] body index, or out-of-range (default -1 in the header) for the whole figure relative to body 0.
                [RU] индекс тела или значение вне диапазона (по умолчанию -1 в заголовке) для всей фигуры относительно тела 0.
     @return [EN] const reference to the computed bounds (see lifetime warning above).
             [RU] const-ссылка на вычисленные габариты (см. предупреждение о времени жизни выше).
[RU] GetBounds: возвращает ЛОКАЛЬНЫЕ габариты фигуры (относительно начала координат/ориентации тела 0).
     - корректный id: возвращаются габариты клип-модели тела `id` (в локальном пространстве этой модели, idClipModel::GetBounds);
     - тел нет вообще: relBounds обнуляется и возвращается;
     - иначе (id вне диапазона, например -1 по умолчанию): relBounds = габариты тела 0; затем для каждого тела i его локальные габариты клип-модели переводятся в систему тела 0: origin = (worldOrigin_i - worldOrigin_0) * worldAxis_0^T (позиция тела i в локальных координатах тела 0, векторы-строки) и axis = worldAxis_i * worldAxis_0^T (относительная ориентация), через idBounds::FromTransformedBounds(); преобразованная коробка объединяется с relBounds.
     Внимание к времени жизни: результат лежит в локальной `static idBounds relBounds`, общей для всех вызовов и всех экземпляров idPhysics_AF; возвращённая const-ссылка действительна только до следующего вызова GetBounds() (из любого экземпляра). Копируйте её, если нужно сохранить. Не потокобезопасно.
     Побочные эффекты: перезаписывает статическую переменную relBounds.
====================
*/
const idBounds &idPhysics_AF::GetBounds( int id ) const {
	// [EN] Local: i is the body loop index for the "all bodies" branch.
	// [RU] Локальная переменная: i — индекс цикла по телам для ветки «все тела».
	int i;
	// [EN] Static local buffer returned by reference: keeps the last computed union bounds; shared across calls/instances and overwritten on every call (see lifetime warning in the function comment).
	// [RU] Статический локальный буфер, возвращаемый по ссылке: хранит последние вычисленные объединённые габариты; общий для вызовов/экземпляров и перезаписывается при каждом вызове (см. предупреждение о времени жизни в комментарии к функции).
	static idBounds relBounds;

	// [EN] Valid body index: the bounds of that body's clip model in its own local space.
	// [RU] Корректный индекс тела: габариты клип-модели этого тела в её собственном локальном пространстве.
	if ( id >= 0 && id < bodies.Num() ) {
		return bodies[id]->GetClipModel()->GetBounds();
	}
	// [EN] No bodies: return zero bounds (relBounds.Zero()).
	// [RU] Тел нет: возвращаем нулевые габариты (relBounds.Zero()).
	else if ( !bodies.Num() ) {
		relBounds.Zero();
		return relBounds;
	}
	// [EN] Whole figure: start with body 0's bounds and union the other bodies' bounds expressed relative to body 0.
	// [RU] Вся фигура: начинаем с габаритов тела 0 и объединяем габариты остальных тел, выраженные относительно тела 0.
	else {
		relBounds = bodies[0]->GetClipModel()->GetBounds();
		for ( i = 1; i < bodies.Num(); i++ ) {
			// [EN] Locals of the loop: bounds = temporary transformed bounds of body i; origin = body i's origin in body 0's local frame; axis = body i's orientation in body 0's local frame. (Names shadow nothing important; note origin/axis are computed from CURRENT body poses.)
			// [RU] Локальные переменные цикла: bounds — временные преобразованные габариты тела i; origin — начало координат тела i в локальной системе тела 0; axis — ориентация тела i в локальной системе тела 0. (Вычисляются по ТЕКУЩИМ позам тел.)
			idBounds bounds;
			idVec3 origin = ( bodies[i]->GetWorldOrigin() - bodies[0]->GetWorldOrigin() ) * bodies[0]->GetWorldAxis().Transpose();
			idMat3 axis = bodies[i]->GetWorldAxis() * bodies[0]->GetWorldAxis().Transpose();
			// [EN] Transform body i's local clip model bounds by (origin, axis) into body 0's frame, then union into relBounds (operator+= on idBounds).
			// [RU] Переводим локальные габариты клип-модели тела i преобразованием (origin, axis) в систему тела 0, затем объединяем с relBounds (operator+= у idBounds).
			bounds.FromTransformedBounds( bodies[i]->GetClipModel()->GetBounds(), origin, axis );
			relBounds += bounds;
		}
		return relBounds;
	}
}

/*
================
idPhysics_AF::GetAbsBounds
================
*/
/*
====================
[EN] GetAbsBounds: returns the WORLD-space axis-aligned bounding box of the figure.
     - valid id: returns the clip model absolute bounds of body `id` (idClipModel::GetAbsBounds);
     - no bodies: returns zero bounds;
     - otherwise (id out of range, e.g. default -1): absBounds = abs bounds of body 0, then unions the abs bounds of all other bodies' clip models.
     Lifetime warning: the result lives in a function-local `static idBounds absBounds` shared by all calls and instances; the returned const reference is valid only until the next call to GetAbsBounds(). Copy it if needed. Not thread-safe.
     @param id [EN] body index, or out-of-range (default -1) for the whole figure.
                [RU] индекс тела или значение вне диапазона (по умолчанию -1) для всей фигуры.
     @return [EN] const reference to the computed world-space bounds (see lifetime warning).
             [RU] const-ссылка на вычисленные мировые габариты (см. предупреждение о времени жизни).
[RU] GetAbsBounds: возвращает МИРОВЫЕ (выровненные по осям) габариты фигуры.
     - корректный id: абсолютные габариты клип-модели тела `id` (idClipModel::GetAbsBounds);
     - тел нет: нулевые габариты;
     - иначе (id вне диапазона, например -1 по умолчанию): absBounds = абсолютные габариты тела 0, затем объединяются абсолютные габариты всех остальных тел.
     Внимание к времени жизни: результат лежит в локальной `static idBounds absBounds`, общей для всех вызовов и экземпляров; возвращённая const-ссылка действительна только до следующего вызова GetAbsBounds(). Копируйте при необходимости. Не потокобезопасно.
     Побочные эффекты: перезаписывает статическую переменную absBounds. Используется, например, в idPhysics_Base::IsOutsideWorld().
====================
*/
const idBounds &idPhysics_AF::GetAbsBounds( int id ) const {
	// [EN] Local: i is the body loop index for the "all bodies" branch.
	// [RU] Локальная переменная: i — индекс цикла по телам для ветки «все тела».
	int i;
	// [EN] Static local buffer returned by reference: holds the last union of world-space bounds; shared across calls/instances and overwritten on every call.
	// [RU] Статический локальный буфер, возвращаемый по ссылке: хранит последнее объединение мировых габаритов; общий для вызовов/экземпляров и перезаписывается при каждом вызове.
	static idBounds absBounds;

	// [EN] Valid body index: absolute (world-space) bounds of that body's clip model.
	// [RU] Корректный индекс тела: абсолютные (мировые) габариты клип-модели этого тела.
	if ( id >= 0 && id < bodies.Num() ) {
		return bodies[id]->GetClipModel()->GetAbsBounds();
	}
	// [EN] No bodies: return zero bounds.
	// [RU] Тел нет: возвращаем нулевые габариты.
	else if ( !bodies.Num() ) {
		absBounds.Zero();
		return absBounds;
	}
	// [EN] Whole figure: start with body 0's absolute bounds and union all other bodies' absolute bounds (each clip model already knows its world-space bounds).
	// [RU] Вся фигура: начинаем с абсолютных габаритов тела 0 и объединяем абсолютные габариты остальных тел (каждая клип-модель уже знает свои мировые габариты).
	else {
		absBounds = bodies[0]->GetClipModel()->GetAbsBounds();
		for ( i = 1; i < bodies.Num(); i++ ) {
			absBounds += bodies[i]->GetClipModel()->GetAbsBounds();
		}
		return absBounds;
	}
}

/*
================
idPhysics_AF::Evaluate
================
*/
/*
====================
[EN] Evaluate: advances the articulated figure simulation by one game frame (the idPhysics entry point called every frame for active entities). Returns false when nothing was simulated (figure asleep or non-positive time step).
     Sequence in the original code:
       1. Compute timeStep (seconds) from timeStepMSec with priorities: if game time is strictly inside the timeScaleRamp window -> timeStep = dt * (now - rampStart) / (rampEnd - rampStart) (linear ramp 0..1); else if cvar af_timeScale != 1 -> dt * af_timeScale; else dt * member timeScale (slow motion). Store in current.lastTimeStep (used later by EvaluateContacts).
       2. If changedAF is set or the cvar af_useLinearTime changed since last frame -> BuildTrees() (rebuild primary/auxiliary split, trees, total mass rescale), clear changedAF, copy the cvar into linearTime.
       3. If masterBody exists: read the master entity's world pose (self->GetMasterPosition) into masterBody's current state; if the figure was asleep and the master moved, Activate().
       4. If asleep (atRest >= 0) or timeStep <= 0: DebugDraw(); return false.
       5. AddPushVelocity(-current.pushVelocity): shift velocities into the pusher's frame.
       6. Contacts: EvaluateContacts() (which calls EvaluateBodies) and SetupContactConstraints().
       7. Constraint setup: EvaluateConstraints(timeStep), ApplyFriction(timeStep, endTimeMSec), AddFrameConstraints().
       8. Solve: PrimaryFactor(), PrimaryForces(timeStep), AuxiliaryForces(timeStep).
       9. Evolve(timeStep): integrate next velocities, enforce contact velocity projection, integrate poses, apply multiplicative friction.
      10. Post-processing: DebugDraw(); ClearExternalForce(); ApplyContactForces() (no-op, #if 0); RemoveFrameConstraints(); CheckForCollisions(timeStep) (sweeps clip models and pulls next state back to impact points); SwapStates() (next becomes current); if selfCollision && !af_skipSelfCollision -> DisableClip() (re-disable clip models enabled during self-collision queries); ApplyCollisions(timeStep) (impulses to other entities; if a Collide() callback returns true -> current.atRest = gameLocal.time and comeToRest = true).
      11. Sleep logic: if comeToRest && TestIfAtRest(timeStep) -> Rest(); else ActivateContactEntities() (wake entities we touched).
      12. AddGravity() to prepare the next frame; restore world frame: AddPushVelocity(current.pushVelocity) and current.pushVelocity.Zero().
      13. If IsOutsideWorld(): gameLocal.Warning(...) naming the entity/type/origin of body 0, then Rest().
      14. AF_TIMINGS is #defined at the top of this file, so the timing code IS compiled by default: measures total/pc/ac/lcp/collision timers, af_showTimings == 1 prints one line per figure per frame, == 2 aggregates a figure count and prints periodically, then resets timers when endTimeMSec > lastTimerReset.
     @param timeStepMSec [EN] length of this game frame in milliseconds (e.g. USERCMD_MSEC = 16 ms on 60 Hz servers); converted to seconds with MS2SEC().
                         [RU] длительность игрового кадра в миллисекундах (например, USERCMD_MSEC = 16 мс на серверах 60 Гц); переводится в секунды через MS2SEC().
     @param endTimeMSec [EN] current game time in milliseconds (gameLocal.time); used for the time scale ramp, the friction dents and the timing statistics.
                        [RU] текущее игровое время в миллисекундах (gameLocal.time); используется для рампы масштаба времени, «вмятин» трения и статистики таймеров.
     @return [EN] true if the figure was simulated this frame; false if it is at rest (atRest >= 0) or timeStep <= 0 (in which case only DebugDraw() is called).
             [RU] true, если фигура моделировалась в этом кадре; false, если она в покое (atRest >= 0) или timeStep <= 0 (тогда вызывается только DebugDraw()).
     Quirks of the original code: if ApplyCollisions() returns true, the code sets current.atRest = gameLocal.time itself (making TestIfAtRest() return true immediately on the next line if comeToRest is set); the "comeToRest" member defaults to true (Init) and can be turned off from script via SetComeToRest(false).
[RU] Evaluate: продвигает симуляцию сочленённой фигуры на один игровой кадр (точка входа idPhysics, вызываемая каждый кадр для активных сущностей). Возвращает false, когда ничего не моделировалось (фигура спит или шаг времени неположителен).
     Последовательность в оригинале:
       1. Вычисляется timeStep (в секундах) из timeStepMSec по приоритетам: если игровое время строго внутри окна timeScaleRamp -> timeStep = dt * (now - rampStart) / (rampEnd - rampStart) (линейная рампа 0..1); иначе если cvar af_timeScale != 1 -> dt * af_timeScale; иначе dt * член timeScale (замедление). Результат сохраняется в current.lastTimeStep (нужен EvaluateContacts).
       2. Если установлен changedAF или cvar af_useLinearTime изменился с прошлого кадра -> BuildTrees() (перестройка деления на primary/auxiliary, деревьев, пересчёт общей массы), сброс changedAF, копирование cvar в linearTime.
       3. Если есть masterBody: мировая поза мастер-сущности (self->GetMasterPosition) копируется в текущее состояние masterBody; если фигура спала и мастер сдвинулся, вызывается Activate().
       4. Если фигура спит (atRest >= 0) или timeStep <= 0: DebugDraw(); return false.
       5. AddPushVelocity(-current.pushVelocity): переводим скорости в систему движущегося толкателя.
       6. Контакты: EvaluateContacts() (внутри вызывает EvaluateBodies) и SetupContactConstraints().
       7. Подготовка ограничений: EvaluateConstraints(timeStep), ApplyFriction(timeStep, endTimeMSec), AddFrameConstraints().
       8. Решение: PrimaryFactor(), PrimaryForces(timeStep), AuxiliaryForces(timeStep).
       9. Evolve(timeStep): интегрирование следующих скоростей, контактная проекция скоростей, интегрирование поз, мультипликативное трение.
      10. Пост-обработка: DebugDraw(); ClearExternalForce(); ApplyContactForces() (пустая, #if 0); RemoveFrameConstraints(); CheckForCollisions(timeStep) (свипы клип-моделей с откатом следующего состояния к точкам удара); SwapStates() (next становится current); если selfCollision && !af_skipSelfCollision -> DisableClip() (снова отключаем клип-модели, включённые при запросах самоколлизии); ApplyCollisions(timeStep) (импульсы другим сущностям; если какой-либо колбэк Collide() вернул true -> current.atRest = gameLocal.time и comeToRest = true).
      11. Логика сна: если comeToRest && TestIfAtRest(timeStep) -> Rest(); иначе ActivateContactEntities() (будим затронутые сущности).
      12. AddGravity() для следующего кадра; возврат в мировую систему: AddPushVelocity(current.pushVelocity) и current.pushVelocity.Zero().
      13. Если IsOutsideWorld(): gameLocal.Warning(...) с именем/типом/позицией тела 0, затем Rest().
      14. AF_TIMINGS определён в начале файла, поэтому код таймингов КОМПИЛИРУЕТСЯ по умолчанию: измеряются таймеры total/pc/ac/lcp/collision, af_showTimings == 1 печатает строку на фигуру в кадр, == 2 агрегирует счётчик фигур и печатает периодически, затем сбрасывает таймеры, когда endTimeMSec > lastTimerReset.
     Странности оригинала: если ApplyCollisions() вернул true, код сам ставит current.atRest = gameLocal.time (из-за чего TestIfAtRest() на следующей строке сразу вернёт true, если установлен comeToRest); член comeToRest по умолчанию true (Init) и может быть выключен из скрипта через SetComeToRest(false).
====================
*/
bool idPhysics_AF::Evaluate( int timeStepMSec, int endTimeMSec ) {
	// [EN] Local: timeStep = simulation step in seconds after all time scale / ramp adjustments (see below); may be <= 0.
	// [RU] Локальная переменная: timeStep — шаг симуляции в секундах после всех поправок масштаба/рампы (см. ниже); может быть <= 0.
	float timeStep;

	// [EN] Priority 1: time scale ramp window (timeScaleRampStart/End in seconds of game time). Strictly inside the window -> linearly scale the step from 0 up to the full step; overrides both cvar af_timeScale and member timeScale. Default (0,0) makes the condition false.
	// [RU] Приоритет 1: окно рампы масштаба времени (timeScaleRampStart/End в секундах игрового времени). Строго внутри окна -> шаг линейно масштабируется от 0 до полного; перекрывает и cvar af_timeScale, и член timeScale. По умолчанию (0,0) условие ложно.
	if ( timeScaleRampStart < MS2SEC( endTimeMSec ) && timeScaleRampEnd > MS2SEC( endTimeMSec ) ) {
		timeStep = MS2SEC( timeStepMSec ) * ( MS2SEC( endTimeMSec ) - timeScaleRampStart ) / ( timeScaleRampEnd - timeScaleRampStart );
	// [EN] Priority 2: global cvar af_timeScale (default 1.0) if it differs from 1.
	// [RU] Приоритет 2: глобальный cvar af_timeScale (по умолчанию 1.0), если он отличается от 1.
	} else if ( af_timeScale.GetFloat() != 1.0f ) {
		timeStep = MS2SEC( timeStepMSec ) * af_timeScale.GetFloat();
	// [EN] Priority 3: per-figure member timeScale (default 1.0, set from script via SetTimeScale) — used for slow motion.
	// [RU] Приоритет 3: член timeScale конкретной фигуры (по умолчанию 1.0, задаётся из скрипта через SetTimeScale) — используется для замедления.
	} else {
		timeStep = MS2SEC( timeStepMSec ) * timeScale;
	}
	// [EN] Save the effective step (seconds); EvaluateContacts() reads current.lastTimeStep and multiplies it with M^-1 * externalForce for its search direction.
	// [RU] Сохраняем действующий шаг (в секундах); EvaluateContacts() читает current.lastTimeStep и умножает его на M^-1 * externalForce для направления поиска.
	current.lastTimeStep = timeStep;


	// [EN] Original comment: "if the articulated figure changed". changedAF is set by body/constraint edits and SetChanged(); linearTime mirrors cvar af_useLinearTime so a cvar change also triggers a rebuild.
	// [RU] Перевод оригинального комментария: «если сочленённая фигура изменилась». changedAF выставляется правками тел/ограничений и SetChanged(); linearTime хранит прошлое значение cvar af_useLinearTime, поэтому смена cvar тоже запускает перестройку.
	// if the articulated figure changed
	// [EN] BuildTrees() rebuilds primaryConstraints/auxiliaryConstraints/trees, constraint->body lists, totalMass (and rescales body masses if forceTotalMass > 0) and marks each constraint fl.isPrimary. See BuildTrees() later in this file.
	// [RU] BuildTrees() перестраивает primaryConstraints/auxiliaryConstraints/trees, списки ограничений у тел, totalMass (и пересчитывает массы тел, если forceTotalMass > 0) и выставляет fl.isPrimary у ограничений. См. BuildTrees() ниже в этом файле.
	if ( changedAF || ( linearTime != af_useLinearTime.GetBool() ) ) {
		BuildTrees();
		changedAF = false;
		linearTime = af_useLinearTime.GetBool();
	}

	// [EN] Original comment: "get the new master position". masterBody is the kinematic body of the AF that follows a master entity (e.g. a held object or an AF attached to a mover); its pose is driven by the master, not by physics.
	// [RU] Перевод оригинального комментария: «получаем новое положение мастера». masterBody — кинематическое тело AF, следующее за мастер-сущностью (например, удерживаемый предмет или AF на движителе); его позой управляет мастер, а не физика.
	// get the new master position
	if ( masterBody ) {
		// [EN] Locals of the master block: masterOrigin / masterAxis = world-space origin and orientation of the master entity obtained from the owning entity via self->GetMasterPosition().
		// [RU] Локальные переменные блока мастера: masterOrigin / masterAxis — мировые начало координат и ориентация мастер-сущности, полученные у сущности-владельца через self->GetMasterPosition().
		idVec3 masterOrigin;
		idMat3 masterAxis;
		self->GetMasterPosition( masterOrigin, masterAxis );
		// [EN] If the figure is asleep and the master moved away from the stored master body pose, wake it up (Activate()) before copying the new pose.
		// [RU] Если фигура спит и мастер сместился относительно сохранённой позы мастер-тела, будим её (Activate()) перед копированием новой позы.
		if ( current.atRest >= 0 && ( masterBody->current->worldOrigin != masterOrigin || masterBody->current->worldAxis != masterAxis ) ) {
			Activate();
		}
		// [EN] Master body pose is overwritten unconditionally (current state only; its velocities stay zero / unchanged).
		// [RU] Поза мастер-тела перезаписывается безусловно (только текущее состояние; скорости остаются нулевыми/неизменными).
		masterBody->current->worldOrigin = masterOrigin;
		masterBody->current->worldAxis = masterAxis;
	}

	// [EN] Original comment: "if the simulation is suspended because the figure is at rest". Also skip when the effective time step is zero or negative (paused/slow-motion ramp at 0).
	// [RU] Перевод оригинального комментария: «если симуляция приостановлена, потому что фигура в покое». Также выходим, когда действующий шаг времени равен нулю или отрицателен (пауза/рампа замедления в 0).
	// if the simulation is suspended because the figure is at rest
	if ( current.atRest >= 0 || timeStep <= 0.0f ) {
	// [EN] DebugDraw() draws the AF debug geometry (bodies, constraints, limits depending on af_show* cvars). Return false: nothing was simulated this frame (Evaluate contract: true = simulated).
	// [RU] DebugDraw() рисует отладочную геометрию AF (тела, ограничения, лимиты в зависимости от cvar af_show*). Возвращаем false: в этом кадре ничего не моделировалось (контракт Evaluate: true = моделировалось).
		DebugDraw();
		return false;
	}

	// [EN] Original comment: "move the af velocity into the frame of a pusher". Subtracting the pusher velocity (current.pushVelocity, filled by SetPushed when the entity is on moving geometry) lets the solver work in the pusher's frame; the inverse is added back at the end.
	// [RU] Перевод оригинального комментария: «переводим скорость AF в систему отсчёта толкателя». Вычитание скорости толкателя (current.pushVelocity, заполняется SetPushed, когда сущность на движущейся геометрии) позволяет решателю работать в системе толкателя; обратное прибавление — в конце.
	// move the af velocity into the frame of a pusher
	AddPushVelocity( -current.pushVelocity );

#ifdef AF_TIMINGS
	timer_total.Start();
#endif

#ifdef AF_TIMINGS
	timer_collision.Start();
#endif

	// [EN] Original comment: "evaluate contacts": rebuilds contacts/contactBodies, registers touched entities, refreshes spatial inertia and clears auxForce.
	// [RU] Перевод оригинального комментария: «вычисляем контакты»: заново строит contacts/contactBodies, регистрирует затронутые сущности, обновляет пространственную инерцию и обнуляет auxForce.
	// evaluate contacts
	EvaluateContacts();

	// [EN] Original comment: "setup contact constraints": fills contactConstraints from contacts[] (one idAFConstraint_Contact per contact).
	// [RU] Перевод оригинального комментария: «настраиваем контактные ограничения»: заполняет contactConstraints по contacts[] (одно idAFConstraint_Contact на контакт).
	// setup contact constraints
	SetupContactConstraints();

#ifdef AF_TIMINGS
	timer_collision.Stop();
#endif

	// [EN] Original comment: "evaluate constraint equations": rebuilds J/c/lo/hi for primary and auxiliary constraints and registers contact constraints as frame constraints.
	// [RU] Перевод оригинального комментария: «строим уравнения ограничений»: пересчитывает J/c/lo/hi для primary- и auxiliary-ограничений и регистрирует контактные ограничения как frame-ограничения.
	// evaluate constraint equations
	EvaluateConstraints( timeStep );

	// [EN] Original comment: "apply friction": updates the friction dent scales and lets every constraint apply/add its friction rows (cvar af_skipFriction short-circuits).
	// [RU] Перевод оригинального комментария: «применяем трение»: обновляет dent-масштабы трения и позволяет каждому ограничению применить/добавить свои строки трения (cvar af_skipFriction обрывает всё).
	// apply friction
	ApplyFriction( timeStep, endTimeMSec );

	// [EN] Original comment: "add frame constraints": appends the frameConstraints (contacts + friction constraints) to auxiliaryConstraints so the LCP solves them this frame.
	// [RU] Перевод оригинального комментария: «добавляем frame-ограничения»: дописывает frameConstraints (контакты + ограничения трения) в auxiliaryConstraints, чтобы LCP решила их в этом кадре.
	// add frame constraints
	AddFrameConstraints();

#ifdef AF_TIMINGS
		// [EN] Timing-only locals (inside #ifdef AF_TIMINGS): i loop index; numPrimary / numAuxiliary = total number of Jacobian rows solved in the primary and auxiliary phases (reported by af_showTimings).
		// [RU] Локальные переменные только для таймингов (внутри #ifdef AF_TIMINGS): i — индекс цикла; numPrimary / numAuxiliary — суммарное число строк якобианов в primary- и auxiliary-фазах (выводится при af_showTimings).
	int i, numPrimary = 0, numAuxiliary = 0;
	for ( i = 0; i < primaryConstraints.Num(); i++ ) {
		numPrimary += primaryConstraints[i]->J1.GetNumRows();
	}
	for ( i = 0; i < auxiliaryConstraints.Num(); i++ ) {
		numAuxiliary += auxiliaryConstraints[i]->J1.GetNumRows();
	}
	timer_pc.Start();
#endif

	// [EN] Original comment: "factor matrices for primary constraints": tree factorization (idAFTree::Factor) so primary forces can be solved cheaply next.
	// [RU] Перевод оригинального комментария: «факторизуем матрицы для primary-ограничений»: факторизация деревьев (idAFTree::Factor), чтобы дешёво решить силы primary-ограничений далее.
	// factor matrices for primary constraints
	PrimaryFactor();

	// [EN] Original comment: "calculate forces on bodies after applying primary constraints": solves the tree multipliers and adds their forces into body->totalForce.
	// [RU] Перевод оригинального комментария: «вычисляем силы на тела после применения primary-ограничений»: решает множители дерева и добавляет их силы в body->totalForce.
	// calculate forces on bodies after applying primary constraints
	PrimaryForces( timeStep );

#ifdef AF_TIMINGS
	timer_pc.Stop();
	timer_ac.Start();
#endif

	// [EN] Original comment: "calculate and apply auxiliary constraint forces": assembles and solves the LCP for auxiliary+frame constraints and re-runs PrimaryForces().
	// [RU] Перевод оригинального комментария: «вычисляем и применяем силы вспомогательных ограничений»: собирает и решает LCP для auxiliary+frame ограничений и повторно вызывает PrimaryForces().
	// calculate and apply auxiliary constraint forces
	AuxiliaryForces( timeStep );

#ifdef AF_TIMINGS
	timer_ac.Stop();
#endif

	// [EN] Original comment: "evolve current state to next state": integrates next velocities/poses, projects contact velocities and applies friction damping.
	// [RU] Перевод оригинального комментария: «эволюция текущего состояния в следующее»: интегрирует следующие скорости/позы, проецирует контактные скорости и применяет демпфирование трением.
	// evolve current state to next state
	Evolve( timeStep );

	// [EN] Original comment: "debug graphics": draws AF debug visuals according to af_show* cvars (no-op in release without debug visualisation).
	// [RU] Перевод оригинального комментария: «отладочная графика»: рисует отладочные визуализации AF по cvar af_show* (без отладочной визуализации — пустышка).
	// debug graphics
	DebugDraw();

	// [EN] Original comment: "clear external forces on all bodies": zeroes externalForce in current and next states (forces are re-applied every frame; gravity is added again below).
	// [RU] Перевод оригинального комментария: «очищаем внешние силы на всех телах»: обнуляет externalForce в состояниях current и next (силы прикладываются заново каждый кадр; гравитация снова добавляется ниже).
	// clear external forces on all bodies
	ClearExternalForce();

	// [EN] Original comment: "apply contact force to other entities": calls ApplyContactForces(), which is an empty function in the original (#if 0 body) — contact forces on other entities are handled by CollisionImpulse()/Collide(), not here.
	// [RU] Перевод оригинального комментария: «применяем контактные силы к другим сущностям»: вызывает ApplyContactForces(), которая в оригинале пустая (#if 0) — силы на другие сущности передаются через CollisionImpulse()/Collide(), а не здесь.
	// apply contact force to other entities
	ApplyContactForces();

	// [EN] Original comment: "remove all frame constraints": truncates auxiliaryConstraints back and clears frameConstraints (the frame-only entries and friction rows are gone before collisions are checked).
	// [RU] Перевод оригинального комментария: «удаляем все frame-ограничения»: обрезает auxiliaryConstraints и очищает frameConstraints (однокадровые записи и строки трения убираются до проверки столкновений).
	// remove all frame constraints
	RemoveFrameConstraints();

#ifdef AF_TIMINGS
	timer_collision.Start();
#endif

	// [EN] Original comment: "check for collisions between current and next state": sweeps each body's clip model along the motion and pulls the next pose back to the impact point on hits (fills collisions[]).
	// [RU] Перевод оригинального комментария: «проверяем столкновения между текущим и следующим состоянием»: протягивает клип-модель каждого тела вдоль движения и при попадании откатывает следующую позу к точке удара (заполняет collisions[]).
	// check for collisions between current and next state
	CheckForCollisions( timeStep );

#ifdef AF_TIMINGS
	timer_collision.Stop();
#endif

	// [EN] Original comment: "swap the current and next state": makes the just-integrated state "current" so all following code and the next frame see it.
	// [RU] Перевод оригинального комментария: «меняем местами текущее и следующее состояния»: только что проинтегрированное состояние становится «current», его видят весь последующий код и следующий кадр.
	// swap the current and next state
	SwapStates();

	// [EN] Original comment: "make sure all clip models are disabled in case they were enabled for self collision". SetupCollisionForBody() enabled per-body clip models during the contact/collision queries; DisableClip() (defined later in this file) disables all body clip models again. Only done when self-collision is on (and not skipped by cvar) because those are the only cases where models were enabled.
	// [RU] Перевод оригинального комментария: «убеждаемся, что все клип-модели отключены, если они включались для самоколлизии». SetupCollisionForBody() включал клип-модели тел при запросах контактов/столкновений; DisableClip() (определена ниже в файле) снова отключает все клип-модели тел. Выполняется только при включённой самоколлизии (и не пропущенной cvar), т.к. только тогда модели включались.
	// make sure all clip models are disabled in case they were enabled for self collision
	if ( selfCollision && !af_skipSelfCollision.GetBool() ) {
		DisableClip();
	}

	// [EN] Original comment: "apply collision impulses": calls CollisionImpulse() for every collected collision (impulse to the other entity + Collide() callback). If any Collide() returns true (hit consumed), current.atRest = gameLocal.time and comeToRest = true — note this immediately makes TestIfAtRest() below return true at once.
	// [RU] Перевод оригинального комментария: «применяем импульсы столкновений»: вызывает CollisionImpulse() для каждого собранного столкновения (импульс другой сущности + колбэк Collide()). Если какой-либо Collide() вернул true (удар поглощён), ставятся current.atRest = gameLocal.time и comeToRest = true — из-за этого TestIfAtRest() ниже сразу вернёт true.
	// apply collision impulses
	if ( ApplyCollisions( timeStep ) ) {
		current.atRest = gameLocal.time;
		comeToRest = true;
	}

	// [EN] Original comment: "test if the simulation can be suspended because the whole figure is at rest". comeToRest is a member flag (default true, script SetComeToRest) gating the sleep logic; if the figure rests -> Rest(), otherwise ActivateContactEntities() wakes all entities we currently touch.
	// [RU] Перевод оригинального комментария: «проверяем, можно ли приостановить симуляцию, потому что вся фигура в покое». comeToRest — член-флаг (по умолчанию true, из скрипта SetComeToRest), разрешающий логику сна; если фигура отдыхает -> Rest(), иначе ActivateContactEntities() будит все сущности, которых мы сейчас касаемся.
	// test if the simulation can be suspended because the whole figure is at rest
	if ( comeToRest && TestIfAtRest( timeStep ) ) {
		Rest();
	} else {
		ActivateContactEntities();
	}

	// [EN] Original comment: "add gravitational force": adds m*g to the fresh current->externalForce (cleared earlier), preparing gravity for the next frame.
	// [RU] Перевод оригинального комментария: «добавляем гравитационную силу»: прибавляет m*g к свежему current->externalForce (очищен ранее), подготавливая гравитацию на следующий кадр.
	// add gravitational force
	AddGravity();

	// [EN] Original comment: "move the af velocity back into the world frame": adds back current.pushVelocity and resets it (it is repopulated by SetPushed while the entity sits on moving geometry).
	// [RU] Перевод оригинального комментария: «переводим скорость AF обратно в мировую систему»: прибавляет обратно current.pushVelocity и обнуляет её (она заново заполняется SetPushed, пока сущность находится на движущейся геометрии).
	// move the af velocity back into the world frame
	AddPushVelocity( current.pushVelocity );
	current.pushVelocity.Zero();

	// [EN] Safety check: if the figure's absolute bounding box is completely outside the world bounds (idPhysics_Base::IsOutsideWorld()), print a warning with the entity name/class and body 0 origin, then put the figure to rest (so a fallen-out-of-world ragdoll stops simulating).
	// [RU] Проверка безопасности: если абсолютные габариты фигуры полностью вышли за границы мира (idPhysics_Base::IsOutsideWorld()), печатается предупреждение с именем/классом сущности и позицией тела 0, после чего фигура усыпляется (упавший за пределы мира рэгдолл перестаёт моделироваться).
	if ( IsOutsideWorld() ) {
		gameLocal.Warning( "articulated figure moved outside world bounds for entity '%s' type '%s' at (%s)",
							self->name.c_str(), self->GetType()->classname, bodies[0]->current->worldOrigin.ToString(0) );
		Rest();
	}

	// [EN] AF_TIMINGS is active (defined at the top of the file): stop the frame timer and optionally print timings. af_showTimings == 1 -> one line per figure per frame; == 2 -> count figures and print averaged/aggregated lines; the timers are cleared once per endTimeMSec change (when endTimeMSec > lastTimerReset).
	// [RU] AF_TIMINGS активен (определён в начале файла): останавливаем таймер кадра и при необходимости печатаем тайминги. af_showTimings == 1 -> строка на фигуру в кадр; == 2 -> счётчик фигур и агрегированные строки; таймеры очищаются при смене endTimeMSec (когда endTimeMSec > lastTimerReset).
#ifdef AF_TIMINGS
	timer_total.Stop();

		// [EN] Mode 1: print per-figure timings: t = total ms, pc = primary constraints phase (count numPrimary), ac = auxiliary constraints minus lcp time (count numAuxiliary), lcp = LCP solver time, cd = collision/contact detection time.
		// [RU] Режим 1: печать таймингов по фигуре: t — общее время в мс, pc — фаза primary-ограничений (число numPrimary), ac — auxiliary-ограничения без времени lcp (число numAuxiliary), lcp — время решателя LCP, cd — время поиска контактов/столкновений.
	if ( af_showTimings.GetInteger() == 1 ) {
		gameLocal.Printf( "%12s: t %1.4f pc %2d, %1.4f ac %2d %1.4f lcp %1.4f cd %1.4f\n",
						self->name.c_str(),
						timer_total.Milliseconds(),
						numPrimary, timer_pc.Milliseconds(),
						numAuxiliary, timer_ac.Milliseconds() - timer_lcp.Milliseconds(),
						timer_lcp.Milliseconds(), timer_collision.Milliseconds() );
	}
		// [EN] Mode 2: aggregate mode — increments the static figure counter and prints one line per figure only when endTimeMSec has advanced past lastTimerReset.
		// [RU] Режим 2: агрегированный режим — увеличивает статический счётчик фигур и печатает строку на фигуру только когда endTimeMSec перешёл за lastTimerReset.
	else if ( af_showTimings.GetInteger() == 2 ) {
		numArticulatedFigures++;
		if ( endTimeMSec > lastTimerReset ) {
			gameLocal.Printf( "af %d: t %1.4f pc %2d, %1.4f ac %2d %1.4f lcp %1.4f cd %1.4f\n",
							numArticulatedFigures,
							timer_total.Milliseconds(),
							numPrimary, timer_pc.Milliseconds(),
							numAuxiliary, timer_ac.Milliseconds() - timer_lcp.Milliseconds(),
							timer_lcp.Milliseconds(), timer_collision.Milliseconds() );
		}
	}

	// [EN] Once per game frame (endTimeMSec changed): remember the frame time, reset the figure counter and clear/restart all timers so each frame reports its own totals.
	// [RU] Раз за игровой кадр (endTimeMSec изменился): запоминаем время кадра, сбрасываем счётчик фигур и очищаем/перезапускаем все таймеры, чтобы каждый кадр отчитывался своими итогами.
	if ( endTimeMSec > lastTimerReset ) {
		lastTimerReset = endTimeMSec;
		numArticulatedFigures = 0;
		timer_total.Clear();
		timer_pc.Clear();
		timer_ac.Clear();
		timer_collision.Clear();
		timer_lcp.Clear();
	}
#endif

	// [EN] At least one simulated step was performed this frame: return true to the caller (e.g. idEntity physics tick).
	// [RU] За этот кадр выполнен как минимум один шаг симуляции: возвращаем вызывающему true (например, физическому тику idEntity).
	return true;
}

/*
================
idPhysics_AF::UpdateTime
================
*/
/*
====================
[EN] UpdateTime: empty override of the idPhysics interface method (no-op). idPhysics::UpdateTime is used to shift the end time of active linear/angular moves when an entity is teleported; idPhysics_AF has no timed moves — its clock is simply gameLocal.time (see GetTime()) and the simulation advances only in Evaluate() — so there is nothing to update.
     @param endTimeMSec [EN] new game time in milliseconds; ignored in the original code.
                        [RU] новое игровое время в миллисекундах; в оригинале игнорируется.
[RU] UpdateTime: пустое переопределение метода интерфейса idPhysics (заглушка). idPhysics::UpdateTime служит для сдвига конечного времени активных линейных/угловых перемещений при телепортации сущности; у idPhysics_AF нет перемещений с временем окончания — её часы это просто gameLocal.time (см. GetTime()), а симуляция продвигается только в Evaluate() — обновлять нечего.
     Побочные эффекты: нет.
====================
*/

void idPhysics_AF::UpdateTime( int endTimeMSec ) {
}

/*
================
idPhysics_AF::GetTime
================
*/
/*
	====================
	[EN] idPhysics_AF::GetTime: returns the current game time. Note that it
	     simply reads the global gameLocal.time (milliseconds) instead of any
	     per-figure clock: UpdateTime() is an empty stub for articulated
	     figures, so there is no separate simulation time stored here.
	     @return [EN] Current game time in milliseconds (gameLocal.time).
	             [RU] Текущее игровое время в миллисекундах (gameLocal.time).
	[RU] idPhysics_AF::GetTime: возвращает текущее игровое время. Метод просто
	     читает глобальное gameLocal.time (миллисекунды), а не собственные часы
	     фигуры: UpdateTime() для сочленённых фигур — пустая заглушка, поэтому
	     отдельного времени симуляции здесь не хранится.
	====================
*/
int idPhysics_AF::GetTime( void ) const {
	return gameLocal.time;
}

/*
================
DrawTraceModelSilhouette
================
*/
/*
	====================
	[EN] DrawTraceModelSilhouette: debug helper that draws the silhouette edges
	     of a clip model's trace model (simplified convex collision shape) as
	     seen from a projection point (for example the player's eye). The
	     projection point is converted to the clip model's local space, the trace
	     model finds the edges between front-facing and back-facing polygons, and
	     each such edge is drawn as a red debug arrow. Original behaviour: this
	     is a non-static free function that is not declared in Physics_AF.h, and
	     its only call (inside DebugDraw) is commented out, so it is effectively
	     dead debug code kept for experiments.
	     @param projectionOrigin [EN] World-space point from which the shape is
	                             projected (usually the camera eye position).
	                             [RU] Точка в мировых координатах, из которой
	                             проецируется форма (обычно позиция глаза камеры).
	     @param clipModel [EN] Clip model whose trace model edges are drawn.
	                      [RU] Клип-модель, рёбра трассировочной модели которой
	                      рисуются.
	[RU] DrawTraceModelSilhouette: отладочный помощник, рисующий рёбра силуэта
	     трассировочной модели клип-модели (упрощённой выпуклой формы
	     столкновений) при взгляде из точки проекции (например, из глаза игрока).
	     Точка проекции переводится в локальное пространство клип-модели,
	     трассировочная модель находит рёбра между лицевыми и тыльными
	     полигонами, и каждое такое ребро рисуется красной отладочной стрелкой.
	     Особенность оригинала: это нестатическая свободная функция, не
	     объявленная в Physics_AF.h, а её единственный вызов (внутри DebugDraw)
	     закомментирован, то есть фактически это мёртвый отладочный код.
	====================
*/
void DrawTraceModelSilhouette( const idVec3 &projectionOrigin, const idClipModel *clipModel ) {
	// [EN] i: loop counter over silhouette edges; numSilEdges: how many edges
	//      GetProjectionSilhouetteEdges returned; silEdges[MAX_TRACEMODEL_EDGES]:
	//      encoded silhouette edge indices (sign bit tells which endpoint faces the
	//      viewer), MAX_TRACEMODEL_EDGES = 32 in TraceModel.h; v1, v2: local-space
	//      endpoints of the current edge.
	// [RU] i: счётчик рёбер силуэта; numSilEdges: сколько рёбер вернула
	//      GetProjectionSilhouetteEdges; silEdges[MAX_TRACEMODEL_EDGES]:
	//      закодированные индексы рёбер силуэта (знаковый бит указывает, какой
	//      конец обращён к наблюдателю), MAX_TRACEMODEL_EDGES = 32 в TraceModel.h;
	//      v1, v2: концы текущего ребра в локальном пространстве.
	int i, numSilEdges;
	int silEdges[MAX_TRACEMODEL_EDGES];
	idVec3 v1, v2;
	// [EN] trm: the clip model's trace model (shape description); origin/axis:
	//      current world pose of the clip model, used to move local vertices to world.
	// [RU] trm: трассировочная модель клип-модели (описание формы); origin/axis:
	//      текущее мировое положение клип-модели, переводит локальные вершины в мир.
	const idTraceModel *trm = clipModel->GetTraceModel();
	const idVec3 &origin = clipModel->GetOrigin();
	const idMat3 &axis = clipModel->GetAxis();

	numSilEdges = trm->GetProjectionSilhouetteEdges( ( projectionOrigin - origin ) * axis.Transpose(), silEdges );
	for ( i = 0; i < numSilEdges; i++ ) {
		v1 = trm->verts[ trm->edges[ abs(silEdges[i]) ].v[ INTSIGNBITSET( silEdges[i] ) ] ];
		v2 = trm->verts[ trm->edges[ abs(silEdges[i]) ].v[ INTSIGNBITNOTSET( silEdges[i] ) ] ];
		gameRenderWorld->DebugArrow( colorRed, origin + v1 * axis, origin + v2 * axis, 1 );
	}
}

/*
================
idPhysics_AF::DebugDraw
================
*/
/*
	====================
	[EN] idPhysics_AF::DebugDraw: draws the debug visualisation of this
	     articulated figure (collision shapes, names, mass, inertia, velocity,
	     constraints, trees, highlighted body/constraint). Controlled entirely by
	     the af_* cvars declared in SysCvar.cpp (af_highlightConstraint,
	     af_highlightBody, af_showBodies, af_showConstraints, af_showTrees, ...).
	     Called from Evaluate() on every frame, even while the figure is at rest.
	     Side effect: temporarily overwrites the cvars "cm_drawColor" (collision
	     model debug colour) and restores it to colorRed after each highlight.
	[RU] idPhysics_AF::DebugDraw: рисует отладочную визуализацию этой
	     сочленённой фигуры (формы столкновений, имена, массу, инерцию, скорость,
	     ограничения, деревья, подсвеченное тело/ограничение). Управляется
	     целиком cvar-ами af_* из SysCvar.cpp (af_highlightConstraint,
	     af_highlightBody, af_showBodies, af_showConstraints, af_showTrees, ...).
	     Вызывается из Evaluate() каждый кадр, даже когда фигура в покое.
	     Побочный эффект: временно перезаписывает cvar "cm_drawColor" (цвет
	     отладочной отрисовки моделей столкновений) и возвращает colorRed после
	     каждой подсветки.
	====================
*/
void idPhysics_AF::DebugDraw( void ) {
	// [EN] i: loop counter; body: current body cursor; highlightBody: body named by
	//      af_highlightBody (drawn yellow and skipped in the generic pass);
	//      constrainedBody1/constrainedBody2: body1/body2 of the highlighted constraint
	//      (drawn cyan/blue and skipped in the generic pass; body2 may be NULL for a
	//      world-attached constraint); constraint: current constraint cursor; center:
	//      scratch point for constraint debug icons and labels; axis: local player's
	//      view orientation used as billboard basis for debug text and the marker cone.
	// [RU] i: счётчик циклов; body: текущее тело; highlightBody: тело из
	//      af_highlightBody (рисуется жёлтым и пропускается в общем проходе);
	//      constrainedBody1/constrainedBody2: body1/body2 подсвеченного ограничения
	//      (рисуются голубым/синим и пропускаются в общем проходе; body2 может быть
	//      NULL для ограничения, привязанного к миру); constraint: текущее ограничение;
	//      center: временная точка для значков и подписей ограничений; axis: ориентация
	//      взгляда локального игрока — базис для текста и конуса-маркера.
	int i;
	idAFBody *body, *highlightBody = NULL, *constrainedBody1 = NULL, *constrainedBody2 = NULL;
	idAFConstraint *constraint;
	idVec3 center;
	idMat3 axis;

	// [EN] af_highlightConstraint holds the name of a constraint to highlight; an
	//      empty string disables this block. A yellow debug cone marks the
	//      constraint's centre; the odd offset (axis[2] - axis[1]) * 4.0f is original
	//      code that nudges the cone so it is visible from the player's view.
	// [RU] af_highlightConstraint хранит имя подсвечиваемого ограничения; пустая
	//      строка отключает блок. Жёлтый отладочный конус отмечает центр ограничения;
	//      странное смещение (axis[2] - axis[1]) * 4.0f — код оригинала, слегка
	//      сдвигает конус, чтобы он был виден с точки зрения игрока.
	if ( af_highlightConstraint.GetString()[0] ) {
		constraint = GetConstraint( af_highlightConstraint.GetString() );
		if ( constraint ) {
			constraint->GetCenter( center );
			axis = gameLocal.GetLocalPlayer()->viewAngles.ToMat3();
			gameRenderWorld->DebugCone( colorYellow, center, (axis[2] - axis[1]) * 4.0f, 0.0f, 1.0f, 0 );

			// [EN] Optionally draw the two bodies attached to the highlighted
			//      constraint: body1 cyan, body2 blue (body2 may be NULL = world).
			// [RU] По желанию рисуем два тела подсвеченного ограничения:
			//      body1 голубым, body2 синим (body2 может быть NULL = мир).
			if ( af_showConstrainedBodies.GetBool() ) {
				cvarSystem->SetCVarString( "cm_drawColor", colorCyan.ToString( 0 ) );
				constrainedBody1 = constraint->body1;
				if ( constrainedBody1 ) {
					collisionModelManager->DrawModel( constrainedBody1->clipModel->Handle(), constrainedBody1->clipModel->GetOrigin(),
											constrainedBody1->clipModel->GetAxis(), vec3_origin, 0.0f );
				}
				cvarSystem->SetCVarString( "cm_drawColor", colorBlue.ToString( 0 ) );
				constrainedBody2 = constraint->body2;
				if ( constrainedBody2 ) {
					collisionModelManager->DrawModel( constrainedBody2->clipModel->Handle(), constrainedBody2->clipModel->GetOrigin(),
											constrainedBody2->clipModel->GetAxis(), vec3_origin, 0.0f );
				}
				cvarSystem->SetCVarString( "cm_drawColor", colorRed.ToString( 0 ) );
			}
		}
	}

	// [EN] Draw the body named by af_highlightBody in yellow (overrides the default
	//      model colour; restored to red afterwards).
	// [RU] Рисуем тело из af_highlightBody жёлтым (переопределяет обычный цвет
	//      модели; затем возвращается красный).
	if ( af_highlightBody.GetString()[0] ) {
		highlightBody = GetBody( af_highlightBody.GetString() );
		if ( highlightBody ) {
			cvarSystem->SetCVarString( "cm_drawColor", colorYellow.ToString( 0 ) );
			collisionModelManager->DrawModel( highlightBody->clipModel->Handle(), highlightBody->clipModel->GetOrigin(),
									highlightBody->clipModel->GetAxis(), vec3_origin, 0.0f );
			cvarSystem->SetCVarString( "cm_drawColor", colorRed.ToString( 0 ) );
		}
	}

	// [EN] af_showBodies: draw every body's collision model, skipping bodies already
	//      drawn above as highlighted/constrained so they are not painted twice.
	//      The commented-out DrawTraceModelSilhouette call is original dead debug code.
	// [RU] af_showBodies: рисуем коллизионную модель каждого тела, пропуская тела,
	//      уже нарисованные выше как подсвеченные/связанные ограничением, чтобы не
	//      рисовать их дважды. Закомментированный вызов DrawTraceModelSilhouette —
	//      мёртвый отладочный код оригинала.
	if ( af_showBodies.GetBool() ) {
		for ( i = 0; i < bodies.Num(); i++ ) {
			body = bodies[i];
			if ( body == constrainedBody1 || body == constrainedBody2 ) {
				continue;
			}
			if ( body == highlightBody ) {
				continue;
			}
			collisionModelManager->DrawModel( body->clipModel->Handle(), body->clipModel->GetOrigin(),
										body->clipModel->GetAxis(), vec3_origin, 0.0f );
			//DrawTraceModelSilhouette( gameLocal.GetLocalPlayer()->GetEyePosition(), body->clipModel );
		}
	}

	// [EN] af_showBodyNames: print each body's name as cyan debug text at its origin.
	// [RU] af_showBodyNames: выводим имя каждого тела голубым отладочным текстом в
	//      его точке начала координат.
	if ( af_showBodyNames.GetBool() ) {
		for ( i = 0; i < bodies.Num(); i++ ) {
			body = bodies[i];
			gameRenderWorld->DrawText( body->GetName().c_str(), body->GetWorldOrigin(), 0.08f, colorCyan, gameLocal.GetLocalPlayer()->viewAngles.ToMat3(), 1 );
		}
	}

	// [EN] af_showMass: print each body's mass (1 / inverse mass, two decimals) under
	//      its name. The leading "\n" starts a new line below the body name.
	// [RU] af_showMass: выводим массу каждого тела (1 / обратная масса, два знака)
	//      под именем. Начальный "\n" переносит строку ниже имени тела.
	if ( af_showMass.GetBool() ) {
		for ( i = 0; i < bodies.Num(); i++ ) {
			body = bodies[i];
			gameRenderWorld->DrawText( va( "\n%1.2f", 1.0f / body->GetInverseMass() ), body->GetWorldOrigin(), 0.08f, colorCyan, gameLocal.GetLocalPlayer()->viewAngles.ToMat3(), 1 );
		}
	}

	// [EN] af_showTotalMass: print the figure's total mass above bodies[0].
	//      Original quirk: bodies[0] is accessed without checking that the figure
	//      has at least one body, so enabling this cvar on an empty AF would be unsafe.
	// [RU] af_showTotalMass: выводим общую массу фигуры над bodies[0].
	//      Особенность оригинала: bodies[0] используется без проверки, что в фигуре
	//      есть хотя бы одно тело, поэтому включать этот cvar на пустой AF небезопасно.
	if ( af_showTotalMass.GetBool() ) {
		axis = gameLocal.GetLocalPlayer()->viewAngles.ToMat3();
		gameRenderWorld->DrawText( va( "\n%1.2f", totalMass ), bodies[0]->GetWorldOrigin() + axis[2] * 8.0f, 0.15f, colorCyan, axis, 1 );
	}

	// [EN] af_showInertia: print each body's 3x3 local inertia tensor row by row.
	// [RU] af_showInertia: выводим локальный тензор инерции 3x3 каждого тела
	//      построчно.
	if ( af_showInertia.GetBool() ) {
		for ( i = 0; i < bodies.Num(); i++ ) {
			body = bodies[i];
		// [EN] I: alias (non-const reference, but only read here) for the body's
		//      local inertia tensor; printed as three rows of three values.
		// [RU] I: псевдоним (неконстантная ссылка, но здесь только чтение) для
		//      локального тензора инерции тела; печатается тремя строками по три числа.
			idMat3 &I = body->inertiaTensor;
			gameRenderWorld->DrawText( va( "\n\n\n( %.1f %.1f %.1f )\n( %.1f %.1f %.1f )\n( %.1f %.1f %.1f )",
										I[0].x, I[0].y, I[0].z,
										I[1].x, I[1].y, I[1].z,
										I[2].x, I[2].y, I[2].z ),
										body->GetWorldOrigin(), 0.05f, colorCyan, gameLocal.GetLocalPlayer()->viewAngles.ToMat3(), 1 );
		}
	}

	// [EN] af_showVelocity: draw DebugVelocity arrows for every body. It passes the
	//      clip model id, which AddBody keeps equal to the body index, with linear
	//      scale 0.1 and angular scale 4.0 (see Physics_Base::DrawVelocity).
	// [RU] af_showVelocity: рисуем стрелки скорости каждого тела через DrawVelocity.
	//      Передаётся id клип-модели, который AddBody держит равным индексу тела,
	//      с масштабом линейной скорости 0.1 и угловой 4.0 (см.
	//      Physics_Base::DrawVelocity).
	if ( af_showVelocity.GetBool() ) {
		for ( i = 0; i < bodies.Num(); i++ ) {
			DrawVelocity( bodies[i]->clipModel->GetId(), 0.1f, 4.0f );
		}
	}

	// [EN] af_showConstraints: let every primary constraint draw itself; auxiliary
	//      constraints are drawn too unless af_showPrimaryOnly is set.
	// [RU] af_showConstraints: каждое первичное ограничение рисует себя само;
	//      вспомогательные тоже, если не установлен af_showPrimaryOnly.
	if ( af_showConstraints.GetBool() ) {
		for ( i = 0; i < primaryConstraints.Num(); i++ ) {
			constraint = primaryConstraints[i];
			constraint->DebugDraw();
		}
		if ( !af_showPrimaryOnly.GetBool() ) {
			for ( i = 0; i < auxiliaryConstraints.Num(); i++ ) {
				constraint = auxiliaryConstraints[i];
				constraint->DebugDraw();
			}
		}
	}

	// [EN] af_showConstraintNames: print each constraint's name at its centre point
	//      (auxiliary ones only when af_showPrimaryOnly is off).
	// [RU] af_showConstraintNames: выводим имя каждого ограничения в его центре
	//      (вспомогательные — только если af_showPrimaryOnly выключен).
	if ( af_showConstraintNames.GetBool() ) {
		for ( i = 0; i < primaryConstraints.Num(); i++ ) {
			constraint = primaryConstraints[i];
			constraint->GetCenter( center );
			gameRenderWorld->DrawText( constraint->GetName().c_str(), center, 0.08f, colorCyan, gameLocal.GetLocalPlayer()->viewAngles.ToMat3(), 1 );
		}
		if ( !af_showPrimaryOnly.GetBool() ) {
			for ( i = 0; i < auxiliaryConstraints.Num(); i++ ) {
				constraint = auxiliaryConstraints[i];
				constraint->GetCenter( center );
				gameRenderWorld->DrawText( constraint->GetName().c_str(), center, 0.08f, colorCyan, gameLocal.GetLocalPlayer()->viewAngles.ToMat3(), 1 );
			}
		}
	}

	// [EN] Draw the kinematic trees (arrows from parent body to child body) when
	//      af_showTrees is set, or when af_showActive is set and the figure is not at
	//      rest (current.atRest < 0). Colour depends on the tree index (i + 3).
	// [RU] Рисуем кинематические деревья (стрелки от родителя к дочернему телу), если
	//      задан af_showTrees или если задан af_showActive и фигура не в покое
	//      (current.atRest < 0). Цвет зависит от номера дерева (i + 3).
	if ( af_showTrees.GetBool() || ( af_showActive.GetBool() && current.atRest < 0 ) ) {
		for ( i = 0; i < trees.Num(); i++ ) {
			trees[i]->DebugDraw( idStr::ColorForIndex( i+3 ) );
		}
	}
}

/*
================
idPhysics_AF::idPhysics_AF
================
*/
/*
	====================
	[EN] idPhysics_AF: constructor. Creates an empty articulated figure: all body,
	     constraint, tree, contact and collision lists are empty, changedAF is true
	     (so the first Evaluate() builds the trees), no master body is bound.
	     Creates the LCP (linear complementarity problem) solver used for all
	     constraint equations, resets current/saved physics state (active, not at
	     rest, last step = one usercmd = 16 ms) and assigns all default tuning
	     parameters (friction, bounciness, suspension thresholds, time scale,
	     friction dents and behaviour flags). Bodies and constraints are attached
	     later with AddBody()/AddConstraint(); this object takes ownership of them
	     and frees them in the destructor.
	[RU] idPhysics_AF: конструктор. Создаёт пустую сочленённую фигуру: все списки
	     тел, ограничений, деревьев, контактов и коллизий пусты, changedAF = true
	     (поэтому первый Evaluate() построит деревья), мастер-тело не привязано.
	     Создаёт решатель LCP (linear complementarity problem — задача линейной
	     дополнительности), используемый для всех уравнений ограничений, сбрасывает
	     состояние current/saved (активна, не в покое, последний шаг = один usercmd =
	     16 мс) и задаёт все параметры по умолчанию (трение, упругость, пороги
	     приостановки, масштаб времени, «зубцы» трения и флаги поведения). Тела и
	     ограничения добавляются позже через AddBody()/AddConstraint(); объект
	     становится их владельцем и освобождает их в деструкторе.
	====================
*/
idPhysics_AF::idPhysics_AF( void ) {
	// [EN] Start with every list empty: trees, bodies, constraints, primary/auxiliary/
	//      frame constraints, contact constraints and collision records. changedAF =
	//      true forces BuildTrees() on the next Evaluate(); masterBody == NULL means the
	//      figure is not bound to a master entity yet.
	// [RU] Начинаем со всеми пустыми списками: деревья, тела, ограничения,
	//      первичные/вспомогательные/кадровые ограничения, контактные ограничения и
	//      записи коллизий. changedAF = true заставит следующий Evaluate() вызвать
	//      BuildTrees(); masterBody == NULL — фигура ещё не привязана к мастеру.
	trees.Clear();
	bodies.Clear();
	constraints.Clear();
	primaryConstraints.Clear();
	auxiliaryConstraints.Clear();
	frameConstraints.Clear();
	contacts.Clear();
	collisions.Clear();
	changedAF = true;
	masterBody = NULL;

	// [EN] Allocate the LCP solver used to solve the constraint/contact complementarity
	//      problem; AllocSymmetric() picks the symmetric-matrix variant. Owned by this
	//      object, deleted in the destructor.
	// [RU] Выделяем решатель LCP для задачи дополнительности ограничений/контактов;
	//      AllocSymmetric() выбирает вариант для симметричных матриц. Принадлежит
	//      объекту, удаляется в деструкторе.
	lcp = idLCP::AllocSymmetric();

	// [EN] current/saved: AFPState_t fast-changing figure state. Zero everything,
	//      then atRest = -1 (negative means "active, not at rest"; a non-negative
	//      value stores the game time when the figure came to rest), lastTimeStep =
	//      USERCMD_MSEC (1000/60 = 16 ms nominal usercmd frame) and saved = current.
	// [RU] current/saved: быстро меняющееся состояние фигуры AFPState_t. Обнуляем,
	//      затем atRest = -1 (отрицательное значение — «активна, не в покое»;
	//      неотрицательное хранит игровое время, когда фигура успокоилась),
	//      lastTimeStep = USERCMD_MSEC (1000/60 = 16 мс — номинальный кадр usercmd) и
	//      saved = current.
	memset( &current, 0, sizeof( current ) );
	current.atRest = -1;
	current.lastTimeStep = USERCMD_MSEC;
	saved = current;

	// [EN] Default per-body friction coefficients (dimensionless, 0..1; copied to a
	//      body by AddBody() when the body's own friction is negative), default
	//      bounciness (0.4), totalMass (recomputed in BuildTrees) and forceTotalMass
	//      (<= 0: disabled; if > 0 BuildTrees rescales all masses to this total).
	// [RU] Коэффициенты трения по умолчанию для тел (безразмерные, 0..1; копируются
	//      телу в AddBody(), если его собственное трение отрицательно), упругость по
	//      умолчанию (0.4), totalMass (пересчитывается в BuildTrees) и forceTotalMass
	//      (<= 0 — отключено; при > 0 BuildTrees перемасштабирует все массы к этой сумме).
	linearFriction = 0.005f;
	angularFriction = 0.005f;
	contactFriction = 0.8f;
	bouncyness = 0.4f;
	totalMass = 0.0f;
	forceTotalMass = -1.0f;

	// [EN] Suspension ("at rest") thresholds: suspendVelocity = (linear velocity,
	//      angular velocity) above which the figure may not be suspended;
	//      suspendAcceleration = the same for accelerations. Original quirk: the second
	//      component of suspendAcceleration is set from SUSPEND_LINEAR_ACCELERATION
	//      (20) instead of the existing SUSPEND_ANGULAR_ACCELERATION (30), which is
	//      therefore unused. noMoveTime is the time in seconds the figure must barely
	//      move; noMoveTranslation/noMoveRotation are tolerances (world units / degrees);
	//      minMoveTime/maxMoveTime = -1 disable the min/max suspension time limits;
	//      impulseThreshold (500) is the minimum impulse length that wakes the figure.
	// [RU] Пороги приостановки («покоя»): suspendVelocity = (линейная скорость,
	//      угловая скорость), выше которых фигуру нельзя усыпить; suspendAcceleration —
	//      то же для ускорений. Особенность оригинала: вторая компонента
	//      suspendAcceleration заполняется из SUSPEND_LINEAR_ACCELERATION (20), а не из
	//      существующей SUSPEND_ANGULAR_ACCELERATION (30), которая поэтому не
	//      используется. noMoveTime — сколько секунд фигура должна почти не двигаться;
	//      noMoveTranslation/noMoveRotation — допуски (мировые юниты / градусы);
	//      minMoveTime/maxMoveTime = -1 отключают ограничения минимального/максимального
	//      времени симуляции; impulseThreshold (500) — минимальная длина импульса,
	//      который будит фигуру.
	suspendVelocity.Set( SUSPEND_LINEAR_VELOCITY, SUSPEND_ANGULAR_VELOCITY );
	suspendAcceleration.Set( SUSPEND_LINEAR_ACCELERATION, SUSPEND_LINEAR_ACCELERATION );
	noMoveTime = NO_MOVE_TIME;
	noMoveTranslation = NO_MOVE_TRANSLATION_TOLERANCE;
	noMoveRotation = NO_MOVE_ROTATION_TOLERANCE;
	minMoveTime = MIN_MOVE_TIME;
	maxMoveTime = MAX_MOVE_TIME;
	impulseThreshold = IMPULSE_THRESHOLD;

	// [EN] timeScale: slow-motion multiplier applied to the time step (1.0 = normal);
	//      timeScaleRampStart/End: game time interval in seconds over which the time
	//      scale is ramped; both 0.0 disables the ramp (see Evaluate).
	// [RU] timeScale: множитель замедления времени для шага симуляции (1.0 = норма);
	//      timeScaleRampStart/End: интервал игрового времени в секундах, на котором
	//      масштаб времени плавно меняется; оба 0.0 отключают рампу (см. Evaluate).
	timeScale = 1.0f;
	timeScaleRampStart = 0.0f;
	timeScaleRampEnd = 0.0f;

	// [EN] Joint and contact friction overrides are off by default. scale is a
	//      multiplier for joint/contact friction (0 = not used, the Get*Scale methods
	//      fall back to cvars or 1.0); dent is a temporary dip of the friction factor
	//      from 1 down to "dent" and back between dentStart and dentEnd (seconds of
	//      game time); dentScale is the computed current dent multiplier.
	// [RU] Переопределения трения шарниров и контактов по умолчанию выключены. scale —
	//      множитель трения шарниров/контактов (0 = не используется, методы
	//      Get*Scale откатываются к cvar-ам или 1.0); dent — временное снижение
	//      множителя трения с 1 до "dent" и обратно между dentStart и dentEnd
	//      (секунды игрового времени); dentScale — вычисленный текущий множитель.
	jointFrictionScale = 0.0f;
	jointFrictionDent = 0.0f;
	jointFrictionDentStart = 0.0f;
	jointFrictionDentEnd = 0.0f;
	jointFrictionDentScale = 0.0f;

	contactFrictionScale = 0.0f;
	contactFrictionDent = 0.0f;
	contactFrictionDentStart = 0.0f;
	contactFrictionDentEnd = 0.0f;
	contactFrictionDentScale = 0.0f;

	// [EN] Behaviour flags. enableCollision: collide with the world/other objects;
	//      selfCollision: bodies of this same figure may collide with each other;
	//      comeToRest: the whole figure may be suspended when it stops moving;
	//      linearTime: use the O(n) linear-time tree algorithm (matches the default
	//      af_useLinearTime = 1); noImpact: if true external impacts do not wake the
	//      figure; worldConstraintsLocked: if true Translate/Rotate leave constraints
	//      attached to the world in place; forcePushable: a master-bound figure can
	//      still be pushed.
	// [RU] Флаги поведения. enableCollision: столкновения с миром/другими объектами;
	//      selfCollision: тела этой же фигуры могут сталкиваться друг с другом;
	//      comeToRest: вся фигура может быть усыплена при остановке; linearTime:
	//      использовать линейный по времени древовидный алгоритм (совпадает с
	//      af_useLinearTime = 1 по умолчанию); noImpact: при true внешние удары не
	//      будят фигуру; worldConstraintsLocked: при true Translate/Rotate не двигают
	//      привязанные к миру ограничения; forcePushable: привязанную к мастеру фигуру
	//      всё равно можно толкать.
	enableCollision = true;
	selfCollision = true;
	comeToRest = true;
	linearTime = true;
	noImpact = false;
	worldConstraintsLocked = false;
	forcePushable = false;

	// [EN] AF_TIMINGS is a file-level debug define. lastTimerReset is actually the
	//      file-scope static int declared near the top of Physics_AF.cpp (there is no
	//      such member in idPhysics_AF): resetting it here clears the shared timer
	//      reset timestamp used by Evaluate()'s optional timing printout.
	// [RU] AF_TIMINGS — отладочный define уровня файла. lastTimerReset на самом деле
	//      статическая переменная файла, объявленная в начале Physics_AF.cpp (такого
	//      члена в idPhysics_AF нет): сброс здесь обнуляет общую метку сброса таймеров,
	//      используемую необязательным выводом таймингов в Evaluate().
#ifdef AF_TIMINGS
	lastTimerReset = 0;
#endif
}

/*
================
idPhysics_AF::~idPhysics_AF
================
*/
/*
	====================
	[EN] ~idPhysics_AF: destructor. Releases everything the figure owns: deletes
	     all trees, all bodies (each ~idAFBody deletes its own clip model), all
	     constraints, all pre-allocated contact constraints, the LCP solver and
	     the optional masterBody. Does not touch the owner entity (self).
	[RU] ~idPhysics_AF: деструктор. Освобождает всё, чем владеет фигура: удаляет
	     все деревья, все тела (каждый ~idAFBody удаляет свою клип-модель), все
	     ограничения, все заранее выделенные контактные ограничения, решатель LCP и
	     необязательное masterBody. Владеющую сущность (self) не трогает.
	====================
*/
idPhysics_AF::~idPhysics_AF( void ) {
	// [EN] i: shared loop counter for the bodies, constraints and contact constraint
	//      deletion loops below.
	// [RU] i: общий счётчик циклов удаления тел, ограничений и контактных
	//      ограничений ниже.
	int i;

	// [EN] Delete every idAFTree object and clear the trees list.
	// [RU] Удаляем все объекты idAFTree и очищаем список trees.
	trees.DeleteContents( true );

	// [EN] Delete all bodies; the figure owns them (AddBody transferred ownership),
	//      and each body's destructor also deletes its clipModel.
	// [RU] Удаляем все тела; фигура владеет ими (AddBody передал владение), и
	//      деструктор каждого тела также удаляет его clipModel.
	for ( i = 0; i < bodies.Num(); i++ ) {
		delete bodies[i];
	}

	// [EN] Delete all persistent constraints. Transient frame constraints and contact
	//      constraints live in other lists (frameConstraints, contactConstraints) and
	//      are not deleted here, because they are owned by their creators or pooled.
	// [RU] Удаляем все постоянные ограничения. Транзиентные кадровые и контактные
	//      ограничения хранятся в других списках (frameConstraints, contactConstraints)
	//      и здесь не удаляются, так как принадлежат своим создателям или пулируются.
	for ( i = 0; i < constraints.Num(); i++ ) {
		delete constraints[i];
	}

	// [EN] Contact constraints are pooled: SetupContactConstraints pre-allocates them
	//      with AssureSizeAlloc and only the first Num() are live. The destructor first
	//      sets Num() to NumAllocated() (whole capacity) and then deletes every
	//      allocated slot. This is the original code: it deletes all pooled slots,
	//      not just the currently active Num() entries.
	// [RU] Контактные ограничения пулируются: SetupContactConstraints заранее выделяет
	//      их через AssureSizeAlloc, и живыми являются только первые Num(). Деструктор
	//      сначала ставит Num() = NumAllocated() (вся ёмкость), а затем удаляет каждый
	//      выделенный слот. Так в оригинале: удаляются все слоты пула, а не только
	//      активные Num() записей.
	contactConstraints.SetNum( contactConstraints.NumAllocated(), false );
	for ( i = 0; i < contactConstraints.NumAllocated(); i++ ) {
		delete contactConstraints[i];
	}

	// [EN] Free the LCP solver allocated in the constructor.
	// [RU] Освобождаем решатель LCP, выделенный в конструкторе.
	delete lcp;

	// [EN] Free the artificial master body created by SetMaster() when bound to a master.
	// [RU] Освобождаем искусственное мастер-тело, созданное SetMaster() при привязке к мастеру.
	if ( masterBody ) {
		delete masterBody;
	}
}

/*
================
idPhysics_AF_SavePState
================
*/
/*
	====================
	[EN] idPhysics_AF_SavePState: free helper that writes one AFPState_t
	     (the fast-changing figure state: atRest, noMoveTime, activateTime,
	     lastTimeStep and pushVelocity) to a savegame. Used by idPhysics_AF::Save
	     for both the current and the saved state. atRest is a game time in ms
	     (or -1), the float times are in seconds except lastTimeStep (seconds of
	     the last simulation step), pushVelocity is an idVec6 (linear + angular).
	     @param saveFile [EN] Savegame writer supplied by the save system.
	                     [RU] Объект записи сохранения, переданный системой сохранений.
	     @param state [EN] State structure to write (read-only).
	                  [RU] Записываемая структура состояния (только чтение).
	[RU] idPhysics_AF_SavePState: свободная вспомогательная функция, записывающая
	     одну AFPState_t (быстро меняющееся состояние фигуры: atRest, noMoveTime,
	     activateTime, lastTimeStep и pushVelocity) в сохранение. Используется
	     idPhysics_AF::Save для текущего и сохранённого состояний. atRest — игровое
	     время в мс (или -1), дробные времена в секундах, кроме lastTimeStep (секунды
	     последнего шага симуляции), pushVelocity — idVec6 (линейная + угловая).
	====================
*/
void idPhysics_AF_SavePState( idSaveGame *saveFile, const AFPState_t &state ) {
	saveFile->WriteInt( state.atRest );
	saveFile->WriteFloat( state.noMoveTime );
	saveFile->WriteFloat( state.activateTime );
	saveFile->WriteFloat( state.lastTimeStep );
	saveFile->WriteVec6( state.pushVelocity );
}

/*
================
idPhysics_AF_RestorePState
================
*/
/*
	====================
	[EN] idPhysics_AF_RestorePState: free helper that reads one AFPState_t from a
	     savegame in exactly the order written by idPhysics_AF_SavePState.
	     @param saveFile [EN] Savegame reader supplied by the save system.
	                     [RU] Объект чтения сохранения, переданный системой сохранений.
	     @param state [EN] State structure to fill (modified in place).
	                  [RU] Заполняемая структура состояния (изменяется на месте).
	[RU] idPhysics_AF_RestorePState: свободная вспомогательная функция, читающая
	     одну AFPState_t из сохранения ровно в порядке, записанном
	     idPhysics_AF_SavePState.
	====================
*/
void idPhysics_AF_RestorePState( idRestoreGame *saveFile, AFPState_t &state ) {
	saveFile->ReadInt( state.atRest );
	saveFile->ReadFloat( state.noMoveTime );
	saveFile->ReadFloat( state.activateTime );
	saveFile->ReadFloat( state.lastTimeStep );
	saveFile->ReadVec6( state.pushVelocity );
}

/*
================
idPhysics_AF::Save
================
*/
/*
	====================
	[EN] idPhysics_AF::Save: serialises the mutable state of the articulated
	     figure to a savegame. The figure structure itself (which bodies and
	     constraints exist, their names and layout) is saved and recreated by the
	     owner entity (idAFEntity), as the original comment notes. Order: current
	     and saved AFPState_t, body count + each idAFBody::Save, has-master flag +
	     optional masterBody->Save, constraint count + each idAFConstraint::Save,
	     changedAF, then all tuning scalars (frictions, masses, suspension
	     settings, time scale, friction scales/dents) and all bool behaviour flags.
	     Not saved (rebuilt at runtime): trees, primary/auxiliary/frame/contact
	     constraint lists, collisions, the LCP solver.
	     @param saveFile [EN] Savegame writer supplied by the save system.
	                     [RU] Объект записи сохранения, переданный системой сохранений.
	[RU] idPhysics_AF::Save: сериализует изменяемое состояние сочленённой фигуры в
	     сохранение. Сама структура фигуры (какие тела и ограничения есть, их имена и
	     расположение) сохраняется и пересоздаётся владеющей сущностью (idAFEntity), как
	     отмечено в оригинальном комментарии. Порядок: current и saved AFPState_t,
	     число тел + idAFBody::Save для каждого, флаг наличия мастера + необязательный
	     masterBody->Save, число ограничений + idAFConstraint::Save для каждого,
	     changedAF, затем все настраиваемые скаляры (трение, массы, пороги
	     приостановки, масштаб времени, множители/зубцы трения) и все булевы флаги
	     поведения. Не сохраняются (перестраиваются в рантайме): деревья, списки
	     первичных/вспомогательных/кадровых/контактных ограничений, коллизии, решатель LCP.
	====================
*/
void idPhysics_AF::Save( idSaveGame *saveFile ) const {
	// [EN] i: loop counter for bodies and constraints serialisation loops.
	// [RU] i: счётчик циклов сериализации тел и ограничений.
	int i;

	// [EN] Original comment: the articulated figure structure is handled by the owner
	//      entity (idAFEntity saves/recreates bodies and constraints itself).
	// [RU] Оригинальный комментарий: структура сочленённой фигуры обрабатывается
	//      владеющей сущностью (idAFEntity сама сохраняет/пересоздаёт тела и ограничения).
	// the articulated figure structure is handled by the owner

	// [EN] Write current and saved AFPState_t (the original comment notes that the
	//      articulated figure structure itself is handled by the owner entity).
	// [RU] Пишем current и saved AFPState_t (оригинальный комментарий отмечает, что
	//      сама структура сочленённой фигуры сохраняется владеющей сущностью).
	idPhysics_AF_SavePState( saveFile, current );
	idPhysics_AF_SavePState( saveFile, saved );

	// [EN] Body count, then each body's own Save(); then a bool flag telling whether a
	//      master body follows, and its data if present.
	// [RU] Число тел, затем Save() каждого тела; затем булев флаг наличия
	//      мастер-тела и его данные, если оно есть.
	saveFile->WriteInt( bodies.Num() );
	for ( i = 0; i < bodies.Num(); i++ ) {
		bodies[i]->Save( saveFile );
	}
	if ( masterBody ) {
		saveFile->WriteBool( true );
		masterBody->Save( saveFile );
	} else {
		saveFile->WriteBool( false );
	}

	// [EN] Constraint count, then each constraint's own Save().
	// [RU] Число ограничений, затем Save() каждого ограничения.
	saveFile->WriteInt( constraints.Num() );
	for ( i = 0; i < constraints.Num(); i++ ) {
		constraints[i]->Save( saveFile );
	}

	// [EN] changedAF flag (forces BuildTrees after load) followed by friction,
	//      bounciness and mass properties and suspension thresholds.
	// [RU] Флаг changedAF (заставит перестроить деревья после загрузки), затем трение,
	//      упругость, массы и пороги приостановки.
	saveFile->WriteBool( changedAF );

	saveFile->WriteFloat( linearFriction );
	saveFile->WriteFloat( angularFriction );
	saveFile->WriteFloat( contactFriction );
	saveFile->WriteFloat( bouncyness );
	saveFile->WriteFloat( totalMass );
	saveFile->WriteFloat( forceTotalMass );

	saveFile->WriteVec2( suspendVelocity );
	saveFile->WriteVec2( suspendAcceleration );
	saveFile->WriteFloat( noMoveTime );
	saveFile->WriteFloat( noMoveTranslation );
	saveFile->WriteFloat( noMoveRotation );
	saveFile->WriteFloat( minMoveTime );
	saveFile->WriteFloat( maxMoveTime );
	saveFile->WriteFloat( impulseThreshold );

	// [EN] Time scale and its ramp interval (seconds of game time).
	// [RU] Масштаб времени и интервал его рампы (секунды игрового времени).
	saveFile->WriteFloat( timeScale );
	saveFile->WriteFloat( timeScaleRampStart );
	saveFile->WriteFloat( timeScaleRampEnd );

	// [EN] Joint and contact friction scales and dent parameters.
	// [RU] Множители трения шарниров и контактов и параметры «зубцов» трения.
	saveFile->WriteFloat( jointFrictionScale );
	saveFile->WriteFloat( jointFrictionDent );
	saveFile->WriteFloat( jointFrictionDentStart );
	saveFile->WriteFloat( jointFrictionDentEnd );
	saveFile->WriteFloat( jointFrictionDentScale );

	saveFile->WriteFloat( contactFrictionScale );
	saveFile->WriteFloat( contactFrictionDent );
	saveFile->WriteFloat( contactFrictionDentStart );
	saveFile->WriteFloat( contactFrictionDentEnd );
	saveFile->WriteFloat( contactFrictionDentScale );

	// [EN] Behaviour flags (collision, self collision, come to rest, linear time,
	//      no impact, locked world constraints, force pushable).
	// [RU] Флаги поведения (столкновения, самоколлизии, остановка, линейное время,
	//      отсутствие ударов, блокировка мировых ограничений, принудительная толкаемость).
	saveFile->WriteBool( enableCollision );
	saveFile->WriteBool( selfCollision );
	saveFile->WriteBool( comeToRest );
	saveFile->WriteBool( linearTime );
	saveFile->WriteBool( noImpact );
	saveFile->WriteBool( worldConstraintsLocked );
	saveFile->WriteBool( forcePushable );
}

/*
================
idPhysics_AF::Restore
================
*/
/*
	====================
	[EN] idPhysics_AF::Restore: reads back everything written by Save() in the
	     same order. Precondition (see the original comment): the owner entity has
	     already restored the figure structure (bodies/constraints created with the
	     same count and order), so the stored body and constraint counts are only
	     checked with assert(). Restores current/saved state, each body and
	     constraint, optional masterBody (newly allocated), all tuning values, then
	     forces changedAF = true (overriding the value just read) and calls
	     UpdateClipModels() so all collision models are relinked at the restored
	     poses. Original quirk: the tagline value read into changedAF is overwritten
	     immediately, and a pre-existing masterBody would not be freed before the
	     new one is allocated (the code assumes it is NULL).
	     @param saveFile [EN] Savegame reader supplied by the save system.
	                     [RU] Объект чтения сохранения, переданный системой сохранений.
	[RU] idPhysics_AF::Restore: читает обратно всё, что записал Save(), в том же
	     порядке. Предусловие (см. оригинальный комментарий): владеющая сущность уже
	     восстановила структуру фигуры (тела/ограничения созданы в том же количестве и
	     порядке), поэтому сохранённые числа тел и ограничений лишь сверяются через
	     assert(). Восстанавливает current/saved, каждое тело и ограничение,
	     необязательное masterBody (выделяется заново), все настраиваемые значения,
	     затем принудительно ставит changedAF = true (перезаписывая только что
	     прочитанное значение) и вызывает UpdateClipModels(), чтобы все коллизионные
	     модели привязались заново в восстановленных позах. Особенность оригинала:
	     прочитанный changedAF сразу перезаписывается, а существовавшее masterBody не
	     освобождается перед выделением нового (код рассчитывает, что оно NULL).
	====================
*/
void idPhysics_AF::Restore( idRestoreGame *saveFile ) {
	// [EN] i: loop counter; num: count read from the archive and compared with the
	//      already existing bodies/constraints lists via assert(); hasMaster: flag
	//      telling whether a serialized master body follows.
	// [RU] i: счётчик циклов; num: число, прочитанное из архива и сверяемое с уже
	//      существующими списками тел/ограничений через assert(); hasMaster: флаг
	//      наличия сериализованного мастер-тела.
	int i, num;
	bool hasMaster;

	// [EN] Original comment: the articulated figure structure should already have been
	//      restored by the owner entity before Restore() is called.
	// [RU] Оригинальный комментарий: структура сочленённой фигуры уже должна быть
	//      восстановлена владеющей сущностью до вызова Restore().
	// the articulated figure structure should have already been restored

	// [EN] The figure structure should already have been restored by the owner
	//      entity; restore current and saved AFPState_t.
	// [RU] Структура фигуры уже должна быть восстановлена владеющей сущностью;
	//      восстанавливаем current и saved AFPState_t.
	idPhysics_AF_RestorePState( saveFile, current );
	idPhysics_AF_RestorePState( saveFile, saved );

	// [EN] Read body count, assert it matches the structure recreated by the owner,
	//      then restore each body's own state.
	// [RU] Читаем число тел, проверяем assert-ом совпадение со структурой,
	//      пересозданной владельцем, затем восстанавливаем состояние каждого тела.
	saveFile->ReadInt( num );
	assert( num == bodies.Num() );
	for ( i = 0; i < bodies.Num(); i++ ) {
		bodies[i]->Restore( saveFile );
	}
	// [EN] Read the has-master flag; if set, allocate a fresh masterBody and restore it.
	// [RU] Читаем флаг наличия мастера; если установлен, выделяем новое masterBody и
	//      восстанавливаем его.
	saveFile->ReadBool( hasMaster );
	if ( hasMaster ) {
		masterBody = new idAFBody();
		masterBody->Restore( saveFile );
	}

	// [EN] Read constraint count, assert it matches, then restore each constraint.
	// [RU] Читаем число ограничений, проверяем assert-ом и восстанавливаем каждое.
	saveFile->ReadInt( num );
	assert( num == constraints.Num() );
	for ( i = 0; i < constraints.Num(); i++ ) {
		constraints[i]->Restore( saveFile );
	}

	// [EN] Restore changedAF and all tuning properties in the same order as Save().
	// [RU] Восстанавливаем changedAF и все настраиваемые свойства в том же порядке,
	//      что и в Save().
	saveFile->ReadBool( changedAF );

	saveFile->ReadFloat( linearFriction );
	saveFile->ReadFloat( angularFriction );
	saveFile->ReadFloat( contactFriction );
	saveFile->ReadFloat( bouncyness );
	saveFile->ReadFloat( totalMass );
	saveFile->ReadFloat( forceTotalMass );

	saveFile->ReadVec2( suspendVelocity );
	saveFile->ReadVec2( suspendAcceleration );
	saveFile->ReadFloat( noMoveTime );
	saveFile->ReadFloat( noMoveTranslation );
	saveFile->ReadFloat( noMoveRotation );
	saveFile->ReadFloat( minMoveTime );
	saveFile->ReadFloat( maxMoveTime );
	saveFile->ReadFloat( impulseThreshold );

	saveFile->ReadFloat( timeScale );
	saveFile->ReadFloat( timeScaleRampStart );
	saveFile->ReadFloat( timeScaleRampEnd );

	saveFile->ReadFloat( jointFrictionScale );
	saveFile->ReadFloat( jointFrictionDent );
	saveFile->ReadFloat( jointFrictionDentStart );
	saveFile->ReadFloat( jointFrictionDentEnd );
	saveFile->ReadFloat( jointFrictionDentScale );

	saveFile->ReadFloat( contactFrictionScale );
	saveFile->ReadFloat( contactFrictionDent );
	saveFile->ReadFloat( contactFrictionDentStart );
	saveFile->ReadFloat( contactFrictionDentEnd );
	saveFile->ReadFloat( contactFrictionDentScale );

	// [EN] Restore the behaviour flags.
	// [RU] Восстанавливаем флаги поведения.
	saveFile->ReadBool( enableCollision );
	saveFile->ReadBool( selfCollision );
	saveFile->ReadBool( comeToRest );
	saveFile->ReadBool( linearTime );
	saveFile->ReadBool( noImpact );
	saveFile->ReadBool( worldConstraintsLocked );
	saveFile->ReadBool( forcePushable );

	// [EN] Regardless of the stored value, the figure is marked as changed so that
	//      Evaluate() rebuilds trees, and all clip models are relinked to the restored
	//      poses. (This overwrites the changedAF value read above - original behaviour.)
	// [RU] Независимо от сохранённого значения фигура помечается изменённой, чтобы
	//      Evaluate() перестроил деревья, а все клип-модели привязываются заново к
	//      восстановленным позам. (Это перезаписывает прочитанный выше changedAF —
	//      поведение оригинала.)
	changedAF = true;

	UpdateClipModels();
}

/*
================
idPhysics_AF::IsClosedLoop
================
*/
/*
	====================
	[EN] idPhysics_AF::IsClosedLoop: returns true if body1 and body2 are already
	     connected through parent links, i.e. walking up the parent chain from
	     each body reaches the same root body. BuildTrees() builds those parent
	     links from earlier primary constraints; connecting two bodies of the same
	     tree with another bilateral constraint would create a closed kinematic
	     loop (cycle), which the primary-constraint solver does not support. The
	     walk assumes the parent links form a forest (no cycles), otherwise it
	     would never terminate.
	     @param body1 [EN] First body to test (must be non-NULL).
	                  [RU] Первое проверяемое тело (должно быть не NULL).
	     @param body2 [EN] Second body to test (must be non-NULL).
	                  [RU] Второе проверяемое тело (должно быть не NULL).
	     @return [EN] true if both bodies have the same tree root (a new constraint
	             between them would close a loop); false otherwise.
	             [RU] true, если у обоих тел один и тот же корень дерева (новое
	             ограничение между ними замкнёт цикл); иначе false.
	[RU] idPhysics_AF::IsClosedLoop: возвращает true, если тела body1 и body2 уже
	     связаны через ссылки parent, то есть подъём по цепочке parent от каждого
	     тела приводит к одному и тому же корню. BuildTrees() строит эти связи из
	     более ранних первичных ограничений; соединение двух тел одного дерева ещё
	     одним двусторонним ограничением создало бы замкнутый кинематический цикл
	     (петлю), который решатель первичных ограничений не поддерживает. Обход
	     предполагает, что связи parent образуют лес (без циклов), иначе он не завершится.
	====================
*/
bool idPhysics_AF::IsClosedLoop( const idAFBody *body1, const idAFBody *body2 ) const {
	// [EN] b1, b2: walkers that climb the parent chain of body1/body2 up to the root
	//      (the body whose parent is NULL).
	// [RU] b1, b2: указатели, поднимающиеся по цепочке parent от body1/body2 до корня
	//      (тела, у которого parent равен NULL).
	const idAFBody *b1, *b2;

	for ( b1 = body1; b1->parent; b1 = b1->parent ) {
	}
	for ( b2 = body2; b2->parent; b2 = b2->parent ) {
	}
	return ( b1 == b2 );
}

/*
================
idPhysics_AF::BuildTrees
================
*/
/*
	====================
	[EN] idPhysics_AF::BuildTrees: rebuilds the constraint partition and the
	     kinematic trees after the figure structure changed (changedAF) or the
	     algorithm cvar af_useLinearTime was toggled. Called from Evaluate().
	     Steps: clear and delete old trees, reset every body's parent, primary
	     constraint, constraints list, children and tree pointers, and sum body
	     masses into totalMass. If forceTotalMass > 0, scale all body masses and
	     inertia tensors so the total becomes forceTotalMass and recompute the
	     inverses. Then, if af_useLinearTime is on, each constraint is added to
	     the constraints list of its body/bodies and classified: it becomes a
	     primary constraint only if body1 has no primary constraint yet, the
	     constraint allows primary (bilateral), body2 exists (not a world
	     constraint) and it does not close a loop and IsClosedLoop() is false.
	     A primary constraint makes body2 the parent of body1 and is appended to
	     body2->children and primaryConstraints; every other constraint is
	     auxiliary. One idAFTree is created per root body (parent == NULL), child
	     bodies are attached to their ancestor's tree, a warning is printed when
	     more than one tree exists, and SortBodies() orders every tree so parents
	     come before children. If af_useLinearTime is off (legacy path), every
	     body becomes its own single-body tree and all constraints are auxiliary,
	     with no parent links and no primary constraints.
	[RU] idPhysics_AF::BuildTrees: перестраивает разбиение ограничений и
	     кинематические деревья после изменения структуры фигуры (changedAF) или
	     переключения cvar-а алгоритма af_useLinearTime. Вызывается из Evaluate().
	     Шаги: очистить и удалить старые деревья, сбросить у каждого тела parent,
	     первичное ограничение, список constraints, children и tree, сложить массы
	     тел в totalMass. Если forceTotalMass > 0, масштабировать массы и тензоры
	     инерции всех тел так, чтобы сумма стала forceTotalMass, и пересчитать
	     обратные величины. Затем, если af_useLinearTime включён, каждое ограничение
	     добавляется в список constraints своих тел и классифицируется: первичным оно
	     становится только если у body1 ещё нет первичного ограничения, ограничение
	     допускает первичность (двустороннее), body2 существует (не мировая привязка)
	     и не замыкает цикл (IsClosedLoop() == false). Первичное ограничение делает
	     body2 родителем body1 и добавляется в body2->children и primaryConstraints;
	     все остальные ограничения — вспомогательные. Для каждого корневого тела
	     (parent == NULL) создаётся idAFTree, дочерние тела прикрепляются к дереву
	     предка, при наличии более одного дерева выводится предупреждение, а
	     SortBodies() упорядочивает каждое дерево так, чтобы родители шли раньше
	     детей. Если af_useLinearTime выключен (старый путь), каждое тело становится
	     отдельным деревом из одного тела, а все ограничения — вспомогательными, без
	     связей parent и без первичных ограничений.
	====================
*/
void idPhysics_AF::BuildTrees( void ) {
	// [EN] i: loop counter; scale: mass/inertia scale factor when forceTotalMass > 0;
	//      b: body cursor; c: constraint cursor; tree: newly created tree object.
	// [RU] i: счётчик циклов; scale: множитель массы/инерции при forceTotalMass > 0;
	//      b: указатель на текущее тело; c: указатель на текущее ограничение;
	//      tree: только что созданный объект дерева.
	int i;
	float scale;
	idAFBody *b;
	idAFConstraint *c;
	idAFTree *tree;

	// [EN] Start from scratch: drop the old primary/auxiliary lists and delete all
	//      old tree objects; the lists keep pointers, BuildTrees rebuilds them.
	// [RU] Начинаем заново: очищаем списки первичных/вспомогательных ограничений и
	//      удаляем все старые деревья; списки хранят указатели, BuildTrees их пересоберёт.
	primaryConstraints.Clear();
	auxiliaryConstraints.Clear();
	trees.DeleteContents( true );

	// [EN] Reset all per-body tree/constraint links and sum up the total mass.
	// [RU] Сбрасываем у всех тел связи с деревом/ограничениями и суммируем общую массу.
	totalMass = 0.0f;
	for ( i = 0; i < bodies.Num(); i++ ) {
		b = bodies[i];
		b->parent = NULL;
		b->primaryConstraint = NULL;
		b->constraints.SetNum( 0, false );
		b->children.Clear();
		b->tree = NULL;
		totalMass += b->mass;
	}

	// [EN] Optional total-mass override: rescale every body's mass and inertia tensor
	//      by the same factor (forceTotalMass / measured totalMass), recompute
	//      invMass = 1/mass and inverseInertiaTensor, then report the forced total.
	// [RU] Необязательное переопределение общей массы: масштабируем массу и тензор
	//      инерции каждого тела одним и тем же множителем (forceTotalMass / сумма
	//      масс), пересчитываем invMass = 1/mass и inverseInertiaTensor, затем
	//      записываем принудительную общую массу.
	if ( forceTotalMass > 0.0f ) {
		scale = forceTotalMass / totalMass;
		for ( i = 0; i < bodies.Num(); i++ ) {
			b = bodies[i];
			b->mass *= scale;
			b->invMass = 1.0f / b->mass;
			b->inertiaTensor *= scale;
			b->inverseInertiaTensor = b->inertiaTensor.Inverse();
		}
		totalMass = forceTotalMass;
	}

	// [EN] Branch 1 (af_useLinearTime = true, default): build a parent/child forest
	//      so that the linear-time tree solver can be used.
	// [RU] Ветка 1 (af_useLinearTime = true, по умолчанию): строим лес «родитель-
	//      потомок», чтобы использовать линейный по времени древовидный решатель.
	if ( af_useLinearTime.GetBool() ) {

		for ( i = 0; i < constraints.Num(); i++ ) {
			c = constraints[i];

		// [EN] Register the constraint on both bodies it connects (if body2 != NULL).
		// [RU] Регистрируем ограничение на обоих телах, которые оно связывает
		//      (если body2 != NULL).
			c->body1->constraints.Append( c );
			if ( c->body2 ) {
				c->body2->constraints.Append( c );
			}

		// [EN] Original comment below: only bilateral constraints between two non-world
		//      bodies that do not create loops can be used as primary constraints.
		// [RU] Оригинальный комментарий ниже: только двусторонние ограничения между
		//      двумя не-мировыми телами, не создающие циклов, могут быть первичными.
			// only bilateral constraints between two non-world bodies that do not
			// create loops can be used as primary constraints
			// [EN] A constraint becomes primary only if: body1 has no primary constraint
			//      yet (each child has at most one parent link), it is a bilateral
			//      constraint (fl.allowPrimary), body2 exists (not attached to the world),
			//      and connecting body1 to body2 does not close a loop. Then body2 is the
			//      parent of body1, body1 is added to body2's children, firstIndex is reset
			//      to 0 (start row of this body's primary constraint block). Everything
			//      else goes to auxiliaryConstraints.
			// [RU] Ограничение становится первичным только если: у body1 ещё нет
			//      первичного ограничения (у каждого потомка не больше одной связи с
			//      родителем), оно двустороннее (fl.allowPrimary), body2 существует (не
			//      привязано к миру) и связь body1-body2 не замыкает цикл. Тогда body2
			//      становится родителем body1, body1 добавляется в children тела body2,
			//      firstIndex сбрасывается в 0 (начальная строка блока первичного
			//      ограничения этого тела). Всё остальное уходит в auxiliaryConstraints.
			if ( !c->body1->primaryConstraint && c->fl.allowPrimary && c->body2 != NULL && !IsClosedLoop( c->body1, c->body2 ) ) {
				c->body1->primaryConstraint = c;
				c->body1->parent = c->body2;
				c->body2->children.Append( c->body1 );
				c->fl.isPrimary = true;
				c->firstIndex = 0;
				primaryConstraints.Append( c );
			} else {
				c->fl.isPrimary = false;
				auxiliaryConstraints.Append( c );
			}
		}

		// [EN] One tree per root body (a body without a parent): create it empty, put
		//      the root inside and register the tree on the body.
		// [RU] Одно дерево на корневое тело (тело без родителя): создаём пустое,
		//      кладём в него корень и приписываем дерево телу.
		// [EN] Original comment: create trees for all parent bodies.
		// [RU] Оригинальный комментарий: создать деревья для всех родительских тел.
		// create trees for all parent bodies
		for ( i = 0; i < bodies.Num(); i++ ) {
			if ( !bodies[i]->parent ) {
				tree = new idAFTree();
				tree->sortedBodies.Clear();
				tree->sortedBodies.Append( bodies[i] );
				bodies[i]->tree = tree;
				trees.Append( tree );
			}
		}

		// [EN] Attach every non-root body to the same tree as its ancestor: walk up
		//      from its parent until a body that already has a tree is found (the root
		//      always has one from the loop above), append the body and store the tree
		//      pointer on it.
		// [RU] Прикрепляем каждое некорневое тело к дереву своего предка: поднимаемся
		//      от родителя, пока не найдём тело с уже назначенным деревом (у корня оно
		//      всегда есть после цикла выше), добавляем тело в дерево и запоминаем
		//      указатель на него.
		// [EN] Original comment: add each child body to the appropriate tree.
		// [RU] Оригинальный комментарий: добавить каждое дочернее тело в подходящее дерево.
		// add each child body to the appropriate tree
		for ( i = 0; i < bodies.Num(); i++ ) {
			if ( bodies[i]->parent ) {
				for ( b = bodies[i]->parent; !b->tree; b = b->parent ) {
				}
				b->tree->sortedBodies.Append( bodies[i] );
				bodies[i]->tree = b->tree;
			}
		}

		// [EN] More than one root means the figure is disconnected (several separate
		//      trees) - warn with the entity name and class. Note the original message
		//      contains the typo "seperate", preserved verbatim in the string.
		// [RU] Больше одного корня означает, что фигура несвязна (несколько отдельных
		//      деревьев) — выводим предупреждение с именем и классом сущности. В
		//      оригинальной строке сообщения есть опечатка "seperate", она сохранена.
		if ( trees.Num() > 1 ) {
			gameLocal.Warning( "Articulated figure has multiple seperate tree structures for entity '%s' type '%s'.",
								self->name.c_str(), self->GetType()->classname );
		}

		// [EN] Sort each tree so that parents precede their children (needed by the
		//      linear-time Factor/Solve passes, which process bodies in list order).
		// [RU] Сортируем каждое дерево так, чтобы родители шли раньше детей (это нужно
		//      линейным проходам Factor/Solve, которые обрабатывают тела в порядке списка).
		// [EN] Original comment: sort bodies in each tree to make sure parents come first.
		// [RU] Оригинальный комментарий: отсортировать тела в каждом дереве, чтобы
		//      родители шли первыми.
		// sort bodies in each tree to make sure parents come first
		for ( i = 0; i < trees.Num(); i++ ) {
			trees[i]->SortBodies();
		}

	// [EN] Branch 2 (af_useLinearTime = false, legacy path): each body gets its own
	//      one-body tree, every constraint is auxiliary, no parent links are created.
	// [RU] Ветка 2 (af_useLinearTime = false, старый путь): каждое тело получает
	//      собственное дерево из одного тела, все ограничения вспомогательные, связи
	//      parent не создаются.
	} else {

		// [EN] Original comment: create a tree for each body (legacy single-body trees).
		// [RU] Оригинальный комментарий: создать по дереву для каждого тела (старые
		//      одиночные деревья).
		// create a tree for each body
		for ( i = 0; i < bodies.Num(); i++ ) {
			tree = new idAFTree();
			tree->sortedBodies.Clear();
			tree->sortedBodies.Append( bodies[i] );
			bodies[i]->tree = tree;
			trees.Append( tree );
		}

		for ( i = 0; i < constraints.Num(); i++ ) {
			c = constraints[i];

			c->body1->constraints.Append( c );
			if ( c->body2 ) {
				c->body2->constraints.Append( c );
			}

			c->fl.isPrimary = false;
			auxiliaryConstraints.Append( c );
		}
	}
}

/*
================
idPhysics_AF::AddBody

  bodies get an id in the order they are added starting at zero
  as such the first body added will get id zero
================
*/
/*
	====================
	[EN] idPhysics_AF::AddBody: adds a body to the articulated figure and returns
	     its numeric id. The body must already have a clip model, must not be in
	     the list twice and its name must be unique (case-insensitive); violations
	     call gameLocal.Error() (fatal game error). The new id equals
	     bodies.Num() before appending, so the first added body gets id 0, the
	     second id 1, etc. (see the original banner note above). AddBody stamps
	     that id into the body's clip model (SetId) and fills unspecified body
	     values from the AF defaults: negative friction means "not set" and copies
	     linearFriction, angularFriction and contactFriction; negative bouncyness
	     copies bouncyness; if the body has no explicit clip mask (fl.clipMaskSet
	     false) it receives the figure's clipMask. Ownership of the body (and of
	     its clip model) passes to the figure. Sets changedAF = true so the trees
	     are rebuilt on the next Evaluate().
	     @param body [EN] Body to add (non-NULL, with clipModel set, unique name).
	                 [RU] Добавляемое тело (не NULL, с заданной clipModel, уникальным именем).
	     @return [EN] Numeric id assigned to the body (its index in bodies).
	             [RU] Числовой id, присвоенный телу (его индекс в bodies).
	[RU] idPhysics_AF::AddBody: добавляет тело в сочленённую фигуру и возвращает
	     его числовой id. У тела уже должна быть клип-модель, оно не должно быть в
	     списке дважды, а его имя должно быть уникальным (без учёта регистра); при
	     нарушении вызывается gameLocal.Error() (фатальная ошибка игры). Новый id
	     равен bodies.Num() до добавления, поэтому первое тело получает id 0, второе —
	     id 1 и т.д. (см. оригинальную заметку в баннере выше). AddBody записывает этот
	     id в клип-модель тела (SetId) и заполняет незаданные значения тела из
	     умолчаний фигуры: отрицательное трение означает «не задано» и копирует
	     linearFriction, angularFriction и contactFriction; отрицательная упругость
	     копирует bouncyness; если у тела нет явной маски столкновений
	     (fl.clipMaskSet == false), оно получает clipMask фигуры. Владение телом (и
	     его клип-моделью) переходит фигуре. Ставит changedAF = true, чтобы деревья
	     перестроились в следующем Evaluate().
	====================
*/
int idPhysics_AF::AddBody( idAFBody *body ) {
	// [EN] id: index that will be assigned to the new body; initialised to 0 in the
	//      original code and overwritten with bodies.Num() below.
	// [RU] id: индекс, который будет присвоен новому телу; в оригинале
	//      инициализируется нулём и ниже перезаписывается значением bodies.Num().
	int id = 0;

	// [EN] Validation: a body without a clip model cannot collide, a duplicate
	//      pointer or a duplicate name would make lookup ambiguous - all are fatal.
	// [RU] Проверки: тело без клип-модели не может сталкиваться, дубликат указателя
	//      или имени сделает поиск неоднозначным — всё это фатальные ошибки.
	if ( !body->clipModel ) {
		gameLocal.Error( "idPhysics_AF::AddBody: body '%s' has no clip model.", body->name.c_str() );
	}

	if ( bodies.Find( body ) ) {
		gameLocal.Error( "idPhysics_AF::AddBody: body '%s' added twice.", body->name.c_str() );
	}

	if ( GetBody( body->name ) ) {
		gameLocal.Error( "idPhysics_AF::AddBody: a body with the name '%s' already exists.", body->name.c_str() );
	}

	// [EN] Assign the next free id and bind it to the clip model so collision/debug
	//      code can map the clip model back to the body index.
	// [RU] Назначаем следующий свободный id и привязываем его к клип-модели, чтобы
	//      код столкновений/отладки мог сопоставить клип-модель с индексом тела.
	id = bodies.Num();
	body->clipModel->SetId( id );
	// [EN] A negative friction value is the "use defaults" sentinel set by
	//      idAFBody::Init (linearFriction = -1): copy all three default friction
	//      coefficients from the figure.
	// [RU] Отрицательное трение — признак «использовать умолчания» из
	//      idAFBody::Init (linearFriction = -1): копируем все три коэффициента трения
	//      по умолчанию из фигуры.
	if ( body->linearFriction < 0.0f ) {
		body->linearFriction = linearFriction;
		body->angularFriction = angularFriction;
		body->contactFriction = contactFriction;
	}
	// [EN] Same sentinel for bounciness: negative means "copy the figure default".
	// [RU] Тот же признак для упругости: отрицательное значение — «взять умолчание
	//      фигуры».
	if ( body->bouncyness < 0.0f ) {
		body->bouncyness = bouncyness;
	}
	// [EN] If the body did not set its own clip mask, inherit the figure's clipMask.
	//      Original note: the code copies the value but leaves fl.clipMaskSet false.
	// [RU] Если тело не задало свою маску столкновений, наследуем clipMask фигуры.
	//      Замечание об оригинале: значение копируется, но fl.clipMaskSet остаётся false.
	if ( !body->fl.clipMaskSet ) {
		body->clipMask = clipMask;
	}

	// [EN] Append the body (ownership moves to the figure) and mark the structure as
	//      changed so BuildTrees() runs before the next simulation step.
	// [RU] Добавляем тело в список (владение переходит фигуре) и помечаем структуру
	//      изменённой, чтобы BuildTrees() выполнился до следующего шага симуляции.
	bodies.Append( body );

	changedAF = true;

	return id;
}

/*
================
idPhysics_AF::AddConstraint
================
*/
/*
	====================
	[EN] idPhysics_AF::AddConstraint: adds a persistent constraint to the figure.
	     Checks and rejects with fatal gameLocal.Error(): the same pointer added
	     twice, an already existing constraint name, body1 == NULL, body1 not
	     belonging to this figure, body2 non-NULL but not belonging to this figure,
	     or body1 == body2. On success the constraint is appended to constraints,
	     its back-pointer constraint->physics is set to this figure, and changedAF
	     is set to true (trees and primary/auxiliary classification are rebuilt in
	     BuildTrees). The figure takes ownership of the constraint (deleted in the
	     destructor). Constraints that only live for one frame are added with
	     AddFrameConstraint() instead.
	     @param constraint [EN] Constraint object to add; body1 must be one of the
	                       figure's bodies, body2 must be another one of them or NULL
	                       (world/other body depending on constraint type).
	                       [RU] Добавляемое ограничение; body1 должно быть одним из тел
	                       фигуры, body2 — другим её телом или NULL (мир/другое тело в
	                       зависимости от типа ограничения).
	[RU] idPhysics_AF::AddConstraint: добавляет постоянное ограничение в фигуру.
	     Проверки с фатальной ошибкой gameLocal.Error(): тот же указатель дважды,
	     уже существующее имя ограничения, body1 == NULL, body1 не принадлежит
	     фигуре, body2 не NULL, но не принадлежит фигуре, либо body1 == body2. При
	     успехе ограничение добавляется в constraints, его обратная ссылка
	     constraint->physics указывает на фигуру, и ставится changedAF = true (деревья
	     и деление на первичные/вспомогательные пересобираются в BuildTrees). Фигура
	     становится владельцем ограничения (удаляется в деструкторе). Ограничения,
	     живущие один кадр, добавляются через AddFrameConstraint().
	====================
*/
void idPhysics_AF::AddConstraint( idAFConstraint *constraint ) {

	// [EN] Reject duplicates (by pointer and by name), a missing body1, bodies that
	//      are not part of this figure, and a constraint of a body with itself.
	// [RU] Отклоняем дубликаты (по указателю и имени), отсутствующий body1, тела,
	//      не входящие в эту фигуру, и ограничение тела с самим собой.
	if ( constraints.Find( constraint ) ) {
		gameLocal.Error( "idPhysics_AF::AddConstraint: constraint '%s' added twice.", constraint->name.c_str() );
	}
	if ( GetConstraint( constraint->name ) ) {
		gameLocal.Error( "idPhysics_AF::AddConstraint: a constraint with the name '%s' already exists.", constraint->name.c_str() );
	}
	if ( !constraint->body1 ) {
		gameLocal.Error( "idPhysics_AF::AddConstraint: body1 == NULL on constraint '%s'.", constraint->name.c_str() );
	}
	if ( !bodies.Find( constraint->body1 ) ) {
		gameLocal.Error( "idPhysics_AF::AddConstraint: body1 of constraint '%s' is not part of the articulated figure.", constraint->name.c_str() );
	}
	if ( constraint->body2 && !bodies.Find( constraint->body2 ) ) {
		gameLocal.Error( "idPhysics_AF::AddConstraint: body2 of constraint '%s' is not part of the articulated figure.", constraint->name.c_str() );
	}
	if ( constraint->body1 == constraint->body2 ) {
		gameLocal.Error( "idPhysics_AF::AddConstraint: body1 and body2 of constraint '%s' are the same.", constraint->name.c_str() );
	}

	// [EN] Store the constraint, point it back to this physics object, and mark the
	//      structure as changed so BuildTrees() reclassifies it on the next Evaluate().
	// [RU] Сохраняем ограничение, прописываем обратную ссылку на этот объект физики и
	//      помечаем структуру изменённой, чтобы BuildTrees() переклассифицировал его в
	//      следующем Evaluate().
	constraints.Append( constraint );
	constraint->physics = this;

	changedAF = true;
}

/*
================
idPhysics_AF::AddFrameConstraint
================
*/
/*
	====================
	[EN] idPhysics_AF::AddFrameConstraint: registers a "frame constraint" - a
	     temporary constraint that participates only in the current simulation
	     frame. Used by constraint types (e.g. friction/limit helpers) and by
	     contact constraints: they call AddFrameConstraint(this) while building
	     their equations. AddFrameConstraints() copies the list into
	     auxiliaryConstraints before the solver runs, and RemoveFrameConstraints()
	     truncates both lists at the end of Evaluate(), so frameConstraints is
	     emptied every frame. Unlike AddConstraint() there is no validation and
	     changedAF is not set; the constraint object remains owned by the caller.
	     @param constraint [EN] Temporary constraint to include in this frame.
	                       [RU] Временное ограничение, включаемое в этот кадр.
	[RU] idPhysics_AF::AddFrameConstraint: регистрирует «кадровое ограничение» —
	     временное ограничение, участвующее только в текущем кадре симуляции.
	     Используется типами ограничений (например, помощниками трения/пределов) и
	     контактными ограничениями: они вызывают AddFrameConstraint(this) при
	     построении уравнений. AddFrameConstraints() копирует список в
	     auxiliaryConstraints перед работой решателя, а RemoveFrameConstraints()
	     усекает оба списка в конце Evaluate(), так что frameConstraints очищается
	     каждый кадр. В отличие от AddConstraint() проверок нет и changedAF не
	     ставится; объект ограничения остаётся во владении вызывающего.
	====================
*/
void idPhysics_AF::AddFrameConstraint( idAFConstraint *constraint ) {
	frameConstraints.Append( constraint );
	constraint->physics = this;
}

/*
================
idPhysics_AF::ForceBodyId
================
*/
/*
	====================
	[EN] idPhysics_AF::ForceBodyId: moves a body to a specific index in the bodies
	     list (its id). Finds the body's current index and fatally errors if the
	     body does not belong to the figure. If the index differs from newId, it
	     swaps bodies[id] with bodies[newId], so the requested body ends up at
	     newId, and sets changedAF = true. Original behaviour: newId is not range
	     checked here (idList's operator[] asserts in debug builds) and the clip
	     model ids are not updated after the swap (SetId is only called in AddBody
	     and DeleteBody), even though clip model ids normally mirror body indices.
	     Body order matters for network snapshots, so this lets the owner keep the
	     same order on server and client.
	     @param body [EN] Body that should receive the requested id.
	                 [RU] Тело, которое должно получить запрошенный id.
	     @param newId [EN] Desired index in the bodies list.
	                  [RU] Желаемый индекс в списке bodies.
	[RU] idPhysics_AF::ForceBodyId: перемещает тело на заданный индекс в списке
	     bodies (его id). Находит текущий индекс тела и фатально ошибается, если тело
	     не принадлежит фигуре. Если индекс отличается от newId, меняет местами
	     bodies[id] и bodies[newId], так что нужное тело оказывается на newId, и
	     ставит changedAF = true. Особенность оригинала: newId здесь не проверяется на
	     диапазон (operator[] idList проверяет assert-ом в отладочной сборке), а id
	     клип-моделей после обмена не обновляются (SetId вызывается только в AddBody и
	     DeleteBody), хотя обычно id клип-модели совпадает с индексом тела. Порядок
	     тел важен для сетевых снапшотов, поэтому метод позволяет владельцу держать
	     одинаковый порядок на сервере и клиенте.
	====================
*/
void idPhysics_AF::ForceBodyId( idAFBody *body, int newId ) {
	// [EN] id: current index of body in the bodies list (-1 if not found).
	// [RU] id: текущий индекс body в списке bodies (-1, если не найдено).
	int id;

	id = bodies.FindIndex( body );
	if ( id == -1 ) {
		gameLocal.Error( "ForceBodyId: body '%s' is not part of the articulated figure.\n", body->name.c_str() );
	}
	// [EN] Swap the two list entries so the requested body lands at newId.
	// [RU] Меняем два элемента списка местами, чтобы нужное тело попало на newId.
	if ( id != newId ) {
		// [EN] b: temporary pointer for swapping bodies[newId] and bodies[id].
		// [RU] b: временный указатель для обмена bodies[newId] и bodies[id].
		idAFBody *b = bodies[newId];
		bodies[newId] = bodies[id];
		bodies[id] = b;
		changedAF = true;
	}
}

/*
================
idPhysics_AF::GetBodyId
================
*/
/*
	====================
	[EN] idPhysics_AF::GetBodyId (pointer overload): returns the index of a body
	     in the bodies list, or -1 when body is NULL. If body is non-NULL but not
	     part of this figure, calls fatal gameLocal.Error().
	     @param body [EN] Body to look up (may be NULL).
	                 [RU] Искомое тело (может быть NULL).
	     @return [EN] Index (id) of the body, or -1 for a NULL body.
	             [RU] Индекс (id) тела или -1 для NULL.
	[RU] idPhysics_AF::GetBodyId (перегрузка по указателю): возвращает индекс тела
	     в списке bodies или -1, если body == NULL. Если body не NULL, но не входит в
	     фигуру, вызывает фатальную ошибку gameLocal.Error().
	====================
*/
int idPhysics_AF::GetBodyId( idAFBody *body ) const {
	// [EN] id: index returned by bodies.FindIndex (or -1), validated below.
	// [RU] id: индекс, найденный bodies.FindIndex (или -1), проверяется ниже.
	int id;

	id = bodies.FindIndex( body );
	if ( id == -1 && body ) {
		gameLocal.Error( "GetBodyId: body '%s' is not part of the articulated figure.\n", body->name.c_str() );
	}
	return id;
}

/*
================
idPhysics_AF::GetBodyId
================
*/
/*
	====================
	[EN] idPhysics_AF::GetBodyId (name overload): case-insensitive lookup of a
	     body by name; returns its index or raises a fatal gameLocal.Error() if no
	     such body exists. Original quirk: the error text has a double negation
	     ("no body ... is not part of") and the trailing return 0 only satisfies
	     the compiler, since gameLocal.Error() does not return normally.
	     @param bodyName [EN] Body name to search for (case-insensitive).
	                     [RU] Имя тела для поиска (без учёта регистра).
	     @return [EN] Index (id) of the matching body.
	             [RU] Индекс (id) найденного тела.
	[RU] idPhysics_AF::GetBodyId (перегрузка по имени): поиск тела по имени без
	     учёта регистра; возвращает индекс или вызывает фатальную ошибку
	     gameLocal.Error(), если такого тела нет. Особенность оригинала: в тексте
	     ошибки двойное отрицание ("no body ... is not part of"), а завершающий
	     return 0 нужен лишь компилятору, так как gameLocal.Error() штатно не возвращает
	     управление.
	====================
*/
int idPhysics_AF::GetBodyId( const char *bodyName ) const {
	// [EN] i: loop counter over the bodies list.
	// [RU] i: счётчик цикла по списку тел.
	int i;

	for ( i = 0; i < bodies.Num(); i++ ) {
		if ( !bodies[i]->name.Icmp( bodyName ) ) {
			return i;
		}
	}
	gameLocal.Error( "GetBodyId: no body with the name '%s' is not part of the articulated figure.\n", bodyName );
	return 0;
}

/*
================
idPhysics_AF::GetConstraintId
================
*/
/*
	====================
	[EN] idPhysics_AF::GetConstraintId (pointer overload): returns the index of a
	     constraint in the constraints list, or -1 when constraint is NULL. If it
	     is non-NULL but not part of this figure, raises a fatal gameLocal.Error().
	     @param constraint [EN] Constraint to look up (may be NULL).
	                       [RU] Искомое ограничение (может быть NULL).
	     @return [EN] Index (id) of the constraint, or -1 for NULL.
	             [RU] Индекс (id) ограничения или -1 для NULL.
	[RU] idPhysics_AF::GetConstraintId (перегрузка по указателю): возвращает индекс
	     ограничения в списке constraints или -1, если constraint == NULL. Если оно не
	     NULL, но не входит в фигуру, вызывает фатальную ошибку gameLocal.Error().
	====================
*/
int idPhysics_AF::GetConstraintId( idAFConstraint *constraint ) const {
	// [EN] id: index returned by constraints.FindIndex (or -1), validated below.
	// [RU] id: индекс, найденный constraints.FindIndex (или -1), проверяется ниже.
	int id;

	id = constraints.FindIndex( constraint );
	if ( id == -1 && constraint ) {
		gameLocal.Error( "GetConstraintId: constraint '%s' is not part of the articulated figure.\n", constraint->name.c_str() );
	}
	return id;
}

/*
================
idPhysics_AF::GetConstraintId
================
*/
/*
	====================
	[EN] idPhysics_AF::GetConstraintId (name overload): case-insensitive lookup of
	     a constraint by name. Raises a fatal gameLocal.Error() if not found; as in
	     the body version the message contains a double negation and the final
	     return 0 is unreachable in normal operation.
	     @param constraintName [EN] Constraint name to search for (case-insensitive).
	                           [RU] Имя ограничения для поиска (без учёта регистра).
	     @return [EN] Index (id) of the matching constraint.
	             [RU] Индекс (id) найденного ограничения.
	[RU] idPhysics_AF::GetConstraintId (перегрузка по имени): поиск ограничения по
	     имени без учёта регистра. При отсутствии — фатальная ошибка
	     gameLocal.Error(); как и в версии для тела, в сообщении двойное отрицание, а
	     финальный return 0 недостижим при нормальной работе.
	====================
*/
int idPhysics_AF::GetConstraintId( const char *constraintName ) const {
	// [EN] i: loop counter over the constraints list.
	// [RU] i: счётчик цикла по списку ограничений.
	int i;

	for ( i = 0; i < constraints.Num(); i++ ) {
		if ( constraints[i]->name.Icmp( constraintName ) == 0 ) {
			return i;
		}
	}
	gameLocal.Error( "GetConstraintId: no constraint with the name '%s' is not part of the articulated figure.\n", constraintName );
	return 0;
}

/*
================
idPhysics_AF::GetNumBodies
================
*/
/*
	====================
	[EN] idPhysics_AF::GetNumBodies: number of bodies currently in the figure
	     (also the number of clip models: GetNumClipModels returns the same value).
	     @return [EN] Number of bodies in the bodies list.
	             [RU] Количество тел в списке bodies.
	[RU] idPhysics_AF::GetNumBodies: количество тел в фигуре в данный момент (оно же
	     число клип-моделей: GetNumClipModels возвращает то же значение).
	====================
*/
int idPhysics_AF::GetNumBodies( void ) const {
	return bodies.Num();
}

/*
================
idPhysics_AF::GetNumConstraints
================
*/
/*
	====================
	[EN] idPhysics_AF::GetNumConstraints: number of persistent constraints
	     registered with AddConstraint() (frame/contact constraints are not counted).
	     @return [EN] Number of entries in the constraints list.
	             [RU] Количество записей в списке constraints.
	[RU] idPhysics_AF::GetNumConstraints: количество постоянных ограничений,
	     добавленных через AddConstraint() (кадровые и контактные не учитываются).
	====================
*/
int idPhysics_AF::GetNumConstraints( void ) const {
	return constraints.Num();
}

/*
================
idPhysics_AF::GetBody
================
*/
/*
	====================
	[EN] idPhysics_AF::GetBody (name overload): case-insensitive search for a body
	     by name. Unlike GetBodyId(), a missing body is not an error - NULL is
	     returned (this is used by debug cvars such as af_highlightBody).
	     @param bodyName [EN] Name of the body to find (case-insensitive).
	                     [RU] Имя искомого тела (без учёта регистра).
	     @return [EN] Pointer to the body, or NULL if no body has that name.
	             [RU] Указатель на тело или NULL, если тела с таким именем нет.
	[RU] idPhysics_AF::GetBody (перегрузка по имени): поиск тела по имени без учёта
	     регистра. В отличие от GetBodyId(), отсутствие тела не ошибка — возвращается
	     NULL (используется отладочными cvar-ами вроде af_highlightBody).
	====================
*/
idAFBody *idPhysics_AF::GetBody( const char *bodyName ) const {
	// [EN] i: loop counter over the bodies list.
	// [RU] i: счётчик цикла по списку тел.
	int i;

	for ( i = 0; i < bodies.Num(); i++ ) {
		if ( !bodies[i]->name.Icmp( bodyName ) ) {
			return bodies[i];
		}
	}

	return NULL;
}

/*
================
idPhysics_AF::GetBody
================
*/
/*
	====================
	[EN] idPhysics_AF::GetBody (index overload): returns bodies[id]. If id is out
	     of range, calls fatal gameLocal.Error(); the following return NULL only
	     satisfies the compiler because Error() does not return normally.
	     @param id [EN] Body index (0 .. GetNumBodies()-1).
	               [RU] Индекс тела (0 .. GetNumBodies()-1).
	     @return [EN] Pointer to the body with that index.
	             [RU] Указатель на тело с этим индексом.
	[RU] idPhysics_AF::GetBody (перегрузка по индексу): возвращает bodies[id]. При
	     выходе id за диапазон — фатальная ошибка gameLocal.Error(); следующий за ней
	     return NULL нужен только компилятору, так как Error() не возвращает управление.
	====================
*/
idAFBody *idPhysics_AF::GetBody( const int id ) const {
	if ( id < 0 || id >= bodies.Num() ) {
		gameLocal.Error( "GetBody: no body with id %d exists\n", id );
		return NULL;
	}
	return bodies[id];
}

/*
================
idPhysics_AF::GetConstraint
================
*/
/*
	====================
	[EN] idPhysics_AF::GetConstraint (name overload): case-insensitive search for a
	     constraint by name; returns NULL when not found (no error).
	     @param constraintName [EN] Name of the constraint to find (case-insensitive).
	                           [RU] Имя искомого ограничения (без учёта регистра).
	     @return [EN] Pointer to the constraint, or NULL if none matches.
	             [RU] Указатель на ограничение или NULL, если совпадений нет.
	[RU] idPhysics_AF::GetConstraint (перегрузка по имени): поиск ограничения по
	     имени без учёта регистра; при отсутствии возвращает NULL (без ошибки).
	====================
*/
idAFConstraint *idPhysics_AF::GetConstraint( const char *constraintName ) const {
	// [EN] i: loop counter over the constraints list.
	// [RU] i: счётчик цикла по списку ограничений.
	int i;

	for ( i = 0; i < constraints.Num(); i++ ) {
		if ( constraints[i]->name.Icmp( constraintName ) == 0 ) {
			return constraints[i];
		}
	}

	return NULL;
}

/*
================
idPhysics_AF::GetConstraint
================
*/
/*
	====================
	[EN] idPhysics_AF::GetConstraint (index overload): returns constraints[id] or
	     raises a fatal gameLocal.Error() if id is out of range (the return NULL is
	     unreachable in normal operation).
	     @param id [EN] Constraint index (0 .. GetNumConstraints()-1).
	               [RU] Индекс ограничения (0 .. GetNumConstraints()-1).
	     @return [EN] Pointer to the constraint with that index.
	             [RU] Указатель на ограничение с этим индексом.
	[RU] idPhysics_AF::GetConstraint (перегрузка по индексу): возвращает
	     constraints[id] или вызывает фатальную ошибку gameLocal.Error() при выходе id
	     за диапазон (return NULL недостижим при нормальной работе).
	====================
*/
idAFConstraint *idPhysics_AF::GetConstraint( const int id ) const {
	if ( id < 0 || id >= constraints.Num() ) {
		gameLocal.Error( "GetConstraint: no constraint with id %d exists\n", id );
		return NULL;
	}
	return constraints[id];
}

/*
================
idPhysics_AF::DeleteBody
================
*/
/*
	====================
	[EN] idPhysics_AF::DeleteBody (name overload): finds a body by name and
	     deletes it through DeleteBody(index). A missing name is only a warning
	     (with body name, owning entity name and class - so SetSelf must have been
	     called), not a fatal error.
	     @param bodyName [EN] Name of the body to delete (case-insensitive).
	                     [RU] Имя удаляемого тела (без учёта регистра).
	[RU] idPhysics_AF::DeleteBody (перегрузка по имени): находит тело по имени и
	     удаляет его через DeleteBody(index). Отсутствие имени — только предупреждение
	     (с именем тела, именем сущности-владельца и её классом — значит, SetSelf уже
	     должен быть вызван), а не фатальная ошибка.
	====================
*/
void idPhysics_AF::DeleteBody( const char *bodyName ) {
	// [EN] i: index of the first body whose name matches; left equal to bodies.Num()
	//      when no match is found.
	// [RU] i: индекс первого тела с совпадающим именем; остаётся равным bodies.Num(),
	//      если совпадения нет.
	int i;

	// [EN] Find the body with the given name (case-insensitive); warn if absent.
	// [RU] Ищем тело с заданным именем (без учёта регистра); предупреждаем, если нет.
	// find the body with the given name
	for ( i = 0; i < bodies.Num(); i++ ) {
		if ( !bodies[i]->name.Icmp( bodyName ) ) {
			break;
		}
	}

	if ( i >= bodies.Num() ) {
		gameLocal.Warning( "DeleteBody: no body found in the articulated figure with the name '%s' for entity '%s' type '%s'.",
							bodyName, self->name.c_str(), self->GetType()->classname );
		return;
	}

	DeleteBody( i );
}

/*
================
idPhysics_AF::DeleteBody
================
*/
/*
	====================
	[EN] idPhysics_AF::DeleteBody (index overload): removes bodies[id] together
	     with every persistent constraint attached to it, then renumbers the clip
	     model ids of the remaining bodies and marks the figure as changed.
	     Original quirk: the bounds check is "id < 0 || id > bodies.Num()" instead
	     of ">=", so id == bodies.Num() passes the check and then indexes one past
	     the end. Frame constraints and masterBody are not inspected here.
	     @param id [EN] Index of the body to delete.
	               [RU] Индекс удаляемого тела.
	[RU] idPhysics_AF::DeleteBody (перегрузка по индексу): удаляет bodies[id]
	     вместе со всеми постоянными ограничениями, привязанными к нему, затем
	     перенумеровывает id клип-моделей оставшихся тел и помечает фигуру изменённой.
	     Особенность оригинала: проверка границ написана как "id < 0 || id >
	     bodies.Num()" вместо ">=", поэтому id == bodies.Num() проходит проверку и
	     затем индексирует на один элемент за концом. Кадровые ограничения и
	     masterBody здесь не проверяются.
	====================
*/
void idPhysics_AF::DeleteBody( const int id ) {
	// [EN] j: loop counter over constraints (first loop) and remaining bodies (second loop).
	// [RU] j: счётчик цикла по ограничениям (первый цикл) и оставшимся телам (второй).
	int j;

	// [EN] Original off-by-one: "id > bodies.Num()" should logically be ">=", since
	//      valid indices are 0 .. bodies.Num()-1.
	// [RU] Ошибка на единицу в оригинале: "id > bodies.Num()" логически должно быть
	//      ">=", так как допустимые индексы — 0 .. bodies.Num()-1.
	if ( id < 0 || id > bodies.Num() ) {
		gameLocal.Error( "DeleteBody: no body with id %d.", id );
		return;
	}

	// [EN] Remove any constraints attached to this body (as body1 or body2).
	// [RU] Удаляем все ограничения, привязанные к этому телу (как body1 или body2).
	// remove any constraints attached to this body
	for ( j = 0; j < constraints.Num(); j++ ) {
		if ( constraints[j]->body1 == bodies[id] || constraints[j]->body2 == bodies[id] ) {
			delete constraints[j];
			constraints.RemoveIndex( j );
			j--;
		}
	}

	// [EN] Delete the body object and remove its slot from the list.
	// [RU] Удаляем объект тела и убираем его элемент из списка.
	// remove the body
	delete bodies[id];
	bodies.RemoveIndex( id );

	// [EN] Renumber the clip model ids of all remaining bodies to match their new
	//      indices (ids are used by traces, snapshots and debug drawing).
	// [RU] Перенумеровываем id клип-моделей оставшихся тел под их новые индексы
	//      (id используются трассировками, снапшотами и отладочной отрисовкой).
	// set new body ids
	for ( j = 0; j < bodies.Num(); j++ ) {
		bodies[j]->clipModel->SetId( j );
	}

	changedAF = true;
}

/*
================
idPhysics_AF::DeleteConstraint
================
*/
/*
	====================
	[EN] idPhysics_AF::DeleteConstraint (name overload): finds a constraint by name
	     and deletes it through DeleteConstraint(index). A missing name only produces
	     a warning (with the original typo "constriant" in the message).
	     @param constraintName [EN] Name of the constraint to delete (case-insensitive).
	                           [RU] Имя удаляемого ограничения (без учёта регистра).
	[RU] idPhysics_AF::DeleteConstraint (перегрузка по имени): находит ограничение по
	     имени и удаляет его через DeleteConstraint(index). Отсутствие имени даёт лишь
	     предупреждение (с оригинальной опечаткой "constriant" в тексте).
	====================
*/
void idPhysics_AF::DeleteConstraint( const char *constraintName ) {
	// [EN] i: index of the first matching constraint; remains constraints.Num() if
	//      nothing matched.
	// [RU] i: индекс первого подходящего ограничения; остаётся constraints.Num(),
	//      если совпадений нет.
	int i;

	// [EN] Find the constraint with the given name; warn (not error) if absent.
	// [RU] Ищем ограничение с заданным именем; предупреждаем (не ошибка), если нет.
	// find the constraint with the given name
	for ( i = 0; i < constraints.Num(); i++ ) {
		if ( !constraints[i]->name.Icmp( constraintName ) ) {
			break;
		}
	}

	if ( i >= constraints.Num() ) {
		gameLocal.Warning( "DeleteConstraint: no constriant found in the articulated figure with the name '%s' for entity '%s' type '%s'.",
							constraintName, self->name.c_str(), self->GetType()->classname );
		return;
	}

	DeleteConstraint( i );
}

/*
================
idPhysics_AF::DeleteConstraint
================
*/
/*
	====================
	[EN] idPhysics_AF::DeleteConstraint (index overload): deletes constraints[id],
	     removes it from the list and sets changedAF = true so the figure's trees
	     and constraint classification are rebuilt. Out-of-range ids raise a fatal
	     gameLocal.Error() (the return is unreachable).
	     @param id [EN] Index of the constraint to delete.
	               [RU] Индекс удаляемого ограничения.
	[RU] idPhysics_AF::DeleteConstraint (перегрузка по индексу): удаляет
	     constraints[id], убирает его из списка и ставит changedAF = true, чтобы
	     деревья и классификация ограничений перестроились. Недопустимый id вызывает
	     фатальную ошибку gameLocal.Error() (return недостижим).
	====================
*/
void idPhysics_AF::DeleteConstraint( const int id ) {

	if ( id < 0 || id >= constraints.Num() ) {
		gameLocal.Error( "DeleteConstraint: no constraint with id %d.", id );
		return;
	}

	// [EN] Delete the constraint object and compact the list (indices shift down).
	// [RU] Удаляем объект ограничения и уплотняем список (индексы сдвигаются вниз).
	// remove the constraint
	delete constraints[id];
	constraints.RemoveIndex( id );

	changedAF = true;
}

/*
================
idPhysics_AF::GetBodyContactConstraints
================
*/
/*
	====================
	[EN] idPhysics_AF::GetBodyContactConstraints: collects pointers to the active
	     contact constraints that involve body id. Contact constraints are rebuilt
	     every frame in EvaluateContacts()/SetupContactConstraints() and describe
	     contacts of AF bodies with the world, other entities, or (with self
	     collision) other bodies of the same figure; a body can have several
	     contact points. Up to maxContacts pointers are written into the
	     caller-provided array contacts[]; iteration stops early when the array is
	     full. Returns 0 immediately for an invalid body id or maxContacts <= 0.
	     @param id [EN] Body index whose contact constraints are requested.
	               [RU] Индекс тела, контактные ограничения которого запрашиваются.
	     @param contacts [EN] Caller-allocated output array of at least maxContacts
	                      pointers; receives the matching contact constraints.
	                      [RU] Выделенный вызывающим массив минимум на maxContacts
	                      указателей; получает найденные контактные ограничения.
	     @param maxContacts [EN] Maximum number of pointers to write into contacts[].
	                        [RU] Максимальное число указателей, записываемых в contacts[].
	     @return [EN] Number of contact constraints written (0 .. maxContacts).
	             [RU] Количество записанных контактных ограничений (0 .. maxContacts).
	[RU] idPhysics_AF::GetBodyContactConstraints: собирает указатели на активные
	     контактные ограничения, в которых участвует тело id. Контактные ограничения
	     перестраиваются каждый кадр в EvaluateContacts()/SetupContactConstraints() и
	     описывают контакты тел AF с миром, другими сущностями или (при
	     самоколлизиях) с другими телами той же фигуры; у тела может быть несколько
	     точек контакта. В массив contacts[], предоставленный вызывающим, пишется не
	     более maxContacts указателей; обход прекращается досрочно при заполнении
	     массива. При недопустимом id тела или maxContacts <= 0 сразу возвращается 0.
	====================
*/
int idPhysics_AF::GetBodyContactConstraints( const int id, idAFConstraint_Contact *contacts[], int maxContacts ) const {
	// [EN] i: loop counter over contactConstraints; numContacts: number of pointers
	//      already written; body: bodies[id]; contact: current contact constraint.
	// [RU] i: счётчик цикла по contactConstraints; numContacts: число уже записанных
	//      указателей; body: bodies[id]; contact: текущее контактное ограничение.
	int i, numContacts;
	idAFBody *body;
	idAFConstraint_Contact *contact;

	// [EN] Invalid id or no room in the output array: nothing to return.
	// [RU] Недопустимый id или нет места в выходном массиве: возвращать нечего.
	if ( id < 0 || id >= bodies.Num() || maxContacts <= 0 ) {
		return 0;
	}

	numContacts = 0;
	body = bodies[id];
	// [EN] A contact constraint belongs to this body if it is either body1 (the AF
	//      body) or body2 (another AF body in self-collision); body2 is NULL for
	//      contacts with the world/other entities.
	// [RU] Контактное ограничение относится к телу, если это body1 (тело AF) или
	//      body2 (другое тело AF при самоколлизии); для контактов с миром/другими
	//      сущностями body2 равен NULL.
	for ( i = 0; i < contactConstraints.Num(); i++ ) {
		contact = contactConstraints[i];
		if ( contact->body1 == body || contact->body2 == body ) {
			contacts[numContacts++] = contact;
			if ( numContacts >= maxContacts ) {
				return numContacts;
			}
		}
	}
	return numContacts;
}

/*
================
idPhysics_AF::SetDefaultFriction
================
*/
/*
	====================
	[EN] idPhysics_AF::SetDefaultFriction: sets the default friction coefficients
	     used by AddBody() for bodies that did not specify their own (negative
	     friction sentinel). All three values are dimensionless coefficients in
	     [0, 1]: linear = translational friction, angular = rotational (joint)
	     friction, contact = friction against contact surfaces. If any value is
	     outside [0, 1] the whole call is silently ignored.
	     @param linear [EN] Default translational friction (0..1).
	                   [RU] Трение поступательного движения по умолчанию (0..1).
	     @param angular [EN] Default rotational friction (0..1).
	                    [RU] Трение вращения по умолчанию (0..1).
	     @param contact [EN] Default friction with contact surfaces (0..1).
	                    [RU] Трение о контактные поверхности по умолчанию (0..1).
	[RU] idPhysics_AF::SetDefaultFriction: задаёт коэффициенты трения по умолчанию,
	     которые AddBody() применяет к телам, не указавшим своё трение (признак —
	     отрицательное значение). Все три величины безразмерны и лежат в [0, 1]:
	     linear — трение поступательного движения, angular — вращательное (шарнирное),
	     contact — трение о контактные поверхности. Если хотя бы одно значение вне
	     [0, 1], вызов целиком молча игнорируется.
	====================
*/
void idPhysics_AF::SetDefaultFriction( float linear, float angular, float contact ) {
	// [EN] Range check: any coefficient outside [0, 1] rejects the whole call.
	// [RU] Проверка диапазона: любой коэффициент вне [0, 1] отменяет весь вызов.
	if (	linear < 0.0f || linear > 1.0f ||
			angular < 0.0f || angular > 1.0f ||
			contact < 0.0f || contact > 1.0f ) {
		return;
	}
	linearFriction = linear;
	angularFriction = angular;
	contactFriction = contact;
}

/*
================
idPhysics_AF::GetImpactInfo
================
*/
/*
	====================
	[EN] idPhysics_AF::GetImpactInfo: fills impactInfo_t describing how body id
	     would respond to an impact at world point point. It is part of the common
	     physics interface used by weapons, damage and other entities. Values:
	     invMass = 1 / body mass; invInertiaTensor = body's inverse inertia tensor
	     rotated from body space to world space (worldAxis^T * invInertia *
	     worldAxis; Doom 3 uses row vectors); position = point - body origin (lever
	     arm from body origin to the point); velocity = velocity of that point on
	     the body = linear velocity + angular velocity x position. For an invalid
	     id, *info is zeroed and the function returns. Original note: invMass is
	     recomputed as 1.0f / mass instead of reading the cached invMass field.
	     @param id [EN] Body index.
	               [RU] Индекс тела.
	     @param point [EN] Impact point in world coordinates.
	                  [RU] Точка удара в мировых координатах.
	     @param info [EN] Output structure filled with inverse mass, inverse world
	                  inertia tensor, relative position and point velocity.
	                  [RU] Выходная структура: обратная масса, обратный тензор
	                  инерции в мире, относительное положение и скорость точки.
	[RU] idPhysics_AF::GetImpactInfo: заполняет impactInfo_t, описывающую отклик тела
	     id на удар в мировой точке point. Часть общего физического интерфейса для
	     оружия, урона и других сущностей. Значения: invMass = 1 / масса тела;
	     invInertiaTensor = обратный тензор инерции тела, повёрнутый из локального
	     пространства в мировое (worldAxis^T * invInertia * worldAxis; в Doom 3
	     используются вектор-строки); position = point - начало тела (плечо от начала
	     тела до точки); velocity = скорость этой точки тела = линейная скорость +
	     угловая скорость x position. При недопустимом id *info обнуляется и функция
	     выходит. Замечание об оригинале: invMass вычисляется как 1.0f / mass, а не
	     берётся из кэшированного поля invMass.
	====================
*/
void idPhysics_AF::GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const {
	if ( id < 0 || id >= bodies.Num() ) {
		memset( info, 0, sizeof( *info ) );
		return;
	}
	// [EN] Fill invMass, world-space inverse inertia tensor (conjugated by the body's
	//      worldAxis), lever arm and point velocity; invalid id yields all zeros.
	// [RU] Заполняем invMass, обратный тензор инерции в мире (сопряжение через
	//      worldAxis тела), плечо и скорость точки; недопустимый id даёт нули.
	info->invMass = 1.0f / bodies[id]->mass;
	info->invInertiaTensor = bodies[id]->current->worldAxis.Transpose() * bodies[id]->inverseInertiaTensor * bodies[id]->current->worldAxis;
	info->position = point - bodies[id]->current->worldOrigin;
	info->velocity = bodies[id]->current->spatialVelocity.SubVec3(0) + bodies[id]->current->spatialVelocity.SubVec3(1).Cross( info->position );
}

/*
================
idPhysics_AF::ApplyImpulse
================
*/
/*
	====================
	[EN] idPhysics_AF::ApplyImpulse: applies an instantaneous impulse to body id
	     at world point point, changing its velocity directly (no force over
	     time). Ignored when id is invalid, when noImpact is set (figure ignores
	     external impacts) or when the impulse length is below impulseThreshold
	     (to avoid waking a sleeping figure for negligible impulses). Otherwise:
	     linear velocity += invMass * impulse; angular velocity +=
	     I_world^-1 * ((point - origin) x impulse), where I_world^-1 is the
	     inverse inertia tensor in world space. Calls Activate() so the figure
	     resumes simulation. Units: impulse = mass * velocity (world units).
	     @param id [EN] Body index to receive the impulse.
	               [RU] Индекс тела, получающего импульс.
	     @param point [EN] Application point in world coordinates.
	                  [RU] Точка приложения в мировых координатах.
	     @param impulse [EN] Impulse vector in world coordinates (mass * velocity units).
	                    [RU] Вектор импульса в мировых координатах (единицы масса * скорость).
	[RU] idPhysics_AF::ApplyImpulse: прикладывает мгновенный импульс к телу id в
	     мировой точке point, напрямую изменяя его скорость (без силы во времени).
	     Игнорируется при недопустимом id, при установленном noImpact (фигура не
	     реагирует на внешние удары) и при длине импульса ниже impulseThreshold
	     (чтобы не будить спящую фигуру из-за ничтожных импульсов). Иначе: линейная
	     скорость += invMass * impulse; угловая скорость += I_world^-1 * ((point -
	     origin) x impulse), где I_world^-1 — обратный тензор инерции в мировом
	     пространстве. Вызывает Activate(), возобновляя симуляцию фигуры. Единицы:
	     импульс = масса * скорость (мировые юниты).
	====================
*/
void idPhysics_AF::ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse ) {
	if ( id < 0 || id >= bodies.Num() ) {
		return;
	}
	// [EN] Ignore invalid ids, and ignore impacts entirely when noImpact is set or the
	//      impulse is shorter than impulseThreshold (squared lengths compared).
	// [RU] Игнорируем недопустимые id, а также удары при noImpact или если импульс
	//      короче impulseThreshold (сравниваются квадраты длин).
	if ( noImpact || impulse.LengthSqr() < Square( impulseThreshold ) ) {
		return;
	}
	// [EN] invWorldInertiaTensor: inverse inertia tensor of bodies[id] transformed to
	//      world space: worldAxis^T * inverseInertiaTensor * worldAxis (row-vector convention).
	// [RU] invWorldInertiaTensor: обратный тензор инерции bodies[id] в мировом
	//      пространстве: worldAxis^T * inverseInertiaTensor * worldAxis (соглашение
	//      вектор-строк).
	idMat3 invWorldInertiaTensor = bodies[id]->current->worldAxis.Transpose() * bodies[id]->inverseInertiaTensor * bodies[id]->current->worldAxis;
	// [EN] Delta linear velocity = impulse / mass; delta angular velocity = world
	//      inverse inertia * torque impulse (lever arm x impulse). Then wake the figure.
	// [RU] Приращение линейной скорости = импульс / масса; приращение угловой =
	//      мировой обратный тензор инерции * момент импульса (плечо x импульс). Затем
	//      будим фигуру.
	bodies[id]->current->spatialVelocity.SubVec3(0) += bodies[id]->invMass * impulse;
	bodies[id]->current->spatialVelocity.SubVec3(1) += invWorldInertiaTensor * (point - bodies[id]->current->worldOrigin).Cross( impulse );
	Activate();
}

/*
================
idPhysics_AF::AddForce
================
*/
/*
	====================
	[EN] idPhysics_AF::AddForce: accumulates a continuous external force applied
	     at world point point on body id. The force and its torque (point - body
	     origin) x force are added to the body's externalForce vector (linear part
	     and angular part of idVec6). Ignored when noImpact is set or when the body
	     id is invalid. Calls Activate() to wake the figure. External forces are
	     cleared at the end of every simulation step by ClearExternalForce(), so a
	     modder/entity must call AddForce() every frame while the force should last.
	     @param id [EN] Body index to apply the force to.
	               [RU] Индекс тела, к которому прикладывается сила.
	     @param point [EN] Application point in world coordinates.
	                  [RU] Точка приложения в мировых координатах.
	     @param force [EN] Force vector in world coordinates.
	                  [RU] Вектор силы в мировых координатах.
	[RU] idPhysics_AF::AddForce: накапливает непрерывную внешнюю силу, приложенную в
	     мировой точке point к телу id. Сила и её момент (point - начало тела) x force
	     добавляются в вектор externalForce тела (линейная и угловая части idVec6).
	     Игнорируется при noImpact или недопустимом id тела. Вызывает Activate(), будя
	     фигуру. Внешние силы обнуляются в конце каждого шага симуляции в
	     ClearExternalForce(), поэтому моддер/сущность должны вызывать AddForce()
	     каждый кадр, пока сила должна действовать.
	====================
*/
void idPhysics_AF::AddForce( const int id, const idVec3 &point, const idVec3 &force ) {
	// [EN] No impact activation is disabled: ignore external forces completely.
	// [RU] Реакция на удары отключена: полностью игнорируем внешние силы.
	if ( noImpact ) {
		return;
	}
	if ( id < 0 || id >= bodies.Num() ) {
		return;
	}
	// [EN] Accumulate force (linear part 0) and torque = lever arm x force (angular part 1).
	// [RU] Накапливаем силу (линейная часть 0) и момент = плечо x сила (угловая часть 1).
	bodies[id]->current->externalForce.SubVec3( 0 ) += force;
	bodies[id]->current->externalForce.SubVec3( 1 ) += (point - bodies[id]->current->worldOrigin).Cross( force );
	Activate();
}

/*
================
idPhysics_AF::IsAtRest
================
*/
/*
	====================
	[EN] idPhysics_AF::IsAtRest: returns true while the simulation of this figure
	     is suspended, i.e. current.atRest >= 0. atRest is -1 while active and
	     stores the game time (ms) when the figure was put to rest.
	     @return [EN] true if the figure is at rest (suspended), false if active.
	             [RU] true, если фигура в покое (симуляция приостановлена), иначе false.
	[RU] idPhysics_AF::IsAtRest: возвращает true, пока симуляция фигуры
	     приостановлена, то есть current.atRest >= 0. atRest равен -1 при активности и
	     хранит игровое время (мс), когда фигура была усыплена.
	====================
*/
bool idPhysics_AF::IsAtRest( void ) const {
	return current.atRest >= 0;
}

/*
================
idPhysics_AF::GetRestStartTime
================
*/
/*
	====================
	[EN] idPhysics_AF::GetRestStartTime: returns current.atRest, the game time in
	     milliseconds at which the figure came to rest, or -1 if the figure is
	     currently active. Used by the engine to decide when a resting entity may
	     become inactive.
	     @return [EN] Rest start time in ms (>= 0), or -1 if not at rest.
	             [RU] Время начала покоя в мс (>= 0) или -1, если фигура не в покое.
	[RU] idPhysics_AF::GetRestStartTime: возвращает current.atRest — игровое время в
	     миллисекундах, когда фигура успокоилась, или -1, если фигура сейчас активна.
	     Используется движком для решения, когда покоящаяся сущность может стать
	     неактивной.
	====================
*/
int idPhysics_AF::GetRestStartTime( void ) const {
	return current.atRest;
}

/*
================
idPhysics_AF::IsPushable
================
*/
/*
	====================
	[EN] idPhysics_AF::IsPushable: a figure can be pushed by other objects only if
	     it does not ignore impacts (noImpact == false) and either is not bound to
	     a master entity or was explicitly made forcePushable. Master-bound
	     figures normally just follow their master.
	     @return [EN] true if other objects are allowed to push this figure.
	             [RU] true, если другие объекты могут толкать эту фигуру.
	[RU] idPhysics_AF::IsPushable: фигуру могут толкать другие объекты, только если
	     она не игнорирует удары (noImpact == false) и либо не привязана к мастеру,
	     либо явно помечена forcePushable. Привязанные к мастеру фигуры обычно просто
	     следуют за ним.
	====================
*/
bool idPhysics_AF::IsPushable( void ) const {
	return ( !noImpact && ( masterBody == NULL || forcePushable ) );
}

/*
================
idPhysics_AF::SaveState
================
*/
/*
	====================
	[EN] idPhysics_AF::SaveState: snapshots the current pose/velocity state so
	     that RestoreState() can return to it later and SetPushed() can compare
	     saved vs current pose. Copies the figure-level AFPState_t (current ->
	     saved) and memcpy's every body's AFBodyPState_t (worldOrigin, worldAxis,
	     spatialVelocity, externalForce) from body->current into body->saved.
	[RU] idPhysics_AF::SaveState: сохраняет снимок текущих поз/скоростей, чтобы
	     позже RestoreState() мог вернуться к нему, а SetPushed() сравнил сохранённую
	     и текущую позы. Копирует состояние фигуры AFPState_t (current -> saved) и
	     через memcpy переносит AFBodyPState_t каждого тела (worldOrigin, worldAxis,
	     spatialVelocity, externalForce) из body->current в body->saved.
	====================
*/
void idPhysics_AF::SaveState( void ) {
	// [EN] i: loop counter over all bodies.
	// [RU] i: счётчик цикла по всем телам.
	int i;

	// [EN] Save the figure-level state, then copy each body's current physics state
	//      into its saved slot byte-for-byte (AFBodyPState_t is plain data).
	// [RU] Сохраняем состояние фигуры, затем побайтово копируем текущее физическое
	//      состояние каждого тела в его слот saved (AFBodyPState_t — простые данные).
	saved = current;

	for ( i = 0; i < bodies.Num(); i++ ) {
		memcpy( &bodies[i]->saved, bodies[i]->current, sizeof( AFBodyPState_t ) );
	}
}

/*
================
idPhysics_AF::RestoreState
================
*/
/*
	====================
	[EN] idPhysics_AF::RestoreState: restores the snapshot taken by SaveState():
	     current = saved, and every body's current physics state is replaced by
	     body->saved. Then calls EvaluateContacts() so the contact list matches the
	     restored poses. Original note: trees and clip models are not refreshed here
	     (clip model transforms are re-linked later, e.g. by UpdateClipModels()).
	[RU] idPhysics_AF::RestoreState: восстанавливает снимок, сделанный SaveState():
	     current = saved, а текущее физическое состояние каждого тела заменяется на
	     body->saved. Затем вызывается EvaluateContacts(), чтобы список контактов
	     соответствовал восстановленным позам. Замечание об оригинале: деревья и
	     клип-модели здесь не обновляются (привязка клип-моделей выполняется позже,
	     например через UpdateClipModels()).
	====================
*/
void idPhysics_AF::RestoreState( void ) {
	// [EN] i: loop counter over all bodies.
	// [RU] i: счётчик цикла по всем телам.
	int i;

	// [EN] Copy the figure snapshot back and restore each body's current state.
	// [RU] Возвращаем снимок фигуры и восстанавливаем текущее состояние каждого тела.
	current = saved;

	for ( i = 0; i < bodies.Num(); i++ ) {
		*(bodies[i]->current) = bodies[i]->saved;
	}

	EvaluateContacts();
}

/*
================
idPhysics_AF::SetOrigin
================
*/
/*
	====================
	[EN] idPhysics_AF::SetOrigin: moves the whole figure so that the origin of
	     bodies[0] (the reference body) ends up at newOrigin. The id parameter is
	     ignored in the original code: the method always works on bodies[0] and
	     shifts all bodies by the same delta via Translate(). If a masterBody is
	     bound, newOrigin is interpreted in the master's local space (world position
	     = masterOrigin + masterAxis * newOrigin); otherwise it is a world position.
	     @param newOrigin [EN] Desired position of bodies[0] in world space (or in
	                      master-local space when a masterBody is bound).
	                      [RU] Желаемая позиция bodies[0] в мировом пространстве (или
	                      в локальном пространстве мастера, если привязан masterBody).
	     @param id [EN] Ignored by the original implementation (always whole figure).
	               [RU] Игнорируется оригинальной реализацией (всегда вся фигура).
	[RU] idPhysics_AF::SetOrigin: перемещает всю фигуру так, чтобы начало координат
	     bodies[0] (опорного тела) оказалось в newOrigin. Параметр id в оригинале
	     игнорируется: метод всегда работает с bodies[0] и сдвигает все тела на одну и
	     ту же величину через Translate(). Если привязано masterBody, newOrigin
	     трактуется в локальном пространстве мастера (мировая позиция = masterOrigin +
	     masterAxis * newOrigin), иначе — это мировая позиция.
	====================
*/
void idPhysics_AF::SetOrigin( const idVec3 &newOrigin, int id ) {
	// [EN] Master bound: convert newOrigin from master space to world space, then
	//      translate by the difference to bodies[0]. Otherwise translate directly in
	//      world space. Either way the id parameter is not used (original code).
	// [RU] Мастер привязан: переводим newOrigin из пространства мастера в мировое и
	//      сдвигаем на разницу относительно bodies[0]. Иначе сдвигаем прямо в мировом
	//      пространстве. В обоих случаях параметр id не используется (код оригинала).
	if ( masterBody ) {
		Translate( masterBody->current->worldOrigin + masterBody->current->worldAxis * newOrigin - bodies[0]->current->worldOrigin );
	} else {
		Translate( newOrigin - bodies[0]->current->worldOrigin );
	}
}

/*
================
idPhysics_AF::SetAxis
================
*/
/*
	====================
	[EN] idPhysics_AF::SetAxis: rotates the whole figure so that the orientation
	     of bodies[0] becomes newAxis. The id parameter is ignored in the original
	     code. If a masterBody is bound, newAxis is interpreted relative to the
	     master axis (desired world axis = newAxis * masterBody axis). The relative
	     rotation from the current axis to the desired axis is computed as a matrix
	     and converted to an idRotation around bodies[0]'s world origin; Rotate()
	     then rotates all bodies and world-attached constraints and relinks clip models.
	     @param newAxis [EN] Desired orientation of bodies[0] (relative to the master
	                    axis when a masterBody is bound).
	                    [RU] Желаемая ориентация bodies[0] (относительно оси мастера,
	                    если привязан masterBody).
	     @param id [EN] Ignored by the original implementation (always whole figure).
	               [RU] Игнорируется оригинальной реализацией (всегда вся фигура).
	[RU] idPhysics_AF::SetAxis: поворачивает всю фигуру так, чтобы ориентация
	     bodies[0] стала newAxis. Параметр id в оригинале игнорируется. Если привязано
	     masterBody, newAxis трактуется относительно оси мастера (желаемая мировая ось
	     = newAxis * ось masterBody). Относительный поворот от текущей оси к желаемой
	     вычисляется как матрица и переводится в idRotation вокруг мирового начала
	     bodies[0]; затем Rotate() поворачивает все тела и привязанные к миру
	     ограничения и перепривязывает клип-модели.
	====================
*/
void idPhysics_AF::SetAxis( const idMat3 &newAxis, int id ) {
	// [EN] axis: relative rotation matrix between current and desired orientation;
	//      rotation: that rotation converted to axis/angle form with its pivot at bodies[0].
	// [RU] axis: матрица относительного поворота между текущей и желаемой ориентацией;
	//      rotation: этот поворот в форме ось/угол с центром в bodies[0].
	idMat3 axis;
	idRotation rotation;

	// [EN] Relative rotation = currentAxis^T * desiredAxis, where desiredAxis is
	//      newAxis * masterAxis when bound to a master. Set the rotation's origin to
	//      bodies[0]'s world origin so the whole figure turns about body 0.
	// [RU] Относительный поворот = currentAxis^T * desiredAxis, где desiredAxis равен
	//      newAxis * masterAxis при привязке к мастеру. Начало поворота задаём в
	//      мировом начале bodies[0], чтобы вся фигура вращалась вокруг тела 0.
	if ( masterBody ) {
		axis = bodies[0]->current->worldAxis.Transpose() * ( newAxis * masterBody->current->worldAxis );
	} else {
		axis = bodies[0]->current->worldAxis.Transpose() * newAxis;
	}
	rotation = axis.ToRotation();
	rotation.SetOrigin( bodies[0]->current->worldOrigin );

	Rotate( rotation );
}

/*
================
idPhysics_AF::Translate
================
*/
/*
	====================
	[EN] idPhysics_AF::Translate: moves the whole figure by a world-space
	     translation vector. The id parameter is ignored (always all bodies).
	     If worldConstraintsLocked is false, every constraint's virtual Translate()
	     is called first so the parts attached to the world move too: for example
	     a joint with body2 == NULL moves its world anchor2, while joints between
	     two bodies keep their local anchors and move with the bodies. Then every
	     body's worldOrigin is shifted, Activate() wakes the figure (adding gravity
	     if it was at rest) and UpdateClipModels() relinks all collision models at
	     the new poses.
	     @param translation [EN] World-space displacement vector.
	                        [RU] Вектор перемещения в мировом пространстве.
	     @param id [EN] Unused by the original implementation (always whole figure).
	               [RU] Не используется оригинальной реализацией (всегда вся фигура).
	[RU] idPhysics_AF::Translate: перемещает всю фигуру на вектор translation в
	     мировом пространстве. Параметр id игнорируется (всегда все тела). Если
	     worldConstraintsLocked == false, сначала вызывается виртуальный Translate()
	     каждого ограничения, чтобы сдвинулись и части, привязанные к миру: например,
	     у шарнира с body2 == NULL сдвигается мировой якорь anchor2, а шарниры между
	     двумя телами сохраняют локальные якоря и движутся вместе с телами. Затем
	     сдвигаются worldOrigin всех тел, Activate() будит фигуру (добавляя гравитацию,
	     если она была в покое), а UpdateClipModels() перепривязывает все коллизионные
	     модели в новых позах.
	====================
*/
void idPhysics_AF::Translate( const idVec3 &translation, int id ) {
	// [EN] i: loop counter; body: current body cursor.
	// [RU] i: счётчик цикла; body: указатель на текущее тело.
	int i;
	idAFBody *body;

	// [EN] Move all constraints attached to the world (unless locked).
	// [RU] Двигаем все ограничения, привязанные к миру (если они не заблокированы).
	// [EN] Original comment: translate constraints attached to the world.
	// [RU] Оригинальный комментарий: сдвигаем ограничения, привязанные к миру.
	if ( !worldConstraintsLocked ) {
		// translate constraints attached to the world
		for ( i = 0; i < constraints.Num(); i++ ) {
			constraints[i]->Translate( translation );
		}
	}

	// [EN] Shift every body's world origin by the same vector.
	// [RU] Сдвигаем мировое начало каждого тела на один и тот же вектор.
	// translate all the bodies
	for ( i = 0; i < bodies.Num(); i++ ) {

		body = bodies[i];
		body->current->worldOrigin += translation;
	}

	// [EN] Wake the figure and re-link collision models so traces see the new poses.
	// [RU] Будим фигуру и перепривязываем коллизионные модели, чтобы трассировки
	//      видели новые позы.
	Activate();

	UpdateClipModels();
}

/*
================
idPhysics_AF::Rotate
================
*/
/*
	====================
	[EN] idPhysics_AF::Rotate: rotates the whole figure by rotation (axis, angle
	     in degrees, pivot point). The id parameter is ignored (always all
	     bodies). If worldConstraintsLocked is false, each constraint's virtual
	     Rotate() is called first to rotate the world-attached part of constraints
	     (e.g. anchor2 of a joint with body2 == NULL). Then every body's
	     worldOrigin is rotated as a point (origin *= rotation) and its worldAxis
	     is multiplied by rotation.ToMat3(). Finally Activate() and
	     UpdateClipModels() wake the figure and relink all collision models.
	     @param rotation [EN] Rotation (axis, angle, pivot) to apply in world space.
	                    [RU] Поворот (ось, угол, центр), применяемый в мировом пространстве.
	     @param id [EN] Unused by the original implementation (always whole figure).
	               [RU] Не используется оригинальной реализацией (всегда вся фигура).
	[RU] idPhysics_AF::Rotate: поворачивает всю фигуру на rotation (ось, угол в
	     градусах, центр вращения). Параметр id игнорируется (всегда все тела). Если
	     worldConstraintsLocked == false, сначала вызывается виртуальный Rotate()
	     каждого ограничения, чтобы повернуть привязанную к миру часть ограничений
	     (например, anchor2 шарнира с body2 == NULL). Затем мировое начало каждого тела
	     поворачивается как точка (origin *= rotation), а worldAxis умножается на
	     rotation.ToMat3(). В конце Activate() и UpdateClipModels() будят фигуру и
	     перепривязывают все коллизионные модели.
	====================
*/
void idPhysics_AF::Rotate( const idRotation &rotation, int id ) {
	// [EN] i: loop counter; body: current body cursor.
	// [RU] i: счётчик цикла; body: указатель на текущее тело.
	int i;
	idAFBody *body;

	// [EN] Rotate constraints attached to the world (unless locked).
	// [RU] Поворачиваем ограничения, привязанные к миру (если не заблокированы).
	// [EN] Original comment: rotate constraints attached to the world.
	// [RU] Оригинальный комментарий: поворачиваем ограничения, привязанные к миру.
	if ( !worldConstraintsLocked ) {
		// rotate constraints attached to the world
		for ( i = 0; i < constraints.Num(); i++ ) {
			constraints[i]->Rotate( rotation );
		}
	}

	// [EN] Rotate every body: its origin as a point around the rotation pivot, and
	//      its 3x3 axis matrix by the rotation matrix.
	// [RU] Поворачиваем каждое тело: его начало как точку вокруг центра поворота и
	//      матрицу осей 3x3 на матрицу поворота.
	// rotate all the bodies
	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

		body->current->worldOrigin *= rotation;
		body->current->worldAxis *= rotation.ToMat3();
	}

	// [EN] Wake the figure and re-link collision models at the rotated poses.
	// [RU] Будим фигуру и перепривязываем коллизионные модели в повёрнутых позах.
	Activate();

	UpdateClipModels();
}

/*
================
idPhysics_AF::GetOrigin
================
*/
/*
	====================
	[EN] idPhysics_AF::GetOrigin: returns a reference to the world-space origin
	     of body id (bodies[id]->current->worldOrigin). For an invalid id it
	     returns the global zero vector vec3_origin instead. The header declares
	     id with default value 0, so GetOrigin() reads the reference body.
	     @param id [EN] Body index (default 0 in the declaration).
	               [RU] Индекс тела (по умолчанию 0 в объявлении).
	     @return [EN] Const reference to the body's world origin, or vec3_origin
	             for an out-of-range id.
	             [RU] Константная ссылка на мировое начало тела или vec3_origin
	             при недопустимом индексе.
	[RU] idPhysics_AF::GetOrigin: возвращает ссылку на мировое начало тела id
	     (bodies[id]->current->worldOrigin). При недопустимом id возвращается глобальный
	     нулевой вектор vec3_origin. В заголовке у id значение по умолчанию 0, поэтому
	     GetOrigin() читает опорное тело.
	====================
*/
const idVec3 &idPhysics_AF::GetOrigin( int id ) const {
	if ( id < 0 || id >= bodies.Num() ) {
		return vec3_origin;
	}
	else {
		return bodies[id]->current->worldOrigin;
	}
}

/*
================
idPhysics_AF::GetAxis
================
*/
/*
	====================
	[EN] idPhysics_AF::GetAxis: returns a reference to the 3x3 world orientation
	     matrix of body id (columns/rows are the body's local axes in world space
	     according to Doom 3's row-vector matrix convention). For an invalid id it
	     returns the global identity matrix mat3_identity. Default id is 0 in the
	     declaration.
	     @param id [EN] Body index (default 0 in the declaration).
	               [RU] Индекс тела (по умолчанию 0 в объявлении).
	     @return [EN] Const reference to the body's world axis matrix, or
	             mat3_identity for an out-of-range id.
	             [RU] Константная ссылка на матрицу осей тела в мире или
	             mat3_identity при недопустимом индексе.
	[RU] idPhysics_AF::GetAxis: возвращает ссылку на матрицу ориентации 3x3 тела id в
	     мировом пространстве (в соглашении Doom 3 с вектор-строками). При
	     недопустимом id возвращается глобальная единичная матрица mat3_identity. По
	     умолчанию id = 0 в объявлении.
	====================
*/
const idMat3 &idPhysics_AF::GetAxis( int id ) const {
	if ( id < 0 || id >= bodies.Num() ) {
		return mat3_identity;
	}
	else {
		return bodies[id]->current->worldAxis;
	}
}

/*
================
idPhysics_AF::SetLinearVelocity
================
*/
/*
	====================
	[EN] idPhysics_AF::SetLinearVelocity: sets the linear velocity of body id to
	     newLinearVelocity (world space, world units per second), stored in the
	     linear part SubVec3(0) of the body's spatialVelocity idVec6. Invalid ids
	     are silently ignored. Calls Activate() so the figure resumes simulation
	     (and receives gravity immediately if it was at rest).
	     @param newLinearVelocity [EN] New linear velocity in world space.
	                              [RU] Новая линейная скорость в мировом пространстве.
	     @param id [EN] Body index (default 0 in the declaration).
	               [RU] Индекс тела (по умолчанию 0 в объявлении).
	[RU] idPhysics_AF::SetLinearVelocity: задаёт линейную скорость тела id равной
	     newLinearVelocity (мировое пространство, мировые юниты в секунду), она
	     хранится в линейной части SubVec3(0) вектора spatialVelocity (idVec6) тела.
	     Недопустимые id молча игнорируются. Вызывается Activate(), чтобы фигура
	     возобновила симуляцию (и сразу получила гравитацию, если была в покое).
	====================
*/
void idPhysics_AF::SetLinearVelocity( const idVec3 &newLinearVelocity, int id ) {
	if ( id < 0 || id >= bodies.Num() ) {
		return;
	}
	// [EN] Store the new linear velocity and wake the figure.
	// [RU] Записываем новую линейную скорость и будим фигуру.
	bodies[id]->current->spatialVelocity.SubVec3( 0 ) = newLinearVelocity;
	Activate();
}

/*
================
idPhysics_AF::SetAngularVelocity
================
*/
/*
	====================
	[EN] idPhysics_AF::SetAngularVelocity: sets the angular velocity of body id
	     to newAngularVelocity (world space, radians per second, stored in the
	     angular part SubVec3(1) of spatialVelocity). Invalid ids are silently
	     ignored. Calls Activate() to wake the figure.
	     @param newAngularVelocity [EN] New angular velocity in world space
	                               (radians per second).
	                               [RU] Новая угловая скорость в мировом пространстве
	                               (радианы в секунду).
	     @param id [EN] Body index (default 0 in the declaration).
	               [RU] Индекс тела (по умолчанию 0 в объявлении).
	[RU] idPhysics_AF::SetAngularVelocity: задаёт угловую скорость тела id равной
	     newAngularVelocity (мировое пространство, радианы в секунду, хранится в
	     угловой части SubVec3(1) вектора spatialVelocity). Недопустимые id молча
	     игнорируются. Вызывается Activate(), будя фигуру.
	====================
*/
void idPhysics_AF::SetAngularVelocity( const idVec3 &newAngularVelocity, int id ) {
	if ( id < 0 || id >= bodies.Num() ) {
		return;
	}
	// [EN] Store the new angular velocity and wake the figure.
	// [RU] Записываем новую угловую скорость и будим фигуру.
	bodies[id]->current->spatialVelocity.SubVec3( 1 ) = newAngularVelocity;
	Activate();
}

/*
================
idPhysics_AF::GetLinearVelocity
================
*/
/*
	====================
	[EN] idPhysics_AF::GetLinearVelocity: returns a const reference to the
	     linear velocity of body id (linear part SubVec3(0) of spatialVelocity,
	     world space, world units/sec). For an invalid id returns vec3_origin.
	     @param id [EN] Body index (default 0 in the declaration).
	               [RU] Индекс тела (по умолчанию 0 в объявлении).
	     @return [EN] Const reference to the body's linear velocity, or
	             vec3_origin for an out-of-range id.
	             [RU] Константная ссылка на линейную скорость тела или vec3_origin
	             при недопустимом индексе.
	[RU] idPhysics_AF::GetLinearVelocity: возвращает константную ссылку на линейную
	     скорость тела id (линейная часть SubVec3(0) вектора spatialVelocity, мировое
	     пространство, мировые юниты/с). При недопустимом id возвращается vec3_origin.
	====================
*/
const idVec3 &idPhysics_AF::GetLinearVelocity( int id ) const {
	if ( id < 0 || id >= bodies.Num() ) {
		return vec3_origin;
	}
	else {
		return bodies[id]->current->spatialVelocity.SubVec3( 0 );
	}
}

/*
================
idPhysics_AF::GetAngularVelocity
================
*/
/*
	====================
	[EN] idPhysics_AF::GetAngularVelocity: returns a const reference to the
	     angular velocity of body id (angular part SubVec3(1) of spatialVelocity,
	     world space, radians/sec). For an invalid id returns vec3_origin.
	     @param id [EN] Body index (default 0 in the declaration).
	               [RU] Индекс тела (по умолчанию 0 в объявлении).
	     @return [EN] Const reference to the body's angular velocity, or
	             vec3_origin for an out-of-range id.
	             [RU] Константная ссылка на угловую скорость тела или vec3_origin
	             при недопустимом индексе.
	[RU] idPhysics_AF::GetAngularVelocity: возвращает константную ссылку на угловую
	     скорость тела id (угловая часть SubVec3(1) вектора spatialVelocity, мировое
	     пространство, радианы/с). При недопустимом id возвращается vec3_origin.
	====================
*/
const idVec3 &idPhysics_AF::GetAngularVelocity( int id ) const {
	if ( id < 0 || id >= bodies.Num() ) {
		return vec3_origin;
	}
	else {
		return bodies[id]->current->spatialVelocity.SubVec3( 1 );
	}
}

/*
================
idPhysics_AF::ClipTranslation
================
*/
/*
	====================
	[EN] idPhysics_AF::ClipTranslation: sweeps the whole figure by translation
	     through the collision world and reports the first blocking hit in
	     trace_t results. For every body whose clip model is a trace model, it
	     performs Translation() (world sweep, ignoring self) or TranslationModel()
	     (sweep only against the supplied clip model) and keeps the trace with the
	     smallest fraction (1.0 = no hit, initialized first). results.endpos and
	     results.endAxis are then expressed as the pose of bodies[0] moved by that
	     fraction. The model parameter is optional: pass a clip model to test only
	     against that object, or NULL to test against the world. Original notes:
	     results is only partially initialized (fraction, endpos, endAxis), and the
	     final pose uses bodies[0] without checking that the figure has bodies.
	     @param results [EN] Output trace: fraction of the move that is free plus
	                    the resulting end position/axis for bodies[0].
	                    [RU] Выходная трассировка: доля свободного хода и итоговые
	                    конечные позиция/оси для bodies[0].
	     @param translation [EN] World-space translation vector to sweep along.
	                        [RU] Вектор перемещения в мировом пространстве.
	     @param model [EN] Optional clip model to collide against only; NULL means
	                  collide with the world.
	                  [RU] Необязательная клип-модель, с которой проверяется
	                  столкновение; NULL — столкновение с миром.
	[RU] idPhysics_AF::ClipTranslation: «протягивает» всю фигуру на translation
	     сквозь мир столкновений и возвращает первое препятствие в trace_t results.
	     Для каждого тела, чья клип-модель является трассировочной моделью,
	     выполняется Translation() (протяжка по миру, игнорируя себя) или
	     TranslationModel() (протяжка только против переданной клип-модели), и
	     сохраняется трассировка с наименьшей fraction (1.0 = нет попадания,
	     начальное значение). Затем results.endpos и results.endAxis выражаются как
	     поза bodies[0], сдвинутая на эту долю. Параметр model необязателен: передайте
	     клип-модель, чтобы проверять только её, или NULL — проверять мир. Замечания об
	     оригинале: results инициализируется лишь частично (fraction, endpos, endAxis),
	     а итоговая поза использует bodies[0] без проверки, что тела вообще есть.
	====================
*/
void idPhysics_AF::ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const {
	// [EN] i: loop counter; body: current body cursor; bodyResults: scratch trace_t
	//      for the current body's sweep, compared with the best result so far.
	// [RU] i: счётчик цикла; body: текущее тело; bodyResults: временная trace_t для
	//      протяжки текущего тела, сравнивается с лучшим результатом на данный момент.
	int i;
	idAFBody *body;
	trace_t bodyResults;

	// [EN] Start with fraction 1.0 (the full move is free); other trace fields are
	//      filled at the end from bodies[0].
	// [RU] Начинаем с fraction 1.0 (весь ход свободен); остальные поля трассировки
	//      заполняются в конце по bodies[0].
	results.fraction = 1.0f;

	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

	// [EN] Only trace-model clip models can be swept. If model != NULL test only
	//      against that model (TranslationModel), otherwise test against the world
	//      (Translation) and ignore the owning entity self.
	// [RU] Протягивать можно только трассировочные клип-модели. Если model != NULL,
	//      проверяем только против неё (TranslationModel), иначе — против мира
	//      (Translation), игнорируя владеющую сущность self.
		if ( body->clipModel->IsTraceModel() ) {
			if ( model ) {
				gameLocal.clip.TranslationModel( bodyResults, body->current->worldOrigin, body->current->worldOrigin + translation,
									body->clipModel, body->current->worldAxis, body->clipMask,
										model->Handle(), model->GetOrigin(), model->GetAxis() );
			}
			else {
				gameLocal.clip.Translation( bodyResults, body->current->worldOrigin, body->current->worldOrigin + translation,
									body->clipModel, body->current->worldAxis, body->clipMask, self );
			}
	// [EN] Keep the nearest hit: smaller fraction means the body hit something sooner.
	// [RU] Оставляем ближайшее попадание: меньшая fraction означает, что тело
	//      встретило препятствие раньше.
			if ( bodyResults.fraction < results.fraction ) {
				results = bodyResults;
			}
		}
	}

	// [EN] Compute the final end position/axis of the figure from bodies[0]'s pose
	//      advanced by the fraction of translation that was free.
	// [RU] Вычисляем итоговые конечные позицию/оси фигуры по позе bodies[0],
	//      продвинутой на свободную долю translation.
	results.endpos = bodies[0]->current->worldOrigin + results.fraction * translation;
	results.endAxis = bodies[0]->current->worldAxis;
}

/*
================
idPhysics_AF::ClipRotation
================
*/
/*
	====================
	[EN] idPhysics_AF::ClipRotation: rotates the whole figure by rotation (axis,
	     angle in degrees, pivot) and reports the first blocking hit in trace_t
	     results, using Rotation() (world, ignoring self) or RotationModel()
	     (against the given model only) for every trace-model body. Keeps the
	     smallest fraction (1.0 = no hit). partialRotation = rotation * fraction,
	     and results.endpos/endAxis describe bodies[0]'s pose rotated by that
	     partial rotation around the same pivot. Original notes: results is only
	     partially initialized (fraction, endpos, endAxis), and bodies[0] is used
	     without checking for an empty figure.
	     @param results [EN] Output trace: fraction of the rotation that is free plus
	                    the resulting end position/axis of bodies[0].
	                    [RU] Выходная трассировка: доля свободного поворота и
	                    итоговые конечные позиция/оси bodies[0].
	     @param rotation [EN] Rotation to sweep (axis, angle in degrees, pivot).
	                    [RU] Протягиваемый поворот (ось, угол в градусах, центр).
	     @param model [EN] Optional clip model to collide against only; NULL means
	                  collide with the world.
	                  [RU] Необязательная клип-модель для проверки; NULL — мир.
	[RU] idPhysics_AF::ClipRotation: поворачивает всю фигуру на rotation (ось, угол в
	     градусах, центр) и возвращает первое препятствие в trace_t results, вызывая
	     Rotation() (мир, игнорируя себя) или RotationModel() (только против заданной
	     модели) для каждого тела с трассировочной моделью. Оставляется наименьшая
	     fraction (1.0 = нет попадания). partialRotation = rotation * fraction, а
	     results.endpos/endAxis описывают позу bodies[0], повёрнутую на этот частичный
	     поворот вокруг того же центра. Замечания об оригинале: results инициализируется
	     лишь частично (fraction, endpos, endAxis), bodies[0] используется без проверки
	     на пустую фигуру.
	====================
*/
void idPhysics_AF::ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const {
	// [EN] i: loop counter; body: current body cursor; bodyResults: scratch trace_t
	//      for the current body; partialRotation: rotation scaled by the final fraction,
	//      used to compute bodies[0]'s end pose.
	// [RU] i: счётчик цикла; body: текущее тело; bodyResults: временная trace_t для
	//      текущего тела; partialRotation: поворот, умноженный на итоговую fraction,
	//      используется для вычисления конечной позы bodies[0].
	int i;
	idAFBody *body;
	trace_t bodyResults;
	idRotation partialRotation;

	// [EN] Assume the full rotation is free until a nearer hit is found.
	// [RU] Считаем весь поворот свободным, пока не найдено более близкое попадание.
	results.fraction = 1.0f;

	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

	// [EN] Sweep each trace-model body; against the optional model (RotationModel) or
	//      against the world ignoring the owner (Rotation).
	// [RU] Протягиваем каждое тело с трассировочной моделью: против необязательной
	//      модели (RotationModel) или против мира, игнорируя владельца (Rotation).
		if ( body->clipModel->IsTraceModel() ) {
			if ( model ) {
				gameLocal.clip.RotationModel( bodyResults, body->current->worldOrigin, rotation,
									body->clipModel, body->current->worldAxis, body->clipMask,
										model->Handle(), model->GetOrigin(), model->GetAxis() );
			}
			else {
				gameLocal.clip.Rotation( bodyResults, body->current->worldOrigin, rotation,
									body->clipModel, body->current->worldAxis, body->clipMask, self );
			}
	// [EN] Keep the earliest hit (smallest fraction).
	// [RU] Оставляем самое раннее попадание (наименьшую fraction).
			if ( bodyResults.fraction < results.fraction ) {
				results = bodyResults;
			}
		}
	}

	// [EN] Scale the rotation by the free fraction and apply it to bodies[0]'s origin
	//      and axis to produce the figure's end pose.
	// [RU] Масштабируем поворот на свободную долю и применяем к началу и осям
	//      bodies[0], получая конечную позу фигуры.
	partialRotation = rotation * results.fraction;
	results.endpos = bodies[0]->current->worldOrigin * partialRotation;
	results.endAxis = bodies[0]->current->worldAxis * partialRotation.ToMat3();
}

/*
================
idPhysics_AF::ClipContents
================
*/
/*
	====================
	[EN] idPhysics_AF::ClipContents: returns the bitwise OR of collision
	     contents flags (CONTENTS_* bits such as solid, water, corpse, ...) found
	     at the positions of all trace-model bodies of the figure. For every body
	     it calls Contents() against the world or ContentsModel() against the
	     supplied model, passing contents mask -1 (test all content types).
	     @param model [EN] Optional clip model to query against; NULL queries the
	                  world ignoring no entity (passes NULL as the ignore entity).
	                  [RU] Необязательная клип-модель для запроса; NULL — запрос по
	                  миру (в качестве игнорируемой сущности передаётся NULL).
	     @return [EN] Combined contents bitmask at the bodies' locations (0 if none).
	             [RU] Объединённая битовая маска содержимого в местах тел (0, если пусто).
	[RU] idPhysics_AF::ClipContents: возвращает побитовое ИЛИ флагов содержимого
	     столкновений (биты CONTENTS_*: solid, water, corpse и т.п.) в позициях всех
	     тел фигуры с трассировочными моделями. Для каждого тела вызывается Contents()
	     по миру или ContentsModel() по переданной модели с маской содержимого -1
	     (проверять все типы содержимого).
	====================
*/
int idPhysics_AF::ClipContents( const idClipModel *model ) const {
	// [EN] i: loop counter; contents: accumulated bitmask (initialized to 0); body:
	//      current body cursor.
	// [RU] i: счётчик цикла; contents: накопленная битовая маска (изначально 0); body:
	//      указатель на текущее тело.
	int i, contents;
	idAFBody *body;

	// [EN] Start with no contents and OR in the contents found at every body.
	// [RU] Начинаем с нуля и добавляем через ИЛИ содержимое, найденное у каждого тела.
	contents = 0;

	for ( i = 0; i < bodies.Num(); i++ ) {
		body = bodies[i];

	// [EN] Only trace-model bodies carry usable content; query ContentsModel against
	//      the given model or Contents against the world (contents mask -1 = all).
	// [RU] Содержимое имеет смысл только у тел с трассировочной моделью; запрашиваем
	//      ContentsModel по заданной модели или Contents по миру (маска -1 = все).
		if ( body->clipModel->IsTraceModel() ) {
			if ( model ) {
				contents |= gameLocal.clip.ContentsModel( body->current->worldOrigin,
									body->clipModel, body->current->worldAxis, -1,
										model->Handle(), model->GetOrigin(), model->GetAxis() );
			}
			else {
				contents |= gameLocal.clip.Contents( body->current->worldOrigin,
									body->clipModel, body->current->worldAxis, -1, NULL );
			}
		}
	}

	return contents;
}

/*
================
idPhysics_AF::DisableClip
================
*/
/*
	====================
	[EN] idPhysics_AF::DisableClip: disables (sets enabled = false) the clip
	     model of every body. Disabled clip models stay linked in the clip world
	     but are skipped by collision queries; used during self-collision passes
	     and by the base physics interface.
	[RU] idPhysics_AF::DisableClip: отключает (enabled = false) клип-модель каждого
	     тела. Отключённые клип-модели остаются привязанными к клип-миру, но
	     пропускаются запросами столкновений; используется при самоколлизиях и общим
	     физическим интерфейсом.
	====================
*/
void idPhysics_AF::DisableClip( void ) {
	// [EN] i: loop counter over all bodies.
	// [RU] i: счётчик цикла по всем телам.
	int i;

	for ( i = 0; i < bodies.Num(); i++ ) {
		bodies[i]->clipModel->Disable();
	}
}

/*
================
idPhysics_AF::EnableClip
================
*/
/*
	====================
	[EN] idPhysics_AF::EnableClip: re-enables (enabled = true) the clip model of
	     every body (opposite of DisableClip()).
	[RU] idPhysics_AF::EnableClip: снова включает (enabled = true) клип-модель
	     каждого тела (противоположность DisableClip()).
	====================
*/
void idPhysics_AF::EnableClip( void ) {
	// [EN] i: loop counter over all bodies.
	// [RU] i: счётчик цикла по всем телам.
	int i;

	for ( i = 0; i < bodies.Num(); i++ ) {
		bodies[i]->clipModel->Enable();
	}
}

/*
================
idPhysics_AF::UnlinkClip
================
*/
/*
	====================
	[EN] idPhysics_AF::UnlinkClip: unlinks every body's clip model from the clip
	     world (removes its sector links and returns link records to the allocator),
	     keeping shape and pose. Used when the entity is hidden or removed from the
	     world; LinkClip()/UpdateClipModels() link the models back at current poses.
	[RU] idPhysics_AF::UnlinkClip: отвязывает клип-модель каждого тела от клип-мира
	     (удаляет связи с секторами и возвращает записи связей аллокатору), сохраняя
	     форму и позу. Используется, когда сущность скрыта или удалена из мира;
	     LinkClip()/UpdateClipModels() привязывают модели заново в текущих позах.
	====================
*/
void idPhysics_AF::UnlinkClip( void ) {
	// [EN] i: loop counter over all bodies.
	// [RU] i: счётчик цикла по всем телам.
	int i;

	for ( i = 0; i < bodies.Num(); i++ ) {
		bodies[i]->clipModel->Unlink();
	}
}

/*
================
idPhysics_AF::LinkClip
================
*/
/*
	====================
	[EN] idPhysics_AF::LinkClip: links all body clip models into the collision
	     world at their current poses by calling UpdateClipModels(), which calls
	     clipModel->Link(gameLocal.clip, self, clipModel->GetId(), current origin,
	     current axis) for each body.
	[RU] idPhysics_AF::LinkClip: привязывает клип-модели всех тел к миру
	     столкновений в их текущих позах через UpdateClipModels(), который для
	     каждого тела вызывает clipModel->Link(gameLocal.clip, self,
	     clipModel->GetId(), текущее начало, текущие оси).
	====================
*/
void idPhysics_AF::LinkClip( void ) {
	UpdateClipModels();
}

/*
================
idPhysics_AF::SetPushed
================
*/
/*
	====================
	[EN] idPhysics_AF::SetPushed: computes the velocity with which the whole
	     figure is being pushed/carried during the last frame by comparing the
	     saved pose (SaveState) and the current pose of bodies[0], and adds it to
	     current.pushVelocity (idVec6: linear [0..2], angular [3..5]). Linear
	     velocity = (currentOrigin - savedOrigin) / dt where dt is deltaTime ms
	     converted to seconds (idMath::M_MS2SEC). Rotation between saved and
	     current axes becomes an idRotation; angular velocity = rotation axis *
	     (-angle in radians) / dt. Original quirk: the rotation angle is negated,
	     so a positive rotation produces a negative angular push velocity, and
	     deltaTime is not checked for zero. During Evaluate() the push velocity is
	     temporarily subtracted from and later added back to all body velocities
	     so that the AF simulates in the pusher's frame.
	     @param deltaTime [EN] Time in milliseconds since the saved state.
	                      [RU] Время в миллисекундах, прошедшее с момента сохранения.
	[RU] idPhysics_AF::SetPushed: вычисляет скорость, с которой вся фигура
	     проталкивается/переносится за последний кадр, сравнивая сохранённую позу
	     (SaveState) и текущую позу bodies[0], и добавляет её в current.pushVelocity
	     (idVec6: линейная [0..2], угловая [3..5]). Линейная скорость =
	     (currentOrigin - savedOrigin) / dt, где dt — deltaTime в мс, переведённое в
	     секунды (idMath::M_MS2SEC). Поворот между сохранёнными и текущими осями
	     становится idRotation; угловая скорость = ось поворота * (-угол в радианах) /
	     dt. Особенность оригинала: угол поворота берётся с минусом, поэтому
	     положительный поворот даёт отрицательную угловую скорость толчка, а deltaTime
	     не проверяется на ноль. В Evaluate() скорость толчка временно вычитается, а
	     затем прибавляется обратно ко всем скоростям тел, чтобы AF симулировалась в
	     системе координат толкающего.
	====================
*/
void idPhysics_AF::SetPushed( int deltaTime ) {
	// [EN] body: bodies[0], the reference body whose motion represents the whole
	//      figure; rotation: relative rotation from saved to current world axes.
	// [RU] body: bodies[0], опорное тело, чьё движение представляет всю фигуру;
	//      rotation: относительный поворот от сохранённых к текущим мировым осям.
	idAFBody *body;
	idRotation rotation;

	// [EN] Guard: do nothing if the figure has no bodies yet. Otherwise compare the
	//      saved and current poses of bodies[0].
	// [RU] Проверка: если в фигуре ещё нет тел, ничего не делаем. Иначе сравниваем
	//      сохранённую и текущую позы bodies[0].
	if ( bodies.Num() ) {
		body = bodies[0];
		rotation = ( body->saved.worldAxis.Transpose() * body->current->worldAxis ).ToRotation();

	// [EN] Velocity with which the AF is pushed: linear displacement / dt (ms -> sec)
	//      and angular displacement / dt. The angle from idRotation is in degrees, so
	//      DEG2RAD converts it to radians; the minus sign is original code.
	// [RU] Скорость, с которой проталкивается AF: линейное смещение / dt (мс -> с)
	//      и угловое смещение / dt. Угол idRotation в градусах, DEG2RAD переводит его
	//      в радианы; знак минус — код оригинала.
		// velocity with which the af is pushed
		current.pushVelocity.SubVec3(0) += ( body->current->worldOrigin - body->saved.worldOrigin ) / ( deltaTime * idMath::M_MS2SEC );
		current.pushVelocity.SubVec3(1) += rotation.GetVec() * -DEG2RAD( rotation.GetAngle() ) / ( deltaTime * idMath::M_MS2SEC );
	}
}

/*
================
idPhysics_AF::GetPushedLinearVelocity
================
*/
/*
	====================
	[EN] idPhysics_AF::GetPushedLinearVelocity: returns the linear part
	     (SubVec3(0)) of current.pushVelocity, the push velocity computed by
	     SetPushed(). It is a const reference to internal state (valid until the
	     next simulation step). Original quirk: the id parameter is ignored; the
	     velocity always belongs to the whole figure (bodies[0]).
	     @param id [EN] Ignored by the original implementation (default 0).
	               [RU] Игнорируется оригинальной реализацией (по умолчанию 0).
	     @return [EN] Const reference to the pushed linear velocity vector.
	             [RU] Константная ссылка на вектор линейной скорости толчка.
	[RU] idPhysics_AF::GetPushedLinearVelocity: возвращает линейную часть
	     (SubVec3(0)) current.pushVelocity — скорость толчка, вычисленную SetPushed().
	     Это константная ссылка на внутреннее состояние (действительна до следующего
	     шага симуляции). Особенность оригинала: параметр id игнорируется; скорость
	     всегда относится ко всей фигуре (bodies[0]).
	====================
*/
const idVec3 &idPhysics_AF::GetPushedLinearVelocity( const int id ) const {
	return current.pushVelocity.SubVec3(0);
}

/*
================
idPhysics_AF::GetPushedAngularVelocity
================
*/
/*
	====================
	[EN] idPhysics_AF::GetPushedAngularVelocity: returns the angular part
	     (SubVec3(1)) of current.pushVelocity (radians/sec, see SetPushed()).
	     Const reference to internal state; the id parameter is ignored in the
	     original code.
	     @param id [EN] Ignored by the original implementation (default 0).
	               [RU] Игнорируется оригинальной реализацией (по умолчанию 0).
	     @return [EN] Const reference to the pushed angular velocity vector.
	             [RU] Константная ссылка на вектор угловой скорости толчка.
	[RU] idPhysics_AF::GetPushedAngularVelocity: возвращает угловую часть
	     (SubVec3(1)) current.pushVelocity (радианы/с, см. SetPushed()). Константная
	     ссылка на внутреннее состояние; параметр id в оригинале игнорируется.
	====================
*/
const idVec3 &idPhysics_AF::GetPushedAngularVelocity( const int id ) const {
	return current.pushVelocity.SubVec3(1);
}

/*
================
idPhysics_AF::SetMaster

   the binding is orientated based on the constraints being used
================
*/
/*
	====================
	[EN] idPhysics_AF::SetMaster: binds the figure to a master entity (an entity
	     whose world transform it follows, e.g. a moving platform or carrier) or
	     unbinds it when master == NULL. The original banner notes that the
	     binding is oriented based on the constraints being used. The orientated
	     parameter is not used by the implementation (original code). When binding
	     with master != NULL: reads the master world pose via
	     self->GetMasterPosition(masterOrigin, masterAxis); on the first bind
	     (!masterBody) allocates a lightweight idAFBody masterBody and converts all
	     constraints attached to the world (GetBody2() == NULL) from world space to
	     master space by translating by -masterOrigin and rotating by
	     masterAxis^T (the inverse master rotation), then Activate(). After that
	     (also on later calls) masterBody's world origin/axis are set to the current
	     master pose; Evaluate() keeps refreshing them every frame. When unbinding
	     (master == NULL) and a masterBody exists: converts those world-attached
	     constraints back to world space (rotate by masterBody axis, then translate
	     by masterBody origin - inverse of the bind order), deletes masterBody,
	     sets it to NULL and calls Activate().
	     @param master [EN] Master entity to follow, or NULL to unbind.
	                   [RU] Сущность-мастер, за которой следовать, или NULL для отвязки.
	     @param orientated [EN] Unused parameter kept for the idPhysics interface
	                       (original code ignores it).
	                       [RU] Неиспользуемый параметр, оставленный для интерфейса
	                       idPhysics (оригинал его игнорирует).
	[RU] idPhysics_AF::SetMaster: привязывает фигуру к сущности-мастеру (сущности,
	     за мировым преобразованием которой она следует, например движущаяся платформа
	     или транспорт) или отвязывает её при master == NULL. Оригинальный баннер
	     отмечает, что привязка ориентируется по используемым ограничениям. Параметр
	     orientated в реализации не используется (код оригинала). При привязке
	     (master != NULL): читаем мировую позу мастера через
	     self->GetMasterPosition(masterOrigin, masterAxis); при первой привязке
	     (!masterBody) выделяем легковесное мастер-тело idAFBody masterBody и
	     переводим все привязанные к миру ограничения (GetBody2() == NULL) из мирового
	     пространства в пространство мастера: сдвиг на -masterOrigin и поворот на
	     masterAxis^T (обратный поворот мастера), затем Activate(). После этого (и при
	     последующих вызовах) мировые начало/оси masterBody устанавливаются в текущую
	     позу мастера; Evaluate() обновляет их каждый кадр. При отвязке (master ==
	     NULL), если masterBody есть: переводим эти привязанные к миру ограничения
	     обратно в мировое пространство (поворот на оси masterBody, затем сдвиг на
	     начало masterBody — обратный порядок к привязке), удаляем masterBody, ставим
	     NULL и вызываем Activate().
	====================
*/
void idPhysics_AF::SetMaster( idEntity *master, const bool orientated ) {
	// [EN] i: loop counter over constraints; masterOrigin/masterAxis: world pose of
	//      the master entity read from self->GetMasterPosition(); rotation: inverse
	//      master rotation used to convert world-attached constraints between spaces.
	// [RU] i: счётчик цикла по ограничениям; masterOrigin/masterAxis: мировая поза
	//      сущности-мастера из self->GetMasterPosition(); rotation: обратный поворот
	//      мастера для перевода мировых ограничений между пространствами.
	int i;
	idVec3 masterOrigin;
	idMat3 masterAxis;
	idRotation rotation;

	// [EN] Binding branch: master != NULL. Read the master's current world pose.
	// [RU] Ветка привязки: master != NULL. Читаем текущую мировую позу мастера.
	if ( master ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		if ( !masterBody ) {
			masterBody = new idAFBody();
		// [EN] Translate and rotate all constraints with body2 == NULL from world space
		//      to master space (first bind only: when masterBody does not exist yet).
		// [RU] Переводим все ограничения с body2 == NULL из мирового пространства в
		//      пространство мастера (только при первой привязке, пока нет masterBody).
			// translate and rotate all the constraints with body2 == NULL from world space to master space
		// [EN] rotation = inverse of the master orientation (transpose of its axis
		//      matrix converted to axis/angle form).
		// [RU] rotation = обратная ориентация мастера (транспонированная матрица осей,
		//      переведённая в форму ось/угол).
			rotation = masterAxis.Transpose().ToRotation();
			for ( i = 0; i < constraints.Num(); i++ ) {
				if ( constraints[i]->GetBody2() == NULL ) {
					constraints[i]->Translate( -masterOrigin );
					constraints[i]->Rotate( rotation );
				}
			}
			Activate();
		}
	// [EN] Store the master's current world pose in masterBody; Evaluate() refreshes
	//      it every frame (and activates the figure if the master moved while at rest).
	// [RU] Запоминаем текущую мировую позу мастера в masterBody; Evaluate() обновляет
	//      её каждый кадр (и будит фигуру, если мастер сдвинулся, пока она спала).
		masterBody->current->worldOrigin = masterOrigin;
		masterBody->current->worldAxis = masterAxis;
	}
	// [EN] Unbinding branch: master == NULL. Only if a masterBody exists.
	// [RU] Ветка отвязки: master == NULL. Только если masterBody существует.
	else {
		if ( masterBody ) {
		// [EN] Translate and rotate all constraints with body2 == NULL from master
		//      space back to world space.
		// [RU] Переводим все ограничения с body2 == NULL из пространства мастера
		//      обратно в мировое пространство.
			// translate and rotate all the constraints with body2 == NULL from master space to world space
		// [EN] rotation = master orientation as a rotation; applying Rotate() before
		//      Translate() exactly undoes the bind order (Translate(-origin), Rotate(inv)).
		// [RU] rotation = ориентация мастера как поворот; Rotate() до Translate() точно
		//      отменяет порядок привязки (Translate(-origin), Rotate(inv)).
			rotation = masterBody->current->worldAxis.ToRotation();
			for ( i = 0; i < constraints.Num(); i++ ) {
				if ( constraints[i]->GetBody2() == NULL ) {
					constraints[i]->Rotate( rotation );
					constraints[i]->Translate( masterBody->current->worldOrigin );
				}
			}
	// [EN] Free the temporary master body, clear the pointer and wake the figure.
	// [RU] Освобождаем временное мастер-тело, сбрасываем указатель и будим фигуру.
			delete masterBody;
			masterBody = NULL;
			Activate();
		}
	}
}


/*
	====================
	[EN] Network snapshot compression constants for velocities and forces. They
	     size the exponent/mantissa fields of idBitMsgDelta::WriteDeltaFloat /
	     ReadDeltaFloat used in WriteToSnapshot()/ReadFromSnapshot().
	     AF_VELOCITY_MAX = 16000: assumed maximum velocity magnitude used to derive
	     the exponent size; AF_VELOCITY_TOTAL_BITS = 16: total bits per compressed
	     velocity; AF_VELOCITY_EXPONENT_BITS = BitsForInteger(BitsForFloat(max)) + 1
	     (bits needed for the exponent plus one, as in the original formula);
	     AF_VELOCITY_MANTISSA_BITS = TOTAL - 1 - EXPONENT (the remaining bits after
     the sign bit and exponent). AF_FORCE_MAX = 1e20, AF_FORCE_TOTAL_BITS = 16,
	     AF_FORCE_EXPONENT_BITS and AF_FORCE_MANTISSA_BITS are computed the same way
	     for forces; however the externalForce snapshot code that used them is
	     commented out below, so these four constants are currently unused.
	[RU] Константы сжатия сетевых снапшотов для скоростей и сил. Они задают
	     размеры полей экспоненты/мантиссы в idBitMsgDelta::WriteDeltaFloat /
	     ReadDeltaFloat, используемых в WriteToSnapshot()/ReadFromSnapshot().
	     AF_VELOCITY_MAX = 16000: предполагаемый максимум скорости для вычисления
	     размера экспоненты; AF_VELOCITY_TOTAL_BITS = 16: всего бит на сжатую
	     скорость; AF_VELOCITY_EXPONENT_BITS = BitsForInteger(BitsForFloat(max)) + 1
	     (биты экспоненты плюс один, как в оригинальной формуле);
	     AF_VELOCITY_MANTISSA_BITS = TOTAL - 1 - EXPONENT (оставшиеся биты после
	     знакового бита и экспоненты). AF_FORCE_MAX = 1e20, AF_FORCE_TOTAL_BITS = 16,
	     AF_FORCE_EXPONENT_BITS и AF_FORCE_MANTISSA_BITS вычисляются так же для сил;
	     однако код снапшота externalForce, который их использовал, ниже
	     закомментирован, поэтому эти четыре константы сейчас не используются.
	====================
*/
const float	AF_VELOCITY_MAX				= 16000;
const int	AF_VELOCITY_TOTAL_BITS		= 16;
const int	AF_VELOCITY_EXPONENT_BITS	= idMath::BitsForInteger( idMath::BitsForFloat( AF_VELOCITY_MAX ) ) + 1;
const int	AF_VELOCITY_MANTISSA_BITS	= AF_VELOCITY_TOTAL_BITS - 1 - AF_VELOCITY_EXPONENT_BITS;
const float	AF_FORCE_MAX				= 1e20f;
const int	AF_FORCE_TOTAL_BITS			= 16;
const int	AF_FORCE_EXPONENT_BITS		= idMath::BitsForInteger( idMath::BitsForFloat( AF_FORCE_MAX ) ) + 1;
const int	AF_FORCE_MANTISSA_BITS		= AF_FORCE_TOTAL_BITS - 1 - AF_FORCE_EXPONENT_BITS;

/*
================
idPhysics_AF::WriteToSnapshot
================
*/
/*
	====================
	[EN] idPhysics_AF::WriteToSnapshot: writes a compact network snapshot of the
	     figure into a delta bit message (used to synchronise/replicate the
	     entity's physics state to clients). Layout: current.atRest (long),
	     noMoveTime, activateTime (floats), six delta-compressed components of
	     current.pushVelocity (base 0), then the number of bodies as one byte and,
	     for each body: worldOrigin (3 floats), orientation as a compact idCQuat
	     (x, y, z floats; w reconstructed by ToMat3), and six delta-compressed
	     spatialVelocity components. The externalForce block is commented out in
	     the original code. Original quirk: the body count is written with
	     WriteByte, so a figure with more than 255 bodies cannot be represented.
	     @param msg [EN] Delta bit message to write into.
	                [RU] Дельта-битовое сообщение, в которое идёт запись.
	[RU] idPhysics_AF::WriteToSnapshot: записывает компактный сетевой снапшот фигуры
	     в дельта-битовое сообщение (используется для синхронизации/репликации
	     физического состояния сущности клиентам). Формат: current.atRest (long),
	     noMoveTime, activateTime (float), шесть дельта-сжатых компонент
	     current.pushVelocity (база 0), затем число тел одним байтом и для каждого
	     тела: worldOrigin (3 float), ориентация в компактном idCQuat (x, y, z float;
	     w восстанавливается в ToMat3) и шесть дельта-сжатых компонент
	     spatialVelocity. Блок externalForce в оригинале закомментирован. Особенность
	     оригинала: число тел пишется через WriteByte, поэтому фигуру с более чем 255
	     телами представить нельзя.
	====================
*/
void idPhysics_AF::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// [EN] i: loop counter over bodies; quat: compressed quaternion (x, y, z) of the
	//      current body's world orientation.
	// [RU] i: счётчик цикла по телам; quat: сжатый кватернион (x, y, z) текущей
	//      мировой ориентации тела.
	int i;
	idCQuat quat;

	// [EN] Figure-level state: atRest as a full long, noMoveTime and activateTime as
	//      plain floats, and the six pushVelocity components as delta floats starting
	//      from base 0 with the AF_VELOCITY_* bit split.
	// [RU] Состояние фигуры: atRest полным long, noMoveTime и activateTime обычными
	//      float, и шесть компонент pushVelocity как дельта-float от базы 0 с
	//      разбиением битов AF_VELOCITY_*.
	msg.WriteLong( current.atRest );
	msg.WriteFloat( current.noMoveTime );
	msg.WriteFloat( current.activateTime );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[0], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[1], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[2], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[3], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[4], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[5], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );

	// [EN] Body count as a single byte, followed by the state of each body.
	// [RU] Число тел одним байтом, затем состояние каждого тела.
	msg.WriteByte( bodies.Num() );

	for ( i = 0; i < bodies.Num(); i++ ) {
		// [EN] state: pointer to the current physics state of bodies[i]
		//      (worldOrigin, worldAxis, spatialVelocity, externalForce).
		// [RU] state: указатель на текущее физическое состояние bodies[i]
		//      (worldOrigin, worldAxis, spatialVelocity, externalForce).
		AFBodyPState_t *state = bodies[i]->current;
		// [EN] Compress the world axis into a quaternion (only x, y, z are sent; w is
		//      reconstructed when reading).
		// [RU] Сжимаем мировые оси в кватернион (передаются только x, y, z; w
		//      восстанавливается при чтении).
		quat = state->worldAxis.ToCQuat();

		// [EN] Body pose: origin (3 floats) and compact quaternion (3 floats), then the
		//      six spatialVelocity components as delta-compressed floats.
		// [RU] Поза тела: начало (3 float) и компактный кватернион (3 float), затем
		//      шесть компонент spatialVelocity как дельта-сжатые float.
		msg.WriteFloat( state->worldOrigin[0] );
		msg.WriteFloat( state->worldOrigin[1] );
		msg.WriteFloat( state->worldOrigin[2] );
		msg.WriteFloat( quat.x );
		msg.WriteFloat( quat.y );
		msg.WriteFloat( quat.z );
		msg.WriteDeltaFloat( 0.0f, state->spatialVelocity[0], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->spatialVelocity[1], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->spatialVelocity[2], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->spatialVelocity[3], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->spatialVelocity[4], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->spatialVelocity[5], AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		// [EN] Original code has the externalForce serialization commented out here
		//      (it would use the AF_FORCE_EXPONENT_BITS / AF_FORCE_MANTISSA_BITS constants).
		// [RU] В оригинале здесь закомментирована сериализация externalForce (она
		//      использовала бы константы AF_FORCE_EXPONENT_BITS / AF_FORCE_MANTISSA_BITS).
/*		msg.WriteDeltaFloat( 0.0f, state->externalForce[0], AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->externalForce[1], AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->externalForce[2], AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->externalForce[3], AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->externalForce[4], AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		msg.WriteDeltaFloat( 0.0f, state->externalForce[5], AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
*/
	}
}

/*
================
idPhysics_AF::ReadFromSnapshot
================
*/
/*
	====================
	[EN] idPhysics_AF::ReadFromSnapshot: reads the network snapshot written by
	     WriteToSnapshot() back into current state and every body's current state
	     (atRest, noMoveTime, activateTime, pushVelocity, body poses, spatial
	     velocities), converts each received quaternion back into a world axis
	     matrix and finally calls UpdateClipModels() so collision models are
	     relinked at the received poses. The body count is checked with assert(num
	     == bodies.Num()), so the figure structure must match on both ends. The
	     externalForce reads are commented out in the original code, as in
	     WriteToSnapshot().
	     @param msg [EN] Delta bit message to read from.
	                [RU] Дельта-битовое сообщение, из которого идёт чтение.
	[RU] idPhysics_AF::ReadFromSnapshot: читает сетевой снапшот, записанный
	     WriteToSnapshot(), обратно в состояние current и в текущее состояние каждого
	     тела (atRest, noMoveTime, activateTime, pushVelocity, позы тел, скорости
	     spatialVelocity), переводит каждый принятый кватернион обратно в матрицу
	     мировых осей и в конце вызывает UpdateClipModels(), чтобы коллизионные модели
	     привязались заново в принятых позах. Число тел сверяется через assert(num ==
	     bodies.Num()), то есть структура фигуры на обоих концах должна совпадать.
	     Чтение externalForce закомментировано в оригинале, как и в WriteToSnapshot().
	====================
*/
void idPhysics_AF::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	// [EN] i: loop counter over bodies; num: body count read from the snapshot
	//      (asserted against bodies.Num()); quat: temporary compressed quaternion.
	// [RU] i: счётчик цикла по телам; num: число тел, прочитанное из снапшота
	//      (сверяется с bodies.Num() через assert); quat: временный сжатый кватернион.
	int i, num;
	idCQuat quat;

	// [EN] Read figure-level state back from the message (same order as writing).
	// [RU] Читаем состояние фигуры обратно из сообщения (в том же порядке, что при записи).
	current.atRest = msg.ReadLong();
	current.noMoveTime = msg.ReadFloat();
	current.activateTime = msg.ReadFloat();
	current.pushVelocity[0] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[1] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[2] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[3] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[4] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[5] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );

	// [EN] Read the body count and verify it matches the figure's actual bodies.
	// [RU] Читаем число тел и проверяем, что оно совпадает с реальным числом тел фигуры.
	num = msg.ReadByte();
	assert( num == bodies.Num() );

	for ( i = 0; i < bodies.Num(); i++ ) {
		// [EN] state: pointer to the current physics state of bodies[i] being filled.
		// [RU] state: указатель на заполняемое текущее физическое состояние bodies[i].
		AFBodyPState_t *state = bodies[i]->current;

		// [EN] Read origin (3 floats), quaternion x/y/z (3 floats) and six
		//      delta-compressed spatialVelocity components (base 0).
		// [RU] Читаем начало (3 float), x/y/z кватерниона (3 float) и шесть
		//      дельта-сжатых компонент spatialVelocity (база 0).
		state->worldOrigin[0] = msg.ReadFloat();
		state->worldOrigin[1] = msg.ReadFloat();
		state->worldOrigin[2] = msg.ReadFloat();
		quat.x = msg.ReadFloat();
		quat.y = msg.ReadFloat();
		quat.z = msg.ReadFloat();
		state->spatialVelocity[0] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		state->spatialVelocity[1] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		state->spatialVelocity[2] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		state->spatialVelocity[3] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		state->spatialVelocity[4] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		state->spatialVelocity[5] = msg.ReadDeltaFloat( 0.0f, AF_VELOCITY_EXPONENT_BITS, AF_VELOCITY_MANTISSA_BITS );
		// [EN] Original code has the externalForce reads commented out here, matching
		//      the commented-out block in WriteToSnapshot().
		// [RU] В оригинале здесь закомментировано чтение externalForce — симметрично
		//      закомментированному блоку в WriteToSnapshot().
/*		state->externalForce[0] = msg.ReadDeltaFloat( 0.0f, AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		state->externalForce[1] = msg.ReadDeltaFloat( 0.0f, AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		state->externalForce[2] = msg.ReadDeltaFloat( 0.0f, AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		state->externalForce[3] = msg.ReadDeltaFloat( 0.0f, AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		state->externalForce[4] = msg.ReadDeltaFloat( 0.0f, AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
		state->externalForce[5] = msg.ReadDeltaFloat( 0.0f, AF_FORCE_EXPONENT_BITS, AF_FORCE_MANTISSA_BITS );
*/
		// [EN] Rebuild the full 3x3 world axis matrix from the 3-component quaternion.
		// [RU] Восстанавливаем полную матрицу осей 3x3 из 3-компонентного кватерниона.
		state->worldAxis = quat.ToMat3();
	}

	// [EN] Re-link every body's clip model (and its debug/query state) at the poses
	//      just read from the snapshot.
	// [RU] Перепривязываем клип-модель каждого тела (и её состояние для запросов) к
	//      позам, только что прочитанным из снапшота.

	UpdateClipModels();
}
