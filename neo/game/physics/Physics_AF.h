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
[EN] Include guard: prevents this header from being included more than once in the same translation unit.
[RU] Защита от повторного включения: не даёт подключить этот заголовок более одного раза в одной единице
     трансляции.
*/
#ifndef __PHYSICS_AF_H__
#define __PHYSICS_AF_H__

/*
===================================================================================

	Articulated Figure physics

	Employs a constraint force based dynamic simulation using a lagrangian
	multiplier method to solve for the constraint forces.

===================================================================================
*/

/*
[EN] Translation of the original module note above: articulated-figure (AF) physics uses a constraint-force
     based dynamic simulation and solves for the constraint forces with a Lagrangian multiplier method.
[RU] Перевод исходного примечания модуля выше: физика сочленённых фигур (AF, articulated figure) использует
     динамическую симуляцию на основе сил ограничений и находит силы ограничений методом множителей Лагранжа.
*/
/*
[EN] File overview: declares the articulated-figure physics subsystem (AF physics).
  An articulated figure is a collection of rigid bodies (idAFBody), for example a ragdoll corpse, a chained lamp
  or a vehicle chassis with wheels. The bodies are tied together by constraints/joints (idAFConstraint and its
  subclasses) that limit how they may move relative to each other or relative to the world.
  Every physics frame idPhysics_AF (the physics object owned by an entity such as idAFEntity_Base) assembles the
  constraint equations, solves them as a Linear Complementarity Problem (LCP) with Lagrange multipliers, and
  advances the bodies. Continuous motion between frames is described by differential equations (ODE, ordinary
  differential equations); Doom 3 integrates them with a simplified impulse/force based scheme rather than a
  general ODE library.
  How modders meet this file: .af declaration files (parsed elsewhere in the game code) describe named bodies
  (usually called bones or joints when they correspond to skeleton parts) and constraints; entity
  spawnargs/cvars such as af_showBodies, af_showConstraints and af_useLinearTime tune debugging, friction and
  the solver at runtime. In short: a body is one rigid piece, a constraint/joint is a rule joining two bodies, a
  tree is a solver grouping of bodies, and idPhysics_AF is the whole simulated figure.
[RU] Обзор файла: объявляет подсистему физики сочленённых фигур (AF, articulated figure).
  Сочленённая фигура — это набор твёрдых тел (idAFBody), например тряпичная кукла-труп (ragdoll), цепь, лампа на
  цепи или кузов машины с колёсами. Тела связаны ограничениями/шарнирами (idAFConstraint и его наследники),
  которые ограничивают их взаимное движение или движение относительно мира.
  Каждый физический кадр idPhysics_AF (физический объект сущности вроде idAFEntity_Base) собирает уравнения
  ограничений, решает их как задачу линейной дополнительности (LCP) через множители Лагранжа и продвигает тела
  вперёд. Непрерывное движение между кадрами описывается дифференциальными уравнениями (ODE, ordinary
  differential equations); в Doom 3 они интегрируются упрощённой схемой на силах/импульсах, а не универсальной
  ODE-библиотекой.
  Как с этим сталкиваются моддеры: в .af-файлах (разбираются в другом месте кода игры) описаны именованные тела
  (их часто называют «костями» или «суставами», если они привязаны к скелету) и ограничения; спавн-аргументы
  сущностей и cvar-ы вроде af_showBodies, af_showConstraints и af_useLinearTime настраивают отладку, трение и
  решатель в рантайме. Коротко: тело — один твёрдый кусок, ограничение/шарнир — правило связи двух тел, дерево —
  группировка тел для решателя, idPhysics_AF — вся моделируемая фигура.
*/
/*
[EN] Forward declarations of every type defined later in this file. The idAFConstraint_* names are the concrete
     constraint (joint/limit/contact) classes: Fixed (welds two bodies), BallAndSocketJoint, UniversalJoint,
     CylindricalJoint (declared but not implemented in the original), Hinge, Slider, Line, Plane, Spring,
     Contact, ConeLimit, PyramidLimit and Suspension, plus helper friction/limit constraints
     (BallAndSocketJointFriction, UniversalJointFriction, HingeFriction, HingeSteering, ContactFriction).
     idAFBody is a single rigid body, idAFTree is a solver tree holding a body hierarchy, and idPhysics_AF is
     the physics object that owns and simulates all bodies and constraints.
[RU] Предварительные объявления всех типов, определённых ниже в этом файле. Имена idAFConstraint_* — конкретные
     классы ограничений (шарниров/лимитов/контактов): Fixed (жёстко сваривает тела), BallAndSocketJoint,
     UniversalJoint, CylindricalJoint (объявлен, но в оригинале не реализован), Hinge, Slider, Line, Plane,
     Spring, Contact, ConeLimit, PyramidLimit и Suspension, а также вспомогательные ограничения трения/лимитов
     (BallAndSocketJointFriction, UniversalJointFriction, HingeFriction, HingeSteering, ContactFriction).
     idAFBody — одно твёрдое тело, idAFTree — дерево решателя для иерархии тел, idPhysics_AF — физический
     объект, владеющий всеми телами и ограничениями и моделирующий их.
*/
class idAFConstraint;
class idAFConstraint_Fixed;
class idAFConstraint_BallAndSocketJoint;
class idAFConstraint_BallAndSocketJointFriction;
class idAFConstraint_UniversalJoint;
class idAFConstraint_UniversalJointFriction;
class idAFConstraint_CylindricalJoint;
class idAFConstraint_Hinge;
class idAFConstraint_HingeFriction;
class idAFConstraint_HingeSteering;
class idAFConstraint_Slider;
class idAFConstraint_Line;
class idAFConstraint_Plane;
class idAFConstraint_Spring;
class idAFConstraint_Contact;
class idAFConstraint_ContactFriction;
class idAFConstraint_ConeLimit;
class idAFConstraint_PyramidLimit;
class idAFConstraint_Suspension;
class idAFBody;
class idAFTree;
class idPhysics_AF;

/*
[EN] constraintType_t: runtime tag that identifies the concrete constraint class stored in idAFConstraint::type.
     It is written to save games so a restored constraint can be checked against the expected class, and it lets
     generic debugging and serialization code tell joints, limits, contacts and friction helpers apart.
[RU] constraintType_t: runtime-метка, определяющая конкретный класс ограничения; хранится в
     idAFConstraint::type. Записывается в сохранения, чтобы при загрузке проверить класс ограничения, и
     позволяет общему коду отладки/сериализации различать шарниры, лимиты, контакты и вспомогательные
     ограничения трения.
*/
typedef enum {
	/*
	[EN] Placeholder value written by the base idAFConstraint constructor when no concrete type has been set yet.
	[RU] Заглушка, которую ставит конструктор базового idAFConstraint, пока конкретный тип не задан.
	*/
	CONSTRAINT_INVALID,
	/*
	[EN] Rigid (welded) joint with 0 degrees of freedom: idAFConstraint_Fixed, 6 constraint rows.
	[RU] Жёсткий (сварной) шарнир с 0 степеней свободы: idAFConstraint_Fixed, 6 строк ограничений.
	*/
	CONSTRAINT_FIXED,
	/*
	[EN] Ball-and-socket (spherical) joint allowing 3 rotational degrees of freedom:
	     idAFConstraint_BallAndSocketJoint, 3 rows.
	[RU] Шарнир «шар в гнезде» (сферический), допускает 3 вращательные степени свободы:
	     idAFConstraint_BallAndSocketJoint, 3 строки.
	*/
	CONSTRAINT_BALLANDSOCKETJOINT,
	/*
	[EN] Universal (Cardan/Hooke) joint allowing 2 rotational degrees of freedom: idAFConstraint_UniversalJoint, 4
	     rows.
	[RU] Универсальный шарнир (Кардана/Гука), допускает 2 вращательные степени свободы:
	     idAFConstraint_UniversalJoint, 4 строки.
	*/
	CONSTRAINT_UNIVERSALJOINT,
	/*
	[EN] Hinge (revolute/pin) joint allowing 1 rotational degree of freedom: idAFConstraint_Hinge, 5 rows.
	[RU] Шарнир-петля (вращательный), допускает 1 вращательную степень свободы: idAFConstraint_Hinge, 5 строк.
	*/
	CONSTRAINT_HINGE,
	/*
	[EN] Temporary frame constraint that drives a hinge towards a desired steer angle:
	     idAFConstraint_HingeSteering, 1 row.
	[RU] Временное ограничение кадра, ведущее шарнир к заданному углу поворота: idAFConstraint_HingeSteering, 1
	     строка.
	*/
	CONSTRAINT_HINGESTEERING,
	/*
	[EN] Slider (prismatic) joint allowing translation along one axis with fixed orientation:
	     idAFConstraint_Slider, 5 rows.
	[RU] Ползунковый (призматический) шарнир: поступательное движение вдоль одной оси при фиксированной ориентации,
	     idAFConstraint_Slider, 5 строк.
	*/
	CONSTRAINT_SLIDER,
	/*
	[EN] Cylindrical joint (translation along and rotation about one axis, 2 degrees of freedom). The class exists
	     but its constructor is an assert(0) stub in the original code.
	[RU] Цилиндрический шарнир (сдвиг вдоль оси и вращение вокруг неё, 2 степени свободы). Класс объявлен, но его
	     конструктор в оригинале — заглушка с assert(0).
	*/
	CONSTRAINT_CYLINDRICALJOINT,
	/*
	[EN] Line limit keeping a point of body1 on a line relative to body2 without restricting orientation (4 degrees
	     of freedom): idAFConstraint_Line, 2 rows. The original constructor is also assert(0).
	[RU] Ограничение-линия: удерживает точку body1 на прямой относительно body2, не ограничивая ориентацию (4
	     степени свободы): idAFConstraint_Line, 2 строки. Конструктор в оригинале тоже assert(0).
	*/
	CONSTRAINT_LINE,
	/*
	[EN] Plane limit keeping a point of body1 in a plane relative to body2 without restricting orientation (5
	     degrees of freedom): idAFConstraint_Plane, 1 row.
	[RU] Ограничение-плоскость: удерживает точку body1 в плоскости относительно body2, не ограничивая ориентацию (5
	     степеней свободы): idAFConstraint_Plane, 1 строка.
	*/
	CONSTRAINT_PLANE,
	/*
	[EN] Spring constraint pulling body1 towards a rest length relative to body2 and clamping min/max length:
	     idAFConstraint_Spring.
	[RU] Пружина: тянет body1 к длине покоя относительно body2 и ограничивает минимальную/максимальную длину:
	     idAFConstraint_Spring.
	*/
	CONSTRAINT_SPRING,
	/*
	[EN] One-point non-penetration contact constraint, rebuilt every frame: idAFConstraint_Contact, 1 row, always a
	     frame constraint.
	[RU] Одноконтактное ограничение непроникновения, пересоздаётся каждый кадр: idAFConstraint_Contact, 1 строка,
	     всегда frame-ограничение.
	*/
	CONSTRAINT_CONTACT,
	/*
	[EN] Friction constraint type shared by the joint friction helpers and idAFConstraint_ContactFriction; they are
	     frame constraints that add bounded friction rows.
	[RU] Тип ограничения трения, общий для помощников трения шарниров и idAFConstraint_ContactFriction; это
	     frame-ограничения, добавляющие строки трения с границами.
	*/
	CONSTRAINT_FRICTION,
	/*
	[EN] Cone-shaped angular limit: idAFConstraint_ConeLimit, 1 row, added as a frame constraint.
	[RU] Угловой лимит в виде конуса: idAFConstraint_ConeLimit, 1 строка, добавляется как frame-ограничение.
	*/
	CONSTRAINT_CONELIMIT,
	/*
	[EN] Pyramid-shaped angular limit: idAFConstraint_PyramidLimit, added as a frame constraint.
	[RU] Угловой лимит в виде пирамиды: idAFConstraint_PyramidLimit, добавляется как frame-ограничение.
	*/
	CONSTRAINT_PYRAMIDLIMIT,
	/*
	[EN] Vehicle wheel suspension (ray cast, spring, friction and optional motor): idAFConstraint_Suspension, up to
	     3 rows, frame constraint.
	[RU] Подвеска колеса транспортного средства (луч, пружина, трение и опциональный мотор):
	     idAFConstraint_Suspension, до 3 строк, frame-ограничение.
	*/
	CONSTRAINT_SUSPENSION
} constraintType_t;


//===============================================================
//
//	idAFConstraint
//
//===============================================================

// base class for all constraints
/*
[EN] idAFConstraint: abstract base class for every constraint in an articulated figure. A constraint couples up
     to two rigid bodies: body1 is always required, body2 may be NULL meaning the constraint ties body1 to the
     world (or to the physics master body when the figure is bound to a moving entity). Each frame the owning
     idPhysics_AF calls Evaluate() on every constraint to build the linear constraint equations (Jacobian blocks
     J1/J2, right-hand side c1/c2, lower/upper bounds lo/hi), then groups them into primary constraints
     (bilateral joints solved in a tree) and auxiliary constraints (limits, contacts, friction, solved by the
     LCP solver). Derived classes store the joint geometry in body-local coordinates and own optional helper
     constraints such as cone limits and friction rows.
[RU] idAFConstraint: абстрактный базовый класс всех ограничений сочленённой фигуры. Ограничение связывает до
     двух твёрдых тел: body1 обязательно, body2 может быть NULL — тогда тело привязано к миру (или к мастер-телу
     физики, если фигура привязана к движущейся сущности). Каждый кадр владеющий idPhysics_AF вызывает
     Evaluate() у каждого ограничения, строит линейные уравнения (блоки якобиана J1/J2, правую часть c1/c2,
     границы lo/hi), а затем делит их на основные (primary — двусторонние шарниры, решаются в дереве) и
     вспомогательные (auxiliary — лимиты, контакты, трение, решаются LCP-решателем). Наследники хранят геометрию
     шарнира в локальных координатах тел и владеют вспомогательными ограничениями (конусные лимиты, строки
     трения).
*/
class idAFConstraint {

	/*
	[EN] Friend declarations: idPhysics_AF owns constraints, fills their matrices and calls protected
	     Evaluate()/ApplyFriction(); idAFTree reads the constraint matrices J, invI, lm and flags during the tree
	     solve.
	[RU] Объявления друзей: idPhysics_AF владеет ограничениями, заполняет их матрицы и вызывает защищённые
	     Evaluate()/ApplyFriction(); idAFTree читает матрицы ограничений J, invI, lm и флаги во время решения
	     дерева.
	*/
	friend class idPhysics_AF;
	friend class idAFTree;

public:
	/*
	[EN] Constructor: sets type to CONSTRAINT_INVALID, name to noname, clears body/physics pointers, initializes
	     the LCP bound vectors to -infinity/+infinity with the default LCP epsilon and resets all flags and box
	     indices.
	[RU] Конструктор: ставит type = CONSTRAINT_INVALID, name = noname, обнуляет указатели на тела и физику,
	     инициализирует векторы границ LCP значениями -бесконечность/+бесконечность с эпсилоном LCP и сбрасывает
	     флаги и индексы box.
	*/
							idAFConstraint( void );
	/*
	[EN] Virtual destructor: empty in the base class; derived classes delete the limit and friction helper
	     constraints they own.
	[RU] Виртуальный деструктор: в базовом классе пуст; наследники удаляют принадлежащие им вспомогательные
	     ограничения лимитов и трения.
	*/
	virtual					~idAFConstraint( void );
	/*
	[EN] GetType: returns the runtime constraint kind tag.
	[RU] GetType: возвращает runtime-метку типа ограничения.

	@return [EN] Constraint kind stored in type (constraintType_t).
	@return [RU] Тип ограничения, хранящийся в type (constraintType_t).
	*/
	constraintType_t		GetType( void ) const { return type; }
	/*
	[EN] GetName: returns the constraint name used for lookups from script/AF declarations and for debug output.
	[RU] GetName: возвращает имя ограничения для поиска из скриптов/AF-описаний и отладочного вывода.

	@return [EN] Reference to the constraint name string.
	@return [RU] Ссылка на строку имени ограничения.
	*/
	const idStr &			GetName( void ) const { return name; }
	/*
	[EN] GetBody1: returns the first constrained body (never NULL for a valid constraint).
	[RU] GetBody1: возвращает первое связанное тело (для корректного ограничения не NULL).

	@return [EN] Pointer to body1.
	@return [RU] Указатель на body1.
	*/
	idAFBody *				GetBody1( void ) const { return body1; }
	/*
	[EN] GetBody2: returns the second constrained body, or NULL when the constraint is anchored to the
	     world/master.
	[RU] GetBody2: возвращает второе связанное тело или NULL, если ограничение привязано к миру/мастер-телу.

	@return [EN] Pointer to body2 or NULL.
	@return [RU] Указатель на body2 или NULL.
	*/
	idAFBody *				GetBody2( void ) const { return body2; }
	/*
	[EN] SetPhysics: tells the constraint which articulated-figure physics object owns it, so it can later register
	     temporary frame constraints and query the master body.
	[RU] SetPhysics: сообщает ограничению, какой физический объект idPhysics_AF им владеет, чтобы оно могло
	     регистрировать временные frame-ограничения и спрашивать мастер-тело.

	@param p [EN] Owning articulated-figure physics object.
	@param p [RU] Владеющий физический объект сочленённой фигуры.
	*/
	void					SetPhysics( idPhysics_AF *p ) { physics = p; }
	/*
	[EN] GetMultiplier: returns the Lagrange multiplier vector computed by the last LCP solve; each element is the
	     signed magnitude of the constraint force for one constraint row.
	[RU] GetMultiplier: возвращает вектор множителей Лагранжа, найденный последним LCP-решением; каждый элемент —
	     знаковая величина силы ограничения для одной строки.

	@return [EN] Reference to the multiplier vector lm (not a const method in the original).
	@return [RU] Ссылка на вектор множителей lm (в оригинале метод не const).
	*/
	const idVecX &			GetMultiplier( void );
	/*
	[EN] SetBody1: virtual setter for the first body; if the pointer changes and the constraint is already owned,
	     it marks the owning physics as changed so the solver trees are rebuilt.
	[RU] SetBody1: виртуальный сеттер первого тела; если указатель изменился и ограничение уже принадлежит физике,
	     помечает физику изменённой, чтобы перестроились деревья решателя.

	@param body [EN] New first body.
	@param body [RU] Новое первое тело.
	*/
	virtual void			SetBody1( idAFBody *body );
	/*
	[EN] SetBody2: virtual setter for the second body (NULL means world/master); marks the owning physics changed
	     when the pointer differs.
	[RU] SetBody2: виртуальный сеттер второго тела (NULL — мир/мастер-тело); при смене указателя помечает физику
	     изменённой.

	@param body [EN] New second body or NULL.
	@param body [RU] Новое второе тело или NULL.
	*/
	virtual void			SetBody2( idAFBody *body );
	/*
	[EN] DebugDraw: virtual debugging hook that draws the constraint geometry (anchor, axes, limits) through
	     gameRenderWorld when the af_showConstraints cvar is enabled.
	[RU] DebugDraw: виртуальная отладочная функция, рисующая геометрию ограничения (якорь, оси, лимиты) через
	     gameRenderWorld при включённом cvar af_showConstraints.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] GetForce: virtual helper that computes the 6-component spatial force (linear force in 0..2, torque in
	     3..5) the constraint currently exerts on the given body from its stored Jacobian and multipliers.
	[RU] GetForce: виртуальная функция, вычисляющая 6-компонентную пространственную силу (линейная сила в 0..2,
	     момент в 3..5), которую ограничение сейчас прикладывает к телу, по его якобиану и множителям.

	@param body [EN] Body for which the force is requested (body1 or body2).
	@param body [RU] Тело, для которого запрашивается сила (body1 или body2).
	@param force [EN] Output spatial force vector.
	@param force [RU] Выходной вектор пространственной силы.
	*/
	virtual void			GetForce( idAFBody *body, idVec6 &force );
	/*
	[EN] Translate: virtual hook called when the whole figure is moved; derived classes shift world-anchored parts
	     (body2 == NULL) by the translation. The base asserts.
	[RU] Translate: виртуальная функция, вызываемая при сдвиге всей фигуры; наследники сдвигают привязанные к миру
	     части (body2 == NULL). Базовая версия падает по assert.

	@param translation [EN] World-space translation vector in Doom units.
	@param translation [RU] Вектор переноса в мировых координатах в юнитах Doom.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: virtual hook called when the whole figure is rotated; derived classes rotate world-anchored parts.
	     The base asserts.
	[RU] Rotate: виртуальная функция, вызываемая при повороте всей фигуры; наследники поворачивают привязанные к
	     миру части. Базовая версия падает по assert.

	@param rotation [EN] World-space rotation around its origin.
	@param rotation [RU] Поворот в мировых координатах вокруг своего начала.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] GetCenter: virtual method returning a representative world-space point (usually the constraint anchor)
	     used for debug text labels and highlighting; base returns zero.
	[RU] GetCenter: виртуальный метод, возвращающий характерную точку в мировых координатах (обычно якорь
	     ограничения) для отладочных подписей и подсветки; базовый вариант возвращает ноль.

	@param center [EN] Output world-space center point.
	@param center [RU] Выходная точка центра в мировых координатах.
	*/
	virtual void			GetCenter( idVec3 &center );
	/*
	[EN] Save: serializes the constraint for a saved game. The base writes only the type tag; derived classes call
	     it first and then write their own parameters.
	[RU] Save: сериализует ограничение для сохранения игры. База пишет только тег типа; наследники вызывают её
	     первой и затем пишут свои параметры.

	@param saveFile [EN] Save-game writer provided by the engine.
	@param saveFile [RU] Объект записи сохранения, предоставленный движком.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads the saved constraint back. The base reads the type tag and asserts that it matches the
	     actual C++ class of the object.
	[RU] Restore: читает сохранённое ограничение обратно. База читает тег типа и проверяет assert-ом, что он
	     совпадает с реальным C++-классом объекта.

	@param saveFile [EN] Save-game reader provided by the engine.
	@param saveFile [RU] Объект чтения сохранения, предоставленный движком.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] type: concrete constraint kind tag (set by each derived constructor, compared during Restore).
	[RU] type: тег конкретного типа ограничения (ставится конструктором наследника, сверяется при Restore).
	*/
	constraintType_t		type;						// constraint type
	/*
	[EN] name: unique name of the constraint within its articulated figure (default noname), used by
	     GetConstraint(name) and debug drawing.
	[RU] name: уникальное имя ограничения внутри сочленённой фигуры (по умолчанию noname), используется в
	     GetConstraint(name) и отладке.
	*/
	idStr					name;						// name of constraint
	/*
	[EN] body1: first constrained rigid body; always non-NULL for a valid constraint.
	[RU] body1: первое связанное твёрдое тело; для корректного ограничения всегда не NULL.
	*/
	idAFBody *				body1;						// first constrained body
	/*
	[EN] body2: second constrained body; NULL means the constraint is attached to the world (or the physics master
	     body when one is set).
	[RU] body2: второе связанное тело; NULL означает привязку к миру (или к мастер-телу физики, если оно задано).
	*/
	idAFBody *				body2;						// second constrained body, NULL for world
	/*
	[EN] physics: owning articulated-figure physics object, used to add frame constraints and read global
	     scales/master body; may be NULL until added.
	[RU] physics: владеющий физический объект сочленённой фигуры; нужен для добавления frame-ограничений и чтения
	     глобальных масштабов/мастер-тела; может быть NULL до добавления.
	*/
	idPhysics_AF *			physics;					// for adding additional constraints like limits

							// simulation variables set by Evaluate
	/*
	[EN] J1, J2: Jacobian blocks with the left-hand side of the constraint equations for body1 and body2. Rows are
	     constraint rows, 6 columns are the body spatial velocity components (linear xyz, angular xyz), set by
	     Evaluate() or Add().
	[RU] J1, J2: блоки якобиана — левая часть уравнений ограничений для body1 и body2. Строки — уравнения
	     ограничений, 6 столбцов — компоненты пространственной скорости тела (линейные xyz, угловые xyz);
	     заполняются Evaluate() или Add().
	*/
	idMatX					J1, J2;						// matrix with left hand side of constraint equations
	/*
	[EN] c1, c2: right-hand side/bias terms of the constraint equations for body1 and body2 (velocity-level error
	     correction computed from position error).
	[RU] c1, c2: правая часть/смещение уравнений ограничений для body1 и body2 (коррекция ошибки на уровне
	     скоростей, вычисляется из позиционной ошибки).
	*/
	idVecX					c1, c2;						// right hand side of constraint equations
	/*
	[EN] lo, hi, e: per-row lower bound, upper bound and LCP epsilon. Bounds define the inequality range for
	     auxiliary LCP rows (for example friction limits or cone limits); e is the small regularization epsilon
	     added to the LCP diagonal.
	[RU] lo, hi, e: нижняя граница, верхняя граница и эпсилон LCP для каждой строки. Границы задают диапазон
	     неравенств для вспомогательных строк LCP (например, пределы трения или конуса); e — малый регуляризующий
	     эпсилон на диагонали LCP.
	*/
	idVecX					lo, hi, e;					// low and high bounds and lcp epsilon
	/*
	[EN] boxConstraint: for bounded auxiliary rows (friction/motor) points to the constraint whose row scales those
	     bounds, e.g. a friction row is clamped by friction coefficient times the normal contact force stored in
	     the contact constraint.
	[RU] boxConstraint: для ограниченных вспомогательных строк (трение/мотор) указывает на ограничение, строка
	     которого масштабирует границы: например, строка трения ограничивается коэффициентом трения, умноженным на
	     нормальную силу контакта.
	*/
	idAFConstraint *		boxConstraint;				// constraint the boxIndex refers to
	/*
	[EN] boxIndex[6]: for each row of this constraint (-1 if unused) the row index inside boxConstraint whose
	     multiplier scales the bounds. Filled during Add()/Setup().
	[RU] boxIndex[6]: для каждой строки ограничения (-1 если не используется) — индекс строки в boxConstraint,
	     множитель которой масштабирует границы. Заполняется в Add()/Setup().
	*/
	int						boxIndex[6];				// indexes for special box constrained variables

							// simulation variables used during calculations
	/*
	[EN] invI: inverse of the effective constraint-space inertia matrix computed by idAFTree::Factor() during the
	     primary-constraint solve.
	[RU] invI: обратная матрица эффективной инерции в пространстве ограничений, вычисляется idAFTree::Factor() при
	     решении первичных ограничений.
	*/
	idMatX					invI;						// transformed inertia
	/*
	[EN] J: transformed constraint matrix (invI times the original J) produced by the tree factorization and used
	     to propagate impulses to children.
	[RU] J: преобразованная матрица ограничений (invI, умноженная на исходный J), получается при факторизации
	     дерева и используется для передачи импульсов детям.
	*/
	idMatX					J;							// transformed constraint matrix
	/*
	[EN] s: temporary solution/work vector holding the right-hand side then the solved constraint impulse during
	     tree and LCP calculations.
	[RU] s: временный рабочий вектор решения: сначала правая часть, затем найденный импульс ограничения при
	     расчётах дерева и LCP.
	*/
	idVecX					s;							// temp solution
	/*
	[EN] lm: Lagrange multipliers of this constraint from the latest solve; each value is the force/impulse
	     magnitude of a constraint row and is returned by GetMultiplier().
	[RU] lm: множители Лагранжа этого ограничения после последнего решения; каждое значение — величина
	     силы/импульса строки ограничения, возвращается GetMultiplier().
	*/
	idVecX					lm;							// lagrange multipliers
	/*
	[EN] firstIndex: index of this constraint's first row inside the global auxiliary LCP matrix; used when other
	     constraints reference its rows through boxIndex.
	[RU] firstIndex: индекс первой строки ограничения в глобальной матрице вспомогательного LCP; используется,
	     когда другие ограничения ссылаются на его строки через boxIndex.
	*/
	int						firstIndex;					// index of the first constraint row in the lcp matrix

	struct constraintFlags_s {
		/*
		[EN] allowPrimary flag: true if this constraint may become a primary (tree-solved) constraint when it is
		     bilateral and does not close a loop.
		[RU] Флаг allowPrimary: истина, если ограничение может стать первичным (решаемым в дереве), когда оно
		     двустороннее и не замыкает цикл.
		*/
		bool				allowPrimary		: 1;	// true if the constraint can be used as a primary constraint
		/*
		[EN] frameConstraint flag: true if this constraint only lives for one simulation frame and is appended to the
		     auxiliary list each frame (contacts, limits, friction, steering, suspension).
		[RU] Флаг frameConstraint: истина, если ограничение живёт только один кадр симуляции и каждый кадр добавляется
		     в список вспомогательных (контакты, лимиты, трение, рулевое управление, подвеска).
		*/
		bool				frameConstraint		: 1;	// true if this constraint is added to the frame constraints
		/*
		[EN] noCollision flag: true if body1 and body2 joined by this constraint must not collide with each other
		     (avoids self-collision jitter at joints).
		[RU] Флаг noCollision: истина, если тела body1 и body2, связанные этим ограничением, не должны сталкиваться
		     друг с другом (убирает дрожание самоколлизии в шарнирах).
		*/
		bool				noCollision			: 1;	// true if body1 and body2 never collide with each other
		/*
		[EN] isPrimary flag: set by BuildTrees() to true if this constraint was placed in the primaryConstraints tree
		     list, false if it is solved as auxiliary.
		[RU] Флаг isPrimary: выставляется BuildTrees() в истину, если ограничение попало в первичное дерево
		     primaryConstraints, и в ложь, если решается как вспомогательное.
		*/
		bool				isPrimary			: 1;	// true if this is a primary constraint
		/*
		[EN] isZero flag: optimization hint used during tree solves meaning the working vector s is currently all
		     zeros and can be skipped.
		[RU] Флаг isZero: подсказка оптимизации для решения дерева — рабочий вектор s сейчас полностью нулевой и его
		     можно пропустить.
		*/
		bool				isZero				: 1;	// true if 's' is zero during calculations
	} fl;

protected:
	/*
	[EN] Evaluate: fills J1/J2, c1/c2 and (for limited constraints) bounds for the current body positions. Called
	     once per simulation frame by idPhysics_AF::EvaluateConstraints(); the base asserts.
	[RU] Evaluate: заполняет J1/J2, c1/c2 и (для ограниченных) границы по текущему положению тел. Вызывается раз в
	     кадр из idPhysics_AF::EvaluateConstraints(); база падает по assert.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds; converts position error into a velocity-level correction.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду; переводит позиционную ошибку в поправку на уровне скорости.
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: virtual hook where joints apply friction after constraint forces are found (impulse-based
	     damping or by registering a friction frame constraint); base does nothing.
	[RU] ApplyFriction: виртуальная функция, где шарниры применяют трение после нахождения сил ограничений
	     (импульсное затухание или регистрация frame-ограничения трения); база ничего не делает.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			ApplyFriction( float invTimeStep );
	/*
	[EN] InitSize: allocates and zeroes the per-constraint matrices/vectors for the given number of constraint rows
	     (J1/J2 get 6 columns, c1/c2/s/lm get size entries).
	[RU] InitSize: выделяет и обнуляет матрицы/векторы ограничения под заданное число строк (J1/J2 получают 6
	     столбцов, c1/c2/s/lm — size элементов).

	@param size [EN] Number of constraint rows (degrees of freedom removed).
	@param size [RU] Число строк ограничения (число убираемых степеней свободы).
	*/
	void					InitSize( int size );
};

/*
[EN] Translation of the original comment: a fixed or rigid joint allows zero degrees of freedom. It constrains
     body1 to keep a fixed position and orientation relative to body2, identical to welding the two bodies
     together.
[RU] Перевод исходного комментария: неподвижный (жёсткий) шарнир не имеет степеней свободы. Он удерживает body1
     в фиксированном положении и ориентации относительно body2, как будто тела сварены.
*/
// fixed or rigid joint which allows zero degrees of freedom
// constrains body1 to have a fixed position and orientation relative to body2
/*
[EN] idAFConstraint_Fixed: rigid (welded) joint with 0 degrees of freedom and 6 constraint rows (3 position + 3
     orientation). If body2 is NULL, body1 is fixed at the stored world offset and axis (or relative to the
     master body of the physics object). Used for things like bolted parts, or attaching a body rigidly to the
     world/another body. The class allows primary solving (allowPrimary, noCollision).
[RU] idAFConstraint_Fixed: жёсткое (сварное) соединение с 0 степеней свободы и 6 строками ограничений (3 позиция
     + 3 ориентация). Если body2 == NULL, тело body1 закреплено по сохранённому смещению и осям в мире (или
     относительно мастер-тела физики). Используется для привинченных деталей или жёсткой привязки тела к
     миру/другому телу. Класс может решаться как первичный (allowPrimary, noCollision).
*/
class idAFConstraint_Fixed : public idAFConstraint {

public:
	/*
	[EN] Constructor: sets up a fixed joint between body1 and body2 (body2 may be NULL for the world) and snapshots
	     the current relative position/orientation with InitOffset().
	[RU] Конструктор: создаёт жёсткое соединение body1 и body2 (body2 может быть NULL для мира) и запоминает
	     текущее взаимное положение/ориентацию через InitOffset().

	@param name [EN] Unique constraint name inside the articulated figure.
	@param name [RU] Уникальное имя ограничения внутри сочленённой фигуры.
	@param body1 [EN] First body to hold in place (must not be NULL).
	@param body1 [RU] Первое тело, которое удерживается (не NULL).
	@param body2 [EN] Second body or NULL to anchor to the world/master.
	@param body2 [RU] Второе тело или NULL для привязки к миру/мастер-телу.
	*/
							idAFConstraint_Fixed( const idStr &name, idAFBody *body1, idAFBody *body2 );
	/*
	[EN] SetRelativeOrigin: directly sets the desired offset of body1 relative to body2. Note that the vector is
	     interpreted in body2 space (or world space when body2 is NULL), not as a world position; it overwrites the
	     value computed by InitOffset().
	[RU] SetRelativeOrigin: напрямую задаёт желаемое смещение body1 относительно body2. Вектор задаётся в
	     пространстве body2 (или в мире при body2 == NULL), а не как мировая позиция; перезаписывает значение из
	     InitOffset().

	@param origin [EN] Offset of body1 origin in body2/world space.
	@param origin [RU] Смещение начала body1 в пространстве body2/мира.
	*/
	void					SetRelativeOrigin( const idVec3 &origin ) { this->offset = origin; }
	/*
	[EN] SetRelativeAxis: directly sets the desired orientation matrix of body1 relative to body2 (or world if
	     body2 is NULL).
	[RU] SetRelativeAxis: напрямую задаёт желаемую матрицу ориентации body1 относительно body2 (или мира при body2
	     == NULL).

	@param axis [EN] Relative orientation of body1 expressed in body2 space.
	@param axis [RU] Относительная ориентация body1 в пространстве body2.
	*/
	void					SetRelativeAxis( const idMat3 &axis ) { this->relAxis = axis; }
	/*
	[EN] SetBody1: changes body1 and recomputes offset/relAxis from the new current pose so the joint keeps its
	     present world configuration.
	[RU] SetBody1: меняет body1 и пересчитывает offset/relAxis из новой текущей позы, сохраняя текущую конфигурацию
	     в мире.

	@param body [EN] New first body.
	@param body [RU] Новое первое тело.
	*/
	virtual void			SetBody1( idAFBody *body );
	/*
	[EN] SetBody2: changes body2 and recomputes offset/relAxis from the new current pose.
	[RU] SetBody2: меняет body2 и пересчитывает offset/relAxis из новой текущей позы.

	@param body [EN] New second body or NULL for world.
	@param body [RU] Новое второе тело или NULL для мира.
	*/
	virtual void			SetBody2( idAFBody *body );
	/*
	[EN] DebugDraw: draws a debug line from body1's origin to body2's origin (or the master/world origin when body2
	     is NULL), showing the rigid connection.
	[RU] DebugDraw: рисует отладочную линию от начала body1 к началу body2 (или к началу мастер-тела/мира при body2
	     == NULL), показывая жёсткую связь.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: shifts the stored world offset by translation when the joint is anchored to the world (body2 ==
	     NULL); does nothing when body2 is a real body.
	[RU] Translate: сдвигает сохранённое мировое смещение на translation, если соединение привязано к миру (body2
	     == NULL); ничего не делает, если body2 — реальное тело.

	@param translation [EN] World-space translation in Doom units.
	@param translation [RU] Перенос в мировых координатах в юнитах Doom.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: rotates the stored world offset and relative axis when body2 == NULL; does nothing for
	     body-to-body joints.
	[RU] Rotate: поворачивает сохранённые мировое смещение и относительную ось при body2 == NULL; для соединений
	     тело-тело ничего не делает.

	@param rotation [EN] World-space rotation.
	@param rotation [RU] Поворот в мировых координатах.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] GetCenter: returns the current world origin of body1 as the constraint center for debug
	     labels/highlighting.
	[RU] GetCenter: возвращает текущее мировое начало body1 как центр ограничения для отладочных
	     подписей/подсветки.

	@param center [EN] Output world-space point.
	@param center [RU] Выходная точка в мировых координатах.
	*/
	virtual void			GetCenter( idVec3 &center );
	/*
	[EN] Save: writes the fixed joint's offset and relative axis to the save game after the base constraint data.
	[RU] Save: записывает смещение и относительную ось жёсткого соединения в сохранение после базовых данных
	     ограничения.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads offset and relative axis back from the save game.
	[RU] Restore: читает смещение и относительную ось из сохранения.

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] offset: desired origin of body1 relative to body2, in body2 space; when body2 is NULL it is the fixed
	     world-space origin of body1.
	[RU] offset: желаемое начало body1 относительно body2 в пространстве body2; при body2 == NULL — фиксированное
	     мировое начало body1.
	*/
	idVec3					offset;						// offset of body1 relative to body2 in body2 space
	/*
	[EN] relAxis: desired orientation of body1 relative to body2 (or world orientation when body2 is NULL).
	[RU] relAxis: желаемая ориентация body1 относительно body2 (или мировая ориентация при body2 == NULL).
	*/
	idMat3					relAxis;					// rotation of body1 relative to body2

protected:
	/*
	[EN] Evaluate: builds six constraint rows pinning body1's origin and orientation to body2/world; position and
	     axis-angle errors are clamped and fed into c1 as velocity-level corrections.
	[RU] Evaluate: строит шесть строк ограничений, прибивающих начало и ориентацию body1 к body2/миру; ошибки
	     позиции и угла зажимаются и попадают в c1 как поправки скорости.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op for a fixed joint because a rigid connection has no relative motion to damp.
	[RU] ApplyFriction: пустая операция: у жёсткого соединения нет относительного движения, которое нужно гасить.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
	/*
	[EN] InitOffset: snapshots the current relative offset and relative orientation between body1 and body2 (or
	     world) as the joint's rest configuration.
	[RU] InitOffset: запоминает текущие относительное смещение и ориентацию body1 и body2 (или мира) как целевую
	     конфигурацию соединения.
	*/
	void					InitOffset( void );
};

/*
[EN] Translation of the original comment: a ball-and-socket (spherical) joint allows 3 rotational degrees of
     freedom. It keeps the anchor points of body1 and body2 together but lets the bodies rotate freely around
     that point.
[RU] Перевод исходного комментария: шарнир «шар в гнезде» (сферический) допускает 3 вращательные степени
     свободы. Он совмещает якорные точки тел body1 и body2, но позволяет телам свободно вращаться вокруг этой
     точки.
*/
// ball and socket or spherical joint which allows 3 degrees of freedom
// constrains body1 relative to body2 with a ball and socket joint
/*
[EN] idAFConstraint_BallAndSocketJoint: spherical joint (3 rotational DOF, 3 constraint rows on anchor
     position). Typical for shoulders/hips in ragdolls and hanging chains. It owns an optional cone or pyramid
     angular limit (mutually exclusive) and an optional friction helper constraint; the destructor frees them.
     It may be solved as a primary constraint.
[RU] idAFConstraint_BallAndSocketJoint: сферический шарнир (3 вращательные степени свободы, 3 строки ограничений
     на совпадение якорей). Типичен для плеч/бёдер в ragdoll и подвесных цепях. Владеет опциональным угловым
     лимитом-конусом или пирамидой (взаимоисключающими) и опциональным ограничением трения; деструктор
     освобождает их. Может решаться как первичное ограничение.
*/
class idAFConstraint_BallAndSocketJoint : public idAFConstraint {

public:
	/*
	[EN] Constructor: creates a spherical joint between body1 and body2, allocates 3 rows, disables friction/limits
	     and enables primary solving with noCollision between the two bodies. The anchor starts at zero and is
	     normally placed with SetAnchor().
	[RU] Конструктор: создаёт сферический шарнир body1 и body2, выделяет 3 строки, выключает трение/лимиты и
	     включает первичное решение с запретом коллизий между телами. Якорь стартует с нуля и обычно задаётся через
	     SetAnchor().

	@param name [EN] Unique constraint name.
	@param name [RU] Уникальное имя ограничения.
	@param body1 [EN] First body (must not be NULL).
	@param body1 [RU] Первое тело (не NULL).
	@param body2 [EN] Second body or NULL for world/master.
	@param body2 [RU] Второе тело или NULL для мира/мастер-тела.
	*/
							idAFConstraint_BallAndSocketJoint( const idStr &name, idAFBody *body1, idAFBody *body2 );
	/*
	[EN] Destructor: deletes the owned cone/pyramid limit objects if present.
	[RU] Деструктор: удаляет принадлежащие объекту лимиты-конус/пирамиду, если они есть.
	*/
							~idAFConstraint_BallAndSocketJoint( void );
	/*
	[EN] SetAnchor: places the joint's pivot at worldPosition, converting it into body-local anchors (anchor1 in
	     body1 space; anchor2 in body2 space or world if body2 is NULL) and forwarding it to any active limit.
	[RU] SetAnchor: размещает ось шарнира в точке worldPosition, переводя её в локальные якоря (anchor1 в
	     пространстве body1; anchor2 в пространстве body2 или мира при body2 == NULL) и передавая её активному
	     лимиту.

	@param worldPosition [EN] Pivot point in world coordinates (Doom units).
	@param worldPosition [RU] Точка шарнира в мировых координатах (юниты Doom).
	*/
	void					SetAnchor( const idVec3 &worldPosition );
	/*
	[EN] GetAnchor: returns the current pivot position in world space (anchor2 transformed by body2, or raw anchor2
	     for world).
	[RU] GetAnchor: возвращает текущую позицию шарнира в мировых координатах (anchor2, преобразованный body2, или
	     чистый anchor2 для мира).

	@return [EN] Pivot position in world space.
	@return [RU] Позиция шарнира в мировых координатах.
	*/
	idVec3					GetAnchor( void ) const;
	/*
	[EN] SetNoLimit: deletes any cone or pyramid limit, leaving the joint free to rotate 360 degrees.
	[RU] SetNoLimit: удаляет конусный или пирамидальный лимит, оставляя свободное вращение на 360 градусов.
	*/
	void					SetNoLimit( void );
	/*
	[EN] SetConeLimit: creates (or replaces the pyramid limit with) a cone-shaped angular limit: the body1Axis
	     fixed in body1 must stay inside a cone around coneAxis fixed in body2. Deletes an existing pyramid limit
	     if present.
	[RU] SetConeLimit: создаёт (или заменяет пирамидальный лимит) угловым лимитом-конусом: ось body1Axis в теле
	     body1 должна оставаться внутри конуса вокруг coneAxis в теле body2. Существующий пирамидальный лимит
	     удаляется.

	@param coneAxis [EN] Cone axis in world space at call time (converted to body2 space; world if body2 is NULL).
	@param coneAxis [RU] Ось конуса в мировых координатах на момент вызова (переводится в пространство body2; мир
	                     при body2 == NULL).
	@param coneAngle [EN] Cone opening angle in degrees.
	@param coneAngle [RU] Угол раствора конуса в градусах.
	@param body1Axis [EN] Axis attached to body1 (world vector at call time) that must stay inside the cone.
	@param body1Axis [RU] Ось, привязанная к body1 (мировой вектор на момент вызова), которая должна оставаться
	                      внутри конуса.
	*/
	void					SetConeLimit( const idVec3 &coneAxis, const float coneAngle, const idVec3 &body1Axis );
	/*
	[EN] SetPyramidLimit: creates a pyramid-shaped angular limit (four-sided cone) around pyramidAxis with two
	     opening angles measured from the perpendicular baseAxis; deletes an existing cone limit. body1Axis is the
	     vector on body1 kept inside the pyramid.
	[RU] SetPyramidLimit: создаёт угловой лимит-пирамиду (четырёхгранный конус) вокруг pyramidAxis с двумя углами
	     раствора относительно перпендикулярной baseAxis; удаляет существующий конусный лимит. body1Axis — вектор
	     на body1, удерживаемый внутри пирамиды.

	@param pyramidAxis [EN] Central pyramid axis in world space at call time.
	@param pyramidAxis [RU] Центральная ось пирамиды в мировых координатах на момент вызова.
	@param baseAxis [EN] Reference axis perpendicular to pyramidAxis that defines the two angle planes, in world
	                     space.
	@param baseAxis [RU] Опорная ось, перпендикулярная pyramidAxis и задающая две плоскости углов, в мировых
	                     координатах.
	@param angle1 [EN] Opening angle in degrees along the first pyramid plane.
	@param angle1 [RU] Угол раствора в градусах в первой плоскости пирамиды.
	@param angle2 [EN] Opening angle in degrees along the second pyramid plane.
	@param angle2 [RU] Угол раствора в градусах во второй плоскости пирамиды.
	@param body1Axis [EN] Axis attached to body1 that should stay within the pyramid.
	@param body1Axis [RU] Ось, привязанная к body1 и удерживаемая внутри пирамиды.
	*/
	void					SetPyramidLimit( const idVec3 &pyramidAxis, const idVec3 &baseAxis,
											const float angle1, const float angle2, const idVec3 &body1Axis );
	/*
	[EN] SetLimitEpsilon: forwards an LCP epsilon to the active cone or pyramid limit (smaller values enforce the
	     limit harder).
	[RU] SetLimitEpsilon: передаёт эпсилон LCP активному лимиту-конусу или пирамиде (меньшие значения жёстче
	     соблюдают лимит).

	@param e [EN] LCP epsilon for the limit rows.
	@param e [RU] Эпсилон LCP для строк лимита.
	*/
	void					SetLimitEpsilon( const float e );
	/*
	[EN] SetFriction: sets the joint friction coefficient (0 disables friction). The actual value is also
	     multiplied by the physics joint friction scale and can be overridden by af_forceFriction.
	[RU] SetFriction: задаёт коэффициент трения шарнира (0 отключает трение). Итоговое значение также умножается на
	     глобальный масштаб трения сочленённой фигуры и может переопределяться cvar af_forceFriction.

	@param f [EN] Joint friction coefficient.
	@param f [RU] Коэффициент трения шарнира.
	*/
	void					SetFriction( const float f ) { friction = f; }
	/*
	[EN] GetFriction: returns the effective friction (af_forceFriction if set, otherwise friction times the joint
	     friction scale of the physics object).
	[RU] GetFriction: возвращает эффективное трение (af_forceFriction, если задан, иначе friction, умноженный на
	     масштаб трения сочленённой фигуры).

	@return [EN] Effective friction coefficient.
	@return [RU] Эффективный коэффициент трения.
	*/
	float					GetFriction( void ) const;
	/*
	[EN] DebugDraw: draws the anchor and, if af_showLimits is on, the active cone/pyramid limit.
	[RU] DebugDraw: рисует якорь и, при включённом af_showLimits, активный лимит-конус/пирамиду.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] GetForce: calls the base implementation that computes the force from the joint Jacobian and multipliers.
	     The original has a FIXME noting that the limit force is not added yet.
	[RU] GetForce: вызывает базовую реализацию, считающую силу по якобиану и множителям шарнира. В оригинале стоит
	     FIXME о том, что сила лимита ещё не добавлена.

	@param body [EN] Body for which the force is requested.
	@param body [RU] Тело, для которого запрашивается сила.
	@param force [EN] Output spatial force.
	@param force [RU] Выходная пространственная сила.
	*/
	virtual void			GetForce( idAFBody *body, idVec6 &force );
	/*
	[EN] Translate: shifts the world anchor and the active limit when body2 is NULL.
	[RU] Translate: сдвигает мировой якорь и активный лимит при body2 == NULL.

	@param translation [EN] World-space translation.
	@param translation [RU] Перенос в мировых координатах.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: rotates the world anchor and the active limit when body2 is NULL.
	[RU] Rotate: поворачивает мировой якорь и активный лимит при body2 == NULL.

	@param rotation [EN] World-space rotation.
	@param rotation [RU] Поворот в мировых координатах.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] GetCenter: returns body1's current world anchor point.
	[RU] GetCenter: возвращает текущую мировую якорную точку body1.

	@param center [EN] Output world-space point.
	@param center [RU] Выходная точка в мировых координатах.
	*/
	virtual void			GetCenter( idVec3 &center );
	/*
	[EN] Save: writes anchors and friction; also saves the active cone/pyramid limit settings.
	[RU] Save: записывает якоря и трение, а также настройки активного лимита-конуса/пирамиды.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads anchors, friction and the active limit back, recreating the limit object.
	[RU] Restore: читает якоря, трение и активный лимит обратно, пересоздавая объект лимита.

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] anchor1: pivot position in body1's local space (relative to body1 origin/center of mass).
	[RU] anchor1: позиция шарнира в локальном пространстве body1 (относительно начала/центра масс body1).
	*/
	idVec3					anchor1;					// anchor in body1 space
	/*
	[EN] anchor2: pivot position in body2's local space, or directly the world-space pivot when body2 is NULL.
	[RU] anchor2: позиция шарнира в локальном пространстве body2 или сразу мировая позиция при body2 == NULL.
	*/
	idVec3					anchor2;					// anchor in body2 space
	/*
	[EN] friction: joint friction coefficient before global scaling (set by SetFriction).
	[RU] friction: коэффициент трения шарнира до глобального масштабирования (задаётся SetFriction).
	*/
	float					friction;					// joint friction
	/*
	[EN] coneLimit: owned optional cone angular limit (NULL if none); deleted in the destructor. Mutually exclusive
	     with pyramidLimit.
	[RU] coneLimit: принадлежащий объекту опциональный угловой лимит-конус (NULL если нет); удаляется в
	     деструкторе. Взаимоисключающий с pyramidLimit.
	*/
	idAFConstraint_ConeLimit *coneLimit;				// cone shaped limit
	/*
	[EN] pyramidLimit: owned optional pyramid angular limit (NULL if none); deleted in the destructor. Mutually
	     exclusive with coneLimit.
	[RU] pyramidLimit: принадлежащий объекту опциональный угловой лимит-пирамида (NULL если нет); удаляется в
	     деструкторе. Взаимоисключающий с coneLimit.
	*/
	idAFConstraint_PyramidLimit *pyramidLimit;			// pyramid shaped limit
	/*
	[EN] fc: lazily created owned friction helper constraint used when impulse friction cvars are off; registers
	     extra frame rows limiting angular velocity damping.
	[RU] fc: лениво создаваемое принадлежащее ограничение трения, используемое когда импульсные cvar-ы трения
	     выключены; добавляет строки кадра, ограничивающие гашение угловой скорости.
	*/
	idAFConstraint_BallAndSocketJointFriction *fc;		// friction constraint

protected:
	/*
	[EN] Evaluate: builds 3 rows keeping the two anchors coincident; applies a clamped position-error correction
	     and adds the active cone/pyramid limit to the physics as a frame constraint.
	[RU] Evaluate: строит 3 строки совпадения якорей, добавляет зажатую поправку по позиционной ошибке и
	     регистрирует активный лимит-конус/пирамиду как frame-ограничение.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: damps relative angular velocity. If af_useImpulseFriction or af_useJointImpulseFriction is
	     enabled it removes angular velocity directly; otherwise it lazily creates fc and adds its friction rows.
	[RU] ApplyFriction: гасит относительную угловую скорость. Если включён af_useImpulseFriction или
	     af_useJointImpulseFriction, скорость гасится напрямую; иначе лениво создаётся fc и добавляются его строки
	     трения.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: friction helper for the ball-and-socket joint.
[RU] Перевод исходного комментария: вспомогательное ограничение трения для шарнира «шар в гнезде».
*/
// ball and socket joint friction
/*
[EN] idAFConstraint_BallAndSocketJointFriction: temporary frame constraint that adds 3 angular friction rows
     (x/y/z) for a BallAndSocketJoint. Its bounds are +/- joint friction times the magnitude of the joint
     multiplier, approximating Coulomb friction proportional to the joint force. Created and owned by the joint.
[RU] idAFConstraint_BallAndSocketJointFriction: временное frame-ограничение, добавляющее 3 строки углового
     трения (x/y/z) для BallAndSocketJoint. Границы равны +/- трению шарнира, умноженному на длину вектора
     множителей шарнира (приближение кулоновского трения, пропорционального силе в шарнире). Создаётся и
     принадлежит шарниру.
*/
class idAFConstraint_BallAndSocketJointFriction : public idAFConstraint {

public:
	/*
	[EN] Constructor: marks the constraint as CONSTRAINT_FRICTION, names it ballAndSocketJointFriction, allocates 3
	     rows and flags it as a non-primary frame constraint.
	[RU] Конструктор: помечает ограничение как CONSTRAINT_FRICTION, называет ballAndSocketJointFriction, выделяет 3
	     строки и помечает как непревичное frame-ограничение.
	*/
							idAFConstraint_BallAndSocketJointFriction( void );
	/*
	[EN] Setup: binds this friction helper to the joint it belongs to and copies body1/body2 from the joint; the
	     rows themselves are built in Add().
	[RU] Setup: привязывает помощник трения к его шарниру и копирует из него body1/body2; сами строки строятся в
	     Add().

	@param cc [EN] Joint whose angular motion should be damped.
	@param cc [RU] Шарнир, чьё угловое движение нужно гасить.
	*/
	void					Setup( idAFConstraint_BallAndSocketJoint *cc );
	/*
	[EN] Add: computes bounds from joint friction times multiplier magnitude; if non-zero, builds angular rows and
	     registers itself as a frame constraint. Note: the original sets the same +1 sign on the angular columns of
	     both body1 and body2 (unlike HingeFriction/UniversalJointFriction which use -1 for body2).
	[RU] Add: вычисляет границы как трение шарнира на длину множителей; если они ненулевые, строит угловые строки и
	     регистрирует себя как frame-ограничение. Замечание: в оригинале для body1 и body2 стоят одинаковые знаки
	     +1 в угловых столбцах (в отличие от HingeFriction/UniversalJointFriction, где для body2 стоит -1).

	@param phys [EN] Owning articulated-figure physics object.
	@param phys [RU] Владеющий физический объект сочленённой фигуры.
	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused in the row math but part of the common Add
	                        interface).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется в формулах, но входит в общий интерфейс Add).
	@return [EN] True if friction rows were added this frame, false if friction is zero.
	@return [RU] Истина, если строки трения добавлены в этом кадре; ложь, если трение равно нулю.
	*/
	bool					Add( idPhysics_AF *phys, float invTimeStep );
	/*
	[EN] Translate: empty no-op because the friction rows are rebuilt in world space every frame.
	[RU] Translate: пустая функция, потому что строки трения пересобираются в мировых координатах каждый кадр.

	@param translation [EN] World-space translation (ignored).
	@param translation [RU] Перенос в мировых координатах (игнорируется).
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: empty no-op because the friction rows are rebuilt in world space every frame.
	[RU] Rotate: пустая функция, потому что строки трения пересобираются в мировых координатах каждый кадр.

	@param rotation [EN] World-space rotation (ignored).
	@param rotation [RU] Поворот в мировых координатах (игнорируется).
	*/
	virtual void			Rotate( const idRotation &rotation );

protected:
	/*
	[EN] joint: the ball-and-socket joint this friction helper belongs to (not owned).
	[RU] joint: шарнир «шар в гнезде», которому принадлежит помощник трения (не владеется).
	*/
	idAFConstraint_BallAndSocketJoint *joint;

protected:
	/*
	[EN] Evaluate: no-op; all work is done in Add() when the frame constraint is registered.
	[RU] Evaluate: пустая функция; вся работа выполняется в Add() при регистрации frame-ограничения.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op; the friction itself is solved as LCP rows during the auxiliary solve.
	[RU] ApplyFriction: пустая функция; само трение решается как строки LCP при вспомогательном решении.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: a universal (Cardan or Hooke) joint allows 2 degrees of freedom. Like
     a ball-and-socket joint it keeps the anchors together, but it also constrains the rotation about the Cardan
     axis (the cross-shaft), leaving two independent rotation axes.
[RU] Перевод исходного комментария: универсальный шарнир (Кардана или Гука) допускает 2 степени свободы. Как и
     «шар в гнезде», он совмещает якоря, но дополнительно ограничивает вращение вокруг оси кардана (крестовины),
     оставляя две независимые оси вращения.
*/
// universal, Cardan or Hooke joint which allows 2 degrees of freedom
// like a ball and socket joint but also constrains the rotation about the cardan shafts
/*
[EN] idAFConstraint_UniversalJoint: Cardan/Hooke universal joint with 2 rotational degrees of freedom and 4
     constraint rows (3 anchor + 1 Cardan-shaft alignment). The implementation is homokinetic
     (constant-velocity) and supports cone/pyramid limits, joint friction and a lazily created friction helper;
     the destructor frees owned limit/friction objects. It may be solved as a primary constraint.
[RU] idAFConstraint_UniversalJoint: универсальный шарнир Кардана/Гука с 2 вращательными степенями свободы и 4
     строками ограничений (3 на якорь + 1 на выравнивание крестовины). Реализация гомокинетическая (постоянная
     угловая скорость) и поддерживает лимиты-конус/пирамиду, трение шарнира и лениво создаваемый помощник
     трения; деструктор освобождает принадлежащие объекты лимитов/трения. Может решаться как первичное
     ограничение.
*/
class idAFConstraint_UniversalJoint : public idAFConstraint {

public:
	/*
	[EN] Constructor: creates a universal joint between body1 and body2, allocates 4 rows, clears limits/friction
	     and enables primary solving with noCollision. Shafts and anchors default to zero until configured.
	[RU] Конструктор: создаёт универсальный шарнир body1 и body2, выделяет 4 строки, обнуляет лимиты/трение и
	     включает первичное решение с noCollision. Оси и якоря по умолчанию нулевые до настройки.

	@param name [EN] Unique constraint name.
	@param name [RU] Уникальное имя ограничения.
	@param body1 [EN] First body (must not be NULL).
	@param body1 [RU] Первое тело (не NULL).
	@param body2 [EN] Second body or NULL for world/master.
	@param body2 [RU] Второе тело или NULL для мира/мастер-тела.
	*/
							idAFConstraint_UniversalJoint( const idStr &name, idAFBody *body1, idAFBody *body2 );
	/*
	[EN] Destructor: deletes the owned cone/pyramid limit and friction helper objects.
	[RU] Деструктор: удаляет принадлежащие объекту лимиты-конус/пирамиду и помощник трения.
	*/
							~idAFConstraint_UniversalJoint( void );
	/*
	[EN] SetAnchor: sets the joint pivot from a world-space point, storing anchor1 in body1 space and anchor2 in
	     body2 space (or world if body2 is NULL) and forwarding the anchor to active limits.
	[RU] SetAnchor: задаёт ось шарнира по мировой точке, сохраняя anchor1 в пространстве body1 и anchor2 в
	     пространстве body2 (или мира при body2 == NULL) и передавая якорь активным лимитам.

	@param worldPosition [EN] Pivot point in world coordinates.
	@param worldPosition [RU] Точка шарнира в мировых координатах.
	*/
	void					SetAnchor( const idVec3 &worldPosition );
	/*
	[EN] GetAnchor: returns the current pivot point in world space.
	[RU] GetAnchor: возвращает текущую точку шарнира в мировых координатах.

	@return [EN] Pivot position in world space.
	@return [RU] Позиция шарнира в мировых координатах.
	*/
	idVec3					GetAnchor( void ) const;
	/*
	[EN] SetShafts: defines the two Cardan shaft directions (world-space vectors at call time). It normalizes them,
	     computes the Cardan axis orthogonal to both, converts shaft1/axis1 to body1 space and shaft2/axis2 to
	     body2 (or world) space, and updates limit axes.
	[RU] SetShafts: задаёт направления двух осей кардана (мировые векторы на момент вызова). Нормализует их,
	     вычисляет ось кардана, ортогональную обеим, переводит shaft1/axis1 в пространство body1, а shaft2/axis2 —
	     в пространство body2 (или мира) и обновляет оси лимитов.

	@param cardanShaft1 [EN] First Cardan shaft direction in world space at call time.
	@param cardanShaft1 [RU] Направление первой оси кардана в мировых координатах на момент вызова.
	@param cardanShaft2 [EN] Second Cardan shaft direction in world space at call time.
	@param cardanShaft2 [RU] Направление второй оси кардана в мировых координатах на момент вызова.
	*/
	void					SetShafts( const idVec3 &cardanShaft1, const idVec3 &cardanShaft2 );
	/*
	[EN] GetShafts: copies the stored shaft directions in body-local space (shaft1 in body1 space, shaft2 in
	     body2/world space).
	[RU] GetShafts: копирует сохранённые направления осей в локальном пространстве тел (shaft1 в пространстве
	     body1, shaft2 в пространстве body2/мира).

	@param cardanShaft1 [EN] Output first shaft direction in body1 space.
	@param cardanShaft1 [RU] Выходное направление первой оси в пространстве body1.
	@param cardanShaft2 [EN] Output second shaft direction in body2/world space.
	@param cardanShaft2 [RU] Выходное направление второй оси в пространстве body2/мира.
	*/
	void					GetShafts( idVec3 &cardanShaft1, idVec3 &cardanShaft2 ) { cardanShaft1 = shaft1; cardanShaft2 = shaft2; }
	/*
	[EN] SetNoLimit: deletes any active cone or pyramid limit, leaving the joint unlimited.
	[RU] SetNoLimit: удаляет активный конусный или пирамидальный лимит, оставляя шарнир без ограничений.
	*/
	void					SetNoLimit( void );
	/*
	[EN] SetConeLimit: creates or updates a cone limit around coneAxis keeping shaft1 of body1 inside the cone;
	     replaces any pyramid limit. Unlike the spherical joint version, the axis kept inside the cone is the
	     joint's shaft1, not a separate body1Axis.
	[RU] SetConeLimit: создаёт или обновляет лимит-конус вокруг coneAxis, удерживая shaft1 тела body1 внутри
	     конуса; заменяет пирамидальный лимит. В отличие от сферического шарнира, внутри конуса удерживается shaft1
	     шарнира, а не отдельная body1Axis.

	@param coneAxis [EN] Cone axis in world space at call time (converted to body2/world space).
	@param coneAxis [RU] Ось конуса в мировых координатах на момент вызова (переводится в пространство body2/мира).
	@param coneAngle [EN] Cone opening angle in degrees.
	@param coneAngle [RU] Угол раствора конуса в градусах.
	*/
	void					SetConeLimit( const idVec3 &coneAxis, const float coneAngle );
	/*
	[EN] SetPyramidLimit: creates or updates a pyramid limit around pyramidAxis with reference baseAxis and two
	     opening angles; replaces any cone limit. The tracked body1 axis is shaft1.
	[RU] SetPyramidLimit: создаёт или обновляет лимит-пирамиду вокруг pyramidAxis с опорной baseAxis и двумя углами
	     раствора; заменяет конусный лимит. Отслеживаемая ось body1 — shaft1.

	@param pyramidAxis [EN] Central pyramid axis in world space at call time.
	@param pyramidAxis [RU] Центральная ось пирамиды в мировых координатах на момент вызова.
	@param baseAxis [EN] Reference axis perpendicular to pyramidAxis, in world space.
	@param baseAxis [RU] Опорная ось, перпендикулярная pyramidAxis, в мировых координатах.
	@param angle1 [EN] Opening angle in degrees along the first plane.
	@param angle1 [RU] Угол раствора в градусах в первой плоскости.
	@param angle2 [EN] Opening angle in degrees along the second plane.
	@param angle2 [RU] Угол раствора в градусах во второй плоскости.
	*/
	void					SetPyramidLimit( const idVec3 &pyramidAxis, const idVec3 &baseAxis,
											const float angle1, const float angle2 );
	/*
	[EN] SetLimitEpsilon: passes a new LCP epsilon to whichever cone/pyramid limit exists.
	[RU] SetLimitEpsilon: передаёт новый эпсилон LCP активному лимиту-конусу или пирамиде.

	@param e [EN] LCP epsilon for limit rows.
	@param e [RU] Эпсилон LCP для строк лимита.
	*/
	void					SetLimitEpsilon( const float e );
	/*
	[EN] SetFriction: sets the universal joint friction coefficient (0 disables friction; scaled by the physics
	     joint friction scale, overridable by af_forceFriction).
	[RU] SetFriction: задаёт коэффициент трения универсального шарнира (0 отключает трение; масштабируется
	     глобальным масштабом трения, переопределяется af_forceFriction).

	@param f [EN] Joint friction coefficient.
	@param f [RU] Коэффициент трения шарнира.
	*/
	void					SetFriction( const float f ) { friction = f; }
	/*
	[EN] GetFriction: returns the effective friction (af_forceFriction override or friction times joint friction
	     scale).
	[RU] GetFriction: возвращает эффективное трение (переопределение af_forceFriction или friction на масштаб
	     трения шарниров).

	@return [EN] Effective friction coefficient.
	@return [RU] Эффективный коэффициент трения.
	*/
	float					GetFriction( void ) const;
	/*
	[EN] DebugDraw: draws the pivot, Cardan shafts/axis and any active limit when debugging is enabled.
	[RU] DebugDraw: рисует шарнир, оси кардана и активный лимит при включённой отладке.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] GetForce: base implementation plus the active limit force; the original contains a FIXME noting that the
	     limit force is not actually added yet.
	[RU] GetForce: базовая реализация плюс сила активного лимита; в оригинале стоит FIXME, что сила лимита на самом
	     деле ещё не добавлена.

	@param body [EN] Body for which the force is requested.
	@param body [RU] Тело, для которого запрашивается сила.
	@param force [EN] Output spatial force.
	@param force [RU] Выходная пространственная сила.
	*/
	virtual void			GetForce( idAFBody *body, idVec6 &force );
	/*
	[EN] Translate: shifts the world anchor and the active limit when body2 is NULL.
	[RU] Translate: сдвигает мировой якорь и активный лимит при body2 == NULL.

	@param translation [EN] World-space translation.
	@param translation [RU] Перенос в мировых координатах.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: rotates the world anchor, world shaft2/axis2 and the active limit when body2 is NULL.
	[RU] Rotate: поворачивает мировой якорь, мировые shaft2/axis2 и активный лимит при body2 == NULL.

	@param rotation [EN] World-space rotation.
	@param rotation [RU] Поворот в мировых координатах.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] GetCenter: returns body1's current world anchor point.
	[RU] GetCenter: возвращает текущую мировую якорную точку body1.

	@param center [EN] Output world-space point.
	@param center [RU] Выходная точка в мировых координатах.
	*/
	virtual void			GetCenter( idVec3 &center );
	/*
	[EN] Save: writes anchors, shafts, Cardan axes, friction and limit settings.
	[RU] Save: записывает якоря, оси кардана, направления валов, трение и настройки лимитов.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads anchors, shafts, axes, friction and limit settings, recreating the limit object if one was
	     saved.
	[RU] Restore: читает якоря, оси, направления, трение и настройки лимитов, пересоздавая объект лимита, если он
	     был сохранён.

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] anchor1: pivot point in body1 local space.
	[RU] anchor1: точка шарнира в локальном пространстве body1.
	*/
	idVec3					anchor1;					// anchor in body1 space
	/*
	[EN] anchor2: pivot point in body2 local space, or world space if body2 is NULL.
	[RU] anchor2: точка шарнира в локальном пространстве body2 или в мире при body2 == NULL.
	*/
	idVec3					anchor2;					// anchor in body2 space
	/*
	[EN] shaft1: first Cardan shaft direction stored in body1 local space.
	[RU] shaft1: направление первой оси кардана в локальном пространстве body1.
	*/
	idVec3					shaft1;						// body1 cardan shaft in body1 space
	/*
	[EN] shaft2: second Cardan shaft direction in body2 local space (or world space if body2 is NULL).
	[RU] shaft2: направление второй оси кардана в локальном пространстве body2 (или в мире при body2 == NULL).
	*/
	idVec3					shaft2;						// body2 cardan shaft in body2 space
	/*
	[EN] axis1: Cardan axis (third axis derived from the two shafts) in body1 local space; for the U-joint it is
	     constrained to align with the master axis.
	[RU] axis1: ось кардана (третья ось, вычисляемая из двух валов) в локальном пространстве body1; у
	     универсального шарнира она удерживается совмещённой с осью мастер-тела.
	*/
	idVec3					axis1;						// cardan axis in body1 space
	/*
	[EN] axis2: Cardan axis in world space when body2 is NULL; otherwise stored in body2-local space and
	     transformed by body2/master axis in Evaluate(), where it is compared with body1 axis1 to keep the joint
	     homokinetic.
	[RU] axis2: ось кардана в мировом пространстве при body2 == NULL; иначе хранится в локальном пространстве body2
	     и преобразуется осью body2/мастер-тела в Evaluate(), где сравнивается с axis1 тела body1 для
	     гомокинетичности шарнира.
	*/
	idVec3					axis2;						// cardan axis in body2 space
	/*
	[EN] friction: joint friction coefficient before global scaling.
	[RU] friction: коэффициент трения шарнира до глобального масштабирования.
	*/
	float					friction;					// joint friction
	/*
	[EN] coneLimit: owned optional cone angular limit (NULL if none); deleted in the destructor.
	[RU] coneLimit: принадлежащий объекту опциональный лимит-конус (NULL если нет); удаляется в деструкторе.
	*/
	idAFConstraint_ConeLimit *coneLimit;				// cone shaped limit
	/*
	[EN] pyramidLimit: owned optional pyramid angular limit (NULL if none); deleted in the destructor.
	[RU] pyramidLimit: принадлежащий объекту опциональный лимит-пирамида (NULL если нет); удаляется в деструкторе.
	*/
	idAFConstraint_PyramidLimit *pyramidLimit;			// pyramid shaped limit
	/*
	[EN] fc: lazily created owned friction helper constraint used when impulse friction is disabled.
	[RU] fc: лениво создаваемое принадлежащее ограничение трения, используемое когда импульсное трение отключено.
	*/
	idAFConstraint_UniversalJointFriction *fc;			// friction constraint

protected:
	/*
	[EN] Evaluate: builds four rows (three keeping anchors coincident, one keeping the Cardan shafts mutually
	     perpendicular / homokinetic) and adds the cone/pyramid limit if present.
	[RU] Evaluate: строит четыре строки (три на совпадение якорей, одна на взаимную перпендикулярность валов
	     кардана / гомокинетичность) и добавляет лимит-конус/пирамиду, если он есть.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: damps relative angular velocity using impulse friction when enabled, otherwise lazily
	     creates fc and adds its friction rows.
	[RU] ApplyFriction: гасит относительную угловую скорость импульсным трением, если оно включено, иначе лениво
	     создаёт fc и добавляет его строки трения.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: friction helper for the universal joint.
[RU] Перевод исходного комментария: вспомогательное ограничение трения для универсального шарнира.
*/
// universal joint friction
/*
[EN] idAFConstraint_UniversalJointFriction: temporary frame constraint adding 2 angular friction rows for a
     universal joint. The friction directions are orthogonal to the joint shaft1; bounds are +/- joint friction
     times the multiplier magnitude. Owned by the joint.
[RU] idAFConstraint_UniversalJointFriction: временное frame-ограничение, добавляющее 2 строки углового трения
     для универсального шарнира. Направления трения ортогональны shaft1; границы +/- трение шарнира на длину
     множителей. Принадлежит шарниру.
*/
class idAFConstraint_UniversalJointFriction : public idAFConstraint {

public:
	/*
	[EN] Constructor: sets type CONSTRAINT_FRICTION, name universalJointFriction, allocates 2 rows and marks it as
	     a non-primary frame constraint.
	[RU] Конструктор: ставит тип CONSTRAINT_FRICTION, имя universalJointFriction, выделяет 2 строки и помечает как
	     непревичное frame-ограничение.
	*/
							idAFConstraint_UniversalJointFriction( void );
	/*
	[EN] Setup: binds this helper to its universal joint and copies body1/body2 from it.
	[RU] Setup: привязывает помощник к универсальному шарниру и копирует из него body1/body2.

	@param cc [EN] Universal joint being damped.
	@param cc [RU] Универсальный шарнир, который гасится.
	*/
	void					Setup( idAFConstraint_UniversalJoint *cc );
	/*
	[EN] Add: if friction times multiplier magnitude is non-zero, builds two angular rows (along basis vectors
	     perpendicular to shaft1) and registers itself as a frame constraint.
	[RU] Add: если трение на длину множителей не равно нулю, строит две угловые строки (по базисным векторам,
	     перпендикулярным shaft1) и регистрирует себя как frame-ограничение.

	@param phys [EN] Owning physics object.
	@param phys [RU] Владеющий физический объект.
	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	@return [EN] True if friction rows were added, false if friction is zero.
	@return [RU] Истина, если строки трения добавлены; ложь, если трение равно нулю.
	*/
	bool					Add( idPhysics_AF *phys, float invTimeStep );
	/*
	[EN] Translate: empty no-op; rows are rebuilt each frame in world space.
	[RU] Translate: пустая функция; строки пересобираются каждый кадр в мировых координатах.

	@param translation [EN] World-space translation (ignored).
	@param translation [RU] Перенос в мировых координатах (игнорируется).
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: empty no-op; rows are rebuilt each frame in world space.
	[RU] Rotate: пустая функция; строки пересобираются каждый кадр в мировых координатах.

	@param rotation [EN] World-space rotation (ignored).
	@param rotation [RU] Поворот в мировых координатах (игнорируется).
	*/
	virtual void			Rotate( const idRotation &rotation );

protected:
	/*
	[EN] joint: the universal joint this friction helper belongs to (not owned).
	[RU] joint: универсальный шарнир, которому принадлежит помощник трения (не владеется).
	*/
	idAFConstraint_UniversalJoint *joint;			// universal joint

protected:
	/*
	[EN] Evaluate: no-op; rows are generated in Add().
	[RU] Evaluate: пустая функция; строки создаются в Add().

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op; friction is enforced by the LCP rows.
	[RU] ApplyFriction: пустая функция; трение обеспечивается строками LCP.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: a cylindrical joint allows 2 degrees of freedom. It constrains body1
     to a line relative to body2 and permits only translation along and rotation about that line.
[RU] Перевод исходного комментария: цилиндрический шарнир допускает 2 степени свободы. Он удерживает body1 на
     прямой относительно body2 и разрешает только сдвиг вдоль и вращение вокруг этой прямой.
*/
// cylindrical joint which allows 2 degrees of freedom
// constrains body1 to lie on a line relative to body2 and allows only translation along and rotation about the line
/*
[EN] idAFConstraint_CylindricalJoint: intended cylindrical joint (2 DOF: slide and spin along one axis). In the
     original Doom 3 source this class is only declared: its constructor, Evaluate/ApplyFriction,
     Translate/Rotate and DebugDraw are assert(0) stubs marked FIXME implement, and the two protected sections
     are empty. Do not use it in new content.
[RU] idAFConstraint_CylindricalJoint: задуманный цилиндрический шарнир (2 степени свободы: сдвиг и вращение
     вдоль одной оси). В оригинальном коде Doom 3 класс только объявлен: конструктор, Evaluate/ApplyFriction,
     Translate/Rotate и DebugDraw — заглушки с assert(0) и пометкой FIXME implement, а защищённые секции пусты.
     Не используйте его в новом контенте.
*/
class idAFConstraint_CylindricalJoint : public idAFConstraint {

public:
	/*
	[EN] Constructor: declared for the cylindrical joint but in the original implementation it only calls assert(0)
	     with FIXME implement, so constructing it is unsupported (in debug builds it aborts before setting type or
	     sizes).
	[RU] Конструктор: объявлен для цилиндрического шарнира, но в оригинале содержит только assert(0) с пометкой
	     FIXME implement, поэтому создание не поддерживается (в отладочной сборке прерывается до установки типа и
	     размеров).

	@param name [EN] Constraint name (never stored in the stub).
	@param name [RU] Имя ограничения (в заглушке не сохраняется).
	@param body1 [EN] First body (never stored in the stub).
	@param body1 [RU] Первое тело (в заглушке не сохраняется).
	@param body2 [EN] Second body or NULL (never stored in the stub).
	@param body2 [RU] Второе тело или NULL (в заглушке не сохраняется).
	*/
							idAFConstraint_CylindricalJoint( const idStr &name, idAFBody *body1, idAFBody *body2 );
	/*
	[EN] DebugDraw: stub in the original implementation (assert(0), FIXME implement).
	[RU] DebugDraw: заглушка в оригинале (assert(0), FIXME implement).
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: stub in the original implementation (assert(0), FIXME implement).
	[RU] Translate: заглушка в оригинале (assert(0), FIXME implement).

	@param translation [EN] Translation vector (unused in the stub).
	@param translation [RU] Вектор переноса (не используется в заглушке).
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: stub in the original implementation (assert(0), FIXME implement).
	[RU] Rotate: заглушка в оригинале (assert(0), FIXME implement).

	@param rotation [EN] Rotation (unused in the stub).
	@param rotation [RU] Поворот (не используется в заглушке).
	*/
	virtual void			Rotate( const idRotation &rotation );

protected:

protected:
	/*
	[EN] Evaluate: stub in the original implementation (assert(0), FIXME implement).
	[RU] Evaluate: заглушка в оригинале (assert(0), FIXME implement).

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused in the stub).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется в заглушке).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: stub in the original implementation (assert(0), FIXME implement).
	[RU] ApplyFriction: заглушка в оригинале (assert(0), FIXME implement).

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused in the stub).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется в заглушке).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: a hinge (revolute or pin) joint allows 1 degree of freedom. It blocks
     all relative motion between body1 and body2 except rotation about the hinge axis.
[RU] Перевод исходного комментария: шарнир-петля (revolute или pin) допускает 1 степень свободы. Он запрещает
     всё относительное движение тел body1 и body2, кроме вращения вокруг оси шарнира.
*/
// hinge, revolute or pin joint which allows 1 degree of freedom
// constrains all motion of body1 relative to body2 except the rotation about the hinge axis
/*
[EN] idAFConstraint_Hinge: revolute hinge joint with 1 rotational degree of freedom and 5 constraint rows (3
     anchor position + 2 orientation rows keeping the hinge axes aligned). Used for elbows, knees, doors,
     wheels/steering pivots. It owns an optional cone limit (angular stop), an optional steering motor
     constraint, and a lazily created friction helper; the destructor frees them. It may be a primary
     constraint.
[RU] idAFConstraint_Hinge: вращательный шарнир с 1 степенью свободы и 5 строками ограничений (3 на совпадение
     якорей + 2 на совмещение осей шарнира). Используется для локтей, коленей, дверей, колёс/рулевых стоек.
     Владеет опциональным конусным лимитом (угловой упор), опциональным ограничением-мотором рулевого управления
     и лениво создаваемым помощником трения; деструктор освобождает их. Может быть первичным ограничением.
*/
class idAFConstraint_Hinge : public idAFConstraint {

public:
	/*
	[EN] Constructor: creates a hinge between body1 and body2, allocates 5 rows, clears limits/steering/friction,
	     enables primary solving with noCollision, and records initialAxis (body1 orientation relative to body2 at
	     construction) so GetAngle can measure rotation from the rest pose.
	[RU] Конструктор: создаёт шарнир между body1 и body2, выделяет 5 строк, обнуляет лимиты/рулевое/трение,
	     включает первичное решение с noCollision и запоминает initialAxis (ориентацию body1 относительно body2 при
	     создании), чтобы GetAngle измерял поворот от исходной позы.

	@param name [EN] Unique constraint name.
	@param name [RU] Уникальное имя ограничения.
	@param body1 [EN] First body (must not be NULL).
	@param body1 [RU] Первое тело (не NULL).
	@param body2 [EN] Second body or NULL for world/master.
	@param body2 [RU] Второе тело или NULL для мира/мастер-тела.
	*/
							idAFConstraint_Hinge( const idStr &name, idAFBody *body1, idAFBody *body2 );
	/*
	[EN] Destructor: deletes the owned cone limit, friction helper and steering constraint.
	[RU] Деструктор: удаляет принадлежащие объекту лимит-конус, помощник трения и ограничение рулевого управления.
	*/
							~idAFConstraint_Hinge( void );
	/*
	[EN] SetAnchor: sets the hinge pivot from a world position, storing anchor1 in body1 space and anchor2 in body2
	     space (or world if body2 is NULL) and updating an existing cone limit anchor.
	[RU] SetAnchor: задаёт ось шарнира по мировой точке, сохраняя anchor1 в пространстве body1 и anchor2 в
	     пространстве body2 (или мира при body2 == NULL) и обновляя якорь конусного лимита.

	@param worldPosition [EN] Pivot position in world coordinates.
	@param worldPosition [RU] Позиция оси шарнира в мировых координатах.
	*/
	void					SetAnchor( const idVec3 &worldPosition );
	/*
	[EN] GetAnchor: returns the hinge pivot in world space (anchor2 transformed by body2, or raw world anchor2).
	[RU] GetAnchor: возвращает ось шарнира в мировых координатах (anchor2 через body2 или чистый мировой anchor2).

	@return [EN] Pivot position in world space.
	@return [RU] Позиция шарнира в мировых координатах.
	*/
	idVec3					GetAnchor( void ) const;
	/*
	[EN] SetAxis: sets the hinge rotation axis from a world-space vector; the vector is normalized and stored as
	     axis1 in body1 space and axis2 in body2 space (or world).
	[RU] SetAxis: задаёт ось вращения шарнира мировым вектором; вектор нормализуется и хранится как axis1 в
	     пространстве body1 и axis2 в пространстве body2 (или мира).

	@param axis [EN] Hinge rotation axis direction in world space at call time.
	@param axis [RU] Направление оси вращения шарнира в мировых координатах на момент вызова.
	*/
	void					SetAxis( const idVec3 &axis );
	/*
	[EN] GetAxis: copies out the stored hinge axis in body1 space (a1) and in body2/world space (a2) without
	     transforming them to world coordinates.
	[RU] GetAxis: копирует сохранённую ось шарнира в пространстве body1 (a1) и в пространстве body2/мира (a2) без
	     преобразования в мировые координаты.

	@param a1 [EN] Output axis in body1 local space.
	@param a1 [RU] Выходная ось в локальном пространстве body1.
	@param a2 [EN] Output axis in body2 local space or world space if body2 is NULL.
	@param a2 [RU] Выходная ось в локальном пространстве body2 или в мире при body2 == NULL.
	*/
	void					GetAxis( idVec3 &a1, idVec3 &a2 ) const { a1 = axis1; a2 = axis2; }
	/*
	[EN] GetAxis: returns the current hinge axis direction in world space (axis2 transformed by body2, or raw axis2
	     for world).
	[RU] GetAxis: возвращает текущее направление оси шарнира в мировых координатах (axis2 через body2 или чистый
	     axis2 для мира).

	@return [EN] Hinge axis direction in world space.
	@return [RU] Направление оси шарнира в мировых координатах.
	*/
	idVec3					GetAxis( void ) const;
	/*
	[EN] SetNoLimit: deletes any cone limit, allowing the hinge to rotate freely through its full range.
	[RU] SetNoLimit: удаляет конусный лимит, позволяя шарниру свободно вращаться во всём диапазоне.
	*/
	void					SetNoLimit( void );
	/*
	[EN] SetLimit: creates or reconfigures a cone limit that keeps body1Axis (attached to body1) within coneAngle
	     around the given world axis relative to body2/world.
	[RU] SetLimit: создаёт или перенастраивает конусный лимит, удерживающий body1Axis (ось на body1) внутри угла
	     coneAngle вокруг заданной мировой оси относительно body2/мира.

	@param axis [EN] Cone center axis in world space at call time (converted to body2/world space).
	@param axis [RU] Центральная ось конуса в мировых координатах на момент вызова (переводится в пространство
	                 body2/мира).
	@param angle [EN] Cone opening angle in degrees.
	@param angle [RU] Угол раствора конуса в градусах.
	@param body1Axis [EN] Axis on body1 (world vector at call time) kept inside the cone.
	@param body1Axis [RU] Ось на body1 (мировой вектор на момент вызова), удерживаемая внутри конуса.
	*/
	void					SetLimit( const idVec3 &axis, const float angle, const idVec3 &body1Axis );
	/*
	[EN] SetLimitEpsilon: forwards a new LCP epsilon to the cone limit if one exists.
	[RU] SetLimitEpsilon: передаёт новый эпсилон LCP конусному лимиту, если он есть.

	@param e [EN] LCP epsilon for the limit row.
	@param e [RU] Эпсилон LCP для строки лимита.
	*/
	void					SetLimitEpsilon( const float e );
	/*
	[EN] GetAngle: returns the current hinge rotation angle in degrees, measured around the hinge axis relative to
	     the initialAxis captured in the constructor and signed by the rotation direction.
	[RU] GetAngle: возвращает текущий угол поворота шарнира в градусах, измеренный вокруг оси шарнира относительно
	     initialAxis из конструктора и со знаком направления поворота.

	@return [EN] Signed hinge angle in degrees.
	@return [RU] Знаковый угол шарнира в градусах.
	*/
	float					GetAngle( void ) const;
	/*
	[EN] SetSteerAngle: deletes any cone limit, lazily creates a HingeSteering frame constraint and sets the
	     desired hinge angle in degrees. The steering motor then drives the hinge towards this angle each frame.
	[RU] SetSteerAngle: удаляет конусный лимит, лениво создаёт frame-ограничение HingeSteering и задаёт желаемый
	     угол шарнира в градусах. Мотор рулевого управления ведёт шарнир к этому углу каждый кадр.

	@param degrees [EN] Target hinge angle in degrees relative to the initial orientation.
	@param degrees [RU] Целевой угол шарнира в градусах относительно начальной ориентации.
	*/
	void					SetSteerAngle( const float degrees );
	/*
	[EN] SetSteerSpeed: sets the maximum steering angular speed (degrees per second) on the steering constraint;
	     does nothing if SetSteerAngle was never called.
	[RU] SetSteerSpeed: задаёт максимальную угловую скорость рулевого управления (градусы в секунду) для
	     ограничения рулевого управления; ничего не делает, если SetSteerAngle не вызывался.

	@param speed [EN] Maximum steering speed in degrees per second (0 means unlimited in HingeSteering::Add).
	@param speed [RU] Максимальная скорость поворота в градусах в секунду (0 означает без ограничения в
	                  HingeSteering::Add).
	*/
	void					SetSteerSpeed( const float speed );
	/*
	[EN] SetFriction: sets the hinge friction coefficient (0 disables friction; scaled by joint friction scale and
	     overridable by af_forceFriction).
	[RU] SetFriction: задаёт коэффициент трения шарнира (0 отключает трение; масштабируется масштабом трения
	     шарниров и переопределяется af_forceFriction).

	@param f [EN] Hinge friction coefficient.
	@param f [RU] Коэффициент трения шарнира.
	*/
	void					SetFriction( const float f ) { friction = f; }
	/*
	[EN] GetFriction: returns the effective friction (af_forceFriction override or friction times physics joint
	     friction scale).
	[RU] GetFriction: возвращает эффективное трение (переопределение af_forceFriction или friction на масштаб
	     трения шарниров).

	@return [EN] Effective hinge friction coefficient.
	@return [RU] Эффективный коэффициент трения шарнира.
	*/
	float					GetFriction( void ) const;
	/*
	[EN] DebugDraw: draws the hinge axis cross at the anchor and, if af_showLimits is on, the cone limit.
	[RU] DebugDraw: рисует крест оси шарнира в якоре и, при включённом af_showLimits, конусный лимит.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] GetForce: calls the base implementation (force from Jacobian and multipliers); the original has a FIXME
	     that the limit force is not added yet.
	[RU] GetForce: вызывает базовую реализацию (сила по якобиану и множителям); в оригинале FIXME о том, что сила
	     лимита ещё не добавлена.

	@param body [EN] Body for which the force is requested.
	@param body [RU] Тело, для которого запрашивается сила.
	@param force [EN] Output spatial force.
	@param force [RU] Выходная пространственная сила.
	*/
	virtual void			GetForce( idAFBody *body, idVec6 &force );
	/*
	[EN] Translate: shifts the world anchor and cone limit when body2 is NULL.
	[RU] Translate: сдвигает мировой якорь и конусный лимит при body2 == NULL.

	@param translation [EN] World-space translation.
	@param translation [RU] Перенос в мировых координатах.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: rotates the world anchor, world hinge axis and cone limit when body2 is NULL.
	[RU] Rotate: поворачивает мировой якорь, мировую ось шарнира и конусный лимит при body2 == NULL.

	@param rotation [EN] World-space rotation.
	@param rotation [RU] Поворот в мировых координатах.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] GetCenter: returns body1's current world hinge anchor.
	[RU] GetCenter: возвращает текущий мировой якорь шарнира на body1.

	@param center [EN] Output world-space point.
	@param center [RU] Выходная точка в мировых координатах.
	*/
	virtual void			GetCenter( idVec3 &center );
	/*
	[EN] Save: writes anchors, axes, initialAxis, friction and the cone/steering settings to the save game.
	[RU] Save: записывает якоря, оси, initialAxis, трение и настройки конуса/рулевого управления в сохранение.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads anchors, axes, initialAxis, friction and limit/steering state, recreating owned helper
	     constraints.
	[RU] Restore: читает якоря, оси, initialAxis, трение и состояние лимита/рулевого управления, пересоздавая
	     принадлежащие ограничения.

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] anchor1: hinge pivot in body1 local space.
	[RU] anchor1: ось шарнира в локальном пространстве body1.
	*/
	idVec3					anchor1;					// anchor in body1 space
	/*
	[EN] anchor2: hinge pivot in body2 local space, or world-space pivot if body2 is NULL.
	[RU] anchor2: ось шарнира в локальном пространстве body2 или мировая позиция при body2 == NULL.
	*/
	idVec3					anchor2;					// anchor in body2 space
	/*
	[EN] axis1: hinge rotation axis in body1 local space.
	[RU] axis1: ось вращения шарнира в локальном пространстве body1.
	*/
	idVec3					axis1;						// axis in body1 space
	/*
	[EN] axis2: hinge rotation axis in body2 local space (or world space if body2 is NULL).
	[RU] axis2: ось вращения шарнира в локальном пространстве body2 (или в мире при body2 == NULL).
	*/
	idVec3					axis2;						// axis in body2 space
	/*
	[EN] initialAxis: body1 orientation relative to body2 (or world) at construction; GetAngle measures rotation
	     from this reference so 0 degrees means the initial pose.
	[RU] initialAxis: ориентация body1 относительно body2 (или мира) при создании; GetAngle отсчитывает поворот от
	     этого состояния, так что 0 градусов — исходная поза.
	*/
	idMat3					initialAxis;				// initial axis of body1 relative to body2
	/*
	[EN] friction: hinge friction coefficient before global scaling.
	[RU] friction: коэффициент трения шарнира до глобального масштабирования.
	*/
	float					friction;					// hinge friction
	/*
	[EN] coneLimit: owned optional angular stop (NULL if none); freed in the destructor and removed by
	     SetSteerAngle/SetNoLimit.
	[RU] coneLimit: принадлежащий объекту опциональный угловой упор (NULL если нет); освобождается деструктором и
	     удаляется в SetSteerAngle/SetNoLimit.
	*/
	idAFConstraint_ConeLimit *coneLimit;				// cone limit
	/*
	[EN] steering: owned optional steering motor constraint (NULL if no target angle was set); drives the hinge
	     towards steerAngle as a frame constraint.
	[RU] steering: принадлежащее объекту опциональное ограничение-мотор рулевого управления (NULL если целевой угол
	     не задан); ведёт шарнир к steerAngle как frame-ограничение.
	*/
	idAFConstraint_HingeSteering *steering;				// steering
	/*
	[EN] fc: lazily created owned friction helper used when impulse friction is disabled.
	[RU] fc: лениво создаваемый принадлежащий помощник трения, используемый когда импульсное трение отключено.
	*/
	idAFConstraint_HingeFriction *fc;					// friction constraint

protected:
	/*
	[EN] Evaluate: builds 5 rows (3 keeping anchors together, 2 keeping the hinge axes aligned using vectors
	     perpendicular to the axis); if steering exists it adds the steering frame constraint, otherwise the cone
	     limit.
	[RU] Evaluate: строит 5 строк (3 на совпадение якорей и 2 на совмещение осей шарнира через векторы,
	     перпендикулярные оси); если есть steering, добавляет его frame-ограничение, иначе конусный лимит.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: damps relative angular velocity around the hinge axis (impulse friction when enabled,
	     otherwise lazily creates fc and adds its one friction row).
	[RU] ApplyFriction: гасит относительную угловую скорость вокруг оси шарнира (импульсное трение при включении,
	     иначе лениво создаёт fc и добавляет одну строку трения).

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: friction helper for the hinge joint.
[RU] Перевод исходного комментария: вспомогательное ограничение трения для шарнира-петли.
*/
// hinge joint friction
/*
[EN] idAFConstraint_HingeFriction: temporary frame constraint adding 1 angular friction row along the hinge
     axis. Bounds are +/- hinge friction times the magnitude of the hinge multiplier (Coulomb-like friction
     proportional to joint load). Owned by the hinge.
[RU] idAFConstraint_HingeFriction: временное frame-ограничение, добавляющее 1 строку углового трения вдоль оси
     шарнира. Границы +/- трение шарнира на длину вектора множителей шарнира (кулоновское трение,
     пропорциональное нагрузке в шарнире). Принадлежит шарниру.
*/
class idAFConstraint_HingeFriction : public idAFConstraint {

public:
	/*
	[EN] Constructor: sets type CONSTRAINT_FRICTION, name hingeFriction, 1 row, non-primary frame constraint.
	[RU] Конструктор: ставит тип CONSTRAINT_FRICTION, имя hingeFriction, 1 строку и признак непревичного
	     frame-ограничения.
	*/
							idAFConstraint_HingeFriction( void );
	/*
	[EN] Setup: binds the helper to its hinge and copies body1/body2 from it; the angular row itself is built in
	     Add().
	[RU] Setup: привязывает помощник к шарниру и копирует из него body1/body2; сама угловая строка строится в
	     Add().

	@param cc [EN] Hinge joint being damped.
	@param cc [RU] Шарнир-петля, который гасится.
	*/
	void					Setup( idAFConstraint_Hinge *cc );
	/*
	[EN] Add: if hinge friction times multiplier magnitude is non-zero, sets bounds +/-f, builds one angular row
	     along the hinge axis and registers itself as a frame constraint.
	[RU] Add: если трение шарнира на длину множителей не равно нулю, задаёт границы +/-f, строит одну угловую
	     строку вдоль оси шарнира и регистрирует себя как frame-ограничение.

	@param phys [EN] Owning physics object.
	@param phys [RU] Владеющий физический объект.
	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	@return [EN] True if the friction row was added, false if friction is zero.
	@return [RU] Истина, если строка трения добавлена; ложь, если трение равно нулю.
	*/
	bool					Add( idPhysics_AF *phys, float invTimeStep );
	/*
	[EN] Translate: empty no-op; the row is rebuilt each frame in world space.
	[RU] Translate: пустая функция; строка пересобирается каждый кадр в мировых координатах.

	@param translation [EN] World-space translation (ignored).
	@param translation [RU] Перенос в мировых координатах (игнорируется).
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: empty no-op; the row is rebuilt each frame in world space.
	[RU] Rotate: пустая функция; строка пересобирается каждый кадр в мировых координатах.

	@param rotation [EN] World-space rotation (ignored).
	@param rotation [RU] Поворот в мировых координатах (игнорируется).
	*/
	virtual void			Rotate( const idRotation &rotation );

protected:
	/*
	[EN] hinge: the hinge joint this friction helper belongs to (not owned).
	[RU] hinge: шарнир-петля, которому принадлежит помощник трения (не владеется).
	*/
	idAFConstraint_Hinge *	hinge;						// hinge

protected:
	/*
	[EN] Evaluate: no-op; the friction row is produced in Add().
	[RU] Evaluate: пустая функция; строка трения создаётся в Add().

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op; friction is enforced by the LCP row.
	[RU] ApplyFriction: пустая функция; трение обеспечивается строкой LCP.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: constrains two bodies connected by a hinge to reach a specified
     relative orientation (a steering motor).
[RU] Перевод исходного комментария: заставляет два тела, соединённые шарниром-петлёй, прийти к заданной
     относительной ориентации (мотор рулевого управления).
*/
// constrains two bodies attached to each other with a hinge to get a specified relative orientation
/*
[EN] idAFConstraint_HingeSteering: temporary frame constraint that acts as a position-controlled motor for a
     hinge. Every frame Add() computes the angular error between the desired steerAngle and the hinge's current
     GetAngle(), limits the approach speed by steerSpeed and adds 1 angular row that drives the hinge to the
     target. Created and owned by idAFConstraint_Hinge::SetSteerAngle(). Quirk: its constructor names it
     hingeFriction (copy-paste from HingeFriction in the original), and the stored epsilon is serialized but not
     used by Add().
[RU] idAFConstraint_HingeSteering: временное frame-ограничение, работающее как мотор с управлением по положению
     для шарнира. Каждый кадр Add() вычисляет угловую ошибку между желаемым steerAngle и текущим GetAngle(),
     ограничивает скорость подхода величиной steerSpeed и добавляет 1 угловую строку, ведущую шарнир к цели.
     Создаётся и принадлежит idAFConstraint_Hinge::SetSteerAngle(). Особенность: конструктор в оригинале
     называет его hingeFriction (копипаста из HingeFriction), а сохранённый epsilon сериализуется, но в Add() не
     используется.
*/
class idAFConstraint_HingeSteering : public idAFConstraint {

public:
	/*
	[EN] Constructor: sets type CONSTRAINT_HINGESTEERING, allocates 1 row, marks it as a non-primary frame
	     constraint, zeroes steerSpeed and sets epsilon to LCP_EPSILON. In the original it sets name to
	     hingeFriction (apparent copy-paste bug, kept as-is).
	[RU] Конструктор: ставит тип CONSTRAINT_HINGESTEERING, выделяет 1 строку, помечает как непревичное
	     frame-ограничение, обнуляет steerSpeed и задаёт epsilon = LCP_EPSILON. В оригинале имя равно hingeFriction
	     (похоже на копипасту, оставлено как есть).
	*/
							idAFConstraint_HingeSteering( void );
	/*
	[EN] Setup: binds this steering constraint to the hinge and copies its body1/body2.
	[RU] Setup: привязывает ограничение рулевого управления к шарниру и копирует его body1/body2.

	@param cc [EN] Hinge to steer.
	@param cc [RU] Шарнир, которым управляют.
	*/
	void					Setup( idAFConstraint_Hinge *cc );
	/*
	[EN] SetSteerAngle: sets the desired hinge angle in degrees relative to the hinge's initial pose.
	[RU] SetSteerAngle: задаёт желаемый угол шарнира в градусах относительно его начальной позы.

	@param degrees [EN] Target angle in degrees.
	@param degrees [RU] Целевой угол в градусах.
	*/
	void					SetSteerAngle( const float degrees ) { steerAngle = degrees; }
	/*
	[EN] SetSteerSpeed: sets the maximum angular speed in degrees per second used to limit the steering error per
	     frame (0 means unlimited).
	[RU] SetSteerSpeed: задаёт максимальную угловую скорость в градусах в секунду для ограничения ошибки поворота
	     за кадр (0 — без ограничения).

	@param speed [EN] Maximum steering speed in degrees per second.
	@param speed [RU] Максимальная скорость поворота в градусах в секунду.
	*/
	void					SetSteerSpeed( const float speed ) { steerSpeed = speed; }
	/*
	[EN] SetEpsilon: stores the LCP epsilon for this steering constraint; in the original Add() does not actually
	     copy it into the row epsilon, so it only affects save/restore state.
	[RU] SetEpsilon: сохраняет эпсилон LCP для ограничения рулевого управления; в оригинале Add() не переносит его
	     в эпсилон строки, так что значение влияет только на сохранение/загрузку.

	@param e [EN] LCP epsilon value.
	@param e [RU] Значение эпсилона LCP.
	*/
	void					SetEpsilon( const float e ) { epsilon = e; }
	/*
	[EN] Add: computes the angular error steerAngle - hinge angle, clamps it to +/-steerSpeed when steerSpeed is
	     non-zero, converts it to a target angular velocity in c1 and registers one angular row along the hinge
	     axis as a frame constraint.
	[RU] Add: вычисляет угловую ошибку steerAngle - угол шарнира, ограничивает её +/-steerSpeed при ненулевом
	     steerSpeed, переводит в целевую угловую скорость в c1 и регистрирует одну угловую строку вдоль оси шарнира
	     как frame-ограничение.

	@param phys [EN] Owning physics object.
	@param phys [RU] Владеющий физический объект.
	@param invTimeStep [EN] 1 / timeStep in 1/seconds; converts the angle error to angular velocity.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду; переводит ошибку угла в угловую скорость.
	@return [EN] Always true in the original implementation.
	@return [RU] Всегда истина в оригинальной реализации.
	*/
	bool					Add( idPhysics_AF *phys, float invTimeStep );
	/*
	[EN] Translate: empty no-op; the steering row depends only on the hinge axis and angle.
	[RU] Translate: пустая функция; строка рулевого управления зависит только от оси и угла шарнира.

	@param translation [EN] World-space translation (ignored).
	@param translation [RU] Перенос в мировых координатах (игнорируется).
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: empty no-op; the steering row is rebuilt from the world hinge axis each frame.
	[RU] Rotate: пустая функция; строка рулевого управления пересобирается из мировой оси шарнира каждый кадр.

	@param rotation [EN] World-space rotation (ignored).
	@param rotation [RU] Поворот в мировых координатах (игнорируется).
	*/
	virtual void			Rotate( const idRotation &rotation );

	/*
	[EN] Save: writes only steerAngle, steerSpeed and epsilon (the hinge pointer and body pointers are not
	     serialized by this helper).
	[RU] Save: записывает только steerAngle, steerSpeed и epsilon (указатель на шарнир и указатели тел этим
	     помощником не сериализуются).

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads steerAngle, steerSpeed and epsilon back; the hinge sets body1/body2 already in its own
	     Restore().
	[RU] Restore: читает steerAngle, steerSpeed и epsilon обратно; body1/body2 уже задаются самим шарниром в его
	     Restore().

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] hinge: the hinge being steered (not owned).
	[RU] hinge: шарнир, которым управляют (не владеется).
	*/
	idAFConstraint_Hinge *	hinge;						// hinge
	/*
	[EN] steerAngle: desired hinge angle in degrees relative to the initial hinge pose.
	[RU] steerAngle: желаемый угол шарнира в градусах относительно начальной позы.
	*/
	float					steerAngle;					// desired steer angle in degrees
	/*
	[EN] steerSpeed: maximum steering angular speed in degrees per second (0 = unlimited).
	[RU] steerSpeed: максимальная угловая скорость поворота в градусах в секунду (0 = без ограничения).
	*/
	float					steerSpeed;					// steer speed
	/*
	[EN] epsilon: LCP epsilon value stored for serialization; unused by Add() in the original implementation.
	[RU] epsilon: значение эпсилона LCP, хранимое для сериализации; в оригинале не используется в Add().
	*/
	float					epsilon;					// lcp epsilon

protected:
	/*
	[EN] Evaluate: no-op; the steering row is created in Add().
	[RU] Evaluate: пустая функция; строка рулевого управления создаётся в Add().

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op; steering is a constraint, not friction.
	[RU] ApplyFriction: пустая функция; рулевое управление — это ограничение, а не трение.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: a slider (prismatic or translational) constraint allows 1 degree of
     freedom. It keeps body1 on a line relative to body2 and also fixes the orientation relative to body2, so
     only translation along the axis remains.
[RU] Перевод исходного комментария: ползунковое (призматическое, поступательное) ограничение допускает 1 степень
     свободы. Оно удерживает body1 на прямой относительно body2 и фиксирует ориентацию относительно body2,
     оставляя только сдвиг вдоль оси.
*/
// slider, prismatic or translational constraint which allows 1 degree of freedom
// constrains body1 to lie on a line relative to body2, the orientation is also fixed relative to body2
/*
[EN] idAFConstraint_Slider: prismatic joint with 1 translational degree of freedom and 5 constraint rows (3
     rotation rows + 2 rows projecting out the two directions perpendicular to the slide axis). Used for
     pistons, sliders or drawer-like mechanisms. It may be a primary constraint (allowPrimary, noCollision). Its
     constructor snapshots the current offset and relative orientation as the rest pose; SetAxis() must be
     called to define the slide axis.
[RU] idAFConstraint_Slider: призматический шарнир с 1 поступательной степенью свободы и 5 строками ограничений
     (3 вращательные + 2 строки, убирающие два направления, перпендикулярные оси скольжения). Используется для
     поршней, ползунков, выдвижных механизмов. Может быть первичным ограничением (allowPrimary, noCollision).
     Конструктор запоминает текущие смещение и относительную ориентацию как исходную позу; для задания оси
     скольжения нужно вызвать SetAxis().
*/
class idAFConstraint_Slider : public idAFConstraint {

public:
	/*
	[EN] Constructor: creates a slider between body1 and body2, allocates 5 rows, enables primary solving and
	     noCollision, and records the current offset and relative orientation from the bodies' world poses.
	[RU] Конструктор: создаёт ползунковый шарнир body1 и body2, выделяет 5 строк, включает первичное решение и
	     noCollision и запоминает текущие смещение и относительную ориентацию из мировых поз тел.

	@param name [EN] Unique constraint name.
	@param name [RU] Уникальное имя ограничения.
	@param body1 [EN] First body (must not be NULL).
	@param body1 [RU] Первое тело (не NULL).
	@param body2 [EN] Second body or NULL for world/master.
	@param body2 [RU] Второе тело или NULL для мира/мастер-тела.
	*/
							idAFConstraint_Slider( const idStr &name, idAFBody *body1, idAFBody *body2 );
	/*
	[EN] SetAxis: defines the sliding axis from a world-space vector at call time; it is normalized and stored in
	     body2 space (or world if body2 is NULL).
	[RU] SetAxis: задаёт ось скольжения из мирового вектора на момент вызова; он нормализуется и хранится в
	     пространстве body2 (или мира при body2 == NULL).

	@param ax [EN] Slide axis direction in world space.
	@param ax [RU] Направление оси скольжения в мировых координатах.
	*/
	void					SetAxis( const idVec3 &ax );
	/*
	[EN] DebugDraw: draws a green line from body1 toward body2/world representing the slide axis at the current
	     offset.
	[RU] DebugDraw: рисует зелёную линию от body1 к body2/миру, показывающую ось скольжения в текущем смещении.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: shifts the stored world offset when body2 is NULL.
	[RU] Translate: сдвигает сохранённое мировое смещение при body2 == NULL.

	@param translation [EN] World-space translation.
	@param translation [RU] Перенос в мировых координатах.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: rotates the stored world offset when body2 is NULL.
	[RU] Rotate: поворачивает сохранённое мировое смещение при body2 == NULL.

	@param rotation [EN] World-space rotation.
	@param rotation [RU] Поворот в мировых координатах.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] GetCenter: outputs the offset vector from body1's origin to the slider line point (body2/world position
	     plus offset).
	[RU] GetCenter: выдаёт вектор от начала body1 к точке на линии ползунка (позиция body2/мира плюс offset).

	@param center [EN] Output offset/center point.
	@param center [RU] Выходная точка смещения/центра.
	*/
	virtual void			GetCenter( idVec3 &center );
	/*
	[EN] Save: writes the slide axis, offset and relative orientation.
	[RU] Save: записывает ось скольжения, смещение и относительную ориентацию.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads the slide axis, offset and relative orientation back.
	[RU] Restore: читает ось скольжения, смещение и относительную ориентацию обратно.

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] axis: normalized slide axis stored in body2 space, or world space when body2 is NULL.
	[RU] axis: нормализованная ось скольжения в пространстве body2 или в мире при body2 == NULL.
	*/
	idVec3					axis;						// axis along which body1 slides in body2 space
	/*
	[EN] offset: position of the slider reference point relative to body2 (body-local), or world position when
	     body2 is NULL.
	[RU] offset: положение опорной точки ползунка относительно body2 (локально в body2) или мировая позиция при
	     body2 == NULL.
	*/
	idVec3					offset;						// offset of body1 relative to body2
	/*
	[EN] relAxis: fixed orientation of body1 relative to body2 (or world) that the joint enforces.
	[RU] relAxis: фиксированная ориентация body1 относительно body2 (или мира), которую удерживает шарнир.
	*/
	idMat3					relAxis;					// rotation of body1 relative to body2

protected:
	/*
	[EN] Evaluate: builds 5 rows fixing the relative orientation and keeping body1 on the slide line (eliminating
	     the two perpendicular directions); the along-axis motion stays free.
	[RU] Evaluate: строит 5 строк, фиксирующих относительную ориентацию и удерживающих body1 на линии скольжения
	     (убираются два перпендикулярных направления); движение вдоль оси остаётся свободным.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op; the slider in the original implements no friction along its axis.
	[RU] ApplyFriction: пустая функция; в оригинале ползунок не реализует трение вдоль оси.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: a line constraint allows 4 degrees of freedom. It keeps body1 on a
     line relative to body2 and does not restrict orientation.
[RU] Перевод исходного комментария: ограничение-линия допускает 4 степени свободы. Оно удерживает body1 на
     прямой относительно body2 и не ограничивает ориентацию.
*/
// line constraint which allows 4 degrees of freedom
// constrains body1 to lie on a line relative to body2, does not constrain the orientation.
/*
[EN] idAFConstraint_Line: intended line limit (2 constraint rows, 4 degrees of freedom). Not implemented in the
     original Doom 3 source: the constructor and every method are assert(0) FIXME stubs, and the class has no
     data members. Do not use it in new content.
[RU] idAFConstraint_Line: задуманное ограничение-линия (2 строки, 4 степени свободы). В оригинальном коде Doom 3
     не реализовано: конструктор и все методы — заглушки с assert(0) и FIXME, своих полей у класса нет. Не
     используйте в новом контенте.
*/
class idAFConstraint_Line : public idAFConstraint {

public:
	/*
	[EN] Constructor: unimplemented original stub (assert(0), FIXME implement).
	[RU] Конструктор: нереализованная заглушка оригинала (assert(0), FIXME implement).

	@param name [EN] Constraint name (unused in the stub).
	@param name [RU] Имя ограничения (не используется в заглушке).
	@param body1 [EN] First body (unused in the stub).
	@param body1 [RU] Первое тело (не используется в заглушке).
	@param body2 [EN] Second body or NULL (unused in the stub).
	@param body2 [RU] Второе тело или NULL (не используется в заглушке).
	*/
							idAFConstraint_Line( const idStr &name, idAFBody *body1, idAFBody *body2 );
	/*
	[EN] DebugDraw: unimplemented original stub (assert(0), FIXME implement).
	[RU] DebugDraw: нереализованная заглушка оригинала (assert(0), FIXME implement).
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: unimplemented original stub (assert(0), FIXME implement).
	[RU] Translate: нереализованная заглушка оригинала (assert(0), FIXME implement).

	@param translation [EN] World-space translation (unused in the stub).
	@param translation [RU] Перенос в мировых координатах (не используется в заглушке).
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: unimplemented original stub (assert(0), FIXME implement).
	[RU] Rotate: нереализованная заглушка оригинала (assert(0), FIXME implement).

	@param rotation [EN] World-space rotation (unused in the stub).
	@param rotation [RU] Поворот в мировых координатах (не используется в заглушке).
	*/
	virtual void			Rotate( const idRotation &rotation );

protected:

protected:
	/*
	[EN] Evaluate: unimplemented original stub (assert(0), FIXME implement).
	[RU] Evaluate: нереализованная заглушка оригинала (assert(0), FIXME implement).

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused in the stub).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется в заглушке).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: unimplemented original stub (assert(0), FIXME implement).
	[RU] ApplyFriction: нереализованная заглушка оригинала (assert(0), FIXME implement).

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused in the stub).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется в заглушке).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: a plane constraint allows 5 degrees of freedom. It keeps a point of
     body1 in a plane relative to body2 and does not restrict orientation.
[RU] Перевод исходного комментария: ограничение-плоскость допускает 5 степеней свободы. Оно удерживает точку
     body1 в плоскости относительно body2 и не ограничивает ориентацию.
*/
// plane constraint which allows 5 degrees of freedom
// constrains body1 to lie in a plane relative to body2, does not constrain the orientation.
/*
[EN] idAFConstraint_Plane: one-sided/equality plane constraint with 5 degrees of freedom and 1 constraint row,
     keeping an anchor point of body1 on a plane fixed in body2 (or the world). Typical for sliding on a floor
     or wall; orientation stays free. May be solved as a primary constraint (allowPrimary, noCollision).
[RU] idAFConstraint_Plane: ограничение-плоскость с 5 степенями свободы и 1 строкой, удерживающее якорную точку
     body1 в плоскости, закреплённой в body2 (или мире). Типично для скольжения по полу или стене; ориентация
     свободна. Может решаться как первичное ограничение (allowPrimary, noCollision).
*/
class idAFConstraint_Plane : public idAFConstraint {

public:
	/*
	[EN] Constructor: creates a plane constraint between body1 and body2, allocates 1 row, enables primary solving
	     with noCollision. The plane itself must be configured with SetPlane().
	[RU] Конструктор: создаёт ограничение-плоскость между body1 и body2, выделяет 1 строку, включает первичное
	     решение с noCollision. Сама плоскость задаётся через SetPlane().

	@param name [EN] Unique constraint name.
	@param name [RU] Уникальное имя ограничения.
	@param body1 [EN] First body (must not be NULL).
	@param body1 [RU] Первое тело (не NULL).
	@param body2 [EN] Second body or NULL for world/master.
	@param body2 [RU] Второе тело или NULL для мира/мастер-тела.
	*/
							idAFConstraint_Plane( const idStr &name, idAFBody *body1, idAFBody *body2 );
	/*
	[EN] SetPlane: defines the constraint plane from a world-space normal and a world-space anchor point at call
	     time. anchor is stored relative to both bodies (anchor1, anchor2) and the normal is stored in body2/world
	     space.
	[RU] SetPlane: задаёт плоскость ограничения по мировым нормали и точке-якорю на момент вызова. Точка
	     сохраняется относительно обоих тел (anchor1, anchor2), а нормаль — в пространстве body2/мира.

	@param normal [EN] Plane normal in world space at call time (normalization is left to the caller).
	@param normal [RU] Нормаль плоскости в мировых координатах на момент вызова (нормализацию выполняет вызывающий
	                   код).
	@param anchor [EN] A point lying on the plane in world space at call time.
	@param anchor [RU] Точка на плоскости в мировых координатах на момент вызова.
	*/
	void					SetPlane( const idVec3 &normal, const idVec3 &anchor );
	/*
	[EN] DebugDraw: draws a small cross and the normal arrow at body1's current anchor point to visualize the
	     plane.
	[RU] DebugDraw: рисует небольшой крест и стрелку нормали в текущей якорной точке body1, показывая плоскость.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: shifts the world anchor when body2 is NULL.
	[RU] Translate: сдвигает мировой якорь при body2 == NULL.

	@param translation [EN] World-space translation.
	@param translation [RU] Перенос в мировых координатах.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: rotates the world anchor and plane normal when body2 is NULL.
	[RU] Rotate: поворачивает мировой якорь и нормаль плоскости при body2 == NULL.

	@param rotation [EN] World-space rotation.
	@param rotation [RU] Поворот в мировых координатах.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] Save: writes both anchors and the plane normal.
	[RU] Save: записывает оба якоря и нормаль плоскости.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads both anchors and the plane normal back.
	[RU] Restore: читает оба якоря и нормаль плоскости обратно.

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] anchor1: point on the plane expressed in body1 local space (its world position moves with body1 and is
	     projected onto the plane).
	[RU] anchor1: точка на плоскости в локальном пространстве body1 (её мировая позиция движется с body1 и
	     проецируется на плоскость).
	*/
	idVec3					anchor1;					// anchor in body1 space
	/*
	[EN] anchor2: point on the plane in body2 local space, or the world-space plane point when body2 is NULL.
	[RU] anchor2: точка на плоскости в локальном пространстве body2 или мировая точка плоскости при body2 == NULL.
	*/
	idVec3					anchor2;					// anchor in body2 space
	/*
	[EN] planeNormal: unit normal of the plane in body2 space, or world space if body2 is NULL.
	[RU] planeNormal: единичная нормаль плоскости в пространстве body2 или в мире при body2 == NULL.
	*/
	idVec3					planeNormal;				// plane normal in body2 space

protected:
	/*
	[EN] Evaluate: builds 1 row that drives the distance (anchor1 - anchor2) along planeNormal to zero, using a
	     clamped error correction; body1's orientation is untouched.
	[RU] Evaluate: строит 1 строку, сводящую расстояние (anchor1 - anchor2) вдоль planeNormal к нулю с зажатой
	     поправкой; ориентация body1 не затрагивается.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op for the plane constraint in the original.
	[RU] ApplyFriction: пустая функция для ограничения-плоскости в оригинале.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: a spring constraint allows 6 or 5 degrees of freedom depending on the
     spring limits. It pulls body1 relative to body2 with a spring.
[RU] Перевод исходного комментария: пружинное ограничение допускает 6 или 5 степеней свободы в зависимости от
     лимитов пружины. Оно тянет body1 относительно body2 с помощью пружины.
*/
// spring constraint which allows 6 or 5 degrees of freedom based on the spring limits
// constrains body1 relative to body2 with a spring
/*
[EN] idAFConstraint_Spring: soft spring-damper between an anchor on body1 and an anchor on body2 (or
     world/master when body2 is NULL). Unlike rigid joints it applies forces directly during Evaluate()
     (quadratic spring force when stretched/compressed plus velocity damping), and optionally adds one auxiliary
     limit row when the length leaves [minLength, maxLength] (minLength always checked; maxLength only when >
     0). allowPrimary is false, so it is always auxiliary. Default coefficients are 1 and rest length 0.
[RU] idAFConstraint_Spring: мягкая пружина с демпфером между якорем на body1 и якорем на body2 (или
     мире/мастер-теле при body2 == NULL). В отличие от жёстких шарниров она прикладывает силы напрямую в
     Evaluate() (квадратичная сила пружины при растяжении/сжатии плюс демпфирование по скорости), а при выходе
     длины за [minLength, maxLength] добавляет одну вспомогательную строку лимита (minLength проверяется всегда;
     maxLength — только если > 0). allowPrimary = false, поэтому пружина всегда вспомогательная. Коэффициенты по
     умолчанию 1, длина покоя 0.
*/
class idAFConstraint_Spring : public idAFConstraint {

public:
	/*
	[EN] Constructor: creates a spring between body1 and body2, allocates 1 row, disables primary solving, and
	     initializes kstretch/kcompress/damping to 1 while restLength/minLength/maxLength start at 0.
	[RU] Конструктор: создаёт пружину между body1 и body2, выделяет 1 строку, отключает первичное решение и задаёт
	     kstretch/kcompress/damping равными 1, а restLength/minLength/maxLength — нулями.

	@param name [EN] Unique constraint name.
	@param name [RU] Уникальное имя ограничения.
	@param body1 [EN] First body (must not be NULL).
	@param body1 [RU] Первое тело (не NULL).
	@param body2 [EN] Second body or NULL for world/master.
	@param body2 [RU] Второе тело или NULL для мира/мастер-тела.
	*/
							idAFConstraint_Spring( const idStr &name, idAFBody *body1, idAFBody *body2 );
	/*
	[EN] SetAnchor: places the two spring endpoints from world-space positions at call time, converting anchor1
	     into body1 space and anchor2 into body2 space (or storing it directly as a world position when body2 is
	     NULL).
	[RU] SetAnchor: задаёт концы пружины по мировым точкам на момент вызова, переводя anchor1 в пространство body1
	     и anchor2 в пространство body2 (или сохраняя мировую точку напрямую при body2 == NULL).

	@param worldAnchor1 [EN] Spring endpoint attached to body1 in world space.
	@param worldAnchor1 [RU] Конец пружины на body1 в мировых координатах.
	@param worldAnchor2 [EN] Spring endpoint attached to body2/world in world space.
	@param worldAnchor2 [RU] Конец пружины на body2/мире в мировых координатах.
	*/
	void					SetAnchor( const idVec3 &worldAnchor1, const idVec3 &worldAnchor2 );
	/*
	[EN] SetSpring: configures the spring constants and rest length. stretch and compress must be >= 0 and act as
	     stiffness when the spring is stretched or compressed respectively; damping scales the velocity-dependent
	     force; restLength is the natural length in Doom units.
	[RU] SetSpring: задаёт коэффициенты пружины и длину покоя. stretch и compress должны быть >= 0 и задают
	     жёсткость при растяжении и сжатии соответственно; damping масштабирует силу, зависящую от скорости;
	     restLength — естественная длина в юнитах Doom.

	@param stretch [EN] Stiffness when length > restLength (>= 0; 0 disables stretch force).
	@param stretch [RU] Жёсткость при длине > restLength (>= 0; 0 отключает силу растяжения).
	@param compress [EN] Stiffness when length < restLength (>= 0; 0 disables compression force).
	@param compress [RU] Жёсткость при длине < restLength (>= 0; 0 отключает силу сжатия).
	@param damping [EN] Damping factor applied along the spring axis.
	@param damping [RU] Коэффициент демпфирования вдоль оси пружины.
	@param restLength [EN] Natural (rest) length of the spring in world units.
	@param restLength [RU] Естественная (равновесная) длина пружины в мировых юнитах.
	*/
	void					SetSpring( const float stretch, const float compress, const float damping, const float restLength );
	/*
	[EN] SetLimit: sets hard length limits for the spring; both must be >= 0 and maxLength >= minLength. A
	     maxLength of 0 means no upper limit; minLength is always compared in Evaluate().
	[RU] SetLimit: задаёт жёсткие ограничения длины пружины; оба >= 0 и maxLength >= minLength. maxLength = 0
	     означает отсутствие верхнего лимита; minLength проверяется в Evaluate() всегда.

	@param minLength [EN] Minimum allowed spring length in world units.
	@param minLength [RU] Минимальная допустимая длина пружины в мировых юнитах.
	@param maxLength [EN] Maximum allowed spring length in world units (0 = unlimited).
	@param maxLength [RU] Максимальная допустимая длина пружины в мировых юнитах (0 = без ограничения).
	*/
	void					SetLimit( const float minLength, const float maxLength );
	/*
	[EN] DebugDraw: draws the spring line, rest-length marker circles and (when set) min (blue) and max (red)
	     length circles.
	[RU] DebugDraw: рисует линию пружины, окружности длины покоя и (если заданы) окружности минимальной (синей) и
	     максимальной (красной) длины.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: shifts the world anchor2 when body2 is NULL.
	[RU] Translate: сдвигает мировой anchor2 при body2 == NULL.

	@param translation [EN] World-space translation.
	@param translation [RU] Перенос в мировых координатах.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: rotates the world anchor2 when body2 is NULL.
	[RU] Rotate: поворачивает мировой anchor2 при body2 == NULL.

	@param rotation [EN] World-space rotation.
	@param rotation [RU] Поворот в мировых координатах.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] GetCenter: returns the midpoint between the two spring endpoints in world space.
	[RU] GetCenter: возвращает середину между двумя концами пружины в мировых координатах.

	@param center [EN] Output world-space midpoint.
	@param center [RU] Выходная середина в мировых координатах.
	*/
	virtual void			GetCenter( idVec3 &center );
	/*
	[EN] Save: writes anchors, spring constants, rest length and min/max limits.
	[RU] Save: записывает якоря, коэффициенты пружины, длину покоя и лимиты min/max.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads anchors, spring constants, rest length and limits back.
	[RU] Restore: читает якоря, коэффициенты пружины, длину покоя и лимиты обратно.

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] anchor1: first spring endpoint in body1 local space.
	[RU] anchor1: первый конец пружины в локальном пространстве body1.
	*/
	idVec3					anchor1;					// anchor in body1 space
	/*
	[EN] anchor2: second spring endpoint in body2 local space, or world-space endpoint if body2 is NULL.
	[RU] anchor2: второй конец пружины в локальном пространстве body2 или мировой конец при body2 == NULL.
	*/
	idVec3					anchor2;					// anchor in body2 space
	/*
	[EN] kstretch: spring stiffness used when the spring is longer than restLength (force grows with squared
	     stretch).
	[RU] kstretch: жёсткость пружины при растяжении сильнее restLength (сила растёт как квадрат растяжения).
	*/
	float					kstretch;					// spring constant when stretched
	/*
	[EN] kcompress: spring stiffness used when the spring is shorter than restLength (compression).
	[RU] kcompress: жёсткость пружины при сжатии короче restLength.
	*/
	float					kcompress;					// spring constant when compressed
	/*
	[EN] damping: damping coefficient that opposes relative velocity along the spring.
	[RU] damping: коэффициент демпфирования, противодействующий относительной скорости вдоль пружины.
	*/
	float					damping;					// spring damping
	/*
	[EN] restLength: natural length of the spring in world units.
	[RU] restLength: естественная длина пружины в мировых юнитах.
	*/
	float					restLength;					// rest length of spring
	/*
	[EN] minLength: minimum allowed length enforced by an auxiliary LCP row.
	[RU] minLength: минимальная допустимая длина, обеспечиваемая вспомогательной строкой LCP.
	*/
	float					minLength;					// minimum spring length
	/*
	[EN] maxLength: maximum allowed length (0 disables the upper limit).
	[RU] maxLength: максимальная допустимая длина (0 отключает верхний лимит).
	*/
	float					maxLength;					// maximum spring length

protected:
	/*
	[EN] Evaluate: computes the distance vector between the endpoints, applies stretch/compression and damping
	     forces to body1 and the master body (or world), then emits one limit row if the length violates minLength
	     or maxLength.
	[RU] Evaluate: вычисляет вектор между концами, прикладывает силы растяжения/сжатия и демпфирования к body1 и
	     мастер-телу (или миру), затем добавляет строку лимита при нарушении minLength или maxLength.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op; the spring has no friction.
	[RU] ApplyFriction: пустая функция; у пружины нет трения.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: constrains body1 either to stay in contact with or to move away from
     body2 (one-sided non-penetration).
[RU] Перевод исходного комментария: заставляет body1 либо оставаться в контакте с body2, либо отдаляться от него
     (одностороннее непроникновение).
*/
// constrains body1 to either be in contact with or move away from body2
/*
[EN] idAFConstraint_Contact: one-point contact constraint rebuilt every simulation frame from collision
     detection. It is always a frame constraint (allowPrimary false), has 1 normal row with lower bound 0
     (contact force can only push, never pull) and upper bound infinity, and stores a copy of the contact info.
     body2 is the other AF body when hitting the same figure or another body, or NULL when hitting the
     world/static geometry. Owns a lazily created ContactFriction helper. Reused from a pool: Setup() overwrites
     all fields each frame.
[RU] idAFConstraint_Contact: одноконтактное ограничение, пересоздаваемое каждый кадр по результатам коллизий.
     Всегда frame-ограничение (allowPrimary = false), имеет 1 нормальную строку с нижней границей 0 (контактная
     сила только толкает, не тянет) и верхней +бесконечность, хранит копию contactInfo_t. body2 — другое тело AF
     при столкновении внутри фигуры или NULL при контакте с миром/статикой. Владеет лениво создаваемым
     помощником ContactFriction. Объекты переиспользуются из пула: Setup() каждый кадр перезаписывает все поля.
*/
class idAFConstraint_Contact : public idAFConstraint {

public:
	/*
	[EN] Constructor: sets type CONSTRAINT_CONTACT, name contact, 1 row, no friction helper, and flags it as a
	     non-primary frame constraint.
	[RU] Конструктор: ставит тип CONSTRAINT_CONTACT, имя contact, 1 строку, отсутствие помощника трения и флаги
	     непревичного frame-ограничения.
	*/
							idAFConstraint_Contact( void );
	/*
	[EN] Destructor: deletes the owned ContactFriction helper if it was created.
	[RU] Деструктор: удаляет принадлежащий помощник ContactFriction, если он был создан.
	*/
							~idAFConstraint_Contact( void );
	/*
	[EN] Setup: fills the contact constraint for one frame: copies contact info c, builds the normal row from the
	     contact point relative to each body origin, sets the bounce bias from body1 bouncyness when approaching
	     faster than 2 units/s, and resets bounds (lo = 0, hi = infinity, epsilon = CONTACT_LCP_EPSILON).
	[RU] Setup: заполняет контактное ограничение на один кадр: копирует contactInfo_t c, строит нормальную строку
	     по точке контакта относительно начал тел, задаёт отскок по bouncyness body1 при скорости сближения быстрее
	     2 юнита/с и сбрасывает границы (lo = 0, hi = бесконечность, epsilon = CONTACT_LCP_EPSILON).

	@param b1 [EN] First body touching the surface (owner of the contact data, must not be NULL).
	@param b1 [RU] Первое тело, касающееся поверхности (владелец данных контакта, не NULL).
	@param b2 [EN] Second AF body touched, or NULL when hitting world/static geometry.
	@param b2 [RU] Второе тело AF, которого коснулись, или NULL при контакте с миром/статикой.
	@param c [EN] Contact information produced by the collision query (point, normal, entity, ids).
	@param c [RU] Информация о контакте от запроса коллизий (точка, нормаль, сущность, id).
	*/
	void					Setup( idAFBody *b1, idAFBody *b2, contactInfo_t &c );
	/*
	[EN] GetContact: returns the stored contact information (point, normal, fraction, entity) for this frame.
	[RU] GetContact: возвращает сохранённую информацию о контакте (точку, нормаль, долю, сущность) для этого кадра.

	@return [EN] Reference to the copied contact info.
	@return [RU] Ссылка на скопированную информацию о контакте.
	*/
	const contactInfo_t &	GetContact( void ) const { return contact; }
	/*
	[EN] DebugDraw: draws the contact normal and two tangent axes at the contact point.
	[RU] DebugDraw: рисует нормаль контакта и две касательные оси в точке контакта.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: asserts in the original because contact constraints are transient and should never be
	     translated (the whole figure moves them through UpdateClipModels/contacts instead).
	[RU] Translate: в оригинале падает по assert, потому что контактные ограничения временные и не должны
	     переноситься (при движении фигуры они пересоздаются через контакты).

	@param translation [EN] World-space translation (must never be called).
	@param translation [RU] Перенос в мировых координатах (не должен вызываться).
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: asserts in the original because contact constraints should never be rotated.
	[RU] Rotate: в оригинале падает по assert, потому что контактные ограничения не должны поворачиваться.

	@param rotation [EN] World-space rotation (must never be called).
	@param rotation [RU] Поворот в мировых координатах (не должен вызываться).
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] GetCenter: returns the world-space contact point for debug labels.
	[RU] GetCenter: возвращает мировую точку контакта для отладочных подписей.

	@param center [EN] Output contact point.
	@param center [RU] Выходная точка контакта.
	*/
	virtual void			GetCenter( idVec3 &center );

protected:
	/*
	[EN] contact: copy of the collision contact data (point, normal, entityNum, id, material) for the current
	     frame.
	[RU] contact: копия данных контакта из коллизий (точка, нормаль, entityNum, id, материал) на текущий кадр.
	*/
	contactInfo_t			contact;					// contact information
	/*
	[EN] fc: lazily created owned friction helper constraint used when af_useImpulseFriction is off; deleted by the
	     destructor.
	[RU] fc: лениво создаваемый принадлежащий помощник трения, используемый при выключенном af_useImpulseFriction;
	     удаляется деструктором.
	*/
	idAFConstraint_ContactFriction *fc;					// contact friction

protected:
	/*
	[EN] Evaluate: no-op; the contact row is already computed in Setup() when contacts are collected.
	[RU] Evaluate: пустая функция; контактная строка уже вычислена в Setup() при сборе контактов.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: applies Coulomb friction at the contact. The coefficient is min(body1 contact friction,
	     body2 contact friction) times the contact friction scale. If af_useImpulseFriction is on, it directly
	     removes tangential velocity with an impulse; otherwise it lazily creates ContactFriction and adds its
	     frame rows.
	[RU] ApplyFriction: применяет кулоновское трение в точке контакта. Коэффициент — минимум из contact friction
	     тел, умноженный на масштаб трения контактов. Если включён af_useImpulseFriction, тангенциальная скорость
	     гасится импульсом напрямую; иначе лениво создаётся ContactFriction и добавляются его строки кадра.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: contact friction helper.
[RU] Перевод исходного комментария: вспомогательное ограничение трения контакта.
*/
// contact friction
/*
[EN] idAFConstraint_ContactFriction: temporary frame constraint that adds bounded friction rows for a contact
     constraint (LCP-based friction when impulse friction is off). With a single body friction direction it adds
     1 row; otherwise 2 orthogonal rows in the contact plane. Optionally adds a motor row in the configured
     contact motor direction. Owned by idAFConstraint_Contact. Note: the class DebugDraw draws nothing in the
     original.
[RU] idAFConstraint_ContactFriction: временное frame-ограничение, добавляющее ограниченные строки трения для
     контактного ограничения (трение через LCP, когда импульсное трение выключено). При заданном одном
     направлении трения тела — 1 строка, иначе 2 ортогональные строки в плоскости контакта. Опционально
     добавляет строку мотора в заданном направлении контактного мотора. Принадлежит idAFConstraint_Contact.
     Примечание: DebugDraw в оригинале ничего не рисует.
*/
class idAFConstraint_ContactFriction : public idAFConstraint {

public:
	/*
	[EN] Constructor: sets type CONSTRAINT_FRICTION, name contactFriction, allocates 2 rows, clears the contact
	     pointer and marks it as a non-primary frame constraint.
	[RU] Конструктор: ставит тип CONSTRAINT_FRICTION, имя contactFriction, выделяет 2 строки, обнуляет указатель на
	     контакт и помечает как непревичное frame-ограничение.
	*/
							idAFConstraint_ContactFriction( void );
	/*
	[EN] Setup: binds the helper to its contact constraint and copies body1/body2 from it.
	[RU] Setup: привязывает помощник к контактному ограничению и копирует из него body1/body2.

	@param cc [EN] Contact constraint whose friction should be modelled.
	@param cc [RU] Контактное ограничение, трение которого моделируется.
	*/
	void					Setup( idAFConstraint_Contact *cc );
	/*
	[EN] Add: builds friction rows from the contact friction coefficient (times contact friction scale, clamped by
	     body2 friction if present). Rows are clamped using boxConstraint = contact at row 0 (Coulomb bound
	     proportional to the normal force); if the body has a contact motor direction/force, appends an extra motor
	     row with target velocity c1 = contactMotorVelocity and bounds +/-contactMotorForce. Registers the
	     constraint as a frame constraint and returns true.
	[RU] Add: строит строки трения по коэффициенту трения контакта (умноженному на масштаб трения контактов и
	     ограниченному трением body2 при наличии). Строки ограничиваются через boxConstraint = контакт по строке 0
	     (кулоновская граница пропорциональна нормальной силе); если у тела заданы направление и сила контактного
	     мотора, добавляется строка мотора с целевой скоростью c1 = contactMotorVelocity и границами
	     +/-contactMotorForce. Регистрирует ограничение как frame-ограничение и возвращает истину.

	@param phys [EN] Owning physics object.
	@param phys [RU] Владеющий физический объект.
	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	@return [EN] Returns true after the rows have been added (the original always returns true).
	@return [RU] Возвращает истину после добавления строк (в оригинале всегда истина).
	*/
	bool					Add( idPhysics_AF *phys, float invTimeStep );
	/*
	[EN] DebugDraw: empty implementation in the original (draws nothing).
	[RU] DebugDraw: пустая реализация в оригинале (ничего не рисует).
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: empty no-op; friction rows are rebuilt every frame in world space.
	[RU] Translate: пустая функция; строки трения пересобираются каждый кадр в мировых координатах.

	@param translation [EN] World-space translation (ignored).
	@param translation [RU] Перенос в мировых координатах (игнорируется).
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: empty no-op; friction rows are rebuilt every frame in world space.
	[RU] Rotate: пустая функция; строки трения пересобираются каждый кадр в мировых координатах.

	@param rotation [EN] World-space rotation (ignored).
	@param rotation [RU] Поворот в мировых координатах (игнорируется).
	*/
	virtual void			Rotate( const idRotation &rotation );

protected:
	/*
	[EN] cc: the contact constraint this friction helper belongs to (not owned); supplies the contact point, normal
	     and body ids.
	[RU] cc: контактное ограничение, которому принадлежит помощник трения (не владеется); даёт точку контакта,
	     нормаль и id тел.
	*/
	idAFConstraint_Contact *cc;							// contact constraint

protected:
	/*
	[EN] Evaluate: no-op; friction rows are generated in Add().
	[RU] Evaluate: пустая функция; строки трения создаются в Add().

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op; friction is solved as LCP rows.
	[RU] ApplyFriction: пустая функция; трение решается строками LCP.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: constrains an axis attached to body1 to stay inside a cone whose apex
     and axis are fixed relative to body2.
[RU] Перевод исходного комментария: удерживает ось, привязанную к body1, внутри конуса, вершина и ось которого
     закреплены относительно body2.
*/
// constrains an axis attached to body1 to be inside a cone relative to body2
/*
[EN] idAFConstraint_ConeLimit: angular limit keeping body1Axis (fixed in body1) within a cone around coneAxis
     (fixed in body2/world) with apex coneAnchor. It is a temporary frame constraint with at most 1 active row:
     Add() computes whether the axis left the cone and, if so, builds one angular correction row; if
     af_skipLimits is set it exerts no force. Created and owned by BallAndSocketJoint, UniversalJoint or Hinge.
     Geometry: coneAngle passed to Setup is the full cone opening angle; the stored helpers use half and quarter
     angles.
[RU] idAFConstraint_ConeLimit: угловой лимит, удерживающий body1Axis (ось в body1) внутри конуса вокруг coneAxis
     (ось в body2/мире) с вершиной coneAnchor. Временное frame-ограничение с максимум одной активной строкой:
     Add() проверяет, вышла ли ось за конус, и при необходимости строит одну угловую корректирующую строку; при
     включённом af_skipLimits силы нет. Создаётся и принадлежит BallAndSocketJoint, UniversalJoint или Hinge.
     Геометрия: coneAngle в Setup — полный угол раствора конуса; вспомогательные поля хранят половины и четверти
     угла.
*/
class idAFConstraint_ConeLimit : public idAFConstraint {

public:
	/*
	[EN] Constructor: sets type CONSTRAINT_CONELIMIT, name coneLimit, allocates 1 row, non-primary frame
	     constraint; numeric fields are left for Setup().
	[RU] Конструктор: ставит тип CONSTRAINT_CONELIMIT, имя coneLimit, выделяет 1 строку и признак непревичного
	     frame-ограничения; числовые поля заполняет Setup().
	*/
							idAFConstraint_ConeLimit( void );
	/*
	[EN] Setup: configures the cone from body1, body2 (may be NULL for world/master), apex coneAnchor and axis
	     coneAxis already expressed in body2 space, full opening angle coneAngle in degrees, and the tracked
	     body1Axis in body1 space. Normalizes axis vectors and precomputes cos(coneAngle/2), sin(coneAngle/4) and
	     cos(coneAngle/4).
	[RU] Setup: настраивает конус по телам body1 и body2 (может быть NULL для мира/мастер-тела), вершине coneAnchor
	     и оси coneAxis уже в пространстве body2, полному углу раствора coneAngle в градусах и отслеживаемой
	     body1Axis в пространстве body1. Нормализует оси и заранее считает cos(coneAngle/2), sin(coneAngle/4) и
	     cos(coneAngle/4).

	@param b1 [EN] Body whose axis is limited.
	@param b1 [RU] Тело, чья ось ограничивается.
	@param b2 [EN] Master body of the cone, or NULL for world/master.
	@param b2 [RU] Тело-хозяин конуса или NULL для мира/мастер-тела.
	@param coneAnchor [EN] Apex of the cone in body2 space (or world space if b2 is NULL).
	@param coneAnchor [RU] Вершина конуса в пространстве body2 (или мира при b2 == NULL).
	@param coneAxis [EN] Cone center axis in body2 space (or world space), normalized inside Setup.
	@param coneAxis [RU] Центральная ось конуса в пространстве body2 (или мира), нормализуется внутри Setup.
	@param coneAngle [EN] Full cone opening angle in degrees.
	@param coneAngle [RU] Полный угол раствора конуса в градусах.
	@param body1Axis [EN] Axis attached to body1, in body1 local space, that must stay inside the cone.
	@param body1Axis [RU] Ось, привязанная к body1, в локальном пространстве body1, которая должна оставаться
	                      внутри конуса.
	*/
	void					Setup( idAFBody *b1, idAFBody *b2, const idVec3 &coneAnchor, const idVec3 &coneAxis,
									const float coneAngle, const idVec3 &body1Axis );
	/*
	[EN] SetAnchor: replaces the cone apex expressed in body2 space (or world space).
	[RU] SetAnchor: заменяет вершину конуса, выраженную в пространстве body2 (или мира).

	@param coneAnchor [EN] New apex in body2/world space.
	@param coneAnchor [RU] Новая вершина в пространстве body2/мира.
	*/
	void					SetAnchor( const idVec3 &coneAnchor );
	/*
	[EN] SetBody1Axis: replaces the tracked axis attached to body1 (local space; not renormalized by this setter in
	     the original).
	[RU] SetBody1Axis: заменяет отслеживаемую ось на body1 (локальное пространство; в оригинале сеттер не
	     нормализует её заново).

	@param body1Axis [EN] New tracked axis in body1 local space.
	@param body1Axis [RU] Новая отслеживаемая ось в локальном пространстве body1.
	*/
	void					SetBody1Axis( const idVec3 &body1Axis );
	/*
	[EN] SetEpsilon: stores the LCP epsilon for the limit row (used when the row is created in Add()).
	[RU] SetEpsilon: сохраняет эпсилон LCP для строки лимита (используется при создании строки в Add()).

	@param e [EN] LCP epsilon value (e.g. LIMIT_LCP_EPSILON).
	@param e [RU] Значение эпсилона LCP (например, LIMIT_LCP_EPSILON).
	*/
	void					SetEpsilon( const float e ) { epsilon = e; }
	/*
	[EN] Add: checks whether body1Axis is outside the cone relative to coneAxis. If inside (dot > cosAngle) it
	     zeroes lm and returns false; if af_skipLimits is on it also returns false without adding a row; otherwise
	     it builds one angular row pushing the axis back to the cone boundary with the stored epsilon, registers
	     itself as a frame constraint and returns true.
	[RU] Add: проверяет, вышла ли body1Axis за конус относительно coneAxis. Если внутри (dot > cosAngle), обнуляет
	     lm и возвращает ложь; при включённом af_skipLimits тоже возвращает ложь без добавления строки; иначе
	     строит одну угловую строку, возвращающую ось на границу конуса, с сохранённым эпсилоном, регистрирует себя
	     как frame-ограничение и возвращает истину.

	@param phys [EN] Owning physics object.
	@param phys [RU] Владеющий физический объект.
	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	@return [EN] True if an active limit row was added this frame, false if the axis is inside the cone or limits
	             are skipped.
	@return [RU] Истина, если активная строка лимита добавлена в этом кадре; ложь, если ось внутри конуса или
	             лимиты отключены.
	*/
	bool					Add( idPhysics_AF *phys, float invTimeStep );
	/*
	[EN] DebugDraw: draws the cone (apex, axis, 8 line segments around the base) in magenta using the current
	     master transform.
	[RU] DebugDraw: рисует конус (вершину, ось, 8 отрезков по основанию) пурпурным цветом с учётом текущего
	     преобразования мастер-тела.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: shifts the cone apex when body2 is NULL.
	[RU] Translate: сдвигает вершину конуса при body2 == NULL.

	@param translation [EN] World-space translation.
	@param translation [RU] Перенос в мировых координатах.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: rotates the cone apex and axis when body2 is NULL.
	[RU] Rotate: поворачивает вершину и ось конуса при body2 == NULL.

	@param rotation [EN] World-space rotation.
	@param rotation [RU] Поворот в мировых координатах.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] Save: writes cone anchor, axis, body1 axis, precomputed trig values and epsilon.
	[RU] Save: записывает якорь, ось конуса, ось body1, заранее посчитанные тригонометрические значения и эпсилон.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads cone anchor, axis, body1 axis, trig values and epsilon.
	[RU] Restore: читает якорь, ось конуса, ось body1, тригонометрические значения и эпсилон.

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] coneAnchor: apex of the cone in body2 space, or world space if body2 is NULL.
	[RU] coneAnchor: вершина конуса в пространстве body2 или в мире при body2 == NULL.
	*/
	idVec3					coneAnchor;					// top of the cone in body2 space
	/*
	[EN] coneAxis: normalized central axis of the cone in body2 space (or world space).
	[RU] coneAxis: нормализованная центральная ось конуса в пространстве body2 (или мира).
	*/
	idVec3					coneAxis;					// cone axis in body2 space
	/*
	[EN] body1Axis: normalized axis attached to body1 (in body1 local space) that must stay inside the cone.
	[RU] body1Axis: нормализованная ось на body1 (в локальном пространстве body1), которая должна оставаться внутри
	     конуса.
	*/
	idVec3					body1Axis;					// axis in body1 space that should stay within the cone
	/*
	[EN] cosAngle: cosine of half the full cone opening angle, cos(coneAngle / 2); inside test is dot(axis,
	     body1Axis) > cosAngle.
	[RU] cosAngle: косинус половины угла раствора конуса, cos(coneAngle / 2); условие внутри — dot(axis, body1Axis)
	     > cosAngle.
	*/
	float					cosAngle;					// cos( coneAngle / 2 )
	/*
	[EN] sinHalfAngle: sine of a quarter of the full cone opening angle, sin(coneAngle / 4), used for boundary math
	     when clamping.
	[RU] sinHalfAngle: синус четверти угла раствора конуса, sin(coneAngle / 4); используется в вычислениях границы
	     при ограничении.
	*/
	float					sinHalfAngle;				// sin( coneAngle / 4 )
	/*
	[EN] cosHalfAngle: cosine of a quarter of the full cone opening angle, cos(coneAngle / 4).
	[RU] cosHalfAngle: косинус четверти угла раствора конуса, cos(coneAngle / 4).
	*/
	float					cosHalfAngle;				// cos( coneAngle / 4 )
	/*
	[EN] epsilon: LCP epsilon for the generated limit row.
	[RU] epsilon: эпсилон LCP для создаваемой строки лимита.
	*/
	float					epsilon;					// lcp epsilon

protected:
	/*
	[EN] Evaluate: no-op; the limit row is produced in Add(), which is called directly by the owning joint.
	[RU] Evaluate: пустая функция; строка лимита создаётся в Add(), который напрямую вызывает владеющий шарнир.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: empty no-op; the cone limit applies no friction.
	[RU] ApplyFriction: пустая функция; конусный лимит не создаёт трение.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: constrains an axis attached to body1 to stay inside a pyramid whose
     apex and basis are fixed relative to body2.
[RU] Перевод исходного комментария: удерживает ось, привязанную к body1, внутри пирамиды, вершина и базис
     которой закреплены относительно body2.
*/
// constrains an axis attached to body1 to be inside a pyramid relative to body2
/*
[EN] idAFConstraint_PyramidLimit: angular limit keeping body1Axis inside a four-sided pyramid (a cone with
     rectangular cross-section) around pyramidAxis with two independent opening angles measured in the plane of
     baseAxis and its perpendicular. It stores an orthonormal pyramid basis (axis 2 = pyramid axis), is a
     temporary frame constraint and builds up to two angular limit rows in Add() (one per violated side pair).
     Owned by BallAndSocketJoint or UniversalJoint.
[RU] idAFConstraint_PyramidLimit: угловой лимит, удерживающий body1Axis внутри четырёхгранной пирамиды (конуса с
     прямоугольным сечением) вокруг pyramidAxis с двумя независимыми углами раствора в плоскости baseAxis и
     перпендикуляра к ней. Хранит ортонормированный базис пирамиды (ось 2 = ось пирамиды), является временным
     frame-ограничением и строит в Add() до двух угловых строк лимита (по одной на пару нарушенных сторон).
     Принадлежит BallAndSocketJoint или UniversalJoint.
*/
class idAFConstraint_PyramidLimit : public idAFConstraint {

public:
	/*
	[EN] Constructor: sets type CONSTRAINT_PYRAMIDLIMIT, name pyramidLimit, allocates 1 row initially (Add resizes
	     if needed), non-primary frame constraint.
	[RU] Конструктор: ставит тип CONSTRAINT_PYRAMIDLIMIT, имя pyramidLimit, изначально выделяет 1 строку (Add
	     меняет размер при необходимости) и признак непревичного frame-ограничения.
	*/
							idAFConstraint_PyramidLimit( void );
	/*
	[EN] Setup: configures the pyramid from body1, body2 (may be NULL), apex pyramidAnchor and axis pyramidAxis in
	     body2 space, reference baseAxis (orthogonalized against pyramidAxis to build an orthonormal basis), full
	     opening angles pyramidAngle1/2 in degrees in the two basis planes, and the tracked body1Axis in body1
	     space. Precomputes cos(angle/2), sin(angle/4) and cos(angle/4) per angle.
	[RU] Setup: настраивает пирамиду по телам body1 и body2 (body2 может быть NULL), вершине pyramidAnchor и оси
	     pyramidAxis в пространстве body2, опорной baseAxis (ортогонализуется к pyramidAxis для ортонормированного
	     базиса), полным углам раствора pyramidAngle1/2 в градусах в двух плоскостях базиса и отслеживаемой
	     body1Axis в пространстве body1. Заранее считает cos(angle/2), sin(angle/4) и cos(angle/4) для каждого
	     угла.

	@param b1 [EN] Body whose axis is limited.
	@param b1 [RU] Тело, чья ось ограничивается.
	@param b2 [EN] Master body of the pyramid, or NULL for world/master.
	@param b2 [RU] Тело-хозяин пирамиды или NULL для мира/мастер-тела.
	@param pyramidAnchor [EN] Apex of the pyramid in body2 space (or world space if b2 is NULL).
	@param pyramidAnchor [RU] Вершина пирамиды в пространстве body2 (или мира при b2 == NULL).
	@param pyramidAxis [EN] Central axis of the pyramid in body2 space (or world space).
	@param pyramidAxis [RU] Центральная ось пирамиды в пространстве body2 (или мира).
	@param baseAxis [EN] Reference direction in body2 space defining the first pyramid plane; projected
	                     perpendicular to pyramidAxis.
	@param baseAxis [RU] Опорное направление в пространстве body2, задающее первую плоскость пирамиды; проецируется
	                     перпендикулярно pyramidAxis.
	@param pyramidAngle1 [EN] Full opening angle in degrees in the plane of baseAxis.
	@param pyramidAngle1 [RU] Полный угол раствора в градусах в плоскости baseAxis.
	@param pyramidAngle2 [EN] Full opening angle in degrees in the perpendicular plane.
	@param pyramidAngle2 [RU] Полный угол раствора в градусах в перпендикулярной плоскости.
	@param body1Axis [EN] Axis attached to body1, in body1 local space, kept inside the pyramid.
	@param body1Axis [RU] Ось, привязанная к body1, в локальном пространстве body1, удерживаемая внутри пирамиды.
	*/
	void					Setup( idAFBody *b1, idAFBody *b2, const idVec3 &pyramidAnchor,
									const idVec3 &pyramidAxis, const idVec3 &baseAxis,
									const float pyramidAngle1, const float pyramidAngle2, const idVec3 &body1Axis );
	/*
	[EN] SetAnchor: sets the pyramid apex. Note the original parameter is named pyramidAxis even though it is
	     assigned to pyramidAnchor (naming typo kept as-is).
	[RU] SetAnchor: задаёт вершину пирамиды. В оригинале параметр назван pyramidAxis, хотя присваивается в
	     pyramidAnchor (опечатка в имени сохранена как есть).

	@param pyramidAxis [EN] New apex of the pyramid in body2/world space (despite the name).
	@param pyramidAxis [RU] Новая вершина пирамиды в пространстве body2/мира (несмотря на имя).
	*/
	void					SetAnchor( const idVec3 &pyramidAxis );
	/*
	[EN] SetBody1Axis: replaces the tracked axis attached to body1 (local space, assignment only).
	[RU] SetBody1Axis: заменяет отслеживаемую ось на body1 (локальное пространство, только присваивание).

	@param body1Axis [EN] New tracked axis in body1 local space.
	@param body1Axis [RU] Новая отслеживаемая ось в локальном пространстве body1.
	*/
	void					SetBody1Axis( const idVec3 &body1Axis );
	/*
	[EN] SetEpsilon: stores the LCP epsilon used for generated pyramid limit rows.
	[RU] SetEpsilon: сохраняет эпсилон LCP для создаваемых строк лимита-пирамиды.

	@param e [EN] LCP epsilon value.
	@param e [RU] Значение эпсилона LCP.
	*/
	void					SetEpsilon( const float e ) { epsilon = e; }
	/*
	[EN] Add: projects body1Axis onto the pyramid basis; for each of the two planes it checks whether the axis
	     exceeds the half-angle (via cosAngle) and, if so, builds one angular row per violated plane (up to 2
	     rows), registers the constraint as a frame constraint and returns true. Returns false without adding rows
	     when the axis is inside, af_skipLimits is set, or both planes are satisfied.
	[RU] Add: проецирует body1Axis на базис пирамиды; для каждой из двух плоскостей проверяет, превышает ли ось
	     половину угла (через cosAngle), и при нарушении строит по одной угловой строке на плоскость (до 2 строк),
	     регистрирует ограничение как frame-ограничение и возвращает истину. Возвращает ложь без добавления строк,
	     если ось внутри, включён af_skipLimits или обе плоскости соблюдены.

	@param phys [EN] Owning physics object.
	@param phys [RU] Владеющий физический объект.
	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	@return [EN] True if at least one limit row was added, false otherwise.
	@return [RU] Истина, если добавлена хотя бы одна строка лимита; иначе ложь.
	*/
	bool					Add( idPhysics_AF *phys, float invTimeStep );
	/*
	[EN] DebugDraw: draws the pyramid edges in magenta from the apex to the four base corners transformed by the
	     master/body2.
	[RU] DebugDraw: рисует рёбра пирамиды пурпурным от вершины к четырём углам основания с учётом преобразования
	     мастер-тела/body2.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: shifts the pyramid apex when body2 is NULL.
	[RU] Translate: сдвигает вершину пирамиды при body2 == NULL.

	@param translation [EN] World-space translation.
	@param translation [RU] Перенос в мировых координатах.
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: rotates the pyramid apex and all three basis vectors when body2 is NULL.
	[RU] Rotate: поворачивает вершину пирамиды и все три вектора базиса при body2 == NULL.

	@param rotation [EN] World-space rotation.
	@param rotation [RU] Поворот в мировых координатах.
	*/
	virtual void			Rotate( const idRotation &rotation );
	/*
	[EN] Save: writes apex, basis, body1 axis, both sets of trig values and epsilon.
	[RU] Save: записывает вершину, базис, ось body1, оба набора тригонометрических значений и эпсилон.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	virtual void			Save( idSaveGame *saveFile ) const;
	/*
	[EN] Restore: reads apex, basis, body1 axis, trig values and epsilon back.
	[RU] Restore: читает вершину, базис, ось body1, тригонометрические значения и эпсилон обратно.

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	virtual void			Restore( idRestoreGame *saveFile );

protected:
	/*
	[EN] pyramidAnchor: apex of the pyramid in body2 space, or world space if body2 is NULL.
	[RU] pyramidAnchor: вершина пирамиды в пространстве body2 или в мире при body2 == NULL.
	*/
	idVec3					pyramidAnchor;				// top of the pyramid in body2 space
	/*
	[EN] pyramidBasis: orthonormal pyramid basis in body2 space; column [2] is the pyramid axis, [0] the projected
	     base axis and [1] their cross product.
	[RU] pyramidBasis: ортонормированный базис пирамиды в пространстве body2; столбец [2] — ось пирамиды, [0] —
	     спроецированная baseAxis, [1] — их векторное произведение.
	*/
	idMat3					pyramidBasis;				// pyramid basis in body2 space with base[2] being the pyramid axis
	/*
	[EN] body1Axis: axis attached to body1 (body1 local space) that must stay inside the pyramid (not normalized in
	     Setup, unlike ConeLimit).
	[RU] body1Axis: ось на body1 (локальное пространство body1), которая должна оставаться внутри пирамиды (в Setup
	     не нормализуется, в отличие от ConeLimit).
	*/
	idVec3					body1Axis;					// axis in body1 space that should stay within the cone
	/*
	[EN] cosAngle[2]: cosine of half of each opening angle, cos(pyramidAngle[i] / 2), used for inside/outside tests
	     in the two pyramid planes.
	[RU] cosAngle[2]: косинус половины каждого угла раствора, cos(pyramidAngle[i] / 2); используется для проверки
	     внутри/снаружи в двух плоскостях пирамиды.
	*/
	float					cosAngle[2];				// cos( pyramidAngle / 2 )
	/*
	[EN] sinHalfAngle[2]: sine of a quarter of each opening angle, sin(pyramidAngle[i] / 4), used in boundary
	     clamping math.
	[RU] sinHalfAngle[2]: синус четверти каждого угла раствора, sin(pyramidAngle[i] / 4); используется при
	     ограничении на границе.
	*/
	float					sinHalfAngle[2];			// sin( pyramidAngle / 4 )
	/*
	[EN] cosHalfAngle[2]: cosine of a quarter of each opening angle, cos(pyramidAngle[i] / 4).
	[RU] cosHalfAngle[2]: косинус четверти каждого угла раствора, cos(pyramidAngle[i] / 4).
	*/
	float					cosHalfAngle[2];			// cos( pyramidAngle / 4 )
	/*
	[EN] epsilon: LCP epsilon for generated pyramid limit rows.
	[RU] epsilon: эпсилон LCP для создаваемых строк лимита-пирамиды.
	*/
	float					epsilon;					// lcp epsilon

protected:
	/*
	[EN] Evaluate: no-op; rows are generated in Add(), called by the owning joint.
	[RU] Evaluate: пустая функция; строки создаются в Add(), который вызывает владеющий шарнир.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: empty no-op; the pyramid limit adds no friction.
	[RU] ApplyFriction: пустая функция; пирамидальный лимит не добавляет трение.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};

/*
[EN] Translation of the original comment: vehicle wheel suspension constraint.
[RU] Перевод исходного комментария: ограничение подвески колеса транспортного средства.
*/
// vehicle suspension
/*
[EN] idAFConstraint_Suspension: vehicle wheel suspension that combines a vertical ray cast of the wheel clip
     model against the world with a spring-damper pushing the chassis up, a friction row (bounds +/-(friction *
     contact friction scale)) and an optional motor row that drives the wheel along the contact plane. It is
     always a temporary frame constraint (non-primary) with up to 3 rows: 0 = ground normal (lo = 0, hi =
     springForce), 1 = friction along the wheel axis, 2 = motor (bounds +/-motorForce, target velocity c1 =
     motorVelocity). body1 is the chassis body, body2 is NULL; the wheel model is borrowed, not owned (no
     destructor deletes it). Used by the vehicle entities in AFEntity.cpp.
[RU] idAFConstraint_Suspension: подвеска колеса транспортного средства, объединяющая вертикальный луч по
     клип-модели колеса о мир, пружину-амортизатор, толкающую кузов вверх, строку трения (границы +/- трение *
     масштаб трения контактов) и опциональную строку мотора, ведущую колесо по плоскости контакта. Всегда
     временное frame-ограничение (не первичное), до 3 строк: 0 — нормаль земли (lo = 0, hi = springForce), 1 —
     трение вдоль оси колеса, 2 — мотор (границы +/-motorForce, целевая скорость c1 = motorVelocity). body1 —
     тело кузова, body2 = NULL; модель колеса заимствуется, а не принадлежит объекту (деструктор её не удаляет).
     Используется сущностями транспорта в AFEntity.cpp.
*/
class idAFConstraint_Suspension : public idAFConstraint {

public:
	/*
	[EN] Constructor: sets type CONSTRAINT_SUSPENSION, name suspension, allocates 3 rows, marks it as a non-primary
	     frame constraint, zeroes travel/spring/motor values, sets friction to 2.0, wheelModel to NULL, trace to
	     zero and epsilon to LCP_EPSILON.
	[RU] Конструктор: ставит тип CONSTRAINT_SUSPENSION, имя suspension, выделяет 3 строки, помечает как непревичное
	     frame-ограничение, обнуляет ходы/пружину/мотор, задаёт friction = 2.0, wheelModel = NULL, нулевой trace и
	     epsilon = LCP_EPSILON.
	*/
							idAFConstraint_Suspension( void );

	/*
	[EN] Setup: binds the suspension to chassis body body1, sets body2 = NULL, converts the wheel mount origin and
	     orientation from world space into body-local space (localOrigin, localAxis) and stores the borrowed wheel
	     clip model used for the ground ray cast (wheelModel is not owned).
	[RU] Setup: привязывает подвеску к телу кузова body1, ставит body2 = NULL, переводит мировые точку крепления и
	     ориентацию колеса в локальное пространство тела (localOrigin, localAxis) и сохраняет заимствованную
	     клип-модель колеса для луча к земле (wheelModel не принадлежит объекту).

	@param name [EN] Name of the suspension constraint.
	@param name [RU] Имя ограничения подвески.
	@param body [EN] Chassis body the wheel is attached to.
	@param body [RU] Тело кузова, к которому крепится колесо.
	@param origin [EN] Wheel mount position in world space at call time.
	@param origin [RU] Позиция крепления колеса в мировых координатах на момент вызова.
	@param axis [EN] Wheel/suspension orientation matrix in world space at call time (axis[2] is the suspension up
	                 direction).
	@param axis [RU] Матрица ориентации колеса/подвески в мировых координатах на момент вызова (axis[2] —
	                 направление подвески вверх).
	@param clipModel [EN] Wheel collision model traced from top to bottom; borrowed, must outlive the constraint.
	@param clipModel [RU] Клип-модель колеса, трассируемая сверху вниз; заимствуется и должна жить дольше
	                      ограничения.
	*/
	void					Setup( const char *name, idAFBody *body, const idVec3 &origin, const idMat3 &axis, idClipModel *clipModel );
	/*
	[EN] SetSuspension: sets suspension travel limits and coefficients: up = distance the wheel can extend upward
	     (rebound/jounce up from mount), down = distance it can extend downward (droop), k = spring compress
	     constant, d = damping, f = friction.
	[RU] SetSuspension: задаёт ходы и коэффициенты подвески: up — ход вверх от крепления, down — ход вниз, k —
	     коэффициент жёсткости пружины при сжатии, d — демпфирование, f — трение.

	@param up [EN] Upward suspension travel in world units.
	@param up [RU] Ход подвески вверх в мировых юнитах.
	@param down [EN] Downward suspension travel in world units.
	@param down [RU] Ход подвески вниз в мировых юнитах.
	@param k [EN] Spring compression stiffness constant.
	@param k [RU] Коэффициент жёсткости пружины при сжатии.
	@param d [EN] Spring damping coefficient.
	@param d [RU] Коэффициент демпфирования пружины.
	@param f [EN] Suspension friction coefficient.
	@param f [RU] Коэффициент трения подвески.
	*/
	void					SetSuspension( const float up, const float down, const float k, const float d, const float f );

	/*
	[EN] SetSteerAngle: sets the wheel steering angle in degrees (rotates the suspension axis around its up axis
	     during Evaluate).
	[RU] SetSteerAngle: задаёт угол поворота колеса в градусах (в Evaluate ось подвески поворачивается вокруг
	     вертикальной оси).

	@param degrees [EN] Steering angle in degrees.
	@param degrees [RU] Угол поворота в градусах.
	*/
	void					SetSteerAngle( const float degrees ) { steerAngle = degrees; }
	/*
	[EN] EnableMotor: enables or disables the drive motor row that pushes the wheel along the contact surface.
	[RU] EnableMotor: включает или выключает строку мотора, толкающую колесо вдоль поверхности контакта.

	@param enable [EN] True to add the motor row each frame, false to disable it.
	@param enable [RU] Истина — добавлять строку мотора каждый кадр, ложь — отключить.
	*/
	void					EnableMotor( const bool enable ) { motorEnabled = enable; }
	/*
	[EN] SetMotorForce: sets the maximum motor force (the motor LCP row bounds are +/-force).
	[RU] SetMotorForce: задаёт максимальную силу мотора (границы строки LCP мотора равны +/-force).

	@param force [EN] Maximum drive force in physics units.
	@param force [RU] Максимальная сила тяги в физических единицах.
	*/
	void					SetMotorForce( const float force ) { motorForce = force; }
	/*
	[EN] SetMotorVelocity: sets the target velocity the motor tries to reach along the contact plane (stored in c1
	     of the motor row).
	[RU] SetMotorVelocity: задаёт целевую скорость, которую мотор пытается достичь в плоскости контакта (попадает в
	     c1 строки мотора).

	@param vel [EN] Desired velocity in world units per second.
	@param vel [RU] Желаемая скорость в мировых юнитах в секунду.
	*/
	void					SetMotorVelocity( const float vel ) { motorVelocity = vel; }
	/*
	[EN] SetEpsilon: sets the LCP epsilon used when suspension rows are active.
	[RU] SetEpsilon: задаёт эпсилон LCP, используемый при активных строках подвески.

	@param e [EN] LCP epsilon value.
	@param e [RU] Значение эпсилона LCP.
	*/
	void					SetEpsilon( const float e ) { epsilon = e; }
	/*
	[EN] GetWheelOrigin: returns the current wheel center in world space (body1 origin plus the last wheelOffset
	     transformed by body1's axis).
	[RU] GetWheelOrigin: возвращает текущий центр колеса в мировых координатах (начало body1 плюс последний
	     wheelOffset в осях body1).

	@return [EN] Wheel center position in world space (returned by value as const idVec3).
	@return [RU] Позиция центра колеса в мировых координатах (возвращается по значению как const idVec3).
	*/
	const idVec3			GetWheelOrigin( void ) const;

	/*
	[EN] DebugDraw: when the suspension is touching the ground (trace.fraction < 1), draws a white vertical mark
	     and horizontal cross at the contact point.
	[RU] DebugDraw: когда подвеска касается земли (trace.fraction < 1), рисует белую вертикальную отметку и
	     горизонтальный крест в точке контакта.
	*/
	virtual void			DebugDraw( void );
	/*
	[EN] Translate: empty no-op in the original; suspension geometry is stored relative to body1.
	[RU] Translate: пустая функция в оригинале; геометрия подвески хранится относительно body1.

	@param translation [EN] World-space translation (ignored).
	@param translation [RU] Перенос в мировых координатах (игнорируется).
	*/
	virtual void			Translate( const idVec3 &translation );
	/*
	[EN] Rotate: empty no-op in the original; suspension geometry is stored relative to body1.
	[RU] Rotate: пустая функция в оригинале; геометрия подвески хранится относительно body1.

	@param rotation [EN] World-space rotation (ignored).
	@param rotation [RU] Поворот в мировых координатах (игнорируется).
	*/
	virtual void			Rotate( const idRotation &rotation );

protected:
	/*
	[EN] localOrigin: suspension mount position in body1 local space.
	[RU] localOrigin: позиция крепления подвески в локальном пространстве body1.
	*/
	idVec3					localOrigin;				// position of suspension relative to body1
	/*
	[EN] localAxis: suspension orientation in body1 local space; local axis [2] is the vertical suspension
	     direction.
	[RU] localAxis: ориентация подвески в локальном пространстве body1; локальная ось [2] — вертикальное
	     направление подвески.
	*/
	idMat3					localAxis;					// orientation of suspension relative to body1
	/*
	[EN] suspensionUp: how far the wheel ray starts above the mount (upward travel) in world units.
	[RU] suspensionUp: насколько луч колеса начинается выше крепления (ход вверх) в мировых юнитах.
	*/
	float					suspensionUp;				// suspension up movement
	/*
	[EN] suspensionDown: how far the wheel ray reaches below the mount (downward travel) in world units.
	[RU] suspensionDown: насколько луч колеса опускается ниже крепления (ход вниз) в мировых юнитах.
	*/
	float					suspensionDown;				// suspension down movement
	/*
	[EN] suspensionKCompress: spring stiffness coefficient applied to squared compression.
	[RU] suspensionKCompress: коэффициент жёсткости пружины, умножаемый на квадрат сжатия.
	*/
	float					suspensionKCompress;		// spring compress constant
	/*
	[EN] suspensionDamping: damping coefficient reducing the spring force based on vertical velocity.
	[RU] suspensionDamping: коэффициент демпфирования, уменьшающий силу пружины по вертикальной скорости.
	*/
	float					suspensionDamping;			// spring damping
	/*
	[EN] steerAngle: wheel steering angle in degrees around the suspension up axis.
	[RU] steerAngle: угол поворота колеса в градусах вокруг вертикальной оси подвески.
	*/
	float					steerAngle;					// desired steer angle in degrees
	/*
	[EN] friction: suspension friction coefficient (default 2.0); the friction row bounds are +/-friction * physics
	     contact friction scale.
	[RU] friction: коэффициент трения подвески (по умолчанию 2.0); границы строки трения +/-friction * масштаб
	     трения контактов физики.
	*/
	float					friction;					// friction
	/*
	[EN] motorEnabled: true if the motor drive row should be added while the wheel touches the ground.
	[RU] motorEnabled: истина, если нужно добавлять строку мотора при контакте колеса с землёй.
	*/
	bool					motorEnabled;				// whether the motor is enabled or not
	/*
	[EN] motorForce: maximum motor force; motor row bounds are +/-motorForce.
	[RU] motorForce: максимальная сила мотора; границы строки мотора +/-motorForce.
	*/
	float					motorForce;					// motor force
	/*
	[EN] motorVelocity: desired wheel velocity along the contact plane in world units per second.
	[RU] motorVelocity: желаемая скорость колеса в плоскости контакта в мировых юнитах в секунду.
	*/
	float					motorVelocity;				// desired velocity
	/*
	[EN] wheelModel: borrowed clip model used by the suspension ray cast (never deleted by this class).
	[RU] wheelModel: заимствованная клип-модель для луча подвески (класс её никогда не удаляет).
	*/
	idClipModel *			wheelModel;					// wheel model
	/*
	[EN] wheelOffset: last computed wheel center relative to body1 origin, in body1 local space (updated every
	     Evaluate).
	[RU] wheelOffset: последний вычисленный центр колеса относительно начала body1 в локальном пространстве body1
	     (обновляется в каждом Evaluate).
	*/
	idVec3					wheelOffset;				// wheel position relative to body1
	/*
	[EN] trace: result of the last wheel ray cast (fraction 1 = no ground hit, otherwise contact point/normal).
	[RU] trace: результат последней трассировки колеса (fraction = 1 — земли нет, иначе точка/нормаль контакта).
	*/
	trace_t					trace;						// contact point with the ground
	/*
	[EN] epsilon: LCP epsilon for suspension rows (initialized to LCP_EPSILON).
	[RU] epsilon: эпсилон LCP для строк подвески (инициализирован LCP_EPSILON).
	*/
	float					epsilon;					// lcp epsilon

protected:
	/*
	[EN] Evaluate: computes the suspension frame (apply steerAngle), casts a ray from origin + up*axis[2] to origin
	     - down*axis[2] using wheelModel, updates wheelOffset, and if the ground is hit computes the nonlinear
	     spring/damping force and builds the ground normal row (hi = springForce), friction row and optional motor
	     row; registers itself as a frame constraint.
	[RU] Evaluate: вычисляет систему подвески (с учётом steerAngle), пускает луч из origin + up*axis[2] в origin -
	     down*axis[2] с wheelModel, обновляет wheelOffset и при попадании в землю считает нелинейную силу
	     пружины/демпфирования и строит строку нормали земли (hi = springForce), строку трения и опциональную
	     строку мотора; регистрирует себя как frame-ограничение.

	@param invTimeStep [EN] 1 / timeStep in 1/seconds.
	@param invTimeStep [RU] 1 / timeStep в 1/секунду.
	*/
	virtual void			Evaluate( float invTimeStep );
	/*
	[EN] ApplyFriction: no-op; suspension friction is handled as an LCP row inside Evaluate().
	[RU] ApplyFriction: пустая функция; трение подвески обрабатывается строкой LCP внутри Evaluate().

	@param invTimeStep [EN] 1 / timeStep in 1/seconds (unused).
	@param invTimeStep [RU] 1 / timeStep в 1/секунду (не используется).
	*/
	virtual void			ApplyFriction( float invTimeStep );
};


//===============================================================
//
//	idAFBody
//
//===============================================================

/*
[EN] AFBodyPState_t: complete kinematic state of one rigid body at one instant. idAFBody keeps two of these
     (state[2]) as double buffering: current and next are swapped after every simulated frame.
[RU] AFBodyPState_t: полное кинематическое состояние одного твёрдого тела в один момент времени. idAFBody хранит
     два таких состояния (state[2]) как двойной буфер: current и next меняются местами после каждого кадра
     симуляции.
*/
typedef struct AFBodyPState_s {
	/*
	[EN] worldOrigin: body origin position in world space (Doom units). Only the body's center of mass is treated
	     as the origin by the solver (SetDensity forces centerOfMass to zero).
	[RU] worldOrigin: позиция начала тела в мировых координатах (юниты Doom). Решатель считает началом центр масс
	     тела (SetDensity обнуляет centerOfMass).
	*/
	idVec3					worldOrigin;				// position in world space
	/*
	[EN] worldAxis: orthonormal orientation matrix of the body in world space (columns are the body local axes in
	     world coordinates).
	[RU] worldAxis: ортонормированная матрица ориентации тела в мировых координатах (столбцы — локальные оси тела в
	     мировых координатах).
	*/
	idMat3					worldAxis;					// axis at worldOrigin
	/*
	[EN] spatialVelocity: 6-component spatial velocity; components 0..2 are linear velocity (units/second), 3..5
	     are angular velocity (radians/second) in world space.
	[RU] spatialVelocity: 6-компонентная пространственная скорость; компоненты 0..2 — линейная скорость (юниты/с),
	     3..5 — угловая скорость (рад/с) в мировых координатах.
	*/
	idVec6					spatialVelocity;			// linear and rotational velocity of body
	/*
	[EN] externalForce: accumulated external spatial force; components 0..2 are force, 3..5 are torque in world
	     space. Cleared every frame by ClearExternalForce and gravity is added at the end of Evaluate.
	[RU] externalForce: накопленная внешняя пространственная сила; компоненты 0..2 — сила, 3..5 — момент в мировых
	     координатах. Сбрасывается каждый кадр в ClearExternalForce, гравитация добавляется в конце Evaluate.
	*/
	idVec6					externalForce;				// external force and torque applied to body
} AFBodyPState_t;


/*
[EN] idAFBody: one rigid body of an articulated figure (a bone/element with mass, inertia and a collision clip
     model). Each body owns its idClipModel (passed to the constructor and deleted in the destructor), keeps two
     kinematic states for double buffering, stores friction/bounce/self-collision settings and per-frame solver
     scratch data. idPhysics_AF owns the bodies and destroys them; bodies are linked by idAFConstraint joints.
     If friction/bouncyness are left at -1, idPhysics_AF::AddBody fills them from the physics defaults.
[RU] idAFBody: одно твёрдое тело сочленённой фигуры (кость/элемент с массой, инерцией и коллизионной
     клип-моделью). Тело владеет своей idClipModel (передаётся в конструктор и удаляется в деструкторе), хранит
     два кинематических состояния для двойного буфера, настройки трения/отскока/самоколлизии и рабочие данные
     решателя на кадр. idPhysics_AF владеет телами и удаляет их; тела связываются ограничениями idAFConstraint.
     Если трение/упругость оставить -1, idPhysics_AF::AddBody заполнит их значениями по умолчанию из физики.
*/
class idAFBody {

	/*
	[EN] Friends: idPhysics_AF owns bodies, sets their friction/clip mask, runs collisions and reads solver data;
	     idAFTree reads and updates I/J/s/lm/tree links during tree factorization and solve.
	[RU] Друзья: idPhysics_AF владеет телами, задаёт трение/маску коллизий, обрабатывает столкновения и читает
	     данные решателя; idAFTree читает и обновляет I/J/s/lm и связи дерева при факторизации и решении.
	*/
	friend class idPhysics_AF;
	friend class idAFTree;

public:
	/*
	[EN] Default constructor: calls Init() to create an empty body named noname with mass 1, zero velocities and no
	     clip model (a clip model must be assigned before the body is added to physics).
	[RU] Конструктор по умолчанию: вызывает Init() и создаёт пустое тело с именем noname, массой 1, нулевыми
	     скоростями и без клип-модели (клип-модель нужно назначить до добавления тела в физику).
	*/
							idAFBody( void );
	/*
	[EN] Constructor: creates a body with the given name, takes ownership of clipModel (must be a non-NULL trace
	     model), computes mass properties from its density with SetDensity() and initializes the current and next
	     states from the clip model's world origin/axis.
	[RU] Конструктор: создаёт тело с заданным именем, забирает во владение clipModel (должна быть не NULL
	     trace-моделью), вычисляет массу и инерцию по плотности через SetDensity() и инициализирует текущее и
	     следующее состояния из мировых начала/осей клип-модели.

	@param name [EN] Body name, unique within the articulated figure.
	@param name [RU] Имя тела, уникальное внутри сочленённой фигуры.
	@param clipModel [EN] Collision model owned by the body after the call (must be non-NULL trace model).
	@param clipModel [RU] Клип-модель, переходящая во владение тела (не NULL trace-модель).
	@param density [EN] Material density used to compute mass and inertia.
	@param density [RU] Плотность материала для вычисления массы и инерции.
	*/
							idAFBody( const idStr &name, idClipModel *clipModel, float density );
	/*
	[EN] Destructor: deletes the owned collision clip model; the physics object and constraints are deleted
	     separately by idPhysics_AF.
	[RU] Деструктор: удаляет принадлежащую телу коллизионную клип-модель; физический объект и ограничения удаляются
	     отдельно в idPhysics_AF.
	*/
							~idAFBody( void );

	/*
	[EN] Init: resets the body to factory defaults: name noname, no parent/clip/constraints/tree,
	     friction/bouncyness -1 (meaning inherit from physics defaults), clipMask 0, zero directions/motors, mass
	     1, identity inertia, zero state vectors, saved = current, flags selfCollision = true and isZero = true.
	[RU] Init: сбрасывает тело к значениям по умолчанию: имя noname, нет родителя/клипа/ограничений/дерева,
	     трение/упругость -1 (наследовать из физики), clipMask 0, нулевые направления/моторы, масса 1, единичная
	     инерция, нулевые состояния, saved = current, флаги selfCollision = true и isZero = true.
	*/
	void					Init( void );
	/*
	[EN] GetName: returns the body name used in AF declarations, lookups and debug output (af_showBodyNames).
	[RU] GetName: возвращает имя тела, используемое в AF-описаниях, поиске и отладке (af_showBodyNames).

	@return [EN] Reference to the body name string.
	@return [RU] Ссылка на строку имени тела.
	*/
	const idStr &			GetName( void ) const { return name; }
	/*
	[EN] GetWorldOrigin: returns the body's current world-space origin from the current state buffer.
	[RU] GetWorldOrigin: возвращает текущее мировое начало тела из буфера текущего состояния.

	@return [EN] Reference to current world origin (Doom units).
	@return [RU] Ссылка на текущее мировое начало (юниты Doom).
	*/
	const idVec3 &			GetWorldOrigin( void ) const { return current->worldOrigin; }
	/*
	[EN] GetWorldAxis: returns the body's current world-space orientation matrix.
	[RU] GetWorldAxis: возвращает текущую матрицу ориентации тела в мире.

	@return [EN] Reference to current world orientation matrix.
	@return [RU] Ссылка на текущую матрицу ориентации в мире.
	*/
	const idMat3 &			GetWorldAxis( void ) const { return current->worldAxis; }
	/*
	[EN] GetLinearVelocity: returns the current linear velocity vector (first 3 components of spatialVelocity) in
	     world units per second.
	[RU] GetLinearVelocity: возвращает текущий вектор линейной скорости (первые 3 компоненты spatialVelocity) в
	     мировых юнитах в секунду.

	@return [EN] Reference to linear velocity inside the current state.
	@return [RU] Ссылка на линейную скорость внутри текущего состояния.
	*/
	const idVec3 &			GetLinearVelocity( void ) const { return current->spatialVelocity.SubVec3(0); }
	/*
	[EN] GetAngularVelocity: returns the current angular velocity vector (last 3 components of spatialVelocity) in
	     radians per second.
	[RU] GetAngularVelocity: возвращает текущий вектор угловой скорости (последние 3 компоненты spatialVelocity) в
	     радианах в секунду.

	@return [EN] Reference to angular velocity inside the current state.
	@return [RU] Ссылка на угловую скорость внутри текущего состояния.
	*/
	const idVec3 &			GetAngularVelocity( void ) const { return current->spatialVelocity.SubVec3(1); }
	/*
	[EN] GetPointVelocity: returns the world-space velocity of a material point of the body at the given world
	     position: linear velocity + angular velocity x (point - origin).
	[RU] GetPointVelocity: возвращает мировую скорость материальной точки тела в заданной мировой позиции: линейная
	     скорость + угловая скорость x (point - origin).

	@param point [EN] World-space point on the body (Doom units).
	@param point [RU] Мировая точка на теле (юниты Doom).
	@return [EN] Velocity of that point in world space (units/second).
	@return [RU] Скорость этой точки в мировых координатах (юниты/с).
	*/
	idVec3					GetPointVelocity( const idVec3 &point ) const;
	/*
	[EN] GetCenterOfMass: returns the stored center of mass offset, which is always zero in practice because
	     SetDensity() forces it to the body origin.
	[RU] GetCenterOfMass: возвращает сохранённое смещение центра масс; на практике оно всегда нулевое, так как
	     SetDensity() приводит центр масс к началу тела.

	@return [EN] Reference to the center-of-mass offset vector.
	@return [RU] Ссылка на вектор смещения центра масс.
	*/
	const idVec3 &			GetCenterOfMass( void ) const { return centerOfMass; }
	/*
	[EN] SetClipModel: adopts a new collision clip model; if the body already owned a different one it is deleted
	     first. Ownership passes to the body and the model is not automatically relinked here.
	[RU] SetClipModel: принимает новую коллизионную клип-модель; если телу уже принадлежала другая, она сначала
	     удаляется. Владение переходит к телу, повторная привязка к миру здесь не выполняется.

	@param clipModel [EN] New clip model owned by the body (may be NULL to clear).
	@param clipModel [RU] Новая клип-модель во владении тела (может быть NULL для очистки).
	*/
	void					SetClipModel( idClipModel *clipModel );
	/*
	[EN] GetClipModel: returns the body's collision clip model pointer (borrowed, owned by this body).
	[RU] GetClipModel: возвращает указатель на коллизионную клип-модель тела (заимствованный, владелец — это тело).

	@return [EN] Pointer to the clip model (may be NULL for a default-constructed body).
	@return [RU] Указатель на клип-модель (может быть NULL у тела, созданного по умолчанию).
	*/
	idClipModel *			GetClipModel( void ) const { return clipModel; }
	/*
	[EN] SetClipMask: sets the collision contents mask for this body and marks clipMaskSet so idPhysics_AF::AddBody
	     will not overwrite it with the physics default.
	[RU] SetClipMask: задаёт маску содержимого коллизий для тела и ставит clipMaskSet, чтобы idPhysics_AF::AddBody
	     не перезаписал её значением по умолчанию.

	@param mask [EN] Bit mask of collision contents this body should collide with (CONTENTS_* bits).
	@param mask [RU] Битовая маска содержимого, с которым тело должно сталкиваться (биты CONTENTS_*).
	*/
	void					SetClipMask( const int mask ) { clipMask = mask; fl.clipMaskSet = true; }
	/*
	[EN] GetClipMask: returns the body's collision contents mask.
	[RU] GetClipMask: возвращает маску содержимого коллизий тела.

	@return [EN] Collision mask bit field.
	@return [RU] Битовое поле маски коллизий.
	*/
	int						GetClipMask( void ) const { return clipMask; }
	/*
	[EN] SetSelfCollision: enables or disables collisions between this body and other bodies of the same
	     articulated figure (effective only when physics selfCollision is on).
	[RU] SetSelfCollision: включает или выключает столкновения этого тела с другими телами той же сочленённой
	     фигуры (работает только при включённой selfCollision физики).

	@param enable [EN] True to let this body collide with sibling bodies.
	@param enable [RU] Истина — разрешить столкновения с другими телами фигуры.
	*/
	void					SetSelfCollision( const bool enable ) { fl.selfCollision = enable; }
	/*
	[EN] SetWorldOrigin: directly overwrites the current-state world origin without updating clip models or
	     contacts (used when posing an animated AF or restoring state).
	[RU] SetWorldOrigin: напрямую перезаписывает мировое начало текущего состояния без обновления клип-моделей и
	     контактов (используется при задании позы анимированной AF или восстановлении состояния).

	@param origin [EN] New world-space origin in Doom units.
	@param origin [RU] Новое мировое начало в юнитах Doom.
	*/
	void					SetWorldOrigin( const idVec3 &origin ) { current->worldOrigin = origin; }
	/*
	[EN] SetWorldAxis: directly overwrites the current-state orientation matrix (used when posing/restoring).
	[RU] SetWorldAxis: напрямую перезаписывает матрицу ориентации текущего состояния (используется при задании
	     позы/восстановлении).

	@param axis [EN] New world-space orientation matrix.
	@param axis [RU] Новая матрица ориентации в мире.
	*/
	void					SetWorldAxis( const idMat3 &axis ) { current->worldAxis = axis; }
	/*
	[EN] SetLinearVelocity: overwrites the linear velocity in the current state. Quirk: the method is declared
	     const but mutates the state through the non-const current pointer.
	[RU] SetLinearVelocity: перезаписывает линейную скорость в текущем состоянии. Особенность: метод объявлен
	     const, но изменяет состояние через неконстантный указатель current.

	@param linear [EN] New linear velocity in world units per second.
	@param linear [RU] Новая линейная скорость в мировых юнитах в секунду.
	*/
	void					SetLinearVelocity( const idVec3 &linear ) const { current->spatialVelocity.SubVec3(0) = linear; }
	/*
	[EN] SetAngularVelocity: overwrites the angular velocity in the current state. Like SetLinearVelocity it is
	     const yet mutates the current state.
	[RU] SetAngularVelocity: перезаписывает угловую скорость в текущем состоянии. Как и SetLinearVelocity, метод
	     const, но изменяет текущее состояние.

	@param angular [EN] New angular velocity in radians per second.
	@param angular [RU] Новая угловая скорость в радианах в секунду.
	*/
	void					SetAngularVelocity( const idVec3 &angular ) const { current->spatialVelocity.SubVec3(1) = angular; }
	/*
	[EN] SetFriction: sets the body's translational, rotational and contact friction values. Values outside [0,1]
	     for linear/angular or negative contact are rejected with a warning and ignored.
	[RU] SetFriction: задаёт линейное, угловое и контактное трение тела. Значения вне [0,1] для linear/angular или
	     отрицательный contact отклоняются с предупреждением и игнорируются.

	@param linear [EN] Linear (translational) friction in [0,1].
	@param linear [RU] Линейное (поступательное) трение в [0,1].
	@param angular [EN] Angular (rotational) friction in [0,1].
	@param angular [RU] Угловое (вращательное) трение в [0,1].
	@param contact [EN] Friction with contacted surfaces, >= 0 (0 disables contact friction).
	@param contact [RU] Трение о поверхности контакта, >= 0 (0 отключает контактное трение).
	*/
	void					SetFriction( float linear, float angular, float contact );
	/*
	[EN] GetContactFriction: returns the contact friction value (already filled from the physics default by AddBody
	     if it was left at -1).
	[RU] GetContactFriction: возвращает значение контактного трения (уже заполнено значением физики по умолчанию в
	     AddBody, если было -1).

	@return [EN] Contact friction coefficient.
	@return [RU] Коэффициент контактного трения.
	*/
	float					GetContactFriction( void ) const { return contactFriction; }
	/*
	[EN] SetBouncyness: sets the restitution/bounce factor of the body. Values outside [0,1] are rejected with a
	     warning.
	[RU] SetBouncyness: задаёт коэффициент отскока тела. Значения вне [0,1] отклоняются с предупреждением.

	@param bounce [EN] Bounce factor in [0,1] (0 = no bounce).
	@param bounce [RU] Коэффициент отскока в [0,1] (0 — без отскока).
	*/
	void					SetBouncyness( float bounce );
	/*
	[EN] GetBouncyness: returns the bounce factor (after AddBody default fill if it was -1).
	[RU] GetBouncyness: возвращает коэффициент отскока (после заполнения по умолчанию в AddBody, если было -1).

	@return [EN] Bounce factor in [0,1].
	@return [RU] Коэффициент отскока в [0,1].
	*/
	float					GetBouncyness( void ) const { return bouncyness; }
	/*
	[EN] SetDensity: computes mass, center of mass and inertia tensor from the clip model volume and the given
	     density, then derives invMass and inverseInertiaTensor. Invalid mass falls back to 1 with identity inertia
	     and a warning; a non-zero center of mass also triggers a warning and is forced to the origin; a diagonal
	     inertia tensor gets a cheap diagonal inverse; inertiaScale can scale the tensor axes.
	[RU] SetDensity: вычисляет массу, центр масс и тензор инерции по объёму клип-модели и заданной плотности, затем
	     находит invMass и inverseInertiaTensor. Некорректная масса заменяется на 1 с единичной инерцией и
	     предупреждением; ненулевой центр масс тоже вызывает предупреждение и обнуляется; для диагонального тензора
	     используется дешёвая диагональная обратная матрица; inertiaScale может масштабировать оси тензора.

	@param density [EN] Material density (mass per cubic world unit).
	@param density [RU] Плотность материала (масса на кубический мировой юнит).
	@param inertiaScale [EN] Optional per-axis scale matrix applied to the inertia tensor (default identity).
	@param inertiaScale [RU] Необязательная матрица масштаба по осям для тензора инерции (по умолчанию единичная).
	*/
	void					SetDensity( float density, const idMat3 &inertiaScale = mat3_identity );
	/*
	[EN] GetInverseMass: returns 1 / mass of the body (used heavily by the solver).
	[RU] GetInverseMass: возвращает 1 / массу тела (часто используется решателем).

	@return [EN] Inverse mass in 1/mass units.
	@return [RU] Обратная масса в единицах 1/масса.
	*/
	float					GetInverseMass( void ) const { return invMass; }
	/*
	[EN] GetInverseWorldInertia: transforms the body-local inverse inertia tensor into world space (axis^T * invI *
	     axis) and returns it by value.
	[RU] GetInverseWorldInertia: переводит локальный обратный тензор инерции в мировые координаты (axis^T * invI *
	     axis) и возвращает по значению.

	@return [EN] 3x3 inverse world inertia tensor.
	@return [RU] Обратный мировой тензор инерции 3x3.
	*/
	idMat3					GetInverseWorldInertia( void ) const { return current->worldAxis.Transpose() * inverseInertiaTensor * current->worldAxis; }

	/*
	[EN] SetFrictionDirection: sets a single friction direction for contact friction (stored in body-local space
	     from the given world direction) and enables the useFrictionDir flag; contact friction then uses one row
	     instead of two.
	[RU] SetFrictionDirection: задаёт единственное направление трения для контакта (сохраняется в локальном
	     пространстве тела из заданного мирового направления) и включает флаг useFrictionDir; контактное трение
	     использует одну строку вместо двух.

	@param dir [EN] Friction direction in world space at call time.
	@param dir [RU] Направление трения в мировых координатах на момент вызова.
	*/
	void					SetFrictionDirection( const idVec3 &dir );
	/*
	[EN] GetFrictionDirection: returns true and the world-space friction direction if a single friction direction
	     was set, otherwise false.
	[RU] GetFrictionDirection: возвращает истину и мировое направление трения, если задано единственное
	     направление, иначе ложь.

	@param dir [EN] Output friction direction in world space (valid only when true is returned).
	@param dir [RU] Выходное направление трения в мировых координатах (действительно только при истинном
	                результате).
	@return [EN] True if useFrictionDir is enabled.
	@return [RU] Истина, если включён useFrictionDir.
	*/
	bool					GetFrictionDirection( idVec3 &dir ) const;

	/*
	[EN] SetContactMotorDirection: sets the direction in which contact friction can actively drive the body (stored
	     in body-local space) and enables useContactMotorDir.
	[RU] SetContactMotorDirection: задаёт направление, в котором контактное трение может активно двигать тело
	     (сохраняется в локальном пространстве тела), и включает useContactMotorDir.

	@param dir [EN] Motor direction in world space at call time.
	@param dir [RU] Направление мотора в мировых координатах на момент вызова.
	*/
	void					SetContactMotorDirection( const idVec3 &dir );
	/*
	[EN] GetContactMotorDirection: returns true and the world-space motor direction if one was set, otherwise
	     false.
	[RU] GetContactMotorDirection: возвращает истину и мировое направление мотора, если оно задано, иначе ложь.

	@param dir [EN] Output motor direction in world space (valid only when true is returned).
	@param dir [RU] Выходное направление мотора в мировых координатах (действительно только при истинном
	                результате).
	@return [EN] True if useContactMotorDir is enabled.
	@return [RU] Истина, если включён useContactMotorDir.
	*/
	bool					GetContactMotorDirection( idVec3 &dir ) const;
	/*
	[EN] SetContactMotorVelocity: sets the target tangential velocity for the contact motor row.
	[RU] SetContactMotorVelocity: задаёт целевую касательную скорость для строки контактного мотора.

	@param vel [EN] Target velocity in world units per second.
	@param vel [RU] Целевая скорость в мировых юнитах в секунду.
	*/
	void					SetContactMotorVelocity( float vel ) { contactMotorVelocity = vel; }
	/*
	[EN] GetContactMotorVelocity: returns the configured contact motor target velocity.
	[RU] GetContactMotorVelocity: возвращает заданную целевую скорость контактного мотора.

	@return [EN] Target velocity in world units per second.
	@return [RU] Целевая скорость в мировых юнитах в секунду.
	*/
	float					GetContactMotorVelocity( void ) const { return contactMotorVelocity; }
	/*
	[EN] SetContactMotorForce: sets the maximum force the contact motor may apply; zero disables the motor row.
	[RU] SetContactMotorForce: задаёт максимальную силу контактного мотора; ноль отключает строку мотора.

	@param force [EN] Maximum motor force (>= 0).
	@param force [RU] Максимальная сила мотора (>= 0).
	*/
	void					SetContactMotorForce( float force ) { contactMotorForce = force; }
	/*
	[EN] GetContactMotorForce: returns the configured maximum contact motor force.
	[RU] GetContactMotorForce: возвращает заданную максимальную силу контактного мотора.

	@return [EN] Maximum motor force.
	@return [RU] Максимальная сила мотора.
	*/
	float					GetContactMotorForce( void ) const { return contactMotorForce; }

	/*
	[EN] AddForce: accumulates an external force applied at a world point into current->externalForce (linear force
	     plus torque = (point - origin) x force).
	[RU] AddForce: добавляет внешнюю силу, приложенную в мировой точке, в current->externalForce (линейная сила
	     плюс момент = (point - origin) x force).

	@param point [EN] Application point in world space.
	@param point [RU] Точка приложения в мировых координатах.
	@param force [EN] Force vector in world space.
	@param force [RU] Вектор силы в мировых координатах.
	*/
	void					AddForce( const idVec3 &point, const idVec3 &force );
	/*
	[EN] InverseWorldSpatialInertiaMultiply: multiplies the 6-component vector v by inverseWorldSpatialInertia into
	     dst. Fast sparse path handles diagonal linear and 3x3 angular blocks; the original non-sparse branch only
	     logs a warning and leaves dst unchanged (spatialInertiaSparse is always true because SetDensity zeroes
	     centerOfMass).
	[RU] InverseWorldSpatialInertiaMultiply: умножает 6-компонентный вектор v на inverseWorldSpatialInertia в dst.
	     Быстрый разреженный путь обрабатывает диагональный линейный и 3x3 угловой блоки; неразреженная ветка в
	     оригинале только пишет предупреждение и не меняет dst (spatialInertiaSparse всегда истинно, так как
	     SetDensity обнуляет centerOfMass).

	@param dst [EN] Output 6-component spatial vector (dst = inverse inertia * v).
	@param dst [RU] Выходной 6-компонентный пространственный вектор (dst = обратная инерция * v).
	@param v [EN] Input array of at least 6 floats: linear part 0..2, angular part 3..5.
	@param v [RU] Входной массив минимум из 6 float: линейная часть 0..2, угловая 3..5.
	*/
	void					InverseWorldSpatialInertiaMultiply( idVecX &dst, const float *v ) const;
	/*
	[EN] GetResponseForce: returns the 6-component force response slot for entry index in the temporary response
	     array. Each entry uses a stride of 8 floats (6 values plus 2 padding for 16-byte alignment); the array
	     points to stack memory allocated in AuxiliaryForces and is valid only during that solve.
	[RU] GetResponseForce: возвращает слот 6-компонентного отклика по силе с номером index во временном массиве
	     response. Шаг между записями — 8 float (6 значений плюс 2 выравнивающих до 16 байт); массив указывает на
	     стек в AuxiliaryForces и действителен только во время этого решения.

	@param index [EN] Zero-based response slot index (0 .. numResponses-1).
	@param index [RU] Индекс слота отклика с нуля (0 .. numResponses-1).
	@return [EN] Reference to the 6-float response force vector.
	@return [RU] Ссылка на 6-компонентный вектор силы отклика.
	*/
	idVec6 &				GetResponseForce( int index ) { return reinterpret_cast<idVec6 &>(response[ index * 8 ]); }

	/*
	[EN] Save: writes only the body's dynamic properties and current state: friction, bouncyness, clip mask,
	     friction/motor directions and parameters, mass/inertia data, current world pose and velocity, external
	     force and at-rest pose. Name, hierarchy and clip model are recreated by the owner;
	     inverseWorldSpatialInertia is recomputed.
	[RU] Save: записывает только динамические свойства тела и текущее состояние: трение, упругость, маску коллизий,
	     направления/параметры трения и мотора, массу/инерцию, текущую мировую позу и скорость, внешнюю силу и позу
	     покоя. Имя, иерархия и клип-модель пересоздаются владельцем; inverseWorldSpatialInertia пересчитывается.

	@param saveFile [EN] Save-game writer.
	@param saveFile [RU] Объект записи сохранения.
	*/
	void					Save( idSaveGame *saveFile );
	/*
	[EN] Restore: reads back everything written by Save() into the same body object (which must already exist with
	     the right name and clip model).
	[RU] Restore: читает обратно всё, что записал Save(), в тот же объект тела (он уже должен существовать с нужным
	     именем и клип-моделью).

	@param saveFile [EN] Save-game reader.
	@param saveFile [RU] Объект чтения сохранения.
	*/
	void					Restore( idRestoreGame *saveFile );

private:
							// properties
	/*
	[EN] name: unique body name inside the articulated figure (default noname).
	[RU] name: уникальное имя тела внутри сочленённой фигуры (по умолчанию noname).
	*/
	idStr					name;						// name of body
	/*
	[EN] parent: parent body in the solver tree during the last BuildTrees(); NULL for tree roots. Set by
	     idPhysics_AF, not by content.
	[RU] parent: родительское тело в дереве решателя после последнего BuildTrees(); NULL для корней дерева.
	     Задаётся idPhysics_AF, а не контентом.
	*/
	idAFBody *				parent;						// parent of this body
	/*
	[EN] children: child bodies connected to this body by primary constraints in the solver tree (rebuilt by
	     BuildTrees()).
	[RU] children: дочерние тела, соединённые с этим первичными ограничениями в дереве решателя (перестраивается в
	     BuildTrees()).
	*/
	idList<idAFBody *>		children;					// children of this body
	/*
	[EN] clipModel: collision model owned by this body (deleted in the destructor and by SetClipModel when
	     replaced).
	[RU] clipModel: коллизионная модель, принадлежащая телу (удаляется деструктором и в SetClipModel при замене).
	*/
	idClipModel *			clipModel;					// model used for collision detection
	/*
	[EN] primaryConstraint: tree constraint linking this body to its parent (the constraint whose body1 is this
	     body); NULL if none.
	[RU] primaryConstraint: ограничение дерева, связывающее тело с родителем (ограничение, у которого body1 — это
	     тело); NULL если нет.
	*/
	idAFConstraint *		primaryConstraint;			// primary constraint (this->constraint->body1 = this)
	/*
	[EN] constraints: all constraints attached to this body (as body1 or body2) for the current tree build.
	[RU] constraints: все ограничения, привязанные к телу (как body1 или body2) в текущей сборке дерева.
	*/
	idList<idAFConstraint *>constraints;				// all constraints attached to this body
	/*
	[EN] tree: solver tree this body belongs to (set by BuildTrees()).
	[RU] tree: дерево решателя, к которому относится тело (задаётся в BuildTrees()).
	*/
	idAFTree *				tree;						// tree structure this body is part of
	/*
	[EN] linearFriction: translational friction factor applied to velocity each frame (default -1 = inherit physics
	     default, which is 0.005).
	[RU] linearFriction: коэффициент поступательного трения, применяемый к скорости каждый кадр (по умолчанию -1 =
	     наследовать значение физики 0.005).
	*/
	float					linearFriction;				// translational friction
	/*
	[EN] angularFriction: rotational friction factor applied to angular velocity each frame (default -1 = inherit
	     physics default 0.005).
	[RU] angularFriction: коэффициент вращательного трения для угловой скорости каждый кадр (по умолчанию -1 =
	     наследовать значение физики 0.005).
	*/
	float					angularFriction;			// rotational friction
	/*
	[EN] contactFriction: Coulomb friction coefficient used when touching surfaces (default -1 = inherit physics
	     default 0.8).
	[RU] contactFriction: коэффициент кулоновского трения при контакте с поверхностями (по умолчанию -1 =
	     наследовать значение физики 0.8).
	*/
	float					contactFriction;			// friction with contact surfaces
	/*
	[EN] bouncyness: bounce/restitution factor in [0,1] (default -1 = inherit physics default 0.4).
	[RU] bouncyness: коэффициент отскока в [0,1] (по умолчанию -1 = наследовать значение физики 0.4).
	*/
	float					bouncyness;					// bounce
	/*
	[EN] clipMask: collision contents bit mask (what this body collides with); default 0 but filled from the
	     physics clipMask in AddBody when clipMaskSet is false.
	[RU] clipMask: битовая маска содержимого коллизий (с чем сталкивается тело); по умолчанию 0, но в AddBody
	     заполняется clipMask физики, если clipMaskSet ложно.
	*/
	int						clipMask;					// contents this body collides with
	/*
	[EN] frictionDir: single contact friction direction stored in body-local space (used when fl.useFrictionDir is
	     true).
	[RU] frictionDir: единственное направление контактного трения в локальном пространстве тела (используется при
	     fl.useFrictionDir).
	*/
	idVec3					frictionDir;				// specifies a single direction of friction in body space
	/*
	[EN] contactMotorDir: contact motor drive direction stored in body-local space (used when fl.useContactMotorDir
	     is true).
	[RU] contactMotorDir: направление тяги контактного мотора в локальном пространстве тела (используется при
	     fl.useContactMotorDir).
	*/
	idVec3					contactMotorDir;			// contact motor direction
	/*
	[EN] contactMotorVelocity: desired tangential velocity for the contact motor (c1 value of its LCP row).
	[RU] contactMotorVelocity: желаемая касательная скорость контактного мотора (значение c1 его строки LCP).
	*/
	float					contactMotorVelocity;		// contact motor velocity
	/*
	[EN] contactMotorForce: maximum force of the contact motor (LCP bounds +/- this value); 0 disables the motor.
	[RU] contactMotorForce: максимальная сила контактного мотора (границы LCP +/- это значение); 0 отключает мотор.
	*/
	float					contactMotorForce;			// maximum force applied to reach the motor velocity

							// derived properties
	/*
	[EN] mass: body mass derived from density and clip model volume (>= 1 fallback on invalid mass).
	[RU] mass: масса тела, вычисленная по плотности и объёму клип-модели (при некорректной массе подставляется 1).
	*/
	float					mass;						// mass of body
	/*
	[EN] invMass: 1 / mass, precomputed for the solver.
	[RU] invMass: 1 / mass, заранее вычислено для решателя.
	*/
	float					invMass;					// inverse mass
	/*
	[EN] centerOfMass: center-of-mass offset; always zeroed in SetDensity() because the solver assumes the body
	     origin is the center of mass.
	[RU] centerOfMass: смещение центра масс; всегда обнуляется в SetDensity(), так как решатель считает начало тела
	     центром масс.
	*/
	idVec3					centerOfMass;				// center of mass of body
	/*
	[EN] inertiaTensor: body-local 3x3 inertia tensor from SetDensity() (possibly scaled by inertiaScale).
	[RU] inertiaTensor: локальный тензор инерции 3x3 из SetDensity() (возможно, масштабированный inertiaScale).
	*/
	idMat3					inertiaTensor;				// inertia tensor
	/*
	[EN] inverseInertiaTensor: inverse of inertiaTensor in body-local space.
	[RU] inverseInertiaTensor: обратная матрица к inertiaTensor в локальном пространстве тела.
	*/
	idMat3					inverseInertiaTensor;		// inverse inertia tensor

							// physics state
	/*
	[EN] state[2]: double buffer of kinematic states; current and next point to these two entries and are swapped
	     after every simulation frame.
	[RU] state[2]: двойной буфер кинематических состояний; current и next указывают на эти два элемента и меняются
	     местами после каждого кадра симуляции.
	*/
	AFBodyPState_t			state[2];
	/*
	[EN] current: pointer to the active state entry (state[0] or state[1]); all Get and Set methods read or write
	     through it.
	[RU] current: указатель на активное состояние (state[0] или state[1]); все методы Get и Set читают или пишут
	     через него.
	*/
	AFBodyPState_t *		current;					// current physics state
	/*
	[EN] next: pointer to the other state entry where Evolve() writes the integrated state of the next frame.
	[RU] next: указатель на вторую запись состояния, куда Evolve() пишет проинтегрированное состояние следующего
	     кадра.
	*/
	AFBodyPState_t *		next;						// next physics state
	/*
	[EN] saved: snapshot of the current state taken by idPhysics_AF::SaveState() and restored by RestoreState().
	[RU] saved: снимок текущего состояния, сохраняемый idPhysics_AF::SaveState() и восстанавливаемый
	     RestoreState().
	*/
	AFBodyPState_t			saved;						// saved physics state
	/*
	[EN] atRestOrigin: world origin recorded when the at-rest test starts (or each no-move window), used by
	     TestIfAtRest to measure total drift.
	[RU] atRestOrigin: мировое начало, записанное при старте проверки покоя (или в каждом окне неподвижности),
	     используется TestIfAtRest для измерения смещения.
	*/
	idVec3					atRestOrigin;				// origin at rest
	/*
	[EN] atRestAxis: world orientation recorded together with atRestOrigin to measure total rotation during the
	     at-rest test.
	[RU] atRestAxis: мировая ориентация, записанная вместе с atRestOrigin для измерения полного поворота при
	     проверке покоя.
	*/
	idMat3					atRestAxis;					// axis at rest

							// simulation variables used during calculations
	/*
	[EN] inverseWorldSpatialInertia: 6x6 inverse spatial inertia in world space (rebuilt by EvaluateBodies each
	     frame from mass/inertia and world axis).
	[RU] inverseWorldSpatialInertia: обратная пространственная инерция 6x6 в мировых координатах (пересчитывается
	     EvaluateBodies каждый кадр из массы/инерции и мировой ориентации).
	*/
	idMatX					inverseWorldSpatialInertia;	// inverse spatial inertia in world space
	/*
	[EN] I, invI: 6x6 spatial inertia in world space and its inverse (or effective inverse after tree elimination);
	     scratch used by tree factor/solve.
	[RU] I, invI: пространственная инерция 6x6 в мире и её обратная матрица (или эффективная обратная после
	     исключения дерева); рабочие данные факторизации/решения дерева.
	*/
	idMatX					I, invI;					// transformed inertia
	/*
	[EN] J: body matrix mapping constraint rows to body impulses during the tree solve (built from the primary
	     constraint Jacobian and invI).
	[RU] J: матрица тела, отображающая строки ограничений в импульсы тела при решении дерева (строится из якобиана
	     первичного ограничения и invI).
	*/
	idMatX					J;							// transformed constraint matrix
	/*
	[EN] s: 6-component temporary solution/work vector for tree factor and solve steps.
	[RU] s: временный рабочий вектор решения на 6 компонент для шагов факторизации и решения дерева.
	*/
	idVecX					s;							// temp solution
	/*
	[EN] totalForce: 6-component total force on the body (externalForce + auxiliary constraint forces + primary
	     constraint forces).
	[RU] totalForce: полная 6-компонентная сила на теле (externalForce + силы вспомогательных ограничений + силы
	     первичных ограничений).
	*/
	idVecX					totalForce;					// total force acting on body
	/*
	[EN] auxForce: 6-component force accumulated from auxiliary (LCP) constraints during AuxiliaryForces; zeroed in
	     EvaluateBodies every frame.
	[RU] auxForce: 6-компонентная сила, накопленная от вспомогательных (LCP) ограничений в AuxiliaryForces;
	     обнуляется в EvaluateBodies каждый кадр.
	*/
	idVecX					auxForce;					// force from auxiliary constraints
	/*
	[EN] acceleration: 6-component spatial acceleration (linear + angular) computed by the tree solver for the
	     current step.
	[RU] acceleration: 6-компонентное пространственное ускорение (линейное + угловое), вычисляемое решателем дерева
	     на текущий шаг.
	*/
	idVecX					acceleration;				// acceleration
	/*
	[EN] response: temporary pointer to stack-allocated response forces (6 values per auxiliary row, stride 8
	     floats) used while solving auxiliary constraints; cleared to NULL after the solve.
	[RU] response: временный указатель на стековый массив сил отклика (6 значений на вспомогательную строку, шаг 8
	     float), используемый при решении вспомогательных ограничений; после решения сбрасывается в NULL.
	*/
	float *					response;					// forces on body in response to auxiliary constraint forces
	/*
	[EN] responseIndex: temporary pointer to the auxiliary constraint index stored beside each response entry; also
	     cleared to NULL after the solve.
	[RU] responseIndex: временный указатель на индекс вспомогательного ограничения рядом с каждой записью отклика;
	     тоже сбрасывается в NULL после решения.
	*/
	int *					responseIndex;				// index to response forces
	/*
	[EN] numResponses: number of valid entries currently stored in response/responseIndex during the auxiliary
	     solve.
	[RU] numResponses: число действительных записей в response/responseIndex во время вспомогательного решения.
	*/
	int						numResponses;				// number of response forces
	/*
	[EN] maxAuxiliaryIndex: largest index of an auxiliary constraint acting on this body (for symmetry pruning).
	[RU] maxAuxiliaryIndex: наибольший индекс вспомогательного ограничения, действующего на это тело (для отсечения
	     по симметрии).
	*/
	int						maxAuxiliaryIndex;			// largest index of an auxiliary constraint constraining this body
	/*
	[EN] maxSubTreeAuxiliaryIndex: largest maxAuxiliaryIndex among this body and all its descendants in the tree
	     (computed by SetMaxSubTreeAuxiliaryIndex).
	[RU] maxSubTreeAuxiliaryIndex: наибольший maxAuxiliaryIndex среди этого тела и всех его потомков в дереве
	     (считается в SetMaxSubTreeAuxiliaryIndex).
	*/
	int						maxSubTreeAuxiliaryIndex;	// largest index of an auxiliary constraint constraining this body or one of it's children

	struct bodyFlags_s {
		/*
		[EN] clipMaskSet flag: true if SetClipMask() was called explicitly, so AddBody keeps the custom mask instead
		     of copying the physics default.
		[RU] Флаг clipMaskSet: истина, если SetClipMask() вызывался явно, и AddBody сохраняет пользовательскую маску
		     вместо копирования значения физики.
		*/
		bool				clipMaskSet			: 1;	// true if this body has a clip mask set
		/*
		[EN] selfCollision flag: true if this body may collide with other bodies of the same AF (default true in
		     Init).
		[RU] Флаг selfCollision: истина, если тело может сталкиваться с другими телами той же AF (по умолчанию истина
		     в Init).
		*/
		bool				selfCollision		: 1;	// true if this body can collide with other bodies of this AF
		/*
		[EN] spatialInertiaSparse flag: true when inverseWorldSpatialInertia is block-sparse (center of mass at
		     origin) and the fast multiply path may be used.
		[RU] Флаг spatialInertiaSparse: истина, когда inverseWorldSpatialInertia блочно-разреженная (центр масс в
		     начале) и можно использовать быстрый путь умножения.
		*/
		bool				spatialInertiaSparse: 1;	// true if the spatial inertia matrix is sparse
		/*
		[EN] useFrictionDir flag: true if a single contact friction direction (frictionDir) was configured.
		[RU] Флаг useFrictionDir: истина, если задано единственное направление контактного трения (frictionDir).
		*/
		bool				useFrictionDir		: 1;	// true if a single friction direction should be used
		/*
		[EN] useContactMotorDir flag: true if a contact motor direction (contactMotorDir) was configured.
		[RU] Флаг useContactMotorDir: истина, если задано направление контактного мотора (contactMotorDir).
		*/
		bool				useContactMotorDir	: 1;	// true if a contact motor should be used
		/*
		[EN] isZero flag: tree-solve hint that the body work vector s is zero and can be skipped (default true after
		     Init).
		[RU] Флаг isZero: подсказка решателю дерева, что рабочий вектор тела s нулевой и его можно пропустить (по
		     умолчанию истина после Init).
		*/
		bool				isZero				: 1;	// true if 's' is zero during calculations
	} fl;
};


//===============================================================
//
//	idAFTree
//
//===============================================================

/*
[EN] idAFTree: solver tree for one connected hierarchy of bodies linked by primary constraints (typically a
     kinematic chain or branching skeleton, e.g. a ragdoll limb tree). When af_useLinearTime is on, each tree
     holds one root body and its descendants in parent-before-child order; the O(n) tree algorithm factors the
     primary-constraint system (Factor), propagates impulses (Solve), computes impulses of each auxiliary
     constraint row on the tree (Response) and calculates body forces (CalculateForces). idPhysics_AF owns the
     trees (trees.DeleteContents in its destructor) and creates them in BuildTrees(). If af_useLinearTime is
     off, every body gets its own one-element tree and all constraints are auxiliary.
[RU] idAFTree: дерево решателя для одной связной иерархии тел, соединённых первичными ограничениями (обычно
     кинематическая цепь или ветвящийся скелет, например дерево конечностей ragdoll). При включённом
     af_useLinearTime каждое дерево хранит корневое тело и его потомков в порядке «родитель раньше ребёнка»;
     линейный по числу тел алгоритм факторизует систему первичных ограничений (Factor), распространяет импульсы
     (Solve), считает импульсы каждой строки вспомогательного ограничения на дерево (Response) и вычисляет силы
     на телах (CalculateForces). idPhysics_AF владеет деревьями (trees.DeleteContents в деструкторе) и создаёт
     их в BuildTrees(). Если af_useLinearTime выключен, каждое тело получает отдельное дерево из одного
     элемента, а все ограничения становятся вспомогательными.
*/
class idAFTree {
	/*
	[EN] Friend declaration: idPhysics_AF creates trees, appends sorted bodies and calls the solver methods;
	     outside code cannot touch the tree internals.
	[RU] Объявление друга: idPhysics_AF создаёт деревья, заполняет sortedBodies и вызывает методы решателя; внешний
	     код не имеет доступа к внутренностям дерева.
	*/
	friend class idPhysics_AF;

public:
	/*
	[EN] Factor: walks the tree from leaves to root and computes the effective inverse inertia invI and transformed
	     Jacobian J for every primary constraint and body (the O(n) tree factorization step). Logs warnings if a
	     matrix cannot be inverted.
	[RU] Factor: обходит дерево от листьев к корню и вычисляет эффективную обратную инерцию invI и преобразованный
	     якобиан J для каждого первичного ограничения и тела (линейная факторизация дерева). Пишет предупреждения,
	     если матрицу не удалось обратить.
	*/
	void					Factor( void ) const;
	/*
	[EN] Solve: solves the primary-constraint system over the tree (leaves-to-root accumulation, then
	     root-to-leaves back substitution), storing multipliers in each constraint's lm and work vectors in s.
	     auxiliaryIndex lets the symmetry optimization skip subtrees unaffected by auxiliary constraints up to that
	     index.
	[RU] Solve: решает систему первичных ограничений по дереву (накопление от листьев к корню, затем обратная
	     подстановка от корня к листьям), записывая множители в lm ограничений и рабочие векторы в s.
	     auxiliaryIndex позволяет оптимизации по симметрии пропускать поддеревья, не затронутые вспомогательными
	     ограничениями до этого индекса.

	@param auxiliaryIndex [EN] Index of the auxiliary constraint currently being processed (0 for a full solve);
	                        rows with tree indices below it can be skipped when af_useSymmetry is enabled.
	@param auxiliaryIndex [RU] Индекс текущего обрабатываемого вспомогательного ограничения (0 для полного
	                        решения); строки с индексами дерева ниже него можно пропускать при включённом
	                        af_useSymmetry.
	*/
	void					Solve( int auxiliaryIndex = 0 ) const;
	/*
	[EN] Response: computes the forces produced on every body of the tree by applying a unit impulse from one row
	     of an auxiliary constraint (using the already factored tree), storing 6-float response entries and
	     auxiliary index tags in the bodies for the LCP matrix build.
	[RU] Response: вычисляет силы на каждом теле дерева от единичного импульса одной строки вспомогательного
	     ограничения (по уже факторизованному дереву) и складывает 6-компонентные отклики с индексами
	     вспомогательных ограничений в тела для построения матрицы LCP.

	@param constraint [EN] Auxiliary constraint whose row force is being tested.
	@param constraint [RU] Вспомогательное ограничение, сила строки которого проверяется.
	@param row [EN] Row index inside that constraint's J1/J2 matrices.
	@param row [RU] Индекс строки в матрицах J1/J2 этого ограничения.
	@param auxiliaryIndex [EN] Index of this auxiliary constraint in the auxiliary solve.
	@param auxiliaryIndex [RU] Индекс этого вспомогательного ограничения во вспомогательном решении.
	*/
	void					Response( const idAFConstraint *constraint, int row, int auxiliaryIndex ) const;
	/*
	[EN] CalculateForces: computes body accelerations from total forces and velocities, solves the primary
	     constraints through the tree and adds the resulting primary constraint forces (Jacobian^T * lm) to each
	     body's totalForce.
	[RU] CalculateForces: вычисляет ускорения тел по суммарным силам и скоростям, решает первичные ограничения по
	     дереву и добавляет полученные силы первичных ограничений (Jacobian^T * lm) в totalForce каждого тела.

	@param timeStep [EN] Simulation step in seconds used for the 1/timeStep terms and velocity bias.
	@param timeStep [RU] Шаг симуляции в секундах для членов 1/timeStep и скоростной поправки.
	*/
	void					CalculateForces( float timeStep ) const;
	/*
	[EN] SetMaxSubTreeAuxiliaryIndex: walks the tree from leaves to root and sets each body's
	     maxSubTreeAuxiliaryIndex to the maximum of its own maxAuxiliaryIndex and all children's values (symmetry
	     pruning bound).
	[RU] SetMaxSubTreeAuxiliaryIndex: обходит дерево от листьев к корню и задаёт каждому телу
	     maxSubTreeAuxiliaryIndex как максимум его maxAuxiliaryIndex и значений всех детей (граница для отсечения
	     по симметрии).
	*/
	void					SetMaxSubTreeAuxiliaryIndex( void );
	/*
	[EN] SortBodies: finds the root body (the one without a parent; errors out if none exists), clears sortedBodies
	     and rebuilds the list with SortBodies_r so every parent precedes its children.
	[RU] SortBodies: находит корневое тело (без родителя; при отсутствии — ошибка), очищает sortedBodies и заново
	     заполняет список через SortBodies_r так, чтобы каждый родитель шёл раньше детей.
	*/
	void					SortBodies( void );
	/*
	[EN] SortBodies_r: recursive helper for SortBodies: appends all direct children of body to sortedList, then
	     recurses into each child (depth-first ordering with parents before children).
	[RU] SortBodies_r: рекурсивный помощник SortBodies: добавляет всех непосредственных детей body в sortedList,
	     затем рекурсивно обходит каждого ребёнка (обход в глубину, родители раньше детей).

	@param sortedList [EN] Growing list of bodies in parent-before-child order.
	@param sortedList [RU] Растущий список тел в порядке «родитель раньше ребёнка».
	@param body [EN] Current node whose children are appended now.
	@param body [RU] Текущий узел, чьи дети добавляются сейчас.
	*/
	void					SortBodies_r( idList<idAFBody*>&sortedList, idAFBody *body );
	/*
	[EN] DebugDraw: draws one debug arrow per non-root body from its parent's world origin to its own world origin
	     (enabled by af_showTrees or af_showActive).
	[RU] DebugDraw: рисует по одной отладочной стрелке для каждого некорневого тела от мирового начала родителя к
	     своему мировому началу (включается af_showTrees или af_showActive).

	@param color [EN] RGBA debug line color.
	@param color [RU] Цвет отладочной линии RGBA.
	*/
	void					DebugDraw( const idVec4 &color ) const;

private:
	/*
	[EN] sortedBodies: bodies of this tree ordered parent-before-child (root first); built by SortBodies() and
	     traversed forward/backward by Factor/Solve.
	[RU] sortedBodies: тела этого дерева в порядке «родитель раньше ребёнка» (корень первым); строится SortBodies()
	     и обходится вперёд/назад в Factor/Solve.
	*/
	idList<idAFBody *>		sortedBodies;
};


//===============================================================
//
//	idPhysics_AF
//
//===============================================================

/*
[EN] AFPState_t: per-figure simulation state used for resting/sleeping, activation timing and pusher velocity.
     idPhysics_AF keeps current and saved copies (saved is used by SaveState/RestoreState and serialization).
[RU] AFPState_t: состояние симуляции фигуры для отдыха/сна, времени активации и скорости толкателя. idPhysics_AF
     хранит копии current и saved (saved используется SaveState/RestoreState и сериализацией).
*/
typedef struct AFPState_s {
	/*
	[EN] atRest: -1 when the figure is active (simulated every frame); otherwise the gameLocal.time value in
	     milliseconds when it came to rest. While >= 0, Evaluate() skips the simulation.
	[RU] atRest: -1, когда фигура активна (симулируется каждый кадр); иначе значение gameLocal.time в
	     миллисекундах, когда фигура остановилась. Пока >= 0, Evaluate() пропускает симуляцию.
	*/
	int						atRest;						// >= 0 if articulated figure is at rest
	/*
	[EN] noMoveTime: accumulated time in seconds during the current rest-detection window while bodies are nearly
	     still; compared against the physics noMoveTime threshold in TestIfAtRest.
	[RU] noMoveTime: накопленное время в секундах в текущем окне проверки покоя, пока тела почти неподвижны;
	     сравнивается с порогом noMoveTime физики в TestIfAtRest.
	*/
	float					noMoveTime;					// time the articulated figure is hardly moving
	/*
	[EN] activateTime: seconds since the figure was last activated (reset in Activate); used with minMoveTime
	     (never rest before) and maxMoveTime (always rest after).
	[RU] activateTime: секунды с последней активации фигуры (сбрасывается в Activate); используется с minMoveTime
	     (не засыпать раньше) и maxMoveTime (засыпать после).
	*/
	float					activateTime;				// time since last activation
	/*
	[EN] lastTimeStep: time step in seconds used by the last Evaluate (scaled by timeScale); consumed by
	     EvaluateContacts. Quirk: the constructor initializes it to USERCMD_MSEC, a millisecond constant (1000 /
	     USERCMD_HZ), before the first Evaluate overwrites it with seconds.
	[RU] lastTimeStep: шаг времени в секундах, использованный последним Evaluate (с учётом timeScale); читается в
	     EvaluateContacts. Особенность: конструктор инициализирует поле значением USERCMD_MSEC — константой в
	     миллисекундах (1000 / USERCMD_HZ), пока первый Evaluate не перезапишет его секундами.
	*/
	float					lastTimeStep;				// last time step
	/*
	[EN] pushVelocity: 6-component velocity (linear + angular) with which the figure is being pushed/moved
	     externally; subtracted before the solve and added back after, then zeroed.
	[RU] pushVelocity: 6-компонентная скорость (линейная + угловая), с которой фигуру толкают/двигают извне;
	     вычитается перед решением, добавляется обратно после и затем обнуляется.
	*/
	idVec6					pushVelocity;				// velocity with which the af is pushed
} AFPState_t;

/*
[EN] AFCollision_t: one collision detected between the current and next state of a body during
     CheckForCollisions(); collected for the frame and processed later by ApplyCollisions/CollisionImpulse.
[RU] AFCollision_t: одно столкновение, найденное между текущим и следующим состоянием тела в
     CheckForCollisions(); накапливается за кадр и обрабатывается в ApplyCollisions/CollisionImpulse.
*/
typedef struct AFCollision_s {
	/*
	[EN] trace: collision query result giving impact fraction, end position/orientation, hit entity, surface normal
	     and contact point.
	[RU] trace: результат запроса коллизий: доля до удара, конечные позиция/ориентация, задетая сущность, нормаль
	     поверхности и точка контакта.
	*/
	trace_t					trace;
	/*
	[EN] body: the articulated-figure body that collided (not owned).
	[RU] body: тело сочленённой фигуры, столкнувшееся с препятствием (не владеется).
	*/
	idAFBody *				body;
} AFCollision_t;


/*
[EN] idPhysics_AF: physics object of an articulated figure (ragdoll, vehicle, chain, animated AF entity). It
     owns all rigid bodies (bodies), all persistent constraints (constraints), the per-frame/derived constraint
     lists (primary, auxiliary, frame, contact), the solver trees (trees) and the LCP solver (lcp, allocated by
     idLCP::AllocSymmetric()). The owning entity (for example idAFEntity_Base in AFEntity.cpp) creates the
     physics object, adds bodies/constraints parsed from .af declarations, and calls Evaluate() every game frame
     through the entity physics loop. Typical mod workflow: edit an .af file (bodies, constraints, friction,
     limits) or tune entity cvars/spawnargs, not the C++ class; diagnostics can be turned on with
     af_showBodies/af_showConstraints/af_showLimits/af_showTotalMass and solver options with
     af_useLinearTime/af_useSymmetry/af_useImpulseFriction.
[RU] idPhysics_AF: физический объект сочленённой фигуры (ragdoll, транспорт, цепь, анимированная AF-сущность).
     Владеет всеми твёрдыми телами (bodies), всеми постоянными ограничениями (constraints), списками
     первичных/вспомогательных/кадровых/контактных ограничений, деревьями решателя (trees) и LCP-решателем (lcp,
     создаётся idLCP::AllocSymmetric()). Сущность-владелец (например idAFEntity_Base в AFEntity.cpp) создаёт
     физический объект, добавляет тела/ограничения из .af-описаний и вызывает Evaluate() каждый игровой кадр
     через цикл физики сущностей. Обычный путь моддера: править .af-файл (тела, ограничения, трение, лимиты) или
     настраивать cvar-ы/спавн-аргументы сущности, а не C++ класс; диагностика включается
     af_showBodies/af_showConstraints/af_showLimits/af_showTotalMass, а опции решателя —
     af_useLinearTime/af_useSymmetry/af_useImpulseFriction.
*/
class idPhysics_AF : public idPhysics_Base {

public:
	/*
	[EN] CLASS_PROTOTYPE: registers idPhysics_AF in the Doom 3 class/reflection system (paired with
	     CLASS_DECLARATION in Physics_AF.cpp); macro is unchanged.
	[RU] CLASS_PROTOTYPE: регистрирует idPhysics_AF в системе классов/рефлексии Doom 3 (в паре с CLASS_DECLARATION
	     в Physics_AF.cpp); макрос не изменён.
	*/
	CLASS_PROTOTYPE( idPhysics_AF );

	/*
	[EN] Constructor: clears all lists, allocates the symmetric LCP solver, sets current.atRest = -1 (active),
	     lastTimeStep = USERCMD_MSEC (note: a millisecond value even though lastTimeStep normally holds seconds),
	     saved = current, default frictions (linear 0.005, angular 0.005, contact 0.8), bouncyness 0.4,
	     forceTotalMass -1, suspend thresholds/timeouts, timeScale 1, friction scales/dents 0,
	     collision/selfCollision/comeToRest/linearTime true, noImpact/worldConstraintsLocked/forcePushable false
	     and masterBody NULL.
	[RU] Конструктор: очищает все списки, создаёт симметричный LCP-решатель, ставит current.atRest = -1 (активна),
	     lastTimeStep = USERCMD_MSEC (замечание: значение в миллисекундах, хотя обычно lastTimeStep хранит
	     секунды), saved = current, трение по умолчанию (линейное 0.005, угловое 0.005, контактное 0.8), упругость
	     0.4, forceTotalMass -1, пороги/таймауты засыпания, timeScale 1, масштабы/зубцы трения 0,
	     collision/selfCollision/comeToRest/linearTime = true, noImpact/worldConstraintsLocked/forcePushable =
	     false и masterBody = NULL.
	*/
							idPhysics_AF( void );
	/*
	[EN] Destructor: deletes all tree objects, all bodies (which delete their clip models), all persistent
	     constraints, all cached contact constraint objects and the LCP solver, plus masterBody if one was created
	     by SetMaster().
	[RU] Деструктор: удаляет все деревья, все тела (вместе с их клип-моделями), все постоянные ограничения,
	     кэшированные контактные ограничения и LCP-решатель, а также masterBody, если он был создан через
	     SetMaster().
	*/
							~idPhysics_AF( void );

	/*
	[EN] Save: serializes the physics state for save games: current and saved AFPState_t, all bodies, optional
	     masterBody, all persistent constraints and the tuning properties (friction, mass settings, suspend
	     metrics, time scale/ramp, friction scales and dents, flags). The AF structure itself is expected to be
	     rebuilt by the owner entity from its declarations.
	[RU] Save: сериализует состояние физики для сохранений: current и saved AFPState_t, все тела, необязательный
	     masterBody, все постоянные ограничения и настраиваемые свойства (трение, массу, параметры засыпания,
	     timeScale/рампу, масштабы и зубцы трения, флаги). Сама структура AF предполагается воссоздаваемой
	     сущностью-владельцем по её описанию.

	@param savefile [EN] Save-game writer.
	@param savefile [RU] Объект записи сохранения.
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	[EN] Restore: reads everything written by Save() back into the existing bodies/constraints (counts must match),
	     recreates masterBody if saved, marks changedAF = true so trees are rebuilt, and calls UpdateClipModels().
	[RU] Restore: читает обратно всё записанное Save() в уже существующие тела/ограничения (число должно
	     совпадать), пересоздаёт masterBody при необходимости, ставит changedAF = true для перестройки деревьев и
	     вызывает UpdateClipModels().

	@param savefile [EN] Save-game reader.
	@param savefile [RU] Объект чтения сохранения.
	*/
	void					Restore( idRestoreGame *savefile );

							// initialisation
	/*
	[EN] AddBody: registers a body with the articulated figure. Body ids are assigned in insertion order starting
	     at 0 (the first body added becomes id 0, which is also the reference body used by
	     SetOrigin/SetAxis/GetBounds). Takes ownership of the body. Errors if the body has no clip model or if its
	     pointer/name already exists. Sets the clip model id, fills friction with the physics defaults when
	     linearFriction < 0, fills bouncyness when < 0 and clipMask when not explicitly set, appends to bodies and
	     marks the AF as changed so trees rebuild.
	[RU] AddBody: добавляет тело в сочленённую фигуру. Id тел назначаются по порядку добавления с нуля (первое
	     добавленное тело получает id 0; это же опорное тело для SetOrigin/SetAxis/GetBounds). Забирает тело во
	     владение. Ошибка, если у тела нет клип-модели или его указатель/имя уже существуют. Задаёт id клип-модели,
	     заполняет трение значениями физики по умолчанию при linearFriction < 0, упругость при < 0 и clipMask, если
	     маска не задана явно, добавляет тело в bodies и помечает AF изменённой для перестройки деревьев.

	@param body [EN] Body to add (must be non-NULL, have a clip model and unique name/pointer).
	@param body [RU] Добавляемое тело (не NULL, с клип-моделью и уникальными именем/указателем).
	@return [EN] Numeric id assigned to the body (its index in bodies).
	@return [RU] Числовой id, присвоенный телу (его индекс в bodies).
	*/
	int						AddBody( idAFBody *body );	// returns body id
	/*
	[EN] AddConstraint: adds a persistent constraint to the figure. Errors if the same object or a constraint with
	     the same name already exists, if body1 is NULL or not part of this figure, if body2 is non-NULL and not
	     part of the figure, or if body1 == body2. Sets constraint->physics and marks the AF changed.
	[RU] AddConstraint: добавляет постоянное ограничение в фигуру. Ошибка, если тот же объект или ограничение с тем
	     же именем уже есть, если body1 == NULL или не входит в фигуру, если body2 не NULL и не входит в фигуру или
	     если body1 == body2. Задаёт constraint->physics и помечает AF изменённой.

	@param constraint [EN] Constraint to add (owned by the physics object afterwards).
	@param constraint [RU] Добавляемое ограничение (после вызова принадлежит физическому объекту).
	*/
	void					AddConstraint( idAFConstraint *constraint );
	/*
	[EN] AddFrameConstraint: registers a temporary constraint that lives only for the current simulation frame
	     (limits, friction rows, steering, suspension, contacts). It is appended to frameConstraints, picked up by
	     AddFrameConstraints() before the solve and discarded by RemoveFrameConstraints() after it, so the caller
	     keeps ownership of the object.
	[RU] AddFrameConstraint: регистрирует временное ограничение, живущее только текущий кадр (лимиты, строки
	     трения, рулевое управление, подвеска, контакты). Оно добавляется в frameConstraints, подключается к
	     решению в AddFrameConstraints() и удаляется из списка в RemoveFrameConstraints(), поэтому владельцем
	     остаётся вызывающий код.

	@param constraint [EN] Temporary constraint to include in this frame's auxiliary solve.
	@param constraint [RU] Временное ограничение для вспомогательного решения этого кадра.
	*/
	void					AddFrameConstraint( idAFConstraint *constraint );
							// force a body to have a certain id
	/*
	[EN] ForceBodyId: moves a body to a specific index in the bodies array by swapping it with the body currently
	     at newId, so references from animation joint mods remain valid. Errors if the body is not part of the
	     figure. Quirk: the original does not update clipModel ids or check newId bounds when swapping.
	[RU] ForceBodyId: перемещает тело на заданный индекс в массиве bodies, меняя его местами с телом на позиции
	     newId, чтобы ссылки из анимационных joint mod оставались корректными. Ошибка, если тело не входит в
	     фигуру. Особенность: в оригинале при обмене не обновляются id клип-моделей и не проверяется граница newId.

	@param body [EN] Body already added to this figure.
	@param body [RU] Тело, уже добавленное в эту фигуру.
	@param newId [EN] Desired index in the bodies array (must be an existing index).
	@param newId [RU] Желаемый индекс в массиве bodies (должен быть существующим индексом).
	*/
	void					ForceBodyId( idAFBody *body, int newId );
							// get body or constraint id
	/*
	[EN] GetBodyId: finds the numeric id of a body pointer. Returns -1 for a NULL pointer; a non-NULL body that is
	     not in bodies triggers an error (gameLocal.Error).
	[RU] GetBodyId: находит числовой id тела по указателю. Возвращает -1 для NULL; для ненулевого указателя,
	     отсутствующего в bodies, вызывает ошибку (gameLocal.Error).

	@param body [EN] Body pointer to look up (may be NULL).
	@param body [RU] Указатель на тело для поиска (может быть NULL).
	@return [EN] Body id, or -1 if body is NULL.
	@return [RU] Id тела или -1, если body == NULL.
	*/
	int						GetBodyId( idAFBody *body ) const;
	/*
	[EN] GetBodyId: case-insensitive lookup of a body id by name; calls gameLocal.Error if no body has that name
	     (returns 0 afterwards).
	[RU] GetBodyId: регистронезависимый поиск id тела по имени; при отсутствии имени вызывает gameLocal.Error (и
	     возвращает 0).

	@param bodyName [EN] Body name from the AF declaration.
	@param bodyName [RU] Имя тела из AF-описания.
	@return [EN] Body id (0..GetNumBodies()-1).
	@return [RU] Id тела (0..GetNumBodies()-1).
	*/
	int						GetBodyId( const char *bodyName ) const;
	/*
	[EN] GetConstraintId: finds the numeric id of a persistent constraint pointer; returns -1 for NULL and calls
	     gameLocal.Error for a non-NULL pointer that is not in constraints (for example a temporary frame
	     constraint).
	[RU] GetConstraintId: находит числовой id постоянного ограничения по указателю; возвращает -1 для NULL и
	     вызывает gameLocal.Error для ненулевого указателя, отсутствующего в constraints (например, временного
	     frame-ограничения).

	@param constraint [EN] Constraint pointer to look up (may be NULL).
	@param constraint [RU] Указатель на ограничение для поиска (может быть NULL).
	@return [EN] Constraint id, or -1 if constraint is NULL.
	@return [RU] Id ограничения или -1, если constraint == NULL.
	*/
	int						GetConstraintId( idAFConstraint *constraint ) const;
	/*
	[EN] GetConstraintId: case-insensitive lookup of a persistent constraint id by name; calls gameLocal.Error if
	     not found.
	[RU] GetConstraintId: регистронезависимый поиск id постоянного ограничения по имени; при отсутствии вызывает
	     gameLocal.Error.

	@param constraintName [EN] Constraint name from the AF declaration.
	@param constraintName [RU] Имя ограничения из AF-описания.
	@return [EN] Constraint id (index in constraints).
	@return [RU] Id ограничения (индекс в constraints).
	*/
	int						GetConstraintId( const char *constraintName ) const;
							// number of bodies and constraints
	/*
	[EN] GetNumBodies: returns the number of rigid bodies owned by this figure.
	[RU] GetNumBodies: возвращает число твёрдых тел, принадлежащих фигуре.

	@return [EN] Count of bodies.
	@return [RU] Количество тел.
	*/
	int						GetNumBodies( void ) const;
	/*
	[EN] GetNumConstraints: returns the number of persistent constraints added with AddConstraint (temporary frame
	     constraints are not counted).
	[RU] GetNumConstraints: возвращает число постоянных ограничений, добавленных через AddConstraint (временные
	     frame-ограничения не считаются).

	@return [EN] Count of persistent constraints.
	@return [RU] Количество постоянных ограничений.
	*/
	int						GetNumConstraints( void ) const;
							// retrieve body or constraint
	/*
	[EN] GetBody: case-insensitive body lookup by name; returns NULL when nothing matches (does not error).
	[RU] GetBody: регистронезависимый поиск тела по имени; возвращает NULL при отсутствии (без ошибки).

	@param bodyName [EN] Body name to find.
	@param bodyName [RU] Имя искомого тела.
	@return [EN] Body pointer or NULL if not found.
	@return [RU] Указатель на тело или NULL, если не найдено.
	*/
	idAFBody *				GetBody( const char *bodyName ) const;
	/*
	[EN] GetBody: returns the body at index id; calls gameLocal.Error (and returns NULL) if id is out of range.
	[RU] GetBody: возвращает тело по индексу id; при выходе за диапазон вызывает gameLocal.Error (и возвращает
	     NULL).

	@param id [EN] Body index (0..GetNumBodies()-1).
	@param id [RU] Индекс тела (0..GetNumBodies()-1).
	@return [EN] Body pointer.
	@return [RU] Указатель на тело.
	*/
	idAFBody *				GetBody( const int id ) const;
	/*
	[EN] GetMasterBody: returns the synthetic master body representing the bound master entity, or NULL when the
	     figure is not bound to a master. World-anchored constraints (body2 == NULL) attach to it when set.
	[RU] GetMasterBody: возвращает синтетическое мастер-тело, представляющее сущность-мастера, или NULL, если
	     фигура не привязана к мастеру. Привязанные к миру ограничения (body2 == NULL) при его наличии крепятся к
	     нему.

	@return [EN] Master body pointer or NULL.
	@return [RU] Указатель на мастер-тело или NULL.
	*/
	idAFBody *				GetMasterBody( void ) const { return masterBody; }
	/*
	[EN] GetConstraint: case-insensitive lookup of a persistent constraint by name; returns NULL if not found.
	[RU] GetConstraint: регистронезависимый поиск постоянного ограничения по имени; возвращает NULL при отсутствии.

	@param constraintName [EN] Constraint name to find.
	@param constraintName [RU] Имя искомого ограничения.
	@return [EN] Constraint pointer or NULL.
	@return [RU] Указатель на ограничение или NULL.
	*/
	idAFConstraint *		GetConstraint( const char *constraintName ) const;
	/*
	[EN] GetConstraint: returns the persistent constraint at index id; calls gameLocal.Error and returns NULL if
	     out of range.
	[RU] GetConstraint: возвращает постоянное ограничение по индексу id; при выходе за диапазон вызывает
	     gameLocal.Error и возвращает NULL.

	@param id [EN] Constraint index (0..GetNumConstraints()-1).
	@param id [RU] Индекс ограничения (0..GetNumConstraints()-1).
	@return [EN] Constraint pointer.
	@return [RU] Указатель на ограничение.
	*/
	idAFConstraint *		GetConstraint( const int id ) const;
							// delete body or constraint
	/*
	[EN] DeleteBody: finds a body by name and removes it; warns and returns if no body has that name.
	[RU] DeleteBody: находит тело по имени и удаляет его; если имени нет — предупреждает и возвращается.

	@param bodyName [EN] Name of the body to delete.
	@param bodyName [RU] Имя удаляемого тела.
	*/
	void					DeleteBody( const char *bodyName );
	/*
	[EN] DeleteBody: deletes the body at id and all persistent constraints attached to it, removes them from the
	     lists, renumbers remaining bodies' clip model ids and marks the AF changed. Quirk: the original bounds
	     check is id > bodies.Num() instead of >=, so id == bodies.Num() would index out of range (callers use
	     valid ids).
	[RU] DeleteBody: удаляет тело с индексом id и все привязанные к нему постоянные ограничения, убирает их из
	     списков, перенумеровывает id клип-моделей оставшихся тел и помечает AF изменённой. Особенность: проверка
	     границ в оригинале — id > bodies.Num() вместо >=, поэтому id == bodies.Num() вышел бы за пределы массива
	     (вызывающий код передаёт корректные id).

	@param id [EN] Index of the body to delete.
	@param id [RU] Индекс удаляемого тела.
	*/
	void					DeleteBody( const int id );
	/*
	[EN] DeleteConstraint: finds a persistent constraint by name and deletes it; warns and returns if not found.
	[RU] DeleteConstraint: находит постоянное ограничение по имени и удаляет его; при отсутствии предупреждает и
	     возвращается.

	@param constraintName [EN] Name of the constraint to delete.
	@param constraintName [RU] Имя удаляемого ограничения.
	*/
	void					DeleteConstraint( const char *constraintName );
	/*
	[EN] DeleteConstraint: deletes the persistent constraint at index id and marks the AF changed; errors if id is
	     out of range. Temporary/derived constraints created lazily by joints are not in this list.
	[RU] DeleteConstraint: удаляет постоянное ограничение по индексу id и помечает AF изменённой; при выходе за
	     диапазон вызывает ошибку. Временные/производные ограничения, лениво создаваемые шарнирами, в этом списке
	     не находятся.

	@param id [EN] Index of the persistent constraint to delete.
	@param id [RU] Индекс удаляемого постоянного ограничения.
	*/
	void					DeleteConstraint( const int id );
							// get all the contact constraints acting on the body
	/*
	[EN] GetBodyContactConstraints: collects up to maxContacts active contact constraints whose body1 or body2 is
	     the body with the given id (used by AFEntity for impact/step sounds). Returns the number written; returns
	     0 for invalid id or non-positive maxContacts.
	[RU] GetBodyContactConstraints: собирает до maxContacts активных контактных ограничений, где body1 или body2 —
	     тело с данным id (используется AFEntity для звуков шагов/ударов). Возвращает число записанных; 0 при
	     неверном id или maxContacts <= 0.

	@param id [EN] Body id whose contacts are requested.
	@param id [RU] Id тела, чьи контакты запрашиваются.
	@param contacts [EN] Caller-provided array receiving contact constraint pointers.
	@param contacts [RU] Массив вызывающего кода для указателей на контактные ограничения.
	@param maxContacts [EN] Capacity of the contacts array.
	@param maxContacts [RU] Вместимость массива contacts.
	@return [EN] Number of contact constraints written into contacts[].
	@return [RU] Число записанных в contacts[] контактных ограничений.
	*/
	int						GetBodyContactConstraints( const int id, idAFConstraint_Contact *contacts[], int maxContacts ) const;
							// set the default friction for bodies
	/*
	[EN] SetDefaultFriction: sets default body friction values applied in AddBody to bodies that left theirs at -1.
	     Values outside [0,1] for linear/angular/contact are silently ignored. Already-added bodies are not
	     changed.
	[RU] SetDefaultFriction: задаёт значения трения тел по умолчанию, применяемые в AddBody к телам с трением -1.
	     Значения вне [0,1] для linear/angular/contact молча игнорируются. Уже добавленные тела не меняются.

	@param linear [EN] Default translational friction in [0,1] (constructor default 0.005).
	@param linear [RU] Трение поступательного движения по умолчанию в [0,1] (в конструкторе 0.005).
	@param angular [EN] Default rotational friction in [0,1] (constructor default 0.005).
	@param angular [RU] Трение вращения по умолчанию в [0,1] (в конструкторе 0.005).
	@param contact [EN] Default contact friction in [0,1] (constructor default 0.8).
	@param contact [RU] Контактное трение по умолчанию в [0,1] (в конструкторе 0.8).
	*/
	void					SetDefaultFriction( float linear, float angular, float contact );
							// suspend settings
	/*
	[EN] SetSuspendSpeed: sets velocity and acceleration limits used by TestIfAtRest: if any body exceeds them the
	     figure cannot come to rest this frame. Each idVec2 is (linear, angular).
	[RU] SetSuspendSpeed: задаёт пороги скорости и ускорения для TestIfAtRest: если любое тело их превышает, фигура
	     не может заснуть в этом кадре. Каждый idVec2 — (линейный, угловой).

	@param velocity [EN] Allowed max velocities (x = linear units/s, y = angular rad/s); constructor defaults 10
	                     and 15.
	@param velocity [RU] Допустимые максимальные скорости (x — линейная юниты/с, y — угловая рад/с); по умолчанию
	                     10 и 15.
	@param acceleration [EN] Allowed max accelerations (x = linear, y = angular); constructor defaults 20 and 20
	                        (not 30 despite SUSPEND_ANGULAR_ACCELERATION existing).
	@param acceleration [RU] Допустимые максимальные ускорения (x — линейное, y — угловое); по умолчанию 20 и 20
	                        (не 30, хотя константа SUSPEND_ANGULAR_ACCELERATION есть).
	*/
	void					SetSuspendSpeed( const idVec2 &velocity, const idVec2 &acceleration );
							// set the time and tolerances used to determine if the simulation can be suspended when the figure hardly moves for a while
	/*
	[EN] SetSuspendTolerance: sets how long all bodies must stay nearly still before the figure is considered at
	     rest (seconds) and the tolerated drift (translation in world units, rotation in degrees).
	[RU] SetSuspendTolerance: задаёт, сколько времени все тела должны оставаться почти неподвижными для засыпания
	     (секунды), и допустимое смещение (перенос в мировых юнитах, поворот в градусах).

	@param noMoveTime [EN] Time window in seconds with almost no movement; constructor default NO_MOVE_TIME = 1.0.
	@param noMoveTime [RU] Окно времени в секундах с почти нулевым движением; по умолчанию NO_MOVE_TIME = 1.0.
	@param translationTolerance [EN] Maximum translation drift in world units before movement counts; constructor
	                        default 10.
	@param translationTolerance [RU] Максимальное смещение в мировых юнитах, считающееся неподвижностью; по
	                        умолчанию 10.
	@param rotationTolerance [EN] Maximum rotation drift in degrees before movement counts (compared to
	                        rotation.GetAngle() which is in degrees); constructor default 10.
	@param rotationTolerance [RU] Максимальный поворот в градусах, считающийся неподвижностью (сравнивается с
	                        rotation.GetAngle() в градусах); по умолчанию 10.
	*/
	void					SetSuspendTolerance( const float noMoveTime, const float translationTolerance, const float rotationTolerance );
							// set minimum and maximum simulation time in seconds
	/*
	[EN] SetSuspendTime: sets minimum active time before the figure may fall asleep (minTime, seconds) and maximum
	     active time after which it always falls asleep (maxTime, seconds). Negative or zero values disable the
	     corresponding rule (constructors use -1 for both).
	[RU] SetSuspendTime: задаёт минимальное время активности до возможного засыпания (minTime, секунды) и
	     максимальное время активности, после которого фигура засыпает всегда (maxTime, секунды). Отрицательные или
	     нулевые значения отключают правило (в конструкторе оба равны -1).

	@param minTime [EN] Minimum seconds since activation before rest is allowed (<= 0 disables).
	@param minTime [RU] Минимум секунд с активации до разрешения покоя (<= 0 отключает).
	@param maxTime [EN] Maximum seconds since activation before rest is forced (<= 0 disables).
	@param maxTime [RU] Максимум секунд с активации до принудительного покоя (<= 0 отключает).
	*/
	void					SetSuspendTime( const float minTime, const float maxTime );
							// set the time scale value
	/*
	[EN] SetTimeScale: sets the simulation time multiplier (1 = normal speed, 0.5 = slow motion, values <= 0 freeze
	     the figure). Used by Evaluate when no timeScale ramp is active and af_timeScale is 1.
	[RU] SetTimeScale: задаёт множитель времени симуляции (1 — обычная скорость, 0.5 — замедление, значения <= 0
	     замораживают фигуру). Используется в Evaluate, когда рампа не активна и af_timeScale равен 1.

	@param ts [EN] Time scale multiplier (1.0 = real time).
	@param ts [RU] Множитель масштаба времени (1.0 — реальное время).
	*/
	void					SetTimeScale( const float ts ) { timeScale = ts; }
							// set time scale ramp
	/*
	[EN] SetTimeScaleRamp: sets a time window [start, end] in seconds during which Evaluate scales the time step
	     linearly from 0 at start to 1 at end (the original formula uses (now - start) / (end - start) and ignores
	     timeScale during the ramp). Both zero disables the ramp; in the original start/end are stored directly and
	     no sanity check is performed.
	[RU] SetTimeScaleRamp: задаёт окно [start, end] в секундах, в течение которого Evaluate линейно масштабирует
	     шаг времени от 0 в start до 1 в end (оригинальная формула (now - start) / (end - start) игнорирует
	     timeScale во время рампы). Нули отключают рампу; в оригинале значения сохраняются как есть без проверок.

	@param start [EN] Ramp start time in seconds of game time.
	@param start [RU] Время начала рампы в секундах игрового времени.
	@param end [EN] Ramp end time in seconds of game time.
	@param end [RU] Время конца рампы в секундах игрового времени.
	*/
	void					SetTimeScaleRamp( const float start, const float end );
							// set the joint friction scale
	/*
	[EN] SetJointFrictionScale: sets a per-figure joint friction multiplier stored in the physics object (used by
	     GetJointFrictionScale when no friction dent scale is active). 0 means fall back to cvar/default.
	[RU] SetJointFrictionScale: задаёт множитель трения шарниров для фигуры (используется GetJointFrictionScale,
	     когда не активен масштаб зубца трения). 0 означает переход к cvar/значению по умолчанию.

	@param scale [EN] Joint friction multiplier (> 0 overrides cvar, 0 = use cvar or 1).
	@param scale [RU] Множитель трения шарниров (> 0 переопределяет cvar, 0 — использовать cvar или 1).
	*/
	void					SetJointFrictionScale( const float scale ) { jointFrictionScale = scale; }
							// set joint friction dent
	/*
	[EN] SetJointFrictionDent: configures a temporary reduction (dent) of the effective joint friction scale
	     between game times start and end (seconds): the scale falls linearly from 1 to dent at the midpoint and
	     rises back to 1 at end.
	[RU] SetJointFrictionDent: настраивает временное снижение (зубец) эффективного масштаба трения шарниров между
	     моментами игры start и end (секунды): масштаб линейно падает с 1 до dent в середине интервала и
	     возвращается к 1 в end.

	@param dent [EN] Minimum friction multiplier at the middle of the interval (e.g. 0.5).
	@param dent [RU] Минимальный множитель трения в середине интервала (например, 0.5).
	@param start [EN] Start game time in seconds.
	@param start [RU] Начало интервала в секундах игрового времени.
	@param end [EN] End game time in seconds.
	@param end [RU] Конец интервала в секундах игрового времени.
	*/
	void					SetJointFrictionDent( const float dent, const float start, const float end );
							// get the current joint friction scale
	/*
	[EN] GetJointFrictionScale: returns the active joint friction multiplier using precedence: dent scale if > 0,
	     else per-figure jointFrictionScale if > 0, else cvar af_jointFrictionScale if > 0, else 1.0.
	[RU] GetJointFrictionScale: возвращает активный множитель трения шарниров по приоритету: масштаб зубца, если >
	     0, иначе jointFrictionScale фигуры, если > 0, иначе cvar af_jointFrictionScale, если > 0, иначе 1.0.

	@return [EN] Effective joint friction scale (always > 0).
	@return [RU] Эффективный масштаб трения шарниров (всегда > 0).
	*/
	float					GetJointFrictionScale( void ) const;
							// set the contact friction scale
	/*
	[EN] SetContactFrictionScale: sets a per-figure contact friction multiplier (used by GetContactFrictionScale
	     when no contact friction dent is active). 0 falls back to cvar/default.
	[RU] SetContactFrictionScale: задаёт множитель контактного трения для фигуры (используется
	     GetContactFrictionScale, когда не активен зубец контактного трения). 0 — переход к cvar/значению по
	     умолчанию.

	@param scale [EN] Contact friction multiplier (> 0 overrides cvar, 0 = use cvar or 1).
	@param scale [RU] Множитель контактного трения (> 0 переопределяет cvar, 0 — использовать cvar или 1).
	*/
	void					SetContactFrictionScale( const float scale ) { contactFrictionScale = scale; }
							// set contact friction dent
	/*
	[EN] SetContactFrictionDent: configures a temporary reduction (dent) of the contact friction scale between game
	     times start and end (seconds), with linear fall to dent at midpoint and linear rise back to 1.
	[RU] SetContactFrictionDent: настраивает временное снижение (зубец) масштаба контактного трения между start и
	     end (секунды игрового времени) с линейным падением до dent в середине и возвратом к 1.

	@param dent [EN] Minimum contact friction multiplier at the midpoint.
	@param dent [RU] Минимальный множитель контактного трения в середине интервала.
	@param start [EN] Start game time in seconds.
	@param start [RU] Начало интервала в секундах игрового времени.
	@param end [EN] End game time in seconds.
	@param end [RU] Конец интервала в секундах игрового времени.
	*/
	void					SetContactFrictionDent( const float dent, const float start, const float end );
							// get the current contact friction scale
	/*
	[EN] GetContactFrictionScale: returns the active contact friction multiplier using precedence: contact dent
	     scale if > 0, else contactFrictionScale if > 0, else cvar af_contactFrictionScale if > 0, else 1.0.
	[RU] GetContactFrictionScale: возвращает активный множитель контактного трения по приоритету: масштаб зубца,
	     если > 0, иначе contactFrictionScale, если > 0, иначе cvar af_contactFrictionScale, если > 0, иначе 1.0.

	@return [EN] Effective contact friction scale (always > 0).
	@return [RU] Эффективный масштаб контактного трения (всегда > 0).
	*/
	float					GetContactFrictionScale( void ) const;
							// enable or disable collision detection
	/*
	[EN] SetCollision: enables or disables collision detection for the whole figure (affects EvaluateContacts and
	     CheckForCollisions).
	[RU] SetCollision: включает или выключает определение столкновений для всей фигуры (влияет на EvaluateContacts
	     и CheckForCollisions).

	@param enable [EN] True to enable collisions with the world and other entities.
	@param enable [RU] Истина — включить столкновения с миром и другими сущностями.
	*/
	void					SetCollision( const bool enable ) { enableCollision = enable; }
							// enable or disable self collision
	/*
	[EN] SetSelfCollision: enables or disables collisions between bodies of this same figure (each body also has
	     its own selfCollision flag).
	[RU] SetSelfCollision: включает или выключает столкновения между телами этой же фигуры (у каждого тела тоже
	     есть собственный флаг selfCollision).

	@param enable [EN] True to enable collisions among the figure's own bodies.
	@param enable [RU] Истина — включить столкновения между телами самой фигуры.
	*/
	void					SetSelfCollision( const bool enable ) { selfCollision = enable; }
							// enable or disable coming to a dead stop
	/*
	[EN] SetComeToRest: enables or disables automatic sleeping (resting) when the figure stops moving; when
	     disabled the figure keeps simulating even while still.
	[RU] SetComeToRest: включает или выключает автоматическое засыпание (покой), когда фигура перестаёт двигаться;
	     при выключении фигура продолжает симулироваться.

	@param enable [EN] True to allow the figure to come to rest.
	@param enable [RU] Истина — разрешить фигуре переходить в покой.
	*/
	void					SetComeToRest( bool enable ) { comeToRest = enable; }
							// call when structure of articulated figure changes
	/*
	[EN] SetChanged: marks the articulated figure structure as modified so the next Evaluate() rebuilds
	     primary/auxiliary lists and trees with BuildTrees().
	[RU] SetChanged: помечает структуру сочленённой фигуры изменённой, чтобы следующий Evaluate() перестроил списки
	     первичных/вспомогательных ограничений и деревья через BuildTrees().
	*/
	void					SetChanged( void ) { changedAF = true; }
							// enable/disable activation by impact
	/*
	[EN] EnableImpact: clears noImpact so the figure can be woken up and pushed by collisions/impulses (also
	     affects ApplyImpulse/AddForce/IsPushable).
	[RU] EnableImpact: сбрасывает noImpact, чтобы фигуру можно было разбудить и толкнуть столкновениями/импульсами
	     (влияет также на ApplyImpulse/AddForce/IsPushable).
	*/
	void					EnableImpact( void );
	/*
	[EN] DisableImpact: sets noImpact so external impulses, forces and collisions do not activate or move the
	     figure.
	[RU] DisableImpact: ставит noImpact, чтобы внешние импульсы, силы и столкновения не активировали и не двигали
	     фигуру.
	*/
	void					DisableImpact( void );
							// lock of unlock the world constraints
	/*
	[EN] LockWorldConstraints: when locked, Translate()/Rotate() move only the bodies and leave constraints
	     attached to the world (body2 == NULL) unchanged; used for kinematic/held pieces.
	[RU] LockWorldConstraints: при блокировке Translate()/Rotate() двигают только тела, не трогая привязанные к
	     миру ограничения (body2 == NULL); используется для кинематических/удерживаемых деталей.

	@param lock [EN] True to stop moving world-anchored constraints during figure moves.
	@param lock [RU] Истина — не двигать привязанные к миру ограничения при перемещении фигуры.
	*/
	void					LockWorldConstraints( const bool lock ) { worldConstraintsLocked = lock; }
							// set force pushable
	/*
	[EN] SetForcePushable: allows the figure to be pushed by other entities even while it is bound to a master
	     entity (normally master-bound figures return false from IsPushable).
	[RU] SetForcePushable: разрешает толкать фигуру другими сущностями даже при привязке к мастер-сущности (обычно
	     привязанная к мастеру фигура возвращает ложь из IsPushable).

	@param enable [EN] True to keep the figure pushable while master-bound.
	@param enable [RU] Истина — оставить фигуру толкаемой при привязке к мастеру.
	*/
	void					SetForcePushable( const bool enable ) { forcePushable = enable; }
							// update the clip model positions
	/*
	[EN] UpdateClipModels: relinks every body's clip model to the clip world at the body's current
	     worldOrigin/worldAxis (after teleporting, rotating, restoring or loading the figure).
	[RU] UpdateClipModels: перепривязывает клип-модель каждого тела к коллизионному миру по текущим
	     worldOrigin/worldAxis тела (после телепорта, поворота, восстановления или загрузки фигуры).
	*/
	void					UpdateClipModels( void );

	/*
	[EN] Common physics interface: the standard idPhysics virtual methods shared with all other physics objects in
	     Doom 3 (clip models, mass, contents, bounds, simulation step, impulses, transforms, velocities, clipping,
	     push and snapshots). Many methods reinterpret the body id argument as the index of a body inside the
	     figure (default 0 = first body).
	[RU] Общий физический интерфейс: стандартные виртуальные методы idPhysics, общие для всех физических объектов
	     Doom 3 (клип-модели, масса, содержимое, границы, шаг симуляции, импульсы, преобразования, скорости,
	     трассировка, толкание и снапшоты). Многие методы трактуют аргумент id как индекс тела внутри фигуры (по
	     умолчанию 0 — первое тело).
	*/
public:	// common physics interface
	/*
	[EN] SetClipModel: empty no-op in the original idPhysics_AF implementation! Bodies own one clip model each (set
	     in AddBody/idAFBody constructor and managed by SetClipModel on idAFBody), so the generic single-clip-model
	     interface of idPhysics is intentionally not supported here.
	[RU] SetClipModel: в оригинальной реализации idPhysics_AF пустая функция! Каждое тело владеет своей
	     клип-моделью (задаётся в AddBody/конструкторе idAFBody и управляется idAFBody::SetClipModel), поэтому
	     общий интерфейс одной клип-модели из idPhysics здесь не поддерживается.

	@param model [EN] Unused clip model pointer.
	@param model [RU] Неиспользуемый указатель на клип-модель.
	@param density [EN] Unused density.
	@param density [RU] Неиспользуемая плотность.
	@param id [EN] Unused body id.
	@param id [RU] Неиспользуемый id тела.
	@param freeOld [EN] Unused ownership flag.
	@param freeOld [RU] Неиспользуемый флаг владения.
	*/
	void					SetClipModel( idClipModel *model, float density, int id = 0, bool freeOld = true );
	/*
	[EN] GetClipModel: returns the clip model of body id, or NULL if id is out of range.
	[RU] GetClipModel: возвращает клип-модель тела с индексом id или NULL, если id вне диапазона.

	@param id [EN] Body id (0..GetNumBodies()-1); default 0.
	@param id [RU] Id тела (0..GetNumBodies()-1); по умолчанию 0.
	@return [EN] Clip model pointer owned by that body, or NULL for invalid id.
	@return [RU] Указатель на клип-модель тела или NULL при неверном id.
	*/
	idClipModel *			GetClipModel( int id = 0 ) const;
	/*
	[EN] GetNumClipModels: returns the number of clip models, which equals the number of bodies (one per body).
	[RU] GetNumClipModels: возвращает число клип-моделей, равное числу тел (по одной на тело).

	@return [EN] Number of bodies / clip models.
	@return [RU] Число тел / клип-моделей.
	*/
	int						GetNumClipModels( void ) const;

	/*
	[EN] SetMass: sets the total mass override forceTotalMass when id is outside the body range, causing
	     BuildTrees() to rescale all body masses/inertias so totalMass == mass. Quirk: when id is a valid body
	     index the original implementation does nothing (empty branch), so individual body masses cannot be set
	     through this interface.
	[RU] SetMass: при id вне диапазона тел задаёт переопределение общей массы forceTotalMass, и BuildTrees()
	     масштабирует массы/инерции всех тел так, чтобы totalMass == mass. Особенность: при корректном индексе тела
	     оригинал ничего не делает (пустая ветка), поэтому задать массу отдельного тела через этот интерфейс
	     нельзя.

	@param mass [EN] Target total mass of the figure (applied when id is invalid).
	@param mass [RU] Целевая общая масса фигуры (применяется при неверном id).
	@param id [EN] Body id; invalid id (-1 default) means whole-figure total mass.
	@param id [RU] Id тела; неверный id (-1 по умолчанию) означает общую массу фигуры.
	*/
	void					SetMass( float mass, int id = -1 );
	/*
	[EN] GetMass: returns the mass of body id when id is a valid body index, otherwise the current totalMass of the
	     whole figure.
	[RU] GetMass: возвращает массу тела с индексом id, если id корректен, иначе текущую totalMass всей фигуры.

	@param id [EN] Body id or -1 (default) for total mass.
	@param id [RU] Id тела или -1 (по умолчанию) для общей массы.
	@return [EN] Body mass or total figure mass.
	@return [RU] Масса тела или всей фигуры.
	*/
	float					GetMass( int id = -1 ) const;

	/*
	[EN] SetContents: sets the collision contents bits on the clip model of body id, or on all bodies' clip models
	     when id is -1 or out of range.
	[RU] SetContents: задаёт биты содержимого коллизий клип-модели тела id или всех тел, если id == -1 или вне
	     диапазона.

	@param contents [EN] New CONTENTS_* bit mask.
	@param contents [RU] Новая битовая маска CONTENTS_*.
	@param id [EN] Body id or -1 (default) for all bodies.
	@param id [RU] Id тела или -1 (по умолчанию) для всех тел.
	*/
	void					SetContents( int contents, int id = -1 );
	/*
	[EN] GetContents: returns the clip model contents of body id, or the bitwise OR of the contents of all bodies
	     when id is -1 or out of range.
	[RU] GetContents: возвращает содержимое клип-модели тела id или побитовое ИЛИ содержимого всех тел, если id ==
	     -1 или вне диапазона.

	@param id [EN] Body id or -1 (default) for the combined mask.
	@param id [RU] Id тела или -1 (по умолчанию) для объединённой маски.
	@return [EN] Contents bit mask.
	@return [RU] Битовая маска содержимого.
	*/
	int						GetContents( int id = -1 ) const;

	/*
	[EN] GetBounds: returns the bounds of body id in its local frame, or when id is -1/out of range the combined
	     bounds of all bodies expressed relative to bodies[0]. Uses a static local idBounds for the combined case
	     (not reentrant/thread-safe).
	[RU] GetBounds: возвращает границы тела id в его локальной системе или при id == -1/вне диапазона —
	     объединённые границы всех тел относительно bodies[0]. Для объединённого случая используется статическая
	     локальная idBounds (не реентерабельно/не потокобезопасно).

	@param id [EN] Body id or -1 (default) for combined relative bounds.
	@param id [RU] Id тела или -1 (по умолчанию) для объединённых относительных границ.
	@return [EN] Reference to bounds (body clip bounds or combined relative bounds).
	@return [RU] Ссылка на границы (клип-границы тела или объединённые относительные).
	*/
	const idBounds &		GetBounds( int id = -1 ) const;
	/*
	[EN] GetAbsBounds: returns the absolute world-space bounds of body id, or the union of absolute bounds of all
	     bodies when id is -1/out of range (static local return buffer).
	[RU] GetAbsBounds: возвращает абсолютные мировые границы тела id или объединение абсолютных границ всех тел при
	     id == -1/вне диапазона (статический локальный буфер возврата).

	@param id [EN] Body id or -1 (default) for all bodies.
	@param id [RU] Id тела или -1 (по умолчанию) для всех тел.
	@return [EN] Reference to absolute bounds.
	@return [RU] Ссылка на абсолютные границы.
	*/
	const idBounds &		GetAbsBounds( int id = -1 ) const;

	/*
	[EN] Evaluate: advances the articulated figure by one game frame. Computes the scaled time step, rebuilds trees
	     if structure or af_useLinearTime changed, syncs masterBody to the master entity, skips work when resting
	     or timeStep <= 0, then runs the full pipeline: contacts, contact constraints, constraint evaluation,
	     friction, frame constraints, primary tree factor/forces, auxiliary LCP solve, Evolve, clear external
	     forces, remove frame constraints, collision check, swap states, collision impulses, rest test/activation,
	     gravity and push velocity restoration. Returns false if the figure was skipped (at rest or zero time
	     step), true if simulated.
	[RU] Evaluate: продвигает сочленённую фигуру на один игровой кадр. Вычисляет масштабированный шаг времени,
	     перестраивает деревья при изменении структуры или af_useLinearTime, синхронизирует masterBody с
	     мастер-сущностью, пропускает работу при покое или timeStep <= 0, затем выполняет весь конвейер: контакты,
	     контактные ограничения, вычисление ограничений, трение, frame-ограничения, факторизацию и силы первичных
	     деревьев, вспомогательное LCP-решение, Evolve, очистку внешних сил, удаление frame-ограничений, проверку
	     столкновений, смену состояний, импульсы столкновений, проверку покоя/активацию, гравитацию и
	     восстановление push-скорости. Возвращает ложь, если фигура пропущена (покой или нулевой шаг), и истину,
	     если симуляция выполнена.

	@param timeStepMSec [EN] Frame duration in milliseconds (like USERCMD_MSEC scaled by the game).
	@param timeStepMSec [RU] Длительность кадра в миллисекундах (как USERCMD_MSEC с масштабом игры).
	@param endTimeMSec [EN] Current game time in milliseconds from gameLocal.time (used for ramps and dent
	                        windows).
	@param endTimeMSec [RU] Текущее игровое время в миллисекундах из gameLocal.time (для рампы и окон зубцов
	                        трения).
	@return [EN] True if the figure was simulated this call, false if it was at rest or had non-positive time step.
	@return [RU] Истина, если фигура симулировалась в этом вызове; ложь, если она в покое или шаг времени
	             неположителен.
	*/
	bool					Evaluate( int timeStepMSec, int endTimeMSec );
	/*
	[EN] UpdateTime: empty no-op in idPhysics_AF; the figure uses gameLocal.time directly instead of a separately
	     tracked time value.
	[RU] UpdateTime: пустая функция в idPhysics_AF; фигура использует gameLocal.time напрямую, а не отдельно
	     хранимое время.

	@param endTimeMSec [EN] Current game time in milliseconds (ignored).
	@param endTimeMSec [RU] Текущее игровое время в миллисекундах (игнорируется).
	*/
	void					UpdateTime( int endTimeMSec );
	/*
	[EN] GetTime: returns the current game time in milliseconds (gameLocal.time).
	[RU] GetTime: возвращает текущее игровое время в миллисекундах (gameLocal.time).

	@return [EN] Game time in milliseconds.
	@return [RU] Игровое время в миллисекундах.
	*/
	int						GetTime( void ) const;

	/*
	[EN] GetImpactInfo: fills impactInfo_t for a body at a world point: inverse mass, inverse world inertia tensor,
	     point relative to body origin and point velocity. Zeroes info and returns for an invalid body id.
	[RU] GetImpactInfo: заполняет impactInfo_t для тела в мировой точке: обратную массу, обратный мировой тензор
	     инерции, точку относительно начала тела и скорость точки. Для неверного id обнуляет info и возвращается.

	@param id [EN] Body id (index in bodies).
	@param id [RU] Id тела (индекс в bodies).
	@param point [EN] World-space point of the impact.
	@param point [RU] Мировая точка удара.
	@param info [EN] Output impact information structure.
	@param info [RU] Выходная структура информации об ударе.
	*/
	void					GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const;
	/*
	[EN] ApplyImpulse: applies an instantaneous impulse to body id at a world point by directly changing its
	     linear/angular velocity (invMass * impulse and invWorldInertia * (r x impulse)), then activates the
	     figure. Ignored for invalid id, when noImpact is set, or when the impulse magnitude is below
	     impulseThreshold (default 500).
	[RU] ApplyImpulse: применяет мгновенный импульс к телу id в мировой точке, напрямую меняя его линейную/угловую
	     скорость (invMass * impulse и invWorldInertia * (r x impulse)), и активирует фигуру. Игнорируется при
	     неверном id, установленном noImpact или длине импульса ниже impulseThreshold (по умолчанию 500).

	@param id [EN] Body id receiving the impulse.
	@param id [RU] Id тела, получающего импульс.
	@param point [EN] World-space application point.
	@param point [RU] Мировая точка приложения.
	@param impulse [EN] Impulse vector in physics units.
	@param impulse [RU] Вектор импульса в физических единицах.
	*/
	void					ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse );
	/*
	[EN] AddForce: adds a continuous external force at a world point to body id's externalForce (force + torque
	     (point - origin) x force) and activates the figure. Ignored when noImpact is set or id is invalid.
	[RU] AddForce: добавляет постоянную внешнюю силу в мировой точке в externalForce тела id (сила + момент (point
	     - origin) x force) и активирует фигуру. Игнорируется при noImpact или неверном id.

	@param id [EN] Body id receiving the force.
	@param id [RU] Id тела, получающего силу.
	@param point [EN] World-space application point.
	@param point [RU] Мировая точка приложения.
	@param force [EN] Force vector in world space.
	@param force [RU] Вектор силы в мировых координатах.
	*/
	void					AddForce( const int id, const idVec3 &point, const idVec3 &force );
	/*
	[EN] IsAtRest: returns true if the figure is currently sleeping/resting (current.atRest >= 0, i.e. Evaluate
	     skips it).
	[RU] IsAtRest: возвращает истину, если фигура сейчас спит/покоится (current.atRest >= 0, то есть Evaluate её
	     пропускает).

	@return [EN] True when at rest.
	@return [RU] Истина, когда фигура в покое.
	*/
	bool					IsAtRest( void ) const;
	/*
	[EN] GetRestStartTime: returns current.atRest, the gameLocal.time in milliseconds when the figure came to rest,
	     or -1 if it is active.
	[RU] GetRestStartTime: возвращает current.atRest — значение gameLocal.time в миллисекундах, когда фигура
	     остановилась, или -1 если она активна.

	@return [EN] Rest start time in milliseconds, or -1 if active.
	@return [RU] Время начала покоя в миллисекундах или -1, если активна.
	*/
	int						GetRestStartTime( void ) const;
	/*
	[EN] Activate: wakes the figure from rest: if it was at rest, immediately adds gravity (normally gravity is
	     added at frame end so the first awake frame still falls), resets activateTime and noMoveTime, sets atRest
	     = -1 and calls self->BecomeActive(TH_PHYSICS).
	[RU] Activate: будит фигуру: если она спала, сразу добавляет гравитацию (обычно гравитация добавляется в конце
	     кадра, чтобы первый бодрый кадр уже падал), сбрасывает activateTime и noMoveTime, ставит atRest = -1 и
	     вызывает self->BecomeActive(TH_PHYSICS).
	*/
	void					Activate( void );
	/*
	[EN] PutToRest: forces the figure into the resting state immediately by calling Rest() (zeroes velocities and
	     external forces, records rest time, makes the owner entity inactive).
	[RU] PutToRest: немедленно переводит фигуру в покой вызовом Rest() (обнуляет скорости и внешние силы,
	     запоминает время покоя, делает сущность-владельца неактивной).
	*/
	void					PutToRest( void );
	/*
	[EN] IsPushable: returns true when the figure can be pushed by other entities: noImpact must be false and
	     either the figure has no master body or forcePushable was enabled.
	[RU] IsPushable: возвращает истину, если фигуру можно толкать другими сущностями: noImpact должен быть ложен, а
	     также либо у фигуры нет мастер-тела, либо включён forcePushable.

	@return [EN] True if external pushes are accepted.
	@return [RU] Истина, если внешние толчки принимаются.
	*/
	bool					IsPushable( void ) const;

	/*
	[EN] SaveState: snapshots the current figure state (current AFPState_t and every body's current AFBodyPState_t)
	     into saved for later RestoreState (used by the engine before physics tests/prediction).
	[RU] SaveState: сохраняет текущее состояние фигуры (current AFPState_t и текущее AFBodyPState_t каждого тела) в
	     saved для последующего RestoreState (используется движком перед физическими проверками/предсказанием).
	*/
	void					SaveState( void );
	/*
	[EN] RestoreState: restores the figure state saved by SaveState: copies saved AFPState_t to current and each
	     body's saved pose/velocity back into its current state.
	[RU] RestoreState: восстанавливает состояние, сохранённое SaveState: копирует saved AFPState_t в current и
	     сохранённые позы/скорости каждого тела обратно в текущее состояние.
	*/
	void					RestoreState( void );

	/*
	[EN] SetOrigin: teleports the figure so that bodies[0] is at newOrigin. If a master body exists, newOrigin is
	     interpreted in master space (master origin + master axis * newOrigin). The id parameter is ignored in the
	     original; works by calling Translate().
	[RU] SetOrigin: телепортирует фигуру так, чтобы bodies[0] оказался в newOrigin. Если есть мастер-тело,
	     newOrigin трактуется в пространстве мастера (начало мастера + ось мастера * newOrigin). Параметр id в
	     оригинале игнорируется; работает через Translate().

	@param newOrigin [EN] Target origin for the first body (world space, or master space when master-bound).
	@param newOrigin [RU] Целевое начало первого тела (мировое пространство или пространство мастера при привязке).
	@param id [EN] Ignored in the original.
	@param id [RU] Игнорируется в оригинале.
	*/
	void					SetOrigin( const idVec3 &newOrigin, int id = -1 );
	/*
	[EN] SetAxis: rotates the figure so that bodies[0] has orientation newAxis (relative to the master axis when
	     master-bound). The id parameter is ignored; implemented by computing the rotation and calling Rotate().
	[RU] SetAxis: поворачивает фигуру так, чтобы bodies[0] получил ориентацию newAxis (относительно оси мастера при
	     привязке). Параметр id игнорируется; реализовано через вычисление поворота и вызов Rotate().

	@param newAxis [EN] Target orientation matrix for the first body.
	@param newAxis [RU] Целевая матрица ориентации первого тела.
	@param id [EN] Ignored in the original.
	@param id [RU] Игнорируется в оригинале.
	*/
	void					SetAxis( const idMat3 &newAxis, int id = -1 );

	/*
	[EN] Translate: moves the whole figure by translation: if worldConstraintsLocked is false it first lets every
	     persistent constraint shift its world-side data, then adds translation to every body's current
	     worldOrigin, activates the figure and relinks clip models. The id parameter is ignored (whole figure
	     always moves).
	[RU] Translate: сдвигает всю фигуру на translation: если worldConstraintsLocked ложен, сначала каждое
	     постоянное ограничение сдвигает свои привязанные к миру данные, затем translation прибавляется к текущему
	     worldOrigin каждого тела, фигура активируется и клип-модели перепривязываются. Параметр id игнорируется
	     (двигается всегда вся фигура).

	@param translation [EN] World-space offset in Doom units.
	@param translation [RU] Смещение в мировых координатах в юнитах Doom.
	@param id [EN] Ignored in the original.
	@param id [RU] Игнорируется в оригинале.
	*/
	void					Translate( const idVec3 &translation, int id = -1 );
	/*
	[EN] Rotate: rotates the whole figure around rotation's origin: if worldConstraintsLocked is false it first
	     rotates world-side constraint data, then transforms every body's current origin by the rotation and
	     multiplies its worldAxis by rotation.ToMat3(), activates the figure and updates clip models. The id
	     parameter is ignored.
	[RU] Rotate: поворачивает всю фигуру вокруг начала rotation: если worldConstraintsLocked ложен, сначала
	     поворачиваются мировые данные ограничений, затем начало каждого тела умножается на rotation, а worldAxis —
	     на rotation.ToMat3(), фигура активируется и клип-модели обновляются. Параметр id игнорируется.

	@param rotation [EN] World-space rotation to apply.
	@param rotation [RU] Применяемый поворот в мировых координатах.
	@param id [EN] Ignored in the original.
	@param id [RU] Игнорируется в оригинале.
	*/
	void					Rotate( const idRotation &rotation, int id = -1 );

	/*
	[EN] GetOrigin: returns the current world origin of body id. Note: the original indexes bodies[id] directly
	     without range checking.
	[RU] GetOrigin: возвращает текущее мировое начало тела id. Примечание: в оригинале bodies[id] индексируется
	     напрямую без проверки диапазона.

	@param id [EN] Body id (default 0, must be valid).
	@param id [RU] Id тела (по умолчанию 0, должен быть корректным).
	@return [EN] Reference to the body's world origin.
	@return [RU] Ссылка на мировое начало тела.
	*/
	const idVec3 &			GetOrigin( int id = 0 ) const;
	/*
	[EN] GetAxis: returns the current world orientation matrix of body id (no bounds check in the original).
	[RU] GetAxis: возвращает текущую мировую матрицу ориентации тела id (без проверки диапазона в оригинале).

	@param id [EN] Body id (default 0, must be valid).
	@param id [RU] Id тела (по умолчанию 0, должен быть корректным).
	@return [EN] Reference to the body's world axis matrix.
	@return [RU] Ссылка на матрицу мировой ориентации тела.
	*/
	const idMat3 &			GetAxis( int id = 0 ) const;

	/*
	[EN] SetLinearVelocity: sets the linear velocity of body id (no bounds check in the original).
	[RU] SetLinearVelocity: задаёт линейную скорость тела id (без проверки диапазона в оригинале).

	@param newLinearVelocity [EN] New linear velocity in world units per second.
	@param newLinearVelocity [RU] Новая линейная скорость в мировых юнитах в секунду.
	@param id [EN] Body id (default 0, must be valid).
	@param id [RU] Id тела (по умолчанию 0, должен быть корректным).
	*/
	void					SetLinearVelocity( const idVec3 &newLinearVelocity, int id = 0 );
	/*
	[EN] SetAngularVelocity: sets the angular velocity of body id (no bounds check in the original).
	[RU] SetAngularVelocity: задаёт угловую скорость тела id (без проверки диапазона в оригинале).

	@param newAngularVelocity [EN] New angular velocity in radians per second.
	@param newAngularVelocity [RU] Новая угловая скорость в радианах в секунду.
	@param id [EN] Body id (default 0, must be valid).
	@param id [RU] Id тела (по умолчанию 0, должен быть корректным).
	*/
	void					SetAngularVelocity( const idVec3 &newAngularVelocity, int id = 0 );

	/*
	[EN] GetLinearVelocity: returns the linear velocity of body id (no bounds check in the original).
	[RU] GetLinearVelocity: возвращает линейную скорость тела id (без проверки диапазона в оригинале).

	@param id [EN] Body id (default 0, must be valid).
	@param id [RU] Id тела (по умолчанию 0, должен быть корректным).
	@return [EN] Reference to the body's linear velocity.
	@return [RU] Ссылка на линейную скорость тела.
	*/
	const idVec3 &			GetLinearVelocity( int id = 0 ) const;
	/*
	[EN] GetAngularVelocity: returns the angular velocity of body id (no bounds check in the original).
	[RU] GetAngularVelocity: возвращает угловую скорость тела id (без проверки диапазона в оригинале).

	@param id [EN] Body id (default 0, must be valid).
	@param id [RU] Id тела (по умолчанию 0, должен быть корректным).
	@return [EN] Reference to the body's angular velocity.
	@return [RU] Ссылка на угловую скорость тела.
	*/
	const idVec3 &			GetAngularVelocity( int id = 0 ) const;

	/*
	[EN] ClipTranslation: sweeps every body clip model that is a trace model by translation and reports the
	     earliest hit in results (fraction, hit data). If model is non-NULL it clips against that model, otherwise
	     against the world excluding self. results.endpos/endAxis are computed from bodies[0] moved by the
	     resulting fraction.
	[RU] ClipTranslation: двигает клип-модель каждого тела-трассировочной модели на translation и возвращает самое
	     раннее попадание в results (долю, данные удара). Если model не NULL, проверяется столкновение с этой
	     моделью, иначе с миром без учёта self. results.endpos/endAxis считаются от bodies[0], сдвинутого на
	     полученную долю.

	@param results [EN] Output trace: fraction and contact data of the earliest hit.
	@param results [RU] Выходная трассировка: доля и данные самого раннего попадания.
	@param translation [EN] Translation vector to sweep along, in world units.
	@param translation [RU] Вектор переноса для движения, в мировых юнитах.
	@param model [EN] Optional model to clip against, or NULL to clip against the world.
	@param model [RU] Необязательная модель для проверки или NULL для проверки с миром.
	*/
	void					ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const;
	/*
	[EN] ClipRotation: sweeps every trace-model body through rotation and reports the earliest hit in results;
	     endpos/endAxis are bodies[0] transformed by the partial rotation (rotation * fraction). If model is
	     non-NULL it clips against that model, otherwise against the world.
	[RU] ClipRotation: вращает каждое тело-трассировочную модель на rotation и возвращает самое раннее попадание в
	     results; endpos/endAxis — это bodies[0], преобразованное частичным поворотом (rotation * fraction). Если
	     model не NULL, проверяется эта модель, иначе мир.

	@param results [EN] Output trace: fraction and contact data of the earliest hit.
	@param results [RU] Выходная трассировка: доля и данные самого раннего попадания.
	@param rotation [EN] Rotation to sweep through.
	@param rotation [RU] Поворот, который нужно совершить.
	@param model [EN] Optional model to clip against, or NULL to clip against the world.
	@param model [RU] Необязательная модель для проверки или NULL для проверки с миром.
	*/
	void					ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const;
	/*
	[EN] ClipContents: returns the bitwise OR of collision contents reported for all trace-model bodies at their
	     current poses, tested against model when non-NULL or against the world otherwise.
	[RU] ClipContents: возвращает побитовое ИЛИ содержимого коллизий всех тел-трассировочных моделей в текущих
	     позах, проверяемых против model (если не NULL) или мира.

	@param model [EN] Optional model to test contents against, or NULL for the world.
	@param model [RU] Необязательная модель для проверки или NULL для мира.
	@return [EN] Combined contents bit mask at the figure's current pose.
	@return [RU] Объединённая битовая маска содержимого в текущей позе фигуры.
	*/
	int						ClipContents( const idClipModel *model ) const;

	/*
	[EN] DisableClip: disables the clip model of every body so the figure stops colliding with the world until
	     EnableClip() is called (often called after self-collision passes).
	[RU] DisableClip: выключает клип-модель каждого тела, чтобы фигура перестала сталкиваться с миром до вызова
	     EnableClip() (часто вызывается после проходов самоколлизии).
	*/
	void					DisableClip( void );
	/*
	[EN] EnableClip: enables the clip model of every body.
	[RU] EnableClip: включает клип-модель каждого тела.
	*/
	void					EnableClip( void );

	/*
	[EN] UnlinkClip: removes the clip model of every body from the collision world without disabling it (useful
	     when temporarily hiding/teleporting the figure).
	[RU] UnlinkClip: убирает клип-модель каждого тела из коллизионного мира, не выключая её (удобно при временном
	     скрытии/телепорте фигуры).
	*/
	void					UnlinkClip( void );
	/*
	[EN] LinkClip: relinks all clip models at their current body poses by calling UpdateClipModels().
	[RU] LinkClip: заново привязывает все клип-модели по текущим позам тел, вызывая UpdateClipModels().
	*/
	void					LinkClip( void );

	/*
	[EN] EvaluateContacts: recomputes the frame's contacts. Evaluates body inertia data, clears the base contact
	     list, then for each body with a non-zero clipMask queries gameLocal.clip.Contacts (up to 10 hits, using
	     predicted motion direction), merges nearby duplicate contacts and keeps at most 3 planar contacts per body
	     pair, registers contact entities, and returns true if any contact remains.
	[RU] EvaluateContacts: пересчитывает контакты кадра. Вычисляет инерционные данные тел, очищает базовый список
	     контактов, затем для каждого тела с ненулевым clipMask запрашивает gameLocal.clip.Contacts (до 10
	     попаданий, с учётом предсказанного направление движения), объединяет близкие дубли контактов, оставляя не
	     более 3 плоских контактов на пару тел, регистрирует контактные сущности и возвращает истину, если контакты
	     остались.

	@return [EN] True if at least one contact exists, false if the contact list is empty (or collision disabled).
	@return [RU] Истина, если есть хотя бы один контакт; ложь, если список контактов пуст (или коллизии выключены).
	*/
	bool					EvaluateContacts( void );

	/*
	[EN] SetPushed: estimates the velocity with which the figure is being moved externally (for example by a pusher
	     or moving platform) from the difference between bodies[0]'s saved and current state, divided by deltaTime,
	     and accumulates it in current.pushVelocity (linear and angular). Evaluate() later subtracts this velocity
	     while simulating the figure in its local frame and adds it back afterwards.
	[RU] SetPushed: оценивает скорость, с которой фигуру перемещают извне (например, толкатель или движущаяся
	     платформа), по разнице сохранённого и текущего состояния bodies[0], делённой на deltaTime, и накапливает
	     её в current.pushVelocity (линейная и угловая). Evaluate() затем вычитает эту скорость при симуляции в
	     локальной системе фигуры и добавляет обратно после.

	@param deltaTime [EN] Time in milliseconds over which the displacement happened (0 skips division).
	@param deltaTime [RU] Время в миллисекундах, за которое произошло смещение (0 — деление пропускается).
	*/
	void					SetPushed( int deltaTime );
	/*
	[EN] GetPushedLinearVelocity: returns the linear part of current.pushVelocity (the velocity with which the
	     figure is pushed). The id parameter is ignored in the original.
	[RU] GetPushedLinearVelocity: возвращает линейную часть current.pushVelocity (скорость, с которой фигуру
	     толкают). Параметр id в оригинале игнорируется.

	@param id [EN] Ignored in the original.
	@param id [RU] Игнорируется в оригинале.
	@return [EN] Reference to the pushed linear velocity vector.
	@return [RU] Ссылка на вектор линейной скорости толчка.
	*/
	const idVec3 &			GetPushedLinearVelocity( const int id = 0 ) const;
	/*
	[EN] GetPushedAngularVelocity: returns the angular part of current.pushVelocity. The id parameter is ignored in
	     the original.
	[RU] GetPushedAngularVelocity: возвращает угловую часть current.pushVelocity. Параметр id в оригинале
	     игнорируется.

	@param id [EN] Ignored in the original.
	@param id [RU] Игнорируется в оригинале.
	@return [EN] Reference to the pushed angular velocity vector.
	@return [RU] Ссылка на вектор угловой скорости толчка.
	*/
	const idVec3 &			GetPushedAngularVelocity( const int id = 0 ) const;

	/*
	[EN] SetMaster: binds the figure to a master entity (making it move with it) or unbinds it when master is NULL.
	     On first bind it creates masterBody and transforms all world-anchored constraints (body2 == NULL) from
	     world space into master space; on unbind it transforms them back and deletes masterBody. While bound,
	     Evaluate() copies the master position/orientation into masterBody each frame. Quirk: the orientated
	     parameter is not used by the original implementation.
	[RU] SetMaster: привязывает фигуру к мастер-сущности (фигура движется вместе с ней) или отвязывает при master
	     == NULL. При первой привязке создаёт masterBody и переводит все привязанные к миру ограничения (body2 ==
	     NULL) из мира в пространство мастера; при отвязке переводит их обратно и удаляет masterBody. Пока привязка
	     активна, Evaluate() каждый кадр копирует позицию/ориентацию мастера в masterBody. Особенность: параметр
	     orientated в оригинальной реализации не используется.

	@param master [EN] Master entity to bind to, or NULL to unbind.
	@param master [RU] Мастер-сущность для привязки или NULL для отвязки.
	@param orientated [EN] Unused in the original (binding orientation follows the constraints).
	@param orientated [RU] Не используется в оригинале (ориентация привязки следует из ограничений).
	*/
	void					SetMaster( idEntity *master, const bool orientated = true );

	/*
	[EN] WriteToSnapshot: writes the figure state into a network snapshot delta message: atRest (long), noMoveTime,
	     activateTime, six delta-compressed pushVelocity components, body count (byte), then for every body its
	     current worldOrigin (3 floats), compressed orientation quaternion (idCQuat x,y,z) and six delta-compressed
	     spatialVelocity floats. External forces are commented out in the original.
	[RU] WriteToSnapshot: записывает состояние фигуры в дельта-сообщение сетевого снапшота: atRest (long),
	     noMoveTime, activateTime, шесть дельта-сжатых компонент pushVelocity, число тел (byte), затем для каждого
	     тела текущий worldOrigin (3 float), сжатую ориентацию кватернионом (idCQuat x,y,z) и шесть дельта-сжатых
	     float пространственной скорости. Силы externalForce в оригинале закомментированы.

	@param msg [EN] Delta snapshot message being written.
	@param msg [RU] Записываемое дельта-сообщение снапшота.
	*/
	void					WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	[EN] ReadFromSnapshot: reads the state written by WriteToSnapshot into current and the current state of every
	     body (asserting the body count matches), rebuilds worldAxis from the compressed quaternion with
	     quat.ToMat3() and relinks clip models via UpdateClipModels().
	[RU] ReadFromSnapshot: читает состояние, записанное WriteToSnapshot, в current и текущее состояние каждого тела
	     (проверяя assert-ом совпадение числа тел), восстанавливает worldAxis из сжатого кватерниона через
	     quat.ToMat3() и перепривязывает клип-модели через UpdateClipModels().

	@param msg [EN] Delta snapshot message being read.
	@param msg [RU] Читаемое дельта-сообщение снапшота.
	*/
	void					ReadFromSnapshot( const idBitMsgDelta &msg );

private:
							// articulated figure
	/*
	[EN] trees: solver trees built by BuildTrees(); owned by the physics object (deleted in the destructor and on
	     rebuild).
	[RU] trees: деревья решателя, построенные BuildTrees(); принадлежат физическому объекту (удаляются в
	     деструкторе и при перестройке).
	*/
	idList<idAFTree *>		trees;							// tree structures
	/*
	[EN] bodies: all rigid bodies of the figure in id order; owned and deleted in the destructor. Index = body id
	     used by most interface calls.
	[RU] bodies: все твёрдые тела фигуры в порядке id; принадлежат объекту и удаляются в деструкторе. Индекс = id
	     тела, используемый большинством вызовов интерфейса.
	*/
	idList<idAFBody *>		bodies;							// all bodies
	/*
	[EN] constraints: all persistent constraints added with AddConstraint (joints, springs, planes, etc.); owned
	     and deleted in the destructor.
	[RU] constraints: все постоянные ограничения, добавленные через AddConstraint (шарниры, пружины, плоскости и
	     т.д.); принадлежат объекту и удаляются в деструкторе.
	*/
	idList<idAFConstraint *>constraints;					// all frame independent constraints
	/*
	[EN] primaryConstraints: non-owning subset of constraints selected by BuildTrees() as primary (bilateral joints
	     inside a tree, solved by idAFTree).
	[RU] primaryConstraints: невладеющее подмножество ограничений, выбранных BuildTrees() как первичные
	     (двусторонние шарниры в дереве, решаются idAFTree).
	*/
	idList<idAFConstraint *>primaryConstraints;				// list with primary constraints
	/*
	[EN] auxiliaryConstraints: non-owning list of all other constraints (limits, contacts, friction, springs,
	     secondary joints) solved together by the LCP solver; frame constraints are appended for the duration of a
	     frame and then removed.
	[RU] auxiliaryConstraints: невладеющий список всех остальных ограничений (лимиты, контакты, трение, пружины,
	     вторичные шарниры), решаемых вместе LCP-решателем; frame-ограничения добавляются на время кадра и затем
	     убираются.
	*/
	idList<idAFConstraint *>auxiliaryConstraints;			// list with auxiliary constraints
	/*
	[EN] frameConstraints: non-owning list of temporary constraints registered with AddFrameConstraint() for the
	     current frame only (contacts, limits, friction helpers, steering, suspension).
	[RU] frameConstraints: невладеющий список временных ограничений, зарегистрированных через AddFrameConstraint()
	     только на текущий кадр (контакты, лимиты, помощники трения, рулевое управление, подвеска).
	*/
	idList<idAFConstraint *>frameConstraints;				// constraints that only live one frame
	/*
	[EN] contactConstraints: owned pool/list of contact constraint objects matching the base contacts of the
	     current frame; reused across frames and deleted in the destructor.
	[RU] contactConstraints: принадлежащий пул/список контактных ограничений, соответствующих базовым контактам
	     текущего кадра; переиспользуется между кадрами и удаляется в деструкторе.
	*/
	idList<idAFConstraint_Contact *>contactConstraints;		// contact constraints
	/*
	[EN] contactBodies: body id for each contact in the base contact list (same order), telling
	     SetupContactConstraints() which body produced the contact.
	[RU] contactBodies: id тела для каждого контакта из базового списка контактов (в том же порядке); указывает
	     SetupContactConstraints(), какое тело создало контакт.
	*/
	idList<int>				contactBodies;					// body id for each contact
	/*
	[EN] collisions: non-owning list of collisions detected between the current and next states during
	     CheckForCollisions(); processed by ApplyCollisions().
	[RU] collisions: невладеющий список столкновений между текущим и следующим состояниями, найденных в
	     CheckForCollisions(); обрабатывается ApplyCollisions().
	*/
	idList<AFCollision_t>	collisions;						// collisions
	/*
	[EN] changedAF: true when the figure structure (bodies/constraints) changed; forces BuildTrees() on the next
	     Evaluate(). Initialized to true in the constructor.
	[RU] changedAF: истина при изменении структуры фигуры (тел/ограничений); требует BuildTrees() в следующем
	     Evaluate(). В конструкторе инициализируется истиной.
	*/
	bool					changedAF;						// true when the articulated figure just changed

							// properties
	/*
	[EN] linearFriction: default translational friction given to new bodies whose linearFriction is -1 (constructor
	     default 0.005).
	[RU] linearFriction: трение поступательного движения по умолчанию для новых тел с linearFriction = -1 (в
	     конструкторе 0.005).
	*/
	float					linearFriction;					// default translational friction
	/*
	[EN] angularFriction: default rotational friction given to new bodies whose linearFriction is -1 (constructor
	     default 0.005).
	[RU] angularFriction: трение вращения по умолчанию для новых тел с linearFriction = -1 (в конструкторе 0.005).
	*/
	float					angularFriction;				// default rotational friction
	/*
	[EN] contactFriction: default contact friction given to new bodies at AddBody (constructor default 0.8).
	[RU] contactFriction: контактное трение по умолчанию, задаваемое новым телам в AddBody (в конструкторе 0.8).
	*/
	float					contactFriction;				// default friction with contact surfaces
	/*
	[EN] bouncyness: default bounce factor given to new bodies whose bouncyness is -1 (constructor default 0.4).
	[RU] bouncyness: коэффициент отскока по умолчанию для новых тел с bouncyness = -1 (в конструкторе 0.4).
	*/
	float					bouncyness;						// default bouncyness
	/*
	[EN] totalMass: sum of all body masses, recomputed by BuildTrees(); if forceTotalMass > 0 it becomes
	     forceTotalMass after rescaling.
	[RU] totalMass: сумма масс всех тел, пересчитывается в BuildTrees(); при forceTotalMass > 0 после
	     масштабирования становится равна forceTotalMass.
	*/
	float					totalMass;						// total mass of articulated figure
	/*
	[EN] forceTotalMass: desired total mass override set by SetMass(); -1 disables scaling, > 0 makes BuildTrees()
	     rescale body masses/inertias to match it.
	[RU] forceTotalMass: желаемая общая масса из SetMass(); -1 отключает масштабирование, > 0 заставляет
	     BuildTrees() пересчитать массы/инерции тел под неё.
	*/
	float					forceTotalMass;					// force this total mass

	/*
	[EN] suspendVelocity: max allowed body velocities before the figure may rest: x = linear, y = angular
	     (constructor: 10, 15).
	[RU] suspendVelocity: максимальные скорости тел для разрешения покоя: x — линейная, y — угловая (в конструкторе
	     10, 15).
	*/
	idVec2					suspendVelocity;				// simulation may not be suspended if a body has more velocity
	/*
	[EN] suspendAcceleration: max allowed body accelerations before resting: x = linear, y = angular (constructor
	     sets both to 20).
	[RU] suspendAcceleration: максимальные ускорения тел для разрешения покоя: x — линейное, y — угловое (в
	     конструкторе оба 20).
	*/
	idVec2					suspendAcceleration;			// simulation may not be suspended if a body has more acceleration
	/*
	[EN] noMoveTime: duration in seconds that all bodies must barely move before the figure rests (constructor
	     default 1.0).
	[RU] noMoveTime: длительность в секундах, в течение которой все тела должны почти не двигаться до засыпания (в
	     конструкторе 1.0).
	*/
	float					noMoveTime;						// suspend simulation if hardly any movement for this many seconds
	/*
	[EN] noMoveTranslation: maximum translation drift in world units still counted as no movement (constructor
	     default 10).
	[RU] noMoveTranslation: максимальное смещение в мировых юнитах, ещё считающееся неподвижностью (в конструкторе
	     10).
	*/
	float					noMoveTranslation;				// maximum translation considered no movement
	/*
	[EN] noMoveRotation: maximum rotation drift in degrees still counted as no movement (constructor default 10).
	[RU] noMoveRotation: максимальный поворот в градусах, ещё считающийся неподвижностью (в конструкторе 10).
	*/
	float					noMoveRotation;					// maximum rotation considered no movement
	/*
	[EN] minMoveTime: minimum active time in seconds before sleeping is allowed; <= 0 disables (constructor default
	     -1).
	[RU] minMoveTime: минимальное время активности в секундах до разрешения сна; <= 0 отключает (в конструкторе
	     -1).
	*/
	float					minMoveTime;					// if > 0 the simulation is never suspended before running this many seconds
	/*
	[EN] maxMoveTime: maximum active time in seconds after which the figure always sleeps; <= 0 disables
	     (constructor default -1).
	[RU] maxMoveTime: максимальное время активности в секундах, после которого фигура засыпает всегда; <= 0
	     отключает (в конструкторе -1).
	*/
	float					maxMoveTime;					// if > 0 the simulation is always suspeded after running this many seconds
	/*
	[EN] impulseThreshold: minimum impulse magnitude that can activate/affect the figure in ApplyImpulse
	     (constructor default 500), avoiding endless re-activation from tiny impulses.
	[RU] impulseThreshold: минимальная величина импульса, способная активировать/сдвинуть фигуру в ApplyImpulse (в
	     конструкторе 500); защищает от бесконечной реактивации мелкими импульсами.
	*/
	float					impulseThreshold;				// threshold below which impulses are ignored to avoid continuous activation

	/*
	[EN] timeScale: simulation time multiplier set by SetTimeScale (1 = normal, 0.5 = slow motion, <= 0 freezes);
	     constructor default 1.0.
	[RU] timeScale: множитель времени симуляции из SetTimeScale (1 — норма, 0.5 — замедление, <= 0 замораживает); в
	     конструкторе 1.0.
	*/
	float					timeScale;						// the time is scaled with this value for slow motion effects
	/*
	[EN] timeScaleRampStart: start time of the linear time scale ramp in seconds (0 = inactive when end is also 0).
	[RU] timeScaleRampStart: время начала линейной рампы масштаба времени в секундах (0 = неактивна, если и end
	     равен 0).
	*/
	float					timeScaleRampStart;				// start of time scale change
	/*
	[EN] timeScaleRampEnd: end time of the time scale ramp in seconds; while now is inside [start, end] Evaluate
	     uses (now - start)/(end - start) as the time multiplier.
	[RU] timeScaleRampEnd: время конца рампы масштаба времени в секундах; пока now внутри [start, end], Evaluate
	     использует (now - start)/(end - start) как множитель времени.
	*/
	float					timeScaleRampEnd;				// end of time scale change

	/*
	[EN] jointFrictionScale: per-figure joint friction multiplier set by SetJointFrictionScale (0 = fall back to
	     cvar/default).
	[RU] jointFrictionScale: множитель трения шарниров фигуры из SetJointFrictionScale (0 — перейти к cvar/значению
	     по умолчанию).
	*/
	float					jointFrictionScale;				// joint friction scale
	/*
	[EN] jointFrictionDent: minimum friction multiplier of the joint friction dent (e.g. 0.5); dives from 1 to this
	     value and back to 1.
	[RU] jointFrictionDent: минимальный множитель трения зубца шарниров (например, 0.5); спад с 1 до этого значения
	     и возврат к 1.
	*/
	float					jointFrictionDent;				// joint friction dives from 1 to this value and goes up again
	/*
	[EN] jointFrictionDentStart: start time of the joint friction dent window in seconds of game time.
	[RU] jointFrictionDentStart: время начала окна зубца трения шарниров в секундах игрового времени.
	*/
	float					jointFrictionDentStart;			// start time of joint friction dent
	/*
	[EN] jointFrictionDentEnd: end time of the joint friction dent window in seconds of game time.
	[RU] jointFrictionDentEnd: время конца окна зубца трения шарниров в секундах игрового времени.
	*/
	float					jointFrictionDentEnd;			// end time of joint friction dent
	/*
	[EN] jointFrictionDentScale: friction multiplier computed each frame from the joint dent window by
	     ApplyFriction (0 outside the window).
	[RU] jointFrictionDentScale: множитель трения, вычисляемый каждый кадр из окна зубца шарниров в ApplyFriction
	     (0 вне окна).
	*/
	float					jointFrictionDentScale;			// dent scale

	/*
	[EN] contactFrictionScale: per-figure contact friction multiplier set by SetContactFrictionScale (0 = fall back
	     to cvar/default).
	[RU] contactFrictionScale: множитель контактного трения фигуры из SetContactFrictionScale (0 — перейти к
	     cvar/значению по умолчанию).
	*/
	float					contactFrictionScale;			// contact friction scale
	/*
	[EN] contactFrictionDent: minimum friction multiplier of the contact friction dent.
	[RU] contactFrictionDent: минимальный множитель зубца контактного трения.
	*/
	float					contactFrictionDent;			// contact friction dives from 1 to this value and goes up again
	/*
	[EN] contactFrictionDentStart: start time of the contact friction dent window in seconds of game time.
	[RU] contactFrictionDentStart: время начала окна зубца контактного трения в секундах игрового времени.
	*/
	float					contactFrictionDentStart;		// start time of contact friction dent
	/*
	[EN] contactFrictionDentEnd: end time of the contact friction dent window in seconds of game time.
	[RU] contactFrictionDentEnd: время конца окна зубца контактного трения в секундах игрового времени.
	*/
	float					contactFrictionDentEnd;			// end time of contact friction dent
	/*
	[EN] contactFrictionDentScale: contact friction multiplier computed each frame from the contact dent window by
	     ApplyFriction (0 outside the window).
	[RU] contactFrictionDentScale: множитель контактного трения, вычисляемый каждый кадр из окна зубца в
	     ApplyFriction (0 вне окна).
	*/
	float					contactFrictionDentScale;		// dent scale

	/*
	[EN] enableCollision: if true, contact gathering and collision checks are performed (default true).
	[RU] enableCollision: если истина, выполняется сбор контактов и проверка столкновений (по умолчанию истина).
	*/
	bool					enableCollision;				// if true collision detection is enabled
	/*
	[EN] selfCollision: if true, bodies of this same figure may collide with each other (subject to each body's
	     selfCollision flag; default true).
	[RU] selfCollision: если истина, тела этой же фигуры могут сталкиваться между собой (с учётом флага
	     selfCollision каждого тела; по умолчанию истина).
	*/
	bool					selfCollision;					// if true the self collision is allowed
	/*
	[EN] comeToRest: if true, the figure is allowed to fall asleep when TestIfAtRest succeeds (default true).
	[RU] comeToRest: если истина, фигуре разрешено засыпать при успехе TestIfAtRest (по умолчанию истина).
	*/
	bool					comeToRest;						// if true the figure can come to rest
	/*
	[EN] linearTime: cached value of af_useLinearTime for which the current trees were built; if the cvar differs
	     at Evaluate(), trees are rebuilt (initialized true in constructor).
	[RU] linearTime: кэшированное значение af_useLinearTime, под которое построены текущие деревья; если cvar
	     отличается в Evaluate(), деревья перестраиваются (в конструкторе истина).
	*/
	bool					linearTime;						// if true use the linear time algorithm
	/*
	[EN] noImpact: if true, ApplyImpulse/AddForce ignore input and the figure cannot be pushed or activated by
	     collisions (default false).
	[RU] noImpact: если истина, ApplyImpulse/AddForce игнорируют воздействия, а фигуру нельзя толкать или
	     активировать столкновениями (по умолчанию ложь).
	*/
	bool					noImpact;						// if true do not activate when another object collides
	/*
	[EN] worldConstraintsLocked: if true, Translate()/Rotate() move only bodies and do not adjust world-anchored
	     constraints (default false).
	[RU] worldConstraintsLocked: если истина, Translate()/Rotate() двигают только тела и не меняют привязанные к
	     миру ограничения (по умолчанию ложь).
	*/
	bool					worldConstraintsLocked;			// if true world constraints cannot be moved
	/*
	[EN] forcePushable: if true, IsPushable() stays true even when a masterBody is present (default false).
	[RU] forcePushable: если истина, IsPushable() остаётся истинным даже при наличии masterBody (по умолчанию
	     ложь).
	*/
	bool					forcePushable;					// if true can be pushed even when bound to a master

							// physics state
	/*
	[EN] current: active figure state (atRest, rest/activation timers, pushVelocity).
	[RU] current: активное состояние фигуры (atRest, таймеры покоя/активации, pushVelocity).
	*/
	AFPState_t				current;
	/*
	[EN] saved: copy of the figure state stored by SaveState() and written to/read from save games.
	[RU] saved: копия состояния фигуры, сохраняемая SaveState() и записываемая/читаемая в сохранениях.
	*/
	AFPState_t				saved;

	/*
	[EN] masterBody: optional synthetic body representing the master entity when the figure is bound via
	     SetMaster(); owned and deleted in the destructor, NULL when unbound.
	[RU] masterBody: необязательное синтетическое тело, представляющее мастер-сущность при привязке через
	     SetMaster(); принадлежит объекту, удаляется в деструкторе, NULL без привязки.
	*/
	idAFBody *				masterBody;						// master body
	/*
	[EN] lcp: Linear Complementarity Problem solver allocated with idLCP::AllocSymmetric() in the constructor and
	     deleted in the destructor; solves the auxiliary constraint rows every frame.
	[RU] lcp: решатель задачи линейной дополнительности, создаваемый idLCP::AllocSymmetric() в конструкторе и
	     удаляемый в деструкторе; решает вспомогательные строки ограничений каждый кадр.
	*/
	idLCP *					lcp;							// linear complementarity problem solver

private:
	/*
	[EN] BuildTrees: rebuilds solver lists and trees after a structural change. Clears primary/auxiliary lists and
	     old trees, resets body tree links/constraint lists and totals totalMass (rescaling bodies if
	     forceTotalMass > 0). With af_useLinearTime, it picks bilateral non-loop constraints with allowPrimary as
	     primary (assigning parent/children), creates one tree per parentless root, warns if the figure splits into
	     multiple trees, and sorts each tree. Without linear time, every body gets its own one-body tree and all
	     constraints become auxiliary.
	[RU] BuildTrees: перестраивает списки решателя и деревья после изменения структуры. Очищает списки
	     первичных/вспомогательных ограничений и старые деревья, сбрасывает связи тел/списки ограничений и считает
	     totalMass (масштабируя тела при forceTotalMass > 0). При af_useLinearTime выбирает двусторонние
	     нециклические ограничения с allowPrimary как первичные (назначая parent/children), создаёт по дереву на
	     каждый корень без родителя, предупреждает при нескольких деревьях и сортирует каждое дерево. Без linear
	     time каждое тело получает отдельное дерево из одного элемента, а все ограничения становятся
	     вспомогательными.
	*/
	void					BuildTrees( void );
	/*
	[EN] IsClosedLoop: walks parent pointers from body1 and body2 up to their tree roots and returns true if both
	     end at the same root, meaning a primary constraint between them would close a loop and therefore must be
	     solved as auxiliary.
	[RU] IsClosedLoop: поднимается по указателям parent от body1 и body2 до корней деревьев и возвращает истину,
	     если оба пришли к одному корню: первичное ограничение между ними замкнуло бы цикл и должно решаться как
	     вспомогательное.

	@param body1 [EN] First body of the prospective constraint.
	@param body1 [RU] Первое тело предполагаемого ограничения.
	@param body2 [EN] Second body of the prospective constraint.
	@param body2 [RU] Второе тело предполагаемого ограничения.
	@return [EN] True if body1 and body2 are already connected through the tree hierarchy.
	@return [RU] Истина, если body1 и body2 уже связаны через иерархию дерева.
	*/
	bool					IsClosedLoop( const idAFBody *body1, const idAFBody *body2 ) const;
	/*
	[EN] PrimaryFactor: calls Factor() on every solver tree, precomputing effective inverse inertias and
	     transformed Jacobians for the primary constraints before the force solves.
	[RU] PrimaryFactor: вызывает Factor() для каждого дерева решателя, заранее вычисляя эффективные обратные
	     инерции и преобразованные якобианы первичных ограничений перед решением сил.
	*/
	void					PrimaryFactor( void );
	/*
	[EN] EvaluateBodies: rebuilds each body's 6x6 world spatial inertia I and its inverse from the current world
	     axis, mass and inertia tensor, sets fl.spatialInertiaSparse (true when centerOfMass is at the origin) and
	     zeroes auxForce. Note: the timeStep parameter is currently unused in the implementation.
	[RU] EvaluateBodies: пересчитывает мировую пространственную инерцию 6x6 и её обратную для каждого тела по
	     текущей мировой ориентации, массе и тензору инерции, ставит fl.spatialInertiaSparse (истина, если
	     centerOfMass в начале) и обнуляет auxForce. Примечание: параметр timeStep в реализации сейчас не
	     используется.

	@param timeStep [EN] Current simulation step in seconds (unused in the original).
	@param timeStep [RU] Текущий шаг симуляции в секундах (не используется в оригинале).
	*/
	void					EvaluateBodies( float timeStep );
	/*
	[EN] EvaluateConstraints: calls Evaluate(invTimeStep) for every primary constraint (copying J2 into J) and
	     every auxiliary constraint, adds all contact constraints to the frame constraint list, and builds each
	     constrained body's J matrix from its primary constraint's transposed J1. Called before the frame
	     constraint solve in Evaluate().
	[RU] EvaluateConstraints: вызывает Evaluate(invTimeStep) для каждого первичного ограничения (копируя J2 в J) и
	     каждого вспомогательного ограничения, добавляет все контактные ограничения в список frame-ограничений и
	     строит матрицу J тела по транспонированному J1 его первичного ограничения. Вызывается до решения
	     frame-ограничений в Evaluate().

	@param timeStep [EN] Current simulation step in seconds; its inverse is passed to constraints.
	@param timeStep [RU] Текущий шаг симуляции в секундах; обратная величина передаётся ограничениям.
	*/
	void					EvaluateConstraints( float timeStep );
	/*
	[EN] AddFrameConstraints: appends every constraint registered this frame in frameConstraints to the
	     auxiliaryConstraints list so the LCP solver includes them.
	[RU] AddFrameConstraints: добавляет все зарегистрированные в этом кадре ограничения из frameConstraints в
	     список auxiliaryConstraints, чтобы LCP-решатель их учёл.
	*/
	void					AddFrameConstraints( void );
	/*
	[EN] RemoveFrameConstraints: drops the appended frame constraints from auxiliaryConstraints by truncating its
	     length and clears the frameConstraints list; the constraint objects themselves are not deleted.
	[RU] RemoveFrameConstraints: убирает добавленные frame-ограничения из auxiliaryConstraints, обрезая длину
	     списка, и очищает frameConstraints; сами объекты ограничений не удаляются.
	*/
	void					RemoveFrameConstraints( void );
	/*
	[EN] ApplyFriction: no-op if cvar af_skipFriction is set. Computes jointFrictionDentScale and
	     contactFrictionDentScale from their [start, end] time windows (V-shape: 1 -> dent at midpoint -> 1, 0
	     outside), then calls ApplyFriction(invTimeStep) on all primary, auxiliary and frame constraints.
	[RU] ApplyFriction: ничего не делает при включённом cvar af_skipFriction. Вычисляет jointFrictionDentScale и
	     contactFrictionDentScale по их окнам [start, end] (V-образная форма: 1 -> dent в середине -> 1, 0 вне
	     окна), затем вызывает ApplyFriction(invTimeStep) у всех первичных, вспомогательных и frame-ограничений.

	@param timeStep [EN] Current simulation step in seconds; its inverse is passed to constraints.
	@param timeStep [RU] Текущий шаг симуляции в секундах; обратная величина передаётся ограничениям.
	@param endTimeMSec [EN] Current game time in milliseconds used to evaluate the dent windows.
	@param endTimeMSec [RU] Текущее игровое время в миллисекундах для вычисления окон зубцов.
	*/
	void					ApplyFriction( float timeStep, float endTimeMSec );
	/*
	[EN] PrimaryForces: calls CalculateForces(timeStep) on every tree, computing body accelerations and applying
	     primary constraint forces to each body's totalForce; also called again from AuxiliaryForces after the LCP
	     solve recalculates auxiliary forces.
	[RU] PrimaryForces: вызывает CalculateForces(timeStep) для каждого дерева, вычисляя ускорения тел и добавляя
	     силы первичных ограничений в totalForce; также вызывается повторно из AuxiliaryForces после пересчёта
	     вспомогательных сил.

	@param timeStep [EN] Current simulation step in seconds.
	@param timeStep [RU] Текущий шаг симуляции в секундах.
	*/
	void					PrimaryForces( float timeStep  );
	/*
	[EN] AuxiliaryForces: gathers all auxiliary constraint rows, computes their effective LCP matrix using the tree
	     responses (idAFTree::Response), solves for Lagrange multipliers with lcp->Solve (respecting lo/hi bounds
	     and boxIndex mapping from boxed rows to their boxConstraint's row) and accumulates forces on bodies. On
	     failure (bad matrix) it returns early without applying forces and without clearing the temporary stack
	     pointers response/responseIndex (original behavior); after success it recalculates primary forces and
	     clears those pointers.
	[RU] AuxiliaryForces: собирает все строки вспомогательных ограничений, строит их эффективную матрицу LCP по
	     откликам деревьев (idAFTree::Response), находит множители Лагранжа через lcp->Solve (с учётом границ lo/hi
	     и отображения boxIndex из ограниченных строк на строку их boxConstraint) и накапливает силы на телах. При
	     неудаче (плохая матрица) выходит досрочно без применения сил и без очистки временных указателей на стек
	     response/responseIndex (поведение оригинала); после успеха пересчитывает первичные силы и очищает эти
	     указатели.

	@param timeStep [EN] Current simulation step in seconds (invTimeStep used in LCP terms).
	@param timeStep [RU] Текущий шаг симуляции в секундах (обратная величина используется в членах LCP).
	*/
	void					AuxiliaryForces( float timeStep );
	/*
	[EN] VerifyContactConstraints: post-integration safety pass that projects body next-state linear velocities so
	     no body keeps moving into a contact normal (removes 1.0001 * (v . n) along the normal for body1 and the
	     opposite component for body2). The original also contains an older #if 0 impulse-based implementation with
	     a GetCenterOfMass-distance comment.
	[RU] VerifyContactConstraints: пост-интеграционная проверка, проецирующая линейные скорости следующего
	     состояния так, чтобы тела не продолжали двигаться внутрь поверхности контакта (убирает 1.0001 * (v . n)
	     вдоль нормали для body1 и противоположную компоненту для body2). В оригинале также есть старый
	     закомментированный #if 0 вариант через импульсы.
	*/
	void					VerifyContactConstraints( void );
	/*
	[EN] SetupContactConstraints: resizes the owned contact constraints pool to contacts.Num(), then for each base
	     contact calls its Setup() with the owner body (from contactBodies) and, when the contact entity is the
	     figure's own entity, the other body bodies[contacts[i].id], otherwise NULL (world/other entity).
	[RU] SetupContactConstraints: изменяет размер пула контактных ограничений до contacts.Num() и для каждого
	     базового контакта вызывает Setup() с телом-владельцем (из contactBodies) и, если сущность контакта —
	     собственная сущность фигуры, вторым телом bodies[contacts[i].id], иначе NULL (мир/другая сущность).
	*/
	void					SetupContactConstraints( void );
	/*
	[EN] ApplyContactForces: empty no-op in the original (its entire implementation is disabled inside #if 0),
	     called from Evaluate().
	[RU] ApplyContactForces: пустая функция в оригинале (вся реализация отключена внутри #if 0), вызывается из
	     Evaluate().
	*/
	void					ApplyContactForces( void );
	/*
	[EN] Evolve: advances every body from current to next state: computes next spatial velocity from acceleration,
	     clamps linear and angular velocities to af_maxLinearVelocity/af_maxAngularVelocity (cvar values divided by
	     timeStep when > 0), ensures contact non-penetration via VerifyContactConstraints, integrates next origin
	     and integrates orientation by converting angular velocity to a rotation matrix (OrthoNormalizeSelf), then
	     applies linear and angular friction damping to the next velocity.
	[RU] Evolve: переводит каждое тело из current в next: вычисляет следующую пространственную скорость по
	     ускорению, ограничивает линейную и угловую скорости значениями af_maxLinearVelocity/af_maxAngularVelocity
	     (cvar делённый на timeStep, если > 0), обеспечивает непроникновение контактов через
	     VerifyContactConstraints, интегрирует следующее начало и ориентацию через матрицу поворота из угловой
	     скорости (OrthoNormalizeSelf), затем применяет демпфирование линейным и угловым трением к следующей
	     скорости.

	@param timeStep [EN] Simulation step in seconds.
	@param timeStep [RU] Шаг симуляции в секундах.
	*/
	void					Evolve( float timeStep );
	/*
	[EN] SetupCollisionForBody: prepares the collision world for queries on body and returns a passEntity to skip.
	     If self-collision is off (or disabled for this body/af_skipSelfCollision), it disables all clip models and
	     passes gameLocal.world if any noCollision constraint binds body to the world. Otherwise it enables clip
	     models of bodies with selfCollision, disables body itself and bodies directly noCollision-linked to it,
	     and also passes gameLocal.world if bound to the world.
	[RU] SetupCollisionForBody: готовит коллизионный мир к запросам для тела и возвращает passEntity, который нужно
	     пропустить. Если самоколлизия выключена (или отключена для тела/af_skipSelfCollision), выключает все
	     клип-модели и передаёт gameLocal.world, если тело привязано к миру ограничением noCollision. Иначе
	     включает клип-модели тел с selfCollision, выключает само тело и тела, напрямую связанные с ним
	     noCollision, и тоже передаёт gameLocal.world при привязке к миру.

	@param body [EN] Body being prepared for collision queries.
	@param body [RU] Тело, подготавливаемое к коллизионным запросам.
	@return [EN] Entity to pass through clip queries (gameLocal.world or NULL).
	@return [RU] Сущность, пропускаемая в коллизионных запросах (gameLocal.world или NULL).
	*/
	idEntity *				SetupCollisionForBody( idAFBody *body ) const;
	/*
	[EN] CollisionImpulse: resolves one collision between body and the entity hit in collision: computes relative
	     velocity at the contact point, clamps sticking, computes the bounce impulse with body bounciness and both
	     entities' inverse masses/inertias, applies the opposite impulse to the other entity, and calls
	     self->Collide(collision, velocity). Returns the Collide result (true means the impact was handled, e.g.
	     damage/gib). Returns false when the hit entity is self; timeStep is unused. Comment in the original calls
	     it silly as it ignores the AF structure.
	[RU] CollisionImpulse: обрабатывает одно столкновение тела с задетой сущностью: считает относительную скорость
	     в точке контакта, не даёт прилипнуть, вычисляет импульс отскока с учётом bounciness и обратных
	     масс/инерций обеих сущностей, применяет противоположный импульс другой сущности и вызывает
	     self->Collide(collision, velocity). Возвращает результат Collide (истина — удар обработан, например
	     урон/гиб). Возвращает ложь, если задета сама сущность; timeStep не используется. Комментарий в оригинале
	     называет метод наивным, так как он не учитывает структуру AF.

	@param timeStep [EN] Current simulation step (unused in the original).
	@param timeStep [RU] Текущий шаг симуляции (не используется в оригинале).
	@param body [EN] Body that collided.
	@param body [RU] Столкнувшееся тело.
	@param collision [EN] Collision trace describing the hit.
	@param collision [RU] Трассировка столкновения с описанием удара.
	@return [EN] True if self->Collide reported the hit as handled; false otherwise.
	@return [RU] Истина, если self->Collide сообщил, что удар обработан; иначе ложь.
	*/
	bool					CollisionImpulse( float timeStep, idAFBody *body, trace_t &collision );
	/*
	[EN] ApplyCollisions: iterates collisions collected by CheckForCollisions and calls CollisionImpulse on each;
	     stops and returns true as soon as one Collide callback reports the impact as handled (in Evaluate this
	     sets atRest and comeToRest to force a rest check).
	[RU] ApplyCollisions: перебирает столкновения из CheckForCollisions и вызывает CollisionImpulse для каждого;
	     останавливается и возвращает истину, как только один вызов Collide сообщает об обработке удара (в Evaluate
	     это выставляет atRest и comeToRest для принудительной проверки покоя).

	@param timeStep [EN] Current simulation step in seconds.
	@param timeStep [RU] Текущий шаг симуляции в секундах.
	@return [EN] True if any collision reported handled by self->Collide, false otherwise.
	@return [RU] Истина, если какое-либо столкновение обработано self->Collide; иначе ложь.
	*/
	bool					ApplyCollisions( float timeStep );
	/*
	[EN] CheckForCollisions: clears the collisions list and, if enableCollision is on, for every body with non-zero
	     clipMask performs a clip.Motion from current origin to next origin with the rotation between current and
	     next axis (passing the SetupCollisionForBody entity). On a hit it shortens next state to the impact pose
	     and records trace + body, then relinks the body clip model at its next pose. timeStep is unused.
	[RU] CheckForCollisions: очищает список collisions и, если enableCollision включён, для каждого тела с
	     ненулевым clipMask выполняет clip.Motion из текущего начала в следующее с поворотом между текущей и
	     следующей осями (с passEntity из SetupCollisionForBody). При попадании сокращает следующее состояние до
	     позы удара и записывает trace + тело, затем перепривязывает клип-модель тела в следующей позе. timeStep не
	     используется.

	@param timeStep [EN] Current simulation step (unused in the original).
	@param timeStep [RU] Текущий шаг симуляции (не используется в оригинале).
	*/
	void					CheckForCollisions( float timeStep );
	/*
	[EN] ClearExternalForce: zeroes externalForce (accumulated forces/torques) in both current and next states of
	     every body at the end of a simulated frame.
	[RU] ClearExternalForce: обнуляет externalForce (накопленные силы/моменты) в current и next состояниях каждого
	     тела в конце симулированного кадра.
	*/
	void					ClearExternalForce( void );
	/*
	[EN] AddGravity: adds mass * gravityVector to the linear part of current->externalForce for every body at the
	     end of Evaluate (and in Activate when waking from rest).
	[RU] AddGravity: добавляет mass * gravityVector в линейную часть current->externalForce каждого тела в конце
	     Evaluate (и в Activate при пробуждении из покоя).
	*/
	void					AddGravity( void );
	/*
	[EN] SwapStates: swaps current and next pointers of every body so the integrated next state becomes current for
	     the next frame.
	[RU] SwapStates: меняет местами указатели current и next у каждого тела, чтобы проинтегрированное следующее
	     состояние стало текущим для следующего кадра.
	*/
	void					SwapStates( void );
	/*
	[EN] TestIfAtRest: decides whether the figure may go to sleep. Returns true immediately if already at rest;
	     adds timeStep to activateTime and enforces minMoveTime/maxMoveTime; implements the no-move window (records
	     atRestOrigin/axis when noMoveTime==0, then after exceeding the threshold checks max translation and
	     rotation against tolerances); finally returns false if any body's linear/angular velocity or acceleration
	     exceeds suspendVelocity/suspendAcceleration, otherwise true.
	[RU] TestIfAtRest: решает, можно ли усыпить фигуру. Сразу возвращает истину, если она уже в покое; добавляет
	     timeStep к activateTime и проверяет minMoveTime/maxMoveTime; реализует окно неподвижности (запоминает
	     atRestOrigin/axis при noMoveTime==0, затем по истечении порога сравнивает максимальные смещение и поворот
	     с допусками); наконец возвращает ложь, если скорость или ускорение любого тела превышают
	     suspendVelocity/suspendAcceleration, иначе истину.

	@param timeStep [EN] Current simulation step in seconds added to timers.
	@param timeStep [RU] Текущий шаг симуляции в секундах, прибавляемый к таймерам.
	@return [EN] True if the figure is slow enough to come to rest, false if it must keep simulating.
	@return [RU] Истина, если фигура достаточно медленная для покоя; ложь, если симуляцию нужно продолжать.
	*/
	bool					TestIfAtRest( float timeStep );
	/*
	[EN] Rest: puts the figure to sleep: sets current.atRest = gameLocal.time (ms), zeroes every body's current
	     spatialVelocity and externalForce, and calls self->BecomeInactive(TH_PHYSICS) so the owner entity stops
	     thinking until activated.
	[RU] Rest: усыпляет фигуру: ставит current.atRest = gameLocal.time (мс), обнуляет spatialVelocity и
	     externalForce каждого тела в current и вызывает self->BecomeInactive(TH_PHYSICS), чтобы сущность-владелец
	     перестала думать до активации.
	*/
	void					Rest( void );
	/*
	[EN] AddPushVelocity: if the given 6-component velocity is non-zero, adds it to current spatialVelocity of
	     every body. Evaluate calls it twice: with -current.pushVelocity before the solve (simulate in the pusher
	     frame) and with +current.pushVelocity after it.
	[RU] AddPushVelocity: если заданная 6-компонентная скорость не нулевая, прибавляет её к текущей spatialVelocity
	     каждого тела. Evaluate вызывает дважды: с -current.pushVelocity до решения (симуляция в системе толкателя)
	     и с +current.pushVelocity после.

	@param pushVelocity [EN] Spatial velocity to add (linear 0..2, angular 3..5).
	@param pushVelocity [RU] Добавляемая пространственная скорость (линейная 0..2, угловая 3..5).
	*/
	void					AddPushVelocity( const idVec6 &pushVelocity );
	/*
	[EN] DebugDraw: developer visualization driven by cvars: highlights a named constraint (af_highlightConstraint,
	     optional constrained bodies via af_showConstrainedBodies) and body (af_highlightBody), draws body
	     models/names/mass/inertia/velocities (af_showBodies, af_showBodyNames, af_showMass, af_showTotalMass,
	     af_showInertia, af_showVelocity), constraint shapes and names (af_showConstraints, af_showPrimaryOnly,
	     af_showConstraintNames) and tree links (af_showTrees, af_showActive).
	[RU] DebugDraw: отладочная визуализация по cvar-ам: подсвечивает указанное ограничение (af_highlightConstraint,
	     опционально связанные тела через af_showConstrainedBodies) и тело (af_highlightBody), рисует
	     модели/имена/массу/инерцию/скорости тел (af_showBodies, af_showBodyNames, af_showMass, af_showTotalMass,
	     af_showInertia, af_showVelocity), формы и имена ограничений (af_showConstraints, af_showPrimaryOnly,
	     af_showConstraintNames) и связи деревьев (af_showTrees, af_showActive).
	*/
	void					DebugDraw( void );
};

#endif /* !__PHYSICS_AF_H__ */
