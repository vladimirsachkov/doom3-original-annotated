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

// [EN] Include guard macro __GAME_TARGET_H__: prevents this header from being included more than once in one translation unit.
// [RU] Include guard macro __GAME_TARGET_H__: макрос защиты от повторного включения заголовка в одной единице трансляции.
#ifndef __GAME_TARGET_H__
#define __GAME_TARGET_H__


/*
===============================================================================
[EN] File overview (Target.h): "target_*" entities. In Doom 3 a target entity
	 is activated through EV_Activate (by ActivateTargets from a trigger/button
	 or via its own event) and then performs an editing/scripting action:
	 removing/showing/fading/damaging its target entities, issuing session
	 commands, changing shader parms or FOV, spawning items, switching the
	 player's "influence" (hell/demonic effect), calling script functions,
	 locking doors, toggling weapons/stamina/sound fades, showing hints, etc.
	 The base idTarget just inherits idEntity's "target"/"targetN" target list.
	 Terms: activate = send EV_Activate to an entity (calls Event_Activate via
	 its class event table); target list = entity fields `targets` parsed from
	 spawnargs "target", "target2"...; spawnargs = per-entity key/value dict;
	 HUD = screen interface (idUserInterface); PDA = personal data assistant;
	 shader parm = per-render-entity material parameter (SHADERPARM_*).

[RU] Обзор файла (Target.h): сущности "target_*". В Doom 3 target-сущность
	 активируется через EV_Activate (через ActivateTargets из триггера/кнопки
	 или собственным событием) и выполняет действие редактирования/скрипта:
	 удаляет/показывает/затемняет/повреждает свои цели, отдаёт команды сессии,
	 меняет параметры шейдеров или FOV, создаёт предметы, переключает
	 «влияние» игрока (адский/демонический эффект), вызывает функции скриптов,
	 запирает двери, переключает оружие/выносливость/затухание звука, показывает
	 подсказки и т.п. Базовый idTarget просто наследует список целей
	 "target"/"targetN" от idEntity.
	 Термины: активация — отправка EV_Activate сущности (вызывает
	 Event_Activate по таблице событий класса); список целей — поле `targets`,
	 разобранное из spawnargs "target", "target2"...; spawnargs — словарь
	 ключ/значение сущности; HUD — экранный интерфейс (idUserInterface);
	 PDA — персональный цифровой помощник; параметр шейдера — параметр
	 материала сущности рендера (SHADERPARM_*).
===============================================================================
*/
/*
===============================================================================

idTarget

===============================================================================
*/

/*
===============================================================================
[EN] idTarget: base class for all target_* entities. Adds no data of its own; inherits idEntity's target list (spawnargs "target"/"targetN") and event handling. Subclasses register an EV_Activate handler that performs their action when the target is activated.
[RU] idTarget: базовый класс всех сущностей target_*. Не добавляет своих полей; наследует список целей idEntity (spawnargs "target"/"targetN") и обработку событий. Наследники регистрируют обработчик EV_Activate, выполняющий действие при активации.
===============================================================================
*/
class idTarget : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget );
};


/*
===============================================================================
[EN] idTarget_Remove: target that removes all its target entities (posts EV_Remove to each) and then removes itself.
[RU] idTarget_Remove: target, удаляющий все свои цели (ставит каждой EV_Remove), а затем удаляет и себя.
===============================================================================
*/
/*
===============================================================================

idTarget_Remove

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_Remove: removes all entities in its target list (EV_Remove) and then itself; used for one-shot cleanup chains in maps.
[RU] idTarget_Remove: удаляет все сущности из списка целей (EV_Remove), а затем и себя; используется для одноразовой очистки в картах.
===============================================================================
*/
class idTarget_Remove : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_Remove in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_Remove в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_Remove );

private:
	/*
	====================
	[EN] Event_Activate: posts EV_Remove to every resolved target entity, then posts EV_Remove to this entity.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: ставит EV_Remove каждой найденной цели, затем ставит EV_Remove этой сущности.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_Show: target that calls Show() on all its targets and then removes itself.
[RU] idTarget_Show: target, вызывающий Show() у всех своих целей, а затем удаляющий себя.
===============================================================================
*/
/*
===============================================================================

idTarget_Show

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_Show: explicitly shows all entities in its target list (clears hidden state) and then removes itself.
[RU] idTarget_Show: явно показывает все сущности из списка целей (снимает скрытость), затем удаляет себя.
===============================================================================
*/
class idTarget_Show : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_Show in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_Show в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_Show );

private:
	/*
	====================
	[EN] Event_Activate: calls Show() on every resolved target and posts EV_Remove to itself.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: вызывает Show() у каждой найденной цели и ставит EV_Remove себе.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_Damage: target that applies "def_damage" (default "damage_generic") to all its targets.
[RU] idTarget_Damage: target, наносящий "def_damage" (по умолчанию "damage_generic") всем своим целям.
===============================================================================
*/
/*
===============================================================================

idTarget_Damage

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_Damage: damages each entity in its target list with the damage definition in spawnarg "def_damage" (default "damage_generic"), scale 1.0, no inflictor/attacker; does not remove itself.
[RU] idTarget_Damage: наносит урон каждой сущности из списка целей определением из spawnarg "def_damage" (по умолчанию "damage_generic"), масштаб 1.0, без inflictor/attacker; сам не удаляется.
===============================================================================
*/
class idTarget_Damage : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_Damage in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_Damage в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_Damage );

private:
	/*
	====================
	[EN] Event_Activate: for every resolved target calls ent->Damage(this, this, vec3_origin, def_damage, 1.0f, INVALID_JOINT).
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: для каждой найденной цели вызывает ent->Damage(this, this, vec3_origin, def_damage, 1.0f, INVALID_JOINT).
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_SessionCommand: target that sets the session command string directly (e.g. "map ...", "disconnect", "victory").
[RU] idTarget_SessionCommand: target, напрямую задающий команду сессии (например, "map ...", "disconnect", "victory").
===============================================================================
*/
/*
===============================================================================

idTarget_SessionCommand

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_SessionCommand: writes spawnarg "command" into gameLocal.sessionCommand, which the session processes after the frame (level change, disconnect, etc.).
[RU] idTarget_SessionCommand: записывает spawnarg "command" в gameLocal.sessionCommand; сессия обрабатывает её после кадра (смена уровня, отключение и т.п.).
===============================================================================
*/
class idTarget_SessionCommand : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_SessionCommand in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_SessionCommand в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_SessionCommand );

private:
	/*
	====================
	[EN] Event_Activate: sets gameLocal.sessionCommand = spawnArgs.GetString("command").
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: задаёт gameLocal.sessionCommand = spawnArgs.GetString("command").
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_EndLevel: target that ends the level or the game and optionally starts the next map.
[RU] idTarget_EndLevel: target, завершающий уровень или игру и при необходимости запускающий следующую карту.
===============================================================================
*/
/*
===============================================================================

idTarget_EndLevel

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_EndLevel: modified session command for level/game endings. If "endOfGame" is true it sets cvar g_nightmare = 1 and commands "disconnect" ("endofDemo" in demo builds). Otherwise it requires "nextMap" and sets "map <nextMap>" ("devmap " when "devmap" is set).
[RU] idTarget_EndLevel: изменённая команда сессии для завершения уровня/игры. При "endOfGame" ставит cvar g_nightmare = 1 и команду "disconnect" ("endofDemo" в демо-сборке). Иначе требуется "nextMap" и ставится "map <nextMap>" ("devmap " при "devmap").
===============================================================================
*/
class idTarget_EndLevel : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_EndLevel in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_EndLevel в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_EndLevel );

