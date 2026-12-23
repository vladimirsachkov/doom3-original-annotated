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

	[EN] File overview (Physics_StaticMulti.cpp): implementation of
	     idPhysics_StaticMulti, the static (never simulated) physics model that
	     manages a list of clip models. Two parallel idList containers hold the
	     data: current[] (staticPState_t per slot) and clipModels[] (owned
	     idClipModel pointers per slot). Slot index 0 always exists after
	     construction; trailing NULL slots are trimmed by SetClipModel.
	     Most methods accept a slot index id: >= 0 selects one slot, -1 usually
	     means "all slots" (see each method for exact semantics).
	     Original quirks preserved here: ClipTranslation/ClipRotation are not
	     implemented (they zero the trace and log a warning); Evaluate() returns
	     true whenever a master is bound even if the master did not move
	     (FIXME in original); SetOrigin(-1)/SetAxis(-1) use slot 0 as the
	     reference; ReadFromSnapshot does not relink clip models.
	     Terms: clip model = collision shape registered in the world's clip
	     sectors; master = entity this object follows; snapshot = compact
	     network state; static = ignores forces, impulses, gravity, contacts.

	[RU] Обзор файла (Physics_StaticMulti.cpp): реализация
	     idPhysics_StaticMulti — статической (без симуляции движения)
	     физической модели, управляющей списком клип-моделей. Данные лежат в
	     двух параллельных списках idList: current[] (staticPState_t на слот) и
	     clipModels[] (принадлежащие объекту указатели idClipModel на слот).
	     Слот с индексом 0 существует всегда после конструктора; хвостовые
	     NULL-слоты обрезаются в SetClipModel.
	     Большинство методов принимают индекс слота id: >= 0 выбирает один слот,
	     -1 обычно означает «все слоты» (точный смысл — в описании метода).
	     Особенности оригинала сохранены: ClipTranslation/ClipRotation не
	     реализованы (обнуляют трассировку и пишут предупреждение); Evaluate()
	     возвращает true при наличии мастера, даже если мастер не двигался
	     (FIXME в оригинале); SetOrigin(-1)/SetAxis(-1) используют слот 0 как
	     опорный; ReadFromSnapshot не перепривязывает клип-модели.
	     Термины: клип-модель — форма столкновений в секторах мира; мастер —
	     сущность, за которой следует объект; снапшот — компактное сетевое
	     состояние; статическая модель игнорирует силы, импульсы, гравитацию,
	     контакты.

===============================================================================
*/
/*
====================
[EN] CLASS_DECLARATION / END_CLASS: registers idPhysics_StaticMulti as a
     concrete class derived from idPhysics in Doom 3's runtime class system.
[RU] CLASS_DECLARATION / END_CLASS: регистрирует idPhysics_StaticMulti как
     конкретный класс, производный от idPhysics, в системе классов Doom 3.
====================
*/
CLASS_DECLARATION( idPhysics, idPhysics_StaticMulti )
END_CLASS

/*
====================
[EN] defaultState: file-scope global (external linkage, no "static" keyword)
     holding the neutral pose: origin (0,0,0), identity axes. Every
     idPhysics_StaticMulti constructor resets it, and SetClipModel passes it
     to current.AssureSize() so newly created pose slots start neutral.
[RU] defaultState: глобальная переменная файла (внешняя компоновка, без
     ключевого слова "static") с нейтральным положением: origin (0,0,0),
     единичные оси. Каждый конструктор idPhysics_StaticMulti сбрасывает её, а
     SetClipModel передаёт её в current.AssureSize(), чтобы новые слоты
     положения начинали с нейтральной позы.
====================
*/
staticPState_t defaultState;


/*
================
idPhysics_StaticMulti::idPhysics_StaticMulti
================
*/
/*
====================
[EN] idPhysics_StaticMulti: constructor. Clears the owner pointer and master flags, resets the global defaultState to a neutral pose, then seeds the lists with one slot: current[0] = defaultState and clipModels[0] = NULL.
[RU] idPhysics_StaticMulti: конструктор. Сбрасывает указатель на владельца и флаги мастера, сбрасывает глобальный defaultState в нейтральное положение и создаёт один начальный слот: current[0] = defaultState и clipModels[0] = NULL.
====================
*/
idPhysics_StaticMulti::idPhysics_StaticMulti( void ) {
	// [EN] No owner and no master yet; SetSelf(), SetMaster() and SetClipModel() fill these in later.
	// [RU] Владельца и мастера ещё нет; их позже задают SetSelf(), SetMaster() и SetClipModel().
	self = NULL;
	hasMaster = false;
	isOrientated = false;

	// [EN] Reset the shared global template. Note: this touches a process-wide variable, so it is not per-instance state (original design).
	// [RU] Сбрасываем общий глобальный шаблон. Внимание: это глобальная переменная процесса, а не состояние конкретного объекта (так в оригинале).
	defaultState.origin.Zero();
	defaultState.axis.Identity();
	defaultState.localOrigin.Zero();
	defaultState.localAxis.Identity();

	// [EN] Start with exactly one pose slot and one (NULL) clip model slot, so index 0 always exists.
	// [RU] Начинаем ровно с одного слота положения и одного слота (NULL) клип-модели, чтобы индекс 0 всегда существовал.
	current.SetNum( 1 );
	current[0] = defaultState;
	clipModels.SetNum( 1 );
	clipModels[0] = NULL;
}

/*
================
idPhysics_StaticMulti::~idPhysics_StaticMulti
================
*/
/*
====================
[EN] ~idPhysics_StaticMulti: destructor. Clears the owner entity's physics pointer if it points to this object, notifies all forces via idForce::DeletePhysics(), and deletes every clip model in clipModels (including the normal NULL-delete safety).
[RU] ~idPhysics_StaticMulti: деструктор. Сбрасывает указатель physics у сущности-владельца, если он указывает на этот объект, уведомляет все силы через idForce::DeletePhysics() и удаляет каждую клип-модель из clipModels (delete NULL безопасен).
====================
*/
idPhysics_StaticMulti::~idPhysics_StaticMulti( void ) {
	// [EN] Detach only if the entity still uses THIS physics object.
	// [RU] Отвязываемся, только если сущность всё ещё использует ИМЕННО этот объект.
	if ( self && self->GetPhysics() == this ) {
		self->SetPhysics( NULL );
	}
	// [EN] Forces (springs, drag, constant forces) must drop their pointer to this physics object.
	// [RU] Силы (пружины, сопротивление, постоянные силы) должны забыть указатель на этот объект.
	idForce::DeletePhysics( this );
	// [EN] i: loop index over all clip model slots. delete NULL is a no-op, so empty slots are fine. The lists themselves are destroyed automatically after the destructor body.
	// [RU] i: индекс цикла по всем слотам клип-моделей. delete NULL ничего не делает, поэтому пустые слоты безопасны. Сами списки уничтожаются автоматически после тела деструктора.
	for ( int i = 0; i < clipModels.Num(); i++ ) {
		delete clipModels[i];
	}
}

/*
================
idPhysics_StaticMulti::Save
================
*/
/*
====================
[EN] Save: writes the whole object to a savegame: owner entity reference, count and four pose fields for every slot of current, count and clip model for every slot of clipModels, and the two master flags.
     @param savefile [EN] savegame writer provided by the engine.
                          [RU] объект записи сохранения, переданный движком.
[RU] Save: записывает весь объект в сохранение: ссылку на сущность-владельца, количество и четыре поля положения каждого слота current, количество и клип-модель каждого слота clipModels, а также два флага мастера.
====================
*/
void idPhysics_StaticMulti::Save( idSaveGame *savefile ) const {
	// [EN] i: loop counter reused for the pose loop and the clip model loop.
	// [RU] i: счётчик цикла, используется и для цикла положений, и для цикла клип-моделей.
	int i;

	savefile->WriteObject( self );

	// [EN] First store how many pose slots follow so Restore knows how many to read.
	// [RU] Сначала сохраняем число слотов положения, чтобы Restore знал, сколько читать.
	savefile->WriteInt(current.Num());
	for  ( i = 0; i < current.Num(); i++ ) {
		savefile->WriteVec3( current[i].origin );
		savefile->WriteMat3( current[i].axis );
		savefile->WriteVec3( current[i].localOrigin );
		savefile->WriteMat3( current[i].localAxis );
	}

	// [EN] Store the clip model count; normally it equals current.Num().
	// [RU] Сохраняем число клип-моделей; обычно оно равно current.Num().
	savefile->WriteInt( clipModels.Num() );
	for ( i = 0; i < clipModels.Num(); i++ ) {
		savefile->WriteClipModel( clipModels[i] );
	}

	// [EN] Master flags are written after both lists.
	// [RU] Флаги мастера пишутся после обоих списков.
	savefile->WriteBool(hasMaster);
	savefile->WriteBool(isOrientated);
}

/*
================
idPhysics_StaticMulti::Restore
================
*/
/*
====================
[EN] Restore: reads the state written by Save(): owner reference, pose slots (resizing current with AssureSize), clip model slots (resizing clipModels with SetNum and reading each one), and master flags.
     @param savefile [EN] savegame reader provided by the engine.
                          [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает состояние, записанное Save(): ссылку на владельца, слоты положения (размер current через AssureSize), слоты клип-моделей (размер clipModels через SetNum и чтение каждой) и флаги мастера.
====================
*/
void idPhysics_StaticMulti::Restore( idRestoreGame *savefile ) {
	// [EN] i: loop counter for both read loops.
	//      num: element count read from the file for current and then reused for clipModels.
	// [RU] i: счётчик обоих циклов чтения.
	//      num: количество элементов, прочитанное из файла для current, затем повторно используется для clipModels.
	int i, num;

	savefile->ReadObject( reinterpret_cast<idClass *&>( self ) );

	savefile->ReadInt(num);
	// [EN] AssureSize guarantees at least num pose entries; the loop below overwrites every one of them (AssureSize, unlike SetNum, may allocate extra capacity in granularity steps).
	// [RU] AssureSize гарантирует не меньше num записей положения; цикл ниже перезаписывает их все (AssureSize, в отличие от SetNum, может выделять память с запасом по гранулярности).
	current.AssureSize( num );
	for ( i = 0; i < num; i++ ) {
		savefile->ReadVec3( current[i].origin );
		savefile->ReadMat3( current[i].axis );
		savefile->ReadVec3( current[i].localOrigin );
		savefile->ReadMat3( current[i].localAxis );
	}

	savefile->ReadInt(num);
	// [EN] Here SetNum is used (not AssureSize) because the clip models are pointers; ReadClipModel fills each slot (possibly creating or looking up a shared clip model).
	// [RU] Здесь используется SetNum (а не AssureSize), так как клип-модели — указатели; ReadClipModel заполняет каждый слот (создавая или находя общую клип-модель).
	clipModels.SetNum( num );
	for ( i = 0; i < num; i++ ) {
		savefile->ReadClipModel( clipModels[i] );
	}

	savefile->ReadBool(hasMaster);
	savefile->ReadBool(isOrientated);
}

