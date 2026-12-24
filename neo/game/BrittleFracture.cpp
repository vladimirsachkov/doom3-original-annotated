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
=============================================================================
[EN] File overview (BrittleFracture.cpp): implements idBrittleFracture, a
     destructible static entity built from the boundary representation (B-rep)
     of the render model. The visible wall/window/panel is cut into polygon
     shards (Fracture_r/CreateFractures), linked by shared edges
     (FindNeighbours) and simulated as a multi-static clip model until hit.
     Damage projects decals (ProjectDecal/AddDamageEffect); when health runs
     out, Killed activates targets, disables damage/turns the wall into a
     render-model trigger (Break) and Shatter detaches nearby shards (and
     floating islands) into rigid-body debris with mass, friction and bounce.
     Dropped shards fade and disappear; Think updates their physics/bounds and
     removes the entity when no shards remain. Save/Restore rebuild the broken
     geometry; network events replicate decals and shattering to clients.
     Gameplay effect: breakable environment, visible debris, changed collision
     and possibly new passages for the player.
[RU] Обзор файла (BrittleFracture.cpp): реализует idBrittleFracture —
     разрушаемую статическую сущность из граничного представления (B-rep)
     рендер-модели. Видимая стена/окно/панель режется на полигональные
     осколки (Fracture_r/CreateFractures), связывается общими рёбрами
     (FindNeighbours) и представляется мультистатической клип-моделью до
     попадания. Урон наносит декали (ProjectDecal/AddDamageEffect); когда
     здоровье кончается, Killed активирует цели, запрещает урон и превращает
     стену в триггер-модель (Break), а Shatter отсоединяет ближние осколки (и
     оторванные острова) в физические обломки с массой, трением и упругостью.
     Упавшие осколки затухают и исчезают; Think обновляет физику/границы и
     удаляет сущность, когда осколков не осталось. Save/Restore восстанавливают
     разрушенную геометрию; сетевые события повторяют декали и разрушение у
     клиентов. Игровой эффект: разрушаемое окружение, видимые обломки,
     изменившиеся коллизии и, возможно, новые проходы для игрока.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления).
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: idEntity, gameLocal, physics, render models/world, decls and sound APIs. / [RU] Главный заголовок игры: idEntity, gameLocal, физика, модели/мир рендера, декларации и звук.
#include "Game_local.h"


/*
================
[EN] idBrittleFracture class registration and event table. Maps map
     activation (EV_Activate) and physics touches (EV_Touch) to handlers.
     The fracture geometry itself is object state, not events; these two
     events let maps/scripts activate/break the wall and let physical bodies
     walking into broken shards trigger extra Shatter pushes.
[RU] Регистрация класса idBrittleFracture и таблица событий. Связывает
     активацию картой (EV_Activate) и физические касания (EV_Touch) с
     обработчиками. Сама геометрия разлома — состояние объекта, не события;
     эти два события позволяют картам/скриптам активировать/сломать стену, а
     физическим телам, входящим в обломки, вызывать дополнительный Shatter.
================
*/
// [EN] Register idBrittleFracture as subclass of idEntity in the runtime class system. / [RU] Зарегистрировать idBrittleFracture как наследника idEntity в системе классов.
CLASS_DECLARATION( idEntity, idBrittleFracture )
	// [EN] Map EV_Activate to Event_Activate (re-enable fracture / break if health <= 0). / [RU] Связать EV_Activate с Event_Activate (снова разрешить разрушение / сломать при health <= 0).
	EVENT( EV_Activate, idBrittleFracture::Event_Activate )
	// [EN] Map EV_Touch to Event_Touch (touching broken shards can trigger more shattering). / [RU] Связать EV_Touch с Event_Touch (касание обломков может вызвать дальнейшее разрушение).
	EVENT( EV_Touch, idBrittleFracture::Event_Touch )
// [EN] Close idBrittleFracture event table. / [RU] Закрыть таблицу событий idBrittleFracture.
END_CLASS

// [EN] SHARD_ALIVE_TIME: total lifetime of a dropped shard in ms (5000) before Think removes it. / [RU] SHARD_ALIVE_TIME: полное время жизни упавшего осколка в мс (5000) до удаления в Think.
const int SHARD_ALIVE_TIME	= 5000;
// [EN] SHARD_FADE_START: delay after dropping (2000 ms) before shard alpha starts fading out. / [RU] SHARD_FADE_START: задержка после падения (2000 мс), после которой альфа осколка начинает затухать.
const int SHARD_FADE_START	= 2000;

// [EN] Model name for the empty dynamic render model that receives generated fracture geometry. / [RU] Имя пустой динамической рендер-модели, в которую пишется сгенерированная геометрия разлома.
static const char *brittleFracture_SnapshotName = "_BrittleFracture_Snapshot_";

/*
================
idBrittleFracture::idBrittleFracture
================
*/
/*
================
[EN] idBrittleFracture::idBrittleFracture: constructor. Nulls material
     pointers, zeroes all tunable fracture/physics settings (decalSize,
     maxShardArea, shatter radii, velocity scales, shardMass, density,
     friction, bouncyness), clears fxFracture and bounds, enables fracture
     (disableFracture=false), marks render cache stale
     (lastRenderEntityUpdate=-1, changed=false) and enables network sync.
     Spawn() later fills real values and builds shards.
[RU] idBrittleFracture::idBrittleFracture: конструктор. Обнуляет указатели
     материалов, все настраиваемые параметры разлома/физики (decalSize,
     maxShardArea, радиусы разрушения, масштабы скоростей, shardMass, density,
     friction, bouncyness), очищает fxFracture и bounds, разрешает разрушение
     (disableFracture=false), помечает кэш рендера устаревшим
     (lastRenderEntityUpdate=-1, changed=false) и включает сетевую синхронизацию.
     Spawn() позже заполняет значения и строит осколки.
================
*/
idBrittleFracture::idBrittleFracture( void ) {
	// [EN] No intact surface material yet. / [RU] Материала целой поверхности ещё нет.
	material = NULL;
	// [EN] No decal material yet. / [RU] Материала декалей ещё нет.
	decalMaterial = NULL;
	// [EN] Decal size default 0 until Spawn reads "decalSize". / [RU] Размер декали 0 до чтения "decalSize" в Spawn.
	decalSize = 0.0f;
	// [EN] Max shard area default 0. / [RU] Максимальная площадь осколка 0.
	maxShardArea = 0.0f;
	// [EN] Max shatter radius default 0. / [RU] Максимальный радиус разрушения 0.
	maxShatterRadius = 0.0f;
	// [EN] Min shatter radius default 0. / [RU] Минимальный радиус разрушения 0.
	minShatterRadius = 0.0f;
	// [EN] Linear velocity scale default 0. / [RU] Масштаб линейной скорости 0.
	linearVelocityScale = 0.0f;
	// [EN] Angular velocity scale default 0. / [RU] Масштаб угловой скорости 0.
	angularVelocityScale = 0.0f;
	// [EN] Shard mass default 0. / [RU] Масса осколка 0.
	shardMass = 0.0f;
	// [EN] Physics density default 0. / [RU] Плотность физики 0.
	density = 0.0f;
	// [EN] Friction default 0. / [RU] Трение 0.
	friction = 0.0f;
	// [EN] Bounciness default 0. / [RU] Упругость 0.
	bouncyness = 0.0f;
	// [EN] Clear fracture fx name string. / [RU] Очистить строку эффекта разлома.
	fxFracture.Clear();

	// [EN] Clear world bounds of all shards. / [RU] Очистить мировые границы осколков.
	bounds.Clear();
	// [EN] Fracture is enabled by default (not disabled). / [RU] Разрушение разрешено по умолчанию.
	disableFracture = false;

	// [EN] Force render cache update on first Present (invalid time -1). / [RU] Форсировать обновление кэша рендера в первом Present (время -1).
	lastRenderEntityUpdate = -1;
	// [EN] Render geometry not marked changed yet. / [RU] Геометрия рендера ещё не помечена изменённой.
	changed = false;

	// [EN] Enable network synchronization so clients see decals/shattering. / [RU] Включить сетевую синхронизацию, чтобы клиенты видели декали/разлом.
	fl.networkSync = true;
}

/*
================
idBrittleFracture::~idBrittleFracture
================
*/
/*
================
[EN] idBrittleFracture::~idBrittleFracture: destructor. Frees every decal
     winding attached to each shard, deletes all shard objects, frees the
     render entity definition first and then the dynamically allocated render
     model. Prevents memory leaks when a broken wall/entity is removed.
[RU] idBrittleFracture::~idBrittleFracture: деструктор. Освобождает все
     декали каждого осколка, удаляет объекты осколков, сначала освобождает
     описание сущности рендера, затем динамически созданную рендер-модель.
     Предотвращает утечки памяти при удалении разрушенной стены/сущности.
================
*/
idBrittleFracture::~idBrittleFracture( void ) {
	// [EN] Local int loop index over shards. / [RU] Локальный int-индекс цикла по осколкам.
	int i;

	// [EN] Loop over all remaining shards. / [RU] Цикл по всем оставшимся осколкам.
	for ( i = 0; i < shards.Num(); i++ ) {
		// [EN] Delete all decal winding objects owned by this shard. / [RU] Удалить все объекты декалей, принадлежащие осколку.
		shards[i]->decals.DeleteContents( true );
		// [EN] Delete shard object itself. / [RU] Удалить сам объект осколка.
		delete shards[i];
	}

	// make sure the render entity is freed before the model is freed
	// [EN] Existing comment above translated: free render entity definition before freeing the render model it references. / [RU] Перевод комментария выше: освободить описание сущности рендера до освобождения модели, на которую оно ссылается.
	FreeModelDef();
	// [EN] Release the dynamically allocated render model. / [RU] Освободить динамически созданную рендер-модель.
	renderModelManager->FreeModel( renderEntity.hModel );
}

