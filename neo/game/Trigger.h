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

// [EN] Include guard macro __GAME_TRIGGER_H__: prevents this header from being included more than once in one translation unit.
// [RU] Include guard macro __GAME_TRIGGER_H__: макрос защиты от повторного включения заголовка в одной единице трансляции.
#ifndef __GAME_TRIGGER_H__
#define __GAME_TRIGGER_H__

// [EN] EV_Enable: event definition (Trigger.cpp) that turns a trigger's collision clip and CONTENTS_TRIGGER back on; sent by scripts/other entities.
// [RU] EV_Enable: определение события (Trigger.cpp), снова включающего клип столкновений и CONTENTS_TRIGGER триггера; шлётся скриптами/другими сущностями.
extern const idEventDef EV_Enable;
// [EN] EV_Disable: event definition (Trigger.cpp) that clears trigger contents and disables its clip so it stops detecting touches/activations.
// [RU] EV_Disable: определение события (Trigger.cpp), очищающее содержимое триггера и отключающее клип, чтобы он перестал ловить касания/активации.
extern const idEventDef EV_Disable;

/*
===============================================================================
[EN] File overview (Trigger.h): trigger volume entities (idTrigger family).
	 Triggers are invisible entities with CONTENTS_TRIGGER (or
	 CONTENTS_FLASHLIGHT_TRIGGER) that react to a player/entity touching or
	 activating them: they fire their "target" entities (ActivateTargets) and
	 optionally call a script function ("call"). Subclasses add cooldown/random
	 wait, activation by entity name, periodic firing, counting activations,
	 damage on touch, view fade and continuous overlap testing.
	 Terms: trigger = clip volume that detects touches/activations; spawnargs =
	 per-entity key/value dictionary; target = entity named by the "target" /
	 "target2"... keys; script thread = idThread running a script function;
	 trace = collision trace (trace_t); HUD = in-game heads-up display.

[RU] Обзор файла (Trigger.h): сущности-триггеры (семейство idTrigger).
	 Триггер — невидимая сущность с CONTENTS_TRIGGER (или
	 CONTENTS_FLASHLIGHT_TRIGGER), реагирующая на касание/активацию игроком
	 или сущностью: активирует свои цели "target" (ActivateTargets) и при
	 желании вызывает функцию скрипта ("call"). Наследники добавляют задержку
	 и случайный разброс, активацию по имени сущности, периодический запуск,
	 подсчёт срабатываний, урон при касании, затемнение экрана и постоянную
	 проверку перекрытия.
	 Термины: триггер — клип-объём, ловящий касания/активации; spawnargs —
	 словарь ключ/значение сущности; цель (target) — сущность из ключей
	 "target"/"target2"...; поток скрипта — idThread, выполняющий функцию
	 скрипта; трассировка — результат столкновения (trace_t); HUD — экранный
	 интерфейс игры.
===============================================================================
*/
/*
===============================================================================

  Trigger base.

===============================================================================
*/

/*
===============================================================================
[EN] idTrigger: base trigger volume. Spawn() sets CONTENTS_TRIGGER and looks
	 up the optional script function named by spawnarg "call". Enable()/
	 Disable() toggle the trigger's collision clip; Event_Enable/Event_Disable
	 are the scriptable wrappers. CallScript() starts a new script thread for
	 scriptFunction; GetScriptFunction() exposes it to the debug renderer.
[RU] idTrigger: базовый триггерный объём. Spawn() ставит CONTENTS_TRIGGER и
	 ищет необязательную функцию скрипта из spawnarg "call". Enable()/Disable()
	 включают/выключают клип столкновений; Event_Enable/Event_Disable —
	 скриптовые обёртки. CallScript() запускает новый поток скрипта для
	 scriptFunction; GetScriptFunction() отдаёт её отладчику.
===============================================================================
*/
class idTrigger : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTrigger in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTrigger в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTrigger );

	/*
	====================
	[EN] DrawDebugInfo: static debug renderer (used with g_showTargets) that
	     draws orange boxes, names and script-function labels for triggers
	     near the player's view, plus yellow arrows to their targets.
	[RU] DrawDebugInfo: статический отладчик (при g_showTargets) рисует
	     оранжевые рамки, имена и метки функций скрипта для триггеров рядом с
	     видом игрока, а также жёлтые стрелки к их целям.
	====================
	*/
	static void			DrawDebugInfo( void );

	/*
	====================
	[EN] idTrigger: constructor. Sets scriptFunction = NULL.
	[RU] idTrigger: конструктор. Ставит scriptFunction = NULL.
	====================
	*/
						idTrigger();
	/*
	====================
	[EN] Spawn: gives physics CONTENTS_TRIGGER and resolves the "call"
	     spawnarg through the script program; warns if the function is unknown.
	[RU] Spawn: задаёт физике CONTENTS_TRIGGER и ищет spawnarg "call" в
	     программе скриптов; предупреждает, если функция неизвестна.
	====================
	*/
	void				Spawn( void );

	/*
	====================
	[EN] GetScriptFunction: returns the resolved script callback (used by
	     debug drawing and inspector).
	     @return [EN] pointer to the script function, or NULL if none. [RU] указатель на функцию скрипта или NULL.
	[RU] GetScriptFunction: возвращает найденную функцию скрипта (для отладки
	     и инспектора).
	====================
	*/
	const function_t *	GetScriptFunction( void ) const;

	/*
	====================
	[EN] Save: writes the script function name (or empty string) so Restore()
	     can look it up again.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает имя функции скрипта (или пустую строку), чтобы
	     Restore() нашёл её заново.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads the script function name and resolves it through the
	     script program (warns if missing).
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает имя функции скрипта и ищет её в программе скриптов
	     (предупреждает, если не найдена).
	====================
	*/
	void				Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Enable: sets CONTENTS_TRIGGER on physics and enables its collision
	     clip so the trigger can be touched/activated again.
	[RU] Enable: ставит CONTENTS_TRIGGER физике и включает клип столкновений,
	     чтобы триггер снова ловил касания/активации.
	====================
	*/
	virtual void		Enable( void );
	/*
	====================
	[EN] Disable: clears physics contents to 0 and disables the collision
	     clip so the trigger is inert while still linked.
	[RU] Disable: очищает содержимое физики в 0 и отключает клип
	     столкновений, делая триггер неактивным.
	====================
	*/
	virtual void		Disable( void );