/*
================
idPhysics_StaticMulti::SetSelf
================
*/
/*
====================
[EN] SetSelf: stores the owning entity; asserts e is not NULL.
     @param e [EN] owning entity; must not be NULL.
                   [RU] сущность-владелец; не должна быть NULL.
[RU] SetSelf: сохраняет сущность-владельца; проверяет, что e не NULL.
====================
*/
void idPhysics_StaticMulti::SetSelf( idEntity *e ) {
	assert( e );
	self = e;
}

/*
================
idPhysics_StaticMulti::RemoveIndex
================
*/
/*
====================
[EN] RemoveIndex: deletes slot id from both parallel lists. If freeClipModel is true and the slot owns a clip model, the model is deleted first. Later slots shift left by one. Invalid ids (< 0 or >= Num) are silently ignored.
     @param id [EN] slot index to remove.
                    [RU] индекс удаляемого слота.
     @param freeClipModel [EN] true = delete the clip model in the slot; false = keep the clip model alive (the caller takes over ownership).
                               [RU] true — удалить клип-модель в слоте; false — оставить клип-модель живой (владение забирает вызывающий).
[RU] RemoveIndex: удаляет слот id из обоих параллельных списков. Если freeClipModel == true и в слоте есть клип-модель, она сначала удаляется. Последующие слоты сдвигаются влево на один. Некорректные id (< 0 или >= Num) молча игнорируются.
====================
*/
void idPhysics_StaticMulti::RemoveIndex( int id, bool freeClipModel ) {
	// [EN] Range check: also relies on current and clipModels always having the same size.
	// [RU] Проверка диапазона: подразумевается, что current и clipModels всегда одного размера.
	if ( id < 0 || id >= clipModels.Num() ) {
		return;
	}
	// [EN] Delete the owned clip model only when requested; with freeClipModel=false the model is detached together with its slot but left alive.
	// [RU] Удаляем принадлежащую клип-модель только по запросу; при freeClipModel=false модель отцепляется вместе со слотом, но остаётся живой.
	if ( clipModels[id] && freeClipModel ) {
		delete clipModels[id];
		clipModels[id] = NULL;
	}
	// [EN] Remove the same index from both parallel lists to keep poses and clip models aligned.
	// [RU] Удаляем один и тот же индекс из обоих параллельных списков, чтобы положения и клип-модели остались согласованными.
	clipModels.RemoveIndex( id );
	current.RemoveIndex( id );
}

/*
================
idPhysics_StaticMulti::SetClipModel
================
*/
/*
====================
[EN] SetClipModel: installs model into slot id. Grows both lists to id+1 when needed (new pose slots get defaultState, new clip model slots get NULL). Frees the previous model in that slot when it differs and freeOld is true, stores and links the new model with clip model id = slot id. Finally trims trailing NULL slots, keeping at least slot 0.
     @param model [EN] new clip model (may be NULL); ownership transfers to this object.
                       [RU] новая клип-модель (может быть NULL); владение переходит объекту.
     @param density [EN] unused by static physics.
                         [RU] не используется статической физикой.
     @param id [EN] target slot index; expected >= 0 (negative values are NOT checked, original behavior).
                    [RU] индекс целевого слота; ожидается >= 0 (отрицательные значения НЕ проверяются, так в оригинале).
     @param freeOld [EN] if true, delete the old clip model in slot id when replacing it.
                         [RU] если true — удалить старую клип-модель в слоте id при замене.
[RU] SetClipModel: устанавливает model в слот id. При необходимости увеличивает оба списка до id+1 (новые слоты положения получают defaultState, новые слоты клип-моделей — NULL). Освобождает предыдущую модель в слоте, если она отличается и freeOld == true, сохраняет и привязывает новую модель с id клип-модели, равным индексу слота. В конце обрезает хвостовые NULL-слоты, оставляя минимум слот 0.
====================
*/
void idPhysics_StaticMulti::SetClipModel( idClipModel *model, float density, int id, bool freeOld ) {
	// [EN] i: loop index used at the end of the function to locate the last non-NULL slot when trimming.
	// [RU] i: индекс цикла, используется в конце функции для поиска последнего не-NULL слота при обрезке.
	int i;

	// [EN] The clip model is linked on behalf of self, so SetSelf() must have been called first.
	// [RU] Клип-модель привязывается от имени self, поэтому SetSelf() должен быть вызван заранее.
	assert( self );

	// [EN] Grow both lists to id+1: missing pose slots are filled with defaultState, missing clip model slots with NULL. Note: no check for id < 0 (original).
	// [RU] Увеличиваем оба списка до id+1: недостающие слоты положения заполняются defaultState, слоты клип-моделей — NULL. Проверки id < 0 нет (так в оригинале).
	if ( id >= clipModels.Num() ) {
		current.AssureSize( id+1, defaultState );
		clipModels.AssureSize( id+1, NULL );
	}

	// [EN] Free the old model only when it is different from the new one and the caller allows deleting it.
	// [RU] Освобождаем старую модель, только если она отличается от новой и вызывающий разрешил удаление.
	if ( clipModels[id] && clipModels[id] != model && freeOld ) {
		delete clipModels[id];
	}
	// [EN] Store and, if non-NULL, link the new clip model with its slot index as the clip model id.
	// [RU] Сохраняем новую клип-модель и, если она не NULL, привязываем её с индексом слота в качестве id клип-модели.
	clipModels[id] = model;
	if ( clipModels[id] ) {
		clipModels[id]->Link( gameLocal.clip, self, id, current[id].origin, current[id].axis );
	}

	// [EN] Trim trailing empty slots: walk backwards from the last slot down to index 1 and stop at the first non-NULL model. If everything above 0 is NULL, i becomes 0.
	// [RU] Обрезаем хвостовые пустые слоты: идём с конца к индексу 1 и останавливаемся на первой не-NULL модели. Если всё выше 0 — NULL, i становится 0.
	for ( i = clipModels.Num() - 1; i >= 1; i-- ) {
		if ( clipModels[i] ) {
			break;
		}
	}
	// [EN] SetNum(..., false) changes only the logical count without reallocating, so capacity may stay larger than Num (memory is reused by later growth).
	// [RU] SetNum(..., false) меняет только логическое количество без перевыделения памяти, поэтому запас ёмкости может остаться больше Num (память переиспользуется при следующем росте).
	current.SetNum( i+1, false );
	clipModels.SetNum( i+1, false );
}

/*
================
idPhysics_StaticMulti::GetClipModel
================
*/
/*
====================
[EN] GetClipModel: returns the clip model in slot id when id is in range and the slot is non-NULL; otherwise returns the world's shared default clip model.
     @param id [EN] slot index to query.
                    [RU] индекс запрашиваемого слота.
     @return [EN] pointer to clipModels[id] or to gameLocal.clip.DefaultClipModel().
                  [RU] указатель на clipModels[id] или на gameLocal.clip.DefaultClipModel().
[RU] GetClipModel: возвращает клип-модель слота id, если id в диапазоне и слот не NULL; иначе возвращает общую клип-модель по умолчанию из мира.
====================
*/
idClipModel *idPhysics_StaticMulti::GetClipModel( int id ) const {
	if ( id >= 0 && id < clipModels.Num() && clipModels[id] ) {
		return clipModels[id];
	}
	// [EN] Fallback shared clip model for out-of-range ids and NULL slots; callers must not delete it.
	// [RU] Запасная общая клип-модель для id вне диапазона и NULL-слотов; вызывающий не должен её удалять.
	return gameLocal.clip.DefaultClipModel();
}

/*
================
idPhysics_StaticMulti::GetNumClipModels
================
*/
/*
====================
[EN] GetNumClipModels: returns the size of clipModels (the number of slots, including slots that currently hold NULL).
     @return [EN] clipModels.Num().
                  [RU] clipModels.Num().
[RU] GetNumClipModels: возвращает размер clipModels (число слотов, включая слоты с NULL).
====================
*/
int idPhysics_StaticMulti::GetNumClipModels( void ) const {
	return clipModels.Num();
}

/*
================
idPhysics_StaticMulti::SetMass
================
*/
/*
====================
[EN] SetMass: intentional no-op; static physics ignores mass.
     @param mass [EN] ignored.
                      [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetMass: намеренная заглушка; статическая физика игнорирует массу.
====================
*/
void idPhysics_StaticMulti::SetMass( float mass, int id ) {
}

/*
================
idPhysics_StaticMulti::GetMass
================
*/
/*
====================
[EN] GetMass: always returns 0.0f.
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] always 0.0f.
                  [RU] всегда 0.0f.
[RU] GetMass: всегда возвращает 0.0f.
====================
*/
float idPhysics_StaticMulti::GetMass( int id ) const {
	return 0.0f;
}

/*
================
idPhysics_StaticMulti::SetContents
================
*/
/*
====================
[EN] SetContents: sets the contents bitmask on slot id, or on every non-NULL clip model when id == -1. Out-of-range ids are ignored.
     @param contents [EN] contents bitmask (CONTENTS_* flags).
                          [RU] битовая маска содержимого (флаги CONTENTS_*).
     @param id [EN] slot index, or -1 for all clip models.
                    [RU] индекс слота или -1 для всех клип-моделей.
[RU] SetContents: задаёт битовую маску содержимого слоту id или каждой не-NULL клип-модели при id == -1. Некорректные id игнорируются.
====================
*/
void idPhysics_StaticMulti::SetContents( int contents, int id ) {
	// [EN] i: loop counter used when id == -1 to visit every slot.
	// [RU] i: счётчик цикла для обхода всех слотов при id == -1.
	int i;

	if ( id >= 0 && id < clipModels.Num() ) {
		if ( clipModels[id] ) {
			clipModels[id]->SetContents( contents );
		}
	} else if ( id == -1 ) {
		// [EN] id == -1 is the wildcard: apply the mask to all clip models; any other id is ignored.
		// [RU] id == -1 — универсальное значение: применяем маску ко всем клип-моделям; любой другой id игнорируется.
		for ( i = 0; i < clipModels.Num(); i++ ) {
			if ( clipModels[i] ) {
				clipModels[i]->SetContents( contents );
			}
		}
	}
}