/*
================
idBrittleFracture::Save
================
*/
/*
================
[EN] idBrittleFracture::Save: serialises the complete destructible state:
     health; entity flags bitfield; settings (material, decalMaterial,
     decalSize, maxShardArea, max/minShatterRadius, linear/angularVelocityScale,
     shardMass, density, friction, bouncyness, fxFracture); state (bounds,
     disableFracture, lastRenderEntityUpdate, changed); static physics object;
     and every shard (winding, decals windings, neighbour indices resolved via
     shards.FindIndex, edgeHasNeighbour flags, droppedTime, islandNum, atEdge
     and per-shard rigid-body physics). Loading restores the wall in the same
     intact/broken/fading state.
[RU] idBrittleFracture::Save: сохраняет полное состояние разрушаемого объекта:
     health; битовое поле флагов сущности; настройки (material, decalMaterial,
     decalSize, maxShardArea, max/minShatterRadius, linear/angularVelocityScale,
     shardMass, density, friction, bouncyness, fxFracture); состояние (bounds,
     disableFracture, lastRenderEntityUpdate, changed); статическую физику; и
     каждый осколок (контур, контуры декалей, индексы соседей через
     shards.FindIndex, флаги edgeHasNeighbour, droppedTime, islandNum, atEdge и
     физику твёрдого тела осколка). Загрузка возвращает стену в то же
     целое/разрушенное/затухающее состояние.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idBrittleFracture::Save( idSaveGame *savefile ) const {
	// [EN] Local ints: loop indices over shards and their sub-lists. / [RU] Локальные int: индексы циклов по осколкам и их спискам.
	int i, j;

	// [EN] Save current health. / [RU] Сохранить текущее здоровье health.
	savefile->WriteInt( health );
	// [EN] Copy entity flags to a local bitfield for endian-safe serialization. / [RU] Скопировать флаги сущности в локальное битовое поле для корректной записи.
	entityFlags_s flags = fl;
	// [EN] Convert bitfield words to little-endian layout. / [RU] Привести слова битового поля к little-endian.
	LittleBitField( &flags, sizeof( flags ) );
	// [EN] Write raw flags bitfield. / [RU] Записать сырое битовое поле флагов.
	savefile->Write( &flags, sizeof( flags ) );

	// setttings
	// [EN] Existing comment "setttings" translated; save intact surface material. / [RU] Перевод комментария «setttings»; сохранить материал целой поверхности.
	savefile->WriteMaterial( material );
	// [EN] Save decal material. / [RU] Сохранить материал декалей.
	savefile->WriteMaterial( decalMaterial );
	// [EN] Save decal size. / [RU] Сохранить размер декали.
	savefile->WriteFloat( decalSize );
	// [EN] Save max shard area. / [RU] Сохранить maxShardArea.
	savefile->WriteFloat( maxShardArea );
	// [EN] Save max shatter radius. / [RU] Сохранить maxShatterRadius.
	savefile->WriteFloat( maxShatterRadius );
	// [EN] Save min shatter radius. / [RU] Сохранить minShatterRadius.
	savefile->WriteFloat( minShatterRadius );
	// [EN] Save linear velocity scale. / [RU] Сохранить linearVelocityScale.
	savefile->WriteFloat( linearVelocityScale );
	// [EN] Save angular velocity scale. / [RU] Сохранить angularVelocityScale.
	savefile->WriteFloat( angularVelocityScale );
	// [EN] Save shard mass. / [RU] Сохранить shardMass.
	savefile->WriteFloat( shardMass );
	// [EN] Save density. / [RU] Сохранить density.
	savefile->WriteFloat( density );
	// [EN] Save friction. / [RU] Сохранить friction.
	savefile->WriteFloat( friction );
	// [EN] Save bounciness. / [RU] Сохранить bouncyness.
	savefile->WriteFloat( bouncyness );
	// [EN] Save fracture fx name string. / [RU] Сохранить строку fxFracture.
	savefile->WriteString( fxFracture );

	// state
	// [EN] Existing comment "state" translated; save world bounds of all shards. / [RU] Перевод комментария «state»; сохранить мировые границы осколков.
	savefile->WriteBounds( bounds );
	// [EN] Save disableFracture flag. / [RU] Сохранить флаг disableFracture.
	savefile->WriteBool( disableFracture );

	// [EN] Save render cache timestamp. / [RU] Сохранить время обновления рендера.
	savefile->WriteInt( lastRenderEntityUpdate );
	// [EN] Save render dirty flag. / [RU] Сохранить флаг изменений рендера.
	savefile->WriteBool( changed );

	// [EN] Save multi-static physics object. / [RU] Сохранить мультистатический физический объект.
	savefile->WriteStaticObject( physicsObj );

	// [EN] Save number of shards. / [RU] Сохранить число осколков.
	savefile->WriteInt( shards.Num() );
	// [EN] Loop over every shard to save its geometry/state. / [RU] Цикл по всем осколкам для сохранения их геометрии/состояния.
	for ( i = 0; i < shards.Num(); i++ ) {
		// [EN] Save shard polygon winding. / [RU] Сохранить контур полигона осколка.
		savefile->WriteWinding( shards[i]->winding );

		// [EN] Save number of decals attached to shard. / [RU] Сохранить число декалей осколка.
		savefile->WriteInt( shards[i]->decals.Num() );
		// [EN] Loop over shard decals. / [RU] Цикл по декалям осколка.
		for ( j = 0; j < shards[i]->decals.Num(); j++ ) {
			// [EN] Save decal winding. / [RU] Сохранить контур декали.
			savefile->WriteWinding( *shards[i]->decals[j] );
		}

		// [EN] Save number of neighbouring shards. / [RU] Сохранить число соседних осколков.
		savefile->WriteInt( shards[i]->neighbours.Num() );
		// [EN] Loop over neighbours. / [RU] Цикл по соседям.
		for ( j = 0; j < shards[i]->neighbours.Num(); j++ ) {
			// [EN] Local int: index of neighbour in shards list for stable save references. / [RU] Локальный int: индекс соседа в списке осколков для стабильной ссылки.
			int index = shards.FindIndex(shards[i]->neighbours[j]);
			// [EN] Neighbour must exist in shards list. / [RU] Сосед обязан присутствовать в списке осколков.
			assert(index != -1);
			// [EN] Save neighbour index. / [RU] Сохранить индекс соседа.
			savefile->WriteInt( index );
		}

		// [EN] Save number of edgeHasNeighbour flags. / [RU] Сохранить число флагов edgeHasNeighbour.
		savefile->WriteInt( shards[i]->edgeHasNeighbour.Num() );
		// [EN] Loop over edge flags. / [RU] Цикл по флагам рёбер.
		for ( j = 0; j < shards[i]->edgeHasNeighbour.Num(); j++ ) {
			// [EN] Save per-edge neighbour flag. / [RU] Сохранить флаг соседа для ребра.
			savefile->WriteBool( shards[i]->edgeHasNeighbour[j] );
		}

		// [EN] Save drop timestamp (-1 = still attached). / [RU] Сохранить время падения (-1 = ещё прикреплён).
		savefile->WriteInt( shards[i]->droppedTime );
		// [EN] Save island number assigned by DropFloatingIslands. / [RU] Сохранить номер острова из DropFloatingIslands.
		savefile->WriteInt( shards[i]->islandNum );
		// [EN] Save outer-boundary flag. / [RU] Сохранить флаг внешней границы.
		savefile->WriteBool( shards[i]->atEdge );
		// [EN] Save shard's rigid-body physics object. / [RU] Сохранить физику твёрдого тела осколка.
		savefile->WriteStaticObject( shards[i]->physicsObj );
	}
}

/*
================
idBrittleFracture::Restore
================
*/
/*
================
[EN] idBrittleFracture::Restore: recreates the dynamic render model
     (AllocModel/InitEmpty) with ModelCallback and shadow settings, then
     reads all fields saved by Save() in order: health, flags, settings,
     bounds, disableFracture, render cache fields, shared physics object and
     shard count. Allocates each shard, restores winding, decal windings,
     neighbour links by index, edge flags, droppedTime/islandNum/atEdge and
     per-shard physics. Reattaches each shard's clip model: attached shards
     (droppedTime < 0) use the static physics clip model at index i; dropped
     shards use their own rigid-body clip model. Restores broken walls after
     loading a save.
[RU] idBrittleFracture::Restore: заново создаёт динамическую рендер-модель
     (AllocModel/InitEmpty) с ModelCallback и настройками теней, затем читает
     все поля Save() по порядку: health, флаги, настройки, bounds,
     disableFracture, поля кэша рендера, общую физику и число осколков.
     Выделяет каждый осколок, восстанавливает контур, декали, связи соседей по
     индексу, флаги рёбер, droppedTime/islandNum/atEdge и физику осколка.
     Перепривязывает клип-модель: прикреплённые (droppedTime < 0) берут
     статическую клип-модель по индексу i; упавшие — собственную клип-модель
     твёрдого тела. Восстанавливает разрушенные стены после загрузки.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idBrittleFracture::Restore( idRestoreGame *savefile ) {
	// [EN] Local ints: loop indices and restored shard count. / [RU] Локальные int: индексы циклов и число осколков.
	int i, j , num;

	// [EN] Allocate empty dynamic render model for fracture geometry. / [RU] Выделить пустую динамическую рендер-модель для геометрии разлома.
	renderEntity.hModel = renderModelManager->AllocModel();
	// [EN] Initialize model with fracture snapshot name. / [RU] Инициализировать модель именем brittleFracture_SnapshotName.
	renderEntity.hModel->InitEmpty( brittleFracture_SnapshotName );
	// [EN] Set render callback that rebuilds geometry on demand. / [RU] Установить колбэк рендера, пересобирающий геометрию по запросу.
	renderEntity.callback = idBrittleFracture::ModelCallback;
	// [EN] Disable shadow casting from this dynamic mesh. / [RU] Отключить отбрасывание тени этой динамической геометрией.
	renderEntity.noShadow = true;
	// [EN] Disable self-shadowing. / [RU] Отключить самозатенение.
	renderEntity.noSelfShadow = true;
	// [EN] Keep dynamic light/shadow interactions enabled. / [RU] Оставить динамические взаимодействия света/теней включёнными.
	renderEntity.noDynamicInteractions = false;

	// [EN] Restore health. / [RU] Восстановить health.
	savefile->ReadInt( health );
	// [EN] Read raw entity flags bitfield. / [RU] Прочитать сырое битовое поле флагов сущности.
	savefile->Read( &fl, sizeof( fl ) );
	// [EN] Convert flags from little-endian byte order. / [RU] Преобразовать флаги из little-endian.
	LittleBitField( &fl, sizeof( fl ) );

	// setttings
	// [EN] Existing comment "setttings" translated; restore intact surface material. / [RU] Перевод комментария «setttings»; восстановить материал целой поверхности.
	savefile->ReadMaterial( material );
	// [EN] Restore decal material. / [RU] Восстановить decalMaterial.
	savefile->ReadMaterial( decalMaterial );
	// [EN] Restore decal size. / [RU] Восстановить decalSize.
	savefile->ReadFloat( decalSize );
	// [EN] Restore max shard area. / [RU] Восстановить maxShardArea.
	savefile->ReadFloat( maxShardArea );
	// [EN] Restore max shatter radius. / [RU] Восстановить maxShatterRadius.
	savefile->ReadFloat( maxShatterRadius );
	// [EN] Restore min shatter radius. / [RU] Восстановить minShatterRadius.
	savefile->ReadFloat( minShatterRadius );
	// [EN] Restore linear velocity scale. / [RU] Восстановить linearVelocityScale.
	savefile->ReadFloat( linearVelocityScale );
	// [EN] Restore angular velocity scale. / [RU] Восстановить angularVelocityScale.
	savefile->ReadFloat( angularVelocityScale );
	// [EN] Restore shard mass. / [RU] Восстановить shardMass.
	savefile->ReadFloat( shardMass );
	// [EN] Restore density. / [RU] Восстановить density.
	savefile->ReadFloat( density );
	// [EN] Restore friction. / [RU] Восстановить friction.
	savefile->ReadFloat( friction );
	// [EN] Restore bounciness. / [RU] Восстановить bouncyness.
	savefile->ReadFloat( bouncyness );
	// [EN] Restore fracture fx name. / [RU] Восстановить fxFracture.
	savefile->ReadString( fxFracture );

	// state
	// [EN] Existing comment "state" translated; restore world bounds of all shards. / [RU] Перевод комментария «state»; восстановить мировые границы осколков.
	savefile->ReadBounds(bounds);
	// [EN] Restore disableFracture flag. / [RU] Восстановить disableFracture.
	savefile->ReadBool( disableFracture );

	// [EN] Restore render cache timestamp. / [RU] Восстановить lastRenderEntityUpdate.
	savefile->ReadInt( lastRenderEntityUpdate );
	// [EN] Restore render dirty flag. / [RU] Восстановить changed.
	savefile->ReadBool( changed );

	// [EN] Read shared multi-static physics object. / [RU] Прочитать общую мультистатическую физику.
	savefile->ReadStaticObject( physicsObj );
	// [EN] Make restored physics object active for this entity. / [RU] Сделать восстановленную физику активной для сущности.
	RestorePhysics( &physicsObj );

	// [EN] Read saved shard count. / [RU] Прочитать сохранённое число осколков.
	savefile->ReadInt( num );
	// [EN] Resize shard list to saved count. / [RU] Задать размер списка осколков.
	shards.SetNum( num );
	// [EN] Allocate each shard object. / [RU] Выделить объект каждого осколка.
	for ( i = 0; i < num; i++ ) {
		// [EN] Create new shard object at index i. / [RU] Создать новый объект осколка по индексу i.
		shards[i] = new shard_t;
	}

	// [EN] Second pass: restore data for each shard. / [RU] Второй проход: восстановить данные каждого осколка.
	for ( i = 0; i < num; i++ ) {
		// [EN] Restore shard winding polygon. / [RU] Восстановить контур осколка.
		savefile->ReadWinding( shards[i]->winding );

		// [EN] Read number of decals. / [RU] Прочитать число декалей.
		savefile->ReadInt( j );
		// [EN] Resize shard decal list. / [RU] Задать размер списка декалей осколка.
		shards[i]->decals.SetNum( j );
		// [EN] Loop over decals to restore. / [RU] Цикл по восстанавливаемым декалям.
		for ( j = 0; j < shards[i]->decals.Num(); j++ ) {
			// [EN] Allocate new decal winding. / [RU] Выделить новый контур декали.
			shards[i]->decals[j] = new idFixedWinding;
			// [EN] Read decal winding polygon. / [RU] Прочитать контур декали.
			savefile->ReadWinding( *shards[i]->decals[j] );
		}

		// [EN] Read number of neighbour references. / [RU] Прочитать число ссылок на соседей.
		savefile->ReadInt( j );
		// [EN] Resize neighbour list. / [RU] Задать размер списка соседей.
		shards[i]->neighbours.SetNum( j );
		// [EN] Loop over neighbour references. / [RU] Цикл по ссылкам на соседей.
		for ( j = 0; j < shards[i]->neighbours.Num(); j++ ) {
			// [EN] Local int: saved neighbour shard index. / [RU] Локальный int: сохранённый индекс соседнего осколка.
			int index;
			// [EN] Read neighbour index. / [RU] Прочитать индекс соседа.
			savefile->ReadInt( index );
			// [EN] Validate index range (debug assertion). / [RU] Проверить корректность индекса (assert).
			assert(index != -1);
			// [EN] Resolve neighbour pointer from shard list. / [RU] Восстановить указатель на соседа из списка осколков.
			shards[i]->neighbours[j] = shards[index];
		}

		// [EN] Read number of edge flags. / [RU] Прочитать число флагов рёбер.
		savefile->ReadInt( j );
		// [EN] Resize edge flag list. / [RU] Задать размер списка флагов рёбер.
		shards[i]->edgeHasNeighbour.SetNum( j );
		// [EN] Loop over edge flags. / [RU] Цикл по флагам рёбер.
		for ( j = 0; j < shards[i]->edgeHasNeighbour.Num(); j++ ) {
			// [EN] Restore one edge flag. / [RU] Восстановить один флаг ребра.
			savefile->ReadBool( shards[i]->edgeHasNeighbour[j] );
		}

		// [EN] Restore drop timestamp. / [RU] Восстановить droppedTime.
		savefile->ReadInt( shards[i]->droppedTime );
		// [EN] Restore island number. / [RU] Восстановить islandNum.
		savefile->ReadInt( shards[i]->islandNum );
		// [EN] Restore outer-edge flag. / [RU] Восстановить atEdge.
		savefile->ReadBool( shards[i]->atEdge );
		// [EN] Restore per-shard rigid-body physics object. / [RU] Восстановить физику твёрдого тела осколка.
		savefile->ReadStaticObject( shards[i]->physicsObj );
		// [EN] Is shard still attached (never dropped)? / [RU] Осколок ещё прикреплён (не падал)?
		if ( shards[i]->droppedTime < 0 ) {
			// [EN] Attached shard uses its clip model from shared static physics by index i. / [RU] Прикреплённый осколок берёт клип-модель из общей статической физики по индексу i.
			shards[i]->clipModel = physicsObj.GetClipModel( i );
		// [EN] Shard is dropped. / [RU] Осколок упал.
		} else {
			// [EN] Dropped shard uses its own rigid-body clip model. / [RU] Упавший осколок использует собственную клип-модель твёрдого тела.
			shards[i]->clipModel = shards[i]->physicsObj.GetClipModel();
		}
	}
}

/*
================
idBrittleFracture::Spawn
================
*/
/*
================
[EN] idBrittleFracture::Spawn: reads all destruction settings from spawnargs:
     decal material ("mtr_decal"), decalSize (40), maxShardArea (200, clamped
     100..10000), max/minShatterRadius (40/10), linear/angularVelocityScale
     (0.1/40), fracture fx ("fx"); rigid-body settings: shardMass (20, clamped
     0.001..1000), density (0.1, clamped), friction (0.4, 0..1), bouncyness
     (0.01, 0..1). Reads disableFracture (default false) and health (default
     40), enables damage, sets "bleed"=1 so idProjectile calls AddDamageEffect,
     builds shards from the current render model via CreateFractures, links
     neighbours with FindNeighbours, then replaces renderEntity.hModel with an
     empty dynamic model + ModelCallback/shadow flags. Determines how tough the
     wall is, how easily it shatters and how debris behaves in gameplay.
[RU] idBrittleFracture::Spawn: читает настройки разрушения из spawnargs:
     материал декалей ("mtr_decal"), decalSize (40), maxShardArea (200,
     диапазон 100..10000), max/minShatterRadius (40/10),
     linear/angularVelocityScale (0.1/40), эффект ("fx"); параметры физики:
     shardMass (20, 0.001..1000), density (0.1), friction (0.4, 0..1),
     bouncyness (0.01, 0..1). Читает disableFracture (false) и health (40),
     включает урон, ставит "bleed"=1, чтобы idProjectile вызывал
     AddDamageEffect, строит осколки из текущей рендер-модели через
     CreateFractures, связывает соседей в FindNeighbours, затем заменяет
     renderEntity.hModel пустой динамической моделью с ModelCallback и
     настройками теней. Определяет прочность стены, лёгкость разрушения и
     поведение обломков в игре.
================
*/
void idBrittleFracture::Spawn( void ) {

	// get shard properties
	// [EN] Existing comment "get shard properties" translated: find decal material by spawnarg "mtr_decal". / [RU] Перевод комментария «get shard properties»: найти материал декалей по "mtr_decal".
	decalMaterial = declManager->FindMaterial( spawnArgs.GetString( "mtr_decal" ) );
	// [EN] Read decal size (default 40 units). / [RU] Прочитать размер декали (по умолчанию 40 ед.).
	decalSize = spawnArgs.GetFloat( "decalSize", "40" );
	// [EN] Read max shard area (default 200). / [RU] Прочитать maxShardArea (по умолчанию 200).
	maxShardArea = spawnArgs.GetFloat( "maxShardArea", "200" );
	// [EN] Clamp shard area to 100..10000 square units. / [RU] Ограничить площадь осколка диапазоном 100..10000.
	maxShardArea = idMath::ClampFloat( 100, 10000, maxShardArea );
	// [EN] Read max shatter radius (default 40). / [RU] Прочитать maxShatterRadius (по умолчанию 40).
	maxShatterRadius = spawnArgs.GetFloat( "maxShatterRadius", "40" );
	// [EN] Read min shatter radius (default 10). / [RU] Прочитать minShatterRadius (по умолчанию 10).
	minShatterRadius = spawnArgs.GetFloat( "minShatterRadius", "10" );
	// [EN] Read linear velocity scale (default 0.1). / [RU] Прочитать linearVelocityScale (по умолчанию 0.1).
	linearVelocityScale = spawnArgs.GetFloat( "linearVelocityScale", "0.1" );
	// [EN] Read angular velocity scale (default 40). / [RU] Прочитать angularVelocityScale (по умолчанию 40).
	angularVelocityScale = spawnArgs.GetFloat( "angularVelocityScale", "40" );
	// [EN] Read fracture particle fx name from "fx". / [RU] Прочитать имя эффекта разлома из "fx".
	fxFracture = spawnArgs.GetString( "fx" );

	// get rigid body properties
	// [EN] Existing comment "get rigid body properties" translated: read shard mass (default 20). / [RU] Перевод комментария «get rigid body properties»: прочитать массу осколка (20).
	shardMass = spawnArgs.GetFloat( "shardMass", "20" );
	// [EN] Clamp shard mass to 0.001..1000. / [RU] Ограничить массу осколка диапазоном 0.001..1000.
	shardMass = idMath::ClampFloat( 0.001f, 1000.0f, shardMass );
	// [EN] Read physics density (default 0.1). / [RU] Прочитать плотность density (0.1).
	spawnArgs.GetFloat( "density", "0.1", density );
	// [EN] Clamp density to 0.001..1000. / [RU] Ограничить плотность диапазоном 0.001..1000.
	density = idMath::ClampFloat( 0.001f, 1000.0f, density );
	// [EN] Read shard friction (default 0.4). / [RU] Прочитать трение friction (0.4).
	spawnArgs.GetFloat( "friction", "0.4", friction );
	// [EN] Clamp friction to 0..1. / [RU] Ограничить трение диапазоном 0..1.
	friction = idMath::ClampFloat( 0.0f, 1.0f, friction );
	// [EN] Read bounciness (default 0.01). / [RU] Прочитать упругость bouncyness (0.01).
	spawnArgs.GetFloat( "bouncyness", "0.01", bouncyness );
	// [EN] Clamp bounciness to 0..1. / [RU] Ограничить упругость диапазоном 0..1.
	bouncyness = idMath::ClampFloat( 0.0f, 1.0f, bouncyness );

	// [EN] Read "disableFracture" flag (default false = wall can break). / [RU] Прочитать "disableFracture" (по умолчанию false = стена ломается).
	disableFracture = spawnArgs.GetBool( "disableFracture", "0" );
	// [EN] Read wall health (default 40). / [RU] Прочитать здоровье стены (по умолчанию 40).
	health = spawnArgs.GetInt( "health", "40" );
	// [EN] Enable damage handling on wall. / [RU] Включить обработку урона стеной.
	fl.takedamage = true;

	// FIXME: set "bleed" so idProjectile calls AddDamageEffect
	// [EN] Existing FIXME comment above translated: set "bleed"=1 so idProjectile recognizes the surface and calls AddDamageEffect for decals. / [RU] Перевод FIXME выше: выставить "bleed"=1, чтобы idProjectile распознавал поверхность и вызывал AddDamageEffect для декалей.
	spawnArgs.SetBool( "bleed", 1 );

	// [EN] Cut original render model triangles into fracture shards and set up multi-static physics. / [RU] Разрезать треугольники исходной модели на осколки и настроить мультистатическую физику.
	CreateFractures( renderEntity.hModel );

	// [EN] Link shards that share edges and mark outer-boundary edges/shards. / [RU] Связать осколки общими рёбрами и пометить внешние рёбра/осколки.
	FindNeighbours();

	// [EN] Allocate new empty dynamic render model for generated shard geometry. / [RU] Выделить новую пустую динамическую модель для геометрии осколков.
	renderEntity.hModel = renderModelManager->AllocModel();
	// [EN] Initialize dynamic model with snapshot name. / [RU] Инициализировать динамическую модель именем снимка.
	renderEntity.hModel->InitEmpty( brittleFracture_SnapshotName );
	// [EN] Install render callback to rebuild geometry when requested. / [RU] Установить колбэк рендера для пересборки геометрии по запросу.
	renderEntity.callback = idBrittleFracture::ModelCallback;
	// [EN] Disable shadow casting. / [RU] Отключить отбрасывание тени.
	renderEntity.noShadow = true;
	// [EN] Disable self-shadowing. / [RU] Отключить самозатенение.
	renderEntity.noSelfShadow = true;
	// [EN] Enable dynamic shadow/light interactions. / [RU] Включить динамические взаимодействия света/теней.
	renderEntity.noDynamicInteractions = false;
}

/*
================
idBrittleFracture::AddShard
================
*/
/*
================
[EN] idBrittleFracture::AddShard: creates a new shard_t from a collision
     clip model and polygon winding, marks it attached (droppedTime=-1),
     copies winding, clears decals/neighbours, allocates edgeHasNeighbour
     flags (false for each winding point), sets atEdge=false and appends it
     to shards. Called by Fracture_r for every generated piece; the shard list
     defines what the player can later break off as debris.
[RU] idBrittleFracture::AddShard: создаёт новый shard_t из клип-модели и
     полигона, помечает его прикреплённым (droppedTime=-1), копирует контур,
     очищает декали/соседей, выделяет флаги edgeHasNeighbour (false на каждую
     точку), ставит atEdge=false и добавляет в shards. Вызывается из Fracture_r
     для каждого куска; список осколков определяет будущие обломки.
@param clipModel [EN] Collision clip model of the new shard / [RU] Клип-модель столкновений нового осколка
@param w [EN] Polygon winding defining shard shape / [RU] Контур полигона осколка
================
*/
void idBrittleFracture::AddShard( idClipModel *clipModel, idFixedWinding &w ) {
	// [EN] Allocate new shard descriptor. / [RU] Выделить новый дескриптор осколка.
	shard_t *shard = new shard_t;
	// [EN] Attach collision clip model. / [RU] Привязать клип-модель столкновений.
	shard->clipModel = clipModel;
	// [EN] Mark shard attached (not dropped yet). / [RU] Пометить осколок прикреплённым (ещё не падал).
	shard->droppedTime = -1;
	// [EN] Copy polygon winding into shard. / [RU] Скопировать контур полигона в осколок.
	shard->winding = w;
	// [EN] Start with no decals. / [RU] Начать без декалей.
	shard->decals.Clear();
	// [EN] Allocate one edgeHasNeighbour flag per winding point, initially false. / [RU] Выделить флаг edgeHasNeighbour на каждую точку контура, изначально false.
	shard->edgeHasNeighbour.AssureSize( w.GetNumPoints(), false );
	// [EN] Start with no linked neighbours. / [RU] Начать без связанных соседей.
	shard->neighbours.Clear();
	// [EN] Not yet known to be on outer boundary. / [RU] Пока не помечен как внешняя граница.
	shard->atEdge = false;
	// [EN] Append shard to entity's shard list. / [RU] Добавить осколок в список сущности.
	shards.Append( shard );
}

/*
================
idBrittleFracture::RemoveShard
================
*/
/*
================
[EN] idBrittleFracture::RemoveShard: deletes the shard object at index,
     removes it from the shard list and from the shared multi-static physics
     object, then updates clipModel ids of all following shards (shifted down
     by one) so physics clip indices stay consistent. Called by Think when a
     shard's alive time expires; removes debris from the world.
[RU] idBrittleFracture::RemoveShard: удаляет объект осколка по индексу,
     убирает его из списка и из общей мультистатической физики, затем
     обновляет id клип-моделей всех следующих осколков (сдвиг на 1), чтобы
     индексы клипов физики оставались согласованными. Вызывается в Think по
     истечении времени жизни осколка; убирает обломок из мира.
@param index [EN] Index of shard to delete / [RU] Индекс удаляемого осколка
================
*/
void idBrittleFracture::RemoveShard( int index ) {
	// [EN] Local int loop index for renumbering following shards. / [RU] Локальный int для перенумерации следующих осколков.
	int i;

	// [EN] Delete shard object (and its decals already freed). / [RU] Удалить объект осколка (декали уже освобождены).
	delete shards[index];
	// [EN] Remove shard from list. / [RU] Удалить осколок из списка.
	shards.RemoveIndex( index );
	// [EN] Remove matching clip model from static physics object. / [RU] Удалить соответствующую клип-модель из статической физики.
	physicsObj.RemoveIndex( index );

	// [EN] Shift clip ids of all shards after removed index. / [RU] Сдвинуть id клипов всех осколков после удалённого индекса.
	for ( i = index; i < shards.Num(); i++ ) {
		// [EN] Update shard clip model id to new index. / [RU] Обновить id клип-модели осколка на новый индекс.
		shards[i]->clipModel->SetId( i );
	}
}