protected:
	/*
	====================
	[EN] CallScript: if scriptFunction is set, creates a new idThread for it
	     and starts it with DelayedStart(0) (runs on the next thread slice).
	[RU] CallScript: если scriptFunction задана, создаёт новый idThread и
	     запускает его через DelayedStart(0) (выполнится в ближайшем слоте потоков).
	====================
	*/
	void				CallScript( void ) const;

	/*
	====================
	[EN] Event_Enable: EV_Enable handler; simply calls Enable().
	[RU] Event_Enable: обработчик EV_Enable; просто вызывает Enable().
	====================
	*/
	void				Event_Enable( void );
	/*
	====================
	[EN] Event_Disable: EV_Disable handler; simply calls Disable().
	[RU] Event_Disable: обработчик EV_Disable; просто вызывает Disable().
	====================
	*/
	void				Event_Disable( void );

	// [EN] scriptFunction: script function resolved from spawnarg "call" (run by CallScript() when the trigger fires); NULL if none.
	// [RU] scriptFunction: функция скрипта из spawnarg "call" (запускается CallScript() при срабатывании триггера); NULL, если не задана.
	const function_t *	scriptFunction;
};


/*
===============================================================================

  Trigger which can be activated multiple times.

===============================================================================
*/

/*
===============================================================================
[EN] idTrigger_Multi: general-purpose trigger that can fire repeatedly. It
	 can be activated by EV_Activate or by a touch; filters touchers
	 (players vs others via "anyTouch"/"noTouch"/"noClient"), requires items
	 ("requires"/"removeItem"), optionally checks facing ("facing",
	 "angleLimit"), supports first-touch arming ("triggerFirst"), cooldown
	 wait/random (seconds) and delayed activation ("delay"/"random_delay").
[RU] idTrigger_Multi: универсальный триггер с возможностью повторного
	 срабатывания. Активируется EV_Activate или касанием; фильтрует
	 коснувшихся (игрок/другие через "anyTouch"/"noTouch"/"noClient"), требует
	 предметы ("requires"/"removeItem"), может проверять направление взгляда
	 ("facing", "angleLimit"), поддерживает «первое касание» ("triggerFirst"),
	 паузу/разброс в секундах и отложенную активацию ("delay"/"random_delay").
===============================================================================
*/
class idTrigger_Multi : public idTrigger {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTrigger_Multi in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTrigger_Multi в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTrigger_Multi );

	/*
	====================
	[EN] idTrigger_Multi: constructor. Zeroes timings, requires/removeItem and
	     all touch/trigger flags.
	[RU] idTrigger_Multi: конструктор. Обнуляет тайминги, requires/removeItem
	     и все флаги касаний/срабатывания.
	====================
	*/
						idTrigger_Multi( void );

	/*
	====================
	[EN] Spawn: reads wait/random/delay/random_delay (seconds), requires,
	     removeItem, triggerFirst, triggerWithSelf and touch filters; clamps
	     random values (warning if random >= wait) and sets CONTENTS_TRIGGER
	     or CONTENTS_FLASHLIGHT_TRIGGER ("flashlight_trigger").
	[RU] Spawn: читает wait/random/delay/random_delay (секунды), requires,
	     removeItem, triggerFirst, triggerWithSelf и фильтры касаний; правит
	     random (предупреждение при random >= wait) и ставит CONTENTS_TRIGGER
	     или CONTENTS_FLASHLIGHT_TRIGGER ("flashlight_trigger").
	====================
	*/
	void				Spawn( void );

	/*
	====================
	[EN] Save: writes all multi-trigger state (timings, requires, removeItem,
	     touch flags, nextTriggerTime) to a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает всё состояние idTrigger_Multi (тайминги, requires,
	     removeItem, флаги касаний, nextTriggerTime) в сохранение.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads the state written by Save().
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает состояние, записанное Save().
	====================
	*/
	void				Restore( idRestoreGame *savefile );

