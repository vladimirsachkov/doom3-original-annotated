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

// [EN] Include guard macro __GAME_ITEM_H__: prevents this header from being included more than once in one translation unit.
// [RU] Include guard macro __GAME_ITEM_H__: макрос защиты от повторного включения заголовка в одной единице трансляции.
#ifndef __GAME_ITEM_H__
#define __GAME_ITEM_H__


/*
===============================================================================
[EN] File overview (Item.h): pickup/usable items and item helpers.
	 - idItem: base pickup entity (trigger volume; touch/trigger or script
	   activation gives it to the player; optional spinning/pulsing highlight;
	   fades/respawns and syncs hidden state over snapshots).
	 - idItemPowerup: gives a timed powerup to the player.
	 - idObjective: "inventory objective" item that adds a HUD objective and
	   takes a screenshot through a camera.
	 - idVideoCDItem / idPDAItem: give a video or PDA and disappear.
	 - idMoveableItem / idMoveablePDAItem: physical item (idPhysics_RigidBody)
	   with a trigger volume, optional smoke trail and gibbing.
	 - idItemRemover / idObjectiveComplete: map-logic helpers that remove an
	   inventory item / complete an objective.
	 Terms: spawnargs = per-entity key/value dictionary from map/entityDef;
	 trigger = clip volume with CONTENTS_TRIGGER; snapshot = network state;
	 PDA = personal data assistant (audio logs/emails/videos in Doom 3).

[RU] Обзор файла (Item.h): подбираемые/используемые предметы и помощники.
	 - idItem: базовый предмет (триггерный объём; касание/триггер или
	   активация скриптом отдаёт его игроку; опциональное вращение/пульсация
	   подсветки; исчезает/респаунится, скрытость синхронизируется снапшотами).
	 - idItemPowerup: выдаёт игроку временный усилитель (powerup).
	 - idObjective: предмет-«задача в инвентаре», добавляет задачу в HUD и
	   делает скриншот через камеру.
	 - idVideoCDItem / idPDAItem: выдают видео или КПК и исчезают.
	 - idMoveableItem / idMoveablePDAItem: физический предмет
	   (idPhysics_RigidBody) с триггером, дымовым следом и разрыванием (gib).
	 - idItemRemover / idObjectiveComplete: служебные сущности карты,
	   удаляющие предмет инвентаря / завершающие задачу.
	 Термины: spawnargs — словарь ключ/значение сущности из карты/entityDef;
	 триггер — клип-объём с CONTENTS_TRIGGER; снапшот — сетевое состояние;
	 PDA (КПК) — персональный цифровой помощник (аудиозаписи/письма/видео).
===============================================================================
*/
/*
===============================================================================

  Items the player can pick up or use.

===============================================================================
*/