/*
================
idBrittleFracture::UpdateRenderEntity
================
*/
/*
================
[EN] idBrittleFracture::UpdateRenderEntity: render callback that rebuilds
     the dynamic triangle geometry for all remaining shards and their decals.
     If called without renderView (e.g. model trace) returns false. Skips if
     already updated this game time or not dirty (changed=false). Counts
     triangles (n-2 per winding with n>2) for shards and decals, empties the
     dynamic model, allocates triangle surfaces for fracture material and decal
     material (with back faces when shaders require them). For each shard:
     computes fade alpha (1.0 while attached or before SHARD_FADE_START; then
     linearly to 0 until SHARD_ALIVE_TIME), packs shader color * fade, gets
     world origin/axis of shard clip model, computes surface plane normal and
     tangent basis, triangulates the shard winding as a fan into tris and its
     decal windings into decalTris (positions transformed by origin/axis, UVs
     and basis copied), optionally emits back-face triangles. Marks tangents
     calculated, computes triangle bounds with SIMD, adds two surfaces (id 0
     fractures, id 1 decals) and returns true. Makes broken walls, moving shards
     and bullet-hole decals visible/fading in gameplay.
[RU] idBrittleFracture::UpdateRenderEntity: колбэк рендера, пересобирающий
     динамическую геометрию всех оставшихся осколков и их декалей. Без
     renderView (например, трассировка модели) возвращает false. Пропускает,
     если уже обновлено в это игровое время или нет изменений (changed=false).
     Считает треугольники (n-2 на контур при n>2) для осколков и декалей,
     очищает динамическую модель, выделяет поверхности для материала разлома и
     материала декалей (с обратными сторонами, если требует шейдер). Для
     каждого осколка: считает альфу затухания (1.0 пока прикреплён или до
     SHARD_FADE_START; затем линейно к 0 до SHARD_ALIVE_TIME), упаковывает цвет
     шейдера * fade, берёт мировой origin/axis клип-модели, считает нормаль
     плоскости и касательный базис, триангулирует контур веером в tris, а
     контуры декалей — в decalTris (позиции через origin/axis, UV и базис),
     при необходимости добавляет обратные треугольники. Помечает касательные
     посчитанными, считает bounds через SIMD, добавляет две поверхности (id 0
     разлом, id 1 декали) и возвращает true. Делает видимыми разрушенные стены,
     падающие осколки и отверстия от пуль с затуханием.
@param renderEntity [EN] Render entity whose dynamic model is filled / [RU] Сущность рендера, чья модель заполняется
@param renderView [EN] Current view or NULL for non-view queries / [RU] Текущий вид или NULL для не-видовых запросов
@return [EN] true if geometry was rebuilt, false if skipped / [RU] true если геометрия перестроена, false если пропущено
================
*/
bool idBrittleFracture::UpdateRenderEntity( renderEntity_s *renderEntity, const renderView_t *renderView ) const {
	// [EN] Local ints: loops, winding point count, fade milliseconds, triangle counts. / [RU] Локальные int: индексы, число точек контура, мс затухания, число треугольников.
	int i, j, k, n, msec, numTris, numDecalTris;
	// [EN] Local float: per-shard fade alpha factor. / [RU] Локальный float: коэффициент затухания осколка.
	float fade;
	// [EN] Local packed vertex color with baked fade. / [RU] Локальный упакованный цвет вершин с затуханием.
	dword packedColor;
	// [EN] Local triangle buffers for fracture surface and decal surface. / [RU] Локальные буферы треугольников для поверхности разлома и декалей.
	srfTriangles_t *tris, *decalTris;
	// [EN] Local model surface descriptor added to dynamic model. / [RU] Локальное описание поверхности модели, добавляемой в динамическую модель.
	modelSurface_t surface;
	// [EN] Local vertex pointer for filling triangles. / [RU] Локальный указатель на вершину для заполнения треугольников.
	idDrawVert *v;
	// [EN] Local plane of shard winding. / [RU] Локальная плоскость контура осколка.
	idPlane plane;
	// [EN] Local tangent basis matrix (normal/tangent/bitangent). / [RU] Локальная матрица касательного базиса (нормаль/касательная/бинормаль).
	idMat3 tangents;

	// this may be triggered by a model trace or other non-view related source,
	// to which we should look like an empty model
	// [EN] Existing comments above translated: when called by model trace or other non-view source, look like an empty model; return false. / [RU] Перевод комментариев выше: при вызове трассировкой модели или другим не-видовым источником выглядеть пустой моделью; вернуть false.
	if ( !renderView ) {
		// [EN] Do not generate geometry without a view. / [RU] Не генерировать геометрию без вида.
		return false;
	}

	// don't regenerate it if it is current
	// [EN] Existing comment "don't regenerate it if it is current" translated: skip rebuild if already updated this game time or nothing changed. / [RU] Перевод комментария «don't regenerate it if it is current»: пропустить пересборку, если уже обновлено в это игровое время или нет изменений.
	if ( lastRenderEntityUpdate == gameLocal.time || !changed ) {
		// [EN] Geometry is current: return false. / [RU] Геометрия актуальна: вернуть false.
		return false;
	}

	// [EN] Remember current game time as last render update. / [RU] Запомнить текущее игровое время как время обновления рендера.
	lastRenderEntityUpdate = gameLocal.time;
	// [EN] Clear dirty flag while rebuilding. / [RU] Сбросить флаг изменений при пересборке.
	changed = false;

	// [EN] Count fracture triangles starts at 0. / [RU] Счётчик треугольников разлома начинается с 0.
	numTris = 0;
	// [EN] Count decal triangles starts at 0. / [RU] Счётчик треугольников декалей начинается с 0.
	numDecalTris = 0;
	// [EN] Loop over shards to count required triangles. / [RU] Цикл по осколкам для подсчёта нужных треугольников.
	for ( i = 0; i < shards.Num(); i++ ) {
		// [EN] Number of points in shard winding. / [RU] Число точек контура осколка.
		n = shards[i]->winding.GetNumPoints();
		// [EN] Winding has at least one triangle? / [RU] В контуре есть хотя бы один треугольник?
		if ( n > 2 ) {
			// [EN] Polygon with n points becomes n-2 fan triangles. / [RU] Полигон из n точек даёт n-2 треугольников веера.
			numTris += n - 2;
		}
		// [EN] Loop over decals of shard i. / [RU] Цикл по декалям осколка i.
		for ( k = 0; k < shards[i]->decals.Num(); k++ ) {
			// [EN] Point count of decal winding. / [RU] Число точек контура декали.
			n = shards[i]->decals[k]->GetNumPoints();
			// [EN] Decal has at least one triangle? / [RU] В декали есть хотя бы один треугольник?
			if ( n > 2 ) {
				// [EN] Add decal triangle count. / [RU] Добавить число треугольников декали.
				numDecalTris += n - 2;
			}
		}
	}

	// FIXME: re-use model surfaces
	// [EN] Existing FIXME "re-use model surfaces" translated; clear dynamic render model before re-adding surfaces. / [RU] Перевод FIXME «re-use model surfaces»; очистить динамическую модель перед повторным добавлением поверхностей.
	renderEntity->hModel->InitEmpty( brittleFracture_SnapshotName );

	// allocate triangle surfaces for the fractures and decals
	// [EN] Existing comment "allocate triangle surfaces for the fractures and decals" translated; allocate fracture triangle buffer (3 indices/tri, double if back sides needed). / [RU] Перевод комментария «allocate triangle surfaces for the fractures and decals»; выделить буфер треугольников разлома (3 индекса/треуг., вдвое больше при обратных сторонах).
	tris = renderEntity->hModel->AllocSurfaceTriangles( numTris * 3, material->ShouldCreateBackSides() ? numTris * 6 : numTris * 3 );
	// [EN] Allocate decal triangle buffer with same back-side rule for decal material. / [RU] Выделить буфер треугольников декалей с тем же правилом обратных сторон.
	decalTris = renderEntity->hModel->AllocSurfaceTriangles( numDecalTris * 3, decalMaterial->ShouldCreateBackSides() ? numDecalTris * 6 : numDecalTris * 3 );

	// [EN] Loop over shards to emit geometry. / [RU] Цикл по осколкам для генерации геометрии.
	for ( i = 0; i < shards.Num(); i++ ) {
		// [EN] World origin of shard's clip model. / [RU] Мировой origin клип-модели осколка.
		const idVec3 &origin = shards[i]->clipModel->GetOrigin();
		// [EN] World orientation matrix of shard's clip model. / [RU] Мировая матрица ориентации клип-модели осколка.
		const idMat3 &axis = shards[i]->clipModel->GetAxis();

		// [EN] Fully opaque by default. / [RU] По умолчанию полностью непрозрачный.
		fade = 1.0f;
		// [EN] Shard has been dropped? / [RU] Осколок уже упал?
		if ( shards[i]->droppedTime >= 0 ) {
			// [EN] Milliseconds since fade start (drop time + SHARD_FADE_START). / [RU] Миллисекунды с начала затухания (время падения + SHARD_FADE_START).
			msec = gameLocal.time - shards[i]->droppedTime - SHARD_FADE_START;
			// [EN] Fade already started? / [RU] Затухание уже началось?
			if ( msec > 0 ) {
				// [EN] Linear fade from 1 at SHARD_FADE_START to 0 at SHARD_ALIVE_TIME. / [RU] Линейное затухание от 1 при SHARD_FADE_START до 0 при SHARD_ALIVE_TIME.
				fade = 1.0f - (float) msec / ( SHARD_ALIVE_TIME - SHARD_FADE_START );
			}
		}
		// [EN] Start packing RGBA vertex color: red channel * fade. / [RU] Начать упаковку RGBA-цвета: красный канал * fade.
		packedColor = PackColor( idVec4( renderEntity->shaderParms[ SHADERPARM_RED ] * fade,
										// [EN] Green channel * fade in packed color. / [RU] Зелёный канал * fade в упакованном цвете.
										renderEntity->shaderParms[ SHADERPARM_GREEN ] * fade,
										// [EN] Blue channel * fade in packed color. / [RU] Синий канал * fade в упакованном цвете.
                                        renderEntity->shaderParms[ SHADERPARM_BLUE ] * fade,
										// [EN] Alpha = fade in packed color. / [RU] Альфа = fade в упакованном цвете.
										fade ) );

		// [EN] Reference to shard polygon winding. / [RU] Ссылка на контур полигона осколка.
		const idWinding &winding = shards[i]->winding;

		// [EN] Extract shard winding plane (normal + distance). / [RU] Получить плоскость контура осколка (нормаль + расстояние).
		winding.GetPlane( plane );
		// [EN] Build tangent matrix from plane normal transformed into shard axis space. / [RU] Построить касательную матрицу из нормали плоскости в осях осколка.
		tangents = ( plane.Normal() * axis ).ToMat3();

		// [EN] Triangulate shard winding as a fan starting at vertex 0. / [RU] Триангулировать контур осколка веером от вершины 0.
		for ( j = 2; j < winding.GetNumPoints(); j++ ) {

			// [EN] Take next free vertex slot in fracture triangle buffer (vertex 0 of fan tri). / [RU] Взять следующую свободную вершину буфера разлома (вершина 0 веера).
			v = &tris->verts[tris->numVerts++];
			// [EN] Zero-initialize vertex fields. / [RU] Обнулить поля вершины.
			v->Clear();
			// [EN] World position of winding vertex 0. / [RU] Мировая позиция вершины 0 контура.
			v->xyz = origin + winding[0].ToVec3() * axis;
			// [EN] Texture U coordinate from winding vertex 0. / [RU] Текстурная координата U вершины 0.
			v->st[0] = winding[0].s;
			// [EN] Texture V coordinate from winding vertex 0. / [RU] Текстурная координата V вершины 0.
			v->st[1] = winding[0].t;
			// [EN] Vertex normal from tangent basis axis 0. / [RU] Нормаль вершины из оси 0 касательного базиса.
			v->normal = tangents[0];
			// [EN] Vertex tangent from basis axis 1. / [RU] Касательная вершины из оси 1 базиса.
			v->tangents[0] = tangents[1];
			// [EN] Vertex bitangent from basis axis 2. / [RU] Бинормаль вершины из оси 2 базиса.
			v->tangents[1] = tangents[2];
			// [EN] Apply packed fade color to vertex. / [RU] Применить упакованный цвет затухания к вершине.
			v->SetColor( packedColor );

			// [EN] Take next vertex slot for winding vertex j-1. / [RU] Взять следующую вершину для точки j-1 контура.
			v = &tris->verts[tris->numVerts++];
			// [EN] Clear vertex fields. / [RU] Очистить поля вершины.
			v->Clear();
			// [EN] World position of winding vertex j-1. / [RU] Мировая позиция вершины j-1 контура.
			v->xyz = origin + winding[j-1].ToVec3() * axis;
			// [EN] Texture U from vertex j-1. / [RU] Текстурная U вершины j-1.
			v->st[0] = winding[j-1].s;
			// [EN] Texture V from vertex j-1. / [RU] Текстурная V вершины j-1.
			v->st[1] = winding[j-1].t;
			// [EN] Same normal for all fan vertices. / [RU] Та же нормаль для всех вершин веера.
			v->normal = tangents[0];
			// [EN] Same tangent. / [RU] Та же касательная.
			v->tangents[0] = tangents[1];
			// [EN] Same bitangent. / [RU] Та же бинормаль.
			v->tangents[1] = tangents[2];
			// [EN] Apply packed fade color. / [RU] Применить упакованный цвет затухания.
			v->SetColor( packedColor );

			// [EN] Take next vertex slot for winding vertex j. / [RU] Взять следующую вершину для точки j контура.
			v = &tris->verts[tris->numVerts++];
			// [EN] Clear vertex fields. / [RU] Очистить поля вершины.
			v->Clear();
			// [EN] World position of winding vertex j. / [RU] Мировая позиция вершины j контура.
			v->xyz = origin + winding[j].ToVec3() * axis;
			// [EN] Texture U from vertex j. / [RU] Текстурная U вершины j.
			v->st[0] = winding[j].s;
			// [EN] Texture V from vertex j. / [RU] Текстурная V вершины j.
			v->st[1] = winding[j].t;
			// [EN] Same normal. / [RU] Та же нормаль.
			v->normal = tangents[0];
			// [EN] Same tangent. / [RU] Та же касательная.
			v->tangents[0] = tangents[1];
			// [EN] Same bitangent. / [RU] Та же бинормаль.
			v->tangents[1] = tangents[2];
			// [EN] Apply packed fade color. / [RU] Применить упакованный цвет затухания.
			v->SetColor( packedColor );

			// [EN] Front-face index 0 = first vertex of triangle (numVerts-3). / [RU] Индекс 0 лицевой стороны = первая вершина треугольника (numVerts-3).
			tris->indexes[tris->numIndexes++] = tris->numVerts - 3;
			// [EN] Front-face index 1 = second vertex (numVerts-2). / [RU] Индекс 1 лицевой стороны = вторая вершина (numVerts-2).
			tris->indexes[tris->numIndexes++] = tris->numVerts - 2;
			// [EN] Front-face index 2 = third vertex (numVerts-1). / [RU] Индекс 2 лицевой стороны = третья вершина (numVerts-1).
			tris->indexes[tris->numIndexes++] = tris->numVerts - 1;

			// [EN] Material needs visible back sides? / [RU] Материалу нужны видимые обратные стороны?
			if ( material->ShouldCreateBackSides() ) {

				// [EN] Back-face index order: vertex 2 first. / [RU] Порядок обратной стороны: сначала вершина 2.
				tris->indexes[tris->numIndexes++] = tris->numVerts - 2;
				// [EN] Back-face index: vertex 1. / [RU] Индекс обратной стороны: вершина 1.
				tris->indexes[tris->numIndexes++] = tris->numVerts - 3;
				// [EN] Back-face index: vertex 3. / [RU] Индекс обратной стороны: вершина 3.
				tris->indexes[tris->numIndexes++] = tris->numVerts - 1;
			}
		}

		// [EN] Loop over decals of shard i. / [RU] Цикл по декалям осколка i.
		for ( k = 0; k < shards[i]->decals.Num(); k++ ) {
			// [EN] Reference to decal winding. / [RU] Ссылка на контур декали.
			const idWinding &decalWinding = *shards[i]->decals[k];

			// [EN] Triangulate decal winding as a fan. / [RU] Триангулировать контур декали веером.
			for ( j = 2; j < decalWinding.GetNumPoints(); j++ ) {

				// [EN] Next vertex slot in decal triangle buffer (vertex 0 of fan tri). / [RU] Следующая вершина буфера декалей (вершина 0 веера).
				v = &decalTris->verts[decalTris->numVerts++];
				// [EN] Clear vertex fields. / [RU] Очистить поля вершины.
				v->Clear();
				// [EN] World position of decal vertex 0. / [RU] Мировая позиция вершины 0 декали.
				v->xyz = origin + decalWinding[0].ToVec3() * axis;
				// [EN] Decal texture U of vertex 0. / [RU] Текстурная U вершины 0 декали.
				v->st[0] = decalWinding[0].s;
				// [EN] Decal texture V of vertex 0. / [RU] Текстурная V вершины 0 декали.
				v->st[1] = decalWinding[0].t;
				// [EN] Decal vertex normal from tangent basis. / [RU] Нормаль вершины декали из касательного базиса.
				v->normal = tangents[0];
				// [EN] Decal tangent from basis. / [RU] Касательная декали из базиса.
				v->tangents[0] = tangents[1];
				// [EN] Decal bitangent from basis. / [RU] Бинормаль декали из базиса.
				v->tangents[1] = tangents[2];
				// [EN] Apply shard fade color to decal vertex. / [RU] Применить цвет затухания осколка к вершине декали.
				v->SetColor( packedColor );

				// [EN] Next decal vertex slot for decal vertex j-1. / [RU] Следующая вершина декали для точки j-1.
				v = &decalTris->verts[decalTris->numVerts++];
				// [EN] Clear fields. / [RU] Очистить поля.
				v->Clear();
				// [EN] World position of decal vertex j-1. / [RU] Мировая позиция вершины j-1 декали.
				v->xyz = origin + decalWinding[j-1].ToVec3() * axis;
				// [EN] Decal texture U of vertex j-1. / [RU] Текстурная U вершины j-1 декали.
				v->st[0] = decalWinding[j-1].s;
				// [EN] Decal texture V of vertex j-1. / [RU] Текстурная V вершины j-1 декали.
				v->st[1] = decalWinding[j-1].t;
				// [EN] Same decal normal. / [RU] Та же нормаль декали.
				v->normal = tangents[0];
				// [EN] Same decal tangent. / [RU] Та же касательная декали.
				v->tangents[0] = tangents[1];
				// [EN] Same decal bitangent. / [RU] Та же бинормаль декали.
				v->tangents[1] = tangents[2];
				// [EN] Apply fade color. / [RU] Применить цвет затухания.
				v->SetColor( packedColor );

				// [EN] Next decal vertex slot for decal vertex j. / [RU] Следующая вершина декали для точки j.
				v = &decalTris->verts[decalTris->numVerts++];
				// [EN] Clear fields. / [RU] Очистить поля.
				v->Clear();
				// [EN] World position of decal vertex j. / [RU] Мировая позиция вершины j декали.
				v->xyz = origin + decalWinding[j].ToVec3() * axis;
				// [EN] Decal texture U of vertex j. / [RU] Текстурная U вершины j декали.
				v->st[0] = decalWinding[j].s;
				// [EN] Decal texture V of vertex j. / [RU] Текстурная V вершины j декали.
				v->st[1] = decalWinding[j].t;
				// [EN] Same decal normal. / [RU] Та же нормаль декали.
				v->normal = tangents[0];
				// [EN] Same decal tangent. / [RU] Та же касательная декали.
				v->tangents[0] = tangents[1];
				// [EN] Same decal bitangent. / [RU] Та же бинормаль декали.
				v->tangents[1] = tangents[2];
				// [EN] Apply fade color. / [RU] Применить цвет затухания.
				v->SetColor( packedColor );

				// [EN] Decal front-face index 0. / [RU] Индекс 0 лицевой стороны декали.
				decalTris->indexes[decalTris->numIndexes++] = decalTris->numVerts - 3;
				// [EN] Decal front-face index 1. / [RU] Индекс 1 лицевой стороны декали.
				decalTris->indexes[decalTris->numIndexes++] = decalTris->numVerts - 2;
				// [EN] Decal front-face index 2. / [RU] Индекс 2 лицевой стороны декали.
				decalTris->indexes[decalTris->numIndexes++] = decalTris->numVerts - 1;

				// [EN] Decal material needs visible back sides? / [RU] Материалу декалей нужны видимые обратные стороны?
				if ( decalMaterial->ShouldCreateBackSides() ) {

					// [EN] Decal back-face index 0 (vertex 2). / [RU] Индекс 0 обратной стороны декали (вершина 2).
					decalTris->indexes[decalTris->numIndexes++] = decalTris->numVerts - 2;
					// [EN] Decal back-face index 1 (vertex 1). / [RU] Индекс 1 обратной стороны декали (вершина 1).
					decalTris->indexes[decalTris->numIndexes++] = decalTris->numVerts - 3;
					// [EN] Decal back-face index 2 (vertex 3). / [RU] Индекс 2 обратной стороны декали (вершина 3).
					decalTris->indexes[decalTris->numIndexes++] = decalTris->numVerts - 1;
				}
			}
		}
	}

	// [EN] Tangent basis already computed for fracture vertices. / [RU] Касательный базис уже вычислен для вершин разлома.
	tris->tangentsCalculated = true;
	// [EN] Tangent basis already computed for decal vertices. / [RU] Касательный базис уже вычислен для вершин декалей.
	decalTris->tangentsCalculated = true;

	// [EN] Compute min/max bounds of fracture triangle vertices. / [RU] Вычислить min/max границы вершин треугольников разлома.
	SIMDProcessor->MinMax( tris->bounds[0], tris->bounds[1], tris->verts, tris->numVerts );
	// [EN] Compute min/max bounds of decal triangle vertices. / [RU] Вычислить min/max границы вершин треугольников декалей.
	SIMDProcessor->MinMax( decalTris->bounds[0], decalTris->bounds[1], decalTris->verts, decalTris->numVerts );

	// [EN] Clear surface descriptor before filling fracture surface. / [RU] Очистить описание поверхности перед заполнением поверхности разлома.
	memset( &surface, 0, sizeof( surface ) );
	// [EN] Fracture surface uses intact wall material. / [RU] Поверхность разлома использует материал стены.
	surface.shader = material;
	// [EN] Fracture surface id = 0. / [RU] Id поверхности разлома = 0.
	surface.id = 0;
	// [EN] Fracture surface uses generated tris buffer. / [RU] Поверхность разлома использует буфер tris.
	surface.geometry = tris;
	// [EN] Append fracture surface to dynamic render model. / [RU] Добавить поверхность разлома в динамическую модель.
	renderEntity->hModel->AddSurface( surface );

	// [EN] Clear surface descriptor before decal surface. / [RU] Очистить описание перед поверхностью декалей.
	memset( &surface, 0, sizeof( surface ) );
	// [EN] Decal surface uses decal material. / [RU] Поверхность декалей использует decalMaterial.
	surface.shader = decalMaterial;
	// [EN] Decal surface id = 1. / [RU] Id поверхности декалей = 1.
	surface.id = 1;
	// [EN] Decal surface uses generated decalTris buffer. / [RU] Поверхность декалей использует буфер decalTris.
	surface.geometry = decalTris;
	// [EN] Append decal surface to dynamic render model. / [RU] Добавить поверхность декалей в динамическую модель.
	renderEntity->hModel->AddSurface( surface );

	// [EN] Geometry rebuilt: report change to renderer. / [RU] Геометрия перестроена: сообщить рендереру об изменении.
	return true;
}