private:
	// [EN] wait: cooldown in seconds after firing before the trigger may fire again (negative means remove after firing).
	// [RU] wait: пауза в секундах после срабатывания до следующего (отрицательное значение — удалить после срабатывания).
	float				wait;
	// [EN] random: extra random cooldown span in seconds (0..random is added to wait before next shot).
	// [RU] random: дополнительный случайный разброс паузы в секундах (к wait добавляется 0..random).
	float				random;
	// [EN] delay: delay in seconds between activation and firing targets (0 = immediate).
	// [RU] delay: задержка в секундах между активацией и запуском целей (0 = сразу).
	float				delay;
	// [EN] random_delay: extra random delay span in seconds added to delay on each activation.
	// [RU] random_delay: дополнительный случайный разброс задержки в секундах, добавляемый к delay при каждой активации.
	float				random_delay;
	// [EN] nextTriggerTime: gameLocal.time (milliseconds) before which the trigger cannot fire again.
	// [RU] nextTriggerTime: gameLocal.time (мс), до которого триггер не может сработать снова.
	int					nextTriggerTime;
	// [EN] requires: name/list of inventory items required by gameLocal.RequirementMet() before the trigger fires.
	// [RU] requires: имя/список предметов инвентаря, требуемых gameLocal.RequirementMet() до срабатывания.
	idStr				requires;
	// [EN] removeItem: count/flag passed to RequirementMet() indicating whether required items are removed on use (0 = keep).
	// [RU] removeItem: количество/флаг для RequirementMet(): удалять ли требуемые предметы при использовании (0 = не удалять).
	int					removeItem;
	// [EN] touchClient: whether touching players may trigger the trigger (set by touch filters).
	// [RU] touchClient: может ли касание игрока запустить триггер (по фильтрам касаний).
	bool				touchClient;
	// [EN] touchOther: whether non-player entities may trigger the trigger by touch.
	// [RU] touchOther: могут ли не-игровые сущности запускать триггер касанием.
	bool				touchOther;
	// [EN] triggerFirst: when true the first activation only clears this flag (arms the trigger) instead of firing.
	// [RU] triggerFirst: при true первая активация только сбрасывает флаг (взводит триггер), не запуская цели.
	bool				triggerFirst;
	// [EN] triggerWithSelf: when true ActivateTargets() receives `this` as activator instead of the touching/activating entity.
	// [RU] triggerWithSelf: при true ActivateTargets() получает `this` как активатора вместо коснувшейся/активировавшей сущности.
	bool				triggerWithSelf;

	/*
	====================
	[EN] CheckFacing: if spawnarg "facing" is set and the activator is a
	     player, compares the player's view forward vector with the trigger's
	     local X axis; returns false if the angle exceeds "angleLimit"
	     degrees (default 30).
	     @param activator [EN] entity that activated/touched the trigger. [RU] сущность, активировавшая/коснувшаяся триггера.
	     @return [EN] true if facing constraint passes or is not enabled. [RU] true, если проверка направления пройдена или отключена.
	[RU] CheckFacing: если задан spawnarg "facing" и активатор — игрок,
	     сравнивает направление взгляда игрока с локальной осью X триггера;
	     false, если угол больше "angleLimit" градусов (по умолчанию 30).
	====================
	*/
	bool				CheckFacing( idEntity *activator );
	/*
	====================
	[EN] TriggerAction: fires ActivateTargets(triggerWithSelf ? this :
	     activator), calls CallScript(), then either sets nextTriggerTime
	     from wait+random (wait >= 0) or schedules EV_Remove (wait < 0).
	     @param activator [EN] entity passed on as activator to targets/script. [RU] сущность, передаваемая активатором целям/скрипту.
	[RU] TriggerAction: вызывает ActivateTargets(triggerWithSelf ? this :
	     activator), затем CallScript(), после чего ставит nextTriggerTime по
	     wait+random (wait >= 0) либо планирует EV_Remove (wait < 0).
	====================
	*/
	void				TriggerAction( idEntity *activator );
	/*
	====================
	[EN] Event_TriggerAction: delayed event wrapper that calls
	     TriggerAction(activator).
	     @param activator [EN] stored activator delivered through the delayed event. [RU] сохранённый активатор, переданный отложенным событием.
	[RU] Event_TriggerAction: обёртка отложенного события, вызывающая
	     TriggerAction(activator).
	====================
	*/
	void				Event_TriggerAction( idEntity *activator );
	/*
	====================
	[EN] Event_Trigger: EV_Activate handler. Checks cooldown, requires items,
	     facing and triggerFirst; reserves nextTriggerTime = time + 1 (and
	     delay window), then fires immediately or posts EV_TriggerAction after
	     delay seconds.
	     @param activator [EN] entity that activated the trigger. [RU] сущность, активировавшая триггер.
	[RU] Event_Trigger: обработчик EV_Activate. Проверяет паузу, требуемые
	     предметы, направление и triggerFirst; резервирует nextTriggerTime =
	     time + 1 (плюс окно задержки), затем запускает сразу или ставит
	     EV_TriggerAction через delay секунд.
	====================
	*/
	void				Event_Trigger( idEntity *activator );
	/*
	====================
	[EN] Event_Touch: EV_Touch handler. Ignores while triggerFirst is armed;
	     applies touchClient/touchOther filters (spectators ignored), cooldown,
	     requires, facing and optional "toggleTriggerFirst"; then fires now or
	     after delay.
	     @param other [EN] entity touching the trigger volume. [RU] сущность, коснувшаяся объёма триггера.
	     @param trace [EN] collision trace of the touch (unused). [RU] трассировка касания (не используется).
	[RU] Event_Touch: обработчик EV_Touch. Игнорирует при взведённом
	     triggerFirst; применяет фильтры touchClient/touchOther (наблюдатели
	     игнорируются), паузу, requires, facing и опциональный
	     "toggleTriggerFirst"; затем запускает сразу или через delay.
	====================
	*/
	void				Event_Touch( idEntity *other, trace_t *trace );
};


