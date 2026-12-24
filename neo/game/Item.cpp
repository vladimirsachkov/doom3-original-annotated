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
[EN] File overview (Item.cpp): pickup/use item classes and map-logic
     helpers. idItem is a trigger-volume pickup given to a player via
     GiveToPlayer/Pickup; it plays pickup/respawn sounds, activates targets,
     hides/respawns, optionally spins/bobs and (normally disabled) pulses a
     highlight shell; networking replicates hidden state and pickup/respawn
     events. idItemPowerup grants a timed player power-up. idObjective shows a
     HUD objective with camera screenshot and enables matching
     idObjectiveComplete. idVideoCDItem/idPDAItem give videos/PDAs.
     idMoveableItem is a rigid-body pickup with a separate trigger clip,
     optional smoke trail, gib support and static DropItem/DropItems helpers
     that spawn dropped equipment from entity keys. idMoveablePDAItem gives a
     PDA. idItemRemover removes inventory items; idObjectiveComplete removes
     and completes objectives. Gameplay effect: loot/health/ammo/power-ups,
     PDAs/videos, objectives, dropped items and scripted map logic.
[RU] Обзор файла (Item.cpp): классы подбираемых/используемых предметов и
     служебные сущности карты. idItem — подбираемый триггерный объём,
     выдаваемый игроку через GiveToPlayer/Pickup; играет звуки подбора/
     респауна, активирует цели, скрывается/возрождается, опционально вращается/
     покачивается и (обычно отключено) пульсирует оболочкой подсветки; сеть
     передаёт скрытость и события подбора/респауна. idItemPowerup выдаёт
     временный усилитель игроку. idObjective показывает задачу HUD со
     скриншотом камеры и включает подходящую idObjectiveComplete.
     idVideoCDItem/idPDAItem выдают видео/КПК. idMoveableItem — физический
     подбираемый предмет с отдельным клипом-триггером, дымовым следом, gib и
     статическими DropItem/DropItems, создающими выброшенное снаряжение из
     ключей сущности. idMoveablePDAItem выдаёт КПК. idItemRemover удаляет
     предметы инвентаря; idObjectiveComplete удаляет и завершает задачи.
     Игровой эффект: добыча/здоровье/патроны/усилители, КПК/видео, задачи,
     выброшенные предметы и скриптовая логика карты.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления).
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: entities, player, physics, HUD, camera/render, decls and effects used by items. / [RU] Главный заголовок игры: сущности, игрок, физика, HUD, камера/рендер, декларации и эффекты предметов.
#include "Game_local.h"


/*
=============================================================================
[EN] Section: idItem - base pickup item entity and its event definitions.
[RU] Раздел: idItem - базовый подбираемый предмет и определения его событий.
=============================================================================
*/
/*
===============================================================================

  idItem

===============================================================================
*/

// [EN] Internal event EV_DropToFloor ("<dropToFloor>"): drops item down by trace (or physics for moveable item). / [RU] Внутреннее событие EV_DropToFloor ("<dropToFloor>"): опускает предмет трассировкой (или физикой у moveable item).
const idEventDef EV_DropToFloor( "<dropToFloor>" );
// [EN] Event EV_RespawnItem ("respawn"): triggers item respawn (can be called by scripts/maps). / [RU] Событие EV_RespawnItem ("respawn"): запускает респаун предмета (может вызываться скриптами/картами).
const idEventDef EV_RespawnItem( "respawn" );
// [EN] Internal event EV_RespawnFx ("<respawnFx>"): starts respawn visual effect shortly before item returns. / [RU] Внутреннее событие EV_RespawnFx ("<respawnFx>"): запускает эффект респауна незадолго до возвращения предмета.
const idEventDef EV_RespawnFx( "<respawnFx>" );
// [EN] Internal event EV_GetPlayerPos ("<getplayerpos>"): records player position and schedules objective hide polling. / [RU] Внутреннее событие EV_GetPlayerPos ("<getplayerpos>"): запоминает позицию игрока и запускает опрос скрытия задачи.
const idEventDef EV_GetPlayerPos( "<getplayerpos>" );
// [EN] Internal event EV_HideObjective ("<hideobjective>", arg 'e' entity): checks if player moved away and hides objective. / [RU] Внутреннее событие EV_HideObjective ("<hideobjective>", аргумент 'e' сущность): проверяет уход игрока и скрывает задачу.
const idEventDef EV_HideObjective( "<hideobjective>", "e" );
// [EN] Internal event EV_CamShot ("<camshot>"): captures a 256x256 screenshot from the objective camera. / [RU] Внутреннее событие EV_CamShot ("<camshot>"): делает скриншот 256x256 с камеры задачи.
const idEventDef EV_CamShot( "<camshot>" );

/*
================
[EN] idItem class registration and event table: maps drop-to-floor,
     touch (pickup by player), activation/trigger, respawn, and respawn fx
     events to idItem handlers. Defines how items react to map/script/network
     gameplay triggers.
[RU] Регистрация класса idItem и таблица событий: связывает drop-to-floor,
     касание (подбор игроком), активацию/триггер, респаун и эффект респауна с
     обработчиками idItem. Определяет реакцию предметов на триггеры карты/
     скриптов/сети.
================
*/
// [EN] Register idItem as subclass of idEntity. / [RU] Зарегистрировать idItem как наследника idEntity.
CLASS_DECLARATION( idEntity, idItem )
	// [EN] Map EV_DropToFloor to Event_DropToFloor. / [RU] Связать EV_DropToFloor с Event_DropToFloor.
	EVENT( EV_DropToFloor,		idItem::Event_DropToFloor )
	// [EN] Map EV_Touch to Event_Touch (player pickup on touch). / [RU] Связать EV_Touch с Event_Touch (подбор игроком при касании).
	EVENT( EV_Touch,			idItem::Event_Touch )
	// [EN] Map EV_Activate to Event_Trigger (script/map activation or triggerFirst arming). / [RU] Связать EV_Activate с Event_Trigger (активация скриптом/картой или взвод triggerFirst).
	EVENT( EV_Activate,			idItem::Event_Trigger )
	// [EN] Map EV_RespawnItem to Event_Respawn. / [RU] Связать EV_RespawnItem с Event_Respawn.
	EVENT( EV_RespawnItem,		idItem::Event_Respawn )
	// [EN] Map EV_RespawnFx to Event_RespawnFx. / [RU] Связать EV_RespawnFx с Event_RespawnFx.
	EVENT( EV_RespawnFx,		idItem::Event_RespawnFx )
// [EN] Close idItem event table. / [RU] Закрыть таблицу событий idItem.
END_CLASS


/*
================
idItem::idItem
================
*/
/*
================
[EN] idItem::idItem: constructor. Initializes spin=false, highlight shell
     cache (inView=false, inViewTime=0, lastCycle=0, lastRenderViewTime=-1),
     itemShellHandle=-1, shellMaterial=NULL, orgOrigin=0, canPickUp=true and
     enables network sync (hidden bit/events replicated). Spawn() later reads
     spawnargs and configures trigger/physics.
[RU] idItem::idItem: конструктор. Инициализирует spin=false, кэш оболочки
     подсветки (inView=false, inViewTime=0, lastCycle=0,
     lastRenderViewTime=-1), itemShellHandle=-1, shellMaterial=NULL,
     orgOrigin=0, canPickUp=true и включает сетевую синхронизацию (бит
     скрытости/события). Spawn() позже читает spawnargs и настраивает триггер.
================
*/
idItem::idItem() {
	// [EN] Item does not spin/bob by default. / [RU] Предмет по умолчанию не вращается/не покачивается.
	spin = false;
	// [EN] Item not currently in view center. / [RU] Предмет сейчас не в центре вида.
	inView = false;
	// [EN] Pulse cycle timer starts at 0. / [RU] Таймер цикла пульсации начинается с 0.
	inViewTime = 0;
	// [EN] Last completed pulse cycle = 0. / [RU] Последний завершённый цикл пульсации = 0.
	lastCycle = 0;
	// [EN] No render view processed yet (-1). / [RU] Вид рендера ещё не обрабатывался (-1).
	lastRenderViewTime = -1;
	// [EN] No highlight shell render entity. / [RU] Нет сущности рендера оболочки подсветки.
	itemShellHandle = -1;
	// [EN] No shell material loaded yet. / [RU] Материал оболочки ещё не загружен.
	shellMaterial = NULL;
	// [EN] Original origin vector starts at zero. / [RU] Исходный origin в нуле.
	orgOrigin.Zero();
	// [EN] Pickup allowed by default until Spawn restricts. / [RU] Подбор разрешён по умолчанию до ограничений Spawn.
	canPickUp = true;
	// [EN] Enable network sync for hidden state and pickup events. / [RU] Включить сетевую синхронизацию скрытости и событий подбора.
	fl.networkSync = true;
}

/*
================
idItem::~idItem
================
*/
/*
================
[EN] idItem::~idItem: destructor. If highlight shell render entity exists
     (itemShellHandle != -1), frees it from gameRenderWorld to avoid dangling
     render entity/leak when item is deleted.
[RU] idItem::~idItem: деструктор. Если сущность рендера оболочки подсветки
     создана (itemShellHandle != -1), освобождает её в gameRenderWorld, чтобы
     не оставалось висячей сущности/утечки при удалении предмета.
================
*/
idItem::~idItem() {
	// remove the highlight shell
	// [EN] Existing comment "remove the highlight shell" translated: free shell if it was added. / [RU] Перевод комментария «remove the highlight shell»: освободить оболочку, если она добавлялась.
	if ( itemShellHandle != -1 ) {
		// [EN] Free shell render entity from render world. / [RU] Освободить сущность рендера оболочки.
		gameRenderWorld->FreeEntityDef( itemShellHandle );
	}
}

/*
================
idItem::Save
================
*/
/*
================
[EN] idItem::Save: saves pickup state: orgOrigin, spin/pulse/canPickUp
     flags, shellMaterial and highlight cache (inView, inViewTime, lastCycle,
     lastRenderViewTime). Restore() resumes item animation/pickup state after
     loading a saved game.
[RU] idItem::Save: сохраняет состояние предмета: orgOrigin, флаги spin/pulse/
     canPickUp, shellMaterial и кэш подсветки (inView, inViewTime, lastCycle,
     lastRenderViewTime). Restore() продолжает анимацию/подбор после загрузки.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idItem::Save( idSaveGame *savefile ) const {

	// [EN] Save original anchor origin. / [RU] Сохранить исходный origin привязки.
	savefile->WriteVec3( orgOrigin );
	// [EN] Save spin flag. / [RU] Сохранить флаг spin.
	savefile->WriteBool( spin );
	// [EN] Save pulse flag. / [RU] Сохранить флаг pulse.
	savefile->WriteBool( pulse );
	// [EN] Save pickup permission flag. / [RU] Сохранить флаг canPickUp.
	savefile->WriteBool( canPickUp );

	// [EN] Save highlight shell material pointer. / [RU] Сохранить материал оболочки shellMaterial.
	savefile->WriteMaterial( shellMaterial );

	// [EN] Save inView cache bool. / [RU] Сохранить кэш inView.
	savefile->WriteBool( inView );
	// [EN] Save pulse cycle start time. / [RU] Сохранить время старта цикла пульсации.
	savefile->WriteInt( inViewTime );
	// [EN] Save last completed cycle index. / [RU] Сохранить номер последнего цикла.
	savefile->WriteInt( lastCycle );
	// [EN] Save last render view timestamp. / [RU] Сохранить метку последнего вида рендера.
	savefile->WriteInt( lastRenderViewTime );
}

/*
================
idItem::Restore
================
*/
/*
================
[EN] idItem::Restore: reads fields written by idItem::Save in same order
     (orgOrigin, spin, pulse, canPickUp, shellMaterial, inView, inViewTime,
     lastCycle, lastRenderViewTime); resets itemShellHandle=-1 so Present()
     recreates the highlight shell if needed after load.
[RU] idItem::Restore: читает поля idItem::Save в том же порядке (orgOrigin,
     spin, pulse, canPickUp, shellMaterial, inView, inViewTime, lastCycle,
     lastRenderViewTime); сбрасывает itemShellHandle=-1, чтобы Present() заново
     создал оболочку подсветки при необходимости после загрузки.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idItem::Restore( idRestoreGame *savefile ) {

	// [EN] Restore original origin. / [RU] Восстановить orgOrigin.
	savefile->ReadVec3( orgOrigin );
	// [EN] Restore spin flag. / [RU] Восстановить spin.
	savefile->ReadBool( spin );
	// [EN] Restore pulse flag. / [RU] Восстановить pulse.
	savefile->ReadBool( pulse );
	// [EN] Restore canPickUp flag. / [RU] Восстановить canPickUp.
	savefile->ReadBool( canPickUp );

	// [EN] Restore shell material. / [RU] Восстановить shellMaterial.
	savefile->ReadMaterial( shellMaterial );

	// [EN] Restore inView state. / [RU] Восстановить inView.
	savefile->ReadBool( inView );
	// [EN] Restore inViewTime. / [RU] Восстановить inViewTime.
	savefile->ReadInt( inViewTime );
	// [EN] Restore lastCycle. / [RU] Восстановить lastCycle.
	savefile->ReadInt( lastCycle );
	// [EN] Restore lastRenderViewTime. / [RU] Восстановить lastRenderViewTime.
	savefile->ReadInt( lastRenderViewTime );

	// [EN] Reset render-world shell handle; recreated later. / [RU] Сбросить хэндл оболочки в мире рендера; пересоздаётся позже.
	itemShellHandle = -1;
}

/*
================
idItem::UpdateRenderEntity
================
*/
/*
================
[EN] idItem::UpdateRenderEntity: per-view highlight shell callback. Skips if
     lastRenderViewTime equals renderView->time (once per view frame), then
     updates cache. Computes normalized direction from view origin to shell
     origin and dot d with view forward axis. Pulse runs in 2-second cycles
     (cycle = (time-inViewTime)/2000). If d > 0.94 (near view center): when
     entering view sets inView=true, and if cycle > lastCycle restarts cycle
     (inViewTime=now, cycle=0). If not near center while inView: sets
     inView=false and lastCycle=ceil(cycle). If !inView and cycle > lastCycle,
     fades shell shaderParams[4] to 0; otherwise fractional cycle pulses:
     <0.1 -> cycle*10 ramp up (0.1 s), <0.2 -> 1.0, <0.3 -> 1-(cycle-0.2)*10
     ramp down, else 0 (off between pulses). Returns true so renderer updates
     every view where item was near/processed. Visual glow cue for pickups.
[RU] idItem::UpdateRenderEntity: колбэк оболочки подсветки для вида. Выходит,
     если lastRenderViewTime == renderView->time (раз за кадр вида), затем
     обновляет кэш. Считает нормированное направление от view origin к origin
     оболочки и скалярное произведение d с осью взгляда. Пульсация идёт
     2-секундными циклами (cycle=(time-inViewTime)/2000). При d>0.94 (предмет
     близко к центру вида): при входе в вид ставит inView=true, а если
     cycle>lastCycle — перезапускает цикл (inViewTime=сейчас, cycle=0). Если
     предмет ушёл из центра при inView: inView=false, lastCycle=ceil(cycle).
     При !inView и cycle>lastCycle гасит shaderParams[4]=0; иначе по дробной
     части цикла пульсирует: <0.1 -> cycle*10 (нарастание 0.1 с), <0.2 -> 1.0,
     <0.3 -> 1-(cycle-0.2)*10 (спад), иначе 0 (пауза между импульсами).
     Возвращает true, чтобы рендерер обновил оболочку. Визуальная подсказка
     для подбираемых предметов.
@param renderEntity [EN] Shell render entity whose shaderParms[4] is set / [RU] Сущность рендера оболочки, чей shaderParms[4] задаётся
@param renderView [EN] Current view (origin, forward axis, time ms) / [RU] Текущий вид (origin, ось взгляда, время мс)
@return [EN] true if shader params should be updated / [RU] true, если параметры шейдера нужно обновить
================
*/
bool idItem::UpdateRenderEntity( renderEntity_s *renderEntity, const renderView_t *renderView ) const {

	// [EN] Already processed this exact render view time? / [RU] Это время вида уже обработано?
	if ( lastRenderViewTime == renderView->time ) {
		// [EN] Skip duplicate update within one view frame. / [RU] Пропустить повторное обновление в одном кадре вида.
		return false;
	}

	// [EN] Remember processed view time. / [RU] Запомнить обработанное время вида.
	lastRenderViewTime = renderView->time;

	// check for glow highlighting if near the center of the view
	// [EN] Existing comment above translated: direction from camera view origin to item shell origin. / [RU] Перевод комментария выше: направление от точки обзора камеры к origin оболочки предмета.
	idVec3 dir = renderEntity->origin - renderView->vieworg;
	// [EN] Normalize view-to-item direction. / [RU] Нормализовать направление от вида к предмету.
	dir.Normalize();
	// [EN] Local dot product d: 1.0 = item dead center in view. / [RU] Локальное скалярное произведение d: 1.0 = предмет точно в центре вида.
	float d = dir * renderView->viewaxis[0];

	// two second pulse cycle
	// [EN] Existing comment "two second pulse cycle" translated: continuous cycle counter in 2 s units since inViewTime. / [RU] Перевод комментария «two second pulse cycle»: непрерывный счётчик циклов по 2 с от inViewTime.
	float cycle = ( renderView->time - inViewTime ) / 2000.0f;

	// [EN] Item near view center (cos angle > 0.94)? / [RU] Предмет близко к центру вида (cos угла > 0.94)?
	if ( d > 0.94f ) {
		// [EN] Was not in center previously? / [RU] Ранее не был в центре?
		if ( !inView ) {
			// [EN] Mark item in view. / [RU] Отметить предмет в центре вида.
			inView = true;
			// [EN] Pulse advanced beyond last completed cycle? / [RU] Пульсация ушла дальше последнего завершённого цикла?
			if ( cycle > lastCycle ) {
				// restart at the beginning
				// [EN] Existing comment "restart at the beginning" translated: reset cycle start to current time. / [RU] Перевод комментария «restart at the beginning»: сбросить начало цикла на текущее время.
				inViewTime = renderView->time;
				// [EN] Start fractional cycle from zero. / [RU] Начать дробную часть цикла с нуля.
				cycle = 0.0f;
			}
		}
	// [EN] Item left view center. / [RU] Предмет ушёл из центра вида.
	} else {
		// [EN] Was previously in view? / [RU] Ранее был в центре вида?
		if ( inView ) {
			// [EN] Mark item out of view. / [RU] Отметить предмет вне центра вида.
			inView = false;
			// [EN] Remember ceil(cycle) as last cycle so fade-out completes current pulse. / [RU] Запомнить ceil(cycle) как последний цикл, чтобы гашение завершило текущий импульс.
			lastCycle = ceil( cycle );
		}
	}

	// fade down after the last pulse finishes
	// [EN] Existing comment above translated: after last pulse when item not in view, fade shell brightness to zero. / [RU] Перевод комментария выше: после последнего импульса вне вида погасить яркость оболочки в ноль.
	if ( !inView && cycle > lastCycle ) {
		// [EN] Shell brightness off. / [RU] Яркость оболочки выключена.
		renderEntity->shaderParms[4] = 0.0f;
	// [EN] Item in view or pulse still active. / [RU] Предмет в центре вида или импульс ещё активен.
	} else {
		// pulse up in 1/4 second
		// [EN] Existing comment "pulse up in 1/4 second" translated: take fractional part of cycle (0..1). / [RU] Перевод комментария «pulse up in 1/4 second»: взять дробную часть цикла (0..1).
		cycle -= (int)cycle;
		// [EN] First 0.1 of second (first half of ramp-up)? / [RU] Первые 0.1 секунды (половина нарастания)?
		if ( cycle < 0.1f ) {
			// [EN] Ramp brightness up 0 -> 1 over 0.1 s. / [RU] Нарастание яркости 0 -> 1 за 0.1 с.
			renderEntity->shaderParms[4] = cycle * 10.0f;
		// [EN] Second 0.1 (peak brightness interval)? / [RU] Вторые 0.1 (интервал пиковой яркости)?
		} else if ( cycle < 0.2f ) {
			// [EN] Full brightness. / [RU] Полная яркость.
			renderEntity->shaderParms[4] = 1.0f;
		// [EN] Third 0.1 (ramp down)? / [RU] Третьи 0.1 (спад)?
		} else if ( cycle < 0.3f ) {
			// [EN] Ramp brightness 1 -> 0 over 0.1 s. / [RU] Спад яркости 1 -> 0 за 0.1 с.
			renderEntity->shaderParms[4] = 1.0f - ( cycle - 0.2f ) * 10.0f;
		// [EN] Rest of the 2 s cycle: stay dark. / [RU] Остаток 2-секундного цикла: темно.
		} else {
			// stay off between pulses
			// [EN] Existing comment "stay off between pulses" translated: brightness 0 between pulses. / [RU] Перевод комментария «stay off between pulses»: яркость 0 между импульсами.
			renderEntity->shaderParms[4] = 0.0f;
		}
	}

	// update every single time this is in view
	// [EN] Existing comment above translated: request renderer update whenever this callback processed the view. / [RU] Перевод комментария выше: запросить обновление рендерера после обработки вида.
	return true;
}