/*
================
idPhysics_StaticMulti::GetContents
================
*/
/*
====================
[EN] GetContents: returns the contents bitmask of slot id, or the bitwise OR of all non-NULL clip models' contents when id == -1. Other ids return 0.
     @param id [EN] slot index, or -1 to combine all clip models.
                    [RU] индекс слота или -1 для объединения всех клип-моделей.
     @return [EN] contents bitmask (0 for an empty or out-of-range slot).
                  [RU] битовая маска содержимого (0 для пустого слота или id вне диапазона).
[RU] GetContents: возвращает битовую маску содержимого слота id или побитовое ИЛИ содержимого всех не-NULL клип-моделей при id == -1. Другие id дают 0.
====================
*/
int idPhysics_StaticMulti::GetContents( int id ) const {
	// [EN] i: loop counter for the id == -1 case.
	//      contents: accumulator for the result; starts at 0 and is OR-ed with each slot's mask.
	// [RU] i: счётчик цикла для случая id == -1.
	//      contents: накопитель результата; начинается с 0 и объединяется по ИЛИ с маской каждого слота.
	int i, contents = 0;

	if ( id >= 0 && id < clipModels.Num() ) {
		if ( clipModels[id] ) {
			contents = clipModels[id]->GetContents();
		}
	} else if ( id == -1 ) {
		for ( i = 0; i < clipModels.Num(); i++ ) {
			if ( clipModels[i] ) {
				contents |= clipModels[i]->GetContents();
			}
		}
	}
	return contents;
}

/*
================
idPhysics_StaticMulti::SetClipMask
================
*/
/*
====================
[EN] SetClipMask: intentional no-op; static physics stores no clip mask.
     @param mask [EN] ignored.
                      [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetClipMask: намеренная заглушка; статическая физика не хранит маску столкновений.
====================
*/
void idPhysics_StaticMulti::SetClipMask( int mask, int id ) {
}

/*
================
idPhysics_StaticMulti::GetClipMask
================
*/
/*
====================
[EN] GetClipMask: always returns 0.
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetClipMask: всегда возвращает 0.
====================
*/
int idPhysics_StaticMulti::GetClipMask( int id ) const {
	return 0;
}

/*
================
idPhysics_StaticMulti::GetBounds
================
*/
/*
====================
[EN] GetBounds: with a valid slot id returns that clip model's local-space bounds. With id == -1 it builds the union of all clip models' world-space bounds (GetAbsBounds) and then subtracts the origin of the first non-NULL clip model from both min and max, converting the union to local space relative to that model. Any other case returns bounds_zero. The id == -1 result is stored in a shared static local overwritten by later calls.
     @param id [EN] slot index, or -1 for combined bounds of all models.
                    [RU] индекс слота или -1 для объединённых габаритов всех моделей.
     @return [EN] reference to slot bounds, to shared static bounds, or to bounds_zero.
                  [RU] ссылка на габариты слота, на общий статический bounds или на bounds_zero.
[RU] GetBounds: при корректном id слота возвращает локальные габариты его клип-модели. При id == -1 строит объединение мировых габаритов (GetAbsBounds) всех клип-моделей, затем вычитает origin первой не-NULL клип-модели из min и max, переводя объединение в локальное пространство относительно этой модели. В остальных случаях возвращает bounds_zero. Результат для id == -1 хранится в общем статическом локальном объекте и перезаписывается следующими вызовами.
====================
*/
const idBounds &idPhysics_StaticMulti::GetBounds( int id ) const {
	// [EN] i: loop counter used for the id == -1 union.
	//      bounds: shared static local storing the combined local-space bounds for id == -1 (overwritten on each call).
	// [RU] i: счётчик цикла для объединения при id == -1.
	//      bounds: общий статический локальный объект для объединённых локальных габаритов при id == -1 (перезаписывается при каждом вызове).
	int i;
	static idBounds bounds;

	// [EN] Single slot requested: return its clip model's local bounds. If the slot is NULL, fall through to bounds_zero.
	// [RU] Запрошен один слот: возвращаем локальные габариты его клип-модели. Если слот NULL, управление доходит до bounds_zero.
	if ( id >= 0 && id < clipModels.Num() ) {
		if ( clipModels[id] ) {
			return clipModels[id]->GetBounds();
		}
	}
	// [EN] id == -1: combine all models, then shift the world-space union so it is relative to the first non-NULL model's origin.
	// [RU] id == -1: объединяем все модели, затем сдвигаем мировое объединение так, чтобы оно было относительно origin первой не-NULL модели.
	if ( id == -1 ) {
		bounds.Clear();
		for ( i = 0; i < clipModels.Num(); i++ ) {
			if ( clipModels[i] ) {
				bounds.AddBounds( clipModels[i]->GetAbsBounds() );
			}
		}
		// [EN] Only the first non-NULL model's origin is subtracted (break after it); bounds[0] is min and bounds[1] is max. Original behavior, even if later models have a different origin.
		// [RU] Вычитается origin только первой не-NULL модели (после неё break); bounds[0] — минимум, bounds[1] — максимум. Так в оригинале, даже если у следующих моделей другой origin.
		for ( i = 0; i < clipModels.Num(); i++ ) {
			if ( clipModels[i] ) {
				bounds[0] -= clipModels[i]->GetOrigin();
				bounds[1] -= clipModels[i]->GetOrigin();
				break;
			}
		}
		return bounds;
	}
	return bounds_zero;
}

/*
================
idPhysics_StaticMulti::GetAbsBounds
================
*/
/*
====================
[EN] GetAbsBounds: with a valid slot id returns that clip model's world-space bounds. With id == -1 returns the union of all non-NULL clip models' world-space bounds. Any other case returns bounds_zero. The id == -1 result is stored in a shared static local overwritten by later calls.
     @param id [EN] slot index, or -1 for combined absolute bounds.
                    [RU] индекс слота или -1 для объединённых абсолютных габаритов.
     @return [EN] reference to slot absolute bounds, to shared static absBounds, or to bounds_zero.
                  [RU] ссылка на абсолютные габариты слота, на общий статический absBounds или на bounds_zero.
[RU] GetAbsBounds: при корректном id слота возвращает мировые габариты его клип-модели. При id == -1 возвращает объединение мировых габаритов всех не-NULL клип-моделей. В остальных случаях возвращает bounds_zero. Результат для id == -1 хранится в общем статическом локальном объекте и перезаписывается следующими вызовами.
====================
*/
const idBounds &idPhysics_StaticMulti::GetAbsBounds( int id ) const {
	// [EN] i: loop counter used for the id == -1 union.
	//      absBounds: shared static local storing the combined world-space bounds for id == -1 (overwritten on each call).
	// [RU] i: счётчик цикла для объединения при id == -1.
	//      absBounds: общий статический локальный объект для объединённых мировых габаритов при id == -1 (перезаписывается при каждом вызове).
	int i;
	static idBounds absBounds;

	if ( id >= 0 && id < clipModels.Num() ) {
		if ( clipModels[id] ) {
			return clipModels[id]->GetAbsBounds();
		}
	}
	if ( id == -1 ) {
		absBounds.Clear();
		for ( i = 0; i < clipModels.Num(); i++ ) {
			if ( clipModels[i] ) {
				absBounds.AddBounds( clipModels[i]->GetAbsBounds() );
			}
		}
		return absBounds;
	}
	return bounds_zero;
}

/*
================
idPhysics_StaticMulti::Evaluate
================
*/
/*
====================
[EN] Evaluate: per-frame physics update. Without a master it returns false immediately. With a master it recomputes every slot's world pose from the master pose and the stored master-local pose, relinks every non-NULL clip model with its slot index as id, and returns true unconditionally (original FIXME: should check whether the master actually moved).
     @param timeStepMSec [EN] physics step duration in milliseconds; unused.
                              [RU] длительность физического шага в миллисекундах; не используется.
     @param endTimeMSec [EN] current game time in milliseconds; unused.
                             [RU] текущее игровое время в миллисекундах; не используется.
     @return [EN] true whenever hasMaster is set (always), false when no master is bound.
                  [RU] true при установленном hasMaster (всегда), false если мастер не привязан.
[RU] Evaluate: обновление физики за кадр. Без мастера сразу возвращает false. С мастером пересчитывает мировое положение каждого слота из положения мастера и сохранённого локального положения, перепривязывает каждую не-NULL клип-модель с индексом слота в качестве id и безусловно возвращает true (исходный FIXME: нужно проверять, двигался ли мастер на самом деле).
====================
*/
bool idPhysics_StaticMulti::Evaluate( int timeStepMSec, int endTimeMSec ) {
	// [EN] i: slot index while walking all pose entries.
	//      masterOrigin, masterAxis: current world pose of the master entity, read once before the loop.
	// [RU] i: индекс слота при обходе всех записей положения.
	//      masterOrigin, masterAxis: текущее мировое положение сущности-мастера, читается один раз до цикла.
	int i;
	idVec3 masterOrigin;
	idMat3 masterAxis;

	// [EN] Without a master nothing can move; with one, every slot is recomputed and relinked.
	// [RU] Без мастера двигаться нечему; с мастером пересчитываются и перепривязываются все слоты.
	if ( hasMaster ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		for ( i = 0; i < clipModels.Num(); i++ ) {
			current[i].origin = masterOrigin + current[i].localOrigin * masterAxis;
			if ( isOrientated ) {
				current[i].axis = current[i].localAxis * masterAxis;
			} else {
				current[i].axis = current[i].localAxis;
			}
			// [EN] Each clip model is linked with its slot index i as clip model id, so traces can tell the parts of this object apart.
			// [RU] Каждая клип-модель привязывается с индексом слота i в качестве id клип-модели, чтобы трассировки различали части объекта.
			if ( clipModels[i] ) {
				clipModels[i]->Link( gameLocal.clip, self, i, current[i].origin, current[i].axis );
			}
		}

		// FIXME: return false if master did not move
		// [RU] FIXME оригинала: метод всегда возвращает true, даже если мастер не двигался.
		return true;
	}
	return false;
}

