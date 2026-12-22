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

CLASS_DECLARATION( idForce, idForce_Field )
END_CLASS

/*
================
idForce_Field::idForce_Field

[EN] Constructor: inactive uniform field, pointing along +Z, no torque, no
     clip model, affects every physics body.
[RU] Конструктор: неактивное равномерное поле, направленное по +Z, без
     момента вращения и без клип-модели; воздействует на все тела.
================
*/
idForce_Field::idForce_Field( void ) {
	type			= FORCEFIELD_UNIFORM;	// [EN] uniform force mode by default / [RU] по умолчанию равномерная сила
	applyType		= FORCEFIELD_APPLY_FORCE;	// [EN] apply continuous force / [RU] прикладываем постоянную силу
	magnitude		= 0.0f;					// [EN] zero strength until configured / [RU] нулевая сила до настройки
	dir.Set( 0, 0, 1 );						// [EN] default direction +Z / [RU] направление по умолчанию +Z
	randomTorque	= 0.0f;					// [EN] no random spin / [RU] случайного вращения нет
	playerOnly		= false;				// [EN] affect all bodies / [RU] воздействуем на все тела
	monsterOnly		= false;
	clipModel		= NULL;					// [EN] volume not set yet / [RU] объём ещё не задан
}

/*
================
idForce_Field::~idForce_Field

[EN] Destructor: frees the owned clip model (SetClipModel takes ownership).
[RU] Деструктор: освобождает принадлежащую полю клип-модель (SetClipModel
     передаёт владение полю).
================
*/
idForce_Field::~idForce_Field( void ) {
	if ( this->clipModel ) {
		delete this->clipModel;
	}
}

/*
================
idForce_Field::Save

[EN] Writes field settings and the clip model into a save game.
[RU] Записывает настройки поля и клип-модель в сохранение.
@param savefile [EN] save game being written / [RU] записываемое сохранение
================
*/
void idForce_Field::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( type );				// [EN] force distribution type / [RU] тип распределения силы
	savefile->WriteInt( applyType);			// [EN] force/velocity/impulse mode / [RU] режим сила/скорость/импульс
	savefile->WriteFloat( magnitude );		// [EN] strength / [RU] сила
	savefile->WriteVec3( dir );				// [EN] uniform direction / [RU] направление равномерной силы
	savefile->WriteFloat( randomTorque );	// [EN] random spin strength / [RU] сила случайного вращения
	savefile->WriteBool( playerOnly );		// [EN] only players flag / [RU] флаг «только игроки»
	savefile->WriteBool( monsterOnly );		// [EN] only monsters flag / [RU] флаг «только монстры»
	savefile->WriteClipModel( clipModel );	// [EN] geometry of the field volume / [RU] геометрия объёма поля
}

/*
================
idForce_Field::Restore

[EN] Reads field settings and clip model from a save game.
[RU] Читает настройки поля и клип-модель из сохранения.
@param savefile [EN] save game being read / [RU] читаемое сохранение
================
*/
void idForce_Field::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( (int &)type );		// [EN] restore enum as int / [RU] восстанавливаем enum как int
	savefile->ReadInt( (int &)applyType);
	savefile->ReadFloat( magnitude );
	savefile->ReadVec3( dir );
	savefile->ReadFloat( randomTorque );
	savefile->ReadBool( playerOnly );
	savefile->ReadBool( monsterOnly );
	savefile->ReadClipModel( clipModel );	// [EN] recreate volume geometry / [RU] воссоздаём геометрию объёма
}

/*
================
idForce_Field::SetClipModel

[EN] Replaces the field volume, deleting the previously owned model.
[RU] Заменяет объём поля, удаляя ранее принадлежавшую полю модель.
@param clipModel [EN] new clip model (ownership moves to this object) / [RU] новая клип-модель (владение переходит полю)
================
*/
void idForce_Field::SetClipModel( idClipModel *clipModel ) {
	if ( this->clipModel && clipModel != this->clipModel ) {
		// [EN] Free old model unless the caller passed the same pointer. / [RU] Освобождаем старую модель, если передан не тот же указатель.
		delete this->clipModel;
	}
	this->clipModel = clipModel;
}