/*
================
idItem::ModelCallback
================
*/
/*
================
[EN] idItem::ModelCallback: static render callback for the highlight shell.
     If renderView NULL (model trace/non-view source) returns false. Resolves
     entity from gameLocal.entities[renderEntity->entityNum], fatal error if
     missing, and forwards to ent->UpdateRenderEntity(renderEntity,
     renderView). Bridges renderer callback with item's pulse logic.
[RU] idItem::ModelCallback: статический колбэк рендера оболочки подсветки.
     При renderView NULL (трассировка/не-видовой вызов) возвращает false.
     Находит сущность в gameLocal.entities[renderEntity->entityNum], при
     отсутствии — фатальная ошибка, и передаёт в
     ent->UpdateRenderEntity(renderEntity, renderView). Связывает колбэк
     рендерера с логикой пульсации предмета.
@param renderEntity [EN] Shell render entity / [RU] Сущность рендера оболочки
@param renderView [EN] Current view or NULL / [RU] Текущий вид или NULL
@return [EN] Result of UpdateRenderEntity (false for non-view) / [RU] Результат UpdateRenderEntity (false для не-вида)
================
*/
bool idItem::ModelCallback( renderEntity_t *renderEntity, const renderView_t *renderView ) {
	// [EN] Local pointer: owning item entity. / [RU] Локальный указатель: сущность-владелец предмета.
	const idItem *ent;

	// this may be triggered by a model trace or other non-view related source
	// [EN] Existing comment above translated: callback may come from model trace without a view; do not glow then. / [RU] Перевод комментария выше: колбэк может прийти от трассировки модели без вида; тогда не светить.
	if ( !renderView ) {
		// [EN] Non-view callback: no update. / [RU] Не-видовой колбэк: без обновления.
		return false;
	}

	// [EN] Resolve item entity from render entity number. / [RU] Найти сущность предмета по номеру сущности рендера.
	ent = static_cast<idItem *>(gameLocal.entities[ renderEntity->entityNum ]);
	// [EN] Entity missing? / [RU] Сущность отсутствует?
	if ( !ent ) {
		// [EN] Fatal error: callback with NULL game entity. / [RU] Фатальная ошибка: колбэк с NULL-сущностью игры.
		gameLocal.Error( "idItem::ModelCallback: callback with NULL game entity" );
	}

	// [EN] Delegate pulse computation to owning item. / [RU] Передать расчёт пульсации предмету-владельцу.
	return ent->UpdateRenderEntity( renderEntity, renderView );
}

/*
================
idItem::Think
================
*/
/*
================
[EN] idItem::Think: when TH_THINK active and spin=true, animates pickup:
     sets angles pitch=roll=0, yaw=(gameLocal.time & 4095)*360/-4096 (one
     full rotation every ~4.096 s, negative direction), SetAngles; then bobs
     origin around orgOrigin: z = orgOrigin.z + 4 + cos((time+2000)*scale)*4
     where scale = 0.005 + entityNumber*0.00001 (per-item phase offset).
     Always calls Present() to submit render entity/updates. Visual only.
[RU] idItem::Think: при активном TH_THINK и spin=true анимирует предмет:
     ставит pitch=roll=0, yaw=(gameLocal.time & 4095)*360/-4096 (полный
     оборот примерно за 4.096 с в отрицательную сторону), SetAngles; затем
     покачивает origin вокруг orgOrigin: z = orgOrigin.z + 4 +
     cos((time+2000)*scale)*4, где scale = 0.005 + entityNumber*0.00001
     (индивидуальный сдвиг фазы). Всегда вызывает Present() для отправки
     рендера. Только визуал.
================
*/
void idItem::Think( void ) {
	// [EN] Thinking active? / [RU] Обновление активно?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Spin/bob animation requested? / [RU] Запрошена анимация вращения/покачивания?
		if ( spin ) {
			// [EN] Local angles: rotation around vertical axis. / [RU] Локальные углы: поворот вокруг вертикали.
			idAngles	ang;
			// [EN] Local vector: new item origin after bob. / [RU] Локальный вектор: новый origin после покачивания.
			idVec3		org;

			// [EN] No pitch/roll rotation. / [RU] Без наклона pitch/roll.
			ang.pitch = ang.roll = 0.0f;
			// [EN] Yaw from low 12 bits of game time: full smooth rotation. / [RU] Yaw из младших 12 бит времени: плавный полный оборот.
			ang.yaw = ( gameLocal.time & 4095 ) * 360.0f / -4096.0f;
			// [EN] Apply spin angles to entity. / [RU] Применить углы вращения к сущности.
			SetAngles( ang );

			// [EN] Local float: bob angular speed with per-entity phase offset. / [RU] Локальный float: скорость покачивания с индивидуальным сдвигом фазы.
			float scale = 0.005f + entityNumber * 0.00001f;

			// [EN] Start bob from saved original origin. / [RU] Начать покачивание с сохранённого orgOrigin.
			org = orgOrigin;
			// [EN] Bob height +4 to +8 units using cosine. / [RU] Высота покачивания +4..+8 единиц через косинус.
			org.z += 4.0f + cos( ( gameLocal.time + 2000 ) * scale ) * 4.0f;
			// [EN] Apply bobbed origin. / [RU] Применить покачиваемый origin.
			SetOrigin( org );
		}
	}

	// [EN] Present render entity / shell updates. / [RU] Отправить обновление рендера/оболочки.
	Present();
}

/*
================
idItem::Present
================
*/
/*
================
[EN] idItem::Present: calls base idEntity::Present() then, if entity is not
     hidden and pulse is enabled, creates/updates highlight shell render
     entity: copies renderEntity to local shell, sets shell.callback =
     idItem::ModelCallback, entityNum=entityNumber, customShader=shellMaterial;
     if itemShellHandle==-1 adds entity def to gameRenderWorld and stores
     handle, else updates existing def. Shell glows via UpdateRenderEntity.
[RU] idItem::Present: вызывает базовый idEntity::Present(), затем, если
     сущность не скрыта и pulse включён, создаёт/обновляет сущность рендера
     оболочки подсветки: копирует renderEntity в локальную shell, задаёт
     shell.callback = idItem::ModelCallback, entityNum=entityNumber,
     customShader=shellMaterial; при itemShellHandle==-1 добавляет сущность в
     gameRenderWorld и сохраняет хэндл, иначе обновляет её. Оболочка светится
     через UpdateRenderEntity.
================
*/
void idItem::Present( void ) {
	// [EN] Present base entity visuals. / [RU] Отправить базовый визуал сущности.
	idEntity::Present();

	// [EN] Visible and pulse effect enabled? / [RU] Видим и пульсация включена?
	if ( !fl.hidden && pulse ) {
		// also add a highlight shell model
		// [EN] Existing comment "also add a highlight shell model" translated: local render entity description for glow shell. / [RU] Перевод комментария «also add a highlight shell model»: локальное описание сущности рендера для оболочки свечения.
		renderEntity_t	shell;

		// [EN] Copy item render entity as base for shell. / [RU] Скопировать renderEntity предмета как основу оболочки.
		shell = renderEntity;

		// we will mess with shader parms when the item is in view
		// to give the "item pulse" effect
		// [EN] Existing comments above translated: set callback to modify shader parms when item is in view (item pulse effect). / [RU] Перевод комментариев выше: задать колбэк, меняющий параметры шейдера, когда предмет в центре вида (эффект пульсации).
		shell.callback = idItem::ModelCallback;
		// [EN] Store owner entity number for callback lookup. / [RU] Сохранить номер сущности-владельца для колбэка.
		shell.entityNum = entityNumber;
		// [EN] Use highlight shell material as custom shader. / [RU] Использовать материал оболочки как customShader.
		shell.customShader = shellMaterial;
		// [EN] Shell render entity not created yet? / [RU] Сущность рендера оболочки ещё не создана?
		if ( itemShellHandle == -1 ) {
			// [EN] Add shell to render world and store handle. / [RU] Добавить оболочку в мир рендера и сохранить хэндл.
			itemShellHandle = gameRenderWorld->AddEntityDef( &shell );
		// [EN] Shell already exists. / [RU] Оболочка уже существует.
		} else {
			// [EN] Update existing shell render entity. / [RU] Обновить существующую сущность рендера оболочки.
			gameRenderWorld->UpdateEntityDef( itemShellHandle, &shell );
		}

	}
}

/*
================
idItem::Spawn
================
*/
/*
================
[EN] idItem::Spawn: configures item pickup. If "dropToFloor" posts
     EV_DropToFloor at 0 ms. Reads "triggersize" (default 0): if present/float,
     replaces physics clip model with expanded bounds trace model and links it
     to gameLocal.clip. "start_off" sets contents 0 and hides item; otherwise
     contents=CONTENTS_TRIGGER. "owner" spawnarg finds named entity (fatal if
     missing) and posts EV_Touch at 0 ms to give item/trigger it. If "spin" or
     multiplayer, enables spin and TH_THINK. Highlight pulse is forced false
     (original commented-out nopulse line + temp hack for tim). Saves
     orgOrigin, sets canPickUp=!(triggerFirst||no_touch), resets pulse timers
     (inViewTime=-1000,lastCycle=-1,itemShellHandle=-1), loads
     "itemHighlightShell" material. Defines pickup behavior/sounds/looks.
[RU] idItem::Spawn: настраивает подбор предмета. При "dropToFloor" ставит
     EV_DropToFloor на 0 мс. Читает "triggersize" (0): если задан float,
     заменяет клип-модель физики trace-моделью расширенных bounds и привязывает
     к gameLocal.clip. "start_off" обнуляет содержимое и скрывает предмет; иначе
     CONTENTS_TRIGGER. "owner" ищет сущность по имени (фатально при отсутствии)
     и ставит EV_Touch на 0 мс для выдачи/касания. При "spin" или мультиплеере
     включает вращение и TH_THINK. Пульсация принудительно false
     (закомментированная строка nopulse и временный хак для tim). Сохраняет
     orgOrigin, ставит canPickUp=!(triggerFirst||no_touch), сбрасывает таймеры
     (inViewTime=-1000,lastCycle=-1,itemShellHandle=-1), грузит материал
     "itemHighlightShell". Задаёт поведение/звук/вид подбора.
================
*/
void idItem::Spawn( void ) {
	// [EN] Local string: "owner" entity name to give item to. / [RU] Локальная строка: имя сущности "owner" для выдачи предмета.
	idStr		giveTo;
	// [EN] Local pointer: owner entity resolved by name. / [RU] Локальный указатель: сущность-владелец по имени.
	idEntity *	ent;
	// [EN] Local float: trigger bounds expansion size. / [RU] Локальный float: размер расширения bounds триггера.
	float		tsize;

	// [EN] Drop to floor requested? / [RU] Запрошено опускание на пол?
	if ( spawnArgs.GetBool( "dropToFloor" ) ) {
		// [EN] Schedule floor drop next tick. / [RU] Запланировать опускание на пол на следующий тик.
		PostEventMS( &EV_DropToFloor, 0 );
	}

	// [EN] Custom trigger size spawnarg supplied? / [RU] Задан свой размер триггера?
	if ( spawnArgs.GetFloat( "triggersize", "0", tsize ) ) {
		// [EN] Replace clip model with expanded box trace model of half-size tsize. / [RU] Заменить клип-модель на расширенный бокс trace-модели с полуразмером tsize.
		GetPhysics()->GetClipModel()->LoadModel( idTraceModel( idBounds( vec3_origin ).Expand( tsize ) ) );
		// [EN] Relink resized clip model into collision world. / [RU] Перепривязать изменённую клип-модель в мир столкновений.
		GetPhysics()->GetClipModel()->Link( gameLocal.clip );
	}

	// [EN] Item starts disabled/hidden? / [RU] Предмет стартует отключённым/скрытым?
	if ( spawnArgs.GetBool( "start_off" ) ) {
		// [EN] Remove trigger contents. / [RU] Убрать содержимое триггера.
		GetPhysics()->SetContents( 0 );
		// [EN] Hide render model. / [RU] Скрыть модель рендера.
		Hide();
	// [EN] Normal start: visible trigger. / [RU] Обычный старт: видимый триггер.
	} else {
		// [EN] Enable trigger contents for player touch pickup. / [RU] Включить содержимое триггера для подбора касанием.
		GetPhysics()->SetContents( CONTENTS_TRIGGER );
	}

	// [EN] Read optional "owner" entity name. / [RU] Прочитать необязательное имя "owner".
	giveTo = spawnArgs.GetString( "owner" );
	// [EN] Owner name specified? / [RU] Имя владельца задано?
	if ( giveTo.Length() ) {
		// [EN] Find owner entity by name. / [RU] Найти сущность-владельца по имени.
		ent = gameLocal.FindEntity( giveTo );
		// [EN] Owner missing? / [RU] Владелец отсутствует?
		if ( !ent ) {
			// [EN] Fatal error reporting unknown owner name. / [RU] Фатальная ошибка неизвестного имени владельца.
			gameLocal.Error( "Item couldn't find owner '%s'", giveTo.c_str() );
		}
		// [EN] Queue touch event with owner to simulate item pickup/give. / [RU] Поставить событие касания с владельцем для имитации выдачи предмета.
		PostEventMS( &EV_Touch, 0, ent, NULL );
	}

	// [EN] Spin requested by spawnarg or multiplayer always spins? / [RU] Вращение запрошено spawnarg или в мультиплеере всегда?
	if ( spawnArgs.GetBool( "spin" ) || gameLocal.isMultiplayer ) {
		// [EN] Enable spin/bob animation. / [RU] Включить анимацию вращения/покачивания.
		spin = true;
		// [EN] Activate TH_THINK for animation updates. / [RU] Включить TH_THINK для обновления анимации.
		BecomeActive( TH_THINK );
	}

	// [EN] Commented-out original code: would enable pulse unless "nopulse" spawnarg set; disabled. / [RU] Закомментированный код оригинала: включал бы пульсацию, если не задан "nopulse"; отключён.
	//pulse = !spawnArgs.GetBool( "nopulse" );
	// [EN] Existing comment "temp hack for tim" translated: temporary developer hack note above forcing pulse off. / [RU] Перевод комментария «temp hack for tim»: заметка о временном хаке разработчика, pulse принудительно выключен.
	//temp hack for tim
	// [EN] Disable highlight pulse effect in stock code. / [RU] Отключить эффект пульсации подсветки в оригинале.
	pulse = false;
	// [EN] Save original item origin as spin/bob and respawn anchor. / [RU] Сохранить исходный origin как опору вращения/покачивания и респауна.
	orgOrigin = GetPhysics()->GetOrigin();

	// [EN] Pickup allowed only if neither triggerFirst nor no_touch is set. / [RU] Подбор разрешён, только если не заданы triggerFirst и no_touch.
	canPickUp = !( spawnArgs.GetBool( "triggerFirst" ) || spawnArgs.GetBool( "no_touch" ) );

	// [EN] Offset pulse cycle start to past time. / [RU] Сместить старт цикла пульсации в прошлое.
	inViewTime = -1000;
	// [EN] Mark no completed pulse cycle yet. / [RU] Завершённых циклов пульсации ещё нет.
	lastCycle = -1;
	// [EN] Shell handle not created yet. / [RU] Хэндл оболочки ещё не создан.
	itemShellHandle = -1;
	// [EN] Load highlight shell material by name. / [RU] Загрузить материал оболочки подсветки по имени.
	shellMaterial = declManager->FindMaterial( "itemHighlightShell" );
}

/*
================
idItem::GetAttributes
================
*/
/*
================
[EN] idItem::GetAttributes: copies inventory metadata from spawnargs whose
     keys start with "inv_" into output dictionary `attributes`, stripping the
     first 4 characters ("inv_"). Lets player inventory code receive item
     attributes (e.g. inv_name, inv_icon, inv_carry) without prefix.
[RU] idItem::GetAttributes: копирует метаданные инвентаря из spawnargs с
     ключами, начинающимися на "inv_", в выходной словарь `attributes`,
     отрезая первые 4 символа ("inv_"). Позволяет коду инвентаря игрока
     получить атрибуты предмета (inv_name, inv_icon, inv_carry) без префикса.
@param attributes [EN] Output dictionary for stripped attributes / [RU] Выходной словарь атрибутов без префикса
================
*/
void idItem::GetAttributes( idDict &attributes ) {
	// [EN] Local int: spawnarg index loop. / [RU] Локальный int: индекс цикла по spawnargs.
	int					i;
	// [EN] Local pointer: current key/value spawnarg. / [RU] Локальный указатель: текущая пара ключ/значение.
	const idKeyValue	*arg;

	// [EN] Loop over all spawnargs. / [RU] Цикл по всем spawnargs.
	for( i = 0; i < spawnArgs.GetNumKeyVals(); i++ ) {
		// [EN] Get i-th key/value pair. / [RU] Получить i-ю пару ключ/значение.
		arg = spawnArgs.GetKeyVal( i );
		// [EN] Key starts with "inv_"? / [RU] Ключ начинается с "inv_"?
		if ( arg->GetKey().Left( 4 ) == "inv_" ) {
			// [EN] Set stripped key (drop 4 chars) with same value in output dict. / [RU] Записать ключ без 4 символов с тем же значением в выходной словарь.
			attributes.Set( arg->GetKey().Right( arg->GetKey().Length() - 4 ), arg->GetValue() );
		}
	}
}