/*
================
idPhysics_StaticMulti::UpdateTime
================
*/
/*
====================
[EN] UpdateTime: intentional no-op; static physics keeps no time.
     @param endTimeMSec [EN] game time in milliseconds; ignored.
                             [RU] игровое время в миллисекундах; игнорируется.
[RU] UpdateTime: намеренная заглушка; статическая физика не хранит время.
====================
*/
void idPhysics_StaticMulti::UpdateTime( int endTimeMSec ) {
}

/*
================
idPhysics_StaticMulti::GetTime
================
*/
/*
====================
[EN] GetTime: always returns 0.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetTime: всегда возвращает 0.
====================
*/
int idPhysics_StaticMulti::GetTime( void ) const {
	return 0;
}

/*
================
idPhysics_StaticMulti::GetImpactInfo
================
*/
/*
====================
[EN] GetImpactInfo: zeroes *info, describing an immovable body (inverse mass 0, zero velocity at impact).
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @param point [EN] impact point in world space; ignored.
                       [RU] точка удара в мировом пространстве; игнорируется.
     @param info [EN] output impact information, filled with zeros.
                      [RU] выходная информация об ударе, заполняется нулями.
[RU] GetImpactInfo: обнуляет *info, описывая неподвижное тело (обратная масса 0, нулевая скорость в точке удара).
====================
*/
void idPhysics_StaticMulti::GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const {
	// [EN] Zeroed invMass and invInertiaTensor tell collision resolution that this body cannot be moved.
	// [RU] Обнулённые invMass и invInertiaTensor сообщают решателю столкновений, что это тело нельзя сдвинуть.
	memset( info, 0, sizeof( *info ) );
}

/*
================
idPhysics_StaticMulti::ApplyImpulse
================
*/
/*
====================
[EN] ApplyImpulse: intentional no-op; impulses do not move a static object.
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @param point [EN] application point; ignored.
                       [RU] точка приложения; игнорируется.
     @param impulse [EN] impulse vector; ignored.
                         [RU] вектор импульса; игнорируется.
[RU] ApplyImpulse: намеренная заглушка; импульсы не двигают статический объект.
====================
*/
void idPhysics_StaticMulti::ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse ) {
}

/*
================
idPhysics_StaticMulti::AddForce
================
*/
/*
====================
[EN] AddForce: intentional no-op; forces do not move a static object.
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @param point [EN] application point; ignored.
                       [RU] точка приложения; игнорируется.
     @param force [EN] force vector; ignored.
                       [RU] вектор силы; игнорируется.
[RU] AddForce: намеренная заглушка; силы не двигают статический объект.
====================
*/
void idPhysics_StaticMulti::AddForce( const int id, const idVec3 &point, const idVec3 &force ) {
}

/*
================
idPhysics_StaticMulti::Activate
================
*/
/*
====================
[EN] Activate: intentional no-op; a static object never sleeps.
[RU] Activate: намеренная заглушка; статический объект никогда не спит.
====================
*/
void idPhysics_StaticMulti::Activate( void ) {
}

/*
================
idPhysics_StaticMulti::PutToRest
================
*/
/*
====================
[EN] PutToRest: intentional no-op; the object is always at rest.
[RU] PutToRest: намеренная заглушка; объект всегда находится в покое.
====================
*/
void idPhysics_StaticMulti::PutToRest( void ) {
}

/*
================
idPhysics_StaticMulti::IsAtRest
================
*/
/*
====================
[EN] IsAtRest: always returns true.
     @return [EN] always true.
                  [RU] всегда true.
[RU] IsAtRest: всегда возвращает true.
====================
*/
bool idPhysics_StaticMulti::IsAtRest( void ) const {
	return true;
}

/*
================
idPhysics_StaticMulti::GetRestStartTime
================
*/
/*
====================
[EN] GetRestStartTime: always returns 0.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetRestStartTime: всегда возвращает 0.
====================
*/
int idPhysics_StaticMulti::GetRestStartTime( void ) const {
	return 0;
}

/*
================
idPhysics_StaticMulti::IsPushable
================
*/
/*
====================
[EN] IsPushable: always returns false.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsPushable: всегда возвращает false.
====================
*/
bool idPhysics_StaticMulti::IsPushable( void ) const {
	return false;
}

/*
================
idPhysics_StaticMulti::SaveState
================
*/
/*
====================
[EN] SaveState: intentional no-op; the pose is saved by Save() and never changes by simulation.
[RU] SaveState: намеренная заглушка; положение сохраняется через Save() и не меняется симуляцией.
====================
*/
void idPhysics_StaticMulti::SaveState( void ) {
}

/*
================
idPhysics_StaticMulti::RestoreState
================
*/
/*
====================
[EN] RestoreState: intentional no-op; there is no transient simulation state.
[RU] RestoreState: намеренная заглушка; временного состояния симуляции нет.
====================
*/
void idPhysics_StaticMulti::RestoreState( void ) {
}

/*
================
idPhysics_StaticMulti::SetOrigin
================
*/
/*
====================
[EN] SetOrigin: moves one slot (id >= 0) to newOrigin (master-local when a master is bound, otherwise world) and relinks its clip model. With id == -1 it shifts ALL slots using Translate() so that slot 0 lands on newOrigin; with a master the target world point is computed as masterOrigin + masterAxis * newOrigin (original matrix-vector order). Other ids are ignored.
     @param newOrigin [EN] new origin (world units): world space if id >= 0 and no master; otherwise target for slot 0 / master-local value.
                           [RU] новый origin (мировые юниты): мировое пространство при id >= 0 без мастера; иначе цель для слота 0 или локальное у мастера значение.
     @param id [EN] slot index, or -1 to move all clip models so slot 0 reaches newOrigin.
                    [RU] индекс слота или -1, чтобы сдвинуть все клип-модели так, чтобы слот 0 попал в newOrigin.
[RU] SetOrigin: перемещает один слот (id >= 0) в newOrigin (локально у мастера, если мастер есть, иначе в мир) и перепривязывает его клип-модель. При id == -1 сдвигает ВСЕ слоты через Translate(), чтобы слот 0 попал в newOrigin; с мастером целевая мировая точка вычисляется как masterOrigin + masterAxis * newOrigin (исходный порядок матрица-вектор). Другие id игнорируются.
====================
*/
void idPhysics_StaticMulti::SetOrigin( const idVec3 &newOrigin, int id ) {
	// [EN] masterOrigin, masterAxis: temporary master world pose, filled by GetMasterPosition() only when hasMaster is true.
	// [RU] masterOrigin, masterAxis: временное мировое положение мастера, заполняется через GetMasterPosition() только при hasMaster.
	idVec3 masterOrigin;
	idMat3 masterAxis;

	// [EN] Two modes: a valid slot id (>= 0) moves just that slot; id == -1 moves ALL slots relative to slot 0. Any other id does nothing.
	// [RU] Два режима: корректный id слота (>= 0) двигает только этот слот; id == -1 двигает ВСЕ слоты относительно слота 0. Любой другой id ничего не делает.
	if ( id >= 0 && id < clipModels.Num() ) {
		// [EN] Remember the requested value as the master-local origin first, then derive the world origin below.
		// [RU] Сначала запоминаем запрошенное значение как локальный origin у мастера, затем выводим мировой origin ниже.
		current[id].localOrigin = newOrigin;
		// [EN] With a master, newOrigin is in master-local space: world origin = masterOrigin + newOrigin * masterAxis (row-vector style); otherwise it is already the world origin.
		// [RU] С мастером newOrigin задан в локальном пространстве мастера: мировой origin = masterOrigin + newOrigin * masterAxis (стиль «вектор-строка»); иначе это уже мировой origin.
		if ( hasMaster ) {
			self->GetMasterPosition( masterOrigin, masterAxis );
			current[id].origin = masterOrigin + newOrigin * masterAxis;
		} else {
			current[id].origin = newOrigin;
		}
		if ( clipModels[id] ) {
			clipModels[id]->Link( gameLocal.clip, self, id, current[id].origin, current[id].axis );
		}
	} else if ( id == -1 ) {
		// [EN] id == -1: compute the world-space offset from slot 0's current origin to newOrigin and pass it to Translate(), which shifts every slot by the same vector.
		// [RU] id == -1: вычисляем мировое смещение от текущего origin слота 0 до newOrigin и передаём в Translate(), который сдвигает все слоты на один вектор.
		if ( hasMaster ) {
			self->GetMasterPosition( masterOrigin, masterAxis );
			// [EN] Note: this line writes masterAxis * newOrigin (matrix times vector) while elsewhere the code writes newOrigin * masterAxis; in idlib operator*(idVec3, idMat3) just calls idMat3 * idVec3, so both forms are equivalent.
			// [RU] Примечание: здесь написано masterAxis * newOrigin (матрица на вектор), а в других местах — newOrigin * masterAxis; в idlib operator*(idVec3, idMat3) просто вызывает idMat3 * idVec3, поэтому обе формы эквивалентны.
			Translate( masterOrigin + masterAxis * newOrigin - current[0].origin );
		} else {
			Translate( newOrigin - current[0].origin );
		}
	}
}

