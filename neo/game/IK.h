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
#ifndef __GAME_IK_H__
#define __GAME_IK_H__

// [EN] Translation of the section banner: IK base class with a simple fast two-bone solver.
// [RU] Перевод баннера секции: базовый класс IK с простым быстрым решателем для двух костей.
/*
===============================================================================

  IK base class with a simple fast two bone solver.

===============================================================================
*/

// [EN] IK_ANIM: name of the animation used to pose the IK-affected joints ("ik_pose").
// [RU] IK_ANIM: имя анимации, используемой для позы суставов под управлением IK ("ik_pose").
#define IK_ANIM				"ik_pose"

// [EN] idIK: base class for inverse kinematics helpers attached to an entity's animated model.
// [RU] idIK: базовый класс помощников инверсной кинематики, привязанных к анимированной модели сущности.
class idIK {
public:
// [EN] Constructor.
// [RU] Конструктор.
							idIK( void );
// [EN] Virtual destructor (subclasses idIK_Walk and idIK_Reach are deleted through this type).
// [RU] Виртуальный деструктор (подклассы idIK_Walk и idIK_Reach удаляются через этот тип).
	virtual					~idIK( void );

// [EN] Save: writes the IK state to a save game.
// [RU] Save: записывает состояние IK в сохранение.
// @param savefile [EN] save writer / [RU] писатель сохранения
	void					Save( idSaveGame *savefile ) const;
// [EN] Restore: reads the IK state back.
// [RU] Restore: читает состояние IK обратно.
// @param savefile [EN] save reader / [RU] читатель сохранения
	void					Restore( idRestoreGame *savefile );

// [EN] IsInitialized: true after a successful Init.
// [RU] IsInitialized: true после успешного Init.
// @return [EN] true if ready to Evaluate / [RU] true, если можно вызывать Evaluate
	bool					IsInitialized( void ) const;

// [EN] Init: looks up the animation and the joints used by this IK controller.
// [RU] Init: находит анимацию и суставы, используемые этим IK-контроллером.
// @param self [EN] entity owning the model / [RU] сущность-владелец модели
// @param anim [EN] name of the animation to modify / [RU] имя изменяемой анимации
// @param modelOffset [EN] offset of the model from the entity origin / [RU] смещение модели от начала координат сущности
// @return [EN] true on success / [RU] true при успехе
	virtual bool			Init( idEntity *self, const char *anim, const idVec3 &modelOffset );
// [EN] Evaluate: called every frame; adjusts the joints of the current animation.
// [RU] Evaluate: вызывается каждый кадр; корректирует суставы текущей анимации.
	virtual void			Evaluate( void );
// [EN] ClearJointMods: removes the IK modifications from the joints.
// [RU] ClearJointMods: снимает IK-изменения с суставов.
	virtual void			ClearJointMods( void );

// [EN] SolveTwoBones: analytic two-bone IK (given the start, the target end, a direction and both bone lengths, returns the middle joint position).
// [RU] SolveTwoBones: аналитическая IK для двух костей (по началу, цели, направлению и длинам костей вычисляет положение среднего сустава).
// @param startPos [EN] first bone origin / [RU] начало первой кости
// @param endPos [EN] desired end position / [RU] желаемая конечная позиция
// @param dir [EN] bend direction / [RU] направление изгиба
// @param len0 [EN] length of the first bone / [RU] длина первой кости
// @param len1 [EN] length of the second bone / [RU] длина второй кости
// @param jointPos [EN] receives the middle joint position / [RU] сюда записывается позиция среднего сустава
// @return [EN] true if the target is reachable / [RU] true, если цель достижима
	bool					SolveTwoBones( const idVec3 &startPos, const idVec3 &endPos, const idVec3 &dir, float len0, float len1, idVec3 &jointPos );
// [EN] GetBoneAxis: builds the orientation of a bone from its start, end and a forward direction.
// [RU] GetBoneAxis: строит ориентацию кости из её начала, конца и направления вперёд.
// @param startPos [EN] bone start / [RU] начало кости
// @param endPos [EN] bone end / [RU] конец кости
// @param dir [EN] forward direction / [RU] направление вперёд
// @param axis [EN] receives the orientation / [RU] сюда записывается ориентация
// @return [EN] length of the bone / [RU] длина кости
	float					GetBoneAxis( const idVec3 &startPos, const idVec3 &endPos, const idVec3 &dir, idMat3 &axis );

// [EN] protected: data shared by all IK controllers.
// [RU] protected: данные, общие для всех IK-контроллеров.
protected:
// [EN] initialized: true when Init has found everything it needs.
// [RU] initialized: true, когда Init нашёл всё необходимое.
	bool					initialized;
// [EN] ik_activate: whether this controller is currently enabled.
// [RU] ik_activate: включён ли контроллер сейчас.
	bool					ik_activate;
// [EN] self: entity using the animated model.
// [RU] self: сущность, использующая анимированную модель (комментарий оригинала).
	idEntity *				self;				// entity using the animated model
// [EN] animator: animator of that entity.
// [RU] animator: аниматор этой сущности (комментарий оригинала).
	idAnimator *			animator;			// animator on entity
// [EN] modifiedAnim: index of the animation being modified.
// [RU] modifiedAnim: индекс изменяемой анимации (комментарий оригинала).
	int						modifiedAnim;		// animation modified by the IK
// [EN] modelOffset: model offset from the entity origin, in entity space.
// [RU] modelOffset: смещение модели от начала сущности в пространстве сущности.
	idVec3					modelOffset;
};