private:
	/*
	====================
	[EN] Event_Activate: handles endOfGame (sets g_nightmare and sessionCommand "disconnect"/"endofDemo"), or builds "map"/"devmap" + "nextMap" session command (prints message and returns if nextMap is missing).
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: обрабатывает endOfGame (g_nightmare и команда "disconnect"/"endofDemo") либо собирает команду "map"/"devmap" + "nextMap" (если nextMap нет — печатает сообщение и выходит).
	====================
	*/
	void				Event_Activate( idEntity *activator );

};


/*
===============================================================================
[EN] idTarget_WaitForButton: target that waits until the local player presses the attack button, then activates its targets; used for scripted pauses/cutscenes.
[RU] idTarget_WaitForButton: target, ждущий нажатия кнопки атаки локальным игроком, после чего активирует свои цели; используется для пауз/скриптовых сцен.
===============================================================================
*/
/*
===============================================================================

idTarget_WaitForButton

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_WaitForButton: EV_Activate toggles TH_THINK on/off. While thinking, Think() watches the local player's usercmd for a fresh BUTTON_ATTACK press, consumes the button and activates this target's targets.
[RU] idTarget_WaitForButton: EV_Activate переключает TH_THINK. Пока идёт Think(), Think() следит за usercmd локального игрока на свежее нажатие BUTTON_ATTACK, гасит кнопку и активирует цели этого target.
===============================================================================
*/
class idTarget_WaitForButton : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_WaitForButton in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_WaitForButton в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_WaitForButton );

	/*
	====================
	[EN] Think: when TH_THINK is active, checks the local player for a new attack press (!oldButtons & BUTTON_ATTACK, usercmd.buttons & BUTTON_ATTACK), clears BUTTON_ATTACK, deactivates TH_THINK and calls ActivateTargets(player); otherwise clears all think flags.
	[RU] Think: пока активен TH_THINK, проверяет локального игрока на новое нажатие атаки (!oldButtons & BUTTON_ATTACK, usercmd.buttons & BUTTON_ATTACK), сбрасывает BUTTON_ATTACK, снимает TH_THINK и вызывает ActivateTargets(player); иначе сбрасывает все флаги размышления.
	====================
	*/
	void				Think( void );

private:
	/*
	====================
	[EN] Event_Activate: toggles TH_THINK (starts waiting if off, stops waiting if on) and sets cinematic = true so it also works during cutscenes.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: переключает TH_THINK (начинает ожидание при выкл, останавливает при вкл) и ставит cinematic = true, чтобы работало и в кат-сценах.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_SetGlobalShaderTime: target that writes a negative game-time value into a global shader parameter (for synchronized animated materials).
[RU] idTarget_SetGlobalShaderTime: target, записывающий отрицательное игровое время в глобальный параметр шейдера (для синхронизированных анимированных материалов).
===============================================================================
*/
/*
===============================================================================

idTarget_SetGlobalShaderTime

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_SetGlobalShaderTime: sets gameLocal.globalShaderParms[spawnarg "globalParm"] = -MS2SEC(gameLocal.time) (seconds) when the index is in [0, MAX_GLOBAL_SHADER_PARMS). Used with materials that read SHADERPARM_TIME_OFFSET style global parameters.
[RU] idTarget_SetGlobalShaderTime: ставит gameLocal.globalShaderParms[spawnarg "globalParm"] = -MS2SEC(gameLocal.time) (секунды), если индекс в [0, MAX_GLOBAL_SHADER_PARMS). Используется материалами, читающими глобальные параметры времени.
===============================================================================
*/
class idTarget_SetGlobalShaderTime : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_SetGlobalShaderTime in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_SetGlobalShaderTime в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_SetGlobalShaderTime );

private:
	/*
	====================
	[EN] Event_Activate: reads integer "globalParm" and writes -MS2SEC(gameLocal.time) to gameLocal.globalShaderParms[parm] if parm is in range.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: читает целый "globalParm" и пишет -MS2SEC(gameLocal.time) в gameLocal.globalShaderParms[parm], если parm в диапазоне.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_SetShaderParm: target that sets color and shader parameters on its targets.
[RU] idTarget_SetShaderParm: target, задающий цвет и параметры шейдера своим целям.
===============================================================================
*/
/*
===============================================================================

idTarget_SetShaderParm

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_SetShaderParm: on activation sets "_color" on all targets and, for each spawnarg "shaderParm0".."shaderParmN", calls SetShaderParm(n, value); with "toggle" set it flips 0/1 values back into its own spawnargs for the next activation.
[RU] idTarget_SetShaderParm: при активации задаёт "_color" всем целям и для каждого spawnarg "shaderParm0".."shaderParmN" вызывает SetShaderParm(n, value); при "toggle" переворачивает значения 0/1 обратно в свои spawnargs для следующей активации.
===============================================================================
*/
class idTarget_SetShaderParm : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_SetShaderParm in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_SetShaderParm в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_SetShaderParm );

private:
	/*
	====================
	[EN] Event_Activate: applies "_color" (default 1 1 1) to targets via SetColor and scans shaderParm0..MAX_ENTITY_SHADER_PARMS-1 via SetShaderParm; optional "toggle" flips 0/1 shaderParm spawnargs.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: применяет "_color" (по умолчанию 1 1 1) к целям через SetColor и перебирает shaderParm0..MAX_ENTITY_SHADER_PARMS-1 через SetShaderParm; "toggle" переворачивает 0/1 значения shaderParm.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_SetShaderTime: target that sets the shader time offset of all its targets to the current game time.
[RU] idTarget_SetShaderTime: target, задающий всем своим целям смещение времени шейдера по текущему игровому времени.
===============================================================================
*/
/*
===============================================================================

idTarget_SetShaderTime

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_SetShaderTime: for each target calls SetShaderParm(SHADERPARM_TIMEOFFSET, -MS2SEC(gameLocal.time)) and, for idLight targets, also SetLightParm with the same value; used to restart/resync material animations.
[RU] idTarget_SetShaderTime: каждой цели ставит SetShaderParm(SHADERPARM_TIMEOFFSET, -MS2SEC(gameLocal.time)) и для целей-idLight дополнительно SetLightParm; перезапускает/синхронизирует анимацию материалов.
===============================================================================
*/
class idTarget_SetShaderTime : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_SetShaderTime in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_SetShaderTime в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_SetShaderTime );