/*
================
idBrittleFracture::ModelCallback
================
*/
/*
================
[EN] idBrittleFracture::ModelCallback: static render callback bridging the
     renderer with the entity. Resolves the entity from
     renderEntity->entityNum in gameLocal.entities, raises a fatal error if
     missing, then forwards to ent->UpdateRenderEntity(renderEntity,
     renderView) so generated shard/decals geometry is rebuilt on demand.
[RU] idBrittleFracture::ModelCallback: статический колбэк рендера, связывающий
     рендерер с сущностью. Находит сущность по renderEntity->entityNum в
     gameLocal.entities, при отсутствии — фатальная ошибка, затем вызывает
     ent->UpdateRenderEntity(renderEntity, renderView) для пересборки геометрии
     осколков/декалей по запросу.
@param renderEntity [EN] Render entity data / [RU] Данные сущности рендера
@param renderView [EN] Current view / [RU] Текущий вид
@return [EN] Result of UpdateRenderEntity / [RU] Результат UpdateRenderEntity
================
*/
bool idBrittleFracture::ModelCallback( renderEntity_s *renderEntity, const renderView_t *renderView ) {
	// [EN] Local pointer: resolved brittle fracture entity. / [RU] Локальный указатель: найденная сущность idBrittleFracture.
	const idBrittleFracture *ent;

	// [EN] Resolve entity from global entity slot referenced by render entity. / [RU] Получить сущность из глобального слота, указанного в renderEntity.
	ent = static_cast<idBrittleFracture *>(gameLocal.entities[ renderEntity->entityNum ]);
	// [EN] Entity missing? / [RU] Сущность отсутствует?
	if ( !ent ) {
		// [EN] Fatal error: callback invoked with NULL game entity. / [RU] Фатальная ошибка: колбэк вызван без сущности игры.
		gameLocal.Error( "idBrittleFracture::ModelCallback: callback with NULL game entity" );
	}

	// [EN] Delegate geometry rebuild to entity and return its result. / [RU] Передать пересборку геометрии сущности и вернуть результат.
	return ent->UpdateRenderEntity( renderEntity, renderView );
}

/*
================
idBrittleFracture::Present
================
*/
/*
================
[EN] idBrittleFracture::Present: sends the current bounds/render entity to
     the render world when TH_UPDATEVISUALS is set. Clears TH_UPDATEVISUALS,
     copies world bounds, zeros render origin, sets identity axis, forces a
     render update (bounds/origin/axis may be unchanged while the generated
     mesh changed), adds or updates the render entity definition, and marks
     changed=true so UpdateRenderEntity rebuilds geometry. Makes shard motion,
     fading and decals visible in gameplay.
[RU] idBrittleFracture::Present: отправляет текущие bounds и render entity в
     мир рендера при активном TH_UPDATEVISUALS. Снимает TH_UPDATEVISUALS,
     копирует границы, обнуляет origin рендера, ставит единичную ось, форсирует
     обновление рендера (bounds/origin/axis могут не меняться, а сетка уже
     другая), добавляет или обновляет описание сущности рендера и помечает
     changed=true, чтобы UpdateRenderEntity пересобрал геометрию. Делает видимыми
     движение осколков, затухание и декали в игре.
================
*/
void idBrittleFracture::Present() {

	// don't present to the renderer if the entity hasn't changed
	// [EN] Existing comment "don't present to the renderer if the entity hasn't changed" translated: skip when visuals need no update. / [RU] Перевод комментария «don't present to the renderer if the entity hasn't changed»: пропустить, если визуал не требует обновления.
	if ( !( thinkFlags & TH_UPDATEVISUALS ) ) {
		// [EN] Nothing to present: return. / [RU] Нечего показывать: выйти.
		return;
	}
	// [EN] Clear visual-update flag after present. / [RU] Снять флаг обновления визуала после отправки.
	BecomeInactive( TH_UPDATEVISUALS );

	// [EN] Copy current world bounds to render entity. / [RU] Скопировать текущие границы в renderEntity.
	renderEntity.bounds = bounds;
	// [EN] Generated geometry already in world coordinates: render origin zero. / [RU] Геометрия уже в мировых координатах: origin рендера ноль.
	renderEntity.origin.Zero();
	// [EN] Render axis identity. / [RU] Ось рендера единичная.
	renderEntity.axis.Identity();

	// force an update because the bounds/origin/axis may stay the same while the model changes
	// [EN] Existing comment above translated: force render update because bounds/origin/axis may stay same while mesh changes. / [RU] Перевод комментария выше: форсировать обновление рендера, т.к. bounds/origin/axis могут не меняться при изменении сетки.
	renderEntity.forceUpdate = true;

	// add to refresh list
	// [EN] Existing comment "add to refresh list" translated: first present adds entity def, later ones update it. / [RU] Перевод комментария «add to refresh list»: первый Present добавляет сущность, последующие её обновляют.
	if ( modelDefHandle == -1 ) {
		// [EN] Register render entity in render world and remember handle. / [RU] Зарегистрировать renderEntity в мире рендера и запомнить хэндл.
		modelDefHandle = gameRenderWorld->AddEntityDef( &renderEntity );
	// [EN] Entity already registered: update existing definition. / [RU] Сущность уже зарегистрирована: обновить существующее описание.
	} else {
		// [EN] Update render entity data at handle. / [RU] Обновить данные renderEntity по хэндлу.
		gameRenderWorld->UpdateEntityDef( modelDefHandle, &renderEntity );
	}

	// [EN] Mark geometry dirty so render callback rebuilds it. / [RU] Пометить геометрию изменённой для пересборки в колбэке рендера.
	changed = true;
}

/*
================
idBrittleFracture::Think
================
*/
/*
================
[EN] idBrittleFracture::Think: per-frame update. First removes shards older
     than SHARD_ALIVE_TIME (RemoveShard, adjusting loop index) and sets fading
     if any dropped shard exists. If no shards remain, posts EV_Remove at 0 ms
     and returns. While TH_PHYSICS is active, evaluates rigid-body physics for
     every dropped shard between previousTime and time; if all are at rest,
     clears TH_PHYSICS, else keeps it active. Recomputes world bounds from all
     shard clip models when something moved or bounds were empty. Activates
     TH_UPDATEVISUALS|TH_THINK while any shard is fading, otherwise clears
     TH_THINK. Finally runs RunPhysics and Present. Drives debris movement,
     fading, bounds updates and cleanup in gameplay.
[RU] idBrittleFracture::Think: покадровое обновление. Сначала удаляет осколки
     старше SHARD_ALIVE_TIME (RemoveShard с коррекцией индекса) и ставит
     fading, если есть упавшие осколки. Если осколков не осталось — ставит
     EV_Remove через 0 мс и выходит. Пока активен TH_PHYSICS, считает физику
     каждого упавшего осколка между previousTime и time; если все остановились,
     снимает TH_PHYSICS, иначе оставляет. Пересчитывает мировые bounds по
     клип-моделям осколков, если что-то двигалось или bounds были пусты.
     Включает TH_UPDATEVISUALS|TH_THINK, пока осколки затухают, иначе снимает
     TH_THINK. В конце вызывает RunPhysics и Present. Управляет движением
     обломков, затуханием, границами и очисткой в игре.
================
*/
void idBrittleFracture::Think( void ) {
	// [EN] Local ints: loop index, physics step start/end times, shard drop time. / [RU] Локальные int: индекс цикла, время начала/конца шага физики, время падения осколка.
	int i, startTime, endTime, droppedTime;
	// [EN] Local pointer: current shard in physics loop. / [RU] Локальный указатель: текущий осколок в цикле физики.
	shard_t *shard;
	// [EN] Local bools: whether all shards are at rest and whether any shard is fading. / [RU] Локальные bool: все ли осколки в покое и есть ли затухающие осколки.
	bool atRest = true, fading = false;

	// remove overdue shards
	// [EN] Existing comment "remove overdue shards" translated: iterate shards and remove expired dropped ones. / [RU] Перевод комментария «remove overdue shards»: перебрать осколки и удалить просроченные упавшие.
	for ( i = 0; i < shards.Num(); i++ ) {
		// [EN] Read shard drop timestamp (-1 = attached). / [RU] Прочитать время падения осколка (-1 = прикреплён).
		droppedTime = shards[i]->droppedTime;
		// [EN] Shard has been dropped? / [RU] Осколок уже падал?
		if ( droppedTime != -1 ) {
			// [EN] Dropped shard exceeded total alive time? / [RU] Упавший осколок превысил полное время жизни?
			if ( gameLocal.time - droppedTime > SHARD_ALIVE_TIME ) {
				// [EN] Delete expired shard at index i. / [RU] Удалить истёкший осколок по индексу i.
				RemoveShard( i );
				// [EN] Decrement index because next shard shifted into i. / [RU] Уменьшить индекс, т.к. следующий осколок сдвинулся на i.
				i--;
			}
			// [EN] At least one dropped shard exists: visual fading active. / [RU] Есть хотя бы один упавший осколок: затухание активно.
			fading = true;
		}
	}

	// remove the entity when nothing is visible
	// [EN] Existing comment "remove the entity when nothing is visible" translated: no shards left -> schedule removal. / [RU] Перевод комментария «remove the entity when nothing is visible»: осколков нет -> запланировать удаление.
	if ( !shards.Num() ) {
		// [EN] Remove empty fracture entity next event tick. / [RU] Удалить пустую сущность на следующем тике событий.
		PostEventMS( &EV_Remove, 0 );
		// [EN] Return after scheduling removal. / [RU] Выйти после планирования удаления.
		return;
	}

	// [EN] Physics update currently enabled? / [RU] Обновление физики включено?
	if ( thinkFlags & TH_PHYSICS ) {

		// [EN] Start time of physics step = previous frame game time. / [RU] Время начала шага физики = предыдущий кадр.
		startTime = gameLocal.previousTime;
		// [EN] End time of physics step = current game time. / [RU] Время конца шага физики = текущее игровое время.
		endTime = gameLocal.time;

		// run physics on shards
		// [EN] Existing comment "run physics on shards" translated: step each dropped shard's rigid body. / [RU] Перевод комментария «run physics on shards»: продвинуть физику каждого упавшего осколка.
		for ( i = 0; i < shards.Num(); i++ ) {
			// [EN] Current shard pointer. / [RU] Указатель на текущий осколок.
			shard = shards[i];

			// [EN] Skip attached (non-dropped) shards. / [RU] Пропустить прикреплённые (не упавшие) осколки.
			if ( shard->droppedTime == -1 ) {
				// [EN] Continue with next shard. / [RU] Перейти к следующему осколку.
				continue;
			}

			// [EN] Evaluate shard rigid-body physics over elapsed frame. / [RU] Выполнить шаг физики твёрдого тела осколка за кадр.
			shard->physicsObj.Evaluate( endTime - startTime, endTime );

			// [EN] Shard still moving? / [RU] Осколок ещё движется?
			if ( !shard->physicsObj.IsAtRest() ) {
				// [EN] Mark that at least one shard moves. / [RU] Отметить, что хотя бы один осколок движется.
				atRest = false;
			}
		}

		// [EN] All dropped shards at rest? / [RU] Все упавшие осколки остановились?
		if ( atRest ) {
			// [EN] Stop physics updates for this entity. / [RU] Прекратить обновление физики сущности.
			BecomeInactive( TH_PHYSICS );
		// [EN] Some shards still moving. / [RU] Некоторые осколки ещё движутся.
		} else {
			// [EN] Keep physics updates active. / [RU] Оставить обновление физики активным.
			BecomeActive( TH_PHYSICS );
		}
	}

	// [EN] Something moved or bounds empty? Recompute bounds. / [RU] Что-то двигалось или bounds пусты? Пересчитать границы.
	if ( !atRest || bounds.IsCleared() ) {
		// [EN] Clear bounds before accumulating. / [RU] Очистить bounds перед накоплением.
		bounds.Clear();
		// [EN] Loop over shards to union their absolute bounds. / [RU] Цикл по осколкам для объединения абсолютных границ.
		for ( i = 0; i < shards.Num(); i++ ) {
			// [EN] Add shard clip model world bounds to entity bounds. / [RU] Добавить мировые границы клип-модели осколка в bounds сущности.
			bounds.AddBounds( shards[i]->clipModel->GetAbsBounds() );
		}
	}

	// [EN] Any shard fading out? / [RU] Есть затухающие осколки?
	if ( fading ) {
		// [EN] Keep thinking and visual updates while shards fade. / [RU] Продолжать обновление и визуал, пока осколки затухают.
		BecomeActive( TH_UPDATEVISUALS | TH_THINK );
	// [EN] No fading needed. / [RU] Затухание не требуется.
	} else {
		// [EN] Stop continuous TH_THINK when nothing fades. / [RU] Снять TH_THINK, когда ничего не затухает.
		BecomeInactive( TH_THINK );
	}

	// [EN] Run entity physics (shared static/rigid bodies). / [RU] Выполнить физику сущности (общая статика/твёрдые тела).
	RunPhysics();
	// [EN] Send updated visuals/bounds to renderer. / [RU] Отправить обновлённый визуал/границы рендереру.
	Present();
}

/*
================
idBrittleFracture::ApplyImpulse
================
*/
/*
================
[EN] idBrittleFracture::ApplyImpulse: physics impulse callback. Ignores
     invalid shard ids. If shard id is already dropped, forwards impulse to
     its rigid-body physics; otherwise, if wall health <= 0 and fracture is
     not disabled, calls Shatter at point with impulse (a physical hit can
     break an already dead wall further). Affects how broken walls react to
     impacts/explosions.
[RU] idBrittleFracture::ApplyImpulse: колбэк импульса физики. Игнорирует
     неверный id осколка. Если осколок уже упал, передаёт импульс его физике
     твёрдого тела; иначе, если health <= 0 и разрушение разрешено, вызывает
     Shatter в точке с импульсом (удар может дополнительно разрушить уже
     «мёртвую» стену). Влияет на реакцию разрушенной стены на удары/взрывы.
@param ent [EN] Entity applying impulse / [RU] Сущность, применившая импульс
@param id [EN] Shard index / [RU] Индекс осколка
@param point [EN] World point of impact / [RU] Точка удара в мире
@param impulse [EN] Impulse vector / [RU] Вектор импульса
================
*/
void idBrittleFracture::ApplyImpulse( idEntity *ent, int id, const idVec3 &point, const idVec3 &impulse ) {

	// [EN] Shard id outside valid range? / [RU] Индекс осколка вне диапазона?
	if ( id < 0 || id >= shards.Num() ) {
		// [EN] Ignore invalid shard id. / [RU] Игнорировать неверный индекс.
		return;
	}

	// [EN] Shard already dropped? / [RU] Осколок уже упал?
	if ( shards[id]->droppedTime != -1 ) {
		// [EN] Apply impulse to dropped shard physics at point. / [RU] Применить импульс к физике упавшего осколка в точке.
		shards[id]->physicsObj.ApplyImpulse( 0, point, impulse );
	// [EN] Attached shard on a dead wall with fracture enabled? / [RU] Прикреплённый осколок мёртвой стены с разрешённым разрушением?
	} else if ( health <= 0 && !disableFracture ) {
		// [EN] Shatter wall around point with impulse. / [RU] Расколоть стену вокруг точки с импульсом.
		Shatter( point, impulse, gameLocal.time );
	}
}