/*
===============================================================================
[EN] idItem: base class for items the player can pick up or use. Spawned with
	 a clip model expanded by "triggersize" and CONTENTS_TRIGGER; touch is
	 handled through Event_Touch (only players), script activation through
	 Event_Trigger. Pickup() calls GiveToPlayer(), plays sounds, activates
	 targets and schedules respawn. Owned/used like any idEntity; network sync
	 replicates only the hidden bit.

[RU] idItem: базовый класс предметов, которые игрок может подобрать или
	 использовать. Спавнится с клип-моделью, расширенной на "triggersize", и
	 CONTENTS_TRIGGER; касание обрабатывает Event_Touch (только игроки),
	 активацию скриптом — Event_Trigger. Pickup() вызывает GiveToPlayer(),
	 проигрывает звуки, активирует цели и планирует респаун. Владеется и
	 используется как обычная idEntity; по сети передаётся только бит скрытости.
===============================================================================
*/
class idItem : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idItem in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idItem в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idItem );

	/*
	====================
	[EN] idItem: constructor. Resets spin/pulse/canPickUp flags, pulse timing
	     fields, shell handle/material and orgOrigin.
	[RU] idItem: конструктор. Сбрасывает флаги spin/pulse/canPickUp, поля
	     тайминга подсветки, хэндл/материал оболочки и orgOrigin.
	====================
	*/
							idItem();
	/*
	====================
	[EN] ~idItem: destructor. Frees the highlight shell render entity if it
	     was created.
	[RU] ~idItem: деструктор. Освобождает сущность рендера оболочки подсветки,
	     если она была создана.
	====================
	*/
	virtual					~idItem();

	/*
	====================
	[EN] Save: writes item state (orgOrigin, spin, pulse, canPickUp, shell
	     material, pulse timing fields) to a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает состояние предмета (orgOrigin, spin, pulse,
	     canPickUp, материал оболочки, тайминги подсветки) в сохранение.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads the saved item state and resets itemShellHandle to -1.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает сохранённое состояние предмета и сбрасывает
	     itemShellHandle в -1.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: reads spawnargs "dropToFloor", "triggersize", "start_off",
	     "owner", "spin", "nopulse" (commented out), "triggerFirst" and
	     "no_touch"; sets up trigger contents, optional spin, pickup gate and
	     highlight shell material.
	[RU] Spawn: читает spawnargs "dropToFloor", "triggersize", "start_off",
	     "owner", "spin", "nopulse" (закомментирован), "triggerFirst" и
	     "no_touch"; настраивает содержимое триггера, вращение, разрешение
	     подбора и материал оболочки подсветки.
	====================
	*/
	void					Spawn( void );
	/*
	====================
	[EN] GetAttributes: copies all spawnargs whose key starts with "inv_"
	     into attributes with the "inv_" prefix stripped (inventory metadata).
	     @param attributes [EN] output dictionary receiving the stripped key/value pairs. [RU] выходной словарь для пар ключ/значение без префикса.
	[RU] GetAttributes: копирует все spawnargs с префиксом "inv_" в attributes,
	     отрезая префикс "inv_" (метаданные инвентаря).
	====================
	*/
	void					GetAttributes( idDict &attributes );
	/*
	====================
	[EN] GiveToPlayer: base implementation gives the item to the player's
	     inventory (GiveInventoryItem for "inv_carry", otherwise GiveItem);
	     returns false for NULL player or if the player refused.
	     @param player [EN] player receiving the item (may be NULL). [RU] игрок, получающий предмет (может быть NULL).
	     @return [EN] true if the item was accepted. [RU] true, если предмет принят.
	[RU] GiveToPlayer: базовая реализация отдаёт предмет в инвентарь игрока
	     (GiveInventoryItem при "inv_carry", иначе GiveItem); возвращает false
	     для NULL-игрока или если игрок не принял предмет.
	====================
	*/
	virtual bool			GiveToPlayer( idPlayer *player );
	/*
	====================
	[EN] Pickup: performs pickup: GiveToPlayer, server EVENT_PICKUP, pickup
	     sound, ActivateTargets, clears contents, hides model, removes shell,
	     then schedules respawn (or removal after 5 s) according to "respawn",
	     "dropped", "no_respawn", "inv_objective", "inv_carry".
	     @param player [EN] player picking the item up. [RU] игрок, подбирающий предмет.
	     @return [EN] true if the item was given and consumed, false otherwise. [RU] true, если предмет выдан и изъят, иначе false.
	[RU] Pickup: выполняет подбор: GiveToPlayer, серверное EVENT_PICKUP, звук
	     подбора, ActivateTargets, очистка содержимого, скрытие модели, удаление
	     оболочки, затем планирует респаун (или удаление через 5 с) по "respawn",
	     "dropped", "no_respawn", "inv_objective", "inv_carry".
	====================
	*/
	virtual bool			Pickup( idPlayer *player );
	/*
	====================
	[EN] Think: while TH_THINK is active and spin is true, rotates the item
	     about Z and bobs it around orgOrigin (visual pickup animation); then
	     calls Present().
	[RU] Think: пока активен TH_THINK и spin = true, вращает предмет вокруг Z
	     и покачивает его около orgOrigin (анимация подбора); затем вызывает
	     Present().
	====================
	*/
	virtual void			Think( void );
	/*
	====================
	[EN] Present: calls idEntity::Present() and, if visible and pulse is set,
	     creates/updates the highlight shell render entity using the
	     idItem::ModelCallback so the shell can glow when looked at.
	[RU] Present: вызывает idEntity::Present() и, если предмет видим и включён
	     pulse, создаёт/обновляет сущность рендера оболочки подсветки с
	     idItem::ModelCallback, чтобы оболочка светилась при взгляде на неё.
	====================
	*/
	virtual void			Present();

	/*
	====================
	[EN] Item network events starting at idEntity::EVENT_MAXEVENTS:
	       EVENT_PICKUP - server tells clients the item was picked up (sound,
	                      hide, remove shell);
	       EVENT_RESPAWN - respawn event replicated to clients;
	       EVENT_RESPAWNFX - respawn effect event replicated to clients;
	       EVENT_MAXEVENTS - next free event id for subclasses.
	[RU] Сетевые события предмета, начиная с idEntity::EVENT_MAXEVENTS:
	       EVENT_PICKUP - сервер сообщает клиентам о подборе (звук, скрытие,
	                      удаление оболочки);
	       EVENT_RESPAWN - событие респауна, реплицируемое клиентам;
	       EVENT_RESPAWNFX - событие эффекта респауна для клиентов;
	       EVENT_MAXEVENTS - следующий свободный id для наследников.
	====================
	*/
	enum {
		EVENT_PICKUP = idEntity::EVENT_MAXEVENTS,
		EVENT_RESPAWN,
		EVENT_RESPAWNFX,
		EVENT_MAXEVENTS
	};

	/*
	====================
	[EN] ClientPredictionThink: on clients runs Think() only on new frames
	     (the spin/bob state is not sent through snapshots).
	[RU] ClientPredictionThink: на клиентах вызывает Think() только на новых
	     кадрах (состояние вращения/покачивания не передаётся снапшотами).
	====================
	*/
	virtual void			ClientPredictionThink( void );
	/*
	====================
	[EN] ClientReceiveEvent: handles replicated EVENT_PICKUP (sound, hide,
	     remove shell), EVENT_RESPAWN and EVENT_RESPAWNFX; defers unknown
	     events to idEntity.
	     @param event [EN] event id. [RU] id события.
	     @param time [EN] local client time when received (ms). [RU] локальное время клиента при получении (мс).
	     @param msg [EN] event payload message. [RU] сообщение с данными события.
	     @return [EN] true if handled, false otherwise. [RU] true, если обработано, иначе false.
	[RU] ClientReceiveEvent: обрабатывает реплицированные EVENT_PICKUP (звук,
	     скрытие, удаление оболочки), EVENT_RESPAWN и EVENT_RESPAWNFX; неизвестные
	     события передаёт в idEntity.
	====================
	*/
	virtual bool			ClientReceiveEvent( int event, int time, const idBitMsg &msg );

	// [EN] Translation of the original "// networking" section comment: the next two methods serialize item state for network snapshots.
	// [RU] Перевод исходного комментария "// networking": следующие два метода сериализуют состояние предмета для сетевых снапшотов.
	// networking
	/*
	====================
	[EN] WriteToSnapshot: writes one bit, IsHidden(), into the snapshot delta.
	     @param msg [EN] snapshot message being written. [RU] сообщение снапшота для записи.
	[RU] WriteToSnapshot: записывает один бит IsHidden() в дельту снапшота.
	====================
	*/
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads the hidden bit and calls Hide() or Show().
	     @param msg [EN] snapshot message being read. [RU] сообщение снапшота для чтения.
	[RU] ReadFromSnapshot: читает бит скрытости и вызывает Hide() или Show().
	====================
	*/
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );

private:
	// [EN] orgOrigin: world position (game units) of the item at Spawn(); anchor for spin/bob and restored on respawn.
	// [RU] orgOrigin: мировое положение предмета (игровые юниты) при Spawn(); опора для вращения/покачивания и позиция при респауне.
	idVec3					orgOrigin;
	// [EN] spin: true if the item rotates and bobs in Think() (spawnarg "spin" or multiplayer).
	// [RU] spin: true, если предмет вращается и покачивается в Think() (spawnarg "spin" или мультиплеер).
	bool					spin;
	// [EN] pulse: enables the highlight shell pulse effect; in stock code Spawn() always sets it false (original commented-out "nopulse" hack).
	// [RU] pulse: включает пульсирующую оболочку подсветки; в стоковом коде Spawn() всегда ставит false (оригинальный закомментированный хак "nopulse").
	bool					pulse;
	// [EN] canPickUp: gate for touch pickup; false when "triggerFirst" or "no_touch" is set; cleared on activation if triggerFirst.
	// [RU] canPickUp: разрешение подбора касанием; false при "triggerFirst" или "no_touch"; сбрасывается при активации с triggerFirst.
	bool					canPickUp;

	// [EN] Translation of the original "// for item pulse effect" comment: the following two fields belong to the (normally disabled) highlight shell effect.
	// [RU] Перевод исходного комментария "// for item pulse effect": следующие два поля относятся к (обычно отключённому) эффекту оболочки подсветки.
	// for item pulse effect
	// [EN] itemShellHandle: render-world handle of the highlight shell entity, or -1 if not created.
	// [RU] itemShellHandle: хэндл сущности оболочки подсветки в мире рендера или -1, если не создана.
	int						itemShellHandle;
	// [EN] shellMaterial: material assigned to the highlight shell ("itemHighlightShell"); saved/restored as material.
	// [RU] shellMaterial: материал оболочки подсветки ("itemHighlightShell"); сохраняется/читается как материал.
	const idMaterial *		shellMaterial;

	// [EN] Translation of the original "// used to update the item pulse effect" comment: the next four mutable fields cache render-view data used by UpdateRenderEntity().
	// [RU] Перевод исходного комментария "// used to update the item pulse effect": следующие четыре mutable-поля кэшируют данные вида для UpdateRenderEntity().
	// used to update the item pulse effect
	// [EN] inView: cached whether the item was near the view center (dot > 0.94) on the last render callback; mutable because updated from a const method.
	// [RU] inView: кэш того, был ли предмет близко к центру вида (dot > 0.94) при последнем вызове рендера; mutable, т.к. меняется в const-методе.
	mutable bool			inView;
	// [EN] inViewTime: renderView->time (milliseconds) when the current 2-second pulse cycle started; mutable cache.
	// [RU] inViewTime: renderView->time (мс), когда начался текущий 2-секундный цикл пульсации; mutable-кэш.
	mutable int				inViewTime;
	// [EN] lastCycle: index of the last completed 2-second pulse cycle, used to fade the shell out and restart cleanly; mutable.
	// [RU] lastCycle: номер последнего завершённого 2-секундного цикла пульсации; по нему оболочка гаснет и цикл начинается заново; mutable.
	mutable int				lastCycle;
	// [EN] lastRenderViewTime: renderView->time (milliseconds) of the last UpdateRenderEntity() call to avoid duplicate work for one view frame.
	// [RU] lastRenderViewTime: renderView->time (мс) последнего вызова UpdateRenderEntity(), чтобы не повторять работу для одного кадра вида.
	mutable int				lastRenderViewTime;

	/*
	====================
	[EN] UpdateRenderEntity: per-view callback for the highlight shell; once
	     per renderView->time computes whether the item is in view and sets
	     renderEntity->shaderParms[4] to fade/pulse brightness over a 2 s cycle.
	     @param renderEntity [EN] render entity of the shell whose shader parms are modified. [RU] сущность рендера оболочки, чьи параметры шейдера меняются.
	     @param renderView [EN] current view (origin, axis, time in ms). [RU] текущий вид (позиция, оси, время в мс).
	     @return [EN] true if shader parms changed (caller should update), false if duplicate view frame. [RU] true, если параметры изменены (нужно обновить), false для повторного кадра вида.
	[RU] UpdateRenderEntity: callback оболочки подсветки для каждого вида;
	     раз за renderView->time определяет, в центре ли вида предмет, и
	     выставляет renderEntity->shaderParms[4] для затухания/пульсации за 2 с.
	====================
	*/
	bool					UpdateRenderEntity( renderEntity_s *renderEntity, const renderView_t *renderView ) const;
	/*
	====================
	[EN] ModelCallback: static renderer callback that resolves the owning item
	     from renderEntity->entityNum and forwards to its
	     UpdateRenderEntity(); returns false for non-view callbacks.
	     @param renderEntity [EN] render entity being drawn. [RU] сущность рендера, которая рисуется.
	     @param renderView [EN] current view or NULL for non-view traces. [RU] текущий вид или NULL для нетривиальных вызовов.
	     @return [EN] true if the render entity should be updated/redrawn. [RU] true, если сущность рендера нужно обновить/перерисовать.
	[RU] ModelCallback: статический callback рендера, находит предмет по
	     renderEntity->entityNum и передаёт вызов в его UpdateRenderEntity();
	     возвращает false, если renderView == NULL.
	====================
	*/
	static bool				ModelCallback( renderEntity_s *renderEntity, const renderView_t *renderView );

	/*
	====================
	[EN] Event_DropToFloor: traces down 64 units from the item and moves its
	     origin to the hit point, unless bound to another entity.
	[RU] Event_DropToFloor: трассирует вниз на 64 юнита от предмета и
	     переносит его origin в точку попадания, если он не привязан к другой
	     сущности.
	====================
	*/
	void					Event_DropToFloor( void );
	/*
	====================
	[EN] Event_Touch: EV_Touch handler; if the toucher is a player and
	     canPickUp is true, calls Pickup().
	     @param other [EN] entity touching the item trigger. [RU] сущность, коснувшаяся триггера предмета.
	     @param trace [EN] collision trace of the touch (unused here). [RU] трассировка касания (здесь не используется).
	[RU] Event_Touch: обработчик EV_Touch; если коснулся игрок и canPickUp
	     истинно, вызывает Pickup().
	====================
	*/
	void					Event_Touch( idEntity *other, trace_t *trace );
	/*
	====================
	[EN] Event_Trigger: EV_Activate handler. With triggerFirst and
	     canPickUp == false it just enables pickup and arms the item; if the
	     activator is a player, calls Pickup().
	     @param activator [EN] entity that activated the item. [RU] сущность, активировавшая предмет.
	[RU] Event_Trigger: обработчик EV_Activate. При triggerFirst и
	     canPickUp == false просто разрешает подбор и «взводит» предмет; если
	     активатор — игрок, вызывает Pickup().
	====================
	*/
	void					Event_Trigger( idEntity *activator );
	/*
	====================
	[EN] Event_Respawn: respawns the item: sends EVENT_RESPAWN on server,
	     shows model, resets pulse timing, restores CONTENTS_TRIGGER, moves
	     back to orgOrigin, plays snd_respawn and cancels EV_RespawnItem.
	[RU] Event_Respawn: возрождает предмет: шлёт EVENT_RESPAWN на сервере,
	     показывает модель, сбрасывает тайминги подсветки, возвращает
	     CONTENTS_TRIGGER, переносит в orgOrigin, играет snd_respawn и отменяет
	     EV_RespawnItem.
	====================
	*/
	void					Event_Respawn( void );
	/*
	====================
	[EN] Event_RespawnFx: sends EVENT_RESPAWNFX on server and starts the
	     "fxRespawn" effect if defined.
	[RU] Event_RespawnFx: шлёт EVENT_RESPAWNFX на сервере и запускает эффект
	     "fxRespawn", если он задан.
	====================
	*/
	void					Event_RespawnFx( void );
};