// [EN] Translation of the section banner: IK controller for a walking character with an arbitrary number of legs.
// [RU] Перевод баннера секции: IK-контроллер для ходячего персонажа с произвольным числом ног.
/*
===============================================================================

  IK controller for a walking character with an arbitrary number of legs.	

===============================================================================
*/

// [EN] idIK_Walk: makes the feet of a walking character follow the ground.
// [RU] idIK_Walk: заставляет ступни ходячего персонажа следовать за землёй.
class idIK_Walk : public idIK {
public:

// [EN] Constructor.
// [RU] Конструктор.
							idIK_Walk( void );
// [EN] Virtual destructor: frees the foot clip model.
// [RU] Виртуальный деструктор: освобождает клип-модель ступни.
	virtual					~idIK_Walk( void );

// [EN] Save: writes the walker state.
// [RU] Save: записывает состояние ходьбы.
// @param savefile [EN] save writer / [RU] писатель сохранения
	void					Save( idSaveGame *savefile ) const;
// [EN] Restore: reads the walker state.
// [RU] Restore: читает состояние ходьбы.
// @param savefile [EN] save reader / [RU] читатель сохранения
	void					Restore( idRestoreGame *savefile );

// [EN] Init: collects the leg joints, bone lengths and tuning from the animation.
// [RU] Init: собирает суставы ног, длины костей и настройки из анимации.
// @param self [EN] entity owning the model / [RU] сущность-владелец модели
// @param anim [EN] animation to modify / [RU] изменяемая анимация
// @param modelOffset [EN] model offset / [RU] смещение модели
// @return [EN] true on success / [RU] true при успехе
	virtual bool			Init( idEntity *self, const char *anim, const idVec3 &modelOffset );
// [EN] Evaluate: moves the legs so that the feet stay on the floor.
// [RU] Evaluate: двигает ноги так, чтобы ступни оставались на полу.
	virtual void			Evaluate( void );
// [EN] ClearJointMods: removes the leg modifications.
// [RU] ClearJointMods: снимает изменения с ног.
	virtual void			ClearJointMods( void );

// [EN] EnableAll: enable every leg.
// [RU] EnableAll: включить все ноги.
	void					EnableAll( void );
// [EN] DisableAll: disable every leg.
// [RU] DisableAll: отключить все ноги.
	void					DisableAll( void );
// [EN] EnableLeg: enable one leg.
// [RU] EnableLeg: включить одну ногу.
// @param num [EN] leg index / [RU] индекс ноги
	void					EnableLeg( int num );
// [EN] DisableLeg: disable one leg.
// [RU] DisableLeg: отключить одну ногу.
// @param num [EN] leg index / [RU] индекс ноги
	void					DisableLeg( int num );

// [EN] private: walker data.
// [RU] private: данные ходьбы.
private:
// [EN] MAX_LEGS: hard limit of supported legs (fixed-size arrays below).
// [RU] MAX_LEGS: жёсткий предел числа ног (для массивов фиксированного размера ниже).
	static const int		MAX_LEGS		= 8;

// [EN] footModel: clip model used to trace the feet against the world.
// [RU] footModel: клип-модель для трассировки ступней по миру.
	idClipModel *			footModel;

// [EN] numLegs: number of legs found; enabledLegs: how many are currently active.
// [RU] numLegs: найдено ног; enabledLegs: сколько сейчас включено.
	int						numLegs;
	int						enabledLegs;
// [EN] Joint handles of each leg: foot, ankle, knee, hip and a direction joint, indexed by leg.
// [RU] Дескрипторы суставов каждой ноги: ступня, лодыжка, колено, бедро и направляющий сустав, по индексу ноги.
	jointHandle_t			footJoints[MAX_LEGS];
	jointHandle_t			ankleJoints[MAX_LEGS];
	jointHandle_t			kneeJoints[MAX_LEGS];
	jointHandle_t			hipJoints[MAX_LEGS];
	jointHandle_t			dirJoints[MAX_LEGS];
// [EN] waistJoint: joint of the pelvis/waist moved to keep balance.
// [RU] waistJoint: сустав таза/пояса, двигаемый для баланса.
	jointHandle_t			waistJoint;

// [EN] Forward axes of the hip and knee joints (used to orient the solved bones).
// [RU] Направления вперёд суставов бедра и колена (для ориентации решённых костей).
	idVec3					hipForward[MAX_LEGS];
	idVec3					kneeForward[MAX_LEGS];

// [EN] Lengths of the upper and lower leg bones, per leg.
// [RU] Длины костей бедра и голени, по ноге.
	float					upperLegLength[MAX_LEGS];
	float					lowerLegLength[MAX_LEGS];

// [EN] Rest orientations from the upper/lower leg to the hip/knee joint, per leg.
// [RU] Ориентации покоя от бедра/голени к суставу бедра/колена, по ноге.
	idMat3					upperLegToHipJoint[MAX_LEGS];
	idMat3					lowerLegToKneeJoint[MAX_LEGS];

// [EN] smoothing: how quickly leg corrections blend in; waistSmoothing: same for the waist.
// [RU] smoothing: скорость сглаживания поправок ног; waistSmoothing: то же для пояса.
	float					smoothing;
	float					waistSmoothing;
// [EN] footShift: vertical foot correction; waistShift: vertical waist correction.
// [RU] footShift: вертикальная поправка ступни; waistShift: вертикальная поправка пояса.
	float					footShift;
	float					waistShift;
// [EN] Minimum allowed waist height above the floor and above the ankles.
// [RU] Минимальная допустимая высота пояса над полом и над лодыжками.
	float					minWaistFloorDist;
	float					minWaistAnkleDist;
// [EN] How far up/down to trace for the floor around each foot.
// [RU] Насколько вверх/вниз трассировать пол вокруг каждой ступни.
	float					footUpTrace;
	float					footDownTrace;
// [EN] tiltWaist: allow leaning the waist; usePivot: use the pivot foot logic.
// [RU] tiltWaist: разрешить наклон пояса; usePivot: использовать логику опорной ноги.
	bool					tiltWaist;
	bool					usePivot;

// [EN] State kept between frames:
// [RU] Состояние, хранимое между кадрами:
	// state
// [EN] pivotFoot: leg currently carrying the weight (-1 = none).
// [RU] pivotFoot: нога, несущая вес (-1 = нет).
	int						pivotFoot;
// [EN] pivotYaw: yaw of the body when the pivot was chosen.
// [RU] pivotYaw: yaw тела в момент выбора опорной ноги.
	float					pivotYaw;
// [EN] pivotPos: position of the pivot foot.
// [RU] pivotPos: позиция опорной ступни.
	idVec3					pivotPos;
// [EN] oldHeightsValid: whether the cached heights below are usable.
// [RU] oldHeightsValid: пригодны ли закэшированные высоты ниже.
	bool					oldHeightsValid;
// [EN] oldWaistHeight: waist height from the previous frame.
// [RU] oldWaistHeight: высота пояса из предыдущего кадра.
	float					oldWaistHeight;
// [EN] oldAnkleHeights: ankle heights from the previous frame, per leg.
// [RU] oldAnkleHeights: высоты лодыжек из предыдущего кадра, по ноге.
	float					oldAnkleHeights[MAX_LEGS];
// [EN] waistOffset: accumulated waist offset.
// [RU] waistOffset: накопленное смещение пояса.
	idVec3					waistOffset;
};