/*
===============================================================================

  Trigger which can only be activated by an entity with a specific name.

===============================================================================
*/

/*
===============================================================================
[EN] idTrigger_EntityName: trigger that only reacts when the activator's
	 map name equals spawnarg "entityname" (touches and activations from
	 other entities are ignored). Supports wait/random cooldown, delay/
	 random_delay, triggerFirst and optional "noTouch" (does not enable
	 CONTENTS_TRIGGER).
[RU] idTrigger_EntityName: триггер, срабатывающий только если имя активатора
	 на карте совпадает со spawnarg "entityname" (касания и активации других
	 сущностей игнорируются). Поддерживает паузу wait/random, задержку
	 delay/random_delay, triggerFirst и опциональный "noTouch" (не включает
	 CONTENTS_TRIGGER).
===============================================================================
*/
class idTrigger_EntityName : public idTrigger {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTrigger_EntityName in the runtime class
	     system.
	[RU] CLASS_PROTOTYPE: регистрирует idTrigger_EntityName в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTrigger_EntityName );

	/*
	====================
	[EN] idTrigger_EntityName: constructor. Zeroes timings and triggerFirst.
	[RU] idTrigger_EntityName: конструктор. Обнуляет тайминги и triggerFirst.
	====================
	*/
						idTrigger_EntityName( void );

	/*
	====================
	[EN] Save: writes timings, triggerFirst and entityName to a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает тайминги, triggerFirst и entityName в сохранение.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads the saved timings, triggerFirst and entityName.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает сохранённые тайминги, triggerFirst и entityName.
	====================
	*/
	void				Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: reads wait/random/delay/random_delay, triggerFirst and
	     required "entityname" (error if absent), and sets CONTENTS_TRIGGER
	     unless "noTouch" is true.
	[RU] Spawn: читает wait/random/delay/random_delay, triggerFirst и
	     обязательный "entityname" (ошибка, если нет), ставит CONTENTS_TRIGGER
	     если не "noTouch".
	====================
	*/
	void				Spawn( void );