/*
===============================================================================
[EN] idItemPowerup: pickup that grants a timed powerup (e.g. berserk,
	 invisibility in multiplayer). Spawnargs "time" (seconds) and "type"
	 (integer powerup id) are passed to idPlayer::GivePowerUp().
[RU] idItemPowerup: предмет, выдающий временный усилитель (например, берсерк,
	 невидимость в мультиплеере). Spawnargs "time" (секунды) и "type"
	 (целочисленный id усилителя) передаются в idPlayer::GivePowerUp().
===============================================================================
*/
class idItemPowerup : public idItem {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idItemPowerup in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idItemPowerup в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idItemPowerup );

	/*
	====================
	[EN] idItemPowerup: constructor. Zeroes duration `time` and powerup `type`.
	[RU] idItemPowerup: конструктор. Обнуляет длительность `time` и `type` усилителя.
	====================
	*/
							idItemPowerup();

	/*
	====================
	[EN] Save: writes powerup time and type to a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает время и тип усилителя в сохранение.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads powerup time and type from a savegame.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает время и тип усилителя из сохранения.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: reads "time" (default 30 seconds) and "type" (default 0)
	     spawnargs for the powerup.
	[RU] Spawn: читает spawnargs "time" (по умолчанию 30 секунд) и "type"
	     (по умолчанию 0) для усилителя.
	====================
	*/
	void					Spawn();
	/*
	====================
	[EN] GiveToPlayer: refuses for spectating players, otherwise calls
	     idPlayer::GivePowerUp(type, time * 1000 ms) and always returns true.
	     @param player [EN] player receiving the powerup. [RU] игрок, получающий усилитель.
	     @return [EN] true unless the player is spectating (then false). [RU] true, если игрок не в режиме наблюдателя (иначе false).
	[RU] GiveToPlayer: отказывает наблюдателям, иначе вызывает
	     idPlayer::GivePowerUp(type, time * 1000 мс) и всегда возвращает true.
	====================
	*/
	virtual bool			GiveToPlayer( idPlayer *player );

private:
	// [EN] time: powerup duration in seconds (spawnarg "time", default 30); multiplied by 1000 when passed to GivePowerUp().
	// [RU] time: длительность усилителя в секундах (spawnarg "time", по умолчанию 30); умножается на 1000 при передаче в GivePowerUp().
	int						time;
	// [EN] type: integer powerup type id (spawnarg "type", default 0) passed to idPlayer::GivePowerUp().
	// [RU] type: целочисленный id типа усилителя (spawnarg "type", по умолчанию 0), передаётся в idPlayer::GivePowerUp().
	int						type;
};