/*
================
idBrittleFracture::AddForce
================
*/
/*
================
[EN] idBrittleFracture::AddForce: physics force callback. Ignores invalid
     shard ids. For a dropped shard forwards force to its rigid-body physics;
     for an attached shard on a wall with health <= 0 and fracture enabled,
     triggers Shatter with the force vector. Affects debris motion and
     breaking of destroyed walls under continuous forces.
[RU] idBrittleFracture::AddForce: колбэк силы физики. Игнорирует неверный id
     осколка. Для упавшего осколка передаёт силу его физике; для прикреплённого
     осколка стены с health <= 0 и разрешённым разрушением запускает Shatter с
     вектором силы. Влияет на движение обломков и разрушение стены под силами.
@param ent [EN] Entity applying force / [RU] Сущность, применившая силу
@param id [EN] Shard index / [RU] Индекс осколка
@param point [EN] World point of force / [RU] Точка приложения силы
@param force [EN] Force vector / [RU] Вектор силы
================
*/
void idBrittleFracture::AddForce( idEntity *ent, int id, const idVec3 &point, const idVec3 &force ) {

	// [EN] Invalid shard id? / [RU] Неверный индекс осколка?
	if ( id < 0 || id >= shards.Num() ) {
		// [EN] Ignore invalid shard id. / [RU] Игнорировать неверный индекс.
		return;
	}

	// [EN] Dropped shard? / [RU] Осколок упал?
	if ( shards[id]->droppedTime != -1 ) {
		// [EN] Apply force to dropped shard physics. / [RU] Применить силу к физике упавшего осколка.
		shards[id]->physicsObj.AddForce( 0, point, force );
	// [EN] Attached shard on dead wall with fracture enabled? / [RU] Прикреплённый осколок мёртвой стены с разрешённым разрушением?
	} else if ( health <= 0 && !disableFracture ) {
		// [EN] Shatter wall using force as impulse. / [RU] Расколоть стену, используя силу как импульс.
		Shatter( point, force, gameLocal.time );
	}
}

/*
================
idBrittleFracture::ProjectDecal
================
*/
/*
================
[EN] idBrittleFracture::ProjectDecal: adds a decal polygon around world point
     oriented by dir and sized by decalSize. On server broadcasts
     EVENT_PROJECT_DECAL with point/dir floats to clients. If event time is
     >= current game time, chooses and plays sound: "snd_shatter" from the
     damageDef's entityDef, or fallback "snd_bullethole". Builds a random
     rotated tangent basis around -dir, computes texture projection planes
     textureAxis[0/1] mapping world space into 0..1 decal UV space, then for
     each shard transforms its winding vertices, computes UVs and clipping sign
     bits; skips shards fully outside the decal square; otherwise allocates a
     decal winding copying shard vertex positions and computed UVs into
     shards[i]->decals. Marks TH_UPDATEVISUALS so Present/UpdateRenderEntity
     draws the new decal. Visible bullet holes/scorch damage; server + clients.
[RU] idBrittleFracture::ProjectDecal: добавляет полигон декали вокруг мировой
     точки с ориентацией dir и размером decalSize. На сервере рассылает
     клиентам EVENT_PROJECT_DECAL с координатами point/dir. Если время события
     >= текущего игрового, выбирает и играет звук: "snd_shatter" из entityDef
     damageDef или запасной "snd_bullethole". Строит случайный повернутый
     касательный базис вокруг -dir, вычисляет плоскости текстурной проекции
     textureAxis[0/1], отображающие мир в UV 0..1, затем для каждого осколка
     переводит вершины контура, считает UV и биты отсечения; пропускает
     осколки целиком вне квадрата декали; иначе создаёт контур декали с
     позициями вершин и UV и добавляет в shards[i]->decals. Ставит
     TH_UPDATEVISUALS, чтобы Present/UpdateRenderEntity нарисовал декаль.
     Видимые отверстия/подпалины; сервер + клиенты.
@param point [EN] World hit point / [RU] Мировая точка попадания
@param dir [EN] Surface normal / decal axis / [RU] Нормаль поверхности / ось декали
@param time [EN] Hit/event game time / [RU] Игровое время попадания/события
@param damageDefName [EN] Damage definition name for sound selection, or NULL / [RU] Имя damage-определения для звука или NULL
================
*/
void idBrittleFracture::ProjectDecal( const idVec3 &point, const idVec3 &dir, const int time, const char *damageDefName ) {
	// [EN] Local ints: loops, per-vertex sign bits and accumulated clip bits. / [RU] Локальные int: индексы, биты знаков вершин и накопленные биты отсечения.
	int i, j, bits, clipBits;
	// [EN] Local floats: random angle and its cosine/sine. / [RU] Локальные float: случайный угол и его косинус/синус.
	float a, c, s;
	// [EN] Local array: decal UV coordinates for each winding point. / [RU] Локальный массив: UV-координаты декали для каждой точки контура.
	idVec2 st[MAX_POINTS_ON_WINDING];
	// [EN] Local vector: shard clip model world origin. / [RU] Локальный вектор: мировой origin клип-модели осколка.
	idVec3 origin;
	// [EN] Local matrices: shard orientation and temporary tangent axes. / [RU] Локальные матрицы: ориентация осколка и временные оси.
	idMat3 axis, axistemp;
	// [EN] Local planes: texture projection axes mapping world to decal UV. / [RU] Локальные плоскости: оси текстурной проекции мира в UV декали.
	idPlane textureAxis[2];

	// [EN] Server should replicate decal event to clients? / [RU] Сервер должен разослать событие декали клиентам?
	if ( gameLocal.isServer ) {
		// [EN] Local network event message. / [RU] Локальное сетевое сообщение события.
		idBitMsg	msg;
		// [EN] Local byte buffer for event payload. / [RU] Локальный байтовый буфер данных события.
		byte		msgBuf[MAX_EVENT_PARAM_SIZE];

		// [EN] Initialize event message over local buffer. / [RU] Инициализировать сообщение поверх локального буфера.
		msg.Init( msgBuf, sizeof( msgBuf ) );
		// [EN] Begin writing payload bits. / [RU] Начать запись данных сообщения.
		msg.BeginWriting();
		// [EN] Write hit point X. / [RU] Записать X точки попадания.
		msg.WriteFloat( point[0] );
		// [EN] Write hit point Y. / [RU] Записать Y точки попадания.
		msg.WriteFloat( point[1] );
		// [EN] Write hit point Z. / [RU] Записать Z точки попадания.
		msg.WriteFloat( point[2] );
		// [EN] Write decal direction X. / [RU] Записать X направления декали.
		msg.WriteFloat( dir[0] );
		// [EN] Write decal direction Y. / [RU] Записать Y направления декали.
		msg.WriteFloat( dir[1] );
		// [EN] Write decal direction Z. / [RU] Записать Z направления декали.
		msg.WriteFloat( dir[2] );
		// [EN] Reliable broadcast of EVENT_PROJECT_DECAL to all clients. / [RU] Надёжно разослать EVENT_PROJECT_DECAL всем клиентам.
		ServerSendEvent( EVENT_PROJECT_DECAL, &msg, true, -1 );
	}

	// [EN] Event not too old (time >= current game time)? Play hit sound. / [RU] Событие не слишком старое (time >= текущего времени)? Проиграть звук попадания.
	if ( time >= gameLocal.time ) {
		// try to get the sound from the damage def
		// [EN] Existing comment "try to get the sound from the damage def" translated: local pointers for damageDef and its sound shader. / [RU] Перевод комментария «try to get the sound from the damage def»: локальные указатели на damageDef и его звуковой шейдер.
		const idDeclEntityDef *damageDef = NULL;
		// [EN] No sound shader selected yet. / [RU] Звуковой шейдер ещё не выбран.
		const idSoundShader *sndShader = NULL;
		// [EN] Damage definition name provided? / [RU] Имя damage-определения задано?
		if ( damageDefName ) {
			// [EN] Look up damage entityDef by name (optional, no error). / [RU] Найти entityDef урона по имени (необязательно, без ошибки).
			damageDef = gameLocal.FindEntityDef( damageDefName, false );
			// [EN] Damage def exists? / [RU] DamageDef найден?
			if ( damageDef ) {
				// [EN] Resolve optional "snd_shatter" sound shader from damage def (empty default). / [RU] Найти необязательный звук "snd_shatter" в damageDef (по умолчанию пусто).
				sndShader = declManager->FindSound( damageDef->dict.GetString( "snd_shatter", "" ) );
			}
		}

		// [EN] Custom shatter sound found? / [RU] Найден свой звук осыпания?
		if ( sndShader ) {
			// [EN] Play damageDef's shatter sound on any channel. / [RU] Проиграть звук осыпания из damageDef на любом канале.
			StartSoundShader( sndShader, SND_CHANNEL_ANY, 0, false, NULL );
		// [EN] No custom sound. / [RU] Своего звука нет.
		} else {
			// [EN] Fallback bullet-hole impact sound. / [RU] Запасной звук попадания в стену.
			StartSound( "snd_bullethole", SND_CHANNEL_ANY, 0, false, NULL );
		}
	}

	// [EN] Random decal rotation angle 0..2*pi. / [RU] Случайный угол поворота декали 0..2π.
	a = gameLocal.random.RandomFloat() * idMath::TWO_PI;
	// [EN] Cosine of random angle. / [RU] Косинус случайного угла.
	c = cos( a );
	// [EN] Negative sine of random angle. / [RU] Минус синус случайного угла.
	s = -sin( a );

	// [EN] Axis 2 of decal basis = negative surface direction. / [RU] Ось 2 базиса декали = минус направление поверхности.
	axis[2] = -dir;
	// [EN] Normalize axis 2. / [RU] Нормализовать ось 2.
	axis[2].Normalize();
	// [EN] Generate two orthogonal vectors to axis 2. / [RU] Построить два ортогональных вектора к оси 2.
	axis[2].NormalVectors( axistemp[0], axistemp[1] );
	// [EN] Rotated texture axis 0 from random angle. / [RU] Повернутая ось текстуры 0 по случайному углу.
	axis[0] = axistemp[ 0 ] * c + axistemp[ 1 ] * s;
	// [EN] Rotated texture axis 1 perpendicular to axis 0. / [RU] Повернутая ось текстуры 1, перпендикулярная оси 0.
	axis[1] = axistemp[ 0 ] * s + axistemp[ 1 ] * -c;

	// [EN] Texture projection plane X scaled to 1/decalSize. / [RU] Плоскость текстурной проекции X с масштабом 1/decalSize.
	textureAxis[0] = axis[0] * ( 1.0f / decalSize );
	// [EN] Offset X projection so point maps to UV 0.5 (center of decal). / [RU] Смещение проекции X так, чтобы точка давала UV 0.5 (центр декали).
	textureAxis[0][3] = -( point * textureAxis[0].Normal() ) + 0.5f;

	// [EN] Texture projection plane Y scaled to 1/decalSize. / [RU] Плоскость текстурной проекции Y с масштабом 1/decalSize.
	textureAxis[1] = axis[1] * ( 1.0f / decalSize );
	// [EN] Offset Y projection so point maps to UV 0.5. / [RU] Смещение проекции Y так, чтобы точка давала UV 0.5.
	textureAxis[1][3] = -( point * textureAxis[1].Normal() ) + 0.5f;

	// [EN] Loop over all shards to clip/project decal onto each. / [RU] Цикл по всем осколкам для отсечения/проекции декали.
	for ( i = 0; i < shards.Num(); i++ ) {
		// [EN] Reference to shard winding. / [RU] Ссылка на контур осколка.
		idFixedWinding &winding = shards[i]->winding;
		// [EN] World origin of shard clip model. / [RU] Мировой origin клип-модели осколка.
		origin = shards[i]->clipModel->GetOrigin();
		// [EN] World orientation of shard clip model. / [RU] Мировая ориентация клип-модели осколка.
		axis = shards[i]->clipModel->GetAxis();
		// [EN] Local floats: projected distances along decal texture axes. / [RU] Локальные float: проекции на оси текстуры декали.
		float d0, d1;

		// [EN] Start clip bits as all ones (-1) for AND accumulation. / [RU] Начать биты отсечения со всех единиц (-1) для накопления AND.
		clipBits = -1;
		// [EN] Loop over shard winding points. / [RU] Цикл по точкам контура осколка.
		for ( j = 0; j < winding.GetNumPoints(); j++ ) {
			// [EN] World position of shard vertex j. / [RU] Мировая позиция вершины j осколка.
			idVec3 p = origin + winding[j].ToVec3() * axis;

			// [EN] Store decal U coordinate and raw distance along texture axis 0. / [RU] Запомнить U-координату и расстояние по оси текстуры 0.
			st[j].x = d0 = textureAxis[0].Distance( p );
			// [EN] Store decal V coordinate and raw distance along texture axis 1. / [RU] Запомнить V-координату и расстояние по оси текстуры 1.
			st[j].y = d1 = textureAxis[1].Distance( p );

			// [EN] Sign bit of U < 0 (vertex before decal left edge). / [RU] Бит знака U < 0 (вершина левее декали).
			bits = FLOATSIGNBITSET( d0 );
			// [EN] Invert U distance to detect > 1 (right of decal). / [RU] Инвертировать U для проверки > 1 (правее декали).
			d0 = 1.0f - d0;
			// [EN] Add sign bit of V < 0 shifted to bit 2. / [RU] Добавить бит V < 0 со сдвигом в бит 2.
			bits |= FLOATSIGNBITSET( d1 ) << 2;
			// [EN] Invert V distance to detect > 1. / [RU] Инвертировать V для проверки > 1.
			d1 = 1.0f - d1;
			// [EN] Add sign bit of U > 1 shifted to bit 1. / [RU] Добавить бит U > 1 со сдвигом в бит 1.
			bits |= FLOATSIGNBITSET( d0 ) << 1;
			// [EN] Add sign bit of V > 1 shifted to bit 3. / [RU] Добавить бит V > 1 со сдвигом в бит 3.
			bits |= FLOATSIGNBITSET( d1 ) << 3;

			// [EN] AND outward-side bits across vertices: non-zero means some clip plane excludes whole shard. / [RU] AND битов внешних сторон по вершинам: ненулевое значит плоскость отсечения исключает весь осколок.
			clipBits &= bits;
		}

		// [EN] Shard completely outside decal rectangle? / [RU] Осколок целиком вне прямоугольника декали?
		if ( clipBits ) {
			// [EN] Skip this shard. / [RU] Пропустить этот осколок.
			continue;
		}

		// [EN] Allocate decal polygon for intersecting shard. / [RU] Выделить полигон декали для пересекающегося осколка.
		idFixedWinding *decal = new idFixedWinding;
		// [EN] Attach decal to shard. / [RU] Прикрепить декаль к осколку.
		shards[i]->decals.Append( decal );

		// [EN] Decal has same vertex count as shard winding. / [RU] Декаль имеет столько же вершин, сколько контур осколка.
		decal->SetNumPoints( winding.GetNumPoints() );
		// [EN] Copy each vertex position and projected UV into decal. / [RU] Скопировать позиции вершин и UV в декаль.
		for ( j = 0; j < winding.GetNumPoints(); j++ ) {
			// [EN] Copy world position from shard winding. / [RU] Скопировать мировую позицию из контура осколка.
			(*decal)[j].ToVec3() = winding[j].ToVec3();
			// [EN] Copy computed decal U coordinate. / [RU] Скопировать U-координату декали.
			(*decal)[j].s = st[j].x;
			// [EN] Copy computed decal V coordinate. / [RU] Скопировать V-координату декали.
			(*decal)[j].t = st[j].y;
		}
	}

	// [EN] Request visual refresh to draw new decals. / [RU] Запросить обновление визуала для отрисовки декали.
	BecomeActive( TH_UPDATEVISUALS );
}

/*
================
idBrittleFracture::DropShard
================
*/
/*
================
[EN] idBrittleFracture::DropShard: detaches one shard from the intact wall
     and turns it into a falling rigid body. Deletes its decals, removes this
     shard pointer from each neighbour's neighbours list, clears own neighbour
     list, removes clip model from shared static physics (by clipModelId),
     saves clip origin/axis and marks droppedTime=time (starts fade timer).
     Computes distance from impact point to shard origin and normalized push
     direction dir2; scale f is 1.0 beyond maxShatterRadius, otherwise sqrt
     ramp from minShatterRadius to maxShatterRadius. Configures shard's
     rigid-body physics: self, clip model, density, mass shardMass, origin,
     axis, bouncyness, friction, gravity, CONTENTS_RENDERMODEL, clip mask
     solid/moveableclip; applies linear impulse = impulse * linearVelocityScale
     * dir and angular velocity from dir.Cross(dir2) scaled by f *
     angularVelocityScale; restores clip id and activates TH_PHYSICS. This is
     the moment a piece becomes physical debris in gameplay.
[RU] idBrittleFracture::DropShard: отсоединяет осколок от целой стены и
     превращает его в падающее твёрдое тело. Удаляет его декали, убирает
     ссылку на осколок из списков соседей, очищает свой список соседей,
     удаляет клип-модель из общей статической физики (по clipModelId),
     запоминает origin/axis клипа и ставит droppedTime=time (старт таймера
     затухания). Считает расстояние от точки удара до origin осколка и
     нормированное направление dir2; коэффициент f = 1.0 дальше
     maxShatterRadius, иначе sqrt-нарастание от minShatterRadius до
     maxShatterRadius. Настраивает физику твёрдого тела: self, клип-модель,
     density, массу shardMass, origin, axis, bouncyness, friction, гравитацию,
     CONTENTS_RENDERMODEL, маску solid/moveableclip; применяет линейный импульс
     = impulse * linearVelocityScale * dir и угловую скорость из
     dir.Cross(dir2) с масштабом f * angularVelocityScale; возвращает id клипа
     и включает TH_PHYSICS. Момент превращения куска в физический обломок.
@param shard [EN] Shard to detach / [RU] Отсоединяемый осколок
@param point [EN] Impact point in world space / [RU] Точка удара в мире
@param dir [EN] Push direction (normalized inside) / [RU] Направление толчка
@param impulse [EN] Impulse magnitude (scalar) / [RU] Величина импульса (скаляр)
@param time [EN] Game time of the hit (drop time) / [RU] Игровое время удара (момент падения)
================
*/
void idBrittleFracture::DropShard( shard_t *shard, const idVec3 &point, const idVec3 &dir, const float impulse, const int time ) {
	// [EN] Local ints: loops over neighbour lists and saved clip model id. / [RU] Локальные int: циклы по соседям и сохранённый id клип-модели.
	int i, j, clipModelId;
	// [EN] Local floats: distance from impact and push scale factor. / [RU] Локальные float: расстояние от удара и коэффициент толчка.
	float dist, f;
	// [EN] Local vectors: direction from impact to shard origin and clip origin. / [RU] Локальные векторы: направление от удара к осколку и origin клипа.
	idVec3 dir2, origin;
	// [EN] Local matrix: shard clip orientation. / [RU] Локальная матрица: ориентация клипа осколка.
	idMat3 axis;
	// [EN] Local pointer: iterated neighbour shard. / [RU] Локальный указатель: перебираемый соседний осколок.
	shard_t *neighbour;

	// don't display decals on dropped shards
	// [EN] Existing comment "don't display decals on dropped shards" translated: free all decal windings attached to this shard. / [RU] Перевод комментария «don't display decals on dropped shards»: освободить все декали осколка.
	shard->decals.DeleteContents( true );

	// remove neighbour pointers of neighbours pointing to this shard
	// [EN] Existing comment above translated: walk this shard's neighbours and remove back-pointers to this shard from each neighbour's list. / [RU] Перевод комментария выше: пройти соседей осколка и удалить обратные ссылки на него из их списков.
	for ( i = 0; i < shard->neighbours.Num(); i++ ) {
		// [EN] Get neighbour shard i. / [RU] Получить соседний осколок i.
		neighbour = shard->neighbours[i];
		// [EN] Search neighbour's neighbour list for this shard. / [RU] Искать этот осколок в списке соседей соседа.
		for ( j = 0; j < neighbour->neighbours.Num(); j++ ) {
			// [EN] Found reference to this shard? / [RU] Найдена ссылка на этот осколок?
			if ( neighbour->neighbours[j] == shard ) {
				// [EN] Remove back-reference from neighbour list. / [RU] Удалить обратную ссылку из списка соседа.
				neighbour->neighbours.RemoveIndex( j );
				// [EN] Stop searching this neighbour. / [RU] Прекратить поиск у этого соседа.
				break;
			}
		}
	}

	// remove neighbour pointers
	// [EN] Existing comment "remove neighbour pointers" translated: clear this shard's own neighbour list. / [RU] Перевод комментария «remove neighbour pointers»: очистить собственный список соседей осколка.
	shard->neighbours.Clear();

	// remove the clip model from the static physics object
	// [EN] Existing comment "remove the clip model from the static physics object" translated: remember clip model id before removing. / [RU] Перевод комментария «remove the clip model from the static physics object»: запомнить id клип-модели перед удалением.
	clipModelId = shard->clipModel->GetId();
	// [EN] Remove clip model at id from shared multi-static physics (keep model object). / [RU] Удалить клип-модель по id из общей мультистатической физики (сам объект сохранить).
	physicsObj.SetClipModel( NULL, 1.0f, clipModelId, false );

	// [EN] Save clip model world origin. / [RU] Запомнить мировой origin клип-модели.
	origin = shard->clipModel->GetOrigin();
	// [EN] Save clip model world orientation. / [RU] Запомнить мировую ориентацию клип-модели.
	axis = shard->clipModel->GetAxis();

	// set the dropped time for fading
	// [EN] Existing comment "set the dropped time for fading" translated: mark shard as dropped at hit time. / [RU] Перевод комментария «set the dropped time for fading»: пометить осколок упавшим во время удара.
	shard->droppedTime = time;

	// [EN] Direction from impact point to shard origin. / [RU] Направление от точки удара к origin осколка.
	dir2 = origin - point;
	// [EN] Normalize direction; returns original distance. / [RU] Нормализовать направление; вернуть исходное расстояние.
	dist = dir2.Normalize();
	// [EN] Push scale f: 1.0 at/beyond maxShatterRadius, sqrt ramp from min to max radius. / [RU] Коэффициент толчка f: 1.0 на/дальше maxShatterRadius, sqrt-нарастание от min к max радиусу.
	f = dist > maxShatterRadius ? 1.0f : idMath::Sqrt( dist - minShatterRadius ) * ( 1.0f / idMath::Sqrt( maxShatterRadius - minShatterRadius ) );

	// setup the physics
	// [EN] Existing comment "setup the physics" translated: bind rigid body to this fracture entity. / [RU] Перевод комментария «setup the physics»: привязать тело к сущности разлома.
	shard->physicsObj.SetSelf( this );
	// [EN] Use shard's clip model with configured density. / [RU] Использовать клип-модель осколка с плотностью density.
	shard->physicsObj.SetClipModel( shard->clipModel, density );
	// [EN] Set shard rigid-body mass. / [RU] Задать массу осколка.
	shard->physicsObj.SetMass( shardMass );
	// [EN] Set shard physics origin. / [RU] Задать origin физики осколка.
	shard->physicsObj.SetOrigin( origin );
	// [EN] Set shard physics orientation. / [RU] Задать ориентацию физики осколка.
	shard->physicsObj.SetAxis( axis );
	// [EN] Apply bounciness setting. / [RU] Применить упругость.
	shard->physicsObj.SetBouncyness( bouncyness );
	// [EN] Set friction 0.6/0.6 on two axes and configured friction on third. / [RU] Задать трение 0.6/0.6 по двум осям и настроенное по третьей.
	shard->physicsObj.SetFriction( 0.6f, 0.6f, friction );
	// [EN] Apply level gravity. / [RU] Применить гравитацию уровня.
	shard->physicsObj.SetGravity( gameLocal.GetGravity() );
	// [EN] Set shard physics contents to CONTENTS_RENDERMODEL (render-model debris collision). / [RU] Задать содержимое физики осколка CONTENTS_RENDERMODEL (коллизия обломка render-model).
	shard->physicsObj.SetContents( CONTENTS_RENDERMODEL );
	// [EN] Collide with solid world and other moveable clips. / [RU] Сталкиваться с твёрдым миром и клипами других объектов.
	shard->physicsObj.SetClipMask( MASK_SOLID | CONTENTS_MOVEABLECLIP );
	// [EN] Apply linear impulse scaled by linearVelocityScale along push direction. / [RU] Применить линейный импульс с масштабом linearVelocityScale вдоль направления толчка.
	shard->physicsObj.ApplyImpulse( 0, origin, impulse * linearVelocityScale * dir );
	// [EN] Apply angular velocity from cross(dir, dir2) scaled by f*angularVelocityScale. / [RU] Применить угловую скорость из cross(dir, dir2) с масштабом f*angularVelocityScale.
	shard->physicsObj.SetAngularVelocity( dir.Cross( dir2 ) * ( f * angularVelocityScale ) );

	// [EN] Keep/assign original clip model id for later renumbering. / [RU] Сохранить/назначить исходный id клип-модели для перенумерации.
	shard->clipModel->SetId( clipModelId );

	// [EN] Activate physics thinking so dropped shard is simulated. / [RU] Включить физическое обновление, чтобы упавший осколок симулировался.
	BecomeActive( TH_PHYSICS );
}