private:
	/*
	====================
	[EN] Event_Activate: sets SHADERPARM_TIMEOFFSET to -MS2SEC(gameLocal.time) on every target; idLight targets also get SetLightParm.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: ставит SHADERPARM_TIMEOFFSET в -MS2SEC(gameLocal.time) каждой цели; для idLight также вызывает SetLightParm.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_FadeEntity: target that smoothly fades the color of its targets from their current color to this target's own color over "fadetime".
[RU] idTarget_FadeEntity: target, плавно меняющий цвет своих целей от текущего к собственному цвету этого target за "fadetime".
===============================================================================
*/
/*
===============================================================================

idTarget_FadeEntity

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_FadeEntity: Think()-driven color fade. Event_Activate captures the first target's current color into fadeFrom, sets fadeStart = gameLocal.time and fadeEnd = time + SEC2MS("fadetime"), and activates TH_THINK. Think() interpolates from fadeFrom to this object's GetColor() and calls SetColor on every target.
[RU] idTarget_FadeEntity: затемнение цвета по Think(). Event_Activate запоминает текущий цвет первой цели в fadeFrom, ставит fadeStart = gameLocal.time и fadeEnd = time + SEC2MS("fadetime"), включает TH_THINK. Think() интерполирует от fadeFrom к GetColor() этого объекта и вызывает SetColor у каждой цели.
===============================================================================
*/
class idTarget_FadeEntity : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_FadeEntity in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_FadeEntity в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_FadeEntity );

	/*
	====================
	[EN] idTarget_FadeEntity: constructor. Zeroes fadeFrom, fadeStart and fadeEnd.
	[RU] idTarget_FadeEntity: конструктор. Обнуляет fadeFrom, fadeStart и fadeEnd.
	====================
	*/
						idTarget_FadeEntity( void );

	/*
	====================
	[EN] Save: writes fadeFrom, fadeStart and fadeEnd.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает fadeFrom, fadeStart и fadeEnd.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads fadeFrom, fadeStart and fadeEnd.
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает fadeFrom, fadeStart и fadeEnd.
	====================
	*/
	void				Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Think: while TH_THINK is active, lerps color between fadeFrom and this object's current GetColor() using (time - fadeStart)/(fadeEnd - fadeStart), applies SetColor to every resolved target, and stops thinking at fadeEnd; otherwise clears TH_ALL.
	[RU] Think: пока активен TH_THINK, интерполирует цвет между fadeFrom и текущим GetColor() объекта по (time - fadeStart)/(fadeEnd - fadeStart), применяет SetColor к каждой найденной цели и снимает TH_THINK на fadeEnd; иначе сбрасывает TH_ALL.
	====================
	*/
	void				Think( void );

private:
	// [EN] fadeFrom: starting RGBA color captured from the first target at Event_Activate().
	// [RU] fadeFrom: стартовый цвет RGBA, снятый с первой цели в Event_Activate().
	idVec4				fadeFrom;
	// [EN] fadeStart: gameLocal.time (milliseconds) when the fade started.
	// [RU] fadeStart: gameLocal.time (мс), когда началось затухание.
	int					fadeStart;
	// [EN] fadeEnd: gameLocal.time (milliseconds) when the fade finishes.
	// [RU] fadeEnd: gameLocal.time (мс), когда затухание завершается.
	int					fadeEnd;

	/*
	====================
	[EN] Event_Activate: returns if there are no targets; sets cinematic = true, enables TH_THINK, copies the first valid target's GetColor() into fadeFrom, and sets fadeStart/fadeEnd from "fadetime" (seconds).
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: выходит, если целей нет; ставит cinematic = true, включает TH_THINK, копирует GetColor() первой корректной цели в fadeFrom и задаёт fadeStart/fadeEnd по "fadetime" (секунды).
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_LightFadeIn: target that fades in all idLight targets over "fadetime" seconds.
[RU] idTarget_LightFadeIn: target, плавно включающий все цели-idLight за "fadetime" секунд.
===============================================================================
*/
/*
===============================================================================

idTarget_LightFadeIn

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_LightFadeIn: on activation calls light->FadeIn(fadetime) on every idLight target; non-light targets produce a console message.
[RU] idTarget_LightFadeIn: при активации вызывает light->FadeIn(fadetime) у каждой цели-idLight; не-световые цели печатают сообщение в консоль.
===============================================================================
*/
class idTarget_LightFadeIn : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_LightFadeIn in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_LightFadeIn в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_LightFadeIn );

private:
	/*
	====================
	[EN] Event_Activate: for each target that is an idLight calls FadeIn("fadetime" seconds); prints a message for non-light targets.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: для каждой цели-idLight вызывает FadeIn("fadetime" секунд); для не-световых целей печатает сообщение.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_LightFadeOut: target that fades out all idLight targets over "fadetime" seconds.
[RU] idTarget_LightFadeOut: target, плавно гасящий все цели-idLight за "fadetime" секунд.
===============================================================================
*/
/*
===============================================================================

idTarget_LightFadeOut

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_LightFadeOut: on activation calls light->FadeOut(fadetime) on every idLight target; non-light targets produce a console message.
[RU] idTarget_LightFadeOut: при активации вызывает light->FadeOut(fadetime) у каждой цели-idLight; не-световые цели печатают сообщение в консоль.
===============================================================================
*/
class idTarget_LightFadeOut : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_LightFadeOut in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_LightFadeOut в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_LightFadeOut );

private:
	/*
	====================
	[EN] Event_Activate: for each target that is an idLight calls FadeOut("fadetime" seconds); prints a message for non-light targets.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: для каждой цели-idLight вызывает FadeOut("fadetime" секунд); для не-световых целей печатает сообщение.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_Give: target that spawns and gives the local player all items listed in its spawnargs.
[RU] idTarget_Give: target, создающий и выдающий локальному игроку все предметы, перечисленные в его spawnargs.
===============================================================================
*/
/*
===============================================================================

idTarget_Give

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_Give: for every spawnarg with prefix "item" looks up an entityDef, copies it with unique name "givenitem_N", spawns it as idItem and calls GiveToPlayer(localPlayer). With "onSpawn" posts EV_Activate after 50 ms; with "development" only runs when cvar developer != 0.
[RU] idTarget_Give: для каждого spawnarg с префиксом "item" ищет entityDef, копирует его с уникальным именем "givenitem_N", создаёт как idItem и вызывает GiveToPlayer(локальный игрок). При "onSpawn" ставит EV_Activate через 50 мс; при "development" работает только при cvar developer != 0.
===============================================================================
*/
class idTarget_Give : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_Give in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_Give в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_Give );

	/*
	====================
	[EN] Spawn: if spawnarg "onSpawn" is true, posts EV_Activate after 50 ms.
	[RU] Spawn: если spawnarg "onSpawn" истинен, ставит EV_Activate через 50 мс.
	====================
	*/
	void				Spawn( void );