/*
===============================================================================
[EN] idObjective: an "inventory objective" pickup. On activation (EV_Activate)
	 it registers a HUD objective (screenshot + title + text) for the local
	 player, enables matching idObjectiveComplete entities and later hides the
	 objective once the player has moved more than 64 units away from the
	 recorded playerPos. Spawn() hides the item itself.
[RU] idObjective: предмет-«задача в инвентаре». При активации (EV_Activate)
	 добавляет задачу в HUD локального игрока (скриншот + заголовок + текст),
	 включает подходящие сущности idObjectiveComplete, а затем скрывает задачу,
	 когда игрок отошёл более чем на 64 юнита от запомненной playerPos. Spawn()
	 прячет сам предмет.
===============================================================================
*/
class idObjective : public idItem {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idObjective in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idObjective в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idObjective );

	/*
	====================
	[EN] idObjective: constructor. Zeroes playerPos.
	[RU] idObjective: конструктор. Обнуляет playerPos.
	====================
	*/
							idObjective();

	/*
	====================
	[EN] Save: writes playerPos to a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает playerPos в сохранение.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads playerPos and posts EV_CamShot after 250 ms so the
	     objective screenshot is available again.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает playerPos и ставит EV_CamShot через 250 мс, чтобы
	     скриншот задачи снова был доступен.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: hides the item and posts EV_CamShot after 250 ms.
	[RU] Spawn: прячет предмет и ставит EV_CamShot через 250 мс.
	====================
	*/
	void					Spawn();

private:
	// [EN] playerPos: world-space position (game units) of the player at the moment the objective is shown; used to detect when the player walked > 64 units away.
	// [RU] playerPos: мировое положение игрока (игровые юниты) в момент показа задачи; по нему определяется уход игрока дальше 64 юнитов.
	idVec3					playerPos;

	/*
	====================
	[EN] Event_Trigger: EV_Activate handler for the local player: fills HUD
	     state strings from spawnargs, calls player->GiveObjective(), enables
	     the matching idObjectiveComplete (same objectivetitle) and schedules
	     EV_GetPlayerPos in 2000 ms.
	     @param activator [EN] activating entity (unused; local player is used). [RU] активировавшая сущность (не используется; берётся локальный игрок).
	[RU] Event_Trigger: обработчик EV_Activate для локального игрока: заполняет
	     строки состояния HUD из spawnargs, вызывает player->GiveObjective(),
	     включает подходящую idObjectiveComplete (по objectivetitle) и планирует
	     EV_GetPlayerPos через 2000 мс.
	====================
	*/
	void					Event_Trigger( idEntity *activator );
	/*
	====================
	[EN] Event_HideObjective: polls player position every 100 ms; once the
	     player is more than 64 units from playerPos, hides the objective and
	     removes this entity.
	     @param e [EN] entity argument passed by the event (stock code ignores it). [RU] аргумент события (в стоковом коде не используется).
	[RU] Event_HideObjective: опрашивает позицию игрока каждые 100 мс; когда
	     игрок дальше 64 юнитов от playerPos, скрывает задачу и удаляет эту
	     сущность.
	====================
	*/
	void					Event_HideObjective( idEntity *e );
	/*
	====================
	[EN] Event_GetPlayerPos: records the local player's origin in playerPos
	     and schedules EV_HideObjective after 100 ms.
	[RU] Event_GetPlayerPos: запоминает origin локального игрока в playerPos и
	     планирует EV_HideObjective через 100 мс.
	====================
	*/
	void					Event_GetPlayerPos();
	/*
	====================
	[EN] Event_CamShot: renders the camera entity named by spawnarg "camShot"
	     into a 256x256 TGA screenshot named "<map>/<screenshot>.tga" (used as
	     the objective icon).
	[RU] Event_CamShot: рендерит камеру-сущность из spawnarg "camShot" в
	     TGA-скриншот 256x256 с именем "<карта>/<screenshot>.tga" (иконка
	     задачи).
	====================
	*/
	void					Event_CamShot();
};

/*
===============================================================================
[EN] idVideoCDItem: pickup that gives the player a video (spawnarg "video")
	 via idPlayer::GiveVideo() when picked up.
[RU] idVideoCDItem: предмет, выдающий игроку видео (spawnarg "video") через
	 idPlayer::GiveVideo() при подборе.
===============================================================================
*/
class idVideoCDItem : public idItem {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idVideoCDItem in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idVideoCDItem в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idVideoCDItem );

	/*
	====================
	[EN] Spawn: overrides idItem::Spawn() with an empty body in stock code
	     (no extra setup for video discs).
	[RU] Spawn: переопределяет idItem::Spawn() пустым телом в стоковом коде
	     (дополнительной настройки для видеодисков нет).
	====================
	*/
	void					Spawn();
	/*
	====================
	[EN] GiveToPlayer: if player is valid and "video" is non-empty, calls
	     player->GiveVideo(video, &spawnArgs); always returns true.
	     @param player [EN] player receiving the video (may be NULL). [RU] игрок, получающий видео (может быть NULL).
	     @return [EN] always true in stock code. [RU] в стоковом коде всегда true.
	[RU] GiveToPlayer: если игрок есть и "video" непусто, вызывает
	     player->GiveVideo(video, &spawnArgs); всегда возвращает true.
	====================
	*/
	virtual bool			GiveToPlayer( idPlayer *player );
};