/*
================
idForce_Field::Uniform

[EN] Configures a uniform force: `force` gives both direction and magnitude.
[RU] Настраивает равномерную силу: `force` задаёт и направление, и модуль.
@param force [EN] force vector / [RU] вектор силы
================
*/
void idForce_Field::Uniform( const idVec3 &force ) {
	dir = force;					// [EN] direction = normalized force / [RU] направление = нормированная сила
	magnitude = dir.Normalize();	// [EN] magnitude = length before normalize, dir becomes unit / [RU] magnitude = длина до нормировки, dir становится единичным
	type = FORCEFIELD_UNIFORM;
}

/*
================
idForce_Field::Explosion

[EN] Configures outward force from the clip model origin.
[RU] Настраивает силу наружу от центра клип-модели.
@param force [EN] field strength / [RU] сила поля
================
*/
void idForce_Field::Explosion( float force ) {
	magnitude = force;
	type = FORCEFIELD_EXPLOSION;
}

/*
================
idForce_Field::Implosion

[EN] Configures inward force towards the clip model origin.
[RU] Настраивает силу внутрь, к центру клип-модели.
@param force [EN] field strength / [RU] сила поля
================
*/
void idForce_Field::Implosion( float force ) {
	magnitude = force;
	type = FORCEFIELD_IMPLOSION;
}

/*
================
idForce_Field::RandomTorque

[EN] Sets strength of random torque applied to bodies in the field.
[RU] Задаёт силу случайного вращающего момента для тел в поле.
@param force [EN] torque strength (0 disables) / [RU] сила момента (0 отключает)
================
*/
void idForce_Field::RandomTorque( float force ) {
	randomTorque = force;
}