/*
================
idBrittleFracture::Shatter
================
*/
/*
================
[EN] idBrittleFracture::Shatter: breaks the wall around point with impulse.
     On server (isServer) sends EVENT_SHATTER to clients with point/impulse
     floats. If time is within SHARD_ALIVE_TIME of now, plays "snd_shatter".
     Marks wall broken via Break() if not already broken; if fxFracture set,
     starts fracture particle effect at point oriented by physics axis. Then
     normalizes impulse into dir (length saved in m) and drops every attached
     shard whose origin is within maxShatterRadius of point, passing normalized
     dir and scalar impulse m to DropShard; finally drops floating islands.
     Gameplay: explosion/bullet/release makes nearby wall chunks fly/fall.
[RU] idBrittleFracture::Shatter: раскалывает стену вокруг точки с импульсом.
     На сервере шлёт клиентам EVENT_SHATTER с координатами point/impulse.
     Если time в пределах SHARD_ALIVE_TIME от текущего времени, играет
     "snd_shatter". Помечает стену разрушенной через Break(), если ещё не
     разрушена; при заданном fxFracture запускает эффект частиц в точке с
     ориентацией по оси физики. Затем нормализует импульс в dir (длина в m) и
     сбрасывает каждый прикреплённый осколок в пределах maxShatterRadius от
     point, передавая в DropShard нормированный dir и скалярный импульс m;
     в конце сбрасывает плавающие острова. В игре: взрыв/пуля/обрушение
     заставляют ближние куски стены разлетаться и падать.
@param point [EN] Center of destruction / [RU] Центр разрушения
@param impulse [EN] Impulse vector (direction+magnitude) / [RU] Вектор импульса (направление+величина)
@param time [EN] Game time of the break / [RU] Игровое время разрушения
================
*/
void idBrittleFracture::Shatter( const idVec3 &point, const idVec3 &impulse, const int time ) {
	// [EN] Local int loop over shards. / [RU] Локальный int-цикл по осколкам.
	int i;
	// [EN] Local vector: normalized impulse direction. / [RU] Локальный вектор: нормированное направление импульса.
	idVec3 dir;
	// [EN] Local pointer: iterated shard. / [RU] Локальный указатель: перебираемый осколок.
	shard_t *shard;
	// [EN] Local float: impulse magnitude saved from dir.Normalize(). / [RU] Локальный float: величина импульса из dir.Normalize().
	float m;

	// [EN] Running on server? Replicate shatter event. / [RU] Работаем на сервере? Реплицировать событие разрушения.
	if ( gameLocal.isServer ) {
		// [EN] Local network event message. / [RU] Локальное сетевое сообщение события.
		idBitMsg	msg;
		// [EN] Local byte buffer for event payload. / [RU] Локальный байтовый буфер данных события.
		byte		msgBuf[MAX_EVENT_PARAM_SIZE];

		// [EN] Initialize message. / [RU] Инициализировать сообщение.
		msg.Init( msgBuf, sizeof( msgBuf ) );
		// [EN] Begin writing payload. / [RU] Начать запись данных.
		msg.BeginWriting();
		// [EN] Write point X. / [RU] Записать X точки.
		msg.WriteFloat( point[0] );
		// [EN] Write point Y. / [RU] Записать Y точки.
		msg.WriteFloat( point[1] );
		// [EN] Write point Z. / [RU] Записать Z точки.
		msg.WriteFloat( point[2] );
		// [EN] Write impulse X. / [RU] Записать X импульса.
		msg.WriteFloat( impulse[0] );
		// [EN] Write impulse Y. / [RU] Записать Y импульса.
		msg.WriteFloat( impulse[1] );
		// [EN] Write impulse Z. / [RU] Записать Z импульса.
		msg.WriteFloat( impulse[2] );
		// [EN] Reliable broadcast EVENT_SHATTER to clients. / [RU] Надёжно разослать EVENT_SHATTER клиентам.
		ServerSendEvent( EVENT_SHATTER, &msg, true, -1 );
	}

	// [EN] Break event fresh enough (within SHARD_ALIVE_TIME)? / [RU] Событие разрушения достаточно свежее (в пределах SHARD_ALIVE_TIME)?
	if ( time > ( gameLocal.time - SHARD_ALIVE_TIME ) ) {
		// [EN] Play wall shatter sound. / [RU] Проиграть звук осыпания стены.
		StartSound( "snd_shatter", SND_CHANNEL_ANY, 0, false, NULL );
	}

	// [EN] Wall not marked broken yet? / [RU] Стена ещё не помечена разрушенной?
	if ( !IsBroken() ) {
		// [EN] Mark wall broken (no more damage, trigger/render-model contents). / [RU] Пометить стену разрушенной (без урона, содержимое trigger/render model).
		Break();
	}

	// [EN] Fracture fx configured? / [RU] Эффект разлома задан?
	if ( fxFracture.Length() ) {
		// [EN] Start fracture fx at point aligned to entity physics axis. / [RU] Запустить эффект разлома в точке с осью физики сущности.
		idEntityFx::StartFx( fxFracture, &point, &GetPhysics()->GetAxis(), this, true );
	}

	// [EN] Copy impulse vector for normalization. / [RU] Скопировать вектор импульса для нормализации.
	dir = impulse;
	// [EN] Normalize direction, save magnitude in m. / [RU] Нормализовать направление, сохранить величину в m.
	m = dir.Normalize();

	// [EN] Loop over all shards to drop those near impact. / [RU] Цикл по всем осколкам для сброса ближних к удару.
	for ( i = 0; i < shards.Num(); i++ ) {
		// [EN] Current shard pointer. / [RU] Указатель на текущий осколок.
		shard = shards[i];

		// [EN] Skip shard already dropped. / [RU] Пропустить уже упавший осколок.
		if ( shard->droppedTime != -1 ) {
			// [EN] Continue to next shard. / [RU] Перейти к следующему осколку.
			continue;
		}

		// [EN] Shard origin farther than maxShatterRadius from impact? / [RU] Origin осколка дальше maxShatterRadius от удара?
		if ( ( shard->clipModel->GetOrigin() - point ).LengthSqr() > Square( maxShatterRadius ) ) {
			// [EN] Skip far shard. / [RU] Пропустить далёкий осколок.
			continue;
		}

		// [EN] Detach shard with normalized direction and scalar impulse. / [RU] Отсоединить осколок с нормированным направлением и скалярным импульсом.
		DropShard( shard, point, dir, m, time );
	}

	// [EN] Also drop any shard islands disconnected from outer edges. / [RU] Также сбросить острова осколков, оторванные от внешних рёбер.
	DropFloatingIslands( point, impulse, time );
}

/*
================
idBrittleFracture::DropFloatingIslands
================
*/
/*
================
[EN] idBrittleFracture::DropFloatingIslands: finds connected components
     ("islands") of attached shards via BFS over neighbour links and drops
     those that do not contain any shard with atEdge=true. Uses a temporary
     alloca queue sized to shard count, resets islandNum for all shards, then
     for each unvisited attached shard starts a BFS assigning islandNum =
     numIslands+1, tracks whether any visited shard touches outer edge; after
     finishing component increments numIslands and if !touchesEdge calls
     DropShard(queue[j], point, dir, 0.0f, time) for every shard in that island
     (zero push impulse, just fall). Keeps broken walls realistic: pieces with
     no support fall instead of floating in air. Affects debris/collisions.
[RU] idBrittleFracture::DropFloatingIslands: находит связные компоненты
     («острова») прикреплённых осколков обходом в ширину по соседям и сбрасывает
     те, где нет ни одного осколка с atEdge=true. Использует временную очередь
     alloca размером с число осколков, сбрасывает islandNum у всех, затем для
     каждого непосещённого прикреплённого осколка запускает BFS, назначая
     islandNum = numIslands+1 и отслеживая, касается ли компонент внешнего
     края; после завершения увеличивает numIslands и при !touchesEdge вызывает
     DropShard(queue[j], point, dir, 0.0f, time) для каждого осколка острова
     (нулевой толчок, просто падение). Сохраняет реалистичность: куски без
     опоры падают, а не висят в воздухе. Влияет на обломки/коллизии.
@param point [EN] Impact point (used for DropShard drop position) / [RU] Точка удара (для DropShard)
@param impulse [EN] Original impulse (only direction used here) / [RU] Исходный импульс (здесь используется только направление)
@param time [EN] Drop/break game time / [RU] Игровое время падения/разрушения
================
*/
void idBrittleFracture::DropFloatingIslands( const idVec3 &point, const idVec3 &impulse, const int time ) {
	// [EN] Local ints: loops and island counter. / [RU] Локальные int: циклы и счётчик островов.
	int i, j, numIslands;
	// [EN] Local ints: BFS queue begin/end indices. / [RU] Локальные int: начало/конец очереди BFS.
	int queueStart, queueEnd;
	// [EN] Local pointers: current/next shard and temporary BFS queue array. / [RU] Локальные указатели: текущий/следующий осколок и временный массив очереди BFS.
	shard_t *curShard, *nextShard, **queue;
	// [EN] Local bool: whether current island touches outer boundary. / [RU] Локальный bool: касается ли текущий остров внешней границы.
	bool touchesEdge;
	// [EN] Local vector: normalized impulse direction used for dropping. / [RU] Локальный вектор: нормированное направление импульса для сброса.
	idVec3 dir;

	// [EN] Start with original impulse. / [RU] Начать с исходного импульса.
	dir = impulse;
	// [EN] Normalize direction (zero impulse stays zero). / [RU] Нормализовать направление (нулевой импульс остаётся нулевым).
	dir.Normalize();

	// [EN] No islands numbered yet. / [RU] Острова ещё не пронумерованы.
	numIslands = 0;
	// [EN] Allocate BFS queue on stack with enough entries for all shards. / [RU] Выделить очередь BFS на стеке с запасом на все осколки.
	queue = (shard_t **) _alloca16( shards.Num() * sizeof(shard_t **) );
	// [EN] Reset island number of all shards to 0 (unvisited). / [RU] Сбросить номер острова у всех осколков в 0 (не посещён).
	for ( i = 0; i < shards.Num(); i++ ) {
		// [EN] Mark shard i unvisited. / [RU] Пометить осколок i непосещённым.
		shards[i]->islandNum = 0;
	}

	// [EN] Scan all shards for unvisited attached components. / [RU] Сканировать все осколки в поиске непосещённых прикреплённых компонент.
	for ( i = 0; i < shards.Num(); i++ ) {

		// [EN] Ignore already dropped shards. / [RU] Игнорировать уже упавшие осколки.
		if ( shards[i]->droppedTime != -1 ) {
			// [EN] Skip to next shard. / [RU] Перейти к следующему осколку.
			continue;
		}

		// [EN] Skip shards already assigned to an island. / [RU] Пропустить осколки, уже отнесённые к острову.
		if ( shards[i]->islandNum ) {
			// [EN] Next shard. / [RU] Следующий осколок.
			continue;
		}

		// [EN] Queue starts empty (front index 0). / [RU] Очередь пуста (начало 0).
        queueStart = 0;
		// [EN] One seed shard queued (end index 1). / [RU] Один начальный осколок в очереди (конец 1).
		queueEnd = 1;
		// [EN] Put seed shard into queue. / [RU] Положить начальный осколок в очередь.
		queue[0] = shards[i];
		// [EN] Assign new island number to seed. / [RU] Назначить начальному осколку номер нового острова.
		shards[i]->islandNum = numIslands+1;
		// [EN] Assume island does not touch boundary until proven otherwise. / [RU] Предположить, что остров не касается границы, пока не доказано обратное.
		touchesEdge = false;

		// [EN] Seed itself on outer boundary? / [RU] Начальный осколок на внешней границе?
		if ( shards[i]->atEdge ) {
			// [EN] Island touches outer boundary. / [RU] Остров касается внешней границы.
			touchesEdge = true;
		}

		// [EN] BFS loop: pop curShard, iterate its neighbour list until queue exhausted. / [RU] Цикл BFS: брать curShard, обходить соседей до исчерпания очереди.
		for ( curShard = queue[queueStart]; queueStart < queueEnd; curShard = queue[++queueStart] ) {

			// [EN] Loop over neighbours of current shard. / [RU] Цикл по соседям текущего осколка.
			for ( j = 0; j < curShard->neighbours.Num(); j++ ) {

				// [EN] Candidate neighbour shard. / [RU] Кандидат — соседний осколок.
				nextShard = curShard->neighbours[j];

				// [EN] Ignore neighbour already dropped. / [RU] Игнорировать уже упавшего соседа.
				if ( nextShard->droppedTime != -1 ) {
					// [EN] Continue to next neighbour. / [RU] Перейти к следующему соседу.
					continue;
				}

				// [EN] Ignore neighbour already visited/assigned. / [RU] Игнорировать уже посещённого/назначенного соседа.
				if ( nextShard->islandNum ) {
					// [EN] Continue to next neighbour. / [RU] Перейти к следующему соседу.
					continue;
				}

				// [EN] Enqueue nextShard for traversal. / [RU] Добавить nextShard в очередь обхода.
				queue[queueEnd++] = nextShard;
				// [EN] Assign same island number to nextShard. / [RU] Назначить тот же номер острова соседу.
				nextShard->islandNum = numIslands+1;

				// [EN] Neighbour lies on outer boundary? / [RU] Сосед лежит на внешней границе?
				if ( nextShard->atEdge ) {
					// [EN] Mark island as touching outer boundary (supported). / [RU] Пометить остров касающимся внешней границы (имеет опору).
					touchesEdge = true;
				}
			}
		}
		// [EN] Finished one component: increment island count. / [RU] Компонент обработан: увеличить счётчик островов.
		numIslands++;

		// if the island is not connected to the world at any edges
		// [EN] Existing comment "if the island is not connected to the world at any edges" translated: drop unsupported island shards. / [RU] Перевод комментария «if the island is not connected to the world at any edges»: сбросить осколки острова без опоры.
		if ( !touchesEdge ) {
			// [EN] Loop over every shard queued for this island. / [RU] Цикл по всем осколкам этого острова в очереди.
			for ( j = 0; j < queueEnd; j++ ) {
				// [EN] Drop island shard with zero push impulse so it simply falls. / [RU] Сбросить осколок острова с нулевым импульсом, чтобы он просто упал.
				DropShard( queue[j], point, dir, 0.0f, time );
			}
		}
	}
}

/*
================
idBrittleFracture::Break
================
*/
/*
================
[EN] idBrittleFracture::Break: marks the wall as broken: disables taking
     damage (fl.takedamage=false) and switches physics contents to
     CONTENTS_RENDERMODEL | CONTENTS_TRIGGER so shots hit the surface/debris
     but characters/objects are no longer blocked by an intact solid wall and
     touch events can fire. Gameplay: destroyed wall opens passage and can
     become a trigger.
[RU] idBrittleFracture::Break: помечает стену разрушенной: запрещает получение
     урона (fl.takedamage=false) и меняет содержимое физики на
     CONTENTS_RENDERMODEL | CONTENTS_TRIGGER, чтобы выстрелы попадали в
     поверхность/обломки, но персонажи/объекты больше не блокировались целой
     твёрдой стеной и могли срабатывать касания. В игре: разрушенная стена
     открывает проход и может работать как триггер.
================
*/
void idBrittleFracture::Break( void ) {
	// [EN] Stop taking further damage. / [RU] Прекратить получать дальнейший урон.
	fl.takedamage = false;
	// [EN] Physics becomes render model + trigger contents (passable). / [RU] Физика становится render model + trigger (проходимая).
	physicsObj.SetContents( CONTENTS_RENDERMODEL | CONTENTS_TRIGGER );
}