/*
===============================================================================
[EN] idPDAItem: pickup that gives the player a PDA (spawnarg "pda_name") via
	 idPlayer::GivePDA().
[RU] idPDAItem: предмет, выдающий игроку КПК (spawnarg "pda_name") через
	 idPlayer::GivePDA().
===============================================================================
*/
class idPDAItem : public idItem {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idPDAItem in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idPDAItem в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idPDAItem );

	/*
	====================
	[EN] GiveToPlayer: if player is valid, calls GivePDA("pda_name",
	     &spawnArgs); always returns true.
	     @param player [EN] player receiving the PDA (may be NULL). [RU] игрок, получающий КПК (может быть NULL).
	     @return [EN] always true in stock code. [RU] в стоковом коде всегда true.
	[RU] GiveToPlayer: если игрок есть, вызывает GivePDA("pda_name",
	     &spawnArgs); всегда возвращает true.
	====================
	*/
	virtual bool			GiveToPlayer( idPlayer *player );
};

/*
===============================================================================
[EN] idMoveableItem: a pickup that is also a rigid body (idPhysics_RigidBody),
	 so dropped items bounce and settle on the floor. It keeps a separate
	 sphere-like trigger clip model for pickup, an optional smoke particle
	 trail ("smoke_trail") and supports gibbing ("smoke_gib"). Static helpers
	 DropItem/DropItems spawn dropped items from entity spawnargs such as
	 "def_drop<type>Item", "drop<type>ItemJoint", "...Offset", "...Rotation".

[RU] idMoveableItem: предмет, который одновременно является твёрдым телом
	 (idPhysics_RigidBody), поэтому выброшенные предметы падают и успокаиваются
	 на полу. Держит отдельную сферическую клип-модель-триггер для подбора,
	 необязательный дымовой след ("smoke_trail") и поддерживает разрывание
	 ("smoke_gib"). Статические помощники DropItem/DropItems создают предметы
	 по spawnargs сущности вроде "def_drop<type>Item", "drop<type>ItemJoint",
	 "...Offset", "...Rotation".
===============================================================================
*/
class idMoveableItem : public idItem {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idMoveableItem in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idMoveableItem в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idMoveableItem );

	/*
	====================
	[EN] idMoveableItem: constructor. Sets trigger/smoke pointers to NULL and
	     smokeTime = 0.
	[RU] idMoveableItem: конструктор. Ставит указатели trigger/smoke в NULL и
	     smokeTime = 0.
	====================
	*/
							idMoveableItem();
	/*
	====================
	[EN] ~idMoveableItem: destructor. Deletes the owned trigger clip model.
	[RU] ~idMoveableItem: деструктор. Удаляет принадлежащую клип-модель триггера.
	====================
	*/
	virtual					~idMoveableItem();

	/*
	====================
	[EN] Save: writes physicsObj, trigger clip model and smoke trail state to
	     a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает physicsObj, клип-модель триггера и состояние дыма в
	     сохранение.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads physicsObj, trigger clip model and smoke state back.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает обратно physicsObj, клип-модель триггера и состояние дыма.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: creates the pickup trigger clip model ("triggersize", default
	     16), builds the rigid-body trace model from "clipmodel"/"model" with
	     density/friction/bouncyness, and starts the optional "smoke_trail"
	     particle system.
	[RU] Spawn: создаёт клип-модель триггера подбора ("triggersize", по
	     умолчанию 16), строит trace-модель твёрдого тела из "clipmodel"/"model"
	     с плотностью/трением/упругостью и запускает необязательную систему
	     частиц "smoke_trail".
	====================
	*/
	void					Spawn( void );
	/*
	====================
	[EN] Think: runs rigid-body physics, keeps the trigger linked at the
	     physics origin, emits smoke while TH_UPDATEPARTICLES is active, then
	     presents.
	[RU] Think: выполняет физику твёрдого тела, держит триггер привязанным к
	     физическому origin, испускает дым пока активен TH_UPDATEPARTICLES,
	     затем вызывает Present().
	====================
	*/
	virtual void			Think( void );
	/*
	====================
	[EN] Pickup: calls idItem::Pickup(); if successful, clears the trigger
	     contents so the item cannot be picked up again.
	     @param player [EN] player picking the item up. [RU] игрок, подбирающий предмет.
	     @return [EN] result of idItem::Pickup(). [RU] результат idItem::Pickup().
	[RU] Pickup: вызывает idItem::Pickup(); при успехе сбрасывает содержимое
	     триггера, чтобы предмет нельзя было подобрать повторно.
	====================
	*/
	virtual bool			Pickup( idPlayer *player );

	/*
	====================
	[EN] DropItems: spawns all items configured on an animated entity with
	     keys "def_drop<type>Item", "drop<type>ItemJoint", "...Offset",
	     "...Rotation" (also supports numbered suffixes), attaching each at
	     the joint transform; optionally changes the entity skin to
	     "skin_drop<type>" and appends spawned items to list.
	     @param ent [EN] animated entity that drops the items. [RU] анимированная сущность, «роняющая» предметы.
	     @param type [EN] type tag substituted into spawnarg names (e.g. "Weapon"). [RU] тег типа, подставляемый в имена spawnargs (например, "Weapon").
	     @param list [EN] optional list to append spawned item pointers to (may be NULL). [RU] необязательный список для добавления созданных предметов (может быть NULL).
	[RU] DropItems: создаёт все предметы, заданные в анимированной сущности
	     ключами "def_drop<type>Item", "drop<type>ItemJoint", "...Offset",
	     "...Rotation" (с поддержкой числовых суффиксов), размещая каждый по
	     трансформации сустава; при наличии "skin_drop<type>" меняет скин
	     сущности и добавляет созданные предметы в list.
	====================
	*/
	static void				DropItems( idAnimatedEntity *ent, const char *type, idList<idEntity *> *list );
	/*
	====================
	[EN] DropItem: spawns an entity of classname with "dropped"=1 and
	     "nodrop"=1, places it at origin/axis, sets linear velocity, optionally
	     activates it after activateDelay ms (also sets triggerFirst), and
	     always schedules removal after removeDelay ms (default 5 minutes).
	     @param classname [EN] entity class / entityDef name to spawn. [RU] имя класса/entityDef для создания.
	     @param origin [EN] initial world position (game units). [RU] начальная мировая позиция (игровые юниты).
	     @param axis [EN] initial orientation matrix. [RU] начальная матрица ориентации.
	     @param velocity [EN] initial linear velocity (units/second). [RU] начальная линейная скорость (юниты/сек).
	     @param activateDelay [EN] milliseconds before EV_Activate (0 = never). [RU] задержка в мс до EV_Activate (0 = никогда).
	     @param removeDelay [EN] milliseconds before removal (0 = 300000 ms / 5 min). [RU] задержка в мс до удаления (0 = 300000 мс / 5 мин).
	     @return [EN] spawned entity pointer, or NULL on failure. [RU] указатель на созданную сущность или NULL при ошибке.
	[RU] DropItem: создаёт сущность classname с "dropped"=1 и "nodrop"=1,
	     ставит в origin/axis, задаёт линейную скорость, при необходимости
	     активирует через activateDelay мс (и ставит triggerFirst), и всегда
	     планирует удаление через removeDelay мс (по умолчанию 5 минут).
	====================
	*/
	static idEntity	*		DropItem( const char *classname, const idVec3 &origin, const idMat3 &axis, const idVec3 &velocity, int activateDelay, int removeDelay );

	/*
	====================
	[EN] WriteToSnapshot: writes the rigid-body physics snapshot state.
	     @param msg [EN] snapshot message being written. [RU] сообщение снапшота для записи.
	[RU] WriteToSnapshot: записывает состояние физики твёрдого тела в снапшот.
	====================
	*/
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/*
	====================
	[EN] ReadFromSnapshot: reads physics state and updates visuals if changed.
	     @param msg [EN] snapshot message being read. [RU] сообщение снапшота для чтения.
	[RU] ReadFromSnapshot: читает состояние физики и обновляет визуал при изменении.
	====================
	*/
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );

private:
	// [EN] physicsObj: rigid-body physics of the dropped item (bounce, friction, gravity, collision).
	// [RU] physicsObj: физика твёрдого тела выброшенного предмета (отскок, трение, гравитация, столкновения).
	idPhysics_RigidBody		physicsObj;
	// [EN] trigger: separate clip model with CONTENTS_TRIGGER around the item that detects player touches; owned/deleted by this class.
	// [RU] trigger: отдельная клип-модель с CONTENTS_TRIGGER вокруг предмета, ловящая касание игрока; принадлежит классу и удаляется им.
	idClipModel *			trigger;
	// [EN] smoke: optional particle declaration from spawnarg "smoke_trail", emitted at the item origin while thinking.
	// [RU] smoke: необязательная декларация частиц из spawnarg "smoke_trail", испускаемая в origin предмета во время Think().
	const idDeclParticle *	smoke;
	// [EN] smokeTime: gameLocal.time (milliseconds) when the smoke trail started; base time for particle emission.
	// [RU] smokeTime: gameLocal.time (мс) запуска дымового следа; база для испускания частиц.
	int						smokeTime;

	/*
	====================
	[EN] Gib: emits a one-shot "smoke_gib" particle puff at the item and
	     schedules immediate removal. Stock code ignores dir and
	     damageDefName (original quirk).
	     @param dir [EN] gib direction (unused in stock code). [RU] направление разрывания (в стоковом коде не используется).
	     @param damageDefName [EN] damage definition name (unused in stock code). [RU] имя определения урона (в стоковом коде не используется).
	[RU] Gib: испускает разовый puff частиц "smoke_gib" в точке предмета и
	     планирует немедленное удаление. В стоковом коде dir и damageDefName
	     не используются (особенность оригинала).
	====================
	*/
	void					Gib( const idVec3 &dir, const char *damageDefName );

	/*
	====================
	[EN] Event_DropToFloor: empty override; the rigid body itself drops to the
	     floor via physics.
	[RU] Event_DropToFloor: пустое переопределение; твёрдое тело само падает на
	     пол через физику.
	====================
	*/
	void					Event_DropToFloor( void );
	/*
	====================
	[EN] Event_Gib: EV_Gib handler; calls Gib(vec3(0,0,1), damageDefName).
	     @param damageDefName [EN] damage definition that caused the gib. [RU] определение урона, вызвавшее разрывание.
	[RU] Event_Gib: обработчик EV_Gib; вызывает Gib(vec3(0,0,1), damageDefName).
	====================
	*/
	void					Event_Gib( const char *damageDefName );
};

/*
===============================================================================
[EN] idMoveablePDAItem: idMoveableItem that gives the player a PDA
	 ("pda_name") when picked up, so PDAs can be dropped and re-picked.
[RU] idMoveablePDAItem: idMoveableItem, выдающий игроку КПК ("pda_name") при
	 подборе, чтобы КПК можно было выбросить и подобрать снова.
===============================================================================
*/
class idMoveablePDAItem : public idMoveableItem {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idMoveablePDAItem in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idMoveablePDAItem в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idMoveablePDAItem );

	/*
	====================
	[EN] GiveToPlayer: if player is valid, calls GivePDA("pda_name",
	     &spawnArgs); always returns true.
	     @param player [EN] player receiving the PDA (may be NULL). [RU] игрок, получающий КПК (может быть NULL).
	     @return [EN] always true in stock code. [RU] в стоковом коде всегда true.
	[RU] GiveToPlayer: если игрок есть, вызывает GivePDA("pda_name",
	     &spawnArgs); всегда возвращает true.
	====================
	*/
	virtual bool			GiveToPlayer( idPlayer *player );
};