/*
================
idItem::GiveToPlayer
================
*/
/*
================
[EN] idItem::GiveToPlayer: base item transfer. Returns false for NULL
     player. If spawnarg "inv_carry" is set, calls
     player->GiveInventoryItem(&spawnArgs) (carryable inventory item);
     otherwise calls player->GiveItem(this) (normal pickup such as health,
     ammo, weapon). Return value tells Pickup() whether item was accepted.
[RU] idItem::GiveToPlayer: базовый перенос предмета игроку. Возвращает false
     при NULL-игроке. При spawnarg "inv_carry" вызывает
     player->GiveInventoryItem(&spawnArgs) (переносимый предмет инвентаря);
     иначе player->GiveItem(this) (обычный подбор: здоровье, патроны, оружие).
     Результат сообщает Pickup(), принят ли предмет.
@param player [EN] Player receiving the item (may be NULL) / [RU] Игрок, получающий предмет (может быть NULL)
@return [EN] true if player accepted item / [RU] true, если игрок принял предмет
================
*/
bool idItem::GiveToPlayer( idPlayer *player ) {
	// [EN] No player? / [RU] Нет игрока?
	if ( player == NULL ) {
		// [EN] Cannot give item without player. / [RU] Нельзя выдать предмет без игрока.
		return false;
	}

	// [EN] Inventory-carry item? / [RU] Переносимый предмет инвентаря?
	if ( spawnArgs.GetBool( "inv_carry" ) ) {
		// [EN] Add item to player's inventory as carry item. / [RU] Добавить предмет в инвентарь игрока как переносимый.
		return player->GiveInventoryItem( &spawnArgs );
	}

	// [EN] Otherwise normal GiveItem pickup. / [RU] Иначе обычный подбор GiveItem.
	return player->GiveItem( this );
}

/*
================
idItem::Pickup
================
*/
/*
================
[EN] idItem::Pickup: performs pickup transaction. Returns false if
     GiveToPlayer(player) refuses (NULL player/inventory full/not accepted).
     On success: if server sends EVENT_PICKUP to clients (unreliable);
     plays "snd_acquire" on SND_CHANNEL_ITEM; activates targets with player
     as activator; clears physics contents (no double pickup); hides model;
     frees highlight shell if present (itemShellHandle != -1); reads spawnargs
     "respawn" seconds, "dropped", "no_respawn" flags. In multiplayer default
     respawn=20 s when respawn==0. If respawn && !dropped && !no_respawn:
     reads "fxRespawn", if non-empty posts EV_RespawnFx at respawn-0.5 s, and
     posts EV_RespawnItem at respawn seconds. Else if not inv_objective and
     not no_respawn: if not inv_carry posts EV_Remove at 5000 ms (let pickup
     sound finish; original FIXME says play on owner). Deactivates TH_THINK
     and returns true. Core loot pickup behavior in gameplay.
[RU] idItem::Pickup: выполняет подбор. Возвращает false, если
     GiveToPlayer(player) отказал (NULL-игрок/инвентарь/не принят). При
     успехе: сервер шлёт клиентам EVENT_PICKUP (ненадёжно); играет
     "snd_acquire" на SND_CHANNEL_ITEM; активирует цели, передав игрока как
     активатор; очищает содержимое физики (защита от двойного подбора);
     скрывает модель; освобождает оболочку подсветки, если она есть; читает
     "respawn" (сек), флаги "dropped", "no_respawn". В мультиплеере при
     respawn==0 ставит 20 с. Если respawn && !dropped && !no_respawn: читает
     "fxRespawn", при непустом ставит EV_RespawnFx на respawn-0.5 с и всегда
     EV_RespawnItem через respawn секунд. Иначе если не inv_objective и не
     no_respawn: при не inv_carry ставит EV_Remove через 5000 мс (дать звуку
     доиграть; FIXME оригинала — играть на владельце). Отключает TH_THINK и
     возвращает true. Основное поведение подбора добычи в игре.
@param player [EN] Player picking up the item / [RU] Игрок, подбирающий предмет
@return [EN] true if given and consumed / [RU] true, если выдан и изъят
================
*/
bool idItem::Pickup( idPlayer *player ) {

	// [EN] Player refused item (no player/inventory fail)? / [RU] Игрок не принял предмет (нет игрока/отказ инвентаря)?
	if ( !GiveToPlayer( player ) ) {
		// [EN] Pickup failed; keep item in world. / [RU] Подбор не удался; оставить предмет в мире.
		return false;
	}

	// [EN] Running on server? / [RU] Работаем на сервере?
	if ( gameLocal.isServer ) {
		// [EN] Broadcast pickup event (sound/hide/shell removal on clients). / [RU] Разослать событие подбора (звук/скрытие/оболочка у клиентов).
		ServerSendEvent( EVENT_PICKUP, NULL, false, -1 );
	}

	// play pickup sound
	// [EN] Existing comment "play pickup sound" translated: play snd_acquire on item sound channel. / [RU] Перевод комментария «play pickup sound»: проиграть snd_acquire на канале предмета.
	StartSound( "snd_acquire", SND_CHANNEL_ITEM, 0, false, NULL );

	// trigger our targets
	// [EN] Existing comment "trigger our targets" translated: activate target entities with player as activator. / [RU] Перевод комментария «trigger our targets»: активировать цели, передав игрока как активатор.
	ActivateTargets( player );

	// clear our contents so the object isn't picked up twice
	// [EN] Existing comment above translated: remove trigger contents so the same item cannot be picked up again. / [RU] Перевод комментария выше: убрать содержимое триггера, чтобы предмет нельзя было подобрать повторно.
	GetPhysics()->SetContents( 0 );

	// hide the model
	// [EN] Existing comment "hide the model" translated: hide item render model. / [RU] Перевод комментария «hide the model»: скрыть модель предмета.
	Hide();

	// add the highlight shell
	// [EN] Existing comment "add the highlight shell" translated: actually removes existing highlight shell render entity if present. / [RU] Перевод комментария «add the highlight shell»: фактически удаляет существующую оболочку подсветки, если она есть.
	if ( itemShellHandle != -1 ) {
		// [EN] Free highlight shell render entity. / [RU] Освободить сущность рендера оболочки подсветки.
		gameRenderWorld->FreeEntityDef( itemShellHandle );
		// [EN] Clear shell handle. / [RU] Сбросить хэндл оболочки.
		itemShellHandle = -1;
	}

	// [EN] Local float: respawn delay seconds from spawnarg "respawn" (0 default). / [RU] Локальный float: задержка респауна "respawn" в секундах (0).
	float respawn = spawnArgs.GetFloat( "respawn" );
	// [EN] Local bool: item was dropped by entity/animation (no respawn). / [RU] Локальный bool: предмет выброшен сущностью/анимацией (без респауна).
	bool dropped = spawnArgs.GetBool( "dropped" );
	// [EN] Local bool: forbid respawn entirely. / [RU] Локальный bool: полностью запретить респаун.
	bool no_respawn = spawnArgs.GetBool( "no_respawn" );

	// [EN] Multiplayer with no respawn time configured? / [RU] Мультиплеер без заданного времени респауна?
	if ( gameLocal.isMultiplayer && respawn == 0.0f ) {
		// [EN] Default multiplayer respawn 20 seconds. / [RU] Респаун по умолчанию в мультиплеере 20 секунд.
		respawn = 20.0f;
	}

	// [EN] Respawn requested and item not dropped and not no_respawn? / [RU] Респаун запрошен, предмет не выброшен и не no_respawn?
	if ( respawn && !dropped && !no_respawn ) {
		// [EN] Local string: optional respawn fx name. / [RU] Локальная строка: необязательное имя эффекта респауна.
		const char *sfx = spawnArgs.GetString( "fxRespawn" );
		// [EN] Respawn fx non-empty? / [RU] Эффект респауна непустой?
		if ( sfx && *sfx ) {
			// [EN] Start respawn fx 0.5 s before item returns. / [RU] Запустить эффект респауна за 0.5 с до возврата предмета.
			PostEventSec( &EV_RespawnFx, respawn - 0.5f );
		}
		// [EN] Schedule actual item respawn after respawn seconds. / [RU] Запланировать респаун предмета через respawn секунд.
		PostEventSec( &EV_RespawnItem, respawn );
	// [EN] No respawn: not objective and not no_respawn? / [RU] Без респауна: не задача и не no_respawn?
	} else if ( !spawnArgs.GetBool( "inv_objective" ) && !no_respawn ) {
		// give some time for the pickup sound to play
		// FIXME: Play on the owner
		// [EN] Existing comments above translated: wait ~5 s for pickup sound (FIXME play on owner); only schedule removal if not carry inventory item. / [RU] Перевод комментариев выше: подождать ~5 с для звука подбора (FIXME — играть на владельце); удаление только если не переносимый предмет инвентаря.
		if ( !spawnArgs.GetBool( "inv_carry" ) ) {
			// [EN] Remove picked item after 5000 ms. / [RU] Удалить подобранный предмет через 5000 мс.
			PostEventMS( &EV_Remove, 5000 );
		}
	}

	// [EN] Stop spin/think updates. / [RU] Остановить обновление вращения/Think.
	BecomeInactive( TH_THINK );
	// [EN] Report successful pickup. / [RU] Сообщить об успешном подборе.
	return true;
}

/*
================
idItem::ClientPredictionThink
================
*/
/*
================
[EN] idItem::ClientPredictionThink: client-side prediction tick. Existing
     comment above translated: only think forward because state is not synced
     through snapshots; returns unless gameLocal.isNewFrame, then calls
     Think() so spin/bob animation advances locally.
[RU] idItem::ClientPredictionThink: тик клиентского предсказания. Перевод
     комментария выше: обновляться только вперёд, т.к. состояние не передаётся
     снапшотами; выходит, если !gameLocal.isNewFrame, затем вызывает Think(),
     чтобы анимация вращения/покачивания шла локально.
================
*/
void idItem::ClientPredictionThink( void ) {
	// only think forward because the state is not synced through snapshots
	// [EN] Not a new client frame? / [RU] Не новый кадр клиента?
	if ( !gameLocal.isNewFrame ) {
		// [EN] Skip duplicate Think within same frame. / [RU] Пропустить повторный Think в том же кадре.
		return;
	}
	// [EN] Run item animation/present. / [RU] Выполнить анимацию/презентацию предмета.
	Think();
}

/*
================
idItem::WriteFromSnapshot
================
*/
/*
================
[EN] idItem::WriteToSnapshot: writes one bit IsHidden() into network
     snapshot delta so clients replicate hidden/visible item state (picked up
     items disappear, respawned items reappear). Networking/presentation only.
[RU] idItem::WriteToSnapshot: записывает один бит IsHidden() в дельту сетевого
     снапшота, чтобы клиенты повторяли скрытость предмета (подобранные
     исчезают, возрождённые появляются). Только сеть/представление.
@param msg [EN] Snapshot delta writer / [RU] Писатель дельты снапшота
================
*/
void idItem::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// [EN] Write hidden flag as one bit. / [RU] Записать флаг скрытости одним битом.
	msg.WriteBits( IsHidden(), 1 );
}

/*
================
idItem::ReadFromSnapshot
================
*/
/*
================
[EN] idItem::ReadFromSnapshot: reads one hidden bit from snapshot delta:
     if set calls Hide(), otherwise Show(). Keeps item visibility consistent
     on clients after pickup/respawn/start_off.
[RU] idItem::ReadFromSnapshot: читает один бит скрытости из дельты снапшота:
     если установлен — Hide(), иначе Show(). Синхронизирует видимость предмета
     у клиентов после подбора/респауна/start_off.
@param msg [EN] Snapshot delta reader / [RU] Читатель дельты снапшота
================
*/
void idItem::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	// [EN] Hidden bit set? / [RU] Бит скрытости установлен?
	if ( msg.ReadBits( 1 ) ) {
		// [EN] Hide item on client. / [RU] Скрыть предмет у клиента.
		Hide();
	// [EN] Visible bit. / [RU] Бит видимости.
	} else {
		// [EN] Show item on client. / [RU] Показать предмет у клиента.
		Show();
	}
}

/*
================
idItem::ClientReceiveEvent
================
*/
/*
================
[EN] idItem::ClientReceiveEvent: handles replicated item network events on
     clients. EVENT_PICKUP: plays "snd_acquire" on SND_CHANNEL_ITEM, hides
     item, frees highlight shell if present, returns true. EVENT_RESPAWN:
     calls Event_Respawn() locally and true. EVENT_RESPAWNFX: calls
     Event_RespawnFx() locally and true. Other events delegate to
     idEntity::ClientReceiveEvent. Trailing false unreachable fallback.
     Keeps multiplayer clients in sync with pickup/respawn audio/visuals.
[RU] idItem::ClientReceiveEvent: обрабатывает сетевые события предмета у
     клиентов. EVENT_PICKUP: играет "snd_acquire" на SND_CHANNEL_ITEM, скрывает
     предмет, освобождает оболочку подсветки, возвращает true. EVENT_RESPAWN:
     локально вызывает Event_Respawn() и true. EVENT_RESPAWNFX: локально
     вызывает Event_RespawnFx() и true. Остальные события — в
     idEntity::ClientReceiveEvent. Завершающий false недостижим. Синхронизирует
     звук/видео подбора/респауна у клиентов мультиплеера.
@param event [EN] Network event id / [RU] Id сетевого события
@param time [EN] Local receive time / [RU] Локальное время получения
@param msg [EN] Event payload / [RU] Данные события
@return [EN] true if handled / [RU] true, если обработано
================
*/
bool idItem::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {

	// [EN] Dispatch item event type. / [RU] Диспетчеризация типа события предмета.
	switch( event ) {
		// [EN] Case: item was picked up on server. / [RU] Ветка: предмет подобран на сервере.
		case EVENT_PICKUP: {

			// play pickup sound
			// [EN] Existing comment "play pickup sound" translated: play snd_acquire locally. / [RU] Перевод комментария «play pickup sound»: проиграть snd_acquire локально.
			StartSound( "snd_acquire", SND_CHANNEL_ITEM, 0, false, NULL );

			// hide the model
			// [EN] Existing comment "hide the model" translated: hide picked item locally. / [RU] Перевод комментария «hide the model»: скрыть подобранный предмет локально.
			Hide();

			// remove the highlight shell
			// [EN] Existing comment "remove the highlight shell" translated: free shell render entity if it exists. / [RU] Перевод комментария «remove the highlight shell»: освободить сущность рендера оболочки, если есть.
			if ( itemShellHandle != -1 ) {
				// [EN] Free highlight shell render entity. / [RU] Освободить сущность рендера оболочки.
				gameRenderWorld->FreeEntityDef( itemShellHandle );
				// [EN] Clear shell handle. / [RU] Сбросить хэндл оболочки.
				itemShellHandle = -1;
			}
			// [EN] EVENT_PICKUP handled. / [RU] EVENT_PICKUP обработано.
			return true;
		}
		// [EN] Case: item respawn event. / [RU] Ветка: событие респауна предмета.
		case EVENT_RESPAWN: {
			// [EN] Perform local respawn logic. / [RU] Выполнить локальную логику респауна.
			Event_Respawn();
			// [EN] EVENT_RESPAWN handled. / [RU] EVENT_RESPAWN обработано.
			return true;
		}
		// [EN] Case: respawn visual effect event. / [RU] Ветка: событие эффекта респауна.
		case EVENT_RESPAWNFX: {
			// [EN] Play local respawn fx. / [RU] Проиграть локальный эффект респауна.
			Event_RespawnFx();
			// [EN] EVENT_RESPAWNFX handled. / [RU] EVENT_RESPAWNFX обработано.
			return true;
		}
		// [EN] Unknown event: delegate to base entity. / [RU] Неизвестное событие: передать базовой сущности.
		default: {
			// [EN] Let idEntity handle event. / [RU] Позволить idEntity обработать событие.
			return idEntity::ClientReceiveEvent( event, time, msg );
		}
	}
	// [EN] Fallback false (unreachable). / [RU] Запасной false (недостижимо).
	return false;
}

/*
================
idItem::Event_DropToFloor
================
*/
/*
================
[EN] idItem::Event_DropToFloor: moves item down to floor by tracing a
     64-unit vertical box trace from renderEntity.origin with renderEntity
     bounds against MASK_SOLID|CONTENTS_CORPSE, excluding this entity. If
     item is bound to another entity (GetBindMaster()!=NULL && !=this) does
     nothing. Sets origin to trace.endpos. Used for "dropToFloor" spawn.
[RU] idItem::Event_DropToFloor: опускает предмет на пол трассировкой
     вертикального бокса на 64 юнита из renderEntity.origin с bounds сущности
     против MASK_SOLID|CONTENTS_CORPSE, исключая себя. Если предмет привязан к
     другой сущности (GetBindMaster()!=NULL && !=this), ничего не делает.
     Ставит origin = trace.endpos. Используется при "dropToFloor".
================
*/
void idItem::Event_DropToFloor( void ) {
	// [EN] Local collision trace result. / [RU] Локальный результат трассировки.
	trace_t trace;

	// don't drop the floor if bound to another entity
	// [EN] Existing comment above translated: skip floor drop when bound to another entity. / [RU] Перевод комментария выше: не ронять на пол, если привязан к другой сущности.
	if ( GetBindMaster() != NULL && GetBindMaster() != this ) {
		// [EN] Leave bound item position unchanged. / [RU] Оставить позицию привязанного предмета без изменений.
		return;
	}

	// [EN] Trace down 64 units to solid/corpse world (not through self). / [RU] Трассировать вниз на 64 единицы по solid/corpse миру (не через себя).
	gameLocal.clip.TraceBounds( trace, renderEntity.origin, renderEntity.origin - idVec3( 0, 0, 64 ), renderEntity.bounds, MASK_SOLID | CONTENTS_CORPSE, this );
	// [EN] Move item origin to trace hit position. / [RU] Перенести origin предмета в точку попадания трассировки.
	SetOrigin( trace.endpos );
}