/*
================
idPhysics_StaticMulti::SetAxis
================
*/
/*
====================
[EN] SetAxis: reorients one slot (id >= 0) to newAxis (multiplied by masterAxis only when hasMaster && isOrientated) and relinks its clip model. With id == -1 it computes the delta rotation that turns slot 0's current axis into the target axis, uses slot 0's origin as the pivot and calls Rotate() so ALL slots rotate together around slot 0. Other ids are ignored.
     @param newAxis [EN] new orientation matrix (3x3); target for slot id, or target for slot 0 when id == -1.
                         [RU] новая матрица ориентации (3x3); цель для слота id или цель для слота 0 при id == -1.
     @param id [EN] slot index, or -1 to rotate all slots around slot 0.
                    [RU] индекс слота или -1, чтобы повернуть все слоты вокруг слота 0.
[RU] SetAxis: задаёт ориентацию одному слоту (id >= 0) равной newAxis (умножается на masterAxis только при hasMaster && isOrientated) и перепривязывает его клип-модель. При id == -1 вычисляет дельта-поворот, переводящий текущую ось слота 0 в целевую, берёт origin слота 0 как центр и вызывает Rotate(), чтобы ВСЕ слоты повернулись вокруг слота 0. Другие id игнорируются.
====================
*/
void idPhysics_StaticMulti::SetAxis( const idMat3 &newAxis, int id ) {
	// [EN] masterOrigin, masterAxis: temporary master world pose used when the object is bound to a master.
	// [RU] masterOrigin, masterAxis: временное мировое положение мастера, используется при привязке к мастеру.
	idVec3 masterOrigin;
	idMat3 masterAxis;

	// [EN] Valid slot id: change only that slot. id == -1: rotate every slot by the delta needed for slot 0 to reach the requested world orientation.
	// [RU] Корректный id слота: меняем только этот слот. id == -1: поворачиваем все слоты на дельту, нужную слоту 0 для получения запрошенной мировой ориентации.
	if ( id >= 0 && id < clipModels.Num() ) {
		current[id].localAxis = newAxis;
		// [EN] Master orientation is inherited only when both flags are set; otherwise newAxis is used directly as the world axis.
		// [RU] Ориентация мастера наследуется только при обоих флагах; иначе newAxis сразу используется как мировая ось.
		if ( hasMaster && isOrientated ) {
			self->GetMasterPosition( masterOrigin, masterAxis );
			current[id].axis = newAxis * masterAxis;
		} else {
			current[id].axis = newAxis;
		}
		if ( clipModels[id] ) {
			clipModels[id]->Link( gameLocal.clip, self, id, current[id].origin, current[id].axis );
		}
	} else if ( id == -1 ) {
		// [EN] id == -1: build a delta rotation matrix from slot 0's current axis to the target axis, convert it to idRotation and pivot it at slot 0's origin.
		// [RU] id == -1: строим матрицу дельта-поворота от текущей оси слота 0 к целевой оси, переводим в idRotation и ставим центр в origin слота 0.
		// [EN] axis: delta rotation matrix (current[0].axis transposed * target axis).
		//      rotation: the same delta as an angle/axis rotation whose origin is moved to slot 0's origin.
		// [RU] axis: матрица дельта-поворота (транспонированная current[0].axis * целевая ось).
		//      rotation: та же дельта в виде поворота ось/угол, origin которого перенесён в origin слота 0.
		idMat3 axis;
		idRotation rotation;

		if ( hasMaster ) {
			self->GetMasterPosition( masterOrigin, masterAxis );
			// [EN] With a master the target world axis is newAxis * masterAxis; multiplying by current[0].axis.Transpose() gives the rotation that takes the old axis to the new one.
			// [RU] С мастером целевая мировая ось — newAxis * masterAxis; умножение на current[0].axis.Transpose() даёт поворот, переводящий старую ось в новую.
			axis = current[0].axis.Transpose() * ( newAxis * masterAxis );
		} else {
			axis = current[0].axis.Transpose() * newAxis;
		}
		// [EN] ToRotation() extracts axis and angle from the rotation matrix; SetOrigin moves the pivot point to slot 0's origin before rotating all slots.
		// [RU] ToRotation() извлекает ось и угол из матрицы поворота; SetOrigin переносит центр в origin слота 0 перед вращением всех слотов.
		rotation = axis.ToRotation();
		rotation.SetOrigin( current[0].origin );

		Rotate( rotation );
	}
}

/*
================
idPhysics_StaticMulti::Translate
================
*/
/*
====================
[EN] Translate: shifts one slot (id >= 0) or every slot (id == -1) by translation (world units), adding it to both localOrigin and origin of each affected slot and relinking each non-NULL clip model. As in idPhysics_Static, the vector is added to localOrigin even when a master is bound (original behavior). Other ids are ignored.
     @param translation [EN] offset to add (world units).
                             [RU] прибавляемое смещение (мировые юниты).
     @param id [EN] slot index, or -1 for all slots.
                    [RU] индекс слота или -1 для всех слотов.
[RU] Translate: сдвигает один слот (id >= 0) или все слоты (id == -1) на translation (мировые юниты), прибавляя его к localOrigin и origin каждого затронутого слота и перепривязывая каждую не-NULL клип-модель. Как и в idPhysics_Static, вектор прибавляется к localOrigin даже при наличии мастера (так в оригинале). Другие id игнорируются.
====================
*/
void idPhysics_StaticMulti::Translate( const idVec3 &translation, int id ) {
	// [EN] i: slot index used by the id == -1 loop that moves every clip model.
	// [RU] i: индекс слота для цикла при id == -1, сдвигающего все клип-модели.
	int i;

	// [EN] Single slot: shift both its master-local and world origins and relink its clip model (if any).
	// [RU] Один слот: сдвигаем его локальный и мировой origin и перепривязываем его клип-модель (если есть).
	if ( id >= 0 && id < clipModels.Num() ) {
		current[id].localOrigin += translation;
		current[id].origin += translation;

		if ( clipModels[id] ) {
			clipModels[id]->Link( gameLocal.clip, self, id, current[id].origin, current[id].axis );
		}
	} else if ( id == -1 ) {
		// [EN] id == -1: do the same for every slot in the lists.
		// [RU] id == -1: то же самое для каждого слота в списках.
		for ( i = 0; i < clipModels.Num(); i++ ) {
			current[i].localOrigin += translation;
			current[i].origin += translation;

			if ( clipModels[i] ) {
				clipModels[i]->Link( gameLocal.clip, self, i, current[i].origin, current[i].axis );
			}
		}
	}
}

/*
================
idPhysics_StaticMulti::Rotate
================
*/
/*
====================
[EN] Rotate: rotates one slot (id >= 0) or every slot (id == -1) around rotation's origin. Each world origin is transformed by the rotation and each world axis is multiplied by rotation.ToMat3(); then the master-local pose is recomputed (master bound) or copied from the world pose (no master), and each non-NULL clip model is relinked. Other ids are ignored.
     @param rotation [EN] rotation to apply (origin = pivot, axis = direction, angle).
                          [RU] применяемый поворот (origin — центр, axis — направление, angle — угол).
     @param id [EN] slot index, or -1 for all slots.
                    [RU] индекс слота или -1 для всех слотов.
[RU] Rotate: поворачивает один слот (id >= 0) или все слоты (id == -1) вокруг origin из rotation. Мировой origin каждого слота преобразуется поворотом, мировая ось умножается на rotation.ToMat3(); затем локальное положение у мастера пересчитывается (мастер есть) или копируется из мирового (мастера нет), и каждая не-NULL клип-модель перепривязывается. Другие id игнорируются.
====================
*/
void idPhysics_StaticMulti::Rotate( const idRotation &rotation, int id ) {
	// [EN] i: slot index for the id == -1 loop.
	//      masterOrigin, masterAxis: temporary master world pose used when hasMaster is true.
	// [RU] i: индекс слота для цикла при id == -1.
	//      masterOrigin, masterAxis: временное мировое положение мастера, используется при hasMaster.
	int i;
	idVec3 masterOrigin;
	idMat3 masterAxis;

	if ( id >= 0 && id < clipModels.Num() ) {
		// [EN] World pose of the single slot is rotated: point rotated around rotation's origin, axis multiplied by the rotation matrix.
		// [RU] Мировое положение единственного слота поворачивается: точка — вокруг origin из rotation, ось — умножением на матрицу поворота.
		current[id].origin *= rotation;
		current[id].axis *= rotation.ToMat3();

		// [EN] Master bound: recompute master-local pose from the rotated world pose (localAxis rotated too, localOrigin converted with transposed master axis).
		// [RU] Есть мастер: пересчитываем локальное положение из повёрнутого мирового (localAxis тоже поворачивается, localOrigin переводится транспонированной осью мастера).
		if ( hasMaster ) {
			self->GetMasterPosition( masterOrigin, masterAxis );
			current[id].localAxis *= rotation.ToMat3();
			current[id].localOrigin = ( current[id].origin - masterOrigin ) * masterAxis.Transpose();
		} else {
			// [EN] No master: local pose is just a copy of the world pose.
			// [RU] Мастера нет: локальное положение — просто копия мирового.
			current[id].localAxis = current[id].axis;
			current[id].localOrigin = current[id].origin;
		}

		if ( clipModels[id] ) {
			clipModels[id]->Link( gameLocal.clip, self, id, current[id].origin, current[id].axis );
		}
	} else if ( id == -1 ) {
		// [EN] id == -1: repeat the same rotation for every slot. Note: when a master is bound, GetMasterPosition() is called again on every loop iteration (redundant but harmless, original behavior).
		// [RU] id == -1: повторяем тот же поворот для каждого слота. Замечание: при наличии мастера GetMasterPosition() вызывается заново на каждой итерации цикла (избыточно, но безвредно, так в оригинале).
		for ( i = 0; i < clipModels.Num(); i++ ) {
			current[i].origin *= rotation;
			current[i].axis *= rotation.ToMat3();

			if ( hasMaster ) {
				self->GetMasterPosition( masterOrigin, masterAxis );
				current[i].localAxis *= rotation.ToMat3();
				current[i].localOrigin = ( current[i].origin - masterOrigin ) * masterAxis.Transpose();
			} else {
				current[i].localAxis = current[i].axis;
				current[i].localOrigin = current[i].origin;
			}

			if ( clipModels[i] ) {
				clipModels[i]->Link( gameLocal.clip, self, i, current[i].origin, current[i].axis );
			}
		}
	}
}

/*
================
idPhysics_StaticMulti::GetOrigin
================
*/
/*
====================
[EN] GetOrigin: returns the world origin of slot id. For an out-of-range id it falls back to slot 0; if the list is empty it returns vec3_origin.
     @param id [EN] slot index; invalid values fall back to slot 0.
                    [RU] индекс слота; некорректные значения дают слот 0.
     @return [EN] const reference to current[id].origin, current[0].origin or vec3_origin.
                  [RU] const-ссылка на current[id].origin, current[0].origin или vec3_origin.
[RU] GetOrigin: возвращает мировой origin слота id. При id вне диапазона возвращает origin слота 0; если список пуст — vec3_origin.
====================
*/
const idVec3 &idPhysics_StaticMulti::GetOrigin( int id ) const {
	if ( id >= 0 && id < clipModels.Num() ) {
		return current[id].origin;
	}
	if ( clipModels.Num() ) {
		return current[0].origin;
	} else {
		return vec3_origin;
	}
}