/*
================
idForce_Field::Evaluate

[EN] Finds every trace-model clip inside the transformed field volume and
     affects its entity according to type/applyType: force (continuous),
     velocity (set speed) or impulse (instant push), optionally adding random
     rotational velocity/torque. playerOnly/monsterOnly filter by physics type.
[RU] Находит все trace-модели внутри объёма поля (с учётом его позиции и
     поворота) и воздействует на их сущности по type/applyType: сила
     (постоянная), скорость (установить скорость) или импульс (мгновенный
     толчок), при необходимости добавляя случайное вращение. Фильтры
     playerOnly/monsterOnly ограничивают тип физики.
@param time [EN] current game time in ms (unused by this field) / [RU] текущее игровое время в мс (здесь не используется)
================
*/
void idForce_Field::Evaluate( int time ) {
	int numClipModels, i;				// [EN] number of candidates and loop index / [RU] число кандидатов и индекс цикла
	idBounds bounds;					// [EN] world-space bounds of the field / [RU] мировые границы поля
	idVec3 force, torque, angularVelocity;	// [EN] temporary force/torque/angular speed vectors / [RU] временные векторы силы/момента/угловой скорости
	idClipModel *cm, *clipModelList[ MAX_GENTITIES ];	// [EN] candidate clips and current clip / [RU] список кандидатов и текущая клип-модель

	assert( clipModel );	// [EN] field volume must be set before evaluating / [RU] объём поля должен быть задан до Evaluate

	// [EN] Transform local field bounds to world space. / [RU] Переводим локальные границы поля в мировые координаты.
	bounds.FromTransformedBounds( clipModel->GetBounds(), clipModel->GetOrigin(), clipModel->GetAxis() );
	// [EN] -1 = any contents; collect all clip models touching field bounds. / [RU] -1 = любые contents; собираем клип-модели в границах поля.
	numClipModels = gameLocal.clip.ClipModelsTouchingBounds( bounds, -1, clipModelList, MAX_GENTITIES );

	for ( i = 0; i < numClipModels; i++ ) {
		cm = clipModelList[ i ];	// [EN] candidate body clip / [RU] клип-модель очередного тела

		if ( !cm->IsTraceModel() ) {
			continue;	// [EN] only trace models (bodies/props) are affected / [RU] затрагиваем только trace-модели (тела/предметы)
		}

		idEntity *entity = cm->GetEntity();	// [EN] owner entity of this clip / [RU] сущность-владелец клипа

		if ( !entity ) {
			continue;	// [EN] world brush without entity / [RU] геометрия мира без сущности
		}
		
		idPhysics *physics = entity->GetPhysics();	// [EN] physics interface of entity / [RU] физический интерфейс сущности

		if ( playerOnly ) {
			if ( !physics->IsType( idPhysics_Player::Type ) ) {
				continue;	// [EN] only player bodies allowed / [RU] разрешены только тела игрока
			}
		} else if ( monsterOnly ) {
			if ( !physics->IsType( idPhysics_Monster::Type ) ) {
				continue;	// [EN] only monster bodies allowed / [RU] разрешены только тела монстров
			}
		}

		// [EN] Exact overlap test between candidate clip and field clip model. / [RU] Точная проверка пересечения кандидата с клип-моделью поля.
		if ( !gameLocal.clip.ContentsModel( cm->GetOrigin(), cm, cm->GetAxis(), -1,
									clipModel->Handle(), clipModel->GetOrigin(), clipModel->GetAxis() ) ) {
			continue;
		}

		// [EN] Direction of the force depends on the field type. / [RU] Направление силы зависит от типа поля.
		switch( type ) {
			case FORCEFIELD_UNIFORM: {
				force = dir;	// [EN] fixed direction / [RU] фиксированное направление
				break;
			}
			case FORCEFIELD_EXPLOSION: {
				force = cm->GetOrigin() - clipModel->GetOrigin();	// [EN] from field center to body / [RU] от центра поля к телу
				force.Normalize();
				break;
			}
			case FORCEFIELD_IMPLOSION: {
				force = clipModel->GetOrigin() - cm->GetOrigin();	// [EN] from body to field center / [RU] от тела к центру поля
				force.Normalize();
				break;
			}
			default: {
				gameLocal.Error( "idForce_Field: invalid type" );
				break;
			}
		}

		if ( randomTorque != 0.0f ) {
			// [EN] Random torque axis in [-1,1]^3; ensure non-zero. / [RU] Случайная ось момента в [-1,1]^3; гарантируем ненулевой вектор.
			torque[0] = gameLocal.random.CRandomFloat();
			torque[1] = gameLocal.random.CRandomFloat();
			torque[2] = gameLocal.random.CRandomFloat();
			if ( torque.Normalize() == 0.0f ) {
				torque[2] = 1.0f;
			}
		}

		switch( applyType ) {
			case FORCEFIELD_APPLY_FORCE: {
				if ( randomTorque != 0.0f ) {
					// [EN] Apply force at an offset point to produce spin. / [RU] Прикладываем силу со смещением, чтобы возникло вращение.
					entity->AddForce( gameLocal.world, cm->GetId(), cm->GetOrigin() + torque.Cross( dir ) * randomTorque, dir * magnitude );
				}
				else {
					// [EN] Pure central force: force vector = direction * magnitude. / [RU] Чистая центральная сила: направление * модуль.
					entity->AddForce( gameLocal.world, cm->GetId(), cm->GetOrigin(), force * magnitude );
				}
				break;
			}
			case FORCEFIELD_APPLY_VELOCITY: {
				// [EN] Directly override linear velocity and partially blend angular velocity. / [RU] Прямо задаём линейную скорость и частично подмешиваем угловую.
				physics->SetLinearVelocity( force * magnitude, cm->GetId() );
				if ( randomTorque != 0.0f ) {
					angularVelocity = physics->GetAngularVelocity( cm->GetId() );
					physics->SetAngularVelocity( 0.5f * (angularVelocity + torque * randomTorque), cm->GetId() );
				}
				break;
			}
			case FORCEFIELD_APPLY_IMPULSE: {
				if ( randomTorque != 0.0f ) {
					// [EN] Instant impulse with offset for spin. / [RU] Мгновенный импульс со смещением для вращения.
					entity->ApplyImpulse( gameLocal.world, cm->GetId(), cm->GetOrigin() + torque.Cross( dir ) * randomTorque, dir * magnitude );
				}
				else {
					entity->ApplyImpulse( gameLocal.world, cm->GetId(), cm->GetOrigin(), force * magnitude );
				}
				break;
			}
			default: {
				gameLocal.Error( "idForce_Field: invalid apply type" );
				break;
			}
		}
	}
}