/*
================
idItem::Event_Touch
================
*/
/*
================
[EN] idItem::Event_Touch: EV_Touch pickup handler. Returns unless `other`
     is an idPlayer and canPickUp flag is true; then casts other to idPlayer
     and calls Pickup(player). This is how players collect items by walking
     into the trigger volume (or via owner touch event).
[RU] idItem::Event_Touch: обработчик подбора EV_Touch. Выходит, если `other`
     не idPlayer или canPickUp == false; иначе приводит other к idPlayer и
     вызывает Pickup(player). Так игроки подбирают предметы, входя в объём
     триггера (или через событие касания владельца).
@param other [EN] Entity touching item trigger / [RU] Сущность, коснувшаяся триггера предмета
@param trace [EN] Collision trace (unused) / [RU] Трассировка касания (не используется)
================
*/
void idItem::Event_Touch( idEntity *other, trace_t *trace ) {
	// [EN] Only players can pick items up. / [RU] Только игроки могут подбирать предметы.
	if ( !other->IsType( idPlayer::Type ) ) {
		// [EN] Ignore non-player toucher. / [RU] Игнорировать касание не-игрока.
		return;
	}

	// [EN] Pickup currently blocked (triggerFirst/no_touch)? / [RU] Подбор сейчас заблокирован (triggerFirst/no_touch)?
	if ( !canPickUp ) {
		// [EN] Ignore touch until armed. / [RU] Игнорировать касание до взвода.
		return;
	}

	// [EN] Try pickup by touching player. / [RU] Попробовать подбор коснувшимся игроком.
	Pickup( static_cast<idPlayer *>(other) );
}

/*
================
idItem::Event_Trigger
================
*/
/*
================
[EN] idItem::Event_Trigger: EV_Activate handler (script/map activation). If
     canPickUp is false and spawnarg "triggerFirst" is true: sets
     canPickUp=true (arms item) and returns without picking up. Otherwise if
     activator exists and is an idPlayer, calls Pickup(activator). Lets
     scripts give items or arm triggerFirst pickups.
[RU] idItem::Event_Trigger: обработчик EV_Activate (активация скриптом/
     картой). Если canPickUp == false и задан "triggerFirst": ставит
     canPickUp=true (взводит предмет) и выходит без подбора. Иначе если
     активатор существует и является idPlayer — вызывает Pickup(activator).
     Позволяет скриптам выдавать предметы или взводить triggerFirst.
@param activator [EN] Entity activating the item / [RU] Сущность, активировавшая предмет
================
*/
void idItem::Event_Trigger( idEntity *activator ) {

	// [EN] triggerFirst and pickup not armed yet? / [RU] triggerFirst и подбор ещё не взведён?
	if ( !canPickUp && spawnArgs.GetBool( "triggerFirst" ) ) {
		// [EN] Arm pickup for subsequent touch. / [RU] Взвести подбор для последующего касания.
		canPickUp = true;
		// [EN] Return without giving item on arming activation. / [RU] Выйти без выдачи предмета на взводящей активации.
		return;
	}

	// [EN] Valid player activator? / [RU] Корректный активатор-игрок?
	if ( activator && activator->IsType( idPlayer::Type ) ) {
		// [EN] Pick up item by activating player. / [RU] Подобрать предмет активировавшим игроком.
		Pickup( static_cast<idPlayer *>( activator ) );
	}
}

/*
================
idItem::Event_Respawn
================
*/
/*
================
[EN] idItem::Event_Respawn: brings item back after respawn delay. On server
     sends EVENT_RESPAWN to clients. Activates TH_THINK (spin/bob), Show()s
     model, resets pulse timing (inViewTime=-1000, lastCycle=-1), restores
     CONTENTS_TRIGGER, moves item to orgOrigin, plays "snd_respawn" on
     SND_CHANNEL_ITEM and cancels pending EV_RespawnItem events (existing
     inline comment: don't double respawn). Restores pickup availability.
[RU] idItem::Event_Respawn: возвращает предмет после задержки респауна. На
     сервере шлёт клиентам EVENT_RESPAWN. Включает TH_THINK (вращение/
     покачивание), Show() модели, сбрасывает тайминги пульсации
     (inViewTime=-1000, lastCycle=-1), возвращает CONTENTS_TRIGGER, переносит
     предмет в orgOrigin, играет "snd_respawn" на SND_CHANNEL_ITEM и отменяет
     ожидающие EV_RespawnItem (встроенный комментарий: не возрождать дважды).
     Возвращает возможность подбора.
================
*/
void idItem::Event_Respawn( void ) {
	// [EN] Server broadcasts respawn event? / [RU] Сервер рассылает событие респауна?
	if ( gameLocal.isServer ) {
		// [EN] Send EVENT_RESPAWN to clients. / [RU] Отправить EVENT_RESPAWN клиентам.
		ServerSendEvent( EVENT_RESPAWN, NULL, false, -1 );
	}
	// [EN] Reactivate TH_THINK animation. / [RU] Снова включить анимацию TH_THINK.
	BecomeActive( TH_THINK );
	// [EN] Show item model. / [RU] Показать модель предмета.
	Show();
	// [EN] Reset pulse cycle start. / [RU] Сбросить старт цикла пульсации.
	inViewTime = -1000;
	// [EN] Reset completed cycle marker. / [RU] Сбросить отметку завершённого цикла.
	lastCycle = -1;
	// [EN] Restore trigger contents for pickup. / [RU] Вернуть содержимое триггера для подбора.
	GetPhysics()->SetContents( CONTENTS_TRIGGER );
	// [EN] Move item back to saved original origin. / [RU] Вернуть предмет в сохранённый orgOrigin.
	SetOrigin( orgOrigin );
	// [EN] Play respawn sound on item channel. / [RU] Проиграть звук респауна на канале предмета.
	StartSound( "snd_respawn", SND_CHANNEL_ITEM, 0, false, NULL );
	// [EN] Cancel pending respawn events; existing inline comment "don't double respawn" translated. / [RU] Отменить ожидающие события респауна; перевод встроенного комментария «don't double respawn».
	CancelEvents( &EV_RespawnItem ); // don't double respawn
}

/*
================
idItem::Event_RespawnFx
================
*/
/*
================
[EN] idItem::Event_RespawnFx: plays respawn visual effect shortly before the
     item appears. On server sends EVENT_RESPAWNFX to clients. Reads spawnarg
     "fxRespawn" via spawnArgs.GetString; if non-empty starts effect entity
     idEntityFx::StartFx(sfx, NULL, NULL, this, true) attached to item. No
     effect if not configured. Visual mismatch warning for respawning loot.
[RU] idItem::Event_RespawnFx: проигрывает визуальный эффект респауна незадолго
     до появления предмета. На сервере шлёт клиентам EVENT_RESPAWNFX. Читает
     "fxRespawn"; при непустом запускает idEntityFx::StartFx(sfx, NULL, NULL,
     this, true) у предмета. Без настройки эффекта нет. Визуальное
     предупреждение о возрождении добычи.
================
*/
void idItem::Event_RespawnFx( void ) {
	// [EN] Server running? / [RU] Работает сервер?
	if ( gameLocal.isServer ) {
		// [EN] Broadcast EVENT_RESPAWNFX to clients. / [RU] Разослать EVENT_RESPAWNFX клиентам.
		ServerSendEvent( EVENT_RESPAWNFX, NULL, false, -1 );
	}
	// [EN] Local string: respawn fx name from spawnargs. / [RU] Локальная строка: имя эффекта респауна из spawnargs.
	const char *sfx = spawnArgs.GetString( "fxRespawn" );
	// [EN] Effect name non-empty? / [RU] Имя эффекта непустое?
	if ( sfx && *sfx ) {
		// [EN] Start respawn effect attached to this item. / [RU] Запустить эффект респауна у этого предмета.
		idEntityFx::StartFx( sfx, NULL, NULL, this, true );
	}
}

/*
=============================================================================
[EN] Section: idItemPowerup - pickup granting a timed player power-up.
[RU] Раздел: idItemPowerup - предмет, выдающий временный усилитель игроку.
=============================================================================
*/
/*
===============================================================================

  idItemPowerup

===============================================================================
*/

/*
===============
idItemPowerup
===============
*/

/*
================
[EN] Register idItemPowerup as subclass of idItem (no extra events; uses
     inherited pickup/touch/trigger logic) and close its empty event table.
[RU] Зарегистрировать idItemPowerup как наследника idItem (без новых событий;
     используется унаследованная логика подбора/касания/триггера) и закрыть
     пустую таблицу событий.
================
*/
// [EN] Class declaration of idItemPowerup. / [RU] Объявление класса idItemPowerup.
CLASS_DECLARATION( idItem, idItemPowerup )
// [EN] End of idItemPowerup class declaration. / [RU] Конец объявления класса idItemPowerup.
END_CLASS

/*
================
idItemPowerup::idItemPowerup
================
*/
/*
================
[EN] idItemPowerup::idItemPowerup: constructor. Initializes duration
     time=0 seconds and powerup type=0; Spawn() fills real values from
     "time"/"type" spawnargs. Only affects player powerup on pickup.
[RU] idItemPowerup::idItemPowerup: конструктор. Инициализирует длительность
     time=0 секунд и тип усилителя type=0; Spawn() заполняет реальные значения
     из "time"/"type". Влияет на усилитель игрока только при подборе.
================
*/
idItemPowerup::idItemPowerup() {
	// [EN] Initial duration 0 seconds. / [RU] Начальная длительность 0 секунд.
	time = 0;
	// [EN] Initial powerup type 0. / [RU] Начальный тип усилителя 0.
	type = 0;
}

/*
================
idItemPowerup::Save
================
*/
/*
================
[EN] idItemPowerup::Save: writes powerup duration time and type to savegame
     so timed power-up pickups restore correctly after loading.
[RU] idItemPowerup::Save: записывает длительность time и тип type в
     сохранение, чтобы предметы-усилители корректно восстанавливались.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idItemPowerup::Save( idSaveGame *savefile ) const {
	// [EN] Save powerup duration seconds. / [RU] Сохранить длительность time.
	savefile->WriteInt( time );
	// [EN] Save powerup type id. / [RU] Сохранить тип type.
	savefile->WriteInt( type );
}

/*
================
idItemPowerup::Restore
================
*/
/*
================
[EN] idItemPowerup::Restore: reads powerup duration time and type from
     savegame in Save order.
[RU] idItemPowerup::Restore: читает длительность time и тип type из
     сохранения в порядке Save.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idItemPowerup::Restore( idRestoreGame *savefile ) {
	// [EN] Restore duration seconds. / [RU] Восстановить time.
	savefile->ReadInt( time );
	// [EN] Restore type id. / [RU] Восстановить type.
	savefile->ReadInt( type );
}

/*
================
idItemPowerup::Spawn
================
*/
/*
================
[EN] idItemPowerup::Spawn: reads spawnargs "time" (duration in seconds,
     default 30) and "type" (integer powerup id, default 0). This override
     only sets powerup values and does not explicitly call idItem::Spawn()
     in its body; the pickup trigger still relies on the engine/entity spawn
     chain.
[RU] idItemPowerup::Spawn: читает spawnargs "time" (длительность в секундах,
     по умолчанию 30) и "type" (целочисленный id усилителя, по умолчанию 0).
     Переопределение задаёт только параметры усилителя и явно не вызывает
     idItem::Spawn(); триггер подбора зависит от цепочки спавна движка.
================
*/
void idItemPowerup::Spawn( void ) {
	// [EN] Read powerup duration (default 30 s). / [RU] Прочитать длительность усилителя (по умолчанию 30 с).
	time = spawnArgs.GetInt( "time", "30" );
	// [EN] Read powerup type id (default 0). / [RU] Прочитать id типа усилителя (по умолчанию 0).
	type = spawnArgs.GetInt( "type", "0" );
}

/*
================
idItemPowerup::GiveToPlayer
================
*/
/*
================
[EN] idItemPowerup::GiveToPlayer: attempts to grant the power-up. If player
     is spectating returns false (item not consumed). Otherwise calls
     player->GivePowerUp(type, time * 1000) converting seconds to milliseconds
     and returns true (item consumed). Affects player temporary abilities in
     gameplay/multiplayer.
[RU] idItemPowerup::GiveToPlayer: пытается выдать усилитель. Если игрок в
     режиме наблюдателя — false (предмет не расходуется). Иначе вызывает
     player->GivePowerUp(type, time * 1000), переводя секунды в миллисекунды, и
     возвращает true (предмет изъят). Влияет на временные способности игрока.
@param player [EN] Player receiving the power-up / [RU] Игрок, получающий усилитель
@return [EN] false if spectating, otherwise true / [RU] false для наблюдателя, иначе true
================
*/
bool idItemPowerup::GiveToPlayer( idPlayer *player ) {
	// [EN] Spectating players cannot receive power-ups. / [RU] Наблюдатели не могут получать усилители.
	if ( player->spectating ) {
		// [EN] Refuse pickup for spectator. / [RU] Отказать в подборе наблюдателю.
		return false;
	}
	// [EN] Grant powerup type for time*1000 ms. / [RU] Выдать усилитель type на time*1000 мс.
	player->GivePowerUp( type, time * 1000 );
	// [EN] Item accepted. / [RU] Предмет принят.
	return true;
}

/*
=============================================================================
[EN] Section: idObjective - inventory objective pickup that registers a HUD
     objective, takes a 256x256 camera screenshot and enables matching
     idObjectiveComplete entities.
[RU] Раздел: idObjective - предмет-задача, добавляющий задачу в HUD, делающий
     скриншот 256x256 с камеры и включающий подходящие idObjectiveComplete.
=============================================================================
*/
/*
===============================================================================

  idObjective

===============================================================================
*/

/*
================
[EN] Register idObjective as subclass of idItem with event table: EV_Activate
     -> Event_Trigger, EV_HideObjective -> Event_HideObjective, EV_GetPlayerPos
     -> Event_GetPlayerPos, EV_CamShot -> Event_CamShot.
[RU] Зарегистрировать idObjective как наследника idItem с таблицей событий:
     EV_Activate -> Event_Trigger, EV_HideObjective -> Event_HideObjective,
     EV_GetPlayerPos -> Event_GetPlayerPos, EV_CamShot -> Event_CamShot.
================
*/
// [EN] Class declaration of idObjective. / [RU] Объявление класса idObjective.
CLASS_DECLARATION( idItem, idObjective )
	// [EN] Map EV_Activate to Event_Trigger (show objective to local player). / [RU] Связать EV_Activate с Event_Trigger (показать задачу локальному игроку).
	EVENT( EV_Activate,			idObjective::Event_Trigger )
	// [EN] Map EV_HideObjective to Event_HideObjective (poll/hide when away). / [RU] Связать EV_HideObjective с Event_HideObjective (опрос/скрытие при уходе).
	EVENT( EV_HideObjective,	idObjective::Event_HideObjective )
	// [EN] Map EV_GetPlayerPos to Event_GetPlayerPos (remember player position). / [RU] Связать EV_GetPlayerPos с Event_GetPlayerPos (запомнить позицию игрока).
	EVENT( EV_GetPlayerPos,		idObjective::Event_GetPlayerPos )
	// [EN] Map EV_CamShot to Event_CamShot (capture objective screenshot). / [RU] Связать EV_CamShot с Event_CamShot (снять скриншот задачи).
	EVENT( EV_CamShot,			idObjective::Event_CamShot )
// [EN] Close idObjective event table. / [RU] Закрыть таблицу событий idObjective.
END_CLASS

/*
================
idObjective::idObjective
================
*/
/*
================
[EN] idObjective::idObjective: constructor. Zeroes playerPos (world position
     where player stood when objective was shown, used to detect walking 64
     units away).
[RU] idObjective::idObjective: конструктор. Обнуляет playerPos (мировая позиция
     игрока при показе задачи, для определения ухода на 64 юнита).
================
*/
idObjective::idObjective() {
	// [EN] Zero saved player position. / [RU] Обнулить сохранённую позицию игрока.
	playerPos.Zero();
}

/*
================
idObjective::Save
================
*/
/*
================
[EN] idObjective::Save: writes playerPos vector to savegame so objective
     hide distance logic survives loading.
[RU] idObjective::Save: записывает вектор playerPos в сохранение, чтобы логика
     скрытия задачи по дистанции пережила загрузку.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idObjective::Save( idSaveGame *savefile ) const {
	// [EN] Save player position at objective display. / [RU] Сохранить позицию игрока при показе задачи.
	savefile->WriteVec3( playerPos );
}

/*
================
idObjective::Restore
================
*/
/*
================
[EN] idObjective::Restore: reads playerPos from savegame and posts
     EV_CamShot after 250 ms so the objective screenshot is recaptured for
     the restored HUD objective.
[RU] idObjective::Restore: читает playerPos и ставит EV_CamShot через 250 мс,
     чтобы заново снять скриншот для восстановленной задачи HUD.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idObjective::Restore( idRestoreGame *savefile ) {
	// [EN] Restore player position. / [RU] Восстановить playerPos.
	savefile->ReadVec3( playerPos );
	// [EN] Schedule camera screenshot capture shortly after restore. / [RU] Запланировать снятие скриншота камерой вскоре после загрузки.
	PostEventMS( &EV_CamShot, 250 );
}

/*
================
idObjective::Spawn
================
*/
/*
================
[EN] idObjective::Spawn: hides the objective item (it is a logic/trigger
     object, not a visible pickup) and posts EV_CamShot after 250 ms to
     capture the screenshot used as objective icon.
[RU] idObjective::Spawn: скрывает предмет-задачу (это логический/триггерный
     объект, а не видимый предмет) и ставит EV_CamShot через 250 мс для
     создания скриншота-иконки задачи.
================
*/
void idObjective::Spawn( void ) {
	// [EN] Hide objective item model. / [RU] Скрыть модель предмета-задачи.
	Hide();
	// [EN] Schedule screenshot after 250 ms. / [RU] Запланировать скриншот через 250 мс.
	PostEventMS( &EV_CamShot, 250 );
}