/*
================
idBrittleFracture::IsBroken
================
*/
/*
================
[EN] idBrittleFracture::IsBroken: returns true when the wall has been broken
     (fl.takedamage == false after Break). Used by Event_Touch/Shatter to know
     whether interaction/pushing already destroyed wall should happen.
[RU] idBrittleFracture::IsBroken: возвращает true, когда стена разрушена
     (fl.takedamage == false после Break). Используется Event_Touch/Shatter,
     чтобы понять, можно ли взаимодействовать/толкать уже разрушенную стену.
@return [EN] true if wall is broken / [RU] true, если стена разрушена
================
*/
bool idBrittleFracture::IsBroken( void ) const {
	// [EN] Broken means damage flag is off. / [RU] Разрушена = флаг урона снят.
	return ( fl.takedamage == false );
}

/*
================
idBrittleFracture::Killed
================
*/
/*
================
[EN] idBrittleFracture::Killed: called when wall health reaches zero. Unless
     fracture is disabled, activates all map targets with the wall as
     activator and calls Break() to mark it broken/passable. Drives map logic
     and passage opening when the player/monsters destroy a breakable wall.
[RU] idBrittleFracture::Killed: вызывается при падении здоровья стены до нуля.
     Если разрушение не отключено, активирует все цели карты, передав стену как
     активатор, и вызывает Break(), делая её разрушенной/проходимой. Управляет
     логикой карты и открытием прохода, когда игрок/монстры ломают стену.
@param inflictor [EN] Entity causing the damage / [RU] Сущность, нанёсшая урон
@param attacker [EN] Attacker for kill credit / [RU] Атакующий
@param damage [EN] Damage amount / [RU] Величина урона
@param dir [EN] Direction of hit / [RU] Направление удара
@param location [EN] Hit location/joint / [RU] Место/сустав попадания
================
*/
void idBrittleFracture::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	// [EN] Fracture allowed? / [RU] Разрушение разрешено?
	if ( !disableFracture ) {
		// [EN] Activate all targets with wall as activator. / [RU] Активировать все цели, передав стену как активатор.
		ActivateTargets( this );
		// [EN] Mark wall broken and passable. / [RU] Пометить стену разрушенной и проходимой.
		Break();
	}
}

/*
================
idBrittleFracture::AddDamageEffect
================
*/
/*
================
[EN] idBrittleFracture::AddDamageEffect: called when a projectile/attack hits
     the wall (via "bleed" handling). If fracture is not disabled, projects a
     decal at collision point using collision normal, game time and
     damageDefName (sound selection). Adds visible bullet holes/scorch marks
     on the intact wall; does not apply damage itself (damage already done by
     game damage pipeline).
[RU] idBrittleFracture::AddDamageEffect: вызывается при попадании снаряда/атаки
     в стену (через "bleed"). Если разрушение не отключено, проецирует декаль
     в точке столкновения по нормали, игровому времени и damageDefName (выбор
     звука). Добавляет видимые отверстия/подпалины на целой стене; сам урон не
     наносит (урон уже прошёл через систему урона игры).
@param collision [EN] Collision trace with point/normal/id / [RU] Трассировка с точкой/нормалью/id
@param velocity [EN] Projectile velocity at impact / [RU] Скорость снаряда при ударе
@param damageDefName [EN] Damage definition name for sound / [RU] Имя damage-определения для звука
================
*/
void idBrittleFracture::AddDamageEffect( const trace_t &collision, const idVec3 &velocity, const char *damageDefName ) {
	// [EN] Fracture enabled? / [RU] Разрушение разрешено?
	if ( !disableFracture ) {
		// [EN] Project decal at hit point along surface normal at current game time. / [RU] Спроецировать декаль в точке удара по нормали в текущее игровое время.
		ProjectDecal( collision.c.point, collision.c.normal, gameLocal.time, damageDefName );
	}
}

/*
================
idBrittleFracture::Fracture_r
================
*/
/*
================
[EN] idBrittleFracture::Fracture_r: recursively fractures one polygon winding
     `w` into shards no larger than maxShardArea. Loop: compute center/plane;
     stop splitting if area < maxShardArea; otherwise choose random rotation
     angle around winding plane normal, build two orthogonal candidate split
     planes through center, find the plane with maximum vertex distance
     (balanced-ish cut); split w with idFixedWinding::Split into w (front) and
     back; if split fails break; recursively Fracture_r(back). After loop,
     recenter winding by subtracting its center from all points, remove
     duplicate points, build convex trace model polygon, shrink by
     CM_CLIP_EPSILON, create idClipModel, register it in multi-static physics at
     index shards.Num() with world origin+center and entity axis, and AddShard.
     This procedure defines shard shapes/sizes and collision pieces of the wall.
[RU] idBrittleFracture::Fracture_r: рекурсивно раскалывает один контур `w` на
     осколки площадью не больше maxShardArea. Цикл: вычислить центр и
     плоскость; остановиться при площади < maxShardArea; иначе выбрать
     случайный угол поворота вокруг нормали плоскости контура, построить две
     ортогональные плоскости разреза через центр, найти плоскость с максимальным
     расстоянием до вершин (более сбалансированный разрез); разделить w через
     idFixedWinding::Split на w (спереди) и back; при неудаче — break;
     рекурсивно Fracture_r(back). После цикла центрировать контур (вычесть центр
     из всех точек), удалить совпадающие точки, построить выпуклую trace-модель
     полигона, сжать на CM_CLIP_EPSILON, создать idClipModel, добавить в
     мультистатическую физику с индексом shards.Num(), мировым origin+центр и
     осью сущности, затем AddShard. Процедура задаёт форму/размер осколков и
     коллизионные куски стены.
@param w [EN] Winding polygon to split (modified in place) / [RU] Контур полигона для деления (изменяется)
================
*/
void idBrittleFracture::Fracture_r( idFixedWinding &w ) {
	// [EN] Local ints: loop indices and best split plane choice. / [RU] Локальные int: индексы циклов и выбранная плоскость разреза.
	int i, j, bestPlane;
	// [EN] Local floats: random angle trig, vertex distance, best distance. / [RU] Локальные float: угол, расстояние вершины, лучшее расстояние.
	float a, c, s, dist, bestDist;
	// [EN] Local vector: current winding center/origin. / [RU] Локальный вектор: центр/начало контура.
	idVec3 origin;
	// [EN] Local planes: winding plane and two candidate split planes. / [RU] Локальные плоскости: плоскость контура и две плоскости разреза.
	idPlane windingPlane, splitPlanes[2];
	// [EN] Local matrices: rotation basis around winding normal and temp axes. / [RU] Локальные матрицы: базис поворота вокруг нормали и временные оси.
	idMat3 axis, axistemp;
	// [EN] Local winding: piece cut off by Split (recursed). / [RU] Локальный контур: отрезанная Split часть (рекурсия).
	idFixedWinding back;
	// [EN] Local trace model: convex hull of final shard polygon. / [RU] Локальная trace-модель: выпуклый корпус полигона осколка.
	idTraceModel trm;
	// [EN] Local pointer: created collision clip model for shard. / [RU] Локальный указатель: созданная клип-модель столкновений осколка.
	idClipModel *clipModel;

	// [EN] Repeat splitting current winding until small enough or unsplittable. / [RU] Повторять деление контура, пока он не станет малым или неразделимым.
	while( 1 ) {
		// [EN] Compute center of current winding. / [RU] Вычислить центр текущего контура.
		origin = w.GetCenter();
		// [EN] Extract winding plane (normal) for random split orientation. / [RU] Получить плоскость контура (нормаль) для ориентации разреза.
		w.GetPlane( windingPlane );

		// [EN] Winding area below shard limit? / [RU] Площадь контура меньше лимита осколка?
		if ( w.GetArea() < maxShardArea ) {
			// [EN] Stop recursion/splitting. / [RU] Прекратить деление.
			break;
		}

		// randomly create a split plane
		// [EN] Existing comment "randomly create a split plane" translated: random angle 0..2*pi for split axes. / [RU] Перевод комментария «randomly create a split plane»: случайный угол 0..2π для осей разреза.
		a = gameLocal.random.RandomFloat() * idMath::TWO_PI;
		// [EN] Cosine of random angle. / [RU] Косинус случайного угла.
		c = cos( a );
		// [EN] Negative sine of random angle. / [RU] Минус синус случайного угла.
		s = -sin( a );
		// [EN] Axis 2 = winding plane normal. / [RU] Ось 2 = нормаль плоскости контура.
		axis[2] = windingPlane.Normal();
		// [EN] Build orthogonal axes to normal. / [RU] Построить ортогональные оси к нормали.
		axis[2].NormalVectors( axistemp[0], axistemp[1] );
		// [EN] Randomly rotated split axis 0 in winding plane. / [RU] Случайно повернутая ось разреза 0 в плоскости контура.
		axis[0] = axistemp[ 0 ] * c + axistemp[ 1 ] * s;
		// [EN] Perpendicular split axis 1 in winding plane. / [RU] Перпендикулярная ось разреза 1 в плоскости контура.
		axis[1] = axistemp[ 0 ] * s + axistemp[ 1 ] * -c;

		// get the best split plane
		// [EN] Existing comment "get the best split plane" translated: choose candidate plane with largest vertex distance (best cut depth). / [RU] Перевод комментария «get the best split plane»: выбрать плоскость с максимальным расстоянием до вершины (лучший разрез).
		bestDist = 0.0f;
		// [EN] Default best plane index. / [RU] Индекс лучшей плоскости по умолчанию.
		bestPlane = 0;
		// [EN] Test both candidate split planes. / [RU] Проверить обе плоскости разреза.
		for ( i = 0; i < 2; i++ ) {
			// [EN] Set plane normal to axis i. / [RU] Задать нормаль плоскости = ось i.
			splitPlanes[i].SetNormal( axis[i] );
			// [EN] Plane passes through winding center. / [RU] Плоскость проходит через центр контура.
			splitPlanes[i].FitThroughPoint( origin );
			// [EN] Loop over winding points for candidate plane. / [RU] Цикл по точкам контура для кандидатной плоскости.
			for ( j = 0; j < w.GetNumPoints(); j++ ) {
				// [EN] Signed distance from vertex j to split plane i. / [RU] Знаковое расстояние от вершины j до плоскости i.
				dist = splitPlanes[i].Distance( w[j].ToVec3() );
				// [EN] New largest distance? / [RU] Новое максимальное расстояние?
				if ( dist > bestDist ) {
					// [EN] Remember best distance. / [RU] Запомнить лучшее расстояние.
					bestDist = dist;
					// [EN] Remember best plane index. / [RU] Запомнить индекс лучшей плоскости.
					bestPlane = i;
				}
			}
		}

		// split the winding
		// [EN] Existing comment "split the winding" translated: split w by best plane into back piece; stop if split fails. / [RU] Перевод комментария «split the winding»: разделить w лучшей плоскостью, отрезав back; остановиться при неудаче.
		if ( !w.Split( &back, splitPlanes[bestPlane] ) ) {
			// [EN] Split failed: stop splitting. / [RU] Разрез не удался: прекратить деление.
			break;
		}

		// recursively create shards for the back winding
		// [EN] Existing comment "recursively create shards for the back winding" translated: recursively fracture cut-off piece. / [RU] Перевод комментария «recursively create shards for the back winding»: рекурсивно расколоть отрезанную часть.
		Fracture_r( back );
	}

	// translate the winding to it's center
	// [EN] Existing comment "translate the winding to it's center" translated: move final winding into local space centered at origin. / [RU] Перевод комментария «translate the winding to it's center»: перенести итоговый контур в локальное пространство с центром в нуле.
	origin = w.GetCenter();
	// [EN] Loop over final winding points. / [RU] Цикл по точкам итогового контура.
	for ( j = 0; j < w.GetNumPoints(); j++ ) {
		// [EN] Subtract center from point position. / [RU] Вычесть центр из позиции точки.
		w[j].ToVec3() -= origin;
	}
	// [EN] Remove duplicate consecutive/touching points. / [RU] Удалить совпадающие точки контура.
	w.RemoveEqualPoints();

	// [EN] Build trace model polygon from centered winding. / [RU] Построить trace-модель полигона из центрированного контура.
	trm.SetupPolygon( w );
	// [EN] Shrink collision hull slightly to avoid numerical overlap. / [RU] Немного сжать коллизионный корпус против численного перекрытия.
	trm.Shrink( CM_CLIP_EPSILON );
	// [EN] Create collision clip model from trace model. / [RU] Создать клип-модель столкновений из trace-модели.
	clipModel = new idClipModel( trm );

	// [EN] Add clip model to shared static physics at index shards.Num(). / [RU] Добавить клип-модель в общую статическую физику с индексом shards.Num().
	physicsObj.SetClipModel( clipModel, 1.0f, shards.Num() );
	// [EN] Set clip origin = entity physics origin + local center. / [RU] Задать origin клипа = origin физики сущности + локальный центр.
	physicsObj.SetOrigin( GetPhysics()->GetOrigin() + origin, shards.Num() );
	// [EN] Set clip orientation = entity physics axis. / [RU] Задать ориентацию клипа = ось физики сущности.
	physicsObj.SetAxis( GetPhysics()->GetAxis(), shards.Num() );

	// [EN] Register new shard in shard list. / [RU] Добавить новый осколок в список.
	AddShard( clipModel, w );
}

/*
================
idBrittleFracture::CreateFractures
================
*/
/*
================
[EN] idBrittleFracture::CreateFractures: builds all shards from the render
     model. Returns if renderModel NULL. Binds multi-static physicsObj to this
     entity and sets base origin/axis at index 0. Processes only surface 0
     (loop bound hard-coded `i < 1` with commented-out NumSurfaces); takes
     that surface's shader as `material`, iterates triangles (j += 3 over
     numIndexes), builds a 3-point idFixedWinding with reversed index order
     j+2-k, copying xyz and texture st/coords, and calls Fracture_r(w) to
     split it into shards. Sets physics contents from material's content flags
     and makes physicsObj the active entity physics. Defines wall material and
     initial solid collision of intact geometry.
[RU] idBrittleFracture::CreateFractures: строит все осколки из рендер-модели.
     Если renderModel NULL — выход. Привязывает мультистатическую physicsObj к
     сущности и задаёт базовые origin/axis по индексу 0. Обрабатывает только
     поверхность 0 (граница цикла `i < 1`, NumSurfaces закомментирован); берёт
     шейдер поверхности как `material`, перебирает треугольники (j += 3 по
     numIndexes), строит 3-точечный idFixedWinding с обратным порядком индексов
     j+2-k, копируя xyz и текстурные st, и вызывает Fracture_r(w) для деления
     на осколки. Ставит содержимое физики по флагам материала и делает
     physicsObj активной физикой сущности. Задаёт материал стены и начальную
     твёрдую коллизию целой геометрии.
@param renderModel [EN] Source render model whose surface is fractured / [RU] Исходная рендер-модель, чья поверхность дробится
================
*/
void idBrittleFracture::CreateFractures( const idRenderModel *renderModel ) {
	// [EN] Local ints: surface index, triangle index, vertex loop. / [RU] Локальные int: индекс поверхности, индекс треугольника, цикл вершин.
	int i, j, k;
	// [EN] Local pointer: model surface being processed. / [RU] Локальный указатель: обрабатываемая поверхность модели.
	const modelSurface_t *surf;
	// [EN] Local pointer: source vertex. / [RU] Локальный указатель: исходная вершина.
	const idDrawVert *v;
	// [EN] Local winding: triangle polygon passed to Fracture_r. / [RU] Локальный контур: треугольник для Fracture_r.
	idFixedWinding w;

	// [EN] Render model missing? / [RU] Рендер-модель отсутствует?
	if ( !renderModel ) {
		// [EN] Nothing to fracture: return. / [RU] Нечего дробить: выйти.
		return;
	}

	// [EN] Bind multi-static physics object to this entity. / [RU] Привязать мультистатическую физику к сущности.
	physicsObj.SetSelf( this );
	// [EN] Set base physics origin at clip index 0. / [RU] Задать базовый origin физики по индексу клипа 0.
	physicsObj.SetOrigin( GetPhysics()->GetOrigin(), 0 );
	// [EN] Set base physics axis at clip index 0. / [RU] Задать базовую ось физики по индексу клипа 0.
	physicsObj.SetAxis( GetPhysics()->GetAxis(), 0 );

	// [EN] Loop over surfaces: hard-coded to first surface only (original commented-out NumSurfaces call). / [RU] Цикл по поверхностям: жёстко только первая (оригинальный вызов NumSurfaces закомментирован).
	for ( i = 0; i < 1 /*renderModel->NumSurfaces()*/; i++ ) {
		// [EN] Get surface i. / [RU] Получить поверхность i.
		surf = renderModel->Surface( i );
		// [EN] Remember surface shader as wall material. / [RU] Запомнить шейдер поверхности как материал стены.
		material = surf->shader;

		// [EN] Loop over surface triangles by 3 indices. / [RU] Цикл по треугольникам поверхности с шагом 3 индекса.
		for ( j = 0; j < surf->geometry->numIndexes; j += 3 ) {
			// [EN] Clear triangle winding before fill. / [RU] Очистить контур треугольника перед заполнением.
			w.Clear();
			// [EN] Loop over triangle 3 vertices in reverse index order. / [RU] Цикл по 3 вершинам треугольника в обратном порядке индексов.
			for ( k = 0; k < 3; k++ ) {
				// [EN] Get source vertex j+2-k. / [RU] Получить исходную вершину j+2-k.
				v = &surf->geometry->verts[ surf->geometry->indexes[ j + 2 - k ] ];
				// [EN] Add vertex position to winding. / [RU] Добавить позицию вершины в контур.
				w.AddPoint( v->xyz );
				// [EN] Copy texture U coordinate. / [RU] Скопировать текстурную координату U.
				w[k].s = v->st[0];
				// [EN] Copy texture V coordinate. / [RU] Скопировать текстурную координату V.
				w[k].t = v->st[1];
			}
			// [EN] Recursively fracture triangle into shards. / [RU] Рекурсивно раздробить треугольник на осколки.
			Fracture_r( w );
		}
	}

	// [EN] Physics contents inherit material content flags. / [RU] Содержимое физики наследует флаги материала.
	physicsObj.SetContents( material->GetContentFlags() );
	// [EN] Make multi-static physics active physics of the wall. / [RU] Сделать мультистатическую физику активной физикой стены.
	SetPhysics( &physicsObj );
}