private:
	/*
	====================
	[EN] Event_Activate: returns when "development" is set and cvar developer == 0; otherwise spawns every "item*" entityDef as an idItem and calls its GiveToPlayer(localPlayer).
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: выходит при "development" и cvar developer == 0; иначе создаёт каждый entityDef "item*" как idItem и вызывает его GiveToPlayer(локальный игрок).
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_GiveEmail: target that emails the local player a PDA email (or shows a tip if the player has no PDA).
[RU] idTarget_GiveEmail: target, отправляющий локальному игроку письмо на КПК (или показывающий подсказку, если КПК ещё нет).
===============================================================================
*/
/*
===============================================================================

idTarget_GiveEmail

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_GiveEmail: if the local player has a PDA, gives email spawnarg "email" via GiveEmail(); otherwise shows a tip using "text_infoTitle" and "text_PDANeeded".
[RU] idTarget_GiveEmail: если у локального игрока есть КПК, выдаёт письмо из spawnarg "email" через GiveEmail(); иначе показывает подсказку с "text_infoTitle" и "text_PDANeeded".
===============================================================================
*/
class idTarget_GiveEmail : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_GiveEmail in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_GiveEmail в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_GiveEmail );

	/*
	====================
	[EN] Spawn: empty override in stock code (email target needs no spawn-time setup).
	[RU] Spawn: пустое переопределение в стоковом коде (настройка при спавне не нужна).
	====================
	*/
	void				Spawn( void );

private:
	/*
	====================
	[EN] Event_Activate: gets the local player's PDA; if present calls GiveEmail("email"), otherwise ShowTip("text_infoTitle", "text_PDANeeded", true).
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: получает КПК локального игрока; при наличии вызывает GiveEmail("email"), иначе ShowTip("text_infoTitle", "text_PDANeeded", true).
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_SetModel: target that replaces the visual model of all its target entities with "newmodel".
[RU] idTarget_SetModel: target, заменяющий визуальную модель всех своих целей на "newmodel".
===============================================================================
*/
/*
===============================================================================

idTarget_SetModel

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_SetModel: Spawn() precaches "newmodel" (as render model and, if not a modelDef, its .cm collision model); Event_Activate calls ent->SetModel("newmodel") on each target.
[RU] idTarget_SetModel: Spawn() предзагружает "newmodel" (как модель рендера и, если это не modelDef, её .cm модель столкновений); Event_Activate вызывает ent->SetModel("newmodel") у каждой цели.
===============================================================================
*/
class idTarget_SetModel : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_SetModel in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_SetModel в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_SetModel );

	/*
	====================
	[EN] Spawn: precaches spawnarg "newmodel" via renderModelManager->FindModel() and collisionModelManager->LoadModel(model, true) when it is not found as a DECL_MODELDEF.
	[RU] Spawn: предзагружает spawnarg "newmodel" через renderModelManager->FindModel() и collisionModelManager->LoadModel(model, true), если он не найден как DECL_MODELDEF.
	====================
	*/
	void				Spawn( void );

private:
	/*
	====================
	[EN] Event_Activate: calls SetModel("newmodel") on every resolved target entity.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: вызывает SetModel("newmodel") у каждой найденной цели.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_SetInfluence: the big "influence" target - applies/removes a demonic visual/audio/UI/vision/FOV effect on the player and nearby entities, with flashes, delayed start and optional restore-on-next-trigger.
[RU] idTarget_SetInfluence: крупный «influence»-target — накладывает/снимает демонический визуальный/звуковой/UI/зрительный/FOV-эффект на игрока и ближайшие сущности, со вспышками, задержкой и необязательным восстановлением по следующей активации.
===============================================================================
*/
/*
===============================================================================

idTarget_SetInfluence

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_SetInfluence: Spawn gathers affected entities (lights with "color_demonic", sounds with "snd_demonic", GUIs with "gui_demonic", static entities with "color_demonic") either from targets ("targetsOnly") or within "radius", resolves switchToCamera from "switchToView". Event_Activate optionally delays by "delay" seconds, fades world sounds (-40 dB), flashes screen, starts "snd_influence", switches camera, interpolates FOV ("fov"/"fovTime" into fovSetting), changes lights/sounds/GUIs/static colors to demonic variants, sets influence level/snap angle/vision/global material, then schedules Event_RestoreInfluence after "time" seconds (unless "triggerActivate" toggles restore). Event_Flash/Event_ClearFlash drive the white view fade; Event_RestoreInfluence reverts everything.
[RU] idTarget_SetInfluence: Spawn собирает затронутые сущности (свет с "color_demonic", звуки с "snd_demonic", GUI с "gui_demonic", статические сущности с "color_demonic") либо по целям ("targetsOnly"), либо в радиусе "radius"; switchToCamera берётся из "switchToView". Event_Activate при "delay" откладывает запуск, приглушает звуки мира (-40 дБ), даёт вспышку, запускает "snd_influence", переключает камеру, интерполирует FOV ("fov"/"fovTime" в fovSetting), меняет свет/звук/GUI/цвета статики на демонические варианты, задаёт уровень влияния/угол/зрение/глобальный материал, а затем через "time" секунд планирует Event_RestoreInfluence (если "triggerActivate" не переключает восстановление). Event_Flash/Event_ClearFlash управляют белой вспышкой; Event_RestoreInfluence всё возвращает.
===============================================================================
*/
class idTarget_SetInfluence : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_SetInfluence in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_SetInfluence в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_SetInfluence );

	/*
	====================
	[EN] idTarget_SetInfluence: constructor. Zeroes flashIn, flashOut, delay, sets switchToCamera = NULL and soundFaded/restoreOnTrigger = false.
	[RU] idTarget_SetInfluence: конструктор. Обнуляет flashIn, flashOut, delay, ставит switchToCamera = NULL и soundFaded/restoreOnTrigger = false.
	====================
	*/
						idTarget_SetInfluence( void );

	/*
	====================
	[EN] Save: writes light/gui/sound/generic entity-number lists, flash/delay timings, sound names, camera entity pointer, fovSetting, soundFaded and restoreOnTrigger.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает списки номеров сущностей light/gui/sound/generic, тайминги вспышек/задержки, имена звуков, указатель камеры, fovSetting, soundFaded и restoreOnTrigger.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads everything written by Save().
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает всё, что записано в Save().
	====================
	*/
	void				Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Spawn: posts EV_GatherEntities now, reads flashIn/flashOut/delay (seconds), snd_flashin/snd_flashout, resets soundFaded/restoreOnTrigger and sets cinematic = true.
	[RU] Spawn: сразу ставит EV_GatherEntities, читает flashIn/flashOut/delay (секунды), snd_flashin/snd_flashout, сбрасывает soundFaded/restoreOnTrigger и ставит cinematic = true.
	====================
	*/
	void				Spawn( void );