private:
	// [EN] wait: cooldown in seconds after firing before the next activation is allowed (negative removes the trigger after firing).
	// [RU] wait: пауза в секундах после срабатывания до следующей активации (отрицательное — удалить триггер после срабатывания).
	float				wait;
	// [EN] random: random cooldown span in seconds added to wait.
	// [RU] random: случайный разброс паузы в секундах, добавляемый к wait.
	float				random;
	// [EN] delay: delay in seconds before firing targets after activation.
	// [RU] delay: задержка в секундах до запуска целей после активации.
	float				delay;
	// [EN] random_delay: random extra delay in seconds added to delay.
	// [RU] random_delay: дополнительная случайная задержка в секундах, добавляемая к delay.
	float				random_delay;
	// [EN] nextTriggerTime: gameLocal.time (milliseconds) before which activation is ignored.
	// [RU] nextTriggerTime: gameLocal.time (мс), до которого активация игнорируется.
	int					nextTriggerTime;
	// [EN] triggerFirst: when true the first valid activation only arms the trigger (clears the flag).
	// [RU] triggerFirst: при true первая корректная активация только взводит триггер (сбрасывает флаг).
	bool				triggerFirst;
	// [EN] entityName: map name ("entityname" spawnarg) that the activator must have for the trigger to react.
	// [RU] entityName: имя на карте (spawnarg "entityname"), которое должен иметь активатор для срабатывания.
	idStr				entityName;

	/*
	====================
	[EN] TriggerAction: fires ActivateTargets(activator) and CallScript(),
	     then sets cooldown or schedules removal when wait < 0.
	     @param activator [EN] matching entity passed to targets/script. [RU] подходящая сущность, передаваемая целям/скрипту.
	[RU] TriggerAction: вызывает ActivateTargets(activator) и CallScript(), затем
	     ставит паузу либо планирует удаление при wait < 0.
	====================
	*/
	void				TriggerAction( idEntity *activator );
	/*
	====================
	[EN] Event_TriggerAction: delayed wrapper calling TriggerAction(activator).
	     @param activator [EN] stored activator from the delayed event. [RU] сохранённый активатор из отложенного события.
	[RU] Event_TriggerAction: обёртка отложенного события, вызывающая
	     TriggerAction(activator).
	====================
	*/
	void				Event_TriggerAction( idEntity *activator );
	/*
	====================
	[EN] Event_Trigger: EV_Activate handler; enforces cooldown, matching
	     entityName and triggerFirst, then fires immediately or after delay.
	     @param activator [EN] entity that activated the trigger (must match entityName). [RU] сущность, активировавшая триггер (должна совпадать с entityName).
	[RU] Event_Trigger: обработчик EV_Activate; проверяет паузу, совпадение
	     entityName и triggerFirst, затем запускает сразу или через delay.
	====================
	*/
	void				Event_Trigger( idEntity *activator );
	/*
	====================
	[EN] Event_Touch: EV_Touch handler; forwards to Event_Trigger(other)
	     only when other's name matches entityName.
	     @param other [EN] touching entity. [RU] коснувшаяся сущность.
	     @param trace [EN] collision trace of the touch (unused). [RU] трассировка касания (не используется).
	[RU] Event_Touch: обработчик EV_Touch; передаёт в Event_Trigger(other)
	     только если имя other совпадает с entityName.
	====================
	*/
	void				Event_Touch( idEntity *other, trace_t *trace );
};

/*
===============================================================================

  Trigger which repeatedly fires targets.

===============================================================================
*/

/*
===============================================================================
[EN] idTrigger_Timer: periodically activates its targets. While `on` it
	 posts EV_Timer every wait + random seconds (delay for the first shot).
	 Enable()/Disable() and Event_Use() toggle it; onName/offName restrict
	 which entity names may toggle it via use.
[RU] idTrigger_Timer: периодически активирует свои цели. Пока `on`, ставит
	 EV_Timer каждые wait + random секунд (delay для первого запуска).
	 Enable()/Disable() и Event_Use() переключают его; onName/offName
	 ограничивают, какие имена сущностей могут переключать его через use.
===============================================================================
*/
class idTrigger_Timer : public idTrigger {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTrigger_Timer in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTrigger_Timer в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTrigger_Timer );

	/*
	====================
	[EN] idTrigger_Timer: constructor. Zeroes timings, sets on = false and
	     clears onName/offName.
	[RU] idTrigger_Timer: конструктор. Обнуляет тайминги, ставит on = false и
	     очищает onName/offName.
	====================
	*/
						idTrigger_Timer( void );

	/*
	====================
	[EN] Save: writes random, wait, on, delay, onName and offName.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает random, wait, on, delay, onName и offName.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads random, wait, on, delay, onName and offName.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает random, wait, on, delay, onName и offName.
	====================
	*/
	void				Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: reads random/wait (default 1 s), "start_on" (default false),
	     delay and onName/offName; clamps random < wait and if on posts the
	     first EV_Timer after delay seconds.
	[RU] Spawn: читает random/wait (по умолчанию 1 с), "start_on" (false),
	     delay и onName/offName; ограничивает random < wait и при on ставит
	     первый EV_Timer через delay секунд.
	====================
	*/
	void				Spawn( void );

	/*
	====================
	[EN] Enable: if the timer is off, turns it on and posts EV_Timer after
	     delay seconds.
	[RU] Enable: если таймер выключен, включает его и ставит EV_Timer через
	     delay секунд.
	====================
	*/
	virtual void		Enable( void );
	/*
	====================
	[EN] Disable: if the timer is on, turns it off and cancels pending
	     EV_Timer events.
	[RU] Disable: если таймер включён, выключает его и отменяет ожидающие
	     события EV_Timer.
	====================
	*/
	virtual void		Disable( void );

