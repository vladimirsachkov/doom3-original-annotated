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

#ifndef __FORCE_FIELD_H__
#define __FORCE_FIELD_H__

/*
===============================================================================

	[EN] Force field: a volume described by a clip model that pushes objects
	     inside it (uniform wind, explosion, implosion) with optional random
	     torque. Can be restricted to players or monsters only.
	[RU] Силовое поле: объём, заданный клип-моделью, который толкает объекты
	     внутри себя (равномерный поток, взрыв, имплозия) и при необходимости
	     добавляет случайный вращающий момент. Можно ограничить только
	     игроками или только монстрами.

===============================================================================
*/

// [EN] Shape of the force distribution. / [RU] Характер распределения силы.
enum forceFieldType {
	FORCEFIELD_UNIFORM,		// [EN] same force everywhere in the field / [RU] одинаковая сила во всём поле
	FORCEFIELD_EXPLOSION,	// [EN] pushes away from clip model origin / [RU] толкает от центра клип-модели
	FORCEFIELD_IMPLOSION	// [EN] pulls towards clip model origin / [RU] тянет к центру клип-модели
};

// [EN] What happens to bodies inside the field. / [RU] Что делаем с телами внутри поля.
enum forceFieldApplyType {
	FORCEFIELD_APPLY_FORCE,		// [EN] apply a continuous force / [RU] прикладываем постоянную силу
	FORCEFIELD_APPLY_VELOCITY,	// [EN] set body velocity / [RU] задаём скорость тела
	FORCEFIELD_APPLY_IMPULSE	// [EN] apply an instantaneous impulse / [RU] прикладываем мгновенный импульс
};

/*
 * [EN] idForce_Field is an idForce generator registered in the physics force
 *      list. Evaluate() applies its effect to every physics object touching
 *      the field volume each physics frame.
 * [RU] idForce_Field — генератор силы (наследник idForce), регистрируемый в
 *      списке сил физики. Evaluate() каждый физический кадр воздействует на
 *      все физические объекты, попадающие в объём поля.
 */
class idForce_Field : public idForce {

public:
	CLASS_PROTOTYPE( idForce_Field );

	/* [EN] Saves configuration (not pointer to clipModel). / [RU] Сохраняет настройки (без указателя на clipModel). */
	void				Save( idSaveGame *savefile ) const;
	/* [EN] Restores saved configuration. / [RU] Восстанавливает сохранённые настройки. */
	void				Restore( idRestoreGame *savefile );

	/* [EN] Creates an inactive force field. / [RU] Создаёт неактивное силовое поле. */
	idForce_Field( void );
	virtual				~idForce_Field( void );
	/*
	 * [EN] Uniform constant force in direction of `force` with magnitude |force|.
	 * [RU] Равномерная постоянная сила по направлению `force` с модулем |force|.
	 * @param force [EN] force vector (direction * magnitude) / [RU] вектор силы (направление * модуль)
	 */
	void				Uniform( const idVec3 &force );
	/*
	 * [EN] Explosion away from the clip model origin.
	 * [RU] Взрыв: сила направлена от центра клип-модели.
	 * @param force [EN] strength at field origin / [RU] сила в центре поля
	 */
	void				Explosion( float force );
	/*
	 * [EN] Implosion towards the clip model origin.
	 * [RU] Имплозия: сила направлена к центру клип-модели.
	 * @param force [EN] strength at field origin / [RU] сила в центре поля
	 */
	void				Implosion( float force );
	/*
	 * [EN] Enables random torque (spin) added to affected bodies.
	 * [RU] Включает случайный вращающий момент (раскручивание) для задетых тел.
	 * @param force [EN] torque strength / [RU] сила вращения
	 */
	void				RandomTorque( float force );
	/*
	 * [EN] Selects how the field affects bodies.
	 * [RU] Выбирает способ воздействия поля на тела.
	 * @param type [EN] force/velocity/impulse mode / [RU] режим силы/скорости/импульса
	 */
	void				SetApplyType( const forceFieldApplyType type ) { applyType = type; }
	/*
	 * [EN] Restricts the field to players only.
	 * [RU] Ограничивает действие поля только игроками.
	 * @param set [EN] true = only players / [RU] true = только игроки
	 */
	void				SetPlayerOnly( bool set ) { playerOnly = set; }
	/*
	 * [EN] Restricts the field to monsters only.
	 * [RU] Ограничивает действие поля только монстрами.
	 * @param set [EN] true = only monsters / [RU] true = только монстры
	 */
	void				SetMonsterOnly( bool set ) { monsterOnly = set; }
	/*
	 * [EN] Sets the field volume (clip model is owned by the caller).
	 * [RU] Задаёт объём поля (клип-модель принадлежит вызывающему коду).
	 * @param clipModel [EN] box/trace model of the field volume / [RU] модель объёма поля
	 */
	void				SetClipModel( idClipModel *clipModel );

public: // [EN] common force interface / [RU] общий интерфейс силы
	/*
	 * [EN] Applies the field to all physics objects inside the volume once.
	 * [RU] Один раз применяет поле ко всем физическим объектам внутри объёма.
	 * @param time [EN] current game time in ms / [RU] текущее игровое время в мс
	 */
	virtual void		Evaluate( int time );

private:
	// [EN] Force properties / [RU] Параметры поля
	forceFieldType		type;			// [EN] uniform/explosion/implosion / [RU] равномерное/взрыв/имплозия
	forceFieldApplyType	applyType;		// [EN] force/velocity/impulse / [RU] сила/скорость/импульс
	float				magnitude;		// [EN] field strength / [RU] сила поля
	idVec3				dir;			// [EN] direction for uniform mode / [RU] направление для равномерного режима
	float				randomTorque;	// [EN] extra random spin strength / [RU] сила случайного вращения
	bool				playerOnly;		// [EN] affect only players / [RU] воздействовать только на игроков
	bool				monsterOnly;	// [EN] affect only monsters / [RU] воздействовать только на монстров
	idClipModel *		clipModel;		// [EN] non-owned volume descriptor / [RU] описание объёма (не владеет им)
};

#endif /* !__FORCE_FIELD_H__ */