/*
================
idObjective::Event_Screenshot
================
*/
/*
================
[EN] idObjective::Event_CamShot: captures objective screenshot. Builds
     shotName = "<mapName>/<spawnarg screenshot>.tga" (strips map extension,
     appends slash/screenshot, forces .tga). Reads spawnarg "camShot" as
     camera entity name; if set, finds entity and requires ent->cameraTarget
     (a camera target render view). Copies render view to fullView, sets width
     SCREEN_WIDTH/height SCREEN_HEIGHT, crops render target to 256x256,
     renders scene with fullView into it, saves to shotName via
     renderSystem->CaptureRenderToFile, then UnCrop restores render size.
     Creates objective icon image file for HUD. Visual/resource only.
[RU] idObjective::Event_CamShot: делает скриншот задачи. Строит shotName =
     "<карта>/<spawnarg screenshot>.tga" (убирает расширение карты, добавляет
     слэш/screenshot, форсирует .tga). Читает "camShot" как имя камеры; если
     задано, находит сущность и требует ent->cameraTarget (render view камеры).
     Копирует вид в fullView, ставит SCREEN_WIDTH/SCREEN_HEIGHT, обрезает
     цель рендера до 256x256, рендерит сцену с fullView, сохраняет в shotName
     через renderSystem->CaptureRenderToFile и UnCrop восстанавливает размер.
     Создаёт файл-иконку задачи для HUD. Только визуал/ресурсы.
================
*/
void idObjective::Event_CamShot( ) {
	// [EN] Local string: camera entity name from spawnargs. / [RU] Локальная строка: имя сущности камеры из spawnargs.
	const char *camName;
	// [EN] Local string: output screenshot path; start from map name. / [RU] Локальная строка: путь скриншота; начать с имени карты.
	idStr shotName = gameLocal.GetMapName();
	// [EN] Remove map file extension. / [RU] Убрать расширение файла карты.
	shotName.StripFileExtension();
	// [EN] Append directory separator. / [RU] Добавить разделитель каталога.
	shotName += "/";
	// [EN] Append screenshot basename spawnarg. / [RU] Добавить базовое имя из spawnarg screenshot.
	shotName += spawnArgs.GetString( "screenshot" );
	// [EN] Force TGA file extension. / [RU] Принудительно задать расширение .tga.
	shotName.SetFileExtension( ".tga" );
	// [EN] Optional camera entity name provided? / [RU] Задано имя сущности камеры?
	if ( spawnArgs.GetString( "camShot", "", &camName ) ) {
		// [EN] Find camera entity by name. / [RU] Найти сущность камеры по имени.
		idEntity *ent = gameLocal.FindEntity( camName );
		// [EN] Camera entity exists and has cameraTarget render view? / [RU] Сущность камеры существует и имеет cameraTarget?
		if ( ent && ent->cameraTarget ) {
			// [EN] Get source render view from camera target. / [RU] Получить исходный render view от cameraTarget.
			const renderView_t *view = ent->cameraTarget->GetRenderView();
			// [EN] Copy render view so we can override dimensions. / [RU] Скопировать render view для изменения размеров.
			renderView_t fullView = *view;
			// [EN] Set view width to screen width. / [RU] Задать ширину вида = ширине экрана.
			fullView.width = SCREEN_WIDTH;
			// [EN] Set view height to screen height. / [RU] Задать высоту вида = высоте экрана.
			fullView.height = SCREEN_HEIGHT;
			// draw a view to a texture
			// [EN] Existing comment "draw a view to a texture" translated: crop render target to 256x256 (keep aspect?) before rendering camera view. / [RU] Перевод комментария «draw a view to a texture»: обрезать цель рендера до 256x256 перед отрисовкой вида камеры.
			renderSystem->CropRenderSize( 256, 256, true );
			// [EN] Render scene from camera fullView into cropped target. / [RU] Отрендерить сцену с камеры fullView в обрезанную цель.
			gameRenderWorld->RenderScene( &fullView );
			// [EN] Save rendered image to shotName TGA file. / [RU] Сохранить отрендеренное изображение в файл shotName.tga.
			renderSystem->CaptureRenderToFile( shotName );
			// [EN] Restore previous render target crop. / [RU] Восстановить предыдущую обрезку цели рендера.
			renderSystem->UnCrop();
		}
	}
}

/*
================
idObjective::Event_Trigger
================
*/
/*
================
[EN] idObjective::Event_Trigger: EV_Activate handler for objective pickup.
     Gets local player; if exists and spawnarg "inv_objective" is set and
     player->hud exists: builds shotName "<map>/<screenshot>.tga", sets HUD
     state strings "screenshot", "objective"="1", "objectivetext" and
     "objectivetitle" from spawnargs, calls player->GiveObjective(title, text,
     shotName). Then scans all gameLocal.entities for first
     idObjectiveComplete with matching "objectivetitle" (case-insensitive
     Icmp) and sets its spawnarg "objEnabled"=true (original comment: a tad
     slow but avoids updating all objectives with name pointer). Schedules
     EV_GetPlayerPos after 2000 ms. Displays objective and arms completion.
[RU] idObjective::Event_Trigger: обработчик EV_Activate для подбора задачи.
     Берёт локального игрока; если он есть, задан "inv_objective" и есть
     player->hud: строит shotName "<карта>/<screenshot>.tga", заполняет строки
     HUD "screenshot", "objective"="1", "objectivetext", "objectivetitle" из
     spawnargs, вызывает player->GiveObjective(title, text, shotName). Затем
     ищет в gameLocal.entities первый idObjectiveComplete с тем же
     "objectivetitle" (Icmp без регистра) и ставит ему "objEnabled"=true
     (комментарий: чуть медленно, зато не нужно обновлять все задачи с
     указателем имени). Планирует EV_GetPlayerPos через 2000 мс. Показывает
     задачу и взводит завершение.
@param activator [EN] Activating entity (stock code uses local player instead) / [RU] Активировавшая сущность (используется локальный игрок)
================
*/
void idObjective::Event_Trigger( idEntity *activator ) {
	// [EN] Local pointer: local player receiving objective. / [RU] Локальный указатель: локальный игрок, получающий задачу.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Local player exists? / [RU] Локальный игрок есть?
	if ( player ) {

		// [EN] Commented-out original call: Pickup(player) disabled; objective UI is set up manually below. / [RU] Закомментированный вызов оригинала: Pickup(player) отключён; интерфейс задачи настраивается ниже вручную.
		//Pickup( player );

		// [EN] Spawnarg "inv_objective" present? / [RU] Spawnarg "inv_objective" задан?
		if ( spawnArgs.GetString( "inv_objective", NULL ) ) {
			// [EN] Player and HUD object exist? / [RU] Игрок и объект HUD существуют?
			if ( player && player->hud ) {
				// [EN] Local string: objective screenshot path; start from map name. / [RU] Локальная строка: путь скриншота задачи; начать с имени карты.
				idStr shotName = gameLocal.GetMapName();
				// [EN] Remove map extension. / [RU] Убрать расширение карты.
				shotName.StripFileExtension();
				// [EN] Append slash. / [RU] Добавить слэш.
				shotName += "/";
				// [EN] Append screenshot spawnarg. / [RU] Добавить spawnarg screenshot.
				shotName += spawnArgs.GetString( "screenshot" );
				// [EN] Force .tga extension. / [RU] Задать расширение .tga.
				shotName.SetFileExtension( ".tga" );
				// [EN] Set HUD state screenshot path. / [RU] Задать HUD-строку screenshot.
				player->hud->SetStateString( "screenshot", shotName );
				// [EN] Mark objective active ("1") in HUD state. / [RU] Отметить задачу активной ("1") в HUD.
				player->hud->SetStateString( "objective", "1" );
				// [EN] Set objective description text in HUD. / [RU] Задать текст задачи в HUD.
				player->hud->SetStateString( "objectivetext", spawnArgs.GetString( "objectivetext" ) );
				// [EN] Set objective title in HUD. / [RU] Задать заголовок задачи в HUD.
				player->hud->SetStateString( "objectivetitle", spawnArgs.GetString( "objectivetitle" ) );
				// [EN] Register objective with player (title, text, screenshot). / [RU] Зарегистрировать задачу у игрока (заголовок, текст, скриншот).
				player->GiveObjective( spawnArgs.GetString( "objectivetitle" ), spawnArgs.GetString( "objectivetext" ), shotName );

				// a tad slow but keeps from having to update all objectives in all maps with a name ptr
				// [EN] Existing comment above translated: linear scan of all entities to avoid maintaining objective name pointers across maps. / [RU] Перевод комментария выше: линейный обход всех сущностей, чтобы не поддерживать указатели имён задач во всех картах.
				for( int i = 0; i < gameLocal.num_entities; i++ ) {
					// [EN] Entity slot exists and is idObjectiveComplete? / [RU] Слот сущности существует и это idObjectiveComplete?
					if ( gameLocal.entities[ i ] && gameLocal.entities[ i ]->IsType( idObjectiveComplete::Type ) ) {
						// [EN] Objective titles match case-insensitively? / [RU] Заголовки задач совпадают без учёта регистра?
						if ( idStr::Icmp( spawnArgs.GetString( "objectivetitle" ), gameLocal.entities[ i ]->spawnArgs.GetString( "objectivetitle" ) ) == 0 ){
							// [EN] Enable matching objective-complete helper. / [RU] Включить подходящий помощник завершения задачи.
							gameLocal.entities[ i ]->spawnArgs.SetBool( "objEnabled", true );
							// [EN] Only first matching objective complete needed. / [RU] Нужен только первый подходящий idObjectiveComplete.
							break;
						}
					}
				}

				// [EN] Schedule player position recording after 2 s. / [RU] Запланировать запоминание позиции игрока через 2 с.
				PostEventMS( &EV_GetPlayerPos, 2000 );
			}
		}
	}
}

/*
================
idObjective::Event_GetPlayerPos
================
*/
/*
================
[EN] idObjective::Event_GetPlayerPos: gets local player; if present stores
     current physics origin in playerPos and schedules EV_HideObjective after
     100 ms passing player as entity argument. Starts polling to hide the
     objective once the player walks away (>64 units).
[RU] idObjective::Event_GetPlayerPos: берёт локального игрока; если есть,
     сохраняет текущий origin физики в playerPos и ставит EV_HideObjective
     через 100 мс с игроком как аргументом. Запускает опрос для скрытия задачи
     после ухода игрока (>64 юнитов).
================
*/
void idObjective::Event_GetPlayerPos() {
	// [EN] Local pointer: local player. / [RU] Локальный указатель: локальный игрок.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player exists? / [RU] Игрок есть?
	if ( player ) {
		// [EN] Record player position at objective display time. / [RU] Запомнить позицию игрока в момент показа задачи.
		playerPos = player->GetPhysics()->GetOrigin();
		// [EN] Start hide polling in 100 ms. / [RU] Запустить опрос скрытия через 100 мс.
		PostEventMS( &EV_HideObjective, 100, player );
	}
}

/*
================
idObjective::Event_HideObjective
================
*/
/*
================
[EN] idObjective::Event_HideObjective: polls local player position. If player
     exists, computes v = player origin - playerPos; if |v| > 64 units calls
     player->HideObjective() and posts EV_Remove at 0 ms (removes helper
     entity); otherwise re-posts itself after 100 ms with player argument.
     Hides objective HUD after the player walked away. Parameter e unused.
[RU] idObjective::Event_HideObjective: опрашивает позицию локального игрока.
     Если игрок есть, считает v = origin игрока - playerPos; при |v| > 64
     единиц вызывает player->HideObjective() и ставит EV_Remove на 0 мс
     (удаляет сущность-помощник); иначе повторяет себя через 100 мс с игроком.
     Скрывает задачу HUD после ухода игрока. Параметр e не используется.
@param e [EN] Entity argument from event (unused) / [RU] Аргумент события (не используется)
================
*/
void idObjective::Event_HideObjective(idEntity *e) {
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player exists? / [RU] Игрок есть?
	if ( player ) {
		// [EN] Local vector: displacement from recorded player position. / [RU] Локальный вектор: смещение от запомненной позиции игрока.
		idVec3 v = player->GetPhysics()->GetOrigin() - playerPos;
		// [EN] Player moved more than 64 units away? / [RU] Игрок отошёл больше чем на 64 единицы?
		if ( v.Length() > 64.0f ) {
			// [EN] Hide objective from player HUD. / [RU] Скрыть задачу в HUD игрока.
			player->HideObjective();
			// [EN] Remove objective helper entity next tick. / [RU] Удалить сущность-помощник задачи на следующем тике.
			PostEventMS( &EV_Remove, 0 );
		// [EN] Player still within 64 units. / [RU] Игрок ещё в пределах 64 единиц.
		} else {
			// [EN] Poll again in 100 ms. / [RU] Опросить снова через 100 мс.
			PostEventMS( &EV_HideObjective, 100, player );
		}
	}
}

/*
=============================================================================
[EN] Section: idVideoCDItem - pickup that gives the player a video.
[RU] Раздел: idVideoCDItem - предмет, выдающий игроку видео.
=============================================================================
*/
/*
===============================================================================

  idVideoCDItem

===============================================================================
*/

/*
================
[EN] Register idVideoCDItem as subclass of idItem (no extra events); close
     event table. GiveToPlayer override grants video and always accepts item.
[RU] Зарегистрировать idVideoCDItem как наследника idItem (без новых событий);
     закрыть таблицу. GiveToPlayer выдаёт видео и всегда принимает предмет.
================
*/
// [EN] Class declaration of idVideoCDItem. / [RU] Объявление класса idVideoCDItem.
CLASS_DECLARATION( idItem, idVideoCDItem )
// [EN] End of idVideoCDItem declaration. / [RU] Конец объявления idVideoCDItem.
END_CLASS

/*
================
idVideoCDItem::Spawn
================
*/
/*
================
[EN] idVideoCDItem::Spawn: empty override in stock code; does not call base
     spawn logic here. Video item setup relies on entity spawn chain/args only.
[RU] idVideoCDItem::Spawn: пустое переопределение в оригинале; базовая логика
     здесь не вызывается. Настройка видеопредмета идёт через цепочку спавна.
================
*/
void idVideoCDItem::Spawn( void ) {
}

/*
================
idVideoCDItem::GiveToPlayer
================
*/
/*
================
[EN] idVideoCDItem::GiveToPlayer: reads spawnarg "video"; if player non-NULL
     and video string non-empty calls player->GiveVideo(str, &spawnArgs).
     Always returns true in stock code (even if historical/unknown video or
     NULL player) so item is consumed after pickup. Gives player a video log.
[RU] idVideoCDItem::GiveToPlayer: читает spawnarg "video"; если игрок не NULL
     и строка видео непустая, вызывает player->GiveVideo(str, &spawnArgs).
     В оригинале всегда возвращает true (даже при NULL-игроке), чтобы предмет
     расходовался. Выдаёт игроку видеозапись.
@param player [EN] Player receiving video (may be NULL) / [RU] Игрок, получающий видео (может быть NULL)
@return [EN] Always true in stock code / [RU] В оригинале всегда true
================
*/
bool idVideoCDItem::GiveToPlayer( idPlayer *player ) {
	// [EN] Local string: video name from spawnarg "video". / [RU] Локальная строка: имя видео из "video".
	idStr str = spawnArgs.GetString( "video" );
	// [EN] Player exists and video name non-empty? / [RU] Игрок есть и имя видео непустое?
	if ( player && str.Length() ) {
		// [EN] Give video with spawnargs to player. / [RU] Выдать видео со spawnargs игроку.
		player->GiveVideo( str, &spawnArgs );
	}
	// [EN] Item accepted/consumed. / [RU] Предмет принят/изъят.
	return true;
}

/*
=============================================================================
[EN] Section: idPDAItem - pickup granting a PDA (audio logs/emails/videos).
[RU] Раздел: idPDAItem - предмет, выдающий КПК (аудиозаписи/письма/видео).
=============================================================================
*/
/*
===============================================================================

  idPDAItem

===============================================================================
*/

/*
================
[EN] Register idPDAItem as subclass of idItem (no extra events); close event
     table. GiveToPlayer override calls player->GivePDA("pda_name").
[RU] Зарегистрировать idPDAItem как наследника idItem (без новых событий);
     закрыть таблицу. GiveToPlayer вызывает player->GivePDA("pda_name").
================
*/
// [EN] Class declaration of idPDAItem. / [RU] Объявление класса idPDAItem.
CLASS_DECLARATION( idItem, idPDAItem )
// [EN] End of idPDAItem declaration. / [RU] Конец объявления idPDAItem.
END_CLASS

/*
================
idPDAItem::GiveToPlayer
================
*/
/*
================
[EN] idPDAItem::GiveToPlayer: reads spawnarg "pda_name"; if player exists
     calls player->GivePDA(str, &spawnArgs); always returns true even for
     NULL player (stock code) so PDA item is consumed on pickup. Adds PDA
     to player's PDA list in gameplay.
[RU] idPDAItem::GiveToPlayer: читает spawnarg "pda_name"; если игрок есть,
     вызывает player->GivePDA(str, &spawnArgs); в оригинале всегда true даже
     при NULL-игроке, чтобы КПК расходовался. Добавляет КПК в список игрока.
@param player [EN] Player receiving PDA (may be NULL) / [RU] Игрок, получающий КПК (может быть NULL)
@return [EN] Always true in stock code / [RU] В оригинале всегда true
================
*/
bool idPDAItem::GiveToPlayer(idPlayer *player) {
	// [EN] Local string: PDA name from spawnarg "pda_name". / [RU] Локальная строка: имя КПК из "pda_name".
	const char *str = spawnArgs.GetString( "pda_name" );
	// [EN] Player exists? / [RU] Игрок есть?
	if ( player ) {
		// [EN] Give PDA and spawnargs to player. / [RU] Выдать КПК и spawnargs игроку.
		player->GivePDA( str, &spawnArgs );
	}
	// [EN] Item accepted/consumed. / [RU] Предмет принят/изъят.
	return true;
}

/*
=============================================================================
[EN] Section: idMoveableItem - rigid-body pickup with separate trigger clip
     model, optional smoke trail, gib support and drop helpers.
[RU] Раздел: idMoveableItem - физический предмет с отдельным клипом-триггером,
     дымовым следом, gib и помощниками выбрасывания.
=============================================================================
*/
/*
===============================================================================

  idMoveableItem

===============================================================================
*/

/*
================
[EN] Register idMoveableItem as subclass of idItem with events:
     EV_DropToFloor -> Event_DropToFloor (no-op override; physics drops body),
     EV_Gib -> Event_Gib (spawn smoke puff and remove item). Close table.
[RU] Зарегистрировать idMoveableItem как наследника idItem с событиями:
     EV_DropToFloor -> Event_DropToFloor (пустое переопределение; физика сама
     роняет тело), EV_Gib -> Event_Gib (дымовой puff и удаление). Закрыть таблицу.
================
*/
// [EN] Class declaration of idMoveableItem. / [RU] Объявление класса idMoveableItem.
CLASS_DECLARATION( idItem, idMoveableItem )
	// [EN] Map EV_DropToFloor to idMoveableItem::Event_DropToFloor. / [RU] Связать EV_DropToFloor с idMoveableItem::Event_DropToFloor.
	EVENT( EV_DropToFloor,	idMoveableItem::Event_DropToFloor )
	// [EN] Map EV_Gib to idMoveableItem::Event_Gib. / [RU] Связать EV_Gib с idMoveableItem::Event_Gib.
	EVENT( EV_Gib,			idMoveableItem::Event_Gib )
// [EN] Close idMoveableItem event table. / [RU] Закрыть таблицу событий idMoveableItem.
END_CLASS

/*
================
idMoveableItem::idMoveableItem
================
*/
/*
================
[EN] idMoveableItem::idMoveableItem: constructor. Clears owned trigger clip
     pointer, smoke particle declaration pointer and smokeTime=0. Physics
     object and trigger are created in Spawn().
[RU] idMoveableItem::idMoveableItem: конструктор. Обнуляет указатель
     клип-модели триггера, указатель частиц дыма и smokeTime=0. Физика и
     триггер создаются в Spawn().
================
*/
idMoveableItem::idMoveableItem() {
	// [EN] No pickup trigger clip model yet. / [RU] Клип-модели триггера подбора ещё нет.
	trigger = NULL;
	// [EN] No smoke particle declaration. / [RU] Декларации частиц дыма нет.
	smoke = NULL;
	// [EN] Smoke emission timestamp zero. / [RU] Метка времени испускания дыма ноль.
	smokeTime = 0;
}