private:
	// [EN] random: random span in seconds added to wait for each timer shot (0..random).
	// [RU] random: случайный разброс в секундах, добавляемый к wait для каждого запуска (0..random).
	float				random;
	// [EN] wait: base interval in seconds between target activations (negative stops rescheduling).
	// [RU] wait: базовый интервал в секундах между активациями целей (отрицательный — не перепланировать).
	float				wait;
	// [EN] on: whether the timer is currently running and posting EV_Timer events.
	// [RU] on: работает ли таймер сейчас и ставит ли события EV_Timer.
	bool				on;
	// [EN] delay: initial delay in seconds before the first EV_Timer when enabled/started.
	// [RU] delay: начальная задержка в секундах до первого EV_Timer при включении/старте.
	float				delay;
	// [EN] onName: if non-empty, only an activator with this entity name may turn the timer on via Event_Use.
	// [RU] onName: если непусто, только активатор с этим именем сущности может включить таймер через Event_Use.
	idStr				onName;
	// [EN] offName: if non-empty, only an activator with this entity name may turn the timer off via Event_Use.
	// [RU] offName: если непусто, только активатор с этим именем может выключить таймер через Event_Use.
	idStr				offName;

	/*
	====================
	[EN] Event_Timer: fires ActivateTargets(this) and, if wait >= 0,
	     reschedules itself after wait + random * CRandomFloat() seconds.
	[RU] Event_Timer: вызывает ActivateTargets(this) и, если wait >= 0, заново
	     планирует себя через wait + random * CRandomFloat() секунд.
	====================
	*/
	void				Event_Timer( void );
	/*
	====================
	[EN] Event_Use: toggles the timer on/off; when turning off checks
	     offName, when turning on checks onName (non-matching activator name
	     is ignored).
	     @param activator [EN] entity that used/toggled the timer. [RU] сущность, использовавшая/переключившая таймер.
	[RU] Event_Use: переключает таймер; при выключении проверяет offName, при
	     включении onName (несовпадающее имя активатора игнорируется).
	====================
	*/
	void				Event_Use( idEntity *activator );
};


/*
===============================================================================

  Trigger which fires targets after being activated a specific number of times.

===============================================================================
*/

/*
===============================================================================
[EN] idTrigger_Count: counts activations and fires its targets after "count"
	 of them (goal = -1 then makes it remove itself after firing). Spawnarg
	 "repeat" resets count instead of exhausting the trigger; "delay" delays
	 the firing.
[RU] idTrigger_Count: считает активации и запускает цели после "count"
	 срабатываний (goal = -1 затем заставляет удалить себя после запуска).
	 Spawnarg "repeat" сбрасывает счётчик вместо исчерпания; "delay" задерживает
	 запуск.
===============================================================================
*/
class idTrigger_Count : public idTrigger {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTrigger_Count in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTrigger_Count в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTrigger_Count );

	/*
	====================
	[EN] idTrigger_Count: constructor. Zeroes goal, count and delay.
	[RU] idTrigger_Count: конструктор. Обнуляет goal, count и delay.
	====================
	*/
						idTrigger_Count( void );

	/*
	====================
	[EN] Save: writes goal, count and delay to a savegame.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает goal, count и delay в сохранение.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads goal, count and delay from a savegame.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает goal, count и delay из сохранения.
	====================
	*/
	void				Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: reads "count" (default 1) into goal, "delay" (default 0) and
	     resets count to 0.
	[RU] Spawn: читает "count" (по умолчанию 1) в goal, "delay" (0) и
	     сбрасывает count в 0.
	====================
	*/
	void				Spawn( void );

private:
	// [EN] goal: number of activations needed to fire targets; -1 means the trigger is exhausted/removed.
	// [RU] goal: число активаций до запуска целей; -1 означает исчерпание/удаление триггера.
	int					goal;
	// [EN] count: activations accumulated since the last firing/reset.
	// [RU] count: накопленное число активаций с последнего запуска/сброса.
	int					count;
	// [EN] delay: delay in seconds before EV_TriggerAction fires when count reaches goal.
	// [RU] delay: задержка в секундах до EV_TriggerAction при достижении count == goal.
	float				delay;

	/*
	====================
	[EN] Event_Trigger: EV_Activate handler; ignores exhausted triggers
	     (goal < 0), increments count and when count >= goal either resets
	     count ("repeat") or sets goal = -1, then posts EV_TriggerAction after
	     delay.
	     @param activator [EN] entity whose activation is counted. [RU] сущность, чья активация считается.
	[RU] Event_Trigger: обработчик EV_Activate; игнорирует исчерпанный триггер
	     (goal < 0), увеличивает count и при count >= goal либо сбрасывает
	     count ("repeat"), либо ставит goal = -1, затем ставит EV_TriggerAction
	     через delay.
	====================
	*/
	void				Event_Trigger( idEntity *activator );
	/*
	====================
	[EN] Event_TriggerAction: calls ActivateTargets(activator) and
	     CallScript(); if the trigger is exhausted (goal == -1), schedules its
	     removal.
	     @param activator [EN] activator of the counted activation. [RU] активатор засчитанного срабатывания.
	[RU] Event_TriggerAction: вызывает ActivateTargets(activator) и
	     CallScript(); если триггер исчерпан (goal == -1), планирует удаление.
	====================
	*/
	void				Event_TriggerAction( idEntity *activator );
};