private:
	/*
	====================
	[EN] Event_Activate: main apply/restore logic. With "triggerActivate" it alternates restore (restoreOnTrigger) and apply. Handles "delay" (re-posts itself, fades world sounds -40 dB), optional ActivateTargets("triggerTargets"), flashIn, snd_influence, switchToCamera, FOV interpolation, demonic lights/sounds/GUIs/static colors, influenceLevel, snapAngle, vision/global material, and schedules Event_RestoreInfluence after "time" s.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: основная логика применения/снятия. При "triggerActivate" чередует восстановление (restoreOnTrigger) и применение. Обрабатывает "delay" (перезапуск события, -40 дБ звукам мира), необязательный ActivateTargets("triggerTargets"), flashIn, snd_influence, switchToCamera, FOV, демонические свет/звук/GUI/цвета статики, influenceLevel, snapAngle, зрение/глобальный материал и планирует Event_RestoreInfluence через "time" с.
	====================
	*/
	void				Event_Activate( idEntity *activator );
	/*
	====================
	[EN] Event_RestoreInfluence: plays flashOut (with flashOutSound/fallback), re-activates switchToCamera, restores static entities to white, lights to "texture" (unless leave_demonic_mat) and _color, sounds to s_shader, GUIs to gui/guiN, then clears influence level, view, FOV, global material and fades world sounds back.
	[RU] Event_RestoreInfluence: проигрывает flashOut (со flashOutSound/запасным звуком), заново активирует switchToCamera, возвращает статике белый цвет, свету "texture" (если не leave_demonic_mat) и _color, звукам s_shader, GUI — gui/guiN, затем сбрасывает уровень влияния, вид, FOV, глобальный материал и возвращает звук мира.
	====================
	*/
	void				Event_RestoreInfluence();
	/*
	====================
	[EN] Event_GatherEntities: clears light/gui/sound lists and scans either targets ("targetsOnly") or entities within "radius" (effect_all turns all flags on), collecting entity numbers for lights with color_demonic, sounds with snd_demonic, entities with gui_demonic, static entities with color_demonic; resolves switchToCamera from "switchToView".
	[RU] Event_GatherEntities: очищает списки light/gui/sound и сканирует либо цели ("targetsOnly"), либо сущности в радиусе "radius" (effect_all включает все флаги), собирая номера сущностей: свет с color_demonic, звук с snd_demonic, сущности с gui_demonic, статика с color_demonic; switchToCamera берётся из "switchToView".
	====================
	*/
	void				Event_GatherEntities();
	/*
	====================
	[EN] Event_Flash: fades the player's view to white (playerView.Fade(idVec4(1,1,1,1), flash seconds)), plays flashInSound (out=0) or flashOutSound/flashInSound (out!=0) on SND_CHANNEL_VOICE, then posts Event_ClearFlash after flash seconds.
	     @param flash [EN] flash duration in seconds [RU] длительность вспышки в секундах.
	     @param out [EN] 0 for fade-in, non-zero for fade-out [RU] 0 — вспышка входа, ненулевое — выхода.
	[RU] Event_Flash: даёт вспышку экрана игрока к белому (playerView.Fade(idVec4(1,1,1,1), flash секунд)), проигрывает flashInSound (out=0) или flashOutSound/flashInSound (out!=0) на SND_CHANNEL_VOICE, затем через flash секунд ставит Event_ClearFlash.
	====================
	*/
	void				Event_Flash( float flash, int out );
	/*
	====================
	[EN] Event_ClearFlash: fades the player's view back to transparent over flash seconds.
	     @param flash [EN] fade-out duration in seconds [RU] длительность снятия вспышки в секундах.
	[RU] Event_ClearFlash: убирает вспышку экрана игрока до прозрачного за flash секунд.
	====================
	*/
	void				Event_ClearFlash( float flash );
	/*
	====================
	[EN] Think: while TH_THINK is active applies the interpolated fovSetting to player->SetInfluenceFov(); at the end resets influence FOV to 0 unless "leaveFOV" is set, and stops thinking; otherwise clears TH_ALL.
	[RU] Think: пока активен TH_THINK, применяет интерполированный fovSetting через player->SetInfluenceFov(); в конце сбрасывает influence FOV в 0, если не задан "leaveFOV", и снимает TH_THINK; иначе сбрасывает TH_ALL.
	====================
	*/
	void				Think( void );

	// [EN] lightList: entity numbers (gameLocal.entities indices) of idLight entities gathered as influence targets.
	// [RU] lightList: номера сущностей (индексы gameLocal.entities) idLight, собранных как цели влияния.
	idList<int>			lightList;
	// [EN] guiList: entity numbers of entities whose render-entity GUIs are switched to gui_demonic variants.
	// [RU] guiList: номера сущностей, чьи GUI в render entity переключаются на варианты gui_demonic.
	idList<int>			guiList;
	// [EN] soundList: entity numbers of idSound entities switched to snd_demonic/overlayDemonic.
	// [RU] soundList: номера сущностей idSound, переключаемых на snd_demonic/overlayDemonic.
	idList<int>			soundList;
	// [EN] genericList: entity numbers of idStaticEntity objects that fade their color to color_demonic.
	// [RU] genericList: номера сущностей idStaticEntity, меняющих цвет на color_demonic.
	idList<int>			genericList;
	// [EN] flashIn: duration in seconds of the white fade-in flash when the influence is applied (0 = no flash).
	// [RU] flashIn: длительность в секундах белой вспышки при наложении влияния (0 = без вспышки).
	float				flashIn;
	// [EN] flashOut: duration in seconds of the white fade-out flash when the influence is restored (0 = no flash).
	// [RU] flashOut: длительность в секундах белой вспышки при снятии влияния (0 = без вспышки).
	float				flashOut;
	// [EN] delay: delay in seconds before the influence is applied; cleared to 0 after the delayed activation is posted.
	// [RU] delay: задержка в секундах до применения влияния; обнуляется после постановки отложенной активации.
	float				delay;
	// [EN] flashInSound: sound shader name (spawnarg snd_flashin) played during the in-flash; also fallback for out-flash.
	// [RU] flashInSound: имя звукового шейдера (spawnarg snd_flashin) для вспышки входа; запасной для вспышки выхода.
	idStr				flashInSound;
	// [EN] flashOutSound: sound shader name (spawnarg snd_flashout) played during the out-flash.
	// [RU] flashOutSound: имя звукового шейдера (spawnarg snd_flashout) для вспышки выхода.
	idStr				flashOutSound;
	// [EN] switchToCamera: optional entity (from spawnarg switchToView) activated after flashIn and on restore to switch the player's view; NULL if none.
	// [RU] switchToCamera: необязательная сущность (spawnarg switchToView), активируемая после flashIn и при восстановлении для переключения вида; NULL, если нет.
	idEntity *			switchToCamera;
	// [EN] fovSetting: time-interpolated player influence FOV value (degrees) driven by Think() from "fov" over "fovTime".
	// [RU] fovSetting: интерполируемое по времени значение influence FOV игрока (градусы), ведётся Think() от "fov" за "fovTime".
	idInterpolate<float>fovSetting;
	// [EN] soundFaded: true once world sounds were faded to -40 dB, prevents repeated FadeSoundClasses calls until restore.
	// [RU] soundFaded: true после приглушения звуков мира до -40 дБ; не даёт повторно вызывать FadeSoundClasses до восстановления.
	bool				soundFaded;
	// [EN] restoreOnTrigger: toggled when spawnarg triggerActivate is set; true means the next activation restores the influence instead of applying it.
	// [RU] restoreOnTrigger: переключается при spawnarg triggerActivate; true означает, что следующая активация снимет влияние вместо применения.
	bool				restoreOnTrigger;
};