/*
================
idMoveableItem::~idMoveableItem
================
*/
/*
================
[EN] idMoveableItem::~idMoveableItem: destructor. Deletes owned trigger clip
     model if allocated (trigger != NULL). Physics object is member and cleaned
     up automatically; no direct gameplay action.
[RU] idMoveableItem::~idMoveableItem: деструктор. Удаляет принадлежащую
     клип-модель триггера, если она создана. Физика — член класса, чистится
     автоматически; прямого игрового действия нет.
================
*/
idMoveableItem::~idMoveableItem() {
	// [EN] Owned trigger exists? / [RU] Принадлежащий триггер существует?
	if ( trigger ) {
		// [EN] Delete trigger clip model. / [RU] Удалить клип-модель триггера.
		delete trigger;
	}
}

/*
================
idMoveableItem::Save
================
*/
/*
================
[EN] idMoveableItem::Save: serializes rigid-body physicsObj, pickup trigger
     clip model and smoke particle declaration + smokeTime to savegame.
     Restores physical item position/velocity and trigger/smoke after load.
[RU] idMoveableItem::Save: сохраняет физику physicsObj, клип-модель триггера,
     декларацию частиц дыма и smokeTime в сохранение. Восстанавливает
     положение/скорость физического предмета и триггер/дым после загрузки.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idMoveableItem::Save( idSaveGame *savefile ) const {
	// [EN] Save rigid-body physics object state. / [RU] Сохранить состояние физики твёрдого тела.
	savefile->WriteStaticObject( physicsObj );

	// [EN] Save trigger clip model. / [RU] Сохранить клип-модель триггера.
	savefile->WriteClipModel( trigger );

	// [EN] Save smoke particle declaration. / [RU] Сохранить декларацию частиц дыма.
	savefile->WriteParticle( smoke );
	// [EN] Save smoke emission start time. / [RU] Сохранить время старта дыма.
	savefile->WriteInt( smokeTime );
}

/*
================
idMoveableItem::Restore
================
*/
/*
================
[EN] idMoveableItem::Restore: reads physicsObj and calls
     RestorePhysics(&physicsObj); reads trigger clip model, smoke particle
     declaration and smokeTime in Save order. Reattaches restored physics to
     entity so dropped items resume simulating after loading.
[RU] idMoveableItem::Restore: читает physicsObj и вызывает
     RestorePhysics(&physicsObj); читает клип-модель триггера, декларацию частиц
     дыма и smokeTime в порядке Save. Перепривязывает физику к сущности, чтобы
     выброшенные предметы продолжили симуляцию после загрузки.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idMoveableItem::Restore( idRestoreGame *savefile ) {
	// [EN] Read rigid-body physics object. / [RU] Прочитать физический объект.
	savefile->ReadStaticObject( physicsObj );
	// [EN] Reactivate restored physics object. / [RU] Активировать восстановленную физику.
	RestorePhysics( &physicsObj );

	// [EN] Read trigger clip model. / [RU] Прочитать клип-модель триггера.
	savefile->ReadClipModel( trigger );

	// [EN] Read smoke particle declaration. / [RU] Прочитать декларацию частиц дыма.
	savefile->ReadParticle( smoke );
	// [EN] Read smoke start time. / [RU] Прочитать smokeTime.
	savefile->ReadInt( smokeTime );
}

/*
================
idMoveableItem::Spawn
================
*/
/*
================
[EN] idMoveableItem::Spawn: builds physics-driven pickup. Creates separate
     trigger clip model expanded by "triggersize" (default 16), links it to
     gameLocal.clip at item origin/axis and sets CONTENTS_TRIGGER. Resolves
     clip model name from "clipmodel" or falls back to visual "model"; loads
     trace model via collisionModelManager->TrmFromModel (fatal error if
     missing); if "clipshrink" true shrinks trace by CM_CLIP_EPSILON. Reads
     rigid-body density (0.5, clamped 0.001..1000), friction (0.05, 0..1),
     bouncyness (0.6, 0..1). Configures physicsObj: self, clip model,
     origin/axis from current physics, bouncyness, friction 0.6/0.6/config,
     gravity, CONTENTS_RENDERMODEL, clip mask solid/moveableclip, SetPhysics.
     Initializes smoke from "smoke_trail": if non-empty resolves DECL_PARTICLE
     decl, smokeTime=gameLocal.time and activates TH_UPDATEPARTICLES. Makes
     dropped items fall/bounce and emit smoke trail.
[RU] idMoveableItem::Spawn: создаёт физический подбираемый предмет. Отдельная
     клип-модель триггера расширяется на "triggersize" (16), привязывается к
     gameLocal.clip в origin/axis предмета и получает CONTENTS_TRIGGER. Имя
     клипа берётся из "clipmodel" или визуальной "model"; trace-модель грузится
     через collisionModelManager->TrmFromModel (фатально при отсутствии); при
     "clipshrink" сжимается на CM_CLIP_EPSILON. Читает density (0.5, 0.001..
     1000), friction (0.05, 0..1), bouncyness (0.6, 0..1). Настраивает
     physicsObj: self, клип, origin/axis, bouncyness, трение 0.6/0.6/своё,
     гравитацию, CONTENTS_RENDERMODEL, маску solid/moveableclip, SetPhysics.
     Инициализирует дым из "smoke_trail": при непустом ищет DECL_PARTICLE,
     smokeTime=gameLocal.time и включает TH_UPDATEPARTICLES. Выброшенные
     предметы падают/отскакивают и дымят.
================
*/
void idMoveableItem::Spawn( void ) {
	// [EN] Local trace model: convex hull for item rigid body. / [RU] Локальная trace-модель: выпуклый корпус твёрдого тела предмета.
	idTraceModel trm;
	// [EN] Local floats: physics material settings and trigger half-size. / [RU] Локальные float: параметры физики и полуразмер триггера.
	float density, friction, bouncyness, tsize;
	// [EN] Local string: collision model/model name. / [RU] Локальная строка: имя клип-модели/модели.
	idStr clipModelName;
	// [EN] Local bounds: unused temporary bounds variable. / [RU] Локальные bounds: неиспользуемая временная переменная.
	idBounds bounds;

	// create a trigger for item pickup
	// [EN] Existing comment "create a trigger for item pickup" translated: read trigger size spawnarg (default 16). / [RU] Перевод комментария «create a trigger for item pickup»: прочитать размер триггера (по умолчанию 16).
	spawnArgs.GetFloat( "triggersize", "16.0", tsize );
	// [EN] Create owned trigger clip model as expanded box trace model. / [RU] Создать принадлежащую клип-модель триггера как расширенный бокс.
	trigger = new idClipModel( idTraceModel( idBounds( vec3_origin ).Expand( tsize ) ) );
	// [EN] Link trigger clip model to collision world at item origin/axis. / [RU] Привязать клип-модель триггера к миру столкновений в origin/axis предмета.
	trigger->Link( gameLocal.clip, this, 0, GetPhysics()->GetOrigin(), GetPhysics()->GetAxis() );
	// [EN] Trigger detects touches via CONTENTS_TRIGGER. / [RU] Триггер ловит касания через CONTENTS_TRIGGER.
	trigger->SetContents( CONTENTS_TRIGGER );

	// check if a clip model is set
	// [EN] Existing comment "check if a clip model is set" translated: read optional "clipmodel" spawnarg. / [RU] Перевод комментария «check if a clip model is set»: прочитать необязательный "clipmodel".
	spawnArgs.GetString( "clipmodel", "", clipModelName );
	// [EN] No clipmodel specified? / [RU] Клип-модель не задана?
	if ( !clipModelName[0] ) {
		// [EN] Fallback to visual model name (existing inline comment "use the visual model" translated). / [RU] Взять имя визуальной модели (перевод встроенного комментария «use the visual model»).
		clipModelName = spawnArgs.GetString( "model" );		// use the visual model
	}

	// load the trace model
	// [EN] Existing comment "load the trace model" translated: convert model file to trace model; failure fatal. / [RU] Перевод комментария «load the trace model»: преобразовать файл модели в trace-модель; ошибка фатальна.
	if ( !collisionModelManager->TrmFromModel( clipModelName, trm ) ) {
		// [EN] Fatal error reporting item name and bad clip model path. / [RU] Фатальная ошибка с именем предмета и плохим путём клип-модели.
		gameLocal.Error( "idMoveableItem '%s': cannot load collision model %s", name.c_str(), clipModelName.c_str() );
		// [EN] Return after fatal error (compiler safety). / [RU] Выход после фатальной ошибки (для компилятора).
		return;
	}

	// if the model should be shrinked
	// [EN] Existing comment "if the model should be shrinked" translated: "clipshrink" bool shrinks trace hull by one epsilon. / [RU] Перевод комментария «if the model should be shrinked»: bool "clipshrink" сжимает trace-корпус на один эпсилон.
	if ( spawnArgs.GetBool( "clipshrink" ) ) {
		// [EN] Shrink trace model by CM_CLIP_EPSILON. / [RU] Сжать trace-модель на CM_CLIP_EPSILON.
		trm.Shrink( CM_CLIP_EPSILON );
	}

	// get rigid body properties
	// [EN] Existing comment "get rigid body properties" translated: read density (default 0.5). / [RU] Перевод комментария «get rigid body properties»: прочитать density (0.5).
	spawnArgs.GetFloat( "density", "0.5", density );
	// [EN] Clamp density to 0.001..1000. / [RU] Ограничить плотность 0.001..1000.
	density = idMath::ClampFloat( 0.001f, 1000.0f, density );
	// [EN] Read friction (default 0.05). / [RU] Прочитать friction (0.05).
	spawnArgs.GetFloat( "friction", "0.05", friction );
	// [EN] Clamp friction to 0..1. / [RU] Ограничить трение 0..1.
	friction = idMath::ClampFloat( 0.0f, 1.0f, friction );
	// [EN] Read bouncyness (default 0.6). / [RU] Прочитать bouncyness (0.6).
	spawnArgs.GetFloat( "bouncyness", "0.6", bouncyness );
	// [EN] Clamp bouncyness to 0..1. / [RU] Ограничить упругость 0..1.
	bouncyness = idMath::ClampFloat( 0.0f, 1.0f, bouncyness );

	// setup the physics
	// [EN] Existing comment "setup the physics" translated: bind rigid body to this item entity. / [RU] Перевод комментария «setup the physics»: привязать тело к сущности предмета.
	physicsObj.SetSelf( this );
	// [EN] Create physics clip model from trace model with density. / [RU] Создать клип-модель физики из trace-модели с плотностью.
	physicsObj.SetClipModel( new idClipModel( trm ), density );
	// [EN] Set physics origin from entity physics. / [RU] Задать origin физики из физики сущности.
	physicsObj.SetOrigin( GetPhysics()->GetOrigin() );
	// [EN] Set physics orientation from entity physics. / [RU] Задать ориентацию физики из физики сущности.
	physicsObj.SetAxis( GetPhysics()->GetAxis() );
	// [EN] Apply bouncyness. / [RU] Применить упругость.
	physicsObj.SetBouncyness( bouncyness );
	// [EN] Set friction 0.6/0.6/config. / [RU] Задать трение 0.6/0.6/своё.
	physicsObj.SetFriction( 0.6f, 0.6f, friction );
	// [EN] Apply gravity. / [RU] Применить гравитацию.
	physicsObj.SetGravity( gameLocal.GetGravity() );
	// [EN] Physics contents = render model (debris/item collision). / [RU] Содержимое физики = render model (коллизия предмета/обломка).
	physicsObj.SetContents( CONTENTS_RENDERMODEL );
	// [EN] Collide with solid world and moveable clips. / [RU] Сталкивать с твёрдым миром и клипами объектов.
	physicsObj.SetClipMask( MASK_SOLID | CONTENTS_MOVEABLECLIP );
	// [EN] Make rigid body active physics object. / [RU] Сделать тело активной физикой сущности.
	SetPhysics( &physicsObj );

	// [EN] No smoke trail by default. / [RU] Дымового следа по умолчанию нет.
	smoke = NULL;
	// [EN] Reset smoke start time. / [RU] Сбросить время старта дыма.
	smokeTime = 0;
	// [EN] Local string: "smoke_trail" particle name. / [RU] Локальная строка: имя частиц "smoke_trail".
	const char *smokeName = spawnArgs.GetString( "smoke_trail" );
	// [EN] Non-empty smoke trail name? / [RU] Имя дымового следа непустое?
	if ( *smokeName != '\0' ) {
		// [EN] Find particle declaration by name. / [RU] Найти декларацию частиц по имени.
		smoke = static_cast<const idDeclParticle *>( declManager->FindType( DECL_PARTICLE, smokeName ) );
		// [EN] Start smoke time at current game time. / [RU] Старт дыма с текущего игрового времени.
		smokeTime = gameLocal.time;
		// [EN] Activate particle update thinking. / [RU] Включить обновление частиц.
		BecomeActive( TH_UPDATEPARTICLES );
	}
}

/*
================
idMoveableItem::Think
================
*/
/*
================
[EN] idMoveableItem::Think: always runs RunPhysics() for the rigid body. If
     TH_PHYSICS active, relinks pickup trigger clip model to current physics
     origin with identity axis (keeps trigger following tumbling item). If
     TH_UPDATEPARTICLES active, emits smoke particle at item origin/axis via
     gameLocal.smokeParticles->EmitSmoke; when EmitSmoke returns false, resets
     smokeTime=0 and clears TH_UPDATEPARTICLES. Finally Present().
     Drives falling/bouncing items, pickup trigger motion and smoke trail.
[RU] idMoveableItem::Think: всегда выполняет RunPhysics() для тела. При
     активном TH_PHYSICS перепривязывает триггер подбора к текущему origin
     физики с единичной осью (триггер следует за кувыркающимся предметом). При
     TH_UPDATEPARTICLES испускает частицу дыма в origin/axis предмета через
     gameLocal.smokeParticles->EmitSmoke; если EmitSmoke вернул false,
     сбрасывает smokeTime=0 и снимает TH_UPDATEPARTICLES. В конце Present().
     Управляет падением/отскоками, движением триггера и дымом.
================
*/
void idMoveableItem::Think( void ) {

	// [EN] Step rigid-body physics simulation. / [RU] Выполнить шаг физики твёрдого тела.
	RunPhysics();

	// [EN] Physics thinking active? / [RU] Обновление физики активно?
	if ( thinkFlags & TH_PHYSICS ) {
		// update trigger position
		// [EN] Existing comment "update trigger position" translated: move pickup trigger to physics origin with world identity rotation. / [RU] Перевод комментария «update trigger position»: переместить триггер подбора в origin физики с единичной ориентацией.
		trigger->Link( gameLocal.clip, this, 0, GetPhysics()->GetOrigin(), mat3_identity );
	}

	// [EN] Smoke particle updates active? / [RU] Обновление частиц дыма активно?
	if ( thinkFlags & TH_UPDATEPARTICLES ) {
		// [EN] Continue emitting smoke particle at item transform; false when finished? / [RU] Продолжать испускать дым в трансформе предмета; false при завершении?
		if ( !gameLocal.smokeParticles->EmitSmoke( smoke, smokeTime, gameLocal.random.CRandomFloat(), GetPhysics()->GetOrigin(), GetPhysics()->GetAxis() ) ) {
			// [EN] Reset smoke start time. / [RU] Сбросить время старта дыма.
			smokeTime = 0;
			// [EN] Stop particle updates when emitter finished. / [RU] Прекратить обновление частиц по завершении.
			BecomeInactive( TH_UPDATEPARTICLES );
		}
	}

	// [EN] Present updated item physics/visuals. / [RU] Отправить обновлённую физику/визуал предмета.
	Present();
}

/*
================
idMoveableItem::Pickup
================
*/
/*
================
[EN] idMoveableItem::Pickup: delegates to idItem::Pickup(player); if it
     succeeded (ret true), clears the separate trigger clip model contents
     (SetContents(0)) so dropped item cannot be picked up again. Returns ret.
     Extends base pickup for physics items.
[RU] idMoveableItem::Pickup: вызывает idItem::Pickup(player); при успехе
     (ret true) очищает содержимое отдельной клип-модели-триггера
     (SetContents(0)), чтобы предмет нельзя было подобрать повторно. Возвращает
     ret. Расширяет базовый подбор для физических предметов.
@param player [EN] Player picking up item / [RU] Игрок, подбирающий предмет
@return [EN] true if picked up / [RU] true, если подобран
================
*/
bool idMoveableItem::Pickup( idPlayer *player ) {
	// [EN] Perform base item pickup. / [RU] Выполнить базовый подбор предмета.
	bool ret = idItem::Pickup( player );
	// [EN] Pickup succeeded? / [RU] Подбор удался?
	if ( ret ) {
		// [EN] Disable separate pickup trigger clip contents. / [RU] Отключить содержимое отдельного триггера подбора.
		trigger->SetContents( 0 );
	}
	// [EN] Return pickup result. / [RU] Вернуть результат подбора.
	return ret;
}