/*
================
idPhysics_StaticMulti::GetAxis
================
*/
/*
====================
[EN] GetAxis: returns the world axis of slot id. For an out-of-range id it falls back to slot 0; if the list is empty it returns mat3_identity.
     @param id [EN] slot index; invalid values fall back to slot 0.
                    [RU] индекс слота; некорректные значения дают слот 0.
     @return [EN] const reference to current[id].axis, current[0].axis or mat3_identity.
                  [RU] const-ссылка на current[id].axis, current[0].axis или mat3_identity.
[RU] GetAxis: возвращает мировую ось слота id. При id вне диапазона возвращает ось слота 0; если список пуст — mat3_identity.
====================
*/
const idMat3 &idPhysics_StaticMulti::GetAxis( int id ) const {
	if ( id >= 0 && id < clipModels.Num() ) {
		return current[id].axis;
	}
	if ( clipModels.Num() ) {
		return current[0].axis;
	} else {
		return mat3_identity;
	}
}

/*
================
idPhysics_StaticMulti::SetLinearVelocity
================
*/
/*
====================
[EN] SetLinearVelocity: intentional no-op; static objects have no velocity.
     @param newLinearVelocity [EN] ignored.
                                   [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetLinearVelocity: намеренная заглушка; у статических объектов нет скорости.
====================
*/
void idPhysics_StaticMulti::SetLinearVelocity( const idVec3 &newLinearVelocity, int id ) {
}

/*
================
idPhysics_StaticMulti::SetAngularVelocity
================
*/
/*
====================
[EN] SetAngularVelocity: intentional no-op; static objects have no angular velocity.
     @param newAngularVelocity [EN] ignored.
                                    [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetAngularVelocity: намеренная заглушка; у статических объектов нет угловой скорости.
====================
*/
void idPhysics_StaticMulti::SetAngularVelocity( const idVec3 &newAngularVelocity, int id ) {
}