/*
================
idBrittleFracture::FindNeighbours
================
*/
/*
================
[EN] idBrittleFracture::FindNeighbours: builds adjacency information for all
     shards by geometric matching of edges. For each shard1 and each edge k
     (points k -> k+1 transformed to world by clip origin/axis), constructs
     four planes: start plane perpendicular to edge direction at p1, end plane
     perpendicular at p2, and two side planes along edge-normal/perp axes
     through p1. For every other shard2 (skipped if already in neighbours),
     checks every edge l of shard2: if p2 is in front of start plane, p1 is in
     front of end plane, and both edge endpoints lie on both side planes
     within 0.1 tolerance, records shard2 as neighbour of shard1, marks
     edgeHasNeighbour[k] true, adds reciprocal neighbour link and marks
     shard2's edge flag. At end of all edges, sets shard1->atEdge=true if some
     edge has no neighbour (outer boundary), otherwise false. Connectivity is
     later used by DropFloatingIslands/Shatter to drop unsupported pieces.
[RU] idBrittleFracture::FindNeighbours: строит связи соседства осколков
     геометрическим совпадением рёбер. Для каждого shard1 и ребра k (точки k ->
     k+1 в мире через clip origin/axis) строит четыре плоскости: старт —
     перпендикулярно направлению ребра в p1, конец — перпендикулярно в p2, и две
     боковые вдоль нормали/перпендикуляра ребра через p1. Для каждого другого
     shard2 (пропуская уже связанных) проверяет каждое ребро l: если p2 спереди
     стартовой, p1 спереди концевой, а обе точки ребра лежат на обеих боковых
     плоскостях с допуском 0.1, добавляет shard2 в соседи shard1, помечает
     edgeHasNeighbour[k], добавляет обратную связь и флаг ребра shard2. В конце
     для всех рёбер ставит shard1->atEdge=true, если часть рёбер без соседа
     (внешняя граница), иначе false. Связность затем используется в
     DropFloatingIslands/Shatter для сброса кусков без опоры.
================
*/
void idBrittleFracture::FindNeighbours( void ) {
	// [EN] Local ints: loops over shards, edges and neighbour lists. / [RU] Локальные int: циклы по осколкам, рёбрам и спискам соседей.
	int i, j, k, l;
	// [EN] Local vectors: edge endpoints and edge direction. / [RU] Локальные векторы: концы ребра и его направление.
	idVec3 p1, p2, dir;
	// [EN] Local matrix: basis built from edge direction. / [RU] Локальная матрица: базис из направления ребра.
	idMat3 axis;
	// [EN] Local planes: four boundary planes defining an edge segment. / [RU] Локальные плоскости: четыре границы, задающие отрезок ребра.
	idPlane plane[4];

	// [EN] Loop over first shard shard1. / [RU] Цикл по первому осколку shard1.
	for ( i = 0; i < shards.Num(); i++ ) {

		// [EN] shard1 pointer from list. / [RU] Указатель shard1 из списка.
		shard_t *shard1 = shards[i];
		// [EN] shard1 winding reference. / [RU] Ссылка на контур shard1.
		const idWinding &w1 = shard1->winding;
		// [EN] World origin of shard1 clip model. / [RU] Мировой origin клип-модели shard1.
		const idVec3 &origin1 = shard1->clipModel->GetOrigin();
		// [EN] World axis of shard1 clip model. / [RU] Мировая ось клип-модели shard1.
		const idMat3 &axis1 = shard1->clipModel->GetAxis();

		// [EN] Loop over each edge k of shard1 winding. / [RU] Цикл по рёбрам k контура shard1.
		for ( k = 0; k < w1.GetNumPoints(); k++ ) {

			// [EN] Edge start point p1 in world space. / [RU] Начальная точка ребра p1 в мире.
			p1 = origin1 + w1[k].ToVec3() * axis1;
			// [EN] Edge end point p2 (next point, wrap-around) in world space. / [RU] Конечная точка ребра p2 (следующая точка, с заворотом) в мире.
			p2 = origin1 + w1[(k+1)%w1.GetNumPoints()].ToVec3() * axis1;
			// [EN] Edge vector p2-p1. / [RU] Вектор ребра p2-p1.
			dir = p2 - p1;
			// [EN] Normalize edge direction. / [RU] Нормализовать направление ребра.
			dir.Normalize();
			// [EN] Build orthonormal basis from edge direction. / [RU] Построить ортонормированный базис из направления ребра.
			axis = dir.ToMat3();

			// [EN] Plane 0 normal along edge direction. / [RU] Нормаль плоскости 0 вдоль ребра.
			plane[0].SetNormal( dir );
			// [EN] Plane 0 starts at p1. / [RU] Плоскость 0 проходит через p1.
			plane[0].FitThroughPoint( p1 );
			// [EN] Plane 1 normal opposite edge direction. / [RU] Нормаль плоскости 1 противоположна ребру.
			plane[1].SetNormal( -dir );
			// [EN] Plane 1 ends at p2. / [RU] Плоскость 1 проходит через p2.
			plane[1].FitThroughPoint( p2 );
			// [EN] Side plane 2 normal from edge basis axis 1. / [RU] Нормаль боковой плоскости 2 из оси 1 базиса ребра.
			plane[2].SetNormal( axis[1] );
			// [EN] Plane 2 passes through p1. / [RU] Плоскость 2 проходит через p1.
			plane[2].FitThroughPoint( p1 );
			// [EN] Side plane 3 normal from edge basis axis 2. / [RU] Нормаль боковой плоскости 3 из оси 2 базиса ребра.
			plane[3].SetNormal( axis[2] );
			// [EN] Plane 3 passes through p1. / [RU] Плоскость 3 проходит через p1.
			plane[3].FitThroughPoint( p1 );

			// [EN] Loop over candidate second shard shard2. / [RU] Цикл по кандидату shard2.
			for ( j = 0; j < shards.Num(); j++ ) {

				// [EN] Skip same shard. / [RU] Пропустить тот же осколок.
				if ( i == j ) {
					// [EN] Next shard. / [RU] Следующий осколок.
					continue;
				}

				// [EN] shard2 pointer. / [RU] Указатель shard2.
				shard_t *shard2 = shards[j];

				// [EN] Check if shard2 already linked to shard1. / [RU] Проверить, связан ли shard2 с shard1.
				for ( l = 0; l < shard1->neighbours.Num(); l++ ) {
					// [EN] Found existing neighbour link? / [RU] Найдена существующая связь?
					if ( shard1->neighbours[l] == shard2 ) {
						// [EN] Stop search. / [RU] Прекратить поиск.
						break;
					}
				}
				// [EN] Link already existed? / [RU] Связь уже была?
				if ( l < shard1->neighbours.Num() ) {
					// [EN] Skip already-linked shard2. / [RU] Пропустить уже связанный shard2.
					continue;
				}

				// [EN] shard2 winding reference. / [RU] Ссылка на контур shard2.
				const idWinding &w2 = shard2->winding;
				// [EN] World origin of shard2 clip. / [RU] Мировой origin клипа shard2.
				const idVec3 &origin2 = shard2->clipModel->GetOrigin();
				// [EN] World axis of shard2 clip. / [RU] Мировая ось клипа shard2.
				const idMat3 &axis2 = shard2->clipModel->GetAxis();

				// [EN] Loop over shard2 edges backwards. / [RU] Цикл по рёбрам shard2 в обратном порядке.
				for ( l = w2.GetNumPoints()-1; l >= 0; l-- ) {
					// [EN] End point p1 of candidate edge l in world. / [RU] Конечная точка p1 ребра-кандидата l в мире.
					p1 = origin2 + w2[l].ToVec3() * axis2;
					// [EN] Start point p2 (previous point wrap-around). / [RU] Начальная точка p2 (предыдущая с заворотом).
					p2 = origin2 + w2[(l-1+w2.GetNumPoints())%w2.GetNumPoints()].ToVec3() * axis2;
					// [EN] Candidate edge spans between start/end planes within tolerance 0.1? / [RU] Ребро-кандидат лежит между стартовой/концевой плоскостями с допуском 0.1?
					if ( plane[0].Side( p2, 0.1f ) == SIDE_FRONT && plane[1].Side( p1, 0.1f ) == SIDE_FRONT ) {
						// [EN] p1 lies on both side planes within 0.1? / [RU] p1 лежит на обеих боковых плоскостях с допуском 0.1?
						if ( plane[2].Side( p1, 0.1f ) == SIDE_ON && plane[3].Side( p1, 0.1f ) == SIDE_ON ) {
							// [EN] p2 also lies on both side planes within 0.1? / [RU] p2 тоже лежит на обеих боковых плоскостях с допуском 0.1?
							if ( plane[2].Side( p2, 0.1f ) == SIDE_ON && plane[3].Side( p2, 0.1f ) == SIDE_ON ) {
								// [EN] Record shard2 as neighbour of shard1. / [RU] Записать shard2 как соседа shard1.
								shard1->neighbours.Append( shard2 );
								// [EN] Mark edge k of shard1 as shared with neighbour. / [RU] Пометить ребро k shard1 как общее с соседом.
								shard1->edgeHasNeighbour[k] = true;
								// [EN] Add reciprocal link shard1 to shard2. / [RU] Добавить обратную связь shard1 в shard2.
								shard2->neighbours.Append( shard1 );
								// [EN] Mark matching edge index of shard2 as shared. / [RU] Пометить соответствующее ребро shard2 как общее.
								shard2->edgeHasNeighbour[(l-1+w2.GetNumPoints())%w2.GetNumPoints()] = true;
								// [EN] One matching edge enough: stop checking further edges of shard2. / [RU] Достаточно одного совпавшего ребра: прекратить перебор рёбер shard2.
								break;
							}
						}
					}
				}
			}
		}

		// [EN] Scan all edges of shard1 to see whether any lacks neighbour (outer edge). / [RU] Пройти рёбра shard1 в поиске ребра без соседа (внешняя граница).
		for ( k = 0; k < w1.GetNumPoints(); k++ ) {
			// [EN] Edge k has no neighbour? / [RU] У ребра k нет соседа?
			if ( !shard1->edgeHasNeighbour[k] ) {
				// [EN] Stop at first outer edge. / [RU] Остановиться на первом внешнем ребре.
				break;
			}
		}
		// [EN] Found an edge without neighbour before end? / [RU] Найдено ребро без соседа до конца?
		if ( k < w1.GetNumPoints() ) {
			// [EN] Shard lies on outer boundary of surface. / [RU] Осколок лежит на внешней границе поверхности.
			shard1->atEdge = true;
		// [EN] All edges shared (interior shard). / [RU] Все рёбра общие (внутренний осколок).
		} else {
			// [EN] Interior shard is not on outer boundary. / [RU] Внутренний осколок не на внешней границе.
			shard1->atEdge = false;
		}
	}
}

/*
================
idBrittleFracture::Event_Activate
================
*/
/*
================
[EN] idBrittleFracture::Event_Activate: EV_Activate handler for map/script
     activation. Re-enables fracture (disableFracture=false); if wall health
     is already <= 0, immediately calls Break() to make it broken/passable and
     fire no targets itself. Lets a map event allow or force a wall to break.
[RU] idBrittleFracture::Event_Activate: обработчик EV_Activate для активации
     картой/скриптом. Снова разрешает разрушение (disableFracture=false);
     если здоровье стены уже <= 0, сразу вызывает Break(), делая её
     разрушенной/проходимой (цели сам не активирует). Позволяет событию карты
     разрешить или принудительно сломать стену.
@param activator [EN] Entity that activated the wall / [RU] Сущность, активировавшая стену
================
*/
void idBrittleFracture::Event_Activate( idEntity *activator ) {
	// [EN] Allow fracture again. / [RU] Снова разрешить разрушение.
	disableFracture = false;
	// [EN] Wall health already zero or negative? / [RU] Здоровье стены уже <= 0?
	if ( health <= 0 ) {
		// [EN] Mark wall broken and passable now. / [RU] Сразу пометить стену разрушенной и проходимой.
		Break();
	}
}

/*
================
idBrittleFracture::Event_Touch
================
*/
/*
================
[EN] idBrittleFracture::Event_Touch: EV_Touch handler for a body touching the
     already broken wall. Returns if wall is not broken or if trace shard id
     is outside shards range. Takes the touched shard's clip origin as point
     and computes impulse = other entity's linear velocity * its mass, then
     calls Shatter(point, impulse, gameLocal.time), knocking nearby debris
     loose with realistic momentum. Gameplay: walking/running through broken
     shards pushes more pieces down.
[RU] idBrittleFracture::Event_Touch: обработчик EV_Touch для тела, касающегося
     уже разрушенной стены. Выходит, если стена не разрушена или id осколка в
     trace вне диапазона. Берёт origin клипа задетого осколка как point и
     считает импульс = линейная скорость сущности * её масса, затем вызывает
     Shatter(point, impulse, gameLocal.time), расшевеливая ближние обломки
     реалистичным импульсом. В игре: проход/бег через обломки сбивает новые
     куски.
@param other [EN] Entity touching the wall / [RU] Сущность, касающаяся стены
@param trace [EN] Collision trace; trace->c.id is shard index / [RU] Трассировка; trace->c.id — индекс осколка
================
*/
void idBrittleFracture::Event_Touch( idEntity *other, trace_t *trace ) {
	// [EN] Local vectors: impact point and computed impulse. / [RU] Локальные векторы: точка удара и вычисленный импульс.
	idVec3 point, impulse;

	// [EN] Wall not broken yet? / [RU] Стена ещё не разрушена?
	if ( !IsBroken() ) {
		// [EN] Ignore touches on intact wall. / [RU] Игнорировать касания целой стены.
		return;
	}

	// [EN] Touched shard id invalid or out of range? / [RU] Id задетого осколка неверен или вне диапазона?
	if ( trace->c.id < 0 || trace->c.id >= shards.Num() ) {
		// [EN] Ignore invalid trace id. / [RU] Игнорировать неверный id трассировки.
		return;
	}

	// [EN] Use origin of touched shard clip model as shatter center. / [RU] Использовать origin клип-модели задетого осколка как центр разрушения.
	point = shards[trace->c.id]->clipModel->GetOrigin();
	// [EN] Momentum impulse = other linear velocity * mass. / [RU] Импульс = линейная скорость other * масса.
	impulse = other->GetPhysics()->GetLinearVelocity() * other->GetPhysics()->GetMass();

	// [EN] Shatter wall around touched shard with that momentum. / [RU] Расколоть стену вокруг задетого осколка этим импульсом.
	Shatter( point, impulse, gameLocal.time );
}

/*
================
idBrittleFracture::ClientPredictionThink
================
*/
/*
================
[EN] idBrittleFracture::ClientPredictionThink: client-side prediction tick.
     Because fracture state is not sent via snapshots, it returns unless
     gameLocal.isNewFrame is true (only thinks forward once per new client
     frame), then calls Think() to simulate debris/fading/bounds locally so
     destroyed walls look smooth on clients.
[RU] idBrittleFracture::ClientPredictionThink: тик клиентского предсказания.
     Поскольку состояние разлома не передаётся снапшотами, выходит, если
     gameLocal.isNewFrame == false (обновляется только раз за новый кадр
     клиента), затем вызывает Think() для локальной симуляции обломков/
     затухания/bounds, чтобы разрушенные стены выглядели плавно у клиентов.
================
*/
void idBrittleFracture::ClientPredictionThink( void ) {
	// only think forward because the state is not synced through snapshots
	// [EN] Existing comment above translated: only think on a new frame because state is not synced via snapshots. / [RU] Перевод комментария выше: обновляться только на новом кадре, т.к. состояние не синхронизируется снапшотами.
	if ( !gameLocal.isNewFrame ) {
		// [EN] Not a new frame: skip Think. / [RU] Не новый кадр: пропустить Think.
		return;
	}

	// [EN] Run local Think for prediction. / [RU] Выполнить локальный Think для предсказания.
	Think();
}

/*
================
idBrittleFracture::ClientReceiveEvent
================
*/
/*
================
[EN] idBrittleFracture::ClientReceiveEvent: handles server-replicated
     fracture events on clients. EVENT_PROJECT_DECAL reads point xyz and dir
     xyz floats from msg and calls ProjectDecal(point, dir, time, NULL) (default
     sound, no server re-broadcast since client is not server). EVENT_SHATTER
     reads point/impulse floats and calls Shatter(point, dir, time) locally so
     clients see shards detach in the same place. Other events go to
     idEntity::ClientReceiveEvent. Each known event returns true; trailing
     return false is unreachable fallback. Keeps multiplayer/non-predicted
     clients in sync with wall damage and destruction.
[RU] idBrittleFracture::ClientReceiveEvent: обрабатывает реплицированные
     сервером события разлома у клиентов. EVENT_PROJECT_DECAL читает из msg
     float-координаты point xyz и dir xyz и вызывает ProjectDecal(point, dir,
     time, NULL) (звук по умолчанию, без повторной рассылки, т.к. клиент не
     сервер). EVENT_SHATTER читает point/impulse и локально вызывает
     Shatter(point, dir, time), чтобы клиенты видели отрыв осколков в том же
     месте. Остальные события передаются в idEntity::ClientReceiveEvent.
     Известные события возвращают true; завершающий return false недостижим.
     Синхронизирует повреждения/разрушение стены у клиентов.
@param event [EN] Event id / [RU] Id события
@param time [EN] Event game time / [RU] Игровое время события
@param msg [EN] Event payload message / [RU] Сообщение с данными события
@return [EN] true if event handled / [RU] true, если событие обработано
================
*/
bool idBrittleFracture::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	// [EN] Local vectors: decoded point and direction/impulse. / [RU] Локальные векторы: декодированные точка и направление/импульс.
	idVec3 point, dir;

	// [EN] Dispatch by network event id. / [RU] Диспетчеризация по id сетевого события.
	switch( event ) {
		// [EN] Case: server asks client to draw decal. / [RU] Ветка: сервер просит клиента нарисовать декаль.
		case EVENT_PROJECT_DECAL: {
			// [EN] Read point X float. / [RU] Прочитать X точки.
			point[0] = msg.ReadFloat();
			// [EN] Read point Y float. / [RU] Прочитать Y точки.
			point[1] = msg.ReadFloat();
			// [EN] Read point Z float. / [RU] Прочитать Z точки.
			point[2] = msg.ReadFloat();
			// [EN] Read direction X float. / [RU] Прочитать X направления.
			dir[0] = msg.ReadFloat();
			// [EN] Read direction Y float. / [RU] Прочитать Y направления.
			dir[1] = msg.ReadFloat();
			// [EN] Read direction Z float. / [RU] Прочитать Z направления.
			dir[2] = msg.ReadFloat();
			// [EN] Project decal locally with default sound (NULL damageDefName). / [RU] Спроецировать декаль локально со звуком по умолчанию (NULL damageDefName).
			ProjectDecal( point, dir, time, NULL );
			// [EN] EVENT_PROJECT_DECAL handled. / [RU] EVENT_PROJECT_DECAL обработано.
			return true;
		}
		// [EN] Case: server asks client to shatter wall. / [RU] Ветка: сервер просит клиента расколоть стену.
		case EVENT_SHATTER: {
			// [EN] Read shatter point X. / [RU] Прочитать X точки разрушения.
			point[0] = msg.ReadFloat();
			// [EN] Read shatter point Y. / [RU] Прочитать Y точки разрушения.
			point[1] = msg.ReadFloat();
			// [EN] Read shatter point Z. / [RU] Прочитать Z точки разрушения.
			point[2] = msg.ReadFloat();
			// [EN] Read impulse X. / [RU] Прочитать X импульса.
			dir[0] = msg.ReadFloat();
			// [EN] Read impulse Y. / [RU] Прочитать Y импульса.
			dir[1] = msg.ReadFloat();
			// [EN] Read impulse Z. / [RU] Прочитать Z импульса.
			dir[2] = msg.ReadFloat();
			// [EN] Shatter locally around point with decoded impulse. / [RU] Расколоть локально вокруг точки декодированным импульсом.
			Shatter( point, dir, time );
			// [EN] EVENT_SHATTER handled. / [RU] EVENT_SHATTER обработано.
			return true;
		}
		// [EN] Other event ids. / [RU] Остальные id событий.
		default: {
			// [EN] Delegate unknown event to base idEntity handler. / [RU] Передать неизвестное событие базовому idEntity.
			return idEntity::ClientReceiveEvent( event, time, msg );
		}
	}
	// [EN] Fallback return false if switch ends without return (unreachable in stock). / [RU] Запасной return false, если switch завершился без return (в стоке недостижимо).
	return false;
}