/*
===============================================================================
[EN] idTarget_SetKeyVal: target that sets arbitrary key/value spawnargs on its targets (and pushes gui_* keys into GUIs).
[RU] idTarget_SetKeyVal: target, задающий произвольные spawnargs ключ/значение своим целям (и передающий gui_*-ключи в GUI).
===============================================================================
*/
/*
===============================================================================

idTarget_SetKeyVal

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_SetKeyVal: for each target and each spawnarg with prefix "keyval" (value "key;value") sets target->spawnArgs[key]=value; if key starts with "gui_" also updates every GUI's state string and calls StateChanged; finally calls UpdateChangeableSpawnArgs(NULL), UpdateVisuals() and Present().
[RU] idTarget_SetKeyVal: для каждой цели и каждого spawnarg с префиксом "keyval" (значение "ключ;значение") ставит target->spawnArgs[ключ]=значение; если ключ начинается с "gui_", обновляет строку состояния каждого GUI и вызывает StateChanged; в конце вызывает UpdateChangeableSpawnArgs(NULL), UpdateVisuals() и Present().
===============================================================================
*/
class idTarget_SetKeyVal : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_SetKeyVal in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_SetKeyVal в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_SetKeyVal );

private:
	/*
	====================
	[EN] Event_Activate: applies all "keyval" pairs split at ';' to every target's spawnArgs (refreshing gui_* GUIs) and calls UpdateChangeableSpawnArgs(NULL)/UpdateVisuals()/Present().
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: применяет все пары "keyval" (разделённые ';') к spawnArgs каждой цели (обновляя GUI для gui_*) и вызывает UpdateChangeableSpawnArgs(NULL)/UpdateVisuals()/Present().
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_SetFov: target that smoothly changes the local player's FOV to "fov" over "time" seconds.
[RU] idTarget_SetFov: target, плавно меняющий FOV локального игрока на "fov" за "time" секунд.
===============================================================================
*/
/*
===============================================================================

idTarget_SetFov

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_SetFov: Event_Activate initialises fovSetting (idInterpolate<int>) from the player's DefaultFov() (or cvar g_fov) to spawnarg "fov" over SEC2MS("time") ms and enables TH_THINK; Think() pushes fovSetting into player->SetInfluenceFov() until done, then resets it to 0.
[RU] idTarget_SetFov: Event_Activate инициализирует fovSetting (idInterpolate<int>) от DefaultFov() игрока (или cvar g_fov) до spawnarg "fov" за SEC2MS("time") мс и включает TH_THINK; Think() передаёт fovSetting в player->SetInfluenceFov(), пока не завершится, затем сбрасывает в 0.
===============================================================================
*/
class idTarget_SetFov : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_SetFov in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_SetFov в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_SetFov );

	/*
	====================
	[EN] Save: writes fovSetting start time, duration, start value and end value.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает время старта, длительность, начальное и конечное значения fovSetting.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads the saved fovSetting fields and primes GetCurrentValue(gameLocal.time).
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает сохранённые поля fovSetting и вызывает GetCurrentValue(gameLocal.time).
	====================
	*/
	void				Restore( idRestoreGame *savefile );

	/*
	====================
	[EN] Think: while TH_THINK is active sets player->SetInfluenceFov(fovSetting.GetCurrentValue(time)) and resets it to 0 when fovSetting.IsDone(); otherwise clears TH_ALL.
	[RU] Think: пока активен TH_THINK, задаёт player->SetInfluenceFov(fovSetting.GetCurrentValue(time)) и сбрасывает в 0 при fovSetting.IsDone(); иначе сбрасывает TH_ALL.
	====================
	*/
	void				Think( void );

private:
	// [EN] fovSetting: interpolated target FOV in integer degrees (between DefaultFov/g_fov and spawnarg "fov").
	// [RU] fovSetting: интерполируемый целевой FOV в целых градусах (между DefaultFov/g_fov и spawnarg "fov").
	idInterpolate<int>	fovSetting;

	/*
	====================
	[EN] Event_Activate: sets cinematic = true, initialises fovSetting from player DefaultFov (or g_fov) to "fov" over SEC2MS("time"), and activates TH_THINK.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: ставит cinematic = true, инициализирует fovSetting от DefaultFov (или g_fov) до "fov" за SEC2MS("time") и включает TH_THINK.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_SetPrimaryObjective: target that updates the text of the primary mission objective in the HUD.
[RU] idTarget_SetPrimaryObjective: target, обновляющий текст основной задачи в HUD.
===============================================================================
*/
/*
===============================================================================

idTarget_SetPrimaryObjective

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_SetPrimaryObjective: if the local player has objectiveSystem, sets its state string "missionobjective" to spawnarg "text" (or localized string #str_04253).
[RU] idTarget_SetPrimaryObjective: если у локального игрока есть objectiveSystem, ставит его строку состояния "missionobjective" в spawnarg "text" (или локализованную #str_04253).
===============================================================================
*/
class idTarget_SetPrimaryObjective : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_SetPrimaryObjective in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_SetPrimaryObjective в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_SetPrimaryObjective );

private:
	/*
	====================
	[EN] Event_Activate: sets player->objectiveSystem state string "missionobjective" to "text" (default common language dict #str_04253) when the local player and objectiveSystem exist.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: ставит строку состояния "missionobjective" в player->objectiveSystem из "text" (по умолчанию локализованная #str_04253), если есть локальный игрок и objectiveSystem.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_LockDoor: target that toggles/sets the locked state of idDoor targets.
[RU] idTarget_LockDoor: target, переключающий/задающий состояние замка у целей-idDoor.
===============================================================================
*/
/*
===============================================================================

idTarget_LockDoor

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_LockDoor: on activation, for each target that is an idDoor: if currently locked calls Lock(0), otherwise calls Lock(spawnarg "locked", default 1).
[RU] idTarget_LockDoor: при активации для каждой цели-idDoor: если дверь заперта, вызывает Lock(0), иначе Lock(spawnarg "locked", по умолчанию 1).
===============================================================================
*/
class idTarget_LockDoor: public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_LockDoor in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_LockDoor в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_LockDoor );

private:
	/*
	====================
	[EN] Event_Activate: reads integer "locked" (default 1); for each idDoor target toggles lock via Lock(0) if IsLocked() else Lock(lock).
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: читает целое "locked" (по умолчанию 1); для каждой цели-idDoor переключает замок: Lock(0), если IsLocked(), иначе Lock(locked).
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_CallObjectFunction: target that calls a script function on each target entity's script object.
[RU] idTarget_CallObjectFunction: target, вызывающий функцию скрипта у script object каждой цели.
===============================================================================
*/
/*
===============================================================================

idTarget_CallObjectFunction

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_CallObjectFunction: on activation reads function name "call" and, for each target whose scriptObject has an object, looks up that function, checks it takes exactly one parameter compatible with the target's script type, then starts a new idThread calling it with CallFunction(ent, func, true).
[RU] idTarget_CallObjectFunction: при активации читает имя функции "call" и для каждой цели, у которой scriptObject содержит объект, ищет функцию, проверяет ровно один параметр, совместимый с типом скрипта цели, и запускает новый idThread через CallFunction(ent, func, true).
===============================================================================
*/
class idTarget_CallObjectFunction : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_CallObjectFunction in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_CallObjectFunction в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_CallObjectFunction );