/*
===============================================================================

  Trigger which hurts touching entities.

===============================================================================
*/

/*
===============================================================================
[EN] idTrigger_Hurt: trigger volume that damages entities touching it. It is
	 toggled by EV_Activate (on/off) and rate-limited by "delay" seconds;
	 Spawn reads "on" (default true), "delay" (default 1.0 s) and the damage
	 definition "def_damage" (default "damage_painTrigger").
[RU] idTrigger_Hurt: триггерный объём, наносящий урон касающимся сущностям.
	 Переключается EV_Activate (вкл/выкл) и ограничен "delay" секундами;
	 Spawn читает "on" (по умолчанию true), "delay" (1.0 с) и определение
	 урона "def_damage" (по умолчанию "damage_painTrigger").
===============================================================================
*/
class idTrigger_Hurt : public idTrigger {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTrigger_Hurt in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTrigger_Hurt в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTrigger_Hurt );

	/*
	====================
	[EN] idTrigger_Hurt: constructor. Sets on = false, delay = 0, nextTime = 0.
	[RU] idTrigger_Hurt: конструктор. Ставит on = false, delay = 0, nextTime = 0.
	====================
	*/
						idTrigger_Hurt( void );

	/*
	====================
	[EN] Save: writes on, delay and nextTime.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает on, delay и nextTime.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads on, delay and nextTime.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает on, delay и nextTime.
	====================
	*/
	void				Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: reads "on" (default 1) and "delay" (default 1.0 s), sets
	     nextTime to current time and calls Enable() to set trigger contents.
	[RU] Spawn: читает "on" (по умолчанию 1) и "delay" (1.0 с), ставит
	     nextTime в текущее время и вызывает Enable() для установки содержимого.
	====================
	*/
	void				Spawn( void );

private:
	// [EN] on: whether the trigger currently damages touching entities (toggled by EV_Activate/Event_Toggle).
	// [RU] on: наносит ли триггер сейчас урон касающимся сущностям (переключается EV_Activate/Event_Toggle).
	bool				on;
	// [EN] delay: minimum time in seconds between two damage applications (spawnarg default 1.0).
	// [RU] delay: минимальный интервал в секундах между двумя нанесениями урона (spawnarg по умолчанию 1.0).
	float				delay;
	// [EN] nextTime: gameLocal.time (milliseconds) when the next damage may be applied.
	// [RU] nextTime: gameLocal.time (мс), когда можно нанести следующий урон.
	int					nextTime;

	/*
	====================
	[EN] Event_Touch: EV_Touch handler; if on, other exists and cooldown
	     expired, applies "def_damage" (default "damage_painTrigger") to
	     other, fires targets and CallScript(), then sets nextTime from delay.
	     @param other [EN] entity touching the trigger (receives damage). [RU] сущность, коснувшаяся триггера (получает урон).
	     @param trace [EN] collision trace of the touch (unused). [RU] трассировка касания (не используется).
	[RU] Event_Touch: обработчик EV_Touch; если on, other есть и пауза прошла,
	     наносит other "def_damage" (по умолчанию "damage_painTrigger"),
	     активирует цели и CallScript(), затем ставит nextTime по delay.
	====================
	*/
	void				Event_Touch( idEntity *other, trace_t *trace );
	/*
	====================
	[EN] Event_Toggle: EV_Activate handler; flips `on`.
	     @param activator [EN] entity that toggled the trigger (unused). [RU] сущность, переключившая триггер (не используется).
	[RU] Event_Toggle: обработчик EV_Activate; переключает `on`.
	====================
	*/
	void				Event_Toggle( idEntity *activator );
};


/*
===============================================================================

  Trigger which fades the player view.

===============================================================================
*/

/*
===============================================================================
[EN] idTrigger_Fade: trigger that fades the local player's view (screen
	 fade) using spawnargs "fadeColor" (RGBA, default 0 0 0 1) and "fadeTime"
	 (seconds, default 0.5), then activates its targets after the fade.
[RU] idTrigger_Fade: триггер, затемняющий экран локального игрока по
	 spawnargs "fadeColor" (RGBA, по умолчанию 0 0 0 1) и "fadeTime"
	 (секунды, по умолчанию 0.5), затем активирующий цели после затемнения.
===============================================================================
*/
class idTrigger_Fade : public idTrigger {
public:

	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTrigger_Fade in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTrigger_Fade в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTrigger_Fade );

private:
	/*
	====================
	[EN] Event_Trigger: EV_Activate handler; if a local player exists, starts
	     playerView.Fade(fadeColor, fadeTime ms) and posts EV_ActivateTargets
	     after that fade time.
	     @param activator [EN] entity passed to the targets after the fade. [RU] сущность, передаваемая целям после затемнения.
	[RU] Event_Trigger: обработчик EV_Activate; если есть локальный игрок,
	     запускает playerView.Fade(fadeColor, fadeTime мс) и ставит
	     EV_ActivateTargets через это время.
	====================
	*/
	void				Event_Trigger( idEntity *activator );
};