/*
================
idPhysics_StaticMulti::GetLinearVelocity
================
*/
/*
====================
[EN] GetLinearVelocity: always returns vec3_origin.
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetLinearVelocity: всегда возвращает vec3_origin.
====================
*/
const idVec3 &idPhysics_StaticMulti::GetLinearVelocity( int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_StaticMulti::GetAngularVelocity
================
*/
/*
====================
[EN] GetAngularVelocity: always returns vec3_origin.
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetAngularVelocity: всегда возвращает vec3_origin.
====================
*/
const idVec3 &idPhysics_StaticMulti::GetAngularVelocity( int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_StaticMulti::SetGravity
================
*/
/*
====================
[EN] SetGravity: intentional no-op; gravity does not move static objects.
     @param newGravity [EN] ignored.
                            [RU] игнорируется.
[RU] SetGravity: намеренная заглушка; гравитация не двигает статические объекты.
====================
*/
void idPhysics_StaticMulti::SetGravity( const idVec3 &newGravity ) {
}

/*
================
idPhysics_StaticMulti::GetGravity
================
*/
/*
====================
[EN] GetGravity: returns (0, 0, -g_gravity). The vector is computed once in a static local on the first call, so later cvar g_gravity changes are not reflected (original behavior).
     @return [EN] const reference to the cached gravity vector.
                  [RU] const-ссылка на закэшированный вектор гравитации.
[RU] GetGravity: возвращает (0, 0, -g_gravity). Вектор вычисляется один раз в статической локальной переменной при первом вызове, поэтому позднейшие изменения cvar g_gravity не учитываются (так в оригинале).
====================
*/
const idVec3 &idPhysics_StaticMulti::GetGravity( void ) const {
	// [EN] gravity: static local initialized only on the first call (captures the cvar value once).
	// [RU] gravity: локальная статическая переменная, инициализируется только при первом вызове (фиксирует значение cvar один раз).
	static idVec3 gravity( 0, 0, -g_gravity.GetFloat() );
	return gravity;
}

/*
================
idPhysics_StaticMulti::GetGravityNormal
================
*/
/*
====================
[EN] GetGravityNormal: returns the unit gravity direction (0, 0, -1).
     @return [EN] const reference to (0, 0, -1).
                  [RU] const-ссылка на (0, 0, -1).
[RU] GetGravityNormal: возвращает единичное направление гравитации (0, 0, -1).
====================
*/
const idVec3 &idPhysics_StaticMulti::GetGravityNormal( void ) const {
	// [EN] gravity: static local unit vector pointing straight down; created once.
	// [RU] gravity: локальный статический единичный вектор строго вниз; создаётся один раз.
	static idVec3 gravity( 0, 0, -1 );
	return gravity;
}

/*
================
idPhysics_StaticMulti::ClipTranslation
================
*/
/*
====================
[EN] ClipTranslation: NOT IMPLEMENTED for idPhysics_StaticMulti. It zeroes results with memset (fraction 0, all fields zero) and prints a warning via gameLocal.Warning; no collision sweep is performed. Original behavior, kept as-is.
     @param results [EN] output trace, zeroed by memset; no real sweep result.
                         [RU] выходной trace, обнуляется memset; реального результата трассировки нет.
     @param translation [EN] requested movement vector; unused.
                             [RU] запрошенный вектор перемещения; не используется.
     @param model [EN] optional clip model to collide with; unused.
                       [RU] необязательная клип-модель для столкновения; не используется.
[RU] ClipTranslation: НЕ РЕАЛИЗОВАН для idPhysics_StaticMulti. Обнуляет results через memset (fraction 0, все поля нулевые) и печатает предупреждение через gameLocal.Warning; никакая трассировка не выполняется. Так в оригинале, оставлено как есть.
====================
*/
void idPhysics_StaticMulti::ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const {
	// [EN] Zeroing the whole trace_t sets fraction = 0, which normally means 'blocked at start'; callers must not rely on this stub for movement clipping.
	// [RU] Обнуление всего trace_t даёт fraction = 0, что обычно означает «заблокирован в начале»; вызывающие не должны полагаться на эту заглушку для обрезки движения.
	memset( &results, 0, sizeof( trace_t ) );
	// [EN] Logs a warning so a modder notices that something tried to sweep a multi-static physics object (string is original and untouched).
	// [RU] Пишет предупреждение, чтобы моддер заметил попытку трассировки мульти-статического объекта (строка оригинала не изменена).
	gameLocal.Warning( "idPhysics_StaticMulti::ClipTranslation called" );
}

/*
================
idPhysics_StaticMulti::ClipRotation
================
*/
/*
====================
[EN] ClipRotation: NOT IMPLEMENTED for idPhysics_StaticMulti. Zeroes results with memset and logs a gameLocal.Warning; no rotational sweep is performed. Original behavior, kept as-is.
     @param results [EN] output trace, zeroed by memset; no real sweep result.
                         [RU] выходной trace, обнуляется memset; реального результата трассировки нет.
     @param rotation [EN] requested rotation; unused.
                          [RU] запрошенный поворот; не используется.
     @param model [EN] optional clip model to collide with; unused.
                       [RU] необязательная клип-модель для столкновения; не используется.
[RU] ClipRotation: НЕ РЕАЛИЗОВАН для idPhysics_StaticMulti. Обнуляет results через memset и пишет gameLocal.Warning; поворотная трассировка не выполняется. Так в оригинале, оставлено как есть.
====================
*/
void idPhysics_StaticMulti::ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const {
	// [EN] Zeroed trace (fraction 0) plus warning, same stub pattern as ClipTranslation.
	// [RU] Обнулённый trace (fraction 0) и предупреждение — та же заглушка, что и в ClipTranslation.
	memset( &results, 0, sizeof( trace_t ) );
	// [EN] Logs a warning; the warning text is original and untouched.
	// [RU] Пишет предупреждение; текст предупреждения — оригинальный, не изменён.
	gameLocal.Warning( "idPhysics_StaticMulti::ClipRotation called" );
}

/*
================
idPhysics_StaticMulti::ClipContents
================
*/
/*
====================
[EN] ClipContents: tests every non-NULL clip model of this object against model (ContentsModel) or against the world (Contents), OR-ing all overlapped contents flags into the result. Each test uses the clip model's own origin/axis and content mask -1 (report every contents type). Returns 0 when there are no clip models.
     @param model [EN] clip model to test against, or NULL to test the world.
                       [RU] клип-модель для проверки или NULL для проверки мира.
     @return [EN] bitwise OR of overlapped contents flags from all clip models.
                  [RU] побитовое ИЛИ пересечённых флагов содержимого всех клип-моделей.
[RU] ClipContents: проверяет каждую не-NULL клип-модель объекта по model (ContentsModel) или по миру (Contents), объединяя по ИЛИ все пересечённые флаги содержимого. Каждая проверка использует собственные origin/axis клип-модели и маску содержимого -1 (сообщать все типы содержимого). Возвращает 0, если клип-моделей нет.
====================
*/
int idPhysics_StaticMulti::ClipContents( const idClipModel *model ) const {
	// [EN] i: slot index / loop counter.
	//      contents: accumulator starting at 0, OR-ed with each model's overlapped contents.
	// [RU] i: индекс слота / счётчик цикла.
	//      contents: накопитель, начинающийся с 0 и объединяемый по ИЛИ с пересечённым содержимым каждой модели.
	int i, contents;

	// [EN] No clip models -> loop does not run and 0 is returned.
	// [RU] Нет клип-моделей -> цикл не выполняется и возвращается 0.
	contents = 0;
	for ( i = 0; i < clipModels.Num(); i++ ) {
		// [EN] Skip NULL slots; for each real model accumulate the overlap with either the given clip model or the whole world.
		// [RU] Пропускаем NULL-слоты; для каждой реальной модели накапливаем пересечение с заданной клип-моделью или со всем миром.
		if ( clipModels[i] ) {
			if ( model ) {
				contents |= gameLocal.clip.ContentsModel( clipModels[i]->GetOrigin(), clipModels[i], clipModels[i]->GetAxis(), -1,
											model->Handle(), model->GetOrigin(), model->GetAxis() );
			} else {
				contents |= gameLocal.clip.Contents( clipModels[i]->GetOrigin(), clipModels[i], clipModels[i]->GetAxis(), -1, NULL );
			}
		}
	}
	return contents;
}

/*
================
idPhysics_StaticMulti::DisableClip
================
*/
/*
====================
[EN] DisableClip: disables every non-NULL clip model (they stay linked but are ignored by collision queries).
[RU] DisableClip: отключает каждую не-NULL клип-модель (они остаются привязанными, но игнорируются запросами столкновений).
====================
*/
void idPhysics_StaticMulti::DisableClip( void ) {
	// [EN] i: slot index while walking all clip models.
	// [RU] i: индекс слота при обходе всех клип-моделей.
	int i;

	for ( i = 0; i < clipModels.Num(); i++ ) {
        if ( clipModels[i] ) {
			clipModels[i]->Disable();
		}
	}
}

/*
================
idPhysics_StaticMulti::EnableClip
================
*/
/*
====================
[EN] EnableClip: re-enables every non-NULL clip model for collision queries.
[RU] EnableClip: снова включает каждую не-NULL клип-модель для запросов столкновений.
====================
*/
void idPhysics_StaticMulti::EnableClip( void ) {
	// [EN] i: slot index while walking all clip models.
	// [RU] i: индекс слота при обходе всех клип-моделей.
	int i;

	for ( i = 0; i < clipModels.Num(); i++ ) {
		if ( clipModels[i] ) {
			clipModels[i]->Enable();
		}
	}
}

/*
================
idPhysics_StaticMulti::UnlinkClip
================
*/
/*
====================
[EN] UnlinkClip: unlinks every non-NULL clip model from the clip sector tree.
[RU] UnlinkClip: отвязывает каждую не-NULL клип-модель от дерева секторов.
====================
*/
void idPhysics_StaticMulti::UnlinkClip( void ) {
	// [EN] i: slot index while walking all clip models.
	// [RU] i: индекс слота при обходе всех клип-моделей.
	int i;

	for ( i = 0; i < clipModels.Num(); i++ ) {
        if ( clipModels[i] ) {
			clipModels[i]->Unlink();
		}
	}
}

/*
================
idPhysics_StaticMulti::LinkClip
================
*/
/*
====================
[EN] LinkClip: links every non-NULL clip model into the world at its stored pose, using the slot index i as clip model id.
[RU] LinkClip: привязывает каждую не-NULL клип-модель к миру в её сохранённом положении, используя индекс слота i как id клип-модели.
====================
*/
void idPhysics_StaticMulti::LinkClip( void ) {
	// [EN] i: slot index while walking all clip models.
	// [RU] i: индекс слота при обходе всех клип-моделей.
	int i;

	for ( i = 0; i < clipModels.Num(); i++ ) {
		if ( clipModels[i] ) {
			// [EN] Each clip model is linked with its own slot index so the world can distinguish the parts of this object.
			// [RU] Каждая клип-модель привязывается со своим индексом слота, чтобы мир различал части объекта.
			clipModels[i]->Link( gameLocal.clip, self, i, current[i].origin, current[i].axis );
		}
	}
}

/*
================
idPhysics_StaticMulti::EvaluateContacts
================
*/
/*
====================
[EN] EvaluateContacts: intentional stub returning false; static physics generates no contacts.
     @return [EN] always false.
                  [RU] всегда false.
[RU] EvaluateContacts: намеренная заглушка, возвращает false; статическая физика не создаёт контактов.
====================
*/
bool idPhysics_StaticMulti::EvaluateContacts( void ) {
	return false;
}

/*
================
idPhysics_StaticMulti::GetNumContacts
================
*/
/*
====================
[EN] GetNumContacts: always returns 0 because no contacts are tracked.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetNumContacts: всегда возвращает 0, так как контакты не отслеживаются.
====================
*/
int idPhysics_StaticMulti::GetNumContacts( void ) const {
	return 0;
}

/*
================
idPhysics_StaticMulti::GetContact
================
*/
/*
====================
[EN] GetContact: returns a shared zero-initialised contactInfo_t; num is ignored because the static object stores no contacts.
     @param num [EN] contact index; ignored.
                     [RU] индекс контакта; игнорируется.
     @return [EN] const reference to a static zeroed contactInfo_t.
                  [RU] const-ссылка на статическую обнулённую contactInfo_t.
[RU] GetContact: возвращает общую обнулённую contactInfo_t; num игнорируется, так как статический объект не хранит контакты.
====================
*/
const contactInfo_t &idPhysics_StaticMulti::GetContact( int num ) const {
	// [EN] info: shared static contact record, zeroed on every call.
	// [RU] info: общая статическая запись контакта, обнуляется при каждом вызове.
	static contactInfo_t info;
	memset( &info, 0, sizeof( info ) );
	return info;
}

/*
================
idPhysics_StaticMulti::ClearContacts
================
*/
/*
====================
[EN] ClearContacts: intentional no-op; there are no contacts to clear.
[RU] ClearContacts: намеренная заглушка; контактов для очистки нет.
====================
*/
void idPhysics_StaticMulti::ClearContacts( void ) {
}

/*
================
idPhysics_StaticMulti::AddContactEntity
================
*/
/*
====================
[EN] AddContactEntity: intentional no-op; no contact entity list is kept.
     @param e [EN] entity to subtract from contacts; ignored.
                   [RU] сущность, исключаемая из контактов; игнорируется.
[RU] AddContactEntity: намеренная заглушка; список контактирующих сущностей не ведётся.
====================
*/
void idPhysics_StaticMulti::AddContactEntity( idEntity *e ) {
}

/*
================
idPhysics_StaticMulti::RemoveContactEntity
================
*/
/*
====================
[EN] RemoveContactEntity: intentional no-op; no contact entity list is kept.
     @param e [EN] entity to re-include in contacts; ignored.
                   [RU] сущность, возвращаемая в контакты; игнорируется.
[RU] RemoveContactEntity: намеренная заглушка; список контактирующих сущностей не ведётся.
====================
*/
void idPhysics_StaticMulti::RemoveContactEntity( idEntity *e ) {
}

/*
================
idPhysics_StaticMulti::HasGroundContacts
================
*/
/*
====================
[EN] HasGroundContacts: always false; a static object never has ground contacts.
     @return [EN] always false.
                  [RU] всегда false.
[RU] HasGroundContacts: всегда false; у статического объекта никогда нет контактов с землёй.
====================
*/
bool idPhysics_StaticMulti::HasGroundContacts( void ) const {
	return false;
}

/*
================
idPhysics_StaticMulti::IsGroundEntity
================
*/
/*
====================
[EN] IsGroundEntity: always false.
     @param entityNum [EN] entity index to test; ignored.
                           [RU] индекс сущности для проверки; игнорируется.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsGroundEntity: всегда false.
====================
*/
bool idPhysics_StaticMulti::IsGroundEntity( int entityNum ) const {
	return false;
}

/*
================
idPhysics_StaticMulti::IsGroundClipModel
================
*/
/*
====================
[EN] IsGroundClipModel: always false.
     @param entityNum [EN] entity index to test; ignored.
                           [RU] индекс сущности для проверки; игнорируется.
     @param id [EN] clip model index to test; ignored.
                    [RU] индекс клип-модели для проверки; игнорируется.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsGroundClipModel: всегда false.
====================
*/
bool idPhysics_StaticMulti::IsGroundClipModel( int entityNum, int id ) const {
	return false;
}

/*
================
idPhysics_StaticMulti::SetPushed
================
*/
/*
====================
[EN] SetPushed: intentional no-op; a static object cannot be pushed.
     @param deltaTime [EN] time span in milliseconds; ignored.
                           [RU] интервал времени в миллисекундах; игнорируется.
[RU] SetPushed: намеренная заглушка; статический объект нельзя толкнуть.
====================
*/
void idPhysics_StaticMulti::SetPushed( int deltaTime ) {
}

/*
================
idPhysics_StaticMulti::GetPushedLinearVelocity
================
*/
/*
====================
[EN] GetPushedLinearVelocity: always returns vec3_origin because the object is never pushed.
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetPushedLinearVelocity: всегда возвращает vec3_origin, потому что объект никогда не толкают.
====================
*/
const idVec3 &idPhysics_StaticMulti::GetPushedLinearVelocity( const int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_StaticMulti::GetPushedAngularVelocity
================
*/
/*
====================
[EN] GetPushedAngularVelocity: always returns vec3_origin.
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetPushedAngularVelocity: всегда возвращает vec3_origin.
====================
*/
const idVec3 &idPhysics_StaticMulti::GetPushedAngularVelocity( const int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_StaticMulti::SetMaster
================
*/
/*
====================
[EN] SetMaster: binds this object to a master entity or unbinds it. On the first bind (hasMaster false and master non-NULL) every slot's world pose is converted to master-local space: localOrigin = (origin - masterOrigin) * masterAxis^T, and localAxis = axis * masterAxis^T only when orientated is true (otherwise localAxis = axis). Then hasMaster/isOrientated are set. Passing NULL only clears hasMaster; calling with a master while already bound does nothing (original behavior).
     @param master [EN] master entity to follow, or NULL to unbind.
                        [RU] сущность-мастер, за которой следовать, или NULL для отвязки.
     @param orientated [EN] true = also inherit the master's rotation; false = keep each slot's world orientation as its local axis.
                            [RU] true — также наследовать поворот мастера; false — сохранять мировую ориентацию каждого слота как локальную ось.
[RU] SetMaster: привязывает объект к сущности-мастеру или отвязывает его. При первой привязке (hasMaster == false и master != NULL) мировое положение каждого слота переводится в локальное пространство мастера: localOrigin = (origin - masterOrigin) * masterAxis^T, а localAxis = axis * masterAxis^T только при orientated == true (иначе localAxis = axis). Затем выставляются hasMaster/isOrientated. Передача NULL только сбрасывает hasMaster; вызов с мастером при уже установленной привязке ничего не делает (так в оригинале).
====================
*/
void idPhysics_StaticMulti::SetMaster( idEntity *master, const bool orientated ) {
	// [EN] i: slot index for converting every pose entry.
	//      masterOrigin, masterAxis: temporary master world pose used for the world -> master-local conversion.
	// [RU] i: индекс слота для перевода каждой записи положения.
	//      masterOrigin, masterAxis: временное мировое положение мастера для перевода мир -> локальное у мастера.
	int i;
	idVec3 masterOrigin;
	idMat3 masterAxis;

	// [EN] Binding branch: only the very first bind while hasMaster is false performs the conversion; unbinding is handled in the else branch.
	// [RU] Ветка привязки: только первая привязка при hasMaster == false выполняет перевод; отвязка обрабатывается в ветке else.
	if ( master ) {
		if ( !hasMaster ) {
			// transform from world space to master space
			// [EN] Convert every slot's pose from world coordinates into the master's local coordinate system (see the formulas below).
			// [RU] Переводим положение каждого слота из мировых координат в локальную систему координат мастера (см. формулы ниже).
			self->GetMasterPosition( masterOrigin, masterAxis );
			// [EN] Convert each slot: subtract the master's origin and rotate by the transposed master axis (inverse rotation) to get master-local coordinates.
			// [RU] Переводим каждый слот: вычитаем origin мастера и поворачиваем транспонированной осью мастера (обратный поворот), получая локальные координаты мастера.
			for ( i = 0; i < clipModels.Num(); i++ ) {
                current[i].localOrigin = ( current[i].origin - masterOrigin ) * masterAxis.Transpose();
				// [EN] orientated=true: the slot's local axis becomes its world axis multiplied by the inverse master rotation; orientated=false: the world axis is kept as the local axis.
				// [RU] orientated=true: локальная ось слота становится мировой осью, умноженной на обратный поворот мастера; orientated=false: мировая ось сохраняется как локальная.
				if ( orientated ) {
					current[i].localAxis = current[i].axis * masterAxis.Transpose();
				} else {
					current[i].localAxis = current[i].axis;
				}
			}
			// [EN] Only after every slot has been converted are the binding flags set.
			// [RU] Флаги привязки выставляются только после перевода всех слотов.
			hasMaster = true;
			isOrientated = orientated;
		}
	} else {
		// [EN] Unbinding (master == NULL): only the hasMaster flag is cleared. The world poses stay as they were; local poses are not copied back to world (original behavior).
		// [RU] Отвязка (master == NULL): сбрасывается только флаг hasMaster. Мировые положения остаются как были; локальные положения не копируются обратно в мировые (так в оригинале).
		if ( hasMaster ) {
			hasMaster = false;
		}
	}
}

/*
================
idPhysics_StaticMulti::GetBlockingInfo
================
*/
/*
====================
[EN] GetBlockingInfo: always NULL; a static object never moves and is never blocked.
     @return [EN] always NULL.
                  [RU] всегда NULL.
[RU] GetBlockingInfo: всегда NULL; статический объект не движется и никогда не блокируется.
====================
*/
const trace_t *idPhysics_StaticMulti::GetBlockingInfo( void ) const {
	return NULL;
}

/*
================
idPhysics_StaticMulti::GetBlockingEntity
================
*/
/*
====================
[EN] GetBlockingEntity: always NULL.
     @return [EN] always NULL.
                  [RU] всегда NULL.
[RU] GetBlockingEntity: всегда NULL.
====================
*/
idEntity *idPhysics_StaticMulti::GetBlockingEntity( void ) const {
	return NULL;
}

/*
================
idPhysics_StaticMulti::GetLinearEndTime
================
*/
/*
====================
[EN] GetLinearEndTime: always 0; static physics has no predefined linear motion.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetLinearEndTime: всегда 0; у статической физики нет заданного линейного движения.
====================
*/
int idPhysics_StaticMulti::GetLinearEndTime( void ) const {
	return 0;
}

/*
================
idPhysics_StaticMulti::GetAngularEndTime
================
*/
/*
====================
[EN] GetAngularEndTime: always 0; static physics has no predefined angular motion.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetAngularEndTime: всегда 0; у статической физики нет заданного углового движения.
====================
*/
int idPhysics_StaticMulti::GetAngularEndTime( void ) const {
	return 0;
}

/*
================
idPhysics_StaticMulti::WriteToSnapshot
================
*/
/*
====================
[EN] WriteToSnapshot: serialises all pose slots into a network snapshot. First writes the slot count as ONE byte (values above 255 would be truncated: original limitation), then for each slot: world origin x,y,z as floats, world axis as a compact 3-float quaternion (idCQuat), delta-encoded local origin relative to world origin, and delta-encoded local axis quaternion relative to the world quaternion.
     @param msg [EN] delta bit message to write into (network snapshot buffer).
                     [RU] дельта-битовое сообщение для записи (буфер сетевого снапшота).
[RU] WriteToSnapshot: сериализует все слоты положения в сетевой снапшот. Сначала пишет число слотов ОДНИМ байтом (значения выше 255 обрезаются: ограничение оригинала), затем для каждого слота: мировые origin x,y,z полными float, мировую ось компактным кватернионом из 3 float (idCQuat), дельта-кодированные локальные origin относительно мирового origin и локальный кватернион оси относительно мирового кватерниона.
====================
*/
void idPhysics_StaticMulti::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// [EN] i: slot index while walking current[].
	//      quat, localQuat: temporary compact quaternions (x, y, z) converted from each slot's axis and localAxis.
	// [RU] i: индекс слота при обходе current[].
	//      quat, localQuat: временные компактные кватернионы (x, y, z), полученные из axis и localAxis каждого слота.
	int i;
	idCQuat quat, localQuat;

	// [EN] Slot count is encoded in a single byte; if there were more than 255 slots the high bits would be lost (original limitation).
	// [RU] Число слотов кодируется одним байтом; при более чем 255 слотах старшие биты потерялись бы (ограничение оригинала).
	msg.WriteByte( current.Num() );

	// [EN] Per slot: 6 full floats for the world pose quaternion/origin, then 6 delta floats for the local pose.
	// [RU] На слот: 6 полных float для мировых origin/кватерниона, затем 6 дельта-float для локального положения.
	for ( i = 0; i < current.Num(); i++ ) {
		quat = current[i].axis.ToCQuat();
		localQuat = current[i].localAxis.ToCQuat();

		msg.WriteFloat( current[i].origin[0] );
		msg.WriteFloat( current[i].origin[1] );
		msg.WriteFloat( current[i].origin[2] );
		msg.WriteFloat( quat.x );
		msg.WriteFloat( quat.y );
		msg.WriteFloat( quat.z );
		// [EN] Delta floats store the difference from the previous value (here world origin -> local origin component), reducing snapshot size when local and world poses are close (e.g. no master).
		// [RU] Дельта-float хранит разницу с предыдущим значением (здесь компонента мирового origin -> компонента локального origin), уменьшая размер снапшота, когда локальное и мировое положение близки (например, без мастера).
		msg.WriteDeltaFloat( current[i].origin[0], current[i].localOrigin[0] );
		msg.WriteDeltaFloat( current[i].origin[1], current[i].localOrigin[1] );
		msg.WriteDeltaFloat( current[i].origin[2], current[i].localOrigin[2] );
		msg.WriteDeltaFloat( quat.x, localQuat.x );
		msg.WriteDeltaFloat( quat.y, localQuat.y );
		msg.WriteDeltaFloat( quat.z, localQuat.z );
	}
}

/*
================
idPhysics_StaticMulti::ReadFromSnapshot
================
*/
/*
====================
[EN] ReadFromSnapshot: reads the snapshot written by WriteToSnapshot: reads the slot count (asserts it equals current.Num()), then for every slot reads world origin/axis and delta-decoded local origin/axis into current[]. Clip models are NOT relinked here (original behavior).
     @param msg [EN] delta bit message to read from (network snapshot buffer).
                     [RU] дельта-битовое сообщение для чтения (буфер сетевого снапшота).
[RU] ReadFromSnapshot: читает снапшот, записанный WriteToSnapshot: читает число слотов (assert, что оно равно current.Num()), затем для каждого слота читает мировые origin/ось и дельта-декодированные локальные origin/ось в current[]. Клип-модели здесь НЕ перепривязываются (так в оригинале).
====================
*/
void idPhysics_StaticMulti::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	// [EN] i: slot index while walking current[].
	//      num: slot count read from the first byte of the snapshot.
	//      quat, localQuat: temporary compact quaternions filled from the message and converted with ToMat3().
	// [RU] i: индекс слота при обходе current[].
	//      num: число слотов, прочитанное из первого байта снапшота.
	//      quat, localQuat: временные компактные кватернионы из сообщения, переводятся через ToMat3().
	int i, num;
	idCQuat quat, localQuat;

	// [EN] The slot count was written as one byte, so reading it back here can never exceed 255.
	// [RU] Число слотов было записано одним байтом, поэтому прочитанное здесь значение не может превышать 255.
	num = msg.ReadByte();
	// [EN] The receiving object must already have the same number of slots; snapshots do not resize the lists (original design).
	// [RU] Принимающий объект уже должен иметь столько же слотов; снапшот не изменяет размер списков (так задумано в оригинале).
	assert( num == current.Num() );

	// [EN] Read world pose as full floats and local pose as deltas from the world values, then rebuild both matrices.
	// [RU] Читаем мировое положение полными float, а локальное — дельтами от мировых значений, затем восстанавливаем обе матрицы.
	for ( i = 0; i < current.Num(); i++ ) {
		current[i].origin[0] = msg.ReadFloat();
		current[i].origin[1] = msg.ReadFloat();
		current[i].origin[2] = msg.ReadFloat();
		quat.x = msg.ReadFloat();
		quat.y = msg.ReadFloat();
		quat.z = msg.ReadFloat();
		current[i].localOrigin[0] = msg.ReadDeltaFloat( current[i].origin[0] );
		current[i].localOrigin[1] = msg.ReadDeltaFloat( current[i].origin[1] );
		current[i].localOrigin[2] = msg.ReadDeltaFloat( current[i].origin[2] );
		localQuat.x = msg.ReadDeltaFloat( quat.x );
		localQuat.y = msg.ReadDeltaFloat( quat.y );
		localQuat.z = msg.ReadDeltaFloat( quat.z );

		// [EN] Rebuild the 3x3 rotation matrices from the compact quaternions. Note: clipModels are not relinked after reading a snapshot (original behavior).
		// [RU] Восстанавливаем матрицы поворота 3x3 из компактных кватернионов. Внимание: clipModels после чтения снапшота не перепривязываются (так в оригинале).
		current[i].axis = quat.ToMat3();
		current[i].localAxis = localQuat.ToMat3();
	}
}