private:
	/*
	====================
	[EN] Event_Activate: for each target with a script object resolves spawnarg "call", validates its one-parameter signature/type (gameLocal.Error on mismatch), and starts a thread calling it with the target as parameter.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: для каждой цели со script object находит spawnarg "call", проверяет сигнатуру с одним параметром и тип (gameLocal.Error при несоответствии) и запускает поток, вызывая функцию с целью в качестве параметра.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_LockDoor banner (ORIGINAL QUIRK): this banner comment mistakenly says idTarget_LockDoor, but the class below it is idTarget_EnableLevelWeapons. The comment is preserved as-is; the real class is annotated below.
[RU] Баннер idTarget_LockDoor (ОСОБЕННОСТЬ ОРИГИНАЛА): этот комментарий-баннер по ошибке гласит idTarget_LockDoor, хотя класс под ним — idTarget_EnableLevelWeapons. Комментарий сохранён как есть; настоящий класс аннотирован ниже.
===============================================================================
*/
/*
===============================================================================

idTarget_LockDoor

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_EnableLevelWeapons: toggles weapon availability for all clients. It sets world spawnarg "no_Weapons" to spawnarg "disable"; if disable is true sends EV_Player_DisableWeapon to every client entity, else sends EV_Player_EnableWeapon and after 0.5 s selects spawnarg "weapon" on each client. Note: the original banner above misnames this class idTarget_LockDoor.
[RU] idTarget_EnableLevelWeapons: переключает доступность оружия всем клиентам. Ставит мировому spawnarg "no_Weapons" значение spawnarg "disable"; при disable шлёт EV_Player_DisableWeapon каждой сущности клиента, иначе EV_Player_EnableWeapon и через 0.5 с выбирает spawnarg "weapon" у каждого клиента. Примечание: исходный баннер выше ошибочно называет класс idTarget_LockDoor.
===============================================================================
*/
class idTarget_EnableLevelWeapons : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_EnableLevelWeapons in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_EnableLevelWeapons в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_EnableLevelWeapons );

private:
	/*
	====================
	[EN] Event_Activate: updates gameLocal.world "no_Weapons"; on disable posts EV_Player_DisableWeapon to all client entities, otherwise EV_Player_EnableWeapon and posts EV_Player_SelectWeapon("weapon") after 0.5 s.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: обновляет "no_Weapons" у gameLocal.world; при disable шлёт EV_Player_DisableWeapon всем сущностям клиентов, иначе EV_Player_EnableWeapon и через 0.5 с EV_Player_SelectWeapon("weapon").
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_Tip: target that shows an on-screen hint (title + text) and hides it when the player walks away.
[RU] idTarget_Tip: target, показывающий экранную подсказку (заголовок + текст) и скрывающий её при уходе игрока.
===============================================================================
*/
/*
===============================================================================

idTarget_Tip

===============================================================================
*/

/*
===============================================================================
[EN] idTarget_Tip: Event_Activate shows the HUD tip via player->ShowTip("text_title", "text_tip") (retrying every 5.1 s if another tip is visible), then posts Event_GetPlayerPos after 2000 ms. Event_GetPlayerPos records player position in playerPos and posts Event_TipOff every 100 ms; Event_TipOff hides the tip once the player moved more than 96 units from playerPos.
[RU] idTarget_Tip: Event_Activate показывает подсказку через player->ShowTip("text_title", "text_tip") (повторяя попытку каждые 5.1 с, если занята другая подсказка), затем через 2000 мс ставит Event_GetPlayerPos. Event_GetPlayerPos запоминает позицию игрока в playerPos и ставит Event_TipOff каждые 100 мс; Event_TipOff скрывает подсказку, когда игрок отошёл от playerPos более чем на 96 юнитов.
===============================================================================
*/
class idTarget_Tip : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_Tip in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_Tip в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_Tip );

	/*
	====================
	[EN] idTarget_Tip: constructor. Zeroes playerPos.
	[RU] idTarget_Tip: конструктор. Обнуляет playerPos.
	====================
	*/
						idTarget_Tip( void );

	/*
	====================
	[EN] Spawn: empty override in stock code.
	[RU] Spawn: пустое переопределение в стоковом коде.
	====================
	*/
	void				Spawn( void );

	/*
	====================
	[EN] Save: writes playerPos to the savegame.
	     @param savefile [EN] savegame writer object [RU] объект записи сохранения.
	[RU] Save: записывает playerPos в сохранение.
	====================
	*/
	void				Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads playerPos from the savegame.
	     @param savefile [EN] savegame reader object [RU] объект чтения сохранения.
	[RU] Restore: читает playerPos из сохранения.
	====================
	*/
	void				Restore( idRestoreGame *savefile );

private:
	// [EN] playerPos: world-space position (game units) of the player when the tip was shown; used to auto-hide the tip after 96 units of movement.
	// [RU] playerPos: мировое положение игрока (игровые юниты) в момент показа подсказки; по нему подсказка скрывается после 96 юнитов перемещения.
	idVec3				playerPos;

	/*
	====================
	[EN] Event_Activate: if the local player exists: if a tip is already visible, re-posts EV_Activate in 5.1 s; otherwise ShowTip("text_title", "text_tip", false) and posts EV_GetPlayerPos after 2000 ms.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: если есть локальный игрок: при уже видимой подсказке перезапускает EV_Activate через 5.1 с; иначе ShowTip("text_title", "text_tip", false) и ставит EV_GetPlayerPos через 2000 мс.
	====================
	*/
	void				Event_Activate( idEntity *activator );
	/*
	====================
	[EN] Event_TipOff: if the local player moved more than 96 units from playerPos, calls HideTip(); otherwise re-posts itself after 100 ms.
	[RU] Event_TipOff: если локальный игрок отошёл от playerPos более чем на 96 юнитов, вызывает HideTip(); иначе перезапускает себя через 100 мс.
	====================
	*/
	void				Event_TipOff( void );
	/*
	====================
	[EN] Event_GetPlayerPos: stores the local player's physics origin in playerPos and posts EV_TipOff after 100 ms.
	[RU] Event_GetPlayerPos: сохраняет физический origin локального игрока в playerPos и ставит EV_TipOff через 100 мс.
	====================
	*/
	void				Event_GetPlayerPos( void );
};