/*
===============================================================================

  Trigger which continuously tests whether other entities are touching it.

===============================================================================
*/

/*
===============================================================================
[EN] idTrigger_Touch: trigger that continuously tests which trace-model clip
	 models overlap its own volume (TouchEntities(), called from Think() while
	 TH_THINK is active). For every overlapping entity it activates targets and
	 starts scriptFunction on that entity. Spawnarg "start_on" enables thinking
	 at spawn; EV_Activate, Enable() and Disable() toggle it.
[RU] idTrigger_Touch: триггер, постоянно проверяющий, какие trace-модели
	 клипов перекрываются с его объёмом (TouchEntities() из Think(), пока
	 активен TH_THINK). Для каждой перекрывающейся сущности активирует цели и
	 запускает scriptFunction на этой сущности. Spawnarg "start_on" включает
	 обновление при спавне; EV_Activate, Enable() и Disable() переключают его.
===============================================================================
*/
class idTrigger_Touch : public idTrigger {
public:

	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTrigger_Touch in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTrigger_Touch в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTrigger_Touch );

	/*
	====================
	[EN] idTrigger_Touch: constructor. Sets clipModel = NULL.
	[RU] idTrigger_Touch: конструктор. Ставит clipModel = NULL.
	====================
	*/
						idTrigger_Touch( void );

	/*
	====================
	[EN] Spawn: copies the entity's clip model into its own `clipModel` and
	     removes the clip model from physics (so it is tested manually), then
	     enables TH_THINK if "start_on" is set.
	[RU] Spawn: копирует клип-модель сущности в собственную `clipModel` и
	     убирает клип-модель из физики (проверка идёт вручную), затем включает
	     TH_THINK при "start_on".
	====================
	*/
	void				Spawn( void );
	/*
	====================
	[EN] Think: while TH_THINK is active calls TouchEntities(), then
	     idEntity::Think().
	[RU] Think: пока активен TH_THINK, вызывает TouchEntities(), затем
	     idEntity::Think().
	====================
	*/
	virtual void		Think( void );

	/*
	====================
	[EN] Save: writes the separate trigger clip model to a savegame. Original
	     quirk: unlike neighbors this method is not marked const.
	     @param savefile [EN] savegame writer object. [RU] объект записи сохранения.
	[RU] Save: записывает отдельную клип-модель триггера в сохранение.
	     Особенность оригинала: в отличие от соседей метод не помечен const.
	====================
	*/
	void				Save( idSaveGame *savefile );
	/*
	====================
	[EN] Restore: reads the separate trigger clip model from a savegame.
	     @param savefile [EN] savegame reader object. [RU] объект чтения сохранения.
	[RU] Restore: читает отдельную клип-модель триггера из сохранения.
	====================
	*/
	void				Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Enable: activates TH_THINK so Think() starts testing overlaps again.
	[RU] Enable: включает TH_THINK, чтобы Think() снова проверял перекрытия.
	====================
	*/
	virtual void		Enable( void );
	/*
	====================
	[EN] Disable: deactivates TH_THINK, stopping overlap tests.
	[RU] Disable: выключает TH_THINK, прекращая проверку перекрытий.
	====================
	*/
	virtual void		Disable( void );

	/*
	====================
	[EN] TouchEntities: finds all clip models touching the trigger bounds,
	     tests actual overlap with ContentsModel(), then for every touching
	     entity calls ActivateTargets(entity) and starts a new idThread calling
	     scriptFunction on that entity. Does nothing if clipModel or
	     scriptFunction is NULL.
	[RU] TouchEntities: находит все клип-модели в границах триггера, проверяет
	     реальное перекрытие через ContentsModel(), затем для каждой
	     касающейся сущности вызывает ActivateTargets(entity) и запускает новый
	     idThread с scriptFunction на этой сущности. Ничего не делает, если
	     clipModel или scriptFunction равны NULL.
	====================
	*/
	void				TouchEntities( void );

private:
	// [EN] clipModel: privately owned copy of the trigger's collision clip model, used for manual overlap queries in TouchEntities(); removed from physics in Spawn().
	// [RU] clipModel: собственная копия клип-модели триггера для ручных проверок перекрытия в TouchEntities(); убирается из физики в Spawn().
	idClipModel *		clipModel;

	/*
	====================
	[EN] Event_Trigger: EV_Activate handler; toggles TH_THINK (off if
	     currently thinking, on otherwise).
	     @param activator [EN] activating entity (unused). [RU] активировавшая сущность (не используется).
	[RU] Event_Trigger: обработчик EV_Activate; переключает TH_THINK (выкл,
	     если уже думает, иначе вкл).
	====================
	*/
	void				Event_Trigger( idEntity *activator );
};

#endif /* !__GAME_TRIGGER_H__ */