// [EN] Translation of the section banner: IK controller for reaching a position with an arm or leg.
// [RU] Перевод баннера секции: IK-контроллер для дотягивания рукой или ногой до позиции.
/*
===============================================================================

  IK controller for reaching a position with an arm or leg.

===============================================================================
*/

// [EN] idIK_Reach: moves an arm (or leg) so that the hand/foot reaches a target.
// [RU] idIK_Reach: двигает руку (или ногу) так, чтобы кисть/ступня достигла цели.
class idIK_Reach : public idIK {
public:

// [EN] Constructor.
// [RU] Конструктор.
							idIK_Reach( void );
// [EN] Virtual destructor.
// [RU] Виртуальный деструктор.
	virtual					~idIK_Reach( void );

// [EN] Save: writes the reach state.
// [RU] Save: записывает состояние дотягивания.
// @param savefile [EN] save writer / [RU] писатель сохранения
	void					Save( idSaveGame *savefile ) const;
// [EN] Restore: reads the reach state.
// [RU] Restore: читает состояние дотягивания.
// @param savefile [EN] save reader / [RU] читатель сохранения
	void					Restore( idRestoreGame *savefile );

// [EN] Init: collects the arm joints, bone lengths and rest orientations.
// [RU] Init: собирает суставы рук, длины костей и ориентации покоя.
// @param self [EN] entity owning the model / [RU] сущность-владелец модели
// @param anim [EN] animation to modify / [RU] изменяемая анимация
// @param modelOffset [EN] model offset / [RU] смещение модели
// @return [EN] true on success / [RU] true при успехе
	virtual bool			Init( idEntity *self, const char *anim, const idVec3 &modelOffset );
// [EN] Evaluate: solves the arm chain towards the target.
// [RU] Evaluate: решает цепочку руки к цели.
	virtual void			Evaluate( void );
// [EN] ClearJointMods: removes the arm modifications.
// [RU] ClearJointMods: снимает изменения с рук.
	virtual void			ClearJointMods( void );

// [EN] private: reach data.
// [RU] private: данные дотягивания.
private:

// [EN] MAX_ARMS: hard limit of supported arms.
// [RU] MAX_ARMS: жёсткий предел числа рук.
	static const int		MAX_ARMS	= 2;

// [EN] numArms: arms found; enabledArms: arms currently active.
// [RU] numArms: найдено рук; enabledArms: сколько сейчас включено.
	int						numArms;
	int						enabledArms;
// [EN] Joint handles of each arm: hand, elbow, shoulder and a direction joint, indexed by arm.
// [RU] Дескрипторы суставов каждой руки: кисть, локоть, плечо и направляющий сустав, по индексу руки.
	jointHandle_t			handJoints[MAX_ARMS];
	jointHandle_t			elbowJoints[MAX_ARMS];
	jointHandle_t			shoulderJoints[MAX_ARMS];
	jointHandle_t			dirJoints[MAX_ARMS];

// [EN] Forward axes of the shoulder and elbow joints.
// [RU] Направления вперёд суставов плеча и локтя.
	idVec3					shoulderForward[MAX_ARMS];
	idVec3					elbowForward[MAX_ARMS];

// [EN] Lengths of the upper and lower arm bones, per arm.
// [RU] Длины костей плеча и предплечья, по руке.
	float					upperArmLength[MAX_ARMS];
	float					lowerArmLength[MAX_ARMS];

// [EN] Rest orientations from the upper/lower arm to the shoulder/elbow joint, per arm.
// [RU] Ориентации покоя от плеча/предплечья к суставу плеча/локтя, по руке.
	idMat3					upperArmToShoulderJoint[MAX_ARMS];
	idMat3					lowerArmToElbowJoint[MAX_ARMS];
};

// [EN] End of the include guard.
// [RU] Конец защиты от повторного включения.
#endif /* !__GAME_IK_H__ */