/*
===============================================================================
[EN] idTarget_GiveSecurity: target that gives the player security armor with an accompanying message.
[RU] idTarget_GiveSecurity: target, выдающий игроку защитную броню с сопроводительным сообщением.
===============================================================================
*/
/*
===============================================================================

idTarget_GiveSecurity

===============================================================================
*/
/*
===============================================================================
[EN] idTarget_GiveSecurity: on activation calls localPlayer->GiveSecurity(spawnarg "text_security").
[RU] idTarget_GiveSecurity: при активации вызывает localPlayer->GiveSecurity(spawnarg "text_security").
===============================================================================
*/
class idTarget_GiveSecurity : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_GiveSecurity in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_GiveSecurity в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_GiveSecurity );
private:
	/*
	====================
	[EN] Event_Activate: if a local player exists, calls GiveSecurity(spawnArgs.GetString("text_security")).
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: если есть локальный игрок, вызывает GiveSecurity(spawnArgs.GetString("text_security")).
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_RemoveWeapons: target that strips weapons from all players.
[RU] idTarget_RemoveWeapons: target, отбирающий оружие у всех игроков.
===============================================================================
*/
/*
===============================================================================

idTarget_RemoveWeapons

===============================================================================
*/
/*
===============================================================================
[EN] idTarget_RemoveWeapons: on activation, for every client entity, removes every weapon named by spawnargs with prefix "weapon" and selects the fists weapon.
[RU] idTarget_RemoveWeapons: при активации для каждой сущности клиента удаляет всё оружие из spawnargs с префиксом "weapon" и выбирает кулаки.
===============================================================================
*/
class idTarget_RemoveWeapons : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_RemoveWeapons in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_RemoveWeapons в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_RemoveWeapons );
private:
	/*
	====================
	[EN] Event_Activate: for each client entity removes weapons from all "weapon" spawnargs via RemoveWeapon() and calls SelectWeapon(weapon_fists, true).
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: каждой сущности клиента удаляет оружие из всех spawnargs "weapon" через RemoveWeapon() и вызывает SelectWeapon(weapon_fists, true).
	====================
	*/
	void				Event_Activate( idEntity *activator );
};


/*
===============================================================================
[EN] idTarget_LevelTrigger: target that sets the player's level-trigger names for the next level.
[RU] idTarget_LevelTrigger: target, задающий имена триггеров уровня для игрока на следующий уровень.
===============================================================================
*/
/*
===============================================================================

idTarget_LevelTrigger

===============================================================================
*/
/*
===============================================================================
[EN] idTarget_LevelTrigger: on activation calls SetLevelTrigger(spawnarg "levelName", spawnarg "triggerName") on every client entity (carries map script state to the next level).
[RU] idTarget_LevelTrigger: при активации вызывает SetLevelTrigger(spawnarg "levelName", spawnarg "triggerName") у каждой сущности клиента (переносит состояние скрипта карты на следующий уровень).
===============================================================================
*/
class idTarget_LevelTrigger : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_LevelTrigger in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_LevelTrigger в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_LevelTrigger );
private:
	/*
	====================
	[EN] Event_Activate: for every client entity calls SetLevelTrigger("levelName", "triggerName").
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: каждой сущности клиента вызывает SetLevelTrigger("levelName", "triggerName").
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_EnableStamina: target that enables or disables player stamina by changing cvar pm_stamina.
[RU] idTarget_EnableStamina: target, включающий или отключающий выносливость игрока через cvar pm_stamina.
===============================================================================
*/
/*
===============================================================================

idTarget_EnableStamina

===============================================================================
*/
/*
===============================================================================
[EN] idTarget_EnableStamina: on activation, for each client entity, sets cvar pm_stamina to the player's spawnarg "pm_stamina" when spawnarg "enable" is true, otherwise sets it to 0.0.
[RU] idTarget_EnableStamina: при активации для каждой сущности клиента ставит cvar pm_stamina в spawnarg игрока "pm_stamina" при "enable" == true, иначе в 0.0.
===============================================================================
*/
class idTarget_EnableStamina : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_EnableStamina in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_EnableStamina в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_EnableStamina );
private:
	/*
	====================
	[EN] Event_Activate: for each client entity, if "enable" is true sets pm_stamina to that player's "pm_stamina" spawnarg, otherwise sets pm_stamina to 0.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: для каждой сущности клиента при "enable" ставит pm_stamina в spawnarg "pm_stamina" игрока, иначе в 0.
	====================
	*/
	void				Event_Activate( idEntity *activator );
};

/*
===============================================================================
[EN] idTarget_FadeSoundClass: target that fades a sound class (e.g. music/ambience) up or down and restores its volume after a duration.
[RU] idTarget_FadeSoundClass: target, плавно меняющий громкость класса звуков (например, музыки/эмбиента) и восстанавливающий её через заданное время.
===============================================================================
*/
/*
===============================================================================

idTarget_FadeSoundClass

===============================================================================
*/
/*
===============================================================================
[EN] idTarget_FadeSoundClass: Event_Activate reads "fadeTime" (seconds), "fadeDB", "fadeDuration" (seconds) and "fadeClass"; when fadeTime is non-zero calls gameSoundWorld->FadeSoundClasses(fadeClass, fadeIn ? fadeDB : -fadeDB, fadeTime) and, if fadeDuration is non-zero, posts EV_RestoreVolume after fadeDuration. Event_RestoreVolume calls FadeSoundClasses(0, fadeDB, fadeTime) (original code always passes class 0 here).
[RU] idTarget_FadeSoundClass: Event_Activate читает "fadeTime" (секунды), "fadeDB", "fadeDuration" (секунды) и "fadeClass"; при ненулевом fadeTime вызывает gameSoundWorld->FadeSoundClasses(fadeClass, fadeIn ? fadeDB : -fadeDB, fadeTime) и при ненулевом fadeDuration ставит EV_RestoreVolume через fadeDuration. Event_RestoreVolume вызывает FadeSoundClasses(0, fadeDB, fadeTime) (в оригинале здесь всегда передаётся класс 0).
===============================================================================
*/
class idTarget_FadeSoundClass : public idTarget {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idTarget_FadeSoundClass in the runtime class system.
	[RU] CLASS_PROTOTYPE: регистрирует idTarget_FadeSoundClass в системе классов.
	====================
	*/
	CLASS_PROTOTYPE( idTarget_FadeSoundClass );
private:
	/*
	====================
	[EN] Event_Activate: if "fadeTime" is non-zero fades sound class "fadeClass" by +fadeDB (fadeIn) or -fadeDB (fadeOut) over fadeTime seconds, and posts EV_RestoreVolume after "fadeDuration" seconds when set.
	     @param activator [EN] entity that activated this target. [RU] сущность, активировавшая этот target.
	[RU] Event_Activate: при ненулевом "fadeTime" плавно меняет класс звука "fadeClass" на +fadeDB (fadeIn) или -fadeDB (fadeOut) за fadeTime секунд и при "fadeDuration" ставит EV_RestoreVolume через это время.
	====================
	*/
	void				Event_Activate( idEntity *activator );
	/*
	====================
	[EN] Event_RestoreVolume: restores volume by calling gameSoundWorld->FadeSoundClasses(0, fadeDB, fadeTime) using spawnargs "fadeDB" and "fadeTime" (original hardcodes class 0).
	[RU] Event_RestoreVolume: возвращает громкость вызовом gameSoundWorld->FadeSoundClasses(0, fadeDB, fadeTime) по spawnargs "fadeDB" и "fadeTime" (в оригинале класс жёстко задан 0).
	====================
	*/
	void				Event_RestoreVolume();
};


#endif /* !__GAME_TARGET_H__ */