/*
================
idMoveableItem::DropItem
================
*/
/*
================
[EN] idMoveableItem::DropItem: static helper spawning a dropped item.
     Appends to local idDict args: classname=classname, dropped=1, and
     nodrop=1 (original comment above translated: sometimes drops
     idMoveables, prevent physics from dropping it to floor at spawn). If
     activateDelay nonzero sets triggerFirst=true (so item is not picked up
     immediately). Spawns entity def via gameLocal.SpawnEntityDef(args,
     &item). If spawned: sets physics origin, axis and linear velocity to
     arguments, UpdateVisuals(); if activateDelay posts EV_Activate after
     activateDelay ms with item; if removeDelay==0 defaults to 5*60*1000 ms
     (5 minutes); always posts EV_Remove after removeDelay (original comment:
     remove dropped item after 5 minutes in case it fell unreachable).
     Returns spawned entity pointer or NULL. Core of weapon/health/ammo drops.
[RU] idMoveableItem::DropItem: статический помощник создания выброшенного
     предмета. Заполняет args: classname=classname, dropped=1, nodrop=1
     (перевод комментария выше: иногда выбрасываются idMoveables, нельзя
     ронять их физикой при спавне). При ненулевом activateDelay ставит
     triggerFirst=true (не подбирать сразу). Создаёт entityDef через
     gameLocal.SpawnEntityDef(args, &item). Если создан: задаёт физике origin,
     axis и линейную скорость, UpdateVisuals(); при activateDelay ставит
     EV_Activate через activateDelay мс с item; при removeDelay==0 берёт
     5*60*1000 мс (5 минут); всегда ставит EV_Remove через removeDelay
     (комментарий: удалять выброшенный предмет через 5 минут, если упал в
     недостижимое место). Возвращает указатель или NULL. Основа дропа.
@param classname [EN] Entity class/entityDef name to spawn / [RU] Имя класса/entityDef для создания
@param origin [EN] Initial world origin / [RU] Начальный мировой origin
@param axis [EN] Initial orientation / [RU] Начальная ориентация
@param velocity [EN] Initial linear velocity (units/s) / [RU] Начальная линейная скорость (ед/с)
@param activateDelay [EN] ms before EV_Activate (0 = none) / [RU] мс до EV_Activate (0 = нет)
@param removeDelay [EN] ms before removal (0 = 5 min) / [RU] мс до удаления (0 = 5 мин)
@return [EN] Spawned entity or NULL / [RU] Созданная сущность или NULL
================
*/
idEntity *idMoveableItem::DropItem( const char *classname, const idVec3 &origin, const idMat3 &axis, const idVec3 &velocity, int activateDelay, int removeDelay ) {
	// [EN] Local spawnargs dictionary for dropped entity. / [RU] Локальный словарь spawnargs для выброшенной сущности.
	idDict args;
	// [EN] Local pointer: spawned item entity. / [RU] Локальный указатель: созданная сущность предмета.
	idEntity *item;

	// [EN] Set entity classname to spawn. / [RU] Задать classname создаваемой сущности.
	args.Set( "classname", classname );
	// [EN] Mark item as dropped from another entity. / [RU] Пометить предмет как выброшенный другой сущностью.
	args.Set( "dropped", "1" );

	// we sometimes drop idMoveables here, so set 'nodrop' to 1 so that it doesn't get put on the floor
	// [EN] Existing comment above translated: set nodrop=1 so physics/moveable spawn does not place item on floor at spawn. / [RU] Перевод комментария выше: nodrop=1, чтобы физика/moveable при спавне не ставила предмет на пол.
	args.Set( "nodrop", "1" );

	// [EN] Delayed activation requested? / [RU] Запрошена отложенная активация?
	if ( activateDelay ) {
		// [EN] Block immediate touch pickup until activation arms item. / [RU] Запретить мгновенный подбор касанием до активации.
		args.SetBool( "triggerFirst", true );
	}

	// [EN] Spawn entity from dictionary. / [RU] Создать сущность из словаря.
	gameLocal.SpawnEntityDef( args, &item );
	// [EN] Spawn succeeded? / [RU] Спавн удался?
	if ( item ) {
		// set item position
		// [EN] Existing comment "set item position" translated: set physics origin to drop origin. / [RU] Перевод комментария «set item position»: задать origin физики в точку дропа.
		item->GetPhysics()->SetOrigin( origin );
		// [EN] Set physics orientation to drop axis. / [RU] Задать ориентацию физики.
		item->GetPhysics()->SetAxis( axis );
		// [EN] Set physics linear velocity to launch item. / [RU] Задать линейную скорость физики.
		item->GetPhysics()->SetLinearVelocity( velocity );
		// [EN] Refresh item visuals after teleport. / [RU] Обновить визуал предмета после перемещения.
		item->UpdateVisuals();
		// [EN] Delayed activation wanted? / [RU] Нужна отложенная активация?
		if ( activateDelay ) {
			// [EN] Post EV_Activate after activateDelay ms with item. / [RU] Поставить EV_Activate через activateDelay мс с item.
			item->PostEventMS( &EV_Activate, activateDelay, item );
		}
		// [EN] No removal delay specified? / [RU] Задержка удаления не задана?
		if ( !removeDelay ) {
			// [EN] Default 5-minute lifetime (5*60*1000 ms). / [RU] Время жизни по умолчанию 5 минут (5*60*1000 мс).
			removeDelay = 5 * 60 * 1000;
		}
		// always remove a dropped item after 5 minutes in case it dropped to an unreachable location
		// [EN] Existing comment above translated: always schedule removal after delay in case dropped item lands unreachable. / [RU] Перевод комментария выше: всегда планировать удаление через задержку, если предмет упал в недостижимое место.
		item->PostEventMS( &EV_Remove, removeDelay );
	}
	// [EN] Return spawned item pointer (may be NULL). / [RU] Вернуть указатель созданного предмета (может быть NULL).
	return item;
}

/*
================
idMoveableItem::DropItems

  The entity should have the following key/value pairs set:
	"def_drop<type>Item"			"item def"
	"drop<type>ItemJoint"			"joint name"
	"drop<type>ItemRotation"		"pitch yaw roll"
	"drop<type>ItemOffset"			"x y z"
	"skin_drop<type>"				"skin name"
  To drop multiple items the following key/value pairs can be used:
	"def_drop<type>Item<X>"			"item def"
	"drop<type>Item<X>Joint"		"joint name"
	"drop<type>Item<X>Rotation"		"pitch yaw roll"
	"drop<type>Item<X>Offset"		"x y z"
  where <X> is an aribtrary string.
================
*/
/*
================
[EN] idMoveableItem::DropItems: static helper spawning all dropped equipment
     configured on animated entity `ent`. Existing comment above translated:
     entity should have key/value pairs "def_drop<type>Item" = "item def",
     "drop<type>ItemJoint" = "joint name", "drop<type>ItemRotation" = "pitch
     yaw roll", "drop<type>ItemOffset" = "x y z", "skin_drop<type>" = "skin
     name"; for multiple items "def_drop<type>Item<X>", "drop<type>Item<X>Joint",
     "drop<type>Item<X>Rotation", "drop<type>Item<X>Offset" with arbitrary <X>.
     Iterates spawnargs matching prefix va("def_drop%sItem", type): for each key
     not ending in "Joint"/"Rotation" (those are companion keys), derives base
     key+4 chars, reads "...Joint" from ent spawnargs, resolves joint handle via
     animator; gets joint world transform at gameLocal.time (warning and falls
     back to entity physics origin/axis if invalid joint). Rotation: if global
     g_dropItemRotation non-empty parses pitch yaw roll from it, else reads
     "<key>Rotation" angles (default 0 0 0); rotates axis = angles.ToMat3()*
     axis. Offsets origin by spawnarg "<key>Offset" vector (default 0 0 0).
     Calls DropItem(kv->GetValue(), origin, axis, vec3_origin, 0, 0) and appends
     spawned item to optional list. After items, reads "skin_drop<type>": if
     non-empty finds skin and ent->SetSkin(skin) to hide dropped parts on model.
     Implements weapon/health/ammo drops from dying enemies/machines.
[RU] idMoveableItem::DropItems: статический помощник, создающий всё выброшенное
     снаряжение из анимированной сущности `ent`. Перевод комментария выше: у
     сущности должны быть пары "def_drop<type>Item" = "item def",
     "drop<type>ItemJoint" = "имя сустава", "drop<type>ItemRotation" = "pitch
     yaw roll", "drop<type>ItemOffset" = "x y z", "skin_drop<type>" = "имя
     скина"; для нескольких предметов — "def_drop<type>Item<X>",
     "drop<type>Item<X>Joint", "drop<type>Item<X>Rotation",
     "drop<type>Item<X>Offset" с произвольным <X>.
     Перебирает spawnargs с префиксом va("def_drop%sItem", type): для каждого
     ключа, не заканчивающегося на "Joint"/"Rotation" (это парные ключи),
     получает базовый ключ +4 символа, читает "...Joint" из spawnargs, находит
     сустав через аниматор; берёт мировой трансформ сустава на gameLocal.time
     (при неверном суставе предупреждение и откат к origin/axis физики
     сущности). Поворот: если глобальный g_dropItemRotation непуст — парсит
     pitch yaw roll из него, иначе читает углы "<key>Rotation" (0 0 0);
     вращает axis = angles.ToMat3()*axis. Смещает origin на вектор
     "<key>Offset" (0 0 0). Вызывает DropItem(kv->GetValue(), origin, axis,
     vec3_origin, 0, 0) и добавляет предмет в необязательный list. После
     предметов читает "skin_drop<type>": при непустом находит скин и вызывает
     ent->SetSkin(skin), скрывая выпавшие части на модели. Реализует дроп
     оружия/здоровья/патронов из врагов/механизмов.
@param ent [EN] Animated entity dropping items / [RU] Анимированная сущность, роняющая предметы
@param type [EN] Type tag substituted into spawnarg names (e.g. "Weapon") / [RU] Тег типа в именах spawnargs (например, "Weapon")
@param list [EN] Optional list receiving spawned items (may be NULL) / [RU] Необязательный список созданных предметов (может быть NULL)
================
*/
void idMoveableItem::DropItems( idAnimatedEntity  *ent, const char *type, idList<idEntity *> *list ) {
	// [EN] Local pointer: iterated spawnarg key/value pair. / [RU] Локальный указатель: перебираемая пара ключ/значение.
	const idKeyValue *kv;
	// [EN] Local strings: skin name and pointers into key strings. / [RU] Локальные строки: имя скина и указатели внутрь ключей.
	const char *skinName, *c, *jointName;
	// [EN] Local strings: constructed joint and offset key names. / [RU] Локальные строки: имена ключей сустава и смещения.
	idStr key, key2;
	// [EN] Local vector: computed drop origin. / [RU] Локальный вектор: вычисленный origin дропа.
	idVec3 origin;
	// [EN] Local matrix: computed drop orientation. / [RU] Локальная матрица: вычисленная ориентация дропа.
	idMat3 axis;
	// [EN] Local angles: drop rotation. / [RU] Локальные углы: поворот дропа.
	idAngles angles;
	// [EN] Local pointer: replacement skin declaration. / [RU] Локальный указатель: декларация скина замены.
	const idDeclSkin *skin;
	// [EN] Local joint handle: resolved joint for drop position. / [RU] Локальный хэндл сустава: найденный сустав для позиции дропа.
	jointHandle_t joint;
	// [EN] Local pointer: spawned dropped item. / [RU] Локальный указатель: созданный выброшенный предмет.
	idEntity *item;

	// drop all items
	// [EN] Existing comment "drop all items" translated: find first spawnarg whose key starts with def_drop<type>Item. / [RU] Перевод комментария «drop all items»: найти первый spawnarg с ключом def_drop<type>Item.
	kv = ent->spawnArgs.MatchPrefix( va( "def_drop%sItem", type ), NULL );
	// [EN] Loop over item definition keys. / [RU] Цикл по ключам определений предметов.
	while ( kv ) {

		// [EN] Pointer c to end of def_drop<type>Item key name. / [RU] Указатель c на конец имени ключа def_drop<type>Item.
		c = kv->GetKey().c_str() + kv->GetKey().Length();
		// [EN] Skip companion keys ending with Joint or Rotation (not item defs). / [RU] Пропустить парные ключи, заканчивающиеся на Joint или Rotation (не определения предметов).
		if ( idStr::Icmp( c - 5, "Joint" ) != 0 && idStr::Icmp( c - 8, "Rotation" ) != 0 ) {

			// [EN] Base key name after "def_" prefix. / [RU] Базовое имя ключа после префикса "def_".
			key = kv->GetKey().c_str() + 4;
			// [EN] Copy base key for Offset variant. / [RU] Копия базового ключа для варианта Offset.
			key2 = key;
			// [EN] Build "...Joint" spawnarg name. / [RU] Построить имя spawnarg "...Joint".
			key += "Joint";
			// [EN] Build "...Offset" spawnarg name. / [RU] Построить имя spawnarg "...Offset".
			key2 += "Offset";
			// [EN] Read joint name spawnarg (may be empty). / [RU] Прочитать имя сустава (может быть пустым).
			jointName = ent->spawnArgs.GetString( key );
			// [EN] Resolve joint handle on entity animator. / [RU] Найти хэндл сустава в аниматоре сущности.
			joint = ent->GetAnimator()->GetJointHandle( jointName );
			// [EN] Get joint world transform at current game time? / [RU] Получить мировой трансформ сустава на текущее время?
			if ( !ent->GetJointWorldTransform( joint, gameLocal.time, origin, axis ) ) {
				// [EN] Warn about invalid joint reference in map/spawnargs. / [RU] Предупредить о неверном суставе в карте/spawnargs.
				gameLocal.Warning( "%s refers to invalid joint '%s' on entity '%s'\n", key.c_str(), jointName, ent->name.c_str() );
				// [EN] Fallback origin = entity physics origin. / [RU] Запасной origin = origin физики сущности.
				origin = ent->GetPhysics()->GetOrigin();
				// [EN] Fallback axis = entity physics axis. / [RU] Запасная ось = ось физики сущности.
				axis = ent->GetPhysics()->GetAxis();
			}
			// [EN] Global drop item rotation override non-empty? / [RU] Глобальный override поворота дропа непуст?
			if ( g_dropItemRotation.GetString()[0] ) {
				// [EN] Zero angles before parsing override. / [RU] Обнулить углы перед разбором override.
				angles.Zero();
				// [EN] Parse "pitch yaw roll" floats from g_dropItemRotation. / [RU] Разобрать "pitch yaw roll" из g_dropItemRotation.
				sscanf( g_dropItemRotation.GetString(), "%f %f %f", &angles.pitch, &angles.yaw, &angles.roll );
			// [EN] No global override: use per-entity Rotation spawnarg. / [RU] Нет глобального override: взять spawnarg Rotation сущности.
			} else {
				// [EN] Recompute base key after "def_". / [RU] Заново получить базовый ключ после "def_".
				key = kv->GetKey().c_str() + 4;
				// [EN] Append "Rotation". / [RU] Добавить "Rotation".
				key += "Rotation";
				// [EN] Read per-item rotation angles (default 0 0 0). / [RU] Прочитать углы поворота предмета (0 0 0).
				ent->spawnArgs.GetAngles( key, "0 0 0", angles );
			}
			// [EN] Apply drop rotation relative to joint world axis. / [RU] Применить поворот дропа относительно мировой оси сустава.
			axis = angles.ToMat3() * axis;

			// [EN] Offset joint origin by per-item spawnarg vector (default 0 0 0). / [RU] Сместить origin сустава на вектор предмета (0 0 0).
			origin += ent->spawnArgs.GetVector( key2, "0 0 0" );

			// [EN] Spawn dropped item with zero velocity, no activation/removal delays (DropItem defaults 5 min). / [RU] Создать предмет с нулевой скоростью и без задержек (удаление через 5 мин по умолчанию).
			item = DropItem( kv->GetValue(), origin, axis, vec3_origin, 0, 0 );
			// [EN] Optional output list provided and item spawned? / [RU] Есть выходной список и предмет создан?
			if ( list && item ) {
				// [EN] Append spawned item to caller list. / [RU] Добавить созданный предмет в список вызывающего.
				list->Append( item );
			}
		}

		// [EN] Advance to next matching def_drop<type>Item key. / [RU] Перейти к следующему ключу def_drop<type>Item.
		kv = ent->spawnArgs.MatchPrefix( va( "def_drop%sItem", type ), kv );
	}

	// change the skin to hide all items
	// [EN] Existing comment "change the skin to hide all items" translated: read skin_drop<type> spawnarg. / [RU] Перевод комментария «change the skin to hide all items»: прочитать spawnarg skin_drop<type>.
	skinName = ent->spawnArgs.GetString( va( "skin_drop%s", type ) );
	// [EN] Skin name specified? / [RU] Имя скина задано?
	if ( skinName[0] ) {
		// [EN] Find replacement skin declaration. / [RU] Найти декларацию скина замены.
		skin = declManager->FindSkin( skinName );
		// [EN] Apply skin hiding dropped items on entity. / [RU] Применить скин, скрывающий выпавшие предметы.
		ent->SetSkin( skin );
	}
}

/*
======================
idMoveableItem::WriteToSnapshot
======================
*/
/*
================
[EN] idMoveableItem::WriteToSnapshot: serializes rigid-body physicsObj state
     into network snapshot delta so clients replicate item position, rotation
     and velocity for thrown/dropped objects. Networking/presentation only.
[RU] idMoveableItem::WriteToSnapshot: записывает состояние физики physicsObj в
     дельту сетевого снапшота, чтобы клиенты повторяли положение, вращение и
     скорость брошенных/выпавших предметов. Только сеть/представление.
@param msg [EN] Snapshot delta writer / [RU] Писатель дельты снапшота
================
*/
void idMoveableItem::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// [EN] Write physics state into snapshot. / [RU] Записать состояние физики в снапшот.
	physicsObj.WriteToSnapshot( msg );
}

/*
======================
idMoveableItem::ReadFromSnapshot
======================
*/
/*
================
[EN] idMoveableItem::ReadFromSnapshot: reads physics state from snapshot
     delta; if message changed, calls UpdateVisuals() so rendered item follows
     replicated rigid body on clients. Networking only.
[RU] idMoveableItem::ReadFromSnapshot: читает состояние физики из дельты
     снапшота; если сообщение изменилось, вызывает UpdateVisuals(), чтобы
     модель предмета следовала за реплицированным телом у клиентов. Только сеть.
@param msg [EN] Snapshot delta reader / [RU] Читатель дельты снапшота
================
*/
void idMoveableItem::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	// [EN] Read physics state from snapshot. / [RU] Прочитать состояние физики из снапшота.
	physicsObj.ReadFromSnapshot( msg );
	// [EN] Snapshot data changed? / [RU] Данные снапшота изменились?
	if ( msg.HasChanged() ) {
		// [EN] Refresh item visual transform. / [RU] Обновить визуальный трансформ предмета.
		UpdateVisuals();
	}
}

/*
============
idMoveableItem::Gib
============
*/
/*
================
[EN] idMoveableItem::Gib: destroys moveable item with gib effect. Reads
     "smoke_gib" spawnarg; if non-empty resolves particle declaration and
     emits one smoke puff at renderEntity.origin/axis via
     gameLocal.smokeParticles->EmitSmoke (gameLocal.time, random diversity).
     Then posts EV_Remove at 0 ms to delete entity next tick. Parameters dir
     and damageDefName are ignored in stock code (original quirk).
[RU] idMoveableItem::Gib: уничтожает физический предмет с эффектом gib. Читает
     "smoke_gib"; при непустом находит декларацию частиц и испускает один puff
     дыма в renderEntity.origin/axis через gameLocal.smokeParticles->EmitSmoke
     (gameLocal.time, случайный diversity). Затем ставит EV_Remove на 0 мс для
     удаления на следующем тике. Параметры dir и damageDefName в оригинале не
     используются (особенность).
@param dir [EN] Gib direction (unused in stock code) / [RU] Направление gib (не используется)
@param damageDefName [EN] Damage definition name (unused in stock code) / [RU] Имя определения урона (не используется)
================
*/
void idMoveableItem::Gib( const idVec3 &dir, const char *damageDefName ) {
	// spawn smoke puff
	// [EN] Existing comment "spawn smoke puff" translated: read smoke_gib particle name. / [RU] Перевод комментария «spawn smoke puff»: прочитать имя частиц smoke_gib.
	const char *smokeName = spawnArgs.GetString( "smoke_gib" );
	// [EN] Non-empty smoke_gib name? / [RU] Имя smoke_gib непустое?
	if ( *smokeName != '\0' ) {
		// [EN] Local particle declaration resolved from decl manager. / [RU] Локальная декларация частиц из менеджера деклараций.
		const idDeclParticle *smoke = static_cast<const idDeclParticle *>( declManager->FindType( DECL_PARTICLE, smokeName ) );
		// [EN] Emit one-shot smoke puff at item render origin/axis. / [RU] Испустить разовый puff дыма в origin/axis рендера предмета.
		gameLocal.smokeParticles->EmitSmoke( smoke, gameLocal.time, gameLocal.random.CRandomFloat(), renderEntity.origin, renderEntity.axis );
	}
	// remove the entity
	// [EN] Existing comment "remove the entity" translated: schedule immediate removal next event tick. / [RU] Перевод комментария «remove the entity»: запланировать немедленное удаление на следующем тике.
	PostEventMS( &EV_Remove, 0 );
}