/*
===============================================================================
[EN] idItemRemover / idObjectiveComplete (original banner "Item removers."):
	 map logic helpers placed in a level. idItemRemover removes a named
	 inventory item from the activating player; idObjectiveComplete does the
	 same and completes the matching HUD objective when enabled.
[RU] idItemRemover / idObjectiveComplete (исходный баннер "Item removers."):
	 служебные сущности карты. idItemRemover удаляет указанный предмет
	 инвентаря у активировавшего игрока; idObjectiveComplete делает то же
	 самое и завершает соответствующую задачу HUD, когда включена.
===============================================================================
*/
/*
===============================================================================

  Item removers.

===============================================================================
*/

/*
===============================================================================
[EN] idItemRemover: when activated (EV_Activate), if the activator is a
	 player, removes the inventory item named by spawnarg "remove".
[RU] idItemRemover: при активации (EV_Activate), если активатор — игрок,
	 удаляет предмет инвентаря с именем из spawnarg "remove".
===============================================================================
*/
class idItemRemover : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idItemRemover in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idItemRemover в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idItemRemover );

	/*
	====================
	[EN] Spawn: empty override in stock code; this entity has no spawn setup.
	[RU] Spawn: пустое переопределение в стоковом коде; настройки при спавне нет.
	====================
	*/
	void					Spawn();
	/*
	====================
	[EN] RemoveItem: calls player->RemoveInventoryItem() with the spawnarg
	     "remove".
	     @param player [EN] player whose inventory item is removed. [RU] игрок, у которого удаляется предмет инвентаря.
	[RU] RemoveItem: вызывает player->RemoveInventoryItem() с именем из
	     spawnarg "remove".
	====================
	*/
	void					RemoveItem( idPlayer *player );

private:
	/*
	====================
	[EN] Event_Trigger: EV_Activate handler; if activator is an idPlayer,
	     calls RemoveItem() on it.
	     @param activator [EN] entity that activated this remover. [RU] сущность, активировавшая удалитель.
	[RU] Event_Trigger: обработчик EV_Activate; если активатор — idPlayer,
	     вызывает для него RemoveItem().
	====================
	*/
	void					Event_Trigger( idEntity *activator );
};

/*
===============================================================================
[EN] idObjectiveComplete: idItemRemover that is disabled until the matching
	 idObjective enables it ("objEnabled") and then completes the HUD
	 objective ("objectivetitle"), hides it after the player moves away and
	 removes itself.
[RU] idObjectiveComplete: idItemRemover, выключенный до момента, когда
	 соответствующая idObjective включит его ("objEnabled"); затем завершает
	 задачу HUD ("objectivetitle"), прячет её после ухода игрока и удаляет себя.
===============================================================================
*/
class idObjectiveComplete : public idItemRemover {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idObjectiveComplete in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idObjectiveComplete в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idObjectiveComplete );

	/*
	====================
	[EN] idObjectiveComplete: constructor. Zeroes playerPos.
	[RU] idObjectiveComplete: конструктор. Обнуляет playerPos.
	====================
	*/
							idObjectiveComplete();

	/*
	====================
	[EN] Save: writes playerPos to a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает playerPos в сохранение.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads playerPos from a savegame.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает playerPos из сохранения.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: sets "objEnabled" to false and hides the entity until an
	     idObjective enables it.
	[RU] Spawn: ставит "objEnabled" в false и прячет сущность, пока её не
	     включит idObjective.
	====================
	*/
	void					Spawn();

private:
	// [EN] playerPos: world position (game units) of the player when the objective completed; used to hide the HUD entry after the player moves > 64 units.
	// [RU] playerPos: мировое положение игрока (игровые юниты) в момент выполнения задачи; по нему HUD-запись скрывается после ухода на > 64 юнита.
	idVec3					playerPos;

	/*
	====================
	[EN] Event_Trigger: EV_Activate handler. Returns unless "objEnabled" is
	     set; removes the inventory item, then, if "inv_objective" is set and
	     the local player has a HUD, marks the objective complete and
	     schedules EV_GetPlayerPos in 2000 ms.
	     @param activator [EN] activating entity (unused in stock code). [RU] активировавшая сущность (в стоковом коде не используется).
	[RU] Event_Trigger: обработчик EV_Activate. Выходит, если "objEnabled" не
	     задан; удаляет предмет инвентаря, затем при "inv_objective" и наличии
	     HUD у локального игрока завершает задачу и ставит EV_GetPlayerPos
	     через 2000 мс.
	====================
	*/
	void					Event_Trigger( idEntity *activator );
	/*
	====================
	[EN] Event_HideObjective: polls every 100 ms; once the player moved more
	     than 64 units from playerPos, sends HUD named event "closeObjective"
	     and removes this entity.
	     @param e [EN] entity argument passed by the event (stock code ignores it). [RU] аргумент события (в стоковом коде не используется).
	[RU] Event_HideObjective: опрашивает каждые 100 мс; когда игрок отошёл
	     больше чем на 64 юнита от playerPos, шлёт именованное событие HUD
	     "closeObjective" и удаляет эту сущность.
	====================
	*/
	void					Event_HideObjective( idEntity *e );
	/*
	====================
	[EN] Event_GetPlayerPos: records the local player's origin in playerPos and
	     schedules EV_HideObjective after 100 ms.
	[RU] Event_GetPlayerPos: запоминает origin локального игрока в playerPos и
	     планирует EV_HideObjective через 100 мс.
	====================
	*/
	void					Event_GetPlayerPos();
};

#endif /* !__GAME_ITEM_H__ */