/*
================
idMoveableItem::Event_DropToFloor
================
*/
/*
================
[EN] idMoveableItem::Event_DropToFloor: empty override for physics items;
     original inline comment translated below: physics will drop the moveable
     to the floor by itself, so no trace-based Reposition is needed.
[RU] idMoveableItem::Event_DropToFloor: пустое переопределение для физических
     предметов; перевод встроенного комментария ниже: физика сама уронит тело
     на пол, трассировка не нужна.
================
*/
void idMoveableItem::Event_DropToFloor( void ) {
	// the physics will drop the moveable to the floor
// [EN] Existing comment "the physics will drop the moveable to the floor" translated: no action needed in this handler. / [RU] Перевод комментария «the physics will drop the moveable to the floor»: в обработчике ничего делать не нужно.
}

/*
============
idMoveableItem::Event_Gib
============
*/
/*
================
[EN] idMoveableItem::Event_Gib: EV_Gib handler; calls
     Gib(vec3(0,0,1), damageDefName) (direction parameter ignored by Gib in
     stock). Deletes dropped item with smoke puff. Used when item is destroyed.
[RU] idMoveableItem::Event_Gib: обработчик EV_Gib; вызывает
     Gib(vec3(0,0,1), damageDefName) (направление в оригинале игнорируется).
     Удаляет предмет с дымовым puff. Используется при уничтожении предмета.
@param damageDefName [EN] Damage definition name / [RU] Имя определения урона
================
*/
void idMoveableItem::Event_Gib( const char *damageDefName ) {
	// [EN] Trigger gib on item with upward default direction. / [RU] Запустить gib предмета с направлением вверх по умолчанию.
	Gib( idVec3( 0, 0, 1 ), damageDefName );
}

/*
===============================================================================

  idMoveablePDAItem

===============================================================================
*/

/*
================
[EN] Register idMoveablePDAItem as subclass of idMoveableItem (no extra
     events); close event table. Adds PDA-giving override to physics item.
[RU] Зарегистрировать idMoveablePDAItem как наследника idMoveableItem (без
     новых событий); закрыть таблицу. Добавляет выдачу КПК физическому предмету.
================
*/
// [EN] Class declaration of idMoveablePDAItem. / [RU] Объявление класса idMoveablePDAItem.
CLASS_DECLARATION( idMoveableItem, idMoveablePDAItem )
// [EN] End of idMoveablePDAItem declaration. / [RU] Конец объявления idMoveablePDAItem.
END_CLASS

/*
================
idMoveablePDAItem::GiveToPlayer
================
*/
/*
================
[EN] idMoveablePDAItem::GiveToPlayer: reads spawnarg "pda_name"; if player
     exists calls player->GivePDA(str, &spawnArgs); always returns true
     (stock code) so item is consumed. Allows dropped PDAs to be re-picked.
[RU] idMoveablePDAItem::GiveToPlayer: читает spawnarg "pda_name"; если игрок
     есть, вызывает player->GivePDA(str, &spawnArgs); в оригинале всегда true,
     чтобы предмет расходовался. Позволяет подобрать выброшенный КПК снова.
@param player [EN] Player receiving PDA (may be NULL) / [RU] Игрок, получающий КПК (может быть NULL)
@return [EN] Always true in stock code / [RU] В оригинале всегда true
================
*/
bool idMoveablePDAItem::GiveToPlayer(idPlayer *player) {
	// [EN] Local string: PDA name from "pda_name" spawnarg. / [RU] Локальная строка: имя КПК из "pda_name".
	const char *str = spawnArgs.GetString( "pda_name" );
	// [EN] Player exists? / [RU] Игрок есть?
	if ( player ) {
		// [EN] Give PDA to player. / [RU] Выдать КПК игроку.
		player->GivePDA( str, &spawnArgs );
	}
	// [EN] Item accepted/consumed. / [RU] Предмет принят/изъят.
	return true;
}

/*
===============================================================================

  idItemRemover

===============================================================================
*/

/*
================
[EN] Register idItemRemover as subclass of idEntity with EV_Activate mapped
     to Event_Trigger; close table. Map helper that removes inventory items.
[RU] Зарегистрировать idItemRemover как наследника idEntity с EV_Activate ->
     Event_Trigger; закрыть таблицу. Помощник карты, удаляющий предметы инвентаря.
================
*/
// [EN] Class declaration of idItemRemover. / [RU] Объявление класса idItemRemover.
CLASS_DECLARATION( idEntity, idItemRemover )
	// [EN] Map EV_Activate to idItemRemover::Event_Trigger. / [RU] Связать EV_Activate с idItemRemover::Event_Trigger.
	EVENT( EV_Activate,		idItemRemover::Event_Trigger )
// [EN] Close idItemRemover event table. / [RU] Закрыть таблицу событий idItemRemover.
END_CLASS

/*
================
idItemRemover::Spawn
================
*/
/*
================
[EN] idItemRemover::Spawn: empty override in stock code; remover needs no
     spawn-time setup beyond spawnargs "remove" read later on activation.
[RU] idItemRemover::Spawn: пустое переопределение в оригинале; настройка при
     спавне не нужна, spawnarg "remove" читается позже при активации.
================
*/
void idItemRemover::Spawn( void ) {
}

/*
================
idItemRemover::RemoveItem
================
*/
/*
================
[EN] idItemRemover::RemoveItem: reads spawnarg "remove" (inventory item name)
     and calls player->RemoveInventoryItem(remove). Removes the named item
     from player's inventory (e.g. used when taking/dropping objectives/keys).
[RU] idItemRemover::RemoveItem: читает spawnarg "remove" (имя предмета
     инвентаря) и вызывает player->RemoveInventoryItem(remove). Удаляет
     указанный предмет из инвентаря игрока (например, при изъятии задач/ключей).
@param player [EN] Player whose inventory item is removed / [RU] Игрок, у которого удаляется предмет
================
*/
void idItemRemover::RemoveItem( idPlayer *player ) {
	// [EN] Local string: inventory item name to remove. / [RU] Локальная строка: имя удаляемого предмета инвентаря.
	const char *remove;

	// [EN] Read "remove" spawnarg. / [RU] Прочитать spawnarg "remove".
	remove = spawnArgs.GetString( "remove" );
	// [EN] Remove named inventory item from player. / [RU] Удалить указанный предмет из инвентаря игрока.
	player->RemoveInventoryItem( remove );
}

/*
================
idItemRemover::Event_Trigger
================
*/
/*
================
[EN] idItemRemover::Event_Trigger: EV_Activate handler; if activator is an
     idPlayer calls RemoveItem(static_cast<idPlayer*>(activator)); otherwise
     ignores. Lets map/scripts remove an item from the activating player.
[RU] idItemRemover::Event_Trigger: обработчик EV_Activate; если активатор —
     idPlayer, вызывает RemoveItem(static_cast<idPlayer*>(activator)); иначе
     игнорирует. Позволяет карте/скриптам удалить предмет у активировавшего игрока.
@param activator [EN] Entity activating remover / [RU] Сущность, активировавшая удалитель
================
*/
void idItemRemover::Event_Trigger( idEntity *activator ) {
	// [EN] Activator is a player? / [RU] Активатор — игрок?
	if ( activator->IsType( idPlayer::Type ) ) {
		// [EN] Remove item from that player. / [RU] Удалить предмет у этого игрока.
		RemoveItem( static_cast<idPlayer *>(activator) );
	}
}

/*
===============================================================================

  idObjectiveComplete

===============================================================================
*/

/*
================
[EN] Register idObjectiveComplete as subclass of idItemRemover with events:
     EV_Activate -> Event_Trigger, EV_HideObjective -> Event_HideObjective,
     EV_GetPlayerPos -> Event_GetPlayerPos; close table. Handles completing
     enabled objectives and hiding them after player walks away.
[RU] Зарегистрировать idObjectiveComplete как наследника idItemRemover с
     событиями: EV_Activate -> Event_Trigger, EV_HideObjective ->
     Event_HideObjective, EV_GetPlayerPos -> Event_GetPlayerPos; закрыть
     таблицу. Завершает включённые задачи и скрывает их после ухода игрока.
================
*/
// [EN] Class declaration of idObjectiveComplete. / [RU] Объявление класса idObjectiveComplete.
CLASS_DECLARATION( idItemRemover, idObjectiveComplete )
	// [EN] Map EV_Activate to idObjectiveComplete::Event_Trigger. / [RU] Связать EV_Activate с idObjectiveComplete::Event_Trigger.
	EVENT( EV_Activate,			idObjectiveComplete::Event_Trigger )
	// [EN] Map EV_HideObjective to idObjectiveComplete::Event_HideObjective. / [RU] Связать EV_HideObjective с idObjectiveComplete::Event_HideObjective.
	EVENT( EV_HideObjective,	idObjectiveComplete::Event_HideObjective )
	// [EN] Map EV_GetPlayerPos to idObjectiveComplete::Event_GetPlayerPos. / [RU] Связать EV_GetPlayerPos с idObjectiveComplete::Event_GetPlayerPos.
	EVENT( EV_GetPlayerPos,		idObjectiveComplete::Event_GetPlayerPos )
// [EN] Close idObjectiveComplete event table. / [RU] Закрыть таблицу событий idObjectiveComplete.
END_CLASS

/*
================
idObjectiveComplete::idObjectiveComplete
================
*/
/*
================
[EN] idObjectiveComplete::idObjectiveComplete: constructor. Zeroes playerPos
     (position where objective was completed, used for hide distance check).
[RU] idObjectiveComplete::idObjectiveComplete: конструктор. Обнуляет playerPos
     (позиция завершения задачи для проверки дистанции скрытия).
================
*/
idObjectiveComplete::idObjectiveComplete() {
	// [EN] Zero saved player position. / [RU] Обнулить сохранённую позицию игрока.
	playerPos.Zero();
}

/*
================
idObjectiveComplete::Save
================
*/
/*
================
[EN] idObjectiveComplete::Save: writes playerPos vector to savegame for
     objective hide-distance polling after load.
[RU] idObjectiveComplete::Save: записывает вектор playerPos в сохранение для
     опроса дистанции скрытия задачи после загрузки.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idObjectiveComplete::Save( idSaveGame *savefile ) const {
	// [EN] Save player position at objective completion. / [RU] Сохранить позицию игрока при завершении задачи.
	savefile->WriteVec3( playerPos );
}

/*
================
idObjectiveComplete::Restore
================
*/
/*
================
[EN] idObjectiveComplete::Restore: reads playerPos vector from savegame.
     No event is posted here; HideObjective polling is scheduled by
     Event_Trigger or Respawn flow.
[RU] idObjectiveComplete::Restore: читает вектор playerPos из сохранения.
     Событие здесь не ставится; опрос скрытия задачи запускается из
     Event_Trigger или логики респауна.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idObjectiveComplete::Restore( idRestoreGame *savefile ) {
	// [EN] Restore player position. / [RU] Восстановить playerPos.
	savefile->ReadVec3( playerPos );
}

/*
================
idObjectiveComplete::Spawn
================
*/
/*
================
[EN] idObjectiveComplete::Spawn: marks itself disabled by default
     (spawnarg "objEnabled"=false) and hides its model. It will be enabled
     later by idObjective::Event_Trigger matching "objectivetitle" when the
     corresponding inventory objective is picked up.
[RU] idObjectiveComplete::Spawn: помечает себя выключенным по умолчанию
     ("objEnabled"=false) и скрывает модель. Будет включён позже в
     idObjective::Event_Trigger по совпадению "objectivetitle" при получении
     соответствующей задачи-предмета.
================
*/
void idObjectiveComplete::Spawn( void ) {
	// [EN] Disable objective-complete helper until matching objective enables it. / [RU] Выключить помощник до включения соответствующей задачей.
	spawnArgs.SetBool( "objEnabled", false );
	// [EN] Hide helper model. / [RU] Скрыть модель помощника.
	Hide();
}

/*
================
idObjectiveComplete::Event_Trigger
================
*/
/*
================
[EN] idObjectiveComplete::Event_Trigger: EV_Activate handler for completing
     objective. Returns immediately unless spawnarg "objEnabled" is true
     (armed by idObjective). Gets local player; if exists calls
     RemoveItem(player) (removes inventory item named by "remove"). If
     spawnarg "inv_objective" set and player->hud exists: sets HUD state
     "objective"="2" (completed), "objectivetext"/"objectivetitle" from
     spawnargs, calls player->CompleteObjective(title), and schedules
     EV_GetPlayerPos after 2000 ms. Completes HUD objective and removes item.
[RU] idObjectiveComplete::Event_Trigger: обработчик EV_Activate для завершения
     задачи. Сразу выходит, если "objEnabled" != true (взводится idObjective).
     Берёт локального игрока; если есть, вызывает RemoveItem(player) (удаляет
     предмет инвентаря из "remove"). Если задан "inv_objective" и есть
     player->hud: ставит HUD "objective"="2" (выполнено), "objectivetext"/
     "objectivetitle" из spawnargs, вызывает player->CompleteObjective(title)
     и планирует EV_GetPlayerPos через 2000 мс. Завершает задачу HUD и удаляет
     предмет.
@param activator [EN] Activating entity (stock code uses local player) / [RU] Активировавшая сущность (используется локальный игрок)
================
*/
void idObjectiveComplete::Event_Trigger( idEntity *activator ) {
	// [EN] Objective complete helper disabled? / [RU] Помощник завершения задачи выключен?
	if ( !spawnArgs.GetBool( "objEnabled" ) ) {
		// [EN] Ignore activation until enabled. / [RU] Игнорировать активацию до включения.
		return;
	}
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Local player exists? / [RU] Локальный игрок есть?
	if ( player ) {
		// [EN] Remove inventory item from player. / [RU] Удалить предмет инвентаря у игрока.
		RemoveItem( player );

		// [EN] This is an inventory objective? / [RU] Это задача инвентаря?
		if ( spawnArgs.GetString( "inv_objective", NULL ) ) {
			// [EN] Player has HUD? / [RU] У игрока есть HUD?
			if ( player->hud ) {
				// [EN] Mark objective state "2" (completed) in HUD. / [RU] Отметить состояние задачи "2" (выполнено) в HUD.
				player->hud->SetStateString( "objective", "2" );
				// [EN] Update HUD objective text. / [RU] Обновить текст задачи в HUD.
				player->hud->SetStateString( "objectivetext", spawnArgs.GetString( "objectivetext" ) );
				// [EN] Update HUD objective title. / [RU] Обновить заголовок задачи в HUD.
				player->hud->SetStateString( "objectivetitle", spawnArgs.GetString( "objectivetitle" ) );
				// [EN] Notify player objectives system that objective is complete. / [RU] Уведомить систему задач игрока о завершении.
				player->CompleteObjective( spawnArgs.GetString( "objectivetitle" ) );
				// [EN] Schedule player position capture after 2 s for hide polling. / [RU] Запланировать запоминание позиции игрока через 2 с для опроса скрытия.
				PostEventMS( &EV_GetPlayerPos, 2000 );
			}
		}
	}
}

/*
================
idObjectiveComplete::Event_GetPlayerPos
================
*/
/*
================
[EN] idObjectiveComplete::Event_GetPlayerPos: gets local player; if present
     stores physics origin in playerPos and schedules EV_HideObjective after
     100 ms with player argument. Starts polling to close objective HUD once
     player moves farther than 64 units from completion point.
[RU] idObjectiveComplete::Event_GetPlayerPos: берёт локального игрока; если
     есть, сохраняет origin физики в playerPos и ставит EV_HideObjective через
     100 мс с игроком. Запускает опрос закрытия задачи HUD после ухода игрока
     дальше 64 единиц от точки завершения.
================
*/
void idObjectiveComplete::Event_GetPlayerPos() {
	// [EN] Local pointer: local player. / [RU] Локальный указатель: локальный игрок.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player exists? / [RU] Игрок есть?
	if ( player ) {
		// [EN] Record player position at completion display. / [RU] Запомнить позицию игрока при показе завершения.
		playerPos = player->GetPhysics()->GetOrigin();
		// [EN] Start hide polling in 100 ms. / [RU] Запустить опрос скрытия через 100 мс.
		PostEventMS( &EV_HideObjective, 100, player );
	}
}

/*
================
idObjectiveComplete::Event_HideObjective
================
*/
/*
================
[EN] idObjectiveComplete::Event_HideObjective: polls local player position.
     If player exists: computes v = player origin - playerPos; if |v| > 64
     units calls player->hud->HandleNamedEvent("closeObjective") to close HUD
     objective panel and posts EV_Remove at 0 ms to delete helper entity;
     otherwise re-posts itself after 100 ms with player argument. Parameter e
     ignored. Hides completed objective UI after player walks away.
[RU] idObjectiveComplete::Event_HideObjective: опрашивает позицию локального
     игрока. Если игрок есть: считает v = origin игрока - playerPos; при
     |v| > 64 единиц вызывает player->hud->HandleNamedEvent("closeObjective")
     для закрытия панели задачи и ставит EV_Remove на 0 мс для удаления
     помощника; иначе повторяет себя через 100 мс с игроком. Параметр e
     игнорируется. Скрывает интерфейс выполненной задачи после ухода игрока.
@param e [EN] Entity argument from event (ignored) / [RU] Аргумент события (игнорируется)
================
*/
void idObjectiveComplete::Event_HideObjective( idEntity *e ) {
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player exists? / [RU] Игрок есть?
	if ( player ) {
		// [EN] Local vector: start from player current origin. / [RU] Локальный вектор: начать с текущего origin игрока.
		idVec3 v = player->GetPhysics()->GetOrigin();
		// [EN] Subtract recorded completion position from vector. / [RU] Вычесть запомненную позицию завершения.
		v -= playerPos;
		// [EN] Player moved more than 64 units away? / [RU] Игрок отошёл больше чем на 64 единицы?
		if ( v.Length() > 64.0f ) {
			// [EN] Tell HUD to close objective panel. / [RU] Сообщить HUD о закрытии панели задачи.
			player->hud->HandleNamedEvent( "closeObjective" );
			// [EN] Remove helper entity next tick. / [RU] Удалить сущность-помощник на следующем тике.
			PostEventMS( &EV_Remove, 0 );
		// [EN] Player still within 64 units. / [RU] Игрок ещё в пределах 64 единиц.
		} else {
			// [EN] Poll again in 100 ms. / [RU] Опросить снова через 100 мс.
			PostEventMS( &EV_HideObjective, 100, player );
		}
	}
}
